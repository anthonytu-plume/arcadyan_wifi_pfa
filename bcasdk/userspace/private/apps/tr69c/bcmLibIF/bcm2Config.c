/***********************************************************************
 *
 *  Copyright (c) 2013  Broadcom Corporation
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
#include "cms.h"
#include "cms_mdm.h"
#include "cms_obj.h"
#include "cms_phl.h"
#include "cms_util.h"
#include "cms_core.h"
#include "qdm_ipintf.h"
#include "bcm_ulog.h"
#include "bcm_generic_hal_utils.h"

#include "bcmConfig.h"
#include "bcmWrapper.h"
#include "inc/appdefs.h"
#include "main/informer_public.h"

// these global variables are defined in main.c
extern ACSState acsState;
extern UBOOL8 loggingSOAP; 
extern int g_TR069WANIPChanged;
extern UBOOL8 needDisconnect;
extern eXMPPStatus g_XMPPStatus;
extern CmsEntityId g_eIdTR69C;

extern void changeNameSpaceCwmpVersionURL(int version);
extern void setsaveConfigFlag(UBOOL8 flagh); /* in RPCState.h */
extern void handleNotificationLimit(char *notificationLimitName, int notificationLimitValue, CmsEventHandler limitInformFunc);
extern void manageableDeviceNotificationLimitFunc(void *handle);
extern MdmObjectId stdOid2EeOid (MdmObjectId oldOid);
extern CmsRet tr69c_fullPathToPathDescriptor(const char *fullpath, MdmPathDescriptor *pathDesc);
extern CmsRet tr69c_pathDescriptorToStdFullPath(const MdmPathDescriptor *pathDesc, char **fullpath);


// in rut2_tr69c.c.
CmsRet rutTr69c_getDefaultLanIntfAddr(char *ipAddress);
CmsRet rutTr69c_getRoutedAndConnectedWanIntfAddr(const char *ifName, char *ipAddress);

// in rut_util.c.
UINT32 rut_getTr69cConnReqPort (CmsExtendEntityIndex eeId);


CmsRet getLanIPAddressInfo_dev2(char **addr, char **subnetmask)
{
   char ifName[CMS_IFNAME_LENGTH]={0};
   char ipAddress[CMS_IPADDR_LENGTH]={0};
   char subnetMask[CMS_IPADDR_LENGTH]={0};
   CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

   if (qdmIpIntf_getDefaultLanIntfNameLocked_dev2(ifName) == CMSRET_SUCCESS &&
       qdmIpIntf_getIpv4AddrAndSubnetByNameLocked_dev2(ifName, ipAddress, subnetMask) == CMSRET_SUCCESS)
   {
      if (addr)
      {
         *addr = cmsMem_strdup(ipAddress);
      }

      if (subnetmask)
      {
         *subnetmask = cmsMem_strdup(subnetMask);
      }

      ret = CMSRET_SUCCESS;
   }

   return ret;
}


char *getFullPathToIpvxAddrLocked_dev2(UINT32 ipvx, const char *ipAddr)
{
   char* fullPath=NULL;
   char  ipIntfFullPath[BUFLEN_256] = {0};
   char* pFullpathArray[1] = {ipIntfFullPath};
   BcmGenericParamInfo  *pParamInfoList = NULL;
   SINT32 numParamInfoEntries=0;
   int i, ret;


   if (IS_EMPTY_STRING(ipAddr))
   {
      cmsLog_error("ipAddr is empty, just return");
      return NULL;
   }

   cmsLog_notice("Looking for fullpath to %s", ipAddr);

   /*
    * Handle special case of loopback addr first.  This is only used by
    * tr69c unittest code.  Since we don't create an object in the
    * Data Model for the loopback interface, just use the first LAN (br0)
    * interface.  The unittest code does not check if it points to a
    * correct location.  It is only looking for a string in the response.
    */
#ifdef DMP_X_BROADCOM_COM_DEV2_IPV6_1
   if (ipvx & CMS_AF_SELECT_IPV6)
   {
      if (!cmsUtl_strcmp(ipAddr, "::1"))
      {
         fullPath = cmsMem_strdup("Device.IP.Interface.1.IPv6Address.1");
         return fullPath;
      }
   }
#endif

   if ((ipvx & CMS_AF_SELECT_IPV4) &&
       !cmsUtl_strcmp(ipAddr, "127.0.0.1"))
   {
      fullPath = cmsMem_strdup("Device.IP.Interface.1.IPv4Address.1");
      return fullPath;
   }

   snprintf(ipIntfFullPath, sizeof(ipIntfFullPath)-1, "Device.IP.Interface.");
   if ((ret = bcmGeneric_getParameterValuesFlags((const char**)pFullpathArray,1,0,
                                                 OGF_NO_VALUE_UPDATE, 
                                                 &pParamInfoList,
                                                 &numParamInfoEntries)) == CMSRET_SUCCESS)
   {
      for (i = 0 ; i < numParamInfoEntries ; i++)
      {
         BcmGenericParamInfo *pParamInfo = &pParamInfoList[i];
         if (cmsUtl_strcmp(ipAddr, pParamInfo->value) == 0)
         {
            cmsLog_debug("HIT! [%s](%s)=[%s]", pParamInfo->fullpath, pParamInfo->type, pParamInfo->value);
            fullPath = cmsMem_strdup(pParamInfo->fullpath);
            break;
         }
      }
      cmsUtl_freeParamInfoArray(&pParamInfoList, numParamInfoEntries);
   }
   else
      cmsLog_error("bcmGeneric_getParameterValuesFlags failed, ret=%d", ret);

   return fullPath;
}

UBOOL8 isTimeSynchronized_dev2(void)
{
   UBOOL8 synchronized = FALSE;

#ifdef DMP_DEVICE2_TIME_1
   Dev2TimeObject *timeObj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;

   if ((ret = cmsLck_acquireLockWithTimeout(TR69C_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to get lock, ret=%d", ret);
      return synchronized;
   }

   if ((ret = cmsObj_get(MDMOID_DEV2_TIME, &iidStack, 0, (void **) &timeObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("get of DEV2_TIME object failed, ret=%d", ret);
   }
   else
   {
      if (timeObj->enable == TRUE &&
          cmsUtl_strcmp(timeObj->status, MDMVS_SYNCHRONIZED) == 0)
      {
         synchronized = TRUE;
      }

      cmsObj_free((void **) &timeObj);
   }

   cmsLck_releaseLock();
#endif /* DMP_DEVICE2_TIME_1 */
   
   return synchronized;
}

#ifdef SUPPORT_OPENPLAT
/* This routine convert an EU pathDescriptor to the EU instance's Status parameter full path
 * for setting default active notification's purposes 
 */
CmsRet pathDescriptorToEuStatusFullPath(const MdmPathDescriptor *pathDesc, char **fullpath)
{
   char *euFullPath;
   char euStatusFullPath[CMS_MAX_FULLPATH_LENGTH];
   CmsRet ret = CMSRET_SUCCESS;
   
   ret = cmsMdm_pathDescriptorToFullPath(pathDesc, &euFullPath);
   if (ret == CMSRET_SUCCESS)
   {
      snprintf(euStatusFullPath,sizeof(euStatusFullPath),"%sStatus",euFullPath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(euFullPath);
      *fullpath = cmsMem_strdup(euStatusFullPath);
   }
   return ret;
}
#endif /* SUPPORT_OPENPLAT */

/* Build a list of parameters that need to be set defaultActiveNotification for CMS TR181*/
void setDefaultActiveNotificationLocked_dev2(PhlSetParamAttr_t **pSetParmAttrList, int *numEntries)
{
   int num = 0;
#ifdef SUPPORT_OPENPLAT   
   int numOfEu = 0;
#endif   
   PhlSetParamAttr_t *pList, *pSetParamAttr;
   int i;
   
   /* Count how many parameters we support so we can set the notification to active.
    * The count is dependent on the compiled in feature, and also the number of EUs
    */
   /* Default Active Notification Parameters TR-181-2-15-1-cwmp
    * Device.ManagementServer.ConnectionRequestURL
    * Device.ManagementServer.ConnReqJabberID
    * Device.GatewayInfo.ManufacturerOUI
    * Device.GatewayInfo.ProductClass
    * Device.GatewayInfo.SerialNumber
    * Device.ZipBee.Interface.{i}.IEEEAddress - Not supported
    * Device.SoftwareModules.ExecutionUnit.{i}.Status
    */

   /* Device.ManagementServer.ConnectionRequestURL */
   num++;
   
#ifdef SUPPORT_XMPP
   /* Device.ManagementServer.ConnReqJabberID */
   num++;
#endif

#ifdef DMP_DEVICE2_GATEWAYINFO_1
   /* we support all 3 paremeters in GatewayInfo */
   num += 3;
#endif

#ifdef SUPPORT_OPENPLAT
   {
      CmsRet ret = CMSRET_SUCCESS;
      SwModulesObject *swObj=NULL;
      InstanceIdStack iidStack;
      
      INIT_INSTANCE_ID_STACK(&iidStack);      
      
      /* Device.SoftwareModules.ExecutionUnit.{i}.Status */
      if ((ret = cmsObj_get(MDMOID_SW_MODULES, &iidStack, 0, (void **) &swObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("get of MDMOID_SW_MODULES object failed, ret=%d", ret);
         numOfEu = 0;
      }
      else
      {
         numOfEu = swObj->executionUnitNumberOfEntries;
         cmsObj_free((void **)&swObj);
      }
      num += numOfEu;
   }
#endif
   
   pList = cmsMem_alloc(num * sizeof(PhlSetParamAttr_t),ALLOC_ZEROIZE);
   if (pList == NULL)
   {
      cmsLck_releaseLock();
      return;
   }
   *numEntries = num;
   pSetParamAttr = pList;

   for (i= 0; i < num; i++)
   {
      pSetParamAttr->attributes.notificationChange = 1;
      pSetParamAttr->attributes.notification = NDA_TR69_ACTIVE_NOTIFICATION;
      pSetParamAttr->attributes.accessBitMask = NDA_ACCESS_TR69C;
      pSetParamAttr++;
   }
   
   /* init the path descriptor */
   pSetParamAttr = pList;   
   tr69c_fullPathToPathDescriptor("Device.ManagementServer.ConnectionRequestURL",
                                   &(pSetParamAttr->pathDesc));
   pSetParamAttr++;
   
#ifdef SUPPORT_XMPP
   tr69c_fullPathToPathDescriptor("Device.ManagementServer.ConnReqJabberID",
                                  &(pSetParamAttr->pathDesc));
   pSetParamAttr++;
#endif

#ifdef DMP_DEVICE2_GATEWAYINFO_1   
   tr69c_fullPathToPathDescriptor("Device.GatewayInfo.ManufacturerOUI",
                                   &(pSetParamAttr->pathDesc));
   pSetParamAttr++;
   
   tr69c_fullPathToPathDescriptor("Device.GatewayInfo.ProductClass",
                                   &(pSetParamAttr->pathDesc));
   pSetParamAttr++;

   tr69c_fullPathToPathDescriptor("Device.GatewayInfo.SerialNumber",
                                   &(pSetParamAttr->pathDesc));
   pSetParamAttr++;
#endif
   
#ifdef SUPPORT_OPENPLAT
   {
      EUObject *EU=NULL;
      InstanceIdStack iidStack;
      MdmPathDescriptor *pPathDesc;
      
      INIT_INSTANCE_ID_STACK(&iidStack);
      i = 0;
      while (cmsObj_getNextFlags(MDMOID_EU, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&EU) == CMSRET_SUCCESS)
      {
         i++;
         pPathDesc = &(pSetParamAttr->pathDesc);
         pPathDesc->oid = MDMOID_EU;
         memcpy(&(pPathDesc->iidStack), &iidStack, sizeof(InstanceIdStack));
         pSetParamAttr++;
         cmsObj_free((void **)&EU);
         if (i > numOfEu)
         {
            /* just to be sure the number of EU matches with what we allocated */
            break;
         }
      }
   }
#endif

   *pSetParmAttrList = pList;
}

UBOOL8 checkWanDslDiagnosticObjID_dev2(MdmPathDescriptor *pathDesc)
{
   if (pathDesc->oid == MDMOID_ADSL_LINE_TEST)
      return TRUE;
   else
      return FALSE;
}

CmsRet getSessionRetryParameters_dev2(int *waitInterval, int *multiplier)
{
   Dev2ManagementServerObject *obj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;

   if ((ret = cmsLck_acquireLockWithTimeout(TR69C_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      return (CMSRET_INTERNAL_ERROR);
   }

   ret = cmsObj_get(stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER), &iidStack, 0, (void **) &obj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get management server object!");
   }
   else 
   {
      *waitInterval = obj->CWMPRetryMinimumWaitInterval;
      *multiplier = obj->CWMPRetryIntervalMultiplier;
      cmsObj_free((void **) &obj);
   }

   cmsLck_releaseLock();

   return (ret);
}

CmsRet setMgmtServerParameterKeyLocked_dev2(const char *paramKey)
{
   /* TR181 Forced Active Notification Parameters */
   /* Device.DeviceInfo.SoftwareVersion */
   /* Device.DeviceInfo.ProvisioningCode */
   /* TR181 Default Active Notification Parameters */
   /* Device.ManagementServer.ConnectionRequestURL */
   /* Device.SoftwareModules.ExecutionUnits.{i}.Status */
   /* Device.FAP.GPS.LastScanTime */
   Dev2ManagementServerObject *obj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;

   ret = cmsObj_get(stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER), &iidStack, 0, (void **) &obj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get management server object!");
      return (ret);
   }

   CMSMEM_REPLACE_STRING(obj->parameterKey, paramKey);

   if ((ret = cmsObj_setFlags(obj, &iidStack, OSF_NO_RCL_CALLBACK|OSF_NO_ACCESSPERM_CHECK)) != CMSRET_SUCCESS)
   {
      cmsLog_error("set of paramKey %s failed, ret=%d", paramKey, ret);
   }

   cmsObj_free((void **) &obj);

   return (ret);
}


/* This function is the only one who updates connectionRequestURL.
* All other places reading it will just get the current value from MDM.
* The implementation is moved here out of STL stl_dev2ManagementServerObject(),
* for detailed reasons, please see comment in the beginning of this func.
*/
static int updateConnectionRequestURL_dev2(const char *boundIfName)
{
   char url[BUFLEN_1024] = {0};
   char ipAddress[CMS_IPADDR_LENGTH] = {0};
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 connReqURLchanged = FALSE;
   CmsExtendEntityIndex eeId = CMS_EE_INDEX_1;

   cmsLog_notice("Entered: boundIfName=%s", boundIfName);

   if (!boundIfName)
      return connReqURLchanged;

   /* We are using autolocking, and it is important that tr69c is not holding any MDM locks when we
   * get here. because in BDK, 
   * 1. getFullPathToIpvxAddrLocked() will access objects in sysmgmt(other zone),
   * 2. rutTr69c_getDefaultLanIntfAddr() and rutTr69c_getRoutedAndConnectedWanIntfAddr() will send
   *    a CMS msg to tr69_md to get that info. tr69_md might be trying to save the config file at
   *    this exact same time, so it must be able to get all MDM locks.
   * otherwise, it will probably result in a circular deadlock. e.g. the old STL implementation where
   * it sends a CMS msg to tr69_md with auto holding tr69 zone 8 lock.
   */

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   if (EID_TR69C_2 == g_eIdTR69C)
   {
      eeId = CMS_EE_INDEX_2;
   }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1


#ifdef OMCI_TR69_DUAL_STACK
   // TODO: OMCI TR69 Dual stack is not supported in BDK yet.
   // The second tr69c is for configuring voice and should probably run in the
   // voice component.
   UBOOL8 isIPv4 = TRUE;
   char *pIpAddress = NULL;
   if ((ret = rutOmci_getIpHostAddress(boundIfName, &pIpAddress, &isIPv4)) == CMSRET_SUCCESS)
   {
      cmsUtl_strlcpy(ipAddress, pIpAddress, sizeof(ipAddress));
      CMSMEM_FREE_BUF_AND_NULL_PTR(pIpAddress);
   }
   else
#endif

   if (cmsUtl_strcmp(boundIfName, MDMVS_LOOPBACK) == 0)
   {
      cmsUtl_strlcpy(ipAddress, "127.0.0.1", sizeof(ipAddress));
   }
   else if (cmsUtl_strcmp(boundIfName, MDMVS_LAN) == 0)
   {
      /* LAN side is for testing only, use IPv4 only to make life simple */
      ret = rutTr69c_getDefaultLanIntfAddr(ipAddress);
   }
   else  // ANY_WAN or specific BoundIfName
   {
      ret = rutTr69c_getRoutedAndConnectedWanIntfAddr(boundIfName, ipAddress);
   }

   if (ret == CMSRET_SUCCESS)
   {
      if (cmsUtl_isValidIpv4Address(ipAddress))
      {
         snprintf(url, sizeof(url), "http://%s:%d%s", ipAddress, rut_getTr69cConnReqPort(eeId), TR69C_CONN_REQ_PATH);
      }
      else
      {
         cmsUtl_truncatePrefixFromIpv6AddrStr(ipAddress);
         snprintf(url, sizeof(url), "http://[%s]:%d%s", ipAddress, rut_getTr69cConnReqPort(eeId), TR69C_CONN_REQ_PATH);
      }
   }
   else
   {
      cmsLog_notice("failed to get ipAddress of the boundIf, ret=%d", ret);
      return connReqURLchanged;
   }

   // connReqURL changed
   if (cmsUtl_strcmp(acsState.connReqURL, url) != 0)
   {
      Dev2ManagementServerObject *acsCfg = NULL;
      InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

      connReqURLchanged = TRUE;

      // update connReqURL
      CMSMEM_REPLACE_STRING(acsState.connReqURL, url);

      // update connReqIpAddr, connReqIpAddrFullPath, connReqPath
      /*
      * ConnectionRequestURL has changed or has been set to the acsState
      * for the first time.  Update the 3 other variables associated with
      * connReqURL.
      */
      REPLACE_STRING_IF_NOT_EQUAL(acsState.connReqIpAddr, ipAddress);
      REPLACE_STRING_IF_NOT_EQUAL(acsState.connReqPath, TR69C_CONN_REQ_PATH);

      g_TR069WANIPChanged = 1;

      cmsLog_debug("connReqURL=%s ==> connReqIPAddr=%s connReqPath=%s",
                   acsState.connReqURL,
                   acsState.connReqIpAddr, acsState.connReqPath);

      CMSMEM_FREE_BUF_AND_NULL_PTR(acsState.connReqIpAddrFullPath);
      acsState.connReqIpAddrFullPath = getFullPathToIpvxAddrLocked(
            CMS_AF_SELECT_IPVX,
            acsState.connReqIpAddr);
      if (acsState.connReqIpAddrFullPath == NULL)
      {
         cmsLog_error("could not build full path to %s", acsState.connReqIpAddr);
         g_TR069WANIPChanged = 0;
         return connReqURLchanged;
      }
      else
      {
         cmsLog_debug("connReqIpAddrFullPath=%s", acsState.connReqIpAddrFullPath);
      }

      // update connectionRequestURL in MDM for others getting
      INIT_INSTANCE_ID_STACK(&iidStack);
      if ((ret = cmsObj_get(stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER), &iidStack, 0, (void *) &acsCfg)) != CMSRET_SUCCESS)
      {
         cmsLog_error("get DEV2_MANAGEMENT_SERVER failed, ret=%d", ret);
         return connReqURLchanged;
      }

      CMSMEM_REPLACE_STRING(acsCfg->connectionRequestURL, url);

      if ((ret = cmsObj_setFlags(acsCfg, &iidStack, OSF_NO_RCL_CALLBACK|OSF_NO_ACCESSPERM_CHECK)) != CMSRET_SUCCESS)
      {
         cmsLog_error("set DEV2_MANAGEMENT_SERVER failed, ret=%d", ret);
      }

#ifdef DMP_DEVICE2_XMPPCONNREQ_1
      // connReqXMPPConnection is set, and its status is not up
      // tr69c need to wait until XMPP connection up.
      if (acsCfg->connReqXMPPConnection)
         g_XMPPStatus = qdmXmpp_getXmppConnectionStatusLocked_dev2(acsCfg->connReqXMPPConnection);
#endif

      cmsObj_free((void **)&acsCfg);
   }

   return connReqURLchanged;
}


/* Copy settings from the MDM into acsState.
 * As a side effect, global variable.
 */
int updateTr69cCfgInfo_dev2(void)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2ManagementServerObject *acsCfg = NULL;
   UBOOL8 connReqURLchanged = FALSE;
   CmsRet ret;

   /* This function uses MDM auto-locking. Try to free MDM objects as soon as possible so the MDM
   * lock can be released.
   * This function (and all other sub-functions) should avoid accessing any objects in sysmgmt because 
   * when this function is called, sysmgmt has probably locked its MDM zones and is trying to do something
   * in the tr69 component. If this function does access any objects in sysmgmt, it must ensure that it 
   * does not hold any MDM zone locks in the tr69 component. Otherwise, there is a chance of circular 
   * deadlock between sysmgmt and tr69.
   */

   cmsLog_notice("Entered:");

   /*
    * Fill in our deviceInfo params only if has not been done before.
    * Once we've filled it in, no need to do it again.  It will not
    * change while the system is still up.
    */
   if (acsState.manufacturer == NULL)
   {
      Dev2DeviceInfoObject *deviceInfoObj=NULL;
      UINT32 getFlags = 0;

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
      if (EID_TR69C == g_eIdTR69C)
      {
         getFlags |= OGF_EID_TR69C_1;
      }
      else if (EID_TR69C_2 == g_eIdTR69C)
      {
         getFlags |= OGF_EID_TR69C_2;
      }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

      if ((ret = cmsObj_get(MDMOID_DEV2_DEVICE_INFO, &iidStack, getFlags, (void **) &deviceInfoObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("could not get DEV2_DEVICE_INFO object!, ret=%d", ret);
      }
      else
      {
         cmsLog_debug("get DEV2_DEVICE_INFO object");
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
         if (EID_TR69C_2 == g_eIdTR69C)
            cmsLog_debug("%s/%s/%s/%s", deviceInfoObj->manufacturer, deviceInfoObj->manufacturerOUI, deviceInfoObj->productClass, deviceInfoObj->X_BROADCOM_COM_E2E_SerialNumber);
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
            cmsLog_debug("%s/%s/%s/%s", deviceInfoObj->manufacturer, deviceInfoObj->manufacturerOUI, deviceInfoObj->productClass, deviceInfoObj->serialNumber);

         CMSMEM_REPLACE_STRING(acsState.manufacturer, deviceInfoObj->manufacturer);
         CMSMEM_REPLACE_STRING(acsState.manufacturerOUI, deviceInfoObj->manufacturerOUI);
         CMSMEM_REPLACE_STRING(acsState.productClass, deviceInfoObj->productClass);
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
         if (EID_TR69C_2 == g_eIdTR69C)
            CMSMEM_REPLACE_STRING(acsState.serialNumber, deviceInfoObj->X_BROADCOM_COM_E2E_SerialNumber);
         else
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
            CMSMEM_REPLACE_STRING(acsState.serialNumber, deviceInfoObj->serialNumber);


         cmsObj_free((void **) &deviceInfoObj);
      }
   }

   /*
    * Get managment server object.
    */
   INIT_INSTANCE_ID_STACK(&iidStack);
   if ((ret = cmsObj_get(stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER), &iidStack, 0, (void *) &acsCfg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("get of DEV2_MANAGEMENT_SERVER failed, ret=%d", ret);
      return 0;
   }

   // Enable CWMP
   if (!acsCfg->enableCWMP)
   {
      cmsObj_free((void **)&acsCfg);
      bcmuLog_knotice("CWMP is disabled, tr69c will exit now.");
      acsState.enableCWMP = 0;
      return 0;
   }
   else
   {
      acsState.enableCWMP = 1;
   }

   // Always copy boundIfName to acsState.
   if (acsCfg->X_BROADCOM_COM_BoundIfName != NULL)
   {
      REPLACE_STRING_IF_NOT_EQUAL(acsState.boundIfName,
                                  acsCfg->X_BROADCOM_COM_BoundIfName);
      cmsLog_debug("acsstate.boundIfName=%s <<= acsCfg.boundifname=%s",
                   acsState.boundIfName, acsCfg->X_BROADCOM_COM_BoundIfName);
   }

   // ACS URL
   /* case 1) : tr69c is alive, if URL is changed, we need to update acsState.acsURL, and reset retryCount
    *              to 0.
    *              Because lastConnectedURL can't be changed before cpe received InformResponse from ACS
    *              successfully, we can't reset retryCount at case 3.
    *
    * case 2) : tr69c is exit normally(such as we only have periodic inform, no retry, and out of select time
    *              out) or cpe just boot, when tr69c is launch again for some reason(value change, periodicinform), 
    *		     we need to initialize acsState.acsURL.
    *
    * case 3) : we will add  INFORM_EVENT_BOOTSTRAP in this case, because acsState.acsURL will lose
    *               its value when tr69c exit.(we will set the value of acsCfg->lastConnectedURL when we
    *               receive Informresponse)
    *
    */
   // XXX Check this logic in 504L03 devel.  It seems like the intention is
   // to see if acsCfg->URL is set to something, so the check here should be:
   // if (!IS_EMPTY_STRING(acsCfg->URL)), which checks NULL and empty string.
   if(acsCfg->URL != NULL)
   {
      /*case 1: tr69c is already up and running */
      if(acsState.acsURL != NULL)
      {
         if (cmsUtl_strcmp(acsState.acsURL, acsCfg->URL) != 0)
         {
            cmsMem_free(acsState.acsURL); 
            acsState.acsURL = cmsMem_strdup(acsCfg->URL);
            acsState.retryCount = 0; //reset retryCount when ACS URL is changed.
            acsState.cwmpVersion = CWMP_VERSION_1_2;
            changeNameSpaceCwmpVersionURL(acsState.cwmpVersion);
            needDisconnect = TRUE;
            cmsLog_debug("acsURL changed, add eIEBootStrap inform event");
         }
      }
      else /*case 2 : cpe just boot, so copy the URL from MDM */
      {
         acsState.acsURL = cmsMem_strdup(acsCfg->URL);
      }
      cmsLog_debug("acsState.acsURL=%s", acsState.acsURL);
   
      /*case 3 */
      if ((acsCfg->lastConnectedURL == NULL) ||
          (cmsUtl_strcmp(acsCfg->lastConnectedURL, acsCfg->URL) != 0))
      {
         addInformEventToList(INFORM_EVENT_BOOTSTRAP);
         cmsLog_debug("setting acsURL for the first time, add eIEBootStrap event to inform list. lastConnectedURL=%s, acsCfg->URL=%s", 
         acsCfg->lastConnectedURL, acsCfg->URL);

         /* when bootstrap is sent, parameters on table 5 of TR98 specification
          * needs to be reset back to default Active Notification.
          */
         setDefaultActiveNotification();
      }
   }
   else
   {
      /* if acsURL is not configured, don't bother updating other info yet
       * because they are all related to having a connection with the ACS.
       * When acsURL is configured, tr69c will get CMS_MSG_ACS_CONFIG_CHANGED,
       * and this function will be called again.
       */
      cmsObj_free((void **)&acsCfg);
      return 0;
   }
   
   // ACS username
   REPLACE_STRING_IF_NOT_EQUAL(acsState.acsUser, acsCfg->username);

   // ACS password
   REPLACE_STRING_IF_NOT_EQUAL(acsState.acsPwd, acsCfg->password);

   // connectionRequestUsername
   REPLACE_STRING_IF_NOT_EQUAL(acsState.connReqUser, acsCfg->connectionRequestUsername);

   // connectionRequestPassword
   REPLACE_STRING_IF_NOT_EQUAL(acsState.connReqPwd, acsCfg->connectionRequestPassword);

   // Periodic Inform Interval and Time
   if (acsState.informInterval != acsCfg->periodicInformInterval ||
       cmsUtl_strcmp(acsCfg->periodicInformTime, acsState.informTime))
   {
      acsState.informInterval = acsCfg->periodicInformInterval;
      CMSMEM_REPLACE_STRING(acsState.informTime, acsCfg->periodicInformTime);

      if (acsState.informEnable == TRUE)
      {
         cancelPeriodicInform();
         resetPeriodicInform(acsCfg->periodicInformTime,
                             acsCfg->periodicInformInterval);
      }
   }

   // Periodic Inform Enable
   if (acsState.informEnable != acsCfg->periodicInformEnable)
   {
      acsState.informEnable = acsCfg->periodicInformEnable;
      if (acsState.informEnable == TRUE)
      {
         resetPeriodicInform(acsCfg->periodicInformTime,
                             acsCfg->periodicInformInterval);
         cmsLog_debug("periodic inform is now enabled, add event INFORM_EVENT_PERIODIC");
      }
      else
      {
         cancelPeriodicInform();
      }
   }

   /* ManageableDeviceNotificationLimit.  Update limitNotificationList. */
   if (acsCfg->manageableDeviceNotificationLimit != 0)
   {
      handleNotificationLimit("Device.ManagementServer.ManageableDeviceNumberOfEntries",
                              acsCfg->manageableDeviceNotificationLimit,manageableDeviceNotificationLimitFunc);
   }

   cmsObj_free((void **)&acsCfg);

   // connectionRequestURL
   connReqURLchanged = updateConnectionRequestURL_dev2(acsState.boundIfName);

   cmsLog_debug("Exit");
   return connReqURLchanged;
}


// update Connection Request information from the MDM into acsState.
void updateConnectionRequestInfo_dev2(void)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2ManagementServerObject *acsCfg = NULL;
   CmsRet ret;

   cmsLog_notice("Entered:");

   if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, TR69C_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get lock, ret=%d", ret);
      return;
   }
   
   /*
    * Get managment server object.
    */
   INIT_INSTANCE_ID_STACK(&iidStack);
   if ((ret = cmsObj_get(stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER), &iidStack, OGF_NO_VALUE_UPDATE, (void *) &acsCfg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("get of DEV2_MANAGEMENT_SERVER failed, ret=%d", ret);
      cmsLck_releaseAllZoneLocks();
      return;
   }

   cmsLck_releaseAllZoneLocks();

   // connectionRequestUsername
   REPLACE_STRING_IF_NOT_EQUAL(acsState.connReqUser, acsCfg->connectionRequestUsername);

   // connectionRequestPassword
   REPLACE_STRING_IF_NOT_EQUAL(acsState.connReqPwd, acsCfg->connectionRequestPassword);

   cmsObj_free((void **)&acsCfg);

   cmsLog_debug("Exit");
   return;
}


/*qingpu : save URL to LastConnectedURL if necessary---move from rpcState.c*/
void saveLastConnectedURL_dev2(void)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2ManagementServerObject *acsCfg = NULL;
   UBOOL8 lastconnectedURLchanged = FALSE;
   CmsRet ret;
   
   /*
    * Get managment server object.
    */
   INIT_INSTANCE_ID_STACK(&iidStack);
   if ((ret = cmsObj_get(stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER), &iidStack, 0, (void *) &acsCfg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("get of DEV2_MANAGEMENT_SERVER failed, ret=%d", ret);
      cmsLck_releaseLock();
      return;
   }

   if(acsCfg->URL != NULL)
   {
      if (acsCfg->lastConnectedURL == NULL){
         acsCfg->lastConnectedURL = cmsMem_strdup(acsCfg->URL);
         lastconnectedURLchanged = TRUE;
      }
      else if(strcmp(acsCfg->lastConnectedURL, acsCfg->URL) != 0)
      {
         cmsMem_free(acsCfg->lastConnectedURL); 
         acsCfg->lastConnectedURL = cmsMem_strdup(acsCfg->URL);
         lastconnectedURLchanged = TRUE;
      }

      cmsLog_debug("saving URL to lastConnectedURL. lastConnectedURL=%s, acsCfg->URL=%s", 
      acsCfg->lastConnectedURL, acsCfg->URL);

      if(lastconnectedURLchanged)
      {
         ret=cmsObj_set(acsCfg, &iidStack);
         if(ret != CMSRET_SUCCESS)
         {
            cmsLog_error("cmsObj_set MDMOID_DEV2_MANAGEMENT_SERVER failed ret=%d", ret);
         }
         else
         {
            if (cmsMdm_isCmsClassic())
            {
               setsaveConfigFlag(TRUE);
            }
            else
            {
               // in BDK mode: since we only modified the local 
               // ManagmentServer params, only need to save the local MDM.
               // Saving all remote MDM's can cause lock ups in certain
               // complex GPON configs.
               cmsMgm_saveLocalConfigToFlash();
            }
         }
      }
   }

   cmsObj_free((void **) &acsCfg);
}


#endif /* DMP_DEVICE2_BASELINE_1 */
