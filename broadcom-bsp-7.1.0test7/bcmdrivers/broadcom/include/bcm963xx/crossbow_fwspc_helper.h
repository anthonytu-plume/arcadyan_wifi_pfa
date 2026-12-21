/*
    Copyright (c) 2026 Broadcom
    All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:

       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.

    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.

    :>
*/

/*
*******************************************************************************
*
* File Name  : crossbow_fwspc_helper.h
*
* Description: Crossbow FWSPC API
*
*******************************************************************************
*/

#ifndef __CROSSBOW_FWSPC_HELPER_H__
#define __CROSSBOW_FWSPC_HELPER_H__

#if defined(__KERNEL__)
#include <linux/bcm_log.h>

#if IS_ENABLED(CONFIG_BCM_DHD_CROSSBOW)
#define CROSSBOW_FWSPC_HELPER_FEATURE_TXPOST_SUPPORT
#define CROSSBOW_FWSPC_HELPER_FEATURE_TXCPLE_SUPPORT
#endif
#else /* !__KERNEL__ */
#define CROSSBOW_FWSPC_HELPER_FEATURE_TXPOST_SUPPORT
#define CROSSBOW_FWSPC_HELPER_FEATURE_TXCPLE_SUPPORT
#endif /* __KERNEL__ */

/* ---- FWSPC TXPOST offload API ---- */
#if defined(CROSSBOW_FWSPC_HELPER_FEATURE_TXPOST_SUPPORT)
typedef struct crossbow_fwspc_radio_cfg {
    uint32_t  radio_idx;
    uint32_t  fw_caps;
    /* SPC_IN response ISR, wired up by Crossbow for the lifetime of this
     * radio's FWSPC registration (see crossbow_spc_radio_register()).
     */
    int     (*spc_isr)(int irq, void *priv);
    void     *isr_priv;
} crossbow_fwspc_radio_cfg_t;

typedef struct crossbow_fwspc_frc_entry {
    uint32_t  flow_id;
    uint32_t  fifo_id;
    uint32_t  fifo_depth;
    uint64_t  fifo_base_paddr64;
    uint16_t  max_pdu_length;
    uint16_t  max_sdu_num;
    uint8_t   ifid;
    uint8_t   prio;
    uint8_t   pdu_bound;
    uint8_t   assist_enables;
} crossbow_fwspc_frc_entry_t;

/*
 * TXPOST SPC_IN request message.
 *
 * Byte-for-byte equivalent of hwspc_in_rqst_d3_txpost_t (hwspc_defs.h),
 * flattened to plain fields (no bitfields/unions) so the crossbow driver and
 * the CM7 firmware (armcc) can share the layout without including hwspc_defs.h.
 * Exactly 32 bytes. radio_idx is passed out-of-band (see crossbow_fwspc_txpost_req_arg_t).
 */
typedef struct crossbow_fwspc_txpost_request {
    uint8_t   trans_cmd;                /* HWSPC_TRANS_CMD_TXPOST */
    uint8_t   trans_id;                 /* host-allocated, echoed in response */
    uint16_t  trans_arg16;              /* sqs_client / SW WAR */

    uint16_t  assist_enables;           /* hwspc_assist_enables_t */
    uint8_t   acpe_wr;                  /* ldr_wr:4/fte_wr:4 ACPE write alloc rules */
    uint8_t   acpe_rd;                  /* pdu_rd:4/sdu_rd:4 ACPE read alloc rules */

    uint16_t  pdu_bound;                /* max LDR-WKBs to construct */
    uint16_t  sdu_threshold;            /* max TxPost WIs (SDUs) to consume */

    uint16_t  max_pdu_length;           /* max octets aggregated into a PDU */
    uint8_t   max_sdu_num;              /* max SDUs (frags) packed in a PDU */
    uint8_t   ifid;                     /* TxPost WI::ifid */

    uint16_t  flow_id;                  /* SCB flow_id */
    uint16_t  fifo_id;                  /* TxPost flowring ID */
    uint16_t  fifo_wi_index;            /* WI read index into the flowring */
    uint16_t  fifo_depth;               /* flowring depth (WI count) */

    uint64_t  fifo_base_paddr64;        /* PhyAddr of the TxPost flowring */
} crossbow_fwspc_txpost_request_t;

/*
 * TXPOST SPC_IN response message.
 *
 * Field-for-field equivalent of hwspc_in_resp_d3_txpost_t (hwspc_defs.h).
 */
typedef struct crossbow_fwspc_txpost_response {
    uint32_t  radio_idx;                /* crossbow per-radio index */

    uint8_t   trans_cmd;                /* HWSPC_TRANS_CMD_TXPOST */
    uint8_t   trans_id;                 /* echoes request trans_id */
    uint8_t   reason_code;              /* hwspc_assist_reason_code_t (EOT) */
    uint8_t   ifid;                     /* TxPost WI::ifid */

    uint16_t  pdu_count;                /* number of LDR-WKBs in the PktLIST */
    uint16_t  sdu_count;                /* number of wkb::frag[] entries made */
    uint16_t  octet_count;              /* total octets in the PktLIST */
    uint16_t  eot;                      /* end-of-transaction flag */

    uint64_t  pktlist_head_paddr64;     /* PhyAddr of PktLIST head LDR-WKB */
    uint64_t  pktlist_tail_paddr64;     /* PhyAddr of PktLIST tail LDR-WKB */
} crossbow_fwspc_txpost_response_t;

/*
 * TXCPLE SPC_OUT request message.
 *
 * Byte-for-byte equivalent of hwspc_out_rqst_d3_cple_t (hwspc_defs.h),
 * flattened (no bitfields/unions). Exactly 32 bytes. radio_idx is passed
 * out-of-band (see crossbow_fwspc_txcple_req_arg_t). trans_cmd sits at byte 0
 * — same offset as in crossbow_fwspc_txpost_request_t — so both types ride the
 * same SPC DMA queue, discriminated by trans_cmd.
 */
typedef struct crossbow_fwspc_txcple_request {
    uint8_t   trans_cmd;                /* HWSPC_TRANS_CMD_TXCPLE = 7 */
    uint8_t   trans_id;                 /* host-allocated (debug/trace only) */
    uint16_t  trans_arg16;              /* SW WAR (was pad) */

    uint16_t  assist_enables;           /* hwspc_assist_enables_t (unused by FW) */
    uint16_t  acpe_assist;              /* ACPE assist (unused by FW) */

    uint16_t  pdu_count;                /* number of LDR-WKBs in the PktLIST */
    uint16_t  sdu_count;                /* number of frags in the PktLIST */
    uint16_t  fifo_id;                  /* HWSPC_CPLENG_TX (0) */
    uint16_t  fifo_wr_idx;              /* D2H MsgBuf ring write index (was reserved) */

    uint64_t  pktlist_head_paddr64;     /* PhyAddr of PktLIST head LDR-WKB */
    uint64_t  pktlist_tail_paddr64;     /* PhyAddr of PktLIST tail LDR-WKB */
} crossbow_fwspc_txcple_request_t;

// FIXME: Review this
typedef crossbow_fwspc_txcple_request_t crossbow_fwspc_rxcple_request_t;

/*
 * On-ring SPC request: a common header followed by a union of the per-command
 * payloads. The host enqueues this (sized to the largest member) onto the one
 * SPC request DMA queue; the FW / host-software model switch on hdr.trans_cmd.
 * Both members are exactly 32 bytes so sizeof(union) == 32.
 */
typedef union crossbow_fwspc_request {
    struct {
        uint8_t   trans_cmd;
        uint8_t   trans_id;
    } hdr;
    crossbow_fwspc_txpost_request_t  txpost;
    crossbow_fwspc_txcple_request_t  txcple;
    crossbow_fwspc_rxcple_request_t  rxcple;
} crossbow_fwspc_request_t;

#if defined(__KERNEL__)

typedef struct {
    uint32_t                       radio_idx;
    uint32_t                       max;
    crossbow_fwspc_txpost_response_t  *out;
} crossbow_fwspc_txpost_response_get_arg_t;

/* Arg wrappers for the TXPOST/TXCPLE request BCM_FUN hooks — carry radio_idx
 * out-of-band since it is no longer part of the on-ring message struct.
 */
typedef struct {
    uint32_t                              radio_idx;
    const crossbow_fwspc_txpost_request_t *req;
} crossbow_fwspc_txpost_req_arg_t;

typedef struct {
    uint32_t                              radio_idx;
    const crossbow_fwspc_txcple_request_t *req;
} crossbow_fwspc_txcple_req_arg_t;

typedef struct {
    uint32_t                              radio_idx;
    const crossbow_fwspc_rxcple_request_t *req;
} crossbow_fwspc_rxcple_req_arg_t;

typedef struct {
    uint32_t                        r_idx;
    const crossbow_fwspc_frc_entry_t   *entry;
} crossbow_fwspc_frc_table_config_arg_t;

static inline int crossbow_fwspc_helper_radio_register(crossbow_fwspc_radio_cfg_t *cfg)
{
    bcmFun_t *hook = bcmFun_get(BCM_FUN_ID_CROSSBOW_FWSPC_RADIO_REGISTER);
    return hook ? hook(cfg) : BDMF_ERR_NOT_SUPPORTED;
}

static inline int crossbow_fwspc_helper_radio_unregister(uint32_t radio_idx)
{
    bcmFun_t *hook = bcmFun_get(BCM_FUN_ID_CROSSBOW_FWSPC_RADIO_UNREGISTER);
    return hook ? hook(&radio_idx) : BDMF_ERR_NOT_SUPPORTED;
}

static inline int crossbow_fwspc_helper_txpost_request(uint32_t radio_idx,
                                                        const crossbow_fwspc_txpost_request_t *r)
{
    crossbow_fwspc_txpost_req_arg_t a = { .radio_idx = radio_idx, .req = r };
    bcmFun_t *hook = bcmFun_get(BCM_FUN_ID_CROSSBOW_FWSPC_TXPOST_REQUEST);
    return hook ? hook(&a) : BDMF_ERR_NOT_SUPPORTED;
}

/* TXCPLE SPC_OUT request: fire-and-forget, no response_get counterpart. */
static inline int crossbow_fwspc_helper_txcple_request(uint32_t radio_idx,
                                                        const crossbow_fwspc_txcple_request_t *r)
{
    crossbow_fwspc_txcple_req_arg_t a = { .radio_idx = radio_idx, .req = r };
    bcmFun_t *hook = bcmFun_get(BCM_FUN_ID_CROSSBOW_FWSPC_TXCPLE_REQUEST);
    return hook ? hook(&a) : BDMF_ERR_NOT_SUPPORTED;
}

/* RXCPLE SPC_OUT request: fire-and-forget, no response_get counterpart. */
static inline int crossbow_fwspc_helper_rxcple_request(uint32_t radio_idx,
                                                        const crossbow_fwspc_rxcple_request_t *r)
{
    crossbow_fwspc_rxcple_req_arg_t a = { .radio_idx = radio_idx, .req = r };
    bcmFun_t *hook = bcmFun_get(BCM_FUN_ID_CROSSBOW_FWSPC_RXCPLE_REQUEST);
    return hook ? hook(&a) : BDMF_ERR_NOT_SUPPORTED;
}

static inline int crossbow_fwspc_helper_txpost_response_get(uint32_t radio_idx,
                                                        crossbow_fwspc_txpost_response_t *out,
                                                        uint32_t max)
{
    crossbow_fwspc_txpost_response_get_arg_t a = { .radio_idx = radio_idx,
                                                .max = max, .out = out };
    bcmFun_t *hook = bcmFun_get(BCM_FUN_ID_CROSSBOW_FWSPC_TXPOST_RESPONSE_GET);
    return hook ? hook(&a) : 0;
}

#endif /* __KERNEL__ */

#endif /* CROSSBOW_FWSPC_HELPER_FEATURE_TXPOST_SUPPORT */

#endif /* __CROSSBOW_FWSPC_HELPER_H__ */
