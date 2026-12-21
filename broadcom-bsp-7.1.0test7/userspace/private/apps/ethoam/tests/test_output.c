/******************************************************************************
 *
 * <:copyright-BRCM:2026:proprietary:standard
 *
 *    Copyright (c) 2026 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/

/*
 * test_output.c -- console format and the additive-only outputVersion
 * guarantee.
 *
 * Existing test scripts break silently when the format drifts, so the
 * guarantee is held by a test rather than by convention: within a major
 * version new events and new trailing keys may appear, but existing event
 * names, key names and value encodings never change.
 */
#include <stdio.h>
#include <string.h>

#include "ethoam_common.h"
#include "ethoam_output.h"
#include "ethoam_test.h"

/* Skip "<timestamp> [ethoam] " and return the instance-tagged remainder. */
static const char *body(const char *line)
{
    const char *p = strstr(line, "[ethoam] ");

    return (p != NULL) ? p + strlen("[ethoam] ") : line;
}

void test_output(void)
{
    char buf[512];
    int  n;

    ETHOAM_EQ_INT(ETHOAM_OUTPUT_VERSION, 1, "outputVersion");
    ETHOAM_CHECK(strcmp(ETHOAM_VERSION, "0.2.0") == 0, "ethoam version string");
    ETHOAM_CHECK(strcmp(ETHOAM_DAEMON_VERSION, ETHOAM_VERSION) == 0,
                 "daemon version alias");

    /* Instance names are normative; numeric node ids are never used. */
    ETHOAM_CHECK(strcmp(ethoam_inst_name(ETHOAM_INST_3AH), "3ah") == 0,
                 "name 3ah");
    ETHOAM_CHECK(strcmp(ethoam_inst_name(ETHOAM_INST_1AG), "1ag") == 0,
                 "name 1ag");
    ETHOAM_CHECK(strcmp(ethoam_inst_name(ETHOAM_INST_1AG_2), "1ag-2") == 0,
                 "name 1ag-2");
    ETHOAM_CHECK(strcmp(ethoam_inst_name(ETHOAM_INST_1731), "1731") == 0,
                 "name 1731");
    ETHOAM_CHECK(strcmp(ethoam_inst_name(ETHOAM_INST_1731_2), "1731-2") == 0,
                 "name 1731-2");
    ETHOAM_CHECK(strcmp(ethoam_inst_name(ETHOAM_INST_ALL), "cli") == 0,
                 "name cli");
    ETHOAM_EQ_INT(ethoam_inst_from_name("1731-2"), ETHOAM_INST_1731_2,
                  "lookup 1731-2");
    ETHOAM_EQ_INT(ethoam_inst_from_name("nope"), -1, "lookup unknown");

    /* Layout: "<ts> [ethoam] <instance>: <event> ...". */
    n = ethoam_format_line(buf, sizeof(buf), ETHOAM_INST_1AG,
                           "rmep %u loc=%s", 101, "SET");
    ETHOAM_CHECK(n > 0, "format returned %d", n);
    ETHOAM_CHECK(strstr(buf, "[ethoam] ") != NULL, "missing [ethoam] tag");
    ETHOAM_CHECK(strncmp(body(buf), "1ag:", 4) == 0,
                 "instance tag: %s", body(buf));
    ETHOAM_CHECK(strstr(buf, "rmep 101 loc=SET") != NULL,
                 "event body: %s", buf);
    ETHOAM_EQ_INT(buf[4], '-', "ISO-8601 date separator");
    ETHOAM_EQ_INT(buf[10], 'T', "ISO-8601 time separator");
    ETHOAM_EQ_INT(buf[19], '.', "millisecond separator");

    n = ethoam_format_line(buf, sizeof(buf), ETHOAM_INST_1AG,
                           "fault alarm=SET defect=%d", 3);
    ETHOAM_CHECK(n > 0, "format fault alarm SET");
    ETHOAM_CHECK(strstr(buf, "fault alarm=SET defect=3") != NULL,
                 "fault alarm SET body");

    n = ethoam_format_line(buf, sizeof(buf), ETHOAM_INST_1AG,
                           "fault alarm=CLR");
    ETHOAM_CHECK(n > 0, "format fault alarm CLR");
    ETHOAM_CHECK(strstr(buf, "fault alarm=CLR") != NULL,
                 "fault alarm CLR body");

    /* The instance field is padded so the longest keyword still aligns. */
    n = ethoam_format_line(buf, sizeof(buf), ETHOAM_INST_1731_2, "stopped");
    ETHOAM_CHECK(strcmp(body(buf), "1731-2: stopped") == 0,
                 "padding: \"%s\"", body(buf));
    n = ethoam_format_line(buf, sizeof(buf), ETHOAM_INST_3AH, "stopped");
    ETHOAM_CHECK(strcmp(body(buf), "3ah:    stopped") == 0,
                 "padding: \"%s\"", body(buf));

    /* --ts mono switches to seconds since boot for pre-NTP debugging. */
    ethoam_ts_mode = ETHOAM_TS_MODE_MONO;
    (void)ethoam_format_line(buf, sizeof(buf), ETHOAM_INST_3AH, "started");
    ETHOAM_CHECK(buf[0] >= '0' && buf[0] <= '9', "mono timestamp: %s", buf);
    ETHOAM_CHECK(strchr(buf, 'T') == NULL, "mono must not be ISO-8601: %s",
                 buf);
    ethoam_ts_mode = ETHOAM_TS_MODE_REALTIME;

    /* MAC addresses are lowercase and colon separated. */
    {
        uint8_t mac[6];
        char    mb[24];

        ETHOAM_EQ_INT(ethoam_mac_parse("02:10:18:AA:BB:cc", mac), 0,
                      "mac parse");
        ETHOAM_CHECK(strcmp(ethoam_mac_str(mac, mb, sizeof(mb)),
                            "02:10:18:aa:bb:cc") == 0,
                     "mac format: %s", mb);
        ETHOAM_EQ_INT(ethoam_mac_parse("02-10-18-aa-bb-cc", mac), 0,
                      "mac dash form");
        ETHOAM_EQ_INT(ethoam_mac_parse("02:10:18:aa:bb", mac), -1,
                      "mac too short");
        ETHOAM_EQ_INT(ethoam_mac_parse("02:10:18:aa:bb:cc:dd", mac), -1,
                      "mac too long");
        ETHOAM_EQ_INT(ethoam_mac_parse("zz:10:18:aa:bb:cc", mac), -1,
                      "mac non-hex");

        ETHOAM_EQ_INT(ethoam_mac_parse("01:80:c2:00:00:31", mac), 0,
                      "mcast parse");
        ETHOAM_EQ_INT(ethoam_mac_is_mcast(mac), 1, "mcast detect");
        ethoam_cfm_mcast(1, mac);
        ETHOAM_CHECK(strcmp(ethoam_mac_str(mac, mb, sizeof(mb)),
                            "01:80:c2:00:00:31") == 0,
                     "level 1 mcast: %s", mb);
        ethoam_cfm_mcast(7, mac);
        ETHOAM_CHECK(strcmp(ethoam_mac_str(mac, mb, sizeof(mb)),
                            "01:80:c2:00:00:37") == 0,
                     "level 7 mcast: %s", mb);

        /* LTM uses the class-2 group (0x38 + level), not the class-1 one
         * CCM and LBM use; sending it to 0x30 + level leaves a conforming
         * peer deaf to the linktrace. */
        ethoam_cfm_mcast_ltm(1, mac);
        ETHOAM_CHECK(strcmp(ethoam_mac_str(mac, mb, sizeof(mb)),
                            "01:80:c2:00:00:39") == 0,
                     "level 1 ltm mcast: %s", mb);
        ethoam_cfm_mcast_ltm(0, mac);
        ETHOAM_CHECK(strcmp(ethoam_mac_str(mac, mb, sizeof(mb)),
                            "01:80:c2:00:00:38") == 0,
                     "level 0 ltm mcast: %s", mb);
        ethoam_cfm_mcast_ltm(7, mac);
        ETHOAM_CHECK(strcmp(ethoam_mac_str(mac, mb, sizeof(mb)),
                            "01:80:c2:00:00:3f") == 0,
                     "level 7 ltm mcast: %s", mb);
    }

    /* CCM interval encoding is normative. */
    ETHOAM_CHECK(strcmp(ethoam_ccm_interval_str(1), "3.3ms") == 0, "-t 1");
    ETHOAM_CHECK(strcmp(ethoam_ccm_interval_str(3), "100ms") == 0, "-t 3");
    ETHOAM_CHECK(strcmp(ethoam_ccm_interval_str(4), "1s") == 0, "-t 4");
    ETHOAM_CHECK(strcmp(ethoam_ccm_interval_str(7), "10m") == 0, "-t 7");
    ETHOAM_EQ_INT(ethoam_ccm_interval_ns(4), 1000000000LL, "-t 4 ns");
    ETHOAM_EQ_INT(ethoam_ccm_interval_ns(3), 100000000LL, "-t 3 ns");

    /* Range checks behind the CLI option parser. */
    {
        long v = 0;

        ETHOAM_EQ_INT(ethoam_parse_int("8191", 1, 8191, &v), 0, "mep max");
        ETHOAM_EQ_INT(v, 8191, "mep max value");
        ETHOAM_EQ_INT(ethoam_parse_int("8192", 1, 8191, &v), -1, "mep over");
        ETHOAM_EQ_INT(ethoam_parse_int("0", 1, 8191, &v), -1, "mep under");
        ETHOAM_EQ_INT(ethoam_parse_int("4x", 1, 8191, &v), -1, "trailing junk");
        ETHOAM_EQ_INT(ethoam_parse_int("", 1, 8191, &v), -1, "empty");
    }

    /* Truncation must not corrupt the line. */
    n = ethoam_format_line(buf, 16, ETHOAM_INST_1AG, "rmep %u loc=SET", 101);
    ETHOAM_CHECK(n < 0 || strlen(buf) < 16, "short buffer overflowed (header)");

    /* Buffer large enough for header but truncating the body */
    n = ethoam_format_line(buf, 48, ETHOAM_INST_1AG, "rmep %u loc=SET extra_information_to_force_body_truncation", 101);
    ETHOAM_CHECK(n >= 48, "returned length should reflect full untruncated string");
    ETHOAM_CHECK(strlen(buf) < 48, "buffer must remain null-terminated within size 48");
}
