# Copyright (C) 2026 Sebastiano-Florin Bonta
#
# This file is part of BontaOS.
#
# BontaOS is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# BontaOS is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with BontaOS.  If not, see <https://www.gnu.org/licenses/>.

DRIVER_NAME = guid_partition_table_driver
DRIVER_DESCRIPTOR = GuidPartitionTableDriver
SOURCES = sources/guid_partition_table_driver.c \
          sources/guid_partition_table_checksum.c \
          sources/guid_partition_table_header.c \
          sources/guid_partition_table_entry.c

include ../../driver_interface/build_rules/driver.mk
