/*
 * Beacon Protection
 * Broadcom 802.11 Networking Device Driver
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
 * $Id: wlc_bcn_prot.c 875478 2026-06-30 09:49:48Z $
 */

/**
 * @file
 * @brief
 * This file co-ordinates Beacon Protection
 */
#include <wlc_cfg.h>
#include <typedefs.h>
#include <osl.h>
#include <wl_dbg.h>
#include <wlioctl.h>
#include <wlc_bsscfg.h>

#include <wlc_pub.h>
#include <wlc.h>
#include <wlc_scb.h>
#include <wlc_ap.h>
#include <wlc_types.h>
#include <wlc_ie_mgmt_types.h>
#include <wlc_ie_mgmt.h>
#include <wlc_ie_mgmt_vs.h>
#include <wlc_ie_mgmt_ft.h>
#include <wlc_keymgmt.h>
#include <wlc_mbss.h>
#include <802.11.h>
#include <wlc_hw_priv.h>
#include <wlc_bmac.h>
#include <wlc_bcn_prot.h>
#include <bcmiov.h>
#include <bcmutils.h>
#include <aes.h>

#if defined(WLC_BCN_PROT) && !defined(MFP)
#error "WL_BCN_PROT requires the MFP feature"
#endif

#define BCN_PROT_BSSCFG_ENABLE		0x01
#define BCN_PROT_BSSCFG_IS_ENABLED(bpbc)	((bpbc->flags & BCN_PROT_BSSCFG_ENABLE) != 0)

struct wlc_bcn_prot_info {
	wlc_info_t *wlc;
	uint16 cfgh;		/* bcn_prot bsscfg cubby handle */
	bcm_iov_parse_context_t *iov_parse_ctx;
};

/* NOTE: This whole struct is being cloned across with its contents and
 * original memory allocation intact.
 */
typedef struct wlc_bcn_prot_bsscfg_cubby {
	uint8 state;
	uint8 flags;
} wlc_bcn_prot_bsscfg_cubby_t;

#define BCN_PROT_BSSCFG_CUBBY(bcn_prot, cfg) \
	((wlc_bcn_prot_bsscfg_cubby_t *)BSSCFG_CUBBY(cfg, (bcn_prot)->cfgh))

#define SUBCMD_TBL_SZ(_cmd_tbl)  (sizeof(_cmd_tbl)/sizeof(*_cmd_tbl))

enum {
	BCN_PROT_ST_DIS		= 0,	/* BP disabled for BSS */
	BCN_PROT_ST_WAITKEY	= 1,	/* Associated, and AP supports BP. Waiting for BIGTK */
	BCN_PROT_ST_READY	= 2,	/* Associated, AP supports BP, valid BIGTK */
	BCN_PROT_ST_LAST		/* always keep last, add new states above this */
};
typedef uint8 bcn_prot_state_t;

/* iovar table */
enum {
	IOV_BCN_PROT = 0,
	IOV_BCN_PROT_MODE,
	IOV_BCN_PROT_LAST
};

static const bcm_iovar_t bcn_prot_iovars[] = {
	{"bcnprot", IOV_BCN_PROT, 0, 0, IOVT_BUFFER, 0},
	{"bcnprot_mode", IOV_BCN_PROT_MODE, 0, 0, IOVT_UINT16, 0},
	{NULL, 0, 0, 0, 0, 0}
};

static int wlc_bcn_prot_iov_cmd_validate(const bcm_iov_cmd_digest_t *dig, uint32 actionid,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_bcn_prot_iov_set_enable(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_bcn_prot_iov_get_enable(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen);

#define MAX_SET_ENABLE		8
#define MIN_SET_ENABLE		MAX_SET_ENABLE

static const bcm_iov_cmd_info_t bcn_prot_sub_cmds[] = {
	{WL_BCN_PROT_CMD_ENABLE, BCM_IOV_CMD_FLAG_NONE,
	0, BCM_XTLV_OPTION_ALIGN32, wlc_bcn_prot_iov_cmd_validate,
	wlc_bcn_prot_iov_get_enable, wlc_bcn_prot_iov_set_enable,
	0, MIN_SET_ENABLE, MAX_SET_ENABLE, 0, 0
	},
};

static int wlc_bcn_prot_wlc_up(void *ctx);
static void wlc_bcn_prot_wlc_down(void *ctx);

/* iovar handlers */
static void *bcn_prot_iov_context_alloc(void *ctx, size_t size);
static void bcn_prot_iov_context_free(void *ctx, void *iov_ctx, size_t size);
static int bcn_prot_iov_get_digest_cb(void *ctx, bcm_iov_cmd_digest_t **dig);

/* enable/disable functionality */
static int wlc_bcn_prot_set_enab_per_bsscfg(wlc_bsscfg_t *cfg,
	wlc_bcn_prot_info_t *bcn_prot, bool enable);

/* bsscfg cubby registration functionality */
static void wlc_bcn_prot_bsscfg_deinit(void *ctx, wlc_bsscfg_t *cfg);

/* enbale bit from extcap ie functionality */
static int wlc_bcn_prot_parse_extcap_ie(void *ctx, wlc_iem_parse_data_t *data);
static bool bcn_prot_is_extcap_ie(bcm_tlv_t *ie);

static void wlc_bcn_prot_bss_state_upd(void *ctx, bsscfg_state_upd_data_t *evt);

/* bcn_prot state functionality */
static int bcn_prot_set_state(wlc_bcn_prot_info_t *bcn_prot,
	wlc_bsscfg_t *cfg, bcn_prot_state_t state);

static int
wlc_bcn_prot_doiovar(void *hdl, uint32 actionid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{
	wlc_bcn_prot_info_t *bcn_prot = (wlc_bcn_prot_info_t *)hdl;
	int32 int_val = 0;
	int32 *ret_int_ptr;
	wlc_info_t *wlc;
	wlc_bsscfg_t *bsscfg;
	int err = BCME_OK;

	wlc = bcn_prot->wlc;

	bsscfg = wlc_bsscfg_find_by_wlcif(wlc, wlcif);
	ASSERT(bsscfg != NULL);

	ret_int_ptr = (int32*)a;
	if (plen >= sizeof(int_val))
		bcopy(p, &int_val, sizeof(int_val));

	switch (actionid) {
		case IOV_GVAL(IOV_BCN_PROT):
		case IOV_SVAL(IOV_BCN_PROT):
			err = bcm_iov_doiovar(bcn_prot->iov_parse_ctx, actionid, p, plen, a, alen,
				vsize, wlcif);
			break;
		case IOV_GVAL(IOV_BCN_PROT_MODE):
		{
			if ((uint)alen < sizeof(int32)) {
				err = BCME_BUFTOOSHORT;
				break;
			}

			if (BCN_PROT_ENAB(wlc->pub)) {
				*ret_int_ptr = wlc->pub->cmn->_bcn_prot_mode;
			} else {
				*ret_int_ptr = BCN_PROT_ENAB(wlc->pub);
			}
			break;
		}
		case IOV_SVAL(IOV_BCN_PROT_MODE):
		{
			int32 idx;

			if (plen < sizeof(int_val)) {
				err = BCME_BUFTOOSHORT;
				break;
			}

			/* For corerev < 136, set SW bcn prot mode explicitly */
			if ((int_val == WLC_HW_BCN_PROT_MODE) &&
				(D11REV_LT(wlc->hw->corerev, 136))) {
				wlc->pub->cmn->_bcn_prot_mode = WLC_SW_BCN_PROT_MODE;
			/* For corerev > 140, set HW bcn prot mode explicitly */
			} else if ((int_val == WLC_SW_BCN_PROT_MODE) &&
				(D11REV_GE(wlc->hw->corerev, 141))) {
				wlc->pub->cmn->_bcn_prot_mode = WLC_HW_BCN_PROT_MODE;
			} else {
				wlc->pub->cmn->_bcn_prot_mode = int_val;
			}

			if (!wlc->hw->clk) {
				break;
			}

			FOREACH_UP_AP(wlc, idx, bsscfg) {
				if (SW_BCN_PROT_ENAB(wlc->pub)) {
					wlc_bcn_prot_set_sw_bcn_prot(wlc, bsscfg);
				} else if ((HW_BCN_PROT_ENAB(wlc->pub)) &&
					(D11REV_GE(wlc->hw->corerev, 136))) {
					wlc_bcn_prot_set_hw_bcn_prot(wlc, bsscfg);
				} else {
					wlc->pub->cmn->_bcn_prot_mode = 0;
					wlc_bcn_prot_disable_bcn_prot(wlc, bsscfg);
				}
			}

			break;
		}
		default:
			err = BCME_UNSUPPORTED;
			break;
	}
	return err;
}

wlc_bcn_prot_info_t *
BCMATTACHFN(wlc_bcn_prot_attach)(wlc_info_t *wlc)
{
	wlc_bcn_prot_info_t *bcn_prot = NULL;
	int ret = BCME_OK;
	bcm_iov_parse_context_t *parse_ctx = NULL;
	bcm_iov_parse_config_t parse_cfg;
	uint16 ext_cap_parse_fstbmp =
	        FT2BMP(FC_ASSOC_RESP) |
	        FT2BMP(FC_REASSOC_RESP) |
	        0;

	bcn_prot = (wlc_bcn_prot_info_t *)MALLOCZ(wlc->osh, sizeof(*bcn_prot));
	if (bcn_prot == NULL) {
		WL_ERROR(("wl%d: wlc_bcn_prot_attach:out of mem. alloced %u bytes\n",
			WLCWLUNIT(wlc), MALLOCED(wlc->osh)));
		goto fail;
	}

	bcn_prot->wlc = wlc;

	/* parse config */
	bzero(&parse_cfg, sizeof(parse_cfg));
	parse_cfg.alloc_fn = bcn_prot_iov_context_alloc;
	parse_cfg.free_fn = bcn_prot_iov_context_free;
	parse_cfg.dig_fn = bcn_prot_iov_get_digest_cb;
	parse_cfg.max_regs = 1;
	parse_cfg.alloc_ctx = (void *)bcn_prot;

	/* parse context */
	ret = bcm_iov_create_parse_context((const bcm_iov_parse_config_t *)&parse_cfg,
		&parse_ctx);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: wlc_bcn_prot_attach parse context creation failed\n",
			WLCWLUNIT(wlc)));
		goto fail;
	}
	bcn_prot->iov_parse_ctx = parse_ctx;

	/* register module */
	ret = wlc_module_register(wlc->pub, bcn_prot_iovars, "BCN_PROT", bcn_prot,
		wlc_bcn_prot_doiovar, NULL, wlc_bcn_prot_wlc_up, wlc_bcn_prot_wlc_down);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: wlc_bcn_prot_attach wlc_module_register() failed\n",
			WLCWLUNIT(wlc)));
		goto fail;
	}

	/* reserve cubby in the bsscfg container for per-bsscfg private data */
	if (wlc_bsscfg_cubby_reserve(wlc, sizeof(wlc_bcn_prot_bsscfg_cubby_t), 0, &bcn_prot->cfgh,
		NULL, NULL, wlc_bcn_prot_bsscfg_deinit, NULL, bcn_prot)) {
		WL_ERROR(("wl%d: wlc_bcn_prot_attach: wlc_bsscfg_cubby_reserve failed\n",
			WLCWLUNIT(wlc)));
			goto fail;
	}

	ret = wlc_iem_add_parse_fn_mft(wlc->iemi, ext_cap_parse_fstbmp, DOT11_MNG_EXT_CAP_ID,
		wlc_bcn_prot_parse_extcap_ie, bcn_prot);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: wlc_bcn_prot_attach: wlc_iem_add_parse_fn failed,"
			" ext cap ie in bcn (%d)\n",
			WLCWLUNIT(wlc), ret));
		goto fail;
	}

	ret = wlc_bsscfg_state_upd_register(wlc, wlc_bcn_prot_bss_state_upd, bcn_prot);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: wlc_bcn_prot_attach: wlc_bsscfg_state_upd_register failed\n",
			WLCWLUNIT(wlc)));
		goto fail;
	}

	/* register bcn_prot subcommands */
	ret = bcm_iov_register_commands(bcn_prot->iov_parse_ctx, (void *)bcn_prot,
		&bcn_prot_sub_cmds[0], (size_t)SUBCMD_TBL_SZ(bcn_prot_sub_cmds), NULL, 0);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: wlc_bcn_prot_attach bcm_iov_register_commands() failed\n",
			WLCWLUNIT(wlc)));
		goto fail;
	}

	wlc->pub->cmn->_bcn_prot = TRUE;
	wlc->pub->cmn->_bcn_prot_mode = D11REV_GE(wlc->hw->corerev, 141) ? WLC_HW_BCN_PROT_MODE :
	   WLC_SW_BCN_PROT_MODE;

	return bcn_prot;

fail:
	MODULE_DETACH(bcn_prot, wlc_bcn_prot_detach);
	return NULL;
}

void
BCMATTACHFN(wlc_bcn_prot_detach)(wlc_bcn_prot_info_t* bcn_prot)
{
	wlc_info_t *wlc;

	if (bcn_prot == NULL) {
		return;
	}

	wlc = bcn_prot->wlc;
	wlc->pub->cmn->_bcn_prot = FALSE;
	wlc->pub->cmn->_bcn_prot_mode = 0;

	(void)wlc_bsscfg_state_upd_unregister(wlc, wlc_bcn_prot_bss_state_upd, bcn_prot);
	(void)bcm_iov_free_parse_context(&bcn_prot->iov_parse_ctx,
		(bcm_iov_free_t)bcn_prot_iov_context_free);

	wlc_module_unregister(wlc->pub, "BCN_PROT", bcn_prot);
	MFREE(wlc->osh, bcn_prot, sizeof(*bcn_prot));
}

static int
wlc_bcn_prot_wlc_up(void *ctx)
{

	return BCME_OK;
}

static void
wlc_bcn_prot_wlc_down(void *ctx)
{
}

static void
wlc_bcn_prot_bsscfg_deinit(void *ctx, wlc_bsscfg_t *cfg)
{
	wlc_bcn_prot_info_t *bcn_prot = (wlc_bcn_prot_info_t *)ctx;
	wlc_bcn_prot_bsscfg_cubby_t *obc;

	ASSERT(bcn_prot != NULL);

	obc = BCN_PROT_BSSCFG_CUBBY(bcn_prot, cfg);

	if (BCN_PROT_ENAB(cfg->wlc->pub) && BSSCFG_AP(cfg) && BCN_PROT_BSSCFG_IS_ENABLED(obc)) {
		(void)wlc_bsscfg_set_ext_cap(cfg, DOT11_EXT_CAP_BCN_PROT, FALSE);
	}
	obc->flags &= ~ BCN_PROT_BSSCFG_ENABLE;

	return;
}

void wlc_bcn_prot_disable_bcn_prot(wlc_info_t *wlc, wlc_bsscfg_t *cfg)
{
	int bss_ucidx;

	if (!BCN_PROT_ENAB(wlc->pub)) {
		return;
	}

	if (!wlc->hw->clk) {
		return;
	}

	if (!wlc->mbss) {
		WL_ERROR(("wl%d: %s wlc->mbss == 0 return!\n",
			wlc->pub->unit, __FUNCTION__));
		return;
	}

	if (MBSSID_ENAB(wlc->pub, wlc->band->bandtype)) {
		bss_ucidx = wlc_mbss_bcn_idx_get(wlc, cfg);
	} else {
		bss_ucidx = wlc_mbss_ucidx_get(wlc, cfg);
	}
	/* Clear M_MBS_SW_BCNPROT_BMP flag to enable BT update by ucode */
	wlc_write_shm(wlc, M_MBS_SW_BCNPROT_BMP(wlc), 0);
	if (D11REV_GE(wlc->hw->corerev, 136)) {
		wlc_write_shm(wlc, M_MBS_MICLEN_BLK(wlc) + (bss_ucidx * 2), 0);
		WL_TRACE(("%s wl%d: M_MBS_MICLEN_BLK[%d]=%d\n",
			__FUNCTION__,  WLCWLUNIT(wlc),
			bss_ucidx, 0));
	}
}

void wlc_bcn_prot_set_sw_bcn_prot(wlc_info_t *wlc, wlc_bsscfg_t *cfg)
{
	int bss_ucidx;
	uint16 val;

	if (!BCN_PROT_ENAB(wlc->pub)) {
		return;
	}

	if (!wlc->hw->clk) {
		return;
	}

	if (!wlc->mbss) {
		WL_ERROR(("wl%d: %s wlc->mbss == 0 return!\n",
			wlc->pub->unit, __FUNCTION__));
		return;
	}

	ASSERT(!HW_BCN_PROT_ENAB(wlc->pub));
	if (MBSSID_ENAB(wlc->pub, wlc->band->bandtype)) {
		bss_ucidx = wlc_mbss_bcn_idx_get(wlc, cfg);
	} else {
		bss_ucidx = wlc_mbss_ucidx_get(wlc, cfg);
	}
	val = wlc_read_shm(wlc, M_MBS_SW_BCNPROT_BMP(wlc));

	if (bss_ucidx < 0 || bss_ucidx >= NBITS(val)) {
		return;
	}

	if (wlc_bsscfg_is_bcn_prot_enabled(wlc, cfg)) {
		/* Set M_MBS_SW_BCNPROT_BMP flag to avoid BT update by ucode */
		wlc_write_shm(wlc, M_MBS_SW_BCNPROT_BMP(wlc), (val | (1 << bss_ucidx)));
		if (D11REV_GE(wlc->hw->corerev, 136)) {
			wlc_write_shm(wlc, M_MBS_MICLEN_BLK(wlc) + (bss_ucidx * 2), 0);
			WL_TRACE(("%s wl%d: M_MBS_MICLEN_BLK[%d]=%d\n",
			        __FUNCTION__,  WLCWLUNIT(wlc),
				bss_ucidx, 0));
		}
	} else {
		/* Clear M_MBS_SW_BCNPROT_BMP flag to enable BT update by ucode */
		wlc_write_shm(wlc, M_MBS_SW_BCNPROT_BMP(wlc), (val & ~(1 << bss_ucidx)));
	}
}

void wlc_bcn_prot_set_hw_bcn_prot(wlc_info_t *wlc, wlc_bsscfg_t *cfg)
{
	uint8 miclen = 0;
	int bss_ucidx;

	if (!BCN_PROT_ENAB(wlc->pub)) {
		return;
	}

	if (!wlc->hw->clk) {
		return;
	}

	if (!wlc->mbss) {
		WL_ERROR(("wl%d: %s wlc->mbss == 0 return!\n",
			wlc->pub->unit, __FUNCTION__));
		return;
	}

	ASSERT(!SW_BCN_PROT_ENAB(wlc->pub));

	if (MBSSID_ENAB(wlc->pub, wlc->band->bandtype)) {
		bss_ucidx = wlc_mbss_bcn_idx_get(wlc, cfg);
	} else {
		bss_ucidx = wlc_mbss_ucidx_get(wlc, cfg);
	}

	if (wlc_bsscfg_is_bcn_prot_enabled(wlc, cfg)) {
		wlc_key_info_t key_info;
		wlc_keymgmt_get_bss_tx_key(wlc->keymgmt, cfg,
				&key_info, WLC_KEY_FLAG_BCN_GROUP);
		miclen = key_info.icv_len;
		WL_ERROR(("wl%d: %s algo=%d miclen=%d ucidx=%d\n",
			wlc->pub->unit, __FUNCTION__,
			key_info.algo, miclen, bss_ucidx));
	}
	wlc_write_shm(wlc, M_MBS_SW_BCNPROT_BMP(wlc), 0);
	if (D11REV_GE(wlc->hw->corerev, 136)) {
		wlc_write_shm(wlc, M_MBS_MICLEN_BLK(wlc) + (bss_ucidx * 2), miclen);
		WL_TRACE(("%s wl%d: M_MBS_MICLEN_BLK[%d]=%d\n",
			__FUNCTION__,  WLCWLUNIT(wlc),
			bss_ucidx, miclen));
	}
}

static void
wlc_bcn_prot_bsscfg_up(void *ctx, wlc_bsscfg_t *cfg)
{
	wlc_bcn_prot_info_t *bcn_prot = (wlc_bcn_prot_info_t *)ctx;
	wlc_info_t *wlc;

	ASSERT(bcn_prot != NULL);

	wlc = bcn_prot->wlc;

	if (!BCN_PROT_ENAB(wlc->pub)) {
		return;
	}

	if (wlc_bsscfg_is_bcn_prot_enabled(wlc, cfg)) {
		(void)bcn_prot_set_state(bcn_prot, cfg, BCN_PROT_ST_READY);
	} else {
		(void)bcn_prot_set_state(bcn_prot, cfg, BCN_PROT_ST_DIS);
	}

	if (!wlc->hw->clk) {
		return;
	}

	if (SW_BCN_PROT_ENAB(wlc->pub)) {
		wlc_bcn_prot_set_sw_bcn_prot(wlc, cfg);
	} else if ((HW_BCN_PROT_ENAB(wlc->pub)) && (D11REV_GE(wlc->hw->corerev, 136))) {
		wlc_bcn_prot_set_hw_bcn_prot(wlc, cfg);
	} else {
		wlc->pub->cmn->_bcn_prot_mode = 0;
		wlc_bcn_prot_disable_bcn_prot(wlc, cfg);
	}

	return;
}

static void
wlc_bcn_prot_bsscfg_down(void *ctx, wlc_bsscfg_t *cfg)
{
	wlc_bcn_prot_info_t *bcn_prot = (wlc_bcn_prot_info_t *)ctx;
	wlc_info_t *wlc;
	uint16 val;
	int bss_ucidx;

	wlc = bcn_prot->wlc;
	if (!BCN_PROT_ENAB(wlc->pub)) {
		return;
	}

	(void)bcn_prot_set_state(bcn_prot, cfg, BCN_PROT_ST_DIS);

	if (!wlc->hw->clk) {
		return;
	}

	if (!wlc->mbss) {
		WL_ERROR(("wl%d: %s wlc->mbss == 0 return!\n",
			wlc->pub->unit, __FUNCTION__));
		return;
	}

	val = wlc_read_shm(wlc, M_MBS_SW_BCNPROT_BMP(wlc));
	if (MBSSID_ENAB(wlc->pub, wlc->band->bandtype)) {
		bss_ucidx = wlc_mbss_bcn_idx_get(wlc, cfg);
	} else {
		bss_ucidx = wlc_mbss_ucidx_get(wlc, cfg);
	}

	if (bss_ucidx < 0 || bss_ucidx >= NBITS(val)) {
		return;
	}

	/* Clear M_MBS_SW_BCNPROT_BMP flag to enable BT update by ucode */
	wlc_write_shm(wlc, M_MBS_SW_BCNPROT_BMP(wlc), (val & ~(1 << bss_ucidx)));
	if (D11REV_GE(wlc->hw->corerev, 136)) {
		wlc_write_shm(wlc, M_MBS_MICLEN_BLK(wlc) + (bss_ucidx * 2), 0);
		WL_TRACE(("%s wl%d: M_MBS_MICLEN_BLK[%d]=%d\n",
			__FUNCTION__,  WLCWLUNIT(wlc),
			bss_ucidx, 0));
	}
}

/* validation function for IOVAR */
static int
wlc_bcn_prot_iov_cmd_validate(const bcm_iov_cmd_digest_t *dig, uint32 actionid,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	wlc_info_t *wlc;
	wlc_bcn_prot_info_t *bcn_prot = NULL;

	ASSERT(dig);
	bcn_prot = (wlc_bcn_prot_info_t *)dig->cmd_ctx;
	ASSERT(bcn_prot);

	wlc = bcn_prot->wlc;
	UNUSED_PARAMETER(wlc);

	if (!BCN_PROT_ENAB(wlc->pub) &&
		(dig->cmd_info->cmd != WL_BCN_PROT_CMD_ENABLE)) {
		WL_ERROR(("wl%d: wlc_bcn_prot_iov_cmd_validate: Command unsupported\n",
			WLCWLUNIT(wlc)));
		ret = BCME_UNSUPPORTED;
		goto fail;
	}
fail:
	return ret;
}

static void
wlc_bcn_prot_bss_state_upd(void *ctx, bsscfg_state_upd_data_t *evt)
{
	wlc_bcn_prot_info_t *bcn_prot = (wlc_bcn_prot_info_t *)ctx;
	wlc_bsscfg_t *cfg = evt->cfg;

	if (!BCN_PROT_ENAB(bcn_prot->wlc->pub)) {
		return;
	}

	/* cleanup when disabling the bsscfg */
	if ((evt->old_up && !cfg->up) || (evt->old_enable && !cfg->enable)) {
		wlc_bcn_prot_bsscfg_down(ctx, cfg);
	}
	else if ((!evt->old_enable && cfg->enable) ||
		(!evt->old_up && cfg->up)) {
		wlc_bcn_prot_bsscfg_up(ctx, cfg);
	}
}

static int
wlc_bcn_prot_parse_extcap_ie(void *ctx, wlc_iem_parse_data_t *data)
{
	wlc_bcn_prot_info_t *bcn_prot = (wlc_bcn_prot_info_t *)ctx;
	wlc_bsscfg_t *cfg;
	wlc_bcn_prot_bsscfg_cubby_t *obc;

	ASSERT(data != NULL);

	cfg = data->cfg;

	if (!BCN_PROT_ENAB(bcn_prot->wlc->pub) ||
		!wlc_bsscfg_is_bcn_prot_enabled(bcn_prot->wlc, cfg)) {
		return BCME_OK;
	}

	if (!data->ie || !BSSCFG_STA(cfg)) {
		return BCME_OK;
	}

	obc = BCN_PROT_BSSCFG_CUBBY(bcn_prot, cfg);

	if (bcn_prot_is_extcap_ie((bcm_tlv_t *)data->ie)) {
		obc->state = BCN_PROT_ST_WAITKEY;
	}
	else {
		obc->state = BCN_PROT_ST_DIS;
	}

	return BCME_OK;
}

static bool
bcn_prot_is_extcap_ie(bcm_tlv_t *ie)
{
	dot11_extcap_ie_t *extcap_ie_tlv = (dot11_extcap_ie_t *)ie;
	dot11_extcap_t *cap;

	ASSERT(ie != NULL);

	cap = (dot11_extcap_t*)extcap_ie_tlv->cap;
	if ((extcap_ie_tlv->len >= DOT11_EXTCAP_LEN_BCN_PROT) &&
		isset(cap->extcap, DOT11_EXT_CAP_BCN_PROT)) {
		return TRUE;
	}

	return FALSE;
}

static int
bcn_prot_set_state(wlc_bcn_prot_info_t *bcn_prot, wlc_bsscfg_t *cfg,
	bcn_prot_state_t state)
{
	wlc_bcn_prot_bsscfg_cubby_t *obc;

	if (!cfg) {
		return BCME_BADARG;
	}

	obc = BCN_PROT_BSSCFG_CUBBY(bcn_prot, cfg);

	obc->state = state;

	return BCME_OK;
}

/* iovar context alloc */
static void *
bcn_prot_iov_context_alloc(void *ctx, size_t size)
{
	uint8 *iov_ctx = NULL;
	wlc_info_t *wlc;
	wlc_bcn_prot_info_t *bcn_prot = (wlc_bcn_prot_info_t *)ctx;

	ASSERT(bcn_prot != NULL);

	wlc = bcn_prot->wlc;

	iov_ctx = MALLOCZ(wlc->osh, size);
	if (iov_ctx == NULL) {
		WL_ERROR(("wl%d: bcn_prot_iov_context_alloc: MALLOC failed,"
			" malloced %d bytes\n",
			WLCWLUNIT(wlc), MALLOCED(wlc->osh)));
	}

	return iov_ctx;
}

/* iovar context free */
static void
bcn_prot_iov_context_free(void *ctx, void *iov_ctx, size_t size)
{
	wlc_info_t *wlc;
	wlc_bcn_prot_info_t *bcn_prot = (wlc_bcn_prot_info_t *)ctx;

	ASSERT(bcn_prot != NULL);

	wlc = bcn_prot->wlc;
	if (iov_ctx) {
		MFREE(wlc->osh, iov_ctx, size);
	}
}

/* command digest alloc function */
static int
BCMATTACHFN(bcn_prot_iov_get_digest_cb)(void *ctx, bcm_iov_cmd_digest_t **dig)
{
	int ret = BCME_OK;
	wlc_info_t *wlc;
	wlc_bcn_prot_info_t *bcn_prot = (wlc_bcn_prot_info_t *)ctx;
	uint8 *iov_cmd_dig = NULL;

	ASSERT(bcn_prot != NULL);

	wlc = bcn_prot->wlc;
	iov_cmd_dig = MALLOCZ(wlc->osh, sizeof(bcm_iov_cmd_digest_t));
	if (iov_cmd_dig == NULL) {
		WL_ERROR(("wl%d: bcn_prot_iov_get_digest_cb: MALLOC failed,"
			" malloced %d bytes\n",
			WLCWLUNIT(wlc), MALLOCED(wlc->osh)));
		ret = BCME_NOMEM;
		goto fail;
	}
	*dig = (bcm_iov_cmd_digest_t *)iov_cmd_dig;
fail:
	return ret;
}

/* handle enable/disable command "wl bcn_prot enable <0|1>" */
static int
wlc_bcn_prot_iov_set_enable(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 len;
	uint16 type;
	wlc_info_t *wlc;
	wlc_bcn_prot_bsscfg_cubby_t *bcn_prot_cubby;
	wlc_bcn_prot_info_t *bcn_prot = (wlc_bcn_prot_info_t *)dig->cmd_ctx;
	const bcm_xtlv_t *ptlv = (const bcm_xtlv_t *)ibuf;
	const uint8 *data;

	if (!ibuf || !ilen) {
		return BCME_BADARG;
	}

	wlc = bcn_prot->wlc;

	if (!BCN_PROT_ENAB(wlc->pub)) {
		return BCME_OK;
	}

	bcn_prot_cubby = BCN_PROT_BSSCFG_CUBBY(bcn_prot, dig->bsscfg);
	bcm_xtlv_unpack_xtlv(ptlv, &type, &len, &data, BCM_XTLV_OPTION_ALIGN32);

	if (type != WL_BCN_PROT_XTLV_ENABLE || !len) {
		WL_ERROR(("wl%d: wlc_bcn_prot_iov_set_enable: wrong xtlv: id %d len %d\n",
			WLCWLUNIT(wlc), type, len));

		return BCME_BADARG;
	}

	if (*data) {
		bcn_prot_cubby->flags |= BCN_PROT_BSSCFG_ENABLE;
	} else {
		bcn_prot_cubby->flags &= ~ BCN_PROT_BSSCFG_ENABLE;
	}

	wlc_bcn_prot_set_enab_per_bsscfg(dig->bsscfg, bcn_prot,
		BCN_PROT_BSSCFG_IS_ENABLED(bcn_prot_cubby));

	return ret;
}

/* handle get status of the feature "wl bcn_prot enable" */
static int
wlc_bcn_prot_iov_get_enable(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 xtlv_size = 0;
	wlc_info_t *wlc;
	wlc_bcn_prot_bsscfg_cubby_t *bcn_prot_cubby;
	wlc_bcn_prot_info_t *bcn_prot = (wlc_bcn_prot_info_t *)dig->cmd_ctx;
	uint16 buflen = 0;
	uint8 enable;

	if (!obuf || !*olen) {
		ret = BCME_BADARG;
		goto fail;
	}

	wlc = bcn_prot->wlc;
	UNUSED_PARAMETER(wlc);

	bcn_prot_cubby = BCN_PROT_BSSCFG_CUBBY(bcn_prot, dig->bsscfg);
	xtlv_size = bcm_xtlv_size_for_data(sizeof(enable),
		BCM_XTLV_OPTION_ALIGN32);
	if (xtlv_size > *olen) {
		WL_ERROR(("wl%d: wlc_bcn_prot_iov_get_enable: short buffer length %d"
			" expected %u\n",
			WLCWLUNIT(wlc), (int)*olen, xtlv_size));
		*olen = 0;
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	buflen = *olen;

	enable = BCN_PROT_BSSCFG_IS_ENABLED(bcn_prot_cubby) ? 1 : 0;
	ret = bcm_pack_xtlv_entry(&obuf, &buflen, WL_BCN_PROT_XTLV_ENABLE,
			sizeof(enable), &enable,
			BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: wlc_bcn_prot_iov_get_enable: packing xtlv failed\n",
			WLCWLUNIT(wlc)));
		goto fail;
	}
	*olen = *olen - buflen;

fail:
	return ret;
}

/* Set Beacon Protection configurations
 * upon enable/disable for certain bsscfg
 */
static int
wlc_bcn_prot_set_enab_per_bsscfg(wlc_bsscfg_t *cfg,
	wlc_bcn_prot_info_t *bcn_prot, bool enable)
{
	int ret = BCME_OK;
	wlc_info_t *wlc;

	ASSERT(cfg);
	wlc = bcn_prot->wlc;
	UNUSED_PARAMETER(wlc);

	if (BSSCFG_AP(cfg)) {
		/* Set/clear Beacon Protection Enable bit at ExtendedCapabilities IE */
		ret = wlc_bsscfg_set_ext_cap(cfg, DOT11_EXT_CAP_BCN_PROT, enable);
		if (ret != BCME_OK) {
			WL_ERROR(("wl%d: wlc_bcn_prot_set_enable: fails set ext cap\n",
				WLCWLUNIT(wlc)));
			goto fail;
		}
		wlc_mbss_update_beacon(wlc, cfg);
	}

	if (!enable) {
		(void)bcn_prot_set_state(bcn_prot, cfg, BCN_PROT_ST_DIS);
	} else {
		(void)bcn_prot_set_state(bcn_prot, cfg, BCN_PROT_ST_READY);
	}
fail:
	return ret;
}

/* compute an integrity value (MIC) over the concatenation of AAD
 * and the beacon body according to Draft P802.11REVmd 12.5.4.5
 */
int
wlc_bcn_prot_upd_bcn_template(wlc_bcn_prot_info_t *bcn_prot,
	wlc_bsscfg_t *bsscfg, struct dot11_management_header *hdr,
	uint8 *body, int *body_len)
{
	int ret = BCME_OK;
	wlc_info_t *wlc = bcn_prot->wlc;
	wlc_key_t *bigtk;
	wlc_key_info_t key_info;
	wlc_bcn_prot_bsscfg_cubby_t *bcn_prot_cubby;
	uint32 dtim_cnt;
	bcm_tlv_t *tim;

	bcn_prot_cubby = BCN_PROT_BSSCFG_CUBBY(bcn_prot, bsscfg);

	if (bcn_prot_cubby->state != BCN_PROT_ST_READY) {
		WL_INFORM(("wl%d.%d: wlc_bcn_prot_upd_bcn_template> state %d\n",
			WLCWLUNIT(wlc), WLC_BSSCFG_IDX(bsscfg),
			bcn_prot_cubby->state));
		goto done;
	}

	bigtk = wlc_keymgmt_get_bss_tx_key(wlc->keymgmt, bsscfg,
		&key_info, WLC_KEY_FLAG_BCN_GROUP);

	if (!WLC_KEY_ALGO_IS_BIPXX(key_info.algo)) {
		WL_INFORM(("wl%d.%d: wlc_bcn_prot_upd_bcn_template> "
			"invalid bigtk algo %d\n",
			WLCWLUNIT(wlc), WLC_BSSCFG_IDX(bsscfg),
			key_info.algo));
		goto done;
	}

	/* Compute an MIC value over concatenation of AAD and the beacon frame body.
	 * Need to fix value of the next DTIM counter set by MAC in runtime.
	 */
	if (!WLC_KEY_IN_HW(&key_info)) {
		dtim_cnt = wlc_ap_getdtim_count(wlc, bsscfg);
		tim = bcm_parse_tlvs((body + DOT11_BCN_PRB_LEN),
				(*body_len - DOT11_BCN_PRB_LEN), DOT11_MNG_TIM_ID);

		if (tim) {
			tim->data[DOT11_MNG_TIM_DTIM_COUNT] = dtim_cnt;
			if ((dtim_cnt == 0) && (bsscfg->bcmc_fid != INVALIDFID)) {
				setbit(&tim->data[DOT11_MNG_TIM_BITMAP_CTL], 0);
			}
		} else {
			WL_ERROR(("wl%d: %s failed to find TIM IE in beacon\n",
			wlc->pub->unit, __FUNCTION__));
			goto done;
		}
	}

	ret = wlc_key_prep_tx_beacon(bigtk, bsscfg, hdr, body, body_len);

	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s "
			" failed update beacon status %d\n",
			wlc->pub->unit, __FUNCTION__, ret));
		goto done;
	}

done:
	return BCME_OK;
}

/* Check if beacon protection is enabled on a specific bsscfg */
bool
wlc_bsscfg_is_bcn_prot_enabled(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg)
{
	bool ret = FALSE;
	wlc_bcn_prot_info_t *bcn_prot = wlc->bcn_prot;
	wlc_bcn_prot_bsscfg_cubby_t *bcn_prot_cubby;

	bcn_prot_cubby = BCN_PROT_BSSCFG_CUBBY(bcn_prot, bsscfg);

	ASSERT(bcn_prot_cubby);

	if (BCN_PROT_BSSCFG_IS_ENABLED(bcn_prot_cubby)) {
		WL_INFORM(("wl%d.%d: %s bcnprot is enabled.\n",
			WLCWLUNIT(wlc), WLC_BSSCFG_IDX(bsscfg),
			__FUNCTION__));
		ret = TRUE;
	} else {
		WL_INFORM(("wl%d.%d: %s bcnprot is not enabled.\n",
			WLCWLUNIT(wlc), WLC_BSSCFG_IDX(bsscfg),
			__FUNCTION__));
		ret = FALSE;
	}

	return ret;
}
