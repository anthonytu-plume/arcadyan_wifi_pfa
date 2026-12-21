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


#include "rdd_buffer_congestion_mgt.h"
#include "rdd_runner_proj_defs.h"
#include "rdp_drv_rnr.h"
#include "XRDP_AG.h"
#include "xrdp_autogens.h"
#include "rdp_drv_qm.h"
#include "rdd_scheduling.h"
#if (CHIP_VER >= RDP_GEN_62)
#include "rdp_drv_bufmng.h"
#endif

#ifdef BUFFER_CONGESTION_MGT

/*  NOTES
   -------
    GEN6.2 uses tm_identity so there's a one-to-many mapping from FPM_UG to tm_identity.
    E.g., DS -> DS_0, DS_1, DS_2, SQ
    When setting all TMs are set according to the UG so we loop all relevant TMs.
    When getting we read only from the "first" TM.
    The pointer to the *cmcb* is retrieved via get_schedulers_info_cbcm_p() which requires
    the READ/WRITE variation (no _G suffix!).
    Also GEN6.2 usess the "Buffer Manager" counters.

    GEN4 uses *cmcb_arr* which requires the READ_G/WRITE_G variation.
    Also GEN4 uses the UG counters.

    GEN6 is different from GEN6.2. Although it does support tm_identity it was written before GEN6.2
    so it uses the *cmcb_arr* way.
    Also GEN6 uses UG counters as GEN4 does so there's another reason to stick it together.
*/
extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);

static int bcm_initialized[FPM_US_UG + 1] = {0};

#define THREAD_ASYNC_WAKEUP_REQUEST(x)      (((x) << 4) + 9)
#define QM_FPM_USR_GRP_CNT_ENTRY_BYTE_SIZE  32

#undef GEN4_BCM_SQ  /* There seems to be GEN4 BCM SQ infrastructure but it is partial so it is commented out */

#if (CHIP_VER < RDP_GEN_62)
static bdmf_error_t _rdd_buffer_cong_mgt_get_cfg_array_address(fpm_ug_id_e ug, uint32_t **p_cfg_array)
{
    if (ug == FPM_DS_UG)
    {
        *p_cfg_array = RDD_DS_BUFFER_CONG_MGT_CFG_ADDRESS_ARR;
    }
    else if (ug == FPM_US_UG)
    {
        *p_cfg_array = RDD_US_BUFFER_CONG_MGT_CFG_ADDRESS_ARR;
    }
    else
    {
        return BDMF_ERR_NOT_SUPPORTED;
    }
    return BDMF_ERR_OK;
}
#endif

#if (CHIP_VER >= RDP_GEN_60)
bdmf_error_t get_tm_range(fpm_ug_id_e ug, tm_identifier_e *tm_start, tm_identifier_e *tm_end)
{
    if (ug == FPM_US_UG)
    {
        *tm_start = TM_PON_DSL_AE;
        *tm_end = TM_PON_DSL_AE;
        return BDMF_ERR_OK;
    }
    else if (ug == FPM_DS_UG)
    {
        *tm_start = TM_ETH_START;
        *tm_end = TM_MAX;
        return BDMF_ERR_OK;
    }

    *tm_start = TM_ERROR;
    *tm_end = TM_ERROR;
    return BDMF_ERR_INTERNAL;
}
#endif

#ifndef TM_C_CODE
static void set_thresholds(fpm_ug_id_e ug)
{
    uint32_t *cmcb_addr;
    uint8_t start_queue = 0, end_queue = 0;
    qm_fpm_ug_thr fpm_ug_thr = {};
#ifdef GEN4_BCM_SQ
    int runner_idx;
#endif
    uint16_t flush_cfg_addr, flush_enable_addr;
    uint16_t flush_wakeup;
    uint8_t fw_state = 0;
#ifdef GEN4_BCM_SQ
    int has_service_queues = 0;
#endif

    if (ug == FPM_DS_UG)
    {
        cmcb_addr = RDD_DS_BUFFER_CONG_MGT_CFG_ADDRESS_ARR;
#ifndef MULTIPLE_BBH_TX_LAN        
        start_queue = drv_qm_get_ds_start(0);
#endif        
#ifdef GEN4_BCM_SQ
        /* Service queues are also in DS UG */
        has_service_queues = (drv_qm_get_sq_start() != QM_ILLEGAL_QUEUE);
        /* FIXME:MULTIPLE_BBH_TX : fix when enable BUFFER_CONGESTION_MGT for 6888*/
        end_queue = has_service_queues ? drv_qm_get_sq_end() : drv_qm_get_ds_end(0);
#endif

#ifdef GEN4_BCM_SQ
        runner_idx = get_runner_idx(ds_tm_runner_image);
#endif
#ifndef MULTIPLE_BBH_TX_LAN   
        flush_cfg_addr = RDD_DS_TM_FLUSH_CFG_FW_TABLE_ADDRESS;
        flush_enable_addr = RDD_DS_TM_FLUSH_CFG_ENABLE_TABLE_ADDRESS + FLUSH_CFG_ENABLE_ENTRY_ENABLE_FW_OFFSET;
        flush_wakeup = THREAD_ASYNC_WAKEUP_REQUEST(DS_TM_UPDATE_FIFO_THREAD_NUMBER);
#endif
    }
    else if (ug == FPM_US_UG)
    {
        cmcb_addr = RDD_US_BUFFER_CONG_MGT_CFG_ADDRESS_ARR;
        start_queue = drv_qm_get_us_start();
        end_queue = drv_qm_get_us_end();

#ifdef GEN4_BCM_SQ
        runner_idx = get_runner_idx(us_tm_runner_image);
#endif
        flush_cfg_addr = RDD_US_TM_FLUSH_CFG_FW_TABLE_ADDRESS;
        flush_enable_addr = RDD_US_TM_FLUSH_CFG_ENABLE_TABLE_ADDRESS + FLUSH_CFG_ENABLE_ENTRY_ENABLE_FW_OFFSET;
        flush_wakeup = THREAD_ASYNC_WAKEUP_REQUEST(US_TM_UPDATE_FIFO_THREAD_NUMBER);
    }
    else
        return;

    /* Get configured UG thresholds and calculate high and low thresholds */
    ag_drv_qm_fpm_ug_thr_get(ug, &fpm_ug_thr);
    if (!fpm_ug_thr.higher_thr)
        fpm_ug_thr.higher_thr = BUFFER_CONG_MGT_DEFAULT_UG_HIGH_THRESHOLD;

    RDD_BUFFER_CONG_MGT_DQM_NOT_EMPTY_ADDRESS_WRITE_G(
        xrdp_virt2phys(&RU_BLK(QM), 0) + RU_REG_OFFSET(QM, GLOBAL_CFG_DQM_NOT_EMPTY),
        cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_DQM_VALID_CTR_ADDRESS_WRITE_G(
        xrdp_virt2phys(&RU_BLK(QM), 0) + RU_REG_OFFSET(QM, DQM_VALID_COUNTER_COUNTER),
        cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_UG_COUNTER_ADDRESS_WRITE_G(
        xrdp_virt2phys(&RU_BLK(QM), 0) + RU_REG_OFFSET(QM, FPM_USR_GRP_CNT) + ug*QM_FPM_USR_GRP_CNT_ENTRY_BYTE_SIZE,
        cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_UG_THRESHOLD_HIGH_WRITE_G(fpm_ug_thr.higher_thr*BUFFER_CONG_MGT_HIGH_THRESHOLD_PERCENT/100,
        cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_UG_THRESHOLD_LOW_WRITE_G(fpm_ug_thr.higher_thr*BUFFER_CONG_MGT_LOW_THRESHOLD_PERCENT/100,
        cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_START_QUEUE_WRITE_G(start_queue, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_END_QUEUE_WRITE_G(end_queue, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_NUM_PDS_TO_FLUSH_WRITE_G(BUFFER_CONG_MGT_NUM_PDS_TO_FLUSH, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_MIN_QUEUE_BYTES_WRITE_G(BUFFER_CONG_MGT_MIN_QUEUE_BYTES, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_FLUSH_CFG_ADDRESS_WRITE_G(flush_cfg_addr, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_FLUSH_ENABLE_ADDRESS_WRITE_G(flush_enable_addr, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_FLUSH_WAKEUP_WRITE_G(flush_wakeup, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_TIMER_DURATION_WRITE_G(BUFFER_CONG_MGT_TIMER_DURATION_US, cmcb_addr, 0);

    /* Update UG counter register address and low threshold in the flush_cfg area */
    if (ug == FPM_DS_UG)
    {
        RDD_FLUSH_CFG_ENTRY_UG_COUNTER_ADDRESS_WRITE_G(
            xrdp_virt2phys(&RU_BLK(QM), 0) + RU_REG_OFFSET(QM, FPM_USR_GRP_CNT) + ug*QM_FPM_USR_GRP_CNT_ENTRY_BYTE_SIZE,
            RDD_DS_TM_FLUSH_CFG_FW_TABLE_ADDRESS_ARR, 0);
        RDD_FLUSH_CFG_ENTRY_UG_THRESHOLD_LOW_WRITE_G(
            fpm_ug_thr.higher_thr*BUFFER_CONG_MGT_LOW_THRESHOLD_PERCENT/100,
            RDD_DS_TM_FLUSH_CFG_FW_TABLE_ADDRESS_ARR, 0);
#ifdef GEN4_BCM_SQ
        /* SQ?*/
#endif
    }
    else
    {
        RDD_FLUSH_CFG_ENTRY_UG_COUNTER_ADDRESS_WRITE_G(
            xrdp_virt2phys(&RU_BLK(QM), 0) + RU_REG_OFFSET(QM, FPM_USR_GRP_CNT) + ug*QM_FPM_USR_GRP_CNT_ENTRY_BYTE_SIZE,
            RDD_US_TM_FLUSH_CFG_FW_TABLE_ADDRESS_ARR, 0);
        RDD_FLUSH_CFG_ENTRY_UG_THRESHOLD_LOW_WRITE_G(
            fpm_ug_thr.higher_thr*BUFFER_CONG_MGT_LOW_THRESHOLD_PERCENT/100,
            RDD_US_TM_FLUSH_CFG_FW_TABLE_ADDRESS_ARR, 0);
    }

#ifdef GEN4_BCM_SQ
    /* Take care of service queues if necessary */
    if (has_service_queues)
    {
        int sq_runner_idx = get_runner_idx(service_queues_runner_image);

        fw_state = (1 << BUFFER_CONG_MGT_FW_STATE_HAS_SQ);
        RDD_BUFFER_CONG_MGT_SQ_START_QUEUE_WRITE_G(drv_qm_get_sq_start(), cmcb_addr, 0);

        if (runner_idx != sq_runner_idx)
        {
            /* Service queue scheduler is in a different core. Use DMA to flush config area */
            fw_state |= (1 << BUFFER_CONG_MGT_FW_STATE_USE_DMA_FOR_SQ);
            RDD_BUFFER_CONG_MGT_SQ_FLUSH_CFG_ADDRESS_WRITE_G(
                (sq_runner_idx << 16) | (RDD_SERVICE_QUEUES_FLUSH_CFG_FW_TABLE_ADDRESS >> 3), cmcb_addr, 0);
            RDD_BUFFER_CONG_MGT_SQ_FLUSH_ENABLE_ADDRESS_WRITE_G(
                (sq_runner_idx << 16) | (RDD_SERVICE_QUEUES_FLUSH_CFG_ENABLE_TABLE_ADDRESS >> 3),
                cmcb_addr, 0);
            RDD_BUFFER_CONG_MGT_SQ_FLUSH_WAKEUP_WRITE_G((sq_runner_idx << 16) | 0x8000, cmcb_addr, 0);
            RDD_BUFFER_CONG_MGT_SQ_FLUSH_WAKEUP_VALUE_WRITE_G(SERVICE_QUEUES_UPDATE_FIFO_THREAD_NUMBER, cmcb_addr, 0);
        }
        else
        {
            /* Service queue scheduler is in the same core. Update flush config area directly */
            RDD_BUFFER_CONG_MGT_SQ_FLUSH_CFG_ADDRESS_WRITE_G(RDD_SERVICE_QUEUES_FLUSH_CFG_FW_TABLE_ADDRESS,
                cmcb_addr, 0);
            RDD_BUFFER_CONG_MGT_SQ_FLUSH_ENABLE_ADDRESS_WRITE_G(
                RDD_SERVICE_QUEUES_FLUSH_CFG_ENABLE_TABLE_ADDRESS + FLUSH_CFG_ENABLE_ENTRY_ENABLE_FW_OFFSET,
                cmcb_addr, 0);
            RDD_BUFFER_CONG_MGT_SQ_FLUSH_WAKEUP_WRITE_G(
                THREAD_ASYNC_WAKEUP_REQUEST(SERVICE_QUEUES_UPDATE_FIFO_THREAD_NUMBER), cmcb_addr, 0);
        }
        RDD_FLUSH_CFG_ENTRY_UG_COUNTER_ADDRESS_WRITE_G(
            xrdp_virt2phys(&RU_BLK(QM), 0) + RU_REG_OFFSET(QM, FPM_USR_GRP_CNT) + ug*QM_FPM_USR_GRP_CNT_ENTRY_BYTE_SIZE,
            RDD_SERVICE_QUEUES_FLUSH_CFG_FW_TABLE_ADDRESS_ARR, 0);
        RDD_FLUSH_CFG_ENTRY_UG_THRESHOLD_LOW_WRITE_G(
            fpm_ug_thr.higher_thr*BUFFER_CONG_MGT_LOW_THRESHOLD_PERCENT/100,
            RDD_SERVICE_QUEUES_FLUSH_CFG_FW_TABLE_ADDRESS_ARR, 0);
    }
#endif
    RDD_BUFFER_CONG_MGT_FW_STATE_WRITE_G(fw_state, cmcb_addr, 0);
}
#else
static void _set_thresholds(uint32_t *cmcb, fpm_ug_id_e ug, uint32_t start_queue, uint32_t end_queue)
{
#if (CHIP_VER < RDP_GEN_62)
    qm_fpm_ug_thr fpm_ug_thr = {};
#endif
    uint32_t threshold;

#if (CHIP_VER >= RDP_GEN_62)
    /* get wired group threshold */
    ag_drv_cnpl_cnpl_stat_max_thr_get(BUF_MNG_WIRED_GROUP_CNTR, &threshold);
#else
    /* get UG thresholds */
    ag_drv_qm_fpm_ug_thr_get(ug, &fpm_ug_thr);
    if (!fpm_ug_thr.higher_thr)
        fpm_ug_thr.higher_thr = BUFFER_CONG_MGT_DEFAULT_UG_HIGH_THRESHOLD;

    threshold = fpm_ug_thr.higher_thr;
#endif

    RDD_BUFFER_CONG_MGT_DQM_NOT_EMPTY_ADDRESS_WRITE(
        xrdp_virt2phys(&RU_BLK(QM), 0) + RU_REG_OFFSET(QM, GLOBAL_CFG_DQM_NOT_EMPTY), cmcb);
    RDD_BUFFER_CONG_MGT_DQM_VALID_CTR_ADDRESS_WRITE(
        xrdp_virt2phys(&RU_BLK(QM), 0) + RU_REG_OFFSET(QM, DQM_VALID_COUNTER_COUNTER), cmcb);
#if (CHIP_VER < RDP_GEN_62)
    RDD_BUFFER_CONG_MGT_UG_COUNTER_ADDRESS_WRITE(
        xrdp_virt2phys(&RU_BLK(QM), 0) + RU_REG_OFFSET(QM, FPM_USR_GRP_CNT) + ug*QM_FPM_USR_GRP_CNT_ENTRY_BYTE_SIZE,
        cmcb);
#endif
    RDD_BUFFER_CONG_MGT_UG_THRESHOLD_HIGH_WRITE(threshold*BUFFER_CONG_MGT_HIGH_THRESHOLD_PERCENT/100, cmcb);
    RDD_BUFFER_CONG_MGT_UG_THRESHOLD_LOW_WRITE(threshold*BUFFER_CONG_MGT_LOW_THRESHOLD_PERCENT/100, cmcb);
    RDD_BUFFER_CONG_MGT_START_QUEUE_WRITE(start_queue, cmcb);
    RDD_BUFFER_CONG_MGT_END_QUEUE_WRITE(end_queue, cmcb);
    RDD_BUFFER_CONG_MGT_NUM_PDS_TO_FLUSH_WRITE(BUFFER_CONG_MGT_NUM_PDS_TO_FLUSH, cmcb);
    RDD_BUFFER_CONG_MGT_MIN_QUEUE_BYTES_WRITE(BUFFER_CONG_MGT_MIN_QUEUE_BYTES, cmcb);
}

static void set_thresholds(fpm_ug_id_e ug)
{
    uint32_t start_queue, end_queue;
    tm_identifier_e tm_identity, tm_start, tm_end;
    uint32_t *cmcb;
    bdmf_error_t rc;

    rc = get_tm_range(ug, &tm_start, &tm_end);
    if (rc)
        return;

    for (tm_identity = tm_start; tm_identity <= tm_end; tm_identity++)
    {
        cmcb = (uint32_t *)get_schedulers_info_cbcm_p(tm_identity);
        if (!cmcb)
            continue;

        start_queue = get_schedulers_info_qm_queue_start(tm_identity);
        end_queue = get_schedulers_info_qm_queue_end(tm_identity);
        _set_thresholds(cmcb, ug, start_queue, end_queue);
    }
}
#endif

/* External API function that updates the BCM thresholds only if BCM was initialized */
void set_bcm_thresholds(fpm_ug_id_e ug)
{
    if (bcm_initialized[ug])
    {
        set_thresholds(ug);
    }
}

/* API to RDPA level */
bdmf_error_t rdd_buffer_congestion_mgt_init(fpm_ug_id_e ug)
{
    int rc = BDMF_ERR_OK;

#ifndef TM_C_CODE
    int runner_idx;
    int thread;

    if (ug == FPM_DS_UG)
    {
#ifdef MULTIPLE_BBH_TX_LAN        
        return BDMF_ERR_NOT_SUPPORTED;
#else
        runner_idx = get_runner_idx(ds_tm_runner_image);
        thread = DS_TM_BUFFER_CONG_MGT_THREAD_NUMBER;
#endif        
    }
    else if (ug == FPM_US_UG)
    {
        runner_idx = get_runner_idx(us_tm_runner_image);
        thread = US_TM_BUFFER_CONG_MGT_THREAD_NUMBER;
    }
    else
    {
        return BDMF_ERR_NOT_SUPPORTED;
    }
#endif

    set_thresholds(ug);
#if defined(BCM6846)
    set_thresholds(ug == FPM_US_UG ? FPM_DS_UG : FPM_US_UG); /* we have one task for both UG */
#endif
    /* Make sure the timer configured before the cpu weakeup */
    WMB();

#ifndef TM_C_CODE
    rc = ag_drv_rnr_regs_cfg_cpu_wakeup_set(runner_idx, thread);
#endif

    return rc;
}

/* it is the caller's responsibility to prevent buffer congestion management for EPON US,
 * as this combination messes up the ghost reporting.
 */
bdmf_error_t rdd_buffer_congestion_mgt_enable(fpm_ug_id_e ug, bdmf_boolean enable)
{
    bdmf_error_t rc = BDMF_ERR_OK;
#if (CHIP_VER >= RDP_GEN_62)
    uint32_t *cmcb;
    tm_identifier_e tm_identity, tm_start, tm_end;
#else
    uint32_t *cmcb_addr;
#endif

    if (!bcm_initialized[ug])
    {
        rc = rdd_buffer_congestion_mgt_init(ug);
        if (rc)
            return rc;

        bcm_initialized[ug] = 1;
    }

#if (CHIP_VER >= RDP_GEN_62)
    rc = get_tm_range(ug, &tm_start, &tm_end);
    if (rc)
        return rc;

    for (tm_identity = tm_start; tm_identity <= tm_end; tm_identity++)
    {
        cmcb = (uint32_t *)get_schedulers_info_cbcm_p(tm_identity);
        if (!cmcb)
            continue;

        RDD_BUFFER_CONG_MGT_ENABLED_WRITE(enable, cmcb);
    }
#else
    rc = _rdd_buffer_cong_mgt_get_cfg_array_address(ug, &cmcb_addr);
    if (rc)
        return rc;

    RDD_BUFFER_CONG_MGT_ENABLED_WRITE_G(enable, cmcb_addr, 0);
#if (CHIP_VER >= RDP_GEN_60)
    if (ug == FPM_DS_UG)
    {
        uint32_t *sq_cmcb_addr = RDD_SQ_BUFFER_CONG_MGT_CFG_ADDRESS_ARR;

        RDD_BUFFER_CONG_MGT_ENABLED_WRITE_G(enable, sq_cmcb_addr, 0);
    }
#endif
#endif

    return rc;
}

/* RDD debug functions */
/* Read debug statistics */
#if (CHIP_VER >= RDP_GEN_62)
static void _rdd_buffer_congestion_mgt_stat_get(uint32_t *cmcb, rdd_buffer_congestion_mgt_stat *stats)
{
    uint8_t fw_state;

    RDD_BUFFER_CONG_MGT_CONG_DETECTED_READ(stats->congestion_detected, cmcb);
    RDD_BUFFER_CONG_MGT_CONG_CLEARED_READ(stats->congestion_cleared, cmcb);
    RDD_BUFFER_CONG_MGT_CONG_DETECTION_TIME_READ(stats->run_time, cmcb);
    RDD_BUFFER_CONG_MGT_CONG_QUEUE_IDX_READ(stats->cong_queue_idx, cmcb);
    RDD_BUFFER_CONG_MGT_CONG_QUEUE_OCCUPANCY_READ(stats->cong_queue_occupancy, cmcb);
    RDD_BUFFER_CONG_MGT_FW_STATE_READ(fw_state, cmcb);
    RDD_BUFFER_CONG_MGT_ENABLED_READ(stats->is_enabled, cmcb);
    stats->is_congested = (fw_state & 1);
}
#else
static void _rdd_buffer_congestion_mgt_stat_get(uint32_t *cmcb_addr, rdd_buffer_congestion_mgt_stat *stats)
{
    uint8_t fw_state;

    RDD_BUFFER_CONG_MGT_CONG_DETECTED_READ_G(stats->congestion_detected, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_CONG_CLEARED_READ_G(stats->congestion_cleared, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_CONG_DETECTION_TIME_READ_G(stats->run_time, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_CONG_QUEUE_IDX_READ_G(stats->cong_queue_idx, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_CONG_QUEUE_OCCUPANCY_READ_G(stats->cong_queue_occupancy, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_FW_STATE_READ_G(fw_state, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_ENABLED_READ_G(stats->is_enabled, cmcb_addr, 0);
    stats->is_congested = (fw_state & 1);
}
#if (CHIP_VER >= RDP_GEN_60)
void rdd_buffer_congestion_mgt_stat_get_sq(rdd_buffer_congestion_mgt_stat *stats)
{
    uint32_t *cmcb_addr = RDD_SQ_BUFFER_CONG_MGT_CFG_ADDRESS_ARR;

    _rdd_buffer_congestion_mgt_stat_get(cmcb_addr, stats);
}
#endif
#endif

#if (CHIP_VER >= RDP_GEN_62)
bdmf_error_t rdd_buffer_congestion_mgt_stat_get(tm_identifier_e tm_identity, rdd_buffer_congestion_mgt_stat *stats)
{
    uint32_t *cmcb;

    cmcb = (uint32_t *)get_schedulers_info_cbcm_p(tm_identity);
    if (!cmcb)
        return BDMF_ERR_PARM;

    _rdd_buffer_congestion_mgt_stat_get(cmcb, stats);

    return BDMF_ERR_OK;
}
#else
bdmf_error_t rdd_buffer_congestion_mgt_stat_get(fpm_ug_id_e ug, rdd_buffer_congestion_mgt_stat *stats)
{
    uint32_t *cmcb_addr;
    bdmf_error_t rc;

    rc = _rdd_buffer_cong_mgt_get_cfg_array_address(ug, &cmcb_addr);
    if (rc)
        return rc;

    _rdd_buffer_congestion_mgt_stat_get(cmcb_addr, stats);

    return BDMF_ERR_OK;
}
#endif
/* Read thresholds */
bdmf_error_t rdd_buffer_congestion_mgt_thresholds_get(fpm_ug_id_e ug, uint32_t *p_high_threshold, uint32_t *p_low_threshold)
{
#if (CHIP_VER >= RDP_GEN_62)
    tm_identifier_e tm_start, tm_end;
    uint32_t *cmcb;
#else
    uint32_t *cmcb_addr;
#endif
    bdmf_error_t rc = BDMF_ERR_OK;

#if (CHIP_VER >= RDP_GEN_62)
    rc = get_tm_range(ug, &tm_start, &tm_end);
    if (rc)
        return rc;

    cmcb = (uint32_t *)get_schedulers_info_cbcm_p(tm_start);
    if (!cmcb)
        return BDMF_ERR_INTERNAL;

    RDD_BUFFER_CONG_MGT_UG_THRESHOLD_HIGH_READ(*p_high_threshold, cmcb);
    RDD_BUFFER_CONG_MGT_UG_THRESHOLD_LOW_READ(*p_low_threshold, cmcb);
#else
    rc = _rdd_buffer_cong_mgt_get_cfg_array_address(ug, &cmcb_addr);
    if (rc)
        return rc;

    RDD_BUFFER_CONG_MGT_UG_THRESHOLD_HIGH_READ_G(*p_high_threshold, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_UG_THRESHOLD_LOW_READ_G(*p_low_threshold, cmcb_addr, 0);
#endif

    return rc;
}

/* Set thresholds */
bdmf_error_t rdd_buffer_congestion_mgt_thresholds_set(fpm_ug_id_e ug, uint32_t high_threshold, uint32_t low_threshold)
{
    bdmf_error_t rc = BDMF_ERR_OK;
#if (CHIP_VER >= RDP_GEN_62)
    tm_identifier_e tm_identity, tm_start, tm_end;
    uint32_t *cmcb;
#else
    uint32_t *cmcb_addr;
#endif

    if (high_threshold <= low_threshold)
        return BDMF_ERR_PARM;

#if (CHIP_VER >= RDP_GEN_62)
    rc = get_tm_range(ug, &tm_start, &tm_end);
    if (rc)
        return rc;

    for (tm_identity = tm_start; tm_identity <= tm_end; tm_identity++)
    {
        cmcb = (uint32_t *)get_schedulers_info_cbcm_p(tm_identity);
        if (!cmcb)
            continue;

        RDD_BUFFER_CONG_MGT_UG_THRESHOLD_HIGH_WRITE(high_threshold, cmcb);
        RDD_BUFFER_CONG_MGT_UG_THRESHOLD_LOW_WRITE(low_threshold, cmcb);
    }
#else
    rc = _rdd_buffer_cong_mgt_get_cfg_array_address(ug, &cmcb_addr);
    if (rc)
        return rc;

#ifndef TM_C_CODE
    if (ug == FPM_DS_UG)
    {
        RDD_FLUSH_CFG_ENTRY_UG_THRESHOLD_LOW_WRITE_G(low_threshold, RDD_DS_TM_FLUSH_CFG_FW_TABLE_ADDRESS_ARR, 0);
        RDD_FLUSH_CFG_ENTRY_UG_THRESHOLD_LOW_WRITE_G(low_threshold, RDD_SERVICE_QUEUES_FLUSH_CFG_FW_TABLE_ADDRESS_ARR, 0);
    }
    else
    {
        RDD_FLUSH_CFG_ENTRY_UG_THRESHOLD_LOW_WRITE_G(low_threshold, RDD_US_TM_FLUSH_CFG_FW_TABLE_ADDRESS_ARR, 0);
    }
#endif

    /* DS / US */
    RDD_BUFFER_CONG_MGT_UG_THRESHOLD_HIGH_WRITE_G(high_threshold, cmcb_addr, 0);
    RDD_BUFFER_CONG_MGT_UG_THRESHOLD_LOW_WRITE_G(low_threshold, cmcb_addr, 0);

#if (CHIP_VER >= RDP_GEN_60)
    if (ug == FPM_DS_UG)
    {
        uint32_t *sq_cmcb = RDD_SQ_BUFFER_CONG_MGT_CFG_ADDRESS_ARR;

        /* Configure SQ the same DS */
        RDD_BUFFER_CONG_MGT_UG_THRESHOLD_HIGH_WRITE(high_threshold, sq_cmcb);
        RDD_BUFFER_CONG_MGT_UG_THRESHOLD_LOW_WRITE(low_threshold, sq_cmcb);
    }
#endif
#endif
    return rc;
}

/* Read num PDs to flush */
bdmf_error_t rdd_buffer_congestion_mgt_num_pds_get(fpm_ug_id_e ug, uint8_t *num_pds)
{
#if (CHIP_VER >= RDP_GEN_62)
    tm_identifier_e tm_start, tm_end;
    uint32_t *cmcb;
#else
    uint32_t *cmcb_addr;
#endif
    bdmf_error_t rc = BDMF_ERR_OK;

#if (CHIP_VER >= RDP_GEN_62)
    rc = get_tm_range(ug, &tm_start, &tm_end);
    if (rc)
        return rc;

    cmcb = (uint32_t *)get_schedulers_info_cbcm_p(tm_start);
    if (!cmcb)
        return BDMF_ERR_INTERNAL;

    RDD_BUFFER_CONG_MGT_NUM_PDS_TO_FLUSH_READ(*num_pds, cmcb);

#else
    rc = _rdd_buffer_cong_mgt_get_cfg_array_address(ug, &cmcb_addr);
    if (rc)
        return rc;

    RDD_BUFFER_CONG_MGT_NUM_PDS_TO_FLUSH_READ_G(*num_pds, cmcb_addr, 0);
#endif

    return rc;
}

/* Set num PDs to flush */
bdmf_error_t rdd_buffer_congestion_mgt_num_pds_set(fpm_ug_id_e ug, uint8_t num_pds)
{
    bdmf_error_t rc = BDMF_ERR_OK;
#if (CHIP_VER >= RDP_GEN_62)
    tm_identifier_e tm_identity, tm_start, tm_end;
    uint32_t *cmcb;
#else
    uint32_t *cmcb_addr;
#endif

#if (CHIP_VER >= RDP_GEN_62)
    rc = get_tm_range(ug, &tm_start, &tm_end);
    if (rc)
        return rc;

    for (tm_identity = tm_start; tm_identity <= tm_end; tm_identity++)
    {
        cmcb = (uint32_t *)get_schedulers_info_cbcm_p(tm_identity);
        if (!cmcb)
            continue;

        RDD_BUFFER_CONG_MGT_NUM_PDS_TO_FLUSH_WRITE(num_pds, cmcb);
    }
#else
    rc = _rdd_buffer_cong_mgt_get_cfg_array_address(ug, &cmcb_addr);
    if (rc)
        return rc;

    RDD_BUFFER_CONG_MGT_NUM_PDS_TO_FLUSH_WRITE_G(num_pds, cmcb_addr, 0);
#endif

    return rc;
}

#if (CHIP_VER >= RDP_GEN_62)
bdmf_error_t rdd_buffer_congestion_mgt_min_queue_bytes_set(fpm_ug_id_e ug, uint32_t min_queue_bytes)
{
    tm_identifier_e tm_identity, tm_start, tm_end;
    bdmf_error_t rc = BDMF_ERR_OK;
    uint32_t *cmcb;

    rc = get_tm_range(ug, &tm_start, &tm_end);
    if (rc)
        return rc;

    for (tm_identity = tm_start; tm_identity <= tm_end; tm_identity++)
    {
        cmcb = (uint32_t *)get_schedulers_info_cbcm_p(tm_identity);
        if (!cmcb)
            continue;

        RDD_BUFFER_CONG_MGT_MIN_QUEUE_BYTES_WRITE(min_queue_bytes, cmcb);
    }

    return rc;
}
#else
bdmf_error_t rdd_buffer_congestion_mgt_min_queue_bytes_set(fpm_ug_id_e ug, uint32_t min_queue_bytes)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint32_t *cmcb_addr;

    rc = _rdd_buffer_cong_mgt_get_cfg_array_address(ug, &cmcb_addr);
    if (rc)
        return rc;

    /* TODO: FOR SQ support write also to SQ core */
    RDD_BUFFER_CONG_MGT_MIN_QUEUE_BYTES_WRITE_G(min_queue_bytes, cmcb_addr, 0);

    return rc;
}
#endif

#if (CHIP_VER >= RDP_GEN_62)
bdmf_error_t rdd_buffer_congestion_mgt_min_queue_bytes_get(fpm_ug_id_e ug, uint32_t *min_queue_bytes)
{
    tm_identifier_e tm_start, tm_end;
    bdmf_error_t rc = BDMF_ERR_OK;
    uint32_t *cmcb;

    rc = get_tm_range(ug, &tm_start, &tm_end);
    if (rc)
        return rc;

    cmcb = (uint32_t *)get_schedulers_info_cbcm_p(tm_start);
    if (!cmcb)
        return BDMF_ERR_INTERNAL;

    RDD_BUFFER_CONG_MGT_MIN_QUEUE_BYTES_READ(*min_queue_bytes, cmcb);

    return rc;
}
#else
bdmf_error_t rdd_buffer_congestion_mgt_min_queue_bytes_get(fpm_ug_id_e ug, uint32_t *min_queue_bytes)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint32_t *cmcb_addr;

    rc = _rdd_buffer_cong_mgt_get_cfg_array_address(ug, &cmcb_addr);
    if (rc)
        return rc;

    RDD_BUFFER_CONG_MGT_MIN_QUEUE_BYTES_READ_G(*min_queue_bytes, cmcb_addr, 0);

    return rc;
}
#endif

#endif /* BUFFER_CONGESTION_MGT */
