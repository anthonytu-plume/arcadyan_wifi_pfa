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


#include "rdd_scheduling.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_qm.h"
#include "rdd_image_macros.h"
#include "hw_defs.h"
#if defined(SIMULATION_BUILD)
#include "sim_support.h"
#endif

/* External BDMF fastlock defined in rdd_init.c */
extern bdmf_fastlock tm_driver_service_lock;

#if defined(EPON)
bdmf_error_t rdd_tm_epon_cfg(void)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    /* wait for EPON bring-up for Redwood */
    return rc;
}
#endif

/* API to RDPA level */
void rdd_set_queue_enable(uint32_t qm_queue_index, bdmf_boolean enable)
{
    uint32_t q_vec;

    RDD_BTRACE("set queue %d threshold\n", qm_queue_index);

    /* set/clear the queue in the threshold vector. This is an absolute queue_index bitmap for the CPU core only */
    RDD_BYTES_4_BITS_READ(q_vec, (((BYTES_4_STRUCT *)RDD_QUEUE_THRESHOLD_VECTOR_PTR(get_runner_idx(cpu_tx_runner_image))) +
        (qm_queue_index >> 5)));
    if (enable)
        q_vec |= (1 << (qm_queue_index & 0x1f));
    else
        q_vec &= (~(1 << (qm_queue_index & 0x1f)));
    RDD_BYTES_4_BITS_WRITE_G(q_vec, RDD_QUEUE_THRESHOLD_VECTOR_ADDRESS_ARR, (qm_queue_index >> 5));
}

/* Wake up a TM task */
bdmf_error_t rdd_wakeup_tm_task(int tm_rnr_idx, int task_idx)
{
#if defined(SIMULATION_BUILD)
    uint8_t *wakeup_tasks = ((uint8_t *)GET_SHMEM_REGION("WAKEUP_TASKS"));
    if (wakeup_tasks)
        wakeup_tasks[((NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx) * 16) + task_idx] = 1;
    else
        return BDMF_ERR_PARM;
#endif

    return ag_drv_rnr_regs_cfg_cpu_wakeup_set(NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx, task_idx);
}

void rdd_init_rnr_tm(void)
{
    uint16_t gsu_idx, tm_rnr_idx, global_gsu_idx, queue_id, port_idx, reproc_idx;
    uint16_t gsu_bb_id, bbhtx_bb_id;

    /* rdd_transmit_task_descriptor_set */
    {
        uint32_t *tx_task_desc_addr_array[5] = {RDD_GSU0_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR,
                                                RDD_GSU1_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR,
                                                RDD_GSU2_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR,
                                                RDD_GSU3_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR,
                                                RDD_GSU4_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR};
        /* every TM runner, except that the service-queue GSU has its own task descriptor (TRANSMIT_SQ_TASK_DESCRIPTOR) */
        for (global_gsu_idx = 0, tm_rnr_idx = 0; tm_rnr_idx < NUM_OF_TM_RUNNERS; tm_rnr_idx++)
        {
            uint8_t max_gsu_idx = NUM_GSU_AT_TM_RNR_IDX(tm_rnr_idx);
            for (gsu_idx = 0; gsu_idx < max_gsu_idx; gsu_idx++)
            {
                if (global_gsu_idx == SERVICE_Q_GSU_IDX)
                {
                    global_gsu_idx++;
                    continue;
                }
                gsu_bb_id = BB_ID_GSU(global_gsu_idx);
                RDD_TRANSMIT_TASK_DESCRIPTOR_GSU_BB_ID_WRITE_CORE(gsu_bb_id, tx_task_desc_addr_array[gsu_idx], 0, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
                
                bbhtx_bb_id = BB_ID_BBHTX(BBHTX_IDX_FROM_TM_RNR_IDX(tm_rnr_idx));
                RDD_TRANSMIT_TASK_DESCRIPTOR_BBHTX_BB_ID_WRITE_CORE(bbhtx_bb_id, tx_task_desc_addr_array[gsu_idx], 0, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
                
                global_gsu_idx++;
            }
        }

        RDD_TRANSMIT_TASK_DESCRIPTOR_GSU_REL_ID_WRITE_G(0, RDD_GSU0_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR, 0);
        RDD_TRANSMIT_TASK_DESCRIPTOR_GSU_REL_ID_WRITE_G(1, RDD_GSU1_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR, 0);
        RDD_TRANSMIT_TASK_DESCRIPTOR_GSU_REL_ID_WRITE_G(2, RDD_GSU2_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR, 0);
        RDD_TRANSMIT_TASK_DESCRIPTOR_GSU_REL_ID_WRITE_G(3, RDD_GSU3_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR, 0);
        RDD_TRANSMIT_TASK_DESCRIPTOR_GSU_REL_ID_WRITE_G(4, RDD_GSU4_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR, 0);

        RDD_TRANSMIT_TASK_DESCRIPTOR_IS_ACK_MSG_SENT_WRITE_G(0, RDD_GSU0_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR, 0);
        RDD_TRANSMIT_TASK_DESCRIPTOR_IS_ACK_MSG_SENT_WRITE_G(0, RDD_GSU1_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR, 0);
        RDD_TRANSMIT_TASK_DESCRIPTOR_IS_ACK_MSG_SENT_WRITE_G(0, RDD_GSU2_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR, 0);
        RDD_TRANSMIT_TASK_DESCRIPTOR_IS_ACK_MSG_SENT_WRITE_G(0, RDD_GSU3_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR, 0);
        RDD_TRANSMIT_TASK_DESCRIPTOR_IS_ACK_MSG_SENT_WRITE_G(0, RDD_GSU4_TRANSMIT_TASK_DESCRIPTOR_ADDRESS_ARR, 0);
    }

    /* rdd_transmit_sq_task_descriptor_set */
    port_idx = 0;
    RDD_TRANSMIT_SQ_TASK_DESCRIPTOR_CHANNEL_ID_WRITE_G(port_idx, RDD_GSU0_TRANSMIT_SQ_TASK_DESCRIPTOR_ADDRESS_ARR, 0);
    gsu_bb_id = BB_ID_GSU(SERVICE_Q_GSU_IDX);
    RDD_TRANSMIT_SQ_TASK_DESCRIPTOR_GSU_BB_ID_WRITE_G(gsu_bb_id, RDD_GSU0_TRANSMIT_SQ_TASK_DESCRIPTOR_ADDRESS_ARR, 0);
    RDD_TRANSMIT_SQ_TASK_DESCRIPTOR_NUM_PD_PER_REQUEST_WRITE_G(2, RDD_GSU0_TRANSMIT_SQ_TASK_DESCRIPTOR_ADDRESS_ARR, 0);

    /* 1-to-1 mapping of the relative service queue (local_queue_num of GSU7) to the absolute egress queue */
    for (queue_id = 0; queue_id < RDD_TRANSMIT_SQ_TASK_DESCRIPTOR_SERVICE_Q_TO_EGRESS_Q_NUMBER; queue_id++)
        RDD_TRANSMIT_SQ_TASK_DESCRIPTOR_SERVICE_Q_TO_EGRESS_Q_WRITE_CORE(CRDP_TM_DEFS_NO_EGRESS_QUEUE_CONFIGURED, 
                                        RDD_GSU0_TRANSMIT_SQ_TASK_DESCRIPTOR_ADDRESS_ARR, 0, queue_id, NUM_OF_PROCESSING_RUNNERS+SQRNR_IDX);
    /* rdd_update_fifo_task_descriptor_set */
    {
        uint32_t *update_fifo_task_desc_addr_array[5] = {RDD_GSU0_UPDATE_FIFO_TASK_DESCRIPTOR_ADDRESS_ARR,
                                                         RDD_GSU1_UPDATE_FIFO_TASK_DESCRIPTOR_ADDRESS_ARR,
                                                         RDD_GSU2_UPDATE_FIFO_TASK_DESCRIPTOR_ADDRESS_ARR,
                                                         RDD_GSU3_UPDATE_FIFO_TASK_DESCRIPTOR_ADDRESS_ARR,
                                                         RDD_GSU4_UPDATE_FIFO_TASK_DESCRIPTOR_ADDRESS_ARR};
        for (global_gsu_idx = 0, tm_rnr_idx = 0; tm_rnr_idx < NUM_OF_TM_RUNNERS; tm_rnr_idx++)
        {
            uint8_t max_gsu_idx = NUM_GSU_AT_TM_RNR_IDX(tm_rnr_idx);
            for (gsu_idx = 0; gsu_idx < max_gsu_idx; gsu_idx++)
            {
                gsu_bb_id = BB_ID_GSU(global_gsu_idx);
                RDD_UPDATE_FIFO_TASK_DESCRIPTOR_GSU_BB_ID_WRITE_CORE(gsu_bb_id, update_fifo_task_desc_addr_array[gsu_idx], 0,
                                                                    NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
                global_gsu_idx++;
            }
        }
        for (gsu_idx = 0; gsu_idx < 5; gsu_idx++)
        {
            RDD_UPDATE_FIFO_TASK_DESCRIPTOR_GSU_REL_ID_WRITE_G(gsu_idx, update_fifo_task_desc_addr_array[gsu_idx], 0);
            RDD_UPDATE_FIFO_TASK_DESCRIPTOR_QM_ID_WRITE_G(0, update_fifo_task_desc_addr_array[gsu_idx], 0);
            RDD_UPDATE_FIFO_TASK_DESCRIPTOR_NUM_ENTRIES_WRITE_G(CRDP_TM_DEFS_UPDATE_FIFO_NUM_ENTRIES, update_fifo_task_desc_addr_array[gsu_idx], 0);
            RDD_UPDATE_FIFO_TASK_DESCRIPTOR_NUM_ENTRIES_PER_WAKEUP_WRITE_G(CRDP_TM_DEFS_UPDATE_FIFO_NUM_ENTRIES, update_fifo_task_desc_addr_array[gsu_idx], 0);
            RDD_UPDATE_FIFO_TASK_DESCRIPTOR_IS_TASK_STARTED_WRITE_G(0, update_fifo_task_desc_addr_array[gsu_idx], 0);
        }
    }

    /* rdd_rl_update_task_descriptor_set */
    RDD_RL_UPDATE_TASK_DESCRIPTOR_TIMER_VALUE_WRITE_G(100, RDD_RL_UPDATE_TASK_DESCRIPTOR_ADDRESS_ARR, 0);
    RDD_RL_UPDATE_TASK_DESCRIPTOR_TIMER_VALUE_MINOR_WRITE_G(20, RDD_RL_UPDATE_TASK_DESCRIPTOR_ADDRESS_ARR, 0);
    RDD_RL_UPDATE_TASK_DESCRIPTOR_NUM_UPDATES_PER_REQ_WRITE_G(20, RDD_RL_UPDATE_TASK_DESCRIPTOR_ADDRESS_ARR, 0, 0);
    RDD_RL_UPDATE_TASK_DESCRIPTOR_NUM_UPDATES_PER_REQ_WRITE_G(20, RDD_RL_UPDATE_TASK_DESCRIPTOR_ADDRESS_ARR, 0, 1);
    RDD_RL_UPDATE_TASK_DESCRIPTOR_NUM_UPDATES_PER_REQ_WRITE_G(20, RDD_RL_UPDATE_TASK_DESCRIPTOR_ADDRESS_ARR, 0, 2);
    RDD_RL_UPDATE_TASK_DESCRIPTOR_NUM_UPDATES_PER_REQ_WRITE_G(20, RDD_RL_UPDATE_TASK_DESCRIPTOR_ADDRESS_ARR, 0, 3);
    RDD_RL_UPDATE_TASK_DESCRIPTOR_NUM_UPDATES_PER_REQ_WRITE_G(20, RDD_RL_UPDATE_TASK_DESCRIPTOR_ADDRESS_ARR, 0, 4);

    /* rdd_aqm_queue_descriptor_set */
    for (queue_id = 0; queue_id < CRDP_TM_DEFS_MAX_NUM_QUEUES_PER_RNR; queue_id++)
        RDD_AQM_QUEUE_DESCRIPTOR_AQM_TYPE_WRITE_G(AQM_TYPE_DROP_ALL, RDD_AQM_QUEUE_TABLE_ADDRESS_ARR, queue_id);

    /* rdd_aqm_probability_calc_descriptor_set */
    RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_TIMER_VALUE_WRITE_G(RDD_TM_AQM_TIMER_VALUE_US, RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_ADDRESS_ARR, 0);
    RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_TIMER_VALUE_MINOR_WRITE_G(1/*us*/, RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_ADDRESS_ARR, 0);
    RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_LAQM_COUPLING_FACTOR_WRITE_G(16 /*unit is 0.125, i.e. K=2*/, RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_ADDRESS_ARR, 0);
    rdd_set_pi2_cfg(RDD_PI2_RTT_MAX_30MS, RDD_PI2_TARGET_DELAY_5MS);

    /* rdd_gsu_setting_table_set */
    for (global_gsu_idx = 0, tm_rnr_idx = 0; tm_rnr_idx < NUM_OF_TM_RUNNERS; tm_rnr_idx++)
    {
        uint8_t max_gsu_idx = NUM_GSU_AT_TM_RNR_IDX(tm_rnr_idx);
        for (gsu_idx = 0; gsu_idx < max_gsu_idx; gsu_idx++)
        {
            gsu_bb_id = BB_ID_GSU(global_gsu_idx);
            RDD_GSU_SETTING_GSU_BB_ID_WRITE_CORE(gsu_bb_id, RDD_GSU_SETTING_TABLE_ADDRESS_ARR, gsu_idx, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
            RDD_GSU_SETTING_EXCESSIVE_DELAY_THRESHOLD_PI2_WRITE_CORE(drv_qm_convert_us_to_timestamp_ticks(EXCESSIVE_DELAY_THRESHOLD_PI2, AQM_TYPE_PI2), 
                    RDD_GSU_SETTING_TABLE_ADDRESS_ARR, gsu_idx, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
            RDD_GSU_SETTING_EXCESSIVE_DELAY_THRESHOLD_LAQM_WRITE_CORE(drv_qm_convert_us_to_timestamp_ticks(EXCESSIVE_DELAY_THRESHOLD_LAQM, AQM_TYPE_L4S),
                    RDD_GSU_SETTING_TABLE_ADDRESS_ARR, gsu_idx, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
            RDD_GSU_SETTING_EXCESSIVE_DELAY_THRESHOLD_NOAQM_WRITE_CORE(drv_qm_convert_us_to_timestamp_ticks(EXCESSIVE_DELAY_THRESHOLD_NOAQM, AQM_TYPE_NONE),
                    RDD_GSU_SETTING_TABLE_ADDRESS_ARR, gsu_idx, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
            RDD_GSU_SETTING_EXCESSIVE_DELAY_NOAQM_ENABLED_WRITE_CORE(0 /* disabled */, RDD_GSU_SETTING_TABLE_ADDRESS_ARR, gsu_idx, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
            global_gsu_idx++;
        }
    }

    /* rdd_transmit_nogsu_task_descriptor_set */
    {
        /* Reprocessing indexes: */
        /*         0 - IPTV      */
        /*         1 - MIRROR    */
        /*         2 - ABS       */
        uint32_t *transmit_nogsu_task_desc_addr_array[2] = {RDD_REPROC0_TRANSMIT_NOGSU_TASK_DESCRIPTOR_ADDRESS_ARR,
                                                            RDD_REPROC1_TRANSMIT_NOGSU_TASK_DESCRIPTOR_ADDRESS_ARR};
        for (reproc_idx = 0; reproc_idx < 2; reproc_idx++)
        {
            RDD_TRANSMIT_NOGSU_TASK_DESCRIPTOR_BBHTX_BB_ID_WRITE_G(BB_ID_BBHTX(2), transmit_nogsu_task_desc_addr_array[reproc_idx], 0);
            RDD_TRANSMIT_NOGSU_TASK_DESCRIPTOR_CHANNEL_ID_WRITE_G(BBHTX_2_CHANNEL_IPTV + reproc_idx, transmit_nogsu_task_desc_addr_array[reproc_idx], 0);
        }
    }

    /* rdd_driver_service_task_descriptor_set */
    RDD_DRIVER_SERVICE_TASK_DESCRIPTOR_REQUEST_READ_PTR_WRITE_G(0, RDD_DRIVER_SERVICE_TASK_DESCRIPTOR_ADDRESS_ARR, 0);
    for (queue_id = 0; queue_id < CRDP_TM_DEFS_DRIVER_SERVICE_NUM_ENTRIES; queue_id++)
        RDD_DRIVER_SERVICE_REQUEST_DRIVER_SERVICE_FLUSH_CMD_WRITE_G(0, RDD_DRIVER_SERVICE_TABLE_ADDRESS_ARR, queue_id);

#ifdef EPON
    for (queue_id = 0; queue_id < RDD_LLID_QUEUE_TABLE_SIZE; queue_id++)
        rdd_llid_queue_descriptor_set(queue_id, QM_EPON_802_1AE_OVERHEAD_DEFAULT, QM_EPON_SCI_OVERHEAD_DEFAULT, QM_EPON_FEC_OVERHEAD_DEFAULT);
#endif

    /* rdd_tx_mirror_task_descriptor_set */
    /* rdd_update_mirror_task_descriptor_set */
    {
        uint32_t *task_desc_addr_array[CRDP_TM_DEFS_NUM_MIRROR_UPDATE_TASKS] = {MIRRNR_UPDATE_MIRROR_DESC_ADDR_ARR_LIST};
        uint32_t update_mirror_task_idx = 0;
        for (update_mirror_task_idx = 0; update_mirror_task_idx < CRDP_TM_DEFS_NUM_MIRROR_UPDATE_TASKS; update_mirror_task_idx++)
        {
            uint32_t origbbhtx_port_offset = 0;
            for (origbbhtx_port_offset = 0; origbbhtx_port_offset < CRDP_TM_DEFS_MAX_MIRROR_PORTS_PER_UPDATE_TASK; origbbhtx_port_offset++)
            {
                RDD_TRANSMIT_MIRROR_DESCRIPTOR_MIRROR_MODE_WRITE_G(MIRROR_MODE_DISABLED, RDD_TRANSMIT_MIRROR_DESCRIPTOR_ADDRESS_ARR, 
                            update_mirror_task_idx*CRDP_TM_DEFS_MAX_MIRROR_PORTS_PER_UPDATE_TASK+origbbhtx_port_offset);

                RDD_UPDATE_MIRROR_DESCRIPTOR_UPDATE_MIRROR_COUNTERS_PREVIOUS_SCHRNR_WR_PTR_WRITE_G(0, task_desc_addr_array[update_mirror_task_idx], origbbhtx_port_offset);
                RDD_UPDATE_MIRROR_DESCRIPTOR_UPDATE_MIRROR_COUNTERS_PREVIOUS_ORIGBBHTX_WR_PTR_WRITE_G(0, task_desc_addr_array[update_mirror_task_idx], origbbhtx_port_offset);
                RDD_UPDATE_MIRROR_DESCRIPTOR_UPDATE_MIRROR_COUNTERS_PREVIOUS_SCHRNR_SKIPPED_PD_CNT_WRITE_G(0, task_desc_addr_array[update_mirror_task_idx], origbbhtx_port_offset);
                RDD_UPDATE_MIRROR_DESCRIPTOR_UPDATE_MIRROR_COUNTERS_ONGOING_WRITTEN_PDS_WRITE_G(0, task_desc_addr_array[update_mirror_task_idx], origbbhtx_port_offset);
                RDD_UPDATE_MIRROR_DESCRIPTOR_UPDATE_MIRROR_COUNTERS_ONGOING_SKIPPED_PDS_WRITE_G(0, task_desc_addr_array[update_mirror_task_idx], origbbhtx_port_offset);
                RDD_UPDATE_MIRROR_DESCRIPTOR_UPDATE_MIRROR_SETTINGS_UPDATE_MIRROR_TASK_IDX_WRITE_G(update_mirror_task_idx, task_desc_addr_array[update_mirror_task_idx], 0);  
            }
        }
    }

    RDD_COMMON_MIRROR_DESCRIPTOR_WAKE_UP_TX_MIRROR_WRITE_G(1, RDD_COMMON_MIRROR_DESCRIPTOR_ADDRESS_ARR, 0);
    
    {
        uint32_t *schrnr_ptr_update_addr_array[CRDP_TM_DEFS_NUM_MIRROR_UPDATE_TASKS] = {MIRRNR_SCHRNR_PTR_UPDATE_ADDR_ARR_LIST};
        uint32_t update_mirror_task_idx;

        for (update_mirror_task_idx = 0; update_mirror_task_idx < CRDP_TM_DEFS_NUM_MIRROR_UPDATE_TASKS; update_mirror_task_idx++)
        {
            for (port_idx = 0; port_idx < CRDP_TM_DEFS_MAX_MIRROR_PORTS_PER_UPDATE_TASK; port_idx++)
            {
                RDD_SCHRNR_PTR_UPDATE_WR_PTR_WRITE_G(0, schrnr_ptr_update_addr_array[update_mirror_task_idx], port_idx);
                RDD_SCHRNR_PTR_UPDATE_SKIPPED_PD_CNT_WRITE_G(0, schrnr_ptr_update_addr_array[update_mirror_task_idx], port_idx);
            }
        }
    }

    for (gsu_idx = 0; gsu_idx < RDD_DS_TM_SCHRNR_PTR_UPDATE_SIZE; gsu_idx++)
    {
        RDD_SCHRNR_PTR_UPDATE_64_SCHRNR_PTR_UPDATE_WR_PTR_WRITE_G(0, RDD_DS_TM_SCHRNR_PTR_UPDATE_ADDRESS_ARR, gsu_idx);
        RDD_SCHRNR_PTR_UPDATE_64_SCHRNR_PTR_UPDATE_SKIPPED_PD_CNT_WRITE_G(0, RDD_DS_TM_SCHRNR_PTR_UPDATE_ADDRESS_ARR, gsu_idx);
        RDD_MIRRNR_PTR_UPDATE_64_MIRRNR_PTR_UPDATE_RD_PTR_WRITE_G(0, RDD_DS_TM_MIRRNR_PTR_UPDATE_64_ADDRESS_ARR, gsu_idx);
    }
    for (port_idx = 0; port_idx < RDD_US_TM_SCHRNR_PTR_UPDATE_SIZE; port_idx++)/* Redwood A0: Egress mirroring for 8 TCONTs */
    {
        RDD_SCHRNR_PTR_UPDATE_64_SCHRNR_PTR_UPDATE_WR_PTR_WRITE_G(0, RDD_US_TM_SCHRNR_PTR_UPDATE_ADDRESS_ARR, port_idx);
        RDD_SCHRNR_PTR_UPDATE_64_SCHRNR_PTR_UPDATE_SKIPPED_PD_CNT_WRITE_G(0, RDD_US_TM_SCHRNR_PTR_UPDATE_ADDRESS_ARR, port_idx);
        RDD_MIRRNR_PTR_UPDATE_64_MIRRNR_PTR_UPDATE_RD_PTR_WRITE_G(0, RDD_US_TM_MIRRNR_PTR_UPDATE_64_ADDRESS_ARR, port_idx);
    }

    for (queue_id = 0; queue_id < SERVICE_Q_QSET_SIZE_TIMES_QUANTITY; queue_id++)
    {
        RDD_SQ_QSET_INDEX_TABLE_QSET_INDEX_WRITE_G(queue_id%SERVICE_Q_QSET_SIZE, RDD_SQ_QSET_INDEX_TABLE_ADDRESS_ARR, 0, queue_id);
    }
}

bdmf_error_t rdd_set_service_q_to_egress_q(uint32_t local_service_q, uint32_t egress_q)
{
    uint16_t current_egress_q = CRDP_TM_DEFS_NO_EGRESS_QUEUE_CONFIGURED;

    if (local_service_q >= RDD_TRANSMIT_SQ_TASK_DESCRIPTOR_SERVICE_Q_TO_EGRESS_Q_NUMBER)
        return BDMF_ERR_RANGE;

    RDD_TRANSMIT_SQ_TASK_DESCRIPTOR_SERVICE_Q_TO_EGRESS_Q_READ_CORE(current_egress_q, RDD_GSU0_TRANSMIT_SQ_TASK_DESCRIPTOR_ADDRESS_ARR, 0,
                                        local_service_q, NUM_OF_PROCESSING_RUNNERS+SQRNR_IDX);

    if ((current_egress_q != CRDP_TM_DEFS_NO_EGRESS_QUEUE_CONFIGURED) && (current_egress_q != egress_q))
    {
        BDMF_TRACE_ERR("Reconfiguring local service queue %d from egress queue %d to egress queue %d is not allowed\n", local_service_q, current_egress_q, egress_q);
        return BDMF_ERR_PARM;
    }

    RDD_TRANSMIT_SQ_TASK_DESCRIPTOR_SERVICE_Q_TO_EGRESS_Q_WRITE_CORE(egress_q, RDD_GSU0_TRANSMIT_SQ_TASK_DESCRIPTOR_ADDRESS_ARR, 0, 
                                        local_service_q, NUM_OF_PROCESSING_RUNNERS+SQRNR_IDX);
    
    return BDMF_ERR_OK;
}

bdmf_error_t rdd_get_service_q_to_egress_q(uint32_t local_service_q, uint32_t *egress_q)
{
    uint16_t current_egress_q = CRDP_TM_DEFS_NO_EGRESS_QUEUE_CONFIGURED;
    
    if (local_service_q >= RDD_TRANSMIT_SQ_TASK_DESCRIPTOR_SERVICE_Q_TO_EGRESS_Q_NUMBER)
        return BDMF_ERR_RANGE;
    
    RDD_TRANSMIT_SQ_TASK_DESCRIPTOR_SERVICE_Q_TO_EGRESS_Q_READ_CORE(current_egress_q,
                                                                    RDD_GSU0_TRANSMIT_SQ_TASK_DESCRIPTOR_ADDRESS_ARR, 0,
                                                                    local_service_q, NUM_OF_PROCESSING_RUNNERS + SQRNR_IDX);

    if (current_egress_q == CRDP_TM_DEFS_NO_EGRESS_QUEUE_CONFIGURED)
        return BDMF_ERR_NOENT;
    
    *egress_q = current_egress_q;
    return BDMF_ERR_OK;
}

typedef struct rdd_pi2_alpha_beta_s
{
    uint16_t alpha;
    uint16_t beta;
} rdd_pi2_alpha_beta_t;

/* Coefficients calculated for RDD_TM_AQM_TIMER_VALUE_US = 5000 (i.e. 5 ms) */
static const rdd_pi2_alpha_beta_t rdd_pi2_coeff_per_rtt_max[] = {
    [RDD_PI2_RTT_MAX_30MS]  = { 37, 671 },
    [RDD_PI2_RTT_MAX_50MS]  = { 13, 403 },
    [RDD_PI2_RTT_MAX_100MS] = { 3, 201 }
};

static struct
{
    rdd_pi2_rtt_max_t rtt_max;
    rdd_pi2_target_delay_t target_delay;
} rdd_pi2_cfg;

void rdd_set_pi2_cfg(rdd_pi2_rtt_max_t rtt_max, rdd_pi2_target_delay_t target_delay)
{
    const rdd_pi2_alpha_beta_t *coeff = &rdd_pi2_coeff_per_rtt_max[rtt_max];

    uint8_t target_delay_ticks = drv_qm_convert_us_to_timestamp_ticks(1000 * target_delay, AQM_TYPE_PI2);

    RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_ALPHA_COEFF_WRITE_G(coeff->alpha, RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_ADDRESS_ARR, 0);
    RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_BETA_COEFF_WRITE_G(coeff->beta, RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_ADDRESS_ARR, 0);
    RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_TARGET_DELAY_WRITE_G(target_delay_ticks, RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_ADDRESS_ARR, 0);

    rdd_pi2_cfg.rtt_max = rtt_max;
    rdd_pi2_cfg.target_delay = target_delay;
}

void rdd_get_pi2_cfg(rdd_pi2_rtt_max_t *rtt_max, rdd_pi2_target_delay_t *target_delay)
{
    *rtt_max = rdd_pi2_cfg.rtt_max;
    *target_delay = rdd_pi2_cfg.target_delay;
}

void rdd_set_aqm_q_desc_offset(uint16_t gsu_idx, uint16_t rnr_base_q_qm)
{
    uint8_t tm_rnr_idx = TM_RNR_IDX_FROM_GSU_IDX(gsu_idx);
    RDD_GSU_SETTING_AQM_Q_DESC_OFFSET_WRITE_CORE(rnr_base_q_qm, RDD_GSU_SETTING_TABLE_ADDRESS_ARR, 
                                        TM_RNR_RELATIVE_IDX_FROM_GSU_IDX(gsu_idx), NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
}

void rdd_set_max_used_relative_q_num(uint16_t gsu_idx, uint16_t max_queue_idx)
{
    uint8_t tm_rnr_idx = TM_RNR_IDX_FROM_GSU_IDX(gsu_idx);
    RDD_GSU_SETTING_MAX_USED_RELATIVE_Q_NUM_WRITE_CORE(max_queue_idx, RDD_GSU_SETTING_TABLE_ADDRESS_ARR, 
                                        TM_RNR_RELATIVE_IDX_FROM_GSU_IDX(gsu_idx), NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
}

void rdd_enable_timer_tasks(uint32_t global_gsu_idx, uint8_t enable)
{
    uint32_t local_gsu_idx = TM_RNR_RELATIVE_IDX_FROM_GSU_IDX(global_gsu_idx);
    uint32_t tm_rnr_idx = TM_RNR_IDX_FROM_GSU_IDX(global_gsu_idx);

    RDD_GSU_SETTING_ENABLE_TIMER_TASKS_WRITE_CORE(enable, RDD_GSU_SETTING_TABLE_ADDRESS_ARR, local_gsu_idx, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
}

/* CRDP-TODO:   Call from in rdpa_llid_set_channel_attr() in rdpa_llid.c once EPON flag is set for Redwood.
 *              A default value is set in  rdp_drv_qm.h   SWBCACPE-71533 */
#ifdef EPON
bdmf_error_t rdd_llid_queue_descriptor_set(int8_t queue_id, bdmf_boolean _802_1ae_overhead, bdmf_boolean sci_overhead, bdmf_boolean fec_overhead)
{
    uint8_t core_id = get_runner_idx(us_tm_runner_image);

    if ((queue_id < 0) || (queue_id >= RDD_LLID_QUEUE_TABLE_SIZE))
        return BDMF_ERR_PARM;

    RDD_LLID_QUEUE_DESCRIPTOR_FEC_OVERHEAD_WRITE_CORE(fec_overhead, RDD_LLID_QUEUE_TABLE_ADDRESS_ARR, queue_id, core_id);
    RDD_LLID_QUEUE_DESCRIPTOR_SCI_OVERHEAD_WRITE_CORE(sci_overhead, RDD_LLID_QUEUE_TABLE_ADDRESS_ARR, queue_id, core_id);
    RDD_LLID_QUEUE_DESCRIPTOR__802_1AE_OVERHEAD_WRITE_CORE(_802_1ae_overhead, RDD_LLID_QUEUE_TABLE_ADDRESS_ARR, queue_id, core_id);

    return BDMF_ERR_OK;
}
#else
bdmf_error_t rdd_llid_queue_descriptor_set(int8_t queue_id, bdmf_boolean _802_1ae_overhead, bdmf_boolean sci_overhead, bdmf_boolean fec_overhead)
{
    return BDMF_ERR_NOT_SUPPORTED;   /* no EPON LLIDs */
}
#endif

int rdd_set_aqm_type(uint8_t tm_rnr_idx, rdd_aqm_type aqm_type, uint16_t queue_id)
{
    uint32_t *table_address_arr = RDD_AQM_QUEUE_TABLE_ADDRESS_ARR;
    aqm_type = (aqm_type == AQM_TYPE_NONE ? AQM_TYPE_DROP_ALL : aqm_type);

    /* An L4S queue is always coupled with the PI2_CLASSIC queue at queue_id-1
     * (firmware reads that descriptor when the L4S queue is overloaded); queue_id 0
     * has no such partner and would underflow the SRAM table index. */
    if (aqm_type == AQM_TYPE_L4S && queue_id == 0)
    {
        BDMF_TRACE_ERR("L4S queue requires a PI2_CLASSIC partner at queue_id-1; rejecting queue_id 0\n");
        return BDMF_ERR_PARM;
    }

    RDD_AQM_QUEUE_DESCRIPTOR_DROPMARK_PROBABILITY_WRITE_CORE(0, table_address_arr, queue_id, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
    RDD_AQM_QUEUE_DESCRIPTOR_PREVIOUS_Q_DELAY_WRITE_CORE(0, table_address_arr, queue_id, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
    RDD_AQM_QUEUE_DESCRIPTOR_OVERLOAD_WRITE_CORE(0, table_address_arr, queue_id, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
    RDD_AQM_QUEUE_DESCRIPTOR_EXCESSIVE_DELAY_WRITE_CORE(0, table_address_arr, queue_id, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
    RDD_AQM_QUEUE_DESCRIPTOR_AQM_TYPE_WRITE_CORE(aqm_type, table_address_arr, queue_id, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
    RDD_AQM_QUEUE_CFG_FORCE_EXCESSIVE_DELAY_WRITE_CORE(0, RDD_AQM_QUEUE_CFG_TABLE_ADDRESS_ARR, queue_id, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);

    return BCM_ERR_OK;
}

/* Force excessive delay on a queue to disable itwithout touching the state */
int rdd_force_excessive_delay_on_queue(uint32_t global_gsu_idx, uint16_t queue_id, uint32_t force_excessive_delay)
{
    uint32_t tm_rnr_idx = TM_RNR_IDX_FROM_GSU_IDX(global_gsu_idx);

    RDD_AQM_QUEUE_CFG_FORCE_EXCESSIVE_DELAY_WRITE_CORE(force_excessive_delay, RDD_AQM_QUEUE_CFG_TABLE_ADDRESS_ARR, queue_id, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);

#ifdef RDP_SIM
    /* force_excessive_delay only takes effect once the UpdateAQM task has promoted it into
     * excessive_delay, which is the flag UpdateFifo drops on. That task runs on a
     * RDD_TM_AQM_TIMER_VALUE_US (5 ms) period, but a simulation advances only about 1 ms of Runner
     * time and injects its traffic in the first few microseconds - so the promotion never happens
     * and a disabled queue keeps forwarding. Set the flag the task would have set, so that
     * disabling a queue is effective immediately in the simulator. */
    RDD_AQM_QUEUE_DESCRIPTOR_EXCESSIVE_DELAY_WRITE_CORE(force_excessive_delay, RDD_AQM_QUEUE_TABLE_ADDRESS_ARR, queue_id, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
#endif

    return BCM_ERR_OK;
}

int rdd_aqm_stats_enable_on_queue(uint32_t global_gsu_idx, uint16_t queue_id, uint32_t enable)
{
    DRIVER_SERVICE_REQUEST_STRUCT request_info;
    uint32_t local_gsu_idx = TM_RNR_RELATIVE_IDX_FROM_GSU_IDX(global_gsu_idx);
    uint8_t tm_rnr_idx = TM_RNR_IDX_FROM_GSU_IDX(global_gsu_idx);
    int rc;

    request_info.dword_64[0] = 0;
    request_info.driver_service_aqm_stats_enable.cmd = DRIVER_SERVICE_TYPE_AQM_STATS_ENABLE;
    request_info.driver_service_aqm_stats_enable.gsu_idx = local_gsu_idx;
    request_info.driver_service_aqm_stats_enable.enable = enable;
    request_info.driver_service_aqm_stats_enable.relative_q_num = queue_id;

    rc = rdd_write_driver_service_request(tm_rnr_idx, request_info, NULL);
    return rc;
}

/* Set the excessive delay thresholds for PI2, LAQM and NOAQM.
 * Note that the excessive delay feature is enabled/disabled through rdd_fw_flush_enable() to align with XRDP, 
 * but only for NOAQM. AQM queues will still have the excessive delay feature to prevent overflow in the timestamp 
 * (and its pollution of dropmark_probability). */
int rdd_set_excessive_delay_threshold(uint32_t global_gsu_idx, uint16_t max_queue_delay)
{
    uint32_t local_gsu_idx = global_gsu_idx % EGRESS_MAX_GSU_PER_RNR;
    uint32_t tm_rnr_idx = TM_RNR_IDX_FROM_GSU_IDX(global_gsu_idx);
    uint32_t threshold_pi2 = MIN(max_queue_delay*1000, EXCESSIVE_DELAY_THRESHOLD_PI2);
    uint32_t threshold_laqm = MIN(max_queue_delay*1000, EXCESSIVE_DELAY_THRESHOLD_LAQM);
    uint32_t threshold_noaqm = max_queue_delay*1000;

    if (max_queue_delay == MAX_QUEUE_DELAY_DEFAULT)
    {
        threshold_pi2 = EXCESSIVE_DELAY_THRESHOLD_PI2; 
        threshold_laqm = EXCESSIVE_DELAY_THRESHOLD_LAQM;
        threshold_noaqm = EXCESSIVE_DELAY_THRESHOLD_NOAQM;
    }

    RDD_GSU_SETTING_EXCESSIVE_DELAY_THRESHOLD_PI2_WRITE_CORE(drv_qm_convert_us_to_timestamp_ticks(threshold_pi2, AQM_TYPE_PI2),
                                                                RDD_GSU_SETTING_TABLE_ADDRESS_ARR, local_gsu_idx, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
    RDD_GSU_SETTING_EXCESSIVE_DELAY_THRESHOLD_LAQM_WRITE_CORE(drv_qm_convert_us_to_timestamp_ticks(threshold_laqm, AQM_TYPE_L4S),
                                                                RDD_GSU_SETTING_TABLE_ADDRESS_ARR, local_gsu_idx, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
    RDD_GSU_SETTING_EXCESSIVE_DELAY_THRESHOLD_NOAQM_WRITE_CORE(drv_qm_convert_us_to_timestamp_ticks(threshold_noaqm, AQM_TYPE_NONE),
                                                                RDD_GSU_SETTING_TABLE_ADDRESS_ARR, local_gsu_idx, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);

    return BCM_ERR_OK;
}

/* Enable or disable the excessive delay feature for NOAQM.
 *     my_system.cfg = sSystemConfig(flush_stale_packets_mode="yes"). See rpda_fw_flush_enable in rdpa_system_ex.c */
void rdd_fw_flush_enable(bdmf_boolean enable)
{
    uint16_t gsu_idx, tm_rnr_idx;

    for (tm_rnr_idx = 0; tm_rnr_idx < NUM_OF_TM_RUNNERS; tm_rnr_idx++)
    {
        uint8_t max_gsu_idx = NUM_GSU_AT_TM_RNR_IDX(tm_rnr_idx);
        for (gsu_idx = 0; gsu_idx < max_gsu_idx; gsu_idx++)
        {
            RDD_GSU_SETTING_EXCESSIVE_DELAY_NOAQM_ENABLED_WRITE_CORE(enable, RDD_GSU_SETTING_TABLE_ADDRESS_ARR, gsu_idx, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
        }
    }
}

/* Driver service request support */
static uint32_t driver_service_write_ptr[NUM_OF_TM_RUNNERS];

/* Validate a driver service request before it is queued to the TM runner */
static bdmf_error_t rdd_check_driver_service_request(uint32_t tm_image, uint32_t tm_runner_idx, DRIVER_SERVICE_REQUEST_STRUCT service_request)
{
    if ((service_request.driver_service_skeleton.cmd == DRIVER_SERVICE_TYPE_NONE) || (service_request.driver_service_skeleton.cmd > DRIVER_SERVICE_TYPE_LAST))
        return BDMF_ERR_NOT_SUPPORTED;

    if (service_request.driver_service_skeleton.cmd == DRIVER_SERVICE_TYPE_FLUSH || service_request.driver_service_skeleton.cmd == DRIVER_SERVICE_TYPE_AQM_STATS_ENABLE)
    {
        uint32_t gsu_idx = (service_request.driver_service_skeleton.cmd == DRIVER_SERVICE_TYPE_FLUSH) ? 
                            service_request.driver_service_flush.gsu_idx : service_request.driver_service_aqm_stats_enable.gsu_idx;
        uint32_t relative_q_num = (service_request.driver_service_skeleton.cmd == DRIVER_SERVICE_TYPE_FLUSH) ? 
                                   service_request.driver_service_flush.relative_q_num : service_request.driver_service_aqm_stats_enable.relative_q_num;
        uint32_t max_used_relative_q_num;

        if (gsu_idx >= EGRESS_MAX_GSU_PER_RNR)
            return BDMF_ERR_PARM;

        RDD_GSU_SETTING_MAX_USED_RELATIVE_Q_NUM_READ_CORE(max_used_relative_q_num, RDD_GSU_SETTING_TABLE_ADDRESS_ARR,
                                                            gsu_idx, NUM_OF_PROCESSING_RUNNERS+tm_runner_idx);

        if (relative_q_num > max_used_relative_q_num)
            return BDMF_ERR_PARM;
    }

    if (service_request.driver_service_skeleton.cmd == DRIVER_SERVICE_TYPE_ENABLE_EGRESS_MIRROR)
    {
        uint32_t info_offset = service_request.driver_service_egress_mirror_enable.mirror_port_info_offset;

        if ((tm_image == IMAGE_TM_WAN) && (info_offset >= CRDP_TM_DEFS_NUM_MIRROR_PORTS_SCHRNR_US))
            return BDMF_ERR_PARM;
        if ((tm_image == IMAGE_TM_LAN) && (info_offset >= CRDP_TM_DEFS_NUM_MIRROR_PORTS_SCHRNR_DS))
            return BDMF_ERR_PARM;
    }

    return BDMF_ERR_OK;
}

/* Write a driver service request to the TM runner - similar to tm_runner_write_driver_service_request
 *
 * Usage example:
 *     DRIVER_SERVICE_REQUEST_STRUCT request_info;
 *     request_info.dword_64[0] = 0;
 *     request_info.driver_service_flush.cmd = DRIVER_SERVICE_TYPE_FLUSH;
 *     request_info.driver_service_flush.gsu_idx = local_gsu_idx;
 *     request_info.driver_service_flush.relative_q_num = relative_queue_id;
 *     rc = rdd_write_driver_service_request(tm_rnr_idx, request_info, NULL);
 */
bdmf_error_t rdd_write_driver_service_request(uint8_t tm_runner_idx, DRIVER_SERVICE_REQUEST_STRUCT service_request, uint32_t *response_ptr)
{
    bdmf_error_t rc;

    if (tm_runner_idx >= NUM_OF_TM_RUNNERS)
        return BDMF_ERR_PARM;

    uint32_t tm_image = GET_TM_RUNNER_IMAGE(tm_runner_idx);
    uint32_t task_idx = GET_DRIVER_SERVICE_TASK_ID(tm_image);

    rc = rdd_check_driver_service_request(tm_image, tm_runner_idx, service_request);
    if (rc != BDMF_ERR_OK)
        return rc;

    /* A single spinlock for all 4 TM Runners: We could split this up per Runner but given the low number, 1 should be sufficient.*/
    bdmf_fastlock_lock(&tm_driver_service_lock);

    /* compare SRAM read pointer with driver write pointer */
    uint32_t current_rd_ptr, current_cmd;
    uint32_t runner_write_ptr = driver_service_write_ptr[tm_runner_idx];

    RDD_DRIVER_SERVICE_TASK_DESCRIPTOR_REQUEST_READ_PTR_READ_CORE(current_rd_ptr, 
        RDD_DRIVER_SERVICE_TASK_DESCRIPTOR_ADDRESS_ARR, 0, NUM_OF_PROCESSING_RUNNERS+tm_runner_idx);
    RDD_DRIVER_SERVICE_REQUEST_DRIVER_SERVICE_SKELETON_CMD_READ_CORE(current_cmd, 
        RDD_DRIVER_SERVICE_TABLE_ADDRESS_ARR, current_rd_ptr, NUM_OF_PROCESSING_RUNNERS+tm_runner_idx);
 
    int queue_empty = ((current_rd_ptr == runner_write_ptr) && (current_cmd == 0)) ? 1 : 0;
    uint8_t free_entries = ((runner_write_ptr > current_rd_ptr) ? CRDP_TM_DEFS_DRIVER_SERVICE_NUM_ENTRIES : 0) + 
                          current_rd_ptr - runner_write_ptr + 
                          (queue_empty ? CRDP_TM_DEFS_DRIVER_SERVICE_NUM_ENTRIES : 0);

    RDD_BTRACE("TM Runner Driver Service Request: tm_runner_idx %d, current free_entries = %d (rd %d wr %d), new command type = %d\n", 
        tm_runner_idx, free_entries, current_rd_ptr, runner_write_ptr, service_request.driver_service_skeleton.cmd);

    uint32_t max_tries = 5000; /* ~5 ms */
    while (free_entries == 0)
    {
        bcmos_usleep(1);
        if (--max_tries == 0)
        {
            RDD_BTRACE("TM Runner Driver Service Request: timeout waiting for free entry (tm_runner_idx %d)\n", tm_runner_idx);
            bdmf_fastlock_unlock(&tm_driver_service_lock);
            return BDMF_ERR_STATE;
        }
        RDD_DRIVER_SERVICE_TASK_DESCRIPTOR_REQUEST_READ_PTR_READ_CORE(current_rd_ptr,
            RDD_DRIVER_SERVICE_TASK_DESCRIPTOR_ADDRESS_ARR, 0, NUM_OF_PROCESSING_RUNNERS+tm_runner_idx);
        RDD_DRIVER_SERVICE_REQUEST_DRIVER_SERVICE_SKELETON_CMD_READ_CORE(current_cmd,
            RDD_DRIVER_SERVICE_TABLE_ADDRESS_ARR, current_rd_ptr, NUM_OF_PROCESSING_RUNNERS+tm_runner_idx);
        queue_empty = ((current_rd_ptr == runner_write_ptr) && (current_cmd == 0)) ? 1 : 0;
        free_entries = ((runner_write_ptr > current_rd_ptr) ? CRDP_TM_DEFS_DRIVER_SERVICE_NUM_ENTRIES : 0) +
                      current_rd_ptr - runner_write_ptr +
                      (queue_empty ? CRDP_TM_DEFS_DRIVER_SERVICE_NUM_ENTRIES : 0);
    }

    /* write request to SRAM */
    CORE_MWRITE_32((RDD_DRIVER_SERVICE_TABLE_ADDRESS_ARR), 
                  runner_write_ptr*sizeof(DRIVER_SERVICE_REQUEST_STRUCT), 
                  service_request.word_32[0], 
                  NUM_OF_PROCESSING_RUNNERS+tm_runner_idx);
    CORE_MWRITE_32((RDD_DRIVER_SERVICE_TABLE_ADDRESS_ARR), 
                  runner_write_ptr*sizeof(DRIVER_SERVICE_REQUEST_STRUCT) + 4, 
                  service_request.word_32[1], 
                  NUM_OF_PROCESSING_RUNNERS+tm_runner_idx);

    /* Wake up the driver service task on the TM runner */
    rdd_wakeup_tm_task(tm_runner_idx, task_idx);

    /* keep track of the write ptr to read the command response if needed */
    if (response_ptr)
        *response_ptr = runner_write_ptr;
    
    /* update runner write pointer */
    runner_write_ptr = (runner_write_ptr + 1) & (CRDP_TM_DEFS_DRIVER_SERVICE_NUM_ENTRIES-1);
    driver_service_write_ptr[tm_runner_idx] = runner_write_ptr;
    
    bdmf_fastlock_unlock(&tm_driver_service_lock);
    
    return BDMF_ERR_OK;
}
