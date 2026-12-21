/*
 * 11n protection module APIs
 * Broadcom 802.11abg Networking Device Driver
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
 * $Id: wlc_prot_n.h 861867 2025-10-01 10:29:40Z $
 */

#ifndef _wlc_prot_n_h_
#define _wlc_prot_n_h_

/* data APIs */
/* module specific states - read only */
struct wlc_prot_n_info {
	uint16 cfgh;			/* bsscfg cubby handle */
};

/* bsscfg specific states - read only */
typedef struct wlc_prot_n_cfg {
	int8 n_cfg;
	bool nongf;			/* non-GF present protection */
} wlc_prot_n_cfg_t;
#define WLC_PROT_N_CFG(prot, cfg)	((wlc_prot_n_cfg_t *)BSSCFG_CUBBY(cfg, (prot)->cfgh))
#define WLC_PROT_N_CFG_N(prot, cfg)	(WLC_PROT_N_CFG(prot, cfg)->n_cfg)
#define WLC_PROT_N_CFG_NONGF(prot, cfg)	(WLC_PROT_N_CFG(prot, cfg)->nongf)

/* function APIs */
/* module entries */
extern wlc_prot_n_info_t *wlc_prot_n_attach(wlc_info_t *wlc);
extern void wlc_prot_n_detach(wlc_prot_n_info_t *prot);

/* configuration change */
extern void wlc_prot_n_cfg_set(wlc_prot_n_info_t *prot, uint idx, int val);
/* wlc_prot_n_cfg_set() idx */
#define	WLC_PROT_N_USER		1	/* gmode specified by the user */
#define	WLC_PROT_N_PAM_OVR	2	/* n preamble override */
extern void wlc_prot_n_cfg_init(wlc_prot_n_info_t *prot, wlc_bsscfg_t *cfg);

/* condition change */
extern void wlc_prot_n_cond_upd(wlc_prot_n_info_t *prot, struct scb *scb);

/* timeout change */
extern void wlc_prot_n_ovlp_upd(wlc_prot_n_info_t *prot, chanspec_t chspec,
	ht_add_ie_t *add_ie, ht_cap_ie_t *cap_ie, bool is_erp, bool bw40);
extern void wlc_prot_n_to_upd(wlc_prot_n_info_t *prot, wlc_bsscfg_t *cfg,
	ht_add_ie_t *add_ie, ht_cap_ie_t *cap_ie, bool is_erp, bool bw40);

/* nmode change */
extern void wlc_prot_n_mode_reset(wlc_prot_n_info_t *prot, bool force);
extern bool wlc_prot_n_mode_upd(wlc_prot_n_info_t *prot, wlc_bsscfg_t *cfg);

/* IE change */
extern void wlc_prot_n_build_add_ie(wlc_prot_n_info_t *prot, wlc_bsscfg_t *cfg,
	ht_add_ie_t *add_ie);

/* accessors */
extern bool wlc_prot_n_ht40int(wlc_prot_n_info_t *prot, wlc_bsscfg_t *cfg);

/* protection initialization */
extern void wlc_prot_n_init(wlc_prot_n_info_t *prot, wlc_bsscfg_t *cfg);

extern uint8 wlc_prot_n_get_non11n_apsd_assoc(wlc_prot_n_info_t *prot, wlc_bsscfg_t *cfg);

#endif /* _wlc_prot_n_h_ */
