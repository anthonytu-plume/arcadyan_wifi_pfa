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


#ifndef _DRV_TM2PP_H_
#define _DRV_TM2PP_H_

#include "drv_tm_type_mapping.h"

#define FLOW_NOP        0
#define FLOW_ATTACH     1
#define FLOW_DETACH     2

#define FULL_QUEUE_SET  0xFF

#ifdef ONU
bcmos_errno rdp_tm2pp_get_qm_queue_base_attach_flow(uint32_t vport_id, int queue_id, tm_queue_set_state *queue_set_state, int qm_id, uint8_t num_queues, bcmos_bool attach_flow, bcmos_bool global_q, uint32_t *qm_q_idx);
bcmos_errno rdp_tm2pp_detach_flow_from_queue       (uint32_t vport_id, int queue_id, tm_queue_set_state *queue_set_state, int qm_id, uint8_t num_queues, bcmos_bool global_q, uint32_t *qm_q_idx);
#else
bcmos_errno rdp_tm2pp_get_qm_queue_base_attach_flow(const bcmolt_rdp_tm_queue_key *key, bcmolt_rdp_qm_id_e qm_id, uint8_t num_queues_in_set, bcmos_bool attach_flow, bcmos_bool global_q, uint16_t *local_qm_q_idx);
bcmos_errno rdp_tm2pp_detach_flow_from_queue       (const bcmolt_rdp_tm_queue_key *key, bcmolt_rdp_qm_id_e qm_id, uint8_t num_queues_in_set, bcmos_bool remove_internal_objects);
#endif
#endif
