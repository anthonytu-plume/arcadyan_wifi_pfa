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
 * test_tlv.c -- TLV encoding, decoding and malformed-chain rejection.
 */
#include <string.h>

#include "ethoam_test.h"
#include "ethoam_tlv.h"

static void set_arg(char argv[][ETHOAM_TLV_ARG_LEN], int idx, const char *s)
{
    snprintf(argv[idx], ETHOAM_TLV_ARG_LEN, "%s", s);
}

void test_tlv(void)
{
    char           argv[ETHOAM_TLV_ARGC_MAX][ETHOAM_TLV_ARG_LEN];
    ethoam_tlv_t   slot;
    uint8_t        buf[512];
    const uint8_t *val;
    uint16_t       vlen;
    int            off;

    memset(argv, 0, sizeof(argv));

    /* Name lookups. */
    ETHOAM_EQ_INT(ethoam_tlv_pdu_from_name("ccm"), ETHOAM_TLVP_CCM, "pdu ccm");
    ETHOAM_EQ_INT(ethoam_tlv_pdu_from_name("lbm"), ETHOAM_TLVP_LBM, "pdu lbm");
    ETHOAM_EQ_INT(ethoam_tlv_pdu_from_name("ltm"), ETHOAM_TLVP_LTM, "pdu ltm");
    ETHOAM_EQ_INT(ethoam_tlv_pdu_from_name("xxx"), -1, "pdu unknown");
    ETHOAM_EQ_INT(ethoam_tlv_kind_from_name("senderid"),
                  ETHOAM_TLVK_SENDERID, "kind senderid");
    ETHOAM_EQ_INT(ethoam_tlv_kind_from_name("testpattern"),
                  ETHOAM_TLVK_TESTPATTERN, "kind testpattern");

    /* Port Status TLV: "on 1" (blocked). */
    set_arg(argv, 0, "1");
    ETHOAM_EQ_INT(ethoam_tlv_config(&slot, ETHOAM_TLVK_PORTSTATUS, 1, 1,
                                    (const char (*)[ETHOAM_TLV_ARG_LEN])argv),
                  ETHOAM_RC_OK, "portstatus config");
    ETHOAM_EQ_INT(slot.enabled, 1, "portstatus enabled");
    ETHOAM_EQ_INT(slot.type, ETHOAM_TLV_PORT_STATUS, "portstatus type");
    ETHOAM_EQ_INT(slot.length, 1, "portstatus length");
    ETHOAM_EQ_INT(slot.value[0], 1, "portstatus value");

    /* Interface Status TLV: "on 2" (dormant). */
    set_arg(argv, 0, "2");
    ETHOAM_EQ_INT(ethoam_tlv_config(&slot, ETHOAM_TLVK_IFSTATUS, 1, 1,
                                    (const char (*)[ETHOAM_TLV_ARG_LEN])argv),
                  ETHOAM_RC_OK, "ifstatus config");
    ETHOAM_EQ_INT(slot.enabled, 1, "ifstatus enabled");
    ETHOAM_EQ_INT(slot.type, ETHOAM_TLV_IF_STATUS, "ifstatus type");
    ETHOAM_EQ_INT(slot.length, 1, "ifstatus length");
    ETHOAM_EQ_INT(slot.value[0], 2, "ifstatus value");

    /* Data TLV: "tlv lbm data on 15 HelloBroadcom". */
    set_arg(argv, 0, "15");
    set_arg(argv, 1, "HelloBroadcom");
    ETHOAM_EQ_INT(ethoam_tlv_config(&slot, ETHOAM_TLVK_DATA, 1, 2,
                                    (const char (*)[ETHOAM_TLV_ARG_LEN])argv),
                  ETHOAM_RC_OK, "data config");
    ETHOAM_EQ_INT(slot.enabled, 1, "data enabled");
    ETHOAM_EQ_INT(slot.type, ETHOAM_TLV_DATA, "data type");
    ETHOAM_EQ_INT(slot.length, 15, "data length");
    ETHOAM_CHECK(memcmp(slot.value, "HelloBroadcom", 13) == 0,
                 "data payload mismatch");
    ETHOAM_EQ_INT(slot.value[13], 0, "data zero pad");

    /* Encode it, then find it again. */
    off = ethoam_tlv_append(buf, 0, (int)sizeof(buf), slot.type,
                            slot.value, slot.length);
    ETHOAM_EQ_INT(off, 3 + 15, "append offset");
    off = ethoam_tlv_terminate(buf, off, (int)sizeof(buf));
    ETHOAM_EQ_INT(off, 19, "terminate offset");
    ETHOAM_EQ_INT(buf[0], ETHOAM_TLV_DATA, "encoded type");
    ETHOAM_EQ_INT(buf[1], 0, "encoded length hi");
    ETHOAM_EQ_INT(buf[2], 15, "encoded length lo");
    ETHOAM_EQ_INT(buf[18], ETHOAM_TLV_END, "end tlv");
    ETHOAM_EQ_INT(ethoam_tlv_validate(buf, off), 0, "chain valid");
    ETHOAM_EQ_INT(ethoam_tlv_find(buf, off, ETHOAM_TLV_DATA, &val, &vlen), 1,
                  "find data");
    ETHOAM_EQ_INT(vlen, 15, "found length");
    ETHOAM_EQ_INT(ethoam_tlv_find(buf, off, ETHOAM_TLV_TEST, &val, &vlen), 0,
                  "find absent");

    /* Off turns the slot back into a hole. */
    ETHOAM_EQ_INT(ethoam_tlv_config(&slot, ETHOAM_TLVK_DATA, 0, 0,
                                    (const char (*)[ETHOAM_TLV_ARG_LEN])argv),
                  ETHOAM_RC_OK, "data off");
    ETHOAM_EQ_INT(slot.enabled, 0, "data disabled");

    /* Sender ID: "on 16 7 BroadcomSenderId". */
    set_arg(argv, 0, "16");
    set_arg(argv, 1, "7");
    set_arg(argv, 2, "BroadcomSenderId");
    ETHOAM_EQ_INT(ethoam_tlv_config(&slot, ETHOAM_TLVK_SENDERID, 1, 3,
                                    (const char (*)[ETHOAM_TLV_ARG_LEN])argv),
                  ETHOAM_RC_OK, "senderid config");
    ETHOAM_EQ_INT(slot.length, 18, "senderid length");
    ETHOAM_EQ_INT(slot.value[0], 16, "senderid chassIdLen");
    ETHOAM_EQ_INT(slot.value[1], 7, "senderid subtype");
    ETHOAM_CHECK(memcmp(slot.value + 2, "BroadcomSenderId", 16) == 0,
                 "senderid chassis id mismatch");

    /* Sender ID with optional mgmt domain & address: "on 16 7 ChassisId 8 MgmtDom 4 IP4" */
    set_arg(argv, 0, "16");
    set_arg(argv, 1, "7");
    set_arg(argv, 2, "ChassisId1234567");
    set_arg(argv, 3, "8");
    set_arg(argv, 4, "MgmtDom8");
    set_arg(argv, 5, "4");
    set_arg(argv, 6, "IP4a");
    ETHOAM_EQ_INT(ethoam_tlv_config(&slot, ETHOAM_TLVK_SENDERID, 1, 7,
                                    (const char (*)[ETHOAM_TLV_ARG_LEN])argv),
                  ETHOAM_RC_OK, "senderid full config");
    ETHOAM_EQ_INT(slot.length, 1 + 1 + 16 + 1 + 8 + 1 + 4, "senderid full length");

    /* Sender ID: oversized cumulative lengths (200 + 200 + 200) must be rejected before write */
    set_arg(argv, 0, "200");
    set_arg(argv, 1, "7");
    set_arg(argv, 2, "A");
    set_arg(argv, 3, "200");
    set_arg(argv, 4, "B");
    set_arg(argv, 5, "200");
    set_arg(argv, 6, "C");
    ETHOAM_EQ_INT(ethoam_tlv_config(&slot, ETHOAM_TLVK_SENDERID, 1, 7,
                                    (const char (*)[ETHOAM_TLV_ARG_LEN])argv),
                  ETHOAM_RC_USAGE, "senderid overflow rejected");

    /* Test pattern: "on 15 1 HelloBroadcom". */
    set_arg(argv, 0, "15");
    set_arg(argv, 1, "1");
    set_arg(argv, 2, "HelloBroadcom");
    ETHOAM_EQ_INT(ethoam_tlv_config(&slot, ETHOAM_TLVK_TESTPATTERN, 1, 3,
                                    (const char (*)[ETHOAM_TLV_ARG_LEN])argv),
                  ETHOAM_RC_OK, "testpattern config");
    ETHOAM_EQ_INT(slot.type, ETHOAM_TLV_TEST, "testpattern type");
    ETHOAM_EQ_INT(slot.length, 15, "testpattern length");
    ETHOAM_EQ_INT(slot.value[0], 1, "testpattern type field");

    /* Organization specific: "on 12 bcm 3 bcm2". */
    set_arg(argv, 0, "12");
    set_arg(argv, 1, "bcm");
    set_arg(argv, 2, "3");
    set_arg(argv, 3, "bcm2");
    ETHOAM_EQ_INT(ethoam_tlv_config(&slot, ETHOAM_TLVK_ORGSPEC, 1, 4,
                                    (const char (*)[ETHOAM_TLV_ARG_LEN])argv),
                  ETHOAM_RC_OK, "orgspec config");
    ETHOAM_EQ_INT(slot.length, 12, "orgspec length");
    ETHOAM_EQ_INT(slot.value[3], 3, "orgspec subtype");

    /* Missing arguments must be rejected, not guessed. */
    ETHOAM_EQ_INT(ethoam_tlv_config(&slot, ETHOAM_TLVK_DATA, 1, 0,
                                    (const char (*)[ETHOAM_TLV_ARG_LEN])argv),
                  ETHOAM_RC_USAGE, "data missing args");

    /* Malformed chains: a length field past the end of the area. */
    buf[0] = ETHOAM_TLV_DATA;
    buf[1] = 0x7F;
    buf[2] = 0xFF;
    ETHOAM_EQ_INT(ethoam_tlv_validate(buf, 3), -1, "oversized length");
    ETHOAM_EQ_INT(ethoam_tlv_find(buf, 3, ETHOAM_TLV_DATA, &val, &vlen), 0,
                  "oversized length not found");

    /* Truncated inside a TLV header. */
    buf[0] = ETHOAM_TLV_DATA;
    ETHOAM_EQ_INT(ethoam_tlv_validate(buf, 1), -1, "truncated header");

    /* A full buffer must refuse to append rather than overflow. */
    ETHOAM_EQ_INT(ethoam_tlv_append(buf, 0, 4, ETHOAM_TLV_DATA,
                                    (const uint8_t *)"xxxx", 4), -1,
                  "append overflow");
    ETHOAM_EQ_INT(ethoam_tlv_terminate(buf, 4, 4), -1, "terminate overflow");

    /* ethoam_tlv_build() multi-slot assembly test. */
    {
        ethoam_tlv_t set[ETHOAM_TLVK_MAX];
        int          blen;

        memset(set, 0, sizeof(set));
        /* Slot 0: Port Status = 1 (blocked) */
        set_arg(argv, 0, "1");
        ethoam_tlv_config(&set[ETHOAM_TLVK_PORTSTATUS], ETHOAM_TLVK_PORTSTATUS,
                          1, 1, (const char (*)[ETHOAM_TLV_ARG_LEN])argv);
        /* Slot 1: Interface Status = 2 (dormant) */
        set_arg(argv, 0, "2");
        ethoam_tlv_config(&set[ETHOAM_TLVK_IFSTATUS], ETHOAM_TLVK_IFSTATUS,
                          1, 1, (const char (*)[ETHOAM_TLV_ARG_LEN])argv);
        /* Slot 2: Data = 4 bytes "Test" */
        set_arg(argv, 0, "4");
        set_arg(argv, 1, "Test");
        ethoam_tlv_config(&set[ETHOAM_TLVK_DATA], ETHOAM_TLVK_DATA,
                          1, 2, (const char (*)[ETHOAM_TLV_ARG_LEN])argv);

        blen = ethoam_tlv_build(set, ETHOAM_TLVK_MAX, buf, 0, (int)sizeof(buf));
        /* Expect: (3+1) + (3+1) + (3+4) + 1(END) = 4 + 4 + 7 + 1 = 16 bytes */
        ETHOAM_EQ_INT(blen, 16, "tlv build total length");
        ETHOAM_EQ_INT(ethoam_tlv_validate(buf, blen), 0, "built chain valid");

        /* Validate all 3 TLVs are found in the built chain */
        ETHOAM_EQ_INT(ethoam_tlv_find(buf, blen, ETHOAM_TLV_PORT_STATUS, &val, &vlen), 1, "find portstatus");
        ETHOAM_EQ_INT(vlen, 1, "found portstatus len");
        ETHOAM_EQ_INT(val[0], 1, "found portstatus val");

        ETHOAM_EQ_INT(ethoam_tlv_find(buf, blen, ETHOAM_TLV_IF_STATUS, &val, &vlen), 1, "find ifstatus");
        ETHOAM_EQ_INT(vlen, 1, "found ifstatus len");
        ETHOAM_EQ_INT(val[0], 2, "found ifstatus val");

        ETHOAM_EQ_INT(ethoam_tlv_find(buf, blen, ETHOAM_TLV_DATA, &val, &vlen), 1, "find data");
        ETHOAM_EQ_INT(vlen, 4, "found data len");
        ETHOAM_CHECK(memcmp(val, "Test", 4) == 0, "found data content");

        /* Overflow test for ethoam_tlv_build */
        ETHOAM_EQ_INT(ethoam_tlv_build(set, ETHOAM_TLVK_MAX, buf, 0, 10), -1, "tlv build overflow handled");
    }
}
