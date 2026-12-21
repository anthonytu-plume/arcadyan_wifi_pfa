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
 * ethoam_tlv.c -- IEEE 802.1ag / ITU-T Y.1731 TLV codec.
 */
#include <stdlib.h>
#include <string.h>

#include "ethoam_common.h"
#include "ethoam_tlv.h"

static const char *const tlv_pdu_names[ETHOAM_TLVP_MAX] = {
    "ccm", "lbm", "ltm"
};

static const char *const tlv_kind_names[ETHOAM_TLVK_MAX] = {
    "senderid", "portstatus", "ifstatus", "data", "orgspecific", "testpattern"
};

static const uint8_t tlv_kind_type[ETHOAM_TLVK_MAX] = {
    ETHOAM_TLV_SENDER_ID,
    ETHOAM_TLV_PORT_STATUS,
    ETHOAM_TLV_IF_STATUS,
    ETHOAM_TLV_DATA,
    ETHOAM_TLV_ORG_SPECIFIC,
    ETHOAM_TLV_TEST
};

int ethoam_tlv_pdu_from_name(const char *s)
{
    int i;

    for (i = 0; i < ETHOAM_TLVP_MAX; i++) {
        if (strcmp(s, tlv_pdu_names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

int ethoam_tlv_kind_from_name(const char *s)
{
    int i;

    for (i = 0; i < ETHOAM_TLVK_MAX; i++) {
        if (strcmp(s, tlv_kind_names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

const char *ethoam_tlv_kind_name(int kind)
{
    if (kind < 0 || kind >= ETHOAM_TLVK_MAX) {
        return "?";
    }
    return tlv_kind_names[kind];
}

/* Copy a string into a fixed-length field, zero padding the remainder. */
static void put_padded(uint8_t *dst, uint16_t room, const char *src)
{
    size_t n = strlen(src);

    if (n > room) {
        n = room;
    }
    (void)memcpy_s(dst, (size_t)room, src, n);
    if (room > n) {
        memset(dst + n, 0, room - n);
    }
}

int ethoam_tlv_config(ethoam_tlv_t *slot, int kind, int onoff,
                      int argc, const char argv[][ETHOAM_TLV_ARG_LEN])
{
    long v;

    if (kind < 0 || kind >= ETHOAM_TLVK_MAX) {
        return ETHOAM_RC_USAGE;
    }
    if (!onoff) {
        memset(slot, 0, sizeof(*slot));
        return ETHOAM_RC_OK;
    }

    memset(slot, 0, sizeof(*slot));
    slot->type = tlv_kind_type[kind];

    switch (kind) {
    case ETHOAM_TLVK_SENDERID: {
        /* chassIdLen chassIdSubtype chassId
         * [mgmtDomLen mgmtDom mgmtAdrLen mgmtAdr] */
        int      off = 0;
        int      req_len = 1;
        long     cid_len, cid_sub;
        long     dom_len = 0, adr_len = 0;

        if (argc != 3 && argc != 5 && argc != 7) {
            return ETHOAM_RC_USAGE;
        }
        if (ethoam_parse_int(argv[0], 0, 200, &cid_len) != 0 ||
            ethoam_parse_int(argv[1], 0, 255, &cid_sub) != 0) {
            return ETHOAM_RC_USAGE;
        }
        if (cid_len > 0) {
            req_len += 1 + (int)cid_len;
        }
        if (argc >= 5) {
            if (ethoam_parse_int(argv[3], 0, 200, &dom_len) != 0) {
                return ETHOAM_RC_USAGE;
            }
            req_len += 1 + (int)dom_len;
        }
        if (argc >= 7) {
            if (ethoam_parse_int(argv[5], 0, 200, &adr_len) != 0) {
                return ETHOAM_RC_USAGE;
            }
            req_len += 1 + (int)adr_len;
        }
        if (req_len > ETHOAM_TLV_VALUE_LEN) {
            return ETHOAM_RC_USAGE;
        }

        slot->value[off++] = (uint8_t)cid_len;
        if (cid_len > 0) {
            slot->value[off++] = (uint8_t)cid_sub;
            put_padded(slot->value + off, (uint16_t)cid_len, argv[2]);
            off += (int)cid_len;
        }
        if (argc >= 5) {
            slot->value[off++] = (uint8_t)dom_len;
            put_padded(slot->value + off, (uint16_t)dom_len, argv[4]);
            off += (int)dom_len;
        }
        if (argc >= 7) {
            slot->value[off++] = (uint8_t)adr_len;
            put_padded(slot->value + off, (uint16_t)adr_len, argv[6]);
            off += (int)adr_len;
        }
        slot->length = (uint16_t)off;
        break;
    }

    case ETHOAM_TLVK_PORTSTATUS:
    case ETHOAM_TLVK_IFSTATUS:
        if (argc < 1 || ethoam_parse_int(argv[0], 0, 255, &v) != 0) {
            return ETHOAM_RC_USAGE;
        }
        slot->value[0] = (uint8_t)v;
        slot->length   = 1;
        break;

    case ETHOAM_TLVK_DATA:
        /* totalLen data */
        if (argc < 2 ||
            ethoam_parse_int(argv[0], 1, ETHOAM_TLV_VALUE_LEN, &v) != 0) {
            return ETHOAM_RC_USAGE;
        }
        put_padded(slot->value, (uint16_t)v, argv[1]);
        slot->length = (uint16_t)v;
        break;

    case ETHOAM_TLVK_ORGSPEC: {
        /* totalLen oui subType value */
        long sub;

        if (argc < 4 ||
            ethoam_parse_int(argv[0], 4, ETHOAM_TLV_VALUE_LEN, &v) != 0 ||
            ethoam_parse_int(argv[2], 0, 255, &sub) != 0) {
            return ETHOAM_RC_USAGE;
        }
        put_padded(slot->value, 3, argv[1]);
        slot->value[3] = (uint8_t)sub;
        put_padded(slot->value + 4, (uint16_t)(v - 4), argv[3]);
        slot->length = (uint16_t)v;
        break;
    }

    case ETHOAM_TLVK_TESTPATTERN: {
        /* totalLen patType patData */
        long pt;

        if (argc < 3 ||
            ethoam_parse_int(argv[0], 1, ETHOAM_TLV_VALUE_LEN, &v) != 0 ||
            ethoam_parse_int(argv[1], 0, 255, &pt) != 0) {
            return ETHOAM_RC_USAGE;
        }
        slot->value[0] = (uint8_t)pt;
        put_padded(slot->value + 1, (uint16_t)(v - 1), argv[2]);
        slot->length = (uint16_t)v;
        break;
    }

    default:
        return ETHOAM_RC_USAGE;
    }

    slot->enabled = 1;
    return ETHOAM_RC_OK;
}

int ethoam_tlv_append(uint8_t *buf, int off, int cap, uint8_t type,
                      const uint8_t *val, uint16_t len)
{
    if (off < 0 || off + 3 + (int)len > cap) {
        return -1;
    }
    buf[off++] = type;
    buf[off++] = (uint8_t)(len >> 8);
    buf[off++] = (uint8_t)(len & 0xFF);
    if (len > 0 && val != NULL) {
        (void)memcpy_s(buf + off, (size_t)(cap - off), val, (size_t)len);
    }
    return off + (int)len;
}

int ethoam_tlv_terminate(uint8_t *buf, int off, int cap)
{
    if (off < 0 || off + 1 > cap) {
        return -1;
    }
    buf[off++] = ETHOAM_TLV_END;
    return off;
}

int ethoam_tlv_build(const ethoam_tlv_t *set, int nkind,
                     uint8_t *buf, int off, int cap)
{
    int i;

    for (i = 0; i < nkind; i++) {
        if (!set[i].enabled) {
            continue;
        }
        off = ethoam_tlv_append(buf, off, cap, set[i].type,
                                set[i].value, set[i].length);
        if (off < 0) {
            return -1;
        }
    }
    return ethoam_tlv_terminate(buf, off, cap);
}

int ethoam_tlv_find(const uint8_t *buf, int len, uint8_t type,
                    const uint8_t **val, uint16_t *vlen)
{
    int off = 0;

    while (off < len) {
        uint8_t  t = buf[off];
        uint16_t l;

        if (t == ETHOAM_TLV_END) {
            return 0;
        }
        if (off + 3 > len) {
            return 0;               /* truncated inside a TLV header */
        }
        l = (uint16_t)((buf[off + 1] << 8) | buf[off + 2]);
        if (off + 3 + (int)l > len) {
            return 0;               /* length field runs past the frame */
        }
        if (t == type) {
            if (val != NULL) {
                *val = buf + off + 3;
            }
            if (vlen != NULL) {
                *vlen = l;
            }
            return 1;
        }
        off += 3 + (int)l;
    }
    return 0;
}

int ethoam_tlv_validate(const uint8_t *buf, int len)
{
    int off = 0;

    while (off < len) {
        uint16_t l;

        if (buf[off] == ETHOAM_TLV_END) {
            return 0;
        }
        if (off + 3 > len) {
            return -1;
        }
        l = (uint16_t)((buf[off + 1] << 8) | buf[off + 2]);
        if (off + 3 + (int)l > len) {
            return -1;
        }
        off += 3 + (int)l;
    }
    return 0;
}
