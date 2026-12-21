/*
 * Common interface for Adaptive Voltage Scaling (AVS) module
 *
 * See https://confluence.broadcom.net/pages/viewpage.action?pageId=812724645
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
 * $Id: avs.c 880831 2026-10-20 05:10:13Z $
 */

#include "avs.h"
#include "avs_regs.h"

#include <bcmutils.h>
#include <bcmdevs.h>
#include <bcmotp.h>
#include <typedefs.h>
#include <osl.h>
#include <wl_dbg.h>
#include <wlioctl_defs.h>
#include <hndpmu.h>
#include <hndsoc.h>
#include <bcm_btrace.h>

#ifndef DONGLEBUILD
extern uint32 wl_backplane_read(void *context, uint32 address);
extern void wl_backplane_write(void *context, uint32 address, uint32 value);
extern uint32 wl_pmu_access(void *context, uint32 address, uint32 mask, uint32 value);
#endif

#define AVS_PRINT(args)				printf args
#define AVS_ERROR(args)				WL_ERROR(args)
#define AVS_ERROR_IF(cond, args)		do { if (cond) AVS_ERROR(args); } while(0)
#if defined(BCMDBG)
#define AVS_TRACE(args)				do { if (avs->trace) WL_PRINT(args); } while(0)
#define AVS_TRACE_IF(cond, args)		do { if (cond) AVS_TRACE(args); } while(0)
#else
#define AVS_TRACE(args)
#define AVS_TRACE_IF(cond, args)
#endif /* BCMDBG */

#define RET_STOPTRACKING			0x1234ABCD

static const char BCMATTACHDATA(rstr_avsvstep)[]   = "avsvstep";
static const char BCMATTACHDATA(rstr_avsdacstep)[] = "avsdacstep";
static const char BCMATTACHDATA(rstr_avssettle)[]  = "avssettle";
static const char BCMATTACHDATA(rstr_avsmargins)[] = "avsmargins";
static const char BCMATTACHDATA(rstr_avslimits)[]  = "avslimits";
static const char BCMATTACHDATA(rstr_avsinitial)[] = "avsinitial";
static const char BCMATTACHDATA(rstr_avsthrm)[]    = "avsthrm";
static const char BCMATTACHDATA(rstr_avsflags)[]   = "avsflags";

/* @note Constants marked with [BOARD] are board-dependent */

/*
 * Hardware related settings
 */

#define NUMBER_OF_CENTRALS_6726			34
#define NUMBER_OF_CENTRALS_6711			34
#define NUMBER_OF_CENTRALS_6718			34
#define NUMBER_OF_CENTRALS_6719			32
#define NUMBER_OF_CENTRALS_MAX			MAX(MAX(MAX(NUMBER_OF_CENTRALS_6726, NUMBER_OF_CENTRALS_6711), NUMBER_OF_CENTRALS_6718), \
							NUMBER_OF_CENTRALS_6719)
#define NUMBER_OF_REMOTES_6726			9
#define NUMBER_OF_REMOTES_6711			6
#define NUMBER_OF_REMOTES_6718			9
#define NUMBER_OF_REMOTES_6719			18
#define NUMBER_OF_REMOTES_MAX			MAX(MAX(MAX(NUMBER_OF_REMOTES_6726, NUMBER_OF_REMOTES_6711), NUMBER_OF_REMOTES_6718), \
							NUMBER_OF_REMOTES_6719)
#define AVS_DETECT_THRESHOLD			10		/* Required voltage delta (mV) for detecting AVS feature */
#define ROSC_DETECT_THRESHOLD			100		/* Required counts per measuring interval for detecting oscillator */
#define LVM_ENABLE_THRESHOLD_6726		765		/* Threshold (mV) for enabling Low Voltage Memory assist, this value includes */
								/* a margin of 20mV for dynamic IR drop at the local memories and voltage */
								/* measurement error. LVM threshold can be set as high as 0.95V for both */
								/* LL en GL memories with no adverse impact on either cell type. */
#define LVM_ENABLE_HYSTERESIS			10		/* Hysteresis (mV) to apply to LVM control */
#define ADC_FULL_SCALE_VOLTAGE_16NM		944		/* (mV) */
#define ADC_FULL_SCALE_VOLTAGE_8NM		909		/* (mV) */
#define PVT_AVERAGING_ACCURATE			3		/* PVT value averaging (2^x times) for accurate measurements */
#define PVT_AVERAGING_FAST			0		/* PVT value averaging (2^x times) for fast measurements */
#define DEFAULT_DAC_VOLTAGE_STEP_RATIO_2	0.600		/* Voltage step corresponding to 1 DAC code (mV) when Rdac/Rtop=2 [BOARD] */
#define DEFAULT_DAC_VOLTAGE_STEP_RATIO_4	0.300		/* Voltage step corresponding to 1 DAC code (mV) when Rdac/Rtop=4 [BOARD] */
#define DEFAULT_REGULATOR_SETTLE_TIME_MS	10		/* Voltage regulator settle time (ms) [BOARD] */
#define DAC_CAP_CHARGE_TIME_US			200		/* Time to charge the external DAC output capacitor (us) [BOARD] */
								/* We need to charge the capacitor before connecting the DAC output to the */
								/* external regulator feedback circuit to avoid pulling the feedback voltage */
								/* down and causing a voltage spike on regulator output. DAC charging takes */
								/* ~50us for 0.47uF on PVTMON_DAC */
#define NUMBER_OF_SENSORS_16NM			6		/* number of sensors of each remote oscillator */
#define NUMBER_OF_SENSORS_8NM			8		/* number of sensors of each remote oscillator */
#define NUMBER_OF_SENSORS_MAX			MAX(NUMBER_OF_SENSORS_16NM, NUMBER_OF_SENSORS_8NM)

/*
 * Hard limits (for configuration validation)
 */

#define MAX_VMARGIN				200		/* Maximum margin in either corner (mV) */
#define MIN_VLIMIT_16NM				650		/* Minimum operating voltage (mV) */
#define MIN_VLIMIT_8NM				710		/* Minimum operating voltage (mV) */
#define MAX_VLIMIT_16NM				900		/* Maximum operating voltage (mV) */
#define MAX_VLIMIT_8NM				850		/* Maximum operating voltage (mV) */
#define MIN_THRESHOLD_MARGIN			1		/* Minimum treshold margin (mV) */
#define MAX_THRESHOLD_MARGIN			20		/* Maximum treshold margin (mV) */
#define MIN_INITIAL_DAC_CODE			500		/* Minimum initial DAC code */
#define MAX_INITIAL_DAC_CODE			800		/* Maximum initial DAC code */
#define MIN_DAC_VOLTAGE_STEP_MV_16NM		0.200		/* Minimum voltage step per dac code (mV) */
#define MIN_DAC_VOLTAGE_STEP_MV_8NM		0.500		/* Minimum voltage step per dac code (mV) */
#define MAX_DAC_VOLTAGE_STEP_MV			1.300		/* Maximum voltage step per dac code (mV) */
#define MIN_REGULATOR_SETTLE_TIME_MS		1		/* Minimum regulator settle time (ms) */
#define	MAX_REGULATOR_SETTLE_TIME_MS		100		/* Maximum regulator settle time (ms) */

/*
 * Margins
 *
 * The following parameters define the safety margins applied to calculated voltages. These are
 * typically chip-dependent and need to be customized for each chip based on characterization. It
 * is possible to apply the same set of parameters to multiple chips if there are enough system
 * and design similarities and a little bit if extra margin is built-in.
 *
 * Below bench margins are usually set to ATE + 0.02V provided power budget and performance are met
 * (+10mV aging and +10mV regulator guard band). If regulators are very precise, bench margins
 * could be set to ATE + 0.010V
 *
 * The threshold margin determines the dead band for making voltage adjustments.
 *
 * When adding support for additional chips, add code for loading defaults to @see avs_attach
 */

#define DEFAULT_VMARGIN_L_6726_HI		60		/* Margin given in FF corner (mV) [BOARD] */
#define DEFAULT_VMARGIN_H_6726_HI		50		/* Margin given in SS corner (mV) [BOARD] */
#define DEFAULT_VMARGIN_L_6726_LOW		48		/* Margin given in FF corner (mV) [BOARD] */
#define DEFAULT_VMARGIN_H_6726_LOW		10		/* Margin given in SS corner (mV) [BOARD] */
#define DEFAULT_VLIMIT_L_6726_HI		760		/* Minimum operating voltage (mV) [BOARD] */
#define DEFAULT_VLIMIT_H_6726_HI		880		/* Maximum operating voltage (mV) [BOARD] */
#define DEFAULT_VLIMIT_L_6726_LOW		710		/* Minimum operating voltage (mV) [BOARD] */
#define DEFAULT_VLIMIT_H_6726_LOW		850		/* Maximum operating voltage (mV) [BOARD] */

#define DEFAULT_VMARGIN_L_6711			25		/* Margin given in FF corner (mV) [BOARD] */
#define DEFAULT_VMARGIN_H_6711			-155		/* Margin given in SS corner (mV) [BOARD] */
#define DEFAULT_VLIMIT_L_6711			680		/* Minimum operating voltage (mV) [BOARD] */
#define DEFAULT_VLIMIT_H_6711			850		/* Maximum operating voltage (mV) [BOARD] */

#define DEFAULT_VMARGIN_L_6718			30		/* Margin given in FF corner (mV) [BOARD] */
#define DEFAULT_VMARGIN_H_6718			30		/* Margin given in SS corner (mV) [BOARD] */
#define DEFAULT_VLIMIT_L_6718			850		/* Minimum operating voltage (mV) [BOARD] */
#define DEFAULT_VLIMIT_H_6718			880		/* Maximum operating voltage (mV) [BOARD] */

#define DEFAULT_VMARGIN_L_6719			35		/* Margin given in FF corner (mV) [BOARD] */
#define DEFAULT_VMARGIN_H_6719			10		/* Margin given in SS corner (mV) [BOARD] */
#define DEFAULT_VLIMIT_L_6719			710		/* Minimum operating voltage (mV) [BOARD] */
#define DEFAULT_VLIMIT_H_6719			850		/* Maximum operating voltage (mV) [BOARD] */

#define DEFAULT_THRESHOLD_MARGIN		5		/* Margin between low and high rosc threshold (mV) */

/*
 * DAC
 */

#define DEFAULT_INITIAL_DAC_CODE		715		/* Initial DAC code [BOARD] */
#define DAC_STEP_SIZE				12		/* Max step for large voltage changes (DAC codes) [BOARD] */
#define DAC_ADJUST_SIZE				1		/* Voltage adjustment step size (DAC codes) */
#define MAX_DAC_CODE				0x3ff
#define MAX_ADC_CODE				0x3ff
#define INVALID_DAC_CODE			0		/* Value used for indicating uninitialized DAC code */
#define INVALID_PVT_VALUE			0x7fffffff	/* Value used for indicating invalid PVT values */

/*
 * Prediction algorithm
 *
 * LOCAL_FIT_START_VOLTAGE_* refers to the starting (highest) voltage for the local fit, and should be
 * at least the nominal (open loop) chip voltage + LOCAL_FIT_DAC_OFFSET. This ensures the voltage range
 * over which the first prediction pass is done is above the nominal (open loop) chip voltage.
 */

#define PREDICT_PASSES				2		/* Number of linear fittings done during the predict phase */
#define LOCAL_FIT_DAC_OFFSET			30		/* DAC offset for local fit (mV) */
#define GLOBAL_FIT_SAFETY_MARGIN		20		/* Safety margin for global fit (mV) */
#define LOCAL_FIT_START_VOLTAGE_16NM		830		/* Local/global fit starting voltage (mV) */
#define LOCAL_FIT_START_VOLTAGE_6726_HI		830		/* Local/global fit starting voltage (mV) */
#define LOCAL_FIT_START_VOLTAGE_6726_LOW	790		/* Local/global fit starting voltage (mV) */
#define LOCAL_FIT_START_VOLTAGE_6711		800		/* Local/global fit starting voltage (mV) */
#define LOCAL_FIT_START_VOLTAGE_6718		850		/* Local/global fit starting voltage (mV) */
#define LOCAL_FIT_START_VOLTAGE_8NM		800		/* Local/global fit starting voltage (mV) */
#define NOMINAL_VOLTAGE_MAX_ERR			5		/* Max distance from nominal voltage (mV) */
#define NOMINAL_VOLTAGE_MAX_ITERATIONS		10		/* Max steps to find nominal voltage */
#define PVT_REGISTER_REREAD_COUNT		32		/* Register read limit */
#define PVT_REGISTER_REREAD_DELAY_US		2000		/* Delay between register reads */
#define PVT_REGISTER_READ_DELAY_US		14000		/* Delay before first register read */
#define ROSC_MEASUREMENT_TIME_CONTROL		0x7f		/* MSB of reference counter count interval, eg. 0x3f is 0x3fff clocks */
#define ROSC_FREQ_6726				40		/* ROSC frequency (MHz) */
#define ROSC_FREQ_6711				40		/* ROSC frequency (MHz) */
#define ROSC_FREQ_6718				40		/* ROSC frequency (MHz) */
#define ROSC_FREQ_6719				40		/* ROSC frequency (MHz) */

/* Calculate ROSC count interval, in clocks */
#define ROSC_MEASUREMENT_TIME			((ROSC_MEASUREMENT_TIME_CONTROL << 8) | 0xff)

/*
 * Sensor sequencer
 */

/* Specify which PVT sensors to measure, 1=skip, 0=measure */
#define PVT_MONITOR_MASK			~((1 << PVT_TEMPERATURE) | (1 << PVT_1V_0))

/* Specify which central oscillators to measure, 1=skip, 0=measure */
#define CEN_ROSC_MASK_0_16NM			0x00000000
#define CEN_ROSC_MASK_1_16NM			0xfffffffc

/*
 * Remote registers
 *
 * The PMB remotes are on a separate bus. This means it takes longer than normal to access any
 * of the registers. This applies mostly to read operations.
 */

#define PMB_REMOTE_ROSC_DELAY_US		200		/* Delay after PMB remote oscillator register access */

/*
 * Integer scaling
 * BEWARE: compile-time rounding errors can occur when scaling very small values.
 */

#define SCALING_FACTOR				10000		/* Float to int scaling factor */
#define FLOAT_TO_INT(x)				((int)((x)*SCALING_FACTOR))
#define MV_TO_INT(x)				((x)*10)
#define TO_MV(x)				((x)/10)	/* Millivolts */
#define TO_UV(x)				((x)/10)	/* Microvolts */
#define TO_KHZ(x)				((x)/10)	/* KiloHertz */
#define TO_MDC(x)				((x)/10)	/* Millidegrees Celcius */

/*
 * Various
 */

#define REMOTE_ROSC_CONTROL_VALID		(BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_VALID_S | BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_VALID_H)
#define NUMBER_OF_OSCILLATORS_MAX		(NUMBER_OF_CENTRALS_MAX + NUMBER_OF_SENSORS_MAX*NUMBER_OF_REMOTES_MAX)
#define IGNORE_OSCILLATOR			0
#define INVALID_OSCILLATOR_COUNT		0

#define AVS_FLAGS_DEFAULT			0xffff
#define RDAC_RTOP_RATIO_MASK			0x000f
#define RDAC_RTOP_RATIO_SHIFT			0

/*
 * Struct to handle the repetitive register sets (SVT20, SVT22, etc.)
 */
typedef struct {
    const char* name;
    uint32 ctrl_offset;
    uint32 data_offset;
} RoscDef;

/*
 * Definition of all 8 sensors of remote rosc of 6719
 */
RoscDef rosc_defs[] = {
    {"SVT20", 0x04, 0x06},
    {"SVT22", 0x07, 0x09},
    {"LVT20", 0x0A, 0x0C},
    {"LVT22", 0x0D, 0x0F},
    {"RVT20", 0x10, 0x12},
    {"RVT22", 0x13, 0x15},
    {"HVT20", 0x16, 0x18},
    {"HVT22", 0x19, 0x1B}
};

#define NUM_ROSCS (sizeof(rosc_defs) / sizeof(rosc_defs[0]))

/*
 * Struct to handle the remote rosc
 */
typedef struct {
	uint32 rosc_addr;
	char   *name;
} RoscGroup;

/*
 * Definition of all 18 remote rosc groups of 6719
 */
RoscGroup rosc_group[] = {
	{0x00002000, "phy1_ars_slice0"},
	{0x00002100, "phy2_ars_slice0"},
	{0x00002200, "rx1_ars_slice0"},
	{0x00002300, "rx2_ars_slice0"},
	{0x00002400, "rx4_ars_slice0"},
	{0x00002500, "dig_ars_slice0"},
	/*{0x00002600, "phy1_ars_slice1"},	skipped by hw */
	{0x00002700, "phy2_ars_slice1"},
	{0x00002800, "rx1_ars_slice1"},
	{0x00002900, "rx2_ars_slice1"},
	{0x00002a00, "rx4_ars_slice1"},
	{0x00002b00, "dig_ars_slice1"},
	{0x00002c00, "cpu0_ars_slice0"},
	{0x00002d00, "cpu1_ars_slice0"},
	{0x00002e00, "cpu0_ars_slice1"},
	{0x00002f00, "cpu1_ars_slice1"},
	{0x00003000, "d11_mac1_ars_slice0"},
	{0x00003100, "d11_mac2_ars_slice0"},
	{0x00003200, "d11_macb_ars_slice0"}
};

/*
 * Warnings
 */

#define WARNING_VLIMIT_LOW			0x01		/* Lower voltage limit reached */
#define WARNING_VLIMIT_HIGH			0x02		/* Upper voltage limit reached */
#define WARNING_THRESHOLD_LOW			0x04		/* Dropped below oscilllator threshold during convergence process */
#define WARNING_CONVERGE_LOW			0x08		/* Dropped below convergence voltage during convergence process */

/*
 * Target performance for all oscillators
 *
 * These are central oscillator targets based on the measured or predicted worst-case
 * timing of the design. Remote oscillator targets are derived from these in @see get_rosc_threshold.
 */

typedef uint osc_freq_t;

 /* 6726 central oscillator frequency thresholds at 0.72V, SS, 125C condition, units are MHz */
static const osc_freq_t oscillator_thresholds_6726_low[] = {
	/*  0 */	FLOAT_TO_INT(1.0898),
	/*  1 */	FLOAT_TO_INT(5.3886),
	/*  2 */	IGNORE_OSCILLATOR,
	/*  3 */	FLOAT_TO_INT(7.2792),
	/*  4 */	FLOAT_TO_INT(5.2102),
	/*  5 */	FLOAT_TO_INT(4.0866),
	/*  6 */	FLOAT_TO_INT(3.5226),
	/*  7 */	FLOAT_TO_INT(4.2240),
	/*  8 */	FLOAT_TO_INT(3.7257),
	/*  9 */	FLOAT_TO_INT(2.9673),
	/* 10 */	FLOAT_TO_INT(2.5943),
	/* 11 */	FLOAT_TO_INT(2.0202),
	/* 12 */	FLOAT_TO_INT(1.7365),
	/* 13 */	FLOAT_TO_INT(6.6900),
	/* 14 */	FLOAT_TO_INT(5.9673),
	/* 15 */	FLOAT_TO_INT(4.7543),
	/* 16 */	FLOAT_TO_INT(4.1702),
	/* 17 */	FLOAT_TO_INT(3.2687),
	/* 18 */	FLOAT_TO_INT(2.8055),
	/* 19 */	IGNORE_OSCILLATOR,	/* Excluded because there is poor correlation with process corner, */
	/* 20 */	IGNORE_OSCILLATOR,	/* resulting in large errors in the convergence algorithm. */
	/* 21 */	IGNORE_OSCILLATOR,
	/* 22 */	IGNORE_OSCILLATOR,
	/* 23 */	IGNORE_OSCILLATOR,
	/* 24 */	IGNORE_OSCILLATOR,
	/* 25 */	IGNORE_OSCILLATOR,
	/* 26 */	IGNORE_OSCILLATOR,
	/* 27 */	IGNORE_OSCILLATOR,
	/* 28 */	IGNORE_OSCILLATOR,
	/* 29 */	IGNORE_OSCILLATOR,
	/* 30 */	IGNORE_OSCILLATOR,
	/* 31 */	IGNORE_OSCILLATOR,
	/* 32 */	IGNORE_OSCILLATOR,
	/* 33 */	IGNORE_OSCILLATOR
};

 /* 6726 central oscillator frequency thresholds at 0.76V, SS, 125C condition, units are MHz */
static const osc_freq_t oscillator_thresholds_6726_hi[] = {
	/*  0 */	FLOAT_TO_INT(1.1728),
	/*  1 */	FLOAT_TO_INT(5.8234),
	/*  2 */	IGNORE_OSCILLATOR,
	/*  3 */	FLOAT_TO_INT(7.6767),
	/*  4 */	FLOAT_TO_INT(5.6471),
	/*  5 */	FLOAT_TO_INT(4.6119),
	/*  6 */	FLOAT_TO_INT(3.9875),
	/*  7 */	FLOAT_TO_INT(4.4721),
	/*  8 */	FLOAT_TO_INT(3.9494),
	/*  9 */	FLOAT_TO_INT(3.2346),
	/* 10 */	FLOAT_TO_INT(2.8257),
	/* 11 */	FLOAT_TO_INT(2.2953),
	/* 12 */	FLOAT_TO_INT(1.9742),
	/* 13 */	FLOAT_TO_INT(7.0704),
	/* 14 */	FLOAT_TO_INT(6.3165),
	/* 15 */	FLOAT_TO_INT(5.1704),
	/* 16 */	FLOAT_TO_INT(4.5366),
	/* 17 */	FLOAT_TO_INT(3.7051),
	/* 18 */	FLOAT_TO_INT(3.1844),
	/* 19 */	IGNORE_OSCILLATOR,	/* Excluded because there is poor correlation with process corner, */
	/* 20 */	IGNORE_OSCILLATOR,	/* resulting in large errors in the convergence algorithm. */
	/* 21 */	IGNORE_OSCILLATOR,
	/* 22 */	IGNORE_OSCILLATOR,
	/* 23 */	IGNORE_OSCILLATOR,
	/* 24 */	IGNORE_OSCILLATOR,
	/* 25 */	IGNORE_OSCILLATOR,
	/* 26 */	IGNORE_OSCILLATOR,
	/* 27 */	IGNORE_OSCILLATOR,
	/* 28 */	IGNORE_OSCILLATOR,
	/* 29 */	IGNORE_OSCILLATOR,
	/* 30 */	IGNORE_OSCILLATOR,
	/* 31 */	IGNORE_OSCILLATOR,
	/* 32 */	IGNORE_OSCILLATOR,
	/* 33 */	IGNORE_OSCILLATOR
};

 /* 6711 central oscillator frequency thresholds at 0.72V, SS, 125C condition, units are MHz */
static const osc_freq_t oscillator_thresholds_6711[] = {
	/*  0 */	FLOAT_TO_INT(1.0898),
	/*  1 */	FLOAT_TO_INT(5.3886),
	/*  2 */	IGNORE_OSCILLATOR,
	/*  3 */	FLOAT_TO_INT(7.2792),
	/*  4 */	FLOAT_TO_INT(5.2102),
	/*  5 */	FLOAT_TO_INT(4.0866),
	/*  6 */	FLOAT_TO_INT(3.5226),
	/*  7 */	FLOAT_TO_INT(4.2240),
	/*  8 */	FLOAT_TO_INT(3.7257),
	/*  9 */	FLOAT_TO_INT(2.9673),
	/* 10 */	FLOAT_TO_INT(2.5943),
	/* 11 */	FLOAT_TO_INT(2.0202),
	/* 12 */	FLOAT_TO_INT(1.7365),
	/* 13 */	FLOAT_TO_INT(6.6900),
	/* 14 */	FLOAT_TO_INT(5.9673),
	/* 15 */	FLOAT_TO_INT(4.7543),
	/* 16 */	FLOAT_TO_INT(4.1702),
	/* 17 */	FLOAT_TO_INT(3.2687),
	/* 18 */	FLOAT_TO_INT(2.8055),
	/* 19 */	IGNORE_OSCILLATOR,	/* Excluded because there is poor correlation with process corner, */
	/* 20 */	IGNORE_OSCILLATOR,	/* resulting in large errors in the convergence algorithm. */
	/* 21 */	IGNORE_OSCILLATOR,
	/* 22 */	IGNORE_OSCILLATOR,
	/* 23 */	IGNORE_OSCILLATOR,
	/* 24 */	IGNORE_OSCILLATOR,
	/* 25 */	IGNORE_OSCILLATOR,
	/* 26 */	IGNORE_OSCILLATOR,
	/* 27 */	IGNORE_OSCILLATOR,
	/* 28 */	IGNORE_OSCILLATOR,
	/* 29 */	IGNORE_OSCILLATOR,
	/* 30 */	IGNORE_OSCILLATOR,
	/* 31 */	IGNORE_OSCILLATOR,
	/* 32 */	IGNORE_OSCILLATOR,
	/* 33 */	IGNORE_OSCILLATOR
};

 /* 6718 central oscillator frequency thresholds at 0.76V, SS, 125C condition, units are MHz */
static const osc_freq_t oscillator_thresholds_6718[] = {
	/*  0 */	FLOAT_TO_INT(1.1728),
	/*  1 */	FLOAT_TO_INT(5.8234),
	/*  2 */	IGNORE_OSCILLATOR,
	/*  3 */	FLOAT_TO_INT(7.6767),
	/*  4 */	FLOAT_TO_INT(5.6471),
	/*  5 */	FLOAT_TO_INT(4.6119),
	/*  6 */	FLOAT_TO_INT(3.9875),
	/*  7 */	FLOAT_TO_INT(4.4721),
	/*  8 */	FLOAT_TO_INT(3.9494),
	/*  9 */	FLOAT_TO_INT(3.2346),
	/* 10 */	FLOAT_TO_INT(2.8257),
	/* 11 */	FLOAT_TO_INT(2.2953),
	/* 12 */	FLOAT_TO_INT(1.9742),
	/* 13 */	FLOAT_TO_INT(7.0704),
	/* 14 */	FLOAT_TO_INT(6.3165),
	/* 15 */	FLOAT_TO_INT(5.1704),
	/* 16 */	FLOAT_TO_INT(4.5366),
	/* 17 */	FLOAT_TO_INT(3.7051),
	/* 18 */	FLOAT_TO_INT(3.1844),
	/* 19 */	IGNORE_OSCILLATOR,	/* Excluded because there is poor correlation with process corner, */
	/* 20 */	IGNORE_OSCILLATOR,	/* resulting in large errors in the convergence algorithm. */
	/* 21 */	IGNORE_OSCILLATOR,
	/* 22 */	IGNORE_OSCILLATOR,
	/* 23 */	IGNORE_OSCILLATOR,
	/* 24 */	IGNORE_OSCILLATOR,
	/* 25 */	IGNORE_OSCILLATOR,
	/* 26 */	IGNORE_OSCILLATOR,
	/* 27 */	IGNORE_OSCILLATOR,
	/* 28 */	IGNORE_OSCILLATOR,
	/* 29 */	IGNORE_OSCILLATOR,
	/* 30 */	IGNORE_OSCILLATOR,
	/* 31 */	IGNORE_OSCILLATOR,
	/* 32 */	IGNORE_OSCILLATOR,
	/* 33 */	IGNORE_OSCILLATOR
};

 /* 6719 central oscillator frequency thresholds at 0.72V, SS, 125C condition, units are MHz */
static const osc_freq_t oscillator_thresholds_6719[] = {
	/*  0 */	FLOAT_TO_INT(2.6170),
	/*  1 */	FLOAT_TO_INT(5.0755),
	/*  2 */	FLOAT_TO_INT(7.1406),
	/*  3 */	FLOAT_TO_INT(6.8314),
	/*  4 */	FLOAT_TO_INT(6.0167),
	/*  5 */	FLOAT_TO_INT(4.8890),
	/*  6 */	FLOAT_TO_INT(4.3245),
	/*  7 */	FLOAT_TO_INT(3.7240),
	/*  8 */	FLOAT_TO_INT(3.4504),
	/*  9 */	FLOAT_TO_INT(4.5760),
	/* 10 */	FLOAT_TO_INT(4.1916),
	/* 11 */	FLOAT_TO_INT(4.0716),
	/* 12 */	FLOAT_TO_INT(3.6171),
	/* 13 */	FLOAT_TO_INT(2.9392),
	/* 14 */	FLOAT_TO_INT(2.4877),
	/* 15 */	FLOAT_TO_INT(2.1775),
	/* 16 */	FLOAT_TO_INT(1.9580),
	/* 17 */	FLOAT_TO_INT(6.3512),
	/* 18 */	FLOAT_TO_INT(5.8651),
	/* 19 */	FLOAT_TO_INT(5.7197),
	/* 20 */	FLOAT_TO_INT(5.1224),
	/* 21 */	FLOAT_TO_INT(4.2207),
	/* 22 */	FLOAT_TO_INT(3.5719),
	/* 23 */	FLOAT_TO_INT(3.1716),
	/* 24 */	FLOAT_TO_INT(2.8652),
	/* 25 */	FLOAT_TO_INT(3.5833),
	/* 26 */	FLOAT_TO_INT(3.2606),
	/* 27 */	FLOAT_TO_INT(2.5037),
	/* 28 */	FLOAT_TO_INT(1.9280),
	/* 29 */	FLOAT_TO_INT(6.2711),
	/* 30 */	FLOAT_TO_INT(6.0281),
	/* 31 */	FLOAT_TO_INT(8.9904)
};

/*
 * Low Voltage Mode (LVM)
 */

#ifdef AVS_ENABLE_LVM
#define LVM_SUPPORT(sih)			(BCM6726_CHIP(sih->chip))
#else
#define LVM_SUPPORT(sih)			FALSE
#endif /* AVS_ENABLE_LVM */

/* PMU ChipControl0 bits for LVM */
#define FORCE_MEM_LVM_EN		0x400	/* Force memory into LVM mode */
#define PMU_RSRC_CNTRL_LVM_EN		0x800	/* Enable PMU resource control to control LVM mode of memory */

/*
 *
 * Private data structures
 *
 */

typedef enum {
	PVT_TEMPERATURE = 0,			/* Bit 0 - Temperature measurement */
	PVT_0P85V_0     = 1,			/* Bit 1 - Voltage 0p85V<0> measurement */
	PVT_0P85V_1     = 2,			/* Bit 2 - Voltage 0p85V<1> measurement */
	PVT_1V_0        = 3,			/* Bit 3 - Voltage 1V<0> measurement */
	PVT_1V_1        = 4,			/* Bit 4 - Voltage 1V<1> measurement */
	PVT_1p8V        = 5,			/* Bit 5 - Voltage 1p8V measurement */
	PVT_3p3V        = 6,			/* Bit 6 - Voltage 3p3V measurement */
	PVT_TESTMODE    = 7			/* Bit 7 - Testmode measurement */
} pvt_t;

typedef enum {
	RESET_PVT	= 0x1,			/* Reset PVT registers */
	RESET_CENTRAL	= 0x2,			/* Reset centrol oscillator counts */
	RESET_REMOTE	= 0x4,			/* Reset remote oscillator counts */
	RESET_ALL	= 0xff			/* Reset all */
} reset_t;

typedef uint32 dac_code_t;
typedef uint osc_count_t;

typedef struct {
	int		slope;
	int		intercept;		/* y-intercept */
} linear_eq_t;

typedef struct {
	osc_count_t	low;			/* Lower threshold (counts) */
	osc_count_t	high;			/* Upper threshold (counts) */
} thresholds_t;

typedef struct {
	uint		pass;
	osc_count_t	initial_count[NUMBER_OF_OSCILLATORS_MAX];	/* Upper voltage oscillator counts */
	uint		threshold_voltage[NUMBER_OF_OSCILLATORS_MAX];	/* Calculated minimum oscillator voltage */
	int		slope[NUMBER_OF_OSCILLATORS_MAX];		/* Calculated oscillator slope (counts) */
	dac_code_t	dac_low;		/* Lower DAC code */
	dac_code_t	dac_high;		/* Upper DAC code */
	uint		vlow;			/* Measured voltage at lower DAC code */
	uint		vhigh;			/* Measured voltage at upper DAC code */
	uint		vconv;			/* Calculated convergence voltage */
} predict_context_t;

struct avs_context {
	osl_t		*osh;			/* OSL handle */
	si_t		*sih;			/* SI handle */
	uint		osc_num_centrals;	/* Number of central oscillators */
	uint		osc_num_remotes;	/* Number of remote oscillators */
	uint		osc_num_totals;		/* Total number of oscillators */
	uint		lvm_en_threshold;	/* LVM enable threshold (mV) */
	uint		rosc_freq;		/* ROSC frequency (MHz) */
#ifdef DONGLEBUILD
	TX_MUTEX	status_lock;		/* Global lock */
#else
	struct semaphore status_lock;		/* Global lock */
	void		*reg_ops_context;	/* Context for register read/write operations */
#endif
	bool		initialized;
	bool		tracking;		/* AVS tracking switch, FALSE for read voltage and temp only */
	bool		trace;			/* Print out tracing procedure */
	uint		iterations;
	uint		dac_adjustments[2];	/* Down/up DAC adjustment count */
	bool		dac_enabled;
	uint		function_mode;		/* Current AVS function mode */
	uint		flags;			/* AVS flags in srom/nvram text file */
	bool		slice1_powered;		/* TRUE if slice 1 SI power/isolation is currently up */
	dac_code_t	dac_code;		/* Current DAC code */
	dac_code_t	dac_code_max;		/* Upper limit, corresponding to vlimit_high */
	dac_code_t	dac_code_min;		/* Lower limit, corresponding to vlimit_low */
	dac_code_t	dac_code_setting;	/* external DAC setting */

	uint		voltage_full_scale;	/* Full scale voltage (mV) */
	uint		local_fit_v_start;	/* Local/global fit starting voltage (mV) */
	uint		dac_min_vstep;		/* Minimum voltage step (uV*10) */
	uint		dac_vstep;		/* Voltage step corresponding to 1 DAC code (uV*10) */
	uint		reg_settle_time;	/* Voltage regulator settle time (us) */
	dac_code_t	initial_dac_code;	/* Initial DAC code */
	uint		local_fit_v_offset;	/* Voltage offset for local fit */
	dac_code_t	local_fit_dac_offset;	/* DAC offset for local fit */

	int		vmargin_low;		/* Margin given in FF corner */
	int		vmargin_high;		/* Margin given in SS corner */
	uint		vlimit_low;		/* Minimum operating voltage */
	uint		vlimit_high;		/* Maximum operating voltage */
	bool		use_dac_stepping;	/* Use small DAC increments to avoid voltage spikes */

	linear_eq_t	voltage_margin;		/* Relation between convergence voltage and margin */
	linear_eq_t	voltage_daccode;	/* Relation between voltage and DAC code */

	thresholds_t	thresholds[NUMBER_OF_OSCILLATORS_MAX];	/* Calculated thresholds (counts) */
	uint		threshold_margin;	/* Oscillator frequency hysteresis (V) */
	bool		lvm_state;		/* Memory Low Voltage Mode state */
	bool		osccnt_dump;		/* Command to dump rosc counters */

	uint		last_voltage;
	uint		last_voltage1;
	int		last_avs_temp;
	int		last_avs_temp1;

	uint32		warnings;		/* Warning indicators */

#if defined(BCMDBG) || defined(AVS_ENABLE_STATUS)
	dac_code_t	dac_low;		/* Lower DAC code during prediction */
	dac_code_t	dac_high;		/* Upper DAC code during prediction */
	uint		vlow;			/* Measured voltage at lower DAC code */
	uint		vhigh;			/* Measured voltage at upper DAC code */
	uint		vconv;			/* Calculated convergence voltage */
	int		vmargin;		/* Calculated margin */
	uint		vsum;
	uint		voltage_feedback;	/* Measured regulator feedback voltage */
	uint		voltage_open;		/* Open loop voltage */
	dac_code_t	board_dac_code;		/* DAC code corresponding to open loop voltage */
	dac_code_t	dac_range[2];		/* Lowest/highest DAC code */
	uint		voltage_range[2];	/* Lowest/highest voltage */
	uint		voltage_range1[2];	/* Lowest/highest voltage */
	int		temp_range[2];		/* Lowest/highest temperature */
	int		temp_range1[2];		/* Lowest/highest temperature */
	uint		last_converge_time_us;	/* Duration of last convergence phase */
	uint		last_track_time_us;	/* Duration of last tracking phase */
#endif
};

/*
 *
 * Internal Functions
 *
 */

static inline void
sleep(uint us)
{
/* Need this because OSL_SLEEP differs between RTE and Linux */
#ifdef DONGLEBUILD
	hnd_thread_sleep(us);
#else
	osl_sleep(us > 1000 ? us / 1000 : 1);
#endif /* DONGLEBUILD */
}

/**
 * Initialize global lock.
 *
 * Global lock will provide mutual exclusion of access to AVS state between AVS thread and
 * the main thread.
 *
 * @param avs		Pointer to AVS context.
 */

static inline void
init_lock(avs_context_t *avs)
{
#ifdef DONGLEBUILD
	tx_mutex_create(&avs->status_lock, "", TX_INHERIT);
#else
	sema_init(&avs->status_lock, 1);
#endif
}

/**
 * Acquire global lock.
 *
 * @param avs		Pointer to AVS context.
 * @return		TRUE if lock was aquired.
 */

static inline bool
lock(avs_context_t *avs)
{
#ifdef DONGLEBUILD
	return tx_mutex_get(&avs->status_lock, TX_WAIT_FOREVER) == TX_SUCCESS;
#else
	return down_interruptible(&avs->status_lock) == 0;
#endif
}

/**
 * Release global lock.
 *
 * @param avs		Pointer to AVS context.
 */

static inline void
unlock(avs_context_t *avs)
{
#ifdef DONGLEBUILD
	tx_mutex_put(&avs->status_lock);
#else
	up(&avs->status_lock);
#endif
}

/**
 * Write register.
 *
 * @param avs		Pointer to AVS context.
 * @param address	Memory address.
 * @param value		Value to write.
 */

static inline void
write_register(avs_context_t *avs, uint32 address, uint32 value)
{
#ifdef DONGLEBUILD
	W_REG(avs->osh, (uint32*)address, value);
#else
	wl_backplane_write(avs->reg_ops_context, address, value);
#endif
}

/**
 * Write PMU register.
 *
 * @param avs		Pointer to AVS context.
 * @param address	Memory address.
 * @param mask		Mask.
 * @param value		Value to write.
 */

static inline void
write_pmu_register(avs_context_t *avs, uint32 address, uint32 mask, uint32 value)
{
	ASSERT(mask || value);
#ifdef DONGLEBUILD
	si_pmu_chipcontrol(avs->sih, address, mask, value);
#else
	wl_pmu_access(avs->reg_ops_context, address, mask, value);
#endif
}

/**
 * Read register.
 *
 * @param avs		Pointer to AVS context.
 * @param address	Register address.
 * @return		Value.
 */

static inline uint32
read_register(avs_context_t *avs, uint32 address)
{
#ifdef DONGLEBUILD
	return R_REG(avs->osh, (uint32*)address);
#else
	return wl_backplane_read(avs->reg_ops_context, address);
#endif
}

/**
 * Modify register.
 *
 * Uses read-modify-write to modify register bits indicated by a mask.
 *
 * @param avs		Pointer to AVS context.
 * @param address	Register address.
 * @param value		Value.
 * @param mask		Mask.
 */

static void
modify_register(avs_context_t *avs, uint32 address, uint32 value, uint32 mask)
{
	ASSERT((value & ~mask) == 0);

	write_register(avs, address, (read_register(avs, address) & ~mask) | (value & mask));
}

/**
 * Pulse register.
 *
 * Write a value, then clear the register.
 *
 * @param avs		Pointer to AVS context.
 * @param address	Register address.
 * @param value		Value.
 */

static void
pulse_register(avs_context_t *avs, uint32 address, uint32 value)
{
	write_register(avs, address, value);
	write_register(avs, address, 0x0);
}

/**
 * pmb indirect access for 8nm process
 *
 * @param avs		Pointer to AVS context.
 * @param mode		for write or read access
 * @param pmb_addr	The target address on the PMB bus
 * @param value		The value to write (ignored for read mode)
 * @return		The read value (or written value for writes)
 */

static uint32
pmb_access(avs_context_t *avs, uint32 mode, uint32 pmb_addr, uint32 value)
{
	uint32 bus_id = 0;
	uint32 reg_val = 0;
	uint32 pmb_ctrl_data = 0;

	if (mode == BCHP_AVS_PMB_WRITE_MODE) {
		/* 1. Indirect Write: Set Data Register first */
		write_register(avs, BCHP_AVS_PMB_KEYHOLE_WR_DATA, value);

		/* 2. Prepare Control Data */
		pmb_ctrl_data = BCHP_AVS_PMB_WRITE_CMND | (bus_id << 20) | pmb_addr;

		/* 3. Kick off the transaction */
		write_register(avs, BCHP_AVS_PMB_KEYHOLE_CTRL, pmb_ctrl_data);

		reg_val = value; /* Mirroring typical write behavior */

	} else if (mode == BCHP_AVS_PMB_READ_MODE) {
		/* 1. Prepare Control Data */
		pmb_ctrl_data = BCHP_AVS_PMB_READ_CMND | (bus_id << 20) | pmb_addr;

		/* 2. Kick off the transaction */
		write_register(avs, BCHP_AVS_PMB_KEYHOLE_CTRL, pmb_ctrl_data);

		/* 3. Wait for data to return */
		sleep(BCHP_AVS_PMB_KEYHOLE_DELAY_US);

		/* 4. Read the result */
		reg_val = read_register(avs, BCHP_AVS_PMB_KEYHOLE_RD_DATA);

	} else {
		/* --- Error Handling --- */
		AVS_ERROR(("%s: pmb_access wrong mode : %c\n", __FUNCTION__, mode));
		ASSERT(FALSE);
	}

	return reg_val;
}

/**
 * Get the local fit starting (high) voltage.
 *
 * @param avs		Pointer to AVS context.
 * @return		Local fit starting voltage, in millivolts.
 */

static uint
get_local_fit_start_voltage(avs_context_t *avs)
{
	switch(CHIPID(avs->sih->chip)) {
		CASE_BCM6719_CHIP:
			return LOCAL_FIT_START_VOLTAGE_8NM;
		CASE_BCM6726_CHIP:
			return ((avs->sih->otpflag & OTPFLAG_6726_HI_VOLT_DIS_BIT) == 0)?
				LOCAL_FIT_START_VOLTAGE_6726_HI : LOCAL_FIT_START_VOLTAGE_6726_LOW;
		CASE_BCM6718_CHIP:
			return LOCAL_FIT_START_VOLTAGE_6718;
		CASE_BCM6711_CHIP:
		default:
			return LOCAL_FIT_START_VOLTAGE_6711;
	}
}

#if defined(BCMDBG) || defined(WLTEST)

/**
 * Convert oscillator count to frequency.
 *
 * @param count		Oscillator count.
 * @return		Oscillator frequency (MHz * SCALING_FACTOR)
 */

static osc_freq_t
rosc_count_to_freq(avs_context_t *avs, osc_count_t count)
{
	STATIC_ASSERT(SCALING_FACTOR == 10000);

	/* This assumes oscillator is configured to count rising edges only */
	/* To avoid overflows, divide by less than the scaling factor and correct afterwards */
	return (osc_freq_t)((count * avs->rosc_freq * (SCALING_FACTOR/10)) / ROSC_MEASUREMENT_TIME) * (SCALING_FACTOR/1000);
}

#endif /* BCMDBG || WLTEST */

/**
 * Convert oscillator frequency to count.
 *
 * @param freq		Oscillator frequency (MHz * SCALING_FACTOR)
 * @return		Oscillator count.
 */

static osc_count_t
rosc_freq_to_count(avs_context_t *avs, osc_freq_t freq)
{
	/* This assumes oscillator is configured to count rising edges only */
	return (osc_count_t)(((freq / avs->rosc_freq) * ROSC_MEASUREMENT_TIME) / SCALING_FACTOR);
}

/**
 * Get the performance threshold (target counts) of the specified ring oscillator.
 *
 * @param osc_index	Linear oscillator index.
 * @return		Target count, or IGNORE_OSCILLATOR.
 */

static osc_count_t
get_rosc_threshold(avs_context_t *avs, uint osc_index)
{
	const osc_freq_t *oscillator_thresholds_6726;
	osc_freq_t freq = IGNORE_OSCILLATOR;

	ASSERT(osc_index < avs->osc_num_totals);

	switch (CHIPID(avs->sih->chip)) {
		CASE_BCM6719_CHIP:
			ASSERT(avs->osc_num_centrals <= ARRAYSIZE(oscillator_thresholds_6719));
			if (osc_index < avs->osc_num_centrals) {
				/* Central oscillators have hardcoded thresholds */
				freq = oscillator_thresholds_6719[osc_index];
			} else {
				/* Remote oscillators share a threshold based on type */
				osc_index -= avs->osc_num_centrals;
				switch (osc_index % NUMBER_OF_SENSORS_8NM) {
					case 0:
						freq = oscillator_thresholds_6719[9];	/* Remote SVT20 type ROSC is a copy of Central ROSC 9 */
						break;
					case 1:
						freq = oscillator_thresholds_6719[10];	/* Remote SVT22 type ROSC is a copy of Central ROSC 10 */
						break;
					case 2:
						freq = oscillator_thresholds_6719[11];	/* Remote LVT20 type ROSC is a copy of Central ROSC 11 */
						break;
					case 3:
						freq = oscillator_thresholds_6719[12];	/* Remote LVT22 type ROSC is a copy of Central ROSC 12 */
						break;
					case 4:
						freq = oscillator_thresholds_6719[13];	/* Remote RVT20 type ROSC is a copy of Central ROSC 13 */
						break;
					case 5:
						freq = oscillator_thresholds_6719[14];	/* Remote RVT22 type ROSC is a copy of Central ROSC 14 */
						break;
					case 6:
						freq = oscillator_thresholds_6719[15];	/* Remote HVT20 type ROSC is a copy of Central ROSC 15 */
						break;
					case 7:
						freq = oscillator_thresholds_6719[16];	/* Remote HVT22 type ROSC is a copy of Central ROSC 16 */
						break;
					default:
						ASSERT(0);
						break;
				}
			}
			break;
		CASE_BCM6718_CHIP:
			ASSERT(avs->osc_num_centrals <= ARRAYSIZE(oscillator_thresholds_6718));
			if (osc_index < avs->osc_num_centrals) {
				/* Central oscillators have hardcoded thresholds */
				freq = oscillator_thresholds_6718[osc_index];
			} else {
				/* Remote oscillators share a threshold based on type */
				osc_index -= avs->osc_num_centrals;
				switch (osc_index % NUMBER_OF_SENSORS_16NM) {
					case 0:
						freq = oscillator_thresholds_6718[7];	/* Remote UVT S type ROSC is a copy of Central ROSC 7 */
						break;
					case 1:
						freq = oscillator_thresholds_6718[8];	/* Remote UVT H type ROSC is a copy of Central ROSC 8 */
						break;
					case 2:
						freq = oscillator_thresholds_6718[9];	/* Remote LVT S type ROSC is a copy of Central ROSC 9 */
						break;
					case 3:
						freq = oscillator_thresholds_6718[10];	/* Remote LVT H type ROSC is a copy of Central ROSC 10 */
						break;
					case 4:
						freq = oscillator_thresholds_6718[11];	/* Remote SVT S type ROSC is a copy of Central ROSC 11 */
						break;
					case 5:
						freq = oscillator_thresholds_6718[12];	/* Remote SVT H type ROSC is a copy of Central ROSC 12 */
						break;
					default:
						ASSERT(0);
						break;
				}
			}
			break;
		CASE_BCM6711_CHIP:
			ASSERT(avs->osc_num_centrals <= ARRAYSIZE(oscillator_thresholds_6711));
			if (osc_index < avs->osc_num_centrals) {
				/* Central oscillators have hardcoded thresholds */
				freq = oscillator_thresholds_6711[osc_index];
			} else {
				/* Remote oscillators share a threshold based on type */
				osc_index -= avs->osc_num_centrals;
				switch (osc_index % NUMBER_OF_SENSORS_16NM) {
					case 0:
						freq = oscillator_thresholds_6711[7];	/* Remote UVT S type ROSC is a copy of Central ROSC 7 */
						break;
					case 1:
						freq = oscillator_thresholds_6711[8];	/* Remote UVT H type ROSC is a copy of Central ROSC 8 */
						break;
					case 2:
						freq = oscillator_thresholds_6711[9];	/* Remote LVT S type ROSC is a copy of Central ROSC 9 */
						break;
					case 3:
						freq = oscillator_thresholds_6711[10];	/* Remote LVT H type ROSC is a copy of Central ROSC 10 */
						break;
					case 4:
						freq = oscillator_thresholds_6711[11];	/* Remote SVT S type ROSC is a copy of Central ROSC 11 */
						break;
					case 5:
						freq = oscillator_thresholds_6711[12];	/* Remote SVT H type ROSC is a copy of Central ROSC 12 */
						break;
					default:
						ASSERT(0);
						break;
				}
			}
			break;
		CASE_BCM6726_CHIP:
			ASSERT(avs->osc_num_centrals <= ARRAYSIZE(oscillator_thresholds_6726_low));
			ASSERT(avs->osc_num_centrals <= ARRAYSIZE(oscillator_thresholds_6726_hi));
			if ((avs->sih->otpflag & OTPFLAG_6726_HI_VOLT_DIS_BIT) == 0) {
				oscillator_thresholds_6726 = oscillator_thresholds_6726_hi;
			} else {
				oscillator_thresholds_6726 = oscillator_thresholds_6726_low;
			}

			if (osc_index < avs->osc_num_centrals) {
				/* Central oscillators have hardcoded thresholds */
				freq = oscillator_thresholds_6726[osc_index];
			} else {
				/* Remote oscillators share a threshold based on type */
				osc_index -= avs->osc_num_centrals;
				switch (osc_index % NUMBER_OF_SENSORS_16NM) {
					case 0:
						freq = oscillator_thresholds_6726[7];	/* Remote UVT S type ROSC is a copy of Central ROSC 7 */
						break;
					case 1:
						freq = oscillator_thresholds_6726[8];	/* Remote UVT H type ROSC is a copy of Central ROSC 8 */
						break;
					case 2:
						freq = oscillator_thresholds_6726[9];	/* Remote LVT S type ROSC is a copy of Central ROSC 9 */
						break;
					case 3:
						freq = oscillator_thresholds_6726[10];	/* Remote LVT H type ROSC is a copy of Central ROSC 10 */
						break;
					case 4:
						freq = oscillator_thresholds_6726[11];	/* Remote SVT S type ROSC is a copy of Central ROSC 11 */
						break;
					case 5:
						freq = oscillator_thresholds_6726[12];	/* Remote SVT H type ROSC is a copy of Central ROSC 12 */
						break;
					default:
						ASSERT(0);
						break;
				}
			}
			break;
		default:
			ASSERT(0);
			break;
	}

	return (freq != IGNORE_OSCILLATOR) ? rosc_freq_to_count(avs, freq) : IGNORE_OSCILLATOR;
}

/**
 * Convert voltage to DAC code.
 *
 * @param voltage_daccode	Linear equation for voltage-daccode relation.
 * @param voltage		Voltage (V * SCALING_FACTOR).
 * @return			DAC code.
 */

static dac_code_t
voltage_to_dac_code(linear_eq_t voltage_daccode, uint voltage)
{
	dac_code_t dac_code;

	ASSERT(!(voltage_daccode.slope == 0 && voltage_daccode.intercept == 0));

	dac_code = (dac_code_t)(((voltage_daccode.slope * voltage) / SCALING_FACTOR) + voltage_daccode.intercept);
	AVS_ERROR_IF(dac_code == INVALID_DAC_CODE || dac_code > MAX_DAC_CODE, ("%s: invalid dac_code %u, v=%u\n", __FUNCTION__, dac_code, voltage));

	return dac_code;
}

#if defined(BCMDBG) || defined(AVS_ENABLE_STATUS)

/**
 * Convert DAC code to voltage.
 *
 * @param voltage_daccode	Linear equation for voltage-daccode relation.
 * @param dac_code		DAC code.
 * @return			Voltage (V * SCALING_FACTOR).
 */

static uint
dac_code_to_voltage(linear_eq_t voltage_daccode, dac_code_t dac_code)
{
	ASSERT(!(voltage_daccode.slope == 0 && voltage_daccode.intercept == 0));

	if (dac_code != INVALID_DAC_CODE && voltage_daccode.slope != 0) {
		return ((dac_code - voltage_daccode.intercept) * SCALING_FACTOR) / voltage_daccode.slope;
	}

	return 0;
}

#endif

/**
 * Convert voltage to voltage margin.
 *
 * @param voltage_margin	Linear equation for voltage-margin relation.
 * @param voltage		Voltage (V * SCALING_FACTOR).
 * @return			Voltage margin (V * SCALING_FACTOR).
 */

static int
voltage_to_margin(linear_eq_t voltage_margin, uint voltage)
{
	ASSERT(!(voltage_margin.slope == 0 && voltage_margin.intercept == 0));

	return (int)(((voltage_margin.slope * (int)voltage) / SCALING_FACTOR) + voltage_margin.intercept);
}

/**
 * Read the most recent CENTRAL oscillator count of 8nm chips
 *
 * @param avs		Pointer to AVS context.
 * @param osc_num	Oscillator index.
 * @return		Oscillator count, or INVALID_OSCILLATOR_COUNT on invalid index or read error.
 */

static osc_count_t
read_central_rosc_count_8nm(avs_context_t *avs, uint osc_num)
{
	uint pmb_reg_val;
	uint wdata;
	uint count;

	/* 1. Select the specific ROSC (Multiplexer) */
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (BCHP_AVS_PMB_PVTMON_ID | BCHP_AVS_PMB_PVTMONRO_ROSC_CTRL_STS), osc_num);
	sleep(5);

	/* 2. Disable/Clear Event Counter */
	/* Write the Test Interval but keep the ENABLE bit (0x05000000) low/zero. */
	wdata = BCHP_AVS_TEST_INTERVAL;
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (BCHP_AVS_PMB_PVTMON_ID | BCHP_AVS_PMB_PVTMONRO_ECNTR_CTRL), wdata);
	sleep(5);

	/* 3. Optional: Read back (Flush) */
	pmb_reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (BCHP_AVS_PMB_PVTMON_ID | BCHP_AVS_PMB_PVTMONRO_ECNTR_CTRL), 0x0);
	sleep(5);

	/* 4. Start Event Counter */
	/* Write Test Interval | ENABLE bit */
	wdata = BCHP_AVS_TEST_INTERVAL | BCHP_AVS_ECNTR_CTRL_STS_ECTR_EN_MASK;
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (BCHP_AVS_PMB_PVTMON_ID | BCHP_AVS_PMB_PVTMONRO_ECNTR_CTRL), wdata);

	/* 5. Wait for measurement to complete */
	sleep(1100);

	/* 6. Read Result */
	pmb_reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (BCHP_AVS_PMB_PVTMON_ID | BCHP_AVS_PMB_PVTMONRO_ECNTR_CTRL), 0x0);

	/* 7. Calculate Frequency */
	/* Mask the lower 16 bits */
	count = pmb_reg_val & BCHP_AVS_ANA_COUNT_MASK;
	return count;
}

/**
 * Read the most recent CENTRAL oscillator count.
 *
 * @param avs		Pointer to AVS context.
 * @param osc_num	Oscillator index.
 * @return		Oscillator count, or INVALID_OSCILLATOR_COUNT on invalid index or read error.
 */

static osc_count_t
read_central_rosc_count(avs_context_t *avs, uint osc_num)
{
	int i = PVT_REGISTER_REREAD_COUNT;
	uint count;
	uint32 reg;

	ASSERT(osc_num < avs->osc_num_centrals);

	if (osc_num >= avs->osc_num_centrals) {
		return 0;
	}

	if (BCM6719_CHIP(avs->sih->chip)) {
		return read_central_rosc_count_8nm(avs, osc_num);
	}

	while(i--) {
		reg = read_register(avs, BCHP_AVS_RO_REGISTERS_0_CEN_ROSC_STATUS_0 + (osc_num * 4));
		if (reg & BCHP_AVS_RO_REGISTERS_0_PVT_TESTMODE_MNTR_STATUS_done_MASK) {
			count = reg & BCHP_AVS_RO_REGISTERS_0_CEN_ROSC_STATUS_0_data_MASK;
			return count >= ROSC_DETECT_THRESHOLD ? count : INVALID_OSCILLATOR_COUNT;
		}

		sleep(PVT_REGISTER_REREAD_DELAY_US);
	}

	AVS_ERROR(("%s: failed to read central OSC %u\n", __FUNCTION__, osc_num));

	return INVALID_OSCILLATOR_COUNT;
}

/**
 * Read the most recent REMOTE oscillator for 6 sensors.
 *
 * @param avs		Pointer to AVS context.
 * @param osc_num	Oscillator index.
 * @param count		oscillator count array, or INVALID_OSCILLATOR_COUNT on invalid index or read error.
 */

static void
read_remote_rosc_count_16nm(avs_context_t *avs, uint osc_num, osc_count_t *count)
{
	int i;
	uint32 reg;

	ASSERT(osc_num < avs->osc_num_remotes);
	ASSERT(count != NULL);

	for (i=0; i<NUMBER_OF_SENSORS_16NM; i++)
		count[i] = INVALID_OSCILLATOR_COUNT;

	if (osc_num >= avs->osc_num_remotes) {
		return;
	}

	i = PVT_REGISTER_REREAD_COUNT;
	while (i--) {
		/* Read control register */
		reg = read_register(avs, BCHP_AVS_PMB_S_000U_AVS_ROSC_CONTROL + (osc_num * BCHP_AVS_PMB_OFFSET));
		if ((reg & REMOTE_ROSC_CONTROL_VALID) == REMOTE_ROSC_CONTROL_VALID) {
			/* Read counters */
			sleep(PMB_REMOTE_ROSC_DELAY_US);
			reg = read_register(avs, BCHP_AVS_PMB_S_000U_AVS_ROSC_COUNT + (osc_num * BCHP_AVS_PMB_OFFSET));
			sleep(PMB_REMOTE_ROSC_DELAY_US);

			count[0] = (reg & BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_S_MASK) >> BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_S_SHIFT;
			count[1] = (reg & BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_H_MASK) >> BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_H_SHIFT;

			/* Ignore any remote that returns an oscillator value below the threshold */
			if (count[0] < ROSC_DETECT_THRESHOLD) count[0] = INVALID_OSCILLATOR_COUNT;
			if (count[1] < ROSC_DETECT_THRESHOLD) count[1] = INVALID_OSCILLATOR_COUNT;
			break;
		}

		sleep(PVT_REGISTER_REREAD_DELAY_US);
	}

	if (i == 0)
		AVS_ERROR(("%s: failed to read remote OSC %u\n", __FUNCTION__, osc_num));

	i = PVT_REGISTER_REREAD_COUNT;
	while (i--) {
		/* Read control register */
		reg = read_register(avs, BCHP_AVS_PMB_S_000L_AVS_ROSC_CONTROL + (osc_num * BCHP_AVS_PMB_OFFSET));
		if ((reg & REMOTE_ROSC_CONTROL_VALID) == REMOTE_ROSC_CONTROL_VALID) {
			/* Read counters */
			sleep(PMB_REMOTE_ROSC_DELAY_US);
			reg = read_register(avs, BCHP_AVS_PMB_S_000L_AVS_ROSC_COUNT + (osc_num * BCHP_AVS_PMB_OFFSET));
			sleep(PMB_REMOTE_ROSC_DELAY_US);

			count[2] = (reg & BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_S_MASK) >> BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_S_SHIFT;
			count[3] = (reg & BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_H_MASK) >> BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_H_SHIFT;

			/* Ignore any remote that returns an oscillator value below the threshold */
			if (count[2] < ROSC_DETECT_THRESHOLD) count[2] = INVALID_OSCILLATOR_COUNT;
			if (count[3] < ROSC_DETECT_THRESHOLD) count[3] = INVALID_OSCILLATOR_COUNT;
			break;
		}

		sleep(PVT_REGISTER_REREAD_DELAY_US);
	}

	if (i == 0)
		AVS_ERROR(("%s: failed to read remote OSC %u\n", __FUNCTION__, osc_num));

	i = PVT_REGISTER_REREAD_COUNT;
	while (i--) {
		/* Read control register */
		reg = read_register(avs, BCHP_AVS_PMB_S_000S_AVS_ROSC_CONTROL + (osc_num * BCHP_AVS_PMB_OFFSET));
		if ((reg & REMOTE_ROSC_CONTROL_VALID) == REMOTE_ROSC_CONTROL_VALID) {
			/* Read counters */
			sleep(PMB_REMOTE_ROSC_DELAY_US);
			reg = read_register(avs, BCHP_AVS_PMB_S_000S_AVS_ROSC_COUNT + (osc_num * BCHP_AVS_PMB_OFFSET));
			sleep(PMB_REMOTE_ROSC_DELAY_US);

			count[4] = (reg & BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_S_MASK) >> BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_S_SHIFT;
			count[5] = (reg & BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_H_MASK) >> BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_H_SHIFT;

			/* Ignore any remote that returns an oscillator value below the threshold */
			if (count[4] < ROSC_DETECT_THRESHOLD) count[4] = INVALID_OSCILLATOR_COUNT;
			if (count[5] < ROSC_DETECT_THRESHOLD) count[5] = INVALID_OSCILLATOR_COUNT;
			break;
		}

		sleep(PVT_REGISTER_REREAD_DELAY_US);
	}

	if (i == 0)
		AVS_ERROR(("%s: failed to read remote OSC %u\n", __FUNCTION__, osc_num));
}

/**
 * Read the most recent REMOTE oscillator for 8 sensors.
 *
 * @param avs		Pointer to AVS context.
 * @param osc_num	Oscillator index.
 * @param count		oscillator count array, or INVALID_OSCILLATOR_COUNT on invalid index or read error.
 */

static void
read_remote_rosc_count_8nm(avs_context_t *avs, uint osc_num, osc_count_t *count)
{
	uint32 pmb_reg_val;
	uint32 avs_pmb_slave_id;
	int lcnt = 0;
#if defined(BCMDBG)
	char *remote_rosc_name;
#endif
	int i;

	STATIC_ASSERT(NUMBER_OF_SENSORS_8NM == NUM_ROSCS);

	ASSERT(osc_num < avs->osc_num_remotes);
	ASSERT(count != NULL);

	for (i = 0; i < NUMBER_OF_SENSORS_8NM; i++)
		count[i] = INVALID_OSCILLATOR_COUNT;

	if (osc_num >= avs->osc_num_remotes) {
		return;
	}

	avs_pmb_slave_id = rosc_group[osc_num].rosc_addr;
#if defined(BCMDBG)
	remote_rosc_name = rosc_group[osc_num].name;
	AVS_TRACE(("Collecting Remote ROSC frequencies from Remote %s\n", remote_rosc_name));
#endif

	/* 1. Enable all ROSCs (Iterate through all types) */
	for (i = 0; i < NUM_ROSCS; i++) {
		uint32 ctrl_addr = avs_pmb_slave_id | rosc_defs[i].ctrl_offset;

		/* Write control val0 */
		pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, ctrl_addr, BCHP_AVS_PMB_REMOTE_ROSC_CTR1);
		sleep(100);

		/* Read back */
		pmb_reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, ctrl_addr, 0);
		BCM_REFERENCE(pmb_reg_val);

		/* Write control val1 */
		pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, ctrl_addr, BCHP_AVS_PMB_REMOTE_ROSC_CTR2);
		sleep(100);

		/* Read back */
		pmb_reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, ctrl_addr, 0);
		BCM_REFERENCE(pmb_reg_val);
	}

	/* 2. Poll for Valid Bits */
	while (lcnt < 50) {
		int all_valid = 1; /* Assume true, check if any fail */
		sleep(20);

		for (i = 0; i < NUM_ROSCS; i++) {
			uint32 ctrl_addr = avs_pmb_slave_id | rosc_defs[i].ctrl_offset;

			/* Check valid bit (bit 4, mask 0x10) */
			uint32 reg = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, ctrl_addr, 0);
			int is_valid = (reg & BCHP_AVS_PMB_REMOTE_ROSC_VALID_MASK) >> BCHP_AVS_PMB_REMOTE_ROSC_VALID_SHIFT;

			if (is_valid == 0) {
				all_valid = 0;
			}
		}

		if (all_valid) {
			break; // Exit loop
		} else {
			lcnt++;
		}

		if (lcnt == 50) {
			AVS_ERROR(("%s: failed to read remote OSC %u\n", __FUNCTION__, osc_num));
		}
	}

	/* 3. Read Data and Calculate Frequencies */
	for (i = 0; i < NUM_ROSCS; i++) {
		uint32 data_addr = avs_pmb_slave_id | rosc_defs[i].data_offset;

		/* Read and mask 16 bits */
		count[i] = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, data_addr, 0) & BCHP_AVS_ANA_COUNT_MASK;
	}
}

#if defined(BCMDBG) || defined(WLTEST)

/**
 * Dump counts and frequencies of all remote oscillators
 *
 * @param avs		Pointer to AVS context.
 */

static void
dump_osccnt(avs_context_t *avs)
{
	int i, j, osc_index = 0;
	osc_count_t count[NUMBER_OF_SENSORS_MAX];

	for (i=0; i<avs->osc_num_centrals; i++) {
		count[0] = read_central_rosc_count(avs, i);
		AVS_PRINT(("C OSC%02u count=%05u(%05ukHz)%s\n",
			osc_index, count[0],
			TO_KHZ(rosc_count_to_freq(avs, count[0])),
			count[0] == INVALID_OSCILLATOR_COUNT ? " INVALID" : ""));
		osc_index++;
	}

	for (i=0; i<avs->osc_num_remotes; i++) {
		if (BCM6726_CHIP(avs->sih->chip) || BCM6711_CHIP(avs->sih->chip) || BCM6718_CHIP(avs->sih->chip)) {
			read_remote_rosc_count_16nm(avs, i, count);
			for (j=0; j<NUMBER_OF_SENSORS_16NM; j++) {
				AVS_PRINT(("R OSC%02u count=%05u(%05ukHz)%s\n",
					osc_index - avs->osc_num_centrals, count[j],
					TO_KHZ(rosc_count_to_freq(avs, count[j])),
					count[j] == INVALID_OSCILLATOR_COUNT ? " INVALID" : ""));
				osc_index++;
			}
		} else if (BCM6719_CHIP(avs->sih->chip)) {
			read_remote_rosc_count_8nm(avs, i, count);
			for (j=0; j<NUMBER_OF_SENSORS_8NM; j++) {
				AVS_PRINT(("R OSC%02u count=%05u(%05ukHz)%s\n",
					osc_index - avs->osc_num_centrals, count[j],
					TO_KHZ(rosc_count_to_freq(avs, count[j])),
					count[j] == INVALID_OSCILLATOR_COUNT ? " INVALID" : ""));
				osc_index++;
			}
		}
	}
}

#endif /* BCMDBG || WLTEST */

/**
 * Initialize central and remote oscillators for 8nm chips
 *
 * @param avs		Pointer to AVS context.
 */

static void
initialize_oscillators_8nm(avs_context_t *avs)
{
	uint32 pmb_reg_val;
	uint32 wdata;

	/* --- Step 1: Initial Read Test --- */
	pmb_reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (BCHP_AVS_PMB_PVTMON_ID | BCHP_AVS_PMB_SLAVE_CONFIG_OFFSET), 0x0);
	sleep(5);

	/* --- Step 2: Turn off ROSC Autoscan --- */
	pmb_reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (BCHP_AVS_PMB_PVTMON_ID | BCHP_AVS_PMB_PVTMONRO_ROSC_AUTOSCAN), 0x0);
	sleep(5);

	/* Mask out the MSB (disable autoscan) */
	wdata = pmb_reg_val & BCHP_AVS_AUTOSCAN_MASK_CLEAR;
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (BCHP_AVS_PMB_PVTMON_ID | BCHP_AVS_PMB_PVTMONRO_ROSC_AUTOSCAN), wdata);
	sleep(15);

	/* --- Step 3: Clear ROSC Configuration --- */
	/* Clear Idle Low */
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (BCHP_AVS_PMB_PVTMON_ID | BCHP_AVS_PMB_PVTMONRO_ROSC_IDLE_LO), 0x00000000);
	sleep(5);

	/* Clear Enable Low */
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (BCHP_AVS_PMB_PVTMON_ID | BCHP_AVS_PMB_PVTMONRO_ROSC_EN_LO), 0x00000000);
	sleep(5);

	/* Clear Enable Hi */
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (BCHP_AVS_PMB_PVTMON_ID | BCHP_AVS_PMB_PVTMONRO_ROSC_EN_HI), 0x00000000);
	sleep(5);

	/* --- Step 4: Enable All ROSCs --- */
	/* Set Enable Low (0xFFFFFFFF) */
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (BCHP_AVS_PMB_PVTMON_ID | BCHP_AVS_PMB_PVTMONRO_ROSC_EN_LO), 0xFFFFFFFF);
	sleep(10);

	/* Set Enable Hi (0xFFFFFFFF) */
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (BCHP_AVS_PMB_PVTMON_ID | BCHP_AVS_PMB_PVTMONRO_ROSC_EN_HI), 0xFFFFFFFF);
	sleep(10);
}

/**
 * Initialize central and remote oscillators.
 *
 * @param avs		Pointer to AVS context.
 */

static void
initialize_oscillators(avs_context_t *avs)
{
	int i;

	if (BCM6719_CHIP(avs->sih->chip)) {
		initialize_oscillators_8nm(avs);
		return;
	}

	/* Initialize the sensor sequencer */
	pulse_register(avs, BCHP_AVS_HW_MNTR_SEQUENCER_INIT, 0x1);

	/* Specify the PVT monitor sensors to measure */
	write_register(avs, BCHP_AVS_HW_MNTR_SEQUENCER_MASK_PVT_MNTR, PVT_MONITOR_MASK);

	/* Specify the central oscillators to measure */
	write_register(avs, BCHP_AVS_HW_MNTR_SEQUENCER_MASK_CEN_ROSC_0, CEN_ROSC_MASK_0_16NM);
	write_register(avs, BCHP_AVS_HW_MNTR_SEQUENCER_MASK_CEN_ROSC_1, CEN_ROSC_MASK_1_16NM);

	/* Set reference counter interval */
	write_register(avs, BCHP_AVS_HW_MNTR_ROSC_MEASUREMENT_TIME_CONTROL, ROSC_MEASUREMENT_TIME_CONTROL);

	/* Control counting event for CENTRAL ROSC signal counter */
	write_register(avs, BCHP_AVS_HW_MNTR_ROSC_COUNTING_MODE, 1);		/* Rising edge only */

	/* Configure remote oscillators (which are on the PMB bus) */
	for (i=0; i<avs->osc_num_remotes; i++) {
		/* Enable oscillators, counters, and set to continuous counting mode */
		write_register(avs, BCHP_AVS_PMB_S_000U_AVS_ROSC_CONTROL + (i * BCHP_AVS_PMB_OFFSET),
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_RO_EN_S |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_RO_EN_H |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_ECTR_EN_S |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_ECTR_EN_H |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_CONTINUOUS_S |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_CONTINUOUS_H |
			(ROSC_MEASUREMENT_TIME << BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_TEST_INTERVAL_SHIFT));
		sleep(PMB_REMOTE_ROSC_DELAY_US);
		write_register(avs, BCHP_AVS_PMB_S_000L_AVS_ROSC_CONTROL + (i * BCHP_AVS_PMB_OFFSET),
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_RO_EN_S |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_RO_EN_H |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_ECTR_EN_S |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_ECTR_EN_H |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_CONTINUOUS_S |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_CONTINUOUS_H |
			(ROSC_MEASUREMENT_TIME << BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_TEST_INTERVAL_SHIFT));
		sleep(PMB_REMOTE_ROSC_DELAY_US);
		write_register(avs, BCHP_AVS_PMB_S_000S_AVS_ROSC_CONTROL + (i * BCHP_AVS_PMB_OFFSET),
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_RO_EN_S |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_RO_EN_H |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_ECTR_EN_S |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_ECTR_EN_H |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_CONTINUOUS_S |
			BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_CONTINUOUS_H |
			(ROSC_MEASUREMENT_TIME << BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_TEST_INTERVAL_SHIFT));
		sleep(PMB_REMOTE_ROSC_DELAY_US);
	}
}

/**
 * Convert raw PVT monitor sensor data to value.
 *
 * Conversion formulas are from PVTMON specification v5.2
 *
 * @param pvt		PVT monitor sensor.
 * @param reg		Raw register value.
 * @return		Sensor value, or 0 on error.
 */

static int
pvt_register_to_value(avs_context_t *avs, pvt_t pvt, uint32 reg)
{
	AVS_ERROR_IF(reg == INVALID_PVT_VALUE || reg > MAX_DAC_CODE, ("%s: invalid value %u(0x%x)\n", __FUNCTION__, reg, reg));

	if (reg == INVALID_PVT_VALUE) {
		return 0;
	}

	switch(pvt) {
		case PVT_TEMPERATURE:
			if (BCM6726_CHIP(avs->sih->chip) || BCM6711_CHIP(avs->sih->chip) || BCM6718_CHIP(avs->sih->chip)) {
				/* Convert PVT measurement to temperature, unit is C * SCALING_FACTOR
				 *
				 *	t = 450 - (adc * 0.54956)
				 */
				return FLOAT_TO_INT(450) - ((int)reg * FLOAT_TO_INT(0.54956));
			} else if (BCM6719_CHIP(avs->sih->chip)) {
				/* Convert PVT measurement to temperature, unit is C * SCALING_FACTOR
				 *
				 *	t = 418.67 - (adc * 0.5086)
				 */
				return FLOAT_TO_INT(418.67) - ((int)reg * FLOAT_TO_INT(0.5086));
			}

			ASSERT(FALSE);
			return 0;

		case PVT_1V_0:
			if (BCM6726_CHIP(avs->sih->chip) || BCM6711_CHIP(avs->sih->chip) ||
				BCM6718_CHIP(avs->sih->chip) || BCM6719_CHIP(avs->sih->chip)) {
				/* Convert PVT measurement to voltage, unit is V * SCALING_FACTOR
				 *
				 *	v = adc / 1024 * ADC_FULL_SCALE_VOLTAGE / 0.8
				 *	v = (ADC_FULL_SCALE_VOLTAGE * adc) / 819.2
				 *	v = (ADC_FULL_SCALE_VOLTAGE * adc * 10) / 8192
				 */
				return (reg * avs->voltage_full_scale * 10) / 8192;
			}

			ASSERT(FALSE);
			return 0;

		default:
			ASSERT(FALSE);
			return 0;
	}
}

#if defined(BCMDBG) || defined(AVS_ENABLE_STATUS)

static int
raw_adc_register_to_voltage(avs_context_t *avs, uint32 reg)
{
	AVS_ERROR_IF(reg > MAX_ADC_CODE, ("%s: invalid value %u(0x%x)\n", __FUNCTION__, reg, reg));

	/* Convert raw ADC measurement to voltage, unit is V * SCALING_FACTOR
	 *
	 *	v = adc / 1024 * ADC_FULL_SCALE_VOLTAGE
	 *	v = (ADC_FULL_SCALE_VOLTAGE * adc) / 1024
	 */
	return (reg * avs->voltage_full_scale) / 1024;
}

#endif

static dac_code_t
raw_adc_register_to_dac_code(avs_context_t *avs, uint32 reg)
{
	AVS_ERROR_IF(reg > MAX_ADC_CODE, ("%s: invalid value %u(0x%x)\n", __FUNCTION__, reg, reg));

	if (BCM6726_CHIP(avs->sih->chip) || BCM6711_CHIP(avs->sih->chip) || BCM6718_CHIP(avs->sih->chip)) {
		/* Convert raw ADC measurement to the corresponding DAC code
		 *
		 *	reg = round(1536 - 1.3026 * dac)
		 *	dac = round((1536 - reg) / 1.3026)
		 */
		return (FLOAT_TO_INT(1536) - (reg * SCALING_FACTOR) + SCALING_FACTOR) / FLOAT_TO_INT(1.3026);
	} else if (BCM6719_CHIP(avs->sih->chip)) {
		/* Convert raw ADC measurement to the corresponding DAC code
		 *
		 *	reg = round(1620.3659 - 1.365 * dac)
		 *	dac = round((1620.3659 - reg) / 1.365)
		 */
		return (FLOAT_TO_INT(1620.3659) - (reg * SCALING_FACTOR) + SCALING_FACTOR) / FLOAT_TO_INT(1.365);
	} else {
		return INVALID_DAC_CODE;
	}
}

/**
 * Reset the measurement valid bits of all PVT monitor sensors and central oscillators.
 *
 * @param avs		Pointer to AVS context.
 * @param reset		Category to reset.
 */

static void
reset_measurements(avs_context_t *avs, reset_t reset)
{
	int i;

	if (BCM6719_CHIP(avs->sih->chip)) {
		return;
	}

	if (reset & RESET_PVT) {
		/* Reset PVT monitor sensors */
		pulse_register(avs, BCHP_AVS_HW_MNTR_MEASUREMENTS_INIT_PVT_MNTR, BCHP_AVS_HW_MNTR_MEASUREMENTS_INIT_PVT_MNTR_m_init_pvt_mntr_MASK);
	}

	if (reset & RESET_CENTRAL) {
		/* Reset central oscillators */
		pulse_register(avs, BCHP_AVS_HW_MNTR_MEASUREMENTS_INIT_CEN_ROSC_0, BCHP_AVS_HW_MNTR_MEASUREMENTS_INIT_CEN_ROSC_0_m_init_cen_rosc_MASK);
		if (avs->osc_num_centrals > 31)
			pulse_register(avs, BCHP_AVS_HW_MNTR_MEASUREMENTS_INIT_CEN_ROSC_1, BCHP_AVS_HW_MNTR_MEASUREMENTS_INIT_CEN_ROSC_1_m_init_cen_rosc_MASK);
	}

	if (reset & RESET_REMOTE) {
		/* Reset remote oscillators */
		for (i=0; i<avs->osc_num_remotes; i++) {
			/* Read counters to clear valid bits in counter control registers */
			read_register(avs, BCHP_AVS_PMB_S_000U_AVS_ROSC_COUNT + (i * BCHP_AVS_PMB_OFFSET));
			sleep(PMB_REMOTE_ROSC_DELAY_US);
			read_register(avs, BCHP_AVS_PMB_S_000L_AVS_ROSC_COUNT + (i * BCHP_AVS_PMB_OFFSET));
			sleep(PMB_REMOTE_ROSC_DELAY_US);
			read_register(avs, BCHP_AVS_PMB_S_000S_AVS_ROSC_COUNT + (i * BCHP_AVS_PMB_OFFSET));
			sleep(PMB_REMOTE_ROSC_DELAY_US);
		}
	}
}

/**
 * Read ADC code of the board of 8nm chips
 *
 * @param avs		Pointer to AVS context.
 * @param slice		The target slice of 6719, neglect for other chips
 * @return		Raw sensor value, or INVALID_PVT_VALUE on error.
 */

 static uint32
read_board_adc_8nm(avs_context_t *avs, uint slice)
{
	uint32 avs_pmb_pvtmon_id;
	uint32 pmb_reg_val;

	if (slice == 0) {
		avs_pmb_pvtmon_id = BCHP_AVS_PMB_BASE_ADDR_S0;
	} else {
		avs_pmb_pvtmon_id = BCHP_AVS_PMB_BASE_ADDR_S1;
	}

	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (avs_pmb_pvtmon_id | BCHP_AVS_ANA_CFG_STS_OFFSET), BCHP_AVS_ANA_ADC_CFG_STS_DATA);
	sleep(100);

	pmb_reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (avs_pmb_pvtmon_id | BCHP_AVS_ANA_DATA_OFFSET), 0);
	sleep(100);
	while ((pmb_reg_val & BCHP_AVS_ANA_ADC_DATA_VALID_MASK) != BCHP_AVS_ANA_ADC_DATA_VALID_MASK) {
		pmb_reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (avs_pmb_pvtmon_id | BCHP_AVS_ANA_DATA_OFFSET), 0);
		sleep(100);
	}
	return (pmb_reg_val >> BCHP_AVS_ANA_ADC_DATA_SHIFT) & BCHP_AVS_ANA_ADC_DATA_MASK;
}

/**
 * Read PVT monitor sensor data of 8nm chips
 *
 * @param avs		Pointer to AVS context.
 * @param pvt		PVT monitor sensor.
 * @param slice		The target slice of 6719, neglect for other chips
 * @return		Raw sensor value, or INVALID_PVT_VALUE on error.
 */

static uint32
read_pvt_register_single_8nm(avs_context_t *avs, pvt_t pvt, uint slice)
{
	uint pvtmon_pmb_base_addr;
	uint reg_val;
	uint valid = 0;
	uint lcnt = 0;

	if (slice == 0) {
		pvtmon_pmb_base_addr = BCHP_AVS_PMB_BASE_ADDR_S0;
	} else {
		pvtmon_pmb_base_addr = BCHP_AVS_PMB_BASE_ADDR_S1;
	}

	/* Power Up PVTMON */
	reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (pvtmon_pmb_base_addr | BCHP_AVS_ANA_CFG_STS_OFFSET), 0x0);
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (pvtmon_pmb_base_addr | BCHP_AVS_ANA_CFG_STS_OFFSET), (reg_val | BCHP_AVS_ANA_CFG_STS_PWRUP));
	sleep(1);
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (pvtmon_pmb_base_addr | BCHP_AVS_ANA_CFG_STS_OFFSET), (reg_val | BCHP_AVS_ANA_CFG_STS_PWRUP | BCHP_AVS_ANA_CFG_STS_VTMON_RST));
	sleep(1000);

	/* Turn on Clock and Removed Reset */
	reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (pvtmon_pmb_base_addr | BCHP_AVS_ANA_CFG_STS_OFFSET), 0x0);
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (pvtmon_pmb_base_addr | BCHP_AVS_ANA_CFG_STS_OFFSET),
		(reg_val | BCHP_AVS_ANA_CFG_STS_CLKEN | BCHP_AVS_ANA_CFG_STS_PWRUP | BCHP_AVS_ANA_CFG_STS_VTMON_RST | BCHP_AVS_ANA_CFG_STS_RST));
	sleep(1);

	/* Enable Accumulator set skip length to 5 */
	reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (pvtmon_pmb_base_addr | BCHP_AVS_ANA_ACQ_CFG_OFFSET), 0x0);
	reg_val = reg_val & BCHP_AVS_ANA_ACQ_CFG_MASK;
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (pvtmon_pmb_base_addr | BCHP_AVS_ANA_ACQ_CFG_OFFSET), (reg_val | BCHP_AVS_ANA_ACQ_CFG_SKIP_LEN | BCHP_AVS_ANA_ACQ_CFG_ACCUM_EN));
	sleep(1);

	/* Enable Sensors & Accumulators */
	reg_val = BCHP_AVS_ANA_ACQ_ENABLE_BITS;
	if (pvt == PVT_TEMPERATURE) {
		pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (pvtmon_pmb_base_addr | BCHP_AVS_ANA_ACQ_TMON_OFFSET), reg_val);
		sleep(20);
	} else if (pvt == PVT_1V_0) {
		pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (pvtmon_pmb_base_addr | BCHP_AVS_ANA_ACQ_VMON_1V0_OFFSET), reg_val);
		sleep(20);
	} else {
		ASSERT(FALSE);
		return INVALID_PVT_VALUE;
	}

	/* Poll for Completion */
	while (lcnt < 50) {
		if (pvt == PVT_TEMPERATURE) {
			reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (pvtmon_pmb_base_addr | BCHP_AVS_ANA_ACQ_TMON_OFFSET), 0x0);
		} else {
			reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (pvtmon_pmb_base_addr | BCHP_AVS_ANA_ACQ_VMON_1V0_OFFSET), 0x0);
		}
		valid = (reg_val >> BCHP_AVS_ANA_ACQ_VALID_SHIFT) & 0x1;

		if (valid != 1) {
			lcnt++;
		} else {
			break;
		}

		if (lcnt == 50) {
			AVS_ERROR((" Error: pvtmon_temp: TMON/1V0 Accum was always busy and never valid may need to extend loop\n"));
			return INVALID_PVT_VALUE;
		}
		sleep(15);
	}

	if (pvt == PVT_TEMPERATURE) {
		return reg_val & BCHP_AVS_ANA_ACQ_TMON_MASK;
	} else {
		return reg_val & BCHP_AVS_ANA_ACQ_VMON_MASK;
	}
}

/**
 * Read PVT monitor sensor data.
 *
 * The sensor sequencer continuously measures all relevant sensors, and this function returns the
 * result of the last measurement. Use @see reset_measurements to clear 'measurement valid' bits to
 * make sure this function polls the register until a new measurement is completed.
 *
 * @param avs		Pointer to AVS context.
 * @param pvt		PVT monitor sensor.
 * @param slice		The target slice of 6719, neglect for other chips
 * @return		Raw sensor value, or INVALID_PVT_VALUE on error.
 */

static uint32
read_pvt_register_single(avs_context_t *avs, pvt_t pvt, uint slice)
{
	int i = PVT_REGISTER_REREAD_COUNT;
	uint32 reg;

	if (BCM6719_CHIP(avs->sih->chip)) {
		return read_pvt_register_single_8nm(avs, pvt, slice);
	}

	while(i--) {
		switch(pvt) {
			case PVT_TEMPERATURE:
				reg = read_register(avs, BCHP_AVS_RO_REGISTERS_0_PVT_TEMPERATURE_MNTR_STATUS);
				break;
			case PVT_1V_0:
				reg = read_register(avs, BCHP_AVS_RO_REGISTERS_0_PVT_1V_0_MNTR_STATUS);
				break;
			default:
				ASSERT(FALSE);
				return INVALID_PVT_VALUE;
		}

		/* Check if we got a valid reading */
		if (reg & BCHP_AVS_RO_REGISTERS_0_PVT_TESTMODE_MNTR_STATUS_done_MASK) {
			ASSERT(reg & BCHP_AVS_RO_REGISTERS_0_PVT_TESTMODE_MNTR_STATUS_valid_data_MASK);
			return (reg & BCHP_AVS_RO_REGISTERS_0_PVT_TESTMODE_MNTR_STATUS_data_MASK);
		}

		sleep(PVT_REGISTER_REREAD_DELAY_US);
	}

	AVS_ERROR(("%s: failed to read pvt %u\n", __FUNCTION__, pvt));

	return INVALID_PVT_VALUE;
}

/**
 * Read PVT monitor sensor data with averaging.
 *
 * Calls @see read_pvt_register_single multiple times and returns the average value.
 *
 * @param avs		Pointer to AVS context.
 * @param pvt		PVT monitor sensor.
 * @param averaging	Calculate average of 2^averaging measurements.
 * @param slice		The target slice of 6719, neglect for other chips
 * @return		Raw sensor value, or INVALID_PVT_VALUE on error.
 */

static uint32
read_pvt_register(avs_context_t *avs, pvt_t pvt, uint averaging, uint slice)
{
	if (averaging == 0) {
		return read_pvt_register_single(avs, pvt, slice);
	} else {
		uint i = 1U << averaging;
		uint32 value, total = 0;

		while(i--) {
			value = read_pvt_register_single(avs, pvt, slice);
			if (value == INVALID_PVT_VALUE) {
				return value;
			}
			total += value;
			if (i != 0) {
				reset_measurements(avs, RESET_PVT);
				sleep(PVT_REGISTER_READ_DELAY_US);
			}
		}

		return total >> averaging;
	}
}

/**
 * Read PVT monitor sensor data and convert to value.
 *
 * @param avs		Pointer to AVS context.
 * @param pvt		PVT monitor sensor.
 * @param averaging	Calculate average of 2^averaging measurements.
 * @param slice		The target slice of 6719, neglect for other chips
 * @return		Sensor value, or INVALID_PVT_VALUE on error.
 */

static int
read_pvt_value(avs_context_t *avs, pvt_t pvt, uint averaging, uint slice)
{
	if (BCM6719_CHIP(avs->sih->chip) && (slice == 1) &&
		!avs->slice1_powered) {
		/* 6719/6721 slice 1 is already powered down */
		return 0;
	}

	return pvt_register_to_value(avs, pvt, read_pvt_register(avs, pvt, averaging, slice));
}

/**
 * Configure the PVTMON function mode.
 *
 * @param avs		Pointer to AVS context.
 * @param mode		Function mode.
 */

static void
set_function_mode(avs_context_t *avs, uint32 mode, bool force)
{
	ASSERT(mode <= BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_EXPERT);

	if (force == FALSE && mode == avs->function_mode) {
		return;
	}

	/* When switching to DAC driving mode, make sure DAC is configured correctly */
	ASSERT(mode != BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_DAC_DRIVE || avs->dac_enabled == TRUE);
	ASSERT(mode != BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_DAC_DRIVE || avs->dac_code != INVALID_DAC_CODE);

	/* Set new mode */
	if (BCM6719_CHIP(avs->sih->chip)) {
		pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (BCHP_AVS_PMB_BASE_ADDR_S0 | BCHP_AVS_ANA_CTRL_LO_OFFSET), mode << 10);
		sleep(100);
		pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (BCHP_AVS_PMB_BASE_ADDR_S1 | BCHP_AVS_ANA_CTRL_LO_OFFSET), mode << 10);
	} else {
		modify_register(avs, BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL,
			mode << BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_SHIFT,
			BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_MASK);
	}

	avs->function_mode = mode;
}

/**
 * Set/reset the LVM bit.
 *
 * @param avs		Pointer to AVS context.
 * @param enable	TRUE to set LVM bit.
 */

static inline void
set_LVM_enable(avs_context_t *avs, bool enable)
{
	ASSERT(BCM6726_CHIP(avs->sih->chip));

	AVS_TRACE(("%s: LVM=%u\n", __FUNCTION__, enable));

	write_pmu_register(avs, PMU_CHIPCTL0, FORCE_MEM_LVM_EN, enable? FORCE_MEM_LVM_EN : 0);
	avs->lvm_state = enable;
}

/**
 * Set the LVM flag if needed.
 *
 * Some LL SRAM memories in 28nm require enabling of the Low Voltage Mode (LVM) input
 * if the voltage is below 0.9V.
 *
 * @param avs		Pointer to AVS context.
 * @param voltage	Current voltage, or 0 to measure it.
 */

static void
check_LVM(avs_context_t *avs, uint voltage)
{
	if (LVM_SUPPORT(avs->sih)) {
		bool enable;

		/* Read curent voltage if needed */
		if (voltage == 0) {
			voltage = read_pvt_value(avs, PVT_1V_0, PVT_AVERAGING_FAST, 0);
		}

		if (avs->lvm_state == FALSE && voltage <= avs->lvm_en_threshold) {
			enable = TRUE;
		} else if (avs->lvm_state == TRUE && voltage > (avs->lvm_en_threshold + MV_TO_INT(LVM_ENABLE_HYSTERESIS))) {
			enable = FALSE;
		} else {
			return;
		}

		set_LVM_enable(avs, enable);
	}
}

#ifdef AVS_GET_BOARD_DAC_CODE

/**
 * Determine the DAC code corresponding to the open loop regulator feedback voltage.
 *
 * @note This changes the AVS function mode.
 *
 * @param avs		Pointer to AVS context.
 * @return		DAC code, or INVALID_DAC_CODE on error.
 */

static dac_code_t
get_board_dac_code(avs_context_t *avs)
{
	uint32 reg;
	dac_code_t dac_code = INVALID_DAC_CODE;

	/*
	 * Set PVTMON function mode to measure the feedback voltage (Vfb) of the external
	 * regulator through pad_ADC
	 */
	set_function_mode(avs, BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_MEASURE_PAD_ADC, FALSE);

	sleep(avs->reg_settle_time);	/* Allow for settling */
	reset_measurements(avs, RESET_PVT);

	/* Read any PVT to get Vfb */
	if (BCM6719_CHIP(avs->sih->chip)) {
		reg = read_board_adc_8nm(avs, 0);
	} else {
		reg = read_pvt_register(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 0);
	}
	if (reg != INVALID_PVT_VALUE) {
		/* Convert the ADC value to the DAC code corresponding to Vfb */
		dac_code = raw_adc_register_to_dac_code(avs, reg);
		if (dac_code == INVALID_DAC_CODE || dac_code > MAX_DAC_CODE) {
			AVS_ERROR(("%s: invalid DAC code, reg=%u(0x%08x) dac_code=%u\n", __FUNCTION__, reg, reg, dac_code));
			return INVALID_DAC_CODE;
		}
	}

	AVS_TRACE(("%s: adc_code=%u Vfb=%umV dac_code=%u\n", __FUNCTION__, reg, TO_MV(raw_adc_register_to_voltage(avs, reg)), dac_code));

#if defined(BCMDBG) || defined(AVS_ENABLE_STATUS)
	avs->board_dac_code   = dac_code;
	avs->voltage_feedback = raw_adc_register_to_voltage(avs, reg);
#endif

	return dac_code;
}

#endif /* AVS_GET_BOARD_DAC_CODE */

static void
set_dac_enable(avs_context_t *avs, bool enable, bool force)
{
	if (force == FALSE && avs->dac_enabled == enable) {
		return;
	}

	if (enable == FALSE) {
		avs->dac_code     = INVALID_DAC_CODE;
		avs->dac_code_min = INVALID_DAC_CODE;
		avs->dac_code_max = INVALID_DAC_CODE;
	}

	if (BCM6719_CHIP(avs->sih->chip)) {
		avs->dac_enabled = enable;
		return;
	}

	/* When disabling the DAC, make sure we are not in DAC driving mode */
	ASSERT(enable || avs->function_mode != BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_DAC_DRIVE);

	/* Set DAC state */
	modify_register(avs, BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL,
		enable ? BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_DAC_ENABLE : 0,
		BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_DAC_ENABLE);

	avs->dac_enabled = enable;
}

/**
 * Write DAC code.
 *
 * This function writes the specified code to the DAC register and enables the DAC
 * if needed.
 *
 * @param avs		Pointer to AVS context.
 * @param slice		The target slice of 6719, neglect for other chips
 * @param dac_code	DAC code.
 */

static void
write_dac_code_8nm(avs_context_t *avs, uint32 slice, dac_code_t dac_code)
{
	uint32 avs_pmb_pvtmon_id;
	uint32 pmb_reg_val;
	uint32 ana_dac_data;

	if (slice == 0) {
		avs_pmb_pvtmon_id = BCHP_AVS_PMB_BASE_ADDR_S0;
	} else {
		avs_pmb_pvtmon_id = BCHP_AVS_PMB_BASE_ADDR_S1;
	}

	pmb_reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (avs_pmb_pvtmon_id | BCHP_AVS_ANA_DATA_OFFSET), 0);
	sleep(100);

	ana_dac_data = (pmb_reg_val & (~BCHP_AVS_ANA_ADC_CODE_MASK)) | dac_code;
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (avs_pmb_pvtmon_id | BCHP_AVS_ANA_DATA_OFFSET), ana_dac_data);
	sleep(100);

	pmb_reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (avs_pmb_pvtmon_id | BCHP_AVS_ANA_DATA_OFFSET), 0);
	BCM_REFERENCE(pmb_reg_val);
	sleep(100);

	pmb_reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (avs_pmb_pvtmon_id | BCHP_AVS_ANA_CTRL_LO_OFFSET), 0);
	BCM_REFERENCE(pmb_reg_val);
	sleep(10);

	pmb_reg_val = BCHP_AVS_ANA_ADC_DATA_CTRL;
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (avs_pmb_pvtmon_id | BCHP_AVS_ANA_CTRL_LO_OFFSET), pmb_reg_val);
	sleep(100);

	pmb_reg_val = pmb_access(avs, BCHP_AVS_PMB_READ_MODE, (avs_pmb_pvtmon_id | BCHP_AVS_ANA_CFG_STS_OFFSET), 0);
	BCM_REFERENCE(pmb_reg_val);
	sleep(10);

	pmb_reg_val = BCHP_AVS_ANA_ADC_CFG_STS_DATA;
	pmb_access(avs, BCHP_AVS_PMB_WRITE_MODE, (avs_pmb_pvtmon_id | BCHP_AVS_ANA_CFG_STS_OFFSET), pmb_reg_val);
	sleep(100);
}

/**
 * Write DAC code.
 *
 * This function writes the specified code to the DAC register and enables the DAC
 * if needed.
 *
 * @param avs		Pointer to AVS context.
 * @param dac_code	DAC code.
 */

static void
write_dac_code(avs_context_t *avs, dac_code_t dac_code)
{
	AVS_TRACE(("%s: code=%u\n", __FUNCTION__, dac_code));

	ASSERT(dac_code != INVALID_DAC_CODE && dac_code <= MAX_DAC_CODE);

	if (BCM6719_CHIP(avs->sih->chip)) {
		write_dac_code_8nm(avs, 0, dac_code);
		write_dac_code_8nm(avs, 1, dac_code);
		return;
	}

	/* Write DAC code */
	write_register(avs, BCHP_AVS_PVT_MNTR_CONFIG_DAC_CODE, dac_code & BCHP_AVS_PVT_MNTR_CONFIG_DAC_CODE_dac_code_MASK);
	write_register(avs, BCHP_AVS_PVT_MNTR_CONFIG_DAC_CODE_PROGRAMMING_ENABLE, 1);

	/* Make sure DAC is enabled */
	set_dac_enable(avs, TRUE, FALSE);

	/* If switching to DAC drive mode, charge the Cdac capacitor first to avoid a voltage spike */
	if (avs->function_mode != BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_DAC_DRIVE) {
		AVS_TRACE(("%s: charging Cdac (%u)\n", __FUNCTION__, avs->function_mode));
		set_function_mode(avs, BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_VTMON_DAC, TRUE);
		sleep(DAC_CAP_CHARGE_TIME_US);
	}

	/* Make sure we are in DAC driving mode */
	set_function_mode(avs, BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_DAC_DRIVE, FALSE);

	sleep(avs->reg_settle_time);	/* Allow for settling */

	/* Read current voltage and update LVM state if needed */
	reset_measurements(avs, RESET_PVT);
	check_LVM(avs, 0);
}

/**
 * Reset AVS algorithm and restore hardware to defaults.
 *
 * @param avs		Pointer to AVS context.
 */

static void
avs_reset_internal(avs_context_t *avs)
{
	AVS_TRACE(("%s\n", __FUNCTION__));

	/* Stop controlling the voltage */
	set_function_mode(avs, BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_VTMON, TRUE);
	set_dac_enable(avs, FALSE, TRUE);

	if (LVM_SUPPORT(avs->sih)) {
		/* Release memory LVM control */
		sleep(avs->reg_settle_time);
		set_LVM_enable(avs, FALSE);

		ASSERT(BCM6726_CHIP(avs->sih->chip));
		write_pmu_register(avs, PMU_CHIPCTL0, PMU_RSRC_CNTRL_LVM_EN, PMU_RSRC_CNTRL_LVM_EN);
	}

	/* Power down PVT monitor */
	/* Disable ROSCs */

	avs->initialized = FALSE;
	avs->iterations = 0;
}

/**
 * Set the DAC output voltage.
 *
 * If DAC stepping is enabled, large voltage adjustments are split up in multiple smaller steps
 * in order to avoid voltage spikes on certain boards.
 *
 * @param avs		Pointer to AVS context.
 * @param dac_code	New DAC code.
 */

static void
set_dac_voltage(avs_context_t *avs, dac_code_t dac_code)
{
	int delta, step_size;
	uint steps;

	AVS_ERROR_IF(dac_code == INVALID_DAC_CODE || dac_code > MAX_DAC_CODE, ("%s: invalid dac_code %u\n", __FUNCTION__, dac_code));

	/* After the convergence process (when the relation between voltage and DAC code is known)
	 * we calculated the DAC codes corresponding to the minimum and maximum allowable chip voltage.
	 * Make sure the new DAC code is within the allowable range.
	 */
	if (avs->dac_code_min != INVALID_DAC_CODE && avs->dac_code_max != INVALID_DAC_CODE) {
		dac_code = MIN(dac_code, avs->dac_code_max);
		dac_code = MAX(dac_code, avs->dac_code_min);
	}

	if (dac_code == INVALID_DAC_CODE || dac_code > MAX_DAC_CODE) {
		return;
	}

	if (dac_code == avs->dac_code) {
		return;
	}

	AVS_TRACE(("%s: old_code=%u new_code=%u limits=%u/%u\n", __FUNCTION__,
		avs->dac_code, dac_code, avs->dac_code_min, avs->dac_code_max));

	/* Only do DAC stepping if the cached DAC code is valid */
	if (avs->use_dac_stepping == TRUE && avs->dac_code != INVALID_DAC_CODE) {
		delta     = (int)(dac_code - avs->dac_code);
		steps     = ABS(delta) / DAC_STEP_SIZE;
		step_size = (dac_code > avs->dac_code) ? DAC_STEP_SIZE : -DAC_STEP_SIZE;

		while(steps--) {
			avs->dac_code += step_size;
			write_dac_code(avs, avs->dac_code);
		}
	}

	/* Set final value */
	if (avs->dac_code != dac_code) {
		avs->dac_code = dac_code;
		write_dac_code(avs, dac_code);
	}

	/* Make sure subsequent sensor reads return updated values */
	if (avs->tracking)
		reset_measurements(avs, RESET_CENTRAL | RESET_REMOTE);

	if (BCM6719_CHIP(avs->sih->chip)) {
		AVS_TRACE(("v=%umV (slice1 v=%umV)\n",
			TO_MV(read_pvt_value(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 0)),
			TO_MV(read_pvt_value(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 1))));
	} else {
		AVS_TRACE(("v=%umV\n", TO_MV(read_pvt_value(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 0))));
	}

	btrace(avs->osh, BTRACE_EVT_CAT_AVS, BTRACE_EVT_TYPE_AVS_VADJUST, TO_MV(read_pvt_value(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 0)));
}

/**
 * Helper function to check the thresholds of the specified oscillator.
 *
 * This function uses linear oscillator indices, where central and remote oscillators are mapped
 * to a linear range from 0 to (NUMBER_OF_CENTRALS + 2 * NUMBER_OF_REMOTES) to make iteration easier.
 * For 16nm chips, remote oscillators are 6 * NUMBER_OF_REMOTES
 *
 * The increase and decrease flags will be manipulated to implement a hysteresis. The increase
 * flag is assumed to be cleared and the decrease flag is assumed to be set before checking
 * the first threshold.
 *
 * @param avs		Pointer to AVS context.
 * @param osc_index	Linear oscillator index.
 * @param count		Current oscillator count.
 * @param increase	Pointer to increase flag.
 * @param decrease	Pointer to decrease flag.
 */

static void
check_thresholds(avs_context_t *avs, uint osc_index, osc_count_t count, bool *increase, bool *decrease)
{
	ASSERT(increase != NULL && decrease != NULL);

	AVS_TRACE(("%c OSC%02d ",
		osc_index < avs->osc_num_centrals ? 'C' : 'R',
		osc_index < avs->osc_num_centrals ? osc_index : osc_index - avs->osc_num_centrals));

	if (avs->thresholds[osc_index].low == IGNORE_OSCILLATOR && count != INVALID_OSCILLATOR_COUNT) {
		/* Oscillator is configured to ignore */
		AVS_TRACE(("IGNORE\n"));
		return;
	}

	if (count == INVALID_OSCILLATOR_COUNT) {
		/* Oscillator is returning invalid counts, ignore */
		AVS_TRACE(("INVALID\n"));
		AVS_ERROR(("%s: invalid count for %c OSC%02d\n", __FUNCTION__,
			osc_index < avs->osc_num_centrals ? 'C' : 'R',
			osc_index < avs->osc_num_centrals ? osc_index : osc_index - avs->osc_num_centrals));
		return;
	}

	AVS_TRACE(("count=%04u threshold=%04u/%04u ", count,
		avs->thresholds[osc_index].low,
		avs->thresholds[osc_index].high));

	if (count < avs->thresholds[osc_index].low) {
		*increase = TRUE;
		AVS_TRACE(("LOW\n"));
	} else if (count < avs->thresholds[osc_index].high) {
		*decrease = FALSE;
		AVS_TRACE(("OK\n"));
	} else {
		AVS_TRACE(("HIGH\n"));
	}
}

/**
 * Track the performance of all oscillators and adjust the voltage if needed.
 *
 * This function is to be called periodically.
 *
 * @param avs		Pointer to AVS context.
 * @return		BCME_OK on success.
 */

static int
track(avs_context_t *avs)
{
	int i, osc_index = 0;
	uint voltage, duration;
	uint voltage1 = 0;
	bool increase = FALSE, decrease = TRUE;
	osc_count_t count[NUMBER_OF_SENSORS_MAX];
	uint64 tracking_start = OSL_SYSUPTIME_US();

	ASSERT(avs->initialized == TRUE);

	voltage = (uint)read_pvt_value(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 0);

	avs->last_voltage  = voltage;
	avs->last_avs_temp = (int)read_pvt_value(avs, PVT_TEMPERATURE, PVT_AVERAGING_FAST, 0);

	if (BCM6719_CHIP(avs->sih->chip)) {
		voltage1 = (uint)read_pvt_value(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 1);
		avs->last_voltage1 = voltage1;
		avs->last_avs_temp1 = (int)read_pvt_value(avs, PVT_TEMPERATURE, PVT_AVERAGING_FAST, 1);
	}

	btrace(avs->osh, BTRACE_EVT_CAT_AVS, BTRACE_EVT_TYPE_AVS_TRACK, TO_MDC(avs->last_avs_temp));

	if (avs->tracking == FALSE) {
		if (avs->dac_code_setting) {
			set_dac_voltage(avs, avs->dac_code_setting);
			avs->dac_code_setting = 0;
		}

#if defined(BCMDBG) || defined(WLTEST)
		if (avs->osccnt_dump) {
			dump_osccnt(avs);
			avs->osccnt_dump = FALSE;
		}
#endif

		return BCME_OK;
	}

#if defined(BCMDBG) || defined(AVS_ENABLE_STATUS)
	avs->voltage_range[0] = avs->voltage_range[0] ? MIN(avs->voltage_range[0], voltage) : voltage;
	avs->voltage_range[1] = MAX(avs->voltage_range[1], voltage);

	avs->temp_range[0] = avs->temp_range[0] ? MIN(avs->temp_range[0], avs->last_avs_temp) : avs->last_avs_temp;
	avs->temp_range[1] = avs->temp_range[1] ? MAX(avs->temp_range[1], avs->last_avs_temp) : avs->last_avs_temp;

	if (BCM6719_CHIP(avs->sih->chip)) {
		avs->voltage_range1[0] = avs->voltage_range1[0] ? MIN(avs->voltage_range1[0], voltage1) : voltage1;
		avs->voltage_range1[1] = MAX(avs->voltage_range1[1], voltage1);

		avs->temp_range1[0] = avs->temp_range1[0] ? MIN(avs->temp_range1[0], avs->last_avs_temp1) : avs->last_avs_temp1;
		avs->temp_range1[1] = avs->temp_range1[1] ? MAX(avs->temp_range1[1], avs->last_avs_temp1) : avs->last_avs_temp1;
	}
#endif

	if (BCM6719_CHIP(avs->sih->chip)) {
		AVS_TRACE(("%s: v=%umV (slice1 v=%umV) dac_code=%u AVStemp=%dmdC (slice1 AVStemp=%dmdC)\n",
			__FUNCTION__, TO_MV(voltage), TO_MV(voltage1), avs->dac_code,
			TO_MDC(avs->last_avs_temp), TO_MDC(avs->last_avs_temp1)));
	} else {
		AVS_TRACE(("%s: v=%umV dac_code=%u AVStemp=%dmdC LVM=%u\n",
			__FUNCTION__, TO_MV(voltage), avs->dac_code,
			TO_MDC(avs->last_avs_temp), avs->lvm_state));
	}

	if ((avs->local_fit_v_start == TO_MV(avs->vlimit_high)) &&
	    (avs->local_fit_v_start == TO_MV(avs->vlimit_low))) {
		/*
		 * Track the voltage to the specific voltage and stop the tracking
		 */
		if (TO_MV(voltage) == avs->local_fit_v_start) {
			AVS_TRACE(("%s: tracking to %umV dac_code=%u\n", __FUNCTION__, TO_MV(voltage), avs->dac_code));
			return RET_STOPTRACKING;
		}
	}

	/*
	 * Check voltage limits to determine if voltage should be adjusted. These limits take
	 * precedence over oscillator thresholds.
	 */

	if (voltage < avs->vlimit_low) {
		if ((avs->warnings & WARNING_VLIMIT_LOW) == 0) {
			AVS_TRACE(("lower voltage limit reached, current=%umV min=%umV\n", TO_MV(voltage), TO_MV(avs->vlimit_low)));
			avs->warnings |= WARNING_VLIMIT_LOW;
		}
		increase = TRUE;
	} else if (voltage > avs->vlimit_high) {
		if ((avs->warnings & WARNING_VLIMIT_HIGH) == 0) {
			AVS_TRACE(("upper voltage limit reached, current=%umV max=%umV\n", TO_MV(voltage), TO_MV(avs->vlimit_high)));
			avs->warnings |= WARNING_VLIMIT_HIGH;
		}
	} else if (BCM6719_CHIP(avs->sih->chip) && (voltage1 < avs->vlimit_low)) {
		if ((avs->warnings & WARNING_VLIMIT_LOW) == 0) {
			AVS_TRACE(("lower voltage limit reached, slice1 current=%umV min=%umV\n", TO_MV(voltage1), TO_MV(avs->vlimit_low)));
			avs->warnings |= WARNING_VLIMIT_LOW;
		}
		increase = TRUE;
	} else if (BCM6719_CHIP(avs->sih->chip) && (voltage1 > avs->vlimit_high)) {
		if ((avs->warnings & WARNING_VLIMIT_HIGH) == 0) {
			AVS_TRACE(("upper voltage limit reached, slice1 current=%umV max=%umV\n", TO_MV(voltage1), TO_MV(avs->vlimit_high)));
			avs->warnings |= WARNING_VLIMIT_HIGH;
		}
	} else {
		/*
		 * Check all oscillator thresholds to determine if voltage should be adjusted
		 *
		 * Note that this can cause oscillations if oscillator performance requires the voltage
		 * to be increased above the upper threshold, or to be decreased below the lower
		 * threshold.
		 *
		 * Increase the voltage if ANY oscillator is below its low threshold, decrease if ALL
		 * oscillators are above their high threshold. If this adjustment causes the voltage to
		 * exceed the allowed range, it will be adjusted the next time.
		 */

#ifdef BCMDBG
		for(i=0; i<avs->osc_num_centrals; i++)
#else
		for(i=0; i<avs->osc_num_centrals && increase == FALSE; i++)
#endif /* BCMDBG */
		{
			check_thresholds(avs, osc_index++, read_central_rosc_count(avs, i), &increase, &decrease);
		}

#ifdef BCMDBG
		for(i=0; i<avs->osc_num_remotes; i++)
#else
		for(i=0; i<avs->osc_num_remotes && increase == FALSE; i++)
#endif /* BCMDBG */
		{
			if (BCM6726_CHIP(avs->sih->chip) || BCM6711_CHIP(avs->sih->chip) || BCM6718_CHIP(avs->sih->chip)) {
				read_remote_rosc_count_16nm(avs, i, count);
				check_thresholds(avs, osc_index++, count[0], &increase, &decrease);
				check_thresholds(avs, osc_index++, count[1], &increase, &decrease);
				check_thresholds(avs, osc_index++, count[2], &increase, &decrease);
				check_thresholds(avs, osc_index++, count[3], &increase, &decrease);
				check_thresholds(avs, osc_index++, count[4], &increase, &decrease);
				check_thresholds(avs, osc_index++, count[5], &increase, &decrease);
			} else if (BCM6719_CHIP(avs->sih->chip)) {
				read_remote_rosc_count_8nm(avs, i, count);
				check_thresholds(avs, osc_index++, count[0], &increase, &decrease);
				check_thresholds(avs, osc_index++, count[1], &increase, &decrease);
				check_thresholds(avs, osc_index++, count[2], &increase, &decrease);
				check_thresholds(avs, osc_index++, count[3], &increase, &decrease);
				check_thresholds(avs, osc_index++, count[4], &increase, &decrease);
				check_thresholds(avs, osc_index++, count[5], &increase, &decrease);
				check_thresholds(avs, osc_index++, count[6], &increase, &decrease);
				check_thresholds(avs, osc_index++, count[7], &increase, &decrease);
			}
		}

		if (increase == TRUE) {
			if (BCM6719_CHIP(avs->sih->chip)) {
				AVS_TRACE(("%s: voltage %umV (slice1 %umV) LOW\n", __FUNCTION__, TO_MV(voltage), TO_MV(voltage1)));
			} else {
				AVS_TRACE(("%s: voltage %umV LOW\n", __FUNCTION__, TO_MV(voltage)));
			}
		} else if (decrease == TRUE) {
			if (BCM6719_CHIP(avs->sih->chip)) {
				AVS_TRACE(("%s: voltage %umV (slice1 %umV) HIGH\n", __FUNCTION__, TO_MV(voltage), TO_MV(voltage1)));
			} else {
				AVS_TRACE(("%s: voltage %umV HIGH\n", __FUNCTION__, TO_MV(voltage)));
			}
		} else {
			if (BCM6719_CHIP(avs->sih->chip)) {
				AVS_TRACE(("%s: voltage %umV (slice1 %umV) OK\n", __FUNCTION__, TO_MV(voltage), TO_MV(voltage1)));
			} else {
				AVS_TRACE(("%s: voltage %umV OK\n", __FUNCTION__, TO_MV(voltage)));
			}
		}
	}

	if (increase == TRUE) {
		/* Current voltage is too low, adjust */
		set_dac_voltage(avs, avs->dac_code + DAC_ADJUST_SIZE);
		avs->dac_adjustments[1]++;
	} else if (decrease == TRUE) {
		/* Current voltage is too high, adjust */
		set_dac_voltage(avs, avs->dac_code - MIN(avs->dac_code, DAC_ADJUST_SIZE));
		avs->dac_adjustments[0]++;
	}

	duration = (uint)(OSL_SYSUPTIME_US() - tracking_start);
	AVS_TRACE(("%s: tracking took %uus\n", __FUNCTION__, duration));

#if defined(BCMDBG) || defined(AVS_ENABLE_STATUS)
	avs->dac_range[0] = avs->dac_range[0] ? MIN(avs->dac_range[0], avs->dac_code) : avs->dac_code;
	avs->dac_range[1] = MAX(avs->dac_range[1], avs->dac_code);

	avs->last_track_time_us = duration;
#endif

	return BCME_OK;
}

#ifdef AVS_FIND_NOMINAL_VOLTAGE

/**
 * Find the DAC code corresponding to the defined nominal (open loop) voltage.
 *
 * This function is called during AVS initialization. At that time, the DAC_code-voltage relation
 * is not yet known, so we need to iteratively adjust the DAC code until we arrive close to the
 * nominal voltage.
 *
 * @param avs			Pointer to AVS context.
 * @param initial_dac_code	Initial DAC code.
 * @return			Determined DAC code, or initial_dac_code on error.
 */

static dac_code_t
find_nominal_voltage(avs_context_t *avs, dac_code_t initial_dac_code)
{
	int iterations = NOMINAL_VOLTAGE_MAX_ITERATIONS;
	int voltage_delta = 0, dac_adjust;
	uint voltage;
	dac_code_t dac_code = initial_dac_code;

	AVS_TRACE(("%s: v=%umV initial_dac=%u\n", __FUNCTION__, avs->local_fit_v_start, dac_code));

	while(iterations--) {
		/* Measure voltage for the current DAC code */
		set_dac_voltage(avs, dac_code);
		voltage = (uint)read_pvt_value(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 0);

		/* Default to the initial DAC code if voltage range is exceeded */
		if (voltage > avs->vlimit_high ||
		    voltage < avs->vlimit_low) {
			AVS_ERROR(("voltage range exceeded, dac_code=%u v=%dmV\n", dac_code, TO_MV(voltage)));
			return initial_dac_code;
		}

		voltage_delta = (int)(voltage - MV_TO_INT(avs->local_fit_v_start));

		AVS_TRACE(("dac_code=%u v=%umV delta=%dmV\n", dac_code, TO_MV(voltage), TO_MV(voltage_delta)));

		/* Exit if the measured voltage is within the required range */
		if (ABS(voltage_delta) <= MV_TO_INT(NOMINAL_VOLTAGE_MAX_ERR)) {
			return dac_code;
		}

		/* Adjust the current DAC code based on how far away we are from the target voltage */
		ASSERT(avs->dac_vstep != 0);
		dac_adjust = -((voltage_delta * 1000 /* mV */) / (int)avs->dac_vstep);
		if (dac_adjust == 0) {
			dac_adjust = (voltage_delta > 0 ? -1 : 1);
		}

		dac_code += dac_adjust;

		/* Default to the initial DAC code if the calculated code exceeds the
		   minimum or maximum limit */
		if ((uint)dac_code > MAX_DAC_CODE) {
			AVS_ERROR(("%s: DAC range exceeded (%u/%u/%d/%d/%u)\n", __FUNCTION__,
				voltage, dac_code, dac_adjust, voltage_delta, avs->dac_vstep));
			return initial_dac_code;
		}
	}

	/* Default to the initial DAC code if we can't reach the nominal voltage */
	AVS_ERROR(("%s: could not reach the nominal voltage, delta=%dmV\n", __FUNCTION__, TO_MV(voltage_delta)));
	return initial_dac_code;
}

#endif /* AVS_FIND_NOMINAL_VOLTAGE */

/**
 * Initialize the lower and upper performance thresholds (target frequencies) of all central
 * and remote oscillators.
 *
 * @param avs		Pointer to AVS context.
 * @param context	Pointer to the prediction context data structure containing the results
 *			from the prediction algorithm.
 */

static void
initialize_thresholds(avs_context_t *avs, predict_context_t *context)
{
	uint osc_index;
	int vmargin_low, vmargin_high;
	osc_count_t osc_threshold;
	thresholds_t *thresholds;

	ASSERT(context != NULL);
	ASSERT(!(avs->voltage_margin.slope == 0 && avs->voltage_margin.intercept == 0));

	/* The prediction algorithm calculated the chip convergence voltage (the convergence voltage corresponding to
	 * the most critical oscillator). This value is used together with the voltage margin required for the process
	 * corner this part is in to calculate the lower and upper voltage margins.
	 */

	vmargin_low  = voltage_to_margin(avs->voltage_margin, context->vconv);
	vmargin_high = vmargin_low + avs->threshold_margin;

	AVS_TRACE(("%s: vconv=%umV margin=%dmV/%dmV\n", __FUNCTION__,
		TO_MV(context->vconv), TO_MV(vmargin_low), TO_MV(vmargin_high)));

	for(osc_index=0; osc_index<avs->osc_num_totals; osc_index++) {

		AVS_TRACE(("%c OSC%02d ",
			osc_index < avs->osc_num_centrals ? 'C' : 'R',
			osc_index < avs->osc_num_centrals ? osc_index : osc_index - avs->osc_num_centrals));

		thresholds = &avs->thresholds[osc_index];
		thresholds->low = thresholds->high = IGNORE_OSCILLATOR;

		osc_threshold = get_rosc_threshold(avs, osc_index);
		if (osc_threshold == IGNORE_OSCILLATOR) {
			/* Oscillator is configured to ignore */
			AVS_TRACE(("IGNORE\n"));
			continue;
		}

		if (context->threshold_voltage[osc_index] == 0) {
			/* Oscillator is returning invalid counts, ignore */
			AVS_TRACE(("INVALID\n"));
			continue;
		}

		/* Calculate the lower and upper performance thresholds for this oscillator. */
		thresholds->low  = osc_threshold + ((context->slope[osc_index] * vmargin_low ) / SCALING_FACTOR);
		thresholds->high = osc_threshold + ((context->slope[osc_index] * vmargin_high) / SCALING_FACTOR);

		AVS_TRACE(("threshold_voltage=%04umV thresholds=%04u(%05ukHz)/%04u(%05ukHz)\n",
			TO_MV(context->threshold_voltage[osc_index]),
			thresholds->low, TO_KHZ(rosc_count_to_freq(avs, thresholds->low)),
			thresholds->high, TO_KHZ(rosc_count_to_freq(avs, thresholds->high))));

		ASSERT(thresholds->high >= thresholds->low);
	}
}

/**
 * Store the count of the specified oscillator.
 *
 * The oscillator count is stored in the prediction context.
 *
 * This function uses linear oscillator indices, where central and remote oscillators are mapped
 * to a linear range from 0 to (NUMBER_OF_CENTRALS + 2 * NUMBER_OF_REMOTES) to make iteration easier.
 * For 16nm chips, remote oscillators are 6 * NUMBER_OF_REMOTES
 *
 * @param avs		Pointer to AVS context.
 * @param osc_index	Linear oscillator index.
 * @param context	Pointer to prediction context.
 * @param count		Oscillator count.
 */

static void
predict_store_initial_count(avs_context_t *avs, uint osc_index, predict_context_t *context, osc_count_t count)
{
	/* Just store the current count for the next phase */
	context->initial_count[osc_index] = count;

	AVS_TRACE(("%c OSC%02u count=%05u(%05ukHz)%s\n",
		osc_index < avs->osc_num_centrals ? 'C' : 'R',
		osc_index < avs->osc_num_centrals ? osc_index : osc_index - avs->osc_num_centrals,
		count, TO_KHZ(rosc_count_to_freq(avs, count)),
		count == INVALID_OSCILLATOR_COUNT ? " INVALID" : ""));
}

/**
 * Calculate the threshold voltage of the specified oscillator, and find the chip convergence voltage
 * (the threshold voltage of the most critical oscillator).
 *
 * The threshold and convergence voltages are stored in the prediction context.
 *
 * This function uses linear oscillator indices, where central and remote oscillators are mapped
 * to a linear range from 0 to (NUMBER_OF_CENTRALS + 2 * NUMBER_OF_REMOTES) to make iteration easier.
 * For 16nm chips, remote oscillators are 6 * NUMBER_OF_REMOTES
 *
 * @param avs		Pointer to AVS context.
 * @param osc_index	Linear oscillator index.
 * @param context	Pointer to a prediction context containing valid initial counts for all oscillators.
 * @param delta_voltage The voltage difference between initial and current measurements.
 * @param count		Oscillator count.
 * @param threshold	Oscillator threshold.
 */

static void
predict_find_vconv(avs_context_t *avs, uint osc_index, predict_context_t *context, int delta_voltage, osc_count_t count, osc_count_t threshold)
{
	ASSERT(delta_voltage != 0);

	AVS_TRACE(("%c OSC%02d ",
		osc_index < avs->osc_num_centrals ? 'C' : 'R',
		osc_index < avs->osc_num_centrals ? osc_index : osc_index - avs->osc_num_centrals));

	if (threshold == IGNORE_OSCILLATOR) {
		/* Oscillator is configured to ignore */
		AVS_TRACE(("IGNORE\n"));
		return;
	}

	if (count == INVALID_OSCILLATOR_COUNT || context->initial_count[osc_index] == INVALID_OSCILLATOR_COUNT) {
		/* Oscillator is returning invalid counts, ignore */
		context->threshold_voltage[osc_index] = 0;
		AVS_TRACE(("INVALID\n"));
		return;
	}

	/* Calculate and store the oscillator slope */
	context->slope[osc_index] = ((context->initial_count[osc_index] - count) * SCALING_FACTOR) / delta_voltage;

	/* Calculate and store the threshold voltage for this oscillator */
	context->threshold_voltage[osc_index] = context->vlow;
	if (context->slope[osc_index] != 0) {
		context->threshold_voltage[osc_index] += ((int32)(threshold - count) * SCALING_FACTOR) / context->slope[osc_index];
	}

	/* Find the threshold voltage of the most critical oscillator */
	context->vconv = MAX(context->vconv, context->threshold_voltage[osc_index]);

	AVS_TRACE(("count=%05u(%05ukHz) target=%05u(%05ukHz) slope=%05dc/V(%05dkHz/V) vtarget=%04umV%s\n",
		count, TO_KHZ(rosc_count_to_freq(avs, count)),
		threshold, TO_KHZ(rosc_count_to_freq(avs, threshold)),
		context->slope[osc_index],
		TO_KHZ(rosc_count_to_freq(avs, context->slope[osc_index])),
		TO_MV(context->threshold_voltage[osc_index]),
		count < threshold ? " LOW" : ""));

	if (count < threshold) {
		AVS_TRACE(("below threshold, v=%umV but need %umV for osc %u\n", TO_MV(context->vlow), TO_MV(context->threshold_voltage[osc_index]), osc_index));
		avs->warnings |= WARNING_THRESHOLD_LOW;
	}
}

/**
 * Run the prediction algorithm.
 *
 * The prediction algorithm is based on taking two voltage and frequency measurement pairs
 * for each oscillator, and deriving the linear frequency-voltage relationship on a per-die
 * basis. Since the target frequency (the lowest valid frequency) of each oscillator is
 * known from simulations, we can predict the convergence voltage (the voltage corresponding
 * to the target frequency) of each oscillator.
 *
 * Algorithm state, including the calculated convergence voltage, is stored in a context data
 * structure, allowing this function to be called multiple times to improve the accuracy of
 * the predicted convergence voltage.
 *
 * @param avs		Pointer to AVS context.
 * @param context	Pointer to predict context.
 * @return		BCME_OK on success, BCME_UNSUPPORTED if AVS is not detected.
 */

static uint32
predict(avs_context_t *avs, predict_context_t* context)
{
	int i, osc_index = 0, delta_voltage;
	osc_count_t threshold, count[NUMBER_OF_SENSORS_MAX];

	ASSERT(context != NULL);

	/* Caller needs to provide a valid prediction context */
	ASSERT(context->dac_low != 0);
	ASSERT(context->dac_high > context->dac_low);

	context->vconv = 0;

	/* On the first pass, measure oscillator frequencies at the upper voltage */
	if (context->pass == 0) {

		/* Switch to the upper voltage */
		set_dac_voltage(avs, context->dac_high);
		context->vhigh = (uint)read_pvt_value(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 0);

		AVS_TRACE(("upper measurement: dac=%u v=%umV\n", context->dac_high, TO_MV(context->vhigh)));

		for(i=0; i<avs->osc_num_centrals; i++) {
			predict_store_initial_count(avs, osc_index++, context, read_central_rosc_count(avs, i));
		}

		for(i=0; i<avs->osc_num_remotes; i++) {
			if (BCM6726_CHIP(avs->sih->chip) || BCM6711_CHIP(avs->sih->chip) || BCM6718_CHIP(avs->sih->chip)) {
				read_remote_rosc_count_16nm(avs, i, count);
				predict_store_initial_count(avs, osc_index++, context, count[0]);
				predict_store_initial_count(avs, osc_index++, context, count[1]);
				predict_store_initial_count(avs, osc_index++, context, count[2]);
				predict_store_initial_count(avs, osc_index++, context, count[3]);
				predict_store_initial_count(avs, osc_index++, context, count[4]);
				predict_store_initial_count(avs, osc_index++, context, count[5]);
			} else if (BCM6719_CHIP(avs->sih->chip)) {
				read_remote_rosc_count_8nm(avs, i, count);
				predict_store_initial_count(avs, osc_index++, context, count[0]);
				predict_store_initial_count(avs, osc_index++, context, count[1]);
				predict_store_initial_count(avs, osc_index++, context, count[2]);
				predict_store_initial_count(avs, osc_index++, context, count[3]);
				predict_store_initial_count(avs, osc_index++, context, count[4]);
				predict_store_initial_count(avs, osc_index++, context, count[5]);
				predict_store_initial_count(avs, osc_index++, context, count[6]);
				predict_store_initial_count(avs, osc_index++, context, count[7]);
			}
		}
	}

	/* Switch to the lower voltage */
	set_dac_voltage(avs, context->dac_low);
	context->vlow = (uint)read_pvt_value(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 0);

	AVS_TRACE(("lower measurement: dac=%u v=%umV dv=%dmV\n", context->dac_low, TO_MV(context->vlow), TO_MV(context->vlow) - TO_MV(context->vhigh)));

	/* Abort if the voltage is not changing */
	delta_voltage = context->vhigh - context->vlow;
	if (ABS(delta_voltage) < MV_TO_INT(AVS_DETECT_THRESHOLD)) {
		AVS_ERROR(("unable to control voltage, delta_dac=%d dv=%dmV\n", context->dac_high - context->dac_low, TO_MV(delta_voltage)));
		return BCME_UNSUPPORTED;
	}

	/* Measure the oscillator frequencies values at the lower voltage, and find the convergence voltage */
	osc_index = 0;
	for(i=0; i<avs->osc_num_centrals; i++) {
		count[0]  = read_central_rosc_count(avs, i);
		threshold = get_rosc_threshold(avs, osc_index);
		predict_find_vconv(avs, osc_index++, context, delta_voltage, count[0], threshold);
	}

	for(i=0; i<avs->osc_num_remotes; i++) {
		if (BCM6726_CHIP(avs->sih->chip) || BCM6711_CHIP(avs->sih->chip) || BCM6718_CHIP(avs->sih->chip)) {
			read_remote_rosc_count_16nm(avs, i, count);
			threshold = get_rosc_threshold(avs, osc_index);
			predict_find_vconv(avs, osc_index++, context, delta_voltage, count[0], threshold);
			threshold = get_rosc_threshold(avs, osc_index);
			predict_find_vconv(avs, osc_index++, context, delta_voltage, count[1], threshold);
			threshold = get_rosc_threshold(avs, osc_index);
			predict_find_vconv(avs, osc_index++, context, delta_voltage, count[2], threshold);
			threshold = get_rosc_threshold(avs, osc_index);
			predict_find_vconv(avs, osc_index++, context, delta_voltage, count[3], threshold);
			threshold = get_rosc_threshold(avs, osc_index);
			predict_find_vconv(avs, osc_index++, context, delta_voltage, count[4], threshold);
			threshold = get_rosc_threshold(avs, osc_index);
			predict_find_vconv(avs, osc_index++, context, delta_voltage, count[5], threshold);
		} else if (BCM6719_CHIP(avs->sih->chip)) {
			read_remote_rosc_count_8nm(avs, i, count);
			threshold = get_rosc_threshold(avs, osc_index);
			predict_find_vconv(avs, osc_index++, context, delta_voltage, count[0], threshold);
			threshold = get_rosc_threshold(avs, osc_index);
			predict_find_vconv(avs, osc_index++, context, delta_voltage, count[1], threshold);
			threshold = get_rosc_threshold(avs, osc_index);
			predict_find_vconv(avs, osc_index++, context, delta_voltage, count[2], threshold);
			threshold = get_rosc_threshold(avs, osc_index);
			predict_find_vconv(avs, osc_index++, context, delta_voltage, count[3], threshold);
			threshold = get_rosc_threshold(avs, osc_index);
			predict_find_vconv(avs, osc_index++, context, delta_voltage, count[4], threshold);
			threshold = get_rosc_threshold(avs, osc_index);
			predict_find_vconv(avs, osc_index++, context, delta_voltage, count[5], threshold);
			threshold = get_rosc_threshold(avs, osc_index);
			predict_find_vconv(avs, osc_index++, context, delta_voltage, count[6], threshold);
			threshold = get_rosc_threshold(avs, osc_index);
			predict_find_vconv(avs, osc_index++, context, delta_voltage, count[7], threshold);
		}
	}

	context->pass++;

	return BCME_OK;
}

/**
 * Get the initial DAC code.
 *
 * Before changing the chip voltage using the DAC, we need to determine the initial
 * DAC code that allows the chip to start reliably.
 *
 * Options are:
 *	- Hardcoded initial DAC code.
 *	- DAC code calculated from the measured open loop regulator feedback voltage.
 *	- DAC code determined from iterating towards the nominal voltage.
 *
 * @param avs		Pointer to AVS context.
 * @return		Initial DAC code.
 */

static dac_code_t
get_initial_dac_code(avs_context_t *avs)
{
	dac_code_t board_dac_code, initial_dac_code = avs->initial_dac_code;

	BCM_REFERENCE(board_dac_code);

#ifdef AVS_GET_BOARD_DAC_CODE
	board_dac_code = get_board_dac_code(avs);
	if (board_dac_code != INVALID_DAC_CODE) {
		initial_dac_code = board_dac_code;
	}
#endif /* AVS_GET_BOARD_DAC_CODE */

#ifdef AVS_FIND_NOMINAL_VOLTAGE
	initial_dac_code = find_nominal_voltage(avs, initial_dac_code);
#endif /* AVS_FIND_NOMINAL_VOLTAGE */

	return initial_dac_code;
}

/**
 * Parse avsflags in SROM/NVRAM text file
 *
 * @param avs		Pointer to AVS context.
 */

static void
parse_avs_flags(avs_context_t *avs)
{
	/* Get Rdac/Rtop ratio */
	uint ratio = (avs->flags & RDAC_RTOP_RATIO_MASK) >> RDAC_RTOP_RATIO_SHIFT;

	if (BCM6726_CHIP(avs->sih->chip)) {
		if (ratio == 4) {
			/* for 6726 with Rdac/Rtop == 4, stop AVS tracking */
			avs->tracking = FALSE;
		}
	}
}

/**
 * Helper function for getting configuration.
 *
 * @param vars		Pointer to environment.
 * @param name		Item name.
 * @param index		Value index (for arrays)
 * @param default_value Value to return if none could be retrieved
 * @return		Item value.
 *
 * @note Does assume non-zero item values only.
 */

static int
BCMATTACHFN(get_config)(char *vars, const char *name, uint index, int default_value)
{
	int value = 0;

	if (getvar(vars, name) != NULL) {
		value = getintvararray(vars, name, index);
	}
	return (value ? value : default_value);
}

/**
 * Helper function for validating configuration.
 *
 * @param avs		Pointer to AVS context.
 * @return		BCME_OK on success.
 */

static int
validate_config(avs_context_t *avs)
{
	/* Voltage limit checks */
	if (BCM6726_CHIP(avs->sih->chip) || BCM6711_CHIP(avs->sih->chip) || BCM6718_CHIP(avs->sih->chip)) {
		if (avs->vlimit_low < MV_TO_INT(MIN_VLIMIT_16NM))	return BCME_ERROR;
		if (avs->vlimit_high > MV_TO_INT(MAX_VLIMIT_16NM))	return BCME_ERROR;
	} else if (BCM6719_CHIP(avs->sih->chip)) {
		if (avs->vlimit_low < MV_TO_INT(MIN_VLIMIT_8NM))	return BCME_ERROR;
		if (avs->vlimit_high > MV_TO_INT(MAX_VLIMIT_8NM))	return BCME_ERROR;
	}
	if (avs->vlimit_low > avs->vlimit_high)				return BCME_ERROR;

	/* Margin checks */
	if (avs->vmargin_low > MV_TO_INT(MAX_VMARGIN))			return BCME_ERROR;
	if (avs->vmargin_high > MV_TO_INT(MAX_VMARGIN))			return BCME_ERROR;
	if (avs->vmargin_low < MV_TO_INT(-MAX_VMARGIN))			return BCME_ERROR;
	if (avs->vmargin_high < MV_TO_INT(-MAX_VMARGIN))		return BCME_ERROR;

	/* Voltage step checks */
	if (avs->dac_vstep < avs->dac_min_vstep)			return BCME_ERROR;
	if (avs->dac_vstep > FLOAT_TO_INT(MAX_DAC_VOLTAGE_STEP_MV))	return BCME_ERROR;

	/* Regulator settle time */
	if (avs->reg_settle_time < MIN_REGULATOR_SETTLE_TIME_MS * 1000)	return BCME_ERROR;
	if (avs->reg_settle_time > MAX_REGULATOR_SETTLE_TIME_MS * 1000)	return BCME_ERROR;

	/* Initial DAC code */
	if (avs->initial_dac_code < MIN_INITIAL_DAC_CODE)		return BCME_ERROR;
	if (avs->initial_dac_code > MAX_INITIAL_DAC_CODE)		return BCME_ERROR;

	/* Threshold margin */
	if (avs->threshold_margin < MV_TO_INT(MIN_THRESHOLD_MARGIN))	return BCME_ERROR;
	if (avs->threshold_margin > MV_TO_INT(MAX_THRESHOLD_MARGIN))	return BCME_ERROR;

	/* Nominal voltage */
	if (avs->local_fit_v_start > TO_MV(avs->vlimit_high))		return BCME_ERROR;
	if (avs->local_fit_v_start < TO_MV(avs->vlimit_low))		return BCME_ERROR;

	return BCME_OK;
}

/**
 * Initialize AVS.
 *
 * This function initializes the AVS hardware and runs the convergence process.
 *
 * @param avs		Pointer to AVS context.
 * @return		BCME_OK on success.
 */

static int
initialize_avs(avs_context_t *avs)
{
	int result = BCME_ERROR, pass, delta, vmargin = 0, vdelta;
	uint vsum, vsum_safe, duration;
	uint64 init_start = OSL_SYSUPTIME_US();
	dac_code_t dac_code;
	predict_context_t *predict_context = NULL;

	STATIC_ASSERT(ROSC_MEASUREMENT_TIME_CONTROL <= 0x7f);
	ASSERT(avs->osc_num_remotes <= NUMBER_OF_REMOTES_MAX);

	AVS_TRACE(("initializing AVS\n"));
	avs->initialized = FALSE;
	avs->warnings    = 0;

	/* Reset AVS hardware */
	set_function_mode(avs, BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_VTMON, TRUE);
	set_dac_enable(avs, FALSE, TRUE);

	if (avs->tracking == FALSE) {
		initialize_oscillators(avs);
		avs->initialized = TRUE;
		return BCME_OK;
	}

	result = validate_config(avs);
	if (result != BCME_OK) {
		AVS_ERROR(("%s: invalid configuration\n", __FUNCTION__));
		goto exit;
	}

	predict_context = (predict_context_t*)MALLOCZ(avs->osh, sizeof(predict_context_t));
	if (predict_context == NULL) {
		AVS_ERROR(("%s: out of mem, malloced %d bytes\n", __FUNCTION__, MALLOCED(avs->osh)));
		result = BCME_ERROR;
		goto exit;
	}

	/*
	 * Hardware initialization
	 */

	if (LVM_SUPPORT(avs->sih)) {
		/* Bring memory LVM mode under software control */
		sleep(avs->reg_settle_time);
		set_LVM_enable(avs, FALSE);

		ASSERT(BCM6726_CHIP(avs->sih->chip));
		write_pmu_register(avs, PMU_CHIPCTL0, PMU_RSRC_CNTRL_LVM_EN, 0);
	}

	initialize_oscillators(avs);

	/*
	 * Determine the relation between convergence voltage (process corner) and margin.
	 *
	 * The AVS algorithm allows different margins for slow silicon versus fast silicon, and therefore
	 * the margin is a function of process corner. Since the convergence voltage is a linear function
	 * of process corner, we can use a linear equation to describe the margin as a function of the
	 * convergence voltage.
	 *
	 * We use the configured margins for SS/FF corners and the convergence voltage limits to determine
	 * a linear equation for the voltage-margin relation.
	 */

	AVS_TRACE(("margins=%dmV/%dmV voltage=%umV/%umV\n",
		TO_MV(avs->vmargin_low), TO_MV(avs->vmargin_high),
		TO_MV(avs->vlimit_low), TO_MV(avs->vlimit_high)));

	vdelta = (avs->vlimit_high - avs->vlimit_low) + (avs->vmargin_low - avs->vmargin_high);
	if (vdelta == 0) {
		AVS_ERROR(("%s: invalid configuration (vdelta)\n", __FUNCTION__));
		result = BCME_ERROR;
		goto exit;
	}

	avs->voltage_margin.slope     = ((avs->vmargin_high - avs->vmargin_low) * SCALING_FACTOR) / vdelta;
	avs->voltage_margin.intercept = avs->vmargin_low - ((avs->voltage_margin.slope * ((int)avs->vlimit_low - avs->vmargin_low)) / SCALING_FACTOR);

	AVS_TRACE(("margins: slope=%dmV/V intercept=%dmV\n", TO_MV(avs->voltage_margin.slope), TO_MV(avs->voltage_margin.intercept)));

#if defined(BCMDBG) || defined(AVS_ENABLE_STATUS)
	/* Measure open loop voltage */
	sleep(avs->reg_settle_time);	/* Allow for settling */
	reset_measurements(avs, RESET_PVT);

	avs->voltage_open = (uint)read_pvt_value(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 0);
	AVS_TRACE(("v_open_loop=%umV\n", TO_MV(avs->voltage_open)));
#endif

	/*
	 * Determine initial DAC high and low codes for the first prediction pass (local fit).
	 */

	avs->local_fit_dac_offset = (dac_code_t)((MV_TO_INT(avs->local_fit_v_offset) * 1000 /* mV */) / avs->dac_vstep);
	ASSERT(avs->local_fit_dac_offset > 0);

	AVS_TRACE(("local fit: dac_offset=%u (%umV)\n", avs->local_fit_dac_offset, avs->local_fit_v_offset));

	predict_context->dac_high = get_initial_dac_code(avs);
	predict_context->dac_low  = predict_context->dac_high - avs->local_fit_dac_offset;

	/*
	 * Calculate the final voltage in two passes (local/global fit).
	 */

	for(pass=0; pass<PREDICT_PASSES; pass++) {

		AVS_TRACE(("predict pass %u of %u\n", pass+1, PREDICT_PASSES));

		/* Predict the convergence voltage, store state in the prediction context. */
		result = predict(avs, predict_context);
		if (result != BCME_OK) {
			goto exit;
		}

		/* Apply a margin associated with the calculated convergence voltage (process corner) */
		vmargin = voltage_to_margin(avs->voltage_margin, predict_context->vconv);
		vsum    = predict_context->vconv + vmargin;

		/* Make sure target voltage is NEVER outside the allowable voltage min/max values */
		vsum = MAX(vsum, avs->vlimit_low);
		vsum = MIN(vsum, avs->vlimit_high);

		AVS_TRACE(("vconv=%umV margin=%dmV vsum=%umV\n",
			TO_MV(predict_context->vconv), TO_MV(vmargin), TO_MV(vsum)));

		/* Calculate linear equation for DAC_code-voltage relation */
		ASSERT(predict_context->vhigh - predict_context->vlow != 0);
		avs->voltage_daccode.slope     = ((predict_context->dac_high - predict_context->dac_low) * SCALING_FACTOR) / (predict_context->vhigh - predict_context->vlow);
		avs->voltage_daccode.intercept = predict_context->dac_low - ((avs->voltage_daccode.slope * predict_context->vlow) / SCALING_FACTOR);

		AVS_TRACE(("dac: slope=%dsteps/V intercept=%dsteps exp=%uuV/step real=%uuV/step\n",
			avs->voltage_daccode.slope, avs->voltage_daccode.intercept,
			TO_UV(avs->dac_vstep),
			1000000 /* uV */ / avs->voltage_daccode.slope));

		if (pass < PREDICT_PASSES-1) {
			/* Apply an extra safety margin to avoid dropping too low on subsequent passes */
			vsum_safe = vsum + MV_TO_INT(GLOBAL_FIT_SAFETY_MARGIN);
			vsum_safe = MIN(vsum_safe, avs->vlimit_high);
			AVS_TRACE(("safety_margin=%umV vsum_safe=%umV\n",
				GLOBAL_FIT_SAFETY_MARGIN, TO_MV(vsum_safe)));

			/* Adjust the low DAC code to increase the range (and precision) of subsequent passes */
			dac_code = voltage_to_dac_code(avs->voltage_daccode, vsum_safe);
			if (predict_context->dac_low < dac_code) {
				/* Dropped too low, abort prediction */
				AVS_TRACE(("dropped too low, v=%umV but need %umV\n", TO_MV(predict_context->vlow), TO_MV(vsum_safe)));
				avs->warnings |= WARNING_CONVERGE_LOW;
				break;
			}

			predict_context->dac_low = dac_code;
		}
	}

	/* Show a warning if the configured relation between voltage and DAC code deviates more than 10% from
	 * the measured value. In this case dac_vstep needs to be adjusted for the current board.
	 */
	ASSERT(avs->voltage_daccode.slope != 0);

	delta = (1000000 / avs->voltage_daccode.slope) - TO_UV(avs->dac_vstep);
	if (ABS(delta) > TO_UV(avs->dac_vstep) / 10) {
		AVS_ERROR(("incorrect DAC voltage step, exp=%uuV/step real=%uuV/step\n",
			TO_UV(avs->dac_vstep),
			1000000 /* uV */ / avs->voltage_daccode.slope));
	}

	/* Now that the DAC_code-voltage relation is known, calculate the DAC code limits from the voltage limits */
	avs->dac_code_min = voltage_to_dac_code(avs->voltage_daccode, avs->vlimit_low);
	avs->dac_code_max = voltage_to_dac_code(avs->voltage_daccode, avs->vlimit_high);

	AVS_TRACE(("dac: limits=%u/%u\n", avs->dac_code_min, avs->dac_code_max));

	/* Calculate and switch to the final voltage */
	dac_code = voltage_to_dac_code(avs->voltage_daccode, vsum);
	set_dac_voltage(avs, dac_code);

	AVS_TRACE(("final: vconv=%umV vmargin=%dmV vsum=%umV dac=%u v=%umV\n",
		TO_MV(predict_context->vconv), TO_MV(vmargin), TO_MV(vsum),
		dac_code, TO_MV(read_pvt_value(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 0))));

	/*
	 * Calculate oscillator thresholds
	 */

	initialize_thresholds(avs, predict_context);

	duration = (uint)(OSL_SYSUPTIME_US() - init_start);
	AVS_TRACE(("%s: convergence took %uus\n", __FUNCTION__, duration));

#if defined(BCMDBG) || defined(AVS_ENABLE_STATUS)
	/* Save some stats from the predict context */
	avs->dac_high = predict_context->dac_high;
	avs->dac_low  = predict_context->dac_low;
	avs->vhigh    = predict_context->vhigh;
	avs->vlow     = predict_context->vlow;
	avs->vmargin  = vmargin;
	avs->vconv    = predict_context->vconv;
	avs->vsum     = vsum;

	avs->last_converge_time_us = duration;
	avs->last_track_time_us    = 0;
#endif

	/* provide the info of voltage and temperature as soon as initialization is done */
	avs->last_voltage  = (uint)read_pvt_value(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 0);
	avs->last_avs_temp = (int)read_pvt_value(avs, PVT_TEMPERATURE, PVT_AVERAGING_FAST, 0);

	if (BCM6719_CHIP(avs->sih->chip)) {
		avs->last_voltage1 = (uint)read_pvt_value(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 1);
		avs->last_avs_temp1 = (int)read_pvt_value(avs, PVT_TEMPERATURE, PVT_AVERAGING_FAST, 1);
	}

	avs->iterations = 0;
	avs->initialized = TRUE;

exit:
	if (predict_context != NULL) {
		MFREE(avs->osh, predict_context, sizeof(predict_context_t));
	}

	return result;
}

/*
 *
 * Export functions
 *
 */

/**
 * Determine if AVS can be enabled.
 *
 * @param sih		SI handle.
 * @return		TRUE if AVS can be enabled for this chip.
 */

bool
BCMATTACHFN(avs_supported)(osl_t *osh, si_t *sih)
{
	BCM_REFERENCE(osh);

	/* Check for AVS hardware */
	if (si_findcoreidx(sih, AVS_CORE_ID, 0) != BADIDX) {
		/* AVS whitelisted chips */
		if (BCM6726_CHIP(sih->chip)) {
			return TRUE;
		} else if (BCM6711_CHIP(sih->chip)) {
			return TRUE;
		} else if (BCM6718_CHIP(sih->chip)) {
			return TRUE;
		} else if (BCM6719_CHIP(sih->chip)) {
			return TRUE;
		} else {
			return FALSE;
		}
	}

	return FALSE;
}

/**
 * Attach to AVS.
 *
 * @param osh		OSL handle.
 * @param sih		SI handle.
 * @param context	Context for calling @see wl_backplane_read and @see wl_backplane_write (NIC only)
 * @param vars		Environment vars array.
 * @return		AVS context, or NULL on error.
 */

avs_context_t*
BCMATTACHFN(avs_attach)(osl_t *osh, si_t *sih, void *context, char *vars)
{
	avs_context_t *avs;

	BCM_REFERENCE(context);

	/* Caller should do this check first */
	ASSERT(avs_supported(osh, sih));

	avs = MALLOCZ(osh, sizeof(avs_context_t));
	if (avs == NULL) {
		AVS_ERROR(("%s: out of mem, malloced %d bytes\n", __FUNCTION__, MALLOCED(osh)));
		return NULL;
	}

	init_lock(avs);

	avs->osh	  = osh;
	avs->sih	  = sih;
	avs->dac_code	  = INVALID_DAC_CODE;
	avs->dac_code_min = avs->dac_code_max = INVALID_DAC_CODE;
#ifndef DONGLEBUILD
	avs->reg_ops_context = context;
#endif /* DONGLEBUILD */
	avs->tracking	  = TRUE;
	avs->slice1_powered = TRUE;

	/* Default chip-specific algorithm configuration */
	switch(CHIPID(avs->sih->chip)) {
		CASE_BCM6719_CHIP:
			avs->osc_num_centrals	= NUMBER_OF_CENTRALS_6719;
			avs->osc_num_remotes	= NUMBER_OF_REMOTES_6719;
			avs->osc_num_totals	= NUMBER_OF_CENTRALS_6719 + NUMBER_OF_SENSORS_8NM * NUMBER_OF_REMOTES_6719;
			avs->rosc_freq		= ROSC_FREQ_6719;
			avs->voltage_full_scale = MV_TO_INT(ADC_FULL_SCALE_VOLTAGE_8NM);
			avs->dac_min_vstep	= FLOAT_TO_INT(MIN_DAC_VOLTAGE_STEP_MV_8NM);
			avs->vmargin_low	= MV_TO_INT(DEFAULT_VMARGIN_L_6719);
			avs->vmargin_high	= MV_TO_INT(DEFAULT_VMARGIN_H_6719);
			avs->vlimit_low		= MV_TO_INT(DEFAULT_VLIMIT_L_6719);
			avs->vlimit_high	= MV_TO_INT(DEFAULT_VLIMIT_H_6719);
			break;
		CASE_BCM6718_CHIP:
			avs->osc_num_centrals	= NUMBER_OF_CENTRALS_6718;
			avs->osc_num_remotes	= NUMBER_OF_REMOTES_6718;
			avs->osc_num_totals	= NUMBER_OF_CENTRALS_6718 + NUMBER_OF_SENSORS_16NM * NUMBER_OF_REMOTES_6718;
			avs->rosc_freq		= ROSC_FREQ_6718;
			avs->voltage_full_scale = MV_TO_INT(ADC_FULL_SCALE_VOLTAGE_16NM);
			avs->dac_min_vstep	= FLOAT_TO_INT(MIN_DAC_VOLTAGE_STEP_MV_16NM);
			avs->vmargin_low	= MV_TO_INT(DEFAULT_VMARGIN_L_6718);
			avs->vmargin_high	= MV_TO_INT(DEFAULT_VMARGIN_H_6718);
			avs->vlimit_low		= MV_TO_INT(DEFAULT_VLIMIT_L_6718);
			avs->vlimit_high	= MV_TO_INT(DEFAULT_VLIMIT_H_6718);
			break;
		CASE_BCM6711_CHIP:
			avs->osc_num_centrals	= NUMBER_OF_CENTRALS_6711;
			avs->osc_num_remotes	= NUMBER_OF_REMOTES_6711;
			avs->osc_num_totals	= NUMBER_OF_CENTRALS_6711 + NUMBER_OF_SENSORS_16NM * NUMBER_OF_REMOTES_6711;
			avs->rosc_freq		= ROSC_FREQ_6711;
			avs->voltage_full_scale = MV_TO_INT(ADC_FULL_SCALE_VOLTAGE_16NM);
			avs->dac_min_vstep	= FLOAT_TO_INT(MIN_DAC_VOLTAGE_STEP_MV_16NM);
			avs->vmargin_low	= MV_TO_INT(DEFAULT_VMARGIN_L_6711);
			avs->vmargin_high	= MV_TO_INT(DEFAULT_VMARGIN_H_6711);
			avs->vlimit_low		= MV_TO_INT(DEFAULT_VLIMIT_L_6711);
			avs->vlimit_high	= MV_TO_INT(DEFAULT_VLIMIT_H_6711);
			break;
		CASE_BCM6726_CHIP:
		default:
			avs->osc_num_centrals	= NUMBER_OF_CENTRALS_6726;
			avs->osc_num_remotes	= NUMBER_OF_REMOTES_6726;
			avs->osc_num_totals	= NUMBER_OF_CENTRALS_6726 + NUMBER_OF_SENSORS_16NM * NUMBER_OF_REMOTES_6726;
			avs->rosc_freq		= ROSC_FREQ_6726;
			avs->lvm_en_threshold	= MV_TO_INT(LVM_ENABLE_THRESHOLD_6726);
			avs->voltage_full_scale = MV_TO_INT(ADC_FULL_SCALE_VOLTAGE_16NM);
			avs->dac_min_vstep	= FLOAT_TO_INT(MIN_DAC_VOLTAGE_STEP_MV_16NM);
			if ((sih->otpflag & OTPFLAG_6726_HI_VOLT_DIS_BIT) == 0) {
				avs->vmargin_low	= MV_TO_INT(DEFAULT_VMARGIN_L_6726_HI);
				avs->vmargin_high	= MV_TO_INT(DEFAULT_VMARGIN_H_6726_HI);
				avs->vlimit_low		= MV_TO_INT(DEFAULT_VLIMIT_L_6726_HI);
				avs->vlimit_high	= MV_TO_INT(DEFAULT_VLIMIT_H_6726_HI);
			} else {
				avs->vmargin_low	= MV_TO_INT(DEFAULT_VMARGIN_L_6726_LOW);
				avs->vmargin_high	= MV_TO_INT(DEFAULT_VMARGIN_H_6726_LOW);
				avs->vlimit_low		= MV_TO_INT(DEFAULT_VLIMIT_L_6726_LOW);
				avs->vlimit_high	= MV_TO_INT(DEFAULT_VLIMIT_H_6726_LOW);
			}
			break;
	}

	avs->local_fit_v_start  = get_local_fit_start_voltage(avs);
	avs->local_fit_v_offset = LOCAL_FIT_DAC_OFFSET;

	/* Override default configuration if needed. Configuration will be checked in @see initialize_avs() */
	avs->vmargin_low	= get_config(vars, rstr_avsmargins, 0, avs->vmargin_low);
	avs->vmargin_high	= get_config(vars, rstr_avsmargins, 1, avs->vmargin_high);
	avs->vlimit_low		= (uint)get_config(vars, rstr_avslimits,  0, avs->vlimit_low);
	avs->vlimit_high	= (uint)get_config(vars, rstr_avslimits,  1, avs->vlimit_high);
	avs->dac_vstep		= (uint)get_config(vars, rstr_avsvstep,   0, FLOAT_TO_INT(DEFAULT_DAC_VOLTAGE_STEP_RATIO_2));
	avs->use_dac_stepping	= (bool)get_config(vars, rstr_avsdacstep, 0, FALSE);
	avs->reg_settle_time	= (uint)get_config(vars, rstr_avssettle,  0, DEFAULT_REGULATOR_SETTLE_TIME_MS) * 1000;
	avs->initial_dac_code	= (dac_code_t)get_config(vars, rstr_avsinitial, 0, DEFAULT_INITIAL_DAC_CODE);
	avs->threshold_margin	= (uint)get_config(vars, rstr_avsthrm,    0, MV_TO_INT(DEFAULT_THRESHOLD_MARGIN));
	avs->flags              = (uint)get_config(vars, rstr_avsflags,   0, AVS_FLAGS_DEFAULT);
	parse_avs_flags(avs);

	return avs;
}

/**
 * Detach from AVS.
 *
 * Caller should call @see avs_reset to reset hardware to default.
 *
 * @param avs		AVS context.
 */

void
BCMATTACHFN(avs_detach)(avs_context_t *avs)
{
	if (avs != NULL) {
		MFREE(avs->osh, avs, sizeof(avs_context_t));
	}
}

/**
 * Run the AVS tracking process.
 *
 * This function should be called periodically (e.g. every 100ms - 1000ms) until an error is returned.
 *
 * @param avs		AVS context.
 * @return		BCME_OK on success.
 */

int
avs_track(avs_context_t *avs)
{
	int result;

	ASSERT(avs != NULL);

	if (!lock(avs)) {
		return BCME_ERROR;
	}

	if (avs->initialized == FALSE) {
		/* Run AVS initialisation and convergence processes. */
		result = initialize_avs(avs);
		if (result != BCME_OK) {
			AVS_ERROR(("%s: unable to initialize algorithm (%d)\n", __FUNCTION__, result));
			avs_reset_internal(avs);
		}
	} else {
		/* Run AVS tracking process. */
		avs->iterations++;
		result = track(avs);
		if (result != BCME_OK) {
			if (result == RET_STOPTRACKING) {
				AVS_TRACE(("%s: stop tracking process\n", __FUNCTION__));
			} else {
				AVS_ERROR(("%s: unable to run tracking process (%d)\n", __FUNCTION__, result));
				avs_reset_internal(avs);
			}
		}
	}

	unlock(avs);

	return result;
}

/**
 * AVS tracking switch.
 *
 * Turn on/off AVS tracking.
 *
 * @param avs		AVS context.
 * @param tracking	tracking on/off
 * @return		BCME_OK on success.
 */

int
avs_tracking_switch(avs_context_t *avs, bool tracking)
{
	if ((tracking != avs->tracking) && (tracking == FALSE))
		avs->initialized = FALSE;

	avs->tracking = tracking;
	return BCME_OK;
}

/**
 * Reset AVS algorithm and restore hardware to defaults.
 *
 * @param avs		Pointer to AVS context.
 */

void
avs_reset(avs_context_t *avs)
{
	AVS_TRACE(("%s\n", __FUNCTION__));

	lock(avs);
	avs_reset_internal(avs);
	unlock(avs);
}

/**
 * Access internal AVS state.
 *
 * @param avs		Pointer to AVS context.
 * @param index		State variable index.
 * @param value		Pointer to target register.
 * @return		BCME_OK on success.
 *
 * @note No lock is taken.
 */

int
avs_get_value(avs_context_t *avs, avs_value_index_t index, uint *value)
{
	ASSERT(avs != NULL);
	ASSERT(value);

	*value = 0;

	if (index == AVS_INDEX_TRACKING) {
		*value = avs->tracking;
		return BCME_OK;
	}

	if (index == AVS_INDEX_FLAGS) {
		*value = avs->flags;
		return BCME_OK;
	}

	if (avs->initialized) {
		switch(index) {
			case AVS_INDEX_VOLTAGE:	 *value = TO_MV(avs->last_voltage); break;
			case AVS_INDEX_TEMP:     *value = TO_MDC(avs->last_avs_temp); break;
			case AVS_INDEX_TEMP_S1:  *value = TO_MDC(avs->last_avs_temp1); break;
			default:		 *value = 0; return BCME_UNSUPPORTED;
		}
		return BCME_OK;
	}
	return BCME_NOTREADY;
}

/* Below setter functions don't do any validation. If an invalid value is specified,
 * it will be caught during a subsequent AVS initialisation and an error will be returned.
 */

int
avs_set_vlimit_low(avs_context_t *avs, uint value)
{
	if (avs->initialized)
		return BCME_BUSY;

	avs->vlimit_low = MV_TO_INT(value);
	AVS_TRACE(("vlimit_low=%umV\n", TO_MV(avs->vlimit_low)));
	return BCME_OK;
}

int
avs_set_vlimit_high(avs_context_t *avs, uint value)
{
	if (avs->initialized)
		return BCME_BUSY;

	avs->vlimit_high = MV_TO_INT(value);
	AVS_TRACE(("vlimit_high=%umV\n", TO_MV(avs->vlimit_high)));
	return BCME_OK;
}

int
avs_set_vmargin_low(avs_context_t *avs, int value)
{
	if (avs->initialized)
		return BCME_BUSY;

	avs->vmargin_low = MV_TO_INT(value);
	AVS_TRACE(("vmargin_low=%dmV\n", TO_MV(avs->vmargin_low)));
	return BCME_OK;
}

int
avs_set_vmargin_high(avs_context_t *avs, int value)
{
	if (avs->initialized)
		return BCME_BUSY;

	avs->vmargin_high = MV_TO_INT(value);
	AVS_TRACE(("vmargin_high=%dmV\n", TO_MV(avs->vmargin_high)));
	return BCME_OK;
}

int
avs_set_threshold_margin(avs_context_t *avs, uint value)
{
	if (avs->initialized)
		return BCME_BUSY;

	avs->threshold_margin = MV_TO_INT(value);
	AVS_TRACE(("threshold_margin=%umV\n", TO_MV(avs->threshold_margin)));
	return BCME_OK;
}

int
avs_set_flags(avs_context_t *avs, uint value)
{
	if (avs->initialized)
		return BCME_BUSY;

	avs->flags = value;
	parse_avs_flags(avs);
	return BCME_OK;
}

/**
 * Record whether slice 1 SI power/isolation is currently up. Called from wl_avs.c
 * when slice 1 is powered up/down, so read_pvt_value() can skip PVT reads on a
 * powered-down slice 1.
 *
 * @param avs		Pointer to AVS context.
 * @param powered	TRUE if slice 1 SI power/isolation is up.
 */
void
avs_set_slice1_powered(avs_context_t *avs, bool powered)
{
	avs->slice1_powered = powered;
}

#if defined(BCMDBG) || defined(WLTEST)

int
avs_set_dac(avs_context_t *avs, uint value)
{
	avs->dac_code_setting = value;
	AVS_TRACE(("dac=%u\n", value));
	return BCME_OK;
}

int
avs_set_vnominal(avs_context_t *avs, uint value)
{
	if (avs->initialized)
		return BCME_BUSY;

	avs->local_fit_v_start = value;
	AVS_TRACE(("vnominal=%umV\n", avs->local_fit_v_start));
	return BCME_OK;
}

int
avs_set_vlocalfit(avs_context_t *avs, uint value)
{
	if (avs->initialized)
		return BCME_BUSY;

	avs->local_fit_v_offset = value;
	AVS_TRACE(("vlocalfit=%umV\n", TO_MV(avs->local_fit_v_offset)));
	return BCME_OK;
}

int
avs_dump_osccnt(avs_context_t *avs)
{
	if (!avs->initialized)
		return BCME_NOTREADY;

	avs->osccnt_dump = TRUE;
	return BCME_OK;
}

int
avs_set_trace(avs_context_t *avs, uint value)
{
	avs->trace = value;
	AVS_TRACE(("trace %s\n", value? "on" : "off"));
	return BCME_OK;
}

#endif /* BCMDBG || WLTEST */

/**
 * Dump internal AVS state.
 *
 * @param avs		Pointer to AVS context.
 * @param buf		Target stringbuffer.
 * @return		BCME_OK on success.
 *
 * @note No lock is taken.
 */

int
avs_status(avs_context_t *avs, struct bcmstrbuf *buf)
{
#if defined(BCMDBG) || defined(AVS_ENABLE_STATUS)

	static const char *fmt = "%18.18s: ";

	ASSERT(avs != NULL);

	if (avs->initialized) {
		/* Current voltage and temperatures */
		bcm_bprintf(buf, fmt, "voltage");		bcm_bprintf(buf, "%umV\n", TO_MV(avs->last_voltage));
		if (BCM6719_CHIP(avs->sih->chip)) {
			bcm_bprintf(buf, fmt, "slice1 voltage");
								bcm_bprintf(buf, "%umV\n", TO_MV(avs->last_voltage1));
		}

		bcm_bprintf(buf, fmt, "AVStemp");		bcm_bprintf(buf, "%dmdC\n", TO_MDC(avs->last_avs_temp));
		if (BCM6719_CHIP(avs->sih->chip)) {
			bcm_bprintf(buf, fmt, "slice1 AVStemp");
								bcm_bprintf(buf, "%dmdC\n", TO_MDC(avs->last_avs_temp1));
		}

		if (avs->tracking == FALSE)
			return BCME_OK;

		/* Current state */
		bcm_bprintf(buf, fmt, "iterations");		bcm_bprintf(buf, "%u\n", avs->iterations);
		bcm_bprintf(buf, fmt, "dac_code");		bcm_bprintf(buf, "%u (pred:%umV)\n", avs->dac_code, TO_MV(dac_code_to_voltage(avs->voltage_daccode, avs->dac_code)));
		bcm_bprintf(buf, fmt, "LVM");			bcm_bprintf(buf, "%u\n", avs->lvm_state);
		bcm_bprintf(buf, fmt, "warnings");		bcm_bprintf(buf, "%08x\n", avs->warnings);

		/* Voltage regulator characteristics */
		bcm_bprintf(buf, fmt, "Vopen_loop");		bcm_bprintf(buf, "%umV\n", TO_MV(avs->voltage_open));
		bcm_bprintf(buf, fmt, "Vfeedback");		bcm_bprintf(buf, "%umV\n", TO_MV(avs->voltage_feedback));
		bcm_bprintf(buf, fmt, "board_dac_code");	bcm_bprintf(buf, "%u\n", avs->board_dac_code);
		bcm_bprintf(buf, fmt, "voltage_daccode_eq");	bcm_bprintf(buf, "slope=%dmsteps/V int=%dsteps\n", avs->voltage_daccode.slope, avs->voltage_daccode.intercept);
		bcm_bprintf(buf, fmt, "dac_voltage_step");	bcm_bprintf(buf, "%uuV/step (exp %uuV/step)\n", 1000000 /* uV */ / avs->voltage_daccode.slope, TO_UV(avs->dac_vstep));
		bcm_bprintf(buf, fmt, "reg_settle_time");	bcm_bprintf(buf, "%ums\n", avs->reg_settle_time / 1000);

		/* Margins and limits */
		bcm_bprintf(buf, fmt, "Vmargins(Lo/Hi)");	bcm_bprintf(buf, "%dmV/%dmV\n", TO_MV(avs->vmargin_low), TO_MV(avs->vmargin_high));
		bcm_bprintf(buf, fmt, "Vlimits");		bcm_bprintf(buf, "%umV/%umV\n", TO_MV(avs->vlimit_low), TO_MV(avs->vlimit_high));
		bcm_bprintf(buf, fmt, "voltage_margin_eq");	bcm_bprintf(buf, "slope=%dmV/V int=%dmV\n", TO_MV(avs->voltage_margin.slope), TO_MV(avs->voltage_margin.intercept));
		bcm_bprintf(buf, fmt, "threshold_margin");	bcm_bprintf(buf, "%dmV\n", TO_MV(avs->threshold_margin));

		/* Convergence process results */
		bcm_bprintf(buf, fmt, "dac_high");		bcm_bprintf(buf, "%u(%umV)\n", avs->dac_high, TO_MV(avs->vhigh));
		bcm_bprintf(buf, fmt, "dac_low");		bcm_bprintf(buf, "%u(%umV)\n", avs->dac_low, TO_MV(avs->vlow));
		bcm_bprintf(buf, fmt, "Vconv");			bcm_bprintf(buf, "%umV\n", TO_MV(avs->vconv));
		bcm_bprintf(buf, fmt, "Vmargin");		bcm_bprintf(buf, "%dmV\n", TO_MV(avs->vmargin));
		bcm_bprintf(buf, fmt, "Vsum");			bcm_bprintf(buf, "%umV\n", TO_MV(avs->vsum));
		bcm_bprintf(buf, fmt, "dac_limits");		bcm_bprintf(buf, "%u/%u\n", avs->dac_code_min, avs->dac_code_max);

		/* Statistics */
		bcm_bprintf(buf, fmt, "dac_range");		bcm_bprintf(buf, "%u-%u\n", avs->dac_range[0], avs->dac_range[1]);
		bcm_bprintf(buf, fmt, "V_range");		bcm_bprintf(buf, "%u-%umV\n", TO_MV(avs->voltage_range[0]), TO_MV(avs->voltage_range[1]));
		if (BCM6719_CHIP(avs->sih->chip)) {
			bcm_bprintf(buf, fmt, "slice1 V_range");
								bcm_bprintf(buf, "%u-%umV\n", TO_MV(avs->voltage_range1[0]), TO_MV(avs->voltage_range1[1]));
		}
		bcm_bprintf(buf, fmt, "T_range");		bcm_bprintf(buf, "%d-%dmdC\n", TO_MDC(avs->temp_range[0]), TO_MDC(avs->temp_range[1]));
		if (BCM6719_CHIP(avs->sih->chip)) {
			bcm_bprintf(buf, fmt, "slice1 T_range");
								bcm_bprintf(buf, "%d-%dmdC\n", TO_MDC(avs->temp_range1[0]), TO_MDC(avs->temp_range1[1]));
		}
		bcm_bprintf(buf, fmt, "dac_adjustments");	bcm_bprintf(buf, "%u up/%u dn\n", avs->dac_adjustments[1], avs->dac_adjustments[0]);
		bcm_bprintf(buf, fmt, "converge_time");		bcm_bprintf(buf, "%uus\n", avs->last_converge_time_us);
		bcm_bprintf(buf, fmt, "track_time");		bcm_bprintf(buf, "%uus\n", avs->last_track_time_us);
	} else {
		bcm_bprintf(buf, "AVS not initialized\n");
	}

	return BCME_OK;

#else

	return BCME_UNSUPPORTED;

#endif
}

#ifdef ATE_BUILD
/**
 * Read current temperature and voltage directly from the PVT hardware sensor.
 *
 * Intended for ATE on-demand measurement via the "ate_cmd_read_pvt" command.
 * The AVS background thread is disabled in ATE builds; this function provides
 * the only path to obtain PVT readings.
 *
 * @param avs        AVS context.
 * @param temp0_mdC  Output: PVT temperature slice 0 in millidegrees Celsius.
 * @param temp1_mdC  Output: PVT temperature slice 1 in millidegrees Celsius.
 * @param volt0_mV   Output: PVT voltage slice 0 in millivolts.
 * @param volt1_mV   Output: PVT voltage slice 1 in millivolts.
 * @return           BCME_OK on success, BCME_ERROR if a hardware read fails.
 */
int
avs_read_pvt(avs_context_t *avs, int *temp0_mdC, int *temp1_mdC,
             uint *volt0_mV, uint *volt1_mV)
{
	uint32 temp0_reg, volt0_reg;

	ASSERT(avs != NULL);

	*temp0_mdC = 0;
	*temp1_mdC = 0;
	*volt0_mV  = 0;
	*volt1_mV  = 0;

	temp0_reg = read_pvt_register(avs, PVT_TEMPERATURE, PVT_AVERAGING_FAST, 0);
	volt0_reg = read_pvt_register(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 0);

	if (temp0_reg == INVALID_PVT_VALUE || volt0_reg == INVALID_PVT_VALUE) {
		return BCME_ERROR;
	}

	*temp0_mdC = TO_MDC(pvt_register_to_value(avs, PVT_TEMPERATURE, temp0_reg));
	*volt0_mV  = (uint)TO_MV(pvt_register_to_value(avs, PVT_1V_0, volt0_reg));

	if (BCM6719_CHIP(avs->sih->chip)) {
		uint32 temp1_reg, volt1_reg;

		temp1_reg = read_pvt_register(avs, PVT_TEMPERATURE, PVT_AVERAGING_FAST, 1);
		volt1_reg = read_pvt_register(avs, PVT_1V_0, PVT_AVERAGING_ACCURATE, 1);

		if (temp1_reg == INVALID_PVT_VALUE || volt1_reg == INVALID_PVT_VALUE) {
			return BCME_ERROR;
		}

		*temp1_mdC = TO_MDC(pvt_register_to_value(avs, PVT_TEMPERATURE, temp1_reg));
		*volt1_mV  = (uint)TO_MV(pvt_register_to_value(avs, PVT_1V_0, volt1_reg));
	}

	return BCME_OK;
}
#endif /* ATE_BUILD */
