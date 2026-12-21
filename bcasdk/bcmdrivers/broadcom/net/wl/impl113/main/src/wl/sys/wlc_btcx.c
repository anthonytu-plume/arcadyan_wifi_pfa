/*
 * BT Coex module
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
 * $Id: wlc_btcx.c 880957 2026-10-21 19:53:14Z $
 */

#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcm_math.h>
#include <bcmutils.h>
#include <siutils.h>
#include <sbchipc.h>
#include <sbgci.h>
#include <bcmendian.h>
#include <802.11.h>
#include <wlioctl.h>
#include <bcmwpa.h>
#include <bcmwifi_channels.h>
#include <bcmdevs.h>
#include <d11.h>
#include <wlc_rate.h>
#include <wlc_pub.h>
#include <wlc_key.h>
#include <wlc_channel.h>
#include <wlc_bsscfg.h>
#include <wlc.h>
#include <wlc_scb.h>
#include <wlc_btcx.h>
#include <wlc_scan.h>
#include <wlc_assoc.h>
#include <wlc_bmac.h>
#include <wlc_ap.h>
#include <wlc_stf.h>
#include <wlc_ampdu.h>
#include <wlc_ampdu_rx.h>
#include <wlc_ampdu_cmn.h>
#include <wlc_hw_priv.h>

#ifdef BCMLTECOEX
#include <wlc_ltecx.h>
#endif /* BCMLTECOEX */
#include <wlc_ie_mgmt.h>
#include <wlc_ie_mgmt_ft.h>
#include <wlc_ie_mgmt_vs.h>
#include <wlc_rspec.h>
#include <wlc_lq.h>
#include <wlc_dump.h>
#include <wlc_iocv.h>

#include <wlc_event_utils.h>
#include <phy_btcx_api.h>
#include <phy_utils_api.h>
#ifdef WL11AX
#include <wlc_he.h>
#endif
#include <wlc_rm.h>

/* Defines */
#define BTC_BTRSSI_THRESH	-70 /* btrssi thresh for implibit mode switch */
/* actual btrssi = -1 * (btrssi_from_ucode * btrssi_step + btrssi_offset) */
#define BTC_BTRSSI_STEP		5
#define BTC_BTRSSI_OFFSET	10
#define BTC_BTRSSI_INVALID	0   /* invalid btrssi */
#define BTC_BTRSSI_MAX_SAMP	16  /* max number of btrssi samples for moving avg. */
#define BTC_BTRSSI_MIN_SAMP	4   /* min number of btrssi samples for moving avg. */

#define BTC_SISOACK_CORES_MASK	0x00FF
#define BTC_SISOACK_TXPWR_MASK	0xFF00

#ifndef MSECS_PER_SEC
#define MSECS_PER_SEC 1000
#endif /* MSECS_PER_SEC */

#define BLE_DEBOUNCE_ON_SECS	3
#define BLE_DEBOUNCE_OFF_SECS	20
#define A2DP_DEBOUNCE_ON_SECS	1
#define A2DP_DEBOUNCE_OFF_SECS	10

#define BT_AMPDU_THRESH		21000	/* if BT period < this threshold, turn off ampdu */
/* RX aggregation size (high/low) is decided based on this threshold */
#define BT_AMPDU_RESIZE_THRESH	7500

#define BTC_BLE_GRANTS_DISABLE	0

/* ENUMs */
enum {
	IOV_BTC_MODE,		/* BT Coexistence mode */
	IOV_BTC_WIRE,		/* BTC number of wires */
	IOV_BTC_FLAGS,		/* BT Coex ucode flags */
	IOV_BTC_PARAMS,		/* BT Coex shared memory parameters */
	IOV_COEX_DEBUG_GPIO_ENABLE,
	IOV_BTC_SISO_ACK,	/* Specify SISO ACK antenna, disabled when 0 */
	IOV_BTC_RXGAIN_THRESH,	/* Specify restage rxgain thresholds */
	IOV_BTC_RXGAIN_FORCE,	/* Force for BTC restage rxgain */
	IOV_BTC_RXGAIN_LEVEL,	/* Set the BTC restage rxgain level */
	IOV_BTC_STATUS,		/* bitmap of current bt-coex state */
	IOV_BTC_SELECT_PROFILE,
	IOV_BTC_DYAGG,		/* force on/off dynamic tx aggregation */
	IOV_BTC_BTRSSI_AVG,	/* average btrssi (clear btrssi history when 0) */
	IOV_BTC_BLE_GRANTS,	/* en/dis long duration BLE Scan grants */
	IOV_BTC_TASK,		/* BT Coexistence task: eSCO, BLE Scan, etc. */
	IOV_BTC_BT_GPIO,	/* 3-wire BT Coex BT request GPIO num */
	IOV_BTC_STAT_GPIO,	/* 3-wire BT Coex BT status GPIO num */
	IOV_BTC_WLAN_GPIO,	/* 3-wire BT Coex WLAN active/TX_CONF GPIO num */
	IOV_LAST
};

enum {
	BTCX_STATUS_BTC_ENABLE_SHIFT =	0,	/* btc is enabled */
	BTCX_STATUS_ACT_PROT_SHIFT =	1,	/* active protection */
	BTCX_STATUS_SLNA_SHIFT =	2,	/* sim rx with shared fem */
	BTCX_STATUS_SISO_ACK_SHIFT =	3,	/* siso ack */
	BTCX_STATUS_AVAILABLE_1 =	4,
	BTCX_STATUS_PS_PROT_SHIFT =	5,	/* PS mode is allowed for protection */
	BTCX_STATUS_AVAILABLE_2 =	6,
	BTCX_STATUS_DYN_AGG_SHIFT =	7,	/* dynamic aggregation is enabled */
	BTCX_STATUS_ANT_WLAN_SHIFT =	8,	/* prisel always to WL */
	BTCX_STATUS_AVAILABLE3 =	9,
	BTCX_STATUS_DEFANT_SHIFT =	10,	/* default shared antenna position */
	BTCX_STATUS_DESENSE_STATE =	11, /* Current state of Desense */
	BTCX_STATUS_CHAIN_PWR_STATE =	12	/* TX power chain state */
};

/*
 * Various Aggregation states that BTCOEX can request,
 * saved as a variable for improved visibility.
 */
enum {
	BTC_AGGOFF = 0,
	BTC_CLAMPTXAGG_RXAGGOFFEXCEPT_UNSUPP = 1,
	BTC_DYAGG = 2,
	BTC_AGGON = 3,
	BTC_LIMAGG = 4
};

/* Constants */
const bcm_iovar_t btc_iovars[] = {
	{"btc_mode", IOV_BTC_MODE, (0), 0, IOVT_UINT32, 0},
	{"btc_flags", IOV_BTC_FLAGS,
		(IOVF_SET_UP | IOVF_GET_UP | 0), 0, IOVT_BUFFER, 0},
	{"btc_params", IOV_BTC_PARAMS, (0), 0, IOVT_BUFFER, 0},
	{"btc_siso_ack", IOV_BTC_SISO_ACK, 0, 0, IOVT_INT16, 0},
	{"btc_rxgain_thresh", IOV_BTC_RXGAIN_THRESH, 0, 0, IOVT_UINT32, 0},
	{"btc_rxgain_force", IOV_BTC_RXGAIN_FORCE, 0, 0, IOVT_UINT32, 0},
	{"btc_rxgain_level", IOV_BTC_RXGAIN_LEVEL, 0, 0, IOVT_UINT32, 0},
	{"btc_status", IOV_BTC_STATUS, (IOVF_GET_UP), 0, IOVT_UINT32, 0},
#ifdef STA
#ifdef WLBTCPROF
	{"btc_select_profile", IOV_BTC_SELECT_PROFILE, 0, 0, IOVT_BUFFER, 0},
#endif
#endif /* STA */
	{"btc_dyagg", IOV_BTC_DYAGG, (0), 0, IOVT_INT8, 0},
	{"btc_btrssi_avg", IOV_BTC_BTRSSI_AVG, (0), 0, IOVT_INT8, 0},
	{"btc_ble_grants", IOV_BTC_BLE_GRANTS, (0), 0, IOVT_BOOL, 0},
	{"btc_task", IOV_BTC_TASK, 0, 0, IOVT_UINT16, 0},
	{"btc_bt_gpnum", IOV_BTC_BT_GPIO, (IOVF_SET_DOWN), 0, IOVT_UINT8, 0},
	{"btc_stat_gpnum", IOV_BTC_STAT_GPIO, (IOVF_SET_DOWN), 0, IOVT_UINT8, 0},
	{"btc_wlan_gpnum", IOV_BTC_WLAN_GPIO, (IOVF_SET_DOWN), 0, IOVT_UINT8, 0},
	{NULL, 0, 0, 0, 0, 0}
};

/* BT RSSI threshold for implict mode switching */
static const char BCMATTACHDATA(rstr_prot_btrssi_thresh)[] = "prot_btrssi_thresh";
/* siso ack setting for hybrid mode */
static const char BCMATTACHDATA(rstr_btc_siso_ack)[] = "btc_siso_ack";

/* structure definitions */
struct wlc_btc_debounce_info {
	uint8 on_timedelta;		/*
					 * #secs of continuous inputs
					 * of 1 to result in setting
					 * debounce to 1.
					 */
	uint8 off_timedelta;		/* #secs of continuous inputs
					 * of 0 to result in clearing
					 * debounce to 0.
					 */
	uint16 status_inprogress;	/* pre-debounced value */
	uint16 status_debounced;		/* Final debounced value */
	int status_timestamp;		/* Time since last consecutive
					 * value seen in current_status
					 */
};
typedef struct wlc_btc_debounce_info wlc_btc_debounce_info_t;

/* BTC stuff */
struct wlc_btc_info {
	wlc_info_t *wlc;
	uint32  bth_period;             /* bt coex period. read from shm. */
	bool    bth_active;             /* bt active session */
	uint8   host_requested_pm;      /* saved pm state specified by host */
	/* cached value for btc in high driver to avoid frequent RPC calls */
	int     mode;
	int     wire;
	int16   siso_ack;               /* txcoremask for siso ack (e.g., 1: use core 1 for ack) */
	int     restage_rxgain_level;
	int     restage_rxgain_force;
	int     restage_rxgain_active;
	uint8   restage_rxgain_on_rssi_thresh;  /* rssi threshold to turn on rxgain restaging */
	uint8   restage_rxgain_off_rssi_thresh; /* rssi threshold to turn off rxgain restaging */
	uint16	agg_off_bm;
	bool    siso_ack_ovr;           /* siso_ack set 0: automatically 1: by iovar */
	wlc_btc_prev_connect_t *btc_prev_connect; /* btc previous connection info */
	wlc_btc_select_profile_t *btc_profile; /* User selected profile for 2G and 5G params */
	int8	*btrssi_sample;        /* array of recent BT RSSI values */
	uint8   btrssi_maxsamp;          /* maximum number of btrssi samples to average */
	uint8   btrssi_minsamp;          /* minimum number of btrssi samples to average */
	int16	btrssi_sum;	/* bt rssi MA sum */
	uint8   btrssi_cnt;     /* number of btrssi samples */
	uint8	btrssi_idx;	/* index to bt_rssi sample array */
	int8	bt_rssi;	/* averaged bt rssi */
	uint16	bt_shm_addr;
	uint8	run_cnt;
	int8	prot_btrssi_thresh; /* used by implicit mode switching */
	int8    dyagg;                  /* dynamic tx agg (1: on, 0: off, -1: auto) */
	uint8	btrssi_hyst;		/* btrssi hysteresis */
	uint8	wlrssi_hyst;		/* wlrssi hysteresis */
	uint16	acl_last_ts;
	uint16	a2dp_last_ts;
	uint8	agg_state_req;	/* Keeps state of the requested Aggregation state
				 * requested by BTC
				 */
	wlc_btc_debounce_info_t *ble_debounce; /* Used to debounce shmem for ble activity. */
	wlc_btc_debounce_info_t *a2dp_debounce; /* Used to debounce shmem for last_a2dp activity. */
	int8	sco_threshold_set;
	uint8	rxagg_resized;			/* Flag to indicate rx agg size was resized */
	uint8	rxagg_size;				/* New Rx agg size when SCO is on */
	bool	ble_grants;		/* flag to indicate large BLE grants disabling */
	uint16	ble_hi_thres;		/* HI interval BLE grant threshold */
	int16	siso_ack_nvram;		/* siso_ack setting from nvram */
	uint8	btc_bt_gpio;		/* 3-wire coex, bt active GPIO num */
	uint8	btc_stat_gpio;		/* 3-wire coex, bt status GPIO num */
	uint8	btc_wlan_gpio;		/* 3-wire coex, wlan active/TX_CONF GPIO num */
	int     task;			/* BT task communicated to ucode: eSCO, BLE scan, etc. */
	uint8	coex_mode;		/* one of COEX_MODE_Xxx defs */
	bool	ulmu_disable;		/* UL OFDMA has been disabled */
};

/* Function prototypes */
static int wlc_btc_mode_set(wlc_info_t *wlc, int int_val);
static int wlc_btc_task_get(wlc_info_t *wlc);
static int wlc_btc_wire_set(wlc_info_t *wlc, int int_val);
static int wlc_btc_flags_idx_set(wlc_info_t *wlc, int int_val, int int_val2);
static int wlc_btc_flags_idx_get(wlc_info_t *wlc, int int_val);
static int16 wlc_btc_siso_ack_get(wlc_info_t *wlc);
static int wlc_btc_wlc_up(void *ctx);
static void wlc_btc_wlc_down(void *ctx);
static void wlc_btc_update_btrssi(wlc_btc_info_t *btc);
static void wlc_btc_reset_btrssi(wlc_btc_info_t *btc);

#if defined(STA) && defined(BTCX_PM0_IDLE_WAR)
static void wlc_btc_pm_adjust(wlc_info_t *wlc,  bool bt_active);
#endif
static int wlc_btc_doiovar(void *hdl, uint32 actionid,
	void *params, uint p_len, void *arg, uint len, uint val_size, struct wlc_if *wlcif);
static int wlc_dump_btcx(void *ctx, struct bcmstrbuf *b);
static int wlc_clr_btcxdump(void *ctx);
static uint32 wlc_btcx_get_btc_status(wlc_info_t *wlc);

#ifdef STA
static bool wlc_btcx_check_port_open(wlc_info_t *wlc);
#endif

static wlc_btc_debounce_info_t *btc_debounce_init(wlc_info_t *wlc, uint8 on_seconds,
	uint8 off_seconds);
static int wlc_btcx_rssi_for_ble_agg_decision(wlc_info_t *wlc);
static void wlc_btcx_evaluate_agg_state(wlc_btc_info_t *btc);
static uint16 wlc_btcx_debounce(wlc_btc_debounce_info_t *btc_debounce, uint16 curr);
static void wlc_btc_update_sco_params(wlc_info_t *wlc);

static void wlc_btcx_rx_ba_window_modify(wlc_info_t *wlc, bool *rx_agg);
static void wlc_btcx_rx_ba_window_reset(wlc_info_t *wlc);

/* This includes the auto generated ROM IOCTL/IOVAR patch handler C source file (if auto patching is
 * enabled). It must be included after the prototypes and declarations above (since the generated
 * source file may reference private constants, types, variables, and functions).
 */
#include <wlc_patch.h>

wlc_btc_info_t *
BCMATTACHFN(wlc_btc_attach)(wlc_info_t *wlc)
{
	wlc_btc_info_t *btc;
#ifdef WLBTCPROF
	wlc_btc_profile_t *select_profile;
#endif /* WLBTCPROF */
	wlc_hw_info_t *wlc_hw = wlc->hw;
	uint16 var;
	uint8 gpio_num;
	char *vars = wlc->pub->vars;

	if ((btc = (wlc_btc_info_t*)
		MALLOCZ(wlc->osh, sizeof(wlc_btc_info_t))) == NULL) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}
	btc->wlc = wlc;

	if (BTCX_ENAB(wlc_hw)) {
		if (SWBTCX_ENAB(wlc_hw)) {
			if ((wlc_hw->boardflags2 & BFL2_BTC3WIREONLY)) {
				btc->coex_mode = COEX_MODE_GCI;
			} else {
				btc->coex_mode = COEX_MODE_GPIO;
			}
		} else {
			btc->coex_mode = COEX_MODE_ECI;
		}
	}

	/* register module */
	if (wlc_module_register(wlc->pub, btc_iovars, "btc", btc, wlc_btc_doiovar,
		NULL, wlc_btc_wlc_up, wlc_btc_wlc_down) != BCME_OK) {
			WL_ERROR(("wl%d: %s: btc register err\n", wlc->pub->unit, __FUNCTION__));
			goto fail;
	}

	/* register dump stats for btcx */
	wlc_dump_add_fns(wlc, "btcx", wlc_dump_btcx, wlc_clr_btcxdump, wlc);

#ifdef WLBTCPROF
	if ((btc->btc_prev_connect = (wlc_btc_prev_connect_t *)
		MALLOCZ(wlc->osh, sizeof(wlc_btc_prev_connect_t))) == NULL) {
			WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
				wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
			goto fail;
	}

	if ((btc->btc_profile = (wlc_btc_select_profile_t *)
		MALLOCZ(wlc->osh, sizeof(wlc_btc_select_profile_t) * BTC_SUPPORT_BANDS)) == NULL) {
			WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
				wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
			goto fail;
	}

	bzero(btc->btc_prev_connect, sizeof(wlc_btc_prev_connect_t));
	bzero(btc->btc_profile, sizeof(wlc_btc_profile_t) * BTC_SUPPORT_BANDS);

	memset(&btc->btc_prev_connect->prev_2G_profile, 0, sizeof(struct wlc_btc_profile));
	memset(&btc->btc_prev_connect->prev_5G_profile, 0, sizeof(struct wlc_btc_profile));

	btc->btc_prev_connect->prev_band = WLC_BAND_ALL;

	select_profile = &btc->btc_profile[BTC_PROFILE_2G].select_profile;
	select_profile->btc_wlrssi_thresh = BTC_WL_RSSI_DEFAULT;
	select_profile->btc_btrssi_thresh = BTC_BT_RSSI_DEFAULT;
#endif /* WLBTCPROF */

	btc->siso_ack_ovr = FALSE;
	btc->siso_ack_nvram = (uint16)getintvar(vars, rstr_btc_siso_ack);
	btc->siso_ack = btc->siso_ack_nvram;

	if ((btc->btrssi_sample =
		(int8*)MALLOCZ(wlc->osh, sizeof(int8) * BTC_BTRSSI_MAX_SAMP)) == NULL) {
			WL_ERROR(("wl%d: %s: MALLOC for btrssi_sample failed, %d bytes\n",
				wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
			goto fail;
	}
	btc->btrssi_maxsamp = BTC_BTRSSI_MAX_SAMP;
	btc->btrssi_minsamp = BTC_BTRSSI_MIN_SAMP;
	wlc_btc_reset_btrssi(btc);

	if (getvar(vars, rstr_prot_btrssi_thresh) != NULL) {
		btc->prot_btrssi_thresh =
			(int8)getintvar(vars, rstr_prot_btrssi_thresh);
	} else {
		btc->prot_btrssi_thresh = BTC_BTRSSI_THRESH;
	}

	btc->dyagg = AUTO;

	if ((btc->ble_debounce = btc_debounce_init(wlc, BLE_DEBOUNCE_ON_SECS,
			BLE_DEBOUNCE_OFF_SECS)) == NULL) {
		goto fail;
	}
	if ((btc->a2dp_debounce = btc_debounce_init(wlc, A2DP_DEBOUNCE_ON_SECS,
			A2DP_DEBOUNCE_OFF_SECS)) == NULL) {
		goto fail;
	}
	// Default BTCX agg state is ON.
	btc->agg_state_req = BTC_AGGON;

	/* Initialize long duration BLE grants to enabled */
	btc->ble_grants = 1;

	var = getintvar(vars, "coex_gpioctrl_0");
	gpio_num = (uint8)(var & 0xff);
	if (gpio_num && gpio_num <= BOARD_GPIO_SW_MAX_VAL) {
		btc->btc_bt_gpio = gpio_num;
	} else {
		btc->btc_bt_gpio = BOARD_GPIO_SW_BTC_BT;
	}

	gpio_num = (uint8)((var >> 8) & 0xff);
	if (gpio_num && gpio_num <= BOARD_GPIO_SW_MAX_VAL) {
		btc->btc_stat_gpio = gpio_num;
	} else {
		btc->btc_stat_gpio = BOARD_GPIO_SW_BTC_STAT;
	}

	var = getintvar(vars, "coex_gpioctrl_1");
	gpio_num = (uint8)(var & 0xff);
	if (gpio_num && gpio_num <= BOARD_GPIO_SW_MAX_VAL) {
		btc->btc_wlan_gpio = gpio_num;
	} else {
		btc->btc_wlan_gpio = BOARD_GPIO_SW_BTC_WLAN;
	}

	return btc;

	/* error handling */
fail:
	MODULE_DETACH(btc, wlc_btc_detach);
	return NULL;
}

void
BCMINITFN(wlc_btc_init)(wlc_info_t *wlc)
{
	wlc_btc_info_t *btch = wlc->btch;

	/* Deny BT initially to protect cals */
	if (btch->coex_mode == COEX_MODE_GPIO || btch->coex_mode == COEX_MODE_GCI) {
		si_gpioouten(wlc->hw->sih, (1 << (btch->btc_wlan_gpio - 1)),
			(1 << (btch->btc_wlan_gpio - 1)), GPIO_DRV_PRIORITY);
		si_gpioout(wlc->hw->sih, (1 << (btch->btc_wlan_gpio - 1)),
			(1 << (btch->btc_wlan_gpio - 1)), GPIO_DRV_PRIORITY);
	}
}

static wlc_btc_debounce_info_t *
btc_debounce_init(wlc_info_t *wlc, uint8 on_seconds, uint8 off_seconds)
{
	/* Initialize debounce variables */
	wlc_btc_debounce_info_t *btc_debounce;
	if ((btc_debounce = (wlc_btc_debounce_info_t *)
		MALLOCZ(wlc->osh, sizeof(wlc_btc_debounce_info_t))) == NULL) {
			WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
			return NULL;
	}
	btc_debounce->on_timedelta = on_seconds;
	btc_debounce->off_timedelta = off_seconds;
	btc_debounce->status_inprogress = 0;
	btc_debounce->status_debounced = 0;
	btc_debounce->status_timestamp = 0;
	return btc_debounce;
}

void
BCMATTACHFN(wlc_btc_detach)(wlc_btc_info_t *btc)
{
	wlc_info_t *wlc;

	if (btc == NULL) {
		return;
	}
	wlc = btc->wlc;
	wlc_module_unregister(wlc->pub, "btc", btc);

#ifdef WLBTCPROF
	if (btc->btc_prev_connect != NULL) {
		MFREE(wlc->osh, btc->btc_prev_connect, sizeof(wlc_btc_prev_connect_t));
	}
	if (btc->btc_profile != NULL) {
		MFREE(wlc->osh, btc->btc_profile, sizeof(wlc_btc_select_profile_t));
	}
#endif /* WLBTCPROF */
	if (btc->btrssi_sample != NULL) {
		MFREE(wlc->osh, btc->btrssi_sample, sizeof(int8) * BTC_BTRSSI_MAX_SAMP);
	}
	if (btc->a2dp_debounce != NULL) {
		MFREE(wlc->osh, btc->a2dp_debounce, sizeof(wlc_btc_debounce_info_t));
	}
	if (btc->ble_debounce != NULL) {
		MFREE(wlc->osh, btc->ble_debounce, sizeof(wlc_btc_debounce_info_t));
	}
	MFREE(wlc->osh, btc, sizeof(wlc_btc_info_t));
}

/* BTCX Wl up callback */
static int
wlc_btc_wlc_up(void *ctx)
{
	wlc_btc_info_t *btc = (wlc_btc_info_t *)ctx;
	wlc_info_t *wlc = btc->wlc;
	wlc_hw_info_t *wlc_hw = wlc->hw;
	wlc_phy_btc_config_t phy_btc_config;
	si_t *sih = wlc->pub->sih;

	if (!BTCX_ENAB(wlc_hw)) {
		return BCME_OK;
	}

	if (!btc->bt_shm_addr)
		btc->bt_shm_addr = 2 * wlc_bmac_read_shm(wlc->hw, M_BTCX_BLK_PTR(wlc));

	/* Apply any pending changes in BLE grants */
	wlc_btc_ble_grants_enable(btc, btc->ble_grants);

	if (btc->coex_mode == COEX_MODE_ECI) {
		switch (CHIPID(sih->chip)) {
		CASE_BCM6711_CHIP:
			// SECI_OUT on GPIO 3; SECI_IN on GPIO 4
			wlc_hw->btc->gpio_mask = (1u << 4) | (1u << 3);
			wlc_hw->btc->gpio_out  = (1u << 3);
			break;
		CASE_BCM6726_CHIP:
		CASE_BCM6718_CHIP:
		CASE_BCM6719_CHIP:
			// SECI_OUT on GPIO 13; SECI_IN on GPIO 14
			wlc_hw->btc->gpio_mask = (1u << 14) | (1u << 13);
			wlc_hw->btc->gpio_out  = (1u << 13);
#if defined(BTCX_GPIODEBUG)
			wlc_hw->btc->gpio_mask |= 0x1f;
			wlc_hw->btc->gpio_out  |= 0x1f;
#endif
			break;
		CASE_EMBEDDED_2x2BE_320MHZ_CORE:
		CASE_EMBEDDED_2x2BE_160MHZ_CORE:
		CASE_EMBEDDED_2x2BE_40MHZ_CORE:
		case EMBEDDED_2x2BE160_DEV5G_ID:
		case EMBEDDED_2x2BE160_DEV6G_ID:
		CASE_EMBEDDED_2x2BN_160MHZ_CORE:
		case EMBEDDED_2x2BN160_DEV2G5G_ID:
			/* 6766/6765/6764/6776/6775 use SoC GPIOs, not WLAN GPIOs */
			break;
		default:
			WL_ERROR(("%s: Invalid CHIPID(sih->chip): 0x%x\n", __FUNCTION__,
				CHIPID(sih->chip)));
			ASSERT(0);
		}
	} else if ((btc->btc_bt_gpio && btc->btc_stat_gpio && btc->btc_wlan_gpio)) {
		uint32 mask = 0;
		uint32 bitcount = 0;

		mask = (1 << (btc->btc_bt_gpio - 1)) |
			(1 << (btc->btc_stat_gpio - 1)) | (1 << (btc->btc_wlan_gpio - 1));
		/* make sure no GPIO num is the same (count # of 1s in bitmask) */
		bitcount = bcm_bitcount((uint8 *)&mask, sizeof(mask));
		if (bitcount != BOARD_GPIO_NUM_GPIOS) {
			WL_ERROR(("wl%d: %s: the %d Coex GPIO bit assignments (0x%x) are not "
				  "unique. Applying default bits 0x%x.\n",
				  wlc->pub->unit, __FUNCTION__, BOARD_GPIO_NUM_GPIOS, mask,
				  BOARD_GPIO_SW_BTC_DEFMASK));
			btc->btc_bt_gpio = BOARD_GPIO_SW_BTC_BT;
			btc->btc_stat_gpio = BOARD_GPIO_SW_BTC_STAT;
			btc->btc_wlan_gpio = BOARD_GPIO_SW_BTC_WLAN;
			mask = BOARD_GPIO_SW_BTC_DEFMASK;
		}
		wlc_hw->btc->gpio_mask = mask;
		wlc_hw->btc->gpio_out |= (1 << (btc->btc_wlan_gpio - 1));
#if defined(BTCX_3WIRE_DEBUG)
		wlc_hw->btc->gpio_mask |= (1 << 4);
		wlc_hw->btc->gpio_out  |= (1 << 4);
#endif
		if (btc->coex_mode == COEX_MODE_GCI) {
			si_gci_3wire_init(sih, btc->btc_wlan_gpio, btc->btc_bt_gpio,
					btc->btc_stat_gpio);
		}
	}

	wlc_bmac_btc_gpio_enable(wlc_hw);

	/* sync over high level settings needed by phy_btcx */
	phy_btc_config.mode = btc->mode;
	phy_btc_config.wire = btc->wire;
	phy_btc_config.task = btc->task;
	phy_btc_config.gpio_mask = wlc_hw->btc->gpio_mask;
	phy_btc_config.gpio_out = wlc_hw->btc->gpio_out;
	phy_btc_config.btc_wlan_gpio = btc->btc_wlan_gpio;
	phy_btc_config.coex_mode = btc->coex_mode;
	wlc_iovar_op(wlc, "phy_btc_config", NULL, 0, &phy_btc_config,
		sizeof(wlc_phy_btc_config_t), IOV_SET, NULL);

	return BCME_OK;
}

/* BTCX Wl down callback */
static void
wlc_btc_wlc_down(void *ctx)
{
	wlc_btc_info_t *btc = (wlc_btc_info_t *)ctx;
	wlc_info_t *wlc = btc->wlc;
#if defined(BCMECICOEX)
	si_t *sih = btc->wlc->pub->sih;
#endif /* BCMECICOEX */

	BCM_REFERENCE(wlc);
	btc->bt_shm_addr = 0;
#if defined(BCMECICOEX)
	if (BCMSECICOEX_ENAB_BMAC(wlc->hw)) {
		if (BAND_2G(btc->wlc->band->bandtype)) {
			si_gci_direct(sih, GCI_OFFSETOF(sih, gci_control_1),
				GCI_WL_2G_UP_INFO, GCI_WL_2G_UP_INFO);
			si_gci_direct(sih, GCI_OFFSETOF(sih, gci_output[1]),
				GCI_WL_2G_UP_INFO, GCI_WL_RESET_2G_UP_INFO);
		}
		if (BAND_5G(btc->wlc->band->bandtype)) {
			si_gci_direct(sih, GCI_OFFSETOF(sih, gci_control_1),
				GCI_WL_5G_UP_INFO, GCI_WL_5G_UP_INFO);
			si_gci_direct(sih, GCI_OFFSETOF(sih, gci_output[1]),
				GCI_WL_5G_UP_INFO, GCI_WL_RESET_5G_UP_INFO);
		}
	}
#endif  /* BCMECICOEX */
	btc->bth_active = FALSE;
}

static int
wlc_btc_mode_set(wlc_info_t *wlc, int int_val)
{
	int err = wlc_bmac_btc_mode_set(wlc->hw, int_val);
	wlc->btch->mode = wlc_bmac_btc_mode_get(wlc->hw);
	return err;
}

int
wlc_btc_mode_get(wlc_info_t *wlc)
{
	return wlc->btch->mode;
}

int
wlc_btc_task_set(wlc_info_t *wlc, int int_val)
{
	int err = wlc_bmac_btc_task_set(wlc->hw, int_val);
	wlc->btch->task = wlc_bmac_btc_task_get(wlc->hw);
	return err;
}

static int
wlc_btc_task_get(wlc_info_t *wlc)
{
	wlc->btch->task = wlc_bmac_btc_task_get(wlc->hw);
	return wlc->btch->task;
}

#ifdef WLBTCPROF
int
wlc_btcx_set_btc_profile_param(struct wlc_info *wlc, chanspec_t chanspec, bool force)
{
	int err = BCME_OK;
	wlc_btc_profile_t *btc_cur_profile, *btc_prev_profile;
	wlc_btc_info_t *btch = wlc->btch;
	int btc_inactive_offset[WL_NUM_TXCHAIN_MAX] = {0, 0, 0, 0};

	int band = CHSPEC_BANDTYPE(chanspec);

	/* "Disable Everything" profile for scanning */
	static wlc_btc_profile_t btc_scan_profile;
	int btc_scan_profile_init_done = 0;
	if (btc_scan_profile_init_done == 0) {
		btc_scan_profile_init_done = 1;
		bzero(&btc_scan_profile, sizeof(btc_scan_profile));
		btc_scan_profile.mode = WL_BTC_HYBRID;
		btc_scan_profile.desense_level = 0;
		btc_scan_profile.chain_power_offset[0] = btc_inactive_offset;
		btc_scan_profile.chain_ack[0] = wlc->stf->hw_txchain_bmp;
		btc_scan_profile.num_chains = WLC_BITSCNT(wlc->stf->hw_txchain_bmp);
	}

	if (!btch) {
		WL_INFORM(("%s invalid btch\n", __FUNCTION__));
		err = BCME_ERROR;
		goto finish;
	}

	if (!btch->btc_prev_connect) {
		WL_INFORM(("%s invalid btc_prev_connect\n", __FUNCTION__));
		err = BCME_ERROR;
		goto finish;
	}

	if (!btch->btc_profile) {
		WL_INFORM(("%s invalid btc_profile\n", __FUNCTION__));
		err = BCME_ERROR;
		goto finish;
	}

	if (band == WLC_BAND_2G) {
		if (!force) {
			if (btch->btc_profile[BTC_PROFILE_2G].enable == BTC_PROFILE_OFF) {
				goto finish;
			}
			if (btch->btc_prev_connect->prev_band == WLC_BAND_2G) {
				goto finish;
			}
			if ((btch->btc_prev_connect->prev_2G_mode == BTC_PROFILE_DISABLE) &&
				(btch->btc_profile[BTC_PROFILE_2G].enable == BTC_PROFILE_DISABLE)) {
					goto finish;
			}
		}

		btc_cur_profile = &btch->btc_profile[BTC_PROFILE_2G].select_profile;
		btc_prev_profile = &btch->btc_prev_connect->prev_2G_profile;
		if (btch->btc_profile[BTC_PROFILE_2G].enable == BTC_PROFILE_DISABLE) {
			btch->btc_prev_connect->prev_2G_mode = BTC_PROFILE_DISABLE;
			memset(btc_cur_profile, 0, sizeof(wlc_btc_profile_t));
			btc_cur_profile->btc_wlrssi_thresh = BTC_WL_RSSI_DEFAULT;
			btc_cur_profile->btc_btrssi_thresh = BTC_BT_RSSI_DEFAULT;
		} else {
			btch->btc_prev_connect->prev_2G_mode = BTC_PROFILE_ENABLE;
		}

		btch->btc_prev_connect->prev_band = WLC_BAND_2G;
	} else {
		if (!force) {
			if (btch->btc_profile[BTC_PROFILE_5G].enable == BTC_PROFILE_OFF) {
				goto finish;
			}
			if (btch->btc_prev_connect->prev_band == WLC_BAND_5G) {
				goto finish;
			}
			if ((btch->btc_prev_connect->prev_5G_mode == BTC_PROFILE_DISABLE) &&
				(btch->btc_profile[BTC_PROFILE_5G].enable == BTC_PROFILE_DISABLE)) {
					goto finish;
			}
		}

		btc_cur_profile = &btch->btc_profile[BTC_PROFILE_5G].select_profile;
		btc_prev_profile = &btch->btc_prev_connect->prev_5G_profile;

		if (btch->btc_profile[BTC_PROFILE_5G].enable == BTC_PROFILE_DISABLE) {
			btch->btc_prev_connect->prev_5G_mode = BTC_PROFILE_DISABLE;
			memset(&btch->btc_profile[BTC_PROFILE_5G].select_profile,
				0, sizeof(wlc_btc_profile_t));
		} else {
			btch->btc_prev_connect->prev_5G_mode = BTC_PROFILE_ENABLE;
		}

		btch->btc_prev_connect->prev_band = WLC_BAND_5G;
		btc_cur_profile = &btch->btc_profile[BTC_PROFILE_5G].select_profile;
		btc_prev_profile = &btch->btc_prev_connect->prev_5G_profile;
	}

	/* New request to disable btc profiles during scan */
	if (SCAN_IN_PROGRESS(wlc->scan)) {
		btc_cur_profile = &btc_scan_profile;
		/* During Scans set btcmode to hybrid
		*  but zero all other coex params
		*/
		btc_cur_profile->mode = WL_BTC_HYBRID;
	}

	/* New request to disable btc profiles during scan */
	if (SCAN_IN_PROGRESS(wlc->scan) && (band == WLC_BAND_2G)) {
		btc_cur_profile = &btc_scan_profile;
	}

	WL_BTCPROF(("%s chanspec 0x%x\n", __FUNCTION__, chanspec));

	/* setBTCOEX_MODE */
	err = wlc_btc_mode_set(wlc, btc_cur_profile->mode);
	WL_BTCPROF(("btc mode %d\n", btc_cur_profile->mode));
	if (err) {
		err = BCME_ERROR;
		goto finish;
	}

	/* setDESENSE_LEVEL */
	btch->restage_rxgain_level = btc_cur_profile->desense_level;
	WL_BTCPROF(("btc desense level %d\n", btc_cur_profile->desense_level));

	/* setDESENSE */
	btch->restage_rxgain_force =
		(btch->btc_profile[BTC_PROFILE_2G].select_profile.desense)?
		BTC_RXGAIN_FORCE_2G_ON : 0;
	btch->restage_rxgain_force |=
		(btch->btc_profile[BTC_PROFILE_5G].select_profile.desense)?
		BTC_RXGAIN_FORCE_5G_ON : 0;
	WL_BTCPROF(("btc rxgain force 0x%x\n", btch->restage_rxgain_force));

	/* setting 2G thresholds, 5G thresholds are not used */
	btch->restage_rxgain_on_rssi_thresh =
		(uint8)((btch->btc_profile[BTC_PROFILE_2G].select_profile.desense_thresh_high *
		-1) & 0xFF);
	btch->restage_rxgain_off_rssi_thresh =
		(uint8)((btch->btc_profile[BTC_PROFILE_2G].select_profile.desense_thresh_low *
		-1) & 0xFF);
	WL_BTCPROF(("btc rxgain on 0x%x rxgain off 0x%x\n",
		btch->restage_rxgain_on_rssi_thresh,
		btch->restage_rxgain_off_rssi_thresh));

	/* check the state of bt_active signal */
	if (wlc->clk) {
		wlc_bmac_btc_period_get(wlc->hw, &btch->bth_period,
			&btch->bth_active, &btch->agg_off_bm, &wlc->btch->acl_last_ts,
			&wlc->btch->a2dp_last_ts);
	}

	/* setChain_Ack */
	WL_BTCPROF(("btc chain ack 0x%x num chains %d\n",
		btc_cur_profile->chain_ack[0],
		btc_cur_profile->num_chains));

	/* setTX_CHAIN_POWER */
	if (btch->bth_active) {
		wlc_channel_set_tx_power(wlc, band, btc_cur_profile->num_chains,
			&btc_cur_profile->chain_power_offset[0],
			&btc_prev_profile->chain_power_offset[0]);
		*btc_prev_profile = *btc_cur_profile;
	} else {
		wlc_channel_set_tx_power(wlc, band, btc_cur_profile->num_chains,
			&btc_inactive_offset[0], &btc_prev_profile->chain_power_offset[0]);
	}

#ifdef WLBTCPROF_EXT
	/* set hybrid params */
	for (i = 0; i < MAX_BT_DESENSE_LEVELS; i++) {
		btc_cur_profile->btc_max_siso_resp_power[i] =
			BTC_WL_MAX_SISO_RESP_POWER_TDD_DEFAULT;
	}

	if ((btc_cur_profile->btc_num_desense_levels == MAX_BT_DESENSE_LEVELS_4350) &&
		wlc->clk) {
		err = wlc_phy_btc_set_max_siso_resp_pwr(WLC_PPI(wlc),
			&btc_cur_profile->btc_max_siso_resp_power[0],
			MAX_BT_DESENSE_LEVELS_4350);
	}
#endif /* WLBTCPROF_EXT */

finish:
	return err;
}

int
wlc_btcx_select_profile_set(wlc_info_t *wlc, uint8 *pref, int len)
{
	wlc_btc_info_t *btch;

	btch = wlc->btch;
	if (!btch) {
		WL_ERROR(("wl%d: %s invalid btch\n", wlc->pub->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	if (pref) {
		if ((size_t)len < sizeof(btch->btc_profile)) {
			WL_ERROR(("wl%d: %s buffer too short: %d\n", wlc->pub->unit,
				__FUNCTION__, len));
			return BCME_BUFTOOSHORT;
		}
		if (!bcmp(pref, btch->btc_profile, sizeof(btch->btc_profile))) {
			return BCME_OK;
		}
		bcopy(pref, btch->btc_profile, sizeof(btch->btc_profile));

		if (wlc_btcx_set_btc_profile_param(wlc, wlc->chanspec, TRUE)) {
			WL_ERROR(("wl%d: %s: setting btc profile first time error: chspec %d!\n",
				wlc->pub->unit, __FUNCTION__, CHSPEC_CHANNEL(wlc->chanspec)));
		}
		return BCME_OK;
	}
	return BCME_ERROR;
}

int
wlc_btcx_select_profile_get(wlc_info_t *wlc, uint8 *pref, int len)
{
	wlc_btc_info_t *btch = wlc->btch;

	if (!btch)
	{
		WL_ERROR(("wl%d: %s invalid btch\n", wlc->pub->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	if (pref)
	{
		if ((size_t)len < sizeof(btch->btc_profile)) {
			WL_ERROR(("wl%d: %s buffer too short: %d\n", wlc->pub->unit,
				__FUNCTION__, len));
			return BCME_BUFTOOSHORT;
		}
		bcopy(btch->btc_profile, pref, sizeof(btch->btc_profile));
		return BCME_OK;
	}

	return BCME_ERROR;
}
#endif /* WLBTCPROF */

int16
wlc_btc_siso_ack_get(wlc_info_t *wlc)
{
	return wlc->btch->siso_ack;
}

static int
wlc_btc_wire_set(wlc_info_t *wlc, int int_val)
{
	int err;
	err = wlc_bmac_btc_wire_set(wlc->hw, int_val);
	wlc->btch->wire = wlc_bmac_btc_wire_get(wlc->hw);
	return err;
}

int
wlc_btc_wire_get(wlc_info_t *wlc)
{
	return wlc->btch->wire;
}

void wlc_btc_mode_sync(wlc_info_t *wlc)
{
	wlc->btch->mode = wlc_bmac_btc_mode_get(wlc->hw);
	wlc->btch->task = wlc_bmac_btc_task_get(wlc->hw);
	wlc->btch->wire = wlc_bmac_btc_wire_get(wlc->hw);
}

uint8 wlc_btc_save_host_requested_pm(wlc_info_t *wlc, uint8 val)
{
	return (wlc->btch->host_requested_pm = val);
}

bool wlc_btc_get_bth_active(wlc_info_t *wlc)
{
	return wlc->btch->bth_active;
}

static int
wlc_btc_flags_idx_set(wlc_info_t *wlc, int int_val, int int_val2)
{
	return wlc_bmac_btc_flags_idx_set(wlc->hw, int_val, int_val2);
}

static int
wlc_btc_flags_idx_get(wlc_info_t *wlc, int int_val)
{
	return wlc_bmac_btc_flags_idx_get(wlc->hw, int_val);
}

int
wlc_btc_params_set(wlc_info_t *wlc, int int_val, int int_val2)
{
	return wlc_bmac_btc_params_set(wlc->hw, int_val, int_val2);
}

int
wlc_btc_params_get(wlc_info_t *wlc, int int_val)
{
	return wlc_bmac_btc_params_get(wlc->hw, int_val);
}

#ifdef WLBTCPROF_EXT
int wlc_btc_profile_set(wlc_info_t *wlc, int int_val, int iovar_id)
{
	wlc_btc_info_t *btch = wlc->btch;
	wlc_btc_profile_t *select_profile;

	select_profile = &btch->btc_profile[BTC_PROFILE_2G].select_profile;
	switch (iovar_id)
	{
	case IOV_BTC_WLRSSI_THRESH:
		select_profile->btc_wlrssi_thresh = (int8) int_val;
		break;
	case IOV_BTC_WLRSSI_HYST:
		select_profile->btc_wlrssi_hyst = (uint8) int_val;
		break;
	case IOV_BTC_BTRSSI_THRESH:
		select_profile->btc_btrssi_thresh = (int8) int_val;
		break;
	case IOV_BTC_BTRSSI_HYST:
		select_profile->btc_btrssi_hyst = (uint8) int_val;
		break;
	default:
		break;
	}
	return 1;
}
#endif /* WLBTCPROF_EXT */

uint
wlc_btc_frag_threshold(wlc_info_t *wlc, struct scb *scb)
{
	ratespec_t rspec;
	uint rate, thresh;
	wlc_bsscfg_t *cfg;

	/* Make sure period is known */
	if (wlc->btch->bth_period == 0)
		return 0;

	ASSERT(scb != NULL);

	cfg = SCB_BSSCFG(scb);
	ASSERT(cfg != NULL);

	/* if BT SCO is ongoing, packet length should not exceed 1/2 of SCO period */
	rspec = wlc_get_rspec_history(cfg);
	rate = RSPEC2KBPS(rspec);

	/*  use one half of the duration as threshold.  convert from usec to bytes */
	/* thresh = (bt_period * rate) / 1000 / 8 / 2  */
	thresh = (wlc->btch->bth_period * rate) >> 14;

	if (thresh < DOT11_MIN_FRAG_LEN)
		thresh = DOT11_MIN_FRAG_LEN;
	return thresh;
}

#if defined(STA) && defined(BTCX_PM0_IDLE_WAR)
static void
wlc_btc_pm_adjust(wlc_info_t *wlc,  bool bt_active)
{
	wlc_bsscfg_t *cfg = wlc->primary_bsscfg;
	/* only bt is not active, set PM to host requested mode */
	if (wlc->btch->host_requested_pm != PM_FORCE_OFF) {
		if (bt_active) {
				if (PM_OFF == wlc->btch->host_requested_pm &&
				cfg->pm->PM != PM_FAST)
				wlc_set_pm_mode(wlc, PM_FAST, cfg);
		} else {
			if (wlc->btch->host_requested_pm != cfg->pm->PM)
				wlc_set_pm_mode(wlc, wlc->btch->host_requested_pm, cfg);
		}
	}
}
#endif /* STA */

#ifdef STA
static bool
wlc_btcx_check_port_open(wlc_info_t *wlc)
{
	uint idx;
	wlc_bsscfg_t *cfg;

	FOREACH_AS_STA(wlc, idx, cfg) {
		if (BSSCFG_IBSS(cfg))
			continue;
		if (!WLC_PORTOPEN(cfg))
			return FALSE;
	}
	return TRUE;
}
#endif  /* STA */

void
wlc_btc_set_ps_protection(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg)
{
	BCM_REFERENCE(bsscfg);

	if ((wlc_btc_wire_get(wlc) >= WL_BTC_3WIRE)) {
		wlc_bsscfg_t *pc;
		int btc_flags = wlc_bmac_btc_flags_get(wlc->hw);
		uint16 protections;
		uint16 active = 0;
		uint16 ps;

		pc = wlc->primary_bsscfg;
		BCM_REFERENCE(pc);

		/* if radio is disable, driver may be down, quit here */
		if (wlc->pub->radio_disabled || !wlc->pub->up)
			return;

#if defined(STA)
		/* ??? if ismpc, driver should be in down state if up/down is allowed */
		if (wlc->mpc && wlc_ismpc(wlc))
			return;
#endif /* STA */
		active = (btc_flags & WL_BTC_FLAG_ACTIVE_PROT) ? MHF3_BTCX_ACTIVE_PROT : 0;
		ps = (btc_flags & WL_BTC_FLAG_PS_PROTECT) ? MHF3_BTCX_PS_PROTECT : 0;
		BCM_REFERENCE(ps);

#ifdef STA
		/* Enable PS protection when there is only one STA/GC connection */
		if ((wlc->stas_connected == 1) && (wlc->aps_associated == 0) &&
			(wlc_ap_stas_associated(wlc->ap) == 0) &&
			wlc->ibss_bsscfgs == 0) {
				/* when WPA/PSK security is enabled
				  * wait until WLC_PORTOPEN() is TRUE
				  */
				if (wlc_btcx_check_port_open(wlc)) {
					protections = active | ps;
				} else {
					protections = 0;
				}
		}
		else if (wlc->stas_connected > 0)
			protections = active;
		else
#endif /* STA */
#ifdef AP
		if (wlc->aps_associated > 0 && wlc_ap_stas_associated(wlc->ap) > 0)
			protections = active;
		/* No protection */
		else
#endif /* AP */
			protections = 0;

		wlc_mhf(wlc, MHF3, MHF3_BTCX_ACTIVE_PROT | MHF3_BTCX_PS_PROTECT,
		        protections, WLC_BAND_2G);
	}
}

static int
BCMPAGEABLEFN(wlc_dump_btcx)(void *ctx, struct bcmstrbuf *b)
{
	wlc_info_t *wlc = ctx;
	uint8 idx, offset;
	uint16 hi, lo;
	uint32 buff[C_BTCX_DBGBLK_EXT_SZ/2];
	uint16 base = M_BTCX_RFACT_CTR_L(wlc);
	uint32 numwords = C_BTCX_DBGBLK_EXT_SZ;

	if (!wlc->clk) {
		return BCME_NOCLK;
	}

	for (idx = 0; idx < numwords; idx += 2) {
		offset = idx*2;
		lo = wlc_bmac_read_shm(wlc->hw, base+offset);
		hi = wlc_bmac_read_shm(wlc->hw, base+offset+2);
		buff[idx>>1] = (hi<<16) | lo;
	}

	bcm_bprintf(b, "nrfact: %u, nrfpri: %u, nprot: %u (%u%%), "
		"ntxconf: %u (%u%%), txconf_durn(us): %u\n",
		buff[0], buff[3], buff[4], buff[1] ? (buff[4]*100)/buff[1]: 0,
		buff[1], buff[0] ? (buff[1]*100)/buff[0]: 0, buff[2]);

	return 0;
}

static int
BCMPAGEABLEFN(wlc_clr_btcxdump)(void *ctx)
{
	wlc_info_t *wlc = ctx;
	uint32 numwords = C_BTCX_DBGBLK_EXT_SZ;

	if (!wlc->clk) {
		return BCME_NOCLK;
	}

	wlc_bmac_set_shm(wlc->hw, M_BTCX_RFACT_CTR_L(wlc), 0, numwords*2);
	return BCME_OK;
}

/* Read relevant BTC params to determine if aggregation has to be enabled/disabled */
void
wlc_btcx_read_btc_params(wlc_info_t *wlc)
{
	wlc_btc_info_t *btch = wlc->btch;

	if (wlc->clk) {
		wlc_bmac_btc_period_get(wlc->hw, &btch->bth_period,
			&btch->bth_active, &btch->agg_off_bm, &btch->acl_last_ts,
			&btch->a2dp_last_ts);
		if (!btch->bth_active && btch->btrssi_cnt) {
			wlc_btc_reset_btrssi(btch);
		}
	}
}

static void
wlc_btc_update_sco_params(wlc_info_t *wlc)
{
	uint16 holdsco_limit, grant_ratio;
	bool low_threshold = TRUE;

	if (BAND_2G(wlc->band->bandtype)) {
		if ((wlc->btch->bth_period) && (!wlc->btch->sco_threshold_set)) {
			uint16 sco_thresh = (uint16)wlc_btc_params_get(wlc,
				BTC_FW_HOLDSCO_HI_THRESH);
			uint16 btcx_config = (uint16)wlc_btc_params_get(wlc,
				M_BTCX_CONFIG_OFFSET(wlc) >> 1);

			// Use High thresholds if BT period is higher than configured
			// threshold or if Wlan RSSI is low
			if ((sco_thresh && (wlc->btch->bth_period > sco_thresh)) ||
				(btcx_config & C_BTCX_CONFIG_LOW_RSSI)) {
				low_threshold = FALSE;
			}
			wlc->btch->sco_threshold_set = TRUE;
		} else if ((!wlc->btch->bth_period) && (wlc->btch->sco_threshold_set)) {
			wlc->btch->sco_threshold_set = FALSE;
		} else {
			return;
		}

		if (low_threshold) {
			holdsco_limit = (uint16)wlc_btc_params_get(wlc, BTC_FW_HOLDSCO_LIMIT);
			grant_ratio = (uint16)wlc_btc_params_get(wlc,
				BTC_FW_SCO_GRANT_HOLD_RATIO);
		} else {
			holdsco_limit = (uint16)wlc_btc_params_get(wlc, BTC_FW_HOLDSCO_LIMIT_HI);
			grant_ratio = (uint16)wlc_btc_params_get(wlc,
				BTC_FW_SCO_GRANT_HOLD_RATIO_HI);
		}
		wlc_btc_params_set(wlc, M_BTCX_HOLDSCO_LIMIT_OFFSET(wlc) >> 1, holdsco_limit);
		wlc_btc_params_set(wlc, M_BTCX_SCO_GRANT_HOLD_RATIO_OFFSET(wlc) >> 1, grant_ratio);
	}
}

/*
 * Function: wlc_btcx_debounce
 * Description: COEX status bits from shmem may be inconsistent when sampled once a second
 * and may require debouncing.  An example is BLE bit in agg_off_bm, which is '1' when a
 * BLE transaction occurred within 20ms of the last transaction, and '0' when the BLE
 * transactions were more than 20ms apart.  Rather than put debounce logic in ucode, it
 * is more efficient to put in in FW.

 * This routine requires a structure to be passed in with the following arguments:
 * inputs: current, on_timedelta, off_timedelta.
 * outputs: status_debounced, status_cntr, timeStamp.
 *
 * If current is consistently set to '1' for 5 seconds, then status_debounced will
 * bet set.  Once status_debounced is '1', then current will need to be '0' consistently
 * for 5 seconds in order for status_debounced to be cleared to '0'.  Note that the '5 second'
 * is configurable via the timedelta arguments passed in.
 */
static uint16
wlc_btcx_debounce(wlc_btc_debounce_info_t *btc_debounce, uint16 curr)
{
	uint8 on_timedelta = btc_debounce->on_timedelta;
	uint8 off_timedelta = btc_debounce->off_timedelta;
	uint32 curr_time = OSL_SYSUPTIME() / MSECS_PER_SEC;

	switch ((btc_debounce->status_debounced << 2) |
		(btc_debounce->status_inprogress << 1) | (curr & 1)) {
		case 0x0:
		case 0x7:
			btc_debounce->status_timestamp = curr_time;
			break;
		case 0x1:
		case 0x5:
		case 0x2:
		case 0x6:
			btc_debounce->status_inprogress = curr;
			btc_debounce->status_timestamp = curr_time;
			break;
		case 0x3:
			if ((curr_time - btc_debounce->status_timestamp) > on_timedelta) {
				btc_debounce->status_debounced = 1;
				btc_debounce->status_timestamp = curr_time;
			}
			break;
		case 0x4:
			if ((curr_time - btc_debounce->status_timestamp) > off_timedelta) {
				btc_debounce->status_debounced = 0;
				btc_debounce->status_timestamp = curr_time;
			}
			break;
		default:
			break;
	}
	return btc_debounce->status_debounced;
}

/* Function: wlc_btcx_evaluate_agg_state
 * Description: Determine proper aggregation settings based on the
 * BT/LTE COEX Scenario. There are 2 possible scenarios related to ucode.
 * 1. The corresponding change is present in ucode. In this case the SHM
 * parameters M_BTCX_HOLDSCO_LIMIT & M_BTCX_SCO_GRANT_HOLD_RATIO are initialized
 * to the low thresholds and will get reset based on BT Period once this function
 * runs.
 * 2. The corresponding change is not present in ucode. In this case, ucode uses
 * either low or high threshold parameters as needed. This function will set
 * the low threshold parameters to low or high values as needed. When it sets
 * the low threshold parameters to high values, it has no side-effect since ucode
 * will use the high threshold parameters.
 */
static void
wlc_btcx_evaluate_agg_state(wlc_btc_info_t *btc)
{
	wlc_info_t *wlc = (wlc_info_t *)btc->wlc;
	int btc_mode = wlc_btc_mode_get(wlc);
	uint16 ble_debounced = 0, a2dp_debounced = 0, sco_active = 0, siso_mode = 0;
	uint8 hybrid_mode = 0; // btc_mode 5
	uint8 explicit_tdm_mode = 0; // btc_mode 1
	uint8 implicit_hybrid_mode = 0; // btc_mode 5 with simrx and limited tx

	if (BAND_2G(wlc->band->bandtype)) {
		uint8 agg_state_req;

		if (btc_mode && btc_mode != WL_BTC_PARALLEL) {

			/* Make sure STA is on the home channel to avoid changing AMPDU
			 * state during scanning
			 */
			if (AMPDU_ENAB(wlc->pub) && !SCAN_IN_PROGRESS(wlc->scan) &&
				wlc->pub->associated) {
				/* Debounce ble status, which flaps frequently depending on
				 * whether the previous BLE request was within 20ms
				 */
				ble_debounced = wlc_btcx_debounce(btc->ble_debounce,
					(wlc->btch->agg_off_bm & C_BTCX_AGGOFF_BLE));

				a2dp_debounced = wlc_btcx_debounce(btc->a2dp_debounce,
					((wlc->btch->a2dp_last_ts) ? 1 : 0));
				sco_active = (wlc->btch->bth_period &&
					(wlc->btch->bth_period < BT_AMPDU_THRESH)) ? 1 : 0;
				/* op_txstreams==1 indicates chip operating in SISO mode.  */
				siso_mode = (wlc->stf->op_txstreams == 1) ? 1 : 0;
				hybrid_mode = (btc_mode == WL_BTC_HYBRID) ? 1 : 0;
				explicit_tdm_mode = IS_BTCX_FULLTDM(btc_mode);
				implicit_hybrid_mode = (btc_mode == WL_BTC_HYBRID);

				/* process all bt related disabling/enabling here */
				if (sco_active || a2dp_debounced || ble_debounced) {
					if (sco_active && (explicit_tdm_mode)) {
						/* If configured, dynamically adjust Rx
						* aggregation window sizes
						*/
						if (wlc_bmac_btc_params_get(wlc->hw,
							BTC_FW_MOD_RXAGG_PKT_SZ_FOR_SCO)) {
							agg_state_req = BTC_LIMAGG;
						} else {
						/* Turn off Agg for TX & RX for SCO/LEA COEX */
							agg_state_req = BTC_AGGOFF;
						}
					} else if (sco_active && implicit_hybrid_mode) {
						agg_state_req = BTC_DYAGG;

					} else if (((ble_debounced || a2dp_debounced) &&
						((explicit_tdm_mode && siso_mode) ||
						(!siso_mode && explicit_tdm_mode &&
						(wlc_btcx_rssi_for_ble_agg_decision(wlc) < 0))))) {
						/* There are 3 conditions where we disable AMPDU-RX
						 * except for _UNSUPP:
						 * 1) SISO w/btc_mode 1 and A2DP/BLE are active
						 * 2) MIMO w/btc_mode 1 and A2DP/BLE are active
						 * and WL RSSI is weak
						 * 3) Hybrid when coex mode has switched to TDM
						 */
						if (wlc_bmac_btc_params_get(wlc->hw,
							BTC_FW_MOD_RXAGG_PKT_SZ_FOR_A2DP)) {
							agg_state_req = BTC_LIMAGG;
						} else {
							agg_state_req =
							    BTC_CLAMPTXAGG_RXAGGOFFEXCEPT_UNSUPP;
						}
					} else if (((ble_debounced || a2dp_debounced) &&
						!siso_mode) &&
						(hybrid_mode || (explicit_tdm_mode &&
						wlc_btcx_rssi_for_ble_agg_decision(wlc) > 0))) {
						/*
						* There are 2 conditions where we enable aggregation
						* 1) MIMO chip in Hybrid mode and A2DP/BLE are
						* active
						* 2) MIMO chip /w btc_mode 1 and A2DP/BLE are active
						* and WL RSSI is strong
						*/
						agg_state_req = BTC_AGGON;
					} else {
						agg_state_req = wlc->btch->agg_state_req;
					}
				} else {
					agg_state_req = BTC_AGGON;
				}
#if defined(WL11AX) && defined(STA)
				/* Toggle disable of UL OFDMA if BT coex active state changes */
				if ((ble_debounced || a2dp_debounced || sco_active) !=
				    wlc->btch->ulmu_disable) {
					wlc_bsscfg_t *bsscfg;
					int idx;

					wlc->btch->ulmu_disable = !wlc->btch->ulmu_disable;
					/* STA: make sure immediate OMI is triggered if needed */
					FOREACH_AS_STA(wlc, idx, bsscfg) {
						ASSERT(bsscfg != NULL);
						wlc_he_omi_ulmu_disable(wlc->hei, bsscfg,
							wlc->btch->ulmu_disable,
							wlc->btch->ulmu_disable);
					}
				}
#endif /* WL11AX && STA */
			} else {
				agg_state_req = BTC_AGGON;
			}
		} else {
			/* Dynamic BTC mode requires this */
			agg_state_req = BTC_AGGON;
		}
		/* Apply Aggregation modes found above */
		wlc->btch->agg_state_req = agg_state_req;
	}
}

/* Function: wlc_btcx_ltecx_apply_agg_state
 * Description: This function also applies the AMPDU settings,
 * as determined by wlc_btcx_evaluate_agg_state() & LTECX states
 */
void
wlc_btcx_ltecx_apply_agg_state(wlc_info_t *wlc)
{
	wlc_btc_info_t *btc = wlc->btch;
	uint16 btc_reagg_en;
	bool btcx_ampdu_dur = FALSE;
	bool dyagg = FALSE;
	bool rx_agg = TRUE, tx_agg = TRUE;

	if (AMPDU_ENAB(wlc->pub) && !SCAN_IN_PROGRESS(wlc->scan) &&
		wlc->pub->associated) {
		if (BAND_2G(wlc->band->bandtype)) {
			switch (btc->agg_state_req) {
				case BTC_AGGOFF:
					tx_agg = FALSE;
					rx_agg = FALSE;
				break;
				case BTC_CLAMPTXAGG_RXAGGOFFEXCEPT_UNSUPP:
					btcx_ampdu_dur = TRUE;
					rx_agg = FALSE;
				break;
				case BTC_DYAGG:
					/* IOVAR can override dynamic settting */
					dyagg = TRUE;
				break;
				case BTC_AGGON:
					btc_reagg_en = (uint16)wlc_btc_params_get(wlc,
						BTC_FW_RX_REAGG_AFTER_SCO);
					if (!btc_reagg_en) {
						rx_agg = FALSE;
					}
				break;
				case BTC_LIMAGG:
					wlc_btcx_rx_ba_window_modify(wlc, &rx_agg);
					tx_agg = TRUE;
					dyagg = TRUE;
				break;
				default:
				break;
			}
			wlc_ampdu_btcx_tx_dur(wlc, btcx_ampdu_dur);
			if (wlc->btch->dyagg != AUTO) {
				dyagg = wlc->btch->dyagg; /* IOVAR override */
			}
			wlc_btc_hflg(wlc, dyagg, BTCX_HFLG_DYAGG);
			wlc_btc_params_set(wlc, BTC_FW_AGG_STATE_REQ, wlc->btch->agg_state_req);

			if ((btc->agg_state_req != BTC_LIMAGG) && (wlc->btch->rxagg_resized)) {
				wlc_ampdu_agg_state_update_rx_all(wlc, OFF);
				wlc_btcx_rx_ba_window_reset(wlc);
				WL_INFORM(("BTCX: Revert Rx agg\n"));
			}
		}
		if ((rx_agg) &&
#ifdef BCMLTECOEX
		   (!wlc_ltecx_rx_agg_off(wlc)) &&
#endif
		   (TRUE)) {
			wlc_ampdu_agg_state_update_rx_all(wlc, ON);
		} else {
			wlc_ampdu_agg_state_update_rx_all(wlc, OFF);
		}
		if ((tx_agg) &&
#ifdef BCMLTECOEX
		   (!wlc_ltecx_tx_agg_off(wlc)) &&
#endif
		   (TRUE)) {
			wlc_ampdu_agg_state_update_tx_all(wlc, ON);
		} else
			wlc_ampdu_agg_state_update_tx_all(wlc, OFF);
	}
}

/*
 * Function helps determine when to disable aggregation for BLE COEX scenario on MIMO chips
 * Returns negative value when RSSI is weaker than low-threshold (i.e. rssi -80, and
 * low_thresh=-70, return -10)
 * Returns positive value when RSSI is stronger than high-threshold (i.e. rssi -50 and
 * high_thresh=-65, return 15)
 * Returns 0 when rssi is inbetween thresholds.	 (i.e. rssi -68, return 0)
 * If SoftAP, then this funtion always returns 0.
 * if thresh = -70, then a new variables are created in this routine called high_thresh, at -65.
 */
static int
wlc_btcx_rssi_for_ble_agg_decision(wlc_info_t *wlc)
{
	int retval;
	int rssi = wlc->primary_bsscfg->link.rssi;
	uint16 btc_rssi_low_thresh, btc_rssi_high_thresh;

	btc_rssi_low_thresh = (uint16)wlc_btc_params_get(wlc,
		BTC_FW_RSSI_THRESH_BLE);
	if (btc_rssi_low_thresh) {
		/* If low is 70, high will be 65, since thesholds stored
		 * as positive numbers
		 */
		btc_rssi_high_thresh = btc_rssi_low_thresh - 5;
		retval = rssi + btc_rssi_low_thresh;
		if (retval < 0) {
			return retval;
		}
		retval = rssi + btc_rssi_high_thresh;
		if (retval > 0) {
			return retval;
		}
	}
	return 0;
}

/*
This function is called by AMPDU Rx to get modified Rx aggregation size.
*/
uint8 wlc_btcx_get_ba_rx_wsize(wlc_info_t *wlc)
{
	if (BAND_2G(wlc->band->bandtype)) {
		if (wlc->btch->rxagg_resized && wlc->btch->rxagg_size) {
			return wlc->btch->rxagg_size;
		}
	}
	return 0;
}

/* Function to update GCI bits for WLAN in 2G and 5G band */
void
wlc_btcx_upd_gci_chanspec_indications(wlc_info_t *wlc)
{
#ifdef BCMECICOEX
	si_t *sih = wlc->pub->sih;
	int gci_val =  GCI_WL_RESET_2G_UP_INFO | GCI_WL_RESET_5G_UP_INFO;

	if (wlc->pub->up) {
		if (CHSPEC_IS2G(wlc->chanspec)) {
			gci_val |=  GCI_WL_2G_UP_INFO;
		} else if (CHSPEC_IS5G(wlc->chanspec)) {
			gci_val |=  GCI_WL_5G_UP_INFO;
		}
	}

	/* Update 5G & 2G chanspec GCI bits (bit 34 and 35 respectively) */
	si_gci_direct(sih, GCI_OFFSETOF(sih, gci_control_1),
		GCI_WL_2G_UP_INFO | GCI_WL_5G_UP_INFO,
		GCI_WL_2G_UP_INFO | GCI_WL_5G_UP_INFO);

	si_gci_direct(sih, GCI_OFFSETOF(sih, gci_output[1]),
		GCI_WL_2G_UP_INFO | GCI_WL_5G_UP_INFO,
		gci_val);
#endif /* BCMECICOEX */
}

/* Function to indicate WLAN active in 5G channel.
 * Whether associated in 5G or 5G part of _UNSUPP sequence.
 */
void
wlc_btcx_active_in_5g(wlc_info_t *wlc)
{
#ifdef BCMECICOEX
	si_t *sih = wlc->pub->sih;
	bool set_gci_ind = FALSE;

	/* Indicate 5G active to BT by writing GCI (bit 57) as 1 */
	si_gci_direct(sih, GCI_OFFSETOF(sih, gci_control_1),
		GCI_WL_5G_ACTIVE_INFO, GCI_WL_5G_ACTIVE_INFO);

	if (set_gci_ind == FALSE) {
		int i;
		wlc_bsscfg_t *cfg;
		FOR_ALL_UP_BSS(wlc, i, cfg) {
			if (CHSPEC_IS5G(cfg->current_bss->chanspec)) {
				if ((BSSCFG_AP(cfg) && wlc_bss_assocscb_getcnt(cfg->wlc, cfg)) ||
					BSSCFG_INFRA_STA(cfg)) {
					set_gci_ind = TRUE;
					break;
				}
			}
		}
	}

	if (set_gci_ind) {
		si_gci_direct(sih, GCI_OFFSETOF(sih, gci_output[1]),
			GCI_WL_5G_ACTIVE_INFO, GCI_WL_5G_ACTIVE_INFO);
	} else {
		si_gci_direct(sih, GCI_OFFSETOF(sih, gci_output[1]),
			GCI_WL_5G_ACTIVE_INFO, GCI_WL_RESET_5G_ACTIVE_INFO);
	}
#endif /* BCMECICOEX */
}

bool
wlc_btc_mode_not_parallel(int btc_mode)
{
	return (btc_mode && (btc_mode != WL_BTC_PARALLEL));
}

static void
wlc_btcx_rx_ba_window_modify(wlc_info_t *wlc, bool *rx_agg)
{
	uint8 window_sz;
	if (!wlc->btch->rxagg_resized) {

		/* For periodic tasks */
		if (wlc->btch->bth_period) {
			if (wlc->btch->bth_period >= BT_AMPDU_RESIZE_THRESH) {
				window_sz = (uint8) wlc_bmac_btc_params_get(wlc->hw,
						BTC_FW_AGG_SIZE_HIGH);
			} else {
				window_sz = (uint8) wlc_bmac_btc_params_get(wlc->hw,
						BTC_FW_AGG_SIZE_LOW);
			}
		} else { /* For Non-periodic tasks */
			window_sz = (uint8) wlc_bmac_btc_params_get(wlc->hw,
					BTC_FW_AGG_SIZE_HIGH);
		}
		if (!window_sz) {
			*rx_agg = FALSE;
		}
		else {
			/* To modify Rx agg size, turn off agg
			 * which will result in the other side
			 * sending BA Request. The new size will
			 * be indicated at that time
			 */
			wlc_ampdu_agg_state_update_rx_all(wlc, OFF);

			/* New size will be set when BA request
			 * is received
			 */
			wlc->btch->rxagg_resized = TRUE;
			wlc->btch->rxagg_size = window_sz;
			*rx_agg = TRUE;
			WL_INFORM(("BTCX: Resize Rx agg: %d\n",
				window_sz));
		}
	}
}

static void
wlc_btcx_rx_ba_window_reset(wlc_info_t *wlc)
{
	wlc->btch->rxagg_resized = FALSE;
	wlc->btch->rxagg_size = 0;
}

void
wlc_btcx_watchdog(void *arg)
{
	wlc_btc_info_t *btc = (wlc_btc_info_t *)arg;
	wlc_info_t *wlc = (wlc_info_t *)btc->wlc;
	int btc_mode = wlc_btc_mode_get(wlc);

	if (!BTCX_ENAB(wlc->hw) || (btc_mode == WL_BTC_DISABLE)) {
		return;
	}

	wlc_btc_update_btrssi(btc);

	/* update critical BT state, only for 2G band */
	if (btc_mode) {
		if (BAND_2G(wlc->band->bandtype)) {
#if defined(STA) && defined(BTCX_PM0_IDLE_WAR)
			wlc_btc_pm_adjust(wlc, wlc->btch->bth_active);
#endif /* STA */

			/* enable protection in ucode */
			wlc_btc_set_ps_protection(wlc, wlc->primary_bsscfg); /* enable */
		}
		/* Sync ECI info between WLAN and BT if we detect that BT has become active */
		if (btc->coex_mode == COEX_MODE_ECI) {
			if (wlc->clk) {
				bool prev_bth_active = btc->bth_active;
				wlc_btcx_read_btc_params(wlc);
				if (!prev_bth_active && btc->bth_active) {
					si_gci_exchange_eci_info(wlc->hw->sih, wlc->btch->mode);
				}
			} else {
				btc->bth_active = FALSE;
			}
		}
	}

	wlc_btc_update_sco_params(wlc);

	/* Adjust WL AMPDU settings based on BT/LTE COEX Profile */
	wlc_btcx_evaluate_agg_state(btc);
	wlc_btcx_ltecx_apply_agg_state(wlc);

	/* Enable long duration BLE Scan only if WLAN critical activity
	* is not ongoing. SCAN, Association, M4 handshake, P2P negotiation
	* roaming scan cases are covered.
	*/
	if (!(AS_IN_PROGRESS(wlc) || SCAN_IN_PROGRESS(wlc->scan)))
		wlc_btc_ble_grants_re_enable(wlc);
}

/* Check for association state of all the SCBs belonging to the BSS
* and enable the grants only if none of the SCB's are in ASSOCIATED
* but not AUTHORIZED state
*/
void
wlc_btc_ble_grants_re_enable(wlc_info_t *wlc)
{
	wlc_bsscfg_t *bsscfg;
	bool wait_for_authorized = FALSE;
	struct scb *scb;
	struct scb_iter scbiter;
	int idx;
	/* Loop through all the associated SCB's */
	FOREACH_AS_BSS(wlc, idx, bsscfg) {
		FOREACH_BSS_SCB(wlc->scbstate, &scbiter, bsscfg, scb) {
			if (SCB_ASSOCIATED(scb) && (bsscfg->wsec)&& !SCB_AUTHORIZED(scb)) {
				wait_for_authorized = TRUE;
				break;
			}
		}
	}
	if (wait_for_authorized == FALSE) {
		wlc_btc_ble_grants_enable(wlc->btch, TRUE);
	}
	/* reset the flag to grant BLE scans */
	wlc_btc_hflg(wlc, FALSE, 1<<C_BTCX_HFLG_BLE_GRANT_NBIT);
}

/* handle BTC related iovars */

static int
wlc_btc_doiovar(void *ctx, uint32 actionid,
	void *params, uint p_len, void *arg, uint len, uint val_size, struct wlc_if *wlcif)
{
	wlc_btc_info_t *btc = (wlc_btc_info_t *)ctx;
	wlc_info_t *wlc = (wlc_info_t *)btc->wlc;
	int32 int_val = 0;
	int32 int_val2 = 0;
	int32 *ret_int_ptr;
	int err = 0;

	BCM_REFERENCE(len);
	BCM_REFERENCE(val_size);
	BCM_REFERENCE(wlcif);

	if (p_len >= (int)sizeof(int_val))
		bcopy(params, &int_val, sizeof(int_val));

	if (p_len >= (int)sizeof(int_val) * 2)
		bcopy((void*)((uintptr)params + sizeof(int_val)), &int_val2, sizeof(int_val));

	/* convenience int ptr for 4-byte gets (requires int aligned arg) */
	ret_int_ptr = (int32 *)arg;

	switch (actionid) {

	case IOV_SVAL(IOV_BTC_FLAGS):
		err = wlc_btc_flags_idx_set(wlc, int_val, int_val2);
		break;

	case IOV_GVAL(IOV_BTC_FLAGS): {
		*ret_int_ptr = wlc_btc_flags_idx_get(wlc, int_val);
		break;
		}

	case IOV_SVAL(IOV_BTC_PARAMS):
		err = wlc_btc_params_set(wlc, int_val, int_val2);
		break;

	case IOV_GVAL(IOV_BTC_PARAMS):
		*ret_int_ptr = wlc_btc_params_get(wlc, int_val);
		break;

	case IOV_SVAL(IOV_BTC_MODE):
		err = wlc_btc_mode_set(wlc, int_val);
		break;

	case IOV_GVAL(IOV_BTC_MODE):
		*ret_int_ptr = wlc_btc_mode_get(wlc);
		break;

	case IOV_SVAL(IOV_BTC_WIRE):
		err = wlc_btc_wire_set(wlc, int_val);
		break;

	case IOV_GVAL(IOV_BTC_WIRE):
		*ret_int_ptr = wlc_btc_wire_get(wlc);
		break;

	case IOV_GVAL(IOV_BTC_SISO_ACK):
		*ret_int_ptr = wlc_btc_siso_ack_get(wlc);
		break;

	case IOV_GVAL(IOV_BTC_RXGAIN_THRESH):
		*ret_int_ptr = ((uint32)btc->restage_rxgain_on_rssi_thresh |
			((uint32)btc->restage_rxgain_off_rssi_thresh << 8));
		break;

	case IOV_SVAL(IOV_BTC_RXGAIN_THRESH):
		if (int_val == 0) {
			err = wlc_iovar_setint(wlc, "phy_btc_restage_rxgain", 0);
			if (err == BCME_OK) {
				btc->restage_rxgain_on_rssi_thresh = 0;
				btc->restage_rxgain_off_rssi_thresh = 0;
				btc->restage_rxgain_active = 0;
				WL_BTCPROF(("wl%d: BTC restage rxgain disabled\n", wlc->pub->unit));
			} else {
				err = BCME_NOTREADY;
			}
		} else {
			btc->restage_rxgain_on_rssi_thresh = (uint8)(int_val & 0xFF);
			btc->restage_rxgain_off_rssi_thresh = (uint8)((int_val >> 8) & 0xFF);
			WL_BTCPROF(("wl%d: BTC restage rxgain enabled\n", wlc->pub->unit));
		}
		WL_BTCPROF(("wl%d: BTC restage rxgain thresh ON: -%d, OFF -%d\n",
			wlc->pub->unit,
			btc->restage_rxgain_on_rssi_thresh,
			btc->restage_rxgain_off_rssi_thresh));
		break;

	case IOV_GVAL(IOV_BTC_RXGAIN_FORCE):
		*ret_int_ptr = btc->restage_rxgain_force;
		break;

	case IOV_SVAL(IOV_BTC_RXGAIN_FORCE):
		btc->restage_rxgain_force = int_val;
		break;

	case IOV_GVAL(IOV_BTC_RXGAIN_LEVEL):
		*ret_int_ptr = btc->restage_rxgain_level;
		break;

	case IOV_SVAL(IOV_BTC_RXGAIN_LEVEL):
		btc->restage_rxgain_level = int_val;
		if (btc->restage_rxgain_active) {
			if ((err = wlc_iovar_setint(wlc, "phy_btc_restage_rxgain",
				btc->restage_rxgain_level)) != BCME_OK) {
				/* Need to apply new level on next update */
				btc->restage_rxgain_active = 0;
				err = BCME_NOTREADY;
			}
			WL_BTCPROF(("wl%d: set BTC rxgain level %d (active %d)\n",
				wlc->pub->unit,
				btc->restage_rxgain_level,
				btc->restage_rxgain_active));
		}
		break;

#ifdef WLBTCPROF_EXT
	case IOV_SVAL(IOV_BTC_BTRSSI_THRESH):
#ifdef WLBTCPROF
		wlc_btc_profile_set(wlc, int_val, IOV_BTC_BTRSSI_THRESH);
#endif /* WLBTCPROF */
		btc->prot_btrssi_thresh = (uint8)int_val;
		break;

	case IOV_SVAL(IOV_BTC_BTRSSI_HYST):
#ifdef WLBTCPROF
		wlc_btc_profile_set(wlc, int_val, IOV_BTC_BTRSSI_HYST);
#endif /* WLBTCPROF */
		btc->btrssi_hyst = (uint8)int_val;
		break;

	case IOV_SVAL(IOV_BTC_WLRSSI_HYST):
#ifdef WLBTCPROF
		wlc_btc_profile_set(wlc, int_val, IOV_BTC_WLRSSI_HYST);
#endif /* WLBTCPROF */
		btc->wlrssi_hyst = (uint8)int_val;
		break;

	case IOV_SVAL(IOV_BTC_WLRSSI_THRESH):
#ifdef WLBTCPROF
		wlc_btc_profile_set(wlc, int_val, IOV_BTC_WLRSSI_THRESH);
#endif /* WLBTCPROF */
		err = wlc_btc_params_set(wlc, (M_BTCX_PROT_RSSI_THRESH_OFFSET(wlc) >> 1), int_val);
		break;
#endif /* WLBTCPROF_EXT */

	case IOV_GVAL(IOV_BTC_STATUS):
		*ret_int_ptr = wlc_btcx_get_btc_status(wlc);
		break;
	case IOV_GVAL(IOV_BTC_BLE_GRANTS):
		*ret_int_ptr = btc->ble_grants;
		break;
	case IOV_SVAL(IOV_BTC_BLE_GRANTS):
		btc->ble_grants = (bool)int_val;
		break;
#ifdef STA
#ifdef WLBTCPROF
	case IOV_GVAL(IOV_BTC_SELECT_PROFILE):
		err = wlc_btcx_select_profile_get(wlc, arg, len);
		break;

	case IOV_SVAL(IOV_BTC_SELECT_PROFILE):
		err = wlc_btcx_select_profile_set(wlc, arg, len);
		break;
#endif /* WLBTCPROF */
#endif /* STA */

	case IOV_GVAL(IOV_BTC_DYAGG):
		*ret_int_ptr = btc->dyagg;
		break;

	case IOV_SVAL(IOV_BTC_DYAGG):
		btc->dyagg = (int8)int_val;
		break;

	case IOV_GVAL(IOV_BTC_BTRSSI_AVG):
		*ret_int_ptr = btc->bt_rssi;
		break;

	case IOV_SVAL(IOV_BTC_BTRSSI_AVG):
		if (int_val == 0) {
			wlc_btc_reset_btrssi(wlc->btch);
		}
		break;

	case IOV_SVAL(IOV_BTC_TASK):
		err = wlc_btc_task_set(wlc, int_val);
		break;
	case IOV_GVAL(IOV_BTC_TASK):
		*ret_int_ptr = wlc_btc_task_get(wlc);
		break;

	case IOV_SVAL(IOV_BTC_BT_GPIO):
		if (int_val && int_val <= BOARD_GPIO_SW_MAX_VAL) {
			btc->btc_bt_gpio = (uint8)int_val;
		} else {
			err = BCME_RANGE;
		}
		break;
	case IOV_GVAL(IOV_BTC_BT_GPIO):
		*ret_int_ptr = btc->btc_bt_gpio;
		break;

	case IOV_SVAL(IOV_BTC_STAT_GPIO):
		if (int_val && int_val <= BOARD_GPIO_SW_MAX_VAL) {
			btc->btc_stat_gpio = (uint8)int_val;
		} else {
			err = BCME_RANGE;
		}
		break;
	case IOV_GVAL(IOV_BTC_STAT_GPIO):
		*ret_int_ptr = btc->btc_stat_gpio;
		break;

	case IOV_SVAL(IOV_BTC_WLAN_GPIO):
		if (int_val && int_val <= BOARD_GPIO_SW_MAX_VAL) {
			btc->btc_wlan_gpio = (uint8)int_val;
		} else {
			err = BCME_RANGE;
		}
		break;
	case IOV_GVAL(IOV_BTC_WLAN_GPIO):
		*ret_int_ptr = btc->btc_wlan_gpio;
		break;

	default:
		err = BCME_UNSUPPORTED;
	}
	return err;
}

/* E.g., To set BTCX_HFLG_SKIPLMP, wlc_btc_hflg(wlc, 1, BTCX_HFLG_SKIPLMP) */
void
wlc_btc_hflg(wlc_info_t *wlc, bool set, uint16 val)
{
	uint16 btc_hflg;

	if (!wlc->clk)
		return;

	btc_hflg = wlc_bmac_read_shm(wlc->hw, M_BTCX_HOST_FLAGS(wlc));

	if (set)
		btc_hflg |= val;
	else
		btc_hflg &= ~val;

	wlc_bmac_write_shm(wlc->hw, M_BTCX_HOST_FLAGS(wlc), btc_hflg);
}

uint32
wlc_btcx_get_btc_status(wlc_info_t *wlc)
{
	uint32 status = 0;
	uint16 mhf1 = wlc_mhf_get(wlc, MHF1, WLC_BAND_AUTO);
	uint16 mhf3 = wlc_mhf_get(wlc, MHF3, WLC_BAND_AUTO);
	uint16 mhf5 = wlc_mhf_get(wlc, MHF5, WLC_BAND_AUTO);
	uint16 btc_hf = (uint16)wlc_btc_params_get(wlc, M_BTCX_HOST_FLAGS_OFFSET(wlc)/2);
	wlc_btc_info_t *btch = wlc->btch;

	/* if driver or core are down, makes no sense to update stats */
	if (!wlc->pub->up || !wlc->clk) {
	/* d11core asleep, so return 0, which is appropriate value for core-asleep */
		return FALSE;
	}

	status = (((mhf1 & MHF1_BTCOEXIST) ? 1 << BTCX_STATUS_BTC_ENABLE_SHIFT : 0) |
			((mhf3 & MHF3_BTCX_ACTIVE_PROT) ? 1 << BTCX_STATUS_ACT_PROT_SHIFT : 0) |
			((btch->siso_ack) ? 1 << BTCX_STATUS_SISO_ACK_SHIFT : 0) |
			((mhf3 & MHF3_BTCX_PS_PROTECT) ? 1 << BTCX_STATUS_PS_PROT_SHIFT : 0) |
			((btc_hf & BTCX_HFLG_DYAGG) ? 1 << BTCX_STATUS_DYN_AGG_SHIFT : 0) |
			((btc_hf & BTCX_HFLG_ANT2WL) ? 1 << BTCX_STATUS_ANT_WLAN_SHIFT : 0) |
			((mhf5 & MHF5_BTCX_DEFANT) ? 1 << BTCX_STATUS_DEFANT_SHIFT : 0));

	return status;
}

/* This function enables/disables long duration BLE grants */
void
wlc_btc_ble_grants_enable(wlc_btc_info_t *btc, bool on)
{
	wlc_info_t *wlc = btc->wlc;
	uint16 grant_thresh;

	/* read current large duration BLE grant threshold */
	grant_thresh = wlc_bmac_read_shm(wlc->hw, M_BTCX_BLE_SCAN_GRANT_THRESH(wlc));

	/* enable BLE grants only if not disabled using IOVAR */
	if (!btc->ble_grants && on)
		on = FALSE;

	if (on && (grant_thresh == BTC_BLE_GRANTS_DISABLE)) {
		/* Restore threshold and enable long duration BLE grants */
		wlc_bmac_write_shm(wlc->hw, M_BTCX_BLE_SCAN_GRANT_THRESH(wlc),
			btc->ble_hi_thres);
	} else if (!on && (grant_thresh != BTC_BLE_GRANTS_DISABLE)) {
		/* Save long duration BLE grant threshold */
		btc->ble_hi_thres = grant_thresh;
		/* Override threshold and disable long duration BLE grants */
		wlc_bmac_write_shm(wlc->hw, M_BTCX_BLE_SCAN_GRANT_THRESH(wlc),
			BTC_BLE_GRANTS_DISABLE);
	}
}

/* Read bt rssi from shm and do moving average */
static void
wlc_btc_update_btrssi(wlc_btc_info_t *btc)
{
	wlc_info_t *wlc = btc->wlc;
	uint16 btrssi_shm;
	int16 btrssi_avg = 0;
	int8 cur_rssi = 0, old_rssi;

	if (!btc->bth_active) {
		wlc_btc_reset_btrssi(btc);
		return;
	}

	/* read btrssi idx from shm */
	btrssi_shm = wlc_bmac_read_shm(wlc->hw, M_BTCX_RSSI(wlc));

	if (btrssi_shm) {
		/* clear shm because ucode keeps max btrssi idx */
		wlc_bmac_write_shm(wlc->hw, M_BTCX_RSSI(wlc), 0);

		/* actual btrssi = -1 x (btrssi x BT_RSSI_STEP + BT_RSSI_OFFSET) */
		cur_rssi = (-1) * (int8)(btrssi_shm * BTC_BTRSSI_STEP + BTC_BTRSSI_OFFSET);

		/* # of samples max out at btrssi_maxsamp */
		if (btc->btrssi_cnt < btc->btrssi_maxsamp)
			btc->btrssi_cnt++;

		/* accumulate & calc moving average */
		old_rssi = btc->btrssi_sample[btc->btrssi_idx];
		btc->btrssi_sample[btc->btrssi_idx] = cur_rssi;
		/* sum = -old one, +new  */
		btc->btrssi_sum = btc->btrssi_sum - old_rssi + cur_rssi;
		ASSERT(btc->btrssi_cnt);
		btrssi_avg = btc->btrssi_sum / btc->btrssi_cnt;

		btc->btrssi_idx = MODINC_POW2(btc->btrssi_idx, btc->btrssi_maxsamp);

		if (btc->btrssi_cnt < btc->btrssi_minsamp) {
			btc->bt_rssi = BTC_BTRSSI_INVALID;
			return;
		}

		btc->bt_rssi = (int8)btrssi_avg;
	}
}

static void
wlc_btc_reset_btrssi(wlc_btc_info_t *btc)
{
	memset(btc->btrssi_sample, 0, sizeof(int8)*BTC_BTRSSI_MAX_SAMP);
	btc->btrssi_cnt = 0;
	btc->btrssi_idx = 0;
	btc->btrssi_sum = 0;
	btc->bt_rssi = BTC_BTRSSI_INVALID;
}
