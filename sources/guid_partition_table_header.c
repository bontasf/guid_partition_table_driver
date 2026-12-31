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

#include "guid_partition_table_header.h"
#include "guid_partition_table_checksum.h"

#include "status.h"

/***************************************************************************************************
 *  LOCAL FUNCTION DECLARATIONS
 **************************************************************************************************/

/* E_NOT_SUPPORTED when sector 0 does not announce a GUID partition table */
static STATUS API GuidPartitionTableHeaderCheckProtectiveSector(IN CONST GUID_PARTITION_TABLE *Table, IN CONST PARTITION_DISK *Disk);

/* Signature, revision, size and checksum: after it the other fields can be believed */
static STATUS API GuidPartitionTableHeaderCheckChecksum(IN CONST GUID_PARTITION_TABLE *Table, IN CONST GUID_PARTITION_TABLE_HEADER *Header, IN CONST PARTITION_DISK *Disk);

static STATUS API GuidPartitionTableHeaderCheckLayout(IN CONST GUID_PARTITION_TABLE *Table, OUT UINT64 *EntrySectorCount, IN CONST GUID_PARTITION_TABLE_HEADER *Header, IN CONST PARTITION_DISK *Disk);

/***************************************************************************************************
 *  PUBLIC FUNCTIONS
 **************************************************************************************************/

STATUS API GuidPartitionTableHeaderGet(IN CONST GUID_PARTITION_TABLE *Table, OUT CONST GUID_PARTITION_TABLE_HEADER **Header, OUT UINT64 *EntrySectorCount, IN CONST PARTITION_DISK *Disk)
{
    STATUS Status = E_OK;
    CONST GUID_PARTITION_TABLE_HEADER *FoundHeader = NULL_PTR;
    UINT64 FoundHeaderEntrySectorCount = 0;

    if (NULL_PTR == Table)
    {
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if ((NULL_PTR == Header) || (NULL_PTR == EntrySectorCount) || (NULL_PTR == Disk))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderGet: header %x, entry sector count %x or disk %x is NULL", (UINT64)Header, (UINT64)EntrySectorCount, (UINT64)Disk);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if (NULL_PTR != *Header)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderGet: header output is not NULL on entry: %x", (UINT64)*Header);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if ((NULL_PTR == Disk->FirstSectors) || (Disk->SectorByteCount < sizeof(GUID_PARTITION_TABLE_PROTECTIVE_SECTOR)) || (Disk->SectorCount <= GUID_PARTITION_TABLE_FIRST_SECTOR_COUNT))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderGet: first sectors %x of a disk with %u sectors of %u bytes", (UINT64)Disk->FirstSectors, Disk->SectorCount, (UINT64)Disk->SectorByteCount);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    Status = GuidPartitionTableHeaderCheckProtectiveSector(Table, Disk);
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_INFO(Table, u"HeaderGet: sector 0 announces no GUID partition table, status %x", Status);
        goto Cleanup;
    }

    FoundHeader = (CONST GUID_PARTITION_TABLE_HEADER *)(Disk->FirstSectors + ((UINT64)GUID_PARTITION_TABLE_HEADER_LBA * Disk->SectorByteCount));
    Status = GuidPartitionTableHeaderCheckChecksum(Table, FoundHeader, Disk);
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderGet: checking the checksum failed with status %x", Status);
        goto Cleanup;
    }

    Status = GuidPartitionTableHeaderCheckLayout(Table, &FoundHeaderEntrySectorCount, FoundHeader, Disk);
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderGet: checking the layout failed with status %x", Status);
        goto Cleanup;
    }

    *Header = FoundHeader;
    *EntrySectorCount = FoundHeaderEntrySectorCount;

Cleanup:
    return Status;
}

/***************************************************************************************************
 *  LOCAL FUNCTIONS
 **************************************************************************************************/

static STATUS API GuidPartitionTableHeaderCheckProtectiveSector(IN CONST GUID_PARTITION_TABLE *Table, IN CONST PARTITION_DISK *Disk)
{
    STATUS Status = E_OK;
    BOOLEAN IsFound = FALSE;
    CONST GUID_PARTITION_TABLE_PROTECTIVE_SECTOR *Sector = NULL_PTR;

    if (NULL_PTR == Table)
    {
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if (NULL_PTR == Disk)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderCheckProtectiveSector: disk is NULL");
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    Sector = (CONST GUID_PARTITION_TABLE_PROTECTIVE_SECTOR *)Disk->FirstSectors;
    if (GUID_PARTITION_TABLE_RECORD_SIGNATURE != Sector->Signature)
    {
        Status = E_NOT_SUPPORTED;
        goto Cleanup;
    }

    for (UINT64 RecordIndex = 0; (RecordIndex < GUID_PARTITION_TABLE_RECORD_COUNT) && (FALSE == IsFound); RecordIndex ++)
    {
        if ((GUID_PARTITION_TABLE_RECORD_TYPE_PROTECTIVE == Sector->Records[RecordIndex].Type) && (GUID_PARTITION_TABLE_HEADER_LBA == Sector->Records[RecordIndex].StartingLba))
        {
            IsFound = TRUE;
        }
    }

    if (TRUE != IsFound)
    {
        Status = E_NOT_SUPPORTED;
        goto Cleanup;
    }

Cleanup:
    return Status;
}

static STATUS API GuidPartitionTableHeaderCheckChecksum(IN CONST GUID_PARTITION_TABLE *Table, IN CONST GUID_PARTITION_TABLE_HEADER *Header, IN CONST PARTITION_DISK *Disk)
{
    STATUS Status = E_OK;
    UINT32 Checksum = 0;
    CONST UINT32 EmptyField = 0;
    CONST UINT8 *Bytes = NULL_PTR;
    UINT64 FieldOffset = __builtin_offsetof(GUID_PARTITION_TABLE_HEADER, HeaderChecksum);
    UINT64 AfterFieldOffset = __builtin_offsetof(GUID_PARTITION_TABLE_HEADER, Reserved);

    if (NULL_PTR == Table)
    {
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if ((NULL_PTR == Header) || (NULL_PTR == Disk))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderCheckChecksum: header %x or disk %x is NULL", (UINT64)Header, (UINT64)Disk);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if ((GUID_PARTITION_TABLE_SIGNATURE != Header->Signature) || (GUID_PARTITION_TABLE_REVISION != Header->Revision))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderCheckChecksum: signature %x, revision %x", Header->Signature, (UINT64)Header->Revision);
        Status = E_CORRUPT;
        goto Cleanup;
    }

    if ((Header->HeaderByteCount < sizeof(*Header)) || (Header->HeaderByteCount > Disk->SectorByteCount))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderCheckChecksum: a header of %u bytes in a sector of %u", (UINT64)Header->HeaderByteCount, (UINT64)Disk->SectorByteCount);
        Status = E_CORRUPT;
        goto Cleanup;
    }

    Bytes = (CONST UINT8 *)Header;
    Status = GuidPartitionTableChecksumAdd(Table, &Checksum, Bytes, FieldOffset);
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderCheckChecksum: adding the bytes before the field failed with status %x", Status);
        goto Cleanup;
    }

    Status = GuidPartitionTableChecksumAdd(Table, &Checksum, (CONST UINT8 *)&EmptyField, sizeof(EmptyField));
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderCheckChecksum: adding the empty field failed with status %x", Status);
        goto Cleanup;
    }

    Status = GuidPartitionTableChecksumAdd(Table, &Checksum, Bytes + AfterFieldOffset, Header->HeaderByteCount - AfterFieldOffset);
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderCheckChecksum: adding the bytes after the field failed with status %x", Status);
        goto Cleanup;
    }

    if (Checksum != Header->HeaderChecksum)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderCheckChecksum: checksum %x, the header says %x", (UINT64)Checksum, (UINT64)Header->HeaderChecksum);
        Status = E_CORRUPT;
        goto Cleanup;
    }

Cleanup:
    return Status;
}

static STATUS API GuidPartitionTableHeaderCheckLayout(IN CONST GUID_PARTITION_TABLE *Table, OUT UINT64 *EntrySectorCount, IN CONST GUID_PARTITION_TABLE_HEADER *Header, IN CONST PARTITION_DISK *Disk)
{
    STATUS Status = E_OK;
    UINT64 EntriesByteCount = 0;
    UINT64 SectorCount = 0;

    if (NULL_PTR == Table)
    {
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if ((NULL_PTR == EntrySectorCount) || (NULL_PTR == Header) || (NULL_PTR == Disk))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderCheckLayout: entry sector count %x, header %x or disk %x is NULL", (UINT64)EntrySectorCount, (UINT64)Header, (UINT64)Disk);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if (GUID_PARTITION_TABLE_HEADER_LBA != Header->HeaderLba)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderCheckLayout: the header says it lies at sector %u", Header->HeaderLba);
        Status = E_CORRUPT;
        goto Cleanup;
    }

    if ((Header->FirstUsableLba > Header->LastUsableLba) || (Header->LastUsableLba >= Disk->SectorCount))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderCheckLayout: usable sectors %u to %u on a disk of %u", Header->FirstUsableLba, Header->LastUsableLba, Disk->SectorCount);
        Status = E_CORRUPT;
        goto Cleanup;
    }

    if ((Header->EntryByteCount < GUID_PARTITION_TABLE_ENTRY_SMALLEST_BYTE_COUNT) || (0 != (Header->EntryByteCount & (Header->EntryByteCount - 1))) || (0 == Header->EntryCount))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderCheckLayout: %u entries of %u bytes", (UINT64)Header->EntryCount, (UINT64)Header->EntryByteCount);
        Status = E_CORRUPT;
        goto Cleanup;
    }

    EntriesByteCount = (UINT64)Header->EntryCount * Header->EntryByteCount;
    SectorCount = (EntriesByteCount + Disk->SectorByteCount - 1) / Disk->SectorByteCount;

    if ((Header->EntryLba <= GUID_PARTITION_TABLE_HEADER_LBA) || (Header->EntryLba >= Header->FirstUsableLba) || (SectorCount > (Header->FirstUsableLba - Header->EntryLba)))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"HeaderCheckLayout: entries in %u sectors from %u, the first usable is %u", SectorCount, Header->EntryLba, Header->FirstUsableLba);
        Status = E_CORRUPT;
        goto Cleanup;
    }

    *EntrySectorCount = SectorCount;

Cleanup:
    return Status;
}
