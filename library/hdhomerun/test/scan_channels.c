/*
 * scan_channels.c - complete HDHomeRun antenna scan through hdhomerun.library.
 *
 * Unlike test_comprehensive's bounded one-frequency probe, this walks the
 * device's entire reported channel map and prints every RF lock and program.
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
#include <libraries/hdhomerun.h>
#include <proto/hdhomerun.h>

#include <stdio.h>
#include <string.h>

struct Library *HDHomeRunBase = NULL;
struct Library *SocketBase = NULL;

static ULONG parse_ipv4(const char *text)
{
    unsigned int a, b, c, d;

    if (!text || sscanf(text, "%u.%u.%u.%u", &a, &b, &c, &d) != 4 ||
        a > 255 || b > 255 || c > 255 || d > 255)
        return 0;
    return ((ULONG)a << 24) | ((ULONG)b << 16) | ((ULONG)c << 8) | d;
}

int main(int argc, char **argv)
{
    const char *ip_text = (argc > 1 && argv[1]) ? argv[1] : NULL;
    ULONG ip = ip_text ? parse_ipv4(ip_text) : 0;
    APTR device = NULL;
    struct HDHomeRunChannelScanResult result;
    char channelmap[64];
    LONG ret;
    ULONG frequencies = 0;
    ULONG signal_frequencies = 0;
    ULONG locked_frequencies = 0;
    ULONG programs = 0;
    int rc = 10;

    if (!ip_text)
    {
        printf("Usage: scan_channels <tuner IPv4 address>\n");
        return 5;
    }

    printf("HDHOMERUN_SCAN_BEGIN device=%s\n", ip_text);
    if (!ip)
    {
        printf("HDHOMERUN_SCAN_ERROR invalid_ip\n");
        return 10;
    }

    SocketBase = OpenLibrary((CONST_STRPTR)"bsdsocket.library", 4);
    HDHomeRunBase = OpenLibrary((CONST_STRPTR)HDHOMERUNNAME,
                                HDHOMERUNVERSION);
    if (!SocketBase || !HDHomeRunBase || !HDInitNetwork(SocketBase))
    {
        printf("HDHOMERUN_SCAN_ERROR library_or_network_init\n");
        goto cleanup;
    }

    device = HDDeviceCreate(0, ip, 0);
    if (!device)
    {
        printf("HDHOMERUN_SCAN_ERROR device_create\n");
        goto cleanup;
    }

    memset(channelmap, 0, sizeof(channelmap));
    ret = HDDeviceGetVar(device, (CONST_STRPTR)"/tuner0/channelmap",
                         (STRPTR)channelmap,
                         sizeof(channelmap));
    if (ret <= 0 || !channelmap[0])
    {
        printf("HDHOMERUN_SCAN_ERROR no_channelmap\n");
        goto cleanup;
    }
    printf("HDHOMERUN_SCAN_MAP %s\n", channelmap);

    /* Ensure a previous stream target cannot keep tuner 0 occupied. */
    HDDeviceSetVar(device, (CONST_STRPTR)"/tuner0/target",
                   (CONST_STRPTR)"none");
    ret = HDDeviceChannelScanStart(device, (CONST_STRPTR)channelmap);
    if (ret <= 0)
    {
        printf("HDHOMERUN_SCAN_ERROR scan_start ret=%ld\n", (long)ret);
        goto cleanup;
    }

    while ((ret = HDDeviceChannelScanAdvance(device, &result)) > 0)
    {
        ULONG i;
        UBYTE progress;

        frequencies++;
        ret = HDDeviceChannelScanDetect(device, &result);
        progress = HDDeviceChannelScanProgress(device);
        if (ret < 0)
        {
            printf("HDHOMERUN_SCAN_ERROR detect frequency=%lu ret=%ld\n",
                   (unsigned long)result.frequency, (long)ret);
            goto cleanup;
        }

        if (result.signal_present)
            signal_frequencies++;
        if (result.lock_supported)
            locked_frequencies++;
        if (result.program_count > 0)
            programs += (ULONG)result.program_count;

        printf("HDHOMERUN_SCAN_RF index=%lu progress=%u channel=%s "
               "frequency=%lu signal=%lu snq=%lu seq=%lu "
               "present=%u lock=%u unsupported=%u programs=%ld\n",
               (unsigned long)frequencies, (unsigned int)progress,
               result.channel_string, (unsigned long)result.frequency,
               (unsigned long)result.signal_strength,
               (unsigned long)result.signal_to_noise_quality,
               (unsigned long)result.symbol_error_quality,
               (unsigned int)result.signal_present,
               (unsigned int)result.lock_supported,
               (unsigned int)result.lock_unsupported,
               (long)result.program_count);

        for (i = 0; i < (ULONG)result.program_count &&
                    i < HDHOMERUN_CHANNELSCAN_MAX_PROGRAMS; i++)
        {
            const struct HDHomeRunChannelScanProgram *program =
                &result.programs[i];
            printf("HDHOMERUN_SCAN_PROGRAM rf=%lu number=%u virtual=%u.%u "
                   "type=%u name=\"%s\" description=\"%s\"\n",
                   (unsigned long)result.frequency,
                   (unsigned int)program->program_number,
                   (unsigned int)program->virtual_major,
                   (unsigned int)program->virtual_minor,
                   (unsigned int)program->type, program->name,
                   program->program_string);
        }
        fflush(stdout);
    }

    if (ret < 0)
    {
        printf("HDHOMERUN_SCAN_ERROR advance ret=%ld\n", (long)ret);
        goto cleanup;
    }

    printf("HDHOMERUN_SCAN_RESULT frequencies=%lu signal_frequencies=%lu "
           "locked_frequencies=%lu programs=%lu\n",
           (unsigned long)frequencies,
           (unsigned long)signal_frequencies,
           (unsigned long)locked_frequencies,
           (unsigned long)programs);
    rc = 0;

cleanup:
    if (device)
    {
        HDDeviceSetVar(device, (CONST_STRPTR)"/tuner0/target",
                       (CONST_STRPTR)"none");
        HDDeviceDestroy(device);
    }
    if (HDHomeRunBase) CloseLibrary(HDHomeRunBase);
    if (SocketBase) CloseLibrary(SocketBase);
    printf("HDHOMERUN_SCAN_END rc=%d\n", rc);
    return rc;
}
