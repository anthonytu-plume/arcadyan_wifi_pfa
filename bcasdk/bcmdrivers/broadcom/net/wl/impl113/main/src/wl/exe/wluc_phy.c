/*
 * wl phy command module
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
 * $Id: wluc_phy.c 880763 2026-10-19 01:25:06Z $
 */

#include <wlioctl.h>

#if	defined(DONGLEBUILD)
#include <typedefs.h>
#include <osl.h>
#endif

#include <bcmutils.h>
#include <bcmendian.h>
#include <bcmwifi_rspec.h>
#include <bcmsrom_fmt.h>
#include <bcmsrom_tbl.h>
#include <bcmdevs.h>
#include "wlu_common.h"
#include "wlu.h"
#include <miniopt.h>

#ifndef WL_PHY_TEMPSENSE_TYPE_NORMAL
#define WL_PHY_TEMPSENSE_TYPE_NORMAL 0
#define WL_PHY_TEMPSENSE_TYPE_FEM    1

typedef struct wl_phy_tempsense_args {
	uint16 type;  /* 0: normal/chiptemp, 1: FEM tempsense */
	int16  core;  /* Core index (0, 1, 2, 3, or -1 for all active cores) */
	int16  Av;    /* TIA gain override (-1 for default) */
	int16  Vmid;  /* Vref / Vmid override (-1 for default) */
	int16  delay; /* OSL_DELAY override in us (-1 or <=0 for default) */
} wl_phy_tempsense_args_t;

typedef struct wl_fem_tempsense_result {
	uint16 num_cores;        /* Number of cores measured */
	uint16 samples_per_core; /* Samples measured per core */
	int16  samps[4 * 16];    /* Sample values: max 4 cores, max 16 samples per core */
} wl_fem_tempsense_result_t;
#endif /* WL_PHY_TEMPSENSE_TYPE_NORMAL */

#define MDPD_MAX_CAL_PWR_PT 6

/* Struct for taking int8 numbers for 6 power points */
typedef struct {
	int8 pwrpt[MDPD_MAX_CAL_PWR_PT];
} phy_mdpd_int8_6val_t;

/* Struct for taking int8 numbers for 4 values */
typedef struct {
	int8 val[4];
} phy_mdpd_int8_4val_t;

/* Struct for taking int8 numbers for 3 values */
typedef struct {
	int8 val[3];
} phy_mdpd_int8_3val_t;

/* For backwards compatibility, the absense of the define 'NO_FILESYSTEM_SUPPORT'
 * implies that a filesystem is supported.
 */
#if !defined(BWL_NO_FILESYSTEM_SUPPORT)
#define BWL_FILESYSTEM_SUPPORT
#endif

static cmd_func_t wl_pkteng, wl_pkteng_stats, wl_phy_txpwrindex, wl_pkteng_status;
static cmd_func_t wl_phy_txpwrindex_pa0, wl_phy_txpwrindex_pa1;
static cmd_func_t wl_phy_txshaper_noop, wl_phy_txshaper_two_sided, wl_phy_txshaper_bandedge;
static cmd_func_t wl_phy_papdextraepsoffset, wl_phy_papdtiagain, wl_phy_pacalidx;
static cmd_func_t wl_phy_papdextraeps_core, wl_phy_papdextraepspa1_core;
static cmd_func_t wl_phy_papd_refdb, wl_phy_papd_targetstopidx;
static cmd_func_t wl_phy_papd_targetpeakrx, wl_phy_papd_epssmoothen;
static cmd_func_t wl_phy_papd_epssmooth_params;
static cmd_func_t wl_phy_mdpd_mode;
static cmd_func_t wl_phy_mdpd_rxeqlen;
static cmd_func_t wl_phy_mdpd_blfltmode;
static cmd_func_t wl_phy_mdpd_calidx;
static cmd_func_t wl_phy_mdpd_lp_attn;
static cmd_func_t wl_phy_mdpd_pwrbpidx;
static cmd_func_t wl_phy_mdpd_pwrbp_mode;
static cmd_func_t wl_phy_mdpd_pretrain_calidx;
static cmd_func_t wl_phy_mdpd_pretrain_tiagain;
static cmd_func_t wl_phy_mdpd_tiagain;
static cmd_func_t wl_phy_mdpd_deltagain;
static cmd_func_t wl_phy_mdpd_z2thresh;
static cmd_func_t wl_phy_mdpd_z3thresh;
static cmd_func_t wl_phy_mdpd_baseindex_factor;
static cmd_func_t wl_phy_mdpd_gaindroop_degree;
static cmd_func_t wl_phy_mdpd_align_rxeql_fsm;
static cmd_func_t wl_phy_mdpd_wfmode;
static cmd_func_t wl_rfem_crccheck;
static cmd_func_t wl_pkteng_trig_fill;
static cmd_func_t wl_get_trig_info;
static cmd_func_t wl_pkteng_cmd;
static cmd_func_t wl_sample_collect;
static cmd_func_t wl_phy_force_crsmin;
static cmd_func_t wl_phy_rssi_ant;
static cmd_func_t wl_phy_snr_ant;
static cmd_func_t wl_tssi, wl_evm;
static cmd_func_t wl_interfere, wl_interfere_override;
static cmd_func_t wl_get_instant_power;
static cmd_func_t wl_phymsglevel;
#if defined(BCMDBG)
static cmd_func_t wl_phy_debug_cmd;
#endif
static cmd_func_t wl_test_tssi, wl_test_tssi_offs, wl_phy_rssiant, wl_rxiq;
static cmd_func_t wl_rxiq_sweep;
static cmd_func_t wl_test_idletssi, wl_test_idletssi_pa1;
static cmd_func_t wlu_afeoverride;
static cmd_func_t wl_phy_tssislope;
static cmd_func_t wl_phy_tssidelta;
static cmd_func_t wl_phy_txiqcc, wl_phy_txlocc;
static cmd_func_t wl_rssi_cal_freq_grp_2g;
static cmd_func_t wl_phy_rssi_gain_delta_2g, wl_phy_rssi_gain_delta_5g;
static cmd_func_t wl_phy_rssi_gain_delta_2g_sub;
static cmd_func_t wl_phy_rxgainerr_2g, wl_phy_rxgainerr_5g, wl_phy_rxgainerr_6g;
static cmd_func_t wl_phy_hwrssi_trt_2g, wl_phy_hwrssi_trt_5g6g;
static cmd_func_t wl_phy_hwrssi_midgain_2g, wl_phy_hwrssi_midgain_5g6g;
static cmd_func_t wl_phy_hwrssi_midgain_enable;
static cmd_func_t wl_phy_hwrssi_sb4l_6g_en;
static cmd_func_t wl_phy_hwrssi_sb4l_6g_trt, wl_phy_hwrssi_sb4l_6g_midgain;
static cmd_func_t wl_phytable, wl_phy_pavars;
static cmd_func_t wl_phy_fem, wl_phy_maxpower, wl_phy_tempsense;
static cmd_func_t wl_phy_rpcalvars;
static cmd_func_t wl_phy_rpcalphasevars;
static cmd_func_t wl_phy_force_vsdb_chans;
static cmd_func_t wl_radar_args, wl_radar_thrs, wl_radar_thrs2;
static cmd_func_t wl_phy_dyn_switch_th;
static cmd_func_t wl_phy_align_sniffer;
static cmd_func_t wl_phy_sbrssi_trig;

static cmd_func_t wl_phy_gain_temp_slope_2g, wl_phy_gain_temp_slope_5g6g;
static cmd_func_t wl_phy_hwrssi_trt_5g, wl_phy_hwrssi_trt_6g;
static cmd_func_t wl_phy_hwrssi_midgain_5g, wl_phy_hwrssi_midgain_6g;
static cmd_func_t wl_phy_hwrssi_midgain_rangl_2g, wl_phy_hwrssi_midgain_rangu_2g;
static cmd_func_t wl_phy_hwrssi_midgain_rangl_5g, wl_phy_hwrssi_midgain_rangu_5g;
static cmd_func_t wl_phy_hwrssi_midgain_rangl_6g, wl_phy_hwrssi_midgain_rangu_6g;
static cmd_func_t wl_phy_hwrssi_midgain_rang_en;
static cmd_func_t wl_phy_afediv_ovrd;
static cmd_func_t wl_phy_dtm_setup;

#if defined(WLTEST)
static cmd_func_t wl_phy_cal_xtal_spur;
static cmd_func_t wl_patrim;
#endif
static cmd_func_t wl_phy_tpc_av, wl_phy_tpc_vmid;

/* txcal iovars */
static cmd_func_t wl_txcal_gainsweep;
static cmd_func_t wl_txcal_gainsweep_meas;
static cmd_func_t wl_txcal_pwr_tssi_tbl;
static cmd_func_t wl_olpc_anchoridx;
static cmd_func_t wl_read_estpwrlut;
static cmd_func_t wl_olpc_offset;
static cmd_func_t wl_dbg_regval;
static cmd_func_t wl_phy_ulofdma_stats;
static cmd_func_t wl_phy_tracked_freq;
static cmd_func_t wl_phy_dssf_setup;
static cmd_func_t wl_phy_temp_counters;
static cmd_func_t wl_phy_slopecomp;

#ifdef WL_EAP_NOISE_MEASUREMENTS
/* 8 phynoisebias command string iovars... */
static cmd_func_t wl_phy_noise_bias_2glo;
static cmd_func_t wl_phy_noise_bias_2ghi;
static cmd_func_t wl_phy_noise_bias_5glo;
static cmd_func_t wl_phy_noise_bias_5ghi;
static cmd_func_t wl_phy_noise_bias_5g_radar_lo;
static cmd_func_t wl_phy_noise_bias_5g_radar_hi;
static cmd_func_t wl_phy_noise_bias_6glo;
static cmd_func_t wl_phy_noise_bias_6ghi;
/* ... converge to a single call with parameters */
static int wl_phy_noise_bias_iov(void *wl, cmd_t *cmd, char **argv,
	wl_phynoisebias_band_t band, wl_phynoisebias_gain_t gain);
#endif /* WL_EAP_NOISE_MEASUREMENTS */
#if defined(BCMDBG)
static cmd_func_t wl_phy_refresh_eap947623_files;
#endif
static cmd_func_t wl_phy_refresh_file;
static cmd_func_t wl_phy_refresh;

static int wl_pkteng_cmd_get_key_val(wl_pkteng_cmd_params_t *pecfg_params,
	char **argv, bool must_have_key);

#if defined(BWL_FILESYSTEM_SUPPORT)
#if !defined(DONGLEBUILD)
static void base64_start(void);
static uint base64_output(uint8 *buf1, uint len);
static void base64_output_finish(void);

static char base64_buf[3];
static uint base64_buf_index = 0;
static uint base64_line_length = 0;
static const char basis_64[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
#endif /* !defined(DONGLEBUILD) */
#endif /* defined(BWL_FILESYSTEM_SUPPORT) */

typedef struct {
	uint value;
	const char *string;
} phy_msg_t;

static cmd_t wl_phy_cmds[] = {
	{ "restart", wl_void, -1, WLC_RESTART,
	"Restart driver.  Driver must already be down."},
	{ "phymsglevel", wl_phymsglevel, WLC_GET_VAR, WLC_SET_VAR,
	"set phy debugging message bitvector\n"
	"\ttype \'wl phymsglevel ?\' for values" },
	{ "tssi", wl_tssi, WLC_GET_TSSI, -1,
	"Get the tssi value from radio" },
	{ "txpathpwr", wl_int, WLC_GET_TX_PATH_PWR, WLC_SET_TX_PATH_PWR,
	"Turn the tx path power on or off on 2050 radios" },
	{ "powerindex", wl_int, WLC_GET_PWRIDX, WLC_SET_PWRIDX,
	"Set the transmit power for A band(0-63).\n"
	"\t-1 - default value" },
	{ "phyreg", wl_reg, WLC_GET_PHYREG, WLC_SET_PHYREG,
	"Get/Set a phy register:\n"
	"\toffset [ value ] [ band ]" },
	{ "radioreg", wl_reg, WLC_GET_RADIOREG, WLC_SET_RADIOREG,
	"Get/Set a radio register:\n"
	"\toffset [ value ] [ band/core ]\n"
	"HTPHY:\n"
	"\tGet a radio register: wl radioreg [ offset ] [ cr0/cr1/cr2 ]\n"
	"\tSet a radio register: wl radioreg [ offset ] [ value ] [ cr0/cr1/cr2/all ]\n"
	"ACPHY:\n"
	"\tGet a radio register: wl radioreg [ offset ] [ cr0/cr1/cr2/cr3/pll/pll0/pll1 ]\n"
	"\tSet a radio register: wl radioreg [ offset ] [ value ]"
	" [ cr0/cr1/cr2/cr3/pll/pll0/pll1/all ]"},
	{ "rfemreg", wl_reg, WLC_GET_RFEMREG, WLC_SET_RFEMREG,
	"Get/Set RFEM(WSD) register:\n"
	"\toffset [ value ]\n"
	"\tGet a rfem register: wl rfemreg [ offset ] [ [cr0]/cr1/cr2/cr3 ]\n"
	"\tSet a rfem register: wl rfemreg [ offset ] [ value ]"
	" [ cr0/cr1/cr2/cr3/[all] ]"},
	{ "rfemlut", wl_reg, WLC_GET_RFEMLUT, WLC_SET_RFEMLUT,
	"Get/Set RFEM(WSD) LUT:\n"
	"\toffset(bits(11:8] = tblidx, bits[7:0] = tblnum) [ value ]\n"
	"\tGet a rfem lut: wl rfemlut [ offset  ] [ [cr0]/cr1/cr2/cr3 ]\n"
	"\tSet a rfem lut: wl rfemlut [ offfset ] [ value ]"
	" [ cr0/cr1/cr2/cr3/[all] ]"},
	{ "phy_afeoverride", wlu_afeoverride, WLC_GET_VAR, WLC_SET_VAR, "g/set AFE override"},
	{ "pcieserdesreg", wlu_reg3args, WLC_GET_VAR, WLC_SET_VAR,
	"g/set SERDES registers: dev offset [val]"},
	{ "txinstpwr", wl_get_instant_power, WLC_GET_VAR, -1,
	"Return tx power based on instant TSSI "},
	{ "evm", wl_evm, -1, WLC_EVM,
	"Start an EVM test on the given channel, or stop EVM test.\n"
	"\tArg 1 is channel number 1-14, or \"off\" or 0 to stop the test.\n"
	"\tArg 2 is optional rate (1, 2, 5.5 or 11)"},
	{ "noise", wl_int, WLC_GET_PHY_NOISE, -1,
	"Get noise (moving average) right after tx in dBm" },
	{ "fqacurcy", wl_int, -1, WLC_FREQ_ACCURACY,
	"Manufacturing test: set frequency accuracy mode.\n"
	"\tfreqacuracy syntax is: fqacurcy <channel>\n"
	"\tArg is channel number 1-14, or 0 to stop the test." },
	{ "crsuprs", wl_int, -1, WLC_CARRIER_SUPPRESS,
	"Manufacturing test: set carrier suppression mode.\n"
	"\tcarriersuprs syntax is: crsuprs <channel>\n"
	"\tArg is channel number 1-14, or 0 to stop the test." },
	{ "longtrain", wl_int, -1, WLC_LONGTRAIN,
	"Manufacturing test: set longtraining mode.\n"
	"\tlongtrain syntax is: longtrain <channel>\n"
	"\tArg is A band channel number or 0 to stop the test." },
	{ "interference", wl_interfere, WLC_GET_INTERFERENCE_MODE, WLC_SET_INTERFERENCE_MODE,
	"NON-ACPHY. Get/Set interference mitigation mode. Choices are:\n"
	"\t0 = none\n"
	"\t1 = non wlan\n"
	"\t2 = wlan manual\n"
	"\t3 = wlan automatic\n"
	"\t4 = wlan automatic with noise reduction"
	"\n\n\tACPHY. Get/Set interference mitigation mode. Bit-Mask:\n"
	"\t0 = desense based on glitches\n"
	"\t1 = limit pktgain based on hwaci (high pwr aci)\n"
	"\t2 = limit pktgain based on w2/nb (high pwr aci)\n"
	"\t3 = enable preemption\n"
	"\t4 = enable HWACI based mitigation\n"
	"\t5 = enable low power detect preemption (requires bit 3 - preemption - to be set too)\n"
	"\t6 = enable hw-obss mitigation\n"
	"\t7 = enable eLNA bypass desense\n"
	"\t8 = enable mclip aci mitigation\n"
	"\tSo a value of 9 would enable glitch based desens + preemption\n"},
	{ "interference_override", wl_interfere_override,
	WLC_GET_INTERFERENCE_OVERRIDE_MODE,
	WLC_SET_INTERFERENCE_OVERRIDE_MODE,
	"NON-ACPHY. Get/Set interference mitigation override. Choices are:\n"
	"\t0 = no interference mitigation\n"
	"\t1 = non wlan\n"
	"\t2 = wlan manual\n"
	"\t3 = wlan automatic\n"
	"\t4 = wlan automatic with noise reduction\n"
	"\t-1 = remove override, override disabled"
	"\n\n\tACPHY. Get/Set interference mitigation mode. Bit-Mask:\n"
	"\t-1 = remove override, override disabled\n"
	"\t0 = desense based on glitches\n"
	"\t1 = limit pktgain based on hwaci (high pwr aci)\n"
	"\t2 = limit pktgain based on w2/nb (high pwr aci)\n"
	"\t3 = enable preemption\n"
	"\t4 = enable HWACI based mitigation\n"
	"\t5 = enable low power detect preemption (requires bit 3 - preemption - to be set too)\n"
	"\t6 = enable hw-obss mitigation\n"
	"\t7 = enable eLNA bypass desense\n"
	"\t8 = enable mclip aci mitigation\n"
	"\tSo a value of 9 would enable glitch based desens + preemption\n"},
	{ "phy_txshaper_noop", wl_phy_txshaper_noop, WLC_GET_VAR, WLC_SET_VAR,
	"Force a fixed noop bit for txshaper\n"
	"\tOptions:\n"
	"\t-r R, --rate=R        : rate group (0: HR, 1: MR, 2: LR, 3: dot11b, 4: VHR).\n"
	"\t                        Can also use string names like HR or hr.\n"
	"\t                        If -r is omitted, the setting applies to all rate groups.\n"
	"\tExample:\n"
	"\t  wl -i wl1 phy_txshaper_noop 1 -r HR\n"
	"\t  wl -i wl1 phy_txshaper_noop 1\n"
	},
	{ "phy_txshaper_two_sided", wl_phy_txshaper_two_sided, WLC_GET_VAR, WLC_SET_VAR,
	"Force two sided shaping (applies to the current chanspec)\n"
	"\tExample:\n"
	"\t  wl -i wl1 phy_txshaper_two_sided 1\n"
	},
	{ "phy_txshaper_bandedge", wl_phy_txshaper_bandedge, WLC_GET_VAR, WLC_SET_VAR,
	"Force bandedge shaping (applies to the current chanspec)\n"
	"\tExample:\n"
	"\t  wl -i wl1 phy_txshaper_bandedge 1\n"
	},
	{ "phy_txpwrindex", wl_phy_txpwrindex, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) phy_txpwrindex core0_idx core1_idx core2_idx core3_idx"
	"       (get) phy_txpwrindex, return format: core0_idx core1_idx core2_idx core3_idx"
	"Set/Get txpwrindex"
	},
	{ "phy_txpwrindex_pa0", wl_phy_txpwrindex_pa0, WLC_GET_VAR, -1,
	"usage: (get) phy_txpwrindex_pa0, return format: core0_idx core1_idx core2_idx core3_idx"
	"Get txpwrindex of pamode 0"
	},
	{ "phy_txpwrindex_pa1", wl_phy_txpwrindex_pa1, WLC_GET_VAR, -1,
	"usage: (get) phy_txpwrindex_pa1, return format: core0_idx core1_idx core2_idx core3_idx"
	"Get txpwrindex of pamode 1"
	},
	{ "phy_papdextraepsoffset", wl_phy_papdextraepsoffset, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_papdextraepsoffset pa0_offset pa1_offset"
	"       (get) wl_phy_papdextraepsoffset, return format: pa0_offset pa1_offset"
	"Set/Get wl_phy_papdextraepsoffset"
	},
	{ "phy_papdextraeps_core", wl_phy_papdextraeps_core, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_papdextraeps_core pa0_core0 pa0_core1 pa0_core2 pa0_core3"
	"       (get) wl_phy_papdextraeps_core for pa mode 0"
	"       return format is pa0_core0 pa0_core1 pa0_core2 pa0_core3"
	"Set/Get wl_phy_papdextraeps_core"
	},
	{ "phy_papdextraepspa1_core", wl_phy_papdextraepspa1_core, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_papdextraepspa1_core pa1_core0 pa1_core1 pa1_core2 pa1_core3"
	"       (get) wl_phy_papdextraepspa1_core for pa mode 1"
	"       return format is pa1_core0 pa1_core1 pa1_core2 pa1_core3"
	"Set/Get wl_phy_papdextraepspa1_core"
	},
	{ "phy_papdtiagain", wl_phy_papdtiagain, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_papdtiagain pa0_tiagain pa1_tiagain"
	"       (get) wl_phy_papdtiagain, return format: pa0_tiagain pa1_tiagain"
	"Set/Get wl_phy_papdtiagain"
	},
	{ "phy_pacalidx", wl_phy_pacalidx, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_pacalidx pa0_pacalidx pa1_pacalidx"
	"       (get) wl_phy_pacalidx, return format: pa0_pacalidx pa1_pacalidx"
	"Set/Get wl_phy_pacalidx"
	},
	{ "phy_papd_refdb", wl_phy_papd_refdb, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_papd_refdb pa0_refdb pa1_refdb"
	"       (get) wl_phy_papd_refdb, return format: pa0_refdb pa1_refdb"
	"Set/Get wl_phy_papd_refdb"
	},
	{ "phy_papd_targetstopidx", wl_phy_papd_targetstopidx, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_papd_targetstopidx pa0_papd_stopidx pa1_papd_stopidx"
	"       (get) wl_phy_papd_targetstopidx, return format: pa0_papd_stopidx pa1_papd_stopidx"
	"Set/Get wl_phy_papd_targetstopidx"
	},
	{ "phy_papd_targetpeakrx", wl_phy_papd_targetpeakrx, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_papd_targetpeakrx pa0_papd_peakrx pa1_papd_peakrx"
	"       (get) wl_phy_papd_targetpeakrx, return format: pa0_papd_peakrx pa1_papd_peakrx"
	"Set/Get wl_phy_papd_targetpeakrx"
	},
	{ "phy_papd_epssmoothen", wl_phy_papd_epssmoothen, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_papd_epssmoothen pa0_papd_smoothen pa1_papd_smoothen"
	"       (get) wl_phy_papd_epssmoothen, return format: pa0_papd_smoothen pa1_papd_smoothen"
	"Set/Get wl_phy_papd_epssmoothen"
	},
	{ "phy_papd_epssmooth_params", wl_phy_papd_epssmooth_params, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_papd_epssmooth_params pa0_papd_smooth_startindex"
	"        pa0_papd_smooth_duration pa0_papd_smooth_wsize"
	"        pa1_papd_smooth_startindex"
	"        pa1_papd_smooth_duration pa1_papd_smooth_wsize"
	"        when set to -1, both PA0 and PA1 take the default params"
	"       (get) wl_phy_papd_epssmooth_params pa0_papd_smooth_startindex"
	"        pa0_papd_smooth_duration pa0_papd_smooth_wsize"
	"        pa1_papd_smooth_startindex"
	"        pa1_papd_smooth_duration pa1_papd_smooth_wsize"
	"Set/Get wl_phy_papd_epssmooth_params"
	},
	{ "rfem_crccheck", wl_rfem_crccheck, WLC_GET_VAR, -1,
	"usage: (get) wl_rfem_crccheck for core0 core1 core2 core3"
	"       return format is core0 core1 core2 core3 with eFuse CRC pass/fail/not efuse."
	"-2: no check, -1: no efuse, 0: fail, 1: pass."
	"Get wl_rfem_crccheck"
	},
	{ "phy_mdpd_mode", wl_phy_mdpd_mode, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_mdpd_mode pwrpt0_mode ... pwrpt5_mode\n"
	"       (get) wl_phy_mdpd_mode, return format: pwrpt0_mode ... pwrpt5_mode\n"
	"Set/Get wl_phy_mdpd_mode"
	},
	{ "phy_mdpd_rxeqlen", wl_phy_mdpd_rxeqlen, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_mdpd_rxeqlen pwrpt0_rxEqlEn ... pwrpt5_rxEqlEn\n"
	"       (get) wl_phy_mdpd_rxeqlen, return format: pwrpt0_rxEqlEn ... pwrpt5_rxEqlEn\n"
	"Set/Get wl_phy_mdpd_rxeqlen"
	},
	{ "phy_mdpd_blfltmode", wl_phy_mdpd_blfltmode, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_mdpd_blfltmode pwrpt0_blFltMode ... pwrpt5_blFltMode\n"
	"       (get) wl_phy_mdpd_blfltmode, return format: pwrpt0_blFltMode ... pwrpt5_blFltMode\n"
	"Set/Get wl_phy_mdpd_blfltmode"
	},
	{ "phy_mdpd_calidx", wl_phy_mdpd_calidx, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_mdpd_calidx pwrpt0_cal_idx ... pwrpt5_cal_idx\n"
	"       (get) wl_phy_mdpd_calidx, return format: pwrpt0_cal_idx ... pwrpt5_cal_idx\n"
	"Set/Get wl_phy_mdpd_calidx"
	},
	{ "phy_mdpd_lp_attn", wl_phy_mdpd_lp_attn, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_mdpd_lp_attn pwrpt0_lp_attn ... pwrpt5_lp_attn"
	"       (-1 to 15, -1 = hw default)\n"
	"       (get) wl_phy_mdpd_lp_attn, return format: pwrpt0_lp_attn ... pwrpt5_lp_attn\n"
	"Set/Get wl_phy_mdpd_lp_attn"
	},
	{ "phy_mdpd_pwrbpidx", wl_phy_mdpd_pwrbpidx, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_mdpd_pwrbpidx pwrpt0_bp_idx ... pwrpt5_bp_idx\n"
	"       (get) wl_phy_mdpd_pwrbpidx, return format: pwrpt0_bp_idx ... pwrpt5_bp_idx\n"
	"Set/Get wl_phy_mdpd_pwrbpidx"
	},
	{ "phy_mdpd_pwrbp_mode", wl_phy_mdpd_pwrbp_mode, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_mdpd_pwrbp_mode pwrpt0_bp_mode ... pwrpt5_bp_mode\n"
	"       (get) wl_phy_mdpd_pwrbp_mode, return format: pwrpt0_bp_mode ... pwrpt5_bp_mode\n"
	"Set/Get wl_phy_mdpd_pwrbp_mode"
	},
	{ "phy_mdpd_pretrain_calidx", wl_phy_mdpd_pretrain_calidx, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_mdpd_pretrain_calidx "
	"        pa0_pretrain_calidx pa1_pretrain_calidx, or "
	"        pwrpt0_pretrain_calidx ... pwrpt5_pretrain_calidx\n"
	"       (get) wl_phy_mdpd_pretrain_calidx, return format: "
	"        pa0_pretrain_calidx pa1_pretrain_calidx, or "
	"        pwrpt0_pretrain_calidx ... pwrpt5_pretrain_calidx\n"
	"Set/Get wl_phy_mdpd_pretrain_calidx"
	},
	{ "phy_mdpd_pretrain_tiagain", wl_phy_mdpd_pretrain_tiagain, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_mdpd_pretrain_tiagain "
	"        pa0_pretrain_tiagain pa1_pretrain_tiagain, or "
	"        pwrpt0_pretrain_tiagain ... pwrpt5_pretrain_tiagain\n"
	"       (get) wl_phy_mdpd_pretrain_tiagain, return format: "
	"        pa0_pretrain_tiagain pa1_pretrain_tiagain, or "
	"        pwrpt0_pretrain_tiagain ... pwrpt5_pretrain_tiagain\n"
	"Set/Get wl_phy_mdpd_pretrain_tiagain"
	},
	{ "phy_mdpd_z2thresh", wl_phy_mdpd_z2thresh, WLC_GET_VAR,
		WLC_SET_VAR,
		"usage: (set) wl phy_mdpd_z2thresh "
		"pwrpt0_z2thresh ... pwrpt5_z2thresh\n"
		"       (get) wl phy_mdpd_z2thresh, return format: "
		"pwrpt0_z2thresh ... pwrpt5_z2thresh\n"
		"Set/Get zone 2 threshold for all power points 0-5 "
		"(range: -16 to 15)" },
	{ "phy_mdpd_z3thresh", wl_phy_mdpd_z3thresh, WLC_GET_VAR,
		WLC_SET_VAR,
		"usage: (set) wl phy_mdpd_z3thresh "
		"pwrpt0_z3thresh ... pwrpt5_z3thresh\n"
		"       (get) wl phy_mdpd_z3thresh, return format: "
		"pwrpt0_z3thresh ... pwrpt5_z3thresh\n"
		"Set/Get zone 3 threshold for all power points 0-5 "
		"(range: -16 to 15)" },
	{ "phy_mdpd_baseindex_factor", wl_phy_mdpd_baseindex_factor, WLC_GET_VAR,
		WLC_SET_VAR,
		"usage: (set) wl phy_mdpd_baseindex_factor val0 val1 val2 val3\n"
		"       (get) wl phy_mdpd_baseindex_factor\n"
		"Set/Get baseindex factor for core 0-3 (range: -64 to 63, or -128)" },
	{ "phy_mdpd_gaindroop_degree", wl_phy_mdpd_gaindroop_degree, WLC_GET_VAR,
		WLC_SET_VAR,
		"usage: (set) wl phy_mdpd_gaindroop_degree val0 val1 val2 val3\n"
		"       (get) wl phy_mdpd_gaindroop_degree\n"
		"Set/Get gaindroop degree for core 0-3 (range: -128 to 127)" },
	{ "phy_mdpd_align_rxeql_fsm", wl_phy_mdpd_align_rxeql_fsm, WLC_GET_VAR,
		WLC_SET_VAR,
		"usage: (set) wl phy_mdpd_align_rxeql_fsm val0 [val1] [val2]\n"
		"       (get) wl phy_mdpd_align_rxeql_fsm\n"
		"Set/Get align rxeql fsm (range: 0 to 15 or -128)" },
	{ "phy_mdpd_tiagain", wl_phy_mdpd_tiagain, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_mdpd_tiagain pwrpt0_tiagain ... pwrpt5_tiagain\n"
	"       (get) wl_phy_mdpd_tiagain, return format: pwrpt0_tiagain ... pwrpt5_tiagain\n"
	"Set/Get wl_phy_mdpd_tiagain"
	},
	{ "phy_mdpd_deltagain", wl_phy_mdpd_deltagain, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_mdpd_deltagain pwrpt0_deltagain ... pwrpt5_deltagain\n"
	"       (get) wl_phy_mdpd_deltagain, return format: pwrpt0_deltagain ... pwrpt5_deltagain\n"
	"Set/Get wl_phy_mdpd_deltagain"
	},
	{ "phy_mdpd_wfmode", wl_phy_mdpd_wfmode, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) wl_phy_mdpd_wfmode wfmode_rxeqlpretrain wfmode_mdpdcal\n"
	"       (get) wl_phy_mdpd_wfmode, return format: wfmode_rxeqlpretrain wfmode_mdpdcal\n"
	"Set/Get wl_phy_mdpd_wfmode"
	},
	{ "rssi_cal_freq_grp_2g", wl_rssi_cal_freq_grp_2g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: wl_rssi_cal_freq_grp_2g [chan_1_2,chan_3_4,...,chan_13_14]\n"
	"Each of the variables like - chan_1_2 is a byte"
	"Upper nibble of this byte is for chan1 and lower for chan2"
	"MSB of the nibble tells if the channel is used for calibration"
	"3 LSB's tell which group the channel falls in"
	"Set/get rssi calibration frequency grouping"
	},
	{ "phy_rssi_gain_delta_2gb0", wl_phy_rssi_gain_delta_2g_sub, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rssi_gain_delta_2gb0 [val0 val1 ....]\n"
	"Number of arguments can be - "
	"\t 8 for single core (4345 and 4350)"
	"\t 9 by specifying core_num followed by 8 arguments (4345 and 4350)"
	"\t 16 for both cores (4350)"
	"Set/get rssi gain delta values"
	},
	{ "phy_rssi_gain_delta_2gb1", wl_phy_rssi_gain_delta_2g_sub, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rssi_gain_delta_2gb1 [val0 val1 ....]\n"
	"Number of arguments can be - "
	"\t 8 for single core (4345 and 4350)"
	"\t 9 by specifying core_num followed by 8 arguments (4345 and 4350)"
	"\t 16 for both cores (4350)"
	"Set/get rssi gain delta values"
	},
	{ "phy_rssi_gain_delta_2gb2", wl_phy_rssi_gain_delta_2g_sub, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rssi_gain_delta_2gb2 [val0 val1 ....]\n"
	"Number of arguments can be - "
	"\t 8 for single core (4345 and 4350)"
	"\t 9 by specifying core_num followed by 8 arguments (4345 and 4350)"
	"\t 16 for both cores (4350)"
	"Set/get rssi gain delta values"
	},
	{ "phy_rssi_gain_delta_2gb3", wl_phy_rssi_gain_delta_2g_sub, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rssi_gain_delta_2gb3 [val0 val1 ....]\n"
	"Number of arguments can be - "
	"\t 8 for single core (4345 and 4350)"
	"\t 9 by specifying core_num followed by 8 arguments (4345 and 4350)"
	"\t 16 for both cores (4350)"
	"Set/get rssi gain delta values"
	},
	{ "phy_rssi_gain_delta_2gb4", wl_phy_rssi_gain_delta_2g_sub, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rssi_gain_delta_2gb4 [val0 val1 ....]\n"
	"Number of arguments can be - "
	"\t 8 for single core (4345 and 4350)"
	"\t 9 by specifying core_num followed by 8 arguments (4345 and 4350)"
	"\t 16 for both cores (4350)"
	"Set/get rssi gain delta values"
	},
	{ "phy_rssi_gain_delta_2g", wl_phy_rssi_gain_delta_2g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rssi_gain_delta_2g [val0 val1 ....]\n"
	"Set/get rssi gain delta values"
	},
	{ "phy_rssi_gain_delta_5gl", wl_phy_rssi_gain_delta_5g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rssi_gain_delta_5gl [val0 val1 ....]\n"
	"Set/get rssi gain delta values"
	},
	{ "phy_rssi_gain_delta_5gml", wl_phy_rssi_gain_delta_5g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rssi_gain_delta_5gml [val0 val1 ....]\n"
	"Set/get rssi gain delta values"
	},
	{ "phy_rssi_gain_delta_5gmu", wl_phy_rssi_gain_delta_5g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rssi_gain_delta_5gmu [val0 val1 ....]\n"
	"Set/get rssi gain delta values"
	},
	{ "phy_rssi_gain_delta_5gh", wl_phy_rssi_gain_delta_5g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rssi_gain_delta_5gh [val0 val1 ....]\n"
	"Set/get rssi gain delta values"
	},
	{ "phy_rxgainerr_2g", wl_phy_rxgainerr_2g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rxgainerr_2g [val0 val1 ....]\n"
	"Set/get rx gain delta values"
	},
	{ "phy_rxgainerr_5gl", wl_phy_rxgainerr_5g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rxgainerr_5gl [val0 val1 ....]\n"
	"Set/get rx gain delta values"
	},
	{ "phy_rxgainerr_5gm", wl_phy_rxgainerr_5g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rxgainerr_5gml [val0 val1 ....]\n"
	"Set/get rx gain delta values"
	},
	{ "phy_rxgainerr_5gh", wl_phy_rxgainerr_5g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rxgainerr_5gmu [val0 val1 ....]\n"
	"Set/get rx gain delta values"
	},
	{ "phy_rxgainerr_5gu", wl_phy_rxgainerr_5g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rxgainerr_5gh [val0 val1 ....]\n"
	"Set/get rx gain delta values"
	},
	{ "phy_rxgainerr_6g", wl_phy_rxgainerr_6g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_rxgainerr_6g [subband(0,1...6) ant0 ant1 ant2 ant3]\n"
	"Set/get rx gain delta values for 6G channel"
	},
	{ "phy_hwrssi_trt_2g", wl_phy_hwrssi_trt_2g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_trt_2g [val0 val1 ....]\n"
	"Set/get 2g hwrssioffset trt values"
	},
	{ "phy_hwrssi_trt_5g6g", wl_phy_hwrssi_trt_5g6g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_trt_5g6g [subband(0,1...6) ant0 ant1 ant2 ant3]\n"
	"Set/get 5g6g hwrssioffset trt values"
	},
	{ "phy_hwrssi_trt_5g", wl_phy_hwrssi_trt_5g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_trt_5g [subband(0,1...6) ant0 ant1 ant2 ant3]\n"
	"Set/get 5g hwrssioffset trt values"
	},
	{ "phy_hwrssi_trt_6g", wl_phy_hwrssi_trt_6g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_trt_6g [subband(0,1...6) ant0 ant1 ant2 ant3]\n"
	"Set/get 6g hwrssioffset trt values"
	},
	{ "phy_hwrssi_midgain_2g", wl_phy_hwrssi_midgain_2g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_midgain_2g [val0 val1 ....]\n"
	"Set/get 2g hwrssioffset midgain values"
	},
	{ "phy_hwrssi_midgain_5g6g", wl_phy_hwrssi_midgain_5g6g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_midgain_5g6g [subband(0,1...6) ant0 ant1 ant2 ant3]\n"
	"Set/get 5g6g hwrssioffset midgain values"
	},
	{ "phy_hwrssi_midgain_5g", wl_phy_hwrssi_midgain_5g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_midgain_5g [subband(0,1...6) ant0 ant1 ant2 ant3]\n"
	"Set/get 5g hwrssioffset midgain values"
	},
	{ "phy_hwrssi_midgain_6g", wl_phy_hwrssi_midgain_6g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_midgain_6g [subband(0,1...6) ant0 ant1 ant2 ant3]\n"
	"Set/get 6g hwrssioffset midgain values"
	},
	{ "phy_hwrssi_midgain_enable", wl_phy_hwrssi_midgain_enable, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_midgain_enable [val0]\n"
	"Enable/disable hwrssioffset midgain offset compensation post-processing"
	},
	{ "phy_hwrssi_midgain_rang_en", wl_phy_hwrssi_midgain_rang_en, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_midgain_rang_en [val0]\n"
	"Enable/disable hwrssioffset midgain flex range from srom"
	},
	{ "phy_hwrssi_midgain_rangl_2g", wl_phy_hwrssi_midgain_rangl_2g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_midgain_rangl_2g [Bw20 Bw40]\n"
	"Set/get 2g hwrssioffset midgain range lower bounds"
	},
	{ "phy_hwrssi_midgain_rangu_2g", wl_phy_hwrssi_midgain_rangu_2g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_midgain_rangu_2g [Bw20 Bw40]\n"
	"Set/get 2g hwrssioffset midgain range upper bounds"
	},
	{ "phy_hwrssi_midgain_rangl_5g", wl_phy_hwrssi_midgain_rangl_5g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_midgain_rangl_5g [Bw20 Bw40 Bw80 Bw160]\n"
	"Set/get 5g hwrssioffset midgain range lower bounds"
	},
	{ "phy_hwrssi_midgain_rangu_5g", wl_phy_hwrssi_midgain_rangu_5g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_midgain_rangu_5g [Bw20 Bw40 Bw80 Bw160]\n"
	"Set/get 5g hwrssioffset midgain range upper bounds"
	},
	{ "phy_hwrssi_midgain_rangl_6g", wl_phy_hwrssi_midgain_rangl_6g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_midgain_rangl_6g [Bw20 Bw40 Bw80 Bw160 Bw320]\n"
	"Set/get 6g hwrssioffset midgain range lower bounds"
	},
	{ "phy_hwrssi_midgain_rangu_6g", wl_phy_hwrssi_midgain_rangu_6g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_midgain_rangu_6g [Bw20 Bw40 Bw80 Bw160 Bw320]\n"
	"Set/get 6g hwrssioffset midgain range upper bounds"
	},
	{ "phy_afediv_ovrd", wl_phy_afediv_ovrd, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_afediv_ovrd [channel (fc)] [dacdiv] [adcdiv]\n"
	"Set/get AFE div ratio ovrd for fc"
	},
	{ "phy_dtm_setup", wl_phy_dtm_setup, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_dtm_setup [dtm_en [sta_id [dtm_mode [dtm_threshold]]]]\n"
	"Set/get enhanced LDPC interleaver DTM configuration. Fields left\n"
	"unspecified on a set are left at their current hardware value."
	},
	{ "phy_gain_temp_slope_2g", wl_phy_gain_temp_slope_2g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_gain_temp_slope_2g [val0]\n"
	"Set/get phy_gain_temp_slope_2g for WSD FEM"
	},
	{ "phy_gain_temp_slope_5g6g", wl_phy_gain_temp_slope_5g6g, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_gain_temp_slope_5g6g [val0]\n"
	"Set/get phy_gain_temp_slope_5g5g for WSD FEM"
	},
	{ "phy_test_tssi", wl_test_tssi, WLC_GET_VAR, -1,
	"wl phy_test_tssi val"},
	{ "phy_test_tssi_offs", wl_test_tssi_offs, WLC_GET_VAR, -1,
	"wl phy_test_tssi_offs val"},
	{ "phy_tssislope", wl_phy_tssislope, WLC_GET_VAR, -1,
	"wl phy_tssislope val"},
	{ "phy_tssidelta", wl_phy_tssidelta, WLC_GET_VAR, -1,
	"wl phy_tssidelta val"},
	{ "phy_rssiant", wl_phy_rssiant, WLC_GET_VAR, -1,
	"wl phy_rssiant antindex(0-3)"},
	{ "phy_rssi_ant", wl_phy_rssi_ant, WLC_GET_VAR, WLC_SET_VAR,
	"Get RSSI per antenna (only gives RSSI of current antenna for SISO PHY)"},
	{ "phy_test_idletssi", wl_test_idletssi, WLC_GET_VAR, -1,
	"get idletssi for the given core; wl phy_test_idletssi corenum"},
	{ "phy_test_idletssi_pa1", wl_test_idletssi_pa1, WLC_GET_VAR, -1,
	"get idletssi of pamode1 for the given core; wl phy_test_idletssi corenum"},
	{ "phy_test_rawidletssi", wl_test_idletssi, WLC_GET_VAR, -1,
	"get raw idletssi for the given core; wl phy_test_rawidletssi corenum"},
	{ "phy_test_rawidletssi_pa1", wl_test_idletssi_pa1, WLC_GET_VAR, -1,
	"get raw idletssi of pamode1 for the given core; wl phy_test_rawidletssi_pa1 corenum"},
	{ "phy_test_rawtssi", wl_test_tssi, WLC_GET_VAR, -1,
	"wl phy_test_rawtssi val"},
#if defined(WLTEST)
	{ "phy_vcro_adj", wl_test_idletssi, WLC_GET_VAR, -1,
	"get vcro adj for the given core; wl phy_vcro_adj corenum"},
#endif
	{ "phy_setrptbl", wl_var_void, -1, WLC_SET_VAR,
	"populate the reciprocity compensation table based on SROM cal content\n\n"
	"\tusage: wl phy_setrptbl"},
	{ "phy_forceimpbf", wl_var_void, -1, WLC_SET_VAR,
	"force the beamformer into implicit TXBF mode and ready to construct steering matrix\n\n"
	"\tusage: wl phy_forceimpbf"},
	{ "phy_forcesteer", wl_var_setint, -1, WLC_SET_VAR,
	"force the beamformer to apply steering matrix when TXBF is turned on\n\n"
	"\tusage: wl phy_forcesteer 1/0"},
	{ "phy_hwrssi_sb4l_6g_en", wl_phy_hwrssi_sb4l_6g_en, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_sb4l_6g_en [val0]\n"
	"Enable/disable phy hwrssi sb4l"
	},
	{ "phy_hwrssi_sb4l_6g_trt", wl_phy_hwrssi_sb4l_6g_trt, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_sb4l_6g_trt [ ant0 ant1 ant2 ant3]\n"
	"Set/get sb4l hwrssioffset trt values"
	},
	{ "phy_hwrssi_sb4l_6g_midgain", wl_phy_hwrssi_sb4l_6g_midgain, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_hwrssi_sb4l_6g_midgain [ ant0 ant1 ant2 ant3]\n"
	"Set/get sb4l hwrssioffset midgain values"
	},
#if defined(BCMDBG)
	{ "phy_force_gainlevel", wl_phy_debug_cmd, WLC_GET_VAR, WLC_SET_VAR,
	"Force rxgain level\n"
	"\t 0 : force to init gain\n"
	"\t 1 : force to clip hi gain\n"
	"\t 2 : force to clip md gain\n"
	"\t 3 : force to clip lo gain\n"
	"\t 4 : force to adc clip gain\n"
	"\t 5 : force to nb clip gain\n"
	"\t 6 : force to wb clip gain\n"
	"\t -1 : disable\n"
	"\t usage: wl phy_force_gainlevel <int32 var>"
	},
#endif
#if defined(BCMDBG)
	{ "phy_force_fdiqi", wl_phy_debug_cmd, WLC_GET_VAR, WLC_SET_VAR,
	"Enable/disable FDIQI Cal/Comp\n"
	"\t 0 : disable\n"
	"\t 1 : enable\n"
	"\t usage: wl phy_force_fdiqi <int32 var>"
	},
#endif
#if defined(BCMDBG)
	{ "phy_btcoex_desense", wl_phy_debug_cmd, WLC_GET_VAR, WLC_SET_VAR,
	"Enable/disable btcoex desense\n"
	"\t 0 : disable\n"
	"\t 1 : mode 1\n"
	"\t usage: wl phy_btcoex_desense <int32 var>"
	},
#endif
	{ "phy_rxiqest", wl_rxiq, WLC_GET_VAR, -1,
	"Get phy RX IQ noise in dBm:\n"
	"\t-s # of samples (2^n)\n"
	"\t-a antenna select, 0,1,2 or 3\n"
	"\t-r resolution select, 0 (coarse) or 1 (fine). Ignored for adcref=1\n"
	  "\t-f lpf hpc override select, 0 (hpc unchanged) or 1 (overridden to ltrn mode)\n"
	  "\t-w dig lpf override select, 0 (lpf unchanged) or 1 (overridden to ltrn_lpf mode)"
	  " or 2 (bypass)\n"
	  "\t-g gain-correction select, 0 (disable), 1(enable full correction)\n"
	  "\t	2 (enable temperature correction) or 3(verify rssi_gain_delta)\n"
	  "\t-e extra INITgain in dB on top of default. Valid values = {0, 3, 6, .., 21, 24}\n"
	  "\t-i gain mode select, 0 (default gain), 1 (fixed high gain) or 4 (fixed low gain).\n"
	  "\t-n number of averaging iterations.\n"
	  "\t-d delay in usecs between iterations - default 10usecs.\n"
	  "\t-q Antenna Referred (0 - default) or ADC Referred(1).\n"
	},
	{ "phy_rxiqest_sweep", wl_rxiq_sweep, WLC_GET_VAR, -1,
	"Get phy RX IQ noise in dBm for requested channels:\n"
	"\t-c\n"
	"\t\tall - All channels"
	"\t\tcomma separated list of channels (e.g. 1,2,4,136)"
	"\t-s # of samples (2^n)\n"
	"\t-a antenna select, 0,1 or 3\n"
	"\t-r resolution select, 0 (coarse) or 1 (fine). Ignored for adcref=1\n"
	"\t-f lpf hpc override select, 0 (hpc unchanged) or 1 (overridden to ltrn mode)\n"
	"\t-w dig lpf override select, 0 (lpf unchanged) or 1 (overridden to ltrn_lpf mode)"
	" or 2 (bypass)\n"
	"\t-g gain-correction select, 0 (disable), 1(enable full correction)\n"
	"\t     2 (enable temperature correction) or 3(verify rssi_gain_delta)\n"
	"\t-e extra INITgain in dB on top of default. Valid values = {0, 3, 6, .., 21, 24}\n"
	"\t-i gain mode select, 0 (default gain), 1 (fixed high gain) or 4 (fixed low gain).\n"
	"\t-n number of averaging iterations. Max 5 iterations for a sweep of 10 channels or more\n"
	"\t-d delay in usecs between iterations - default 10usecs.\n"
	  "\t-q Antenna Referred (0 - default) or ADC Referred(1).\n"
	},
	{ "phy_txiqcc", wl_phy_txiqcc, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_txiqcc [-c <core>] [a b]\n"
	"Set/get the iqcc a, b values\n"
	"\t-c <core>: core index (0-3); defaults to 0 when omitted"
	},
	{ "phy_txlocc", wl_phy_txlocc, WLC_GET_VAR, WLC_SET_VAR,
	"usage: phy_txlocc [-c <core>] [di dq ei eq fi fq]\n"
	"Set/get locc di dq ei eq fi fq values\n"
	"\t-c <core>: core index (0-3); defaults to 0 when omitted"
	},
	{ "phytable", wl_phytable, WLC_GET_VAR, WLC_SET_VAR,
	"usage: wl phytable table_id offset width_of_table_element [table_element]\n"
	"Set/get table element of a table with the given ID at the given offset\n"
	"Note that table width supplied should be 8, 16, 32, 48 or 64\n"
	"table ID, table offset can not be negative"
	},
	{ "force_vsdb_chans", wl_phy_force_vsdb_chans, WLC_GET_VAR, WLC_SET_VAR,
	"Set/get  channels for forced vsdb mode\n"
	"usage: wl force_vsdb_chans chan1 chan2\n"
	"Note: Give chan in the same format as chanspec: eg force_vsdb_chans 1l 48u"
	},
	{ "pavars", wl_phy_pavars, WLC_GET_VAR, WLC_SET_VAR,
	"Set/get temp PA parameters\n"
	"usage: wl down\n"
	"       wl pavars pa2gw0a0=0x1 pa2gw1a0=0x2 pa2gw2a0=0x3 ...\n"
	"       wl pavars\n"
	"       wl up\n"
	"  override the PA parameters after driver attach(srom read), before diver up\n"
	"  These override values will be propogated to HW when driver goes up\n"
	"  PA parameters in one band range (2g, 5gl, 5g, 5gh) must all present if\n"
	"  one of them is specified in the command, otherwise it will be filled with 0"
	},
	{ "rpcalvars", wl_phy_rpcalvars, WLC_GET_VAR, WLC_SET_VAR,
	"Set/get temp RPCAL parameters\n"
	"usage: wl down\n"
	"       wl rpcalvars rpcal2g=0x1\n"
	"       wl rpcalvars\n"
	"       wl up\n"
	"  override the RPCAL parameters after driver attach(srom read), before diver up\n"
	"  These override values will be propogated to HW when driver goes up\n"
	"  Only the RPCAL parameter specified in the command is updated, the rest is untouched"
	},
	{ "rpcalphasevars", wl_phy_rpcalphasevars, WLC_GET_VAR, WLC_SET_VAR,
	"Set/get temp RPCAL PHASE parameters\n"
	"usage: wl down\n"
	"       wl rpcalphasevars rpcal_phase2g=0x1\n"
	"       wl rpcalphasevars\n"
	"       wl up\n"
	"  override the RPCAL PHASE parameters after driver attach(srom read), before diver up\n"
	"  These override values will be propogated to HW when driver goes up\n"
	"  Only the RPCALPHASE parameter specified in command is updated, the rest is untouched"
	},
	{ "align_sniffer", wl_phy_align_sniffer, WLC_GET_VAR, WLC_SET_VAR,
	"Set/get Ethernet Address of the desired AP to align the sniffer to.\n"
	"usage: wl up\n"
	"       wl align_sniffer 00:00:00:00:00:00\n"
	"       wl align_sniffer\n"
	"\n"
	"  Set/get Ethernet Address of the desired AP to align the sniffer to.\n"
	"  Set/get Ethernet Address to all zeros to disable."
	},
	{ "fem", wl_phy_fem, WLC_GET_VAR, WLC_SET_VAR,
	"Set temp fem2g/5g value\n"
	"usage: wl fem (tssipos2g=0x1 extpagain2g=0x2 pdetrange2g=0x1 triso2g=0x1 antswctl2g=0)\n"
	"	(tssipos5g=0x1 extpagain5g=0x2 pdetrange5g=0x1 triso5g=0x1 antswctl5g=0)"
	},
	{ "phy_tempsense", wl_phy_tempsense, WLC_GET_VAR, -1,
	"Get PHY or FEM temperature sense\n"
	"usage: wl phy_tempsense [--fem [<CoreNum>|all|-1 [Av] [Vmid] [delay]] | "
	"-f [<CoreNum>|all|-1 [Av] [Vmid] [delay]]]\n"
	"\n"
	"To get Chip temperature:\n"
	"    wl phy_tempsense\n"
	"    Note: No arguments should be supplied\n"
	"\n"
	"To get FEM temperature:\n"
	"    wl phy_tempsense -f [<CoreNum>|all|-1 [Av] [Vmid] [delay]]\n"
	"    - CoreNum: Core index (0, 1, 2, 3, or 'all' / -1 / omitted for all active cores)\n"
	"    - Av: Optional TIA gain override (-1 for default)\n"
	"    - Vmid: Optional Vref / Vmid override (-1 for default)\n"
	"    - delay: Optional OSL_DELAY override in us (-1 for default)"
	},
	{ "maxpower", wl_phy_maxpower, WLC_GET_VAR, WLC_SET_VAR,
	"Set temp maxp2g(5g)a0(a1) value\n"
	"usage: wl maxpower maxp2ga0=0x1 maxp2ga1=0x2 maxp5ga0=0xff maxp5ga1=0xff\n"
	"       maxp5gla0=0x3 maxp5gla1=0x4 maxp5gha0=0x5 maxp5gha1=0x6"
	},
	{ "sample_collect", wl_sample_collect, WLC_PHY_SAMPLE_COLLECT, -1,
	"Optional parameters ACPHY/HTPHY/(NPHY with NREV >= 7) are:\n"
	"\t--base64 Output to stdout using base64 encoding\n"
	"\t-f File name to dump the sample buffer (default \"sample_collect.dat\")\n"
	"\t-t Trigger condition (default now)\n"
	"\t\t now, good_fcs, bad_fcs, bad_plcp, crs, crs_glitch, crs_deassert\n"
	"\t-b PreTrigger duration in us (default 10)\n"
	"\t-a PostTrigger duration in us (default 10)\n"
	"\t-m Sample collect mode (default 1)\n"
	  "\t\tSC_MODE_0_sd_adc\t\t\t0\n"
	  "\t\tSC_MODE_1_sd_adc_5bits\t\t\t1\n"
	  "\t\tSC_MODE_2_cic0\t\t\t\t2\n"
	  "\t\tSC_MODE_3_cic1\t\t\t\t3\n"
	  "\t\tSC_MODE_4s_rx_farrow_1core\t\t4\n"
	  "\t\tSC_MODE_4m_rx_farrow\t\t\t5\n"
	  "\t\tSC_MODE_5_iq_comp\t\t\t6\n"
	  "\t\tSC_MODE_6_dc_filt\t\t\t7\n"
	  "\t\tSC_MODE_7_rx_filt\t\t\t8\n"
	  "\t\tSC_MODE_8_rssi\t\t\t\t9\n"
	  "\t\tSC_MODE_9_rssi_all\t\t\t10\n"
	  "\t\tSC_MODE_10_tx_farrow\t\t\t11\n"
	  "\t\tSC_MODE_11_gpio\t\t\t\t12\n"
	  "\t\tSC_MODE_12_gpio_trans\t\t\t13\n"
	  "\t\tSC_MODE_14_spect_ana\t\t\t14\n"
	  "\t\tSC_MODE_5s_iq_comp\t\t\t15\n"
	  "\t\tSC_MODE_6s_dc_filt\t\t\t16\n"
	  "\t\tSC_MODE_7s_rx_filt\t\t\t17\n"
	  "\t\t HTPHY: 0=adc, 1..3=adc+rssi, 4=gpio\n"
	"\t\t NPHY: 1=Dual-Core adc[9:2], 2=Core0 adc[9:0], 3=Core1 adc[9:0], gpio=gpio\n"
	"\t-g GPIO mux select (default 0)\n"
	"\t\t use only for gpio mode\n"
	"\t-k GPIO capture mask. For ACPHY written to gpioCapMaskHigh/gpioCapMaskLow\n"
	"\t\t use only for gpio mode (default 0xFFFFFFFF)\n"
	"\t-d Downsample enable (default 0)\n"
	"\t\t use only for HTPHY\n"
	"\t-e BeDeaf enable (default 0)\n"
	"\t-i Timeout in units of 10us. (ACPHY is in 10ms unit) (default 1000)\n"
	"Optional parameters (NPHY with NREV < 7) are:\n"
	"\t-u Sample collect duration in us (default 60)\n"
	"\t-c Cores to do sample collect, only if BW=40MHz (default both)\n"
	"For (NREV < 7), the NPHY buffer returned has the format:\n"
	"\tIn 20MHz [(uint16)num_bytes, <I(core0), Q(core0), I(core1), Q(core1)>]\n"
	"\tIn 40MHz [(uint16)num_bytes(core0), <I(core0), Q(core0)>,\n"
	"\t\t(uint16)num_bytes(core1), <I(core1), Q(core1)>]"},
	{ "pkteng_start", wl_pkteng, -1, WLC_SET_VAR,
	"start packet engine tx usage: wl pkteng_start <xx:xx:xx:xx:xx:xx>"
	" <tx|txwithack|txnpca> [(async)|sync |sync_unblk] [ipg] [len] [nframes] [src]\n"
	"\tstart packet engine rx usage: wl pkteng_start <xx:xx:xx:xx:xx:xx>"
	" <rx|rxwithack> [(async)|sync] [rxframes] [rxtimeout]\n"
	"\tsync: synchronous mode\n"
	"\tsync_unblk: synchronous unblock mode\n"
	"\tipg: inter packet gap in us\n"
	"\tlen: packet length\n"
	"\tnframes: number of frames; 0 indicates continuous tx test\n"
	"\tsrc: source mac address\n"
	"\trxframes: number of receive frames (sync mode only)\n"
	"\trxtimeout: maximum timout in msec (sync mode only)"},
	{ "get_trig_info", wl_get_trig_info, WLC_GET_VAR, -1,
	"get 11ax trigger frame info: wl get_trig_info"},
	{ "load_trig_info", wl_pkteng_trig_fill, -1, WLC_SET_VAR,
	"fill trigger frame info usuage: wl pkteng_trig_fill [bw] [ru_alloc_index] [mcs_val] "
	"[nss_val] [num_bytes] [cp_ltf_sz] [he_ltf_sym] [stbc_val] [coding_val] [pe_category] "
	"[dcm] [tgtrssi] [MUMIMO LTF mode]\n"
	"\t-b --bandwidth : bandwidth info\n"
	"\t-u --rualloc : ru index number\n"
	"\t-e --he : allocated mcs val\n"
	"\t-s --ss: num of spatial streams\n"
	"\t-len --length : approx packet length to calculate other req parameters\n"
	"\t-g --cp_ltf : guard interval and LTF symbol size\n"
	"\t-ls --ltf_sym : num of HE-LTF symbols\n"
	"\t-st --stbc : stbc support\n"
	"\t-l --ldpc : BCC or LDPC support\n"
	"\t-p --pe_category : PE dur supported\n"
	"\t-dcm : Dual carrier modulation support\n"
	"\t-tgtrssi : target rssi value in encoded format\n"
	"\t-lfm : MUMIMO ltf mode"},
	{ "pkteng_stop", wl_pkteng, -1, WLC_SET_VAR,
	"stop packet engine; usage: wl pkteng_stop <tx|rx>"},
	{ "pkteng_stats", wl_pkteng_stats, -1, WLC_GET_VAR,
	"packet engine stats; usage: wl pkteng_stats:\n"
	"\t-g temperature correction mode, 0 (enabled by default), 1 (disable)"},
	{ "pkteng_status", wl_pkteng_status, -1, WLC_GET_VAR,
	"packet engine status; usage: wl pkteng_status"},
	{"pkteng_cmd", wl_pkteng_cmd, WLC_GET_VAR, WLC_SET_VAR,
	"wl pkteng_cmd [--help TODO]\n"
	"\tSetup precoding matrix for beamforming:\n"
	"\t  wl pkteng_cmd -k preco 1\n"
	"\t    Configures EHT precoding matrix with 2 users (2 NSS each), 160MHz BW, txv_idx=65\n"
	"\tConfigure CBF (Compressed Beamforming):\n"
	"\t  wl pkteng_cmd -k cbf_en <0|1>\n"
	"\t    Enable/Disable CBF\n"
	"\t  wl pkteng_cmd -k cbf_sta <sta_id> <bss_color>\n"
	"\t    Configures CBF with station ID and BSS color, enables CBF RX\n"
	"\t  wl pkteng_cmd -k mbss_color <0|1>\n"
	"\t    Sets MBSS color enable/disable (0=disable, 1=enable)\n"
	"\t  wl pkteng_cmd -k uhrsig_first_color <0|1>\n"
	"\t    Sets first color enable/disable (0=disable, 1=enable)\n"
	"\t  wl pkteng_cmd -k sta1_usr_mcs <0-31>\n"
	"\t    Sets MBSS user MCS (5 bits: [3:0] and [7] of mbss_usr_off2)\n"
	"\t  wl pkteng_cmd -k sta2_usr_mcs <0-31>\n"
	"\t    Sets OBSS user MCS (5 bits: [3:0] and [7] of obss_usr_off2)\n"
	"\t  wl pkteng_cmd -k sta1_usr_nss <0-7>\n"
	"\t    Sets MBSS user NSS (3 bits: [6:4] of mbss_usr_off2)\n"
	"\t  wl pkteng_cmd -k sta2_usr_nss <0-7>\n"
	"\t    Sets OBSS user NSS (3 bits: [6:4] of obss_usr_off2)\n"
	"\t  wl pkteng_cmd -k sta1_usr_2xldpc <0-3>\n"
	"\t    Sets MBSS user 2xLDPC (bits [11:10] of mbss_usr_off2)\n"
	"\t  wl pkteng_cmd -k sta2_usr_2xldpc <0-3>\n"
	"\t    Sets OBSS user 2xLDPC (bits [11:10] of obss_usr_off2)\n"
	"\t  wl pkteng_cmd -k cbf_cpltf <0-3>\n"
	"\t    Sets CBF CP-LTF type (bits [5:4] in MX_HEMSCH0_SIGA+6): "
	"0=1xLTF+0.8us, 1=2xLTF+0.8us, 2=2xLTF+1.6us, 3=4xLTF+3.2us\n"
	"\t  wl pkteng_cmd -k cbf_numltf <0-7>\n"
	"\t    Sets CBF number of LTF (bits [8:6] in MX_HEMSCH0_SIGA+6)\n"
	"\t  wl pkteng_cmd -k tbcbf <-1|0|1>\n"
	"\t    TB CBF control: -1=reset (clear all CBF registers and "
	"frame count), 0=disable, 1=enable\n"
	"\tDump TX Control and PLCP information:\n"
	"\t  wl pkteng_cmd -k cbf_phyctl\n"
	"\t    Dumps TX control and PLCP info from axmacphyIfTbl (PHY table 229)\n"},
	{"phy_force_crsmin", wl_phy_force_crsmin, -1, WLC_SET_VAR,
	"Auto crsmin:\n"
	"       phy_force_crsmin -1\n"
	"Default crsmin value\n\n"
	"       phy_force_crsmin 0\n"
	"Set the crsmin value\n"
	"       phy_force_crsmin core0_th core1_offset core2_offset\n"
	"\n"
	"Threshold values = 2.5 x NoisePwr_dBm + intercept\n"
	"       where\n"
	"              NoisePwr_dBm ~= -36/-33/-30dBm for 20/40/80MHz, respectively\n"
	"              Intercept = 132/125/119 for 20/40/80MHz, respectively"
	},
	{ "radarargs", wl_radar_args, WLC_GET_VAR, WLC_SET_VAR,
	"Get/Set Radar parameters in\n"
	"\torder as version, npulses, ncontig, min_pw, max_pw, thresh0, thresh1,\n"
	"\tblank, fmdemodcfg, npulses_lp, min_pw_lp, max_pw_lp,\n"
	"\tmin_fm_lp, max_span_lp, min_deltat, max_deltat,\n"
	"\tautocorr, st_level_time, t2_min, fra_pulse_err, npulses_fra,\n"
	"\tnpulses_stg2, npulses_stg3, percal_mask, quant,\n"
	"\tmin_burst_intv_lp, max_burst_intv_lp, nskip_rst_lp, max_pw_tol, feature_mask,\n"
	"\tthresh0_sc, thresh1_sc"},
	{ "radarargs40", wl_radar_args, WLC_GET_VAR, WLC_SET_VAR,
	"Get/Set Radar parameters for 40Mhz channel in\n"
	"\torder as version, npulses, ncontig, min_pw, max_pw, thresh0, thresh1,\n"
	"\tthresh0_sc, thresh1_sc, blank, fmdemodcfg, npulses_lp, min_pw_lp, max_pw_lp,\n"
	"\tmin_fm_lp, max_span_lp, min_deltat, max_deltat,\n"
	"\tautocorr, st_level_time, t2_min, fra_pulse_err, npulses_fra,\n"
	"\tnpulses_stg2, npulses_stg3, percal_mask, quant,\n"
	"\tmin_burst_intv_lp, max_burst_intv_lp, nskip_rst_lp, max_pw_tol, feature_mask,\n"
	"\tthresh0_sc, thresh1_sc"},
	{ "radarthrs", wl_radar_thrs, WLC_GET_VAR, WLC_SET_VAR,
	"Set Radar threshold for both 20 & 40MHz & 80MHz BW:\n"
	"\torder as thresh0_20_lo, thresh1_20_lo, thresh0_40_lo, thresh1_40_lo\n"
	"\tthresh0_80_lo, thresh1_80_lo, thresh0_20_hi, thresh1_20_hi\n"
	"\tthresh0_40_hi, thresh1_40_hi, thresh0_80_hi, thresh1_80_hi\n"
	"\tthresh0_160_lo, thresh1_160_lo, thresh0_160_hi, thresh1_160_hi"
	},
	{ "radarthrs2", wl_radar_thrs2, WLC_GET_VAR, WLC_SET_VAR,
	"Set Radar threshold for both 20 & 40MHz & 80MHz BW:\n"
	"\tthresh0_sc_20_lo, thresh1_sc_20_lo, thresh0_sc_40_lo, thresh1_sc_40_lo\n"
	"\tthresh0_sc_80_lo, thresh1_sc_80_lo, thresh0_sc_20_hi, thresh1_sc_20_hi\n"
	"\tthresh0_sc_40_hi, thresh1_sc_40_hi, thresh0_sc_80_hi, thresh1_sc_80_hi\n"
	"\tthresh0_sc_160_lo, thresh1_sc_160_lo, thresh0_sc_160_hi, thresh1_sc_160_hi\n"
	"\tfc_varth_sb, fc_varth_bin5_sb, notradar_enb, max_notradar_lp, max_notradar,\n"
	"\tmax_notradar_lp_sc, max_notradar_sc, highpow_war_enb, highpow_sp_ratio,\n"
	"\tfm_chk_opt, fm_chk_pw, fm_var_chk_pw, fm_thresh_sp1, fm_thresh_sp2,\n"
	"\tfm_thresh_sp3, fm_thresh_etsi4, fm_thresh_p1c, fm_tol_div, lp_tune_p1c,\n"
	"\ttune_cmn"},
	{ "phy_dyn_switch_th", wl_phy_dyn_switch_th, WLC_GET_VAR, WLC_SET_VAR,
	"Set wighting number for dynamic switch:\n"
	"\trssi_gain_80_3, rssi_gain_80_2, rssi_gain_80_1, rssi_gain_80_0\n"
	"\trssi_gain_160_3, rssi_gain_160_2, rssi_gain_160_1, rssi_gain_160_0\n"
	"\trssi_th_2, rssi_th_1, rssi_th_0"},
	{ "phy_sbrssi_trig", wl_phy_sbrssi_trig, WLC_GET_VAR, WLC_SET_VAR,
	"subband rssi results"},
#if defined(WLTEST)
	{"phy_cal_xtal_spur", wl_phy_cal_xtal_spur, WLC_GET_VAR, -1,
	"Execute or verify Xtal nmos/pmos calibration:\n"
	"wl phy_cal_xtal_spur [calibrate|verify] <core>\n"},
	{ "patrim", wl_patrim, WLC_GET_VAR, -1,
	"Get PA trim option" },
#endif
	{ "phy_tpc_av", wl_phy_tpc_av, WLC_GET_VAR, WLC_SET_VAR,
	"usage:\n\t(set) phy_tpc_av <core> <sub-band> <av-value>"
	"\n\t(get) phy_tpc_av <core> <sub-band>"
	"\n\tSet/Get Av for the given core and sub-band"
	"\n\tsub-band, 0 for 2G"
	"\n\tsub-band, 1 for 5G-ll or 6g subband0,1"
	"\n\tsub-band, 2 for 5G-lu or 6g subband2,3"
	"\n\tsub-band, 3 for 5G-ul or 6g subband4,5"
	"\n\tsub-band, 4 for 5G-uu or 6g subband6"
	"\n\tav-value, 0 to 7"
	},
	{ "phy_tpc_vmid", wl_phy_tpc_vmid, WLC_GET_VAR, WLC_SET_VAR,
	"usage:\n\t(set) phy_tpc_vmid <core> <sub-band> <vmid-value>"
	"\n\t(get) phy_tpc_vmid <core> <sub-band>"
	"\n\tSet/Get Vmid for the given core and sub-band"
	"\n\tsub-band, 0 for 2G"
	"\n\tsub-band, 1 for 5G-ll or 6g subband0,1"
	"\n\tsub-band, 2 for 5G-lu or 6g subband2,3"
	"\n\tsub-band, 3 for 5G-ul or 6g subband4,5"
	"\n\tsub-band, 4 for 5G-uu or 6g subband6"
	"\n\tvmid-value, 0 to 255"
	},
	/* TXCAL IOVARS */
	{"phy_read_estpwrlut", wl_read_estpwrlut, WLC_GET_VAR, -1,
	"Read EstPwr LUT: wl phy_read_estpwrlut core"},
	{ "txcal_gainsweep", wl_txcal_gainsweep, -1, WLC_SET_VAR,
	"start Gain Sweep for TX Cal: wl txcal_gainsweep <xx:xx:xx:xx:xx:xx>"
	" [ipg] [len] [nframes] [gidx_start:step:gidx_stop]\n"
	"\tipg: inter packet gap in us\n"
	"\tlen: packet length\n"
	"\tnframes: number of frames; 0 indicates continuous tx test\n"
	"\tgidx_start: Starting TX gain Index\n"
	"\tgidx_stop: Stopping TX gain Index\n"
	"\tstep:step size for tx gain index increment"},
	{ "txcal_gainsweep_meas", wl_txcal_gainsweep_meas, WLC_GET_VAR, WLC_SET_VAR,
	"Get TSSI/PWR measurments from last TX Cal Gain Sweep: wl txcal_gainsweep_meas\n"
	"Set PWR measurements for TX Cal Gain Sweep: wl txcal_gainsweep_meas core p0 p1 ... p127"},
	{"txcal_pwr_tssi_tbl", wl_txcal_pwr_tssi_tbl, WLC_GET_VAR, WLC_SET_VAR,
	"Get the saved consolidated TSSI/PWR table: wl txcal_pwr_tssi_tbl <core> <chan>\n"
	"\tGenerate consolidated TSSI/PWR table from last TX Cal Gain Sweep:"
	" wl txcal_pwr_tssi_tbl <core> <Ps> <N> <Ch>\n"
	"\t\tPs: Starting Power in 6.3 format\n"
	"\t\tN: Number of entries in the table covering the power range (Ps : (Ps+N-1))\n"
	"\tSet the cosolidated TSSI/PWR table: "
	"wl txcal_pwr_tssi_tbl <core> <Ps> <N> <Ch> <Tssi_Ps Tssi_Ps+1 .. Tssi_Ps+N-1>\n"
	"\t\tPs: Starting Power in 6.3 format\n"
	"\t\tN: Number of entries in the table covering the power range (Ps : (Ps+N-1))\n"
	"\t\tCh: Channel Number\n"
	"\t\tTssi_X: Adjusted TSSI corresponding to Power X\n"
	"\tMax number of channel data allowed: 32\n"},
	{"olpc_anchoridx", wl_olpc_anchoridx, WLC_GET_VAR, WLC_SET_VAR,
	"Get the saved tx power idx and temperature at the olpc anchor power level:\n"
	"wl olpc_anchoridx <core> <chan>\n"
	"Set the temperature and tx power idx at the olpc anchor power level:\n"
	"wl olpc_anchoridx <core> <chan> <idx> <temp>\n"
	"olpc anchor power level is specified via nvram paramter or iovar.\n"},
	{"olpc_offset", wl_olpc_offset, WLC_GET_VAR, WLC_SET_VAR,
	"Get the offset to tx idx to be applied for baseindex calculation in LUT based OLPC\n"
	"wl olpc_offset\n"
	"Set the offset to tx idx to be applied for baseindex calculation in LUT based OLPC\n"
	"wl olpc_offset 2G 5GLow 5GMid 5Ghigh 5GX1\n"},
	{ "phy_snr_ant", wl_phy_snr_ant, WLC_GET_VAR, WLC_SET_VAR,
	"Get SNR per antenna (only gives SNR of current antenna for SISO PHY)"},
	{"phy_dbg_regval", wl_dbg_regval, WLC_GET_VAR, -1,
	"Read phy and radio regs.\n"
	"wl phy_dbg_reval [<<prefix>>]\n"
	"Outputs:\n"
	"<<prefix>>_phy_dump.txt\n"
	"<<prefix>>_radio_dump.txt\n"
	"Outputs: (when optional arg not provided)\n"
	"phy_dump.txt\n"
	"radio_dump.txt\n"},
	{"phy_ulofdma_stats", wl_phy_ulofdma_stats, WLC_GET_VAR, WLC_SET_VAR,
	"Dump the received ULOFDMA per user stats from rxstatus bytes\n"},
	{"phy_tracked_freq", wl_phy_tracked_freq, WLC_GET_VAR, WLC_SET_VAR,
	"Dump and calcuate the tracked frequency offset from rxstatus bytes:\n"},
	{"phy_dssf_setup", wl_phy_dssf_setup, -1, WLC_SET_VAR,
	"Program the DSSF. Usage:\n"
	"\tEnable DSSF stage on a core at inputted freq and notch depth:\n"
	"\t\twl phy_dssf_setup <0/1 - disable/enable> <freq kHz> <depth> <stage> <core>\n"
	"\t\t\t<freq kHz>:  notch frequency in kHz\n"
	"\t\t\t<depth>:     -1 -> automode, 0 -> bypass, 6(dB), 12(dB), 18(dB)\n"
	"\t\t\t<stage>:     1, 2, 3\n"
	"\tDisable all DSSF stages on all cores:\n"
	"\t\twl phy_dssf_setup 0\n"},
	{"phy_temp_counters", wl_phy_temp_counters, WLC_GET_VAR, WLC_SET_VAR,
	"Dump the phy counters:\n"},
	{ "phy_slopecomp", wl_phy_slopecomp, WLC_GET_VAR, WLC_SET_VAR,
	"usage: (set) phy_slopecomp core0_en core1_en core2_en core3_en"
	"       (get) phy_slopecomp, return format: core0_en core1_en core2_en core3_en"
	"Set/Get slopecomp"
	},
#ifdef WL_EAP_NOISE_MEASUREMENTS
	{"phynoisebias2ghi", wl_phy_noise_bias_2ghi, WLC_GET_VAR, WLC_SET_VAR,
	"Noise bias for 2G high-gain measurements. Usage:\n"
	"\tphynoisebias2ghi [dB]\n"},
	{"phynoisebias2glo", wl_phy_noise_bias_2glo, WLC_GET_VAR, WLC_SET_VAR,
	"Noise bias for 2G low-gain measurements. Usage:\n"
	"\tphynoisebias2glo [dB]\n"},
	{"phynoisebias5ghi", wl_phy_noise_bias_5ghi, WLC_GET_VAR, WLC_SET_VAR,
	"Noise bias for 5G high-gain measurements, in dB.  Usage:\n"
	"\tphynoisebias5ghi [UNII-1] [UNII-2A] [UNII-2C] [UNII-3]\n"},
	{"phynoisebias5glo", wl_phy_noise_bias_5glo, WLC_GET_VAR, WLC_SET_VAR,
	"Noise bias for 5G low-gain measurements, in dB.  Usage:\n"
	"\tphynoisebias5glo [UNII-1] [UNII-2A] [UNII-2C] [UNII-3]\n"},
	{"phynoisebiasradarhi", wl_phy_noise_bias_5g_radar_hi, WLC_GET_VAR, WLC_SET_VAR,
	"Additional noise bias for high-gain measurements no 5G radar channels, in dB.  Usage:\n"
	"\tphynoisebiasradarhi [UNII-1] [UNII-2A] [UNII-2C] [UNII-3]\n"},
	{"phynoisebiasradarlo", wl_phy_noise_bias_5g_radar_lo, WLC_GET_VAR, WLC_SET_VAR,
	"Additional noise bias for low-gain measurements no 5G radar channels, in dB.  Usage:\n"
	"\tphynoisebiasradarlo [UNII-1] [UNII-2A] [UNII-2C] [UNII-3]\n"},
	{"phynoisebias6ghi", wl_phy_noise_bias_6ghi, WLC_GET_VAR, WLC_SET_VAR,
	"Noise bias for 6G high-gain measurements, in dB, by frequency.\n Usage:\n"
	"\tphynoisebias6ghi [5925MHz] [6105MHz] [6265MHz] [6425MHz] [6585MHz] [6745MHz] "
	"[6905MHz]\n"},
	{"phynoisebias6glo", wl_phy_noise_bias_6glo, WLC_GET_VAR, WLC_SET_VAR,
	"Noise bias for 6G low-gain measurements, in dB, by frequency.\n Usage:\n"
	"\tphynoisebias6glo [5925MHz] [6105MHz] [6265MHz] [6425MHz] [6585MHz] [6745MHz] "
	"[6905MHz]\n"},
#endif /* WL_EAP_NOISE_MEASUREMENTS */
#if defined(BCMDBG)
	{"phy_refresh_eap947623_files", wl_phy_refresh_eap947623_files, WLC_GET_VAR, WLC_SET_VAR,
	"DEBUG: Creates 'phy refresh' nvram coefficient files, in /tmp/ "
	"for BCM947623EAPL2526 boards.\n"
	"Usage:\n\tphy_refresh_eap47623 [no parameters]\n"
	"\tFiles appear as '/tmp/refresh*'\n"
	"\tUsed for development and test with 'phy_refresh_file' command\n"},
#endif
	{"phy_refresh_file", wl_phy_refresh_file, WLC_GET_VAR, WLC_SET_VAR,
	"Refreshes phy with nvram coefficients from in an existing file. Usage:\n"
	"\tphy_refresh_file /<path>/<filename>\n"},
	{"phy_refresh", wl_phy_refresh, WLC_GET_VAR, WLC_SET_VAR,
	"Refreshes phy with a string of semicolon-separated nvram coefficients from the CLI."
	"\nUsage:\n"
	"\tphy_refresh parm1=val1;parm2=val2\n"},
	{ NULL, NULL, 0, 0, NULL }
};

static char *buf;

/* module initialization */
void
wluc_phy_module_init(void)
{
	/* get the global buf */
	buf = wl_get_buf();

	/* register phy commands */
	wl_module_cmds_register(wl_phy_cmds);
}

static int
wl_phy_rssi_ant(void *wl, cmd_t *cmd, char **argv)
{
	int ret = 0;
	uint i;
	wl_rssi_ant_t *rssi_ant_p;
	struct {
		struct ether_addr ea;
		chanspec_t chanspec;
	} phy_params;
	void *phy_params_addr;
	int phy_params_len;
	void *ptr = NULL;

	if (!*++argv) {
		phy_params_addr = NULL;
		phy_params_len = 0;
	}
	else if (wl_ether_atoe(*argv, &phy_params.ea)) {
		phy_params_addr = &phy_params;
		phy_params_len = ETHER_ADDR_LEN;
		if (*++argv) {
			phy_params.chanspec = dtoh16(strtoul(*argv, NULL, 0));
			phy_params_len += sizeof(chanspec_t);
		}
	}
	else {
		fprintf(stderr, " ERROR: no valid ether addr provided\n");
		return BCME_USAGE_ERROR;
	}

	if ((ret = wlu_var_getbuf(wl, cmd->name, phy_params_addr, phy_params_len, &ptr)) < 0)
		return ret;

	rssi_ant_p = (wl_rssi_ant_t *)ptr;
	rssi_ant_p->version = dtoh32(rssi_ant_p->version);
	rssi_ant_p->count = dtoh32(rssi_ant_p->count);

	if (rssi_ant_p->count == 0) {
		printf("not supported on this chip\n");
	} else {
		for (i = WL_ANT_IDX_1; i < WL_RSSI_ANT_MAX; i++) {
			if (rssi_ant_p->rssi_ant[i]) {
				printf("rssi[%d] %d  ", i, rssi_ant_p->rssi_ant[i]);
			}
		}
		printf("\n");
	}
	return ret;
}

static int
wl_phy_snr_ant(void *wl, cmd_t *cmd, char **argv)
{
	int ret = 0;
	uint i;
	wl_snr_ant_t *snr_ant_p;
	struct ether_addr ea;
	struct ether_addr *ea_p;
	int ea_l;
	void *ptr = NULL;

	if (!*++argv) {
		ea_p = NULL;
		ea_l = 0;
	}
	else if (wl_ether_atoe(*argv, &ea)) {
		ea_p = &ea;
		ea_l = ETHER_ADDR_LEN;
	}
	else {
		fprintf(stderr, " ERROR: no valid ether addr provided\n");
		return BCME_USAGE_ERROR;
	}

	if ((ret = wlu_var_getbuf_sm(wl, cmd->name, ea_p, ea_l, &ptr)) < 0)
		return ret;

	snr_ant_p = (wl_snr_ant_t *)ptr;
	snr_ant_p->version = dtoh32(snr_ant_p->version);
	snr_ant_p->count = dtoh32(snr_ant_p->count);

	if (snr_ant_p->count == 0) {
		printf("not supported on this chip\n");
	} else {
		for (i = WL_ANT_IDX_1; i < WL_RSSI_ANT_MAX; i++) {
			if (snr_ant_p->snr_ant[i]) {
				printf("snr[%d] %d  ", i, snr_ant_p->snr_ant[i]);
			}
		}
		printf("\n");
	}
	return ret;
}

#include <phyioctl_defs.h>

static phy_msg_t wl_phy_msgs[] = {
	{PHYHAL_ERROR,   "error"},
	{PHYHAL_ERROR,   "err"},
	{PHYHAL_TRACE,   "trace"},
	{PHYHAL_INFORM,  "inform"},
	{PHYHAL_FAKECHAN, "fakechan"},
	{PHYHAL_TMP,     "tmp"},
	{PHYHAL_TXPWR,   "txpwr"},
	{PHYHAL_CAL,     "cal"},
	{PHYHAL_ACI,     "aci"},
	{PHYHAL_RADAR,   "radar"},
	{PHYHAL_THERMAL, "thermal"},
	{PHYHAL_PAPD,    "papd"},
	{PHYHAL_FCBS,    "fcbs"},
	{PHYHAL_RXIQ,    "rxiq"},
	{PHYHAL_WD,      "wd"},
	{PHYHAL_CHANLOG, "chanlog"},
	{PHYHAL_AZ,      "az"},
	{PHYHAL_ILNA,	 "ilna"},
#ifdef PHYHAL_SCAN_TRACKING
	{PHYHAL_SCAN_TRACKING, "scan_tracking"},
#endif /* PHYHAL_SCAN_TRACKING */
#ifdef PHYHAL_POWER_LIMIT_TRACKING
	{PHYHAL_POWER_LIMIT_TRACKING, "power_limit_tracking"},
#endif /* PHYHAL_POWER_LIMIT_TRACKING */
	{0,              NULL}
};

static int
wl_phymsglevel(void *wl, cmd_t *cmd, char **argv)
{
	int ret, i;
	uint val = 0, last_val = 0;
	uint phymsglevel = 0, phymsglevel_add = 0, phymsglevel_del = 0;
	char *endptr;
	phy_msg_t *phy_msg = wl_phy_msgs;
	const char *cmdname = "phymsglevel";

	UNUSED_PARAMETER(cmd);
	if ((ret = wlu_iovar_getint(wl, cmdname, (int *)&phymsglevel) < 0)) {
		return ret;
	}
	phymsglevel = dtoh32(phymsglevel);
	if (!*++argv) {
		printf("0x%x ", phymsglevel);
		for (i = 0; (val = phy_msg[i].value); i++) {
			if ((phymsglevel & val) && (val != last_val))
				printf(" %s", phy_msg[i].string);
			last_val = val;
		}
		printf("\n");
		return 0;
	}
	while (*argv) {
		char *s = *argv;
		if (*s == '+' || *s == '-')
			s++;
		else
			phymsglevel_del = ~0; /* make the whole list absolute */
		val = strtoul(s, &endptr, 0);
		if (val == 0xFFFFFFFF) {
			fprintf(stderr,
				"Bits >32 are not supported on this driver version\n");
			val = 1;
		}
		/* not an integer if not all the string was parsed by strtoul */
		if (*endptr != '\0') {
			for (i = 0; (val = phy_msg[i].value); i++) {
				if (stricmp(phy_msg[i].string, s) == 0) {
					break;
				}
			}
			if (!val) {
					goto usage;
			}
		}
		if (**argv == '-')
			phymsglevel_del |= val;
		else
			phymsglevel_add |= val;
		++argv;
	}
	phymsglevel &= ~phymsglevel_del;
	phymsglevel |= phymsglevel_add;
	phymsglevel = htod32(phymsglevel);
	return (wlu_iovar_setint(wl, cmdname, (int)phymsglevel));

usage:
	fprintf(stderr, "msg values may be a list of numbers or names from the following set.\n");
	fprintf(stderr, "Use a + or - prefix to make an incremental change.");
	for (i = 0; (val = phy_msg[i].value); i++) {
		if (val != last_val)
			fprintf(stderr, "\n0x%04x %s", val, phy_msg[i].string);
		else
			fprintf(stderr, ", %s", phy_msg[i].string);
		last_val = val;
	}
	fprintf(stderr, "\n");
	return 0;
}

static int
wl_get_instant_power(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int i;
	int mode;
	tx_inst_power_t *power;
	tx_inst_power_percore_t *power_percore;
	uint band_list[3];
	uint32 txchain_bitmap = 0;

	UNUSED_PARAMETER(cmd);

	if (!*++argv) {
		strcpy(buf, "txinstpwr");
		mode = 0;
		if ((ret = wlu_get(wl, WLC_GET_VAR, &buf[0], WLC_IOCTL_MAXLEN)) < 0) {
			return ret;
		}
	} else {
		if (argv[0] && (!strcmp(argv[0], "--percore"))) {
			strcpy(buf, "txinstpwr_percore");
			mode = 1;
			if ((ret = wlu_get(wl, WLC_GET_VAR, &buf[0], WLC_IOCTL_MAXLEN)) < 0) {
				return ret;
			}
		} else {
			return BCME_BADARG;
		}
	}

	// report pwr est for 1st core
	if (mode == 0) {
		power = (tx_inst_power_t *)buf;

		/* Make the most of the info returned in band_list!
		 * b/g and a
		 * b/g-uni
		 * a-uni
		 * NOTE: NO a and b/g case ...
		 */
		if ((ret = wlu_get(wl, WLC_GET_BANDLIST, band_list, sizeof(band_list))) < 0)
			return ret;
		band_list[0] = dtoh32(band_list[0]);
		band_list[1] = dtoh32(band_list[1]);
		band_list[2] = dtoh32(band_list[2]);

		/* If B/G is present it's always the lower index */
		if (band_list[1] == WLC_BAND_2G) {
			printf("Last phy CCK est. power:\t%2d.%d dBm\n",
				DIV_QUO((int8)power->txpwr_est_Pout[0], 4),
				DIV_REM(power->txpwr_est_Pout[0], 4));
			printf("Last phy OFDM est. power:\t%2d.%d dBm\n",
				DIV_QUO((int8)power->txpwr_est_Pout_gofdm, 4),
				DIV_REM(power->txpwr_est_Pout_gofdm, 4));
		/* A band */
		} else if (band_list[1] == WLC_BAND_5G ||
				(band_list[0] > 1 && band_list[2] == WLC_BAND_5G)) {
			printf("Last phy OFDM est. power:\t%2d.%d dBm\n",
				DIV_QUO((int8)power->txpwr_est_Pout[1], 4),
				DIV_REM(power->txpwr_est_Pout[1], 4));
		}
	}
	// report pwr est for all cores
	if (mode == 1) {
		power_percore = (tx_inst_power_percore_t *)buf;

		if ((ret = wlu_iovar_get(wl, "txchain", &txchain_bitmap,
				sizeof(txchain_bitmap))) < 0) {
			return ret;
		}

		printf("Last phy est. power:     ");
		for (i = 0; i < WLC_TXCORE_MAX; i++) {
			if ((txchain_bitmap >> i) & 1) {
				printf("ant[%d]\t%2d.%d dBm,  ", i,
				DIV_QUO((int8)power_percore->txpwr_est_Pout[i], 4),
				DIV_REM(power_percore->txpwr_est_Pout[i], 4));
			} else {
				printf("ant[%d]\t  -    dBm,  ", i);
			}
		}
		printf("\n");
	}
	return ret;
}

static int
wl_evm(void *wl, cmd_t *cmd, char **argv)
{
	int val[3];

	/* Get channel */
	if (!*++argv) {
		fprintf(stderr, "Need to specify at least one parameter\n");
		return BCME_USAGE_ERROR;
	}

	if (!stricmp(*argv, "off"))
		val[0] = 0;
	else
		val[0] = atoi(*argv);

	/* set optional parameters to default */
	val[1] = 4;	/* rate in 500Kb units */
	val[2] = 0;	/* This is ignored */

	/* Get optional rate and convert to 500Kb units */
	if (*++argv)
		val[1] = rate_string2int(*argv);

	val[0] = htod32(val[0]);
	val[1] = htod32(val[1]);
	val[2] = htod32(val[2]);
	return wlu_set(wl, cmd->set, val, sizeof(val));
}

static int
wl_tssi(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int val;

	UNUSED_PARAMETER(argv);

	if (cmd->get < 0)
		return -1;
	if ((ret = wlu_get(wl, cmd->get, &val, sizeof(int))) < 0)
		return ret;

	val = dtoh32(val);
	printf("CCK %d OFDM %d\n", (val & 0xff), (val >> 8) & 0xff);
	return 0;
}

static int
wl_interfere(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int val;
	char *endptr = NULL;
	int mode;
	wlc_rev_info_t revinfo;
	uint32 phytype;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (!*++argv) {
		if (cmd->get < 0)
			return -1;
		if ((ret = wlu_get(wl, cmd->get, &mode, sizeof(mode))) < 0)
			return ret;
		mode = dtoh32(mode);
		if (phytype == WLC_PHY_TYPE_AC) {
			mode &= dtoh32(ACPHY_ACI_MAX_MODE);
			if (mode == INTERFERE_NONE) {
				printf("All interference mitigation is disabled. (mode 0)\n");
			} else {
				printf("\nMode = %d. Following ACI modes are enabled:\n", mode);
				if (mode & ACPHY_ACI_GLITCHBASED_DESENSE)
					printf("\tbit-mask %d:  Receiver Desense based on glitch "
					       "count\n",
					       ACPHY_ACI_GLITCHBASED_DESENSE);
				if (mode & ACPHY_ACI_HWACI_PKTGAINLMT)
					printf("\tbit-mask %d:  Limit pktgain based on hwaci "
					       "(high pwr aci)\n",
					       ACPHY_ACI_HWACI_PKTGAINLMT);
				if (mode & ACPHY_ACI_W2NB_PKTGAINLMT)
					printf("\tbit-mask %d:  Limit pktgain based on w2/nb "
					       "(high pwr aci)\n",
					       ACPHY_ACI_W2NB_PKTGAINLMT);
				if (mode & ACPHY_ACI_PREEMPTION)
					printf("\tbit-mask %d:  Preemption is enabled\n",
					       ACPHY_ACI_PREEMPTION);
				if (mode & ACPHY_HWACI_MITIGATION)
					printf("\tbit-mask %d: HW ACI Detection + Mitigation\n",
					       ACPHY_HWACI_MITIGATION);
				if (mode & ACPHY_LPD_PREEMPTION)
					printf("\tbit-mask %d: Low Power Detect Preemption\n",
					       ACPHY_LPD_PREEMPTION);
				if (mode & ACPHY_HWOBSS_MITIGATION)
					printf("\tbit-mask %d: OBSS Detection + Mitigation\n",
					       ACPHY_HWOBSS_MITIGATION);
				if (mode & ACPHY_ACI_ELNABYPASS)
					printf("\tbit-mask %d: ELNA-BYPASS on very high-pwr "
					       "signal\n", ACPHY_ACI_ELNABYPASS);
				if (mode & ACPHY_MCLIP_ACI_MIT)
					printf("\tbit-mask %d: MCLIP ACI mitigation enabled\n",
					       ACPHY_MCLIP_ACI_MIT);
			}
			printf("\n");
		} else {
			switch (mode & 0x0f) {
			case INTERFERE_NONE:
				printf("All interference mitigation is disabled. (mode 0)\n");
				break;
			case NON_WLAN:
				printf("Non-wireless LAN Interference mitigation is enabled."
					" (mode 1)\n");
				break;
			case WLAN_MANUAL:
				printf("Wireless LAN Interference mitigation is enabled."
					" (mode 2)\n");
				break;
			case WLAN_AUTO:
				printf("Auto Wireless LAN Interference mitigation is enabled and ");
				if (mode & AUTO_ACTIVE)
					printf("active. (mode 3)\n");
				else
					printf("not active. (mode 3)\n");

				break;
			case WLAN_AUTO_W_NOISE:
				printf("Auto Wireless LAN Interference mitigation is enabled and ");
				if (mode & AUTO_ACTIVE)
					printf("active, ");
				else
					printf("not active, ");

				printf("and noise reduction is enabled. (mode 4)\n");
				break;
			}
		}
		return 0;
	} else {
		mode = INTERFERE_NONE;
		val = strtol(*argv, &endptr, 0);
		if (*endptr != '\0')
			return BCME_USAGE_ERROR;
		if (phytype == WLC_PHY_TYPE_AC) {
			if (val > ACPHY_ACI_MAX_MODE) {
				printf("ACPHY Interference mode > ACPHY_ACI_MAX_MODE!\n");
				return -1;
			} else if ((val & ACPHY_LPD_PREEMPTION) && !(val & ACPHY_ACI_PREEMPTION)) {
				fprintf(stderr, "Low Power Detect Preemption (bit 5)"
						" requires Preemption (bit3) to be enabled\n");
				return BCME_USAGE_ERROR;
			} else {
				mode = val;
			}
		} else {
			switch (val) {
			case 0:
				mode = INTERFERE_NONE;
				break;
			case 1:
				mode = NON_WLAN;
				break;
			case 2:
				mode = WLAN_MANUAL;
				break;
			case 3:
				mode = WLAN_AUTO;
				break;
			case 4:
				mode = WLAN_AUTO_W_NOISE;
				break;
			default:
				return BCME_BADARG;
			}
		}

		mode = htod32(mode);
		return wlu_set(wl, cmd->set, &mode, sizeof(mode));
	}
}

static int
wl_interfere_override(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int val;
	char *endptr;
	int mode;
	wlc_rev_info_t revinfo;
	uint32 phytype;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (!*++argv) {
		if (cmd->get < 0)
			return -1;
		if ((ret = wlu_get(wl, cmd->get, &mode, sizeof(mode))) < 0) {
			return ret;
		}
		printf("\nMode = %d. Following ACI modes :\n", mode);
		mode = dtoh32(mode);
		if (phytype == WLC_PHY_TYPE_AC) {
			if (mode == INTERFERE_OVRRIDE_OFF)
				printf("Interference override disabled.\n");
			else if (mode == INTERFERE_NONE)
				printf("Interference override NONE, "
				       "all mitigation disabled. (mode 0)\n");
			else {
				printf("\nInterference override mode = %d. Following ACI modes "
				       "are enabled:\n", mode);
				if (mode & ACPHY_ACI_GLITCHBASED_DESENSE)
					printf("\tbit-mask %d:  Receiver Desense based on glitch "
					       "count\n",
					       ACPHY_ACI_GLITCHBASED_DESENSE);
				if (mode & ACPHY_ACI_HWACI_PKTGAINLMT)
					printf("\tbit-mask %d:  Limit pktgain based on hwaci "
					       "(high pwr aci)\n",
					       ACPHY_ACI_HWACI_PKTGAINLMT);
				if (mode & ACPHY_ACI_W2NB_PKTGAINLMT)
					printf("\tbit-mask %d:  Limit pktgain based on w2/nb "
					       "(high pwr aci)\n",
					       ACPHY_ACI_W2NB_PKTGAINLMT);
				if (mode & ACPHY_ACI_PREEMPTION)
					printf("\tbit-mask %d:  Preemption is enabled\n",
					       ACPHY_ACI_PREEMPTION);
				if (mode & ACPHY_HWACI_MITIGATION)
					printf("\tbit-mask %d: HW ACI Detection + Mitigation\n",
					       ACPHY_HWACI_MITIGATION);
				if (mode & ACPHY_LPD_PREEMPTION)
					printf("\tbit-mask %d: Low Power Detect Preemption\n",
					       ACPHY_LPD_PREEMPTION);
				if (mode & ACPHY_HWOBSS_MITIGATION)
					printf("\tbit-mask %d: OBSS Detection + Mitigation\n",
					       ACPHY_HWOBSS_MITIGATION);
				if (mode & ACPHY_ACI_ELNABYPASS)
					printf("\tbit-mask %d: ELNA-BYPASS on very high-pwr "
					       "signal\n", ACPHY_ACI_ELNABYPASS);
				if (mode & ACPHY_MCLIP_ACI_MIT)
					printf("\tbit-mask %d: MCLIP ACI mitigation enabled\n",
					       ACPHY_MCLIP_ACI_MIT);
			}
			printf("\n");
		} else {
			switch (mode) {
			case INTERFERE_NONE:
				printf("Interference override NONE, "
				"all mitigation disabled. (mode 0)\n");
				break;
			case NON_WLAN:
				printf("Interference override enabled. "
					" Non-wireless LAN Interference mitigation is enabled."
					" (mode 1)\n");
				break;
			case WLAN_MANUAL:
				printf("Interference override enabled.  "
					" Wireless LAN Interference mitigation is enabled."
					" (mode 2)\n");
				break;
			case WLAN_AUTO:
				printf("Interference override enabled. "
					" Interference mitigation is enabled and ");
				if (mode & AUTO_ACTIVE)
					printf("active. (mode 3)\n");
				else
					printf("not active. (mode 3)\n");
				break;
			case WLAN_AUTO_W_NOISE:
				printf("Interference override enabled. "
					" Interference mitigation is enabled and ");
				if (mode & AUTO_ACTIVE)
					printf("active, ");
				else
					printf("not active, ");
				printf("and noise reduction is enabled. (mode 4)\n");
				break;
			case INTERFERE_OVRRIDE_OFF:
				printf("Interference override disabled.\n");
				break;
			}
		}
		return 0;
	} else {
		mode = INTERFERE_NONE;
		val = strtol(*argv, &endptr, 0);
		if (*endptr != '\0')
			return BCME_USAGE_ERROR;
		if (phytype == WLC_PHY_TYPE_AC) {
			if (val > ACPHY_ACI_MAX_MODE) {
				return -1;
			} else if ((val & ACPHY_LPD_PREEMPTION) && !(val & ACPHY_ACI_PREEMPTION)) {
				fprintf(stderr, "Low Power Detect Preemption (bit 5)"
						" requires Preemption (bit3) to be enabled\n");
				return BCME_USAGE_ERROR;
			} else {
				mode = val;
			}
		} else {
			switch (val) {
			case 0:
				mode = INTERFERE_NONE;
				break;
			case 1:
				mode = NON_WLAN;
				break;
			case 2:
				mode = WLAN_MANUAL;
				break;
			case 3:
				mode = WLAN_AUTO;
				break;
			case 4:
				mode = WLAN_AUTO_W_NOISE;
				break;
			case INTERFERE_OVRRIDE_OFF:
				mode = INTERFERE_OVRRIDE_OFF;
				break;
			default:
				return BCME_BADARG;
			}
		}

		mode = htod32(mode);
		return wlu_set(wl, cmd->set, &mode, sizeof(mode));
	}
}

#define ACI_SPIN	"spin"
#define ACI_ENTER	"enter"
#define ACI_EXIT	"exit"
#define ACI_GLITCH	"glitch"

#define NPHY_ACI_ADCPWR_ENTER "adcpwr_enter"
#define NPHY_ACI_ADCPWR_EXIT "adcpwr_exit"
#define NPHY_ACI_REPEAT_CTR "repeat"
#define NPHY_ACI_NUM_SAMPLES "samples"
#define NPHY_ACI_UNDETECT "undetect_sz"
#define NPHY_ACI_LOPWR "loaci"
#define NPHY_ACI_MDPWR "mdaci"
#define NPHY_ACI_HIPWR "hiaci"
#define NPHY_ACI_NOISE_NOASSOC_GLITCH_TH_UP "nphy_noise_noassoc_glitch_th_up"
#define NPHY_ACI_NOISE_NOASSOC_GLITCH_TH_DN "nphy_noise_noassoc_glitch_th_dn"
#define NPHY_ACI_NOISE_ASSOC_GLITCH_TH_UP "nphy_noise_assoc_glitch_th_up"
#define NPHY_ACI_NOISE_ASSOC_GLITCH_TH_DN "nphy_noise_assoc_glitch_th_dn"
#define NPHY_ACI_NOISE_ASSOC_ACI_GLITCH_TH_UP "nphy_noise_assoc_aci_glitch_th_up"
#define NPHY_ACI_NOISE_ASSOC_ACI_GLITCH_TH_DN "nphy_noise_assoc_aci_glitch_th_dn"
#define NPHY_ACI_NOISE_NOASSOC_ENTER_TH "nphy_noise_noassoc_enter_th"
#define NPHY_ACI_NOISE_ASSOC_ENTER_TH "nphy_noise_assoc_enter_th"
#define NPHY_ACI_NOISE_ASSOC_RX_GLITCH_BADPLCP_ENTER_TH \
"nphy_noise_assoc_rx_glitch_badplcp_enter_th"
#define NPHY_ACI_NOISE_ASSOC_CRSIDX_INCR "nphy_noise_assoc_crsidx_incr"
#define NPHY_ACI_NOISE_NOASSOC_CRSIDX_INCR "nphy_noise_noassoc_crsidx_incr"
#define NPHY_ACI_NOISE_CRSIDX_DECR "nphy_noise_crsidx_decr"

#if defined(BWL_FILESYSTEM_SUPPORT)
#if !defined(DONGLEBUILD)
static int
wl_do_samplecollect_n(void *wl, wl_samplecollect_args_t *collect, uint8 *buff, FILE *fp)
{
	uint16 nbytes;
	int ret = 0;

	ret = wlu_iovar_getbuf(wl, "sample_collect", collect, sizeof(wl_samplecollect_args_t),
		buff, WLC_SAMPLECOLLECT_MAXLEN);

	if (ret)
		return ret;

	/* bytes 1:0 indicate capture length */
	while ((nbytes = ltoh16_ua(buff))) {
		nbytes += 2;
		if (fp == NULL) {
			ret = base64_output(buff, nbytes);
		} else {
			ret = fwrite(buff, 1, nbytes, fp);
		}
		if (ret != nbytes) {
			fprintf(stderr, "Error writing %d bytes to file, rc %d!\n",
				nbytes, ret);
			ret = -1;
			break;
		} else {
			if (fp != NULL) {
				fprintf(stderr, "Wrote %d bytes\n", nbytes);
			}
		}
		buff += nbytes;
	}
	return ret;
}

static int
wl_do_samplecollect(void *wl, wl_samplecollect_args_t *collect, int sampledata_version,
	uint32 *buff, FILE *fp)
{
	uint16 nbytes, tag;
	uint32 flag, *header, sync;
	uint8 *ptr;
	int err;
	wl_sampledata_t *sample_collect;
	wl_sampledata_t sample_data, *psample;

	err = wlu_iovar_getbuf(wl, "sample_collect", collect, sizeof(wl_samplecollect_args_t),
		buff, WLC_SAMPLECOLLECT_MAXLEN);

	if (err)
		return err;

	sample_collect = (wl_sampledata_t *)buff;
	header = (uint32 *)&sample_collect[1];
	tag = ltoh16_ua(&sample_collect->tag);
	if (tag != WL_SAMPLEDATA_HEADER_TYPE) {
		fprintf(stderr, "Expect SampleData Header type %d, receive type %d\n",
			WL_SAMPLEDATA_HEADER_TYPE, tag);
		return -1;
	}

	nbytes = ltoh16_ua(&sample_collect->length);
	flag = ltoh32_ua(&sample_collect->flag);
	sync = ltoh32_ua(&header[0]);
	if (sync != 0xACDC2009) {
		fprintf(stderr, "Header sync word mismatch (0x%08x)\n", sync);
		return -1;
	}

	if (fp == NULL) {
		err = base64_output((uint8 *)header, nbytes);
	} else {
		err = fwrite((uint8 *)header, 1, nbytes, fp);
	}
	if (err != (int)nbytes)
		  fprintf(stderr, "Failed write file-header to file %d\n", err);

	memset(&sample_data, 0, sizeof(wl_sampledata_t));
	sample_data.version = sampledata_version;
	sample_data.size = htol16(sizeof(wl_sampledata_t));
	flag = 0;
	/* new format, used in htphy */
	do {
		sample_data.tag = htol16(WL_SAMPLEDATA_TYPE);
		sample_data.length = htol16(WLC_SAMPLECOLLECT_MAXLEN);
		/* mask seq# */
	        sample_data.flag = htol32((flag & 0xff));

		err = wlu_iovar_getbuf(wl, "sample_data", &sample_data, sizeof(wl_sampledata_t),
			buff, WLC_SAMPLECOLLECT_MAXLEN);
		if (err) {
			fprintf(stderr, "Error reading back sample collected data\n");
			err = -1;
			break;
		}

		ptr = (uint8 *)buff + sizeof(wl_sampledata_t);
		psample = (wl_sampledata_t *)buff;
		tag = ltoh16_ua(&psample->tag);
		nbytes = ltoh16_ua(&psample->length);
		flag = ltoh32_ua(&psample->flag);
		if (tag != WL_SAMPLEDATA_TYPE) {
			fprintf(stderr, "Expect SampleData type %d, receive type %d\n",
				WL_SAMPLEDATA_TYPE, tag);
			err = -1;
			break;
		}
		if (nbytes == 0) {
			fprintf(stderr, "Done retrieving sample data\n");
			err = -1;
			break;
		}

		if (fp == NULL) {
			err = base64_output(ptr, nbytes);
		} else {
			err = fwrite(ptr, 1, nbytes, fp);
		}

		if (err != (int)nbytes) {
			fprintf(stderr, "Error writing %d bytes to file, rc %d!\n",
				(int)nbytes, err);
			err = -1;
			break;
		} else {
			if (fp != NULL) {
				printf("Wrote %d bytes\n", err);
			}
			err = 0;
		}
	} while (flag & WL_SAMPLEDATA_MORE_DATA);
	return err;
}

static void
base64_start()
{
	base64_buf_index = 0;
	base64_line_length = 0;
}

static uint
base64_output(uint8 *buf1, uint len)
{
	uint i;
	char out[5];

	for (i = 0; i < len; i++) {
		// Store this byte in the buffer.
		base64_buf[base64_buf_index++] = buf1[i];
		if (base64_buf_index < 3) {
			continue;
		}

		// 3 bytes in the buffer: encode as 4 base64 characters.
		out[0] = basis_64[(base64_buf[0] >> 2) & 0x3F];
		out[1] = basis_64[((base64_buf[0] & 0x3) << 4) | ((base64_buf[1] & 0xF0) >> 4)];
		out[2] = basis_64[((base64_buf[1] & 0xF) << 2) | ((base64_buf[2] & 0xC0) >> 6)];
		out[3] = basis_64[base64_buf[2] & 0x3F];
		out[4] = '\0';
		base64_buf_index = 0;

		if (base64_line_length >= 76) {
			fputs("\n", stdout);
			base64_line_length = 0;
		}
		base64_line_length += 4;
		fputs(out, stdout);
	}

	return i;
}

static void
base64_output_finish()
{
	char out[6];

	if (base64_buf_index == 0) {
		return;
	}

	// Write remaining bytes.
	out[0] = basis_64[(base64_buf[0] >> 2) & 0x3F];
	if (base64_buf_index == 1) {
		out[1] = basis_64[((base64_buf[0] & 0x3) << 4)];
		out[2] = '=';
	} else {
		out[1] = basis_64[((base64_buf[0] & 0x3) << 4) | ((base64_buf[1] & 0xF0) >> 4)];
		out[2] = basis_64[((base64_buf[1] & 0xF) << 2)];
	}
	out[3] = '=';
	out[4] = '\n';
	out[5] = '\0';
	base64_buf_index = 0;

	if (base64_line_length >= 76) {
		fputs("\n", stdout);
		base64_line_length = 0;
	}
	base64_line_length += 4;
	fputs(out, stdout);
}
#endif /* !defined(DONGLEBUILD) */
#endif /* defined(BWL_FILESYSTEM_SUPPORT) */

static int
wl_sample_collect(void *wl, cmd_t *cmd, char **argv)
{
#if !defined(BWL_FILESYSTEM_SUPPORT)
	UNUSED_PARAMETER(wl); UNUSED_PARAMETER(cmd); UNUSED_PARAMETER(argv);
	return -1;
#elif defined(DONGLEBUILD)
	UNUSED_PARAMETER(wl); UNUSED_PARAMETER(cmd); UNUSED_PARAMETER(argv);
	return 0;
#else
	int ret = -1;
	uint8 *buff = NULL;
	wl_samplecollect_args_t collect;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	uint32 phyrev;
	const char *fname = "sample_collect.dat";
	FILE *fp = NULL;
	bool use_base64 = FALSE;

	/* Default setting for sampledata_version */
	int sampledata_version = htol16(WL_SAMPLEDATA_T_VERSION);

	UNUSED_PARAMETER(cmd);

	memset(&revinfo, 0, sizeof(revinfo));
	if ((ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo))) < 0)
		return ret;

	phytype = dtoh32(revinfo.phytype);
	phyrev = dtoh32(revinfo.phyrev);

	/* Assign some default params first */
	/* 60us is roughly the max we can store (for NPHY with NREV < 7). */
	collect.coll_us = 60;
	collect.cores = -1;
	collect.bitStart = -1;
	/* extended settings */
	collect.trigger = TRIGGER_NOW;
	collect.mode = 1;
	collect.post_dur = 10;
	collect.pre_dur = 10;
	collect.gpio_sel = 0;
	collect.gpioCapMask = (uint32)-1;
	collect.downsamp = FALSE;
	collect.be_deaf = FALSE;
	collect.timeout = 65500;
	collect.agc = FALSE;
	collect.filter = FALSE;
	collect.trigger_state = 0;
	collect.module_sel1 = 2;
	collect.module_sel2 = 6;
	collect.nsamps = 2048;
	collect.version = WL_SAMPLECOLLECT_T_VERSION;
	collect.length = sizeof(wl_samplecollect_args_t);
	collect.gpio_collection = 0;

	/* Skip the command name */
	argv++;
	ret = -1;
	while (*argv) {
		char *s = *argv;

		if (!strcmp(s, "--base64")) {
			use_base64 = TRUE;
			argv += 1;
			continue;
		}

		if (argv[1] == NULL) {
			ret = BCME_USAGE_ERROR;
			goto exit;
		}

		if (!strcmp(s, "-f")) {
			fname = argv[1];
		} else if (!strcmp(s, "-u"))
			collect.coll_us = atoi(argv[1]);
		else if (!strcmp(s, "-c"))
			collect.cores = atoi(argv[1]);
		/* extended settings */
		else if (!strcmp(s, "-t")) {
			/* event trigger */
			if (!strcmp(argv[1], "now"))
				collect.trigger = TRIGGER_NOW;
			else if (!strcmp(argv[1], "crs"))
				collect.trigger = TRIGGER_CRS;
			else if (!strcmp(argv[1], "crs_deassert"))
				collect.trigger = TRIGGER_CRSDEASSERT;
			else if (!strcmp(argv[1], "good_fcs"))
				collect.trigger = TRIGGER_GOODFCS;
			else if (!strcmp(argv[1], "bad_fcs"))
				collect.trigger = TRIGGER_BADFCS;
			else if (!strcmp(argv[1], "bad_plcp"))
				collect.trigger = TRIGGER_BADPLCP;
			else if (!strcmp(argv[1], "crs_glitch"))
				collect.trigger = TRIGGER_CRSGLITCH;
			else if (!strcmp(argv[1], "good_ba"))
				collect.trigger = TRIGGER_GOOD_BLOCKACK;
			else if (!strcmp(argv[1], "bad_ba"))
				collect.trigger = TRIGGER_BAD_BLOCKACK;
			else {
				fprintf(stderr, "Unsupported trigger \"%s\"\n", argv[1]);
				ret = BCME_USAGE_ERROR;
				goto exit;
			}
		}
		else if (!strcmp(s, "-m")) {
			if (!strcmp(argv[1], "gpio")) {
				if (phytype == WLC_PHY_TYPE_HT) {
					collect.mode = 4;
				} else {
					/* MIMOPHY */
					collect.mode = 0xff;
				}
			} else {
			collect.mode = atoi(argv[1]);
			}
		}
		else if (!strcmp(s, "-k"))
			collect.gpioCapMask = atoi(argv[1]);
		else if (!strcmp(s, "-s"))
			collect.bitStart = atoi(argv[1]);
		else if (!strcmp(s, "-b"))
			collect.pre_dur = atoi(argv[1]);
		else if (!strcmp(s, "-a"))
			collect.post_dur = atoi(argv[1]);
		else if (!strcmp(s, "-g"))
			collect.gpio_sel = atoi(argv[1]);
		else if (!strcmp(s, "-d"))
			collect.downsamp = atoi(argv[1]);
		else if (!strcmp(s, "-e"))
			collect.be_deaf = atoi(argv[1]);
		else if (!strcmp(s, "-i"))
			collect.timeout = atoi(argv[1]);
		else if (!strcmp(s, "--agc")) {
			/* perform software agc for sample collect */
			collect.agc = atoi(argv[1]);
		}
		else if (!strcmp(s, "--filter")) {
			/* Set HPC for LPF to lowest possible value (0x1) */
			collect.filter = atoi(argv[1]);
		}
		else if (!strcmp(s, "-v"))
			 sampledata_version = atoi(argv[1]);
		else if (!strcmp(s, "-s"))
			collect.trigger_state = atoi(argv[1]);
		else if (!strcmp(s, "-x"))
			collect.module_sel1 = atoi(argv[1]);
		else if (!strcmp(s, "-y"))
			collect.module_sel2 = atoi(argv[1]);
		else if (!strcmp(s, "-n"))
			collect.nsamps = atoi(argv[1]);
		else {
			ret = BCME_USAGE_ERROR;
			goto exit;
		}

		argv += 2;
	}

	buff = CALLOC(WLC_SAMPLECOLLECT_MAXLEN);
	if (buff == NULL) {
		fprintf(stderr, "Failed to allocate dump buffer of %d bytes\n",
			WLC_SAMPLECOLLECT_MAXLEN);
		return BCME_NOMEM;
	}

	// For base64 output, use NULL fp and default to stdout.
	if (use_base64) {
		base64_start();
	} else {
		if ((fp = fopen(fname, "wb")) == NULL) {
			fprintf(stderr, "Problem opening file %s\n", fname);
			ret = BCME_BADARG;
			goto exit;
		}
	}

	if ((phytype == WLC_PHY_TYPE_HT) || (phytype == WLC_PHY_TYPE_AC)) {
		ret = wl_do_samplecollect(wl, &collect, sampledata_version, (uint32 *)buff, fp);
	} else if (phytype == WLC_PHY_TYPE_N) {
		if (phyrev < 7) {
			//coverity[uninit_use_in_call]
			ret = wl_do_samplecollect_n(wl, &collect, buff, fp);
			//coverity[uninit_use_in_call]
		} else {
			ret = wl_do_samplecollect(wl, &collect, sampledata_version,
				(uint32 *)buff, fp);
		}
	}

	if (use_base64) {
		base64_output_finish();
	}

exit:
	if (buff) free(buff);
#ifndef ATE_BUILD
	if (fp) fclose(fp);
#endif
	return ret;
#endif /* !BWL_FILESYSTEM_SUPPORT */
}

static int
wl_test_tssi(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int val;
	char* endptr = NULL;

	/* toss the command name */
	argv++;

	if (!*argv)
		return BCME_USAGE_ERROR;

	val = htod32(strtol(*argv, &endptr, 0));
	if (*endptr != '\0') {
		/* not all the value string was parsed by strtol */
		printf("set: error parsing value \"%s\" as an integer\n", *argv);
		return BCME_USAGE_ERROR;
	}

	ret = wlu_iovar_getbuf(wl, cmd->name, &val, sizeof(val),
	                      buf, WLC_IOCTL_MAXLEN);

	if (ret)
		return ret;

	val = dtoh32(*(int*)buf);

	wl_printint(val);

	return ret;
}

static int
wl_test_tssi_offs(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int val;
	char* endptr = NULL;

	/* toss the command name */
	argv++;

	if (!*argv)
		return BCME_USAGE_ERROR;

	val = htod32(strtol(*argv, &endptr, 0));
	if (*endptr != '\0') {
		/* not all the value string was parsed by strtol */
		printf("set: error parsing value \"%s\" as an integer\n", *argv);
		return BCME_USAGE_ERROR;
	}

	ret = wlu_iovar_getbuf(wl, cmd->name, &val, sizeof(val),
	                      buf, WLC_IOCTL_MAXLEN);

	if (ret)
		return ret;

	val = dtoh32(*(int*)buf);

	wl_printint(val);

	return ret;
}

static int
wl_test_idletssi(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int val;
	char* endptr = NULL;

	/* toss the command name */
	argv++;

	if (!*argv)
		return BCME_USAGE_ERROR;

	val = htod32(strtol(*argv, &endptr, 0));
	if (*endptr != '\0') {
		/* not all the value string was parsed by strtol */
		printf("set: error parsing value \"%s\" as an integer\n", *argv);
		return -1;
	}

	if ((ret = wlu_iovar_getbuf(wl, cmd->name, &val, sizeof(val),
		buf, WLC_IOCTL_MAXLEN)) >= 0) {
		val = dtoh32(*(int*)buf);
		wl_printint(val);
	}

	return ret;
}

static int
wl_test_idletssi_pa1(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int val;
	char* endptr = NULL;

	/* toss the command name */
	argv++;

	if (!*argv)
		return BCME_USAGE_ERROR;

	val = htod32(strtol(*argv, &endptr, 0));
	if (*endptr != '\0') {
		/* not all the value string was parsed by strtol */
		printf("set: error parsing value \"%s\" as an integer\n", *argv);
		return -1;
	}

	if ((ret = wlu_iovar_getbuf(wl, cmd->name, &val, sizeof(val),
		buf, WLC_IOCTL_MAXLEN)) >= 0) {
		val = dtoh32(*(int*)buf);
		wl_printint(val);
	}

	return ret;
}

static int
wl_phy_tssislope(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int val;
	char* endptr = NULL;

	/* toss the command name */
	argv++;

	if (!*argv)
		return BCME_USAGE_ERROR;

	val = htod32(strtol(*argv, &endptr, 0));
	if (*endptr != '\0') {
		/* not all the value string was parsed by strtol */
		printf("set: error parsing value \"%s\" as an integer\n", *argv);
		return BCME_USAGE_ERROR;
	}

	ret = wlu_iovar_getbuf(wl, cmd->name, &val, sizeof(val),
	                      buf, WLC_IOCTL_MAXLEN);

	if (ret)
		return ret;

	val = dtoh32(*(int*)buf);

	wl_printint(val);

	return ret;
}

static int
wl_phy_tssidelta(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int val;
	char* endptr = NULL;

	/* toss the command name */
	argv++;

	if (!*argv)
		return BCME_USAGE_ERROR;

	val = htod32(strtol(*argv, &endptr, 0));
	if (*endptr != '\0') {
		/* not all the value string was parsed by strtol */
		printf("set: error parsing value \"%s\" as an integer\n", *argv);
		return BCME_USAGE_ERROR;
	}

	ret = wlu_iovar_getbuf(wl, cmd->name, &val, sizeof(val),
	                      buf, WLC_IOCTL_MAXLEN);

	if (ret)
		return ret;

	val = dtoh32(*(int*)buf);

	wl_printint(val);

	return ret;
}

static int
wl_phy_rssiant(void *wl, cmd_t *cmd, char **argv)
{
	uint32 antindex;
	int buflen, err;
	char *param;
	int16 antrssi;

	if (!*++argv) {
		printf(" Usage: %s antenna_index[0-3]\n", cmd->name);
		return BCME_USAGE_ERROR;
	}

	antindex = htod32(atoi(*argv));

	strcpy(buf, "nphy_rssiant");
	buflen = strlen(buf) + 1;
	param = (char *)(buf + buflen);
	memcpy(param, (char*)&antindex, sizeof(antindex));

	if ((err = wlu_get(wl, cmd->get, buf, WLC_IOCTL_MAXLEN)) < 0)
		return err;

	antindex = dtoh32(antindex);
	antrssi = dtoh16(*(int16 *)buf);
	printf("\nnphy_rssiant ant%d = %d\n", antindex, antrssi);

	return 0;
}

static int
wl_pkteng_stats(void *wl, cmd_t *cmd, char **argv)
{
	wl_pkteng_stats_t *stats;
	void *ptr = NULL;
	int err, argc, opt_err;
	uint16 *pktstats;
	int i, j;
	miniopt_t to;
	uint8 gain_correct = 0;
	const char* fn_name = "wl_pkteng_stats";
	int32 tmp;

	/* arg count */
	for (argc = 0; argv[argc]; argc++);

	if (argc != 0) {
		miniopt_init(&to, fn_name, NULL, FALSE);
		while ((opt_err = miniopt(&to, argv)) != -1) {
			if (opt_err == 1) {
				err = BCME_USAGE_ERROR;
				goto exit;
			}
			argv += to.consumed;

			if (to.opt == 'g') {
				if (!to.good_int) {
					fprintf(stderr,
						"%s: could not parse \"%s\" as an int"
						" for gain-correction (0, 1)\n",
						fn_name, to.valstr);

					err = BCME_BADARG;
					goto exit;
				}
				if ((to.val < 0) || (to.val > 1)) {
					fprintf(stderr, "%s: invalid gain-correction select %d"
						" (0,1)\n", fn_name, to.val);
					err = BCME_BADARG;
					goto exit;
				}
				gain_correct = to.val & 0xf;
			}
		}
	}

	if ((err = wlu_var_getbuf_sm(wl, cmd->name, &gain_correct, 1, &ptr)) < 0)
		return err;

	stats = ptr;
	stats->rssi = dtoh32(stats->rssi);
	stats->rssi_qdb = dtoh32(stats->rssi_qdb);
	tmp = (stats->rssi << 2) + (stats->rssi_qdb);
	printf("Lost frame count %d\n", dtoh32(stats->lostfrmcnt));

	if (stats->version == 1) {
		/* For rssi format of the following:
		   rssi: rxpwr_qdBm >>2
		   rssi_qdb: rxpwr_qdBm &3
		*/
		if (tmp < 0) {
			tmp = -tmp;
			printf("RSSI -%d.%02d\n", (tmp >> 2), (tmp & 0x3)*25);
		} else {
			printf("RSSI %d.%02d\n", (tmp >> 2), (tmp & 0x3)*25);
		}
	} else {
		printf("RSSI %d.%02d\n", stats->rssi, 25*stats->rssi_qdb);
	}
	printf("Signal to noise ratio %d\n", dtoh32(stats->snr));
	printf("rx1mbps %d rx2mbps %d rx5mbps5 %d\n"
		"rx6mbps %d rx9mbps %d, rx11mbps %d\n"
		"rx12mbps %d rx18mbps %d rx24mbps %d\n"
		"rx36mbps %d rx48mbps %d rx54mbps %d\n",
		stats->rxpktcnt[3], stats->rxpktcnt[1], stats->rxpktcnt[2],
		stats->rxpktcnt[7], stats->rxpktcnt[11], stats->rxpktcnt[0],
		stats->rxpktcnt[6], stats->rxpktcnt[10], stats->rxpktcnt[5],
		stats->rxpktcnt[9], stats->rxpktcnt[4], stats->rxpktcnt[8]);
	pktstats = &stats->rxpktcnt[NUM_80211b_RATES+NUM_80211ag_RATES];
	for (i = 0; i < NUM_80211n_RATES/4; i++) {
		for (j = 0; j < 4; j++) {
			printf("rxmcs%d %d ", j+4*i, pktstats[j+4*i]);
		}
		printf("\n");
	}
	printf("rxmcsother %d\n", stats->rxpktcnt[NUM_80211_RATES]);
	return 0;

exit:
	return err;
}

static int
wl_pkteng_status(void *wl, cmd_t *cmd, char **argv)
{
	int err;
	int status = 0;

	BCM_REFERENCE(argv);
	if ((err = wlu_iovar_get(wl, cmd->name, &status, sizeof(status))) < 0) {
		return err;
	}

	printf("pkteng_status : %d\n", status);
	return 0;
}

static int
wl_phy_txiqcc(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err;
	int32 iqccValues[4];
	int32 value;
	char *endptr;
	int32 a, b, a1, b1;
	int32 core = 0;
	wlc_rev_info_t revinfo;
	uint32 phytype;

	memset(&revinfo, 0, sizeof(revinfo));
	if ((err = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo))) < 0)
		return err;

	phytype = dtoh32(revinfo.phytype);

	/* Advance past command name */
	argv++;

	/* Parse optional -c <core> for non-N-PHY */
	if (phytype != WLC_PHY_TYPE_N && *argv && !strcmp(*argv, "-c")) {
		argv++;
		if (!*argv) {
			fprintf(stderr, "%s: missing argument to -c\n", cmd->name);
			return BCME_BADARG;
		}
		core = strtol(*argv++, &endptr, 0);
		if (*endptr || core < 0 || core >= 4) {
			fprintf(stderr, "%s: invalid core; must be 0-3\n", cmd->name);
			return BCME_BADARG;
		}
	}

	if (phytype != WLC_PHY_TYPE_N) {
		if (!*argv) {
			/* GET: pass core as input parameter, receive [a b] back.
			 * wlu_iovar_getbuf packs name+param into bufptr so the scratch
			 * buffer must be large enough for the packed request too.
			 */
			int32 core_le = htod32(core);
			char getbuf[WLC_IOCTL_SMLEN];
			memset(getbuf, 0, sizeof(getbuf));
			if ((err = wlu_iovar_getbuf(wl, cmd->name,
				&core_le, sizeof(core_le),
				getbuf, sizeof(getbuf))) < 0)
				return err;
			if (memcpy_s(iqccValues, sizeof(iqccValues), getbuf, 2*sizeof(int32)) != 0)
				return -1;
			a = (int16)iqccValues[0];
			b = (int16)iqccValues[1];
			/* sign extend a, b from 10-bit signed to 32-bit */
			a = ((a << 22) >> 22);
			b = ((b << 22) >> 22);
			printf("%d  %d\n", a, b);
		} else {
			/* SET: [int32 core][int32 a][int32 b] */
			int32 setbuf[3];

			setbuf[0] = htod32(core);
			for (i = 0; i < 2; i++) {
				if (!*argv) {
					fprintf(stderr, "%s: expected 2 coefficient values\n",
						cmd->name);
					return BCME_BADARG;
				}
				value = strtol(*argv++, &endptr, 0);
				if (value > 511 || value < -512) {
					return BCME_BADARG;
				}
				setbuf[1 + i] = htod32(value);
			}
			if ((err = wlu_var_setbuf(wl, cmd->name, setbuf, 3*sizeof(int32))) < 0)
				return err;
		}
	} else {
		if (!*argv) {
			if ((err = wlu_iovar_get(wl, cmd->name, iqccValues, 4*sizeof(int32))) < 0)
				return err;
			a = (int16)iqccValues[0];
			b = (int16)iqccValues[1];
			a1 = (int16)iqccValues[2];
			b1 = (int16)iqccValues[3];
			/* sign extend a, b from 10-bit signed to 32-bit */
			a = ((a << 22) >> 22);
			b = ((b << 22) >> 22);
			a1 = ((a1 << 22) >> 22);
			b1 = ((b1 << 22) >> 22);
			printf("%d  %d  %d  %d\n", a, b, a1, b1);
		} else {
			for (i = 0; i < 4; i++) {
				if (!*argv) {
					fprintf(stderr, "%s: expected 4 coefficient values\n",
						cmd->name);
					return BCME_BADARG;
				}
				value = strtol(*argv++, &endptr, 0);
				if (value > 511 || value < -512) {
					return BCME_BADARG;
				}
				iqccValues[i] = value;
			}

			if ((err = wlu_var_setbuf(wl, cmd->name, iqccValues, 4*sizeof(int32))) < 0)
				return err;
		}
	}

	return 0;
}

static int
wl_phy_txlocc(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err;
	int8 loccValues[12];
	int32 value;
	char *endptr;
	int32 core = 0;
	wlc_rev_info_t revinfo;
	uint32 phytype;

	memset(&revinfo, 0, sizeof(revinfo));
	if ((err = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo))) < 0)
		return err;

	phytype = dtoh32(revinfo.phytype);

	/* Advance past command name */
	argv++;

	/* Parse optional -c <core> for non-N-PHY */
	if (phytype != WLC_PHY_TYPE_N && *argv && !strcmp(*argv, "-c")) {
		argv++;
		if (!*argv) {
			fprintf(stderr, "%s: missing argument to -c\n", cmd->name);
			return BCME_BADARG;
		}
		core = strtol(*argv++, &endptr, 0);
		if (*endptr || core < 0 || core >= 4) {
			fprintf(stderr, "%s: invalid core; must be 0-3\n", cmd->name);
			return BCME_BADARG;
		}
	}

	if (phytype != WLC_PHY_TYPE_N) {
		if (!*argv) {
			/* GET: pass core as 4-byte input parameter, receive 6 bytes back.
			 * wlu_iovar_getbuf packs name+param into bufptr so the scratch
			 * buffer must be large enough for the packed request too.
			 */
			int32 core_le = htod32(core);
			char getbuf[WLC_IOCTL_SMLEN];
			memset(getbuf, 0, sizeof(getbuf));
			if ((err = wlu_iovar_getbuf(wl, cmd->name,
				&core_le, sizeof(core_le),
				getbuf, sizeof(getbuf))) < 0)
				return err;
			if (memcpy_s(loccValues, sizeof(loccValues), getbuf, 6) != 0)
				return -1;

			/* sign extend the loccValues */
			loccValues[2] = (loccValues[2] << 3) >> 3;
			loccValues[3] = (loccValues[3] << 3) >> 3;
			loccValues[4] = (loccValues[4] << 3) >> 3;
			loccValues[5] = (loccValues[5] << 3) >> 3;

			printf("%d  %d  %d  %d  %d  %d\n", loccValues[0],
				loccValues[1], loccValues[2], loccValues[3],
				loccValues[4], loccValues[5]);
		} else {
			/* SET: [int32 core][di dq ei eq fi fq] */
			uint8 setbuf[sizeof(int32) + 6];
			int32 core_le = htod32(core);
			int8 *coef = (int8 *)(setbuf + sizeof(int32));

			if (memcpy_s(setbuf, sizeof(setbuf), &core_le, sizeof(int32)) != 0)
				return -1;
			for (i = 0; i < 6; i++) {
				if (!*argv) {
					fprintf(stderr, "%s: expected 6 coefficient values\n",
						cmd->name);
					return BCME_BADARG;
				}
				value = strtol(*argv++, &endptr, 0);
				if ((i >= 2) && (value > 15 || value < -15)) {
					return BCME_BADARG;
				}
				coef[i] = (int8)value;
			}
			if ((err = wlu_var_setbuf(wl, cmd->name, setbuf, sizeof(setbuf))) < 0)
				return err;
		}
	} else {
		if (!*argv) {
			if ((err = wlu_iovar_get(wl, cmd->name, loccValues,
				sizeof(loccValues))) < 0)
				return err;

			/* sign extend the loccValues */
			loccValues[2] = (loccValues[2] << 3) >> 3;
			loccValues[3] = (loccValues[3] << 3) >> 3;
			loccValues[4] = (loccValues[4] << 3) >> 3;
			loccValues[5] = (loccValues[5] << 3) >> 3;
			loccValues[8] = (loccValues[8] << 3) >> 3;
			loccValues[9] = (loccValues[9] << 3) >> 3;
			loccValues[10] = (loccValues[10] << 3) >> 3;
			loccValues[11] = (loccValues[11] << 3) >> 3;

			printf("%d  %d  %d  %d  %d  %d  %d  %d  %d  %d  %d  %d\n", loccValues[0],
				loccValues[1], loccValues[2], loccValues[3], loccValues[4],
				loccValues[5], loccValues[6], loccValues[7], loccValues[8],
				loccValues[9], loccValues[10], loccValues[11]);
		} else {
			for (i = 0; i < 12; i++) {
				if (!*argv) {
					fprintf(stderr, "%s: expected 12 coefficient values\n",
						cmd->name);
					return BCME_BADARG;
				}
				value = strtol(*argv++, &endptr, 0);
				if (((i < 2) && (value > 63 || value < -64)) ||
					((i >= 2) && (value > 15 || value < -15))) {
					return BCME_BADARG;
				}
				loccValues[i] = (int8)value;
			}

			if ((err = wlu_var_setbuf(wl, cmd->name, loccValues, 12*sizeof(int8))) < 0)
				return err;
		}
	}

	return 0;
}

static int
wl_rssi_cal_freq_grp_2g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	uint8 nvramValues[14];
	char *endptr;
	uint8 N = 0;

	if (!*++argv) {
		/* Reading the NVRAM variable */
		if ((err = wlu_iovar_get(wl, cmd->name, nvramValues, sizeof(nvramValues))) < 0)
			return err;

		N = 14; /* 14 corresponds to number of channels in 2g */

		for (i = 0; i < N-2; i++) {
			printf("0x%x%x,", nvramValues[i], nvramValues[i+1]);
			i++;
		}
		printf("0x%x%x\n", nvramValues[i], nvramValues[i+1]);
	} else {
		/* Writing to NVRAM variable */

		char *splt;
		int8 tmp;
		splt = strtok(*argv, ",");

		/* N = 14 corresponds to number of channels in 2g */
		/* N = N /2 to package 2 channel's nibbles into 1 byte */
		N = 7;

		i = 0;
		while (splt != NULL) {
			/* Splitting the input based on charecter ','
			 * Further each byte is divided into 2 nibbles
			 * and saved into 2 elements of array.
			 */
			tmp = strtol(splt, &endptr, 0);
			nvramValues[i] = (tmp >> 4) & 0xf;
			i++;
			nvramValues[i] = tmp & 0xf;
			splt = strtok(NULL, ",");
			i++;
		}
		if (i != 14) {
			printf("Insufficient arguments\n");
			return BCME_BADARG;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, nvramValues, N*2*sizeof(int8))) < 0)
			return err;
	}

	return 0;
}

static int
wl_phy_rssi_gain_delta_2g_sub(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28];
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	uint8 N = 0;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0) {
			return err;
		}
		N = 27; /* 9 entries per core, 43602WLCSP - 27 MAX entried;
					 * 4350 - 18 MAX entries; 4345 9 MAX entries
					 */
		for (i = 0; i < N; i++) {
			if (i%9 == 0 && i > 0) {
				printf("\n");
				if (deltaValues[i] == -1) {
					break;
				}
			}

			printf("%d ", deltaValues[i]);
		}
		if (i == N)
			printf("\n");
	} else {
		int argc = 0;
		int index = 0;
		while (argv[argc])
			argc++;

		/* ACPHY : 8/9 entries for a core; core 0 delta's can be
		 * given with or with out core_num as first element
		 */
		N = argc;

		if (!(N == 9 || N == 8 || N == 16 || N == 24)) {
		  printf("Incorrect number of arguments.\n");
		  return 0;
		}

		for (i = 0; i < N; i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 63 || value < -64)) {
				return BCME_BADARG;
			}
			if (argc == 9) {
				/* If number of arguments is 9, then core
				 * number has been provided.
				 * And 8 elements related to 2
				 * (BWs - 20 n 40) and 4 gain settings
				 * (elna_on, elna_off, rout_1, rout_2) are
				 * provided. So, 2 * 4 = 8 + 1 core_num = 9
				 */
				deltaValues[i] = (int8)value;
			} else {
				/* If the number of elements is not eq to 9,
				 * then, core number was not provided.
				 * So, if only 8 elements are provided, only
				 * core 0's info is given. So, for i = 0,
				 * deltaValues element is 0 (core_num). If 16
				 * elements are provided, then core 0 and 1's info is
				 * provided. So, i =0 element has core_num = 0,
				 * then, next 8 elements are core 0's
				 * deltas. For i = 8, core 1's core_num = 1
				 * is inserted into deltaValues array.
				 * Similarly for third core data.
				 */
				if (i == 0) {
					deltaValues[index] = 0;
					index++;
				} else if (i == 8) {
					deltaValues[index] = 1;
					index++;
				} else if (i == 16) {
					deltaValues[index] = 2;
					index++;
				}
				deltaValues[index] = (int8)value;
				index++;
			}
		}
		/* If argc == 8, then only 1 core's info was given,
		 * so, setbuf() is called once.
		 * If argc == 16 then core 0 and 1's info was given.
		 * So, setbuf() is called twice.
		 * If argc == 24 then core 0, 1 and 2's info was given.
		 * So, setbuf() is called thrice.
		 */
		if ((err = wlu_var_setbuf(wl, cmd->name,
		     deltaValues, 9*sizeof(int8))) < 0)
			return err;
		if (argc >= 16) {
			if ((err = wlu_var_setbuf(wl, cmd->name,
			      deltaValues + 9, 9*sizeof(int8))) < 0)
				return err;
		}
		if (argc == 24) {
			if ((err = wlu_var_setbuf(wl, cmd->name,
			     deltaValues + 18, 9*sizeof(int8))) < 0)
				return err;
		}
	}

	return 0;
}

static int
wl_phy_rssi_gain_delta_2g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[18];
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	uint8 N = 0;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
		if (phytype == WLC_PHY_TYPE_AC)
			N = 15; /* ACPHY: 3 cores max x 5 entries */
		for (i = 0; i < N; i++) {
			if ((phytype == WLC_PHY_TYPE_AC) && (i%5 == 0)) {
				if (i > 0) printf("\n");
				if (deltaValues[i] == -1) break;
			}
			printf("%d ", deltaValues[i]);
		}
		if (i == N)
			printf("\n");
	} else {
		int argc = 0;
		int index = 0;
		while (argv[argc])
			argc++;
		if (phytype == WLC_PHY_TYPE_AC) {
			/* N = 5;  ACPHY : 5 entries for a core */
			N = argc;
		}

		for (i = 0; i < N; i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 63 || value < -64)) {
				return BCME_BADARG;
			}
			if (argc == 5) {
				/* If number of arguments is 5, then core number has been provided.
				 * And 8 elements related to 2 (BWs - 20 n 40) and 2 gain settings
				 * (elna_on, elna_off) are provided. So, 2 * 2 = 4 + 1 core_num = 5
				 */
				deltaValues[i] = (int8)value;
			} else {
				/* If the number of elements is not eq to 5,
				 * then, core number was not provided.
				 * So, if only 4 elements are provided, only
				 * core 0's info is given. So, for i = 0,
				 * deltaValues element is 0 (core_num). If 8
				 * elements are provided, then core 0 and 1's info is
				 * provided. So, i =0 element has core_num = 0,
				 * then, next 4 elements are core 0's
				 * deltas. For i = 4, core 1's core_num = 1
				 * is inserted into deltaValues array.
				 * Similarly for third core data.
				 */
				if (i == 0) {
					deltaValues[index] = 0;
					index++;
				} else if (i == 4) {
					deltaValues[index] = 1;
					index++;
				} else if (i == 8) {
					deltaValues[index] = 2;
					index++;
				}
				deltaValues[index] = (int8)value;
				index++;
			}

		}
		/* If argc == 4, then only 1 core's info was given,
		 * so, setbuf() is called once.
		 * If argc == 8 then core 0 and 1's info was given.
		 * So, setbuf() is called twice.
		 * If argc == 12 then core 0, 1 and 2's info was given.
		 * So, setbuf() is called thrice.
		 */
		if ((err = wlu_var_setbuf(wl, cmd->name,
		     deltaValues, 5*sizeof(int8))) < 0)
			return err;
		if (argc >= 8) {
			if ((err = wlu_var_setbuf(wl, cmd->name,
			     deltaValues + 5, 5*sizeof(int8))) < 0)
				return err;
		}
		if (argc == 12) {
			if ((err = wlu_var_setbuf(wl, cmd->name,
			     deltaValues + 10, 5*sizeof(int8))) < 0)
				return err;
		}

	}

	return 0;
}

static int
wl_phy_rssi_gain_delta_5g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[40];
	int32 value = 0;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	uint8 N = 0, n_per_core, n_per_core_p1;

	char *varname = "rssi_cal_rev";

	err = wlu_iovar_getint(wl, varname, &value);
	if ((err < 0) || ((err == 0) && (value == 0))) {
		/* This means, 'rssi_cal_rev' is not supported or Variable is 0 */
		/* Calls old function */
		n_per_core = 6;
	} else {
		n_per_core = 12;
	}

	n_per_core_p1 = n_per_core  + 1;
	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
		if (phytype == WLC_PHY_TYPE_AC)
			N = n_per_core_p1 * 3; /* ACPHY: 3 cores max x 7 entries */
		for (i = 0; i < N; i++) {
			if ((phytype == WLC_PHY_TYPE_AC) && (i%n_per_core_p1 == 0)) {
				if (i > 0) printf("\n");
				if (deltaValues[i] == -1) break;
			}
			printf("%d ", deltaValues[i]);
		}
		if (i == N)
			printf("\n");
	} else {
		int argc = 0;
		int index = 0;
		while (argv[argc])
			argc++;

		if (phytype == WLC_PHY_TYPE_AC) {
		        /* N = 7; ACPHY : 7 entries for a core if n_per_core == 6 */
		        /* N = 13; ACPHY : 12 entries for a core if n_per_core == 12 */
			N = argc;
		}

		if ((n_per_core == 12) && !(N == 13 || N == 12 || N == 24 || N == 36)) {
		  printf("Incorrect number of arguments\n");
		  return 0;
		}

		for (i = 0; i < N; i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 63 || value < -64)) {
				return BCME_BADARG;
			}
			if (argc == n_per_core_p1) {
				/* For Old implementation, ie, no Routs, n_per_core_p1 == 5
				 * for New implementation, ie, no Routs, n_per_core_p1 == 9
				 * If number of arguments is "n_per_core_p1",
				 * then core number has been provided.
				 */
				deltaValues[i] = (int8)value;
			} else  {
				/* If the number of elements is not eq to
				 *"n_per_core", then, core number was not provided.
				 * So, if only "n_per_core" elements are provided,
				 * only core 0's info is given. So, for i = 0,
				 * deltaValues element is 0 (core_num). If "n_per_core * 2"
				 * elements are provided, then core 0 and 1's info is
				 * provided. So, i =0 element has core_num = 0, then,
				 * next "n_per_core" elements are core 0's
				 * deltas. For i = "n_per_core", core 1's
				 * core_num = 1 is inserted into deltaValues array.
				 * Similarly for third core data.
				 */

				if (i == (n_per_core * 0)) {
					deltaValues[index] = 0;
					index++;
				}
				if (i == (n_per_core * 1)) {
					deltaValues[index] = 1;
					index++;
				}
				if (i == (n_per_core * 2)) {
					deltaValues[index] = 2;
					index++;
				}

				deltaValues[index] = (int8)value;
				index++;
			}

		}
		/* If argc == "n_per_core", then only 1 core's infoxs
		 * was given, so, setbuf() is called once.
		 * If argc == "n_per_core * 2" then core 0 and 1's info
		 * was given. So, setbuf() is called twice.
		 * If argc == "n_per_core * 3" then core 0, 1 and 2's
		 * info was given. So, setbuf() is called thrice.
		 */
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues,
		      n_per_core_p1*sizeof(int8))) < 0)
			return err;
		if (argc >= (n_per_core * 2)) {
			if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues +
			     (n_per_core_p1 * 1), n_per_core_p1*sizeof(int8))) < 0)
				return err;
		}
		if (argc == (n_per_core * 3)) {
			if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues +
			     (n_per_core_p1 * 2), n_per_core_p1*sizeof(int8))) < 0)
				return err;
		}

	}
	return 0;
}

static int
wl_phy_rxgainerr_2g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[18] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	int coremask = 0;
	uint8 N = 0;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if ((err = wlu_iovar_get(wl, "hw_rxchain", &coremask, sizeof(coremask))) < 0)
		return err;

	while (coremask > 0) {
		N += coremask & 1;
		coremask = coremask >> 1;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i]);
		}
		if (i == N)
			printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != N) {
			printf("IOVAR works only for %d cores scenario.\n", N);
			return err;
		}

		for (i = 0; i < N; i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 63 || value < -64)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}

	return 0;
}

static int
wl_phy_rxgainerr_5g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	int coremask = 0;
	uint8 N = 0;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if ((err = wlu_iovar_get(wl, "hw_rxchain", &coremask, sizeof(coremask))) < 0)
		return err;

	while (coremask > 0) {
		N += coremask & 1;
		coremask = coremask >> 1;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i]);
		}
		if (i == N)
			printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != N) {
			printf("IOVAR works only for %d cores scenario.\n", N);
			return err;
		}

		for (i = 0; i < N; i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 63 || value < -64)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_rxgainerr_6g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	int coremask = 0;
	uint8 N = 0;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if ((err = wlu_iovar_get(wl, "hw_rxchain", &coremask, sizeof(coremask))) < 0)
		return err;

	while (coremask > 0) {
		N += coremask & 1;
		coremask = coremask >> 1;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("6G subband: %d\nGain errors [ant0 ant1 ...]:\n", deltaValues[0]);

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i+1]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != (N+1)) {
			printf("Invalid args, enter: subband(0,1...6), ant0, ... ant%d\n", (N-1));
			return err;
		}

		for (i = 0; i < (N+1); i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 63 || value < -64)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_hwrssi_trt_2g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[18] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	int coremask = 0;
	uint8 N = 0;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if ((err = wlu_iovar_get(wl, "hw_rxchain", &coremask, sizeof(coremask))) < 0)
		return err;

	while (coremask > 0) {
		N += coremask & 1;
		coremask = coremask >> 1;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i]);
		}
		if (i == N)
			printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != N) {
			printf("IOVAR works only for %d cores scenario.\n", N);
			return err;
		}

		for (i = 0; i < N; i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 7 || value < -8)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}

	return 0;
}

static int
wl_phy_hwrssi_trt_5g6g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	int coremask = 0;
	uint8 N = 0;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if ((err = wlu_iovar_get(wl, "hw_rxchain", &coremask, sizeof(coremask))) < 0)
		return err;

	while (coremask > 0) {
		N += coremask & 1;
		coremask = coremask >> 1;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("Subband: %d\nHWRSSI trt [ant0 ant1 ...]:\n", deltaValues[0]);

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i+1]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != (N+1)) {
			printf("Invalid args, enter: subband(0,1...6), ant0, ... ant%d\n", (N-1));
			return err;
		}

		for (i = 0; i < (N+1); i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 7 || value < -8)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_hwrssi_trt_5g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	int coremask = 0;
	uint8 N = 0;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if ((err = wlu_iovar_get(wl, "hw_rxchain", &coremask, sizeof(coremask))) < 0)
		return err;

	while (coremask > 0) {
		N += coremask & 1;
		coremask = coremask >> 1;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("Subband: %d\nHWRSSI trt [ant0 ant1 ...]:\n", deltaValues[0]);

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i+1]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != (N+1)) {
			printf("Invalid args, enter: subband(0,1...6), ant0, ... ant%d\n", (N-1));
			return err;
		}

		for (i = 0; i < (N+1); i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 7 || value < -8)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_hwrssi_trt_6g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	int coremask = 0;
	uint8 N = 0;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if ((err = wlu_iovar_get(wl, "hw_rxchain", &coremask, sizeof(coremask))) < 0)
		return err;

	while (coremask > 0) {
		N += coremask & 1;
		coremask = coremask >> 1;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("Subband: %d\nHWRSSI trt [ant0 ant1 ...]:\n", deltaValues[0]);

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i+1]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != (N+1)) {
			printf("Invalid args, enter: subband(0,1...6), ant0, ... ant%d\n", (N-1));
			return err;
		}

		for (i = 0; i < (N+1); i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 7 || value < -8)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_hwrssi_midgain_2g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[18] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	int coremask = 0;
	uint8 N = 0;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if ((err = wlu_iovar_get(wl, "hw_rxchain", &coremask, sizeof(coremask))) < 0)
		return err;
	while (coremask > 0) {
		N += coremask & 1;
		coremask = coremask >> 1;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i]);
		}
		if (i == N)
			printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != N) {
			printf("IOVAR works only for %d cores scenario.\n", N);
			return err;
		}

		for (i = 0; i < N; i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 7 || value < -8)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}

	return 0;
}

static int
wl_phy_hwrssi_midgain_5g6g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	int coremask = 0;
	uint8 N = 0;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if ((err = wlu_iovar_get(wl, "hw_rxchain", &coremask, sizeof(coremask))) < 0)
		return err;

	while (coremask > 0) {
		N += coremask & 1;
		coremask = coremask >> 1;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("Subband: %d\nHWRSSI midgain [ant0 ant1 ...]:\n", deltaValues[0]);

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i+1]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != (N+1)) {
			printf("Invalid args, enter: subband(0,1...6), ant0, ... ant%d\n", (N-1));
			return err;
		}

		for (i = 0; i < (N+1); i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 7 || value < -8)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_hwrssi_midgain_5g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	int coremask = 0;
	uint8 N = 0;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if ((err = wlu_iovar_get(wl, "hw_rxchain", &coremask, sizeof(coremask))) < 0)
		return err;

	while (coremask > 0) {
		N += coremask & 1;
		coremask = coremask >> 1;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("Subband: %d\nHWRSSI midgain [ant0 ant1 ...]:\n", deltaValues[0]);

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i+1]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != (N+1)) {
			printf("Invalid args, enter: subband(0,1...6), ant0, ... ant%d\n", (N-1));
			return err;
		}

		for (i = 0; i < (N+1); i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 7 || value < -8)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_hwrssi_midgain_6g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	int coremask = 0;
	uint8 N = 0;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if ((err = wlu_iovar_get(wl, "hw_rxchain", &coremask, sizeof(coremask))) < 0)
		return err;

	while (coremask > 0) {
		N += coremask & 1;
		coremask = coremask >> 1;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("Subband: %d\nHWRSSI midgain [ant0 ant1 ...]:\n", deltaValues[0]);

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i+1]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != (N+1)) {
			printf("Invalid args, enter: subband(0,1...6), ant0, ... ant%d\n", (N-1));
			return err;
		}

		for (i = 0; i < (N+1); i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 7 || value < -8)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_hwrssi_midgain_enable(void *wl, cmd_t *cmd, char **argv)
{
	int err = -1;
	int8 deltaValues[1] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("%d\n", deltaValues[0]);
	} else {
		value = strtol(*argv++, &endptr, 0);
		deltaValues[0] = (int8)value;
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}

	return 0;
}

static int
wl_phy_hwrssi_midgain_rang_en(void *wl, cmd_t *cmd, char **argv)
{
	int err = -1;
	int8 deltaValues[1] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("%d\n", deltaValues[0]);
	} else {
		value = strtol(*argv++, &endptr, 0);
		deltaValues[0] = (int8)value;
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}

	return 0;
}

static int
wl_phy_hwrssi_midgain_rangl_5g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	uint8 N = 4;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("HWRSSI midgain range lower bound [bw20 bw40 ...]:\n");

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != N) {
			printf("Invalid args %d\n", (N-1));
			return err;
		}

		for (i = 0; i < N; i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > -10 || value < -60)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_hwrssi_midgain_rangu_5g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	uint8 N = 4;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("HWRSSI midgain range lower bound [bw20 bw40 ...]:\n");

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != N) {
			printf("Invalid args %d\n", (N-1));
			return err;
		}

		for (i = 0; i < N; i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > -10 || value < -60)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_hwrssi_midgain_rangl_6g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	uint8 N = 5;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("HWRSSI midgain range lower bound [bw20 bw40 ...]:\n");

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != N) {
			printf("Invalid args %d\n", (N-1));
			return err;
		}

		for (i = 0; i < N; i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > -10 || value < -60)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_hwrssi_midgain_rangu_6g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	uint8 N = 5;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("HWRSSI midgain range lower bound [bw20 bw40 ...]:\n");

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != N) {
			printf("Invalid args %d\n", (N-1));
			return err;
		}

		for (i = 0; i < N; i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > -10 || value < -60)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_hwrssi_midgain_rangl_2g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	uint8 N = 2;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("HWRSSI midgain range lower bound [bw20 bw40 ...]:\n");

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != N) {
			printf("Invalid args %d\n", (N-1));
			return err;
		}

		for (i = 0; i < N; i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > -10 || value < -60)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_hwrssi_midgain_rangu_2g(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	uint8 N = 2;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("HWRSSI midgain range lower bound [bw20 bw40 ...]:\n");

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != N) {
			printf("Invalid args %d\n", (N-1));
			return err;
		}

		for (i = 0; i < N; i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > -10 || value < -60)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_hwrssi_sb4l_6g_en(void *wl, cmd_t *cmd, char **argv)
{
	int err = -1;
	int8 deltaValues[1] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;

	bzero(&revinfo, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("%d\n", deltaValues[0]);
	} else {
		value = strtol(*argv++, &endptr, 0);
		deltaValues[0] = (int8)value;
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}

	return 0;
}

static int
wl_phy_hwrssi_sb4l_6g_trt(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	int coremask = 0;
	uint8 N = 0;

	bzero(&revinfo, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if ((err = wlu_iovar_get(wl, "hw_rxchain", &coremask, sizeof(coremask))) < 0)
		return err;

	while (coremask > 0) {
		N += coremask & 1;
		coremask = coremask >> 1;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("HWRSSI sb4l trt [ant0 ant1 ...]:\n");

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != (N)) {
			printf("Invalid args, enter: ant0, ... ant%d\n", (N-1));
			return err;
		}

		for (i = 0; i < (N); i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 7 || value < -8)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_hwrssi_sb4l_6g_midgain(void *wl, cmd_t *cmd, char **argv)
{
	int i;
	int err = -1;
	int8 deltaValues[28] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;
	int coremask = 0;
	uint8 N = 0;

	bzero(&revinfo, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if ((err = wlu_iovar_get(wl, "hw_rxchain", &coremask, sizeof(coremask))) < 0)
		return err;

	while (coremask > 0) {
		N += coremask & 1;
		coremask = coremask >> 1;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("HWRSSI sb4l midgain [ant0 ant1 ...]:\n");

		for (i = 0; i < N; i++) {
			printf("%d ", deltaValues[i]);
		}
		printf("\n");
	} else {
		int argc = 0;
		while (argv[argc])
			argc++;

		if (argc != (N)) {
			printf("Invalid args, enter: ant0, ... ant%d\n", (N-1));
			return err;
		}

		for (i = 0; i < (N); i++) {
			value = strtol(*argv++, &endptr, 0);
			if ((value > 7 || value < -8)) {
				return BCME_BADARG;
			}
			deltaValues[i] = (int8)value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}
	return 0;
}

static int
wl_phy_afediv_ovrd(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 afediv_set[3] = {0};
	int32 afediv = 0;
	int16 afediv_get[3] = {0};
	uint argc;
	char *endptr;
	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;
	for (i = 0; i < 3; i++) {
		if (argc > i) {
			afediv_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}
	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&afediv)) < 0) {
			return (ret);
		}
		afediv = dtoh32(afediv);
		// dacdiv and adcdiv uses 8 and channel uses 16 bits, MSB denotes the sign bit.
		afediv_get[0] = (int16)(afediv & 0xFFFF);
		afediv_get[1] = (int8)((afediv >> 16) & 0xFF);
		afediv_get[2] = (int8)((afediv >> 24) & 0xFF);
		printf("channel (fc) %d, AFE div ratio for NDA and NAD: %d %d\n",
			afediv_get[0], afediv_get[1], afediv_get[2]);
	} else {
		// bit0-15 for channel, bit16-23 for NDA, bit24-31 for NAD.
		if (argc > 3) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		} else {
			if ((afediv_set[0] != -1 && (afediv_set[0] < 2000 ||
			     afediv_set[0] > 10000)) ||
			    (afediv_set[1] != -1 && (afediv_set[1] < 1 || afediv_set[1] > 255)) ||
			    (afediv_set[2] != -1 && (afediv_set[2] < 1 || afediv_set[2] > 255))) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			} else{
				afediv = dtoh32(afediv_set[0] & 0xFFFF);
				afediv |= (dtoh32(afediv_set[1] & 0xFF) << 16);
				afediv |= (dtoh32(afediv_set[2] & 0xFF) << 24);
			}
		}
		ret = wlu_iovar_set(wl, cmd->name, &afediv,
				sizeof(afediv));
	}
	return ret;
}

static int
wl_phy_dtm_setup(void *wl, cmd_t *cmd, char **argv)
{
	int err;
	uint16 dtm_args[4] = {0};
	uint argc;
	uint i;
	char *endptr;
	unsigned long val;

	for (argc = 0; argv[argc]; argc++);
	argc--; /* exclude the command name itself */

	if (argc == 0) {
		if ((err = wlu_iovar_get(wl, cmd->name, dtm_args, sizeof(dtm_args))) < 0)
			return err;

		printf("dtm_en %d, sta_id %d, dtm_mode %d, dtm_threshold %d\n",
			dtm_args[0], dtm_args[1], dtm_args[2], dtm_args[3]);
		return 0;
	}

	if (argc > 4) {
		printf("usage: %s [dtm_en [sta_id [dtm_mode [dtm_threshold]]]]\n", cmd->name);
		return BCME_USAGE_ERROR;
	}

	for (i = 0; i < argc; i++) {
		val = strtoul(argv[1 + i], &endptr, 0);
		if (*endptr != '\0') {
			printf("error parsing arg \"%s\"\n", argv[1 + i]);
			return BCME_USAGE_ERROR;
		}
		if (val > 0xffff) {
			printf("error: arg \"%s\" out of range (max 65535)\n", argv[1 + i]);
			return BCME_USAGE_ERROR;
		}
		dtm_args[i] = (uint16)val;
	}

	return wlu_var_setbuf(wl, cmd->name, dtm_args, argc * sizeof(uint16));
}

static int
wl_phy_gain_temp_slope_2g(void *wl, cmd_t *cmd, char **argv)
{
	int err = -1;
	int8 deltaValues[1] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("%d\n", deltaValues[0]);
	} else {
		value = strtol(*argv++, &endptr, 0);
		deltaValues[0] = (int8)value;
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}

	return 0;
}

static int
wl_phy_gain_temp_slope_5g6g(void *wl, cmd_t *cmd, char **argv)
{
	int err = -1;
	int8 deltaValues[1] = { 0 };
	int32 value;
	char *endptr;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	if (!*++argv) {
		if ((err = wlu_iovar_get(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;

		printf("%d\n", deltaValues[0]);
	} else {
		value = strtol(*argv++, &endptr, 0);
		deltaValues[0] = (int8)value;
		if ((err = wlu_var_setbuf(wl, cmd->name, deltaValues, sizeof(deltaValues))) < 0)
			return err;
	}

	return 0;
}

static int
wl_phytable(void *wl, cmd_t *cmd, char **argv)
{
	int err;
	uint32 tableInfo[5];
	char *endptr;
	void *ptr = NULL;
	int32 tableId, tableOffset, tableWidth;
	uint64 tableElement;

	if (*++argv != NULL)
		tableId = strtol(*argv, &endptr, 0);
	else
		return BCME_USAGE_ERROR;

	if (*++argv != NULL)
		tableOffset = strtol(*argv, &endptr, 0);
	else
		return BCME_USAGE_ERROR;

	if (*++argv != NULL)
		tableWidth = strtol(*argv, &endptr, 0);
	else
		return BCME_USAGE_ERROR;

	if ((tableId < 0) || (tableOffset < 0))
		return BCME_BADARG;

	if ((tableWidth != 8) && (tableWidth != 16) && (tableWidth != 32) &&
		(tableWidth != 48) && (tableWidth != 64))
		return BCME_BADARG;

	if (!*++argv) { /* wl utility reads a PHY table element */
		tableInfo[0] = tableId;
		tableInfo[1] = tableOffset;
		tableInfo[2] = tableWidth;

		if ((err = wlu_var_getbuf(wl, cmd->name, tableInfo, 4*sizeof(int32), &ptr)) < 0)
			return err;

		tableElement = ((uint64*)ptr)[0]; /* ptr is guaranteed to be 64 bits aligned */

		/* Mask out the correct data */
		if (tableWidth == 8)
			tableElement &= 0xFF;
		else if (tableWidth == 16)
			tableElement &= 0xFFFF;
		else if (tableWidth == 32)
			tableElement &= 0xFFFFFFFF;
		else if (tableWidth == 48)
			tableElement &= 0xFFFFFFFFFFFFULL;

		printf("0x%llx(%lld)\n", tableElement, tableElement);
	} else { /* wl utility writes a PHY table element */
		tableElement = bcm_strtoull(*argv++, &endptr, 0);

		tableInfo[0] = tableId;
		tableInfo[1] = tableOffset;
		tableInfo[2] = tableWidth;
		htol64_ua_store(tableElement, &tableInfo[3]);

		if ((err = wlu_var_setbuf(wl, cmd->name, tableInfo, 5 * sizeof(int32))) < 0)
			return err;
	}

	return 0;
}

static int
wl_phy_force_crsmin(void *wl, cmd_t *cmd, char **argv)
{
	int err = -1;
	int8 th[5] = { 0 };
	int32 value;
	uint argc = 0;
	char *endptr;
	uint8 i = 0;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	if (argc == 0) {
		/* No get for now */
		return err;
	} else {
		if (argc > 4) {
			printf("IOVAR works only for up to 4 cores.\n");
			return err;
		}
		for (i = 0; i < argc; i++) {
			value = strtol(argv[i + 1], &endptr, 0);
			if ((i == 0) && (value < -1)) {
				/* Offset values (2nd/3rd arguments) can be negative */
				return BCME_BADARG;
			}
			th[i] = (int8) value;
		}
		if ((err = wlu_var_setbuf(wl, cmd->name, th, 5*sizeof(int8))) < 0)
			return err;
	}

	return 0;
}

static int
wl_phy_txpwrindex(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	uint32 txpwridx[4] = { 0 };
	int8 idx[4] = { 0 };
	uint argc;
	char *endptr;

	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	for (i = 0; i < 4; i++) {
		if (argc > i) {
			txpwridx[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}

	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&txpwridx[0])) < 0) {
			return ret;
		}
		txpwridx[0] = dtoh32(txpwridx[0]);
		idx[0] = (int8)(txpwridx[0] & 0xff);
		idx[1] = (int8)((txpwridx[0] >> 8) & 0xff);
		idx[2] = (int8)((txpwridx[0] >> 16) & 0xff);
		idx[3] = (int8)((txpwridx[0] >> 24) & 0xff);
		printf("txpwrindex for core{0...3}: %d %d %d %d\n", idx[0], idx[1],
		       idx[2], idx[3]);
	} else {
		wlc_rev_info_t revinfo;
		uint32 phytype;

		memset(&revinfo, 0, sizeof(revinfo));
		if ((ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo))) < 0)
			return ret;

		phytype = dtoh32(revinfo.phytype);

		if (phytype == WLC_PHY_TYPE_HT) {
			if (argc != 3) {
				printf("HTPHY must specify 3 core txpwrindex\n");
				return BCME_USAGE_ERROR;
			}
		} else if (phytype == WLC_PHY_TYPE_N) {
			if (argc != 2) {
				printf("NPHY must specify 2 core txpwrindex\n");
				return BCME_USAGE_ERROR;
			}
		}

		ret = wlu_iovar_setbuf(wl, cmd->name, txpwridx, 4*sizeof(uint32),
			buf, WLC_IOCTL_MAXLEN);
	}

	return ret;
}

static int
wl_phy_slopecomp(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	uint32 slopecomp_en[4] = { 0 };
	int8 idx[4] = { 0 };
	uint argc;
	char *endptr;

	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	for (i = 0; i < 4; i++) {
		if (argc > i) {
			slopecomp_en[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}

	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&slopecomp_en[0])) < 0) {
			return (ret);
		}
		slopecomp_en[0] = dtoh32(slopecomp_en[0]);
		idx[0] = (int8)(slopecomp_en[0] & 0xff);
		idx[1] = (int8)((slopecomp_en[0] >> 8) & 0xff);
		idx[2] = (int8)((slopecomp_en[0] >> 16) & 0xff);
		idx[3] = (int8)((slopecomp_en[0] >> 24) & 0xff);
		printf("slopecomp for core{0...3}: %d %d %d %d\n", idx[0], idx[1],
		       idx[2], idx[3]);
	} else {
		ret = wlu_iovar_setbuf(wl, cmd->name, slopecomp_en, 4*sizeof(uint32),
			buf, WLC_IOCTL_MAXLEN);
	}

	return ret;
}

static int
wl_phy_txpwrindex_pa0(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	uint32 txpwridx[4] = { 0 };
	int8 idx[4] = { 0 };
	uint argc;
	char *endptr;

	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	for (i = 0; i < 4; i++) {
		if (argc > i) {
			txpwridx[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}

	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&txpwridx[0])) < 0) {
			return ret;
		}
		txpwridx[0] = dtoh32(txpwridx[0]);
		idx[0] = (int8)(txpwridx[0] & 0xff);
		idx[1] = (int8)((txpwridx[0] >> 8) & 0xff);
		idx[2] = (int8)((txpwridx[0] >> 16) & 0xff);
		idx[3] = (int8)((txpwridx[0] >> 24) & 0xff);
		printf("txpwrindex_pa0 for core{0...3}: %d %d %d %d\n", idx[0], idx[1],
		       idx[2], idx[3]);
	}

	return BCME_OK;
}

static int
wl_phy_txpwrindex_pa1(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	uint32 txpwridx[4] = { 0 };
	int8 idx[4] = { 0 };
	uint argc;
	char *endptr;

	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	for (i = 0; i < 4; i++) {
		if (argc > i) {
			txpwridx[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}

	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&txpwridx[0])) < 0) {
			return ret;
		}
		txpwridx[0] = dtoh32(txpwridx[0]);
		idx[0] = (int8)(txpwridx[0] & 0xff);
		idx[1] = (int8)((txpwridx[0] >> 8) & 0xff);
		idx[2] = (int8)((txpwridx[0] >> 16) & 0xff);
		idx[3] = (int8)((txpwridx[0] >> 24) & 0xff);
		printf("txpwrindex_pa1 for core{0...3}: %d %d %d %d\n", idx[0], idx[1],
		       idx[2], idx[3]);
	}

	return BCME_OK;
}

static int
wl_phy_papdextraepsoffset(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 epsoffset[2] = { 0 };
	int32 extraepsoffset = 0;
	int16 offset[2] = { 0 };
	uint argc;
	char *endptr;

	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	for (i = 0; i < 2; i++) {
		if (argc > i) {
			epsoffset[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}

	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&extraepsoffset)) < 0) {
			return ret;
		}
		extraepsoffset = dtoh32(extraepsoffset);
		offset[0] = (int16)(extraepsoffset & 0xffff);
		offset[1] = (int16)((extraepsoffset >> 16) & 0xffff);
		printf("papdextraepsoffset for pamode{0,1}: %d %d\n", offset[0], offset[1]);
	} else {
		if (argc == 1) {
			extraepsoffset = dtoh16(epsoffset[0]) | (dtoh16(epsoffset[0]) << 16);
		} else {
			extraepsoffset = dtoh16(epsoffset[0]) | (dtoh16(epsoffset[1]) << 16);
		}
		ret = wlu_iovar_set(wl, cmd->name, &extraepsoffset, sizeof(extraepsoffset));
	}

	return ret;
}

static int
wl_phy_papdextraeps_core(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 extraeps_core_set[4] = { 0 };
	int32 extraeps_core = 0;
	int8 extraeps_core_get[4] = { 0 };
	int8 value;
	uint argc;
	char *endptr;
	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;
	for (i = 0; i < 4; i++) {
		if (argc > i) {
			extraeps_core_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}
	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&extraeps_core)) < 0) {
			return (ret);
		}
		extraeps_core = dtoh32(extraeps_core);
		// each core is assigned 8 bits, with MSB being the sign bit
		for (i = 0; i < 4; i++) {
			extraeps_core_get[i] = (int8)((extraeps_core >> (8 * i)) & 0xFF);
		}
		printf("extrapercore for pamode 0: %d %d %d %d\n",
			extraeps_core_get[0], extraeps_core_get[1],
			extraeps_core_get[2], extraeps_core_get[3]);
	} else {
		// bit0-7 for core0, bit8-15 for core1, bit16-23 for core2, bit24-31 for core3
		if (argc > 4) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		} else {
			for (i = 0; i < argc; i++) {
				// support values between -128 and 127
				if (extraeps_core_set[i] < -128 || extraeps_core_set[i] > 127) {
					printf("error: value out of range\n");
					return BCME_USAGE_ERROR;
				} else {
					value = extraeps_core_set[i] & 0xFF;
					extraeps_core |= (dtoh32(value & 0xFF) << (8 * i));
				}
			}
		}
		ret = wlu_iovar_set(wl, cmd->name, &extraeps_core,
				sizeof(extraeps_core));
	}
	return ret;
}

static int
wl_phy_papdextraepspa1_core(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 extraepspa1_core_set[4] = { 0 };
	int32 extraepspa1_core = 0;
	int8 extraepspa1_core_get[4] = { 0 };
	int8 value;
	uint argc;
	char *endptr;
	/* arg count */
	for (argc  = 0; argv[argc]; argc++);
	argc--;
	for (i = 0; i < 4; i++) {
		if (argc > i) {
			extraepspa1_core_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}
	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&extraepspa1_core)) < 0) {
			return (ret);
		}
		extraepspa1_core = dtoh32(extraepspa1_core);
		// each core is assigned 8 bits, with MSB being the sign bit
		for (i = 0; i < 4; i++) {
			extraepspa1_core_get[i] = (int16)((extraepspa1_core >> (8 * i)) & 0xFF);
		}
		printf("extrapercore for pamode 1: %d %d %d %d\n",
			extraepspa1_core_get[0], extraepspa1_core_get[1],
			extraepspa1_core_get[2], extraepspa1_core_get[3]);
	} else {
		// bit0-7 for core0, bit8-15 for core1, bit16-23 for core2, bit24-31 for core3
		if (argc > 4) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		} else {
			for (i = 0; i < argc; i++) {
				// support values between -128 and 127
				if (extraepspa1_core_set[i] < -128 ||
				      extraepspa1_core_set[i] > 127) {
					printf("error: value out of range\n");
					return BCME_USAGE_ERROR;
				} else {
					value = extraepspa1_core_set[i] & 0xFF;
					extraepspa1_core |= (dtoh32(value & 0xFF) << (8 * i));
				}
			}
		}
		ret = wlu_iovar_set(wl, cmd->name, &extraepspa1_core,
				sizeof(extraepspa1_core));
	}
	return ret;
}

static int
wl_phy_papdtiagain(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 epsoffset[2] = { 0 };
	int32 extraepsoffset = 0;
	int16 offset[2] = { 0 };
	uint argc;
	char *endptr;

	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	for (i = 0; i < 2; i++) {
		if (argc > i) {
			epsoffset[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}

	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&extraepsoffset)) < 0) {
			return ret;
		}
		extraepsoffset = dtoh32(extraepsoffset);
		offset[0] = (int16)(extraepsoffset & 0xffff);
		offset[1] = (int16)((extraepsoffset >> 16) & 0xffff);
		printf("papdtiagain for pamode{0,1}: %d %d\n", offset[0], offset[1]);
	} else {
		if (argc == 1) {
			extraepsoffset = dtoh16(epsoffset[0]) | (dtoh16(epsoffset[0]) << 16);
		} else {
			extraepsoffset = dtoh16(epsoffset[0]) | (dtoh16(epsoffset[1]) << 16);
		}
		ret = wlu_iovar_set(wl, cmd->name, &extraepsoffset, sizeof(extraepsoffset));
	}

	return ret;
}

static int
wl_phy_pacalidx(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 epsoffset[2] = { 0 };
	int32 extraepsoffset = 0;
	int16 offset[2] = { 0 };
	uint argc;
	char *endptr;

	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	for (i = 0; i < 2; i++) {
		if (argc > i) {
			epsoffset[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}

	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&extraepsoffset)) < 0) {
			return ret;
		}
		extraepsoffset = dtoh32(extraepsoffset);
		offset[0] = (int16)(extraepsoffset & 0xffff);
		offset[1] = (int16)((extraepsoffset >> 16) & 0xffff);
		printf("pacalidx for pamode{0,1}: %d %d\n", offset[0], offset[1]);
	} else {
		if (argc == 1) {
			extraepsoffset = dtoh16(epsoffset[0]) | (dtoh16(epsoffset[0]) << 16);
		} else {
			extraepsoffset = dtoh16(epsoffset[0]) | (dtoh16(epsoffset[1]) << 16);
		}
		ret = wlu_iovar_set(wl, cmd->name, &extraepsoffset, sizeof(extraepsoffset));
	}

	return ret;
}

static int
wl_phy_papd_refdb(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 epsoffset[2] = { 0 };
	int32 extraepsoffset = 0;
	int16 offset[2] = { 0 };
	uint argc;
	char *endptr;

	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	for (i = 0; i < 2; i++) {
		if (argc > i) {
			epsoffset[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}

	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&extraepsoffset)) < 0) {
			return ret;
		}
		extraepsoffset = dtoh32(extraepsoffset);
		offset[0] = (int16)(extraepsoffset & 0xffff);
		offset[1] = (int16)((extraepsoffset >> 16) & 0xffff);
		printf("papd_refdB for pamode{0,1}: %d %d\n", offset[0], offset[1]);
	} else {
		if (argc == 1) {
			extraepsoffset = dtoh16(epsoffset[0]) | (dtoh16(epsoffset[0]) << 16);
		} else {
			extraepsoffset = dtoh16(epsoffset[0]) | (dtoh16(epsoffset[1]) << 16);
		}
		ret = wlu_iovar_set(wl, cmd->name, &extraepsoffset, sizeof(extraepsoffset));
	}

	return ret;
}

static int
wl_phy_papd_targetstopidx(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 epsoffset[2] = { 0 };
	int32 extraepsoffset = 0;
	int16 offset[2] = { 0 };
	uint argc;
	char *endptr;

	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	for (i = 0; i < 2; i++) {
		if (argc > i) {
			epsoffset[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}

	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&extraepsoffset)) < 0) {
			return ret;
		}
		extraepsoffset = dtoh32(extraepsoffset);
		offset[0] = (int16)(extraepsoffset & 0xffff);
		offset[1] = (int16)((extraepsoffset >> 16) & 0xffff);
		printf("papd_targetstopidx for pamode{0,1}: %d %d\n", offset[0], offset[1]);
	} else {
		if (argc == 1) {
			extraepsoffset = dtoh16(epsoffset[0]) | (dtoh16(epsoffset[0]) << 16);
		} else {
			extraepsoffset = dtoh16(epsoffset[0]) | (dtoh16(epsoffset[1]) << 16);
		}
		ret = wlu_iovar_set(wl, cmd->name, &extraepsoffset, sizeof(extraepsoffset));
	}

	return ret;
}

static int
wl_phy_papd_targetpeakrx(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 peakrx_set[2] = { 0 };
	int32 targetpeakrx = 0;
	int16 peakrx_get[2] = { 0 };
	uint argc;
	char *endptr;

	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	for (i = 0; i < 2; i++) {
		if (argc > i) {
			peakrx_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}

	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&targetpeakrx)) < 0) {
			return ret;
		}
		targetpeakrx = dtoh32(targetpeakrx);
		peakrx_get[0] = (int16)(targetpeakrx & 0xffff);
		peakrx_get[1] = (int16)((targetpeakrx >> 16) & 0xffff);
		printf("papd_targetpeakrx for pamode{0,1}: %d %d\n", peakrx_get[0], peakrx_get[1]);
	} else {
		if (argc == 1) {
			targetpeakrx = dtoh16(peakrx_set[0]) | (dtoh16(peakrx_set[0]) << 16);
		} else {
			targetpeakrx = dtoh16(peakrx_set[0]) | (dtoh16(peakrx_set[1]) << 16);
		}
		ret = wlu_iovar_set(wl, cmd->name, &targetpeakrx, sizeof(targetpeakrx));
	}

	return ret;
}

static int
wl_phy_papd_epssmoothen(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 smooth_set[2] = { 0 };
	int32 epssmoothen = 0;
	int16 smooth_get[2] = { 0 };
	uint argc;
	char *endptr;

	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	for (i = 0; i < 2; i++) {
		if (argc > i) {
			smooth_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}

	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&epssmoothen)) < 0) {
			return ret;
		}
		epssmoothen = dtoh32(epssmoothen);
		smooth_get[0] = (int16)(epssmoothen & 0xffff);
		smooth_get[1] = (int16)((epssmoothen >> 16) & 0xffff);
		printf("papd_epssmoothen for pamode{0,1}: %d %d\n", smooth_get[0],
			smooth_get[1]);
	} else {
		if (argc == 1) {
			epssmoothen = dtoh16(smooth_set[0]) | (dtoh16(smooth_set[0]) << 16);
		} else {
			epssmoothen = dtoh16(smooth_set[0]) | (dtoh16(smooth_set[1]) << 16);
		}
		ret = wlu_iovar_set(wl, cmd->name, &epssmoothen, sizeof(epssmoothen));
	}

	return ret;
}

static int
wl_phy_papd_epssmooth_params(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 smooth_params_set[6] = { 0 };
	int32 epssmooth_params = 0;
	int16 smooth_params_lower = 0;
	int16 smooth_params_upper = 0;
	int16 smooth_params_get[6] = { 0 };
	uint argc;
	char *endptr;

	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	for (i = 0; i < 6; i++) {
		if (argc > i) {
			smooth_params_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}

	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&epssmooth_params)) < 0) {
			return ret;
		}
		epssmooth_params = dtoh32(epssmooth_params);
		smooth_params_lower = epssmooth_params & 0x3fff;
		smooth_params_upper = (epssmooth_params >> 16) & 0x3fff;
		smooth_params_get[0] = (int16)((smooth_params_lower >> 10) & 0x1f);
		// smooth_params_get[0] is the start index for PA1
		// It contains one sign bit and four value bits
		// If the value is greater than 16, then it means it is a negative number
		if (smooth_params_get[0] > 16) {
			smooth_params_get[0] -= 32;
		}
		smooth_params_get[1] = (int16)((smooth_params_lower >> 5) & 0x1f);
		smooth_params_get[2] = (int16)(smooth_params_lower & 0x1f);
		smooth_params_get[3] = (int16)((smooth_params_upper >> 10) & 0x1f);
		// smooth_params_get[3] is the start index for PA1
		// It contains one sign bit and four value bits
		// If the value is greater than 16, then it means it is a negative number
		if (smooth_params_get[3] > 16) {
			smooth_params_get[3] -= 32;
		}
		smooth_params_get[4] = (int16)((smooth_params_upper >> 5) & 0x1f);
		smooth_params_get[5] = (int16)(smooth_params_upper & 0x1f);
		printf("papd_epssmooth_params for pamode{0,1}: %d %d %d %d %d %d\n",
			smooth_params_get[0], smooth_params_get[1], smooth_params_get[2],
			smooth_params_get[3], smooth_params_get[4], smooth_params_get[5]);
	} else {
		if (argc == 1) {
			smooth_params_lower |= (dtoh16(smooth_params_set[0]) & 0x1f) << 10;
			smooth_params_lower |= (dtoh16(smooth_params_set[0]) & 0x1f) << 5;
			smooth_params_lower |= (dtoh16(smooth_params_set[0]) & 0x1f);
			smooth_params_lower |= (dtoh16(smooth_params_set[0]) & 0x1f) << 10;
			smooth_params_lower |= (dtoh16(smooth_params_set[0]) & 0x1f) << 5;
			smooth_params_lower |= (dtoh16(smooth_params_set[0]) & 0x1f);
			epssmooth_params =  dtoh16(smooth_params_lower) |
					(dtoh16(smooth_params_lower) << 16);
		} else if (argc == 3) {
			smooth_params_lower |= (dtoh16(smooth_params_set[0]) & 0x1f) << 10;
			smooth_params_lower |= (dtoh16(smooth_params_set[1]) & 0x1f) << 5;
			smooth_params_lower |= (dtoh16(smooth_params_set[2]) & 0x1f);
			epssmooth_params =  dtoh16(smooth_params_lower) |
				(dtoh16(smooth_params_lower) << 16);
		} else if (argc == 6) {
			smooth_params_lower |= (dtoh16(smooth_params_set[0]) & 0x1f) << 10;
			smooth_params_lower |= (dtoh16(smooth_params_set[1]) & 0x1f) << 5;
			smooth_params_lower |= (dtoh16(smooth_params_set[2]) & 0x1f);
			smooth_params_upper |= (dtoh16(smooth_params_set[3]) & 0x1f) << 10;
			smooth_params_upper |= (dtoh16(smooth_params_set[4]) & 0x1f) << 5;
			smooth_params_upper |= (dtoh16(smooth_params_set[5]) & 0x1f);
			epssmooth_params = dtoh16(smooth_params_lower) |
				(dtoh16(smooth_params_upper) << 16);
		} else {
			printf("error\n");
			return BCME_USAGE_ERROR;
		}
		ret = wlu_iovar_set(wl, cmd->name, &epssmooth_params,
				sizeof(epssmooth_params));
	}
	return ret;
}

static int
wl_rfem_crccheck(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int32 crccheck = 0;
	int8 crccheck_get[4] = { 0 };
	UNUSED_PARAMETER(argv);

	if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&crccheck)) < 0) {
		return ret;
	}
	crccheck = dtoh32(crccheck);
	// each core is assigned 8 bits, with MSB being the sign bit
	for (i = 0; i < 4; i++) {
		crccheck_get[i] = (int8)((crccheck >> (8 * i)) & 0xFF);
	}
	printf("%d %d %d %d\n", crccheck_get[0], crccheck_get[1], crccheck_get[2], crccheck_get[3]);
	return ret;
}

static int
wl_phy_mdpd_mode(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 mdpd_mode_set[6] = {0};
	int32 mdpd_mode = 0;
	int8 mdpd_mode_get[6] = {0};
	int8 value;
	uint argc;
	char *endptr;
	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;
	for (i = 0; i < 6; i++) {
		if (argc > i) {
			mdpd_mode_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}
	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&mdpd_mode)) < 0) {
			return (ret);
		}
		mdpd_mode = dtoh32(mdpd_mode);
		// each pwr_pt uses 4 bits where MSB denotes the sign bit.
		for (i = 0; i < 6; i++) {
			mdpd_mode_get[i] = (int8)((mdpd_mode >> (4 * i)) & 0xF);
			if (mdpd_mode_get[i] == 15) mdpd_mode_get[i] = -1;
		}
		printf("mdpd_mode for each pwr_pt: %d %d %d %d %d %d\n",
			mdpd_mode_get[0], mdpd_mode_get[1], mdpd_mode_get[2],
			mdpd_mode_get[3], mdpd_mode_get[4], mdpd_mode_get[5]);
	} else {
		// bit0-3 for pwr_pt0, bit4-7 for pwr_pt1, bit8-11 for pwr_pt2,
		// bit12-15 for pwr_pt3, bit16-19 for pwr_pt4, bit20-23 for pwr_pt5.
		if (argc > 6) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		} else if (argc == 1) {
			// supported values are -1 and 0-4
			if (mdpd_mode_set[0] < -1 || mdpd_mode_set[0] > 4) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			}
			for (i = 0; i < 6; i++) { // MDPD_MAX_CAL_PWR_PT = 6
				value = mdpd_mode_set[0] & 0xF;
				mdpd_mode |= (dtoh32(value & 0xF) << (4 * i));
			}
		} else {
			for (i = 0; i < argc; i++) {
				// supported values are -1 and 0-4
				if (mdpd_mode_set[i] < -1 || mdpd_mode_set[i] > 4) {
					printf("error: value out of range\n");
					return BCME_USAGE_ERROR;
				} else {
					value = mdpd_mode_set[i] & 0xF;
					mdpd_mode |= (dtoh32(value & 0xF) << (4 * i));
				}
			}
		}
		ret = wlu_iovar_set(wl, cmd->name, &mdpd_mode,
				sizeof(mdpd_mode));
	}
	return ret;
}

static int
wl_phy_mdpd_rxeqlen(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 mdpd_rxEqlEn_set[6] = {0};
	int32 mdpd_rxEqlEn = 0;
	int8 mdpd_rxEqlEn_get[6] = {0};
	int8 value;
	uint argc;
	char *endptr;
	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;
	for (i = 0; i < 6; i++) {
		if (argc > i) {
			mdpd_rxEqlEn_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}
	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&mdpd_rxEqlEn)) < 0) {
			return (ret);
		}
		mdpd_rxEqlEn = dtoh32(mdpd_rxEqlEn);
		// each pwr_pt uses 4 bits where MSB denotes the sign bit.
		for (i = 0; i < 6; i++) {
			mdpd_rxEqlEn_get[i] = (int8)((mdpd_rxEqlEn >> (4 * i)) & 0xF);
			if (mdpd_rxEqlEn_get[i] == 15) mdpd_rxEqlEn_get[i] = -1;
		}
		printf("mdpd_rxEqlEn for each pwr_pt: %d %d %d %d %d %d\n",
			mdpd_rxEqlEn_get[0], mdpd_rxEqlEn_get[1], mdpd_rxEqlEn_get[2],
			mdpd_rxEqlEn_get[3], mdpd_rxEqlEn_get[4], mdpd_rxEqlEn_get[5]);
	} else {
		// bit0-3 for pwr_pt0, bit4-7 for pwr_pt1, bit8-11 for pwr_pt2,
		// bit12-15 for pwr_pt3, bit16-19 for pwr_pt4, bit20-23 for pwr_pt5.
		if (argc > 6) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		} else if (argc == 1) {
			// supported values are -1 and 0-3
			if (mdpd_rxEqlEn_set[0] < -1 || mdpd_rxEqlEn_set[0] > 3) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			}
			for (i = 0; i < 6; i++) { // MDPD_MAX_CAL_PWR_PT = 6
				value = mdpd_rxEqlEn_set[0] & 0xF;
				mdpd_rxEqlEn |= (dtoh32(value & 0xF) << (4 * i));
			}
		} else {
			for (i = 0; i < argc; i++) {
				// supported values are -1 and 0-3
				if (mdpd_rxEqlEn_set[i] < -1 || mdpd_rxEqlEn_set[i] > 3) {
					printf("error: value out of range\n");
					return BCME_USAGE_ERROR;
				} else {
					value = mdpd_rxEqlEn_set[i] & 0xF;
					mdpd_rxEqlEn |= (dtoh32(value & 0xF) << (4 * i));
				}
			}
		}
		ret = wlu_iovar_set(wl, cmd->name, &mdpd_rxEqlEn,
				sizeof(mdpd_rxEqlEn));
	}
	return ret;
}

static int
wl_phy_mdpd_blfltmode(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 mdpd_blFltMode_set[6] = {0};
	int32 mdpd_blFltMode = 0;
	int8 mdpd_blFltMode_get[6] = {0};
	int8 value;
	uint argc;
	char *endptr;
	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;
	for (i = 0; i < 6; i++) {
		if (argc > i) {
			mdpd_blFltMode_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}
	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&mdpd_blFltMode)) < 0) {
			return (ret);
		}
		mdpd_blFltMode = dtoh32(mdpd_blFltMode);
		// each pwr_pt uses 4 bits where MSB denotes the sign bit.
		for (i = 0; i < 6; i++) {
			mdpd_blFltMode_get[i] = (int8)((mdpd_blFltMode >> (4 * i)) & 0xF);
			if (mdpd_blFltMode_get[i] == 15) mdpd_blFltMode_get[i] = -1;
		}
		printf("mdpd_blFltMode for each pwr_pt: %d %d %d %d %d %d\n",
			mdpd_blFltMode_get[0], mdpd_blFltMode_get[1], mdpd_blFltMode_get[2],
			mdpd_blFltMode_get[3], mdpd_blFltMode_get[4], mdpd_blFltMode_get[5]);
	} else {
		// bit0-3 for pwr_pt0, bit4-7 for pwr_pt1, bit8-11 for pwr_pt2,
		// bit12-15 for pwr_pt3, bit16-19 for pwr_pt4, bit20-23 for pwr_pt5.
		if (argc > 6) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		} else if (argc == 1) {
			// supported values are -1 and 0-1
			if (mdpd_blFltMode_set[0] < -1 || mdpd_blFltMode_set[0] > 1) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			}
			for (i = 0; i < 6; i++) { // MDPD_MAX_CAL_PWR_PT = 6
				value = mdpd_blFltMode_set[0] & 0xF;
				mdpd_blFltMode |= (dtoh32(value & 0xF) << (4 * i));
			}
		} else {
			for (i = 0; i < argc; i++) {
				// supported values are -1 and 0-1
				if (mdpd_blFltMode_set[i] < -1 || mdpd_blFltMode_set[i] > 1) {
					printf("error: value out of range\n");
					return BCME_USAGE_ERROR;
				} else {
					value = mdpd_blFltMode_set[i] & 0xF;
					mdpd_blFltMode |= (dtoh32(value & 0xF) << (4 * i));
				}
			}
		}
		ret = wlu_iovar_set(wl, cmd->name, &mdpd_blFltMode,
				sizeof(mdpd_blFltMode));
	}
	return ret;
}

static int
wl_phy_mdpd_calidx(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	phy_mdpd_int8_6val_t cal_idx = {0};
	int16 cal_idx_set[MDPD_MAX_CAL_PWR_PT] = {0};
	uint argc;
	char *endptr;

	/* Count arguments */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	/* Parse arguments */
	for (i = 0; i < MDPD_MAX_CAL_PWR_PT; i++) {
		if (argc > i) {
			cal_idx_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
			/* Validate range */
			if (cal_idx_set[0] < -1 || cal_idx_set[0] > 127) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			}
			cal_idx.pwrpt[i] = (int8)cal_idx_set[i];
		}
	}

	if (argc == 0) {
		/* GET operation */
		if ((ret = wlu_iovar_get(wl, cmd->name, &cal_idx,
				sizeof(cal_idx))) < 0) {
			return ret;
		}
		printf("cal_idx for pwr_pt 0-5: %d %d %d %d %d %d\n",
			cal_idx.pwrpt[0], cal_idx.pwrpt[1],
			cal_idx.pwrpt[2], cal_idx.pwrpt[3],
			cal_idx.pwrpt[4], cal_idx.pwrpt[5]);
	} else {
		/* SET operation */
		if (argc > MDPD_MAX_CAL_PWR_PT) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		}
		ret = wlu_iovar_set(wl, cmd->name, &cal_idx,
			sizeof(cal_idx));
	}
	return ret;
}

static int
wl_phy_mdpd_lp_attn(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	phy_mdpd_int8_6val_t lp_attn;
	int16 lp_attn_set[MDPD_MAX_CAL_PWR_PT] = {0};
	uint argc;
	char *endptr;

	/* -1 = no override, use hardware default for any pwr_pt not given on the
	 * command line.
	 */
	for (i = 0; i < MDPD_MAX_CAL_PWR_PT; i++) {
		lp_attn.pwrpt[i] = -1;
	}

	/* Count arguments */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	/* Parse arguments */
	for (i = 0; i < MDPD_MAX_CAL_PWR_PT; i++) {
		if (argc > i) {
			lp_attn_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
			/* Validate range */
			if (lp_attn_set[i] < -1 || lp_attn_set[i] > 15) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			}
			lp_attn.pwrpt[i] = (int8)lp_attn_set[i];
		}
	}

	if (argc == 0) {
		/* GET operation */
		if ((ret = wlu_iovar_get(wl, cmd->name, &lp_attn,
				sizeof(lp_attn))) < 0) {
			return ret;
		}
		printf("lp_attn for pwr_pt 0-5: %d %d %d %d %d %d\n",
			lp_attn.pwrpt[0], lp_attn.pwrpt[1],
			lp_attn.pwrpt[2], lp_attn.pwrpt[3],
			lp_attn.pwrpt[4], lp_attn.pwrpt[5]);
	} else {
		/* SET operation */
		if (argc > MDPD_MAX_CAL_PWR_PT) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		}
		ret = wlu_iovar_set(wl, cmd->name, &lp_attn,
			sizeof(lp_attn));
	}
	return ret;
}

static int
wl_phy_mdpd_pwrbpidx(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	phy_mdpd_int8_6val_t pwrbp_idx = {0};
	int16 pwrbpidx_set[MDPD_MAX_CAL_PWR_PT] = {0};
	uint argc;
	char *endptr;

	/* Count arguments */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	/* Parse arguments */
	for (i = 0; i < MDPD_MAX_CAL_PWR_PT; i++) {
		if (argc > i) {
			pwrbpidx_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
			/* Validate range */
			if (pwrbpidx_set[i] < -1 ||
			    pwrbpidx_set[i] > 127) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			}
			pwrbp_idx.pwrpt[i] = (int8)pwrbpidx_set[i];
		}
	}

	if (argc == 0) {
		/* GET operation */
		if ((ret = wlu_iovar_get(wl, cmd->name, &pwrbp_idx,
				sizeof(pwrbp_idx))) < 0) {
			return ret;
		}
		printf("pwr bp idx for pwr_pt 0-5: %d %d %d %d %d %d\n",
			pwrbp_idx.pwrpt[0], pwrbp_idx.pwrpt[1],
			pwrbp_idx.pwrpt[2], pwrbp_idx.pwrpt[3],
			pwrbp_idx.pwrpt[4], pwrbp_idx.pwrpt[5]);
	} else {
		/* SET operation */
		if (argc > MDPD_MAX_CAL_PWR_PT) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		}
		ret = wlu_iovar_set(wl, cmd->name, &pwrbp_idx,
			sizeof(pwrbp_idx));
	}
	return ret;
}

static int
wl_phy_mdpd_pwrbp_mode(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	phy_mdpd_int8_6val_t pwrbp_mode = {0};
	int16 pwrbp_mode_set[MDPD_MAX_CAL_PWR_PT] = {0};
	uint argc;
	char *endptr;

	/* Count arguments */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	/* Parse arguments */
	for (i = 0; i < MDPD_MAX_CAL_PWR_PT; i++) {
		if (argc > i) {
			pwrbp_mode_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
			/* Validate range */
			if (pwrbp_mode_set[i] < -1 ||
			    pwrbp_mode_set[i] > 1) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			}
			pwrbp_mode.pwrpt[i] = (int8)pwrbp_mode_set[i];
		}
	}

	if (argc == 0) {
		/* GET operation */
		if ((ret = wlu_iovar_get(wl, cmd->name, &pwrbp_mode,
				sizeof(pwrbp_mode))) < 0) {
			return ret;
		}
		printf("pwr bp mode for pwr_pt 0-5: %d %d %d %d %d %d\n",
			pwrbp_mode.pwrpt[0], pwrbp_mode.pwrpt[1],
			pwrbp_mode.pwrpt[2], pwrbp_mode.pwrpt[3],
			pwrbp_mode.pwrpt[4], pwrbp_mode.pwrpt[5]);
	} else {
		/* SET operation */
		if (argc > MDPD_MAX_CAL_PWR_PT) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		}
		ret = wlu_iovar_set(wl, cmd->name, &pwrbp_mode,
			sizeof(pwrbp_mode));
	}
	return ret;
}

static int
wl_phy_mdpd_pretrain_calidx(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	phy_mdpd_int8_6val_t cal_idx = {0};
	int16 cal_idx_set[MDPD_MAX_CAL_PWR_PT] = {0};
	uint argc;
	char *endptr;

	/* Count arguments */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	/* Parse arguments */
	for (i = 0; i < MDPD_MAX_CAL_PWR_PT; i++) {
		if (argc > i) {
			cal_idx_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
			/* Validate range */
			if (cal_idx_set[0] < -1 || cal_idx_set[0] > 127) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			}
			cal_idx.pwrpt[i] = (int8)cal_idx_set[i];
		}
	}

	if (argc == 0) {
		/* GET operation */
		if ((ret = wlu_iovar_get(wl, cmd->name, &cal_idx,
				sizeof(cal_idx))) < 0) {
			return ret;
		}
		printf("pretrain_calidx = %d %d %d %d %d %d\n",
			cal_idx.pwrpt[0], cal_idx.pwrpt[1],
			cal_idx.pwrpt[2], cal_idx.pwrpt[3],
			cal_idx.pwrpt[4], cal_idx.pwrpt[5]);
	} else {
		/* SET operation */
		if (argc > MDPD_MAX_CAL_PWR_PT) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		}
		ret = wlu_iovar_set(wl, cmd->name, &cal_idx,
			sizeof(cal_idx));
	}
	return ret;
}

static int
wl_phy_mdpd_pretrain_tiagain(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	phy_mdpd_int8_6val_t tiagain = {0};
	int16 tiagain_set[MDPD_MAX_CAL_PWR_PT] = {0};
	uint argc;
	char *endptr;

	/* Count arguments */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	/* Parse arguments */
	for (i = 0; i < MDPD_MAX_CAL_PWR_PT; i++) {
		if (argc > i) {
			tiagain_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
			/* Validate range */
			if (tiagain_set[0] < -1) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			}
			tiagain.pwrpt[i] = (int8)tiagain_set[i];
		}
	}

	if (argc == 0) {
		/* GET operation */
		if ((ret = wlu_iovar_get(wl, cmd->name, &tiagain,
				sizeof(tiagain))) < 0) {
			return ret;
		}
		printf("pretrain_tiagain = %d %d %d %d %d %d\n",
			tiagain.pwrpt[0], tiagain.pwrpt[1],
			tiagain.pwrpt[2], tiagain.pwrpt[3],
			tiagain.pwrpt[4], tiagain.pwrpt[5]);
	} else {
		/* SET operation */
		if (argc > MDPD_MAX_CAL_PWR_PT) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		}
		ret = wlu_iovar_set(wl, cmd->name, &tiagain,
			sizeof(tiagain));
	}
	return ret;
}

static int
wl_phy_mdpd_tiagain(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 mdpd_tiagain_set[6] = {0};
	int32 mdpd_tiagain = 0;
	int8 mdpd_tiagain_get[6] = {0};
	int8 value;
	uint argc;
	char *endptr;
	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;
	for (i = 0; i < 6; i++) {
		if (argc > i) {
			mdpd_tiagain_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}
	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&mdpd_tiagain)) < 0) {
			return (ret);
		}
		mdpd_tiagain = dtoh32(mdpd_tiagain);
		// each pwr_pt uses 4 bits.
		for (i = 0; i < 6; i++) {
			mdpd_tiagain_get[i] = (int8)((mdpd_tiagain >> (4 * i)) & 0xF);
			if (mdpd_tiagain_get[i] == 15) mdpd_tiagain_get[i] = -1;
		}
		printf("mdpd_tiagain for each pwr_pt: %d %d %d %d %d %d\n",
			mdpd_tiagain_get[0], mdpd_tiagain_get[1], mdpd_tiagain_get[2],
			mdpd_tiagain_get[3], mdpd_tiagain_get[4], mdpd_tiagain_get[5]);
	} else {
		// bit0-3 for pwr_pt0, bit4-7 for pwr_pt1, bit8-11 for pwr_pt2,
		// bit12-15 for pwr_pt3, bit16-19 for pwr_pt4, bit20-23 for pwr_pt5.
		if (argc > 6) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		} else if (argc == 1) {
			for (i = 0; i < 6; i++) { // MDPD_MAX_CAL_PWR_PT = 6
				value = mdpd_tiagain_set[0] & 0xF;
				mdpd_tiagain |= (dtoh32(value & 0xF) << (4 * i));
			}
		} else {
			for (i = 0; i < argc; i++) {
				value = mdpd_tiagain_set[i] & 0xF;
				mdpd_tiagain |= (dtoh32(value & 0xF) << (4 * i));
			}
		}
		ret = wlu_iovar_set(wl, cmd->name, &mdpd_tiagain,
				sizeof(mdpd_tiagain));
	}
	return ret;
}

static int
wl_phy_mdpd_deltagain(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 mdpd_deltagain_set[6] = {0};
	int32 mdpd_deltagain = 0;
	int8 mdpd_deltagain_get[6] = {0};
	int8 value;
	uint argc;
	char *endptr;
	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;
	for (i = 0; i < 6; i++) {
		if (argc > i) {
			mdpd_deltagain_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}
	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&mdpd_deltagain)) < 0) {
			return (ret);
		}
		mdpd_deltagain = dtoh32(mdpd_deltagain);
		// each pwr_pt uses 5 bits.
		for (i = 0; i < 6; i++) {
			mdpd_deltagain_get[i] = (int8)((mdpd_deltagain >> (5 * i)) & 0x1F);
			if (mdpd_deltagain_get[i] >= 16)
				mdpd_deltagain_get[i] -= 32;
		}
		printf("mdpd_deltagain for each pwr_pt: %d %d %d %d %d %d\n",
			mdpd_deltagain_get[0], mdpd_deltagain_get[1], mdpd_deltagain_get[2],
			mdpd_deltagain_get[3], mdpd_deltagain_get[4], mdpd_deltagain_get[5]);
	} else {
		// bit0-4 for pwr_pt0, bit5-9 for pwr_pt1, bit10-14 for pwr_pt2,
		// bit15-19 for pwr_pt3, bit20-24 for pwr_pt4, bit25-29 for pwr_pt5.
		if (argc > 6) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		} else if (argc == 1) {
			// supported values are -15 and 15
			if (mdpd_deltagain_set[0] < -15 || mdpd_deltagain_set[0] > 15) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			}
			for (i = 0; i < 6; i++) { // MDPD_MAX_CAL_PWR_PT = 6
				value = mdpd_deltagain_set[0] & 0x1F;
				mdpd_deltagain |= (dtoh32(value & 0x1F) << (5 * i));
			}
		} else {
			for (i = 0; i < argc; i++) {
				// supported values are -15 and 15
				if (mdpd_deltagain_set[i] < -15 ||
				    mdpd_deltagain_set[i] > 15) {
					printf("error: value out of range\n");
					return BCME_USAGE_ERROR;
				} else {
					value = mdpd_deltagain_set[i] & 0x1F;
					mdpd_deltagain |= (dtoh32(value & 0x1F) << (5 * i));
				}
			}
		}
		ret = wlu_iovar_set(wl, cmd->name, &mdpd_deltagain,
				sizeof(mdpd_deltagain));
	}
	return ret;
}

static int
wl_phy_mdpd_wfmode(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	int16 mdpd_wfmode_set[2] = {0};
	int32 mdpd_wfmode = 0;
	int16 mdpd_wfmode_get[2] = {0};
	uint argc;
	char *endptr;
	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;
	for (i = 0; i < 2; i++) {
		if (argc > i) {
			mdpd_wfmode_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
		}
	}
	if (argc == 0) {
		if ((ret = wlu_iovar_getint(wl, cmd->name, (int*)&mdpd_wfmode)) < 0) {
			return (ret);
		}
		mdpd_wfmode = dtoh32(mdpd_wfmode);
		// each arg uses 16 bits.
		mdpd_wfmode_get[0] = (uint16)(mdpd_wfmode & 0xFFFF);
		mdpd_wfmode_get[1] = (uint16)(mdpd_wfmode >> 16);
		printf("mdpd_wfmode for rxeqlpretrain and mDPD cal: %d %d\n",
			mdpd_wfmode_get[0], mdpd_wfmode_get[1]);
	} else {
		if (argc > 2) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		} else if (argc == 1) {
			// supported values are -1/1/2/3/4
			if (mdpd_wfmode_set[0] < -1 || mdpd_wfmode_set[0] == 0 ||
			    mdpd_wfmode_set[0] > 6) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			}
			mdpd_wfmode = (mdpd_wfmode_set[0] & 0xFFFF) |
			              ((mdpd_wfmode_set[0] & 0xFFFF) << 16);
		} else {
			// supported values are -1/1/2/3/4
			if (mdpd_wfmode_set[0] < -1 || mdpd_wfmode_set[0] == 0 ||
			    mdpd_wfmode_set[0] > 6 || mdpd_wfmode_set[1] < -1 ||
			    mdpd_wfmode_set[1] == 0 || mdpd_wfmode_set[1] > 6) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			}
			mdpd_wfmode = (mdpd_wfmode_set[0] & 0xFFFF) |
			              ((mdpd_wfmode_set[1] & 0xFFFF) << 16);
		}
		ret = wlu_iovar_set(wl, cmd->name, &mdpd_wfmode,
				sizeof(mdpd_wfmode));
	}
	return ret;
}

static int
wl_phy_mdpd_z2thresh(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	phy_mdpd_int8_6val_t thresh = {0};
	int16 thresh_set[MDPD_MAX_CAL_PWR_PT] = {0};
	uint argc;
	char *endptr;

	/* Count arguments */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	/* Parse arguments */
	for (i = 0; i < MDPD_MAX_CAL_PWR_PT; i++) {
		if (argc > i) {
			thresh_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
			/* Validate range */
			if (thresh_set[i] < -16 ||
			    thresh_set[i] > 15) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			}
			thresh.pwrpt[i] = (int8)thresh_set[i];
		}
	}

	if (argc == 0) {
		/* GET operation */
		if ((ret = wlu_iovar_get(wl, cmd->name, &thresh,
				sizeof(thresh))) < 0) {
			return ret;
		}
		printf("z2Thresh for pwr_pt 0-5: %d %d %d %d %d %d\n",
			thresh.pwrpt[0], thresh.pwrpt[1],
			thresh.pwrpt[2], thresh.pwrpt[3],
			thresh.pwrpt[4], thresh.pwrpt[5]);
	} else {
		/* SET operation */
		if (argc > MDPD_MAX_CAL_PWR_PT) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		}
		/* Sanity check: z2Thresh must be strictly smaller than z3Thresh */
		phy_mdpd_int8_6val_t z3thresh;
		int ret_get;

		ret_get = wlu_iovar_get(wl, "phy_mdpd_z3thresh", &z3thresh,
			sizeof(z3thresh));
		if (ret_get == 0) {
			for (i = 0; i < MDPD_MAX_CAL_PWR_PT; i++) {
				if (thresh.pwrpt[i] != 0 &&
				    thresh.pwrpt[i] >= z3thresh.pwrpt[i]) {
					printf("error: z2Thresh must be < z3Thresh "
						"for pwr_pt %d\n", i);
					return BCME_USAGE_ERROR;
				}
			}
		}
		ret = wlu_iovar_set(wl, cmd->name, &thresh,
			sizeof(thresh));
	}
	return ret;
}

static int
wl_phy_mdpd_z3thresh(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	phy_mdpd_int8_6val_t thresh = {0};
	int16 thresh_set[MDPD_MAX_CAL_PWR_PT] = {0};
	uint argc;
	char *endptr;

	/* Count arguments */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	/* Parse arguments */
	for (i = 0; i < MDPD_MAX_CAL_PWR_PT; i++) {
		if (argc > i) {
			thresh_set[i] = strtol(argv[1 + i], &endptr, 0);
			if (*endptr != '\0') {
				printf("error\n");
				return BCME_USAGE_ERROR;
			}
			/* Validate range */
			if (thresh_set[i] < -16 ||
			    thresh_set[i] > 15) {
				printf("error: value out of range\n");
				return BCME_USAGE_ERROR;
			}
			thresh.pwrpt[i] = (int8)thresh_set[i];
		}
	}

	if (argc == 0) {
		/* GET operation */
		if ((ret = wlu_iovar_get(wl, cmd->name, &thresh,
				sizeof(thresh))) < 0) {
			return ret;
		}
		printf("z3Thresh for pwr_pt 0-5: %d %d %d %d %d %d\n",
			thresh.pwrpt[0], thresh.pwrpt[1],
			thresh.pwrpt[2], thresh.pwrpt[3],
			thresh.pwrpt[4], thresh.pwrpt[5]);
	} else {
		/* SET operation */
		if (argc > MDPD_MAX_CAL_PWR_PT) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		}
		/* Sanity check: z3Thresh must be strictly larger than z2Thresh */
		phy_mdpd_int8_6val_t z2thresh;
		int ret_get;

		ret_get = wlu_iovar_get(wl, "phy_mdpd_z2thresh", &z2thresh,
			sizeof(z2thresh));
		if (ret_get == 0) {
			for (i = 0; i < MDPD_MAX_CAL_PWR_PT; i++) {
				if (thresh.pwrpt[i] != 0 &&
				    thresh.pwrpt[i] <= z2thresh.pwrpt[i]) {
					printf("error: z3Thresh must be > z2Thresh "
						"for pwr_pt %d\n", i);
					return BCME_USAGE_ERROR;
				}
			}
		}
		ret = wlu_iovar_set(wl, cmd->name, &thresh,
			sizeof(thresh));
	}
	return ret;
}

static int
wl_phy_mdpd_baseindex_factor(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	phy_mdpd_int8_4val_t factor = {{0}};
	int16 factor_set[WLC_TXCORE_MAX] = {0};
	uint argc;
	char *endptr;

	/* Count arguments */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	if (argc == 0) {
		/* GET operation */
		if ((ret = wlu_iovar_get(wl, cmd->name, &factor,
				sizeof(factor))) < 0) {
			return ret;
		}
		printf("baseindex_factor for core 0-3: %d %d %d %d\n",
			factor.val[0], factor.val[1],
			factor.val[2], factor.val[3]);
	} else {
		/* SET operation */
		if (argc > WLC_TXCORE_MAX) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		}
		for (i = 0; i < WLC_TXCORE_MAX; i++) {
			if (argc > i) {
				factor_set[i] = strtol(argv[1 + i], &endptr, 0);
				if (*endptr != '\0') {
					printf("error\n");
					return BCME_USAGE_ERROR;
				}
				/* Validate range: signed 7 bits (-64 to 63) */
				if ((factor_set[i] < -64 || factor_set[i] > 63) &&
					(factor_set[i] != -128)) {
					printf("error: value out of range\n");
					return BCME_USAGE_ERROR;
				}
				factor.val[i] = (int8)factor_set[i];
			}
		}
		if (argc == 1) {
			for (i = 1; i < WLC_TXCORE_MAX; i++) {
				factor.val[i] = factor.val[0];
			}
		}
		ret = wlu_iovar_set(wl, cmd->name, &factor, sizeof(factor));
	}
	return ret;
}

static int
wl_phy_mdpd_gaindroop_degree(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	phy_mdpd_int8_4val_t degree = {{0}};
	int16 degree_set[WLC_TXCORE_MAX] = {0};
	uint argc;
	char *endptr;

	/* Count arguments */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	if (argc == 0) {
		/* GET operation */
		if ((ret = wlu_iovar_get(wl, cmd->name, &degree,
				sizeof(degree))) < 0) {
			return ret;
		}
		printf("gaindroop_degree for core 0-3: %d %d %d %d\n",
			degree.val[0], degree.val[1],
			degree.val[2], degree.val[3]);
	} else {
		/* SET operation */
		if (argc > WLC_TXCORE_MAX) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		}
		for (i = 0; i < WLC_TXCORE_MAX; i++) {
			if (argc > i) {
				degree_set[i] = strtol(argv[1 + i], &endptr, 0);
				if (*endptr != '\0') {
					printf("error\n");
					return BCME_USAGE_ERROR;
				}
				/* Validate range: signed 8 bits (-128 to 127) */
				if (degree_set[i] < -128 || degree_set[i] > 127) {
					printf("error: value out of range\n");
					return BCME_USAGE_ERROR;
				}
				degree.val[i] = (int8)degree_set[i];
			}
		}
		if (argc == 1) {
			for (i = 1; i < WLC_TXCORE_MAX; i++) {
				degree.val[i] = degree.val[0];
			}
		}
		ret = wlu_iovar_set(wl, cmd->name, &degree, sizeof(degree));
	}
	return ret;
}

static int
wl_phy_mdpd_align_rxeql_fsm(void *wl, cmd_t *cmd, char **argv)
{
	uint i;
	int ret;
	phy_mdpd_int8_3val_t fsm = {{0}};
	int16 fsm_set[3] = {0};
	uint argc;
	char *endptr;

	/* Count arguments */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	if (argc == 0) {
		/* GET operation */
		if ((ret = wlu_iovar_get(wl, cmd->name, &fsm,
				sizeof(fsm))) < 0) {
			return ret;
		}
		printf("align_rxeql_fsm: %d %d %d\n",
			fsm.val[0], fsm.val[1], fsm.val[2]);
	} else {
		/* SET operation */
		if (argc > 3) {
			printf("error\n");
			return BCME_USAGE_ERROR;
		}
		for (i = 0; i < 3; i++) {
			if (argc > i) {
				fsm_set[i] = strtol(argv[1 + i], &endptr, 0);
				if (*endptr != '\0') {
					printf("error\n");
					return BCME_USAGE_ERROR;
				}
				/* Validate range: signed 8 bits (-128 to 127) */
				if (fsm_set[i] < -128 || fsm_set[i] > 127) {
					printf("error: value out of range\n");
					return BCME_USAGE_ERROR;
				}
				fsm.val[i] = (int8)fsm_set[i];
			} else {
				fsm.val[i] = -128;
			}
		}
		ret = wlu_iovar_set(wl, cmd->name, &fsm, sizeof(fsm));
	}
	return ret;
}

static int
wl_phy_force_vsdb_chans(void *wl, cmd_t *cmd, char **argv)
{
	uint16 *chans = NULL;
	int ret = 0;
	void	*ptr;

	UNUSED_PARAMETER(wl); UNUSED_PARAMETER(cmd);

	if (argv[1] == NULL) {
		if ((ret = wlu_var_getbuf(wl, "force_vsdb_chans", NULL, 0, &ptr) < 0)) {
				printf("wl_phy_maxpower: fail to get maxpower\n");
				return ret;
		}
		chans = (uint16*)ptr;
		printf("Chans : %x %x\n", chans[0], chans[1]);
	} else if (argv[1] && argv[2]) {
		/* Allocate memory */
		chans = (uint16*)CALLOC(2 * sizeof(uint16));
		if (chans == NULL) {
			printf("unable to allocate Memory\n");
			return BCME_NOMEM;
		}
		chans[0]  = wf_chspec_aton(argv[1]);
		chans[1]  = wf_chspec_aton(argv[2]);
		if (((chans[0] & 0xff) == 0) || ((chans[1] & 0xff) == 0)) {
			chans[0] = 0;
			chans[1] = 0;
		}
		ret = wlu_iovar_setbuf(wl, cmd->name, chans, 2 * sizeof(uint16),
			buf, WLC_IOCTL_MAXLEN);
		if (chans)
			free(chans);
	} else {
		ret = BCME_USAGE_ERROR;
	}

	return ret;
}

static int
wl_phy_pavars(void *wl, cmd_t *cmd, char **argv)
{
#if defined(DONGLEBUILD)
		return 0;
#else
		const pavars_t *pav = pavars;
		uint16	inpa[WL_PHY_PAVARS_LEN];
		char	*cpar = NULL, *p = NULL;
		char	*par;
		char	delimit[2] = " ";
		int err = 0;
		unsigned int val, val2[SROM_PAVAR];
		void	*ptr = NULL;
		int paparambwver = 0;
		int sromrev = 0;

		const char *iovar = "nvram_dump";
		void *p1 = NULL;

		if ((err = wlu_var_getbuf(wl, iovar, NULL, 0, &p1)) < 0) {
			if ((err = wlu_get(wl, WLC_NVRAM_DUMP, &buf[0], WLC_IOCTL_MAXLEN)) < 0)
				return err;
			p1 = (void *)buf;
		}
		if ((p1 = strstr(p1, "paparambwver"))) {
			char *q = NULL;
			p1 = (void*)((char*)p1 + 13);
			paparambwver = strtoul(p1, &q, 10);
		}

		err = wlu_iovar_getint(wl, "sromrev", &sromrev);
		if (paparambwver == 1)
			pav = pavars_bwver_1;
		else if (paparambwver == 2)
			pav = pavars_bwver_2;
		else if (paparambwver == 3)
			pav = pavars_bwver_3;
		else if (paparambwver == 4)
			pav = pavars_bwver_4;
		else {
		  if (sromrev > 12 && sromrev != 16 && sromrev < 18) {
			pav = pavars_SROM13;
		  }
		  if (sromrev == 18)
			pav = pavars_SROM18;
		  if (sromrev >= 19)
			pav = pavars_SROM19;
		  if (sromrev == 12)
			pav = pavars_SROM12;
		  if (sromrev < 12 || sromrev == 16 || sromrev == 17) {
			pav = pavars;
		  }
		}
		if (*++argv) {	/* set */
			while (pav->phy_type != PHY_TYPE_NULL) {
				bool found = FALSE;
				int i = 0;
				inpa[i++] = pav->phy_type;
				inpa[i++] = pav->bandrange;
				inpa[i++] = pav->chain;

				par = CALLOC(strlen(pav->vars)+1);
				if (!par)
					return BCME_NOMEM;

				strcpy(par, pav->vars);

				cpar = strtok (par, delimit);	/* current param */

				if (pav->phy_type == PHY_TYPE_AC) {
				  int pnum = 0, n;
				  if (sromrev >= 12 && sromrev != 16 && sromrev != 17) {
					if ((pav->bandrange == WL_CHAN_FREQ_RANGE_2G) ||
					   (pav->bandrange == WL_CHAN_FREQ_RANGE_2G_40) ||
					   (pav->bandrange == WL_CHAN_FREQ_RANGE_2G_20_CCK)) {
							pnum = 4;
					} else if ((pav->bandrange ==
						WL_CHAN_FREQ_RANGE_5G_5BAND) ||
						(pav->bandrange ==
						WL_CHAN_FREQ_RANGE_5G_5BAND_40) ||
						(pav->bandrange ==
						WL_CHAN_FREQ_RANGE_5G_5BAND_80))
							pnum = 20;
					else if (pav->bandrange == WL_CHAN_FREQ_RANGE_5G_5BAND_160)
						pnum = 16;
					else if ((pav->bandrange ==
						WL_CHAN_FREQ_RANGE_5GEXT_5BAND) ||
						(pav->bandrange ==
						WL_CHAN_FREQ_RANGE_5GEXT_5BAND_40) ||
						(pav->bandrange ==
						WL_CHAN_FREQ_RANGE_5GEXT_5BAND_80))
							pnum = 8;
					else if ((pav->bandrange ==
						WL_CHAN_FREQ_RANGE_5GEXT_5BAND_160))
							pnum = 12;
					else if ((pav->bandrange ==
						WL_CHAN_FREQ_RANGE_6G_7BAND) ||
						(pav->bandrange ==
						WL_CHAN_FREQ_RANGE_6G_7BAND_40) ||
						(pav->bandrange ==
						WL_CHAN_FREQ_RANGE_6G_7BAND_80) ||
						(pav->bandrange ==
						WL_CHAN_FREQ_RANGE_6G_7BAND_160))
							pnum = 28;
					else if ((pav->bandrange ==
						WL_CHAN_FREQ_RANGE_6G_7BAND_320))
							pnum = 24;
					else if ((pav->bandrange ==
						WL_CHAN_FREQ_RANGE_AVVMID))
							pnum = 18;
				  }
				  if (sromrev < 12 || sromrev == 16) {
					if (pav->bandrange == WL_CHAN_FREQ_RANGE_2G)
					  pnum = 3;
					else if (pav->bandrange == WL_CHAN_FREQ_RANGE_5G_4BAND)
					  pnum = 12;
				  }
				  /* defining 4 term PA-params with 4 sub-bands on 5G */
				  if (sromrev == 17) {
					if (pav->bandrange == WL_CHAN_FREQ_RANGE_2G)
					  pnum = 4;
					else if (pav->bandrange == WL_CHAN_FREQ_RANGE_5G_4BAND)
					  pnum = 16;
				  }
				  if (cpar) {
					/* Find the parameter in the input argument list */
					if ((p = find_pattern2(argv, cpar, val2, pnum))) {
						found = TRUE;
						for (n = 0; n < pnum; n ++)
							inpa[i + n] = (uint16)val2[n];
					}
				  }
				} else {
					do {
						val = 0;
						if (cpar == NULL) {
							inpa[i] = val;
							break;
						}
						/* Find the parameter in the input argument list */
						if ((p = find_pattern(argv, cpar, &val))) {
							found = TRUE;
							inpa[i] = (uint16)val;
						} else
							inpa[i] = 0;
						i++;
					} while ((cpar = strtok (NULL, delimit)) != NULL);
				}
				free(par);

				if (found) {
					if ((err = wlu_var_setbuf(wl, cmd->name, inpa,
						WL_PHY_PAVARS_LEN * sizeof(uint16))) < 0) {
						printf("wl_phy_pavars: fail to set\n");
						return err;
					}
				}
				pav++;
			}
		} else {	/* get */
			while (pav->phy_type != PHY_TYPE_NULL) {
				int i = 0;
				uint16	*outpa;

				inpa[i++] = pav->phy_type;
				inpa[i++] = pav->bandrange;
				inpa[i++] = pav->chain;

				par = CALLOC(strlen(pav->vars)+1);
				if (!par)
					return BCME_NOMEM;
				strcpy(par, pav->vars);
				if ((err = wlu_var_getbuf_sm(wl, cmd->name, inpa,
					WL_PHY_PAVARS_LEN * sizeof(uint16), &ptr)) < 0) {
					printf("phy %x band %x chain %d err %d\n", pav->phy_type,
						pav->chain, pav->bandrange, err);
					free(par);
					break;
				}

				outpa = (uint16*)ptr;
				if (outpa[0] == PHY_TYPE_NULL) {
					pav++;
					free(par);
					continue;
				}

				cpar = strtok(par, delimit);	/* current param */

				if (pav->phy_type == PHY_TYPE_AC) {
				  int pnum = 0, n;
				  if (sromrev >= 12 && sromrev != 16 && sromrev != 17) {
					if ((pav->bandrange == WL_CHAN_FREQ_RANGE_2G) ||
						(pav->bandrange == WL_CHAN_FREQ_RANGE_2G_40) ||
						(pav->bandrange == WL_CHAN_FREQ_RANGE_2G_20_CCK)) {
							pnum = 4;
					} else if ((pav->bandrange ==
						WL_CHAN_FREQ_RANGE_5G_5BAND) ||
						(pav->bandrange ==
						WL_CHAN_FREQ_RANGE_5G_5BAND_40) ||
						(pav->bandrange == WL_CHAN_FREQ_RANGE_5G_5BAND_80))
							pnum = 20;
					else if (pav->bandrange == WL_CHAN_FREQ_RANGE_5G_5BAND_160)
						pnum = 16;
					else if ((pav->bandrange ==
						WL_CHAN_FREQ_RANGE_5GEXT_5BAND) ||
						(pav->bandrange ==
						WL_CHAN_FREQ_RANGE_5GEXT_5BAND_40) ||
						(pav->bandrange ==
						WL_CHAN_FREQ_RANGE_5GEXT_5BAND_80))
							pnum = 8;
					else if ((pav->bandrange ==
						WL_CHAN_FREQ_RANGE_5GEXT_5BAND_160))
							pnum = 12;
					else if ((pav->bandrange ==
						WL_CHAN_FREQ_RANGE_6G_7BAND) ||
						(pav->bandrange ==
						WL_CHAN_FREQ_RANGE_6G_7BAND_40) ||
						(pav->bandrange ==
						WL_CHAN_FREQ_RANGE_6G_7BAND_80) ||
						(pav->bandrange ==
						WL_CHAN_FREQ_RANGE_6G_7BAND_160))
							pnum = 28;
					else if ((pav->bandrange ==
						WL_CHAN_FREQ_RANGE_6G_7BAND_320))
							pnum = 24;
					else if ((pav->bandrange ==
						WL_CHAN_FREQ_RANGE_AVVMID))
							pnum = 18;
				  }
				  if (sromrev < 12 || sromrev == 16) {
					if (pav->bandrange == WL_CHAN_FREQ_RANGE_2G)
					  pnum = 3;
					else if (pav->bandrange == WL_CHAN_FREQ_RANGE_5G_4BAND)
					  pnum = 12;
				  }
				  /* defining 4 term PA-params with 4 sub-bands on 5G */
				  if (sromrev == 17) {
					if (pav->bandrange == WL_CHAN_FREQ_RANGE_2G)
					  pnum = 4;
					else if (pav->bandrange == WL_CHAN_FREQ_RANGE_5G_4BAND)
					  pnum = 16;
				  }
				  printf("%s=", cpar);
				  for (n = 0; n < pnum; n ++) {
					if (n != 0)
					  printf(",");
					printf("0x%x", outpa[i + n]);
				  }
				  printf("\n");
				} else {
					do {
						printf("%s=0x%x\n", cpar, outpa[i++]);
					} while ((cpar = strtok (NULL, delimit)) != NULL);
				}
				pav++;
				free(par);
			}
		}

		return err;
#endif /* DONGLEBUILD */
}

static int
wl_phy_rpcalvars(void *wl, cmd_t *cmd, char **argv)
{
#if defined(DONGLEBUILD)
	return 0;
#else
	int    err = 0, k;
	unsigned int val;
	wl_rpcal_t rpcal[2*WL_NUM_RPCALVARS], *rpcal_out;
	void *ptr = NULL;

	/* initialization */
	bzero(&(rpcal[0]), sizeof(wl_rpcal_t)*2*WL_NUM_RPCALVARS);

	if (*++argv) {	/* set */
		bool found = FALSE;

		if (find_pattern(argv, "rpcal2g", &val)) {
			found = TRUE;
			rpcal[WL_CHAN_FREQ_RANGE_2G].value  = (uint16) val;
			rpcal[WL_CHAN_FREQ_RANGE_2G].update = 1;
		}

		if (find_pattern(argv, "rpcal5gb0", &val)) {
			found = TRUE;
			rpcal[WL_CHAN_FREQ_RANGE_5G_BAND0].value  = (uint16) val;
			rpcal[WL_CHAN_FREQ_RANGE_5G_BAND0].update = 1;
		}

		if (find_pattern(argv, "rpcal5gb1", &val)) {
			found = TRUE;
			rpcal[WL_CHAN_FREQ_RANGE_5G_BAND1].value  = (uint16) val;
			rpcal[WL_CHAN_FREQ_RANGE_5G_BAND1].update = 1;
		}

		if (find_pattern(argv, "rpcal5gb2", &val)) {
			found = TRUE;
			rpcal[WL_CHAN_FREQ_RANGE_5G_BAND2].value  = (uint16) val;
			rpcal[WL_CHAN_FREQ_RANGE_5G_BAND2].update = 1;
		}

		if (find_pattern(argv, "rpcal5gb3", &val)) {
			found = TRUE;
			rpcal[WL_CHAN_FREQ_RANGE_5G_BAND3].value  = (uint16) val;
			rpcal[WL_CHAN_FREQ_RANGE_5G_BAND3].update = 1;
		}

		if (find_pattern(argv, "rpcal2gcore3", &val)) {
			found = TRUE;
			rpcal[WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_2G].value =
			(uint16) (val & 0xff);
			rpcal[WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_2G].update = 1;
		}

		if (find_pattern(argv, "rpcal5gb0core3", &val)) {
			found = TRUE;
			rpcal[WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_5G_BAND0].value =
			(uint16) (val & 0xff);
			rpcal[WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_5G_BAND0].update = 1;
		}

		if (find_pattern(argv, "rpcal5gb1core3", &val)) {
			found = TRUE;
			rpcal[WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_5G_BAND1].value =
			(uint16) (val & 0xff);
			rpcal[WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_5G_BAND1].update = 1;
		}

		if (find_pattern(argv, "rpcal5gb2core3", &val)) {
			found = TRUE;
			rpcal[WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_5G_BAND2].value =
			(uint16) (val & 0xff);
			rpcal[WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_5G_BAND2].update = 1;
		}

		if (find_pattern(argv, "rpcal5gb3core3", &val)) {
			found = TRUE;
			rpcal[WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_5G_BAND3].value =
			(uint16) (val & 0xff);
			rpcal[WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_5G_BAND3].update = 1;
		}

		if (found) {
			err = wlu_var_setbuf(wl, cmd->name, &(rpcal[0]),
			                     sizeof(wl_rpcal_t)*2*WL_NUM_RPCALVARS);
			if (err < 0) {
				printf("wl_phy_rpcalvars: fail to set\n");
				return err;
			}
		} else {
			printf("wl_phy_rpcalvars: fail to found matching rpcalvar name\n");
			return err;
		}

	} else {	/* get */

		err = wlu_var_getbuf(wl, cmd->name, &(rpcal[0]),
		                     sizeof(wl_rpcal_t)*2*WL_NUM_RPCALVARS, &ptr);

		if (err < 0) {
			printf("wl_phy_rpcalvars: fail to get\n");
			return err;
		} else {
			rpcal_out = (wl_rpcal_t*) ptr;
		}

		for (k = 0; k < 2*WL_NUM_RPCALVARS; k++) {

			switch (k) {
			case WL_CHAN_FREQ_RANGE_2G:
				printf("rpcal2g=0x%x ", rpcal_out[k].value);
				break;
			case WL_CHAN_FREQ_RANGE_5G_BAND0:
				printf("rpcal5gb0=0x%x ", rpcal_out[k].value);
				break;
			case WL_CHAN_FREQ_RANGE_5G_BAND1:
				printf("rpcal5gb1=0x%x ", rpcal_out[k].value);
				break;
			case WL_CHAN_FREQ_RANGE_5G_BAND2:
				printf("rpcal5gb2=0x%x ", rpcal_out[k].value);
				break;
			case WL_CHAN_FREQ_RANGE_5G_BAND3:
				printf("rpcal5gb3=0x%x\n", rpcal_out[k].value);
				break;
			case WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_2G:
				printf("rpcal2gcore3=0x%x ", rpcal_out[k].value);
				break;
			case WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_5G_BAND0:
				printf("rpcal5gb0core3=0x%x ", rpcal_out[k].value);
				break;
			case WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_5G_BAND1:
				printf("rpcal5gb1core3=0x%x ", rpcal_out[k].value);
				break;
			case WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_5G_BAND2:
				printf("rpcal5gb2core3=0x%x ", rpcal_out[k].value);
				break;
			case WL_NUM_RPCALVARS+WL_CHAN_FREQ_RANGE_5G_BAND3:
				printf("rpcal5gb3core3=0x%x\n", rpcal_out[k].value);
				break;
			}
		}
	}

	return 0;
#endif /* DONGLEBUILD */
}

static int
wl_phy_rpcalphasevars(void *wl, cmd_t *cmd, char **argv)
{
#if defined(DONGLEBUILD)
	return 0;
#else
	int    err = 0, k;
	unsigned int val;
	wl_rpcal_phase_t rpcal_phase[WL_NUM_RPCALPHASEVARS], *rpcal_phase_out;
	void *ptr = NULL;

	/* initialization */
	memset(&(rpcal_phase[0]), 0, sizeof(wl_rpcal_phase_t)*WL_NUM_RPCALPHASEVARS);

	if (*++argv) {	/* set */
		bool found = FALSE;

		if (find_pattern(argv, "rpcal_phase2g", &val)) {
			found = TRUE;
			rpcal_phase[WL_CHAN_FREQ_RANGE_2G].value  = (uint16) val;
			rpcal_phase[WL_CHAN_FREQ_RANGE_2G].update = 1;
		}

		if (find_pattern(argv, "rpcal_phase5gb0", &val)) {
			found = TRUE;
			rpcal_phase[WL_CHAN_FREQ_RANGE_5G_BAND0].value  = (uint16) val;
			rpcal_phase[WL_CHAN_FREQ_RANGE_5G_BAND0].update = 1;
		}

		if (find_pattern(argv, "rpcal_phase5gb1", &val)) {
			found = TRUE;
			rpcal_phase[WL_CHAN_FREQ_RANGE_5G_BAND1].value  = (uint16) val;
			rpcal_phase[WL_CHAN_FREQ_RANGE_5G_BAND1].update = 1;
		}

		if (find_pattern(argv, "rpcal_phase5gb2", &val)) {
			found = TRUE;
			rpcal_phase[WL_CHAN_FREQ_RANGE_5G_BAND2].value  = (uint16) val;
			rpcal_phase[WL_CHAN_FREQ_RANGE_5G_BAND2].update = 1;
		}

		if (find_pattern(argv, "rpcal_phase5gb3", &val)) {
			found = TRUE;
			rpcal_phase[WL_CHAN_FREQ_RANGE_5G_BAND3].value  = (uint16) val;
			rpcal_phase[WL_CHAN_FREQ_RANGE_5G_BAND3].update = 1;
		}

		if (found) {
			err = wlu_var_setbuf(wl, cmd->name, &(rpcal_phase[0]),
			                     sizeof(wl_rpcal_phase_t)*WL_NUM_RPCALPHASEVARS);
			if (err < 0) {
				printf("wl_phy_rpcalphasevars: fail to set\n");
				return err;
			}
		} else {
			printf("wl_phy_rpcalphasevars: fail to found matching rpcalphase name\n");
			return err;
		}

	} else {	/* get */

		err = wlu_var_getbuf(wl, cmd->name, &(rpcal_phase[0]),
		                     sizeof(wl_rpcal_phase_t)*WL_NUM_RPCALPHASEVARS, &ptr);

		if (err < 0) {
			printf("wl_phy_rpcalphasevars: fail to get\n");
			return err;
		} else {
			rpcal_phase_out = (wl_rpcal_phase_t*) ptr;
		}

		for (k = 0; k < WL_NUM_RPCALPHASEVARS; k++) {

			switch (k) {
			case WL_CHAN_FREQ_RANGE_2G:
				printf("rpcal_phase2g=0x%x ", rpcal_phase_out[k].value);
				break;
			case WL_CHAN_FREQ_RANGE_5G_BAND0:
				printf("rpcal_phase5gb0=0x%x ", rpcal_phase_out[k].value);
				break;
			case WL_CHAN_FREQ_RANGE_5G_BAND1:
				printf("rpcal_phase5gb1=0x%x ", rpcal_phase_out[k].value);
				break;
			case WL_CHAN_FREQ_RANGE_5G_BAND2:
				printf("rpcal_phase5gb2=0x%x ", rpcal_phase_out[k].value);
				break;
			case WL_CHAN_FREQ_RANGE_5G_BAND3:
				printf("rpcal_phase5gb3=0x%x\n", rpcal_phase_out[k].value);
				break;
			}
		}
	}

	return 0;
#endif /* DONGLEBUILD */
}

static int
wl_phy_align_sniffer(void *wl, cmd_t *cmd, char **argv)
{
	int ret = 0;
	int err = 0;
	void *ptr = NULL;
	struct ether_addr ea;
	struct ether_addr *eapp;

	if (!*++argv) { /* get */
		bzero(&ea, sizeof(ea));
		err = wlu_var_getbuf(wl, cmd->name, &ea,
		                     sizeof(struct ether_addr), &ptr);
		if (err < 0) {
			printf("wl_phy_align_sniffer: fail to get\n");
			return err;
		} else {
			eapp = (struct ether_addr *)ptr;
			ea  = (struct ether_addr)(*eapp);
		}
		printf("%s\n", wl_ether_etoa(&ea));
	}
	else if (wl_ether_atoe(*argv, &ea)) { /* set */
		err = wlu_var_setbuf(wl, cmd->name, &ea,
		                     sizeof(struct ether_addr));
		if (err < 0) {
			printf("wl_phy_align_sniffer: fail to set\n");
			return err;
		}
	}
	else {
		fprintf(stderr, " ERROR: align: no valid ether addr provided\n");
		return BCME_USAGE_ERROR;
	}

	return ret;
}

static int
wl_phy_fem(void *wl, cmd_t *cmd, char **argv)
{
#if defined(DONGLEBUILD)
	return 0;
#else
	srom_fem_t	fem;
	srom_fem_t	*rfem;
	void		*ptr;
	bool	found = FALSE;
	int	err = 0;
	uint	val;

	UNUSED_PARAMETER(cmd);

	if (*++argv) {	/* write fem */

		/* fem2g */
		memset(&fem, 0, sizeof(srom_fem_t));

		if (find_pattern(argv, "tssipos2g", &val)) {
			found = TRUE;
			fem.tssipos = val;
		}

		if (find_pattern(argv, "extpagain2g", &val)) {
			found = TRUE;
			fem.extpagain = val;
		}

		if (find_pattern(argv, "pdetrange2g", &val)) {
			found = TRUE;
			fem.pdetrange = val;
		}

		if (find_pattern(argv, "triso2g", &val)) {
			found = TRUE;
			fem.triso = val;
		}

		if (find_pattern(argv, "antswctl2g", &val)) {
			found = TRUE;
			fem.antswctrllut = val;
		}

		if (found) {
			if ((err = wlu_var_setbuf(wl, "fem2g", &fem, sizeof(srom_fem_t)) < 0))
				printf("wl_phy_fem: fail to set fem2g\n");
			else
				printf("fem2g set\n");
		}

		found = FALSE;
		/* fem5g */
		memset(&fem, 0, sizeof(srom_fem_t));

		if (find_pattern(argv, "tssipos5g", &val)) {
			found = TRUE;
			fem.tssipos = val;
		}

		if (find_pattern(argv, "extpagain5g", &val)) {
			found = TRUE;
			fem.extpagain = val;
		}

		if (find_pattern(argv, "pdetrange5g", &val)) {
			found = TRUE;
			fem.pdetrange = val;
		}

		if (find_pattern(argv, "triso5g", &val)) {
			found = TRUE;
			fem.triso = val;
		}

		if (find_pattern(argv, "antswctl5g", &val)) {
			found = TRUE;
			fem.antswctrllut = val;
		}

		if (found) {
			if ((err = wlu_var_setbuf(wl, "fem5g", &fem, sizeof(srom_fem_t)) < 0))
				printf("wl_phy_fem: fail to set fem5g\n");
			else
				printf("fem5g set\n");
		}
	} else {
		if ((err = wlu_var_getbuf(wl, "fem2g", NULL, 0, (void**)&ptr) < 0)) {
			printf("wl_phy_fem: fail to get fem2g\n");
		} else {
			rfem = (srom_fem_t*)ptr; /* skip the "fem2g" */
			printf("tssipos2g=0x%x extpagain2g=0x%x pdetrange2g=0x%x"
			       " triso2g=0x%x antswctl2g=0x%x\n",
			       rfem->tssipos, rfem->extpagain, rfem->pdetrange,
			       rfem->triso, rfem->antswctrllut);
	       }

		if ((err = wlu_var_getbuf(wl, "fem5g", NULL, 0, (void**)&ptr) < 0)) {
			printf("wl_phy_fem: fail to get fem5g\n");
		} else {
			rfem = (srom_fem_t*)ptr; /* skip the "fem2g" */
			printf("tssipos5g=0x%x extpagain5g=0x%x pdetrange5g=0x%x"
			       " triso5g=0x%x antswctl5g=0x%x\n",
			       rfem->tssipos, rfem->extpagain, rfem->pdetrange,
			       rfem->triso, rfem->antswctrllut);
		}
	}

	return err;
#endif /* DONGLEBUILD */
}

static int
wl_phy_tempsense(void *wl, cmd_t *cmd, char **argv)
{
	wl_phy_tempsense_args_t args;
	int err;

	BCM_REFERENCE(cmd);

	bzero(&args, sizeof(args));
	args.type = WL_PHY_TEMPSENSE_TYPE_NORMAL;
	args.core = -1;
	args.Av = -1;
	args.Vmid = -1;
	args.delay = -1;

	argv++;
	if (*argv) {
		if (strcmp(*argv, "-h") == 0 || strcmp(*argv, "--help") == 0 ||
		    strcmp(*argv, "help") == 0) {
			return BCME_USAGE_ERROR;
		} else if (strcmp(*argv, "--fem") == 0 || strcmp(*argv, "-f") == 0) {
			args.type = WL_PHY_TEMPSENSE_TYPE_FEM;
			argv++;
			if (*argv) {
				if (strcmp(*argv, "all") == 0) {
					args.core = -1;
				} else {
					args.core = (int16)strtol(*argv, NULL, 0);
				}
				argv++;
				if (*argv) {
					args.Av = (int16)strtol(*argv, NULL, 0);
					argv++;
					if (*argv) {
						args.Vmid = (int16)strtol(*argv, NULL, 0);
						argv++;
						if (*argv) {
							args.delay = (int16)strtol(*argv, NULL, 0);
						}
					}
				}
			}
		} else {
			return BCME_USAGE_ERROR;
		}
	}

	if (args.type == WL_PHY_TEMPSENSE_TYPE_FEM) {
		wl_fem_tempsense_result_t result;
		uint16 i, c;

		err = wlu_iovar_getbuf(wl, "phy_tempsense", &args, sizeof(args),
			&result, sizeof(result));
		if (err < 0) {
			printf("wl phy_tempsense --fem failed with error %d\n", err);
			return err;
		}

		for (c = 0; c < result.num_cores; c++) {
			for (i = 0; i < result.samples_per_core; i++) {
				printf("%s%d", (c == 0 && i == 0) ? "" : " ",
					result.samps[c * result.samples_per_core + i]);
			}
		}
		printf("\n");
	} else {
		int32 val = 0;
		char getbuf[WLC_IOCTL_SMLEN];

		bzero(getbuf, sizeof(getbuf));
		err = wlu_iovar_getbuf(wl, "phy_tempsense", &args, sizeof(args),
			getbuf, sizeof(getbuf));

		if (err < 0) {
			printf("wl phy_tempsense failed with error %d\n", err);
			return err;
		}

		val = dtoh32(*(int32 *)getbuf);
		printf("%d (0x%x)\n", val, val);
	}

	return 0;
}

static int
wl_phy_maxpower(void *wl, cmd_t *cmd, char **argv)
{
#if defined(DONGLEBUILD)
	return 0;
#else
	int	err = 0;
	uint	val;
	uint8	maxp[8] = {0};
	void	*ptr;
	uint8	*rmaxp;

	UNUSED_PARAMETER(cmd);

	if (*++argv) {	/* write maxpower */

		if (find_pattern(argv, "maxp2ga0", &val))
			maxp[0] = val;
		else
			printf("Missing maxp2ga0\n");

		if (find_pattern(argv, "maxp2ga1", &val))
			maxp[1] = val;
		else
			printf("Missing maxp2ga1\n");

		if (find_pattern(argv, "maxp5ga0", &val))
			maxp[2] = val;
		else
			printf("Missing maxp5ga0\n");

		if (find_pattern(argv, "maxp5ga1", &val))
			maxp[3] = val;
		else
			printf("Missing maxp5ga1\n");

		if (find_pattern(argv, "maxp5gla0", &val))
			maxp[4] = val;
		else
			printf("Missing maxp5gla0\n");

		if (find_pattern(argv, "maxp5gla1", &val))
			maxp[5] = val;
		else
			printf("Missing maxp5gla1\n");

		if (find_pattern(argv, "maxp5gha0", &val))
			maxp[6] = val;
		else
			printf("Missing maxp5gha0\n");

		if (find_pattern(argv, "maxp5gha1", &val))
			maxp[7] = val;
		else
			printf("Missing maxp5gha1\n");

		if ((err = wlu_var_setbuf(wl, "maxpower", &maxp, 8 * sizeof(uint8)) < 0)) {
			printf("wl_phy_maxpower: fail to set\n");
		}
	} else {
		if ((err = wlu_var_getbuf(wl, "maxpower", NULL, 0, &ptr) < 0)) {
			printf("wl_phy_maxpower: fail to get maxpower\n");
			return err;
		}
		rmaxp = (uint8*)ptr;
		printf("maxp2ga0=%x\n", rmaxp[0]);
		printf("maxp2ga1=%x\n", rmaxp[1]);
		printf("maxp5ga0=%x\n", rmaxp[2]);
		printf("maxp5ga1=%x\n", rmaxp[3]);
		printf("maxp5gla0=%x\n", rmaxp[4]);
		printf("maxp5gla1=%x\n", rmaxp[5]);
		printf("maxp5gha0=%x\n", rmaxp[6]);
		printf("maxp5gha1=%x\n", rmaxp[7]);
	}

	return err;
#endif /* DONGLEBUILD */
}

static int
wl_pkteng(void *wl, cmd_t *cmd, char **argv)
{
	wl_pkteng_t pkteng;

	memset(&pkteng, 0, sizeof(pkteng));
	if (strcmp(cmd->name, "pkteng_stop") == 0) {
		if (!*++argv)
			return BCME_USAGE_ERROR;
		if (strcmp(*argv, "tx") == 0)
			pkteng.flags = WL_PKTENG_PER_TX_STOP;
		else if (strcmp(*argv, "rx") == 0)
			pkteng.flags = WL_PKTENG_PER_RX_STOP;
		else
			return BCME_USAGE_ERROR;
	}
	else if (strcmp(cmd->name, "pkteng_start") == 0) {
		if (!*++argv)
			return BCME_USAGE_ERROR;
		if (!wl_ether_atoe(*argv, (struct ether_addr *)&pkteng.dest))
			return BCME_USAGE_ERROR;
		if (!*++argv)
			return BCME_USAGE_ERROR;
		if ((strcmp(*argv, "tx") == 0) || (strcmp(*argv, "txwithack") == 0) ||
			(strcmp(*argv, "tgrtx") == 0) || (strcmp(*argv, "frmtrgtx") == 0) ||
			(strcmp(*argv, "txnpca") == 0))  {
			if (strcmp(*argv, "tx") == 0)
				pkteng.flags = WL_PKTENG_PER_TX_START;
			else if (strcmp(*argv, "txnpca") == 0)
				pkteng.flags = WL_PKTENG_PER_TX_NPCA_START;
			else if (strcmp(*argv, "txwithack") == 0)
				pkteng.flags = WL_PKTENG_PER_TX_WITH_ACK_START;
			else if (strcmp(*argv, "tgrtx") == 0)
				pkteng.flags = WL_PKTENG_PER_TX_HETB_START;
			else
				pkteng.flags = WL_PKTENG_PER_TX_HETB_WITH_TRG_START;
			if (!*++argv)
				return BCME_USAGE_ERROR;
			if (strcmp(*argv, "async") == 0)
				pkteng.flags &= ~(WL_PKTENG_SYNCHRONOUS |
						WL_PKTENG_SYNCHRONOUS_UNBLK);
			else if (strcmp(*argv, "sync") == 0)
				pkteng.flags |= WL_PKTENG_SYNCHRONOUS;
			else if (!strncmp(*argv, "sync_unblk", strlen("sync_unblk"))) {
				pkteng.flags |= WL_PKTENG_SYNCHRONOUS_UNBLK;
			}
			else {
				/* neither optional parameter [async|sync|sync_unblk] */
				--argv;
			}
			if (!*++argv)
				return BCME_USAGE_ERROR;
			pkteng.delay = strtoul(*argv, NULL, 0);
			if (!*++argv)
				return BCME_USAGE_ERROR;
			pkteng.length = strtoul(*argv, NULL, 0);
			if (!*++argv)
				return BCME_USAGE_ERROR;
			pkteng.nframes = strtoul(*argv, NULL, 0);
			if (*++argv)
				if (!wl_ether_atoe(*argv, (struct ether_addr *)&pkteng.src))
					return BCME_USAGE_ERROR;
		}
		else if ((strcmp(*argv, "rx") == 0) || (strcmp(*argv, "rxwithack") == 0)) {
			if ((strcmp(*argv, "rx") == 0))
				pkteng.flags = WL_PKTENG_PER_RX_START;
			else
				pkteng.flags = WL_PKTENG_PER_RX_WITH_ACK_START;

			if (*++argv) {
				if (strcmp(*argv, "async") == 0)
					pkteng.flags &= ~WL_PKTENG_SYNCHRONOUS;
				else if (strcmp(*argv, "sync") == 0) {
					pkteng.flags |= WL_PKTENG_SYNCHRONOUS;
					/* sync mode requires number of frames and timeout */
					if (!*++argv)
						return BCME_USAGE_ERROR;
					pkteng.nframes = strtoul(*argv, NULL, 0);
					if (!*++argv)
						return BCME_USAGE_ERROR;
					pkteng.delay = strtoul(*argv, NULL, 0);
				}
			}
		}
		else
			return BCME_USAGE_ERROR;
	}
	else {
		printf("Invalid command name %s\n", cmd->name);
		return 0;
	}

	pkteng.flags = htod32(pkteng.flags);
	pkteng.delay = htod32(pkteng.delay);
	pkteng.nframes = htod32(pkteng.nframes);
	pkteng.length = htod32(pkteng.length);

	return (wlu_var_setbuf(wl, "pkteng", &pkteng, sizeof(pkteng)));
}

static int
wl_get_trig_info(void *wl, cmd_t *cmd, char **argv)
{
	uint8 argc;
	wl_trig_frame_info_v2_t *ptr;
	void *temp = NULL;
	bool betrig = FALSE;

	/* Get Functionality */
	for (argc = 0; argv[argc]; argc++);
	if (wlu_var_getbuf(wl, cmd->name, NULL, 0, &temp) < 0)
		return BCME_NOMEM;
	ptr = (wl_trig_frame_info_v2_t *)temp;
	printf("Interface Version: %d\n\n", ptr->version);
	if (ptr->version == TRIG_FRAME_INFO_VER2 &&
		ptr->trigger_spec == TRIGGER_FRAME_SPEC_11BE) {
		betrig = TRUE;
	}
	if (!betrig) {
		printf("11AX Trigger Frame Parsed Info\n\n");
	} else {
		printf("11BE Trigger Frame Parsed Info\n\n");
	}
	printf("Common Info:\n\n");
	printf("trigger_type: 0x%x\n", ptr->trigger_type);
	printf("Lsig length: 0x%x\n", ptr->lsig_len);
	printf("cascade_indication: 0x%x\n", ptr->cascade_indication);
	printf("cs_req: 0x%x\n", ptr->cs_req);
	printf("bw: 0x%x\n", ptr->bw);
	printf("cp_ltf_type: 0x%x\n", ptr->cp_ltf_type);
	if (!betrig) {
		printf("mu_mimo_ltf_mode: 0x%x\n", ptr->mu_mimo_ltf_mode);
	}
	printf("num_he_ltf_syms: 0x%x\n", ptr->num_he_ltf_syms);
	if (!betrig) {
		printf("stbc: 0x%x\n", ptr->stbc);
	}
	printf("ldpc_extra_symb: 0x%x\n", ptr->ldpc_extra_symb);
	printf("ap_tx_pwr: 0x%x\n", ptr->ap_tx_pwr);
	printf("afactor: 0x%x\n", ptr->afactor);
	printf("pe_disambiguity: 0x%x\n", ptr->pe_disambiguity);
	printf("spatial_resuse: 0x%x\n", ptr->spatial_resuse);
	printf("doppler: 0x%x\n", ptr->doppler);
	if (!betrig) {
		printf("he_siga_rsvd: 0x%x\n", ptr->he_siga_rsvd);
	} else {
		printf("HE/EHT P160: 0x%x\n", ptr->p160);
		printf("special user info flag: 0x%x\n", ptr->susrinfoflg);
		printf("eht_siga_rsvd: 0x%x\n", ptr->he_siga_rsvd);
	}
	printf("\nUser Info:\n\n");
	printf("aid12: 0x%x\n", ptr->aid12);
	printf("ru_alloc: 0x%x\n", ptr->ru_alloc);
	printf("coding_type: 0x%x\n", ptr->coding_type);
	printf("mcs: 0x%x\n", ptr->mcs);
	if (!betrig) {
		printf("dcm: 0x%x\n", ptr->dcm);
	} else {
		printf("ps160: 0x%x\n", ptr->ps160);
	}
	printf("ss_alloc: 0x%x\n", ptr->ss_alloc);
	printf("tgt_rssi: 0x%x\n", ptr->tgt_rssi);
	printf("usr_info_rsvd: 0x%x\n", ptr->usr_info_rsvd);

	if (betrig) {
		printf("\nSpecial User Info:\n\n");
		printf("bw ext: 0x%x\n", ptr->bwext);
		printf("eht_spatial_reuse: 0x%x 0x%x\n", ptr->eht_spatial_reuse1,
			ptr->eht_spatial_reuse2);
	}

	return BCME_OK;
}

static int
wl_pkteng_trig_fill(void *wl, cmd_t *cmd, char **argv)
{
	wl_pkteng_ru_fill_t pkteng_ru_fill;
	uint8 argc;
	uint8 max_cmdargs = 27;

	memset(&pkteng_ru_fill, 0, sizeof(pkteng_ru_fill));
	/* check for number of parameters ( 24 arguments + cmd name) */
	for (argc = 0; argv[argc]; argc++);
	if (argc != max_cmdargs)
		return BCME_USAGE_ERROR;
	/* fill the version and length fields */
	pkteng_ru_fill.version = WL_PKTENG_RU_FILL_VER_1;
	pkteng_ru_fill.length = sizeof(pkteng_ru_fill);
	pkteng_ru_fill.length = htod32(pkteng_ru_fill.length);
	/* default values */
	pkteng_ru_fill.bw = 0;
	pkteng_ru_fill.coding_val = 0;
	pkteng_ru_fill.cp_ltf_val = 0;
	pkteng_ru_fill.dcm = 0;
	pkteng_ru_fill.he_ltf_symb = 1;
	pkteng_ru_fill.stbc = 0;
	pkteng_ru_fill.mcs_val = 0;
	pkteng_ru_fill.mumimo_ltfmode = 0;
	pkteng_ru_fill.nss_val = 1;
	pkteng_ru_fill.num_bytes = 100;
	pkteng_ru_fill.pe_category = 2;
	pkteng_ru_fill.ru_alloc_val = 0;
	pkteng_ru_fill.tgt_rssi = 127;
	/* skip command name */
	argv++;
	if (strcmp(cmd->name, "load_trig_info") == 0) {
		while (*argv) {
			char *s = *argv;
			if (argv[1] == NULL)
				return BCME_USAGE_ERROR;
			if (!strcmp(s, "-b") || !strcmp(s, "--bandwidth")) {
				if (!strcmp(argv[1], "20"))
					pkteng_ru_fill.bw = 0;
				else if (!strcmp(argv[1], "40"))
					pkteng_ru_fill.bw = 1;
				else if (!strcmp(argv[1], "80"))
					pkteng_ru_fill.bw = 2;
				else if (!strcmp(argv[1], "160"))
					pkteng_ru_fill.bw = 3;
				else
					return BCME_USAGE_ERROR;
			}
			else if (!strcmp(s, "-u") || !strcmp(s, "--rualloc"))
				pkteng_ru_fill.ru_alloc_val = (uint8)strtoul(argv[1], NULL, 0);
			else if (!strcmp(s, "-e") || !strcmp(s, "--he"))
				pkteng_ru_fill.mcs_val = (uint8)strtoul(argv[1], NULL, 0);
			else if (!strcmp(s, "-s") || !strcmp(s, "--ss"))
				pkteng_ru_fill.nss_val = (uint8)strtoul(argv[1], NULL, 0);
			else if (!strcmp(s, "-len") || !strcmp(s, "--length")) {
				pkteng_ru_fill.num_bytes = strtoul(argv[1], NULL, 0);
				pkteng_ru_fill.num_bytes = htod32(pkteng_ru_fill.num_bytes);
			}
			else if (!strcmp(s, "-g") || !strcmp(s, "--cp_ltf"))
				pkteng_ru_fill.cp_ltf_val = (uint8)strtoul(argv[1], NULL, 0);
			else if (!strcmp(s, "-ls") || !strcmp(s, "--ltf_sym"))
				pkteng_ru_fill.he_ltf_symb = (uint8)strtoul(argv[1], NULL, 0);
			else if (!strcmp(s, "-st") || !strcmp(s, "--stbc"))
				pkteng_ru_fill.stbc = (uint8)strtoul(argv[1], NULL, 0);
			else if (!strcmp(s, "-l") || !strcmp(s, "--ldpc"))
				pkteng_ru_fill.coding_val = (uint8)strtoul(argv[1], NULL, 0);
			else if (!strcmp(s, "-p") || !strcmp(s, "--pe_category"))
				pkteng_ru_fill.pe_category = (uint8)strtoul(argv[1], NULL, 0);
			else if (!strcmp(s, "-dcm"))
				pkteng_ru_fill.dcm = (uint8)strtoul(argv[1], NULL, 0);
			else if (!strcmp(s, "-tgtrssi"))
				pkteng_ru_fill.tgt_rssi = (uint8)strtoul(argv[1], NULL, 0);
			else if (!strcmp(s, "-lfm"))
				pkteng_ru_fill.mumimo_ltfmode = (uint8)strtoul(argv[1], NULL, 0);
			else
				return BCME_USAGE_ERROR;
			argv += 2;
			}
	} else {
		printf("Invalid command name %s\n", cmd->name);
		return 0;
	}
	return (wlu_var_setbuf(wl, "pkteng_ru_fill", &pkteng_ru_fill, sizeof(pkteng_ru_fill)));
}

static int
wl_pkteng_cmd(void *wl, cmd_t *cmd, char **argv)
{
	int ret, i, argc;
	int tmp1, tmp2;
	char *retbuf, *splt, *endptr;
	char **tmp_argv;
	uint pkteng_cmd_param_size;
	wl_pkteng_cmd_params_t *pecfg_params;
	bool has_key;
	bool is_get;
	struct ether_addr ea;

	BCM_REFERENCE(cmd);
	BCM_REFERENCE(wl);

	retbuf = NULL;
	pecfg_params = NULL;
	ret = BCME_OK;
	pkteng_cmd_param_size = sizeof(wl_pkteng_cmd_params_t);

	argc = 0;
	tmp_argv = argv;
	while (*tmp_argv++) argc++;
	if (argc > 13) {
		fprintf(stderr, "Error: too many arguments argc: %d\n", argc);
		ret = BCME_BADARG;
		goto exit;
	}

	/* reset argc */
	argc = 0;

	if ((pecfg_params = CALLOC(pkteng_cmd_param_size)) == NULL) {
		fprintf(stderr, "Error allocating %d bytes for pkteng_cmd params\n",
		pkteng_cmd_param_size);
		ret = BCME_NOMEM;
		goto exit;
	}

	/* skip the command name itself */
	argv++;

	/* check if there is verbose setting */
	tmp_argv = argv;
	while (*tmp_argv) {
		if (!strncmp(*tmp_argv, "-v", strlen("-v"))) {
			pecfg_params->flags |= PKTENGCMD_FLAGS_VERBOSE;
			if (tmp_argv == argv) {
				/* eat -v */
				argv++;
			}
			break;
		}
		tmp_argv++;
	}

	/* no argument is given, treat it as get */
	if (*argv == NULL) {
		pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGKEY_GET;

	/* parse if giving -- settings */
	} else if (!strncmp(*argv, "-", strlen("-"))) {
		/* command is using - style */

		pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGKEY_GET;
		tmp_argv = argv - 1;
		has_key = FALSE;

		while (*++tmp_argv) {
			if (!strncmp(*tmp_argv, "--key", strlen("--key")) ||
				!strncmp(*tmp_argv, "-k", strlen("-k"))) {
				has_key = TRUE;
				if ((ret = wl_pkteng_cmd_get_key_val(pecfg_params,
					++tmp_argv, TRUE)) != BCME_OK) {
					goto exit;
				}
				break;
			}
		}

		if (has_key) {
			pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGKEY_CFG;
			pecfg_params->u.argkeyval.val[0] = -1;
			pecfg_params->u.argkeyval.val[1] = -1;
			while (*argv) {
				if (!strncmp(*argv, "--sta", strlen("--sta")) ||
					!strncmp(*argv, "-u", strlen("-u")) ||
					!strncmp(*argv, "-usr", strlen("-usr")) ||
					!strncmp(*argv, "-p1", strlen("-p1"))) {
					argv++;
					if (*argv) {
						pecfg_params->u.argkeyval.val[0] =
							strtol(*argv++, NULL, 0);
					}
				} else if (!strncmp(*argv, "--queue", strlen("--queue")) ||
					!strncmp(*argv, "-q", strlen("-q")) ||
					!strncmp(*argv, "-p2", strlen("-p2"))) {
					argv++;
					if (*argv) {
						pecfg_params->u.argkeyval.val[1] =
							strtol(*argv++, NULL, 0);
					}
				} else {
					argv++;
				}
			}
		} else {
			/* handle pkteng dump print command */
			if (!strncmp(*argv, "-p", strlen("-p"))) {
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGKEY_GET;
			/* handle stop pkteng command */
			} else if (!strncmp(*argv, "--stop", strlen("--stop")) ||
				!strncmp(*argv, "-e", strlen("-e"))) {
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_STOP;
			} else if (!strncmp(*argv, "--pause", strlen("--pause"))) {
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_PAUSE;
			/* handle start pkteng command */
			} else if (!strncmp(*argv, "--startdl", strlen("--startdl")) ||
				!strncmp(*argv, "--dl", strlen("--dl"))) {
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_START;
				pecfg_params->u.argint.argv[argc++] = WL_PKTENG_CMD_STRT_DL_CMD;
			} else if (!strncmp(*argv, "--startultx", strlen("--startultx")) ||
				!strncmp(*argv, "--ssr", strlen("--ssr"))) {
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_START;
				pecfg_params->u.argint.argv[argc++] = WL_PKTENG_CMD_STRT_ULTX_CMD;
			} else if (!strncmp(*argv, "--startul", strlen("--startul")) ||
				!strncmp(*argv, "--ul", strlen("--ul"))) {
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_START;
				pecfg_params->u.argint.argv[argc++] = WL_PKTENG_CMD_STRT_UL_CMD;
			} else if (!strncmp(*argv, "--start", strlen("--start")) ||
				!strncmp(*argv, "-s", strlen("-s"))) {
				/* the foramt is wl pkteng_cmd --start <dl/ul> [nframes] [ifs] */
				/* try to get the 2 optional params */
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_START;
			} else if (!strncmp(*argv, "--commit", strlen("--commit")) ||
				!strncmp(*argv, "-c", strlen("-c"))) {
			/* set list of stas (in order) */
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_COMMIT;
			} else if (!strncmp(*argv, "--list", strlen("--list")) ||
				!strncmp(*argv, "-l", strlen("-l"))) {
			/* set list of stas (in order) */
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_STALIST;
			} else if (!strncmp(*argv, "--delsta", strlen("--delsta"))) {
			/* set list of stas (in order) */
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_DELSTA;
			} else if (!strncmp(*argv, "--reset", strlen("--reset")) ||
				!strncmp(*argv, "--init", strlen("--init"))) {
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_RESET;
			} else if (!strncmp(*argv, "--sta1", strlen("--sta1")) ||
				!strncmp(*argv, "-u1", strlen("-u1")) ||
				!strncmp(*argv, "-usr1", strlen("-usr1"))) {
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_STACFG1;
			} else if (!strncmp(*argv, "--sta", strlen("--sta")) ||
				!strncmp(*argv, "-u", strlen("-u")) ||
				!strncmp(*argv, "-usr", strlen("-usr"))) {
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_STACFG;
			} else if (!strncmp(*argv, "--queue", strlen("--queue")) ||
				!strncmp(*argv, "-q", strlen("-q"))) {
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_TXQCFG;
			} else if (!strncmp(*argv, "--siga", strlen("--siga"))) {
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_SIGA;
			} else if (!strncmp(*argv, "--pctl", strlen("--ptctl"))) {
				pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_PCTL;
			} else {
				ret = BCME_BADARG;
				goto exit;
			}

			argv++;
		}

	/* parse if giving digit-style settings */
	} else {
		/* get opcode */
		pecfg_params->opcode = strtol(*argv, NULL, 0);
		if (pecfg_params->opcode == 0 && !bcm_isdigit(*argv[0])) {
			/* the case of <cmd> key, still need to parse this arg later */
		} else {
			argv++;
		}
	}

	is_get = FALSE;

	if (*argv && !strncmp(*argv, "-v", strlen("-v"))) {
		/* skip -v if it is the first */
		argv++;
	}

	switch (pecfg_params->opcode) {
	case PKTENGCMD_OPCODE_PUB_ARGKEY_GET:
		pecfg_params->u.argkeyval.val[0] = -1;
		pecfg_params->u.argkeyval.val[1] = -1;
		is_get = TRUE;
		ret = wl_pkteng_cmd_get_key_val(pecfg_params, argv, FALSE);
		break;
	case PKTENGCMD_OPCODE_PUB_ARGKEY_GNRAL:
		pecfg_params->u.argkeyval.val[0] = -1;
		pecfg_params->u.argkeyval.val[1] = -1;
		if (*argv) {
			pecfg_params->u.argkeyval.val[0] = strtol(*argv++, NULL, 0);
			if (*argv) {
				pecfg_params->u.argkeyval.val[0] = strtol(*argv++, NULL, 0);
				ret = wl_pkteng_cmd_get_key_val(pecfg_params, argv, TRUE);
			}
		}
		/* fall through */
	case PKTENGCMD_OPCODE_PUB_ARGKEY_CFG:
		if (pecfg_params->u.argkeyval.valstr_len == 0) {
			is_get = TRUE;
		}
		break;

	case PKTENGCMD_OPCODE_PUB_ARGINT_DELSTA:
		/* fall through */
	case PKTENGCMD_OPCODE_PUB_ARGINT_STALIST:
		/* format is 1,3,5 or 1,3,6-7 */
		if (*argv == NULL) {
			is_get = TRUE;
			break;
		}
		splt = strtok(*argv, ",");
		while (splt != NULL) {
			tmp1 = strtoul(splt, &endptr, 0);
			if ((endptr != NULL) && (*endptr == '-')) {
				endptr++;
				tmp2 = strtoul(endptr, NULL, 0);
			} else {
				tmp2 = tmp1;
			}
			for (i = tmp1; i <= tmp2 && argc < WL_PKTENG_CMD_MAX_ARGS; i++) {
				pecfg_params->u.argint.argv[argc++] = i;
			}
			splt = strtok(NULL, ",");
		}
		pecfg_params->u.argint.argc = argc;

		break;

	case PKTENGCMD_OPCODE_PUB_ARGBUF_GET:
		is_get = TRUE;
		/* fall through */
	case PKTENGCMD_OPCODE_PUB_ARGBUF_SET:
		if (*argv == NULL) {
			ret = BCME_BADARG;
			break;
		}
		if (strlen(*argv) > WL_PKTENG_CMD_MAX_BUF) {
			ret = BCME_BADARG;
		} else {
			pecfg_params->u.argbuffer.sz = strlen(*argv);
			memcpy(pecfg_params->u.argbuffer.buf, *argv, pecfg_params->u.argbuffer.sz);
			ret = wlu_iovar_set(wl, cmd->name, pecfg_params, pkteng_cmd_param_size);
		}
		break;

	case PKTENGCMD_OPCODE_PUB_ARGINT_STACFG:
		if (*argv == NULL) {
			ret = BCME_BADARG;
			break;
		}
		pecfg_params->u.argint.argv[argc++] = strtol(*argv++, NULL, 0);
		if (*argv == NULL) {
			break;
		}

		/* the second param must be ethernet addr */
		if (!strncmp(*argv, "-1", strlen("-1"))) {
			pecfg_params->u.argint.argv[argc++] = -1;
			pecfg_params->u.argint.argv[argc++] = -1;
		} else if (!strncmp(*argv, "-q", strlen("-q"))) {
			/* special treatment for -u <uid> -q <id> case */
			argv++;
			if (*argv == NULL) {
				ret = BCME_BADARG;
				break;
			}
			pecfg_params->opcode = PKTENGCMD_OPCODE_PUB_ARGINT_TXQCFG;
			pecfg_params->u.argint.argv[argc++] = strtol(*argv, NULL, 0);
		} else {
			if (!wl_ether_atoe(*argv, &ea)) {
				ret = BCME_USAGE_ERROR;
				break;
			}
			pecfg_params->u.argint.argv[argc++] = ea.octet[0] |
			(ea.octet[1] << 8) | (ea.octet[2] << 16) | (ea.octet[3] << 24);
			pecfg_params->u.argint.argv[argc++] = ea.octet[4] | (ea.octet[5] << 8);
		}
		argv++;
		/* fall through */
	case PKTENGCMD_OPCODE_PUB_ARGINT_TXQCFG:
	case PKTENGCMD_OPCODE_PUB_ARGINT_SIGA:
	case PKTENGCMD_OPCODE_PUB_ARGINT_PCTL:
	case PKTENGCMD_OPCODE_PUB_ARGINT_RESET:
	case PKTENGCMD_OPCODE_PUB_ARGINT_START:
	case PKTENGCMD_OPCODE_PUB_ARGINT_STOP:
	case PKTENGCMD_OPCODE_PUB_ARGINT_PAUSE:
	case PKTENGCMD_OPCODE_PUB_ARGINT_COMMIT:
	default:
		while (*argv != NULL && argc < WL_PKTENG_CMD_MAX_ARGS) {
			if (!strncmp(*argv, "-v", strlen("-v"))) {
				/* skip -v option if any */
				argv++;
				continue;
			}
			pecfg_params->u.argint.argv[argc++] = strtol(*argv++, NULL, 0);
		}
		pecfg_params->u.argint.argc = argc;

	}

	if (pecfg_params->opcode > PKTENGCMD_OPCODE_PUB_END && pecfg_params->opcode >= 100) {
		is_get = (pecfg_params->opcode % 2 == 0); /* even is get cmd */
	}

	if (ret != BCME_OK) {
		goto exit;
	}

	if ((pecfg_params->flags & PKTENGCMD_FLAGS_VERBOSE) != 0) {
		if (pecfg_params->opcode == PKTENGCMD_OPCODE_PUB_ARGKEY_CFG ||
			pecfg_params->opcode == PKTENGCMD_OPCODE_PUB_ARGKEY_GNRAL ||
			pecfg_params->opcode == PKTENGCMD_OPCODE_PUB_ARGKEY_GET) {
			fprintf(stdout, "opcode %d flags %x is_get %d val1 %d val2 %d keylen %d "
				"vallen %d keystr \"%s\" valstr \"%s\"\n",
				pecfg_params->opcode,
				pecfg_params->flags,
				is_get,
				pecfg_params->u.argkeyval.val[0],
				pecfg_params->u.argkeyval.val[1],
				pecfg_params->u.argkeyval.keystr_len,
				pecfg_params->u.argkeyval.valstr_len,
				pecfg_params->u.argkeyval.keystr,
				pecfg_params->u.argkeyval.valstr);
		} else if (pecfg_params->opcode == PKTENGCMD_OPCODE_PUB_ARGBUF_GET ||
			pecfg_params->opcode == PKTENGCMD_OPCODE_PUB_ARGBUF_SET) {
			fprintf(stdout, "opcode %d flags %x is_get %d string %s ",
				pecfg_params->opcode,
				pecfg_params->flags,
				is_get,
				pecfg_params->u.argbuffer.buf);
		} else {
			fprintf(stdout, "opcode %d flags %x argc %d isget %d ",
				pecfg_params->opcode,
				pecfg_params->flags,
				pecfg_params->u.argint.argc, is_get);
			for (i = 0; i < pecfg_params->u.argint.argc; i++) {
				fprintf(stdout, "argv[%d] %d(0x%x) ",
					i, pecfg_params->u.argint.argv[i],
					pecfg_params->u.argint.argv[i]);
			}
		}
	}
	if (is_get) {
	/* Handle the get case */
		if ((retbuf = CALLOC(WL_DUMP_BUF_LEN)) == NULL) {
			fprintf(stderr, "Error allocating return buffer for MAC sample capture\n");
			ret = BCME_NOMEM;
			goto exit;
		}
		ret = wlu_iovar_getbuf(wl, cmd->name, pecfg_params,
			pkteng_cmd_param_size, retbuf, WL_DUMP_BUF_LEN);
		if (ret < 0) {
			goto exit;
		}
		fputs(retbuf, stdout);
	} else {
	/* Handle the set case */
		ret = wlu_iovar_set(wl, cmd->name, pecfg_params, pkteng_cmd_param_size);
	}

exit:
	if (pecfg_params)
		free(pecfg_params);

	if (retbuf)
		free(retbuf);
	return ret;
}

static int
wl_pkteng_cmd_get_key_val(wl_pkteng_cmd_params_t *pecfg_params, char **argv, bool must_have_key)
{
	int str_len;
	if (*argv == NULL) {
		pecfg_params->u.argkeyval.keystr_len = 0;
		if (must_have_key) {
			return BCME_USAGE_ERROR;
		} else {
			pecfg_params->u.argkeyval.keystr[0] = '\0';
			return BCME_OK;
		}
	}
	if ((str_len = strlen(*argv)) >= WL_PKTENG_CMD_KEYSTR_MAXLEN)
	{
		return BCME_BADARG;
	}
	pecfg_params->u.argkeyval.keystr_len = str_len;
	strncpy(pecfg_params->u.argkeyval.keystr, *argv, str_len);
	argv++;
	if (*argv == NULL) {
		pecfg_params->u.argkeyval.valstr_len = 0;
		pecfg_params->u.argkeyval.valstr[0] = '\0';
	} else if (**argv == '-') {
		pecfg_params->u.argkeyval.valstr_len = 0;
		pecfg_params->u.argkeyval.valstr[0] = '\0';
	} else {
		if ((str_len = strlen(*argv)) >= WL_PKTENG_CMD_VALSTR_MAXLEN) {
			return BCME_BADARG;
		}
		pecfg_params->u.argkeyval.valstr_len = str_len;
		strncpy(pecfg_params->u.argkeyval.valstr, *argv, str_len);
	}

	return BCME_OK;
}

static uint32
wl_rxiq_prepare(char **argv, uint32 phyrev, wl_iqest_params_t *params, uint8 *resolution)
{
	miniopt_t to;
	const char* fn_name = "wl_rxiqest_prepare";
	int err = BCME_OK, argc, opt_err;
	uint8 lpf_hpc = 1;
	uint8 dig_lpf = 1;
	uint8 gain_correct = 0;
	uint8 extra_gain_3dBsteps = 0;
	uint8 force_gain_type = 0;
	uint8 antenna = 3;
	uint8 adcref = 0;

	*resolution = 0;

	// set lpf_hpc for wifi8 chips
	if (phyrev >= 139)
		lpf_hpc = 0;

	/* arg count */
	for (argc = 0; argv[argc]; argc++);

	/* DEFAULT:
	 * gain_correct = 0 (disable gain correction),
	 * lpf_hpc = 1 (sets lpf hpc to lowest value),
	 * dig_lpf = 1; (sets to ltrn_lpf mode)
	 * resolution = 0 (coarse),
	 * samples = 1024 (2^10) and antenna = 3
	 * force_gain_type = 0 (init gain mode)
	 */
	params->rxiq = (extra_gain_3dBsteps << 28) | (gain_correct << 24) | (dig_lpf << 22)
	        | (lpf_hpc << 20) | (*resolution << 16) | (10 << 8) | (force_gain_type << 4)
	        | antenna;

	params->niter = 1;
	params->delay = PHY_RXIQEST_AVERAGING_DELAY;

	if (argc == 0)
		return 0;

	miniopt_init(&to, fn_name, NULL, FALSE);
	while ((opt_err = miniopt(&to, argv)) != -1) {
		if (opt_err == 1) {
			err = BCME_USAGE_ERROR;
			goto exit;
		}
		argv += to.consumed;

		if (to.opt == 'g') {
			if (!to.good_int) {
				fprintf(stderr,
					"%s: could not parse \"%s\" as an int"
					" for gain-correction (0, 1, 2, 3, 4, 7, 8)\n",
					fn_name, to.valstr);

				err = BCME_BADARG;
				goto exit;
			}
			if ((to.val < 0) || (to.val > 8)) {
				fprintf(stderr, "%s: invalid gain-correction select %d"
					" (0,1,2,3,4,7,8)\n", fn_name, to.val);
				err = BCME_BADARG;
				goto exit;
			}
			gain_correct = to.val & 0xf;
			params->rxiq = ((gain_correct << 24) | (params->rxiq & 0xf0ffffff));
		}
		if (to.opt == 'f') {
			if (!to.good_int) {
				fprintf(stderr,
					"%s: could not parse \"%s\" as an int"
					" for lpf-hpc override select (0, 1)\n",
					fn_name, to.valstr);
				err = BCME_BADARG;
				goto exit;
			}
			if ((to.val < 0) || (to.val > 1)) {
				fprintf(stderr, "%s: invalid lpf-hpc override select %d"
					" (0,1)\n", fn_name, to.val);
				err = BCME_BADARG;
				goto exit;
			}
			lpf_hpc = to.val & 0x3;
			params->rxiq = ((lpf_hpc << 20) | (params->rxiq & 0xffcfffff));
		}
		if (to.opt == 'w') {
			if (!to.good_int) {
				fprintf(stderr,
					"%s: could not parse \"%s\" as an int"
					" for dig-lpf override select (0, 1 or 2)\n",
					fn_name, to.valstr);
				err = BCME_BADARG;
				goto exit;
			}
			if ((to.val < 0) || (to.val > 2)) {
				fprintf(stderr, "%s: invalid dig-lpf override select %d"
					" (0,1,2)\n", fn_name, to.val);
				err = BCME_BADARG;
				goto exit;
			}
			dig_lpf = to.val & 0x3;
			params->rxiq = ((dig_lpf << 22) | (params->rxiq & 0xff3fffff));
		}
		if (to.opt == 'r') {
			if (!to.good_int) {
				fprintf(stderr,
					"%s: could not parse \"%s\" as an int"
					" for resolution (0, 1)\n", fn_name, to.valstr);
				err = BCME_BADARG;
				goto exit;
			}
			if ((to.val < 0) || (to.val > 1)) {
				fprintf(stderr, "%s: invalid resolution select %d"
					" (0,1)\n", fn_name, to.val);
				err = BCME_BADARG;
				goto exit;
			}
			*resolution = to.val & 0x1;
			params->rxiq = ((*resolution << 16) | (params->rxiq & 0xfffeffff));
		}
		if (to.opt == 'q') {
			if (!to.good_int) {
				fprintf(stderr,
					"%s: could not parse \"%s\" as an int"
					" for adc_referred (0, 1)\n", fn_name, to.valstr);
				err = BCME_BADARG;
				goto exit;
			}
			if ((to.val < 0) || (to.val > 1)) {
				fprintf(stderr, "%s: invalid adc_referred select %d"
					" (0,1)\n", fn_name, to.val);
				err = BCME_BADARG;
				goto exit;
			}
			adcref = to.val & 0x1;
			params->rxiq = ((adcref << 17) | (params->rxiq & 0xfffdffff));
		}
		if (to.opt == 's') {
			if (!to.good_int) {
				fprintf(stderr,
					"%s: could not parse \"%s\" as an int for"
					" the sample count\n", fn_name, to.valstr);
				err = BCME_BADARG;
				goto exit;
			}
			if (to.val < 0 || to.val > 16) {
				fprintf(stderr, "%s: sample count too large %d"
					"(10 <= x <= 16)\n", fn_name, to.val);
				err = BCME_BADARG;
				goto exit;
			}
			params->rxiq = (((to.val & 0xff) << 8) | (params->rxiq & 0xffff00ff));
		}
		if (to.opt == 'a') {
			if (!to.good_int) {
				fprintf(stderr,
					"%s: could not parse \"%s\" as an int"
					" for antenna (0, 1, 3)\n", fn_name, to.valstr);
				err = BCME_BADARG;
				goto exit;
			}
			if ((to.val < 0) || (to.val > 3)) {
				fprintf(stderr, "%s: invalid antenna select %d\n",
					fn_name, to.val);
				err = BCME_BADARG;
				goto exit;
			}
			params->rxiq = ((params->rxiq & 0xfffffff0) | (to.val & 0xf));
		}
		if (to.opt == 'e') {
			if (!to.good_int) {
				fprintf(stderr,
					"%s: could not parse \"%s\" as an int"
					" for extra INITgain\n", fn_name, to.valstr);
				err = BCME_BADARG;
				goto exit;
			}
			if ((to.val < 0) || (to.val > 24) || (to.val % 3 != 0)) {
				fprintf(stderr,
					"%s: Valid extra INITgain = {0, 3, .., 21, 24}\n",
					fn_name);
				err = BCME_BADARG;
				goto exit;
			}
			params->rxiq = ((((to.val/3) & 0xf) << 28) | (params->rxiq & 0x0fffffff));
		}
		if (to.opt == 'i') {
			if (!to.good_int) {
				fprintf(stderr,
					"%s: could not parse \"%s\" as an int"
					" for init or clipLO mode\n", fn_name, to.valstr);
				err = BCME_BADARG;
				goto exit;
			}
			if ((to.val != 0) && (to.val != 1) &&
					(to.val != 2) && (to.val != 3) && (to.val != 4)) {
				fprintf(stderr,
					"%s: Valid options - 0(default gain), 1(fixed high gain)"
					"or 4(fixed low gain).\n",
						fn_name);
				err = BCME_BADARG;
				goto exit;
			}
			params->rxiq = ((params->rxiq & 0xffffff0f) | ((to.val << 4) & 0xf0));
		}
	}

	if (adcref) {
		*resolution = 0;
		params->rxiq &= 0xfffeffff;
	}

	params->rxiq = htod32(params->rxiq);
exit:
	return err;
}

static void
wl_rxiq_print_4365(uint16 *iqest_core, uint8 resolution)
{
	if (resolution == 1) {
		/* fine resolution power reporting (0.25dB resolution) */
		uint8 core;
		int16 tmp;
		/* Four chains: */
		for (core = 0; core < WL_STA_ANT_MAX; core ++) {
			tmp = iqest_core[core];
			if (tmp < 0) {
				tmp = -1*tmp;
				printf("-%d.%ddBm ", (tmp >> 2), (tmp & 0x3)*25);
			} else if (tmp > 0) {
				printf("%d.%ddBm ", (tmp >> 2), (tmp & 0x3)*25);
			}
		}
		printf("\n");
	} else {
		/* fine resolution power reporting (0.25dB resolution) */
		uint8 core;
		int16 tmp;
		/* Four chains: */
		for (core = 0; core < WL_STA_ANT_MAX; core ++) {
			tmp = (int8)(iqest_core[core]);
			if (tmp != 0)
				printf("%ddBm ", tmp);
		}
		printf("\n");
	}
}

static void
wl_rxiq_print(uint32 rxiq, uint8 resolution)
{
	if (resolution == 1) {
		/* fine resolution power reporting (0.25dB resolution) */
		uint8 core;
		int16 tmp;
		if (rxiq >> 20) {
			/* Three chains: */
			for (core = 0; core < 3; core ++) {
				tmp = (rxiq >> (10*core)) & 0x3ff;
				tmp = ((int16)(tmp << 6)) >> 6; /* sign extension */
				if (tmp < 0) {
					tmp = -1*tmp;
					printf("-%d.%ddBm ", (tmp >> 2), (tmp & 0x3)*25);
				} else {
					printf("%d.%ddBm ", (tmp >> 2), (tmp & 0x3)*25);
				}
			}
			printf("\n");
		} else if (rxiq >> 10) {
			/* 2 chains */
			for (core = 0; core < 2; core ++) {
				tmp = (rxiq >> (10*core)) & 0x3ff;
				tmp = ((int16)(tmp << 6)) >> 6; /* sign extension */
				if (tmp < 0) {
					tmp = -1*tmp;
					printf("-%d.%ddBm ", (tmp >> 2), (tmp & 0x3)*25);
				} else {
					printf("%d.%ddBm ", (tmp >> 2), (tmp & 0x3)*25);
				}
			}
			printf("\n");
		} else {
			/* 1 chain */
			tmp = rxiq & 0x3ff;
			tmp = ((int16)(tmp << 6)) >> 6; /* sign extension */
			if (tmp < 0) {
				tmp = -1*tmp;
				printf("-%d.%ddBm ", (tmp >> 2), (tmp & 0x3)*25);
			} else {
				printf("%d.%ddBm ", (tmp >> 2), (tmp & 0x3)*25);
			}
			printf("\n");
		}

	} else {
		if (rxiq >> 24)
			printf("%ddBm %ddBm %ddBm %ddBm\n", (int8)(rxiq & 0xff),
				(int8)((rxiq >> 8) & 0xff), (int8)((rxiq >> 16) & 0xff),
				(int8)((rxiq >> 24) & 0xff));
		else if (rxiq >> 16)
			printf("%ddBm %ddBm %ddBm\n", (int8)(rxiq & 0xff),
				(int8)((rxiq >> 8) & 0xff), (int8)((rxiq >> 16) & 0xff));
		else if (rxiq >> 8)
			printf("%ddBm %ddBm\n", (int8)(rxiq & 0xff), (int8)((rxiq >> 8) & 0xff));
		else
			printf("%ddBm\n", (int8)(rxiq & 0xff));
	}
}

#define IFERR(x) do { err = (x); if (err) return err; } while (0)
static int
wl_rxiq(void *wl, cmd_t *cmd, char **argv)
{
	wl_iqest_params_t params;
	uint8 resolution;
	int err;
	uint16 iqest_core[WL_STA_ANT_MAX];
	wlc_rev_info_t revinfo;
	uint32 phyrev;

	memset(&params, 0, sizeof(params));
	memset(&revinfo, 0, sizeof(revinfo));
	memset(&iqest_core, 0, sizeof(iqest_core));
	IFERR(wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo)));

	phyrev = dtoh32(revinfo.phyrev);
	IFERR(wl_rxiq_prepare(argv, phyrev, &params, &resolution));

	IFERR(wlu_var_setbuf(wl, cmd->name, &params, sizeof(params)));
	IFERR(wlu_iovar_get(wl, cmd->name, iqest_core, WL_STA_ANT_MAX*sizeof(int16)));
	wl_rxiq_print_4365(iqest_core, resolution);
	return BCME_OK;
}

#define SWEEP_ERROR "phy_rxiqest_sweep Error: "
static int
wl_rxiq_sweep(void *wl, cmd_t *cmd, char **argv)
{
	miniopt_t to;
	int err, params_size, buf_size, i, offset;
	uint8 nchannels, resolution, all;
	char *ptr, *channels = NULL;
	wl_iqest_sweep_params_t *sweep_params;
	wl_iqest_result_t *result;
	wlc_rev_info_t revinfo;
	uint32 phyrev;

	memset(&revinfo, 0, sizeof(revinfo));
	IFERR(wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo)));

	if (BCM6715_CHIP(dtoh32(revinfo.chipnum)) ||
		BCM6726_CHIP(dtoh32(revinfo.chipnum)) ||
		BCM6711_CHIP(dtoh32(revinfo.chipnum)) ||
		EMBEDDED_2x2AX_CORE(dtoh32(revinfo.chipnum)) ||
		EMBEDDED_11BE_CORE(dtoh32(revinfo.chipnum)))
		return BCME_UNSUPPORTED;

	offset = strlen(cmd->name) + 1;
	sweep_params = (wl_iqest_sweep_params_t *)(buf + offset);
	phyrev = dtoh32(revinfo.phyrev);
	if ((err = wl_rxiq_prepare(argv, phyrev, &sweep_params->params, &resolution)))
		return err;
	miniopt_init(&to, "wl_rxiq_sweep", NULL, FALSE);
	while ((err = miniopt(&to, argv)) != -1) {
		if (err == 1) {
			err = BCME_USAGE_ERROR;
			fprintf(stderr, SWEEP_ERROR "Option parse error\n");
			goto Exit;
		}

		argv += to.consumed;

		if (to.opt == 'c') {
			if (channels) {
				err = BCME_BADARG;
				fprintf(stderr, SWEEP_ERROR "Duplicate channel parameters\n");
				goto Exit;
			}
			channels = strdup(to.valstr);
			if (!channels) {
				fprintf(stderr, SWEEP_ERROR "Unable to allocate %d bytes for "
					"wl_rxiq_sweep\n", (int)strlen(to.valstr));
				return BCME_NOMEM;
			}
		}
	}

	if (!channels) {
		err = BCME_BADCHAN;
		fprintf(stderr, SWEEP_ERROR "Missing channel parameters\n");
		goto Exit;
	}

	for (nchannels = 0, all = 0, ptr = channels; ptr; ptr = strchr(ptr + 1, ','), ++nchannels) {
		char *channel = *ptr == ',' ? ptr + 1 : ptr;

		if (!strnicmp(channel, "all", 3)) {
			if (channel == ptr && !channel[3]) {
				nchannels = 1;
				all = 1;
				break;
			}
			fprintf(stderr, SWEEP_ERROR "Channel argument should be either all or a "
				"comma separated list of channels\n");
			err = BCME_BADCHAN;
			goto Exit;
		}
	}

	if (nchannels > WL_NUMCHANNELS) {
		fprintf(stderr, SWEEP_ERROR "Maximum of %d channels allowed\n", WL_NUMCHANNELS);
		err = BCME_BADCHAN;
		goto Exit;
	}

	params_size = sizeof(*sweep_params) + (nchannels - 1) * sizeof(uint8);
	buf_size = sizeof(*result) + ((all ? WL_NUMCHANNELS : nchannels) - 1)
		* sizeof(wl_iqest_value_t);
	if (buf_size < params_size + offset)
		buf_size = params_size + offset;
	if (buf_size > WLC_IOCTL_MEDLEN) {
		fprintf(stderr, SWEEP_ERROR "Internal error - buffer is not big enough\n");
		err = BCME_BUFTOOSHORT;
		goto Exit;
	}
	offset += params_size;
	if (all) {
		sweep_params->nchannels = 1;
		sweep_params->channel[0] = 0;
		if (sweep_params->params.niter > WL_ITER_LIMIT_MANY_CHAN) {
			fprintf(stderr, SWEEP_ERROR "Maximum %d averaging iterations allowed if "
				"number of channel is greater than %d\n", WL_ITER_LIMIT_MANY_CHAN,
				WL_NUMCHANNELS_MANY_CHAN);
			err = BCME_BADARG;
			goto Exit;
		}
	}
	else {
		sweep_params->nchannels = 0;
		for (i = 0, ptr = strtok(channels, ","); ptr; ++i, ptr = strtok(NULL, ",")) {
			int j;
			char *endptr = NULL;
			int channel = (int)strtoul(ptr, &endptr, 0);

			if (*endptr || channel < 1 || channel > 173) {
				fprintf(stderr, SWEEP_ERROR "wrong channel value %s\n", ptr);
				err = BCME_BADARG;
				goto Exit;
			}
			for (j = 0; j < sweep_params->nchannels; ++j) {
				if (channel == sweep_params->channel[j]) {
					err = BCME_BADCHAN;
					fprintf(stderr, SWEEP_ERROR "Duplicate channel "
						"parameters\n");
					goto Exit;
				}
			}
			sweep_params->channel[sweep_params->nchannels++] = (uint8)channel;
		}
	}

	if (sweep_params->nchannels > WL_NUMCHANNELS_MANY_CHAN && sweep_params->params.niter
		> WL_ITER_LIMIT_MANY_CHAN) {
		fprintf(stderr, SWEEP_ERROR "Maximum %d averaging iterations allowed if number"
			" of channel is greater than %d\n", WL_ITER_LIMIT_MANY_CHAN,
			WL_NUMCHANNELS_MANY_CHAN);
		err = BCME_BADARG;
		goto Exit;
	}

	if ((err = wlu_iovar_getbuf(wl, cmd->name, sweep_params, params_size, buf, buf_size)) < 0)
		goto Exit;

	result = (wl_iqest_result_t *)buf;
	for (i = 0; i < result->nvalues; ++i) {
		printf("Channel: %u\t", result->value[i].channel);
		wl_rxiq_print(dtoh32(result->value[i].rxiq), resolution);
	}
Exit:
	if (channels)
		free(channels);
	return err;
}

#if defined(BCMDBG)
static int
wl_phy_debug_cmd(void *wl, cmd_t *cmd, char **argv)
{
	int err;
	int val;
	char *val_name;

	UNUSED_PARAMETER(cmd);

	/* command name */
	val_name = *argv++;
	val = (*argv == NULL) ? 0 : atoi(*argv);

	if ((err = wlu_iovar_setint(wl, val_name, (int)val)) < 0)
		printf("PHY DEBUG COMMAND error %d\n", err);

	return err;

}
#endif

static int
wlu_afeoverride(void *wl, cmd_t *cmd, char **argv)
{
	char var[256] = {0};
	uint32 int_val;
	bool get = TRUE;
	void *ptr = NULL;
	char *endptr;

	if (argv[1]) {
		uint32 get_val;
		get = FALSE;
		int_val = htod32(strtoul(argv[1], &endptr, 0));
		if (wlu_var_getbuf(wl, cmd->name, var, sizeof(var), &ptr) < 0)
			return -1;
		get_val = *(int *)ptr;
		get_val &= ~1;
		if (int_val)
			int_val = get_val | 1;
		else
			int_val = get_val;
		memcpy(var, (char *)&int_val, sizeof(int_val));
	}
	if (get) {
		if (wlu_var_getbuf(wl, cmd->name, var, sizeof(var), &ptr) < 0)
			return -1;
		printf("0x%x\n", dtoh32(*(int *)ptr));
	}
	else
		wlu_var_setbuf(wl, cmd->name, &var, sizeof(var));
	return 0;
}

/*
 *  RADAR detection parameter control
 */
static int
wl_radar_args(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	wl_radar_args_t ra;

	/* Skip the command name */
	argv++;

	memset(&ra, 0, sizeof(ra));
	if (*argv == NULL) {
		/* Get */

		if ((ret = wlu_iovar_get(wl, cmd->name, &ra, sizeof(ra))) < 0)
			return ret;

		if (ra.version != WL_RADAR_ARGS_VERSION) {
			printf("\tIncorrect version of RADAR_ARGS struct: expected %d; got %d\n",
			       WL_RADAR_ARGS_VERSION, ra.version);
			return -1;
		}
		printf("version %d npulses %d ncontig %d min_pw %d max_pw %d thresh0 0x%x "
		       "thresh1 0x%x\n",
		       ra.version, ra.npulses, ra.ncontig, ra.min_pw,
		       ra.max_pw, ra.thresh0, ra.thresh1);
		printf("blank 0x%x fmdemodcfg 0x%x npulses_lp %d min_pw_lp %d "
		       "max_pw_lp %d\n",
		       ra.blank, ra.fmdemodcfg, ra.npulses_lp, ra.min_pw_lp,
		       ra.max_pw_lp);
		printf("min_fm_lp %d max_span_lp %d min_deltat %d max_deltat %d\n",
		       ra.min_fm_lp, ra.max_span_lp, ra.min_deltat, ra.max_deltat);

		printf("autocorr 0x%x st_level_time 0x%x  t2_min %d fra_pulse_err %d\n",
		       ra.autocorr, ra.st_level_time, ra.t2_min, ra.fra_pulse_err);
		printf("npulses_fra %d npulses_stg2 %d npulses_stg3 %d percal_mask 0x%x quant %d\n",
			ra.npulses_fra, ra.npulses_stg2, ra.npulses_stg3, ra.percal_mask,
			ra.quant);
		printf("min_burst_intv_lp %d max_burst_intv_lp %d nskip_rst_lp %d max_pw_tol %d "
				"feature_mask 0x%x\n",
				ra.min_burst_intv_lp, ra.max_burst_intv_lp, ra.nskip_rst_lp,
				ra.max_pw_tol, ra.feature_mask);
		printf("thresh0_sc 0x%x thresh1_sc 0x%x\n",
				ra.thresh0_sc, ra.thresh1_sc);

		/* this part prints only param values */
		printf("%d %d %d %d %d 0x%x "
		       "0x%x",
		       ra.version, ra.npulses, ra.ncontig, ra.min_pw,
		       ra.max_pw, ra.thresh0, ra.thresh1);
		printf(" 0x%x 0x%x %d %d "
		       "%d",
		       ra.blank, ra.fmdemodcfg, ra.npulses_lp, ra.min_pw_lp,
		       ra.max_pw_lp);
		printf(" %d %d %d %d",
		       ra.min_fm_lp, ra.max_span_lp, ra.min_deltat, ra.max_deltat);

		printf(" 0x%x 0x%x %d %d",
		       ra.autocorr, ra.st_level_time, ra.t2_min, ra.fra_pulse_err);
		printf(" %d %d %d 0x%x %d",
			ra.npulses_fra, ra.npulses_stg2, ra.npulses_stg3, ra.percal_mask,
			ra.quant);
		printf(" %d %d %d %d "
				"0x%x  0x%x 0x%x\n",
				ra.min_burst_intv_lp, ra.max_burst_intv_lp, ra.nskip_rst_lp,
				ra.max_pw_tol, ra.feature_mask, ra.thresh0_sc, ra.thresh1_sc);

	} else {
		/* Set */
		char *endptr = NULL;
		int val_count = 32;
		long vals[32];
		long *pval;
		int i;

		for (i = 0; i < val_count; i++, argv++) {
			/* verify that there is another arg */
			if (*argv == NULL)
				return BCME_USAGE_ERROR;

			vals[i] = strtol(*argv, &endptr, 0);

			/* make sure all the value string was parsed by strtol */
			if (*endptr != '\0')
				return BCME_USAGE_ERROR;
		}

		pval = vals;

		ra.version       = *pval++;
		ra.npulses       = *pval++;
		ra.ncontig       = *pval++;
		ra.min_pw        = *pval++;
		ra.max_pw        = *pval++;
		ra.thresh0       = (uint16)*pval++;
		ra.thresh1       = (uint16)*pval++;
		ra.blank         = (uint16)*pval++;
		ra.fmdemodcfg    = (uint16)*pval++;
		ra.npulses_lp    = *pval++;
		ra.min_pw_lp     = *pval++;
		ra.max_pw_lp     = *pval++;
		ra.min_fm_lp     = *pval++;
		ra.max_span_lp   = *pval++;
		ra.min_deltat    = *pval++;
		ra.max_deltat    = *pval++;
		ra.autocorr      = (uint16)*pval++;
		ra.st_level_time = (uint16)*pval++;
		ra.t2_min        = (uint16)*pval++;
		ra.fra_pulse_err = (uint32)*pval++;
		ra.npulses_fra   = (int)*pval++;
		ra.npulses_stg2  = (int)*pval++;
		ra.npulses_stg3  = (int)*pval++;
		ra.percal_mask   = (int)*pval++;
		ra.quant         = (int)*pval++;
		ra.min_burst_intv_lp = (uint32)*pval++;
		ra.max_burst_intv_lp = (uint32)*pval++;
		ra.nskip_rst_lp  = (int)*pval++;
		ra.max_pw_tol    = (int)*pval++;
		ra.feature_mask  = (uint16)*pval++;
		ra.thresh0_sc    = (uint16)*pval++;
		ra.thresh1_sc    = (uint16)*pval++;

		return wlu_var_setbuf(wl, cmd->name, &ra, sizeof(wl_radar_args_t));
	}
	return ret;
}

static int
wl_radar_thrs(void *wl, cmd_t *cmd, char **argv)
{
	int ret = -1;
	wl_radar_thr_t radar_thrs;
	argv++;

	if (*argv == NULL) {
		/* read */
		if ((ret = wlu_iovar_get(wl, cmd->name, &radar_thrs, sizeof(radar_thrs))) < 0)
			return ret;

		printf("thresh0_20_lo 0x%x thresh1_20_lo 0x%x "
		"thresh0_40_lo 0x%x thresh1_40_lo 0x%x "
		"thresh0_80_lo 0x%x thresh1_80_lo 0x%x\n"
		"thresh0_20_hi 0x%x thresh1_20_hi 0x%x "
		"thresh0_40_hi 0x%x thresh1_40_hi 0x%x "
		"thresh0_80_hi 0x%x thresh1_80_hi 0x%x\n"
		"thresh0_160_lo 0x%x thresh1_160_lo 0x%x "
		"thresh0_160_hi 0x%x thresh1_160_hi 0x%x\n",
		radar_thrs.thresh0_20_lo, radar_thrs.thresh1_20_lo,
		radar_thrs.thresh0_40_lo, radar_thrs.thresh1_40_lo,
		radar_thrs.thresh0_80_lo, radar_thrs.thresh1_80_lo,
		radar_thrs.thresh0_20_hi, radar_thrs.thresh1_20_hi,
		radar_thrs.thresh0_40_hi, radar_thrs.thresh1_40_hi,
		radar_thrs.thresh0_80_hi, radar_thrs.thresh1_80_hi,
		radar_thrs.thresh0_160_lo, radar_thrs.thresh1_160_lo,
		radar_thrs.thresh0_160_hi, radar_thrs.thresh1_160_hi);

		/* this part prints only param values */
		printf("0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x"
		" 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n",
		radar_thrs.thresh0_20_lo, radar_thrs.thresh1_20_lo,
		radar_thrs.thresh0_40_lo, radar_thrs.thresh1_40_lo,
		radar_thrs.thresh0_80_lo, radar_thrs.thresh1_80_lo,
		radar_thrs.thresh0_20_hi, radar_thrs.thresh1_20_hi,
		radar_thrs.thresh0_40_hi, radar_thrs.thresh1_40_hi,
		radar_thrs.thresh0_80_hi, radar_thrs.thresh1_80_hi,
		radar_thrs.thresh0_160_lo, radar_thrs.thresh1_160_lo,
		radar_thrs.thresh0_160_hi, radar_thrs.thresh1_160_hi);
	} else {
		/* Set */
		char *endptr;
		int val_count = 16;
		uint16 vals[16];
		uint16 *pval;
		int i;

		for (i = 0; i < val_count; i++, argv++) {
			/* verify that there is another arg */
			if (i < 12) {
				/* for BW20,40,80 */
				if (*argv == NULL)
					return BCME_USAGE_ERROR;
				vals[i] = (uint16)strtol(*argv, &endptr, 0);
				/* make sure all the value string was parsed by strtol */
				if (*endptr != '\0')
					return BCME_USAGE_ERROR;
			} else {
				/* for BW160 */
				if (*argv == NULL) {
					if (i == 12) {
						/* To be compatable with older commands */
						vals[i] = 0;
						vals[i+1] = 0;
						vals[i+2] = 0;
						vals[i+3] = 0;
						break;
					} else {
						return BCME_USAGE_ERROR;
					}
				} else {
					vals[i] = (uint16)strtol(*argv, &endptr, 0);
					/* make sure all the value string was parsed by strtol */
					if (*endptr != '\0')
						return BCME_USAGE_ERROR;
				}

			}
		}

		radar_thrs.version = WL_RADAR_THR_VERSION;

		/* Order thresh0_20_lo, thresh1_20_lo, thresh0_40_lo, thresh1_40_lo
		 * thresh0_20_hi, thresh1_20_hi, thresh0_40_hi, thresh1_40_hi
		 */
		pval = vals;
		radar_thrs.thresh0_20_lo = (uint16)*pval++;
		radar_thrs.thresh1_20_lo = (uint16)*pval++;
		radar_thrs.thresh0_40_lo = (uint16)*pval++;
		radar_thrs.thresh1_40_lo = (uint16)*pval++;
		radar_thrs.thresh0_80_lo = (uint16)*pval++;
		radar_thrs.thresh1_80_lo = (uint16)*pval++;
		radar_thrs.thresh0_20_hi = (uint16)*pval++;
		radar_thrs.thresh1_20_hi = (uint16)*pval++;
		radar_thrs.thresh0_40_hi = (uint16)*pval++;
		radar_thrs.thresh1_40_hi = (uint16)*pval++;
		radar_thrs.thresh0_80_hi = (uint16)*pval++;
		radar_thrs.thresh1_80_hi = (uint16)*pval++;
		radar_thrs.thresh0_160_lo = (uint16)*pval++;
		radar_thrs.thresh1_160_lo = (uint16)*pval++;
		radar_thrs.thresh0_160_hi = (uint16)*pval++;
		radar_thrs.thresh1_160_hi = (uint16)*pval++;

		return wlu_var_setbuf(wl, cmd->name, &radar_thrs, sizeof(wl_radar_thr_t));
	}
	return ret;
}

static int
wl_radar_thrs2(void *wl, cmd_t *cmd, char **argv)
{
	int ret = -1;
	wl_radar_thr2_t radar_thrs2;
	argv++;

	if (*argv == NULL) {
		if ((ret = wlu_iovar_get(wl, cmd->name, &radar_thrs2, sizeof(radar_thrs2))) < 0)
					return ret;

				if (radar_thrs2.version != WL_RADAR_ARGS_VERSION) {
					printf("\tIncorrect version"
					"\tof RADAR_ARGS struct:expected %d; got %d\n",
					WL_RADAR_ARGS_VERSION, radar_thrs2.version);
					return -1;
				}
				printf("version %d\n"
				"thresh0_sc_20_lo 0x%x thresh1_sc_20_lo 0x%x "
				"thresh0_sc_40_lo 0x%x thresh1_sc_40_lo 0x%x "
				"thresh0_sc_80_lo 0x%x thresh1_sc_80_lo 0x%x\n"
				"thresh0_sc_20_hi 0x%x thresh1_sc_20_hi 0x%x "
				"thresh0_sc_40_hi 0x%x thresh1_sc_40_hi 0x%x "
				"thresh0_sc_80_hi 0x%x thresh1_sc_80_hi 0x%x\n"
				"thresh0_sc_160_lo 0x%x thresh1_sc_160_lo 0x%x "
				"thresh0_sc_160_hi 0x%x thresh1_sc_160_hi 0x%x\n"
				"fc_varth_sb 0x%x fc_varth_bin5_sb 0x%x notradar_enb 0x%x\n"
				"max_notradar_lp 0x%x max_notradar 0x%x max_notradar_lp_sc 0x%x "
				"max_notradar_sc 0x%x highpow_war_enb 0x%x highpow_sp_ratio 0x%x\n"
				"fm_chk_opt 0x%x fm_chk_pw 0x%x fm_var_chk_pw 0x%x\n"
				"fm_thresh_sp1 0x%x fm_thresh_sp2 0x%x fm_thresh_sp3 0x%x "
				"fm_thresh_etsi4 0x%x fm_thresh_p1c 0x%x fm_tol_div 0x%x "
				"lp_tune_p1c 0x%x tune_cmn 0x%x\n",
				radar_thrs2.version, radar_thrs2.thresh0_sc_20_lo,
				radar_thrs2.thresh1_sc_20_lo,
				radar_thrs2.thresh0_sc_40_lo, radar_thrs2.thresh1_sc_40_lo,
				radar_thrs2.thresh0_sc_80_lo, radar_thrs2.thresh1_sc_80_lo,
				radar_thrs2.thresh0_sc_20_hi, radar_thrs2.thresh1_sc_20_hi,
				radar_thrs2.thresh0_sc_40_hi, radar_thrs2.thresh1_sc_40_hi,
				radar_thrs2.thresh0_sc_80_hi, radar_thrs2.thresh1_sc_80_hi,
				radar_thrs2.thresh0_sc_160_lo, radar_thrs2.thresh1_sc_160_lo,
				radar_thrs2.thresh0_sc_160_hi, radar_thrs2.thresh1_sc_160_hi,
				radar_thrs2.fc_varth_sb, radar_thrs2.fc_varth_bin5_sb,
				radar_thrs2.notradar_enb, radar_thrs2.max_notradar_lp,
				radar_thrs2.max_notradar,
				radar_thrs2.max_notradar_lp_sc, radar_thrs2.max_notradar_sc,
				radar_thrs2.highpow_war_enb, radar_thrs2.highpow_sp_ratio,
				radar_thrs2.fm_chk_opt, radar_thrs2.fm_chk_pw,
				radar_thrs2.fm_var_chk_pw, radar_thrs2.fm_thresh_sp1,
				radar_thrs2.fm_thresh_sp2, radar_thrs2.fm_thresh_sp3,
				radar_thrs2.fm_thresh_etsi4, radar_thrs2.fm_thresh_p1c,
				radar_thrs2.fm_tol_div, radar_thrs2.lp_tune_p1c,
				radar_thrs2.tune_cmn);

				/* this part prints only param values */
				printf("0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x"
				" 0x%x 0x%x 0x%x 0x%x"
				" 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x"
				" 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n",
				radar_thrs2.thresh0_sc_20_lo, radar_thrs2.thresh1_sc_20_lo,
				radar_thrs2.thresh0_sc_40_lo, radar_thrs2.thresh1_sc_40_lo,
				radar_thrs2.thresh0_sc_80_lo, radar_thrs2.thresh1_sc_80_lo,
				radar_thrs2.thresh0_sc_20_hi, radar_thrs2.thresh1_sc_20_hi,
				radar_thrs2.thresh0_sc_40_hi, radar_thrs2.thresh1_sc_40_hi,
				radar_thrs2.thresh0_sc_80_hi, radar_thrs2.thresh1_sc_80_hi,
				radar_thrs2.thresh0_sc_160_lo, radar_thrs2.thresh1_sc_160_lo,
				radar_thrs2.thresh0_sc_160_hi, radar_thrs2.thresh1_sc_160_hi,
				radar_thrs2.fc_varth_sb, radar_thrs2.fc_varth_bin5_sb,
				radar_thrs2.notradar_enb,
				radar_thrs2.max_notradar_lp, radar_thrs2.max_notradar,
				radar_thrs2.max_notradar_lp_sc, radar_thrs2.max_notradar_sc,
				radar_thrs2.highpow_war_enb, radar_thrs2.highpow_sp_ratio,
				radar_thrs2.fm_chk_opt, radar_thrs2.fm_chk_pw,
				radar_thrs2.fm_var_chk_pw, radar_thrs2.fm_thresh_sp1,
				radar_thrs2.fm_thresh_sp2, radar_thrs2.fm_thresh_sp3,
				radar_thrs2.fm_thresh_etsi4, radar_thrs2.fm_thresh_p1c,
				radar_thrs2.fm_tol_div, radar_thrs2.lp_tune_p1c,
				radar_thrs2.tune_cmn);
	} else {
		/* Set */
		char *endptr = NULL;
		int val_count = 36;
		long vals[36];
		long *pval;
		int i, k;

		for (i = 0; i < val_count; i++, argv++) {
			/* verify that there is another arg */
			if (i < 21) {
				if (*argv == NULL)
					return BCME_USAGE_ERROR;

				vals[i] = strtol(*argv, &endptr, 0);

				/* make sure all the value string was parsed by strtol */
				if (*endptr != '\0')
					return BCME_USAGE_ERROR;
			} else {
				/* for BW160 */
				if (*argv == NULL) {
					if (i == 21) {
						/* To be compatable with older commands */
						for (k = val_count - 1; k > 11; k--) {
							if (k < 16) {
								vals[k] = 0;
							} else {
								if (k == 26)
									vals[k] = 0xe;
								else if (k > 26)
									vals[k] = 0;
								else
									vals[k] = vals[k-4];
							}
						}
						break;
					} else {
						return BCME_USAGE_ERROR;
					}
				} else {
					vals[i] = (uint32)strtol(*argv, &endptr, 0);
					/* make sure all the value string was parsed by strtol */
					if (*endptr != '\0')
						return BCME_USAGE_ERROR;
				}
			}
		}

		radar_thrs2.version = WL_RADAR_THR_VERSION;

		pval = vals;
		radar_thrs2.thresh0_sc_20_lo = (uint16)*pval++;
		radar_thrs2.thresh1_sc_20_lo = (uint16)*pval++;
		radar_thrs2.thresh0_sc_40_lo = (uint16)*pval++;
		radar_thrs2.thresh1_sc_40_lo = (uint16)*pval++;
		radar_thrs2.thresh0_sc_80_lo = (uint16)*pval++;
		radar_thrs2.thresh1_sc_80_lo = (uint16)*pval++;
		radar_thrs2.thresh0_sc_20_hi = (uint16)*pval++;
		radar_thrs2.thresh1_sc_20_hi = (uint16)*pval++;
		radar_thrs2.thresh0_sc_40_hi = (uint16)*pval++;
		radar_thrs2.thresh1_sc_40_hi = (uint16)*pval++;
		radar_thrs2.thresh0_sc_80_hi = (uint16)*pval++;
		radar_thrs2.thresh1_sc_80_hi = (uint16)*pval++;
		radar_thrs2.thresh0_sc_160_lo = (uint16)*pval++;
		radar_thrs2.thresh1_sc_160_lo = (uint16)*pval++;
		radar_thrs2.thresh0_sc_160_hi = (uint16)*pval++;
		radar_thrs2.thresh1_sc_160_hi = (uint16)*pval++;
		radar_thrs2.fc_varth_sb = (uint16)*pval++;
		radar_thrs2.fc_varth_bin5_sb = (uint16)*pval++;
		radar_thrs2.notradar_enb = (uint16)*pval++;
		radar_thrs2.max_notradar_lp = (uint16)*pval++;
		radar_thrs2.max_notradar = (uint16)*pval++;
		radar_thrs2.max_notradar_lp_sc = (uint16)*pval++;
		radar_thrs2.max_notradar_sc = (uint16)*pval++;
		radar_thrs2.highpow_war_enb = (uint16)*pval++;
		radar_thrs2.highpow_sp_ratio = (uint16)*pval++;
		radar_thrs2.fm_chk_opt = (uint16)*pval++;
		radar_thrs2.fm_chk_pw = (uint16)*pval++;
		radar_thrs2.fm_var_chk_pw = (uint16)*pval++;
		radar_thrs2.fm_thresh_sp1 = (uint16)*pval++;
		radar_thrs2.fm_thresh_sp2 = (uint16)*pval++;
		radar_thrs2.fm_thresh_sp3 = (uint16)*pval++;
		radar_thrs2.fm_thresh_etsi4 = (uint16)*pval++;
		radar_thrs2.fm_thresh_p1c = (uint16)*pval++;
		radar_thrs2.fm_tol_div = (uint16)*pval++;
		radar_thrs2.lp_tune_p1c = (uint32)*pval++;
		radar_thrs2.tune_cmn = (uint32)*pval++;
		return wlu_var_setbuf(wl, cmd->name, &radar_thrs2, sizeof(wl_radar_thr2_t));
	}
	return ret;

}

static int
wl_phy_temp_counters(void *wl, cmd_t *cmd, char **argv)
{
	phy_txcore_temp_cnt_t txcore_temp_cnt;
	argv++;
	int ret = -1;
	uint16 total_number_of_events;

	if (*argv == NULL) {
		if ((ret = wlu_iovar_get(wl, cmd->name, &txcore_temp_cnt,
			sizeof(txcore_temp_cnt))) < 0)
			return ret;
		printf("phy temp throttling counters\n");
		printf("phy tx chain reducing cnts: %d\n", txcore_temp_cnt.phy_temp_reduce_cnt);
		printf("phy tx chain increasing cnts: %d\n", txcore_temp_cnt.phy_temp_incr_cnt);
		total_number_of_events = txcore_temp_cnt.phy_temp_1_tx_reduce
			 + txcore_temp_cnt.phy_temp_2_tx_reduce;
		total_number_of_events += txcore_temp_cnt.phy_temp_3_tx_reduce;
		printf("phy total thermal throttling events: %d\n",
			total_number_of_events);
		printf("1 TX chain reduction: %d\n", txcore_temp_cnt.phy_temp_1_tx_reduce);
		printf("2 TX chain reduction: %d\n", txcore_temp_cnt.phy_temp_2_tx_reduce);
		printf("3 TX chain reduction: %d\n", txcore_temp_cnt.phy_temp_3_tx_reduce);
	} else {
		return BCME_USAGE_ERROR;
	}

	return ret;
}

static int
wl_phy_ulofdma_stats(void *wl, cmd_t *cmd, char **argv)
{
	int ret = -1;
	wl_ulofdma_per_user_rxstats_t per_user_stats;
	uint8 user;
	int16 urssi = 0;
	wlc_rev_info_t revinfo;
	uint32 phyrev;
	argv++;

	memset(&revinfo, 0, sizeof(revinfo));
	if ((ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo))) < 0)
		return ret;

	phyrev = dtoh32(revinfo.phyrev);

	if (*argv == NULL) {
		if ((ret = wlu_iovar_get(wl, cmd->name, &per_user_stats,
			sizeof(per_user_stats))) < 0)
			return ret;

		printf("ULOFDMA phy rx status (printing all fields for max number of users):\n");
		printf("Number of users: [%d]\n", per_user_stats.num_users);
		printf("MU fstr error:   [%d]\n", per_user_stats.mu_fstr_error);
		printf("MU error code:   [%d]\n", per_user_stats.mu_error_code);

		printf("User mac index:  [");
		for (user = 0; user < MAX_NUM_ULOFDMA_USERS; user++) {
			printf("%8d", per_user_stats.user_mac_idx[user]);
		}
		printf("]\n");

		printf("User rssi:       [");
		for (user = 0; user < MAX_NUM_ULOFDMA_USERS; user++) {
			urssi = per_user_stats.user_rssi[user];
			printf("%5d.%02d", (urssi >> 2), (urssi & 0x3)*25);
		}
		printf("] dBm\n");

		if (phyrev >= 139)
			printf("User stream0 snr:[");
		else
			printf("User snr:        [");
		for (user = 0; user < MAX_NUM_ULOFDMA_USERS; user++) {
			printf("%8d", per_user_stats.user_snr[user]);
		}
		printf("] dB\n");

		printf("User freq error: [");
		for (user = 0; user < MAX_NUM_ULOFDMA_USERS; user++) {
			printf("%8d", per_user_stats.user_freq_error[user]);
		}
		printf("] Hz\n");

		if (phyrev >= 130) {
			if (phyrev >= 139)
				printf("User stream1 snr:[");
			else
				printf("User snr delta:  [");
			for (user = 0; user < MAX_NUM_ULOFDMA_USERS; user++) {
				printf("%8d", per_user_stats.user_snr_delta[user]);
			}
			printf("] dB\n");

			printf("User preempted:  [");
			for (user = 0; user < MAX_NUM_ULOFDMA_USERS; user++) {
				printf("%8d", per_user_stats.user_preempted[user]);
			}
			printf("]\n");
		}
	} else {
		return BCME_USAGE_ERROR;
	}
	return ret;
}

static int
wl_phy_tracked_freq(void *wl, cmd_t *cmd, char **argv)
{
	int ret = -1;
	wl_tracked_freq_offset_t tracked_freq_stats;
	uint32 offsetHz = 0;
	bool pos_freq;

	argv++;
	if (*argv == NULL) {
		if ((ret = wlu_iovar_get(wl, cmd->name, &tracked_freq_stats,
			sizeof(tracked_freq_stats))) < 0)
			return ret;

		printf("Tracked Freq Offset:\n");
		printf("low:   %d\n", tracked_freq_stats.freq_offset_l);
		printf("high:  %d\n", tracked_freq_stats.freq_offset_h);
		printf("total: %d\n", tracked_freq_stats.freq_offset_total);
		//printf("sign: %d\n",  tracked_freq_stats.pos_freq);
		offsetHz = tracked_freq_stats.tracked_freq_offsetHz;
		pos_freq = tracked_freq_stats.pos_freq;
		printf("freqOffsetHz: %s%d\n", (pos_freq ? " " : "-"), (offsetHz>>13));
		printf("PLL wild base adjust: %s%d\n",
			(pos_freq ? " " : "-"), tracked_freq_stats.pll_wild_base_offset);
	} else {
		return BCME_USAGE_ERROR;
	}
	return ret;
}

static int
wl_phy_dyn_switch_th(void *wl, cmd_t *cmd, char **argv)
{
	int ret = -1;
	wl_dyn_switch_th_t dyn_switch_th = {
		.ver = WL_PHY_DYN_SWITCH_TH_VERSION,
		.len = 0,
		.rssi_th = {0, 0, 0},
		.rssi_gain_80 = {0, 0, 0, 0},
		.rssi_gain_160 = {0, 0, 0, 0} };
	argv++;

	if (*argv == NULL) {
		if ((ret = wlu_iovar_get(wl, cmd->name, &dyn_switch_th, sizeof(dyn_switch_th))) < 0)
					return ret;

				if (dyn_switch_th.ver != WL_PHY_DYN_SWITCH_TH_VERSION) {
					printf("\tIncorrect version"
					"\tof phy_dyn_switch_th:expected %d; got %d\n",
					WL_PHY_DYN_SWITCH_TH_VERSION, dyn_switch_th.ver);
					return -1;
				}
				printf("version %d\n"
				"rssi_gain_80_3 %d rssi_gain_80_2 %d "
				"rssi_gain_80_1 %d rssi_gain_80_0 %d\n"
				"rssi_gain_160_3 %d rssi_gain_160_2 %d "
				"rssi_gain_160_1 %d rssi_gain_160_0 %d\n"
				"rssi_th_2 %d rssi_th_1 %d "
				"rssi_th_0 %d\n",
				dyn_switch_th.ver, dyn_switch_th.rssi_gain_80[3],
				dyn_switch_th.rssi_gain_80[2],
				dyn_switch_th.rssi_gain_80[1], dyn_switch_th.rssi_gain_80[0],
				dyn_switch_th.rssi_gain_160[3], dyn_switch_th.rssi_gain_160[2],
				dyn_switch_th.rssi_gain_160[1], dyn_switch_th.rssi_gain_160[0],
				dyn_switch_th.rssi_th[2], dyn_switch_th.rssi_th[1],
				dyn_switch_th.rssi_th[0]);

				/* this part prints only param values */
				printf("%d %d %d %d %d %d %d %d %d "
				"%d %d\n",
				dyn_switch_th.rssi_gain_80[3], dyn_switch_th.rssi_gain_80[2],
				dyn_switch_th.rssi_gain_80[1], dyn_switch_th.rssi_gain_80[0],
				dyn_switch_th.rssi_gain_160[3], dyn_switch_th.rssi_gain_160[2],
				dyn_switch_th.rssi_gain_160[1], dyn_switch_th.rssi_gain_160[0],
				dyn_switch_th.rssi_th[2], dyn_switch_th.rssi_th[1],
				dyn_switch_th.rssi_th[0]);

	} else {
		/* Set */
		char *endptr = NULL;
		uint val_count = 11;
		long vals[11];
		long *pval;
		uint i;

		for (i = 0; i < val_count; i++, argv++) {
			/* verify that there is another arg */
			if (*argv == NULL)
				return BCME_USAGE_ERROR;
			vals[i] = strtol(*argv, &endptr, 0);

			/* make sure all the value string was parsed by strtol */
			if (*endptr != '\0')
				return BCME_USAGE_ERROR;
		}

		dyn_switch_th.ver = WL_PHY_DYN_SWITCH_TH_VERSION;

		pval = vals;
		dyn_switch_th.rssi_gain_80[3] = (uint16)*pval++;
		dyn_switch_th.rssi_gain_80[2] = (uint16)*pval++;
		dyn_switch_th.rssi_gain_80[1] = (uint16)*pval++;
		dyn_switch_th.rssi_gain_80[0] = (uint16)*pval++;
		dyn_switch_th.rssi_gain_160[3] = (uint16)*pval++;
		dyn_switch_th.rssi_gain_160[2] = (uint16)*pval++;
		dyn_switch_th.rssi_gain_160[1] = (uint16)*pval++;
		dyn_switch_th.rssi_gain_160[0] = (uint16)*pval++;
		dyn_switch_th.rssi_th[2] = (int16)*pval++;
		dyn_switch_th.rssi_th[1] = (int16)*pval++;
		dyn_switch_th.rssi_th[0] = (int16)*pval++;
		return wlu_var_setbuf(wl, cmd->name, &dyn_switch_th, sizeof(wl_dyn_switch_th_t));
	}
	return ret;

}

static int
wl_phy_sbrssi_trig(void *wl, cmd_t *cmd, char **argv)
{
	int ret = -1;
	wl_sbrssi_stats_t sbrssi_stats = {
		.sbrssi_trig_mode = 0,
		.sbrssi = {0, 0, 0, 0, 0, 0, 0, 0},
		.sbrssi_punct_cnt = {0, 0, 0, 0, 0, 0, 0, 0},
		.sbrssi_update_cnt = 0,
		.punct_sb = 0};
	argv++;

	if (*argv == NULL) {
		if ((ret = wlu_iovar_get(wl, cmd->name, &sbrssi_stats, sizeof(sbrssi_stats))) < 0)
			return ret;
		/* this part prints only param values */
		printf("SBRSSI Trigger Mode: 0x%x\n", sbrssi_stats.sbrssi_trig_mode);
		printf("   SBRSSI valid cnt: %d\n", sbrssi_stats.sbrssi_update_cnt);
		printf("  Rec Punct Subband: 0x%x\n", sbrssi_stats.punct_sb);
		printf(" -lll...-uuu sbrssi: %3d %3d %3d %3d %3d %3d %3d %3d\n",
		sbrssi_stats.sbrssi[0], sbrssi_stats.sbrssi[1],
		sbrssi_stats.sbrssi[2], sbrssi_stats.sbrssi[3],
		sbrssi_stats.sbrssi[4], sbrssi_stats.sbrssi[5],
		sbrssi_stats.sbrssi[6], sbrssi_stats.sbrssi[7]);
		printf("          punct_cnt: %3d %3d %3d %3d %3d %3d %3d %3d\n",
		sbrssi_stats.sbrssi_punct_cnt[0], sbrssi_stats.sbrssi_punct_cnt[1],
		sbrssi_stats.sbrssi_punct_cnt[2], sbrssi_stats.sbrssi_punct_cnt[3],
		sbrssi_stats.sbrssi_punct_cnt[4], sbrssi_stats.sbrssi_punct_cnt[5],
		sbrssi_stats.sbrssi_punct_cnt[6], sbrssi_stats.sbrssi_punct_cnt[7]);
		if ((sbrssi_stats.sbrssi_trig_mode & 0x40) > 0) {
			printf(" -ulll...-uuuu sbrssi: %3d %3d %3d %3d %3d %3d %3d %3d\n",
			sbrssi_stats.sbrssi[8], sbrssi_stats.sbrssi[9],
			sbrssi_stats.sbrssi[10], sbrssi_stats.sbrssi[11],
			sbrssi_stats.sbrssi[12], sbrssi_stats.sbrssi[13],
			sbrssi_stats.sbrssi[14], sbrssi_stats.sbrssi[15]);
			printf("            punct_cnt: %3d %3d %3d %3d %3d %3d %3d %3d\n",
			sbrssi_stats.sbrssi_punct_cnt[8], sbrssi_stats.sbrssi_punct_cnt[9],
			sbrssi_stats.sbrssi_punct_cnt[10], sbrssi_stats.sbrssi_punct_cnt[11],
			sbrssi_stats.sbrssi_punct_cnt[12], sbrssi_stats.sbrssi_punct_cnt[13],
			sbrssi_stats.sbrssi_punct_cnt[14], sbrssi_stats.sbrssi_punct_cnt[15]);
		}
	} else {
		/* Set */
		char *endptr = NULL;
		uint val_count = 1;
		long vals[1];
		uint i;

		for (i = 0; i < val_count; i++, argv++) {
			/* verify that there is another arg */
			if (*argv == NULL)
				return BCME_USAGE_ERROR;
			vals[i] = strtol(*argv, &endptr, 0);

			/* make sure all the value string was parsed by strtol */
			if (*endptr != '\0')
				return BCME_USAGE_ERROR;
		}
		sbrssi_stats.sbrssi_trig_mode = vals[0];
		return wlu_var_setbuf(wl, cmd->name, &sbrssi_stats, sizeof(wl_sbrssi_stats_t));
	}
	return ret;

}

static int
wl_phy_tpc_av(void *wl, cmd_t *cmd, char **argv)
{
	int ret = 0;
	uint argc;
	char *endptr;
	uint8 Av_buff[3];
	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	if (argc < 2 || argc > 3)
		return BCME_USAGE_ERROR;
	Av_buff[0] = (uint8)strtol(argv[1], &endptr, 0);
	Av_buff[1] = (uint8)strtol(argv[2], &endptr, 0);

	if (argc == 2) {
		if ((ret = wlu_iovar_getbuf(wl, cmd->name, Av_buff, 2*sizeof(uint8),
				buf, WLC_IOCTL_MAXLEN)) < 0) {
			return ret;
		}
		printf("Av = %d for core%d and sub-band %d\n", *(uint*)buf, Av_buff[0], Av_buff[1]);
	} else if (argc == 3) {
		Av_buff[2] = (uint8)strtol(argv[3], &endptr, 0);
		ret = wlu_iovar_setbuf(wl, cmd->name, Av_buff, 3*sizeof(uint8),
			buf, WLC_IOCTL_MAXLEN);
	}
	return ret;
}

static int
wl_phy_tpc_vmid(void *wl, cmd_t *cmd, char **argv)
{
	int ret = 0;
	uint argc;
	char *endptr;
	uint8 Vmid_buff[3];
	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	if (argc < 2 || argc > 3)
		return BCME_USAGE_ERROR;
	Vmid_buff[0] = (uint8)strtol(argv[1], &endptr, 0);
	Vmid_buff[1] = (uint8)strtol(argv[2], &endptr, 0);

	if (argc == 2) {
		if ((ret = wlu_iovar_getbuf(wl, cmd->name, Vmid_buff, 2*sizeof(uint8),
				buf, WLC_IOCTL_MAXLEN)) < 0) {
			return ret;
		}
		printf("Vmid = %d for core%d and sub-band %d\n", *(uint*)buf, Vmid_buff[0],
				Vmid_buff[1]);
	} else if (argc == 3) {
		Vmid_buff[2] = (uint8)strtol(argv[3], &endptr, 0);
		ret = wlu_iovar_setbuf(wl, cmd->name, Vmid_buff, 3*sizeof(uint8),
			buf, WLC_IOCTL_MAXLEN);
	}
	return ret;
}

static int
wl_phy_dssf_setup(void *wl, cmd_t *cmd, char **argv)
{
	int err = -1;
	int32 dssf_params[5] = { 0 };
	uint argc = 0;
	char *endptr;
	uint8 i = 0;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phytype;

	memset(&revinfo, 0, sizeof(revinfo));
	ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		return ret;
	}
	phytype = dtoh32(revinfo.phytype);

	if (phytype != WLC_PHY_TYPE_AC) {
		return err;
	}

	/* arg count */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	if (argc == 0) {
		/* No get for now */
		return BCME_USAGE_ERROR;
	} else {
		if (!((argc == 5) || (argc == 1))) {
			printf("Enter all arguments: <en:1/dis:0> <freq KHz> <depth> "
			       "<stage> <core>\n \t \t \t  OR wl phy_dssf_setup 0 to "
			       "disable DSSF on all cores\n");
			return err;
		}

		for (i = 0; i < argc; i++) {
			dssf_params[i] = strtol(argv[i + 1], &endptr, 0);
		}

		if (argc == 5) {
			if ((dssf_params[1] < -160000) || (dssf_params[1] > 160000)) {
				printf("DSSF freq should be within phy bw\n");
				return BCME_BADARG;
			}

			if (!((dssf_params[2] == 0) || (dssf_params[2] == -1) ||
				(dssf_params[2] == 6) || (dssf_params[2] == 12) ||
				(dssf_params[2] == 18))) {
				printf("DSSF depth options: -1 -> automode, 0 -> bypass, "
				       "6(dB), 12(dB), 18(dB)\n");
				return BCME_BADARG;
			}

			if ((dssf_params[3] < 1) || (dssf_params[3] > 3)) {
				printf("DSSF stage options: 1, 2, 3\n");
				return BCME_BADARG;
			}
		}

		if ((err = wlu_var_setbuf(wl, cmd->name, dssf_params, 5*sizeof(int32))) < 0) {
			printf("Unable to program DSSF\n");
			return err;
		}
	}
	return 0;
}

#if defined(WLTEST)

static uint8
parse_core(char *str)
{
	char *endptr;

	uint core = strtoul(str, &endptr, 0);
	if ((*endptr != '\0') || (core > 3)) {
		fprintf(stderr, "ERROR: Did not understand core \"%s\"\n", str);
		return 0xFF;
	} else {
		return (uint8)core;
	}
}

/* Convert uint16 x to 20*log10(x), for x > 1024 */
static float to_20db(uint16 x_in)
{
	int bits = 0;
	uint16 x = x_in;
	float exp1_2, db;

	/* Number of bits or int(log2(x)) */
	while (x > 1) {
		bits++;
		x = x >> 1;
	}

	/* Convert x into exp1_2 * 2^bits where exp1_2 is in range 1..2 */
	exp1_2 = (float)x_in / (float)(1 << bits);

	/* Approx 20*log10(exp1_2), see http://confluence.broadcom.com/x/ZO47Eg */
	db  = -9.93099406 + 12.01467509 * exp1_2 -2.02960914 * exp1_2 * exp1_2;

	/* Add 20log10(2^bits) */
	db += bits * 6.0206;

	/* Fiddle factor to have the typical reported 1500 translate into 6 dB */
	db = db - 63.5 + 6.0;

	return db;
}

static int
wl_phy_cal_xtal_spur(void *wl, cmd_t *cmd, char **argv)
{
	int ret = BCME_BADARG;
	phy_cal_xtal_spur_t xtal_cal_buf;
	uint8 core = 0xFF;

	UNUSED_PARAMETER(cmd);

	/* Command expects one or more arguments */
	if (*++argv == NULL) {
		fprintf(stderr, "ERROR: Expected at least on argument\n");
		ret = BCME_BADARG;
		goto exit;
	}

	/* Initialize */
	bzero(&xtal_cal_buf, sizeof(xtal_cal_buf));

	/* First argument */
	xtal_cal_buf.cmd_stat = 0;
	if (isdigit(**argv)) {
		core = parse_core(*argv);
		if (core > 3) {
			goto exit;
		}
		xtal_cal_buf.cmd_stat |= core;
		xtal_cal_buf.cmd_stat |= CAL_XTAL_EXECUTE;
	}
	else if (strcmp(*argv, "calibrate") == 0) {
		xtal_cal_buf.cmd_stat |= CAL_XTAL_EXECUTE;
	}
	else if (strcmp(*argv, "verify") == 0) {
		xtal_cal_buf.cmd_stat |= CAL_XTAL_VERIFY;
	}
	else {
		fprintf(stderr, "ERROR: Unsupported mode \"%s\"\n", *argv);
		goto exit;
	}

	/* Second argument */
	if (core == 0xFF) {
		argv++;
		if (*argv == NULL) {
			fprintf(stderr, "ERROR: Missing core argument\n");
			goto exit;
		} else {
			core = parse_core(*argv);
			if (core > 3) {
				goto exit;
			}
			xtal_cal_buf.cmd_stat |= core;
		}
	}

	if ((ret = wlu_iovar_getbuf(wl, cmd->name, &xtal_cal_buf, sizeof(xtal_cal_buf), buf,
		WLC_IOCTL_MAXLEN))) {
		goto exit;
	}

	/* copy the data from the ioctl return buffer */
	memcpy(&xtal_cal_buf, buf, sizeof(xtal_cal_buf));

	if (xtal_cal_buf.cmd_stat & CAL_XTAL_VERIFY) {
		printf("Verification ");
	} else {
		printf("Calibration ");
	}
	if (xtal_cal_buf.cmd_stat & CAL_XTAL_FAIL) {
		printf("failure\n");
	} else {
		printf("successful/valid\n");
	}
	printf("Optimal nmos/pmos value %s %u,%u\n",
	        xtal_cal_buf.cmd_stat & CAL_XTAL_VERIFY ? "was" : "is",
	        xtal_cal_buf.nmos, xtal_cal_buf.pmos);
	printf("Spur level is %.1f dB (%u), noise level %.1f dB (%u)\n",
	        to_20db(xtal_cal_buf.spur), xtal_cal_buf.spur,
	        to_20db(xtal_cal_buf.noise), xtal_cal_buf.noise);

	ret = BCME_OK;
exit:
	return ret;
}

typedef struct {
	uint16	val;
	const char *str;
} patrim_t;

static const patrim_t patrims[] = {
	{0x0, "NULL"},
	{0x1, "bw40"},
	{0x2, "bw80"},
	{0x3, "bw4080"},
	{0x4, "cck"},
	{0x11, "NULL, bw40"},
	{0x12, "NULL, bw80"},
	{0x13, "NULL, bw4080"},
	{0x14, "NULL, cck"},
	{0x15, "bw40, bw80"},
	{0x21, "NULL, bw40, bw80"},
	{0x22, "NULL, bw40, cck"},
};

static int
wl_patrim(void *wl, cmd_t *cmd, char **argv)
{
	int patrim, ret;
	uint32 i;

	UNUSED_PARAMETER(cmd);
	UNUSED_PARAMETER(argv);

	if ((ret = wlu_iovar_getint(wl, "patrim", &patrim)) < 0)
		return ret;

	for (i = 0; i < ARRAYSIZE(patrims); i ++) {
		if (patrim == patrims[i].val) {
			printf("%s\n", patrims[i].str);
			return 0;
		}
	}

	return BCME_ERROR;
}
#endif

/* TXCAL IOVARS */
static int
wl_txcal_gainsweep_meas(void *wl, cmd_t *cmd, char **argv)
{
	wl_txcal_meas_ncore_t * txcal_meas, * txcal_meas_old;
	wl_txcal_meas_percore_t * per_core;
	wl_txcal_meas_old_t * txcal_meas_legacy;
	int16 *pwr = NULL;

	void *ptr = NULL;
	int err = BCME_OK;
	int version_err = BCME_OK;
	void* bufl = NULL;
	uint8 core;
	uint16 i;
	uint16 buf_size = OFFSETOF(wl_txcal_meas_ncore_t, txcal_percore) +
			WLC_TXCORE_MAX* sizeof(wl_txcal_meas_percore_t);

	/* Allocate buffer for set iovar */
	bufl = CALLOC(buf_size);
	pwr = malloc(sizeof(int16) * WLC_TXCORE_MAX * MAX_NUM_TXCAL_MEAS);
	if (bufl == NULL || pwr == NULL) {
		err = BCME_NOMEM;
		goto fail;
	}

	txcal_meas = (wl_txcal_meas_ncore_t *)bufl;

	if (*++argv) {
		i = 0;
		core = strtoul(*argv, NULL, 0);

		if (core > (WLC_TXCORE_MAX- 1)) {
			err = BCME_USAGE_ERROR;
			goto fail;
		}

		if (!*++argv) {
			err = BCME_USAGE_ERROR;
			goto fail;
		}

		/* Check for version */
		version_err = wlu_var_getbuf_sm(wl, "txcal_ver", NULL, 0, &ptr);
		if ((version_err != BCME_OK) || (*(int*)ptr == 0)) {
			int j = 0, k = 0;
		/* using wl with backward compatibility for old firmware */
			memset(pwr, 0, (sizeof(int16) * WLC_TXCORE_MAX_OLD * MAX_NUM_TXCAL_MEAS));
			i = 0;
			if ((err = wlu_var_getbuf_med(wl, cmd->name, NULL, 0, &ptr)) < 0)
			   goto fail;
			txcal_meas_legacy = (wl_txcal_meas_old_t *)ptr;
			memcpy(pwr, &txcal_meas_legacy->pwr,
			        (sizeof(int16) * WLC_TXCORE_MAX_OLD * MAX_NUM_TXCAL_MEAS));
			do {
				for (j = 0; j < core; j++) {
					for (k = 0; k < MAX_NUM_TXCAL_MEAS; k++) {
						pwr[j * MAX_NUM_TXCAL_MEAS + k] =
							strtoul(*argv, NULL, 0);
					}
				}
				i = k;
			} while (*++argv);
			if (i != txcal_meas_legacy->valid_cnt)	{
				printf("Incorrect Number of Entries. Expected %d, Entered %d\n",
					txcal_meas_legacy->valid_cnt, i);
				err = BCME_USAGE_ERROR;
				goto fail;
			}
			err = wlu_var_setbuf(wl, cmd->name, pwr, WLC_TXCORE_MAX_OLD*
					MAX_NUM_TXCAL_MEAS*sizeof(int16));
		} else {
			txcal_meas->version = TXCAL_IOVAR_VERSION;
			if ((err = wlu_var_getbuf(wl, cmd->name, txcal_meas, buf_size, &ptr)) < 0)
				goto fail;
			txcal_meas_old = (wl_txcal_meas_ncore_t *)ptr;

			if (txcal_meas_old->version != TXCAL_IOVAR_VERSION) {
				printf("Version mismatch %d\n", txcal_meas_old->version);
				err = BCME_UNSUPPORTED;
				goto fail;
			}
			/* 	wl support for new txcal structures
			 *  check for max core support from dongle
			 */
			if (core > txcal_meas_old->num_core - 1) {
				printf("Dongle supports only %d  cores\n"
					"Allowed range 0 - %d\n", txcal_meas_old->num_core,
					txcal_meas_old->num_core - 1);
				err = BCME_USAGE_ERROR;
				goto fail;
			}
			/* Initialize set structure with fw copy to start with */
			memcpy(txcal_meas, txcal_meas_old, buf_size);

			/* Get to per core info */
			per_core = txcal_meas->txcal_percore;
			per_core += core;
			do {
				if (i >= MAX_NUM_TXCAL_MEAS) {
					printf("Entries exceeded max allowed\n");
					err = BCME_USAGE_ERROR;
					goto fail;
				}
				per_core->pwr[i] = strtoul(*argv, NULL, 0);
				i++;
			} while (*++argv);
			if (i != txcal_meas_old->valid_cnt)	{
				printf("Incorrect Number of Entries. Expected %d, Entered %d\n",
					txcal_meas_old->valid_cnt, i);
				err = BCME_USAGE_ERROR;
				goto fail;
			}
			/* Add magic seq number */
			txcal_meas->version = TXCAL_IOVAR_VERSION;
			err = wlu_var_setbuf(wl, cmd->name, txcal_meas, buf_size);
		}
	} else {

		/* Check for version */
		version_err = wlu_var_getbuf_sm(wl, "txcal_ver", NULL, 0, &ptr);
		if ((version_err != BCME_OK) || (*(int*)ptr == 0)) {
			/* support for old firmware with old txcal structures */
			if ((err = wlu_var_getbuf_med(wl, cmd->name, NULL, 0, &ptr)) < 0)
			goto fail;
			txcal_meas_legacy = (wl_txcal_meas_old_t *)ptr;
			for (core = 0; core < WLC_TXCORE_MAX_OLD; core++) {
				printf("CORE%d\tTSSI\t\tPWR\n", core);
				for (i = 0; i < txcal_meas_legacy->valid_cnt; i++)
					printf("\t%d\t\t%d\n", txcal_meas_legacy->tssi[core][i],
					        txcal_meas_legacy->pwr[core][i]);
			}
		} else {
			txcal_meas->version = TXCAL_IOVAR_VERSION;
			if ((err = wlu_var_getbuf(wl, cmd->name, txcal_meas, buf_size, &ptr)) < 0)
				goto fail;
			if (txcal_meas->version != TXCAL_IOVAR_VERSION) {
				printf("version %d unsupported\n", txcal_meas->version);
				err = BCME_UNSUPPORTED;
				goto fail;
			}
		   /* support for new firmware with new txcal structures */
			txcal_meas = (wl_txcal_meas_ncore_t *)ptr;
			per_core = txcal_meas->txcal_percore;
			/* Dump the info */
			for (core = 0; core < txcal_meas->num_core; core++) {
				printf("CORE%d\tTSSI\t\tPWR\n", core);
				for (i = 0; i < txcal_meas->valid_cnt; i++) {
					printf("\t%d\t\t%d\n", per_core->tssi[i],
					        per_core->pwr[i]);
				}
				per_core++;
			}
		}
	}

fail:
	if (bufl) {
		free(bufl);
	}

	if (pwr) {
		free(pwr);
	}

	return err;
}

static int
wl_txcal_gainsweep(void *wl, cmd_t *cmd, char **argv)
{
	wl_txcal_params_t txcal_params;
	uint8 gidx_start, gidx_stop;
	int8 gidx_step;
	char *endptr = NULL;
	char *gidx_str;
	int ret;

	memset(&txcal_params, 0, sizeof(txcal_params));

	if (!*++argv)
		return BCME_USAGE_ERROR;
	if (!wl_ether_atoe(*argv, (struct ether_addr *)&txcal_params.pkteng.dest))
		return BCME_USAGE_ERROR;
	if (!*++argv)
		return BCME_USAGE_ERROR;
	txcal_params.pkteng.delay = strtoul(*argv, NULL, 0);
	if (!*++argv)
		return BCME_USAGE_ERROR;
	txcal_params.pkteng.length = strtoul(*argv, NULL, 0);
	if (!*++argv)
		return BCME_USAGE_ERROR;
	txcal_params.pkteng.nframes = strtoul(*argv, NULL, 0);
	if (txcal_params.pkteng.nframes == 0)
		txcal_params.pkteng.nframes = 4;

	txcal_params.pkteng.flags = WL_PKTENG_PER_TX_START;
	txcal_params.pkteng.flags |= WL_PKTENG_SYNCHRONOUS;

	txcal_params.pkteng.flags = htod32(txcal_params.pkteng.flags);
	txcal_params.pkteng.delay = htod32(txcal_params.pkteng.delay);
	txcal_params.pkteng.nframes = htod32(txcal_params.pkteng.nframes);
	txcal_params.pkteng.length = htod32(txcal_params.pkteng.length);

	/* read gidx start */
	if (!*++argv)
		return BCME_USAGE_ERROR;
	gidx_str = *argv;
	gidx_start = strtoul(gidx_str, &endptr, 10);
	if (*endptr == ':') {
		endptr++;
		gidx_str = endptr;
	} else {
		return BCME_USAGE_ERROR;
	}

	/* read gidx step */
	gidx_step = strtoul(gidx_str, &endptr, 10);
	if (*endptr == ':') {
		endptr++;
		gidx_str = endptr;
	} else {
		return BCME_USAGE_ERROR;
	}
	if (gidx_step == 0)
		return BCME_USAGE_ERROR;

	/* read gidx stop */
	gidx_stop = strtoul(gidx_str, &endptr, 10);
	if ((*endptr != '\0') && (*endptr != '\n') && (*endptr != ' '))
		return BCME_USAGE_ERROR;

	txcal_params.gidx_start = gidx_start;
	txcal_params.gidx_step = gidx_step;
	txcal_params.gidx_stop = gidx_stop;

	ret = (wlu_var_setbuf(wl, cmd->name, &txcal_params, sizeof(txcal_params)));

	return ret;
}

int8
wl_txcal_mode(void *wl)
{
	int err = -1;
	char *cmd_name = "nrate";
	uint32 val = 0;
	int8 mode = 1;
	if ((err = wlu_iovar_getint(wl, cmd_name, (int*)&val)) < 0)
		return err;

	if (val == 0) {
		mode = -1;		/* invalid mode */
	} else {
		uint8 is_legacy = ((val & WL_RSPEC_ENCODING_MASK) == 0);
		uint rate = (val & WL_RSPEC_RATE_MASK);
		if (is_legacy && ((rate == 2) || (rate == 4) ||
				(rate == 11) || (rate == 22))) {
			mode = 0;	/* BPHY mode */
		} else {
			mode = 1;	/* OFDM mode */
		}
	}
	return mode;
}

/* wl txcal_pwr_tssi_tbl */
static int
wl_txcal_pwr_tssi_tbl(void *wl, cmd_t *cmd, char **argv)
{
	wl_txcal_power_tssi_ncore_t * txcal_tssi;
	wl_txcal_power_tssi_ncore_t * txcal_tssi_old;
	wl_txcal_power_tssi_percore_t * per_core;
	wl_txcal_power_tssi_old_t txcal_pwr_tssi;
	wl_txcal_power_tssi_old_t *txcal_pwr_tssi_ptr;

	/* Total buffer size to be allocated */
	uint16 buf_size = OFFSETOF(wl_txcal_power_tssi_ncore_t, tssi_percore) +
		WLC_TXCORE_MAX* sizeof(wl_txcal_power_tssi_percore_t);

	void *ptr = NULL;
	int err  = BCME_OK;
	int version_err = BCME_OK;
	uint8 i, core = 0;
	uint8 channel = 0;
	void * bufl = NULL;
	int16 pwr_start = 0;
	uint8 num_entries = 0;
	int8 mode = 1;

	/* detect the current mode for txcal */
	mode = wl_txcal_mode(wl);
	if ((mode < 0) || (mode > 1)) {
		printf("BPHY or OFDM rate needs to be specified properly!");
		goto fail;
	}

	/* Allocate buffer for set iovar */
	bufl = CALLOC(buf_size);
	if (bufl == NULL) {
		err = BCME_NOMEM;
		goto fail;
	}

	/* copy older values */
	txcal_tssi = (wl_txcal_power_tssi_ncore_t *)bufl;

	/* core info */
	if (!(*++argv)) {
		err = BCME_USAGE_ERROR;
		goto fail;
	}
	core = strtoul(*argv, NULL, 0);

	if (core > (WLC_TXCORE_MAX- 1)) {
		err = BCME_USAGE_ERROR;
		goto fail;
	}

	/* channle info */
	if (!(*++argv)) {
		err = BCME_USAGE_ERROR;
		goto fail;
	}
	channel = strtoul(*argv, NULL, 0);

	if (!(*++argv)) {		/* Get */

		version_err = wlu_var_getbuf_sm(wl, "txcal_ver", NULL, 0, &ptr);
		if ((version_err != BCME_OK) || (*(int*)ptr == 0)) {
			/* support for firmware with old txcal structures */
			if ((err = wlu_var_getbuf_med(wl, cmd->name, &channel,
				sizeof(uint8), &ptr)) < 0)
		   goto fail;
			txcal_pwr_tssi_ptr = (wl_txcal_power_tssi_old_t *)ptr;
			printf("CORE %d\n", core);
			printf("\tChannel = %d\n", txcal_pwr_tssi_ptr->channel);
			printf("\tStarting Power = %d\n", txcal_pwr_tssi_ptr->pwr_start[core]);
			printf("\tNum of Entries = %d\n", txcal_pwr_tssi_ptr->num_entries[core]);
			printf("\tTSSI values:\n");
			for (i = 0; i < txcal_pwr_tssi_ptr->num_entries[core]; i++)
				printf("\t%d\n", txcal_pwr_tssi_ptr->tssi[core][i]);

			goto fail;
		} else {
			txcal_tssi->version = TXCAL_IOVAR_VERSION;
			txcal_tssi->channel = channel;
			txcal_tssi->ofdm = mode;
			txcal_tssi->set_core = core;

			if ((err = wlu_var_getbuf(wl, cmd->name, txcal_tssi, buf_size, &ptr)) < 0)
				goto fail;
			txcal_tssi = (wl_txcal_power_tssi_ncore_t *)ptr;

			/* checking txcal version */
			if (txcal_tssi->version != TXCAL_IOVAR_VERSION) {
				printf("version %d unsupported\n", txcal_tssi->version);
				err = BCME_UNSUPPORTED;
				goto fail;
			}

			/* support for firmware with new txcal structures
			 * check for max core support from dongle
			 */
			if (core > txcal_tssi->num_core - 1) {
				printf("Dongle supports only %d cores\n"
					"Allowed range 0 - %d\n", txcal_tssi->num_core,
					txcal_tssi->num_core - 1);
				err = BCME_USAGE_ERROR;
				goto fail;
			}
			/* per core pointer */
			per_core = txcal_tssi->tssi_percore;

			/* Move to requested core */
			per_core += core;
			printf("CORE %d\n", core);
			printf("\tChannel = %d\n", txcal_tssi->channel);
			if (txcal_tssi->ofdm)
				printf("\tMode = OFDM\n");
			else
				printf("\tMode = BPHY\n");
			printf("\tStarting Power = %d\n", per_core->pwr_start);
			printf("\tNum of Entries = %d\n", per_core->num_entries);
			printf("\tTSSI values:\n");
			for (i = 0; i < per_core->num_entries; i++)
				printf("\t%d\n", per_core->tssi[i]);

			goto fail;
		}
	} else {
		argv = argv - 2;
	}
	if (*++argv) {
		pwr_start = strtol(*argv, NULL, 0);
	} else {
		err = BCME_USAGE_ERROR;
		goto fail;
	}

	if (*++argv) {
		num_entries = strtoul(*argv, NULL, 0);
	} else {
		err = BCME_USAGE_ERROR;
		goto fail;
	}
	if (num_entries >= MAX_NUM_PWR_STEP) {
		printf("Entries exceeded max allowed\n");
		err = -1;
		goto fail;
	}

	if (*++argv) {
		channel = strtoul(*argv, NULL, 0);
	} else {
		err = BCME_USAGE_ERROR;
		goto fail;
	}

	version_err = wlu_var_getbuf_sm(wl, "txcal_ver", NULL, 0, &ptr);
	if ((version_err != BCME_OK) || (*(int*)ptr == 0)) {
		/* support for firmware with old txcal structures */
		if ((err = wlu_var_getbuf_med(wl, cmd->name, &channel, sizeof(uint8), &ptr)) < 0)
		goto fail;
	    txcal_pwr_tssi_ptr = ptr;
		txcal_pwr_tssi = *txcal_pwr_tssi_ptr;
		txcal_pwr_tssi.channel = channel;
		txcal_pwr_tssi.set_core = core;
		txcal_pwr_tssi.pwr_start[core] = pwr_start;
		txcal_pwr_tssi.num_entries[core] = num_entries;

		if (*++argv) { /* Set */
			memset(txcal_pwr_tssi.tssi[core], 0,
			        MAX_NUM_PWR_STEP*sizeof(txcal_pwr_tssi.tssi[0][0]));
			i = 0;
			do {
				if (i >= MAX_NUM_PWR_STEP) {
					printf("Entries exceeded max allowed\n");
					err = -1;
					goto fail;
				}
				txcal_pwr_tssi.tssi[core][i] = strtoul(*argv, NULL, 0);
				i++;
			} while (*++argv);
			if (i != txcal_pwr_tssi.num_entries[core]) {
				printf("Incorrect Number of Entries. Expected %d, Entered %d\n",
					txcal_pwr_tssi.num_entries[core], i);
				err = -1;
				goto fail;
			}
			txcal_pwr_tssi.gen_tbl = 0;

			if ((err = wlu_var_setbuf(wl, cmd->name, &txcal_pwr_tssi,
			        sizeof(txcal_pwr_tssi))) < 0)
				goto fail;
		} else { /* Generate */
			txcal_pwr_tssi.gen_tbl = 1;
			err = wlu_var_setbuf(wl, cmd->name, &txcal_pwr_tssi,
					sizeof(txcal_pwr_tssi));
			if ((err = wlu_var_getbuf_med(wl, cmd->name, &channel,
					sizeof(uint8), &ptr)) < 0)
				goto fail;
			txcal_pwr_tssi_ptr = ptr;
			printf("CORE %d\n", core);
			printf("\tChannel = %d\n", txcal_pwr_tssi_ptr->channel);
			printf("Starting Power = %d\n", txcal_pwr_tssi_ptr->pwr_start[core]);
			printf("Num of Entries = %d\n", txcal_pwr_tssi_ptr->num_entries[core]);
			printf("TSSI values:\n");
			for (i = 0; i < txcal_pwr_tssi_ptr->num_entries[core]; i++)
				printf("%d\n", txcal_pwr_tssi_ptr->tssi[core][i]);
		}

	} else {

		txcal_tssi->version = TXCAL_IOVAR_VERSION;
		txcal_tssi->channel = channel;
		txcal_tssi->ofdm = mode;
		if ((err = wlu_var_getbuf(wl, cmd->name, txcal_tssi, buf_size, &ptr)) < 0)
			goto fail;

		/* Current copy form fw */
		txcal_tssi_old = (wl_txcal_power_tssi_ncore_t *)ptr;

		if (txcal_tssi_old->version != TXCAL_IOVAR_VERSION) {
			printf("version %d unsupported\n", txcal_tssi_old->version);
			err = BCME_UNSUPPORTED;
			goto fail;
		}
		/* support for firmware with new txcal structures */
		/* check for max core support from dongle */
		if (core > txcal_tssi_old->num_core - 1) {
			printf("Dongle supports only %d  cores\n"
				"Allowed range 0 - %d\n", txcal_tssi_old->num_core,
				txcal_tssi_old->num_core - 1);
			err = BCME_USAGE_ERROR;
			goto fail;
		}

		memcpy(txcal_tssi, txcal_tssi_old, buf_size);

		/* Update user input values */
		txcal_tssi->channel = channel;
		txcal_tssi->set_core = core;
		txcal_tssi->ofdm = mode;

		/* Move to requested core */
		per_core = txcal_tssi->tssi_percore;
		per_core += core;

		/* Update per core info */
		per_core->pwr_start = pwr_start;
		per_core->num_entries = num_entries;

		if (*++argv) { /* Set */
			memset(per_core->tssi, 0, MAX_NUM_PWR_STEP * sizeof(per_core->tssi[0]));
			i = 0;
			do {
				if (i >= MAX_NUM_PWR_STEP) {
					printf("Entries exceeded max allowed\n");
					err = -1;
					goto fail;
				}
				per_core->tssi[i] = strtoul(*argv, NULL, 0);
				i++;
			} while (*++argv);
			if (i != num_entries) {
				printf("Incorrect Number of Entries. Expected %d, Entered %d\n",
					num_entries, i);
				err = -1;
				goto fail;
			}
			txcal_tssi->gen_tbl = 0;
			txcal_tssi->version = TXCAL_IOVAR_VERSION;
			if ((err = wlu_var_setbuf(wl, cmd->name, txcal_tssi,
			        buf_size)) < 0)
				goto fail;
		} else { /* Generate */
			txcal_tssi->gen_tbl = 1;
			txcal_tssi->version = TXCAL_IOVAR_VERSION;
			txcal_tssi->channel = channel;
			err = wlu_var_setbuf(wl, cmd->name, txcal_tssi, buf_size);

			txcal_tssi->version = TXCAL_IOVAR_VERSION;
			txcal_tssi->channel = channel;

			if ((err = wlu_var_getbuf(wl, cmd->name, txcal_tssi, buf_size, &ptr)) < 0)
				goto fail;

			txcal_tssi = (wl_txcal_power_tssi_ncore_t *)ptr;

			/* Move to requested core */
			per_core = txcal_tssi->tssi_percore;
			per_core += core;

			printf("CORE %d\n", core);
			printf("\tChannel = %d\n", txcal_tssi->channel);
			if (txcal_tssi->ofdm)
				printf("\tMode = OFDM\n");
			else
				printf("\tMode = BPHY\n");
			printf("Starting Power = %d\n", per_core->pwr_start);
			printf("Num of Entries = %d\n", per_core->num_entries);
			printf("TSSI values:\n");
			for (i = 0; i < per_core->num_entries; i++)
				printf("%d\n", per_core->tssi[i]);
		}
	}

fail:
	if (bufl)
		free(bufl);
	return err;
}

static int
wl_olpc_anchoridx(void *wl, cmd_t *cmd, char **argv)
{
	wl_txcal_power_tssi_old_t txcal_pwr_tssi;
	wl_txcal_power_tssi_old_t *txcal_pwr_tssi_ptr;
	wl_olpc_pwr_t *olpc_pwr_ptr, olpc_pwr;
	void *ptr = NULL;
	int err = 0;
	int version_err = BCME_OK;
	uint8 core = 0;
	uint8 channel = 0;
	int16 tempsense = 0;
	uint8 olpc_idx = 0;
	uint16 buf_size = sizeof(wl_olpc_pwr_t);
	if (!(*++argv)) {
		return BCME_USAGE_ERROR;
	}
	core = strtoul(*argv, NULL, 0);
	if (!(*++argv)) {
		return BCME_USAGE_ERROR;
	}
	channel = strtoul(*argv, NULL, 0);
	olpc_pwr_ptr = &olpc_pwr;
	olpc_pwr_ptr->core = core;
	olpc_pwr_ptr->channel = channel;
	olpc_pwr_ptr->version = TXCAL_IOVAR_VERSION;

	if (!(*++argv)) {		/* Get */
		version_err = wlu_var_getbuf_sm(wl, "txcal_ver", NULL, 0, &ptr);
		if ((version_err != BCME_OK) || (*(int*)ptr == 0)) {
			/* support for firmware with old txcal structures */
			if ((err = wlu_var_getbuf_med(wl, cmd->name, &channel,
				sizeof(uint8), &ptr)) < 0)
				 return err;
			txcal_pwr_tssi_ptr = ptr;
			printf("CORE %d\n", core);
			printf("\tChannel = %d\n", txcal_pwr_tssi_ptr->channel);
			printf("\tTemperature = %d\n", txcal_pwr_tssi_ptr->tempsense[core]);
			printf("\tTx pwr idx at anchor power is %d\n",
				txcal_pwr_tssi_ptr->pwr_start_idx[core]);
			return err;
		} else {
			if ((err = wlu_var_getbuf_sm(wl, cmd->name, olpc_pwr_ptr,
				buf_size, &ptr)) < 0)
				return err;
			olpc_pwr_ptr = (wl_olpc_pwr_t *)ptr;
			/* Checking for txcal version */
			if (olpc_pwr_ptr->version != TXCAL_IOVAR_VERSION) {
				printf("version %d unsupported\n", olpc_pwr_ptr->version);
				err = BCME_UNSUPPORTED;
				return err;
			}
			/* support for firmware with new txcal structures */
			printf("CORE %d\n", core);
			printf("\tChannel = %d\n", olpc_pwr_ptr->channel);
			printf("\tTemperature = %d\n", olpc_pwr_ptr->tempsense);
			printf("\tTx pwr idx at anchor power is %d\n",
				olpc_pwr_ptr->olpc_idx);
			return err;
		}
	} else {
		olpc_idx = strtoul(*argv, NULL, 0);
	}
	if (!(*++argv))
		return BCME_USAGE_ERROR;

	tempsense = strtoul(*argv, NULL, 0);

	if (*++argv)
		return BCME_USAGE_ERROR;

	version_err = wlu_var_getbuf_sm(wl, "txcal_ver", NULL, 0, &ptr);
	if ((version_err != BCME_OK) || (*(int*)ptr == 0)) {
		/* support for firmware with old txcal structures */
		if ((err = wlu_var_getbuf_med(wl, cmd->name, &channel, sizeof(uint8), &ptr)) < 0)
			return err;
		txcal_pwr_tssi_ptr = ptr;
		txcal_pwr_tssi = *txcal_pwr_tssi_ptr;
		txcal_pwr_tssi.channel = channel;
		txcal_pwr_tssi.tempsense[core] = tempsense;
		txcal_pwr_tssi.set_core = core;
		txcal_pwr_tssi.pwr_start_idx[core] = olpc_idx;
		if ((err = wlu_var_setbuf(wl, cmd->name, &txcal_pwr_tssi,
			sizeof(txcal_pwr_tssi))) < 0)
			return err;
	} else {
		/* Checking for txcal version */
		if ((err = wlu_var_getbuf_sm(wl, cmd->name, olpc_pwr_ptr, buf_size, &ptr)) < 0)
			return err;
		txcal_pwr_tssi_ptr = ptr;
		if (olpc_pwr_ptr->version != TXCAL_IOVAR_VERSION) {
			printf("version %d unsupported\n", olpc_pwr_ptr->version);
			err = BCME_UNSUPPORTED;
			return err;
		}
	    /* support for firmware with new txcal structures */
		olpc_pwr_ptr = &olpc_pwr;
		olpc_pwr_ptr->channel = channel;
		olpc_pwr_ptr->tempsense = tempsense;
		olpc_pwr_ptr->core = core;
		olpc_pwr_ptr->olpc_idx = olpc_idx;
		olpc_pwr_ptr->version = TXCAL_IOVAR_VERSION;

		if ((err = wlu_var_setbuf_sm(wl, cmd->name, olpc_pwr_ptr, buf_size)) < 0)
			return err;
	}
	return err;
}

static int
wl_read_estpwrlut(void *wl, cmd_t *cmd, char **argv)
{
	uint16 *estpwrlut;
	void *ptr = NULL;
	int err;
	uint8 i;
	int val;
	char* endptr = NULL;

	argv++;

	if (!*argv)
		return BCME_USAGE_ERROR;

	val = htod32(strtol(*argv, &endptr, 0));
	if (*endptr != '\0') {
		/* not all the value string was parsed by strtol */
		printf("set: error parsing value \"%s\" as an integer\n", *argv);
		return BCME_USAGE_ERROR;
	}

	if ((err = wlu_var_getbuf_med(wl, cmd->name, &val, sizeof(val), &ptr)) < 0)
		return err;
	estpwrlut = ptr;
	printf("ESTPWR LUT FOR CORE %d\n", val);
	for (i = 0; i < 128; i++)
		/* this change is to print out the estpwrlut correctly
		 * even the table width is expanded to 24bits
		 */
		printf("0x%x\n", estpwrlut[i]);
	return err;
}

static int
wl_olpc_offset(void *wl, cmd_t *cmd, char **argv)
{
	void *ptr = NULL;
	int err = 0;
	int8 olpc_offset[5];
	int8 *olpc_offset_ptr;
	uint8 i = 0;

	if (!(*++argv)) {
		if ((err = wlu_var_getbuf_med(wl, cmd->name, NULL, 0, &ptr)) < 0) {
			return err;
		}
		olpc_offset_ptr = ptr;
		printf("OLPC offset for 2G: %d\n", olpc_offset_ptr[0]);
		printf("OLPC offset for 5G low/mid/high/x1: %d %d %d %d\n", olpc_offset_ptr[1],
		       olpc_offset_ptr[2], olpc_offset_ptr[3], olpc_offset_ptr[4]);
	} else {
		do {
			if (i > 4) {
				return BCME_USAGE_ERROR;
			}

			olpc_offset[i] = strtol(*argv, NULL, 0);
			i++;
		} while (*++argv);

		/* Expect 5 entries */
		if (i != 5) {
			return BCME_USAGE_ERROR;
		}

		if ((err = wlu_var_setbuf(wl, cmd->name, olpc_offset, 5*sizeof(int8))) < 0) {
			printf("Unable to set olpc_offsets.\n");
			return BCME_ERROR;
		}
	}
	return err;
}

#define FILE_NAME_LEN_MAX 50
/*
* Base file name length.
* strlen("radio_dump.txt") = 14
*/
#define BASE_FILE_NAME_LEN 14
#define HEADER_LEN_MAX (FILE_NAME_LEN_MAX - BASE_FILE_NAME_LEN)

static int
wl_dbg_regval(void *wl, cmd_t *cmd, char **argv)
{
	char *buff = NULL;
	char *ptr = NULL;
	char *tmp_buffer = NULL;
	char *tmp_buffer_iter = NULL;
	uint tmp_buffer_space_avail = 0;
	char *prefix = NULL;

	/* Add 1 byte for null termiantion. */
	char file_name[FILE_NAME_LEN_MAX + 1];
	FILE *fptr = NULL;
	int err = BCME_OK;
	wl_regval_capture_args_t *capture_args;
	uint32 capture_args_size = 0;
	uint8 dump_type;
	int types [] = {WLC_REGVAL_DUMP_PHYREG, WLC_REGVAL_DUMP_RADREG};
	int len = ARRAYSIZE(types);
	int i;
	int char_count = 0;
	uint num_chars_to_write = 0;
	uint num_chars_written = 0;

	memset(file_name, 0, FILE_NAME_LEN_MAX);
	capture_args_size = sizeof(*capture_args);

	for (i = 0; i < len; i++) {
		dump_type = types[i];
		wlu_iovar_setint(wl, cmd->name, dump_type);
		if (argv[1]) {
			prefix = argv[1];
			char_count = snprintf(file_name,
				FILE_NAME_LEN_MAX, "%s_", prefix);
			if (char_count < 0) {
				printf("Error while generating the output file.\n");
				return BCME_ERROR;
			} else if (char_count >= HEADER_LEN_MAX) {
				printf("ERROR: file name too long.\n");
				printf("Max allowed len: %d\n", (HEADER_LEN_MAX - 2));
				return BCME_USAGE_ERROR;
			}
		}

		if (dump_type == WLC_REGVAL_DUMP_PHYREG) {
			strlcat_s(file_name, "phy_dump.txt", sizeof(file_name));
		} else {
			strlcat_s(file_name, "radio_dump.txt", sizeof(file_name));
		}

		fptr = fopen(file_name, "w");
		if (fptr == NULL) {
			printf("Error: unable to open file: %s\n", file_name);
			return BCME_NORESOURCE;
		}

		buff = calloc(PHYREGVAL_CAPTURE_BUFFER_LEN + capture_args_size, sizeof(*buff));
		tmp_buffer = calloc(WL_DUMP_BUF_LEN, sizeof(*tmp_buffer));
		if ((buff == NULL) || (tmp_buffer == NULL)) {
			if (buff != NULL) {
				free(buff);
			}
			if (tmp_buffer != NULL) {
				free(tmp_buffer);
			}
			fclose(fptr);
			return BCME_NOMEM;
		} else {
			tmp_buffer_iter = tmp_buffer;
			tmp_buffer_space_avail = WL_DUMP_BUF_LEN;
		}

		do {
			if ((err = wlu_iovar_getbuf(wl, cmd->name,
				buff, 0, buff,
				PHYREGVAL_CAPTURE_BUFFER_LEN + capture_args_size)) < 0)
			{
				fclose(fptr);
				free(buff);
				free(tmp_buffer);
				goto exit;
			}

			/* Extract the header. */
			capture_args = (wl_regval_capture_args_t *) buff;

			/* Extract the data. */
			ptr = (buff + capture_args_size);

			/* Check if enough space is available for print. */
			if (tmp_buffer_space_avail < strlen(ptr)) {
				/* Breakout if the available buffer space won't fit the data. */
				printf("ERROR: No more buffer space available for print.\n");
				break;
			}
			char_count = sprintf(tmp_buffer_iter, "%s", ptr);
			tmp_buffer_iter += char_count;

			/* Reduce the available buffer space by num char printed. */
			tmp_buffer_space_avail -= char_count;
		} while (capture_args->control_flag == WLC_REGVAL_MORE_DATA);

		num_chars_to_write = tmp_buffer_iter - tmp_buffer;
		num_chars_written = fwrite(tmp_buffer,
			sizeof(*tmp_buffer), num_chars_to_write, fptr);

		if (num_chars_written != num_chars_to_write) {
			/* IO error. Cleanup and exit. */
			fclose(fptr);
			free(buff);
			free(tmp_buffer);
			printf("Error writing %d bytes to file %s\n",
				num_chars_to_write, file_name);
			err = BCME_ERROR;
		}

		if (err) {
			break;
		}

		fclose(fptr);
		free(buff);
		free(tmp_buffer);
		memset(file_name, 0, FILE_NAME_LEN_MAX);
	} /* End for */

exit:
	return err;
}

#ifdef WL_EAP_NOISE_MEASUREMENTS
static int
wl_phy_noise_bias_iov(void *wl, cmd_t *cmd, char **argv,
	wl_phynoisebias_band_t band, wl_phynoisebias_gain_t gain)
{
	uint argc;
	char *endptr;
	int err = BCME_OK;
	wl_phynoisebias_iov_t nb, *pnb;
	int i;
	/* To reduce redundency in phy code, override each specific
	 * phy noise bias command name (e.g., phynoisebias2ghi) with a generic
	 * IOVAR command name (_phynoisebias), distiguished by 'band' parameter
	 */
	static const char * const ioctl_name = "_phynoisebias";

	UNUSED_PARAMETER(cmd);
	for (argc = 0; argv[argc]; argc++);
	argc--;

	if (argc == 0) {  /* Get */
		/* request offsets used by this band */
		nb.band = band;
		nb.gain	= gain;
		pnb = &nb;
		/* On 'Gets', dB_offsets are filled in by phy driver, but flagged here
		 * as 'uninitialized error' by Coverity
		 */
		bzero(&nb.dB_offsets, sizeof(nb.dB_offsets));

		err = wlu_iovar_getbuf(wl, ioctl_name, &nb, sizeof(wl_phynoisebias_iov_t),
			buf, WLC_IOCTL_MAXLEN);
		if (err == BCME_OK) {
			/* Support both old and new versions (single and four UNII values) */
			pnb = (wl_phynoisebias_iov_t *)buf;
			/* Check max biases, f(band) */
			switch (band) {
			default:
			case WL_PHY_NB_2G:
				pnb->dB_offsets.count = WL_MAX_NOISEBIASES_2G;
				break;
			case WL_PHY_NB_5G: /* Fall through */
			case WL_PHY_NB_5G_RADAR:
				/* 4 UNII bands in 5G */
				if (pnb->dB_offsets.count > WL_MAX_NOISEBIASES_5G) {
					pnb->dB_offsets.count = WL_MAX_NOISEBIASES_5G;
				}
				break;
			case WL_PHY_NB_6G:
				/* 4 UNII bands in 6G, but a granularity of 7 biases, f(freq) */
				if (pnb->dB_offsets.count > WL_MAX_NOISEBIASES_6G) {
					pnb->dB_offsets.count = WL_MAX_NOISEBIASES_6G;
				}
				break;
			}
			/* Check min biases. If bias not yet set, report it as zero (disabled) */
			if (pnb->dB_offsets.count < 1) {
					pnb->dB_offsets.count = 1;
					pnb->dB_offsets.dBs[0] = 0;
			}
			/* Dump the array of noise bias settings for this band */
			for (i = 0; (i < pnb->dB_offsets.count) && (i < WL_NUM_NOISE_BIASES); i++) {
				printf("%d ", pnb->dB_offsets.dBs[i]);
			}
			printf("\n");
		}
	} else { /* Set */
		nb.band = band;
		nb.gain	= gain;
		nb.dB_offsets.count = 0;
		if (argc <= WL_NUM_NOISE_BIASES) {
			uint i;
			for (i = 1; i <= argc; i++) {
				nb.dB_offsets.count = i;
				nb.dB_offsets.dBs[i-1] = (int8)strtol(argv[i], &endptr, 0);
				// mixed args?
				if (*endptr != '\0') {
					err = BCME_USAGE_ERROR;
					break;
				}
			} /* for */
		} else {
			err = BCME_USAGE_ERROR;
		}

		if (err == BCME_USAGE_ERROR) {
			printf("Error: Bad set parameter count. Vaild range:\n"
				"\t2G: 1\n\t5G: 1-%d\n\t6G: 1-%d\n", WL_MAX_NOISEBIASES_5G,
				WL_MAX_NOISEBIASES_6G);
		} else {
			err = wlu_iovar_setbuf(wl, ioctl_name, &nb, sizeof(wl_phynoisebias_iov_t),
					buf, WLC_IOCTL_MAXLEN);
		}
	}  /* Set */
	return err;
}

static int
wl_phy_noise_bias_2glo(void *wl, cmd_t *cmd, char **argv)
{
	return wl_phy_noise_bias_iov(wl, cmd, argv,
		WL_PHY_NB_2G, WL_PHY_NB_GAIN_LO);
}

static int
wl_phy_noise_bias_2ghi(void *wl, cmd_t *cmd, char **argv)
{
	return wl_phy_noise_bias_iov(wl, cmd, argv,
		WL_PHY_NB_2G, WL_PHY_NB_GAIN_HI);
}

static int
wl_phy_noise_bias_5glo(void *wl, cmd_t *cmd, char **argv)
{
	return wl_phy_noise_bias_iov(wl, cmd, argv,
		WL_PHY_NB_5G, WL_PHY_NB_GAIN_LO);
}

static int
wl_phy_noise_bias_5ghi(void *wl, cmd_t *cmd, char **argv)
{
	return wl_phy_noise_bias_iov(wl, cmd, argv,
		WL_PHY_NB_5G, WL_PHY_NB_GAIN_HI);
}

static int
wl_phy_noise_bias_5g_radar_lo(void *wl, cmd_t *cmd, char **argv)
{
	return wl_phy_noise_bias_iov(wl, cmd, argv,
		WL_PHY_NB_5G_RADAR, WL_PHY_NB_GAIN_LO);
}

static int
wl_phy_noise_bias_5g_radar_hi(void *wl, cmd_t *cmd, char **argv)
{
	return wl_phy_noise_bias_iov(wl, cmd, argv,
		WL_PHY_NB_5G_RADAR, WL_PHY_NB_GAIN_HI);
}

static int
wl_phy_noise_bias_6glo(void *wl, cmd_t *cmd, char **argv)
{
	return wl_phy_noise_bias_iov(wl, cmd, argv,
		WL_PHY_NB_6G, WL_PHY_NB_GAIN_LO);
}

static int
wl_phy_noise_bias_6ghi(void *wl, cmd_t *cmd, char **argv)
{
	return wl_phy_noise_bias_iov(wl, cmd, argv,
		WL_PHY_NB_6G, WL_PHY_NB_GAIN_HI);
}
#endif /* WL_EAP_NOISE_MEASUREMENTS */

#if defined(BCMDBG)
/* wl_phy_refresh_eap947623_files
 * Debug command to create example 'phy refresh' nvram coefficient files for BCM947623EAPL2526
 * boards. The canned nvram-formatted data is writen to files in /tmp/
 * Serves as test function for 'phy refresh' and customer example.
*/
static int
wl_phy_refresh_eap947623_files(void *wl, cmd_t *cmd, char **argv)
{
	int err = BCME_OK;
	int i, j, max;
	size_t len, fsize;
	char *n;
	FILE *fp;
	const char *p;
	static const char refresh_nvram_1[] =  /* 947623EAPL2526 original data */
		"rxgainerr2ga0=0\0"
		"rxgainerr2ga1=2\0"
		"rxgainerr5ga0=-2,0,0,2\0"
		"rxgainerr5ga1=0,2,0,0\0"
		"pa2ga0=0x1acb,0xe27a,0xfd9c,0x458a\0"
		"pa2ga1=0x1bbb,0xddb7,0xffc2,0x4b2e\0"
		"pa2ga2=0x0,0x0,0x0,0x0\0"
		"pa2ga3=0x0,0x0,0x0,0x0\0"
		"pa2g20ccka0=0x20f9,0xcd65,0x0,0x1fec\0"
		"pa2g20ccka1=0x2081,0xceb7,0x0,0x1d2c\0"
		"pa2g20ccka2=0x0,0x0,0x0,0x0\0"
		"pa2g20ccka3=0x0,0x0,0x0,0x0\0"
		"pa2g40a0=0x1de3,0xd98d,0xfe5d,0x395a\0"
		"pa2g40a1=0x1d56,0xdd89,0xfdb5,0x467f\0"
		"pa2g40a2=0x0,0x0,0x0,0x0\0"
		"pa2g40a3=0x0,0x0,0x0,0x0\0"
		"pa5ga0=0x21d8,0xc0fe,0xfec8,0x0,0x213a,0xc222,0x0,0x1a03,"
		"0x1f7b,0xc388,0x0,0x0,0x1efc,0xc5f3,0x0,0x2cc,0x1f28,0xc749,0x0,0x0\0"
		"pa5ga1=0x2243,0xbefe,0xfe3f,0x0,0x21a3,0xc287,0xfdab,0x760,0x2018,"
		"0xc1a1,0xffff,0xbb3,0x1ffb,0xc331,0x0,0x0,0x1fdf,0xc4ac,0x0,0x0\0"
		"pa5ga2=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,"
		"0x0,0x0,0x0,0x0\0"
		"pa5ga3=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,"
		"0x0,0x0,0x0,0x0\0"
		"pa5g40a0=0x22f9,0xc1f3,0xfdce,0x170e,0x2288,0xc2fe,0xfde2,0x186c,"
		"0x21c9,0xbecb,0x0,"
		"0x0,0x2181,0xc0ef,0x0,0x2c1,0x2134,0xc2b8,0x0,0x0\0"
		"pa5g40a1=0x2308,0xc216,0xfd06,0x21f0,0x237b,0xbf0e,0xff82,0x33ff,0x229a,"
		"0xbbc3,0x0,0x0,0x226d,0xbe2f,0xffff,0x361,0x2249,0xbf88,0x0,0x0\0"
		"pa5g40a2=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,"
		"0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5g40a3=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,"
		"0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5g80a0=0x22e3,0xbe72,0xffa7,0x139c,0x224a,0xbfef,0xff73,0x1464,"
		"0x20f2,0xc0e9,0x0,0x396,0x2078,0xc1ee,0x0,0x0,0x2045,0xc485,0xfffa,0x388\0"
		"pa5g80a1=0x227b,0xc293,0xfbcb,0x0,0x21ea,0xc7d4,0xf996,0x0,0x21ac,"
		"0xbd72,0x0,0x0,0x2162,0xbe68,0x0,0xd,0x214f,0xc100,0x0,0x0\0"
		"pa5g80a2=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,"
		"0x0,0x0,0x0,0x0,0x0\0"
		"pa5g80a3=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,"
		"0x0,0x0,0x0,0x0,0x0\0"
		"pa5g160a0=0x20ff,0xcf85,0xf71f,0x0,0x201c,0xcf85,0xf71f,0x0,0x2125"
		",0xbf7d,0x0,0x0,0x20e2,0xc42c,0x0,0x12da\0"
		"pa5g160a1=0x2154,0xcd67,0xf6e4,0x0,0x21b5,0xcd67,0xf6e4,0x0,0x21bf,"
		"0xbd43,0x0,0xb0c,0x2224,0xbf71,0x0,0x0\0"
		"pa5g160a2=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5g160a3=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gexta0=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gexta1=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gexta2=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gexta3=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gext40a0=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gext40a1=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gext40a2=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gext40a3=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gext80a0=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gext80a1=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gext80a2=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gext80a3=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gext160a0=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gext160a1=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gext160a2=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gext160a3=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0";
	static const char refresh_nvram_2[] =  /* 947623EAPL2526 fake data */
		"rxgainerr2ga0=1\0"
		"rxgainerr2ga1=2\0"
		"rxgainerr5ga0=3,3,3,3\0"
		"rxgainerr5ga1=4,5,6,7\0"
		"pa2ga0=0x1aff,0xe27a,0xfd9c,0x45ff\0"
		"pa2ga1=0x1bff,0xddb7,0xffc2,0x4bff\0"
		"pa2ga2=0xf,0x0,0x0,0xd\0"
		"pa2ga3=0xe,0x0,0x0,0xe\0"
		"pa2g20ccka0=0x20ff,0xcd65,0x0,0x1fec\0"
		"pa2g20ccka1=0x20fe,0xceb7,0x0,0x1d2c\0"
		"pa2g20ccka2=0xc,0x0,0x0,0x0\0"
		"pa2g20ccka3=0xd,0x0,0x0,0x0\0"
		"pa2g40a0=0x1dff,0xd98d,0xfe5d,0x395a\0"
		"pa2g40a1=0x1dfe,0xdd89,0xfdb5,0x467f\0"
		"pa2g40a2=0xc,0x0,0x0,0x0\0"
		"pa2g40a3=0xc,0x0,0x0,0x0\0"
		"pa5ga0=0x21ff,0xc0fe,0xfec8,0x0,0x213a,0xc222,0x0,0x1a03,0x1f7b,"
		"0xc388,0x0,0x0,0x1efc,0xc5f3,0x0,0x2cc,0x1f28,0xc749,0x0,0x0\0"
		"pa5ga1=0x22ff,0xbefe,0xfe3f,0x0,0x21a3,0xc287,0xfdab,0x760,0x2018,"
		"0xc1a1,0xffff,0xbb3,0x1ffb,0xc331,0x0,0x0,0x1fdf,0xc4ac,0x0,0x0\0"
		"pa5ga2=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,"
		"0x0,0x0,0x0,0x0,0x0\0"
		"pa5ga3=0xa,0xb,0xc,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,"
		"0x0,0x0,0x1,0x2,0x3\0"
		"pa5g40a0=0x22ee,0xc1f3,0xfdce,0x170e,0x2288,0xc2fe,0xfde2,0x186c,"
		"0x21c9,0xbecb,0x0,0x0,0x2181,0xc0ef,0x0,0x2c1,0x2134,0xc2b8,0x0,0x0\0"
		"pa5g40a1=0x23ee,0xc216,0xfd06,0x21f0,0x237b,0xbf0e,0xff82,0x33ff,"
		"0x229a,0xbbc3,0x0,0x0,0x226d,0xbe2f,0xffff,0x361,0x2249,0xbf88,0x0,0x0\0"
		"pa5g40a2=0x0,0xe,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,"
		"0x0,0x0,0x0,0x0\0"
		"pa5g40a3=0x0,0xe,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,"
		"0x0,0x0,0x0,0x0\0"
		"pa5g80a0=0x22ee,0xbe72,0xffa7,0x139c,0x224a,0xbfef,0xff73,0x1464,0x20f2,"
		"0xc0e9,0x0,0x396,0x2078,0xc1ee,0x0,0x0,0x2045,0xc485,0xfffa,0x388\0"
		"pa5g80a1=0x22ee,0xc293,0xfbcb,0x0,0x21ea,0xc7d4,0xf996,0x0,0x21ac,"
		"0xbd72,0x0,0x0,0x2162,0xbe68,0x0,0xd,0x214f,0xc100,0x0,0x0\0"
		"pa5g80a2=0x0,0xa,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,"
		"0x0,0x0,0x0,0x0\0"
		"pa5g80a3=0x0,0xa,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,"
		"0x0,0x0,0x0,0x0\0"
		"pa5g160a0=0x20dd,0xcf85,0xf71f,0x0,0x201c,0xcf85,0xf71f,0x0,0x2125,0xbf7d,"
		"0x0,0x0,0x20e2,0xc42c,0x0,0x12da\0"
		"pa5g160a1=0x21dd,0xcd67,0xf6e4,0x0,0x21b5,0xcd67,0xf6e4,0x0,0x21bf,"
		"0xbd43,0x0,0xb0c,0x2224,0xbf71,0x0,0x0\0"
		"pa5g160a2=0x0,0xd,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5g160a3=0x0,0xd,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gexta0=0x1,0xd,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gexta1=0x2,0xd,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gexta2=0x3,0xd,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gexta3=0x4,0xd,0x0,0x0,0x0,0x0,0x0,0x0\0"
		"pa5gext40a0=0x5,0x0,0x0,0x0,0x0,0x0,0xc,0x0\0"
		"pa5gext40a1=0x6,0x0,0x0,0x0,0x0,0x0,0xc,0x0\0"
		"pa5gext40a2=0x7,0x0,0x0,0x0,0x0,0x0,0xc,0x0\0"
		"pa5gext40a3=0x8,0x0,0x0,0x0,0x0,0x0,0xc,0x0\0"
		"pa5gext80a0=0x9,0x0,0x0,0x0,0x0,0x0,0xc,0x0\0"
		"pa5gext80a1=0xa,0x0,0x0,0x0,0x0,0x0,0xc,0x0\0"
		"pa5gext80a2=0xb,0x0,0x0,0x0,0x0,0x0,0xc,0x0\0"
		"pa5gext80a3=0xc,0x0,0x0,0x0,0x0,0x0,0xc,0x0\0"
		"pa5gext160a0=0xd,0x0,0x0,0x0,0xb,0x0,0x0,0x0,0x0,0x0,0x0,0x6\0"
		"pa5gext160a1=0xe,0x0,0x0,0x0,0xb,0x0,0x0,0x0,0x0,0x0,0x0,0x7\0"
		"pa5gext160a2=0xf,0x0,0x0,0x0,0xb,0x0,0x0,0x0,0x0,0x0,0x0,0x8\0"
		"pa5gext160a3=0x1,0x0,0x0,0x0,0xb,0x0,0x0,0x0,0x0,0x0,0x0,0x9\0";

	UNUSED_PARAMETER(wl);
	UNUSED_PARAMETER(cmd);
	UNUSED_PARAMETER(argv);
	// create 2 files, refresh#1 and refresh#2
	for (j = 1; j <= 2; j++) {
		if (j == 1) {
			p = (const char *)refresh_nvram_1;
			n = "/tmp/refresh1";
		} else {
			p = (const char *)refresh_nvram_2;
			n = "/tmp/refresh2";
		}

		// count the real length
		len = 0;
		for (i = 0, max = WLC_IOCTL_MAXLEN; i < max; i++) {
			if ((p[i] == '\0') && (p[i+1] == '\0')) {
				len += 2;
				break;
			}
			len ++;
		}  // for i

		// write it
		printf("Writing file '%s' length %d\n", n, (int)len);
		fp = fopen(n, "wb");
		if (fp == NULL) {
			printf("Error opening file '%s'\n", n);
			return BCME_ERROR;
		}
		fsize = fwrite((const void *)p, sizeof(char), len, fp);
		fclose(fp);
		if (fsize > 0) {
			printf("Wrote file '%s' length %d\n", n, (int)fsize);
		} else {
			printf("Error writing file '%s' (%d)\n", n, (int)fsize);
			err = BCME_ERROR;
			break;
		}
	} // for j
	return err;
}
#endif

static int
wl_phy_refresh_file(void *wl, cmd_t *cmd, char **argv)
{
	uint argc;
	int err = BCME_OK;

	for (argc = 0; argv[argc]; argc++);
	argc--;

	if (argc == 0) {  /* Get */
		err = BCME_USAGE_ERROR;
	} else { /* Set */
		int len = strnlen(argv[1], WLC_IOCTL_SMLEN-1);
		char filename[WLC_IOCTL_SMLEN];
		strncpy(filename, argv[1], WLC_IOCTL_SMLEN-1);
		filename[len] = 0;
		err = wlu_iovar_setbuf(wl, cmd->name, filename, len, buf, WLC_IOCTL_MAXLEN);
	}  /* Set */
	return err;
}

static int
wl_phy_refresh(void *wl, cmd_t *cmd, char **argv)
{
	uint argc;
	int err = BCME_OK;
	int i;
	/* Dongle builds use the "RFRESH" HME buffer defiend as 8k.
	  * See bcmhme.h:PHYREFRESH_HME_BYTES
	  * Set same buffer limit here.
	  */
	int max_buf_size = WLC_IOCTL_MAXLEN/2;

	for (argc = 0; argv[argc]; argc++);
	argc--;

	if (argc == 0) {  /* Get */
		err = BCME_USAGE_ERROR;
	} else { /* Set */
		uint8 *data = calloc(max_buf_size, sizeof(uint8));
		if (data == NULL) {
			err = BCME_NOMEM;
		} else {
			/* phy_refresh input is semicolon-terminated parameter
			 * strings, including the last parameter:
			 *  [parameter1=0x1f;parameter2=5;]
			 * Driver expects a traditional nvram param array of
			 * null-terminated ascii strings, closing the buffer
			 * with a second null (double-null terminated):
			 *  [parameter1=0x1f\0parameter2=5\0\0]
			 */
			for (i = 0; i < (max_buf_size-2); i++) {
				data[i] = (unsigned char)argv[1][i];
				if (data[i] == ';') {
					data[i] = '\0';
					data[i+1] = '\0';
				} else if (data[i] == '\0') {
					data[++i] = '\0';
					break;
				}
			}
			/* Pass buffer to phy driver */
			err = wlu_iovar_setbuf(wl, cmd->name, data, i, buf, max_buf_size);
			free(data);
		}
	}  /* Set */
	return err;
}

static int
wl_phy_txshaper_noop(void *wl, cmd_t *cmd, char **argv)
{
	int err = BCME_OK;
	miniopt_t to;
	int32 val;
	int32 args[2];
	char *endptr;
	int32 rate_group = -1;
	char *val_str = NULL;

	/* Skip command name */
	argv++;

	miniopt_init(&to, "wl_phy_txshaper_noop", "h", TRUE);
	while ((err = miniopt(&to, argv)) != -1) {
		if (err == 1) {
			return BCME_USAGE_ERROR;
		}

		if (to.positional) {
			val_str = to.valstr;
			argv += to.consumed;
			continue;
		}

		argv += to.consumed;

		if (to.opt == 'h' || !strcmp(to.key, "help")) {
			return BCME_USAGE_ERROR;
		} else if (to.opt == 'r' || !strcmp(to.key, "rate")) {
			if (!to.good_int) {
				if (!bcmstrnicmp(to.valstr, "hr", 2)) {
					rate_group = 0;
				} else if (!bcmstrnicmp(to.valstr, "mr", 2)) {
					rate_group = 1;
				} else if (!bcmstrnicmp(to.valstr, "lr", 2)) {
					rate_group = 2;
				} else if (!bcmstrnicmp(to.valstr, "dot11b", 6) ||
				           !bcmstrnicmp(to.valstr, "11b", 3)) {
					rate_group = 3;
				} else if (!bcmstrnicmp(to.valstr, "vhr", 3)) {
					rate_group = 4;
				} else {
					fprintf(stderr, "Invalid rate group: %s\n", to.valstr);
					return BCME_BADARG;
				}
			} else {
				if (to.val == 2) rate_group = 0;
				else if (to.val == 0) rate_group = 2;
				else rate_group = to.val;
			}
		} else {
			fprintf(stderr, "unrecognized option: %s\n", to.key);
			return BCME_USAGE_ERROR;
		}
	}

	if (!val_str) {
		if (rate_group < 0) {
			rate_group = 2; // Default to LR
		}
		args[0] = htod32(rate_group);
		if ((err = wlu_iovar_getbuf(wl, cmd->name, &args[0], sizeof(int32), buf,
		                            WLC_IOCTL_MAXLEN)) < 0) {
			return err;
		}
		val = dtoh32(*(int32 *)buf);
		printf("txshaper_noop rate group %d: %d\n", rate_group, val);
		return BCME_OK;
	}

	val = strtol(val_str, &endptr, 0);
	if (*endptr != '\0') {
		return BCME_USAGE_ERROR;
	}

	args[0] = htod32(val);
	args[1] = htod32(rate_group);

	err = wlu_iovar_setbuf(wl, cmd->name, args, 2 * sizeof(int32), buf, WLC_IOCTL_MAXLEN);
	return err;
}

static int
wl_phy_txshaper_two_sided(void *wl, cmd_t *cmd, char **argv)
{
	int err = BCME_OK;
	miniopt_t to;
	int32 val;
	char *endptr;
	char *val_str = NULL;

	/* Skip command name */
	argv++;

	miniopt_init(&to, "wl_phy_txshaper_two_sided", "h", TRUE);
	while ((err = miniopt(&to, argv)) != -1) {
		if (err == 1) {
			return BCME_USAGE_ERROR;
		}

		if (to.positional) {
			val_str = to.valstr;
			argv += to.consumed;
			continue;
		}

		argv += to.consumed;

		if (to.opt == 'h' || !strcmp(to.key, "help")) {
			return BCME_USAGE_ERROR;
		} else {
			fprintf(stderr, "unrecognized option: %s\n", to.key);
			return BCME_USAGE_ERROR;
		}
	}

	if (!val_str) {
		if ((err = wlu_iovar_getint(wl, cmd->name, (int *)&val)) < 0) {
			return err;
		}
		printf("txshaper_two_sided: %d\n", val);
		return BCME_OK;
	}

	val = strtol(val_str, &endptr, 0);
	if (*endptr != '\0') {
		return BCME_USAGE_ERROR;
	}

	err = wlu_iovar_setint(wl, cmd->name, val);
	return err;
}

static int
wl_phy_txshaper_bandedge(void *wl, cmd_t *cmd, char **argv)
{
	int err = BCME_OK;
	miniopt_t to;
	int32 val;
	char *endptr;
	char *val_str = NULL;

	/* Skip command name */
	argv++;

	miniopt_init(&to, "wl_phy_txshaper_bandedge", "h", TRUE);
	while ((err = miniopt(&to, argv)) != -1) {
		if (err == 1) {
			return BCME_USAGE_ERROR;
		}

		if (to.positional) {
			val_str = to.valstr;
			argv += to.consumed;
			continue;
		}

		argv += to.consumed;

		if (to.opt == 'h' || !strcmp(to.key, "help")) {
			return BCME_USAGE_ERROR;
		} else {
			fprintf(stderr, "unrecognized option: %s\n", to.key);
			return BCME_USAGE_ERROR;
		}
	}

	if (!val_str) {
		if ((err = wlu_iovar_getint(wl, cmd->name, (int *)&val)) < 0) {
			return err;
		}
		printf("txshaper_bandedge: %d\n", val);
		return BCME_OK;
	}

	val = strtol(val_str, &endptr, 0);
	if (*endptr != '\0') {
		return BCME_USAGE_ERROR;
	}

	err = wlu_iovar_setint(wl, cmd->name, val);
	return err;
}
