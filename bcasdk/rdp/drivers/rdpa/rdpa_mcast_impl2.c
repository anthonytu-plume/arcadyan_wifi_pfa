/*
* <:copyright-BRCM:2019:proprietary:standard
*
*    Copyright (c) 2019 Broadcom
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
 :>
*/

#include "rdd_fw_defs.h"
#include "rdpa_types.h"
#include "rdpa_port_int.h"
#include "rdpa_mcast_basic.h"
#include "rdpa_mcast_common.h"


/* Defining extern to avoid inclusion;
   TODO: Correct place should be a header file that could be shared across RDPA/RDD/UCAST/MCAST */
extern int ucast_prepare_rdd_ip_flow_result(rdpa_ip_flow_result_t * const rdpa_ip_flow_result_p,
                                            bdmf_object_handle port_ingress_obj,
                                            rdd_fc_context_t *rdd_context_entry);
extern int ucast_populate_context_cmd_list_params(rdd_fc_context_t *rdd_context_entry_p,
                                                  rdpa_ip_flow_result_t *const result_p,
                                                  cmd_list_update_params_t *p);

extern int ucast_read_rdd_ip_flow_result(rdd_fc_context_t *rdd_ip_flow_p, 
    rdpa_ip_flow_result_t *rdpa_result_p);

int rdpa_mcast_client_flow_ctx_add(uint8_t *result, rdpa_fc_mcast_flow_t *info)
{
    /* Intentionally no type casting -- these must always be the same */
    rdpa_mcast_flow_t *rdpa_mcast_flow_p = info;
    rdpa_mcast_flow_result_t *rdpa_mcast_result_p = &rdpa_mcast_flow_p->result;
    rdd_fc_context_t *context_entry_p = (rdd_fc_context_t *)(result + sizeof(uint32_t));
    int rc;
    cmd_list_update_params_t cmd_list_params = {};
    int overflow = 0; /* Always start with zero i.e. no context overflow */
    
    /* prepare ip flow result to configure in RDD;
       Note: Command list and related parameters are not copied */
    rc = ucast_prepare_rdd_ip_flow_result(rdpa_mcast_result_p,
                                          rdpa_mcast_flow_p->key.port_ingress_obj,
                                          context_entry_p);
    if (rc)
        return rc;

    /* Build cmd_list_params structure - for ease of sharing across ucast/l2_ucast/mcast */
    rc = ucast_populate_context_cmd_list_params(context_entry_p,
                                                rdpa_mcast_result_p, 
                                                &cmd_list_params);
    if (rc)
        return rc;

    /* Copy over the command list and related parameters except len_64 and q_bytes_cnt */
    rc = rdpa_cmd_list_update_context(&cmd_list_params, &overflow);
    if (rc)
    {
        return BDMF_ERR_OVERFLOW;
    }
    if (overflow)
    {
        /* NOTE: No cntxt_ext support for mcast at this time */
        return BDMF_ERR_NOT_SUPPORTED;
    }

    /* TODO: Can't find a way to hide below two statements into some function cleanly */
    context_entry_p->fc_ucast_flow_context_entry.command_list_length_32 = cmd_list_params.rdd_cmd_list_len_32;
#if defined(USE_NATC_VAR_CONTEXT_LEN)
    rdpa_mcast_result_p->cmd_list_length = cmd_list_params.rdd_cmd_list_len_32 << 2;
#endif
#if CHIP_VER >= RDP_GEN_60
    context_entry_p->fc_ucast_flow_context_entry.q_bytes_cnt = cmd_list_params.rdd_q_bytes_cnt;
#endif
#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(context_entry_p, FC_UCAST_FLOW_CONTEXT_ENTRY_COMMAND_LIST_OFFSET);
#endif

    return rc;
}

int rdpa_mcast_client_flow_ctx_read(uint8_t *result, rdpa_fc_mcast_flow_t *info)
{
    int rc;
    /* Intentionally no type casting -- these must always be the same */
    rdpa_mcast_flow_t *rdpa_mcast_flow_p = info;
    rdpa_mcast_flow_result_t *rdpa_mcast_result_p = &rdpa_mcast_flow_p->result;
    rdd_fc_context_t *context_entry_p = (rdd_fc_context_t *)(result + sizeof(uint32_t));

    rc = ucast_read_rdd_ip_flow_result(context_entry_p, rdpa_mcast_result_p);
    return rc;
}
int rdpa_mcast_client_flow_ctx_write(uint32_t rdd_flow_id, rdpa_fc_mcast_flow_t *info)
{
    /* TODO : What could be modified in client context ?*/
    return BDMF_ERR_NOT_SUPPORTED;
}


/* Since DSL chips can support PON WAN interface too, and for PON link we need a whitelist with VID, we need to update
 * the lookup method to group_ip_src_ip_vid */
extern rdpa_iptv_lookup_method g_iptv_method;
uint32_t rdpa_is_lookup_method_has_vid(void)
{
#ifdef MCAST_WHITELIST_FLTR_LKUP_METHOD_SUPPORT
    return g_iptv_method == iptv_lookup_method_group_ip_src_ip_vid;
#else
    return 1;
#endif
}

