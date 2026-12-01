/*
 * hdhomerun_sock_compat.c - Compatibility shims for missing bsdsocket functions
 *
 * AROS bsdsocket.library doesn't have inet_pton/inet_ntop/getaddrinfo
 * Provide minimal implementations for IPv4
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

#include "hdhomerun_os_aros.h"

#ifdef AROS_BUILD

#include <proto/bsdsocket.h>

/* Use bsdsocket.library wrapper macros */
#include "hdhomerun_socketbase.h"

#define Inet_Addr(a) __inet_addr_WB(SocketBase, (a))
#ifdef Inet_NtoA
#undef Inet_NtoA
#endif
#define Inet_NtoA(a) __Inet_NtoA_WB(SocketBase, (a))
#define GetHostByName(a) __gethostbyname_WB(SocketBase, (a))

/* Simple inet_pton for IPv4 only */
int inet_pton(int af, const char *src, void *dst)
{
    if (af != AF_INET) {
        return -1;  /* IPv6 not supported */
    }
    
    /* Use AROS Inet_Addr */
    uint32_t addr = Inet_Addr((char *)src);
    if (addr == INADDR_NONE && strcmp(src, "255.255.255.255") != 0) {
        return 0;  /* Invalid */
    }
    
    memcpy(dst, &addr, sizeof(uint32_t));
    return 1;  /* Success */
}

/* Simple inet_ntop for IPv4 only */
const char *inet_ntop(int af, const void *src, char *dst, socklen_t size)
{
    if (af != AF_INET || size < 16) {
        return NULL;
    }
    
    uint32_t addr;
    memcpy(&addr, src, sizeof(uint32_t));
    
    /* Use AROS Inet_NtoA */
    char *result = Inet_NtoA(addr);
    if (!result) {
        return NULL;
    }
    
    strncpy(dst, result, size - 1);
    dst[size - 1] = '\0';
    return dst;
}

/* Stub for if_nametoindex - return 0 (no scope ID support) */
unsigned int if_nametoindex(const char *ifname)
{
    (void)ifname;
    return 0;
}

/* Simple getaddrinfo for IPv4 hostname resolution */
int getaddrinfo(const char *node, const char *service,
                const struct addrinfo *hints, struct addrinfo **res)
{
    struct hostent *he;
    struct addrinfo *ai;
    struct sockaddr_in *sin;
    
    (void)service;
    (void)hints;
    
    /* Use AROS GetHostByName */
    he = GetHostByName((char *)node);
    if (!he) {
        return -1;
    }
    
    /* Allocate addrinfo */
    ai = (struct addrinfo *)calloc(1, sizeof(struct addrinfo) + sizeof(struct sockaddr_in));
    if (!ai) {
        return -1;
    }
    
    sin = (struct sockaddr_in *)(ai + 1);
    sin->sin_family = AF_INET;
    memcpy(&sin->sin_addr, he->h_addr_list[0], sizeof(struct in_addr));
    
    ai->ai_family = AF_INET;
    ai->ai_socktype = SOCK_STREAM;
    ai->ai_addrlen = sizeof(struct sockaddr_in);
    ai->ai_addr = (struct sockaddr *)sin;
    
    *res = ai;
    return 0;
}

void freeaddrinfo(struct addrinfo *res)
{
    free(res);
}

#endif /* AROS_BUILD */
