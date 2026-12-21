/***********************************************************************
 *
 *  Copyright (c) 2007  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard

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
 *
 ************************************************************************/

#include <ctype.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "os_defs.h"
#include "genutil_bcmstdlib_s.h"
#include "board.h"
#include "cms_boardioctl.h"
#include "rdpactl_api.h"
#include "tmctl_api.h"
#include "tmctl_plat.h"
#include "tmctl_api_trace.h"
#include "tmctl_ethsw.h"
#if defined(BUILD_DSL)
#include "tmctl_xtm.h"
#endif

#include <bp3_license.h>
#include "user_api.h"
#include "tmctl_bdmf_rdpa.h"
#include "tmctl_api_runner.h"
#include <net/if.h>
#include <linux/ethtool.h>

/*
 * Runner (RDPA) implementations of the traffic management operations that the
 * Linux tc backend replaces: port TM lifecycle, software queue configuration,
 * port/queue shapers, queue drop algorithms, queue statistics and policers.
 *
 * Compiled only when BUILD_TMCTL_TC is unset. When the tc backend is enabled,
 * tmctl_api_tc.c provides these _plat entry points instead, and the remaining
 * operations keep the runner implementation in tmctl_api_runner.c.
 */

/* ----------------------------------------------------------------------------
 * This function initializes the basic TM settings for a port/tcont/llid based
 * on TM capabilities.
 *
 * Note that if the port had already been initialized, all its existing
 * configuration will be deleted before re-initialization.
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p (IN) Port/TCONT/LLID identifier.
 *    cfgFlags (IN) Port TM initialization config flags.
 *                  See bit definitions in tmctl_api.h
 *    numQueues   (IN) Number of queues to be set for TM.
 *
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_portTmInit_plat(tmctl_devType_e devType,
                                  tmctl_if_t*     if_p,
                                  uint32_t        cfgFlags,
                                  int             numQueues)
{
   tmctl_ret_e ret = TMCTL_UNSUPPORTED;

   tmctl_debug("Enter: dev=%s cfgFlags=0x%04x numQueues=%d", ifp_to_name(devType, if_p),
           cfgFlags, numQueues);

    /* No init required for xtm */
    if (devType == TMCTL_DEV_XTM)
        return 0;

   if (is_supported_rdpa_api(devType, if_p))
       return tmctl_RdpaTmInit(devType, if_p, cfgFlags, numQueues);

   tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
           ifp_to_name(devType, if_p), ret);
   return ret;

}  /* End of tmctl_portTmInit() */


/* ----------------------------------------------------------------------------
 * This function un-initializes all TM configurations of a port. This
 * function may be called when the port is down.
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p (IN) Port identifier.
 *
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_portTmUninit_plat(tmctl_devType_e devType,
                                    tmctl_if_t*     if_p)
{
   tmctl_ret_e ret = TMCTL_UNSUPPORTED;

   tmctl_debug("Enter: dev=%s", ifp_to_name(devType, if_p));

    /* No uninit required for xtm */
    if (devType == TMCTL_DEV_XTM)
        return 0;

    if (is_supported_rdpa_api(devType, if_p))
        return tmctl_RdpaTmUninit(devType, if_p);

   tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
           ifp_to_name(devType, if_p), ret);
   return ret;

}  /* End of tmctl_portTmUninit() */


/* ----------------------------------------------------------------------------
 * This function gets the configuration of a software queue. If the
 * configuration is not found, qid in the config structure will be
 * returned as -1.
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p (IN) Port identifier.
 *    queueId (IN) Queue ID must be in the range of [0..maxQueues-1].
 *    qcfg_p (OUT) Structure to receive configuration parameters.
 *
 * Return:
 *    tmctl_return_e enum value.
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_getQueueCfg_plat(tmctl_devType_e   devType,
                                   tmctl_if_t*       if_p,
                                   int               queueId,
                                   tmctl_queueCfg_t* qcfg_p)
{
   tmctl_ret_e ret = TMCTL_UNSUPPORTED;

   tmctl_debug("Enter: dev=%s qid=%d", ifp_to_name(devType, if_p), queueId);


#if defined(BUILD_DSL)
   if(devType == TMCTL_DEV_XTM)
       return tmctl_xtm_getQueueCfg(if_p->xtmIf.ifname, queueId, qcfg_p);
#endif

   if (is_supported_rdpa_api(devType, if_p))
   {
       ret = tmctl_RdpaQueueCfgGet(devType, if_p, queueId, qcfg_p);

       if (is_switch_intf(devType, if_p))
       {
           /* Retrieve Queue Shaper info from Ethernet Switch
            */
           ret = tmctlEthSw_getQueueShaper(if_p->ethIf.ifname,
                   qcfg_p->qid,
                   &(qcfg_p->shaper));
       }
       return ret;
   }

   tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
           ifp_to_name(devType, if_p), ret);
   return ret;

}  /* End of tmctl_getQueueCfg() */

/* ----------------------------------------------------------------------------
 * This function updates the switch port scheduer based on the current queue
 * configuration. Port scheduler is updated only when all the queues are
 * configured in runner.
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p (IN) Port identifier.
 *
 * Return:
 *    tmctl_return_e enum value.
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e ethSw_update_port_sched(tmctl_devType_e devType __attribute__((unused)),
                                    tmctl_if_t  *if_p __attribute__((unused)))
{
#if defined(BCM_DSL_XRDP)
   /* Must only be called for Ethernet Switch LAN Port*/
   tmctl_portQcfg_t portQcfg;
   tmctl_portTmParms_t tmParms;
   tmctl_queueCfg_t* qcfg_p;
   int qidx;
   tmctl_ret_e ret = TMCTL_ERROR;

   if (!is_switch_intf(devType, if_p))
   {
       tmctl_error("not a switch lan port");
       return ret;
   }
   /* get the port tm parameters */
   ret = tmctl_getPortTmParms(devType, if_p, &tmParms);
   if (ret == TMCTL_ERROR)
   {
      tmctl_error("tmctl_getPortTmParms returns error");
      return ret;
   }

   portQcfg.numQueues = 0;

   qcfg_p = &(portQcfg.qcfg[0]);
   for (qidx = 0; qidx < tmParms.maxQueues; qidx++, qcfg_p++)
   {
      ret = tmctl_RdpaQueueCfgGet(devType, if_p, qidx, qcfg_p);
      if (ret == TMCTL_ERROR)
      {
         tmctl_error("tmctl_RdpaQueueCfgGet ERROR for qidx = %d!", qidx);
         return ret;
      }
      else if (ret == TMCTL_SUCCESS)
      {
         portQcfg.numQueues++;
      }
   }

   if (portQcfg.numQueues == tmParms.maxQueues)
   {
      ret = tmctlEthSw_setPortSched(if_p->ethIf.ifname, &portQcfg);
      if (ret == TMCTL_ERROR)
      {
         tmctl_error("tmctlEthSw_setPortSched ERROR!");
         return ret;
      }
   }

   /* Force return success since the "ret" variable may not contain success.
      It can be TMCTL_NOT_FOUND when calling tmctl_RdpaQueueCfgGet earlier
      We bail out for error cases before reaching this point anyway */
   return TMCTL_SUCCESS;
#else
   return TMCTL_ERROR;
#endif
}


int set_min_buf_size(tmctl_queueCfg_t* qcfg_p  __attribute__((unused)),
                     tmctl_devType_e  dev_type  __attribute__((unused)),
                     const tmctl_if_t *if_p  __attribute__((unused)))
{
#if (defined(BCM_PON_XRDP))
    int calculated_min_buff = 1;

    if (SPEED_10000 == tmctl_getIfaceLinkSpeed(dev_type, if_p))
    {
#if !defined(CHIP_6858) 
        calculated_min_buff = 64;
#else
        calculated_min_buff = 16; /* equal to 16 * 512 bytes*/
#endif
    }
if (qcfg_p->minBufs < calculated_min_buff)
    qcfg_p->minBufs = calculated_min_buff;
#endif
   return 0;
}

static tmctl_ret_e validate_sched_mode(tmctl_devType_e   devType,
                                   tmctl_if_t*       if_p,
                                   tmctl_queueCfg_t* qcfg_p)
{
   tmctl_portTmParms_t tmParms;
   tmctl_ret_e ret = TMCTL_SUCCESS;

  /* get the port tm parameters */
   ret = tmctl_getPortTmParms(devType, if_p, &tmParms);
   if (ret)
   {
       tmctl_error("tmctl_getPortTmParms returns error");
       return ret;
   }

   if (((qcfg_p->schedMode == TMCTL_SCHED_SP) &&
           !((tmParms.schedCaps & (TMCTL_SP_CAPABLE | TMCTL_SP_WRR_CAPABLE)))) ||
          ((qcfg_p->schedMode == TMCTL_SCHED_WRR) &&
           !((tmParms.schedCaps & (TMCTL_WRR_CAPABLE | TMCTL_SP_WRR_CAPABLE)))) ||
          ((qcfg_p->schedMode == TMCTL_SCHED_WDRR) &&
           !((tmParms.schedCaps & (TMCTL_WDRR_CAPABLE | TMCTL_SP_WDRR_CAPABLE)))) ||
          ((qcfg_p->schedMode == TMCTL_SCHED_WFQ) &&
           !(tmParms.schedCaps & (TMCTL_WFQ_CAPABLE))))
   {

       tmctl_error("Queue sched mode: %d is not supported, mode configured on port: 0x%x",
                       qcfg_p->schedMode, tmParms.schedCaps);
       ret =  TMCTL_ERROR;

   }
   return ret;
}

/* ----------------------------------------------------------------------------
 * This function configures a software queue for a port. The qeueu ID shall
 * be specified in the configuration parameter structure. If the queue
 * already exists, its configuration will be modified. Otherwise, the queue
 * will be added.
 *
 * Note that for Ethernet port with an external Switch, the new queue
 * configuration may not be applied immediately to the Switch. For instance,
 * SF2 only supports one of the following priority queuing options:
 *
 *    Q0  Q1  Q2  Q3  Q4  Q5  Q6  Q7
 * 1) SP  SP  SP  SP  SP  SP  SP  SP
 * 2) WRR WRR WRR WRR WRR WRR WRR SP
 * 3) WRR WRR WRR WRR WRR WRR SP  SP
 * 4) WRR WRR WRR WRR WRR SP  SP  SP
 * 5) WRR WRR WRR WRR SP  SP  SP  SP
 * 6) WRR WRR WRR WRR WRR WRR WRR WRR
 *
 * This function will commit the new queue configuration to SF2 only when
 * all the queue configurations of the port match one of the priority
 * queuing options supported by the Switch.
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p (IN) Port identifier.
 *    qcfg_p (IN) Queue config parameters.
 *                Notes:
 *                - qid must be in the range of [0..maxQueues-1].
 *                - For 63158 TMCTL_DEV_ETH device type,
 *                  -- the priority of SP queue must be set to qid.
 *                  -- the priority of WRR/WDRR/WFQ queue must be set to 0.
 *
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_setQueueCfg_plat(tmctl_devType_e   devType,
                                   tmctl_if_t*       if_p,
                                   tmctl_queueCfg_t* qcfg_p)
{
   tmctl_ret_e ret = TMCTL_UNSUPPORTED;

   tmctl_debug("Enter: dev=%s qid=%d priority=%d qsize=%d schedMode=%d wt=%d minBufs=%d minRate=%d kbps=%d mbs=%d",
               ifp_to_name(devType,if_p), qcfg_p->qid, qcfg_p->priority, qcfg_p->qsize, qcfg_p->schedMode,
               qcfg_p->weight, qcfg_p->minBufs, qcfg_p->shaper.minRate,
               qcfg_p->shaper.shapingRate, qcfg_p->shaper.shapingBurstSize);

   ret = validate_sched_mode(devType, if_p, qcfg_p);
   if (ret) return ret;

#if defined(BUILD_DSL)
   if(devType == TMCTL_DEV_XTM)
   {
       tmctl_portTmParms_t tmParms;
       tmctl_queueDropAlg_t dropAlg;
       tmctl_ret_e algRet = TMCTL_NOT_FOUND;
       int channelId = 0;

       memset(&dropAlg, 0, sizeof(tmctl_queueDropAlg_t));

       /* Try to get current drop algorithm before removing the queue.
        * First check if queue exists by getting channel ID, then get drop alg.
        * If queue doesn't exist, we skip getting drop algorithm silently. */
       ret = tmctl_xtm_getTxChannelByQid(if_p->xtmIf.ifname, qcfg_p->qid, &channelId);
       if (ret == TMCTL_SUCCESS)
       {
           algRet = tmctl_RdpaGetQueueDropAlg(devType, if_p, channelId, &dropAlg);
       }

       /* To let XTM queue shaper config work, remove the XTM queue first before adding it. */
       ret = tmctl_xtm_remQueueCfg(if_p->xtmIf.ifname, qcfg_p->qid);
       /* TMCTL_NOT_FOUND is acceptable (queue doesn't exist), only TMCTL_ERROR is fatal */
       if (ret == TMCTL_ERROR)
       {
           tmctl_error("tmctl_xtm_remQueueCfg ERROR! ret=%d", ret);
           return ret;
       }
       
       ret = tmctl_xtm_setQueueCfg(if_p->xtmIf.ifname, &tmParms, qcfg_p);
       if (ret == TMCTL_ERROR)
       {
           tmctl_error("tmctl_xtm_setQueueCfg ERROR! ret=%d", ret);
           return ret;
       }

       /* Restore drop algorithm only if it was successfully retrieved */
       if (algRet == TMCTL_SUCCESS)
       {
           ret = tmctl_setQueueDropAlg_plat(devType, if_p, qcfg_p->qid, &dropAlg);
           if (ret == TMCTL_ERROR)
           {
               tmctl_error("tmctl_setQueueDropAlg_plat ERROR! ret=%d", ret);
               return ret;
           }
       }

       return TMCTL_SUCCESS;
   }
#endif

   ret = set_min_buf_size(qcfg_p, devType, if_p);
   if (ret != TMCTL_SUCCESS)
       return ret;

   if (is_supported_rdpa_api(devType, if_p))
   {
       if (is_switch_intf(devType, if_p))
       {
           /* Set Queue Shaper info in Ethernet Switch */
           ret = tmctlEthSw_setQueueShaper(if_p->ethIf.ifname,
                   qcfg_p->qid,
                   &(qcfg_p->shaper));
           /* Runner does not perform shaping towards switch */
           memset(&(qcfg_p->shaper), 0, sizeof(qcfg_p->shaper));
       }
       /* Intentionally RDPA is called after switch, to wipe-out shaper config */
       ret = tmctl_RdpaTmQueueSet(devType, if_p, qcfg_p);
       /* Update port scheduler if needed */
       if (is_switch_intf(devType, if_p))
           ret = ethSw_update_port_sched(devType, if_p);
       /* always set port queue states so enet driver know which ones are enabled */
       if (devType == TMCTL_DEV_ETH)
               tmctlEthSw_setQueueState(if_p->ethIf.ifname, qcfg_p->qid, 1 /*enable*/);
       tmctl_debug("Exit: %d", ret);
       return ret;
   }

   tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
           ifp_to_name(devType, if_p), ret);
   return TMCTL_ERROR;
}  /* End of tmctl_setQueueCfg() */


/* ----------------------------------------------------------------------------
 * This function deletes a software queue from a port.
 *
 * Note that for Ethernet port with an external Switch, the corresponding
 * Switch queue will not be deleted.
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p (IN) Port identifier.
 *    queueId (IN) The queue ID.
 *
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_delQueueCfg_plat(tmctl_devType_e devType,
                                   tmctl_if_t*     if_p,
                                   int             queueId)
{
   tmctl_ret_e ret = TMCTL_UNSUPPORTED;

   tmctl_debug("Enter: dev=%s qid=%d", ifp_to_name(devType, if_p),  queueId);

#if defined(BUILD_DSL)
   if (devType == TMCTL_DEV_XTM)
       return tmctl_xtm_remQueueCfg(if_p->xtmIf.ifname, queueId);
#endif

   if (is_supported_rdpa_api(devType, if_p))
   {
       ret = tmctl_RdpaTmQueueDel(devType, if_p, queueId);
       if (is_switch_intf(devType, if_p))
       {
           tmctl_shaper_t shaper;
           /* Disable Eth Switch queue shaper */
           memset(&shaper, 0, sizeof(tmctl_shaper_t));

           ret = tmctlEthSw_setQueueShaper(if_p->ethIf.ifname, queueId, &shaper);
       }

       if (devType == TMCTL_DEV_ETH)
           tmctlEthSw_setQueueState(if_p->ethIf.ifname, queueId, 0 /*enable*/);
       return ret;
   }

   tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
           ifp_to_name(devType, if_p), ret);
   return ret;

}  /* End of tmctl_delQueueCfg() */


/* ----------------------------------------------------------------------------
 * This function gets the port shaper configuration.
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p (IN) Port identifier.
 *    shaper_p (OUT) The shaper parameters.
 *
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_getPortShaper_plat(tmctl_devType_e devType,
                                     tmctl_if_t*     if_p,
                                     tmctl_shaper_t* shaper_p)
{
   tmctl_ret_e ret = TMCTL_UNSUPPORTED;

   tmctl_debug("Enter: dev=%s", ifp_to_name(devType, if_p));

#if defined(BUILD_DSL)
   if(devType == TMCTL_DEV_XTM)
   {
      return tmctl_xtm_getPortShaper(if_p->xtmIf.ifname, shaper_p);
   }
#endif

    if (is_supported_rdpa_api(devType, if_p))
    {
        if (is_switch_intf(devType, if_p))
            return tmctlEthSw_getPortShaper(if_p->ethIf.ifname, shaper_p);
        return tmctl_RdpaGetPortShaper(devType, if_p, shaper_p);
    }
    tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
            ifp_to_name(devType, if_p), ret);
   return ret;

}  /* End of tmctl_getPortShaper() */


/* ----------------------------------------------------------------------------
 * This function configures the port shaper for shaping rate, shaping burst
 * size and minimum rate. If port shaping is to be done by the external
 * Switch, the corresponding Switch port shaper will be configured.
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p (IN) Port identifier.
 *    shaper_p (IN) The shaper parameters.
 *
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_setPortShaper_plat(tmctl_devType_e devType,
        tmctl_if_t*     if_p,
        tmctl_shaper_t* shaper_p)
{
    tmctl_ret_e ret = TMCTL_UNSUPPORTED;

    tmctl_debug("Enter: dev=%s portKbps=%d portMbs=%d", ifp_to_name(devType, if_p),
            shaper_p->shapingRate, shaper_p->shapingBurstSize);

#if defined(BUILD_DSL)
    if(devType == TMCTL_DEV_XTM)
        return tmctl_xtm_setPortShaper(if_p->xtmIf.ifname, shaper_p);
#endif

    if (is_supported_rdpa_api(devType, if_p))
    {
        if (is_switch_intf(devType, if_p))
            return tmctlEthSw_setPortShaper(if_p->ethIf.ifname, shaper_p);
        return tmctl_RdpaSetPortShaper(devType, if_p, shaper_p);
    }
    tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
            ifp_to_name(devType, if_p), ret);
   return ret;

}  /* End of tmctl_setPortShaper() */

/* ----------------------------------------------------------------------------
 * This function gets the drop algorithm of a queue.
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p (IN) Port identifier.
 *    queueId (IN) Queue ID.
 *    dropAlg_p (OUT) The drop algorithm configuration.
 *
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_getQueueDropAlg_plat(tmctl_devType_e       devType __attribute__((unused)),
                                       tmctl_if_t*           if_p __attribute__((unused)),
                                       int                   queueId __attribute__((unused)),
                                       tmctl_queueDropAlg_t* dropAlg_p __attribute__((unused)))
{
   tmctl_ret_e ret = TMCTL_UNSUPPORTED;

   tmctl_debug("Enter: dev=%s qid=%d", ifp_to_name(devType, if_p), queueId);

#if defined(BUILD_DSL)
   if(devType == TMCTL_DEV_XTM)
   {
      int channelId = 0;
      ret = tmctl_xtm_getTxChannelByQid(ifp_to_name(devType, if_p), queueId, &channelId);
      if (ret == TMCTL_ERROR)
      {
         tmctl_error("tmctl_xtm_getTxChannelByQid returns error");
         return ret;
      }
      return tmctl_RdpaGetQueueDropAlg(devType, if_p, channelId, dropAlg_p);
   }
#endif

   if (is_supported_rdpa_api(devType, if_p))
          return tmctl_RdpaGetQueueDropAlg(devType, if_p, queueId, dropAlg_p);

   tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
                      ifp_to_name(devType, if_p), ret);
   return ret;
}  /* End of tmctl_getQueueDropAlg() */


/* ----------------------------------------------------------------------------
 * This function sets the drop algorithm of a queue.
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p (IN) Port identifier.
 *    queueId (IN) Queue ID.
 *    dropAlg_p (IN) The drop algorithm configuration.
 *
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_setQueueDropAlg_plat(tmctl_devType_e          devType,
                                       tmctl_if_t*              if_p,
                                       int                      queueId,
                                       tmctl_queueDropAlg_t* dropAlg_p)
{

   tmctl_ret_e ret = TMCTL_UNSUPPORTED;

#if defined(BUILD_DSL)
   tmctl_debug("Enter: dev=%s qid=%d dropAlgorithm=%d "
               ifp_to_name(devType, if_p), queueId, dropAlg_p->dropAlgorithm);

   if(devType == TMCTL_DEV_XTM)
   {
      int channelId = 0;
      ret = tmctl_xtm_getTxChannelByQid(ifp_to_name(devType, if_p), queueId, &channelId);
      if (ret == TMCTL_ERROR)
      {
         tmctl_error("tmctl_xtm_getTxChannelByQid returns error");
         return ret;
      }
      
      return tmctl_RdpaSetQueueDropAlg(devType, if_p, channelId, dropAlg_p);
   }
#endif

   if(((dropAlg_p->dropAlgorithm == TMCTL_DROP_CODEL) || (dropAlg_p->dropAlgorithm == TMCTL_DROP_PI2)) &&  !bcm_license_check(BP3_FEATURE_AQM))
   {
      tmctl_error("No license for AQM feature");
      return TMCTL_ERROR;
   }

   if (is_supported_rdpa_api(devType, if_p))
       return tmctl_RdpaSetQueueDropAlg(devType, if_p, queueId, dropAlg_p);

   tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
                  ifp_to_name(devType, if_p), ret);

   return ret;

}  /* End of tmctl_setQueueDropAlg() */

/* ----------------------------------------------------------------------------
 * This function gets the statistics of a queue.
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p (IN) Port identifier.
 *    queueId (IN) Queue ID.
 *    stats_p (OUT) The queue stats.
 *
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_getQueueStats_plat(tmctl_devType_e     devType,
                                     tmctl_if_t*         if_p,
                                     int                 queueId,
                                     tmctl_queueStats_t* stats_p)
{
    tmctl_ret_e ret = TMCTL_UNSUPPORTED;

    tmctl_debug("Enter: dev=%s qi=%d", ifp_to_name(devType, if_p), queueId);

#if defined(BUILD_DSL)
    if(devType == TMCTL_DEV_XTM)
    {
        int channelId = 0;
        ret = tmctl_xtm_getTxChannelByQid(ifp_to_name(devType, if_p), queueId, &channelId);
        if (ret == TMCTL_ERROR)
        {
            tmctl_error("tmctl_xtm_getTxChannelByQid returns error");
            return ret;
        }
        return tmctl_RdpaGetQueueStats(devType, if_p, channelId, stats_p);
    }
#endif
    if (is_supported_rdpa_api(devType, if_p))
        return tmctl_RdpaGetQueueStats(devType, if_p, queueId, stats_p);
    tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
            ifp_to_name(devType, if_p), ret);
    return ret;

}  /* End of tmctl_getQueueStats() */


/* ----------------------------------------------------------------------------
 * This function gets port TM parameters (capabilities).
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p (IN) Port identifier.
 *    tmParms_p (OUT) Structure to return port TM parameters.
 *
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_getPortTmParms_plat(tmctl_devType_e      devType,
                                      tmctl_if_t*          if_p,
                                      tmctl_portTmParms_t* tmParms_p)
{
   tmctl_ret_e ret = TMCTL_UNSUPPORTED;

   tmctl_debug("Enter: dev=%s", ifp_to_name(devType, if_p));

#if defined(BUILD_DSL)
   if(devType == TMCTL_DEV_XTM)
      return  tmctl_xtm_getTmParms(if_p->xtmIf.ifname, tmParms_p);
#endif

    if (is_supported_rdpa_api(devType, if_p))
    {
        if (is_switch_intf(devType, if_p))
            return tmctlEthSw_getPortTmParms(if_p->ethIf.ifname, tmParms_p);
        return tmctl_RdpaGetPortTmParms(devType, if_p, tmParms_p);
    }
    tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
            ifp_to_name(devType, if_p), ret);
    return ret;
}  /* End of tmctl_getPortTmParms() */

/* ----------------------------------------------------------------------------
 * This function sets the size of a queue.
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p    (IN) Port identifier.
 *    queueId (IN) Queue ID.
 *    size    (IN) The drop threshold configuration.
 *
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_setQueueSize_plat(tmctl_devType_e          devType,
                                    tmctl_if_t*        if_p,
                                    int                queueId,
                                    int                size)
{
   tmctl_ret_e ret = TMCTL_UNSUPPORTED;
#if defined(BUILD_DSL)
   if(devType == TMCTL_DEV_XTM)
      return tmctl_xtm_setQueueSize(size);
#endif   //BUILD_DSL

   if (is_supported_rdpa_api(devType, if_p))
   {
       /* Set the queue size in runner for Ethernet switch LAN ports as well */
       return  tmctl_RdpaSetQueueSize(devType, if_p, queueId, size);
   }
   tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
                   ifp_to_name(devType, if_p), ret);
   return ret;

}  /* End of tmctl_setQueueSize() */

/* ----------------------------------------------------------------------------
 * This function sets shaper of a queue.
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p    (IN) Port identifier.
 *    queueId (IN) Queue ID.
 *    shaper  (IN) Queue Shaper configuration
 *
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_setQueueShaper_plat(tmctl_devType_e          devType,
                                      tmctl_if_t*        if_p,
                                      int                queueId,
                                      tmctl_shaper_t     *shaper_p)
{
    tmctl_ret_e ret = TMCTL_UNSUPPORTED;

    if (devType == TMCTL_DEV_XTM)
        return TMCTL_UNSUPPORTED;

    if (is_supported_rdpa_api(devType, if_p))
    {
        if (!is_switch_intf(devType, if_p))
            return  tmctl_RdpaSetQueueShaper(devType, if_p, queueId, shaper_p);
        tmctl_error("swich interface is not supported, dev=%s, ret%d",
            ifp_to_name(devType, if_p), ret);
    }
    else
        tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
            ifp_to_name(devType, if_p), ret);

   return ret;
}  /* End of tmctl_setQueueShaper() */

/* ----------------------------------------------------------------------------
 * This function create shaper for queues
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p    (IN) Port identifier.
 *    shaper  (IN) Queue Shaper configuration
 *    shaper_obj  (OUT) pointer to shaper object
 *
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_CreateShaper_plat(tmctl_devType_e          devType,
                                      tmctl_if_t*        if_p,
                                      tmctl_shaper_t     *shaper_p,
                                      uint64_t *shaper_obj)
{
    tmctl_ret_e ret = TMCTL_UNSUPPORTED;

    if (devType == TMCTL_DEV_XTM)
        return TMCTL_UNSUPPORTED;

    if (is_supported_rdpa_api(devType, if_p))
    {
        if (!is_switch_intf(devType, if_p))
            return  tmctl_RdpaCreateShaper(devType, if_p, shaper_p, shaper_obj);
        tmctl_error("swich interface is not supported, dev=%s, ret%d",
            ifp_to_name(devType, if_p), ret);
    }
    else
        tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
            ifp_to_name(devType, if_p), ret);

   return ret;
}

/* ----------------------------------------------------------------------------
 * This function delete shaper for queues
 *
 * Parameters:
 *    shaper_obj  (IN) pointer to shaper object
 *
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_DeleteShaper_plat(uint64_t shaper_obj)
{
    return tmctl_RdpaDeleteShaper(shaper_obj);
}

/* ----------------------------------------------------------------------------
 * This function set subset shaper for queues
 *
 * Parameters:
 *    devType (IN) tmctl device type.
 *    if_p    (IN) Port identifier.
 *    queueId (IN) queue to use
 *    shaper_obj (IN) shaper object created - NULL to delete shaper from queue
 * 
 * Return:
 *    tmctl_ret_e enum value
 * ----------------------------------------------------------------------------
 */
tmctl_ret_e tmctl_SetShaperQueue_plat(tmctl_devType_e    devType,
                                     tmctl_if_t*        if_p,
                                     int queueId,
                                     uint64_t shaper_obj)
{
    tmctl_ret_e ret = TMCTL_UNSUPPORTED;

    if (devType == TMCTL_DEV_XTM)
        return TMCTL_UNSUPPORTED;

    if (is_supported_rdpa_api(devType, if_p))
    {
        if (!is_switch_intf(devType, if_p))
            return  tmctl_RdpaSetShaperQueue(devType, if_p, queueId, shaper_obj);
        tmctl_error("swich interface is not supported, dev=%s, ret%d",
            ifp_to_name(devType, if_p), ret);
    }
    else
        tmctl_error("is_supported_rdpa_api returns error, dev=%s, ret%d",
            ifp_to_name(devType, if_p), ret);

   return ret;
}

tmctl_ret_e tmctl_createPolicer_plat(tmctl_policer_t *policer_p)
{
    tmctl_ret_e ret = TMCTL_UNSUPPORTED;
#if defined(POLICER_SUPPORT)
    ret = tmctl_RdpaCreatePolicer(policer_p);
#endif
    return ret;
}  /* End of tmctl_createPolicer_plat() */

tmctl_ret_e tmctl_modifyPolicer_plat(tmctl_policer_t *policer_p)
{
    tmctl_ret_e ret = TMCTL_UNSUPPORTED;
#if defined(POLICER_SUPPORT)
		ret = tmctl_RdpaModifyPolicer(policer_p);
#endif
    return ret;
}  /* End of tmctl_modifyPolicer_plat() */

tmctl_ret_e tmctl_deletePolicer_plat(int policerId)
{
    tmctl_ret_e ret = TMCTL_UNSUPPORTED;
#if defined(POLICER_SUPPORT)
    ret = tmctl_RdpaDeletePolicer(policerId);
#endif
    return ret;
}    /* End of tmctl_deletePolicer_plat() */

void tmctl_getPortTmState_plat(tmctl_devType_e devType __attribute__((unused)),
                               tmctl_if_t*     if_p __attribute__((unused)),
                               BOOL            *state __attribute__((unused)))
{
    *state = FALSE;
#if defined(BCM_PON_XRDP) || defined(BCM_DSL_XRDP)
     tmctl_RdpaGetPortTmState(devType, if_p, state);
#endif
}

void tmctl_getDevTypeByIfName_plat(tmctl_devType_e *devType, 
                                   char **oifname,
                                   const char *ifname)
{
    rdpactl_get_dev_type_by_ifname(devType, oifname, ifname);
}
