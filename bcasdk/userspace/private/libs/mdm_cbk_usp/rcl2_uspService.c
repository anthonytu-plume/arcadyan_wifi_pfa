/***********************************************************************
 *
 *
<:copyright-BRCM:2025:proprietary:standard

   Copyright (c) 2025 Broadcom
   All Rights Reserved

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

#ifdef DMP_DEVICE2_UDSAGENT_1

#include "cms.h"
#include "bcm_ulog.h"
#include "cms_mem.h"
#include "cms_util.h"
#include "cms_core.h"
#include "rut_util.h"
#include "mdm.h"
#include "cms_msg_usp.h"
#include "qdm_modsw_ee.h"

static CmsRet sendUdsChanged(const char *fullpath, const char *mode,
                             const char *path, UBOOL8 isDelete)
{
   CmsRet ret = CMSRET_SUCCESS;
   CmsMsgHeader *reqMsg = NULL;
   unsigned char *body = NULL;
   UnixDomainSocketChangedMsgBody *msgPayload = NULL;

   reqMsg=cmsMem_alloc(sizeof(CmsMsgHeader) +
                       sizeof(UnixDomainSocketChangedMsgBody), ALLOC_ZEROIZE);
   if (reqMsg == NULL)
   {
      cmsLog_error("alloc memory error!");
      return CMSRET_INTERNAL_ERROR;
   }

   /* initialize header fields */
   reqMsg->type = (CmsMsgType) CMS_MSG_UNIXDOMAINSOCKET_CHANGE;
   reqMsg->src = mdmLibCtx.eid;
   reqMsg->dst = EID_OBUSPA;
   reqMsg->flags_event = 1;
   reqMsg->dataLength = sizeof(UnixDomainSocketChangedMsgBody);

   /* copy file into the payload and send message */
   body = (unsigned char *)(reqMsg + 1);
   msgPayload = (UnixDomainSocketChangedMsgBody*)body;

   msgPayload->isDelete = isDelete;
   cmsUtl_strncpy(msgPayload->fullPath, fullpath, sizeof(msgPayload->fullPath));
   cmsUtl_strncpy(msgPayload->mode, mode, sizeof(msgPayload->mode));
   cmsUtl_strncpy(msgPayload->path, path, sizeof(msgPayload->path));

   ret = cmsMsg_send(mdmLibCtx.msgHandle, reqMsg);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to send message to obuspa (ret=%d)", ret);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);

   return ret;
}

CmsRet rcl_dev2UnixDomainSocketsObject(_Dev2UnixDomainSocketsObject *newObj,
                                const _Dev2UnixDomainSocketsObject *currObj,
                                const InstanceIdStack *iidStack,
                                char **errorParam __attribute__((unused)),
                                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}


CmsRet rcl_dev2UnixDomainSocketsUDSObject(_Dev2UnixDomainSocketsUDSObject *newObj,
                                const _Dev2UnixDomainSocketsUDSObject *currObj,
                                const InstanceIdStack *iidStack,
                                char **errorParam __attribute__((unused)),
                                CmsRet *errorCode __attribute__((unused)))
{
   MdmPathDescriptor pathDesc;
   char *fullpath = NULL;
   CmsRet ret = CMSRET_SUCCESS;

   if (ADD_NEW(newObj, currObj))
   {
      rutUtil_modifyNumUdsEntry_dev2(iidStack, 1);
      return ret;
   }

   memset(&pathDesc, 0, sizeof(MdmPathDescriptor));
   pathDesc.oid = MDMOID_UD_S;
   pathDesc.iidStack = *iidStack;

   cmsMdm_pathDescriptorToFullPathNoEndDot(&pathDesc, &fullpath);
   
   if (newObj && currObj)
   {
      if (cmsUtl_strcmp(newObj->mode, currObj->mode) ||
          cmsUtl_strcmp(newObj->path, currObj->path))
      {
         ret = sendUdsChanged(fullpath, currObj->mode, currObj->path, FALSE);
      }
   }
   else if (DELETE_EXISTING(newObj, currObj))
   {
      rutUtil_modifyNumUdsEntry_dev2(iidStack, -1);

      ret = sendUdsChanged(fullpath, currObj->mode, currObj->path, TRUE);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   return ret;
}

/* Informs obuspa core of a change to a Device.UnixDomainSockets.Authentication.{i}
 * entry
 */
static CmsRet sendUdsAuthChanged(const char *endpointID, const char *password,
                                  UBOOL8 enable, UBOOL8 isDelete)
{
   CmsRet ret = CMSRET_SUCCESS;
   CmsMsgHeader *reqMsg = NULL;
   unsigned char *body = NULL;
   UnixDomainSocketAuthChangedMsgBody *msgPayload = NULL;

   reqMsg=cmsMem_alloc(sizeof(CmsMsgHeader) +
                       sizeof(UnixDomainSocketAuthChangedMsgBody), ALLOC_ZEROIZE);
   if (reqMsg == NULL)
   {
      cmsLog_error("alloc memory error!");
      return CMSRET_INTERNAL_ERROR;
   }

   /* initialize header fields */
   reqMsg->type = (CmsMsgType) CMS_MSG_UNIXDOMAINSOCKET_AUTH_CHANGE;
   reqMsg->src = mdmLibCtx.eid;
   reqMsg->dst = EID_OBUSPA;
   reqMsg->flags_event = 1;
   reqMsg->dataLength = sizeof(UnixDomainSocketAuthChangedMsgBody);

   /* copy fields into the payload and send message */
   body = (unsigned char *)(reqMsg + 1);
   msgPayload = (UnixDomainSocketAuthChangedMsgBody*)body;

   msgPayload->isDelete = isDelete;
   msgPayload->enable = enable;
   cmsUtl_strncpy(msgPayload->endpointID, endpointID, sizeof(msgPayload->endpointID));
   cmsUtl_strncpy(msgPayload->password, password, sizeof(msgPayload->password));

   ret = cmsMsg_send(mdmLibCtx.msgHandle, reqMsg);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to send message to obuspa (ret=%d)", ret);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);

   return ret;
}

CmsRet rcl_dev2UnixDomainSocketsAuthObject(_Dev2UnixDomainSocketsAuthObject *newObj,
                                const _Dev2UnixDomainSocketsAuthObject *currObj,
                                const InstanceIdStack *iidStack,
                                char **errorParam __attribute__((unused)),
                                CmsRet *errorCode __attribute__((unused)))
{
   CmsRet ret = CMSRET_SUCCESS;

   if (ADD_NEW(newObj, currObj))
   {
      rutUtil_modifyNumAuthEntry_dev2(iidStack, 1);
      ret = sendUdsAuthChanged(newObj->endpointID, newObj->password, newObj->enable, FALSE);
   }
   else if (DELETE_EXISTING(newObj, currObj))
   {
      rutUtil_modifyNumAuthEntry_dev2(iidStack, -1);
      ret = sendUdsAuthChanged(currObj->endpointID, currObj->password, currObj->enable, TRUE);
   }
   else if (newObj && currObj)
   {
      if (cmsUtl_strcmp(newObj->endpointID, currObj->endpointID) ||
          cmsUtl_strcmp(newObj->password, currObj->password) ||
          (newObj->enable != currObj->enable))
      {
         /* Remove under the OLD endpointID first (in case it changed), then the
          * generic Add/Enable path in DEVICE_UDS_AuthConfigChange() re-adds under
          * the current values if the entry is enabled. */
         ret = sendUdsAuthChanged(currObj->endpointID, currObj->password, FALSE, TRUE);
         if (ret == CMSRET_SUCCESS)
         {
            ret = sendUdsAuthChanged(newObj->endpointID, newObj->password, newObj->enable, FALSE);
         }
      }
   }
   return ret;
}


CmsRet rcl_dev2UspServicesObject(_Dev2UspServicesObject *newObj,
                                const _Dev2UspServicesObject *currObj,
                                const InstanceIdStack *iidStack,
                                char **errorParam __attribute__((unused)),
                                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}


/* Informs obuspa core of a change to a Device.USPServices.Trust.{i} entry
 */
static CmsRet sendUspServicesTrustChanged(UINT32 instance, UBOOL8 isDelete)
{
   CmsRet ret = CMSRET_SUCCESS;
   CmsMsgHeader *reqMsg = NULL;
   unsigned char *body = NULL;
   UspServicesTrustChangedMsgBody *msgPayload = NULL;

   reqMsg=cmsMem_alloc(sizeof(CmsMsgHeader) +
                       sizeof(UspServicesTrustChangedMsgBody), ALLOC_ZEROIZE);
   if (reqMsg == NULL)
   {
      cmsLog_error("alloc memory error!");
      return CMSRET_INTERNAL_ERROR;
   }

   /* initialize header fields */
   reqMsg->type = (CmsMsgType) CMS_MSG_USPSERVICES_TRUST_CHANGE;
   reqMsg->src = mdmLibCtx.eid;
   reqMsg->dst = EID_OBUSPA;
   reqMsg->flags_event = 1;
   reqMsg->dataLength = sizeof(UspServicesTrustChangedMsgBody);

   /* copy fields into the payload and send message */
   body = (unsigned char *)(reqMsg + 1);
   msgPayload = (UspServicesTrustChangedMsgBody*)body;

   msgPayload->isDelete = isDelete;
   msgPayload->instance = instance;

   ret = cmsMsg_send(mdmLibCtx.msgHandle, reqMsg);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to send message to obuspa (ret=%d)", ret);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);

   return ret;
}

CmsRet rcl_devUspServicesTrustObject(_DevUspServicesTrustObject *newObj,
                                const _DevUspServicesTrustObject *currObj,
                                const InstanceIdStack *iidStack,
                                char **errorParam __attribute__((unused)),
                                CmsRet *errorCode __attribute__((unused)))
{
   CmsRet ret = CMSRET_SUCCESS;

   if (ADD_NEW(newObj, currObj))
   {
      rutUtil_modifyNumUSPServiceTrustEntry_dev2(iidStack, 1);
      ret = sendUspServicesTrustChanged(iidStack->instance[iidStack->currentDepth - 1], FALSE);
   }
   else if (DELETE_EXISTING(newObj, currObj))
   {
      rutUtil_modifyNumUSPServiceTrustEntry_dev2(iidStack, -1);
      ret = sendUspServicesTrustChanged(iidStack->instance[iidStack->currentDepth - 1], TRUE);
   }
   else if (newObj && currObj)
   {
      if (cmsUtl_strcmp(newObj->endpointID, currObj->endpointID) ||
          cmsUtl_strcmp(newObj->targetPaths, currObj->targetPaths))
      {
         ret = sendUspServicesTrustChanged(iidStack->instance[iidStack->currentDepth - 1], FALSE);
      }
   }
   return ret;
}


CmsRet rcl_devUspServicesUspServiceObject(_DevUspServicesUspServiceObject *newObj,
                                const _DevUspServicesUspServiceObject *currObj,
                                const InstanceIdStack *iidStack,
                                char **errorParam __attribute__((unused)),
                                CmsRet *errorCode __attribute__((unused)))
{
   if (ADD_NEW(newObj, currObj))
   {
      rutUtil_modifyNumUSPServiceEntry_dev2(iidStack, 1);
   }
   else if (DELETE_EXISTING(newObj, currObj))
   {
      rutUtil_modifyNumUSPServiceEntry_dev2(iidStack, -1);
   }
   /* modifying existing */   
#if defined(SUPPORT_OPENPLAT)
   /* 2 parameters in this object are only applicable in Openplat */
   if (newObj && currObj)
   {
       InstanceIdStack iidStack1 = EMPTY_INSTANCE_ID_STACK;
       char fullPath[MDM_SINGLE_FULLPATH_BUFLEN]={0};
       ManifestObject *euManifestObj = NULL;
       DUObject *duObj = NULL;
       EUObject *euObj = NULL;
       CmsRet ret = CMSRET_SUCCESS;

       while (cmsObj_getNext(MDMOID_MANIFEST,&iidStack1,(void **)&euManifestObj) == CMSRET_SUCCESS)
       {
           if (cmsUtl_strcmp(euManifestObj->endpointID,newObj->endpointID) == 0)
           {
               ret = cmsObj_getAncestor(MDMOID_EU,MDMOID_MANIFEST,&iidStack1,(void**)&euObj);

               if (ret != CMSRET_SUCCESS)
               {
                   /* this is not supposed to happen */
                   /* just return success and forget about the du/eu ref for the USP service */
                   goto error;
               }
               ret = qdmModsw_getExecUnitFullPathByEuidLocked(euObj->EUID,
                                                              fullPath,
                                                              sizeof(fullPath));
               cmsObj_free((void **)&euObj);

               if (ret != CMSRET_SUCCESS)
               {
                   /* this is not supposed to happen */
                   /* just return success and forget about the du/eu ref for the USP service */
                   goto error;
               }
               REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->executionUnitRef, fullPath, mdmLibCtx.allocFlags);

               /* now look for the DU with euFullPath */
               INIT_INSTANCE_ID_STACK(&iidStack1);
               memset(fullPath,0,sizeof(fullPath));
               while (cmsObj_getNext(MDMOID_DU,&iidStack1,(void **)&duObj) == CMSRET_SUCCESS)
               {
                   if (cmsUtl_isSubOptionPresent(duObj->executionUnitList,newObj->executionUnitRef))
                   {
                       ret = qdmModsw_getDeployUnitFullPathByDuidLocked(duObj->DUID,
                                                                        fullPath,
                                                                        sizeof(fullPath));
                       cmsObj_free((void **)&duObj);
                       if (ret != CMSRET_SUCCESS)
                       {
                           goto error;
                       }
                       REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->deploymentUnitRef, fullPath, mdmLibCtx.allocFlags);
                       break;
                   }
                   cmsObj_free((void **)&duObj);
               } /* while du list */
               break;
           } /* endpointID match */
           cmsObj_free((void **)&euManifestObj);
       } /* while eu manifest*/

   error:
       if (euManifestObj)
       {
           cmsObj_free((void **)&euManifestObj);
       }
   } /* modifying */

#endif
   
   return CMSRET_SUCCESS;
}


#endif /* DMP_DEVICE2_LOCALAGENT_1 */
