/*
 * <:copyright-BRCM:2015:proprietary:standard
 *
 *    Copyright (c) 2015 Broadcom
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

#include "bdmf_dev.h"
#include "bdmf_interface.h"
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "rdp_drv_rnr.h"
#include "rdd_tcam_ic.h"
#include "rdd_init.h"
#include "rdd_scheduling.h"
#include "rdpa_system_ex.h"
#include "rdp_drv_cntr.h"
#include "rdd_cpu_rx.h"
#if defined(CONFIG_RUNNER_CSO)
#include "rdd_cpu_rx_cso.h"
#endif
#include "rdd_ag_cpu_rx.h"
#include "rdp_drv_bbh_tx.h"
#include "rdp_drv_bbh_rx.h"
#include "rdp_drv_dis_reor.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_qm.h"
#include "rdp_drv_psram.h"
#include "rdp_drv_bac_if.h"
#if defined(BCM68375) || defined(BCM68565) || defined(BCM68565B0)
#include "rdp_drv_policer.h"
#endif
#include "rdpa_platform.h"
#include "rdp_drv_xpm.h"
#include "xrdp_autogens.h"
#include "rdp_drv_natc.h"

#if (CHIP_VER >= RDP_GEN_100)
#include "drv_tm_global.h"
#include "xrdp_drv_crdp_egr_bbh_tx_ag.h"
#endif

#ifdef BUFFER_CONGESTION_MGT
#include "rdd_buffer_congestion_mgt.h"
#endif
#include "bp3_license.h"

#include "rdpa_common.h"
#include "rdpa_port_int.h"

#ifdef CONFIG_BCM_GPON_TODD
#include <gpon_tod_gpl.h>
#endif

#if defined(DEBUG_PRINTS) && !defined(RDP_SIM)
#include<linux/kthread.h>
#include <linux/bcm_realtime.h>
#include "rdd_debug.h"

static struct task_struct *runner_print_task;
struct task_struct *create_runner_print_task(void);
extern void rdd_debug_prints_handle(void);
extern void rdd_debug_prints_start_thread(void);
extern void rdd_debug_prints_stop_thread(void);

#endif

extern int triple_tag_detect_ref_count;
extern int num_wan;
extern int num_lan;
extern struct bdmf_object *system_object;
extern uint32_t flush_queues_global_clear_on_read_counter;

static uint8_t cpu_reason_to_tc[rdpa_cpu_reason__num_of] = { };
static uint32_t fpm_isr_delay_timer_period;

static bdmf_boolean auto_gate;
extern dpi_params_t *p_dpi_cfg;
int invalid_free_token_valid = 0;
int invalid_mcast_token_valid = 0;

#define _OFFSET_COMMON_(name) offsetof(rdpa_system_common_stat_t, name)

#define _SET_CLK_GATE_(name, auto_gate_bypass, wait_counter, keep_alive) \
    do \
    { \
        name.bypass_clk_gate = auto_gate_bypass; \
        name.timer_val = wait_counter; \
        name.keep_alive_en = keep_alive; \
    } while (0)

/***********************************************************************/
/* _GET_AND_SET_CLK_GATE_                                               */
/* macro used to get and set clock gate values                          */
/* input params:                                                        */
/*       func_name - function name without _get/_set                    */
/*       name - variable name                                           */
/* auto_gate_bypass, wait_counter, keep_alive - params that will be set */
/*                        in clock_gate register                        */
/************************************************************************/
#define _GET_AND_SET_CLK_GATE_(func_name, name, auto_gate_bypass, wait_counter, keep_alive) \
    do \
    { \
        rc = rc ? rc : func_name##_get(&(name)); \
        _SET_CLK_GATE_(name, auto_gate_bypass, wait_counter, keep_alive); \
        rc = rc ? rc : func_name##_set(&(name)); \
    } while (0)

/* for accumulation of counters read */
static rdpa_system_stat_t accumulative_system_stat;

static rdpa_debug_stat_t accumulative_debug_stat;

void rdpa_system_is_hw_cso_and_sq_inc(void)
{
    accumulative_debug_stat.is_hw_cso_and_sq += 1;
}

int system_attr_clock_gate_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
#if (CHIP_VER < RDP_GEN_100)
    bdmf_boolean auto_gate_bypass, keep_alive = 0;
    uint8_t i;
    bbh_rx_general_configuration_clk_gate_cntrl bbh_rx_clk_gate_cntrl;
    dsptchr_reorder_cfg_clk_gate_cntrl dsp_clk_gate_cntrl;
    dma_config_clk_gate_cntrl dma_clk_gate_cntrl;
    psram_configurations_clk_gate_cntrl psram_clk_gate_cntrl;
    qm_clk_gate_clk_gate_cntrl qm_clk_gate_cntrl;
#if CHIP_VER >= RDP_GEN_62
    fpm_clk_gate_cntrl my_fpm_clk_gate_cntrl;
    sbpm_regs_sbpm_clk_gate_cntrl sbpm_clk_gate_cntrl;
#endif
#if CHIP_VER < RDP_GEN_50
    qm_bbh_tx_qm_bbhtx_common_configurations_clk_gate_cntrl   qm_bbh_tx_qm_bbhtx_clk_gate_cntrl;
    qm_dma_qm_dma_config_clk_gate_cntrl dma_qm_dma_config_clk_gate_cntrl;
#endif
    bdmf_error_t rc = BDMF_ERR_OK;

    auto_gate = *(bdmf_boolean *)val;
    auto_gate_bypass = auto_gate ? 0 : 1;

    for (i = 0; i < (BBH_ID_NUM) && !rc; i++)
    {
#if defined(BCM63146) && !(IS_ENABLED(CONFIG_BCM_XTMCFG))
        if (i == BBH_ID_DSL)
            continue;
#endif
        if (IS_WAN_RX_PORT(i) && !p_dpi_cfg->active_pon_ports_count)
            continue;
        rc = ag_drv_bbh_rx_general_configuration_clk_gate_cntrl_get(i, &bbh_rx_clk_gate_cntrl);
        /* keep_alive =  1 - should be hardcoded keep_alive*/
        _SET_CLK_GATE_(bbh_rx_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_BBH_RX_VAL, 1); /* bbh_rx_clk_gate_cntrl*/
        rc = rc ? rc :  ag_drv_bbh_rx_general_configuration_clk_gate_cntrl_set(i, &bbh_rx_clk_gate_cntrl);
    }
    drv_bbh_tx_config_clock_autogate(auto_gate, CLK_GATE_BBH_TX_VAL, keep_alive, (p_dpi_cfg->active_pon_ports_count != 0));

    _GET_AND_SET_CLK_GATE_(ag_drv_dsptchr_reorder_cfg_clk_gate_cntrl, dsp_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_DISP_VAL, keep_alive);

    _GET_AND_SET_CLK_GATE_(ag_drv_psram_configurations_clk_gate_cntrl, psram_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_PSRAM_VAL, keep_alive);

    _GET_AND_SET_CLK_GATE_(ag_drv_qm_clk_gate_clk_gate_cntrl, qm_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_QM_VAL, keep_alive);

#if CHIP_VER >= RDP_GEN_62
    _GET_AND_SET_CLK_GATE_(ag_drv_fpm_clk_gate_cntrl, my_fpm_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_FPM_VAL, keep_alive);
    _GET_AND_SET_CLK_GATE_(ag_drv_sbpm_regs_sbpm_clk_gate_cntrl, sbpm_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_SBPM_VAL, keep_alive);
#endif

#if CHIP_VER < RDP_GEN_50
    _GET_AND_SET_CLK_GATE_(ag_drv_qm_bbh_tx_qm_bbhtx_common_configurations_clk_gate_cntrl, qm_bbh_tx_qm_bbhtx_clk_gate_cntrl,
        auto_gate_bypass, CLK_GATE_BBH_TX_VAL, keep_alive);

    _GET_AND_SET_CLK_GATE_(ag_drv_qm_dma_qm_dma_config_clk_gate_cntrl, dma_qm_dma_config_clk_gate_cntrl,
        auto_gate_bypass, CLK_GATE_QM_VAL, keep_alive);
#endif

    /* Clock-gate enable/disable for BACIF blocks */
    drv_bac_if_config_clock_autogate(auto_gate, CLK_GATE_TCAM_HASH_VAL, CLK_GATE_TCAM_HASH_VAL, CLK_GATE_CNPL_VAL, CLK_GATE_TCAM_HASH_VAL, keep_alive);

    for (i = 0; i < DMA_NUM; i++)
    {
        rc = rc ? rc :  ag_drv_dma_config_clk_gate_cntrl_get(i, &dma_clk_gate_cntrl);
        _SET_CLK_GATE_(dma_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_DMA_VAL, keep_alive);
        rc = rc ? rc :  ag_drv_dma_config_clk_gate_cntrl_set(i, &dma_clk_gate_cntrl);
    }

#if defined(CONFIG_BRCM_QEMU)
    rc = rc ? rc : drv_rnr_config_clock_autogate(0, CLK_GATE_RUNNER_VAL);
#else
    rc = rc ? rc : drv_rnr_config_clock_autogate(auto_gate, CLK_GATE_RUNNER_VAL);
#endif

    return rc;
#else /* GEN_100 (BCM6885 / Redwood) */
    {
        bdmf_boolean auto_gate_bypass, keep_alive = 0;
        uint8_t id;
        bbh_rx_general_configuration_clk_gate_cntrl bbh_rx_clk_gate_cntrl;
        crdp_egr_bbh_tx_common_configurations_clk_gate_cntrl egr_bbh_tx_clk_gate_cntrl;
        crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl ds_cmn_bbh_tx_clk_gate_cntrl;
        dsptchr_reorder_cfg_clk_gate_cntrl dsp_clk_gate_cntrl;
        crdp_ing_psram_configurations_clk_gate_cntrl ing_psram_clk_gate_cntrl;
        crdp_ds_cmn_psram_configurations_clk_gate_cntrl ds_cmn_psram_clk_gate_cntrl;
        crdp_ing_sbpm_regs_sbpm_clk_gate_cntrl ing_sbpm_clk_gate_cntrl;
        crdp_ds_cmn_sbpm_regs_sbpm_clk_gate_cntrl ds_cmn_sbpm_clk_gate_cntrl;
        fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl fpm_bb_clk_gate_cntrl;
        gsu_reg_clk_gate_cntrl gsu_clk_gate_cntrl;
        bdmf_error_t rc = BDMF_ERR_OK;

        auto_gate = *(bdmf_boolean *)val;
        auto_gate_bypass = auto_gate ? 0 : 1;

        /* BBH RX */
        for (id = 0; id < NUM_OF_BBH_RX && !rc; id++)
        {
            rc = ag_drv_bbh_rx_general_configuration_clk_gate_cntrl_get(id, &bbh_rx_clk_gate_cntrl);
            _SET_CLK_GATE_(bbh_rx_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_BBH_RX_VAL, 1);
            rc = rc ? rc : ag_drv_bbh_rx_general_configuration_clk_gate_cntrl_set(id, &bbh_rx_clk_gate_cntrl);
        }

        /* EGR BBH TX */
        for (id = 0; id < RU_BLK_CNT(CRDP_EGR_BBH_TX) && !rc; id++)
        {
            rc = ag_drv_crdp_egr_bbh_tx_common_configurations_clk_gate_cntrl_get(id, &egr_bbh_tx_clk_gate_cntrl);
            _SET_CLK_GATE_(egr_bbh_tx_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_BBH_TX_VAL, keep_alive);
            rc = rc ? rc : ag_drv_crdp_egr_bbh_tx_common_configurations_clk_gate_cntrl_set(id, &egr_bbh_tx_clk_gate_cntrl);
        }

        /* DS CMN BBH TX */
        for (id = 0; id < RU_BLK_CNT(CRDP_DS_CMN_BBH_TX) && !rc; id++)
        {
            rc = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl_get(id, &ds_cmn_bbh_tx_clk_gate_cntrl);
            _SET_CLK_GATE_(ds_cmn_bbh_tx_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_BBH_TX_VAL, keep_alive);
            rc = rc ? rc : ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl_set(id, &ds_cmn_bbh_tx_clk_gate_cntrl);
        }

        /* Dispatcher */
        for (id = 0; id < RU_BLK_CNT(DSPTCHR) && !rc; id++)
        {
            rc = ag_drv_dsptchr_reorder_cfg_clk_gate_cntrl_get(id, &dsp_clk_gate_cntrl);
            _SET_CLK_GATE_(dsp_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_DISP_VAL, keep_alive);
            rc = rc ? rc : ag_drv_dsptchr_reorder_cfg_clk_gate_cntrl_set(id, &dsp_clk_gate_cntrl);
        }

        /* ING PSRAM */
        for (id = 0; id < RU_BLK_CNT(CRDP_ING_PSRAM) && !rc; id++)
        {
            rc = ag_drv_crdp_ing_psram_configurations_clk_gate_cntrl_get(id, &ing_psram_clk_gate_cntrl);
            _SET_CLK_GATE_(ing_psram_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_PSRAM_VAL, keep_alive);
            rc = rc ? rc : ag_drv_crdp_ing_psram_configurations_clk_gate_cntrl_set(id, &ing_psram_clk_gate_cntrl);
        }

        /* DS CMN PSRAM */
        _GET_AND_SET_CLK_GATE_(ag_drv_crdp_ds_cmn_psram_configurations_clk_gate_cntrl, ds_cmn_psram_clk_gate_cntrl,
            auto_gate_bypass, CLK_GATE_PSRAM_VAL, keep_alive);

        /* ING SBPM */
        for (id = 0; id < RU_BLK_CNT(CRDP_ING_SBPM) && !rc; id++)
        {
            rc = ag_drv_crdp_ing_sbpm_regs_sbpm_clk_gate_cntrl_get(id, &ing_sbpm_clk_gate_cntrl);
            _SET_CLK_GATE_(ing_sbpm_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_SBPM_VAL, keep_alive);
            rc = rc ? rc : ag_drv_crdp_ing_sbpm_regs_sbpm_clk_gate_cntrl_set(id, &ing_sbpm_clk_gate_cntrl);
        }

        /* DS CMN SBPM */
        for (id = 0; id < RU_BLK_CNT(CRDP_DS_CMN_SBPM) && !rc; id++)
        {
            rc = ag_drv_crdp_ds_cmn_sbpm_regs_sbpm_clk_gate_cntrl_get(id, &ds_cmn_sbpm_clk_gate_cntrl);
            _SET_CLK_GATE_(ds_cmn_sbpm_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_SBPM_VAL, keep_alive);
            rc = rc ? rc : ag_drv_crdp_ds_cmn_sbpm_regs_sbpm_clk_gate_cntrl_set(id, &ds_cmn_sbpm_clk_gate_cntrl);
        }

        /* FPM BB */
        _GET_AND_SET_CLK_GATE_(ag_drv_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl, fpm_bb_clk_gate_cntrl,
            auto_gate_bypass, CLK_GATE_FPM_VAL, keep_alive);

        /* BAC_IF (CNPL, TCAM, HASH, NATC) */
        drv_bac_if_config_clock_autogate(auto_gate, CLK_GATE_TCAM_HASH_VAL, CLK_GATE_TCAM_HASH_VAL,
            CLK_GATE_CNPL_VAL, CLK_GATE_TCAM_HASH_VAL, keep_alive);

        /* GSU */
        for (id = 0; id < RU_BLK_CNT(GSU_REG) && !rc; id++)
        {
            rc = ag_drv_gsu_reg_clk_gate_cntrl_get(id, &gsu_clk_gate_cntrl);
            _SET_CLK_GATE_(gsu_clk_gate_cntrl, auto_gate_bypass, CLK_GATE_GSU_VAL, keep_alive);
            rc = rc ? rc : ag_drv_gsu_reg_clk_gate_cntrl_set(id, &gsu_clk_gate_cntrl);
        }

        /* Runner */
#if defined(CONFIG_BRCM_QEMU)
        rc = rc ? rc : drv_rnr_config_clock_autogate(0, CLK_GATE_RUNNER_VAL);
#else
        rc = rc ? rc : drv_rnr_config_clock_autogate(auto_gate, CLK_GATE_RUNNER_VAL);
#endif

        /* QM: clock gate not functional on BCM6885, skipped */

        return rc;
    }
#endif
}

int system_attr_clock_gate_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
#if defined(CONFIG_BCM_XRDP_AUTOGATE)
     *(bdmf_boolean *)val = auto_gate;
     return 0;
#else
     return BDMF_ERR_NOT_SUPPORTED;
#endif
}

int system_power_mode_refresh(void)
{
#if (CHIP_VER == RDP_GEN_62)
    bdmf_error_t rc = BDMF_ERR_OK;
    /* read frequency values from SMC/PMC and save them to global variables */
    uint32_t rnr_freq = rnr_freq_set();
    uint32_t ubus_freq = ubus_freq_set();

    BDMF_TRACE_DBG("RNR frequency : %d\n", rnr_freq);
    BDMF_TRACE_DBG("UBUS frequency : %d\n", ubus_freq);

    rc = drv_rnr_frequency_set(rnr_freq);
    if (rc)
    {
        BDMF_TRACE_ERR("drv_rnr_frequency_set. rc : %d", rc);
    }

#ifdef CONFIG_QM_AQM_CLK_COUNTER_CYCLE
    /* Set QM AQM clock counter cycle after Runner frequency update */
    rc = ag_drv_qm_global_cfg_aqm_clk_counter_cycle_set(ubus_freq);
    if (rc)
        BDMF_TRACE_ERR("ag_drv_qm_global_cfg_aqm_clk_counter_cycle_set failed. rc: %d\n", rc);
#endif

    rc = drv_policer_flow_control_group_init();
    if (rc)
    {
        BDMF_TRACE_ERR("drv_policer_flow_control_group_init (change frequency, rc: %d)", rc);
    }

    rc = drv_policer_group_init();
    if (rc)
    {
        BDMF_TRACE_ERR("drv_policer_group_init (change frequency. rc: %d)", rc);
    }

    rc = rdpa_policer_reconfigure_object();
    if (rc)
    {
        BDMF_TRACE_ERR("rdpa_policer_reconfigure_object (change frequency. rc: %d)", rc);
    }

    return rc;
#else
    return 0;
#endif
}

int system_attr_power_mode_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
#if (CHIP_VER == RDP_GEN_62)
    bdmf_boolean power_mode_set = *(bdmf_boolean *)val;

    if (power_mode_set)
    {
        return system_power_mode_refresh();
    }
#endif

    return 0;
}


bdmf_error_t rdpa_buffer_cong_mgmt_enable(struct bdmf_object *mo, bdmf_boolean enable)
{
#ifdef BUFFER_CONGESTION_MGT
    if (bcm_license_check(BP3_FEATURE_AQM))
    {
        rdd_buffer_congestion_mgt_enable(FPM_DS_UG, enable);
#ifdef EPON
        /* avoid the combination of buffer congestion management and EPON US as it will mess up the ghost reporting */
        if (!(rdpa_is_epon_or_xepon_mode() && enable))
#endif
        {
            rdd_buffer_congestion_mgt_enable(FPM_US_UG, enable);
        }
    }
    else if (enable)
    {
        BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "No QoS license\n");
    }
#else
    if (enable)
    {
        BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "FW Image doesn't support buffer cong mgmt\n");
    }
#endif

    return BDMF_ERR_OK;
}

bdmf_error_t rpda_fw_flush_enable(struct bdmf_object *mo, bdmf_boolean enable)
{
#if defined(XRDP_FLUSH_STALE_PACKETS) || (CHIP_VER >= RDP_GEN_100)
    if (bcm_license_check(BP3_FEATURE_AQM))
    {
        rdd_fw_flush_enable(enable);
    }
    else if (enable)
    {
        BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "No QoS license\n");
    }
#else
    if (enable)
    {
        BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "FW Image doesn't support fw flushing\n");
    }
#endif

    return BDMF_ERR_OK;
}

int system_attr_cfg_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    rdpa_system_cfg_t *cfg = (rdpa_system_cfg_t *)val;
    qm_drop_counters_ctrl drop_counters_ctrl;
    bdmf_boolean ecn_request_cmd;
#if defined(BRCM_PON_XRDP) && !defined(RDP_UFC)
    if (cfg->force_dscp_to_pbit_us || cfg->force_dscp_to_pbit_ds)
        RDD_BYTE_1_BITS_WRITE_G(1, RDD_FORCE_DSCP_ADDRESS_ARR, 0);
    else
        RDD_BYTE_1_BITS_WRITE_G(0, RDD_FORCE_DSCP_ADDRESS_ARR, 0);
#endif
    rdpa_buffer_cong_mgmt_enable(mo, cfg->buffer_cong_mgmt);
    rpda_fw_flush_enable(mo, cfg->fw_flush);

#ifdef CONFIG_INGRESS_PBIT_SUPPORT
    RDD_INGRESS_PACKET_BASED_MAPPING_ENTRY_US_WRITE_G(0, RDD_INGRESS_PACKET_BASED_MAPPING_ADDRESS_ARR, 0);
    RDD_INGRESS_PACKET_BASED_MAPPING_ENTRY_DS_WRITE_G(cfg->qos_mapping_mode, RDD_INGRESS_PACKET_BASED_MAPPING_ADDRESS_ARR, 0);
#endif



    ag_drv_qm_drop_counters_ctrl_get(&drop_counters_ctrl);

    /* disable_wrap_around_pkts/bytes corresponds to
     * DROP_CNT_MAX_OCCUPANCY_PKTS_SELECT /_BYTES_SELECT - This bit defines the
     * functionality of the drop packets counter. 0 - Functions as the drop
     * packets counter. 1 - Functions as the max packets occupancy holder.
     */
    switch (cfg->counter_type)
    {
    case  rdpa_drop_counter_packet:
        drop_counters_ctrl.disable_wrap_around_pkts = 0;
        drop_counters_ctrl.disable_wrap_around_bytes = 0;
        drop_counters_ctrl.read_clear_pkts = 1;
        drop_counters_ctrl.read_clear_bytes = 1;

#ifdef EGRESS_TM_COLOR_DROP_TYPE
        drop_counters_ctrl.drop_cnt_wred_drops = 0;
#endif
#if CHIP_VER >= RDP_GEN_50
        drop_counters_ctrl.close_aggregation_on_timeout_disable = 0;
#endif
        break;
    case  rdpa_counter_watermark:
        drop_counters_ctrl.disable_wrap_around_pkts = 1;
        drop_counters_ctrl.disable_wrap_around_bytes = 1;
        drop_counters_ctrl.read_clear_pkts = 0;
        drop_counters_ctrl.read_clear_bytes = 0;
#ifdef EGRESS_TM_COLOR_DROP_TYPE
        drop_counters_ctrl.drop_cnt_wred_drops = 0;
#endif
#if CHIP_VER >= RDP_GEN_50
        drop_counters_ctrl.close_aggregation_on_timeout_disable = 1;
#endif
        break;
    case  rdpa_drop_counter_color:
#ifdef EGRESS_TM_COLOR_DROP_TYPE
        drop_counters_ctrl.disable_wrap_around_pkts = 0;
        drop_counters_ctrl.disable_wrap_around_bytes = 0;
        drop_counters_ctrl.read_clear_pkts = 1;
        drop_counters_ctrl.read_clear_bytes = 1;
        drop_counters_ctrl.drop_cnt_wred_drops = 1;
#else
        BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "Drop counter according to color is not supported\n");
#endif
#if CHIP_VER >= RDP_GEN_50
        drop_counters_ctrl.close_aggregation_on_timeout_disable = 0;
#endif
        break;
    default:
        BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "Drop counter according to color is not supported\n");
    }
    drv_qm_drop_counter_clr();
    ag_drv_qm_drop_counters_ctrl_set(&drop_counters_ctrl);

    ecn_request_cmd = (cfg->options & (1 << rdpa_ecn_ipv6_remarking_option)) ? 1 : 0;
    rdd_ecn_remark_enable_cfg(ecn_request_cmd);

#if defined(RDD_SYSTEM_CONFIGURATION_ENTRY_MCAST_RDC_MAX_IN_FLIGHT_WRITE_G)
    if (cfg->mcast_rdc_max_in_flight == 0)
        cfg->mcast_rdc_max_in_flight = PROJ_DEFS_MCAST_RDC_MAX_IN_FLIGHT;

    RDD_SYSTEM_CONFIGURATION_ENTRY_MCAST_RDC_MAX_IN_FLIGHT_WRITE_G(cfg->mcast_rdc_max_in_flight, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
#endif

    return 0;
}

/* TPID Detect */
static int __tpid_detect_cfg(struct bdmf_object * const mo,
    rdpa_tpid_detect_t tpid_detect,
    drv_parser_qtag_profile_t profile,
    const rdpa_tpid_detect_cfg_t * const tpid_detect_cfg)
{
    uint8_t i;
    system_drv_priv_t *priv = (system_drv_priv_t *)bdmf_obj_data(mo);
    uint16_t ethertype_0[NUM_OF_RNR_QUAD];
    uint16_t ethertype_1[NUM_OF_RNR_QUAD];
    rdpa_tpid_detect_t etype_index;
    bdmf_error_t rc = BDMF_ERR_OK;

    /* Handle user-defined */
    if ((tpid_detect == rdpa_tpid_detect_udef_1) ||
        (tpid_detect == rdpa_tpid_detect_udef_2))
    {
        for (i = 0; !rc && i < NUM_OF_RNR_QUAD; i++)
            rc = ag_drv_rnr_quad_parser_core_configuration_qtag_ethtype_get(i, &ethertype_0[i], &ethertype_1[i]);
        if (rc)
            BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Failed to get user-defined TPIDs Detect values\n");

        if (tpid_detect == rdpa_tpid_detect_udef_1)
        {
            for (i = 0; i < NUM_OF_RNR_QUAD; i++)
                ethertype_0[i] = tpid_detect_cfg->val_udef;
        }
        else
        {
            for (i = 0; i < NUM_OF_RNR_QUAD; i++)
                ethertype_1[i] = tpid_detect_cfg->val_udef;
        }

        for (i = 0; !rc && i < NUM_OF_RNR_QUAD; i++)
            rc = ag_drv_rnr_quad_parser_core_configuration_qtag_ethtype_set(i, ethertype_0[i], ethertype_1[i]);

        if (rc)
            BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Failed to set user-defined TPID Detect values\n");

        /* Update data */
        priv->tpids_detect[tpid_detect].val_udef = tpid_detect_cfg->val_udef;
    }

    etype_index = tpid_detect;

    /* Call PARSER API */
    for (i = 0; !rc && i < NUM_OF_RNR_QUAD; i++)
    {
        rc = drv_rnr_quad_parser_configure_outer_qtag(i, profile, tpid_detect_cfg->otag_en, etype_index);
        rc = rc ? rc : drv_rnr_quad_parser_configure_inner_qtag(i, profile, tpid_detect_cfg->itag_en, etype_index);
        rc = rc ? rc : drv_rnr_quad_parser_configure_3rd_qtag(i, profile, tpid_detect_cfg->triple_en, etype_index);
    }

    if (rc)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Failed to configure TPID Detect: %u\n", tpid_detect);

    /* Handle the SA operations ref counter */
    if (priv->tpids_detect[tpid_detect].triple_en)
    {
        if (!tpid_detect_cfg->triple_en)
            triple_tag_detect_ref_count--;
    }
    else
    {
        if (tpid_detect_cfg->triple_en)
            triple_tag_detect_ref_count++;
    }

    /* Update data */
    priv->tpids_detect[tpid_detect].otag_en = tpid_detect_cfg->otag_en;
    priv->tpids_detect[tpid_detect].itag_en = tpid_detect_cfg->itag_en;
    priv->tpids_detect[tpid_detect].triple_en = tpid_detect_cfg->triple_en;

    return rc;
}

int _tpid_detect_cfg(struct bdmf_object * const mo, rdpa_tpid_detect_t tpid_detect,
    const rdpa_tpid_detect_cfg_t * const tpid_detect_cfg)
{
    return __tpid_detect_cfg(mo, tpid_detect, DRV_PARSER_QTAG_PROFILE_0, tpid_detect_cfg) ||
        __tpid_detect_cfg(mo, tpid_detect, DRV_PARSER_QTAG_PROFILE_1, tpid_detect_cfg) ||
        __tpid_detect_cfg(mo, tpid_detect, DRV_PARSER_QTAG_PROFILE_2, tpid_detect_cfg);
}

int system_post_init_enumerate_emacs(struct bdmf_object *mo)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);

    num_wan = 1;
    num_lan = __bitcount(system->init_cfg.enabled_emac);
    return 0;
}

int system_pre_init_ex(struct bdmf_object *mo)
{
    int rc = 0;

    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    system->qm_cfg.number_of_ds_queues = QM_QUEUE_DS_DEFAULT_QUANTITY;
    system->qm_cfg.number_of_us_queues = QM_QUEUE_US_DEFAULT_QUANTITY;
    system->qm_cfg.number_of_service_queues = QM_QUEUE_SERVICE_Q_DEFAULT_QUANTITY;
#if (CHIP_VER < RDP_GEN_100)
    system->qm_cfg.number_of_cpu_rx_gsu_queues = 0;
#else
    system->qm_cfg.number_of_cpu_rx_gsu_queues = QM_QUEUE_CPU_RX_GSU_DEFAULT_QUANTITY;
#endif
    memset(cpu_reason_to_tc, RDPA_CPU_TC_DEFAULT, rdpa_cpu_reason__num_of);
    system->counter_cfg.shared_counters = PROJ_DEFS_NUMBER_OF_IC_COUNTERS;
#if defined(RDD_SYSTEM_CONFIGURATION_ENTRY_MCAST_RDC_MAX_IN_FLIGHT_WRITE_G)
    system->cfg.mcast_rdc_max_in_flight = PROJ_DEFS_MCAST_RDC_MAX_IN_FLIGHT;
#endif
    fpm_isr_delay_timer_period = FPM_INTERRUPT_TIMER_DELAY;
    system->qm_cfg.max_dynamic_queues_num = (uint16_t)drv_qm_get_max_dynamic_queue_number();

#if (CHIP_VER >= RDP_GEN_100)
    bdmf_session_print(NULL, "  system_pre_init_ex CHIP>=RDP_GEN_100: number_of[ds:us:cpu_rx:sq] = [ %3d %3d %3d %3d ] - Set default\n",
        system->qm_cfg.number_of_ds_queues, system->qm_cfg.number_of_us_queues, system->qm_cfg.number_of_cpu_rx_gsu_queues, system->qm_cfg.number_of_service_queues);

    rc = data_path_pre_init();    /* Initialize vport_entry_pool */
#endif

    return rc;
}

#if !defined(RDP_SIM) && !defined(RUNNER_MPM_SUPPORT)
#if !defined(CONFIG_BRCM_QEMU) || defined(CONFIG_BCM_QEMU_SIM)
static bdmf_timer_t fpm_isr_timer;

static void _fpm_isr_timer_task(bdmf_timer_t *timer, unsigned long priv)
{
    fpm_intr_msk interrupt_mask = FPM_INTERRUPT_MASK;
    drv_fpm_intr_msk_set(&interrupt_mask);
}

static int _fpm_isr_wrapper(int irq, void *priv)
{
    fpm_intr_sts interrupt_status = FPM_INTERRUPT_MASK_OFF;
    fpm_intr_msk interrupt_mask = FPM_INTERRUPT_MASK_OFF;
    bdmf_error_t rc = BDMF_ERR_OK;

    /* TODO! if we decide to enable 2 FPM pools, then this part of code needs
     * adjustment to also take care of 2nd pool */
    /* fpm interrupts */
    rc = drv_fpm_intr_sts_get(&interrupt_status);
    rc = rc ? rc : drv_fpm_intr_msk_get(&interrupt_mask);
    if (!rc)
    {
        bdmf_timer_start(&fpm_isr_timer, bdmf_ms_to_ticks(fpm_isr_delay_timer_period));

        if (interrupt_status.expired_token_recov_sts &&
            interrupt_mask.expired_token_recov_msk)
        {
            interrupt_mask.expired_token_recov_msk = 0;
            pr_info("Expired Token is recovered!\n");
        }

        if (interrupt_status.expired_token_det_sts &&
            interrupt_mask.expired_token_det_msk)
        {
            interrupt_mask.expired_token_det_msk = 0;
            pr_warn("Expired Token is detected!\n");
        }

        if (interrupt_status.illegal_alloc_request_sts &&
            interrupt_mask.illegal_alloc_request_msk)
        {
            interrupt_mask.illegal_alloc_request_msk = 0;
            pr_warn("illegal alloc request!\n");
        }

        if (interrupt_status.illegal_address_access_sts &&
            interrupt_mask.illegal_address_access_msk)
        {
            interrupt_mask.illegal_address_access_msk = 0;
            pr_err("Illegal address access!\n");
        }

#if defined(BCM_DSL_XRDP)
        if (interrupt_status.xon_state_sts && interrupt_mask.xon_msk)
        {
            interrupt_mask.xon_msk = 0;
            pr_info("XON state! Backpressure is released!\n");
        }

        if (interrupt_status.xoff_state_sts && interrupt_mask.xoff_msk)
        {
            interrupt_mask.xoff_msk = 0;
            pr_info("XOFF state! Backpressure is enabled!\n");
        }
#endif

        if (interrupt_status.memory_corrupt_sts &&
            interrupt_mask.memory_corrupt_msk)
        {
            interrupt_mask.memory_corrupt_msk = 0;
            pr_warn("Index memory is corrupted!\n");
        }

        if (interrupt_status.pool_dis_free_multi_sts &&
            interrupt_mask.pool_dis_free_multi_msk)
        {
            interrupt_mask.pool_dis_free_multi_msk = 0;
            pr_err("Free/Mcast update on a disabled pool!\n");
        }

        if (interrupt_status.multi_token_index_out_of_range_sts &&
            interrupt_mask.multi_token_index_out_of_range_msk)
        {
            invalid_mcast_token_valid = 1;
            interrupt_mask.multi_token_index_out_of_range_msk = 0;
            pr_err("Multicast token ID out of range!\n");
        }

        if (interrupt_status.multi_token_no_valid_sts &&
            interrupt_mask.multi_token_no_valid_msk)
        {
            invalid_mcast_token_valid = 1;
            interrupt_mask.multi_token_no_valid_msk = 0;
            pr_err("Invalid multicast token ID!\n");
        }

        if (interrupt_status.free_token_index_out_of_range_sts &&
            interrupt_mask.free_token_index_out_of_range_msk)
        {
            invalid_free_token_valid = 1;
            interrupt_mask.free_token_index_out_of_range_msk = 0;
            pr_err("Free token ID out of range!\n");
        }

        if (interrupt_status.free_token_no_valid_sts &&
            interrupt_mask.free_token_no_valid_msk)
        {
            invalid_free_token_valid = 1;
            interrupt_mask.free_token_no_valid_msk = 0;
            pr_err("Invalid free token ID!\n");
        }

        if (interrupt_status.pool_full_sts && interrupt_mask.pool_full_msk)
        {
            interrupt_mask.pool_full_msk = 0;
            pr_warn("Pool is fully allocated!\n");
        }

        if (interrupt_status.free_fifo_full_sts &&
            interrupt_mask.free_fifo_full_msk)
        {
            interrupt_mask.free_fifo_full_msk = 0;
            pr_info("Free FIFO is full!\n");
        }

        if (interrupt_status.alloc_fifo_full_sts &&
            interrupt_mask.alloc_fifo_full_msk)
        {
            interrupt_mask.alloc_fifo_full_msk = 0;
            pr_info("Alloc FIFO is full!\n");
        }
    }

    rc = rc ? rc : drv_fpm_intr_msk_set(&interrupt_mask);
    rc = rc ? rc : drv_fpm_intr_sts_set(&interrupt_status);
    return BDMF_IRQ_HANDLED;
}
# if (CHIP_VER >= RDP_GEN_100) && !defined(RDP_SIM) && !defined(CONFIG_BCM_QEMU_SIM)

wait_queue_head_t thread_queue;
int work_avail;
struct task_struct *counter_overflow_thread_s = NULL;

static void cnpl_callback(unsigned long param)
{
    if (work_avail == 0)
    {
        work_avail = 1;

        wake_up_interruptible(&(thread_queue));
    }
}

static int counter_overflow_thread(void *data)
{
    int i;

    while (1)
    {
        wait_event_interruptible(thread_queue, work_avail);

        if (kthread_should_stop())
        {
            break;
        }
        /************ handle all over flow events ************/
        drv_cnpl_handle_overflow(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_COUNTER);
#if CHIP_VER < RDP_GEN_101 /* no ingress CNPL */
        drv_cnpl_handle_overflow(CNPL_ING, CNPL_ING_HW_BLOCK_ID_PON_GEM_COUNTER);
#endif
        drv_cnpl_handle_overflow(CNPL_EGR, CNPL_EGR_HW_BLOCK_ID_BBH_TX_0_COUNTER);
        drv_cnpl_handle_overflow(CNPL_EGR, CNPL_EGR_HW_BLOCK_ID_BBH_TX_1_COUNTER);
        drv_cnpl_handle_overflow(CNPL_EGR, CNPL_EGR_HW_BLOCK_ID_BBH_TX_2_COUNTER);
        drv_cnpl_handle_overflow(CNPL_DS_CMN, CNPL_DS_CMN_HW_BLOCK_ID_EGRESS_COUNTER);
        drv_cnpl_handle_overflow(CNPL_DS_CMN, CNPL_DS_CMN_HW_BLOCK_ID_DROP_COUNTER);
        for (i = 0; i < NUM_OF_NATC_ENGINES; i++)
            natc_overflow_manage_hw_fifo(i);
        work_avail = 0;
    }

    return 0;
}

static int _cnpl_isr_wrapper(int irq, void *priv)
{
    cnpl_callback(0);
    return BDMF_IRQ_HANDLED;
}
#endif

#endif
#endif

static int bbh_tx_stats_create(struct bdmf_object *system_mo);

int system_post_init_ex(struct bdmf_object *mo)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    int i;
#if !defined(RDP_SIM) && !defined(RUNNER_MPM_SUPPORT)
#if !defined(CONFIG_BRCM_QEMU) || defined(CONFIG_BCM_QEMU_SIM)
    int rc;
    int irq_fpm = rdpa_irq_get_byname("fpm");

#if (CHIP_VER >= RDP_GEN_100 && !defined(CONFIG_BCM_QEMU_SIM))
    int irq_cnpl_cnt_acc = rdpa_irq_get_byname("cnpl_cnt_acc");
    int irq_cnpl_cnt_cmn_drop = rdpa_irq_get_byname("cnpl_drop_cnt_cmn");
    int irq_cnpl_cnt_cmn_egr = rdpa_irq_get_byname("cnpl_egr_cnt_cmn");
    int irq_cnpl_cnt_egr0 = rdpa_irq_get_byname("cnpl_bbhtx0_egr");
    int irq_cnpl_cnt_egr1 = rdpa_irq_get_byname("cnpl_bbhtx1_egr");
    int irq_cnpl_cnt_egr2 = rdpa_irq_get_byname("cnpl_bbhtx2_egr");
    int irq_cnpl_cnt_ing = rdpa_irq_get_byname("cnpl_bbh_rx_ing");
    int irq_natc0_cnt_acc = rdpa_irq_get_byname("natc0_cnt_acc");
    int irq_natc1_cnt_acc = rdpa_irq_get_byname("natc1_cnt_acc");
#endif

#endif
#endif

    bdmf_trace("system port init\n");

    for (i = 0; i < rdpa_cpu_reason__num_of; i++)
        rdd_ag_cpu_rx_cpu_reason_to_tc_set(i, cpu_reason_to_tc[i]);

    if (system->init_cfg.switching_mode == rdpa_vlan_aware_switching)
    {
        BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED,
            "rdpa_vlan_aware_switching is deprecated, "
            "please set vlan learning and swithching mode per configured bridge\n");
    }

#if defined(BCM63158)
    /* SF2 mapping */
    for (i = RDD_SF2_VPORT_FIRST; i <= RDD_SF2_VPORT_LAST; i++)
        rdd_egress_port_to_broadcom_switch_port_init(i);

    for (i = RDD_SF2_VPORT_FIRST; i <= RDD_SF2_VPORT_LAST; i++)
        rdd_broadcom_switch_ports_mapping_table_config(i);
#endif

    rdd_lookup_ports_mapping_table_init();

    /* Enable congestion control by default */
    rdd_system_congestion_ctrl_enable(1);

    /* Enable clock autogating by default */
#if defined(CONFIG_BCM_XRDP_AUTOGATE)
    /* Enable clock autogating by default */
    auto_gate = 1;
#else
    auto_gate = 0;
#endif
    system_attr_clock_gate_write(NULL, NULL, 0, &auto_gate, 0);
    memset(&accumulative_system_stat, 0, sizeof(rdpa_system_stat_t));
    memset(&accumulative_debug_stat, 0, sizeof(rdpa_debug_stat_t));

#ifdef CONFIG_INGRESS_PBIT_SUPPORT
    RDD_INGRESS_PACKET_BASED_MAPPING_ENTRY_US_WRITE_G(0, RDD_INGRESS_PACKET_BASED_MAPPING_ADDRESS_ARR, 0);
    RDD_INGRESS_PACKET_BASED_MAPPING_ENTRY_DS_WRITE_G(system->cfg.qos_mapping_mode, RDD_INGRESS_PACKET_BASED_MAPPING_ADDRESS_ARR, 0);
#endif

#if defined(RDD_SYSTEM_CONFIGURATION_ENTRY_MCAST_RDC_MAX_IN_FLIGHT_WRITE_G)
    RDD_SYSTEM_CONFIGURATION_ENTRY_MCAST_RDC_MAX_IN_FLIGHT_WRITE_G(system->cfg.mcast_rdc_max_in_flight, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
#endif

#if !defined(RDP_SIM) && !defined(RUNNER_MPM_SUPPORT)
#if !defined(CONFIG_BRCM_QEMU) || defined(CONFIG_BCM_QEMU_SIM)
    bdmf_timer_init(&fpm_isr_timer, _fpm_isr_timer_task, 0);
    rc = bdmf_int_connect(irq_fpm, rdpa_cpu_host, BDMF_IRQF_DISABLED,
                          _fpm_isr_wrapper, "fpm", NULL);
    if (rc)
    {
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed start runner\n");
    }

#if (CHIP_VER >= RDP_GEN_100 && !defined(CONFIG_BCM_QEMU_SIM))
    work_avail = 0;
    init_waitqueue_head(&thread_queue);

    counter_overflow_thread_s = kthread_create(counter_overflow_thread, NULL, "counter_overflow_thread");
    if (counter_overflow_thread_s == NULL)
    {
        return -1;
    }

    wake_up_process(counter_overflow_thread_s);

    rc = bdmf_int_connect(irq_cnpl_cnt_acc, rdpa_cpu_host, BDMF_IRQF_DISABLED,
                          _cnpl_isr_wrapper, "cnpl_cnt_acc", NULL);
    if (rc)
    {
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed start cnpl over flow interrupt\n");
    }

    rc = bdmf_int_connect(irq_cnpl_cnt_cmn_drop, rdpa_cpu_host, BDMF_IRQF_DISABLED,
                          _cnpl_isr_wrapper, "cnpl_drop_cnt_cmn", NULL);
    if (rc)
    {
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed start cnpl over flow interrupt\n");
    }

    rc = bdmf_int_connect(irq_cnpl_cnt_cmn_egr, rdpa_cpu_host, BDMF_IRQF_DISABLED,
                          _cnpl_isr_wrapper, "cnpl_egr_cnt_cmn", NULL);
    if (rc)
    {
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed start cnpl over flow interrupt\n");
    }

    rc = bdmf_int_connect(irq_cnpl_cnt_egr0, rdpa_cpu_host, BDMF_IRQF_DISABLED,
                          _cnpl_isr_wrapper, "cnpl_bbhtx0_egr", NULL);
    if (rc)
    {
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed start cnpl over flow interrupt\n");
    }

     rc = bdmf_int_connect(irq_cnpl_cnt_egr1, rdpa_cpu_host, BDMF_IRQF_DISABLED,
                          _cnpl_isr_wrapper, "cnpl_bbhtx1_egr", NULL);
    if (rc)
    {
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed start cnpl over flow interrupt\n");
    }

    rc = bdmf_int_connect(irq_cnpl_cnt_egr2, rdpa_cpu_host, BDMF_IRQF_DISABLED,
                          _cnpl_isr_wrapper, "cnpl_bbhtx2_egr", NULL);
    if (rc)
    {
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed start cnpl over flow interrupt\n");
    }   

    rc = bdmf_int_connect(irq_cnpl_cnt_ing, rdpa_cpu_host, BDMF_IRQF_DISABLED,
                          _cnpl_isr_wrapper, "cnpl_bbh_rx_ing", NULL);
    if (rc)
    {
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed start cnpl over flow interrupt\n");
    }   

    rc = bdmf_int_connect(irq_natc0_cnt_acc, rdpa_cpu_host, BDMF_IRQF_DISABLED,
                          _cnpl_isr_wrapper, "natc0_cnt_acc", NULL);
    if (rc)
    {
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed start natc0 over flow interrupt\n");
    }   

    rc = bdmf_int_connect(irq_natc1_cnt_acc, rdpa_cpu_host, BDMF_IRQF_DISABLED,
                          _cnpl_isr_wrapper, "natc1_cnt_acc", NULL);
    if (rc)
    {
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed start natc1 over flow interrupt\n");
    }   



#endif
#endif
#endif

#if defined(DEBUG_PRINTS) && !defined(RDP_SIM)
    runner_print_task = create_runner_print_task();
#endif

    bbh_tx_stats_create(mo);

    return 0;
}

#if defined(DEBUG_PRINTS) && !defined(RDP_SIM)
static int runner_print_thread_func(void *thread_data)
{
    /* wake up periodically for every perodicity_ms */
    unsigned long timeout_jiffies = msecs_to_jiffies(rdd_debug_prints_info.perodicity_ms);

    while (!kthread_should_stop())
    {
      rdd_debug_prints_handle();

      /* TODO: handle many prints */
      if (0)
      {
        /* if too many prints */
        yield();
      }
      else
      {
        set_current_state(TASK_INTERRUPTIBLE);
        schedule_timeout(timeout_jiffies);
      }
   }
  return 0;
}

void rdd_debug_prints_start_thread()
{
    if (runner_print_task == NULL)
    {
        runner_print_task = create_runner_print_task();
    }
    else
    {
        bdmf_trace("Runner print task already run\n");
    }
}

void rdd_debug_prints_stop_thread()
{
    if (runner_print_task != NULL)
    {
        kthread_stop(runner_print_task);
        runner_print_task = NULL;
    }
    else
    {
        bdmf_trace("Runner print task already stopped\n");
    }
}

struct task_struct *create_runner_print_task(void)
{
  struct task_struct *tsk;
  /*struct sched_param param;*/


  tsk = kthread_create(runner_print_thread_func, NULL, "runner_print_task");

  if (IS_ERR(tsk))
  {
    bdmf_print("runner_print_task creation failed\n");
    return NULL;
  }

  /*param.sched_priority = BCM_RTPRIO_DATA;*/
  /*sched_setscheduler(tsk, SCHED_RR, &param); */
  wake_up_process(tsk);

  return tsk;
}
#endif

extern uint32_t port_vport_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS];
int system_post_init_wan(rdpa_port_type port_type, rdpa_emac wan_emac, rdpa_speed_type speed)
{
    int rc = 0;
    
#if (defined(TM_C_CODE) && (CHIP_VER < RDP_GEN_100))
    /* Clear PON TM enabled queues table to ensure clean state when switching WAN types */
    rdd_tm_pon_reset_enabled_queues();
#endif

    /* reset bbh ingress_egress counters on init*/

#if CHIP_VER >= RDP_GEN_100
    if ((port_type == rdpa_port_emac) || (port_type == rdpa_port_emac_ae))
#else
    if (port_type == rdpa_port_emac)
#endif
    {
/* CRDP has no BBH_QUEUE_DESCRIPTOR / BBH_TX_*_EGRESS_COUNTER tables to reset: the GSU-to-BBH-TX
 * credit loop is closed in hardware, so there is no host-side counter state to clear here. */
#if (CHIP_VER >= RDP_GEN_62) && (CHIP_VER < RDP_GEN_100)
        rdd_wan_bbh_queue_init_counters(1);
#endif

#if CHIP_VER >= RDP_GEN_100
        if (port_type == rdpa_port_emac_ae)
        {
            rc = system_data_path_init_gbe(EMAC_ID_AE);
        }
        else
#endif
        {
            rc = system_data_path_init_gbe(wan_emac);
        }
    }
#if defined(BCM_DSL_XRDP)
    else if (port_type == rdpa_port_dsl)
        rc = system_data_path_init_dsl();
#endif
    else
    {
        system_attr_clock_gate_write(NULL, NULL, 0, &auto_gate, 0);
#if (CHIP_VER >= RDP_GEN_62) && (CHIP_VER < RDP_GEN_100)
        rdd_wan_bbh_queue_init_counters(0);
#endif
        rc = system_data_path_init_fiber(port_type, speed);
    }

    if (rc)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_INTERNAL, system_object, "Failed system data path init fiber rc=%d\n", rc);

    if (IS_RDPA_WAN_TYPE_GPON(port_type) || IS_RDPA_WAN_TYPE_EPON(port_type))
    {
        bdmf_object_handle mcast_whitelist_class = NULL;

        rc = rdpa_mcast_whitelist_get(&mcast_whitelist_class);
        if (!rc)
        {
            rc = rdpa_mcast_whitelist_lookup_method_set(mcast_whitelist_class, iptv_lookup_method_group_ip_src_ip_vid);
            bdmf_put(mcast_whitelist_class);
        }
    }

    return rc;
}

int system_post_init_port_cfg_switch(m_port_cfg_t port_cfg)
{
    return system_data_path_port_cfg_switch(port_cfg);
}

/*********************************************************************
 * system_read_qm_drop_stat - read QM drop stat and add it to accumulative
 *
 * INPUT PARAMS:
 *     stat - pointer to resulting stat struct
 *
 ********************************************************************/
static int system_read_qm_drop_stat(rdpa_system_stat_t *stat)
{
    drv_qm_drop_cntr_t qm_drop_stat;
    int rc, i;
    rdpa_system_common_stat_t *accumulative_stat;
    uint32_t drop_packets_norm = 0, drop_packets_excl = 0;
#if CHIP_VER < RDP_GEN_100
    uint16_t normal_queue_id, exclusive_queue_id;
#endif
    accumulative_stat = &accumulative_system_stat.common;
    /* 1. read qm statistics from HW */
    rc = drv_qm_drop_stat_get(&qm_drop_stat);

#if CHIP_VER < RDP_GEN_100
#if !defined(CONFIG_CPU_RX_FROM_XPM)
    normal_queue_id = QM_QUEUE_CPU_RX_COPY_NORMAL;
    exclusive_queue_id = QM_QUEUE_CPU_RX_COPY_EXCLUSIVE;
#else
    normal_queue_id = QM_QUEUE_CPU_RX_NORMAL;
    exclusive_queue_id = QM_QUEUE_CPU_RX_EXCLUSIVE;
#endif
    rc = rc ? rc : ag_drv_qm_drop_counter_get(normal_queue_id * 2, &(drop_packets_norm));
    rc = rc ? rc : ag_drv_qm_drop_counter_get(exclusive_queue_id * 2, &(drop_packets_excl));
#else
    /* TODO Redwood correct counter read action */
#endif
    if (rc)
    {
        BDMF_TRACE_ERR("Failed to read QM drop statistics, rc: %d\n", rc);
        memset(&qm_drop_stat, 0, sizeof(qm_drop_stat)); /* in case of error will return */
    }                                                   /* last known good accumulative stats*/

    /* 2. update system common stats */
    rdpa_common_update_cntr_results_uint32(&stat->common.qm_wred_drop, &accumulative_stat->qm_wred_drop, qm_drop_stat.qm_wred_drop);

#if CHIP_VER >= RDP_GEN_62
    rdpa_common_update_cntr_results_uint32(&stat->common.aqm_drop, &accumulative_stat->aqm_drop, qm_drop_stat.aqm_drop);
#endif

    rdpa_common_update_cntr_results_uint32(&stat->common.qm_fpm_cong, &accumulative_stat->qm_fpm_cong, qm_drop_stat.qm_fpm_cong_drop);

    for (i = 0; i < NUM_OF_FPM_UG; i++)
    {
        rdpa_common_update_cntr_results_uint32(&stat->common.qm_fpm_grp_drop[i], &accumulative_stat->qm_fpm_grp_drop[i], qm_drop_stat.qm_fpm_grp_drop[i]);
    }

    for (i = 0; i < NUM_OF_FPM_POOLS; i++)
    {
        rdpa_common_update_cntr_results_uint32(&stat->common.qm_fpm_cong_pool_drop[i], &accumulative_stat->qm_fpm_cong_pool_drop[i], qm_drop_stat.qm_fpm_prefetch_drop[i]);
    }

    rdpa_common_update_cntr_results_uint32(&stat->common.qm_ddr_pd_cong_drop, &accumulative_stat->qm_ddr_pd_cong_drop, qm_drop_stat.qm_ddr_pd_cong_drop);

    rdpa_common_update_cntr_results_uint32(&stat->common.qm_ddr_byte_cong_drop, &accumulative_stat->qm_ddr_byte_cong_drop, qm_drop_stat.qm_ddr_byte_cong_drop);

    rdpa_common_update_cntr_results_uint32(&stat->common.qm_pd_cong_drop, &accumulative_stat->qm_pd_cong_drop, qm_drop_stat.qm_pd_cong_drop);

    rdpa_common_update_cntr_results_uint32(&stat->common.qm_psram_egress_cong, &accumulative_stat->qm_psram_egress_cong, qm_drop_stat.qm_psram_egress_cong_drop);

    rdpa_common_update_cntr_results_uint32(&stat->common.cpu_rx_qm_queue_drop_norm, &accumulative_stat->cpu_rx_qm_queue_drop_norm, drop_packets_norm);

    rdpa_common_update_cntr_results_uint32(&stat->common.cpu_rx_qm_queue_drop_excl, &accumulative_stat->cpu_rx_qm_queue_drop_excl, drop_packets_excl);

    return rc;
}

/* US drop statistics */
struct bdmf_aggr_type system_us_stat_type =
{
    .name = "system_us_stat", .struct_name = "rdpa_system_us_stat_t",
    .help = "System US Drop Statistics", .extra_flags = BDMF_ATTR_UNSIGNED,
    .size = sizeof(rdpa_system_us_stat_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "protocol_us_ipv4_drop", .help = "IPV4 protocol filter drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_us_stat_t, protocol_us_ipv4)
        },
        { .name = "protocol_us_ipv6_drop", .help = "IPV6 protocol filter drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_us_stat_t, protocol_us_ipv6)
        },
        { .name = "protocol_us_pppoe_drop", .help = "PPPOE protocol filter drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_us_stat_t, protocol_us_pppoe)
        },
        { .name = "protocol_us_non_ip_drop", .help = "None IP protocol filter drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_us_stat_t, protocol_us_non_ip)
        },
        { .name = "mirror_us_no_sbpm_drop", .help = "RX Mirroring: No SBPM drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_us_stat_t, mirror_us_no_sbpm)
        },
        { .name = "mirror_us_no_dispatch_drop", .help = "RX Mirroring: No dispatcher token drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_us_stat_t, mirror_us_no_dispatch_token)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_us_stat_type);

/* DS drop statistics */
struct bdmf_aggr_type system_ds_stat_type =
{
    .name = "system_ds_stat", .struct_name = "rdpa_system_ds_stat_t",
    .help = "System DS Drop Statistics", .extra_flags = BDMF_ATTR_UNSIGNED,
    .size = sizeof(rdpa_system_ds_stat_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "protocol_ds_ipv4_drop", .help = "IPV4 protocol filter drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_ds_stat_t, protocol_ds_ipv4)
        },
        { .name = "protocol_ds_ipv6_drop", .help = "IPV6 protocol filter drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_ds_stat_t, protocol_ds_ipv6)
        },
        { .name = "protocol_ds_pppoe_drop", .help = "PPPOE protocol filter drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_ds_stat_t, protocol_ds_pppoe)
        },
        { .name = "protocol_ds_non_ip_drop", .help = "None IP protocol filter drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_ds_stat_t, protocol_ds_non_ip)
        },
        { .name = "mirror_ds_no_sbpm_drop", .help = "RX Mirroring: No SBPM drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_ds_stat_t, mirror_ds_no_sbpm)
        },
        { .name = "mirror_ds_no_dispatch_drop", .help = "RX Mirroring: No dispatcher token drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_ds_stat_t, mirror_ds_no_dispatch_token)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_ds_stat_type);

/* Common drop statistics */
struct bdmf_aggr_type system_common_stat_type =
{
    .name = "system_common_stat", .struct_name = "rdpa_system_common_stat_t",
    .help = "System Drop Statistics", .extra_flags = BDMF_ATTR_UNSIGNED,
    .size = sizeof(rdpa_system_common_stat_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "connection_action_drop", .help = "Connection Action Drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, connection_action)
        },
        { .name = "cpu_rx_ring_congestion_drop", .help = "CPU RX Feed Ring congestion drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, cpu_rx_ring_congestion)
        },
        { .name = "cpu_rx_qm_queue_drop_norm", .help = "CPU RX QM normal queue congestion drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, cpu_rx_qm_queue_drop_norm)
        },
        { .name = "cpu_rx_qm_queue_drop_excl", .help = "CPU RX QM exclusive queue congestion drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, cpu_rx_qm_queue_drop_excl)
        },
        { .name = "cpu_recycle_ring_congestion_drop", .help = "CPU Recycle Ring congestion", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, cpu_recycle_ring_congestion)
        },
        { .name = "cpu_tx_copy_no_fpm_drop", .help = "Drop due no FPM when CPU TX copy",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, cpu_tx_copy_no_fpm)
        },
        { .name = "cpu_tx_copy_no_sbpm_drop", .help = "Drop due no SBPM when CPU TX copy",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, cpu_tx_copy_no_sbpm)
        },
        { .name = "eth_flow_drop_action_drop", .help = "Drop due flow drop action",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, flow_drop_action)
        },
        { .name = "rx_mirror_cpu_mcast_exception_drop", .help = "Drop due RX mirroring or CPU/WLAN Multicast exception",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, rx_mirror_cpu_mcast_exception)
        },
        { .name = "cpu_rx_meter_drop", .help = "Counts total cpu rx meters drops",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, cpu_rx_meter_drop)
        },
        { .name = "ingress_resources_congestion_drop", .help = "Drop due resources ingress congestion",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, ingress_resources_congestion)
        },
        { .name = "egress_resources_congestion_drop", .help = "Drop due resources egress congestion",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, egress_resources_congestion)
        },
        { .name = "ingress_isolation_drop", .help = "Drop due resources ingress congestion",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, ingress_isolation_drop)
        },
        { .name = "disabled_tx_flow_drop", .help = "TX flow is not defined",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, disabled_tx_flow)
        },
        { .name = "cpu_rx_tc_to_rxq_map_drop", .help = "CPU RX TC to RXQ map drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, cpu_rx_tc_to_rxq_map)
        },
        { .name = "map_vport_to_CPU_ring_fail_drop", .help = "CPU RX vport to CPU object map drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, cpu_rx_vport_to_cpu_obj_map)
        },
        { .name = "da_lookup_miss_drop", .help = "Bridge ARL miss on DA MAC lookup drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, da_lookup_miss)
        },
        { .name = "sa_lookup_miss_drop", .help = "Bridge ARL miss on SA MAC lookup drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, sa_lookup_miss)
        },
        { .name = "bridge_fw_eligability_drop", .help = "Ingress and egress ports don't belong to the same bridge",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, bridge_fw_eligability)
        },
        { .name = "da_lookup_match_drop", .help = "DA lookup miss no matched entry drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, da_lookup_match_drop)
        },
        { .name = "sa_lookup_match_drop", .help = "SA lookup miss no matched entry drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, sa_lookup_match_drop)
        },
        { .name = "cpu_tx_disabled_q_drop", .help = "Drop due to disabled queue",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, cpu_tx_disabled_q_drop)
        },
        { .name = "ingress_rate_limit_drop", .help = "drop if ingress rate limit exceeded on emac port",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, ingress_rate_limit_drop)
        },
        { .name = "loopback_drop", .help = "drop packets in flow which are not loopbacked ",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, loopback_drop)
        },
        { .name = "undefined_queue_drop", .help = "drop flow control on emac port",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, undefined_queue_drop)
        },
        { .name = "qm_wred_drop", .help = "drops from all queues due to WRED",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, qm_wred_drop)
        },
        { .name = "qm_fpm_cong_pool0_drop", .help = "FPM pool priority thresholds violation, pool size x1",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_system_common_stat_t, qm_fpm_cong_pool_drop),
        },
        { .name = "qm_fpm_cong_pool1_drop", .help = "FPM pool priority thresholds violation, pool size x2",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_cong_pool_drop) + sizeof(uint32_t)),
        },
        { .name = "qm_fpm_cong_pool2_drop", .help = "FPM pool priority thresholds violation, pool size x4",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_cong_pool_drop) + 2 * sizeof(uint32_t)),
        },
        { .name = "qm_fpm_cong_pool3_drop", .help = "FPM pool priority thresholds violation, pool size x8",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_cong_pool_drop) + 3 * sizeof(uint32_t)),
        },
        { .name = "qm_fpm_cong_drop", .help = "Drop due to FPM congestion",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, qm_fpm_cong)
        },
#if (CHIP_VER >= RDP_GEN_62)
        { .name = "qm_bufmng_cnt0_drop", .help = "FPM bufmng drop cnt 0",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop)
        },
        { .name = "qm_bufmng_cnt1_drop", .help = "FPM bufmng drop cnt 1",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt2_drop", .help = "FPM bufmng drop cnt 2",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 2 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt3_drop", .help = "FPM bufmng drop cnt 3",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 3 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt4_drop", .help = "FPM bufmng drop cnt 4",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 4 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt5_drop", .help = "FPM bufmng drop cnt 5",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 5 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt6_drop", .help = "FPM bufmng drop cnt 6",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 6 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt7_drop", .help = "FPM bufmng drop cnt 7",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 7 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt8_drop", .help = "FPM bufmng drop cnt 8",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 8 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt9_drop", .help = "FPM bufmng drop cnt 9",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 9 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt10_drop", .help = "FPM bufmng drop cnt 10",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 10 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt11_drop", .help = "FPM bufmng drop cnt 11",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 11 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt12_drop", .help = "FPM bufmng drop cnt 12",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 12 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt13_drop", .help = "FPM bufmng drop cnt 13",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 13 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt14_drop", .help = "FPM bufmng drop cnt 14",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 14 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt15_drop", .help = "FPM bufmng drop cnt 15",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 15 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt16_drop", .help = "FPM bufmng drop cnt 16",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 16 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt17_drop", .help = "FPM bufmng drop cnt 17",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 17 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt18_drop", .help = "FPM bufmng drop cnt 18",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 18 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt19_drop", .help = "FPM bufmng drop cnt 19",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 19 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt20_drop", .help = "FPM bufmng drop cnt 20",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 20 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt21_drop", .help = "FPM bufmng drop cnt 21",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 21 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt22_drop", .help = "FPM bufmng drop cnt 22",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 22 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt23_drop", .help = "FPM bufmng drop cnt 23",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 23 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt24_drop", .help = "FPM bufmng drop cnt 24",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 24 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt25_drop", .help = "FPM bufmng drop cnt 25",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 25 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt26_drop", .help = "FPM bufmng drop cnt 26",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 26 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt27_drop", .help = "FPM bufmng drop cnt 27",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 27 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt28_drop", .help = "FPM bufmng drop cnt 28",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 28 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt29_drop", .help = "FPM bufmng drop cnt 29",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 29 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt30_drop", .help = "FPM bufmng drop cnt 30",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 30 * sizeof(uint32_t))
        },
        { .name = "qm_bufmng_cnt31_drop", .help = "FPM bufmng drop cnt 31",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 31 * sizeof(uint32_t))
        },
#else
        { .name = "qm_fpm_grp0_drop", .help = "FPM user group priority threshold violation. user group 0",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop)
        },
        { .name = "qm_fpm_grp1_drop", .help = "FPM user group priority threshold violation. user group 1",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + sizeof(uint32_t))
        },
        { .name = "qm_fpm_grp2_drop", .help = "FPM user group priority threshold violation. user group 2",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 2 * sizeof(uint32_t))
        },
        { .name = "qm_fpm_grp3_drop", .help = "FPM user group priority threshold violation. user group 3",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = (offsetof(rdpa_system_common_stat_t, qm_fpm_grp_drop) + 3 * sizeof(uint32_t))
        },
#endif
        { .name = "qm_ddr_pd_cong_drop", .help = "Drop due to DDR PD congestion",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, qm_ddr_pd_cong_drop)
        },
        { .name = "qm_ddr_byte_cong_drop", .help = "Drop due to DDR Byte congestion",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, qm_ddr_byte_cong_drop)
        },
        { .name = "qm_pd_cong_drop", .help = "Drop due to PD congestion",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, qm_pd_cong_drop)
        },
        { .name = "qm_psram_egress_cong_drop", .help = "PSSRAM egress congestion drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, qm_psram_egress_cong)
        },
#if defined(BCM_PON_XRDP) || defined(RDP_UFC)
        { .name = "tx_mirroring_drop_no_credit", .help = "TX mirrored packet drop no credit",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, tx_mirroring_drop_no_credit)
        },
        { .name = "tx_mirroring_drop_sbpm", .help = "TX mirrored packet drop SBPM",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, tx_mirroring_drop_sbpm)
        },
        { .name = "tx_mirroring_drop_abs", .help = "TX mirrored packet drop ABS",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, tx_mirroring_drop_abs)
        },
        { .name = "tx_mirroring_drop_no_res", .help = "TX mirrored packet drop no resources",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, tx_mirroring_drop_no_res)
        },
#endif
#if !defined(BCM_DSL_XRDP)
        { .name = "tunnel_no_sbpm_drop", .help = "Drop tunnel US packet due to no SBPM",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, tunnel_no_sbpm_drop)
        },

#endif
        { .name = "cpu_tx_ingress_packets", .help = "Total packets sent to runner via CPU Tx ingress method ",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, cpu_tx_ingress_packets)
        },
        { .name = "cpu_tx_egress_packets", .help = "Total packets sent to runner via CPU Tx egress method ",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, cpu_tx_egress_packets)
        },
#if !defined(BCM_DSL_XRDP)
        { .name = "flush_egress_queue_packets", .help = "Total packets which were flushed from egress_queue by driver",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, flush_egress_queue_packets)
        },
#if defined(BUFFER_CONGESTION_MGT) 
        { .name = "fw_flush_bcm_packets", .help = "Total packets which were flushed from egress_queue by Buffer Congestion Management",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, fw_flush_bcm_packets)
        },
#endif
#if defined(XRDP_FLUSH_STALE_PACKETS) || (CHIP_VER >= RDP_GEN_100)
        { .name = "fw_flush_stale_packets", .help = "Total packets which were flushed from egress_queue because they were stale",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, fw_flush_stale_packets)
        },
#endif
#endif
#if (CHIP_VER < RDP_GEN_60)
        { .name = "mcast_fpm_to_sbpm_drop", .help = "Multicast drop due to lack of SBPMs",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, mcast_fpm_to_sbpm_drop)
        },
#endif

        { .name = "aqm_drop", .help = "Total PDs dropped by AQM",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, aqm_drop)
        },
        { .name = "dos_attack_drop", .help = "DOS Attack Packet dropped",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, dos_attack_drop)
        },
#if defined(RDP_UFC)
        { .name = "rx_error_drop", .help = "drop packets due to error in packet ",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, rx_error_drop)
        },
        { .name = "packet_modify_drop", .help = "drop packets due to failure in acceleration packet modify ",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, packet_modify_drop)
        },
        { .name = "padding_short_packet_drop", .help = "Drop packet due to sbpm alloc failure for padding short packet ",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, padding_short_packet_drop)
        },
        { .name = "tx_mirroring_exception", .help = "tx mirroring exception condition drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, tx_mirroring_exception)
        },
        { .name = "red_policer_drop", .help = "Drop by red policer",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, red_policer_drop)
        },
        { .name = "flood_client_flow_miss", .help = "Flood client flow miss",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, flood_client_flow_miss)
        },
        { .name = "flood_exception_drop", .help = "Flood exception drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, flood_exception_drop)
        },
        { .name = "mc_flood_rdc_drop", .help = "Multicast/Flooding drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, mc_flood_rdc_drop)
        },
#endif
#if CHIP_VER >= RDP_GEN_100
        { .name = "cpu_tx_fpm_ingress_drop", .help = "Drop unsupported CPU TX ingress packet in cpu_tx_fpm",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_common_stat_t, cpu_tx_fpm_ingress_drop)
        },
#endif
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_common_stat_type);

/* DOS Attack drop statistics */
struct bdmf_aggr_type system_dos_attack_stat_type =
{
    .name = "system_dos_attack_stat", .struct_name = "rdpa_system_dos_attack_stat_t",
    .help = "Dos Attack Statistics", .extra_flags = BDMF_ATTR_UNSIGNED,
    .size = sizeof(rdpa_system_dos_attack_stat_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "dos_attack_mac_sa_eq_da", .help = "DOS Attack MAC_SA_EQ_DA Detected", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_dos_attack_stat_t, dos_attack_mac_sa_eq_da)
        },
        { .name = "dos_attack_ip_land", .help = "DOS Attack MAC_Spoof Detected", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_dos_attack_stat_t, dos_attack_ip_land)
        },
        { .name = "dos_attack_tcp_blat", .help = "DOS Attack MAC_Spoof Detected", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_dos_attack_stat_t, dos_attack_tcp_blat)
        },
        { .name = "dos_attack_udp_blat", .help = "DOS Attack MAC_Spoof Detected", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_dos_attack_stat_t, dos_attack_udp_blat)
        },
        { .name = "dos_attack_tcp_nullscan", .help = "DOS Attack MAC_Spoof Detected", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_dos_attack_stat_t, dos_attack_tcp_nullscan)
        },
        { .name = "dos_attack_tcp_xmasscan", .help = "DOS Attack MAC_Spoof Detected", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_dos_attack_stat_t, dos_attack_tcp_xmasscan)
        },
        { .name = "dos_attack_tcp_synfinscan", .help = "DOS Attack MAC_Spoof Detected", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_dos_attack_stat_t, dos_attack_tcp_synfinscan)
        },
        { .name = "dos_attack_tcp_synerror", .help = "DOS Attack MAC_Spoof Detected", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_dos_attack_stat_t, dos_attack_tcp_synerror)
        },
        { .name = "dos_attack_tcp_shorthdr", .help = "DOS Attack MAC_Spoof Detected", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_dos_attack_stat_t, dos_attack_tcp_shorthdr)
        },
        { .name = "dos_attack_tcp_fragerror", .help = "DOS Attack MAC_Spoof Detected", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_dos_attack_stat_t, dos_attack_tcp_fragerror)
        },
        { .name = "dos_attack_icmpv4_fragment", .help = "DOS Attack MAC_Spoof Detected", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_dos_attack_stat_t, dos_attack_icmpv4_fragment)
        },
        { .name = "dos_attack_icmpv6_fragment", .help = "DOS Attack MAC_Spoof Detected", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_dos_attack_stat_t, dos_attack_icmpv6_fragment)
        },
        { .name = "dos_attack_icmpv4_longping", .help = "DOS Attack MAC_Spoof Detected", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_dos_attack_stat_t, dos_attack_icmpv4_longping)
        },
        { .name = "dos_attack_icmpv6_longping", .help = "DOS Attack MAC_Spoof Detected", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_dos_attack_stat_t, dos_attack_icmpv6_longping)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_dos_attack_stat_type);

typedef enum
{
    system_us_cntr,
    system_ds_cntr,
    system_common_cntr,
    system_debug_cntr,
#if defined(RDP_PARSER_DOS_ATTACK_DETECT_ENABLE)
    system_dos_attack_cntr,
#endif
    system_last_element
} system_cntr_type_enum_t;

typedef struct
{
    uint32_t counter_id;
    uint32_t offset;
    system_cntr_type_enum_t type;
} rdpa_cntrs_and_offsets_t;

static rdpa_cntrs_and_offsets_t stat_cntrs_and_offsets[] =
{
    {COUNTER_CPU_RX_FEED_RING_CONGESTION, offsetof(rdpa_system_common_stat_t, cpu_rx_ring_congestion), system_common_cntr},
    {COUNTER_CPU_RECYCLE_RING_CONGESTION, offsetof(rdpa_system_common_stat_t, cpu_recycle_ring_congestion), system_common_cntr},
    {COUNTER_CPU_TX_COPY_NO_FPM, offsetof(rdpa_system_common_stat_t, cpu_tx_copy_no_fpm), system_common_cntr},
    {COUNTER_CPU_TX_COPY_NO_SBPM, offsetof(rdpa_system_common_stat_t, cpu_tx_copy_no_sbpm), system_common_cntr},
    {COUNTER_ETHERNET_FLOW_DROP_ACTION, offsetof(rdpa_system_common_stat_t, flow_drop_action), system_common_cntr},
#if !defined(RDP_UFC)
    {COUNTER_DROP_CONNECTION_ACTION_DROP_ID, offsetof(rdpa_system_common_stat_t, connection_action), system_common_cntr},
    {COUNTER_SBPM_ALLOC_EXCEPTION_DROP, offsetof(rdpa_system_common_stat_t, rx_mirror_cpu_mcast_exception), system_common_cntr},
    {COUNTER_INGRESS_ISOLATION_DROP, offsetof(rdpa_system_common_stat_t, ingress_isolation_drop), system_common_cntr},
    {COUNTER_DA_LKP_MISS_DROP, offsetof(rdpa_system_common_stat_t, da_lookup_miss), system_common_cntr},
    {COUNTER_SA_LKP_MISS_DROP, offsetof(rdpa_system_common_stat_t, sa_lookup_miss), system_common_cntr},
    {COUNTER_BRIDGE_FW_ELIGABILITY_DROP, offsetof(rdpa_system_common_stat_t, bridge_fw_eligability), system_common_cntr},
    {COUNTER_DA_LKP_MATCH_DROP, offsetof(rdpa_system_common_stat_t, da_lookup_match_drop), system_common_cntr},
    {COUNTER_SA_LKP_MATCH_DROP, offsetof(rdpa_system_common_stat_t, sa_lookup_match_drop), system_common_cntr},
#endif
    {COUNTER_DROP_RESOURCE_CONGESTION_INGRESS, offsetof(rdpa_system_common_stat_t, ingress_resources_congestion), system_common_cntr},
    {COUNTER_DROP_RESOURCE_CONGESTION_EGRESS, offsetof(rdpa_system_common_stat_t, egress_resources_congestion), system_common_cntr},
    {COUNTER_DISABLED_TX_FLOW_DROP, offsetof(rdpa_system_common_stat_t, disabled_tx_flow), system_common_cntr},
    {COUNTER_CPU_RX_TC_TO_RXQ_MAP_DROP, offsetof(rdpa_system_common_stat_t, cpu_rx_tc_to_rxq_map), system_common_cntr},
    {COUNTER_CPU_RX_METER_DROP, offsetof(rdpa_system_common_stat_t, cpu_rx_meter_drop), system_common_cntr},
    {COUNTER_CPU_RX_VPORT_TO_CPU_OBJ_MAP_DROP, offsetof(rdpa_system_common_stat_t, cpu_rx_vport_to_cpu_obj_map), system_common_cntr},
    {COUNTER_CPU_TX_DISABLED_QUEUE_DROP, offsetof(rdpa_system_common_stat_t, cpu_tx_disabled_q_drop), system_common_cntr},
#if !defined(BCM_DSL_XRDP)
    /* ingress rate-limiter drop counter is used on RDP_UFC too (EMAC ingress
       flow control), so expose it for UFC as well - not only !RDP_UFC. */
    {COUNTER_INGRESS_RATE_LIMIT_DROP, offsetof(rdpa_system_common_stat_t, ingress_rate_limit_drop), system_common_cntr},
#if !defined(RDP_UFC)
    {COUNTER_LOOPBACK_DROP, offsetof(rdpa_system_common_stat_t, loopback_drop), system_common_cntr},
    {COUNTER_UNDEFINED_QUEUE_DROP, offsetof(rdpa_system_common_stat_t, undefined_queue_drop), system_common_cntr},
    {COUNTER_TUNNEL_NO_SBPM_DROP, offsetof(rdpa_system_common_stat_t, tunnel_no_sbpm_drop), system_common_cntr},
#endif
#endif
#if defined(BCM_PON_XRDP) || defined(RDP_UFC)
    {COUNTER_TX_MIRROR_DROP_NO_CREDIT, offsetof(rdpa_system_common_stat_t, tx_mirroring_drop_no_credit), system_common_cntr},
    {COUNTER_TX_MIRROR_DROP_SBPM, offsetof(rdpa_system_common_stat_t, tx_mirroring_drop_sbpm), system_common_cntr},
    {COUNTER_TX_MIRROR_DROP_ABS, offsetof(rdpa_system_common_stat_t, tx_mirroring_drop_abs), system_common_cntr},
#if CHIP_VER >= RDP_GEN_62
    {COUNTER_TX_MIRROR_DROP_NO_RES, offsetof(rdpa_system_common_stat_t, tx_mirroring_drop_no_res), system_common_cntr},
#endif
#endif
#if defined(RDP_UFC)
    {COUNTER_TX_MIRROR_EXCEPTION, offsetof(rdpa_system_common_stat_t, tx_mirroring_exception), system_common_cntr},
    {COUNTER_POLICER_RED_COLOR_DROP, offsetof(rdpa_system_common_stat_t, red_policer_drop), system_common_cntr},
    {COUNTER_RX_ERROR_DROP, offsetof(rdpa_system_common_stat_t, rx_error_drop), system_common_cntr},
    {COUNTER_PACKET_MODIFY_DROP, offsetof(rdpa_system_common_stat_t, packet_modify_drop), system_common_cntr},
    {COUNTER_PADDING_SHORT_PACKET_DROP, offsetof(rdpa_system_common_stat_t, padding_short_packet_drop), system_common_cntr},
#else
    {COUNTER_DIS_PROTO_DS_IPV4, offsetof(rdpa_system_ds_stat_t, protocol_ds_ipv4), system_ds_cntr},
    {COUNTER_DIS_PROTO_US_IPV4, offsetof(rdpa_system_us_stat_t, protocol_us_ipv4), system_us_cntr},
    {COUNTER_DIS_PROTO_US_IPV6, offsetof(rdpa_system_us_stat_t, protocol_us_ipv6), system_us_cntr},
    {COUNTER_DIS_PROTO_US_PPPOE, offsetof(rdpa_system_us_stat_t, protocol_us_pppoe), system_us_cntr},
    {COUNTER_DIS_PROTO_US_NON_IP, offsetof(rdpa_system_us_stat_t, protocol_us_non_ip), system_us_cntr},
    {COUNTER_DIS_PROTO_DS_IPV6, offsetof(rdpa_system_ds_stat_t, protocol_ds_ipv6), system_ds_cntr},
    {COUNTER_DIS_PROTO_DS_PPPOE, offsetof(rdpa_system_ds_stat_t, protocol_ds_pppoe), system_ds_cntr},
    {COUNTER_DIS_PROTO_DS_NON_IP, offsetof(rdpa_system_ds_stat_t, protocol_ds_non_ip), system_ds_cntr},
#endif
    {COUNTER_CPU_TX_INGRESS, offsetof(rdpa_system_common_stat_t, cpu_tx_ingress_packets), system_common_cntr},
    {COUNTER_CPU_TX_EGRESS, offsetof(rdpa_system_common_stat_t, cpu_tx_egress_packets), system_common_cntr},
#if !defined(BCM_DSL_XRDP)
    {COUNTER_FLUSH_EGRESS_QUEUE, offsetof(rdpa_system_common_stat_t, flush_egress_queue_packets), system_common_cntr},
#if defined(BUFFER_CONGESTION_MGT)
    {COUNTER_FW_FLUSH_BCM_EGRESS_QUEUE, offsetof(rdpa_system_common_stat_t, fw_flush_bcm_packets), system_common_cntr},
#endif
#if defined(XRDP_FLUSH_STALE_PACKETS)  || (CHIP_VER >= RDP_GEN_100)
    {COUNTER_FW_FLUSH_STALE_EGRESS_QUEUE, offsetof(rdpa_system_common_stat_t, fw_flush_stale_packets), system_common_cntr},
#endif
#endif
    {COUNTER_US_MIRROR_NO_SBPM_DROP, offsetof(rdpa_system_us_stat_t, mirror_us_no_sbpm), system_us_cntr},
    {COUNTER_US_MIRROR_NO_TOKEN_DROP, offsetof(rdpa_system_us_stat_t, mirror_us_no_dispatch_token), system_us_cntr},
    {COUNTER_DS_MIRROR_NO_SBPM_DROP, offsetof(rdpa_system_ds_stat_t, mirror_ds_no_sbpm), system_ds_cntr},
    {COUNTER_DS_MIRROR_NO_TOKEN_DROP, offsetof(rdpa_system_ds_stat_t, mirror_ds_no_dispatch_token), system_ds_cntr},
#if defined(RDP_PARSER_DOS_ATTACK_DETECT_ENABLE)
    {COUNTER_DOS_ATTACK_DROP, offsetof(rdpa_system_common_stat_t, dos_attack_drop), system_common_cntr},
    {COUNTER_DOS_ATTACK_MAC_SA_EQ_DA, offsetof(rdpa_system_dos_attack_stat_t, dos_attack_mac_sa_eq_da), system_dos_attack_cntr},
    {COUNTER_DOS_ATTACK_IP_LAND, offsetof(rdpa_system_dos_attack_stat_t, dos_attack_ip_land), system_dos_attack_cntr},
    {COUNTER_DOS_ATTACK_TCP_BLAT, offsetof(rdpa_system_dos_attack_stat_t, dos_attack_tcp_blat), system_dos_attack_cntr},
    {COUNTER_DOS_ATTACK_UDP_BLAT, offsetof(rdpa_system_dos_attack_stat_t, dos_attack_udp_blat), system_dos_attack_cntr},
    {COUNTER_DOS_ATTACK_TCP_NULLSCAN, offsetof(rdpa_system_dos_attack_stat_t, dos_attack_tcp_nullscan), system_dos_attack_cntr},
    {COUNTER_DOS_ATTACK_TCP_XMASSCAN, offsetof(rdpa_system_dos_attack_stat_t, dos_attack_tcp_xmasscan), system_dos_attack_cntr},
    {COUNTER_DOS_ATTACK_TCP_SYNFINSCAN, offsetof(rdpa_system_dos_attack_stat_t, dos_attack_tcp_synfinscan), system_dos_attack_cntr},
    {COUNTER_DOS_ATTACK_TCP_SYNERROR, offsetof(rdpa_system_dos_attack_stat_t, dos_attack_tcp_synerror), system_dos_attack_cntr},
    {COUNTER_DOS_ATTACK_TCP_SHORTHDR, offsetof(rdpa_system_dos_attack_stat_t, dos_attack_tcp_shorthdr), system_dos_attack_cntr},
    {COUNTER_DOS_ATTACK_TCP_FRAGERROR, offsetof(rdpa_system_dos_attack_stat_t, dos_attack_tcp_fragerror), system_dos_attack_cntr},
    {COUNTER_DOS_ATTACK_ICMPV4_FRAGMENT, offsetof(rdpa_system_dos_attack_stat_t, dos_attack_icmpv4_fragment), system_dos_attack_cntr},
    {COUNTER_DOS_ATTACK_ICMPV6_FRAGMENT, offsetof(rdpa_system_dos_attack_stat_t, dos_attack_icmpv6_fragment), system_dos_attack_cntr},
    {COUNTER_DOS_ATTACK_ICMPV4_LONGPING, offsetof(rdpa_system_dos_attack_stat_t, dos_attack_icmpv4_longping), system_dos_attack_cntr},
    {COUNTER_DOS_ATTACK_ICMPV6_LONGPING, offsetof(rdpa_system_dos_attack_stat_t, dos_attack_icmpv6_longping), system_dos_attack_cntr},
#endif
#if (CHIP_VER < RDP_GEN_60)
    {COUNTER_MCAST_FPM_TO_SBPM_DROP, offsetof(rdpa_system_common_stat_t, mcast_fpm_to_sbpm_drop), system_common_cntr},
#endif
#if defined(RDP_UFC)
    {COUNTER_FC_FLOOD_CLIENT_FLOW_MISS, offsetof(rdpa_system_common_stat_t, flood_client_flow_miss), system_common_cntr},
    {COUNTER_FC_FLOOD_EXCEPTION_DROP, offsetof(rdpa_system_common_stat_t, flood_exception_drop), system_common_cntr},
    {COUNTER_MC_FLOOD_RDC_DROP, offsetof(rdpa_system_common_stat_t, mc_flood_rdc_drop), system_common_cntr},
#endif
#if defined(CONFIG_CRDP)
    {COUNTER_CPU_TX_FPM_INGRESS_DROP, offsetof(rdpa_system_common_stat_t, cpu_tx_fpm_ingress_drop), system_common_cntr},
#endif
#if CHIP_VER < RDP_GEN_62
    {COUNTER_AQM_DROP, offsetof(rdpa_system_common_stat_t, aqm_drop), system_common_cntr},
#endif
    {0, 0, system_last_element}
};

static inline int single_cntr_get_and_update_stat(uint32_t counter_id, void *val, uint32_t offset_in_struct, system_cntr_type_enum_t system_type)
{
    uint16_t cntr_val_16bit;
    uint32_t cntr_result;
    rdpa_system_stat_t *stat;
    int rc;

    rc = drv_cntr_various_counter_get(counter_id, &cntr_val_16bit);

    if (rc)
        return rc;
#if !defined(BCM_DSL_XRDP) && (CHIP_VER < RDP_GEN_100)
    if (counter_id == COUNTER_FLUSH_EGRESS_QUEUE)
    {
        cntr_val_16bit += flush_queues_global_clear_on_read_counter;
        flush_queues_global_clear_on_read_counter = 0;
    }
#endif

    cntr_result = (uint32_t)cntr_val_16bit;

    if (system_type == system_common_cntr)
    {
        stat = (rdpa_system_stat_t *)val;
        rdpa_common_update_cntr_results_uint32_offset(&(stat->common), &accumulative_system_stat.common, offset_in_struct,
                                                      sizeof(rdpa_system_common_stat_t), cntr_result);
    }
    else if (system_type == system_us_cntr)
    {
        stat = (rdpa_system_stat_t *)val;
        rdpa_common_update_cntr_results_uint32_offset(&(stat->us), &accumulative_system_stat.us, offset_in_struct, sizeof(rdpa_system_us_stat_t), cntr_result);
    }
    else if (system_type == system_ds_cntr)
    {
        stat = (rdpa_system_stat_t *)val;
        rdpa_common_update_cntr_results_uint32_offset(&(stat->ds), &accumulative_system_stat.ds, offset_in_struct, sizeof(rdpa_system_ds_stat_t), cntr_result);
    }
    else if (system_type == system_debug_cntr)
    {
        rdpa_common_update_cntr_results_uint32_offset(val, &accumulative_debug_stat, offset_in_struct, sizeof(rdpa_debug_stat_t), cntr_result);
    }
#if defined(RDP_PARSER_DOS_ATTACK_DETECT_ENABLE)
    else if (system_type == system_dos_attack_cntr)
    {
        stat = (rdpa_system_stat_t *)val;
        rdpa_common_update_cntr_results_uint32_offset(&(stat->dos_attack), &accumulative_system_stat.dos_attack, offset_in_struct,
                                               sizeof(rdpa_system_dos_attack_stat_t), cntr_result);
    }
#endif
    else
    {
        rc = BDMF_ERR_PARM;
    }

    return rc;
}

int system_attr_ingress_drop_read(void *val, uint32_t size)
{
    int rc = -1;

    if (val && sizeof(rdpa_system_stat_t) == size)
    {
        memset(val, 0, sizeof(rdpa_system_stat_t));
        rc = single_cntr_get_and_update_stat(COUNTER_DROP_RESOURCE_CONGESTION_INGRESS, val,
                                            offsetof(rdpa_system_common_stat_t, ingress_resources_congestion), 
                                            system_common_cntr);
    }
    return rc;
}

int system_attr_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    int rc = 0, idx = 0;

    memset(val, 0, sizeof(rdpa_system_stat_t));

    while (!rc && stat_cntrs_and_offsets[idx].type != system_last_element)
    {
        rc = single_cntr_get_and_update_stat(stat_cntrs_and_offsets[idx].counter_id, val,
            stat_cntrs_and_offsets[idx].offset, stat_cntrs_and_offsets[idx].type);

        idx++;
    }
    /* fill QM drop counters in common struct of rdpa_system_common_stat_t type*/
    system_read_qm_drop_stat((rdpa_system_stat_t *)val);
    return rc;
}

int system_attr_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    memset(&accumulative_system_stat , 0, sizeof(rdpa_system_stat_t));

    return BDMF_ERR_OK;
}

int system_attr_debug_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    memset(&accumulative_debug_stat , 0, sizeof(rdpa_debug_stat_t));
#if defined(CONFIG_RUNNER_CSO)
    rdd_cso_counters_clear();
#endif

    return BDMF_ERR_OK;
}

rdpa_cntrs_and_offsets_t debug_cntrs_and_offsets[] =
{
    {COUNTER_TM_PD_NOT_VALID_ID, offsetof(rdpa_debug_stat_t, tm_pd_not_valid_id), system_debug_cntr},
    {COUNTER_EPON_TM_PD_NOT_VALID_ID, offsetof(rdpa_debug_stat_t, epon_tm_pd_not_valid_id), system_debug_cntr},
    {COUNTER_INGRESS_CONGESTION_LAN, offsetof(rdpa_debug_stat_t, ingress_congestion_low_lan), system_debug_cntr},
#if defined(RDP_UFC)
    {COUNTER_VPORT_EXCEPTION_PATH, offsetof(rdpa_debug_stat_t, vport_exception_path), system_debug_cntr},
    {COUNTER_PARSER_EXCEPTION_PATH, offsetof(rdpa_debug_stat_t, parser_exception_path), system_debug_cntr},
    {COUNTER_INGRESS_CONGESTION_WAN, offsetof(rdpa_debug_stat_t, ingress_congestion_low_wan), system_debug_cntr},
#else
    {COUNTER_SBPM_LIB_DISP_CONG, offsetof(rdpa_debug_stat_t, sbpm_lib_disp_cong), system_debug_cntr},
    {COUNTER_BRIDGE_FLOODING, offsetof(rdpa_debug_stat_t, bridge_flooding), system_debug_cntr},
#endif
#if defined(BCM_PON_XRDP)
    {COUNTER_PON_DROP_PREVENTED, offsetof(rdpa_debug_stat_t, pon_drop_prevented), system_debug_cntr},
#endif
#ifdef DEBUG_PD
    {COUNTER_DEBUG_PD_ERR_DDR_BIT, offsetof(rdpa_debug_stat_t, debug_pd_err_ddr_bit), system_debug_cntr},
    {COUNTER_DEBUG_PD_ERR_ABS_PLOAM_AGG_BIT, offsetof(rdpa_debug_stat_t, debug_pd_err_abs_ploam_agg_bit), system_debug_cntr},
    {COUNTER_DEBUG_PD_ERR_SOP_BIT, offsetof(rdpa_debug_stat_t, debug_pd_err_sop_bit), system_debug_cntr},
    {COUNTER_DEBUG_PD_ERR_BUFF_NUM, offsetof(rdpa_debug_stat_t, debug_pd_err_buff_num), system_debug_cntr},
    {COUNTER_DEBUG_PD_ERR_BUFF_LINK_LIST, offsetof(rdpa_debug_stat_t, debug_pd_err_buff_link_list), system_debug_cntr},
    {COUNTER_DEBUG_PD_ERR_BUFF_NUM_0, offsetof(rdpa_debug_stat_t, debug_pd_err_buff_num_0), system_debug_cntr},
    {COUNTER_DEBUG_DIRECT_PD_ERR_DDR_BIT, offsetof(rdpa_debug_stat_t, debug_direct_pd_err_ddr_bit), system_debug_cntr},
    {COUNTER_DEBUG_DIRECT_PD_ERR_ABS_AGG_BIT, offsetof(rdpa_debug_stat_t, debug_direct_pd_err_abs_agg_bit), system_debug_cntr},
    {COUNTER_DEBUG_DIRECT_PD_ERR_SOP_BIT, offsetof(rdpa_debug_stat_t, debug_direct_pd_err_sop_bit), system_debug_cntr},
    {COUNTER_DEBUG_DIRECT_PD_ERR_BUFF_NUM, offsetof(rdpa_debug_stat_t, debug_direct_pd_err_buff_num), system_debug_cntr},
    {COUNTER_DEBUG_DIRECT_PD_ERR_BUFF_NUM, offsetof(rdpa_debug_stat_t, debug_direct_pd_err_buff_link_list), system_debug_cntr},
    {COUNTER_DEBUG_DIRECT_PD_ERR_BUFF_NUM_0, offsetof(rdpa_debug_stat_t, debug_direct_pd_err_buff_num_0), system_debug_cntr},
#endif
    {0, 0, system_last_element}
};

int system_attr_debug_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    rdpa_debug_stat_t *stat = (rdpa_debug_stat_t *)val;
    int rc = 0, idx = 0;
#if defined(CONFIG_RUNNER_CSO)
    rdd_cso_counters_t cso;
#endif

    memset(stat, 0, sizeof(rdpa_debug_stat_t));

    while (!rc && debug_cntrs_and_offsets[idx].type != system_last_element)
    {
        rc = single_cntr_get_and_update_stat(debug_cntrs_and_offsets[idx].counter_id, stat,
                debug_cntrs_and_offsets[idx].offset, debug_cntrs_and_offsets[idx].type);
        idx++;
    }

    /* custom counter update */
    stat->is_hw_cso_and_sq = accumulative_debug_stat.is_hw_cso_and_sq;

#if defined(CONFIG_RUNNER_CSO)
    if (!rc)
    {
        /* SRAM CSO counters are already cumulative; do not accumulate snapshots. */
        rdd_cso_counters_get(&cso);
        stat->cso_good_csum_packets = cso.good_csum_packets;
        stat->cso_no_support_packets = cso.no_cso_support_packets;
        stat->cso_bad_ipv4_hdr_csum_packets = cso.bad_ipv4_hdr_csum_packets;
        stat->cso_bad_tcp_udp_csum_packets = cso.bad_tcp_udp_csum_packets;
        stat->cso_forward_packets = cso.forward_cso_packets;
        stat->cso_forward_ver_error = cso.forward_cso_ver_error;
        stat->cso_total_task_packets = cso.total_cso_tasks_packets;
        stat->cso_invalid_offload_result = cso.invalid_offload_result;
        stat->cso_offload_req_id_mismatch = cso.offload_req_id_mismatch;
        stat->cso_wakeup_reenable = cso.wakeup_reenable;
    }
#endif

    return rc;
}

int system_attr_tod_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    rdpa_system_tod_t *system_tod = (rdpa_system_tod_t *)val;
#ifdef CONFIG_BCM_GPON_TODD
    gpon_todd_tstamp_t tstamp;
    uint64_t ts;
#endif

    memset(system_tod, 0, sizeof(rdpa_system_tod_t));

#ifdef CONFIG_BCM_GPON_TODD
    gpon_todd_get_tod(&tstamp, &ts);
    system_tod->sec_ms = tstamp.sec_ms;
    system_tod->sec_ls = tstamp.sec_ls;
    system_tod->nsec = tstamp.nsec;
    system_tod->ts48_nsec = ts;
    return 0;
#endif

    return BDMF_ERR_NOT_SUPPORTED;
}

int system_attr_cpu_reason_to_tc_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    rdpa_cpu_reason reason = (rdpa_cpu_reason)index;
    uint8_t *tc = (uint8_t *)val;

    *tc = cpu_reason_to_tc[reason];
    return 0;
}

int system_attr_cpu_reason_to_tc_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    rdpa_cpu_reason reason = (rdpa_cpu_reason)index;
    uint8_t tc = *(uint8_t *)val;

    if (tc > 7)
        return BDMF_ERR_PARM;
    cpu_reason_to_tc[reason] = tc;
    rdd_ag_cpu_rx_cpu_reason_to_tc_set(reason, cpu_reason_to_tc[reason]);
    return 0;
}

/* "counter_cfg" attribute "write" callback */
int system_counter_cfg_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);

     if (mo->state == bdmf_state_active)
       return BDMF_ERR_NOT_SUPPORTED;

    /* Save configuration */

    system->counter_cfg.shared_counters = PROJ_DEFS_NUMBER_OF_IC_COUNTERS;
    return 0;
}

int system_attr_port_tm_core_map_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
#if defined(BCM_DSL_XRDP) && defined(TM_CORE_LOAD_BALANCING)
    int i;
    rdpa_port_type port_type;
    uint32_t port_id, rdd_vport;
    uint8_t tm_idx;
    port_drv_priv_t *port;

    *(uint32_t *)val = 0;

    for (i = 0; i < rdpa_tm_map_port__num_of; i++)
    {
#ifdef CONFIG_BCM_TCONT
        if (i == rdpa_tm_map_port_pon)
        {
            port_type = rdpa_port_xgpon;
            port_id = 0;
        }
        else
#endif
#ifdef CONFIG_RNR_DSL_INTF_SUPPORT
        if (i == rdpa_tm_map_port_dsl)
        {
            port_type = rdpa_port_dsl;
            port_id = 0;
        }
        else
#endif
#if defined(SF2_SUPPORT)
        if ((i >= rdpa_tm_map_port_sf2_emac0) &&
            (i <= rdpa_tm_map_port_sf2_emac6))
        {
            port_type = rdpa_port_sf2_emac;
            port_id = i - rdpa_tm_map_port_sf2_emac0;
        }
        else
#endif
        /* if (i == rdpa_tm_map_port_emac#n)) */
        {
            port_type = rdpa_port_emac;
            port_id = i - rdpa_tm_map_port_emac0;
            if (port_id > BBH_ID_NUM_LAN)
                continue;
        }

        rdd_vport = port_mapping_vport_get(port_type, port_id);
        if (rdd_vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
            continue;

        if (port_objects[rdd_vport])
        {
            port = (port_drv_priv_t *)bdmf_obj_data(port_objects[rdd_vport]);
            tm_idx = port_mapping_tm_index_get(port->type, port->index);
            if (tm_idx == index)
            {
                *(uint32_t *)val |= 1 << i;
            }
        }
    }

    if (*(uint32_t *)val == 0)
        return BDMF_ERR_NOENT;

    return 0;
#else
    return BDMF_ERR_NOENT;
#endif
}

int system_attr_fpm_isr_delay_timer_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    *(uint32_t *)val = fpm_isr_delay_timer_period;
    return 0;
}

int system_attr_fpm_isr_delay_timer_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    fpm_isr_delay_timer_period = *(uint32_t *)val;
    return 0;
}

int system_attr_natc_counter_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    rdpa_natc_cntr_t *natc_cntr = (rdpa_natc_cntr_t *)val;
    natc_ctrs_natc_ctrs rdd_natc_ctrs;
    bdmf_error_t rc = BDMF_ERR_OK;
    int natc_index;

    /* initlize to 0 */
    natc_cntr->cache_hit_count = 0;
    natc_cntr->cache_miss_count = 0;
    natc_cntr->ddr_request_count = 0;
    natc_cntr->ddr_evict_count = 0;
    natc_cntr->ddr_block_count = 0;

    for (natc_index = 0; natc_index < NUM_OF_NATC_ENGINES; natc_index++)
    {
#if !defined(NATC_UNIFIED_COUNTERS)
        rc = ag_drv_natc_ctrs_natc_ctrs_get(natc_index, index, &rdd_natc_ctrs);
#else
        /* in dual issue it is the same for all indexes */
        rc = ag_drv_natc_ctrs_natc_ctrs_get(natc_index, &rdd_natc_ctrs);
#endif
        if (rc)
            return rc;

        natc_cntr->cache_hit_count += rdd_natc_ctrs.cache_hit_count;
        natc_cntr->cache_miss_count += rdd_natc_ctrs.cache_miss_count;
        natc_cntr->ddr_request_count += rdd_natc_ctrs.ddr_request_count;
        natc_cntr->ddr_evict_count += rdd_natc_ctrs.ddr_evict_count;
        natc_cntr->ddr_block_count += rdd_natc_ctrs.ddr_block_count;
    }

    return rc;
}

int system_attr_natc_counter_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    rdpa_natc_cntr_t *natc_cntr = (rdpa_natc_cntr_t *)val;
    natc_ctrs_natc_ctrs rdd_natc_ctrs;
    int natc_index;

    /* used to clean all natc instances*/
    for (natc_index = 0; natc_index < NUM_OF_NATC_ENGINES; natc_index++)
    {
        rdd_natc_ctrs.cache_hit_count = natc_cntr->cache_hit_count;
        rdd_natc_ctrs.cache_miss_count = natc_cntr->cache_miss_count;
        rdd_natc_ctrs.ddr_request_count = natc_cntr->ddr_request_count;
        rdd_natc_ctrs.ddr_evict_count = natc_cntr->ddr_evict_count;
        rdd_natc_ctrs.ddr_block_count = natc_cntr->ddr_block_count;

#if !defined(NATC_UNIFIED_COUNTERS)
        ag_drv_natc_ctrs_natc_ctrs_set(natc_index, index, (const natc_ctrs_natc_ctrs *)&rdd_natc_ctrs);
#else
        ag_drv_natc_ctrs_natc_ctrs_set(natc_index, (const natc_ctrs_natc_ctrs *)&rdd_natc_ctrs);
#endif
    }
    return 0;
}

int system_attr_ih_cong_threshold_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

int system_attr_ih_cong_threshold_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

int system_attr_ing_cong_ctrl_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
#ifdef BCM_DSL_XRDP
    *(bdmf_boolean *)val = rdd_system_congestion_ctrl_get();
    return BDMF_ERR_OK;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

int system_attr_ing_cong_ctrl_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
#ifdef BCM_DSL_XRDP
    rdd_system_congestion_ctrl_enable(*(bdmf_boolean *)val);
    return BDMF_ERR_OK;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

static int2int_map_t tpid_val_map[] =
{
    { 0, 1 }, /* User-defined #1, re-read from system */
    { 0, 2 }, /* User-defined #2, re-read from system */
    { 0x8100, 3 },
    { 0x88a8, 4 },
    { 0x9100, 5 },
    { 0x9200, 6 },
    { -1, -1 },
};

int rdpa_system_tpid_idx_get(uint16_t tpid_val)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(system_object);
    int tpid_idx;

    /* First, update udef_0 and udef_1 from system object */
    tpid_val_map[0].src = system->tpids_detect[rdpa_tpid_detect_udef_1].val_udef;
    tpid_val_map[1].src = system->tpids_detect[rdpa_tpid_detect_udef_2].val_udef;

    tpid_idx = int2int_map(tpid_val_map, tpid_val, -1);

    /* If not found, rdpa_tpid_detect__num_of can be used as un-configured TPID */
    RDD_BTRACE("tpid_val 0x%x, tpid_idx %d\n", tpid_val, tpid_idx);
    return tpid_idx;
}

uint16_t rdpa_system_tpid_get_by_idx(int tpid_idx)
{
    uint16_t tpid_val;

    tpid_val = (uint16_t)int2int_map_r(tpid_val_map, tpid_idx, -1);

    RDD_BTRACE("tpid_idx %d, tpid_val 0x%x\n", tpid_idx, tpid_val);
    return tpid_val;
}

int _packet_buffer_cfg(const rdpa_packet_buffer_cfg_t *pb_cfg)
{
    rdpa_system_set_global_token_allocation(pb_cfg);

    return update_fpm_budget();
}

int system_attr_parser_cfg_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
#if CHIP_VER >= RDP_GEN_60
    rdpa_parser_cfg_t *cfg = (rdpa_parser_cfg_t *)val;
    system_drv_priv_t *priv = (system_drv_priv_t *)bdmf_obj_data(mo);
    int rc = BDMF_ERR_OK;
    uint8_t i;
    uint32_t excp_val;

    /* configure runner quads */
    for (i = 0; !rc && i < NUM_OF_RNR_QUAD; i++)
    {
        /* configure dos_exception bit */
        ag_drv_rnr_quad_exception_bits_get(i, &excp_val);

        if (cfg->dos_attack_detection)
        {
            excp_val |= PARSER_EXCP_DOS_ATTACK;
        }
        else
        {
            excp_val &= ~PARSER_EXCP_DOS_ATTACK;
        }

        rc = ag_drv_rnr_quad_exception_bits_set(i, excp_val);
    }

    if (!rc)
    {
        priv->parser_cfg.dos_attack_detection = cfg->dos_attack_detection;
    }
    return rc;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

int system_attr_dos_attack_cfg_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
#if CHIP_VER >= RDP_GEN_60
    uint16_t *dos_attack_reason_cfg = (uint16_t *)val;
    uint16_t dos_attack_reason_old;
    system_drv_priv_t *priv = (system_drv_priv_t *)bdmf_obj_data(mo);
    int rc = BDMF_ERR_OK;
    uint8_t i;

    /* configure runner quads */
    for (i = 0; !rc && i < NUM_OF_RNR_QUAD; i++)
    {
        /* dos reason configuration, qualify with valid mask */
        *dos_attack_reason_cfg &= PARSER_DOS_REASON_MASK;

        rc = ag_drv_rnr_quad_parser_core_configuration_dos_attack_get(i, &dos_attack_reason_old);

        /* extend detection reasons if configured */
        rc = rc ? rc : ag_drv_rnr_quad_parser_core_configuration_dos_attack_set(i, (*dos_attack_reason_cfg | dos_attack_reason_old));
    }

    if (!rc)
    {
        priv->dos_attack_cfg = *dos_attack_reason_cfg;
        rdd_ag_processing_dos_drop_reasons_cfg_set(*dos_attack_reason_cfg);
    }

    return rc;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

int system_attr_fpm_resources_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    rdp_fpm_resources_t *fpm_res_p = (rdp_fpm_resources_t *)val;

    drv_xpm_get_rdp_fpm_resource(fpm_res_p);

    return BDMF_ERR_OK;
}

void system_destroy_ex(struct bdmf_object *mo)
{
    drv_xpm_common_exit();
}

static bdmf_mac_t ZERO_MAC_VAL = {};
static bdmf_mac_t g_host_mac_table[RDPA_SYSTEM_HOST_MAC_ADDRESS_TABLE_SIZE]; /* Indexed by table_index. Array entry is free if == ZERO_MAC_VAL.*/

void system_drv_init_ex(void)
{
    memset(g_host_mac_table, 0, sizeof(g_host_mac_table));
}

int system_host_mac_address_table_delete_ex(bdmf_index index)
{
    int res = BDMF_ERR_OK;

    if (index >= RDPA_SYSTEM_HOST_MAC_ADDRESS_TABLE_SIZE)
    {
        res = BDMF_ERR_RANGE;
    }
    else
    {
        if (bdmf_mac_is_zero(&(g_host_mac_table[index])))
        {
            res = BDMF_ERR_NOENT;
        }
        else
        {
            res = drv_rnr_quad_parser_da_filter_without_mask_set((uint8_t *)&g_host_mac_table[index], 0);

            if (!res)
            {
                g_host_mac_table[index] = ZERO_MAC_VAL;
            }
            else
            {
                BDMF_TRACE_ERR("\ndrv_rnr_quad_parser_da_filter_without_mask_set() returned Err: res %d\n", res);
            }
        }
    }

    return res;
}

int system_host_mac_address_table_read_ex(bdmf_index index, bdmf_mac_t *entry, uint32_t size)
{
    int res;

    if (index >= RDPA_SYSTEM_HOST_MAC_ADDRESS_TABLE_SIZE)
    {
        res = BDMF_ERR_RANGE;
    }
    else
    {
        *entry = g_host_mac_table[index];
        res = !bdmf_mac_is_zero(entry) ? 0 : BDMF_ERR_NOENT;
    }

    return res;
}

int system_host_mac_address_table_find_ex(bdmf_index *index, const bdmf_mac_t *entry, uint32_t size)
{
    uint32_t ii;
    int res = BDMF_ERR_NOENT;

    for (ii = 0; ii < RDPA_SYSTEM_HOST_MAC_ADDRESS_TABLE_SIZE; ++ii)
    {
        if (!memcmp(&g_host_mac_table[ii], entry, sizeof(bdmf_mac_t)))
        {
            /*Entry found. Set the index to return */
            *index = ii;
            res = 0;
            break;
        }
    }

    return res;
}

int system_host_mac_address_table_add_ex(bdmf_index *index, const bdmf_mac_t *entry, uint32_t size)
{
    uint32_t ii;
    int res = BDMF_ERR_NORES;

    if (!system_host_mac_address_table_find_ex(index, entry, size))
    {
        /* MAC address already in the table. */
        return BDMF_ERR_ALREADY;
    }

    for (ii = 0; ii < RDPA_SYSTEM_HOST_MAC_ADDRESS_TABLE_SIZE; ++ii)
    {
        /* Found free entry */
        if (bdmf_mac_is_zero(&(g_host_mac_table[ii])))
        {
            /*Free entry found. Use it*/
            res = drv_rnr_quad_parser_da_filter_without_mask_set(entry->b, 1);

            if (!res)
            {
                 /* set the index to return */
                *index = ii;
                memcpy(&g_host_mac_table[*index], entry, sizeof(bdmf_mac_t));
            }

            break;
        }
    }

    return res;
}

int system_host_mac_address_table_get_next_ex(bdmf_index *index)
{
    bdmf_index ii = 0;
    int res = BDMF_ERR_NO_MORE;

    if (*index != BDMF_INDEX_UNASSIGNED)
    {
        ii = *index + 1;
    }

    for (; ii < RDPA_SYSTEM_HOST_MAC_ADDRESS_TABLE_SIZE; ++ii)
    {
        if (!bdmf_mac_is_zero(&(g_host_mac_table[ii])))
        {
            /*Entry found. Set the index to return */
            *index = ii;

            res = BDMF_ERR_OK;
            break;
        }
    }

    return res;
}

void rdpa_bbh_tx_print_accum_stats(bdmf_session_handle session, int idx)
{
    if (idx < 0 || idx >= RDPA_BBH_TX_BLOCK_MAX)
        return;
    drv_bbh_tx_block_stat_poll(idx);
    if (accum_bbh_tx_block[idx].sram_pkt)
        bdmf_session_print(session, "sram_packets: %llu\n", (unsigned long long)accum_bbh_tx_block[idx].sram_pkt);
    if (accum_bbh_tx_block[idx].sram_byte)
        bdmf_session_print(session, "sram_bytes: %llu\n", (unsigned long long)accum_bbh_tx_block[idx].sram_byte);
    if (accum_bbh_tx_block[idx].ddr_pkt)
        bdmf_session_print(session, "ddr_packets: %llu\n", (unsigned long long)accum_bbh_tx_block[idx].ddr_pkt);
    if (accum_bbh_tx_block[idx].ddr_byte)
        bdmf_session_print(session, "ddr_bytes: %llu\n", (unsigned long long)accum_bbh_tx_block[idx].ddr_byte);
}
EXPORT_SYMBOL(rdpa_bbh_tx_print_accum_stats);

/* BBH TX statistics BDMF object — one instance per block, shown as bbhtx/index=N */

static struct bdmf_aggr_type bbh_tx_block_stat_type =
{
    .name = "bbh_tx_block_stat", .struct_name = "rdpa_bbh_tx_block_stat_t",
    .help = "BBH TX per-block statistics",
    .size = sizeof(rdpa_bbh_tx_block_stat_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "bbh_id", .help = "BBH TX block ID",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .offset = offsetof(rdpa_bbh_tx_block_stat_t, bbh_id) },
        { .name = "bbh_sram_packets", .help = "Accumulated SRAM TX packets",
            .type = bdmf_attr_number, .size = sizeof(uint64_t),
            .offset = offsetof(rdpa_bbh_tx_block_stat_t, bbh_sram_packets) },
        { .name = "bbh_sram_bytes", .help = "Accumulated SRAM TX bytes",
            .type = bdmf_attr_number, .size = sizeof(uint64_t),
            .offset = offsetof(rdpa_bbh_tx_block_stat_t, bbh_sram_bytes) },
        { .name = "bbh_ddr_packets", .help = "Accumulated DDR TX packets",
            .type = bdmf_attr_number, .size = sizeof(uint64_t),
            .offset = offsetof(rdpa_bbh_tx_block_stat_t, bbh_ddr_packets) },
        { .name = "bbh_ddr_bytes", .help = "Accumulated DDR TX bytes",
            .type = bdmf_attr_number, .size = sizeof(uint64_t),
            .offset = offsetof(rdpa_bbh_tx_block_stat_t, bbh_ddr_bytes) },
        { .name = "bbh_pd_drop", .help = "PD drop counter",
            .type = bdmf_attr_number, .size = sizeof(uint64_t),
            .offset = offsetof(rdpa_bbh_tx_block_stat_t, bbh_pd_drop) },
        { .name = "bbh_sts_drop", .help = "STS/getnext drop counter",
            .type = bdmf_attr_number, .size = sizeof(uint64_t),
            .offset = offsetof(rdpa_bbh_tx_block_stat_t, bbh_sts_drop) },
        { .name = "bbh_msg_drop", .help = "MSG/input-PD drop counter",
            .type = bdmf_attr_number, .size = sizeof(uint64_t),
            .offset = offsetof(rdpa_bbh_tx_block_stat_t, bbh_msg_drop) },
#if (CHIP_VER >= RDP_GEN_100)
        { .name = "bbh_dis_pkt_drop", .help = "Disabled flow/GEM dropped packets",
            .type = bdmf_attr_number, .size = sizeof(uint64_t),
            .offset = offsetof(rdpa_bbh_tx_block_stat_t, bbh_dis_pkt_drop) },
        { .name = "bbh_dis_byte_drop", .help = "Disabled flow/GEM dropped bytes",
            .type = bdmf_attr_number, .size = sizeof(uint64_t),
            .offset = offsetof(rdpa_bbh_tx_block_stat_t, bbh_dis_byte_drop) },
#endif
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(bbh_tx_block_stat_type);

typedef struct {
    bdmf_index index;
} bbh_tx_stats_priv_t;

static int bbh_tx_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    bbh_tx_stats_priv_t *priv = (bbh_tx_stats_priv_t *)bdmf_obj_data(mo);
    rdpa_bbh_tx_block_stat_t *stat = (rdpa_bbh_tx_block_stat_t *)val;
    int idx = (int)priv->index;

    if (idx < 0 || idx >= RDPA_BBH_TX_BLOCK_MAX)
        return BDMF_ERR_RANGE;

    memset(stat, 0, sizeof(*stat));

#if (CHIP_VER < RDP_GEN_100)
    if (IS_WAN_TX_PORT(idx))
        return 0;
#endif

    drv_bbh_tx_block_stat_poll(idx);
    stat->bbh_id            = 0;
    stat->bbh_sram_packets  = accum_bbh_tx_block[idx].sram_pkt;
    stat->bbh_sram_bytes    = accum_bbh_tx_block[idx].sram_byte;
    stat->bbh_ddr_packets   = accum_bbh_tx_block[idx].ddr_pkt;
    stat->bbh_ddr_bytes     = accum_bbh_tx_block[idx].ddr_byte;
    stat->bbh_pd_drop       = accum_bbh_tx_block[idx].pd_drop;
    stat->bbh_sts_drop      = accum_bbh_tx_block[idx].sts_drop;
    stat->bbh_msg_drop      = accum_bbh_tx_block[idx].msg_drop;
#if (CHIP_VER >= RDP_GEN_100)
    stat->bbh_dis_pkt_drop  = accum_bbh_tx_block[idx].dis_pkt_drop;
    stat->bbh_dis_byte_drop = accum_bbh_tx_block[idx].dis_byte_drop;
#endif
    stat->bbh_gem_pkt_drop  = accum_bbh_tx_block[idx].gem_pkt_drop;
    stat->bbh_gem_byte_drop = accum_bbh_tx_block[idx].gem_byte_drop;
    return 0;
}

enum {
    bbhtx_attr_index = 0,
    bbhtx_attr_stat  = 1,
};

static struct bdmf_attr bbh_tx_stat_attrs[] = {
    { .name = "index", .help = "BBH TX block index",
      .type = bdmf_attr_number, .size = sizeof(bdmf_index),
      .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_KEY | BDMF_ATTR_CONFIG,
      .offset = offsetof(bbh_tx_stats_priv_t, index),
    },
    { .name = "stat",
      .help = "BBH TX block statistics (SRAM/DDR)",
      .type = bdmf_attr_aggregate, .ts.aggr_type_name = "bbh_tx_block_stat",
      .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT,
      .read = bbh_tx_stat_read,
    },
    BDMF_ATTR_LAST
};

static int bbh_tx_stats_post_init(struct bdmf_object *mo)
{
    bbh_tx_stats_priv_t *priv = (bbh_tx_stats_priv_t *)bdmf_obj_data(mo);
    snprintf(mo->name, sizeof(mo->name), "bbhtx/index=%ld", (long)priv->index);
    return 0;
}

static int bbh_tx_stats_drv_init(struct bdmf_type *drv)
{
    return 0;
}

static void bbh_tx_stats_drv_exit(struct bdmf_type *drv)
{
}

static struct bdmf_type bbh_tx_stats_drv = {
    .name = "bbhtx",
    .parent = "system",
    .description = "BBH TX block statistics",
    .drv_init = bbh_tx_stats_drv_init,
    .drv_exit = bbh_tx_stats_drv_exit,
    .post_init = bbh_tx_stats_post_init,
    .aattr = bbh_tx_stat_attrs,
    .max_objs = RDPA_BBH_TX_BLOCK_MAX,
    .extra_size = sizeof(bbh_tx_stats_priv_t),
};
bdmf_type_handle rdpa_bbh_tx_drv(void);
DECLARE_BDMF_TYPE(rdpa_bbh_tx, bbh_tx_stats_drv);

static int bbh_tx_stats_create(struct bdmf_object *system_mo)
{
    static struct bdmf_object *bbh_tx_objs[RDPA_BBH_TX_BLOCK_MAX];
    bdmf_mattr_handle mattr;
    int i, rc = 0;

    for (i = 0; i < BBH_TX_BLOCK_COUNT; i++)
    {
        mattr = bdmf_mattr_alloc(&bbh_tx_stats_drv);
        if (!mattr)
            return BDMF_ERR_NOMEM;
        bdmf_attr_set_as_num(mattr, bbhtx_attr_index, i);
        rc = bdmf_new_and_set(&bbh_tx_stats_drv, system_mo, mattr, &bbh_tx_objs[i]);
        if (rc)
        {
            bdmf_mattr_free(mattr);
            BDMF_TRACE_ERR("Failed to create bbhtx[%d] object (%d)\n", i, rc);
            break;
        }
    }
    return rc;
}
