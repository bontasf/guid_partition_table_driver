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

#ifndef _GUID_PARTITION_TABLE_TYPES_H_
#define _GUID_PARTITION_TABLE_TYPES_H_

/***************************************************************************************************
 *  INCLUDES
 **************************************************************************************************/

#include "driver_header.h"
#include "driver_services.h"
#include "storage/partition_scheme.h"

/***************************************************************************************************
 *  DEFINES
 **************************************************************************************************/

/* Sector 0 holds the protective record, sector 1 the header */
#define GUID_PARTITION_TABLE_FIRST_SECTOR_COUNT         (2)
#define GUID_PARTITION_TABLE_HEADER_LBA                 (1)

/* UEFI 2.10, section 5.2.3 */
#define GUID_PARTITION_TABLE_RECORD_SIGNATURE           (0xAA55)
#define GUID_PARTITION_TABLE_RECORD_TYPE_PROTECTIVE     (0xEE)
#define GUID_PARTITION_TABLE_RECORD_COUNT               (4)

/* UEFI 2.10, section 5.3.2; the signature is the text "EFI PART" */
#define GUID_PARTITION_TABLE_SIGNATURE                  (0x5452415020494645ULL)
#define GUID_PARTITION_TABLE_REVISION                   (0x00010000)
#define GUID_PARTITION_TABLE_ENTRY_SMALLEST_BYTE_COUNT  (128)
#define GUID_PARTITION_TABLE_NAME_LENGTH                (36)

/* Source is a configuration or a table */
#define GUID_PARTITION_TABLE_LOG_INFO(Source, ...)      GUID_PARTITION_TABLE_LOG(Source, LOG_LEVEL_INFO, __VA_ARGS__)
#define GUID_PARTITION_TABLE_LOG_ERROR(Source, ...)     GUID_PARTITION_TABLE_LOG(Source, LOG_LEVEL_ERROR, __VA_ARGS__)

/* Silent when the kernel gives no log */
#define GUID_PARTITION_TABLE_LOG(Source, Level, ...) \
    do \
    { \
        if ((NULL_PTR != (Source)->CommonServices) && (NULL_PTR != (Source)->CommonServices->Log)) \
        { \
            (VOID)(Source)->CommonServices->Log(&(Source)->Context, Level, __VA_ARGS__); \
        } \
    } while (0)

/***************************************************************************************************
 *  TYPES
 **************************************************************************************************/

/* The driver's Self: no disk is remembered */
typedef struct _GUID_PARTITION_TABLE
{
    DRIVER_CONTEXT Context;
    CONST DRIVER_SERVICES_COMMON *CommonServices;
} GUID_PARTITION_TABLE;

typedef struct _GUID_PARTITION_TABLE_RECORD
{
    UINT8 BootIndicator;
    UINT8 StartingAddress[3];
    UINT8 Type;
    UINT8 EndingAddress[3];
    UINT32 StartingLba;
    UINT32 SectorCount;
} PACKED GUID_PARTITION_TABLE_RECORD;

/* Sector 0. An old program sees one partition that fills the disk */
typedef struct _GUID_PARTITION_TABLE_PROTECTIVE_SECTOR
{
    UINT8 BootCode[446];
    GUID_PARTITION_TABLE_RECORD Records[GUID_PARTITION_TABLE_RECORD_COUNT];
    UINT16 Signature;
} PACKED GUID_PARTITION_TABLE_PROTECTIVE_SECTOR;

/* Sector 1 */
typedef struct _GUID_PARTITION_TABLE_HEADER
{
    UINT64 Signature;
    UINT32 Revision;
    UINT32 HeaderByteCount;

    /* Calculated with this field as 0 */
    UINT32 HeaderChecksum;
    UINT32 Reserved;
    UINT64 HeaderLba;
    UINT64 BackupHeaderLba;
    UINT64 FirstUsableLba;
    UINT64 LastUsableLba;
    PARTITION_GUID DiskGuid;
    UINT64 EntryLba;
    UINT32 EntryCount;
    UINT32 EntryByteCount;
    UINT32 EntriesChecksum;
} PACKED GUID_PARTITION_TABLE_HEADER;

typedef struct _GUID_PARTITION_TABLE_ENTRY
{
    /* All zero when the entry is not used */
    PARTITION_GUID Type;
    PARTITION_GUID UniqueIdentifier;
    UINT64 FirstLba;

    /* Belongs to the partition */
    UINT64 LastLba;
    UINT64 Attributes;
    CHAR16 Name[GUID_PARTITION_TABLE_NAME_LENGTH];
} PACKED GUID_PARTITION_TABLE_ENTRY;

_Static_assert(512 == sizeof(GUID_PARTITION_TABLE_PROTECTIVE_SECTOR), "The protective sector has 512 bytes");
_Static_assert(92 == sizeof(GUID_PARTITION_TABLE_HEADER), "The header has 92 bytes");
_Static_assert(128 == sizeof(GUID_PARTITION_TABLE_ENTRY), "An entry has 128 bytes");

#endif /* _GUID_PARTITION_TABLE_TYPES_H_ */
