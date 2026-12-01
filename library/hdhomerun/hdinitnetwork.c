/*
 * hdinitnetwork.c - Network initialization
 *
 * The client must open bsdsocket.library (per-task in AROS) and
 * pass its SocketBase here before using any discovery/device functions.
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

#include <proto/hdhomerun.h>

#include "hdhomerun_intern.h"

AROS_LH1(BOOL, HDInitNetwork,
    AROS_LHA(APTR, socketBase, A0),
    LIBBASETYPEPTR, LIBBASE, 5, HDHomeRun)
{
    AROS_LIBFUNC_INIT

    D(bug("[HDHomeRun] HDInitNetwork(%p) task=%p\n", socketBase, FindTask(NULL)));

    if (!socketBase) {
        D(bug("[HDHomeRun] NULL SocketBase!\n"));
        return FALSE;
    }

    ((struct HDHomeRunBase *)__aros_getbase_HDHomeRunBase())->hd_BSDSocketBase =
        (struct Library *)socketBase;

    D(bug("[HDHomeRun] Network initialized with SocketBase %p\n", socketBase));
    return TRUE;

    AROS_LIBFUNC_EXIT
}
