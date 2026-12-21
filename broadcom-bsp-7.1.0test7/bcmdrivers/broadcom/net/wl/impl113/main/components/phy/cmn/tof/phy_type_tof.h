/*
 * TOF module internal interface (to PHY specific implementation).
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 * $Id: phy_type_tof.h 866796 2026-01-23 21:15:34Z $
 */

#ifndef _phy_type_tof_h_
#define _phy_type_tof_h_

#include <phy_tof.h>
#include <phy_tof_api.h>
#include <bcm_math.h>

/*
 * PHY type implementation interface.
 *
 * Each PHY type implements the following functionality and registers the functions
 * via a vtbl/ftbl defined below, along with a context 'ctx' pointer.
 */
typedef void phy_type_tof_ctx_t;

typedef int (*phy_type_tof_init_fn_t)(phy_type_tof_ctx_t *ctx);
typedef int (*phy_type_tof_fn_t)(phy_type_tof_ctx_t *ctx, bool enter, bool tx, bool hw_adj,
	bool seq_en, int core, int emu_delay);
typedef void (*phy_type_tof_cmd_fn_t)(phy_type_tof_ctx_t *ctx, bool seq, int emu_delay);
typedef int (*phy_type_tof_info_fn_t)(phy_type_tof_ctx_t *ctx, wlc_phy_tof_info_t *tof_info,
	wlc_phy_tof_info_type_t tof_info_mask, uint8  core);
typedef int (*phy_type_tof_kvalue_fn_t)(phy_type_tof_ctx_t *ctx, chanspec_t chanspec,
	uint32 rspecidx, uint32 *kip, uint32 *ktp, uint8 flag, chanspec_t peer_chspec);
typedef int (*phy_type_chan_freq_response_fn_t)(phy_type_tof_ctx_t *ctx, int len, int nbits,
	bool swap_pn_half, uint32 offset, cint32* H, uint32* Hraw, uint8 core, uint8 sts,
	const bool single_core, bool tdcs_en, bool he_frm);
typedef int (*phy_type_tof_phyts_setup_fn_t)(phy_type_tof_ctx_t *ctx, bool setup, uint8 role);
typedef int (*phy_type_tof_phyts_read_sc_fn_t)(phy_type_tof_ctx_t *ctx, cint16 *sc_mem);
typedef int (*phy_type_tof_phyts_enable_sc_fn_t)(phy_type_tof_ctx_t *ctx);
typedef int (*phy_type_tof_phyts_pkt_detect_fn_t)(phy_type_tof_ctx_t *ctx, cint16 *sc_mem);
typedef int (*phy_type_tof_phyts_mf_fn_t)(phy_type_tof_ctx_t *ctx, cint16 *sc_mem,
	uint32 *ts, bool mode);
typedef int (*phy_type_tof_phyts_loopback_fn_t)(phy_type_tof_ctx_t *ctx, bool setup);
typedef int (*phy_type_tof_phyts_set_txpwr_fn_t)(phy_type_tof_ctx_t *ctx,
	int8 txpwr_dbm);
typedef int (*phy_type_tof_phyts_get_sc_read_buf_sz_fn_t)(phy_type_tof_ctx_t *ctx,
	uint32 *sc_read_buf_sz);

typedef struct {
	phy_type_tof_init_fn_t init_tof;
	phy_type_tof_fn_t tof;
	phy_type_tof_cmd_fn_t cmd;
	phy_type_tof_info_fn_t info;
	phy_type_tof_kvalue_fn_t kvalue;
	phy_type_chan_freq_response_fn_t chan_freq_response;
	phy_type_tof_ctx_t *ctx;
	phy_type_tof_phyts_setup_fn_t phyts_setup;
	phy_type_tof_phyts_read_sc_fn_t phyts_read_sc;
	phy_type_tof_phyts_enable_sc_fn_t phyts_enable_sc;
	phy_type_tof_phyts_pkt_detect_fn_t phyts_pkt_detect;
	phy_type_tof_phyts_mf_fn_t phyts_mf;
	phy_type_tof_phyts_loopback_fn_t phyts_loopback;
	phy_type_tof_phyts_set_txpwr_fn_t phyts_set_txpwr;
	phy_type_tof_phyts_get_sc_read_buf_sz_fn_t phyts_get_sc_read_buf_sz;
} phy_type_tof_fns_t;

/*
 * Register/unregister PHY type implementation to the common of the TOF module.
 * It returns BCME_XXXX.
 */
int phy_tof_register_impl(phy_tof_info_t *ti, phy_type_tof_fns_t *fns);
void phy_tof_unregister_impl(phy_tof_info_t *ti);

#endif /* _phy_type_tof_h_ */
