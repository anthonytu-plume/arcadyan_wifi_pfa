/*
<:copyright-BRCM:2012:proprietary:standard

   Copyright (c) 2012 Broadcom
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
 * File Name  : pktrunner_proto.c
 *
 * Description: This file contains Linux character device driver entry points
 *              for the Runner packet Driver.
 *******************************************************************************
 * Todo:
 *   GRE support: fcache.c:_fc_ipproto( ip_protocol ) + rxTupleV4.ports = GRE_PORT
 *   priority and queues
 *   ...
 */

#include "pktrunner_arch.h"
#include "rdpa_api.h"
#include "rdpa_mw_blog_parse.h"
#include "bdmf_queue.h"
#include "rdpa_mw_qos.h"
#if !defined(CONFIG_ONU_TYPE_SFU)
#include "pktrunner_wlan.h"
#endif
#include "pktrunner_proto.h"
#include <rdpa_flow_idx_pool.h>
#include "pktrunner_common.h"
#include "pktrunner_host_common.h"

#define BLOG_RULE_DSCP_IN_TOS_SHIFT   2

/*
 * Map the 1-bit SKB mark drop eligibility value (0|1) to the 2-bit
 * Runner drop_eligibility value (bit 1: enable/disable, bit 0: flow
 * drop eligible/not eligible). The current logic always set bit 1,
 * which may cause performance overhead in Runner. Other alternatives
 * will require RDPA updates. TODO: to update this function once an
 * alternative solution is available.
 */
#define get_runner_drop_eligibility(skb_de) ((0x1 << 1) + (skb_de))


// #define MCAST_FORWARD_TO_HOST

static void rem_tunnel_ip_by_idx(uint8_t idx, int unref);
void build_gre_tunnel_header(Blog_t *blog_p, rdpa_tunnel_cfg_t *my_rdpa_tunnel);
void build_dslite_tunnel_header(Blog_t *blog_p, rdpa_tunnel_cfg_t *my_rdpa_tunnel);

/* Maximum number of tunnel objects supported by hardware */
#ifndef RDPA_MAX_TUNNELS
#define RDPA_MAX_TUNNELS 4
#endif

int max_num_of_mcast_flows;

/* Used for single-flow mode.
 * TODO: Get rid of this DLL struct (worst case memory = 8+8+4+4+4 = 28 * 1024 = 28KB )
 * Move this to pktRunner_data_t (similar to UCAST in DSL (worst case memory = 4+4 = 8KB) */
struct mcast_hw_channel_key_entry
{
    DLIST_ENTRY(mcast_hw_channel_key_entry) list;
    uint16_t key;
    uint32_t request_idx; /* Channel index in RDD */
    int ref_cnt[MAX_NUM_VLAN_TAG + 1]; /* ref cnt per tag */
};

static rdpa_flow_idx_pool_t rdpa_shared_flw_idx_pool_g;  /* shared flow index pool as such has no relation
                                                          * with pktRunner but needed so can be shared across objects */

typedef struct mcast_hw_channel_key_entry mcast_hw_channel_key_entry_t;
DLIST_HEAD(mcast_hw_channel_key_list_t, mcast_hw_channel_key_entry);

typedef struct
{
    bdmf_ip_t dst_ip;
    bdmf_ip_t src_ip;
    uint32_t prot_key;
} tunnel_key;

struct tunnel_entry
{
    DLIST_ENTRY(tunnel_entry) list; 
    tunnel_key key;
    bdmf_object_handle p_tunnel;
    bdmf_number index;
};
typedef struct tunnel_entry tunnel_entry_t;
DLIST_HEAD(tunnel_entry_list_t, tunnel_entry);
struct tunnel_entry_list_t tunnel_entry_list;

struct tunnel_ip_entry
{
    DLIST_ENTRY(tunnel_ip_entry) list; 
    bdmf_ip_t ip;
    bdmf_object_handle p_tunnel;
    bdmf_number index;
};
typedef struct tunnel_ip_entry tunnel_ip_entry_t;
DLIST_HEAD(tunnel_ip_entry_list_t, tunnel_ip_entry);
struct tunnel_ip_entry_list_t tunnel_ip_entry_list;

bdmf_object_handle ip_class = NULL;
extern bdmf_object_handle system_obj;
static bdmf_object_handle iptv = NULL;
static bdmf_object_handle l2_class = NULL;

extern pktRunner_data_t  pktRunner_data_g[PKTRNR_MAX_FHW_ACCEL];    /* Protocol layer global context */

uint8_t pathstat_idx_map[256] = {};
tunnel_key flow_tunnel_key;
rdpa_tunnel_cfg_t rdpa_tunnel;
rdpa_ip_flow_info_t ip_flow;
rdpa_l2_flow_info_t l2_flow;

static int count_active_tunnels(void)
{
    tunnel_entry_t *entry;
    int count = 0;
    
    DLIST_FOREACH(entry, &tunnel_entry_list, list)
    {
        count++;
    }
    return count;
}

static int count_active_tunnel_ips(void)
{
    tunnel_ip_entry_t *entry;
    int count = 0;
    
    DLIST_FOREACH(entry, &tunnel_ip_entry_list, list)
    {
        count++;
    }
    return count;
}

#if defined CC_PKTRUNNER_PROCFS
uint32_t pktRunnerGetState(struct seq_file *sf, uint32_t accel)
{
    if (accel == 0)
    {
        seq_printf(sf, "RUNNER-UCAST:\n");
    }
    else
    {
        seq_printf(sf, "RUNNER-MCAST:\n");
    }
    seq_printf(sf, "status         : %u\n",PKTRUNNER_STATE(accel).status);
    seq_printf(sf, "active         : %u\n",PKTRUNNER_STATE(accel).active);
    seq_printf(sf, "ucast_active   : %u\n",PKTRUNNER_STATE(accel).ucast_active);
    seq_printf(sf, "mcast_active   : %u\n",PKTRUNNER_STATE(accel).mcast_active);
    seq_printf(sf, "max_flows      : %u\n",PKTRUNNER_DATA(accel).max_flow_idxs);
    seq_printf(sf, "activates      : %u\n",PKTRUNNER_STATE(accel).activates);
    seq_printf(sf, "deactivates    : %u\n",PKTRUNNER_STATE(accel).deactivates);
    seq_printf(sf, "failures       : %u\n",PKTRUNNER_STATE(accel).failures);
    seq_printf(sf, "hash_collision : %u\n",PKTRUNNER_STATE(accel).hash_coll_fail);
    seq_printf(sf, "no_free_idx    : %u\n",PKTRUNNER_STATE(accel).no_free_idx);
    seq_printf(sf, "flushes        : %u\n",PKTRUNNER_STATE(accel).flushes);
    seq_printf(sf, "Flow_idx_in_use: %u\n",idx_pool_num_in_use(&PKTRUNNER_DATA(accel).idx_pool));
    seq_printf(sf, "----------------------------\n");

    return 0;
}
#endif /* CC_PKTRUNNER_PROCFS */

/*
 *------------------------------------------------------------------------------
 * Function     : accepatable_ipproto
 * Description  : Checks whether a Non TCP/UDP IP-proto is accepatable
 *                Includes IP-proto: 0, 114, 141..252, 253, 254, 255
 *------------------------------------------------------------------------------
 */
static inline uint32_t accepatable_ipproto(uint32_t ipproto)
{
    if ( ( ipproto == BLOG_IPPROTO_ANY_0HOP )
      || ( ipproto == BLOG_IPPROTO_HOPOPTV6 )
      || ( ipproto == BLOG_IPPROTO_ANY_HOST_INTERNAL_PROTO )
      || ( ipproto >= BLOG_IPPROTO_UNASSIGN_B ) )   /* including 255 */
    {
        return 1;
    }
    
    return 0;
}

#if defined(CONFIG_BCM_FHW)
static void pktrunner_flow_tunnels_destroy(void)
{
    tunnel_entry_t *entry, *tmp_entry;
    tunnel_ip_entry_t *ip_entry, *ip_tmp_entry;

    DLIST_FOREACH_SAFE(entry, &tunnel_entry_list, list, tmp_entry)
    {
        bdmf_destroy(entry->p_tunnel);
        DLIST_REMOVE(entry, list);
        bdmf_free(entry);
    }

    DLIST_FOREACH_SAFE(ip_entry, &tunnel_ip_entry_list, list, ip_tmp_entry)
    {
        bdmf_destroy(ip_entry->p_tunnel);
        DLIST_REMOVE(ip_entry, list);
        bdmf_free(ip_entry);
    }
}

static void pktrunner_flow_remove_all(void)
{
    if (ip_class)
    {
        rdpa_ip_class_flush_set(ip_class, 1);
    }
    if (l2_class)
    {
        rdpa_l2_class_flush_set(l2_class, 1);
    }
    pktrunner_flow_tunnels_destroy();
    if (iptv)
        rdpa_iptv_flush_set(iptv, 1);
}
#endif /* #if defined(CONFIG_BCM_FHW) */
static bdmf_boolean is_ecn_remark_set(void)
{
    rdpa_system_cfg_t system_cfg;
    int rc;
    bdmf_boolean is_ecn_remark = 0;

    if ((rc = rdpa_system_cfg_get(system_obj, &system_cfg) == BDMF_ERR_OK))
    {
    	is_ecn_remark = (system_cfg.options == 2);
    }
    return is_ecn_remark;
}

int runnerResetStats(uint32_t pktrunner_key)
{
    int           rc = -1;
    rdpa_stat_t flow_stats = {};
    bdmf_index    idx = __pktRunnerFlowIdx(pktrunner_key);
    uint32_t      flow_type = __pktRunnerFlowType(pktrunner_key);
    uint32_t      accel = __pktRunnerAccelIdx(pktrunner_key);

    if (idx < 0 || idx >= PKTRUNNER_DATA(accel).max_flow_idxs)
    {
        return 1;
    }

    switch (flow_type) {
        case PKTRNR_FLOW_TYPE_MC:
            /* TODO */
            break;
        case PKTRNR_FLOW_TYPE_L3:
            if (!ip_class)
            {
                return 1;
            }
            rc = rdpa_ip_class_flow_stat_get(ip_class, PKTRUNNER_RDPA_KEY(accel,idx), &flow_stats);
            break;
        case PKTRNR_FLOW_TYPE_L2:
            if (!l2_class)
            {
                return 1;
            }
            rc = rdpa_l2_class_flow_stat_get(l2_class, PKTRUNNER_RDPA_KEY(accel,idx), &flow_stats);
            break;
        case PKTRNR_FLOW_TYPE_OUTER:
            rc = 0;
            break;
        default:
            __logError("Failed to match flow_type =%d",flow_type);
            rc = -1;
            break;
    }
    if (rc)
        return 2;

    PKTRUNNER_STATS(accel,idx) = flow_stats;

    return 0;
}

static int runner_refresh_ucast(uint32_t pktrunner_key, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p)
{
    int rc, flowIdx = __pktRunnerFlowIdx(pktrunner_key);
    rdpa_stat_t flowStat = {};
    rdpa_stat_t resetFlowStat = {};
    uint32_t flow_type = __pktRunnerFlowType(pktrunner_key);
    uint32_t      accel = __pktRunnerAccelIdx(pktrunner_key);

    switch (flow_type)
    {
    case PKTRNR_FLOW_TYPE_OUTER:
        break;
    case PKTRNR_FLOW_TYPE_L2:
        if (!l2_class)
        {
            return 0;
        }

        rc = rdpa_l2_class_flow_stat_get(l2_class, PKTRUNNER_RDPA_KEY(accel,flowIdx), &flowStat);
        if (rc < 0)
        {
            __logError("Could not get flowIdx<%d> stats", flowIdx);
            return rc;
        }
        break;
    case PKTRNR_FLOW_TYPE_L3:
    case PKTRNR_FLOW_TYPE_MC:
    default:
        if (!ip_class)
        {
            return 0;
        }

        rc = rdpa_ip_class_flow_stat_get(ip_class, PKTRUNNER_RDPA_KEY(accel,flowIdx), &flowStat);
        if (rc < 0)
        {
            __logError("Could not get flowIdx<%d> stats", flowIdx);
            return rc;
        }
        break;
    }

    resetFlowStat = PKTRUNNER_STATS(accel, flowIdx);

    *pktsCnt_p = flowStat.packets - resetFlowStat.packets; /* cummulative packets */
    *octetsCnt_p = subtract_uint36(flowStat.bytes, resetFlowStat.bytes);

    __logDebug( "flowIdx<%03u> "
        "cumm_pkt_hits<%u> cumm_octet_hits<%llu>\n",
        flowIdx, *pktsCnt_p, (long long unsigned int)(*octetsCnt_p) );

    return 0;
}

static int runner_refresh_mcast(uint32_t pktrunner_key, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p)
{
#ifndef MCAST_FORWARD_TO_HOST
    int rc, flowIdx = __pktRunnerFlowIdx(pktrunner_key);
    rdpa_stat_t flowStat, resetFlowStat;
    uint32_t accel = __pktRunnerAccelIdx(pktrunner_key);
    uint32_t rdpa_flow_idx = PKTRUNNER_RDPA_KEY(accel, flowIdx);

    rc = rdpa_iptv_flow_stat_get(iptv, rdpa_flow_idx, &flowStat);

    if (rc < 0)
    {
        if (rc == BDMF_ERR_NOENT)
        {
            __logNotice("flowIdx<%d>, channel_index<%d>, not exist!", flowIdx, rdpa_flow_idx);
        }
        else
        {
            __logError("Could not get flowIdx<%d> stats, rc<%d>", flowIdx, rc);
        }
        *pktsCnt_p = 0;
        *octetsCnt_p = 0;
        return rc;
    }

    resetFlowStat = PKTRUNNER_STATS(accel, flowIdx);

    *pktsCnt_p = flowStat.packets - resetFlowStat.packets; /* cummulative packets */
    *octetsCnt_p = subtract_uint36(flowStat.bytes, resetFlowStat.bytes);

    __logDebug( "flowIdx<%03u> "
        "cumm_pkt_hits<%u> cumm_octet_hits<%llu>\n",
        flowIdx, *pktsCnt_p, (long long unsigned int)(*octetsCnt_p) );
#endif

    return 0;
}

/* This function is invoked to check activity for a NATed flow */
int runner_refresh_flow(uint32_t pktrunner_key, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p)
{
    uint32_t flow_type = __pktRunnerFlowType(pktrunner_key);

    if (flow_type == PKTRNR_FLOW_TYPE_MC)
        return runner_refresh_mcast(pktrunner_key, pktsCnt_p, octetsCnt_p);

    return runner_refresh_ucast(pktrunner_key, pktsCnt_p, octetsCnt_p);
}


/*
 *------------------------------------------------------------------------------
 * Function   : runner_refresh_pathstat
 * Description: This function is invoked to refresh path statistics
 * Parameters :
 *  pathIdx : 8bit index to refer to a path
 * Returns    : Total hits on this connection.
 *------------------------------------------------------------------------------
 */
static int runner_refresh_pathstat(uint32_t flow_type, int pathIdx, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p)
{
    rdpa_stat_t pathstat;
    int rc = -1;

    if ((flow_type == PKTRNR_FLOW_TYPE_OUTER) ||
        (flow_type == PKTRNR_FLOW_TYPE_L3 && !ip_class) ||
        (flow_type == PKTRNR_FLOW_TYPE_L2 && !l2_class))
    {
        *pktsCnt_p = 0;
        *octetsCnt_p = 0;
		
        return 0;
    }

    switch (flow_type)
    {
    case PKTRNR_FLOW_TYPE_L3:
        rc = rdpa_ip_class_pathstat_get(ip_class, pathIdx, &pathstat);
        break;
    case PKTRNR_FLOW_TYPE_L2:
        rc = rdpa_l2_class_pathstat_get(l2_class, pathIdx, &pathstat);
        break;
    }
    if (rc < 0)
    {
        __logError("%s: Could not get pathIdx<%d> stats, rc %d", __FUNCTION__, pathIdx, rc);
        return rc;
    }

    *pktsCnt_p = pathstat.packets; /* collect packets */
    *octetsCnt_p = pathstat.bytes;

    __logDebug( "pathIdx<%03u> "
                "pkt_hits<%u> pkt_bytes<%llu>\n",
                pathIdx, *pktsCnt_p, (long long unsigned int)(*octetsCnt_p) );
    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function   : runnerRefreshPathStat
 * Description: This function is invoked to collect path statistics
 * Parameters :
 *  pathIdx : 16bit index to refer to a Runner path
 * Returns    : Total hits on this connection.
 *------------------------------------------------------------------------------
 */
int runnerRefreshPathStat(uint8_t pathIdx, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p)
{
    int rc;
    rdpa_stat_t rawStat = {0};
    uint32_t flow_type = pathstat_idx_map[pathIdx];

    if (flow_type == PKTRNR_FLOW_TYPE_INV)
        return -1;

    flow_type = pathstat_idx_map[pathIdx];
    if (flow_type == PKTRNR_FLOW_TYPE_MC)
        return -1; /* Not supported yet */

    rc = runner_refresh_pathstat(flow_type, pathIdx, &rawStat.packets, &rawStat.bytes);
    if (rc < 0)
    {
        __logDebug("%s: Could not get pathIdx<%d> stats, rc %d", __FUNCTION__, pathIdx, rc);
        return rc;
    }

    *pktsCnt_p = rawStat.packets;
    *octetsCnt_p = rawStat.bytes;

    return 0;
}


static inline int runner_deactivate_ucast(uint32_t pktrunner_key, uint32_t *pktsCnt_p,
	uint64_t *octetsCnt_p, struct blog_t *blog_p)
{
    int rc = -1;
    uint32_t flowIdx = __pktRunnerFlowIdx(pktrunner_key);
    uint32_t flow_type = __pktRunnerFlowType(pktrunner_key);
    bdmf_object_handle tunnel_obj = NULL;
    uint8_t tunnel_ip_idx;
    int has_tunnel_ip = 0;
    uint32_t accel = __pktRunnerAccelIdx(pktrunner_key);

    if (accel != PKTRUNNER_ACCEL_FLOW)
    {
        __logError("Failed to remove flow key<0x%08x>, unexpected accel type %d\n", pktrunner_key, accel);
        return -1;
    }
    switch (flow_type)
    {
    case PKTRNR_FLOW_TYPE_OUTER:
        rc = 0;
        break;
    case PKTRNR_FLOW_TYPE_L2:
        memset(&l2_flow, 0, sizeof(rdpa_l2_flow_info_t));
        if (l2_class)
            rc = rdpa_l2_class_flow_get(l2_class, PKTRUNNER_RDPA_KEY(accel, flowIdx), &l2_flow);
        break;
    default:
        memset(&ip_flow, 0, sizeof(rdpa_ip_flow_info_t));
        if (ip_class)
            rc = rdpa_ip_class_flow_get(ip_class, PKTRUNNER_RDPA_KEY(accel,flowIdx), &ip_flow);
        break;
    }
    if (rc < 0)
    {
        __logError("Failed to get flow, key<0x%08x>, flowIdx<%d>, flow_type<%d>, rc %d\n",
            pktrunner_key, flowIdx, flow_type, rc);
        return rc;
    }

    /* Fetch last hit count */
    rc = runner_refresh_ucast(pktrunner_key, pktsCnt_p, octetsCnt_p);
    switch (flow_type)
    {
    case PKTRNR_FLOW_TYPE_OUTER:
        break;
    case PKTRNR_FLOW_TYPE_L2:
        if (l2_class)
            rc = rc ? rc : rdpa_l2_class_flow_delete(l2_class, PKTRUNNER_RDPA_KEY(accel,flowIdx));
        break;
    default:
        if (ip_class)
            rc = rc ? rc : rdpa_ip_class_flow_delete(ip_class, PKTRUNNER_RDPA_KEY(accel,flowIdx));
        break;
    }

    if (rc < 0)
    {
        __logError("Failed to remove flow, key<0x%08x>, flowIdx<%d>, flow_type<%d>, rc %d\n",
          pktrunner_key, flowIdx, flow_type, rc);
        return rc;
    }
    if (flow_type == PKTRNR_FLOW_TYPE_L2)
    {
        tunnel_obj = l2_flow.result.tunnel_obj;
        tunnel_ip_idx = l2_flow.result.tunnel_ip_idx;
        has_tunnel_ip = tunnel_obj != NULL || l2_flow.result.tunnel_termination;
    }
    else if (flow_type != PKTRNR_FLOW_TYPE_OUTER)
    {
        tunnel_obj = ip_flow.result.tunnel_obj;
        tunnel_ip_idx = ip_flow.result.tunnel_ip_idx;
        has_tunnel_ip = tunnel_obj != NULL || ip_flow.result.tunnel_termination;
    }
    if (tunnel_obj != NULL)
    {
        bdmf_number ref_cnt, tunnel_index;
        rc = rdpa_tunnel_ref_cnt_get(tunnel_obj, &ref_cnt);
        if (rc < 0)
        {
            __logError("Failed to get ref_count from tunnel, rc %d\n", rc);
            return rc;
        }
        if (!ref_cnt)
        {
            tunnel_entry_t *entry, *tmp_entry;

            rdpa_tunnel_index_get(tunnel_obj, &tunnel_index);
            DLIST_FOREACH_SAFE(entry, &tunnel_entry_list, list, tmp_entry)
            {
                if (entry->index == tunnel_index)
                {
                    if (entry->p_tunnel != tunnel_obj)
                        __logError("entry->p_tunnel(%p) !=  tunnel_obj(%p)\n", entry->p_tunnel, tunnel_obj);
 
                    bdmf_destroy(entry->p_tunnel);
                    DLIST_REMOVE(entry, list);
                    bdmf_free(entry);
                    break;
                }
            }
        }
    }

    if (has_tunnel_ip)
    {
        rem_tunnel_ip_by_idx(tunnel_ip_idx, 0);
    }

    rc = idx_pool_return_index(&PKTRUNNER_DATA(accel).idx_pool, flowIdx);
    if (rc < 0)
    {
        __logError("Failed to free flow key<0x%08x>, rc %d\n", pktrunner_key, rc);
        return rc;
    }

    PKTRUNNER_RDPA_KEY(accel, flowIdx) = FHW_TUPLE_INVALID;
    PKTRUNNER_STATS(accel,flowIdx) = RDPA_STAT_NULL;
    __pktRunnerFlowTypeSet(&PKTRUNNER_DATA(accel), flowIdx, PKTRNR_FLOW_TYPE_INV);

    PKTRUNNER_STATE(accel).deactivates++;
    PKTRUNNER_STATE(accel).active--;
    PKTRUNNER_STATE(accel).ucast_active--;

    __logDebug(
        "::: runner_deactivate_ucast key<0x%08x>, flowIx<%03u>, flow_type<%d>, hits<%u> bytes<%llu> cumm_deactivates<%u> :::\n",
        pktrunner_key, flowIdx, flow_type, *pktsCnt_p, (long long unsigned int)(*octetsCnt_p), PKTRUNNER_STATE(accel).deactivates);

    return 0;
}

/* This function is invoked when a flow in the runner needs to be deactivated */
static inline int runner_deactivate_mcast_flow_multi(uint32_t pktrunner_key, uint32_t *pktsCnt_p,
	uint64_t *octetsCnt_p, struct blog_t *blog_p)
{
    uint32_t flowIdx = __pktRunnerFlowIdx(pktrunner_key);
    uint32_t accel = __pktRunnerAccelIdx(pktrunner_key);
    uint32_t rdpa_flow_idx = PKTRUNNER_RDPA_KEY(accel, flowIdx);
    rdpa_fc_mcast_flow_t flow = {};
    int rc;

    rc = runner_refresh_mcast(pktrunner_key, pktsCnt_p, octetsCnt_p);
    if (rc >= 0)
    {
        rdpa_port_type port_type;
        rc = rdpa_iptv_flow_get(iptv, rdpa_flow_idx, &flow);
        if (rc)
        {
            __logError("Failed to find flow to delete, rdpa_flow_idx<%d>, rc<%d>",
                rdpa_flow_idx, rc);
            return -1;
        }
        rdpa_port_type_get(flow.result.port_egress_obj, &port_type);
        if (port_type == rdpa_port_wlan)
        {
            /* XXX: TODO - update master flow if needed (NIC mode). */
        }
        rc = rdpa_iptv_flow_delete(iptv, rdpa_flow_idx);
        __logDebug("delete flow, index<%d>, rc<%d>\n", rdpa_flow_idx, rc);
    }

    if (rc < 0)
    {
        __logError("Failed to remove flow key<0x%08x>, rc %d\n", pktrunner_key, rc);
        return rc;
    }

    return 0;
}

/* This function is invoked when a flow in the runner needs to be deactivated */
static inline int runner_deactivate_mcast(uint32_t pktrunner_key, uint32_t *pktsCnt_p,
	uint64_t *octetsCnt_p, struct blog_t *blog_p)
{
    uint32_t accel = __pktRunnerAccelIdx(pktrunner_key);
    uint32_t flowIdx = __pktRunnerFlowIdx(pktrunner_key);
    int more_ref, rc;

    if (accel != PKTRUNNER_ACCEL_FLOW)
    {
        __logError("Failed to remove flow key<0x%08x>, unexpected accel type %d\n", pktrunner_key, accel);
        return -1;
    }

    more_ref = runner_deactivate_mcast_flow_multi(pktrunner_key, pktsCnt_p, octetsCnt_p, blog_p);
    if (more_ref < 0)
    {
        __logDebug("Failed to invoke deactivate callback, rc = %d\n", more_ref);
        return more_ref;
    }

    if (!more_ref)
    {
        rc = idx_pool_return_index(&PKTRUNNER_DATA(accel).idx_pool, flowIdx);
        if (rc < 0)
        {
            __logError("Failed to free flow key<0x%08x>, rc %d\n", pktrunner_key, rc);
            return -1;
        }
        PKTRUNNER_RDPA_KEY(accel, flowIdx) = FHW_TUPLE_INVALID;
        PKTRUNNER_STATS(accel, flowIdx) =  RDPA_STAT_NULL;
        __pktRunnerFlowTypeSet(&PKTRUNNER_DATA(accel), flowIdx, PKTRNR_FLOW_TYPE_INV);
    }

    PKTRUNNER_STATE(accel).deactivates++;
    PKTRUNNER_STATE(accel).active--;
    PKTRUNNER_STATE(accel).mcast_active--;

    __logDebug(
        "::: runner_deactivate_mcast key<0x%08x> hits<%u> bytes<%llu> cumm_deactivates<%u> :::\n",
        pktrunner_key, *pktsCnt_p, (long long unsigned int)(*octetsCnt_p), PKTRUNNER_STATE(accel).deactivates);

    return more_ref;
}

/* This function is invoked when a flow in the runner needs to be deactivated */
static int runner_deactivate_flow(uint32_t pktrunner_key, uint32_t *pktsCnt_p,
	uint64_t *octetsCnt_p, struct blog_t *blog_p)
{
    return blog_p->rx.multicast ? runner_deactivate_mcast(pktrunner_key,  pktsCnt_p, octetsCnt_p, blog_p) :
        runner_deactivate_ucast(pktrunner_key, pktsCnt_p, octetsCnt_p, blog_p);
}


static void add_qos_commands(rdpa_traffic_dir dir, rdpa_ip_flow_result_t *ip_flow_result, Blog_t *blog_p)
{
    BOOL enable;
    bdmf_object_handle policer_obj = NULL;

    if (0 == rdpa_mw_pkt_based_qos_get(
        dir, RDPA_MW_QOS_TYPE_FC, &enable))
    {
        ip_flow_result->qos_method =
            enable? rdpa_qos_method_pbit : rdpa_qos_method_flow;
    }

    /* Assign policer */
    /* do not set policer to the multicast client flow here
       mcast_flow_master_ctx_prepare will handle the policer for multicast */
    if (!blog_p->rx.multicast)
    {
        blog_parse_policer_get(blog_p, &policer_obj);
        ip_flow_result->policer_obj = policer_obj;
        if (policer_obj)
            bdmf_put(policer_obj);
    }

    if (blog_p->dscp2q)
        ip_flow_result->qos_method = rdpa_qos_method_pbit;

    if (blog_p->dscp2pbit && (blog_p->vtag_tx_num))
    {
        ip_flow_result->action_vec |= rdpa_fc_action_opbit_remark;
        ip_flow_result->opbit_action = rdpa_pbit_act_dscp_copy;
    }
}

static int pktrunner_l3_flow_key_construct(Blog_t *blog_p, rdpa_ip_flow_key_t *key)
{
    uint16_t src_port = 0, dst_port = 0;
    char port_name[IFNAMSIZ];

    if (blog_p->tx.info.phyHdrType == BLOG_GPONPHY || blog_p->tx.info.phyHdrType == BLOG_EPONPHY)
        key->dir = rdpa_dir_us;
    else if ((blog_p->tx.info.phyHdrType == BLOG_ENETPHY || blog_p->tx.info.phyHdrType == BLOG_WLANPHY ||
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
        blog_p->tx.info.phyHdrType == BLOG_GENPHY ||
#endif
        blog_p->tx.info.phyHdrType == BLOG_SPDTST))
    {

        if (__isRxWanPort(blog_p))
            key->dir = rdpa_dir_ds;
        else
            key->dir = rdpa_dir_us;
    }

    if ((key->port_ingress_obj = blog_parse_ingress_port_get(blog_p)) == NULL)
    {
        blog_error("Ingress port object NULL rxdev %s", BLOG_RX_DEV_NAME(blog_p));
        return -1;
    }

    if (!__isRxWanPort(blog_p) && blog_p->rx.info.phyHdrType == BLOG_SPDTST)
        key->dir = rdpa_dir_us;

    rdpa_port_name_get(key->port_ingress_obj, port_name, IFNAMSIZ);

    __logDebug("<dir:%s, ingress port:%s>", key->dir == rdpa_dir_us ? "us" : "ds", port_name);

    key->prot = blog_p->key.protocol;
    key->tcp_pure_ack = blog_p->key.tcp_pure_ack;

    if ((get_pbit_key_mode_enabled()) && (blog_p->vtag_num))
        key->pbit = (ntohl(blog_p->vtag[0]) >> PKTRUNNER_VLAN_PRIO_SHIFT) & PKTRUNNER_VLAN_PRIO_MASK;
    else
        key->pbit = 0;

    if (blog_p->rx.info.bmap.PLD_IPv6 && !(T4in6DN(blog_p)))
    {
        /* This is a IPv6 flow */
        memcpy(&key->src_ip.addr.ipv6, &blog_p->tupleV6.saddr, sizeof(ip6_addr_t));
        memcpy(&key->dst_ip.addr.ipv6, &blog_p->tupleV6.daddr, sizeof(ip6_addr_t));
        if (blog_p->key.protocol == IPPROTO_TCP || blog_p->key.protocol == IPPROTO_UDP)
        {
            src_port = blog_p->tupleV6.port.source;
            dst_port = blog_p->tupleV6.port.dest;
        }
        else if (blog_p->key.protocol == IPPROTO_ESP)
        {
#if !defined(CONFIG_CPU_BIG_ENDIAN)
            dst_port = blog_p->tupleV6.esp_spi >> 16;
            src_port = blog_p->tupleV6.esp_spi & 0xffff;
#else
            dst_port = blog_p->tupleV6.esp_spi & 0xffff;
            src_port = blog_p->tupleV6.esp_spi >> 16;
#endif
        }
        key->src_ip.family = bdmf_ip_family_ipv6;
        key->dst_ip.family = bdmf_ip_family_ipv6;
    }
    else
    {
        /* This is a IPv4 flow/tunnel */
        key->src_ip.addr.ipv4 = htonl(blog_p->rx.tuple.saddr);
        key->dst_ip.addr.ipv4 = htonl(blog_p->rx.tuple.daddr);
        if (blog_p->key.protocol == IPPROTO_TCP || blog_p->key.protocol == IPPROTO_UDP)
        {
            src_port = blog_p->rx.tuple.port.source;
            dst_port = blog_p->rx.tuple.port.dest;
        }
        else if (blog_p->key.protocol == IPPROTO_GRE)
            dst_port = blog_p->rx.tuple.gre_callid;
        else if (blog_p->key.protocol == IPPROTO_ESP)
        {
#if !defined(CONFIG_CPU_BIG_ENDIAN)
            dst_port = blog_p->rx.tuple.esp_spi >> 16;
            src_port = blog_p->rx.tuple.esp_spi & 0xffff;
#else
            dst_port = blog_p->rx.tuple.esp_spi & 0xffff;
            src_port = blog_p->rx.tuple.esp_spi >> 16;
#endif
        }

        key->src_ip.family = bdmf_ip_family_ipv4;
        key->dst_ip.family = bdmf_ip_family_ipv4;
    }

    key->src_port = htons(src_port);
    key->dst_port = htons(dst_port);

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    if (BLOG_RX_UNKNOWN_UCAST(blog_p))
        key->client_idx = blog_p->client_id;
#endif

    return 0;
}

static void rem_tunnel_ip_by_idx(uint8_t idx, int unref)
{
    tunnel_ip_entry_t *entry, *tmp_entry;
    bdmf_number ref_cnt;
    int found = 0;
    int rc;

    DLIST_FOREACH_SAFE(entry, &tunnel_ip_entry_list, list, tmp_entry)
    {
        if (entry->index == idx && entry->p_tunnel)
        {
            found = 1;
            break;
        }
    }

    if (!found)
        return;

    rc = rdpa_tunnel_ip_ref_cnt_get(entry->p_tunnel, &ref_cnt);
    if (rc < 0)
    {
        __logError("Failed to get ref_count from tunnel ip, rc %d\n", rc);
        return;
    }

    if (unref)
    {
        if (ref_cnt > 0)
        {
            bdmf_put(entry->p_tunnel);
            if (ref_cnt == 1)
            {
                DLIST_REMOVE(entry, list);
                bdmf_free(entry);
                return;
            }
        }
    }

    if (!ref_cnt)
    {
        bdmf_destroy(entry->p_tunnel);
        DLIST_REMOVE(entry, list);
        bdmf_free(entry);
    }
}

static int add_tunnel_ip_commands(bdmf_ip_t *ip, rdpa_ip_flow_result_t *result, uint8_t l2tp_hdr_size)
{
    tunnel_ip_entry_t *entry, *tmp_entry, *new_entry;
    bdmf_object_handle tunnel_ip_obj;
    rdpa_tunnel_ip_cfg_t cfg;
    int rc = -1;

    DLIST_FOREACH_SAFE(entry, &tunnel_ip_entry_list, list, tmp_entry)
    {
        if (memcmp(&(entry->ip), ip, sizeof(*ip)) == 0)
        {
            result->tunnel_ip_idx = entry->index;
            result->has_tunnel_ip = 1;
            return 0;
        }
    }

    /* Check if we've reached the maximum number of tunnel_ip objects */
    if (count_active_tunnel_ips() >= RDPA_MAX_TUNNELS)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "Maximum number of tunnel_ip objects (%d) already allocated\n", RDPA_MAX_TUNNELS);
        rc = BDMF_ERR_TOO_MANY;
        goto error;
    }

    {
        BDMF_MATTR_ALLOC(tunnel_attrs, rdpa_tunnel_ip_drv());
        rc = bdmf_new_and_set(rdpa_tunnel_ip_drv(), NULL, tunnel_attrs, &tunnel_ip_obj);
        BDMF_MATTR_FREE(tunnel_attrs);
    }
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed creating tunnel ip object\n");
        goto error;
    }

    /* Prepare tunnel_ip configuration */
    memset(&cfg, 0, sizeof(cfg));
    cfg.local_ip = *ip;
#if defined(CONFIG_RNR_L2TP_HW_ACCEL_4GEN)
    cfg.l2tp_header_size = l2tp_hdr_size;
#endif

    rc = rdpa_tunnel_ip_cfg_set(tunnel_ip_obj, &cfg);
    if (rc)
    {
        bdmf_destroy(tunnel_ip_obj);
        BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed updating tunnel ip object\n");
        goto error;
    }

    new_entry = bdmf_alloc(sizeof(tunnel_ip_entry_t));
    memcpy(&(new_entry->ip), ip, sizeof(*ip));
    new_entry->p_tunnel = tunnel_ip_obj;
    rc = rdpa_tunnel_ip_index_get(tunnel_ip_obj, &(new_entry->index)); 
    if (rc)
    {
        bdmf_destroy(tunnel_ip_obj);
        bdmf_free(new_entry);
        BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed getting tunnel ip index\n");
        goto error;
    }
    result->tunnel_ip_idx = new_entry->index;
    result->has_tunnel_ip = 1;
    DLIST_INSERT_HEAD(&tunnel_ip_entry_list, new_entry, list);

error:
    return rc;
}

static int add_rx_tunnel_ip_commands(Blog_t *blog_p, rdpa_ip_flow_result_t *result)
{
    bdmf_ip_t ip;
    uint8_t l2tp_hdr_size = 0;

    memset(&ip, 0, sizeof(ip));

    if (blog_p->rx.info.bmap.DEL_IPv4)
    {
        BlogTuple_t *delrx_p = &blog_p->delrx_tuple;
        ip.family = bdmf_ip_family_ipv4;
        ip.addr.ipv4 = htonl(delrx_p->daddr);
    }
    else
    {
        BlogTupleV6_t  *delrxV6_p = &blog_p->del_tupleV6;
        ip.family = bdmf_ip_family_ipv6;
        memcpy(&ip.addr, delrxV6_p->daddr.p8, sizeof(delrxV6_p->daddr));
    }

#if defined(CONFIG_RNR_L2TP_HW_ACCEL_4GEN)
    if (RX_L2TPV2(blog_p))
    {
        /* Calculate l2tp_header_size the same way as in build_l2tp_tunnel_header_ipv4 */
        BlogL2tp_t *l2tp_p = &blog_p->l2tptx;
        struct udphdr uh_dummy;
        uint16_t *l2tp_hdr = (uint16_t *)(&uh_dummy + 1);
        uint16_t *l2tp_hdr_start = l2tp_hdr;
        
        /* Build L2TP header to calculate size */
        l2tp_hdr++; /* Flags */
        if (l2tp_p->l2tp_flags.lenBit)
            l2tp_hdr++; /* Length */
        l2tp_hdr++; /* Tunnel ID */
        l2tp_hdr++; /* Session ID */
        if (l2tp_p->l2tp_flags.seqBit)
        {
            l2tp_hdr++; /* Ns */
            l2tp_hdr++; /* Nr */
        }
        if (l2tp_p->l2tp_flags.offsetBit)
            l2tp_hdr++; /* Offset Size */
        
        l2tp_hdr_size = (uint8_t)(((uint8_t *)l2tp_hdr) - ((uint8_t *)l2tp_hdr_start));
    }
#endif

    return add_tunnel_ip_commands(&ip, result, l2tp_hdr_size);
}

static int add_tx_tunnel_ip_commands(Blog_t *blog_p, rdpa_ip_flow_result_t *result)
{
    bdmf_ip_t ip;

    memset(&ip, 0, sizeof(ip));

    if (blog_p->tx.info.bmap.DEL_IPv4)
    {
        BlogTuple_t *deltx_p = &blog_p->deltx_tuple;
        ip.family = bdmf_ip_family_ipv4;
        ip.addr.ipv4 = htonl(deltx_p->saddr);
    }
    else
    {
        BlogTupleV6_t  *deltxV6_p = &blog_p->del_tupleV6;
        ip.family = bdmf_ip_family_ipv6;
        memcpy(&ip.addr, deltxV6_p->saddr.p8, sizeof(deltxV6_p->saddr));
    }
    
    return add_tunnel_ip_commands(&ip, result, rdpa_tunnel.l2tp_header_size);
}

static int add_gre_tunnel_commands(Blog_t *blog_p, rdpa_ip_flow_result_t *result)
{
    tunnel_entry_t *entry, *tmp_entry, *new_entry;
    int rc = -1;

    rc = add_tx_tunnel_ip_commands(blog_p, result);
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed creating tunnel ip object\n");
        return rc;
    }

    result->action_vec |= rdpa_fc_action_gre_tunnel;
    memset(&flow_tunnel_key, 0, sizeof(tunnel_key));

    if (TX_GIP46in4(blog_p))
    {
        flow_tunnel_key.dst_ip.family = bdmf_ip_family_ipv4;
        flow_tunnel_key.dst_ip.addr.ipv4 = blog_p->deltx_tuple.daddr;
        flow_tunnel_key.src_ip.family = bdmf_ip_family_ipv4;
        flow_tunnel_key.src_ip.addr.ipv4 = blog_p->deltx_tuple.saddr;
        flow_tunnel_key.prot_key = blog_p->gretx.key;
    }
    else
    {
        flow_tunnel_key.dst_ip.family = bdmf_ip_family_ipv6;
        memcpy(&flow_tunnel_key.dst_ip.addr.ipv6, &blog_p->del_tupleV6.daddr, 16);
        flow_tunnel_key.src_ip.family = bdmf_ip_family_ipv6;
        memcpy(&flow_tunnel_key.src_ip.addr.ipv6, &blog_p->del_tupleV6.saddr, 16);
        flow_tunnel_key.prot_key = blog_p->gretx.key;
    }

    DLIST_FOREACH_SAFE(entry, &tunnel_entry_list, list, tmp_entry)
    {
        if (memcmp(&(entry->key), &flow_tunnel_key, sizeof(tunnel_key)) == 0)
        {
            result->tunnel_obj = entry->p_tunnel;
            break;
        }
    }

    if (result->tunnel_obj == NULL)
    {
        /* Check if we've reached the maximum number of tunnel objects */
        if (count_active_tunnels() >= RDPA_MAX_TUNNELS)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "Maximum number of tunnel objects (%d) already allocated\n", RDPA_MAX_TUNNELS);
            rc = BDMF_ERR_TOO_MANY;
            goto error;
        }

        memset(&rdpa_tunnel, 0, sizeof(rdpa_tunnel_cfg_t));

        {
            BDMF_MATTR_ALLOC(tunnel_attrs, rdpa_tunnel_drv());
            rc = bdmf_new_and_set(rdpa_tunnel_drv(), NULL, tunnel_attrs, &result->tunnel_obj);
            BDMF_MATTR_FREE(tunnel_attrs);
        }
        if (rc)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed creating tunnel object\n");
            goto error;
        }

        build_gre_tunnel_header(blog_p, &rdpa_tunnel);

        rc = rdpa_tunnel_cfg_set(result->tunnel_obj, &rdpa_tunnel);
        if (rc)
        {
            bdmf_destroy(result->tunnel_obj);
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed updating tunnel object\n");
            goto error;
        }

        new_entry = bdmf_alloc(sizeof(tunnel_entry_t));
        memcpy(&(new_entry->key), &flow_tunnel_key, sizeof(tunnel_key));
        new_entry->p_tunnel = result->tunnel_obj;
        rdpa_tunnel_index_get(result->tunnel_obj, &(new_entry->index)); 
        DLIST_INSERT_HEAD(&tunnel_entry_list, new_entry, list);
    }

    rc = 0;

error:
    if (rc)
    {
        result->has_tunnel_ip = 0;
        result->tunnel_ip_idx = 0;
    }
    return rc;
}

static void build_vxlan_tunnel_header(Blog_t *blog_p, rdpa_tunnel_cfg_t *my_rdpa_tunnel)
{
    my_rdpa_tunnel->tunnel_type = rdpa_tunnel_vxlan;
    my_rdpa_tunnel->tunnel_header_length = blog_p->vxlan.length;
    my_rdpa_tunnel->layer3_offset = blog_p->vxlan.l2len;
    my_rdpa_tunnel->tunnel_info = blog_p->vxlan.vni;

    if (my_rdpa_tunnel->tunnel_header_length > MIN(RDPA_MAX_TUNNEL_HEADER_LEN, BLOG_VXLAN_TUNNEL_MAX_LEN))
    {
        __logError("tunnel header length(%d) > RDPA_MAX_TUNNEL_HEADER_LEN(%d)",
            my_rdpa_tunnel->tunnel_header_length, RDPA_MAX_TUNNEL_HEADER_LEN);
        return;
    }

    if (blog_p->vxlan.ipv4)
    {
        rdpa_tunnel.local_ip.family = bdmf_ip_family_ipv4;
        rdpa_tunnel.local_ip.addr.ipv4 = ntohl(flow_tunnel_key.src_ip.addr.ipv4);
        my_rdpa_tunnel->layer4_offset = my_rdpa_tunnel->layer3_offset + BLOG_IPV4_HDR_LEN;
    }
    else
    {
        rdpa_tunnel.local_ip.family = bdmf_ip_family_ipv6;
        memcpy(&(rdpa_tunnel.local_ip.addr.ipv6), &(flow_tunnel_key.src_ip.addr.ipv6), 16);
        my_rdpa_tunnel->layer4_offset = my_rdpa_tunnel->layer3_offset + BLOG_IPV6_HDR_LEN;
    }

    memcpy(my_rdpa_tunnel->tunnel_header, blog_p->vxlan.tunnel_data, blog_p->vxlan.length);

    if (blog_p->vxlan.ipv4)
    {
        BlogIpv4Hdr_t *p_hdr = (BlogIpv4Hdr_t*)(my_rdpa_tunnel->tunnel_header + blog_p->vxlan.l2len);
        uint16_t l3_len = htons(blog_p->vxlan.length - blog_p->vxlan.l2len);

        p_hdr->len = l3_len;
        p_hdr->chkSum = _apply_icsum(p_hdr->chkSum, (__force uint32_t)(_compute_icsum16( 0, 0, l3_len )));
    }
    else
    {
        BlogIpv6Hdr_t *p_hdr = (BlogIpv6Hdr_t*)(my_rdpa_tunnel->tunnel_header + blog_p->vxlan.l2len);
        uint16_t l3_len = htons(blog_p->vxlan.length - blog_p->vxlan.l2len - BLOG_IPV6_HDR_LEN);

        p_hdr->len = l3_len;
    }
}

static int add_vxlan_tunnel_commands(Blog_t *blog_p, rdpa_ip_flow_result_t *result)
{
    tunnel_entry_t *entry, *tmp_entry, *new_entry;
    int rc = -1;

    rc = add_tx_tunnel_ip_commands(blog_p, result);
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed creating tunnel ip object\n");
        return rc;
    }

    memset(&flow_tunnel_key, 0, sizeof(tunnel_key));
    result->action_vec |= rdpa_fc_action_vxlan_tunnel;

    if (blog_p->vxlan.ipv4)
    {
        BlogIpv4Hdr_t *p_hdr = (BlogIpv4Hdr_t*)(blog_p->vxlan.tunnel_data + blog_p->vxlan.l2len);

        flow_tunnel_key.dst_ip.family = bdmf_ip_family_ipv4;
        memcpy(&(flow_tunnel_key.dst_ip.addr.ipv4), (uint8_t *)(&(p_hdr->dAddr)), 4);
        flow_tunnel_key.src_ip.family = bdmf_ip_family_ipv4;
        memcpy(&(flow_tunnel_key.src_ip.addr.ipv4), (uint8_t *)(&(p_hdr->sAddr)), 4);
        flow_tunnel_key.prot_key = blog_p->vxlan.vni;
    }
    else
    {
        BlogIpv6Hdr_t *p_hdr = (BlogIpv6Hdr_t*)(blog_p->vxlan.tunnel_data + blog_p->vxlan.l2len);
        flow_tunnel_key.dst_ip.family = bdmf_ip_family_ipv6;
        memcpy(&flow_tunnel_key.dst_ip.addr.ipv6, (uint8_t *)(&(p_hdr->dAddr)), 16);
        flow_tunnel_key.src_ip.family = bdmf_ip_family_ipv6;
        memcpy(&flow_tunnel_key.src_ip.addr.ipv6, (uint8_t *)(&(p_hdr->sAddr)), 16);
        flow_tunnel_key.prot_key = blog_p->vxlan.vni;               
    }
    DLIST_FOREACH_SAFE(entry, &tunnel_entry_list, list, tmp_entry)
    {
        if (memcmp(&(entry->key), &flow_tunnel_key, sizeof(tunnel_key)) == 0)
        {
            result->tunnel_obj = entry->p_tunnel;
            break;
        }
    }
    if (result->tunnel_obj == NULL)
    {
        bdmf_mattr_handle tunnel_attrs;
        
        /* Check if we've reached the maximum number of tunnel objects */
        if (count_active_tunnels() >= RDPA_MAX_TUNNELS)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "Maximum number of tunnel objects (%d) already allocated\n", RDPA_MAX_TUNNELS);
            rc = BDMF_ERR_TOO_MANY;
            goto error;
        }

        tunnel_attrs = bdmf_mattr_alloc(rdpa_tunnel_drv());
        memset(&rdpa_tunnel, 0, sizeof(rdpa_tunnel_cfg_t));

        rc = bdmf_new_and_set(rdpa_tunnel_drv(), NULL, tunnel_attrs, &(result->tunnel_obj));
        bdmf_mattr_free(tunnel_attrs);
        if (rc)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed creating tunnel object\n");
            goto error;
        }

        build_vxlan_tunnel_header(blog_p, &rdpa_tunnel);

        rc = rdpa_tunnel_cfg_set(result->tunnel_obj, &rdpa_tunnel);
        if (rc)
        {
            bdmf_destroy(result->tunnel_obj);
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed updating tunnel object\n");
            goto error;
        }

        new_entry = bdmf_alloc(sizeof(tunnel_entry_t));
        memcpy(&(new_entry->key), &flow_tunnel_key, sizeof(tunnel_key));
        new_entry->p_tunnel = result->tunnel_obj;
        rdpa_tunnel_index_get(result->tunnel_obj, &(new_entry->index)); 
        DLIST_INSERT_HEAD(&tunnel_entry_list, new_entry, list);
    }

    rc = 0;

error:
    if (rc)
    {
        result->has_tunnel_ip = 0;
        result->tunnel_ip_idx = 0;
    }
    return rc;
}

static int add_dslite_tunnel_commands(Blog_t *blog_p, rdpa_ip_flow_result_t *result)
{
    tunnel_entry_t *entry, *tmp_entry, *new_entry;
    int rc = -1;

    rc = add_tx_tunnel_ip_commands(blog_p, result);
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed creating tunnel ip object\n");
        return rc;
    }

    result->action_vec |= rdpa_fc_action_dslite_tunnel;

    memset(&flow_tunnel_key, 0, sizeof(tunnel_key));
    flow_tunnel_key.dst_ip.family = bdmf_ip_family_ipv6;
    memcpy(&flow_tunnel_key.dst_ip.addr.ipv6, &blog_p->tupleV6.daddr, 16);
    flow_tunnel_key.src_ip.family = bdmf_ip_family_ipv6;
    memcpy(&flow_tunnel_key.src_ip.addr.ipv6, &blog_p->tupleV6.saddr, 16);
    flow_tunnel_key.prot_key = 0;

    DLIST_FOREACH_SAFE(entry, &tunnel_entry_list, list, tmp_entry)
    {
        if (memcmp(&(entry->key), &flow_tunnel_key, sizeof(tunnel_key)) == 0)
        {
            result->tunnel_obj = entry->p_tunnel;
            break;
        }
    }

    if (result->tunnel_obj == NULL)
    {
        bdmf_mattr_handle tunnel_attrs;
        
        /* Check if we've reached the maximum number of tunnel objects */
        if (count_active_tunnels() >= RDPA_MAX_TUNNELS)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "Maximum number of tunnel objects (%d) already allocated\n", RDPA_MAX_TUNNELS);
            rc = BDMF_ERR_TOO_MANY;
            goto error;
        }

        tunnel_attrs = bdmf_mattr_alloc(rdpa_tunnel_drv());
        memset(&rdpa_tunnel, 0, sizeof(rdpa_tunnel_cfg_t));

        /* create new tunnel object */
        rc = bdmf_new_and_set(rdpa_tunnel_drv(), NULL, tunnel_attrs, &(result->tunnel_obj));
        bdmf_mattr_free(tunnel_attrs);
        if (rc)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed creating tunnel object\n");
            goto error;
        }

        build_dslite_tunnel_header(blog_p, &rdpa_tunnel);

        rc = rdpa_tunnel_cfg_set(result->tunnel_obj, &rdpa_tunnel);
        if (rc)
        {
            bdmf_destroy(result->tunnel_obj);
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed updating tunnel object\n");
            goto error;
        }

        new_entry = bdmf_alloc(sizeof(tunnel_entry_t));
        memcpy(&(new_entry->key), &flow_tunnel_key, sizeof(tunnel_key));
        new_entry->p_tunnel = result->tunnel_obj;
        rdpa_tunnel_index_get(result->tunnel_obj, &(new_entry->index)); 
        DLIST_INSERT_HEAD(&tunnel_entry_list, new_entry, list);
    }
error:
    if (rc)
    {
        result->has_tunnel_ip = 0;
        result->tunnel_ip_idx = 0;
    }
    return rc;
}

#if defined(CONFIG_RNR_L2TP_HW_ACCEL_4GEN)
static void build_l2tp_tunnel_header_ipv4(Blog_t *blog_p, rdpa_tunnel_cfg_t *my_rdpa_tunnel)
{
    uint8_t *data_p = my_rdpa_tunnel->tunnel_header;
    BlogTuple_t *deltx_p = &blog_p->deltx_tuple;
    BlogHeader_t *bhtx_p = &blog_p->tx;
    BlogL2tp_t *l2tp_p = &blog_p->l2tptx;
    uint16_t icsum16, ip_hdr_len;
    uint16_t l3_total_length;
    struct udphdr *uh;
    uint16_t *l2tp_hdr;
    uint16_t *ppp_hdr;
    struct iphdr *ip;

    /* Copy tunnel L2 */
    memcpy(data_p, bhtx_p->l2hdr, bhtx_p->length);
    data_p += bhtx_p->length;
    my_rdpa_tunnel->layer3_offset = my_rdpa_tunnel->tunnel_header_length = bhtx_p->length;

    ip = (struct iphdr *)data_p;

    /* Insert IPV4 Hdr. Length and CSUM add later */
    ip_hdr_len = sizeof(*ip);
    ip->version = 4;
    ip->ihl = 5;
    ip->frag_off = (l2tp_p->fragflag ? htons(BLOG_IP_FLAG_DF) : 0);
    ip->protocol = BLOG_IPPROTO_UDP;

    ip->tos = deltx_p->tos;
    ip->id = htons(l2tp_p->ipid);
    ip->ttl = deltx_p->ttl;
    memcpy(&ip->saddr, &deltx_p->saddr, 4);
    memcpy(&ip->daddr, &deltx_p->daddr, 4);
    uh = (struct udphdr *)(ip + 1);

    my_rdpa_tunnel->layer4_offset = my_rdpa_tunnel->layer3_offset + ip_hdr_len;

    /* Add UDP header */
    uh->source = deltx_p->port.source;
    uh->dest = deltx_p->port.dest;

    /* Add L2TP header */
    l2tp_hdr = (uint16_t *)(uh + 1);

    *l2tp_hdr = htons(l2tp_p->l2tp_flags.u16);
    l2tp_hdr++;
    if (l2tp_p->l2tp_flags.lenBit)
    {
        *l2tp_hdr = htons(l2tp_p->length);
        l2tp_hdr++;
    }
    *l2tp_hdr = htons(l2tp_p->tunnelId);
    l2tp_hdr++;
    *l2tp_hdr = htons(l2tp_p->sessionId);
    l2tp_hdr++;
    if (l2tp_p->l2tp_flags.seqBit)
    {
        *l2tp_hdr = htons(l2tp_p->seqNum);
        l2tp_hdr++;
        *l2tp_hdr = htons(l2tp_p->expSeqNum);
        l2tp_hdr++;
    }
    if (l2tp_p->l2tp_flags.offsetBit)
    {
        *l2tp_hdr = htons(l2tp_p->offsetSize);
        l2tp_hdr++;
    }

    ppp_hdr = l2tp_hdr;
    if (l2tp_p->pppInfo == BLOG_PPP_ADDR_CTL)
    {
        *ppp_hdr = htons(l2tp_p->pppInfo);
        ppp_hdr++;
    }

    *ppp_hdr = htons(l2tp_p->pppProto);
    ppp_hdr++;

    my_rdpa_tunnel->local_ip.addr.ipv4 = htonl(deltx_p->saddr);
    my_rdpa_tunnel->local_ip.family = bdmf_ip_family_ipv4;
    my_rdpa_tunnel->l2tp_header_size = (uint8_t)(((uint8_t *)l2tp_hdr) - ((uint8_t *)(uh + 1)));
    my_rdpa_tunnel->ppp_header_size = (uint8_t)(((uint8_t *)ppp_hdr) - ((uint8_t *)l2tp_hdr));

    uh->len = htons((uint8_t)(BLOG_UDP_HDR_LEN + my_rdpa_tunnel->l2tp_header_size + my_rdpa_tunnel->ppp_header_size + l2tp_p->hlen));
    uh->check = 0;

    /* Update IP header */
    l3_total_length = (uint8_t *)ppp_hdr - (uint8_t *)ip;
    /* compute incremental checksum for:
       total length = ip_len + udp_len + l2tp_len + ppp_len (old value (from FC) = 0 )
       ipid = 0
       */

    icsum16 = _compute_icsum16(0, 0, htons(l3_total_length));
    icsum16 = _compute_icsum16(icsum16, 0, ip->id);
    icsum16 = _compute_icsum16(icsum16, *(uint16_t *)ip, *(uint16_t *)ip);
    ip->check = _apply_icsum(deltx_p->check, (__force uint32_t)icsum16);
    ip->tot_len = htons(l3_total_length);

    my_rdpa_tunnel->tunnel_header_length += l3_total_length;

    if (my_rdpa_tunnel->tunnel_header_length > RDPA_MAX_TUNNEL_HEADER_LEN)
        __logError("tunnel header length(%d) > RDPA_MAX_TUNNEL_HEADER_LEN(%d)", my_rdpa_tunnel->tunnel_header_length, RDPA_MAX_TUNNEL_HEADER_LEN);

    my_rdpa_tunnel->tunnel_type = rdpa_tunnel_l2tp;
}

static int add_l2tp_tunnel_commands(Blog_t *blog_p, rdpa_ip_flow_result_t *result)
{
    tunnel_entry_t *entry, *tmp_entry, *new_entry;
    int rc;

    /* Currently, on IPv4 is supported */
    if (!blog_p->tx.info.bmap.DEL_IPv4)
    {
        rc = -1;
        BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "L2TP is support for IPv4 only\n");
        goto error;
    }

    /* Build tunnel header first */
    memset(&rdpa_tunnel, 0, sizeof(rdpa_tunnel_cfg_t));
    build_l2tp_tunnel_header_ipv4(blog_p, &rdpa_tunnel);

    rc = add_tx_tunnel_ip_commands(blog_p, result);
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed creating tunnel ip object\n");
        return rc;
    }

    memset(&flow_tunnel_key, 0, sizeof(tunnel_key));
    result->action_vec |= rdpa_fc_action_l2tp_tunnel;

    if (TX_IPV4(blog_p) || RX_IPV4(blog_p)) /* TX_LIP4  TX: PLD_IPv4  L2TP  DEL_IPv4  RX: PLD_IPv4 */
    {
        flow_tunnel_key.dst_ip.family = bdmf_ip_family_ipv4;
        flow_tunnel_key.dst_ip.addr.ipv4 = blog_p->deltx_tuple.daddr;
        flow_tunnel_key.src_ip.family = bdmf_ip_family_ipv4;
        flow_tunnel_key.src_ip.addr.ipv4 = blog_p->deltx_tuple.saddr;
    }
    else
    {
        flow_tunnel_key.dst_ip.family = bdmf_ip_family_ipv6;
        memcpy(&flow_tunnel_key.dst_ip.addr.ipv6, &blog_p->del_tupleV6.daddr, 16);
        flow_tunnel_key.src_ip.family = bdmf_ip_family_ipv6;
        memcpy(&flow_tunnel_key.src_ip.addr.ipv6, &blog_p->del_tupleV6.saddr, 16);
    }

    flow_tunnel_key.prot_key = blog_p->l2tptx.tunnelId;
    flow_tunnel_key.prot_key <<= 16;
    flow_tunnel_key.prot_key |= blog_p->l2tptx.sessionId;

    DLIST_FOREACH_SAFE(entry, &tunnel_entry_list, list, tmp_entry)
    {
        if (memcmp(&(entry->key), &flow_tunnel_key, sizeof(tunnel_key)) == 0)
        {
            result->tunnel_obj = entry->p_tunnel;
            break;
        }
    }

    if (result->tunnel_obj == NULL)
    {
        bdmf_mattr_handle tunnel_attrs;
        
        /* Check if we've reached the maximum number of tunnel objects */
        if (count_active_tunnels() >= RDPA_MAX_TUNNELS)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "Maximum number of tunnel objects (%d) already allocated\n", RDPA_MAX_TUNNELS);
            rc = BDMF_ERR_TOO_MANY;
            goto error;
        }

        tunnel_attrs = bdmf_mattr_alloc(rdpa_tunnel_drv());

        /* create new tunnel object */
        rc = bdmf_new_and_set(rdpa_tunnel_drv(), NULL, tunnel_attrs, &(result->tunnel_obj));
        bdmf_mattr_free(tunnel_attrs);
        if (rc)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed creating tunnel object\n");
            goto error;
        }

        rc = rdpa_tunnel_cfg_set(result->tunnel_obj, &rdpa_tunnel);
        if (rc)
        {
            bdmf_destroy(result->tunnel_obj);
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "failed updating tunnel object\n");
            goto error;
        }

        new_entry = bdmf_alloc(sizeof(tunnel_entry_t));
        memcpy(&(new_entry->key), &flow_tunnel_key, sizeof(tunnel_key));
        new_entry->p_tunnel = result->tunnel_obj;
        rdpa_tunnel_index_get(result->tunnel_obj, &(new_entry->index)); 
        DLIST_INSERT_HEAD(&tunnel_entry_list, new_entry, list);
    }

    rc = 0;

error:
    if (rc)
    {
        result->has_tunnel_ip = 0;
        result->tunnel_ip_idx = 0;
    }
    return rc;
}
#endif

static int is_blog_routed(Blog_t *blog_p)
{
    int is_routed = 0;

    if (CHK4in6(blog_p))
    {
        is_routed = 1;
    }
    else if(CHK4to4(blog_p) || PTG4(blog_p) || PTE4(blog_p))
    {
        if (blog_p->rx.tuple.ttl != blog_p->tx.tuple.ttl)
            is_routed = 1;
    } else if (CHK6to6(blog_p))
    {
        if (blog_p->tupleV6.rx_hop_limit != blog_p->tupleV6.tx_hop_limit)
            is_routed = 1;
    }
    else if (MAPT(blog_p))
    {
        is_routed = 1;
    }

    return is_routed;
}

static int add_fwd_commands(rdpa_ip_flow_result_t *result, Blog_t *blog_p, rdpa_traffic_dir dir)
{
    int rc;
    char port_name[IFNAMSIZ];
    int add_rx_tunnel = 0;

    if ((result->port_egress_obj = blog_parse_egress_port_get(blog_p)) == NULL)
    {
        blog_error("Egress port object NULL blog_p->tx_dev_p %s", BLOG_TX_DEV_NAME(blog_p));
        return -1;
    }

    rdpa_port_name_get(result->port_egress_obj, port_name, IFNAMSIZ);

    if (blog_p->tx.info.phyHdrType == BLOG_GPONPHY || blog_p->tx.info.phyHdrType == BLOG_EPONPHY)
    {
        result->wan_flow = blog_p->tx.info.channel;
        if ((blog_p->tx.info.phyHdrType == BLOG_GPONPHY) && (result->wan_flow == 0))
        {
            /* Do not accelerate a data flow to the OMCI GEM port. */
            __logError("<port:gpon,gemid:%d>", result->wan_flow);
            return -1;
        }
        else
        {
            __logDebug("<port:gpon/epon,gemid/llid:%d>", result->wan_flow);
        }
    }
    /* US GBE, DS and LAN<->WLAN */
    else if ((blog_p->tx.info.phyHdrType == BLOG_ENETPHY || blog_p->tx.info.phyHdrType == BLOG_WLANPHY ||
              blog_p->tx.info.phyHdrType == BLOG_SPDTST))
    {
        if (blog_p->tx.info.phyHdrType == BLOG_SPDTST)
        {
            if ( blog_p->spdtst_bits.is_tcp)
            {
                uint8_t is_hw_mode = blog_p->spdtst_bits.is_hw; 

                result->action = rdpa_forward_action_forward;
                result->trap_reason = rdpa_cpu_rx_reason_udef_7;
                result->is_tcpspdtest = blog_p->spdtst_bits.is_tcp;
                result->tcpspdtest_is_upload = blog_p->spdtst_bits.is_dir_upload;
                result->spdtest_stream_id = blog_p->spdtst_bits.stream_idx;
                result->action_vec |= is_hw_mode ? 0 : rdpa_fc_action_no_forward;
            }
        }
        else
        {
            __logDebug("LAN/WLAN result port %s\n", port_name);
            if (blog_p->tx.info.phyHdrType == BLOG_WLANPHY)
                result->ssid = rdpa_mw_root_dev2rdpa_ssid(BLOG_TX_DEV_P(blog_p));
        }
        __logDebug("<dir:%s, port:%s>", dir == rdpa_dir_us ? "us" : "ds", port_name);
    }
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    else if (blog_p->tx.info.phyHdrType == BLOG_GENPHY)
    {
        result->wan_flow = 0 ; /* Don't care */
    }
#endif

    else
    {
        __logDebug("Unsupported phy<%d>", blog_p->tx.info.phyHdrType);
        return -1;
    }

    if (blog_p->rx.info.phyHdrType == BLOG_SPDTST)
    {
        if ((blog_p->spdtst_bits.is_hw) && (!blog_p->is_tr471_flow))
        {
            /* To avoid drop of the packets by QM, mark the packets as generated by speed test. */
            result->action_vec |= rdpa_fc_action_spdt_gen;
        }
    }

#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    if (blog_p->tx.info.phyHdrType == BLOG_GENPHY)
    {
        pktrunner_build_gdx_result(blog_p, result);

        __logDebug("ucast: gdx_tx: is_gdx_tx %d gdx_prio %d gendev_ctx_data %d\n", result->is_gdx_tx, result->gdx_prio,
            result->gdx_ctx_data);
    }
    else
#endif
#if !defined(CONFIG_ONU_TYPE_SFU)
    /* Assign queue (queue should be configured elsewhere of course),
       XXX: group is alway 0 SP */
    if(blog_p->tx.info.phyHdrType != BLOG_WLANPHY)
#endif
    	result->queue_id = blog_bcmmark_get_q_prio(blog_p);

#if defined(SCORE_SUPPORT)
    result->score_stream_incarn = blog_p->score_info.score_key.incarn;
    result->score_stream_dir = blog_p->score_info.score_key.dir;
    result->score_stream_id = blog_p->score_info.score_key.idx;
    result->score_dcp_bitmask = blog_p->score_info.score_dcp_bitmask;
    __logDebug("ucast: score: stream_id:%d dir:%d incarn:%d dcp_bitmask:%d\n", result->score_stream_id,
               result->score_stream_dir, result->score_stream_incarn, result->score_dcp_bitmask);
#endif

    /* Limit the applicability to GPON. */
    if ((blog_p->tx.info.phyHdrType == BLOG_GPONPHY) ||
      (blog_p->rx.info.phyHdrType == BLOG_GPONPHY))
    {
        result->drop_eligibility = get_runner_drop_eligibility(
          blog_bcmmark_get_drop_eligibility(blog_p));
    }

    if (is_blog_routed(blog_p))
        result->action_vec |= rdpa_fc_action_ttl;

    if (CHK4in6(blog_p))
    {
        result->action_vec |= rdpa_fc_action_dslite_tunnel;
        if (dir == rdpa_dir_us)
        {
            rc = add_dslite_tunnel_commands(blog_p, result);
            if (rc)
                return -1;
        }
        else
            add_rx_tunnel = 1;
    }
    else if (CHK4to4(blog_p) || PTG4(blog_p) || PTE4(blog_p) || CHK6to6(blog_p))
    {
        ;/*  do nothing ttl action is set if routed */
    }
    else if (MAPT(blog_p))
    {
        result->action_vec |= rdpa_fc_action_mapt;
        result->is_df = blog_p->is_df;

        if (MAPT_DN(blog_p))
        {
            result->mapt_cfg.tos_tc = blog_p->tx.tuple.tos;
            result->mapt_cfg.proto = blog_p->key.protocol;
            result->mapt_cfg.src_ip.family = bdmf_ip_family_ipv4;
            memcpy(&result->mapt_cfg.src_ip.addr.ipv4, &blog_p->tx.tuple.saddr, sizeof(bdmf_ipv4));
            memcpy(&result->mapt_cfg.dst_ip.addr.ipv4, &blog_p->tx.tuple.daddr, sizeof(bdmf_ipv4));
            result->mapt_cfg.src_port = blog_p->tx.tuple.port.source;
            result->mapt_cfg.dst_port = blog_p->tx.tuple.port.dest;
            result->mapt_cfg.l4csum = blog_p->tx.tuple.check;
            result->mapt_cfg.l3csum = blog_p->rx.tuple.check;
        }
        else
        {
            result->mapt_cfg.tos_tc = PKT_IPV6_GET_TOS_WORD(blog_p->tupleV6.word0);
            result->mapt_cfg.proto = blog_p->key.protocol;
            result->mapt_cfg.src_ip.family = bdmf_ip_family_ipv6;
            memcpy(&result->mapt_cfg.src_ip.addr.ipv6, &blog_p->tupleV6.saddr, sizeof(bdmf_ipv6_t));
            memcpy(&result->mapt_cfg.dst_ip.addr.ipv6, &blog_p->tupleV6.daddr, sizeof(bdmf_ipv6_t));
            result->mapt_cfg.src_port = blog_p->tupleV6.port.source;
            result->mapt_cfg.dst_port = blog_p->tupleV6.port.dest;
            result->mapt_cfg.l4csum = blog_p->tx.tuple.check;
            result->mapt_cfg.l3csum = 0; /* IPv6 header does not have CSUM */
        }
    }
    else if (TX_GRE(blog_p) ^ RX_GRE(blog_p)) /* The transmit should be different from recieve for perfrom termination */
    {
        if (TX_GRE(blog_p)) 
        {
            rc = add_gre_tunnel_commands(blog_p, result);
            if (rc)
                return -1;
        }
        else
            add_rx_tunnel = 1;
    }
#if defined(CONFIG_RNR_L2TP_HW_ACCEL_4GEN)
    else if (TX_L2TPV2(blog_p) ^ RX_L2TPV2(blog_p)) /* L2TPv2 termination direction check */
    {
        if (TX_L2TPV2(blog_p))
        {
            rc = add_l2tp_tunnel_commands(blog_p, result);
            if (rc)
                return -1;
        }
        else
            add_rx_tunnel = 1;
    }
#endif
    else if (RX_VXLAN(blog_p) ^ TX_VXLAN(blog_p)) /* The transmit should be different from recieve for perfrom termination */
    {
        if (TX_VXLAN(blog_p))
        {
            rc = add_vxlan_tunnel_commands(blog_p, result);
            if (rc)
                return -1;
        }
        else
            add_rx_tunnel = 1;
    }
    else
    {
        __logError("Unable to determine if the flow is routed/bridged (%d)", __LINE__);
        return -1;
    }

    if (add_rx_tunnel && blog_p->is_inner_flow)
    {
        rc = add_rx_tunnel_ip_commands(blog_p, result);
        if (rc)
            return -1;
    }

    return 0;
}

static void check_score_ctx_size(rdpa_ip_flow_result_t *ip_flow_result, int cur_l2_size, int max_l2_size)
{
    /* score info is shared with l2 header context, if no room for both, disable score */
    if ((ip_flow_result->score_stream_id != 0) && (cur_l2_size > max_l2_size - SCORE_CTX_SIZE))
    {
        __logError("L2 header with SCORE size %u exceeded the maximum %d, disable SCORE on the flow\n",
                   cur_l2_size, max_l2_size - SCORE_CTX_SIZE);
        ip_flow_result->score_stream_id = 0;
        ip_flow_result->score_stream_incarn = 0;
        ip_flow_result->score_stream_dir = 0;
        ip_flow_result->score_dcp_bitmask = 0;
    }
}

static int add_l2_commands(rdpa_ip_flow_result_t *ip_flow_result, Blog_t *blog_p, BCM_HwAccelPrepend_t *p_prepend)
{
    int bcmtaglocation = 2 * ETH_ALEN;
    int l2_header_start_offset = 0, local_l2_header_size = 0, num_of_vtags = 0;
    int local_l2_header_offset = 0;
    uint8_t local_l2_header[RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE] = {};
    uint8_t rx_length = blog_p->rx.length;
    uint8_t tx_length = blog_p->tx.length;

    ip_flow_result->ovid_offset = rdpa_vlan_offset_12;

    BCM_ASSERT((blog_p->tx.length <= 32));
    local_l2_header_size = 0;

#if !defined(CONFIG_ONU_TYPE_SFU)
    if ((blog_p->tx.info.phyHdrType == BLOG_WLANPHY) &&
        ((!blog_p->wfd.nic_ucast.is_wfd && l2_header_need_llc_snap(blog_p->rnr.radio_idx)) ||
         (blog_p->wfd.nic_ucast.is_wfd && blog_p->wfd.nic_ucast.is_chain && blog_p->wfd.nic_ucast.llcsnap_flag)))
    {
        /* Check if need to add LLC Snap */
        l2_header_start_offset += L2_DOT11_LLC_SNAP_HDR_LEN;
        ip_flow_result->action_vec |= rdpa_fc_action_llc_snap_set_len;
    }
#endif

    ip_flow_result->pathstat_idx = blog_p->hw_pathstat_idx;
    if (blog_p->rx.multicast)
        pathstat_idx_map[blog_p->hw_pathstat_idx] = PKTRNR_FLOW_TYPE_MC;
    else if (blog_p->rx.info.bmap.PLD_L2)
        pathstat_idx_map[blog_p->hw_pathstat_idx] = PKTRNR_FLOW_TYPE_L2;
    else
        pathstat_idx_map[blog_p->hw_pathstat_idx] = PKTRNR_FLOW_TYPE_L3;

    /* get_max_rx_pkt_len including crc according to mtu */
    ip_flow_result->max_pkt_len = blog_p->rx_max_pktlen + 4;

    if (TX_GRE(blog_p) && !RX_GRE(blog_p)) /* GRE TX Termination, the L2 should be of the encapsulated packet since the L2 of the tunnel is stored in tunnel object */
    {
        BlogGre_t *gre_p = &blog_p->gretx;

        local_l2_header_offset = blog_p->rx.length - gre_p->l2_hlen - l2_header_start_offset;
        local_l2_header_size = gre_p->l2_hlen;

        check_score_ctx_size(ip_flow_result, local_l2_header_size + l2_header_start_offset, RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE);

        if (local_l2_header_size + l2_header_start_offset > RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE)
        {
            __logError("L2 header size %u exceeded the maximum %d\n", local_l2_header_size, RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE);
            return -1;
        }

        memcpy(&local_l2_header[l2_header_start_offset], gre_p->l2hdr, gre_p->l2_hlen);
    }
    else if (TX_L2TPV2(blog_p) && !RX_L2TPV2(blog_p))
    {
        local_l2_header_offset = 0;
        local_l2_header_size = 0;
    }
    else
    {
        uint8_t *l2hdr = blog_p->tx.l2hdr;

        if (RX_GRE(blog_p) && !TX_GRE(blog_p))
        {
            rx_length = blog_p->grerx.l2_hlen;
        }
        else if (RX_L2TPV2(blog_p) && !TX_L2TPV2(blog_p))
        {
            rx_length = 0; /* L2TPP/PPP/IP no L2 header */
        }

        num_of_vtags = blog_num_of_vtags(blog_p);

        ip_flow_result->l2_header_number_of_tags = num_of_vtags;
        local_l2_header_offset = rx_length - tx_length - l2_header_start_offset;
        local_l2_header_size += tx_length;

        check_score_ctx_size(ip_flow_result, local_l2_header_size + l2_header_start_offset, RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE);

        if (local_l2_header_size + l2_header_start_offset > RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE)
        {
            __logError("L2 header size %u exceeded the maximum %d\n", local_l2_header_size, RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE);
            return -1;
        }

        if (tx_length)
        {
            /* not L3 only packet */
            memcpy(&local_l2_header[l2_header_start_offset], l2hdr, bcmtaglocation);
            memcpy(&local_l2_header[l2_header_start_offset + bcmtaglocation], l2hdr + bcmtaglocation, tx_length - bcmtaglocation);
        }
    }

#if !defined(CONFIG_ONU_TYPE_SFU)
    if ((blog_p->rx.info.bmap.LLC_SNAP == 1) && (blog_p->tx.info.bmap.LLC_SNAP == 1)) /* LLC/SNAP PASSTHROUGH case */
    {
        local_l2_header_size -= BLOG_LLC_SNAP_8023_LEN; /* no need copy LLC_SNAP in case of llc/snap passThrough */
    }

    if (l2_header_start_offset)
    {
        l2_header_insert_llc_snap(local_l2_header, blog_p);
        local_l2_header_size += L2_DOT11_LLC_SNAP_HDR_LEN;

        check_score_ctx_size(ip_flow_result, local_l2_header_size, RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE);

        if (local_l2_header_size > RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE)
        {
            __logError("L2 header size %u exceeded the maximum %d\n", local_l2_header_size, RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE);
            return -1;
        }
    }
#endif

    if (p_prepend->size)
    {
        /* Align prepend to 2 for L3 packets */
        if ((local_l2_header_size + p_prepend->size) % 4 != 2)
        {
            int pad_size = (6 - ((local_l2_header_size + p_prepend->size) % 4)) % 4;

            memset(p_prepend->data + p_prepend->size, 0, pad_size);
            p_prepend->size += pad_size;

            p_prepend->data[3] = p_prepend->size;
        }

        /* We assume that there is not enough headroom for gdx prepend and llc snap */
        if (l2_header_start_offset)
        {
            __logError("\nErr: Can't prepend GDX data. %d bytes of prepend data "
                "already configured, prepend_size = %d\n", l2_header_start_offset, p_prepend->size);
            return -1;
        }

        memcpy(ip_flow_result->l2_header, p_prepend->data, p_prepend->size);
    }
    else if (unlikely(!local_l2_header_size))
    {
        /* pure L3 packet without prepend - skip the L2 header copy */
        ip_flow_result->action_vec |= rdpa_fc_action_skip_l2_hdr_copy;
    }

    ip_flow_result->l2_header_offset = local_l2_header_offset - p_prepend->size;
    ip_flow_result->l2_header_size = local_l2_header_size + p_prepend->size;

    check_score_ctx_size(ip_flow_result, ip_flow_result->l2_header_size, RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE);

    if (local_l2_header_size > RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE ||
        ip_flow_result->l2_header_size > RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE)
    {
        __logError("L2 header size %u exceeded the maximum %d\n", ip_flow_result->l2_header_size,
            RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE);
        return -1;
    }

    if (local_l2_header_size)
        memcpy(ip_flow_result->l2_header + p_prepend->size, local_l2_header, local_l2_header_size);

    if (TX_PPPOE(blog_p))
    {
        /* GRE or PPOE origination */
        if ((TX_GRE(blog_p)) || !(RX_PPPOE(blog_p)))
        {
            ip_flow_result->action_vec |= rdpa_fc_action_pppoe;
        }
        else if (!blog_p->is_routed && PT_PPPOE(blog_p))
        {
            ip_flow_result->action_vec |= rdpa_fc_action_pppoe_passthrough;
        }
    }

#if !defined(CONFIG_ONU_TYPE_SFU)
    /* set WLAN acceleration info */
    if (blog_p->tx.info.phyHdrType == BLOG_WLANPHY)
    {
        pktrunner_build_wlan_result(blog_p, ip_flow_result);
    }
#endif

    if (!p_prepend->size && !is_force_l2_hdr_cpy_set() && ((rx_length == tx_length) &&
        (memcmp ((const void *)blog_p->tx.l2hdr, (const void *)blog_p->rx.l2hdr, rx_length) == 0)) && 
         (!(ip_flow_result->action_vec & (~FC_ACTIONS_NOT_AFFECTING_L2))) && !((RX_VXLAN(blog_p) ^ TX_VXLAN(blog_p))))
    {
        __logDebug("set flow with skip l2_hdr_copy\n");
        ip_flow_result->action_vec |= rdpa_fc_action_skip_l2_hdr_copy;
    }
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    /* l2 flooding set */
    if (BLOG_RX_UNKNOWN_UCAST(blog_p))
    {
        ip_flow_result->is_flood = 1;
        if (blog_p->client_id == BLOG_GROUP_MASTER_CLIENT_ID) /* master flow */
        {
            ip_flow_result->is_group_master = 1;
            blog_copy_group_client_bitmap(blog_p->group_type, blog_p->group_bitmap_idx, ip_flow_result->clients_vector, 1);
            ip_flow_result->is_routed = 0; /* todo calculate is routed for impl1 */
            ip_flow_result->fwd_and_trap = blog_p->fwd_and_trap;
            ip_flow_result->max_pkt_len = blog_p->rx_max_pktlen + 4;
        }
        else
        {
            ip_flow_result->is_group_master = 0;
            if (blog_p->pkt_drop)
            {
                ip_flow_result->action_vec |= rdpa_fc_action_no_forward;
            }
        }
    }
#endif

    return 0;
}

static int add_l3_commands(rdpa_ip_flow_result_t *ip_flow_result, Blog_t *blog_p)
{
    BlogTuple_t *rxIp_p = &blog_p->rx.tuple;
    BlogTuple_t *txIp_p = &blog_p->tx.tuple;
    rdpa_traffic_dir dir = __isRxWanPort(blog_p) ? rdpa_dir_ds : rdpa_dir_us;
    bdmf_object_handle system = NULL;
    rdpa_system_cfg_t cfg;
    int rc;
    uint8_t rx_tos = blog_get_tos(blog_p, BLOG_DIR_RX_TOS);
    uint8_t tx_tos = blog_get_tos(blog_p, BLOG_DIR_TX_TOS);

    rc = rdpa_system_get(&system);
    rc = rc ? rc : rdpa_system_cfg_get(system, &cfg);
    BUG_ON(rc != BDMF_ERR_OK);


    if (T4in6DN(blog_p))
    {
        /* XXX: tunneling */
    }
    else if (T4in6UP(blog_p))
    { }
    else if ((blog_p->rx.info.bmap.PLD_IPv6) || (blog_p->l2_ipv6))
    {   /* rx IPv6; tx IPv6 */
        if (is_ecn_remark_set())
        {
            if ((blog_p->tupleV6.rx_tos !=
                PKT_IPV6_GET_TOS_WORD(blog_p->tupleV6.word0)) || cfg.force_dscp_remark)
            {
                ip_flow_result->action_vec |= rdpa_fc_action_dscp_remark;
                ip_flow_result->dscp_value = tx_tos;
                __logDebug("Replace DSCPv6<%d>", ip_flow_result->dscp_value);
            }
        }
        else
        {  /* Note: we are not remarking ECN */
            if ((blog_p->tupleV6.rx_tos >> BLOG_RULE_DSCP_IN_TOS_SHIFT !=
                PKT_IPV6_GET_TOS_WORD(blog_p->tupleV6.word0) >> BLOG_RULE_DSCP_IN_TOS_SHIFT) || cfg.force_dscp_remark)
            {
                ip_flow_result->action_vec |= rdpa_fc_action_dscp_remark;
                ip_flow_result->dscp_value = tx_tos >> BLOG_RULE_DSCP_IN_TOS_SHIFT;
                __logDebug("Replace DSCPv6<%d>", ip_flow_result->dscp_value);
            }
        }
    }

    if (((rx_tos >> BLOG_RULE_DSCP_IN_TOS_SHIFT != tx_tos >> BLOG_RULE_DSCP_IN_TOS_SHIFT) &&
        (!T6in4UP(blog_p)) && (!T6in4DN(blog_p)) && !(blog_p->l2_ipv6) && !(blog_p->rx.info.bmap.PLD_IPv6)) || cfg.force_dscp_remark)
    {
        ip_flow_result->action_vec |= rdpa_fc_action_dscp_remark;
        /* Note: we are not remarking ECN */
        ip_flow_result->dscp_value = tx_tos >> BLOG_RULE_DSCP_IN_TOS_SHIFT;
        __logDebug("Replace DSCP<%d>", ip_flow_result->dscp_value);
    }

    if ((blog_p->rx.info.bmap.NPT6) || (blog_p->tx.info.bmap.NPT6))
    {
        __logDebug("%sNPT6", blog_p->rx.info.bmap.NPT6 ? "S" : "D");
        memcpy(&ip_flow_result->nat_ip.addr.ipv6, &blog_p->tupleV6.addr_npt6, sizeof(bdmf_ipv6_t));
        ip_flow_result->nat_ip.family = bdmf_ip_family_ipv6;
        ip_flow_result->action_vec |= rdpa_fc_action_nat;
    }

    if (blog_p->tx.info.bmap.PLD_IPv4 == 0 && !blog_p->l2_ipv4) /* tx is IPv6  */
        return 0; /* L3 IPv6 fields taken care of. OK to return */

    if (dir == rdpa_dir_us && rxIp_p->saddr != txIp_p->saddr && !(MAPT(blog_p)))
    {
        __logDebug("SNAT");
        ip_flow_result->nat_ip.addr.ipv4 = htonl(txIp_p->saddr);
        ip_flow_result->nat_ip.family = bdmf_ip_family_ipv4;
        if (blog_p->key.protocol == IPPROTO_TCP || blog_p->key.protocol == IPPROTO_UDP)
        {
            ip_flow_result->nat_port = htons(txIp_p->port.source);
            ip_flow_result->action_vec |= rdpa_fc_action_nat;
        }
        else if (blog_p->key.protocol == IPPROTO_GRE || blog_p->key.protocol == IPPROTO_ESP)
        {
            ip_flow_result->action_vec |= rdpa_fc_action_nat;
        }        
        else if (!TX_GRE(blog_p) && accepatable_ipproto(blog_p->key.protocol))
        {
            ip_flow_result->action_vec |= rdpa_fc_action_nat;
        }
    }
    else if (dir == rdpa_dir_ds && rxIp_p->daddr != txIp_p->daddr && !(MAPT(blog_p)))
    {
        __logDebug("DNAT");
        ip_flow_result->nat_ip.addr.ipv4 = htonl(txIp_p->daddr);
        ip_flow_result->nat_ip.family = bdmf_ip_family_ipv4;
        if (blog_p->key.protocol == IPPROTO_TCP || blog_p->key.protocol == IPPROTO_UDP)
        {
            ip_flow_result->nat_port = htons(txIp_p->port.dest);
            ip_flow_result->action_vec |= rdpa_fc_action_nat;
        }
        else if (blog_p->key.protocol == IPPROTO_GRE || blog_p->key.protocol == IPPROTO_ESP)
        {
            ip_flow_result->action_vec |= rdpa_fc_action_nat;
        }
        else if (!RX_GRE(blog_p) && accepatable_ipproto(blog_p->key.protocol))
        {
            ip_flow_result->action_vec |= rdpa_fc_action_nat;
        }
    }

    if (blog_p->key.protocol == IPPROTO_GRE && rxIp_p->gre_callid != txIp_p->gre_callid)
    {
        ip_flow_result->nat_port = htons(txIp_p->gre_callid);
        ip_flow_result->action_vec |= rdpa_fc_action_gre_remark;
    }

    if ((ip_flow_result->action_vec & rdpa_fc_action_skip_l2_hdr_copy) && (!(ip_flow_result->action_vec & (~FC_ACTIONS_NOT_AFFECTING_PAYLOAD))))
    {
        __logDebug("set flow with skip hdr_copy\n");
        ip_flow_result->action_vec |= rdpa_fc_action_skip_hdr_copy;
    }

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    /* l3 flooding set */
    if (BLOG_RX_UNKNOWN_UCAST(blog_p))
    {
       ip_flow_result->is_flood = 1;
       if (blog_p->client_id ==  BLOG_GROUP_MASTER_CLIENT_ID) /* master flow */
       {
           ip_flow_result->is_group_master = 1;
           blog_copy_group_client_bitmap(blog_p->group_type, blog_p->group_bitmap_idx, ip_flow_result->clients_vector, 1);
           ip_flow_result->is_routed = 0;
           ip_flow_result->fwd_and_trap = blog_p->fwd_and_trap;
           ip_flow_result->max_pkt_len = blog_p->rx_max_pktlen + 4;
       }
       else
       {
           if (blog_p->pkt_drop)
           {
               ip_flow_result->action_vec |= rdpa_fc_action_no_forward;
           }
           ip_flow_result->is_group_master = 0;
       }
    }
#endif

    return 0;
}

static int add_sq_commands(rdpa_ip_flow_result_t *ip_flow_result, Blog_t *blog_p)
{
    rdpa_traffic_dir dir = __isRxWanPort(blog_p) ? rdpa_dir_ds : rdpa_dir_us;

    if(blog_bcmmark_get_sq_en_mark(blog_p) && (dir == rdpa_dir_ds))
        blog_p->dpi_queue = blog_bcmmark_get_sq_id_mark(blog_p);

    if (blog_p->dpi_queue >= RDPA_MAX_SERVICE_QUEUES)
    {
        ip_flow_result->action_vec &= ~rdpa_fc_action_service_q;
        return 0;
    }

    if (dir == rdpa_dir_us)
    {
        ip_flow_result->queue_id = blog_p->dpi_queue + XRDP_US_SQ_OFFSET;
    }
    else
    {
        ip_flow_result->service_q_id = blog_p->dpi_queue;
        ip_flow_result->action_vec |= rdpa_fc_action_service_q;
    }

    return 0;
}

static int is_ip_proto_acceleration_supported(Blog_t *blog_p)
{
    switch (blog_p->key.protocol)
    {
    case IPPROTO_ICMP:
    case IPPROTO_IGMP:
        return 0;
    default:
        break;
    }
    return 1;
}

static int runner_ucast_flow_common_result_prepare(Blog_t *blog_p, rdpa_traffic_dir dir, rdpa_ip_flow_result_t *result, BCM_HwAccelPrepend_t *p_prepend)
{
    int rc;

    add_qos_commands(dir, result, blog_p);

    rc = add_l2_commands(result, blog_p, p_prepend);
    if (rc)
    {
        __logInfo("Failed to add L2 commands");
        goto exit;
    }

    rc = add_l3_commands(result, blog_p);
    if (rc)
    {
        __logInfo("Failed to add L3 commands");
        goto exit;
    }

    rc = add_sq_commands(result, blog_p);
    if (rc)
    {
        __logInfo("Failed to add SQ commands");
        goto exit;
    }

    if(blog_p->tx.info.phyHdrType == BLOG_SPDTST)    /* SPDTST flow */
    {
        if (!blog_p->spdtst_bits.is_tcp)
        {
            result->action = rdpa_forward_action_host;
            result->action_vec =  rdpa_fc_action_no_forward | rdpa_fc_action_spdsvc;
            result->spdtest_stream_id = blog_p->spdtst_bits.stream_idx;
        }
    }

    if (RX_GRE(blog_p) || RX_GRE_ETH(blog_p) || RX_L2TP(blog_p) || RX_VXLAN(blog_p) || RX_ESP(blog_p) ||
        T4in6DN(blog_p) || MAPT_DN(blog_p))
    {
        result->tunnel_termination = 1;
    }

exit:
    if (rc)
        return -1;
    return 0;
}


static bdmf_index runner_activate_l3_flow(Blog_t *blog_p, BCM_HwAccelPrepend_t *p_prepend)
{
    bdmf_index index = (bdmf_index)-1;
    int rc;

    memset(&ip_flow, 0, sizeof(rdpa_ip_flow_info_t));
    rc = pktrunner_l3_flow_key_construct(blog_p, &ip_flow.key);
    if (rc)
        goto error;

    rc = add_fwd_commands(&ip_flow.result, blog_p, ip_flow.key.dir);
    if (rc)
    {
        __logInfo("Failed to add FWD commands");
        goto error;
    }

    rc = runner_ucast_flow_common_result_prepare(blog_p, ip_flow.key.dir, &ip_flow.result, p_prepend);
    if (rc)
        goto error;

    if (blog_p->tx.info.phyHdrType == BLOG_SPDTST && !blog_p->spdtst_bits.is_tcp)
    {
        bdmf_object_handle udpspdt_obj;
        rdpa_udpspdtest_rx_info_t _rx_info = { 0 };
        int stream_idx = blog_p->spdtst_bits.stream_idx;;

        rc = rdpa_udpspdtest_get(&udpspdt_obj);
        if (rc)
        {
            __logError("Failed to create udpspdtest flow\n");
            goto error;
        }

        if (blog_p->is_inner_flow)
            _rx_info.tunnel_inner_pkt_offset = blog_p->tunnel.inner.inner_pkt_offset;

        _rx_info.flow_added = 1;
        rc = rdpa_udpspdtest_rx_info_set(udpspdt_obj, stream_idx, &_rx_info);
        if (rc == 0)
        {
            rc = rdpa_ip_class_flow_add(ip_class, &index, &ip_flow);
            if (rc)
            {
                _rx_info.flow_added = 0;
                rdpa_udpspdtest_rx_info_set(udpspdt_obj, stream_idx, &_rx_info);
            }
        }
    }
    else
    {
        rc = rdpa_ip_class_flow_add(ip_class, &index, &ip_flow);
    }
    if (rc < 0)
    {
        __logInfo("Failed to activate flow");
        goto error;
    }
 
    __logDebug("L3 flow activated, index = %ld", index);

error:
    return index;
}

static uint32_t pktrunner_l2flow_key_construct(Blog_t *blog_p, rdpa_l2_flow_key_t* l2_key)
{
    if (blog_p->is_inner_flow)
    {
        if (blog_p->tunnel.match.protocol == IPPROTO_GRE)
        {
            memcpy(&l2_key->src_mac, &blog_p->grerx.l2hdr[6], sizeof(BlogEthAddr_t));
            memcpy(&l2_key->dst_mac, &blog_p->grerx.l2hdr[0], sizeof(BlogEthAddr_t));
        }
        else if (RX_VXLAN(blog_p))
        {
            memcpy(&l2_key->src_mac, &blog_p->rx.l2hdr[6], sizeof(BlogEthAddr_t));
            memcpy(&l2_key->dst_mac, &blog_p->rx.l2hdr[0], sizeof(BlogEthAddr_t));
        }
        else
        {
            __logInfo("Flow Type proto<%d> is not supported", blog_p->tunnel.match.protocol);
            return -1;
        }
    }
    else
    {
        memcpy(&l2_key->src_mac, &blog_p->rx.l2hdr[6], sizeof(BlogEthAddr_t));
        memcpy(&l2_key->dst_mac, &blog_p->rx.l2hdr[0], sizeof(BlogEthAddr_t));
    }


    if ((l2_key->port_ingress_obj = blog_parse_ingress_port_get(blog_p)) == NULL)
    {
        __logError("Ingress port object NULL rxdev %s", dev_name_or_null(BLOG_RX_DEV_P(blog_p)));
        return -1;
    }
    l2_key->vtag_num = blog_p->vtag_num;

    if (l2_key->vtag_num > 0)
       l2_key->vtag0 = htonl(blog_p->vtag[0]);
    
    if (l2_key->vtag_num > 1)
        l2_key->vtag1 = htonl(blog_p->vtag[1]);

    l2_key->eth_type = htons(blog_p->eth_type);

    if (blog_p->rx.info.phyHdrType == BLOG_GPONPHY)    
    {
        __logDebug("source.phy GPON\n");
        l2_key->dir = rdpa_dir_ds;
        l2_key->wan_flow = blog_p->rx.info.channel;
    }
    else if (blog_p->rx.info.phyHdrType == BLOG_EPONPHY)
    {
        __logDebug("source.phy EPON\n");
        l2_key->dir = rdpa_dir_ds;
        l2_key->wan_flow = blog_p->rx.info.channel;
    }
    else if (blog_p->rx.info.phyHdrType == BLOG_ENETPHY && 
             __isRxEnetWanPort(blog_p))
    {
        __logDebug("source.phy ETH WAN\n");
        l2_key->dir = rdpa_dir_ds;
    }
    else
    {
        __logDebug("source.phy ETH/WLAN\n");
        l2_key->dir = rdpa_dir_us;
    }

    l2_key->tos = blog_get_tos(blog_p, BLOG_DIR_RX_TOS);

    l2_key->tcp_pure_ack = blog_p->is_inner_flow ? blog_p->tunnel.match.tcp_pure_ack : blog_p->key.tcp_pure_ack;

    l2_key->is_llc_snap = blog_p->tx.info.bmap.LLC_SNAP ? 1 : 0;
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    if (BLOG_RX_UNKNOWN_UCAST(blog_p))
        l2_key->client_idx = blog_p->client_id;
#endif
    /* End of key build */

    return 0;
}

static bdmf_index runner_activate_l2_flow(Blog_t *blog_p, BCM_HwAccelPrepend_t *p_prepend)
{
    bdmf_index index = (bdmf_index)-1;
    int add_rx_tunnel = 0;
    int rc;

    memset(&l2_flow, 0, sizeof(rdpa_l2_flow_info_t));
    /*Build Key*/
    pktrunner_l2flow_key_construct(blog_p, &l2_flow.key);

    /* Start of result build */
    if ((l2_flow.result.port_egress_obj = blog_parse_egress_port_get(blog_p)) == NULL)
    {
        blog_error("Egress port object NULL blog_p->tx_dev_p %s", BLOG_TX_DEV_NAME(blog_p));
        goto error;
    }

#if !defined(CONFIG_ONU_TYPE_SFU)
    if (blog_p->tx.info.phyHdrType == BLOG_WLANPHY)
        l2_flow.result.ssid = rdpa_mw_root_dev2rdpa_ssid(BLOG_TX_DEV_P(blog_p));
#endif

    if (blog_p->tx.info.phyHdrType == BLOG_GPONPHY || blog_p->tx.info.phyHdrType == BLOG_EPONPHY)
    {
        l2_flow.result.wan_flow = blog_p->tx.info.channel;
        if ((blog_p->tx.info.phyHdrType == BLOG_GPONPHY) && (l2_flow.result.wan_flow == 0))
        {
            /* Do not accelerate a data flow to the OMCI GEM port. */
            __logError("<port:gpon,gemid:%d>", l2_flow.result.wan_flow);
            goto error;
        }
    }
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    if (blog_p->tx.info.phyHdrType == BLOG_GENPHY)
    {
        l2_flow.result.wan_flow = 0 ; /* Don't care */

        pktrunner_build_gdx_result(blog_p, &l2_flow.result);
        __logDebug("ucast: gdx_tx: is_gdx_tx %d gdx_prio %d gendev_ctx_data %d\n",
        l2_flow.result.is_gdx_tx, l2_flow.result.gdx_prio, l2_flow.result.gdx_ctx_data);
    }
    else
#endif

#if !defined(CONFIG_ONU_TYPE_SFU)
    if(blog_p->tx.info.phyHdrType != BLOG_WLANPHY)
#endif
        l2_flow.result.queue_id = blog_bcmmark_get_q_prio(blog_p);

    /* Limit the applicability to GPON. */
    if ((blog_p->tx.info.phyHdrType == BLOG_GPONPHY) ||
      (blog_p->rx.info.phyHdrType == BLOG_GPONPHY))
    {
        l2_flow.result.drop_eligibility = get_runner_drop_eligibility(
          blog_bcmmark_get_drop_eligibility(blog_p));
    }

    if (TX_GRE(blog_p) ^ RX_GRE(blog_p)) /* The transmit should be different from recieve for perfrom termination */
    {
        if (TX_GRE(blog_p)) 
        {
            rc = add_gre_tunnel_commands(blog_p, &l2_flow.result);
            if (rc)
                goto error;
        }
        else
            add_rx_tunnel = 1;
    }
#if defined(CONFIG_RNR_L2TP_HW_ACCEL_4GEN)
    if (TX_L2TPV2(blog_p) ^ RX_L2TPV2(blog_p))
    {
        if (TX_L2TPV2(blog_p))
        {
            rc = add_l2tp_tunnel_commands(blog_p, &l2_flow.result);
            if (rc)
                goto error;
        }
        else
            add_rx_tunnel = 1;
    }
#endif
    if (RX_VXLAN(blog_p) ^ TX_VXLAN(blog_p))
    {
        if (TX_VXLAN(blog_p))
        {
            rc = add_vxlan_tunnel_commands(blog_p, &l2_flow.result);
            if (rc)
                goto error;
        }
        else
            add_rx_tunnel = 1;
    }

    if (add_rx_tunnel && blog_p->is_inner_flow)
    {
        rc = add_rx_tunnel_ip_commands(blog_p, &l2_flow.result);
        if (rc)
            goto error;
    }

    rc = runner_ucast_flow_common_result_prepare(blog_p, l2_flow.key.dir, &l2_flow.result, p_prepend);
    if (rc)
        goto error;

    rc = rdpa_l2_class_flow_add(l2_class, &index, &l2_flow);
    if (rc < 0)
    {
        __logInfo("Failed to activate flow");
        goto error;
    }

    __logDebug("L2 flow activated, index = %ld", index);

error:
    return index;
}

static int runner_activate_ucast(Blog_t *blog_p, uint32_t key_in, uint32_t *flow_index_p)
{
    BCM_HwAccelPrepend_t prepend = {.blog_p=blog_p, .size=0};
    bdmf_index index;
    PktRunnerFlowKey_t pktRunner_key = {};
    int pktRunner_flow_idx;
    uint32_t accel = PKTRUNNER_ACCEL_FLOW;
    int err = 0;

    BCM_ASSERT((blog_p!=BLOG_NULL));
    BCM_ASSERT((flow_index_p!=NULL));

    *flow_index_p = FHW_TUPLE_INVALID;

    BCM_LOGCODE(if(isLogDebug)
        { bcm_printk("\n::: runner_activate_ucast :::\n"); blog_dump(blog_p); });

    if (PKTRUNNER_STATE(accel).ucast_active >= PKTRUNNER_MAX_FLOWS)
    {
        __logInfo("Exceeding max allowed flows - abort");
        err = -ENOSPC;
        goto abort_activate;
    }

    if (!ip_class)
    {
        __logInfo("No ip_class obj");
        err = -EINVAL;
        goto abort_activate;
    }

    if (!((blog_p->rx.info.bmap.PLD_IPv6 && !T4in6DN(blog_p)) ||
		(blog_p->rx.info.bmap.PLD_IPv4) || (blog_p->rx.info.bmap.PLD_L2)))
    {
        __logInfo("Flow Type is not supported");
        err = -EINVAL;
        goto abort_activate;
    }

    if (CHK6in4(blog_p))
    {
        __logInfo("6in4 Tunnel not supported");
        err = -EINVAL;
        goto abort_activate;
    }

    if (!is_ip_proto_acceleration_supported(blog_p))
    {
        __logInfo("Flow Type proto<%d> is not supported", blog_p->key.protocol);
        err = -EINVAL;
        goto abort_activate;
    }

    if (pktrunner_prepend_data(&prepend))
    {
        __logError("prepend failed. prepend size %d", prepend.size);
        err = -EINVAL;
        goto abort_activate;
    }

    pktRunner_flow_idx = idx_pool_get_index(&PKTRUNNER_DATA(accel).idx_pool);
    if (pktRunner_flow_idx < 0)
    {
        PKTRUNNER_STATE(accel).no_free_idx++;
        __logInfo("No free pkt runner indexes for accel %u", accel);
        err = -ENOSPC;
        goto abort_activate;
    }
    /* call provision function per flow type */
    if (blog_p->is_tunnel)
    {
        pktRunner_key.word = __pktRunnerBuildKey(accel, PKTRNR_FLOW_TYPE_OUTER, pktRunner_flow_idx);
        index = 0;
        PKTRUNNER_RDPA_KEY(accel, pktRunner_flow_idx) = index;
    }
    else if (blog_p->rx.info.bmap.PLD_L2 && l2_class)
    {
        index = runner_activate_l2_flow(blog_p, &prepend);
        pktRunner_key.word = __pktRunnerBuildKey(accel, PKTRNR_FLOW_TYPE_L2, pktRunner_flow_idx);
        PKTRUNNER_RDPA_KEY(accel, pktRunner_flow_idx) = index;
    }
    else
    {
        index = runner_activate_l3_flow(blog_p, &prepend);
        pktRunner_key.word = __pktRunnerBuildKey(accel, PKTRNR_FLOW_TYPE_L3, pktRunner_flow_idx);
        PKTRUNNER_RDPA_KEY(accel, pktRunner_flow_idx) = index;
    }

    /* check provision status */
    if (index < 0)
    {
        idx_pool_return_index(&PKTRUNNER_DATA(accel).idx_pool, pktRunner_flow_idx);
        PKTRUNNER_RDPA_KEY(accel, pktRunner_flow_idx) = FHW_TUPLE_INVALID;
        PKTRUNNER_STATE(accel).hash_coll_fail++;
        err = -EINVAL;
        goto abort_activate;
    }

    PKTRUNNER_STATS(accel, pktRunner_flow_idx) = RDPA_STAT_NULL;

    PKTRUNNER_STATE(accel).activates++;
    PKTRUNNER_STATE(accel).active++;
    PKTRUNNER_STATE(accel).ucast_active++;
    if (blog_p->is_tunnel)
        __pktRunnerFlowTypeSet(&PKTRUNNER_DATA(accel), pktRunner_flow_idx, PKTRNR_FLOW_TYPE_OUTER);
    else if (blog_p->rx.info.bmap.PLD_L2)
        __pktRunnerFlowTypeSet(&PKTRUNNER_DATA(accel), pktRunner_flow_idx, PKTRNR_FLOW_TYPE_L2);
    else
        __pktRunnerFlowTypeSet(&PKTRUNNER_DATA(accel), pktRunner_flow_idx, PKTRNR_FLOW_TYPE_L3);

    __logDebug("::: runner_activate_ucast flowId<%03u> cumm_activates<%u>, pktRunner_key.word<%x> pktRunner_flow_idx<%x> :::\n\n",
        (int)index, PKTRUNNER_STATE(accel).activates, pktRunner_key.word, pktRunner_flow_idx);

    *flow_index_p = pktRunner_key.word;
    return 0;

abort_activate:
    PKTRUNNER_STATE(accel).failures++;
    __logInfo("cumm_failures<%u>", PKTRUNNER_STATE(accel).failures);
    return err;
}

static int runner_update_flow_ucast_dpi(BlogUpdate_t update, Blog_t *blog_p, rdpa_ip_flow_result_t *result)
{
    int rc = 0;

    /* update flow settings */
    if (update == BLOG_UPDATE_DPI_QUEUE)
    {
        rc = add_sq_commands(result, blog_p);
    }

    return rc;
}

static int runner_update_l2l3_common_ucast(BlogUpdate_t update, uint32_t client_idx, rdpa_ip_flow_result_t *result, Blog_t *blog_p)
{
    int32_t rc = 0;

    switch(update)
    {
        case BLOG_UPDATE_DPI_QUEUE:
            rc = runner_update_flow_ucast_dpi(update, blog_p, result);
            break;

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING) 
        case BLOG_UPDATE_BITMAP_FWD_AND_TRAP:
        case BLOG_UPDATE_BITMAP:
        case BLOG_UPDATE_FWD_AND_TRAP:
            if (client_idx != 0 || !result->is_flood)
            {
                 __logError("L2/L3 flooding flow update failed, it is not a master flow, BLOG update: <%d>", update);
                 return -1;
            }

            if (update == BLOG_UPDATE_BITMAP_FWD_AND_TRAP || update == BLOG_UPDATE_BITMAP)
            {
                rc = blog_copy_group_client_bitmap(blog_p->group_type, blog_p->group_bitmap_idx, result->clients_vector, 1);
                if (rc)
                {
                    __logError("Failed to update l2/l3 flow client_vector,Blog update: <%d>, err: <%d>", update, rc);
                    return -1;
                }
            }

            if (update == BLOG_UPDATE_BITMAP_FWD_AND_TRAP || update == BLOG_UPDATE_FWD_AND_TRAP)
            {
                result->fwd_and_trap = blog_p->fwd_and_trap;
            }
            result->is_group_master = 1;
            break;
#endif
#if defined(SCORE_SUPPORT)
        case BLOG_UPDATE_SCOREINFO:
            result->score_stream_incarn = blog_p->score_info.score_key.incarn;
            result->score_stream_dir = blog_p->score_info.score_key.dir;
            result->score_stream_id = blog_p->score_info.score_key.idx;
            result->score_dcp_bitmask = blog_p->score_info.score_dcp_bitmask;

            check_score_ctx_size(result, result->l2_header_offset + result->l2_header_size, RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE);
#endif
            break;

         default:
             __logError("Invalid BLOG Update: <%d>", update);
            return -1;
    }

    return rc;
}

static int runner_update_flow_l3_ucast(BlogUpdate_t update, uint32_t rdpa_flow_key, Blog_t *blog_p)
{
    int rc;

    memset(&ip_flow, 0, sizeof(rdpa_ip_flow_info_t));
    rc = rdpa_ip_class_flow_get(ip_class, rdpa_flow_key, &ip_flow);
    if (rc)
    {
        __logInfo("Failed to get L3 flow");
        return -1;
    }
    rc = runner_update_l2l3_common_ucast(update, ip_flow.key.client_idx, &ip_flow.result, blog_p);

    rc = rc ? rc : rdpa_ip_class_flow_set(ip_class, rdpa_flow_key, &ip_flow);
    if (rc)
    {
        __logInfo("Failed to update ucast settings for L3 flow, rc = %d", rc);
        return -1;
    }
    return 0;
}

static int runner_update_flow_l2_ucast(BlogUpdate_t update, uint32_t rdpa_flow_key, Blog_t *blog_p)
{
    int rc;

    memset(&l2_flow, 0, sizeof(rdpa_l2_flow_info_t));
    rc = rdpa_l2_class_flow_get(l2_class, rdpa_flow_key, &l2_flow);
    if (rc)
    {
        __logInfo("Failed to get L2 flow");
        return -1;
    }

    rc = runner_update_l2l3_common_ucast(update, l2_flow.key.client_idx, &l2_flow.result, blog_p);

    rc = rc ? rc : rdpa_l2_class_flow_set(l2_class, rdpa_flow_key, &l2_flow);
    if (rc)
    {
        __logInfo("Failed to update ucast settings for L2 flow, rc = %d", rc);
        return -1;
    }
    return 0;
}

static void mcast_flow_master_ctx_set_fwd_and_trap(Blog_t *blog_p, rdpa_ip_flow_result_t *result)
{
    if (blog_p->fwd_and_trap)
    {
        result->fwd_and_trap = 1;
    }
    else
    {
        result->fwd_and_trap = 0;
    }
    result->is_group_master = 1;
}

static int runner_update_flow_mcast(BlogUpdate_t update, uint32_t rdpa_flow_key, Blog_t *blog_p)
{
    int rc = -1;
    rdpa_fc_mcast_flow_t flow = {};

    __logDebug("rdpa_flow_key<%03u> update<%d>  blog_p<%px> fwd_and_trap<%d>\n",
        rdpa_flow_key, update, blog_p, blog_p->fwd_and_trap);

    rc = rdpa_iptv_flow_get(iptv, rdpa_flow_key, &flow);
    if (rc || !flow.result.is_group_master) /* Paranoya check */
    {
        __logError("Failed to find mcast master flow, rdpa_flow_key<%d>, rc<%d>, is_master<%d>\n",
            rdpa_flow_key, rc, flow.result.is_group_master);
        return -1;
    }

    switch(update)
    {
        case BLOG_UPDATE_BITMAP:
            __logDebug("BLOG_UPDATE_BITMAP\n");
            mcast_flow_master_ctx_set_clients_vector(blog_p, &flow.result);
            break;
        case BLOG_UPDATE_FWD_AND_TRAP:
            __logDebug("BLOG_UPDATE_FWD_AND_TRAP<%d>\n", blog_p->fwd_and_trap);
            mcast_flow_master_ctx_set_fwd_and_trap(blog_p, &flow.result);
            break;
        case BLOG_UPDATE_BITMAP_FWD_AND_TRAP:
            __logDebug("BLOG_UPDATE_BITMAP and BLOG_UPDATE_FWD_AND_TRAP<%d>\n", blog_p->fwd_and_trap);
            mcast_flow_master_ctx_set_fwd_and_trap(blog_p, &flow.result);
            mcast_flow_master_ctx_set_clients_vector(blog_p, &flow.result);
            break;
        default:
            __logError("Invalid BLOG Update: <%d>", update);
            return -1;
    }

    rc = rdpa_iptv_flow_set(iptv, rdpa_flow_key, &flow);
    if (rc)
    {
        __logError("Failed to update mcast flow, rdpa_flow_key<%03u>, "
            "update<%d> blog_p<%px> fwd_and_trap<%d>, rc<%d>\n",
            rdpa_flow_key, update, blog_p, blog_p->fwd_and_trap, rc);
    }

    return rc;
}

uint32_t runner_update_flow(BlogUpdate_t update, uint32_t pktRunner_key, Blog_t *blog_p)
{
    int rc = 0;
    bdmf_index index = __pktRunnerFlowIdx(pktRunner_key);
    uint32_t accel = __pktRunnerAccelIdx(pktRunner_key);
    uint32_t flow_type = __pktRunnerFlowType(pktRunner_key);
    uint32_t rdpa_flow_key = PKTRUNNER_RDPA_KEY(accel, index);

    switch (flow_type)
    {
        case PKTRNR_FLOW_TYPE_OUTER:
            rc = 0;
            break;
        case PKTRNR_FLOW_TYPE_L3:
            rc = runner_update_flow_l3_ucast(update, rdpa_flow_key, blog_p);
            break;
        case PKTRNR_FLOW_TYPE_L2:
            rc = runner_update_flow_l2_ucast(update, rdpa_flow_key, blog_p);
            break;
        case PKTRNR_FLOW_TYPE_MC:
            rc = runner_update_flow_mcast(update, rdpa_flow_key, blog_p);
            break;
        default:
            rc =-1;
            break;
    }

    return rc;
}

static int mcast_flow_master_ctx_prepare(Blog_t *blog_p, rdpa_ip_flow_result_t *result)
{
    int rc;
    bdmf_object_handle policer_obj = NULL;

    /* Update fwd_and_trap */
    mcast_flow_master_ctx_set_fwd_and_trap(blog_p, result);

    /* Update service queue setting */
    rc = add_sq_commands(result, blog_p);
    if (rc)
    {
        __logInfo("Failed to add SQ commands");
        goto exit;
    }

    /* Assign policer */
    blog_parse_policer_get(blog_p, &policer_obj);
    result->policer_obj = policer_obj;
    if (policer_obj)
        bdmf_put(policer_obj);

    result->max_pkt_len = blog_p->rx_max_pktlen + 4;

    /* Update clients vector */
    mcast_flow_master_ctx_set_clients_vector(blog_p, result);
    /* not calculated in the impl1 */

    result->is_routed = is_blog_routed(blog_p);

exit:
    if (rc)
        return -1;
    return 0;
}

static int mcast_flow_update_master_ctx_from_client_ctx(Blog_t *blog_p, rdpa_fc_mcast_flow_key_t *key,
    rdpa_ip_flow_result_t *result)
{
    rdpa_fc_mcast_flow_t master_flow;
    bdmf_index flow_idx;
    int rc;

    memcpy(&master_flow.key, key, sizeof(rdpa_fc_mcast_flow_key_t));
    master_flow.key.entry_idx = 0;

    rc = rdpa_iptv_flow_find(iptv, &flow_idx, &master_flow);
    if (rc) /* Paranoya check - master must exist */
    {
        __logError("Cound not find a master flow for client, rc<%d>", rc);
        return rc;
    }
    /* Re-read to update the context */
    rc = rdpa_iptv_flow_get(iptv, flow_idx, &master_flow);
    if (rc) /* Paranoya check - read should not fail */
    {
        __logError("Cound not read a master flow, idx<%ld>, rc<%d>", flow_idx, rc);
        return rc;
    }

    if (result->policer_obj)
    {
        __logInfo("New policer configuration received, overwriting for master\n");
        master_flow.result.policer_obj = result->policer_obj;
    }
    if (result->action_vec & rdpa_fc_action_service_q)
    {
        __logInfo("New Service queue configuration received, overwriting for master\n");
        master_flow.result.action_vec |= rdpa_fc_action_service_q;
        master_flow.result.service_q_id = result->service_q_id;
    }
    rc = rdpa_iptv_flow_set(iptv, flow_idx, &master_flow);
    return 0;
}

static int mcast_flow_client_ctx_prepare(Blog_t *blog_p, rdpa_fc_mcast_flow_key_t *key, rdpa_ip_flow_result_t *result, BCM_HwAccelPrepend_t *p_prepend)
{
    int rc;

    memset(result, 0, sizeof(rdpa_ip_flow_result_t));

    rc = add_fwd_commands(result, blog_p, rdpa_dir_ds);
    if (rc)
        return rc;

    rc = runner_ucast_flow_common_result_prepare(blog_p, rdpa_dir_ds, result, p_prepend);
    if (rc)
        return -1;

    if (result->action_vec & rdpa_fc_action_service_q)
    {
        /* Once the new configuration for a service queue is set for the client flow, it's taken
         * globally for all flows under the same master, meaning overwrite the master flow configuration. The
         * cleanup of the service queue from the master is the responsibility of the upper layer. */
        rc = mcast_flow_update_master_ctx_from_client_ctx(blog_p, key, result);
        if (rc)
            return -1;
    }

    return 0;
}

static uint32_t runner_activate_mcast_flow_multi(Blog_t *blog_p, BCM_HwAccelPrepend_t *p_prepend)
{
    int rc;
    rdpa_fc_mcast_flow_t flow = {};
    bdmf_index flow_idx;

    rc = pktrunner_build_mcast_lkp_key(blog_p, &flow.key);
    if (rc)
    {
        __logError("Failed to build mcast lookup key, rc<%d>", rc);
        return FHW_TUPLE_INVALID;
    }

    /* Prepare context */
    if (blog_p->client_id == BLOG_MCAST_MASTER_CLIENT_ID)
    {
        /* Master context */
        rc = mcast_flow_master_ctx_prepare(blog_p, &flow.result);
        __logDebug("mcast_flow_master_ctx_prepare, rc<%d>\n", rc);
    }
    else
    {
        /* Client context */
        rc = mcast_flow_client_ctx_prepare(blog_p, &flow.key, &flow.result, p_prepend);
        __logDebug("mcast_flow_client_ctx_prepare, rc<%d>\n", rc);
    }
    if (rc < 0)
        return FHW_TUPLE_INVALID;

    rc = rdpa_iptv_flow_add(iptv, &flow_idx, &flow);
    if (rc)
    {
        __logInfo("Failed to add multicast %s flow (id<%d>), rc<%d>\n",
            blog_p->client_id == BLOG_MCAST_MASTER_CLIENT_ID ? "master" : "client", blog_p->client_id, rc);
        return FHW_TUPLE_INVALID;
    }
    return (uint32_t)flow_idx;
}

static int runner_activate_mcast(Blog_t *blog_p, uint32_t key_in, uint32_t *flow_index_p)
{
    BCM_HwAccelPrepend_t prepend = {.blog_p = blog_p, .size = 0};
    int pktRunner_flow_idx;
    uint32_t rdpa_flow_idx;
    uint32_t accel = PKTRUNNER_ACCEL_FLOW;
    uint32_t pktrunner_key;
    int err = 0;

    BCM_ASSERT((blog_p!=BLOG_NULL));
    BCM_ASSERT((flow_index_p!=NULL));

    *flow_index_p = FHW_TUPLE_INVALID;
    if (pktrunner_prepend_data(&prepend))
    {
        __logError("prepend failed. prepend size %d", prepend.size);
        return -EINVAL;
    }

    BCM_LOGCODE(if(isLogDebug)
        { bcm_printk("\n::: runner_activate_mcast :::\n"); blog_dump(blog_p); });

    pktRunner_flow_idx = idx_pool_get_index(&PKTRUNNER_DATA(accel).idx_pool);
    if (pktRunner_flow_idx < 0 )
    {
        PKTRUNNER_STATE(accel).no_free_idx++;
        __logError("Mcast activate; No free indexes\n");
        return -ENOSPC;
    }

    if (PKTRUNNER_STATE(accel).mcast_active >= max_num_of_mcast_flows)
    {
        __logInfo("Exceeding max allowed flows - abort");
        err = -ENOSPC;
        goto error;
    }

    rdpa_flow_idx = runner_activate_mcast_flow_multi(blog_p, &prepend);
    if (rdpa_flow_idx == FHW_TUPLE_INVALID)
    {
        PKTRUNNER_STATE(accel).hash_coll_fail++;
        PKTRUNNER_STATE(accel).failures++;
        __logInfo("cumm_failures<%u>", PKTRUNNER_STATE(accel).failures);
        err = -EINVAL;
        goto error;
    }

    pktrunner_key = __pktRunnerBuildKey(accel, PKTRNR_FLOW_TYPE_MC, pktRunner_flow_idx);
    PKTRUNNER_RDPA_KEY(accel, pktRunner_flow_idx) = rdpa_flow_idx;
    PKTRUNNER_STATS(accel, pktRunner_flow_idx) = RDPA_STAT_NULL;
    PKTRUNNER_STATE(accel).activates++;
    PKTRUNNER_STATE(accel).active++;
    PKTRUNNER_STATE(accel).mcast_active++;
    __pktRunnerFlowTypeSet(&PKTRUNNER_DATA(accel), pktRunner_flow_idx, PKTRNR_FLOW_TYPE_MC);
    __logDebug("::: runner_activate_mcast pktrunner_flow_idx<%u> pktrunner_key<%u> flowId<%03u> "
        "cumm_activates<%u> :::\n\n",
        pktRunner_flow_idx, pktrunner_key, PKTRUNNER_RDPA_KEY(accel, pktRunner_flow_idx),
        PKTRUNNER_STATE(accel).activates);
    *flow_index_p = pktrunner_key;
    return 0;

error:
    idx_pool_return_index(&PKTRUNNER_DATA(accel).idx_pool, pktRunner_flow_idx);
    return err;

}

static int runner_activate_flow(Blog_t *blog_p, uint32_t key_in, uint32_t *flow_index_p)
{
    return blog_p->rx.multicast ? runner_activate_mcast(blog_p, key_in, flow_index_p) : runner_activate_ucast(blog_p, key_in, flow_index_p);
}

void build_gre_tunnel_header(Blog_t *blog_p, rdpa_tunnel_cfg_t *my_rdpa_tunnel)
{
    uint8_t     *data_p = my_rdpa_tunnel->tunnel_header;
    BlogTuple_t *deltx_p = &blog_p->deltx_tuple;
    BlogTupleV6_t  *deltxV6_p = &blog_p->del_tupleV6;
    BlogGre_t   *gre_p = &blog_p->gretx;
    uint16_t    proto;
    uint16_t    icsum16, ip_hdr_len;
    uint16_t    l3_total_length, csum;

    my_rdpa_tunnel->tos_inherit = FALSE;
    my_rdpa_tunnel->pbit_remark = FALSE;

    if (blog_p->tx.info.bmap.GRE_ETH)
        proto = BLOG_ETH_P_ETH_BRIDGING;
    else
    {
        if(blog_p->tx.info.bmap.PLD_IPv4)
            proto = BLOG_ETH_P_IPV4;
        else
            proto = BLOG_ETH_P_IPV6;   
    }

    /* Copy tunnel L2 */
    memcpy(data_p, blog_p->tx.l2hdr, blog_p->tx.length);
    data_p += blog_p->tx.length;
    my_rdpa_tunnel->layer3_offset = my_rdpa_tunnel->tunnel_header_length = blog_p->tx.length;
    my_rdpa_tunnel->tos_inherit = FALSE;

    if (blog_p->tx.info.bmap.DEL_IPv4)
    {
        ip_hdr_len = BLOG_IPV4_HDR_LEN;
        l3_total_length = ip_hdr_len + gre_p->hlen;
        /* compute incremental checksum for:
            total length = ip_len + gre_len (old value (from FC) = 0 )
            ipid = 0
        */
        icsum16 = _compute_icsum16( 0, 0, htons(l3_total_length) );
        csum = _apply_icsum( deltx_p->check, (__force uint32_t)icsum16 );

        /* Insert IPV4 Hdr */
        if(blog_p->tos_mode_us == BLOG_TOS_INHERIT)
        {
            *((uint16_t *)data_p + 0) = htons(0x4500);
            my_rdpa_tunnel->tos_inherit = TRUE; 
            if (blog_p->vtag_tx_num)
            {
                my_rdpa_tunnel->pbit_remark = TRUE;
            }
            icsum16 = _compute_icsum16( 0, htons(deltx_p->tos), 0);
            csum = _apply_icsum( csum, (__force uint32_t)icsum16 );
        }
        else
        {
            *((uint16_t *)data_p + 0) = htons(0x4500 | deltx_p->tos);
        }
        *((uint16_t *)data_p + 1) = htons(l3_total_length);
        *((uint16_t *)data_p + 2) = 0;
        *((uint16_t *)data_p + 3) = (gre_p->fragflag ? htons(BLOG_IP_FLAG_DF) : 0);
        *((uint16_t *)data_p + 4) = htons((deltx_p->ttl << 8) | (BLOG_IPPROTO_GRE & 0xFF));
        *((uint16_t *)data_p + 5) = csum;
        memcpy((uint8_t*)&((BlogIpv4Hdr_t *)data_p)->sAddr, (uint8_t*)&deltx_p->saddr, sizeof(deltx_p->saddr));
        memcpy((uint8_t*)&((BlogIpv4Hdr_t *)data_p)->dAddr, (uint8_t*)&deltx_p->daddr, sizeof(deltx_p->daddr));

        my_rdpa_tunnel->local_ip.family = bdmf_ip_family_ipv4;
        my_rdpa_tunnel->local_ip.addr.ipv4 = htonl(deltx_p->saddr);
    }
    else
    {
        ip_hdr_len = BLOG_IPV6_HDR_LEN;

        /* Insert IPV6 Hdr */

        /* IP ver + TOS */
        if(blog_p->tos_mode_us == BLOG_TOS_INHERIT)
        {
            *((uint16_t *)data_p + 0) = htons(0x6000);
            my_rdpa_tunnel->tos_inherit = TRUE;
            if (blog_p->vtag_tx_num)
            {
                my_rdpa_tunnel->pbit_remark = TRUE;
            }
        }
        else
        {
            *((uint16_t *)data_p + 0) = htons(0x6000 | (deltxV6_p->rx_tos<<4));
        }
        /* Flow label */
        *((uint16_t *)data_p + 1) = htons(0x0000);
        *((uint16_t *)data_p + 2) = htons(gre_p->hlen);
        *((uint16_t *)data_p + 3) = htons(((BLOG_IPPROTO_GRE & 0xFF) << 8) | (deltxV6_p->rx_hop_limit));
        memcpy((uint8_t*)&((BlogIpv6Hdr_t *)data_p)->sAddr, (uint8_t*)&deltxV6_p->saddr, sizeof(deltxV6_p->saddr));
        memcpy((uint8_t*)&((BlogIpv6Hdr_t *)data_p)->dAddr, (uint8_t*)&deltxV6_p->daddr, sizeof(deltxV6_p->daddr));

        my_rdpa_tunnel->local_ip.family = bdmf_ip_family_ipv6;
        memcpy(&my_rdpa_tunnel->local_ip.addr, deltxV6_p->saddr.p8, sizeof(deltxV6_p->saddr));
    }
    data_p += ip_hdr_len;

    my_rdpa_tunnel->gre_proto_offset =  my_rdpa_tunnel->layer3_offset + ip_hdr_len + sizeof(gre_p->gre_flags.u16);

    *((uint16_t *)data_p + 0) = htons(gre_p->gre_flags.u16);
    *((uint16_t *)data_p + 1) = htons(proto);
    if(gre_p->gre_flags.keyIe)
    {
        *((uint32_t *)data_p + 1) = htonl(gre_p->key);
    }

    my_rdpa_tunnel->tunnel_header_length += ip_hdr_len + gre_p->hlen;

    if (my_rdpa_tunnel->tunnel_header_length > RDPA_MAX_TUNNEL_HEADER_LEN)
        __logError("tunnel header length(%d) > RDPA_MAX_TUNNEL_HEADER_LEN(%d)", my_rdpa_tunnel->tunnel_header_length, RDPA_MAX_TUNNEL_HEADER_LEN);

    my_rdpa_tunnel->tunnel_type = (proto == BLOG_ETH_P_ETH_BRIDGING ? rdpa_tunnel_l2gre : rdpa_tunnel_l3gre);
}

void build_dslite_tunnel_header(Blog_t *blog_p, rdpa_tunnel_cfg_t *my_rdpa_tunnel)
{
    uint8_t     *data_p = my_rdpa_tunnel->tunnel_header;
    uint16_t    ip_hdr_len;

    my_rdpa_tunnel->tos_inherit = FALSE;
    my_rdpa_tunnel->pbit_remark = FALSE;

    /* Copy tunnel L2 */
    my_rdpa_tunnel->layer3_offset = 0;

    ip_hdr_len = BLOG_IPV6_HDR_LEN;

    /* Insert IPV6 Hdr */

    /* IP ver + TOS */
    if(blog_p->tos_mode_us == BLOG_TOS_INHERIT)
    {
        *((uint16_t *)data_p + 0) = htons(0x6000);
        my_rdpa_tunnel->tos_inherit = TRUE; 
        if (blog_p->vtag_tx_num)
        {
            my_rdpa_tunnel->pbit_remark = TRUE;
        }
    }
    else
    {
        *((uint16_t *)data_p + 0) = htons(0x6000 | (blog_p->tupleV6.rx_tos<<4));
    }
    /* Flow label */
    *((uint16_t *)data_p + 1) = htons(0x0000);
    /* payload length */
    *((uint16_t *)data_p + 2) = 0;
    *((uint16_t *)data_p + 3) = htons(((BLOG_IPPROTO_IPIP & 0xFF) << 8) | (blog_p->tupleV6.rx_hop_limit));
    memcpy((uint8_t*)&((BlogIpv6Hdr_t *)data_p)->sAddr, (uint8_t*)&blog_p->tupleV6.saddr,
        sizeof(blog_p->tupleV6.saddr));
    memcpy((uint8_t*)&((BlogIpv6Hdr_t *)data_p)->dAddr, (uint8_t*)&blog_p->tupleV6.daddr, 
        sizeof(blog_p->tupleV6.daddr));

    my_rdpa_tunnel->local_ip.family = bdmf_ip_family_ipv6;
    memcpy(&my_rdpa_tunnel->local_ip.addr, blog_p->tupleV6.saddr.p8, sizeof(blog_p->tupleV6.saddr));

    data_p += ip_hdr_len;

    my_rdpa_tunnel->tunnel_header_length = ip_hdr_len;

    if (my_rdpa_tunnel->tunnel_header_length > RDPA_MAX_TUNNEL_HEADER_LEN)
        __logError("tunnel header length(%d) > RDPA_MAX_TUNNEL_HEADER_LEN(%d)", my_rdpa_tunnel->tunnel_header_length, RDPA_MAX_TUNNEL_HEADER_LEN);

    my_rdpa_tunnel->tunnel_type = rdpa_tunnel_dslite;
}

/* Binds the Runner Protocol Layer handler functions to Flow Cache hooks. */
static int __init pktrunner_enable(void)
{
    int ret = 0;

    memset(&pktRunner_data_g, 0, sizeof(pktRunner_data_g));
    /* Initialize Flows accelerator (ucast and mcast) */
    ret = _pktRunnerAccelInit(PKTRUNNER_ACCEL_FLOW, PKTRUNNER_MAX_FLOWS + max_num_of_mcast_flows, 0, 0, 1);

    pktrunner_bind(1);

    return ret;
}

/* Clears all active Flow Cache associations with Runner.
 * Unbind all flow cache to Runner hooks. */
static void __exit pktrunner_disable(void)
{
    pktrunner_bind(0);

#if defined(CONFIG_BCM_FHW)
    /* Clear system wide active FlowCache associations, and disable learning. */
    pktrunner_flow_remove_all();
#endif

    _pktRunnerAccelExit(PKTRUNNER_ACCEL_FLOW);
}

static __attribute__ ((unused)) int pktrunner_debug(int log_level)
{
    if(log_level >= 0 && log_level < BCM_LOG_LEVEL_MAX)
    {
        bcmLog_setLogLevel(BCM_LOG_ID_PKTRUNNER, log_level);
    }
    else
    {
        __logError("Invalid Log level %d (max %d)", log_level, BCM_LOG_LEVEL_MAX);
        return -1;
    }

    return 0;
}

static int l2_class_created_here;
static int ip_class_created_here;

static void cleanup_rdpa_objects(void)
{
    if (iptv)
    {
        bdmf_destroy(iptv);
    }
    if (ip_class)
    {
        if (ip_class_created_here)
            bdmf_destroy(ip_class);
        else
            bdmf_put(ip_class);
    }
    if (l2_class)
    {
        if (l2_class_created_here)
            bdmf_destroy(l2_class);
        else
            bdmf_put(l2_class);
    }
#if !defined(CONFIG_ONU_TYPE_SFU)
    pktrunner_wlan_destruct();
#endif

    bdmf_put(system_obj);
}

static int pktrunner_fc_accel_mode_set( uint32_t accel_mode )
{
    int rc = 0;
    rdpa_system_init_cfg_t init_cfg = {};

    rdpa_system_init_cfg_get(system_obj, &init_cfg);    

    if (accel_mode == BLOG_ACCEL_MODE_L23)
    {
        __logNotice("Fcache change acceleration mode to MODE_L2+L3");

        if (l2_class_created_here)
            return 0;

        rc = rdpa_l2_class_get(&l2_class);
        if (rc)
        {
            BDMF_MATTR_ALLOC(l2_class_attrs, rdpa_l2_class_drv());

            __logNotice("l2_class does not exists, Creating...");

            rdpa_l2_class_flow_idx_pool_ptr_set(l2_class_attrs, &rdpa_shared_flw_idx_pool_g);
            rc = bdmf_new_and_set(rdpa_l2_class_drv(), NULL, l2_class_attrs, &l2_class);

            BDMF_MATTR_FREE(l2_class_attrs);

            if (rc)
            {
                BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "rdpa l2_class object does not exist and can't be created.\n");
                goto go_out;
            }
            l2_class_created_here = 1;
        }
    }
    else
    {
        __logNotice("Fcache change acceleration mode to MODE_L3");

        if (l2_class)
        {
            __logNotice("Deleting l2_class object");
            if (l2_class_created_here)
                bdmf_destroy(l2_class);
            else
                bdmf_put(l2_class);

            l2_class = NULL;
            l2_class_created_here = 0;
        }
    }

go_out:
    return rc;
}

extern uint32_t mcast_key_exclude_fields;
int __init runnerProto_construct(void)
{
    int rc;
    BDMF_MATTR_ALLOC(iptv_attrs, rdpa_iptv_drv());
    BDMF_MATTR_ALLOC(ip_class_attrs, rdpa_ip_class_drv());
    rdpa_l4_filter_cfg_t l4_filter_cfg = {
        .action = rdpa_forward_action_forward,
    };
    rdpa_system_init_cfg_t init_cfg = {};

#if (BLOG_HDRSZ_MAX > 38)
#error Runner FW does not support L2 header bigger then 38
#endif

    rdpa_system_get(&system_obj);

    DLIST_INIT(&tunnel_entry_list);
    DLIST_INIT(&tunnel_ip_entry_list);

    bcmLog_setLogLevel(BCM_LOG_ID_PKTRUNNER, BCM_LOG_LEVEL_ERROR);

    rc = rdpa_system_init_cfg_get(system_obj, &init_cfg);
    if (!rc)
    {        
        /* Only create for L2+L3; Mcast needs separate pool */
        memset(&rdpa_shared_flw_idx_pool_g, 0, sizeof(rdpa_shared_flw_idx_pool_g));
        rc = rdpa_flow_idx_pool_init(&rdpa_shared_flw_idx_pool_g, PKTRUNNER_MAX_FLOWS, "L2L3-class");
        if (rc)
        {
            goto exit;
        }

        rc = rdpa_ip_class_get(&ip_class);
        if (rc)
        {
            bdmf_boolean pbit_key_mode = get_scratch_pad_pbit_key_mode();

            set_pbit_key_mode_enabled(pbit_key_mode);
            rdpa_ip_class_pbit_key_mode_set(ip_class_attrs, pbit_key_mode);
            rdpa_ip_class_flow_idx_pool_ptr_set(ip_class_attrs, &rdpa_shared_flw_idx_pool_g);
            rc = bdmf_new_and_set(rdpa_ip_class_drv(), NULL, ip_class_attrs, &ip_class);
            if (rc)
            {
                BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "rdpa ip_class object does not exist and can't be created.\n");
                goto error;
            }
            ip_class_created_here = 1;
        }

        rc = rdpa_ip_class_key_type_set(ip_class, RDPA_IP_CLASS_6TUPLE);
        if (rc)
        {
             BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "ip_class can't set key_type attribute\n");
        }
    }

    {
        rdpa_iptv_lookup_method method = iptv_lookup_method_group_ip_src_ip_vid;

        rdpa_system_init_cfg_get(system_obj, &init_cfg);

        rdpa_iptv_lookup_method_set(iptv_attrs, method);
        rc = bdmf_new_and_set(rdpa_iptv_drv(), NULL, iptv_attrs, &iptv);
        if (rc)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "rdpa iptv object does not exist and can't be created, rc = %d\n", rc);
            goto error;
        }
    }

    /* SW FC excludes DEI and PBIT from lookup, but blog allows that and in simulator mode we test it */
    mcast_key_exclude_fields = make_mcast_key_exclude_fields();
    max_num_of_mcast_flows = PKTRUNNER_MAX_FLOWS_MCAST;
    rdpa_iptv_mcast_key_exclude_fields_set(iptv, mcast_key_exclude_fields);

    l4_filter_cfg.protocol = IPPROTO_GRE;

    /* enable rdpa l4 esp filter */
    l4_filter_cfg.protocol = IPPROTO_ESP;
    rc = rdpa_ip_class_l4_filter_set(ip_class, rdpa_l4_filter_esp, &l4_filter_cfg);
    if (rc)
        BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "ip_class can't set l4_filter[esp] attribute\n");

    __logNotice("Reset and initialized pktrunner protocol Layer");

    runnerHost_construct();

    /* bind to acceleration mode function hook used by blog/flow_cache */
    blog_accel_mode_set_fn = (blog_accel_mode_set_t) pktrunner_fc_accel_mode_set;

    /* Set the Runner acceleration mode to be in sync with blog/flow cache */
    pktrunner_fc_accel_mode_set( blog_support_get_accel_mode() );

    pktrunner_enable();

#if !defined(CONFIG_ONU_TYPE_SFU)
    pktrunner_wlan_construct();
#endif
    rc = 0;
    goto exit;

error:

    cleanup_rdpa_objects();
    rdpa_flow_idx_pool_exit(&rdpa_shared_flw_idx_pool_g);
exit:

    BDMF_MATTR_FREE(ip_class_attrs);
    BDMF_MATTR_FREE(iptv_attrs);
    return rc;
}

void __exit runnerProto_destruct(void)
{
    int rc = 0;
    rdpa_system_init_cfg_t init_cfg = {};

    rc = rdpa_system_init_cfg_get(system_obj, &init_cfg); /* get init_cfg before release system object */

    pktrunner_disable();
    cleanup_rdpa_objects();

    if (!rc)
        rdpa_flow_idx_pool_exit(&rdpa_shared_flw_idx_pool_g);

    runnerHost_destruct();
}

int fhwPktRunnerActivate(Blog_t *blog_p, uint32_t *flow_index_p, uint32_t key_in)
{
    return runner_activate_flow(blog_p, key_in, flow_index_p);
}

int fhwPktRunnerDeactivate(uint32_t pktrunner_key, uint32_t *pktsCnt_p,
                           uint64_t *octetsCnt_p, struct blog_t *blog_p)
{
    return runner_deactivate_flow(pktrunner_key, pktsCnt_p, octetsCnt_p, blog_p);
}

int get_dpiqos_flow_results(void *_dpi)
{
#if defined(__KERNEL__)
    /* DPI/SQ is currently not supported for impl1 */
    BCM_DPI_t *dpi = _dpi;

     dpi->is_service_queue = 0;
#endif

    return 0;
}

