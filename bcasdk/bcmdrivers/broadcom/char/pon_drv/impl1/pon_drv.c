/*
  <:copyright-BRCM:2015:proprietary:standard
  
     Copyright (c) 2015 Broadcom 
     All Rights Reserved
  
   This program is the proprietary software of Broadcom and/or its
   licensors, and may only be used, duplicated, modified or distributed pursuant
   to the terms and conditions of a separate, written license agreement executed
   between you and Broadcom (an "Authorized License").  Except as set forth in
   an Authorized License, Broadcom grants no license (express or implied), right
   to use, or waiver of any kind with respect to the Software, and Broadcom
   expressly reserves all rights in and to the Software and all intellectual
   property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
   NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
   BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
  
   Except as expressly set forth in the Authorized License,
  
   1. This program, including its structure, sequence and organization,
      constitutes the valuable trade secrets of Broadcom, and you shall use
      all reasonable efforts to protect the confidentiality thereof, and to
      use this information only in connection with your use of Broadcom
      integrated circuit products.
  
   2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
      AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
      WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
      RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
      ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
      FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
      COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
      TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
      PERFORMANCE OF THE SOFTWARE.
  
   3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
      ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
      INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
      WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
      IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
      OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
      SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
      SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
      LIMITED REMEDY.
  :>
*/

/****************************************************************************
 *
 * pon_drv.c -- Bcm Pon driver
 *
 * Description:
 *      This file contains BCM Wan Serdes, Wan Top, Wan Gearbox driver
 *
 * Authors: Fuguo Xu, Akiva Sadovski
 *
 * $Revision: 1.2 $
 *
 * $Id: pon_drv.c,v 1.1 2015/12/21 Fuguo Exp $
 *
 * $Log: pon_drv.c,v $
 * Revision 1.1  2015/12/21 Fuguo
 * Initial version.
 * Revision 1.2  2017/7 VZ, MJ
 * Update
 *
 ****************************************************************************/

#include <linux/delay.h>
#include "pmc_core_api.h"
#include "pmc_wan.h"
#include "board.h"
#include "wan_drv.h"
#include "pon_drv.h"
#include "opticaldet.h" /* User for TRX_ACTIVE* defines */
#include "gpon_ag.h"
#if defined(CONFIG_BCM_NGPON_SUPPORT) || defined(CONFIG_BCM_NGPON_SUPPORT_MODULE)
#include "ngpon_gearbox_ag.h"
#endif
#include "ru_types.h"
#include "ru_remap.h"
#include "eagle_onu10g_interface.h"
#include "eagle_onu10g_ucode_image.h"
#include "eagle_onu10g_functions.c"
#include "tod_ag.h"
#include "misc_ag.h"
#include "wan_serdes_ag.h"
#include "serdes_status_ag.h"
#if defined (CONFIG_BCM96858) || defined (CONFIG_BCM96856) || defined (CONFIG_BCM963158)
#include "top_scratch_ag.h"
#endif
#include "pmi_ag.h"
#include "pon_drv_serdes_util.h"
#include "ru.h"
#include "pon_drv_gpon_init.h"
#include "early_txen_ag.h"
#include "trxbus.h"
#include "pmc_wan.h"

#include <linux/bcm_log.h>

#define FIRMWARE_READY_TIMEOUT_MS 1000

static int bus = -1;

static struct serdes_data
{
    int rx_polarity_invert;
    int tx_polarity_invert;
} g_serdes_data;

typedef struct wan_info_s
{
    char *name;
} wan_info_t;

static uint8_t *serdes_ucode = eagle_onu10g_ucode_image;
static uint16_t serdes_ucode_len = EAGLE_ONU10G_UCODE_IMAGE_SIZE;
static serdes_wan_type_t wan_serdes_type = SERDES_WAN_TYPE_NONE;
static DEFINE_MUTEX(config_lock);

static uint16_t dts_tx_amp = UNDEF_TX_AMP_FIR;
static  int16_t dts_tx_fir_a[] = { [0 ... 4] = UNDEF_TX_AMP_FIR, };

/* fix for missing prototype
 * making this function static is causing modpost: "__bad_udelay" 
 */
err_code_t serdes_poll_uc_dsc_ready_for_cmd(uint32_t timeout_ms);


int pon_serdes_lof_fixup_cfg(pon_serdes_lof_fixup_fifo_t *_fifo_cb, void (*reset_cb)(void), void (*pmd_rx_restart_cb)(void), void (*reset_rx_fifo_cb)(void), void (*reset_tx_fifo_cb)(void), void (*reset_gb_cb)(void));
void pon_serdes_lof_fixup_decfg(void);

int wantop_bus_get(void)
{
    return bus;
}
EXPORT_SYMBOL(wantop_bus_get);

static int bcmfun_bus_get(void *ptr)
{
    return wantop_bus_get();
}

int is_pmd(void)
{
    return 0;
}


extern const ru_block_rec *WAN_TOP_BLOCKS[];

static wan_info_t wan_info [] =
{
    [SERDES_WAN_TYPE_NONE]                  = {.name="Unknown Wan type"},
    [SERDES_WAN_TYPE_GPON]                  = {.name="GPON"},
    [SERDES_WAN_TYPE_EPON_1G]               = {.name="EPON_1G"},
    [SERDES_WAN_TYPE_EPON_2G]               = {.name="EPON_2G"},
    [SERDES_WAN_TYPE_AE]                    = {.name="AE"},
    [SERDES_WAN_TYPE_AE_2_5G]               = {.name="AE_2_5G"},
    [SERDES_WAN_TYPE_AE_2_5G_R]             = {.name="AE_2_5G_R"},
    [SERDES_WAN_TYPE_AE_5G]                 = {.name="AE_5G"},
    [SERDES_WAN_TYPE_AE_10G]                = {.name="AE_10G"},
    [SERDES_WAN_TYPE_EPON_10G_SYM]          = {.name="EPON_10G_SYM"},
    [SERDES_WAN_TYPE_EPON_10G_ASYM]         = {.name="EPON_10G_ASYM"},
    [SERDES_WAN_TYPE_XGPON_10G_2_5G]        = {.name="XGPON_10G_2_5G"},
    [SERDES_WAN_TYPE_NGPON_10G_10G]         = {.name="NGPON_10G_10G"},
    [SERDES_WAN_TYPE_NGPON_10G_10G_8B10B]   = {.name="NGPON_10G_10G_8B10B"},
    [SERDES_WAN_TYPE_NGPON_10G_2_5G_8B10B]  = {.name="NGPON_10G_2_5G_8B10B"},
    [SERDES_WAN_TYPE_NGPON_10G_2_5G]        = {.name="NGPON_10G_2_5G"},
};



static inline int use_fw(serdes_wan_type_t wan_type)
{
    /* exclude EPON AE 10G mode */
    return (wan_type == SERDES_WAN_TYPE_NGPON_10G_10G) || (wan_type == SERDES_WAN_TYPE_EPON_10G_SYM);
}

err_code_t serdes_poll_uc_dsc_ready_for_cmd(uint32_t timeout_ms)
{
    int32_t loop;
    uint8_t ready_for_cmd;
    uint8_t error_found;
    uint8_t gp_uc_req;
    uint8_t supp_info;
    uint8_t state;

    /* read quickly for 10 tries */
    for (loop = 0; loop < 100; loop++)
    {
        ESTM(ready_for_cmd = rd_uc_dsc_ready_for_cmd());
        if (ready_for_cmd)
        {
            ESTM(error_found = rd_uc_dsc_error_found());
            if (error_found)
            {
                ESTM(gp_uc_req = rd_uc_dsc_gp_uc_req());
                ESTM(supp_info = rd_uc_dsc_supp_info());
                __logError("DSC command returned error (after cmd) cmd = x%x, supp_info = x%x.", gp_uc_req, supp_info);
                return(_error(ERR_CODE_UC_CMD_RETURN_ERROR));
            }
            return (ERR_CODE_NONE);
        }
        if (loop > 10)
            udelay(10 * timeout_ms);
    }
    __logError("DSC ready for command is not working, applying workaround and getting debug info!");
    ESTM(gp_uc_req = rd_uc_dsc_gp_uc_req());
    ESTM(supp_info = rd_uc_dsc_supp_info());
    ESTM(state = rd_dsc_state());
    __logError("DSC: supp_info = x%x\nDSC: gp_uc_req = x%x\nDSC: state = x%x", supp_info, gp_uc_req, state);
    /* artifically terminate the command to re-enable the command interface */
    wr_uc_dsc_ready_for_cmd(0x1);
    return (_error(ERR_CODE_POLLING_TIMEOUT));
}

#define MAX_RETRIES 10

static err_code_t serdes_firmware_download(void)
{
    err_code_t err = ERR_CODE_NONE;
    int i = 0;

    __logInfo("ucode_len=%d", serdes_ucode_len);

    eagle_onu10g_uc_reset(1);

    /* Load a new firmware. */
    while ((err = eagle_onu10g_ucode_mdio_load(serdes_ucode, serdes_ucode_len)) != ERR_CODE_NONE)
    {
        __logError("Firmware download failed");
        if (i++ < MAX_RETRIES)
            __logError("retrying...");
        else
            return err;
    }
    __logInfo("Firmware download succeeded\nFirmware verify ...");

    eagle_onu10g_delay_us(500);

    err = eagle_onu10g_ucode_load_verify(serdes_ucode, serdes_ucode_len);
    if (err != ERR_CODE_NONE)
    {
        __logError("Firmware verify failed");
        return err;
    }
    __logInfo("Firmware verify ok");

    /* Activate the firmware.*/
    eagle_onu10g_uc_active_enable(1);

    /* De-assert micro reset */
    eagle_onu10g_uc_reset(0);

    /* Wait until the firmware is executing (ready). */
    err = serdes_poll_uc_dsc_ready_for_cmd(FIRMWARE_READY_TIMEOUT_MS);
    if (err != ERR_CODE_NONE)
    {
        __logError("Firmware not ready.");
        return err;
    }

    __logInfo("Firmware is ready");
    return ERR_CODE_NONE;
}

void wan_serdes_temp_init(void)
{
#if defined(CONFIG_BCM_WAN_EAGLE_EXT_TEMP_SENSOR)
/* map temp range -40C..125C --> 924..588 for TMONT register, w/o fp.  eg 0C --> 843,  25C --> 0x318 */
#define SLOPE   (588-924) / (125000 - (-40000))      /* do NOT surround with (), for precision */
#define X0      (843)
    int32_t ret = -1, temp = 25000, adc = 0;
    ret = GetPVT(kTEMPERATURE, 0, &adc);
    if (ret)
    {
        __logError("\n Failed to get RAIL 0 die temperature, ret=%d\n", ret);
    }
    temp = pmc_convert_pvtmon(kTEMPERATURE, adc);      /* milliCelsius */
    __logDebug("\n DieTemp: %d.%03dC\n", temp / 1000, abs(temp) % 1000);
    temp = X0 + temp * SLOPE;

    RU_FIELD_WRITE(0, WAN_SERDES, TEMP_CTL, WAN_TEMPERATURE_READ,  temp);
    mdelay(1);
    RU_FIELD_WRITE(0, WAN_SERDES, TEMP_CTL, WAN_TEMPERATURE_STROBE,  1);
    mdelay(1);
    RU_FIELD_WRITE(0, WAN_SERDES, TEMP_CTL, WAN_TEMPERATURE_STROBE,  0);
    mdelay(1);
#endif
}

static void pon_lof_handler(void)
{
    wr_cdr_freq_override_val(0x690);
    wr_cdr_freq_override_en(1);
    wr_cdr_freq_override_en(0);
#if defined(CONFIG_BCM_NGPON_SUPPORT) || defined(CONFIG_BCM_NGPON_SUPPORT_MODULE)
    ngpon_wan_top_reset_gearbox_rx();
#endif
}

/* additional fixup needed when serdes fw running */
static inline void pon_serdes_lof_fixup_cfg_with_fw(serdes_wan_type_t wan_type)
{
    if ((wan_type == SERDES_WAN_TYPE_XGPON_10G_2_5G) ||
        (wan_type == SERDES_WAN_TYPE_NGPON_10G_10G) ||
        (wan_type == SERDES_WAN_TYPE_NGPON_10G_10G_8B10B) ||
        (wan_type == SERDES_WAN_TYPE_NGPON_10G_2_5G_8B10B) ||
        (wan_type == SERDES_WAN_TYPE_NGPON_10G_2_5G))
    {
#if defined(CONFIG_BCM_NGPON_SUPPORT) || defined(CONFIG_BCM_NGPON_SUPPORT_MODULE)
        if (use_fw(wan_type))
            pon_serdes_lof_fixup_cfg(NULL, pon_lof_handler, pmd_rx_restart, reset_ngpon_rx_fifo, reset_ngpon_tx_fifo, ngpon_wan_top_reset_gearbox_rx);
        else
#endif
            pon_serdes_lof_fixup_cfg(NULL, pon_lof_handler, NULL, NULL, NULL, NULL);
    }
}

static void data_polarity_invert(void)
{
    if (g_serdes_data.rx_polarity_invert)
        wr_rx_pmd_dp_invert(1);

    if (g_serdes_data.tx_polarity_invert)
        wr_tx_pmd_dp_invert(1);
}

static void wan_top_tod_cfg(serdes_wan_type_t wan_type)
{
    tod_config_0 config_0 = {};

    /* WAN source select */
    switch (wan_type)
    {
        case SERDES_WAN_TYPE_GPON:
        case SERDES_WAN_TYPE_NONE:
            config_0.cfg_ts48_mac_select = 0x2;
            break;

        case SERDES_WAN_TYPE_EPON_1G:
        case SERDES_WAN_TYPE_EPON_2G:
            config_0.cfg_ts48_mac_select = 0x0;
            break;

        case SERDES_WAN_TYPE_EPON_10G_ASYM:
        case SERDES_WAN_TYPE_EPON_10G_SYM:
            config_0.cfg_ts48_mac_select = 0x1;
            break;

        case SERDES_WAN_TYPE_XGPON_10G_2_5G:
        case SERDES_WAN_TYPE_NGPON_10G_10G:
        case SERDES_WAN_TYPE_NGPON_10G_2_5G:
#if defined(CONFIG_BCM963158)
            config_0.cfg_ts48_mac_select = 0x2;
#else
            config_0.cfg_ts48_mac_select = 0x3;
#endif
            break;

        case SERDES_WAN_TYPE_AE:
        case SERDES_WAN_TYPE_AE_2_5G:
        case SERDES_WAN_TYPE_AE_2_5G_R:
        case SERDES_WAN_TYPE_AE_5G:
        case SERDES_WAN_TYPE_AE_10G:
            config_0.cfg_ts48_mac_select = 0x4;
            break;

        default:
            config_0.cfg_ts48_mac_select = 0x0;
            break;
    }

#if !defined(CONFIG_BCM963158)
    config_0.cfg_ts48_enable = 1;
#endif
#if defined (CONFIG_BCM96858) || defined(CONFIG_BCM963158)
    config_0.cfg_ts48_pre_sync_fifo_load_rate = 0x6;
#endif
    ag_drv_tod_config_0_set(&config_0);

    /* Assert in order to set configuration */
#if !defined(CONFIG_BCM963158)
    config_0.cfg_ts48_enable = 0;
#endif
    ag_drv_tod_config_0_set(&config_0);

#if defined(CONFIG_BCM963158)
    RU_FIELD_WRITE(0, CLOCK_SYNC_CONFIG, IG, CFG_GPIO_1PPS_SRC,  0);
#endif
}

void serdes_eye_graph_display(void)
{
    int16_t ret;

    ret = eagle_onu10g_display_eye_scan();
    mdelay(40);
}

static uint8_t _get_gpon_lbe_invert_bit_val(int trx_lbe_polarity, int trx_tx_sd_polarity)
{
    return trx_lbe_polarity ^ trx_tx_sd_polarity;
}

static uint8_t _get_epon_ae_lbe_invert_bit_val(int trx_lbe_polarity, int trx_tx_sd_polarity)
{
    return 0;
}

static void wan_top_set_lbe_invert(uint8_t lbe_invert_bit)
{
#undef MISC  /* to allow access by name to "MISC" registers in Gearbox */
    misc_misc_3 misc3_reg; 

    ag_drv_misc_misc_3_get(&misc3_reg);
    misc3_reg.cr_xgwan_top_wan_misc_wan_cfg_laser_invert = lbe_invert_bit;
    ag_drv_misc_misc_3_set(&misc3_reg);
}

static int is_gpon_ngpon_mode(serdes_wan_type_t wan_type)
{
    return !(wan_type == SERDES_WAN_TYPE_EPON_1G ||
          wan_type == SERDES_WAN_TYPE_AE ||
          wan_type == SERDES_WAN_TYPE_AE_2_5G ||
          wan_type == SERDES_WAN_TYPE_EPON_2G ||
          wan_type == SERDES_WAN_TYPE_EPON_10G_ASYM ||
          wan_type == SERDES_WAN_TYPE_EPON_10G_SYM ||
          wan_type == SERDES_WAN_TYPE_AE_5G ||
          wan_type == SERDES_WAN_TYPE_AE_10G ||
          wan_type == SERDES_WAN_TYPE_AE_2_5G_R);
}

extern unsigned long TOP_SCRATCH_ADDRS[];

static void update_wan_pmd_tx_disable(int disable)
{
    RU_FIELD_WRITE(0, MISC, 2, CR_XGWAN_TOP_WAN_MISC_PMD_TX_DISABLE, disable);
}

int wan_serdes_config(serdes_wan_type_t wan_type)
{
    int pll50mhz = 1; /* Fixed serdes PLL clock as 50MHz */
    int rc = 0;

    mutex_lock(&config_lock);

    if (wan_type >= sizeof(wan_info)/sizeof(wan_info_t) || wan_type == SERDES_WAN_TYPE_NONE)
    {
        __logError("wan_type=%d is invalid.", wan_type);
        rc = ERR_CODE_INVALID_RAM_ADDR;
        goto exit;
    }

    if (wan_type == wan_serdes_type)
    {
        __logInfo("Already initalized for wan_type(%s), do nothing.\n", wan_info[wan_type].name);
        goto exit;
    }

    __logInfo("Wan type: %s", wan_info[wan_type].name);

    pon_serdes_lof_fixup_cfg_with_fw(wan_type);

    __logInfo("Configured with %s Mhz PLL", !pll50mhz ? "156.25" : "50");
    if (is_gpon_ngpon_mode(wan_type))
        pon_drv_gpon_init(wan_type, pll50mhz);
    else
        pon_drv_epon_init(wan_type, pll50mhz);

    wan_top_tod_cfg(wan_type);

    data_polarity_invert();

    if (use_fw(wan_type))
    {
        __logInfo("Load & verify microcode ...");
        serdes_firmware_download();
        mdelay(1000);
        rx_sigdet_force();
    }

    set_tx_amp_fir(dts_tx_amp, dts_tx_fir_a);

    writePONSerdesReg(0x0800, MDIO_MMDSEL_AER_COM_mdio_mmd_select, 0x8000, 0x8000);
    writePONSerdesReg(0x0800, MDIO_MMDSEL_AER_COM_mdio_brcst_port_addr, 0x0008, 0x001f);
    mdelay(1000);

    wan_serdes_type = wan_type;

exit:

    mutex_unlock(&config_lock);

    return rc;
}
EXPORT_SYMBOL(wan_serdes_config);

static int __wan_serdes_config(void *ptr)
{
    return ptr ? wan_serdes_config(*(serdes_wan_type_t *)ptr) : -1;
}

int wan_serdes_deconfig(void)
{
    mutex_lock(&config_lock);
    wan_serdes_type = SERDES_WAN_TYPE_NONE;
    mutex_unlock(&config_lock);
    return 0;
}
EXPORT_SYMBOL(wan_serdes_deconfig);

serdes_wan_type_t wan_serdes_type_get(void)
{
    serdes_wan_type_t wan_type = SERDES_WAN_TYPE_NONE;

    mutex_lock(&config_lock);
    wan_type = wan_serdes_type;
    mutex_unlock(&config_lock);

    return wan_type;
}
EXPORT_SYMBOL(wan_serdes_type_get);

int wan_serdes_type_try_get(serdes_wan_type_t *wan_type)
{
    if (wan_type == NULL)
        return -EINVAL;

    /* not get lock */
    if (!mutex_trylock(&config_lock))
        return -EBUSY;

    *wan_type = wan_serdes_type;
    mutex_unlock(&config_lock);

    return 0;
}
EXPORT_SYMBOL(wan_serdes_type_try_get);

void wan_prbs_status(int *valid, uint32_t *errors)
{
    err_code_t err;
    uint8_t lock_lost;
    uint8_t lock;

    /* Check for PRBS lock */
    err= eagle_onu10g_prbs_chk_lock_state(&lock);
    if (ERR_CODE_NONE != err)
    {
        __logError("Get prbs_chk_lock_state failed. err=%d", err);
        return;
    }

    /* Check for PRBS lock lost */
    err= eagle_onu10g_prbs_err_count_state(errors, &lock_lost);
    if (ERR_CODE_NONE != err)
    {
        __logError("Get prbs_err_count_state failed. err=%d", err);
        return;
    }

    if (lock && !lock_lost && *errors == 0)
        *valid = 1;
    else
        *valid = 0;
}
EXPORT_SYMBOL(wan_prbs_status);

void wan_prbs_gen(uint32_t enable, int enable_host_tracking, int mode, serdes_wan_type_t wan_type, int *valid)
{
    enum srds_prbs_polynomial_enum prbs_poly_mode;
    enum srds_prbs_checker_mode_enum prbs_checker_mode;
    uint32_t errors;
    bcmFun_t *cb;
    pmd_pbrs_param params;

    *valid = 0;

    if (!enable)
    {
        trxbus_prbs_set(wantop_bus_get(), 0);

        /* Disable PRBS */
        eagle_onu10g_tx_prbs_en(0);
        eagle_onu10g_rx_prbs_en(0);

	cb=bcmFun_get(BCM_FUN_ID_PMD_PRBS);
	if(cb)
	{
		params.enable=(uint16_t)enable;
		params.prbs_mode=1;
		cb(&params);
	}


    }
    else
    {
        if (mode == 0) /* PRBS 7 */
            prbs_poly_mode = PRBS_7;
        else if (mode == 1) /* PRBS 15 */
            prbs_poly_mode = PRBS_15;
        else if (mode == 2) /* PRBS 23 */
            prbs_poly_mode = PRBS_23;
        else if (mode == 3) /* PRBS 31 */
            prbs_poly_mode = PRBS_31;
        else
        {
            __logError("wan_prbs_gen unknown mode %d", mode);
            return;
        }

	cb=bcmFun_get(BCM_FUN_ID_PMD_PRBS);
	if(cb)
	{
		params.enable=(uint16_t)enable;
		params.prbs_mode=1;
		cb(&params);
	}

        trxbus_prbs_set(wantop_bus_get(), 1);
        /* config Generator and checker */
        prbs_checker_mode = PRBS_SELF_SYNC_HYSTERESIS;
        eagle_onu10g_config_tx_prbs(prbs_poly_mode, 0);
        eagle_onu10g_config_rx_prbs(prbs_poly_mode, prbs_checker_mode, 0);

        /* Enable PRBS Generator*/
        eagle_onu10g_tx_prbs_en(1);

        /* Enable PRBS checker */
        eagle_onu10g_rx_prbs_en(1);
        wan_prbs_status(valid, &errors); /* Clear counters */
        udelay(100);

        wan_prbs_status(valid, &errors);
    }
}
EXPORT_SYMBOL(wan_prbs_gen);

#if defined(CONFIG_BCM_NGPON_SUPPORT) || defined(CONFIG_BCM_NGPON_SUPPORT_MODULE)
int ngpon_wan_post_init (uint32_t sync_frame_length)
{
    bdmf_error_t rc = 0;
    ngpon_gearbox_tx_ctl tx_ctl;

    rc = ag_drv_ngpon_gearbox_tx_ctl_get(&tx_ctl);
    if (rc != BDMF_ERR_OK)
    {
        __logError("Cannot read ngpon_gearbox_tx_ctl rc=%d", rc);
    }

    /*
    * Disable Gearbox Tx
    */
    tx_ctl.cfngpongboxtxen = 0;

    rc = ag_drv_ngpon_gearbox_tx_ctl_set(&tx_ctl);
    if (rc != BDMF_ERR_OK)
    {
        __logError("Cannot write ngpon_gearbox_tx_ctl rc=%d", rc);
    }

    udelay(10);

    /*
    * Re-enable Gearbox Tx thus syncing the FIFO
    */
    tx_ctl.cfngpongboxtxen = 1;

    rc = ag_drv_ngpon_gearbox_tx_ctl_set(&tx_ctl);
    if (rc != BDMF_ERR_OK)
    {
        __logError("Cannot write ngpon_gearbox_tx_ctl rc=%d", rc);
    }

    return (int) rc;
}
EXPORT_SYMBOL(ngpon_wan_post_init);

void wantop_resync(int cdr_relock __attribute__((unused)), 
                   int tx_fifo_reset __attribute__((unused)), 
                   int delay_in_msec __attribute__((unused)))
{
    
}
EXPORT_SYMBOL(wantop_resync);
#endif

void wan_top_tod_ts48_get(uint16_t *ts48_msb, uint32_t *ts48_lsb)
{
    tod_config_0 config_0 = {};

    /* Arm the update */
    ag_drv_tod_config_0_get(&config_0);
    config_0.cfg_ts48_read = 1;
    ag_drv_tod_config_0_set(&config_0);

    /* Read timestamp */
    ag_drv_tod_msb_get(ts48_msb);
    ag_drv_tod_lsb_get(ts48_lsb);
    /* Clear */
    config_0.cfg_ts48_read = 0;
    ag_drv_tod_config_0_set(&config_0);
}
EXPORT_SYMBOL(wan_top_tod_ts48_get);

void pon_wan_top_reset_gearbox_tx(void)
{
#if defined(CONFIG_BCM_NGPON_SUPPORT) || defined(CONFIG_BCM_NGPON_SUPPORT_MODULE)
    ngpon_wan_post_init(0);
#endif
}
EXPORT_SYMBOL(pon_wan_top_reset_gearbox_tx);

/* Should be called before optical module TX power is enabled / MAC is set to transmit */
static void _wan_top_transmitter_control(enum transmitter_control mode, int trx_lbe_polarity, int trx_tx_sd_polarity)
{
    uint32_t force_lbe_control_reg, lbe_invert_bit;
    /* bit0 is force, bit1 selects the value to set when force is set.  if bit0 == 0, lbe is controlled by MAC and bit1 is d/c */
    const uint32_t lbe_control[][2] = {
        [laser_off]   [TRX_ACTIVE_LOW] = 0b11, [laser_off]   [TRX_ACTIVE_HIGH] = 0b01,
        [mac_control] [TRX_ACTIVE_LOW] = 0b00, [mac_control] [TRX_ACTIVE_HIGH] = 0b00,
        [laser_on]    [TRX_ACTIVE_LOW] = 0b01, [laser_on]    [TRX_ACTIVE_HIGH] = 0b11, };

    if (is_gpon_ngpon_mode(wan_serdes_type_get()))
        lbe_invert_bit = _get_gpon_lbe_invert_bit_val(trx_lbe_polarity, trx_tx_sd_polarity);
    else
        lbe_invert_bit = _get_epon_ae_lbe_invert_bit_val(trx_lbe_polarity, trx_tx_sd_polarity);

    wan_top_set_lbe_invert(lbe_invert_bit);

    /* Set FORCE_LBE or MAC control */
    RU_REG_READ(0, FORCE_LBE_CONTROL, CONTROL, force_lbe_control_reg);
    force_lbe_control_reg &= ~0x3;
    force_lbe_control_reg |= lbe_control[mode][trx_lbe_polarity];
    RU_REG_WRITE(0, FORCE_LBE_CONTROL, CONTROL, force_lbe_control_reg);
}

#if defined(CONFIG_BCM_NGPON_SUPPORT) || defined(CONFIG_BCM_NGPON_SUPPORT_MODULE)
void ngpon_wan_top_reset_gearbox_rx(void)
{
    bdmf_error_t            rc;
    ngpon_gearbox_rx_ctl_0  rx_ctl_0;

    rc = ag_drv_ngpon_gearbox_rx_ctl_0_get (&rx_ctl_0);
    if (rc != BDMF_ERR_OK)
    {
        __logError("Cannot read ngpon_gearbox_rx_ctl_0 rc=%d", rc);
        return;
    }

    rx_ctl_0.cfngpongboxrstn = 0;

    rc = ag_drv_ngpon_gearbox_rx_ctl_0_set (&rx_ctl_0);
    if (rc != BDMF_ERR_OK)
    {
        __logError("Cannot write ngpon_gearbox_rx_ctl_0 rc=%d  (1)", rc);
        return;
    }

    udelay(250);   /* Wait ~ 2 frames */

    rx_ctl_0.cfngpongboxrstn = 1;

    rc = ag_drv_ngpon_gearbox_rx_ctl_0_set (&rx_ctl_0);
    if (rc != BDMF_ERR_OK)
    {
        __logError("Cannot write ngpon_gearbox_rx_ctl_0 rc=%d  (2)", rc);
        return;
    }
}
EXPORT_SYMBOL(ngpon_wan_top_reset_gearbox_rx);
#endif

void wan_serdes_ae_set_looptiming(int enable)
{
    if (enable)
        writePONSerdesReg(0x0800, TLB_TX_tx_pi_loop_timing_config, 0x0001, 0x0001);
    else
        writePONSerdesReg(0x0800, TLB_TX_tx_pi_loop_timing_config, 0x0000, 0x0001);
}

EXPORT_SYMBOL(wan_serdes_ae_set_looptiming);

/*ASIC recommand to check if peer is ppm in -100ppm to 100ppm. In the range is PON, out of range is ETH*/
int wan_serdes_ae_get_remote_is_ae(void)
{
    uint16_t tx_pi_value;
    uint16_t temp = 0;
    int pll_value = 0;
    int ppm_value = 0;
    
    tx_pi_value = readPONSerdesReg(0x0800, TX_PI_LBE_tx_pi_status_2);
    if (((0x1 << 14) & tx_pi_value ) != 0)
    {
        temp = (0x3 << 14) | tx_pi_value;
        temp--;
        temp = ~ temp;
        pll_value = -1 * temp;
    }
    else
    {
        pll_value = tx_pi_value;
    }

    ppm_value = (pll_value * 100)/839;

    if ((ppm_value > -100) && (ppm_value < 100))
        return TRUE;
    else
        return FALSE;
        
}

EXPORT_SYMBOL(wan_serdes_ae_get_remote_is_ae);


void pon_serdes_fixup_on_enable(void)
{
    /* dummy */
}
EXPORT_SYMBOL(pon_serdes_fixup_on_enable);

void pon_serdes_fixup_on_disable(void)
{
    /* dummy */
}
EXPORT_SYMBOL(pon_serdes_fixup_on_disable);

#if defined (CONFIG_BCM96858) || defined(CONFIG_BCM96856)
void wan_serdes_10g_epon_sgb_clk_enable(int enable)
{
    RU_FIELD_WRITE(0, TEN_G_GEARBOX, GEARBOX, CFG_SGB_PON_10G_EPON_CLK_EN, enable);
}
EXPORT_SYMBOL(wan_serdes_10g_epon_sgb_clk_enable);
#endif

static void scan_str_property(struct device_node *np, const char *pr, const char *fmt, void *var)
{
    const struct property *prop;

    /* if property is found and parsed and is a null-terminated string... */
    if ((prop = of_find_property(np, pr, NULL)) && prop->value && (strnlen(prop->value, prop->length) < prop->length))
        sscanf((char *)prop->value, fmt, var);
}

static int wantop_control(TRX_SIG_ACTIVE_POLARITY trx_lbe_polarity, TRX_SIG_ACTIVE_POLARITY trx_tx_sd_polarity, int mode)
{
    update_wan_pmd_tx_disable(mode == laser_off ? 1 : 0);

    if (wan_serdes_type == SERDES_WAN_TYPE_NONE)
        return -1;

    _wan_top_transmitter_control(mode, trx_lbe_polarity, trx_tx_sd_polarity);

    return 0;
}

/* read properties into globals: bus, g_serdes_data, dts_tx_amp, dts_tx_fir_a,
   and allocate/map virtual range to physical range */
static int pondrv_read_properties(void)
{
    struct device_node *np;
    int ret = 1, i;
    char fir_prop_name[] = "tx-fir-X";
    const int fir_index = sizeof(fir_prop_name) - 2;

    if (ru_remap_properties("brcm,pon-drv", TOP_SCRATCH_ADDRS[0], WAN_TOP_BLOCKS))
        goto Exit;

    np = of_find_compatible_node(NULL, NULL, "brcm,pon-drv");
    if (!np)
    {
        __logError("pondrv: Failed to find Device tree configuration\n");
        goto Exit;
    }
    ret = 0;

    g_serdes_data.rx_polarity_invert = of_property_read_bool(np, "rx-polarity-invert");
    g_serdes_data.tx_polarity_invert = of_property_read_bool(np, "tx-polarity-invert");
    scan_str_property(np, "tx-amp", "%hd", &dts_tx_amp);
    for (i = 0; i <= 4; i++)
    {
        fir_prop_name[fir_index] = '0' + i;
        scan_str_property(np, fir_prop_name, "%hd", &dts_tx_fir_a[i]);
    }

#if defined(CONFIG_BCM_BCA_LEGACY_LED_API)
    bca_legacy_led_request_sw_led(np, "pon-led", kLedGpon,  kLedOK);
    bca_legacy_led_request_sw_led(np, "alarm-led", kLedGpon, kLedFail);
#endif

    bus = trxbus_dt_bus_get(np);
    if (bus >= 0)
    {
        __logInfo("pondrv: trx bus is %d", bus);
        trxbus_register_serdes(bus, wantop_control);
    }
    else
        update_wan_pmd_tx_disable(0);

Exit:
    if (np)
        of_node_put(np);

    return ret;
}

static int pondrv_init(void)
{
    if (pmc_wan_interface_power_control(WAN_INTF_MAIN, 1))
        return -1;

    __logLevelSet(BCM_LOG_LEVEL_INFO);

    serdes_proc_init();
    pondrv_read_properties();

    bcmFun_reg(BCM_FUN_ID_WAN_SERDES_CONFIG, __wan_serdes_config);
    bcmFun_reg(BCM_FUN_ID_WAN_SERDES_BUS_GET, bcmfun_bus_get);
    return 0;
}

static void __exit pondrv_exit(void)
{
    pon_serdes_lof_fixup_decfg();
    bcmFun_dereg(BCM_FUN_ID_WAN_SERDES_BUS_GET);
    bcmFun_dereg(BCM_FUN_ID_WAN_SERDES_CONFIG);
    trxbus_register_serdes(bus, NULL);
    serdes_proc_uninit();
    /* 
    ** Skip power down WAN_INTF_MAIN for now. Because if there is a SGMII PHY connected 
    ** with xPON/AE port, the MDIO bus to this SGMII PHY will become inaccessible after 
    ** WAN_INTF_MAIN power down, and will run into the following error continuously.
    ** "MDIO Error on PHY 0x6: busy=0 fail=1 retry=8"
    */
    //pmc_wan_interface_power_control(WAN_INTF_MAIN, 0);
    ru_unmap_properties("brcm,pon-drv");
}

module_init(pondrv_init);
module_exit(pondrv_exit);
MODULE_LICENSE("Proprietary");

