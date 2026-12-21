/*
 * SCF (Secured Control Frame) / CIP (Control Integrity Protection)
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
 * $Id: wlc_scf.c 879659 2026-09-28 07:08:59Z $
 */

/**
 * @file
 * @brief
 * Implements the SCF/CIP feature module.  Responsibilities in this file:
 *
 *   1. Global capability flag: wlc->pub->cmn->_scf is set TRUE at attach
 *      to indicate that the firmware supports SCF/CIP.  SCF_ENAB(pub) tests
 *      this global capability.
 *
 *   2. Per-BSS runtime enable: a bsscfg cubby tracks whether SCF/CIP is
 *      active on each BSS.  The "scf" iovar (per-interface) sets the
 *      per-bsscfg flag.  BSS_SCF_ENAB(scf, cfg) tests this.
 *      Hostapd sends "wl -i <iface> scf 1" during BSS setup when scf=1
 *      is configured in hostapd.conf.
 *
 *   3. Per-SCB secondary cubby tracks whether a remote STA has indicated
 *      CIP capability by parsing RSNXE in (Re)Association Request frames.
 *
 * IEEE 802.11 REVmf D1.2 references:
 *   9.4.2.316  CIP Capabilities element (EID=255, ExtID=150)
 *   12.5.5     Control Integrity Protocol (CIP)
 *   RSNXE bit 33: CIP Supported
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
#include <wlc_types.h>
#include <wlc_ie_mgmt_types.h>
#include <wlc_ie_mgmt.h>
#include <wlc_ie_mgmt_ft.h>
#include <802.11.h>
#include <bcmwpa.h>
#include <bcmutils.h>
#include <bcmstdlib_s.h>
#include <wlc_scf.h>
#include <d11.h>	/* For d11linkmem_entry_t and SCF PN fields */
#include <bcmendian.h>
#include <wlc_uhr.h>	/* For wlc_uhr_pad_dly_to_linkmem_exp() */
#include <wlc_uhr_priv.h>	/* For wlc_uhr_pad_dly_to_linkmem_exp() */
#include <wlc_bmac.h>
#include <wlc_ratelinkmem.h>	/* For wlc_ratelinkmem_get_scb_link_index / raw_lmem_read */

/* ---- per-BSS cubby ---- */

typedef struct wlc_scf_bsscfg_cubby {
	bool scf_enabled;		/* TRUE when SCF/CIP is active on this BSS */
	uint16 cip_mic_pad_delay;	/* MIC Padding Delay in us (9.4.2.316) */
} wlc_scf_bsscfg_cubby_t;

/* ---- per-SCB cubby ---- */

typedef struct wlc_scf_scb_cubby {
	bool  cip_capable;    /* TRUE when STA is CIP-capable */
	uint8 cip_pad_delay;  /* CIP MIC Padding Delay encoded value received in
	                       * the client's CIP Capabilities IE (Table 9-437 of
	                       * IEEE 802.11 REVmf D1.2).
	                       * Encoding: 0=0us, 1=4us, 2=8us, ..., 8=32us.
	                       */
	bool  pn_needs_reset; /* TRUE when PN must be (re)initialized in linkmem on next
	                       * fill_link_entry call. Set on keying events (KEY_CREATED,
	                       * and KEY_UPDATED, the latter handled by RB 229794).
	                       */
} wlc_scf_scb_cubby_t;

/* ---- module state ---- */

struct wlc_scf_info {
	wlc_info_t *wlc;
	uint16 cfgh;			/* bsscfg cubby handle */
	uint16 scb_sec_handle;		/* secondary SCB cubby handle */
};

#define SCF_BSSCFG_CUBBY(scf, cfg) \
	((wlc_scf_bsscfg_cubby_t *)BSSCFG_CUBBY((cfg), (scf)->cfgh))

#define SCF_SCB_CUBBY(scf, scb) \
	((wlc_scf_scb_cubby_t *)SCB_SECCUBBY((scb), (scf)->scb_sec_handle))

/* ---- iovar ---- */

enum {
	IOV_SCF = 0,
	IOV_CIP_MIC_PAD_DELAY,
	IOV_SCF_LAST
};

static const bcm_iovar_t scf_iovars[] = {
	{"scf", IOV_SCF, 0, 0, IOVT_BOOL, 0},
	{"cip_mic_pad_delay", IOV_CIP_MIC_PAD_DELAY, 0, 0, IOVT_UINT16, 0},
	{NULL, 0, 0, 0, 0, 0}
};

/* ---- forward declarations ---- */

static int wlc_scf_doiovar(void *ctx, uint32 actionid, void *params, uint p_len,
	void *arg, uint len, uint val_size, struct wlc_if *wlcif);
static void wlc_scf_bsscfg_deinit(void *ctx, wlc_bsscfg_t *cfg);
static void wlc_scf_scb_deinit(void *ctx, struct scb *scb);
static int wlc_scf_parse_rsnxe_arq(void *ctx, wlc_iem_parse_data_t *data);
static uint wlc_scf_calc_cip_cap_ie_len(void *ctx, wlc_iem_calc_data_t *data);
static int wlc_scf_build_cip_cap_ie(void *ctx, wlc_iem_build_data_t *data);
static void wlc_scf_key_event_cb(void *ctx, wlc_keymgmt_event_data_t *event_data);
static void wlc_scf_scfctl_disable_if_idle(wlc_scf_info_t *scf, wlc_key_t *dying_key);

/* SCF PN sequence management forward declarations */
static void wlc_scf_init_pn_sequences(wlc_scf_info_t *scf, d11linkmem_entry_t *link_entry);

/* ---- public API: per-BSS enable check ---- */

bool
wlc_scf_bss_enab(wlc_scf_info_t *scf, wlc_bsscfg_t *cfg)
{
	wlc_scf_bsscfg_cubby_t *bss_scf;

	if (!scf || !cfg)
		return FALSE;

	if (!SCF_ENAB(scf->wlc->pub))
		return FALSE;

	bss_scf = SCF_BSSCFG_CUBBY(scf, cfg);
	if (!bss_scf)
		return FALSE;

	return bss_scf->scf_enabled;
}

/* ---- iovar handler ---- */

static int
wlc_scf_doiovar(void *ctx, uint32 actionid, void *params, uint p_len,
	void *arg, uint len, uint val_size, struct wlc_if *wlcif)
{
	wlc_scf_info_t *scf = (wlc_scf_info_t *)ctx;
	wlc_info_t *wlc = scf->wlc;
	wlc_bsscfg_t *bsscfg;
	wlc_scf_bsscfg_cubby_t *bss_scf;
	int32 int_val = 0;
	int32 *ret_int_ptr;
	int err = BCME_OK;

	BCM_REFERENCE(val_size);

	bsscfg = wlc_bsscfg_find_by_wlcif(wlc, wlcif);
	ASSERT(bsscfg != NULL);

	bss_scf = SCF_BSSCFG_CUBBY(scf, bsscfg);
	if (!bss_scf)
		return BCME_ERROR;

	ret_int_ptr = (int32 *)arg;

	if (p_len >= (int)sizeof(int_val))
		(void)memcpy_s(&int_val, sizeof(int_val), params, sizeof(int_val));

	switch (actionid) {
	case IOV_GVAL(IOV_SCF):
		*ret_int_ptr = (int32)bss_scf->scf_enabled;
		break;

	case IOV_SVAL(IOV_SCF):
		bss_scf->scf_enabled = (int_val != 0) ? TRUE : FALSE;
		WL_INFORM(("wl%d.%d: %s: SCF/CIP %s via iovar\n",
			WLCWLUNIT(wlc), WLC_BSSCFG_IDX(bsscfg), __FUNCTION__,
			bss_scf->scf_enabled ? "enabled" : "disabled"));
		break;

	case IOV_GVAL(IOV_CIP_MIC_PAD_DELAY):
		*ret_int_ptr = (int32)bss_scf->cip_mic_pad_delay;
		break;

	case IOV_SVAL(IOV_CIP_MIC_PAD_DELAY):
		if ((uint32)int_val > 32) {
			err = BCME_RANGE;
			break;
		}
		bss_scf->cip_mic_pad_delay = (uint16)int_val;
		WL_INFORM(("wl%d.%d: %s: CIP MIC Padding Delay set to %u us\n",
			WLCWLUNIT(wlc), WLC_BSSCFG_IDX(bsscfg), __FUNCTION__,
			bss_scf->cip_mic_pad_delay));
		break;

	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	return err;
} /* wlc_scf_doiovar */

/* ---- bsscfg cubby ---- */

static void
wlc_scf_bsscfg_deinit(void *ctx, wlc_bsscfg_t *cfg)
{
	wlc_scf_info_t *scf = (wlc_scf_info_t *)ctx;
	wlc_scf_bsscfg_cubby_t *bss_scf;

	ASSERT(scf != NULL);

	bss_scf = SCF_BSSCFG_CUBBY(scf, cfg);
	if (bss_scf) {
		bss_scf->scf_enabled = FALSE;
		bss_scf->cip_mic_pad_delay = 0;
	}
} /* wlc_scf_bsscfg_deinit */

/* ---- SCB cubby ---- */

static void
wlc_scf_enable_hw_ctl(wlc_scf_info_t *scf, struct scb *scb)
{
	uint16 scf_ctl = 0;

	/* Set M_SCF_CTL bit 0 (TX enable) and bit 8 (RX checking enable). */
	scf_ctl = wlc_read_shm(scf->wlc, M_SCF_CTL(scf->wlc));
	scf_ctl |= (1u << D11_REV141_SCFCTL_EN_NBIT) |
		(1u << D11_REV141_SCFCTL_RXEN_NBIT);
	wlc_write_shm(scf->wlc, M_SCF_CTL(scf->wlc), scf_ctl);
	WL_INFORM(("wl%d: %s: M_SCF_CTL set to 0x%04x for STA " MACF "\n",
		WLCWLUNIT(scf->wlc), __FUNCTION__, scf_ctl, ETHERP_TO_MACF(&scb->ea)));
}

static void
wlc_scf_scb_set_cip_capable(wlc_scf_info_t *scf, struct scb *scb)
{
	wlc_scf_scb_cubby_t *scb_scf;

	if (!scb)
		return;

	scb_scf = SCF_SCB_CUBBY(scf, scb);
	if (!scb_scf)
		return;

	if (!scb_scf->cip_capable) {
		scb_scf->cip_capable = TRUE;
		/* NOTE: pn_needs_reset is also set on KEY_UPDATED (rekeying) events.
		 * That path is guarded separately in RB:229794. This RB must NOT
		 * land without RB:229794 or pn_needs_reset will never be set for rekeys.
		 */
		scb_scf->pn_needs_reset = TRUE;
		WL_INFORM(("wl%d: %s: SCB " MACF " is CIP-capable\n",
			WLCWLUNIT(scf->wlc), __FUNCTION__,
			ETHERP_TO_MACF(&scb->ea)));

		/*
		 * HOOK FOR EPPKE+SCF CONCURRENCY:
		 * Because EPPKE installs the PTK *before* the AssocReq is
		 * parsed, the WLC_KEYMGMT_EVENT_KEY_CREATED event already
		 * fired while cip_capable was FALSE.
		 *
		 * We must check if the pairwise GCMP-256 key is already
		 * installed for this SCB. If it is, explicitly enable
		 * the M_SCF_CTL hardware registers here.
		 */
		if (SCB_IS_EPPKE(scb)) {
			wlc_key_t *key;
			wlc_key_info_t key_info;

			key = wlc_keymgmt_get_scb_key(scf->wlc->keymgmt, scb,
				WLC_KEY_ID_PAIRWISE,
				WLC_KEY_FLAG_NONE, &key_info);

			if (key && key_info.algo == CRYPTO_ALGO_AES_GCM256) {
				wlc_scf_enable_hw_ctl(scf, scb);
			}
		}
	}
} /* wlc_scf_scb_set_cip_capable */

static void
wlc_scf_scb_deinit(void *ctx, struct scb *scb)
{
	wlc_scf_info_t *scf = (wlc_scf_info_t *)ctx;
	wlc_scf_scb_cubby_t *scb_scf;

	ASSERT(scf != NULL);

	scb_scf = SCF_SCB_CUBBY(scf, scb);
	if (scb_scf) {
		scb_scf->cip_capable = FALSE;
		scb_scf->cip_pad_delay = 0;
	}
} /* wlc_scf_scb_deinit */

/* ---- IE build ---- */

/**
 * Calculate the length of CIP Capabilities extension element for IE management.
 * Returns total IE size including TLV header if SCF is enabled on this BSS.
 * Per IEEE 802.11 REVmf D1.2 section 9.4.2.316.
 *
 * Element format on wire:
 *   - Element ID (1): 255 (DOT11_MNG_ID_EXT_ID)
 *   - Length (1): 2 (payload length)
 *   - Element ID Extension (1): 150 (EXT_MNG_CIP_CAP_ID)
 *   - MIC Padding Delay (1): encoding per Table 9-437
 */
static uint
wlc_scf_calc_cip_cap_ie_len(void *ctx, wlc_iem_calc_data_t *data)
{
	wlc_scf_info_t *scf = (wlc_scf_info_t *)ctx;
	wlc_bsscfg_t *cfg = data->cfg;

	if (!wlc_scf_bss_enab(scf, cfg))
		return 0;

	/* Per 802.11 REVmf D1.2, CIP Capabilities IE has fixed structure:
	 * - id_ext (1) + padding_delay (1) = 2 bytes */
	return TLV_HDR_LEN + DOT11_CIP_CAP_IE_LEN;
} /* wlc_scf_calc_cip_cap_ie_len */

/**
 * Build the CIP Capabilities extension element.
 * Called when we advertise our capabilities in outgoing frames (probe responses,
 * and association responses).
 *
 * Per IEEE 802.11 REVmf D1.2, the CIP Capabilities IE has the following format:
 * - Element ID (1 byte): 255 (DOT11_MNG_ID_EXT_ID)
 * - Length (1 byte): 2 (id_ext + mic_pad_delay)
 * - Element ID Extension (1 byte): 150 (EXT_MNG_CIP_CAP_ID)
 * - MIC Padding Delay (1 byte): B0-B3 = delay value per Table 9-437, B4-B7 = reserved
 *
 * MIC Padding Delay encoding (Table 9-437 of 802.11 REVmf D1.2):
 *   0 = 0 us, 1 = 4 us, 2 = 8 us, 3 = 12 us, 4 = 16 us, 5 = 20 us,
 *   6 = 24 us, 7 = 28 us, 8 = 32 us, 9-15 = reserved
 */
static int
wlc_scf_build_cip_cap_ie(void *ctx, wlc_iem_build_data_t *data)
{
	wlc_scf_info_t *scf = (wlc_scf_info_t *)ctx;
	dot11_cip_cap_ie_t *ie;
	wlc_bsscfg_t *cfg = data->cfg;
	uint16 cip_mic_pad_delay;
	uint8 pad_delay_idx;
	int err = BCME_OK;

	if (!wlc_scf_bss_enab(scf, cfg))
		return BCME_UNSUPPORTED;

	ie = (dot11_cip_cap_ie_t *)data->buf;

	/* Build IE header */
	ie->id = DOT11_MNG_ID_EXT_ID;
	ie->len = DOT11_CIP_CAP_IE_LEN;
	ie->id_ext = EXT_MNG_CIP_CAP_ID;

	/* Get MIC Padding Delay from per-BSS configuration (in microseconds) */
	cip_mic_pad_delay = wlc_scf_bss_cip_mic_pad_delay(scf, cfg);

	/* Convert raw microseconds to the Table 9-437 index (0-8, 4us steps)
	 * before packing - the wire field is the index, not the raw us value.
	 */
	pad_delay_idx = (uint8)(cip_mic_pad_delay >> 2u);
	ASSERT(pad_delay_idx <= DOT11_CIP_MIC_PAD_DELAY_32US);

	/* Encode MIC Padding Delay index in B0-B3, keep B4-B7 reserved (0) */
	ie->padding_delay = (uint8)((pad_delay_idx & DOT11_CIP_MIC_PAD_DELAY_MASK)
			<< DOT11_CIP_MIC_PAD_DELAY_SHIFT);

	WL_INFORM(("wl%d.%d: %s: Built CIP Capabilities IE (padding_delay=%u us) "
		"for frame type 0x%x\n",
		WLCWLUNIT(cfg->wlc), WLC_BSSCFG_IDX(cfg), __FUNCTION__,
		cip_mic_pad_delay, data->ft));

	return err;
} /* wlc_scf_build_cip_cap_ie */

/* ---- IE parse ---- */

/*
 * Parse RSNXE from (Re)Association Request.
 * Sets cip_capable on the SCB if the CIP Supported bit is set.
 * Per IEEE 802.11 REVmf D1.2 Table 9-392: CIP Supported = bit 33.
 */
static int
wlc_scf_parse_rsnxe_arq(void *ctx, wlc_iem_parse_data_t *data)
{
	wlc_scf_info_t *scf = (wlc_scf_info_t *)ctx;
	wlc_iem_ft_pparm_t *ftpparm;
	struct scb *scb;
	dot11_rsnxe_t *rsnxe_ie;

	ASSERT(data != NULL);

	if (!SCF_ENAB(scf->wlc->pub))
		return BCME_OK;

	if (!data->ie)
		return BCME_OK;

	ftpparm = data->pparm->ft;
	scb = ftpparm->assocreq.scb;
	if (!scb)
		return BCME_OK;

	/* Check per-BSS enable for the BSS this STA is associating to */
	if (!wlc_scf_bss_enab(scf, data->cfg))
		return BCME_OK;

	rsnxe_ie = (dot11_rsnxe_t *)data->ie;

	if (!IS_RSNXE_VALID(rsnxe_ie))
		return BCME_OK;

	if (wpa_rsnxe_cap_isset((uint8 *)rsnxe_ie->cap, DOT11_EXT_RSN_CAP_CIP)) {
		wlc_scf_scb_set_cip_capable(scf, scb);
	}

	return BCME_OK;
} /* wlc_scf_parse_rsnxe_arq */

/*
 * Parse CIP Capabilities extended element (EID=255, ExtID=150) from
 * (Re)Association Request.  Presence of this element means the STA supports CIP.
 */
static int
wlc_scf_parse_cip_cap_arq(void *ctx, wlc_iem_parse_data_t *data)
{
	wlc_scf_info_t *scf = (wlc_scf_info_t *)ctx;
	wlc_iem_ft_pparm_t *ftpparm;
	struct scb *scb;
	wlc_scf_scb_cubby_t *scb_scf;
	dot11_cip_cap_ie_t *cip_ie;
	uint8 pad_delay = 0;

	 ASSERT(data != NULL);

	 if (!SCF_ENAB(scf->wlc->pub)) {
		 return BCME_OK;
	 }

	 /* Presence of the element is sufficient to mark CIP capability */
	 if (!data->ie) {
		 return BCME_OK;
	 }

	ftpparm = data->pparm->ft;
	scb = ftpparm->assocreq.scb;
	if (!scb) {
		return BCME_OK;
	}

	/* Check per-BSS enable for the BSS this STA is associating to */
	if (!wlc_scf_bss_enab(scf, data->cfg)) {
		return BCME_OK;
	}

	wlc_scf_scb_set_cip_capable(scf, scb);

	/* Extract the MIC Padding Delay field from the CIP Capabilities IE.
	 * The IE length must cover id_ext(1) + padding_delay(1) = DOT11_CIP_CAP_IE_LEN.
	 * Bits B0-B3 carry the encoded delay (Table 9-437); B4-B7 are reserved.
	 */
	cip_ie = (dot11_cip_cap_ie_t *)data->ie;
	if (cip_ie->len >= DOT11_CIP_CAP_IE_LEN) {
		pad_delay = (cip_ie->padding_delay >> DOT11_CIP_MIC_PAD_DELAY_SHIFT)
		            & DOT11_CIP_MIC_PAD_DELAY_MASK;
	}

	scb_scf = SCF_SCB_CUBBY(scf, scb);
	if (scb_scf) {
		scb_scf->cip_pad_delay = pad_delay;
		WL_INFORM(("wl%d: %s: SCB " MACF
		    " CIP Capabilities IE: padding_delay enc=%u (%u us)\n",
		    WLCWLUNIT(scf->wlc), __FUNCTION__,
		    ETHERP_TO_MACF(&scb->ea), pad_delay, pad_delay * 4u));
	}

	return BCME_OK;
} /* wlc_scf_parse_cip_cap_arq */

/*
 * Parse CIP Capabilities extended element (EID=255, ExtID=150) from
 * Probe Request.  Presence of this element means the STA supports CIP.
  * No per-SCB state is persisted here (no associated SCB for probe); this
  * hook is a placeholder for future per-BSS or per-STA tracking if needed.
  */
static int
wlc_scf_parse_cip_cap_prq(void *ctx, wlc_iem_parse_data_t *data)
{
	 wlc_scf_info_t *scf = (wlc_scf_info_t *)ctx;

	 ASSERT(data != NULL);

	 if (!SCF_ENAB(scf->wlc->pub)) {
		 return BCME_OK;
	 }

	 if (!data->ie) {
		 return BCME_OK;
	 }

	 /* Probe Requests do not have an associated SCB at this point.
	  * Log for debug purposes; actual capability tracking happens at
	  * (Re)Association Request time.
	  */
	 WL_INFORM(("wl%d: %s: Probe Request contains CIP Capabilities element\n",
		 WLCWLUNIT(scf->wlc), __FUNCTION__));

	 return BCME_OK;
 }

/* ---- keymgmt event callback ---- */

/**
 * Callback invoked on WLC_KEYMGMT_EVENT_KEY_CREATED (initial PTK install) and
 * WLC_KEYMGMT_EVENT_KEY_UPDATED (PTK rekey).
 *
 * Sets M_SCF_CTL bit 0 (TX enable) and bit 8 (RX checking enable) when a
 * pairwise GCMP-256 key is installed for a CIP-capable peer on a SCF-enabled BSS
 * Reset cip_capable if GCMP256 is not negotiated.
 */
static void
wlc_scf_key_event_cb(void *ctx, wlc_keymgmt_event_data_t *event_data)
{
	wlc_scf_info_t *scf = (wlc_scf_info_t *)ctx;
	wlc_key_info_t key_info;
	struct scb *scb = NULL;
	wlc_scf_scb_cubby_t *scb_scf;

	if (event_data->event != WLC_KEYMGMT_EVENT_KEY_CREATED &&
	    event_data->event != WLC_KEYMGMT_EVENT_KEY_UPDATED &&
	    event_data->event != WLC_KEYMGMT_EVENT_KEY_DESTROY) {
		return;
	}

	wlc_key_get_info(event_data->key, &key_info);

	if (!wlc_scf_bss_enab(scf, event_data->bsscfg)) {
		return;
	}

	scb = wlc_keymgmt_get_scb(event_data->km, key_info.key_idx);
	if (!scb) {
		return;
	}
	scb_scf = SCF_SCB_CUBBY(scf, scb);

	if (!wlc_scf_scb_is_cip_capable(scf, scb)) {
		return;
	}

	if (event_data->event == WLC_KEYMGMT_EVENT_KEY_DESTROY) {
		wlc_scf_scfctl_disable_if_idle(scf, event_data->key);
		return;
	}

	if (!WLC_KEY_IS_PAIRWISE(&key_info)) {
		return;
	}

	if (key_info.algo != CRYPTO_ALGO_AES_GCM256) {
		if (scb_scf) {
			scb_scf->cip_capable = FALSE;
		}
		WL_INFORM(("wl%d: %s: STA " MACF " advertised CIP support but negotiated "
			"pairwise cipher is not GCMP-256 (algo=%d) - disabling CIP/SCF\n",
			WLCWLUNIT(scf->wlc), __FUNCTION__, ETHERP_TO_MACF(&scb->ea),
			key_info.algo));
		return;
	}

	/* Mark PN for reset so the next fill_link_entry call re-initializes the
	 * PN counters in linkmem for this new key.
	 */

	if (scb_scf) {
		scb_scf->pn_needs_reset = TRUE;
	}

	wlc_scf_enable_hw_ctl(scf, scb);
} /* wlc_scf_key_event_cb */

/**
 * M_SCF_CTL is a single radio-wide register, not per-link
 * Clear M_SCF_CTL bit 0 (TX enable) and bit 8 (RX checking enable) once no
 * remaining SCB still holds an active pairwise GCMP-256 key on an
 * SCF-enabled, CIP-capable link.
 *
 * @param scf        SCF module info pointer
 * @param dying_key  The key being destroyed (excluded from the scan by
 *                   pointer identity, since keymgmt may not have unlinked it
 *                   yet at the time WLC_KEYMGMT_EVENT_KEY_DESTROY fires)
 */
static void
wlc_scf_scfctl_disable_if_idle(wlc_scf_info_t *scf, wlc_key_t *dying_key)
{
	wlc_info_t *wlc = scf->wlc;
	struct scb_iter scbiter;
	struct scb *scb;
	bool any_active = FALSE;

	FOREACHSCB(wlc->scbstate, &scbiter, scb) {
		wlc_key_t *key;
		wlc_key_info_t key_info;

		if (!wlc_scf_bss_enab(scf, SCB_BSSCFG(scb)))
			continue;
		if (!wlc_scf_scb_is_cip_capable(scf, scb))
			continue;

		key = wlc_keymgmt_get_scb_key(wlc->keymgmt, scb, WLC_KEY_ID_PAIRWISE,
			WLC_KEY_FLAG_TX, &key_info);
		if (key == dying_key)
			continue;

		if (key_info.algo == CRYPTO_ALGO_AES_GCM256) {
			any_active = TRUE;
			break;
		}
	}

	if (!any_active) {
		uint16 scf_ctl = wlc_read_shm(wlc, M_SCF_CTL(wlc));
		scf_ctl &= ~((1u << D11_REV141_SCFCTL_EN_NBIT) |
			(1u << D11_REV141_SCFCTL_RXEN_NBIT));
		wlc_write_shm(wlc, M_SCF_CTL(wlc), scf_ctl);
		WL_INFORM(("wl%d: %s: no SCF-active clients remain, clearing M_SCF_CTL\n",
			WLCWLUNIT(wlc), __FUNCTION__));
	}
} /* wlc_scf_scfctl_disable_if_idle */

/* ---- module attach/detach ---- */

wlc_scf_info_t *
BCMATTACHFN(wlc_scf_attach)(wlc_info_t *wlc)
{
	wlc_scf_info_t *scf = NULL;
	int ret;

	/* Frame types for Probe Request parsing (AP role) */
	uint16 probe_req_fstbmp = FT2BMP(FC_PROBE_REQ);

	/* Frame types for (Re)Association Request parsing (AP role) */
	uint16 assoc_req_fstbmp = FT2BMP(FC_ASSOC_REQ) | FT2BMP(FC_REASSOC_REQ);

	scf = (wlc_scf_info_t *)MALLOCZ(wlc->osh, sizeof(*scf));
	if (scf == NULL) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %u bytes\n",
			WLCWLUNIT(wlc), __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}

	scf->wlc = wlc;

	/* Register iovar table and handler */
	ret = wlc_module_register(wlc->pub, scf_iovars, "scf", scf,
		wlc_scf_doiovar, NULL, NULL, NULL);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_module_register failed %d\n",
			WLCWLUNIT(wlc), __FUNCTION__, ret));
		goto fail;
	}

	/* Reserve bsscfg cubby for per-BSS SCF enable */
	if (wlc_bsscfg_cubby_reserve(wlc, sizeof(wlc_scf_bsscfg_cubby_t), 0,
		&scf->cfgh, NULL, NULL, wlc_scf_bsscfg_deinit, NULL, scf)) {
		WL_ERROR(("wl%d: %s: wlc_bsscfg_cubby_reserve failed\n",
			WLCWLUNIT(wlc), __FUNCTION__));
		goto fail;
	}

	/* Reserve secondary SCB cubby for per-STA CIP capability tracking */
	if (wlc_scb_cubby_reserve(wlc, 0, sizeof(wlc_scf_scb_cubby_t), NULL,
		&scf->scb_sec_handle, NULL, wlc_scf_scb_deinit, NULL, scf)) {
		WL_ERROR(("wl%d: %s: wlc_scb_cubby_reserve failed\n",
			WLCWLUNIT(wlc), __FUNCTION__));
		goto fail;
	}

	/* Parse RSNXE in (Re)Association Request to detect CIP Supported bit */
	ret = wlc_iem_add_parse_fn_mft(wlc->iemi, assoc_req_fstbmp, DOT11_MNG_RSNXE_ID,
		wlc_scf_parse_rsnxe_arq, scf);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_iem_add_parse_fn_mft (RSNXE/assocreq) failed %d\n",
			WLCWLUNIT(wlc), __FUNCTION__, ret));
		goto fail;
	}

	/* Parse CIP Capabilities extended element in (Re)Association Request.
	 * DOT11_MNG_CIP_CAP_ID = DOT11_MNG_ID_EXT_ID + EXT_MNG_CIP_CAP_ID (802.11.h).
	 */
	 ret = wlc_iem_add_parse_fn_mft(wlc->iemi, assoc_req_fstbmp,
		DOT11_MNG_CIP_CAP_ID,
		wlc_scf_parse_cip_cap_arq, scf);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_iem_add_parse_fn_mft (CIPcap/assocreq) failed %d\n",
			WLCWLUNIT(wlc), __FUNCTION__, ret));
		goto fail;
	}

	/* Parse CIP Capabilities extended element in Probe Request */
	ret = wlc_iem_add_parse_fn_mft(wlc->iemi, probe_req_fstbmp,
		DOT11_MNG_CIP_CAP_ID,
		wlc_scf_parse_cip_cap_prq, scf);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_iem_add_parse_fn_mft (CIPcap/probereq) failed %d\n",
			WLCWLUNIT(wlc), __FUNCTION__, ret));
		goto fail;
	}

	/* Build CIP Capabilities extension element in beacons and probe responses */
	{
		uint16 probe_resp_fstbmp = FT2BMP(FC_PROBE_RESP);

		ret = wlc_iem_add_build_fn_mft(wlc->iemi, probe_resp_fstbmp,
			DOT11_MNG_CIP_CAP_ID,
			wlc_scf_calc_cip_cap_ie_len, wlc_scf_build_cip_cap_ie, scf);
		if (ret != BCME_OK) {
			WL_ERROR(("wl%d: %s: wlc_iem_add_build_fn_mft (CIP/bcn+probe) failed %d\n",
				WLCWLUNIT(wlc), __FUNCTION__, ret));
			goto fail;
		}
	}

	/* Build CIP Capabilities extension element in association responses */
	{
		uint16 assoc_resp_fstbmp = FT2BMP(FC_ASSOC_RESP) | FT2BMP(FC_REASSOC_RESP);

		ret = wlc_iem_add_build_fn_mft(wlc->iemi, assoc_resp_fstbmp,
			DOT11_MNG_CIP_CAP_ID,
			wlc_scf_calc_cip_cap_ie_len, wlc_scf_build_cip_cap_ie, scf);
		if (ret != BCME_OK) {
			WL_ERROR(("wl%d: %s: wlc_iem_add_build_fn_mft (CIP/assoc) failed %d\n",
				WLCWLUNIT(wlc), __FUNCTION__, ret));
			goto fail;
		}
	}

	/* Register for KEY_CREATED / KEY_UPDATED events to reset the SCF PN
	 * counter every time a new pairwise key is installed (initial PTK or
	 * rekey).
	 */
	ret = wlc_keymgmt_event_register(wlc->keymgmt, WLC_KEYMGMT_EVENT_KEY_CREATED,
		wlc_scf_key_event_cb, scf);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_keymgmt_event_register(KEY_CREATED) failed %d\n",
			WLCWLUNIT(wlc), __FUNCTION__, ret));
		goto fail;
	}

	ret = wlc_keymgmt_event_register(wlc->keymgmt, WLC_KEYMGMT_EVENT_KEY_UPDATED,
		wlc_scf_key_event_cb, scf);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_keymgmt_event_register(KEY_UPDATED) failed %d\n",
			WLCWLUNIT(wlc), __FUNCTION__, ret));
		goto fail;
	}

	ret = wlc_keymgmt_event_register(wlc->keymgmt, WLC_KEYMGMT_EVENT_KEY_DESTROY,
		wlc_scf_key_event_cb, scf);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_keymgmt_event_register(KEY_DESTROY) failed %d\n",
			WLCWLUNIT(wlc), __FUNCTION__, ret));
		goto fail;
	}

	/* Global capability flag: firmware supports SCF/CIP.
	 * Per-BSS enable is controlled by the "scf" iovar.
	 */
	wlc->pub->cmn->_scf = TRUE;

	return scf;

fail:
	MODULE_DETACH(scf, wlc_scf_detach);
	return NULL;
} /* wlc_scf_attach */

void
BCMATTACHFN(wlc_scf_detach)(wlc_scf_info_t *scf)
{
	wlc_info_t *wlc;

	if (scf == NULL)
		return;

	wlc = scf->wlc;
	wlc->pub->cmn->_scf = FALSE;

	if (wlc->keymgmt) {
		wlc_keymgmt_event_unregister(wlc->keymgmt, WLC_KEYMGMT_EVENT_KEY_CREATED,
			wlc_scf_key_event_cb, scf);
		wlc_keymgmt_event_unregister(wlc->keymgmt, WLC_KEYMGMT_EVENT_KEY_UPDATED,
			wlc_scf_key_event_cb, scf);
		wlc_keymgmt_event_unregister(wlc->keymgmt, WLC_KEYMGMT_EVENT_KEY_DESTROY,
			wlc_scf_key_event_cb, scf);
	}

	wlc_module_unregister(wlc->pub, "scf", scf);

	MFREE(wlc->osh, scf, sizeof(*scf));
} /* wlc_scf_detach */

/* ---- public bsscfg accessor ---- */

uint16
wlc_scf_bss_cip_mic_pad_delay(wlc_scf_info_t *scf, wlc_bsscfg_t *cfg)
{
	wlc_scf_bsscfg_cubby_t *bss_scf;

	if (!scf || !cfg)
		return 0;

	bss_scf = SCF_BSSCFG_CUBBY(scf, cfg);
	if (!bss_scf)
		return 0;

	return bss_scf->cip_mic_pad_delay;
} /* wlc_scf_bss_cip_mic_pad_delay */

/* ---- public SCB accessor ---- */

bool
wlc_scf_scb_is_cip_capable(wlc_scf_info_t *scf, struct scb *scb)
{
	wlc_scf_scb_cubby_t *scb_scf;

	ASSERT(scf != NULL);
	ASSERT(scb != NULL);

	scb_scf = SCF_SCB_CUBBY(scf, scb);
	if (!scb_scf)
		return FALSE;

	return scb_scf->cip_capable;
} /* wlc_scf_scb_is_cip_capable */

/* ---- link memory entry filling ---- */

/**
 * Fill SCF part of link memory entry (Rev 133).
 * Sets the SCF capability bit and initializes PN sequences when below conditions are met:
 *   1. SCF is enabled on the BSS
 *   2. The STA is CIP-capable (validated during association)
 *
 * This function performs:
 *   - Sets SCF capability bit in MiscCap field
 *   - Initializes TX PN to 0xF000000000001 (MSB 4 bits = 1111, LSB 44 bits = 1
 *     so the first transmitted frame carries a fresh nonzero PN per 12.5.5.5 b))
 *   - Initializes RX PN to 0xF000000000000 (MSB 4 bits = 1111, LSB 44 bits = 0)
 *
 * Note: PTKSA establishment check (key_info.algo != CRYPTO_ALGO_OFF) is done
 * in the caller.
 *
 * @param scf       SCF module info pointer
 * @param cfg       BSS configuration
 * @param scb       SCB for the remote STA
 * @param link_entry Link memory entry to update
 */
void
wlc_scf_fill_link_entry(wlc_scf_info_t *scf, wlc_bsscfg_t *cfg,
			struct scb *scb, d11linkmem_entry_t *link_entry)
{
	wlc_scf_scb_cubby_t *scb_scf;

	if (!scf || !cfg || !scb || !link_entry)
		return;

	/* Check if SCF is enabled on this BSS */
	if (!wlc_scf_bss_enab(scf, cfg)) {
		WL_TRACE(("wl%d: %s: SCF not enabled on BSS for STA " MACF "\n",
			WLCWLUNIT(scf->wlc), __FUNCTION__, ETHERP_TO_MACF(&scb->ea)));
		return;
	}

	/* Check if STA is CIP-capable */
	if (!wlc_scf_scb_is_cip_capable(scf, scb)) {
		WL_TRACE(("wl%d: %s: STA " MACF " is not CIP-capable\n",
			WLCWLUNIT(scf->wlc), __FUNCTION__, ETHERP_TO_MACF(&scb->ea)));
		return;
	}

	/* All conditions met - enable SCF */
	WL_INFORM(("wl%d: %s: Setting SCF bit for STA " MACF "\n",
		WLCWLUNIT(scf->wlc), __FUNCTION__, ETHERP_TO_MACF(&scb->ea)));

	/* Set SCF capability bit */
	link_entry->rev141.MiscCap |= (1 << D11_REV141_MISC_CAP_SCF_NBIT);

	/* Program the CIP MIC Padding Delay into MLO1[14:12].
	 * This is the same SHM field used for EMLSR padding delay
	 * (D11_REV133_MLO_EML_PAD_DLY / icfpad_exp, bits [14:12] of the MLO1 linkmem word).
	 */
	scb_scf = SCF_SCB_CUBBY(scf, scb);
	if (scb_scf->cip_pad_delay) {
		uint8 cip_pad_exp = wlc_uhr_pad_dly_to_linkmem_exp(scb_scf->cip_pad_delay);
		uint8 cur_pad_exp = (uint8)((link_entry->rev133.MLO1 >>
		    D11_REV133_MLO_EML_PAD_DLY_SHIFT) & 0x7u);

		if (cip_pad_exp > cur_pad_exp) {
			link_entry->rev133.MLO1 &=
			    ~(uint16)(0x7u << D11_REV133_MLO_EML_PAD_DLY_SHIFT);
			link_entry->rev133.MLO1 |= D11_REV133_MLO_EML_PAD_DLY(cip_pad_exp);
		}

		WL_INFORM(("wl%d: %s: STA " MACF " CIP pad_delay: cip_enc=%u (%u us)"
		    " -> cip_exp=%u MLO1=0x%04x\n",
		    WLCWLUNIT(scf->wlc), __FUNCTION__, ETHERP_TO_MACF(&scb->ea),
		    scb_scf->cip_pad_delay, scb_scf->cip_pad_delay * 4u,
		    cip_pad_exp, link_entry->rev133.MLO1));
	}

	if (scb_scf->pn_needs_reset) {
		/* Initialize SCF PN sequences in link memory */
		wlc_scf_init_pn_sequences(scf, link_entry);
		scb_scf->pn_needs_reset = FALSE;
	} else {
		/* Read-back: pull the live PN from hardware into the host buffer  */
		uint16 link_idx = wlc_ratelinkmem_get_scb_link_index(scf->wlc, scb);

		if (link_idx != D11_RATE_LINK_MEM_IDX_INVALID) {
			d11linkmem_entry_t hw_tmp = {0};
			size_t read_sz = OFFSETOF(struct d11linkmem_entry_rev141,
			                          scf_rx_pn) +
			                 sizeof(link_entry->rev141.scf_rx_pn);

			wlc_bmac_suspend_mac_and_wait(scf->wlc->hw,
			                              MAC_SUSPEND_RSN_SCF_PN_READ);
			wlc_ratelinkmem_raw_lmem_read(scf->wlc, link_idx,
			                              &hw_tmp, (int)read_sz);
			wlc_bmac_enable_mac(scf->wlc->hw);

			(void)memcpy_s(link_entry->rev141.scf_tx_pn,
			               sizeof(link_entry->rev141.scf_tx_pn),
			               hw_tmp.rev141.scf_tx_pn,
			               sizeof(hw_tmp.rev141.scf_tx_pn));
			(void)memcpy_s(link_entry->rev141.scf_rx_pn,
			               sizeof(link_entry->rev141.scf_rx_pn),
			               hw_tmp.rev141.scf_rx_pn,
			               sizeof(hw_tmp.rev141.scf_rx_pn));
			WL_INFORM(("wl%d: %s: STA " MACF
			    " preserved live PN - TX: %04x%04x%04x RX: %04x%04x%04x\n",
			    WLCWLUNIT(scf->wlc), __FUNCTION__,
			    ETHERP_TO_MACF(&scb->ea),
			    link_entry->rev141.scf_tx_pn[2],
			    link_entry->rev141.scf_tx_pn[1],
			    link_entry->rev141.scf_tx_pn[0],
			    link_entry->rev141.scf_rx_pn[2],
			    link_entry->rev141.scf_rx_pn[1],
			    link_entry->rev141.scf_rx_pn[0]));
		} else {
			WL_ERROR(("wl%d: %s: invalid link_idx for " MACF
			    " - resetting SCF PN\n",
			    WLCWLUNIT(scf->wlc), __FUNCTION__,
			    ETHERP_TO_MACF(&scb->ea)));
			wlc_scf_init_pn_sequences(scf, link_entry);
		}
	}
} /* wlc_scf_fill_link_entry */

/* ---- SCF SHM PN sequence management ---- */

/**
 * Initialize SCF Control Frame PN sequences in link memory.
 *
 * This is the ONLY function needed for SCF PN management:
 * - Initializes scf_tx_pn[3]: 48-bit counter with MSB 4 bits = 1111, LSB 44 bits = 1
 *   (pre-incremented so the first transmitted frame carries a fresh nonzero PN,
 *   since the SCF hardware/ucode TX path consumes this value as-is; see 12.5.5.5 b))
 * - Initializes scf_rx_pn[3]: 48-bit counter with MSB 4 bits = 1111, LSB 44 bits = 0
 *
 * Called when SCF capability is set in link memory entry.
 */
static void
wlc_scf_init_pn_sequences(wlc_scf_info_t *scf, d11linkmem_entry_t *link_entry)
{
	uint16 *tx_pn, *rx_pn;

	if (!scf || !link_entry)
		return;

	if (!SCF_ENAB(scf->wlc->pub))
		return;

	/* Get pointers to SCF PN fields in link memory */
	tx_pn = link_entry->rev141.scf_tx_pn;
	rx_pn = link_entry->rev141.scf_rx_pn;

	tx_pn[0] = htol16(0x0001);  /* TX PN bits [15:0] */
	tx_pn[1] = htol16(0x0000);  /* TX PN bits [31:16] */
	tx_pn[2] = htol16(0xF000);  /* TX PN bits [47:32], MSB 4 bits = 1111 */

	/* Initialize RX PN: MSB 4 bits = 1111 for CIPN, LSB 44 bits = 0 */
	rx_pn[0] = htol16(0x0000);  /* RX PN bits [15:0] */
	rx_pn[1] = htol16(0x0000);  /* RX PN bits [31:16] */
	rx_pn[2] = htol16(0xF000);  /* RX PN bits [47:32], MSB 4 bits = 1111 */

	WL_INFORM(("wl%d: %s: Initialized SCF PN sequences in link memory - "
		"TX: %04x%04x%04x, RX: %04x%04x%04x\n",
		WLCWLUNIT(scf->wlc), __FUNCTION__,
		tx_pn[2], tx_pn[1], tx_pn[0], rx_pn[2], rx_pn[1], rx_pn[0]));

} /* wlc_scf_init_pn_sequences */
