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
* File Name  : ptkrunner_host.c
*
* Description: Management of Host MAC Addresses
*
*******************************************************************************
*/

#include "pktrunner_arch.h"

#include "pktrunner_proto.h"
#include "pktrunner_ucast.h"
#include "pktrunner_l2_ucast.h"
#include "pktrunner_mcast.h"
#include "pktrunner_host_common.h"

/*******************************************************************************
 *
 * Forward Declarations
 *
 *******************************************************************************/

int fhwPktRunnerDeactivate(uint32_t pktRunner_Key, uint32_t *pktsCnt_p,
                           uint64_t *octetsCnt_p, struct blog_t *blog_p);
int fhwPktRunnerUpdate(BlogUpdate_t update, uint32_t pktRunner_Key, Blog_t *blog_p);

/*******************************************************************************
 *
 * Global Variables and Definitions
 *
 *******************************************************************************/


extern bdmf_object_handle ucast_class;
extern bdmf_object_handle system_obj;

/*******************************************************************************
 *
 * Local Functions
 *
 *******************************************************************************/

static int runnerUcast_fc_accel_mode_set( uint32_t accel_mode )
{
    int ret;
    rdpa_fc_global_cfg_t    rdpa_fc_global_cfg;

    ret = rdpa_ucast_fc_global_cfg_get(ucast_class, &rdpa_fc_global_cfg);

    if (ret == 0)
    {
        rdpa_fc_global_cfg.fc_accel_mode = (uint8_t) accel_mode;
        ret = rdpa_ucast_fc_global_cfg_set(ucast_class, &rdpa_fc_global_cfg);
    }

    return ret;
}

static int runnerUcast_fc_tcp_ack_mflows_set( uint32_t enable )
{
    int ret;
    rdpa_fc_global_cfg_t    rdpa_fc_global_cfg;

    ret = rdpa_ucast_fc_global_cfg_get(ucast_class, &rdpa_fc_global_cfg);

    if (ret == 0)
    {
        rdpa_fc_global_cfg.fc_tcp_ack_mflows = (uint8_t) enable;
        ret = rdpa_ucast_fc_global_cfg_set(ucast_class, &rdpa_fc_global_cfg);
    }

    return ret;
}

static int runnerUcast_fc_tos_mflows_set( uint32_t enable )
{
    int ret;
    rdpa_fc_global_cfg_t    rdpa_fc_global_cfg;

    ret = rdpa_ucast_fc_global_cfg_get(ucast_class, &rdpa_fc_global_cfg);

    if (ret == 0)
    {
        rdpa_fc_global_cfg.fc_tos_mflows = (uint8_t) enable;
        ret = rdpa_ucast_fc_global_cfg_set(ucast_class, &rdpa_fc_global_cfg);
    }

    return ret;
}


int __init runnerHost_construct(void)
{
    rdpa_system_get(&system_obj);
#if defined(CONFIG_BCM_CSO)
    pktrunner_host_common_construct();
#endif

    /* bind to acceleration mode function hook used by blog/flow_cache */
    blog_accel_mode_set_fn = (blog_accel_mode_set_t) runnerUcast_fc_accel_mode_set;
    blog_tcp_ack_mflows_set_fn = (blog_tcp_ack_mflows_set_t) runnerUcast_fc_tcp_ack_mflows_set;
    blog_tos_mflows_set_fn = (blog_tos_mflows_set_t) runnerUcast_fc_tos_mflows_set;

    /* Set the Runner acceleration mode to be in sync with blog/flow cache */
    runnerUcast_fc_accel_mode_set( blog_support_get_accel_mode() );

    /* Set the Runner TCP ack priority flow to be in sync with blog/flow cache */
    runnerUcast_fc_tcp_ack_mflows_set( blog_support_get_tcp_ack_mflows() );
    runnerUcast_fc_tos_mflows_set( blog_support_get_tos_mflows() );

    bcm_print("Initialized Runner Host Layer\n");

    return 0;
}

void __exit runnerHost_destruct(void)
{
#if defined(CONFIG_BCM_CSO)
    pktrunner_host_common_destruct();
#endif
    bdmf_put(system_obj);
    blog_accel_mode_set_fn = (blog_accel_mode_set_t) NULL;
    blog_tcp_ack_mflows_set_fn = (blog_tcp_ack_mflows_set_t) NULL;
    blog_tos_mflows_set_fn = (blog_tos_mflows_set_t) NULL;
}

/*
 *------------------------------------------------------------------------------
 * Function   : fhwPktRunnerRefresh
 * Description: This function is invoked to collect flow statistics
 * Parameters :
 *  tuple : 16bit index to refer to a Runner flow
 * Returns    : Total hits on this connection.
 *------------------------------------------------------------------------------
 */
int fhwPktRunnerRefresh(uint32_t pktRunner_Key, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p)
{
    int flowIdx = __pktRunnerFlowIdx(pktRunner_Key);
    e_PKTRNR_FLOW_TYPE flowType = __pktRunnerFlowType(pktRunner_Key);
    uint32_t accel = __pktRunnerAccelIdx(pktRunner_Key);
    int rc = -1;

    rdpa_stat_t rawStat;
    rdpa_stat_t resetStat;

    if (flowIdx < 0 || flowIdx >= PKTRUNNER_DATA(accel).max_flow_idxs)
        return rc;

    switch (flowType)
    {
        case PKTRNR_FLOW_TYPE_L3:
            rc = runnerUcast_refresh(PKTRUNNER_RDPA_KEY(accel, flowIdx), &rawStat.packets, &rawStat.bytes);
            break;
        case PKTRNR_FLOW_TYPE_L2:
            rc = runnerL2Ucast_refresh(PKTRUNNER_RDPA_KEY(accel, flowIdx), &rawStat.packets, &rawStat.bytes);
            break;
#if defined(CC_PKTRUNNER_MCAST)
        case PKTRNR_FLOW_TYPE_MC:
            rc = runnerMcast_refresh(PKTRUNNER_RDPA_KEY(accel, flowIdx), &rawStat.packets, &rawStat.bytes);
            break;
#endif
        default:
            break;
    }
    if (rc < 0)
    {
        __logError("Could not get pktRunner_Key <0x%x> flow <%u:%u> rdpa_key<%u> stats, rc %d", pktRunner_Key, flowType, flowIdx, PKTRUNNER_RDPA_KEY(accel, flowIdx), rc);

        __pktRunnerIncErr(accel, flowType);
        return rc;
    }

    resetStat = PKTRUNNER_STATS(accel, flowIdx);

    *pktsCnt_p = rawStat.packets-resetStat.packets;
    *octetsCnt_p = subtract_uint36(rawStat.bytes,resetStat.bytes);

    return 0;
}

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
/*
 *------------------------------------------------------------------------------
 * Function   : fhwPktRunnerRefreshLagStat
 * Description: This function is invoked to collect LAG hash statistics
 * Parameters :
 * hashIdx    : 8 bit index to refer to a LAG hash
 * Returns    : Total TX bytes on this hash index.
 *------------------------------------------------------------------------------
 */
int fhwPktRunnerRefreshLagStat(uint32_t hashIdx, uint64_t *txBytes_p)
{
    int rc;
    uint64_t tx_bytes = 0;

    rc = rdpa_lag_hash_stat_get(hashIdx, &tx_bytes);
    if (rc < 0)
    {
        __logError("Could not get LAG hashIdx<%u> stats, rc %d", hashIdx, rc);
        return rc;
    }

    *txBytes_p = tx_bytes;

    return 0;
}
#else
int fhwPktRunnerRefreshLagStat(uint32_t hashIdx, uint64_t *txBytes_p);
int fhwPktRunnerRefreshLagStat(uint32_t hashIdx, uint64_t *txBytes_p)
{
    return 0;
}
#endif /* CONFIG_DYNAMIC_LB_LAG_SUPPORT */

/*
 *------------------------------------------------------------------------------
 * Function   : fhwPktRunnerRefreshPathStat
 * Description: This function is invoked to collect path statistics
 * Parameters :
 *  pathIdx : 16bit index to refer to a Runner path
 * Returns    : Total hits on this connection.
 *------------------------------------------------------------------------------
 */
int fhwPktRunnerRefreshPathStat(uint8_t pathIdx, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p);
int fhwPktRunnerRefreshPathStat(uint8_t pathIdx, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p)
{
    int rc;
    rdpa_stat_t rawStat;

    rc = runnerL2Ucast_refresh_pathstat(pathIdx, &rawStat.packets, &rawStat.bytes);
    if (rc < 0)
    {
        __logError("Could not get pathIdx<%d> stats, rc %d", pathIdx, rc);
        return rc;
    }

    *pktsCnt_p = rawStat.packets;
    *octetsCnt_p = rawStat.bytes;

    return 0;
}


/*
 *------------------------------------------------------------------------------
 * Function   : fhwPktRunnerDeactivate
 * Description: This function is invoked when a Runner flow needs to be
 *              deactivated.
 * Parameters :
 *  tuple     : 16bit index to refer to a flow in HW
 *  blog_p    : pointer to a blog object (for multicast only)
 * Returns    : Remaining number of active ports (for multicast only)
 *------------------------------------------------------------------------------
 */
int fhwPktRunnerDeactivate(uint32_t pktRunner_Key, uint32_t *pktsCnt_p,
                                  uint64_t *octetsCnt_p, struct blog_t *blog_p)
{
    int rc = -1;
    int flowIdx = __pktRunnerFlowIdx(pktRunner_Key);
    e_PKTRNR_FLOW_TYPE flowType = __pktRunnerFlowType(pktRunner_Key);
    uint32_t accel = __pktRunnerAccelIdx(pktRunner_Key);

    __debug("\n::: runnerDeactivate :::\n\n");
    __dumpBlog(blog_p);

    /* Fetch last hit count */
    rc = fhwPktRunnerRefresh(pktRunner_Key, pktsCnt_p, octetsCnt_p);
    if (!rc)
    {
        switch (flowType)
        {
            case PKTRNR_FLOW_TYPE_L3:
                rc = runnerUcast_deactivate(PKTRUNNER_RDPA_KEY(accel, flowIdx), PKTRUNNER_CMDLIST_PTR(accel, flowIdx));
                if(!rc)
                {
                    PKTRUNNER_CMDLIST_PTR(accel, flowIdx) = NULL;
                }
                break;
            case PKTRNR_FLOW_TYPE_L2:
                rc = runnerL2Ucast_deactivate(PKTRUNNER_RDPA_KEY(accel, flowIdx), PKTRUNNER_CMDLIST_PTR(accel, flowIdx));
                break;
#if defined(CC_PKTRUNNER_MCAST)
            case PKTRNR_FLOW_TYPE_MC:
                rc = runnerMcast_deactivate(blog_p, PKTRUNNER_RDPA_KEY(accel, flowIdx));
                break;
#endif
            default:
                break;
        }
    }

    if(rc < 0) /* Explicitly check for -ve return; +ve return is pending client for mcast */
    {
        __pktRunnerIncErr(accel, flowType);
        goto abort_deactivate;
    }

    __pktRunnerClearRstStats(pktRunner_Key);
    PKTRUNNER_STATE(accel).deactivates++;
    PKTRUNNER_STATE(accel).active--;
    if(blog_p->rx.multicast)
    {
        PKTRUNNER_STATE(accel).mcast_active--;
    }
    else
    {
        PKTRUNNER_STATE(accel).ucast_active--;
    }
    if (idx_pool_return_index(&PKTRUNNER_DATA(accel).idx_pool, flowIdx) < 0)
    {
        __logInfo("Failed to free pkt runner index <%d:%d> for rdpa_key<%u>",
                  accel,flowIdx,PKTRUNNER_RDPA_KEY(accel, flowIdx));

        __pktRunnerIncErr(accel, flowType);
        goto abort_deactivate;
    }
    PKTRUNNER_RDPA_KEY(accel, flowIdx) = FHW_TUPLE_INVALID;
    __pktRunnerFlowTypeSet(&PKTRUNNER_DATA(accel), flowIdx, PKTRNR_FLOW_TYPE_INV);

    __logDebug("::: runnerDeactivate flow<%u:%u> hits<%u> bytes<%llu> cumm_deactivates<%u> :::\n",
               flowType, flowIdx, *pktsCnt_p, *octetsCnt_p, PKTRUNNER_STATE(accel).deactivates);

    return rc;

abort_deactivate:
    PKTRUNNER_STATE(accel).failures++;

    return rc;
}

/*
 *------------------------------------------------------------------------------
 * Function   : fhwPktRunnerUpdate
 * Description: This function is invoked when a Runner flow needs to be
 *              updated.
 * Parameters :
 *  blog_p    : pointer to a blog object
 *  tuple     : 16bit index to refer to a flow in HW
 * Returns    : 0 on success.
 *------------------------------------------------------------------------------
 */
int fhwPktRunnerUpdate(BlogUpdate_t update, uint32_t pktRunner_Key, Blog_t *blog_p)
{
    int flowIdx = __pktRunnerFlowIdx(pktRunner_Key);
    e_PKTRNR_FLOW_TYPE flowType = __pktRunnerFlowType(pktRunner_Key);
    uint32_t accel = __pktRunnerAccelIdx(pktRunner_Key);
    int rc = -1;

    switch (flowType)
    {
        case PKTRNR_FLOW_TYPE_L3:
            rc = runnerUcast_update(update, PKTRUNNER_RDPA_KEY(accel, flowIdx), blog_p);
            break;
        case PKTRNR_FLOW_TYPE_L2:
            rc = runnerL2Ucast_update(update, PKTRUNNER_RDPA_KEY(accel, flowIdx), blog_p);
            break;
#if defined(CC_PKTRUNNER_MCAST)
        case PKTRNR_FLOW_TYPE_MC:
            rc = runnerMcast_update(update, PKTRUNNER_RDPA_KEY(accel, flowIdx), blog_p);
            break;
#endif
        default:
            break;
    }

    if (rc)
    {
        __pktRunnerIncErr(accel, flowType);
    }

    return rc;
}
