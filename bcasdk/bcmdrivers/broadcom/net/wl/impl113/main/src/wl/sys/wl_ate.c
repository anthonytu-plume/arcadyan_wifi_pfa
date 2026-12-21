/*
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
 * $Id: wl_ate.c 879328 2026-09-19 14:33:51Z $
 */

#include "wl_rte_priv.h"
#include "wl_ate.h"
#include <wlc_phy_hal.h>
#include <sbchipc.h>
#include "wlc_bmac.h"
#include "wlc_hw_priv.h"
#include <phy_api.h>
#include <phy_ac_info.h>
#include <wlc_radioreg_30719.h>
#include <phy_utils_reg.h>
#include <rte.h>
#include <siutils.h>
#include <hndsoc.h>
#include <sbchipc.h>
#include <sbgci.h>
#include <rte_gpio.h>
#include <hndpmu.h>

#include <stdio.h>

/* Macros */
#define ATE_CMD_STR_LEN_MAX	100
#define WLC_ATE_CMD_PARAMS_MAX 20
#define ATE_CMDS_NUM_MAX 0xFFF
#define ATE_CMD_CHAR_LEN 11

/* External references referred in this file */
extern hnd_dev_t *dev_list;
extern void hnd_wait_irq(si_t *sih);

/* Locally used variables */
static const char rstr_ate_cmd_def_chan[] = "ate_def_chan";
static const char rstr_ate_cmd_gpio_ip[] = "ate_gpio_ip";
static const char rstr_ate_cmd_gpio_op[] = "ate_gpio_op";
static const char rstr_ate_cmd_gpio_de[] = "ate_gpio_de";
static uint32 ate_buffer_regval_size = 0;
ate_buffer_regval_t ate_buffer_regval[MAX_MIMO_MAC_NUM+1];
static char ate_wl_cmd_name[32];

/* ATE global data structure */
ate_params_t ate_params;
char ate_buffer_sc[ATE_SAMPLE_COLLECT_BUFFER_SIZE] __attribute__ ((aligned (32)));
char ate_rmo_buf[ATE_RATE_MEM_BUFFER_SIZE] __attribute__ ((aligned (32)));
uint32 ate_buffer_sc_size = 0;
uint32 ate_phy_test_tssi_ret = 0;
uint16 ate_phy_radio_regval = 0;
uint32 ate_phytable_upper32 = 0, ate_phytable_lower32 = 0;
uint32 ate_pmuccreg_val = 0;
uint16 ate_ret_phy_rxiqest[WL_STA_ANT_MAX];

void wl_ate_set_buffer_regval(uint8 type, uint32 value, int core, uint sliceidx, uint chip);

/* Locally used ATE functions */
static int wl_ate_cmd_preproc(char **argv, char *cmd_str);
static void wl_ate_wl_cmd_alias_proc(char **argv);
static bool wlc_ate_capable_chip(uint32 devid);
static void wl_ate_sc_init(wl_info_t *wl, hnd_dev_t *dev);
static void wl_ate_gpio_isr(uint32 stat, void* cbdata);
static void wl_ate_gpio_init(wlc_info_t *wlc, si_t *sih, hnd_dev_t *dev);
static void wl_ate_set_xtal(wlc_info_t *wlc, si_t *sih);
void wl_ate_set_xtal(wlc_info_t *wlc, si_t *sih)
{
	uint32 val;
	wlc_hw_info_t *wlc_hw = wlc->hw;
	phy_info_t *pi = wlc_hw->band->pi;

	/* Guard: skip all register accesses if the D11 MAC core is not up.
	 * wlc_hw->clk is FALSE when the firmware clock path has not been enabled.
	 * si_iscoreup() reads the SI core status flags to confirm the core is out of reset.
	 */
	if (!wlc_hw->clk || !si_iscoreup(wlc_hw->sih)) {
		printf("ATE: wlc_ate_set_xtal: MAC core not up (clk=%d coreup=%d), skip\n",
			wlc_hw->clk, si_iscoreup(wlc_hw->sih));
		return;
	}

	/* enable PMU_CC1 bit 25 */
	val = (1 << 25);
	si_pmu_chipcontrol(sih, PMU_CHIPCTL1, val, val);
	/*
	 * XTAL_OVR_0 (PLL0 reg 0xaf): full-register write 0x600
	 *   bit9  (0x200) = ovr_XTAL_reset_ACL    = 1
	 *   bit10 (0x400) = ovr_XTAL_startup_rst_n = 1
	 *   all other OVR bits cleared (equivalent to bp_write mac+0x3da 0x600)
	 */
	WRITE_RADIO_PLLREG_30719(pi, XTAL_OVR_0, 0,
		RF_30719_XTAL_OVR_0_ovr_XTAL_reset_ACL_MASK(0) |       /* bit9  = 0x200 */
		RF_30719_XTAL_OVR_0_ovr_XTAL_startup_rst_n_MASK(0));   /* bit10 = 0x400 */
	OSL_DELAY(100);
	/*
	 * XTAL_10 (PLL0 reg 0xad): full-register write 0x6
	 *   bit1 (0x2) = XTAL_startup_rst_n = 1
	 *   bit2 (0x4) = XTAL_pu_offchip_p  = 1
	 *   all other bits cleared (equivalent to bp_write mac+0x3da 0x6)
	 */
	WRITE_RADIO_PLLREG_30719(pi, XTAL_10, 0,
		RF_30719_XTAL_10_XTAL_startup_rst_n_MASK(0) |   /* bit1 = 0x2 */
		RF_30719_XTAL_10_XTAL_pu_offchip_p_MASK(0));

	/* disable PMU_CC1 bit 25 */
	val = (1 << 25);
	si_pmu_chipcontrol(sih, PMU_CHIPCTL1, val, 0);
}
void
wl_ate_set_buffer_regval(uint8 type, uint32 value, int core, uint sliceidx, uint chip)
{
	BCM_REFERENCE(core);

	switch (type) {
	case GMULT_LPF:
		ate_buffer_regval[sliceidx].gmult_lpf = value;
		break;
	case GMULT_ADC:
		ate_buffer_regval[sliceidx].gmult_adc = value;
		break;
	case RCCAL_DACBUF:
		ate_buffer_regval[sliceidx].rccal_dacbuf = value;
		break;
	case CURR_RADIO_TEMP:
		ate_buffer_regval[sliceidx].curr_radio_temp = value;
		break;
	case RCAL_VALUE:
		ate_buffer_regval[sliceidx].rcal_value[core] = value;
		break;
	case PVTMON_TEMP:
		ate_buffer_regval[sliceidx].pvtmon_temp = value;
		break;
	case PVTMON_VOLT:
		ate_buffer_regval[sliceidx].pvtmon_volt = value;
		break;
	default:
		ASSERT(0);
		break;
	}
}

static void
wl_ate_sc_init(wl_info_t *wl, hnd_dev_t *dev)
{
	/* Initialize the sample buffer */
	bzero(ate_buffer_sc, ATE_SAMPLE_COLLECT_BUFFER_SIZE);
	printf("ATE: Sample Collect Buffer Init Done\n");
}

static void
wl_ate_gpio_isr(uint32 stat, void* cbdata)
{
	/* Delay 100us by default to avoid false triggers */
	OSL_DELAY(ate_params.gpio_de);

	ate_params.cmd_proceed = TRUE;
}

static void
wl_ate_gpio_init(wlc_info_t *wlc, si_t *sih, hnd_dev_t *dev)
{
	/* Configure the GPIOs IN */
	void *info_arg = NULL;
	if (getvar(wlc->pub->vars, rstr_ate_cmd_gpio_ip))
		ate_params.gpio_input = (uint8)getintvar(NULL, rstr_ate_cmd_gpio_ip);
	else {
		printf("ATE: Please provide ate_gpio_ip=<gpio num> in nvram\n");
		return;
	}

	if (getvar(wlc->pub->vars, rstr_ate_cmd_gpio_op))
		ate_params.gpio_output = (uint8)getintvar(NULL, rstr_ate_cmd_gpio_op);
	else {
		printf("ATE: Please provide ate_gpio_op=<gpio num> in nvram\n");
		return;
	}

	if (getvar(wlc->pub->vars, rstr_ate_cmd_gpio_de)) {
		ate_params.gpio_de = (uint16)getintvar(NULL, rstr_ate_cmd_gpio_de);
		printf("ATE: gpio delay set to %d us\n",
			ate_params.gpio_de);
	}
	else {
		printf("ATE: gpio delay set to default 100 us\n");
	}

	switch (dev->devid) {
		case BCM6726_D11BE_ID:
		case BCM6726_D11BE6G_ID:
		case BCM6726_D11BE2G5G6G_ID:
		case BCM6718_D11BN_ID:
		case BCM6718_D11BN6G_ID:
		case BCM6718_D11BN2G5G6G_ID:
		case BCM6719_CHIP_ID:
		case BCM6719_D11BN_ID:
			{
				/* Configure the GPIO IN */

				/* Register the GPIO interrupt handler (FALSE = edge-detect) */
				rte_gpio_handler_register((1 << ate_params.gpio_input), FALSE,
					wl_ate_gpio_isr, info_arg);

				/* Make polarity opposite of the current value */
				si_gpiointpolarity(sih, (1 << ate_params.gpio_input),
					(si_gpioin(sih) & (1 << ate_params.gpio_input)), 0);

				/* Enable the GPIO INT specified */
				si_gpioeventintmask(sih, (1 << ate_params.gpio_input),
					(1 << ate_params.gpio_input), 0);

				printf("ATE: GPIO Input Pin %d init done devid: 0x%x\n",
					ate_params.gpio_input, dev->devid);

				/* Configure the GPIO OUT */
				si_gpioouten(sih, 1 << ate_params.gpio_output,
					1 << ate_params.gpio_output, GPIO_HI_PRIORITY);

				printf("ATE: GPIO Output Pin %d init done devid: 0x%x\n",
					ate_params.gpio_output, dev->devid);

				break;
			}
		default:
			printf("ATE: Unsupported devid: 0x%x\n", dev->devid);
			break;
	}

	return;
}

static int
wl_ate_cmd_preproc(char **argv, char *cmd_str)
{
	int param_count;
	char *array_ptr = cmd_str;

	ASSERT(strlen(cmd_str) <= ATE_CMD_STR_LEN_MAX);

	for (param_count = 0; param_count < WLC_ATE_CMD_PARAMS_MAX; param_count++)
		argv[param_count] = 0;

	for (param_count = 0; *array_ptr != '\0'; param_count++) {
		argv[param_count] = array_ptr;
		for (; (*array_ptr != '\0') && (*array_ptr != ' '); array_ptr++);
		if (*array_ptr == '\0')
			break;
		*array_ptr = '\0';
		array_ptr++;
	}

	return param_count + 1;
}

static void
wl_ate_wl_cmd_alias_proc(char **argv)
{
	bzero(ate_wl_cmd_name, sizeof(ate_wl_cmd_name));

	/* tp is phy_txpwrindex alias */
	if (!strcmp(argv[1], "tp")) {
		snprintf(ate_wl_cmd_name, sizeof(ate_wl_cmd_name), "%s", "phy_txpwrindex");
	}
	/* sc is sample_collect alias */
	else if (!strcmp(argv[1], "sc")) {
		snprintf(ate_wl_cmd_name, sizeof(ate_wl_cmd_name), "%s", "sample_collect");
	}
	/* there is not alias */
	else {
		return;
	}

	argv[1] = ate_wl_cmd_name;

	return;
}

static bool
wlc_ate_capable_chip(uint32 devid)
{
	bool retval = FALSE;
	switch (devid) {
		case BCM6726_D11BE_ID:
		case BCM6726_D11BE6G_ID:
		case BCM6726_D11BE2G5G6G_ID:
		case BCM6718_D11BN_ID:
		case BCM6718_D11BN6G_ID:
		case BCM6718_D11BN2G5G6G_ID:
		case BCM6719_CHIP_ID:
		case BCM6719_D11BN_ID:
			retval = TRUE;
			break;
		default:
			retval = FALSE;
	}
	return retval;
}

void
wl_ate_cmd_proc(void)
{
	char *ate_str = NULL;
	char *argv[WLC_ATE_CMD_PARAMS_MAX];
	uint8 argc = 0;
	char ate_cmd_str[ATE_CMD_CHAR_LEN] = {0};
	char ate_cmd_alias_str[ATE_CMD_CHAR_LEN] = {0};
	char ate_cmd_num[4];
	wl_info_t *wl = NULL;
	wlc_info_t *wlc = NULL;
	int delay = 0;
	uint32 mva;

	if ((ate_params.ate_cmd_done == TRUE) ||	/* All commands executed */
		(ate_params.cmd_proceed == FALSE))		/* Waiting for GPIO trigger */
		return;

	ASSERT(ate_params.wl);
	wl = ate_params.wl;
	wlc = wl->wlc;

	if (ate_params.cmd_idx == 0) {
		printf("ATE CMD : START!!!\n");
		/* Be prepared for a Wait for INT ATE command */
		ate_params.cmd_proceed = FALSE;
	}

	do {
		/* Preparing search string 'ate_cmdXX', to extract ATE commands from NVRAM */
		snprintf(ate_cmd_num, sizeof(ate_cmd_num), "%02X", ate_params.cmd_idx);
		snprintf(ate_cmd_str, sizeof(ate_cmd_str), "%s%s", "ate_cmd", ate_cmd_num);
		ate_str = getvar(wlc->pub->vars, ate_cmd_str);

		/* 'ate_cmdXX' alias, search string 'acXX', to extract ATE commands from NVRAM */
		if (ate_str == NULL) {
			snprintf(ate_cmd_alias_str, sizeof(ate_cmd_alias_str), "%s%s",
				"ac", ate_cmd_num);
			ate_str = getvar(wlc->pub->vars, ate_cmd_alias_str);
		}

		if (ate_str) {
			printf("ATE CMD%02X: %s\n", ate_params.cmd_idx, ate_str);
			argc = wl_ate_cmd_preproc(argv, ate_str);

			if ((strcmp(argv[0], "ate_cmd_wait_gpio_rising_edge") == 0) ||
				(strcmp(argv[0], "ate_wt") == 0)) {
				/* disable deadman timer while going into wait SR */
				hnd_thread_watchdog_enable(FALSE);
				/* Execute the ATE command */
				if (ate_params.cmd_proceed == TRUE) {
					ate_params.cmd_proceed = FALSE;
					/* Proceed with the next ATE command */
					ate_params.cmd_idx++;
					printf("\n");
					continue;
				} else {
					return;
				}
			} else if ((strcmp(argv[0], "ate_cmd_write_gpio") == 0) ||
				(strcmp(argv[0], "ate_wr") == 0) || (strcmp(argv[0], "ar") == 0)) {
				/* Write to the assigned GPIO */
				si_gpioout(ate_params.sih, 1 << ate_params.gpio_output,
					(strcmp(argv[1], "0")) << ate_params.gpio_output,
					GPIO_HI_PRIORITY);

				/* Proceed with the next ATE command */
				ate_params.cmd_idx++;
				continue;
			} else if (strcmp(argv[0], "ate_cmd_delay_in_us") == 0) {
				delay = atoi(argv[1]);
				OSL_DELAY(delay);
				/* Proceed with the next ATE command */
				ate_params.cmd_idx++;
				continue;
			} else if ((strcmp(argv[0], "ate_cmd_flush_dcache_all") == 0) ||
				(strcmp(argv[0], "ate_fl") == 0) || (strcmp(argv[0], "fl") == 0)) {
				cpu_flush_cache_all();
				printf("cpu flush all dcache\n");
				/* Proceed with the next ATE command */
				ate_params.cmd_idx++;
				continue;
			} else if (strcmp(argv[0], "ate_cmd_flush_dcache_scbuf") == 0) {
				/* flush cache (clean and invalidation) by MVA to PoC */
				for (mva = (uint32)ate_buffer_sc;
					mva < (uint32)ate_buffer_sc + ate_buffer_sc_size;
					mva = mva + 64) {
					asm volatile("mcr p15, 0, %0, c7, c14, 1" : : "r" (mva));
				}
				mva = (uint32)&ate_buffer_sc_size;
				asm volatile("mcr p15, 0, %0, c7, c14, 1" : : "r" (mva));
				printf("cpu flush dcache for ate_buffer_sc\n");
				/* Proceed with the next ATE command */
				ate_params.cmd_idx++;
				continue;
			} else if (strcmp(argv[0], "ate_cmd_flush_dcache_regval") == 0) {
				for (mva = (uint32)&ate_buffer_regval;
					mva < (uint32)&ate_buffer_regval + ate_buffer_regval_size;
					mva = mva + 64) {
					asm volatile("mcr p15, 0, %0, c7, c14, 1" : : "r" (mva));
				}
				mva = (uint32)&ate_buffer_regval_size;
				asm volatile("mcr p15, 0, %0, c7, c14, 1" : : "r" (mva));
				printf("cpu flush dcache for regval\n");
				/* Proceed with the next ATE command */
				ate_params.cmd_idx++;
				continue;
			} else if ((strcmp(argv[0], "ate_cmd_set_xtal") == 0)) {
				wl_ate_set_xtal(wlc, ate_params.sih);
				/* Proceed with the next ATE command */
				ate_params.cmd_idx++;
				continue;
			} else if ((strcmp(argv[0], "ate_cmd_read_pvt") == 0)) {
#ifdef AVS
				/* Read PVT (Process/Voltage/Temperature) monitor values.
				 * In ATE builds the AVS background thread is disabled;
				 * this command provides on-demand PVT readings by calling
				 * read_pvt_value() directly via wl_avs_read_pvt().
				 * Results are printed and saved into ate_buffer_regval:
				 *   ate_buffer_regval[0].pvtmon_temp  (slice0 temp, mdC as int32)
				 *   ate_buffer_regval[1].pvtmon_temp  (slice1 temp, mdC as int32)
				 *   ate_buffer_regval[0].pvtmon_volt  (slice0 1V0, mV)
				 *   ate_buffer_regval[1].pvtmon_volt  (slice1 1V0, mV)
				 */
				{
					int  pvt_temp0 = 0, pvt_temp1 = 0;
					uint pvt_volt0 = 0, pvt_volt1 = 0;
					wl_avs_read_pvt(wl->avs, &pvt_temp0, &pvt_temp1,
					                &pvt_volt0, &pvt_volt1);
					wl_ate_set_buffer_regval(PVTMON_TEMP, (uint32)pvt_temp0,
					                         -1, 0, wlc->pub->sih->chip);
					wl_ate_set_buffer_regval(PVTMON_TEMP, (uint32)pvt_temp1,
					                         -1, 1, wlc->pub->sih->chip);
					wl_ate_set_buffer_regval(PVTMON_VOLT, pvt_volt0,
					                         -1, 0, wlc->pub->sih->chip);
					wl_ate_set_buffer_regval(PVTMON_VOLT, pvt_volt1,
					                         -1, 1, wlc->pub->sih->chip);
				}
#endif /* AVS */
				/* Proceed with the next ATE command */
				ate_params.cmd_idx++;
				continue;
			} else {
				if (argc > 1) {
					/* Execute the ATE wl command */
					if (!strcmp(argv[1], "channel"))
						wl_intrsoff(wl);

					wl_ate_wl_cmd_alias_proc(argv);

					do_wl_cmd((uint32)wlc->wl, argc, argv);

					if (!strcmp(argv[1], "channel") && (wlc->pub->up))
						wl_intrson(wl);
				} else {
					printf("ATE Command: Invalid command : %s. "
						"Num of params : %d\n", ate_str, argc);
				}
				ate_params.cmd_idx++;
			}
		} else {
			ate_params.cmd_idx++;
		}
	} while (ate_params.cmd_idx < ATE_CMDS_NUM_MAX);

	printf("ATE CMD : END!!!\n");

	cpu_flush_cache_all();
	printf("cpu flush all dcache after all ate commands end\n");

	/* All ATE commands done, update the variables accordingly */
	ate_params.cmd_idx = 0;
	ate_params.ate_cmd_done = TRUE;

	return;
}

void
wl_ate_init(si_t *sih, hnd_dev_t *bcmwl)
{
	hnd_dev_t *dev = bcmwl;
	wl_info_t *wl = NULL;
	wlc_info_t *wlc = NULL;
	wlc_hw_info_t *wlc_hw = NULL;

	/* Validate chip - ATE commands supported for some chips only */
	while (dev) {
		if (wlc_ate_capable_chip(dev->devid))
			break;
		dev = dev->next;
	}
	if (!dev) {
		printf("ATE: This chip is NOT supported for ATE operations!!!\n");
		ASSERT(FALSE);
		return;
	}
	wl = ate_params.wl = dev->softc;
	wlc = wl->wlc;
	wlc_hw = wlc->hw;
	ate_params.sih = sih;
	ate_params.wlc_hw = wlc_hw;

	/* Init ATE params */
	ate_params.cmd_proceed = TRUE;
	ate_params.ate_cmd_done = FALSE;
	ate_params.cmd_idx = 0;
	ate_params.gpio_input = 0xFF;
	ate_params.gpio_output = 0xFF;
	ate_params.gpio_de = 100;

	/* Init the GPIOs, if needed */
	wl_ate_gpio_init(wlc, sih, dev);

	/* Configure the default chanspec */
	if (getvar(wlc->pub->vars, rstr_ate_cmd_def_chan)) {
		uint16 channel = (uint16)getintvar(NULL, rstr_ate_cmd_def_chan);
		wlc->default_bss->chanspec =
			CH20MHZ_CHSPEC(channel, WL_CHANNEL_2G5G_BAND(channel));
	}

	/* Init the sample collect related params */
	wl_ate_sc_init(wl, dev);

	/* Initialize the Regval buffer related params */
	bzero((char *) &ate_buffer_regval, sizeof(ate_buffer_regval));
	ate_buffer_regval_size = sizeof(ate_buffer_regval);
	/* Done with init */
	printf("ATE: Init done\n");
}
