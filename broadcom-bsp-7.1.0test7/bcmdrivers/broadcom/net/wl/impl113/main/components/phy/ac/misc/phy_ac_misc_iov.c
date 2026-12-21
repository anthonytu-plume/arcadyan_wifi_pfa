/*
 * ACPHY Miscellaneous module implementation - iovar handlers & registration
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
 * $Id: phy_ac_misc_iov.c 872239 2026-05-12 02:08:20Z $
 */

#include <phy_ac_misc_iov.h>
#include <phy_ac_misc.h>
#include <wlc_iocv_reg.h>
#include <phy_ac_info.h>
#include <phy_ac_rssi.h>

/* iovar ids */
enum {
	IOV_PHY_RXGAINERR_2G = 1,
	IOV_PHY_RXGAINERR_5GL = 2,
	IOV_PHY_RXGAINERR_5GM = 3,
	IOV_PHY_RXGAINERR_5GH = 4,
	IOV_PHY_RXGAINERR_5GU = 5,
	IOV_PHY_RUD_AGC_ENABLE = 6,
	IOV_PHY_RXFDIQI = 7,
	IOV_PHY_VASIP_SC = 8,
#ifdef WL_EAP_FFT_SAMPLE
	IOV_PHY_FFT_CAPTURE = 9,
#endif
	IOV_PHY_RXGAINERR_6G = 10,
	IOV_PHY_HWRSSI_TRT_2G = 11,
	IOV_PHY_HWRSSI_TRT_5G6G = 12,
	IOV_PHY_RXPLCP_PARSE = 13,
	IOV_PHY_HWRSSI_MIDGAIN_2G = 14,
	IOV_PHY_HWRSSI_MIDGAIN_5G6G = 15,
	IOV_PHY_HWRSSI_MIDGAIN_ENABLE = 16,
	IOV_PHY_PHASE_ERROR_WAR = 17,
	IOV_PHY_GAIN_TEMP_SLOPE_2G = 18,
	IOV_PHY_GAIN_TEMP_SLOPE_5G6G = 19,
	IOV_PHY_HWRSSI_TRT_5G = 20,
	IOV_PHY_HWRSSI_TRT_6G = 21,
	IOV_PHY_HWRSSI_MIDGAIN_5G = 22,
	IOV_PHY_HWRSSI_MIDGAIN_6G = 23,
	IOV_PHY_HWRSSI_MIDGAIN_RANG_EN = 24,
	IOV_PHY_HWRSSI_MIDGAIN_RANGL_2G = 25,
	IOV_PHY_HWRSSI_MIDGAIN_RANGU_2G = 26,
	IOV_PHY_HWRSSI_MIDGAIN_RANGL_5G = 27,
	IOV_PHY_HWRSSI_MIDGAIN_RANGU_5G = 28,
	IOV_PHY_HWRSSI_MIDGAIN_RANGL_6G = 29,
	IOV_PHY_HWRSSI_MIDGAIN_RANGU_6G = 30,
	IOV_PHY_RXSMC_PARSE = 31,
	IOV_PHY_HWRSSI_SB4L_6G_EN = 32,
	IOV_PHY_HWRSSI_SB4L_6G_MIDGAIN = 33,
	IOV_PHY_HWRSSI_SB4L_6G_TRT = 34
};

static const bcm_iovar_t phy_ac_misc_iovars[] = {
#if defined(WLTEST) || defined(BCMDBG)
	{"phy_vasip_sc", IOV_PHY_VASIP_SC,
	(IOVF_SET_UP), 0, IOVT_BUFFER, 4*sizeof(int8)},
#endif
#ifdef WLTEST
	{"phy_rxgainerr_2g", IOV_PHY_RXGAINERR_2G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 4*sizeof(int8)},
	{"phy_rxgainerr_5gl", IOV_PHY_RXGAINERR_5GL,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 4*sizeof(int8)},
	{"phy_rxgainerr_5gm", IOV_PHY_RXGAINERR_5GM,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 4*sizeof(int8)},
	{"phy_rxgainerr_5gh", IOV_PHY_RXGAINERR_5GH,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 4*sizeof(int8)},
	{"phy_rxgainerr_5gu", IOV_PHY_RXGAINERR_5GU,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 4*sizeof(int8)},
	{"phy_force_rxfdiqi", IOV_PHY_RXFDIQI,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, sizeof(int8)},
#endif /* WLTEST */
	{"rud_agc_enable", IOV_PHY_RUD_AGC_ENABLE,
	(IOVF_SET_UP | IOVF_GET_UP | IOVF_MFG), 0, IOVT_INT16, 0},
#ifdef WL_EAP_FFT_SAMPLE
	{"phy_fft_capture", IOV_PHY_FFT_CAPTURE, 0, IOVT_UINT32, IOVT_UINT32, 0},
#endif /* WL_EAP_FFT_SAMPLE */
	{"phy_rxgainerr_6g", IOV_PHY_RXGAINERR_6G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 5*sizeof(int8)},
	{"phy_hwrssi_trt_2g", IOV_PHY_HWRSSI_TRT_2G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 4*sizeof(int8)},
	{"phy_hwrssi_trt_5g6g", IOV_PHY_HWRSSI_TRT_5G6G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 5*sizeof(int8)},
	{"phy_rxplcp_parse", IOV_PHY_RXPLCP_PARSE, (IOVF_SET_UP), 0, IOVT_UINT8, 0},
	{"phy_hwrssi_midgain_2g", IOV_PHY_HWRSSI_MIDGAIN_2G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 4*sizeof(int8)},
	{"phy_hwrssi_midgain_5g6g", IOV_PHY_HWRSSI_MIDGAIN_5G6G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 5*sizeof(int8)},
	{"phy_hwrssi_midgain_enable", IOV_PHY_HWRSSI_MIDGAIN_ENABLE,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 1*sizeof(int8)},
	{"phy_phase_error_war", IOV_PHY_PHASE_ERROR_WAR,
	(IOVF_GET_UP | IOVF_MFG), 0, IOVT_BUFFER, 1*sizeof(int8)},
	{"phy_gain_temp_slope_2g", IOV_PHY_GAIN_TEMP_SLOPE_2G,
	(IOVF_GET_UP | IOVF_SET_UP), 0, IOVT_BUFFER, 1*sizeof(int8)},
	{"phy_gain_temp_slope_5g6g", IOV_PHY_GAIN_TEMP_SLOPE_5G6G,
	(IOVF_GET_UP | IOVF_SET_UP), 0, IOVT_BUFFER, 1*sizeof(int8)},
	{"phy_hwrssi_trt_5g", IOV_PHY_HWRSSI_TRT_5G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 5*sizeof(int8)},
	{"phy_hwrssi_trt_6g", IOV_PHY_HWRSSI_TRT_6G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 5*sizeof(int8)},
	{"phy_hwrssi_midgain_5g", IOV_PHY_HWRSSI_MIDGAIN_5G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 5*sizeof(int8)},
	{"phy_hwrssi_midgain_6g", IOV_PHY_HWRSSI_MIDGAIN_6G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 5*sizeof(int8)},
	{"phy_hwrssi_midgain_rang_en", IOV_PHY_HWRSSI_MIDGAIN_RANG_EN,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 1*sizeof(int8)},
	{"phy_hwrssi_midgain_rangl_2g", IOV_PHY_HWRSSI_MIDGAIN_RANGL_2G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 2*sizeof(int8)},
	{"phy_hwrssi_midgain_rangu_2g", IOV_PHY_HWRSSI_MIDGAIN_RANGU_2G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 2*sizeof(int8)},
	{"phy_hwrssi_midgain_rangl_5g", IOV_PHY_HWRSSI_MIDGAIN_RANGL_5G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 5*sizeof(int8)},
	{"phy_hwrssi_midgain_rangu_5g", IOV_PHY_HWRSSI_MIDGAIN_RANGU_5G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 5*sizeof(int8)},
	{"phy_hwrssi_midgain_rangl_6g", IOV_PHY_HWRSSI_MIDGAIN_RANGL_6G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 5*sizeof(int8)},
	{"phy_hwrssi_midgain_rangu_6g", IOV_PHY_HWRSSI_MIDGAIN_RANGU_6G,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 5*sizeof(int8)},
	{"phy_rxsmc_parse", IOV_PHY_RXSMC_PARSE, (IOVF_SET_UP), 0, IOVT_UINT8, 0},
	{"phy_hwrssi_sb4l_6g_en", IOV_PHY_HWRSSI_SB4L_6G_EN,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 1*sizeof(int8)},
	{"phy_hwrssi_sb4l_6g_midgain", IOV_PHY_HWRSSI_SB4L_6G_MIDGAIN,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 4*sizeof(int8)},
	{"phy_hwrssi_sb4l_6g_trt", IOV_PHY_HWRSSI_SB4L_6G_TRT,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 4*sizeof(int8)},
	{NULL, 0, 0, 0, 0, 0}
};

#include <wlc_patch.h>

static int
phy_ac_misc_doiovar(void *ctx, uint32 aid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{

	phy_info_t *pi = (phy_info_t *)ctx;
	int err = BCME_OK;
	int8 *setDeltaValues = p, *getDeltaValues = a;
	uint8 core;
#ifdef WLTEST
	uint8 actvcore;
	phy_stf_data_t *stf_shdata = phy_stf_get_data(pi->stfi);
	uint8 rx_coremask = stf_shdata->hw_phyrxchain;
#endif /* WLTEST */

	phy_ac_rssi_info_t *rssii = pi->u.pi_acphy->rssii;
	int16 comp_val[PHY_CORE_MAX] = {0};

	BCM_REFERENCE(getDeltaValues);
	BCM_REFERENCE(setDeltaValues);
	BCM_REFERENCE(core);

	switch (aid) {
#ifdef WLTEST
	case IOV_SVAL(IOV_PHY_RXGAINERR_2G):
		actvcore = 0;
		FOREACH_CORE(pi, core) {
			 // check if core is active then only assign to active ones
			if ((rx_coremask >> core) & 0x1) {
				pi->rxgainerr_2g[core] = setDeltaValues[actvcore];
				actvcore++;
			} else {  // assign 0dB to inactive core
				pi->rxgainerr_2g[core] = 0;
			}
		}
		pi->rxgainerr2g_isempty = FALSE;
		break;

	case IOV_GVAL(IOV_PHY_RXGAINERR_2G):
		actvcore = 0;
		FOREACH_CORE(pi, core) {
			 // check if core is active then only assign to active ones
			if ((rx_coremask >> core) & 0x1) {
				getDeltaValues[actvcore] = pi->rxgainerr_2g[core];
				actvcore++;
			}
		}
		break;

	case IOV_SVAL(IOV_PHY_RXGAINERR_5GL):
		actvcore = 0;
		FOREACH_CORE(pi, core) {
			 // check if core is active then only assign to active ones
			if ((rx_coremask >> core) & 0x1) {
				pi->rxgainerr_5gl[core] = setDeltaValues[actvcore];
				actvcore++;
			} else {  // assign 0dB to inactive core
				pi->rxgainerr_5gl[core] = 0;
			}
		}
		pi->rxgainerr5gl_isempty = FALSE;
		break;

	case IOV_GVAL(IOV_PHY_RXGAINERR_5GL):
		actvcore = 0;
		FOREACH_CORE(pi, core) {
			 // check if core is active then only assign to active ones
			if ((rx_coremask >> core) & 0x1) {
				getDeltaValues[actvcore] = pi->rxgainerr_5gl[core];
				actvcore++;
			}
		}
		break;

	case IOV_SVAL(IOV_PHY_RXGAINERR_5GM):
		actvcore = 0;
		FOREACH_CORE(pi, core) {
			 // check if core is active then only assign to active ones
			if ((rx_coremask >> core) & 0x1) {
				pi->rxgainerr_5gm[core] = setDeltaValues[actvcore];
				actvcore++;
			} else {  // assign 0dB to inactive core
				pi->rxgainerr_5gm[core] = 0;
			}
		}
		pi->rxgainerr5gm_isempty = FALSE;
		break;

	case IOV_GVAL(IOV_PHY_RXGAINERR_5GM):
		actvcore = 0;
		FOREACH_CORE(pi, core) {
			 // check if core is active then only assign to active ones
			if ((rx_coremask >> core) & 0x1) {
				getDeltaValues[actvcore] = pi->rxgainerr_5gm[core];
				actvcore++;
			}
		}
		break;

	case IOV_SVAL(IOV_PHY_RXGAINERR_5GH):
		actvcore = 0;
		FOREACH_CORE(pi, core) {
			 // check if core is active then only assign to active ones
			if ((rx_coremask >> core) & 0x1) {
				pi->rxgainerr_5gh[core] = setDeltaValues[actvcore];
				actvcore++;
			} else {  // assign 0dB to inactive core
				pi->rxgainerr_5gh[core] = 0;
			}
		}
		pi->rxgainerr5gh_isempty = FALSE;
		break;

	case IOV_GVAL(IOV_PHY_RXGAINERR_5GH):
		actvcore = 0;
		FOREACH_CORE(pi, core) {
			 // check if core is active then only assign to active ones
			if ((rx_coremask >> core) & 0x1) {
				getDeltaValues[actvcore] = pi->rxgainerr_5gh[core];
				actvcore++;
			}
		}
		break;

	case IOV_SVAL(IOV_PHY_RXGAINERR_5GU):
		actvcore = 0;
		FOREACH_CORE(pi, core) {
			 // check if core is active then only assign to active ones
			if ((rx_coremask >> core) & 0x1) {
				pi->rxgainerr_5gu[core] = setDeltaValues[actvcore];
				actvcore++;
			} else {  // assign 0dB to inactive core
				pi->rxgainerr_5gu[core] = 0;
			}
		}
		pi->rxgainerr5gu_isempty = FALSE;
		break;

	case IOV_GVAL(IOV_PHY_RXGAINERR_5GU):
		actvcore = 0;
		FOREACH_CORE(pi, core) {
			 // check if core is active then only assign to active ones
			if ((rx_coremask >> core) & 0x1) {
				getDeltaValues[actvcore] = pi->rxgainerr_5gu[core];
				actvcore++;
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_RXFDIQI):
		pi->u.pi_acphy->rxiqcali->fdiqi->forced_val = (int32) *setDeltaValues;
		pi->u.pi_acphy->rxiqcali->fdiqi->forced = TRUE;
		break;
	case IOV_GVAL(IOV_PHY_RXFDIQI):
		if (pi->u.pi_acphy->rxiqcali->fdiqi->enabled) {
			*getDeltaValues = 1;
		} else {
			*getDeltaValues = 0;
		}
		break;

	case IOV_SVAL(IOV_PHY_HWRSSI_TRT_2G):
		actvcore = 0;
		FOREACH_CORE(pi, core) {
			 // check if core is active then only assign to active ones
			if ((rx_coremask >> core) & 0x1) {
				pi->hwrssioffset_trt_2g[core] = setDeltaValues[actvcore];
				actvcore++;
			} else {  // assign 0dB to inactive core
				pi->hwrssioffset_trt_2g[core] = 0;
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_TRT_2G):
		actvcore = 0;
		FOREACH_CORE(pi, core) {
			 // check if core is active then only assign to active ones
			if ((rx_coremask >> core) & 0x1) {
				getDeltaValues[actvcore] = pi->hwrssioffset_trt_2g[core];
				actvcore++;
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_MIDGAIN_2G):
		actvcore = 0;
		FOREACH_CORE(pi, core) {
			 // check if core is active then only assign to active ones
			if ((rx_coremask >> core) & 0x1) {
				pi->hwrssimidgain_2g[core] = setDeltaValues[actvcore];
				actvcore++;
			} else {  // assign 0dB to inactive core
				pi->hwrssimidgain_2g[core] = 0;
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_MIDGAIN_2G):
		actvcore = 0;
		FOREACH_CORE(pi, core) {
			 // check if core is active then only assign to active ones
			if ((rx_coremask >> core) & 0x1) {
				getDeltaValues[actvcore] = pi->hwrssimidgain_2g[core];
				actvcore++;
			}
		}
		break;

#endif /* WLTEST */
	case IOV_SVAL(IOV_PHY_RUD_AGC_ENABLE):
		{
			int32 int_val = 0;
			if (plen >= (uint)sizeof(int_val)) {
				bcopy(p, &int_val, sizeof(int_val));
			}
			err = phy_ac_misc_set_rud_agc_enable(pi->u.pi_acphy->misci, int_val);
		}
		break;

	case IOV_GVAL(IOV_PHY_RUD_AGC_ENABLE):
		{
			int32 *ret_int_ptr = (int32 *)a;
			err = phy_ac_misc_get_rud_agc_enable(pi->u.pi_acphy->misci, ret_int_ptr);
		}
		break;
	case IOV_SVAL(IOV_PHY_VASIP_SC):
		{
			int32 int_val = 0;
			if (plen >= (uint)sizeof(int_val)) {
				bcopy(p, &int_val, sizeof(int_val));
			}
			wlc_vasip_sample_capture_set(pi, int_val, FALSE, -1, -1);
		}
		break;

	case IOV_SVAL(IOV_PHY_RXGAINERR_6G):
		{
			uint8 sb = setDeltaValues[0]; // args: subband core0 core1 core2 core3
			uint8 sb_curr = phy_ac_get_subband_indx(pi);
			if (sb >= ARRAYSIZE(pi->rxgainerr_6g[0])) {
				err = BCME_RANGE;
				break;
			}
			FOREACH_CORE(pi, core) {
				pi->rxgainerr_6g[core][sb] = setDeltaValues[core+1];
			}

			if (sb == sb_curr) {
				// update gainerr and info->gain_err
				phy_ac_rssi_init_gain_err(rssii);
				// update shm gain error values
				phy_ac_rssi_compute_compensation(rssii, comp_val, TRUE, TRUE);
			}
			pi->rxgainerr6g_isempty[sb] = FALSE;
		}
		break;

	case IOV_GVAL(IOV_PHY_RXGAINERR_6G):
		{
			uint8 sb;

			sb = phy_ac_get_subband_indx(pi);
			getDeltaValues[0] = sb;
			FOREACH_CORE(pi, core) {
				getDeltaValues[core+1] = pi->rxgainerr_6g[core][sb];
			}
		}
		break;

	case IOV_SVAL(IOV_PHY_HWRSSI_TRT_5G6G):
		{
			uint8 sb = setDeltaValues[0]; // args: subband core0 core1 core2 core3
			if (sb >= ARRAYSIZE(pi->hwrssioffset_trt_5g_6g[0])) {
				err = BCME_RANGE;
				break;
			}
			FOREACH_CORE(pi, core) {
				pi->hwrssioffset_trt_5g_6g[core][sb] = setDeltaValues[core+1];
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_TRT_5G6G):
		{
			uint8 sb;

			sb = phy_ac_get_subband_indx(pi);
			getDeltaValues[0] = sb;
			FOREACH_CORE(pi, core) {
				getDeltaValues[core+1] = pi->hwrssioffset_trt_5g_6g[core][sb];
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_RXPLCP_PARSE):
		err = phy_ac_misc_get_rxplcp_parse(pi);
		break;

	case IOV_SVAL(IOV_PHY_HWRSSI_MIDGAIN_5G6G):
		{
			uint8 sb = setDeltaValues[0]; // args: subband core0 core1 core2 core3
			if (sb >= ARRAYSIZE(pi->hwrssimidgain_5g_6g[0])) {
				err = BCME_RANGE;
				break;
			}
			FOREACH_CORE(pi, core) {
				pi->hwrssimidgain_5g_6g[core][sb] = setDeltaValues[core+1];
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_MIDGAIN_5G6G):
		{
			uint8 sb;

			sb = phy_ac_get_subband_indx(pi);
			getDeltaValues[0] = sb;
			FOREACH_CORE(pi, core) {
				getDeltaValues[core+1] = pi->hwrssimidgain_5g_6g[core][sb];
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_MIDGAIN_ENABLE):
		{
			pi->hwrssimidgain_enable = setDeltaValues[0];
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_MIDGAIN_ENABLE):
		{
			getDeltaValues[0] = pi->hwrssimidgain_enable;
		}
		break;
	case IOV_GVAL(IOV_PHY_PHASE_ERROR_WAR):
		{
			getDeltaValues[0] = pi->phase_error_war;
		}
		break;
	case IOV_SVAL(IOV_PHY_PHASE_ERROR_WAR):
		{
			pi->phase_error_war = setDeltaValues[0];
			wlc_phy_phase_error_war(pi);
		}
		break;
	case IOV_SVAL(IOV_PHY_GAIN_TEMP_SLOPE_2G):
		{
			pi->phy_gain_temp_slope_2G = setDeltaValues[0];
		}
		break;

	case IOV_GVAL(IOV_PHY_GAIN_TEMP_SLOPE_2G):
		{
			getDeltaValues[0] = pi->phy_gain_temp_slope_2G;
		}
		break;
	case IOV_SVAL(IOV_PHY_GAIN_TEMP_SLOPE_5G6G):
		{
			pi->phy_gain_temp_slope_5G6G = setDeltaValues[0];
		}
		break;

	case IOV_GVAL(IOV_PHY_GAIN_TEMP_SLOPE_5G6G):
		{
			getDeltaValues[0] = pi->phy_gain_temp_slope_5G6G;
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_TRT_5G):
		{
			uint8 sb = setDeltaValues[0]; // args: subband core0 core1 core2 core3
			if (sb >= ARRAYSIZE(pi->hwrssioffset_trt_5g[0])) {
				err = BCME_RANGE;
				break;
			}
			FOREACH_CORE(pi, core) {
				pi->hwrssioffset_trt_5g[core][sb] = setDeltaValues[core+1];
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_TRT_5G):
		{
			uint8 sb;

			sb = phy_ac_get_subband_indx(pi);
			getDeltaValues[0] = sb;
			FOREACH_CORE(pi, core) {
				getDeltaValues[core+1] = pi->hwrssioffset_trt_5g[core][sb];
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_TRT_6G):
		{
			uint8 sb = setDeltaValues[0]; // args: subband core0 core1 core2 core3
			if (sb >= ARRAYSIZE(pi->hwrssioffset_trt_6g[0])) {
				err = BCME_RANGE;
				break;
			}
			FOREACH_CORE(pi, core) {
				pi->hwrssioffset_trt_6g[core][sb] = setDeltaValues[core+1];
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_TRT_6G):
		{
			uint8 sb;

			sb = phy_ac_get_subband_indx(pi);
			getDeltaValues[0] = sb;
			FOREACH_CORE(pi, core) {
				getDeltaValues[core+1] = pi->hwrssioffset_trt_6g[core][sb];
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_MIDGAIN_5G):
		{
			uint8 sb = setDeltaValues[0]; // args: subband core0 core1 core2 core3
			if (sb >= ARRAYSIZE(pi->hwrssimidgain_5g[0])) {
				err = BCME_RANGE;
				break;
			}
			FOREACH_CORE(pi, core) {
				pi->hwrssimidgain_5g[core][sb] = setDeltaValues[core+1];
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_MIDGAIN_5G):
		{
			uint8 sb;

			sb = phy_ac_get_subband_indx(pi);
			getDeltaValues[0] = sb;
			FOREACH_CORE(pi, core) {
				getDeltaValues[core+1] = pi->hwrssimidgain_5g[core][sb];
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_MIDGAIN_6G):
		{
			uint8 sb = setDeltaValues[0]; // args: subband core0 core1 core2 core3
			if (sb >= ARRAYSIZE(pi->hwrssimidgain_6g[0])) {
				err = BCME_RANGE;
				break;
			}
			FOREACH_CORE(pi, core) {
				pi->hwrssimidgain_6g[core][sb] = setDeltaValues[core+1];
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_MIDGAIN_6G):
		{
			uint8 sb;

			sb = phy_ac_get_subband_indx(pi);
			getDeltaValues[0] = sb;
			FOREACH_CORE(pi, core) {
				getDeltaValues[core+1] = pi->hwrssimidgain_6g[core][sb];
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_MIDGAIN_RANG_EN):
		{
			pi->hwrssimidgain_rang_en = setDeltaValues[0];
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_MIDGAIN_RANG_EN):
		{
			getDeltaValues[0] = pi->hwrssimidgain_rang_en;
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_MIDGAIN_RANGL_5G):
		{
			uint8 bw_idx = 0; // args: bw20 bw40 bw80 bw160
			for (bw_idx = 0; bw_idx < 4; bw_idx++) {
				pi->hwrssimidgain_rangl_5g[bw_idx] = setDeltaValues[bw_idx];
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_MIDGAIN_RANGL_5G):
		{
			uint8 bw_idx = 0; // args: bw20 bw40 bw80 bw160

			for (bw_idx = 0; bw_idx < 4; bw_idx++) {
				getDeltaValues[bw_idx] = pi->hwrssimidgain_rangl_5g[bw_idx];
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_MIDGAIN_RANGU_5G):
		{
			uint8 bw_idx = 0; // args: bw20 bw40 bw80 bw160
			for (bw_idx = 0; bw_idx < 4; bw_idx++) {
				pi->hwrssimidgain_rangu_5g[bw_idx] = setDeltaValues[bw_idx];
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_MIDGAIN_RANGU_5G):
		{
			uint8 bw_idx = 0; // args: bw20 bw40 bw80 bw160

			for (bw_idx = 0; bw_idx < 4; bw_idx++) {
				getDeltaValues[bw_idx] = pi->hwrssimidgain_rangu_5g[bw_idx];
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_MIDGAIN_RANGL_6G):
		{
			uint8 bw_idx = 0; // args: bw20 bw40 bw80 bw160i bw320
			for (bw_idx = 0; bw_idx < 5; bw_idx++) {
				pi->hwrssimidgain_rangl_6g[bw_idx] = setDeltaValues[bw_idx];
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_MIDGAIN_RANGL_6G):
		{
			uint8 bw_idx = 0; // args: bw20 bw40 bw80 bw160 bw320

			for (bw_idx = 0; bw_idx < 5; bw_idx++) {
				getDeltaValues[bw_idx] = pi->hwrssimidgain_rangl_6g[bw_idx];
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_MIDGAIN_RANGU_6G):
		{
			uint8 bw_idx = 0; // args: bw20 bw40 bw80 bw160i bw320
			for (bw_idx = 0; bw_idx < 5; bw_idx++) {
				pi->hwrssimidgain_rangu_6g[bw_idx] = setDeltaValues[bw_idx];
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_MIDGAIN_RANGU_6G):
		{
			uint8 bw_idx = 0; // args: bw20 bw40 bw80 bw160 bw320

			for (bw_idx = 0; bw_idx < 5; bw_idx++) {
				getDeltaValues[bw_idx] = pi->hwrssimidgain_rangu_6g[bw_idx];
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_MIDGAIN_RANGL_2G):
		{
			uint8 bw_idx = 0; // args: bw20 bw40
			for (bw_idx = 0; bw_idx < 2; bw_idx++) {
				pi->hwrssimidgain_rangl_2g[bw_idx] = setDeltaValues[bw_idx];
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_MIDGAIN_RANGL_2G):
		{
			uint8 bw_idx = 0; // args: bw20 bw40

			for (bw_idx = 0; bw_idx < 2; bw_idx++) {
				getDeltaValues[bw_idx] = pi->hwrssimidgain_rangl_2g[bw_idx];
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_MIDGAIN_RANGU_2G):
		{
			uint8 bw_idx = 0; // args: bw20 bw40
			for (bw_idx = 0; bw_idx < 2; bw_idx++) {
				pi->hwrssimidgain_rangu_2g[bw_idx] = setDeltaValues[bw_idx];
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_MIDGAIN_RANGU_2G):
		{
			uint8 bw_idx = 0; // args: bw20 bw40

			for (bw_idx = 0; bw_idx < 2; bw_idx++) {
				getDeltaValues[bw_idx] = pi->hwrssimidgain_rangu_2g[bw_idx];
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_RXSMC_PARSE):
		{
			if (ACMAJORREV_GE139(pi->pubpi->phy_rev)) {
				err = phy_ac_misc_get_rxsmc_parse(pi);
			} else {
				err = BCME_UNSUPPORTED;
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_SB4L_6G_EN):
		{
			pi->hwrssioffset_6g_sb4l_en = setDeltaValues[0];
		}
		break;
	case IOV_GVAL(IOV_PHY_HWRSSI_SB4L_6G_EN):
		{
			getDeltaValues[0] = pi->hwrssioffset_6g_sb4l_en;
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_SB4L_6G_TRT):
		{
			//uint8 sb = setDeltaValues[0]; // args: core0 core1 core2 core3
			FOREACH_CORE(pi, core) {
				pi->hwrssioffset_trt_6g_sb4l[core] = setDeltaValues[core];
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_SB4L_6G_TRT):
		{
			//uint8 sb;

			//sb = phy_ac_get_subband_indx(pi);
			//getDeltaValues[0] = sb;
			FOREACH_CORE(pi, core) {
				getDeltaValues[core] = pi->hwrssioffset_trt_6g_sb4l[core];
			}
		}
		break;
	case IOV_SVAL(IOV_PHY_HWRSSI_SB4L_6G_MIDGAIN):
		{
			//uint8 sb = setDeltaValues[0]; // args: core0 core1 core2 core3
			FOREACH_CORE(pi, core) {
				pi->hwrssimidgain_6g_sb4l[core] = setDeltaValues[core];
			}
		}
		break;

	case IOV_GVAL(IOV_PHY_HWRSSI_SB4L_6G_MIDGAIN):
		{
			//uint8 sb;

			//sb = phy_ac_get_subband_indx(pi);
			//getDeltaValues[0] = sb;
			FOREACH_CORE(pi, core) {
				getDeltaValues[core] = pi->hwrssimidgain_6g_sb4l[core];
			}
		}
		break;
	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	return err;
}

/* register iovar table to the system */
int
BCMATTACHFN(phy_ac_misc_register_iovt)(phy_info_t *pi, wlc_iocv_info_t *ii)
{
	wlc_iovt_desc_t iovd;
#if defined(WLC_PATCH_IOCTL)
	wlc_iov_disp_fn_t disp_fn = IOV_PATCH_FN;
	const bcm_iovar_t *patch_table = IOV_PATCH_TBL;
#else
	wlc_iov_disp_fn_t disp_fn = NULL;
	const bcm_iovar_t* patch_table = NULL;
#endif /* WLC_PATCH_IOCTL */

	ASSERT(ii != NULL);

	wlc_iocv_init_iovd(phy_ac_misc_iovars,
	                   NULL, NULL,
	                   phy_ac_misc_doiovar, disp_fn, patch_table, pi,
	                   &iovd);

	return wlc_iocv_register_iovt(ii, &iovd);
}
