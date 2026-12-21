/*
 * @file
 * @brief
 *
 *  Air-IQ IOVAR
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
 * $Id: wlc_airiq_iov.c 880736 2026-10-16 20:46:07Z $
 *
 */

#include <wlc_airiq.h>
#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <siutils.h>
#include <bcmendian.h>
#include <wlioctl.h>
#include <d11.h>
#include <wlc_rate.h>
#include <wlc_pub.h>
#include <wlc_key.h>
#include <wlc_bsscfg.h>
#include <wlc_channel.h>
#include <wlc_tx.h>
#include <wlc_scandb.h>
#include <wlc.h>
#include <phy_ac.h>
#include <phy_utils_reg.h>
#include <wlc_phyreg_ac.h>
#include <wlc_bmac.h>
#include <wl_export.h>
#include <wlc_scan.h>
#include <wlc_types.h>
#include <wlc_airiq.h>
#include <wlc_modesw.h>
#include <wlc_dfs.h>

#include <phy_dbg.h>
#include <phy_mem.h>
#include <bcm_math.h>
#include <phy_btcx.h>
#include <phy_calmgr.h>
#include <phy_type_txiqlocal.h>
#include <phy_ac.h>
#include <phy_ac_txiqlocal.h>
#include <wlc_phyreg_ac.h>
#include <phy_utils_reg.h>
#include <phy_ac_info.h>
#include <phy_ac_radio.h>
#include <phy_rxgcrs_api.h>
#include <phy_ac_tof.h>
#include <phy_rstr.h>
#include <phy_utils_var.h>
#include <bcmdevs.h>
#include <phy_stf.h>

/*  */
/* AIRIQ IOVars */
/*  */
enum {
	/* scan control */
	IOV_AIRIQ_SCANNING               = 0x01,
	IOV_AIRIQ_SCAN                   = 0x02,
	IOV_AIRIQ_SCAN_ABORT             = 0x03,
	IOV_AIRIQ_HOME_SCAN              = 0x04,
	IOV_AIRIQ_CORE                   = 0x05,
	IOV_AIRIQ_SCAN_PARAMS            = 0x06,
	/* gain/radio settings */
	IOV_AIRIQ_GAIN_TABLE_24GHZ       = 0x10,
	IOV_AIRIQ_GAIN_TABLE_5GHZ        = 0x11,
	IOV_AIRIQ_GAIN                   = 0x12,
	IOV_AIRIQ_GAIN_TABLE_6GHZ        = 0x13,
	/* CPU load optimization/tuning */
	IOV_AIRIQ_SCAN_CPU               = 0x20,
	IOV_AIRIQ_MEASURE_CPU            = 0x21,
	IOV_AIRIQ_FFTS_CAP_LIMIT         = 0x22,
	IOV_AIRIQ_SCAN_SCALE             = 0x23,
	IOV_AIRIQ_SIRQ_THR               = 0x24,
	IOV_AIRIQ_IDLE_THR               = 0x25,
	/* Wi-Fi traffic coexistence tuning */
	IOV_AIRIQ_CTS2SELF               = 0x40,
	IOV_AIRIQ_SCANMUTE               = 0x41,
	IOV_AIRIQ_MANGAIN                = 0x50,
	IOV_AIRIQ_VASIP4X4               = 0x51,
	IOV_AIRIQ_SAMPLE_CAP	         = 0x52,
	/*	blanking IOVARS */
	IOV_AIRIQ_EXT_BLANKING_CNT       = 0x53,
	IOV_AIRIQ_P1C_BLANKING_CNT       = 0x54,
	IOV_AIRIQ_TOTAL_CAPTURE_CNT      = 0x55,
	IOV_AIRIQ_RESET_BLANKING_CNT     = 0x56,
#ifdef WLOFFLD
	/* Air-IQ Offload */
	IOV_AIRIQ_OFFLOAD                = 0x60,
	IOV_AIRIQ_OFFLOAD_CMD            = 0x61,
#endif
#if defined(BCMDBG) || defined(WLTEST)
	/* Debug */
	IOV_AIRIQ_TXTONE                 = 0x80,
	IOV_AIRIQ_3PLUS1                 = 0x81,
#endif /* BCMDBG || WLTEST */
	IOV_AIRIQ_3P1_ACTIVE             = 0x82,
#ifdef AIRIQ_UNITTEST
	IOV_AIRIQ_MSGBUNDLE_TEST         = 0xc0
#endif /* AIRIQ_UNITTEST */
};

const bcm_iovar_t airiq_iovars[] = {
	{ "airiq_scanning",
	IOV_AIRIQ_SCANNING, (0), (0), IOVT_UINT16, 0
	},
	{ "airiq_scan",
	IOV_AIRIQ_SCAN,	(0), (0), IOVT_BUFFER, sizeof(airiq_config_t)
	},
	{ "airiq_home_scan",
	IOV_AIRIQ_HOME_SCAN, (0), (0), IOVT_UINT32, 0
	},
	{ "airiq_scan_abort",
	IOV_AIRIQ_SCAN_ABORT, (0), (0), IOVT_UINT16, 0
	},
	{ "airiq_gain_table_24ghz",
	IOV_AIRIQ_GAIN_TABLE_24GHZ,	(0), (0), IOVT_BUFFER, sizeof(airiq_gain_table_t)
	},
	{ "airiq_gain_table_5ghz",
	IOV_AIRIQ_GAIN_TABLE_5GHZ, (0), (0), IOVT_BUFFER, sizeof(airiq_gain_table_t)
	},
	{ "airiq_gain_table_6ghz",
	IOV_AIRIQ_GAIN_TABLE_6GHZ, (0), (0), IOVT_BUFFER, sizeof(airiq_gain_table_t)
	},
	{ "airiq_gain",
	IOV_AIRIQ_GAIN,	(0), (0), IOVT_BUFFER, sizeof(airiq_gain_t)
	},
	{ "airiq_scan_cpu",
	IOV_AIRIQ_SCAN_CPU,	(0), (0), IOVT_INT32, 0
	},
	{ "airiq_measure_cpu",
	IOV_AIRIQ_MEASURE_CPU, (0), (0), IOVT_UINT32, 0
	},
	{ "airiq_ffts_cap_limit",
	IOV_AIRIQ_FFTS_CAP_LIMIT, (0), (0), IOVT_UINT32, 0
	},
	{ "airiq_scan_scale",
	IOV_AIRIQ_SCAN_SCALE, (0), (0), IOVT_UINT32, 0
	},
	{ "airiq_sirq_thr",
	IOV_AIRIQ_SIRQ_THR,	(0), (0), IOVT_UINT32, 0
	},
	{ "airiq_idle_thr",
	IOV_AIRIQ_IDLE_THR,	(0), (0), IOVT_UINT32, 0
	},
	{ "airiq_cts2self",
	IOV_AIRIQ_CTS2SELF,	(0), (0), IOVT_UINT32, 0
	},
	{ "airiq_scanmute",
	IOV_AIRIQ_SCANMUTE,	(0), (0), IOVT_UINT32, 0
	},
	{ "airiq_core",
	IOV_AIRIQ_CORE,	(0), (0), IOVT_UINT32, 0
	},
	{ "airiq_scan_params",
	IOV_AIRIQ_SCAN_PARAMS, (0), (0), IOVT_BUFFER, sizeof(airiq_scan_params_t)
	},
	{ "airiq_vasip4x4",
	IOV_AIRIQ_VASIP4X4,	(0), (0), IOVT_UINT32, 0
	},
	{ "airiq_sample_cap",
	IOV_AIRIQ_SAMPLE_CAP,	(0), (0), IOVT_UINT32, 0
	},
	{ "airiq_ext_blanking_cnt",
	IOV_AIRIQ_EXT_BLANKING_CNT,	(0), (0), IOVT_UINT32, 0
	},
	{ "airiq_p1c_blanking_cnt",
	IOV_AIRIQ_P1C_BLANKING_CNT,	(0), (0), IOVT_UINT32, 0
	},
	{ "airiq_total_capture_cnt",
	IOV_AIRIQ_TOTAL_CAPTURE_CNT,	(0), (0), IOVT_UINT32, 0
	},
	{ "airiq_reset_blanking_cnt",
	IOV_AIRIQ_RESET_BLANKING_CNT,	(0), (0), IOVT_UINT32, 0
	},

#ifdef WLOFFLD
	{ "airiq_offload",
	IOV_AIRIQ_OFFLOAD, (0), (0), IOVT_UINT32, 0
	},
	{ "airiq_ol_cmd",
	IOV_AIRIQ_OFFLOAD_CMD, (0), (0), IOVT_BUFFER, 0
	},
#endif /* WLOFFLD */
#ifdef BCMDBG
#ifdef WLOFFLD
	{ "airiq_olt_len",
	IOV_AIRIQ_OFFLOAD_TPUT_LEN,	(0), (0), IOVT_UINT32, 0
	},
	{ "airiq_olt_cnt",
	IOV_AIRIQ_OFFLOAD_TPUT_CNT,	(0), (0), IOVT_UINT32, 0
	},
	{ "airiq_ol_test",
	IOV_AIRIQ_OFFLOAD_TPUT_TEST, (0), (0), IOVT_UINT32, 0
	},
#endif /* WLOFFLD */
#endif /* BCMDBG */
	{ "airiq_mangain",
	IOV_AIRIQ_MANGAIN, (0), (0), IOVT_UINT32, 0
	},
#if defined(BCMDBG) || defined(WLTEST)
	{ "airiq_txtone",
	IOV_AIRIQ_TXTONE, (0), (0), IOVT_INT32, 0
	},
	{ "airiq_3plus1",
	IOV_AIRIQ_3PLUS1, (0), (0), IOVT_UINT32, 0
	},
#endif /* BCMDBG || WLTEST */
	{ "airiq_3p1_active",
	IOV_AIRIQ_3P1_ACTIVE, (0), (0), IOVT_UINT32, 0
	},
#ifdef AIRIQ_UNITTEST
	{ "airiq_msgbundle_ut",
	IOV_AIRIQ_MSGBUNDLE_TEST, (0), (0), IOVT_UINT32, 0 },
#endif /* AIRIQ_UNITTEST */
	{ NULL, 0, 0, 0, 0, 0 }
};

/* Handling AIRIQ related iovars */
int
airiq_doiovar(void *hdl, uint32 actionid, void *p, uint plen,
	void *arg, uint alen, uint vsize, struct wlc_if *wlcif)
{
	airiq_info_t *airiqh = (airiq_info_t*)hdl;
	int err = 0;
	int32 int_val = 0;

	uint32 *ret_int_ptr = (uint32*)arg;
	phy_info_t *pi;

	if (!airiqh) {
		WL_ERROR(("%s: null airiq handle\n", __FUNCTION__));
		return BCME_ERROR;
	}
	if (!airiqh->wlc) {
		WL_ERROR(("%s: null wlc\n", __FUNCTION__));
		return BCME_ERROR;
	}
	if (!airiqh->wlc->band) {
		WL_ERROR(("wl%d: %s: null band\n",
			WLCWLUNIT(airiqh->wlc), __FUNCTION__));
		return BCME_ERROR;
	}
	if (!WLC_PI(airiqh->wlc)) {
		WL_ERROR(("wl%d: %s: null hwpi\n",
			WLCWLUNIT(airiqh->wlc), __FUNCTION__));
		return BCME_ERROR;
	}
#ifdef DONGLEBUILD
	if (plen >= MAXPKTDATABUFSZ) {
		WL_ERROR(("wl%d: %s: iovar attachment too large\n",
			WLCWLUNIT(airiqh->wlc), __FUNCTION__));
		return BCME_BUFTOOLONG;
	}
#endif
	pi = WLC_PI(airiqh->wlc);

	if (plen >= (int)sizeof(int_val)) {
		bcopy(p, &int_val, sizeof(int_val));
	}

	switch (actionid) {
	case IOV_GVAL(IOV_AIRIQ_SCANNING):
		WL_AIRIQ(("wl%d: %s: airiq scanning query: %d\n",
			WLCWLUNIT(airiqh->wlc),  __FUNCTION__, airiqh->scan_enable));
		*ret_int_ptr = airiqh->scan_enable;
		break;
	case IOV_GVAL(IOV_AIRIQ_GAIN_TABLE_24GHZ):
	{
		airiq_gain_table_t *gt = (airiq_gain_table_t*)arg;
		memcpy(gt, &airiqh->gaintbl_24ghz, sizeof(airiq_gain_table_t));
		break;
	}
	case IOV_GVAL(IOV_AIRIQ_GAIN_TABLE_5GHZ):
	{
		airiq_gain_table_t *gt = (airiq_gain_table_t*)arg;
		memcpy(gt, &airiqh->gaintbl_5ghz, sizeof(airiq_gain_table_t));
		break;
	}
	case IOV_GVAL(IOV_AIRIQ_GAIN_TABLE_6GHZ):
	{
		airiq_gain_table_t *gt = (airiq_gain_table_t*)arg;
		memcpy(gt, &airiqh->gaintbl_6ghz, sizeof(airiq_gain_table_t));
		break;
	}
	case IOV_GVAL(IOV_AIRIQ_GAIN):
	{
		airiq_gain_t *g = (airiq_gain_t*)arg;
		err = airiq_get_gain(airiqh, pi, g);
		break;
	}
	case IOV_SVAL(IOV_AIRIQ_GAIN):
	{
		// if offload enabled, gain control is performed by
		// offload engine.
#ifdef WLOFFLD
		if (WLOFFLD_AIRIQ_ENAB(airiqh->wlc->pub)) {
			WL_AIRIQ(("wl%d: airiq_gain: ignoring iovar gain control from applicaton\n",
				WLCWLUNIT(airiqh->wlc)));

		} else
#endif /* WLOFFLD */
		{
			airiq_gain_t *g = (airiq_gain_t*)arg;
			err = airiq_set_gain(airiqh, g);
		}
		break;
	}
	case IOV_GVAL(IOV_AIRIQ_SCAN):
		err = airiq_get_scan_config(airiqh, (airiq_config_t*)arg, alen);
		break;
	case IOV_SVAL(IOV_AIRIQ_SCAN):
	{
		airiq_config_t *sc = (airiq_config_t*)arg;
		WL_AIRIQ(("wl%d: %s: scan.\n", WLCWLUNIT(airiqh->wlc), __FUNCTION__));

		if (sc->start) {
			/* Only a single sweep through the channel list is supported. */
			if (sc->sweep_cnt != 1) {
				WL_AIRIQ(("wl%d: %s: unsupported sweep_cnt %d, only 1 is "
					"supported\n",
					WLCWLUNIT(airiqh->wlc), __FUNCTION__, sc->sweep_cnt));
				return BCME_UNSUPPORTED;
			}
			if (SCAN_IN_PROGRESS(airiqh->wlc->scan)) {
				WL_AIRIQ(("wl%d: %s: Cannot start scan: WL scan in progress\n",
					WLCWLUNIT(airiqh->wlc), __FUNCTION__));
				err = BCME_BUSY;
#if defined(WLDFS) && defined(BGDFS)
			} else if (wlc_dfs_scan_in_progress(airiqh->wlc->dfs)) {
				WL_AIRIQ(("wl%d: %s: Cannot start scan: DFS scan in progress\n",
					WLCWLUNIT(airiqh->wlc), __FUNCTION__));
				err = BCME_BUSY;
			} else if (wlc_dfs_cac_in_progress(airiqh->wlc->dfs)) {
				WL_AIRIQ(("wl%d: %s: Cannot start scan: DFS in CAC state\n",
					WLCWLUNIT(airiqh->wlc), __FUNCTION__));
				err = BCME_BUSY;
#endif /* WLDFS && BGDFS */
			} else {

				err = airiq_update_scan_config(airiqh, sc);

				if (err != BCME_OK) {
					break;
				}
				if (!chanspec_list_valid(airiqh, sc)) {
					return BCME_UNSUPPORTED;
				}
				// now start the scan.
				err = wlc_airiq_start_scan(airiqh, sc->sweep_cnt, 0);
			}
		}
		break;
	}
	case IOV_SVAL(IOV_AIRIQ_HOME_SCAN):
	{
		WL_AIRIQ(("wl%d: %s: scan.\n", WLCWLUNIT(airiqh->wlc), __FUNCTION__));

		if (wlc_dfs_cac_in_progress(airiqh->wlc->dfs)) {
			WL_AIRIQ(("wl%d: %s: Cannot start home scan: DFS in CAC state\n",
				WLCWLUNIT(airiqh->wlc), __FUNCTION__));
			err = BCME_BUSY;
			break;
		}

		// now start the scan.
		airiqh->scan.capture_count[0] = (uint32)int_val;
		airiqh->scan.dwell_interval_ms[0] = (uint32)int_val / 10;
		airiqh->scan.capture_interval_us[0] = 100;
		airiqh->scan.chanspec_list[0] = airiqh->wlc->home_chanspec;
		airiqh->scan.channel_cnt = 1;
		airiqh->scan.channel_idx = 0;
		err = wlc_airiq_start_scan(airiqh, 1, (uint32)int_val);

		break;
	}
	case IOV_SVAL(IOV_AIRIQ_SCAN_ABORT):
		WL_AIRIQ(("wl%d: %s: scan abort.\n", WLCWLUNIT(airiqh->wlc), __FUNCTION__));
		/* Decode scan settings into args list */
		err = wlc_airiq_scan_abort(airiqh, TRUE);
		break;
	case IOV_GVAL(IOV_AIRIQ_SCAN_CPU):
		*ret_int_ptr = airiqh->scan_cpu;
		err = 0;
		break;
	case IOV_SVAL(IOV_AIRIQ_SCAN_CPU):
		if ((int)int_val < 2) {
			airiqh->scan_cpu = (int)int_val;
			err = 0;
		} else {
			err = BCME_BADARG;
		}
		break;
	case IOV_SVAL(IOV_AIRIQ_MEASURE_CPU):
		airiqh->measure_cpu = (uint32)int_val;
		break;
	case IOV_GVAL(IOV_AIRIQ_MEASURE_CPU):
		*ret_int_ptr = airiqh->measure_cpu;
		break;
	case IOV_SVAL(IOV_AIRIQ_FFTS_CAP_LIMIT):
		airiqh->ffts_cap_limit = (uint32)int_val;
		break;
	case IOV_GVAL(IOV_AIRIQ_FFTS_CAP_LIMIT):
		*ret_int_ptr = airiqh->ffts_cap_limit;
		break;
	case IOV_SVAL(IOV_AIRIQ_SCAN_SCALE):
		airiqh->scan_scale = (uint32)int_val;
		break;
	case IOV_GVAL(IOV_AIRIQ_SCAN_SCALE):
		*ret_int_ptr = airiqh->scan_scale;
		break;
	case IOV_SVAL(IOV_AIRIQ_SIRQ_THR):
		airiqh->sirq_thr = (uint32)int_val;
		break;
	case IOV_GVAL(IOV_AIRIQ_SIRQ_THR):
		*ret_int_ptr = airiqh->sirq_thr;
		break;
	case IOV_SVAL(IOV_AIRIQ_IDLE_THR):
		airiqh->idle_thr = (uint32)int_val;
		break;
	case IOV_GVAL(IOV_AIRIQ_IDLE_THR):
		*ret_int_ptr = airiqh->idle_thr;
		break;
	case IOV_SVAL(IOV_AIRIQ_CTS2SELF):
		airiqh->cts2self = (uint32)int_val;
		break;
	case IOV_GVAL(IOV_AIRIQ_CTS2SELF):
		*ret_int_ptr = airiqh->cts2self;
		break;
	case IOV_SVAL(IOV_AIRIQ_SCANMUTE):
		airiqh->scanmute = (uint32)int_val;
		break;
	case IOV_GVAL(IOV_AIRIQ_SCANMUTE):
		*ret_int_ptr = airiqh->scanmute;
		break;
	case IOV_SVAL(IOV_AIRIQ_VASIP4X4):
		airiqh->vasip_4x4mode = (uint32)int_val;
		break;
	case IOV_SVAL(IOV_AIRIQ_SAMPLE_CAP):
		wlc_airiq_sample_cap(airiqh, (uint32)int_val);
		break;
	case IOV_GVAL(IOV_AIRIQ_VASIP4X4):
		*ret_int_ptr = airiqh->vasip_4x4mode;
		break;
	case IOV_GVAL(IOV_AIRIQ_EXT_BLANKING_CNT):
		*ret_int_ptr = airiqh->external_blanking_cnt;
		break;
	case IOV_GVAL(IOV_AIRIQ_P1C_BLANKING_CNT):
		*ret_int_ptr = airiqh->p1c_blanking_cnt;
		break;
	case IOV_GVAL(IOV_AIRIQ_TOTAL_CAPTURE_CNT):
		*ret_int_ptr = airiqh->total_capture_cnt;
		break;
	case IOV_SVAL(IOV_AIRIQ_RESET_BLANKING_CNT):
		wlc_airiq_reset_blanking_cnts(airiqh);
		break;
	/* mangain(manual gain) has two modes
	 * 1) bit 31 == 0
	 *    mangain contain the actual gaincode bit map to be use to configure phyregs
	 * 2) bit 31 == 1
	 * - disable AirIQ gain override and lowest 16 bit can be set to any custom value to be
	 *   inserted in FFT header from ucode
	 */
	case IOV_SVAL(IOV_AIRIQ_MANGAIN):
		airiqh->mangain = (uint32)int_val;
		break;
	case IOV_GVAL(IOV_AIRIQ_MANGAIN):
		*ret_int_ptr = airiqh->mangain;
		break;
	case IOV_SVAL(IOV_AIRIQ_CORE):
		if ((uint32)int_val < PHY_CORE_MAX) {
			airiqh->core = (uint32)int_val;
		} else {
			err = BCME_UNSUPPORTED;
		}
		break;
	case IOV_GVAL(IOV_AIRIQ_CORE):
		*ret_int_ptr = airiqh->core;
		break;
	case IOV_SVAL(IOV_AIRIQ_SCAN_PARAMS):
	{
		airiq_scan_params_t *params = (airiq_scan_params_t*)arg;

		/* Validate sample size: 0-3 */
		if (!AIRIQ_SAMPSIZE_VALID(params->airiq_sampSize)) {
			WL_ERROR(("wl%d: %s: Invalid airiq_sampSize %d (max %d)\n",
				WLCWLUNIT(airiqh->wlc), __FUNCTION__, params->airiq_sampSize,
				AIRIQ_SAMPSIZE_16BIT));
			err = BCME_RANGE;
			break;
		}

		/* Validate block size: 0-3 */
		if (!AIRIQ_BLKSIZE_VALID(params->airiq_blkSize)) {
			WL_ERROR(("wl%d: %s: Invalid airiq_blkSize %d (max %d)\n",
				WLCWLUNIT(airiqh->wlc), __FUNCTION__, params->airiq_blkSize,
				AIRIQ_SAMPS_PER_BLK_1024));
			err = BCME_RANGE;
			break;
		}

		/* Validate block number: 1-1024 */
		if (!AIRIQ_BLKNUM_VALID(params->airiq_blkNum)) {
			WL_ERROR(("wl%d: %s: Invalid airiq_blkNum %d (range %d-%d)\n",
				WLCWLUNIT(airiqh->wlc), __FUNCTION__, params->airiq_blkNum,
				AIRIQ_BLKNUM_MIN, AIRIQ_BLKNUM_MAX));
			err = BCME_RANGE;
			break;
		}

		/* Fail if a single capture with these params can't fit in the capture buffer */
		err = wlc_airiq_cap_check(airiqh, params->airiq_sampSize, params->airiq_blkSize,
			params->airiq_blkNum);
		if (err != BCME_OK) {
			break;
		}

		airiqh->airiq_sampSize = params->airiq_sampSize;
		airiqh->airiq_blkSize = params->airiq_blkSize;
		airiqh->airiq_blkNum = params->airiq_blkNum;

		WL_AIRIQ(("wl%d: %s: Set scan params: sampSize=%d blkSize=%d blkNum=%d\n",
			WLCWLUNIT(airiqh->wlc), __FUNCTION__,
			airiqh->airiq_sampSize, airiqh->airiq_blkSize, airiqh->airiq_blkNum));
		break;
	}
	case IOV_GVAL(IOV_AIRIQ_SCAN_PARAMS):
	{
		airiq_scan_params_t *params = (airiq_scan_params_t*)arg;
		params->airiq_sampSize = airiqh->airiq_sampSize;
		params->airiq_blkSize = airiqh->airiq_blkSize;
		params->airiq_blkNum = airiqh->airiq_blkNum;
		break;
	}
#ifdef WLOFFLD
	case IOV_SVAL(IOV_AIRIQ_OFFLOAD_CMD):
	{
		airiq_ol_cmd_t *olcmd = (airiq_ol_cmd_t*)arg;

		if (!WLOFFLD_AIRIQ_ENAB(airiqh->wlc->pub)) {
			WL_ERROR(("wl%d: Set IOV_AIRIQ_OFFLOAD_CMD disabled: 0x%x length=%d\n",
				WLCWLUNIT(airiqh->wlc), olcmd->command, olcmd->size));
			return BCME_UNSUPPORTED;
		}

		if (airiqh->pending_olcmd.command_status != AIRIQ_OL_CMD_IDLE) {
			WL_ERROR(("wl%d: Air-IQ offload cmd: squashing "
				"ongoing cmd w/ status = %d.\n", WLCWLUNIT(airiqh->wlc),
				airiqh->pending_olcmd.command_status));
		}

		if (airiqh->olcmd_buffer) {
			MFREE(airiqh->wlc->osh, airiqh->olcmd_buffer, airiqh->olcmd_buffer_size);
			airiqh->olcmd_buffer = NULL;
			airiqh->olcmd_buffer_size = 0;
		}

		WL_AIRIQ(("wl%d: Sending Air-IQ offload command: 0x%x length=%d\n",
			WLCWLUNIT(airiqh->wlc), olcmd->command, olcmd->size));

		err = wlc_airiq_ol_cmd(airiqh->wlc, olcmd);
		if (err == BCME_OK) {
			airiqh->pending_olcmd.command_status = AIRIQ_OL_CMD_PENDING;
		} else {
			airiqh->pending_olcmd.command_status = AIRIQ_OL_CMD_ABORT;
		}
		break;
	}
	case IOV_GVAL(IOV_AIRIQ_OFFLOAD_CMD):
	{

		airiq_ol_cmd_t *olcmd = (airiq_ol_cmd_t*)arg;

		olcmd->command_status = airiqh->pending_olcmd.command_status;

		WL_AIRIQ(("wl%d: Air-IQ Get OLCMD status=%d alen=%d size=%d bufsz=%d\n",
			WLCWLUNIT(airiqh->wlc), olcmd->command_status, alen,
			airiqh->pending_olcmd.size, airiqh->olcmd_buffer_size));

		if (!WLOFFLD_AIRIQ_ENAB(airiqh->wlc->pub)) {
			WL_ERROR(("wl%d: Get OLCMD (disabled) 0x%x length=%d\n",
				WLCWLUNIT(airiqh->wlc), olcmd->command, olcmd->size));
			return BCME_UNSUPPORTED;
		}

		if (airiqh->pending_olcmd.command_status != AIRIQ_OL_CMD_COMPLETE) {
			break;
		}

		memcpy(olcmd, &airiqh->pending_olcmd, sizeof(airiq_ol_cmd_t));

		if (airiqh->olcmd_buffer_size > 0) {
			if (alen >= sizeof(airiq_ol_cmd_t) + airiqh->olcmd_buffer_size) {
				memcpy(olcmd + 1, airiqh->olcmd_buffer, airiqh->olcmd_buffer_size);
			} else {
				WL_ERROR(("wl%d: Air-IQ OLCMD (short): "
					"alen=%d olcmdsz=%d bufsz=%d\n",
					WLCWLUNIT(airiqh->wlc), alen, (int)sizeof(airiq_ol_cmd_t),
					airiqh->olcmd_buffer_size));
				err = BCME_BUFTOOSHORT;
			}

			if (airiqh->olcmd_buffer) {
				MFREE(airiqh->wlc->osh, airiqh->olcmd_buffer,
				    airiqh->olcmd_buffer_size);
				airiqh->olcmd_buffer = NULL;
				airiqh->olcmd_buffer_size = 0;
			}
		}

		airiqh->pending_olcmd.command_status = AIRIQ_OL_CMD_IDLE;
		break;
	}
	case IOV_GVAL(IOV_AIRIQ_OFFLOAD):
		/* TODO: query A7 fw? */
		*ret_int_ptr = WLOFFLD_AIRIQ_ENAB(airiqh->wlc->pub);
		break;
#endif /* WLOFFLD */
#ifdef BCMDBG
#ifdef WLOFFLD
	case IOV_SVAL(IOV_AIRIQ_OFFLOAD_TPUT_LEN):
		airiqh->offload_tput_len = (uint32)int_val;
		break;
	case IOV_GVAL(IOV_AIRIQ_OFFLOAD_TPUT_LEN):
		*ret_int_ptr = airiqh->offload_tput_len;
		break;
	case IOV_SVAL(IOV_AIRIQ_OFFLOAD_TPUT_CNT):
		airiqh->offload_tput_cnt = (uint32)int_val;
		break;
	case IOV_GVAL(IOV_AIRIQ_OFFLOAD_TPUT_CNT):
		*ret_int_ptr = airiqh->offload_tput_cnt;
		break;
	case IOV_SVAL(IOV_AIRIQ_OFFLOAD_TPUT_TEST):
	{
		/* reset time and byte counters */
		airiqh->offload_tput_bytes = 0;
		airiqh->offload_tput_start_tsf = wlc_bmac_get_tsf(airiqh->wlc->hw);

		err = wlc_airiq_ol_tput_test(airiqh->wlc, airiqh->offload_tput_len,
			airiqh->offload_tput_cnt);
	}
	break;
#endif /* WLOFFLD */
#endif /* BCMDBG */
#if defined(BCMDBG) || defined(WLTEST)
	case IOV_SVAL(IOV_AIRIQ_TXTONE):
	{
		if (int_val == 0) {
			wlc_phy_stopplayback_acphy(pi, STOPPLAYBACK_W_CCA_RESET);
		} else {
			phy_iq_est_t loopback_rx_iq[PHY_CORE_MAX];
			int32 freq_khz = int_val / 2;
			WL_AIRIQ(("wl%d: Turned on TX tone at %d kHz offset\n",
				WLCWLUNIT(airiqh->wlc), int_val));

			wlc_phy_tx_tone_acphy(pi, freq_khz, ACPHY_RXCAL_TONEAMP, 0, FALSE);

			wlc_phy_rx_iq_est_acphy(pi, loopback_rx_iq, 0x3000, 32, 0, TRUE);
		}
		break;
	}
	case IOV_GVAL(IOV_AIRIQ_3PLUS1):
		if (airiqh->phy_mode != PHYMODE_3x3_1x1) {
			*ret_int_ptr = -1;
		} else {
			int32 radio_chanspec_sc;
			phy_ac_chanmgr_get_val_sc_chspec(PHY_AC_CHANMGR(pi), &radio_chanspec_sc);
			*ret_int_ptr = radio_chanspec_sc;
		}
		break;
	case IOV_SVAL(IOV_AIRIQ_3PLUS1):
	{
		wlc_airiq_scan_set_chanspec_3p1(airiqh, pi, pi->radio_chanspec, int_val);

		break;
	}
#endif /* BCMDBG */
	case IOV_GVAL(IOV_AIRIQ_3P1_ACTIVE):
		*ret_int_ptr = (uint32)(airiqh->upgrade_pending ? 1 : 0);
		break;
#ifdef AIRIQ_UNITTEST
	case IOV_SVAL(IOV_AIRIQ_MSGBUNDLE_TEST):
	{
		uint32 msgsz = (uint32) int_val;
		uint32 k;
		airiq_fftdata_header_t *hdr;
		uint8 *msgdata;

		if (msgsz > 0 && msgsz < VASIP_FFT_SIZE) {
			WL_PRINT(("wl%d: sending %d...\n", WLCWLUNIT(airiqh->wlc), msgsz));

			hdr = (airiq_fftdata_header_t *)wlc_airiq_msg_get_buffer(airiqh, msgsz);
			if (! hdr) {
				err = BCME_NOMEM;
			} else {
				hdr->timestamp = 0x12345678;
				hdr->seqno = airiqh->ut_seqno++;
				hdr->flags = 0;
				hdr->message_type = MESSAGE_TYPE_FFTCPX_VASIP;
				hdr->corerev = airiqh->wlc->pub->corerev;
				hdr->unit = airiqh->wlc->pub->unit;
				hdr->size_bytes = msgsz + sizeof(airiq_fftdata_header_t);
				hdr->fc_mhz = 2442; /* invalid but ok for unit test */
				hdr->chanspec = airiqh->wlc->chanspec;
				hdr->gaincode = 75;
				hdr->fc_3x3_mhz = 5180; /* invalid but ok for unit test */
				if (msgsz < 257) {
					hdr->bins = 64;
					hdr->data_bytes = 256;
				} else if (msgsz < 513) {
					hdr->bins = 128;
					hdr->data_bytes = 512;
				} else if (msgsz < 1025) {
					hdr->bins = 256;
					hdr->data_bytes = 1024;
				} else {
					hdr->bins = 512;
					hdr->data_bytes = 2048;
				}
				msgdata = (uint8 *)&hdr[1]; /* just after the header */
				for (k = 0; k < msgsz; k++) {
					msgdata[k] = k;
				}

				wlc_airiq_msg_sendup(airiqh, hdr->size_bytes, FALSE);
			}
		} else {
			err = BCME_BADARG;
		}

		break;
	}
	case IOV_GVAL(IOV_AIRIQ_MSGBUNDLE_TEST):
	{
		airiq_message_header_t *msg;
		uint8 *hdr;

		int k;

		WL_PRINT(("wl%d: Air-IQ MSG: %d msgs queued/total %d/%d (%d free)\n",
			WLCWLUNIT(airiqh->wlc), airiqh->bundle_msg_cnt, airiqh->bundle_size,
			airiqh->bundle_capacity, airiqh->bundle_capacity - airiqh->bundle_size));
		WL_PRINT(("wl%d: fft_buffer=%p write_ptr=%p (delta=%d) capacity=%d\n",
			WLCWLUNIT(airiqh->wlc), airiqh->fft_buffer, airiqh->bundle_write_ptr,
			airiqh->bundle_write_ptr - airiqh->fft_buffer, airiqh->bundle_capacity));

		msg = (airiq_message_header_t *)airiqh->fft_buffer;

		WL_PRINT(("wl%d: HDR: type=%d size=%d corerev=%d unit=%d\n", WLCWLUNIT(airiqh->wlc),
			msg->message_type, msg->size_bytes, msg->corerev, msg->unit));
		hdr = (uint8 *)airiqh->fft_buffer + sizeof(airiq_message_header_t);
		for (k = 0; k < airiqh->bundle_msg_cnt; k++) {
			msg = (airiq_message_header_t *)hdr;
			WL_PRINT(("wl%d: Submessage[%d]: type=%d size=%d corerev=%d unit=%d\n",
				WLCWLUNIT(airiqh->wlc), k, msg->message_type, msg->size_bytes,
				msg->corerev, msg->unit));
			hdr += msg->size_bytes;
		}
		break;
	}
#endif /* AIRIQ_UNITTEST */
	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	return err;
}
