/*
 * TOF module implementation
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
 *
 * $Id: phy_tof.c 866796 2026-01-23 21:15:34Z $
 */

#ifdef WL_PROXDETECT
#include <phy_dbg.h>
#include <phy_mem.h>
#include <phy_tof_api.h>
#include "phy_type_tof.h"
#include <phy_tof.h>
#include <phy_misc_api.h>

/* module private states */
struct phy_tof_info {
	phy_info_t *pi;
	phy_type_tof_fns_t *fns;
};

/* module private states memory layout */
typedef struct {
	phy_tof_info_t info;
	phy_type_tof_fns_t fns;
} phy_tof_mem_t;

/* local function declaration */
static int phy_tof_init(phy_init_ctx_t *ctx);

/* attach/detach */
phy_tof_info_t *
BCMATTACHFN(phy_tof_attach)(phy_info_t *pi)
{
	phy_tof_info_t *info;

	PHY_TRACE(("%s\n", __FUNCTION__));

	/* allocate attach info storage */
	if ((info = phy_malloc(pi, sizeof(phy_tof_mem_t))) == NULL) {
		PHY_ERROR(("%s: phy_malloc failed\n", __FUNCTION__));
		goto fail;
	}
	info->pi = pi;
	info->fns = &((phy_tof_mem_t *)info)->fns;

	/* register init fn */
	if (phy_init_add_init_fn(pi->initi, phy_tof_init, info, PHY_INIT_TOF) != BCME_OK) {
		PHY_ERROR(("%s: phy_init_add_init_fn failed\n", __FUNCTION__));
		goto fail;
	}

	return info;

	/* error */
fail:
	phy_tof_detach(info);
	return NULL;
}

void
BCMATTACHFN(phy_tof_detach)(phy_tof_info_t *info)
{
	phy_info_t *pi;

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (info == NULL) {
		PHY_INFORM(("%s: null tof module\n", __FUNCTION__));
		return;
	}

	pi = info->pi;
	phy_mfree(pi, info, sizeof(phy_tof_mem_t));
}

/* register phy type specific implementations */
int
BCMATTACHFN(phy_tof_register_impl)(phy_tof_info_t *ti, phy_type_tof_fns_t *fns)
{
	PHY_TRACE(("%s\n", __FUNCTION__));

	*ti->fns = *fns;
	return BCME_OK;
}

void
BCMATTACHFN(phy_tof_unregister_impl)(phy_tof_info_t *ti)
{
	PHY_TRACE(("%s\n", __FUNCTION__));
}

/* TOF init */
static int
WLBANDINITFN(phy_tof_init)(phy_init_ctx_t *ctx)
{
	phy_tof_info_t *tofi = (phy_tof_info_t *)ctx;
	phy_type_tof_fns_t *fns = tofi->fns;

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (fns->init_tof != NULL) {
		return (fns->init_tof)(fns->ctx);
	}
	return BCME_OK;
}

/* Configure phy appropiately for RTT measurements */
int
wlc_phy_tof(phy_info_t *pi, bool enter, bool tx, bool hw_adj, bool seq_en, int core, int emu_delay)
{
	int err;

	phy_tof_info_t *info = pi->tofi;
	phy_type_tof_fns_t *fns = info->fns;

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (fns->tof != NULL) {
		if (enter) {
			if (TOF_INPROG_PHY(pi)) {
				return BCME_BUSY;
			}
			wlc_phy_hold_upd(pi, PHY_HOLD_FOR_TOF, enter);
		}
		err = (fns->tof)(fns->ctx,  enter, tx, hw_adj, seq_en, core, emu_delay);
		if (!enter) {
			wlc_phy_hold_upd(pi, PHY_HOLD_FOR_TOF, enter);
		}
		return err;
	} else {
		return BCME_UNSUPPORTED;
	}
}

uint8 phy_tof_num_cores(phy_info_t *pi)
{
	return (uint8)pi->pubpi->phy_corenum;
}

/* Get channel frequency response for deriving 11v rx timestamp */
int
phy_tof_chan_freq_response_api(phy_info_t *pi, int len, int nbits, int32* Hr, int32* Hi,
		uint32* Hraw, const bool single_core, uint8 num_sts, bool collect_offset,
		bool tdcs_en, bool he_frm)
{
	bool swap_pn_half = (Hr != NULL) ? TRUE : FALSE;
	int ret_val = 0;
	uint8 core, sts;
	uint32 offset;
	uint32* Hraw_tmp;

	const uint8 num_cores = PHYCORENUM((pi)->pubpi->phy_corenum);

	uint8 core_max = (single_core) ? 1 : num_cores;
	uint8 sts_max = (single_core) ? 1 : num_sts;

	phy_tof_info_t *tofi = pi->tofi;
	phy_type_tof_fns_t *fns = tofi->fns;

	PHY_TRACE(("%s\n", __FUNCTION__));
	if (fns->chan_freq_response != NULL) {
		for (core = 0; core < core_max; core++) {
			for (sts = 0; ((sts < sts_max) && (ret_val == 0)); sts++) {
				offset = len*(single_core ? (collect_offset ? num_cores : 0)
					       : (sts + core*num_sts));
				Hraw_tmp = Hraw ? (Hraw + offset) : Hraw;
				ret_val += (fns->chan_freq_response)(fns->ctx, len, nbits,
						swap_pn_half, offset, ((cint32 *)Hr),
						Hraw_tmp, core, sts, single_core, tdcs_en, he_frm);
			}
		}
	} else {
		ret_val = BCME_UNSUPPORTED;
	}
	return ret_val;
}

/* Extract information from status bytes of last rxd frame */
int wlc_phy_tof_info(phy_info_t *pi, wlc_phy_tof_info_t *tof_info,
	wlc_phy_tof_info_type_t tof_info_mask, uint8 core)
{
	phy_tof_info_t *info = pi->tofi;
	phy_type_tof_fns_t *fns = info->fns;

	if (fns->info != NULL) {
		return (fns->info)(fns->ctx, tof_info, tof_info_mask, core);
	} else {
		return BCME_UNSUPPORTED;
	}
}

/* Do any phy specific setup needed for each command */
void phy_tof_cmd(phy_info_t *pi, bool seq, int emu_delay)
{
	phy_tof_info_t *info = pi->tofi;
	phy_type_tof_fns_t *fns = info->fns;

	if (fns->cmd != NULL) {
	  return (fns->cmd)(fns->ctx, seq, emu_delay);
	}
}

/* Get TOF K value for initiator and target */
int
wlc_phy_tof_kvalue(phy_info_t *pi, chanspec_t chanspec, uint32 rspecidx, uint32 *kip,
uint32 *ktp, uint8 seq_en, chanspec_t peer_chspec)
{
	phy_tof_info_t *info = pi->tofi;
	phy_type_tof_fns_t *fns = info->fns;

	if (fns->kvalue != NULL) {
		return (fns->kvalue)(fns->ctx,  chanspec, rspecidx, kip, ktp, seq_en, peer_chspec);
	}

	return -1;
}

/* Get TOF K value for initiator and target */
int
wlc_phy_kvalue(phy_info_t *pi, chanspec_t chanspec, uint32 rspecidx, uint32 *kip,
uint32 *ktp, uint8 seq_en)
{
	phy_tof_info_t *info = pi->tofi;
	phy_type_tof_fns_t *fns = info->fns;
	chanspec_t peer_chspec = chanspec;

	if (fns->kvalue != NULL) {
		return (fns->kvalue)(fns->ctx,  chanspec, rspecidx, kip, ktp, seq_en, peer_chspec);
	}

	return -1;
}

#ifdef WL_PROXD_GDCOMP
/* Group delay compensation */
/* theta is in 19bits format. Hence 3.1416 - > 2^19 -> 524288 */
/* It uses 20 bits to represent (-PI to PI) */
#define CORDIC32_PI_FRAC_BITS 19u
/* PI(deg) s(15,16) 180 << 16 */
#define PI_DEG 11796480u
#define FIXED_PHASE(DELAY, N) (2u * PI_DEG * DELAY/(N))
#define SIGN(X) (X < 0) ? (1) : (0)
#define ADJUST_PHASE(X) ((X >> 28u) == 0x7)
void
phy_tof_gdcomp(cint32* H, int32 theta, int nfft, int delay_imp)
{
	math_fixed theta_k = 0;
	math_cint32 exp_val, tmp;
	int k;

	if (theta == 0)
		return;

	/* Convert theta (pi->1<<19) to degs s(15,16) -> pi(deg)(s(15,16))/2^19 */
	theta = (int32)(((int64) theta * PI_DEG) >> (CORDIC32_PI_FRAC_BITS));
	/* Apply a fixed integer group delay equal to FIXED_DELAY no. of samples */
	/* to avoid wrapping of channel taps in time domain */
	/* Effective group delay to be compensated is as follow */
	/* theta - (2*pi*FIXED_DELAY/N) s(15,16) */
	theta = theta - FIXED_PHASE(delay_imp, nfft);
	/* Generate a phase ramp (-N/2 : N/2-1)*theta and compensate */
	theta_k = (-nfft >> 1) * theta;
	for (k = 0; k < nfft; k++) {
		if (ADJUST_PHASE(ABS(theta_k))) {
			if (SIGN(theta_k)) {
				theta_k += (2u * PI_DEG);
			} else {
				theta_k -= (2u * PI_DEG);
			}
			PHY_INFORM(("Adjusting phase to avoid overflow\n"));
		}
		/* theta is in degrees and should be in s15.16 fixed-point */
		math_cmplx_cordic(theta_k, &exp_val);
		tmp.i = FLOAT(H->i * exp_val.i) - FLOAT(H->q * exp_val.q);
		tmp.q = FLOAT(H->i * exp_val.q) + FLOAT(H->q * exp_val.i);
		H->i = (int32)tmp.i;
		H->q = (int32)tmp.q;
		H++;
		theta_k += theta;
	}
}
#endif /* WL_PROXD_GDCOMP */

#ifdef WL_PROXD_PHYTS
int
phy_tof_phyts_setup_api(phy_info_t *ppi, bool setup, uint8 role)
{
	phy_info_t *pi = (phy_info_t *)ppi;
	phy_type_tof_fns_t *fns;

	ASSERT(pi != NULL);
	fns = pi->tofi->fns;

	PHY_TRACE(("phy_tof_phyts_setup_api\n"));

	if (fns->phyts_setup != NULL) {
		return (fns->phyts_setup)(fns->ctx, setup, role);
	}

	return BCME_UNSUPPORTED;
}

int
phy_tof_phyts_read_sc_api(phy_info_t *ppi, cint16* sc_mem)
{
	phy_info_t *pi = (phy_info_t *)ppi;
	phy_type_tof_fns_t *fns;

	ASSERT(pi != NULL);
	fns = pi->tofi->fns;

	PHY_TRACE(("phy_tof_phyts_read_sc_api\n"));

	if (fns->phyts_read_sc != NULL) {
		return (fns->phyts_read_sc)(fns->ctx, sc_mem);
	}

	return BCME_UNSUPPORTED;
}

int
phy_tof_phyts_enable_sc_api(phy_info_t *ppi)
{
	phy_info_t *pi = (phy_info_t *)ppi;
	phy_type_tof_fns_t *fns = pi->tofi->fns;

	PHY_TRACE(("phy_tof_phyts_enable_sc_api\n"));

	if (fns->phyts_enable_sc != NULL) {
		return (fns->phyts_enable_sc)(fns->ctx);
	}

	return BCME_UNSUPPORTED;
}

int
phy_tof_phyts_pkt_detect_api(phy_info_t *ppi, cint16 *sc_mem)
{
	phy_info_t *pi = (phy_info_t *)ppi;
	phy_type_tof_fns_t *fns = pi->tofi->fns;

	PHY_TRACE(("phy_tof_phyts_pkt_detect_api\n"));

	if (fns->phyts_pkt_detect != NULL) {
		return (fns->phyts_pkt_detect)(fns->ctx, sc_mem);
	}

	return BCME_UNSUPPORTED;
}

int
phy_tof_phyts_mf_api(phy_info_t *ppi, cint16* sc_mem, uint32 *ts, bool mode)
{
	phy_info_t *pi = (phy_info_t *)ppi;
	phy_type_tof_fns_t *fns;

	ASSERT(pi != NULL);
	fns = pi->tofi->fns;

	PHY_TRACE(("phy_tof_phyts_pkt_detect_api\n"));

	if (fns->phyts_mf != NULL) {
		return (fns->phyts_mf)(fns->ctx, sc_mem, ts, mode);
	}

	return BCME_UNSUPPORTED;
}

int
phy_tof_phyts_loopback(phy_info_t *pi, bool setup)
{
	phy_type_tof_fns_t *fns = pi->tofi->fns;

	PHY_TRACE(("phy_tof_phyts_loopback\n"));

	if (fns->phyts_loopback != NULL) {
		return (fns->phyts_loopback)(fns->ctx, setup);
	}

	return BCME_UNSUPPORTED;
}

int
phy_tof_phyts_set_txpwr(phy_info_t *pi, int8 txpwr_dbm)
{
	phy_type_tof_fns_t *fns = pi->tofi->fns;

	PHY_TRACE(("phy_tof_phyts_set_txpwr\n"));

	if (fns->phyts_set_txpwr != NULL) {
		return (fns->phyts_set_txpwr)(fns->ctx, txpwr_dbm);
	}

	return BCME_UNSUPPORTED;
}

int
phy_tof_phyts_get_sc_read_buf_sz_api(phy_info_t *ppi, uint32 *sc_read_buf_sz)
{
	phy_info_t *pi = (phy_info_t *)ppi;
	phy_type_tof_fns_t *fns = pi->tofi->fns;
	PHY_TRACE(("phy_tof_phyts_get_sc_read_buf_sz_api\n"));

	if (fns->phyts_get_sc_read_buf_sz != NULL) {
		return (fns->phyts_get_sc_read_buf_sz)(fns->ctx, sc_read_buf_sz);
	}

	return BCME_UNSUPPORTED;
}
#endif /* WL_PROXD_PHYTS */

#endif /* WL_PROXDETECT */
