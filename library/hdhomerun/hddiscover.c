/*
 * hddiscover.c - Device discovery library functions
 *
 * Wires AROS library API to upstream libhdhomerun discover functions.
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

#include "hdhomerun_intern.h"
#include "hdhomerun.h"

AROS_LH0(APTR, HDDiscover,
    LIBBASETYPEPTR, LIBBASE, 6, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    struct hdhomerun_discover_t *ds;

    D(bug("[HDHomeRun] HDDiscover()\n"));

    ds = hdhomerun_discover_create(NULL);
    if (!ds) {
        D(bug("[HDHomeRun] hdhomerun_discover_create failed\n"));
        return NULL;
    }

    D(bug("[HDHomeRun] discover object %p\n", ds));
    return (APTR)ds;

    AROS_LIBFUNC_EXIT
}

AROS_LH1(void, HDDiscoverDestroy,
    AROS_LHA(APTR, discover, A0),
    LIBBASETYPEPTR, LIBBASE, 7, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    D(bug("[HDHomeRun] HDDiscoverDestroy(%p)\n", discover));

    if (discover)
        hdhomerun_discover_destroy((struct hdhomerun_discover_t *)discover);

    AROS_LIBFUNC_EXIT
}

AROS_LH2(LONG, HDDiscoverFindDevices,
    AROS_LHA(APTR, discover, A0),
    AROS_LHA(ULONG, flags, D0),
    LIBBASETYPEPTR, LIBBASE, 8, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    uint32_t device_types[1];
    int ret;

    D(bug("[HDHomeRun] HDDiscoverFindDevices(%p, 0x%08x)\n", discover, flags));

    if (!discover)
        return -1;

    device_types[0] = HDHOMERUN_DEVICE_TYPE_TUNER;

    if (flags == 0)
        flags = HDHOMERUN_DISCOVER_FLAGS_IPV4_GENERAL;

    ret = hdhomerun_discover2_find_devices_broadcast(
        (struct hdhomerun_discover_t *)discover,
        flags, device_types, 1);

    D(bug("[HDHomeRun] discover broadcast returned %d\n", ret));
    return (LONG)ret;

    AROS_LIBFUNC_EXIT
}

AROS_LH1(APTR, HDDiscoverFirstDevice,
    AROS_LHA(APTR, discover, A0),
    LIBBASETYPEPTR, LIBBASE, 9, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    D(bug("[HDHomeRun] HDDiscoverFirstDevice(%p)\n", discover));

    if (!discover)
        return NULL;

    return (APTR)hdhomerun_discover2_iter_device_first(
        (struct hdhomerun_discover_t *)discover);

    AROS_LIBFUNC_EXIT
}

AROS_LH2(LONG, HDDiscoverFindDevicesTargeted,
    AROS_LHA(APTR, discover, A0),
    AROS_LHA(ULONG, ip, D0),
    LIBBASETYPEPTR, LIBBASE, 28, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    struct sockaddr_in target;
    uint32_t device_types[1];
    int ret;

    D(bug("[HDHomeRun] HDDiscoverFindDevicesTargeted(%p, 0x%08x)\n",
        discover, ip));

    if (!discover || !ip)
        return -1;

    memset(&target, 0, sizeof(target));
    target.sin_family = AF_INET;
    target.sin_addr.s_addr = htonl((uint32_t)ip);
    device_types[0] = HDHOMERUN_DEVICE_TYPE_TUNER;

    ret = hdhomerun_discover2_find_devices_targeted(
        (struct hdhomerun_discover_t *)discover,
        (const struct sockaddr *)&target, device_types, 1);

    D(bug("[HDHomeRun] targeted discovery returned %d\n", ret));
    return (LONG)ret;

    AROS_LIBFUNC_EXIT
}
