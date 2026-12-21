/*
 * Private SCAN info of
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
 * $Id: wlc_scan_priv.h 878920 2026-09-12 01:56:03Z $
 */

#ifndef _WLC_SCAN_PRIV_H_
#define _WLC_SCAN_PRIV_H_

#include <wlc_scan.h>

/* forward declarations */
typedef struct scan_info scan_info_t;

/**
 * Events that affect the scan state machine (scan_info->state)
 */
enum scan_event_e {
	SCAN_E_0_WLC_DOWN = 0,
	SCAN_E_1_DFS_TIMER_SCHEDULED = 1,	 /**< pause active scanning until timer expires */
	SCAN_E_2_PASSIVE_SCAN_REQUESTED = 2,
	/** timeslot for scan module has started and passive scan is requested */
	SCAN_E_3_MSCH_CBACK_SLOT_START_PAS = 3,
	/** timeslot for scan module has started and active scan is requested */
	SCAN_E_4_MSCH_CBACK_SLOT_START_ACT = 4,
	SCAN_E_5_MSCH_CBACK_SLOT_START_6G_RNR = 5, /**< same but for channel indicated by 6G RNR */
	SCAN_E_6_MSCH_CBACK_SLOT_START_6G_PSC = 6, /**< same but for channel indicated by 6G PSC */
	SCAN_E_7_MSCH_CBACK_SLOT_START_6G = 7,	/**< same but for non RNR/PSC 6G channel */
	SCAN_E_8_MSCH_CBACK_SLOT_END = 8,	/**< timeslot for scan module has ended */
	SCAN_E_9_MSCH_CBACK_REQ_END = 9,	/**< timeslot sched completed */
	SCAN_E_11_ABORT_SCAN = 11,		/**< user requested to abort the scan */
	SCAN_E_12_ABORT_COMPLETED = 12,		/**< user requested abort has completed */
	SCAN_E_13_TIMER_EXPIRED = 13,		/**< wlc_scantimer */
	SCAN_E_14_TIMER_EXPIRED1 = 14,		/**< wlc_scantimer - partial or full completion */
	SCAN_E_16_BCN_RCVD_ON_RADAR_CHAN = 16,	/**< proving that it is not a radar channel */
	SCAN_E_17_6G_PROBE_DELAY_REQ = 17,	/**< delaying active probing for x ms */
	SCAN_E_18_WATCHDOG_CALLED = 18,		/**< one second watchdog timer */
	SCAN_E_19_WLC_SCAN_CALLED = 19,		/**< function wlc_scan() was called */
	SCAN_E_20_SCANTIMER_CALLED = 20,
	SCAN_E_21_WLSCH_TSLOT_UNREGISTER = 21,
	SCAN_E_22_WLSCH_TSLOT_REGISTER = 22,
	SCAN_E_23_SCHED_BD_SCAN_CALLED = 23,	/**< function wlc_schedule_bd_scan() was called */
};

enum scan_state_e {
	WLC_SCAN_STATE_0_IDLE = 0,
	WLC_SCAN_STATE_1_SEND_PROBE = 1,
	WLC_SCAN_STATE_2_LISTEN = 2,
	WLC_SCAN_STATE_3_CHN_SCAN_DONE = 3,	/**< done for curr channel, not for total request */
	WLC_SCAN_STATE_4_PARTIAL = 4,
	WLC_SCAN_STATE_5_COMPLETE = 5,		/**< no more channels to scan */
	WLC_SCAN_STATE_6_ABORT = 6
};

enum scan_6g_chan_state_e {
	SCAN_6G_CHAN_NONE = 0,
	SCAN_6G_CHAN_IN_RNR_LIST = 1,
	SCAN_6G_CHAN_IN_RNR_20TU_SET = 2,
	SCAN_6G_CHAN_20TU_TO_PRBREQ = 3,
	SCAN_6G_CHAN_IS_PSC_WAIT_PRB_DELAY = 4,
	SCAN_6G_CHAN_PSC_WAIT_PRBDLY_TO_PRBREQ = 5,
	SCAN_6G_CHAN_IS_PSC_WAIT_FILS_DISC = 6,
	SCAN_6G_CHAN_PSC_FILSDISC_TO_PRBREQ = 7,
	SCAN_6G_CHAN_NON_RNR_WAIT_DISC = 8,
	SCAN_6G_CHAN_SEND_PROBE = 9
};

#define DISABLE_BD_SCAN_THRESHOLD 2 /* Nr of watchdog iterations without progress before disabling
				     * beacon delay scan.
				     */

/* Defines of bitmap type, which are used to identify the bands to be scanned: */
#define SCAN_BAND_2G		(1 << 0)
#define SCAN_BAND_5G		(1 << 1)
#define SCAN_BAND_6G		(1 << 2)

#define SCAN_INFO_NON_WILDCARD	0x00000001u
#define SCAN_INFO_WILDCARD	0x00000002u
#define SCAN_INFO_DFS_PARKED	0x00000004u

/* definition to support long listen dwell time under VSDB. unit is ms. */
#define SCAN_LONG_LISTEN_MAX_TIME_LIMIT                 5000u
#define SCAN_LONG_LISTEN_DWELL_TIME_THRESHOLD           512u
#define SCAN_LONG_LISTEN_BG_SCAN_HOME_TIME              110u
#define SCAN_LONG_LISTEN_BG_SCAN_PASSIVE_TIME           130u
#define SCAN_MARGIN_FROM_ONESHOT_TO_BG_PASSIVE          10u

/* For 6g two types of probing exist: */
enum scan_6g_probing_e {
	SCAN_6G_ACTIVE_PROBING = 0,
	SCAN_6G_PASSIVE_PROBING = 1
};

/* For 6g two types of channels lists exist: */
enum scan_6g_channels_e {
	SCAN_6G_RNR_CHANNELS		= 1,
	SCAN_6G_PSC_CHANNELS		= 2,
	SCAN_6G_ALL_CHANNELS		= 4
};

#define SHORT_SSID_LEN			4U

/* scantx_delayed_measurement_data_stru is used to implement delaying scan
 * channel measurements (noise, CCA) until after the scantx frame has been sent
 */
typedef struct scantx_delayed_measurement_data_stru {
	bcm_timer_t *scanTx_abort_timer;	/* timer for aborting scantx frame send acks */
	uint32 pkt_startTFS;			/* Holds 'start of frame' time stamp */
	int   measurement_channel;		/* If >0, measure this channel */
	int32 measurement_dwelltime;		/* If >0, measure CCA for this many msecs */

/* The WL_SCAN_TX_SENDFRAME_DIAGNOSTICS #define,used in
 * wlc_scantx_start_delayed_measurements(), adds debug/diagnostic code for timing
 * the scantx frame transmissions.  If defined - time the packets and debug data
 * is printed to the console, else packets are not timed.
 *
 * #define WL_SCAN_TX_SENDFRAME_DIAGNOSTICS
 *
 */
/* Following vars are for diagnostics only, for emperically timing the scantx
 * frame transmissions
 */
	int diag_timed_pkt_avg;
	int diag_timed_pkt_cnt;
	int diag_timed_pkt_min;
	int diag_timed_pkt_max;
} scantx_delayed_measurement_t;

#ifdef WL_SCAN_MEASUREMENT
typedef struct scan_meas {
	uint8	cn_flags;
	int8	scan_noise;
	bool	scan_cca_invalid;
	bool	scan_cca_not_started;
	uint32	scan_start_tsf_l;
	uint32	scan_start_tsf_h;
	uint32	scan_stop_tsf_l;
	uint32	scan_stop_tsf_h;

	uint32	scan_cca_dur;		/* TU, specified duration */
	uint32	scan_cca_idle;		/* idle carrier time reported by ucode */
	uint32	scan_cca_busy;		/* busy time */

	cca_ucode_counts_t scan_counts;
	cca_ucode_counts_t scan_last_counts;
	/* WL_SCAN_MEASUREMENT's custom scans can provide CCA statistics
	 * whether or not CCA_STATS is defined.  wlc_custom_scan_complete() uses
	 * the following for caching CCA data (in structures from
	 * wlc_cca.h) between different scans/phases
	 */
	uint32 cca_start_l;
	uint32 cca_end_l;
	wlc_congest_t scan_stats;
	uint32 channel_util_ucode;
	uint32 rx_util_ucode;
	uint32 tx_util_ucode;
} scan_meas_t;
#endif /* #ifdef WL_SCAN_MEASUREMENT */

#define WLC_SCAN_STATE_HIST_DEPTH	32	/** 32 entries deep */

struct wlc_scan_state_hist {
	const char *fn_name;
	enum scan_state_e from;
	enum scan_event_e ev;
	enum scan_state_e to;
};

struct scan_info {
	struct wlc_scan_info	*scan_pub;
	uint		unit;
	wlc_info_t	*wlc;
	osl_t		*osh;
	wlc_scandb_t	*sdb;
	uint		memsize;	/* allocated size of this structure (for freeing) */

	/* scan defaults */
	struct {
		uint16	unassoc_time;	/* dwell time per channel when unassociated */
		uint16	assoc_time;	/* dwell time per channel when associated */
		uint16	passive_time;	/* dwell time per channel for passive scanning */
		int8	nprobes;	/* number of probes per channel */
		int8	passive;	/* scan type: 1 -> passive, 0 -> active */
	} defaults;

	uint16		home_time;	/* dwell time for the home channel between channel scan */
	uint16		home_away_time; /* dwell time in away channels */
	uint32		bd_in_progress_duration;
	int		channel_idx;	/* index in chanspec_list of channel being scanned */
	/* scan times are in milliseconds */
	int8		pass;		/* current scan pass or scan state */
	int8		nprobes;	/* number of probes per channel */
	int8		npasses;	/* number of passes per channel */
	uint16		active_time;	/* dwell time per channel for active scanning */
	uint16		passive_time;	/* dwell time per channel for passive scanning */
	uint32		start_tsf;	/* TSF read from chip at start of channel scan */
	bcm_timer_t *timer;		/* timer for BSS scan operations */
	scancb_fn_t	cb;				/* function to call when scan is done */
	void		*cb_arg;		/* arg to cb fn */
	uint32		data_snoop;	/* 0 - Disable, 1 - Enable */
	int8		beacon_delay;	/* 0 - Disable, 1 - Enable */
	int8		nscantx;	/* Number of frames to transmit during scan */
	actcb_fn_t	act_tx;		/* function to call during scan */
	void		*act_tx_arg;	/* arg to tx fn */

	/* Following struct is to implement scantx frame delayed measurements:
	 * starting the channel measurements after the scantx frame has been sent
	 */
	scantx_delayed_measurement_t DM; /* DM=Delayed Measurements */
#ifdef WL_SCAN_MEASUREMENT
	bcm_timer_t	*scan_measure_cca_timer; /* timer for polling CCA complete */
	int8		*phy_noise_list;	/* noise right after tx */
	chanspec_t	*scan_chanspec_list_meas; /* channel list to scan */
	scan_meas_t	*sm;
	void		*meas_mem;		/**< Pointer to sm base address */
#ifdef BCM_HMO_SCMEAS
	uint32		sbtopcie_usr;	/* SBTOPCIE user setup for the HME memory */
#endif /* BCM_HMO_SCMEAS */
#endif /* WL_SCAN_MEASUREMENT */

	int		nssid;		/* number off ssids in the ssid list */
	wlc_ssid_t	*ssid_list;	/* ssids to look for in scan (could be dynamic) */
	wlc_ssid_t	*ssid_prealloc;	/* pointer to preallocated (non-dynamic) store */
	int		nssid_prealloc;	/* number of preallocated entries */

	int		n_short_ssid;		/* number of short ssids in the short ssid list */
	uint32		*short_ssid_list;	/* short ssids to look for in
						 * scan (could be dynamic)
						 */
	bool		excursion_active;
	wlc_bsscfg_t	*bsscfg;
	actcb_fn_t	act_cb;		/* function to call when scan is done */
	void		*act_cb_arg;	/* arg to cb fn */
	uint		wd_count;
	int		status;		/* deferred status */
	wl_pwr_scan_stats_t *scan_stats;	/* power stats for scan */

	wlc_bsscfg_t *scanmac_bsscfg;		/* scanmac bsscfg */
	wl_scanmac_config_t scanmac_config;	/* scanmac config */
	bool is_scanmac_config_updated;		/* config updated flag */

	struct ether_addr sa_override;		/* override source MAC */
	wlc_msch_req_handle_t	*msch_req_hdl;	/* hdl to msch request */
	chanspec_t	cur_scan_chanspec;	/* current scan channel spec */
	enum scan_state_e state;		/* Channel scheduler state */

	uint32		timeslot_id;
	bool		defer_probe;		/* OCE probe request deferral */
	bcm_notif_h	scan_start_h;		/* scan_start notifier handle. */

	uint8		scan_dfs_away_duration; /* On DFS home channel - max away time in ms */
	uint8		scan_dfs_auto_reduce;   /* Allow scan on DFS ch when active time/passive
						 * time is more than threshold by reducing time
						 */
	uint16		scan_dfs_min_dwell;     /* On DFS home ch - min dwell time in sec */
	uint64		prev_scan;		/* timestamp of previous scan */

	uint32		bandmask;		/* bitmask of bands to scan, SCAN_BAND... */
	int		channel_num;		/* length of chanspec_list */
	chanspec_t	chanspec_list[SCAN_MAX_CHANSPECS];	/* list of channels to scan */
	/* keep all these debugging related fields at the end */
#ifdef BCMDBG
	uint8		debug;
	uint8		test;
	bcm_timer_t	*test_timer;		/* timer for various tests */
	uint32		msch_start_tsf;		/* holds TSF for timing msched scanning */
#endif
	bool		prb_idle_on_6g_chan;	/* Probe IDLE time on 6g channel */
	enum scan_6g_chan_state_e state_6g_chan;
	enum scan_6g_probing_e    probing_6g;	/* Method of probing to use in 6G */
	enum scan_6g_channels_e   channels_6g;	/* Channels to scan in 6G */
#ifdef WL_SCAN_DFS_HOME
	int8            dfs_delay;   /* 0 - Disable, 1 - Enable */
#endif /* WL_SCAN_DFS_HOME */
	uint32		def_6g_scan_type;	/* 1 - RNR, 2 - PSC, 4 - FULL SCAN */
	uint32		flags;
#if defined(BCMDBG)
	struct wlc_scan_state_hist state_hist[WLC_SCAN_STATE_HIST_DEPTH];
	uint state_hist_w_idx;		/**< next state_hist[] index to write */
#endif
};

typedef struct scan_iter_params {
	wlc_bss_list_t *bss_list;	/* list on which cached items will be added */
	int merge;			/* if TRUE, merge cached entries with different timestamp
					 * to existing entries on bss_list
					 */
	uint current_ts;		/* timestamp of most recent cache additions */
} scan_iter_params_t;

#endif /* _WLC_SCAN_PRIV_H_ */
