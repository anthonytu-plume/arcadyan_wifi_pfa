/*
* <:copyright-BRCM:2014:proprietary:standard
*
*    Copyright (c) 2014 Broadcom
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

#ifdef DMP_DEVICE2_WIFIACCESSPOINT_1
#include "cms.h"
#include "cms_util.h"
#include "cms_core.h"

#include "rut2_wifi.h"
#include "ssk.h"

#ifdef BUILD_BRCM_UNFWLCFG


/*!\file ssk2_wifi.c
 * \brief This file contains helper functions UNFWLCFG wifi in TR181 mode
 *        which should be exectued by ssk (not wlssk or wlmdm) in the
 *        sysmgmt component.
 *
 */

#include "qdm_wifi.h"

// in rut2_bridging.c
#if defined(DMP_DEVICE2_BRIDGE_1)
extern CmsRet rutBridge_addFullPathToBridge_dev2(const char *fullPath, const char *brIntfName);
extern void rutBridge_deleteIntfNameFromBridge_dev2(const char *intfName);
#endif

void processWifiBridgeRequest_dev2(const char *wifiIntfName,
                                   const char *reqBrName)
{
   InstanceIdStack iidStack=EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack sub_iidStack=EMPTY_INSTANCE_ID_STACK;
   char *ssidFullpath=NULL;
   Dev2WifiSsidObject *ssidObj=NULL;
   Dev2BridgeObject *brObj = NULL;
   Dev2BridgePortObject *brPortObj = NULL;
   UBOOL8 found = FALSE;
   UBOOL8 sub_found = FALSE;
   CmsRet ret=CMSRET_SUCCESS;

   cmsLog_notice("Entered: wifiIntfName=%s reqBrName=%s",
                 wifiIntfName, reqBrName);

   // See if the wifi interface is already under the requested bridge.
   while (!found &&
          !IS_EMPTY_STRING(reqBrName) &&
          cmsObj_getNextFlags(MDMOID_DEV2_BRIDGE, &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **) &brObj) == CMSRET_SUCCESS)
   {
      if (0 == cmsUtl_strcmp(brObj->X_BROADCOM_COM_IfName, reqBrName))
      {
         // Found the right bridge, now check the ports
         found = TRUE;
         INIT_INSTANCE_ID_STACK(&sub_iidStack);
         while (!sub_found &&
                cmsObj_getNextInSubTree(MDMOID_DEV2_BRIDGE_PORT, &iidStack,
                                        &sub_iidStack,
                                        (void **)&brPortObj) == CMSRET_SUCCESS)
         {
            if ((0 == cmsUtl_strcmp(brPortObj->name, wifiIntfName)))
            {
               sub_found = TRUE;
            }
            cmsObj_free((void **)&brPortObj);
         }
      }
      cmsObj_free((void **)&brObj);
   }

   if (sub_found)
   {
      cmsLog_debug("%s is already in bridge %s, no action needed",
                   wifiIntfName, reqBrName);
      return;
   }

   // At this point, we know the wifi port is not under the correct bridge.
   // Find it and remove it from bridge.  Note this algorithm works
   // even if reqBrName is empty string.
   found = FALSE;
   INIT_INSTANCE_ID_STACK(&iidStack);
   while (!found &&
          cmsObj_getNextFlags(MDMOID_DEV2_BRIDGE_PORT, &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **) &brPortObj) == CMSRET_SUCCESS)
   {
      if ((0 == cmsUtl_strcmp(brPortObj->name, wifiIntfName)))
      {
         found = TRUE;
         cmsLog_notice("deleting %s from its current bridge", wifiIntfName);
#if defined(DMP_DEVICE2_BRIDGE_1)
         rutBridge_deleteIntfNameFromBridge_dev2(brPortObj->name);
#endif
      }
      cmsObj_free((void **)&brPortObj);
   }

   // If reqBrName is empty string, do not attach to any bridge.
   if (IS_EMPTY_STRING(reqBrName))
   {
      cmsLog_debug("%s has no reqBrName, return", wifiIntfName);
      return; 
   }

   // Now we need to add wifiIntfName to reqBrName.
   // First generate the fullpath to the SSID.
   found = FALSE;
   INIT_INSTANCE_ID_STACK(&iidStack);
   while (!found &&
          cmsObj_getNextFlags(MDMOID_DEV2_WIFI_SSID, &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **) &ssidObj) == CMSRET_SUCCESS)
   {
      if (0 == cmsUtl_strcmp(ssidObj->name, wifiIntfName))
      {
         MdmPathDescriptor ssidPathDesc=EMPTY_PATH_DESCRIPTOR;
         ssidPathDesc.oid = MDMOID_DEV2_WIFI_SSID;
         ssidPathDesc.iidStack = iidStack;

         ret = cmsMdm_pathDescriptorToFullPathNoEndDot(&ssidPathDesc,
                                                       &ssidFullpath);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Could not create fullpath to %s, ret=%d",
                         cmsMdm_dumpIidStack(&iidStack), ret);
         }
         found = TRUE;
      }
      cmsObj_free((void **)&ssidObj);
   }

   if  (!found || ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not find ssid %s or conversion error %d",
                   wifiIntfName, ret);
      return;
   }

   // Use rut function to add this wifi interface to bridge 
#if defined(DMP_DEVICE2_BRIDGE_1)
   ret = rutBridge_addFullPathToBridge_dev2(ssidFullpath, reqBrName);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("rutBridge_addFullPathToBridge(%s,%s) failed, ret=%d",
                      ssidFullpath, reqBrName, ret);
   }
#endif
   CMSMEM_FREE_BUF_AND_NULL_PTR(ssidFullpath);
   return;
}


void processBridgeGetStatus_dev2(const char *brName, char *subIntfs)
{
   InstanceIdStack iidStack=EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack sub_iidStack=EMPTY_INSTANCE_ID_STACK;
   Dev2BridgeObject *brObj = NULL;
   Dev2BridgePortObject *brPortObj = NULL;
   UBOOL8 found = FALSE;

   cmsLog_notice("Entered: BridgeName=%s", brName);

   // See if the wifi interface is already under the requested bridge.
   while (!found &&
          !IS_EMPTY_STRING(brName) &&
          cmsObj_getNextFlags(MDMOID_DEV2_BRIDGE, &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **) &brObj) == CMSRET_SUCCESS)
   {
      if (0 == cmsUtl_strcmp(brObj->X_BROADCOM_COM_IfName, brName))
      {
         // Found the right bridge, now check the ports
         found = TRUE;
         INIT_INSTANCE_ID_STACK(&sub_iidStack);
         char *p = subIntfs;
         while (cmsObj_getNextInSubTree(MDMOID_DEV2_BRIDGE_PORT, &iidStack,
                                        &sub_iidStack,
                                        (void **)&brPortObj) == CMSRET_SUCCESS)
         {
            if (!brPortObj->managementPort)
            {
                char subStr[BUFLEN_16] = {0};
                if (p == subIntfs)
                    snprintf(subStr, BUFLEN_16, "%s", brPortObj->name);
                else
                    snprintf(subStr, BUFLEN_16, ",%s", brPortObj->name);

                strncat(p, subStr, strlen(subStr));
                p += strlen(subStr);
            }
            cmsObj_free((void **)&brPortObj);
         }
      }
      cmsObj_free((void **)&brObj);
   }
} 
                                 

void processUpdateHostDevice_dev2(CmsMsgHeader *msg)
{
   char* data = (char*) (msg+1);
   char ifname[6] = {0};

   if (msg->dataLength == 0 || data[msg->dataLength - 1] != '\0')
   {
      cmsLog_error("invalid dataLength %u or missing null-terminator, Host update dropped!", msg->dataLength);
      return;
   }
   char mac[18] = {0};
   unsigned int sta_instance = 0, op = 0;
   CmsRet ret;

   sscanf(data, "%s %u:%u:%s", ifname, &sta_instance, &op, mac);

   cmsLog_debug("ifname:%s instance:%u op:%u mac:%s", ifname, sta_instance, op, mac);

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d, Hosts update dropped!", ret);
      return;
   }

   rutWifi_updateSTAHostEntry(ifname, mac, sta_instance, op);

   cmsLck_releaseLock();
}
#endif /* UNFWLCFG */

#endif /* DMP_DEVICE2_WIFIACCESSPOINT_1 */

#endif /* DMP_DEVICE2_BASELINE_1 */
