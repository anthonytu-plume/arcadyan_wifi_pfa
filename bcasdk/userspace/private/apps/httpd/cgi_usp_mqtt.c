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


#ifdef DMP_DEVICE2_MQTTCLIENTBASE_1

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
char *strtok_new(char *string, char const *delimiter)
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

/* cgiGetMqttClientAliasList function is associated with uspGetMqttClientAliasList 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 * return MQTT client aliases in combo listbox
 */
void cgiGetMqttClientAliasList
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   Dev2MqttClientObject *obj = NULL;
   InstanceIdStack iidStack;
   char *p = varValue;

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_MQTT_CLIENT,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&obj) == CMSRET_SUCCESS)
   {
      p += sprintf(p, "                  <option value='%s'>%s</option>\n",
         (obj->alias ? obj->alias : ""),
         (obj->alias ? obj->alias : ""));

      /* free Dev2MqttClientObject */
      cmsObj_free((void **) &obj);
   }
}

/* cgiGetMqttClientNameList function is associated with uspGetMqttClientNameList 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 * return MQTT client aliases in combo listbox
 */
void cgiGetMqttClientNameList
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   Dev2MqttClientObject *obj = NULL;
   InstanceIdStack iidStack;
   char *p = varValue;

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_MQTT_CLIENT,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&obj) == CMSRET_SUCCESS)
   {
      p += sprintf(p, "                  <option value='%s'>%s</option>\n",
         (obj->alias ? obj->alias : ""),
         (obj->name ? obj->name : ""));

      /* free Dev2MqttClientObject */
      cmsObj_free((void **) &obj);
   }
}

/* cgiGetMqttClientFullPathList function is associated with
 * uspGetMqttClientFullPathList variable in WebVarTable[]
 * in cgi_main.c for *.cgi file, return MQTT client aliases in combo listbox
 */
void cgiGetMqttClientFullPathList
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   char *p = varValue;
   char *fullPath = NULL;
   MdmPathDescriptor pathDesc;
   Dev2MqttClientObject *obj = NULL;
   InstanceIdStack iidStack;

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_MQTT_CLIENT,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&obj) == CMSRET_SUCCESS)
   {
      memset(&pathDesc, 0, sizeof(MdmPathDescriptor));
      pathDesc.oid = MDMOID_DEV2_MQTT_CLIENT;
      memcpy(&(pathDesc.iidStack), &iidStack, sizeof(InstanceIdStack));
      cmsMdm_pathDescriptorToFullPathNoEndDot(&pathDesc, &fullPath);

      p += sprintf(p, "                  <option value='%s'>%s</option>\n",
         (fullPath ? fullPath : ""),
         (obj->name ? obj->name : ""));

      /* free MQTT client full path */
      CMSMEM_FREE_BUF_AND_NULL_PTR(fullPath);

      /* free Dev2MqttClientObject */
      cmsObj_free((void **) &obj);
   }
}

/* cgiGetMqttCapabilities function is associated with uspGetMqttCapabilities
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 * return mqtt capabilities in "...|...|...|...|..." format
 */
void cgiGetMqttCapabilities
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   char val[BUFLEN_512]={0};
   CmsRet ret = CMSRET_SUCCESS;
   Dev2MqttCapabilitiesObject *obj = NULL;
   InstanceIdStack iidStack;

   INIT_INSTANCE_ID_STACK(&iidStack);

   /* get Dev2MqttCapabilitiesObject */
   ret = cmsObj_get(MDMOID_DEV2_MQTT_CAPABILITIES, 
                    &iidStack, 0, (void *) &obj);

   if (ret == CMSRET_SUCCESS)
   {
      cmsUtl_strcpy(varValue, obj->protocolVersionsSupported);
#ifdef DMP_DEVICE2_MQTTCLIENTEXTENDED_1
      snprintf(val, sizeof(val), "|%s", obj->transportProtocolSupported);
      cmsUtl_strcat(varValue, val);
#else
      cmsUtl_strcat(varValue, "|");
#endif
#ifdef DMP_DEVICE2_MQTTCLIENTSUBSCRIBE_1
      snprintf(val, sizeof(val), "|%d", obj->maxNumberOfClientSubscriptions);
      cmsUtl_strcat(varValue, val);
#else
      cmsUtl_strcat(varValue, "|0");
#endif
#ifdef DMP_DEVICE2_MQTTBROKERBRIDGEBASE_1
      snprintf(val, sizeof(val), "|%d", obj->maxNumberOfBrokerBridges);
      cmsUtl_strcat(varValue, val);
#else
      cmsUtl_strcat(varValue, "|0");
#endif
#ifdef DMP_DEVICE2_MQTTBROKERBRIDGEBASE_1
      snprintf(val, sizeof(val), "|%d", obj->maxNumberOfBrokerBridgeSubscriptions);
      cmsUtl_strcat(varValue, val);
#else
      cmsUtl_strcat(varValue, "|0");
#endif
   }
   else
   {
      cmsUtl_strcpy(varValue, "||||");
   }

   /* free Dev2MqttCapabilitiesObject */
   /* The obj is getting from "cmsObj_get(...)" that return a mdmObject with fixed size buffer,
    * however Coverity considers external sources like I/O as tainted by default and consider it as error.
    * Treat it as a false positive.
    */
   /* coverity[tainted_data][remediation] */   
   cmsObj_free((void **) &obj);
}

/* cgiGetMqttClientTable function is associated with uspGetMqttClientTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetMqttClientTable
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   Dev2MqttClientObject *obj = NULL;
   InstanceIdStack iidStack;
   char *p = varValue;
   char info[BUFLEN_1024*2]={0};

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_MQTT_CLIENT,
                              &iidStack,
                              OGF_NORMAL_UPDATE,
                              (void **)&obj) == CMSRET_SUCCESS)
   {
      p += sprintf(p, "        <tr align='center'>\n");
      p += sprintf(p, "          <td>%s</td>\n", (obj->name ? obj->name : ""));
      p += sprintf(p, "          <td>%s</td>\n", (obj->clientID ? obj->clientID : ""));
      p += sprintf(p, "          <td>%s</td>\n", (obj->enable ? "Yes" : "No"));
      p += sprintf(p, "          <td style='display:none;'>%s</td>\n", (obj->enableEncryption ? "Yes" : "No"));
      p += sprintf(p, "          <td>%s</td>\n", (obj->cleanSession ? "Yes" : "No"));
      p += sprintf(p, "          <td>%s</td>\n", (obj->cleanStart ? "Yes" : "No"));
      p += sprintf(p, "          <td>%s</td>\n", (obj->requestResponseInfo ? "Yes" : "No"));
      p += sprintf(p, "          <td>%s</td>\n", (obj->requestProblemInfo ? "Yes" : "No"));
      p += sprintf(p, "          <td>%s</td>\n", (obj->protocolVersion ? obj->protocolVersion : ""));
      p += sprintf(p, "          <td>%s</td>\n", (obj->transportProtocol ? obj->transportProtocol : ""));
      p += sprintf(p, "          <td>%s</td>\n", (obj->brokerAddress? obj->brokerAddress : ""));
      p += sprintf(p, "          <td>%d</td>\n", (obj->brokerPort ? obj->brokerPort : 1883));
      p += sprintf(p, "          <td>%s</td>\n", (obj->username? obj->username : ""));
      p += sprintf(p, "          <td>%d</td>\n", (obj->keepAliveTime ? obj->keepAliveTime : 60));
      p += sprintf(p, "          <td>%s</td>\n", (obj->status ? obj->status : ""));
      p += sprintf(p, "          <td>%s</td>\n", (obj->responseInformation ? obj->responseInformation : ""));
      snprintf(info, sizeof(info), "%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%d|%s|%s|%d",
               (obj->alias ? obj->alias : ""),
               (obj->name ? obj->name : ""),
               (obj->clientID ? obj->clientID : ""),
               (obj->enable ? "Yes" : "No"),
               (obj->enableEncryption ? "Yes" : "No"),
               (obj->cleanSession ? "Yes": "No"),
               (obj->cleanStart ? "Yes" : "No"),
               (obj->requestResponseInfo ? "Yes": "No"),
               (obj->requestProblemInfo ? "Yes" : "No"),
               (obj->protocolVersion ? obj->protocolVersion : ""),
               (obj->transportProtocol ? obj->transportProtocol : ""),
               (obj->brokerAddress ? obj->brokerAddress : ""),
               (obj->brokerPort ? obj->brokerPort : 1883),
               (obj->username ? obj->username : ""),
               (obj->password ? obj->password : ""),
               (obj->keepAliveTime ? obj->keepAliveTime : 60));
      p += sprintf(p, "          <td><input type='button' onClick='editClick(\"%s\")' value='Edit'></td>\n",
                   info);
      p += sprintf(p, "          <td><input type='checkbox' name='rml' value='%s'></td>\n",
                   obj->alias);
      p += sprintf(p, "        </tr>\n");

      cmsObj_free((void **) &obj);
   }
}

/* cgiMqttClientConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiMqttClientConfig(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 enable = FALSE, enableEncryption = FALSE;
   UBOOL8 cleanSession = FALSE, cleanStart = FALSE;
   UBOOL8 requestResponseInfo = FALSE, requestProblemInfo = FALSE;
   unsigned int brokerPort = 0, keepAliveTime = 0, num = 0;
   char alias[BUFLEN_256]={0};
   char name[BUFLEN_64]={0};
   char clientID[BUFLEN_256]={0};
   char protocolVersion[BUFLEN_16]={0};
   char transportProtocol[BUFLEN_16]={0};
   char brokerAddress[BUFLEN_256]={0};
   char username[BUFLEN_256]={0};
   char password[BUFLEN_256]={0};
   char info[BUFLEN_1024*2]={0};
   char *pToken = NULL;
   Dev2MqttClientObject *obj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("MQTT Client Configuraton: action <%s>, info <%s>",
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
         // Alias
         case 0:
            cmsUtl_strlcpy(alias, pToken, sizeof(alias));
            break;
         // Name
         case 1:
            cmsUtl_strlcpy(name, pToken, sizeof(name));
            break;
         // Client ID
         case 2:
            cmsUtl_strlcpy(clientID, pToken, sizeof(clientID));
            break;
         // Enable Connection
         case 3:
            enable = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Enable Encryption
         case 4:
            enableEncryption = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Clean Session
         case 5:
            cleanSession = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Clean Start
         case 6:
            cleanStart = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Request Response Info
         case 7:
            requestResponseInfo = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Request Problem Info
         case 8:
            requestProblemInfo = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Protocol Version
         case 9:
            cmsUtl_strlcpy(protocolVersion, pToken, sizeof(protocolVersion));
            break;
         // Transport Protocol
         case 10:
            cmsUtl_strlcpy(transportProtocol, pToken, sizeof(transportProtocol));
            break;
         // Broker Address
         case 11:
            cmsUtl_strlcpy(brokerAddress, pToken, sizeof(brokerAddress));
            break;
         // Broker Port
         case 12:
            brokerPort = (unsigned int)strtoul(pToken, 0L, 10);
            break;
         // Username
         case 13:
            cmsUtl_strlcpy(username, pToken, sizeof(username));
            break;
         // Password
         case 14:
            cmsUtl_strlcpy(password, pToken, sizeof(password));
            break;
         // Keep A Live Time
         case 15:
            keepAliveTime = (unsigned int)strtoul(pToken, 0L, 10);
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

      /* look for obj matching with alias */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_MQTT_CLIENT,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&obj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strncmp(alias, obj->alias, sizeof(alias)) == 0)
         {
            /* fill in information into mqtt client */
            REPLACE_STRING_IF_NOT_EQUAL(obj->name, name);
            REPLACE_STRING_IF_NOT_EQUAL(obj->clientID, clientID);
            obj->enable = enable;
            obj->enableEncryption = enableEncryption;
            obj->cleanSession = cleanSession;
            obj->cleanStart = cleanStart;
            obj->requestResponseInfo = requestResponseInfo;
            obj->requestProblemInfo = requestProblemInfo;
            REPLACE_STRING_IF_NOT_EQUAL(obj->protocolVersion, protocolVersion);
            REPLACE_STRING_IF_NOT_EQUAL(obj->transportProtocol, transportProtocol);
            REPLACE_STRING_IF_NOT_EQUAL(obj->brokerAddress, brokerAddress);
            obj->brokerPort = brokerPort;
            REPLACE_STRING_IF_NOT_EQUAL(obj->username, username);
            REPLACE_STRING_IF_NOT_EQUAL(obj->password, password);
            obj->keepAliveTime = keepAliveTime;
            found = TRUE;

            /* set mqtt client */
            ret = cmsObj_set(obj, &iidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to set Dev2MqttClientObject, ret=%d", ret);
            }
         }

         /* free mqtt client */
         cmsObj_free((void **) &obj);
      }

      if (found == FALSE)
         ret = CMSRET_OBJECT_NOT_FOUND;
   }
   else if (cmsUtl_strcmp(glbWebVar.uspAction, "new") == 0)
   {
      /* add new instance of mqtt client */
      ret = cmsObj_addInstance(MDMOID_DEV2_MQTT_CLIENT, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not create new mqtt client, ret=%d", ret);
         return (ret);
      }

      /* get the instance of mqtt client */
      ret = cmsObj_get(MDMOID_DEV2_MQTT_CLIENT, &iidStack, 0, (void **) &obj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2MqttClientObject, ret=%d", ret);
         /* remove mqtt client */
         ret = cmsObj_deleteInstance(MDMOID_DEV2_MQTT_CLIENT, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to delete Dev2MqttClientObject, ret=%d", ret);
         }

         return (ret);
      }   

      /* fill in information into mqtt client */
      REPLACE_STRING_IF_NOT_EQUAL(obj->name, name);
      REPLACE_STRING_IF_NOT_EQUAL(obj->clientID, clientID);
      obj->enable = enable;
      obj->enableEncryption = enableEncryption;
      obj->cleanSession = cleanSession;
      obj->cleanStart = cleanStart;
      obj->requestResponseInfo = requestResponseInfo;
      obj->requestProblemInfo = requestProblemInfo;
      REPLACE_STRING_IF_NOT_EQUAL(obj->protocolVersion, protocolVersion);
      REPLACE_STRING_IF_NOT_EQUAL(obj->transportProtocol, transportProtocol);
      REPLACE_STRING_IF_NOT_EQUAL(obj->brokerAddress, brokerAddress);
      obj->brokerPort = brokerPort;
      REPLACE_STRING_IF_NOT_EQUAL(obj->username, username);
      REPLACE_STRING_IF_NOT_EQUAL(obj->password, password);
      obj->keepAliveTime = keepAliveTime;

      /* set mqtt client */
      ret = cmsObj_set(obj, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set mqtt client, ret=%d", ret);
         /* remove mqtt client */
         ret = cmsObj_deleteInstance(MDMOID_DEV2_MQTT_CLIENT, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to remove Dev2MqttClientObject, ret=%d", ret);
         }
      }

      /* free mqtt client */
      cmsObj_free((void **) &obj);
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

/* cgiMqttClientRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiMqttClientRemove(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   UBOOL8 found = FALSE;
   Dev2MqttClientObject *obj = NULL;
   InstanceIdStack iidStack;

   cmsLog_debug("MQTT Client Removal: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is 'remove' */
   if (cmsUtl_strncmp(glbWebVar.uspAction, "remove", sizeof(glbWebVar.uspAction)) != 0)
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

      /* look for Dev2MqttClientObject matching with alias */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_MQTT_CLIENT,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&obj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(pToken, obj->alias) == 0)
         {
            /* remove MQTT connection */
            ret = cmsObj_deleteInstance(MDMOID_DEV2_MQTT_CLIENT, &iidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to remove Dev2MqttClientObject, ret=%d", ret);
            }

            found = TRUE;
         }

         /* free MQTT client */
         cmsObj_free((void **) &obj);
      }
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

#ifdef DMP_DEVICE2_MQTTCLIENTSUBSCRIBE_1

/* cgiGetMqttClientSubsTable function is associated with uspGetMqttClientSubsTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetMqttClientSubsTable
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   char *p = varValue;
   char info[BUFLEN_1024]={0};
   Dev2MqttClientObject *clntObj = NULL;
   Dev2MqttClientSubscriptionObject *clntSubsObj = NULL;
   InstanceIdStack clntIidStack;
   InstanceIdStack clntSubsIidStack;

   INIT_INSTANCE_ID_STACK(&clntIidStack);

   while (cmsObj_getNextFlags(MDMOID_DEV2_MQTT_CLIENT,
                              &clntIidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&clntObj) == CMSRET_SUCCESS)
   {
      INIT_INSTANCE_ID_STACK(&clntSubsIidStack);

      while (cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_MQTT_CLIENT_SUBSCRIPTION,
                                          &clntIidStack,
                                          &clntSubsIidStack,
                                          OGF_NO_VALUE_UPDATE,
                                          (void **)&clntSubsObj) == CMSRET_SUCCESS)
      {
         p += sprintf(p, "        <tr align='center'>\n");
         p += sprintf(p, "          <td>%s</td>\n", (clntObj->name ? clntObj->name : ""));
         p += sprintf(p, "          <td>%s</td>\n", (clntSubsObj->alias ? clntSubsObj->alias : ""));
         p += sprintf(p, "          <td>%s</td>\n", (clntSubsObj->enable ? "Yes" : "No"));
         p += sprintf(p, "          <td>%s</td>\n", (clntSubsObj->topic ? clntSubsObj->topic : ""));
         p += sprintf(p, "          <td>%d</td>\n", clntSubsObj->qoS);
         p += sprintf(p, "          <td>%s</td>\n", (clntSubsObj->status ? clntSubsObj->status : ""));

         snprintf(info, sizeof(info), "%s|%s|%s|%s|%d",
                  (clntObj->alias ? clntObj->alias : ""),
                  (clntSubsObj->alias ? clntSubsObj->alias : ""),
                  (clntSubsObj->enable ? "Yes" : "No"),
                  (clntSubsObj->topic ? clntSubsObj->topic : ""),
                  clntSubsObj->qoS);

         p += sprintf(p, "          <td><input type='button' onClick='editClick(\"%s\")' value='Edit'></td>\n",
                      info);
         p += sprintf(p, "          <td><input type='checkbox' name='rml' value='%s,%s'></td>\n",
                      clntObj->alias, clntSubsObj->alias);
         p += sprintf(p, "        </tr>\n");

         cmsObj_free((void **) &clntSubsObj);
      }

      cmsObj_free((void **) &clntObj);
   }
}


/* cgiMqttClientSubsConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiMqttClientSubsConfig(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 enable = FALSE;
   UBOOL8 found1 = FALSE, found2 = FALSE;
   UINT32 qoS = 0;
   unsigned int num = 0;
   char clntAlias[BUFLEN_256]={0};
   char subsAlias[BUFLEN_256]={0};
   char topic[BUFLEN_256]={0};
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   Dev2MqttClientObject *clntObj = NULL;
   Dev2MqttClientSubscriptionObject *clntSubsObj = NULL;
   InstanceIdStack clntIidStack;
   InstanceIdStack clntSubsIidStack;

   cmsLog_debug("MQTT Client Subscription Configuraton: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is either 'apply' or 'new' */
   if (cmsUtl_strncmp(glbWebVar.uspAction, "apply", sizeof(glbWebVar.uspAction)) != 0 &&
       cmsUtl_strncmp(glbWebVar.uspAction, "new", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   /* info contains the following parameters:
    * Client Alias, Subscription Alias, Enable, Topic, QoS */
   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   for (pToken = strtok_new(info, "|");
        pToken != NULL;
        pToken = strtok_new(NULL, "|"))
   {
      switch (num)
      {
         // Client Alias
         case 0:
            cmsUtl_strlcpy(clntAlias, pToken, sizeof(clntAlias));
            break;
         // Subscription Alias
         case 1:
            cmsUtl_strlcpy(subsAlias, pToken, sizeof(subsAlias));
            break;
         // Enable
         case 2:
            enable = (UBOOL8) strtoul(pToken, 0L, 10);
            break;
         // Topic
         case 3:
            cmsUtl_strlcpy(topic, pToken, sizeof(topic));
            break;
         // QoS
         case 4:
            qoS = strtoul(pToken, 0L, 10);
            break;
         default:
            break;
      }

      num++;
   }

   cmsLog_debug("clntAlias <%s>, subsAlias <%s>, enable <%d>, topic <%s>, qoS <%d>",
      clntAlias, subsAlias, enable, topic, qoS);

   INIT_INSTANCE_ID_STACK(&clntIidStack);

   if (cmsUtl_strcmp(glbWebVar.uspAction, "apply") == 0)
   {
      /* look for client matching with alias */
      while (found1 == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_MQTT_CLIENT,
                                 &clntIidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&clntObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strncmp(clntAlias, clntObj->alias, sizeof(clntAlias)) == 0)
         {
            INIT_INSTANCE_ID_STACK(&clntSubsIidStack);
            found1 = TRUE;
			 
            /* look for subscription matching with alias */
            while (found2 == FALSE &&
                   cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_MQTT_CLIENT_SUBSCRIPTION,
                                 &clntIidStack,
                                 &clntSubsIidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&clntSubsObj) == CMSRET_SUCCESS)
            {
               if (cmsUtl_strncmp(subsAlias, clntSubsObj->alias, sizeof(subsAlias)) == 0)
               {
                  found2 = TRUE;

                  /* fill in information into client subscription */
                  clntSubsObj->enable = enable;
                  REPLACE_STRING_IF_NOT_EQUAL(clntSubsObj->topic, topic);
                  clntSubsObj->qoS = qoS;

                  /* set client subscription */
                  ret = cmsObj_set(clntSubsObj, &clntSubsIidStack);
                  if (ret != CMSRET_SUCCESS)
                  {
                     cmsLog_error("Failed to set Dev2MqttClientSubscriptionObject, ret=%d", ret);
                     /* free client subscription */
                     cmsObj_free((void **) &clntSubsObj);
                     /* free client */
                     cmsObj_free((void **) &clntObj);
                     return ret;
                  }
               }

               /* free client subscription */
               cmsObj_free((void **) &clntSubsObj);
            }
         }

         /* free client */
         cmsObj_free((void **) &clntObj);
      }

      if (found1 == FALSE || found2 == FALSE)
         ret = CMSRET_OBJECT_NOT_FOUND;
   }
   else if (cmsUtl_strcmp(glbWebVar.uspAction, "new") == 0)
   {
      /* look for client matching with alias */
      while (found1 == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_MQTT_CLIENT,
                                 &clntIidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&clntObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strncmp(clntAlias, clntObj->alias, sizeof(clntAlias)) == 0)
         {
            /* keep clntIidStack by copy it to cntrlMtpIidStack  */
            memcpy(&clntSubsIidStack, &clntIidStack, sizeof(InstanceIdStack));
            found1 = TRUE;

            /* add new instance of client subscripton */
            ret = cmsObj_addInstance(MDMOID_DEV2_MQTT_CLIENT_SUBSCRIPTION,
               &clntSubsIidStack);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Could not create new Dev2MqttClientSubscriptionObject, ret=%d", ret);
               /* free client */
               cmsObj_free((void **) &clntObj);
               return ret;
            }

            /* get the instance of client subscription */
            ret = cmsObj_get(MDMOID_DEV2_MQTT_CLIENT_SUBSCRIPTION,
               &clntSubsIidStack, 0, (void **) &clntSubsObj);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to get Dev2MqttClientSubscriptionObject, ret=%d", ret);
               /* remove mqtt client subscription */
               ret = cmsObj_deleteInstance(MDMOID_DEV2_MQTT_CLIENT_SUBSCRIPTION, &clntSubsIidStack);
               if (ret != CMSRET_SUCCESS)
               {
                 cmsLog_error("Failed to delete Dev2MqttClientSubscriptionObject, ret=%d", ret);
               }
               /* free client */
               cmsObj_free((void **) &clntObj);
               return ret;
            }   

            /* fill in information into MQTT client subscription */
            clntSubsObj->enable = enable;
            REPLACE_STRING_IF_NOT_EQUAL(clntSubsObj->topic, topic);
            clntSubsObj->qoS = qoS;

            /* set client subscription */
            ret = cmsObj_set(clntSubsObj, &clntSubsIidStack);

            /* free client subscription */
            cmsObj_free((void **) &clntSubsObj);

            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to set Dev2MqttClientSubscriptionObject, ret=%d", ret);
               /* remove Dev2MqttClientSubscriptionObject */
               ret = cmsObj_deleteInstance(MDMOID_DEV2_MQTT_CLIENT_SUBSCRIPTION,
                  &clntSubsIidStack);
               if (ret != CMSRET_SUCCESS)
               {
                  cmsLog_error("Failed to remove Dev2MqttClientSubscriptionObject, ret=%d", ret);
               }
               /* free client */
               cmsObj_free((void **) &clntObj);
               return ret;
            }
         }

         /* free client */
         cmsObj_free((void **) &clntObj);
      }

      if (found1 == FALSE)
         ret = CMSRET_OBJECT_NOT_FOUND;
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

/* cgiMqttClientSubsRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiMqttClientSubsRemove(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   char *pComma = NULL;
   UBOOL8 found1 = FALSE, found2 = FALSE;
   int last = 0;
   Dev2MqttClientObject *clntObj = NULL;
   Dev2MqttClientSubscriptionObject *clntSubsObj = NULL;
   InstanceIdStack clntIidStack;
   InstanceIdStack clntSubsIidStack;


   cmsLog_debug("MQTT Client Subscription Removal: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is 'remove' */
   if (cmsUtl_strncmp(glbWebVar.uspAction, "remove", sizeof(glbWebVar.uspAction)) != 0)
   {
      return CMSRET_OP_ABORTED_BY_USER;
   }

   /* info has the following format
    * "<client alias>,<subscription alias>|<client alias>,<subscription alias>|...|" */
   cmsUtl_strlcpy(info, glbWebVar.uspInfo, sizeof(info));

   /* remove the last '|' in info */
   last = strlen(info) - 1;
   if (last > 0 && info[last] == '|')
      info[last] = '\0';

   for (pToken = strtok_new(info, "|");
        pToken != NULL;
        pToken = strtok_new(NULL, "|"))
   {
      INIT_INSTANCE_ID_STACK(&clntIidStack);
      found1 = FALSE;

      /* pToken has "<client alias>,<subscription alias>" */
      pComma = strchr(pToken, ',');
      if (pComma == NULL)
         continue;
      *pComma = '\0';

      cmsLog_debug("Client Alias <%s>, Subscription Alias <%s>", pToken, pComma+1);

      /* look for client matching with alias */
      while (found1 == FALSE &&
             cmsObj_getNextFlags(MDMOID_DEV2_MQTT_CLIENT,
                                 &clntIidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&clntObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(pToken, clntObj->alias) == 0)
         {
            INIT_INSTANCE_ID_STACK(&clntSubsIidStack);
            found2 = FALSE;
			 
            /* look for subscription matching with alias */
            while (found2 == FALSE &&
                   cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_MQTT_CLIENT_SUBSCRIPTION,
                                 &clntIidStack,
                                 &clntSubsIidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&clntSubsObj) == CMSRET_SUCCESS)
            {
               if (cmsUtl_strcmp(pComma+1, clntSubsObj->alias) == 0)
               {
                  /* remove client subscription */
                  ret = cmsObj_deleteInstance
                     (MDMOID_DEV2_MQTT_CLIENT_SUBSCRIPTION, &clntSubsIidStack);
                  if (ret != CMSRET_SUCCESS)
                  {
                     cmsLog_error("Failed to remove Dev2MqttClientSubscriptionObject, ret=%d.", ret);
                  }

                  found2 = TRUE;			 
               }

               /* free client subscription object */
               cmsObj_free((void **) &clntSubsObj);
            }

            found1 = TRUE;
         }

         /* free client object */
         cmsObj_free((void **) &clntObj);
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

#endif   /* DMP_DEVICE2_MQTTCLIENTSUBSCRIBE_1 */

/* cgiGetMqttClientStatsTable function is associated with uspGetMqttClntStatsTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
#if 0    // MqttClientStats table is not supported yet.
void cgiGetMqttClientStatsTable
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 found = FALSE;
   Dev2MqttClientObject *clntObj = NULL;
   Dev2MqttClientStatsObject *obj = NULL;
   InstanceIdStack iidStack;
   char *p = varValue;

   cmsLog_debug("MQTT Client Statistics: action <%s>, info <%s>",
      glbWebVar.uspAction, glbWebVar.uspInfo);

   /* only handle when action is 'get' */
   if (cmsUtl_strncmp(glbWebVar.uspAction, "get", sizeof(glbWebVar.uspAction)) != 0 ||
       glbWebVar.uspInfo[0] == '\0')
   {
      ret = CMSRET_OP_ABORTED_BY_USER;
      return;
   }

   INIT_INSTANCE_ID_STACK(&iidStack);

   while (found == FALSE &&
          cmsObj_getNextFlags(MDMOID_DEV2_MQTT_CLIENT,
                              &iidStack,
                              OGF_NORMAL_UPDATE,
                              (void **)&clntObj) == CMSRET_SUCCESS)
   {
      if (cmsUtl_strcmp(glbWebVar.uspInfo, clntObj->alias) == 0)
      {
         found = TRUE;

         ret = cmsObj_get(MDMOID_DEV2_MQTT_CLIENT_STATS, 
                          &iidStack, OGF_NORMAL_UPDATE, (void *) &obj);

         if (ret == CMSRET_SUCCESS)
         {
            p += sprintf(p, "        <tr align='center'>\n");
            p += sprintf(p, "          <td>%s</td>\n", (obj->brokerConnectionEstablished ? obj->brokerConnectionEstablished : ""));
#ifdef DMP_DEVICE2_MQTTCLIENTEXTENDED_1
            p += sprintf(p, "          <td>%s</td>\n", (obj->lastPublishMessageSent ? obj->lastPublishMessageSent : ""));
            p += sprintf(p, "          <td>%s</td>\n", (obj->lastPublishMessageReceived ? obj->lastPublishMessageReceived : ""));
            p += sprintf(p, "          <td>%lu</td>\n", (long unsigned int)obj->publishSent);
            p += sprintf(p, "          <td>%lu</td>\n", (long unsigned int)obj->publishReceived);
            p += sprintf(p, "          <td>%lu</td>\n", (long unsigned int)obj->subscribeSent);
            p += sprintf(p, "          <td>%lu</td>\n", (long unsigned int)obj->unSubscribeSent);
#else
            p += sprintf(p, "          <td>0</td>\n");
            p += sprintf(p, "          <td>0</td>\n");
            p += sprintf(p, "          <td>0</td>\n");
            p += sprintf(p, "          <td>0</td>\n");
            p += sprintf(p, "          <td>0</td>\n");
            p += sprintf(p, "          <td>0</td>\n");
#endif
            p += sprintf(p, "          <td>%lu</td>\n", (long unsigned int)obj->MQTTMessagesSent);
            p += sprintf(p, "          <td>%lu</td>\n", (long unsigned int)obj->MQTTMessagesReceived);
            p += sprintf(p, "          <td>%u</td>\n", obj->connectionErrors);
#ifdef DMP_DEVICE2_MQTTCLIENTEXTENDED_1
            p += sprintf(p, "          <td>%u</td>\n", obj->publishErrors);
#else
            p += sprintf(p, "          <td>0</td>\n");
#endif
            p += sprintf(p, "        </tr>\n");
         }
         else
         {
            cmsLog_error("Get client statistics for client alias %s failed, ret=%d.\n",
                         glbWebVar.uspInfo, ret);
         }
      }

      cmsObj_free((void **) &clntObj);
   }

   if (found == FALSE)
   {
      cmsLog_error("Client alias %s cannot be found.\n", glbWebVar.uspInfo);
      ret = CMSRET_OBJECT_NOT_FOUND;
   }
}
#endif

#endif   /* DMP_DEVICE2_MQTTCLIENTBASE_1 */
