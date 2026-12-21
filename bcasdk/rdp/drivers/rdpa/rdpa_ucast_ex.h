/*
* <:copyright-BRCM:2013-2015:proprietary:standard
* 
*    Copyright (c) 2013-2015 Broadcom 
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

#ifndef _RDPA_UCAST_EX_H
#define _RDPA_UCAST_EX_H

#include <bdmf_dev.h>
#include "rdd.h"
#include "rdd_natc.h"
#include "rdpa_natc_common_ex.h"
#include "rdpa_ucast.h"
#include "rdpa_l2_ucast.h"
#include "rdd_tuple_lkp.h"
#include "rdp_drv_natc.h"
#include "data_path_init.h"
#include "rdpa_flow_idx_pool.h"

/* Must match PACKET_HEADER_OFFSET definition in fw_defs.h */
#if CHIP_VER >= RDP_GEN_100
#define PACKET_HEADER_LENGTH          104
#define PACKET_HEADER_OFFSET          10
#elif !defined(RDP_UFC)
#define PACKET_HEADER_LENGTH          98
#define PACKET_HEADER_OFFSET          62
#else
#define PACKET_HEADER_LENGTH          110
#define PACKET_HEADER_OFFSET          2
#endif

typedef struct
{
    uint32_t natc_control;
    rdd_fc_context_t rdd_ip_flow;
} natc_result_entry_t;

int rdd_connection_entry_add(rdd_ip_flow_t *add_connection, rdpa_traffic_dir direction);

int rdd_connection_entry_delete(bdmf_index flow_entry_index);

int rdd_connection_entry_get(rdpa_traffic_dir direction, uint32_t entry_index,
    rdd_l3_flow_key_t *nat_cache_lkp_entry, bdmf_index *flow_entry_index, rdd_ctx_size *ctx_size);

#if CHIP_VER >= RDP_GEN_60 && defined(USE_NATC_VAR_CONTEXT_LEN)
int rdd_var_ctx_size_to_cmd_list_len(rdd_ctx_size ctx_size, bdmf_boolean is_ctx_ext);
#endif

int rdd_connection_entry_search(rdd_ip_flow_t *get_connection, rdpa_traffic_dir direction,
    bdmf_index *entry_index);

int rdd_context_entry_get(bdmf_index flow_entry_index, rdd_fc_context_t *context_entry);

int rdd_context_entry_modify(rdd_fc_context_t *context, bdmf_index flow_entry_index);

int rdd_context_entry_flwstat_get(bdmf_index flow_entry_index, rdd_fc_context_t *context_entry);

int rdd_l2_connection_entry_add(rdd_l2_flow_t *add_connection, rdpa_traffic_dir direction);

int rdd_l2_connection_entry_delete(bdmf_index flow_entry_index);

int rdd_l2_connection_entry_get(uint32_t entry_index, rdd_l2_flow_key_t *nat_cache_lkp_entry, bdmf_index *flow_entry_index,
    rdd_ctx_size *ctx_size);

int rdd_l2_connection_entry_search(rdd_l2_flow_t *get_connection, rdpa_traffic_dir direction, bdmf_index *entry_index);

int rdd_l2_context_entry_get(bdmf_index flow_entry_index, rdd_fc_context_t *context);

int rdd_l2_context_entry_flwstat_get(bdmf_index flow_entry_index, rdd_fc_context_t *context_entry);

int rdd_l2_context_entry_modify(rdd_fc_context_t *context_entry, bdmf_index entry_index);


#if defined(CONFIG_RUNNER_FPI)
uint8_t fpi_mode_to_natc_tbl_id(rdpa_fpi_mode_t fpi_mode);
rdpa_fpi_mode_t natc_tbl_id_to_fpi_mode(uint8_t natc_tbl_id);
#endif

int rdd_flow_counters_get(bdmf_index flow_entry_index, uint32_t *packets, uint64_t *bytes);

int rdd_l2_flow_counters_get(bdmf_index flow_entry_index, uint32_t *packets, uint64_t *bytes);

void _ucast_prepare_service_queue_params(const rdpa_ip_flow_info_t * const info, rdd_fc_context_t *rdd_context_entry);

void _ucast_read_rdd_ip_flow_tunnel_result(rdd_fc_context_t *rdd_ip_flow_p, rdpa_ip_flow_result_t *rdpa_result_p);
int ucast_read_rdd_ip_flow_result(rdd_fc_context_t *rdd_ip_flow_p, rdpa_ip_flow_result_t *rdpa_result_p);
void _ucast_prepare_rdd_ip_flow_tunnel_result(rdd_fc_context_t *rdd_context_entry, rdpa_ip_flow_result_t *const rdpa_ip_flow_result_p);
int ucast_prepare_rdd_ip_flow_result(rdpa_ip_flow_result_t * const rdpa_ip_flow_result_p, bdmf_object_handle port_ingress_obj, rdd_fc_context_t *rdd_context_entry);
void _ucast_prepare_rdd_ip_flow_key_params(rdd_l3_flow_key_t *dst_entry, const rdpa_ip_flow_key_t *src_entry);
int ucast_populate_context_cmd_list_params(rdd_fc_context_t *rdd_context_entry_p, rdpa_ip_flow_result_t *const result_p, cmd_list_update_params_t *p);
int ucast_attr_flow_add(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index, const void *val, uint32_t size);
int ucast_attr_wl_metadata_val_to_s(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf, uint32_t size);
int ucast_flow_result_is_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, struct bdmf_aggr_type *aggr, struct bdmf_attr *field);

int host_mac_addr_runner_ih_set(uint32_t ih_mac_index, const bdmf_mac_t *mac, int delete_entry);

int host_mac_addr_first_used_fw_index(void);

int ucast_attr_ds_wan_udp_filter_add(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index *index, const void *val, uint32_t size);

int ucast_attr_ds_wan_udp_filter_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index);

int ucast_attr_ds_wan_udp_filter_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size);

int ucast_fc_global_cfg_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size);

int ucast_fc_global_cfg_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);

void ucast_drv_init_ex(void);


/* ucast object private data */
typedef struct {
    uint32_t num_flows;     /**< Number of configured IP flows */
    rdpa_flow_idx_pool_t    *flow_idx_pool_p;
    flow_display_info_t     *flow_disp_info_p;
    bdmf_boolean tos_mflows; /* TOS multi-flows (enable/disable) */
#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    uint32_t                *cntx_ext_flow_idx_p;
#endif
} ucast_drv_priv_t;

#endif /* RDPA_UCAST_EX_H */

