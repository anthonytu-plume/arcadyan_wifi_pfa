/***********************************************************************
 *
 *  Copyright (c) 2009-2013  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2013:proprietary:standard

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


#ifdef DMP_DEVICE2_ETHERNETINTERFACE_1

#include "cms.h"
#include "cms_mdm.h"
#include "cms_core.h"
#include "cms_util.h"
#include "stl.h"
#include "rut_util.h"
#include "rut_qos.h"
#include "rut2_bridging.h"
#include "rut2_ethernet.h"
#include "cms_qdm.h"
#include "ethswctl_api.h"

/*!\file rut2_ethernet.c
 * \brief This file contains ethernet related util functions.
 *
 */


static CmsRet getEthObjByIntfNameAndUpstream_dev2(const char *intfName,
                                    UBOOL8 isUpstream,
                                    InstanceIdStack *iidStack,
                                    Dev2EthernetInterfaceObject **ethIntfObj)
{
   CmsRet ret;

   while ((ret = cmsObj_getNextFlags(MDMOID_DEV2_ETHERNET_INTERFACE,
                              iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **) ethIntfObj)) == CMSRET_SUCCESS)
   {
      if (!cmsUtl_strcmp((*ethIntfObj)->name, intfName))
      {
         if ((*ethIntfObj)->upstream == isUpstream)
         {
            /* caller is responsible for freeing ethIntfObj */
            return CMSRET_SUCCESS;
         }
         else
         {
            cmsLog_error("Found %s but not matching upstream param, got %d wanted %d",
                  (*ethIntfObj)->name, (*ethIntfObj)->upstream, isUpstream);
            cmsObj_free((void **) ethIntfObj);
            return CMSRET_INVALID_ARGUMENTS;
         }
      }

      cmsObj_free((void **) ethIntfObj);
   }

   cmsLog_error("Could not find Eth Intf Obj for %s", intfName);
   return CMSRET_OBJECT_NOT_FOUND;
}


CmsRet rutEth_moveEthLanToWan_dev2(const char *ifName)
{
   Dev2EthernetInterfaceObject *ethIntfObj=NULL;
   InstanceIdStack iidStack=EMPTY_INSTANCE_ID_STACK;
   char LANOnlyPortList[512]={0};
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_debug("Entered: ifName=%s", ifName);


   ret = getEthObjByIntfNameAndUpstream_dev2(ifName, FALSE,
                                             &iidStack, &ethIntfObj);
   if (ret != CMSRET_SUCCESS)
   {
      return ret;
   }

   if (bcm_enet_driver_getLANOnlyEthPortIfNameList(LANOnlyPortList, sizeof(LANOnlyPortList)) == 0) {
      cmsLog_debug("LAN Only:%s\n", LANOnlyPortList);
   } else {
      cmsLog_error("bcm_enet_driver_getWANOnlyEthPortIfNameList returns error");
      cmsObj_free((void **) &ethIntfObj);
      return CMSRET_INTERNAL_ERROR;
   }
   if (  cmsUtl_isSubOptionPresent(LANOnlyPortList, ifName) )
   {
      cmsLog_error("%s is LAN only interface", ifName);
      cmsObj_free((void **) &ethIntfObj);
      return CMSRET_INTERNAL_ERROR;
   }

   /*
    * Caller must disable intf first (and release lock so ssk can process
    * link status changed messages).
    */
   if (ethIntfObj->enable)
   {
      cmsLog_error("Cannot move %s while it is enabled", ifName);
      cmsObj_free((void **) &ethIntfObj);
      return ret;
   }

#ifdef DMP_DEVICE2_QOS_1
   /*
    * Because QoS queues for Eth LAN port is different than QoS queues
    * for Eth WAN port, delete all QoS queues on this intf.  This will also
    * delete all classification which EGRESS on this intf.  (XXX TODO: but
    * it does not delete classifications which INGRESS on this intf)
    */
   rutQos_deleteQueues_dev2(ifName);
#endif

#ifdef DMP_DEVICE2_BRIDGE_1
   /* Now remove intf from LAN side bridge. */
   rutBridge_deleteIntfNameFromBridge_dev2(ifName);
#endif

   /* Finally set upstream to TRUE (WAN) */
   ethIntfObj->upstream = TRUE;
   CMSMEM_REPLACE_STRING_FLAGS(ethIntfObj->X_BROADCOM_COM_WanLan_Attribute, 
		 MDMVS_WANONLY, mdmLibCtx.allocFlags);

#ifdef DMP_DEVICE2_QOS_1
   /* Removable Ethernet ports (e.g. USB-ETH) do not support HW QoS queues */
   if (!ethIntfObj->X_BROADCOM_COM_Removable)
   {
      rutQos_setDefaultEthQueues_dev2(ethIntfObj->name, ethIntfObj->upstream);
   }
#endif
   
   ret = cmsObj_set(ethIntfObj, &iidStack);
   cmsObj_free((void **) &ethIntfObj);

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Set of ethIntfObj %s to WAN side failed, ret=%d", ifName, ret);
   }

   return ret;


}


CmsRet rutEth_moveEthWanToLan_dev2(const char *ifName)
{
   Dev2EthernetInterfaceObject *ethIntfObj=NULL;
   InstanceIdStack iidStack=EMPTY_INSTANCE_ID_STACK;
   char WANOnlyPortList[512]={0};
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_debug("Entered: ifName=%s", ifName);

   ret = getEthObjByIntfNameAndUpstream_dev2(ifName, TRUE,
                                             &iidStack, &ethIntfObj);
   if (ret != CMSRET_SUCCESS)
   {
      return ret;
   }

   /*
    * Caller must disable intf first (and release lock so ssk can process
    * link status changed messages).
    */
   if (ethIntfObj->enable)
   {
      cmsLog_error("Cannot move %s while it is enabled", ifName);
      cmsObj_free((void **) &ethIntfObj);
      return ret;
   }

#ifdef DMP_DEVICE2_QOS_1
   /*
    * Because QoS queues for Eth WAN port is different than QoS queues
    * for Eth LAN port, delete all QoS queues on this intf.  This will also
    * delete all classification which EGRESS on this intf.  (XXX TODO: but
    * it does not delete classifications which INGRESS on this intf)
    */
    rutQos_deleteQueues_dev2(ifName);
#endif


   /* Set upstream to FALSE (LAN) */
   ethIntfObj->upstream = FALSE;
   if (bcm_enet_driver_getWANOnlyEthPortIfNameList(WANOnlyPortList, sizeof(WANOnlyPortList)) == 0) {
      cmsLog_debug("WAN Only:%s\n", WANOnlyPortList);
   } else {
      cmsLog_error("bcm_enet_driver_getWANOnlyEthPortIfNameList returns error");
      cmsObj_free((void **) &ethIntfObj);
      return CMSRET_INTERNAL_ERROR;
   }
   /* restore the X_BROADCOM_COM_WanLan_Attribute to LANWAN for non-WAN interface */
   if (! cmsUtl_isSubOptionPresent(WANOnlyPortList, ifName) )
       CMSMEM_REPLACE_STRING_FLAGS(ethIntfObj->X_BROADCOM_COM_WanLan_Attribute, MDMVS_WANANDLAN, mdmLibCtx.allocFlags);
   ret = cmsObj_set(ethIntfObj, &iidStack);
   cmsObj_free((void **) &ethIntfObj);

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Set of ethIntfObj %s to LAN side failed, ret=%d", ifName, ret);
   }

   /*
    * Once Eth intf is on the LAN side, the QoS and TM stuff is handled when
    * the interface is enabled and link up is detected.
    */
   return ret;
}

/**
 *  Return 1 if the specified ifName is stored as a (dynamic) Active Ethernet
 *  in the OPTICAL_INTERFACE object.
 */
int rutEth_isDynamicActiveEthernet(const char *ifName)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    OpticalInterfaceObject *mdmObj = NULL;
    int found = 0;

    cmsLog_debug("Entered: %s", ifName);

    while ((!found) &&
           (mdm_getNextObject(MDMOID_OPTICAL_INTERFACE, &iidStack,
                              (void **) &mdmObj) == CMSRET_SUCCESS))
    {
        // For dynamic Active Ethernet, PonType is AE, and the layer 2
        // interface name (e.g. eth4, eth6) is in the name field.
        if ((cmsUtl_strcmp(mdmObj->X_BROADCOM_COM_PonType, MDMVS_AE) == 0) &&
            (cmsUtl_strcmp(mdmObj->name, ifName) == 0))
        {
            found = 1;
            cmsLog_notice("%s is Dynamic Active Ethernet (ponType=%s)",
                          mdmObj->name, mdmObj->X_BROADCOM_COM_PonType);
        }
        mdm_freeObject((void **) &mdmObj);
    }

    return found;
}

#else /* DMP_DEVICE2_ETHERNETINTERFACE_1 */
#include "cms.h"

CmsRet rutEth_moveEthLanToWan_dev2(const char *ifName __attribute((unused)))
{
    return CMSRET_METHOD_NOT_SUPPORTED;
}
CmsRet rutEth_moveEthWanToLan_dev2(const char *ifName __attribute((unused)))
{
    return CMSRET_METHOD_NOT_SUPPORTED;
}

#endif /* DMP_DEVICE2_ETHERNETINTERFACE_1 */

#endif /* DMP_DEVICE2_BASELINE_1 */

