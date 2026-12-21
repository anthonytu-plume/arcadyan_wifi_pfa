/* 
* <:copyright-BRCM:2011:proprietary:standard
* 
*    Copyright (c) 2011 Broadcom 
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


#ifdef DMP_DEVICE2_BASELINE_1

#include "cms.h"
#include "cms_util.h"
#include "cms_msg.h"
#include "cms_obj.h"
#include "cms_lck.h"
#include "prctl.h"
#include "ssk_util.h"

void processStartWlDiag_dev2(const CmsMsgHeader *msg)
{
   char cmdLine[1024] = {0};
   SINT32 pid = -1;
   CmsRet ret;

   cmsLog_notice("Entered: cmdLine=%s", (char *)(msg+1));

   ret = sskUtil_launchApp("wlDiagnostic", cmdLine, &pid);
   if (ret == CMSRET_SUCCESS)
   {
      Dev2WifiNeighboringwifidiagnosticObject *wifiDiag = NULL;
      InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
      // save pid to object
      // use auto-locking
      if ((ret = cmsObj_get(MDMOID_DEV2_WIFI_NEIGHBORINGWIFIDIAGNOSTIC, &iidStack,
                            OGF_NO_VALUE_UPDATE, (void **) &wifiDiag)) == CMSRET_SUCCESS)
      {
         wifiDiag->X_BROADCOM_COM_Pid = pid;

         // We just want to set the pid into the MDM, but do not want to trigger
         // any actions in the RCL handler function.
         ret = cmsObj_setFlags(wifiDiag, &iidStack, OSF_NO_RCL_CALLBACK);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("set of wifiDiag failed, ret=%d", ret);
         }

         cmsObj_free((void **) &wifiDiag);
      }
   }

   return;
}

void processStopWlDiag_dev2(void)
{
   Dev2WifiNeighboringwifidiagnosticObject *wifiDiag = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   // use auto-locking
   // Just want to get the pid, no need to update any params.
   if ((ret = cmsObj_get(MDMOID_DEV2_WIFI_NEIGHBORINGWIFIDIAGNOSTIC, &iidStack,
                         OGF_NO_VALUE_UPDATE, (void **) &wifiDiag)) == CMSRET_SUCCESS)
   {
      if (wifiDiag->X_BROADCOM_COM_Pid > -1)
      {
         sskUtil_terminateApp(wifiDiag->X_BROADCOM_COM_Pid);
         wifiDiag->X_BROADCOM_COM_Pid = -1;
         ret = cmsObj_setFlags(wifiDiag, &iidStack, OSF_NO_RCL_CALLBACK);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("set of wifiDiag failed, ret=%d", ret);
         }
      }

      cmsObj_free((void **) &wifiDiag);
   }

   return;
}

void processWlDiagComplete_dev2(void)
{
   Dev2WifiNeighboringwifidiagnosticObject *wifiDiag = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   cmsLog_notice("Entered");
   
   // use auto-locking
   // Doing a get will trigger the STL handler function to read the results
   // file and update the object.
   if ((ret = cmsObj_get(MDMOID_DEV2_WIFI_NEIGHBORINGWIFIDIAGNOSTIC, &iidStack, 0,
                         (void **) &wifiDiag)) == CMSRET_SUCCESS)
   {
      cmsLog_notice("status=%s", wifiDiag->diagnosticsState);
      cmsObj_free((void **) &wifiDiag);
   }

   return;
}

#endif   /* DMP_DEVICE2_BASELINE_1 */

