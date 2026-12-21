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
 * ethoam_wire.h -- on-the-wire PDU layouts.
 *
 * The L2 header and the PDU are modelled separately: with VLAN or QinQ the PDU
 * no longer starts at a fixed offset, so a single struct cannot overlay both
 * tagged and untagged frames.  ethoam_socket.c is the only module that
 * converts between ethoam_l2_ctx_t and wire bytes, so every engine sees a
 * tag-agnostic PDU pointer.
 */
#ifndef _ETHOAM_WIRE_H_
#define _ETHOAM_WIRE_H_

#include <stdint.h>

#pragma pack(push, 1)

typedef struct {
    uint16_t tpid;                  /* 0x8100 or 0x88A8 */
    uint16_t tci;                   /* PCP : DEI : VID */
} ethoam_vlan_tag_t;

typedef struct {                    /* parse/encode context, not a wire struct */
    uint8_t           dest_mac[6];
    uint8_t           src_mac[6];
    uint8_t           ntags;        /* 0 untagged, 1 802.1Q, 2 QinQ */
    ethoam_vlan_tag_t tag[2];       /* tag[0] outer (-v), tag[1] inner (-w) */
    uint16_t          ethertype;    /* 0x8809 or 0x8902 */
} ethoam_l2_ctx_t;

/* --------------------------- IEEE 802.3ah ------------------------------- */

typedef struct {
    uint8_t  subtype;               /* 0x03 */
    uint16_t flags;                 /* b0 link fault, b1 dying gasp, b2 critical event */
    uint8_t  code;                  /* 00 info, 01 event, 02 var req, 03 var resp,
                                     * 04 loopback control, FE org specific */
} ethoam_3ah_hdr_t;                 /* 4 bytes */

typedef struct {
    uint8_t  tlv_type;              /* 01 local info, 02 remote info */
    uint8_t  length;                /* 0x10 */
    uint8_t  oam_version;           /* 0x01 */
    uint16_t revision;
    uint8_t  state;                 /* b0 forward, b1 loopback */
    uint8_t  oam_config;            /* b0 active, b1 unidir, b2 lb, b3 link events,
                                     * b4 variable retrieval; +vr+le+lb+ac = 0x1D */
    uint16_t oam_pdu_config;
    uint8_t  oui[3];                /* 00:10:18 */
    uint32_t vendor_info;
} ethoam_3ah_info_tlv_t;            /* 16 bytes */

typedef struct {
    ethoam_3ah_hdr_t hdr;           /* code = 0x04 */
    uint8_t          command;       /* 01 enable remote loopback, 02 disable */
} ethoam_3ah_loopback_pdu_t;

/* ----------------- IEEE 802.1ag and ITU-T Y.1731 ------------------------ */

typedef struct {
    uint8_t  lvl_ver;               /* b7-5 MD/MEG level, b4-0 version;
                                     * per opcode, see ethoam_pdu_version() */
    uint8_t  opcode;
    uint8_t  flags;                 /* CCM: b7 RDI, b2-0 period */
    uint8_t  first_tlv_offset;
} ethoam_1ag_common_hdr_t;          /* 4 bytes */

enum {
    ETHOAM_OPCODE_CCM = 1,  ETHOAM_OPCODE_LBR = 2,  ETHOAM_OPCODE_LBM = 3,
    ETHOAM_OPCODE_LTR = 4,  ETHOAM_OPCODE_LTM = 5,  ETHOAM_OPCODE_AIS = 33,
    ETHOAM_OPCODE_LCK = 35, ETHOAM_OPCODE_LMR = 42, ETHOAM_OPCODE_LMM = 43,
    ETHOAM_OPCODE_DMR = 46, ETHOAM_OPCODE_DMM = 47, ETHOAM_OPCODE_SLR = 54,
    ETHOAM_OPCODE_SLM = 55
};

typedef struct {                    /* CCM, first_tlv_offset = 70 */
    ethoam_1ag_common_hdr_t hdr;
    uint32_t seq_number;
    uint16_t mep_id;                /* 13 LSBs used; b15-13 zero */
    uint8_t  meg_id[48];
    uint8_t  itu_reserved[16];
} ethoam_1ag_ccm_pdu_t;

typedef struct {                    /* LBM / LBR, first_tlv_offset = 4 */
    ethoam_1ag_common_hdr_t hdr;
    uint32_t transaction_id;
} ethoam_1ag_lbm_pdu_t;

typedef struct {                    /* LTM, first_tlv_offset = 17 */
    ethoam_1ag_common_hdr_t hdr;
    uint32_t transaction_id;
    uint8_t  ttl;
    uint8_t  orig_mac[6];
    uint8_t  target_mac[6];
} ethoam_1ag_ltm_pdu_t;

typedef struct {                    /* LTR, first_tlv_offset = 6 */
    ethoam_1ag_common_hdr_t hdr;
    uint32_t transaction_id;
    uint8_t  ttl;
    uint8_t  relay_action;          /* 1 RlyHit, 2 RlyFDB, 3 RlyMPDB */
} ethoam_1ag_ltr_pdu_t;

/*
 * DMM / DMR, first_tlv_offset = 32.  Y.1731 Figures 9.15-1 and 9.16-1 define
 * the 32-octet body as exactly four 8-octet timestamp slots, back to back.
 * There is no 4-octet reserved field anywhere in it.  A slot the sender does
 * not fill is transmitted as zeroes -- the responder leaves RxTimeStampb zero
 * and the initiator takes T4 from its own receive timestamp -- but the slot
 * still occupies its full 8 octets, so every following field stays aligned.
 */
typedef struct {
    ethoam_1ag_common_hdr_t hdr;
    uint32_t tx_ts_f_sec;           /* T1 TxTimeStampf */
    uint32_t tx_ts_f_nsec;
    uint32_t rx_ts_f_sec;           /* T2 RxTimeStampf */
    uint32_t rx_ts_f_nsec;
    uint32_t tx_ts_b_sec;           /* T3 TxTimeStampb */
    uint32_t tx_ts_b_nsec;
    uint32_t rx_ts_b_sec;           /* T4 RxTimeStampb, zero on the wire */
    uint32_t rx_ts_b_nsec;
} ethoam_y1731_dmm_pdu_t;           /* 4 + 32 = 36 bytes */

/*
 * LMM / LMR, first_tlv_offset = 12.  Y.1731 Figures 9.12-1 and 9.13-1 define
 * a 12-octet body of exactly three 4-octet counters, with the End TLV at
 * octet 17.  There is no trailing reserved word.
 */
typedef struct {
    ethoam_1ag_common_hdr_t hdr;
    uint32_t tx_fc_f;
    uint32_t rx_fc_f;
    uint32_t tx_fc_b;
} ethoam_y1731_lmm_pdu_t;           /* 4 + 12 = 16 bytes */

typedef struct {                    /* SLM / SLR, first_tlv_offset = 16 */
    ethoam_1ag_common_hdr_t hdr;
    uint16_t src_mep_id;            /* 13 LSBs used; b15-13 zero */
    uint16_t rsp_mep_id;            /* 13 LSBs used; b15-13 zero */
    uint32_t test_id;
    uint32_t tx_fc_f;
    uint32_t tx_fc_b;               /* reserved in SLM, set by responder in SLR */
} ethoam_y1731_slm_pdu_t;

typedef struct {                    /* AIS / LCK, first_tlv_offset = 0 */
    ethoam_1ag_common_hdr_t hdr;
} ethoam_y1731_ais_pdu_t;

#pragma pack(pop)

/* first_tlv_offset is counted from the octet immediately following the
 * first_tlv_offset field itself. */
#define ETHOAM_FTO_CCM   70
#define ETHOAM_FTO_LBM    4
#define ETHOAM_FTO_LTM   17
#define ETHOAM_FTO_LTR    6
#define ETHOAM_FTO_DMM   32
#define ETHOAM_FTO_LMM   12
/*
 * Length octet of an ICC-based (Format 32) MEG ID, per Y.1731 Annex A.1
 * Figure A.2.  A fixed property of the format, not the configured name.
 */
#define ETHOAM_MEG_ID_ICC_LEN  13

#define ETHOAM_FTO_SLM   16
#define ETHOAM_FTO_AIS    0

#define ETHOAM_LVL_VER(level)   ((uint8_t)(((level) & 0x07) << 5))
#define ETHOAM_LVL_OF(lvl_ver)  ((uint8_t)(((lvl_ver) >> 5) & 0x07))
#define ETHOAM_VER_OF(lvl_ver)  ((uint8_t)((lvl_ver) & 0x1F))

/* Level and an explicit version, for the PDUs that are not version 0. */
#define ETHOAM_LVL_VER_V(level, ver) \
    ((uint8_t)((((level) & 0x07) << 5) | ((ver) & 0x1F)))

/* Highest version this implementation understands (ITU-T Y.1731 clause 9). */
#define ETHOAM_VER_MAX           1

/*
 * Y.1731 clause 9 specifies the PDU version per opcode; there is no single
 * version for the protocol.  DMM/DMR and LMM/LMR are version 1, every other
 * PDU this suite emits is version 0.  Sending the wrong version is not
 * cosmetic: a conforming peer does not answer a version-0 DMM at all.
 *
 * A reply must instead echo the version of the request it answers, so
 * responders pass ETHOAM_VER_OF(request) through and do not call this.
 */
static inline uint8_t ethoam_pdu_version(uint8_t opcode)
{
    switch (opcode) {
    case ETHOAM_OPCODE_DMM:
    case ETHOAM_OPCODE_DMR:
    case ETHOAM_OPCODE_LMM:
    case ETHOAM_OPCODE_LMR:
        return 1;
    default:
        return 0;
    }
}

#define ETHOAM_CCM_FLAG_RDI     0x80
#define ETHOAM_CCM_PERIOD(f)    ((uint8_t)((f) & 0x07))

#endif /* _ETHOAM_WIRE_H_ */
