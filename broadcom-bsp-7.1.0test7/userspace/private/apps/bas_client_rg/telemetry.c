/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
*********************************************************************/
#include "cms_core.h"
#include "cms_dal.h"
#include "cms_mdm.h"
#include "cms_msg.h"
#include "cms_qdm.h"
#include "cms_util.h"
#include "bas_rg.h"

static BcmRet get_lan_info(BAS_ObjectHandle root)
{
   BcmRet ret = BCMRET_INTERNAL_ERROR;
   char ipv4AddrStrBuf[CMS_IPADDR_LENGTH] = {0};
   char ipv6AddrStrBuf[CMS_IPADDR_LENGTH] = {0};
   char ipv6StatusBuf[BUFLEN_32] = {0};
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2IpInterfaceObject *ipIntfObj = NULL;
   BAS_ObjectHandle objLan = NULL;

   /* This API creates the array LAN and add it to the root object handle. */
   BAS_ArrayHandle arrayLan = BAS_Object_AddArray(root, BAS_RG_LAN_FILTER);
   if (arrayLan == NULL)
   {
      cmsLog_error("BAS_Object_AddArray for LAN fails");
      return ret;
   }

   while (cmsObj_getNext(MDMOID_DEV2_IP_INTERFACE,
                         &iidStack, (void **)&ipIntfObj) == CMSRET_SUCCESS)
   {
      cmsLog_debug(" ipIntf->name %s, ipIntf->X_BROADCOM_COM_Upstream %d",
         ipIntfObj->name, ipIntfObj->X_BROADCOM_COM_Upstream);

      if (ipIntfObj->X_BROADCOM_COM_Upstream == TRUE)
      {
         /* skip non lan ip interfaces */
         cmsObj_free((void **)&ipIntfObj);  
         continue;
      }

      /* Add objLan to arrayLan */
      objLan = BAS_Array_AddObject(arrayLan);
      if (objLan == NULL)
      {
         cmsLog_error("Cannot add obj to arrayLan");
         cmsObj_free((void **)&ipIntfObj);
         return ret;
      }

      qdmIpIntf_getIpv4AddressByNameLocked_dev2(ipIntfObj->name, ipv4AddrStrBuf);

#ifdef SUPPORT_IPV6
      qdmIpIntf_getIpv6AddressByNameLocked_dev2(ipIntfObj->name, ipv6AddrStrBuf);
      sprintf(ipv6StatusBuf, "%s", ipIntfObj->X_BROADCOM_COM_IPv6ServiceStatus);
#endif

      BAS_Object_AddString(objLan, "interfaceName", ipIntfObj->name);
      BAS_Object_AddString(objLan, "ipv4Status", ipIntfObj->status);
      BAS_Object_AddString(objLan, "ipv4Address", ipv4AddrStrBuf);
      BAS_Object_AddString(objLan, "ipv6Status", ipv6StatusBuf);
      BAS_Object_AddString(objLan, "ipv6Address", ipv6AddrStrBuf);

      cmsObj_free((void **)&ipIntfObj);
   }

   ret = BCMRET_SUCCESS;

   return ret;
}

static BcmRet get_wan_info(BAS_ObjectHandle root)
{
   BcmRet ret = BCMRET_INTERNAL_ERROR;
   char ipv4AddrStrBuf[CMS_IPADDR_LENGTH] = {0};
   char ipv6AddrStrBuf[CMS_IPADDR_LENGTH] = {0};
   char ipv6StatusBuf[BUFLEN_32] = {0};
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2IpInterfaceObject *ipIntfObj = NULL;
   BAS_ObjectHandle objWan = NULL;

   /* This API creates the array WAN and add it to the root object handle. */
   BAS_ArrayHandle arrayWan = BAS_Object_AddArray(root, BAS_RG_WAN_FILTER);
   if (arrayWan == NULL)
   {
      cmsLog_error("BAS_Object_AddArray for WAN fails");
      return ret;
   }

   while (cmsObj_getNext(MDMOID_DEV2_IP_INTERFACE,
                         &iidStack, (void **)&ipIntfObj) == CMSRET_SUCCESS)
   {
      cmsLog_debug(" ipIntf->name %s, ipIntf->X_BROADCOM_COM_Upstream %d",
         ipIntfObj->name, ipIntfObj->X_BROADCOM_COM_Upstream);

      if (ipIntfObj->X_BROADCOM_COM_Upstream == FALSE)
      {
         /* skip non wan ip interfaces */
         cmsObj_free((void **)&ipIntfObj);  
         continue;
      }

      /* Add objWan to arrayWan */
      objWan = BAS_Array_AddObject(arrayWan);
      if (objWan == NULL)
      {
         cmsLog_error("Cannot add obj to arrayWan");
         cmsObj_free((void **)&ipIntfObj);
         return ret;
      }

      qdmIpIntf_getIpv4AddressByNameLocked_dev2(ipIntfObj->name, ipv4AddrStrBuf);

#ifdef SUPPORT_IPV6
      qdmIpIntf_getIpv6AddressByNameLocked_dev2(ipIntfObj->name, ipv6AddrStrBuf);
      sprintf(ipv6StatusBuf, "%s", ipIntfObj->X_BROADCOM_COM_IPv6ServiceStatus);
#endif

      BAS_Object_AddString(objWan, "interfaceName", ipIntfObj->name);
      BAS_Object_AddString(objWan, "ipv4Status", ipIntfObj->status);
      BAS_Object_AddString(objWan, "ipv4Address", ipv4AddrStrBuf);
      BAS_Object_AddString(objWan, "ipv6Status", ipv6StatusBuf);
      BAS_Object_AddString(objWan, "ipv6Address", ipv6AddrStrBuf);

      cmsObj_free((void **)&ipIntfObj);
   }

   ret = BCMRET_SUCCESS;

   return ret;
}

static BcmRet get_system_info(BAS_ObjectHandle root)
{
   BcmRet ret = BCMRET_INTERNAL_ERROR;
   char dfltGw6[CMS_MAX_DEFAULT_GATEWAY] = {0};
   char defaultGatewayList[CMS_MAX_DEFAULT_GATEWAY * CMS_IFNAME_LENGTH] = {0};
   char ipv4DnsPrimary[CMS_IPADDR_LENGTH] = {0};
   char ipv4DnsSecondary[CMS_IPADDR_LENGTH] = {0};
   char ipv6DnsPrimary[CMS_IPADDR_LENGTH] = {0};
   char ipv6DnsSecondary[CMS_IPADDR_LENGTH] = {0};
   Dev2DnsClientObject *dnsClientObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   BAS_ObjectHandle objSystem = NULL;

   objSystem = BAS_Object_AddObject(root, BAS_RG_SYSTEM_FILTER);
   if (objSystem == NULL)
   {
      cmsLog_error("BAS_Object_AddObject for SYSTEM fails");
      return ret;
   }

#ifdef SUPPORT_IPV6
   qdmRt_getSysDfltGw6(NULL, dfltGw6);
#endif

   /* get default gateway */
   qdmRt_getDefaultGatewayIPLocked_dev2(defaultGatewayList);

   ret = cmsObj_get(MDMOID_DEV2_DNS_CLIENT, &iidStack, OGF_NO_VALUE_UPDATE,
                    (void**)&dnsClientObj);
   if (ret == BCMRET_SUCCESS)
   {
      if (!IS_EMPTY_STRING(dnsClientObj->X_BROADCOM_COM_ActiveDnsServers))
      {
         cmsUtl_parseDNS(dnsClientObj->X_BROADCOM_COM_ActiveDnsServers,
                         ipv4DnsPrimary, ipv4DnsSecondary, TRUE);
      }

#ifdef DMP_X_BROADCOM_COM_DEV2_IPV6_1
      if (!IS_EMPTY_STRING(dnsClientObj->X_BROADCOM_COM_Ipv6_ActiveDnsServers))
      {
         cmsUtl_parseDNS(dnsClientObj->X_BROADCOM_COM_Ipv6_ActiveDnsServers,
                         ipv6DnsPrimary, ipv6DnsSecondary, FALSE);
      }
#endif

      cmsObj_free((void **) &dnsClientObj);
   }
   else
   {
      cmsLog_error("failed to get MDMOID_DEV2_DNS_CLIENT, ret=%d", ret);
   }

   BAS_Object_AddString(objSystem, "ipv4DefaultGateway", defaultGatewayList);
   BAS_Object_AddString(objSystem, "ipv6DefaultGateway", dfltGw6);

   BAS_Object_AddString(objSystem, "ipv4PrimaryDnsServer", ipv4DnsPrimary);
   BAS_Object_AddString(objSystem, "ipv4SecondaryDnsServer", ipv4DnsSecondary);
   BAS_Object_AddString(objSystem, "ipv6PrimaryDnsServer", ipv6DnsPrimary);
   BAS_Object_AddString(objSystem, "ipv6SecondaryDnsServer", ipv6DnsSecondary);

   return ret;
}

static BcmRet get_rg_info(BAS_ObjectHandle root)
{
   BcmRet ret = CMSRET_SUCCESS;

   ret = get_lan_info(root);

   if (ret == BCMRET_SUCCESS)
   {
      ret = get_wan_info(root);
   }

   if (ret == BCMRET_SUCCESS)
   {
      ret = get_system_info(root);
   }

   return ret;
}

void rg_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
   BAS_ObjectHandle root = BAS_TelemetryObject_Create(req);
   char* filter = BAS_Message_GetFilter(req);

   if (filter == NULL || filter[0] == '\0')
   {
      get_rg_info(root);
   }
   else if (strstr(filter, BAS_RG_HELP_FILTER) != NULL)
   {
      char * helpStr = "\n\
RG data model query:\n\
  request telemetry getData name=devnetinfo for all information,\n";

      BAS_Object_AddString( root, "help", helpStr );
   }

   BAS_Message_SetVersion(resp, BAS_RG_TELEMETRY_VERSION);
   BAS_Message_SetData(resp, root);
}

static BcmRet get_client_info(BAS_ObjectHandle root)
{
   BcmRet ret = BCMRET_SUCCESS;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   BasClientObject *clientObj = NULL;
   BasdCfgObject *basObj = NULL;
   BAS_ObjectHandle obj = NULL;

   /* include basd information in the client table */
   obj = BAS_Object_AddObject(root, BAS_INFO_FILTER);
   if (obj == NULL)
   {
      cmsLog_error("Cannot add obj to array");
      ret = BCMRET_INTERNAL_ERROR;
      goto out;
   }
   if (cmsObj_get(MDMOID_BASD_CFG, &iidStack, OGF_NO_VALUE_UPDATE,
                  (void **)&basObj) == CMSRET_SUCCESS)
   {
      BasHistoryObject *basHistoryObj = NULL;
      InstanceIdStack historyIidStack = EMPTY_INSTANCE_ID_STACK;
      BAS_ArrayHandle historyArray;

      BAS_Object_AddString(obj, "status", basObj->status);
      BAS_Object_AddString(obj, "lastChange", basObj->lastChange);
      if (basObj->statusChangeReason)
      {
         BAS_Object_AddString(obj, "statusChangeReason",
                              basObj->statusChangeReason);
      }
      else
      {
         BAS_Object_AddString(obj, "statusChangeReason", "Never started");
      }

      cmsObj_free((void **)&basObj);
      historyArray = BAS_Object_AddArray(obj, BAS_CLIENT_HISTORY_FILTER);
      if (historyArray == NULL)
      {
         cmsLog_error("BAS_Object_AddArray for BAS hostory fails");
         ret = BCMRET_INTERNAL_ERROR;
         goto out;
      }

      while (cmsObj_getNextInSubTreeFlags(MDMOID_BAS_HISTORY,
                              &iidStack, &historyIidStack, OGF_NO_VALUE_UPDATE,
                              (void **)&basHistoryObj) == CMSRET_SUCCESS)
      {
         obj = BAS_Array_AddObject(historyArray);
         if (obj == NULL)
         {
            cmsLog_error("Cannot add history obj to array");
            cmsObj_free((void **)&basHistoryObj);
            ret = BCMRET_INTERNAL_ERROR;
            goto out;
         }

         BAS_Object_AddString(obj, "status", basHistoryObj->status);
         BAS_Object_AddString(obj, "lastChange", basHistoryObj->lastChange);
         BAS_Object_AddString(obj, "statusChangeReason",
                              basHistoryObj->statusChangeReason);

         cmsObj_free((void **)&basHistoryObj);
      }
   }
   else
   {
      cmsLog_error("Cannot get BasdCfgObject");
      goto out;
   }

   INIT_INSTANCE_ID_STACK(&iidStack);

   BAS_ArrayHandle array = BAS_Object_AddArray(root, BAS_CLIENT_INFO_FILTER);
   if (array == NULL)
   {
      cmsLog_error("BAS_Object_AddArray for BAS client fails");
      ret = BCMRET_INTERNAL_ERROR;
      goto out;
   }

   while (cmsObj_getNextFlags(MDMOID_BAS_CLIENT, &iidStack,
                    OGF_NO_VALUE_UPDATE, (void **)&clientObj) == CMSRET_SUCCESS)
   {
      BasClientHistoryObject *historyObj = NULL;
      InstanceIdStack historyIidStack = EMPTY_INSTANCE_ID_STACK;
      BAS_ArrayHandle historyArray;

      obj = BAS_Array_AddObject(array);
      if (obj == NULL)
      {
         cmsLog_error("Cannot add obj to array");
         cmsObj_free((void **)&clientObj);
         ret = BCMRET_INTERNAL_ERROR;
         goto out;
      }

      BAS_Object_AddString(obj, "name", clientObj->name);
      BAS_Object_AddString(obj, "status", clientObj->status);
      BAS_Object_AddString(obj, "lastChange", clientObj->lastChange);
      if (clientObj->statusChangeReason)
      {
         BAS_Object_AddString(obj, "statusChangeReason",
                              clientObj->statusChangeReason);
      }
      else
      {
         BAS_Object_AddString(obj, "statusChangeReason", "Never started");
      }

      cmsObj_free((void **)&clientObj);

      historyArray = BAS_Object_AddArray(obj, BAS_CLIENT_HISTORY_FILTER);
      if (historyArray == NULL)
      {
         cmsLog_error("BAS_Object_AddArray for BAS client hostory fails");
         ret = BCMRET_INTERNAL_ERROR;
         goto out;
      }

      while (cmsObj_getNextInSubTreeFlags(MDMOID_BAS_CLIENT_HISTORY,
                   &iidStack, &historyIidStack,
                   OGF_NO_VALUE_UPDATE, (void **)&historyObj) == CMSRET_SUCCESS)
      {
         obj = BAS_Array_AddObject(historyArray);
         if (obj == NULL)
         {
            cmsLog_error("Cannot add history obj to array");
            cmsObj_free((void **)&historyObj);
            ret = BCMRET_INTERNAL_ERROR;
            goto out;
         }

         BAS_Object_AddString(obj, "status", historyObj->status);
         BAS_Object_AddString(obj, "lastChange", historyObj->lastChange);
         BAS_Object_AddString(obj, "statusChangeReason",
                              historyObj->statusChangeReason);

         cmsObj_free((void **)&historyObj);
      }
   }

out:
   return ret;
}

void bas_client_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
   BAS_ObjectHandle root = BAS_TelemetryObject_Create(req);
   char* filter = BAS_Message_GetFilter(req);

   if (filter == NULL || filter[0] == '\0')
   {
      get_client_info(root);
   }
   else if (strstr(filter, BAS_RG_HELP_FILTER) != NULL)
   {
      char * helpStr = "\n\
BAS client information query:\n\
  request telemetry getData name=basclientinfo for all information,\n";

      BAS_Object_AddString( root, "help", helpStr );
   }

   BAS_Message_SetVersion(resp, BAS_CLIENT_TELEMETRY_VERSION);
   BAS_Message_SetData(resp, root);
}
