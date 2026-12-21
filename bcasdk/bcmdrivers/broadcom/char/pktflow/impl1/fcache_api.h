#ifndef __FCACHE_API_H__
#define __FCACHE_API_H__
/*
<:copyright-BRCM:2025:proprietary:standard

   Copyright (c) 2025 Broadcom 
   All Rights Reserved

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
*/
/*
 *******************************************************************************
 * File Name  : fcache_api.h
 *
 * Description: This file contains all the functions exported by fcache to
 *              Linux character device driver.
 *******************************************************************************
 */

void fcache_evt_flush_flow_dev(void *dev_p, uint32_t *flow_ix,
        uint32_t flow_quota, uint32_t *done_p);
int fcache_evt_flush_params(void *parm_p, uint32_t *flow_ix,
        uint32_t flow_quota, uint32_t *done_p);
int fc_flush_params(blog_notify_api_t notify_api, BlogFlushParams_t *params_p,
        blog_notify_async_cb_fn_t notify_cb_fn, void *notify_cb_data_p);
void fcache_evt_fetch_netif_stats_path(void *net_p, unsigned long param1,
        unsigned long param2, uint32_t *done_p);
void fcache_evt_fetch_netif_stats_hw(void *net_p, unsigned long param1,
        unsigned long param2, uint32_t *start_ix_p, uint32_t flow_quota,
        uint32_t *done_p);
void fcache_evt_clear_netif_stats(void *net_p, unsigned long param1,
        unsigned long param2, uint32_t *flow_ix, uint32_t flow_quota, uint32_t *done_p);
void fcache_evt_fetch_netif_stats_sw(void *net_p, unsigned long param1,
        unsigned long param2, uint32_t *start_ix_p, uint32_t flow_quota,
        uint32_t *done_p);
int fcache_evt_flush_hw(uint32_t *flow_ix, uint32_t flow_quota, uint32_t *done_p);
int fcache_evt_flush_flows(uint32_t *flow_ix, uint32_t flow_quota, uint32_t *done_p);
void fcache_evt_flush_arp(uint32_t ip, char *mac, uint32_t *flow_ix,
        uint32_t flow_quota, uint32_t *done_p);
void fcache_evt_flush_l2tpv3_session(uint32_t session_id,
        uint32_t peer_session_id, uint32_t *flow_ix,
        uint32_t flow_quota, uint32_t *done_p);

int fcache_options_construct(void *log, int ovs_enable);
int fcache_options_destruct(void);
void fcache_interval_sec(uint32_t intv_sec, uint32_t num_slices_per_sec);
int fcache_flw_bitmap_print(struct seq_file *m);
void fc_timeout_slice(uint32_t slice_ix);
void fcache_timeout_uncached(uint32_t slice_ix);
void fcache_slice(uint32_t slice_ix);
int  fcache_print_get_next(enumFcacheDrvProcType eProcType, int index);
int  fcache_print_by_idx(struct seq_file *s, enumFcacheDrvProcType eProcType, int index);
int  fcache_host_dev_mac_print(struct seq_file *m, int index);
int fcache_stats_clr_on_read_get(void);
void fcache_stats_clr_on_read_set(uint32_t enable);
int fcache_fpe_enable_get(void);
void fcache_fpe_enable_set(uint32_t enable);
int fcache_error_stats_print(struct seq_file *m);
int fcache_evict_stats_print(struct seq_file *m);
int fcache_fpe_stats_print(struct seq_file *m);
int fcache_notify_evt_stats_print(struct seq_file *m);
int fcache_query_evt_stats_print(struct seq_file *m);
int fcache_slow_path_stats_print(struct seq_file *m);
int fcache_mcast_group_info_get_next(int *mcast_grp, int *cm_idx, int *is_client);
int fcache_mcast_group_info_print(struct seq_file *s, int mcast_grp, int cm_idx, int is_client);
int fcache_max_ent(void);
int fcache_set_ucast_max_ent(int maxUcastFlowEntries);
int fcache_set_mcast_max_ent(int maxMcastFlowEntries);
int fcache_set_mcast_max_groups(int mcast_max_groups);
int fcache_set_mcast_max_clients_per_group(int mcast_max_clients_per_group);
int fcache_set_mcast_max_clients(int mcast_max_clients);
#if defined(CONFIG_BCM_UNKNOWN_UCAST)
int fcache_unknown_ucast_group_info_get_next(int *grp_idx, int *cm_idx, int *is_client);
int fcache_unknown_ucast_group_info_print(struct seq_file *s, int mcast_grp, int cm_idx, int is_client);
int fcache_set_unknown_ucast_max_ent(int maxMcastFlowEntries);
int fcache_set_unknown_ucast_max_groups(int max_groups);
int fcache_set_unknown_ucast_max_clients_per_group(int max_clients_per_group);
int fcache_set_unknown_ucast_max_clients(int max_clients);
#endif

int fcache_npe_max_ent(void);
int fcache_set_npe_max_ent(int npe_max_entries);
int fcache_npe_print_by_idx(struct seq_file *s, int index);
int fcache_npe_print_get_next(int index);

int fcache_mcast_print_by_idx(struct seq_file *s, int index);
int fcache_mcast_print_get_next(int *index);

int  fcache_fdb_print(struct seq_file *s, int index);
int  fcache_fdb_max_ent(void);
int  fcache_set_fdb_max_ent(int maxFdbEntries);

int  fcache_tcpack_thresh(void);
int  fcache_set_tcpack_thresh(int tcpack_max_cnt);

int fcache_flush_flow(int flowid);
void fcache_dump_flow_info(uint32_t flowid);
void fcache_dump_flow_blog_info(uint32_t flowid);
void fcache_dump_group_bitmap_info(blog_group_type_t group_type, int num, int startIdx, int InUseOnly);
int  fcache_reset_stats(void);
int  fcache_construct(void);
void fcache_destruct(void);

Flow_t * fc_flow_get_entry(uint32_t flowid, const uint32_t check);
uint32_t fc_flow_is_valid(Flow_t * flow_p);
void fc_dump_flow_s(void *s, Flow_t *flow_p);

#endif /* __FCACHE_API_H__ */

