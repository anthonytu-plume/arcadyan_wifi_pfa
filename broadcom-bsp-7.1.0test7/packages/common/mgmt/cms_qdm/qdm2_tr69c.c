/***********************************************************************
 *
 *  Copyright (c) 2012  Broadcom Corporation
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
 
#ifdef DMP_DEVICE2_BASELINE_1 /* this file touches TR181 objects */
#ifdef SUPPORT_TR69C

#include "cms.h"
#include "cms_mdm.h"
#include "cms_obj.h"
#include "cms_phl.h"
#include "cms_qdm.h"
#include "cms_util.h"
#include "cms_core.h"

CmsRet qdmTr69c_getManagementServerCfgLocked_dev2(QdmTr69cMgmtServerCfg *cfg)
{
   Dev2ManagementServerObject *obj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   if (cfg == NULL)
   {
      return CMSRET_INVALID_ARGUMENTS;
   }

   ret = cmsObj_get(MDMOID_DEV2_MANAGEMENT_SERVER, &iidStack, 0, (void **) &obj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get management server object!");
   }
   else 
   {
      memset(cfg, 0, sizeof(QdmTr69cMgmtServerCfg));
      cmsUtl_strlcpy(cfg->url, obj->URL, sizeof(cfg->url));
      cmsUtl_strlcpy(cfg->connReqUser, obj->connectionRequestUsername, sizeof(cfg->connReqUser));
      cmsUtl_strlcpy(cfg->connReqPwd, obj->connectionRequestPassword, sizeof(cfg->connReqPwd));
      cmsUtl_strlcpy(cfg->user, obj->username, sizeof(cfg->user));
      cmsUtl_strlcpy(cfg->pwd, obj->password, sizeof(cfg->pwd));
      cmsObj_free((void **) &obj);
   }
   return ret;
}

CmsRet qdmTr69c_getBoundIfNameLocked_dev2(UINT32 instance, char *ifName, UINT32 ifNameLen)
{
   MdmObjectId mgmtOid = MDMOID_DEV2_MANAGEMENT_SERVER;
   Dev2ManagementServerObject *mgmtObj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret=CMSRET_SUCCESS;

   if (ifName == NULL || ifNameLen == 0)
   {
      return CMSRET_INVALID_ARGUMENTS;
   }

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   if (instance == MULTI_TR69C_INSTANCE_2)
   {
      mgmtOid = MDMOID_E2_DEV2_MANAGEMENT_SERVER;
   }
#else
   (void)(instance); // UNUSED
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

   ret = cmsObj_get(mgmtOid, &iidStack, 0, (void **) &mgmtObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get management server object(%d)!, ret=%d", ret, mgmtOid);
      return ret;
   }

   cmsUtl_strlcpy(ifName, mgmtObj->X_BROADCOM_COM_BoundIfName, ifNameLen);

   cmsObj_free((void **) &mgmtObj);

   return ret;
}

CmsRet qdmTr69c_getUrlLocked_dev2(char *url, UINT32 urlLen)
{
   Dev2ManagementServerObject *mgmtObj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret=CMSRET_SUCCESS;

   if (url == NULL || urlLen == 0)
   {
      return CMSRET_INVALID_ARGUMENTS;
   }

   ret = cmsObj_get(MDMOID_DEV2_MANAGEMENT_SERVER, &iidStack, 0, (void **) &mgmtObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get management server object!, ret=%d", ret);
      return ret;
   }

   cmsUtl_strlcpy(url, mgmtObj->URL, urlLen);

   cmsObj_free((void **) &mgmtObj);

   return ret;
}

#ifdef DMP_DEVICE2_AUTONXFERCOMPLPOLICY_1
CmsRet qdmTr69c_getAutonXferCompletePolicyLocked_dev2(QdmTr69cXferCompletePolicy *policy)
{
   Dev2AutonXferCompletePolicyObject *policyObj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;

   if (policy == NULL)
   {
      return CMSRET_INVALID_ARGUMENTS;
   }

   ret = cmsObj_get(MDMOID_DEV2_AUTON_XFER_COMPLETE_POLICY, &iidStack, 0, (void **) &policyObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get transfer complete policy object!, ret=%d", ret);
   }
   else
   {
      memset(policy, 0, sizeof(QdmTr69cXferCompletePolicy));
      policy->enable = policyObj->enable;
      cmsUtl_strlcpy(policy->transferTypeFilter, policyObj->transferTypeFilter, sizeof(policy->transferTypeFilter));
      cmsUtl_strlcpy(policy->resultTypeFilter, policyObj->resultTypeFilter, sizeof(policy->resultTypeFilter));
      cmsUtl_strlcpy(policy->fileTypeFilter, policyObj->fileTypeFilter, sizeof(policy->fileTypeFilter));

      cmsObj_free((void **) &policyObj);
   }

   return ret;
}
#endif /* DMP_DEVICE2_AUTONXFERCOMPLPOLICY_1 */

#ifdef DMP_DEVICE2_DUSTATECHNGCOMPLPOLICY_1
CmsRet qdmTr69c_getDuStateChangePolicyLocked_dev2(QdmTr69cDuStateChgPolicy *policy)
{
   Dev2DuStateChangeComplPolicyObject *policyObj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret=CMSRET_SUCCESS;

   if (policy == NULL)
   {
      return CMSRET_INVALID_ARGUMENTS;
   }

   ret = cmsObj_get(MDMOID_DEV2_DU_STATE_CHANGE_COMPL_POLICY, &iidStack, 0, (void **) &policyObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get transfer complete policy object!, ret=%d", ret);
      return ret;
   }

   memset(policy, 0, sizeof(QdmTr69cDuStateChgPolicy));
   policy->enable = policyObj->enable;
   cmsUtl_strlcpy(policy->opTypeFilter, policyObj->operationTypeFilter, sizeof(policy->opTypeFilter));
   cmsUtl_strlcpy(policy->resultTypeFilter, policyObj->resultTypeFilter, sizeof(policy->resultTypeFilter));
   cmsUtl_strlcpy(policy->faultCodeFilter, policyObj->faultCodeFilter, sizeof(policy->faultCodeFilter));

   cmsObj_free((void **) &policyObj);

   return ret;
}
#endif /* DMP_DEVICE2_DUSTATECHNGCOMPLPOLICY_1 */

#ifdef DMP_DEVICE2_XMPPCONNREQ_1
CmsRet qdmTr69c_getManagementServerXmppCfgLocked_dev2(QdmTr69cMgmtServerXmppCfg *cfg)
{
   Dev2ManagementServerObject *obj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   if (cfg == NULL)
   {
      return CMSRET_INVALID_ARGUMENTS;
   }

   ret = cmsObj_get(MDMOID_DEV2_MANAGEMENT_SERVER, &iidStack, 0, (void **) &obj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get management server object!");
   }
   else 
   {
      memset(cfg, 0, sizeof(QdmTr69cMgmtServerXmppCfg));
      cmsUtl_strlcpy(cfg->connectionPath, obj->connReqXMPPConnection, sizeof(cfg->connectionPath));
      cmsUtl_strlcpy(cfg->allowedJabberIds, obj->connReqAllowedJabberIDs, sizeof(cfg->allowedJabberIds));
      cmsUtl_strlcpy(cfg->connReqJabberId, obj->connReqJabberID, sizeof(cfg->connReqJabberId));
      cmsObj_free((void **) &obj);
   }
   return ret;   
}
#endif /* DMP_DEVICE2_XMPPCONNREQ_1 */

#endif /* SUPPORT_TR69C */
#endif /* DMP_DEVICE2_BASELINE_1 */

