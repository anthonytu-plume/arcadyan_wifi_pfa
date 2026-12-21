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
 * ethoam_tlv.h -- IEEE 802.1ag / ITU-T Y.1731 TLV codec.
 *
 * TLVs are type(1) length(2, network order) value(length); the End TLV is a
 * single zero octet with no length field.
 */
#ifndef _ETHOAM_TLV_H_
#define _ETHOAM_TLV_H_

#include <stdint.h>
#include "ethoam_common.h"
#include "ethoam_ipc.h"

/* TLV type codes */
#define ETHOAM_TLV_END          0
#define ETHOAM_TLV_SENDER_ID    1
#define ETHOAM_TLV_PORT_STATUS  2
#define ETHOAM_TLV_DATA         3
#define ETHOAM_TLV_IF_STATUS    4
#define ETHOAM_TLV_REPLY_ING    5
#define ETHOAM_TLV_REPLY_EGR    6
#define ETHOAM_TLV_LTM_EGR_ID   7
#define ETHOAM_TLV_LTR_EGR_ID   8
#define ETHOAM_TLV_ORG_SPECIFIC 31
#define ETHOAM_TLV_TEST         32

/* Which PDU a configured TLV is attached to. */
typedef enum {
    ETHOAM_TLVP_CCM = 0,
    ETHOAM_TLVP_LBM,
    ETHOAM_TLVP_LTM,
    ETHOAM_TLVP_MAX
} ethoam_tlv_pdu_t;

/* Which TLV the CLI configured. */
typedef enum {
    ETHOAM_TLVK_SENDERID = 0,
    ETHOAM_TLVK_PORTSTATUS,
    ETHOAM_TLVK_IFSTATUS,
    ETHOAM_TLVK_DATA,
    ETHOAM_TLVK_ORGSPEC,
    ETHOAM_TLVK_TESTPATTERN,
    ETHOAM_TLVK_MAX
} ethoam_tlv_kind_t;

typedef struct {
    int      enabled;
    uint8_t  type;
    uint16_t length;
    uint8_t  value[ETHOAM_TLV_VALUE_LEN];
} ethoam_tlv_t;

int  ethoam_tlv_pdu_from_name(const char *s);
int  ethoam_tlv_kind_from_name(const char *s);
const char *ethoam_tlv_kind_name(int kind);

/*
 * Encode the CLI arguments of "tlv <pdu> <kind> on ..." into slot.
 * Returns 0 on success, ETHOAM_RC_USAGE on a malformed argument list.
 */
int  ethoam_tlv_config(ethoam_tlv_t *slot, int kind, int onoff,
                       int argc, const char argv[][ETHOAM_TLV_ARG_LEN]);

/* Append one TLV.  Returns the new offset, or -1 if it would not fit. */
int  ethoam_tlv_append(uint8_t *buf, int off, int cap, uint8_t type,
                       const uint8_t *val, uint16_t len);

/* Append every enabled TLV of the set, then the End TLV. */
int  ethoam_tlv_build(const ethoam_tlv_t *set, int nkind,
                      uint8_t *buf, int off, int cap);

/* Append only the End TLV. */
int  ethoam_tlv_terminate(uint8_t *buf, int off, int cap);

/*
 * Locate the first TLV of the given type inside a TLV area.  Returns 1 when
 * found.  Rejects a length field that runs past the end of the area, which is
 * the malformed-frame case exercised by TC-STRESS-02.
 */
int  ethoam_tlv_find(const uint8_t *buf, int len, uint8_t type,
                     const uint8_t **val, uint16_t *vlen);

/* Validate a whole TLV chain; 0 when well formed. */
int  ethoam_tlv_validate(const uint8_t *buf, int len);

#endif /* _ETHOAM_TLV_H_ */
