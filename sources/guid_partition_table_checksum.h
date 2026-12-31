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

#ifndef _GUID_PARTITION_TABLE_CHECKSUM_H_
#define _GUID_PARTITION_TABLE_CHECKSUM_H_

/***************************************************************************************************
 *  INCLUDES
 **************************************************************************************************/

#include "driver_types.h"
#include "guid_partition_table_types.h"

/***************************************************************************************************
 *  PUBLIC FUNCTIONS
 **************************************************************************************************/

/* CRC-32. Starts from 0; several calls in a row give the checksum of all their bytes together */
STATUS API GuidPartitionTableChecksumAdd(IN CONST GUID_PARTITION_TABLE *Table, IN OUT UINT32 *Checksum, IN CONST UINT8 *Bytes, IN UINT64 ByteCount);

#endif /* _GUID_PARTITION_TABLE_CHECKSUM_H_ */
