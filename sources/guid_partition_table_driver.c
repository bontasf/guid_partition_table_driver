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

#include "driver_types.h"
#include "driver_header.h"
#include "driver_services.h"
#include "storage/partition_scheme.h"
#include "guid_partition_table_types.h"
#include "guid_partition_table_entry.h"

#include "status.h"

/***************************************************************************************************
 *  LOCAL FUNCTION DECLARATIONS
 **************************************************************************************************/

static STATUS API GuidPartitionTableDriverPrepare(OUT VOID **Self, IN CONST DRIVER_CONFIGURATION *Configuration);

/***************************************************************************************************
 *  PUBLIC VARIABLES
 **************************************************************************************************/

CONST PARTITION_SCHEME GuidPartitionTableDriver =
{
    .Header =
    {
        .StructSize = sizeof(PARTITION_SCHEME),
        .BinaryInterfaceVersion = DRIVER_BINARY_INTERFACE_VERSION,
        .Uuid = { { 0x10, 0x14, 0x5A, 0x4A, 0xD1, 0x76, 0x43, 0xA2,
                    0xAC, 0x21, 0x37, 0x36, 0xB3, 0xE1, 0xF9, 0xE1 } },
        .Version = 1,
        .Name = u"GPT",
        .InterfaceType = InterfaceTypePartitionScheme,
        .Handoff = HandoffNone,
        .Prepare = GuidPartitionTableDriverPrepare,
    },
    .Operations =
    {
        .FindEntries = GuidPartitionTableEntryFindEntries,
        .CheckEntries = GuidPartitionTableEntryCheckEntries,
        .GetPartition = GuidPartitionTableEntryGetPartition,
    },
    .FirstSectorCount = GUID_PARTITION_TABLE_FIRST_SECTOR_COUNT,
};

/***************************************************************************************************
 *  LOCAL FUNCTIONS
 **************************************************************************************************/

static STATUS API GuidPartitionTableDriverPrepare(OUT VOID **Self, IN CONST DRIVER_CONFIGURATION *Configuration)
{
    STATUS Status = E_OK;
    STATUS FreeStatus = E_OK;
    GUID_PARTITION_TABLE *Table = NULL_PTR;

    if ((NULL_PTR == Self) || (NULL_PTR == Configuration))
    {
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if (NULL_PTR == Configuration->CommonServices)
    {
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    /* Every service the driver uses, so that nothing is missing later */
    if
    (
        (NULL_PTR == Configuration->CommonServices->MemoryAllocate) ||
        (NULL_PTR == Configuration->CommonServices->MemoryFree) ||
        (NULL_PTR == Configuration->CommonServices->MemorySet) ||
        (NULL_PTR == Configuration->CommonServices->MemoryCopy)
    )
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Configuration, u"DriverPrepare: a common service is missing");
        Status = E_NOT_SUPPORTED;
        goto Cleanup;
    }

    if (NULL_PTR != *Self)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Configuration, u"DriverPrepare: self output is not NULL on entry: %x", (UINT64)*Self);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    Status = Configuration->CommonServices->MemoryAllocate(&Configuration->Context, (VOID **)&Table, sizeof(*Table));
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Configuration, u"DriverPrepare: allocating the table failed with status %x", Status);
        goto Cleanup;
    }

    Status = Configuration->CommonServices->MemorySet(Table, 0, sizeof(*Table));
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Configuration, u"DriverPrepare: clearing the table failed with status %x", Status);
        goto Cleanup;
    }

    Status = Configuration->CommonServices->MemoryCopy(&Table->Context, &Configuration->Context, sizeof(Table->Context));
    if (E_OK != Status)
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Configuration, u"DriverPrepare: copying the context failed with status %x", Status);
        goto Cleanup;
    }

    Table->CommonServices = Configuration->CommonServices;

    *Self = Table;

Cleanup:
    if ((E_OK != Status) && (NULL_PTR != Table))
    {
        FreeStatus = Configuration->CommonServices->MemoryFree(&Configuration->Context, (VOID **)&Table);
        if (E_OK != FreeStatus)
        {
            GUID_PARTITION_TABLE_LOG_ERROR(Configuration, u"DriverPrepare: freeing the table failed with status %x", FreeStatus);
        }
    }

    return Status;
}
