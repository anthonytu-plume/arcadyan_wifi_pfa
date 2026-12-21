/*
 * Management frame filter module source file
 *
 * RSSI based filtering of specified managment frames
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
 * $Id: wlc_filter_rx_mgmt_ctl_rssi.c 875935 2026-07-09 00:46:24Z $
 */

#include <wlc_cfg.h>

#ifdef WL_EAP_DROP_RX_MGMT_RSSI

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmendian.h>
#include <bcmutils.h>
#include <wlioctl.h>
#include <wlc_bsscfg.h>
#include <wlc.h>
#include <wlc_filter_rx_mgmt_ctl_rssi.h>

/* adopted from bcmproto.h */
#ifndef FRAME_DROP
#define FRAME_DROP 0
#endif
#ifndef FRAME_NOP
#define FRAME_NOP 1
#endif

/* IOVar table */
/* No ordering is imposed */
enum {
	IOV_FILT_RX_MGMT_RSSI, /* enable/disable */
	IOV_FILT_RX_MGMT_RSSI_LVL,
	IOV_LAST
};

static const bcm_iovar_t wlc_filter_rx_mgmt_ctl_rssi_iovars[] = {
	{"filt_rx_mgmt_rssi",        IOV_FILT_RX_MGMT_RSSI,     (0), (0), IOVT_BOOL,   0},
	{"filt_rx_mgmt_rssi_thresh", IOV_FILT_RX_MGMT_RSSI_LVL, (0), (0), IOVT_BUFFER,
	sizeof(int16)},
	{NULL, 0, 0, 0, 0, 0}
};

#define FRMCR_BSSCFG_CUBBY(wlc_frmcr_info, cfg)	\
	((cfg_frmcr_cubby_t *)BSSCFG_CUBBY((cfg), (wlc_frmcr_info)->cfgh))

typedef struct cfg_frmcr_cubby {
	bool		active;
	int16		threshold[FC_SUBTYPE_ACTION_NOACK + 1]; /* per MGMT CTRL type frame */
} cfg_frmcr_cubby_t;

/* Management frame filter module info */
struct wlc_filter_rx_mgmt_ctl_rssi_info {
	wlc_info_t	*wlc;
	uint16		cfgh;
};

/* local functions */
bool
wlc_filter_rx_mgmt_ctl_rssi(wlc_bsscfg_t *bsscfg,
	wlc_filter_rx_mgmt_ctl_rssi_info_t *vfrmcr_info,
	wlc_d11rxhdr_t *wrxh, uint16 func_code)
{
	int fk;
	bool rc = FRAME_NOP; /* don't drop */
	struct wlc_filter_rx_mgmt_ctl_rssi_info *mfrmcr_info =
		(struct wlc_filter_rx_mgmt_ctl_rssi_info *)vfrmcr_info;
	cfg_frmcr_cubby_t *frmcr_cubby;

	ASSERT(bsscfg != NULL);
	ASSERT(mfrmcr_info != NULL);
	ASSERT(wrxh != NULL);

	frmcr_cubby = FRMCR_BSSCFG_CUBBY(mfrmcr_info, bsscfg);

	if (frmcr_cubby->active == TRUE) {
		fk = FC_SUBTYPE(func_code);
		if (fk <= FC_SUBTYPE_ACTION_NOACK) {
			if (frmcr_cubby->threshold[fk] > (int16)wrxh->rssi) {
				rc = FRAME_DROP;
				WL_INFORM(("%s(%d): dropping mgmt pkt func_code = %d due to RSSI"
					" too low, thresh = %d, pkt_rssi = %d\n",
					__FUNCTION__, __LINE__, fk,
					frmcr_cubby->threshold[fk],
					wrxh->rssi));
			}
		}
	}

	return rc;
}

static int
wlc_filter_rx_mgmt_ctl_rssi_doiovar(void *ctx, uint32 actionid, void *params, uint p_len,
	void *arg, uint len, uint val_size, struct wlc_if *wlcif)
{
	struct wlc_filter_rx_mgmt_ctl_rssi_info *mfrmcr_info =
		(struct wlc_filter_rx_mgmt_ctl_rssi_info *)ctx;
	wlc_info_t *wlc = mfrmcr_info->wlc;
	cfg_frmcr_cubby_t *frmcr_cubby;
	wlc_bsscfg_t *bsscfg;
	int err = BCME_OK;
	int32 int_val = 0;
	int32 int_val2 = 0;
	int16 sint_val = 0;
	int32 *ret_int_ptr;
	bool bool_val;

	/* update bsscfg w/provided interface context */
	bsscfg = wlc_bsscfg_find_by_wlcif(wlc, wlcif);
	ASSERT(bsscfg != NULL);

	/* convenience int and bool vals for first 8 bytes of buffer */
	if (p_len >= (int)sizeof(int_val))
		bcopy(params, &int_val, sizeof(int_val));

	if (p_len >= (int)sizeof(int_val) * 2)
		bcopy((void*)((uintptr)params + sizeof(int_val)), &int_val2, sizeof(int_val));

	/* convenience int ptr for 4-byte gets (requires int aligned arg) */
	ret_int_ptr = (int32 *)arg;

	bool_val = (int_val != 0);

	/* update wlcif pointer */
	if (wlcif == NULL)
		wlcif = bsscfg->wlcif;
	ASSERT(wlcif != NULL);

	/* convenience int ptr for 4-byte gets (requires int aligned arg) */
	ret_int_ptr = (int32 *)arg;

	/* get frmcr_cubby from bsscfg */
	frmcr_cubby = FRMCR_BSSCFG_CUBBY(mfrmcr_info, bsscfg);
	ASSERT(frmcr_cubby != NULL);

	/* Do the actual parameter implementation */
	switch (actionid) {
		case IOV_GVAL(IOV_FILT_RX_MGMT_RSSI_LVL):
			if ((int_val >= 0) && (int_val <= FC_SUBTYPE_ACTION_NOACK)) {
				*ret_int_ptr = frmcr_cubby->threshold[int_val];
			} else {
				err = BCME_RANGE;
			}
			break;

		case IOV_SVAL(IOV_FILT_RX_MGMT_RSSI_LVL):
			int_val2 = (int_val >> 16);
			if ((int_val2 >= 0) && (int_val2 <= FC_SUBTYPE_ACTION_NOACK)) {
				sint_val = (int_val &= 0xFFFF);
				WL_PRINT(("filt_rx_mgmt_rssi_thresh = %d, %d\n",
					int_val2, sint_val));
				if ((sint_val >= WLC_RSSI_MINVAL) && (sint_val <= 0)) {
					frmcr_cubby->threshold[int_val2] = sint_val;
				} else {
					err = BCME_RANGE;
				}
			} else {
				err = BCME_RANGE;
			}
			break;

		case IOV_GVAL(IOV_FILT_RX_MGMT_RSSI):
			*ret_int_ptr = (int32)frmcr_cubby->active;
			break;

		case IOV_SVAL(IOV_FILT_RX_MGMT_RSSI):
			if (frmcr_cubby->active != bool_val) {
				frmcr_cubby->active = bool_val;
			}
			break;

		default:
			err = BCME_UNSUPPORTED;
			break;
	}

	return err;
}

static int
wlc_filter_rx_mgmt_ctl_rssi_cfg_init(void *ctx, wlc_bsscfg_t *cfg)
{
	struct wlc_filter_rx_mgmt_ctl_rssi_info *mfrmcr_info =
		(struct wlc_filter_rx_mgmt_ctl_rssi_info *)ctx;
	cfg_frmcr_cubby_t *frmcr_cubby = FRMCR_BSSCFG_CUBBY(mfrmcr_info, cfg);
	int i;

	frmcr_cubby->active = FALSE;

	for (i = 0; i <= FC_SUBTYPE_ACTION_NOACK; i++) {
		frmcr_cubby->threshold[i] = WLC_RSSI_MINVAL;
	}

	return BCME_OK;
}

wlc_filter_rx_mgmt_ctl_rssi_info_t *
BCMATTACHFN(wlc_filter_rx_mgmt_ctl_rssi_attach)(wlc_info_t *wlc)
{
	struct wlc_filter_rx_mgmt_ctl_rssi_info *mfrmcr_info;

	if (!wlc) {
		return NULL;
	}

	if ((mfrmcr_info = MALLOCZ(wlc->osh,
		sizeof(struct wlc_filter_rx_mgmt_ctl_rssi_info))) == NULL) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}

	mfrmcr_info->wlc = wlc;

	/* keep the module registration the last other add module unregistration
	 * in the error handling code below...
	 */
	if (wlc_module_register(wlc->pub, wlc_filter_rx_mgmt_ctl_rssi_iovars,
		"filter_rx_mgmt_ctl_rssi", mfrmcr_info,
		wlc_filter_rx_mgmt_ctl_rssi_doiovar, NULL, NULL, NULL) != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_module_register() failed\n",
		          wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	/* reserve cubby in the bsscfg container for private data */
	if (wlc_bsscfg_cubby_reserve(wlc, sizeof(cfg_frmcr_cubby_t), 0, &mfrmcr_info->cfgh, NULL,
		wlc_filter_rx_mgmt_ctl_rssi_cfg_init, NULL, NULL, mfrmcr_info)) {
		goto fail;
	}

	return mfrmcr_info;

	/* error handling */
fail:
	if (mfrmcr_info != NULL) {
		MFREE(wlc->osh, mfrmcr_info,
			sizeof(struct wlc_filter_rx_mgmt_ctl_rssi_info));
	}
	return NULL;
}

void
BCMATTACHFN(wlc_filter_rx_mgmt_ctl_rssi_detach)
	(wlc_filter_rx_mgmt_ctl_rssi_info_t *vfrmcr_info)
{
	wlc_info_t *wlc;
	struct wlc_filter_rx_mgmt_ctl_rssi_info *mfrmcr_info =
		(struct wlc_filter_rx_mgmt_ctl_rssi_info *)vfrmcr_info;

	if (!mfrmcr_info) {
		return;
	}

	wlc = mfrmcr_info->wlc;

	wlc_module_unregister(wlc->pub, "filter_rx_mgmt_ctl_rssi", mfrmcr_info);

	MFREE(wlc->osh, mfrmcr_info, sizeof(struct wlc_filter_rx_mgmt_ctl_rssi_info));
}
#endif /* WL_EAP_DROP_RX_MGMT_RSSI */
