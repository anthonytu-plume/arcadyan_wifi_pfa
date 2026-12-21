/*
<:copyright-BRCM:2013:proprietary:standard

   Copyright (c) 2013 Broadcom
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
*
* File Name  : ptkrunner_proto.c
*
* Description: This implementation supports the dynamically learnt Flows in
*              xDSL platforms.
*
*******************************************************************************
*/

#include "pktrunner_arch.h"
#include "pktrunner_proto.h"
#include "pktrunner_ucast.h"
#include "pktrunner_mcast.h"
#include "pktrunner_l2_ucast.h"

#include "cmdlist_api.h"
#include "bcm_util_func.h"

#include "pktrunner_common.h"
#include "pktrunner_host_common.h"

#include <rdpa_mw_blog_parse.h>

/*******************************************************************************
 *
 * Global Variables and Definitions
 *
 *******************************************************************************/
extern pktRunner_data_t  pktRunner_data_g[PKTRNR_MAX_FHW_ACCEL];    /* Protocol layer global context */

static rdpa_flow_idx_pool_t rdpa_shared_flw_idx_pool_g;  /* shared flow index pool as such has no relation
                                                          * with pktRunner but needed so can be shared across objects */
static flow_display_info_t *rdpa_shared_flow_disp_pool_p;/* shared flow display pool as such has no relation
                                                          * with pktRunner but needed so can be shared across objects */


void __pktRunnerIncErr(uint32_t accel, uint32_t flowType)
{
    if (flowType == PKTRNR_FLOW_TYPE_L3) PKTRUNNER_STATE(accel).l3_errors++;
    else if (flowType == PKTRNR_FLOW_TYPE_L2) PKTRUNNER_STATE(accel).l2_errors++;
    else if (flowType == PKTRNR_FLOW_TYPE_MC) PKTRUNNER_STATE(accel).mc_errors++;
}

#if defined CC_PKTRUNNER_PROCFS
uint32_t pktRunnerGetState(struct seq_file *sf, uint32_t accel)
{
    uint32_t bytes = 0;
    uint32_t max_flows;

    max_flows = PKTRUNNER_STATE(accel).max_flows;
    if (!max_flows)
    {
        max_flows = PKTRUNNER_DATA(accel).max_flow_idxs;
    }
    seq_printf(sf, "PKT_RUNNER[%u]:\n", accel);
    seq_printf(sf, "status         : %u\n",PKTRUNNER_STATE(accel).status);
    seq_printf(sf, "activates      : %u\n",PKTRUNNER_STATE(accel).activates);
    seq_printf(sf, "deactivates    : %u\n",PKTRUNNER_STATE(accel).deactivates);
    seq_printf(sf, "failures       : %u\n",PKTRUNNER_STATE(accel).failures);
    seq_printf(sf, "l3_errors      : %u\n",PKTRUNNER_STATE(accel).l3_errors);
    seq_printf(sf, "l2_errors      : %u\n",PKTRUNNER_STATE(accel).l2_errors);
    seq_printf(sf, "mc_errors      : %u\n",PKTRUNNER_STATE(accel).mc_errors);
    seq_printf(sf, "hash_collision : %u\n",PKTRUNNER_STATE(accel).hash_coll_fail);
    seq_printf(sf, "no_free_idx    : %u\n",PKTRUNNER_STATE(accel).no_free_idx);
    seq_printf(sf, "flushes        : %u\n",PKTRUNNER_STATE(accel).flushes);
    seq_printf(sf, "active         : %u\n",PKTRUNNER_STATE(accel).active);
    seq_printf(sf, "ucast_active   : %u\n",PKTRUNNER_STATE(accel).ucast_active);
    seq_printf(sf, "mcast_active   : %u\n",PKTRUNNER_STATE(accel).mcast_active);
    seq_printf(sf, "max_flows      : %u\n",max_flows);
    seq_printf(sf, "SQ disabled    : %u\n",PKTRUNNER_STATE(accel).sq_disabled);
    seq_printf(sf, "Flow_idx_in_use: %u\n",idx_pool_num_in_use(&PKTRUNNER_DATA(accel).idx_pool));
    seq_printf(sf, "----------------------------\n");
    seq_printf(sf, "HOST_IP_ADDR_TABLE Stats:\n");
    seq_printf(sf, "ipv4_add_fail  : %u\n",PKTRUNNER_STATE(accel).ipv4_add_fail);
    seq_printf(sf, "ipv6_add_fail  : %u\n",PKTRUNNER_STATE(accel).ipv6_add_fail);
    seq_printf(sf, "ipv4_del_fail  : %u\n",PKTRUNNER_STATE(accel).ipv4_del_fail);
    seq_printf(sf, "ipv6_del_fail  : %u\n",PKTRUNNER_STATE(accel).ipv6_del_fail);
    seq_printf(sf, "----------------------------\n");
    bytes += cmdlist_print_stats(sf);
    return bytes;
}

#endif /* CC_PKTRUNNER_PROCFS */
/*******************************************************************************
 *
 * Public API
 *
 *******************************************************************************/

static int __fhwPktRunnerActivate(Blog_t *blog_p, uint32_t key_in, uint32_t accel,
                           uint32_t *flow_index_p)
{
    BCM_HwAccelPrepend_t prepend = {.blog_p = blog_p, .size = 0};
    uint32_t rdpa_key = FHW_TUPLE_INVALID;
    int pktRunner_flow_idx;
    PktRunnerFlowKey_t pktRunner_Key = {.word = key_in};
    int ret_err = BDMF_ERR_OK;

    BCM_ASSERT(blog_p != BLOG_NULL);
    BCM_ASSERT(flow_index_p != NULL);

    *flow_index_p = FHW_TUPLE_INVALID;

    __debug("\n::: runner_activate :::");
    __dumpBlog(blog_p);

    if(PKTRUNNER_STATE(accel).max_flows && !blog_p->rx.multicast && PKTRUNNER_STATE(accel).ucast_active >= PKTRUNNER_STATE(accel).max_flows)
    {
        __logInfo("Exceeding max allowed flows - abort");
        ret_err = -ENOSPC;

        goto abort_activate;
    }

    pktrunner_prepend_data(&prepend);

    /* TODO: FIXME: CMDLIST_PREPEND_SIZE_MAX = 32 but BCM_HW_ACCEL_PREPEND_SIZE_MAX = 120 */
    if(prepend.size > CMDLIST_PREPEND_SIZE_MAX)
    {
        __logError("Invalid prepend data size, aborting flow creation: size %d", prepend.size);
        ret_err = -EINVAL;

        goto abort_activate;
    }

    __debug("is_FPE = %u, is_tunnel = %u, is_inner_hdr_l3 = %u, innerr_tunnel_flowid = %u, "
            "inner_tunnel_mask = 0x%08x, offset = %u\n",
                blog_p->fpe_enabled,
                blog_p->is_tunnel,
                blog_p->tunnel.outer.flags.is_inner_hdr_l3,
                blog_p->tunnel.outer.flowid,
                ntohl(blog_p->tunnel.outer.key_mask),
                blog_p->tunnel.outer.key_offset);
    __debug("is_inner_flow= %u, tunnel_flowid = %u, tunnel_key/mask = "
            "0x%08x/0x%08x\n",
                blog_p->is_inner_flow, blog_p->tunnel.inner.flowid,
                ntohl(blog_p->tunnel.inner.key),
                ntohl(blog_p->tunnel.inner.key_mask));
    __debug("vtag_num= %u, outer_vtag= %u, tcp_pure_ack= %u\n\n",
                blog_p->vtag_num, blog_p->outer_vtag_num, blog_p->key.tcp_pure_ack);

    /* Use fcache/blog macro to determine L2 vs L3 flow. UT tests need to match */
    if(BLOG_L2_FLOW(blog_p))
    {
        void *cmdlist_buffer_p = NULL;

        pktRunner_flow_idx = idx_pool_get_index(&PKTRUNNER_DATA(accel).idx_pool);
        if (pktRunner_flow_idx < 0)
        {
            __logInfo("No free pkt runner indexes for accel <%d>",accel);

            PKTRUNNER_STATE(accel).l2_errors++;
            PKTRUNNER_STATE(accel).no_free_idx++;
            ret_err = -ENOSPC;
            goto abort_activate;
        }

        ret_err = runnerL2Ucast_activate(blog_p, &prepend, &cmdlist_buffer_p, &rdpa_key);

        if (ret_err)
        {
            __logInfo("Could not runnerL2Ucast_activate");

            idx_pool_return_index(&PKTRUNNER_DATA(accel).idx_pool, pktRunner_flow_idx);
            PKTRUNNER_STATE(accel).l2_errors++;
            if (ret_err == -EKEYREJECTED)
                PKTRUNNER_STATE(accel).hash_coll_fail++;
            goto abort_activate;
        }

        PKTRUNNER_STATE(accel).activates++;
        PKTRUNNER_STATE(accel).active++;
        PKTRUNNER_STATE(accel).ucast_active++;

        pktRunner_Key.word = __pktRunnerBuildKey(accel, PKTRNR_FLOW_TYPE_L2, pktRunner_flow_idx);

        PKTRUNNER_RDPA_KEY(accel, pktRunner_flow_idx) = rdpa_key;
        __pktRunnerFlowTypeSet(&PKTRUNNER_DATA(accel), pktRunner_flow_idx, PKTRNR_FLOW_TYPE_L2);
        PKTRUNNER_CMDLIST_PTR(accel, pktRunner_flow_idx) = cmdlist_buffer_p;

        __debug("::: runnerL2Ucast_activate: flow <%u:%u>, cumm_activates <%u> :::\n\n",
                pktRunner_Key.flow_type, pktRunner_Key.flow_idx, PKTRUNNER_STATE(accel).activates);

        __pktRunnerClearRstStats(pktRunner_Key.word);
        *flow_index_p = pktRunner_Key.word;
        return ret_err;
    }
    else
    {
        /* todo: fix UT blog for below marco */
#if !defined(CONFIG_PKTRNR_3TUPLE_SUPPORT) && !defined(RDP_ARCH_SIM)
        if((FLOW_LKUP_PROTO(blog_p) != IPPROTO_UDP) &&
           (FLOW_LKUP_PROTO(blog_p) != IPPROTO_TCP) &&
           (FLOW_LKUP_PROTO(blog_p) != IPPROTO_IPV6) &&
           (FLOW_LKUP_PROTO(blog_p) != IPPROTO_IPIP) &&
           (FLOW_LKUP_PROTO(blog_p) != IPPROTO_GRE) &&
           (FLOW_LKUP_PROTO(blog_p) != IPPROTO_ESP))
        {
            __logInfo("Flow Type proto<%d> is not supported", FLOW_LKUP_PROTO(blog_p));

            goto abort_activate;
        }
#endif
        if(blog_p->rx.multicast)
        {
            void *cmdlist_buffer_p = NULL;
            int isActivation = 0;
            /* Sanity test -- eventually we will remove the key_in from activation */
            if (key_in != FHW_TUPLE_INVALID)
            {
                __logError("Mcast flow but key_in<0x%08x> accel <%d>; Expecting invalid key", key_in, accel);
                goto abort_activate;
            }

            pktRunner_flow_idx = idx_pool_get_index(&PKTRUNNER_DATA(accel).idx_pool);
            if (pktRunner_flow_idx < 0)
            {
                __logInfo("No free pkt runner indexes for accel <%d>",accel);

                PKTRUNNER_STATE(accel).mc_errors++;
                PKTRUNNER_STATE(accel).no_free_idx++;
                ret_err = -ENOSPC;
                goto abort_activate;
            }

#if defined(CC_PKTRUNNER_MCAST)
            ret_err = runnerMcast_activate(blog_p, &prepend, &isActivation, &cmdlist_buffer_p, &rdpa_key);
#else
            rdpa_key = FHW_TUPLE_INVALID;
            ret_err  = BDMF_ERR_NOT_SUPPORTED;
#endif
            if (ret_err)
            {
                __logInfo("Could not runnerMcast_activate");

                idx_pool_return_index(&PKTRUNNER_DATA(accel).idx_pool, pktRunner_flow_idx);
                PKTRUNNER_STATE(accel).mc_errors++;
                if (ret_err == -EKEYREJECTED)
                    PKTRUNNER_STATE(accel).hash_coll_fail++;
                goto abort_activate;
            }

            /* Flow activated in hardware - store the info in new index */
            PKTRUNNER_STATE(accel).activates++;
            PKTRUNNER_STATE(accel).active++;
            PKTRUNNER_STATE(accel).mcast_active++;

            pktRunner_Key.word = __pktRunnerBuildKey(accel, PKTRNR_FLOW_TYPE_MC, pktRunner_flow_idx);

            PKTRUNNER_RDPA_KEY(accel, pktRunner_flow_idx) = rdpa_key;
            __pktRunnerFlowTypeSet(&PKTRUNNER_DATA(accel), pktRunner_flow_idx, PKTRNR_FLOW_TYPE_MC);
            PKTRUNNER_CMDLIST_PTR(accel, pktRunner_flow_idx) = cmdlist_buffer_p;
            /* Should we be clearing the old stats if new client joins ??*/
            __pktRunnerClearRstStats(pktRunner_Key.word);

            __debug("::: runnerMcast_activate: flow <%u:%u>, cumm_activates <%u> :::\n\n",
                    pktRunner_Key.flow_type, pktRunner_Key.flow_idx, PKTRUNNER_STATE(accel).activates);

            if(isLogDebug && !isActivation)
            {
                /* Sanity check -- make sure HW returned an existing handle;
                   no way to validate the handle though;
                   This validation is true only for Single-flow hardware implementation */
                uint32_t idx=0;
                for (idx = 0; idx < PKTRUNNER_DATA(accel).max_flow_idxs; idx++)
                {
                    if ( PKTRUNNER_RDPA_KEY(accel, idx) == rdpa_key)
                    {
                        break;
                    }
                }
                if ( idx >=  PKTRUNNER_DATA(accel).max_flow_idxs)
                {
                    __logError("Mcast new client but HW/RDPA returned a new index? <%d>; ",rdpa_key);
                }
            }

            *flow_index_p = pktRunner_Key.word;
            return ret_err;
        }
        else
        {
            void *cmdlist_buffer_p = NULL;

            pktRunner_flow_idx = idx_pool_get_index(&PKTRUNNER_DATA(accel).idx_pool);
            if (pktRunner_flow_idx < 0)
            {
                __logInfo("No free pkt runner indexes for accel <%d>",accel);

                PKTRUNNER_STATE(accel).l3_errors++;
                PKTRUNNER_STATE(accel).no_free_idx++;
                ret_err = -ENOSPC;
                goto abort_activate;
            }

            ret_err = runnerUcast_activate(blog_p, &prepend, &cmdlist_buffer_p, &rdpa_key);

            if (ret_err)
            {
                __logInfo("Could not runnerUcast_activate");

                idx_pool_return_index(&PKTRUNNER_DATA(accel).idx_pool, pktRunner_flow_idx);
                PKTRUNNER_STATE(accel).l3_errors++;
                if (ret_err == -EKEYREJECTED)
                    PKTRUNNER_STATE(accel).hash_coll_fail++;
                goto abort_activate;
            }

            PKTRUNNER_STATE(accel).activates++;
            PKTRUNNER_STATE(accel).active++;
            PKTRUNNER_STATE(accel).ucast_active++;

            pktRunner_Key.word = __pktRunnerBuildKey(accel, PKTRNR_FLOW_TYPE_L3, pktRunner_flow_idx);

            PKTRUNNER_RDPA_KEY(accel, pktRunner_flow_idx) = rdpa_key;
            __pktRunnerFlowTypeSet(&PKTRUNNER_DATA(accel), pktRunner_flow_idx, PKTRNR_FLOW_TYPE_L3);
            PKTRUNNER_CMDLIST_PTR(accel, pktRunner_flow_idx) = cmdlist_buffer_p;

            __pktRunnerClearRstStats(pktRunner_Key.word);

            __debug("::: runnerUcast_activate: flow <%u:%u>, cumm_activates <%u> :::\n\n",
                    pktRunner_Key.flow_type, pktRunner_Key.flow_idx, PKTRUNNER_STATE(accel).activates);

            *flow_index_p = pktRunner_Key.word;
            return ret_err;
        }
    }

abort_activate:

    PKTRUNNER_STATE(accel).failures++;
    __logInfo("cumm_failures<%u>", PKTRUNNER_STATE(accel).failures);

    return ret_err;
}

int fhwPktRunnerActivate(Blog_t *blog_p, uint32_t *flow_index_p, uint32_t key_in)
{
    return __fhwPktRunnerActivate(blog_p, key_in, PKTRUNNER_ACCEL_FLOW, flow_index_p);
}

/*
 *------------------------------------------------------------------------------
 * Function   : __runnerClearRstStats
 * Description: This function is invoked to clear the reset stats of a flow
 * Parameters :
 *  pktRunner_Key : 32bit valyue to refer to a PktRunner flow
 * Returns    : Success(zero)/Failure(non-zero).
 *------------------------------------------------------------------------------
 */

int __pktRunnerClearRstStats(uint32_t pktRunner_Key)
{
    int flowIdx = __pktRunnerFlowIdx(pktRunner_Key);
    int accel = __pktRunnerAccelIdx(pktRunner_Key);
    if (flowIdx < 0 || flowIdx >= PKTRUNNER_DATA(accel).max_flow_idxs)
        return -1;
    PKTRUNNER_STATS(accel, flowIdx) = RDPA_STAT_NULL;
    return 0;
}

#if defined(CONFIG_BCM_FHW)
/*
 *------------------------------------------------------------------------------
 * Function   : fhwPktRunnerResetStats
 * Description: This function is invoked to reset stats for a flow
 * Parameters :
 *  hwTuple: 29bit index to refer to a Runner flow
 * Returns    : 0 on success.
 *
 * Assumption: bdmf_number lines up in size and offsets with rdpa_stat_t
 *------------------------------------------------------------------------------
 */
static int fhwPktRunnerResetStats(uint32_t pktRunner_Key)
{
    int           rc = -1;
    rdpa_stat_t flowStat;
    int idx = __pktRunnerFlowIdx(pktRunner_Key);
    e_PKTRNR_FLOW_TYPE flowType = __pktRunnerFlowType(pktRunner_Key);
    uint32_t accel = __pktRunnerAccelIdx(pktRunner_Key);

    if (idx < 0 || idx >= PKTRUNNER_DATA(accel).max_flow_idxs) {
        return 1;
    }
    switch (flowType)
    {
        case PKTRNR_FLOW_TYPE_L3:
            rc = runnerUcast_refresh(PKTRUNNER_RDPA_KEY(accel, idx), &flowStat.packets, &flowStat.bytes);
            break;
        case PKTRNR_FLOW_TYPE_L2:
            rc = runnerL2Ucast_refresh(PKTRUNNER_RDPA_KEY(accel, idx), &flowStat.packets, &flowStat.bytes);
            break;
#if defined(CC_PKTRUNNER_MCAST)
        case PKTRNR_FLOW_TYPE_MC:
            rc = runnerMcast_refresh(PKTRUNNER_RDPA_KEY(accel, idx), &flowStat.packets, &flowStat.bytes);
            break;
#endif
        default:
            break;
    }

    if (rc == 0)
    {
        PKTRUNNER_STATS(accel, idx) = flowStat;
    }
    else
    {
        __pktRunnerIncErr(accel, flowType);
    }

    return rc < 0;
}
#endif /* CONFIG_BCM_FHW */

#if defined(CONFIG_BCM_FHW) || defined(RDP_SIM)
/*
 *------------------------------------------------------------------------------
 * Function   : fhwPktRunner_get_prepend
 * Description: This function is invoked to retrieve prepend data
 * Parameters :
 *  blog_p: pointer to a blog object
 *  prepend_p: return pointer to hold prepend data structure
 * Returns    : success
 *------------------------------------------------------------------------------
 */
static void __pktrunner_get_btag(Blog_t *blog_p, BCM_HwAccelPrepend_t *prepend_p)
{
    uint8_t tag_action;
    __debug("\n::: fhwPktRunner_get_btag :::\n\n");

    prepend_p->bcm_tag = cmdlist_get_btag(blog_p, PKTRUNNER_BRCM_TAG_MODE, &tag_action);
    prepend_p->bcm_tag_action = tag_action;
    return;
}

int fhwPktRunner_get_prepend(Blog_t *blog_p, BCM_HwAccelPrepend_t *prepend_p)
{
    __debug("\n::: fhwPktRunner_get_prepend :::\n\n");
    __debug("blog_p %p, Prepend_p %p\n", blog_p, prepend_p);

    prepend_p->blog_p = blog_p;
    __pktrunner_get_btag(blog_p, prepend_p);

    return pktrunner_prepend_data(prepend_p);
}
#endif /* CONFIG_BCM_FHW || RDP_SIM */

/******************************************************************
 *
 * Flow Cache Binding
 *
 *****************************************************************/

#if defined(CONFIG_BCM_FHW)

/*
 *------------------------------------------------------------------------------
 * Function   : runnerClear
 * Description: This function is invoked when all entries pertaining to
 *              a tuple in Runner need to be cleared.
 * Parameters :
 *  tuple: FHW Engine instance and match index
 * Returns    : success
 *------------------------------------------------------------------------------
 */
static int runnerClear(uint32_t tuple)
{
    return 0;
}
#endif


#if defined(CONFIG_RUNNER_FPI)
extern int pktrunner_fpi_init(void);
extern void pktrunner_fpi_exit(void);
#endif

/*
 *------------------------------------------------------------------------------
 * Function   : pktrunner_bind
 * Description: Binds the Runner Protocol Layer handler functions to the
 *              Flow Cache or FPI hooks.
 *------------------------------------------------------------------------------
 */
static void pktrunner_bind(void)
{
#if defined(CONFIG_BCM_FHW)
    FhwBindHwHooks_t hwHooks_flow = {};
    /* Initialize HW Hooks -- Start */
    hwHooks_flow.activate_fn = (HOOKP232)fhwPktRunnerActivate;
    hwHooks_flow.deactivate_fn = (void *)fhwPktRunnerDeactivate;
    hwHooks_flow.update_fn = (void *)fhwPktRunnerUpdate;
    hwHooks_flow.refresh_fn = (void *)fhwPktRunnerRefresh;
    hwHooks_flow.refresh_lag_stat_fn = (void *)fhwPktRunnerRefreshLagStat;
    hwHooks_flow.refresh_pathstat_fn = (void *)fhwPktRunnerRefreshPathStat;
    hwHooks_flow.add_host_mac_fn = (void *)fhwPktRunnerAddHostMac;
    hwHooks_flow.del_host_mac_fn = (void *)fhwPktRunnerDelHostMac;
    hwHooks_flow.get_prepend_fn = (void *)fhwPktRunner_get_prepend;
    hwHooks_flow.reset_stats_fn =(void *)fhwPktRunnerResetStats;
    hwHooks_flow.cap = (1<<HW_CAP_IPV4_UCAST) | (1<<HW_CAP_L2_UCAST) | (1<<HW_CAP_PATH_STATS);
    hwHooks_flow.max_ent = PKTRUNNER_MAX_L2L3_FLOWS + PKTRUNNER_MAX_MCAST_FLOWS;
    /* Number of HW_pathstat needs to match with HWACC counter group assignment */
    hwHooks_flow.max_hw_pathstat = 64;
    /* Bind to fc HW layer for learning connection configurations dynamically */
    hwHooks_flow.clear_fn = (void *)runnerClear;

    /* Lookup Key Optional Fields */
    /* We support vairous flow types/vlan masks combinations but currently the user exposed only to  "pbit mask on/off" */
    hwHooks_flow.key_opt_fields[BLOG_FLOW_TYPE_IPV4_UCAST].pbit = get_pbit_key_mode_enabled();
    hwHooks_flow.key_opt_fields[BLOG_FLOW_TYPE_IPV6_UCAST].pbit = get_pbit_key_mode_enabled();

    /* Initialize HW Hooks -- End */

#if defined(CC_PKTRUNNER_MCAST)
    hwHooks_flow.cap |= (1<<HW_CAP_IPV4_MCAST);
#endif

    hwHooks_flow.cap |= ((1<<HW_CAP_IPV6_UCAST) | (1<<HW_CAP_IPV6_TUNNEL));
#if defined(CC_PKTRUNNER_MCAST)
    hwHooks_flow.cap |= (1<<HW_CAP_IPV6_MCAST);
#endif

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    hwHooks_flow.cap |= (1<<HW_CAP_UNKNOWN_UCAST_L2);
    hwHooks_flow.cap |= (1<<HW_CAP_UNKNOWN_UCAST_L3);
#endif

#if defined(CONFIG_RNR_DROP_FLOW_SUPPORT)
    hwHooks_flow.cap |= (1<<HW_CAP_DROP_FLOW_SUPPORT);
#endif

#if defined(CONFIG_RUNNER_FWD_FLOW_CSO)
    hwHooks_flow.cap |= (1<<HW_CAP_FWD_FLOW_CSO);
#endif

    /* Block flow-cache from packet processing and try to push the flows */
    blog_lock();

    fhw_bind_hw(FHW_PRIO_0, &hwHooks_flow);

    PKTRUNNER_STATE(PKTRUNNER_ACCEL_FLOW).status = 1;

    blog_unlock();

    bcm_print("Enabled Runner binding to Flow Cache\n");
#elif defined(CONFIG_RUNNER_FPI) && !defined(RDP_ARCH_SIM)
    pktrunner_fpi_init();
#else
    bcm_print("Neither Flow Cache nor FPI is built\n");
#endif
}


/*
 *------------------------------------------------------------------------------
 * Function   : pktrunner_unbind
 * Description: Clears all active Flow Cache or FPI associations with Runner.
 *              Unbind all flow cache or FPI to Runner hooks.
 *------------------------------------------------------------------------------
 */
static void pktrunner_unbind(void)
{
#if defined(CONFIG_BCM_FHW)
    FhwBindHwHooks_t hwHooks = {};
    FhwHwAccPrio_t prioIx = FHW_PRIO_0;

    /* Block flow-cache from packet processing and try to push the flows */
    blog_lock();

    hwHooks.reset_stats_fn =(HOOK32) fhwPktRunnerResetStats;

    fhw_bind_hw(prioIx, &hwHooks);

    PKTRUNNER_STATE(PKTRUNNER_ACCEL_FLOW).status = 0;

    blog_unlock();

    bcm_print("Disabled Runner binding to Flow Cache\n");
#elif defined(CONFIG_RUNNER_FPI) && !defined(RDP_ARCH_SIM)
    pktrunner_fpi_exit();
#else
    bcm_print("Neither Flow Cache nor FPI is built\n");
#endif
}

/*
*******************************************************************************
* Function   : runnerProto_construct
* Description: Constructs the Runner Protocol layer
*******************************************************************************
*/
int __init runnerProto_construct(void)
{
    int ret;
    memset(&pktRunner_data_g, 0, sizeof(pktRunner_data_g));

    /* Initialize Accelerator#0 */
    ret = _pktRunnerAccelInit(PKTRUNNER_ACCEL_FLOW, PKTRUNNER_MAX_L2L3_FLOWS+PKTRUNNER_MAX_MCAST_FLOWS,
            1/*cmd_list_ovrflw*/, 0 /*ref_count */, 0 /*provision mode*/);
    if (ret)
    {
        return ret;
    }

    /* Only create for L2+L3; Mcast needs separate pool */
    memset(&rdpa_shared_flw_idx_pool_g, 0, sizeof(rdpa_shared_flw_idx_pool_g));
    ret = rdpa_flow_idx_pool_init(&rdpa_shared_flw_idx_pool_g, RDPA_L3_UCAST_MAX_FLOWS, "L2L3-ucast");
    if (ret)
    {
        return ret;
    }

    /* Only create for L2+L3; Mcast needs separate pool */
	/* Array size could be big (>4MB) as number of supported flows grow - Use vmalloc() */
    rdpa_shared_flow_disp_pool_p = disp_pool_alloc(sizeof(*rdpa_shared_flow_disp_pool_p)*RDPA_L3_UCAST_MAX_FLOWS);
    if (!rdpa_shared_flow_disp_pool_p)
    {
        rdpa_flow_idx_pool_exit(&rdpa_shared_flw_idx_pool_g);
        return -1;
    }
    memset(rdpa_shared_flow_disp_pool_p, 0, sizeof(*rdpa_shared_flow_disp_pool_p)*RDPA_L3_UCAST_MAX_FLOWS);

    ret = runnerUcast_construct(&rdpa_shared_flw_idx_pool_g, rdpa_shared_flow_disp_pool_p);
    if (ret)
    {
        rdpa_flow_idx_pool_exit(&rdpa_shared_flw_idx_pool_g);
        kfree(rdpa_shared_flow_disp_pool_p);
        return ret;
    }

    ret = runnerL2Ucast_construct(&rdpa_shared_flw_idx_pool_g, rdpa_shared_flow_disp_pool_p);
    if (ret)
    {
        rdpa_flow_idx_pool_exit(&rdpa_shared_flw_idx_pool_g);
        kfree(rdpa_shared_flow_disp_pool_p);
        runnerUcast_destruct();
        return ret;
    }

#if defined(CC_PKTRUNNER_MCAST)
    /* Mcast will create its own pool */
    ret = runnerMcast_construct(NULL, NULL);
    if (ret)
    {
        rdpa_flow_idx_pool_exit(&rdpa_shared_flw_idx_pool_g);
        runnerL2Ucast_destruct();
        runnerUcast_destruct();

        return ret;
    }

#endif

    {
        cmdlist_hooks_t cmdlist_hooks;

        cmdlist_hooks.ipv6_addresses_table_add = runnerUcast_ipv6_addresses_table_add;
        cmdlist_hooks.ipv4_addresses_table_add = runnerUcast_ipv4_addresses_table_add;
        cmdlist_hooks.brcm_tag_info = NULL;

        cmdlist_bind(&cmdlist_hooks);
    }

    pktrunner_bind();
    finish_init();

    return 0;
}

/*
*******************************************************************************
* Function   : runnerProto_destruct
* Description: Destructs the Runner Protocol layer
*******************************************************************************
*/
void __exit runnerProto_destruct(void)
{
    pktrunner_unbind();

    cmdlist_unbind();

#if defined(CC_PKTRUNNER_MCAST)
    runnerMcast_destruct();

#endif

    runnerL2Ucast_destruct();

    runnerUcast_destruct();

    _pktRunnerAccelExit(PKTRUNNER_ACCEL_FLOW);
}


/*******************************************************************************
 *
 * Auxiliary Functions
 *
 *******************************************************************************/

rdpa_mcast_flow_t *__mcastFlowMalloc(void)
{
    return kmalloc(sizeof(rdpa_mcast_flow_t), GFP_ATOMIC);
}

void __mcastFlowFree(rdpa_mcast_flow_t *mcastFlow_p)
{
    kfree(mcastFlow_p);
}

static inline int __isRxIntfWan(Blog_t *blog_p)
{
    if ( __isRxWanPort(blog_p) ||
         (blog_p->rx.info.phyHdrType == BLOG_ENETPHY  &&
          __isEnetBondedLanWanPort(blog_p->rx.info.channel)))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

void __set_dpiqos_flow_results(uint8_t *service_queue_id, uint8_t *is_service_queue, uint32_t *queue_id, Blog_t *blog_p)
{
    rdpa_traffic_dir dir = dpiqos_dir(BLOG_RX_DEV_P(blog_p));

    if(blog_bcmmark_get_sq_en_mark(blog_p) && (dir == rdpa_dir_ds))
        blog_p->dpi_queue = blog_bcmmark_get_sq_id_mark(blog_p);

    if (blog_p->dpi_queue >= RDPA_MAX_SERVICE_QUEUES) 
    {
        *is_service_queue = 0;
        return;
    }

#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    if ((blog_p->tx.info.bmap.BCM_XPHY) &&
        ((blog_p->tx.info.channel / RDPA_MAX_XTMCHANNEL) != 0))
    {
        /* For DSL interface, only channel#0 supports DPI */
        *is_service_queue = 0;
        return;
    }
#endif

    if (dir == rdpa_dir_us)
    {
        *queue_id = blog_p->dpi_queue + XRDP_US_SQ_OFFSET;
    }
    else
    {
        *service_queue_id = blog_p->dpi_queue;
        *is_service_queue = blog_p->dpi_queue < RDPA_MAX_SERVICE_QUEUES;
    }

#if defined(CONFIG_RUNNER_FWD_FLOW_CSO)
    /* Disable service_queue if hw_cso is configured */
    if (*is_service_queue)
    {
        if (blog_p->hw_cso)
        {
            uint32_t accel = 0;
            *is_service_queue = 0;
            PKTRUNNER_STATE(accel).sq_disabled++;
        }
    }
#endif
}

int get_dpiqos_flow_results(void *_dpi)
{
#if defined(__KERNEL__)
    BCM_DPI_t *dpi = _dpi;
    rdpa_traffic_dir dir = dpiqos_dir(dpi->rx_dev_p);

    if (dpi->dpi_queue >= RDPA_MAX_SERVICE_QUEUES) 
    {
        dpi->is_service_queue = 0;
        /* leave queue_id unchanged */
        return 0;
    }

#if 0 /* defined(CONFIG_RNR_DSL_INTF_SUPPORT) */
    /* TODO: blog header isn't part of the API*/
    if ((dpi->p_tx->info.bmap.BCM_XPHY) &&
        ((dpi->p_tx->info.channel / RDPA_MAX_XTMCHANNEL) != 0))
    {
        /* For DSL interface, only channel#0 supports DPI */
        *is_service_queue = 0;
        /* leave queue_id unchanged */
        return 0;
    }
#endif

    if (dir == rdpa_dir_us)
    {
        dpi->is_service_queue = 0;
        dpi->queue_id = dpi->dpi_queue + XRDP_US_SQ_OFFSET;
    }
    else
    {
        dpi->is_service_queue = dpi->dpi_queue < RDPA_MAX_SERVICE_QUEUES;
        dpi->queue_id = dpi->dpi_queue;
    }
#endif

    return 0;
} 


int L2L3ParseBlogFlowParams(Blog_t *blog_p, flowParams_t *params_p)
{
    params_p->key.port_ingress_obj = blog_parse_ingress_port_get(blog_p);
    if (!params_p->key.port_ingress_obj)
    {
        __logError("Ingress port object is NULL\n");
        return -EINVAL;
    }

    if (BLOG_IS_MASTER(blog_p) || (blog_p->pkt_drop))
    {
        params_p->result.port_egress_obj = NULL;
    }
    else
    {
        params_p->result.port_egress_obj = blog_parse_egress_port_get(blog_p);
        if (!params_p->result.port_egress_obj)
        {
            __logError("Egress port object is NULL\n");
            return -EINVAL;
        }
    }

    if (blog_p->tx.info.bmap.BCM_XPHY) /* XTM-WAN Upstream */
    {
        __debug("dest.phy XTM\n");

        if(__isRxIntfWan(blog_p))
        {
            params_p->key.dir = rdpa_dir_ds;
        }
        else
        {
            params_p->key.dir = rdpa_dir_us;
        }

        params_p->result.wan_flow = blog_p->tx.info.channel ; /* WAN FLOW table index */
        params_p->result.wan_flow_mode = blog_p->ptm_us_bond ; /* WAN FLOW bonded/single */
    }
    else if ((blog_p->tx.info.phyHdrType == BLOG_ENETPHY) &&
             __isTxEnetWanPort(blog_p)) /* ENET-WAN Upstream */
    {
        __debug("dest.phy ETH WAN\n");

        if(__isRxIntfWan(blog_p))
        {
            params_p->key.dir = rdpa_dir_ds;
        }
        else
        {
            params_p->key.dir = rdpa_dir_us;
        }

        params_p->result.wan_flow = GBE_WAN_FLOW_ID ; /* WAN FLOW table index */
        params_p->result.wan_flow_mode = 0 ; /* WAN FLOW bonded/single */
    }
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    else if (blog_p->tx.info.phyHdrType == BLOG_GENPHY)
    {
        __debug("dest.phy GENDEV\n");
        if(__isRxIntfWan(blog_p))
        {
            params_p->key.dir = rdpa_dir_ds;
        }
        else
        {
            params_p->key.dir = rdpa_dir_us;
        }

        /* TODO verify these values */
        params_p->result.wan_flow = 0 ; /* Don't care */
        params_p->result.wan_flow_mode = 0 ; /* WAN FLOW bonded/single */
    }
#endif
    else if ((blog_p->tx.info.phyHdrType == BLOG_GPONPHY) ||
             (blog_p->tx.info.phyHdrType == BLOG_EPONPHY)) /* E/GPON Upstream */
    {
        __debug("dest.phy E/GPON\n");

        if(__isRxIntfWan(blog_p))
        {
            params_p->key.dir = rdpa_dir_ds;
        }
        else
        {
            params_p->key.dir = rdpa_dir_us;
        }

        /* egress_if is the same for rdpa_port_gpon/rdpa_port_epon */
        params_p->result.wan_flow = blog_p->tx.info.channel ; /* GEM index */
        if ((blog_p->tx.info.phyHdrType == BLOG_GPONPHY) &&
          (params_p->result.wan_flow == 0))
        {
            /* Do not accelerate a data flow to the OMCI GEM port. */
            __logError("<port:gpon,gemid:%d>", params_p->result.wan_flow);
            return -EINVAL;
        }

        params_p->result.wan_flow_mode = 0;
    }
    else if(blog_p->tx.info.phyHdrType == BLOG_SPDTST)    /* SPDTST flow */
    {
        if (blog_p->spdtst_bits.is_tcp)
        {
            params_p->result.is_tcpspdtest = blog_p->spdtst_bits.is_tcp;
            params_p->result.tcpspdtest_is_upload = blog_p->spdtst_bits.is_dir_upload;
        }
        else
            params_p->result.spdsvc = 1;

        params_p->result.spdtest_stream_id = blog_p->spdtst_bits.stream_idx;

        __debug("dest.phy SPDTST\n");

        /* WAN-to-SPDT is DS, WLAN or ETH_LAN-to-SPDT is US */
        if(__isRxIntfWan(blog_p))
        {
            params_p->key.dir = rdpa_dir_ds;
        }
        else
        {
            params_p->key.dir = rdpa_dir_us;
        }
    }
    else if ((blog_p->tx.info.phyHdrType == BLOG_ENETPHY) &&
             __isEnetBondedLanWanPort(blog_p->tx.info.channel) )  /* LAN/WLAN to Enet-Bonded-LAN-as-WAN */
    {
        __debug("dest.phy ETH Bonded-LAN-WAN\n");

        params_p->key.dir = rdpa_dir_us;
    }
    else if (blog_p->rx.info.bmap.BCM_XPHY) /* XTM-WAN to LAN/WLAN */
    {
        params_p->key.dir = rdpa_dir_ds; 
        if(blog_p->tx.info.phyHdrType == BLOG_ENETPHY) 
        { 
            __debug("dest.phy ETH\n"); 
        } 
#if defined(CC_PKTRUNNER_WLAN)
        else if(blog_p->tx.info.phyHdrType == BLOG_WLANPHY) 
        { 
        }
#endif
        else if (blog_p->tx.info.phyHdrType == BLOG_SPU_DS ||
                 blog_p->tx.info.phyHdrType == BLOG_SPU_US)
        {
            __logInfo("SPU %s flow", (blog_p->tx.info.phyHdrType == BLOG_SPU_DS)? "DS" : "US");
        }
        else if (BLOG_IS_MASTER(blog_p))
        {
            /* No need to test and reject for TX */
            __debug("Master flow, ignore TX PHY\n"); 
        }
        else
        {
            __logError("WAN-to-LAN flows are not supported: rx_phy=%u(%s) tx_phy=%u(%s)",
             (unsigned int)blog_p->rx.info.phyHdrType, blog_phy_str(blog_p->rx.info.phyHdrType),
             (unsigned int)blog_p->tx.info.phyHdrType, blog_phy_str(blog_p->tx.info.phyHdrType));
            return -EINVAL;
        }
    }
    else if (blog_p->rx.info.phyHdrType == BLOG_ENETPHY &&
             (__isRxEnetWanPort(blog_p) || /* ENET-WAN to LAN/WLAN */
             __isEnetBondedLanWanPort(blog_p->rx.info.channel)) ) /* Enet-Bonded-LAN-as-WAN to LAN/WLAN : Unlikely to hit this case */
    {
        /* Traffic from Runner-WAN or SF2-LAN-as-WAN are both handled by DS cluster */
        params_p->key.dir = rdpa_dir_ds; 
        if(blog_p->tx.info.phyHdrType == BLOG_ENETPHY) 
        { 
            __debug("dest.phy ETH\n"); 
        } 
#if defined(CC_PKTRUNNER_WLAN)
        else if(blog_p->tx.info.phyHdrType == BLOG_WLANPHY) 
        { 
        }
#endif
        else if (blog_p->tx.info.phyHdrType == BLOG_SPU_DS ||
                 blog_p->tx.info.phyHdrType == BLOG_SPU_US)
        {
            __logInfo("SPU %s flow", (blog_p->tx.info.phyHdrType == BLOG_SPU_DS)? "DS" : "US");
        }
        else if (BLOG_IS_MASTER(blog_p))
        {
            /* No need to test and reject for TX */
            __debug("Master flow, ignore TX PHY\n"); 
        }
        else
        {
            __logError("WAN-to-LAN flows are not supported: rx_phy=%u(%s) tx_phy=%u(%s)",
             (unsigned int)blog_p->rx.info.phyHdrType, blog_phy_str(blog_p->rx.info.phyHdrType),
             (unsigned int)blog_p->tx.info.phyHdrType, blog_phy_str(blog_p->tx.info.phyHdrType));

            return -EINVAL;
        }
    }
    else if ((blog_p->rx.info.phyHdrType == BLOG_GPONPHY) ||
             (blog_p->rx.info.phyHdrType == BLOG_EPONPHY)) /* GPON/EPON downstream */
    {
        params_p->key.dir = rdpa_dir_ds; 
        if(blog_p->tx.info.phyHdrType == BLOG_ENETPHY) 
        { 
            __debug("dest.phy ETH\n"); 
        } 
#if defined(CC_PKTRUNNER_WLAN)
        else if(blog_p->tx.info.phyHdrType == BLOG_WLANPHY) 
        { 
        }
#endif
        else if (blog_p->tx.info.phyHdrType == BLOG_SPU_DS)
        {
            __logInfo("SPU DS flow");
        }
        else if (BLOG_IS_MASTER(blog_p))
        {
            /* No need to test and reject for TX */
            __debug("Master flow, ignore TX PHY\n"); 
        }
        else
        {
            __logError("WAN-to-LAN flows are not supported: rx_phy=%u(%s) tx_phy=%u(%s)",
             (unsigned int)blog_p->rx.info.phyHdrType, blog_phy_str(blog_p->rx.info.phyHdrType),
             (unsigned int)blog_p->tx.info.phyHdrType, blog_phy_str(blog_p->tx.info.phyHdrType));
            return -EINVAL;
        }
    }
    else if(blog_p->rx.info.phyHdrType == BLOG_SPDTST)
    {
        /* SPDT runner FW set is_LAN bit in common_repo task */
        params_p->key.dir = rdpa_dir_us;

        if(blog_p->tx.info.phyHdrType == BLOG_ENETPHY)  /* SPDTST to LAN */
        {
            __debug("dest.phy ETH-LAN\n");
        }
#if defined(CC_PKTRUNNER_WLAN)
        else if(blog_p->tx.info.phyHdrType == BLOG_WLANPHY)  /* SPDTST to WLAN */
        {
            __debug("dest.phy WLAN\n");
        }
#endif
    }
#if defined (CONFIG_RUNNER_SPU_OFFLOAD)
    else if (blog_p->tx.info.phyHdrType == BLOG_SPU_US)
    {
        params_p->key.dir = rdpa_dir_us;
        __debug("SPU US flow\n");
    }
#endif
    else
    {
#if defined(CC_PKTRUNNER_WLAN)
        /* LAN-to-LAN (not supported on RDP platforms) */
        /* LAN-to-WLAN or WLAN-to-LAN or WLAN-to-WLAN */

        if( (blog_p->tx.info.phyHdrType == BLOG_WLANPHY) &&
            ( blog_p->rx.info.phyHdrType == BLOG_ENETPHY   ||  /* LAN to WLAN */
              blog_p->rx.info.phyHdrType == BLOG_WLANPHY )     /* WLAN to WLAN */
          )
        {
            params_p->key.dir = rdpa_dir_us;
        }
        else if(blog_p->rx.info.phyHdrType == BLOG_WLANPHY &&
                blog_p->tx.info.phyHdrType == BLOG_ENETPHY) /* WLAN to LAN */
        {
            __debug("dest.phy ETH\n");

            params_p->key.dir = rdpa_dir_us; /* put in us connection table, fw will send ds */
        }
        else
#endif
        { /* LAN-to-LAN */
            params_p->key.dir = lan2lan_dir;
            __debug("LAN-to-LAN:  channel=%d\n", blog_p->tx.info.channel);
        }
    }

    if(blog_p->rx.info.bmap.BCM_XPHY) /* XTM-WAN to LAN/WLAN */
    {
        __debug("source.phy XTM\n");
    }
    else if(blog_p->rx.info.phyHdrType == BLOG_ENETPHY &&
             __isRxEnetWanPort(blog_p)) /* ENET-WAN to LAN/WLAN */
    {
        __debug("source.phy ETH WAN\n");
    }
    else if(blog_p->rx.info.phyHdrType == BLOG_GPONPHY)
    {
        __debug("source.phy GPON WAN\n");

        /* GEM index */
        params_p->key.wan_flow = blog_p->rx.info.channel;
    }
    else if(blog_p->rx.info.phyHdrType == BLOG_EPONPHY)
    {
        __debug("source.phy EPON WAN\n");

        params_p->key.wan_flow = blog_p->rx.info.channel;

        /* we have flow id in DPOE */
    }
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    else if (blog_p->rx.info.phyHdrType == BLOG_GENPHY)
    {
        __debug("source.phy GENDEV\n");
    } 
#endif
    else
    {
        /* LAN */
        if (blog_p->rx.info.phyHdrType == BLOG_ENETPHY)
        {
            __debug("source.phy ETH\n");
        }
#if defined(CC_PKTRUNNER_WLAN)
        else if (blog_p->rx.info.phyHdrType == BLOG_WLANPHY)
        {
            __debug("source.phy WLAN\n");
        }
#endif
        else if(blog_p->rx.info.phyHdrType == BLOG_SPDTST)  /* Speed Test flow */
        {
            params_p->result.tcpspdtest_is_upload = blog_p->spdtst_bits.is_dir_upload;
            params_p->result.spdtest_stream_id = blog_p->spdtst_bits.stream_idx;

            __debug("source.phy SPD_TEST\n");           
            params_p->key.dir = rdpa_dir_us;
        }
#if defined (CONFIG_RUNNER_SPU_OFFLOAD)
        else if (blog_p->rx.info.phyHdrType == BLOG_SPU_DS)
        {
            __logInfo("SPU DS forwarding flow");
            params_p->key.dir = rdpa_dir_ds;
        }
        else if (blog_p->rx.info.phyHdrType == BLOG_SPU_US)
        {
            __logInfo("SPU US forwarding flow");
            params_p->key.dir = rdpa_dir_us;
        }
#endif
        else
        {
            __logError("LAN flow is not supported: Rx %u, Tx %u", blog_p->rx.info.phyHdrType, blog_p->tx.info.phyHdrType);

            return -EINVAL;
        }
    }

    if (blog_p->tx.info.phyHdrType == BLOG_WLANPHY)
    {
        pktrunner_build_wlan_result(blog_p, &params_p->result);
    }
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    else if (blog_p->tx.info.bmap.BCM_XPHY)
    {
       params_p->result.queue_id = params_p->result.wan_flow / RDPA_MAX_XTMCHANNEL;
    }
#endif
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    else if (blog_p->tx.info.phyHdrType == BLOG_GENPHY)
    {
        pktrunner_build_gdx_result(blog_p, &params_p->result);
        debug_gdx_port(blog_p);
        __logDebug("ucast: gdx_tx: is_gdx_tx %d gdx_prio %d gendev_ctx_data %d\n",
        params_p->result.is_gdx_tx, params_p->result.gdx_prio, params_p->result.gdx_ctx_data);
    }
#endif
    else
    {
        params_p->result.queue_id = blog_bcmmark_get_q_prio(blog_p);
    }
    __debug("source.channel %u\n", blog_p->rx.info.channel);

    return 0;
}

int ucastSetResult(Blog_t *blog_p, flowParams_t *flow_params_p, rdpa_ip_flow_result_t *result_p)
{
#if defined(POLICER_SUPPORT)
    bdmf_object_handle policer_obj = NULL;
#endif

    if (blog_p->is_tunnel)
    {
        result_p->is_tunnel = blog_p->is_tunnel;
        result_p->tunnel_inner_pkt_offset = blog_p->tunnel.outer.inner_pkt_offset;
        result_p->tunnel_key_offset = blog_p->tunnel.outer.key_offset;
        result_p->tunnel_key_mask = ntohl(blog_p->tunnel.outer.key_mask);
        result_p->tunnel_flowid = blog_p->tunnel.outer.flowid;
        result_p->is_inner_hdr_l3 = blog_p->tunnel.outer.flags.is_inner_hdr_l3;
        result_p->esp_o_udp = RX_ESPv4oUDP(blog_p);

        /*
         * UFC flow context has 14bit packet length field, so max length
         * possible is (1<<14) - 1 = 0x3FFF;
         */
#define TUNNEL_MASTER_MAX_PKT_LEN     0x3FFF

        /* For the new tunnel master flow, use large mtu value 16K-1, so that
         * runner only check/trap inner flow mtu_exceed  */
        result_p->max_pkt_len = TUNNEL_MASTER_MAX_PKT_LEN;
    }
    else
    {
        /* get_max_rx_pkt_len including crc according to mtu */
        result_p->max_pkt_len = blog_p->rx_max_pktlen + 4;
    }

    result_p->drop = blog_p->pkt_drop;
    result_p->queue_id = flow_params_p->result.queue_id;
    __set_dpiqos_flow_results(&result_p->service_q_id, &result_p->is_service_queue, &result_p->queue_id, blog_p);

#if defined(SCORE_SUPPORT)
    result_p->score_stream_incarn = blog_p->score_info.score_key.incarn;
    result_p->score_stream_to_wan = blog_p->score_info.score_key.to_wan;
    result_p->score_stream_dir = blog_p->score_info.score_key.dir;
    result_p->score_stream_id = blog_p->score_info.score_key.idx;
    result_p->score_dcp_bitmask = blog_p->score_info.score_dcp_bitmask;
#endif

    result_p->cpu_reason = flow_params_p->result.cpu_reason;
    result_p->port_egress_obj = flow_params_p->result.port_egress_obj;
    result_p->wl_metadata = flow_params_p->result.wl_metadata;
    result_p->wan_flow = flow_params_p->result.wan_flow;
    result_p->wan_flow_mode = flow_params_p->result.wan_flow_mode;
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    result_p->is_gdx_tx = flow_params_p->result.is_gdx_tx;
    result_p->gdx_prio = flow_params_p->result.gdx_prio;
    result_p->gdx_ctx_data = flow_params_p->result.gdx_ctx_data;
#endif
    result_p->is_tcpspdtest = flow_params_p->result.is_tcpspdtest;
    result_p->spdsvc = flow_params_p->result.spdsvc;
    result_p->spdtest_stream_id = flow_params_p->result.spdtest_stream_id;
    result_p->tcpspdtest_is_upload = flow_params_p->result.tcpspdtest_is_upload;
#if defined(CONFIG_MULTI_IMP_SF2_LAG_PORT_SUPPORT)
    result_p->lag_port = blog_p->lag_port;
#endif
#if defined(CONFIG_RUNNER_FPI)
    result_p->vtag_check = blog_p->outVtagCk;
    result_p->vtag_value = blog_p->outer_vtag[0];

    if ((memcmp(&blog_p->src_mac.u8[0], &blog_p->rx.l2hdr[6], BLOG_ETH_ADDR_LEN) == 0) &&
        (memcmp(&blog_p->dst_mac.u8[0], &blog_p->rx.l2hdr[0], BLOG_ETH_ADDR_LEN) == 0))
    {
        result_p->ethmac_validate = 1;
        memcpy(&result_p->dst_mac_valid.b[0], &blog_p->rx.l2hdr[0], BLOG_ETH_ADDR_LEN);
        memcpy(&result_p->src_mac_valid.b[0], &blog_p->rx.l2hdr[6], BLOG_ETH_ADDR_LEN);
    }
#if !defined(RDP_ARCH_SIM)
    result_p->ignore_df = blog_p->ignoreIpDf;
    result_p->is_ip_frag_eligible = blog_p->ipFragOk;
    if (blog_p->ipFragOk)
    {
        result_p->ip_frag_max_ip_payload_size = blog_p->ip_frag.max_ip_payload_size;
        result_p->ip_frag_fixed_hdr_size = blog_p->ip_frag.fixed_hdr_size;
        result_p->ip_frag_fragment_ip_hdr_offset = blog_p->ip_frag.fragment_ip_hdr_offset;
        result_p->ip_frag_outer_ip_hdr_offset = blog_p->ip_frag.outer_ip_hdr_offset;
        result_p->ipid_cntr_id = blog_p->ip_frag.ipid_cntr_id;
        if(blog_p->tx.info.phyHdrType == BLOG_WLANPHY && !blog_p->rnr.is_wfd && blog_p->rnr.llcsnap_flag)
        {
            result_p->ip_frag_fixed_hdr_size += BLOG_LLC_SNAP_8023_LEN;
            result_p->ip_frag_fragment_ip_hdr_offset += BLOG_LLC_SNAP_8023_LEN;
            result_p->ip_frag_llcsnap_length_offset = blog_p->tx.length - sizeof(uint16_t);
        }
        else
            result_p->ip_frag_llcsnap_length_offset = 0;
    }
    if (blog_p->insertIpid)
    {
        result_p->insert_ipv4_ipid = 1;
        result_p->ipid_cntr_id = blog_p->tunnel.outer.ipid_cntr_id;
    }
#endif
#endif

    /* Check if the flow is routed or bridged */

    result_p->is_routed = 0;

    if (MAPT(blog_p))
    {
        result_p->is_routed = 1;
        if (MAPT_UP(blog_p))
            result_p->is_mapt_us = 1;
    }
    else if(CHK4in6(blog_p) || CHK6in4(blog_p) || MAPT(blog_p))
    {
        result_p->is_routed = 1;
    }
    else if(CHK6to6(blog_p))
    {
        if(blog_p->tupleV6.rx_hop_limit != blog_p->tupleV6.tx_hop_limit)
        {
            result_p->is_routed = 1;
        }
    }
    else
    {
        if(CHK4to4(blog_p))
        {
            if(blog_p->rx.tuple.ttl != blog_p->tx.tuple.ttl)
            {
                result_p->is_routed = 1;
            }
        }
        else if(RX_GRE(blog_p) || TX_GRE(blog_p) || RX_VXLAN(blog_p) || TX_VXLAN(blog_p) || RX_L2TP(blog_p) || TX_L2TP(blog_p))
        {
            if(blog_p->rx.tuple.ttl != blog_p->tx.tuple.ttl)
            {
                result_p->is_routed = 1;
            }
        }
        else if (TX_ESP(blog_p) || RX_ESP(blog_p))
        {
            __logInfo ("for SPU TX_ESP %d and RX_ESP %d\n", TX_ESP(blog_p), RX_ESP(blog_p));
            result_p->is_routed = 1;
        }
        else
        {
            __logError("Unable to determine if the flow is routed or bridged");
            return -EINVAL;
        }
    }

    result_p->is_ingqos_high_prio = blog_p->iq_prio;
    result_p->tos = blog_get_tos(blog_p, BLOG_DIR_RX_TOS);
#if defined(FLOW_BASED_PRIORITY)
    result_p->drop_eligibility = blog_bcmmark_get_drop_eligibility(blog_p);
#endif

    result_p->is_l2_accel = 0;
    if (!BLOG_IS_MASTER(blog_p) && result_p->port_egress_obj)
    {
        char port_name[IFNAMSIZ] = "";
        rdpa_port_name_get(result_p->port_egress_obj, port_name, IFNAMSIZ);
        __debug("dest.name: %s\n", port_name);
    }
    __debug("dest.queue %u\n", result_p->queue_id);
    result_p->fwd_and_trap = blog_p->fwd_and_trap;
#if defined(CONFIG_RUNNER_FWD_FLOW_CSO)
    result_p->is_hw_cso = blog_p->hw_cso;
#endif
#if defined(POLICER_SUPPORT)
    /* multicast itself will decide how to configure policer */
    if(!blog_p->rx.multicast)
    {
        /* Assign policer */
        blog_parse_policer_get(blog_p, &policer_obj);
        result_p->policer_obj = policer_obj;
        if (policer_obj)
            bdmf_put(policer_obj);
    }
#endif

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT) && !defined(RDP_ARCH_SIM)
    if (blog_p->lag_enabled)
    {
        result_p->is_lag = blog_p->lag_enabled;
        result_p->lag_hash_idx = blog_p->lag_hash;
    }
#endif

    if(blog_p->tx.info.phyHdrType == BLOG_SPDTST)    /* SPDTST flow */
    {
        if (!blog_p->spdtst_bits.is_tcp)
        {
            result_p->spdsvc = 1;
            result_p->spdtest_stream_id = blog_p->spdtst_bits.stream_idx;
        }
        __debug("dest.phy SPDTST\n");
    }

    return 0;
}

static int __ucastSetLkupKey(Blog_t *blog_p, flowParams_t *flow_params_p, rdpa_ip_flow_key_t *key_p)
{   
    char port_name[IFNAMSIZ] = "";

    key_p->port_ingress_obj = flow_params_p->key.port_ingress_obj;
    if (key_p->port_ingress_obj)
    {
        rdpa_port_name_get(key_p->port_ingress_obj, port_name, IFNAMSIZ);
        __debug("src.name: %s\n", port_name);
    }
    key_p->dir = flow_params_p->key.dir;
    // wan_flow is not part of L3 flow key
    //key_p->wan_flow = params_p->key.wan_flow;
#if defined(CONFIG_RUNNER_FPI)
    key_p->fpi_mode = blog_p->fpi_mode;
#endif

    /* Note: vtag_num and tos are only used in GEN6 key, not in GEN4. But keep the same code for simplicity */
    if (blog_p->is_tunnel)
    {
        key_p->tcp_pure_ack = 0;
        key_p->vtag_num = blog_p->outer_vtag_num;
        key_p->tos = blog_get_tos(blog_p, BLOG_DIR_RX_TOS);
        key_p->pbit = 0;

#ifdef PBIT_KEY_MODE
        if ((get_pbit_key_mode_enabled()) && (key_p->vtag_num))
            key_p->pbit = (ntohl(blog_p->outer_vtag[0]) >> PKTRUNNER_VLAN_PRIO_SHIFT) & PKTRUNNER_VLAN_PRIO_MASK;
#endif

        if (RX_GRE(blog_p) || RX_VXLAN(blog_p) || RX_L2TP(blog_p))
        {
            if (RX_GRE(blog_p))
                key_p->prot = IPPROTO_GRE;
            else
                key_p->prot = IPPROTO_UDP;

            if(blog_p->rx.info.bmap.DEL_IPv6)
            {
                key_p->src_ip.family = bdmf_ip_family_ipv6;
                memcpy(key_p->src_ip.addr.ipv6.data, blog_p->del_tupleV6.saddr.p8, 16);
                key_p->dst_ip.family = bdmf_ip_family_ipv6;
                memcpy(key_p->dst_ip.addr.ipv6.data, blog_p->del_tupleV6.daddr.p8, 16);
                /* RFC7348 (VXLAN) - Source Port: can be calculated using a hash of fields from the inner packet */
                /* same tunnel can use different "src_port" -> mask "src_port" field in SW and FW  */
                if (RX_VXLAN(blog_p))
                    key_p->src_port = 0;
                else
                    key_p->src_port = ntohs(blog_p->del_tupleV6.port.source);
                key_p->dst_port = ntohs(blog_p->del_tupleV6.port.dest);

                __debug("IPv6 Src " IP6PHEX "\n", IP6(key_p->src_ip.addr.ipv6.data), key_p->src_port);
                __debug("IPv6 Dst " IP6PHEX "\n", IP6(key_p->dst_ip.addr.ipv6.data), key_p->dst_port);
            }
            else
            {
                key_p->src_ip.family = bdmf_ip_family_ipv4;
                key_p->src_ip.addr.ipv4 = ntohl(blog_p->delrx_tuple.saddr);
                key_p->dst_ip.family = bdmf_ip_family_ipv4;
                key_p->dst_ip.addr.ipv4 = ntohl(blog_p->delrx_tuple.daddr);
                /* RFC7348 (VXLAN) - Source Port: can be calculated using a hash of fields from the inner packet */
                /* same tunnel can use different "src_port" -> mask "src_port" field in SW and FW  */
                if (RX_VXLAN(blog_p))
                    key_p->src_port = 0;
                else
                    key_p->src_port = ntohs(blog_p->delrx_tuple.port.source);
                key_p->dst_port = ntohs(blog_p->delrx_tuple.port.dest);

                __debug("IPv4 Src <%pI4:%u>\n", &blog_p->delrx_tuple.saddr, key_p->src_port);
                __debug("IPv4 Dst <%pI4:%u>\n", &blog_p->delrx_tuple.daddr, key_p->dst_port);
            }
        }
        else if (T4in6DN(blog_p))
        {
            key_p->prot = IPPROTO_IPIP;
            key_p->src_ip.family = bdmf_ip_family_ipv6;
            memcpy(key_p->src_ip.addr.ipv6.data, blog_p->del_tupleV6.saddr.p8, 16);
            key_p->dst_ip.family = bdmf_ip_family_ipv6;
            memcpy(key_p->dst_ip.addr.ipv6.data, blog_p->del_tupleV6.daddr.p8, 16);
            key_p->src_port = ntohs(blog_p->del_tupleV6.port.source);
            key_p->dst_port = ntohs(blog_p->del_tupleV6.port.dest);

            __debug("IPv6 Src " IP6PHEX "\n", IP6(key_p->src_ip.addr.ipv6.data), key_p->src_port);
            __debug("IPv6 Dst " IP6PHEX "\n", IP6(key_p->dst_ip.addr.ipv6.data), key_p->dst_port);
        }
        else if (T6in4DN(blog_p))
        {
            key_p->prot = IPPROTO_IPV6;
            key_p->src_ip.family = bdmf_ip_family_ipv4;
            key_p->src_ip.addr.ipv4 = ntohl(blog_p->delrx_tuple.saddr);
            key_p->dst_ip.family = bdmf_ip_family_ipv4;
            key_p->dst_ip.addr.ipv4 = ntohl(blog_p->delrx_tuple.daddr);
            key_p->src_port = ntohs(blog_p->delrx_tuple.port.source);
            key_p->dst_port = ntohs(blog_p->delrx_tuple.port.dest);

            __debug("IPv4 Src <%pI4:%u>\n", &blog_p->rx.tuple.saddr, key_p->src_port);
            __debug("IPv4 Dst <%pI4:%u>\n", &blog_p->rx.tuple.daddr, key_p->dst_port);
        }
        else if(RX_ESPv4oUDP(blog_p))
        {
            key_p->prot = FLOW_LKUP_PROTO(blog_p);
            key_p->src_ip.family = bdmf_ip_family_ipv4;
            key_p->src_ip.addr.ipv4 = ntohl(blog_p->rx.tuple.saddr);
            key_p->dst_ip.family = bdmf_ip_family_ipv4;
            key_p->dst_ip.addr.ipv4 = ntohl(blog_p->rx.tuple.daddr);
            key_p->src_port = ntohs(blog_p->rx.tuple.port.source);
            key_p->dst_port = ntohs(blog_p->rx.tuple.port.dest);

            __debug("IPv4 Src <%pI4:%u>\n", &blog_p->rx.tuple.saddr, key_p->src_port);
            __debug("IPv4 Dst <%pI4:%u>\n", &blog_p->rx.tuple.daddr, key_p->dst_port);
        }
        else
        {
            /* other tunnels */
            __logError("[__ucastSetLkupKey] TUNNEL not supported");
            assert(0);
        }
    }
    else /* normal flow, or tunnel inner flow */
    {
        /* L4 protocol is set in the Blog Key for both IPv4 and IPv6 */
        key_p->vtag_num = blog_p->vtag_num;
        key_p->tos = blog_get_tos(blog_p, BLOG_DIR_RX_TOS);
        key_p->pbit = 0;

#ifdef PBIT_KEY_MODE
        if ((get_pbit_key_mode_enabled()) && (key_p->vtag_num))
            key_p->pbit = (ntohl(blog_p->vtag[0]) >> PKTRUNNER_VLAN_PRIO_SHIFT) & PKTRUNNER_VLAN_PRIO_MASK;
#endif

        key_p->tcp_pure_ack = blog_p->key.tcp_pure_ack;

        key_p->prot = blog_p->key.protocol;
        if(blog_p->rx.info.bmap.PLD_IPv6 && !(T4in6DN(blog_p)))
        {
            key_p->src_ip.family = bdmf_ip_family_ipv6;
            memcpy(key_p->src_ip.addr.ipv6.data, blog_p->tupleV6.saddr.p8, 16);
            key_p->dst_ip.family = bdmf_ip_family_ipv6;
            memcpy(key_p->dst_ip.addr.ipv6.data, blog_p->tupleV6.daddr.p8, 16);
            key_p->src_port = ntohs(blog_p->tupleV6.port.source);
            key_p->dst_port = ntohs(blog_p->tupleV6.port.dest);

            __debug("IPv6 Src " IP6PHEX "\n", IP6(key_p->src_ip.addr.ipv6.data), key_p->src_port);
            __debug("IPv6 Dst " IP6PHEX "\n", IP6(key_p->dst_ip.addr.ipv6.data), key_p->dst_port);
        }
        else
        {
            key_p->src_ip.family = bdmf_ip_family_ipv4;
            key_p->src_ip.addr.ipv4 = ntohl(blog_p->rx.tuple.saddr);
            key_p->dst_ip.family = bdmf_ip_family_ipv4;
            key_p->dst_ip.addr.ipv4 = ntohl(blog_p->rx.tuple.daddr);

#if defined (CONFIG_RUNNER_SPU_OFFLOAD) && !defined(RDP_ARCH_SIM)
            if(RX_ESP(blog_p) && !IS_ESPoUDP_SPU_US(blog_p))
            {
                uint32_t spi = (RX_ESPv4oUDP(blog_p)) ? blog_p->esp_over_udp_spi : blog_p->rx.tuple.esp_spi;
                key_p->dst_port = ntohs(spi >> 16);
                key_p->src_port = ntohs(spi & 0xffff);
                __debug("SPI<%08x>\n", ntohl(spi));
            }
            else
#endif
            {
                key_p->src_port = ntohs(blog_p->rx.tuple.port.source);
                key_p->dst_port = ntohs(blog_p->rx.tuple.port.dest);
            }

            __debug("IPv4 Src <%pI4:%u>\n", &blog_p->rx.tuple.saddr, key_p->src_port);
            __debug("IPv4 Dst <%pI4:%u>\n", &blog_p->rx.tuple.daddr, key_p->dst_port);
        }
    }

    if (blog_p->is_inner_flow)
    {
        /* Tunnel inner flow use more fields to build tuple */
        key_p->tunnel_key = ntohl(blog_p->tunnel.inner.key);
        key_p->tunnel_key_mask = ntohl(blog_p->tunnel.inner.key_mask);
        key_p->tunnel_flowid = blog_p->tunnel.inner.flowid;
        key_p->is_inner_flow = blog_p->is_inner_flow;
    }

    __debug("vtag_num %d, pbit %u\n", key_p->vtag_num, key_p->pbit);
    __debug("    from blog vtag_num= %u, outer_vtag_num= %u\n", blog_p->vtag_num, blog_p->outer_vtag_num);
    __debug("tos in key 0x%02x\n", key_p->tos);
    __debug("rx_tos <0x%x>, del_tos <0x%x>, delV6_tos <0x%x>, vxlan_outer_tos <0x%x>\n",
                blog_p->rx.tuple.tos, blog_p->delrx_tuple.tos,
                blog_p->del_tupleV6.rx_tos,
                blog_p->vxlan.outer_tos );

    __debug("direction %s\n", key_p->dir == rdpa_dir_us ? "US" : "DS");

    __debug("protocol %u\n", key_p->prot);
    return 0;
}

int __ucastSetFwdAndFilters(Blog_t *blog_p, rdpa_ip_flow_info_t *ip_flow_p)
{
// FIXME!! need to fix rdpa_ip_flow_info_t from 6858 to support what we have for other platforms */
    flowParams_t flow_params = {};
    int err = 0;

    err = L2L3ParseBlogFlowParams(blog_p, &flow_params);
    if (err)
    {
        return err;
    }

    err = __ucastSetLkupKey(blog_p, &flow_params, &ip_flow_p->key);
    if (err)
    {
        return err;
    }

    err = ucastSetResult(blog_p, &flow_params, &ip_flow_p->result);
    if (err)
    {
        return err;
    }
    return 0;
}

int __l2ucastSetFwdAndFilters(Blog_t *blog_p, rdpa_l2_flow_info_t *l2_flow_p)
{
    flowParams_t flow_params = {};
#if defined(POLICER_SUPPORT)
    bdmf_object_handle policer_obj = NULL;
#endif
    int err = 0;
#if defined(CONFIG_RUNNER_FPI)
    uint8_t rx_tos = blog_get_l2_rx_tos(blog_p);
    uint8_t tx_tos = blog_get_l2_tx_tos(blog_p);
#else
    uint8_t rx_tos = blog_get_tos(blog_p, BLOG_DIR_RX_TOS);
    uint8_t tx_tos = blog_get_tos(blog_p, BLOG_DIR_TX_TOS);
#endif

    err = L2L3ParseBlogFlowParams(blog_p, &flow_params);
    if (err)
    {
        return err;
    }

    l2_flow_p->key.port_ingress_obj = flow_params.key.port_ingress_obj;
    l2_flow_p->result.port_egress_obj = flow_params.result.port_egress_obj;

    l2_flow_p->key.dir = flow_params.key.dir;
    l2_flow_p->key.wan_flow = flow_params.key.wan_flow;
    l2_flow_p->result.cpu_reason = flow_params.result.cpu_reason;
    l2_flow_p->result.drop = blog_p->pkt_drop;
    l2_flow_p->result.queue_id = flow_params.result.queue_id;
    l2_flow_p->result.wl_metadata = flow_params.result.wl_metadata;
    l2_flow_p->result.wan_flow = flow_params.result.wan_flow;
    l2_flow_p->result.wan_flow_mode = flow_params.result.wan_flow_mode;

#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    l2_flow_p->result.is_gdx_tx = flow_params.result.is_gdx_tx;
    l2_flow_p->result.gdx_prio = flow_params.result.gdx_prio;
    l2_flow_p->result.gdx_ctx_data = flow_params.result.gdx_ctx_data;
#endif

    memcpy(&l2_flow_p->key.dst_mac.b[0], &blog_p->rx.l2hdr[0], BLOG_ETH_ADDR_LEN);
    memcpy(&l2_flow_p->key.src_mac.b[0], &blog_p->rx.l2hdr[6], BLOG_ETH_ADDR_LEN);
    l2_flow_p->key.eth_type = ntohs(blog_p->eth_type);
    l2_flow_p->key.vtag0 = ntohl(blog_p->vtag[0]);
    l2_flow_p->key.vtag1 = ntohl(blog_p->vtag[1]);
    l2_flow_p->key.vtag_num = blog_p->vtag_num;
    l2_flow_p->key.tcp_pure_ack = blog_p->key.tcp_pure_ack; /* for both normal and tunnel_inner_flow */
    l2_flow_p->key.tos = rx_tos;

    if (blog_p->is_inner_flow)
    {
        /* Update MAC addresses in the key if this L2 flow is
         * inner flow of 1) GRE or 2) VXLAN
         */
        if (blog_p->tunnel.match.protocol == IPPROTO_GRE)
        {
            memcpy( &l2_flow_p->key.dst_mac.b[0], &blog_p->grerx.l2hdr[0], BLOG_ETH_ADDR_LEN );
            memcpy( &l2_flow_p->key.src_mac.b[0], &blog_p->grerx.l2hdr[6], BLOG_ETH_ADDR_LEN );
        }
        else if (RX_VXLAN(blog_p))
        {
            memcpy( &l2_flow_p->key.dst_mac.b[0], &blog_p->rx.l2hdr[0], BLOG_ETH_ADDR_LEN );
            memcpy( &l2_flow_p->key.src_mac.b[0], &blog_p->rx.l2hdr[6], BLOG_ETH_ADDR_LEN );
        }
#if !defined(CONFIG_RUNNER_FPI)
        else
        {
            __logInfo("Flow Type proto<%d> is not supported", blog_p->tunnel.match.protocol);
            return -EINVAL;
        }
#endif

        /* Tunnel inner flow use more fields to build tuple */
        l2_flow_p->key.tunnel_key = ntohl(blog_p->tunnel.inner.key);
        l2_flow_p->key.tunnel_key_mask = ntohl(blog_p->tunnel.inner.key_mask);
        l2_flow_p->key.tunnel_flowid = blog_p->tunnel.inner.flowid;
        l2_flow_p->key.is_inner_flow = blog_p->is_inner_flow;
    }

    if (blog_p->is_tunnel)
    {
#if defined(CONFIG_RUNNER_FPI)
        /* Special mode MESH creates outer Tunnel in L2Ucast */
        l2_flow_p->result.is_tunnel = blog_p->is_tunnel;
        l2_flow_p->result.tunnel_inner_pkt_offset = blog_p->tunnel.outer.inner_pkt_offset;
        l2_flow_p->result.tunnel_key_offset = blog_p->tunnel.outer.key_offset;
        l2_flow_p->result.tunnel_key_mask = ntohl(blog_p->tunnel.outer.key_mask);
        l2_flow_p->result.tunnel_flowid = blog_p->tunnel.outer.flowid;
        l2_flow_p->result.is_inner_hdr_l3 = blog_p->tunnel.outer.flags.is_inner_hdr_l3;
#else
        __logInfo("Tunnel outer flow as a L2 flow, not supported");
        return -EINVAL;
#endif
    }

#if defined(CONFIG_RUNNER_FPI)
    l2_flow_p->key.fpi_mode = blog_p->fpi_mode;
    l2_flow_p->result.vtag_check = blog_p->outVtagCk;
    l2_flow_p->result.vtag_value = blog_p->outer_vtag[0];
#endif

    /* we want fw acceleration for the llc_snap pass through (Both RX/TX) case */
    l2_flow_p->key.is_llc_snap = (blog_p->tx.info.bmap.LLC_SNAP && blog_p->rx.info.bmap.LLC_SNAP) ? 1 : 0;

    __debug("Dst MAC <%02x:%02x:%02x:%02x:%02x:%02x>\n",
        blog_p->rx.l2hdr[0], blog_p->rx.l2hdr[1], blog_p->rx.l2hdr[2],
        blog_p->rx.l2hdr[3], blog_p->rx.l2hdr[4], blog_p->rx.l2hdr[5] );
    __debug("Src MAC <%02x:%02x:%02x:%02x:%02x:%02x>\n",
        blog_p->rx.l2hdr[6], blog_p->rx.l2hdr[7], blog_p->rx.l2hdr[8],
        blog_p->rx.l2hdr[9], blog_p->rx.l2hdr[10], blog_p->rx.l2hdr[11] );
    __debug("vtag_num = %u, vtag[0] = 0x%08x, vtag[1] = 0x%08x, eth_type = 0x%04x tos= 0x%02x, pure_ack = %u\n",
            blog_p->vtag_num, ntohl(blog_p->vtag[0]), ntohl(blog_p->vtag[1]), ntohs(blog_p->eth_type),
            rx_tos, l2_flow_p->key.tcp_pure_ack);
    __debug("\n");

    __set_dpiqos_flow_results(&l2_flow_p->result.service_queue_id, &l2_flow_p->result.is_service_queue, &l2_flow_p->result.queue_id, blog_p);

    /* Check if the flow is routed or bridged */
    l2_flow_p->result.is_routed = 0;
    l2_flow_p->result.is_l2_accel = 1;
    l2_flow_p->result.is_tos_mangle = 0;
    l2_flow_p->result.tos = rx_tos;
#if defined(FLOW_BASED_PRIORITY)
    l2_flow_p->result.drop_eligibility = blog_bcmmark_get_drop_eligibility(blog_p);
#endif
#if defined(CONFIG_MULTI_IMP_SF2_LAG_PORT_SUPPORT)
    l2_flow_p->result.lag_port = blog_p->lag_port;
#endif
    l2_flow_p->result.is_ingqos_high_prio = blog_p->iq_prio;

    /* get_max_rx_pkt_len including crc according to mtu */
    l2_flow_p->result.max_pkt_len = blog_p->rx_max_pktlen + 4;

    /* L2 accel: tos field holds tos value for both IPv4 and IPv6 */
    if(rx_tos != tx_tos)
    {
        l2_flow_p->result.is_tos_mangle = 1;
        l2_flow_p->result.tos = tx_tos;
    }

#if defined(POLICER_SUPPORT)
    /* Assign policer */
    blog_parse_policer_get(blog_p, &policer_obj);
    l2_flow_p->result.policer_obj = policer_obj;
    if (policer_obj)
        bdmf_put(policer_obj);
#endif

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT) && !defined(RDP_ARCH_SIM)
    if (blog_p->lag_enabled)
    {
        l2_flow_p->result.is_lag = blog_p->lag_enabled;
        l2_flow_p->result.lag_hash_idx = blog_p->lag_hash;
    }
#endif

    return 0;
}

