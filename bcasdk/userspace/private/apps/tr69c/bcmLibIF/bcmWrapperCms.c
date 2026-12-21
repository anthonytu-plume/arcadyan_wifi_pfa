/***********************************************************************
 *
 *  Copyright (c) 2017  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:standard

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

#include <sys/sysinfo.h>

#include "cms.h"
#include "cms_core.h"
#include "cms_util.h"

#include "inc/appdefs.h"
#include "bcmWrapper.h"
#include "bcmConfig.h"

#include "cms_image.h"
#include "bcm_flashutil.h"
#include "bcm_imgutil_api.h"
#include "bcm_imgutil.h"
#include "bcm_boardutils.h"
#include "cms_qdm.h"
#include "cms_msg.h"
#include "bcm_fsutils.h"
#include "bcm_generic_hal.h"
#include "genutil_rbtree.h"
#include "genutil_bcmstdlib_s.h"

extern void *msgHandle;
extern ACSState acsState;
extern InformEvList informEvList;
extern TransferInfo transferList;
extern CmsEntityId   g_eIdTR69C;

/* in mainCms.c */
extern UINT32 g_atmDiagRequests;
extern UBOOL8 g_pingDiagRequested;
extern UBOOL8 g_tracertDiagRequested;
extern UBOOL8 g_uploadDiagRequested;
extern UBOOL8 g_downloadDiagRequested;
extern UBOOL8 g_obudpstDiagRequested;
extern UBOOL8 g_serverselectionDiagRequested;
extern UBOOL8 g_ethcableDiagRequested;


extern void downloadStop(char *msg, int status);  /* in httpDownload.c */
extern void setsaveConfigFlag(UBOOL8 flagh); /* in RPCState.h */
extern void saveConfigurations(void); /* in RPCState.h */
extern void changeNameSpaceCwmpVersionURL(int version);
extern MdmObjectId stdOid2EeOid (MdmObjectId oldOid);
extern char* tr69c_getScratchPadKey(eScratchPadKeyType keyType);
extern CmsRet tr69c_fullPathToXlateFullPath(const char *fullpath, char **xlateFullpath);
extern CmsRet tr69c_pathDescriptorToStdFullPath(const MdmPathDescriptor *pathDesc, char **fullpath);
extern int tr69c_scheduleDownloadDelaySec(const DownloadReq *r);

#ifdef SUPPORT_DM_PURE181
/* Defined in userspace/private/libs/cms_core/linux/device2/rut2_firmware.c */
extern CmsRet rutFwImg_updateFirmwareObject(eFileType efileType);
#endif

#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
extern UBOOL8 doSendAutonTransferComplete;
#endif

/** Do system reboot.
 */
void wrapperReset(void)
{
   cmsLog_notice("Starting reboot sequence...");

   bcmUtl_loggedBusybox_reboot("tr69c", REBOOT_REASON_MANAGEMENT_REBOOT);

   return;
}


/*
* Call library factory reset 
*/
UBOOL8 wrapperFactoryReset(void)
{
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_notice("invalidating config flash (restore to default)");
   if ((ret = cmsLck_acquireLockWithTimeout(TR69C_LOCK_TIMEOUT)) == CMSRET_SUCCESS)
   {
      cmsMgm_invalidateConfigFlash();
      cmsLck_releaseLock();
      wrapperReset();
      return TRUE;
   }
   else
   {
      cmsLog_error("Could not get lock to invalidate configuration flash, ret=%d", ret);
      return FALSE;
   }
}


/* this routine just set some parameters to have
 * default active notification as defined in section 2.4
 * of TR98 specfication and TR181-181-2-15-1-cwmp 
 */
void setDefaultActiveNotification(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   int numEntries = 0;   
   
   if (cmsMdm_isCmsClassic())
   {
      PhlSetParamAttr_t *pSetParamAttrList=NULL;

      if ((cmsLck_acquireLockWithTimeout(TR69C_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
      {
         cmsLog_error("could not get lock");
         return;
      }
      /* initialize the default active notifiction parameter list to set */
      setDefaultActiveNotificationLocked(&pSetParamAttrList,&numEntries);

      ret = cmsPhl_setParameterAttributes(pSetParamAttrList,numEntries);

      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Cannot set parameters to default active notifications: ret %d\n",ret);  
      }
      CMSMEM_FREE_BUF_AND_NULL_PTR(pSetParamAttrList);
      cmsLck_releaseLock();
      setsaveConfigFlag(TRUE);
      saveConfigurations();
   }
   else
   {
      // BDK mode
      BcmGenericParamAttr *paramAttrArray;
      BcmGenericParamAttr *pAttr;
#ifdef SUPPORT_OPENPLAT      
      int numOfEu = 0;
#endif      
      int i = 0;

      /* Default Active Notification Parameters TR-181-2-15-1-cwmp
       * Device.ManagementServer.ConnectionRequestURL
       * Device.ManagementServer.ConnReqJabberID
       * Device.GatewayInfo.ManufacturerOUI
       * Device.GatewayInfo.ProductClass
       * Device.GatewayInfo.SerialNumber
       * Device.ZipBee.Interface.{i}.IEEEAddress - Not supported
       * Device.SoftwareModules.ExecutionUnit.{i}.Status
       */

      /* find out number of entries we support in MDM now */
      /* Device.ManagementServer.ConnectionRequestURL */
      numEntries++;
   
#ifdef SUPPORT_XMPP
      /* Device.ManagementServer.ConnReqJabberID */
      numEntries++;
#endif

#ifdef DMP_DEVICE2_GATEWAYINFO_1
      /* we support all 3 paremeters in GatewayInfo */
      numEntries += 3;
#endif

#ifdef SUPPORT_OPENPLAT
      {
         CmsRet ret = CMSRET_SUCCESS;
         SwModulesObject *swObj=NULL;
         InstanceIdStack iidStack;
      
         INIT_INSTANCE_ID_STACK(&iidStack);      
         
         /* Device.SoftwareModules.ExecutionUnit.{i}.Status, but find out the number of EUs first */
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
         numEntries += numOfEu;
      }
#endif

      paramAttrArray = cmsMem_alloc(numEntries * sizeof(BcmGenericParamAttr),ALLOC_ZEROIZE);
      if (paramAttrArray == NULL)
      {
         cmsLog_error("Cannot alloc BcmGenericParamAttr to set default notfication: ret %d\n",ret);           
         return;
      }

      /* init active notification */
      for (i=0; i < numEntries; i++)
      {
         paramAttrArray[i].setNotif = TRUE;
         paramAttrArray[i].notif = NDA_TR69_ACTIVE_NOTIFICATION;
      }

      /* init the full path of paramAttrArray */
      pAttr = &paramAttrArray[0];
      tr69c_fullPathToXlateFullPath("Device.ManagementServer.ConnectionRequestURL",&(pAttr->fullpath));

#ifdef SUPPORT_XMPP
      pAttr++;
      tr69c_fullPathToXlateFullPath("Device.ManagementServer.ConnReqJabberID",&(pAttr->fullpath));
#endif

#ifdef DMP_DEVICE2_GATEWAYINFO_1
      pAttr++;
      tr69c_fullPathToXlateFullPath("Device.GatewayInfo.ManufacturerOUI",&(pAttr->fullpath));
      
      pAttr++;
      tr69c_fullPathToXlateFullPath("Device.GatewayInfo.ProductClass",&(pAttr->fullpath));

      pAttr++;
      tr69c_fullPathToXlateFullPath("Device.GatewayInfo.SerialNumber",&(pAttr->fullpath));
#endif
   
#ifdef SUPPORT_OPENPLAT
      {
         MdmPathDescriptor pathDesc=EMPTY_PATH_DESCRIPTOR;
         InstanceIdStack iidStack;
         EUObject *EU=NULL;
      
         i = 0;
         INIT_INSTANCE_ID_STACK(&iidStack);
         while (cmsObj_getNextFlags(MDMOID_EU, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&EU) == CMSRET_SUCCESS)
         {
            pAttr++;
            i++;
            pathDesc.oid = MDMOID_EU;
            (void)memcpy_s(&(pathDesc.iidStack), sizeof(pathDesc.iidStack), &iidStack, sizeof(iidStack));
            /* I do not need to consider about tr69c and tr69c_1 for PON because
             * openplat is not going fall until their special tr69 application 
             */
            pathDescriptorToEuStatusFullPath(&pathDesc,&(pAttr->fullpath));
            cmsObj_free((void **)&EU);

            /* just in case there are new EU added while we are doing this? */
            if (i > numOfEu)
            {
               break;
            }
         } /* while all eus */
      }
#endif

      ret = bcmGeneric_setParameterAttributesFlags(paramAttrArray,numEntries,OGF_ZBUS_SAVE_ON_SUCCESS);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Cannot set parameters to default active notifications: ret %d\n",ret);  
      }
      bcm_generic_freeParamAttrArray(&paramAttrArray, numEntries);
   }
   return;
}

void saveLastConnectedURL(void)
{
#if defined(SUPPORT_DM_LEGACY98)
   saveLastConnectedURL_igd();
#elif defined(SUPPORT_DM_HYBRID)
   saveLastConnectedURL_igd();
#elif defined(SUPPORT_DM_PURE181)
   saveLastConnectedURL_dev2();
#elif defined(SUPPORT_DM_DETECT)
   (cmsMdm_isDataModelDevice2() ? saveLastConnectedURL_dev2() : saveLastConnectedURL_igd());
#endif
}


extern UBOOL8 saveConfigFlag;  // defined in RPCState.c
// In BDK, this will only save the local MDM.  In CMS, save the entire
// monolithic MDM.  This is modeled after saveConfigurations in in RRPCState.c
void saveConfigurationsLocal(void)
{
   if (saveConfigFlag)
   {
      if (cmsMdm_isCmsClassic())
      {
         wrapperSaveConfigurations();
      }
      else
      {
         cmsMgm_saveLocalConfigToFlash();
      }

      saveConfigFlag = FALSE;
   }
}

/** Ask MDM to flush config to flash.
*/
void wrapperSaveConfigurations(void)
{
   CmsRet ret;

   // With MDM Zone locking and full auto-lock, it is better to call
   // cmsMgm_saveConfigToFlash without lock (enables backoff and retry).
   if ((ret = cmsMgm_saveConfigToFlash()) != CMSRET_SUCCESS)
   {
      cmsLog_error("saveConfigToFlash failed, ret=%d", ret);
   }
   else
   {
      cmsLog_debug("config saved to flash");
   }

   return;
}


/* downloadComplete()
*  Called when image has been downloaded. If successful the *buf will point to the
*  image buffer. If *buf is NULL the download failed.
*/
CmsRet downloadComplete(DownloadReq *r, char *buf)
{
   CmsImageFormat format = CMS_IMAGE_FORMAT_INVALID;
   CmsRet ret = CMSRET_SUCCESS;

   if (r == NULL)
   {
      cmsLog_error("DownloadReq is NULL!");
      return CMSRET_INTERNAL_ERROR;
   }
   else if (buf == NULL)
   {
      cmsLog_error("NULL buf! length=%d type=%d", r->fileSize, r->efileType);
      return CMSRET_INTERNAL_ERROR;
   }

   cmsLog_notice("Entered: buf=%p fileSize=%d fileType=%d",
                  buf, r->fileSize, r->efileType);

   {
      // detect format and validate.
      format = cmsImg_validateImage(buf, r->fileSize, msgHandle);
      if (format == CMS_IMAGE_FORMAT_INVALID)
      {
         cmsLog_error("downloadComplete -- invalid image format");
         downloadStop("Invalid image format", 9010);
         ret = CMSRET_INVALID_IMAGE;
      }
      else if (format == CMS_IMAGE_FORMAT_XML_CFG && r->efileType != eVendorConfig)
      {
         cmsLog_error("parse says XML CFG, but stated type is %d", r->efileType);
         downloadStop("Invalid image format", 9010);
         ret = CMSRET_INVALID_IMAGE;
      }
      else
      {
         printf("tr69c: downloadComplete: len=%d format=0x%x fileType=%d\n",
                r->fileSize, format, r->efileType);

         if (format == CMS_IMAGE_FORMAT_BROADCOM)
         {
            if ((r->efileType != eFirmwareUpgrade) &&
                (r->efileType != eFirmwareStored))
            {
               cmsLog_error("fileType %d inconsistent with IMAGE_FORMAT_BROADCOM", r->efileType);
               //Should not happen, keep going.
            }

            // Use new incremental write for UBoot pkgtb format.
            // Kinda pointless for TR69, since we've already allocated and
            // downloaded the entire thing.  Maybe we can fix in the future.
            ret = cmsImg_writeImageIncremental(buf, r->fileSize);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("downloadComplete -- incremental write failed ret=%d", ret);
               downloadStop("Invalid image format", 9010);
               return CMSRET_INVALID_IMAGE;
            }
            // If successful, fall through and execute rest of the code.
         }

         downloadStop("Download successful", 0);

         if (r->efileType == eVendorConfig)
         {
            tr69SaveConfigFileInfo(r);
         }

         if (format != CMS_IMAGE_FORMAT_BROADCOM)
         {
            // This path is probably just for config files.
            cmsLog_notice("writing non-FORMAT_BROADCOM file");
            ret = cmsImg_writeValidatedConfig(buf, r->fileSize, format, msgHandle);
            // On success, the function above will reboot the system so we
            // will not come back here.  But on error, we come back here and
            // log the error.
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("writeValidatedConfig failed, ret=%d", ret);
            }
         }

         // save some info to scratchpad to send to ACS on next system boot.
         // hmm, should we only do this if ret == CMSRET_SUCCESS?
         tr69SaveTransferList();

         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("write of validated image failed, ret=%d", ret);
         }
         else
         {
            cmsLog_debug("image written");

            if (r->efileType == eFirmwareUpgrade ||
                r->efileType == eFirmwareStored)
            {
#ifdef SUPPORT_DM_PURE181
               // This function sets up all the state needed before reboot.
               rutFwImg_updateFirmwareObject(r->efileType);
#else
               // TR98 data model just COMMITs the new image.
               if (r->efileType == eFirmwareUpgrade)  // Type-1
               {
                  printf("FirmwareSelect: COMMIT the NEW_IMAGE (in partition %s)\n",
                         ((getBootPartition() == 1) ? "2" : "1"));
                  if (setBootImageState(BOOT_SET_NEW_IMAGE) != 0)
                     cmsLog_error("setBootImageState(BOOT_SET_NEW_IMAGE) failed");
               }
               else
               {
                  // eFirmwareStored == Type-6
                  cmsLog_error("Type-6 firmware download not supported in TR98");
                  ret = CMSRET_INVALID_ARGUMENTS;
               }
#endif  /* SUPPORT_DM_PURE181 */
            }

            if (r->efileType != eFirmwareStored)
            {
               printf("tr69c: download complete, image written, rebooting system.\n");
               fflush(stdout);
#ifdef SUPPORT_FW_UPGRADE_WDT
               bcmUtl_startRebootWatchdog();
#endif
               bcmUtl_loggedBusybox_reboot("tr69c", REBOOT_REASON_SOFTWARE_UPGRADE);
               // The original code did an immediate hardware reset, so 
               // execution would not continue past this point.  Simulate old
               // behavior by sleeping a bit and then exit.
               sleep(120);
               exit(0);
            }
         }
      }
   }

   cmsLog_debug("Exit, ret=%d", ret);
   return ret;
}


eWanState getRealWanState(const char *ifName)
{
   CmsMsgHeader *msg;
   char *data;
   void *msgBuf;
   UINT32 msgDataLen = 0;
   eWanState realWanState;
   CmsRet ret;


   if (ifName != NULL)
   {
      msgDataLen = strlen(ifName) + 1;
   }

   msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader) + msgDataLen, ALLOC_ZEROIZE);
   if (NULL == msgBuf)
   {
      cmsLog_error("Failed to allocate %zu bytes for GET_WAN_CONN_STATUS msg, "
                   "just return eWAN_INACTIVE",
                   sizeof(CmsMsgHeader) + msgDataLen);
      realWanState = eWAN_INACTIVE;
      return realWanState;
   }

   msg = (CmsMsgHeader *)msgBuf;

   msg->type = CMS_MSG_GET_WAN_CONN_STATUS;
   msg->src = g_eIdTR69C;
   msg->dst = EID_SSK;
   msg->flags_request = 1;

   if (ifName != NULL)
   {
      msg->dataLength = msgDataLen;
      // only copy ifName if length is non-zero, otherwise, we just leave a null-termination in the msg body
      if (msgDataLen > 1)
      {
         data = (char *) (msg + 1);
         cmsUtl_strlcpy(data, ifName, msgDataLen);
      }
   }

   /*
    * ssk will reply with TRUE or FALSE for wan connection up.
    * Need to check for that instead of the usual CMSRET enum.
    */
   /* coverity[tainted_data] Coverity is worried about dataLength, but it is correct, and cmsMsg_sendAndGetReply sanity checks it */
   ret = cmsMsg_sendAndGetReply(msgHandle, msg);
   if (ret == TRUE)
   {
      cmsLog_debug("ssk says boundIfName=%s is up", acsState.boundIfName);
      realWanState = eWAN_ACTIVE;
   }
   else
   {
      cmsLog_debug("ssk says boundIfName=%s is not up", acsState.boundIfName);
      realWanState = eWAN_INACTIVE;
   }

   cmsMem_free(msgBuf);

   return realWanState;
}


/*
 * Save the TR69 state values across the reboot.
 * I think the recommended time to call this function is when some state
 * change has occured and we want to save that state.  Not at shutdown time,
 * because at shutdown time, this app could be killed at any moment or power
 * goes out, and we do not want to be caught in the middle of writing to the
 * scratchpad.
*/
void saveTR69StatusItems(void)
{
   CmsRet ret;
   uGWStateData gwStateData;
   GWStateData_v2 *gwState = &(gwStateData.v2);
   ACSState    *a = &acsState;
   char *key_acsstate = NULL;

   cmsLog_notice("Entered:");

   memset(&gwStateData, 0, sizeof(uGWStateData));

   /* fill State Data structure from acsState data */
   if (a->downloadCommandKey)
   {
      cmsUtl_strlcpy(gwState->downloadCommandKey, a->downloadCommandKey, sizeof(gwState->downloadCommandKey));
   }
   if (a->rebootCommandKey)
   {
      cmsUtl_strlcpy(gwState->rebootCommandKey, a->rebootCommandKey, sizeof(gwState->rebootCommandKey));
   }
   if (a->dlFaultMsg)
   {
       cmsUtl_strlcpy(gwState->dlFaultMsg, a->dlFaultMsg, sizeof(gwState->dlFaultMsg));
   }
   gwState->contactedState  = informState;
   gwState->dlFaultStatus   = a->dlFaultStatus;
   gwState->startDLTime     = a->startDLTime;
   gwState->endDLTime       = a->endDLTime;
   gwState->retryCount      = a->retryCount;
   if (a->scheduledInformTime > 0)
   {
      time_t now = time(NULL);

      // 0 means no scheduled Inform, assign at least 1 second delay after rebooting.
      gwState->scheduledInformDelaySeconds = (a->scheduledInformTime > now+1) ?  (a->scheduledInformTime - now) : 1;
      if (a->scheduleInformCommandKey)
      {
         cmsUtl_strlcpy(gwState->scheduleInformCommandKey, a->scheduleInformCommandKey, sizeof(gwState->scheduleInformCommandKey));
      }
   }
   
   /* save inform event list */
   /* Verify that our runtime inform event list does not overflow the list
    * on flash.
    */
   {
      int i;
      int flashEvCount = sizeof(gwState->informEvList)/sizeof(unsigned char);

      if (informEvList.informEvCnt > flashEvCount)
      {
         cmsLog_error("Runtime Event list size is %d, flash list size is %d, truncating!!",
               informEvList.informEvCnt, flashEvCount);
         gwState->informEvCount = flashEvCount;
      }
      else
      {
         cmsLog_debug("saving %d events", informEvList.informEvCnt);
         gwState->informEvCount = informEvList.informEvCnt;
      }

      for (i=0; i<gwState->informEvCount; i++)
      {
         gwState->informEvList[i] = informEvList.informEvList[i];
         cmsLog_debug("%d: saving (code=%d) %s", i, gwState->informEvList[i],
                      getInformEvtString(gwState->informEvList[i]));
      }
   }

   gwState->cwmpVersion = acsState.cwmpVersion;
   gwState->dataModel = acsState.dataModel;
#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
   gwState->doSendAutonTransferComplete = doSendAutonTransferComplete;
#endif

   key_acsstate = tr69c_getScratchPadKey(SPKT_ACSSTATE_V2);
   if (NULL == key_acsstate)
   {
      cmsLog_error("unable to get keytype=%d from scratchpad", SPKT_ACSSTATE_V2);
   }
   else
   {
      ret = cmsPsp_set(key_acsstate, &gwStateData, sizeof(uGWStateData));
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Unable to save TR69 state (%d) in scratchpad, ret=%d",
                   SPKT_ACSSTATE, ret);
      }
      else
      {
         cmsLog_notice("ACS state saved to scratchpad! key=%s", key_acsstate);
      }
   }

   // Write back to old version GWStateData to cover image downgrading...
   key_acsstate  = tr69c_getScratchPadKey(SPKT_ACSSTATE);
   if (key_acsstate != NULL)
   {
      SINT32 count;
      count = cmsPsp_get(key_acsstate, &gwStateData, 0);
      if (count != 0)  // legacy data is stored in psp
      {
         // Because we put 0 in data length, the buffer is not filled in the data.
         // But we can get the real data size (in negative number).
         count = count * (-1);
         ret = CMSRET_INVALID_IMAGE;
         if (count == GWSTATE_V1_32_SIZE)
         {
            GWStateData_v1_32 data;
            gwstate_convert_v2_to_v1_32(gwState, &data);
            ret = cmsPsp_set(key_acsstate, &data, GWSTATE_V1_32_SIZE);
         
         }
         else if (count == GWSTATE_V1_64_SIZE)
         {
            GWStateData_v1_64 data;
            gwstate_convert_v2_to_v1_64(gwState, &data);
            ret = cmsPsp_set(key_acsstate, &data, GWSTATE_V1_64_SIZE);
         }
         else if (count == GWSTATE_V1P_32_SIZE)
         {
            GWStateData_v1p_32 data;
            gwstate_convert_v2_to_v1p_32(gwState, &data);
            ret = cmsPsp_set(key_acsstate, &data, GWSTATE_V1P_32_SIZE);
         }
         else if (count == GWSTATE_V1P_64_SIZE)
         {
            GWStateData_v1p_64 data;
            gwstate_convert_v2_to_v1p_64(gwState, &data);
            ret = cmsPsp_set(key_acsstate, &data, GWSTATE_V1P_64_SIZE);
         }


         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Unable to save TR69 state (%d) in scratchpad, ret=%d",
                         SPKT_ACSSTATE, ret);
         }
         else
         {
            cmsLog_notice("ACS state saved to scratchpad! key=%s", key_acsstate);
         }
      }
   }
   return;
}  /* End of saveTR69StatusItems() */


void retrieveTR69StatusItems(void)
{
   uGWStateData gwStateData = {0};
   GWStateData_v2 *objValue = NULL; 

   SINT32 count, i;
   char *key_acsstate = NULL;
   char *key_acsstate2 = NULL;

   cmsLog_notice("Entered:");

   key_acsstate  = tr69c_getScratchPadKey(SPKT_ACSSTATE);
   key_acsstate2 = tr69c_getScratchPadKey(SPKT_ACSSTATE_V2);
   
   if (key_acsstate == NULL && key_acsstate2 == NULL)
   {
      cmsLog_error("invalid SP key");
      return;
   }

   count = cmsPsp_get(key_acsstate2, &gwStateData, 0);
   if (count == 0)
   {
      cmsLog_debug("No state v2 data found in scratch pad. try state v1");
      count = cmsPsp_get(key_acsstate, &gwStateData, 0);
      if (count == 0)
      {
         cmsLog_notice("No existing state info found in scratch pad.");
         return;
      }
   }

   // Because we put 0 in data length, the buffer is not filled in the data.
   // But we can get the real data size (in negative number).
   count = count * (-1);
   cmsLog_debug("The size of state info is scratch pad is %d", count);

   if (count == GWSTATE_V1_32_SIZE)
   {
       GWStateData_v1_32 data;
       count = cmsPsp_get(key_acsstate, &data, GWSTATE_V1_32_SIZE);
       gwstate_convert_v1_32_to_v2(&data, &gwStateData);
   }
   else if (count == GWSTATE_V1_64_SIZE)
   {
       GWStateData_v1_64 data;
       count = cmsPsp_get(key_acsstate, &data, GWSTATE_V1_64_SIZE);
       gwstate_convert_v1_64_to_v2(&data, &gwStateData);
   }
   else if (count == GWSTATE_V1P_32_SIZE)
   {
       GWStateData_v1p_32 data;
       count = cmsPsp_get(key_acsstate, &data, GWSTATE_V1P_32_SIZE);
       gwstate_convert_v1p_32_to_v2(&data, &gwStateData);
   }
   else if (count == GWSTATE_V1P_64_SIZE)
   {
       GWStateData_v1p_64 data;
       count = cmsPsp_get(key_acsstate, &data, GWSTATE_V1P_64_SIZE);
       gwstate_convert_v1p_64_to_v2(&data, &gwStateData);
   }
   // The GWStateData structure might be expanded in the future. load it anyway.
   else if (count >= UGWSTATEDATA_SIZE)  
   {
      void *buffer = NULL;
      buffer = cmsMem_alloc(count, ALLOC_ZEROIZE);

      if (buffer != NULL)
      {
         count = cmsPsp_get(key_acsstate2, buffer, count);
         // Copy over the leading data that we can handle in this revision.
         (void)memcpy_s(&gwStateData, sizeof(gwStateData), buffer, count);
         cmsMem_free(buffer);
      }
      else
      {
         cmsLog_error("Could not allocate %d bytes for GWStateData, just return", count);
         return;
      }
   }

   objValue = &gwStateData.v2;
   acsState.cwmpVersion = CWMP_VERSION_1_2;
   
   /* check to make sure the data model mode hasn't changed from the last time tr69c ran */
   if (acsState.dataModel != objValue->dataModel)
   {
      /* erase all previously stored acsState, and PSP data */
      /* the old state is no long relevant because data model has changed. */
      cmsPsp_set(key_acsstate,NULL,0);
      cmsPsp_set(key_acsstate2,NULL,0);
      return;
   }

   if (acsState.downloadCommandKey)
   {
      cmsMem_free(acsState.downloadCommandKey);
      acsState.downloadCommandKey = NULL;
   }
   acsState.downloadCommandKey = cmsMem_strdup(objValue->downloadCommandKey);

   if (acsState.rebootCommandKey)
   {
      cmsMem_free(acsState.rebootCommandKey);
      acsState.rebootCommandKey = NULL;
   }
   acsState.rebootCommandKey = cmsMem_strdup(objValue->rebootCommandKey);

   if (acsState.dlFaultMsg)
   {
      cmsMem_free(acsState.dlFaultMsg);
      acsState.dlFaultMsg = NULL;
   }
   acsState.dlFaultMsg = cmsMem_strdup(objValue->dlFaultMsg);

   acsState.dlFaultStatus = objValue->dlFaultStatus;
   acsState.startDLTime   = objValue->startDLTime;
   acsState.endDLTime     = objValue->endDLTime;

   acsState.retryCount    = objValue->retryCount;
   cmsLog_debug("retryCount=%d", acsState.retryCount);

   informState            = objValue->contactedState;
   cmsLog_debug("informState=%d", informState);

   if (objValue->scheduledInformDelaySeconds != 0)
   {
      acsState.scheduledInformTime = time(NULL) + objValue->scheduledInformDelaySeconds;
      if (acsState.scheduleInformCommandKey != NULL)
      {
         cmsMem_free(acsState.scheduleInformCommandKey);
         acsState.scheduleInformCommandKey = NULL;
      }
      acsState.scheduleInformCommandKey = cmsMem_strdup(objValue->scheduleInformCommandKey);
      cmsLog_debug("re-schedule Inform %u seconds (cmdkey:%s)",
                   objValue->scheduledInformDelaySeconds, objValue->scheduleInformCommandKey);
   }

   /* retrieve inform states and inform event list from scratch pad.
    * TR69c may exit due to time out before an inform message could be sent out.
    * The number of events that can be saved in scratch pad is greater than
    * the runtime value.  Verify that number saved in scratch pad does not
    * overrun the runtime value (although it should not be possible to
    * write that many into the scratch pad in the first place.)
    */
   if (objValue->informEvCount > MAXINFORMEVENTS)
   {
      cmsLog_error("%d events stored in flash, can only restore %d, truncating!",
                   objValue->informEvCount, MAXINFORMEVENTS);
      informEvList.informEvCnt = MAXINFORMEVENTS;
   }
   else
   {
      cmsLog_debug("restoring %d events from flash", objValue->informEvCount);
      informEvList.informEvCnt = objValue->informEvCount;
   }

   for (i = 0; i < informEvList.informEvCnt; i++)
   {
      informEvList.informEvList[i] = objValue->informEvList[i];
      cmsLog_debug("%d: restoring (code=%d) %s", i,
                    informEvList.informEvList[i],
                    getInformEvtString(informEvList.informEvList[i]));
   }

   acsState.cwmpVersion = objValue->cwmpVersion;

#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
   doSendAutonTransferComplete = objValue->doSendAutonTransferComplete;
#endif

   /* the default namespace ID is cwmpv1.2.  If it was cwmp1.0 communicating with ACS, change it to cwmp1.0 */
   if ((acsState.cwmpVersion != CWMP_VERSION_1_0) && (acsState.cwmpVersion != CWMP_VERSION_1_2))
   {
      acsState.cwmpVersion = CWMP_VERSION_1_2;
   }
   changeNameSpaceCwmpVersionURL(acsState.cwmpVersion);

   return;
}


/*************** BEGIN FUNCTIONS MUST ALREADY HAVE MDM LOCK ********************/

void updateCredentialsInfo(void)
{
   MdmPathDescriptor    path;
   PhlGetParamValue_t   *pParamValue = NULL;
   CmsRet               ret = CMSRET_SUCCESS;

   memset(&path, 0, sizeof(path));

   if (acsState.dataModel == DATA_MODEL_TR181)
   {
      path.oid = stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER);
   }
   else
   {
      path.oid = MDMOID_MANAGEMENT_SERVER;
   }
   snprintf(path.paramName, sizeof(path.paramName), "%s", Username);
   ret = cmsPhl_getParamValueFlags(&path, OGF_NO_VALUE_UPDATE, &pParamValue);

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsPhl_getParamValue error: %d", ret);
   }
   else
   {
      if (cmsUtl_strcmp(acsState.acsUser, pParamValue->pValue) != 0)
      {
         cmsMem_free(acsState.acsUser);
         acsState.acsUser = cmsMem_strdup(pParamValue->pValue);
      }
      cmsPhl_freeGetParamValueBuf(pParamValue, 1);
   }

   snprintf(path.paramName, sizeof(path.paramName), "%s", Password);
   ret = cmsPhl_getParamValueFlags(&path, OGF_NO_VALUE_UPDATE, &pParamValue);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsPhl_getParamValue error: %d", ret);
   }
   else
   { 
      if (cmsUtl_strcmp(acsState.acsPwd, pParamValue->pValue) != 0)
      {
         cmsMem_free(acsState.acsPwd);
         acsState.acsPwd = cmsMem_strdup(pParamValue->pValue);
      }
      cmsPhl_freeGetParamValueBuf(pParamValue, 1);
   }
}

CmsRet setMSrvrURL(const char *value)
{
   PhlSetParamValue_t   paramValue;
   CmsRet               ret;

   cmsLog_debug("=====>ENTER, url=%s", value);

   memset(&paramValue, 0, sizeof(paramValue));

   if (acsState.dataModel == DATA_MODEL_TR181)
   {
      paramValue.pathDesc.oid = stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER);
   }
   else
   {
      paramValue.pathDesc.oid = MDMOID_MANAGEMENT_SERVER;
   }
   snprintf(paramValue.pathDesc.paramName, sizeof(paramValue.pathDesc.paramName), "%s", URL);
   paramValue.pValue = (char *)value;
   paramValue.status = CMSRET_SUCCESS;
      
   ret = cmsPhl_setParameterValues(&paramValue, 1);
   if (ret != CMSRET_SUCCESS || paramValue.status != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsPhl_setParamValues error: %d, %d", ret, paramValue.status);
   }
   else
   {
      if (acsState.acsURL == NULL || strcmp(acsState.acsURL, value))
      {
         /* This is a new ACS URL, mark this one as "never contacted". */
         setInformState(eACSNeverContacted);
         cmsMem_free(acsState.acsURL);
         acsState.acsURL = cmsMem_strdup(value);
      }
   }
   return ret;

}  /* end of setMSrvrURL() */

CmsRet getMSrvrURL(char **value)
{
   MdmPathDescriptor    path;
   PhlGetParamValue_t   *pParamValue = NULL;
   CmsRet               ret;

   cmsLog_debug("=====>ENTER");
   memset(&path, 0, sizeof(path));

   if (acsState.dataModel == DATA_MODEL_TR181)
   {
      path.oid = stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER);
   }
   else
   {
      path.oid = MDMOID_MANAGEMENT_SERVER;
   }
   snprintf(path.paramName, sizeof(path.paramName), "%s", URL);
   ret = cmsPhl_getParamValue(&path, &pParamValue);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsPhl_getParamValue error: %d", ret);
   }
   else
   {
      if (cmsPhl_isParamValueChanged(&path) == TRUE)
      {
         /* This is a new ACS URL, mark this one as "never contacted". */
         setInformState(eACSNeverContacted);
      }
      cmsMem_free(acsState.acsURL);
      acsState.acsURL = cmsMem_strdup(pParamValue->pValue);
      cmsPhl_freeGetParamValueBuf(pParamValue, 1);
   }
   *value = acsState.acsURL?cmsMem_strdup(acsState.acsURL):cmsMem_strdup("");
   cmsLog_debug("acsURL=%s", *value);
   return ret;

}  /* End of getMSrvrURL() */


CmsRet getMSrvrConnReqURL(char **value)
{
   MdmPathDescriptor    path;
   PhlGetParamValue_t   *pParamValue = NULL;
   CmsRet               ret;

   cmsLog_debug("=====>ENTER");
   memset(&path, 0, sizeof(path));
   if (acsState.dataModel == DATA_MODEL_TR181)
   {
      path.oid = stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER);
   }
   else
   {
      path.oid = MDMOID_MANAGEMENT_SERVER;
   }
   snprintf(path.paramName, sizeof(path.paramName), "%s", ConnectionRequestURL);
   ret = cmsPhl_getParamValue(&path, &pParamValue);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsPhl_getParamValue error: %d", ret);
   }
   else
   {
      cmsMem_free(acsState.connReqURL);
      acsState.connReqURL = cmsMem_strdup(pParamValue->pValue);
      cmsPhl_freeGetParamValueBuf(pParamValue, 1);
   }
   *value = acsState.connReqURL?cmsMem_strdup(acsState.connReqURL):cmsMem_strdup("");
   cmsLog_debug("connReqURL=%s", *value);

   return ret;
}  /* End of getMSrvrURL() */

CmsRet getMSrvrUsername(char **value)
{
   MdmPathDescriptor    path;
   PhlGetParamValue_t   *pParamValue = NULL;
   CmsRet               ret;

   cmsLog_debug("=====>ENTER");
   memset(&path, 0, sizeof(path));
   if (acsState.dataModel == DATA_MODEL_TR181)
   {
      path.oid = stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER);
   }
   else
   {
      path.oid = MDMOID_MANAGEMENT_SERVER;
   }
   snprintf(path.paramName, sizeof(path.paramName), "%s", Username);
   ret = cmsPhl_getParamValue(&path, &pParamValue);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsPhl_getParamValue error: %d", ret);
   }
   else
   {
      cmsMem_free(acsState.acsUser);
      acsState.acsUser = cmsMem_strdup(pParamValue->pValue);
      cmsPhl_freeGetParamValueBuf(pParamValue, 1);
   }
   *value = acsState.acsUser?cmsMem_strdup(acsState.acsUser):cmsMem_strdup("");
   return ret;

}  /* End of getMSrvrUsername() */

CmsRet getMSrvrPassword(char **value)
{
   MdmPathDescriptor    path;
   PhlGetParamValue_t   *pParamValue = NULL;
   CmsRet               ret;

   cmsLog_debug("=====>ENTER");
   memset(&path, 0, sizeof(path));
   if (acsState.dataModel == DATA_MODEL_TR181)
   {
      path.oid = stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER);
   }
   else
   {
      path.oid = MDMOID_MANAGEMENT_SERVER;
   }
   snprintf(path.paramName, sizeof(path.paramName), "%s", Password);
   ret = cmsPhl_getParamValue(&path, &pParamValue);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsPhl_getParamValue error: %d", ret);
   }
   else
   {
      cmsMem_free(acsState.acsPwd);
      acsState.acsPwd = cmsMem_strdup(pParamValue->pValue);
      cmsPhl_freeGetParamValueBuf(pParamValue, 1);
   }
   *value = acsState.acsPwd?cmsMem_strdup(acsState.acsPwd):cmsMem_strdup("");
   return ret;

}  /* End of getMSrvrPassword() */

CmsRet setMSrvrInformEnable(UBOOL8 enable)
{
   char                 valueBuf[BUFLEN_32];
   PhlSetParamValue_t   paramValue;
   CmsRet               ret;

   cmsLog_debug("=====>ENTER, enable=%d", enable);

   memset(&paramValue, 0, sizeof(paramValue));
   if (acsState.dataModel == DATA_MODEL_TR181)
   {
      paramValue.pathDesc.oid = stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER);
   }
   else
   {
      paramValue.pathDesc.oid = MDMOID_MANAGEMENT_SERVER;
   }
   snprintf(paramValue.pathDesc.paramName, sizeof(paramValue.pathDesc.paramName), "%s", PeriodicInformEnable);
   snprintf(valueBuf, sizeof(valueBuf), "%d", enable);
   paramValue.pValue = (char *) valueBuf;
   paramValue.status = CMSRET_SUCCESS;
      
   ret = cmsPhl_setParameterValues(&paramValue, 1);
   if (ret != CMSRET_SUCCESS || paramValue.status != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsPhl_setParamValue error: %d, %d",
                   ret, paramValue.status);
   }
   else
   {
      acsState.informEnable = enable;
   }
   return ret;

}  /* End of setMSrvrInformEnable() */

CmsRet getMSrvrInformEnable(char **value)
{
   MdmPathDescriptor    path;
   PhlGetParamValue_t   *pParamValue = NULL;
   CmsRet               ret;

   cmsLog_debug("=====>ENTER");
   memset(&path, 0, sizeof(path));
   if (acsState.dataModel == DATA_MODEL_TR181)
   {
      path.oid = stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER);
   }
   else
   {
      path.oid = MDMOID_MANAGEMENT_SERVER;
   }
   snprintf(path.paramName, sizeof(path.paramName), "%s", PeriodicInformEnable);
   ret = cmsPhl_getParamValue(&path, &pParamValue);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsPhl_getParamValue error: %d", ret);
   }
   else
   {
      if (pParamValue->pValue[0] != 0)
      {
         acsState.informEnable = (!strcmp(pParamValue->pValue, "0"))? 0 : 1;
      }
      cmsPhl_freeGetParamValueBuf(pParamValue, 1);
   }
   *value = cmsMem_strdup(acsState.informEnable? "1": "0");
   return ret;

}  /* End of getMSrvrInformEnable() */

CmsRet setMSrvrInformInterval(UINT32 interval)
{
   char                 valueBuf[BUFLEN_32];
   PhlSetParamValue_t   paramValue;
   CmsRet               ret;

   cmsLog_debug("=====>ENTER, interval=%u", interval);

   memset(&paramValue, 0, sizeof(paramValue));

   if (acsState.dataModel == DATA_MODEL_TR181)
   {
      paramValue.pathDesc.oid = stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER);
   }
   else
   {
      paramValue.pathDesc.oid = MDMOID_MANAGEMENT_SERVER;
   }

   snprintf(paramValue.pathDesc.paramName, sizeof(paramValue.pathDesc.paramName), "%s", PeriodicInformInterval);
   snprintf(valueBuf, sizeof(valueBuf), "%u", interval);
   paramValue.pValue = (char *) valueBuf;
   paramValue.status = CMSRET_SUCCESS;
      
   ret = cmsPhl_setParameterValues(&paramValue, 1);
   if (ret != CMSRET_SUCCESS || paramValue.status != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsPhl_setParamValue error: %d, %d",
                   ret, paramValue.status);
   }
   else
   {
      acsState.informInterval = interval;
   }
   return ret;

}  /* End of setMSrvrInformInterval() */

CmsRet getMSrvrInformInterval(char **value)
{   
   char                 buf[10];
   MdmPathDescriptor    path;
   PhlGetParamValue_t   *pParamValue = NULL;
   CmsRet               ret;

   cmsLog_debug("=====>ENTER");
   memset(&path, 0, sizeof(path));
   if (acsState.dataModel == DATA_MODEL_TR181)
   {
      path.oid = stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER);
   }
   else
   {
      path.oid = MDMOID_MANAGEMENT_SERVER;
   }
   snprintf(path.paramName, sizeof(path.paramName), "%s", PeriodicInformInterval);
   ret = cmsPhl_getParamValue(&path, &pParamValue);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsPhl_getParamValue error: %d", ret);
   }
   else
   {
      if (pParamValue->pValue[0] != 0)
      {
         acsState.informInterval = (UINT32)atoi(pParamValue->pValue);
      }
      cmsPhl_freeGetParamValueBuf(pParamValue, 1);
   }
   snprintf(buf, sizeof(buf), "%u", acsState.informInterval);
   *value = cmsMem_strdup(buf);
   return ret;

}  /* End of getMSrvrInformInterval() */


CmsRet setMSrvrBoundIfName(const char *boundIfName)
{
   PhlSetParamValue_t   paramValue;
   CmsRet               ret;

   cmsLog_debug("=====>ENTER, boundIfName=%s", boundIfName);

   memset(&paramValue, 0, sizeof(paramValue));

   if (acsState.dataModel == DATA_MODEL_TR181)
   {
      paramValue.pathDesc.oid = stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER);
   }
   else
   {
      paramValue.pathDesc.oid = MDMOID_MANAGEMENT_SERVER;
   }

   snprintf(paramValue.pathDesc.paramName, sizeof(paramValue.pathDesc.paramName), "X_BROADCOM_COM_BoundIfName");
   paramValue.pValue = (char *) boundIfName;
   paramValue.status = CMSRET_SUCCESS;
      
   ret = cmsPhl_setParameterValues(&paramValue, 1);
   if (ret != CMSRET_SUCCESS || paramValue.status != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsPhl_setParamValue error: %d, %d",
                   ret, paramValue.status);
   }
   else
   {
      CMSMEM_REPLACE_STRING(acsState.boundIfName, boundIfName);
   }
   return ret;

}  /* End of setMSrvrInformInterval() */


CmsRet getConnectionUsername(char **value)
{
   MdmPathDescriptor    path;
   PhlGetParamValue_t   *pParamValue = NULL;
   CmsRet               ret;

   cmsLog_debug("=====>ENTER");
   memset(&path, 0, sizeof(path));
   if (acsState.dataModel == DATA_MODEL_TR181)
   {
      path.oid = stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER);
   }
   else
   {
      path.oid = MDMOID_MANAGEMENT_SERVER;
   }
   snprintf(path.paramName, sizeof(path.paramName), "%s", ConnectionRequestUsername);
   ret = cmsPhl_getParamValue(&path, &pParamValue);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsPhl_getParamValue error: %d", ret);
   }
   else
   {
      cmsMem_free(acsState.connReqUser);
      acsState.connReqUser = cmsMem_strdup(pParamValue->pValue);
      cmsPhl_freeGetParamValueBuf(pParamValue, 1);
   }
   *value = acsState.connReqUser?cmsMem_strdup(acsState.connReqUser):cmsMem_strdup("");
   return ret;

}  /* End of getConnectionUsername() */

CmsRet getConnectionPassword(char **value)
{
   MdmPathDescriptor    path;
   PhlGetParamValue_t   *pParamValue = NULL;
   CmsRet               ret;

   cmsLog_debug("=====>ENTER");
   memset(&path, 0, sizeof(path));
   if (acsState.dataModel == DATA_MODEL_TR181)
   {
      path.oid = stdOid2EeOid(MDMOID_DEV2_MANAGEMENT_SERVER);
   }
   else
   {
      path.oid = MDMOID_MANAGEMENT_SERVER;
   }
   snprintf(path.paramName, sizeof(path.paramName), "%s", ConnectionRequestPassword);
   ret = cmsPhl_getParamValue(&path, &pParamValue);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsPhl_getParamValue error: %d", ret);
   }
   else
   {
      cmsMem_free(acsState.connReqPwd);
      acsState.connReqPwd = cmsMem_strdup(pParamValue->pValue);
      cmsPhl_freeGetParamValueBuf(pParamValue, 1);
   }
   *value = acsState.connReqPwd?cmsMem_strdup(acsState.connReqPwd):cmsMem_strdup("");
   return ret;

}  /* End of getConnectionPassword() */


/*qingpu : save URL to LastConnectedURL if necessary---move from rpcState.c*/
void saveLastConnectedURL_igd(void)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   ManagementServerObject *acsCfg = NULL;
   UBOOL8 lastconnectedURLchanged = FALSE;
   CmsRet ret;
   
   /*
    * Get managment server object.
    */
   INIT_INSTANCE_ID_STACK(&iidStack);
   if ((ret = cmsObj_get(MDMOID_MANAGEMENT_SERVER, &iidStack, 0, (void *) &acsCfg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("get of MANAGEMENT_SERVER failed, ret=%d", ret);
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
            cmsLog_error("cmsObj_set MDMOID_MANAGEMENT_SERVER failed ret=%d", ret);
         }
         else
            setsaveConfigFlag(TRUE);
      }
   }

   cmsObj_free((void **) &acsCfg);
}


/*************** END FUNCTIONS MUST ALREADY HAVE MDM LOCK ********************/


/** Functions related to snooping setParameterValues and filtering of active notifications ***/


struct rbtree_t setpvSnoopRBT;
UINT32 numSetpvSnoopEntries = 0;

typedef struct
{
   rbnode_t     rbnode;
   CmsTimestamp tms;
} SetpvSnoopEntry;

void bcmwrap_initSnoopRBT()
{
   rbtree_initFlags(&setpvSnoopRBT, RBT_FLAGS_STRCASECMP, NULL, NULL);
   return;
}

void bcmwrap_snoopSetParamValues(const char *fullpath,
                                 const char *type,
                                 const char *value)
{
   UINT32 neededLen;
   SetpvSnoopEntry *entry;
   char *key;

   if (fullpath == NULL || type == NULL)
   {
      cmsLog_error("null input args %p/%p", fullpath, type);
      return;
   }

   // allocate a RBT node
   entry = (SetpvSnoopEntry *) cmsMem_alloc(sizeof(SetpvSnoopEntry), ALLOC_ZEROIZE);
   if (entry == NULL)
   {
      cmsLog_error("Could not allocate rbnode!");
      return;
   }

   // create a string that matches format of cmsPhl_getChangedParam()
   neededLen = strlen(fullpath) + strlen(type) + cmsUtl_strlen(value) + 3;
   key = cmsMem_alloc(neededLen, ALLOC_ZEROIZE);
   if (key == NULL)
   {
      cmsLog_error("Could not allocate %d bytes for key", neededLen);
   }
   else
   {
      snprintf(key, neededLen, "%s,%s,%s",
              fullpath, type, ((value != NULL) ? value : ""));
      entry->rbnode.key = key;
      cmsLog_debug("insert: %s", key);
   }

   cmsTms_get(&(entry->tms));
   if (rbtree_insert(&setpvSnoopRBT, (rbnode_t *) entry) == NULL)
   {
      // key is already present.  update the timestamp of the existing entry
      // and free this new entry.
      SetpvSnoopEntry *entry2;
      entry2 = (SetpvSnoopEntry *) rbtree_search(&setpvSnoopRBT,
                                                 entry->rbnode.key);
      if (entry2)
      {
         cmsTms_get(&(entry2->tms));
         cmsMem_free(entry);
      }
   }
   else
   {
      numSetpvSnoopEntries++;
   }
   return;
}

UBOOL8 bcmwrap_lookupSnoopEntry(const char *fullpath_type_value)
{
   struct rbnode_t *node;
   char* ptr = (char*)fullpath_type_value;

   if (IS_EMPTY_STRING(ptr))
   {
      // null ptr or empty string: probably a programming error.
      return FALSE;
   }

   //skip leading INDSTR_TR69PASSWD 
   if (strncmp(ptr, INDSTR_TR69PASSWD, strlen(INDSTR_TR69PASSWD)) == 0) 
   {
      ptr = ptr + strlen(INDSTR_TR69PASSWD);
   }

   node = rbtree_search(&setpvSnoopRBT, ptr);
   return ((node != NULL) ? TRUE : FALSE);
}


UINT32 bcmwrap_filterChangedParams(char **array_of_changed_params, UINT32 numParams)
{
   UINT32 realNumParams = numParams;
   UINT32 i = 0;
   UINT32 j = 0;

   // First expire any old entries;
   bcmwrap_expireSnoopEntries();

   // First pass: filter out/free any params set by ACS/tr69c.
   for (i=0; i < numParams; i++)
   {
      if (bcmwrap_lookupSnoopEntry(array_of_changed_params[i]))
      {
         cmsLog_notice("matched snoop entry: %d:%s", i, array_of_changed_params[i]);
         // clear notification in the MDM.
         clearNotificationOnParam(array_of_changed_params[i]);
         // Free and null this slot.
         CMSMEM_FREE_BUF_AND_NULL_PTR(array_of_changed_params[i]);
         realNumParams--;
      }
   }

   // Second pass: compact entries so there are no "holes" in the array.
   for (i=1; i < numParams; i++)
   {
      if (array_of_changed_params[i] != NULL)
      {
         // try to move this non-null entry into the earliest null slot.
         for (j=0; j < i; j++)
         {
            if (array_of_changed_params[j] == NULL)
            {
               array_of_changed_params[j] = array_of_changed_params[i];
               array_of_changed_params[i] = NULL;
               cmsLog_debug("pull up %d -> %d", i, j);
               break;
            }
         }
      }
   }

   cmsLog_notice("numParams=%d realNumParams=%d", numParams, realNumParams);
   return realNumParams;
}


// Expire snoop entry after 30 seconds.  This works well for Active notification,
// but is too short for Passive notification (used with Periodic Inform).
// So if Periodic Inform is enabled, then the timeout has to be equal to
// periodic inform interval so that we can keep the snoop entry until the next
// periodic inform.)
#define MIN_SETPV_SNOOP_EXPIRE_MS (30*1000)

static UINT32 setpv_snoop_expire_ms = MIN_SETPV_SNOOP_EXPIRE_MS;

// delete at most 512 per attempt
#define MAX_EXPIRED_SNOOP_ENTRIES  512

static void expireSnoopEntry(rbnode_t *rbnode, void *data)
{
   SetpvSnoopEntry *entry = (SetpvSnoopEntry *) rbnode;
   CmsTimestamp now;
   UINT32 deltaMilliSecs;

   cmsTms_get(&now);
   deltaMilliSecs = cmsTms_deltaInMilliSeconds(&now, &(entry->tms));

   if (deltaMilliSecs > setpv_snoop_expire_ms)
   {
      void **keyArray = (void **) data;
      int i;

      cmsLog_debug("[age %d > %d] %s (delayed DELETE)",
                   deltaMilliSecs, setpv_snoop_expire_ms,
                   (char *) rbnode->key);

      // Do not delete a node during traversal.  Just remember which key
      // needs to be deleted.
      for (i=0; i < MAX_EXPIRED_SNOOP_ENTRIES; i++)
      {
         if (keyArray[i] == NULL)
         {
            keyArray[i] = (void *) rbnode->key;
            break;
         }
      }
   }
   else
   {
      cmsLog_debug("[age %d <= %d] %s (KEEP)",
                   deltaMilliSecs, setpv_snoop_expire_ms,
                   (char *) rbnode->key);
   }
   return;
}

void bcmwrap_expireSnoopEntries()
{
   rbnode_t *rbnode = NULL;
   void **keyArray = NULL;
   int i = 0;

   keyArray = (void **) cmsMem_alloc(MAX_EXPIRED_SNOOP_ENTRIES * sizeof(void *), ALLOC_ZEROIZE);
   if (keyArray == NULL)
   {
      cmsLog_error("alloc of keyArray (%d) failed", MAX_EXPIRED_SNOOP_ENTRIES);
      return;
   }

   if (acsState.informEnable)
   {
      setpv_snoop_expire_ms = acsState.informInterval * 1000;
   }

   // find expired nodes
   traverse_postorder(&setpvSnoopRBT, expireSnoopEntry, keyArray);

   // after traversal, delete the expired nodes.
   for (i=0; (i < MAX_EXPIRED_SNOOP_ENTRIES) && (keyArray[i] != NULL); i++)
   {
      rbnode = rbtree_delete(&setpvSnoopRBT, keyArray[i]);
      cmsMem_free((void *) rbnode->key);
      cmsMem_free(rbnode);
      numSetpvSnoopEntries--;
   }

   cmsMem_free(keyArray);
   cmsLog_debug("numEntries remaining=%d", numSetpvSnoopEntries);
}

/*************** end of snooping and filtering ********************/


// WARNING: this is a specialized func used by bcmwrap_filterChangedParams()
// and resetNotification().  This function will modify the input string
// fullpath_type_value_str, but the callers are ok with this.
// The purpose of this function is to find the fullpath in the input string,
// and clear the notification on that param only.
void clearNotificationOnParam(char *fullpath_type_value_str)
{
   UINT32 j=0;
   char* fullpath = NULL;
   BcmGenericParamAttr paramAttr;
   CmsRet ret=CMSRET_INTERNAL_ERROR;

   if (fullpath_type_value_str == NULL)
      return;

   fullpath = fullpath_type_value_str;
   if (strncmp(fullpath, INDSTR_TR69PASSWD, strlen(INDSTR_TR69PASSWD)) == 0)
      fullpath = fullpath_type_value_str + strlen(INDSTR_TR69PASSWD);

   // Find the first comma and replace with null, so fullpath_type_value_str
   // will seem like it only has the fullpath
   while ((fullpath[j] != ',') && (fullpath[j] != '\0'))
   {
      j++;
   }
   fullpath[j] = '\0';
   cmsLog_notice("clearing notif on %s", fullpath);

   memset(&paramAttr, 0, sizeof(paramAttr));
   paramAttr.fullpath = fullpath;  // actually is just fullpath
   paramAttr.setNotif = 1;
   paramAttr.notif = GENATTR_CLEAR_NOTIFICATION;
   ret = bcmGeneric_setParameterAttributesFlags(&paramAttr, 1, 0);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not clear notification on %s, ret=%d",
                   fullpath, ret);
   }

   return;
}


CmsRet tr69SaveTransferList(void)
{
   UINT16 saveSz = 0, saveEntryCount = 0, i = 0, j = 0;
   DownloadReqInfo *pSaveList, *pSaved;
   DownloadReq *q;
   CmsRet ret = CMSRET_SUCCESS;
   char *key_transfer = NULL;

   struct sysinfo sysInfo;
   memset((void *) &sysInfo, 0, sizeof(sysInfo));
   sysinfo(&sysInfo);

   for (i = 0; i < TRANSFER_QUEUE_SIZE; i++)
   {
      q = &transferList.queue[i].request;
      if (q->state == eTransferNotYetStarted)
      {
         saveEntryCount++;
      }
   } /* for */ 

   cmsLog_debug("saveEntryCount=%d", saveEntryCount);
   if (saveEntryCount > 0)
   {
      saveSz = sizeof(DownloadReqInfo) * saveEntryCount;

      pSaveList = (DownloadReqInfo *)cmsMem_alloc(saveSz, ALLOC_ZEROIZE);
      if (pSaveList == NULL)
      {
         return CMSRET_RESOURCE_EXCEEDED;
      }

      for (i = 0, j = 0; i < TRANSFER_QUEUE_SIZE && j < saveEntryCount; i++)
      {
         q = &transferList.queue[i].request;
         pSaved = &pSaveList[j];
         if (q->state == eTransferNotYetStarted) 
         {
            pSaved->efileType = q->efileType;
            if (q->commandKey)
               cmsUtl_strlcpy(pSaved->commandKey,q->commandKey,sizeof(pSaved->commandKey));
            if (q->url)
               cmsUtl_strlcpy(pSaved->url,q->url,sizeof(pSaved->url));
            if (q->user)
               cmsUtl_strlcpy(pSaved->user,q->user,sizeof(pSaved->user));
            if (q->pwd)
               cmsUtl_strlcpy(pSaved->pwd,q->pwd,sizeof(pSaved->pwd));
            pSaved->fileSize=q->fileSize;
            if (q->fileName)
               cmsUtl_strlcpy(pSaved->fileName,q->fileName,sizeof(pSaved->fileName));

            // calculate how many seconds passed since received request then save
            if ((q->delaySec - (sysInfo.uptime - q->baseTime)) > 0)
               pSaved->delaySec = q->delaySec - (sysInfo.uptime - q->baseTime);
            else
               pSaved->delaySec = 1;

            pSaved->state = q->state;
            pSaved->rpcMethod = transferList.queue[i].rpcMethod;

            cmsLog_debug("tr69SaveTransferList(j %d): saving efileType %d,commandKey %s, url %s, user %s, pwd %s, filesize %d, filename %s, delaySec %d, state %d, rpcMethod %d\n",
                      j,pSaved->efileType,pSaved->commandKey,pSaved->url,pSaved->user,
                      pSaved->pwd,pSaved->fileSize,pSaved->fileName,pSaved->delaySec,pSaved->state,pSaved->rpcMethod);
            j++;
         } /* notyetStarted */        
      } /* for */

      key_transfer = tr69c_getScratchPadKey(SPKT_TRANSFER);
      if (NULL == key_transfer)
      {
         cmsLog_error("invalid SP key");
      }
      else if ((ret = cmsPsp_set(key_transfer, pSaveList, saveSz)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Unable to save transferList in scratch PAD");
      }
      cmsMem_free(pSaveList);
   } /* saveEntryCount */

   return ret;
}

CmsRet tr69RetrieveTransferListFromStore(DownloadReqInfo *list, UINT16 *size)
{
   /* The coverity set default stack size to 1KB, it is configurable.
    * To avoid error when user doesn't specific it, just ingore the error here.*/
   /* coverity[stack_use_local_overflow] */
   char buf[sizeof(DownloadReqInfo) * TRANSFER_QUEUE_SIZE] = {0};
   UINT32 bufSz = (UINT32) sizeof(buf);
   CmsRet ret=CMSRET_INVALID_ARGUMENTS;
   SINT32 count;
   char *key_transfer = NULL;

   key_transfer = tr69c_getScratchPadKey(SPKT_TRANSFER);
   if (NULL == key_transfer)
   {
      cmsLog_error("invalid SP key");
      *size = 0;
      return ret;
   }

   count = cmsPsp_get(key_transfer, buf, bufSz);
   if (count < 0)
   {
      cmsLog_error("error during scratchpad read of %s (buffer too small?), count=%d", key_transfer, count);
      *size = 0;
   }
   else if (count == 0)
   {
      /* could not find SPKT_TRANSFER in scratch pad or other error */
      cmsLog_debug("could not find %s in scratch pad", key_transfer);
      *size = 0;
   }
   else if (count > (SINT32) bufSz)
   {
       // This should be impossible, but makes Coverity happy
       cmsLog_debug("error during scratchpad read of %s, count=%d bufSz=%u", key_transfer, count, bufSz);
       *size = 0;
   }
   else
   {
      int rc;
      cmsLog_debug("read %d bytes from scratch pad for %s", count, key_transfer);
      // bufSz is the actual size of passed argument list.
      if ((rc = memcpy_s((void*)list, bufSz, buf, count)) == 0)
      {
         *size = (UINT16) count;
         ret = CMSRET_SUCCESS;
      }
      else
      {
         *size = 0;
	 cmsLog_error("memory copy failed, ret=%d", rc);
	 ret = CMSRET_INTERNAL_ERROR;
      }
   }
   
   return ret;
}


// in rut2_configfile.c.  Most of the implementation has moved there, please
// read comments at the top of that file.
extern void rutConfigFile_saveInfoToScratchPad(const char *name,
                                       const char *version, const char *desc);

// This is called from downloadComplete if a config file is detected.
CmsRet tr69SaveConfigFileInfo(DownloadReq *r)
{
   DownloadVendorConfigInfo vendorConfig;
   CmsRet ret = CMSRET_SUCCESS;
   char *namePtr = NULL;
   char *versionPtr = NULL;

   memset(&vendorConfig,0, sizeof(vendorConfig));

   if (!IS_EMPTY_STRING(r->fileName))
   {
      cmsUtl_strlcpy(vendorConfig.name, r->fileName, sizeof(vendorConfig.name));
   }
   else
   {
      /* retrieve file name from URL such as: http://220.128.128.236/ACS/Save/pd128_fw/dev4.0sbcConf.xml */
      namePtr = strrchr(r->url,'/');
      cmsUtl_strlcpy(vendorConfig.name, (namePtr+1), sizeof(vendorConfig.name));
   }

   /* try to guess the version by assuming a version string, but oem can define the string per requirement */
   versionPtr = strstr(r->url,"version");
   if (versionPtr)
   {
      cmsUtl_strlcpy(vendorConfig.version, (versionPtr+1), sizeof(vendorConfig.version));
   }
   else
   {
      cmsUtl_strlcpy(vendorConfig.version, "Unknown", sizeof(vendorConfig.version));
   }

   // vendorConfig.name is 64 bytes long.
   // vendorConfig.description is 256 bytes long.
   // It only makes sense to copy at most 63 bytes from name to description.
   // Using sizeof(vendorConfig.description)-1 causes compiler warning because
   // vendorConfig.name+255 overlaps with vendorconfig.description.
   cmsUtl_strlcpy(vendorConfig.description, vendorConfig.name,
           sizeof(vendorConfig.name));

   /* coverity[string_null] vendorConfig.description is guaranteed to be null terminated, see comments above */
   printf("tr69c: saving vendorConfig info into scratchpad %s/%s/%s\n",
          vendorConfig.name,
          vendorConfig.version,
          vendorConfig.description);

   rutConfigFile_saveInfoToScratchPad(vendorConfig.name,
                                      vendorConfig.version,
                                      vendorConfig.description);

   return ret;
} /* tr69SaveConfigFileInfo */


int getDuStateChangePolicyLocked(QdmTr69cDuStateChgPolicy *policy)
{
#if defined(DMP_DUSTATECHNGCOMPLPOLICY_1) || defined(DMP_DEVICE2_DUSTATECHNGCOMPLPOLICY_1)
   /* call qdm to get the policy */
   return qdmTr69c_getDuStateChangePolicyLocked(policy);
#else
   if (policy != NULL)
   {
      memset(policy, 0, sizeof(QdmTr69cDuStateChgPolicy));
   }
   return 0;
#endif
}

int getAutonXferCompletePolicyLocked(QdmTr69cXferCompletePolicy *policy)
{
#if defined(DMP_AUTONXFERCOMPLPOLICY_1) || defined(DMP_DEVICE2_AUTONXFERCOMPLPOLICY_1)
   /* call qdm to get the policy */
   return qdmTr69c_getAutonXferCompletePolicyLocked(policy);
#else
   if (policy != NULL)
   {
      memset(policy, 0, sizeof(QdmTr69cXferCompletePolicy));
   }
   return 0;
#endif
}

// In order to preserve existing code, convert fullpath to pathDesc.
// If this is an unknown remote fullpath, then this next section does
// not apply anyways.
void bcmwrap_checkDiagRequests(BcmGenericParamInfo *paramInfo)
{
   MdmPathDescriptor pathDesc = EMPTY_PATH_DESCRIPTOR;
   if (CMSRET_SUCCESS == cmsMdm_fullPathToPathDescriptor(paramInfo->fullpath, &pathDesc))
   {
      if (pathDesc.oid == MDMOID_WAN_ATM5_LOOPBACK_DIAG ||
          pathDesc.oid == MDMOID_WAN_ATM_F5_END_TO_END_LOOPBACK_DIAG ||
          pathDesc.oid == MDMOID_WAN_ATM_F4_LOOPBACK_DIAG ||
          pathDesc.oid == MDMOID_WAN_ATM_F4_END_TO_END_LOOPBACK_DIAG ||
          pathDesc.oid == MDMOID_DEV2_ATM_DIAGNOSTICS_F5_LOOPBACK ||
          pathDesc.oid == MDMOID_DEV2_ATM_DIAGNOSTICS_F5_END_TO_END_LOOPBACK ||
          pathDesc.oid == MDMOID_DEV2_ATM_DIAGNOSTICS_F4_LOOPBACK ||
          pathDesc.oid == MDMOID_DEV2_ATM_DIAGNOSTICS_F4_END_TO_END_LOOPBACK)
      {
         if (!strcmp(pathDesc.paramName, "DiagnosticsState") &&
             !strcmp(paramInfo->value, MDMVS_REQUESTED))
         {
            g_atmDiagRequests++;  // A counter is needed bc there could be 1 diag per VCC.
         }
      }
      else if (pathDesc.oid == MDMOID_IP_PING_DIAG ||
               pathDesc.oid == MDMOID_DEV2_IP_PING_DIAG)
      {
         if (!strcmp(pathDesc.paramName, "DiagnosticsState") &&
             !strcmp(paramInfo->value, MDMVS_REQUESTED))
         {
            g_pingDiagRequested = TRUE;
         }
      }
      else if (pathDesc.oid == MDMOID_DEV2_IP_DIAG_TRACE_ROUTE)
      {
         if (!strcmp(pathDesc.paramName, "DiagnosticsState") &&
             !strcmp(paramInfo->value, MDMVS_REQUESTED))
         {
            g_tracertDiagRequested = TRUE;
         }
      }
      else if (pathDesc.oid == MDMOID_DL_DIAG ||
               pathDesc.oid == MDMOID_DEV2_IP_DIAG_DOWNLOAD)
      {
         if (!strcmp(pathDesc.paramName, "DiagnosticsState") &&
             !strcmp(paramInfo->value, MDMVS_REQUESTED))
         {
            g_downloadDiagRequested = TRUE;
         }
      }
      else if (pathDesc.oid == MDMOID_UL_DIAG ||
               pathDesc.oid == MDMOID_DEV2_IP_DIAG_UPLOAD)
      {
         if (!strcmp(pathDesc.paramName, "DiagnosticsState") &&
             !strcmp(paramInfo->value, MDMVS_REQUESTED))
         {
            g_uploadDiagRequested = TRUE;
         }
      }
      else if (pathDesc.oid == MDMOID_IP_CAP)
      {
         if (!strcmp(pathDesc.paramName, "DiagnosticsState") &&
             !strcmp(paramInfo->value, MDMVS_REQUESTED))
         {
            g_obudpstDiagRequested = TRUE;
         }
      }
      else if (pathDesc.oid == MDMOID_DEV2_IP_DIAG_SERVER_SELECTION)
      {
         if (!strcmp(pathDesc.paramName, "DiagnosticsState") &&
             !strcmp(paramInfo->value, MDMVS_REQUESTED))
         {
            g_serverselectionDiagRequested= TRUE;
         }
      }
      else if (pathDesc.oid == MDMOID_DEV2_CABLE_DIAG)
      {
         if (!strcmp(pathDesc.paramName, "DiagnosticsState") &&
             !strcmp(paramInfo->value, MDMVS_REQUESTED))
         {
            g_ethcableDiagRequested = TRUE;
         }
      }
   }
}
