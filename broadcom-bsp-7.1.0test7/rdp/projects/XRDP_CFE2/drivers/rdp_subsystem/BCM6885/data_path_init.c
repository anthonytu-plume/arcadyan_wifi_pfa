/*
* <:copyright-BRCM:2014:proprietary:standard
*
*    Copyright (c) 2014 Broadcom
*    All Rights Reserved
*
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*
*  Except as expressly set forth in the Authorized License,
*
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
*
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
*
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
* :>
*/



#if defined(_CFE_)
#include "lib_types.h"
#include "lib_malloc.h"
#include "lib_printf.h"
#include "lib_string.h"
extern void cfe_usleep(int);
#define xrdp_memset lib_memset
#define xrdp_memcpy lib_memcpy
#define xrdp_alloc(_a) KMALLOC(_a, 32)
#define xrdp_usleep(_a) cfe_usleep(_a)
#define BDMF_TRACE_ERR xprintf
#define bdmf_ioremap(_a, _b) _a
#elif defined(__UBOOT__)
#include "linux/delay.h"
#include "malloc.h"
#include "string.h"
#include "stdio.h"
#define xrdp_memset memset
#define xrdp_memcpy memcpy
#define xrdp_alloc(_a) malloc(_a)
#define xrdp_usleep(_a) udelay(_a)
#ifdef CONFIG_GPL_RDP_GEN
#include "access_logging.h"  /* This will override xrdp_usleep with access logging version */
#endif
#define bdmf_ioremap(_a, _b) ((uintptr_t)(_a))
#ifndef BDMF_TRACE_ERR
#define BDMF_TRACE_ERR printf
#endif
#ifndef BDMF_TRACE_RET_IF_COND
#define BDMF_TRACE_RET_IF_COND(cond, ret, fmt, args...) do { if (cond) { printf("ERROR: " fmt, ##args); return ret; } } while(0)
#endif

#endif

#include "rdd.h"
#include "rdd_defs.h"
#include "rdd_runner_defs_auto.h"
#include "data_path_init.h"
#include "rdd_init.h"
#include "rdp_platform.h"
#include "rdp_drv_sbpm.h"
#include "rdp_common.h"
#include "rdp_drv_dma.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_dis_reor.h"
#include "rdp_drv_bbh_tx.h"
#include "rdp_drv_pfb.h"
#include "xrdp_drv_drivers_common_ag.h"
#include "bdmf_data_types.h"

/* Forward declarations */
static int runner_init(dpi_params_t *dpi_params);
static int data_path_pfb_lan_config(void);

dpi_params_t *p_dpi_cfg;

/* BBH RX channel numbers for BCM6885 */
#define BBH_RX_CHN_NUM_LAN            5

/* use 1 VIQ in uboot for all LANS*/
#define DISP_REOR_VIQ_0_LAN_UNIFIED 0 

/* only dispatcher 0 is used in uboot*/
#define DISP_REOR_BLOCKS_BLOCK_0         	0

#define SBPM_SLEEP_TIME 200

static int data_path_pfb_lan_config(void)
{
    /* 5 * 10 G mode */
    /*
    (LAN 0 10G)
    pfb_id 0
    channel 0
    my_ch_addr = 0;
    ing_ch_addr = 0; - PM50_0
    ing_bb_id = 7;
    if_width = 2;
    */
    drv_pfb_ing_egress_set(PFB_LAN, 0, 0, 7, PFB_WIDTH_256);

    /*
    LAN1 10G
    pfb_id 0
    channel 1
    my_ch_addr = 1;
    ing_ch_addr = 0;
    ing_bb_id = 6; - PM10_0
    if_width = 2;
    */
    drv_pfb_ing_egress_set(PFB_LAN, 1, 0, 6, PFB_WIDTH_256);

    /*
    LAN2 10G
    pfb_id 0
    channel 2
    my_ch_addr = 2;
    ing_ch_addr = 1;
    ing_bb_id = 6;
    if_width = 2;
    */
    drv_pfb_ing_egress_set(PFB_LAN, 2, 1, 6, PFB_WIDTH_256);

    /*
    LAN3 10G
    pfb_id 0
    channel 3
    my_ch_addr = 3;
    ing_ch_addr = 2;
    ing_bb_id = 6;
    if_width = 2;
    */
    drv_pfb_ing_egress_set(PFB_LAN, 3, 2, 6, PFB_WIDTH_256);

    /*
    LAN4 10G
    pfb_id 0
    channel 4
    my_ch_addr = 4;
    ing_ch_addr = 3;
    ing_bb_id = 6; - PM10_0
    if_width = 2;
    */
    drv_pfb_ing_egress_set(PFB_LAN, 4, 3, 6, PFB_WIDTH_256);

    return 0;
}


static int _bbh_rx_init(void)
{
    bdmf_error_t rc;
    int i;
    bbh_rx_gem_mode_gemmode gem_mode_gemmode;
    int num_of_channels_in_this_bbhrx = BBH_RX_CHN_NUM_LAN;
    bbh_rx_config cfg = {};

    /* uboot driver implement only LAN driver*/

    cfg.disp_bb_id = BB_ID_DISPREST0_INGPIPE0_INGRESS0_HALF0_ID;
    cfg.sbpm_bb_id = BB_ID_ISBPM0_INGPIPE0_INGRESS0_HALF0_ID;
    cfg.mac_type = BBH_RX_MAC_TYPE_NNI;
    rc = drv_bbh_rx_init(BBH_RX_LAN, num_of_channels_in_this_bbhrx, &cfg);

    BDMF_TRACE_RET_IF_COND(rc , rc, "Err: whlie configuring bbh_rx %d\n", BBH_RX_LAN);

    /* set gem mode which is actually used in fw as is_emac*/

    /* write 8 Kbyte of 1's*/
    gem_mode_gemmode.debug_gem_mode[0] = 0xFFFFFFFF;
    gem_mode_gemmode.debug_gem_mode[1] = 0xFFFFFFFF;
    gem_mode_gemmode.debug_gem_mode[2] = 0xFFFFFFFF;
    gem_mode_gemmode.debug_gem_mode[3] = 0xFFFFFFFF;
    gem_mode_gemmode.debug_gem_mode[4] = 0xFFFFFFFF;
    gem_mode_gemmode.debug_gem_mode[5] = 0xFFFFFFFF;
    gem_mode_gemmode.debug_gem_mode[6] = 0xFFFFFFFF;
    gem_mode_gemmode.debug_gem_mode[7] = 0xFFFFFFFF;
    for (i = 0; i < 32; i++)
    {
        ag_drv_bbh_rx_gem_mode_gemmode_set(BBH_RX_LAN, i, &gem_mode_gemmode);
    }

    for (i = 0; i < BBH_RX_CHN_NUM_LAN; i++)
    {
        ag_drv_bbh_rx_general_configuration_ingresspid_set(BBH_RX_LAN, i, i);
        drv_bbh_rx_set_viq(BBH_RX_LAN, i, DISP_REOR_VIQ_0_LAN_UNIFIED, EXCLUSIVE_VIQ_INVALID);
    }

    return 0;
}

static int runner_init(dpi_params_t *dpi_params)
{
    bdmf_error_t rc = 0;
    rdd_init_params_t rdd_init_params = {0};
    all_rnr_regs_cfg_gen_cfg cfg_gen_cfg;

    rc = drv_rnr_sram_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: _runner_sram_init\n");

    drv_rnr_load_microcode();
    drv_rnr_dma_cfg();

    rc = ag_drv_all_rnr_regs_cfg_gen_cfg_get(0, &cfg_gen_cfg);

    cfg_gen_cfg.disable_dma_old_flow_control = 1;
    cfg_gen_cfg.chicken_enable_dma_old_mode = 1;

    rc = ag_drv_all_rnr_regs_cfg_gen_cfg_set(0, &cfg_gen_cfg);

    rc = rc ? rc : rdd_data_structures_init(&rdd_init_params);

    return rc;
}

static int rdp_block_enable(void)
{
    bdmf_error_t rc = 0;
    uint16_t init_max_bn;
    bdmf_boolean ram_init_start;
    bdmf_boolean bsy;
    bdmf_boolean rdy;
    int channel_num;
    int poll_count;

    /* make sure sbpm free list is ready*/
    poll_count = 0;
    rc = ag_drv_crdp_ing_sbpm_regs_init_free_list_get(0, &init_max_bn, &ram_init_start, &bsy, &rdy);
    while ((rc == BDMF_ERR_OK) && (rdy == 0))
    {
        poll_count++;
        if (poll_count > 10000) {
            break;
        }
        xrdp_usleep(SBPM_SLEEP_TIME);
        rc = ag_drv_crdp_ing_sbpm_regs_init_free_list_get(0, &init_max_bn, &ram_init_start, &bsy, &rdy);
    }
    xrdp_usleep(SBPM_SLEEP_TIME);

    poll_count = 0;
    rc = ag_drv_crdp_ds_cmn_sbpm_regs_init_free_list_get(0, &init_max_bn, &ram_init_start, &bsy, &rdy);
    while ((rc == BDMF_ERR_OK) && (rdy == 0))
    {
        poll_count++;
        if (poll_count > 10000) {
            break;
        }
        xrdp_usleep(SBPM_SLEEP_TIME);
        rc = ag_drv_crdp_ds_cmn_sbpm_regs_init_free_list_get(0, &init_max_bn, &ram_init_start, &bsy, &rdy);
    }
    xrdp_usleep(SBPM_SLEEP_TIME);

    /* enable bbh rx for all LAN's*/
    for (channel_num = 0; channel_num < BBH_RX_CHN_NUM_LAN; channel_num++)
    {
        /* enable bbh rx port*/
        drv_bbh_rx_channel_enable(BBH_RX_LAN, channel_num, 1);
    }

    {
        qm_enable_ctrl enable_ctrl = {};
        rc = ag_drv_qm_enable_ctrl_get(&enable_ctrl);
        enable_ctrl.fpm_prefetch_enable = 1;
        enable_ctrl.reorder_credit_enable = 1;
        enable_ctrl.dqm_pop_enable = 1;
        enable_ctrl.rmt_fixed_arb_enable = 1;

        rc = ag_drv_qm_enable_ctrl_set(&enable_ctrl);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: ag_drv_qm_enable_ctrl_set.\n");
    }

    rc = ag_drv_crdp_rcg_rnr_regs_rnr_enable_set(0, 1);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: ag_crdp_rcg_rnr_regs_rnr_enable_set. pp rnr index: %d\n", 0);

    return rc;
}

dsptchr_config dsptchr_cfg = {};
static int data_path_dispatcher_reorder_init(void)
{
    dsptchr_cngs_params ingress_congs_init = {
            .frst_lvl = DSPTCHR_CONG_PARAM_INGRESS_NORMAL,
            .scnd_lvl = DSPTCHR_CONG_PARAM_INGRESS_NORMAL,
            .hyst_thrs = DSPTCHR_CONG_PARAM_HYST};
    dsptchr_cngs_params egress_congs_init = {
            .frst_lvl = DSPTCHR_CONG_PARAM_EGRESS_NORMAL,
            .scnd_lvl = DSPTCHR_CONG_PARAM_EGRESS_NORMAL,
            .hyst_thrs = DSPTCHR_CONG_PARAM_HYST};
    int32_t active_viqs[1] = {};

    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_0, &dsptchr_cfg, &ingress_congs_init, &egress_congs_init, BB_ID_BBHRX0_INGPIPE0_INGRESS0_HALF0_ID, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_wakeup_crdt_when_possible, dsptchr_viq_dest_disp, DISP_REOR_VIQ_0_LAN_UNIFIED, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1, DISPATCHER_GROUP_PROCESSING, active_viqs);

    dispatcher_reorder_init(DISP_REOR_BLOCKS_BLOCK_0, active_viqs[0]);

    return 0;
}

static int _data_path_init(dpi_params_t *dpi_params)
{
    bdmf_error_t rc = 0;
    p_dpi_cfg = dpi_params;

    rc = runner_init(dpi_params);
    BDMF_TRACE_RET_IF_COND(rc, rc, "ERR: runner_init failed, rc = %d\n", rc);

    rc = data_path_pfb_lan_config();
    BDMF_TRACE_RET_IF_COND(rc, rc, "ERR: data_path_pfb_lan_config failed, rc = %d\n", rc);

    rc = _bbh_rx_init();
    BDMF_TRACE_RET_IF_COND(rc, rc, "ERR: _bbh_rx_init failed, rc = %d\n", rc);

    rc = drv_bbh_tx_init();
    BDMF_TRACE_RET_IF_COND(rc, rc, "ERR: drv_bbh_tx_init failed, rc = %d\n", rc);

    rc = data_path_dispatcher_reorder_init();
    BDMF_TRACE_RET_IF_COND(rc, rc, "ERR: data_path_dispatcher_reorder_init failed, rc = %d\n", rc);

    rc = drv_sbpm_init();
    BDMF_TRACE_RET_IF_COND(rc, rc, "ERR: drv_sbpm_init failed, rc = %d\n", rc);

    rc = rdp_block_enable();
    BDMF_TRACE_RET_IF_COND(rc, rc, "ERR: rdp_block_enable failed, rc = %d\n", rc);

    return rc;
}

int data_path_init(dpi_params_t *dpi_params)
{
    return _data_path_init(dpi_params);
}

int data_path_init_basic(dpi_params_t *dpi_params)
{
    int rc;

    /* Basic data path */
    rc = _data_path_init(dpi_params);

    return rc;
}
