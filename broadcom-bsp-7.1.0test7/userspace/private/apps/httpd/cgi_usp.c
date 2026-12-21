/*
* <:copyright-BRCM:2021:proprietary:standard
* 
*    Copyright (c) 2021 Broadcom 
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


#ifdef DMP_DEVICE2_LOCALAGENT_1

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include "bcm_retcodes.h"
#include "cms_dal.h"

#include "cgi_main.h"
#include "httpd.h"

extern WEB_NTWK_VAR glbWebVar;   /* glbWebVar is defined in cgi_main.c */

/* Since strtok_r cannot parse string with empty values between delimeter
 * (such as "1,,,4,,6") as we expected, strtok_new is implemented to 
 * achieve this task. strtok_new does the samething as strtok_r, except
 * it returns empty token for empty value instead of skipping it.
 */
static char *strtok_new(char *string, char const *delimiter)
{
   static char *input = NULL;
   char *token = NULL;
   char *p = NULL;

   /* only set input when string is not NULL */
   if (string != NULL)
   {
      input = string;
   }

   /* return NULL if nothing more to parse */
   if (input == NULL)
   {
      return input;
   }

   /* set value for token */
   token = input;

   /* look for delimiter in input */
   p = strstr(input, delimiter);
   
   if (p != NULL)
   {
      /* set terminate character for token */
      *p = 0;
      /* set input for next parsing */
      input = p + strlen(delimiter);
   }
   else
   {
      /* no more delimter, set input to NULL to stop parsing */
      input = NULL;
   }

   return token;
}

static CmsRet getControllerFullPathFromAlias
   (const char *alias, char *fullPath, int len)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 found = FALSE;
   char *pPath = NULL;
   MdmPathDescriptor pathDesc;
   Dev2LocalagentControllerObject *cntrlObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

   if (alias == NULL || alias[0] == '\0')
      return CMSRET_INVALID_ARGUMENTS;

   /* look for cntrlObj matching with alias */
   while (found == FALSE &&
          cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLER,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&cntrlObj) == CMSRET_SUCCESS)
   {
      if (cmsUtl_strcmp(alias, cntrlObj->alias) == 0)
      {
         found = TRUE;
         memset(&pathDesc, 0, sizeof(MdmPathDescriptor));
         pathDesc.oid = MDMOID_DEV2_LOCALAGENT_CONTROLLER;
         memcpy(&(pathDesc.iidStack), &iidStack, sizeof(InstanceIdStack));
         cmsMdm_pathDescriptorToFullPathNoEndDot(&pathDesc, &pPath);
         cmsUtl_strlcpy(fullPath, pPath, len);
         CMSMEM_FREE_BUF_AND_NULL_PTR(pPath);         
      }

      /* free controller object */
      cmsObj_free((void **) &cntrlObj);
   }

   if (found == FALSE)
      ret = CMSRET_OBJECT_NOT_FOUND;

   return ret;
}

static CmsRet getAliasFromControllerFullPath
   (const char *fullPath, char *alias, int len)
{
   CmsRet ret = CMSRET_SUCCESS;
   MdmPathDescriptor pathDesc;
   Dev2LocalagentControllerObject *cntrlObj = NULL;

   if (fullPath == NULL || fullPath[0] == '\0')
      return CMSRET_INVALID_ARGUMENTS;

   memset(&pathDesc, 0, sizeof(MdmPathDescriptor));

   ret = cmsMdm_fullPathToPathDescriptor(fullPath, &pathDesc);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s, ret=%d", fullPath, ret);
      return ret;
   }

   ret = cmsObj_get(pathDesc.oid,
                    &(pathDesc.iidStack),
                    OGF_NO_VALUE_UPDATE,
                    (void **)&cntrlObj);

   if (ret == CMSRET_SUCCESS)
   {
      cmsUtl_strlcpy(alias, cntrlObj->alias, len);

      /* free controller object */
      cmsObj_free((void **) &cntrlObj);
   }

   return ret;
}

/* cgiGetUspAgentInfo function is associated with uspGetAgentInfo variable
 * in WebVarTable[] in cgi_main.c for *.cgi file
 * return agent information in "<endpoinID>|<softwareVersion>|<upTime>|<supportedProtocol>" format
 */
void cgiGetUspAgentInfo
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   CmsRet ret = CMSRET_SUCCESS;
   Dev2LocalagentObject *agentObj = NULL;
   InstanceIdStack iidStack;

   INIT_INSTANCE_ID_STACK(&iidStack);

   ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT, 
                    &iidStack, 0, (void *) &agentObj);

   if (ret == CMSRET_SUCCESS)
   {
      sprintf(varValue, "%s|%s|%u seconds|%s",
              agentObj->endpointID,
              agentObj->softwareVersion,
              agentObj->upTime,
              agentObj->supportedProtocols); 
   }
   else
   {
      cmsUtl_strcpy(varValue, "|||");
   }
   /* The agentObj is getting from "cmsObj_get(...)" that return a mdmObject with fixed size buffer,
    * however Coverity considers external sources like I/O as tainted by default and consider it as error.
    * Treat it as a false positive.
    */
   /* coverity[tainted_data][remediation] */
   cmsObj_free((void **) &agentObj);
}

/* cgiGetAgentMtpTable function is associated with uspGetAgentMtpTable variable
 * in WebVarTable[] in cgi_main.c for *.cgi file
 * return rows of agent MTP in table
 */
void cgiGetAgentMtpTable
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   char *p = varValue;
   char * const limit = varValue + WEB_BUF_SIZE_MAX;
   char *rowStart = NULL;
   char stompInfo[BUFLEN_1024]={0};
   char mqttInfo[BUFLEN_1024]={0};
   char wsInfo[BUFLEN_512+64]={0};
   char udsInfo[BUFLEN_64]={0};
   char info[BUFLEN_1024*4]={0};
   Dev2LocalagentMtpObject *agentMtpObj = NULL;
   Dev2LocalagentMtpStompObject *stompObj = NULL;
   Dev2LocalagentMtpMqttObject *mqttObj = NULL;
   Dev2LocalagentMtpWebsocketObject *wsObj = NULL;
   Dev2LocalagentMtpUdsObject *udsObj = NULL;
   InstanceIdStack iidStack;

#define SAFE_APPEND(fmt, ...) do { \
   int _n; \
   if (p >= limit) goto buffer_full; \
   _n = snprintf(p, (size_t)(limit - p), fmt, ##__VA_ARGS__); \
   if (_n < 0 || (size_t)_n >= (size_t)(limit - p)) goto buffer_full; \
   p += _n; \
} while (0)

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_MTP,
                              &iidStack,
                              OGF_NORMAL_UPDATE,
                              (void **)&agentMtpObj) == CMSRET_SUCCESS)
   {
      rowStart = p;

      SAFE_APPEND("        <tr align='center'>\n");
      SAFE_APPEND("          <td>%s</td>\n", (agentMtpObj->enable ? "Yes" : "No"));
      SAFE_APPEND("          <td>%s</td>\n", (agentMtpObj->alias ? agentMtpObj->alias : ""));
      SAFE_APPEND("          <td>%s</td>\n", (agentMtpObj->protocol? agentMtpObj->protocol : ""));
      SAFE_APPEND("          <td>%s</td>\n", (agentMtpObj->status ? agentMtpObj->status : ""));

      /* Only get MTP STOMP, MQTT, and WEBSOCKET info */
      if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_MTP_STOMP,
                     &iidStack,
                     0,
                     (void **) &stompObj) == CMSRET_SUCCESS)
      {
         snprintf(stompInfo, sizeof(stompInfo), "%s|%s|%s",
                  stompObj->reference ? stompObj->reference : "",
                  stompObj->destination ? stompObj->destination : "",
                  stompObj->destinationFromServer ? stompObj->destinationFromServer : "");

         cmsObj_free((void **) &stompObj);
      }

      if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_MTP_MQTT,
                     &iidStack,
                     0,
                     (void **) &mqttObj) == CMSRET_SUCCESS)
      {
         snprintf(mqttInfo, sizeof(mqttInfo), "%s|%s|%u|%s",
                  mqttObj->reference ? mqttObj->reference : "",
                  mqttObj->responseTopicConfigured ? mqttObj->responseTopicConfigured : "",
                  mqttObj->publishQoS,
                  mqttObj->responseTopicDiscovered ? mqttObj->responseTopicDiscovered : "");

         cmsObj_free((void **) &mqttObj);
      }

      if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_MTP_WEBSOCKET,
                     &iidStack,
                     0,
                     (void **) &wsObj) == CMSRET_SUCCESS)
      {
         snprintf(wsInfo, sizeof(wsInfo), "%u|%s|%s",
                  wsObj->port,
                  wsObj->path ? wsObj->path : "",
                  wsObj->enableEncryption ? "Yes" : "No");

         cmsObj_free((void **) &wsObj);
      }

      if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_MTP_UDS,
                     &iidStack,
                     0,
                     (void **) &udsObj) == CMSRET_SUCCESS)
      {
         snprintf(udsInfo, sizeof(udsInfo), "%s",
                  udsObj->unixDomainSocketRef ? udsObj->unixDomainSocketRef : "");

         cmsObj_free((void **) &udsObj);
      }

      snprintf(info, sizeof(info), "%s|%s|%s|%s|%s|%s|%s",
               (agentMtpObj->enable ? "Yes" : "No"),
               (agentMtpObj->alias ? agentMtpObj->alias : ""),
               (agentMtpObj->protocol ? agentMtpObj->protocol : ""),
               stompInfo, mqttInfo, udsInfo, wsInfo);

      SAFE_APPEND("          <td><input type='button' onClick='editClick(\"%s\")' value='Edit'></td>\n",
                   info);
      SAFE_APPEND("          <td><input type='checkbox' name='rml' value='%s'></td>\n",
                   agentMtpObj->alias);
      SAFE_APPEND("        </tr>\n");

      cmsObj_free((void **) &agentMtpObj);
   }

   return;

buffer_full:
   cmsLog_error("cgiGetAgentMtpTable: varValue full (%d bytes), truncating", WEB_BUF_SIZE_MAX);
   if (rowStart != NULL)
   {
      *rowStart = '\0';
   }
   else
   {
      varValue[WEB_BUF_SIZE_MAX - 1] = '\0';
   }

   if (agentMtpObj != NULL)
   {
      cmsObj_free((void **) &agentMtpObj);
   }

#undef SAFE_APPEND
}

/* cgiGetCntrlTable function is associated with uspGetCntrlTable variable
 * in WebVarTable[] in cgi_main.c for *.cgi file
 * return rows of controller in table
 */
void cgiGetCntrlTable
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   CmsRet ret = CMSRET_SUCCESS;
   char *p = varValue;
   char info[BUFLEN_1024*2]={0};
   Dev2LocalagentControllerObject *cntrlObj = NULL;
   Dev2LocalagentControllerE2esessionObject *sessionObj = NULL;
   InstanceIdStack iidStack;

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLER,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&cntrlObj) == CMSRET_SUCCESS)
   {
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_E2ESESSION,
                       &iidStack, 0, (void **) &sessionObj);

      if (ret == CMSRET_SUCCESS)
      {
         p += sprintf(p, "        <tr align='center'>\n");
         p += sprintf(p, "          <td>%s</td>\n", (cntrlObj->enable ? "Yes" : "No"));
         p += sprintf(p, "          <td>%s</td>\n", (cntrlObj->alias ? cntrlObj->alias : ""));
         p += sprintf(p, "          <td>%s</td>\n", (cntrlObj->endpointID? cntrlObj->endpointID : ""));
         p += sprintf(p, "          <td>%s</td>\n", (cntrlObj->assignedRole? cntrlObj->assignedRole : ""));
         p += sprintf(p, "          <td>%s</td>\n", (cntrlObj->inheritedRole? cntrlObj->inheritedRole : ""));
         p += sprintf(p, "          <td>%s</td>\n", (sessionObj->sessionMode? sessionObj->sessionMode : ""));
         snprintf(info, sizeof(info), "%s|%s|%s|%s|%s",
                  (cntrlObj->enable ? "Yes" : "No"),
                  (cntrlObj->alias ? cntrlObj->alias : ""),
                  (cntrlObj->endpointID ? cntrlObj->endpointID : ""),
                  (cntrlObj->assignedRole ? cntrlObj->assignedRole : ""),
                  (sessionObj->sessionMode ? sessionObj->sessionMode : ""));
         p += sprintf(p, "          <td><input type='button' onClick='editClick(\"%s\")' value='Edit'></td>\n",
                      info);
         p += sprintf(p, "          <td><input type='checkbox' name='rml' value='%s'></td>\n",
                      cntrlObj->alias);
         p += sprintf(p, "        </tr>\n");

         cmsObj_free((void **) &sessionObj);
      }

      cmsObj_free((void **) &cntrlObj);
   }
}

/* cgiGetCntrlMtpTable function is associated with uspGetCntrlMtpTable variable
 * in WebVarTable[] in cgi_main.c for *.cgi file
 * return rows of controller MTP in table
 */
void cgiGetCntrlMtpTable
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   char *p = varValue;
   char stompInfo[BUFLEN_1024]={0};
   char mqttInfo[BUFLEN_1024]={0};
   char wsInfo[BUFLEN_512+64]={0};
   char udsInfo[BUFLEN_1024]={0};
   char info[BUFLEN_1024*4]={0};
   Dev2LocalagentControllerObject *cntrlObj = NULL;
   Dev2LocalagentControllerMtpObject *cntrlMtpObj = NULL;
   Dev2LocalagentControllerMtpStompObject *stompObj = NULL;
   Dev2LocalagentControllerMtpMqttObject *mqttObj = NULL;
   Dev2LocalagentControllerMtpWebsocketObject *wsObj = NULL;
   Dev2LocalagentControllerMtpUdsObject *udsObj = NULL;
   InstanceIdStack cntrlIidStack;
   InstanceIdStack cntrlMtpIidStack;

   INIT_INSTANCE_ID_STACK(&cntrlIidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLER,
                              &cntrlIidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&cntrlObj) == CMSRET_SUCCESS)
   {
      INIT_INSTANCE_ID_STACK(&cntrlMtpIidStack);

      while (cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP,
                                          &cntrlIidStack,
                                          &cntrlMtpIidStack,
                                          OGF_NO_VALUE_UPDATE,
                                          (void **)&cntrlMtpObj) == CMSRET_SUCCESS)
      {
         p += sprintf(p, "        <tr align='center'>\n");
         p += sprintf(p, "          <td>%s</td>\n", (cntrlObj->alias ? cntrlObj->alias : ""));
         p += sprintf(p, "          <td>%s</td>\n", (cntrlMtpObj->alias ? cntrlMtpObj->alias : ""));
         p += sprintf(p, "          <td>%s</td>\n", (cntrlMtpObj->enable ? "Yes" : "No"));
         p += sprintf(p, "          <td>%s</td>\n", (cntrlMtpObj->protocol? cntrlMtpObj->protocol : ""));

         /* Only get MTP STOMP, MQTT, WEBSOCKET, and UDS info */
         if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_STOMP,
                        &cntrlMtpIidStack,
                        0,
                        (void **) &stompObj) == CMSRET_SUCCESS)
         {
            snprintf(stompInfo, sizeof(stompInfo), "%s|%s",
                     stompObj->reference ? stompObj->reference : "",
                     stompObj->destination ? stompObj->destination : "");

            cmsObj_free((void **) &stompObj);
         }

         if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_MQTT,
                        &cntrlMtpIidStack,
                        0,
                        (void **) &mqttObj) == CMSRET_SUCCESS)
         {
            snprintf(mqttInfo, sizeof(mqttInfo), "%s|%s|%s|%s",
                     mqttObj->reference ? mqttObj->reference : "",
                     mqttObj->topic ? mqttObj->topic : "",
                     mqttObj->publishRetainResponse ? "Yes" : "No",
                     mqttObj->publishRetainNotify ? "Yes" : "No");

            cmsObj_free((void **) &mqttObj);
         }

         if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_WEBSOCKET,
                        &cntrlMtpIidStack,
                        0,
                        (void **) &wsObj) == CMSRET_SUCCESS)
         {
            snprintf(wsInfo, sizeof(wsInfo), "%s|%u|%s|%s|%u",
                     wsObj->host ? wsObj->host : "",
                     wsObj->port,
                     wsObj->path ? wsObj->path : "",
                     wsObj->enableEncryption ? "Yes" : "No",
                     wsObj->keepAliveInterval);

            cmsObj_free((void **) &wsObj);
         }

         if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_UDS,
                        &cntrlMtpIidStack,
                        0,
                        (void **) &udsObj) == CMSRET_SUCCESS)
         {
            snprintf(udsInfo, sizeof(udsInfo), "%s|%s",
                     udsObj->unixDomainSocketRef ? udsObj->unixDomainSocketRef : "",
                     udsObj->USPServiceRef ? udsObj->USPServiceRef : "");

            cmsObj_free((void **) &udsObj);
         }

         snprintf(info, sizeof(info), "%s|%s|%s|%s|%s|%s|%s|%s",
                  (cntrlObj->alias ? cntrlObj->alias : ""),
                  (cntrlMtpObj->alias ? cntrlMtpObj->alias : ""),
                  (cntrlMtpObj->enable ? "Yes" : "No"),
                  (cntrlMtpObj->protocol ? cntrlMtpObj->protocol : ""),
                  stompInfo, mqttInfo, wsInfo, udsInfo);

         p += sprintf(p, "          <td><input type='button' onClick='editClick(\"%s\")' value='Edit'></td>\n",
                      info);
         p += sprintf(p, "          <td><input type='checkbox' name='rml' value='%s,%s'></td>\n",
                      cntrlObj->alias, cntrlMtpObj->alias);
         p += sprintf(p, "        </tr>\n");

         cmsObj_free((void **) &cntrlMtpObj);
      }

      cmsObj_free((void **) &cntrlObj);
   }
}

/* cgiGetCntrlAliasList function is associated with uspGetCntrlAliasList 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 * return controller aliases in combo listbox
 */
void cgiGetCntrlAliasList
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   Dev2LocalagentControllerObject *cntrlObj = NULL;
   InstanceIdStack iidStack;
   char *p = varValue;

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLER,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&cntrlObj) == CMSRET_SUCCESS)
   {
      p += sprintf(p, "                  <option value='%s'>%s</option>\n",
         (cntrlObj->alias ? cntrlObj->alias : ""),
         (cntrlObj->alias ? cntrlObj->alias : ""));

      cmsObj_free((void **) &cntrlObj);
   }
}

/* cgiGetStompConnFullPathList function is associated with uspGetStompConnFullPathList 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 * return list of stomp connection full path in combo listbox
 */
void cgiGetStompConnFullPathList
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   char *p = varValue;
   char *fullPath = NULL;
   MdmPathDescriptor pathDesc;
   Dev2StompConnectionObject *stompObj = NULL;
   InstanceIdStack iidStack;

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_STOMP_CONNECTION,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&stompObj) == CMSRET_SUCCESS)
   {
      memset(&pathDesc, 0, sizeof(MdmPathDescriptor));
      pathDesc.oid = MDMOID_DEV2_STOMP_CONNECTION;
      memcpy(&(pathDesc.iidStack), &iidStack, sizeof(InstanceIdStack));
      cmsMdm_pathDescriptorToFullPathNoEndDot(&pathDesc, &fullPath);

      p += sprintf(p, "                  <option value='%s'>%s</option>\n",
         (fullPath ? fullPath : ""),
         (stompObj->alias ? stompObj->alias : ""));

      /* free Stomp full path */
      CMSMEM_FREE_BUF_AND_NULL_PTR(fullPath);

      /* free Dev2StompConnectionObject */
      cmsObj_free((void **) &stompObj);
   }
}

/* cgiAgentMtpConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiAgentMtpConfig(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 enable = FALSE;
   unsigned int num = 0;
   char alias[BUFLEN_256]={0};
   char protocol[BUFLEN_256]={0};
   char reference[BUFLEN_256]={0};
   char udsReference[BUFLEN_64]={0};
   char destination[BUFLEN_256]={0};
   int publishQoS = -1;
   char mqttReference[BUFLEN_256]={0};
   char responseTopicConfigured[BUFLEN_256]={0};
   char oldProto[BUFLEN_16]={0};
   int wsPort = -1;
   char wsPath[BUFLEN_256]={0};
   UBOOL8 wsEnableEncryption=FALSE;
   char info[BUFLEN_1024*3]={0};
   char *pToken = NULL;
   Dev2LocalagentMtpObject *agentMtpObj = NULL;
   Dev2LocalagentMtpStompObject *stompObj = NULL;
   Dev2LocalagentMtpMqttObject *mqttObj = NULL;
   Dev2LocalagentMtpWebsocketObject *wsObj = NULL;
   Dev2LocalagentMtpUdsObject *udsObj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("Agent MTP Configuraton: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is either 'apply' or 'new' */
   if (cmsUtl_strncmp(glbWebVar.uspAction, "apply", sizeof(glbWebVar.uspAction)) != 0 &&
       cmsUtl_strncmp(glbWebVar.uspAction, "new", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, "|");
        pToken != NULL;
        pToken = strtok_new(NULL, "|"))
   {
      switch (num)
      {
         // Enable MTP
         case 0:
            enable = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Alias
         case 1:
            cmsUtl_strlcpy(alias, pToken, sizeof(alias));
            break;
         // Protocol
         case 2:
            cmsUtl_strlcpy(protocol, pToken, sizeof(protocol));
            break;
         // Reference
         case 3:
            cmsUtl_strlcpy(reference, pToken, sizeof(reference));
            break;
         // Destination
         case 4:
            cmsUtl_strlcpy(destination, pToken, sizeof(destination));
            break;
         // MQTT Reference
         case 5:
            cmsUtl_strlcpy(mqttReference, pToken, sizeof(mqttReference));
            break;
         // MQTT Response Topic Configured
         case 6:
            cmsUtl_strlcpy(responseTopicConfigured, pToken, sizeof(responseTopicConfigured));
            break;
         // MQTT Publish QoS
         case 7:
            if (pToken[0] != '\0')
            {
               publishQoS = strtoul(pToken, 0L, 10);
            }
            break;
         // UDS Reference
         case 8:
            cmsUtl_strlcpy(udsReference, pToken, sizeof(udsReference));
            break;
         // Websocket Port
         case 9:
            if (pToken[0] != '\0')
            {
               wsPort = strtoul(pToken, 0L, 10);
            }
            break;
         // Websocket Path
         case 10:
            cmsUtl_strlcpy(wsPath, pToken, sizeof(wsPath));
            break;
         // Websocket EnableEncryption
         case 11:
            wsEnableEncryption = (UBOOL8)strtoul(pToken, 0L, 10);
            break;
         default:
            break;
      }

      num++;
   }

   INIT_INSTANCE_ID_STACK(&iidStack);

   if (cmsUtl_strcmp(glbWebVar.uspAction, "apply") == 0)
   {
      UBOOL8 found = FALSE;

      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_MTP,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&agentMtpObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strncmp(alias, agentMtpObj->alias, sizeof(alias)) == 0)
         {
            found = TRUE;
         }
         else
         {
            cmsObj_free((void **) &agentMtpObj);
         }
      }

      if (found == FALSE)
      {
         ret = CMSRET_OBJECT_NOT_FOUND;
         goto out;
      }

      /* update mtp->protocol before updating protocol object */
      if (cmsUtl_strcmp(agentMtpObj->protocol, protocol) != 0)
      {
         /* update case: if mtp->enable is true. Set it to false to shutdown
          * the protocol connection first. Then change the protocol and set
          * enable back to true
          */
         if (agentMtpObj->enable)
         {
            agentMtpObj->enable = FALSE;
            cmsObj_set(agentMtpObj, &iidStack);
            sleep(1);
         }

         /* remember old protocol so it can be reset */
         cmsUtl_strlcpy(oldProto, agentMtpObj->protocol, sizeof(oldProto));

         REPLACE_STRING_IF_NOT_EQUAL(agentMtpObj->protocol, protocol);
         cmsObj_set(agentMtpObj, &iidStack);
      }
   }
   else if (cmsUtl_strcmp(glbWebVar.uspAction, "new") == 0)
   {
      /* add new instance of agent MTP */
      ret = cmsObj_addInstance(MDMOID_DEV2_LOCALAGENT_MTP, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not create new agent MTP, ret=%d", ret);
         goto out;
      }

      /* get the instance of agent MTP */
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_MTP, &iidStack, 0, (void **) &agentMtpObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2LocalagentMtpObject, ret=%d", ret);
         goto out;
      }

      /* update mtp->protocol before updating protocol object */
      if (cmsUtl_strcmp(agentMtpObj->protocol, protocol) != 0)
      {
         /* new case: mtp->enable default is false. Set mtp->protocol directly */
         REPLACE_STRING_IF_NOT_EQUAL(agentMtpObj->protocol, protocol);
         cmsObj_set(agentMtpObj, &iidStack);
      }
   }

   if (cmsUtl_strcmp(protocol, MDMVS_STOMP) == 0)
   {
      if (IS_EMPTY_STRING(reference) || IS_EMPTY_STRING(destination))
      {
         cmsLog_error("empty reference or destination");
         ret = CMSRET_INVALID_ARGUMENTS;
         cmsObj_free((void **) &agentMtpObj);
         goto out;
      }

      /* get agent MTP STOMP */
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_MTP_STOMP,
         &iidStack, 0, (void **) &stompObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2LocalagentMtpStompObject, ret=%d", ret);
         cmsObj_free((void **) &agentMtpObj);
         goto out;
      }

      if (cmsUtl_strcmp(stompObj->reference, reference) ||
          cmsUtl_strcmp(stompObj->destination, destination))
      {
         REPLACE_STRING_IF_NOT_EQUAL(stompObj->reference, reference);
         REPLACE_STRING_IF_NOT_EQUAL(stompObj->destination, destination);

         ret = cmsObj_set(stompObj, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to set Dev2LocalagentMtpStompObject, ret=%d", ret);
            cmsObj_free((void **) &stompObj);
            cmsObj_free((void **) &agentMtpObj);
            goto out;
         }
      }

      cmsObj_free((void **) &stompObj);
   }
   else if (cmsUtl_strcmp(protocol, MDMVS_MQTT) == 0)
   {
      if (IS_EMPTY_STRING(mqttReference) ||
          IS_EMPTY_STRING(responseTopicConfigured) ||
          publishQoS < 0 || publishQoS > 2)
      {
         cmsLog_error("empty reference or responseTopic");
         ret = CMSRET_INVALID_ARGUMENTS;
         cmsObj_free((void **) &agentMtpObj);
         goto out;
      }

      /* get agent MTP MQTT */
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_MTP_MQTT, &iidStack, 0, (void **) &mqttObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2LocalagentMtpMqttObject, ret=%d", ret);
         cmsObj_free((void **) &agentMtpObj);
         goto out;
      }

      if (cmsUtl_strcmp(mqttObj->reference, mqttReference) ||
          cmsUtl_strcmp(mqttObj->responseTopicConfigured, responseTopicConfigured) ||
          (publishQoS != (int)mqttObj->publishQoS))
      {
         REPLACE_STRING_IF_NOT_EQUAL(mqttObj->reference, mqttReference);
         REPLACE_STRING_IF_NOT_EQUAL(mqttObj->responseTopicConfigured, responseTopicConfigured);
         mqttObj->publishQoS = (UINT32)publishQoS;

         ret = cmsObj_set(mqttObj, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to set Dev2LocalagentMtpMqttObject, ret=%d", ret);
            cmsObj_free((void **) &mqttObj);
            cmsObj_free((void **) &agentMtpObj);
            goto out;
         }
      }

      cmsObj_free((void **) &mqttObj);
   }
   else if (cmsUtl_strcmp(protocol, MDMVS_WEBSOCKET) == 0)
   {
      if (IS_EMPTY_STRING(wsPath) || wsPort < 1 || wsPort > 65535)
      {
         cmsLog_error("invalid websocket configuration");
         ret = CMSRET_INVALID_ARGUMENTS;
         cmsObj_free((void **) &agentMtpObj);
         goto out;
      }

      /* get agent MTP Websocket */
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_MTP_WEBSOCKET, &iidStack, 0,
                       (void **) &wsObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2LocalagentMtpWebsocketObject, ret=%d", ret);
         cmsObj_free((void **) &agentMtpObj);
         goto out;
      }

      if (cmsUtl_strcmp(wsObj->path, wsPath) ||
          (wsObj->enableEncryption != wsEnableEncryption) ||
          (wsPort != (int)wsObj->port))
      {
         REPLACE_STRING_IF_NOT_EQUAL(wsObj->path, wsPath);
         wsObj->enableEncryption = wsEnableEncryption;
         wsObj->port = (UINT32)wsPort;

         ret = cmsObj_set(wsObj, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to set Dev2LocalagentMtpWebsocketObject, ret=%d", ret);
            cmsObj_free((void **) &wsObj);
            cmsObj_free((void **) &agentMtpObj);
            goto out;
         }
      }

      cmsObj_free((void **) &wsObj);
   }
   else if (cmsUtl_strcmp(protocol, MDMVS_UDS) == 0)
   {
      if (IS_EMPTY_STRING(udsReference))
      {
         cmsLog_error("empty uds reference");
         ret = CMSRET_INVALID_ARGUMENTS;
         cmsObj_free((void **) &agentMtpObj);
         goto out;
      }

      /* get agent MTP UDS */
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_MTP_UDS, &iidStack, 0, (void **) &udsObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2LocalagentMtpUdsObject, ret=%d", ret);
         cmsObj_free((void **) &agentMtpObj);
         goto out;
      }

      if (cmsUtl_strcmp(udsObj->unixDomainSocketRef, udsReference))
      {
         REPLACE_STRING_IF_NOT_EQUAL(udsObj->unixDomainSocketRef, udsReference);

         ret = cmsObj_set(udsObj, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to set Dev2LocalagentMtpUdsObject, ret=%d", ret);
            cmsObj_free((void **) &udsObj);
            cmsObj_free((void **) &agentMtpObj);
            goto out;
         }
      }

      cmsObj_free((void **) &udsObj);
   }

   /* the default agentMtpObj->enableMDNS is true, but we do not support mDNS */
   agentMtpObj->enableMDNS = 0;
      
   /* fill in information into agent MTP */
   agentMtpObj->enable = enable;

   ret = cmsObj_set(agentMtpObj, &iidStack);

   cmsObj_free((void **) &agentMtpObj);

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to set Dev2LocalagentMtpObject, ret=%d", ret);

      /* remove agent MTP if action is new */
      if (cmsUtl_strcmp(glbWebVar.uspAction, "new") == 0)
      {
         if (cmsObj_deleteInstance(MDMOID_DEV2_LOCALAGENT_MTP, &iidStack) != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to remove Dev2LocalagentMtpObject");
         }
      }
   }

   /* check whether need to reset old protocol object */
   if (IS_EMPTY_STRING(oldProto) == FALSE)
   {
      /* just get the object and set it. rcl handler will do the reset */
      if (cmsUtl_strcmp(oldProto, MDMVS_STOMP) == 0)
      {
         if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_MTP_STOMP, &iidStack,
                        0, (void **) &stompObj) == CMSRET_SUCCESS)
         {
            cmsObj_set(stompObj, &iidStack);
            cmsObj_free((void **) &stompObj);
         }
      }
      else if (cmsUtl_strcmp(oldProto, MDMVS_MQTT) == 0)
      {
         if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_MTP_MQTT, &iidStack,
                        0, (void **) &mqttObj) == CMSRET_SUCCESS)
         {
            cmsObj_set(mqttObj, &iidStack);
            cmsObj_free((void **) &mqttObj);
         }
      }
      else if (cmsUtl_strcmp(oldProto, MDMVS_WEBSOCKET) == 0)
      {
         if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_MTP_WEBSOCKET, &iidStack,
                        0, (void **) &wsObj) == CMSRET_SUCCESS)
         {
            cmsObj_set(wsObj, &iidStack);
            cmsObj_free((void **) &wsObj);
         }
      }
      else if (cmsUtl_strcmp(oldProto, MDMVS_UDS) == 0)
      {
         if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_MTP_UDS, &iidStack,
                        0, (void **) &udsObj) == CMSRET_SUCCESS)
         {
            cmsObj_set(udsObj, &iidStack);
            cmsObj_free((void **) &udsObj);
         }
      }
   }

out:
   cmsLog_debug("done, ret=%d", ret);
   return ret;
}

/* cgiAgentMtpRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiAgentMtpRemove(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   UBOOL8 found = FALSE;
   Dev2LocalagentMtpObject *agentMtpObj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("Agent MTP Removal: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is 'remove' */
   if (strncmp(glbWebVar.uspAction, "remove", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, ",");
        pToken != NULL;
        pToken = strtok_new(NULL, ","))
   {
      INIT_INSTANCE_ID_STACK(&iidStack);
      found = FALSE;

      /* look for agentMtpObj matching with alias */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_MTP,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&agentMtpObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(pToken, agentMtpObj->alias) == 0)
         {
            /* remove agent MTP */
            ret = cmsObj_deleteInstance(MDMOID_DEV2_LOCALAGENT_MTP, &iidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to remove Dev2LocalagentMtpObject, ret=%d", ret);
            }

            found = TRUE;
         }

         /* free agent MTP */
         cmsObj_free((void **) &agentMtpObj);
      }
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

/* cgiCntrlConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCntrlConfig(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 enable = FALSE;
   unsigned int num = 0;
   char alias[BUFLEN_256]={0};
   char endpointID[BUFLEN_256]={0};
   char assignedRole[BUFLEN_1024]={0};
   char sessionMode[BUFLEN_16]={0};
   char info[BUFLEN_1024*2]={0};
   char *pToken = NULL;
   Dev2LocalagentControllerObject *cntrlObj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("Controller Configuraton: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is either 'apply' or 'new' */
   if (cmsUtl_strncmp(glbWebVar.uspAction, "apply", sizeof(glbWebVar.uspAction)) != 0 &&
       cmsUtl_strncmp(glbWebVar.uspAction, "new", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, "|");
        pToken != NULL;
        pToken = strtok_new(NULL, "|"))
   {
      switch (num)
      {
         // Enable Connection
         case 0:
            enable = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Alias
         case 1:
            cmsUtl_strlcpy(alias, pToken, sizeof(alias));
            break;
         // End Point ID
         case 2:
            cmsUtl_strlcpy(endpointID, pToken, sizeof(endpointID));
            break;
         // Assigned Role
         case 3:
            cmsUtl_strlcpy(assignedRole, pToken, sizeof(assignedRole));
            break;
         // Session Context Mode
         case 4:
            cmsUtl_strlcpy(sessionMode, pToken, sizeof(sessionMode));
            break;
         default:
            break;
      }

      num++;
   }

   INIT_INSTANCE_ID_STACK(&iidStack);

   if (cmsUtl_strcmp(glbWebVar.uspAction, "apply") == 0)
   {
      UBOOL8 found = FALSE;

      /* look for cntrlObj matching with alias */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLER,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&cntrlObj) == CMSRET_SUCCESS)
      {
         if (strncmp(alias, cntrlObj->alias, sizeof(alias)) == 0)
         {
            /* fill in information into controller */
            cntrlObj->enable = enable;
            REPLACE_STRING_IF_NOT_EQUAL(cntrlObj->endpointID, endpointID);
            REPLACE_STRING_IF_NOT_EQUAL(cntrlObj->assignedRole, assignedRole);
            found = TRUE;

            /* set controller object */
            ret = cmsObj_set(cntrlObj, &iidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to set Dev2LocalagentControllerObject, ret=%d", ret);
               /* free controller object */
               cmsObj_free((void **) &cntrlObj);
               return (ret);
            }

            Dev2LocalagentControllerE2esessionObject *sessionObj = NULL;
               
            /* get controller E2E session info */
            ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_E2ESESSION,
                             &iidStack,
                             0,
                             (void **) &sessionObj);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to get Dev2LocalagentControllerE2esessionObject, ret=%d", ret);
               /* free controller object */
               cmsObj_free((void **) &cntrlObj);
               return (ret);
            }

            REPLACE_STRING_IF_NOT_EQUAL(sessionObj->sessionMode, sessionMode);

            /* set get controller E2E session object */
            ret = cmsObj_set(sessionObj, &iidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to set Dev2LocalagentControllerE2esessionObject, ret=%d", ret);
            }

            /* free controller E2E session object */
            cmsObj_free((void **) &sessionObj);
         }

         /* free controller object */
         cmsObj_free((void **) &cntrlObj);
      }

      if (found == FALSE)
         ret = CMSRET_OBJECT_NOT_FOUND;
   }
   else if (cmsUtl_strcmp(glbWebVar.uspAction, "new") == 0)
   {
      /* add new instance of controller */
      ret = cmsObj_addInstance(MDMOID_DEV2_LOCALAGENT_CONTROLLER, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not create new controller, ret=%d", ret);
         return (ret);
      }

      /* get the instance of controller */
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER, &iidStack, 0, (void **) &cntrlObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2LocalagentControllerObject, ret=%d", ret);
         return (ret);
      }   

      /* fill in information into controller */
      cntrlObj->enable = enable;
      REPLACE_STRING_IF_NOT_EQUAL(cntrlObj->endpointID, endpointID);
      REPLACE_STRING_IF_NOT_EQUAL(cntrlObj->assignedRole, assignedRole);

      /* set controller object */
      ret = cmsObj_set(cntrlObj, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set Dev2LocalagentControllerObject, ret=%d", ret);
         /* remove controller object */
         ret = cmsObj_deleteInstance(MDMOID_DEV2_LOCALAGENT_CONTROLLER, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to remove Dev2LocalagentControllerObject, ret=%d", ret);
         }

         /* free controller object */
         cmsObj_free((void **) &cntrlObj);
         return (ret);
      }

      Dev2LocalagentControllerE2esessionObject *sessionObj = NULL;

      /* get controller E2E session info */
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_E2ESESSION,
                       &iidStack,
                       0,
                       (void **) &sessionObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2LocalagentControllerE2esessionObject, ret=%d", ret);
         /* free controller object */
         cmsObj_free((void **) &cntrlObj);
         return (ret);
      }

      REPLACE_STRING_IF_NOT_EQUAL(sessionObj->sessionMode, sessionMode);

      /* set get controller E2E session object */
      ret = cmsObj_set(sessionObj, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set Dev2LocalagentControllerE2esessionObject, ret=%d", ret);
      }

      /* free controller E2E session object */
      cmsObj_free((void **) &sessionObj);

      /* free controller object */
      cmsObj_free((void **) &cntrlObj);
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}


/* cgiCntrlRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCntrlRemove(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   UBOOL8 found = FALSE;
   Dev2LocalagentControllerObject *cntrlObj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("Controller Removal: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is 'remove' */
   if (strncmp(glbWebVar.uspAction, "remove", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, ",");
        pToken != NULL;
        pToken = strtok_new(NULL, ","))
   {
      INIT_INSTANCE_ID_STACK(&iidStack);
      found = FALSE;

      /* look for controller object matching with alias */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLER,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&cntrlObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(pToken, cntrlObj->alias) == 0)
         {
            /* remove stomp connection */
            ret = cmsObj_deleteInstance(MDMOID_DEV2_LOCALAGENT_CONTROLLER, &iidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to remove Dev2LocalagentControllerObject, ret=%d", ret);
            }

            found = TRUE;
         }

         /* free controller object */
         cmsObj_free((void **) &cntrlObj);
      }
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

/* cgiCntrlMtpConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCntrlMtpConfig(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 enable = FALSE;
   UBOOL8 found1 = FALSE, found2 = FALSE;
   unsigned int num = 0;
   char cntrlAlias[BUFLEN_256]={0};
   char mtpAlias[BUFLEN_256]={0};
   char protocol[BUFLEN_256]={0};
   char reference[BUFLEN_256]={0};
   char destination[BUFLEN_256]={0};
   char mqttReference[BUFLEN_256]={0};
   char mqttTopic[BUFLEN_256]={0};
   UBOOL8 publishRetainResponse=FALSE;
   UBOOL8 publishRetainNotify=FALSE;
   char wsHost[BUFLEN_256]={0};
   int wsPort = -1;
   char wsPath[BUFLEN_256]={0};
   UBOOL8 wsEnableEncryption=FALSE;
   int wsAlive = -1;
   char unixDomainSocketRef[BUFLEN_256]={0};
   char USPServiceRef[BUFLEN_256]={0};
   char oldProto[BUFLEN_16]={0};
   char info[BUFLEN_1024*3]={0};
   char *pToken = NULL;
   Dev2LocalagentControllerObject *cntrlObj = NULL;
   Dev2LocalagentControllerMtpObject *cntrlMtpObj = NULL;
   Dev2LocalagentControllerMtpStompObject *stompObj = NULL;
   Dev2LocalagentControllerMtpWebsocketObject *wsObj = NULL;
   Dev2LocalagentControllerMtpMqttObject *mqttObj = NULL;
   Dev2LocalagentControllerMtpUdsObject *udsObj = NULL;
   InstanceIdStack cntrlIidStack;
   InstanceIdStack cntrlMtpIidStack;

   cmsLog_debug("Controller MTP Configuraton: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is either 'apply' or 'new' */
   if (cmsUtl_strncmp(glbWebVar.uspAction, "apply", sizeof(glbWebVar.uspAction)) != 0 &&
       cmsUtl_strncmp(glbWebVar.uspAction, "new", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   /* info contains the following parameters:
    * Controller Alias, MTP Alias, MTP Enable, Protocol,
    * STOMP Reference, STOMP Destination */
   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, "|");
        pToken != NULL;
        pToken = strtok_new(NULL, "|"))
   {
      switch (num)
      {
         // Controller Alias
         case 0:
            cmsUtl_strlcpy(cntrlAlias, pToken, sizeof(cntrlAlias));
            break;
         // MTP Alias
         case 1:
            cmsUtl_strlcpy(mtpAlias, pToken, sizeof(mtpAlias));
            break;
         // Enable MTP
         case 2:
            enable = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Protocol
         case 3:
            cmsUtl_strlcpy(protocol, pToken, sizeof(protocol));
            break;
         // Reference
         case 4:
            cmsUtl_strlcpy(reference, pToken, sizeof(reference));
            break;
         // Destination
         case 5:
            cmsUtl_strlcpy(destination, pToken, sizeof(destination));
            break;
         // MQTT Reference
         case 6:
            cmsUtl_strlcpy(mqttReference, pToken, sizeof(mqttReference));
            break;
         // MQTT Topic
         case 7:
            cmsUtl_strlcpy(mqttTopic, pToken, sizeof(mqttTopic));
            break;
         // MQTT Publish Retain Response
         case 8:
            publishRetainResponse = (UBOOL8)strtoul(pToken, 0L, 10);
            break;
         // MQTT Publish Retain Notify
         case 9:
            publishRetainNotify = (UBOOL8)strtoul(pToken, 0L, 10);
            break;
         // Websocket Host
         case 10:
            cmsUtl_strlcpy(wsHost, pToken, sizeof(wsHost));
            break;
         // Websocket Port
         case 11:
            if (pToken[0] != '\0')
               wsPort = strtoul(pToken, 0L, 10);
            break;
         // Websocket Path
         case 12:
            cmsUtl_strlcpy(wsPath, pToken, sizeof(wsPath));
            break;
         // Websocket EnableEncryption
         case 13:
            wsEnableEncryption = (UBOOL8)strtoul(pToken, 0L, 10);
            break;
         // Websocket KeepAliveInterval
         case 14:
            if (pToken[0] != '\0')
               wsAlive = strtoul(pToken, 0L, 10);
            break;
         // UDS UnixDomainSocketRef
         case 15:
            cmsUtl_strlcpy(unixDomainSocketRef, pToken, sizeof(unixDomainSocketRef));
            break;
         // UDS USPServiceRef
         case 16:
            cmsUtl_strlcpy(USPServiceRef, pToken, sizeof(USPServiceRef));
            break;
         default:
            break;
      }

      num++;
   }

   cmsLog_debug("cntrlAlias <%s>, mtpAlias <%s>, enable <%d>, protocol <%s>, reference <%s>, destination <%s>",
      cntrlAlias, mtpAlias, enable, protocol, reference, destination);

   INIT_INSTANCE_ID_STACK(&cntrlIidStack);

   /* look for controller matching with alias */
   while (found1 == FALSE &&
          cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLER,
                              &cntrlIidStack, OGF_NO_VALUE_UPDATE,
                              (void **)&cntrlObj) == CMSRET_SUCCESS)
   {
      if (strncmp(cntrlAlias, cntrlObj->alias, sizeof(cntrlAlias)) == 0)
      {
         found1 = TRUE;
      }

      cmsObj_free((void **) &cntrlObj);
   }

   if (found1 == FALSE)
   {
      cmsLog_error("cannot find controller with alias<%s>", cntrlAlias);
      ret = CMSRET_OBJECT_NOT_FOUND;
      goto out;
   }

   if (cmsUtl_strcmp(glbWebVar.uspAction, "apply") == 0)
   {
      INIT_INSTANCE_ID_STACK(&cntrlMtpIidStack);

      /* look for controller matching with alias */
      while (found2 == FALSE &&
             cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP,
                         &cntrlIidStack, &cntrlMtpIidStack, OGF_NO_VALUE_UPDATE,
                          (void **)&cntrlMtpObj) == CMSRET_SUCCESS)
      {
         if (strncmp(mtpAlias, cntrlMtpObj->alias, sizeof(mtpAlias)) == 0)
         {
            found2 = TRUE;
         }
         else
         {
            cmsObj_free((void **) &cntrlMtpObj);
         }
      }

      if (found2 == FALSE)
      {
         cmsLog_error("cannot find and update controller<%s> mtp<%s>", cntrlAlias, mtpAlias);
         ret = CMSRET_OBJECT_NOT_FOUND;
         goto out;
      }

      /* update mtp->protocol before updating protocol object */
      if (cmsUtl_strcmp(cntrlMtpObj->protocol, protocol) != 0)
      {
         /* update case: if mtp->enable is true. Set it to false to shutdown
          * the protocol connection first. Then change the protocol and set
          * enable back to true
          */
         if (cntrlMtpObj->enable)
         {
            cntrlMtpObj->enable = FALSE;
            cmsObj_set(cntrlMtpObj, &cntrlMtpIidStack);
            sleep(1);
         }

         /* remember old protocol so it can be reset */
         cmsUtl_strlcpy(oldProto, cntrlMtpObj->protocol, sizeof(oldProto));

         REPLACE_STRING_IF_NOT_EQUAL(cntrlMtpObj->protocol, protocol);
         cmsObj_set(cntrlMtpObj, &cntrlMtpIidStack);
      }
   }
   else if (cmsUtl_strcmp(glbWebVar.uspAction, "new") == 0)
   {
      UBOOL8 isParameterInvalid = FALSE;

      if (cmsUtl_strcmp(protocol, MDMVS_STOMP) == 0)
      {
         if (IS_EMPTY_STRING(reference) || IS_EMPTY_STRING(destination))
         {
            cmsLog_error("Controller MTP STOMP is configured with invalid parameters");
            isParameterInvalid = TRUE;
         }
      }
      else if (cmsUtl_strcmp(protocol, MDMVS_MQTT) == 0)
      {
         if (IS_EMPTY_STRING(mqttReference) || IS_EMPTY_STRING(mqttTopic))
         {
            cmsLog_error("Controller MTP MQTT is configured with invalid parameters");
            isParameterInvalid = TRUE;
         }
      }
      else if (cmsUtl_strcmp(protocol, MDMVS_WEBSOCKET) == 0)
      {
         if (IS_EMPTY_STRING(wsHost) || IS_EMPTY_STRING(wsPath) ||
             wsPort < 1 || wsPort > 65535 || wsAlive < 1)
         {
            cmsLog_error("Controller MTP Websocket is configured with invalid parameters");
            isParameterInvalid = TRUE;
         }
      }
      else if (cmsUtl_strcmp(protocol, MDMVS_UDS) == 0)
      {
         if (IS_EMPTY_STRING(unixDomainSocketRef))
         {
            cmsLog_error("Controller MTP UDS is configured with invalid parameter");
            isParameterInvalid = TRUE;
         }
      }

      if (isParameterInvalid == TRUE)
      {
         ret = CMSRET_INVALID_PARAM_VALUE;
         goto out;
      }

      /* keep cntrlIidStack by copy it to cntrlMtpIidStack  */
      memcpy(&cntrlMtpIidStack, &cntrlIidStack, sizeof(InstanceIdStack));

      /* add new instance of controller MTP */
      ret = cmsObj_addInstance(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP, &cntrlMtpIidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Fail to add Dev2LocalagentControllerMtpObject, ret<%d>", ret);
         goto out;
      }

      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP, &cntrlMtpIidStack, 0, (void **) &cntrlMtpObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2LocalagentControllerMtpObject, ret<%d>", ret);
         goto out;
      }

      /* update mtp->protocol before updating protocol object */
      if (cmsUtl_strcmp(cntrlMtpObj->protocol, protocol) != 0)
      {
         /* new case: mtp->enable default is false. Set mtp->protocol directly */
         REPLACE_STRING_IF_NOT_EQUAL(cntrlMtpObj->protocol, protocol);
         cmsObj_set(cntrlMtpObj, &cntrlMtpIidStack);
      }
   }

   if (cmsUtl_strcmp(protocol, MDMVS_STOMP) == 0)
   {
      if (IS_EMPTY_STRING(reference) || IS_EMPTY_STRING(destination))
      {
         cmsLog_error("empty reference or destination");
         ret = CMSRET_INVALID_ARGUMENTS;
         cmsObj_free((void **) &cntrlMtpObj);
         goto out;
      }

      /* get controller MTP STOMP info */
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_STOMP,
                       &cntrlMtpIidStack,
                       0,
                       (void **) &stompObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2LocalagentControllerMtpStompObject, ret=%d", ret);
         cmsObj_free((void **) &cntrlMtpObj);
         goto out;
      }
      /* fill in information into controller MTP STOMP*/
      if (cmsUtl_strcmp(stompObj->reference, reference) ||
          cmsUtl_strcmp(stompObj->destination, destination))
      {
         REPLACE_STRING_IF_NOT_EQUAL(stompObj->reference, reference);
         REPLACE_STRING_IF_NOT_EQUAL(stompObj->destination, destination);

         ret = cmsObj_set(stompObj, &cntrlMtpIidStack);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to set Dev2LocalagentControllerMtpStompObject, ret=%d", ret);
         }
      }

      cmsObj_free((void **) &stompObj);

      if (ret != CMSRET_SUCCESS)
      {
         cmsObj_free((void **) &cntrlMtpObj);
         goto out;
      }
   }
   else if (cmsUtl_strcmp(protocol, MDMVS_MQTT) == 0)
   {
      if (IS_EMPTY_STRING(mqttReference) || IS_EMPTY_STRING(mqttTopic))
      {
         cmsLog_error("empty reference or topic");
         ret = CMSRET_INVALID_ARGUMENTS;
         cmsObj_free((void **) &cntrlMtpObj);
         goto out;
      }

      /* get controller MTP MQTT */
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_MQTT, &cntrlMtpIidStack, 0, (void **) &mqttObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2LocalagentControllerMtpMqttObject, ret=%d", ret);
         cmsObj_free((void **) &cntrlMtpObj);
         goto out;
      }

      if (cmsUtl_strcmp(mqttObj->reference, mqttReference) ||
          cmsUtl_strcmp(mqttObj->topic, mqttTopic) ||
          mqttObj->publishRetainResponse != publishRetainResponse ||
          mqttObj->publishRetainNotify != publishRetainNotify)
      {
         REPLACE_STRING_IF_NOT_EQUAL(mqttObj->reference, mqttReference);
         REPLACE_STRING_IF_NOT_EQUAL(mqttObj->topic, mqttTopic);
         mqttObj->publishRetainResponse = publishRetainResponse;
         mqttObj->publishRetainNotify = publishRetainNotify;

         ret = cmsObj_set(mqttObj, &cntrlMtpIidStack);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to set Dev2LocalagentControllerMtpMqttObject, ret=%d", ret);
         }
      }

      cmsObj_free((void **) &mqttObj);

      if (ret != CMSRET_SUCCESS)
      {
         cmsObj_free((void **) &cntrlMtpObj);
         goto out;
      }
   }
   else if (cmsUtl_strcmp(protocol, MDMVS_WEBSOCKET) == 0)
   {
      if (IS_EMPTY_STRING(wsHost) || IS_EMPTY_STRING(wsPath) ||
          wsPort < 1 || wsPort > 65535 || wsAlive < 1)
      {
         cmsLog_error("invalid websocket configuration");
         ret = CMSRET_INVALID_ARGUMENTS;
         cmsObj_free((void **) &cntrlMtpObj);
         goto out;
      }

      /* get controller MTP Websocket */
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_WEBSOCKET, &cntrlMtpIidStack, 0, (void **) &wsObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2LocalagentControllerMtpWebsocketObject, ret=%d", ret);
         cmsObj_free((void **) &cntrlMtpObj);
         goto out;
      }

      if (cmsUtl_strcmp(wsObj->host, wsHost) ||
          cmsUtl_strcmp(wsObj->path, wsPath) ||
          (wsObj->enableEncryption != wsEnableEncryption) ||
          (wsPort != (int)wsObj->port) ||
          (wsAlive != (int)wsObj->keepAliveInterval))
      {
         REPLACE_STRING_IF_NOT_EQUAL(wsObj->host, wsHost);
         REPLACE_STRING_IF_NOT_EQUAL(wsObj->path, wsPath);
         wsObj->enableEncryption = wsEnableEncryption;
         wsObj->port = (UINT32)wsPort;
         wsObj->keepAliveInterval = (UINT32)wsAlive;

         ret = cmsObj_set(wsObj, &cntrlMtpIidStack);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to set Dev2LocalagentControllerMtpWebsocketObject, ret=%d", ret);
         }
      }

      cmsObj_free((void **) &wsObj);

      if (ret != CMSRET_SUCCESS)
      {
         cmsObj_free((void **) &cntrlMtpObj);
         goto out;
      }
   }
   else if (cmsUtl_strcmp(protocol, MDMVS_UDS) == 0)
   {
      if (IS_EMPTY_STRING(unixDomainSocketRef))
      {
         cmsLog_error("empty uds reference");
         ret = CMSRET_INVALID_ARGUMENTS;
         cmsObj_free((void **) &cntrlMtpObj);
         goto out;
      }

      /* get controller MTP UDS */
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_UDS, &cntrlMtpIidStack, 0, (void **) &udsObj);

      if (cmsUtl_strcmp(udsObj->unixDomainSocketRef, unixDomainSocketRef))
      {
         REPLACE_STRING_IF_NOT_EQUAL(udsObj->unixDomainSocketRef, unixDomainSocketRef);

         ret = cmsObj_setFlags(udsObj, &cntrlMtpIidStack, OSF_NO_ACCESSPERM_CHECK);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to set Dev2LocalagentControllerMtpUdsObject, ret=%d", ret);
         }
      }

      cmsObj_free((void **) &udsObj);

      if (ret != CMSRET_SUCCESS)
      {
         cmsObj_free((void **) &cntrlMtpObj);
         goto out;
      }
   }

   /* fill in information into controller MTP */
   cntrlMtpObj->enable = enable;
   REPLACE_STRING_IF_NOT_EQUAL(cntrlMtpObj->protocol, protocol);

   ret = cmsObj_set(cntrlMtpObj, &cntrlMtpIidStack);

   cmsObj_free((void **) &cntrlMtpObj);

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to set Dev2LocalagentControllerMtpObject, ret=%d", ret);
      /* remove controller MTP if action is new */
      if (cmsUtl_strcmp(glbWebVar.uspAction, "new") == 0)
      {
         if (cmsObj_deleteInstance(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP, &cntrlMtpIidStack) != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to remove Dev2LocalagentControllerMtpObject");
         }
      }
   }

   /* check whether need to reset old protocol object */
   if (IS_EMPTY_STRING(oldProto) == FALSE)
   {
      /* just get the object and set it. rcl handler will do the reset */
      if (cmsUtl_strcmp(oldProto, MDMVS_STOMP) == 0)
      {
         if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_STOMP, &cntrlMtpIidStack,
                        0, (void **) &stompObj) == CMSRET_SUCCESS)
         {
            cmsObj_set(stompObj, &cntrlMtpIidStack);
            cmsObj_free((void **) &stompObj);
         }
      }
      else if (cmsUtl_strcmp(oldProto, MDMVS_MQTT) == 0)
      {
         if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_MQTT, &cntrlMtpIidStack,
                        0, (void **) &mqttObj) == CMSRET_SUCCESS)
         {
            cmsObj_set(mqttObj, &cntrlMtpIidStack);
            cmsObj_free((void **) &mqttObj);
         }
      }
      else if (cmsUtl_strcmp(oldProto, MDMVS_WEBSOCKET) == 0)
      {
         if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_WEBSOCKET, &cntrlMtpIidStack,
                        0, (void **) &wsObj) == CMSRET_SUCCESS)
         {
            cmsObj_set(wsObj, &cntrlMtpIidStack);
            cmsObj_free((void **) &wsObj);
         }
      }
      else if (cmsUtl_strcmp(oldProto, MDMVS_UDS) == 0)
      {
         if (cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_UDS, &cntrlMtpIidStack,
                        0, (void **) &udsObj) == CMSRET_SUCCESS)
         {
            cmsObj_set(udsObj, &cntrlMtpIidStack);
            cmsObj_free((void **) &udsObj);
         }
      }
   }

out:
   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

/* cgiCntrlMtpRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCntrlMtpRemove(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   char *pComma = NULL;
   UBOOL8 found1 = FALSE, found2 = FALSE;
   int last = 0;
   Dev2LocalagentControllerObject *cntrlObj = NULL;
   Dev2LocalagentControllerMtpObject *cntrlMtpObj = NULL;
   InstanceIdStack cntrlIidStack;
   InstanceIdStack cntrlMtpIidStack;

   cmsLog_debug("Controller MTP Removal: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is 'remove' */
   if (cmsUtl_strncmp(glbWebVar.uspAction, "remove", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   /* info has the following format
    * "<controller alias>,<mtp alias>|<controller alias>,<mtp alias>|...|" */
   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   /* remove the last '|' in info */
   last = strlen(info) - 1;
   if (last > 0 && info[last] == '|')
      info[last] = '\0';

   for (pToken = strtok_new(info, "|");
        pToken != NULL;
        pToken = strtok_new(NULL, "|"))
   {
      INIT_INSTANCE_ID_STACK(&cntrlIidStack);
      found1 = FALSE;

      /* pToken has "<controller alias>,<mtp alias>" */
      pComma = strchr(pToken, ',');
      if (pComma == NULL)
         continue;
      *pComma = '\0';

      cmsLog_debug("Controller Alias <%s>, MTP Alias <%s>", pToken, pComma+1);

      /* look for controller matching with alias */
      while (found1 == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLER,
                                 &cntrlIidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&cntrlObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(pToken, cntrlObj->alias) == 0)
         {
            INIT_INSTANCE_ID_STACK(&cntrlMtpIidStack);
            found2 = FALSE;
			 
            /* look for controller matching with alias */
            while (found2 == FALSE &&
                   cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP,
                                 &cntrlIidStack,
                                 &cntrlMtpIidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&cntrlMtpObj) == CMSRET_SUCCESS)
            {
               if (cmsUtl_strcmp(pComma+1, cntrlMtpObj->alias) == 0)
               {
                  /* remove controller MTP */
                  ret = cmsObj_deleteInstance
                     (MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP, &cntrlMtpIidStack);
                  if (ret != CMSRET_SUCCESS)
                  {
                     cmsLog_error("Failed to remove Dev2LocalagentControllerMtpObject, ret=%d", ret);
                  }

                  found2 = TRUE;			 
               }

               /* free controller MTP object */
               cmsObj_free((void **) &cntrlMtpObj);
            }

            found1 = TRUE;
         }

         /* free controller object */
         cmsObj_free((void **) &cntrlObj);
      }

      if (found1 == FALSE || found2 == FALSE)
      {
         ret = CMSRET_OBJECT_NOT_FOUND;
         break;
      }
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

#ifdef DMP_DEVICE2_STOMPCONN_1

/* cgiGetStompTable function is associated with uspGetStompTable variable
 * in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetStompTable
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   Dev2StompConnectionObject *stompObj = NULL;
   InstanceIdStack iidStack;
   char *p = varValue;
   char info[BUFLEN_1024]={0};

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_STOMP_CONNECTION,
                              &iidStack,
                              OGF_NORMAL_UPDATE,
                              (void **)&stompObj) == CMSRET_SUCCESS)
   {
      p += sprintf(p, "        <tr align='center'>\n");
      p += sprintf(p, "          <td>%s</td>\n", (stompObj->enable ? "Yes" : "No"));
      p += sprintf(p, "          <td>%s</td>\n", (stompObj->enableEncryption ? "Yes" : "No"));
      p += sprintf(p, "          <td>%s</td>\n", (stompObj->alias ? stompObj->alias : ""));
      p += sprintf(p, "          <td>%s</td>\n", (stompObj->virtualHost? stompObj->virtualHost : ""));
      p += sprintf(p, "          <td>%s</td>\n", (stompObj->host ? stompObj->host : ""));
      p += sprintf(p, "          <td>%d</td>\n", (stompObj->port ? stompObj->port : 0));
      p += sprintf(p, "          <td>%s</td>\n", (stompObj->username ? stompObj->username : ""));
      p += sprintf(p, "          <td style='display:none;'>%s</td>\n", (stompObj->password? stompObj->password : ""));
      p += sprintf(p, "          <td>%s</td>\n", (stompObj->status ? stompObj->status : ""));
      snprintf(info, BUFLEN_1024, "%s,%s,%s,%s,%s,%d,%s,%s",
               (stompObj->enable ? "Yes" : "No"),
               (stompObj->enableEncryption ? "Yes" : "No"),
               (stompObj->alias ? stompObj->alias : ""),
               (stompObj->virtualHost ? stompObj->virtualHost : ""),
               (stompObj->host ? stompObj->host : ""),
               (stompObj->port ? stompObj->port : 0),
               (stompObj->username ? stompObj->username : ""),
               (stompObj->password ? stompObj->password : ""));
      p += sprintf(p, "          <td><input type='button' onClick='editClick(\"%s\")' value='Edit'></td>\n",
                   info);
      p += sprintf(p, "          <td><input type='checkbox' name='rml' value='%s'></td>\n",
                   stompObj->alias);
      p += sprintf(p, "        </tr>\n");

      cmsObj_free((void **) &stompObj);
   }
}

/* cgiStompConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiStompConfig(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 enable = FALSE;
   UBOOL8 enableEncryption = FALSE;
   unsigned int port = 0, num = 0;
   char alias[BUFLEN_256]={0};
   char virtualHost[BUFLEN_256]={0};
   char host[BUFLEN_256]={0};
   char username[BUFLEN_256]={0};
   char password[BUFLEN_256]={0};
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   Dev2StompConnectionObject *stompObj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("Stomp Configuraton: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is either 'apply' or 'new' */
   if (cmsUtl_strncmp(glbWebVar.uspAction, "apply", sizeof(glbWebVar.uspAction)) != 0 &&
       cmsUtl_strncmp(glbWebVar.uspAction, "new", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, ",");
        pToken != NULL;
        pToken = strtok_new(NULL, ","))
   {
      switch (num)
      {
         // Enable Connection
         case 0:
            enable = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Enable Encryption
         case 1:
            enableEncryption = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Alias
         case 2:
            cmsUtl_strlcpy(alias, pToken, sizeof(alias));
            break;
         // Virtual Host
         case 3:
            cmsUtl_strlcpy(virtualHost, pToken, sizeof(virtualHost));
            break;
         // Host
         case 4:
            cmsUtl_strlcpy(host, pToken, sizeof(host));
            break;
         // Port
         case 5:
            port = (unsigned int)strtoul(pToken, 0L, 10);
            break;
         // Username
         case 6:
            cmsUtl_strlcpy(username, pToken, sizeof(username));
            break;
         // Password
         case 7:
            cmsUtl_strlcpy(password, pToken, sizeof(password));
            break;
         default:
            break;
      }

      num++;
   }

   INIT_INSTANCE_ID_STACK(&iidStack);

   if (cmsUtl_strcmp(glbWebVar.uspAction, "apply") == 0)
   {
      UBOOL8 found = FALSE;

      /* look for stompObj matching with alias */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_STOMP_CONNECTION,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&stompObj) == CMSRET_SUCCESS)
      {
         if (strncmp(alias, stompObj->alias, sizeof(alias)) == 0)
         {
            /* fill in information into stomp connection */
            stompObj->enable = enable;
            stompObj->enableEncryption = enableEncryption;
            REPLACE_STRING_IF_NOT_EQUAL(stompObj->virtualHost, virtualHost);
            REPLACE_STRING_IF_NOT_EQUAL(stompObj->host, host);
            stompObj->port = port;
            REPLACE_STRING_IF_NOT_EQUAL(stompObj->username, username);
            REPLACE_STRING_IF_NOT_EQUAL(stompObj->password, password);
            found = TRUE;

            /* set stomp connection */
            ret = cmsObj_set(stompObj, &iidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to set Dev2StompConnectionObject, ret=%d", ret);
            }
         }

         /* free stomp connection */
         cmsObj_free((void **) &stompObj);
      }

      if (found == FALSE)
         ret = CMSRET_OBJECT_NOT_FOUND;
   }
   else if (cmsUtl_strcmp(glbWebVar.uspAction, "new") == 0)
   {
      /* add new instance of stomp connection */
      ret = cmsObj_addInstance(MDMOID_DEV2_STOMP_CONNECTION, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not create new stomp connection, ret=%d", ret);
         return (ret);
      }

      /* get the instance of stomp connection */
      ret = cmsObj_get(MDMOID_DEV2_STOMP_CONNECTION, &iidStack, 0, (void **) &stompObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2StompConnectionObject, ret=%d", ret);
         return (ret);
      }   

      /* fill in information into stomp connection */
      stompObj->enable = enable;
      stompObj->enableEncryption = enableEncryption;
      REPLACE_STRING_IF_NOT_EQUAL(stompObj->virtualHost, virtualHost);
      REPLACE_STRING_IF_NOT_EQUAL(stompObj->host, host);
      stompObj->port = port;
      REPLACE_STRING_IF_NOT_EQUAL(stompObj->username, username);
      REPLACE_STRING_IF_NOT_EQUAL(stompObj->password, password);

      /* set stomp connection */
      ret = cmsObj_set(stompObj, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set Dev2StompConnectionObject, ret=%d", ret);
         /* remove stomp connection */
         ret = cmsObj_deleteInstance(MDMOID_DEV2_STOMP_CONNECTION, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to remove Dev2StompConnectionObject, ret=%d", ret);
         }
      }

      /* free stomp connection */
      cmsObj_free((void **) &stompObj);
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

/* cgiStompRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiStompRemove(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   UBOOL8 found = FALSE;
   Dev2StompConnectionObject *stompObj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("Stomp Removal: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is 'remove' */
   if (strncmp(glbWebVar.uspAction, "remove", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, ",");
        pToken != NULL;
        pToken = strtok_new(NULL, ","))
   {
      INIT_INSTANCE_ID_STACK(&iidStack);
      found = FALSE;

      /* look for stompObj matching with alias */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_STOMP_CONNECTION,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&stompObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(pToken, stompObj->alias) == 0)
         {
            /* remove stomp connection */
            ret = cmsObj_deleteInstance(MDMOID_DEV2_STOMP_CONNECTION, &iidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to remove Dev2StompConnectionObject, ret=%d", ret);
            }

            found = TRUE;
         }

         /* free stomp connection */
         cmsObj_free((void **) &stompObj);
      }
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

#endif   /* DMP_DEVICE2_STOMPCONN_1 */


#if defined(DMP_DEVICE2_UDSAGENT_1) || defined(DMP_DEVICE2_UDSCONTROLLER_1)
/* cgiGetUdsTable function is associated with uspGetUdsTable variable
 * in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetUdsTable
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   Dev2UnixDomainSocketsUDSObject *udsObj = NULL;
   InstanceIdStack iidStack;
   char *p = varValue;

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_UD_S,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&udsObj) == CMSRET_SUCCESS)
   {
      p += sprintf(p, "        <tr align='center'>\n");
      p += sprintf(p, "          <td>%s</td>\n", (udsObj->alias ? udsObj->alias : ""));
      p += sprintf(p, "          <td>%s</td>\n", (udsObj->mode ? udsObj->mode : ""));
      p += sprintf(p, "          <td>%s</td>\n", (udsObj->path ? udsObj->path : ""));
      p += sprintf(p, "        </tr>\n");

      cmsObj_free((void **) &udsObj);
   }
}

/* cgiGetUSPServiceTable function is associated with uspGetUSPServiceTable variable
 * in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetUSPServiceTable
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   DevUspServicesUspServiceObject *obj = NULL;
   InstanceIdStack iidStack;
   char *p = varValue;

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV_USP_SERVICES_USP_SERVICE,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&obj) == CMSRET_SUCCESS)
   {
      p += sprintf(p, "        <tr align='center'>\n");
      p += sprintf(p, "          <td>%s</td>\n", (obj->endpointID ? obj->endpointID : ""));
      p += sprintf(p, "          <td>%s</td>\n", (obj->protocol ? obj->protocol : ""));
      p += sprintf(p, "          <td>%s</td>\n", (obj->dataModelPaths ? obj->dataModelPaths : ""));
      p += sprintf(p, "          <td>%s</td>\n", (obj->deploymentUnitRef ? obj->deploymentUnitRef : ""));
      p += sprintf(p, "          <td>%s</td>\n", (obj->executionUnitRef ? obj->executionUnitRef : ""));
      p += sprintf(p, "          <td>%s</td>\n", (obj->hasController ? "Yes" : "No"));
      p += sprintf(p, "        </tr>\n");

      cmsObj_free((void **) &obj);
   }
}

/* cgiGetUdsRefFullPathList function is associated with
 * uspGetUdsRefFullPathList variable in WebVarTable[]
 * in cgi_main.c for *.cgi file, return UDS Ref in combo listbox
 */
void cgiGetUdsRefFullPathList
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   char *p = varValue;
   char *fullPath = NULL;
   MdmPathDescriptor pathDesc;
   Dev2UnixDomainSocketsUDSObject *obj = NULL;
   InstanceIdStack iidStack;

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_UD_S,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&obj) == CMSRET_SUCCESS)
   {
      memset(&pathDesc, 0, sizeof(MdmPathDescriptor));
      pathDesc.oid = MDMOID_UD_S;
      memcpy(&(pathDesc.iidStack), &iidStack, sizeof(InstanceIdStack));
      cmsMdm_pathDescriptorToFullPathNoEndDot(&pathDesc, &fullPath);

      p += sprintf(p, "                  <option value='%s'>%s</option>\n",
         (fullPath ? fullPath : ""),
         (obj->path ? obj->path : ""));

      /* free UDS full path */
      CMSMEM_FREE_BUF_AND_NULL_PTR(fullPath);

      /* free Dev2UnixDomainSocketsUDSObject */
      cmsObj_free((void **) &obj);
   }
}

/* cgiGetUspSrvRefFullPathList function is associated with
 * cgiGetUspSrvRefFullPathList variable in WebVarTable[]
 * in cgi_main.c for *.cgi file, return USPService Ref in combo listbox
 */
void cgiGetUspSrvRefFullPathList
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   char *p = varValue;
   char *fullPath = NULL;
   MdmPathDescriptor pathDesc;
   DevUspServicesUspServiceObject *obj = NULL;
   InstanceIdStack iidStack;

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV_USP_SERVICES_USP_SERVICE,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&obj) == CMSRET_SUCCESS)
   {
      memset(&pathDesc, 0, sizeof(MdmPathDescriptor));
      pathDesc.oid = MDMOID_DEV_USP_SERVICES_USP_SERVICE;
      memcpy(&(pathDesc.iidStack), &iidStack, sizeof(InstanceIdStack));
      cmsMdm_pathDescriptorToFullPathNoEndDot(&pathDesc, &fullPath);

      p += sprintf(p, "                  <option value='%s'>%s</option>\n",
         (fullPath ? fullPath : ""),
         (obj->dataModelPaths ? obj->dataModelPaths : ""));

      /* free USPService full path */
      CMSMEM_FREE_BUF_AND_NULL_PTR(fullPath);

      /* free DevUspServicesUspServiceObject */
      cmsObj_free((void **) &obj);
   }
}
#endif   /* DMP_DEVICE2_UDSAGENT_1 */


#ifdef DMP_DEVICE2_SUBSCRIPTIONS_1

/* cgiGetSubscriptionTable function is associated with uspGetSubscriptionTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetSubscriptionTable
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   Dev2LocalagentSubscriptionObject *subscriptionObj = NULL;
   InstanceIdStack iidStack;
   char *p = varValue;
   char cntrlAlias[BUFLEN_256]={0};
   char info[BUFLEN_1024]={0};

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_SUBSCRIPTION,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&subscriptionObj) == CMSRET_SUCCESS)
   {
      p += sprintf(p, "        <tr align='center'>\n");
      p += sprintf(p, "          <td>%s</td>\n", (subscriptionObj->enable ? "Yes" : "No"));
      p += sprintf(p, "          <td>%s</td>\n", (subscriptionObj->ID ? subscriptionObj->ID : ""));
      getAliasFromControllerFullPath(subscriptionObj->recipient, cntrlAlias, sizeof(cntrlAlias)-1);
      p += sprintf(p, "          <td>%s</td>\n", cntrlAlias);
      p += sprintf(p, "          <td>%s</td>\n", (subscriptionObj->referenceList ? subscriptionObj->referenceList : ""));
      p += sprintf(p, "          <td>%s</td>\n", (subscriptionObj->persistent ? "Yes" : "No"));
      p += sprintf(p, "          <td>%s</td>\n", (subscriptionObj->notifType? subscriptionObj->notifType : ""));
      p += sprintf(p, "          <td>%s</td>\n", (subscriptionObj->notifRetry ? "Yes" : "No"));
      p += sprintf(p, "          <td>%d</td>\n", (subscriptionObj->notifExpiration ? subscriptionObj->notifExpiration : 0));
      snprintf(info, BUFLEN_1024, "%s,%s,%s,%s,%s,%s,%d,%s,%s,%d",
               (subscriptionObj->enable ? "Yes" : "No"),
               (subscriptionObj->alias ? subscriptionObj->alias : ""),
               (subscriptionObj->ID ? subscriptionObj->ID : ""),
               cntrlAlias,
               (subscriptionObj->referenceList ? subscriptionObj->referenceList : ""),
               (subscriptionObj->persistent ? "Yes" : "No"),
               (subscriptionObj->timeToLive ? subscriptionObj->timeToLive : 0),
               (subscriptionObj->notifType ? subscriptionObj->notifType : ""),
               (subscriptionObj->notifRetry ? "Yes" : "No"),
               (subscriptionObj->notifExpiration ? subscriptionObj->notifExpiration : 0));
      p += sprintf(p, "          <td><input type='button' onClick='editClick(\"%s\")' value='Edit'></td>\n",
                   info);
      p += sprintf(p, "          <td><input type='checkbox' name='rml' value='%s'></td>\n",
                   subscriptionObj->alias);
      p += sprintf(p, "        </tr>\n");

      cmsObj_free((void **) &subscriptionObj);
   }
}

/* cgiSubscriptionConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiSubscriptionConfig(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 enable = FALSE;
   UBOOL8 persistent = FALSE;
   UBOOL8 notifRetry = FALSE;
   unsigned int timeToLive = 0;
   unsigned int notifExpiration = 0;
   unsigned int num = 0;
   char alias[BUFLEN_256]={0};
   char ID[BUFLEN_256]={0};
   char recipient[BUFLEN_256]={0};
   char referenceList[BUFLEN_1024]={0};
   char notifType[BUFLEN_256]={0};
   char info[BUFLEN_1024*2]={0};
   char *pToken = NULL;
   Dev2LocalagentSubscriptionObject *subscriptionObj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("Subscription Configuraton: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is either 'apply' or 'new' */
   if (cmsUtl_strncmp(glbWebVar.uspAction, "apply", sizeof(glbWebVar.uspAction)) != 0 &&
       cmsUtl_strncmp(glbWebVar.uspAction, "new", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, ",");
        pToken != NULL;
        pToken = strtok_new(NULL, ","))
   {
      switch (num)
      {
         // Enable Subscription
         case 0:
            enable = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Alias
         case 1:
            cmsUtl_strlcpy(alias, pToken, sizeof(alias));
            break;
         // ID
         case 2:
            cmsUtl_strlcpy(ID, pToken, sizeof(ID));
            break;
         // Recipient
         case 3:
            getControllerFullPathFromAlias(pToken, recipient, sizeof(recipient)-1);
            break;
         // Reference List
         case 4:
            cmsUtl_strlcpy(referenceList, pToken, sizeof(referenceList));
            break;
         // Persistent
         case 5:
            persistent = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Time To Live
         case 6:
            timeToLive = (unsigned int)strtoul(pToken, 0L, 10);
            break;
         // Notify Type
         case 7:
            cmsUtl_strlcpy(notifType, pToken, sizeof(notifType));
            break;
         // Notify Retry
         case 8:
            notifRetry = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Notify Expiration
         case 9:
            notifExpiration = (unsigned int)strtoul(pToken, 0L, 10);
            break;
         default:
            break;
      }

      num++;
   }

   INIT_INSTANCE_ID_STACK(&iidStack);

   if (cmsUtl_strcmp(glbWebVar.uspAction, "apply") == 0)
   {
      UBOOL8 found = FALSE;

      /* look for subscriptionObj matching with alias */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_SUBSCRIPTION,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&subscriptionObj) == CMSRET_SUCCESS)
      {
         if (strncmp(alias, subscriptionObj->alias, sizeof(alias)) == 0)
         {
            /* fill in information into subscription */
            subscriptionObj->enable = enable;
            REPLACE_STRING_IF_NOT_EQUAL(subscriptionObj->recipient, recipient);
            REPLACE_STRING_IF_NOT_EQUAL(subscriptionObj->referenceList, referenceList);
            subscriptionObj->persistent = persistent;
            subscriptionObj->timeToLive = timeToLive;
            REPLACE_STRING_IF_NOT_EQUAL(subscriptionObj->notifType, notifType);
            subscriptionObj->notifRetry = notifRetry;
            subscriptionObj->notifExpiration = notifExpiration;
            found = TRUE;

            /* set subscription */
            ret = cmsObj_setFlags(subscriptionObj, &iidStack, OSF_NO_ACCESSPERM_CHECK);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to set Dev2LocalagentSubscriptionObject, ret=%d", ret);
            }
         }

         /* free subscription */
         cmsObj_free((void **) &subscriptionObj);
      }

      if (found == FALSE)
         ret = CMSRET_OBJECT_NOT_FOUND;
   }
   else if (cmsUtl_strcmp(glbWebVar.uspAction, "new") == 0)
   {
      /* add new instance of subscription */
      ret = cmsObj_addInstance(MDMOID_DEV2_LOCALAGENT_SUBSCRIPTION, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not create new subscription, ret=%d", ret);
         return (ret);
      }

      /* get the instance of subscription */
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_SUBSCRIPTION,
                       &iidStack, 0, (void **) &subscriptionObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2LocalagentSubscriptionObject, ret=%d", ret);
         return (ret);
      }   

      /* fill in information into subscription */
      subscriptionObj->enable = enable;
      REPLACE_STRING_IF_NOT_EQUAL(subscriptionObj->ID, ID);
      REPLACE_STRING_IF_NOT_EQUAL(subscriptionObj->recipient, recipient);
      REPLACE_STRING_IF_NOT_EQUAL(subscriptionObj->referenceList, referenceList);
      subscriptionObj->persistent = persistent;
      subscriptionObj->timeToLive = timeToLive;
      REPLACE_STRING_IF_NOT_EQUAL(subscriptionObj->notifType, notifType);
      subscriptionObj->notifRetry = notifRetry;
      subscriptionObj->notifExpiration = notifExpiration;

      /* set subscription */
      ret = cmsObj_setFlags(subscriptionObj, &iidStack, OSF_NO_ACCESSPERM_CHECK);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set Dev2LocalagentSubscriptionObject, ret=%d", ret);
         /* remove subscription  */
         ret = cmsObj_deleteInstance(MDMOID_DEV2_LOCALAGENT_SUBSCRIPTION, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to remove Dev2LocalagentSubscriptionObject, ret=%d", ret);
         }
      }

      /* free subscription */
      cmsObj_free((void **) &subscriptionObj);
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

/* cgiSubscriptionRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiSubscriptionRemove(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   UBOOL8 found = FALSE;
   Dev2LocalagentSubscriptionObject *subscriptionObj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("Subscription Removal: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is 'remove' */
   if (strncmp(glbWebVar.uspAction, "remove", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, ",");
        pToken != NULL;
        pToken = strtok_new(NULL, ","))
   {
      INIT_INSTANCE_ID_STACK(&iidStack);
      found = FALSE;

      /* look for subscriptionObj matching with alias */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_SUBSCRIPTION,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&subscriptionObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(pToken, subscriptionObj->alias) == 0)
         {
            /* remove subscription */
            ret = cmsObj_deleteInstance(MDMOID_DEV2_LOCALAGENT_SUBSCRIPTION, &iidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to remove Dev2LocalagentSubscriptionObject, ret=%d", ret);
            }

            found = TRUE;
         }

         /* free subscription */
         cmsObj_free((void **) &subscriptionObj);
      }
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

#endif   /* DMP_DEVICE2_SUBSCRIPTIONS_1 */


#ifdef DMP_DEVICE2_CONTROLLERTRUST_1

/* cgiGetCntrlTrust function is associated with uspGetCntrlTrust variable
 * in WebVarTable[] in cgi_main.c for *.cgi file
 * return controller trust information in format below:
 * "<UntrustedRole>|<BannedRole>|<TOFUAllowed>|<TOFUInactivityTimer>"
 */
void cgiGetCntrlTrust
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   CmsRet ret = CMSRET_SUCCESS;
   Dev2LocalagentControllertrustObject *trustObj = NULL;
   InstanceIdStack iidStack;

   INIT_INSTANCE_ID_STACK(&iidStack);

   ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST, 
                    &iidStack, 0, (void *) &trustObj);

   if (ret == CMSRET_SUCCESS)
   {
      sprintf(varValue, "%s|%s|%d|%u",
              (trustObj->untrustedRole ? trustObj->untrustedRole : ""),
              (trustObj->bannedRole ? trustObj->bannedRole : ""),
              trustObj->TOFUAllowed,
              trustObj->TOFUInactivityTimer); 
   }
   else
   {
      cmsUtl_strcpy(varValue, "|||");
   }
   /* The trustObj is getting from "cmsObj_get(...)" that return a mdmObject with fixed size buffer,
    * however Coverity considers external sources like I/O as tainted by default and consider it as error.
    * Treat it as a false positive.
    */
   /* coverity[tainted_data][remediation] */
   cmsObj_free((void **) &trustObj);
}

/* cgiCntrlTrustConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCntrlTrustConfig(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 allow = FALSE;
   unsigned int inactivityTime = 0;
   unsigned int num = 0;
   char untrustedRole[BUFLEN_1024]={0};
   char bannedRole[BUFLEN_1024]={0};
   char info[BUFLEN_1024*3]={0};
   char *pToken = NULL;
   Dev2LocalagentControllertrustObject *trustObj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("Controller Trust Configuraton: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is either 'apply' */
   if (strncmp(glbWebVar.uspAction, "apply", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, "|");
        pToken != NULL;
        pToken = strtok_new(NULL, "|"))
   {
      switch (num)
      {
         // Untrusted Role
         case 0:
            cmsUtl_strlcpy(untrustedRole, pToken, sizeof(untrustedRole));
            break;
         // Banned Role
         case 1:
            cmsUtl_strlcpy(bannedRole, pToken, sizeof(bannedRole));
            break;
         // TOFUAllowed
         case 2:
            allow = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // TOFUInactivityTimer
         case 3:
            inactivityTime = (unsigned int)strtoul(pToken, 0L, 10);
            break;
         default:
            break;
      }

      num++;
   }

   INIT_INSTANCE_ID_STACK(&iidStack);

   ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST, 
                    &iidStack, 0, (void *) &trustObj);

   if (ret == CMSRET_SUCCESS)
   {
      /* fill in information into controller trust */
      /* The trustObj is getting from "cmsObj_get(...)" that return a mdmObject with fixed size buffer,
       * however Coverity considers external sources like I/O as tainted by default and consider it as error.
       * Treat it as a false positive.
       */
      /* coverity[tainted_data][remediation] */
      REPLACE_STRING_IF_NOT_EQUAL(trustObj->untrustedRole, untrustedRole);
      /* coverity[tainted_data][remediation] */      
      REPLACE_STRING_IF_NOT_EQUAL(trustObj->bannedRole, bannedRole);
      trustObj->TOFUAllowed = allow;
      trustObj->TOFUInactivityTimer = inactivityTime;

      /* set controller trust */
      /* coverity[tainted_data][remediation] */    
      ret = cmsObj_set(trustObj, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set Dev2LocalagentControllertrustObject, ret=%d", ret);
      }

      /* free controller trust */
      /* coverity[tainted_data][remediation] */      
      cmsObj_free((void **) &trustObj);
   }
   else
   {
      cmsLog_error("Failed to get Dev2LocalagentControllertrustObject, ret=%d", ret);
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

/* cgiGetCTRoleTable function is associated with uspGetCTRoleTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetCTRoleTable
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   Dev2LocalagentControllertrustRoleObject *roleObj = NULL;
   InstanceIdStack iidStack;
   char *p = varValue;
   char info[BUFLEN_1024]={0};

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&roleObj) == CMSRET_SUCCESS)
   {
      p += sprintf(p, "        <tr align='center'>\n");
      p += sprintf(p, "          <td>%s</td>\n", (roleObj->enable ? "Yes" : "No"));
      p += sprintf(p, "          <td>%s</td>\n", (roleObj->alias ? roleObj->alias : ""));
      p += sprintf(p, "          <td>%s</td>\n", (roleObj->name ? roleObj->name : ""));
      snprintf(info, BUFLEN_1024, "%s,%s,%s",
               (roleObj->enable ? "Yes" : "No"),
               (roleObj->alias ? roleObj->alias : ""),
               (roleObj->name ? roleObj->name : ""));
      p += sprintf(p, "          <td><input type='button' onClick='editClick(\"%s\")' value='Edit'></td>\n",
                   info);
      p += sprintf(p, "          <td><input type='checkbox' name='rml' value='%s'></td>\n", roleObj->alias);

      p += sprintf(p, "        </tr>\n");

      cmsObj_free((void **) &roleObj);
   }
}

/* cgiCTRoleConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCTRoleConfig(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 enable = FALSE, found = FALSE;
   unsigned int num = 0;
   char alias[BUFLEN_256]={0};
   char name[BUFLEN_256]={0};
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   Dev2LocalagentControllertrustRoleObject *roleObj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("Controller Trust Role Configuraton: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is either 'apply' or 'new' */
   if (cmsUtl_strncmp(glbWebVar.uspAction, "apply", sizeof(glbWebVar.uspAction)) != 0 &&
       cmsUtl_strncmp(glbWebVar.uspAction, "new", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, ",");
        pToken != NULL;
        pToken = strtok_new(NULL, ","))
   {
      switch (num)
      {
         // Enable Controller Trust Role
         case 0:
            enable = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Alias
         case 1:
            cmsUtl_strlcpy(alias, pToken, sizeof(alias));
            break;
         // Name
         case 2:
            cmsUtl_strlcpy(name, pToken, sizeof(name));
            break;
         default:
            break;
      }

      num++;
   }

   INIT_INSTANCE_ID_STACK(&iidStack);

   if (cmsUtl_strcmp(glbWebVar.uspAction, "apply") == 0)
   {
      /* look for roleObj matching with alias */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&roleObj) == CMSRET_SUCCESS)
      {
         if (strncmp(alias, roleObj->alias, sizeof(alias)) == 0)
         {
            /* fill in information into controller trust role */
            roleObj->enable = enable;
            found = TRUE;

            /* set controller trust role */
            ret = cmsObj_set(roleObj, &iidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to set Dev2LocalagentControllertrustRoleObject, ret=%d", ret);
            }
         }

         /* free controller trust role */
         cmsObj_free((void **) &roleObj);
      }

      if (found == FALSE)
         ret = CMSRET_OBJECT_NOT_FOUND;
   }
   else if (cmsUtl_strcmp(glbWebVar.uspAction, "new") == 0)
   {
      /* look for roleObj matching with name */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&roleObj) == CMSRET_SUCCESS)
      {
         if (strncmp(name, roleObj->name, sizeof(name)) == 0)
         {
            found = TRUE;
         }

         /* free controller trust role */
         cmsObj_free((void **) &roleObj);
      }

      /* return error if name is not unique */
      if (found == TRUE)
      {
         cmsLog_error("Role name <%s> is already present. It has to be unique.", name);
         return CMSRET_INVALID_ARGUMENTS;
      }

      INIT_INSTANCE_ID_STACK(&iidStack);

      /* add new instance of controller trust role */
      ret = cmsObj_addInstance(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not create new controller trust role, ret=%d", ret);
         return (ret);
      }

      /* get the instance of controller trust role */
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE,
                       &iidStack, 0, (void **) &roleObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2LocalagentControllertrustRoleObject, ret=%d", ret);
         return (ret);
      }   

      /* fill in information into controller trust role */
      roleObj->enable = enable;
      REPLACE_STRING_IF_NOT_EQUAL(roleObj->name, name);

      /* set controller trust role */
      ret = cmsObj_set(roleObj, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set Dev2LocalagentControllertrustRoleObject, ret=%d", ret);
         /* remove controller trust role  */
         ret = cmsObj_deleteInstance(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to remove Dev2LocalagentControllertrustRoleObject, ret=%d", ret);
         }
      }

      /* free controller trust role */
      cmsObj_free((void **) &roleObj);
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

/* cgiCTRoleRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCTRoleRemove(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   UBOOL8 found = FALSE;
   Dev2LocalagentControllertrustRoleObject *roleObj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("Controller Trust Role Removal: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is 'remove' */
   if (strncmp(glbWebVar.uspAction, "remove", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, ",");
        pToken != NULL;
        pToken = strtok_new(NULL, ","))
   {
      INIT_INSTANCE_ID_STACK(&iidStack);
      found = FALSE;

      /* look for roleObj matching with alias */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&roleObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(pToken, roleObj->alias) == 0)
         {
            /* remove controller trust role */
            ret = cmsObj_deleteInstance(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE, &iidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to remove Dev2LocalagentControllertrustRoleObject, ret=%d", ret);
            }

            found = TRUE;
         }

         /* free controller trust role */
         cmsObj_free((void **) &roleObj);
      }
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

/* cgiGetRoleAliasList function is associated with uspGetRoleAliasList 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 * return controller aliases in combo listbox
 */
void cgiGetRoleAliasList
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   Dev2LocalagentControllertrustRoleObject *roleObj = NULL;
   InstanceIdStack iidStack;
   char *p = varValue;

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&roleObj) == CMSRET_SUCCESS)
   {
      p += sprintf(p, "                  <option value='%s'>%s</option>\n",
         (roleObj->alias ? roleObj->alias : ""),
         (roleObj->alias ? roleObj->alias : ""));

      cmsObj_free((void **) &roleObj);
   }
}

/* cgiGetRoleNameList function is associated with uspGetRoleNameList 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 * return controller aliases in combo listbox
 */
void cgiGetRoleNameList
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   Dev2LocalagentControllertrustRoleObject *roleObj = NULL;
   InstanceIdStack iidStack;
   char *p = varValue;

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&roleObj) == CMSRET_SUCCESS)
   {
      p += sprintf(p, "                  <option value='%s'>%s</option>\n",
         (roleObj->name ? roleObj->name : ""),
         (roleObj->name ? roleObj->name : ""));

      cmsObj_free((void **) &roleObj);
   }
}

/* cgiGetCTRPermissionTable function is associated with
 * uspGetCTRPermissionTable variable in WebVarTable[] in cgi_main.c
 * return rows of controller MTP in table
 */
void cgiGetCTRPermissionTable
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   char *p = varValue;
   char info[BUFLEN_1024*2]={0};
   Dev2LocalagentControllertrustRoleObject *roleObj = NULL;
   Dev2LocalagentControllertrustRolePermissionObject *permissionObj = NULL;
   InstanceIdStack roleIidStack;
   InstanceIdStack permissionIidStack;

   INIT_INSTANCE_ID_STACK(&roleIidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE,
                              &roleIidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&roleObj) == CMSRET_SUCCESS)
   {
      INIT_INSTANCE_ID_STACK(&permissionIidStack);

      while (cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE_PERMISSION,
                                          &roleIidStack,
                                          &permissionIidStack,
                                          OGF_NO_VALUE_UPDATE,
                                          (void **)&permissionObj) == CMSRET_SUCCESS)
      {
         p += sprintf(p, "        <tr align='center'>\n");
         p += sprintf(p, "          <td>%s</td>\n", (roleObj->name ? roleObj->name : ""));
         p += sprintf(p, "          <td>%s</td>\n", (permissionObj->alias ? permissionObj->alias : ""));
         p += sprintf(p, "          <td>%s</td>\n", (permissionObj->enable ? "Yes" : "No"));
         p += sprintf(p, "          <td>%d</td>\n", permissionObj->order);
         p += sprintf(p, "          <td>%s</td>\n", (permissionObj->targets ? permissionObj->targets : ""));
         p += sprintf(p, "          <td>%s</td>\n", (permissionObj->param ? permissionObj->param : ""));
         p += sprintf(p, "          <td>%s</td>\n", (permissionObj->obj ? permissionObj->obj : ""));
         p += sprintf(p, "          <td>%s</td>\n", (permissionObj->instantiatedObj ? permissionObj->instantiatedObj : ""));
         p += sprintf(p, "          <td>%s</td>\n", (permissionObj->commandEvent ? permissionObj->commandEvent : ""));

         snprintf(info, sizeof(info), "%s|%s|%s|%d|%s|%s|%s|%s|%s",
                  (roleObj->name ? roleObj->name : ""),
                  (permissionObj->alias ? permissionObj->alias : ""),
                  (permissionObj->enable ? "Yes" : "No"),
                  permissionObj->order,
                  (permissionObj->targets ? permissionObj->targets : ""),
                  (permissionObj->param ? permissionObj->param : ""),
                  (permissionObj->obj ? permissionObj->obj : ""),
                  (permissionObj->instantiatedObj ? permissionObj->instantiatedObj : ""),
                  (permissionObj->commandEvent ? permissionObj->commandEvent : ""));

         p += sprintf(p, "          <td><input type='button' onClick='editClick(\"%s\")' value='Edit'></td>\n",
                      info);
         p += sprintf(p, "          <td><input type='checkbox' name='rml' value='%s,%s'></td>\n",
                      roleObj->alias, permissionObj->alias);
         p += sprintf(p, "        </tr>\n");

         cmsObj_free((void **) &permissionObj);
      }

      cmsObj_free((void **) &roleObj);
   }
}

/* cgiCTRPermissionConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCTRPermissionConfig(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 enable = FALSE;
   UBOOL8 found1 = FALSE, found2 = FALSE;
   unsigned int num = 0, order = 0;
   char roleName[BUFLEN_256]={0};
   char permissionAlias[BUFLEN_256]={0};
   char targets[BUFLEN_256*4]={0};
   char param[BUFLEN_16]={0};
   char obj[BUFLEN_16]={0};
   char instantiatedObj[BUFLEN_16]={0};
   char commandEvent[BUFLEN_16]={0};
   char info[BUFLEN_1024*2]={0};
   char *pToken = NULL;
   Dev2LocalagentControllertrustRoleObject *roleObj = NULL;
   Dev2LocalagentControllertrustRolePermissionObject *permissionObj = NULL;
   InstanceIdStack roleIidStack;
   InstanceIdStack permissionIidStack;

   cmsLog_debug("Controller Trust Role Permission Configuraton: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is either 'apply' or 'new' */
   if (cmsUtl_strncmp(glbWebVar.uspAction, "apply", sizeof(glbWebVar.uspAction)) != 0 &&
       cmsUtl_strncmp(glbWebVar.uspAction, "new", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   /* info contains the following parameters:
    * Role Name, Permission Alias, Permission Enable, Enable, Order
    * Targets, Param, Obj, Instantiated Obj, Command Event */
   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, "|");
        pToken != NULL;
        pToken = strtok_new(NULL, "|"))
   {
      switch (num)
      {
         // Role Name
         case 0:
            cmsUtl_strlcpy(roleName, pToken, sizeof(roleName));
            break;
         // Permission Alias
         case 1:
            cmsUtl_strlcpy(permissionAlias, pToken, sizeof(permissionAlias));
            break;
         // Enable Permission
         case 2:
            enable = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Order
         case 3:
            order = (unsigned int) strtoul(pToken, 0L, 10);
            break;
         // Targets
         case 4:
            cmsUtl_strlcpy(targets, pToken, sizeof(targets));
            break;
         // Param
         case 5:
            cmsUtl_strlcpy(param, pToken, sizeof(param));
            break;
         // Obj
         case 6:
            cmsUtl_strlcpy(obj, pToken, sizeof(obj));
            break;
         // Instantiated Obj
         case 7:
            cmsUtl_strlcpy(instantiatedObj, pToken, sizeof(instantiatedObj));
            break;
         // Command Event
         case 8:
            cmsUtl_strlcpy(commandEvent, pToken, sizeof(commandEvent));
            commandEvent[sizeof(commandEvent)-1] = '\0';
            break;
         default:
            break;
      }

      num++;
   }

   cmsLog_debug("roleName <%s>, permissionAlias <%s>, enable <%d>, order <%d>, targets <%s>, param <%s>, obj <%s>, instantiatedObj <%s>, commandEvent <%s>",
      roleName, permissionAlias, enable, order, targets, param, obj, instantiatedObj, commandEvent);

   INIT_INSTANCE_ID_STACK(&roleIidStack);

   if (cmsUtl_strcmp(glbWebVar.uspAction, "apply") == 0)
   {
      /* look for role matching with name */
      while (found1 == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE,
                                 &roleIidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&roleObj) == CMSRET_SUCCESS)
      {
         if (strncmp(roleName, roleObj->name, sizeof(roleName)) == 0)
         {
            INIT_INSTANCE_ID_STACK(&permissionIidStack);
            found1 = TRUE;
			 
            /* look for permission matching with alias */
            while (found2 == FALSE &&
                   cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE_PERMISSION,
                                 &roleIidStack,
                                 &permissionIidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&permissionObj) == CMSRET_SUCCESS)
            {
               if (strncmp(permissionAlias, permissionObj->alias, sizeof(permissionAlias)) == 0)
               {
                  found2 = TRUE;

                  /* fill in information into permission */
                  permissionObj->enable = enable;
                  permissionObj->order = order;
                  REPLACE_STRING_IF_NOT_EQUAL(permissionObj->targets, targets);
                  REPLACE_STRING_IF_NOT_EQUAL(permissionObj->param, param);
                  REPLACE_STRING_IF_NOT_EQUAL(permissionObj->targets, targets);
                  REPLACE_STRING_IF_NOT_EQUAL(permissionObj->obj, obj);
                  REPLACE_STRING_IF_NOT_EQUAL(permissionObj->instantiatedObj, instantiatedObj);
                  REPLACE_STRING_IF_NOT_EQUAL(permissionObj->commandEvent, commandEvent);

                  /* set role permission */
                  ret = cmsObj_set(permissionObj, &permissionIidStack);
                  if (ret != CMSRET_SUCCESS)
                  {
                     cmsLog_error("Failed to set Dev2LocalagentControllertrustRolePermissionObject, ret=%d", ret);
                  }
               }

               /* free role permission */
               cmsObj_free((void **) &permissionObj);
            }
         }

         /* free role */
         cmsObj_free((void **) &roleObj);
      }

      if (found1 == FALSE || found2 == FALSE)
         ret = CMSRET_OBJECT_NOT_FOUND;
   }
   else if (cmsUtl_strcmp(glbWebVar.uspAction, "new") == 0)
   {
      /* look for role matching with name */
      while (found1 == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE,
                                 &roleIidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&roleObj) == CMSRET_SUCCESS)
      {
         if (strncmp(roleName, roleObj->name, sizeof(roleName)) == 0)
         {
            /* keep roleIidStack by copy it to permissionIidStack  */
            memcpy(&permissionIidStack, &roleIidStack, sizeof(InstanceIdStack));
            found1 = TRUE;

            /* add new instance of role permission */
            ret = cmsObj_addInstance(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE_PERMISSION, &permissionIidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Could not create new Dev2LocalagentControllertrustRolePermissionObject, ret=%d", ret);
               /* free role */
               cmsObj_free((void **) &roleObj);
               return ret;
            }

            /* get the instance of role permission */
            ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE_PERMISSION,
                             &permissionIidStack, 0,
                             (void **) &permissionObj);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to get Dev2LocalagentControllertrustRolePermissionObject, ret=%d", ret);
               /* free role */
               cmsObj_free((void **) &roleObj);
               return ret;
            }   

            /* fill in information into role permission */
            permissionObj->enable = enable;
            permissionObj->order = order;
            REPLACE_STRING_IF_NOT_EQUAL(permissionObj->targets, targets);
            REPLACE_STRING_IF_NOT_EQUAL(permissionObj->param, param);
            REPLACE_STRING_IF_NOT_EQUAL(permissionObj->targets, targets);
            REPLACE_STRING_IF_NOT_EQUAL(permissionObj->obj, obj);
            REPLACE_STRING_IF_NOT_EQUAL(permissionObj->instantiatedObj, instantiatedObj);
            REPLACE_STRING_IF_NOT_EQUAL(permissionObj->commandEvent, commandEvent);

            /* set role permission */
            ret = cmsObj_set(permissionObj, &permissionIidStack);

            /* free role permission */
            cmsObj_free((void **) &permissionObj);

            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to set Dev2LocalagentControllertrustRolePermissionObject, ret=%d", ret);
               /* remove role permission */
               ret = cmsObj_deleteInstance(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE_PERMISSION,
                                           &permissionIidStack);
               if (ret != CMSRET_SUCCESS)
               {
                  cmsLog_error("Failed to remove Dev2LocalagentControllertrustRolePermissionObject, ret=%d", ret);
               }
            }
         }

         /* free role */
         cmsObj_free((void **) &roleObj);
      }

      if (found1 == FALSE)
         ret = CMSRET_OBJECT_NOT_FOUND;
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

/* cgiCTRPermissionRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCTRPermissionRemove(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   char *pComma = NULL;
   UBOOL8 found1 = FALSE, found2 = FALSE;
   int last = 0;
   Dev2LocalagentControllertrustRoleObject *roleObj = NULL;
   Dev2LocalagentControllertrustRolePermissionObject *permissionObj = NULL;
   InstanceIdStack roleIidStack;
   InstanceIdStack permissionIidStack;

   cmsLog_debug("Controller MTP Removal: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is 'remove' */
   if (strncmp(glbWebVar.uspAction, "remove", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   /* info has the following format
    * "<role alias>,<permission alias>|<role alias>,<permission alias>|...|" */
   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   /* remove the last '|' in info */
   last = strlen(info) - 1;
   if (last > 0 && info[last] == '|')
      info[last] = '\0';

   for (pToken = strtok_new(info, "|");
        pToken != NULL;
        pToken = strtok_new(NULL, "|"))
   {
      INIT_INSTANCE_ID_STACK(&roleIidStack);
      found1 = FALSE;

      /* pToken has "<role alias>,<permission alias>" */
      pComma = strchr(pToken, ',');
      if (pComma == NULL)
         continue;
      *pComma = '\0';

      cmsLog_debug("Role Alias <%s>, Permission Alias <%s>", pToken, pComma+1);

      /* look for role matching with alias */
      while (found1 == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE,
                                 &roleIidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&roleObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(pToken, roleObj->alias) == 0)
         {
            INIT_INSTANCE_ID_STACK(&permissionIidStack);
            found2 = FALSE;
			 
            /* look for permission matching with alias */
            while (found2 == FALSE &&
                   cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE_PERMISSION,
                                 &roleIidStack,
                                 &permissionIidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&permissionObj) == CMSRET_SUCCESS)
            {
               if (cmsUtl_strcmp(pComma+1, permissionObj->alias) == 0)
               {
                  /* remove permission */
                  ret = cmsObj_deleteInstance
                     (MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE_PERMISSION,
                      &permissionIidStack);
                  if (ret != CMSRET_SUCCESS)
                  {
                     cmsLog_error("Failed to remove Dev2LocalagentControllertrustRolePermissionObject, ret=%d", ret);
                  }

                  found2 = TRUE;			 
               }

               /* free permission object */
               cmsObj_free((void **) &permissionObj);
            }

            found1 = TRUE;
         }

         /* free role object */
         cmsObj_free((void **) &roleObj);
      }

      if (found1 == FALSE || found2 == FALSE)
      {
         ret = CMSRET_OBJECT_NOT_FOUND;
         break;
      }
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

#ifdef DMP_DEVICE2_CHALLENGE_1

static CmsRet getRoleFullPathFromName
   (const char *name, char *fullPath, int len)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 found = FALSE;
   Dev2LocalagentControllertrustRoleObject *roleObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

   if (name == NULL || name[0] == '\0')
      return CMSRET_INVALID_ARGUMENTS;

   /* look for roleObj matching with name */

   while (found == FALSE &&
          cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&roleObj) == CMSRET_SUCCESS)
   {
      if (cmsUtl_strcmp(name, roleObj->name) == 0)
      {
         char *pPath = NULL;
         MdmPathDescriptor pathDesc;

         found = TRUE;
         memset(&pathDesc, 0, sizeof(MdmPathDescriptor));
         pathDesc.oid = MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE;
         memcpy(&(pathDesc.iidStack), &iidStack, sizeof(InstanceIdStack));
         cmsMdm_pathDescriptorToFullPathNoEndDot(&pathDesc, &pPath);
         cmsUtl_strlcpy(fullPath, pPath, len);
         CMSMEM_FREE_BUF_AND_NULL_PTR(pPath);         
      }

      /* free role object */
      cmsObj_free((void **) &roleObj);
   }

   if (found == FALSE)
      ret = CMSRET_OBJECT_NOT_FOUND;

   return ret;
}

static CmsRet getNameFromRoleFullPath
   (const char *fullPath, char *name, int len)
{
   CmsRet ret = CMSRET_SUCCESS;
   char buffer[BUFLEN_256]={0};
   char *p = NULL;
   MdmPathDescriptor pathDesc;
   Dev2LocalagentControllertrustRoleObject *roleObj = NULL;

   if (fullPath == NULL || fullPath[0] == '\0')
      return CMSRET_INVALID_ARGUMENTS;

   /* Only get the first role full path */
   cmsUtl_strlcpy(buffer, fullPath, sizeof(buffer));
   p = strchr(buffer, ',');
   if (p != NULL)
      *p = '\0';

   memset(&pathDesc, 0, sizeof(MdmPathDescriptor));

   ret = cmsMdm_fullPathToPathDescriptor(buffer, &pathDesc);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s, ret=%d", buffer, ret);
      return ret;
   }

   ret = cmsObj_get(pathDesc.oid,
                    &(pathDesc.iidStack),
                    OGF_NO_VALUE_UPDATE,
                    (void **)&roleObj);

   if (ret == CMSRET_SUCCESS)
   {
      cmsUtl_strlcpy(name, roleObj->name, len);

      /* free role object */
      cmsObj_free((void **) &roleObj);
   }

   return ret;
}

/* cgiGetCTChallengeTable function is associated with uspGetCTChallengeTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetCTChallengeTable
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   Dev2LocalagentControllertrustChallengeObject *challengeObj = NULL;
   InstanceIdStack iidStack;
   char *p = varValue;
   char roleName[BUFLEN_256]={0};
   char info[BUFLEN_1024*2]={0};

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_CHALLENGE,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&challengeObj) == CMSRET_SUCCESS)
   {
      p += sprintf(p, "        <tr align='center'>\n");
      p += sprintf(p, "          <td>%s</td>\n", (challengeObj->enable ? "Yes" : "No"));
      p += sprintf(p, "          <td>%s</td>\n", (challengeObj->alias ? challengeObj->alias : ""));
      p += sprintf(p, "          <td>%s</td>\n", (challengeObj->description ? challengeObj->description : ""));
      p += sprintf(p, "          <td>%s</td>\n", (challengeObj->role ? challengeObj->role : ""));
      p += sprintf(p, "          <td>%s</td>\n", (challengeObj->type ? challengeObj->type : ""));
      p += sprintf(p, "          <td>%s</td>\n", (challengeObj->valueType ? challengeObj->valueType : ""));
      p += sprintf(p, "          <td>%s</td>\n", (challengeObj->instruction ? challengeObj->instruction : ""));
      p += sprintf(p, "          <td>%s</td>\n", (challengeObj->instructionType ? challengeObj->instructionType : ""));
      p += sprintf(p, "          <td>%d</td>\n", (challengeObj->retries ? challengeObj->retries : 0));
      p += sprintf(p, "          <td>%d</td>\n", (challengeObj->lockoutPeriod ? challengeObj->lockoutPeriod : 0));

      getNameFromRoleFullPath(challengeObj->role, roleName, sizeof(roleName)-1);

      snprintf(info, BUFLEN_1024*2, "%s|%s|%s|%s|%s|%s|%s|%s|%s|%d|%d",
               (challengeObj->enable ? "Yes" : "No"),
               (challengeObj->alias ? challengeObj->alias : ""),
               (challengeObj->description ? challengeObj->description : ""),
               roleName,
               (challengeObj->type ? challengeObj->type : ""),
               (challengeObj->value ? challengeObj->value : ""),
               (challengeObj->valueType ? challengeObj->valueType : ""),
               (challengeObj->instruction ? challengeObj->instruction : ""),
               (challengeObj->instructionType ? challengeObj->instructionType : ""),
               challengeObj->retries,
               challengeObj->lockoutPeriod);
      p += sprintf(p, "          <td><input type='button' onClick='editClick(\"%s\")' value='Edit'></td>\n",
                   info);
      p += sprintf(p, "          <td><input type='checkbox' name='rml' value='%s'></td>\n",
                   challengeObj->alias);
      p += sprintf(p, "        </tr>\n");

      cmsObj_free((void **) &challengeObj);
   }
}

/* cgiCTChallengeConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCTChallengeConfig(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 enable = FALSE, found = FALSE;
   unsigned int num = 0;
   unsigned int retries = 0;
   int lockoutPeriod = 0;
   char alias[BUFLEN_256]={0};
   char description[BUFLEN_256]={0};
   char role[BUFLEN_256]={0};
   char type[BUFLEN_32]={0};
   char value[BUFLEN_128]={0};
   char valueType[BUFLEN_32]={0};
   char instruction[BUFLEN_128]={0};
   char instructionType[BUFLEN_32]={0};
   char info[BUFLEN_1024*2]={0};
   char *pToken = NULL;
   Dev2LocalagentControllertrustChallengeObject *challengeObj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("Controller Trust Challenge Configuraton: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is either 'apply' or 'new' */
   if (cmsUtl_strncmp(glbWebVar.uspAction, "apply", sizeof(glbWebVar.uspAction)) != 0 &&
       cmsUtl_strncmp(glbWebVar.uspAction, "new", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, "|");
        pToken != NULL;
        pToken = strtok_new(NULL, "|"))
   {
      switch (num)
      {
         // Enable Controller Trust Challenge
         case 0:
            enable = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Alias
         case 1:
            cmsUtl_strlcpy(alias, pToken, sizeof(alias));
            break;
         // Description
         case 2:
            cmsUtl_strlcpy(description, pToken, sizeof(description));
            break;
         // Role
         case 3:
            getRoleFullPathFromName(pToken, role, sizeof(role)-1);
            break;
         // Type
         case 4:
            cmsUtl_strlcpy(type, pToken, sizeof(type));
            break;
         // Value
         case 5:
            cmsUtl_strlcpy(value, pToken, sizeof(value));
            break;
         // Value Type
         case 6:
            cmsUtl_strlcpy(valueType, pToken, sizeof(valueType));
            break;
         // Instruction
         case 7:
            cmsUtl_strlcpy(instruction, pToken, sizeof(instruction));
            break;
         // Instruction Type
         case 8:
            cmsUtl_strlcpy(instructionType, pToken, sizeof(instructionType));
            break;
         // Retries
         case 9:
            retries = (unsigned int) strtoul(pToken, 0L, 10);
            break;
         // Retries
         case 10:
            lockoutPeriod = (int) strtoul(pToken, 0L, 10);
            break;
         default:
            break;
      }

      num++;
   }

   INIT_INSTANCE_ID_STACK(&iidStack);

   if (cmsUtl_strcmp(glbWebVar.uspAction, "apply") == 0)
   {
      /* look for challengeObj matching with alias */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_CHALLENGE,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&challengeObj) == CMSRET_SUCCESS)
      {
         if (strncmp(alias, challengeObj->alias, sizeof(alias)) == 0)
         {
            /* fill in information into controller trust challenge */
            challengeObj->enable = enable;
            REPLACE_STRING_IF_NOT_EQUAL(challengeObj->description, description);
            if (cmsUtl_isFullPathInCSL(role, challengeObj->role) == FALSE)
            {
               char allFullPathStringBuf[MDM_MULTI_FULLPATH_BUFLEN];
               cmsUtl_strlcpy(allFullPathStringBuf, challengeObj->role,
                              sizeof(allFullPathStringBuf));
               cmsUtl_addFullPathToCSL(role, allFullPathStringBuf,
                                       sizeof(allFullPathStringBuf));
               REPLACE_STRING_IF_NOT_EQUAL(challengeObj->role, allFullPathStringBuf);
            }
            REPLACE_STRING_IF_NOT_EQUAL(challengeObj->type, type);
            REPLACE_STRING_IF_NOT_EQUAL(challengeObj->value, value);
            REPLACE_STRING_IF_NOT_EQUAL(challengeObj->valueType, valueType);
            REPLACE_STRING_IF_NOT_EQUAL(challengeObj->instruction, instruction);
            REPLACE_STRING_IF_NOT_EQUAL(challengeObj->instructionType, instructionType);
            challengeObj->retries = retries;
            challengeObj->lockoutPeriod = lockoutPeriod;

            found = TRUE;

            /* set controller trust challenge */
            ret = cmsObj_set(challengeObj, &iidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to set Dev2LocalagentControllertrustChallengeObject, ret=%d", ret);
            }
         }

         /* free controller trust challenge */
         cmsObj_free((void **) &challengeObj);
      }

      if (found == FALSE)
         ret = CMSRET_OBJECT_NOT_FOUND;
   }
   else if (cmsUtl_strcmp(glbWebVar.uspAction, "new") == 0)
   {
      /* add new instance of controller trust challenge */
      ret = cmsObj_addInstance(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_CHALLENGE, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not create new controller trust challenge, ret=%d", ret);
         return (ret);
      }

      /* get the instance of controller trust challenge */
      ret = cmsObj_get(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_CHALLENGE,
                       &iidStack, 0, (void **) &challengeObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2LocalagentControllertrustChallengeObject, ret=%d", ret);
         return (ret);
      }   

      /* fill in information into controller trust challenge */
      challengeObj->enable = enable;
      REPLACE_STRING_IF_NOT_EQUAL(challengeObj->description, description);
      REPLACE_STRING_IF_NOT_EQUAL(challengeObj->role, role);
      REPLACE_STRING_IF_NOT_EQUAL(challengeObj->type, type);
      REPLACE_STRING_IF_NOT_EQUAL(challengeObj->value, value);
      REPLACE_STRING_IF_NOT_EQUAL(challengeObj->valueType, valueType);
      REPLACE_STRING_IF_NOT_EQUAL(challengeObj->instruction, instruction);
      REPLACE_STRING_IF_NOT_EQUAL(challengeObj->instructionType, instructionType);
      challengeObj->retries = retries;
      challengeObj->lockoutPeriod = lockoutPeriod;

      /* set controller trust challenge */
      ret = cmsObj_set(challengeObj, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set Dev2LocalagentControllertrustChallengeObject, ret=%d", ret);
         /* remove controller trust challenge  */
         ret = cmsObj_deleteInstance(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_CHALLENGE, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to remove Dev2LocalagentControllertrustChallengeObject, ret=%d", ret);
         }
      }

      /* free controller trust challenge */
      cmsObj_free((void **) &challengeObj);
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

/* cgiCTChallengeRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCTChallengeRemove(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   UBOOL8 found = FALSE;
   Dev2LocalagentControllertrustChallengeObject *challengeObj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("Controller Trust Challenge Removal: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is 'remove' */
   if (strncmp(glbWebVar.uspAction, "remove", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, "|");
        pToken != NULL;
        pToken = strtok_new(NULL, "|"))
   {
      INIT_INSTANCE_ID_STACK(&iidStack);
      found = FALSE;

      /* look for challengeObj matching with alias */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_CHALLENGE,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&challengeObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(pToken, challengeObj->alias) == 0)
         {
            /* remove controller trust challenge */
            ret = cmsObj_deleteInstance(MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_CHALLENGE, &iidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to remove Dev2LocalagentControllertrustChallengeObject, ret=%d", ret);
            }

            found = TRUE;
         }

         /* free controller trust challenge */
         cmsObj_free((void **) &challengeObj);
      }
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

#endif   /* DMP_DEVICE2_CHALLENGE_1 */


#endif   /* DMP_DEVICE2_CONTROLLERTRUST_1 */


#endif   /* DMP_DEVICE2_LOCALAGENT_1 */
