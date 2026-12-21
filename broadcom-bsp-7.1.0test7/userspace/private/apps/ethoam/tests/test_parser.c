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
 * test_parser.c -- PDU field offsets and sizes.
 *
 * These are wire-format regression guards, checked against the figures in
 * ITU-T G.8013/Y.1731 rather than against the design document.  An earlier
 * revision asserted a DMM/DMR body of TxTimeStampf 8 + reserved 4 +
 * RxTimeStampf 8 + TxTimeStampb 8 + reserved 4.  That 4-octet reserved field
 * does not exist in Figure 9.15-1: the body is four 8-octet timestamp slots.
 * Because the design document, the struct and this test all encoded the same
 * invented field, they agreed with each other and the error survived until a
 * conforming peer parsed the frames.  Assertions here must cite the ITU
 * figure, never the design document.
 */
#include <stddef.h>

#include "ethoam_test.h"
#include "ethoam_common.h"
#include "ethoam_tlv.h"
#include "ethoam_wire.h"

void test_parser(void)
{
    ETHOAM_EQ_INT(sizeof(ethoam_vlan_tag_t), 4, "sizeof vlan tag");

    ETHOAM_EQ_INT(sizeof(ethoam_3ah_hdr_t), 4, "sizeof 3ah hdr");
    ETHOAM_EQ_INT(sizeof(ethoam_3ah_info_tlv_t), 16, "sizeof 3ah info tlv");
    ETHOAM_EQ_INT(sizeof(ethoam_3ah_loopback_pdu_t), 5, "sizeof 3ah lb pdu");
    ETHOAM_EQ_INT(offsetof(ethoam_3ah_hdr_t, code), 3, "3ah code offset");

    ETHOAM_EQ_INT(sizeof(ethoam_1ag_common_hdr_t), 4, "sizeof cfm hdr");

    /* CCM: 4 + 70 = 74 octets, first_tlv_offset 70. */
    ETHOAM_EQ_INT(sizeof(ethoam_1ag_ccm_pdu_t), 74, "sizeof ccm");
    ETHOAM_EQ_INT(sizeof(ethoam_1ag_ccm_pdu_t) -
                  sizeof(ethoam_1ag_common_hdr_t),
                  ETHOAM_FTO_CCM, "ccm first_tlv_offset");
    ETHOAM_EQ_INT(offsetof(ethoam_1ag_ccm_pdu_t, mep_id), 8, "ccm mep_id");
    ETHOAM_EQ_INT(offsetof(ethoam_1ag_ccm_pdu_t, meg_id), 10, "ccm meg_id");

    ETHOAM_EQ_INT(sizeof(ethoam_1ag_lbm_pdu_t), 8, "sizeof lbm");
    ETHOAM_EQ_INT(sizeof(ethoam_1ag_lbm_pdu_t) -
                  sizeof(ethoam_1ag_common_hdr_t),
                  ETHOAM_FTO_LBM, "lbm first_tlv_offset");

    ETHOAM_EQ_INT(sizeof(ethoam_1ag_ltm_pdu_t), 21, "sizeof ltm");
    ETHOAM_EQ_INT(sizeof(ethoam_1ag_ltm_pdu_t) -
                  sizeof(ethoam_1ag_common_hdr_t),
                  ETHOAM_FTO_LTM, "ltm first_tlv_offset");
    ETHOAM_EQ_INT(sizeof(ethoam_1ag_ltr_pdu_t), 10, "sizeof ltr");
    ETHOAM_EQ_INT(sizeof(ethoam_1ag_ltr_pdu_t) -
                  sizeof(ethoam_1ag_common_hdr_t),
                  ETHOAM_FTO_LTR, "ltr first_tlv_offset");

    /*
     * DMM/DMR: 4 + 32 = 36 octets.  Y.1731 Figure 9.15-1 / 9.16-1: the body is
     * four 8-octet slots -- TxTimeStampf, RxTimeStampf, TxTimeStampb,
     * RxTimeStampb -- at octets 5, 13, 21 and 29, i.e. struct offsets 4, 12,
     * 20 and 28.
     */
    ETHOAM_EQ_INT(sizeof(ethoam_y1731_dmm_pdu_t), 36, "sizeof dmm");
    ETHOAM_EQ_INT(sizeof(ethoam_y1731_dmm_pdu_t) -
                  sizeof(ethoam_1ag_common_hdr_t),
                  ETHOAM_FTO_DMM, "dmm first_tlv_offset");
    ETHOAM_EQ_INT(offsetof(ethoam_y1731_dmm_pdu_t, tx_ts_f_sec), 4,
                  "dmm TxTimeStampf");
    ETHOAM_EQ_INT(offsetof(ethoam_y1731_dmm_pdu_t, rx_ts_f_sec), 12,
                  "dmm RxTimeStampf");
    ETHOAM_EQ_INT(offsetof(ethoam_y1731_dmm_pdu_t, tx_ts_b_sec), 20,
                  "dmm TxTimeStampb");
    ETHOAM_EQ_INT(offsetof(ethoam_y1731_dmm_pdu_t, rx_ts_b_sec), 28,
                  "dmm RxTimeStampb");

    ETHOAM_EQ_INT(sizeof(ethoam_y1731_lmm_pdu_t), 16, "sizeof lmm");
    ETHOAM_EQ_INT(sizeof(ethoam_y1731_lmm_pdu_t) -
                  sizeof(ethoam_1ag_common_hdr_t),
                  ETHOAM_FTO_LMM, "lmm first_tlv_offset");

    ETHOAM_EQ_INT(sizeof(ethoam_y1731_slm_pdu_t), 20, "sizeof slm");
    ETHOAM_EQ_INT(sizeof(ethoam_y1731_slm_pdu_t) -
                  sizeof(ethoam_1ag_common_hdr_t),
                  ETHOAM_FTO_SLM, "slm first_tlv_offset");

    ETHOAM_EQ_INT(sizeof(ethoam_y1731_ais_pdu_t), 4, "sizeof ais");

    /* Level lives in the top three bits of lvl_ver. */
    ETHOAM_EQ_INT(ETHOAM_LVL_VER(7), 0xE0, "level 7 encoding");
    ETHOAM_EQ_INT(ETHOAM_LVL_OF(0xE0), 7, "level 7 decoding");
    ETHOAM_EQ_INT(ETHOAM_VER_OF(0xE0), 0, "version decoding");

    /* Opcode values are normative. */
    ETHOAM_EQ_INT(ETHOAM_OPCODE_CCM, 1,  "opcode ccm");
    ETHOAM_EQ_INT(ETHOAM_OPCODE_LBR, 2,  "opcode lbr");
    ETHOAM_EQ_INT(ETHOAM_OPCODE_LBM, 3,  "opcode lbm");
    ETHOAM_EQ_INT(ETHOAM_OPCODE_LTR, 4,  "opcode ltr");
    ETHOAM_EQ_INT(ETHOAM_OPCODE_LTM, 5,  "opcode ltm");
    ETHOAM_EQ_INT(ETHOAM_OPCODE_AIS, 33, "opcode ais");
    ETHOAM_EQ_INT(ETHOAM_OPCODE_LCK, 35, "opcode lck");
    ETHOAM_EQ_INT(ETHOAM_OPCODE_LMR, 42, "opcode lmr");
    ETHOAM_EQ_INT(ETHOAM_OPCODE_LMM, 43, "opcode lmm");
    ETHOAM_EQ_INT(ETHOAM_OPCODE_DMR, 46, "opcode dmr");
    ETHOAM_EQ_INT(ETHOAM_OPCODE_DMM, 47, "opcode dmm");
    ETHOAM_EQ_INT(ETHOAM_OPCODE_SLR, 54, "opcode slr");
    ETHOAM_EQ_INT(ETHOAM_OPCODE_SLM, 55, "opcode slm");

    /*
     * Per-opcode PDU version (Y.1731 clause 9).  Guarded because the whole
     * suite previously emitted version 0 for every opcode, which a conforming
     * peer answers with silence rather than an error -- invisible without a
     * second implementation on the wire.
     */
    ETHOAM_EQ_INT(ethoam_pdu_version(ETHOAM_OPCODE_DMM), 1, "dmm version 1");
    ETHOAM_EQ_INT(ethoam_pdu_version(ETHOAM_OPCODE_DMR), 1, "dmr version 1");
    ETHOAM_EQ_INT(ethoam_pdu_version(ETHOAM_OPCODE_LMM), 1, "lmm version 1");
    ETHOAM_EQ_INT(ethoam_pdu_version(ETHOAM_OPCODE_LMR), 1, "lmr version 1");
    ETHOAM_EQ_INT(ethoam_pdu_version(ETHOAM_OPCODE_SLM), 0, "slm version 0");
    ETHOAM_EQ_INT(ethoam_pdu_version(ETHOAM_OPCODE_SLR), 0, "slr version 0");
    ETHOAM_EQ_INT(ethoam_pdu_version(ETHOAM_OPCODE_CCM), 0, "ccm version 0");
    ETHOAM_EQ_INT(ethoam_pdu_version(ETHOAM_OPCODE_LBM), 0, "lbm version 0");
    ETHOAM_EQ_INT(ethoam_pdu_version(ETHOAM_OPCODE_LTM), 0, "ltm version 0");

    /* Level and an explicit version share the octet without overlapping. */
    ETHOAM_EQ_INT(ETHOAM_LVL_VER_V(3, 1), 0x61, "level 3 version 1");
    ETHOAM_EQ_INT(ETHOAM_LVL_OF(0x61), 3, "level from 0x61");
    ETHOAM_EQ_INT(ETHOAM_VER_OF(0x61), 1, "version from 0x61");

    /*
     * ICC-based MEG ID length is a constant of the format (Y.1731 Annex A.1
     * Figure A.2), not the length of the configured MEG name.
     */
    ETHOAM_EQ_INT(ETHOAM_MEG_ID_ICC_LEN, 13, "icc meg id length");

    /*
     * 802.3ah State field Parser Action is an enumeration (Table 57-7), not a
     * set of independent flags.  Loopback is the value 01; 10 means DISCARD,
     * and sending it told every conforming peer that loopback was off.
     */
    ETHOAM_EQ_INT(ETHOAM_3AH_STATE_PARSER_FWD,  0x00, "parser action fwd");
    ETHOAM_EQ_INT(ETHOAM_3AH_STATE_PARSER_LB,   0x01, "parser action lb");
    ETHOAM_EQ_INT(ETHOAM_3AH_STATE_PARSER_DISC, 0x02, "parser action discard");
    ETHOAM_EQ_INT(ETHOAM_3AH_STATE_MUX_DISCARD, 0x04, "mux action discard");

    /* LTR Egress Identifier TLV: type 8, 16-octet value. */
    ETHOAM_EQ_INT(ETHOAM_TLV_LTM_EGR_ID, 7, "tlv ltm egress id");
    ETHOAM_EQ_INT(ETHOAM_TLV_LTR_EGR_ID, 8, "tlv ltr egress id");
}
