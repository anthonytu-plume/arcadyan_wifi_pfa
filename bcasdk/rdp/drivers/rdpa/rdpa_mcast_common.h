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

#ifndef _RDPA_MCAST_COMMON_H_
#define _RDPA_MCAST_COMMON_H_

#include <bdmf_dev.h>
#include "rdpa_api.h"
#include "rdpa_flow_idx_pool.h"
#include "rdd_iptv.h"
#include "rdpa_flow_idx_pool.h"

/* Common HASH accessors for legacy and dynamic learning support */
int __rdpa_mcast_common_channel_hash_add(rdd_iptv_entry_t *rdd_iptv_entry, uint32_t *channel_index, uint8_t *ic_ctx,
    uint32_t cntr_id);
int __rdpa_mcast_common_whitelist_channel_hash_get(uint32_t channel_index, rdd_iptv_entry_t *rdd_iptv_entry,
    uint8_t *ic_ctx);
int __rdpa_mcast_common_channel_hash_del(bdmf_index channel_index, uint32_t *cntr_id);
int __rdpa_mcast_common_channel_hash_find(rdpa_iptv_channel_key_t *key, uint32_t *index);

/* Whitelist management APIs - common for PON and DSL projects */
int rdpa_mcast_common_whitelist_channel_add(rdpa_iptv_channel_key_t *key, bdmf_index *channel_index);
int rdpa_mcast_common_whitelist_channel_del(bdmf_index channel_index);
int rdpa_mcast_common_whitelist_channel_index_find(rdpa_iptv_channel_key_t *key, bdmf_index *channel_index);
int rdpa_mcast_common_whitelist_channel_get(uint32_t channel_index, rdpa_iptv_channel_key_t *key);

int rdpa_mcast_common_master_flow_add(rdpa_fc_mcast_flow_t *info, bdmf_index *index, uint8_t natc_tbl_idx,
    rdpa_flow_idx_pool_t *pool);
int rdpa_mcast_common_master_flow_write(rdpa_fc_mcast_flow_t *info, bdmf_index index, uint8_t natc_tbl_idx,
    rdpa_flow_idx_pool_t *pool);
int rdpa_mcast_common_flow_delete(bdmf_index index, rdpa_flow_idx_pool_t *pool, int *is_master);
int rdpa_mcast_common_flow_read(bdmf_index bdmf_idx, rdpa_flow_idx_pool_t *pool, rdpa_fc_mcast_flow_t *info);
int rdpa_mcast_common_flow_get_next(rdpa_flow_idx_pool_t *pool, bdmf_index *index);
int rdpa_mcast_common_flow_find(rdpa_flow_idx_pool_t *pool, rdpa_fc_mcast_flow_t *info, uint8_t natc_tbl_idx,
    bdmf_index *index);
int rdpa_mcast_common_flow_stat_read(rdpa_flow_idx_pool_t *pool, bdmf_index index, rdpa_stat_t *stat);

int rdpa_mcast_common_client_flow_add(rdpa_fc_mcast_flow_t *info, bdmf_index *index, uint8_t natc_tbl_idx,
    rdpa_flow_idx_pool_t *pool);
int rdpa_mcast_common_client_flow_write(rdpa_fc_mcast_flow_t *info, bdmf_index index, uint8_t natc_tbl_idx,
    rdpa_flow_idx_pool_t *pool);
int rdpa_mcast_static_client_flow_add(rdpa_fc_mcast_flow_t *info, bdmf_index *index, uint8_t natc_tbl_idx,
    rdpa_flow_idx_pool_t *pool);
int rdpa_mcast_static_client_flow_write(rdpa_fc_mcast_flow_t *info, bdmf_index index, uint8_t natc_tbl_idx,
    rdpa_flow_idx_pool_t *pool);

void dump_mcast_key(const rdpa_iptv_channel_key_t *key, int is_l2, bdmf_trace_level_t level);

int _rdpa_mcast_common_rdd_flow_key_compose(rdpa_fc_mcast_flow_key_t *key, uint8_t *key_buf);
int _rdpa_mcast_common_flow_add_to_natc(uint8_t natc_tbl_idx, rdpa_flow_idx_pool_t *pool,
    uint8_t *keyword, uint8_t *keyword_with_len, uint8_t *result, bdmf_index *index);

int rdpa_mcast_client_flow_ctx_read(uint8_t *result, rdpa_fc_mcast_flow_t *info);
int rdpa_mcast_client_flow_ctx_add(uint8_t *result, rdpa_fc_mcast_flow_t *info);
int rdpa_mcast_client_flow_ctx_write(uint32_t rdd_flow_id, rdpa_fc_mcast_flow_t *info);

int is_mcast_key_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
    struct bdmf_aggr_type *aggr, struct bdmf_attr *field);
int is_mcast_key_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
    struct bdmf_aggr_type *aggr, struct bdmf_attr *field);
int is_mcast_key_field_visible_by_method(rdpa_iptv_lookup_method lookup_method, struct bdmf_attr *field);

int mcast_flow_result_is_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
                                       struct bdmf_aggr_type *aggr, struct bdmf_attr *field);

#endif

