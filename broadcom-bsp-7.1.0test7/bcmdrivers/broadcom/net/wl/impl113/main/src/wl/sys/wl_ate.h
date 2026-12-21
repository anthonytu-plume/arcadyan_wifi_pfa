/*
 * ATE restruct.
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
 * $Id: wl_ate.h 879370 2026-09-21 22:06:47Z $
 */
#ifndef _wl_ate_h_
#define _wl_ate_h_

#include <siutils.h>
#include <rte_dev.h>
#include <wlc_phy_hal.h>
#include <phy_api.h>
#include <wlc_types.h>
#include <wl_ate_init.h>

/* Buffer of size WLC_SAMPLECOLLECT_MAXLEN (=10240 for 4345a0 ACPHY)
 * gets copied to this, multiple times
 */
#define ATE_SAMPLE_COLLECT_BUFFER_SIZE	(579*1024)

/* The ATE driver should provide the RATE memory buffer for the RMO feature
 * Size of entry in HW RATE memory (defined by HW) is 256
 * ATE only provide only one entry for the special rate index
 */
#define ATE_RATE_MEM_BUFFER_SIZE		256

/* Externally used ATE  data structures */
typedef struct _ate_params {
	void*	wl;
	wlc_hw_info_t * wlc_hw;
	si_t*	sih;
	uint8	gpio_input;
	uint8	gpio_output;
	bool	cmd_proceed;
	uint16	cmd_idx;
	bool	ate_cmd_done;
	uint16	gpio_de;
} ate_params_t;

enum {
	GMULT_LPF,
	GMULT_ADC,
	RCCAL_DACBUF,
	CURR_RADIO_TEMP,
	RCAL_VALUE,
	PVTMON_TEMP,	/* PVT monitor temperature in mdC (stored as uint32, interpret as int32) */
	PVTMON_VOLT	/* PVT monitor 1V0 voltage in mV */
};

/* Buffer definition for storing various register values.
 * New field need to be added at the last.
 */
struct ate_buffer_regval_st {
	uint32 gmult_lpf;       /* RCCal lpf result */
	uint32 gmult_adc;       /* RCCal adc result */
	uint32 rccal_dacbuf;    /* RCCal dacbuf result */
	uint32 curr_radio_temp; /* The current radio temperature */
	uint32 rccal_dacbuf_cmult; /* The current radio temperature */
	uint32 rcal_value[PHY_CORE_MAX]; /* Rcal value per core */
	uint32 rccal_gmult_rc;  /* Used for rccal_gmult_500fF */
	uint32 rccal_cmult_rc;  /* Used for rccal_gmult_250fF */
	uint32 nb_clip_cnt[PHY_CORE_MAX][3];  /* NB Clip Cnt */
	uint32 w3_clip_cnt[PHY_CORE_MAX][3];  /* W3 Clip Cnt */
	uint32 w0_clip_cnt[PHY_CORE_MAX][3];  /* W0 Clip Cnt */
	uint32 dc_residual[PHY_CORE_MAX][2];  /* DC residual I and Q per core */
	uint32 txiqcal_coeffs[PHY_CORE_MAX][2]; /* TX IQ cal a/b coeffs per core */
	uint32 rxiqcal_coeffs[PHY_CORE_MAX][2]; /* RX IQ cal a/b coeffs per core */
	uint32 tssi_value[PHY_CORE_MAX]; /* TSSI value per core */
	uint32 pvtmon_temp; /* PVT monitor temperature in mdC (cast to int32 for signed use) */
	uint32 pvtmon_volt; /* PVT monitor 1V0 voltage in mV */
	uint32 tempsense_adc_code[2]; /* Tempsense raw ADC code for VBG and VBE */
	uint32 minipmu_calcode; /* Minipmu calcode */
};

typedef struct ate_buffer_regval_st ate_buffer_regval_t;
extern ate_buffer_regval_t ate_buffer_regval[];
extern uint32 ate_phy_test_tssi_ret;
extern uint16 ate_phy_radio_regval;
extern uint32 ate_phytable_upper32, ate_phytable_lower32;
extern uint32 ate_pmuccreg_val;
extern uint16 ate_ret_phy_rxiqest[WL_STA_ANT_MAX];

/* Buffer for storing various register values */
extern ate_params_t ate_params;
extern char ate_buffer_sc[];
extern char ate_rmo_buf[];
extern uint32 ate_buffer_sc_size;
extern void cpu_flush_cache_all(void);

/* Externally used ATE functions */
void wl_ate_cmd_proc(void);
extern void wl_ate_set_buffer_regval(uint8 type, uint32 value, int core, uint sliceidx, uint chip);

#endif /* _wl_ate_h_ */
