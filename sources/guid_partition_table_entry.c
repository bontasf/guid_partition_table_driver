/*
 * Copyright (C) 2026 Sebastiano-Florin Bonta
 *
 * This file is part of BontaOS.
 *
 * BontaOS is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * BontaOS is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with BontaOS.  If not, see <https://www.gnu.org/licenses/>.
 */

/***************************************************************************************************
 *  INCLUDES
 **************************************************************************************************/

#include "guid_partition_table_entry.h"
#include "guid_partition_table_checksum.h"
#include "guid_partition_table_header.h"

#include "status.h"

/***************************************************************************************************
 *  LOCAL FUNCTION DECLARATIONS
 **************************************************************************************************/

/* The header, once the entries it describes are really in memory */
static STATUS API GuidPartitionTableEntryGetHeader(IN CONST GUID_PARTITION_TABLE *Table, OUT CONST GUID_PARTITION_TABLE_HEADER **Header, IN CONST PARTITION_DISK *Disk);

/* Entry points into the entry sectors. A used entry has its sectors checked */
static STATUS API GuidPartitionTableEntryGet(IN CONST GUID_PARTITION_TABLE *Table, OUT CONST GUID_PARTITION_TABLE_ENTRY **Entry, OUT BOOLEAN *IsUsed, IN CONST GUID_PARTITION_TABLE_HEADER *Header, IN CONST PARTITION_DISK *Disk, IN UINT64 EntryIndex);

/* E_CORRUPT when a used entry before EntryIndex shares a sector with Entry */
static STATUS API GuidPartitionTableEntryCheckOverlap(IN CONST GUID_PARTITION_TABLE *Table, IN CONST GUID_PARTITION_TABLE_ENTRY *Entry, IN CONST GUID_PARTITION_TABLE_HEADER *Header, IN CONST PARTITION_DISK *Disk, IN UINT64 EntryIndex);

/***************************************************************************************************
 *  PUBLIC FUNCTIONS
 **************************************************************************************************/

STATUS API GuidPartitionTableEntryFindEntries(IN VOID *Self, OUT UINT64 *EntryLba, OUT UINT64 *EntrySectorCount, IN CONST PARTITION_DISK *Disk)
{
    STATUS Status = E_OK;
    CONST GUID_PARTITION_TABLE *Table = (CONST GUID_PARTITION_TABLE *)Self;
    CONST GUID_PARTITION_TABLE_HEADER *Header = NULL_PTR;
    UINT64 FoundEntrySectorCount = 0;

    if (NULL_PTR == Table)
    {
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if ((NULL_PTR == EntryLba) || (NULL_PTR == EntrySectorCount) || (NULL_PTR == Disk))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryFindEntries: entry sector %x, sector count %x or disk %x is NULL", (UINT64)EntryLba, (UINT64)EntrySectorCount, (UINT64)Disk);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    Status = GuidPartitionTableHeaderGet(Table, &Header, &FoundEntrySectorCount, Disk);
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_INFO(Table, u"EntryFindEntries: no usable header, status %x", Status);
        goto Cleanup;
    }

    *EntryLba = Header->EntryLba;
    *EntrySectorCount = FoundEntrySectorCount;

Cleanup:
    return Status;
}

STATUS API GuidPartitionTableEntryCheckEntries(IN VOID *Self, IN CONST PARTITION_DISK *Disk)
{
    STATUS Status = E_OK;
    CONST GUID_PARTITION_TABLE *Table = (CONST GUID_PARTITION_TABLE *)Self;
    CONST GUID_PARTITION_TABLE_HEADER *Header = NULL_PTR;
    CONST GUID_PARTITION_TABLE_ENTRY *Entry = NULL_PTR;
    BOOLEAN IsUsed = FALSE;
    UINT32 Checksum = 0;

    if (NULL_PTR == Table)
    {
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if (NULL_PTR == Disk)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryCheckEntries: disk is NULL");
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    Status = GuidPartitionTableEntryGetHeader(Table, &Header, Disk);
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryCheckEntries: getting the header failed with status %x", Status);
        goto Cleanup;
    }

    Status = GuidPartitionTableChecksumAdd(Table, &Checksum, Disk->EntrySectors, (UINT64)Header->EntryCount * Header->EntryByteCount);
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryCheckEntries: calculating the checksum failed with status %x", Status);
        goto Cleanup;
    }

    if (Checksum != Header->EntriesChecksum)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryCheckEntries: checksum %x, the header says %x", (UINT64)Checksum, (UINT64)Header->EntriesChecksum);
        Status = E_CORRUPT;
        goto Cleanup;
    }

    for (UINT64 EntryIndex = 0; (EntryIndex < Header->EntryCount) && (E_OK == Status); EntryIndex ++)
    {
        Entry = NULL_PTR;
        IsUsed = FALSE;
        Status = GuidPartitionTableEntryGet(Table, &Entry, &IsUsed, Header, Disk, EntryIndex);
        if (E_OK == Status)
        {
            if (TRUE == IsUsed)
            {
                Status = GuidPartitionTableEntryCheckOverlap(Table, Entry, Header, Disk, EntryIndex);
                if (E_OK != Status)
                {
                    GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryCheckEntries: checking entry %u for overlaps failed with status %x", EntryIndex, Status);
                }
            }
        }
        else
        {
            GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryCheckEntries: entry %u is refused with status %x", EntryIndex, Status);
        }
    }

    if (E_OK != Status)
    {
        goto Cleanup;
    }

Cleanup:
    return Status;
}

STATUS API GuidPartitionTableEntryGetPartition(IN VOID *Self, OUT PARTITION *Partition, IN CONST PARTITION_DISK *Disk, IN UINT64 Index)
{
    STATUS Status = E_OK;
    CONST GUID_PARTITION_TABLE *Table = (CONST GUID_PARTITION_TABLE *)Self;
    CONST GUID_PARTITION_TABLE_HEADER *Header = NULL_PTR;
    CONST GUID_PARTITION_TABLE_ENTRY *Entry = NULL_PTR;
    BOOLEAN IsUsed = FALSE;
    BOOLEAN IsFound = FALSE;
    UINT64 UsedIndex = 0;

    if (NULL_PTR == Table)
    {
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if ((NULL_PTR == Partition) || (NULL_PTR == Disk))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGetPartition: partition %x or disk %x is NULL", (UINT64)Partition, (UINT64)Disk);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if ((NULL_PTR == Table->CommonServices) || (NULL_PTR == Table->CommonServices->MemorySet) || (NULL_PTR == Table->CommonServices->MemoryCopy))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGetPartition: a memory service is missing");
        Status = E_NOT_SUPPORTED;
        goto Cleanup;
    }

    Status = GuidPartitionTableEntryGetHeader(Table, &Header, Disk);
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGetPartition: getting the header failed with status %x", Status);
        goto Cleanup;
    }

    for (UINT64 EntryIndex = 0; (EntryIndex < Header->EntryCount) && (E_OK == Status) && (FALSE == IsFound); EntryIndex ++)
    {
        Entry = NULL_PTR;
        IsUsed = FALSE;
        Status = GuidPartitionTableEntryGet(Table, &Entry, &IsUsed, Header, Disk, EntryIndex);
        if (E_OK == Status)
        {
            if (TRUE == IsUsed)
            {
                if (UsedIndex == Index)
                {
                    IsFound = TRUE;
                }
                UsedIndex = UsedIndex + 1;
            }
        }
        else
        {
            GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGetPartition: entry %u is refused with status %x", EntryIndex, Status);
        }
    }

    if (E_OK != Status)
    {
        goto Cleanup;
    }

    if (FALSE == IsFound)
    {
        Status = E_NOT_FOUND;
        goto Cleanup;
    }

    Status = Table->CommonServices->MemorySet(Partition, 0, sizeof(*Partition));
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGetPartition: clearing the partition failed with status %x", Status);
        goto Cleanup;
    }

    Status = Table->CommonServices->MemoryCopy(&Partition->Type, &Entry->Type, sizeof(Partition->Type));
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGetPartition: copying the type failed with status %x", Status);
        goto Cleanup;
    }

    Status = Table->CommonServices->MemoryCopy(&Partition->UniqueIdentifier, &Entry->UniqueIdentifier, sizeof(Partition->UniqueIdentifier));
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGetPartition: copying the unique identifier failed with status %x", Status);
        goto Cleanup;
    }

    Status = Table->CommonServices->MemoryCopy(&Partition->Name, &Entry->Name, sizeof(Entry->Name));
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGetPartition: copying the name failed with status %x", Status);
        goto Cleanup;
    }

    Partition->FirstLba = Entry->FirstLba;
    Partition->SectorCount = Entry->LastLba - Entry->FirstLba + 1;

Cleanup:
    return Status;
}

/***************************************************************************************************
 *  LOCAL FUNCTIONS
 **************************************************************************************************/

static STATUS API GuidPartitionTableEntryGetHeader(IN CONST GUID_PARTITION_TABLE *Table, OUT CONST GUID_PARTITION_TABLE_HEADER **Header, IN CONST PARTITION_DISK *Disk)
{
    STATUS Status = E_OK;
    CONST GUID_PARTITION_TABLE_HEADER *FoundHeader = NULL_PTR;
    UINT64 NeededSectorCount = 0;

    if (NULL_PTR == Table)
    {
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if ((NULL_PTR == Header) || (NULL_PTR == Disk))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGetHeader: header %x or disk %x is NULL", (UINT64)Header, (UINT64)Disk);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if (NULL_PTR != *Header)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGetHeader: header output is not NULL on entry: %x", (UINT64)*Header);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    Status = GuidPartitionTableHeaderGet(Table, &FoundHeader, &NeededSectorCount, Disk);
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGetHeader: getting the header failed with status %x", Status);
        goto Cleanup;
    }

    if ((NULL_PTR == Disk->EntrySectors) || (Disk->EntrySectorCount < NeededSectorCount))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGetHeader: entry sectors %x, %u of them, %u are needed", (UINT64)Disk->EntrySectors, Disk->EntrySectorCount, NeededSectorCount);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    *Header = FoundHeader;

Cleanup:
    return Status;
}

static STATUS API GuidPartitionTableEntryGet(IN CONST GUID_PARTITION_TABLE *Table, OUT CONST GUID_PARTITION_TABLE_ENTRY **Entry, OUT BOOLEAN *IsUsed, IN CONST GUID_PARTITION_TABLE_HEADER *Header, IN CONST PARTITION_DISK *Disk, IN UINT64 EntryIndex)
{
    STATUS Status = E_OK;
    CONST GUID_PARTITION_TABLE_ENTRY *FoundEntry = NULL_PTR;
    BOOLEAN IsTypeSet = FALSE;

    if (NULL_PTR == Table)
    {
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if ((NULL_PTR == Entry) || (NULL_PTR == IsUsed) || (NULL_PTR == Header) || (NULL_PTR == Disk))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGet: entry %x, is used %x, header %x or disk %x is NULL", (UINT64)Entry, (UINT64)IsUsed, (UINT64)Header, (UINT64)Disk);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if (NULL_PTR != *Entry)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGet: entry output is not NULL on entry: %x", (UINT64)*Entry);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if (EntryIndex >= Header->EntryCount)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGet: entry %u of %u", EntryIndex, (UINT64)Header->EntryCount);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    FoundEntry = (CONST GUID_PARTITION_TABLE_ENTRY *)(Disk->EntrySectors + (EntryIndex * Header->EntryByteCount));
    for (UINT64 TypeValueIndex = 0; (TypeValueIndex < sizeof(FoundEntry->Type)) && (FALSE == IsTypeSet); TypeValueIndex ++)
    {
        if (0 != FoundEntry->Type.Value[TypeValueIndex])
        {
            IsTypeSet = TRUE;
        }
    }

    if ((TRUE == IsTypeSet) && ((FoundEntry->FirstLba > FoundEntry->LastLba) || (FoundEntry->FirstLba < Header->FirstUsableLba) || (FoundEntry->LastLba > Header->LastUsableLba)))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryGet: entry %u has sectors %u to %u, usable are %u to %u", EntryIndex, FoundEntry->FirstLba, FoundEntry->LastLba, Header->FirstUsableLba, Header->LastUsableLba);
        Status = E_CORRUPT;
        goto Cleanup;
    }

    *Entry = FoundEntry;
    *IsUsed = IsTypeSet;

Cleanup:
    return Status;
}

static STATUS API GuidPartitionTableEntryCheckOverlap(IN CONST GUID_PARTITION_TABLE *Table, IN CONST GUID_PARTITION_TABLE_ENTRY *Entry, IN CONST GUID_PARTITION_TABLE_HEADER *Header, IN CONST PARTITION_DISK *Disk, IN UINT64 EntryIndex)
{
    STATUS Status = E_OK;
    CONST GUID_PARTITION_TABLE_ENTRY *Other = NULL_PTR;
    BOOLEAN IsUsed = FALSE;

    if (NULL_PTR == Table)
    {
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if ((NULL_PTR == Entry) || (NULL_PTR == Header) || (NULL_PTR == Disk))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryCheckOverlap: entry %x, header %x or disk %x is NULL", (UINT64)Entry, (UINT64)Header, (UINT64)Disk);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    for (UINT64 OtherIndex = 0; (OtherIndex < EntryIndex) && (E_OK == Status); OtherIndex ++)
    {
        Other = NULL_PTR;
        IsUsed = FALSE;
        Status = GuidPartitionTableEntryGet(Table, &Other, &IsUsed, Header, Disk, OtherIndex);
        if (E_OK == Status)
        {
            if (TRUE == IsUsed)
            {
                if ((Entry->FirstLba <= Other->LastLba) && (Other->FirstLba <= Entry->LastLba))
                {
                    GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryCheckOverlap: entries %u and %u share sectors", OtherIndex, EntryIndex);
                    Status = E_CORRUPT;
                }
            }
        }
        else
        {
            GUID_PARTITION_TABLE_LOG_ERROR(Table, u"EntryCheckOverlap: entry %u is refused with status %x", OtherIndex, Status);
        }
    }

    if (E_OK != Status)
    {
        goto Cleanup;
    }

Cleanup:
    return Status;
}
