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
* File Name  : ptkrunner_l2_ucast.c
*
* Description: This implementation translates L2 Unicast Blogs into Runner Flows
*              for xDSL platforms.
*
*******************************************************************************
*/

#include "pktrunner_arch.h"
#include "cmdlist_api.h"

#include <rdpa_api.h>

#include "pktrunner_proto.h"
#include "pktrunner_mcast.h"
#include "rdpa_mw_blog_parse.h"
#include "pktrunner_l2_ucast.h"


/*******************************************************************************
 *
 * Global Variables and Definitions
 *
 *******************************************************************************/
static int l2_ucast_class_created_here   = 0;
static bdmf_object_handle l2_ucast_class = NULL;


static int pktrunner_l2_ucast_cmdlist_create(Blog_t *blog_p, BCM_HwAccelPrepend_t *prepend_p,
                                   void **cmdlist_buffer_pp, rdpa_l2_flow_result_t *result_p)
{
#if (defined(BCM63158)) || (defined(CONFIG_BCM_CMDLIST_GPE) && (defined(BCM63146) || defined(BCM6813) || defined(BCM4918)))
    cmdlist_cmd_target_t target = CMDLIST_CMD_TARGET_SRAM;
#else
    cmdlist_cmd_target_t target = CMDLIST_CMD_TARGET_DDR;
#endif
    int cmd_list_data_length;
    int tx_adjust;
    int err;

    cmdlist_init(result_p->cmd_list, RDPA_CMD_LIST_UCAST_LIST_SIZE,
                 RDPA_CMD_LIST_UCAST_LIST_OFFSET);

    err = cmdlist_l2_ucast_create(blog_p, target, prepend_p,
                                   cmdlist_buffer_pp, PKTRUNNER_BRCM_TAG_MODE, &tx_adjust);
    if(err != 0)
    {
        __logInfo("Could not cmdlist_create");

        return -EINVAL;
    }

    result_p->cmd_list_length = cmdlist_get_length(&cmd_list_data_length);
    result_p->cmd_list_data_length = cmd_list_data_length;
    result_p->tx_adjust = tx_adjust;
    result_p->pathstat_idx = blog_p->hw_pathstat_idx;

    __debug("cmd_list_length = %u, data_length = %u\n",
            result_p->cmd_list_length, cmd_list_data_length);
    __dumpCmdList(result_p->cmd_list);

    return err;
}

int runnerL2Ucast_activate(Blog_t *blog_p, BCM_HwAccelPrepend_t *prepend_p,
                           void **cmdlist_buffer_pp, uint32_t *flow_index_p)
{
    rdpa_l2_flow_info_t l2_flow;
    int err;
    bdmf_index index_flow = FHW_TUPLE_INVALID;

    memset(&l2_flow, 0, sizeof(rdpa_l2_flow_info_t));

    /* Tunnel outer flow doesn't have cmdlist */
    if (blog_p->is_tunnel)
    {
        /* tunnel outer flow, use cmdlist to carry tunnel info */
        l2_flow.result.cmd_list_data_length = TUNNEL_OUTER_FLOW_CMDDATA_SIZE;
        l2_flow.result.cmd_list_length = TUNNEL_OUTER_FLOW_CMDLIST_SIZE;
        l2_flow.result.is_tunnel = 1;
    }
    else
    {
        err = pktrunner_l2_ucast_cmdlist_create(blog_p, prepend_p, cmdlist_buffer_pp, &l2_flow.result);
        if (err != 0)
        {
            __logInfo("Could not l2_ucast_cmdlist_create");

            goto abort_activate;
        }
    }

    err = __l2ucastSetFwdAndFilters(blog_p, &l2_flow);
    if (err != 0)
    {
        __logInfo("Could not setFwdAndFilters");

        goto abort_activate;
    }

#if !defined(CONFIG_RUNNER_FPI)
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    /* l2 flooding set */
    if (BLOG_RX_UNKNOWN_UCAST(blog_p))
    {
        l2_flow.result.is_flood = 1;
        if (blog_p->client_id == BLOG_GROUP_MASTER_CLIENT_ID) /* master flow */
        {
            blog_copy_group_client_bitmap(blog_p->group_type, blog_p->group_bitmap_idx, l2_flow.result.clients_vector, 2);
            l2_flow.key.client_idx = 0;
            l2_flow.result.max_pkt_len = blog_p->rx_max_pktlen + 4;
            l2_flow.result.is_group_master = 1;
            l2_flow.result.fwd_and_trap = blog_p->fwd_and_trap;
        }
        else
        {
            l2_flow.key.client_idx = blog_p->client_id;
            l2_flow.result.is_group_master = 0;
            /* For unknown ucast, the policer is attached to the master flow.
               Do not attach policer to client flow. */
            l2_flow.result.policer_obj = NULL;
        }
        l2_flow.result.is_routed = blog_p->is_routed;
    }
#endif
#endif /* !defined(CONFIG_RUNNER_FPI) */
    err = rdpa_l2_ucast_flow_add(l2_ucast_class, &index_flow, &l2_flow);
    if (err != 0)
    {
        if (err != BDMF_ERR_NO_MORE)
            __logInfo("Cannot rdpa_l2_ucast_flow_add");

        err = __pktRunnerConvertRdpaErr(err);
        goto abort_activate;
    }

    __logInfo("[rdpa_l2_ucast_flow_add] index_flow: %ld", index_flow);

    *flow_index_p = (uint32_t)index_flow;

    return err;

abort_activate:
    if(*cmdlist_buffer_pp)
    {
        cmdlist_buffer_free(*cmdlist_buffer_pp);
    }

    return err;
}

static int l2UcastDeleteFlow(uint32_t rdpa_flow_key, int speculative, void *cmdlist_buffer_p)
{
    rdpa_l2_flow_info_t l2_flow;
    int rc;

    rc = rdpa_l2_ucast_flow_get(l2_ucast_class, rdpa_flow_key, &l2_flow);
    if(rc < 0)
    {
        if(!speculative)
        {
            __logError("Cannot rdpa_l2_ucast_flow_get (rdpa_flow_key %u)", rdpa_flow_key);
        }
        return __pktRunnerConvertRdpaErr(rc);
    }

    rc = rdpa_l2_ucast_flow_delete(l2_ucast_class, rdpa_flow_key);
    if(rc < 0)
    {
        __logError("Cannot rdpa_l2_ucast_flow_delete (rdpa_flow_key %u)", rdpa_flow_key);
        return __pktRunnerConvertRdpaErr(rc);
    }

    if(cmdlist_buffer_p)
    {
        cmdlist_buffer_free(cmdlist_buffer_p);
        cmdlist_buffer_p = NULL;
    }

    return 0;
}

int runnerL2Ucast_deactivate(uint32_t rdpa_flow_key, void *cmdlist_buffer_p)
{
    return l2UcastDeleteFlow(rdpa_flow_key, 0, cmdlist_buffer_p);
}

int runnerL2Ucast_update(BlogUpdate_t update, uint32_t rdpa_flow_key, Blog_t *blog_p)
{
    rdpa_l2_flow_info_t l2_flow = {};
    int ret;

    ret = rdpa_l2_ucast_flow_get(l2_ucast_class, rdpa_flow_key, &l2_flow);
    if (ret)
    {
        __logError("Failed to get l2 flow, BLOG update: <%d>, err: <%d>", update, ret);
        return __pktRunnerConvertRdpaErr(ret);
    }

    switch(update)
    {
        case BLOG_UPDATE_DPI_QUEUE:
            __set_dpiqos_flow_results(&l2_flow.result.service_queue_id, &l2_flow.result.is_service_queue, &l2_flow.result.queue_id, blog_p);
            break;

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
        case BLOG_UPDATE_BITMAP_FWD_AND_TRAP:
        case BLOG_UPDATE_BITMAP:
        case BLOG_UPDATE_FWD_AND_TRAP:
            if (l2_flow.key.client_idx != 0 || !l2_flow.result.is_flood)
            {
                __logError("L2 flooding flow update failed, it is not a master flow, BLOG update: <%d>", update);
                return -1;
            }

            if (update == BLOG_UPDATE_BITMAP_FWD_AND_TRAP || update == BLOG_UPDATE_BITMAP)
            {

                ret = blog_copy_group_client_bitmap(blog_p->group_type, blog_p->group_bitmap_idx, l2_flow.result.clients_vector,
                    sizeof(l2_flow.result.clients_vector)/4);
                if (ret)
                {
                    __logError("Failed to update l2_flow client_vector,Blog update: <%d>, err: <%d>", update, ret);
                    return -1;
                }
            }

            if (update == BLOG_UPDATE_BITMAP_FWD_AND_TRAP || update == BLOG_UPDATE_FWD_AND_TRAP)
            {
                l2_flow.result.fwd_and_trap = blog_p->fwd_and_trap;
            }

            break;
#endif
        case BLOG_UPDATE_LAG_HASH_PORT:
            {
                bdmf_object_handle port_obj = blog_parse_egress_port_get(blog_p);

                if (!port_obj)
                {
                    __logError("Egress port object NULL");
                    return -1;
                }
                else if (l2_flow.result.port_egress_obj == port_obj)
                {
                    __logDebug("Egress port object didn't change. Abort");
                    return 0;
                }

                l2_flow.result.port_egress_obj = blog_parse_egress_port_get(blog_p);

                break;
            }

        default:
            __logError("Invalid BLOG Update: <%d>", update);
            return -1;
    }

    ret = rdpa_l2_ucast_flow_set(l2_ucast_class, rdpa_flow_key, &l2_flow);
    return __pktRunnerConvertRdpaErr(ret);
}

/*
 *------------------------------------------------------------------------------
 * Function   : runnerL2Ucast_refresh
 * Description: This function is invoked to collect flow statistics
 * Parameters :
 *  flowIdx :  30bit index to refer to a Runner flow
 * Returns    : Total hits on this connection.
 *------------------------------------------------------------------------------
 */
int runnerL2Ucast_refresh(int rdpa_flow_key, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p)
{
    rdpa_stat_t flow_stat;
    int rc;

    rc = rdpa_l2_ucast_flow_stat_get(l2_ucast_class, rdpa_flow_key, &flow_stat);
    if (rc < 0)
    {
//        __logDebug("Could not get flowIdx<%d> stats, rc %d", flowIdx, rc);
        return __pktRunnerConvertRdpaErr(rc);
    }

    *pktsCnt_p = flow_stat.packets; /* cummulative packets */
    *octetsCnt_p = flow_stat.bytes;

    __logDebug( "rdpa_flow_key<%03u> "
                "cumm_pkt_hits<%u> cumm_octet_hits<%llu>\n",
                rdpa_flow_key, *pktsCnt_p, (long long unsigned int)*octetsCnt_p );
    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function   : runnerL2Ucast_refresh_pathstat
 * Description: This function is invoked to refresh path statistics
 * Parameters :
 *  pathIdx : 8bit index to refer to a path
 * Returns    : Total hits on this connection.
 *------------------------------------------------------------------------------
 */
int runnerL2Ucast_refresh_pathstat(int pathIdx, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p)
{
    rdpa_stat_t pathstat;
    int rc;

    rc = rdpa_l2_ucast_pathstat_get(l2_ucast_class, pathIdx, &pathstat);
    if (rc < 0)
    {
        __logError("%s: Could not get pathIdx<%d> stats, rc %d", __FUNCTION__, pathIdx, rc);
        return __pktRunnerConvertRdpaErr(rc);
    }

    *pktsCnt_p = pathstat.packets; /* collect packets */
    *octetsCnt_p = pathstat.bytes;

    __logDebug( "pathIdx<%03u> "
                "pkt_hits<%u> pkt_bytes<%llu>\n",
                pathIdx, *pktsCnt_p, (long long unsigned int)*octetsCnt_p );
    return 0;
}

/*
*******************************************************************************
* Function   : runnerL2Ucast_construct
* Description: Constructs the Runner Protocol layer
*******************************************************************************
*/
int __init runnerL2Ucast_construct(void *idx_p, void *disp_p)
{
    int ret = 0;
    BDMF_MATTR_ALLOC(l2_ucast_attrs, rdpa_l2_ucast_drv());

    ret = rdpa_l2_ucast_get(&l2_ucast_class);
    if (ret)
    {
        ret = rdpa_l2_ucast_flow_idx_pool_ptr_set(l2_ucast_attrs, idx_p);
        if (ret)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "rdpa l2_ucast_class object cannot set rdpa_flow_idx_pool.\n");
            ret = __pktRunnerConvertRdpaErr(ret);
            goto exit;
        }
        ret = rdpa_l2_ucast_flow_disp_pool_ptr_set(l2_ucast_attrs, disp_p);
        if (ret)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "rdpa l2_ucast_class object cannot set flow_disp_pool_ptr.\n");
            ret = __pktRunnerConvertRdpaErr(ret);
            goto exit;
        }
        ret = bdmf_new_and_set(rdpa_l2_ucast_drv(), NULL, l2_ucast_attrs, &l2_ucast_class);
        if (ret)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "rdpa l2_ucast_class object does not exist and can't be created.\n");
            ret = __pktRunnerConvertRdpaErr(ret);
            goto exit;
        }
        l2_ucast_class_created_here = 1;
    }

    bcm_print("Initialized Runner L2 Unicast Layer\n");

exit:
    BDMF_MATTR_FREE(l2_ucast_attrs);

    return ret;
}

/*
*******************************************************************************
* Function   : runnerL2Ucast_destruct
* Description: Destructs the Runner Protocol layer
* WARNING: __exit_refok suppresses warnings from CONFIG_DEBUG_SECTION_MISMATCH
*          This should only be called from __init or __exit functions.
*******************************************************************************
*/
void __ref runnerL2Ucast_destruct(void)
{
    if(l2_ucast_class)
    {
        /* L2 flow deletion will happen when L2 class is destroyed */

        if(l2_ucast_class_created_here)
        {
            bdmf_destroy(l2_ucast_class);
            l2_ucast_class_created_here = 0;
        }
        else
        {
            bdmf_put(l2_ucast_class);
        }
    }
}

