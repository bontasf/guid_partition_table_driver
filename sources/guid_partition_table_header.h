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

#ifndef _GUID_PARTITION_TABLE_HEADER_H_
#define _GUID_PARTITION_TABLE_HEADER_H_

/***************************************************************************************************
 *  INCLUDES
 **************************************************************************************************/

#include "driver_types.h"
#include "guid_partition_table_types.h"

/***************************************************************************************************
 *  PUBLIC FUNCTIONS
 **************************************************************************************************/

/* Header points into the first sectors, checked in full. E_NOT_SUPPORTED when the disk has no such table */
STATUS API GuidPartitionTableHeaderGet(IN CONST GUID_PARTITION_TABLE *Table, OUT CONST GUID_PARTITION_TABLE_HEADER **Header, OUT UINT64 *EntrySectorCount, IN CONST PARTITION_DISK *Disk);

#endif /* _GUID_PARTITION_TABLE_HEADER_H_ */
