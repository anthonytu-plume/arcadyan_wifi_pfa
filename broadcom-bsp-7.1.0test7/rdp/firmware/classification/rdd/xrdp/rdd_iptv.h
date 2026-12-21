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


#ifndef _RDD_IPTV_H
#define _RDD_IPTV_H

#include "rdd.h"
#include "rdd_common.h"
#include "rdd_natc.h"
#include "rdpa_types.h"

#define CONFIG_RUNNER_IPTV_LKUP_KEY_INCLUDE_SRC_PORT

#if defined(PKTRUNNER_IMPL2)
#include "rdpa_ucast.h"
#include "rdpa_mcast.h"
#endif

#define RDP_VLAN_TPID_MASK 0xFFFF0000
#define RDP_VLAN_VID_DEI_PBIT_MASK 0xFFFF
#define RDP_VLAN_DEI_MASK (1 << 12)
#define RDP_VLAN_PBIT_MASK 0xE000

typedef struct iptv_params
{
    uint32_t key_offset;
    uint32_t hash_tbl_idx;
} iptv_params_t;

/** IPTV channel key.\n
  */
typedef struct
{
    rdpa_mcast_group_t mcast_group; /**< Multicast Group Address Can be either L2 or L3 */
    uint16_t vid;                   /**< VID used for multicast stream (channel). */
#if defined(CONFIG_RUNNER_IPTV_LKUP_KEY_INCLUDE_SRC_PORT)
    rdd_vport_id_t rdd_vport;                  /**< Received Interface (For Multi Wan only)*/
#endif
    uint16_t inner_vid;
    uint8_t num_vlan_tags;
} rdd_hash_channel_key_t;

typedef struct
{
#if defined(PKTRUNNER_IMPL2)
    IPTV_GPE_BASED_RESULT_STRUCT gpe;
    uint8_t replications;
#endif
    uint64_t egress_port_vector;
    uint16_t ic_context;
    rdd_hash_channel_key_t rdd_key;
#define mc_key_vid rdd_key.vid
#define mc_key_mac rdd_key.mcast_group.mac
#define mc_key_gr_ip rdd_key.mcast_group.l3.gr_ip
#define mc_key_src_ip rdd_key.mcast_group.l3.src_ip
#define mc_egress_port_vector egress_port_vector
#define mc_ic_context ic_context
#define mc_key_rdd_vport rdd_key.rdd_vport
} rdd_iptv_entry_t;

#define IPTV_DDR_CTX_TBL (RDD_IPTV_DDR_CONTEXT_TABLE_SIZE * sizeof(IPTV_DDR_CONTEXT_ENTRY_STRUCT))

#define HASH_RESULT_KEY_ENTRY_WIDTH (HASH_RESULT_MATCH_INDEX_F_WIDTH + HASH_RESULT_MATCH_ENGINE_F_WIDTH)
#define IPTV_CHANNEL_INDEX_GET(key_idx, ctx_idx) ((ctx_idx << (HASH_RESULT_KEY_ENTRY_WIDTH)) | (key_idx & ((1 << HASH_RESULT_KEY_ENTRY_WIDTH) - 1)))

#define IPTV_CTX_INDEX_GET(channel_idx)          (channel_idx >> (HASH_RESULT_KEY_ENTRY_WIDTH))
#define IPTV_KEY_INDEX_GET(channel_idx)          (channel_idx & ((1 << HASH_RESULT_KEY_ENTRY_WIDTH) - 1))

int rdd_iptv_module_init(const rdd_module_t *module);
void rdd_iptv_lkp_method_set(rdpa_iptv_lookup_method method);
int rdd_iptv_ctx_table_ddr_init(uint16_t fpm_min_pool_size);
void rdd_iptv_ctx_table_ddr_destroy(void);
int rdd_iptv_ddr_context_entry_get(IPTV_DDR_CONTEXT_ENTRY_STRUCT *ddr_ctx_entry, uint32_t entry_idx);

void rdd_iptv_hash_key_entry_compose(rdd_hash_channel_key_t *key, IPTV_HASH_LKP_ENTRY_STRUCT *hash_key_entry);
void rdd_common_l3_hash_key_entry_compose(rdd_hash_channel_key_t *key, IPTV_HASH_LKP_ENTRY_STRUCT *hash_key_entry);
void rdd_iptv_hash_key_entry_decompose(IPTV_HASH_LKP_ENTRY_STRUCT hash_key_entry, rdd_hash_channel_key_t *key);
void rdd_iptv_hash_result_entry_compose(uint32_t ctx_idx, IPTV_HASH_RESULT_ENTRY_STRUCT *hash_result_entry);
void rdd_iptv_hash_result_entry_decompose(IPTV_HASH_RESULT_ENTRY_STRUCT hash_result_entry, uint32_t *ctx_idx);

/* TODO: move to Rdd_mcast_resolution*/
int rdd_iptv_result_entry_add(rdd_iptv_entry_t *iptv_entry, uint8_t *ic_ctx, uint32_t *head_idx, uint32_t ctr,
    uint32_t *entry_idx);
void rdd_iptv_result_entry_modify(rdd_iptv_entry_t *iptv_entry, uint8_t *ic_ctx, uint32_t entry_idx);
int rdd_iptv_result_entry_get(uint32_t ctx_idx, rdd_iptv_entry_t *rdd_iptv_entry, uint8_t *ic_ctx);
int rdd_iptv_result_entry_find(rdd_hash_channel_key_t *key, uint32_t head_idx, uint32_t *entry_idx);
int rdd_iptv_result_entry_delete(uint32_t entry_idx, uint32_t *head_idx, uint32_t *cntr_id);
int rdd_iptv_result_entry_next_idx_get(uint32_t entry_idx, uint32_t *next_idx);
int rdd_iptv_cntr_idx_get(uint32_t entry_idx, uint32_t *cntr_idx);

int rdd_mcast_master_flow_ctx_compose(rdpa_fc_mcast_flow_t *info, uint8_t *connection_entry, bdmf_number policer_index);
void rdd_mcast_decompose_master(uint8_t *result, rdpa_fc_mcast_flow_t *info, bdmf_number *hw_policer_idx);
void rdd_mcast_key_exclude_fields_set(uint32_t mcast_key_exclude_fields);
void rdd_mcast_keys_mask_get(uint16_t *etype_key_mask, uint16_t *vlan_key_mask);
void _rdd_trace_multicast_flow_key(NAT_CACHE_MC_LKP_ENTRY_STRUCT *lkp_entr);
uint32_t rdd_prepare_vlans_crc(rdpa_fc_mcast_flow_key_t *key);

static inline uint16_t mcast_flow_etype_key_masked_get(uint16_t etype_key, uint32_t mcast_key_exclude_fields)
{
    if (mcast_key_exclude_fields & rdpa_mcast_flow_key_exclude_etype_field)
        etype_key = 0;

    return etype_key;
}
typedef struct
{
    uint32_t natc_control;
    MASTER_MC_FLOW_CACHE_CONTEXT_ENTRY_STRUCT  ctx;
} master_mc_flow_cache_context_t;


static inline uint16_t mcast_flow_vlan_key_masked_get(uint16_t vlan_key, uint32_t mcast_key_exclude_fields)
{
    if (mcast_key_exclude_fields & rdpa_mcast_flow_key_exclude_pbit_field)
        vlan_key &= ~RDP_VLAN_PBIT_MASK;

    if (mcast_key_exclude_fields & rdpa_mcast_flow_key_exclude_dei_field)
        vlan_key &= ~RDP_VLAN_DEI_MASK;

    return vlan_key;
}

#if defined(RDP_UFC) || defined(BCM_DSL_XRDP)
void rdd_mcast_decompose_client(uint8_t *result, rdpa_mcast_flow_t *info);
#endif
#endif /* _RDD_IPTV_H */
