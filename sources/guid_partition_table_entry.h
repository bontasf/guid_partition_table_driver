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

#ifndef _GUID_PARTITION_TABLE_ENTRY_H_
#define _GUID_PARTITION_TABLE_ENTRY_H_

/***************************************************************************************************
 *  INCLUDES
 **************************************************************************************************/

#include "driver_types.h"
#include "guid_partition_table_types.h"

/***************************************************************************************************
 *  PUBLIC FUNCTIONS
 **************************************************************************************************/

STATUS API GuidPartitionTableEntryFindEntries(IN VOID *Self, OUT UINT64 *EntryLba, OUT UINT64 *EntrySectorCount, IN CONST PARTITION_DISK *Disk);

STATUS API GuidPartitionTableEntryCheckEntries(IN VOID *Self, IN CONST PARTITION_DISK *Disk);

STATUS API GuidPartitionTableEntryGetPartition(IN VOID *Self, OUT PARTITION *Partition, IN CONST PARTITION_DISK *Disk, IN UINT64 Index);

#endif /* _GUID_PARTITION_TABLE_ENTRY_H_ */
