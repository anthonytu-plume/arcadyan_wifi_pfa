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

#include <rdpa_api.h>
#include "rdpa_mcast_basic.h"
#include "rdpa_mcast_common.h"
#include "rdpa_int.h"
#include "rdd_iptv.h"
#include "rdp_drv_hash.h"
#include "rdp_drv_natc.h"
#include "rdd_natc.h"
#include "rdpa_port_int.h"

#include "rdpa_ip_class_int.h"
#include "rdpa_l2l3_common_ex.h"
#include "rdd_ip_class.h"
#include "rdpa_iptv_ex.h"

extern struct bdmf_object *iptv_object;

/*****************************************************************************************************************/
/* Mcast Flows                                                                                                   */
/*****************************************************************************************************************/

int rdpa_mcast_client_flow_ctx_read(uint8_t *result, rdpa_fc_mcast_flow_t *info)
{
    tunnel_info_t ti = {};
    /* swap back results to use decompose function */
#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(result, sizeof(FLOW_CACHE_CONTEXT_ENTRY_STRUCT));
#endif 
    return l2l3_decompose_flow_context(&info->result, result, NATC_TBL_IDX_MCAST, RDD_FLOW_ID_INVALID, 1, 0, &ti);
}

int rdpa_mcast_client_flow_ctx_add(uint8_t *result, rdpa_fc_mcast_flow_t *info)
{
    int rc;
    /* XXX: Rewrite l2l3_flow_write to support adding flow */
    bdmf_boolean is_ecn_remark_en = 0;
    rdd_fc_context_t rdd_ip_flow_ctx = {};
    bdmf_ip_family ip_family = info->key.key.mcast_group.l3.gr_ip.family;
    tunnel_info_t ti = {};

    if (bdmf_mac_is_zero(&info->key.key.mcast_group.mac)) /* L3 */
        is_ecn_remark_en = (ip_family == bdmf_ip_family_ipv6) && rdd_ecn_remark_enable_get();
    else
        is_ecn_remark_en = 0;
    rc = l2l3_prepare_rdd_flow_result(rdpa_fc_flow_mcast, rdpa_dir_ds,
        ip_family, &info->result, &rdd_ip_flow_ctx, 1, is_ecn_remark_en, &ti);
    if (rc)
        return rc;

    rdd_ip_class_result_entry_compose(&rdd_ip_flow_ctx, result, rdpa_dir_ds);

    return 0;
}

int rdpa_mcast_client_flow_ctx_write(uint32_t rdd_flow_id, rdpa_fc_mcast_flow_t *info)
{
    tunnel_info_t ti = {};
    return l2l3_flow_write(NULL, rdd_flow_id, info, rdpa_fc_flow_mcast, &ti);
}


uint32_t rdpa_is_lookup_method_has_vid(void)
{
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(iptv_object);

    return (iptv_cfg->lookup_method == iptv_lookup_method_group_ip_src_ip_vid) ||
        (iptv_cfg->lookup_method == iptv_lookup_method_mac_vid);
}

