/*
 * hdhomerun_sock_aros.c - AROS bsdsocket.library implementation
 *
 * Port of libhdhomerun socket layer to AROS bsdsocket.library
 * Replaces hdhomerun_sock_posix.c for AROS builds
 *
 * Based on libhdhomerun hdhomerun_sock_posix.c,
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

#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/errno.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <proto/bsdsocket.h>
#include <proto/exec.h>
#include <bsdsocket/socketbasetags.h>

#include "hdhomerun_socketbase.h"

/* Use the __*_WB wrapper functions directly since we're in library code */
#define Socket(a,b,c)      __socket_WB(SocketBase, (a), (b), (c))
#define Bind(a,b,c)        __bind_WB(SocketBase, (a), (b), (c))
#define Connect(a,b,c)     __connect_WB(SocketBase, (a), (b), (c))
#define Send(a,b,c,d)      __send_WB(SocketBase, (a), (b), (c), (d))
#define Recv(a,b,c,d)      __recv_WB(SocketBase, (a), (b), (c), (d))
#define SendTo(a,b,c,d,e,f) __sendto_WB(SocketBase, (a), (b), (c), (d), (e), (f))
#define RecvFrom(a,b,c,d,e,f) __recvfrom_WB(SocketBase, (a), (b), (c), (d), (e), (f))
#define SetSockOpt(a,b,c,d,e) __setsockopt_WB(SocketBase, (a), (b), (c), (d), (e))
#define GetSockOpt(a,b,c,d,e) __getsockopt_WB(SocketBase, (a), (b), (c), (d), (e))
#define GetSockName(a,b,c) __getsockname_WB(SocketBase, (a), (b), (c))
#define ShutdownSocket(a,b) __shutdown_WB(SocketBase, (a), (b))

/* AROS may not have all IPv6 socket options defined */
#ifndef IPV6_UNICAST_HOPS
#define IPV6_UNICAST_HOPS 16
#endif
#ifndef IPV6_MULTICAST_HOPS
#define IPV6_MULTICAST_HOPS 18
#endif
#ifndef IPV6_MULTICAST_IF
#define IPV6_MULTICAST_IF 17
#endif
#ifndef IP_MULTICAST_TTL
#define IP_MULTICAST_TTL 33
#endif
#ifndef IP_ADD_MEMBERSHIP
#define IP_ADD_MEMBERSHIP 12
#endif
#ifndef IP_DROP_MEMBERSHIP
#define IP_DROP_MEMBERSHIP 13
#endif

/* AROS bsdsocket.library doesn't define struct ip_mreq */
#ifndef HAVE_STRUCT_IP_MREQ
struct ip_mreq {
    struct in_addr imr_multiaddr;  /* IP multicast address of group */
    struct in_addr imr_interface;  /* local IP address of interface */
};
#define HAVE_STRUCT_IP_MREQ
#endif

/* Forward declarations */
bool hdhomerun_sock_getaddrinfo_addr_ex(int af, const char *name, struct sockaddr_storage *result);

/* Socket structure */
struct hdhomerun_sock_t {
    int sock;
    int af;
    uint8_t ttl_set;
};

/* Forward declaration (non-static) */
void hdhomerun_sock_destroy(struct hdhomerun_sock_t *sock);

static int _one = 1;
static int _zero = 0;

static struct hdhomerun_sock_t *hdhomerun_sock_create_internal(int af, int protocol)
{
    struct hdhomerun_sock_t *sock = (struct hdhomerun_sock_t *)calloc(1, sizeof(struct hdhomerun_sock_t));
    if (!sock) {
        return NULL;
    }

    sock->af = af;

    /* Create socket */
    sock->sock = Socket(af, protocol, 0);
    if (sock->sock == -1) {
        free(sock);
        return NULL;
    }

    /* Set non-blocking */
    int nonblock = 1;
    if (IoctlSocket(sock->sock, FIONBIO, (char *)&nonblock) != 0) {
        hdhomerun_sock_destroy(sock);
        return NULL;
    }

    /* Set ipv6 only */
    if (af == AF_INET6) {
        int sock_opt_ipv6only = 1;
        SetSockOpt(sock->sock, IPPROTO_IPV6, IPV6_V6ONLY, (char *)&sock_opt_ipv6only, sizeof(sock_opt_ipv6only));
    }

    return sock;
}

struct hdhomerun_sock_t *hdhomerun_sock_create_udp_ex(int af)
{
    struct hdhomerun_sock_t *sock = hdhomerun_sock_create_internal(af, SOCK_DGRAM);
    if (!sock) {
        return NULL;
    }

    /* Allow broadcast */
    int sock_opt = 1;
    SetSockOpt(sock->sock, SOL_SOCKET, SO_BROADCAST, (char *)&sock_opt, sizeof(sock_opt));

    return sock;
}

struct hdhomerun_sock_t *hdhomerun_sock_create_tcp_ex(int af)
{
    return hdhomerun_sock_create_internal(af, SOCK_STREAM);
}

void hdhomerun_sock_destroy(struct hdhomerun_sock_t *sock)
{
    CloseSocket(sock->sock);
    free(sock);
}

void hdhomerun_sock_stop(struct hdhomerun_sock_t *sock)
{
    ShutdownSocket(sock->sock, SHUT_RDWR);
}

void hdhomerun_sock_set_send_buffer_size(struct hdhomerun_sock_t *sock, size_t size)
{
    int int_size = (int)size;
    SetSockOpt(sock->sock, SOL_SOCKET, SO_SNDBUF, (char *)&int_size, sizeof(int_size));
}

void hdhomerun_sock_set_recv_buffer_size(struct hdhomerun_sock_t *sock, size_t size)
{
    int int_size = (int)size;
    SetSockOpt(sock->sock, SOL_SOCKET, SO_RCVBUF, (char *)&int_size, sizeof(int_size));
}

void hdhomerun_sock_set_allow_reuse(struct hdhomerun_sock_t *sock)
{
    int sock_opt = 1;
    SetSockOpt(sock->sock, SOL_SOCKET, SO_REUSEADDR, (char *)&sock_opt, sizeof(sock_opt));
}

void hdhomerun_sock_set_ttl(struct hdhomerun_sock_t *sock, uint8_t ttl)
{
    if (sock->ttl_set == ttl) {
        return;
    }
    sock->ttl_set = ttl;

    int int_ttl = (int)ttl;

    if (sock->af == AF_INET6) {
        SetSockOpt(sock->sock, IPPROTO_IPV6, IPV6_UNICAST_HOPS, (char *)&int_ttl, sizeof(int_ttl));
        SetSockOpt(sock->sock, IPPROTO_IPV6, IPV6_MULTICAST_HOPS, (char *)&int_ttl, sizeof(int_ttl));
        return;
    }

    if (sock->af == AF_INET) {
        SetSockOpt(sock->sock, IPPROTO_IP, IP_TTL, (char *)&int_ttl, sizeof(int_ttl));
        SetSockOpt(sock->sock, IPPROTO_IP, IP_MULTICAST_TTL, (char *)&int_ttl, sizeof(int_ttl));
        return;
    }
}

void hdhomerun_sock_set_ipv4_onesbcast(struct hdhomerun_sock_t *sock, int v)
{
    /* Not needed: discovery sends to the subnet broadcast address */
}

void hdhomerun_sock_set_ipv6_multicast_ifindex(struct hdhomerun_sock_t *sock, uint32_t ifindex)
{
    if (sock->af != AF_INET6) {
        return;
    }

    unsigned int int_ifindex = (unsigned int)ifindex;
    SetSockOpt(sock->sock, IPPROTO_IPV6, IPV6_MULTICAST_IF, (char *)&int_ifindex, sizeof(int_ifindex));
}

int hdhomerun_sock_getlasterror(void)
{
    return Errno();
}

uint32_t hdhomerun_sock_getsockname_addr(struct hdhomerun_sock_t *sock)
{
    struct sockaddr_in sock_addr;
    socklen_t sockaddr_size = sizeof(sock_addr);
    
    if (GetSockName(sock->sock, (struct sockaddr *)&sock_addr, &sockaddr_size) != 0) {
        return 0;
    }
    if (sock_addr.sin_family != AF_INET) {
        return 0;
    }

    return ntohl(sock_addr.sin_addr.s_addr);
}

uint16_t hdhomerun_sock_getsockname_port(struct hdhomerun_sock_t *sock)
{
    if (sock->af == AF_INET6) {
        struct sockaddr_in6 sock_addr;
        socklen_t sockaddr_size = sizeof(sock_addr);
        if (GetSockName(sock->sock, (struct sockaddr *)&sock_addr, &sockaddr_size) != 0) {
            return 0;
        }
        return ntohs(sock_addr.sin6_port);
    }

    if (sock->af == AF_INET) {
        struct sockaddr_in sock_addr;
        socklen_t sockaddr_size = sizeof(sock_addr);
        if (GetSockName(sock->sock, (struct sockaddr *)&sock_addr, &sockaddr_size) != 0) {
            return 0;
        }
        return ntohs(sock_addr.sin_port);
    }

    return 0;
}

bool hdhomerun_sock_bind(struct hdhomerun_sock_t *sock, uint32_t local_addr, uint16_t local_port, bool allow_reuse)
{
    struct sockaddr_in sock_addr;
    memset(&sock_addr, 0, sizeof(sock_addr));
    sock_addr.sin_family = AF_INET;
    sock_addr.sin_addr.s_addr = htonl(local_addr);
    sock_addr.sin_port = htons(local_port);

    if (allow_reuse) {
        hdhomerun_sock_set_allow_reuse(sock);
    }

    if (Bind(sock->sock, (struct sockaddr *)&sock_addr, sizeof(sock_addr)) != 0) {
        return false;
    }

    return true;
}

bool hdhomerun_sock_connect(struct hdhomerun_sock_t *sock, uint32_t remote_addr, uint16_t remote_port, uint64_t timeout)
{
    struct sockaddr_in sock_addr;
    memset(&sock_addr, 0, sizeof(sock_addr));
    sock_addr.sin_family = AF_INET;
    sock_addr.sin_addr.s_addr = htonl(remote_addr);
    sock_addr.sin_port = htons(remote_port);

    if (Connect(sock->sock, (struct sockaddr *)&sock_addr, sizeof(sock_addr)) == 0) {
        return true;
    }

    int err = Errno();
    if ((err != EINPROGRESS) && (err != EWOULDBLOCK)) {
        return false;
    }

    /* Wait for connect with timeout using WaitSelect */
    struct timeval tv;
    tv.tv_sec = (long)(timeout / 1000);
    tv.tv_usec = (long)((timeout % 1000) * 1000);

    fd_set write_fds;
    FD_ZERO(&write_fds);
    FD_SET(sock->sock, &write_fds);

    if (WaitSelect(sock->sock + 1, NULL, &write_fds, NULL, &tv, NULL) <= 0) {
        return false;
    }

    int sock_error = 0;
    socklen_t sock_error_size = sizeof(sock_error);
    if (GetSockOpt(sock->sock, SOL_SOCKET, SO_ERROR, (char *)&sock_error, &sock_error_size) != 0) {
        return false;
    }

    return (sock_error == 0);
}

bool hdhomerun_sock_send(struct hdhomerun_sock_t *sock, const void *data, size_t length, uint64_t timeout)
{
    uint64_t stop_time = getcurrenttime() + timeout;
    const uint8_t *ptr = (const uint8_t *)data;
    size_t remaining = length;

    while (remaining > 0) {
        /* Send data */
        int ret = Send(sock->sock, (char *)ptr, (int)remaining, 0);
        if (ret > 0) {
            ptr += ret;
            remaining -= ret;
            continue;
        }

        /* Error or would block */
        int err = Errno();
        if ((err != EINPROGRESS) && (err != EWOULDBLOCK) && (err != EAGAIN)) {
            return false;
        }

        /* Wait for socket ready with timeout */
        int64_t time_remaining = (int64_t)(stop_time - getcurrenttime());
        if (time_remaining <= 0) {
            return false;
        }

        struct timeval tv;
        tv.tv_sec = (long)(time_remaining / 1000);
        tv.tv_usec = (long)((time_remaining % 1000) * 1000);

        fd_set write_fds;
        FD_ZERO(&write_fds);
        FD_SET(sock->sock, &write_fds);

        if (WaitSelect(sock->sock + 1, NULL, &write_fds, NULL, &tv, NULL) <= 0) {
            return false;
        }
    }

    return true;
}

bool hdhomerun_sock_recv(struct hdhomerun_sock_t *sock, void *data, size_t *length, uint64_t timeout)
{
    uint64_t stop_time = getcurrenttime() + timeout;

    while (1) {
        int ret = Recv(sock->sock, (char *)data, (int)*length, 0);
        if (ret > 0) {
            *length = (size_t)ret;
            return true;
        }
        if (ret == 0) {
            return false;
        }

        int err = Errno();
        if ((err != EINPROGRESS) && (err != EWOULDBLOCK) && (err != EAGAIN)) {
            return false;
        }

        int64_t time_remaining = (int64_t)(stop_time - getcurrenttime());
        if (time_remaining <= 0) {
            return false;
        }

        struct timeval tv;
        tv.tv_sec = (long)(time_remaining / 1000);
        tv.tv_usec = (long)((time_remaining % 1000) * 1000);

        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(sock->sock, &read_fds);

        if (WaitSelect(sock->sock + 1, &read_fds, NULL, NULL, &tv, NULL) <= 0) {
            return false;
        }
    }
}

bool hdhomerun_sock_sendto(struct hdhomerun_sock_t *sock, uint32_t remote_addr, uint16_t remote_port, const void *data, size_t length, uint64_t timeout)
{
    struct sockaddr_in sock_addr;
    memset(&sock_addr, 0, sizeof(sock_addr));
    sock_addr.sin_family = AF_INET;
    sock_addr.sin_addr.s_addr = htonl(remote_addr);
    sock_addr.sin_port = htons(remote_port);

    uint64_t stop_time = getcurrenttime() + timeout;

    while (1) {
        int ret = SendTo(sock->sock, (char *)data, (int)length, 0, (struct sockaddr *)&sock_addr, sizeof(sock_addr));
        if (ret >= (int)length) {
            return true;
        }

        int err = Errno();
        if ((err != EINPROGRESS) && (err != EWOULDBLOCK) && (err != EAGAIN)) {
            return false;
        }

        int64_t time_remaining = (int64_t)(stop_time - getcurrenttime());
        if (time_remaining <= 0) {
            return false;
        }

        struct timeval tv;
        tv.tv_sec = (long)(time_remaining / 1000);
        tv.tv_usec = (long)((time_remaining % 1000) * 1000);

        fd_set write_fds;
        FD_ZERO(&write_fds);
        FD_SET(sock->sock, &write_fds);

        if (WaitSelect(sock->sock + 1, NULL, &write_fds, NULL, &tv, NULL) <= 0) {
            return false;
        }
    }
}

bool hdhomerun_sock_recvfrom(struct hdhomerun_sock_t *sock, uint32_t *remote_addr, uint16_t *remote_port, void *data, size_t *length, uint64_t timeout)
{
    struct sockaddr_in sock_addr;
    socklen_t sock_addr_size;
    uint64_t stop_time = getcurrenttime() + timeout;

    while (1) {
        memset(&sock_addr, 0, sizeof(sock_addr));
        sock_addr_size = sizeof(sock_addr);
        int ret = RecvFrom(sock->sock, (char *)data, (int)*length, 0, (struct sockaddr *)&sock_addr, &sock_addr_size);
        if (ret > 0) {
            *remote_addr = ntohl(sock_addr.sin_addr.s_addr);
            *remote_port = ntohs(sock_addr.sin_port);
            *length = (size_t)ret;
            return true;
        }

        int err = Errno();
        if ((err != EINPROGRESS) && (err != EWOULDBLOCK) && (err != EAGAIN)) {
            return false;
        }

        int64_t time_remaining = (int64_t)(stop_time - getcurrenttime());
        if (time_remaining <= 0) {
            return false;
        }

        struct timeval tv;
        tv.tv_sec = (long)(time_remaining / 1000);
        tv.tv_usec = (long)((time_remaining % 1000) * 1000);

        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(sock->sock, &read_fds);

        if (WaitSelect(sock->sock + 1, &read_fds, NULL, NULL, &tv, NULL) <= 0) {
            return false;
        }
    }
}

struct hdhomerun_sock_t *hdhomerun_sock_create_udp(void)
{
    return hdhomerun_sock_create_udp_ex(AF_INET);
}

struct hdhomerun_sock_t *hdhomerun_sock_create_tcp(void)
{
    return hdhomerun_sock_create_tcp_ex(AF_INET);
}

#endif /* AROS_BUILD */

/* ===== Helper functions from hdhomerun_sock.c (IPv4 only) ===== */

bool hdhomerun_sock_sockaddr_is_addr(const struct sockaddr *addr)
{
if (addr->sa_family == AF_INET) {
struct sockaddr_in *addr_in = (struct sockaddr_in *)addr;
return (addr_in->sin_addr.s_addr != 0);
}
return false;  /* No IPv6 */
}

bool hdhomerun_sock_sockaddr_is_multicast(const struct sockaddr *ip_addr)
{
if (ip_addr->sa_family == AF_INET) {
struct sockaddr_in *ip_addr_in = (struct sockaddr_in *)ip_addr;
uint32_t addr = ntohl(ip_addr_in->sin_addr.s_addr);
return ((addr >= 0xE0000000) && (addr < 0xF0000000));
}
return false;  /* No IPv6 */
}

bool hdhomerun_sock_sockaddr_is_ipv4_localhost(const struct sockaddr *addr)
{
if (addr->sa_family == AF_INET) {
struct sockaddr_in *addr_in = (struct sockaddr_in *)addr;
uint32_t ip = ntohl(addr_in->sin_addr.s_addr);
return ((ip >> 24) == 127);
}
return false;
}

bool hdhomerun_sock_sockaddr_is_ipv4_autoip(const struct sockaddr *addr)
{
if (addr->sa_family == AF_INET) {
struct sockaddr_in *addr_in = (struct sockaddr_in *)addr;
uint32_t ip = ntohl(addr_in->sin_addr.s_addr);
return ((ip & 0xFFFF0000) == 0xA9FE0000);
}
return false;
}

bool hdhomerun_sock_sockaddr_is_ipv6_localhost(const struct sockaddr *addr)
{
return false;  /* No IPv6 */
}

bool hdhomerun_sock_sockaddr_is_ipv6_linklocal(const struct sockaddr *addr)
{
return false;  /* No IPv6 */
}

bool hdhomerun_sock_sockaddr_is_ipv6_global(const struct sockaddr *addr)
{
return false;  /* No IPv6 */
}

uint16_t hdhomerun_sock_sockaddr_get_port(const struct sockaddr *addr)
{
if (addr->sa_family == AF_INET) {
struct sockaddr_in *addr_in = (struct sockaddr_in *)addr;
return ntohs(addr_in->sin_port);
}
return 0;
}

void hdhomerun_sock_sockaddr_set_port(struct sockaddr *addr, uint16_t port)
{
if (addr->sa_family == AF_INET) {
struct sockaddr_in *addr_in = (struct sockaddr_in *)addr;
addr_in->sin_port = htons(port);
}
}

void hdhomerun_sock_sockaddr_copy(struct sockaddr_storage *result, const struct sockaddr *addr)
{
if (addr->sa_family == AF_INET) {
memcpy(result, addr, sizeof(struct sockaddr_in));
} else {
memset(result, 0, sizeof(struct sockaddr_storage));
}
}

void hdhomerun_sock_sockaddr_to_ip_str(char ip_str[64], const struct sockaddr *ip_addr, bool include_ipv6_scope_id)
{
(void)include_ipv6_scope_id;

if (ip_addr->sa_family == AF_INET) {
const struct sockaddr_in *ip_addr_in = (const struct sockaddr_in *)ip_addr;
inet_ntop(AF_INET, &ip_addr_in->sin_addr, ip_str, 64);
return;
}

strcpy(ip_str, "0.0.0.0");  /* No IPv6 */
}

bool hdhomerun_sock_ip_str_to_sockaddr(const char *ip_str, struct sockaddr_storage *result)
{
memset(result, 0, sizeof(struct sockaddr_storage));

struct sockaddr_in *result_in = (struct sockaddr_in *)result;
if (inet_pton(AF_INET, ip_str, &result_in->sin_addr) == 1) {
result_in->sin_family = AF_INET;
return true;
}

return false;  /* No IPv6 */
}

uint32_t hdhomerun_sock_getaddrinfo_addr(struct hdhomerun_sock_t *sock, const char *name)
{
(void)sock;
struct sockaddr_storage sock_addr;
if (!hdhomerun_sock_getaddrinfo_addr_ex(AF_INET, name, &sock_addr)) {
return 0;
}

struct sockaddr_in *sock_addr_in = (struct sockaddr_in *)&sock_addr;
return ntohl(sock_addr_in->sin_addr.s_addr);
}

bool hdhomerun_sock_getaddrinfo_addr_ex(int af, const char *name, struct sockaddr_storage *result)
{
if (af != AF_INET) {
return false;  /* No IPv6 */
}

/* Try as IP address first */
if (hdhomerun_sock_ip_str_to_sockaddr(name, result)) {
return true;
}

/* DNS lookup */
struct addrinfo *sock_info;
if (getaddrinfo(name, NULL, NULL, &sock_info) != 0) {
return false;
}

memcpy(result, sock_info->ai_addr, sock_info->ai_addrlen);
freeaddrinfo(sock_info);
return true;
}

bool hdhomerun_sock_getsockname_addr_ex(struct hdhomerun_sock_t *sock, struct sockaddr_storage *result)
{
socklen_t sockaddr_size = sizeof(struct sockaddr_storage);
if (GetSockName(sock->sock, (struct sockaddr *)result, &sockaddr_size) != 0) {
return false;
}
return true;
}

bool hdhomerun_sock_bind_ex(struct hdhomerun_sock_t *sock, const struct sockaddr *local_addr, bool allow_reuse)
{
    socklen_t addr_size = (local_addr->sa_family == AF_INET6) ? sizeof(struct sockaddr_in6) : sizeof(struct sockaddr_in);

    if (allow_reuse) {
        hdhomerun_sock_set_allow_reuse(sock);
    }

    if (Bind(sock->sock, (struct sockaddr *)local_addr, addr_size) != 0) {
        return false;
    }

    return true;
}

bool hdhomerun_sock_connect_ex(struct hdhomerun_sock_t *sock, const struct sockaddr *remote_addr, uint64_t timeout)
{
    socklen_t addr_size = (remote_addr->sa_family == AF_INET6) ? sizeof(struct sockaddr_in6) : sizeof(struct sockaddr_in);

    if (Connect(sock->sock, (struct sockaddr *)remote_addr, addr_size) == 0) {
        return true;
    }

    int err = Errno();
    if ((err != EINPROGRESS) && (err != EWOULDBLOCK)) {
        return false;
    }

    struct timeval tv;
    tv.tv_sec = (long)(timeout / 1000);
    tv.tv_usec = (long)((timeout % 1000) * 1000);

    fd_set write_fds;
    FD_ZERO(&write_fds);
    FD_SET(sock->sock, &write_fds);

    if (WaitSelect(sock->sock + 1, NULL, &write_fds, NULL, &tv, NULL) <= 0) {
        return false;
    }

    int sock_error = 0;
    socklen_t sock_error_size = sizeof(sock_error);
    if (GetSockOpt(sock->sock, SOL_SOCKET, SO_ERROR, (char *)&sock_error, &sock_error_size) != 0) {
        return false;
    }

    return (sock_error == 0);
}

bool hdhomerun_sock_sendto_ex(struct hdhomerun_sock_t *sock, const struct sockaddr *remote_addr, const void *data, size_t length, uint64_t timeout)
{
    socklen_t addr_size = (remote_addr->sa_family == AF_INET6) ? sizeof(struct sockaddr_in6) : sizeof(struct sockaddr_in);
    uint64_t stop_time = getcurrenttime() + timeout;

    while (1) {
        int ret = SendTo(sock->sock, (char *)data, (int)length, 0, (struct sockaddr *)remote_addr, addr_size);
        if (ret >= (int)length) {
            return true;
        }

        int err = Errno();
        if ((err != EINPROGRESS) && (err != EWOULDBLOCK) && (err != EAGAIN)) {
            return false;
        }

        int64_t time_remaining = (int64_t)(stop_time - getcurrenttime());
        if (time_remaining <= 0) {
            return false;
        }

        struct timeval tv;
        tv.tv_sec = (long)(time_remaining / 1000);
        tv.tv_usec = (long)((time_remaining % 1000) * 1000);

        fd_set write_fds;
        FD_ZERO(&write_fds);
        FD_SET(sock->sock, &write_fds);

        if (WaitSelect(sock->sock + 1, NULL, &write_fds, NULL, &tv, NULL) <= 0) {
            return false;
        }
    }
}

bool hdhomerun_sock_recvfrom_ex(struct hdhomerun_sock_t *sock, struct sockaddr_storage *remote_addr, void *data, size_t *length, uint64_t timeout)
{
    socklen_t addr_size;
    uint64_t stop_time = getcurrenttime() + timeout;

    while (1) {
        addr_size = sizeof(struct sockaddr_storage);
        int ret = RecvFrom(sock->sock, (char *)data, (int)*length, 0, (struct sockaddr *)remote_addr, &addr_size);
        if (ret > 0) {
            *length = (size_t)ret;
            return true;
        }

        int err = Errno();
        if ((err != EINPROGRESS) && (err != EWOULDBLOCK) && (err != EAGAIN)) {
            return false;
        }

        int64_t time_remaining = (int64_t)(stop_time - getcurrenttime());
        if (time_remaining <= 0) {
            return false;
        }

        struct timeval tv;
        tv.tv_sec = (long)(time_remaining / 1000);
        tv.tv_usec = (long)((time_remaining % 1000) * 1000);

        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(sock->sock, &read_fds);

        if (WaitSelect(sock->sock + 1, &read_fds, NULL, NULL, &tv, NULL) <= 0) {
            return false;
        }
    }
}

bool hdhomerun_sock_join_multicast_group_ex(struct hdhomerun_sock_t *sock, const struct sockaddr *multicast_addr, const struct sockaddr *local_addr)
{
if (multicast_addr->sa_family != AF_INET) {
return false;  /* No IPv6 */
}

struct ip_mreq imr;
memset(&imr, 0, sizeof(imr));
imr.imr_multiaddr = ((struct sockaddr_in *)multicast_addr)->sin_addr;
imr.imr_interface = ((struct sockaddr_in *)local_addr)->sin_addr;

if (SetSockOpt(sock->sock, IPPROTO_IP, IP_ADD_MEMBERSHIP, (char *)&imr, sizeof(imr)) != 0) {
return false;
}

return true;
}

bool hdhomerun_sock_leave_multicast_group_ex(struct hdhomerun_sock_t *sock, const struct sockaddr *multicast_addr, const struct sockaddr *local_addr)
{
if (multicast_addr->sa_family != AF_INET) {
return false;  /* No IPv6 */
}

struct ip_mreq imr;
memset(&imr, 0, sizeof(imr));
imr.imr_multiaddr = ((struct sockaddr_in *)multicast_addr)->sin_addr;
imr.imr_interface = ((struct sockaddr_in *)local_addr)->sin_addr;

if (SetSockOpt(sock->sock, IPPROTO_IP, IP_DROP_MEMBERSHIP, (char *)&imr, sizeof(imr)) != 0) {
return false;
}

return true;
}

