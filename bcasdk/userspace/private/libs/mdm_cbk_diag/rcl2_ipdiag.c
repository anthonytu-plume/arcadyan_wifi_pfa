/***********************************************************************
 *
 *  Copyright (c) 2006-2011  Broadcom Corporation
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


#ifdef DMP_DEVICE2_BASELINE_1

#include <inttypes.h>
#include "odl.h"
#include "cms_core.h"
#include "cms_util.h"
#include "rcl.h"
#include "rut_util.h"
#include "cms_qdm.h"
#include "rut2_ipdiag.h"
#include "rut_nftables.h"
#include "genutil_validate.h"

#if defined(DMP_DEVICE2_DOWNLOAD_1) || defined(DMP_DEVICE2_UPLOAD_1)
/* this header file is installed by userspace/private/libs/tr143_utils */
#include "tr143_defs.h"

static void clearPerConnectionResults(const MdmObjectId oid)
{
   void* perConnResultObj = NULL;
   InstanceIdStack perConnResultIidStack = EMPTY_INSTANCE_ID_STACK;

   // This is a wrapper function to only delete uploadDiag/downloadDiag perconnection results
   if (oid != MDMOID_DEV2_DOWNLOAD_PER_CONN_RESULT &&
       oid != MDMOID_DEV2_UPLOAD_PER_CONN_RESULT)
      return;

   /** delete all previous routehops objects. */
   while (cmsObj_getNextFlags(oid, &perConnResultIidStack, OGF_NO_VALUE_UPDATE, (void **)&perConnResultObj) == CMSRET_SUCCESS)
   {
      cmsObj_deleteInstance(oid, &perConnResultIidStack);
      cmsObj_free((void **) &perConnResultObj);
      INIT_INSTANCE_ID_STACK(&perConnResultIidStack);
   }
}

static void clearIncrementalResult(const MdmObjectId oid)
{
   void* incResultObj = NULL;
   InstanceIdStack incResultIidStack = EMPTY_INSTANCE_ID_STACK;

   // This is a wrapper function to only delete uploadDiag/downloadDiag incremental results
   if (oid != MDMOID_DEV2_DOWNLOAD_INC_RESULT &&
       oid != MDMOID_DEV2_UPLOAD_INC_RESULT)
      return;

   /** delete all previous incremental result objects. */
   while (cmsObj_getNextFlags(oid, &incResultIidStack, OGF_NO_VALUE_UPDATE, (void **)&incResultObj) == CMSRET_SUCCESS)
   {
      cmsObj_deleteInstance(oid, &incResultIidStack);
      cmsObj_free((void **) &incResultObj);
      INIT_INSTANCE_ID_STACK(&incResultIidStack);
   }
}

#endif

/*!\file rcl2_ipdiag.c
 * \brief This file contains device 2 device.ip.diagnostics objects related functions.
 *
 */
#ifdef DMP_DEVICE2_IPPING_1
CmsRet rcl_dev2IpDiagnosticsObject( _Dev2IpDiagnosticsObject *newObj __attribute__((unused)),
                                    const _Dev2IpDiagnosticsObject *currObj __attribute__((unused)),
                                    const InstanceIdStack *iidStack __attribute__((unused)),
                                    char **errorParam __attribute__((unused)),
                                    CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2IpPingDiagObject( _Dev2IpPingDiagObject *newObj,
                                 const _Dev2IpPingDiagObject *currObj,
                                 const InstanceIdStack *iidStack __attribute__((unused)),
                                 char **errorParam __attribute__((unused)),
                                 CmsRet *errorCode __attribute__((unused)))
{
   CmsRet ret=CMSRET_SUCCESS;
   char cmdLine[BUFLEN_1024]={0};
   char ifName[CMS_IFNAME_LENGTH]={0};

   /*
    * During startup, when activateObjects calls all the rcl handler functions,
    * this function does not need to do anything.
    */
   if (ADD_NEW(newObj, currObj))
   {
      return ret;
   }

   if ((mdmLibCtx.eid != EID_SSK) && (mdmLibCtx.eid != EID_DIAG_SSK))
   {
      // Normal apps such as tr69c and httpd can only write requested or
      // none to the diagnosticsState.
      if (cmsUtl_strcmp(currObj->diagnosticsState, newObj->diagnosticsState) != 0)
      {
         // diagnosticsState is changed but not to MDMVS_REQUESTED
         if (cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_REQUESTED) != 0)
         {
            cmsLog_debug("Mgmt apps may only write requested to this object");
            return CMSRET_INVALID_ARGUMENTS;
         }
      }
      // diagnosticsState is still MDMVS_NONE so return CMSRET_SUCCESS
      // but record other params which may have changed.
      else if (cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_NONE) == 0)
      {
         return CMSRET_SUCCESS;
      }
   }

   if (cmsUtl_strcmp(newObj->diagnosticsState,MDMVS_REQUESTED) == 0)
   {
      cmsLog_debug("newObj->diagnosticsState %s, repetitions %d, size %d, timeout (sec) %d, host %s, intf=%s",
                   newObj->diagnosticsState,(int)newObj->numberOfRepetitions,
                   newObj->dataBlockSize,newObj->timeout/1000,newObj->host,
                   newObj->interface);

      // Sanity check params.
      if (newObj->host == NULL || *newObj->host == '-' || !genutil_validateServerAddress(newObj->host))
      {
         *errorParam = cmsMem_strdupFlags("Host",mdmLibCtx.allocFlags);
         *errorCode = CMSRET_INVALID_PARAM_VALUE;
         return CMSRET_INVALID_ARGUMENTS;
      }

      // We can only call qdmIntf_fullPathToIntfName in CMS mode or if we
      // are running in BDK sysmgmt.  But in reality, in BDK mode, this code
      // will only run in the diag component.
      if (cmsMdm_isCmsClassic() || cmsMdm_isBdkSysmgmt())
      {
         if (!IS_EMPTY_STRING(newObj->interface))
         {
            if ((ret = qdmIntf_fullPathToIntfnameLocked(newObj->interface, ifName)) != CMSRET_SUCCESS)
            {
               cmsLog_error("qdmIntf_fullPathToIntfname(%s) returns error ret=%d", newObj->interface,ret);
               *errorParam = cmsMem_strdupFlags("Interface",mdmLibCtx.allocFlags);
               *errorCode = CMSRET_INVALID_PARAM_VALUE;
               return CMSRET_INVALID_ARGUMENTS;
            }
         }
      }

      {
         int len = 0;
         const int maxLen = (int)sizeof(cmdLine);
         int n;

         if (!IS_EMPTY_STRING(ifName))
         {
            n = snprintf(cmdLine + len, maxLen - len, "-I %s ", ifName);
            if (n > 0)
            {
               len = (len + n < maxLen) ? (len + n) : (maxLen - 1);
            }
         }
         else if (!IS_EMPTY_STRING(newObj->interface))
         {
            // In BDK mode, we cannot convert fullpath to ifName here, so send
            // it to diag_ssk to convert.
            n = snprintf(cmdLine + len, maxLen - len, "-I %s ", newObj->interface);
            if (n > 0)
            {
               len = (len + n < maxLen) ? (len + n) : (maxLen - 1);
            }
         }

         if (cmsMdm_isBdkDiag() && len < maxLen - 1)
         {
            // in BDK mode, this code should only run in the diag component,
            // so send responses to diag_ssk.
            n = snprintf(cmdLine + len, maxLen - len, "-n -d %d ", EID_DIAG_SSK);
            if (n > 0)
            {
               len = (len + n < maxLen) ? (len + n) : (maxLen - 1);
            }
         }

         if (strcmp(newObj->protocolVersion, MDMVS_IPV4) == 0 && len < maxLen - 1) // -4 for IPv4
         {
            n = snprintf(cmdLine + len, maxLen - len, "-4 ");
            if (n > 0)
            {
               len = (len + n < maxLen) ? (len + n) : (maxLen - 1);
            }
         }
         else if (strcmp(newObj->protocolVersion, MDMVS_IPV6) == 0 && len < maxLen - 1) // -6 for IPv6
         {
            n = snprintf(cmdLine + len, maxLen - len, "-6 ");
            if (n > 0)
            {
               len = (len + n < maxLen) ? (len + n) : (maxLen - 1);
            }
         }

         /* ping expects a timeout in second unit.
          * The data model timeout parameter is in ms unit. */
         if (len < maxLen - 1)
         {
            snprintf(cmdLine + len, maxLen - len, "-c %d -s %d -W %d -q -m %s",
                     (int)newObj->numberOfRepetitions,
                     (int)newObj->dataBlockSize,
                     (int)(newObj->timeout/1000),
                     newObj->host);
         }
      }

      cmsLog_debug("cmdLine=%s", cmdLine);

      /*
       * At Plugfest 1/15/08, an ACS vendor suggested that when we start
       * a new ping diagnostic, that we should clear the results from
       * the previous diagnostic.
       */
      newObj->successCount = 0;
      newObj->failureCount = 0;
      newObj->averageResponseTime = 0;
      newObj->minimumResponseTime = 0;
      newObj->maximumResponseTime = 0;

      // In CMS, this is sent to ssk.
      // In BDK, this message will get routed to diag_ssk.
      rut_sendEventMsgToSsk(CMS_MSG_START_PING_DIAG, EID_PING, cmdLine, strlen(cmdLine)+1);
   } /* requested: start test */
   else if (cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_PING_INPROGRESS))
   {
      // If status is not "Requested" and not "Ping_InProgress", then the
      // test is either over by itself or ssk has requested to cancel it.
      // Kill the ping app and collect the child.
      cmsLog_notice("state=%s (stop app)", newObj->diagnosticsState);
      rut_sendEventMsgToSsk(CMS_MSG_STOP_PING_DIAG, EID_PING, NULL, 0);
   }

   return (ret);
}
#endif /* #ifdef DMP_DEVICE2_IPPING_1 */

#ifdef DMP_DEVICE2_TRACEROUTE_1
CmsRet rcl_dev2IpDiagTraceRouteObject( _Dev2IpDiagTraceRouteObject *newObj,
                                     const _Dev2IpDiagTraceRouteObject *currObj,
                                     const InstanceIdStack *iidStack __attribute__((unused)),
                                     char **errorParam __attribute__((unused)),
                                     CmsRet *errorCode __attribute__((unused)))
{
   CmsRet ret=CMSRET_SUCCESS;
   char cmdLine[BUFLEN_1024] = {0};
   char ifName[CMS_IFNAME_LENGTH]={0};

   /*
    * During startup, when activateObjects calls all the rcl handler functions,
    * this function does not need to do anything.
    */
   if (ADD_NEW(newObj, currObj))
   {
      return ret;
   }

   if ((mdmLibCtx.eid != EID_SSK) && (mdmLibCtx.eid != EID_DIAG_SSK))
   {
      // Normal apps such as tr69c and httpd can only write requested or
      // none to the diagnosticsState.
      if (cmsUtl_strcmp(currObj->diagnosticsState, newObj->diagnosticsState) != 0)
      {
         // diagnosticsState is changed but not to MDMVS_REQUESTED
         if (cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_REQUESTED) != 0)
         {
            cmsLog_debug("Mgmt apps may only write requested to this object");
            return CMSRET_INVALID_ARGUMENTS;
         }
      }
      // diagnosticsState is still MDMVS_NONE so return CMSRET_SUCCESS
      // but record other params which may have changed.
      else if (cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_NONE) == 0)
      {
         return CMSRET_SUCCESS;
      }
   }

   /* When traceroute diag is running, it will set intermediate results to
    * this object with diagnosticsState == MDMVS_REQUESTED.  So only start a
    * new traceroute app running when the diagnosticsState goes from
    * not-Requested to Requested. */
   if ((cmsUtl_strcmp(newObj->diagnosticsState,MDMVS_REQUESTED) == 0) &&
       (cmsUtl_strcmp(currObj->diagnosticsState,MDMVS_REQUESTED) != 0))
   {
      cmsLog_debug("newObj->diagnosticsState %s, interface %s maxhops %d, dscp %d, host %s",
                   newObj->diagnosticsState, newObj->interface, (int)newObj->numberOfTries,
                   newObj->DSCP,newObj->host);

      // Sanity check params.
      if (IS_EMPTY_STRING(newObj->host) || *newObj->host == '-' || !genutil_validateServerAddress(newObj->host))
      {
         *errorParam = cmsMem_strdupFlags("Host",mdmLibCtx.allocFlags);
         *errorCode = CMSRET_INVALID_PARAM_VALUE;
         return CMSRET_INVALID_ARGUMENTS;
      }

      if (!IS_EMPTY_STRING(newObj->interface) &&
          ((newObj->interface[0] == '-') || !genutil_validateShellSafe(newObj->interface)))
      {
         cmsLog_error("Invalid Interface value '%s'", newObj->interface);
         *errorParam = cmsMem_strdupFlags("Interface",mdmLibCtx.allocFlags);
         *errorCode = CMSRET_INVALID_PARAM_VALUE;
         return CMSRET_INVALID_ARGUMENTS;
      }

      // We can only call qdmIntf_fullPathToIntfName in CMS mode or if we
      // are running in BDK sysmgmt.  But in reality, in BDK mode, this code
      // will only run in the diag component.
      if (cmsMdm_isCmsClassic() || cmsMdm_isBdkSysmgmt())
      {
         if (!IS_EMPTY_STRING(newObj->interface))
         {
            if (qdmIntf_fullPathToIntfnameLocked(newObj->interface, ifName) != CMSRET_SUCCESS)
            {
               cmsLog_error("qdmIntf_fullPathToIntfname(%s) returns error ret=%d", newObj->interface,ret);
               *errorParam = cmsMem_strdupFlags("Interface",mdmLibCtx.allocFlags);
               *errorCode = CMSRET_INVALID_PARAM_VALUE;
               return CMSRET_INVALID_ARGUMENTS;
            }
         }
      }

      if (!IS_EMPTY_STRING(ifName))
      {
         char tmpBuf[128] = {0};
         snprintf(tmpBuf, sizeof(tmpBuf), "-i %s ", ifName);
         strncat(cmdLine, tmpBuf, sizeof(cmdLine)-1);
      }
      else if (!IS_EMPTY_STRING(newObj->interface))
      {
         // In BDK mode, we cannot convert fullpath to ifName here, so send
         // it to diag_ssk to convert.
         char tmpBuf[1024] = {0};
         snprintf(tmpBuf, sizeof(tmpBuf), "-i %s ", newObj->interface);
         strncat(cmdLine, tmpBuf, sizeof(cmdLine)-1);
      }

      if (cmsMdm_isBdkDiag())
      {
         // in BDK mode, this code should only run in the diag component,
         // so send responses to diag_ssk.
         char tmpBuf[128] = {0};
         snprintf(tmpBuf, sizeof(tmpBuf), "-N -R %d ", EID_DIAG_SSK);
         strncat(cmdLine, tmpBuf, sizeof(cmdLine)-1);
      }

      {
         char tmpBuf[1024] = {0};
         unsigned int timeout;
         unsigned int packLen = 0;

         // convert timeout milliseconds to seconds.
         timeout = (newObj->timeout > 1000)? newObj->timeout/1000 : 1;

         /* traceroute takes packet length as an argument,
          * need to calculate the packet length from dataBlockSize
          * packLen = IP header len + UDP header len(8) + dataBlockSize */
         if (strcmp(newObj->protocolVersion, MDMVS_IPV6) == 0)
         {
            /* IPv6 header len = 40 */
            packLen = 40 + 8 + newObj->dataBlockSize;
         }
         else
         {
            /* IPv4 header len = 20 */
            packLen = 20 + 8 + newObj->dataBlockSize;
         }

         snprintf(tmpBuf, sizeof(tmpBuf), "-M -w %u -q %u -t %u -m %d %s %u",
                  timeout,                // -w waittime/timeout
                  newObj->numberOfTries,  // -q (number of probes)
                  (newObj->DSCP * 2),     // -t (tos)
                  newObj->maxHopCount,    // -m (max hop count, ttl)
                  newObj->host, packLen);
         strncat(cmdLine, tmpBuf, sizeof(cmdLine)-1);
      }

      cmsLog_debug("cmdLine=%s", cmdLine);

      /*
       * Before we start a new traceroute diagnostic,
       * that we should clear the results from
       * the previous diagnostic (including all routehops)
       */
      {
         Dev2IpDiagTraceRouteRouteHopsObject *routeHopsObj = NULL;
         InstanceIdStack routeHopsIidStack = EMPTY_INSTANCE_ID_STACK;

         while (cmsObj_getNextFlags(MDMOID_DEV2_IP_DIAG_TRACE_ROUTE_ROUTE_HOPS, &routeHopsIidStack, 0, (void **)&routeHopsObj) == CMSRET_SUCCESS)
         {
            cmsObj_deleteInstance(MDMOID_DEV2_IP_DIAG_TRACE_ROUTE_ROUTE_HOPS, &routeHopsIidStack);
            cmsObj_free((void **) &routeHopsObj);
            INIT_INSTANCE_ID_STACK(&routeHopsIidStack);
         }
      }

      newObj->routeHopsNumberOfEntries = 0;
      newObj->responseTime = 0;

      // In CMS, this is sent to ssk.
      // In BDK, this message will get routed to diag_ssk.
      rut_sendEventMsgToSsk(CMS_MSG_START_TRACERT_DIAG, EID_TRACERT, cmdLine, strlen(cmdLine)+1);
   } /* requested: start test*/
   else if ((cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_REQUESTED) != 0) &&
            (cmsUtl_strcmp(currObj->diagnosticsState,MDMVS_REQUESTED) == 0))
   {
      // Went from Requested to not Requested, means test is complete.
      // Kill the traceroute app (just in case), and collect the child.
      cmsLog_notice("state=%s (stop app)", newObj->diagnosticsState);
      rut_sendEventMsgToSsk(CMS_MSG_STOP_TRACERT_DIAG, EID_TRACERT, NULL, 0);
   }

   return CMSRET_SUCCESS;
}


CmsRet rcl_dev2IpDiagTraceRouteRouteHopsObject( _Dev2IpDiagTraceRouteRouteHopsObject *newObj,
                                     const _Dev2IpDiagTraceRouteRouteHopsObject *currObj,
                                     const InstanceIdStack *iidStack __attribute__((unused)),
                                     char **errorParam __attribute__((unused)),
                                     CmsRet *errorCode __attribute__((unused)))
{
   Dev2IpDiagTraceRouteObject *tracertObj = NULL;
   InstanceIdStack accentIidStack = EMPTY_INSTANCE_ID_STACK;
   UINT32 flags=OGF_NO_VALUE_UPDATE;
   CmsRet ret;

   if (ADD_NEW(newObj, currObj))
   {
      // Update the routeHopsNumberOfEntries in the parent object.
      if ((ret = cmsObj_get(MDMOID_DEV2_IP_DIAG_TRACE_ROUTE, &accentIidStack, flags, (void **) &tracertObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get IpDiagTraceRoute object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      tracertObj->routeHopsNumberOfEntries++;

      // We are only updating the numberOfEntries, so don't go into RCL
      // handler function.
      if ((ret = cmsObj_setFlags(tracertObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set IpDiagTraceRoute object, ret=%d", ret);
         cmsObj_free((void **) &tracertObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &tracertObj);
   }
   return CMSRET_SUCCESS;
};

#endif /* DMP_DEVICE2_TRACEROUTE_1 */

#ifdef DMP_DEVICE2_UPLOAD_1
/* Buffer size for cmdLine:
 * - Interface: up to 256 bytes + "-i " (4) = 260
 * - UploadURL: up to 2048 bytes + "-u " (4) = 2052
 * - DSCP: up to 2 bytes (0-63) + "-d " (4) = 6
 * - TestFileLength: up to 10 bytes + "-l " (4) = 14
 * - NumberOfConnections: up to 2 bytes (1-16) + "-c " (4) = 6
 * - LogLevel: up to 1 byte + "-D " (4) = 5
 * - Flags: "-m -Z -N -H " = ~15
 * - Safety margin: 42
 * Total: ~2400 bytes, use 2560 (8-byte aligned for 64-bit compatibility)
 */
#define UPLOAD_DIAG_CMDLINE_SIZE 2560

CmsRet rcl_dev2IpDiagUploadObject( _Dev2IpDiagUploadObject *newObj,
                                   const _Dev2IpDiagUploadObject *currObj,
                                   const InstanceIdStack *iidStack __attribute__((unused)),
                                   char **errorParam __attribute__((unused)),
                                   CmsRet *errorCode __attribute__((unused)))
{
   char *cmdLine = NULL;
   char ifName[CMS_IFNAME_LENGTH]={0};

   cmsLog_notice("Entered:");

   if (ADD_NEW(newObj, currObj)) return CMSRET_SUCCESS;

   /* Allocate cmdLine on heap to avoid large stack allocation */
   cmdLine = cmsMem_alloc(UPLOAD_DIAG_CMDLINE_SIZE, mdmLibCtx.allocFlags);
   if (cmdLine == NULL)
   {
      cmsLog_error("Failed to allocate cmdLine buffer");
      return CMSRET_RESOURCE_EXCEEDED;
   }
   memset(cmdLine, 0, UPLOAD_DIAG_CMDLINE_SIZE);

   if ((mdmLibCtx.eid != EID_SSK) &&
       (mdmLibCtx.eid != EID_DIAG_SSK) &&
       (mdmLibCtx.eid != EID_UPLOAD_DIAG))
   {
      // Normal apps such as tr69c and httpd can only write requested to
      // diagnosticsState.
      if (cmsUtl_strcmp(currObj->diagnosticsState, newObj->diagnosticsState) != 0)
      {
         // diagnosticsState is changed but not to MDMVS_REQUESTED
         if (cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_REQUESTED) != 0)
         {
            cmsLog_debug("Mgmt apps may only write requested to this object");
            CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
            return CMSRET_INVALID_PARAM_VALUE;
         }
      }
   }

   /** Whenever the testing is in progress or not,
    *  modifying any of the writable parameters except diagnosticsState,
    *  MUST result in the value of diagnosticsState being set to None.
    */
   if (cmsUtl_strcmp(currObj->diagnosticsState, newObj->diagnosticsState) == 0)
   {
      // If any diagnostics parameter has been changed, Reset diagnosticsState and ressults
      if (cmsUtl_strcmp(currObj->interface, newObj->interface) ||
          cmsUtl_strcmp(currObj->uploadURL, newObj->uploadURL) ||
          (currObj->DSCP != newObj->DSCP) ||
          (currObj->numberOfConnections != newObj->numberOfConnections) ||
          (currObj->testFileLength != newObj->testFileLength) ||
          (currObj->ethernetPriority != newObj->ethernetPriority) ||
          (currObj->enablePerConnectionResults != newObj->enablePerConnectionResults) ||
          (currObj->timeBasedTestDuration != newObj->timeBasedTestDuration) ||
          (currObj->timeBasedTestMeasurementInterval != newObj->timeBasedTestMeasurementInterval) ||
          (currObj->timeBasedTestMeasurementOffset != newObj->timeBasedTestMeasurementOffset))
      {
         /* If TestFileLength was modified but TimeBasedTestDuration was not,
          * ACS is configuring a size-based upload test. Reset residual TimeBasedTestDuration. */
         if ((currObj->testFileLength != newObj->testFileLength) &&
             (currObj->timeBasedTestDuration == newObj->timeBasedTestDuration))
         {
            cmsLog_notice("TestFileLength changed from %" PRIu64 " to %" PRIu64 ", resetting timeBasedTestDuration to 0",
                          currObj->testFileLength, newObj->testFileLength);
            newObj->timeBasedTestDuration = 0;
         }

         //reset all statistics
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->ROMTime, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->BOMTime, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->EOMTime, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
         newObj->totalBytesSent = 0;
         newObj->totalBytesReceived = 0;
         newObj->testBytesSent = 0;
#ifdef DMP_DEVICE2_UPLOADTCP_1
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->TCPOpenRequestTime, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->TCPOpenResponseTime, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
#endif /* DMP_DEVICE2_UPLOADTCP_1 */

         clearPerConnectionResults(MDMOID_DEV2_UPLOAD_PER_CONN_RESULT);
         clearIncrementalResult(MDMOID_DEV2_UPLOAD_INC_RESULT);

         // The test is in progress, stop it.
         if (!strcmp(currObj->diagnosticsState, MDMVS_REQUESTED))
         {
            cmsLog_notice("state=%s (stop app)", newObj->diagnosticsState);
            rut_sendEventMsgToSsk(CMS_MSG_STOP_UPLOAD_DIAG, EID_UPLOAD_DIAG, NULL, 0);
         }

         // reset diagnosticsState to None
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->diagnosticsState, MDMVS_NONE, mdmLibCtx.allocFlags);
      }
   }

   /* When upload diag is running, it will set intermediate results to
    * this object with diagnosticsState == MDMVS_REQUESTED.  So only start a
    * new upload diag app running when the diagnosticsState goes from
    * not-Requested to Requested. */
   if ((cmsUtl_strcmp(newObj->diagnosticsState,MDMVS_REQUESTED) == 0) &&
       (cmsUtl_strcmp(currObj->diagnosticsState,MDMVS_REQUESTED) != 0))
   {
      /* If ACS configured a new TestFileLength without specifying TimeBasedTestDuration,
       * it indicates a switch to size-based test mode. Reset residual TimeBasedTestDuration. */
      if ((currObj->testFileLength != newObj->testFileLength) &&
          (currObj->timeBasedTestDuration == newObj->timeBasedTestDuration))
      {
         cmsLog_notice("TestFileLength changed from %" PRIu64 " to %" PRIu64 ", resetting timeBasedTestDuration to 0",
                       currObj->testFileLength, newObj->testFileLength);
         newObj->timeBasedTestDuration = 0;
      }

      // We can only call qdmIntf_fullPathToIntfName in CMS mode or if we
      // are running in BDK sysmgmt.  But in reality, in BDK mode, this code
      // will only run in the diag component.
      if (cmsMdm_isCmsClassic() || cmsMdm_isBdkSysmgmt())
      {
         if (!IS_EMPTY_STRING(newObj->interface))
         {
            CmsRet r2;
            if ((r2 = qdmIntf_fullPathToIntfnameLocked(newObj->interface, ifName)) != CMSRET_SUCCESS)
            {
               cmsLog_error("qdmIntf_fullPathToIntfname(%s) error ret=%d",
                            newObj->interface, r2);
               // Set errorParam?  See ping code above.
               CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
               return CMSRET_INVALID_PARAM_VALUE;
            }
         }
      }

      if (IS_EMPTY_STRING(newObj->uploadURL))
      {
         cmsLog_error("uploadURL is empty");
         CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
         return CMSRET_INVALID_PARAM_VALUE;
      }

      if (strpbrk(newObj->uploadURL, " \t\r\n") != NULL)
      {
         cmsLog_error("uploadURL contains invalid whitespace characters");
         CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
         return CMSRET_INVALID_PARAM_VALUE;
      }

      if (*newObj->uploadURL == '-' || !genutil_validateUrlParam(newObj->uploadURL))
      {
         cmsLog_error("uploadURL is invalid");
         CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
         return CMSRET_INVALID_PARAM_VALUE;
      }

      // When TimeBasedTestDuration > 0, the test is time-based and testFileLength is ignored.
      // When TimeBasedTestDuration = 0, the test is file-size based and testFileLength is required.
      if (newObj->timeBasedTestDuration == 0)
      {
         if (newObj->testFileLength == 0)
         {
            cmsLog_error("testFileLength is zero (required for file-size based test)");
            CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
            return CMSRET_INVALID_PARAM_VALUE;
         }
      }

      if ((newObj->enablePerConnectionResults == TRUE) &&
          (newObj->numberOfConnections > newObj->uploadDiagnosticsMaxConnections))
      {
         cmsLog_error("numberOfConnections(%u) must not set greater than MaxConnections(%u)",
                      newObj->numberOfConnections, newObj->uploadDiagnosticsMaxConnections);
         CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
         return CMSRET_INVALID_ARGUMENTS;
      }

      // delete previous test results
      unlink(TR143_UPLOAD_RESULT_FILE);

      /** delete all previous routehops objects. */
      clearPerConnectionResults(MDMOID_DEV2_UPLOAD_PER_CONN_RESULT);
      clearIncrementalResult(MDMOID_DEV2_UPLOAD_INC_RESULT);

      // Put together the command line
      if (!IS_EMPTY_STRING(ifName))
      {
         char tmpBuf[128] = {0};
         snprintf(tmpBuf, sizeof(tmpBuf), "-i %s ", ifName);
         strncat(cmdLine, tmpBuf, UPLOAD_DIAG_CMDLINE_SIZE - strlen(cmdLine) - 1);
      }
      else if (!IS_EMPTY_STRING(newObj->interface))
      {
         // In BDK mode, we cannot convert fullpath to ifName here, so send
         // it to diag_ssk to convert.
         char tmpBuf[320] = {0};  /* interface path can be ~256 bytes + "-i " */
         snprintf(tmpBuf, sizeof(tmpBuf), "-i %s ", newObj->interface);
         strncat(cmdLine, tmpBuf, UPLOAD_DIAG_CMDLINE_SIZE - strlen(cmdLine) - 1);
      }

      if (cmsMdm_isBdkDiag())
      {
         // in BDK mode, this code should only run in the diag component,
         // so send responses to diag_ssk.
         strncat(cmdLine, "-N ", UPLOAD_DIAG_CMDLINE_SIZE - strlen(cmdLine) - 1);
      }

      if (newObj->numberOfConnections > 0) 
      {
         char tmpBuf[32] = {0};
         snprintf(tmpBuf, sizeof(tmpBuf), "-c %d ", newObj->numberOfConnections);
         strncat(cmdLine, tmpBuf, UPLOAD_DIAG_CMDLINE_SIZE - strlen(cmdLine) - 1);
      }

      {
         /* tmpBuf must be large enough to hold uploadURL (2048) + flags (~30)
          * Use 2120 for 8-byte alignment (2120 = 265 * 8) for 64-bit compatibility */
         #define UPLOAD_URL_TMPBUF_SIZE 2120
         char *tmpBuf = cmsMem_alloc(UPLOAD_URL_TMPBUF_SIZE, mdmLibCtx.allocFlags);
         int loglevel = newObj->X_BROADCOM_COM_LogLevel;
         if (tmpBuf == NULL)
         {
            cmsLog_error("Failed to allocate tmpBuf for URL");
            CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
            return CMSRET_RESOURCE_EXCEEDED;
         }
         memset(tmpBuf, 0, UPLOAD_URL_TMPBUF_SIZE);

         if (loglevel != LOG_LEVEL_ERR && loglevel != LOG_LEVEL_NOTICE && loglevel != LOG_LEVEL_DEBUG)
            loglevel = DEFAULT_LOG_LEVEL;

         // When TimeBasedTestDuration > 0, use time-based test (testFileLength is ignored)
         if (newObj->timeBasedTestDuration > 0)
         {
            snprintf(tmpBuf, UPLOAD_URL_TMPBUF_SIZE, "-m -d %d -u %s -D %d -T %u",
                     newObj->DSCP, newObj->uploadURL, loglevel, newObj->timeBasedTestDuration);

            // Add time-based test parameters if time-based test is enabled
            if (newObj->timeBasedTestMeasurementInterval > 0)
            {
               char tmpBuf2[128] = {0};
               size_t curLen = strlen(tmpBuf);
               snprintf(tmpBuf2, sizeof(tmpBuf2), " -I %u", newObj->timeBasedTestMeasurementInterval);
               if (curLen + 1 < UPLOAD_URL_TMPBUF_SIZE)
               {
                  strncat(tmpBuf, tmpBuf2, UPLOAD_URL_TMPBUF_SIZE - curLen - 1);
               }
            }
            if (newObj->timeBasedTestMeasurementOffset > 0)
            {
               char tmpBuf3[128] = {0};
               size_t curLen = strlen(tmpBuf);
               snprintf(tmpBuf3, sizeof(tmpBuf3), " -O %u", newObj->timeBasedTestMeasurementOffset);
               if (curLen + 1 < UPLOAD_URL_TMPBUF_SIZE)
               {
                  strncat(tmpBuf, tmpBuf3, UPLOAD_URL_TMPBUF_SIZE - curLen - 1);
               }
            }
         }
         else   // When TimeBasedTestDuration = 0, use file-size based test (testFileLength is required)
         {
            snprintf(tmpBuf, UPLOAD_URL_TMPBUF_SIZE, "-m -d %d -l %" PRIu64 " -u %s -D %d",
                     newObj->DSCP, newObj->testFileLength,
                     newObj->uploadURL, loglevel);
         }
         {
            size_t curLen = strlen(cmdLine);
            if (curLen + 1 < UPLOAD_DIAG_CMDLINE_SIZE)
            {
               strncat(cmdLine, tmpBuf, UPLOAD_DIAG_CMDLINE_SIZE - curLen - 1);
            }
         }

#ifdef BRCM_SPDTEST
         {
            size_t curLen = strlen(cmdLine);
            if (curLen + 1 < UPLOAD_DIAG_CMDLINE_SIZE)
            {
               strncat(cmdLine, " -H", UPLOAD_DIAG_CMDLINE_SIZE - curLen - 1);
            }
         }
#endif
         CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
      }

      cmsLog_debug("cmdLine=%s", cmdLine);

      rut_sendEventMsgToSsk(CMS_MSG_START_UPLOAD_DIAG, EID_UPLOAD_DIAG, cmdLine, strlen(cmdLine)+1);
   }
   else if ((cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_REQUESTED) != 0) &&
            (cmsUtl_strcmp(currObj->diagnosticsState,MDMVS_REQUESTED) == 0))
   {
      // Went from Requested to not Requested, means test is complete.
      // Kill the upload diag app (just in case), and collect the child.
      cmsLog_notice("state=%s (stop app)", newObj->diagnosticsState);
      rut_sendEventMsgToSsk(CMS_MSG_STOP_UPLOAD_DIAG, EID_UPLOAD_DIAG, NULL, 0);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2UploadPerConnResultObject( _Dev2UploadPerConnResultObject *newObj,
                                          const _Dev2UploadPerConnResultObject *currObj,
                                          const InstanceIdStack *iidStack __attribute__((unused)),
                                          char **errorParam __attribute__((unused)),
                                          CmsRet *errorCode __attribute__((unused)))
{
   Dev2IpDiagUploadObject *uploadObj = NULL;
   InstanceIdStack accentIidStack = EMPTY_INSTANCE_ID_STACK;
   UINT32 flags=OGF_NO_VALUE_UPDATE;
   CmsRet ret;

   cmsLog_debug("===> Enter");
   if (ADD_NEW(newObj, currObj))
   {
      if ((ret = cmsObj_get(MDMOID_DEV2_IP_DIAG_UPLOAD, &accentIidStack, flags, (void **) &uploadObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get IpDiagUpload object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      uploadObj->perConnectionResultNumberOfEntries++;

      if ((ret = cmsObj_setFlags(uploadObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set IpDiagUpload object, ret=%d", ret);
         cmsObj_free((void **) &uploadObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &uploadObj);
   }
   else if (DELETE_EXISTING(newObj, currObj))
   {
      if ((ret = cmsObj_get(MDMOID_DEV2_IP_DIAG_UPLOAD, &accentIidStack, flags, (void **) &uploadObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get IpDiagUpload object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      uploadObj->perConnectionResultNumberOfEntries--;

      if ((ret = cmsObj_setFlags(uploadObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set IpDiagUpload object, ret=%d", ret);
         cmsObj_free((void **) &uploadObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &uploadObj);
   }

   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2UploadIncResultObject( _Dev2UploadIncResultObject *newObj,
                                      const _Dev2UploadIncResultObject *currObj,
                                      const InstanceIdStack *iidStack __attribute__((unused)),
                                      char **errorParam __attribute__((unused)),
                                      CmsRet *errorCode __attribute__((unused)))
{
   Dev2IpDiagUploadObject *uploadObj = NULL;
   InstanceIdStack accentIidStack = EMPTY_INSTANCE_ID_STACK;
   UINT32 flags=OGF_NO_VALUE_UPDATE;
   CmsRet ret;

   cmsLog_debug("===> Enter");
   if (ADD_NEW(newObj, currObj))
   {
      if ((ret = cmsObj_get(MDMOID_DEV2_IP_DIAG_UPLOAD, &accentIidStack, flags, (void **) &uploadObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get IpDiagUpload object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      uploadObj->incrementalResultNumberOfEntries++;

      if ((ret = cmsObj_setFlags(uploadObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set IpDiagUpload object, ret=%d", ret);
         cmsObj_free((void **) &uploadObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &uploadObj);
   }
   else if (DELETE_EXISTING(newObj, currObj))
   {
      if ((ret = cmsObj_get(MDMOID_DEV2_IP_DIAG_UPLOAD, &accentIidStack, flags, (void **) &uploadObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get IpDiagUpload object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      uploadObj->incrementalResultNumberOfEntries--;

      if ((ret = cmsObj_setFlags(uploadObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set IpDiagUpload object, ret=%d", ret);
         cmsObj_free((void **) &uploadObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &uploadObj);
   }

   return CMSRET_SUCCESS;
}

#endif /* DMP_DEVICE2_UPLOAD_1 */

#ifdef DMP_DEVICE2_DOWNLOAD_1
/* Buffer size for cmdLine:
 * - Interface: up to 256 bytes + "-i " (4) = 260
 * - DownloadURL: up to 2048 bytes + "-u " (4) = 2052
 * - DSCP: up to 2 bytes (0-63) + "-d " (4) = 6
 * - NumberOfConnections: up to 2 bytes (1-16) + "-c " (4) = 6
 * - LogLevel: up to 1 byte + "-D " (4) = 5
 * - Flags: "-m -Z -N -H " = ~15
 * - Safety margin: 56
 * Total: ~2400 bytes, use 2560 (8-byte aligned for 64-bit compatibility)
 */
#define DOWNLOAD_DIAG_CMDLINE_SIZE 2560

CmsRet rcl_dev2IpDiagDownloadObject( _Dev2IpDiagDownloadObject *newObj,
                                     const _Dev2IpDiagDownloadObject *currObj,
                                     const InstanceIdStack *iidStack __attribute__((unused)),
                                     char **errorParam __attribute__((unused)),
                                     CmsRet *errorCode __attribute__((unused)))
{
   char *cmdLine = NULL;
   char ifName[CMS_IFNAME_LENGTH]={0};

   cmsLog_notice("Entered:");

   if (ADD_NEW(newObj, currObj)) return CMSRET_SUCCESS;

   /* Allocate cmdLine on heap to avoid large stack allocation */
   cmdLine = cmsMem_alloc(DOWNLOAD_DIAG_CMDLINE_SIZE, mdmLibCtx.allocFlags);
   if (cmdLine == NULL)
   {
      cmsLog_error("Failed to allocate cmdLine buffer");
      return CMSRET_RESOURCE_EXCEEDED;
   }
   memset(cmdLine, 0, DOWNLOAD_DIAG_CMDLINE_SIZE);

   if ((mdmLibCtx.eid != EID_SSK) &&
       (mdmLibCtx.eid != EID_DIAG_SSK) &&
       (mdmLibCtx.eid != EID_DOWNLOAD_DIAG))
   {
      // Normal apps such as tr69c and httpd can only write requested to
      // diagnosticsState.
      if (cmsUtl_strcmp(currObj->diagnosticsState, newObj->diagnosticsState) != 0)
      {
         // diagnosticsState is changed but not to MDMVS_REQUESTED
         if (cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_REQUESTED) != 0)
         {
            cmsLog_debug("Mgmt apps may only write requested to this object");
            CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
            return CMSRET_INVALID_PARAM_VALUE;
         }
      }
   }

   /** Whenever the testing is in progress or not,
    *  modifying any of the writable parameters except diagnosticsState,
    *  MUST result in the value of diagnosticsState being set to None.
    */
   if (cmsUtl_strcmp(currObj->diagnosticsState, newObj->diagnosticsState) == 0)
   {
      // If any diagnostics parameter has been changed, Reset diagnosticsState and ressults
      if (cmsUtl_strcmp(currObj->interface, newObj->interface) ||
          cmsUtl_strcmp(currObj->downloadURL, newObj->downloadURL) ||
          (currObj->DSCP != newObj->DSCP) ||
          (currObj->numberOfConnections != newObj->numberOfConnections) ||
          (currObj->ethernetPriority != newObj->ethernetPriority) ||
          (currObj->enablePerConnectionResults != newObj->enablePerConnectionResults) ||
          (currObj->timeBasedTestDuration != newObj->timeBasedTestDuration) ||
          (currObj->timeBasedTestMeasurementInterval != newObj->timeBasedTestMeasurementInterval) ||
          (currObj->timeBasedTestMeasurementOffset != newObj->timeBasedTestMeasurementOffset))
      {
         cmsLog_notice("reset all statistics and perConnectionResult(s)");
         //reset all statistics
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->ROMTime, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->BOMTime, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->EOMTime, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
         newObj->totalBytesSent = 0;
         newObj->totalBytesReceived = 0;
         newObj->testBytesReceived = 0;
#ifdef DMP_DEVICE2_DOWNLOADTCP_1
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->TCPOpenRequestTime, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->TCPOpenResponseTime, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
#endif /* DMP_DEVICE2_DOWNLOADTCP_1 */

         clearPerConnectionResults(MDMOID_DEV2_DOWNLOAD_PER_CONN_RESULT);
         clearIncrementalResult(MDMOID_DEV2_DOWNLOAD_INC_RESULT);

         if (!cmsUtl_strcmp(currObj->diagnosticsState,MDMVS_REQUESTED))
         {
            cmsLog_notice("state=%s (stop app)", newObj->diagnosticsState);
            rut_sendEventMsgToSsk(CMS_MSG_STOP_DOWNLOAD_DIAG, EID_DOWNLOAD_DIAG, NULL, 0);
         }

         // reset diagnosticsState to None
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->diagnosticsState, MDMVS_NONE, mdmLibCtx.allocFlags);
      }
   }

   /* When download diag is running, it will set intermediate results to
    * this object with diagnosticsState == MDMVS_REQUESTED.  So only start a
    * new download diag app running when the diagnosticsState goes from
    * not-Requested to Requested. */
   if ((cmsUtl_strcmp(newObj->diagnosticsState,MDMVS_REQUESTED) == 0) &&
       (cmsUtl_strcmp(currObj->diagnosticsState,MDMVS_REQUESTED) != 0))
   {
      // We can only call qdmIntf_fullPathToIntfName in CMS mode or if we
      // are running in BDK sysmgmt.  But in reality, in BDK mode, this code
      // will only run in the diag component.
      if (cmsMdm_isCmsClassic() || cmsMdm_isBdkSysmgmt())
      {
         if (!IS_EMPTY_STRING(newObj->interface))
         {
            CmsRet r2;
            if ((r2 = qdmIntf_fullPathToIntfnameLocked(newObj->interface, ifName)) != CMSRET_SUCCESS)
            {
               cmsLog_error("qdmIntf_fullPathToIntfname(%s) error ret=%d",
                            newObj->interface, r2);
               // Set errorParam?  See ping code above.
               CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
               return CMSRET_INVALID_PARAM_VALUE;
            }
         }
      }

      if (IS_EMPTY_STRING(newObj->downloadURL))
      {
         cmsLog_error("downloadURL is empty");
         CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
         return CMSRET_INVALID_PARAM_VALUE;
      }

      if (strpbrk(newObj->downloadURL, " \t\r\n") != NULL)
      {
         cmsLog_error("downloadURL contains invalid whitespace characters");
         CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
         return CMSRET_INVALID_PARAM_VALUE;
      }

      if (*newObj->downloadURL == '-' || !genutil_validateUrlParam(newObj->downloadURL))
      {
         cmsLog_error("downloadURL is invalid");
         CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
         return CMSRET_INVALID_PARAM_VALUE;
      }

      if ((newObj->enablePerConnectionResults == TRUE) &&
          (newObj->numberOfConnections > newObj->downloadDiagnosticMaxConnections))
      {
         cmsLog_error("numberOfConnections(%u) must not set greater than MaxConnections(%u)",
                      newObj->numberOfConnections, newObj->downloadDiagnosticMaxConnections);
         CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
         return CMSRET_INVALID_ARGUMENTS;
      }

      // delete previous test results
      unlink(TR143_DOWNLOAD_RESULT_FILE);

      /** delete all previous routehops objects. */
      clearPerConnectionResults(MDMOID_DEV2_DOWNLOAD_PER_CONN_RESULT);
      clearIncrementalResult(MDMOID_DEV2_DOWNLOAD_INC_RESULT);

      // Put together the command line
      if (!IS_EMPTY_STRING(ifName))
      {
         char tmpBuf[128] = {0};
         snprintf(tmpBuf, sizeof(tmpBuf), "-i %s ", ifName);
         strncat(cmdLine, tmpBuf, DOWNLOAD_DIAG_CMDLINE_SIZE - strlen(cmdLine) - 1);
      }
      else if (!IS_EMPTY_STRING(newObj->interface))
      {
         // In BDK mode, we cannot convert fullpath to ifName here, so send
         // it to diag_ssk to convert.
         char tmpBuf[320] = {0};  /* interface path can be ~256 bytes + "-i " */
         snprintf(tmpBuf, sizeof(tmpBuf), "-i %s ", newObj->interface);
         strncat(cmdLine, tmpBuf, DOWNLOAD_DIAG_CMDLINE_SIZE - strlen(cmdLine) - 1);
      }

      if (cmsMdm_isBdkDiag())
      {
         // in BDK mode, this code should only run in the diag component,
         // so send responses to diag_ssk.
         strncat(cmdLine, "-N ", DOWNLOAD_DIAG_CMDLINE_SIZE - strlen(cmdLine) - 1);
      }

      if (newObj->numberOfConnections > 0) 
      {
         char tmpBuf[32] = {0};
         snprintf(tmpBuf, sizeof(tmpBuf), "-c %d ", newObj->numberOfConnections);
         strncat(cmdLine, tmpBuf, DOWNLOAD_DIAG_CMDLINE_SIZE - strlen(cmdLine) - 1);
      }

      {
         /* tmpBuf must be large enough to hold downloadURL (2048) + flags (~20)
          * Use 2120 for 8-byte alignment (2120 = 265 * 8) for 64-bit compatibility */
         #define DOWNLOAD_URL_TMPBUF_SIZE 2120
         char *tmpBuf = cmsMem_alloc(DOWNLOAD_URL_TMPBUF_SIZE, mdmLibCtx.allocFlags);
         int loglevel = newObj->X_BROADCOM_COM_LogLevel;
         if (tmpBuf == NULL)
         {
            cmsLog_error("Failed to allocate tmpBuf for URL");
            CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
            return CMSRET_RESOURCE_EXCEEDED;
         }
         memset(tmpBuf, 0, DOWNLOAD_URL_TMPBUF_SIZE);

         if (loglevel != LOG_LEVEL_ERR && loglevel != LOG_LEVEL_NOTICE && loglevel != LOG_LEVEL_DEBUG)
            loglevel = DEFAULT_LOG_LEVEL;

         // Add '-Z' option for zero-copy / TCP_DISCARD feature
         // When TimeBasedTestDuration > 0, use time-based test
         if (newObj->timeBasedTestDuration > 0)
         {
            snprintf(tmpBuf, DOWNLOAD_URL_TMPBUF_SIZE, "-m -d %d -u %s -D %d -Z -T %u",
                     newObj->DSCP, newObj->downloadURL, loglevel, newObj->timeBasedTestDuration);

            // Add time-based test parameters if time-based test is enabled
            if (newObj->timeBasedTestMeasurementInterval > 0)
            {
               char tmpBuf2[128] = {0};
               size_t curLen = strlen(tmpBuf);
               snprintf(tmpBuf2, sizeof(tmpBuf2), " -I %u", newObj->timeBasedTestMeasurementInterval);
               if (curLen + 1 < DOWNLOAD_URL_TMPBUF_SIZE)
               {
                  strncat(tmpBuf, tmpBuf2, DOWNLOAD_URL_TMPBUF_SIZE - curLen - 1);
               }
            }
            if (newObj->timeBasedTestMeasurementOffset > 0)
            {
               char tmpBuf3[128] = {0};
               size_t curLen = strlen(tmpBuf);
               snprintf(tmpBuf3, sizeof(tmpBuf3), " -O %u", newObj->timeBasedTestMeasurementOffset);
               if (curLen + 1 < DOWNLOAD_URL_TMPBUF_SIZE)
               {
                  strncat(tmpBuf, tmpBuf3, DOWNLOAD_URL_TMPBUF_SIZE - curLen - 1);
               }
            }
         }
         else  // When TimeBasedTestDuration = 0, use file-size based test
         {
            snprintf(tmpBuf, DOWNLOAD_URL_TMPBUF_SIZE, "-m -d %d -u %s -D %d -Z",
                     newObj->DSCP, newObj->downloadURL, loglevel);
         }
         {
            size_t curLen = strlen(cmdLine);
            if (curLen + 1 < DOWNLOAD_DIAG_CMDLINE_SIZE)
            {
               strncat(cmdLine, tmpBuf, DOWNLOAD_DIAG_CMDLINE_SIZE - curLen - 1);
            }
         }

#ifdef BRCM_SPDTEST
         {
            size_t curLen = strlen(cmdLine);
            if (curLen + 1 < DOWNLOAD_DIAG_CMDLINE_SIZE)
            {
               strncat(cmdLine, " -H", DOWNLOAD_DIAG_CMDLINE_SIZE - curLen - 1);
            }
         }
#endif
         CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
      }

      cmsLog_debug("cmdLine=%s", cmdLine);

      rut_sendEventMsgToSsk(CMS_MSG_START_DOWNLOAD_DIAG, EID_DOWNLOAD_DIAG, cmdLine, strlen(cmdLine)+1);
   }
   else if ((cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_REQUESTED) != 0) &&
            (cmsUtl_strcmp(currObj->diagnosticsState,MDMVS_REQUESTED) == 0))
   {
      // Went from Requested to not Requested, means test is complete.
      // Kill the downaloddiag app (just in case), and collect the child.
      cmsLog_notice("state=%s (stop app)", newObj->diagnosticsState);
      rut_sendEventMsgToSsk(CMS_MSG_STOP_DOWNLOAD_DIAG, EID_DOWNLOAD_DIAG, NULL, 0);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(cmdLine);
   return CMSRET_SUCCESS;
}


CmsRet rcl_dev2DownloadPerConnResultObject( _Dev2DownloadPerConnResultObject *newObj,
                                            const _Dev2DownloadPerConnResultObject *currObj,
                                            const InstanceIdStack *iidStack __attribute__((unused)),
                                            char **errorParam __attribute__((unused)),
                                            CmsRet *errorCode __attribute__((unused)))
{
   Dev2IpDiagDownloadObject *downloadObj = NULL;
   InstanceIdStack accentIidStack = EMPTY_INSTANCE_ID_STACK;
   UINT32 flags=OGF_NO_VALUE_UPDATE;
   CmsRet ret;

   cmsLog_debug("===> Enter");
   if (ADD_NEW(newObj, currObj))
   {
      if ((ret = cmsObj_get(MDMOID_DEV2_IP_DIAG_DOWNLOAD, &accentIidStack, flags, (void **) &downloadObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get IpDiagDownload object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      downloadObj->perConnectionResultNumberOfEntries++;

      if ((ret = cmsObj_setFlags(downloadObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set IpDiagDownload object, ret=%d", ret);
         cmsObj_free((void **) &downloadObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &downloadObj);
   }
   else if (DELETE_EXISTING(newObj, currObj))
   {
      if ((ret = cmsObj_get(MDMOID_DEV2_IP_DIAG_DOWNLOAD, &accentIidStack, flags, (void **) &downloadObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get IpDiagDownload object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      downloadObj->perConnectionResultNumberOfEntries--;

      if ((ret = cmsObj_setFlags(downloadObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set IpDiagDownload object, ret=%d", ret);
         cmsObj_free((void **) &downloadObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &downloadObj);
   }

   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2DownloadIncResultObject( _Dev2DownloadIncResultObject *newObj,
                                            const _Dev2DownloadIncResultObject *currObj,
                                            const InstanceIdStack *iidStack __attribute__((unused)),
                                            char **errorParam __attribute__((unused)),
                                            CmsRet *errorCode __attribute__((unused)))
{
   Dev2IpDiagDownloadObject *downloadObj = NULL;
   InstanceIdStack accentIidStack = EMPTY_INSTANCE_ID_STACK;
   UINT32 flags=OGF_NO_VALUE_UPDATE;
   CmsRet ret;

   cmsLog_debug("===> Enter");
   if (ADD_NEW(newObj, currObj))
   {
      if ((ret = cmsObj_get(MDMOID_DEV2_IP_DIAG_DOWNLOAD, &accentIidStack, flags, (void **) &downloadObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get IpDiagDownload object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      downloadObj->incrementalResultNumberOfEntries++; 

      if ((ret = cmsObj_setFlags(downloadObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set IpDiagDownload object, ret=%d", ret);
         cmsObj_free((void **) &downloadObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &downloadObj);
   }
   else if (DELETE_EXISTING(newObj, currObj))
   {
      if ((ret = cmsObj_get(MDMOID_DEV2_IP_DIAG_DOWNLOAD, &accentIidStack, flags, (void **) &downloadObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get IpDiagDownload object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      downloadObj->incrementalResultNumberOfEntries--;

      if ((ret = cmsObj_setFlags(downloadObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set IpDiagDownload object, ret=%d", ret);
         cmsObj_free((void **) &downloadObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &downloadObj);
   }

   return CMSRET_SUCCESS;
}

#endif /* DMP_DEVICE2_DOWNLOAD_1 */


#ifdef DMP_DEVICE2_UDPECHO_1
CmsRet rcl_dev2IpDiagUDPEchoConfigObject( _Dev2IpDiagUDPEchoConfigObject *newObj,
                                          const _Dev2IpDiagUDPEchoConfigObject *currObj,
                                          const InstanceIdStack *iidStack __attribute__((unused)),
                                          char **errorParam __attribute__((unused)),
                                          CmsRet *errorCode __attribute__((unused)))
{
   char buf[BUFLEN_512]={0};
#ifdef SUPPORT_NF_TABLES
    char comment[BUFLEN_128];
#endif

   // Udpecho server writes stats to this object, but no action is needed.
   if (mdmLibCtx.eid == EID_UDPECHO)
      return CMSRET_SUCCESS;

   // DiagnosticsState could have been saved as enabled to config file, so
   // we need to start udpecho server at startup.  Or, it was enabled during
   // runtime.
   if (ENABLE_NEW_OR_ENABLE_EXISTING(newObj, currObj))
   {
      //reset all statistics
      CMSMEM_REPLACE_STRING_FLAGS(newObj->timeFirstPacketReceived, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
      CMSMEM_REPLACE_STRING_FLAGS(newObj->timeLastPacketReceived, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
      newObj->bytesReceived = 0;
      newObj->bytesResponded = 0;
      newObj->packetsReceived = 0;
      newObj->packetsResponded = 0;
      newObj->X_BROADCOM_COM_PacketsRespondedFail = 0;

      // Because it is so inconvenient to translate fullpath to intf name
      // in BDK, just open the firewall hole on all interfaces.
#ifndef SUPPORT_NF_TABLES
      sprintf(buf, "iptables -w -A INPUT -p udp --dport %d -j ACCEPT", newObj->UDPPort);
#else
      snprintf(comment, sizeof(comment), "UDPEchoCfg_%d", newObj->UDPPort);
      sprintf(buf, "nft add rule ip ip_filter Input udp dport %d counter accept comment %s", newObj->UDPPort, comment);
#endif
      rut_doSystemAction("UDPEchoCfg", buf);

      cmsLog_notice("open firewall hole and starting UDP echo service");
      if (cmsMdm_isBdkDiag())
      {
         char tmpBuf[128] = {0};
         snprintf(tmpBuf, sizeof(tmpBuf), "-N");
         rut_sendEventMsgToSsk(CMS_MSG_START_UDPECHO, EID_UDPECHO, tmpBuf, strlen(tmpBuf)+1);
      }
      else
      {
         rut_sendEventMsgToSsk(CMS_MSG_START_UDPECHO, EID_UDPECHO, NULL, 0);
      }
   }

   if (DELETE_OR_DISABLE_EXISTING(newObj, currObj))
   {
      cmsLog_notice("delete firewall rule and stopping UDP echo service");
#ifndef SUPPORT_NF_TABLES
      sprintf(buf, "iptables -w -D INPUT -p udp --dport %d -j ACCEPT", currObj->UDPPort);
      rut_doSystemAction("UDPEchoCfg", buf);
#else
      snprintf(comment, sizeof(comment), "UDPEchoCfg_%d", currObj->UDPPort);
      remove_nft_rules_by_comment("ip ip_filter", "Input", comment); 
#endif
      rut_sendEventMsgToSsk(CMS_MSG_STOP_UDPECHO, EID_UDPECHO, NULL, 0);
   }

   return CMSRET_SUCCESS;
}
#endif /* DMP_DEVICE2_UDPECHO_1 */

#ifdef DMP_DEVICE2_UDPECHODIAG_1
static void updateErrorResult(void)
{
   FILE *fp=NULL;
   char line[1026]={0};

   fp = fopen(TR143_UDPECHO_RESULT_FILE, "w");

   if (fp)
   {
      snprintf(line, 1026, "%s NA 0 0 0 0 0", MDMVS_ERROR_OTHER);
      fputs(line, fp);
      fclose(fp);
   }
   else
   {
      cmsLog_error("cannot open file<%s>", TR143_UDPECHO_RESULT_FILE);
   }
}

CmsRet rcl_dev2UDPEchoDiagObject( _Dev2UDPEchoDiagObject *newObj,
                                  const _Dev2UDPEchoDiagObject *currObj,
                                  const InstanceIdStack *iidStack __attribute__((unused)),
                                  char **errorParam __attribute__((unused)),
                                  CmsRet *errorCode __attribute__((unused)))
{
   char cmdLine[BUFLEN_1024]={0};
   CmsRet ret=CMSRET_SUCCESS;

   cmsLog_notice("Entered:");

   if (ADD_NEW(newObj, currObj)) return CMSRET_SUCCESS;

   if ((mdmLibCtx.eid != EID_SSK) &&
       (mdmLibCtx.eid != EID_DIAG_SSK) &&
       (mdmLibCtx.eid != EID_UDPECHO_DIAG))
   {
      // Normal apps such as tr69c and httpd can only write requested to
      // diagnosticsState.
      if (cmsUtl_strcmp(currObj->diagnosticsState, newObj->diagnosticsState) != 0)
      {
         // diagnosticsState is changed but not to MDMVS_REQUESTED
         if (cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_REQUESTED) != 0)
         {
            cmsLog_debug("Mgmt apps may only write requested to this object");
            ret = CMSRET_INVALID_PARAM_VALUE;
            goto out;
         }
      }
   }

   if (strcmp(newObj->protocolVersion, MDMVS_IPV6) == 0)
   {
      cmsLog_error("IPv6 is not supported now");
      ret = CMSRET_INVALID_PARAM_VALUE;
      goto out;
   }

   /** Whenever the testing is in progress or not,
    *  modifying any of the writable parameters except diagnosticsState,
    *  MUST result in the value of diagnosticsState being set to None.
    */
   if (cmsUtl_strcmp(currObj->diagnosticsState, newObj->diagnosticsState) == 0)
   {
      // If any diagnostics parameter has been changed, Reset diagnosticsState and results
      if (cmsUtl_strcmp(currObj->host, newObj->host) ||
          (currObj->port != newObj->port) ||
          (currObj->numberOfRepetitions != newObj->numberOfRepetitions) ||
          (currObj->timeout != newObj->timeout) ||
          (currObj->interTransmissionTime != newObj->interTransmissionTime) ||
          (currObj->enableIndividualPacketResults !=
                                     newObj->enableIndividualPacketResults) ||
          (currObj->dataBlockSize != newObj->dataBlockSize))
      {
         cmsLog_notice("reset all statistics and perConnectionResult(s)");
         //reset all statistics
         newObj->successCount = 0;
         newObj->failureCount = 0;
         newObj->averageResponseTime = 0;
         newObj->minimumResponseTime = 0;
         newObj->maximumResponseTime = 0;

         if (!cmsUtl_strcmp(currObj->diagnosticsState, MDMVS_REQUESTED))
         {
            cmsLog_notice("state=%s (stop app)", newObj->diagnosticsState);
            rut_sendEventMsgToSsk(CMS_MSG_STOP_UDPECHO_DIAG, EID_UDPECHO_DIAG,
                                  NULL, 0);
         }

         // reset diagnosticsState to None
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->diagnosticsState, MDMVS_NONE,
                                           mdmLibCtx.allocFlags);
      }
   }

   /* When udpecho diag is running, it will set intermediate results to
    * this object with diagnosticsState == MDMVS_REQUESTED.  So only start a
    * new download diag app running when the diagnosticsState goes from
    * not-Requested to Requested. */
   if ((cmsUtl_strcmp(newObj->diagnosticsState,MDMVS_REQUESTED) == 0) &&
       (cmsUtl_strcmp(currObj->diagnosticsState,MDMVS_REQUESTED) != 0))
   {
      if (IS_EMPTY_STRING(newObj->host) || *newObj->host == '-' || !genutil_validateServerAddress(newObj->host))
      {
         cmsLog_error("host is empty or invalid");
         ret = CMSRET_INVALID_PARAM_VALUE;
         goto out;
      }

      if (newObj->port < 1)
      {
         cmsLog_error("invalid port number");
         ret = CMSRET_INVALID_PARAM_VALUE;
         goto out;
      }

      if (newObj->timeout < 1)
      {
         cmsLog_error("invalid timeout value");
         ret = CMSRET_INVALID_PARAM_VALUE;
         goto out;
      }

      // delete previous test results
      unlink(TR143_UDPECHO_RESULT_FILE);

      if (cmsMdm_isBdkDiag())
      {
         char triesStr[32] = {0};
         char waitTimeStr[32] = {0};

         if (newObj->numberOfRepetitions > 0)
         {
            snprintf(triesStr, sizeof(triesStr), "-n %d",
                     newObj->numberOfRepetitions);
         }

         if (newObj->interTransmissionTime > 0)
         {
            snprintf(waitTimeStr, sizeof(waitTimeStr), "-i %d",
                     newObj->interTransmissionTime);
         }

         snprintf(cmdLine, sizeof(cmdLine), "-N -p %d -t %d %s %s -s %s ",
                  newObj->port, newObj->timeout, triesStr, waitTimeStr,
                  newObj->host);
      }

      cmsLog_debug("cmdLine=%s", cmdLine);

      rut_sendEventMsgToSsk(CMS_MSG_START_UDPECHO_DIAG, EID_UDPECHO_DIAG,
                            cmdLine, strlen(cmdLine)+1);
   }
   else if ((cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_REQUESTED) != 0) &&
            (cmsUtl_strcmp(currObj->diagnosticsState,MDMVS_REQUESTED) == 0))
   {
      // Went from Requested to not Requested, means test is complete.
      // Kill the udpechodiag app (just in case), and collect the child.
      cmsLog_notice("state=%s (stop app)", newObj->diagnosticsState);
      rut_sendEventMsgToSsk(CMS_MSG_STOP_UDPECHO_DIAG, EID_UDPECHO_DIAG,
                            NULL, 0);
   }

out:
   if (ret != CMSRET_SUCCESS)
   {
      updateErrorResult();
   }

   return ret;
}
#endif

static bool rcl_validateCommaSeparatedServerList(const char *list, const char *fieldName)
{
   char tempBuf[BUFLEN_2048] = {0};
   char *saveptr;
   char *token;

   if (IS_EMPTY_STRING(list))
   {
       return false;
   }

   if (strlen(list) >= sizeof(tempBuf))
   {
       cmsLog_error("%s length exceeds max buffer size %zu", list, sizeof(tempBuf) - 1);
       return false;
   }

   strncpy(tempBuf, list, sizeof(tempBuf)-1);
   token = strtok_r(tempBuf, ",", &saveptr);
   while (token != NULL)
   {
      char *p;

      //valid ip address:  <IPv4>, <IPv4>:<port>, <IPv6>, or [<IPv6>]:<port>
      if (token[0] == '[')
      {
         memmove(token, token + 1, strlen(token));
         if ((p = strchr(token, ']')) != NULL)
         {
            memmove(p, p + 1, strlen(p));
         }
         else
         {
            cmsLog_error("Invalid host in %s: %s", fieldName, token);
            return false;
         }
      }

      if (*token == '-' || !genutil_validateServerAddress(token))
      {
         cmsLog_error("Invalid host in %s: %s", fieldName, token);
         return false;
      }
      token = strtok_r(NULL, ",", &saveptr);
   }

   return true;
}

#ifdef DMP_DEVICE2_IPLAYERCAPACITYTEST_1
CmsRet rcl_dev2IpDiagIPCapObject( _Dev2IpDiagIPCapObject *newObj,
                const _Dev2IpDiagIPCapObject *currObj,
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   Dev2IpDiagIPCapIncResObject *incResObj = NULL;
   InstanceIdStack incResIidStack = EMPTY_INSTANCE_ID_STACK;
   char cmdLine[4096]={0};
   char bimodalBuf[16]={0};
   int startSendingRate = 0;
   
   cmsLog_notice("Entered:");

   if (ADD_NEW(newObj, currObj)) return CMSRET_SUCCESS;

   if ((mdmLibCtx.eid != EID_SSK) &&
       (mdmLibCtx.eid != EID_DIAG_SSK))
   {
      // Normal apps such as tr69c and httpd can only write requested to
      // diagnosticsState.
      if (cmsUtl_strcmp(currObj->diagnosticsState, newObj->diagnosticsState) != 0)
      {
         // diagnosticsState is changed but not to MDMVS_REQUESTED
         if (cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_REQUESTED) != 0)
         {
            cmsLog_error("Mgmt apps may only write requested to this object");
            return CMSRET_INVALID_PARAM_VALUE;
         }
      }
   }

   /** Whenever the testing is in progress or not,
    *  modifying any of the writable parameters except diagnosticsState,
    *  MUST result in the value of diagnosticsState being set to None.
    */
   if (cmsUtl_strcmp(currObj->diagnosticsState, newObj->diagnosticsState) == 0)
   {
      // If any diagnostics parameter has been changed, Reset diagnosticsState and ressults
      if (cmsUtl_strcmp(currObj->role, newObj->role) ||
          cmsUtl_strcmp(currObj->serverList, newObj->serverList) ||
          (currObj->flowCount != newObj->flowCount) ||
          (currObj->maximumFlows != newObj->maximumFlows) ||
          (currObj->authenticationEnabled != newObj->authenticationEnabled) ||
          cmsUtl_strcmp(currObj->authenticationCode, newObj->authenticationCode) ||
          cmsUtl_strcmp(currObj->authenticationAlias, newObj->authenticationAlias) ||
          cmsUtl_strcmp(currObj->authenticationKeyFileLocation, newObj->authenticationKeyFileLocation) ||
          (currObj->localInterfaceRateIncluded != newObj->localInterfaceRateIncluded) ||
          (currObj->retryThresh != newObj->retryThresh) ||
          (currObj->maximumTestBandwidth != newObj->maximumTestBandwidth) ||
          (currObj->startSendingRateIndex != newObj->startSendingRateIndex) ||
          cmsUtl_strcmp(currObj->rateAdjAlgorithm, newObj->rateAdjAlgorithm) ||
          (currObj->MTU != newObj->MTU) ||
          (currObj->jumboFramesPermitted != newObj->jumboFramesPermitted) ||
          (currObj->DSCP != newObj->DSCP) ||
          cmsUtl_strcmp(currObj->testType, newObj->testType) ||
          (currObj->IPDVEnable != newObj->IPDVEnable) ||
          (currObj->testSubInterval != newObj->testSubInterval) ||
          (currObj->statusFeedbackInterval != newObj->statusFeedbackInterval) ||
          (currObj->lowerThresh != newObj->lowerThresh) ||
          (currObj->upperThresh != newObj->upperThresh) ||
          (currObj->highSpeedDelta != newObj->highSpeedDelta) ||
          (currObj->slowAdjThresh != newObj->slowAdjThresh))
      {
         //reset all statistics
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->BOMTime, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->EOMTime, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->timeOfMax, UNKNOWN_DATETIME_STRING, mdmLibCtx.allocFlags);
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->maxIPLayerCapacity, "0", mdmLibCtx.allocFlags);
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->lossRatioAtMax, "0", mdmLibCtx.allocFlags);
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->RTTRangeAtMax, "0", mdmLibCtx.allocFlags);
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->PDVRangeAtMax, "0", mdmLibCtx.allocFlags);
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->minOnewayDelayAtMax, "0", mdmLibCtx.allocFlags);
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->reorderedRatioAtMax, "0", mdmLibCtx.allocFlags);
         newObj->tmaxUsed = newObj->testInterval = newObj->incrementalResultNumberOfEntries = newObj->tmaxRTTUsed  = newObj->timestampResolutionUsed = 0;

         // The test is in progress, stop it.
         if (!strcmp(currObj->diagnosticsState, MDMVS_REQUESTED))
         {
            cmsLog_notice("state=%s (stop udpst)", newObj->diagnosticsState);
            rut_sendEventMsgToSsk(CMS_MSG_STOP_OBUDPST, EID_OBUDPST, NULL, 0);
         }

         // reset diagnosticsState to None
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->diagnosticsState, MDMVS_NONE, mdmLibCtx.allocFlags);
      }
   }

   /* only start a new upload diag app running when the diagnosticsState goes from not-Requested to Requested. */
   if ((cmsUtl_strcmp(newObj->diagnosticsState,MDMVS_REQUESTED) == 0) &&
       (cmsUtl_strcmp(currObj->diagnosticsState,MDMVS_REQUESTED) != 0))
   {
      // delete previous test results
      unlink(UDPST_DIAG_RESULT_FILE);
     
      if (IS_EMPTY_STRING(newObj->serverList))
      {
         cmsLog_error("serverList is empty");
         return CMSRET_INVALID_PARAM_VALUE;
      }

      if (newObj->maximumFlows > 24 || newObj->maximumFlows < newObj->flowCount)
      {
         cmsLog_error("invalid flow count, maximumFlows %d, flowCount %d", newObj->maximumFlows, newObj->flowCount);
         return CMSRET_INVALID_PARAM_VALUE;
      }

      if (newObj->numberTestSubIntervals < 5 || newObj->numberTestSubIntervals > 3600)
      {
         cmsLog_error("numberTestSubIntervals %d out-of-range (5-3600)", newObj->numberTestSubIntervals);
         return CMSRET_INVALID_PARAM_VALUE;
      }

      /** delete all previous result objects. */
      while (cmsObj_getNextFlags(MDMOID_IP_CAP_INC_RES, &incResIidStack, OGF_NO_VALUE_UPDATE, (void **)&incResObj) == CMSRET_SUCCESS)
      {
         cmsObj_deleteInstance(MDMOID_IP_CAP_INC_RES, &incResIidStack);
         cmsObj_free((void **) &incResObj);
         INIT_INSTANCE_ID_STACK(&incResIidStack);
      }
      newObj->incrementalResultNumberOfEntries = 0;
         
      if (newObj->numberFirstModeTestSubIntervals)
      {
         snprintf(bimodalBuf, sizeof(bimodalBuf), "-i %d", newObj->numberFirstModeTestSubIntervals);
      }
      
      char rateBuf[128] = {0};
      if (newObj->startSendingRateIndex > 0) {
          snprintf(rateBuf, sizeof(rateBuf), "-I %d", newObj->startSendingRateIndex);
      } else {
          startSendingRate = newObj->startSendingRate > 1000 ? (1000 + ((newObj->startSendingRate - 1000) / 100)) : (newObj->startSendingRate / 1000);
          snprintf(rateBuf, sizeof(rateBuf), "-I %s%d", cmsUtl_strcmp(newObj->testType, MDMVS_SEARCH)?"":"@", startSendingRate);
      }
      
      char authBuf[512] = {0};
      if (newObj->authenticationEnabled) {
          if (!IS_EMPTY_STRING(newObj->authenticationKeyFileLocation)) {
              if (!genutil_validateFilePath(newObj->authenticationKeyFileLocation)) {
                  cmsLog_error("Invalid authenticationKeyFileLocation");
                  return CMSRET_INVALID_PARAM_VALUE;
              }
              snprintf(authBuf, sizeof(authBuf), "-K %s", newObj->authenticationKeyFileLocation);
          } else {
              if (!IS_EMPTY_STRING(newObj->authenticationCode)) {
                  if (!genutil_validatePassword(newObj->authenticationCode)) {
                      cmsLog_error("Invalid authenticationCode");
                      return CMSRET_INVALID_PARAM_VALUE;
                  }
              }
              if (!IS_EMPTY_STRING(newObj->authenticationAlias)) {
                  if (!genutil_validateCmdArg(newObj->authenticationAlias)) {
                      cmsLog_error("Invalid authenticationAlias");
                      return CMSRET_INVALID_PARAM_VALUE;
                  }
              }

              if (!IS_EMPTY_STRING(newObj->authenticationCode) && !IS_EMPTY_STRING(newObj->authenticationAlias)) {
                  snprintf(authBuf, sizeof(authBuf), "-a %s -y %s", newObj->authenticationCode, newObj->authenticationAlias);
              } else if (!IS_EMPTY_STRING(newObj->authenticationCode)) {
                  snprintf(authBuf, sizeof(authBuf), "-a %s", newObj->authenticationCode);
              } else if (!IS_EMPTY_STRING(newObj->authenticationAlias)) {
                  snprintf(authBuf, sizeof(authBuf), "-y %s", newObj->authenticationAlias);
              }
          }
      }

      char serverBuf[BUFLEN_2048] = {0};
      if (!IS_EMPTY_STRING(newObj->serverList)) {
          if (!rcl_validateCommaSeparatedServerList(newObj->serverList, "serverList")) {
              return CMSRET_INVALID_PARAM_VALUE;
          }

          // If valid, format it by replacing commas with spaces
          strncpy(serverBuf, newObj->serverList, sizeof(serverBuf)-1);
          char *p = serverBuf;
          while (*p) {
              if (*p == ',') *p = ' ';
              p++;
          }
      }
      
      char algoBuf[128] = {0};
      if (!IS_EMPTY_STRING(newObj->rateAdjAlgorithm)) {
          if (strcmp(newObj->rateAdjAlgorithm, "B") != 0 && strcmp(newObj->rateAdjAlgorithm, "C") != 0) {
              cmsLog_error("Invalid rateAdjAlgorithm");
              return CMSRET_INVALID_PARAM_VALUE;
          }
          snprintf(algoBuf, sizeof(algoBuf), "-A %s", newObj->rateAdjAlgorithm);
      }
      
      char bwBuf[128] = {0};
      if (newObj->maximumTestBandwidth > 0) {
          snprintf(bwBuf, sizeof(bwBuf), "-B %d", newObj->maximumTestBandwidth);
      }

      char flowBuf[16] = {0};
      if (newObj->flowCount > 0) {
          snprintf(flowBuf, sizeof(flowBuf), "-C %d-%d", newObj->flowCount, newObj->maximumFlows);
      }

      snprintf(cmdLine, sizeof(cmdLine), "%s %s -m %d %s %s -P %d -t %d -F %d -L %d -U %d -h %d -c %d -q %d -f %s %s %s %s %s %s %s %s %s %s %s %s",
               cmsUtl_strcmp(newObj->role,MDMVS_RECEIVER)?"-u":"-d", 
               newObj->jumboFramesPermitted?"":"-j",
               newObj->DSCP,  //m
               newObj->IPDVEnable?"-o":"",
               newObj->IPRREnable?"":"-R",
               newObj->testSubInterval/1000,  //P
               newObj->testSubInterval/1000*newObj->numberTestSubIntervals, //t
               newObj->statusFeedbackInterval,  //F
               newObj->lowerThresh, //L
               newObj->upperThresh, //U
               newObj->highSpeedDelta,  //h
               newObj->slowAdjThresh,  //c
               newObj->seqErrThresh,   //q
               UDPST_DIAG_RESULT_FILE, //f
               flowBuf, //C
               rateBuf,  //I
               cmsUtl_strcmp(newObj->protocolVersion, MDMVS_ANY)?(cmsUtl_strcmp(newObj->protocolVersion, MDMVS_IPV4)?"-6":"-4"):"", 
               cmsUtl_strcmp(newObj->UDPPayloadContent, "random")?"":"-X", 
               bimodalBuf,
               newObj->localInterfaceRateIncluded ? "-M" : "",
               authBuf,
               algoBuf,
               bwBuf,
               serverBuf,
               cmsMdm_isBdkDiag()?"fromBDK":"fromCMS");

      cmsLog_debug("cmdLine=%s", cmdLine);

      rut_sendEventMsgToSsk(CMS_MSG_START_OBUDPST, EID_OBUDPST, cmdLine, strlen(cmdLine)+1);
   }
   else if ((cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_REQUESTED) != 0) &&
            (cmsUtl_strcmp(currObj->diagnosticsState,MDMVS_REQUESTED) == 0))
   {
      // Went from Requested to not Requested, means test is complete.
      // Kill the udpst app (just in case), and collect the child.
      cmsLog_notice("state=%s (stop app)", newObj->diagnosticsState);
      rut_sendEventMsgToSsk(CMS_MSG_STOP_OBUDPST, EID_OBUDPST, NULL, 0);
   }

   return CMSRET_SUCCESS;
}                


CmsRet rcl_dev2IpDiagIPCapModResObject( _Dev2IpDiagIPCapModResObject *newObj,
                const _Dev2IpDiagIPCapModResObject *currObj,
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   Dev2IpDiagIPCapObject *ipCapObj = NULL;
   InstanceIdStack accentIidStack = EMPTY_INSTANCE_ID_STACK;
   UINT32 flags=OGF_NO_VALUE_UPDATE;
   CmsRet ret;

   cmsLog_debug("===> Enter");
   
   if (ADD_NEW(newObj, currObj))
   {
      if ((ret = cmsObj_get(MDMOID_IP_CAP, &accentIidStack, flags, (void **) &ipCapObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get ipCapObj object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      ipCapObj->modalResultNumberOfEntries++;

      if ((ret = cmsObj_setFlags(ipCapObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set ipCapObj object, ret=%d", ret);
         cmsObj_free((void **) &ipCapObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &ipCapObj);
   }
   else if (DELETE_EXISTING(newObj, currObj))
   {
      if ((ret = cmsObj_get(MDMOID_IP_CAP, &accentIidStack, flags, (void **) &ipCapObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get ipCapObj object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      ipCapObj->modalResultNumberOfEntries--;

      if ((ret = cmsObj_setFlags(ipCapObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set ipCapObj object, ret=%d", ret);
         cmsObj_free((void **) &ipCapObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &ipCapObj);
   }

   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2IpDiagIPCapIncResObject( _Dev2IpDiagIPCapIncResObject *newObj,
                const _Dev2IpDiagIPCapIncResObject *currObj,
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   Dev2IpDiagIPCapObject *ipCapObj = NULL;
   InstanceIdStack accentIidStack = EMPTY_INSTANCE_ID_STACK;
   UINT32 flags=OGF_NO_VALUE_UPDATE;
   CmsRet ret;

   cmsLog_debug("===> Enter");
   
   if (ADD_NEW(newObj, currObj))
   {
      if ((ret = cmsObj_get(MDMOID_IP_CAP, &accentIidStack, flags, (void **) &ipCapObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get ipCapObj object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      ipCapObj->incrementalResultNumberOfEntries++;

      if ((ret = cmsObj_setFlags(ipCapObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set ipCapObj object, ret=%d", ret);
         cmsObj_free((void **) &ipCapObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &ipCapObj);
   }
   else if (DELETE_EXISTING(newObj, currObj))
   {
      if ((ret = cmsObj_get(MDMOID_IP_CAP, &accentIidStack, flags, (void **) &ipCapObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get ipCapObj object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      ipCapObj->incrementalResultNumberOfEntries--;

      if ((ret = cmsObj_setFlags(ipCapObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set ipCapObj object, ret=%d", ret);
         cmsObj_free((void **) &ipCapObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &ipCapObj);
   }

   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2IpDiagIPCapAuthCodeObject( _Dev2IpDiagIPCapAuthCodeObject *newObj,
                const _Dev2IpDiagIPCapAuthCodeObject *currObj,
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   Dev2IpDiagIPCapObject *ipCapObj = NULL;
   InstanceIdStack accentIidStack = EMPTY_INSTANCE_ID_STACK;
   UINT32 flags=OGF_NO_VALUE_UPDATE;
   CmsRet ret;

   cmsLog_debug("===> Enter");
   
   if (ADD_NEW(newObj, currObj))
   {
      if ((ret = cmsObj_get(MDMOID_IP_CAP, &accentIidStack, flags, (void **) &ipCapObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get ipCapObj object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      ipCapObj->IPLayerCapacityAuthCodeNumberOfEntries++;

      if ((ret = cmsObj_setFlags(ipCapObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set ipCapObj object, ret=%d", ret);
         cmsObj_free((void **) &ipCapObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &ipCapObj);
   }
   else if (DELETE_EXISTING(newObj, currObj))
   {
      if ((ret = cmsObj_get(MDMOID_IP_CAP, &accentIidStack, flags, (void **) &ipCapObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not get ipCapObj object, ret=%d", ret);
         return CMSRET_INTERNAL_ERROR;
      }

      ipCapObj->IPLayerCapacityAuthCodeNumberOfEntries--;

      if ((ret = cmsObj_setFlags(ipCapObj, &accentIidStack, OSF_NO_RCL_CALLBACK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set ipCapObj object, ret=%d", ret);
         cmsObj_free((void **) &ipCapObj);
         return CMSRET_INTERNAL_ERROR;
      }

      cmsObj_free((void **) &ipCapObj);
   }

   return CMSRET_SUCCESS;
}
#endif

#ifdef DMP_DEVICE2_SERVERSELECTIONDIAG_1
CmsRet rcl_dev2IpDiagServerSelectionObject( _Dev2IpDiagServerSelectionObject *newObj,
                                            const _Dev2IpDiagServerSelectionObject *currObj,
                                            const InstanceIdStack *iidStack __attribute__((unused)),
                                            char **errorParam __attribute__((unused)),
                                            CmsRet *errorCode __attribute__((unused)))
{
   char cmdLine[BUFLEN_1024]={0};
   CmsRet ret=CMSRET_SUCCESS;

   cmsLog_debug("Entered:");

   if (ADD_NEW(newObj, currObj)) return CMSRET_SUCCESS;

   if ((mdmLibCtx.eid != EID_SSK) &&
       (mdmLibCtx.eid != EID_DIAG_SSK) &&
       (mdmLibCtx.eid != EID_SERVERSELECTION_DIAG))
   {
      // Normal apps such as tr69c and httpd can only write requested to
      // diagnosticsState.
      if (cmsUtl_strcmp(currObj->diagnosticsState, newObj->diagnosticsState) != 0)
      {
         // diagnosticsState is changed but not to MDMVS_REQUESTED
         if (cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_REQUESTED) != 0)
         {
            cmsLog_error("Mgmt apps may only write requested to this object");
            ret = CMSRET_INVALID_PARAM_VALUE;
            goto out;
         }
      }
   }

   /** Whenever the testing is in progress or not,
    *  modifying any of the writable parameters except diagnosticsState,
    *  MUST result in the value of diagnosticsState being set to None.
    */
   if (cmsUtl_strcmp(currObj->diagnosticsState, newObj->diagnosticsState) == 0)
   {
      // If any diagnostics parameter has been changed, Reset diagnosticsState and results
      if (cmsUtl_strcmp(currObj->hostList, newObj->hostList) ||
          cmsUtl_strcmp(currObj->interface, newObj->interface) ||
          cmsUtl_strcmp(currObj->protocolVersion, newObj->protocolVersion) ||
          cmsUtl_strcmp(currObj->protocol, newObj->protocol) ||
          (currObj->numberOfRepetitions != newObj->numberOfRepetitions) ||
          (currObj->timeout != newObj->timeout))
      {
         cmsLog_notice("reset all statistics and perConnectionResult(s)");
         //reset all statistics
         newObj->averageResponseTime = 0;
         newObj->minimumResponseTime = 0;
         newObj->maximumResponseTime = 0;

         if (!cmsUtl_strcmp(currObj->diagnosticsState, MDMVS_REQUESTED))
         {
            cmsLog_notice("state=%s (stop app)", newObj->diagnosticsState);
            rut_sendEventMsgToSsk(CMS_MSG_STOP_SERVERSELECTION_DIAG, EID_SERVERSELECTION_DIAG,
                                  NULL, 0);
         }

         // reset diagnosticsState to None
         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->diagnosticsState, MDMVS_NONE,
                                           mdmLibCtx.allocFlags);
      }
   }

   /* When serverselect diag is running, it will set intermediate results to
    * this object with diagnosticsState == MDMVS_REQUESTED.  So only start a
    * new download diag app running when the diagnosticsState goes from
    * not-Requested to Requested. */
   if ((cmsUtl_strcmp(newObj->diagnosticsState,MDMVS_REQUESTED) == 0) &&
       (cmsUtl_strcmp(currObj->diagnosticsState,MDMVS_REQUESTED) != 0))
   {
      if (IS_EMPTY_STRING(newObj->hostList))
      {
         cmsLog_error("hostList is empty");
         ret = CMSRET_INVALID_PARAM_VALUE;
         goto out;
      }

      if (!rcl_validateCommaSeparatedServerList(newObj->hostList, "hostList"))
      {
         ret = CMSRET_INVALID_PARAM_VALUE;
         goto out;
      }

      if (IS_EMPTY_STRING(newObj->protocol) ||
          (cmsUtl_strcmp(newObj->protocol, MDMVS_ICMP) != 0 &&
           cmsUtl_strcmp(newObj->protocol, MDMVS_UDP_ECHO) != 0))
      {
         cmsLog_error("protocol must be either '%s' or '%s', got '%s'",
                      MDMVS_ICMP, MDMVS_UDP_ECHO,
                      newObj->protocol ? newObj->protocol : "");
         ret = CMSRET_INVALID_PARAM_VALUE;
         goto out;
      }

      if (newObj->timeout < 1)
      {
         cmsLog_error("invalid timeout value");
         ret = CMSRET_INVALID_PARAM_VALUE;
         goto out;
      }

      // delete previous test results
      unlink(TR143_SERVERSELECT_RESULT_FILE);

      if (cmsMdm_isBdkDiag())
      {
         // in BDK mode, this code should only run in the diag component,
         // so send responses to diag_ssk.
         char tmpBuf[128] = {0};
         snprintf(tmpBuf, sizeof(tmpBuf), "-N ");
         strncat(cmdLine, tmpBuf, sizeof(cmdLine)-1);
      }

      {
         char tmpBuf[1024] = {0};
         snprintf(tmpBuf, sizeof(tmpBuf), "-c %d -t %d -P %s -S %s",
                  (int)newObj->numberOfRepetitions,
                  (int)newObj->timeout,
                  newObj->protocol,
                  newObj->hostList);
         strncat(cmdLine, tmpBuf, sizeof(cmdLine)-1);
      }
      cmsLog_debug("cmdLine=%s", cmdLine);

      rut_sendEventMsgToSsk(CMS_MSG_START_SERVERSELECTION_DIAG, EID_SERVERSELECTION_DIAG,
                            cmdLine, strlen(cmdLine)+1);
   }
   else if ((cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_REQUESTED) != 0) &&
            (cmsUtl_strcmp(currObj->diagnosticsState,MDMVS_REQUESTED) == 0))
   {
      // Went from Requested to not Requested, means test is complete.
      // Kill the serverselect app (just in case), and collect the child.
      cmsLog_notice("state=%s (stop app)", newObj->diagnosticsState);
      rut_sendEventMsgToSsk(CMS_MSG_STOP_SERVERSELECTION_DIAG, EID_SERVERSELECTION_DIAG,
                            NULL, 0);
   }

out:
   if (ret != CMSRET_SUCCESS)
   {
      FILE *fp=NULL;
      char line[1026]={0};

      fp = fopen(TR143_SERVERSELECT_RESULT_FILE, "w");

      if (fp)
      {
         snprintf(line, 1026, "%s NA 0 0 0 NA 0", MDMVS_ERROR_OTHER);
         fputs(line, fp);
         fclose(fp);
      }
      else
      {
         cmsLog_error("cannot open file<%s>", TR143_SERVERSELECT_RESULT_FILE);
      }
   }

   return ret;
}
#endif /* DMP_DEVICE2_SERVERSELECTIONDIAG_1 */

#endif    /* DMP_DEVICE2_BASELINE_1 */
