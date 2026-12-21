/*
  <:copyright-BRCM:2021:proprietary:standard
  
     Copyright (c) 2021 Broadcom 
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

#include <linux/module.h>
#include <linux/delay.h> /* for udelay */
#include <linux/preempt.h> /* for in_atomic() */
#include <linux/kmod.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/string.h>
#include <linux/serdes_vi_comm.h>
#include "bcm_bca_legacy_led_api.h"
#include "wan_drv.h"
#include "pon_drv.h"
#include "pon_drv_synce.h"
#include "opticaldet.h" /* for TRX_SIG_ACTIVE_POLARITY defines */
#include "trxbus.h"
#include "pon_drv_eyescope.h"
#include "pon_drv_serdes_util.h"
#include <board.h>

#if defined(CONFIG_BRCM_SMC_BOOT)
#include <pmc_wan.h>
#endif

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#ifdef LOAD_MERLIN_UCODE
#include "phy_drv.h"
phy_dev_t *phy_dev;
#endif
#endif

static void pondrv_release_properties(void);
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
static void pon_apply_device_tree_tx_fir_values(const int16_t tx_fir[5]);
#endif

extern void stop_sd_timer(void);
extern void start_sd_timer(void);
#if defined(CONFIG_BCM968850)
static int load_astro_firmware_from_kernel(serdes_wan_type_t wan_type, int rx_data_polarity_invert);
static int run_post_astro_serdes_job(serdes_wan_type_t wan_type);
static int tx_fir_hw_read(int16_t taps[TX_FIR_ARR_LEN]);
static int tx_fir_hw_write(const int16_t taps[TX_FIR_ARR_LEN]);
#endif

static volatile int initialized = 0;

static inline int pondrv_is_initialized(void)
{
    return initialized;
}

static inline int pondrv_check_initialized(const char *func, const char *action)
{
    if (unlikely(!initialized))
    {
        printk(KERN_WARNING "pondrv: %s: blocked %s (pondrv uninitialized/power off)\n",
               func, action ? action : "operation");
        return 0;
    }
    return 1;
}

#define PONDRV_CHECK_INITIALIZED(action) pondrv_check_initialized(__FUNCTION__, (action))
#define PONDRV_IS_INITIALIZED()          pondrv_is_initialized()

/* Legacy string-based wrappers for backward compatibility with synce_holdover */
int netlink_invoke_serdes_job_with_output(const char *msg, uint32_t *results, uint64_t job_timeout_ns)
{
    struct serdes_vi_msg req = {0};
    struct serdes_vi_msg resp;
    const char *space;
    int ret, i;

    if (!PONDRV_CHECK_INITIALIZED(msg ? msg : "job"))
        return -ENODEV;

    if (!msg)
    {
        __logError("Invalid NULL message");
        return -EINVAL;
    }

    /* Find first space to separate job name from args */
    space = strchr(msg, ' ');
    if (space)
    {
        int len = space - msg;
        if (len >= SERDES_JOB_NAME_LEN)
            len = SERDES_JOB_NAME_LEN - 1;
        memcpy(req.job_name, msg, len);
        req.job_name[len] = '\0';

        /* Parse up to 8 integer arguments */
        sscanf(space + 1, "%u %u %u %u %u %u %u %u",
               &req.args[0], &req.args[1],
               &req.args[2], &req.args[3],
               &req.args[4], &req.args[5],
               &req.args[6], &req.args[7]);
    } else {
        /* No args, just job name */
        strscpy(req.job_name, msg, SERDES_JOB_NAME_LEN);
    }

    ret = serdes_vi_call_sync(&req, &resp);

    /* Copy results back if requested */
    if (ret == 0 && results)
    {
        for (i = 0; i < SERDES_MAX_RET_VALS; i++)
            results[i] = (uint32_t)resp.ret_vals[i];
    }

    return ret;
}

int netlink_invoke_serdes_job(const char *msg)
{
    return netlink_invoke_serdes_job_with_output(msg, NULL, 0);
}

void *virt_address = NULL;
#if defined(CONFIG_BCM968850)
static void *virt_address_wan10 = NULL;
static void *virt_address_wan50 = NULL;
static void *virt_address_aether = NULL;
static unsigned long phys_address_wan10 = 0;
#endif
static uint32_t prbs_enabled = 0;
DEFINE_MUTEX(config_lock);

/* WAN_TOP registers*/
#define FORCE_LBE_OFFSET                                                0x0009c
#define FORCE_LBE_BITS_POSITION                                         0
#define WAN_TOP_TOD_CONFIG_0_CFG_TS48_MAC_SELECT_BITS_POSITION          0
#define WAN_TOP_TOD_CONFIG_0_CFG_TS48_CFG_TS48_ENABLE_BIT_POSITION      3
#define WAN_TOP_TOD_CONFIG_0_CFG_TS48_CFG_TS48_READ_BIT_POSITION        14
#if defined(CONFIG_BCM968850)
#define WAN_TOP_TOD_CONFIG_0_OFFSET                                     0x0406c
#define WAN_TOP_TOD_MSB                                                 0x04074
#define WAN_TOP_TOD_LSB                                                 0x04078

#define WAN50_TOP_TOD_CONFIG_0_OFFSET                                   0x0003c
#define WAN50_TOP_TOD_MSB                                               0x00040
#define WAN50_TOP_TOD_LSB                                               0x00044
#else
#define WAN_TOP_TOD_CONFIG_0_OFFSET                                     0x0006c
#define WAN_TOP_TOD_MSB                                                 0x00074
#define WAN_TOP_TOD_LSB                                                 0x00078
#endif /* #if defined(CONFIG_BCM968850) */

#define HSP_MAC_SELECT                                                  6

#ifdef CONFIG_BCM_TIME_SYNC_8KHZ

#if defined(CONFIG_BCM968850)
#define WAN50_TOP_WAN_TOP_CLOCKING_OFFSET                               0x0034
#define WAN50_TOP_WAN_TOP_CLOCKING_CFG_NTR_GPIO_PULSE_BYPASS_POSITION   3
#define WAN50_TOP_WAN_TOP_CLOCKING_CFG_NTR_SRC_POSITION                 0
#define WAN_MISC_TOD_0_OFFSET                                           0x40E0
#else
#define WAN_MISC_TOD_0_OFFSET                                           0x00E0
#endif /* #if !defined(CONFIG_BCM968850) */

#define WAN_MISC_TOD_0_CFG_NTR_GPIO_PULSE_BYPASS_POSITION               7
#define WAN_MISC_TOD_0_CFG_NTR_SRC_POSITION                             8

#endif /* #ifdef CONFIG_BCM_TIME_SYNC_8KHZ */

/* AETHER_TOP_REG_AETHER_LBE_CNTRL (Aether LBE Control Register)
 * Physical address: 40'h82000080 = AETHER_TOP base 0x82000000 + offset 0x80
 * Mapped via aether_top DTS node; offset is relative to that node's base.
 */
#define AETHER_TOP_LBE_CNTRL_OFFSET                                 0x00080
#define AETHER_TOP_LBE_CNTRL_LBE_FF_RD_CNT_OFFSET_BITS_POSITION    17
#define AETHER_TOP_LBE_CNTRL_LBE_FF_RD_PTR_OFFSET_BITS_POSITION    14
#define AETHER_TOP_LBE_CNTRL_LBE_5B_EN_BIT_POSITION                13
#define AETHER_TOP_LBE_CNTRL_LBE_SELECT_5B_PATH_BIT_POSITION       12
#define AETHER_TOP_LBE_CNTRL_LBE_OEB_BIT_POSITION                  11
#define AETHER_TOP_LBE_CNTRL_LBE_DELAY_SELECT_WCLK40_PATH_BIT_POSITION 10
#define AETHER_TOP_LBE_CNTRL_LBE_BYPASS_BIT_POSITION               9
#define AETHER_TOP_LBE_CNTRL_LBE_OVRD_EN_BIT_POSITION              8
#define AETHER_TOP_LBE_CNTRL_LBE_OVRD_VAL_BIT_POSITION             7
#define AETHER_TOP_LBE_CNTRL_LBE_POL_INV_BIT_POSITION              6
#define AETHER_TOP_LBE_CNTRL_LBE_DELAY_SELECT_BITS_POSITION        0


#define SGBM8_TOP_SGBM8_TOP_JTF_EN          0xc330
#define SGBM8_TOP_SGBM8_TOP_JTF_DLF_INT_EN  0xc344

typedef struct wan_info_s
{
    char *name;
    uint16_t pon_type;
    uint16_t pon_mode;
    uint8_t  cfg_ts48_mac_select; /* from RDB */
    uint8_t  gearbox_type;
} wan_info_t;

static struct serdes_data
{
    int rx_polarity_invert;
    int tx_polarity_invert;
    int rx_data_polarity_invert;
    int bus;
} g_serdes_data;
static int16_t dts_tx_fir_a[TX_FIR_ARR_LEN] = { [0 ... TX_FIR_ARR_LEN - 1] = UNDEF_TX_FIR, };
static int16_t tx_fir[TX_FIR_ARR_LEN] = { [0 ... TX_FIR_ARR_LEN - 1] = UNDEF_TX_FIR, };
#if defined(CONFIG_BCM968850)
static struct serdes_data g_serdes_data_wan10, g_serdes_data_wan50;
static int16_t dts_tx_fir_wan10[TX_FIR_ARR_LEN] = { [0 ... TX_FIR_ARR_LEN - 1] = UNDEF_TX_FIR, };
static int16_t dts_tx_fir_wan50[TX_FIR_ARR_LEN] = { [0 ... TX_FIR_ARR_LEN - 1] = UNDEF_TX_FIR, };
#endif

static int active_serdes = 0, serdes = -1;

serdes_wan_type_t wan_serdes_type = SERDES_WAN_TYPE_NONE;
int pon_serdes_lof_fixup_cfg(int enable);
void pon_serdes_lof_fixup_decfg(void);
#if defined (CONFIG_BCM96813)
extern int32_t mdio_write_c45_register(uint32_t addr, uint32_t dev, uint16_t reg, uint16_t val);
#endif

int wantop_bus_get(void)
{
    return g_serdes_data.bus;
}
EXPORT_SYMBOL(wantop_bus_get);

static int bcmfun_bus_get(void *ptr)
{
    return wantop_bus_get();
}

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#ifdef LOAD_MERLIN_UCODE
/* Exported helper function for MDIO operations */
phy_dev_t *get_pon_phy_dev(void)
{
    return phy_dev;
}
#endif
#endif

static const wan_info_t wan_info[] =
{
    [SERDES_WAN_TYPE_NONE]                  = {.name="NONE", .pon_type=ONU_INVALID_VI, .pon_mode=ONU_INVALID_VI},
    [SERDES_WAN_TYPE_GPON]                  = {.name="GPON", .pon_type=ONU_ITUT_INIT, .pon_mode=ITUT_GPON, .cfg_ts48_mac_select=2, .gearbox_type=GEARBOX_GPON},
    [SERDES_WAN_TYPE_EPON_1G]               = {.name="EPON_1G", .pon_type=ONU_IEEE_INIT, .pon_mode=IEEE_EPON_1_1, .cfg_ts48_mac_select=0, .gearbox_type=GEARBOX_EPON_AH},
    [SERDES_WAN_TYPE_EPON_2G]               = {.name="EPON_2G", .pon_type=ONU_IEEE_INIT, .pon_mode=IEEE_EPON_2_1, .cfg_ts48_mac_select=0, .gearbox_type=GEARBOX_EPON_AH},
    [SERDES_WAN_TYPE_AE]                    = {.name="AE", .pon_type=ONU_IEEE_INIT, .pon_mode=IEEE_MPCS_1G, .cfg_ts48_mac_select=4},
    [SERDES_WAN_TYPE_AE_2_5G]               = {.name="AE_2_5G", .pon_type=ONU_IEEE_INIT, .pon_mode=IEEE_MPCS_2_5G, .cfg_ts48_mac_select=4},
    [SERDES_WAN_TYPE_AE_2_5G_R]             = {.name="AE_2_5G_R", .pon_type=ONU_INVALID_VI, .pon_mode=ONU_INVALID_VI},
    [SERDES_WAN_TYPE_AE_5G]                 = {.name="AE_5G", .pon_type=ONU_IEEE_INIT, .pon_mode=IEEE_MPCS_5G, .cfg_ts48_mac_select=4},
    [SERDES_WAN_TYPE_AE_10G]                = {.name="AE_10G", .pon_type=ONU_IEEE_INIT, .pon_mode=IEEE_MPCS_10G, .cfg_ts48_mac_select=4},
    [SERDES_WAN_TYPE_EPON_10G_SYM]          = {.name="EPON_10G_SYM", .pon_type=ONU_IEEE_INIT, .pon_mode=IEEE_EPON_10_10, .cfg_ts48_mac_select=1, .gearbox_type=GEARBOX_EPON_AV},
    [SERDES_WAN_TYPE_EPON_10G_ASYM]         = {.name="EPON_10G_ASYM", .pon_type=ONU_IEEE_INIT, .pon_mode=IEEE_EPON_10_1, .cfg_ts48_mac_select=1, .gearbox_type=GEARBOX_EPON_AV},
    [SERDES_WAN_TYPE_EPON_25G_SYM]          = {.name="EPON_25G_SYM", .pon_type=ONU_IEEE_INIT, .pon_mode=IEEE_EPON_25_25, .cfg_ts48_mac_select=1},
    [SERDES_WAN_TYPE_EPON_25G_ASYM]         = {.name="EPON_25G_ASYM", .pon_type=ONU_IEEE_INIT, .pon_mode=IEEE_EPON_25_10, .cfg_ts48_mac_select=1},
    [SERDES_WAN_TYPE_XGPON_10G_2_5G]        = {.name="XGPON_10G_2_5G", .pon_type=ONU_ITUT_INIT, .pon_mode=ITUT_XGPON, .cfg_ts48_mac_select=3},
    [SERDES_WAN_TYPE_NGPON_10G_10G]         = {.name="NGPON_10G_10G", .pon_type=ONU_ITUT_INIT, .pon_mode=ITUT_XGS, .cfg_ts48_mac_select=3, .gearbox_type=GEARBOX_XGS_XGPON1},
    [SERDES_WAN_TYPE_NGPON_10G_10G_8B10B]   = {.name="NGPON_10G_10G_8B10B", .pon_type=ONU_INVALID_VI, .pon_mode=ONU_INVALID_VI, .gearbox_type=GEARBOX_XGS_XGPON1},
    [SERDES_WAN_TYPE_NGPON_10G_2_5G_8B10B]  = {.name="NGPON_10G_2_5G_8B10B", .pon_type=ONU_INVALID_VI, .pon_mode=ONU_INVALID_VI, .gearbox_type=GEARBOX_XGS_XGPON1},
    [SERDES_WAN_TYPE_NGPON_10G_2_5G]        = {.name="NGPON_10G_2_5G", .pon_type=ONU_ITUT_INIT, .pon_mode=ITUT_XGPON, .cfg_ts48_mac_select=3, .gearbox_type=GEARBOX_XGS_XGPON1},
    [SERDES_WAN_TYPE_HSP_50G_12_5G]         = {.name="HSP_50G_12_5G", .pon_type=ONU_ITUT_INIT, .pon_mode=ITUT_HSP, .cfg_ts48_mac_select=0},
    [SERDES_WAN_TYPE_HSP_50G_25G]           = {.name="HSP_50G_25G", .pon_type=ONU_ITUT_INIT, .pon_mode=ITUT_HSP, .cfg_ts48_mac_select=HSP_MAC_SELECT},
    [SERDES_WAN_TYPE_HSP_50G_50G]           = {.name="HSP_50G_50G", .pon_type=ONU_ITUT_INIT, .pon_mode=ITUT_HSP, .cfg_ts48_mac_select=0},
    [SERDES_WAN_TYPE_MSA_25GS]              = {.name="MSA_25GS", .pon_type=ONU_ITUT_INIT, .pon_mode=ITUT_HSP, .cfg_ts48_mac_select=0}
};

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#include "pmc_merlin.h"
#endif

static int wan_main_power_set(int enable)
{
    int ret = 0;
    static int last_enable = 0;


    if (last_enable != enable)
    {
#if defined(CONFIG_BRCM_SMC_BOOT)
#if defined(CONFIG_BCM968850)
        ret = pmc_wan_interface_power_control(WAN_INTF_AE, enable);
#endif
        ret = pmc_wan_interface_power_control(WAN_INTF_MAIN, enable);
        __logInfo("wan_main_power_set: WAN_INTF_MAIN(%d) enable=%d ret=%d\n",
            WAN_INTF_MAIN, enable, ret);
#endif
        last_enable = enable;
    }

    return ret;
}

static int is_gpon_ngpon_mode(serdes_wan_type_t wan_type)
{
    return !(wan_type == SERDES_WAN_TYPE_EPON_1G ||
             wan_type == SERDES_WAN_TYPE_AE ||
             wan_type == SERDES_WAN_TYPE_AE_2_5G ||
             wan_type == SERDES_WAN_TYPE_EPON_2G ||
             wan_type == SERDES_WAN_TYPE_EPON_10G_ASYM ||
             wan_type == SERDES_WAN_TYPE_EPON_10G_SYM ||
             wan_type == SERDES_WAN_TYPE_EPON_25G_ASYM ||
             wan_type == SERDES_WAN_TYPE_EPON_25G_SYM ||
             wan_type == SERDES_WAN_TYPE_AE_5G ||
             wan_type == SERDES_WAN_TYPE_AE_10G );
}
/**
 * @brief Configure the WAN TOP TOD register
 * @param wan_type: The WAN type
 */
static void wan_top_tod_cfg(serdes_wan_type_t wan_type)
{
    volatile uint32_t reg = 0, wan_top_tod_reg =
#if !defined(CONFIG_BCM968850)
    WAN_TOP_TOD_CONFIG_0_OFFSET;
#else
    (wan_serdes_uses_wan50())?  WAN50_TOP_TOD_CONFIG_0_OFFSET : WAN_TOP_TOD_CONFIG_0_OFFSET;
#endif /* CONFIG_BCM968850 */
    READ_32(wan_top_tod_reg, reg);
    CLR_BITS(reg, WAN_TOP_TOD_CONFIG_0_CFG_TS48_MAC_SELECT_BITS_POSITION, 3);
    OR_BITS(reg, WAN_TOP_TOD_CONFIG_0_CFG_TS48_MAC_SELECT_BITS_POSITION, 3, wan_info[wan_type].cfg_ts48_mac_select);
    OR_BIT(reg, WAN_TOP_TOD_CONFIG_0_CFG_TS48_CFG_TS48_ENABLE_BIT_POSITION, 1);
    WRITE_32(wan_top_tod_reg, reg);
    CLR_BIT(reg, WAN_TOP_TOD_CONFIG_0_CFG_TS48_CFG_TS48_ENABLE_BIT_POSITION);
    WRITE_32(wan_top_tod_reg, reg);

#ifdef CONFIG_BCM_TIME_SYNC_8KHZ
    {
        uint32_t clk_cfg_offset, clk_cfg_ntr_src_pos, clk_cfg_ntr_gpio_pulse_bypass_pos;
#if defined(CONFIG_BCM968850)
        if (wan_serdes_uses_wan50())
        {
            clk_cfg_offset                    = WAN50_TOP_WAN_TOP_CLOCKING_OFFSET;
            clk_cfg_ntr_src_pos               = WAN50_TOP_WAN_TOP_CLOCKING_CFG_NTR_SRC_POSITION;
            clk_cfg_ntr_gpio_pulse_bypass_pos = WAN50_TOP_WAN_TOP_CLOCKING_CFG_NTR_GPIO_PULSE_BYPASS_POSITION;
        }
        else        
#endif /* #if defined(CONFIG_BCM968850) */
        {
            clk_cfg_offset                    = WAN_MISC_TOD_0_OFFSET;
            clk_cfg_ntr_src_pos               = WAN_MISC_TOD_0_CFG_NTR_SRC_POSITION;
            clk_cfg_ntr_gpio_pulse_bypass_pos = WAN_MISC_TOD_0_CFG_NTR_GPIO_PULSE_BYPASS_POSITION;
        }
        READ_32(clk_cfg_offset, reg);
        OR_BITS(reg, clk_cfg_ntr_src_pos, 3, 1);
        OR_BIT(reg, clk_cfg_ntr_gpio_pulse_bypass_pos, 1);
        WRITE_32(clk_cfg_offset, reg);
    }
#endif /* #ifdef CONFIG_BCM_TIME_SYNC_8KHZ */
}

void serdes_eye_graph_display(void)
{
    /* The serdes eye_graph showing Rx-Eye will require new implementation.
       Second priority as we will have new tool for Eye monitoring.
       Need to be discussed separately. */
    __logError("serdes_eye_graph_display not implemented yet for this serdes\n");
}

static uint8_t _get_gpon_lbe_invert_bit_val(int trx_lbe_polarity, int trx_tx_sd_polarity)
{
    __logInfo("trx_lbe_polarity = %d and trx_tx_sd_polarity = %d\n", trx_lbe_polarity, trx_tx_sd_polarity);
    return trx_lbe_polarity ^ trx_tx_sd_polarity;
}

static uint8_t _get_epon_ae_lbe_invert_bit_val(int trx_lbe_polarity, int trx_tx_sd_polarity)
{
    return 0;
}

#if !defined(CONFIG_BCM968850)
static void d6s_data_rx_tx_pol_lbe_invert(uint8_t lbe_invert_bit)
{
#ifdef FAST_LBEINVERT_HANDLING
    onu_rx_tx_pol_inv(0, g_serdes_data.rx_polarity_invert, g_serdes_data.tx_polarity_invert, lbe_invert_bit);
#else
    struct serdes_vi_msg msg = {0};

    if (!PONDRV_CHECK_INITIALIZED("VI 'onu_rx_tx_pol_inv.job'"))
        return;

    snprintf(msg.job_name, sizeof(msg.job_name), "onu_rx_tx_pol_inv.job");
    msg.args[0] = g_serdes_data.rx_polarity_invert;
    msg.args[1] = g_serdes_data.tx_polarity_invert;
    msg.args[2] = lbe_invert_bit;

    /* Fire-and-forget: Called from tasklet/ISR (atomic context) where blocking is illegal. */
    serdes_vi_call_async(&msg);
#endif
}
#endif

void mark_prbs_generator_enabled(uint32_t enabled)
{
    prbs_enabled = enabled;
}

void onu_cdr_relock__sgb_gbox_rx_fifo_ptr_wr_rd(int sleep_flag)
{
    uint16_t pointer_val = 8;
    uint16_t pon_type;
    uint16_t pon_mode;

    if (prbs_enabled || !PONDRV_CHECK_INITIALIZED("VI 'on_sync_loss.job'"))
        return;

    pon_type = get_serdes_vi_pon_type();
    pon_mode = get_serdes_vi_pon_mode();


#ifdef FAST_RESYNC_HANDLING
    onu_cdr_relock(0, 0);
    mdelay(5);
    onu_sgb_gbox_rx_fifo_ptr_wr_rd(0, pon_type, pon_mode, 1, pointer_val);
#else
    {
        struct serdes_vi_msg msg = {0};

        __logDebug("Reset SerDes CDR, Load RX-FIFO pointers  --> onu_cdr_relock.vi, onu_sgb_gbox_rx_fifo_ptr_wr_rd.vi");
        snprintf(msg.job_name, sizeof(msg.job_name), "on_sync_loss.job");
        msg.args[0] = pon_type;
        msg.args[1] = pon_mode;
        msg.args[2] = pointer_val;
        msg.args[3] = sleep_flag;
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
        msg.args[4] = get_serdes_vi_gearbox_type();
#endif
        serdes_vi_call_async(&msg);
    }
#endif
}

void onu_sgb_gbox_tx_fifo_ptr_wr_rd__tx_looptime_reset(int sleep_flag)
{
    uint16_t pointer_val = 8;
    uint16_t pon_type;
    uint16_t pon_mode;

    if (!PONDRV_CHECK_INITIALIZED("VI 'on_sync_detect.job'"))
        return;

    pon_type = get_serdes_vi_pon_type();
    pon_mode = get_serdes_vi_pon_mode();

#ifdef FAST_RESYNC_HANDLING
    onu_sgb_gbox_tx_fifo_ptr_wr_rd(0, pon_type, pon_mode, 1, pointer_val);
    mdelay(1);
#else
    struct serdes_vi_msg msg = {0};
    struct serdes_vi_msg resp;

    __logInfo("Load TX-FIFO pointers, TX Loop Timing Reset  -->  onu_sgb_gbox_tx_fifo_ptr_wr_rd.vi, onu_tx_looptime_reset.vi");
    if (ONU_IEEE_INIT == pon_type &&
        (IEEE_EPON_10_1 == pon_mode || IEEE_EPON_2_1 == pon_mode || IEEE_EPON_1_1 == pon_mode || IEEE_AE_2_5G == pon_mode || IEEE_AE_1G == pon_mode ||
         IEEE_MPCS_2_5G == pon_mode || IEEE_MPCS_1G == pon_mode))
            pointer_val = 4;

    snprintf(msg.job_name, sizeof(msg.job_name), "on_sync_detect.job");
    msg.args[0] = pon_type;
    msg.args[1] = pon_mode;
    msg.args[2] = pointer_val;
    msg.args[3] = sleep_flag;
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
    msg.args[4] = get_serdes_vi_gearbox_type();
    msg.args[5] = active_serdes;
#endif
    /* Context-aware: sync in process context (for sequencing), async in atomic context (tasklet/ISR) */
    if (in_atomic()) {
        serdes_vi_call_async(&msg);
    } else {
        serdes_vi_call_sync(&msg, &resp);
    }
#endif
}

static int on_sync_loss(void *ptr)
{
    if (!PONDRV_CHECK_INITIALIZED("sync loss event"))
        return 0;
    onu_cdr_relock__sgb_gbox_rx_fifo_ptr_wr_rd(1);
    return 0;
}

static int on_sync_detect_mpcs(void *ptr)
{
    struct serdes_vi_msg msg = {0};
    struct serdes_vi_msg resp;
    uint16_t pointer_val = 8;
    uint16_t pon_type;
    uint16_t pon_mode;

    if (!PONDRV_CHECK_INITIALIZED("sync detect event"))
        return 0;

    pon_type = get_serdes_vi_pon_type();
    pon_mode = get_serdes_vi_pon_mode();

    if (ONU_IEEE_INIT == pon_type &&
        (IEEE_MPCS_2_5G == pon_mode || IEEE_MPCS_1G == pon_mode))
            pointer_val = 4;

    __logInfo("onu_sgb_gbox_tx_fifo_ptr_wr_rd.vi");
    snprintf(msg.job_name, sizeof(msg.job_name), "on_sync_detect_mpcs.job");
    msg.args[0] = pon_type;
    msg.args[1] = pon_mode;
    msg.args[2] = pointer_val;

    serdes_vi_call_sync(&msg, &resp);
    return 0;
}

static int is_serdes_vi_pon_type_mpcs(void)
{
    return wan_info[wan_serdes_type].cfg_ts48_mac_select == 4;
}

#if defined(CONFIG_BCM968850)
static int wan_type_uses_wan50(serdes_wan_type_t wan_type);
#endif

int wan_serdes_config(serdes_wan_type_t wan_type)
{
    int rc = 0;
    mutex_lock(&config_lock);

    if (wan_type == wan_serdes_type)
    {
#if defined(CONFIG_BCM968850) 
        __logInfo("Already initalized for wan_type(%s), configure WAN TOP TOD register and exit.\n", wan_info[wan_type].name);
        wan_top_tod_cfg(wan_type);
#else
        __logInfo("Already initalized for wan_type(%s), do nothing.\n", wan_info[wan_type].name);
#endif /* ! CONFIG_BCM968850 */
        goto exit;
    }
    if (!pondrv_is_initialized())
    {
        __logError("pondrv.%s: not initalized yet. this shouldn't happen\n", __FUNCTION__);
        rc = -1;
        goto exit;
    }
    if (wan_type == SERDES_WAN_TYPE_NONE)
    {
        goto exit;
    }
    if ((wan_type >= sizeof(wan_info)/sizeof(wan_info_t)) || (wan_type == SERDES_WAN_TYPE_NONE) ||
        ((wan_info[wan_type].pon_type != ONU_ITUT_INIT) && (wan_info[wan_type].pon_type != ONU_IEEE_INIT)))
    {
        __logError("wan_type=%d is invalid.", wan_type);
        rc = -1;
        /* Set wan_type to NONE to avoid further errors */
        wan_type = SERDES_WAN_TYPE_NONE;
        goto exit;
    }
    __logInfo("Wan type: %s", wan_info[wan_type].name);

#if defined(CONFIG_BCM968850)
    {
        int use_wan50 = wan_type_uses_wan50(wan_type);
        void *target_block = use_wan50 ? virt_address_wan50 : virt_address_wan10;

        __logInfo("wan_serdes_config: wan_type=%d (%s), use_wan50=%d, "
                  "virt_address_wan10=%p, virt_address_wan50=%p, target_block=%p, "
                  "current virt_address=%p\n",
                  wan_type, wan_info[wan_type].name, use_wan50,
                  virt_address_wan10, virt_address_wan50, target_block, virt_address);

        if (target_block == NULL)
        {
            __logError("wan_serdes_config: target block mapping is NULL! "
                       "wan_type=%d (%s), use_wan50=%d, "
                       "virt_address_wan10=%p, virt_address_wan50=%p. "
                       "Check device tree pon-drv node has wan10/wan50 children with valid 'reg' property, "
                       "and that of_iomap succeeded during pondrv_init.\n",
                       wan_type, wan_info[wan_type].name, use_wan50,
                       virt_address_wan10, virt_address_wan50);
            rc = -1;
            goto exit;
        }
        if (target_block != virt_address)
        {
            virt_address = target_block;
            __logInfo("wan_serdes_config: switched to %s block (0x%p)\n",
                      use_wan50 ? "WAN50" : "WAN10", virt_address);
        }
        g_serdes_data = use_wan50 ? g_serdes_data_wan50 : g_serdes_data_wan10;
        memcpy(dts_tx_fir_a, use_wan50 ? dts_tx_fir_wan50 : dts_tx_fir_wan10, sizeof(dts_tx_fir_a));

        {
            int sfp_bus = use_wan50 ? g_serdes_data_wan50.bus : g_serdes_data_wan10.bus;
            if (sfp_bus >= 0)
                trxbus_wan_type_set(sfp_bus, use_wan50);
        }
    }
#else
    {
        struct serdes_vi_msg msg = {0};
        struct serdes_vi_msg resp;
        snprintf(msg.job_name, sizeof(msg.job_name), "init_sgb_reset.job");
        if (serdes_vi_call_sync(&msg, &resp))
        {
            rc = -1;
            goto exit;
        }
    }
#endif

#if defined (CONFIG_BCM96888) || defined (CONFIG_BCM96813)
    /* MDIO Reset - workaround for 6888 and 6813
       Reset SGB lane */
    if (mdio_write_c45_register(0x18, 0, 0xffe, 0x11))
    {
        rc = -1;
        goto exit;
    }

    /* Deassert Reset each SGB lane */
    if (mdio_write_c45_register(0x18, 0, 0xffe, 0x10))
    {
        rc = -1;
        goto exit;
    }

    /* Enable MDIO each SGB lane */
    if (mdio_write_c45_register(0x18, 0, 0xffe, 0x0))
    {
        rc = -1;
        goto exit;
    }
#endif

#if defined(CONFIG_BCM968850) && defined(CONFIG_BRCM_SMC_BOOT)
    {
        int pwr_main  = pmc_wan_interface_get_power_state(WAN_INTF_MAIN);
        int pwr_hsp   = pmc_wan_interface_get_power_state(WAN_INTF_HSP);
        int pwr_xgpon = pmc_wan_interface_get_power_state(WAN_INTF_XGPON);
        int pwr_xxv   = pmc_wan_interface_get_power_state(WAN_INTF_XXV);
        int pwr_epon10 = pmc_wan_interface_get_power_state(WAN_INTF_10GEPON);

        __logInfo("wan_serdes_config: Power states before init: "
                  "MAIN=%d, GPON=%d, XGPON=%d, HSP=%d, XXV=%d, EPON10=%d n",
                  pwr_main, 800, pwr_xgpon, pwr_hsp, pwr_xxv, pwr_epon10);

        if (!pwr_main)
            __logError("wan_serdes_config: WAN_INTF_MAIN is NOT powered!\n");
    }
#endif

    /* Log device tree tx-fir values before processing */
    __logInfo("%s: Device tree tx-fir values: [%d, %d, %d, %d, %d] (UNDEF_TX_FIR=0x%x)\n", __FUNCTION__,
        dts_tx_fir_a[0] == UNDEF_TX_FIR ? -1 : dts_tx_fir_a[0],
        dts_tx_fir_a[1] == UNDEF_TX_FIR ? -1 : dts_tx_fir_a[1], 
        dts_tx_fir_a[2] == UNDEF_TX_FIR ? -1 : dts_tx_fir_a[2],
        dts_tx_fir_a[3] == UNDEF_TX_FIR ? -1 : dts_tx_fir_a[3],
        dts_tx_fir_a[4] == UNDEF_TX_FIR ? -1 : dts_tx_fir_a[4],
        UNDEF_TX_FIR);

    get_tx_fir(dts_tx_fir_a, tx_fir);

    /* Log final tx-fir values after processing (including defaults and scratchpad override) */
    __logInfo("%s: Final tx-fir values: tx_fir_cm1=%d, tx_fir_c0=%d, tx_fir_cp1=%d, tx_fir_cp2=%d, tx_fir_cp3=%d\n", __FUNCTION__,
        tx_fir[0], tx_fir[1], tx_fir[2], tx_fir[3], tx_fir[4]);

    wan_serdes_type = wan_type;

    {
        struct serdes_vi_msg msg = {0};
        struct serdes_vi_msg resp;
        const char *pon_type_str = wan_info[wan_type].pon_type == ONU_ITUT_INIT ? "itut" : "ieee";
        char serdes_str[8] = "";

        /* Build dynamic job name: onu_<itut|ieee>_init_a[<serdes>].job */
#if defined(CONFIG_BCM968850)
        if (wan_serdes_type == SERDES_WAN_TYPE_HSP_50G_25G)
            snprintf(serdes_str, sizeof(serdes_str), "%d", 25);
        else if (wan_serdes_type == SERDES_WAN_TYPE_HSP_50G_50G)
            snprintf(serdes_str, sizeof(serdes_str), "%d", 50);
        else if (wan_serdes_type == SERDES_WAN_TYPE_NGPON_10G_10G)
            snprintf(serdes_str, sizeof(serdes_str), "%d", 10);
        else if (wan_serdes_type == SERDES_WAN_TYPE_MSA_25GS)
            snprintf(serdes_str, sizeof(serdes_str), "%dmsa", 25);
        else if (wan_serdes_type == SERDES_WAN_TYPE_EPON_25G_SYM)
            snprintf(serdes_str, sizeof(serdes_str), "%s", "2525");
        else if (wan_serdes_type == SERDES_WAN_TYPE_EPON_25G_ASYM)
            snprintf(serdes_str, sizeof(serdes_str), "%s", "2510");
        else if (wan_serdes_type == SERDES_WAN_TYPE_EPON_10G_SYM)
            snprintf(serdes_str, sizeof(serdes_str), "%s", "1010");
        else if (wan_serdes_type == SERDES_WAN_TYPE_EPON_10G_ASYM)
            snprintf(serdes_str, sizeof(serdes_str), "%s", "1001");
#else
        if (serdes != -1)
            snprintf(serdes_str, sizeof(serdes_str), "%d", serdes);
#endif
        snprintf(msg.job_name, sizeof(msg.job_name), "onu_%s_init_a%s.job", pon_type_str, serdes_str);

        msg.args[0] = wan_info[wan_type].pon_mode;
        msg.args[1] = tx_fir[0];
        msg.args[2] = tx_fir[1];
        msg.args[3] = tx_fir[2];
        msg.args[4] = tx_fir[3];
        msg.args[5] = tx_fir[4];

        if (serdes_vi_call_sync(&msg, &resp))
        {
            rc = -1;
            goto exit;
        }
    }

#ifdef PLL_PPM_ADJ
    if ((wan_serdes_type == SERDES_WAN_TYPE_NGPON_10G_10G) || (wan_serdes_type == SERDES_WAN_TYPE_EPON_10G_SYM))
        pll_ppm_init();
#endif
    {
        struct serdes_vi_msg msg = {0};
        struct serdes_vi_msg resp;
        const char *pon_type_str = wan_info[wan_type].pon_type == ONU_ITUT_INIT ? "itut" : "ieee";

        /* Build dynamic job name: onu_<itut|ieee>_init_b.job */
        snprintf(msg.job_name, sizeof(msg.job_name), "onu_%s_init_b.job", pon_type_str);

        msg.args[0] = wan_info[wan_type].pon_mode;
        msg.args[1] = tx_fir[0];
        msg.args[2] = tx_fir[1];
        msg.args[3] = tx_fir[2];
        msg.args[4] = tx_fir[3];
        msg.args[5] = tx_fir[4];

        if (serdes_vi_call_sync(&msg, &resp))
        {
            rc = -1;
            goto exit;
        }
    }

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
    pon_apply_device_tree_tx_fir_values(tx_fir);
#endif

#if !defined(CONFIG_BCM968850)
    /* TODO: re-enable once WAN TOP TOD power domain issue is resolved */
    wan_top_tod_cfg(wan_type);
#endif
    pon_serdes_lof_fixup_cfg(!is_serdes_vi_pon_type_mpcs());

#if defined(CONFIG_BCM968850)
    if (wan_type_uses_wan50(wan_type))
    {
        rc = load_astro_firmware_from_kernel(wan_type, g_serdes_data.rx_data_polarity_invert);
        if (rc == 0)
        {
            rc = run_post_astro_serdes_job(wan_type);
            msleep(1000);
            rc = run_post_astro_serdes_job(wan_type);
        }
    }
    else if (wan_type == SERDES_WAN_TYPE_NGPON_10G_10G)
    {
        rc = load_astro_firmware_from_kernel(wan_type, g_serdes_data.rx_data_polarity_invert);   /* runs onu_itut_post_init_xgs.job */
        if (rc == 0)
        {
            rc = run_post_astro_serdes_job(wan_type);
            msleep(1000);
            rc = run_post_astro_serdes_job(wan_type);
        }
    }
    else if (wan_type == SERDES_WAN_TYPE_EPON_10G_SYM ||
             wan_type == SERDES_WAN_TYPE_EPON_10G_ASYM ||
             wan_type == SERDES_WAN_TYPE_EPON_25G_SYM ||
             wan_type == SERDES_WAN_TYPE_EPON_25G_ASYM)
    {
        rc = load_astro_firmware_from_kernel(wan_type, g_serdes_data.rx_data_polarity_invert);
        if (rc == 0)
        {
            rc = run_post_astro_serdes_job(wan_type);
            msleep(1000);
            rc = run_post_astro_serdes_job(wan_type);
        }
    }

    /* Overlay DT/NVRAM tx-fir taps on top of the values the init/post-init jobs programmed */
    if (rc == 0)
    {
        int i, any_set = 0;

        for (i = 0; i < TX_FIR_ARR_LEN; i++)
            if (tx_fir[i] != UNDEF_TX_FIR)
                any_set = 1;

        if (any_set)
        {
            int16_t taps[TX_FIR_ARR_LEN];

            rc = tx_fir_hw_read(taps);
            for (i = 0; rc == 0 && i < TX_FIR_ARR_LEN; i++)
                if (tx_fir[i] != UNDEF_TX_FIR)
                    taps[i] = tx_fir[i];
            if (rc == 0)
                rc = tx_fir_hw_write(taps);
            if (rc != 0)
                __logError("%s: failed to apply tx-fir taps\n", __FUNCTION__);
        }
    }
#endif

exit:
    if (rc != 0)
    {
        __logError("Init failed! Wan type: %s\n", wan_info[wan_type].name);
        wan_serdes_type = SERDES_WAN_TYPE_NONE;
    }
    else if (wan_serdes_type != wan_type)
    {
        wan_serdes_type = wan_type;
    }
#if defined (CONFIG_BCM_PON)
    else
    {
        char msg[NETLINK_MSG_MAX_LEN];

        snprintf(msg, NETLINK_MSG_MAX_LEN, "wan_type=%d", wan_type);
        eyescope_nl_send_message(msg);
    }
#endif
#if defined(CONFIG_BCM968850) 
    if (wan_type_uses_wan50(wan_type))
    {
        uint32_t wan50_top_wan_top_pbi_reset = 0x310;
        uint32_t cfgwan50_rx_wan_pfb_if_rx_cfg_mac_type = 2;
        uint32_t configwan50_tx_wan_pfb_if_tx_config_mac_type = 2;
        uint32_t cfgwan50_wan_pfb_if_tx_mac_cfg_mactype = 1 << 1;

        WRITE_32(0x14, wan50_top_wan_top_pbi_reset);
        WRITE_32(0xD0400, cfgwan50_rx_wan_pfb_if_rx_cfg_mac_type);
        WRITE_32(0xD0000, configwan50_tx_wan_pfb_if_tx_config_mac_type);
        WRITE_32(0xD0800, cfgwan50_wan_pfb_if_tx_mac_cfg_mactype);
    }
    else
    {
        uint32_t cfgwan10_rx_wan_pfb_if_rx_cfg_mac_type = 0;
        uint32_t configwan10_tx_wan_pfb_if_tx_config_mac_type = 0;
        uint32_t cfgwan10_wan_pfb_if_tx_mac_cfg_mactype = 0;
        uint32_t wan10_cfg = 0x18003; /* Reset PFB and select WAN10 ts48.
					 Overrides the value that is set in gearbox....vi script */

        if ((wan_serdes_type == SERDES_WAN_TYPE_EPON_10G_SYM) || (wan_serdes_type == SERDES_WAN_TYPE_EPON_10G_ASYM))
        {
            cfgwan10_rx_wan_pfb_if_rx_cfg_mac_type = 1;
            configwan10_tx_wan_pfb_if_tx_config_mac_type = 1 ;
            cfgwan10_wan_pfb_if_tx_mac_cfg_mactype = 1;
        }

        WRITE_32(0x4120, wan10_cfg);
        WRITE_32(0xD0400, cfgwan10_rx_wan_pfb_if_rx_cfg_mac_type);
        WRITE_32(0xD0000, configwan10_tx_wan_pfb_if_tx_config_mac_type);
        WRITE_32(0xD0800, cfgwan10_wan_pfb_if_tx_mac_cfg_mactype);
    }
#endif

    mutex_unlock(&config_lock);

    return rc;
}
EXPORT_SYMBOL(wan_serdes_config);

#if defined(CONFIG_BCM968850)
/* WAN PFB TX-MAC per-TCONT flush. Register WAN_PFB_IF_TX_MAC.cfg.FLUSH sits at
 * the same offset in both the wan10 and wan50 blocks */
#define WAN_PFB_IF_TX_MAC_CFG_FLUSH_OFFSET  0xD0810

void pon_wan_pfb_tx_flush_set(uint8_t tcont, int enable)
{
    uint32_t reg;
    int use_wan50 = wan_serdes_uses_wan50();
    void *base = use_wan50 ? virt_address_wan50 : virt_address_wan10;

    if (!base)
    {
        __logError("%s: %s not mapped\n", __FUNCTION__, use_wan50 ? "virt_address_wan50" : "virt_address_wan10");
        return;
    }

    reg = ((uint32_t)(tcont & 0x3F)) | (enable ? (1u << 6) : 0u);
    *(volatile uint32_t *)((uint8_t *)base + WAN_PFB_IF_TX_MAC_CFG_FLUSH_OFFSET) = reg;
}
EXPORT_SYMBOL(pon_wan_pfb_tx_flush_set);
#endif /* CONFIG_BCM968850 */

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
/**
 * pon_apply_device_tree_tx_fir_values - Apply tx_fir values from device tree to hardware
 * @tx_fir: Array of 5 tx_fir values to apply
 *
 * This function applies device tree tx_fir values to the hardware using the same
 * logic as the proc interface. It logs the application process for debugging.
 */
static void pon_apply_device_tree_tx_fir_values(const int16_t tx_fir[5])
{
    int fir_idx;
    
    __logInfo("%s: Applying device tree tx_fir values to hardware\n", __FUNCTION__);
    
    /* Apply each tx_fir parameter that was retrieved from device tree */
    for (fir_idx = 0; fir_idx < 4; fir_idx++)
    {
        if (tx_fir[fir_idx] != UNDEF_TX_FIR) 
        {
            __logInfo("%s: Setting tx_fir[%d] = %d\n", __FUNCTION__, fir_idx, tx_fir[fir_idx]);
            
            /* Use the same function as the proc interface to set tx_fir values */
            if (set_tx_fir_by_type(fir_idx, tx_fir[fir_idx]) != 0)
            {
                __logError("%s: Failed to set tx_fir[%d] = %d\n", __FUNCTION__, fir_idx, tx_fir[fir_idx]);
            }
            else
            {
                __logInfo("%s: Successfully applied tx_fir[%d] = %d to hardware\n", __FUNCTION__, fir_idx, tx_fir[fir_idx]);
            }
        }
        else
        {
            __logInfo("%s: tx_fir[%d] is undefined (0x%x), using default\n", __FUNCTION__, fir_idx, UNDEF_TX_FIR);
        }
    }
    
    __logInfo("%s: Completed applying device tree tx_fir values\n", __FUNCTION__);
}
#endif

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

#if defined(CONFIG_BCM968850)
long pon_drv_get_wan10_virt_delta(void)
{
    if (!virt_address_wan10)
        return 0;

    return (long)virt_address_wan10 - (long)phys_address_wan10;
}
EXPORT_SYMBOL(pon_drv_get_wan10_virt_delta);
#endif

static inline serdes_wan_type_t _wan_serdes_type_get(void)
{
    return wan_serdes_type;
}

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

uint16_t get_serdes_vi_pon_type(void)
{
    return wan_info[wan_serdes_type].pon_type;
}

uint16_t get_serdes_vi_pon_mode(void)
{
    return wan_info[wan_serdes_type].pon_mode;
}

uint8_t get_serdes_vi_gearbox_type(void)
{
    return wan_info[wan_serdes_type].gearbox_type;
}

void wan_prbs_status(int *valid, uint32_t *errors)
{
    /* new implementation via vi_scripts + SW processing for error rate */
    __logError("wan_prbs_status is not supported! Please use /proc/serdes_wan/d6s_prbs.");
}
EXPORT_SYMBOL(wan_prbs_status);

void wan_prbs_gen(uint32_t enable, int enable_host_tracking, int mode, serdes_wan_type_t wan_type, int *valid)
{
    /* TBD - complete the new implementation via vi_scripts !!! */
    __logError("wan_prbs_gen is not supported! Please use /proc/serdes_wan/d6s_prbs.");
}
EXPORT_SYMBOL(wan_prbs_gen);

#if defined(CONFIG_BCM_NGPON_SUPPORT) || defined(CONFIG_BCM_NGPON_SUPPORT_MODULE)
int ngpon_wan_post_init (uint32_t sync_frame_length)
{
    /* empty stub */
    return 0;
}
EXPORT_SYMBOL(ngpon_wan_post_init);
#endif
/**
 * @brief Get the TS48 value from the WAN TOP TOD register
 * @param ts48_msb: The MSB of the TS48 value
 * @param ts48_lsb: The LSB of the TS48 value
 */
void wan_top_tod_ts48_get(uint16_t *ts48_msb, uint32_t *ts48_lsb)
{
    volatile uint32_t wan_top_tod_reg, wan_top_tod_msb_reg, wan_top_tod_lsb_reg, config_reg = 0, data_reg = 0;
#if !defined(CONFIG_BCM968850)
    wan_top_tod_reg = WAN_TOP_TOD_CONFIG_0_OFFSET;
    wan_top_tod_msb_reg = WAN_TOP_TOD_MSB;
    wan_top_tod_lsb_reg = WAN_TOP_TOD_LSB;
#else
    wan_top_tod_reg = (wan_serdes_uses_wan50())? WAN50_TOP_TOD_CONFIG_0_OFFSET : WAN_TOP_TOD_CONFIG_0_OFFSET;
    wan_top_tod_msb_reg = (wan_serdes_uses_wan50())? WAN50_TOP_TOD_MSB : WAN_TOP_TOD_MSB;
    wan_top_tod_lsb_reg = (wan_serdes_uses_wan50())? WAN50_TOP_TOD_LSB : WAN_TOP_TOD_LSB;
#endif /* CONFIG_BCM968850 */
    READ_32(wan_top_tod_reg, config_reg);
    OR_BIT(config_reg, WAN_TOP_TOD_CONFIG_0_CFG_TS48_CFG_TS48_READ_BIT_POSITION, 1);
    WRITE_32(wan_top_tod_reg, config_reg);

    READ_32(wan_top_tod_msb_reg, data_reg);
    *ts48_msb = data_reg & 0xFFFF;

    READ_32(wan_top_tod_lsb_reg, data_reg);
    *ts48_lsb = data_reg;

    CLR_BIT(config_reg, WAN_TOP_TOD_CONFIG_0_CFG_TS48_CFG_TS48_READ_BIT_POSITION);
    WRITE_32(wan_top_tod_reg, config_reg);
}
EXPORT_SYMBOL(wan_top_tod_ts48_get);



void wantop_resync(int cdr_relock, int tx_fifo_reset, int delay_in_msec)
{
    stop_sd_timer();
    if (cdr_relock)
    {
        mdelay(1);  /*
                    * long delay _before_ CDR relock has been added
                    * according to mixed signals team recommendation -
                    * CDR should try to relock long time after DS Sync
                    * interrupt is received
                    */
        onu_cdr_relock__sgb_gbox_rx_fifo_ptr_wr_rd(0);
        __logDebug("\nCDR relock done\n");
        udelay(delay_in_msec);
    }
    if (tx_fifo_reset)
    {
        onu_sgb_gbox_tx_fifo_ptr_wr_rd__tx_looptime_reset(0);
        __logDebug("\nTxFIFO reset done\n");
        udelay(delay_in_msec);
    }
    start_sd_timer();
}
EXPORT_SYMBOL(wantop_resync);

void pon_wan_top_reset_gearbox_tx(void)
{
}
EXPORT_SYMBOL(pon_wan_top_reset_gearbox_tx);

#if defined(CONFIG_BCM968850)
static void aether_lbe_cfg(int enforce, int on_off)
{
    volatile uint32_t *reg_ptr;
    uint32_t reg;

    if (!virt_address_aether)
    {
        __logError("%s: virt_address_aether not mapped\n", __FUNCTION__);
        return;
    }
    reg_ptr = (volatile uint32_t *)(virt_address_aether + AETHER_TOP_LBE_CNTRL_OFFSET);
    reg = *reg_ptr;

    if (enforce)
        OR_BIT(reg, AETHER_TOP_LBE_CNTRL_LBE_OVRD_EN_BIT_POSITION, 1);
    else
        CLR_BIT(reg, AETHER_TOP_LBE_CNTRL_LBE_OVRD_EN_BIT_POSITION);
    if (on_off)
        OR_BIT(reg, AETHER_TOP_LBE_CNTRL_LBE_OVRD_VAL_BIT_POSITION, 1);
    else
        CLR_BIT(reg, AETHER_TOP_LBE_CNTRL_LBE_OVRD_VAL_BIT_POSITION);
    *reg_ptr = reg;
}
#endif

/* Should be called before optical module TX power is enabled / MAC is set to transmit */
static void _wan_top_transmitter_control(enum transmitter_control mode, int trx_lbe_polarity, int trx_tx_sd_polarity)
{
#if !defined(CONFIG_BCM968850)
    uint32_t force_lbe_control_reg, lbe_invert_bit;
#else
    uint32_t lbe_invert_bit = 0;
#endif
    /* bit0 is force, bit1 selects the value to set when force is set.  if bit0 == 0, lbe is controlled by MAC and bit1 is d/c */
#if !defined(CONFIG_BCM968850)
    const uint32_t lbe_control[][2] = {
        [laser_off]   [TRX_ACTIVE_LOW] = 0b1111, [laser_off]   [TRX_ACTIVE_HIGH] = 0b1101,
        [mac_control] [TRX_ACTIVE_LOW] = 0b0000, [mac_control] [TRX_ACTIVE_HIGH] = 0b0000,
        [laser_on]    [TRX_ACTIVE_LOW] = 0b1101, [laser_on]    [TRX_ACTIVE_HIGH] = 0b1111, };
#endif
    if (prbs_enabled)
        mode = laser_on;

    if (is_gpon_ngpon_mode(_wan_serdes_type_get()))
        lbe_invert_bit = _get_gpon_lbe_invert_bit_val(trx_lbe_polarity, trx_tx_sd_polarity);
    else
        lbe_invert_bit = _get_epon_ae_lbe_invert_bit_val(trx_lbe_polarity, trx_tx_sd_polarity);

#if !defined(CONFIG_BCM968850)
    d6s_data_rx_tx_pol_lbe_invert(lbe_invert_bit);

    /* Set FORCE_LBE or MAC control */
    READ_32(FORCE_LBE_OFFSET, force_lbe_control_reg);
    CLR_BITS(force_lbe_control_reg, FORCE_LBE_BITS_POSITION, 4);
    OR_BITS(force_lbe_control_reg, FORCE_LBE_BITS_POSITION, 4, lbe_control[mode][trx_lbe_polarity]);
    WRITE_32(FORCE_LBE_OFFSET, force_lbe_control_reg);
    __logDebug("mode %d lbe polarity %d force_lbe_reg %x\n", mode, trx_lbe_polarity, force_lbe_control_reg);
#else
    /* Same three modes as the FORCE_LBE table above: force the override to the laser-on level
     * (== the LBE active polarity) for laser_on, to the opposite level for laser_off, and
     * release the override to the MAC for mac_control. laser_off used to fall through here
     * doing nothing, which silently made the eye-safety laser-off (trxbus_mac_link_lost) and
     * the re-protect quiesce no-ops on this SoC family. */
    if (mode == laser_on)
        aether_lbe_cfg(1, trx_lbe_polarity);
    else if (mode == laser_off)
        aether_lbe_cfg(1, !trx_lbe_polarity);
    else /* mac_control */
        aether_lbe_cfg(0, 0);
#endif
}

#if defined(CONFIG_BCM_NGPON_SUPPORT) || defined(CONFIG_BCM_NGPON_SUPPORT_MODULE)
void ngpon_wan_top_reset_gearbox_rx(void)
{
    /* TBD - new implementation via vi_scripts */
}
EXPORT_SYMBOL(ngpon_wan_top_reset_gearbox_rx);
#endif

static void scan_property(struct device_node *np, const char *pr, int16_t *var)
{
    const struct property *prop;
    int parsed_items;
    int16_t temp_val;

    /* Find the property in the device tree */
    prop = of_find_property(np, pr, NULL);
    if (!prop) {
        __logDebug("%s: Property '%s' not found in device tree\n", __FUNCTION__, pr);
        return;
    }

    /* Validate property has a value */
    if (!prop->value) {
        __logError("%s: Property '%s' has no value\n", __FUNCTION__, pr);
        return;
    }

    /* Validate property is null-terminated string */
    if (strnlen(prop->value, prop->length) >= prop->length) {
        __logError("%s: Property '%s' is not null-terminated (length=%d)\n", __FUNCTION__, pr, prop->length);
        return;
    }

    /* Parse the string value */
    parsed_items = sscanf((char *)prop->value, "%hd", &temp_val);
    if (parsed_items != 1) {
        __logError("%s: Failed to parse property '%s' value '%s' as integer\n", __FUNCTION__, pr, (char *)prop->value);
        return;
    }


    /* Success - update the variable */
    *var = temp_val;
    __logInfo("%s: Successfully parsed property '%s' = %d\n", __FUNCTION__, pr, temp_val);
}

#if defined(CONFIG_BCM968850)
static int wan_type_uses_wan50(serdes_wan_type_t wan_type)
{
    return (wan_type == SERDES_WAN_TYPE_HSP_50G_25G ||
            wan_type == SERDES_WAN_TYPE_HSP_50G_12_5G ||
            wan_type == SERDES_WAN_TYPE_HSP_50G_50G ||
            wan_type == SERDES_WAN_TYPE_EPON_25G_ASYM ||
            wan_type == SERDES_WAN_TYPE_EPON_25G_SYM);
}

int wan_serdes_uses_wan50(void)
{
    return wan_type_uses_wan50(wan_serdes_type);
}

static int trigger_astro_cdr_relock_from_kernel(void)
{
    char *argv[] = { "/usr/sbin/astro_cdr_relock", NULL };
    char *envp[] = { "HOME=/", "PATH=/sbin:/usr/sbin:/bin:/usr/bin",
                     "LD_LIBRARY_PATH=/lib:/usr/lib", NULL };
    int rc;

    rc = call_usermodehelper(argv[0], argv, envp, UMH_WAIT_PROC);
    if (rc)
        __logError("Astro CDR relock failed (rc=%d)\n", rc);

    return rc;
}

static void hsp_sync_loss_work_fn(struct work_struct *work)
{
    struct serdes_vi_msg msg = {0};

    trigger_astro_cdr_relock_from_kernel();
    mdelay(5);
    snprintf(msg.job_name, sizeof(msg.job_name), "hsp_on_sync_loss.job");
    serdes_vi_call_async(&msg);
}

static DECLARE_WORK(hsp_sync_loss_work, hsp_sync_loss_work_fn);

void hsp_on_sync_loss(void)
{
    schedule_work(&hsp_sync_loss_work);
}

void hsp_on_sync_detect(void)
{
    struct serdes_vi_msg msg = {0};

    snprintf(msg.job_name, sizeof(msg.job_name), "hsp_on_sync_detect.job");
    serdes_vi_call_async(&msg);
}

static int load_astro_firmware_from_kernel(serdes_wan_type_t wan_type, int rx_data_polarity_invert)
{
    char wan_type_str[12];
    char rx_data_pol_str[12];
    /* Buffers must outlive call_usermodehelper(); safe only because of UMH_WAIT_PROC. */
    char *argv[] = { "/usr/sbin/astro_fw_load", wan_type_str, rx_data_pol_str, NULL };
    char *envp[] = { "HOME=/", "PATH=/sbin:/usr/sbin:/bin:/usr/bin",
                     "LD_LIBRARY_PATH=/lib:/usr/lib", NULL };
    int rc;

    snprintf(wan_type_str, sizeof(wan_type_str), "%d", (int)wan_type);
    snprintf(rx_data_pol_str, sizeof(rx_data_pol_str), "%d", rx_data_polarity_invert ? 1 : 0);

    __logInfo("Requesting Astro firmware load from userspace (wan_type=%s, rx_data_polarity_invert=%s)\n",
              wan_type_str, rx_data_pol_str);
    rc = call_usermodehelper(argv[0], argv, envp, UMH_WAIT_PROC);
    if (rc)
        __logError("Astro firmware load failed (rc=%d)\n", rc);
    else
        __logInfo("Astro firmware loaded successfully\n");

    return rc;
}

static int run_post_astro_serdes_job(serdes_wan_type_t wan_type)
{
    struct serdes_vi_msg msg = {0};
    struct serdes_vi_msg resp;
    int rc;

    if (wan_info[wan_type].pon_type == ONU_ITUT_INIT) {
        if (wan_type == SERDES_WAN_TYPE_NGPON_10G_10G)
            snprintf(msg.job_name, sizeof(msg.job_name), "onu_itut_post_init_xgs.job");
        else
            snprintf(msg.job_name, sizeof(msg.job_name), "onu_itut_post_init.job");
    } else if (wan_info[wan_type].pon_type == ONU_IEEE_INIT) {
        if (wan_type == SERDES_WAN_TYPE_EPON_25G_SYM)
            snprintf(msg.job_name, sizeof(msg.job_name), "onu_ieee_post_init_25g25g.job");
        else if (wan_type == SERDES_WAN_TYPE_EPON_25G_ASYM)
            snprintf(msg.job_name, sizeof(msg.job_name), "onu_ieee_post_init_25g10g.job");
        else if (wan_type == SERDES_WAN_TYPE_EPON_10G_SYM)
            snprintf(msg.job_name, sizeof(msg.job_name), "onu_ieee_post_init_10g10g.job");
        else if (wan_type == SERDES_WAN_TYPE_EPON_10G_ASYM)
            snprintf(msg.job_name, sizeof(msg.job_name), "onu_ieee_post_init_10g1g.job");
        else
            return 0;
    } else {
        return 0;
    }

    rc = serdes_vi_call_sync(&msg, &resp);
    return rc;
}
#endif

static int wantop_control(TRX_SIG_ACTIVE_POLARITY trx_lbe_polarity, TRX_SIG_ACTIVE_POLARITY trx_tx_sd_polarity, int mode)
{
    if (mode == mac_control && wan_serdes_type == SERDES_WAN_TYPE_NONE)
        return -1;

    _wan_top_transmitter_control(mode, trx_lbe_polarity, trx_tx_sd_polarity);

    return 0;
}

static void _pondrv_read_properties(struct serdes_data *sd, struct device_node *np, int16_t *fir_dest)
{
    int i;
    char fir_prop_name[] = "tx-fir-X";
    const int fir_index = sizeof(fir_prop_name) - 2;
    int16_t *fir_out = (fir_dest != NULL) ? fir_dest : dts_tx_fir_a;

    __logInfo("%s: Reading properties from device tree node: %s\n", __FUNCTION__,
        np ? of_node_full_name(np) : "NULL");

    sd->rx_polarity_invert = of_property_read_bool(np, "rx-polarity-invert");
    sd->tx_polarity_invert = of_property_read_bool(np, "tx-polarity-invert");
    sd->rx_data_polarity_invert = of_property_read_bool(np, "rx-data-polarity-invert");

    __logInfo("%s: rx-polarity-invert=%d tx-polarity-invert=%d rx-data-polarity-invert=%d\n",
              __FUNCTION__, sd->rx_polarity_invert, sd->tx_polarity_invert,
              sd->rx_data_polarity_invert);

    __logInfo("%s: Parsing tx-fir properties...\n", __FUNCTION__);
    for (i = 0; i < TX_FIR_ARR_LEN; i++)
    {
        fir_prop_name[fir_index] = '0' + i;
        __logDebug("%s: Parsing property '%s'\n", __FUNCTION__, fir_prop_name);
        scan_property(np, fir_prop_name, &fir_out[i]);
    }

    __logInfo("%s: Completed tx-fir properties parsing\n", __FUNCTION__);

    sd->bus = trxbus_dt_bus_get(np);
    if (sd->bus < 0 && np->parent)
        sd->bus = trxbus_dt_bus_get(np->parent);

    if (sd->bus >= 0)
    {
        __logInfo("pondrv: trx bus is %d", sd->bus);
        trxbus_register_serdes(sd->bus, wantop_control);
    }
}

#if !defined(CONFIG_BCM968850)
static int pondrv_read_properties_common(struct device_node *np)
{
    if (IS_ERR(virt_address = of_iomap(np, 0)))
    {
        __logError("%s: of_iomap failed ret=%ld\n", __FUNCTION__, PTR_ERR(virt_address));
        return -1;
    }

#if defined(CONFIG_BCM_BCA_LEGACY_LED_API)
    bca_legacy_led_request_sw_led(np, "pon-led", kLedGpon,  kLedOK);
    bca_legacy_led_request_sw_led(np, "alarm-led", kLedGpon, kLedFail);
#endif

    return 0;
}
#endif

static int __init pondrv_read_properties(void)
{
    struct device_node *np, *parent;
    int count = 0;
#if defined(CONFIG_BCM968850)
    struct device_node *wan10_np = NULL, *wan50_np = NULL;
#else
    const __be32 *_reg;
    uint32_t reg;
#endif

    parent = of_find_compatible_node(NULL, NULL, "brcm,pon-drv");
    if (!parent)
        goto Error;

    if (!of_device_is_available(parent))
        goto Error;

#if defined(CONFIG_BCM968850)
    __logInfo("%s: Scanning pon-drv child nodes for wan10/wan50 (parent=%s, available=%d)\n",
        __FUNCTION__, of_node_full_name(parent), of_device_is_available(parent));

    for_each_child_of_node(parent, np) {
        __logInfo("%s: Found child node: '%s' full_path='%s'\n",
            __FUNCTION__, np->name, of_node_full_name(np));

        if (of_node_name_eq(np, "wan10"))
        {
            const __be32 *reg_prop;
            int reg_len = 0;

            wan10_np = np;
            reg_prop = of_get_property(np, "reg", &reg_len);
            __logInfo("%s: wan10 node: reg property %s (len=%d)\n",
                __FUNCTION__, reg_prop ? "found" : "MISSING", reg_len);
            if (reg_prop && reg_len >= 16)
            {
                __logInfo("%s: wan10 reg: addr=0x%08x_%08x size=0x%08x_%08x\n",
                    __FUNCTION__, be32_to_cpu(reg_prop[0]), be32_to_cpu(reg_prop[1]),
                    be32_to_cpu(reg_prop[2]), be32_to_cpu(reg_prop[3]));
                phys_address_wan10 = be32_to_cpu(reg_prop[1]);
            }

            virt_address_wan10 = of_iomap(np, 0);
            if (IS_ERR_OR_NULL(virt_address_wan10))
            {
                __logError("%s: of_iomap failed for wan10: virt_address_wan10=%p (IS_ERR=%d)\n",
                    __FUNCTION__, virt_address_wan10,
                    IS_ERR(virt_address_wan10) ? (int)PTR_ERR(virt_address_wan10) : 0);
                virt_address_wan10 = NULL;
                goto Error;
            }
            __logInfo("%s: wan10 mapped OK at %p\n", __FUNCTION__, virt_address_wan10);
            count++;
        }
        else if (of_node_name_eq(np, "wan50"))
        {
            const __be32 *reg_prop;
            int reg_len = 0;

            wan50_np = np;
            reg_prop = of_get_property(np, "reg", &reg_len);
            __logInfo("%s: wan50 node: reg property %s (len=%d)\n",
                __FUNCTION__, reg_prop ? "found" : "MISSING", reg_len);
            if (reg_prop && reg_len >= 16)
                __logInfo("%s: wan50 reg: addr=0x%08x_%08x size=0x%08x_%08x\n",
                    __FUNCTION__, be32_to_cpu(reg_prop[0]), be32_to_cpu(reg_prop[1]),
                    be32_to_cpu(reg_prop[2]), be32_to_cpu(reg_prop[3]));

            virt_address_wan50 = of_iomap(np, 0);
            if (IS_ERR_OR_NULL(virt_address_wan50))
            {
                __logError("%s: of_iomap failed for wan50: virt_address_wan50=%p (IS_ERR=%d)\n",
                    __FUNCTION__, virt_address_wan50,
                    IS_ERR(virt_address_wan50) ? (int)PTR_ERR(virt_address_wan50) : 0);
                virt_address_wan50 = NULL;
                goto Error;
            }
            __logInfo("%s: wan50 mapped OK at %p\n", __FUNCTION__, virt_address_wan50);
            count++;
        }
        else if (of_node_name_eq(np, "aether_top"))
        {
            virt_address_aether = of_iomap(np, 0);
            if (IS_ERR_OR_NULL(virt_address_aether))
            {
                __logError("%s: of_iomap failed for aether_top: virt_address_aether=%p (IS_ERR=%d)\n",
                    __FUNCTION__, virt_address_aether,
                    IS_ERR(virt_address_aether) ? (int)PTR_ERR(virt_address_aether) : 0);
                virt_address_aether = NULL;
                goto Error;
            }
            __logInfo("%s: aether_top mapped OK at %p\n", __FUNCTION__, virt_address_aether);
        }
    }

    __logInfo("%s: Child node scan complete: count=%d, wan10_np=%p, wan50_np=%p\n",
        __FUNCTION__, count, wan10_np, wan50_np);

    if (count != 2)
    {
        __logError("pondrv: Expected 2 child nodes (wan10, wan50) for 68850, found %d\n", count);
        goto Error;
    }

    __logInfo("%s: virt_address_wan10=%p virt_address_wan50=%p (before _pondrv_read_properties)\n",
        __FUNCTION__, virt_address_wan10, virt_address_wan50);

    _pondrv_read_properties(&g_serdes_data_wan10, wan10_np, dts_tx_fir_wan10);
    _pondrv_read_properties(&g_serdes_data_wan50, wan50_np, dts_tx_fir_wan50);

    g_serdes_data = g_serdes_data_wan50;
    memcpy(dts_tx_fir_a, dts_tx_fir_wan50, sizeof(dts_tx_fir_a));
    virt_address = virt_address_wan50;

    __logInfo("%s: Init complete: virt_address=%p (wan50), bus_wan10=%d, bus_wan50=%d\n",
        __FUNCTION__, virt_address, g_serdes_data_wan10.bus, g_serdes_data_wan50.bus);

    active_serdes = serdes;

#if defined(CONFIG_BCM_BCA_LEGACY_LED_API)
    bca_legacy_led_request_sw_led(parent, "pon-led", kLedGpon,  kLedOK);
    bca_legacy_led_request_sw_led(parent, "alarm-led", kLedGpon, kLedFail);
#endif

#else
    if (pondrv_read_properties_common(parent))
        goto Error;

    for_each_child_of_node(parent, np) {
        _reg = of_get_property(np, "reg", NULL);
        if (!_reg)
        {
            printk("Missing 'reg' attribute in DT: %s\n", of_node_full_name(np));
            continue;
        }

        count++;
        reg = be32_to_cpup(_reg);
        if (reg == active_serdes)
        {
            _pondrv_read_properties(&g_serdes_data, np, NULL);
            of_node_put(np);
            break;
        }
    }

    if (!count)
    {
        _pondrv_read_properties(&g_serdes_data, parent, NULL);
    }

#endif

    of_node_put(parent);
    return 0;

Error:
    if (parent)
        of_node_put(parent);
    pondrv_release_properties();
    __logError("pondrv: Failed to load Device tree configuration\n");

    return -1;
}

static void pondrv_release_properties(void)
{
    struct device_node *parent;

    parent = of_find_compatible_node(NULL, NULL, "brcm,pon-drv");
    if (!parent)
        return;

    if (!of_device_is_available(parent))
        goto Exit;

#if defined(CONFIG_BCM968850)
    if (g_serdes_data_wan10.bus >= 0)
        trxbus_register_serdes(g_serdes_data_wan10.bus, NULL);
    if (g_serdes_data_wan50.bus >= 0)
        trxbus_register_serdes(g_serdes_data_wan50.bus, NULL);
#else
    if (g_serdes_data.bus != -1)
        trxbus_register_serdes(g_serdes_data.bus, NULL);
#endif

#if defined(CONFIG_BCM968850)
    if (virt_address_wan10)
    {
        iounmap(virt_address_wan10);
        virt_address_wan10 = NULL;
    }
    if (virt_address_wan50)
    {
        iounmap(virt_address_wan50);
        virt_address_wan50 = NULL;
    }
    if (virt_address_aether)
    {
        iounmap(virt_address_aether);
        virt_address_aether = NULL;
    }
#else
    iounmap(virt_address);
#endif
    virt_address = NULL;
Exit:
    of_node_put(parent);
}
#if defined(CONFIG_BCM968850)
/* Read TX-FIR taps TAP0..TAP5 from hardware via onu_tx_fir_rd.job.
 * Coefficients are 9-bit two's complement (bit 8 is the sign).
 * Caller must hold config_lock, or be inside wan_serdes_config(). */
static int tx_fir_hw_read(int16_t taps[TX_FIR_ARR_LEN])
{
    struct serdes_vi_msg msg = {0};
    struct serdes_vi_msg resp;
    int i;

    snprintf(msg.job_name, sizeof(msg.job_name), "onu_tx_fir_rd.job");
    if (serdes_vi_call_sync(&msg, &resp))
        return -1;

    for (i = 0; i < TX_FIR_ARR_LEN; i++)
    {
        int32_t v = resp.ret_vals[i] & 0x1FF;
        taps[i] = (int16_t)((v & 0x100) ? v - 0x200 : v);
    }
    return 0;
}

/* Write TX-FIR taps TAP0..TAP5 to hardware via onu_tx_fir_manual_cfg.job.
 * No range checks by design. Caller must hold config_lock, or be inside wan_serdes_config(). */
static int tx_fir_hw_write(const int16_t taps[TX_FIR_ARR_LEN])
{
    struct serdes_vi_msg msg = {0};
    struct serdes_vi_msg resp;
    int i;

    snprintf(msg.job_name, sizeof(msg.job_name), "onu_tx_fir_manual_cfg.job");
    for (i = 0; i < TX_FIR_ARR_LEN; i++)
        msg.args[i] = (uint32_t)(int32_t)taps[i];

    return serdes_vi_call_sync(&msg, &resp) ? -1 : 0;
}
#endif

int16_t get_tx_fir_by_type(int tx_fir_type)
{
    if (tx_fir_type < 0 || tx_fir_type > TX_FIR_PAR_NUM - 1)
    {
        __logError("%s: Wrong tx_fir_type %d. Please use [0..%d].\n", __FUNCTION__, tx_fir_type, TX_FIR_PAR_NUM);
        return UNDEF_TX_FIR;
    }
#if defined(CONFIG_BCM968850)
    {
        int16_t taps[TX_FIR_ARR_LEN];
        int16_t val = UNDEF_TX_FIR;

        mutex_lock(&config_lock);
        if ((wan_serdes_type != SERDES_WAN_TYPE_NONE) && (tx_fir_hw_read(taps) == 0))
            val = taps[tx_fir_type];
        mutex_unlock(&config_lock);
        return val;
    }
#else
    return tx_fir[tx_fir_type];
#endif
}

int set_tx_fir_by_type(int tx_fir_type, int16_t value)
{
    int rc = 0;

    if (tx_fir_type < 0 || tx_fir_type > TX_FIR_PAR_NUM - 1)
    {
        __logError("%s: Wrong tx_fir_type %d. Please use [0..%d].\n", __FUNCTION__, tx_fir_type, TX_FIR_PAR_NUM);
        return -1;
    }
    tx_fir[tx_fir_type] = value;
#if defined(CONFIG_BCM968850)
    {
        int16_t taps[TX_FIR_ARR_LEN];

        mutex_lock(&config_lock);
        if (wan_serdes_type == SERDES_WAN_TYPE_NONE)
        {
            __logError("error: cannot set txfir, Serdes is not init%d\n", __LINE__);
            mutex_unlock(&config_lock);
            return 0;
        }
        rc = tx_fir_hw_read(taps);
        if (rc == 0)
        {
            taps[tx_fir_type] = value;
            rc = tx_fir_hw_write(taps);
        }
        mutex_unlock(&config_lock);
    }
#elif defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#ifdef LOAD_MERLIN_UCODE
    merlin_core_txfir_set(active_serdes, tx_fir[0], tx_fir[1], tx_fir[2], tx_fir[3]);
#endif
#else
    {
        struct serdes_vi_msg msg = {0};
        struct serdes_vi_msg resp;
        snprintf(msg.job_name, sizeof(msg.job_name), "onu_tx_fir_cfg.job");
        msg.args[0] = get_serdes_vi_pon_type();
        msg.args[1] = get_serdes_vi_pon_mode();
        msg.args[2] = tx_fir[0];
        msg.args[3] = tx_fir[1];
        msg.args[4] = tx_fir[2];
        msg.args[5] = tx_fir[3];
        msg.args[6] = tx_fir[4];

        mutex_lock(&config_lock);
        if (wan_serdes_type == SERDES_WAN_TYPE_NONE)
        {
            __logError("error: cannot set txfir, Serdes is not init%d\n", __LINE__);
            mutex_unlock(&config_lock);
            return 0;
        }
        rc = serdes_vi_call_sync(&msg, &resp);
        mutex_unlock(&config_lock);
    }
#endif
    return rc;
}

static int __init mux_conf(void)
{
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#define MAX_SERDES 2
    if (serdes > MAX_SERDES || serdes == -1)
    {
        __logError("%s: Invalid serdes %d.\n", __FUNCTION__, serdes);
        return -1;
    }

    printk("%s: active_serdes %d.\n", __FUNCTION__, serdes);
    active_serdes = serdes;
#endif

    return 0;
}

static int __init pondrv_init(void)
{
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
    int ret = 0;
#endif

   __logLevelSet(BCM_LOG_LEVEL_INFO);

    __logInfo("pondrv_init: starting (serdes=%d)\n", serdes);

    if (mux_conf())
        return -1;

    if (wan_main_power_set(1))
        return -1;

    g_serdes_data.bus = -1;
    if (pondrv_read_properties())
    {
        __logError("pondrv_init: pondrv_read_properties FAILED\n");
        return -1;
    }

#if defined(CONFIG_BCM968850)
    __logInfo("pondrv_init: after read_properties: virt_address_wan10=%p, virt_address_wan50=%p, virt_address=%p\n",
        virt_address_wan10, virt_address_wan50, virt_address);
#else
    __logInfo("pondrv_init: after read_properties: virt_address=%p\n", virt_address);
#endif

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#ifdef LOAD_MERLIN_UCODE
    phy_dev = merlin_core_init(active_serdes);
	ret = phy_dev == NULL;
#else
    ret = pmc_merlin_power_up(active_serdes);
#endif
    if (ret < 0)
    {
        __logError("pondrv: Failed to power up serdes %d rc=%d\n", active_serdes, ret);
        return ret;
    }
#endif

    bcmFun_reg(BCM_FUN_ID_WAN_SERDES_CONFIG, __wan_serdes_config);
    bcmFun_reg(BCM_FUN_ID_WAN_SERDES_RESET_TXFIFO, on_sync_detect_mpcs);
    bcmFun_reg(BCM_FUN_ID_WAN_SERDES_SYNC_LOSS, on_sync_loss);
    bcmFun_reg(BCM_FUN_ID_WAN_SERDES_BUS_GET, bcmfun_bus_get);

    eyescope_nl_create();
    serdes_proc_init();
    pon_drv_synce_init();
    serdes_vi_start();
    initialized = 1;
    smp_wmb();

    return 0;
}

void pon_serdes_fixup_on_enable(void)
{
    if (!PONDRV_CHECK_INITIALIZED("fixup enable"))
        return;
    onu_sgb_gbox_tx_fifo_ptr_wr_rd__tx_looptime_reset(1);
    start_sd_timer();
}
EXPORT_SYMBOL(pon_serdes_fixup_on_enable);

void pon_serdes_fixup_on_disable(void)
{
    stop_sd_timer();
}
EXPORT_SYMBOL(pon_serdes_fixup_on_disable);

static void __exit pondrv_exit(void)
{
    int ret = 0;
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
    volatile uint32_t val = 0;
#endif

    printk(KERN_INFO "pondrv: teardown starting: setting initialized=0\n");
    initialized = 0;
    smp_wmb();

    bcmFun_dereg(BCM_FUN_ID_WAN_SERDES_BUS_GET);
    bcmFun_dereg(BCM_FUN_ID_WAN_SERDES_SYNC_LOSS);
    bcmFun_dereg(BCM_FUN_ID_WAN_SERDES_RESET_TXFIFO);
    bcmFun_dereg(BCM_FUN_ID_WAN_SERDES_CONFIG);

    pon_serdes_lof_fixup_decfg();

    ret = serdes_vi_stop();
    if (ret < 0) {
        printk(KERN_ERR "pondrv: serdes_vi_stop failed (%d), aborting WAN SerDes power down to prevent bus fault\n", ret);        
    }

#ifdef PLL_PPM_ADJ
    pll_ppm_uninit();
#endif
    pon_drv_synce_uninit();
    serdes_proc_uninit();
    eyescope_nl_release();

    if (ret == 0) {
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
        /* Disable external loop timing logic in gearbox which breaks Ethernet mode */
        WRITE_32(SGBM8_TOP_SGBM8_TOP_JTF_EN, val);
        WRITE_32(SGBM8_TOP_SGBM8_TOP_JTF_DLF_INT_EN, val);
#ifdef LOAD_MERLIN_UCODE
        merlin_core_uninit(active_serdes);
#else
        pmc_merlin_power_down(active_serdes);
#endif
#endif
        pondrv_release_properties();
        wan_main_power_set(0);
        printk(KERN_INFO "pondrv: teardown complete: wan_main powered off\n");
    } else {
        pondrv_release_properties();
        printk(KERN_WARNING "pondrv: teardown complete: skipped wan_main power down due to drain failure\n");
    }
}

module_init(pondrv_init);
module_exit(pondrv_exit);
module_param(serdes, int, 0644);
MODULE_LICENSE("Proprietary");
