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


/*****************************************************************************/
/*                                                                           */
/* Include files                                                             */
/*                                                                           */
/*****************************************************************************/

#include "rdp_common.h"
#include "rdp_drv_qm.h"
#include "xrdp_drv_drivers_common_ag.h"
#include "rdp_drv_dqm.h"
#include "rdp_drv_cnpl.h"
#include "rdd_ghost_reporting.h"
#include "rdd_data_structures_auto.h"
#include "rdd_runner_reg_dump.h"
#include "data_path_init.h"
#include "rdp_drv_cntr.h"
#ifdef DQM_MINI_FPM_MODE
#include "xrdp_drv_dqm_fpmini_ag.h"
#endif
#include "dhd_defs.h"
#ifdef USE_BDMF_SHELL
#include "drv_shell.h"
#endif
#include "rdp_drv_sbpm.h"


qm_mbr_profile mbr_profile[QM_MBR_PROFILE__NUM_OF];
extern dpi_params_t *p_dpi_cfg;
extern bdmf_boolean rdpa_is_epon_ae_mode(void);
extern uint32_t flush_queues[QM_QUEUE_MAX_DYNAMIC_QUANTITY];
extern uint32_t flush_queues_not_assigned_to_q;

typedef struct
{
    int queue_us_epon_start;
    int queue_us_epon_end;
    int queue_us_start;
    int queue_us_end;
    int queue_ds_start;
    int queue_ds_end;
    int queue_service_start;
    int queue_service_end;
} queue_locations_s;

static queue_locations_s g_queue_locations = {};

void drv_qm_update_queue_tables(void)
{
    RDD_QUEUE_DYNAMIC_MNG_ENTRY_QM_QUEUE_US_START_WRITE_G(g_queue_locations.queue_us_start, RDD_GENERAL_QUEUE_DYNAMIC_MNG_TABLE_ADDRESS_ARR, 0);
    RDD_QUEUE_DYNAMIC_MNG_ENTRY_QM_QUEUE_US_END_WRITE_G(g_queue_locations.queue_us_end, RDD_GENERAL_QUEUE_DYNAMIC_MNG_TABLE_ADDRESS_ARR, 0);
    RDD_QUEUE_DYNAMIC_MNG_ENTRY_QM_QUEUE_DS_START_WRITE_G(g_queue_locations.queue_ds_start, RDD_GENERAL_QUEUE_DYNAMIC_MNG_TABLE_ADDRESS_ARR, 0);
    RDD_QUEUE_DYNAMIC_MNG_ENTRY_QM_QUEUE_DS_END_WRITE_G(g_queue_locations.queue_ds_end, RDD_GENERAL_QUEUE_DYNAMIC_MNG_TABLE_ADDRESS_ARR, 0);
    RDD_QUEUE_DYNAMIC_MNG_ENTRY_QM_QUEUE_EPON_START_WRITE_G(g_queue_locations.queue_us_epon_start, RDD_GENERAL_QUEUE_DYNAMIC_MNG_TABLE_ADDRESS_ARR, 0);
    RDD_QUEUE_DYNAMIC_MNG_ENTRY_QM_QUEUE_SQ_START_WRITE_G(g_queue_locations.queue_service_start, RDD_GENERAL_QUEUE_DYNAMIC_MNG_TABLE_ADDRESS_ARR, 0);
}

bdmf_error_t drv_qm_system_init(dpi_params_t *my_dpi_cfg)
{
    int last_index;
    int total_required_size;

    last_index = 0;
    total_required_size = my_dpi_cfg->number_of_ds_queues + my_dpi_cfg->number_of_us_queues + my_dpi_cfg->number_of_service_queues;
    if ((total_required_size > QM_QUEUE_MAX_DYNAMIC_QUANTITY) || (my_dpi_cfg->number_of_ds_queues > RDD_DS_TM_SCHEDULING_QUEUE_TABLE_SIZE) || (my_dpi_cfg->number_of_us_queues > RDD_US_TM_SCHEDULING_QUEUE_TABLE_SIZE))
    {
        return BDMF_ERR_NORES;
    }

    //first set all queus to be empty
    g_queue_locations.queue_us_epon_start = QM_ILLEGAL_QUEUE;
    g_queue_locations.queue_us_epon_end = QM_ILLEGAL_QUEUE;
    g_queue_locations.queue_us_start = QM_ILLEGAL_QUEUE;
    g_queue_locations.queue_us_end = QM_ILLEGAL_QUEUE;
    g_queue_locations.queue_ds_start = QM_ILLEGAL_QUEUE;
    g_queue_locations.queue_ds_end = QM_ILLEGAL_QUEUE;
    g_queue_locations.queue_service_start = QM_ILLEGAL_QUEUE;
    g_queue_locations.queue_service_end = QM_ILLEGAL_QUEUE;

    //init queue according to system configuration
    //us and DS will have at least one Q

    /* US */
    g_queue_locations.queue_us_start = last_index;
    g_queue_locations.queue_us_end = last_index + my_dpi_cfg->number_of_us_queues -1;
    last_index = g_queue_locations.queue_us_end + 1;

#if defined(EPON)
    /* EPON */
    if (total_required_size + QM_QUEUE_DYNAMIC_EPON <= QM_QUEUE_MAX_DYNAMIC_QUANTITY)
    {
        //we have also enough space for EPON
        g_queue_locations.queue_us_epon_start = last_index;
        g_queue_locations.queue_us_epon_end = last_index + QM_QUEUE_DYNAMIC_EPON -1;
        last_index = g_queue_locations.queue_us_epon_end + 1;
    }
#endif

    /* DS */
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
    g_queue_locations.queue_ds_start = last_index;
    g_queue_locations.queue_ds_end = last_index + my_dpi_cfg->number_of_ds_queues -1;
#else
    g_queue_locations.queue_ds_start = QM_QUEUE_DS_START;
    g_queue_locations.queue_ds_end = QM_QUEUE_DS_END;
#endif
    last_index = g_queue_locations.queue_ds_end + 1;

    /* SERVICE */
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
    if (my_dpi_cfg->number_of_service_queues)
    {
        g_queue_locations.queue_service_start = last_index;
        g_queue_locations.queue_service_end = last_index + my_dpi_cfg->number_of_service_queues -1;
        last_index = g_queue_locations.queue_service_end + 1;
    }
#else
    g_queue_locations.queue_service_start = QM_QUEUE_SERVICE_Q_START;
    g_queue_locations.queue_service_end = QM_QUEUE_SERVICE_Q_END;
    last_index = g_queue_locations.queue_service_end + 1;
#endif

    return BDMF_ERR_OK;
}

int drv_qm_get_max_dynamic_queue_number(void)
{
    return QM_QUEUE_MAX_DYNAMIC_QUANTITY;
}

int drv_qm_get_us_epon_start(void)
{
    return g_queue_locations.queue_us_epon_start;
}

int drv_qm_get_us_epon_end(void)
{
    return g_queue_locations.queue_us_epon_end;
}

int drv_qm_get_us_start(void)
{
    return g_queue_locations.queue_us_start;
}

int drv_qm_get_us_end(void)
{
    return g_queue_locations.queue_us_end;
}

int drv_qm_get_tm_core_per_image(int image_index)
{
    int i = 0;
    while (i < NUM_OF_RUNNER_CORES)
    {
        if (rdp_core_to_image_map[i] == image_index)
        {
            return i;
        }
        i++;
    }
    BDMF_TRACE_ERR("Invalid image_index %d\n", image_index);
    return 0;
}

int drv_qm_get_budget_allocator_task(int core_index)
{
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
        return DS_TM_BUDGET_ALLOCATION_THREAD_NUMBER;
#else
        if (core_index == get_runner_idx(ds_tm_runner_image))
            return DS_TM_0_BUDGET_ALLOCATION_THREAD_NUMBER;

        if (core_index == get_runner_idx(ds_tm_1_runner_image))
           return DS_TM_1_BUDGET_ALLOCATION_THREAD_NUMBER;

        if (core_index == get_runner_idx(ds_tm_2_runner_image))
            return DS_TM_2_BUDGET_ALLOCATION_THREAD_NUMBER;
#endif
    BDMF_TRACE_ERR("Invalid drv_qm_get_budget_allocator_task core_index %d\n", core_index);
    return 0;
}

int drv_qm_get_ds_tm_core(uint16_t tm_index)
{
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
    return drv_qm_get_tm_core_per_image(ds_tm_runner_image);
#else
    switch (tm_index)
    {
        case 0:
            return drv_qm_get_tm_core_per_image(ds_tm_runner_image);
            break;
        case 1:
            return drv_qm_get_tm_core_per_image(ds_tm_1_runner_image);
            break;
        case 2:
            return drv_qm_get_tm_core_per_image(ds_tm_2_runner_image);
            break;
    }
#endif
    BDMF_TRACE_ERR("Invalid tm_index %d\n", tm_index);
    return BDMF_ERR_INTERNAL; /* should neverbe  here */
}

int drv_qm_get_tm_core(uint16_t tm_index, rdpa_traffic_dir dir)
{
    int ret_val;
    if (dir == rdpa_dir_ds)
    {
        ret_val = drv_qm_get_ds_tm_core(tm_index);
        return ret_val;
    }

    return drv_qm_get_tm_core_per_image(us_tm_runner_image);
}

int drv_qm_get_first_ds_queue_for_tm_index(uint16_t tm_index)
{
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
    return g_queue_locations.queue_ds_start;
#else
    switch (tm_index)
    {
        case 0:
            return QM_QUEUE_DS_TX_0_START;
            break;

        case 1:
            return QM_QUEUE_DS_TX_1_START;
            break;
        case 2:
            return QM_QUEUE_DS_TX_2_START;
            break;
    }
    return -1;
#endif
}

int drv_qm_get_last_ds_queue_for_tm_index(uint16_t tm_index)
{
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
    return g_queue_locations.queue_ds_end;
#else
    switch (tm_index)
    {
        case 0:
            return QM_QUEUE_DS_TX_0_END;
            break;

        case 1:
            return QM_QUEUE_DS_TX_1_END;
            break;
        case 2:
            return QM_QUEUE_DS_TX_2_END;
            break;
    }
    return -1;
#endif
}

int drv_qm_get_ds_start(uint16_t queue_index)
{
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
    return g_queue_locations.queue_ds_start;
#else
    if (queue_index >= QM_QUEUE_DS_TX_2_START && queue_index <= QM_QUEUE_DS_TX_2_END)
        return QM_QUEUE_DS_TX_2_START;
    else if (queue_index >= QM_QUEUE_DS_TX_1_START && queue_index <= QM_QUEUE_DS_TX_1_END)
        return QM_QUEUE_DS_TX_1_START;
    else if (queue_index >= QM_QUEUE_DS_TX_0_START && queue_index <= QM_QUEUE_DS_TX_0_END)
        return QM_QUEUE_DS_TX_0_START;
    else
    {
        /* probably US case to verify location */
        return QM_QUEUE_DS_START;
    }
#endif
}

int drv_qm_get_ds_tm_index(uint16_t queue_index)
{
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
    return 0;
#else
    if (queue_index >= QM_QUEUE_DS_TX_2_START && queue_index <= QM_QUEUE_DS_TX_2_END)
    {
        return 2;
    }
    else if (queue_index >= QM_QUEUE_DS_TX_1_START && queue_index <= QM_QUEUE_DS_TX_1_END)

    {
        return 1;
    }
    else if (queue_index >= QM_QUEUE_DS_TX_0_START && queue_index <= QM_QUEUE_DS_TX_0_END)
    {
        return 0;
    }
    else
    {
        return 0;
    }
#endif
}

uint16_t drv_qm_get_relative_queue_index(uint16_t queue_index)
{
    uint16_t queue_start;

    if (queue_index >= drv_qm_get_us_start() && queue_index <= drv_qm_get_us_end())
    {
        queue_start = drv_qm_get_us_start();
    }
    else if (queue_index >= drv_qm_get_sq_start() && queue_index <= drv_qm_get_sq_end())
    {
        queue_start = drv_qm_get_sq_start();
    }
    else /* DS */
    {
        queue_start =  drv_qm_get_ds_start(queue_index);
    }

    return queue_index - queue_start;
}

int drv_qm_get_runner_idx(uint16_t queue_index)
{
    if (queue_index >= drv_qm_get_us_start() && queue_index <= drv_qm_get_us_end())
        return get_runner_idx(us_tm_runner_image);

    if (queue_index >= drv_qm_get_sq_start() && queue_index <= drv_qm_get_sq_end())
        return get_runner_idx(service_queues_runner_image);

#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
    if (queue_index >= drv_qm_get_ds_start(0) && queue_index <= drv_qm_get_ds_end(0))
        return get_runner_idx(ds_tm_runner_image);
#else
    if (queue_index >= QM_QUEUE_DS_TX_0_START && queue_index <= QM_QUEUE_DS_TX_0_END)
        return get_runner_idx(ds_tm_runner_image);
    if (queue_index >= QM_QUEUE_DS_TX_1_START && queue_index <= QM_QUEUE_DS_TX_1_END)
        return get_runner_idx(ds_tm_1_runner_image);
    if (queue_index >= QM_QUEUE_DS_TX_2_START && queue_index <= QM_QUEUE_DS_TX_2_END)
        return get_runner_idx(ds_tm_2_runner_image);
#endif
    BDMF_TRACE_ERR("queue %u is invalid\n", queue_index);
    return 0;
}

int drv_qm_get_update_fifo_idx(uint16_t queue_index)
{
    if (queue_index >= drv_qm_get_us_start() && queue_index <= drv_qm_get_us_end())
        return US_TM_UPDATE_FIFO_THREAD_NUMBER;
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
    if (queue_index >= drv_qm_get_ds_start(0) && queue_index <= drv_qm_get_ds_end(0))
        return DS_TM_UPDATE_FIFO_THREAD_NUMBER;
#else
    if (queue_index >= QM_QUEUE_DS_TX_0_START && queue_index <= QM_QUEUE_DS_TX_0_END)
        return DS_TM_0_UPDATE_FIFO_THREAD_NUMBER;
    if (queue_index >= QM_QUEUE_DS_TX_1_START && queue_index <= QM_QUEUE_DS_TX_1_END)
        return DS_TM_1_UPDATE_FIFO_THREAD_NUMBER;
    if (queue_index >= QM_QUEUE_DS_TX_2_START && queue_index <= QM_QUEUE_DS_TX_2_END)
        return DS_TM_2_UPDATE_FIFO_THREAD_NUMBER;
#endif
    BDMF_TRACE_ERR("queue %u is invalid\n", queue_index);
    return 0;
}

int drv_qm_get_ds_end(uint16_t queue_index)
{
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
    return g_queue_locations.queue_ds_end;
#else
    if (queue_index >= QM_QUEUE_DS_TX_2_START && queue_index <= QM_QUEUE_DS_TX_2_END)
        return QM_QUEUE_DS_TX_2_END;
    else if (queue_index >= QM_QUEUE_DS_TX_1_START && queue_index <= QM_QUEUE_DS_TX_1_END)
        return QM_QUEUE_DS_TX_1_END;
    else if (queue_index >= QM_QUEUE_DS_TX_0_START && queue_index <= QM_QUEUE_DS_TX_0_END)
        return QM_QUEUE_DS_TX_0_END;
    else
    {
        /* probably US case to verify location */
        return QM_QUEUE_DS_END;
    }
#endif
}

int drv_qm_get_sq_start(void)
{
    return g_queue_locations.queue_service_start ;
}

int drv_qm_get_sq_end(void)
{
    return g_queue_locations.queue_service_end ;
}


bdmf_fastlock   qm_engine_lock[2];


#define QM_ERR_RETURN(err, fmt, args...) \
    do { \
        if (err) \
        { \
            bdmf_trace("ERR: QM: %s#%d: " fmt, __FUNCTION__, __LINE__, ## args);\
            return err; \
        } \
    } while (0)

#define RU_REQ_WRITE_CONST(i,b,r,v) \
    do { \
        uint32_t _v = v; \
        RU_REG_WRITE(i, b, r, _v);\
    } while (0)

/******************************************************************************/
/*                                                                            */
/* Types and values definitions                                               */
/*                                                                            */
/******************************************************************************/

/******************************************************************************/
/*                                                                            */
/* Macros definitions                                                         */
/*                                                                            */
/******************************************************************************/


/******************************************************************************/
/*                                                                            */
/* Global variables definitions                                               */
/*                                                                            */
/******************************************************************************/


/******************************************************************************/
/*                                                                            */
/* API functions implementations                                              */
/*                                                                            */
/******************************************************************************/

static inline void drv_qm_drop_counter_set(rdp_qm_queue_idx_t q_idx, uint32_t * data)
{
    uint32_t reg_drop_counter_counter = 0;
    RU_REG_RAM_WRITE(0, q_idx, QM, DROP_COUNTER_COUNTER, reg_drop_counter_counter);
}

static bdmf_boolean qm_initialized = 0;

/* Initialize and enable QM */
bdmf_error_t drv_qm_init(const qm_init_cfg *init_cfg)
{
    bdmf_error_t err;
    uint32_t i;

#if CHIP_VER < RDP_GEN_60
    bdmf_boolean fpm_pool_bp_enable, fpm_congestion_bp_enable;
    uint8_t fpm_prefetch_pending_req_limit, buff_size;
    qm_fpm_pool_thr fpm_pool_thr = {};
#else
    qm_fpm_ctrl fpm_ctrl = {};
#endif

    if (qm_initialized)
        return BDMF_ERR_ALREADY;

#if CHIP_VER < RDP_GEN_50

    /* Init UBUS slave */
    {
        qm_ubus_slave ubus_slave =
        {
            .vpb_base = QM_UBUS_SLV_VPB_BASE,
            .vpb_mask = QM_UBUS_SLV_VPB_MASK,
            .apb_base = QM_UBUS_SLV_APB_BASE,
            .apb_mask = QM_UBUS_SLV_APB_MASK,
            .dqm_base = QM_UBUS_SLV_DQM_BASE,
            .dqm_mask = QM_UBUS_SLV_DQM_MASK,
        };

        err = ag_drv_qm_ubus_slave_set(&ubus_slave);
        QM_ERR_RETURN(err, "ag_drv_qm_ubus_slave_set()\n");
    }

    /* Init BBH_TX */
    RU_REQ_WRITE_CONST(0, QM, BBH_TX_QM_BBHTX_COMMON_CONFIGURATIONS_BBCFG_1_TX, QM_BBH_TX_BBCFG_1_TX);
    RU_REQ_WRITE_CONST(0, QM, BBH_TX_QM_BBHTX_COMMON_CONFIGURATIONS_SDMACFG_TX, QM_BBH_TX_SDMACFG_TX);
    RU_REQ_WRITE_CONST(0, QM, BBH_TX_QM_BBHTX_COMMON_CONFIGURATIONS_DFIFOCTRL, QM_BBH_TX_DFIFOCTRL);
    RU_REQ_WRITE_CONST(0, QM, BBH_TX_QM_BBHTX_LAN_CONFIGURATIONS_PDSIZE, QM_BBH_TX_LANCFG_PDSIZE);

    /* Init DMA */
#if !defined(BCM6858)
    RU_REQ_WRITE_CONST(0, QM, BBH_TX_QM_BBHTX_COMMON_CONFIGURATIONS_DMACFG_TX, QM_BBH_TX_SDMACFG_TX);
    for (i = 0; i < 8; i++)
    {
        ag_drv_qm_dma_qm_dma_config_num_of_reads_set(i, QM_DMA_NUM_READS);
        ag_drv_qm_dma_qm_dma_config_num_of_writes_set(i, QM_DMA_NUM_WRITES);
    }
    ag_drv_qm_dma_qm_dma_config_periph_source_set(0, QM_DMA_PERIPH_RX_SOURCE, QM_DMA_PERIPH_TX_SOURCE);
    ag_drv_qm_dma_qm_dma_config_max_otf_set(QM_DMA_PERIPH_MAX_OTF);
#else
    RU_REQ_WRITE_CONST(0, QM, DMA_QM_DMA_CONFIG_NUM_OF_READS, QM_DMA_NUM_READS);
    RU_REQ_WRITE_CONST(0, QM, DMA_QM_DMA_CONFIG_PERIPH_SOURCE, QM_DMA_PERIPH_SOURCE);
    RU_REQ_WRITE_CONST(0, QM, DMA_QM_DMA_CONFIG_MAX_OTF, QM_DMA_PERIPH_MAX_OTF);
#endif
#endif
    /*
     * Init QM
     */
    /* We leave most registers at their reset values
     * - FPM_PREFETCH_CONTROL
     * - DDR_CONGESTION_CONTROL
     * - FPM_POOLS
     * - [FPM_USR_GRP]
     * - FPM_RUNNER_GRP - all groups are disabled
     * - CPU_GRP - all groups are disabled
     * - WRED profile[0-13] - pass all
     * - COPY_DECISION_PROFILE
     */

    /* Set UG thresholds to default */
    err = update_fpm_budget();
    QM_ERR_RETURN(err, "ag_drv_qm_fpm_ug_thr_set()\n");

    /* Drop counters behavior */
    {
        qm_drop_counters_ctrl drop_ctrl = {};
        ag_drv_qm_drop_counters_ctrl_get(&drop_ctrl);

        drop_ctrl.exclusive_dont_drop = 1;
#if CHIP_VER < RDP_GEN_60
        drop_ctrl.exclusive_dont_drop_bp_en = 1;
#else
        drop_ctrl.dqmol_jira_973_fix_enable = 1;
#endif
        drop_ctrl.qm_preserve_pd_with_fpm = 0;   /* should be 0 drop according to precedence not if fpm is already allocated */
        drop_ctrl.fpm_buffer_global_res_enable = 0; /* 6858/46: Must be set to zero at all times. 6856: MBR activation flag will */
                                                    /* be activated upon feature configuration.                                  */
#if CHIP_VER >= RDP_GEN_40 &&!defined(BCM63158) && !defined(BCM6846)
        /* Note:
         * 4th GEN - '1' is for setting residue buffer of 128B, 6846/63158 supporting only 64B
         * 5th/6th GENs - value should be '1' (reset value), 0 is for debug only
         */
        drop_ctrl.qm_residue_per_queue = 1;
#endif
#if defined(BCM6858)
        drop_ctrl.close_aggregation_on_timeout_d = init_cfg->is_close_agg_disable;
#else
        drop_ctrl.close_aggregation_on_timeout_disable = init_cfg->is_close_agg_disable;
#endif

        if (init_cfg->is_counters_read_clear)
        {
            drop_ctrl.read_clear_bytes = 1;
            drop_ctrl.read_clear_pkts = 1;
        }
        if (!init_cfg->is_drop_counters_enable)
        {
            drop_ctrl.disable_wrap_around_bytes = 1;
            drop_ctrl.disable_wrap_around_pkts = 1;
        }

#if defined(EPON)
#if defined(BCM6858)
        drop_ctrl.ghost_rpt_update_after_close_a = 1;
#else
        drop_ctrl.ghost_rpt_update_after_close_agg_en = 1;
#endif
#endif
        err = ag_drv_qm_drop_counters_ctrl_set(&drop_ctrl);
        QM_ERR_RETURN(err, "ag_drv_qm_drop_counters_ctrl_set()\n");
    }

#if (CHIP_VER < RDP_GEN_60)
    fpm_pool_thr.higher_thr = 2;
    fpm_pool_thr.lower_thr = 2;

    err = ag_drv_qm_fpm_pool_thr_set(0, &fpm_pool_thr);
    QM_ERR_RETURN(err, "ag_drv_qm_fpm_pool_thr_set()\n");
    err = ag_drv_qm_fpm_pool_thr_set(1, &fpm_pool_thr);
    QM_ERR_RETURN(err, "ag_drv_qm_fpm_pool_thr_set()\n");
    err = ag_drv_qm_fpm_pool_thr_set(2, &fpm_pool_thr);
    QM_ERR_RETURN(err, "ag_drv_qm_fpm_pool_thr_set()\n");
    err = ag_drv_qm_fpm_pool_thr_set(3, &fpm_pool_thr);
    QM_ERR_RETURN(err, "ag_drv_qm_fpm_pool_thr_set()\n");
#endif

    err = ag_drv_qm_fpm_base_addr_set(init_cfg->fpm_base);
    QM_ERR_RETURN(err, "ag_drv_qm_fpm_base_addr_set()\n");

    err = ag_drv_qm_global_cfg_fpm_coherent_base_addr_set(init_cfg->fpm_base);
    QM_ERR_RETURN(err, "ag_drv_qm_fpm_base_addr_set()\n");

#if CHIP_VER < RDP_GEN_60
    err =  ag_drv_qm_fpm_ctrl_get(&fpm_pool_bp_enable, &fpm_congestion_bp_enable, &buff_size, &fpm_prefetch_pending_req_limit);

    /* pool backpressure enable */
    fpm_pool_bp_enable = 1;
    QM_ERR_RETURN(err, "ag_drv_qm_fpm_ctrl_get()\n");
    err = ag_drv_qm_fpm_ctrl_set(fpm_pool_bp_enable, fpm_congestion_bp_enable, init_cfg->fpm_buf_size, fpm_prefetch_pending_req_limit);
#else
    err = ag_drv_qm_fpm_ctrl_get(&fpm_ctrl);
    fpm_ctrl.fpm_pool_bp_enable = 1;
    fpm_ctrl.fpm_prefetch_min_pool_size = init_cfg->fpm_buf_size;
    /* we have to set token size granularity to 256 bytes for MPM */
    fpm_ctrl.fpm_prefetch_granularity = p_dpi_cfg->fpm_buf_size_mode;  /* 256x/320x mode */
#ifdef RUNNER_MPM_SUPPORT
    fpm_ctrl.fpm_override_bb_id_en = 1;
    fpm_ctrl.fpm_override_bb_id_value = BB_ID_MPM;
#endif
    err = ag_drv_qm_fpm_ctrl_set(&fpm_ctrl);
#endif
    QM_ERR_RETURN(err, "ag_drv_qm_fpm_ctrl_set()\n");

    err = ag_drv_qm_ddr_sop_offset_set(init_cfg->ddr_sop_offset[0], init_cfg->ddr_sop_offset[1]);
    QM_ERR_RETURN(err, "ag_drv_qm_ddr_sop_offset_set()\n");

#if defined(POOLNUM_ENHANCEMENT)
    {
        uint16_t pool_0_size, pool_1_size, pool_2_size, pool_3_size;

        err = ag_drv_qm_global_cfg_fpm_mpm_enhancement_pool_size_tokens_set(
                  init_cfg->pool_token_num[0], init_cfg->pool_token_num[1],
                  init_cfg->pool_token_num[2], init_cfg->pool_token_num[3]);

        pool_0_size = init_cfg->pool_token_num[0] * init_cfg->token_size;
        if (pool_0_size > ((1 << QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_POOL_0_NUM_OF_BYTES_FIELD_WIDTH) - 1))
            pool_0_size = ((1 << QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_POOL_0_NUM_OF_BYTES_FIELD_WIDTH) - 1);

        pool_1_size = init_cfg->pool_token_num[1] * init_cfg->token_size;
        if (pool_1_size > ((1 << QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_POOL_1_NUM_OF_BYTES_FIELD_WIDTH) - 1))
            pool_1_size = ((1 << QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_POOL_1_NUM_OF_BYTES_FIELD_WIDTH) - 1);

        pool_2_size = init_cfg->pool_token_num[2] * init_cfg->token_size;
        if (pool_2_size > ((1 << QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_POOL_2_NUM_OF_BYTES_FIELD_WIDTH) - 1))
            pool_2_size = ((1 << QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_POOL_2_NUM_OF_BYTES_FIELD_WIDTH) - 1);

        pool_3_size = init_cfg->pool_token_num[3] * init_cfg->token_size;
        if (pool_3_size > ((1 << QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_POOL_3_NUM_OF_BYTES_FIELD_WIDTH) - 1))
            pool_3_size = ((1 << QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_POOL_3_NUM_OF_BYTES_FIELD_WIDTH) - 1);

        err = ag_drv_qm_global_cfg_fpm_mpm_enhancement_pool_0_1_size_byte_set(pool_0_size, pool_1_size);
        err = ag_drv_qm_global_cfg_fpm_mpm_enhancement_pool_2_3_size_byte_set(pool_2_size, pool_3_size);

#if (CHIP_VER == RDP_GEN_61) /* Remained DSL platforms */
        drv_qm_data_path_qm_aggregation_init();
#endif
    }
#endif

    /* Configure DROP_ALL WRED and CPU_RX profiles */
    {
        /* DROP_ALL WRED profile */
        qm_wred_profile_cfg wred_cfg = {};
        err = ag_drv_qm_wred_profile_cfg_set(QM_WRED_PROFILE_DROP_ALL, &wred_cfg);
        QM_ERR_RETURN(err, "ag_drv_qm_wred_profile_cfg_set()\n");
        /* CPU_RX WRED profile */
        wred_cfg.min_thr0 = QM_WRED_PROFILE_CPU_RX_THR_MIN;
        wred_cfg.min_thr1 = QM_WRED_PROFILE_CPU_RX_THR_MAX;
        wred_cfg.max_thr0 = QM_WRED_PROFILE_CPU_RX_THR_MIN;
        wred_cfg.max_thr1 = QM_WRED_PROFILE_CPU_RX_THR_MAX;
        err = ag_drv_qm_wred_profile_cfg_set(QM_WRED_PROFILE_CPU_RX, &wred_cfg);
        QM_ERR_RETURN(err, "ag_drv_qm_wred_profile_cfg_set()\n");
    }

    /* Initialize all minimum buffer reservation profiles */
#if CHIP_VER >= RDP_GEN_42
    for (i = 0; i < QM_MBR_PROFILE__NUM_OF; i++)
    {
        ag_drv_qm_fpm_buffer_reservation_data_set(i, 0);
    }
#endif

#ifdef RUNNER_MPM_SUPPORT
#define QM_TOP_MPM_ROUTE 8
    err = ag_drv_qm_bb_route_ovr_set(0, 1, BB_ID_FPM, QM_TOP_MPM_ROUTE);
#endif

    /* Clear Q context SRAM */
    {
        qm_q_context ctx = {.wred_profile = QM_WRED_PROFILE_DROP_ALL};
        for (i = 0; i < MAX_TX_QUEUES__NUM_OF; i++)
        {
            err = ag_drv_qm_q_context_set(i, &ctx);
        }
    }
#if CHIP_VER<RDP_GEN_61 || defined(RDP_NO_RUNNER_HW)
#ifdef QM_TOTAL_VALID_COUNTER_LEGACY_STRUCTURE
    for (i = 0; i < MAX_TX_QUEUES__NUM_OF*2; i++)
    {
        ag_drv_qm_total_valid_cnt_set(i, 0);
        ag_drv_qm_dqm_valid_cnt_set(i, 0);
        drv_qm_drop_counter_set(i, 0);
    }
#else
    for (i = 0; i < MAX_TX_QUEUES__NUM_OF*4; i++)
    {
        ag_drv_qm_total_valid_cnt_set(i, 0);
    }
    for (i = 0; i < MAX_TX_QUEUES__NUM_OF*2; i++)
    {
        ag_drv_qm_dqm_valid_cnt_set(i, 0);
        drv_qm_drop_counter_set(i, 0);
    }
#endif
    /* each queue has: counter - 4 bytes ; overhead - 4 bytes*/
    for (i = 0; i < QM_NUM_REPORTED_QUEUES*2; i++)
    {
        ag_drv_qm_epon_q_byte_cnt_set(i, 0);
    }
#else
    {
        int num_of_queues;
        switch(MAX_TX_QUEUES__NUM_OF)
        {
            case 96:
                num_of_queues = 0;
                break;
            case 128:
                num_of_queues = 1;
                break;
            case 160:
                num_of_queues = 2;
                break;
            case 288:
                num_of_queues = 3;
                break;
#if (CHIP_VER >= RDP_GEN_62)
            case 448:
                num_of_queues = 4;
                break;
#endif
            default:
                BDMF_TRACE_RET(BDMF_ERR_PARM, "unsupported num of queues size for hw init: %d\n", MAX_TX_QUEUES__NUM_OF);
                break;

        }
        ag_drv_qm_global_cfg_mem_auto_init_set(1, 7, num_of_queues);
#ifndef CONFIG_BRCM_QEMU_NO_INDIRECT
        {
            bdmf_boolean mem_init_done;
            do
            {
                ag_drv_qm_global_cfg_mem_auto_init_sts_get(&mem_init_done);
            } while (!mem_init_done);
        }
#endif

    }
#endif
    /* QM DDR congestion thresholds update*/
    {
        int32_t rc;
        qm_ddr_cong_ctrl ddr_cong_ctrl;

        rc = ag_drv_qm_ddr_cong_ctrl_get(&ddr_cong_ctrl);
        ddr_cong_ctrl.ddr_bytes_lower_thr = DEF_QM_DDR_CONG_LOWER_THR;
        ddr_cong_ctrl.ddr_bytes_mid_thr = DEF_QM_DDR_CONG_MIDDLE_THR;
        ddr_cong_ctrl.ddr_bytes_higher_thr = DEF_QM_DDR_CONG_HIGHER_THR;
        rc = rc ? rc : ag_drv_qm_ddr_cong_ctrl_set(&ddr_cong_ctrl);
    }

    /* init qm engine locks*/
    bdmf_fastlock_init(&qm_engine_lock[0]);
    bdmf_fastlock_init(&qm_engine_lock[1]);


    qm_initialized = 1;

    return BDMF_ERR_OK;
}

int drv_qm_dbr_counters_init(int wantype, rdpa_speed_type speed)
{
    int rc;
    qm_epon_overhead_ctrl epon_counter_cfg = {};
    qm_drop_counters_ctrl drop_ctrl = {};
    /* DBR reporting counters init */
    rc = ag_drv_qm_epon_overhead_ctrl_get(&epon_counter_cfg);

    if (wantype == MAC_TYPE_EPON)
        epon_counter_cfg.fec_ipg_length = QM_EPON_IPG_DEFAULT_LENGTH;
    else
        epon_counter_cfg.fec_ipg_length = 0;

    if (wantype == MAC_TYPE_XEPON)
    {
        if (rdpa_is_epon_ae_mode() && ((speed == rdpa_speed_1g) || (speed == rdpa_speed_2_5g)))
            epon_counter_cfg.epon_line_rate = 0;
        else
            epon_counter_cfg.epon_line_rate = 1;
    }
    else
        epon_counter_cfg.epon_line_rate = 0;

    rc = rc ? rc : ag_drv_qm_epon_overhead_ctrl_set(&epon_counter_cfg);

    rc = rc ? rc : ag_drv_qm_drop_counters_ctrl_get(&drop_ctrl);
    /* every packet length added ghost counters, QM round up to 4. */
    drop_ctrl.gpon_dbr_ceil = (wantype == MAC_TYPE_XGPON) ? 1 : 0;
    rc = rc ? rc : ag_drv_qm_drop_counters_ctrl_set(&drop_ctrl);

    return rc;
}

void drv_qm_drop_counter_clr(void)
{
    uint32_t i;

    for (i = 0; i < MAX_TX_QUEUES__NUM_OF*2; i++)
    {
        drv_qm_drop_counter_set(i, 0);
    }
}

bdmf_error_t drv_qm_fpm_min_pool_get(uint16_t* fpm_min_pool_size)
{
#if CHIP_VER < RDP_GEN_60
    qm_fpm_ctrl_cfg fpm_ctrl_cfg = {};
    bdmf_error_t rc = ag_drv_qm_fpm_ctrl_get(&(fpm_ctrl_cfg.fpm_pool_bp_enable),
            &(fpm_ctrl_cfg.fpm_congestion_bp_enable),
            &(fpm_ctrl_cfg.fpm_prefetch_min_pool_size),
            &(fpm_ctrl_cfg.fpm_prefetch_pending_req_limit));
#else
    qm_fpm_ctrl fpm_ctrl_cfg = {};
    bdmf_error_t rc = ag_drv_qm_fpm_ctrl_get(&fpm_ctrl_cfg);
#endif

    static const uint16_t pool_sizes[2][4] = {
        { FPM_BASIC_TOKEN_SIZE_256, FPM_BASIC_TOKEN_SIZE_512, FPM_BASIC_TOKEN_SIZE_1024, FPM_BASIC_TOKEN_SIZE_2048 },
        { FPM_BASIC_TOKEN_SIZE_320, FPM_BASIC_TOKEN_SIZE_640, FPM_BASIC_TOKEN_SIZE_1280, FPM_BASIC_TOKEN_SIZE_2560 }
    };

    if (rc)
        return rc;

    *fpm_min_pool_size = pool_sizes[p_dpi_cfg->fpm_buf_size_mode][fpm_ctrl_cfg.fpm_prefetch_min_pool_size];

    return BDMF_ERR_OK;
}

bdmf_error_t drv_qm_exit(void)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/* Configure queue */
bdmf_error_t drv_qm_queue_config(rdp_qm_queue_idx_t q_idx, qm_q_context *cfg)
{
    bdmf_error_t err = BDMF_ERR_OK;

    /* Setup queue profile */
    err = ag_drv_qm_q_context_set(q_idx, cfg);

    return err;
}

/* Get Configure queue */
bdmf_error_t drv_qm_queue_get_config(rdp_qm_queue_idx_t q_idx, qm_q_context *cfg)
{
    bdmf_error_t err = BDMF_ERR_OK;

    /* Setup queue profile */
    err = ag_drv_qm_q_context_get(q_idx, cfg);

    return err;
}
extern bdmf_error_t rdpa_rdd_tx_queue_flush(int rdp_queue_index, bdmf_boolean is_wait, bdmf_boolean dont_delete_wred_profile);

/* Flush queue */

bdmf_error_t drv_qm_queue_flush(rdp_qm_queue_idx_t q_idx)
{
    bdmf_error_t err;
    uint8_t old_profile;
    qm_q_context qm_queue_ctx;
    err = ag_drv_qm_q_context_get(q_idx, &qm_queue_ctx);
    if (err)
        return err;

    old_profile = qm_queue_ctx.wred_profile;
    err = rdpa_rdd_tx_queue_flush(q_idx, 0, 1);
    qm_queue_ctx.wred_profile = old_profile;

    /* regardless of flushing errors, we should restore the queue's context */
    if (err)
        ag_drv_qm_q_context_set(q_idx, &qm_queue_ctx);
    else
        err = ag_drv_qm_q_context_set(q_idx, &qm_queue_ctx);

    return err;
}

/* Flush and disable queue */
bdmf_error_t drv_qm_queue_disable(rdp_qm_queue_idx_t q_idx, bdmf_boolean flush)
{
    bdmf_error_t err;

    /* Disable in DQM */
    err = ag_drv_dqm_dqmol_cfgb_set(q_idx, 0);

    /* Flush if necessary */
    if (flush)
    {
        err = err ? err : drv_qm_queue_flush(q_idx);
    }

    return err;
}

/* Enable queue. Must be configured first */
bdmf_error_t drv_qm_queue_enable(rdp_qm_queue_idx_t q_idx)
{
    bdmf_error_t rc;

    rc = ag_drv_dqm_dqmol_cfgb_set(q_idx, 1);

    return rc;
}
/**************************************************************************************
 * force_copy_ddr_on_queue - enable, disable copy to ddr flag on queue
 * ASSUMPTION: queue should be dissabled and flushed before calling to this function
 * INPUT PARAMS: queue index, enable/disable copy flag
 * OUTPUT: err/ok flag
 **************************************************************************************/
bdmf_error_t force_copy_ddr_on_queue(rdp_qm_queue_idx_t q_idx, bdmf_boolean copy_to_ddr, uint32_t is_epon_wan, tx_mirror_agg_t *mirror_agg)
{
    qm_q_context q_cfg = {};
    bdmf_error_t rc;

    if (is_epon_wan)
        drv_qm_queue_disable(q_idx, 0);

    rc = drv_qm_queue_get_config(q_idx, &q_cfg);

#if CHIP_VER < RDP_GEN_62
    q_cfg.copy_to_ddr = copy_to_ddr;
#else
    q_cfg.copy_dec_profile = copy_to_ddr? QM_COPY_DEC_PROFILE_COPY_TO_DDR:QM_COPY_DEC_PROFILE_LOW;
#endif

    /* If copy to DDR set, reset ddr_copy_disable*/
    q_cfg.ddr_copy_disable = copy_to_ddr ? 0 : q_cfg.ddr_copy_disable;
    if (mirror_agg->if_change_agg)
        q_cfg.aggregation_disable = mirror_agg->dont_agg_val;

    rc = rc ? rc : drv_qm_queue_config(q_idx, &q_cfg);
    if (is_epon_wan)
        rc = rc ? rc : drv_qm_queue_enable(q_idx);;

    return rc;
}


int drv_qm_config_clock_autogate(bdmf_boolean auto_gate, uint8_t timer_val)
{
     qm_clk_gate_clk_gate_cntrl qm_ctrl;

     ag_drv_qm_clk_gate_clk_gate_cntrl_get(&qm_ctrl);
     qm_ctrl.bypass_clk_gate = auto_gate ? 0 : 1;
     qm_ctrl.timer_val = timer_val;
     ag_drv_qm_clk_gate_clk_gate_cntrl_set(&qm_ctrl);
     return 0;
}

/***************************************************************
 *  drv_qm_drop_stat_get - get QM statistics from HW
 *  INPUT PARAMS:
 *      qm_drop_stat - pointer to structure of QM drop statistics
 ***********************************************************/
int drv_qm_drop_stat_get(drv_qm_drop_cntr_t *qm_drop_stat)
{
    int rc, i;

    memset(qm_drop_stat, 0, sizeof(drv_qm_drop_cntr_t));
    rc = ag_drv_qm_wred_drop_cnt_get(&qm_drop_stat->qm_wred_drop);

#if CHIP_VER >= RDP_GEN_62
    rc = ag_drv_qm_global_egress_aqm_drop_counter_get(&qm_drop_stat->aqm_drop);
#endif

    for (i = 0; i < NUM_OF_FPM_UG && !rc; i++)
        rc = ag_drv_qm_fpm_grp_drop_cnt_get(i, &qm_drop_stat->qm_fpm_grp_drop[i]);

    for (i = 0; i < NUM_OF_FPM_POOLS && !rc; i++)
        rc = ag_drv_qm_fpm_pool_drop_cnt_get(i, &qm_drop_stat->qm_fpm_prefetch_drop[i]);

    rc = rc ? rc : ag_drv_qm_fpm_congestion_drop_cnt_get(&qm_drop_stat->qm_fpm_cong_drop);
    rc = rc ? rc : ag_drv_qm_ddr_pd_congestion_drop_cnt_get(&qm_drop_stat->qm_ddr_pd_cong_drop);
    rc = rc ? rc : ag_drv_qm_ddr_byte_congestion_drop_cnt_get(&qm_drop_stat->qm_ddr_byte_cong_drop);
    rc = rc ? rc : ag_drv_qm_qm_pd_congestion_drop_cnt_get(&qm_drop_stat->qm_pd_cong_drop);
    rc = rc ? rc : ag_drv_qm_psram_egress_cong_drp_cnt_get(&qm_drop_stat->qm_psram_egress_cong_drop);
    return rc;
}

int drv_qm_get_number_of_extra_mbr(void)
{
#if CHIP_VER >= RDP_GEN_42
    int temp = 0;
    int i;
    for (i = 1; i < QM_MBR_PROFILE__NUM_OF; i++)
    {
        temp = temp + ((mbr_profile[i].attached_ds_q_num + mbr_profile[i].attached_us_q_num) * (mbr_profile[i].token_threshold));
    }
    BDMF_TRACE_DBG("number of required mbr profiles are = %d\n", temp);
    return temp;
#else
    return 0;
#endif
}

bdmf_error_t drv_qm_fpm_buffer_reservation_profile_cfg(uint8_t profile_id, uint16_t token_threshold)
{
    bdmf_error_t err;

#if CHIP_VER >= RDP_GEN_42

    /* for 6856 there is a 16 bit dedicated register for each profile threshold */
    /* but only bits [11:4] are used. verify threshold is not lower than min resolution(round up)*/
    token_threshold = ((token_threshold + QM_MBR_PROFILE_RESOLUTION - 1) / QM_MBR_PROFILE_RESOLUTION) * QM_MBR_PROFILE_RESOLUTION;
    err = ag_drv_qm_fpm_buffer_reservation_data_set(profile_id, token_threshold);
#else
    /* for all platforms but 6856 there are 2 registers, 8bit per profile. starting from profile 0 to 7*/
    uint8_t  reg_idx = profile_id / 4; /* register address offset */
    uint8_t  int_idx = profile_id & 0x3; /* internal location profile_id%4 */
    uint8_t  res_thr[4];
    uint32_t range_check;

    err = ag_drv_qm_global_cfg_qm_fpm_buffer_grp_res_get(reg_idx, &res_thr[0], &res_thr[1], &res_thr[2], &res_thr[3]);

    /* calculate KB threshold. We can't take a worst case of single PD per token, in case of 1 - hard coded for 512*/
    if (token_threshold == 1)
        range_check = 1;
    else
        range_check = ((uint32_t)token_threshold) * p_dpi_cfg->fpm_buf_size / RDD_MBR_BUFFER_SIZE_QUANTUM;

    /* Test uint_8 compliance */
    if (range_check >= (1U<<8))
    {
        BDMF_TRACE_ERR("%d packet buffers cannot be configured with packet_buffer_size=%d. Total reserved must be lower then 128Kb\n",
            token_threshold, p_dpi_cfg->fpm_buf_size);
        return BDMF_ERR_RANGE;
    }
    res_thr[int_idx] = (uint8_t)range_check;

    err = err ? err : ag_drv_qm_global_cfg_qm_fpm_buffer_grp_res_set(reg_idx, res_thr[0], res_thr[1], res_thr[2], res_thr[3]);
#endif

    return err;
}

#if CHIP_VER >= RDP_GEN_42
bdmf_error_t drv_qm_fpm_buffer_global_res_set(bdmf_boolean enable)
{
    int rc;
    qm_drop_counters_ctrl drop_ctrl;

    rc = ag_drv_qm_drop_counters_ctrl_get(&drop_ctrl);
    drop_ctrl.fpm_buffer_global_res_enable = enable;
    rc = rc ? rc : ag_drv_qm_drop_counters_ctrl_set(&drop_ctrl);

    return rc;
}
#endif




bdmf_boolean is_qm_queue_aggregation_context_valid(uint16_t qm_queue)
{
    uint32_t reg_idx, bit_idx, context_valid;
    int rc = 0;

    reg_idx = qm_queue / 32;
    bit_idx = qm_queue % 32;
    rc = ag_drv_qm_aggr_context_get(reg_idx, &context_valid);
    if (rc)
    {
        BDMF_TRACE_ERR("ag_drv_qm_aggr_context_get returned %d for reg_idx=%d\n", rc, reg_idx);
        return 0;
    }
    if (context_valid & (1 << bit_idx))
        return 1;

    return 0;
}

bdmf_error_t drv_qm_merge_us_epon_queue_reservation(void)
{
    /* merge of US and EPON queue, since EPON is not used */
    if ((g_queue_locations.queue_us_end + 1) == g_queue_locations.queue_us_epon_start)
    {
        g_queue_locations.queue_us_end = g_queue_locations.queue_us_epon_end;
        g_queue_locations.queue_us_epon_start = QM_ILLEGAL_QUEUE;
        g_queue_locations.queue_us_epon_end = QM_ILLEGAL_QUEUE;
        drv_qm_update_queue_tables();

        bdmf_trace("%s:%d:changed US QUEUE reservation: us_start = %d, us_end = %d, "
                   "epon_start = %d, epon_end = %d\n", __func__, __LINE__,
                   g_queue_locations.queue_us_start,
                   g_queue_locations.queue_us_end,
                   g_queue_locations.queue_us_epon_start,
                   g_queue_locations.queue_us_epon_end);
    }
    return BDMF_ERR_OK;

}

#if (CHIP_VER >= RDP_GEN_62)
int drv_qm_data_path_qm_aggregation_init(void)
{
    qm_global_cfg_aggregation_ctrl global_cfg_aggregation_ctrl;
    uint8_t fpm_pool_id;
    int rc;
    bbh_tx_common_configurations_general_cfg cfg ={
            .dsdma = 1,
            .agg640 = 1,
            .pair256 = 1,
            .macdrop = 0,
            .embhdr = 1,
            .ecnrmrk = 1,
            .dblsop = 0,
            .fpmini = 1,
            .crdtfix = 0,
            .discopycrdt = 0,
            .cntraddcrc = 1
            };

    /* bbh tx configuration */
    rc = ag_drv_bbh_tx_common_configurations_general_cfg_set(BBH_TX_ID_LAN0, &cfg);  /* dsdma , agg640 */
#if !defined(TOTAL_DMA_COUNT_2)
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_general_cfg_set(BBH_TX_ID_LAN1, &cfg);  /* dsdma , agg640 */
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_general_cfg_set(BBH_TX_ID_LAN2, &cfg);  /* dsdma , agg640 */
#endif
    cfg.discopycrdt = 1;
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_general_cfg_set(BBH_ID_QM_COPY, &cfg);  /* dsdma , agg640 */

    /* QM: */
    
    /* Configure the global_cfg_aggregation_ctrl's maximum aggregation bytes.
     * Albeit missing documentation, HW requires this 10 bit value be aligned to 8.
     */
    global_cfg_aggregation_ctrl.max_agg_bytes = 1016;
#if !defined(QM_AGGREGATION_1K)
    if (p_dpi_cfg->fpm_buf_size_mode == 1)
    {
        if ((p_dpi_cfg->fpm_buf_size == FPM_BUF_SIZE_320) || (p_dpi_cfg->fpm_buf_size == FPM_BUF_SIZE_640))
        {
            global_cfg_aggregation_ctrl.max_agg_bytes = 640;
        }
    }
    else if ((p_dpi_cfg->fpm_buf_size == FPM_BUF_SIZE_256) || (p_dpi_cfg->fpm_buf_size == FPM_BUF_SIZE_512))
    {
        global_cfg_aggregation_ctrl.max_agg_bytes = 512;
    }
#endif

    global_cfg_aggregation_ctrl.max_agg_pkts = 3;
    global_cfg_aggregation_ctrl.agg_ovr_512b_en = 1;
    global_cfg_aggregation_ctrl.max_agg_pkt_size = 511; /* There are only 9 bits in the plen_x fields of the AGGREGATED_PD_DESCRIPTOR */
    global_cfg_aggregation_ctrl.min_agg_pkt_size = 64;  /* HW requires that this value must be aligned to 8 */
    rc = rc ? rc : ag_drv_qm_global_cfg_aggregation_ctrl_set(&global_cfg_aggregation_ctrl);

    if (global_cfg_aggregation_ctrl.max_agg_bytes > p_dpi_cfg->fpm_buf_size)
    {
        fpm_pool_id = FPM_POOL_ID_2;
    }
    else
    {
        fpm_pool_id = FPM_POOL_ID_3;
    }

    rc = rc ? rc : ag_drv_qm_global_cfg_aggregation_ctrl2_set(1, fpm_pool_id);

    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_ddrcfg_tx2_set(BBH_TX_ID_LAN0, fpm_pool_id, fpm_pool_id);
#if !defined(TOTAL_DMA_COUNT_2)
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_ddrcfg_tx2_set(BBH_TX_ID_LAN1, fpm_pool_id, fpm_pool_id);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_ddrcfg_tx2_set(BBH_TX_ID_LAN2, fpm_pool_id, fpm_pool_id);
#endif
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_ddrcfg_tx2_set(BBH_ID_QM_COPY, fpm_pool_id, fpm_pool_id);

    return rc;
}
#elif (CHIP_VER == RDP_GEN_61) /* Remained DSL platforms */
int drv_qm_data_path_qm_aggregation_init(void)
{
    int rc;

#ifdef AGGREGATION_640
    qm_global_cfg_aggregation_ctrl global_cfg_aggregation_ctrl;
    int bbh_id;
    uint16_t pool_sizes[NUM_OF_FPM_POOLS];
    int i;

    /* the current compilation flag only enables for 640 byte QM aggregation context;
     * however, from register definition, it seems to be able to support up to
     * 1016 byte (field is 10-bit size, but size has to be 8 bytes' multiple.
     * HW only verifies 640 bytes in QM.  63146 to
     * only increase it to 640 byte */
    /* QM: */
    rc = ag_drv_qm_global_cfg_aggregation_ctrl_get(&global_cfg_aggregation_ctrl);

    /*  for token size 256 bytes, since we are limited to pool#2 and #3, then
     *  we only configure the max_agg_bytes to 512, which is 2 tokens */
    if (p_dpi_cfg->fpm_buf_size == FPM_BUF_SIZE_256)
        global_cfg_aggregation_ctrl.max_agg_bytes = 512;
    else
        global_cfg_aggregation_ctrl.max_agg_bytes = 640;
    global_cfg_aggregation_ctrl.agg_ovr_512b_en = 1;

    /* Find the best match for the FPM/MPM pool to use for the packet aggregation pool. */
    ag_drv_qm_global_cfg_fpm_mpm_enhancement_pool_0_1_size_byte_get(&pool_sizes[0], &pool_sizes[1]);
    ag_drv_qm_global_cfg_fpm_mpm_enhancement_pool_2_3_size_byte_get(&pool_sizes[2], &pool_sizes[3]);
    for (i = NUM_OF_FPM_POOLS - 1; i >= 0; i--)
    {
        if (pool_sizes[i] > global_cfg_aggregation_ctrl.max_agg_bytes)
        {
            uint8_t agg_pool = i;

            if (pool_sizes[i] > (global_cfg_aggregation_ctrl.max_agg_bytes * 2))
            {
                /* The aggregation FPM/MPM pool has too much unused space which can cause
                 * QM FPM/MPM user group drops.  Use the next smallest pool. */
                if (i < NUM_OF_FPM_POOLS - 1)
                    agg_pool = i + 1;

                if (pool_sizes[agg_pool] < global_cfg_aggregation_ctrl.max_agg_bytes)
                {
                    /* The FPM/MPM pool selected is smaller than the max aggregation bytes.
                     * Change the max aggregation bytes to match the pool size. */
                    global_cfg_aggregation_ctrl.max_agg_bytes = pool_sizes[agg_pool];
                }
            }
            rc = rc ? rc : ag_drv_qm_global_cfg_aggregation_ctrl2_set(1, agg_pool);
            break;
        }
    }
    rc = rc ? rc : ag_drv_qm_global_cfg_aggregation_ctrl_set(&global_cfg_aggregation_ctrl);

    /* bbh tx configuration */
    for (bbh_id = BBH_TX_ID_FIRST; bbh_id < BBH_TX_ID_NUM; bbh_id++)
    {
#if defined(BCM63146)
        /* Note! bbh_tx_dsl has not been powered up yet, will need to
         * perform the following register update in bbh_tx_wan_init */
        if (bbh_id == BBH_TX_ID_DSL)
            continue;
#endif
        rc = rc ? rc : ag_drv_bbh_tx_common_configurations_general_cfg_set(bbh_id, 1, 1);  /* dsdma , agg640 */
    }
#else
    /* if not using the new englarged aggregation feature, then
     * aggregation context is 512 byte */
    if (p_dpi_cfg->fpm_buf_size == FPM_BUF_SIZE_256)
        rc = ag_drv_qm_global_cfg_aggregation_ctrl2_set(1, 2);
#endif

    return rc;
}
#endif


#ifdef USE_BDMF_SHELL

/******************************************************************************/
/*                                                                            */
/* Driver shell functions                                                     */
/*                                                                            */
/******************************************************************************/

static bdmfmon_handle_t qm_dir;

/* "init" handler
 * BDMFMON_MAKE_PARM( "fpm_base", "FPM_BASE", BDMFMON_PARM_HEX, 0),
 * BDMFMON_MAKE_PARM_RANGE( "ddr_sop0", "DDR SoP 0", BDMFMON_PARM_NUMBER, 0, 0, 255),
 * BDMFMON_MAKE_PARM_RANGE( "ddr_sop1", "DDR SoP 1", BDMFMON_PARM_NUMBER, 0, 0, 255),
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "clear_on_read", "Clear counters on read", bdmfmon_enum_bool_table, 0, "no"),
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "wrap_around", "Counters can wrap around", bdmfmon_enum_bool_table, 0, "yes") );
 */
static int _qm_cli_init_handler(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    qm_init_cfg cfg = {};

    cfg.fpm_base = parm[0].value.unumber;
    cfg.ddr_sop_offset[0] = parm[1].value.unumber;
    cfg.ddr_sop_offset[1] = parm[2].value.unumber;
    cfg.is_counters_read_clear = (bdmf_boolean)parm[3].value.number;
    cfg.is_drop_counters_enable = (bdmf_boolean)parm[4].value.number;

    return drv_qm_init(&cfg);
}

/* "qcfg" handler
 * BDMFMON_MAKE_PARM_RANGE( "idx", "Queue index", BDMFMON_PARM_NUMBER, 0, 0, 287),
 * BDMFMON_MAKE_PARM_RANGE( "wred", "WRED profile", BDMFMON_PARM_NUMBER, 0, 0, 15),
 * BDMFMON_MAKE_PARM_RANGE( "ug", "UG profile", BDMFMON_PARM_NUMBER, 0, 0, 3),
 * BDMFMON_MAKE_PARM_RANGE( "cd", "CD profile", BDMFMON_PARM_NUMBER, 0, 0, 7),
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "disable_copy", "Disable copy to DDR", bdmfmon_enum_bool_table, 0, "no"),
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "force_copy", "Force copy to DDR", bdmfmon_enum_bool_table, 0, "no"),
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "disable_aggregation", "Disable aggregation", bdmfmon_enum_bool_table, 0, "no"),
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "exclusive", "Exclusive priority", bdmfmon_enum_bool_table, 0, "no"),
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "802_1ae", "802_1ae support", bdmfmon_enum_bool_table, 0, "no"),
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "sci", "SCI support", bdmfmon_enum_bool_table, 0, "no"),
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "fec", "Enable FEC", bdmfmon_enum_bool_table, 0, "no"),
 * BDMFMON_MAKE_PARM_RANGE( "res_profile", "Min Buffer Reservation profile", 0, 0, 7));
 */
static int _qm_cli_qcfg_handler(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    qm_q_context cfg = {};
    uint16_t q_idx = (uint16_t)parm[0].value.number;
    cfg.wred_profile = parm[1].value.number;
    cfg.copy_dec_profile = parm[3].value.number;
    cfg.ddr_copy_disable = (bdmf_boolean)parm[4].value.number;
#if CHIP_VER < RDP_GEN_62
    cfg.copy_to_ddr = (bdmf_boolean)parm[5].value.number;
#endif
    cfg.aggregation_disable = (bdmf_boolean)parm[6].value.number;
    cfg.exclusive_priority = (bdmf_boolean)parm[7].value.number;
    cfg.q_802_1ae = (bdmf_boolean)parm[8].value.number;
    cfg.sci = (bdmf_boolean)parm[9].value.number;
    cfg.fec_enable = (bdmf_boolean)parm[10].value.number;
    cfg.res_profile = (bdmf_boolean)parm[11].value.number;

    return drv_qm_queue_config(q_idx, &cfg);
}


/* "qcfg_g_helper" function handler
 *  this function read modify write the Queues of start to end address
 *  makeaction is bit array to decide which action to do
 *  QM_CNFG_G_DISABLE_COPY_TO_DDR_S 0
 *  QM_CNFG_G_FORCE_COPY_TO_DDR_S   1
 *  QM_CNFG_G_DISABLE_AGGREGATION_S 2
 *
*/
static int _qm_cli_qcfg_g_helper(uint16_t startAddr, uint16_t endAddr, bdmf_boolean disableCopy, bdmf_boolean forceCopy, bdmf_boolean aggregation_disable, const uint16_t makeaction)
{
    bdmf_error_t err = BDMF_ERR_OK;
    qm_q_context cfg = {};
    uint16_t q_idx = 0;
    for (q_idx = startAddr; q_idx <= endAddr; q_idx++)
    {
        err = drv_qm_queue_get_config(q_idx, &cfg);
        if (err)
            return err;

        cfg.ddr_copy_disable = (makeaction & (1<<QM_CNFG_G_DISABLE_COPY_TO_DDR_S))? disableCopy:cfg.ddr_copy_disable;

#if CHIP_VER < RDP_GEN_62
        cfg.copy_to_ddr = (makeaction & (1<<QM_CNFG_G_FORCE_COPY_TO_DDR_S))? forceCopy:cfg.copy_to_ddr;
#else
        if (makeaction & (1<<QM_CNFG_G_FORCE_COPY_TO_DDR_S))
        {
            cfg.copy_dec_profile = forceCopy? QM_COPY_DEC_PROFILE_COPY_TO_DDR:QM_COPY_DEC_PROFILE_LOW;
        }
#endif

        cfg.aggregation_disable = (makeaction & (1<<QM_CNFG_G_DISABLE_AGGREGATION_S))? aggregation_disable:cfg.aggregation_disable;
        err = drv_qm_queue_config(q_idx, &cfg);
        if (err)
            return err;
    }
    return BDMF_ERR_OK;
}

/* "qcfg_g_disable_aggregation" handler
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "US", "up stream queues", bdmfmon_enum_bool_table, 0, "no"),
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "DS", "dp stream queues", bdmfmon_enum_bool_table, 0, "no"),
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "disable_aggregation", "Disable aggregation", bdmfmon_enum_bool_table, 0, "no"));
*/
static int _qm_cli_qcfg_g_disable_aggregation_handler(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_boolean us = (bdmf_boolean)parm[0].value.number;
    bdmf_boolean ds = (bdmf_boolean)parm[1].value.number;
    bdmf_error_t err = BDMF_ERR_OK ;
    if (us)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_us_start(), drv_qm_get_us_end(), 0,0, (bdmf_boolean)parm[2].value.number, 1<<QM_CNFG_G_DISABLE_AGGREGATION_S);
        if (err)
            return err;
    }

    if (ds)
    {
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(0), drv_qm_get_ds_end(0), 0, 0, (bdmf_boolean)parm[2].value.number, 1<<QM_CNFG_G_DISABLE_AGGREGATION_S);
#else
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(0), drv_qm_get_ds_end(0), 0, 0, (bdmf_boolean)parm[2].value.number, 1<<QM_CNFG_G_DISABLE_AGGREGATION_S);
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(1), drv_qm_get_ds_end(1), 0, 0, (bdmf_boolean)parm[2].value.number, 1<<QM_CNFG_G_DISABLE_AGGREGATION_S);
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(2), drv_qm_get_ds_end(2), 0, 0, (bdmf_boolean)parm[2].value.number, 1<<QM_CNFG_G_DISABLE_AGGREGATION_S);
#endif
        if (err)
            return err;
    }
    return BDMF_ERR_OK;
}

/* "qcfg_g_copy_to_ddr" handler
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "US", "up stream queues", bdmfmon_enum_bool_table, 0, "no"),
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "DS", "dp stream queues", bdmfmon_enum_bool_table, 0, "no"),
 * BDMFMON_MAKE_PARM_ENUM( "SQ", "service queues", bdmfmon_enum_bool_table, 0),
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "disable_copy", "Disable copy to DDR", bdmfmon_enum_bool_table, 0, "no"),
 * BDMFMON_MAKE_PARM_ENUM_DEFVAL( "force_copy", "Force copy to DDR", bdmfmon_enum_bool_table, 0, "no"),
*/
static int _qm_cli_qcfg_g_copy_to_ddr_handler(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{

    bdmf_boolean us = (bdmf_boolean)parm[0].value.number;
    bdmf_boolean ds = (bdmf_boolean)parm[1].value.number;
    bdmf_boolean sq = (bdmf_boolean)parm[2].value.number;
    bdmf_error_t err = BDMF_ERR_OK ;
    if (us)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_us_start(), drv_qm_get_us_end(), (bdmf_boolean)parm[3].value.number, (bdmf_boolean)parm[4].value.number, 0, ((1<< QM_CNFG_G_DISABLE_COPY_TO_DDR_S) | (1<< QM_CNFG_G_FORCE_COPY_TO_DDR_S)));
        if (err)
            return err;
    }

    if (ds)
    {
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(0), drv_qm_get_ds_end(0), (bdmf_boolean)parm[3].value.number, (bdmf_boolean)parm[4].value.number, 0, ((1<< QM_CNFG_G_DISABLE_COPY_TO_DDR_S) | (1<< QM_CNFG_G_FORCE_COPY_TO_DDR_S)));
#else
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(0), drv_qm_get_ds_end(0), (bdmf_boolean)parm[3].value.number, (bdmf_boolean)parm[4].value.number, 0, ((1<< QM_CNFG_G_DISABLE_COPY_TO_DDR_S) | (1<< QM_CNFG_G_FORCE_COPY_TO_DDR_S)));
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(1), drv_qm_get_ds_end(2), (bdmf_boolean)parm[3].value.number, (bdmf_boolean)parm[4].value.number, 0, ((1<< QM_CNFG_G_DISABLE_COPY_TO_DDR_S) | (1<< QM_CNFG_G_FORCE_COPY_TO_DDR_S)));
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(1), drv_qm_get_ds_end(2), (bdmf_boolean)parm[3].value.number, (bdmf_boolean)parm[4].value.number, 0, ((1<< QM_CNFG_G_DISABLE_COPY_TO_DDR_S) | (1<< QM_CNFG_G_FORCE_COPY_TO_DDR_S)));
#endif
        if (err)
            return err;
    }
    if (sq)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_sq_start(), drv_qm_get_sq_end(), (bdmf_boolean)parm[3].value.number, (bdmf_boolean)parm[4].value.number, 0, ((1<< QM_CNFG_G_DISABLE_COPY_TO_DDR_S) | (1<< QM_CNFG_G_FORCE_COPY_TO_DDR_S)));
        if (err)
            return err;
    }
    return BDMF_ERR_OK;
}

static int _qm_cli_force_copy_handler(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_boolean us = (bdmf_boolean)parm[0].value.number;
    bdmf_boolean ds = (bdmf_boolean)parm[1].value.number;
    bdmf_boolean sq = (bdmf_boolean)parm[2].value.number;
    bdmf_error_t err = BDMF_ERR_OK;

    if (us)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_us_start(), drv_qm_get_us_end(), 0, 1, 0, (1 << QM_CNFG_G_FORCE_COPY_TO_DDR_S));
        if (err)
            return err;
    }
    if (ds)
    {
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(0), drv_qm_get_ds_end(0), 0, 1, 0, (1 << QM_CNFG_G_FORCE_COPY_TO_DDR_S));
#else
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(0), drv_qm_get_ds_end(0), 0, 1, 0, (1 << QM_CNFG_G_FORCE_COPY_TO_DDR_S));
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(1), drv_qm_get_ds_end(2), 0, 1, 0, (1 << QM_CNFG_G_FORCE_COPY_TO_DDR_S));
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(1), drv_qm_get_ds_end(2), 0, 1, 0, (1 << QM_CNFG_G_FORCE_COPY_TO_DDR_S));
#endif
        if (err)
            return err;
    }
    if (sq)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_sq_start(), drv_qm_get_sq_end(), 0, 1, 0, (1 << QM_CNFG_G_FORCE_COPY_TO_DDR_S));
        if (err)
            return err;
    }
    return BDMF_ERR_OK;
}

static int _qm_cli_dont_copy_handler(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_boolean us = (bdmf_boolean)parm[0].value.number;
    bdmf_boolean ds = (bdmf_boolean)parm[1].value.number;
    bdmf_boolean sq = (bdmf_boolean)parm[2].value.number;
    bdmf_error_t err = BDMF_ERR_OK;

    if (us)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_us_start(), drv_qm_get_us_end(), 1, 0, 0, (1 << QM_CNFG_G_DISABLE_COPY_TO_DDR_S));
        if (err)
            return err;
    }
    if (ds)
    {
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(0), drv_qm_get_ds_end(0), 1, 0, 0, (1 << QM_CNFG_G_DISABLE_COPY_TO_DDR_S));
#else
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(0), drv_qm_get_ds_end(0), 1, 0, 0, (1 << QM_CNFG_G_DISABLE_COPY_TO_DDR_S));
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(1), drv_qm_get_ds_end(2), 1, 0, 0, (1 << QM_CNFG_G_DISABLE_COPY_TO_DDR_S));
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(1), drv_qm_get_ds_end(2), 1, 0, 0, (1 << QM_CNFG_G_DISABLE_COPY_TO_DDR_S));
#endif
        if (err)
            return err;
    }
    if (sq)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_sq_start(), drv_qm_get_sq_end(), 1, 0, 0, (1 << QM_CNFG_G_DISABLE_COPY_TO_DDR_S));
        if (err)
            return err;
    }
    return BDMF_ERR_OK;
}

/* "qdisable" handler
 * BDMFMON_MAKE_PARM_RANGE( "idx", "Queue index", BDMFMON_PARM_NUMBER, 0, 0, 287),
 * BDMFMON_MAKE_PARM_ENUM( "flush", "Disable copy to DDR", bdmfmon_enum_bool_table, 0));
 */
static int _qm_cli_qdisable_handler(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint16_t q_idx = (uint16_t)parm[0].value.number;
    bdmf_boolean flush = (bdmf_boolean)parm[1].value.number;
    return drv_qm_queue_disable(q_idx, flush);
}

/* "qflush" handler
 * BDMFMON_MAKE_PARM_RANGE( "idx", "Queue index", BDMFMON_PARM_NUMBER, 0, 0, 287),
 */
static int _qm_cli_qflush_handler(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint16_t q_idx = (uint16_t)parm[0].value.number;
    return drv_qm_queue_flush(q_idx);
}

static int _drv_qm_cli_wred_profile_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    static uint32_t wred_pofile[] = {cli_qm_wred_profile_cfg};

    /* get qm wred profile cfg */
    bdmf_session_print(session, "\nQM wred profile configurations:\n");
    HAL_CLI_PRINT_NUM_OF_LIST(session, qm, wred_pofile, QM_MAX_NUM_OF_WRED_PROFILES);
    print_wred(session);

    return BDMF_ERR_OK;
}

static int _drv_qm_cli_queue_cfg_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    static uint32_t queue_cfg[] = {cli_qm_q_context};

    /* get queue cfg */
    bdmf_session_print(session, "\nQM queue configurations:\n");
    HAL_CLI_PRINT_NUM_OF_LIST(session, qm, queue_cfg, MAX_TX_QUEUES__NUM_OF);

    return BDMF_ERR_OK;
}

static int _drv_qm_cli_copy_decision_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    static uint32_t copy_profile[] = {cli_qm_copy_decision_profile};

    /* get copy decision profile */
    bdmf_session_print(session, "\nQM copy decision profile configurations:\n");
    HAL_CLI_PRINT_NUM_OF_LIST(session, qm, copy_profile, QM_MAX_COPY_DECISION_PROFILE);

    return BDMF_ERR_OK;
}

static int _drv_qm_cli_rnr_grp_cfg_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    static uint32_t rnr_grp[] = {cli_qm_rnr_group_cfg};

    /* get qm rnr grp cfg */
    bdmf_session_print(session, "\nQM runner group configurations:\n");
    HAL_CLI_PRINT_NUM_OF_LIST(session, qm, rnr_grp, qm_rnr_group_num);

    return BDMF_ERR_OK;
}

static int _drv_qm_cli_print_not_empty_queues(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint16_t idx;
    uint32_t packets = 0;
    uint32_t bytes = 0;
    uint32_t open_aggr;
    bdmf_error_t rc = BDMF_ERR_OK;

    bdmf_session_print(session, "\nprint non empty queues:\n");
    for (idx = 0; idx < MAX_TX_QUEUES__NUM_OF; idx++)
    {
        open_aggr = 0;
        if (is_qm_queue_aggregation_context_valid(idx))
        {
            open_aggr = 1;
            BDMF_TRACE_DBG("NON ZERO AGG CONTEXT - for queue %d\n", idx);
        }

        rc = rc ? rc : ag_drv_qm_total_valid_cnt_get((idx * (sizeof(QM_QUEUE_COUNTER_DATA_STRUCT) / 4)), &(packets));
        rc = rc ? rc : ag_drv_qm_total_valid_cnt_get((idx * (sizeof(QM_QUEUE_COUNTER_DATA_STRUCT) / 4)) + 1, &(bytes));
        packets += open_aggr;
        if (packets || bytes)
        {
            bdmf_session_print(session, "index=%d,packet=%d,bytes=%d:\n", idx,packets,bytes);
        }
    }
    return rc;
}

static int _drv_qm_cli_print_flushed_queues(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
#if !defined(BCM_DSL_XRDP)
    int idx;
    for (idx = 0; idx < QM_QUEUE_MAX_DYNAMIC_QUANTITY; idx++)
    {
        if (flush_queues[idx] != 0)
            bdmf_session_print(session, "index=%d,packet=%d:\n", idx, flush_queues[idx]);
    }
#endif
    return BDMF_ERR_OK;
}

static int _drv_qm_read_print_pd(bdmf_session_handle session, bdmf_error_t(*get_captured_pd)(uint32_t, uint32_t *))
{
    uint8_t idx;
    uint32_t pd[4];
    bdmf_error_t rc = BDMF_ERR_OK;

    for (idx = 0; idx < 4 ; idx++)
    {
        rc = rc ? rc : get_captured_pd(3-idx, &pd[idx]);

        bdmf_session_print(session, "%3d:%2d 0x%08x\n", (32*(3-idx)+31), 32*(3-idx), pd[idx]);

        /* Change endianes */
        pd[idx] = __swap4bytes(pd[idx]);
    }
    if (rc)
        return rc;

    /* Parse and print PD */
    dump_RDD_PROCESSING_TX_DESCRIPTOR(session, (unsigned char *)pd);

    return rc;
}

static int _drv_qm_cli_print_captured_pd(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t rc;

    bdmf_session_print(session, "\nQM last ingress processed PD captured:\n");

    rc = _drv_qm_read_print_pd(session, &ag_drv_qm_qm_ingress_processed_pd_capture_get);

    bdmf_session_print(session, "\nQM last illegal PD captured:\n");

    rc = rc ? rc : _drv_qm_read_print_pd(session, &ag_drv_qm_qm_illegal_pd_capture_get);

    bdmf_session_print(session, "\nQM last copy machine processed PD captured:\n");

    rc = rc ? rc : _drv_qm_read_print_pd(session, &ag_drv_qm_qm_cm_processed_pd_capture_get);

    return rc;
}

int drv_qm_cli_config_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    static uint32_t qm_cfg[] = {cli_qm_enable_ctrl, cli_qm_drop_counters_ctrl, cli_qm_global_cfg_aggregation_ctrl, cli_qm_ddr_sop_offset,
                                cli_qm_epon_overhead_ctrl, cli_qm_ddr_cong_ctrl, cli_qm_qm_pd_cong_ctrl, cli_qm_global_cfg_abs_drop_queue};
    static uint32_t fpm_ug_cfg[] = {cli_qm_fpm_ug_thr, cli_qm_fpm_pool_thr};
    static uint32_t fpm_cfg[] = {cli_qm_fpm_base_addr, cli_qm_fpm_ctrl, cli_qm_global_cfg_fpm_coherent_base_addr};

    bdmf_boolean get_all_cfg = (bdmf_boolean)parm[0].value.number;

    /* get qm global cfg */
    bdmf_session_print(session, "\nQM global configurations:\n");
    HAL_CLI_PRINT_LIST(session, qm, qm_cfg);

    /* get fpm cfg */
    bdmf_session_print(session, "\nQM fpm configurations:\n");
    HAL_CLI_PRINT_LIST(session, qm, fpm_cfg);
    HAL_CLI_PRINT_NUM_OF_LIST(session, qm, fpm_ug_cfg, NUM_OF_FPM_UG);

    if (get_all_cfg)
    {
        _drv_qm_cli_wred_profile_get(session, parm, n_parms);
        _drv_qm_cli_queue_cfg_get(session, parm, n_parms);
        _drv_qm_cli_copy_decision_get(session, parm, n_parms);
        _drv_qm_cli_rnr_grp_cfg_get(session, parm, n_parms);
    }

    return 0;
}

int drv_qm_cli_debug_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmfmon_cmd_parm_t parm_;
#if CHIP_VER < RDP_GEN_50

    static uint32_t qm_debug[] = {cli_qm_debug_counters, cli_qm_debug_info, cli_qm_good_lvl1_pkts_cnt, cli_qm_good_lvl1_bytes_cnt, cli_qm_good_lvl2_pkts_cnt,
                                  cli_qm_good_lvl2_bytes_cnt, cli_qm_copied_pkts_cnt, cli_qm_copied_bytes_cnt, cli_qm_agg_pkts_cnt, cli_qm_agg_bytes_cnt,
                                  cli_qm_agg_1_pkts_cnt, cli_qm_agg_2_pkts_cnt, cli_qm_agg_3_pkts_cnt, cli_qm_agg_4_pkts_cnt,cli_qm_wred_drop_cnt,
                                  cli_qm_fpm_congestion_drop_cnt,cli_qm_ddr_pd_congestion_drop_cnt, cli_qm_ddr_byte_congestion_drop_cnt,
                                  cli_qm_qm_pd_congestion_drop_cnt, cli_qm_qm_abs_requeue_cnt, cli_qm_ingress_stat, cli_qm_egress_stat, cli_qm_cm_stat,
                                  cli_qm_fpm_prefetch_stat, cli_qm_qm_connect_ack_counter, cli_qm_qm_ddr_wr_reply_counter, cli_qm_qm_ddr_pipe_byte_counter,
                                  cli_qm_qm_abs_requeue_valid_counter};
#else

    static uint32_t qm_debug[] = {cli_qm_good_lvl1_pkts_cnt, cli_qm_good_lvl1_bytes_cnt, cli_qm_good_lvl2_pkts_cnt,
                                  cli_qm_good_lvl2_bytes_cnt, cli_qm_copied_pkts_cnt, cli_qm_copied_bytes_cnt, cli_qm_agg_pkts_cnt, cli_qm_agg_bytes_cnt,
                                  cli_qm_agg_1_pkts_cnt, cli_qm_agg_2_pkts_cnt, cli_qm_agg_3_pkts_cnt, cli_qm_agg_4_pkts_cnt,cli_qm_wred_drop_cnt,
                                  cli_qm_fpm_congestion_drop_cnt,cli_qm_ddr_pd_congestion_drop_cnt, cli_qm_ddr_byte_congestion_drop_cnt,
                                  cli_qm_qm_pd_congestion_drop_cnt, cli_qm_qm_abs_requeue_cnt, cli_qm_ingress_stat, cli_qm_egress_stat, cli_qm_cm_stat,
                                  cli_qm_fpm_prefetch_stat, cli_qm_qm_connect_ack_counter, cli_qm_qm_ddr_wr_reply_counter, cli_qm_qm_ddr_pipe_byte_counter,
                                  cli_qm_qm_abs_requeue_valid_counter, cli_qm_ddr_cong_ctrl, cli_qm_fpm_pool_thr, cli_qm_fpm_ug_thr, cli_qm_rnr_group_cfg};

#endif

#ifdef DQM_MINI_FPM_MODE
    uint32_t val;
#endif

    static uint32_t fpm_ug_debug[] = {cli_qm_fpm_grp_drop_cnt};
    static uint32_t fpm_pool_debug[] = {cli_qm_fpm_pool_drop_cnt};

    /* get qm debug */
    bdmf_session_print(session, "\nQM debug information:\n");
    HAL_CLI_PRINT_LIST(session, qm, qm_debug);
#ifdef DQM_MINI_FPM_MODE
    bdmf_session_print(session, "\nmini fpm DQM  information:\n");

    ag_drv_dqm_fpmini_fpmini_block_fpmini_prfm_cntrs_num_avail_tkns_get(&val);
    bdmf_session_print(session, "num_avail_tkns  = 0x%x\n", val);

    ag_drv_dqm_fpmini_fpmini_block_fpmini_prfm_cntrs_num_avail_tkns_low_wm_get(&val);
    bdmf_session_print(session, "num_avail_tkns low_wm  = 0x%x\n", val);

    ag_drv_dqm_fpmini_fpmini_block_fpmini_prfm_cntrs_free_err_get(&val);
    bdmf_session_print(session, "cntrs_free_err  = 0x%x\n", val);

    ag_drv_dqm_fpmini_fpmini_block_fpmcast_prfm_cntrs_mc_inc_err_get(&val);
    bdmf_session_print(session, "mc_inc_err  = 0x%x\n", val);

    ag_drv_dqm_fpmini_fpmini_block_fpmcast_prfm_cntrs_mc_dec_err_get(&val);
    bdmf_session_print(session, "mc_dec_err  = 0x%x\n", val);

#endif

#if (CHIP_VER >= RDP_GEN_62)
    bdmf_session_print(session, "\nQM bufmng debug information:\n");
#else
    bdmf_session_print(session, "\nQM fpm UG debug information:\n");
#endif

    HAL_CLI_PRINT_NUM_OF_LIST(session, qm, fpm_ug_debug, NUM_OF_FPM_UG);

    bdmf_session_print(session, "\nQM fpm pool debug information:\n");
    HAL_CLI_PRINT_NUM_OF_LIST(session, qm, fpm_pool_debug, NUM_OF_FPM_POOLS);


    bdmf_session_print(session, "\nQM fpm prefetch fifo status debug information:\n");
    parm_.value.unumber = cli_qm_fpm_prefetch_fifo0_status;
    bcm_qm_cli_get(session, &parm_, 1);
    parm_.value.unumber = cli_qm_fpm_prefetch_fifo1_status;
    bcm_qm_cli_get(session, &parm_, 1);
    parm_.value.unumber = cli_qm_fpm_prefetch_fifo2_status;
    bcm_qm_cli_get(session, &parm_, 1);
    parm_.value.unumber = cli_qm_fpm_prefetch_fifo3_status;
    bcm_qm_cli_get(session, &parm_, 1);


    bdmf_session_print(session, "\nQM cm common input fifo status debug information:\n");
    parm_.value.unumber = cli_qm_cm_common_input_fifo_status;
    bcm_qm_cli_get(session, &parm_, 1);

    bdmf_session_print(session, "\nQM cm rd pd fifo information:\n");
    parm_.value.unumber = cli_qm_cm_rd_pd_fifo_status;
    bcm_qm_cli_get(session, &parm_, 1);

    bdmf_session_print(session, "\nQM cm wr pd fifo information:\n");
    parm_.value.unumber = cli_qm_cm_wr_pd_fifo_status;
    bcm_qm_cli_get(session, &parm_, 1);

    bdmf_session_print(session, "\nQM pre cm fifo information:\n");
    parm_.value.unumber = cli_qm_pre_cm_fifo_status;
    bcm_qm_cli_get(session, &parm_, 1);

    return drv_qm_cli_sanity_check(session, parm, n_parms);
}

int drv_qm_cli_sanity_check(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    qm_intr_ctrl_isr intr_ctrl_isr = {};
    uint32_t pd;
    int rc,idx, err_cnt = 0;

#define CLI_SANITY_ERR(fmt, args...) \
    do { \
        bdmf_session_print(session, fmt, ## args); \
        err_cnt++; \
    } while(0)

    rc = ag_drv_qm_intr_ctrl_isr_get(&intr_ctrl_isr);

    if (!rc)
    {
        if (intr_ctrl_isr.qm_dqm_pop_on_empty)
        {
            CLI_SANITY_ERR("\nError:QM: qm_dqm_pop_on_empty\n");
            LOG_EVENT(system_set, 0, ev_qm_dqm_pop_on_empty, 0);
        }
        if (intr_ctrl_isr.qm_dqm_push_on_full)
        {
            CLI_SANITY_ERR("\nError:QM: qm_dqm_push_on_full\n");
            LOG_EVENT(system_set, 0, ev_qm_dqm_push_on_full, 0);
        }
        if (intr_ctrl_isr.qm_cpu_pop_on_empty)
        {
            CLI_SANITY_ERR("\nError:QM: qm_cpu_pop_on_empty\n");
            LOG_EVENT(system_set, 0, ev_qm_cpu_pop_on_empty, 0);
        }
        if (intr_ctrl_isr.qm_cpu_push_on_full)
        {
            CLI_SANITY_ERR("\nError:QM: qm_cpu_push_on_full\n");
            LOG_EVENT(system_set, 0, ev_qm_cpu_push_on_full, 0);
        }
        if (intr_ctrl_isr.qm_normal_queue_pd_no_credit)
        {
            CLI_SANITY_ERR("\nError:QM: qm_normal_queue_pd_no_credit\n");
            LOG_EVENT(system_set, 0, ev_qm_normal_queue_pd_no_cred, 0);
        }
#if defined(BCM6858)
        if (intr_ctrl_isr.qm_non_delayed_queue_pd_no_cre)
        {
            CLI_SANITY_ERR("\nError:QM: qm_non_delayed_queue_pd_no_cre\n");
            LOG_EVENT(system_set, 0, ev_qm_non_delayed_queue_pd_no, 0);
        }
        if (intr_ctrl_isr.qm_1588_multicast_contradictio)
        {
            CLI_SANITY_ERR("\nError:QM: qm_1588_multicast_contradictio\n");
            LOG_EVENT(system_set, 0, ev_qm_1588_multicast_contradi, 0);
        }
#endif
/* Mask QM_AGG_COHERENT_INCONSISTENCY interrupt in 63146 (RDPDEVEL-1176) */
#if (CHIP_VER < RDP_GEN_60) || (CHIP_VER > RDP_GEN_61)
        if (intr_ctrl_isr.qm_agg_coherent_inconsistency)
        {
            CLI_SANITY_ERR("\nError:QM: qm_agg_coherent_inconsistency\n");
            LOG_EVENT(system_set, 0, ev_qm_agg_coherent_inconsiste, 0);
        }
#endif
        if (intr_ctrl_isr.qm_force_copy_on_non_delayed)
        {
            CLI_SANITY_ERR("\nError:QM: qm_force_copy_on_non_delayed\n");
            LOG_EVENT(system_set, 0, ev_qm_force_copy_on_non_delay, 0);
        }
        if (intr_ctrl_isr.qm_fpm_pool_size_nonexistent)
        {
            CLI_SANITY_ERR("\nError:QM: qm_fpm_pool_size_nonexistent\n");
            LOG_EVENT(system_set, 0, ev_qm_fpm_pool_size_nonexiste, 0);
        }

        if (intr_ctrl_isr.qm_total_byte_cnt_underrun)
        {
            CLI_SANITY_ERR("\nError:QM: qm_total_byte_cnt_underrun\n");
            LOG_EVENT(system_set, 0, ev_qm_total_byte_cnt_underrun, 0);
        }
        if (intr_ctrl_isr.qm_total_pkt_cnt_underrun)
        {
            CLI_SANITY_ERR("\nError:QM: qm_total_pkt_cnt_underrun\n");
            LOG_EVENT(system_set, 0, ev_qm_total_pkt_cnt_underrun, 0);
        }
        if (intr_ctrl_isr.qm_fpm_ug0_underrun)
        {
            CLI_SANITY_ERR("\nError:QM: qm_fpm_ug0_underrun\n");
            LOG_EVENT(system_set, 0, ev_qm_fpm_ug0_underrun, 0);
        }
        if (intr_ctrl_isr.qm_fpm_ug1_underrun)
        {
            CLI_SANITY_ERR("\nError:QM: qm_fpm_ug1_underrun\n");
            LOG_EVENT(system_set, 0, ev_qm_fpm_ug1_underrun, 0);
        }
        if (intr_ctrl_isr.qm_fpm_ug2_underrun)
        {
            CLI_SANITY_ERR("\nError:QM: qm_fpm_ug2_underrun\n");
            LOG_EVENT(system_set, 0, ev_qm_fpm_ug2_underrun, 0);
        }
        if (intr_ctrl_isr.qm_fpm_ug3_underrun)
        {
            CLI_SANITY_ERR("\nError:QM: qm_fpm_ug3_underrun\n");
            LOG_EVENT(system_set, 0, ev_qm_fpm_ug3_underrun, 0);
        }
    }

    for (idx = 0; err_cnt && idx < 4; idx++) {
        rc = ag_drv_qm_qm_illegal_pd_capture_get(idx, &pd);
        if (rc)
            return rc;
        if (pd)
            bdmf_session_print(session, "\nError:QM: qm_illegal_pd_capture with idx %u : pd = %u = 0x%x\n", idx, pd, pd);
    }

    return rc;
}

void drv_qm_cli_init(bdmfmon_handle_t driver_dir)
{
    ag_drv_qm_cli_init(driver_dir);

    if (!(qm_dir = bdmfmon_dir_find(driver_dir, "qm")))
        return;

    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "wred", "wred profile configuration", _drv_qm_cli_wred_profile_get);
    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "queue", "queue profile configuration", _drv_qm_cli_queue_cfg_get);
    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "copy", "copy decision profile configuration", _drv_qm_cli_copy_decision_get);
    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "rg", "runner group configuration", _drv_qm_cli_rnr_grp_cfg_get);
    BDMFMON_MAKE_CMD(qm_dir, "cfg_get", "qm configurations", (bdmfmon_cmd_cb_t)drv_qm_cli_config_get,
        BDMFMON_MAKE_PARM_ENUM_DEFVAL( "full_cfg", "Print all configurations", bdmfmon_enum_bool_table, 0, "no"));

    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "debug_get", "get debug information", (bdmfmon_cmd_cb_t)drv_qm_cli_debug_get);

    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "sanity", "sanity check", (bdmfmon_cmd_cb_t)drv_qm_cli_sanity_check);

    BDMFMON_MAKE_CMD(qm_dir, "init", "Initialize QM block", _qm_cli_init_handler,
        BDMFMON_MAKE_PARM( "fpm_base", "FPM_BASE", BDMFMON_PARM_HEX, 0),
        BDMFMON_MAKE_PARM_RANGE( "ddr_sop0", "DDR SoP 0", BDMFMON_PARM_NUMBER, 0, 0, 255),
        BDMFMON_MAKE_PARM_RANGE( "ddr_sop1", "DDR SoP 1", BDMFMON_PARM_NUMBER, 0, 0, 255),
        BDMFMON_MAKE_PARM_ENUM_DEFVAL( "clear_on_read", "Clear counters on read", bdmfmon_enum_bool_table, 0, "no"),
        BDMFMON_MAKE_PARM_ENUM_DEFVAL( "wrap_around", "Counters can wrap around", bdmfmon_enum_bool_table, 0, "yes") );

    BDMFMON_MAKE_CMD(qm_dir, "qcfg", "Configure queue", _qm_cli_qcfg_handler,
        BDMFMON_MAKE_PARM_RANGE( "idx", "Queue index", BDMFMON_PARM_NUMBER, 0, 0, 287),
        BDMFMON_MAKE_PARM_RANGE( "wred", "WRED profile", BDMFMON_PARM_NUMBER, 0, 0, 15),
        BDMFMON_MAKE_PARM_RANGE( "ug", "UG profile", BDMFMON_PARM_NUMBER, 0, 0, 3),
        BDMFMON_MAKE_PARM_RANGE( "cd", "CD profile", BDMFMON_PARM_NUMBER, 0, 0, 7),
        BDMFMON_MAKE_PARM_ENUM_DEFVAL( "disable_copy", "Disable copy to DDR", bdmfmon_enum_bool_table, 0, "no"),
        BDMFMON_MAKE_PARM_ENUM_DEFVAL( "force_copy", "Force copy to DDR", bdmfmon_enum_bool_table, 0, "no"),
        BDMFMON_MAKE_PARM_ENUM_DEFVAL( "disable_aggregation", "Disable aggregation", bdmfmon_enum_bool_table, 0, "no"),
        BDMFMON_MAKE_PARM_ENUM_DEFVAL( "exclusive", "Exclusive priority", bdmfmon_enum_bool_table, 0, "no"),
        BDMFMON_MAKE_PARM_ENUM_DEFVAL( "802_1ae", "802_1ae support", bdmfmon_enum_bool_table, 0, "no"),
        BDMFMON_MAKE_PARM_ENUM_DEFVAL( "sci", "SCI support", bdmfmon_enum_bool_table, 0, "no"),
        BDMFMON_MAKE_PARM_ENUM_DEFVAL( "fec", "Enable FEC", bdmfmon_enum_bool_table, 0, "no"),
        BDMFMON_MAKE_PARM_RANGE( "res_profile", "Min Buffer Reservation profile", BDMFMON_PARM_NUMBER, 0, 0, 7));

    BDMFMON_MAKE_CMD(qm_dir, "qcfg_g_disable_aggregation", "Configure group of queues(US or DS) to disable (or not) aggregation", _qm_cli_qcfg_g_disable_aggregation_handler,
        BDMFMON_MAKE_PARM_ENUM( "US", "up stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM( "DS", "dp stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM( "disable_aggregation", "Disable aggregation", bdmfmon_enum_bool_table, 0));

    BDMFMON_MAKE_CMD(qm_dir, "qcfg_g_copy_to_ddr", "Configure group of queues(US or DS or SQ) to control copy to ddr", _qm_cli_qcfg_g_copy_to_ddr_handler,
        BDMFMON_MAKE_PARM_ENUM( "US", "up stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM( "DS", "dp stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM( "SQ", "service queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM( "disable_copy", "Disable copy to DDR", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM( "force_copy", "Force copy to DDR", bdmfmon_enum_bool_table, 0));

    BDMFMON_MAKE_CMD(qm_dir, "force_copy", "Force copy to DDR for group of queues (US or DS or SQ)", _qm_cli_force_copy_handler,
        BDMFMON_MAKE_PARM_ENUM("US", "up stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM("DS", "dp stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM("SQ", "service queues", bdmfmon_enum_bool_table, 0));

    BDMFMON_MAKE_CMD(qm_dir, "dont_copy", "Disable copy to DDR for group of queues (US or DS or SQ)", _qm_cli_dont_copy_handler,
        BDMFMON_MAKE_PARM_ENUM("US", "up stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM("DS", "dp stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM("SQ", "service queues", bdmfmon_enum_bool_table, 0));

    BDMFMON_MAKE_CMD(qm_dir, "qdisable", "Disable queue", _qm_cli_qdisable_handler,
        BDMFMON_MAKE_PARM_RANGE( "idx", "Queue index", BDMFMON_PARM_NUMBER, 0, 0, QM_QUEUE_MAX_DYNAMIC_QUANTITY),
        BDMFMON_MAKE_PARM_ENUM( "flush", "Disable copy to DDR", bdmfmon_enum_bool_table, 0));

    BDMFMON_MAKE_CMD(qm_dir, "qflush", "Flush queue", _qm_cli_qflush_handler,
        BDMFMON_MAKE_PARM_RANGE( "idx", "Queue index", BDMFMON_PARM_NUMBER, 0, 0, QM_QUEUE_MAX_DYNAMIC_QUANTITY));

    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "print_non_empty_queues", "print all non empty queues for debug", _drv_qm_cli_print_not_empty_queues);

    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "print_flushed_queues", "print all RDP flushed packets per queue", _drv_qm_cli_print_flushed_queues);

    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "print_captured_pd", "print packet descriptors captures by QM", _drv_qm_cli_print_captured_pd);
}

void drv_qm_cli_exit(bdmfmon_handle_t driver_dir)
{
    if (qm_dir)
    {
        bdmfmon_token_destroy(qm_dir);
        qm_dir = NULL;
    }
}

bdmf_error_t drv_qm_drop_counter_get(uint16_t q_idx, uint32_t *data)
{
    return ag_drv_qm_drop_counter_get(q_idx, data);
}

#if defined(CONFIG_CPU_RX_FROM_XPM)
int32_t drv_qm_set_cpu_rx_from_xpm(uint32_t queue_id, qm_q_context queue_cfg, uint8_t profile_0, uint8_t profile_1, uint8_t is_cso_queue)
{
    int rc;
    queue_cfg.spare_room_0  = profile_0; /* use profile 3 */ /* for CPU_RX */
    queue_cfg.spare_room_1  = profile_1; /* use profile 3 */ /* for CPU_RX */

    if (is_cso_queue)
    {
        queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_HIGH;
        queue_cfg.ddr_copy_disable = is_cso_queue;
    }

#if CHIP_VER < RDP_GEN_62
    {
        uint8_t copy_to_ddr = !is_cso_queue;

        queue_cfg.copy_to_ddr = copy_to_ddr;         /* TRUE=Force copy to DDR */
        queue_cfg.fpm_ug = FPM_WLAN_UG;              /* FPM UG */
    }
#else
    if (!is_cso_queue)
    {
        queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_COPY_TO_DDR;
    }
    queue_cfg.ddr_copy_disable = is_cso_queue;
#endif
    queue_cfg.aggregation_disable = 1; /* TRUE=Disable aggregation */

#if defined(BUFMNG_HW_QM_SUPPORT) && defined(CONFIG_BCM_SPDSVC_SUPPORT)
#if defined(BCM6837)
    if ((queue_id == QM_QUEUE_PKTGEN_REPROCESSING_UDP) || (queue_id == QM_QUEUE_PKTGEN_REPROCESSING_TCP))
#else
    if (queue_id == QM_QUEUE_PKTGEN_REPROCESSING)
#endif
    {
        queue_cfg.fpm_ug_or_bufmng = BUF_MNG_ALL_PASS_CNTR;
    }
#endif

    rc = drv_qm_queue_config(queue_id, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(queue_id);

    return rc;
}
#endif
#endif /* USE_BDMF_SHELL */
