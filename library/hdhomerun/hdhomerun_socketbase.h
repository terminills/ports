/*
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

#ifndef HDHOMERUN_SOCKETBASE_H
#define HDHOMERUN_SOCKETBASE_H

#include <exec/libraries.h>

/*
 * bsdsocket.library bases belong to the task that opened them, so each
 * opener of hdhomerun.library carries the one it passed to HDInitNetwork().
 */
struct Library *hdhomerun_socketbase(void);

#define SocketBase hdhomerun_socketbase()

#endif /* HDHOMERUN_SOCKETBASE_H */
