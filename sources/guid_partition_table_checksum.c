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

#include "guid_partition_table_checksum.h"

#include "status.h"

/***************************************************************************************************
 *  DEFINES
 **************************************************************************************************/

/* The polynomial 0x04C11DB7 with its bits in reverse order */
#define GUID_PARTITION_TABLE_CHECKSUM_POLYNOMIAL    (0xEDB88320)
#define GUID_PARTITION_TABLE_CHECKSUM_LOWEST_BIT    (1U << 0)
#define GUID_PARTITION_TABLE_CHECKSUM_INVERT        (0xFFFFFFFF)
#define GUID_PARTITION_TABLE_BITS_PER_BYTE          (8)

/***************************************************************************************************
 *  PUBLIC FUNCTIONS
 **************************************************************************************************/

STATUS API GuidPartitionTableChecksumAdd(IN CONST GUID_PARTITION_TABLE *Table, IN OUT UINT32 *Checksum, IN CONST UINT8 *Bytes, IN UINT64 ByteCount)
{
    STATUS Status = E_OK;
    UINT32 Value = 0;

    if (NULL_PTR == Table)
    {
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    if ((NULL_PTR == Checksum) || (NULL_PTR == Bytes))
    {
        GUID_PARTITION_TABLE_LOG_ERROR(Table, u"ChecksumAdd: checksum %x or bytes %x is NULL", (UINT64)Checksum, (UINT64)Bytes);
        Status = E_INVALID_PARAMETER;
        goto Cleanup;
    }

    Value = *Checksum ^ GUID_PARTITION_TABLE_CHECKSUM_INVERT;
    for (UINT64 ByteIndex = 0; ByteIndex < ByteCount; ByteIndex ++)
    {
        Value = Value ^ Bytes[ByteIndex];
        for (UINT64 BitIndex = 0; BitIndex < GUID_PARTITION_TABLE_BITS_PER_BYTE; BitIndex ++)
        {
            if (0 != (Value & GUID_PARTITION_TABLE_CHECKSUM_LOWEST_BIT))
            {
                Value = (Value >> 1) ^ GUID_PARTITION_TABLE_CHECKSUM_POLYNOMIAL;
            }
            else
            {
                Value = (Value >> 1);
            }
        }
    }

    *Checksum = Value ^ GUID_PARTITION_TABLE_CHECKSUM_INVERT;

Cleanup:
    return Status;
}
