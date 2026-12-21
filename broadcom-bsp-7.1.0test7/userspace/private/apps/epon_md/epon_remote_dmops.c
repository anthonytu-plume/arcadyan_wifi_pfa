/***********************************************************************
 *
 *
<:copyright-BRCM:2022:proprietary:epon

   Copyright (c) 2022 Broadcom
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

/*!\file epon_remote_dmops.c
 * \brief Callback functions called by the EPON HAL thread.
 *        Note that even though these functions are in the epon_md (outside of
 *        the HAL) they are called in the process context of the EPON HAL thread.
 *        These functions are customized for the BDK environment.  In other
 *        environments/agents (e.g. RDK json_hal_server_epon) this code will have to
 *        be customized for that environment.
 */

#include <stdio.h>
#include <stddef.h>
#include <sys/types.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "cms_msg.h"
#include "cms_msg_pubsub.h"
#include "cms_mem.h"
#include "cms_util.h"
#include "cms_obj.h"
#include "bcm_zbus_intf.h"
#include "bcm_comp_md.h"
#include "epon_md_private.h"
#include "bcm_generic_hal_utils.h"

// Use epon_md's messge handle
extern CompMdProcessMsgConfig msgConfig;

typedef struct{
   char *ifName;
   char *fullpath;
   void *next;
} BcmEponWanEntryFullpath;
BcmEponWanEntryFullpath *EponWanFullpathSaved = NULL;

#define PARA_WAN_IF_NAME       "Name"
#define PARA_WAN_IPV4_ENABLE   "IPv4Enable"
#define PARA_WAN_IPV6_ENABLE   "IPv6Enable"
#define PARA_WAN_IS_BRIDGE     "X_BROADCOM_COM_BridgeService"
#define PARA_WAN_IF_ALIAS      "Alias"
#define PARA_WAN_ENABLE        "Enable"

#define PARA_OPT_IF_NAME       "Name"
#define PARA_OPT_IF_ENABLE     "Enable"
#define PARA_OPT_IF_STATUS     "Status"
#define PARA_OPT_IF_UPSTREAM   "Upstream"

#define MDMFP_DEV2_MANAGEMENTSERVER_URL "Device.ManagementServer.URL"
#define MDMFP_DEV2_MANAGEMENTSERVER_RMWI "Device.ManagementServer.CWMPRetryMinimumWaitInterval"
#define MDMFP_DEV2_MANAGEMENTSERVER_RIM "Device.ManagementServer.CWMPRetryIntervalMultiplier"
#define MDMFP_DEV2_DEVICE_INFO_PCODE "Device.DeviceInfo.ProvisioningCode"


static BcmRet getParamValue(const BcmGenericParamInfo *params,
                     const unsigned int paramsLen,
                     const char *paramName,
                     char *paramValue, unsigned int len)
{
   BcmRet ret = BCMRET_INVALID_ARGUMENTS;
   char *dot_p = NULL;
   unsigned int i;

   paramValue[0] = '\0';

   for (i = 0; i < paramsLen; i++)
   {
      if (params[i].fullpath == NULL || params[i].value == NULL)
         continue;

      dot_p = strrchr(params[i].fullpath, '.');
      if (dot_p == NULL)
         continue;

      if (cmsUtl_strcmp(++dot_p, paramName) == 0)
      {
         strncpy(paramValue, params[i].value, len-1);
         ret = BCMRET_SUCCESS;
         break;
      }
   }

   return ret;
}  /* End of getParamValue() */

#if defined(DPOE_OAM_BUILD)
static BcmRet process_setEponAcsConfig(CmsMsgHeader *msg)
{
   BcmRet ret = BCMRET_METHOD_NOT_SUPPORTED;

#if defined(SUPPORT_TR69C)
   EponSetAcsMsgBody *acsConfig = NULL;
   BcmGenericParamInfo paramInfoSetArray[3];
   char paramValue[BUFLEN_1024] = {0};
   int i;
   int numParams = 0;
   const ZbusAddr *zbusAddr = NULL;
   UINT32 flags = 0;

   if (msg == NULL || msg->dataLength < sizeof(EponSetAcsMsgBody))
   {
      bcmuLog_error("Invalid dataLength %u for EponSetAcsMsgBody",
          msg ? msg->dataLength : 0);
      ret = BCMRET_INVALID_ARGUMENTS;
      compMd_sendReply(msgConfig.msgHandle, msg, (CmsRet) ret);
      return ret;
   }

   acsConfig = (EponSetAcsMsgBody*)(msg+1);
   acsConfig->acsURL[sizeof(acsConfig->acsURL) - 1] = '\0';
   acsConfig->acsProvisioningCode[sizeof(acsConfig->acsProvisioningCode) - 1] = '\0';

   zbusAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_TR69);

   if (strlen(acsConfig->acsURL) > 0)
   {
      paramInfoSetArray[numParams].fullpath = cmsMem_strdup(MDMFP_DEV2_MANAGEMENTSERVER_URL);
      paramInfoSetArray[numParams].type = cmsMem_strdup("string");
      paramInfoSetArray[numParams].value = cmsMem_strdup(acsConfig->acsURL);
      numParams++;
   }

   if (acsConfig->cwmpRetryMinimumWaitInterval != 0)
   {
      paramInfoSetArray[numParams].fullpath = cmsMem_strdup(MDMFP_DEV2_MANAGEMENTSERVER_RMWI);
      paramInfoSetArray[numParams].type = cmsMem_strdup("unsignedInt");
      snprintf(paramValue, sizeof(paramValue), "%d", acsConfig->cwmpRetryMinimumWaitInterval);
      paramInfoSetArray[numParams].value = cmsMem_strdup(paramValue);
      numParams++;
   }

   if (acsConfig->cwmpRetryIntervalMultiplier != 0)
   {
      paramInfoSetArray[numParams].fullpath = cmsMem_strdup(MDMFP_DEV2_MANAGEMENTSERVER_RIM);
      paramInfoSetArray[numParams].type = cmsMem_strdup("unsignedInt");
      snprintf(paramValue, sizeof(paramValue), "%d", acsConfig->cwmpRetryIntervalMultiplier);
      paramInfoSetArray[numParams].value = cmsMem_strdup(paramValue);
      numParams++;
   }

   if (numParams > 0)
   {
      ret = zbus_out_setParameterValues(zbusAddr, paramInfoSetArray, numParams, flags);
      if (ret != BCMRET_SUCCESS)
      {
          bcmuLog_error("   Failed to set ACS config");
      }

      for (i = 0; i < numParams; i++)
      {
         CMSMEM_FREE_BUF_AND_NULL_PTR(paramInfoSetArray[i].fullpath);
         CMSMEM_FREE_BUF_AND_NULL_PTR(paramInfoSetArray[i].type);
         CMSMEM_FREE_BUF_AND_NULL_PTR(paramInfoSetArray[i].value);
      }
   }

   if (strlen(acsConfig->acsProvisioningCode) > 0)
   {
      zbusAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_DEVINFO);

      paramInfoSetArray[0].fullpath = cmsMem_strdup(MDMFP_DEV2_DEVICE_INFO_PCODE);
      paramInfoSetArray[0].type = cmsMem_strdup("string");
      paramInfoSetArray[0].value = cmsMem_strdup(acsConfig->acsProvisioningCode);

      ret = zbus_out_setParameterValues(zbusAddr, paramInfoSetArray, 1, flags);

      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("   Failed to set ACS config");
      }

      CMSMEM_FREE_BUF_AND_NULL_PTR(paramInfoSetArray[0].fullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(paramInfoSetArray[0].type);
      CMSMEM_FREE_BUF_AND_NULL_PTR(paramInfoSetArray[0].value);
   }
#endif

   compMd_sendReply(msgConfig.msgHandle, msg, ret);

   return ret;
}
#endif //DPOE_OAM_BUILD

static CmsRet isWanEntryFullpathSaved(const char *ifName, char **fullpath)
{
   BcmEponWanEntryFullpath *p = EponWanFullpathSaved;
   while (p)
   {
      if (cmsUtl_strcmp(p->ifName, ifName) == 0)
      {
         *fullpath = p->fullpath;
         return TRUE;
      }
      p = (BcmEponWanEntryFullpath *)p->next;
   }
   return FALSE;
}

static void saveWanEntryFullpath(const char *ifName, char *fullpath)
{
   BcmEponWanEntryFullpath **p = &EponWanFullpathSaved;
   while (*p)
   {
      if (cmsUtl_strcmp((*p)->ifName, ifName) == 0)
      {
         CMSMEM_REPLACE_STRING((*p)->fullpath, fullpath);
         return;
      }
      p = (BcmEponWanEntryFullpath **)&((*p)->next);
   }

   *p = (BcmEponWanEntryFullpath *)cmsMem_alloc(sizeof(BcmEponWanEntryFullpath), ALLOC_ZEROIZE);
   (*p)->ifName = cmsMem_strdup(ifName);
   (*p)->fullpath = cmsMem_strdup(fullpath);
   (*p)->next = NULL;

   return;
}

void freeWanEntryFullpathSaved(void)
{
   BcmEponWanEntryFullpath *p = EponWanFullpathSaved;
   BcmEponWanEntryFullpath *tmp;
   while (p)
   {
      tmp = (BcmEponWanEntryFullpath *)p->next;
      CMSMEM_FREE_BUF_AND_NULL_PTR(p->ifName);
      CMSMEM_FREE_BUF_AND_NULL_PTR(p->fullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(p);
      p = tmp;
   }
   EponWanFullpathSaved = NULL;
   return;
}

static CmsRet getWanConByIntfName(const char *ifName, int *isBridge, char *alias,
                        int *ipv4Enable, int *ipv6Enable, char **entryFullpath)
{
   BcmRet ret = BCMRET_SUCCESS;
   BcmGenericParamInfo *params = NULL;
   unsigned int paramsLen = 0;
   const char *limitSubtree = {"Device.IP.Interface."};
   char *fullpath = NULL;
   char *nextFullpath = NULL;
   char paramValue[BUFLEN_64] = {0};
   int found = FALSE;
   const ZbusAddr *zbusAddr = NULL;
   UINT32 flags = OGF_NO_VALUE_UPDATE | OGF_LOCAL_MDM_ONLY;

   zbusAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_SYSMGMT);

   if (isWanEntryFullpathSaved(ifName, &fullpath))
   {
      if ((ret = zbus_out_getParameterValues(zbusAddr, (const char **)&fullpath, 1, TRUE,
                                      flags, &params, &paramsLen)) == BCMRET_SUCCESS)
      {
         ret = getParamValue(params, paramsLen, PARA_WAN_IF_NAME,
                             paramValue, sizeof(paramValue));
         if (ret != BCMRET_SUCCESS)
         {
            cmsUtl_freeParamInfoArray(&params, paramsLen);
            bcmuLog_error("   Failed to get para:%s", PARA_WAN_IF_NAME);
         }
         else if (cmsUtl_strcmp(paramValue, ifName) == 0)
         {
            *entryFullpath = cmsMem_strdup(fullpath);
            found = TRUE;
         }
         else
         {
            cmsUtl_freeParamInfoArray(&params, paramsLen);
         }
      }
   }

   if (!found)
   {
      fullpath = cmsMem_strdup(limitSubtree);
      while ((ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, flags,
                           &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
      {
         CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
         CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

         ret = getParamValue(params, paramsLen, PARA_WAN_IF_NAME,
                             paramValue, sizeof(paramValue));
         if (ret != BCMRET_SUCCESS)
         {
            cmsUtl_freeParamInfoArray(&params, paramsLen);
            bcmuLog_error("   Failed to get para:%s", PARA_WAN_IF_NAME);
            break;
         }

         /* this instance has the matching ifname */
         if (cmsUtl_strcmp(paramValue, ifName) == 0)
         {
            saveWanEntryFullpath(ifName, fullpath);
            *entryFullpath = fullpath;
            found = TRUE;
            break;
         }
      }

      if (!found)
          CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);
   }

   if (found)
   {
      /* get X_BROADCOM_COM_BridgeService */
      ret = getParamValue(params, paramsLen, PARA_WAN_IS_BRIDGE,
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("   Failed to get para:%s", PARA_WAN_IS_BRIDGE);
         goto Exit;
      }
      *isBridge = (int)strtoul(paramValue, NULL, 10);

      /* get IPv4Enable */
      ret = getParamValue(params, paramsLen, PARA_WAN_IPV4_ENABLE,
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("   Failed to get para:%s", PARA_WAN_IPV4_ENABLE);
         goto Exit;
      }
      *ipv4Enable = (int)strtoul(paramValue, NULL, 10);

      /* get IPv6Enable */
      ret = getParamValue(params, paramsLen, PARA_WAN_IPV6_ENABLE,
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("   Failed to get para:%s", PARA_WAN_IPV6_ENABLE);
         goto Exit;
      }
      *ipv6Enable = (int)strtoul(paramValue, NULL, 10);

      /* get alias */
      ret = getParamValue(params, paramsLen, PARA_WAN_IF_ALIAS,
                          alias, CMS_IFNAME_LENGTH);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("   Failed to get para:%s", PARA_WAN_IF_ALIAS);
         goto Exit;
      }
   }
   else
   {
      bcmuLog_error("   Failed to get wan ip config, ifName:%s", ifName);
      ret = BCMRET_INVALID_ARGUMENTS;
   }

Exit:
   if (params != NULL)
      cmsUtl_freeParamInfoArray(&params, paramsLen);

   return (CmsRet) ret;
}

static BcmRet process_getEponWanIntfCfg(CmsMsgHeader *msg)
{
   EponWanIntfCfgMsgBody *msgBody = NULL;

   char replyBuf[sizeof(CmsMsgHeader) + sizeof(EponWanIntfCfgMsgBody)] = {0};
   CmsMsgHeader *reply = (CmsMsgHeader *)replyBuf;
   EponWanIntfCfgMsgBody *replyBody = (EponWanIntfCfgMsgBody *)(reply+1);
   BcmRet ret = BCMRET_SUCCESS;

   char alias[CMS_IFNAME_LENGTH] = {0};
   int isIPv4EnabledCur = 0;
   int isIPv6EnabledCur = 0;
   int isBridge = 0;
   char *entryFullpath = NULL;

   if (msg == NULL || msg->dataLength < sizeof(EponWanIntfCfgMsgBody))
   {
       bcmuLog_error("Invalid dataLength %u for EponWanIntfCfgMsgBody",
           msg ? msg->dataLength : 0);
       ret = BCMRET_INVALID_ARGUMENTS;
       compMd_sendReply(msgConfig.msgHandle, msg, (CmsRet) ret);
       return ret;
   }

   msgBody = (EponWanIntfCfgMsgBody*)(msg+1);
   msgBody->ifName[sizeof(msgBody->ifName) - 1] = '\0';
   msgBody->alias[sizeof(msgBody->alias) - 1] = '\0';

   ret = (BcmRet) getWanConByIntfName(msgBody->ifName, &isBridge, alias, &isIPv4EnabledCur,
                                      &isIPv6EnabledCur, &entryFullpath);
   CMSMEM_FREE_BUF_AND_NULL_PTR(entryFullpath);

   if (ret == BCMRET_SUCCESS)
   {
       reply->type = msg->type;
       reply->src = msg->dst;
       reply->dst = msg->src;
       reply->flags_request = 0;
       reply->flags_response = 1;
       reply->dataLength = sizeof(EponWanIntfCfgMsgBody);
       reply->wordData = ret;

       cmsUtl_strncpy(replyBody->ifName, msgBody->ifName, sizeof(replyBody->ifName));
       cmsUtl_strncpy(replyBody->alias, alias, sizeof(replyBody->alias));
       replyBody->IPv4Enable = isIPv4EnabledCur;
       replyBody->IPv6Enable = isIPv6EnabledCur;
       replyBody->isBridge = isBridge;
       cmsMsg_send(msgConfig.msgHandle, reply);
   }
   else
   {
       bcmuLog_error("get IP Wan interface config failed, ret=%d", ret);
       compMd_sendReply(msgConfig.msgHandle, msg, (CmsRet) ret);
   }
   return ret;
}

static BcmRet process_setEponWanIntfCfg(CmsMsgHeader *msg)
{
   EponWanIntfCfgMsgBody *msgBody = NULL;
   BcmRet ret = BCMRET_SUCCESS;

   int isIPv4EnabledCur;
   int isIPv6EnabledCur;
   int isBridge = 0;
   char alias[CMS_IFNAME_LENGTH] = {0};
   char *entryFullpath = NULL;

   #define MAX_SET_PARAM 4
   int numParams = 0;
   BcmGenericParamInfo setparam[MAX_SET_PARAM];
   char paramName[BUFLEN_1024] = {0};
   UINT32 flags = 0;
   int i;

   if (msg == NULL || msg->dataLength < sizeof(EponWanIntfCfgMsgBody))
   {
       bcmuLog_error("Invalid dataLength %u for EponWanIntfCfgMsgBody",
           msg ? msg->dataLength : 0);
       ret = BCMRET_INVALID_ARGUMENTS;
       compMd_sendReply(msgConfig.msgHandle, msg, (CmsRet) ret);
       return ret;
   }

   msgBody = (EponWanIntfCfgMsgBody*)(msg+1);
   msgBody->ifName[sizeof(msgBody->ifName) - 1] = '\0';
   msgBody->alias[sizeof(msgBody->alias) - 1] = '\0';

   /* here, the workflow refers to dalWan_setWanConByIntfName_dev2() */

   /* find ip instance by ifname */
   ret = (BcmRet) getWanConByIntfName(msgBody->ifName, &isBridge, alias, &isIPv4EnabledCur,
                                      &isIPv6EnabledCur, &entryFullpath);
   if (ret != BCMRET_SUCCESS)
   {
      goto Exit;
   }

   memset(setparam, 0, MAX_SET_PARAM*sizeof(BcmGenericParamInfo));
   if ((msgBody->IPv4Enable != -1) && (isIPv4EnabledCur != msgBody->IPv4Enable))
   {
      cmsUtl_strncpy(paramName, entryFullpath, sizeof(paramName));
      strcat(paramName, PARA_WAN_IPV4_ENABLE);

      setparam[numParams].fullpath = cmsMem_strdup(paramName);
      setparam[numParams].type = cmsMem_strdup("boolean");
      setparam[numParams].value = msgBody->IPv4Enable? cmsMem_strdup("1") : cmsMem_strdup("0");
      numParams++;
   }

   if ((msgBody->IPv6Enable != -1) && (isIPv6EnabledCur != msgBody->IPv6Enable))
   {
      cmsUtl_strncpy(paramName, entryFullpath, sizeof(paramName));
      strcat(paramName, PARA_WAN_IPV6_ENABLE);

      setparam[numParams].fullpath = cmsMem_strdup(paramName);
      setparam[numParams].type = cmsMem_strdup("boolean");
      setparam[numParams].value = msgBody->IPv6Enable? cmsMem_strdup("1") : cmsMem_strdup("0");
      numParams++;
   }

   if (!IS_EMPTY_STRING(msgBody->alias) && cmsUtl_strcmp(alias, msgBody->alias))
   {
      cmsUtl_strncpy(paramName, entryFullpath, sizeof(paramName));
      strcat(paramName, PARA_WAN_IF_ALIAS);

      setparam[numParams].fullpath = cmsMem_strdup(paramName);
      setparam[numParams].type = cmsMem_strdup("string");
      setparam[numParams].value = cmsMem_strdup(msgBody->alias);
      numParams++;
   }

   if (numParams > 0)
   {
      const ZbusAddr *zbusAddr = NULL;
      zbusAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_SYSMGMT);

      bcmuLog_debug("Bring %s down first and reactivate it", msgBody->ifName);
      cmsUtl_strncpy(paramName, entryFullpath, sizeof(paramName));
      strcat(paramName, PARA_WAN_ENABLE);
      setparam[numParams].fullpath = cmsMem_strdup(paramName);
      setparam[numParams].type = cmsMem_strdup("boolean");
      setparam[numParams].value = cmsMem_strdup("0");
      numParams++;

      ret = zbus_out_setParameterValues(zbusAddr, setparam, numParams, flags);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("   Failed to disable IP Wan interface");
      }

      for (i = 0; i < numParams; i++)
      {
         CMSMEM_FREE_BUF_AND_NULL_PTR(setparam[i].fullpath);
         CMSMEM_FREE_BUF_AND_NULL_PTR(setparam[i].type);
         CMSMEM_FREE_BUF_AND_NULL_PTR(setparam[i].value);
      }

      cmsUtl_strncpy(paramName, entryFullpath, sizeof(paramName));
      strcat(paramName, PARA_WAN_ENABLE);
      setparam[0].fullpath = cmsMem_strdup(paramName);
      setparam[0].type = cmsMem_strdup("boolean");
      setparam[0].value = cmsMem_strdup("1");

      ret = zbus_out_setParameterValues(zbusAddr, setparam, 1, flags);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("   Failed to enable IP Wan interface");
      }

      CMSMEM_FREE_BUF_AND_NULL_PTR(setparam[0].fullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(setparam[0].type);
      CMSMEM_FREE_BUF_AND_NULL_PTR(setparam[0].value);
   }

Exit:
   CMSMEM_FREE_BUF_AND_NULL_PTR(entryFullpath);
   if (ret != BCMRET_SUCCESS)
   {
       bcmuLog_debug("Set IP Wan interface failed, ifName:%s, ret=%d", msgBody->ifName, ret);
   }
   compMd_sendReply(msgConfig.msgHandle, msg, (CmsRet) ret);

   return ret;
}

int epon_md_outboundMdmOps(CmsMsgHeader *cms_msg)
{
   BcmRet ret = BCMRET_SUCCESS;
   int msgProcessed = 1;
   CmsMsgHeader *msg = cms_msg;

   bcmuLog_notice("got msg type=0x%x src=%d dst=%d",
                  msg->type, msg->src, msg->dst);

   switch(msg->type)
   {
#if defined(DPOE_OAM_BUILD)
      case CMS_MSG_EPON_SET_ACS:
         ret = process_setEponAcsConfig(msg);
         break;
#endif //DPOE_OAM_BUILD

      case CMS_MSG_EPON_GET_WAN_CONFIG:
         ret = process_getEponWanIntfCfg(msg);
         break;

      case CMS_MSG_EPON_SET_WAN_CONFIG:
         ret = process_setEponWanIntfCfg(msg);
         break;

#ifdef LATER
      case CMS_MSG_TERMINATE:
      {
         cmsLog_notice("got CMS_MSG_TERMINATE from %d (0x%x) shutdownInProgress=%d",
                       msg->src, msg->src, bcmUtl_isShutdownInProgress());
         compMd_cleanupEpon(halConfig.serverMsgHandle);

         // Even though we handled the message here, set msgProcessed = 0
         // so that the common handler for CMS_MSG_TERMINATE in bcm_comp_md.c
         // will get executed.
         msgProcessed = 0;
         break;
      }
#endif

      default:
         bcmuLog_notice("allow common msg handler to process 0x%x", msg->type);
         msgProcessed = 0;
         break;
   }

   if (ret != BCMRET_SUCCESS)
   {
        bcmuLog_error("Process msg 0x%x failed!, ret=%d", msg->type, ret);
   }

   // compMd_processMsg will free the msg buf, so don't do it here.
   return msgProcessed;
}

