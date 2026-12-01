/*
 * Public definitions for hdhomerun.library.
 *
 * Copyright (C) 2026 The AROS Development Team
 *
 * Copyright (C) 2026, The AROS Development Team.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 */

#ifndef LIBRARIES_HDHOMERUN_H
#define LIBRARIES_HDHOMERUN_H

#include <exec/types.h>

#define HDHOMERUNNAME "hdhomerun.library"
#define HDHOMERUNVERSION 1

/* Values accepted by HDDiscoverFindDevices(). Zero selects this default. */
#define HDHOMERUN_DISCOVER_IPV4_GENERAL 0x00000001UL

#define HDHOMERUN_CHANNELSCAN_MAX_PROGRAMS 64

struct HDHomeRunChannelScanProgram
{
    UWORD program_number;
    UWORD virtual_major;
    UWORD virtual_minor;
    UWORD type;
    char program_string[64];
    char name[32];
};

struct HDHomeRunChannelScanResult
{
    char channel_string[64];
    ULONG frequency;
    BOOL signal_present;
    BOOL lock_supported;
    BOOL lock_unsupported;
    ULONG signal_strength;
    ULONG signal_to_noise_quality;
    ULONG symbol_error_quality;
    LONG program_count;
    struct HDHomeRunChannelScanProgram programs[HDHOMERUN_CHANNELSCAN_MAX_PROGRAMS];
};

#endif /* LIBRARIES_HDHOMERUN_H */
