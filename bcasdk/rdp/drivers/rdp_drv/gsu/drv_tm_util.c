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

#include "drv_tm_util.h"
#include "drv_tm_tree.h"
#include "drv_tm_sched.h"
#include "drv_tm_queue.h"
#include "rdp_drv_gsu.h"
#ifndef ONU
#include "drv_tm_runner.h"
#include "bcm68660_gsu_reg.h"
#include "rdd_init.h"
#if defined(GSU_FREEZE_DBG) || defined(SIMULATION_BUILD)
#include "sim_support.h"
#endif
#endif

/* #define DBG_MOD_LIST */
/* #define DBG_MOD_LIST_APPLY */
/* #define HW_ACTION_DBG */
#ifdef BCM6866_A0
#define A0_FREEZE_WORKAROUND
#endif
#define FREEZE_ACKNOWLEDGE

extern uint8_t                  sched_segment_size[NB_SCHED_SEG_TYPE];
extern uint8_t                  queue_segment_size[NB_QUEUE_SEG_TYPE];
extern dev_log_id               drv_tm_util_log_id;
extern tm_object_list_ressource object_list_ressource;
extern bdmf_fastlock            object_list_lock;

#define NB_FREE_SEGMENT_MAX     MAX(NB_SCHED_SEG_TYPE,NB_QUEUE_SEG_TYPE)

static int         _tm_util_update_object_and_action(tm_tree *tree_phy, bcmolt_vport_id_e vport_id_end, void *object, int object_type, uint16_t idx_hw, int implicit_obj, int action, tm_shared_params *shared_params);
static bcmos_errno _tm_util_object_list_revert_to_int(tm_tree *tree, tm_object_list *object_list);
static bcmos_errno _tm_util_object_list_apply_to_hw  (tm_tree *tree, tm_object_list *object_list);

uint8_t tm_util_dec_to_log2(uint32_t x)
{
    uint8_t n = 0;

    while ((n < 32) && ((1 << n) < x))
        n++;

    return n;
}

bcmos_errno tm_util_trigger_gsu_freeze(uint16_t gsu_idx, bcmolt_vport_id_e vport_id, uint16_t node_id)
{
    bcmos_errno rc              = BCM_ERR_OK;
#ifdef FREEZE_ACKNOWLEDGE
    bcmos_bool  gsu_active      = BCMOS_TRUE;
    int         timeout         = 0;
#endif
#ifdef A0_FREEZE_WORKAROUND
    uint32_t    tm_rnr_idx      = gsu_idx >> 2;
    uint32_t    local_gsu_idx   = gsu_idx &  0x3;
    uint32_t    response_ptr    = 0;
    DRIVER_SERVICE_REQUEST_STRUCT response;

#if defined(GSU_FREEZE_DBG) || defined(SIMULATION_BUILD)
    uint64_t entry_time0 = sim_platform_sim_timestamp64(); /* in us */
#ifdef SIMULATION_BUILD
    if (entry_time0 == 0)       /* If condition met (entry_time0=0), it means that the systemC is not yet started ==> Do not wait for answer */
    {
        BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "Posting a driver service request to TM Runner %d: Freeze GSU %d - Cancelled as runner not yet started\n", tm_rnr_idx, local_gsu_idx);
        return BCM_ERR_OK;
    }
#endif
#endif

    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "TM Runner %2d - GSU %2d : Freeze   HW\n", tm_rnr_idx, local_gsu_idx);

    DRIVER_SERVICE_REQUEST_STRUCT request_info;
    request_info.dword_64[0]                    = 0;
    request_info.driver_service_freeze.cmd      = DRIVER_SERVICE_TYPE_FREEZE;
    request_info.driver_service_freeze.gsu_idx  = local_gsu_idx;

    rc = tm_runner_write_driver_service_request(tm_rnr_idx, request_info, &response_ptr);
    
    response.dword_64[0] = 0;

    while (response.driver_service_freeze.ready_to_freeze == 0)
    {
        response = tm_runner_read_driver_service_response(tm_rnr_idx, response_ptr);
    }

#ifdef GSU_FREEZE_DBG
    uint64_t entry_time1 = sim_platform_sim_timestamp64(); /* in us */
    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "TM Runner %2d - GSU %2d : Runner ready to freeze (waited %ld us) -> Freeze now and release runner! - time = %ld us\n", tm_rnr_idx, local_gsu_idx, entry_time1 - entry_time0, entry_time1);
#endif
#else
    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "TM Runner %2d - GSU %2d : Freeze   HW\n", gsu_idx >> 2, gsu_idx & 0x3);
#endif

    /* Freeze gsu */
    ag_drv_gsu_reg_pause_cfg_set(gsu_idx, 1 /* pause */, 0, 0);

#ifdef FREEZE_ACKNOWLEDGE
    /* Wait for the GSU to be inactive */
    ag_drv_gsu_reg_gsu_status_get(gsu_idx, &gsu_active);
    while (gsu_active && (timeout < 1000))
    {
        BCM_HW_USLEEP(1);      /* Wait 1 us */
        timeout += 1;
        ag_drv_gsu_reg_gsu_status_get(gsu_idx, &gsu_active);
    }
    if (gsu_active)
    {
        bcmcli_print(NULL, "TM Runner %2d - GSU %2d : GSU still active after %d us - ALARM\n", gsu_idx >> 2, gsu_idx & 0x3, timeout);
        assert(0);
    }
#endif
    
#ifdef A0_FREEZE_WORKAROUND
    response.driver_service_freeze.ready_to_freeze = 0;         /* unblock runner */
    tm_runner_write_driver_service_feedback(tm_rnr_idx, response, response_ptr);
#endif

#ifdef GENERIC_SCHEDULER_V2_DBG
#if 0
    /* Print <node_id> scheduler after freeze if requested */
    if (node_id != NO_DATA)
        tm_tree_print_sched_context(NULL, vport_id, 10, node_id);
#endif
#endif

    return rc;
}

bcmos_errno tm_util_trigger_gsu_unfreeze(uint16_t gsu_idx, bcmolt_vport_id_e vport_id, uint16_t node_id)
{
#ifdef FREEZE_ACKNOWLEDGE
    bcmos_bool  gsu_active      = BCMOS_FALSE;
    int         timeout         = 0;
#endif
#ifdef GENERIC_SCHEDULER_V2_DBG
#if 0
    /* Print <node_id> scheduler before unfreeze if requested */
    if (node_id != NO_DATA)
        tm_tree_print_sched_context(NULL, vport_id, 20, node_id);
#endif
#endif

    ag_drv_gsu_reg_pause_cfg_set(gsu_idx, 0 /* unfreeze */, 0, 0);
    
#ifdef FREEZE_ACKNOWLEDGE
    /* Wait for the GSU to be active */
    ag_drv_gsu_reg_gsu_status_get(gsu_idx, &gsu_active);
    while (!gsu_active && (timeout < 1000))
    {
        BCM_HW_USLEEP(1);      /* Wait 1 us */
        timeout += 1;
        ag_drv_gsu_reg_gsu_status_get(gsu_idx, &gsu_active);
    }
    if (!gsu_active)
    {
        bcmcli_print(NULL, "TM Runner %2d - GSU %2d : GSU still inactive after %d us - ALARM\n", gsu_idx >> 2, gsu_idx & 0x3, timeout);
        assert(0);
    }
#endif

    /* Re-enable timer to trigger tasks */
    rdd_enable_timer_tasks(gsu_idx, 1);

#ifdef GSU_FREEZE_DBG
    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "TM Runner %2d - GSU %2d : Unfreeze HW - time = %ld us\n", gsu_idx >> 2, gsu_idx & 0x3, sim_platform_sim_timestamp64());
#else
    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "TM Runner %2d - GSU %2d : Unfreeze HW\n", gsu_idx >> 2, gsu_idx & 0x3);
#endif

    return BCM_ERR_OK;
}

bcmos_errno tm_util_object_list_assign(tm_tree *tree)
{
    int           idx = 0;
    unsigned long flags;

    bdmf_fastlock_lock_irq(&object_list_lock, flags);

    while (object_list_ressource.allocated & (1 << idx))
        idx++;

    if ((idx >= object_list_ressource.nb) || (tree->int_object_list != NULL) || (tree->hw_object_list != NULL))
    {
        bdmf_fastlock_unlock_irq(&object_list_lock, flags);
        /*BCM_LOG_TM_DBG(DEV_LOG_LEVEL_ERROR, drv_tm_util_log_id, "tm_util_object_list_assign : tree[vport_id = %3d].[int_object_list:hw_object_list] = [ 0x%8x 0x%8x ] - allocated = 0x%1x - ALARM impossibility to assign object_list\n",*/
        bcmcli_print(NULL, "tm_util_object_list_assign : tree[vport_id = %3d].[int_object_list:hw_object_list] = [ 0x%8x 0x%8x ] - allocated = 0x%1x - ALARM impossibility to assign object_list\n",
            tree->vport_id, (tree->int_object_list ? (uint32_t)((uint64_t)tree->int_object_list & 0xFFFFFFFF) : 0), (tree->hw_object_list ? (uint32_t)((uint64_t)tree->hw_object_list & 0xFFFFFFFF) : 0), object_list_ressource.allocated);
        assert(0);
        return BCM_ERR_INTERNAL;
    }
    tree->int_object_list = &object_list_ressource.int_object_list[idx];
    tree->hw_object_list  = &object_list_ressource.hw_object_list[idx];

    /* Reset Object lists */
    memset(tree->int_object_list, 0, sizeof(tm_object_list));
    memset(tree->hw_object_list , 0, sizeof(tm_object_list));

    object_list_ressource.allocated |= (1 << idx);

    bdmf_fastlock_unlock_irq(&object_list_lock, flags);

#if 0
    /*BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_util_object_list_assign : tree[vport_id = %3d].[int_object_list:hw_object_list][idx=%1d] = [ 0x%8x 0x%8x ] - allocated = 0x%1x\n",*/
    bcmcli_print(NULL, "tm_util_object_list_assign : tree[vport_id = %3d].[int_object_list:hw_object_list][idx=%1d] = [ 0x%8x 0x%8x ] - allocated = 0x%1x\n",
        tree->vport_id, idx, (tree->int_object_list ? (uint32_t)((uint64_t)tree->int_object_list & 0xFFFFFFFF) : 0), (tree->hw_object_list ? (uint32_t)((uint64_t)tree->hw_object_list & 0xFFFFFFFF) : 0), object_list_ressource.allocated);
#endif

    return BCM_ERR_OK;
}

bcmos_errno tm_util_object_list_release(tm_tree *tree)
{
    int           idx = 0;
    unsigned long flags;

    bdmf_fastlock_lock_irq(&object_list_lock, flags);

    if ((tree->int_object_list == NULL) || (tree->hw_object_list == NULL))
    {
        bdmf_fastlock_unlock_irq(&object_list_lock, flags);
        /*BCM_LOG_TM_DBG(DEV_LOG_LEVEL_ERROR, drv_tm_util_log_id, "tm_util_object_list_release: tree[vport_id = %3d].[int_object_list:hw_object_list] = [ 0x%8x 0x%8x ] - allocated = %1x - ALARM incoherency in object_list assignment\n",*/
        bcmcli_print(NULL, "tm_util_object_list_release: tree[vport_id = %3d].[int_object_list:hw_object_list] = [ 0x%8x 0x%8x ] - allocated = %1x - ALARM incoherency in object_list assignment\n",
            tree->vport_id, (tree->int_object_list ? (uint32_t)((uint64_t)tree->int_object_list & 0xFFFFFFFF) : 0), (tree->hw_object_list ? (uint32_t)((uint64_t)tree->hw_object_list & 0xFFFFFFFF) : 0), object_list_ressource.allocated);
        assert(0);
        return BCM_ERR_INTERNAL;
    }

    while ((idx < object_list_ressource.nb) && (tree->int_object_list != &object_list_ressource.int_object_list[idx]))
        idx++;

    if ((idx >= object_list_ressource.nb) || ((object_list_ressource.allocated & (1 << idx)) == 0))
    {
        bdmf_fastlock_unlock_irq(&object_list_lock, flags);
        /*BCM_LOG_TM_DBG(DEV_LOG_LEVEL_ERROR, drv_tm_util_log_id, "tm_util_object_list_release: tree[vport_id = %3d].[int_object_list:hw_object_list] = [ 0x%8x 0x%8x ] - allocated = %1x idx = %1d - ALARM incoherency in object_list assignment\n",*/
        bcmcli_print(NULL, "tm_util_object_list_release: tree[vport_id = %3d].[int_object_list:hw_object_list] = [ 0x%8x 0x%8x ] - allocated = %1x idx = %1d - ALARM incoherency in object_list assignment\n",
            tree->vport_id, (tree->int_object_list ? (uint32_t)((uint64_t)tree->int_object_list & 0xFFFFFFFF) : 0), (tree->hw_object_list ? (uint32_t)((uint64_t)tree->hw_object_list & 0xFFFFFFFF) : 0), object_list_ressource.allocated, idx);
        assert(0);
        return BCM_ERR_INTERNAL;
    }

    object_list_ressource.allocated &= ~(1 << idx);

#if 0
    /*BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_util_object_list_release: tree[vport_id = %3d].[int_object_list:hw_object_list][idx=%1d] = [ 0x%8x 0x%8x ] - allocated = 0x%1x\n",*/
    bcmcli_print(NULL, "tm_util_object_list_release: tree[vport_id = %3d].[int_object_list:hw_object_list][idx=%1d] = [ 0x%8x 0x%8x ] - allocated = 0x%1x\n",
        tree->vport_id, idx, (tree->int_object_list ? (uint32_t)((uint64_t)tree->int_object_list & 0xFFFFFFFF) : 0), (tree->hw_object_list ? (uint32_t)((uint64_t)tree->hw_object_list & 0xFFFFFFFF) : 0), object_list_ressource.allocated);
#endif

    tree->int_object_list = NULL;
    tree->hw_object_list  = NULL;

    bdmf_fastlock_unlock_irq(&object_list_lock, flags);

    return BCM_ERR_OK;
}

tm_object_list *tm_util_object_list_get(tm_tree *tree, int index)
{
    tm_object_list *object_list = (index == OBJECT_LIST_INTERNAL) ? tree->int_object_list : tree->hw_object_list;

    if (object_list == NULL)
    {
        /*BCM_LOG_TM_DBG(DEV_LOG_LEVEL_ERROR, drv_tm_util_log_id, "tm_util_object_list_get    : tree[vport_id = %3d].[object_list[%1d]] = NULL - ALARM no list assigned\n", tree->vport_id, index);*/
        bcmcli_print(NULL, "tm_util_object_list_get    : tree[vport_id = %3d].[object_list[%1d]] = NULL - ALARM no list assigned\n", tree->vport_id, index);
        assert(0);
    }

    return object_list;
}

void tm_util_object_list_reset(tm_tree *tree, uint32_t hw_apply_order)
{
    /* First allocate object list to the tree */
    tm_util_object_list_assign(tree);

    tree->int_object_list->nb    = 0;
    tree->int_object_list->order = REVERSE_ORDER;
    tree->hw_object_list->nb     = 0;
    tree->hw_object_list->order  = hw_apply_order;
}

bcmos_errno tm_util_object_list_add_entry(tm_object_list *object_list, int type, int action, int idx, void *object_info)
{
    int                       nb_object     = object_list->nb;
    int                       nb_object_max = ((((type & TM_INTERNAL_OBJECT_DESC_TYPE_MASK) == TM_INTERNAL_OBJECT_SCHEDULER) || ((type & TM_INTERNAL_OBJECT_DESC_TYPE_MASK) == TM_INTERNAL_OBJECT_SCHEDULER_NO_MASK))
                                               && ((tm_sched_info*)object_info)->extra_input_info_ptr) ? TM_INTERNAL_OBJECT_NB_MAX-1 : TM_INTERNAL_OBJECT_NB_MAX;
    tm_object_desc           *object;
    tm_queue                 *queue;
    tm_input_info_segment    *inp_info_seg;
    tm_input_info_segment    *obj_inp_info_seg;
    tm_input_info_mem_change *input_info_mem_change;
    tm_input_info_hw_copy    *input_info_hw_copy;
    tm_sched_info            *sched_info;
    tm_occupancy_segment     *occupancy_segment;
#ifdef GENERIC_SCHEDULER_V2
    tm_sched_mod_info        *sched_mod_info;
#endif

#if 0
    if (nb_object == 0)
        BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ]  ---------------------------\n",
                       (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, type, action,idx);
    else
        BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ]\n",
                       (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, type, action,idx);
#endif

    if (nb_object >= nb_object_max)
    {
        BCM_LOG_TM_DBG(DEV_LOG_LEVEL_ERROR, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x   object#      = %2d >= %2d = nb_object_max  -  FATAL ALARM\n",
                       (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, nb_object_max);
        assert(0);
        return BCM_ERR_TOO_MANY;  /* Error - No place anymore in the list for the current object */
    }

    object         = &object_list->object[nb_object];
    object->type   = type;
    object->action = action;
    object->idx    = idx;

    type &= TM_INTERNAL_OBJECT_DESC_TYPE_MASK;

    switch (type)
    {
        case TM_INTERNAL_OBJECT_FREEZE_GSU:
#ifdef DBG_MOD_LIST
            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - GSU freeze\n",
                           (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, action, idx);
#endif
            memset(&object->object_info, 0, sizeof(tm_object_info));
            break;
        case TM_INTERNAL_OBJECT_UNFREEZE_GSU:
#ifdef DBG_MOD_LIST
            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - GSU unfreeze\n",
                           (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, action, idx);
#endif
            memset(&object->object_info, 0, sizeof(tm_object_info));
            break;
        case TM_INTERNAL_OBJECT_WAIT:
#ifdef DBG_MOD_LIST
            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - Wait\n",
                           (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, action, idx);
#endif
            memset(&object->object_info, 0, sizeof(tm_object_info));
            break;
        case TM_INTERNAL_OBJECT_PACKET_OVERHEAD:
#ifdef DBG_MOD_LIST
            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - pck_overhead[%1d] = %4d\n",
                           (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, action, idx, idx, *((int8_t*)object_info));
#endif
            memset(&object->object_info, 0, sizeof(tm_object_info));
            object->object_info.pck_overhead = *((int8_t*)object_info);
            break;
        case TM_INTERNAL_OBJECT_QUEUEDATA:
            queue = (tm_queue*)object_info;
#ifdef DBG_MOD_LIST
            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - db_queueId = 0x%5x\n",
                           (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, action, idx, queue->db_queueId);
#endif
            memcpy(&object->object_info, queue, sizeof(tm_queue));
            break;
        case TM_INTERNAL_OBJECT_QM0_QUEUE_MEM_STATUS:
        case TM_INTERNAL_OBJECT_QM1_QUEUE_MEM_STATUS:
        case TM_INTERNAL_OBJECT_SCHEDULER_MEM_STATUS:
            occupancy_segment = (tm_occupancy_segment*)object_info;
#ifdef DBG_MOD_LIST
            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - occup[nbW:w0:w1] = [ %1d : 0x%8x : 0x%8x ]\n",
                           (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, action, idx, occupancy_segment->nb_word, occupancy_segment->occupancy[0], occupancy_segment->occupancy[1]);
#endif
            memcpy(&object->object_info, occupancy_segment, sizeof(tm_occupancy_segment));
            break;
        case TM_INTERNAL_OBJECT_SCHEDULER:
        case TM_INTERNAL_OBJECT_SCHEDULER_MASK:
        case TM_INTERNAL_OBJECT_SCHEDULER_NO_MASK:
            sched_info = (tm_sched_info*)object_info;
#ifdef DBG_MOD_LIST
            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - [node_id] = [ %4d ]\n",
                           (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, action, idx, sched_info->node.nodeId);
#endif
            memcpy(&object->object_info, sched_info, sizeof(tm_sched_info));
            if (((type == TM_INTERNAL_OBJECT_SCHEDULER) || (type == TM_INTERNAL_OBJECT_SCHEDULER_NO_MASK)) && (sched_info->extra_input_info_ptr))
            {
                /* A second object has to be added for extra_input_info_ptr pointers */
                nb_object++;
                object++;
                object->type   = TM_INTERNAL_OBJECT_INPUTINFO_PTR;
                object->action = 0;       /* Not applicable */
                object->idx    = 0;       /* Not applicable */
#ifdef DBG_MOD_LIST
                BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - [&extra_input_info_ptr] = [ 0x%8x ]\n",
                               (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, object->action, object->idx, (uint32_t)((uint64_t)sched_info->extra_input_info_ptr&0xFFFFFFFF));
#endif
                memcpy(&object->object_info, sched_info->extra_input_info_ptr, (sched_info->node_type==WIDE_NODE) ? (16*2) : (32*2));
            }
            break;
#ifdef GENERIC_SCHEDULER_V2
        case TM_INTERNAL_OBJECT_SCHEDULER_SWAP_CONTEXT:
            sched_mod_info = (tm_sched_mod_info*)object_info;
#ifdef DBG_MOD_LIST
            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - [node_id] = [ %4d ]\n",
                           (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, action, idx, sched_mod_info->src_node.nodeId);
#endif
            memcpy(&object->object_info, sched_mod_info, sizeof(tm_sched_mod_info));
            break;
#endif
        case TM_INTERNAL_OBJECT_INPUTINFO:
            inp_info_seg     = (tm_input_info_segment*)object_info;
            obj_inp_info_seg = (tm_input_info_segment*)&object->object_info;

            obj_inp_info_seg->nb                  = inp_info_seg->nb;
            obj_inp_info_seg->hw_apply_bitmap     = inp_info_seg->hw_apply_bitmap;
            obj_inp_info_seg->implicit_obj_bitmap = inp_info_seg->implicit_obj_bitmap;
            obj_inp_info_seg->input_info_ptr      = obj_inp_info_seg->input_info;
            memcpy(obj_inp_info_seg->input_info_ptr, inp_info_seg->input_info_ptr, inp_info_seg->nb*sizeof(tm_input_info));
#ifdef DBG_MOD_LIST
            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - [nb:obj_idx] = [ %2d %1x|%5d ]\n",
                    (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, action, idx, inp_info_seg->nb, ((inp_info_seg->input_info_ptr->object_idx>>14)&0x3),(inp_info_seg->input_info_ptr->object_idx&TM_INPUT_INFO_IDX_MASK));
#endif
            break;
        case TM_INTERNAL_OBJECT_INPUTINFO_HW_COPY:
            input_info_hw_copy = (tm_input_info_hw_copy*)object_info;
#ifdef DBG_MOD_LIST
            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - input_info copy ptr[src->dst] = [ %5d -> %5d ]\n",
                           (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, action, idx, input_info_hw_copy->src_inp_info_ptr, input_info_hw_copy->dst_inp_info_ptr);
#endif
            memcpy(&object->object_info, input_info_hw_copy, sizeof(tm_input_info_hw_copy));
            break;
        case TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS:
            input_info_mem_change = (tm_input_info_mem_change*)object_info;
            idx                   = input_info_mem_change->nb_change;
#ifdef DBG_MOD_LIST
            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - inp4status[#mod]            = [ %2d ]\n",
                           (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, action, idx, input_info_mem_change->nb_change);
#if 0
            tm_input_info_mem_state  *mem_state = input_info_mem_change->mem_state;
            int                       i;
            for (i = 0; i < idx; i++)
            {
                BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - inp4status[#mod:off0:data0] = [ %2d : %4d : 0x%2x ] - ext_ptr[idx:ptr:occu] = [ %5d : %5d : 0x%8x %8x ]\n",
                               (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, action, idx, input_info_mem_change->nb_change, mem_state[i].mem_segment.offset, mem_state[i].mem_segment.data[0],
                               mem_state[i].extra_ptr_state.inp_info_ptr_idx, mem_state[i].extra_ptr_state.inp_info_ptr, (uint32_t)(((uint64_t)mem_state[i].extra_ptr_state.occupancy >> 32) & 0xFFFFFFFF), (uint32_t)(((uint64_t)mem_state[i].extra_ptr_state.occupancy >>  0) & 0xFFFFFFFF));
            }
#endif
#endif
            memcpy(&object->object_info, input_info_mem_change, sizeof(tm_input_info_mem_change));
            break;
        default:
            /* Error - Unknown object type */
            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_ERROR, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x - object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - ALARM\n",
                           (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, action, idx);
            return BCM_ERR_INTERNAL;
    }

    object_list->nb = nb_object+1;
#ifdef DBG_MOD_LIST
    if (object_list->nb > object_list->nb_max)
    {
        object_list->nb_max = object_list->nb;
        BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_add_entry  : tree[vPhy:vId:typ] = [         0x   ] - &list = 0x%8x   object#      = %2d       - [typ:act:idx] = [ 0x%2x %2d %4d ] - nb_max = %3d  (%3d)   - New maximum\n",
                       (uint32_t)((uint64_t)object_list&0xFFFFFFFF), nb_object, object->type, object->action, object->idx, object_list->nb_max, nb_object_max);
    }
#endif

    return BCM_ERR_OK;
}

static bcmos_errno _tm_util_object_list_revert_to_int(tm_tree *tree, tm_object_list *object_list)
{
    tm_queue_list               *queueList          = &tree->queueList;
    tm_sched_list               *schedulerList      = &tree->schedulerList;
    tm_input_info_list          *inputInfoList      = &tree->inputInfoList;
    tm_tree_schedulerMem_status *schedulerMemStatus = &tree->schedulerMemStatus;
    tm_tree_inputInfoMem_status *inputInfoStatus    = &tree->inputInfoStatus;
    tm_tree_inp_info_ptr_tlb    *inputInfoPtr       = &tree->inputInfoPtr;
    tm_object_desc              *object             = object_list->object;
    int                          nb_object          = object_list->nb;
    uint32_t                     order              = object_list->order;

    tm_object_info              *object_info;
    tm_queue                    *queue; 
    tm_input_info               *input_info;
    tm_input_info_mem_change    *input_info_mem_change;
    tm_sched_info               *sched_info;
    tm_occupancy_segment        *occupancy_segment;
    tm_input_info_mem_state     *mem_state;

    tm_queue            *dst_queue;
    tm_sched            *dst_node;
    tm_sched            *node;
    tm_input_info       *dst_input_info;
    tm_occupancy_state  *occupancy_state;
    uint32_t            *occupancy;
    int                  end_idx;
    int                  nb_segment;
    uint16_t            *free_segment_ptr;
    uint16_t            *free_segment_length;
    uint16_t            *largest_free_segment;
    uint8_t             *segment_min_size;
    uint8_t             *status_4inp;
    int                  type;
#ifdef DBG_MOD_LIST
    int                  action;
#endif
    int                  idx;
    int                  nb;
    int                  qm_id;
    int                  inc = 1;
    int                  i   = 0;
    int                  j;

    if (nb_object <= 0)
        return BCM_ERR_OK;      /* No object modification to revert */

    /* Start from first or last command in the list */
    if (order == REVERSE_ORDER)
    {
        i       = nb_object - 1;
        object += i;
        inc     = -1;
    }

    while ((i >= 0) && (i < nb_object))
    {
        type        =  object->type;
#ifdef DBG_MOD_LIST
        action      =  object->action;
#endif
        idx         =  object->idx;
        object_info = &object->object_info;

#if 0
        if (((i == 0              ) && (order != REVERSE_ORDER)) ||
            ((i == (nb_object - 1)) && (order == REVERSE_ORDER))
           )
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "_tm_util_object_list_revert_to_int: tree[vId:typ] = [ %3d 0x%02x ] - &list = 0x%8x %8x - object# = %2d  -  [type:action:idx] = [ %2d %2d %4d ]  ---------------------------\n",
                       tree->vport_id,tree->type,(uint32_t)(((uint64_t)object_list>>32)&0xFFFFFFFF),(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF),i,object->type,object->action,idx);
        else
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "_tm_util_object_list_revert_to_int: tree[vId:typ] = [ %3d 0x%02x ] - &list = 0x%8x %8x - object# = %2d  -  [type:action:idx] = [ %2d %2d %4d ]\n",
                       tree->vport_id,tree->type,(uint32_t)(((uint64_t)object_list>>32)&0xFFFFFFFF),(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF),i,object->type,object->action,idx);
#endif

        type &= TM_INTERNAL_OBJECT_DESC_TYPE_MASK;

        switch (type)
        {
            case TM_INTERNAL_OBJECT_PACKET_OVERHEAD:
                tree->packet_overhead[idx] = object_info->pck_overhead;
#ifdef DBG_MOD_LIST
                BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_util_object_list_revert    : &list = 0x%8x %8x  -  object# = %2d  -  [type:action:idx] = [ %2d : %2d : %4d ]  -  pck_overhead[%1d] = %4d\n",
                        (uint32_t)(((uint64_t)object_list>>32)&0xFFFFFFFF),(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF),i,object->type,action,idx,idx,tree->packet_overhead[idx]);
#endif
                break;
            case TM_INTERNAL_OBJECT_QUEUEDATA:
                queue     = &object_info->queue;
                dst_queue = &queueList->queueData[idx]; /* Location in the internal data structure where to restore the queue */
                qm_id     = get_qm_id(queueList,idx);
                /* Restore queue data and update queueList status */
                if      ((dst_queue->db_queueId == NO_DATA) && (queue->db_queueId != NO_DATA))
                        queueList->nbQueue[qm_id]++;
                else if ((dst_queue->db_queueId != NO_DATA) && (queue->db_queueId == NO_DATA))
                        queueList->nbQueue[qm_id]--;
                memcpy(dst_queue,queue,sizeof(tm_queue));
#ifdef DBG_MOD_LIST
                BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_util_object_list_revert    : &list = 0x%8x %8x  -  object# = %2d  -  [type:action:idx] = [ %2d : %2d : %4d ]  -  db_queueId = 0x%5x\n",
                        (uint32_t)(((uint64_t)object_list>>32)&0xFFFFFFFF),(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF),i,object->type,action,idx,queue->db_queueId);
#endif
                break;
            case TM_INTERNAL_OBJECT_QM0_QUEUE_MEM_STATUS:
            case TM_INTERNAL_OBJECT_QM1_QUEUE_MEM_STATUS:
            case TM_INTERNAL_OBJECT_SCHEDULER_MEM_STATUS:
                occupancy_segment = &object_info->occupancy_segment;
#ifdef DBG_MOD_LIST
                BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_util_object_list_revert    : &list = 0x%8x %8x  -  object# = %2d  -  [type:action:idx] = [ %2d : %2d : %4d ]  -  occup[nbW:w0:w1] = [ %1d : 0x%8x : 0x%8x ]\n",
                        (uint32_t)(((uint64_t)object_list>>32)&0xFFFFFFFF),(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF),i,object->type,action,idx,
                        occupancy_segment->nb_word,occupancy_segment->occupancy[0],occupancy_segment->occupancy[1]);
#endif
                if (type == TM_INTERNAL_OBJECT_SCHEDULER_MEM_STATUS)
                {
                    occupancy_state      = &schedulerMemStatus->id_occupancy_state;
                    nb_segment           =  NB_SCHED_SEG_TYPE;
                    free_segment_ptr     =  schedulerMemStatus->availUnitId;
                    free_segment_length  =  schedulerMemStatus->availLength;
                    largest_free_segment = NULL;
                    segment_min_size     =  sched_segment_size;
                }
                else
                {
                    j                    =  (type == TM_INTERNAL_OBJECT_QM0_QUEUE_MEM_STATUS) ? 0 : 1;
                    occupancy_state      = &queueList->occupancy_state[j];
                    nb_segment           =  NB_QUEUE_SEG_TYPE;
                    free_segment_ptr     = &queueList->free_segment_ptr[j][0];
                    free_segment_length  =  NULL;
                    largest_free_segment = &queueList->largest_free_segment[j][0];
                    segment_min_size     =  queue_segment_size;
                }
                occupancy      = occupancy_state->occupancy;
                occupancy[idx] = occupancy_segment->occupancy[0];
                if (occupancy_segment->nb_word == 2)
                    occupancy[idx + 1] = occupancy_segment->occupancy[1];

                /* Rerun full occupancy characterization */
                end_idx = occupancy_state->size;
                idx = tm_find_first_bit(occupancy, 0, end_idx, 0, 1);
                occupancy_state->first_free_idx     = (idx >= 0) ? idx     : occupancy_state->size;
                idx = tm_find_first_bit(occupancy, end_idx - 1, end_idx, 1, 0);
                occupancy_state->first_all_free_idx = (idx >= 0) ? idx + 1 : 0;
                update_free_segment_pointers(occupancy_state, free_segment_ptr, free_segment_length, segment_min_size, nb_segment, largest_free_segment);
                break;
            case TM_INTERNAL_OBJECT_SCHEDULER:
            case TM_INTERNAL_OBJECT_SCHEDULER_MASK:
            case TM_INTERNAL_OBJECT_SCHEDULER_NO_MASK:
                sched_info = &object_info->sched_info;
#ifdef DBG_MOD_LIST
                BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_util_object_list_revert    : &list = 0x%8x %8x  -  object# = %2d  -  [type:action:idx] = [ %2d : %2d : %4d ]  -  [node_id] = [ %4d ]\n",
                           (uint32_t)(((uint64_t)object_list>>32)&0xFFFFFFFF),(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF),i,object->type,action,idx,sched_info->node.nodeId);
#endif
                dst_node   = &schedulerList->schedulerNode[idx];       /* Location in the internal data structure where to save the node */
                node       = &sched_info->node;

                if (order == FORWARD_ORDER)
                {
                    if (((i+1) < nb_object) && (object[1].type == TM_INTERNAL_OBJECT_INPUTINFO_PTR))
                    {
                        object++;
                        i++;
                    }
                }

                if ((type == TM_INTERNAL_OBJECT_SCHEDULER) || (type == TM_INTERNAL_OBJECT_SCHEDULER_NO_MASK))
                {
                    if      ((dst_node->db_nodeId == NO_DATA) && (node->db_nodeId != NO_DATA))
                        schedulerList->nbNode++;
                    else if ((dst_node->db_nodeId != NO_DATA) && (node->db_nodeId == NO_DATA))
                        schedulerList->nbNode--;
                    memcpy(dst_node, node, sizeof(tm_sched));   /* Revert node context */
                }
                break;
            case TM_INTERNAL_OBJECT_INPUTINFO_PTR:
                break;
            case TM_INTERNAL_OBJECT_INPUTINFO:
                nb             = object_info->input_info_segment.nb;
                input_info     = object_info->input_info_segment.input_info_ptr;
#ifdef DBG_MOD_LIST
                BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_util_object_list_revert    : &list = 0x%8x %8x  -  object# = %2d  -  [type:action:idx:nb] = [ %2d : %2d : %4d : %2d ]  -  object_idx  = 0x%1x|%5d\n",
                        (uint32_t)(((uint64_t)object_list>>32)&0xFFFFFFFF),(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF),i,object->type,action,idx,nb,((input_info->object_idx>>14)&0x3),(input_info->object_idx&TM_INPUT_INFO_IDX_MASK));
#endif
                dst_input_info = &inputInfoList->inputInfo[idx];
                for (j = 0; j < nb; j++)
                {
                    if      ((dst_input_info->object_idx == NO_DATA) && (input_info->object_idx != NO_DATA))
                        inputInfoList->nbInput++;
                    else if ((dst_input_info->object_idx != NO_DATA) && (input_info->object_idx == NO_DATA))
                        inputInfoList->nbInput--;
                    memcpy(dst_input_info++, input_info++, sizeof(tm_input_info));
                }
                break;
            case TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS:
                input_info_mem_change = &object_info->input_info_mem_change;
                idx                   = input_info_mem_change->nb_change;
                mem_state             = input_info_mem_change->mem_state;
                status_4inp           = inputInfoStatus->status4inp;
                if (idx > 0)
                {
                    for (j = (idx-1); j >= 0; j--)
                    {
#ifdef DBG_MOD_LIST
                        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_util_object_list_revert    : &list = 0x%8x %8x  -  object# = %2d  -  [type:action:idx] = [ %2d : %2d : %4d ]  -  inp4status[#mod:off0:data0] = [ %1d : %4d : 0x%2x ] - ext_ptr[idx:ptr:occu] = [ %3d : %5d : 0x%8x %8x ]\n",
                                (uint32_t)(((uint64_t)object_list>>32)&0xFFFFFFFF),(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF),i,object->type,action,idx,
                                input_info_mem_change->nb_change,mem_state[j].mem_segment.offset,mem_state[j].mem_segment.data[0],
                                mem_state[j].extra_ptr_state.inp_info_ptr_idx,mem_state[j].extra_ptr_state.inp_info_ptr,(uint32_t)(((uint64_t)mem_state[j].extra_ptr_state.occupancy >> 32) & 0xFFFFFFFF),(uint32_t)(((uint64_t)mem_state[j].extra_ptr_state.occupancy >>  0) & 0xFFFFFFFF));
#endif
                        memcpy(&status_4inp[mem_state[j].mem_segment.offset], mem_state[j].mem_segment.data, mem_state[j].mem_segment.length);
                        if (mem_state[j].extra_ptr_state.inp_info_ptr_idx != NO_DATA)
                        {
                            inputInfoPtr->inp_info_ptr[mem_state[j].extra_ptr_state.inp_info_ptr_idx] = mem_state[j].extra_ptr_state.inp_info_ptr;
                            inputInfoPtr->occupancy                                                   = mem_state[j].extra_ptr_state.occupancy;
                        }
                    }
                    /* Update end4inpPtr and free pointers consecutive to the revert operations */
                    inputInfoStatus->end4inpPtr = inputInfoStatus->size;        /* Set max value to sweep the complete Input Info memory */
                    updateFreeInputInfoPointers(inputInfoStatus);
                }
                break;
            default:
                return BCM_ERR_INTERNAL;          /* Object type error */
        }
        object += inc;
        i      += inc;
    }

    return BCM_ERR_OK;
}

int tm_util_get_hw_action(uint8_t state, int action)
{
    int hw_action = action;

    if ( (state & TM_OBJECT_STATE_ACTIVE_BIT) && (action == TM_OBJECT_RESET))
        hw_action = TM_OBJECT_MODIFY;

    if (!(state & TM_OBJECT_STATE_ACTIVE_BIT) && (action != TM_OBJECT_RESET))
        hw_action = TM_OBJECT_NOP;

#ifdef HW_ACTION_DBG
#if 0
    if (hw_action == TM_OBJECT_NOP)
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_util_get_hw_action              : state = 0x%2x  action = %2d -> %2d  -  action cancelled\n", state, action, hw_action);
    else if (hw_action != action)
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_util_get_hw_action              : state = 0x%2x  action = %2d -> %2d  -  action modified\n", state, action, hw_action);
    else
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_util_get_hw_action              : state = 0x%2x  action = %2d -> %2d  -  action\n", state, action, hw_action);
#endif
#endif

    return hw_action;
}

static int _tm_util_update_object_and_action(tm_tree *tree_phy, bcmolt_vport_id_e vport_id_end, void *object, int object_type, uint16_t idx_hw, int implicit_obj, int action, tm_shared_params *shared_params)
{
    /***************************************************************************************************************************************/
    /* In case of implicit/reserved object, update the object to the top of tree version and xor relevant fields with lower level settings */
    /* Once object updated, validate and update effective hw_action to implement                                                           */
    /***************************************************************************************************************************************/
    tm_tree            *tree_top;
    tm_queue_list      *queueList_top;
    tm_sched_list      *schedList_top;
    tm_input_info_list *inputInfoList_top;

    tm_queue_list      *queueList_phy;
    tm_sched_list      *schedList_phy;
    tm_input_info_list *inputInfoList_phy;
    uint8_t            *state_phy = NULL;

    tm_queue           *queue;
    tm_sched           *node;
    tm_input_info      *input_info;
    uint8_t             state;
    int                 idx;

#ifdef HW_ACTION_DBG
    int     action_0 = action;
    uint8_t state_phy_0;
#endif

    if (action == TM_OBJECT_NOP)
        return TM_OBJECT_NOP;  /* HW state remains unchanged */

    tree_top = tm_tree_get_top_of_tree(tree_phy, vport_id_end);

    if (object_type == TM_OBJECT_QUEUE)
    {
        queue = (tm_queue*)object;

        if (implicit_obj)
        {
            queueList_phy = &tree_phy->queueList;
            idx           = tm_queue_hw_idx_to_idx(queueList_phy, idx_hw);                      /* Index in internal physical tree, if queue exists in the phy tree */
            assert(idx != NO_DATA);
            state_phy     = &queueList_phy->queueData[idx].state;

            queueList_top = &tree_top->queueList;
            idx           = tm_queue_hw_idx_to_idx(queueList_top, idx_hw);                      /* Index in internal physical tree, if queue exists in the phy tree */
            assert(idx != NO_DATA);
            memcpy(queue, &queueList_top->queueData[idx], sizeof(tm_queue));                    /* Copy top of tree object */

            /* Get shared parameter settings */
            tm_tree_get_object_shared_params(tree_phy, vport_id_end, idx_hw, TM_OBJECT_QUEUE, shared_params);
            queue->state           = shared_params->state;
            queue->connected_count = shared_params->connected_count;
        }

        state = queue->state;
    }
    else if ((object_type == TM_OBJECT_SCHEDULER) || (object_type == TM_OBJECT_SCHEDULER_MASK))
    {
        node = (tm_sched*)object;

        if (implicit_obj)
        {
            schedList_phy = &tree_phy->schedulerList;
            schedList_top = &tree_top->schedulerList;
            assert(idx_hw < MIN(schedList_phy->nbNodeMax, schedList_top->nbNodeMax));

            state_phy  = &schedList_phy->schedulerNode[idx_hw].state;
            memcpy(node, &schedList_top->schedulerNode[idx_hw], sizeof(tm_sched));              /* Copy top of tree object */

            /* Get shared parameter settings */
            tm_tree_get_object_shared_params(tree_phy, vport_id_end, idx_hw, TM_OBJECT_SCHEDULER, shared_params);
            node->state           = shared_params->state;
            node->input_type      = shared_params->input_type;
            node->input_rl_enable = shared_params->input_rl_enable;
            node->connected_count = shared_params->connected_count;
        }

        state = node->state;
    }
    else if (object_type == TM_OBJECT_INPUT_INFO)
    {
        input_info = (tm_input_info*)object;

        if (implicit_obj)
        {
            inputInfoList_phy = &tree_phy->inputInfoList;
            inputInfoList_top = &tree_top->inputInfoList;
            assert(idx_hw < MIN(inputInfoList_phy->nbInputMax, inputInfoList_top->nbInputMax));

            state_phy        = &inputInfoList_phy->inputInfo[idx_hw].state;
            memcpy(input_info, &inputInfoList_top->inputInfo[idx_hw], sizeof(tm_input_info));   /* Copy top of tree object */

            /* Get shared parameter settings */
            tm_tree_get_object_shared_params(tree_phy, vport_id_end, idx_hw, TM_OBJECT_INPUT_INFO, shared_params);
            input_info->state = shared_params->state;
        }

        state = input_info->state;
    }
    else
        return TM_OBJECT_NOP;

    /* Given the object state and the requested action, determine the HW action to implement */
    action = tm_util_get_hw_action(state, action);

    if (action == TM_OBJECT_NOP)
    {
#ifdef HW_ACTION_DBG
        if (state_phy)
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "_tm_util_update_object_and_action  : tree[vPhy] = [ %3d ] - obj[typ:state] = [ 0x%2x 0x%2x ]  action = %2d -> %2d  idx_hw = %5d - HW action cancelled 1 - state_phy = 0x%2x\n",tree_phy->vport_id,object_type,state,action_0,TM_OBJECT_NOP,idx_hw,*state_phy);
        else
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "_tm_util_update_object_and_action  : tree[vPhy] = [ %3d ] - obj[typ:state] = [ 0x%2x 0x%2x ]  action = %2d -> %2d  idx_hw = %5d - HW action cancelled 1\n",tree_phy->vport_id,object_type,state,action_0,TM_OBJECT_NOP,idx_hw);
#endif
        return TM_OBJECT_NOP;
    }

    if (state_phy)
    {
        if (!(*state_phy & TM_OBJECT_STATE_WRITTEN_TO_HW_BIT) && (action != TM_OBJECT_INIT))
        {
#ifdef HW_ACTION_DBG
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "_tm_util_update_object_and_action  : tree[vPhy] = [ %3d ] - obj[typ:state] = [ 0x%2x 0x%2x ]  action = %2d -> %2d  idx_hw = %5d - HW action cancelled 2 - state_phy = 0x%2x\n",tree_phy->vport_id,object_type,state,action_0,TM_OBJECT_NOP,idx_hw,*state_phy);
#endif
            return TM_OBJECT_NOP;
        }
        if ( (*state_phy & TM_OBJECT_STATE_WRITTEN_TO_HW_BIT) && (action == TM_OBJECT_INIT))
            action = TM_OBJECT_MODIFY;

#ifdef HW_ACTION_DBG
        state_phy_0 = *state_phy;
#endif

        /* Update reserved object HW state */
        if (object_type != TM_OBJECT_SCHEDULER_MASK)
        {
            if (action == TM_OBJECT_RESET)
                *state_phy &= ~TM_OBJECT_STATE_WRITTEN_TO_HW_BIT;
            else
                *state_phy |=  TM_OBJECT_STATE_WRITTEN_TO_HW_BIT;
        }

#ifdef HW_ACTION_DBG
        if (action == action_0)
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "_tm_util_update_object_and_action  : tree[vPhy] = [ %3d ] - obj[typ:state] = [ 0x%2x 0x%2x ]  action = %2d -> %2d  idx_hw = %5d - HW action             - state_phy = 0x%2x -> 0x%2x\n",
                   tree_phy->vport_id, object_type, state, action_0, action, idx_hw, state_phy_0, *state_phy);
        else
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "_tm_util_update_object_and_action  : tree[vPhy] = [ %3d ] - obj[typ:state] = [ 0x%2x 0x%2x ]  action = %2d -> %2d  idx_hw = %5d - HW action modified    - state_phy = 0x%2x -> 0x%2x\n",
                   tree_phy->vport_id, object_type, state, action_0, action, idx_hw, state_phy_0, *state_phy);
#endif
    }
#ifdef HW_ACTION_DBG
    else
    {
        if (action == action_0)
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "_tm_util_update_object_and_action  : tree[vPhy] = [ %3d ] - obj[typ:state] = [ 0x%2x 0x%2x ]  action = %2d -> %2d  idx_hw = %5d - HW action\n",
                   tree_phy->vport_id, object_type, state, action_0, action, idx_hw);
        else
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "_tm_util_update_object_and_action  : tree[vPhy] = [ %3d ] - obj[typ:state] = [ 0x%2x 0x%2x ]  action = %2d -> %2d  idx_hw = %5d - HW action modified\n",
                   tree_phy->vport_id, object_type, state, action_0, action, idx_hw);
    }
#endif
    
    return action;
}

#define HW_FIRST_PASS           0 
#define HW_NODEMASK_PRE_PASS    0 
#define HW_ACTION_PASS          1 
#define HW_NODEMASK_POST_PASS   2 
#define HW_NB_PASS              3

static bcmos_errno _tm_util_object_list_apply_to_hw(tm_tree *tree, tm_object_list *object_list)
{
    bcmolt_vport_id_e      vport_id[MAX_NUM_MEMBERS];
    uint32_t               nb_vport;
    tm_hw_info            *hw_info;
    tm_tree               *tree_phy;
    tm_tree               *tree_top;
    tm_queue_list         *queueList          = &tree->queueList;
    tm_object_desc        *object;
    int                    nb_object          = object_list->nb;
    uint32_t               order              = object_list->order;
    uint32_t               pass_order;
    int                    gsu_idx;
    gsu_input_info_t       hw_inp_info_data   = {};
    uint8_t               *hw_inp_info_datap  = (uint8_t*) &hw_inp_info_data;
    uint32_t               hw_inp_info_size   = sizeof(hw_inp_info_data);
    bcmos_errno            rc                 = BCM_ERR_OK;

    tm_object_info        *object_info;
    tm_queue              *queue; 
    tm_input_info         *input_info;
    tm_input_info_hw_copy *input_info_hw_copy;
    tm_sched_info         *sched_info;
    tm_sched              *node;
    uint16_t              *extra_input_info_ptr;

    int             type;
    int             object_type;
    int             implicit_obj;
    uint8_t         action;
    uint8_t         hw_action;
    bcmos_bool      nodemask_action;
    bcmos_bool      update_scheduler;
    bcmos_bool      update_mask;
    int             idx;
    int             idx_hw;
    uint32_t        hw_apply_bitmap;
    uint32_t        implicit_obj_bitmap;
    uint16_t        node_id;
    uint8_t         node_type;
    uint32_t        node_mask        = 0;
    uint16_t        rl_last_node_id  = 0;
    uint16_t        pfc_last_node_id = 0;
    uint32_t       *hw_node_mask;
    uint16_t       *hw_rl_last_node_id;
    uint16_t       *hw_pfc_last_node_id;
    int             shift;
    uint32_t        mask;
    uint32_t        rl_mask;
    uint32_t        rl_change;
    uint32_t        pfc_mask;
    uint32_t        pfc_change;
    int             inc;
#ifdef GENERIC_SCHEDULER_V2
    int             i, j;
#else
    int             i;
#endif
    int             n;
    int             i_pass;
    int             node_mask_pass;

    tm_shared_params shared_params[2];

    data_path_get_vport_member_list(tree->vport_id, &nb_vport, vport_id, BCMOS_TRUE, BCMOS_FALSE);

    if ((nb_object <= 0) || (nb_vport == 0))
        return BCM_ERR_OK;      /* No object modification to write to HW */

#ifdef ROOT_TO_LEAF_ACTIVATION
    node_mask_pass = (order == REVERSE_ORDER) ? HW_NODEMASK_POST_PASS : HW_NODEMASK_PRE_PASS;
#else
    node_mask_pass = (order == REVERSE_ORDER) ? HW_NODEMASK_PRE_PASS  : HW_NODEMASK_POST_PASS;
#endif

    for (n = 0; n < nb_vport; n++)
    {
        hw_info       = tm_tree_get_hw_info_by_vport_id(vport_id[n]);
        tree_phy      = tm_tree_get_tree_by_vport_id(vport_id[n], DEFAULT_TREE, BCMOS_TRUE);
        if ((hw_info == NULL) || (tree_phy == NULL))
            continue;

        tree_top      = tm_tree_get_top_of_tree(tree_phy, VPORT_ID_NONE);
        if (tree_top == NULL)
            continue;

        gsu_idx       = hw_info->gsu_idx;

        for (i_pass = 0; i_pass < HW_NB_PASS; i_pass++)
        {
        object               = object_list->object;
        extra_input_info_ptr = NULL;

        pass_order = order;
#ifdef NODEMASK_HW_APPLY_OPPOSITE_ORDER
        if (i_pass != HW_ACTION_PASS)
            pass_order = (order == FORWARD_ORDER) ? REVERSE_ORDER : FORWARD_ORDER;
#endif

        /* Start from first or last command in the list */
        if (pass_order == REVERSE_ORDER)
        {
            i       = nb_object - 1;
            object += i;
            inc     = -1;
        }
        else
        {
            i       = 0;
            inc     = 1;
        }
#ifdef DBG_MOD_LIST_APPLY
        /* BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - order = %1d - node_mask_pass = %1d\n",
                       tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, order, node_mask_pass); */
#endif

        while ((i >= 0) && (i < nb_object))
        {
            type         =  object->type & TM_INTERNAL_OBJECT_DESC_TYPE_MASK;
            implicit_obj =  object->type & TM_INTERNAL_OBJECT_IMPLICIT;
            action       =  object->action;
            idx          =  object->idx;
            object_info  = &object->object_info;

#ifdef HW_ACTION_DBG
            /* action = TM_OBJECT_RESET / TM_OBJECT_INIT / TM_OBJECT_MODIFY / TM_OBJECT_NOP */
            if ((action != TM_OBJECT_RESET ) &&
                (action != TM_OBJECT_INIT  ) &&
                (action != TM_OBJECT_MODIFY) &&
                (action != TM_OBJECT_NOP   )
               )
                BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - ALARM 1\n",
                               tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, object->type, action, idx);
#endif

#if 0
            if (((i == 0              ) && (pass_order != REVERSE_ORDER)) ||
                ((i == (nb_object - 1)) && (pass_order == REVERSE_ORDER))
               )
                BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] ---------------------------\n",
                               tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, object->type, action, idx);
            else
                BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] \n",
                               tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, object->type, action, idx);
#endif

            if (   (i_pass == HW_ACTION_PASS)
                || (((type == TM_INTERNAL_OBJECT_SCHEDULER) || (type == TM_INTERNAL_OBJECT_SCHEDULER_NO_MASK) || (type == TM_INTERNAL_OBJECT_INPUTINFO_PTR)) && (i_pass == HW_FIRST_PASS ))
                || (((type == TM_INTERNAL_OBJECT_SCHEDULER) ||                                                   (type == TM_INTERNAL_OBJECT_INPUTINFO_PTR)) && (i_pass == node_mask_pass))
               )
            {
#if 0
            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ]\n",
                           tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx);
#endif
            switch (type)
            {
                case TM_INTERNAL_OBJECT_FREEZE_GSU:
#ifdef DBG_MOD_LIST_APPLY
                    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - Freeze   GSU[%2d]\n",
                                    tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx, gsu_idx);
#endif
                    tm_util_trigger_gsu_freeze(gsu_idx, tree_phy->vport_id, idx);      /* idx = node_id of the HW scheduler context to be printed in case of debug print */
                    break;
                case TM_INTERNAL_OBJECT_UNFREEZE_GSU:
#ifdef DBG_MOD_LIST_APPLY
                    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - Unfreeze GSU[%2d]\n",
                                    tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx, gsu_idx);
#endif
                    tm_util_trigger_gsu_unfreeze(gsu_idx, tree_phy->vport_id, idx);    /* idx = node_id of the HW scheduler context to be printed in case of debug print */
                    break;
                case TM_INTERNAL_OBJECT_WAIT:
#ifdef DBG_MOD_LIST_APPLY
                    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ]                                                                                                   - Wait GSU[%2d]\n",
                                    tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx, gsu_idx);
#endif
                    BCM_HW_USLEEP(idx);                                                /* Wait <idx> us */
                    break;
                case TM_INTERNAL_OBJECT_PACKET_OVERHEAD:
#ifdef DBG_MOD_LIST_APPLY
                    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - GSU[%2d].pck_overhead[%1d] = %4d\n",
                                    tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx, gsu_idx, idx, object_info->pck_overhead);
#endif
                    drv_gsu_set_pck_overhead(gsu_idx, object_info->pck_overhead, idx);
                    break;
                case TM_INTERNAL_OBJECT_QUEUEDATA:
                    queue     = &object_info->queue;
                    idx_hw    = tm_queue_idx_to_hw_idx(queueList, idx);    /* Convert idx to HW idx */
                    hw_action = implicit_obj ? _tm_util_update_object_and_action(tree_phy, VPORT_ID_NONE, queue, TM_OBJECT_QUEUE, idx_hw, implicit_obj, action, shared_params) : action;
                    if (hw_action != TM_OBJECT_NOP)
                    {
#ifdef DBG_MOD_LIST_APPLY
                        BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - [pnId:dqId:cfg:st:inp:rl:#c-HWa] = [ %5d 0x%8x 0x%2x 0x%2x 0x%8x 0x%8x %2d - %2d ] - Queue\n",
                                       tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx,
                                       queue->next_nodeId, queue->db_queueId, queue->config, queue->state, 0, 0, queue->connected_count, hw_action);
#if 0
                        if (implicit_obj)
                        {
                            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] -                                  = [                       0x%2x 0x%8x 0x%8x %2d - %2d ] - Queue    - implicit\n",
                                           tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx,
                                           shared_params[0].state, shared_params[0].input_type, shared_params[0].input_rl_enable, shared_params[0].connected_count, hw_action);
                        }
#endif
#endif
                        drv_gsu_set_queue_data_entry(queue, hw_info->queue_data_base_address, idx_hw, hw_action);
                    }
#ifdef BCM_OLT_DEVICE
                    if (hw_action == TM_OBJECT_RESET)
                    {
                        int qm_id = get_qm_id(queueList, idx);
                        drv_qm_reset_q_context(qm_id, tm_queue_idx_to_local_qm_q_idx(queueList, idx) + hw_info->queue_qm_base_address[qm_id]);
                    }
#endif
                    break;
                case TM_INTERNAL_OBJECT_INPUTINFO:
                    hw_apply_bitmap     = object_info->input_info_segment.hw_apply_bitmap;
                    implicit_obj_bitmap = object_info->input_info_segment.implicit_obj_bitmap;
                    input_info          = object_info->input_info_segment.input_info_ptr;

#if 0
                    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - [nb:obj_idx] = [ %2d %1x|%5d ] - bitmap[apply:impl] = [ 0x%8x 0x%8x ]                  - InputInfo\n",
                                   tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx,
                                   object_info->input_info_segment.nb, ((input_info->object_idx>>14)&0x3),(input_info->object_idx&TM_INPUT_INFO_IDX_MASK), hw_apply_bitmap, implicit_obj_bitmap);
#endif
                    while (hw_apply_bitmap)
                    {
                        if (hw_apply_bitmap & 0x1)
                        {
                            hw_action = _tm_util_update_object_and_action(tree_phy, VPORT_ID_NONE, input_info, TM_OBJECT_INPUT_INFO, idx, (implicit_obj_bitmap & 0x1), action, shared_params);
                            if (hw_action != TM_OBJECT_NOP)
                            {
#ifdef DBG_MOD_LIST_APPLY
                                BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - [oIdx         :st:dwInc :aW]     = [ 0x%8x            0x%2x      %5d      %5d    - %2d ] - InputInfo\n",
                                               tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx,
                                               input_info->object_idx, input_info->state, input_info->dwrr_delta_inc, input_info->api_weight, hw_action);
#endif
                                drv_gsu_set_input_info_entry(input_info, hw_info->input_info_base_address, idx, hw_action);
                            }
                        }
                        input_info++;
                        idx++;
                        hw_apply_bitmap     >>= 1;
                        implicit_obj_bitmap >>= 1;
                    }
                    break;
                case TM_INTERNAL_OBJECT_INPUTINFO_HW_COPY:
                    input_info_hw_copy = &object_info->input_info_hw_copy;
#ifdef DBG_MOD_LIST_APPLY
                    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - input_info copy ptr[src->dst]    = [ %5d -> %5d ]                                           - InputInfo\n",
                                   tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx,
                                   input_info_hw_copy->src_inp_info_ptr, input_info_hw_copy->dst_inp_info_ptr);
#endif

                    drv_gsu_get_mem_entry(hw_info->input_info_base_address, input_info_hw_copy->src_inp_info_ptr * hw_inp_info_size, hw_inp_info_size, hw_inp_info_datap);
                    drv_gsu_set_mem_entry(hw_info->input_info_base_address, input_info_hw_copy->dst_inp_info_ptr * hw_inp_info_size, hw_inp_info_size, hw_inp_info_datap);
                    break;
                case TM_INTERNAL_OBJECT_SCHEDULER_MASK:
                    break;
                case TM_INTERNAL_OBJECT_SCHEDULER_NO_MASK:
                case TM_INTERNAL_OBJECT_SCHEDULER:
                    sched_info       = &object_info->sched_info;
                    update_scheduler = ((type == TM_INTERNAL_OBJECT_SCHEDULER     ) || (type == TM_INTERNAL_OBJECT_SCHEDULER_NO_MASK)) ? BCMOS_TRUE : BCMOS_FALSE;
                    update_mask      = ((type == TM_INTERNAL_OBJECT_SCHEDULER_MASK) || (type == TM_INTERNAL_OBJECT_SCHEDULER        )) ? BCMOS_TRUE : BCMOS_FALSE;

#if 0
                    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - [node_id] = [ %5d ]\n",
                                   tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx, sched_info->node_id);
#endif
                    if (pass_order == FORWARD_ORDER)
                    {
                        if (((i+1) < nb_object) && ((object[1].type & TM_INTERNAL_OBJECT_DESC_TYPE_MASK) == TM_INTERNAL_OBJECT_INPUTINFO_PTR))
                        {
                            object++;
                            i++;
                            extra_input_info_ptr = object->object_info.extra_input_info_ptr;
#if 0
                            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - [&extra_input_info_ptr] = [ 0x%8x ]\n",
                                           tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, object->type, object->action, object->idx, (uint32_t)((uint64_t)extra_input_info_ptr&0xFFFFFFFF));
#endif
                        }
                        else
                            extra_input_info_ptr = NULL;
                    }

                    node            = &sched_info->node;
                    node_id         =  sched_info->node_id;
                    node_type       =  sched_info->node_type;

                    if (i_pass == HW_FIRST_PASS)
                    {
                        object_type = update_scheduler ? TM_OBJECT_SCHEDULER : TM_OBJECT_SCHEDULER_MASK;

                        /* Dependent on tree_phy, determine hw_action */
                        sched_info->hw_action = implicit_obj ? _tm_util_update_object_and_action(tree_phy, VPORT_ID_NONE, node, object_type, idx, implicit_obj, action, shared_params) : action;
                        sched_info->hw_node_bitmap[INPUT_TYPE_BITMAP_ID] = node->input_type;
                        sched_info->hw_node_bitmap[INPUT_RL_BITMAP_ID  ] = node->input_rl_enable;
                    }

                    hw_action       = sched_info->hw_action;
                    nodemask_action = BCMOS_FALSE;

                    if (i_pass == node_mask_pass)
                    {
                        if ((hw_action != TM_OBJECT_NOP) && update_mask)
                        {
                            shift               = (node_id & 0x3) << 3;
                            mask                = 0xFF << shift;
                            rl_mask             = (0x1 << BIT_ID_RL_NODE_MASK ) << shift;
                            pfc_mask            = (0x1 << BIT_ID_PFC_NODE_MASK) << shift;
                            hw_node_mask        = (uint32_t*)(hw_info->node_mask + (node_id & ~0x3));
                            hw_rl_last_node_id  = &hw_info->rl_last_node_id;
                            hw_pfc_last_node_id = &hw_info->pfc_last_node_id;
#if 0
                            uint32_t curr_node_mask       = *hw_node_mask;
                            uint16_t curr_rl_last_node_id = *hw_rl_last_node_id;
#endif
                            node_mask        = ((uint32_t)tm_sched_get_node_mask(node, sched_info->hw_node_bitmap[INPUT_RL_BITMAP_ID], hw_action)) << shift;
                            rl_change        = ((*hw_node_mask ^ node_mask) & rl_mask);
                            pfc_change       = ((*hw_node_mask ^ node_mask) & pfc_mask);
                            node_mask        = (*hw_node_mask & ~mask) | (node_mask & mask);
                            rl_last_node_id  = *hw_rl_last_node_id;
                            pfc_last_node_id = *hw_pfc_last_node_id;

                            /* Evaluate new rl_last_node_id if needed */
                            if (rl_change)
                            {
                                if (node_mask & rl_mask)
                                    rl_last_node_id = MAX(*hw_rl_last_node_id, node_id);        /* Scheduler RL activation */
                                else
                                {                                                               /* Scheduler RL desactivation */
                                    if (*hw_rl_last_node_id == node_id)
                                    {   /* Look for new rl_last_node_id */
                                        uint8_t *hw_mask = hw_info->node_mask;
                                        rl_last_node_id = node_id ? (node_id - 1) : 0;
                                        while ((rl_last_node_id > 0) && ((hw_mask[rl_last_node_id] & (1 << BIT_ID_RL_NODE_MASK)) == 0))
                                            rl_last_node_id -= 1;
                                    }
                                }
                            }

                            /* Evaluate new pfc_last_node_id if needed */
                            if (pfc_change)
                            {
                                if (node_mask & pfc_mask)
                                    pfc_last_node_id = MAX(*hw_pfc_last_node_id, node_id);      /* Scheduler PFC activation */
                                else
                                {                                                               /* Scheduler RL desactivation */
                                    if (*hw_pfc_last_node_id == node_id)
                                    {   /* Look for new pfc_last_node_id */
                                        uint8_t *hw_mask = hw_info->node_mask;
                                        pfc_last_node_id = node_id ? (node_id - 1) : 0;
                                        while ((pfc_last_node_id > 0) && ((hw_mask[pfc_last_node_id] & (1 << BIT_ID_PFC_NODE_MASK)) == 0))
                                            pfc_last_node_id -= 1;
                                    }
                                }
                            }

                            if ((node_mask != *hw_node_mask) || (rl_last_node_id != *hw_rl_last_node_id) || (pfc_last_node_id != *hw_pfc_last_node_id))
                            {
                                nodemask_action      = BCMOS_TRUE;
                                *hw_node_mask        = node_mask;
                                *hw_rl_last_node_id  = rl_last_node_id;
                                *hw_pfc_last_node_id = pfc_last_node_id;
                            }
#if 0
                            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - [ nId:node_mask:last(rl,pfc)] = [ %5d : 0x%8x-> 0x%8x : (%5d-> %5d,%5d) ] - action[hw:nodemask] = [ %1d %1d ]\n",
                                           tree_phy->vport_id, tree->vport_id, tree->type, (uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx,
                                           node_id, curr_node_mask, node_mask, curr_rl_last_node_id, rl_last_node_id, pfc_last_node_id, hw_action, nodemask_action);
#endif
                        }
                    }

                    if ((i_pass == HW_ACTION_PASS) && update_scheduler)
                    {
                        if (hw_action != TM_OBJECT_NOP)
                        {
#ifdef DBG_MOD_LIST_APPLY
                            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - [ nId:dnId:cfg:st:inp:rl:#c-HWa] = [ %5d 0x%8x 0x%2x 0x%2x 0x%8x 0x%8x %2d - %2d ] - Node\n",
                                           tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx,
                                           sched_info->node_id, node->db_nodeId, node->config, node->state, node->input_type, node->input_rl_enable, node->connected_count, hw_action);
#if 0
                            if (implicit_obj)
                            {
                                BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] -                                    [                       0x%2x 0x%8x 0x%8x %2d - %2d ] - Node     - implicit\n",
                                               tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx,
                                               shared_params[0].state, shared_params[0].input_type, shared_params[0].input_rl_enable, shared_params[0]. connected_count, hw_action);
                            }
#endif
#endif
                            rc = drv_gsu_set_sched_context_entry(node, node_type, sched_info->hw_node_bitmap, extra_input_info_ptr, hw_info->node_context_base_address, node_id, hw_action); /* Program scheduler context to HW */
                            assert(rc == BCM_ERR_OK);       /* If (rc != BCM_ERR_OK) ==> Implementation error - Scheduler type error */
                        }
                    }

                    if ((i_pass == node_mask_pass) && nodemask_action)
                    {
#ifdef DBG_MOD_LIST_APPLY
                        BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - [ nId:add]-[Last(rl,pfc):NodeMask]     = [ (%5d,%5d) %5d ] - [ %5d 0x%8x ]         - NodeMask\n",
                                       tree_phy->vport_id, tree->vport_id, tree->type, (uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx,
                                       node_id, (node_id>>2)<<2, rl_last_node_id, pfc_last_node_id, node_mask);
#if 0
                        if (implicit_obj)
                            BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - [ nId:add]-[Last(rl,pfc):NodeMask]     = [ (%5d,%5d) %5d ] - [ %5d 0x%8x ]         - NodeMask - implicit\n",
                                           tree_phy->vport_id, tree->vport_id, tree->type, (uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, type, action, idx,
                                           node_id, (node_id>>2)<<2, rl_last_node_id, pfc_last_node_id, node_mask);
#endif
#endif
                        drv_gsu_set_sched_mask(gsu_idx, rl_last_node_id, pfc_last_node_id, node_mask, hw_info->node_mask_base_address, node_id);
                    }

                    /* Reset extra_input_info_ptr pointer - Needed in case of application in reverse order */
                    extra_input_info_ptr = NULL;
                    break;
#ifdef GENERIC_SCHEDULER_V2
                case TM_INTERNAL_OBJECT_SCHEDULER_SWAP_CONTEXT:
                {
                    tm_sched_mod_info     *sched_mod_info = &object_info->sched_mod_info;
                    tm_sched *src_node  = &sched_mod_info->src_node; 
                    tm_sched *dst_node  = &sched_mod_info->dst_node;
                    uint16_t *dwrr[2]   = {&sched_mod_info->dwrr_mapping[0][0], &sched_mod_info->dwrr_mapping[1][0]};
                    uint16_t  nid[2]    = {src_node->nodeId, dst_node->nodeId};
                    uint32_t  swap_mask = 0;

                    /* Switch from src node to dst node: Adapt dst node status, occupancy vector, current input selected */
                    drv_gsu_swap_sched_context_entry(src_node, dst_node, hw_info->node_context_base_address, dwrr);

                    /* Adapt scheduler node mask and last RL/PFC node_id */
                    hw_rl_last_node_id  = &hw_info->rl_last_node_id;
                    hw_pfc_last_node_id = &hw_info->pfc_last_node_id;
                    rl_last_node_id     = *hw_rl_last_node_id;
                    pfc_last_node_id    = *hw_pfc_last_node_id;
                    for (j = 0; j < 2; j++)
                    {
                        node_id      = nid[j];
                        shift        = (node_id & 0x3) << 3;
                        mask         = 0xFF << shift;
                        hw_node_mask = (uint32_t*)(hw_info->node_mask + (node_id & ~0x3));
                        node_mask    = swap_mask << shift;
                        swap_mask    = (*hw_node_mask >> shift) & 0xFF;
                        node_mask    = (*hw_node_mask & ~mask) | (node_mask & mask);

                        /* Recompute rl_last_node_id if needed */
                        if ((j == 0) && (swap_mask & (0x1 << BIT_ID_RL_NODE_MASK)))
                        {
                            if (nid[1] > rl_last_node_id)
                                rl_last_node_id = nid[1];
                            else if (nid[0] == rl_last_node_id)
                            {   /* Look for new rl_last_node_id */
                                uint8_t *hw_mask = hw_info->node_mask;
                                rl_last_node_id = nid[0] ? (nid[0] - 1) : 0;
                                while ((rl_last_node_id > nid[1]) && ((hw_mask[rl_last_node_id] & (1 << BIT_ID_RL_NODE_MASK)) == 0))
                                    rl_last_node_id -= 1;
                            }
                        }

                        /* Recompute pfc_last_node_id if needed */
                        if ((j == 0) && (swap_mask & (0x1 << BIT_ID_PFC_NODE_MASK)))
                        {
                            if (nid[1] > pfc_last_node_id)
                                pfc_last_node_id = nid[1];
                            else if (nid[0] == pfc_last_node_id)
                            {   /* Look for new pfc_last_node_id */
                                uint8_t *hw_mask = hw_info->node_mask;
                                pfc_last_node_id = nid[0] ? (nid[0] - 1) : 0;
                                while ((pfc_last_node_id > nid[1]) && ((hw_mask[pfc_last_node_id] & (1 << BIT_ID_PFC_NODE_MASK)) == 0))
                                    pfc_last_node_id -= 1;
                            }
                        }

#ifdef DBG_MOD_LIST_APPLY
                        BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - [ nId:add]-[Last(rl,pfc):NodeMask]     = [ %5d %5d ] - [ (%5d,%5d) 0x%8x ]->[ (%5d,%5d) 0x%8x ] - NodeMask-Swap\n",
                                       tree_phy->vport_id, tree->vport_id, tree->type, (uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, object->type, action, idx,
                                       node_id, (node_id>>2)<<2, *hw_rl_last_node_id, *hw_pfc_last_node_id, *hw_node_mask, rl_last_node_id, pfc_last_node_id, node_mask);
#endif

                        drv_gsu_set_sched_mask(gsu_idx, rl_last_node_id, pfc_last_node_id, node_mask, hw_info->node_mask_base_address, node_id);
                        *hw_node_mask        = node_mask;
                        *hw_rl_last_node_id  = rl_last_node_id;
                        *hw_pfc_last_node_id = pfc_last_node_id;
                    }
                    break;
                }
#endif
                case TM_INTERNAL_OBJECT_INPUTINFO_PTR:
                    extra_input_info_ptr = object->object_info.extra_input_info_ptr;
#if 0
                    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - [&extra_input_info_ptr] = [ 0x%8x ]\n",
                                   tree_phy->vport_id, tree->vport_id, tree->type,(uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, object->type, action, idx, (uint32_t)((uint64_t)extra_input_info_ptr&0xFFFFFFFF));
#endif
                    break;
                default:
                    rc = BCM_ERR_INTERNAL;      /* Implementation error - Object type error */
                    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_list_apply_to_hw: tree[vPhy:vId:typ] = [ %3d %3d 0x%02x ] - &list = 0x%8x - object#|pass = %2d/%2d|%2d - [typ:act:idx] = [ 0x%2x %2d %4d ] - ALARM\n",
                                 tree_phy->vport_id, tree->vport_id, tree->type, (uint32_t)(((uint64_t)object_list>> 0)&0xFFFFFFFF), i, (nb_object-1), i_pass, object->type, action, idx);
                    assert(rc == BCM_ERR_OK);
            }
            }
            object += inc;
            i      += inc;
        }
        }
    }

    return BCM_ERR_OK;
}

#ifdef BCM_OLT_DEVICE
bcmos_errno tm_util_sched_update_input_bitmap_to_hw(tm_tree *tree, uint16_t node_idx, int action, uint32_t source_object, uint32_t connection_bitmap)
{
    tm_hw_info                  *hw_info            = tm_tree_get_hw_info(tree);
    tm_sched_list               *schedulerList      = &tree->schedulerList;
    tm_sched                    *node               = &schedulerList->schedulerNode[node_idx];
    uint16_t                     node_id;
    uint8_t                      node_type;

    if (hw_info == NULL)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "tm_util_sched_update_input_bitmap_to_hw  : hw_info == NULL  -  NOP = %d - Nothing to do\n", 0);
        return BCM_ERR_OK;      /* No HW linked to the tree ==> No mod */
    }

    /* Update node bitmap to HW */
    node_id   = node->nodeId;
    node_type = node->type & TYPE_MASK;

    drv_gsu_mod_sched_context_input_bitmap(node, node_type, hw_info->node_context_base_address, node_id, action, source_object, connection_bitmap);

    return BCM_ERR_OK;
}
#endif

bcmos_errno tm_util_object_list_apply_or_revert(tm_tree *tree, int error_code)
{
    /**********************************************************************************/
    /* Depending on error_code,                                                       */
    /*     - apply  prepared     hw_object_list  modifications to HW memory           */
    /*     - revert already-made int_object_list modifications to internal structures */
    /**********************************************************************************/
    if (error_code == NO_ERROR)
        _tm_util_object_list_apply_to_hw(tree, tree->hw_object_list);
    else
        _tm_util_object_list_revert_to_int(tree, tree->int_object_list);

    tm_util_object_list_release(tree);

    return BCM_ERR_OK;
}

int tm_find_first_bit(uint32_t *occupancy, int start_idx, int end_idx, int bit_val, int inc)
{
    uint32_t mask, first_mask;
    uint32_t val;
    int      fact = inc ? 1 : -1;       /* Dependent on increment or decrement search */

    int      idx      = -1;
    int      rel_idx  = start_idx &  BITMAP_OCCUP_MASK;
    int      base_idx = start_idx & ~BITMAP_OCCUP_MASK;

    if ((start_idx < 0) || (start_idx >= end_idx))
        return -1;

    occupancy += (base_idx >> BITMAP_OCCUP_NB_BIT_LOG2);
    val        = bit_val ? 0 : 0xFFFFFFFF;
    mask       = 0xFFFFFFFF;

    if (inc)
        first_mask = (mask << rel_idx);
    else
        first_mask = (rel_idx < 31) ? ~(mask << (rel_idx + 1)) : 0xFFFFFFFF;

    /* Find first element containing a bit equal to bit_val */
    if ((*occupancy & first_mask) == (val & first_mask))
    {
        rel_idx = inc ? 0 : 31;
        do
        {
            base_idx  += fact * (1 << BITMAP_OCCUP_NB_BIT_LOG2);
            occupancy += fact;;
        } while ((base_idx >= 0) && (base_idx < end_idx) && ((*occupancy & mask) == (val & mask)));
    }

    if ((base_idx >= 0) && (base_idx < end_idx))
    {
        /* Find the first bit index corresponding to bival - Per construction, it is guaranteed there is one in current (*occupancy) */ 
        while (((*occupancy >> rel_idx) & 0x1) != (uint32_t)bit_val)
            rel_idx += fact;

        if ((base_idx + rel_idx) < end_idx)
            idx = base_idx + rel_idx;
    }

    return idx;
}

int tm_find_first_segment(uint32_t *occupancy, int *start_idx, int end_idx, int val)
{
    /*****************************************************************************************/
    /* All idx are expressed in bit unit                                                     */
    /* Returns: Segment start index in *segment_start_idx and segment length as return value */
    /*****************************************************************************************/
    uint32_t bitVal;
    int      i;
    int      idx[2]  = {-1,-1};

    if ((*start_idx < 0) || (*start_idx >= end_idx))
        return 0;

    bitVal = val ? 1 : 0;

    for (i = 0; i < 2; i++)
    {
        idx[i] = tm_find_first_bit(occupancy, *start_idx, end_idx, bitVal, 1);

        if (idx[i] == -1)
        {
            if (i==0)
                return 0;
            else
                idx[i] = end_idx;
        }

        /* Prepare looking for segment end */
        *start_idx = idx[i];
        bitVal     = val ? 0 : 1;
    }

    *start_idx = idx[0];

    return (idx[1]-idx[0]);
}

void update_occupancy(tm_occupancy_state *occupancy_state, int start_idx, int length, int mark, tm_object_list *object_list, int type)
{
    int       end_idx            = occupancy_state->size;
    int       first_free_idx     = occupancy_state->first_free_idx;
    int       first_all_free_idx = occupancy_state->first_all_free_idx;
    uint32_t *occupancy          = occupancy_state->occupancy;
    int       idx                = start_idx >> BITMAP_OCCUP_NB_BIT_LOG2;
    int       rel_idx            = start_idx  & BITMAP_OCCUP_MASK;
    int       nb_bits            = length;
    tm_occupancy_segment occupancy_segment;

    /* Offset occupancy bitmap to the location of interest */
    occupancy += idx;

    /* Log Scheduler memory occupancy status prior to the modification */
    occupancy_segment.occupancy[0] = occupancy[0];
    if ((rel_idx+length) > BITMAP_OCCUP_NB_BIT)
    {
        occupancy_segment.occupancy[1] = occupancy[1];
        occupancy_segment.nb_word      = 2;
    }
    else
    {
        occupancy_segment.occupancy[1] = 0;
        occupancy_segment.nb_word      = 1;
    }
    tm_util_object_list_add_entry(object_list, type, TM_OBJECT_INIT, idx, &occupancy_segment);

    /* Update memory occupancy bitmap */
    while (nb_bits > 0)
    {
        if (mark)
            *occupancy |=  (1<<rel_idx);
        else
            *occupancy &= ~(1<<rel_idx);
        nb_bits--;
        rel_idx++;
        if (rel_idx == BITMAP_OCCUP_NB_BIT)
        {
            occupancy++;
            rel_idx = 0;
        }
    }

    /* Update first_free_idx & first_all_free_idx */
    if (mark)
    {
        if (start_idx <= first_free_idx)
        {
            first_free_idx = tm_find_first_bit(occupancy_state->occupancy,first_free_idx,end_idx, 0, 1);
            occupancy_state->first_free_idx = (first_free_idx>=0) ? first_free_idx : end_idx;
        }
        occupancy_state->first_all_free_idx  = MAX(first_all_free_idx,(start_idx+length));
    }
    else
    {
        occupancy_state->first_free_idx = MIN(first_free_idx,start_idx);
        if ((start_idx+length) >= first_all_free_idx)
        {
            first_all_free_idx = tm_find_first_bit(occupancy_state->occupancy,first_all_free_idx-1,end_idx, 1, 0);
            occupancy_state->first_all_free_idx  = (first_all_free_idx >=0) ? (first_all_free_idx+1) : 0;
        }
    }
}

void update_free_segment_pointers(tm_occupancy_state *occupancy_state, uint16_t *segment_ptr, uint16_t *segment_length, uint8_t *segment_min_size, int nb_segment, uint16_t *largest_segment_length)
{
    /*******************************************************************************************************************/
    /* Characterize the memory space described by the occupancy state                                                  */
    /* It looks for <nb_segment> segments of <x> consecutive free locations corresponding to:                          */
    /*     * Smallest possible segment length but with length <x> >= segment_min_size[i]                               */
    /*     * In case of two segments of identical length, select the one with lowest start pointer                     */
    /* A last segment (segment_ptr[nb_segment]) is searched for, corresponding the largest one with lowest start ptr.  */
    /*******************************************************************************************************************/
    uint32_t *occupancy          = occupancy_state->occupancy;
    uint16_t  first_free_idx     = occupancy_state->first_free_idx;
    uint16_t  first_all_free_idx = occupancy_state->first_all_free_idx;
    uint16_t  end_idx            = occupancy_state->size;

    uint16_t  free_segment_ptr[NB_FREE_SEGMENT_MAX];
    uint16_t  free_segment_length[NB_FREE_SEGMENT_MAX];
    uint16_t  largest_free_segment[2] = { 0, 0};
    uint32_t  ptr_largest;
    uint32_t  ptr_to_find;
    int       last_segment;
    int       start_idx;
    int       stop_idx;
    int       length;
    int       i;

    /* Initialize variables */
    last_segment = nb_segment - 1;
    ptr_largest  = (1 << nb_segment);
    ptr_to_find  = (1 << (nb_segment+1)) - 1;
    for (i = 0; i < NB_FREE_SEGMENT_MAX; i++)
    {
        free_segment_ptr[i]    = NO_DATA;
        free_segment_length[i] = NO_DATA;
    }
    free_segment_length[last_segment] = 0;

    /* Consider the potential free segment between the last location used and the end of the memory space */
    start_idx = first_all_free_idx;
    length    = end_idx - first_all_free_idx;
    for (i = 0; i < nb_segment; i++)
    {
        if (length >= (int)segment_min_size[i])
        {
            free_segment_ptr[i]    = start_idx;
            free_segment_length[i] = length;
        }
    }
    largest_free_segment[1] = length;

    /* Consider the memory space in [first_free_idx:first_all_free_idx[ */
    start_idx = first_free_idx;
    stop_idx  = first_all_free_idx;
    if (free_segment_length[last_segment] >= (stop_idx - start_idx))
        ptr_to_find &= ~(1 << last_segment);

    while (ptr_to_find && (start_idx < stop_idx))
    {
        /* Look for the first free memory segment */
        length = tm_find_first_segment(occupancy, &start_idx, stop_idx, 0);

        /* Check if there are still free memory segment */
        if (length <= 0)
            break;

        /* Update largest_free_segment[0] */
        if (ptr_largest)
        {
            if (length > largest_free_segment[0])
                largest_free_segment[0] = length;
            if ((stop_idx - start_idx) <= (length + largest_free_segment[0]))
            {
                ptr_to_find &= ~ptr_largest;
                ptr_largest  = 0;
            }
        }

        /* Update free_segment_ptr[i] */
        i = 0;
        while ((ptr_to_find & ~ptr_largest) && (i < nb_segment))
        {
            if ((ptr_to_find & (1 << i)) && (length >= (int)segment_min_size[i]))
            {
                if (((length <  free_segment_length[i]) && (i <  last_segment)) ||
                    ((length >  free_segment_length[i]) && (i == last_segment)) ||
                    ((length == free_segment_length[i]) && (start_idx < free_segment_ptr[i]))
                   )
                {
                    free_segment_ptr[i]    = start_idx;
                    free_segment_length[i] = length;
                    if (((i <  last_segment) && (length == (int)segment_min_size[i])) ||
                        ((i == last_segment) && ((stop_idx - start_idx) <= (length << 1)))
                       )
                        ptr_to_find &= ~(1 << i);
                }
            }
            i++;
        }
    
        /* Increment currId for next loop */
        start_idx += length;
    }
  
    /* Update free segment pointers and lengths */
    for (i = 0; i < nb_segment; i++)
    {
      segment_ptr[i]    = free_segment_ptr[i];
      if (segment_length != NULL)
          segment_length[i] = free_segment_length[i];
    }

    if (largest_segment_length)
    {
        largest_segment_length[0] = largest_free_segment[0];
        largest_segment_length[1] = largest_free_segment[1];
    }

#if 0
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "update_free_segment_pointers  : idx[begin:start:stop:end] = [ %4d : %4d : %4d : %4d ]\n", 0, first_free_idx, first_all_free_idx, end_idx);
    for (i = 0; i < nb_segment; i++)
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "                              : Free segment[i=%1d]   : [start_idx:length] = [ %4d : %4d ]  -  min length = %4d\n", i, free_segment_ptr[i], free_segment_length[i], (int)segment_min_size[i]);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_util_log_id, "                              : Free segment        : Largest[0:1]       = [ %4d : %4d ]\n", largest_free_segment[0], largest_free_segment[1]);
#endif
}

void tm_util_bitmap_set_bit(uint8_t *bitmap, int size, int start, int stop)
{
    int nb_bit;
    int nb;

    if ((stop < 0) || (size <= start) || (stop < start))
        return;

    start  = MAX(start, 0);
    stop   = MIN(stop , size - 1);
    nb_bit = stop - start + 1;
    bitmap += (start >> 3);
    start  &= 0x7;

    while (nb_bit)
    {
        nb = MIN((start+nb_bit),8) - start;
        *bitmap |= (uint8_t)((1 << (start + nb)) - (1 << start));
        nb_bit -= nb;
        start   = 0;
        bitmap++;
    }
}

void tm_util_bitmap_unset_bit(uint8_t *bitmap, int size, int start, int stop)
{
    int nb_bit;
    int nb;

    if ((stop < 0) || (size <= start) || (stop < start))
        return;

    start  = MAX(start, 0);
    stop   = MIN(stop , size - 1);
    nb_bit = stop - start + 1;
    bitmap += (start >> 3);
    start  &= 0x7;

    while (nb_bit)
    {
        nb = MIN((start+nb_bit),8) - start;
        *bitmap &= ~(uint8_t)((1 << (start + nb)) - (1 << start));
        nb_bit -= nb;
        start   = 0;
        bitmap++;
    }
}

void tm_util_bitmap_init(uint8_t *bitmap, int size, uint8_t val)
{
  int nb_byte = (size + 7) >> 3;

  val = val ? 0xFF : 0;
  memset(bitmap, val, nb_byte);
  if (val && (size & 0x7))
      bitmap[nb_byte-1] &= (uint8_t)((1 << (size & 0x7)) - 1);
}

void tm_util_bitmap_copy(uint8_t *dst_bitmap, uint8_t *src_bitmap, int dst_size, int src_size, int start, int stop)
{
    int nb_bit;
    int nb;

    memset(dst_bitmap, 0, ((dst_size + 7) >> 3));

    if ((stop < 0) || (src_size <= start) || (stop < start))
        return;

    start  = MAX(start, 0);
    stop   = MIN(stop , src_size - 1);
    nb_bit = stop - start + 1;
    dst_bitmap += (start >> 3);
    src_bitmap += (start >> 3);
    start  &= 0x7;

    assert(dst_size > stop);

    while (nb_bit)
    {
        nb = MIN((start+nb_bit),8) - start;
        *dst_bitmap = *src_bitmap & (uint8_t)((1 << (start + nb)) - (1 << start));
        nb_bit -= nb;
        start   = 0;
        dst_bitmap++;
        src_bitmap++;
    }
}

bcmos_bool tm_util_bitmap_is_bit_set(uint8_t *bitmap, int size, int start, int stop)
{
    int nb_bit;
    int nb;

    if ((stop < 0) || (size <= start) || (stop < start))
        return BCMOS_FALSE;

    start  = MAX(start, 0);
    stop   = MIN(stop , size - 1);
    nb_bit = stop - start + 1;
    bitmap += (start >> 3);
    start  &= 0x7;

    while (nb_bit)
    {
        nb = MIN((start+nb_bit),8) - start;
        if (*bitmap & (uint8_t)((1 << (start + nb)) - (1 << start)))
            return BCMOS_TRUE;
        nb_bit -= nb;
        start   = 0;
        bitmap++;
    }

    return BCMOS_FALSE;
}

void tm_util_bitmap_right_shift(uint8_t *bitmap, int size, int shift)
{
    int      nb_byte    = (size + 7) >> 3;
    int      idx        = shift >> 3;
    int      lsb_shift  = shift & 0x7;
    int      msb_shift  = 8 - lsb_shift;
    uint8_t  lsb_byte   = ( idx      < nb_byte) ? bitmap[idx    ] : 0;
    uint8_t  msb_byte   = ((idx + 1) < nb_byte) ? bitmap[idx + 1] : 0;
    int      i;

    idx++;
    for (i = 0; i < nb_byte; i++)
    {
        bitmap[i] = (msb_byte << msb_shift) | (lsb_byte >> lsb_shift);

        idx++;
        lsb_byte = msb_byte;
        msb_byte = (idx < nb_byte) ? bitmap[idx] : 0;
    }
}

