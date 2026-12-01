/*
 * AROS ABI wrappers for the libhdhomerun channel scanner.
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

#include <exec/types.h>
#include <aros/libcall.h>
#include <string.h>

#include "hdhomerun_intern.h"
#include "hdhomerun.h"

static void copy_scan_result(struct HDHomeRunChannelScanResult *dst,
    const struct hdhomerun_channelscan_result_t *src)
{
    int count;

    memset(dst, 0, sizeof(*dst));
    strncpy(dst->channel_string, src->channel_str,
        sizeof(dst->channel_string) - 1);
    dst->frequency = src->frequency;
    dst->signal_present = src->status.signal_present ? TRUE : FALSE;
    dst->lock_supported = src->status.lock_supported ? TRUE : FALSE;
    dst->lock_unsupported = src->status.lock_unsupported ? TRUE : FALSE;
    dst->signal_strength = src->status.signal_strength;
    dst->signal_to_noise_quality = src->status.signal_to_noise_quality;
    dst->symbol_error_quality = src->status.symbol_error_quality;

    count = src->program_count;
    if (count < 0)
        count = 0;
    if (count > HDHOMERUN_CHANNELSCAN_MAX_PROGRAMS)
        count = HDHOMERUN_CHANNELSCAN_MAX_PROGRAMS;
    dst->program_count = count;

    for (int i = 0; i < count; i++)
    {
        dst->programs[i].program_number = src->programs[i].program_number;
        dst->programs[i].virtual_major = src->programs[i].virtual_major;
        dst->programs[i].virtual_minor = src->programs[i].virtual_minor;
        dst->programs[i].type = src->programs[i].type;
        strncpy(dst->programs[i].program_string,
            src->programs[i].program_str,
            sizeof(dst->programs[i].program_string) - 1);
        strncpy(dst->programs[i].name, src->programs[i].name,
            sizeof(dst->programs[i].name) - 1);
    }
}

AROS_LH2(LONG, HDDeviceChannelScanStart,
    AROS_LHA(APTR, device, A0),
    AROS_LHA(CONST_STRPTR, channelmap, A1),
    LIBBASETYPEPTR, LIBBASE, 24, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    if (!device || !channelmap)
        return -1;

    return (LONG)hdhomerun_device_channelscan_init(
        (struct hdhomerun_device_t *)device, (const char *)channelmap);

    AROS_LIBFUNC_EXIT
}

AROS_LH2(LONG, HDDeviceChannelScanAdvance,
    AROS_LHA(APTR, device, A0),
    AROS_LHA(APTR, result, A1),
    LIBBASETYPEPTR, LIBBASE, 25, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    struct hdhomerun_channelscan_result_t native_result;
    int ret;

    if (!device || !result)
        return -1;

    ret = hdhomerun_device_channelscan_advance(
        (struct hdhomerun_device_t *)device, &native_result);
    if (ret > 0)
        copy_scan_result((struct HDHomeRunChannelScanResult *)result,
            &native_result);
    return (LONG)ret;

    AROS_LIBFUNC_EXIT
}

AROS_LH2(LONG, HDDeviceChannelScanDetect,
    AROS_LHA(APTR, device, A0),
    AROS_LHA(APTR, result, A1),
    LIBBASETYPEPTR, LIBBASE, 26, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    struct HDHomeRunChannelScanResult *public_result =
        (struct HDHomeRunChannelScanResult *)result;
    struct hdhomerun_channelscan_result_t native_result;
    int ret;

    if (!device || !public_result)
        return -1;

    memset(&native_result, 0, sizeof(native_result));
    native_result.frequency = public_result->frequency;
    strncpy(native_result.channel_str, public_result->channel_string,
        sizeof(native_result.channel_str) - 1);

    ret = hdhomerun_device_channelscan_detect(
        (struct hdhomerun_device_t *)device, &native_result);
    if (ret > 0)
        copy_scan_result(public_result, &native_result);
    return (LONG)ret;

    AROS_LIBFUNC_EXIT
}

AROS_LH1(UBYTE, HDDeviceChannelScanProgress,
    AROS_LHA(APTR, device, A0),
    LIBBASETYPEPTR, LIBBASE, 27, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    if (!device)
        return 0;

    return (UBYTE)hdhomerun_device_channelscan_get_progress(
        (struct hdhomerun_device_t *)device);

    AROS_LIBFUNC_EXIT
}
