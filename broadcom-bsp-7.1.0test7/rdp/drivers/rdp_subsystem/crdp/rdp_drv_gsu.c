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

#include "rdp_drv_gsu.h"

#include "rdp_drv_qm.h"
#include "xrdp_drv_gsu_reg_ag.h"
#include "rdd_image_macros.h"
#include "rdp_platform.h"
#include "hw_defs.h"
#ifdef RDP_SIM
#include "sim_support.h"
#endif

extern dev_log_id drv_gsu_log_id;

//#define LOG_GSU_MEM_AND_REG_ACCESS
/* #define CTXT_SWAP_DBG */

bcmos_errno drv_gsu_init_qm_cfg_and_mem_reg(tm_hw_info* hw_info, int gsu_idx, int num_queues_qm_ds, int node_mask_vector_length)
{
    bcmos_errno rc = BCM_ERR_OK;
    int rnr_image = GET_TM_RUNNER_IMAGE(TM_RNR_IDX_FROM_GSU_IDX(gsu_idx));
    int rnr_relative_idx = TM_RNR_RELATIVE_IDX_FROM_GSU_IDX(gsu_idx);
    gsu_reg_misc_cfg misc_cfg = {};
    int is_service_q_gsu = (gsu_idx == SERVICE_Q_GSU_IDX);

    rc = rc ? rc : ag_drv_gsu_reg_qm_cfg_1_set(gsu_idx, hw_info->queue_qm_base_address[QM_DS], hw_info->queue_qm_base_address[QM_US]);
    /* qm_cfg_2 should stay at 0 */
    rc = rc ? rc : ag_drv_gsu_reg_qm_cfg_3_set(gsu_idx, num_queues_qm_ds);
    rc = rc ? rc : ag_drv_gsu_reg_pd_fifo_cfg_set(gsu_idx, hw_info->pd_fifo_size);

    rc = rc ? rc : ag_drv_gsu_reg_rl_status_cfg_set(gsu_idx, 0 /*IMAGE_3_FORCE_INC_STATUS_BB_MSG_ADDRESS*/, GET_OFFSET_GSU_UPDATE_RL_STATUS(rnr_image, rnr_relative_idx));
    rc = rc ? rc : ag_drv_gsu_reg_aqm_cmd_cfg_set(gsu_idx, GET_OFFSET_GSU_UPDATE_AQM_STATUS(rnr_image, rnr_relative_idx));
    rc = rc ? rc : ag_drv_gsu_reg_transmit_cmd_cfg_set(gsu_idx, GET_OFFSET_PD_FROM_GSU(rnr_image, rnr_relative_idx), GET_OFFSET_GSU_TX_STATUS(rnr_image, rnr_relative_idx));
#ifdef REDWOOD_TO_DO
    rc = rc ? rc : ag_drv_gsu_reg_pfc_status_cfg_set(gsu_idx, GET_OFFSET_GSU_PFC_STATUS(rnr_image, rnr_relative_idx));
#endif
    rc = rc ? rc : ag_drv_gsu_reg_pd_queue_id_en_set(gsu_idx, is_service_q_gsu /*en_send_queue_id*/, SQ_TRANSMIT_TASK_QUEUE_ID_BB_MSG_ADDRESS);

    /* set dont_transmit_last_pd = 1 */
    misc_cfg.dont_transmit_last_pd = 1;
    misc_cfg.rl_count_dithering_en = 1;
    misc_cfg.cfg_pck_overhead_bytes_a = 0;
    misc_cfg.cfg_pck_overhead_bytes_b = 0;
    misc_cfg.cfg_send_ack_to_rnr = is_service_q_gsu;
    misc_cfg.cfg_send_nack_to_bbhtx = (!is_service_q_gsu);
    misc_cfg.task_num_for_rnr_ack = GET_TRANSMIT_TASK_ID(rnr_image, rnr_relative_idx);
#if CHIP_VER >= RDP_GEN_101
    /* single BBH_TX: GSU root 0 maps to the port's BBH channel */
    misc_cfg.cfg_tcont_id_offset = (gsu_idx == CPU_RX_GSU_IDX) ? BBHTX_2_CHANNEL_CPU0 : (GSU_IDX_IS_WAN(gsu_idx) ? BBHTX_CHANNEL_WAN0 : 0);
#else
    misc_cfg.cfg_tcont_id_offset = (gsu_idx == CPU_RX_GSU_IDX) ? BBHTX_2_CHANNEL_CPU0 : 0; /* BBH_CH on BBHTX_2 for CPU_RX: 48-63*/
#endif
    rc = rc ? rc : ag_drv_gsu_reg_misc_cfg_set(gsu_idx, &misc_cfg);
    
    //rc = rc ? rc : ag_drv_gsu_reg_pause_cfg_set(gsu_idx, 1, 0, 0, 0);

    rc = rc ? rc : ag_drv_gsu_reg_rl_update_cmd_cfg_set(gsu_idx, 0);
    rc = rc ? rc : ag_drv_gsu_reg_pfc_modify_cmd_cfg_set(gsu_idx, 0);

    rc = rc ? rc : ag_drv_gsu_reg_flush_cmd_cfg_set(gsu_idx, GET_OFFSET_GSU_FLUSH_STATUS(rnr_image));

#ifdef REDWOOD_TO_DO
    /* not yet defined at RNR level */
    rc = rc ? rc : ag_drv_gsu_reg_rl_fetch_cfg_set(gsu_idx, GET_OFFSET_GSU_RL_COUNTER_VALUES(rnr_image));
#endif
    return rc;
}

#if !defined(SIMULATION_BUILD) && !defined(QEMU_BUILD) /* only required on real HW */
static void _reset_hw_32bit(uintptr_t addr, uint32_t size_32bits)
{
    int i;
    uint32_t val = 0;
    for (i=0;i<size_32bits;i++)
    {
        WRITE32((volatile intptr_t) addr, val);
        addr+=4;
    }
}
#endif

static void _write_to_hw_32bit(uintptr_t addr, uint32_t* data, uint32_t size_32bits)
{
    int i;
    for (i=0;i<size_32bits;i++)
    {
#ifdef LOG_GSU_MEM_AND_REG_ACCESS
        BCM_LOG(INFO, drv_gsu_log_id, "GSU write at 0x%x: 0x%x\n", (uint32_t)addr, *data);
#endif
        WRITE32((volatile intptr_t) addr, *data);
        addr+=4; data++;
    }
}

static void _read_from_hw_32bit(uintptr_t addr, uint32_t* data, uint32_t size_32bits)
{
    int i;
    for (i=0;i<size_32bits;i++)
    {
        *data = READ32((volatile intptr_t) addr);
#ifdef LOG_GSU_MEM_AND_REG_ACCESS
        BCM_LOG(INFO, drv_gsu_log_id, "GSU read from 0x%x: 0x%x\n", (uint32_t)addr, *data);
#endif
        addr+=4; data++;
    }
}

bcmos_errno drv_gsu_mem_init(void)
{
    bcmos_errno rc = BCM_ERR_OK;
#if !defined(SIMULATION_BUILD) && !defined(QEMU_BUILD) /* only required on real HW */
    uintptr_t base_addr;
    int i;
    for (i = 0; i < 2; i++)
    {
        int gsu_idx;
        bcmos_bool is_ds = (i == 0 ? BCMOS_TRUE : BCMOS_FALSE);
        /* reset node mask memory */
        base_addr = drv_gsu_get_node_mask_memory_address(0, is_ds, 0);
        _reset_hw_32bit(base_addr, (is_ds ? GSU_NODE_MASK_DS_SIZE : GSU_NODE_MASK_US_SIZE) / 4);
        
        /* reset queue data memory */
        for (gsu_idx=0; gsu_idx < GSU_PER_EGRESS_PER_DIR; gsu_idx++)
        {
            base_addr = drv_gsu_get_queue_data_memory_address(0, is_ds, gsu_idx*GSU_MAX_QUEUES);
            _reset_hw_32bit(base_addr, (is_ds ? GSU_QUEUE_DATA_DS_SIZE : GSU_QUEUE_DATA_US_SIZE) / (4*GSU_PER_EGRESS_PER_DIR));
        }
        
        /* reset input info memory */
        base_addr = drv_gsu_get_input_info_memory_address(0, is_ds, 0);
        _reset_hw_32bit(base_addr, (is_ds ? GSU_INPUT_INFO_DS_SIZE : GSU_INPUT_INFO_US_SIZE) / 4);
        
        /* reset node context memory */
        base_addr = drv_gsu_get_sched_context_memory_address(0, is_ds, 0);
        _reset_hw_32bit(base_addr, (is_ds ? GSU_CONTEXT_DS_SIZE : GSU_CONTEXT_US_SIZE) / 4);
    }
#endif

    return rc;
}

void drv_gsu_get_mem_entry(uintptr_t base_addr, uint32_t offset, uint32_t size, uint8_t  *data_addr)
{
    _read_from_hw_32bit((base_addr+offset), (uint32_t*)data_addr, size>>2);
}

void drv_gsu_set_mem_entry(uintptr_t base_addr, uint32_t offset, uint32_t size, uint8_t  *data_addr)
{
    _write_to_hw_32bit((base_addr+offset), (uint32_t*)data_addr, size>>2);
}

static int _drv_gsu_convert_input_idx_hw(int src_node_type, int dst_node_type, int src_input_idx_hw, tm_input_group_cfg *reg_group_cfg, uint16_t* *dwrr_mapping)
{

    int       dst_input_idx_hw = 0;
    uint16_t *dwrr;
    int       offset;
    int       i;

#ifdef CTXT_SWAP_DBG
    bcmcli_print(NULL, "_drv_gsu_convert_input_idx_hw   : type   [src, dst ] = [0x%2x, 0x%02x] - reg_group_cfg = [ %2d %2d %2d %2d %2d ]\n",
                 src_node_type, dst_node_type, 0, reg_group_cfg->dwrr0_offset, reg_group_cfg->sp1_offset, reg_group_cfg->dwrr1_offset, reg_group_cfg->dwrr1_end);
#endif

    switch (dst_node_type)
    {
        case REGULAR_NODE:
             if      (src_input_idx_hw <   8)                           /* SP0 */
                 dst_input_idx_hw = src_input_idx_hw;
             else if (src_input_idx_hw <  16)                           /* SP1 */
                 dst_input_idx_hw = reg_group_cfg->sp1_offset + (src_input_idx_hw - 8);
             else
             {
                 if (src_input_idx_hw < 272)
                 {                                                      /* DWRR0 */
                     dwrr   = dwrr_mapping[0];
                     offset = reg_group_cfg->dwrr0_offset;
                 }
                 else
                 {                                                      /* DWRR1 */
                     dwrr   = dwrr_mapping[1];
                     offset = reg_group_cfg->dwrr1_offset;
                 }
                 i = 0;
                 while (i < 8)
                 {
                     if (src_input_idx_hw == dwrr[i])
                     {
                         dst_input_idx_hw = offset + i;
                         break;
                     }
                     i++;
                 }
             }
             break;

        case ULTRAWIDE_NODE:
            if      (src_input_idx_hw < reg_group_cfg->dwrr0_offset)    /* SP0   */
                dst_input_idx_hw = src_input_idx_hw;
            else if (src_input_idx_hw < reg_group_cfg->sp1_offset)      /* DWRR0 */
                dst_input_idx_hw = dwrr_mapping[0][src_input_idx_hw - reg_group_cfg->dwrr0_offset];
            else if (src_input_idx_hw < reg_group_cfg->dwrr1_offset)    /* SP1   */
                dst_input_idx_hw = 8 + (src_input_idx_hw - reg_group_cfg->sp1_offset);
            else                                                        /* DWRR1 */
                dst_input_idx_hw = dwrr_mapping[1][src_input_idx_hw - reg_group_cfg->dwrr1_offset];
            break;

        default:
            break;
    }

    return dst_input_idx_hw;
}

bcmos_errno drv_gsu_set_queue_data_entry(tm_queue* queue, uintptr_t addr, uint32_t offset, int action)
{
    gsu_queue_data_t  queue_data   = {};

    if ((action != TM_OBJECT_RESET) && (action != TM_OBJECT_RESET_STATUS))
    {
        if (queue->config & (1<<TM_QUEUE_CONFIG_PD_FIFO_RESET_BIT))
        {
            queue_data.next_pd_to_transmit = 0;
            queue_data.num_of_valid_pds    = 0;
        }
        queue_data.rl_delta_inc        = queue->out_cfg.rl_cfg.delta_inc;
        queue_data.max_rl_val          = queue->out_cfg.rl_cfg.max;
        queue_data.rl_counter          = queue->out_cfg.rl_cfg.max;
        queue_data.rl_counter_exp      = (queue->out_cfg.rl_cfg.enable_exp & 0xF);
        queue_data.aqm_enable          = (queue->config & (1<<TM_QUEUE_CONFIG_AQM_ENABLE_BIT)) ? 1 : 0;
        queue_data.port_ix             = queue->out_cfg.next_inp_idx;
        queue_data.node_id             = queue->next_nodeId;
        queue_data.rl_enabled          = (queue->out_cfg.rl_cfg.enable_exp & 0x80)>>7;
    }

    {
        uintptr_t device_addr    = addr+offset*sizeof(gsu_queue_data_t);
        uint8_t* data_addr      = (uint8_t*) &queue_data;
        uint32_t size           = sizeof(queue_data);

        if (action == TM_OBJECT_MODIFY)
        {
            device_addr += (uint8_t*)&queue_data.config-(uint8_t*)&queue_data;
            data_addr    = (uint8_t*) &queue_data.config;
            size         = sizeof(queue_data.config);
        }
        else if (action == TM_OBJECT_RESET_STATUS) /* reset PD FIFO state */
        {
            queue_data.rl_counter = queue->out_cfg.rl_cfg.max;

            device_addr += (uint8_t*)&queue_data.status-(uint8_t*)&queue_data;
            data_addr    = (uint8_t*) &queue_data.status;
            size         = sizeof(queue_data.status);
        }
        _write_to_hw_32bit(device_addr, (uint32_t*)data_addr, size>>2);
    }

    return BCM_ERR_OK;
}

int drv_gsu_set_sched_context_entry(tm_sched* node, uint8_t type, uint32_t *node_bitmap, uint16_t *extra_input_info_ptr, uintptr_t addr, uint32_t offset, int action)
{
    uint8_t    *data_addr;
    uint32_t    size;
    bcmos_errno rc = BCM_ERR_OK;

    uint32_t    input_is_node   = node->input_type;
    uint32_t    rl_input_enable = node->input_rl_enable;
    cir_config_t cir_cfg = {};
    eir_config_t eir_cfg = {};
    gsu_common_node_cfg_regular_t common_node_cfg_regular = {};
    gsu_common_node_cfg_t common_node_cfg = {};
    gsu_common_node_status_t common_node_status = {};
    gsu_common_node_status_reduced_t common_node_status_reduced = {};

    if (node_bitmap)
    {
        input_is_node   = node_bitmap[INPUT_TYPE_BITMAP_ID];
        rl_input_enable = node_bitmap[INPUT_RL_BITMAP_ID];
    }

    // convert SW to HW structures
    cir_cfg.own_sch_info_addr = node->cir_cfg.inp_info_ptr;
    cir_cfg.rl_enable         = (node->cir_cfg.rl_cfg.enable_exp & 0x80)>>7;
    cir_cfg.pkt_shaping       = 0;
    cir_cfg.rl_delta_inc      = node->cir_cfg.rl_cfg.delta_inc;
    cir_cfg.max_rl_val        = node->cir_cfg.rl_cfg.max;
    cir_cfg.next_input_id     = node->cir_cfg.next_inp_idx;
    cir_cfg.dwrr0_offset      = (type==REGULAR_NODE) ? node->group_cfg.dwrr0_offset : 0;
    cir_cfg.dwrr0_enabled     = ((type==REGULAR_NODE) && (node->group_cfg.dwrr0_offset == node->group_cfg.sp1_offset)) ? 0 : 1;
    cir_cfg.pkt_ovh_profile   = 0;

    eir_cfg.own_sch_info_addr  = node->eir_cfg.inp_info_ptr;
    eir_cfg.rl_enable          = (node->eir_cfg.rl_cfg.enable_exp & 0x80)>>7;
    eir_cfg.cir_eir_coupling   = (node->config & (1<<TM_SCHED_CONFIG_CIR_EIR_COUPLING_BIT)) ? 1 : 0;
    eir_cfg.rl_delta_inc       = node->eir_cfg.rl_cfg.delta_inc;
    eir_cfg.max_rl_val         = node->eir_cfg.rl_cfg.max;
    eir_cfg.next_input_id      = node->eir_cfg.next_inp_idx;
    eir_cfg.dwrr1_offset       = (type==REGULAR_NODE) ? node->group_cfg.dwrr1_offset : 0;
    eir_cfg.dwrr1_enabled      = ((type==REGULAR_NODE) && (node->group_cfg.dwrr1_offset == node->group_cfg.dwrr1_end)) ? 0 : 1;

    common_node_cfg_regular.next_node_ptr       = node->next_nodeId;
    common_node_cfg_regular.node_type           = type;
    common_node_cfg_regular.q_info_base_addr    = node->inp_info_ptr[0];
    common_node_cfg_regular.last_node           = (node->config & (1<<TM_SCHED_CONFIG_LAST_NODE_BIT)) ? 1 : 0;
    common_node_cfg_regular.sp1_enabled         = ((node->group_cfg.sp1_offset == -1) || ((type==REGULAR_NODE) && (node->group_cfg.sp1_offset == node->group_cfg.dwrr1_offset))) ? 0 : 1;
    common_node_cfg_regular.cir_rl_exp          = (node->cir_cfg.rl_cfg.enable_exp & 0xF);
    common_node_cfg_regular.eir_rl_exp          = (node->eir_cfg.rl_cfg.enable_exp & 0xF);
    common_node_cfg_regular.sp1_offset          = node->group_cfg.sp1_offset;
    common_node_cfg_regular.hp_num              = node->hp_num;
    common_node_cfg_regular.next_input_info_ptr = node->inp_info_ptr[1];

    common_node_cfg.next_node_ptr    = node->next_nodeId;
    common_node_cfg.node_type        = type;
    common_node_cfg.q_info_base_addr = node->inp_info_ptr[0];
    common_node_cfg.last_node        = (node->config & (1<<TM_SCHED_CONFIG_LAST_NODE_BIT)) ? 1 : 0;
    common_node_cfg.cir_rl_exp       = (node->cir_cfg.rl_cfg.enable_exp & 0xF);
    common_node_cfg.eir_rl_exp       = (node->eir_cfg.rl_cfg.enable_exp & 0xF);
    common_node_cfg.hp_num           = node->hp_num;

    common_node_status.cir_rl_counter     = cir_cfg.max_rl_val;
    common_node_status.eir_rl_counter     = eir_cfg.max_rl_val;

    common_node_status.cir_rl_status      = 1;
    common_node_status.eir_rl_status      = 1;

    common_node_status.selected_output    = 0;
    common_node_status.current_input_sel  = CURRENT_INPUT_SEL_DEFAULT;
    common_node_status.cir_neg_rl         = 0;
    common_node_status.eir_neg_rl         = 0;
    common_node_status.current_dwrr_0_sel = 0;
    common_node_status.current_dwrr_1_sel = 0;

    common_node_status_reduced.cir_rl_counter    = cir_cfg.max_rl_val;
    common_node_status_reduced.eir_rl_counter    = eir_cfg.max_rl_val;

    common_node_status_reduced.cir_rl_status     = 1;
    common_node_status_reduced.eir_rl_status     = 1;
#if defined(SIMULATION_BUILD)
        // workaround for RTL bug
#if 0 
        if (0 && sim_platform_using_emu())
#else
        if (0)
#endif
        {
            common_node_status_reduced.cir_rl_status      = cir_cfg.rl_enable == 0 && node->cir_cfg.inp_info_ptr != NO_DATA ? 1 : 0;
            common_node_status_reduced.eir_rl_status      = eir_cfg.rl_enable == 0 && node->eir_cfg.inp_info_ptr != NO_DATA ? 1 : 0;
        }
#endif

    common_node_status_reduced.selected_output   = 0;
    common_node_status_reduced.current_input_sel = CURRENT_INPUT_SEL_DEFAULT;
    common_node_status_reduced.cir_neg_rl        = 0;
    common_node_status_reduced.eir_neg_rl        = 0;
    common_node_status_reduced.occupancy_vector  = 0;

    switch (type)
    {
        case REDUCED_NODE:
        {
            gsu_context_reduced_t context_reduced = {};
            data_addr = (uint8_t*)&context_reduced;
            size = sizeof(context_reduced);
            if (action != TM_OBJECT_RESET)
            {
                context_reduced.common_node_cfg = common_node_cfg;
                context_reduced.cir_cfg = cir_cfg;
                context_reduced.eir_cfg = eir_cfg;
                context_reduced.common_node_status = common_node_status_reduced;
            }
            if (action == TM_OBJECT_MODIFY)
            {
                data_addr = (uint8_t*)&context_reduced.config;
                size = sizeof(context_reduced.config);
            }
            /* write node context */
            _write_to_hw_32bit((addr+offset*GSU_SCHED_CONTEXT_UNIT_SIZE), (uint32_t*)data_addr, size>>2);
            break;
        }
        case REGULAR_NODE:
        {
            gsu_context_regular_t context_regular = {};
            data_addr = (uint8_t*)&context_regular;
            size = sizeof(context_regular);
            if (action != TM_OBJECT_RESET)
            {
                context_regular.common_node_cfg = common_node_cfg_regular;
                context_regular.cir_cfg = cir_cfg;
                context_regular.eir_cfg = eir_cfg;
                context_regular.common_node_status = common_node_status;
                memset((uint8_t*)context_regular.occupancy_vector,0,sizeof(context_regular.occupancy_vector));
                memset((uint8_t*)context_regular.rl_status,0xFF,sizeof(context_regular.rl_status));
                memcpy(&context_regular.input_is_node  ,&input_is_node  ,sizeof(context_regular.input_is_node  ));
                memcpy(&context_regular.rl_input_enable,&rl_input_enable,sizeof(context_regular.rl_input_enable));
            }
            if (action == TM_OBJECT_MODIFY)
            {
                data_addr = (uint8_t*)&context_regular.config;
                size = sizeof(context_regular.config);
            }
            /* write node context */
            _write_to_hw_32bit((addr+offset*GSU_SCHED_CONTEXT_UNIT_SIZE), (uint32_t*)data_addr, size>>2);
            break;
        }
        case WIDE_NODE:
        {
            gsu_context_wide_t context_wide = {};
            data_addr = (uint8_t*)&context_wide;
            size = sizeof(context_wide);
            if (action != TM_OBJECT_RESET)
            {
                context_wide.common_node_cfg = common_node_cfg;
                context_wide.cir_cfg = cir_cfg;
                context_wide.eir_cfg = eir_cfg;
                if (extra_input_info_ptr)
                    memcpy(context_wide.unpacked_input_info_ptrs, extra_input_info_ptr, sizeof(context_wide.unpacked_input_info_ptrs));
                else
                    memset(context_wide.unpacked_input_info_ptrs, 0xFF, sizeof(context_wide.unpacked_input_info_ptrs));
                context_wide.common_node_status = common_node_status;
                memset((uint8_t*)context_wide.occupancy_vector,0,sizeof(context_wide.occupancy_vector));
                memset((uint8_t*)context_wide.rl_status,0xFF,sizeof(context_wide.rl_status));
                memcpy(&context_wide.input_is_node  ,&input_is_node  ,sizeof(context_wide.input_is_node  ));
                memcpy(&context_wide.rl_input_enable,&rl_input_enable,sizeof(context_wide.rl_input_enable));
            }
            if (action == TM_OBJECT_MODIFY)
            {
                data_addr = (uint8_t*)&context_wide.config;
                size = sizeof(context_wide.config);
            }
            /* write node context */
            _write_to_hw_32bit((addr+offset*GSU_SCHED_CONTEXT_UNIT_SIZE), (uint32_t*)data_addr, size>>2);
            break;
        }
        case ULTRAWIDE_NODE:
        {
            gsu_context_ultra_wide_t context_ultra_wide = {};
            data_addr = (uint8_t*)&context_ultra_wide;
            size = sizeof(context_ultra_wide);
            if (action != TM_OBJECT_RESET)
            {
                context_ultra_wide.common_node_cfg = common_node_cfg;
                context_ultra_wide.cir_cfg = cir_cfg;
                context_ultra_wide.eir_cfg = eir_cfg;
                if (extra_input_info_ptr)
                    memcpy(context_ultra_wide.unpacked_input_info_ptrs, extra_input_info_ptr, sizeof(context_ultra_wide.unpacked_input_info_ptrs));
                else
                    memset(context_ultra_wide.unpacked_input_info_ptrs, 0xFF, sizeof(context_ultra_wide.unpacked_input_info_ptrs));
                context_ultra_wide.common_node_status = common_node_status;
                memset((uint8_t*)context_ultra_wide.occupancy_vector,0,sizeof(context_ultra_wide.occupancy_vector));
                memset((uint8_t*)context_ultra_wide.rl_status,0xFF,sizeof(context_ultra_wide.rl_status));
                memcpy(&context_ultra_wide.input_is_node  ,&input_is_node  ,sizeof(context_ultra_wide.input_is_node  ));
                memcpy(&context_ultra_wide.rl_input_enable,&rl_input_enable,sizeof(context_ultra_wide.rl_input_enable));
            }
            if (action == TM_OBJECT_MODIFY)
            {
                data_addr = (uint8_t*)&context_ultra_wide.config;
                size = sizeof(context_ultra_wide.config);
            }
            /* write node context */
            _write_to_hw_32bit((addr+offset*GSU_SCHED_CONTEXT_UNIT_SIZE), (uint32_t*)data_addr, size>>2);
            break;
        }
        default:
            return BCM_ERR_INTERNAL;
    }
    return rc;
}

int drv_gsu_swap_sched_context_entry(tm_sched *src_node, tm_sched *dst_node, uintptr_t node_base_addr, uint16_t* *dwrr_mapping)
{
    bcmos_errno                 rc                  = BCM_ERR_OK;

    gsu_context_regular_t       context_regular     = {};
    gsu_context_ultra_wide_t    context_ultra_wide  = {};

    uint8_t                    *status_addr;
    uint32_t                    status_size;
    uint8_t                    *src_common_node_status_addr;
    uint32_t                    src_current_input_sel;
    uint32_t                    src_rl_status;
    uint32_t                   *src_occupancy_addr;

    uint8_t                     src_node_type       = src_node->type & TYPE_MASK;
    uint8_t                     dst_node_type       = dst_node->type & TYPE_MASK;
    tm_input_group_cfg         *reg_group_cfg;

    uint32_t                    offset_sp[2];   /* Regular scheduler SP   offsets */
    uint32_t                    offset_dw[2];   /* Regular scheduler DWRR offsets */
    uint32_t                    mask_sp[2];     /* Regular scheduler SP   masks   */
    uint32_t                    mask_dw[2];     /* Regular scheduler DWRR masks   */
    uint32_t                    occupancy;
    uint16_t                   *idx;
    int                         byte_idx;
    int                         bit_idx;
    int                         bitmap_sel;     /* bit map selection   */
    int                         sp_idx;         /* strict priority idx */
    int                         dwrr_idx;
    int                         bit_rel_idx;

    uint32_t                    src_bitmap;
    uint8_t                    *dst_bitmap;
    uint32_t                    bitmap;

    uintptr_t                    src_node_addr       = node_base_addr + src_node->nodeId * GSU_SCHED_CONTEXT_UNIT_SIZE;    /* Base address of src node */
    uintptr_t                    dst_node_addr       = node_base_addr + dst_node->nodeId * GSU_SCHED_CONTEXT_UNIT_SIZE;    /* Base address of dst node */

    uint32_t                   *rl_status_32b;
    uint16_t                   *rl_status_16b;

    /* Determine source node offsets and associated masks */
    reg_group_cfg = (src_node_type == REGULAR_NODE) ? &src_node->group_cfg : &dst_node->group_cfg;
    offset_sp[0]  = 0;
    offset_sp[1]  = reg_group_cfg->sp1_offset;
    offset_dw[0]  = reg_group_cfg->dwrr0_offset;
    offset_dw[1]  = reg_group_cfg->dwrr1_offset;
    mask_sp[0]    = ((uint64_t)1 << (offset_dw[0]             - offset_sp[0])) - 1;
    mask_sp[1]    = ((uint64_t)1 << (offset_dw[1]             - offset_sp[1])) - 1;
    mask_dw[0]    = ((uint64_t)1 << (offset_sp[1]             - offset_dw[0])) - 1;
    mask_dw[1]    = ((uint64_t)1 << (reg_group_cfg->dwrr1_end - offset_dw[1])) - 1;

    /* Retrieve some src node info */
    switch (src_node_type)
    {
        case REGULAR_NODE:
            /* Read src node status from HW */
            status_addr                 = (uint8_t*)&context_regular.status;
            status_size                 = sizeof(context_regular.status);
            _read_from_hw_32bit((src_node_addr + sizeof(context_regular.config)), (uint32_t*)status_addr, status_size>>2);

            /* Retrieve src node info */
            src_common_node_status_addr =  (uint8_t*)&context_regular.common_node_status;
            src_current_input_sel       = context_regular.common_node_status.current_input_sel;
            src_rl_status               = *(uint32_t*)context_regular.rl_status;
            src_occupancy_addr          =  (uint32_t*)context_regular.occupancy_vector;
#ifdef CTXT_SWAP_DBG
            bcmcli_print(NULL, "drv_gsu_swap_sched_context_entry: [src]: [nId, type] = [%4d, 0x%02x] - current_input_sel = %3d, occupancy[dwrr1 sp1   dwrr0 sp0] = 0x[ %02x %02x %02x %02x ] - rl_status = 0x[ %02x %02x %02x %02x ], Offsets[sp0 dwrr0 sp1 dwrr1] = [ %2d %2d %2d %2d ]\n",
                         src_node->nodeId, src_node_type, context_regular.common_node_status.current_input_sel,
                         context_regular.occupancy_vector[3], context_regular.occupancy_vector[2], context_regular.occupancy_vector[1], context_regular.occupancy_vector[0],
                         context_regular.rl_status[3], context_regular.rl_status[2], context_regular.rl_status[1], context_regular.rl_status[0],
                         offset_sp[0], offset_dw[0], offset_sp[1], offset_dw[1]);
#endif
            break;

        case ULTRAWIDE_NODE:
            /* Read src node status from HW */
            status_addr                 = (uint8_t*)&context_ultra_wide.status;
            status_size                 = sizeof(context_ultra_wide.status);
            _read_from_hw_32bit((src_node_addr + sizeof(context_ultra_wide.config)), (uint32_t*)status_addr, status_size>>2);

            /* Retrieve src node info */
            src_common_node_status_addr =  (uint8_t*)&context_ultra_wide.common_node_status;
            src_current_input_sel       = context_ultra_wide.common_node_status.current_input_sel;
            src_rl_status               = *(uint16_t*)context_ultra_wide.rl_status;             /* 16 SP inputs */
            src_occupancy_addr          =  (uint32_t*)context_ultra_wide.occupancy_vector;
#ifdef CTXT_SWAP_DBG
            bcmcli_print(NULL, "drv_gsu_swap_sched_context_entry: [src]: [nId, type] = [%4d, 0x%02x] - current_input_sel = %3d, occupancy[dwrr1 dwrr0 sp1   sp0] = 0x[ %02x %02x %02x %02x ] - rl_status = 0x[    %02x    %02x ]\n",
                src_node->nodeId, src_node_type, context_ultra_wide.common_node_status.current_input_sel,
                context_ultra_wide.occupancy_vector[34], context_ultra_wide.occupancy_vector[2], context_ultra_wide.occupancy_vector[1], context_ultra_wide.occupancy_vector[0],
                context_ultra_wide.rl_status[1], context_ultra_wide.rl_status[0]);
#endif
            break;

        default:
            return BCM_ERR_INTERNAL;
    }

    /* Adapt some dst node info */
    switch (dst_node_type)
    {
        case REGULAR_NODE:
            /* Scheduler type : ULTRAWIDE_NODE -> REGULAR_NODE                                                                            */
            /* Copy and adapt common_node_status - current_input_sel, current_dwrr_0_sel and current_dwrr_1_sel to be potentially adapted */
            memcpy(&context_regular.common_node_status, src_common_node_status_addr, sizeof(gsu_common_node_status_t));
            context_regular.common_node_status.current_input_sel = _drv_gsu_convert_input_idx_hw(src_node_type, dst_node_type, src_current_input_sel, reg_group_cfg, dwrr_mapping);

            /* rl_status layout reshuffle - layout [bits]: Source     :                            SP1[8]      | SP0[8]    */
            /* occupancy_vector reshuffle - layout [bits]: Source     : DWRR1[256]  | DWRR0[256] | SP1[8]      | SP0[8]    */
            /* rl_status & occupancy_vector              : Destination: DWRR1[#dw1] | SP1[#sp1]  | DWRR0[#dw0] | SP0[#sp0] */
            /* Populate SPx occupancy  & rl_status bits */
#define NUM_BITMAPS     2
#define NUM_SP          2
            for (bitmap_sel = 0; bitmap_sel < NUM_BITMAPS; bitmap_sel++)
            {
                src_bitmap = bitmap_sel ? *src_occupancy_addr              : src_rl_status;
                dst_bitmap = bitmap_sel ? context_regular.occupancy_vector : context_regular.rl_status;
                for (sp_idx = 0; sp_idx < NUM_SP; sp_idx++)
                {
                    bitmap = (src_bitmap >> (sp_idx << 3)) & mask_sp[sp_idx];
                    if (bitmap)
                    {
                        byte_idx = offset_sp[sp_idx] >> 3;
                        bitmap <<= offset_sp[sp_idx] & 0x7;
                        do
                        {
                            dst_bitmap[byte_idx] |= (uint8_t)(bitmap & 0xFF);
                            bitmap >>= 8;
                            byte_idx++;
                        } while (bitmap != 0);
                    }
                }
            }
            /* Populate DWRRx occupancy bits */
#define NUM_DWRR        2
#define MAX_NUM_BITS    8
            for (dwrr_idx = 0; dwrr_idx < NUM_DWRR; dwrr_idx++)
            {
                idx      = dwrr_mapping[dwrr_idx];
                byte_idx = offset_dw[dwrr_idx] >> 3;
                bit_idx  = offset_dw[dwrr_idx] & 0x7;
                for (bit_rel_idx = 0; bit_rel_idx < MAX_NUM_BITS; bit_rel_idx++)
                {
                    if (*idx != NO_DATA)
                    {
                        occupancy = (src_occupancy_addr[*idx >> 5] >> (*idx & 0x1F)) & 0x1;
                        context_regular.occupancy_vector[byte_idx] |= (uint8_t)(occupancy << bit_idx);
                    }
                    bit_idx++;
                    byte_idx += (bit_idx >> 3);
                    bit_idx  &= 0x7;
                    idx++;
                }
            }
            rl_status_32b   = (uint32_t *)context_regular.rl_status;
            *rl_status_32b |= ~(dst_node->input_rl_enable);
#ifdef CTXT_SWAP_DBG
            bcmcli_print(NULL, "drv_gsu_swap_sched_context_entry: [dst]: [nId, type] = [%4d, 0x%02x] - current_input_sel = %3d, occupancy[dwrr1 sp1   dwrr0 sp0] = 0x[ %02x %02x %02x %02x ] - rl_status = 0x[ %02x %02x %02x %02x ], Offsets[sp0 dwrr0 sp1 dwrr1] = [ %2d %2d %2d %2d ]\n",
                         dst_node->nodeId, dst_node_type, context_regular.common_node_status.current_input_sel,
                         context_regular.occupancy_vector[3], context_regular.occupancy_vector[2], context_regular.occupancy_vector[1], context_regular.occupancy_vector[0],
                         context_regular.rl_status[3], context_regular.rl_status[2], context_regular.rl_status[1], context_regular.rl_status[0],
                         offset_sp[0], offset_dw[0], offset_sp[1], offset_dw[1]);
#endif
            /* Write dst node status to HW */
            status_addr = (uint8_t*)&context_regular.status;
            status_size = sizeof(context_regular.status);
            _write_to_hw_32bit((dst_node_addr + sizeof(context_regular.config)), (uint32_t*)status_addr, status_size>>2);
            break;

        case ULTRAWIDE_NODE:
            /* Scheduler type : REGULAR_NODE -> ULTRAWIDE_NODE                                                                            */
            /* Copy and adapt common_node_status - current_input_sel, current_dwrr_0_sel and current_dwrr_1_sel to be potentially adapted */
            memcpy(&context_ultra_wide.common_node_status, src_common_node_status_addr,sizeof(gsu_common_node_status_t));
            context_ultra_wide.common_node_status.current_input_sel = _drv_gsu_convert_input_idx_hw(src_node_type, dst_node_type, src_current_input_sel, reg_group_cfg, dwrr_mapping);

            /* rl_status layout reshuffle - layout [bits]: Source     : DWRR1[#dw1] | SP1[#sp1]  | DWRR0[#dw0] | SP0[#sp0] */
            /*                                           : Destination:                            SP1[8]      | SP0[8]    */
            context_ultra_wide.rl_status[0]        = (src_rl_status >> offset_sp[0]) & mask_sp[0];
            context_ultra_wide.rl_status[1]        = (src_rl_status >> offset_sp[1]) & mask_sp[1];
            rl_status_16b   = (uint16_t *)context_ultra_wide.rl_status;
            *rl_status_16b |= ~((uint16_t)(dst_node->input_rl_enable & 0xFFFF));

            /* occupancy_vector reshuffle - layout [bits]: Source     : DWRR1[#dw1] | SP1[#sp1]  | DWRR0[#dw0] | SP0[#sp0] */
            /*                                           : Destination: DWRR1[256]  | DWRR0[256] | SP1[8]      | SP0[8]    */
            /* Populate SPx occupancy bits */
            context_ultra_wide.occupancy_vector[0] = (*src_occupancy_addr >> offset_sp[0]) & mask_sp[0];
            context_ultra_wide.occupancy_vector[1] = (*src_occupancy_addr >> offset_sp[1]) & mask_sp[1];
            /* Populate DWRRx occupancy bits */
            for (dwrr_idx = 0; dwrr_idx < NUM_DWRR; dwrr_idx++)
            {
                idx       = dwrr_mapping[dwrr_idx];
                occupancy = (*src_occupancy_addr >> offset_dw[dwrr_idx]) & mask_dw[dwrr_idx];
                while (occupancy)
                {
                    if ((occupancy & 0x1) && (*idx != NO_DATA))
                        context_ultra_wide.occupancy_vector[*idx >> 3] |= (uint8_t)(1 << (*idx & 0x7));
                    occupancy >>= 1;
                    idx++;
                }
            }
#ifdef CTXT_SWAP_DBG
            bcmcli_print(NULL, "drv_gsu_swap_sched_context_entry: [dst]: [nId, type] = [%4d, 0x%02x] - current_input_sel = %3d, occupancy[dwrr1 dwrr0 sp1   sp0] = 0x[ %02x %02x %02x %02x ] - rl_status = 0x[    %02x    %02x ]\n",
                dst_node->nodeId, dst_node_type, context_ultra_wide.common_node_status.current_input_sel,
                context_ultra_wide.occupancy_vector[34], context_ultra_wide.occupancy_vector[2], context_ultra_wide.occupancy_vector[1], context_ultra_wide.occupancy_vector[0],
                context_ultra_wide.rl_status[1], context_ultra_wide.rl_status[0]);
#endif
            /* Write dst node status to HW */
            status_addr = (uint8_t*)&context_ultra_wide.status;
            status_size = sizeof(context_ultra_wide.status);
            _write_to_hw_32bit((dst_node_addr + sizeof(context_ultra_wide.config)), (uint32_t*)status_addr, status_size>>2);
            break;

        default:
            return BCM_ERR_INTERNAL;
    }

    return rc;
}

#ifndef ONU
uint32_t drv_gsu_get_sched_context_input_bitmap(tm_sched* node, uint8_t type, uintptr_t addr, uint32_t offset, uint32_t source_object)
{
    uintptr_t bitmap_addr;
    uint32_t  bitmap_offset;
    int       is_type_bitmap = (source_object == TM_OBJECT_SCHEDULER) ? 1 : 0;
    uint32_t  bitmap         = 0xFFFFFFFF;

    switch (type)
    {
        case REDUCED_NODE:
            return bitmap;
        case REGULAR_NODE: ;
            gsu_context_regular_t context_regular;

            bitmap_offset  = is_type_bitmap ? (uint32_t)((uint64_t)(&context_regular.input_is_node  ) & 0xFFFFFFFF) :
                                              (uint32_t)((uint64_t)(&context_regular.rl_input_enable) & 0xFFFFFFFF);
            bitmap_offset -= (uint32_t)((uint64_t)(&context_regular) & 0xFFFFFFFF);
            bitmap_addr    = addr + offset*GSU_SCHED_CONTEXT_UNIT_SIZE + bitmap_offset;

            /* Read, modify, write node input bitmap */
            _read_from_hw_32bit(bitmap_addr, &bitmap, 1);
            break;
        case WIDE_NODE: ;
            gsu_context_wide_t context_wide;

            bitmap_offset  = (uint32_t)((uint64_t)(&context_wide.input_is_node)       & 0xFFFFFFFF) - (uint32_t)((uint64_t)(&context_wide)       & 0xFFFFFFFF);
            bitmap_addr    = addr + offset*GSU_SCHED_CONTEXT_UNIT_SIZE + bitmap_offset;

            /* Read, modify, write node input bitmap */
            _read_from_hw_32bit(bitmap_addr, &bitmap, 1);
            break;
        case ULTRAWIDE_NODE: ;
            gsu_context_ultra_wide_t context_ultra_wide;

            bitmap_offset  = (uint32_t)((uint64_t)(&context_ultra_wide.input_is_node) & 0xFFFFFFFF) - (uint32_t)((uint64_t)(&context_ultra_wide) & 0xFFFFFFFF);
            bitmap_addr    = addr + offset*GSU_SCHED_CONTEXT_UNIT_SIZE + bitmap_offset;

            /* Read, modify, write node input bitmap */
            _read_from_hw_32bit(bitmap_addr, &bitmap, 1);
            break;
        default:
            return bitmap;
    }
    return bitmap;
}

int drv_gsu_mod_sched_context_input_bitmap(tm_sched* node, uint8_t type, uintptr_t addr, uint32_t offset, int action, uint32_t source_object, uint32_t connection_bitmap)
{
    uintptr_t   bitmap_addr;
    uint32_t    bitmap_offset;
    int         is_type_bitmap = (source_object == TM_OBJECT_SCHEDULER) ? 1 : 0;
    uint32_t    input_bitmap   = 0;
    uint32_t    bitmap;
    uint16_t   *bmap;
    bcmos_errno rc = BCM_ERR_OK;

    if (connection_bitmap == 0)
        return rc;

    if (action != TM_OBJECT_RESET)
    {
        input_bitmap  = is_type_bitmap ? node->input_type : node->input_rl_enable;
        input_bitmap &= connection_bitmap;
    }

    switch (type)
    {
        case REDUCED_NODE:
            return rc;
        case REGULAR_NODE: ;
            gsu_context_regular_t context_regular;

            bitmap_offset  = is_type_bitmap ? (uint32_t)((uint64_t)(&context_regular.input_is_node  ) & 0xFFFFFFFF) :
                                              (uint32_t)((uint64_t)(&context_regular.rl_input_enable) & 0xFFFFFFFF);
            bitmap_offset -= (uint32_t)((uint64_t)(&context_regular) & 0xFFFFFFFF);
            bitmap_addr    = addr + offset*GSU_SCHED_CONTEXT_UNIT_SIZE + bitmap_offset;

            /* Read, modify, write node input bitmap */
            _read_from_hw_32bit(bitmap_addr, &bitmap, 1);
            bitmap = (bitmap & (~connection_bitmap)) | input_bitmap;
            _write_to_hw_32bit (bitmap_addr, &bitmap, 1);
            break;
        case WIDE_NODE: ;
            gsu_context_wide_t context_wide;

            bitmap_offset  = (uint32_t)((uint64_t)(&context_wide.input_is_node)       & 0xFFFFFFFF) - (uint32_t)((uint64_t)(&context_wide)       & 0xFFFFFFFF);
            bitmap_addr    = addr + offset*GSU_SCHED_CONTEXT_UNIT_SIZE + bitmap_offset;

            /* Read, modify, write node input bitmap */
            _read_from_hw_32bit(bitmap_addr, &bitmap, 1);
            bmap = (uint16_t*)&bitmap;
            if (!is_type_bitmap)
                bmap++;
            *bmap = (uint16_t)((*bmap & (~connection_bitmap)) | input_bitmap);
            _write_to_hw_32bit (bitmap_addr, &bitmap, 1);
            break;
        case ULTRAWIDE_NODE: ;
            gsu_context_ultra_wide_t context_ultra_wide;

            bitmap_offset  = (uint32_t)((uint64_t)(&context_ultra_wide.input_is_node) & 0xFFFFFFFF) - (uint32_t)((uint64_t)(&context_ultra_wide) & 0xFFFFFFFF);
            bitmap_addr    = addr + offset*GSU_SCHED_CONTEXT_UNIT_SIZE + bitmap_offset;

            /* Read, modify, write node input bitmap */
            _read_from_hw_32bit(bitmap_addr, &bitmap, 1);
            bmap = (uint16_t*)&bitmap;
            if (!is_type_bitmap)
                bmap++;
            *bmap = (uint16_t)((*bmap & (~connection_bitmap)) | input_bitmap);
            _write_to_hw_32bit (bitmap_addr, &bitmap, 1);
            break;
        default:
            return BCM_ERR_INTERNAL;
    }
    return rc;
}
#endif

int drv_gsu_set_sched_mask(int gsu_idx, uint16_t rl_last_node_id, uint16_t pfc_last_node_id, uint32_t node_mask, uintptr_t mask_addr, uint32_t offset)
{
    /* update node mask and RL last node_id */
    uint32_t    node_mask_offset = (offset>>2)<<2;
    bcmos_errno rc = BCM_ERR_OK;

    _write_to_hw_32bit((mask_addr+node_mask_offset), (uint32_t*)&node_mask, 1);

    if (rl_last_node_id != GSU_DONT_UPDATE_LAST_NODE_ID)
    {
        rc = ag_drv_gsu_reg_rl_update_cmd_cfg_set(gsu_idx, rl_last_node_id);
#ifdef LOG_GSU_MEM_AND_REG_ACCESS
        BCM_LOG(INFO, drv_gsu_log_id, "Update rl last node id to %d\n", rl_last_node_id);
#endif
    }

    if (pfc_last_node_id != GSU_DONT_UPDATE_LAST_NODE_ID)
    {
        rc = ag_drv_gsu_reg_pfc_modify_cmd_cfg_set(gsu_idx, pfc_last_node_id);
#ifdef LOG_GSU_MEM_AND_REG_ACCESS
        BCM_LOG(INFO, drv_gsu_log_id, "Update pfc last node id to %d\n", pfc_last_node_id);
#endif
    }

    return rc;
}

int drv_gsu_set_pck_overhead(int gsu_idx, int8_t pck_overhead, uint8_t idx)
{

    bcmos_errno      rc = BCM_ERR_OK;
    gsu_reg_misc_cfg misc_cfg;

    rc = ag_drv_gsu_reg_misc_cfg_get(gsu_idx, &misc_cfg);

    if (!rc)
    {
        if (idx & 0x1)
            misc_cfg.cfg_pck_overhead_bytes_b = (uint8_t)(pck_overhead & PCK_OVH_SIZE_MASK);
        else
            misc_cfg.cfg_pck_overhead_bytes_a = (uint8_t)(pck_overhead & PCK_OVH_SIZE_MASK);

        rc = ag_drv_gsu_reg_misc_cfg_set(gsu_idx, &misc_cfg);
    }
    /* BCM_LOG(INFO, drv_gsu_log_id, "drv_gsu_set_pck_overhead: GSU[%2d].pck_overhead[%1d] = %4d\n", gsu_idx, idx, pck_overhead); */
    return rc;
}

int drv_gsu_get_pck_overhead(int gsu_idx, int8_t *pck_overhead, uint8_t idx)
{
    bcmos_errno      rc        = BCM_ERR_OK;
    gsu_reg_misc_cfg misc_cfg;
    uint8_t          cfg_pck_overhead;
    int              nb_bits   = 6;
    uint8_t          sign_mask = (1 << (nb_bits-1));
    uint8_t          mant_mask = (1 << (nb_bits-1)) - 1;

    rc = ag_drv_gsu_reg_misc_cfg_get(gsu_idx, &misc_cfg);

    if (!rc)
    {
        cfg_pck_overhead = (idx & 0x1) ? misc_cfg.cfg_pck_overhead_bytes_b : misc_cfg.cfg_pck_overhead_bytes_a;
        *pck_overhead    = (int8_t)((cfg_pck_overhead & mant_mask) - (cfg_pck_overhead & sign_mask));
    }
    /* BCM_LOG(INFO, drv_gsu_log_id, "drv_gsu_get_pck_overhead: GSU[%2d].pck_overhead[%1d] = %4d\n", gsu_idx, idx, *pck_overhead); */
    return rc;
}

void drv_gsu_set_input_info_entry(tm_input_info* input_info_ptr, uintptr_t addr, uint32_t offset, int action)
{
    gsu_input_info_t input_info = {};

    if (action != TM_OBJECT_RESET)
    {
        input_info.dwrr_counter   = input_info_ptr->dwrr_delta_inc;
        input_info.dwrr_delta_inc = input_info_ptr->dwrr_delta_inc;
        input_info.queue_index    = (input_info_ptr->object_idx & TM_INPUT_INFO_SCHEDULER) ? 0 : (input_info_ptr->object_idx & TM_INPUT_INFO_IDX_MASK);
    }

    {
        uintptr_t device_addr    = addr+offset*sizeof(gsu_input_info_t);
        uint8_t* data_addr      = (uint8_t*) &input_info;
        uint32_t size           = sizeof(input_info);

        if (action == TM_OBJECT_MODIFY)
        {
            device_addr += (uint8_t*)&input_info.config-(uint8_t*)&input_info;
            data_addr    = (uint8_t*) &input_info.config;
            size         = sizeof(input_info.config);
        }
       _write_to_hw_32bit(device_addr, (uint32_t*) data_addr, size>>2);
    }
}

#ifndef ONU
static void _print_cir_eir_cfg(bcmcli_session *sess, cir_config_t *cir_cfg, eir_config_t *eir_cfg)
{
    bcmcli_print(sess, "cir_cfg\n");
    bcmcli_print(sess, " own_sch_info_addr   %u\n", cir_cfg->own_sch_info_addr);
    bcmcli_print(sess, " rl_enable           %u\n", cir_cfg->rl_enable);
    bcmcli_print(sess, " pkt_shaping         %u\n", cir_cfg->pkt_shaping);
    bcmcli_print(sess, " rl_delta_inc        %u\n", cir_cfg->rl_delta_inc);
    bcmcli_print(sess, " max_rl_val          %u\n", cir_cfg->max_rl_val);
    bcmcli_print(sess, " pkt_ovh_profile     %u\n", cir_cfg->pkt_ovh_profile);
    bcmcli_print(sess, " next_input_id       %u\n", cir_cfg->next_input_id);
    bcmcli_print(sess, " dwrr0_offset        %u\n", cir_cfg->dwrr0_offset);
    bcmcli_print(sess, " dwrr0_enabled       %u\n", cir_cfg->dwrr0_enabled);

    bcmcli_print(sess, "eir_cfg\n");
    bcmcli_print(sess, " own_sch_info_addr   %u\n", eir_cfg->own_sch_info_addr);
    bcmcli_print(sess, " rl_enable           %u\n", eir_cfg->rl_enable);
    bcmcli_print(sess, " cir_eir_coupling    %u\n", eir_cfg->cir_eir_coupling);
    bcmcli_print(sess, " rl_delta_inc        %u\n", eir_cfg->rl_delta_inc);
    bcmcli_print(sess, " max_rl_val          %u\n", eir_cfg->max_rl_val);
    bcmcli_print(sess, " next_input_id       %u\n", eir_cfg->next_input_id);
    bcmcli_print(sess, " dwrr1_offset        %u\n", eir_cfg->dwrr1_offset);
    bcmcli_print(sess, " dwrr1_enabled       %u\n", eir_cfg->dwrr1_enabled);
}

static void _print_common_node_cfg_t(bcmcli_session *sess, gsu_common_node_cfg_t *common_node_cfg)
{
    bcmcli_print(sess, "common_node_cfg\n");
    bcmcli_print(sess, " next_node_ptr       %u\n", common_node_cfg->next_node_ptr);
    bcmcli_print(sess, " node_type           %u\n", common_node_cfg->node_type);
    bcmcli_print(sess, " q_info_base_addr    %u\n", common_node_cfg->q_info_base_addr);
    bcmcli_print(sess, " last_node           %u\n", common_node_cfg->last_node);
    bcmcli_print(sess, " cir_rl_exp          %u\n", common_node_cfg->cir_rl_exp);
    bcmcli_print(sess, " eir_rl_exp          %u\n", common_node_cfg->eir_rl_exp);
    bcmcli_print(sess, " hp_num              %u\n", common_node_cfg->hp_num);
}

static void _print_common_node_cfg_regular_t(bcmcli_session *sess, gsu_common_node_cfg_regular_t *gsu_common_node_cfg_regular)
{
    _print_common_node_cfg_t(sess, (gsu_common_node_cfg_t*) gsu_common_node_cfg_regular);
    bcmcli_print(sess, "common_node_cfg_regular\n");
    bcmcli_print(sess, " sp1_enabled         %u\n", gsu_common_node_cfg_regular->sp1_enabled);
    bcmcli_print(sess, " sp1_offset          %u\n", gsu_common_node_cfg_regular->sp1_offset);
    bcmcli_print(sess, " next_input_info_ptr %u\n", gsu_common_node_cfg_regular->next_input_info_ptr);
}

static void _print_queue_rl_input_info_arrays(bcmcli_session *sess, uint8_t *input_is_node, uint32_t size_input_is_node, uint8_t *rl_input_enable, uint32_t size_rl_input_enable, uint16_t *unpacked_input_info_ptrs, uint32_t size_unpacked_input_info_ptrs)
{
    uint32_t i;
    bcmcli_print(sess, "input_is_node\n");
    for (i = 0; i < size_input_is_node; i++)
        bcmcli_print(sess, " [%u]  0x%x\n", i, input_is_node[i]);
    bcmcli_print(sess, "rl_input_enable\n");
    for (i = 0; i < size_rl_input_enable; i++)
        bcmcli_print(sess, " [%u] 0x%x\n", i, rl_input_enable[i]);
    if (unpacked_input_info_ptrs)
    {
        bcmcli_print(sess, "unpacked_input_info_ptrs\n");
        for (i = 0; i < size_unpacked_input_info_ptrs; i++)
            bcmcli_print(sess, " [%u] 0x%x\n", i, unpacked_input_info_ptrs[i]);
    }
}

static void _print_occupancy_rl_status_arrays(bcmcli_session *sess, uint8_t *occupancy_vector, uint32_t size_occupancy_vector, uint8_t *rl_status, uint32_t size_rl_status)
{
    uint32_t i;
    bcmcli_print(sess, "occupancy_vector\n");
    for (i = 0; i < size_occupancy_vector; i++)
        bcmcli_print(sess, " [%u]  0x%x\n", i, occupancy_vector[i]);
    bcmcli_print(sess, "rl_status\n");
    for (i = 0; i < size_rl_status; i++)
        bcmcli_print(sess, " [%u]  0x%x\n", i, rl_status[i]);
}

static void _print_common_node_status_common(bcmcli_session *sess, gsu_common_node_status_t *gsu_common_node_status)
{
    bcmcli_print(sess, "common_node_status\n");
    bcmcli_print(sess, " cir_rl_counter      %u\n", gsu_common_node_status->cir_rl_counter);
    bcmcli_print(sess, " eir_rl_counter      %u\n", gsu_common_node_status->eir_rl_counter);
    bcmcli_print(sess, " cir_rl_status       %u\n", gsu_common_node_status->cir_rl_status);
    bcmcli_print(sess, " eir_rl_status       %u\n", gsu_common_node_status->eir_rl_status);
    bcmcli_print(sess, " selected_output     %u\n", gsu_common_node_status->selected_output);
    bcmcli_print(sess, " current_input_sel   %u\n", gsu_common_node_status->current_input_sel);
    bcmcli_print(sess, " cir_neg_rl          %u\n", gsu_common_node_status->cir_neg_rl);
    bcmcli_print(sess, " eir_neg_rl          %u\n", gsu_common_node_status->eir_neg_rl);
}

static void _print_common_node_status(bcmcli_session *sess, gsu_common_node_status_t *gsu_common_node_status)
{
    _print_common_node_status_common(sess, gsu_common_node_status);
    bcmcli_print(sess, "node_status_regular_wide_ultrawide\n");
    bcmcli_print(sess, " current_dwrr_0_sel  %u\n", gsu_common_node_status->current_dwrr_0_sel);
    bcmcli_print(sess, " current_dwrr_1_sel  %u\n", gsu_common_node_status->current_dwrr_1_sel);
}

static void _print_common_node_status_reduced(bcmcli_session *sess, gsu_common_node_status_reduced_t *gsu_common_node_status_reduced)
{
    _print_common_node_status_common(sess, (gsu_common_node_status_t*) gsu_common_node_status_reduced);
    bcmcli_print(sess, "node_status_reduced\n");
    bcmcli_print(sess, " occupancy_vector    %u\n", gsu_common_node_status_reduced->occupancy_vector);
}

void drv_gsu_print_sched_context_entry(bcmcli_session *sess, uintptr_t base_addr, uint32_t offset, int type)
{
    gsu_context_ultra_wide_t context_ultrawide = {}; /* provision largest struct */
    uint8_t *data_addr = (uint8_t*) &context_ultrawide;
    uint32_t size = sizeof(context_ultrawide);

    drv_gsu_get_mem_entry(base_addr, offset*GSU_SCHED_CONTEXT_UNIT_SIZE, size, data_addr);

    switch (type)
    {
        case REDUCED_NODE: ;
            gsu_context_reduced_t *context_reduced = (gsu_context_reduced_t*) data_addr;
            _print_common_node_cfg_t(sess, &context_reduced->common_node_cfg);
            _print_cir_eir_cfg(sess, &context_reduced->cir_cfg, &context_reduced->eir_cfg);
            _print_common_node_status_reduced(sess, &context_reduced->common_node_status);
            break;
        case REGULAR_NODE: ;
            gsu_context_regular_t *context_regular = (gsu_context_regular_t*) data_addr;
            _print_common_node_cfg_regular_t(sess, &context_regular->common_node_cfg);
            _print_cir_eir_cfg(sess, &context_regular->cir_cfg, &context_regular->eir_cfg);
            _print_queue_rl_input_info_arrays(sess, context_regular->input_is_node, BCM_SIZEOFARRAY(context_regular->input_is_node), context_regular->rl_input_enable, BCM_SIZEOFARRAY(context_regular->rl_input_enable), NULL, 0);
            _print_common_node_status(sess, &context_regular->common_node_status);
            _print_occupancy_rl_status_arrays(sess, context_regular->occupancy_vector, BCM_SIZEOFARRAY(context_regular->occupancy_vector), context_regular->rl_status, BCM_SIZEOFARRAY(context_regular->rl_status));
            break;
        case WIDE_NODE: ;
            gsu_context_wide_t *context_wide = (gsu_context_wide_t*) data_addr;
            _print_common_node_cfg_t(sess, &context_wide->common_node_cfg);
            _print_cir_eir_cfg(sess, &context_wide->cir_cfg, &context_wide->eir_cfg);
            _print_queue_rl_input_info_arrays(sess, context_wide->input_is_node, BCM_SIZEOFARRAY(context_wide->input_is_node), context_wide->rl_input_enable, BCM_SIZEOFARRAY(context_wide->rl_input_enable), context_wide->unpacked_input_info_ptrs, BCM_SIZEOFARRAY(context_wide->unpacked_input_info_ptrs));
            _print_common_node_status(sess, &context_wide->common_node_status);
            _print_occupancy_rl_status_arrays(sess, context_wide->occupancy_vector, BCM_SIZEOFARRAY(context_wide->occupancy_vector), context_wide->rl_status, BCM_SIZEOFARRAY(context_wide->rl_status));
            break;
        case ULTRAWIDE_NODE: ;
            gsu_context_ultra_wide_t *context_ultra_wide = (gsu_context_ultra_wide_t*) data_addr;
            _print_common_node_cfg_t(sess, &context_ultra_wide->common_node_cfg);
            _print_cir_eir_cfg(sess, &context_ultra_wide->cir_cfg, &context_ultra_wide->eir_cfg);
            _print_queue_rl_input_info_arrays(sess, context_ultra_wide->input_is_node, BCM_SIZEOFARRAY(context_ultra_wide->input_is_node), context_ultra_wide->rl_input_enable, BCM_SIZEOFARRAY(context_ultra_wide->rl_input_enable), context_ultra_wide->unpacked_input_info_ptrs, BCM_SIZEOFARRAY(context_ultra_wide->unpacked_input_info_ptrs));
            _print_common_node_status(sess, &context_ultra_wide->common_node_status);
            _print_occupancy_rl_status_arrays(sess, context_ultra_wide->occupancy_vector, BCM_SIZEOFARRAY(context_ultra_wide->occupancy_vector), context_ultra_wide->rl_status, BCM_SIZEOFARRAY(context_ultra_wide->rl_status));
            break;
        default:
            break;
    }
}

void drv_gsu_print_node_mask_entry(bcmcli_session *sess, uintptr_t base_addr, uint32_t offset)
{
    uint32_t node_mask;

    drv_gsu_get_mem_entry(base_addr, (offset>>2)<<2, sizeof(uint32_t), (uint8_t*) &node_mask);

    bcmcli_print(sess, "node mask at offset %u (requested %u) 0x%8x\n", (offset>>2)<<2, offset, node_mask);
}

void drv_gsu_print_queue_data_entry(bcmcli_session *sess, uintptr_t base_addr, uint32_t offset)
{
    gsu_queue_data_t queue_data = {};
    uint8_t *data_addr = (uint8_t*) &queue_data;
    uint32_t size = sizeof(queue_data);

    drv_gsu_get_mem_entry(base_addr, offset*size, size, data_addr);

    bcmcli_print(sess, "queue_data state\n");
    bcmcli_print(sess, " rl_counter          %u\n", queue_data.rl_counter);
    bcmcli_print(sess, " next_pd_to_transmit %u\n", queue_data.next_pd_to_transmit);
    bcmcli_print(sess, " num_of_valid_pds    %u\n", queue_data.num_of_valid_pds);
    bcmcli_print(sess, "queue_data config\n");
    bcmcli_print(sess, " rl_delta_inc        %u\n", queue_data.rl_delta_inc);
    bcmcli_print(sess, " max_rl_val          %u\n", queue_data.max_rl_val);
    bcmcli_print(sess, " rl_enabled          %u\n", queue_data.rl_enabled);
    bcmcli_print(sess, " rl_counter_exp      %u\n", queue_data.rl_counter_exp);
    bcmcli_print(sess, " aqm_enable          %u\n", queue_data.aqm_enable);
    bcmcli_print(sess, " port_ix             %u\n", queue_data.port_ix);
    bcmcli_print(sess, " node_id             %u\n", queue_data.node_id);
}

void drv_gsu_print_input_info_entry(bcmcli_session *sess, uintptr_t base_addr, uint32_t offset)
{
    gsu_input_info_t input_info = {};
    uint8_t *data_addr = (uint8_t*) &input_info;
    uint32_t size = sizeof(input_info);

    drv_gsu_get_mem_entry(base_addr, offset*size, size, data_addr);

    bcmcli_print(sess, "input_info\n");
    bcmcli_print(sess, " dwrr_counter        %u\n", input_info.dwrr_counter);
    bcmcli_print(sess, " dwrr_delta_inc      %u\n", input_info.dwrr_delta_inc);
    bcmcli_print(sess, " queue_index         %u\n", input_info.queue_index);
}
#endif

uintptr_t drv_gsu_get_input_info_memory_address(uint8_t egress_idx, bcmos_bool is_ds, uintptr_t element_index)
{
    element_index = element_index + (GSU_INPUT_INFO_SPACE_BETWEEN_GSU - GSU_INPUT_INFO_US_SIZE_PER_GSU/sizeof(gsu_input_info_t)) * (element_index/(GSU_INPUT_INFO_US_SIZE_PER_GSU/sizeof(gsu_input_info_t)));
    return (RU_BLK_ADDR(GSU_MEM, GSU_MEM_IDX(egress_idx, is_ds)) + GSU_MEM_INPUT_INFO_ENTRY_REG.addr[0] + element_index*sizeof(gsu_input_info_t));
}

uintptr_t drv_gsu_get_queue_data_memory_address(uint8_t egress_idx, bcmos_bool is_ds, uintptr_t element_index)
{
    element_index = element_index + (GSU_QUEUE_SPACE_BETWEEN_GSU-GSU_MAX_QUEUES)*(element_index/GSU_MAX_QUEUES);
    return (RU_BLK_ADDR(GSU_MEM, GSU_MEM_IDX(egress_idx, is_ds)) + GSU_MEM_QUEUE_DATA_ENTRY_REG.addr[0] + element_index*sizeof(gsu_queue_data_t));
}

uintptr_t drv_gsu_get_sched_context_memory_address(uint8_t egress_idx, bcmos_bool is_ds, uintptr_t element_index)
{
    element_index = element_index + (GSU_CONTEXT_SPACE_BETWEEN_GSU - GSU_CONTEXT_US_SIZE_PER_GSU/GSU_SCHED_CONTEXT_UNIT_SIZE) * (element_index/(GSU_CONTEXT_US_SIZE_PER_GSU/GSU_SCHED_CONTEXT_UNIT_SIZE));
    return (RU_BLK_ADDR(GSU_MEM, GSU_MEM_IDX(egress_idx, is_ds)) + GSU_MEM_CONTEXT_DATA_ENTRY_REG.addr[0]) + element_index*GSU_SCHED_CONTEXT_UNIT_SIZE;
}

uintptr_t drv_gsu_get_node_mask_memory_address(uint8_t egress_idx, bcmos_bool is_ds, uintptr_t element_index)
{
    element_index = element_index + (GSU_MASK_SPACE_BETWEEN_GSU - GSU_NODE_MASK_DS_SIZE_PER_GSU) * (element_index/GSU_NODE_MASK_DS_SIZE_PER_GSU);
    return (RU_BLK_ADDR(GSU_MEM, GSU_MEM_IDX(egress_idx, is_ds)) + GSU_MEM_NODE_MASK_VECTOR_ENTRY_REG.addr[0] + element_index); 
}
