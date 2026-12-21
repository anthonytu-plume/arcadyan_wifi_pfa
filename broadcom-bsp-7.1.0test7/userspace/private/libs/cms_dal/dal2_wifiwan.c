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
:>
*/


#ifdef DMP_DEVICE2_BASELINE_1

#ifdef DMP_X_BROADCOM_COM_DEV2_WIFIWAN_1

#include "cms_core.h"
#include "cms_dal.h"
#include "cms_util.h"
#include "dal.h"
#include "rut2_bridging.h"

/* Only interface names such as wl0, wl1, ... are primary interfaces.
 * That means interfaces without sub unit, such as wl0.1.
 */
static UBOOL8 isPrimaryWlInterface(const char *ifname)
{
    size_t len;
    size_t i;

    len = strlen(ifname);
    if (len < 3)
    {
        return FALSE;
    }

    if (strncmp(ifname, "wl", 2) == 0)
    {
        for (i = 2; i < len; i++)
        {
            if (ifname[i] < '0' || ifname[i] > '9')
            {
                return FALSE;
            }
        }
    }
    return TRUE;
}


CmsRet dalWifiWan_getAvailableL2WlIntf_dev2(NameList **ifList)
{
   CmsRet            ret;
   Dev2WifiSsidObject *ssidObj = NULL;
   InstanceIdStack   iidStack = EMPTY_INSTANCE_ID_STACK;
   NameList          head;
   NameList          *tail, *nameListElement;

   *ifList = NULL;
   head.name = NULL;
   head.next = NULL;
   tail = &head;

   cmsLog_debug("Enter:");

   while ((ret = cmsObj_getNext(MDMOID_DEV2_WIFI_SSID, &iidStack, (void **)&ssidObj)) == CMSRET_SUCCESS)
   {
      if (ssidObj->enable != TRUE)
      {
         cmsObj_free((void **)&ssidObj);
         continue;
      }

      nameListElement = cmsMem_alloc(sizeof(NameList), ALLOC_ZEROIZE);
      if (nameListElement == NULL)
      {
          cmsLog_error("could not allocate nameListElement");
          cmsObj_free((void **)&ssidObj);
          cmsDal_freeNameList(head.next);
          return CMSRET_RESOURCE_EXCEEDED;
      }
      /* Check if this SSID is already WAN/upstream, if not,
       * append to name list
       */
      if (ssidObj->upstream == FALSE && isPrimaryWlInterface(ssidObj->name))
      {
          nameListElement->name = cmsMem_strdup(ssidObj->name);
          nameListElement->next = NULL;
          tail->next = nameListElement;
          tail = nameListElement;
      }

      cmsObj_free((void **)&ssidObj);
   }  /* while */

   if (ret != CMSRET_NO_MORE_INSTANCES)
   {
       cmsLog_error("cmsObj_getNextInSubTree returns error. ret=%d", ret);
       cmsDal_freeNameList(head.next);
       return ret;
   }

   /* return the name list */
   *ifList = head.next;

   return CMSRET_SUCCESS;
}

CmsRet dalWifiWan_getProxyInterface_dev2(NameList **ifList)
{
    Dev2WifiSsidObject *ssidObj = NULL;
    Dev2BridgeObject *brObj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    UBOOL8 found = FALSE;
    SINT32 brIndex = -1;

    while (!found &&
            cmsObj_getNextFlags(MDMOID_DEV2_WIFI_SSID, &iidStack,
                OGF_NO_VALUE_UPDATE, (void **)&ssidObj) == CMSRET_SUCCESS)
    {
        if (ssidObj->upstream == TRUE && ssidObj->enable == TRUE)
        {
            found = TRUE;
            brIndex = ssidObj->X_BROADCOM_COM_WlBrIndex;
        }
        cmsObj_free((void **)&ssidObj);
    }

    if (!found)
        return CMSRET_OBJECT_NOT_FOUND;

    found = FALSE;
    memset(&iidStack, 0x0, sizeof(InstanceIdStack));
    while (!found &&
            cmsObj_getNextFlags(MDMOID_DEV2_BRIDGE, &iidStack,
                OGF_NO_VALUE_UPDATE, (void **)&brObj) == CMSRET_SUCCESS)
    {
        if (brObj->X_BROADCOM_COM_Index == brIndex)
        {
            found = TRUE;
            cmsDal_addNameToNameList(brObj->X_BROADCOM_COM_IfName, ifList);
        }
        cmsObj_free((void **)&brObj);
    }

    return CMSRET_SUCCESS;
}

CmsRet dalWifiWan_addWlInterface_dev2(const WEB_NTWK_VAR *webVar)
{
    Dev2WifiSsidObject *ssidObj = NULL;
    Dev2BridgeObject *brObj = NULL;
    Dev2BridgePortObject *brPortObj = NULL;
    UBOOL8 found = FALSE;
    SINT32 brIndex;
    InstanceIdStack ssidIidStack = EMPTY_INSTANCE_ID_STACK;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret;

    cmsLog_debug("Entering....wanL2IfName=%s", webVar->wanL2IfName);

    while (!found &&
            cmsObj_getNextFlags(MDMOID_DEV2_WIFI_SSID, &ssidIidStack,
                OGF_NO_VALUE_UPDATE, (void **)&ssidObj) == CMSRET_SUCCESS)
    {
        if (cmsUtl_strcmp(ssidObj->name, webVar->wanL2IfName) == 0)
        {
            found = TRUE;
            break;
        }
        cmsObj_free((void **)&ssidObj);
    }


    if (!found)
    {
        return CMSRET_INVALID_PARAM_VALUE;
    }

    if (ssidObj->upstream == TRUE)
    {
        cmsLog_notice("%s is already configured as wwan, skip operation.", ssidObj->name);
        ret = CMSRET_INVALID_PARAM_VALUE;
        goto exit;
    }

    /* We have found the corresponding ssid object, proceed to prepare it for wwan operation. */

    /* Check the interface name to be primary interface only. BRCM WLAN driver only supports the
     * primary interface to operate in STA/WET mode.
     */
    if (isPrimaryWlInterface(ssidObj->name) == FALSE)
    {
        cmsLog_error("%s is not a primary interface!", ssidObj->name);
        ret = CMSRET_INVALID_PARAM_VALUE;
        goto exit;
    }

    /* Create a new bridge object to include the wl interface as its port.
     * The RCL handler of the bridge object should configure its mac address accordingly.
     */
    if ((ret = cmsObj_addInstance(MDMOID_DEV2_BRIDGE, &iidStack)) != CMSRET_SUCCESS)
    {
       cmsLog_error("could not create new Bridge, ret=%d", ret);
       goto exit;
    }

    if ((ret = cmsObj_get(MDMOID_DEV2_BRIDGE, &iidStack, 0, (void **)&brObj)) != CMSRET_SUCCESS)
    {
       cmsLog_error("Could not get new Bridge obj, ret=%d", ret);
       cmsObj_deleteInstance(MDMOID_DEV2_BRIDGE, &iidStack);
       goto exit;
    }

    CMSMEM_REPLACE_STRING(brObj->X_BROADCOM_COM_IfName, webVar->brName);
    brObj->enable = TRUE;
    brObj->X_BROADCOM_COM_ProxyBridge = TRUE;
    ret = cmsObj_set(brObj, &iidStack);
    cmsObj_free((void **) &brObj);
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to create bridge object for wwan %s! ret=%d", ssidObj->name, ret);
        goto exit;
    }

    /* Add Bridge.{i}.Port.{i} management port */
    if ((ret = cmsObj_addInstance(MDMOID_DEV2_BRIDGE_PORT, &iidStack)) != CMSRET_SUCCESS)
    {
        cmsLog_error("could not create new Bridge Port, ret=%d", ret);
        goto exit;
    }

    ret = cmsObj_get(MDMOID_DEV2_BRIDGE_PORT, &iidStack, 0, (void **)&brPortObj);
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_error("Could not get new Bridge Port obj, ret=%d", ret);
        cmsObj_deleteInstance(MDMOID_DEV2_BRIDGE_PORT, &iidStack);
        goto exit;
    }

    brPortObj->enable = TRUE;
    brPortObj->managementPort = TRUE;
    brPortObj->X_BROADCOM_COM_PropagateStatus = TRUE;
    ret = cmsObj_set(brPortObj, &iidStack);
    cmsObj_free((void **) &brPortObj);
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_error("Could not enable Bridge obj, ret=%d", ret);
        cmsObj_deleteInstance(MDMOID_DEV2_BRIDGE_PORT, &iidStack);
        return ret;
    }

#ifdef DMP_DEVICE2_BRIDGE_1
    ret = rutBridge_getBridgeIndexByName_dev2(webVar->brName, &brIndex);
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to get bridge index for %s", webVar->brName);
        goto exit;
    }
#else
    brIndex = 0;
#endif

    /* In separate nvarm configuraiton, we should set all interfaces affliated
     * to this wlan interface to operate in "wet" mode, and configure the correct
     * credentials. Not done here for now */
    ssidObj->X_BROADCOM_COM_WlBrIndex = brIndex;
    ssidObj->upstream = TRUE;
    cmsObj_set(ssidObj, &ssidIidStack);

exit:
    cmsObj_free((void **)&ssidObj);
    return CMSRET_SUCCESS;
}


CmsRet dalWifiWan_deleteWlInterface_dev2(const WEB_NTWK_VAR *webVar)
{
    Dev2WifiSsidObject *ssidObj = NULL;
    Dev2BridgeObject *brObj = NULL;
    UBOOL8 found = FALSE;
    InstanceIdStack ssidIidStack = EMPTY_INSTANCE_ID_STACK;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    char bridgeName[BUFLEN_128];
    CmsRet ret;

    cmsLog_debug("Entering....wanL2IfName=%s", webVar->wanL2IfName);

    while (!found &&
            cmsObj_getNextFlags(MDMOID_DEV2_WIFI_SSID, &ssidIidStack,
                OGF_NO_VALUE_UPDATE, (void **)&ssidObj) == CMSRET_SUCCESS)
    {
        if (cmsUtl_strcmp(ssidObj->name, webVar->wanL2IfName) == 0)
        {
            found = TRUE;
            break;
        }
        cmsObj_free((void **)&ssidObj);
    }


    if (!found)
    {
        return CMSRET_INVALID_PARAM_VALUE;
    }

    if (ssidObj->upstream == FALSE)
    {
        cmsLog_error("Can't delete wifi wan interface as %s is not upstream.", ssidObj->name);
        cmsObj_free((void **)&ssidObj);
        return CMSRET_INVALID_PARAM_VALUE;
    }


#ifdef DMP_DEVICE2_BRIDGE_1
    ret = rutBridge_getBridgeNameByIndex_dev2(ssidObj->X_BROADCOM_COM_WlBrIndex,
                                              (char *)&bridgeName,
                                              sizeof(bridgeName));
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to get bridge name using bridge index %d",
                      ssidObj->X_BROADCOM_COM_WlBrIndex);
        cmsObj_free((void **)&ssidObj);
        return ret;
    }
#else
    cmsUtl_strcpy(bridgeName, "br0");
#endif


    /* Delete the proxy bridge object created to wrap around the wifi wan interface.
     */
    found = FALSE;
    while (!found && 
          (ret = cmsObj_getNextFlags(MDMOID_DEV2_BRIDGE,
                                     &iidStack, 
                                     OGF_NO_VALUE_UPDATE,
                                     (void **)&brObj)) == CMSRET_SUCCESS)
    {

        if (!cmsUtl_strcmp(brObj->X_BROADCOM_COM_IfName, bridgeName))
        {
            found = TRUE;
        }
        cmsObj_free((void **)&brObj);
    }

    if (found)
    {
        ret = cmsObj_deleteInstance(MDMOID_DEV2_BRIDGE, &iidStack);
    }

    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to delete bridge object for wwan %s! ret=%d", ssidObj->name, ret);
        cmsObj_free((void **)&ssidObj);
        return ret;
    }
    ssidObj->X_BROADCOM_COM_WlBrIndex = 0;
    ssidObj->upstream = FALSE;
    ret = cmsObj_set(ssidObj, &ssidIidStack);
    cmsObj_free((void **)&ssidObj);
   
   return ret;
}
#endif /*DMP_X_BROADCOM_COM_DEV2_WIFIWAN_1*/

#endif  /*  DMP_DEVICE2_BASELINE_1 */

