/*
 * hdhomerun_sock_aros_iflist.c - AROS network interface enumeration
 *
 * Uses bsdsocket.library to enumerate network interfaces for discovery
 *
 * Based on libhdhomerun hdhomerun_sock_getifaddrs.c,
 * Copyright (C) 2010-2022 Silicondust USA Inc. <www.silicondust.com>.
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

/* Don't include external libhdhomerun headers - they pull in POSIX */
#define _HDHOMERUN_OS_H_
#define _HDHOMERUN_SOCK_H_

#include "hdhomerun_os_aros.h"

#ifdef AROS_BUILD

#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <proto/bsdsocket.h>

#include "hdhomerun_socketbase.h"

/* Use the __*_WB wrapper functions directly since we're in library code */
/* Note: IoctlSocket and CloseSocket already defined by AROS, don't redefine */
#define Socket(a,b,c)      __socket_WB(SocketBase, (a), (b), (c))

/* Types from libhdhomerun - define locally to avoid pulling in POSIX headers */
typedef void (*hdhomerun_local_ip_info2_callback_t)(void *arg, uint32_t ifindex, const struct sockaddr *local_ip, uint8_t cidr);

struct hdhomerun_local_ip_info_t {
    uint32_t ip_addr;
    uint32_t subnet_mask;
};

/* Helper: Convert subnet mask to CIDR notation */
static uint8_t hdhomerun_local_ip_netmask_to_cidr(uint8_t *subnet_mask, size_t len)
{
    uint8_t result = 0;
    uint8_t *ptr = subnet_mask;
    uint8_t *end = subnet_mask + len;
    
    while (ptr < end) {
        uint8_t c = *ptr++;
        if (c == 0xFF) {
            result += 8;
            continue;
        }

        while (c & 0x80) {
            result++;
            c <<= 1;
        }

        break;
    }

    return result;
}

/*
 * SIOCGIFCONF entries are variable length on a BSD stack: an address longer
 * than struct sockaddr (a link-level one) extends its entry.
 */
static struct ifreq *hdhomerun_ifconf_next(struct ifreq *item)
{
    size_t len = item->ifr_addr.sa_len;

    if (len < sizeof(struct sockaddr))
        len = sizeof(struct sockaddr);

    return (struct ifreq *)((char *)item + sizeof(item->ifr_name) + len);
}

/* Enumerate local IP addresses - IPv4 only for now */
bool hdhomerun_local_ip_info2(int af, hdhomerun_local_ip_info2_callback_t callback, void *callback_arg)
{
    /* For AROS, we'll use SIOCGIFCONF to get interface list */
    int sock;
    struct ifconf ifc;
    char buf[4096];
    struct ifreq *item, *end;
    uint32_t ifindex = 0;

    /* Only support IPv4 for now */
    if (af != AF_INET && af != AF_UNSPEC)
        return false;

    sock = Socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0)
        return false;

    /* Get interface list */
    ifc.ifc_len = sizeof(buf);
    ifc.ifc_buf = buf;
    
    if (IoctlSocket(sock, SIOCGIFCONF, (char *)&ifc) < 0) {
        CloseSocket(sock);
        return false;
    }

    /* Iterate through interfaces */
    item = ifc.ifc_req;
    end = (struct ifreq *)((char *)ifc.ifc_req + ifc.ifc_len);

    for (; item < end; item = hdhomerun_ifconf_next(item)) {
        struct sockaddr_in *addr_in;
        struct ifreq flags_req, netmask_req;

        ifindex++;

        /* Skip non-IPv4 */
        if (item->ifr_addr.sa_family != AF_INET)
            continue;

        addr_in = (struct sockaddr_in *)&item->ifr_addr;

        /* Get interface flags */
        strcpy(flags_req.ifr_name, item->ifr_name);
        if (IoctlSocket(sock, SIOCGIFFLAGS, (char *)&flags_req) < 0)
            continue;

        /* Skip loopback, point-to-point, and down interfaces */
        if (flags_req.ifr_flags & IFF_LOOPBACK)
            continue;
        if (flags_req.ifr_flags & IFF_POINTOPOINT)
            continue;
        if (!(flags_req.ifr_flags & IFF_UP))
            continue;

        /* Get netmask */
        strcpy(netmask_req.ifr_name, item->ifr_name);
        if (IoctlSocket(sock, SIOCGIFNETMASK, (char *)&netmask_req) < 0)
            continue;

        struct sockaddr_in *netmask_in = (struct sockaddr_in *)&netmask_req.ifr_addr;
        uint8_t cidr = hdhomerun_local_ip_netmask_to_cidr(
            (uint8_t *)&netmask_in->sin_addr.s_addr, 4);

        /* Build sockaddr for the callback */
        struct sockaddr_in local_ip;
        memset(&local_ip, 0, sizeof(local_ip));
        local_ip.sin_family = AF_INET;
        local_ip.sin_addr = addr_in->sin_addr;
        callback(callback_arg, ifindex, (const struct sockaddr *)&local_ip, cidr);
    }

    CloseSocket(sock);
    return true;
}

/* Legacy IPv4-only function */
int hdhomerun_local_ip_info(struct hdhomerun_local_ip_info_t ip_info_list[], int max_count)
{
    /* Simple wrapper - get IPv4 addresses only */
    int count = 0;
    int sock;
    struct ifconf ifc;
    char buf[4096];
    struct ifreq *item, *end;

    sock = Socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0)
        return 0;

    ifc.ifc_len = sizeof(buf);
    ifc.ifc_buf = buf;
    
    if (IoctlSocket(sock, SIOCGIFCONF, (char *)&ifc) < 0) {
        CloseSocket(sock);
        return 0;
    }

    item = ifc.ifc_req;
    end = (struct ifreq *)((char *)ifc.ifc_req + ifc.ifc_len);

    for (; item < end && count < max_count; item = hdhomerun_ifconf_next(item)) {
        struct sockaddr_in *addr_in;
        struct ifreq flags_req, netmask_req;

        if (item->ifr_addr.sa_family != AF_INET)
            continue;

        addr_in = (struct sockaddr_in *)&item->ifr_addr;

        /* Get flags */
        strcpy(flags_req.ifr_name, item->ifr_name);
        if (IoctlSocket(sock, SIOCGIFFLAGS, (char *)&flags_req) < 0)
            continue;

        if (flags_req.ifr_flags & IFF_LOOPBACK)
            continue;
        if (!(flags_req.ifr_flags & IFF_UP))
            continue;

        /* Get netmask */
        strcpy(netmask_req.ifr_name, item->ifr_name);
        if (IoctlSocket(sock, SIOCGIFNETMASK, (char *)&netmask_req) < 0)
            continue;

        struct sockaddr_in *netmask_in = (struct sockaddr_in *)&netmask_req.ifr_addr;

        /* Store in list */
        ip_info_list[count].ip_addr = ntohl(addr_in->sin_addr.s_addr);
        ip_info_list[count].subnet_mask = ntohl(netmask_in->sin_addr.s_addr);
        count++;
    }

    CloseSocket(sock);
    return count;
}

#endif /* AROS_BUILD */
