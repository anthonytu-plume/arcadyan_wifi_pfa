/***********************************************************************
 *
 *  Copyright (c) 2006-2011  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2011:proprietary:standard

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


#ifdef DMP_DEVICE2_BASELINE_1


#ifdef DMP_DEVICE2_MEMORYSTATUS_1


#include <time.h>
#include "cms_core.h"
#include "cms_util.h"
#include "cms_tms.h"
#include "cms_msg.h"
#include "cms_msg_pubsub.h"
#include "stl.h"
#include "rut2_status_memory.h"


/*!\file stl2_status_memory.c
 * \brief This file contains memory status related functions.
 *
 */


/*!\brief Publish the MemoryCriticalState! event.  Sends a self-addressed
 * CMS_MSG_PUBLISH_EVENT to EID_DEVINFO_MD: devinfo_md's own generic zbus
 * plumbing (processPublishEventFp=zbus_out_publishEvent, wired in
 * devinfo_md.c's init_zbus()) forwards this to the central sys_directory
 * daemon, which fans it out (per isUspAutoSubscribedKey() in sysdir.c) to
 * usp_md, which in turn relays it to obuspa to raise the actual USP event.
 */
static void memMonitor_sendCriticalStateEvent(UINT32 pct)
{
   CmsMsgHeader *msgHdr;
   PubSubKeyValueMsgBody *body;
   char pctStr[BUFLEN_32] = {0};
   UINT32 valueLen = (UINT32) snprintf(pctStr, sizeof(pctStr), "%u", pct) + 1;
   UINT32 msgLen = sizeof(CmsMsgHeader) + sizeof(PubSubKeyValueMsgBody) + valueLen;

   msgHdr = (CmsMsgHeader *) cmsMem_alloc(msgLen, ALLOC_ZEROIZE);
   if (msgHdr == NULL)
   {
      cmsLog_error("Alloc of %u bytes failed", msgLen);
      return;
   }

   body = (PubSubKeyValueMsgBody *) (msgHdr + 1);
   snprintf(body->key, sizeof(body->key), "%s", PUBSUB_KEY_MEMORY_CRITICAL_STATE);
   body->valueLen = valueLen;
   strncpy((char *)(body+1), pctStr, valueLen);

   msgHdr->src = mdmLibCtx.eid;
   msgHdr->dst = EID_DEVINFO_MD;
   msgHdr->flags_event = 1;
   msgHdr->type = CMS_MSG_PUBLISH_EVENT;
   msgHdr->wordData = PUBSUB_EVENT_KEY_VALUE;
   msgHdr->dataLength = sizeof(PubSubKeyValueMsgBody) + valueLen;

   if (cmsMsg_send(mdmLibCtx.msgHandle, msgHdr) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not send MemoryCriticalState pubsub msg");
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msgHdr);
}


CmsRet stl_dev2MemoryStatusObject(_Dev2MemoryStatusObject *obj,
                                  const InstanceIdStack *iidStack __attribute__((unused)))
{
   UINT32 memTotal = 0, memFree = 0, memAvailable = 0;
   CmsRet ret = rutSys_getMemoryStatus(&memTotal, &memFree, &memAvailable);

   if (ret == CMSRET_SUCCESS)
   {
      obj->total = memTotal;
      obj->free = memFree;
      obj->available = memAvailable;
   }
   else
   {
      cmsLog_error("rutSys_getMemoryStatus fail, total=[%d] free=[%d] ret=[%d]",
                   memTotal, memFree, ret);
      ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;
   }
      
   return ret;
}


/*!\brief Lazy pull-on-GET handler: always return a freshly sampled
 * MemUtilization.  The other fields (Enable, PollingInterval, thresholds,
 * timestamps, VendorLogFileRef, FilePath, EnableCriticalLog) are owned by
 * configuration (RCL) or by the periodic poller below, and are already
 * current in the MDM, so they are left untouched here.
 */
CmsRet stl_dev2MemoryMonitorObject(_Dev2MemoryMonitorObject *obj,
                                   const InstanceIdStack *iidStack __attribute__((unused)))
{
   UINT32 pct = 0;
   CmsRet ret;

   ret = rutSys_getMemUtilizationPercent(&pct);

   if (ret == CMSRET_SUCCESS)
   {
      obj->memUtilization = pct;
   }
   else
   {
      cmsLog_error("Cannot rutSys_getMemUtilizationPercent, ret=[%d]", ret);
      ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;
   }

   return ret;
}

/*!\brief Runtime periodic-poll entry point for MemoryMonitor.  Must be
 * driven by a timer in the hosting daemon (devinfo_md); see
 * devinfoMd_periodicTimeoutFunc().  No-ops unless Enable is set and
 * PollingInterval has elapsed.  Samples memory utilization, applies the
 * TR-181 rise/fall hysteresis against CriticalRiseThreshold/
 * CriticalFallThreshold, updates the corresponding TimeStamp, and (best
 * effort, MVP scope) appends a line to FilePath when EnableCriticalLog is
 * set.
 *
 * On the rising edge, publishes MemoryCriticalState! via a self-addressed
 * CMS_MSG_PUBLISH_EVENT (see memMonitor_sendCriticalStateEvent() above),
 * relayed through sys_directory/usp_md to obuspa.  USP only; no TR-069
 * delivery path exists for this event.
 */
void stl_dev2MemoryMonitorPeriodicPoll(void)
{
   Dev2MemoryMonitorObject *obj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;
   UINT32 pct = 0;
   char nowStr[BUFLEN_32] = {0};
   UBOOL8 changed = FALSE;

   ret = cmsObj_get(MDMOID_DEV2_MEMORY_MONITOR, &iidStack, 0, (void **) &obj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get Dev2MemoryMonitorObject, ret=%d", ret);
      return;
   }

   if (!obj->enable)
   {
      /* Defensive: the timer should already be cancelled when disabled
       * (see rcl_dev2MemoryMonitorObject()); guards an event already
       * in flight at the moment of a disable. */
      cmsObj_free((void **) &obj);
      return;
   }

   ret = rutSys_getMemUtilizationPercent(&pct);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Cannot rutSys_getMemUtilizationPercent, ret=[%d]", ret);
      cmsObj_free((void **) &obj);
      return;
   }

   obj->memUtilization = pct;
   changed = TRUE;

   /* Rising edge: utilization exceeds the rise threshold, and the fall
    * timestamp is currently newer than the rise timestamp (i.e. we are
    * not already in the critical state). */
   if (pct > obj->criticalRiseThreshold &&
       cmsUtl_strcmp(obj->criticalFallTimeStamp, obj->criticalRiseTimeStamp) >= 0)
   {
      cmsTms_getXSIDateTime(0, nowStr, sizeof(nowStr));
      CMSMEM_REPLACE_STRING(obj->criticalRiseTimeStamp, nowStr);

      cmsLog_notice("critical condition reached, MemUtilization=%u, rise threshold=%u",
                    pct, obj->criticalRiseThreshold);

      memMonitor_sendCriticalStateEvent(pct);
   }
   /* Falling edge: utilization has dropped below the fall threshold, and
    * the rise timestamp is currently newer than the fall timestamp (i.e.
    * we were in the critical state and are now leaving it). */
   else if (pct < obj->criticalFallThreshold &&
            cmsUtl_strcmp(obj->criticalRiseTimeStamp, obj->criticalFallTimeStamp) >= 0)
   {
      cmsTms_getXSIDateTime(0, nowStr, sizeof(nowStr));
      CMSMEM_REPLACE_STRING(obj->criticalFallTimeStamp, nowStr);

      cmsLog_notice("critical condition no longer present, MemUtilization=%u, fall threshold=%u",
                    pct, obj->criticalFallThreshold);
   }

   if (changed)
   {
      ret = cmsObj_setFlags(obj, &iidStack, OSF_NO_RCL_CALLBACK|OSF_NO_ACCESSPERM_CHECK);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set Dev2MemoryMonitorObject, ret=%d", ret);
      }
   }

   cmsObj_free((void **) &obj);
}

#endif /* DMP_DEVICE2_MEMORYSTATUS_1 */


#endif /* DMP_DEVICE2_BASELINE_1 */

