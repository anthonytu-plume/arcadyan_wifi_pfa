/*
 * Code that controls the antenna/core/chain
 * Broadcom 802.11bang Networking Device Driver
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
 * $Id: wlc_stf.h 879349 2026-09-21 08:19:32Z $
 */

#ifndef _wlc_stf_h_
#define _wlc_stf_h_

#include <wlc_types.h>

#define AUTO_SPATIAL_EXPANSION	-1
#define MIN_SPATIAL_EXPANSION	0
#define MAX_SPATIAL_EXPANSION	1

#define PWRTHROTTLE_CHAIN	1
#define PWRTHROTTLE_DUTY_CYCLE	2

/* bit0: no txchain downgrade in thermal throttle */
#define THERMAL_THROTTLE_BYPASS_TXCHAIN   (1 << 0)

enum txcore_index {
	CCK_IDX = 0,	/* CCK txcore index */
	OFDM_IDX,
	NSTS1_IDX,
	NSTS2_IDX,
	NSTS3_IDX,
	NSTS4_IDX,
	MAX_CORE_IDX
};

#define ONE_CHAIN_CORE0             0x1
#define ONE_CHAIN_CORE1             0x2

#define WLC_TXCHAIN_ID_USR		0 /* user setting */
#define WLC_TXCHAIN_ID_TEMPSENSE	1 /* chain mask for temperature sensor */
#define WLC_TXCHAIN_ID_PWRTHROTTLE	2 /* chain mask for pwr throttle feature for 43224 board */
#define WLC_TXCHAIN_ID_PWR_LIMIT	3 /* chain mask for tx power offsets */
#define WLC_TXCHAIN_ID_BTCOEX		4 /* chain mask for BT coex */
#define WLC_TXCHAIN_ID_MWS		5 /* chain mask for mws */
#define WLC_TXCHAIN_ID_COUNT		6 /* number of txchain_subval masks */

#ifdef WL_EAP_MCLX_MODE
/* Definitions for available active chains per band for MCLX mode.
 * The mclx cards have hardware that only allows:
 * 2.4G and 5G on chains 0 and 1, and 6G on chains 2 and 3.
 */
#define MCLX_MODE_2G5G_CHAIN		0x3
#define MCLX_MODE_6G_CHAIN		0xc
#endif /* WL_EAP_MCLX_MODE */

#define MWS_ANTMAP_DEFAULT	0
#define WL_STF_CONFIG_CHAINS_DISABLED -1
#define WL_STF_CHAINS_NOT_CONFIGURED -1

#if defined(WL_EAP_AP) && defined(WLOLPC)
#define WLC_BCNPRS_MIN_TXPWR	-32 /* Min txpwr for beacon and probe response in dBm */
#else
#define WLC_BCNPRS_MIN_TXPWR	10 /* Min txpwr for beacon and probe response in dBm */
#endif /* WL_EAP_AP && WLOLPC */

/** Cubby pertaining to a particular remote node */
#define STF_SCB_CUBBY(stf, scb) \
	((wlc_stf_scb_cubby_t *)SCB_CUBBY((scb), (stf)->scbh_cubby))

#define WLC_STF_GET_SCB_MIMOPS_ENAB(stf, scb) \
	(STF_SCB_CUBBY((stf), (scb))->mimops_enabled)

#define WLC_STF_GET_SCB_MIMOPS_RTS_ENAB(stf, scb) \
	(STF_SCB_CUBBY((stf), (scb))->mimops_rtsmode)

/** READ ONLY. public properties pertaining to a particular remote node ('scb cubby') */
typedef struct wlc_stf_scb_cubby {
	/* fields are READ ONLY */
	bool mimops_enabled;	/**< cached state: a mimo ps mode is enabled */
	bool mimops_rtsmode;	/**< cached state: TRUE=RTS mimo, FALSE=no mimo */
	/* above READ ONLY */
} wlc_stf_scb_cubby_t;

/** HW configuration from nvram/srom */
typedef struct {
	uint8	hw_txchain_cap_bmp;
	uint8	hw_rxchain_cap_bmp;
	uint8	sw_txchain_bmp;
	uint8	sw_rxchain_bmp;
	bool	sr13_en_sw_txrxchain_mask;
	bool	core3_p1c;
	uint8	srom_txchain_bmp;
	uint8	srom_rxchain_bmp;
} wlc_stf_srom_params_t;

/** anything affects the single/dual/.. streams/antenna operation */
struct wlc_stf {
	wlc_info_t  *wlc;
	uint16	cfgh_seccubby;		/**< BSSCFG cubby handle */
	uint16	scbh_cubby;	/**< SCB cubby handle (pertaining to a particular remote node) */
	uint8	hw_txchain_bmp;		/**< HW txchain bitmap cfg */
	uint8	txchain_bmp;		/**< txchain bitmap being used */
	uint8	op_txstreams;		/**< number of operating txchains being used */
	uint8	downgraded_op_txstreams;	/**< number of downgraded Tx operating streams */
	uint8	txstreams;		/**< number of txchains being used */

	uint8	hw_rxchain_bmp;		/**< HW rxchain bitmap cfg */
	uint8	op_rxstreams;		/**< number of operating rxchains being used */
	uint8	rxchain_bmp;		/**< rxchain bitmap being used */
	uint8	rxstreams;		/**< number of rxchains being used */

	int8	txant;			/**< userTx antenna setting */
	uint16	phytxant;		/**< phyTx antenna setting in txheader */

	uint8	ss_opmode;		/**< singlestream Operational mode, 0:siso; 1:cdd */
	bool	ss_algosel_auto;	/**< if TRUE, use wlc->stf->ss_algo_channel; */
					/* else use wlc->band->stf->ss_mode_band; */
	uint16	ss_algo_channel; /**< ss based on per-channel algo: 0: SISO, 1: CDD 2: STBC */
	uint8   no_cddstbc;		/**< stf override, 1: no CDD (or STBC) allowed */

	int8	ldpc;			/**< ON/OFF ldpc RX supported */
	int8	ldpc_tx;		/**< AUTO/ON/OFF ldpc TX supported */
	uint8	txcore[MAX_CORE_IDX][2];	/**< core bitmaps for each Nsts */
	uint8	txcore_override[MAX_CORE_IDX];	/**< override of txcore bitmaps for Nsts */
	int8	spatialpolicy;
	int8	spatialpolicy_pending;
	uint16	shmem_base;
	ppr_t	*txpwr_ctl;
	ppr_ru_t	*ru_txpwr_ctl;

	bool	tempsense_disable;	/**< disable periodic tempsense check */
	uint	tempsense_period;	/**< period to poll tempsense */
	uint	tempsense_lasttime;
	uint8   siso_tx;		/**< use SISO and limit rates to MSC 0-7 */

	uint8	throttle_state;		/**< hwpwr/temp throttle state */
	uint8   tx_duty_cycle_pwr;	/**< maximum allowed duty cycle under pwr throttle */
	uint16	tx_duty_cycle_ofdm;	/**< maximum allowed duty cycle for OFDM */
	uint16	tx_duty_cycle_cck;	/**< maximum allowed duty cycle for CCK */
	uint8	pwr_throttle_mask;	/**< core to enable/disable with thermal throttle kick in */
	uint8	txchain_pending_bmp;	/**< pending bitmap for txchain */
	uint8	txchain_subval[WLC_TXCHAIN_ID_COUNT];	/**< set of txchain enable masks */
	int8	spatial_mode_config[SPATIAL_MODE_MAX_IDX]; /**< setting for each band or sub-band */
	wl_txchain_pwr_offsets_t txchain_pwr_offsets;
	int8	onechain;		/**< disable 1 TX/RX */
	uint16	shm_rt_txpwroff_pos;

	uint16	tx_duty_cycle_ofdm_40_5g;	/**< max allowed duty cycle for 5g 40Mhz OFDM */
	uint16	tx_duty_cycle_thresh_40_5g;	/* max rate in 500K to apply 5g 40Mhz duty cycle */
	uint16	tx_duty_cycle_ofdm_80_5g;	/**< max allowed duty cycle for 5g 40Mhz OFDM */
	uint16	tx_duty_cycle_thresh_80_5g;	/* max rate in 500K to apply 5g 40Mhz duty cycle */

	/* used by OLPC to register for callback if stored stf state */
	/* changes during phy calibration */
	wlc_stf_txchain_evt_notify txchain_perrate_state_modify;
	uint8	max_offset;
	/* Country code allows txbf */
	uint8	allow_txbf;
	uint8   tx_duty_cycle_thermal;  /**< maximum allowed duty cycle under thermal throttle */
	uint8   txstream_value;
	uint8	hw_txchain_cap_bmp;	/**< copy of the nvram for reuse while upgrade/downgrade */
	uint8	hw_rxchain_cap_bmp;	/**< copy of the nvram for reuse while upgrade/downgrade */
	uint8	coremask_override;
	uint8	srom_txchain_bmp;
	uint8	srom_rxchain_bmp;

	uint8	mimops_mode;		/** local node advertized sm power save support */
	uint8	tx_duty_cycle_max;	/**< maximum allowed duty cycle */

	/* sw tx/rx chain params */
	uint8  sw_txchain_mask;
	uint8  sw_rxchain_mask;
	bool   sr13_en_sw_txrxchain_mask;      /* Enable/disable bit for sw chain mask */
	uint8  pending_opstreams;	/* pending op_txstreams setting */
	bool   no_rate_init_yet;	/* to delay ratesel init */
	uint8  mclx_2g5g_txchain_mask;	/* MCLX mode user restricted chain masks */
	uint8  mclx_2g5g_rxchain_mask;
	uint8  mclx_6g_txchain_mask;
	uint8  mclx_6g_rxchain_mask;

	/* extra back off power for bcn/prs */
	uint8	bcnprs_txpwr_offset;	/* user specified txpwr for bcn/prs in dB */

	/* features set for thermal throttle */
	uint32   thermal_throttle_features;
	bool     core3_p1c; /* +1 core chain mask */

	/* Spatial Reuse Parameter Set */
	uint16	srg_bssclr_bmp[4];
	uint16	srg_pbssid_bmp[4];
	bool  psd_limit_indicator;	/**< PSD limit indicator flag */

	/* Max RL with AFC and AFC limit type */
	int8 afc_max_pwr;
	uint8 afc_limit_type; // WL_AFC_LIMIT_TYPE_xxx enum

	/* To support data transmission when the ap is on excursion channel. */
	bw_txpwr_t last_home_txpwrs;
	bw_txpwr_t last_home_txpwrs_sdm;

	/*
	 * When non-NULL, wlc_bmac_stf_set_rateset_shm_offset() records every
	 * (addr, val) pair it writes into this buffer before committing to SHM.
	 * Armed/disarmed by wlc_bmac_stf_capture_shm_{begin,end}(); cleared to
	 * NULL after capture so normal writes are never intercepted.
	 * The pointer is void* to avoid pulling phy_stf_shm_cache_t into this
	 * header - callers cast via wlapi_bmac_stf_capture_shm_begin/end.
	 */
	void	*stf_shm_capture;	/* phy_stf_shm_cache_t* or NULL */
};

extern int wlc_stf_attach(wlc_info_t* wlc);
extern void wlc_stf_detach(wlc_info_t* wlc);
extern void wlc_stf_chain_init(wlc_info_t *wlc);
extern void wlc_stf_txchain_bmp_set_complete(wlc_info_t *wlc);
#ifdef WL11AC
extern void wlc_stf_chanspec_upd(wlc_info_t *wlc);
#endif /* WL11AC */
extern void wlc_stf_tempsense_upd(wlc_info_t *wlc);
extern void wlc_stf_ss_algo_channel_get(wlc_info_t *wlc, uint16 *ss_algo_channel,
	chanspec_t chanspec);
extern void wlc_stf_ss_update(wlc_info_t *wlc, wlcband_t *band);
extern void wlc_stf_phy_txant_upd(wlc_info_t *wlc);
extern int wlc_stf_txchain_bmp_set(wlc_info_t* wlc, uint8 txchain_bmp, bool force, uint16 id);
extern int wlc_stf_rxchain_bmp_set(wlc_info_t* wlc, uint8 rxchain_bmp, bool update);
extern bool wlc_stf_rxchain_ishwdef(wlc_info_t* wlc);
extern bool wlc_stf_txchain_ishwdef(wlc_info_t* wlc);
extern bool wlc_stf_stbc_rx_cap_set(wlc_info_t* wlc, uint8 stbc_rx_support_cap);
extern wl_tx_chains_t wlc_stf_txchain_cnt_get(wlc_info_t *wlc, ratespec_t rspec);
extern uint8 wlc_stf_txcore_bmp_get(wlc_info_t *wlc, ratespec_t rspec);
extern void wlc_stf_spatialpolicy_set_complete(wlc_info_t *wlc);
extern void wlc_stf_txcore_shmem_write(wlc_info_t *wlc, bool forcewr);
extern int wlc_stf_get_power_offset_per_ratespec(wlc_info_t *wlc, ratespec_t rspec, uint8 *offset,
	wl_tx_chains_t txbf_chains);
extern int wlc_stf_get_rspec_bw_pwrs(wlc_info_t *wlc, chanspec_t chanspec, ratespec_t rspec,
	bw_txpwr_t* pwrs, wl_tx_chains_t txbf_chains);
extern int wlc_stf_get_rspec_bw_sdm_pwrs(wlc_info_t *wlc, chanspec_t chanspec, ratespec_t rspec,
	bw_txpwr_t* pwrs);
extern int wlc_stf_duty_cycle_set(wlc_info_t *wlc, int duty_cycle, bool isOFDM, bool writeToShm);
extern void wlc_stf_rxtxchain_bmp_set(wlc_info_t *wlc, uint8 active_chains);
#ifdef RXCHAIN_PWRSAVE
extern uint8 wlc_stf_enter_rxchain_pwrsave(wlc_info_t *wlc);
extern void wlc_stf_exit_rxchain_pwrsave(wlc_info_t *wlc, uint8 ht_cap_rx_stbc);
extern int wlc_stf_rxstreams_get(wlc_info_t* wlc);
#else /* RXCHAIN_PWRSAVE */
#define wlc_stf_rxstreams_get(wlc) (wlc)->stf->rxstreams
#endif /* RXCHAIN_PWRSAVE */

extern void wlc_stf_phy_txant_upd(wlc_info_t *wlc);
extern void wlc_stf_phy_chain_calc(wlc_info_t *wlc);
extern uint16 wlc_stf_d11hdrs_phyctl_txant(wlc_info_t *wlc, ratespec_t rspec);
extern void wlc_update_txppr_offset(wlc_info_t *wlc, ppr_t *txpwr, ppr_ru_t *ru_txpwr);
extern void wlc_stf_refresh_txpwr_ctl(wlc_info_t *wlc, ppr_t *txpwr,
	ppr_ru_t *ru_txpwr);
extern int wlc_stf_spatial_policy_set(wlc_info_t *wlc, int8 spatial_policy);
extern int8 wlc_stf_spatial_policy_get(wlc_info_t *wlc);
extern int8 wlc_stf_stbc_tx_get(wlc_info_t* wlc);

typedef uint16 wlc_stf_txchain_st;
extern void wlc_stf_txchain_get_perrate_state(wlc_info_t *wlc, wlc_stf_txchain_st *state,
	wlc_stf_txchain_evt_notify func);
extern void
wlc_stf_txchain_restore_perrate_state(wlc_info_t *wlc, wlc_stf_txchain_st *state);
extern bool wlc_stf_saved_state_is_consistent(wlc_info_t *wlc, wlc_stf_txchain_st *state);
#ifdef WL_BEAMFORMING
extern void wlc_stf_set_txbf(wlc_info_t *wlc, bool enable);
#endif
#ifdef POWER_LIMITS_PRECALC
extern int wlc_stf_txchain_pwr_offset_set(wlc_info_t *wlc, wl_txchain_pwr_offsets_t *offsets);
#endif
#if defined(WL_EXPORT_CURPOWER)
int8 get_pwr_from_targets(wlc_info_t *wlc, ratespec_t rspec, ppr_t *txpwr);
#endif /* WL_EXPORT_CURPOWER */
extern void BCMATTACHFN(wlc_stf_phy_chain_calc_set)(wlc_info_t *wlc);
extern int BCMATTACHFN(wlc_stf_srom_params)(wlc_hw_info_t *wlc_hw, char *vars,
	wlc_stf_srom_params_t *params);

#define NAP_RSSI_DELTA          3       /* hysteresis rssi delta */
#define NAP_DISABLE_RSSI		-80		/* RSSI to disable NAP */

#ifdef WL_MODESW
extern int wlc_stf_set_optxrxstreams(wlc_info_t *wlc, uint8 new_streams);
extern void wlc_stf_op_txrxstreams_complete(wlc_info_t *wlc);
#endif /* WL_MODESW */

void wlc_stf_set_cfg_mimops_PM(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, uint8 v);
void wlc_stf_mimops_action_send(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, uint8 mimops_mode);
int wlc_stf_send_action_mimops(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, uint8 mimops_mode);
void wlc_stf_mimops_cap_update(wlc_info_t *wlc, uint8 mimops_mode);
bool BCMWATCHDOG(wlc_stf_is_scb_dynamic_smps)(wlc_info_t *wlc, struct scb *scb);
bool wlc_stf_mimops_on_info_received(wlc_info_t *wlc, struct scb *scb, bool reinit_ratesel,
					bool mimops_enabled, bool mimops_rtsmode);
#endif /* _wlc_stf_h_ */
