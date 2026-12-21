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

#include "rdd_tm_shell.h"
#include "rdd.h"
#include "rdd_map_auto.h"
#include "rdd_common.h"
#include "rdp_common.h"
#include "rdp_drv_qm.h"
#include "rdd_scheduling.h"
#include "hw_defs.h"
#include "drv_tm_tree.h"
#include "drv_tm_global.h"
#define ROUND_AND_DIVIDE(a, b) ((b) ? ((a) + (b)/2) / (b) : 0)
#ifdef RDP_SIM
#include "sim_support.h"
#endif /*RDP_SIM*/

static void print_pd(bdmf_session_handle session, uint32_t *pd_addr_arr, uint16_t core_idx, uint32_t pd_offset, uint16_t num_print_pds)
{
    uint16_t current_print_pd = (pd_offset-1) & ((RDD_TX_GSU0_PD_EMU_DBG_MEM_SIZE / (sizeof(PROCESSING_QM_TX_DESCRIPTOR_STRUCT) / 4))-1);
    uint32_t read_value, iter;

    num_print_pds = MIN(num_print_pds, (RDD_TX_GSU0_PD_EMU_DBG_MEM_SIZE / (sizeof(PROCESSING_QM_TX_DESCRIPTOR_STRUCT) / 4)));

    for (iter = 0; iter < num_print_pds; iter++)
    {
        PROCESSING_QM_TX_DESCRIPTOR_STRUCT pd = {};
        int w;

        for (w = 0; w < sizeof(pd) / 4; w++)
        {
            CORE_MREAD_32(pd_addr_arr, current_print_pd * sizeof(pd) + w * 4, read_value, core_idx);
            pd.word_32[w] = read_value;
        }

#if defined(EGR_PD_128)
        bdmf_session_print(session, "             | PD %03d           | 0x%08x %08x %08x %08x -- timestamp %u  total_plen %4u  number_of_packets %2u  pd_type %d  ecn %d\n",
                                current_print_pd, pd.word_32[0], pd.word_32[1], pd.word_32[2], pd.word_32[3],
                                pd.timestamp, pd.packet_length, pd.number_of_packets, pd.pd_type, pd.ecn_or_drop_is_aqm);
#else
        bdmf_session_print(session, "             | PD %03d           | 0x%08x %08x -- timestamp %u  total_plen %4u  number_of_packets %2u  pd_type %d  ecn %d\n",
                                current_print_pd, pd.word_32[0], pd.word_32[1], pd.timestamp, pd.packet_length, pd.number_of_packets, pd.pd_type, pd.ecn_or_drop_is_aqm);
#endif

        /* Read SQ_LOCAL_QUEUE_EMU_DBG_MEM_ADDRESS and print local_queue_num only for SQ runner */
        if (core_idx == (NUM_OF_PROCESSING_RUNNERS + SQRNR_IDX))
        {
            GSU_PD_QUEUE_ID_BB_MSG_STRUCT pd_queue_id;
            CORE_MREAD_32(RDD_SQ_LOCAL_QUEUE_EMU_DBG_MEM_ADDRESS_ARR, current_print_pd << 3, read_value, core_idx);
            pd_queue_id.word_32[0] = read_value;
            CORE_MREAD_32(RDD_SQ_LOCAL_QUEUE_EMU_DBG_MEM_ADDRESS_ARR, (current_print_pd << 3) + 4, read_value, core_idx);
            pd_queue_id.word_32[1] = read_value;

            bdmf_session_print(session, "             |                  |                     -- local_queue_num %u  queue_number %u  (service_q)\n",
                                pd_queue_id.local_queue_num, pd_queue_id.queue_number);
        }
        current_print_pd = (current_print_pd-1) & ((RDD_TX_GSU0_PD_EMU_DBG_MEM_SIZE / (sizeof(PROCESSING_QM_TX_DESCRIPTOR_STRUCT) / 4))-1);
    }
}

static uint32_t *tx_wakeup_counts_addr_array[5] = {RDD_TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM_ADDRESS_ARR, RDD_TX_GSU1_WAKEUP_COUNTS_EMU_DBG_MEM_ADDRESS_ARR,
                                                   RDD_TX_GSU2_WAKEUP_COUNTS_EMU_DBG_MEM_ADDRESS_ARR, RDD_TX_GSU3_WAKEUP_COUNTS_EMU_DBG_MEM_ADDRESS_ARR,
                                                   RDD_TX_GSU4_WAKEUP_COUNTS_EMU_DBG_MEM_ADDRESS_ARR};
static uint32_t *tx_total_pd_addr_array[5] = {RDD_TX_GSU0_TOTAL_PD_EMU_DBG_MEM_ADDRESS_ARR, RDD_TX_GSU1_TOTAL_PD_EMU_DBG_MEM_ADDRESS_ARR,
                                              RDD_TX_GSU2_TOTAL_PD_EMU_DBG_MEM_ADDRESS_ARR, RDD_TX_GSU3_TOTAL_PD_EMU_DBG_MEM_ADDRESS_ARR,
                                              RDD_TX_GSU4_TOTAL_PD_EMU_DBG_MEM_ADDRESS_ARR};
static uint32_t *tx_last_num_pd_addr_array[5] = {RDD_TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM_ADDRESS_ARR, RDD_TX_GSU1_LAST_NUM_PD_EMU_DBG_MEM_ADDRESS_ARR,
                                                 RDD_TX_GSU2_LAST_NUM_PD_EMU_DBG_MEM_ADDRESS_ARR, RDD_TX_GSU3_LAST_NUM_PD_EMU_DBG_MEM_ADDRESS_ARR,
                                                 RDD_TX_GSU4_LAST_NUM_PD_EMU_DBG_MEM_ADDRESS_ARR};
static uint32_t *tx_offset_addr_array[5] = {RDD_TX_GSU0_OFFSET_EMU_DBG_MEM_ADDRESS_ARR, RDD_TX_GSU1_OFFSET_EMU_DBG_MEM_ADDRESS_ARR,
                                            RDD_TX_GSU2_OFFSET_EMU_DBG_MEM_ADDRESS_ARR, RDD_TX_GSU3_OFFSET_EMU_DBG_MEM_ADDRESS_ARR,
                                            RDD_TX_GSU4_OFFSET_EMU_DBG_MEM_ADDRESS_ARR};
static uint32_t *tx_pd_addr_array[5] = {RDD_TX_GSU0_PD_EMU_DBG_MEM_ADDRESS_ARR, RDD_TX_GSU1_PD_EMU_DBG_MEM_ADDRESS_ARR,
                                        RDD_TX_GSU2_PD_EMU_DBG_MEM_ADDRESS_ARR, RDD_TX_GSU3_PD_EMU_DBG_MEM_ADDRESS_ARR,
                                        RDD_TX_GSU4_PD_EMU_DBG_MEM_ADDRESS_ARR};

static uint32_t update_fifo_counts[4] = {0, 0, 0, 0};
static uint32_t previous_tx_total_pds[20] =  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

static int rdd_fetch_tm_logs(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t tm_rnr_idx, read_value, relative_gsu_idx, should_fetch, num_print_pds, pd_offset;
    uint32_t total_pds[5];

    for (tm_rnr_idx = 0; tm_rnr_idx < NUM_OF_TM_RUNNERS; tm_rnr_idx++)
    {
        uint16_t core_idx = NUM_OF_PROCESSING_RUNNERS + tm_rnr_idx;
        uint32_t num_gsu = NUM_GSU_AT_TM_RNR_IDX(tm_rnr_idx);

        /* Don't fetch if there were no new UpdateFifos or PDs compared to last time.*/
        CORE_MREAD_32(RDD_UPDATE_FIFO_COUNT_EMU_DBG_MEM_ADDRESS_ARR, 0, read_value, core_idx);
        should_fetch = (update_fifo_counts[tm_rnr_idx] != read_value);
        update_fifo_counts[tm_rnr_idx] = read_value;
        for (relative_gsu_idx = 0; relative_gsu_idx < num_gsu; relative_gsu_idx++)
        {
            CORE_MREAD_32(tx_total_pd_addr_array[relative_gsu_idx], 0, read_value, core_idx);
            should_fetch |= previous_tx_total_pds[5*tm_rnr_idx + relative_gsu_idx] != read_value;
            total_pds[relative_gsu_idx] = read_value;
        }

        if (should_fetch)
        {
            bdmf_session_print(session, "TM Runner %d: Fetching for %d GSUs\n", tm_rnr_idx, num_gsu);

            /* UpdateFifo */
            bdmf_session_print(session, "  ---------- | ---------------- | ---------------\n");
            bdmf_session_print(session, "  UpdateFifo | Count            | %u\n", update_fifo_counts[tm_rnr_idx]);

            /* UpdateRL */
            bdmf_session_print(session, "  ---------- | ---------------- | ---------------\n");
            CORE_MREAD_32(RDD_UPDATE_RL_COUNT_EMU_DBG_MEM_ADDRESS_ARR, 0, read_value, core_idx);
            bdmf_session_print(session, "  UpdateRL   | Count            | %u\n", read_value);

            for (relative_gsu_idx = 0; relative_gsu_idx < num_gsu; relative_gsu_idx++)
            {
                bdmf_session_print(session, "  ---------- | ---------------- | ---------------\n");

                CORE_MREAD_32(tx_wakeup_counts_addr_array[relative_gsu_idx], 0, read_value, core_idx);
                bdmf_session_print(session, "  Tx GSU%01d    | Wake-up Count    | %u\n", relative_gsu_idx, read_value);
                bdmf_session_print(session, "             | Total num PD     | %u\n", total_pds[relative_gsu_idx]);

                /* Print total num PD per TCONT for WAN GSUs */
                if (RDD_TX_WAN_TOTAL_PD_EMU_DBG_MEM_ADDRESS_ARR[core_idx] != INVALID_TABLE_ADDRESS)
                {
                    uint32_t tx_wan_counter_idx;
                    for (tx_wan_counter_idx = 0; tx_wan_counter_idx < RDD_TX_WAN_TOTAL_PD_EMU_DBG_MEM_SIZE; tx_wan_counter_idx++)
                    {
                        CORE_MREAD_32(RDD_TX_WAN_TOTAL_PD_EMU_DBG_MEM_ADDRESS_ARR, tx_wan_counter_idx << 2, read_value, core_idx);
                        if (read_value != 0)
                        {
                            bdmf_session_print(session, "             |   TCONT %02d       | %u\n", tx_wan_counter_idx, read_value);
                        }
                    }
                }

                CORE_MREAD_32(tx_last_num_pd_addr_array[relative_gsu_idx], 0, read_value, core_idx);
                bdmf_session_print(session, "             | Last num PD      | %u\n", read_value);
                CORE_MREAD_32(tx_offset_addr_array[relative_gsu_idx], 0, pd_offset, core_idx);
                bdmf_session_print(session, "             | PD offset        | %u\n", pd_offset);

                num_print_pds = (total_pds[relative_gsu_idx]-previous_tx_total_pds[5*tm_rnr_idx + relative_gsu_idx]);
                print_pd(session, tx_pd_addr_array[relative_gsu_idx], core_idx, pd_offset, num_print_pds);

                /* Update current total PD count */
                previous_tx_total_pds[5*tm_rnr_idx + relative_gsu_idx] = total_pds[relative_gsu_idx];
            }
            bdmf_session_print(session, "  ---------- | ---------------- | ---------------\n\n");
        }
        else
            bdmf_session_print(session, "TM Runner %d: Skipped because UpdateFifo/Tx counters are still unchanged\n", tm_rnr_idx);
    }

    return 0;
}

static int rdd_flush_tm_queue(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint32_t tmgroup_id = parm[0].value.unumber;
    uint32_t relative_queue_id = parm[1].value.unumber;
    uint32_t set_aqm_drop_all = parm[2].value.unumber;
    uint32_t delay_exec_usec = parm[3].value.unumber;

    tm_hw_info *hw_info = tm_tree_get_hw_info_by_vport_id(tmgroup_id);

    if (hw_info == NULL)
    {
        bdmf_session_print(session, "Invalid tmgroup_id %u: no GSU tree instantiated for this id\n", tmgroup_id);
        return BDMF_ERR_PARM;
    }

    uint32_t gsu_idx = hw_info->gsu_idx;

    uint32_t tm_rnr_idx = TM_RNR_IDX_FROM_GSU_IDX(gsu_idx);
    uint32_t local_gsu_idx = TM_RNR_RELATIVE_IDX_FROM_GSU_IDX(gsu_idx);

    bdmf_session_print(session, "Posting a driver service request to TM Runner %d: Flush GSU %d Queue %d\n", tm_rnr_idx, local_gsu_idx, relative_queue_id);

    DRIVER_SERVICE_REQUEST_STRUCT request_info;
    request_info.dword_64[0] = 0;
    request_info.driver_service_flush.cmd = DRIVER_SERVICE_TYPE_FLUSH;
    request_info.driver_service_flush.gsu_idx = local_gsu_idx;
    request_info.driver_service_flush.relative_q_num = relative_queue_id;
    request_info.driver_service_flush.delay_execution_usec = delay_exec_usec;

    rc = rdd_write_driver_service_request(tm_rnr_idx, request_info, NULL);
    if (rc != BDMF_ERR_OK)
    {
        bdmf_session_print(session, "Failed to write driver service request, error: %d\n", rc);
        return rc;
    }

    if (set_aqm_drop_all)
    {
        drv_qm_set_aqm_enable(hw_info->queue_qm_base_address[0] + relative_queue_id, 1);
        RDD_AQM_QUEUE_DESCRIPTOR_AQM_TYPE_WRITE_CORE(AQM_TYPE_DROP_ALL, RDD_AQM_QUEUE_TABLE_ADDRESS_ARR, relative_queue_id, NUM_OF_PROCESSING_RUNNERS+tm_rnr_idx);
    }

    return rc;
}

static int rdd_configure_egress_mirror(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t tmgroup_id = parm[0].value.unumber;
    uint8_t tcont_idx = parm[1].value.number;
    uint8_t mirport_idx = parm[2].value.number;
    uint8_t mirror_mode = parm[3].value.number;
    uint16_t queue_idx = parm[4].value.number;
    uint8_t dst_is_cpu = parm[5].value.number;
    uint16_t truncate_size = parm[6].value.number;
    return rdd_tx_mirroring_cfg(tmgroup_id, tcont_idx, mirport_idx, mirror_mode, queue_idx, dst_is_cpu, truncate_size);
}

static int rdd_tm_debug_get_emu_time(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
#ifdef RDP_SIM
    uint64_t time_ns = 0;
    if (sim_platform_shmem_created())
    {
        if (sim_platform_using_emu())
        {
            sim_platform_get_time_event(&time_ns);
            bdmf_session_print(session, "EMU time %10ld ns\n", time_ns);
        }
    }
#endif
    return 0;
}

#ifdef RDP_SIM
static int rdd_tm_debug_wait_abs_emu_time_action(uint64_t end_wait, uint64_t *time_ns)
{
    int time_passed = 0;
    while (time_passed == 0)
    {
        sim_platform_get_time_event(time_ns);
        if (*time_ns > end_wait)
          time_passed = 1;
        else
          bcmos_usleep(20000);
    }
    return 0;
}
#endif

static int rdd_tm_debug_wait_rel_emu_time(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
#ifdef RDP_SIM
    uint32_t wait_duration = parm[0].value.unumber;
    uint64_t time_ns, end_wait;
    if (sim_platform_using_emu())
    {
        sim_platform_get_time_event(&time_ns);
        end_wait = time_ns + wait_duration;
        rdd_tm_debug_wait_abs_emu_time_action(end_wait, &time_ns);
    }
#endif
    return 0;
}

static int rdd_tm_debug_start_emu_traffic(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
#ifdef RDP_SIM
    if (sim_platform_using_emu())
        sim_platform_start_emu_traffic();
#endif
    return 0;
}

static uint32_t *mirrnr_schrnr_ptr_update_addr_array[CRDP_TM_DEFS_NUM_MIRROR_UPDATE_TASKS] = {MIRRNR_SCHRNR_PTR_UPDATE_ADDR_ARR_LIST};

static uint32_t *update_mirror_desc_addr_array[CRDP_TM_DEFS_NUM_MIRROR_UPDATE_TASKS] = {MIRRNR_UPDATE_MIRROR_DESC_ADDR_ARR_LIST};

static int rdd_print_mirroring_counters_for_runner(bdmf_session_handle session, uint32_t core_idx, uint32_t is_us)
{
    uint32_t *mirport_info_array =  (is_us) ? RDD_US_TM_TRANSMIT_MIRROR_PORT_INFO_ADDRESS_ARR : RDD_DS_TM_TRANSMIT_MIRROR_PORT_INFO_ADDRESS_ARR;
    uint32_t *schrnr_ptr_update_array =  (is_us) ? RDD_US_TM_SCHRNR_PTR_UPDATE_ADDRESS_ARR : RDD_DS_TM_SCHRNR_PTR_UPDATE_ADDRESS_ARR;
    uint32_t *mirrnr_ptr_update_array =  (is_us) ? RDD_US_TM_MIRRNR_PTR_UPDATE_64_ADDRESS_ARR : RDD_DS_TM_MIRRNR_PTR_UPDATE_64_ADDRESS_ARR;
    uint32_t max_port_offset = (is_us) ? RDD_US_TM_TRANSMIT_MIRROR_PORT_INFO_SIZE : RDD_DS_TM_TRANSMIT_MIRROR_PORT_INFO_SIZE;
    uint32_t mirror_port_info_offset;

    bdmf_session_print(session, "TM Runner %s: Mirroring Counters\n", is_us ? "US (WAN)" : "DS (LAN)");
    bdmf_session_print(session, "  --------- | -----------------\n");


    /* Print mirroring counters for each GSU/TCONT */
    for (mirror_port_info_offset = 0; mirror_port_info_offset < max_port_offset; mirror_port_info_offset++)
    {
        uint8_t mirror_mode = MIRROR_MODE_DISABLED;
        uint16_t schrnr_wr_ptr = 0, schrnr_skipped_pd_cnt = 0;

        /* Read mirror mode from port info */
        RDD_TRANSMIT_MIRROR_PORT_INFO_MIRROR_MODE_READ_CORE(mirror_mode, mirport_info_array, mirror_port_info_offset, core_idx);

        bdmf_session_print(session, "  %s%02d   | mirror_mode=%d  (%s)\n", is_us ? "TCONT" : "  GSU",
            mirror_port_info_offset, mirror_mode, (mirror_mode == MIRROR_MODE_ALL) ? "all" :
            (mirror_mode == MIRROR_MODE_SELECTIVE) ? "selective" : "disabled");

        /* Read SCHRNR counters */
        RDD_SCHRNR_PTR_UPDATE_64_SCHRNR_PTR_UPDATE_WR_PTR_READ_CORE(schrnr_wr_ptr, schrnr_ptr_update_array, mirror_port_info_offset, core_idx);
        RDD_SCHRNR_PTR_UPDATE_64_SCHRNR_PTR_UPDATE_SKIPPED_PD_CNT_READ_CORE(schrnr_skipped_pd_cnt, schrnr_ptr_update_array, mirror_port_info_offset, core_idx);

        /* Read SCHRNR rd_ptr from MIRRNR_PTR_UPDATE */
        uint16_t schrnr_rd_ptr = 0;
        RDD_MIRRNR_PTR_UPDATE_64_MIRRNR_PTR_UPDATE_RD_PTR_READ_CORE(schrnr_rd_ptr, mirrnr_ptr_update_array, mirror_port_info_offset, core_idx);

        /* Print mirroring counters if:
         *      - mirror mode is not disabled
         *      - SCHRNR counters are not zero (mirroring might have been configured previously but disabled by now through e.g. port_destroy_ex) */
        if (mirror_mode != MIRROR_MODE_DISABLED || schrnr_wr_ptr != 0 || schrnr_rd_ptr != 0 || schrnr_skipped_pd_cnt != 0)
        {
            uint8_t mirport_idx = 0;
            uint32_t update_mirror_idx;
            uint32_t update_mirror_port_offset;

            /* Read mirport_idx directly from transmit mirror port info */
            RDD_TRANSMIT_MIRROR_PORT_INFO_MIRPORT_IDX_READ_CORE(mirport_idx, mirport_info_array, mirror_port_info_offset, core_idx);
            update_mirror_idx = mirport_idx / CRDP_TM_DEFS_MAX_MIRROR_PORTS_PER_UPDATE_TASK;
            update_mirror_port_offset = mirport_idx % CRDP_TM_DEFS_MAX_MIRROR_PORTS_PER_UPDATE_TASK;
            bdmf_session_print(session, "            | mirport=%d  update_mirror_idx=%d  update_mirror_port_offset=%d\n",
                mirport_idx, update_mirror_idx, update_mirror_port_offset);

            bdmf_session_print(session, "            | wr_ptr=%u  skipped_pd_cnt=%u  (schrnr)            -  rd_ptr=%u  (synced to schrnr)\n",
                schrnr_wr_ptr, schrnr_skipped_pd_cnt, schrnr_rd_ptr);

            if (mirport_idx < CRDP_TM_DEFS_NUM_MIRROR_PORTS)
            {
                uint16_t mirrnr_wr_ptr, mirrnr_skipped_pd_cnt;
                uint16_t desc_previous_schrnr_wr_ptr, desc_previous_origbbhtx_wr_ptr, desc_previous_schrnr_skipped_pd_cnt;
                uint16_t desc_ongoing_written_pds, desc_ongoing_skipped_pds;
                uint8_t mirror_queue_idx, dst_is_cpu;
                uint16_t truncate_size;
                uint32_t common_rd_ptr = 0;
                uint32_t disp_credit, used_credit;

                RDD_SCHRNR_PTR_UPDATE_64_SCHRNR_PTR_UPDATE_WR_PTR_READ_CORE(mirrnr_wr_ptr,
                    mirrnr_schrnr_ptr_update_addr_array[update_mirror_idx], update_mirror_port_offset, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
                RDD_SCHRNR_PTR_UPDATE_64_SCHRNR_PTR_UPDATE_SKIPPED_PD_CNT_READ_CORE(mirrnr_skipped_pd_cnt,
                    mirrnr_schrnr_ptr_update_addr_array[update_mirror_idx], update_mirror_port_offset, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);

                /* Read rd_ptr from COMMON_MIRROR_DESCRIPTOR (shared between schrnr and mirrnr) */
                RDD_COMMON_MIRROR_DESCRIPTOR_RD_PTR_ARR_READ_CORE(common_rd_ptr, RDD_COMMON_MIRROR_DESCRIPTOR_ADDRESS_ARR, 0, mirport_idx, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);

                bdmf_session_print(session, "            | wr_ptr=%u  skipped_pd_cnt=%u  (synced to mirrnr)  -  rd_ptr=%u  (mirrnr)\n",
                    mirrnr_wr_ptr, mirrnr_skipped_pd_cnt, common_rd_ptr);

                RDD_UPDATE_MIRROR_DESCRIPTOR_UPDATE_MIRROR_COUNTERS_PREVIOUS_SCHRNR_WR_PTR_READ_CORE(desc_previous_schrnr_wr_ptr,
                    update_mirror_desc_addr_array[update_mirror_idx], update_mirror_port_offset, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
                RDD_UPDATE_MIRROR_DESCRIPTOR_UPDATE_MIRROR_COUNTERS_PREVIOUS_ORIGBBHTX_WR_PTR_READ_CORE(desc_previous_origbbhtx_wr_ptr,
                    update_mirror_desc_addr_array[update_mirror_idx], update_mirror_port_offset, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
                RDD_UPDATE_MIRROR_DESCRIPTOR_UPDATE_MIRROR_COUNTERS_PREVIOUS_SCHRNR_SKIPPED_PD_CNT_READ_CORE(desc_previous_schrnr_skipped_pd_cnt,
                    update_mirror_desc_addr_array[update_mirror_idx], update_mirror_port_offset, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
                RDD_UPDATE_MIRROR_DESCRIPTOR_UPDATE_MIRROR_COUNTERS_ONGOING_WRITTEN_PDS_READ_CORE(desc_ongoing_written_pds,
                    update_mirror_desc_addr_array[update_mirror_idx], update_mirror_port_offset, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
                RDD_UPDATE_MIRROR_DESCRIPTOR_UPDATE_MIRROR_COUNTERS_ONGOING_SKIPPED_PDS_READ_CORE(desc_ongoing_skipped_pds,
                    update_mirror_desc_addr_array[update_mirror_idx], update_mirror_port_offset, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);

                bdmf_session_print(session, "            | previous_schrnr_wr_ptr=%u  previous_schrnr_skipped_pd_cnt=%u  previous_origbbhtx_wr_ptr=%u  (update_mirror)\n",
                    desc_previous_schrnr_wr_ptr, desc_previous_schrnr_skipped_pd_cnt, desc_previous_origbbhtx_wr_ptr);
                bdmf_session_print(session, "            | ongoing_written_pds=%u  ongoing_skipped_pds=%u  (update_mirror)\n",
                    desc_ongoing_written_pds, desc_ongoing_skipped_pds);

                RDD_TRANSMIT_MIRROR_DESCRIPTOR_MIRROR_QUEUE_IDX_READ_CORE(mirror_queue_idx,
                    RDD_TRANSMIT_MIRROR_DESCRIPTOR_ADDRESS_ARR, mirport_idx, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
                RDD_TRANSMIT_MIRROR_DESCRIPTOR_DST_IS_CPU_READ_CORE(dst_is_cpu,
                    RDD_TRANSMIT_MIRROR_DESCRIPTOR_ADDRESS_ARR, mirport_idx, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
                RDD_TRANSMIT_MIRROR_DESCRIPTOR_TRUNCATE_SIZE_READ_CORE(truncate_size,
                    RDD_TRANSMIT_MIRROR_DESCRIPTOR_ADDRESS_ARR, mirport_idx, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
                RDD_BYTES_4_BITS_READ_CORE(disp_credit, RDD_TX_MIRROR_DISPATCHER_CREDIT_TABLE_ADDRESS_ARR, 1, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
                RDD_BYTES_4_BITS_READ_CORE(used_credit, RDD_TX_MIRROR_DISPATCHER_CREDIT_TABLE_ADDRESS_ARR, 2, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
                used_credit = (used_credit >> 16) & 0xFFFF;  /* Upper 16 bits */
                bdmf_session_print(session, "            | mirror_queue_idx=%u  disp_credit=%u  used_credit=%u  dst_is_cpu=%u  truncate_size=%u  (transmit_mirror)\n",
                                    mirror_queue_idx, disp_credit, used_credit, dst_is_cpu, truncate_size);
            }
        }
    }

    bdmf_session_print(session, "  --------- | -----------------\n");

    return BDMF_ERR_OK;
}

static int rdd_print_mirroring_counters(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    rdd_print_mirroring_counters_for_runner(session, get_runner_idx(ds_tm_runner_image), 0);
    rdd_print_mirroring_counters_for_runner(session, get_runner_idx(us_tm_runner_image), 1);
    return BDMF_ERR_OK;
}

static int rdd_print_sq_counters(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint16_t egress_q_value;
    uint32_t service_q_idx;

    bdmf_session_print(session, "Service Queue to Egress Queue Mapping\n");
    bdmf_session_print(session, "  --------- | -----------------\n");
    bdmf_session_print(session, "  Service Q | Egress Q\n");
    bdmf_session_print(session, "  --------- | -----------------\n");

    for (service_q_idx = 0; service_q_idx < QM_QUEUE_SERVICE_Q_DEFAULT_QUANTITY; service_q_idx++)
    {
        RDD_TRANSMIT_SQ_TASK_DESCRIPTOR_SERVICE_Q_TO_EGRESS_Q_READ_CORE(egress_q_value,
                                            RDD_GSU0_TRANSMIT_SQ_TASK_DESCRIPTOR_ADDRESS_ARR, 0,
                                            service_q_idx, NUM_OF_PROCESSING_RUNNERS+SQRNR_IDX);

        if (egress_q_value != CRDP_TM_DEFS_NO_EGRESS_QUEUE_CONFIGURED)
        {
            bdmf_session_print(session, "        %3u | %3u\n", service_q_idx, egress_q_value);
        }
    }

    bdmf_session_print(session, "  --------- | -----------------\n");

    uint32_t disp_credit, used_credit;
    RDD_BYTES_4_BITS_READ_CORE(disp_credit, RDD_SQ_TM_DISPATCHER_CREDIT_TABLE_ADDRESS_ARR, 1, NUM_OF_PROCESSING_RUNNERS + SQRNR_IDX);
    RDD_BYTES_4_BITS_READ_CORE(used_credit, RDD_SQ_TM_DISPATCHER_CREDIT_TABLE_ADDRESS_ARR, 2, NUM_OF_PROCESSING_RUNNERS + SQRNR_IDX);
    used_credit = (used_credit >> 16) & 0xFFFF;  /* Upper 16 bits */
    bdmf_session_print(session, "Service Queue Dispatcher Credit: disp_credit=%u  used_credit=%u\n",
                     disp_credit, used_credit);

    return BDMF_ERR_OK;
}



#if (defined(EPON) || defined(CONFIG_GPON_UFC))   /* DBR / ghost reporting is PON only */
#define RDD_REPORTING_VEC_HALVES (RDD_QUEUE_TO_REPORT_BIT_VECTOR_SIZE * 2)
#define RDD_REPORTING_DELTA_MSEC 100

/* Reproduce is_active_queue_to_report()'s indexing. The status vector comes from
 * the QM as 32-bit vectors, so the firmware reads it at index^1 to pick the other
 * 16-bit half; the report vector is read at the plain index. */
static uint32_t rdd_reporting_vec_bit(const uint16_t *halves, uint32_t queue, uint32_t swap)
{
    uint32_t index = queue / 16;

    if (swap)
        index ^= 1;

    if (index >= RDD_REPORTING_VEC_HALVES)
        return 0;

    return (halves[index] >> (queue & 0xf)) & 1;
}

static int rdd_print_reporting_counters(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t core_id = get_runner_idx(reporting_runner_image);
    uint32_t counter_base = RDD_REPORTING_COUNTER_TABLE_ADDRESS_ARR[core_id];
    uint16_t status_half[RDD_REPORTING_VEC_HALVES];
    uint16_t report_half[RDD_REPORTING_VEC_HALVES];
    static uint32_t reported_bytes_before[RDD_REPORTING_QUEUE_DESCRIPTOR_TABLE_SIZE];
    static uint32_t tcont_pd_before[RDD_TX_WAN_TOTAL_PD_EMU_DBG_MEM_SIZE];
    static uint32_t bbmsg_cnt_before[RDD_BBMSG_COUNT_PER_CHAN_EMU_DBG_MEM_SIZE];
    uint32_t tcont_pd_valid = (RDD_TX_WAN_TOTAL_PD_EMU_DBG_MEM_ADDRESS_ARR[core_id] != INVALID_TABLE_ADDRESS);
    uint16_t timer_interval = 0;
    uint8_t mac_type = 0, disable = 0, last_queue = 0;
    int us_start = drv_qm_get_us_start();
    int us_end = drv_qm_get_us_end();
    uint32_t i, q, q_last, n_mapped = 0, n_active = 0;

    /* ---------------- GHOST_REPORTING_GLOBAL_CFG ---------------- */
    RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY_MAC_TYPE_READ_CORE(mac_type,
        RDD_GHOST_REPORTING_GLOBAL_CFG_ADDRESS_ARR, 0, core_id);
    RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY_DISABLE_READ_CORE(disable,
        RDD_GHOST_REPORTING_GLOBAL_CFG_ADDRESS_ARR, 0, core_id);
    RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY_LAST_QUEUE_READ_CORE(last_queue,
        RDD_GHOST_REPORTING_GLOBAL_CFG_ADDRESS_ARR, 0, core_id);
    RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY_TIMER_INTERVAL_READ_CORE(timer_interval,
        RDD_GHOST_REPORTING_GLOBAL_CFG_ADDRESS_ARR, 0, core_id);

    bdmf_session_print(session, "Reporting configuration on core %u\n", core_id);
    bdmf_session_print(session, "  --------- | -----------------\n");
    bdmf_session_print(session, "   mac_type | %u\n", mac_type);
    bdmf_session_print(session, "    disable | %u\n", disable);
    bdmf_session_print(session, " last_queue | %u\n", last_queue);
    bdmf_session_print(session, " timer_intv | %u\n", timer_interval);
    bdmf_session_print(session, "  us_queues | start=%d  end=%d\n", us_start, us_end);
    bdmf_session_print(session, "  --------- | -----------------\n");
    bdmf_session_print(session, "      t1-t0 | %u ms\n", RDD_REPORTING_DELTA_MSEC);

    /* Collect loop bound, clamped to the reporting tables. */
    q_last = (us_end < 0) ? 0 : (uint32_t)us_end;
    if (q_last >= RDD_REPORTING_QUEUE_DESCRIPTOR_TABLE_SIZE)
        q_last = RDD_REPORTING_QUEUE_DESCRIPTOR_TABLE_SIZE - 1;

    /* ---------------- take the "before" snapshot, then wait ----------------
     * reported_bytes is a running total that is never reset, and the TX WAN PD
     * counters are free-running, so the deltas over the window show whether the
     * reporting task collected anything and whether traffic was actually sent. */
    for (q = 0; q <= q_last; q++)
    {
        RDD_REPORTING_QUEUE_DESCRIPTOR_REPORTED_BYTES_READ_CORE(reported_bytes_before[q],
            RDD_REPORTING_QUEUE_DESCRIPTOR_TABLE_ADDRESS_ARR, q, core_id);
    }

    if (tcont_pd_valid)
    {
        for (i = 0; i < RDD_TX_WAN_TOTAL_PD_EMU_DBG_MEM_SIZE; i++)
            CORE_MREAD_32(RDD_TX_WAN_TOTAL_PD_EMU_DBG_MEM_ADDRESS_ARR, i << 2, tcont_pd_before[i], core_id);
    }

    for (i = 0; i < RDD_BBMSG_COUNT_PER_CHAN_EMU_DBG_MEM_SIZE; i++)
        CORE_MREAD_32(RDD_BBMSG_COUNT_PER_CHAN_EMU_DBG_MEM_ADDRESS_ARR, i << 2, bbmsg_cnt_before[i], core_id);

    bdmf_msleep(RDD_REPORTING_DELTA_MSEC);

    /* Read the two bit vectors here (after the wait); is_active below reads them via
     * rdd_reporting_vec_bit(), which applies the same ^1 half-word swap is_active_queue_to_report()
     * uses on the QM-sourced status vector. */
    for (i = 0; i < RDD_REPORTING_VEC_HALVES; i++)
    {
        RDD_BYTES_2_BITS_READ_CORE(report_half[i], RDD_QUEUE_TO_REPORT_BIT_VECTOR_ADDRESS_ARR, i, core_id);
        RDD_BYTES_2_BITS_READ_CORE(status_half[i], RDD_GHOST_REPORTING_QUEUE_STATUS_BIT_VECTOR_TABLE_ADDRESS_ARR, i, core_id);
    }

    /* ---------------- per-queue detail ---------------- */
    bdmf_session_print(session, "\nReported bytes per queue\n");
    bdmf_session_print(session, "  queue | report_bit | status_bit | is_active | reported_bytes t0 | reported_bytes t1 | cntr_ptr\n");
    bdmf_session_print(session, "  ----- | ---------- | ---------- | --------- | ----------------- | ----------------- | --------\n");
    for (q = 0; q <= q_last; q++)
    {
        uint32_t report_bit = rdd_reporting_vec_bit(report_half, q, 0);
        uint32_t status_swapped = rdd_reporting_vec_bit(status_half, q, 1);
        uint32_t reported_bytes = 0;
        uint16_t counter_ptr = 0;
        int chan;

        RDD_REPORTING_QUEUE_DESCRIPTOR_REPORTED_BYTES_READ_CORE(reported_bytes,
            RDD_REPORTING_QUEUE_DESCRIPTOR_TABLE_ADDRESS_ARR, q, core_id);
        RDD_REPORTING_QUEUE_COUNTER_COUNTER_PTR_READ_CORE(counter_ptr,
            RDD_REPORTING_QUEUE_COUNTER_TABLE_ADDRESS_ARR, q, core_id);

        if (report_bit)
            n_mapped++;
        if (report_bit && status_swapped)
            n_active++;

        if (!report_bit && !status_swapped && !reported_bytes && !counter_ptr)
            continue;

        /* counter_ptr is the absolute SRAM address of this queue's channel counter;
         * turn it back into a channel index. -1 means unmapped or out of range. */
        if (counter_ptr >= counter_base &&
            ((counter_ptr - counter_base) / sizeof(uint32_t)) < RDD_REPORTING_COUNTER_TABLE_SIZE)
            chan = (int)((counter_ptr - counter_base) / sizeof(uint32_t));
        else
            chan = -1;

        bdmf_session_print(session, "  %5u | %10u | %10u | %9u | %17u | %17u | 0x%04x (chan=%d)\n",
            q, report_bit, status_swapped,
            (report_bit && status_swapped) ? 1 : 0,
            reported_bytes_before[q], reported_bytes, counter_ptr, chan);
    }
    bdmf_session_print(session, "        | mapped=%u  is_active=%u\n", n_mapped, n_active);

    /* ---------------- TX WAN PDs per TCONT (was traffic actually sent?) ---------------- */
    if (tcont_pd_valid)
    {
        bdmf_session_print(session, "\nTx Task WAN PDs per TCONT\n");
        bdmf_session_print(session, "  tcont | total_pd t0 | total_pd t1\n");
        bdmf_session_print(session, "  ----- | ----------- | -----------\n");
        for (i = 0; i < RDD_TX_WAN_TOTAL_PD_EMU_DBG_MEM_SIZE; i++)
        {
            uint32_t total_pd = 0;

            CORE_MREAD_32(RDD_TX_WAN_TOTAL_PD_EMU_DBG_MEM_ADDRESS_ARR, i << 2, total_pd, core_id);

            if (!total_pd && !tcont_pd_before[i])
                continue;

            bdmf_session_print(session, "  %5u | %11u | %11u\n", i, tcont_pd_before[i], total_pd);
        }
    }

    /* ---------------- per-channel counters ---------------- */
    bdmf_session_print(session, "\nNumber of BBMSGs per channel (DBR: grouping 4 channels in 1 BBMSG - Ghost: 1 channel per BBMSG\n");
    bdmf_session_print(session, " channel | bbmsg_cnt t0 | bbmsg_cnt t1\n");
    bdmf_session_print(session, " ------- | ------------ | ------------\n");
    for (i = 0; i < RDD_BBMSG_COUNT_PER_CHAN_EMU_DBG_MEM_SIZE; i++)
    {
        uint32_t bbmsg_cnt = 0;

        CORE_MREAD_32(RDD_BBMSG_COUNT_PER_CHAN_EMU_DBG_MEM_ADDRESS_ARR, i << 2, bbmsg_cnt, core_id);

        if (!bbmsg_cnt && !bbmsg_cnt_before[i])
            continue;

        bdmf_session_print(session, " %7u | %12u | %12u\n", i, bbmsg_cnt_before[i], bbmsg_cnt);
    }

    return BDMF_ERR_OK;
}
#endif


/* ---------------------------------------------------------------------------------------------------
 * AQM (PI2/L4S) shell commands - Aligned with XRDP version in rdd_pi2_shell.c
 * --------------------------------------------------------------------------------------------------- */

static struct bdmfmon_enum_val pi2_rtt_max_enum_table[] = {
    {"30ms",  RDD_PI2_RTT_MAX_30MS},
    {"50ms",  RDD_PI2_RTT_MAX_50MS},
    {"100ms", RDD_PI2_RTT_MAX_100MS},
    {NULL, 0},
};

static struct bdmfmon_enum_val pi2_target_delay_enum_table[] = {
    {"5ms",  RDD_PI2_TARGET_DELAY_5MS},
    {"10ms", RDD_PI2_TARGET_DELAY_10MS},
    {"15ms", RDD_PI2_TARGET_DELAY_15MS},
    {"20ms", RDD_PI2_TARGET_DELAY_20MS},
    {NULL, 0},
};

static int rdd_pi2_cfg(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmfmon_cmd_parm_t *bdmf_parm;
    rdd_pi2_rtt_max_t rtt_max;
    rdd_pi2_target_delay_t target_delay;

    /* Always read the whole configuration: if only some parameters are given, the rest have to
     * keep the value rdd_init_rnr_tm() or a previous pi2cfg left behind */
    rdd_get_pi2_cfg(&rtt_max, &target_delay);

    if (n_parms == 0)
    {
        /* GET-configuration request */
        bdmf_session_print(session,
            "Maximum RTT  : %s\n"
            "Target delay : %s\n",
            bdmfmon_enum_stringval(pi2_rtt_max_enum_table, rtt_max),
            bdmfmon_enum_stringval(pi2_target_delay_enum_table, target_delay));

        return BDMF_ERR_OK;
    }

    /* SET-configuration request */
    bdmf_parm = bdmfmon_find_named_parm(session, "rtt_max");
    if (bdmf_parm)
        rtt_max = bdmf_parm->value.number;

    bdmf_parm = bdmfmon_find_named_parm(session, "target_delay");
    if (bdmf_parm)
        target_delay = bdmf_parm->value.number;

    rdd_set_pi2_cfg(rtt_max, target_delay);

    return BDMF_ERR_OK;
}

/* Calculate the percentile of a given histogram.
 * percentile = 0..100
 * The value is returned x10 in order to print a fractional number.
 */
static uint32_t calc_percentile_x10(uint32_t histogram[], uint32_t histogram_size, uint8_t percentile)
{
    uint64_t total, subtotal, target;
    int i;

    total = 0;
    for (i = 0; i < histogram_size; i++)
        total += histogram[i];

    /* multiply with percentile with ceiling */
    target = (percentile * total + (100 - 1)) / 100;

    if (target == 0)
        return 0;

    subtotal = 0;
    for (i = 0; i < histogram_size; i++)
    {
        /* If there are more samples than required then assume that the samples are evenly spaced in the bin, to avoid taking the entire bin */
        if ((subtotal + histogram[i]) >= target)
            return (10 * (i + 1)) - (((subtotal + histogram[i] - target) * 10) / histogram[i]);

        subtotal += histogram[i];
    }

    return 10 * histogram_size;
}

static void print_histogram(bdmf_session_handle session, uint32_t histogram[], uint32_t histogram_size)
{
    uint32_t i;

    for (i = 0; i < histogram_size; i++)
    {
        bdmf_session_print(session, " %d", histogram[i]);
    }
    bdmf_session_print(session, "\n");
}

static uint32_t *aqm_stats_table_addr_array[5] = {RDD_GSU0_AQM_STATS_TABLE_ADDRESS_ARR, RDD_GSU1_AQM_STATS_TABLE_ADDRESS_ARR,
                                                  RDD_GSU2_AQM_STATS_TABLE_ADDRESS_ARR, RDD_GSU3_AQM_STATS_TABLE_ADDRESS_ARR,
                                                  RDD_GSU4_AQM_STATS_TABLE_ADDRESS_ARR};

static int rdd_aqm_stats(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms,
    const char *cmd_name)
{
    uint32_t tmgroup_id = parm[0].value.unumber;
    long num_seconds = (n_parms > 1) ? parm[1].value.number : -1;
    uint32_t local_gsu_idx;
    uint32_t core_idx;
    tm_hw_info *hw_info;
    uint32_t *stats_addr_arr;
    int print_lq = 0, print_cq = 0;
    uint32_t hist_value = 0;
    uint32_t pi2_packets_total = 0, pi2_max_latency = 0, pi2_cumulative_latency = 0, pi2_packets_dropped = 0;
    uint32_t pi2_histogram[CRDP_TM_DEFS_CQ_HISTOGRAM_SIZE] = {};
    uint32_t laqm_packets_total = 0, laqm_packets_remarked = 0, laqm_packets_remarked_by_cq = 0;
    uint32_t laqm_packets_dropped = 0, laqm_cumulative_latency = 0, laqm_max_latency = 0;
    uint32_t laqm_histogram[CRDP_TM_DEFS_LQ_HISTOGRAM_SIZE] = {};
    uint32_t max_latency_us, avg_latency_us, pi2_p5_us, pi2_p95_us, laqm_p5_us, laqm_p95_us;
    uint32_t avg_latency_ticks_x10, forwarded_packets;
    int i;

    if (!strcmp(cmd_name, "pi2stats"))
        print_cq = 1;
    else if (!strcmp(cmd_name, "l4sstats"))
    {
        print_cq = 1;
        print_lq = 1;
    }
    else if (!strcmp(cmd_name, "lqstats"))
        print_lq = 1;

    hw_info = tm_tree_get_hw_info_by_vport_id(tmgroup_id);
    if (!hw_info)
    {
        bdmf_session_print(session, "Invalid tmgroup_id %u: no GSU tree instantiated for this id\n", tmgroup_id);
        return BDMF_ERR_PARM;
    }

    local_gsu_idx = TM_RNR_RELATIVE_IDX_FROM_GSU_IDX(hw_info->gsu_idx);
    core_idx = NUM_OF_PROCESSING_RUNNERS + TM_RNR_IDX_FROM_GSU_IDX(hw_info->gsu_idx);

    if (local_gsu_idx >= 5 || core_idx >= NUM_OF_RUNNER_CORES ||
        aqm_stats_table_addr_array[local_gsu_idx][core_idx] == INVALID_TABLE_ADDRESS)
    {
        bdmf_session_print(session, "AQM stats table not available for GSU %u\n", local_gsu_idx);
        return BDMF_ERR_NOT_SUPPORTED;
    }
    stats_addr_arr = aqm_stats_table_addr_array[local_gsu_idx];

    /* Clear */
    if (n_parms == 2)
    {
        if (print_cq)
        {
            RDD_AQM_STATS_PI2_STATS_PACKETS_TOTAL_WRITE_CORE(0, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_PI2_STATS_MAX_LATENCY_WRITE_CORE(0, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_PI2_STATS_PACKETS_DROPPED_WRITE_CORE(0, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_PI2_STATS_CUMULATIVE_LATENCY_WRITE_CORE(0, stats_addr_arr, 0, core_idx);
            for (i = 0; i < CRDP_TM_DEFS_CQ_HISTOGRAM_SIZE; i++)
                RDD_AQM_STATS_PI2_STATS_HISTOGRAM_WRITE_CORE(0, stats_addr_arr, 0, i, core_idx);
        }

        if (print_lq)
        {
            RDD_AQM_STATS_LQ_STATS_PACKETS_TOTAL_WRITE_CORE(0, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_LQ_STATS_PACKETS_REMARKED_WRITE_CORE(0, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_LQ_STATS_PACKETS_REMARKED_BY_CQ_WRITE_CORE(0, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_LQ_STATS_PACKETS_DROPPED_WRITE_CORE(0, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_LQ_STATS_CUMULATIVE_LATENCY_WRITE_CORE(0, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_LQ_STATS_MAX_LATENCY_WRITE_CORE(0, stats_addr_arr, 0, core_idx);
            for (i = 0; i < CRDP_TM_DEFS_LQ_HISTOGRAM_SIZE; i++)
                RDD_AQM_STATS_LQ_STATS_HISTOGRAM_WRITE_CORE(0, stats_addr_arr, 0, i, core_idx);
        }
    }

    /* Wait */
    if (num_seconds > 0)
    {
        bdmf_msleep(1000 * num_seconds);
    }

    /* Collect statistics and print them */
    if ((n_parms == 1) || (num_seconds > 0))
    {
        bdmf_boolean any_queue_enabled = BCMOS_FALSE;
        uint32_t relative_q;
        uint32_t max_used_relative_q_num;
        uint32_t aqm_q_desc_offset;
        
        RDD_GSU_SETTING_MAX_USED_RELATIVE_Q_NUM_READ_CORE(max_used_relative_q_num, RDD_GSU_SETTING_TABLE_ADDRESS_ARR, local_gsu_idx, core_idx);
        RDD_GSU_SETTING_AQM_Q_DESC_OFFSET_READ_CORE(aqm_q_desc_offset, RDD_GSU_SETTING_TABLE_ADDRESS_ARR, local_gsu_idx, core_idx);
        
        for (relative_q = 0; relative_q <= max_used_relative_q_num; relative_q++)
        {
            uint32_t stats_enable = 0;
            RDD_AQM_QUEUE_DESCRIPTOR_STATS_ENABLE_READ_CORE(stats_enable, RDD_AQM_QUEUE_TABLE_ADDRESS_ARR, aqm_q_desc_offset + relative_q, core_idx);
            if (stats_enable)
            {
                any_queue_enabled = BCMOS_TRUE;
                break;
            }
        }
        
        if (!any_queue_enabled)
        {
            bdmf_session_print(session, "Note: No queue on this GSU has aqm_stats enabled; set aqm_stats on the egress_tm\n");
        }

        if (print_cq)
        {
            RDD_AQM_STATS_PI2_STATS_PACKETS_TOTAL_READ_CORE(pi2_packets_total, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_PI2_STATS_PACKETS_DROPPED_READ_CORE(pi2_packets_dropped, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_PI2_STATS_CUMULATIVE_LATENCY_READ_CORE(pi2_cumulative_latency, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_PI2_STATS_MAX_LATENCY_READ_CORE(pi2_max_latency, stats_addr_arr, 0, core_idx);
            for (i = 0; i < CRDP_TM_DEFS_CQ_HISTOGRAM_SIZE; i++)
            {
                RDD_AQM_STATS_PI2_STATS_HISTOGRAM_READ_CORE(hist_value, stats_addr_arr, 0, i, core_idx);
                pi2_histogram[i] = hist_value;
            }
        }

        if (print_lq)
        {
            RDD_AQM_STATS_LQ_STATS_PACKETS_TOTAL_READ_CORE(laqm_packets_total, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_LQ_STATS_PACKETS_REMARKED_READ_CORE(laqm_packets_remarked, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_LQ_STATS_PACKETS_REMARKED_BY_CQ_READ_CORE(laqm_packets_remarked_by_cq, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_LQ_STATS_PACKETS_DROPPED_READ_CORE(laqm_packets_dropped, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_LQ_STATS_CUMULATIVE_LATENCY_READ_CORE(laqm_cumulative_latency, stats_addr_arr, 0, core_idx);
            RDD_AQM_STATS_LQ_STATS_MAX_LATENCY_READ_CORE(laqm_max_latency, stats_addr_arr, 0, core_idx);
            for (i = 0; i < CRDP_TM_DEFS_LQ_HISTOGRAM_SIZE; i++)
            {
                RDD_AQM_STATS_LQ_STATS_HISTOGRAM_READ_CORE(hist_value, stats_addr_arr, 0, i, core_idx);
                laqm_histogram[i] = hist_value;
            }
        }

        bdmf_session_print(session, "AQM stats for tmgroup_id %u (GSU %u, Core %u):\n", tmgroup_id, local_gsu_idx, core_idx);

        if (print_cq)
        {
            max_latency_us = drv_qm_convert_timestamp_ticks_to_us(pi2_max_latency, AQM_TYPE_PI2);
            /* The counters are read one by one, so with live traffic dropped can exceed total: clamp to avoid underflow */
            forwarded_packets = (pi2_packets_total > pi2_packets_dropped) ? pi2_packets_total - pi2_packets_dropped : 0;
            avg_latency_ticks_x10 = ROUND_AND_DIVIDE(10ULL * pi2_cumulative_latency, forwarded_packets);
            avg_latency_us = drv_qm_convert_timestamp_ticks_to_us(avg_latency_ticks_x10, AQM_TYPE_PI2) / 10;
            pi2_p5_us = drv_qm_convert_timestamp_ticks_to_us(
                calc_percentile_x10(pi2_histogram, CRDP_TM_DEFS_CQ_HISTOGRAM_SIZE, 5) *
                CRDP_TM_DEFS_CQ_HISTOGRAM_BIN_SIZE, AQM_TYPE_PI2) / 10;
            pi2_p95_us = drv_qm_convert_timestamp_ticks_to_us(
                calc_percentile_x10(pi2_histogram, CRDP_TM_DEFS_CQ_HISTOGRAM_SIZE, 95) *
                CRDP_TM_DEFS_CQ_HISTOGRAM_BIN_SIZE, AQM_TYPE_PI2) / 10;

            bdmf_session_print(session, "CQ_packets %u CQ_drops %u P5_msec %u.%u avg_msec %u.%u P95_msec %u.%u max_msec %u.%u\n",
                pi2_packets_total,
                pi2_packets_dropped,
                pi2_p5_us / 1000, (pi2_p5_us / 100) % 10,
                avg_latency_us / 1000, (avg_latency_us / 100) % 10,
                pi2_p95_us / 1000, (pi2_p95_us / 100) % 10,
                max_latency_us / 1000, (max_latency_us / 100) % 10);
        }

        if (print_lq)
        {
            max_latency_us = drv_qm_convert_timestamp_ticks_to_us(laqm_max_latency, AQM_TYPE_L4S);
            forwarded_packets = (laqm_packets_total > laqm_packets_dropped) ? laqm_packets_total - laqm_packets_dropped : 0;
            avg_latency_ticks_x10 = ROUND_AND_DIVIDE(10ULL * laqm_cumulative_latency, forwarded_packets);
            avg_latency_us = drv_qm_convert_timestamp_ticks_to_us(avg_latency_ticks_x10, AQM_TYPE_L4S) / 10;
            laqm_p5_us = drv_qm_convert_timestamp_ticks_to_us(
                calc_percentile_x10(laqm_histogram, CRDP_TM_DEFS_LQ_HISTOGRAM_SIZE, 5) *
                CRDP_TM_DEFS_LQ_HISTOGRAM_BIN_SIZE, AQM_TYPE_L4S) / 10;
            laqm_p95_us = drv_qm_convert_timestamp_ticks_to_us(
                calc_percentile_x10(laqm_histogram, CRDP_TM_DEFS_LQ_HISTOGRAM_SIZE, 95) *
                CRDP_TM_DEFS_LQ_HISTOGRAM_BIN_SIZE, AQM_TYPE_L4S) / 10;

            bdmf_session_print(session, "LQ_packets %u LQ_remarks %u CQ_remarks %u LQ_drops %u P5_msec %u.%u avg_msec %u.%u P95_msec %u.%u max_msec %u.%u\n",
                laqm_packets_total,
                laqm_packets_remarked,
                laqm_packets_remarked_by_cq,
                laqm_packets_dropped,
                laqm_p5_us / 1000, (laqm_p5_us / 100) % 10,
                avg_latency_us / 1000, (avg_latency_us / 100) % 10,
                laqm_p95_us / 1000, (laqm_p95_us / 100) % 10,
                max_latency_us / 1000, (max_latency_us / 100) % 10);
        }

        if (print_cq)
        {
            bdmf_session_print(session, "CQ_histogram_%u_usec", drv_qm_convert_timestamp_ticks_to_us(CRDP_TM_DEFS_CQ_HISTOGRAM_BIN_SIZE, AQM_TYPE_PI2));
            print_histogram(session, pi2_histogram, CRDP_TM_DEFS_CQ_HISTOGRAM_SIZE);
        }

        if (print_lq)
        {
            bdmf_session_print(session, "LQ_histogram_%u_usec", drv_qm_convert_timestamp_ticks_to_us(CRDP_TM_DEFS_LQ_HISTOGRAM_BIN_SIZE, AQM_TYPE_L4S));
            print_histogram(session, laqm_histogram, CRDP_TM_DEFS_LQ_HISTOGRAM_SIZE);
        }

        bdmf_session_print(session, "* Avg and Max are calculated per packet. "
                                    "Percentiles are calculated from the histogram and assume an even distribution.\n"
                                    "* Counters are aggregated over the queues that have aqm_stats enabled on this GSU.\n");
    }

    return BDMF_ERR_OK;
}

static int rdd_pi2_stats(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    return rdd_aqm_stats(session, parm, n_parms, "pi2stats");
}

static int rdd_l4s_stats(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    return rdd_aqm_stats(session, parm, n_parms, "l4sstats");
}

static int rdd_lq_stats(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    return rdd_aqm_stats(session, parm, n_parms, "lqstats");
}

static int rdd_pi2_profile(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint16_t queue_id = (uint16_t)parm[0].value.unumber;
    uint32_t num_samples = (uint32_t)parm[1].value.unumber;
    bcmolt_vport_id_e tmgroup_id;
    uint16_t relative_q_id;
    uint32_t local_gsu_idx;
    uint32_t core_idx;
    tm_hw_info *hw_info;
    uint16_t aqm_q_desc_offset;
    uint32_t aqm_q_desc_index;
    uint8_t aqm_type;
    uint16_t *sample_array;
    uint32_t avg_queue_delay = 0;
    uint32_t min_queue_delay = 0xFFFF;
    uint32_t max_queue_delay = 0;
    uint32_t deviation_queue_delay = 0;
    uint32_t i;
    int rc;

    rc = tm_global_get_queue_info_from_qm_queue(queue_id, &tmgroup_id, &relative_q_id);
    if (rc != BCM_ERR_OK)
    {
        bdmf_session_print(session, "Invalid queue_id %u: no matching GSU tree found\n", queue_id);
        return rc;
    }

    hw_info = tm_tree_get_hw_info_by_vport_id(tmgroup_id);
    if (!hw_info)
    {
        bdmf_session_print(session, "Invalid queue_id %u: failed to get HW info\n", queue_id);
        return BDMF_ERR_INTERNAL;
    }

    local_gsu_idx = TM_RNR_RELATIVE_IDX_FROM_GSU_IDX(hw_info->gsu_idx);
    core_idx = NUM_OF_PROCESSING_RUNNERS + TM_RNR_IDX_FROM_GSU_IDX(hw_info->gsu_idx);

    /* AQM_QUEUE_DESCRIPTOR is one shared table per TM-runner core - when multiple GSUs share a
     * runner (e.g. LAN/DS), each GSU owns a disjoint slice of it starting at its own
     * aqm_q_desc_offset (set by rdd_set_aqm_q_desc_offset() at init, firmware/tm/rdd/crdp/rdd_scheduling.c) */
    RDD_GSU_SETTING_AQM_Q_DESC_OFFSET_READ_CORE(aqm_q_desc_offset, RDD_GSU_SETTING_TABLE_ADDRESS_ARR, local_gsu_idx, core_idx);

    aqm_q_desc_index = aqm_q_desc_offset + relative_q_id;

    /* aqm_type is queue configuration, not per-packet state - read once, not per sample */
    RDD_AQM_QUEUE_DESCRIPTOR_AQM_TYPE_READ_CORE(aqm_type, RDD_AQM_QUEUE_TABLE_ADDRESS_ARR, aqm_q_desc_index, core_idx);

    /* Keep each sample's prev_q_delay (like XRDP's sample_array) so the deviation pass below can
     * compare every sample against the average computed from this same run */
    sample_array = bdmf_calloc(sizeof(uint16_t) * num_samples);
    if (!sample_array)
        return BDMF_ERR_NOMEM;

    bdmf_session_print(session, "  Num | time [us]  | probability [/32767] | q_delay [us] | ov | ed\n");
    bdmf_session_print(session, "------|------------|----------------------|--------------|----|----\n");

    for (i = 0; i < num_samples; i++)
    {
        uint32_t timestamp = (uint32_t)bdmf_time_since_epoch_usec();
        uint16_t probability;
        uint16_t previous_q_delay;
        uint8_t overload;
        uint8_t excessive_delay;

        RDD_AQM_QUEUE_DESCRIPTOR_DROPMARK_PROBABILITY_READ_CORE(probability, RDD_AQM_QUEUE_TABLE_ADDRESS_ARR, aqm_q_desc_index, core_idx);
        RDD_AQM_QUEUE_DESCRIPTOR_PREVIOUS_Q_DELAY_READ_CORE(previous_q_delay, RDD_AQM_QUEUE_TABLE_ADDRESS_ARR, aqm_q_desc_index, core_idx);
        RDD_AQM_QUEUE_DESCRIPTOR_OVERLOAD_READ_CORE(overload, RDD_AQM_QUEUE_TABLE_ADDRESS_ARR, aqm_q_desc_index, core_idx);
        RDD_AQM_QUEUE_DESCRIPTOR_EXCESSIVE_DELAY_READ_CORE(excessive_delay, RDD_AQM_QUEUE_TABLE_ADDRESS_ARR, aqm_q_desc_index, core_idx);

        sample_array[i] = previous_q_delay;
        avg_queue_delay += previous_q_delay;
        min_queue_delay = (previous_q_delay < min_queue_delay) ? previous_q_delay : min_queue_delay;
        max_queue_delay = (previous_q_delay > max_queue_delay) ? previous_q_delay : max_queue_delay;

        bdmf_session_print(session, "  %3u | %10u | %20u | %12u | %2u | %2u\n", i, timestamp, probability,
            drv_qm_convert_timestamp_ticks_to_us(previous_q_delay, aqm_type), overload, excessive_delay);

        bdmf_msleep(1);
    }

    avg_queue_delay /= num_samples;

    for (i = 0; i < num_samples; i++)
    {
        uint32_t previous_q_delay = sample_array[i];

        deviation_queue_delay += (avg_queue_delay > previous_q_delay) ? (avg_queue_delay - previous_q_delay) : (previous_q_delay - avg_queue_delay);
    }
    deviation_queue_delay /= num_samples;

    bdmf_free(sample_array);

    bdmf_session_print(session, "queue delay min/max/average/mad [us]: %u/%u/%u/%u\n",
        drv_qm_convert_timestamp_ticks_to_us(min_queue_delay, aqm_type),
        drv_qm_convert_timestamp_ticks_to_us(max_queue_delay, aqm_type),
        drv_qm_convert_timestamp_ticks_to_us(avg_queue_delay, aqm_type),
        drv_qm_convert_timestamp_ticks_to_us(deviation_queue_delay, aqm_type));

    return BDMF_ERR_OK;
}

static int rdd_fetch_qd(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t tmgroup_id;
    int found_queues = 0;

    bdmf_session_print(session, "Fetching qd for all id (tmgroup, relative_q_id, gsu_idx) with aqm_type != AQM_TYPE_DROP_ALL and aqm_type != AQM_TYPE_NONE\n");
    bdmf_session_print(session, "When the probability reaches 32767, all packets are dropped/marked.\n\n");
    bdmf_session_print(session, "           id | probability | q_delay [us] | ov | ed | type | fed\n");
    bdmf_session_print(session, " -------------|-------------|--------------|----|----|------|-----\n");

    /* Only a handful of tmgroup_id values actually have a GSU tree instantiated (see
     * _phy_tmgroup_map_init() in drivers/rdp_subsystem/BCM6885/data_path_init.c) - all other
     * values in [TMGROUP_FIRST, TMGROUP_LAST], e.g. the raw per-CPU-vport ids, safely return NULL */
    for (tmgroup_id = TMGROUP_FIRST; tmgroup_id <= TMGROUP_LAST; tmgroup_id++)
    {
        tm_hw_info *hw_info = tm_tree_get_hw_info_by_vport_id(tmgroup_id);
        uint32_t tm_rnr_idx;
        uint32_t local_gsu_idx;
        uint32_t core_idx;
        uint16_t aqm_q_desc_offset;
        uint32_t max_used_relative_q_num;
        uint32_t relative_q_id;

        if (!hw_info)
            continue;

        tm_rnr_idx = TM_RNR_IDX_FROM_GSU_IDX(hw_info->gsu_idx);
        local_gsu_idx = TM_RNR_RELATIVE_IDX_FROM_GSU_IDX(hw_info->gsu_idx);
        core_idx = NUM_OF_PROCESSING_RUNNERS + tm_rnr_idx;

        RDD_GSU_SETTING_AQM_Q_DESC_OFFSET_READ_CORE(aqm_q_desc_offset, RDD_GSU_SETTING_TABLE_ADDRESS_ARR, local_gsu_idx, core_idx);
        RDD_GSU_SETTING_MAX_USED_RELATIVE_Q_NUM_READ_CORE(max_used_relative_q_num, RDD_GSU_SETTING_TABLE_ADDRESS_ARR, local_gsu_idx, core_idx);

        for (relative_q_id = 0; relative_q_id <= max_used_relative_q_num; relative_q_id++)
        {
            uint32_t aqm_q_desc_index = aqm_q_desc_offset + relative_q_id;
            uint8_t aqm_type;

            RDD_AQM_QUEUE_DESCRIPTOR_AQM_TYPE_READ_CORE(aqm_type, RDD_AQM_QUEUE_TABLE_ADDRESS_ARR, aqm_q_desc_index, core_idx);

            if (aqm_type != AQM_TYPE_DROP_ALL && aqm_type != AQM_TYPE_NONE)
            {
                uint16_t dropmark_probability, previous_q_delay;
                uint8_t overload, excessive_delay, force_excessive_delay;

                RDD_AQM_QUEUE_DESCRIPTOR_DROPMARK_PROBABILITY_READ_CORE(dropmark_probability, RDD_AQM_QUEUE_TABLE_ADDRESS_ARR, aqm_q_desc_index, core_idx);
                RDD_AQM_QUEUE_DESCRIPTOR_PREVIOUS_Q_DELAY_READ_CORE(previous_q_delay, RDD_AQM_QUEUE_TABLE_ADDRESS_ARR, aqm_q_desc_index, core_idx);
                RDD_AQM_QUEUE_DESCRIPTOR_OVERLOAD_READ_CORE(overload, RDD_AQM_QUEUE_TABLE_ADDRESS_ARR, aqm_q_desc_index, core_idx);
                RDD_AQM_QUEUE_DESCRIPTOR_EXCESSIVE_DELAY_READ_CORE(excessive_delay, RDD_AQM_QUEUE_TABLE_ADDRESS_ARR, aqm_q_desc_index, core_idx);
                RDD_AQM_QUEUE_CFG_FORCE_EXCESSIVE_DELAY_READ_CORE(force_excessive_delay, RDD_AQM_QUEUE_CFG_TABLE_ADDRESS_ARR, aqm_q_desc_index, core_idx);

                bdmf_session_print(session, "  (%2u,%3u, %1u) | %11u | %12u | %2u | %2u | %4u | %3u\n",
                    tmgroup_id, relative_q_id, hw_info->gsu_idx, dropmark_probability,
                    drv_qm_convert_timestamp_ticks_to_us(previous_q_delay, aqm_type),
                    overload, excessive_delay, aqm_type, force_excessive_delay);

                found_queues = 1;
            }
        }
    }
        
    if (!found_queues)
        bdmf_session_print(session, "(Only queues with aqm_type != AQM_TYPE_DROP_ALL and aqm_type != AQM_TYPE_NONE are displayed)\n");

    return BDMF_ERR_OK;
}

static int rdd_laqm_cfg(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmfmon_cmd_parm_t *bdmf_parm;
    uint8_t coupling_factor;

    RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_LAQM_COUPLING_FACTOR_READ_G(coupling_factor, RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_ADDRESS_ARR, 0);

    if (n_parms == 0)
    {
        bdmf_session_print(session, "coupling factor : %d (K=%u.%02u)\n",
            coupling_factor,
            (unsigned int)(125 * coupling_factor) / 1000, ((unsigned int)(125 * coupling_factor) / 10) % 100);

        return BDMF_ERR_OK;
    }

    bdmf_parm = bdmfmon_find_named_parm(session, "coupling_factor");
    if (bdmf_parm)
        coupling_factor = bdmf_parm->value.unumber;

    RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_LAQM_COUPLING_FACTOR_WRITE_G(coupling_factor, RDD_AQM_PROBABILITY_CALC_DESCRIPTOR_ADDRESS_ARR, 0);

    return BDMF_ERR_OK;
}

void rdd_tm_shell_cmds_init(bdmfmon_handle_t rdd_dir, bdmfmon_handle_t aqm_dir)
{
    /* /driver/rdd/ commands */
    BDMFMON_MAKE_CMD_NOPARM(rdd_dir, "fetch_tm_logs",   "Fetch the emu logs from the TM Runners", rdd_fetch_tm_logs);
    BDMFMON_MAKE_CMD(rdd_dir, "flush_tm_queue",   "Trigger a Flush command to the GSU", rdd_flush_tm_queue,
        BDMFMON_MAKE_PARM("tmgroup_id", "TM group id (e.g. TMGROUP_WAN0 = 5)", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("relative_queue_id", "Queue index", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM_DEFVAL("set_aqm_drop_all", "1: Set AQM Queue descriptor to AQM_TYPE_DROP_ALL, 0: Not touching AQM queue descriptor", BDMFMON_PARM_NUMBER, 0, 0),
        BDMFMON_MAKE_PARM_DEFVAL("delay_exec_usec", "if non-0, delay the flush with the specified amount of microseconds", BDMFMON_PARM_NUMBER, 0, 0));
    BDMFMON_MAKE_CMD(rdd_dir, "configure_egress_mirror",   "Configure egress mirroring (SCHRNR and MIRRNR)", rdd_configure_egress_mirror,
        BDMFMON_MAKE_PARM("tmgroup_id", "TM group id (e.g. TMGROUP_WAN0 = 5)", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("tcont_idx", "The TCONT index to mirror from in case of a WAN vport/tmgroup_id", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("mirport_idx", "Mirport index on the MIRRNR", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("mirror_mode", "0: MIRROR_MODE_DISABLED - 1: MIRROR_MODE_SELECTIVE - 2: MIRROR_MODE_ALL", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("mirror_queue_idx", "mirroring towards this queue index", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM_DEFVAL("dst_is_cpu", "1 if mirroring towards CPU_RX", BDMFMON_PARM_NUMBER, 0, 0),
        BDMFMON_MAKE_PARM_DEFVAL("truncate_size", "0: no truncation, else clamp mirrored packet length", BDMFMON_PARM_NUMBER, 0, 0));
    BDMFMON_MAKE_CMD_NOPARM(rdd_dir, "print_mirroring_counters", "Print mirroring counters for all TM runners and GSUs", rdd_print_mirroring_counters);
    BDMFMON_MAKE_CMD_NOPARM(rdd_dir, "print_sq_counters", "Print service queue to egress queue mappings", rdd_print_sq_counters);
#if (defined(EPON) || defined(CONFIG_GPON_UFC))
    BDMFMON_MAKE_CMD_NOPARM(rdd_dir, "print_reporting_counters", "Print DBRu/ghost reporting state", rdd_print_reporting_counters);
#endif
    BDMFMON_MAKE_CMD_NOPARM(rdd_dir, "get_emu_time", "Get EMU time (ns)",  rdd_tm_debug_get_emu_time);
    BDMFMON_MAKE_CMD(rdd_dir, "wait_emu_time", "Wait abs emu time (ns)",
        rdd_tm_debug_wait_rel_emu_time,
        BDMFMON_MAKE_PARM("wait_time_ns", "waiting time", BDMFMON_PARM_NUMBER, 0));
    BDMFMON_MAKE_CMD_NOPARM(rdd_dir, "start_emu_traffic", "start packet injection",  rdd_tm_debug_start_emu_traffic);

    /* /driver/rdd/aqm/ commands - the XRDP counterparts live in firmware/tm/rdd/xrdp/rdd_pi2_shell.c. */
    BDMFMON_MAKE_CMD(aqm_dir, "pi2cfg", "configure PI2 (applies to all TM runners)", rdd_pi2_cfg,
        BDMFMON_MAKE_PARM_ENUM("rtt_max", "Maximum RTT", pi2_rtt_max_enum_table, BDMFMON_PARM_FLAG_OPTIONAL),
        BDMFMON_MAKE_PARM_ENUM("target_delay", "Target delay", pi2_target_delay_enum_table, BDMFMON_PARM_FLAG_OPTIONAL));
    BDMFMON_MAKE_CMD(aqm_dir, "pi2stats", "PI2/CQ statistics", rdd_pi2_stats,
        BDMFMON_MAKE_PARM("tmgroup_id", "TM group id (e.g. TMGROUP_WAN0 = 5)", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("num_seconds", "Number of seconds (none-only dump, 0-only zero, !0-zero,wait and dump", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    BDMFMON_MAKE_CMD(aqm_dir, "l4sstats", "L4S (PI2/CQ+LQ) statistics", rdd_l4s_stats,
        BDMFMON_MAKE_PARM("tmgroup_id", "TM group id (e.g. TMGROUP_WAN0 = 5)", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("num_seconds", "Number of seconds (none-only dump, 0-only zero, !0-zero,wait and dump", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    BDMFMON_MAKE_CMD(aqm_dir, "lqstats", "LQ statistics", rdd_lq_stats,
        BDMFMON_MAKE_PARM("tmgroup_id", "TM group id (e.g. TMGROUP_WAN0 = 5)", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("num_seconds", "Number of seconds (none-only dump, 0-only zero, !0-zero,wait and dump", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    BDMFMON_MAKE_CMD(aqm_dir, "prf", "PI2/L4S profiling", rdd_pi2_profile,
        BDMFMON_MAKE_PARM("queue_id", "QM queue id", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM_RANGE("num_samples", "Number of samples", BDMFMON_PARM_NUMBER, 0, 1, 10000));
    BDMFMON_MAKE_CMD_NOPARM(aqm_dir, "fetch_qd", "Dump AQM queue descriptors for all TM groups", rdd_fetch_qd);
    BDMFMON_MAKE_CMD(aqm_dir, "l4scfg", "configure L4S coupling factor", rdd_laqm_cfg,
        BDMFMON_MAKE_PARM_RANGE("coupling_factor", "coupling factor (K) in units of 0.125: 0...255 -> K=0.000...31.875 (default 16 -> K=2)",
            BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL, 0, 255));
}
