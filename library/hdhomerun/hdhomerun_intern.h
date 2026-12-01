/*
 * hdhomerun_intern.h - Internal library definitions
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

#ifndef HDHOMERUN_INTERN_H
#define HDHOMERUN_INTERN_H

#include <exec/types.h>
#include <exec/libraries.h>
#include <libraries/hdhomerun.h>
#include <proto/exec.h>
#include <aros/debug.h>
#include <aros/libcall.h>
#include <aros/symbolsets.h>

struct HDHomeRunBase
{
    struct Library hd_Library;
    struct Library *hd_BSDSocketBase;
};

#include LC_LIBDEFS_FILE

/* Wrapper structures for libhdhomerun types */
struct HDHomeRun_Discover
{
    APTR hd_discover;  /* struct hdhomerun_discover_t * */
};

struct HDHomeRun_Device
{
    APTR hd_device;    /* struct hdhomerun_device_t * */
};

/* Internal function prototypes */
BOOL hdhomerun_os_init(void);
void hdhomerun_os_exit(void);

#endif /* HDHOMERUN_INTERN_H */
