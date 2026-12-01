/*
 * hdhomerun_init.c - Library initialisation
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

#include <exec/libraries.h>
#include <proto/exec.h>
#include <aros/symbolsets.h>

#include <proto/hdhomerun.h>

#include "hdhomerun_intern.h"
#include "hdhomerun_socketbase.h"

struct Library *hdhomerun_socketbase(void)
{
    return ((struct HDHomeRunBase *)__aros_getbase_HDHomeRunBase())->hd_BSDSocketBase;
}

static int GM_UNIQUENAME(Init)(LIBBASETYPEPTR LIBBASE)
{
    return hdhomerun_os_init();
}

static int GM_UNIQUENAME(Open)(LIBBASETYPEPTR LIBBASE)
{
    LIBBASE->hd_BSDSocketBase = NULL;

    return TRUE;
}

static int GM_UNIQUENAME(Expunge)(LIBBASETYPEPTR LIBBASE)
{
    hdhomerun_os_exit();

    return TRUE;
}

ADD2INITLIB(GM_UNIQUENAME(Init), 0)
ADD2OPENLIB(GM_UNIQUENAME(Open), 0)
ADD2EXPUNGELIB(GM_UNIQUENAME(Expunge), 0)
