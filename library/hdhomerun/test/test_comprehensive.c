/*
 * test_comprehensive.c - Full HDHomeRun Library Integration Test
 *
 * End-to-end test through hdhomerun.library API:
 *  - Discovery broadcast
 *  - Device enumeration
 *  - Device creation (by ID and by IP)
 *  - Control protocol: get/set vars
 *  - Tuner status, model, firmware
 *  - Channel tuning
 *  - Stream URL generation
 *
 * Requires a real HDHomeRun device on the local network.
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

#include <proto/exec.h>
#include <proto/dos.h>
#include <libraries/hdhomerun.h>
#include <proto/hdhomerun.h>

#include <stdio.h>
#include <string.h>

struct Library *HDHomeRunBase = NULL;
struct Library *SocketBase = NULL;

static int tests_passed = 0;
static int tests_failed = 0;
static int tests_skipped = 0;

#define PASS(msg) do { printf("  \033[32m[PASS]\033[0m %s\n", msg); tests_passed++; } while(0)
#define FAIL(msg) do { printf("  \033[31m[FAIL]\033[0m %s\n", msg); tests_failed++; } while(0)
#define SKIP(msg) do { printf("  \033[33m[SKIP]\033[0m %s\n", msg); tests_skipped++; } while(0)
#define INFO(msg) do { printf("  [INFO] %s\n", msg); } while(0)

/* Store first discovered device info for later tests */
static ULONG g_device_id = 0;
static ULONG g_device_ip = 0;
static APTR  g_first_device = NULL;
static APTR  g_discover = NULL;

static void test_library_open(void)
{
    printf("\n--- Test: Library Open ---\n");

    SocketBase = OpenLibrary("bsdsocket.library", 4);
    if (!SocketBase) {
        FAIL("Could not open bsdsocket.library");
        printf("  FATAL: Network not available\n");
        return;
    }
    PASS("bsdsocket.library opened");

    HDHomeRunBase = OpenLibrary("hdhomerun.library", 0);
    if (!HDHomeRunBase) {
        FAIL("Could not open hdhomerun.library");
        printf("  FATAL: Cannot continue without library\n");
        return;
    }
    printf("  [PASS] hdhomerun.library @ %p\n", HDHomeRunBase);
    tests_passed++;

    if (!HDInitNetwork(SocketBase)) {
        FAIL("HDInitNetwork() failed");
        return;
    }
    PASS("Network initialized with caller's SocketBase");
}

static void test_discovery(void)
{
    APTR discover;
    LONG result;
    APTR dev;
    int count = 0;

    printf("\n--- Test: Device Discovery ---\n");

    if (!HDHomeRunBase) {
        SKIP("Library not available");
        return;
    }

    discover = HDDiscover();
    if (!discover) {
        FAIL("HDDiscover() returned NULL");
        return;
    }
    PASS("Discovery object created");
    g_discover = discover;

    if (g_device_ip) {
        INFO("Running targeted discovery for the supplied device IP...");
        result = HDDiscoverFindDevicesTargeted(discover, g_device_ip);
    } else {
        INFO("Broadcasting for HDHomeRun devices...");
        result = HDDiscoverFindDevices(discover, 0);
    }

    if (result < 0) {
        FAIL("Discovery failed (network error)");
        INFO("Is bsdsocket.library running? Is network configured?");
        HDDiscoverDestroy(discover);
        g_discover = NULL;
        return;
    }

    if (result == 0) {
        SKIP("No HDHomeRun devices found on network");
        HDDiscoverDestroy(discover);
        g_discover = NULL;
        return;
    }

    printf("  \033[32m[PASS]\033[0m Found %ld device(s)\n", (long)result);
    tests_passed++;

    /* Enumerate all devices */
    dev = HDDiscoverFirstDevice(discover);
    if (!dev) {
        FAIL("HDDiscoverFirstDevice() NULL despite result > 0");
        HDDiscoverDestroy(discover);
        g_discover = NULL;
        return;
    }
    PASS("First device retrieved");

    while (dev) {
        ULONG id = HDDeviceGetID(dev);
        CONST_STRPTR base = HDDeviceGetBaseURL(dev);
        CONST_STRPTR lineup = HDDeviceGetLineupURL(dev);
        UBYTE tuners = HDDeviceGetTunerCount(dev);
        BOOL is_tuner = HDDeviceIsTuner(dev);

        printf("\n  Device #%d:\n", count + 1);
        printf("    ID:          %08lX\n", (unsigned long)id);
        printf("    Base URL:    %s\n", base ? (const char *)base : "(null)");
        printf("    Lineup URL:  %s\n", lineup ? (const char *)lineup : "(null)");
        printf("    Tuners:      %d\n", tuners);
        printf("    Is Tuner:    %s\n", is_tuner ? "Yes" : "No");

        if (count == 0) {
            g_device_id = id;
            g_first_device = dev;
        }

        count++;
        dev = HDDeviceNext(dev);
    }

    printf("\n  \033[32m[PASS]\033[0m Enumerated %d device(s)\n", count);
    tests_passed++;

    /* Keep discovery results alive until all tests using g_first_device finish. */
}

static void test_device_create(void)
{
    APTR dev;
    char buf[256];
    LONG ret;

    printf("\n--- Test: Device Create & Control ---\n");

    if (!g_device_id) {
        SKIP("No device discovered");
        return;
    }

    /* Use the supplied target IP on routed networks, otherwise auto-detect. */
    printf("  Creating device 0x%08lX (%s)...\n",
        (unsigned long)g_device_id,
        g_device_ip ? "targeted IP" : "auto-detect IP");

    dev = HDDeviceCreate(g_device_id, g_device_ip, 0);
    if (!dev) {
        FAIL("HDDeviceCreate() returned NULL");
        return;
    }
    PASS("Device object created");

    /* Get model */
    ret = HDDeviceGetVar(dev, "/sys/model", buf, sizeof(buf));
    if (ret >= 0) {
        printf("  \033[32m[PASS]\033[0m Model: %s\n", buf);
        tests_passed++;
    } else {
        FAIL("Could not get /sys/model");
    }

    /* Get firmware version */
    ret = HDDeviceGetVar(dev, "/sys/version", buf, sizeof(buf));
    if (ret >= 0) {
        printf("  \033[32m[PASS]\033[0m Firmware: %s\n", buf);
        tests_passed++;
    } else {
        FAIL("Could not get /sys/version");
    }

    /* Get hardware model */
    ret = HDDeviceGetVar(dev, "/sys/hwmodel", buf, sizeof(buf));
    if (ret >= 0) {
        printf("  \033[32m[PASS]\033[0m HW Model: %s\n", buf);
        tests_passed++;
    } else {
        INFO("/sys/hwmodel not available (older firmware)");
    }

    /* Get features */
    ret = HDDeviceGetVar(dev, "/sys/features", buf, sizeof(buf));
    if (ret >= 0) {
        printf("  \033[32m[PASS]\033[0m Features: %s\n", buf);
        tests_passed++;
    } else {
        INFO("/sys/features not available");
    }

    /* Get tuner0 status */
    printf("\n  --- Tuner 0 Status ---\n");
    ret = HDDeviceGetTunerStatus(dev, buf, sizeof(buf));
    if (ret >= 0) {
        printf("  \033[32m[PASS]\033[0m Status: %s\n", buf);
        tests_passed++;
    } else {
        INFO("Tuner status unavailable (may be locked by another app)");
    }

    /* Get current channel */
    ret = HDDeviceGetVar(dev, "/tuner0/channel", buf, sizeof(buf));
    if (ret >= 0) {
        printf("  \033[32m[PASS]\033[0m Channel: %s\n", buf);
        tests_passed++;
    } else {
        INFO("Channel not set");
    }

    /* Get channelmap */
    ret = HDDeviceGetVar(dev, "/tuner0/channelmap", buf, sizeof(buf));
    if (ret >= 0) {
        printf("  \033[32m[PASS]\033[0m Channel Map: %s\n", buf);
        tests_passed++;
    } else {
        INFO("Channel map not available");
    }

    /* Stream URL */
    {
        CONST_STRPTR url = HDDeviceGetStreamURL(dev, "7.1");
        if (url) {
            printf("  \033[32m[PASS]\033[0m Stream URL: %s\n", (const char *)url);
            tests_passed++;
        } else {
            FAIL("HDDeviceGetStreamURL returned NULL");
        }
    }

    HDDeviceDestroy(dev);
    PASS("Device destroyed cleanly");
}

static void test_device_by_ip(void)
{
    APTR dev;
    char buf[256];
    LONG ret;
    CONST_STRPTR base_url;
    unsigned int a, b, c, d;
    ULONG ip = 0;

    printf("\n--- Test: Device Create by IP ---\n");

    if (g_device_ip) {
        ip = g_device_ip;
        a = (ip >> 24) & 0xff;
        b = (ip >> 16) & 0xff;
        c = (ip >> 8) & 0xff;
        d = ip & 0xff;
    } else if (!g_first_device) {
        SKIP("No device discovered");
        return;
    } else {
        /* Extract IP from base URL */
        base_url = HDDeviceGetBaseURL(g_first_device);
        if (!base_url) {
            SKIP("No base URL available");
            return;
        }

        if (sscanf((const char *)base_url, "http://%u.%u.%u.%u",
                &a, &b, &c, &d) == 4) {
            ip = (a << 24) | (b << 16) | (c << 8) | d;
        }
    }

    if (!ip) {
        SKIP("Could not parse IP from base URL");
        return;
    }

    printf("  Creating device by IP: %u.%u.%u.%u\n", a, b, c, d);

    dev = HDDeviceCreate(0, ip, 0);
    if (!dev) {
        FAIL("HDDeviceCreate(0, ip, 0) returned NULL");
        return;
    }
    PASS("Device created by IP");

    ret = HDDeviceGetVar(dev, "/sys/model", buf, sizeof(buf));
    if (ret >= 0) {
        printf("  \033[32m[PASS]\033[0m Model (by IP): %s\n", buf);
        tests_passed++;
    } else {
        FAIL("Could not get /sys/model by IP");
    }

    HDDeviceDestroy(dev);
    PASS("Device destroyed cleanly");
}

static void test_set_var(void)
{
    APTR dev;
    char buf[256];
    LONG ret;

    printf("\n--- Test: Set Variable ---\n");

    if (!g_device_id && !g_device_ip) {
        SKIP("No device discovered or explicit IP supplied");
        return;
    }

    dev = HDDeviceCreate(g_device_id, g_device_ip, 0);
    if (!dev) {
        FAIL("HDDeviceCreate failed");
        return;
    }

    /* Try setting tuner target to "none" (safe operation) */
    ret = HDDeviceSetVar(dev, "/tuner0/target", "none");
    if (ret >= 0) {
        PASS("Set /tuner0/target = none");
    } else if (ret == 0) {
        INFO("Set rejected (tuner may be locked)");
    } else {
        FAIL("Set /tuner0/target failed");
    }

    /* Read it back */
    ret = HDDeviceGetVar(dev, "/tuner0/target", buf, sizeof(buf));
    if (ret >= 0) {
        printf("  \033[32m[PASS]\033[0m Target readback: %s\n", buf);
        tests_passed++;
    } else {
        INFO("Target readback failed");
    }

    HDDeviceDestroy(dev);
}

static void test_channel_scan_probe(void)
{
    APTR dev;
    char channelmap[64];
    struct HDHomeRunChannelScanResult result;
    LONG ret;

    printf("\n--- Test: Channel Scan Probe ---\n");

    if (!g_device_id && !g_device_ip) {
        SKIP("No device discovered or explicit IP supplied");
        return;
    }

    dev = HDDeviceCreate(g_device_id, g_device_ip, 0);
    if (!dev) {
        FAIL("HDDeviceCreate failed for channel scan");
        return;
    }

    ret = HDDeviceGetVar(dev, "/tuner0/channelmap", channelmap,
        sizeof(channelmap));
    if (ret <= 0 || !channelmap[0]) {
        SKIP("Device did not report a channel map");
        HDDeviceDestroy(dev);
        return;
    }

    printf("  Channel map: %s\n", channelmap);
    ret = HDDeviceChannelScanStart(dev, channelmap);
    if (ret <= 0) {
        FAIL("Could not initialize channel scanner");
        HDDeviceDestroy(dev);
        return;
    }
    PASS("Channel scanner initialized");

    ret = HDDeviceChannelScanAdvance(dev, &result);
    if (ret <= 0) {
        FAIL("Could not advance to the first scan frequency");
        HDDeviceDestroy(dev);
        return;
    }
    printf("  First probe: %s at %lu Hz\n", result.channel_string,
        (unsigned long)result.frequency);
    PASS("Channel scanner advanced");

    ret = HDDeviceChannelScanDetect(dev, &result);
    if (ret < 0) {
        FAIL("Channel detection returned a communication error");
    } else {
        printf("  Lock: %s, signal: %lu, programs: %ld, progress: %u%%\n",
            result.lock_supported ? "yes" : "no",
            (unsigned long)result.signal_strength,
            (long)result.program_count,
            (unsigned int)HDDeviceChannelScanProgress(dev));
        PASS("One channel frequency probed");
    }

    HDDeviceDestroy(dev);
}

static void test_cleanup(void)
{
    printf("\n--- Cleanup ---\n");

    if (g_discover) {
        HDDiscoverDestroy(g_discover);
        g_discover = NULL;
        g_first_device = NULL;
        PASS("Discovery object destroyed");
    }

    if (HDHomeRunBase) {
        CloseLibrary(HDHomeRunBase);
        PASS("Library closed");
        HDHomeRunBase = NULL;
    }
    if (SocketBase) {
        CloseLibrary(SocketBase);
        PASS("bsdsocket.library closed");
        SocketBase = NULL;
    }
}

int main(int argc, char **argv)
{
    unsigned int a, b, c, d;

    if (argc > 1 &&
        sscanf(argv[1], "%u.%u.%u.%u", &a, &b, &c, &d) == 4 &&
        a <= 255 && b <= 255 && c <= 255 && d <= 255) {
        g_device_ip = (a << 24) | (b << 16) | (c << 8) | d;
        printf("Using explicit device IP %u.%u.%u.%u\n", a, b, c, d);
    }

    printf("\n\033[1mHDHomeRun Comprehensive Integration Test\033[0m\n");
    printf("==========================================\n");
    printf("hdhomerun.library - Full Stack Test\n");

    test_library_open();
    test_discovery();
    test_device_create();
    test_device_by_ip();
    test_set_var();
    test_channel_scan_probe();
    test_cleanup();

    printf("\n==========================================\n");
    printf("\033[1mResults:\033[0m %d passed, %d failed, %d skipped\n",
        tests_passed, tests_failed, tests_skipped);
    printf("==========================================\n\n");

    if (tests_failed > 0)
        return 10;
    if (tests_passed == 0)
        return 5;
    return 0;
}
