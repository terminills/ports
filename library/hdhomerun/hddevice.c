/*
 * hddevice.c - Device control library functions
 *
 * Wires AROS library API to upstream libhdhomerun device functions.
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
#include <proto/exec.h>
#include <aros/libcall.h>
#include <string.h>
#include <stdio.h>

#include "hdhomerun_intern.h"
#include "hdhomerun.h"

AROS_LH1(ULONG, HDDeviceGetID,
    AROS_LHA(APTR, device, A0),
    LIBBASETYPEPTR, LIBBASE, 10, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    if (!device) return 0;

    /* device may be a discover2_device_t or a device_t — check context */
    /* For discover results, use discover2 API */
    return (ULONG)hdhomerun_discover2_device_get_device_id(
        (struct hdhomerun_discover2_device_t *)device);

    AROS_LIBFUNC_EXIT
}

AROS_LH1(CONST_STRPTR, HDDeviceGetIPAddress,
    AROS_LHA(APTR, device, A0),
    LIBBASETYPEPTR, LIBBASE, 11, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    struct hdhomerun_discover2_device_if_t *dif;

    if (!device) return NULL;

    dif = hdhomerun_discover2_iter_device_if_first(
        (struct hdhomerun_discover2_device_t *)device);
    if (!dif) return NULL;

    return (CONST_STRPTR)hdhomerun_discover2_device_if_get_base_url(dif);

    AROS_LIBFUNC_EXIT
}

AROS_LH1(CONST_STRPTR, HDDeviceGetBaseURL,
    AROS_LHA(APTR, device, A0),
    LIBBASETYPEPTR, LIBBASE, 12, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    struct hdhomerun_discover2_device_if_t *dif;

    if (!device) return NULL;

    dif = hdhomerun_discover2_iter_device_if_first(
        (struct hdhomerun_discover2_device_t *)device);
    if (!dif) return NULL;

    return (CONST_STRPTR)hdhomerun_discover2_device_if_get_base_url(dif);

    AROS_LIBFUNC_EXIT
}

AROS_LH1(CONST_STRPTR, HDDeviceGetLineupURL,
    AROS_LHA(APTR, device, A0),
    LIBBASETYPEPTR, LIBBASE, 13, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    struct hdhomerun_discover2_device_if_t *dif;

    if (!device) return NULL;

    dif = hdhomerun_discover2_iter_device_if_first(
        (struct hdhomerun_discover2_device_t *)device);
    if (!dif) return NULL;

    return (CONST_STRPTR)hdhomerun_discover2_device_if_get_lineup_url(dif);

    AROS_LIBFUNC_EXIT
}

AROS_LH1(UBYTE, HDDeviceGetTunerCount,
    AROS_LHA(APTR, device, A0),
    LIBBASETYPEPTR, LIBBASE, 14, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    if (!device) return 0;

    return (UBYTE)hdhomerun_discover2_device_get_tuner_count(
        (struct hdhomerun_discover2_device_t *)device);

    AROS_LIBFUNC_EXIT
}

AROS_LH1(BOOL, HDDeviceIsTuner,
    AROS_LHA(APTR, device, A0),
    LIBBASETYPEPTR, LIBBASE, 15, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    if (!device) return FALSE;

    return hdhomerun_discover2_device_is_type(
        (struct hdhomerun_discover2_device_t *)device,
        HDHOMERUN_DEVICE_TYPE_TUNER) ? TRUE : FALSE;

    AROS_LIBFUNC_EXIT
}

AROS_LH1(APTR, HDDeviceNext,
    AROS_LHA(APTR, device, A0),
    LIBBASETYPEPTR, LIBBASE, 16, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    if (!device) return NULL;

    return (APTR)hdhomerun_discover2_iter_device_next(
        (struct hdhomerun_discover2_device_t *)device);

    AROS_LIBFUNC_EXIT
}

AROS_LH3(APTR, HDDeviceCreate,
    AROS_LHA(ULONG, deviceID, D0),
    AROS_LHA(ULONG, ip, D1),
    AROS_LHA(UBYTE, tuner, D2),
    LIBBASETYPEPTR, LIBBASE, 17, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    struct hdhomerun_device_t *hd;

    D(bug("[HDHomeRun] HDDeviceCreate(0x%08x, 0x%08x, %d)\n", deviceID, ip, tuner));

    hd = hdhomerun_device_create((uint32_t)deviceID, (uint32_t)ip,
                                  (unsigned int)tuner, NULL);
    if (!hd) {
        D(bug("[HDHomeRun] hdhomerun_device_create failed\n"));
        return NULL;
    }

    D(bug("[HDHomeRun] device object %p\n", hd));
    return (APTR)hd;

    AROS_LIBFUNC_EXIT
}

AROS_LH1(void, HDDeviceDestroy,
    AROS_LHA(APTR, device, A0),
    LIBBASETYPEPTR, LIBBASE, 18, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    D(bug("[HDHomeRun] HDDeviceDestroy(%p)\n", device));

    if (device)
        hdhomerun_device_destroy((struct hdhomerun_device_t *)device);

    AROS_LIBFUNC_EXIT
}

AROS_LH2(LONG, HDDeviceTuneChannel,
    AROS_LHA(APTR, device, A0),
    AROS_LHA(CONST_STRPTR, channel, A1),
    LIBBASETYPEPTR, LIBBASE, 19, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    D(bug("[HDHomeRun] HDDeviceTuneChannel(%p, '%s')\n", device, channel));

    if (!device || !channel)
        return -1;

    return (LONG)hdhomerun_device_set_tuner_channel(
        (struct hdhomerun_device_t *)device, (const char *)channel);

    AROS_LIBFUNC_EXIT
}

AROS_LH3(LONG, HDDeviceGetTunerStatus,
    AROS_LHA(APTR, device, A0),
    AROS_LHA(STRPTR, buffer, A1),
    AROS_LHA(ULONG, bufsize, D0),
    LIBBASETYPEPTR, LIBBASE, 20, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    struct hdhomerun_tuner_status_t status;
    char *status_str = NULL;
    int ret;

    if (!device)
        return -1;

    ret = hdhomerun_device_get_tuner_status(
        (struct hdhomerun_device_t *)device, &status_str, &status);

    if (ret >= 0 && buffer && bufsize > 0 && status_str) {
        strncpy((char *)buffer, status_str, bufsize - 1);
        ((char *)buffer)[bufsize - 1] = 0;
    }

    return (LONG)ret;

    AROS_LIBFUNC_EXIT
}

AROS_LH4(LONG, HDDeviceGetVar,
    AROS_LHA(APTR, device, A0),
    AROS_LHA(CONST_STRPTR, name, A1),
    AROS_LHA(STRPTR, buffer, A2),
    AROS_LHA(ULONG, bufsize, D0),
    LIBBASETYPEPTR, LIBBASE, 21, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    char *pvalue = NULL;
    char *perror = NULL;
    int ret;

    if (!device || !name)
        return -1;

    ret = hdhomerun_device_get_var(
        (struct hdhomerun_device_t *)device,
        (const char *)name, &pvalue, &perror);

    if (ret >= 0 && buffer && bufsize > 0 && pvalue) {
        strncpy((char *)buffer, pvalue, bufsize - 1);
        ((char *)buffer)[bufsize - 1] = 0;
    }

    return (LONG)ret;

    AROS_LIBFUNC_EXIT
}

AROS_LH3(LONG, HDDeviceSetVar,
    AROS_LHA(APTR, device, A0),
    AROS_LHA(CONST_STRPTR, name, A1),
    AROS_LHA(CONST_STRPTR, value, A2),
    LIBBASETYPEPTR, LIBBASE, 22, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    if (!device || !name || !value)
        return -1;

    return (LONG)hdhomerun_device_set_var(
        (struct hdhomerun_device_t *)device,
        (const char *)name, (const char *)value, NULL, NULL);

    AROS_LIBFUNC_EXIT
}

AROS_LH2(CONST_STRPTR, HDDeviceGetStreamURL,
    AROS_LHA(APTR, device, A0),
    AROS_LHA(CONST_STRPTR, channel, A1),
    LIBBASETYPEPTR, LIBBASE, 23, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    static char url[256];
    uint32_t ip;

    D(bug("[HDHomeRun] HDDeviceGetStreamURL(%p, '%s')\n", device, channel));

    if (!device || !channel)
        return NULL;

    ip = hdhomerun_device_get_device_ip(
        (struct hdhomerun_device_t *)device);

    snprintf(url, sizeof(url), "http://%u.%u.%u.%u:5004/auto/v%s",
        (ip >> 24) & 0xFF, (ip >> 16) & 0xFF,
        (ip >> 8) & 0xFF, ip & 0xFF,
        (const char *)channel);

    return (CONST_STRPTR)url;

    AROS_LIBFUNC_EXIT
}
