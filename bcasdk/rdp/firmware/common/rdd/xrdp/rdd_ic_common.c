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


#include "rdd.h"
#include "rdd_tcam_ic.h"
#include "rdd_data_structures_auto.h"
#include "rdd_ic_common.h"
#include "rdd.h"

#if defined(RDP_UFC) || defined(XRDP_RGEN6)
void rdd_ic_result_entry_compose(uint16_t index, const rdd_ic_context_t *ctx, uint8_t *entry)
{
    TCAM_CONTEXT_STRUCT context_entry = {};

    context_entry.cntr_id = ctx->cntr_id;
    context_entry.cntr_disable = ctx->cntr_disable;
    context_entry.bytes_cntr_id = ctx->bytes_cntr_id;
    context_entry.bytes_cntr_disable = ctx->bytes_cntr_disable;
    context_entry.iq_priority = ctx->iq_priority;
#if defined(RDP_UFC)
#if defined(CONFIG_RNR_HW_FIREWALL)
    context_entry.ct_override = ctx->ct_override;
#endif
    context_entry.flow_miss = ctx->flow_miss;
#endif
    
    switch (ctx->action)
    {
    case    rdpa_forward_action_forward:
    case    rdpa_forward_action_none:
    case    rdpa_forward_action_skip:
        context_entry.action = ACTION_FORWARD;
#if defined(BCM_DSL_XRDP)
        context_entry.trap_reason = ctx->trap_reason;
#endif        
        break;
    case    rdpa_forward_action_host:
        context_entry.action = ACTION_TRAP;
        context_entry.trap_reason = ctx->trap_reason;
        break;
    case    rdpa_forward_action_drop:
    default:
        context_entry.action = ACTION_DROP;
        break;
    }

    memcpy(entry, &context_entry, sizeof(TCAM_CONTEXT_STRUCT));
}

#else
void rdd_ic_result_entry_compose(uint16_t index, const rdd_ic_context_t *ctx, uint8_t *entry)
{
    RULE_BASED_CONTEXT_ENTRY_STRUCT context_entry = {};

    context_entry.queue = ctx->priority;
    context_entry.to_eth = ctx->to_eth;

    context_entry.flow =  context_entry.to_eth ? ctx->egress_port : ctx->tx_flow;

    context_entry.rule = index;
 
    context_entry.flow_based_forward = 
        (ctx->forw_mode == rdpa_forwarding_mode_flow);
    context_entry.cntr_id = ctx->cntr_id;
#if !defined(BCM_DSL_XRDP)
    context_entry.bytes_cntr_id = ctx->bytes_cntr_id;
    context_entry.bytes_cntr_disable = ctx->bytes_cntr_disable;

    /* action is added dynamically according to policer params */    
#endif

    switch (ctx->action)
    {
    case    rdpa_forward_action_forward:
        context_entry.no_fwd = 0;
        break;
    case    rdpa_forward_action_host:
        context_entry.no_fwd = 1;
        context_entry.no_fwd_action = 1;
        context_entry.trap_reason = ctx->trap_reason;
        break;
#if !defined(BCM_DSL_XRDP)
    case    rdpa_forward_action_skip:
        context_entry.no_fwd = 1;
        context_entry.skip = 1;
        break;
#endif
    case    rdpa_forward_action_drop:
    case    rdpa_forward_action_none:
    default:
        context_entry.no_fwd = 1;
        context_entry.no_fwd_action = 0;
        break;
    }

    memcpy(entry, &context_entry, sizeof(RULE_BASED_CONTEXT_ENTRY_STRUCT));
}
#endif
