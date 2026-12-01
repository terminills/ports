/*
 * test_hdhomerun.c - Smoke test for hdhomerun.library
 *
 * Tests:
 *  1. Library opens/closes
 *  2. Discovery object creation
 *  3. Device discovery on local network
 *  4. Device object creation & control
 *  5. Device info retrieval (model, firmware, tuner status)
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

#define PASS(msg) do { printf("  [PASS] %s\n", msg); tests_passed++; } while(0)
#define FAIL(msg) do { printf("  [FAIL] %s\n", msg); tests_failed++; } while(0)
#define INFO(msg) do { printf("  [INFO] %s\n", msg); } while(0)

int main(void)
{
    APTR discover = NULL;
    APTR device = NULL;
    APTR created_dev = NULL;
    LONG result;
    char buf[256];

    printf("\nHDHomeRun Library Test Suite\n");
    printf("============================\n\n");

    /* Test 1: Open library */
    printf("Test 1: Open hdhomerun.library\n");

    SocketBase = OpenLibrary("bsdsocket.library", 4);
    if (!SocketBase) {
        FAIL("Could not open bsdsocket.library");
        printf("\nCANNOT CONTINUE - network not available\n");
        return 20;
    }
    PASS("bsdsocket.library opened");

    HDHomeRunBase = OpenLibrary("hdhomerun.library", 0);
    if (!HDHomeRunBase) {
        FAIL("Could not open hdhomerun.library");
        printf("\nCANNOT CONTINUE - library not available\n");
        CloseLibrary(SocketBase);
        return 20;
    }
    PASS("hdhomerun.library opened");

    if (!HDInitNetwork(SocketBase)) {
        FAIL("HDInitNetwork() failed");
        goto cleanup;
    }
    PASS("Network initialized with caller's SocketBase");

    /* Test 2: Create discovery object */
    printf("\nTest 2: Create discovery object\n");
    discover = HDDiscover();
    if (!discover) {
        FAIL("HDDiscover() returned NULL");
        goto cleanup;
    }
    PASS("Discovery object created");

    /* Test 3: Run device discovery */
    printf("\nTest 3: Discover HDHomeRun devices on network\n");
    INFO("Broadcasting discovery packets (may take ~1s)...");
    result = HDDiscoverFindDevices(discover, 0);
    if (result < 0) {
        FAIL("Discovery failed (network error)");
        INFO("Check that bsdsocket.library is available and network is up");
    } else if (result == 0) {
        PASS("Discovery completed (no devices found on this network)");
        INFO("No HDHomeRun on this subnet - skipping device tests");
    } else {
        printf("  [PASS] Found %ld device(s)!\n", (long)result);
        tests_passed++;

        /* Test 4: Iterate discovered devices */
        printf("\nTest 4: Enumerate discovered devices\n");
        device = HDDiscoverFirstDevice(discover);
        if (!device) {
            FAIL("HDDiscoverFirstDevice() returned NULL despite finding devices");
        } else {
            int dev_num = 0;
            APTR d = device;

            while (d) {
                ULONG id = HDDeviceGetID(d);
                CONST_STRPTR base_url = HDDeviceGetBaseURL(d);
                CONST_STRPTR lineup_url = HDDeviceGetLineupURL(d);
                UBYTE tuners = HDDeviceGetTunerCount(d);
                BOOL is_tuner = HDDeviceIsTuner(d);

                printf("  Device #%d:\n", dev_num + 1);
                printf("    Device ID:   %08lX\n", (unsigned long)id);
                printf("    Base URL:    %s\n", base_url ? (const char *)base_url : "(null)");
                printf("    Lineup URL:  %s\n", lineup_url ? (const char *)lineup_url : "(null)");
                printf("    Tuner Count: %d\n", tuners);
                printf("    Is Tuner:    %s\n", is_tuner ? "Yes" : "No");

                dev_num++;
                d = HDDeviceNext(d);
            }

            printf("  [PASS] Enumerated %d device(s)\n", dev_num);
            tests_passed++;

            /* Test 5: Create device object & query it */
            printf("\nTest 5: Create device & query info\n");
            {
                ULONG dev_id = HDDeviceGetID(device);
                /* Create with discovered ID, auto-detect IP */
                created_dev = HDDeviceCreate(dev_id, 0, 0);
                if (!created_dev) {
                    FAIL("HDDeviceCreate() returned NULL");
                } else {
                    PASS("Device object created");

                    /* Get model */
                    result = HDDeviceGetVar(created_dev, "/sys/model", buf, sizeof(buf));
                    if (result >= 0) {
                        printf("  [PASS] Model: %s\n", buf);
                        tests_passed++;
                    } else {
                        FAIL("Could not get /sys/model");
                    }

                    /* Get firmware version */
                    result = HDDeviceGetVar(created_dev, "/sys/version", buf, sizeof(buf));
                    if (result >= 0) {
                        printf("  [PASS] Firmware: %s\n", buf);
                        tests_passed++;
                    } else {
                        FAIL("Could not get /sys/version");
                    }

                    /* Get tuner status */
                    printf("\nTest 6: Tuner status\n");
                    result = HDDeviceGetTunerStatus(created_dev, buf, sizeof(buf));
                    if (result >= 0) {
                        printf("  [PASS] Status: %s\n", buf);
                        tests_passed++;
                    } else {
                        INFO("Tuner status not available (may be in use)");
                    }

                    /* Get stream URL */
                    printf("\nTest 7: Stream URL generation\n");
                    {
                        CONST_STRPTR url = HDDeviceGetStreamURL(created_dev, "7.1");
                        if (url) {
                            printf("  [PASS] Stream URL: %s\n", (const char *)url);
                            tests_passed++;
                        } else {
                            FAIL("HDDeviceGetStreamURL returned NULL");
                        }
                    }
                }
            }
        }
    }

cleanup:
    /* Cleanup */
    printf("\nCleanup:\n");
    if (created_dev) {
        HDDeviceDestroy(created_dev);
        PASS("Device object destroyed");
    }
    if (discover) {
        HDDiscoverDestroy(discover);
        PASS("Discovery object destroyed");
    }
    if (HDHomeRunBase) {
        CloseLibrary(HDHomeRunBase);
        PASS("Library closed");
    }
    if (SocketBase) {
        CloseLibrary(SocketBase);
        PASS("bsdsocket.library closed");
    }

    printf("\n============================\n");
    printf("Results: %d passed, %d failed\n", tests_passed, tests_failed);
    printf("============================\n\n");

    return tests_failed > 0 ? 10 : 0;
}
