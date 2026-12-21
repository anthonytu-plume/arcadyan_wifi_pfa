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

#include "drv_tm2pp.h"
#include "drv_tm_global.h"
#include "drv_tm_util.h"
#include "data_path_init.h"
#ifndef ONU
#include <system_db_pp.h>
#include "rdp_tm_queue.h"
#include "rdp_port.h"
#endif

extern dev_log_id drv_tm2pp_log_id;

#ifdef ONU
static bcmos_errno _rdp_tm2pp_flow_attachment_management(uint32_t vport_id, int queue_id, tm_queue_set_state *queue_set_state, int qm_id, uint8_t num_queues, uint8_t action, uint32_t *local_qm_q_idx)
#else
static bcmos_errno _rdp_tm2pp_flow_attachment_management(const bcmolt_rdp_tm_queue_key *key, bcmolt_rdp_qm_id_e qm_id, uint8_t num_queues, uint8_t action, uint16_t *local_qm_q_idx)
#endif
{
#ifndef ONU
    bcmolt_vport_id_e          vport_id           = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
    int                        queue_id           = (int)key->queue_id;
    int                        qm_id_internal     = tm_global_convert_to_internal_qm_id(qm_id);
    tm_queue_set_state         q_set_state[2];
    tm_queue_set_state        *queue_set_state;
    uint16_t                   connected_count    = 0;
#else
    int                        qm_id_internal     = qm_id;
#endif
    bcmos_bool                 is_flushed;
    bcmos_errno                err = BCM_ERR_OK;
    uint32_t                   _qm_local_q_idx;
    uint8_t                    id_connect[NB_BYTE_ID_CONNECT_EXT];
    uint8_t                    id_select[NB_BYTE_ID_CONNECT_EXT];
    uint8_t                    flush_bitmap[NB_BYTE_ID_CONNECT_EXT];
    int                        length;
    int                        l4s_queue_id;
    int                        id;
    int                        i,nb;

    /* BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO, "FUNCTION %s: num_queues = %d - Start\n", __FUNCTION__, num_queues); */

    if (!data_path_vport_is_valid(vport_id) || !data_path_vport_is_configured(vport_id))
    {
        BCM_LOG_TM_DBG(DEV_LOG_LEVEL_ERROR, drv_tm2pp_log_id, "rdp_tm2pp_flow_attachment_management: vport issue!!! - is_valid = %d is_configured = %d - ALARM\n", data_path_vport_is_valid(vport_id), data_path_vport_is_configured(vport_id));
        return BCM_ERR_PARM;
    }

    *local_qm_q_idx = NO_DATA;
    tm_util_bitmap_init(id_select   , NB_QUEUE_ID_EXT, 0);
    tm_util_bitmap_init(flush_bitmap, NB_QUEUE_ID_EXT, 0);

    /* Function applies to one and only one QM */
#ifndef ONU
    if ((qm_id != BCMOLT_RDP_QM_ID_E_DS_QM) && (qm_id != BCMOLT_RDP_QM_ID_E_US_QM))
        return BCM_ERR_PARM;

    /* Initialize queue_set_state structure */
    err = rdp_tm_queue_get_queue_set_state(key, -1, q_set_state);
    if (err)
        return err;

    /* Select right queue_set_state structure */
    queue_set_state = (qm_id_internal == QM_DS) ? &q_set_state[0] : &q_set_state[1];

#if 0
    bcmos_printf("rdp_tm2pp_flow_attachment_management: queue_set_state[local_qm_q_idx:length:l4s_queue_id:#con] = [ 0x%8x %3d %3d %3d ] - num_queues = %3d action = %1d\n",
        queue_set_state->local_qm_q_idx, queue_set_state->length, queue_set_state->l4s_queue_id, queue_set_state->connected_count, num_queues, action);
    bcmos_printf("rdp_tm2pp_flow_attachment_management: queue_set_state - bitmap[15:0] = 0x00 %02x%02x%02x%02x %02x%02x%02x%02x %02x%02x%02x%02x %02x%02x%02x%02x\n",
        queue_set_state->id_connect[15], queue_set_state->id_connect[14], queue_set_state->id_connect[13], queue_set_state->id_connect[12], queue_set_state->id_connect[11], queue_set_state->id_connect[10], queue_set_state->id_connect[ 9], queue_set_state->id_connect[ 8],
        queue_set_state->id_connect[ 7], queue_set_state->id_connect[ 6], queue_set_state->id_connect[ 5], queue_set_state->id_connect[ 4], queue_set_state->id_connect[ 3], queue_set_state->id_connect[ 2], queue_set_state->id_connect[ 1], queue_set_state->id_connect[ 0]);
#endif
#endif

    _qm_local_q_idx = queue_set_state->local_qm_q_idx;
    length          = queue_set_state->length;
    l4s_queue_id    = queue_set_state->l4s_queue_id;
    tm_util_bitmap_copy(id_connect, queue_set_state->id_connect, NB_QUEUE_ID_EXT, NB_QUEUE_ID, 0, NB_QUEUE_ID - 1);

    if ((num_queues == 0) || ((num_queues != FULL_QUEUE_SET) && ((num_queues > length) || !tm_util_bitmap_is_bit_set(id_connect, NB_QUEUE_ID_EXT, queue_id, queue_id))))
    {
        bdmf_session_print(NULL, " _rdp_tm2pp_flow_attachment_management : [num_queues:length:queue_id] = [ %d %d %d ] - err = %d - ALARM\n", num_queues, length, queue_id, BCM_ERR_PARM);
        return BCM_ERR_PARM;
    }

    if (num_queues == FULL_QUEUE_SET)
    {
        num_queues = length;
        tm_util_bitmap_copy(id_select, id_connect, NB_QUEUE_ID_EXT, NB_QUEUE_ID_EXT, 0, NB_QUEUE_ID_EXT - 1);
    }
    else
    {
        i  = queue_id;
        nb = 0;
        while (i < NB_QUEUE_ID_EXT)
        {
          if (tm_util_bitmap_is_bit_set(id_connect, NB_QUEUE_ID_EXT, i, i))
          {
              nb++;
              if (nb == num_queues)
              {
                tm_util_bitmap_copy(id_select, id_connect, NB_QUEUE_ID_EXT, NB_QUEUE_ID_EXT, queue_id, i);
                break;
              }
          }
          i++;
        }
        if (nb < num_queues)
        {
            bdmf_session_print(NULL, " _rdp_tm2pp_flow_attachment_management : nb = %d < %d = num_queues - err = %d - ALARM\n", nb, num_queues, BCM_ERR_PARM);
            return BCM_ERR_PARM;
        }
    }

    /* A L4S queue is implemented as 2 queues */
    if (l4s_queue_id >= 0)
    {
        /* Queue set contains one extra queue. ==> Adapt bitmap */
        tm_util_bitmap_set_bit(id_connect, NB_QUEUE_ID_EXT, l4s_queue_id + 1, l4s_queue_id + 1);
        if (tm_util_bitmap_is_bit_set(id_select, NB_QUEUE_ID_EXT, l4s_queue_id, l4s_queue_id))
            tm_util_bitmap_set_bit(id_select, NB_QUEUE_ID_EXT, l4s_queue_id + 1, l4s_queue_id + 1);
        else
            l4s_queue_id = -1;
    }

    /* Attach/detach queue flows and assign *local_qm_q_idx */
    id = 0;
    while (tm_util_bitmap_is_bit_set(id_select, NB_QUEUE_ID_EXT, id, NB_QUEUE_ID_EXT - 1))
    {
        if (tm_util_bitmap_is_bit_set(id_select, NB_QUEUE_ID_EXT, id, id))
        {
            if (*local_qm_q_idx == NO_DATA)
            {
                *local_qm_q_idx = _qm_local_q_idx;
                if (action == FLOW_NOP)
                    return BCM_ERR_OK;

#ifndef ONU
                err = err ? err : tm_global_get_queue_connected_count(key, qm_id, _qm_local_q_idx, 1, &connected_count);
                /* dont increase connected count beyond 1 on reserved queues  */
                if ((action == FLOW_ATTACH) && (key->tm_sched_node_id == BCMOLT_RDP_TM_SCHED_NODE_ID_RESERVED_NODE) && connected_count)
                    return BCM_ERR_OK;
#endif
            }
            if (action == FLOW_ATTACH)
            {
                /* BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO, "FUNCTION %s: Run tm_global_queue_attach_flow - [qm_id_internal:loc_q_idx ] = [ %2d 0x%8x ]\n", __FUNCTION__, qm_id_internal, _qm_local_q_idx); */
#ifdef ONU
                err = err ? err : tm_global_queue_attach_flow(vport_id, qm_id_internal, _qm_local_q_idx);
#else
                err = err ? err : tm_global_queue_attach_flow(key, qm_id_internal, _qm_local_q_idx);
#endif
            }
            else
            {
                is_flushed = BCMOS_FALSE;
                /* BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO, "FUNCTION %s: Run tm_global_queue_detach_flow - [qm_id_internal:loc_q_idx ] = [ %2d 0x%8x ]\n", __FUNCTION__, qm_id_internal, _qm_local_q_idx); */
#ifdef ONU
                err = err ? err : tm_global_queue_detach_flow(vport_id, qm_id_internal, _qm_local_q_idx, &is_flushed);
#else
                err = err ? err : tm_global_queue_detach_flow(key, qm_id_internal, _qm_local_q_idx, &is_flushed);
#endif
                if (is_flushed)
                    tm_util_bitmap_set_bit(flush_bitmap, NB_QUEUE_ID_EXT, (_qm_local_q_idx - (*local_qm_q_idx)), (_qm_local_q_idx - (*local_qm_q_idx)));
            }
        }
        if (tm_util_bitmap_is_bit_set(id_connect, NB_QUEUE_ID_EXT, id, id))
            _qm_local_q_idx++;
        id++;
    }

    if ((!err) && tm_util_bitmap_is_bit_set(flush_bitmap, NB_QUEUE_ID_EXT, 0, NB_QUEUE_ID_EXT - 1))
    {
        /* BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO, "FUNCTION %s: Run tm_global_queue_detach_flow - [qm_id_internal:base_q_idx] = [ %2d 0x%8x ] - Detach\n", __FUNCTION__, qm_id_internal, *local_qm_q_idx); */
#ifdef ONU
        err = err ? err : tm_global_wait_empty_queues(vport_id, qm_id_internal, *local_qm_q_idx, flush_bitmap);
        err = err ? err : tm_global_queue_detach_entry(vport_id, qm_id_internal, *local_qm_q_idx, flush_bitmap);
#else
        err = err ? err : tm_global_wait_empty_queues(rdp_port_mapping_port_to_vport(key->port_type, key->port_index), qm_id_internal, *local_qm_q_idx, flush_bitmap);
        err = err ? err : tm_global_queue_detach_entry(key, qm_id_internal, *local_qm_q_idx, flush_bitmap);
#endif
    }

    /* BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO, "FUNCTION %s: num_queues = %d - Stop\n", __FUNCTION__, num_queues); */
    return err;
}

#ifdef ONU
bcmos_errno rdp_tm2pp_get_qm_queue_base_attach_flow(uint32_t vport_id, int queue_id, tm_queue_set_state *queue_set_state, int qm_id, uint8_t num_queues, bcmos_bool attach_flow, bcmos_bool global_q, uint32_t *qm_q_idx)
#else
bcmos_errno rdp_tm2pp_get_qm_queue_base_attach_flow(const bcmolt_rdp_tm_queue_key *key, bcmolt_rdp_qm_id_e qm_id, uint8_t num_queues, bcmos_bool attach_flow, bcmos_bool global_q, uint16_t *qm_q_idx)
#endif
{
#ifdef ONU
    bcmos_errno rc = _rdp_tm2pp_flow_attachment_management(vport_id, queue_id, queue_set_state, qm_id, num_queues, (attach_flow ? FLOW_ATTACH : FLOW_NOP), qm_q_idx);
#else
    bcmos_errno rc = _rdp_tm2pp_flow_attachment_management(key, qm_id, num_queues, (attach_flow ? FLOW_ATTACH : FLOW_NOP), qm_q_idx);
#endif
    if (global_q)
    {
        uint32_t global_q_base = 0;
#ifndef ONU
        bcmolt_vport_id_e vport_id = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
#endif
        rc = rc ? rc : tm_global_get_phy_port_qm_global_q_base(vport_id, qm_id, &global_q_base, NULL);
        *qm_q_idx += global_q_base;
    }
    return rc;
}

#ifdef ONU
bcmos_errno rdp_tm2pp_detach_flow_from_queue(uint32_t vport_id, int queue_id, tm_queue_set_state *queue_set_state, int qm_id, uint8_t num_queues, bcmos_bool global_q, uint32_t *qm_q_idx)
#else
bcmos_errno rdp_tm2pp_detach_flow_from_queue(const bcmolt_rdp_tm_queue_key *key, bcmolt_rdp_qm_id_e qm_id, uint8_t num_queues, bcmos_bool remove_internal_objects)
#endif
{
#ifdef ONU
    bcmos_errno rc = _rdp_tm2pp_flow_attachment_management(vport_id, queue_id, queue_set_state, qm_id, num_queues, FLOW_DETACH, qm_q_idx);

    if (global_q)
    {
        uint32_t global_q_base = 0;

        rc = rc ? rc : tm_global_get_phy_port_qm_global_q_base(vport_id, qm_id, &global_q_base, NULL);
        *qm_q_idx += global_q_base;
    }
    return rc;
#else
    uint16_t local_qm_q_idx;
    /* dont detach on reserved queues unless explicitly flagged */
    if ((key->tm_sched_node_id == BCMOLT_RDP_TM_SCHED_NODE_ID_RESERVED_NODE) && !(remove_internal_objects))
        return BCM_ERR_OK;
    else
        return _rdp_tm2pp_flow_attachment_management(key, qm_id, num_queues, FLOW_DETACH, &local_qm_q_idx);
#endif
}
