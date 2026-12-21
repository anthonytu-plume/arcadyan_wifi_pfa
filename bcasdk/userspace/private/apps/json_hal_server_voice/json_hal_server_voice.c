/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom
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

/*!\file json_hal_server_voice.c
 * \brief This is a little app skeleton which initializes
 *        RDK provided libraries and Broadcom specific libraries which work
 *        together to implement the json_hal_server.  Note that both the RDK
 *        and Broadcom libraries will create some threads, which do all the
 *        work by executing various callback and library code.
 *        With just a few minor modifications, this app skeleton is used
 *        to implement the GPON and Voice versions of the json_hal_server.
 *        From an architectural perspective, this RDK json_hal_server_voice is
 *        similar to the voice_md in the BDK architecture.
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <string.h>
#include <errno.h>

#include "json_hal_server.h"
#include "json_hal_server_glue.h"  // for the BCM callback functions

#include "bcm_ulog.h"
#include "bcm_generic_hal.h"
#include "bcm_generic_voice_hal.h"
#include "bcm_voice_sys_hal.h"
#include "bcm_comp_md.h"
#include "sysutil.h"
#include "cms_mdm.h"
#include "cms_mem.h"

#define MAX_DNS_NAME_LEN 64

/* Mapping between RDK and Broadcom parameters */
typedef struct
{
   char *brcmParam;
   char *rdkParam;
} rdk_param_t;

static rdk_param_t rdkParametersMap[] =
{
   {"Device.Services.VoiceService.1.X_BROADCOM_COM_ModuleLogLevels",                  "Device.Services.VoiceService.1.X_RDK_Debug.ModuleLogLevels"},
   {"Device.Services.VoiceService.1.X_BROADCOM_COM_CCTKTraceLevel",                   "Device.Services.VoiceService.1.X_RDK_Debug.CCTKTraceLevel"},
   {"Device.Services.VoiceService.1.X_BROADCOM_COM_CCTKTraceGroup",                   "Device.Services.VoiceService.1.X_RDK_Debug.CCTKTraceGroup"},

   { NULL, NULL }
};

/* These extern functions are coming from private/libs/json_hal_server_glue/json_server_callbacks.c */
extern void bindServerMsgHandle();
extern const char *jsonHalTypeToString(eParamType paramType);
extern eParamType stringToJsonHalType(const char *str);
extern void copyBooleanValue(char *dst, const char *src, UINT32 dstLen);
extern BcmRet autoCreateObject(const BcmGenericParamInfo *paramInfoArray, UINT32 numParamInfos);

unsigned int isIpv4 = 1;              // IPv4 by default

/*****************************************************************************
** FUNCTION:   mapRdkParamToBroadcom
**
** PURPOSE:    Maps RDK-specific parameters to Broadcom parameters required by 
**              'set' function 
**
** PARAMETERS: rdkParam - RDK parameter to map to Broadcom
**
** RETURNS:    mapped Broadcom parameter, NULL if mapping unsuccessful
**
** NOTES:      None
**
*****************************************************************************/
static char *mapRdkParamToBroadcom(char *rdkParam)
{
   unsigned int i = 0;
   while (rdkParametersMap[i].rdkParam != NULL)
   {
      if (!strcmp(rdkParam, rdkParametersMap[i].rdkParam))
      {
         return rdkParametersMap[i].brcmParam;
      }
      i++;
   }

   return NULL;
}

/*****************************************************************************
** FUNCTION:   mapBroadcomParamToRdk
**
** PURPOSE:    Maps Broadcom-specific parameters to RDK parameters required by 
**              'get' function 
**
** PARAMETERS: brcmParam - Broadcom parameter to map to RDK
**
** RETURNS:    mapped RDK parameter, NULL if mapping unsuccessful
**
** NOTES:      None
**
*****************************************************************************/
static char *mapBroadcomParamToRdk(char *brcmParam)
{
   unsigned int i = 0;
   while (rdkParametersMap[i].brcmParam != NULL)
   {
      if (!strcmp(brcmParam, rdkParametersMap[i].brcmParam))
      {
         return rdkParametersMap[i].rdkParam;
      }
      i++;
   }

   return NULL;
}

/*****************************************************************************
** FUNCTION:   str_replace
**
** PURPOSE:    Replaces multiple instances of a string within a string 
**
** PARAMETERS: input_str - input string to be modified
**             old_str   - string within input_str to be replaced, if found
**             new_str   - string that replaces instances of old string,
**             max_len   - maximum length of the input buffer
**
** RETURNS:    NONE
**
** NOTES:      None
**
*****************************************************************************/
static void str_replace(char *input_str, char *old_str, char *new_str, unsigned int max_len)
{
   char *p_matched_str;                   /* Location of the matched string */
   char *p_destination_str = input_str;   /* Location of where to move remaining string, after match have been found */
   while ((p_matched_str = strstr(p_destination_str, old_str))) 
   {
      p_destination_str = p_matched_str + strlen(new_str);

      if (p_destination_str + strlen(p_matched_str + strlen(old_str)) + 1 > input_str + max_len)
      {
         /* We are out of bounds. Abort. */
         bcmuLog_error("%s: Failed to replace %s with %s due to size limitations, aborting", __FUNCTION__, old_str, new_str);
         return;
      }

      /* Since strings may overlap, memmove is the safer option as it creates a 
       *  separate buffer for the moved data 
       */
      memmove(p_destination_str, p_matched_str + strlen(old_str), strlen(p_matched_str + strlen(old_str)) + 1);
      memcpy(p_matched_str, new_str, strlen(new_str));
   }
}

/*****************************************************************************
** FUNCTION:   cbSubsIfInfo
**
** PURPOSE:    Call back to subscribe or unsubscribe events from an interface.
**
** PARAMETERS: pIntfName - Interface name (NULL terminated string)
**             enable    - 1 to subscribe, 0 to unsubscribe
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:      None
**
*****************************************************************************/
static uint8_t cbSubsIfInfo(char *pIntfName, uint8_t enable)
{
    /* Returning 1 because we support all subscribe / unsubscribe requests.
     */
    return 1;
}

/*****************************************************************************
** FUNCTION:   cbSetFirewallRule
**
** PURPOSE:    Call back to set a particular firewall rule.
**
** PARAMETERS: pFirewallRule - Pointer to firewall rule struct.
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:      None
**
*****************************************************************************/
static uint8_t cbSetFirewallRule(BcmVoiceSysFirewallRuleType *pFirewallRule)
{
    printf("\n[%s:%u] got callback! pFirewallRule=%p:\n",
        __FUNCTION__,__LINE__, pFirewallRule);

    if (pFirewallRule)
    {
        printf("\n[%s:%u] got callback: enable=%u, filterName=[%s], ifName=[%s], protocol=[%s]\n",
            __FUNCTION__, __LINE__,
            pFirewallRule->enable, pFirewallRule->filterName, pFirewallRule->ifName, pFirewallRule->protocol);
        printf("destinationPort=%u, sourceIPAddress=[%s], sourceNetMask=[%s]\n",
            pFirewallRule->destinationPort, pFirewallRule->sourceIPAddress, pFirewallRule->sourceNetMask);

        //  Create value string to send to client.
        //  (enable flag 1 or 0,filterName,ifName,protocol,destinationPort,sourceIPAddress,sourceNetMask)
        char szFirewall[BUF_1024] = {0};
        snprintf(szFirewall, sizeof(szFirewall), "%u,%s,%s,%s,%u,%s,%s",
                pFirewallRule->enable,
                pFirewallRule->filterName,
                pFirewallRule->ifName,
                pFirewallRule->protocol,
                pFirewallRule->destinationPort,
                pFirewallRule->sourceIPAddress,
                pFirewallRule->sourceNetMask);

        // Send publishEvent to subscribers of Firewall event.
        int rc = json_hal_server_publish_event("Device.Services.VoiceService.1.X_RDK_Firewall_Rule_Data",
                                               szFirewall);
        if (RETURN_OK != rc)
        {
            printf("\n[%s:%u] Error publishing firewall data, rc=%d\n",
                __FUNCTION__, __LINE__, rc);
        }
    }

    return 1;
}

/*****************************************************************************
** FUNCTION:   cbGetCertInfo
**
** PURPOSE:    Call back to retrieve the certificate info for the system.
**
** PARAMETERS: pCertInfo - Pointer to certificate info to be filled.
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:      None
**
*****************************************************************************/
static uint8_t cbGetCertInfo(BcmVoiceSysCertificateInfoType *pCertInfo)
{
    /* We return 0, because we are expecting the voice manager to
     * setParameter on the cert values.
     */
    return 0;
}

/*****************************************************************************
** FUNCTION:   cbGetParamInfo
**
** PURPOSE:    Voice-specific call back to retrieve TR-104 parameters. This function 
**              applies filters to JSON messages to make JSON server work with
**              the Telco Voice Manager, which is currently in development by RDK team 
**
** PARAMETERS: jmsg - JSON message with list of parameters to retrieve
**             param_count - number of parameters in jmsg
**             jreply - list of retrieved parameters
**
** RETURNS:    RETURN_OK if successful, RETURN_ERR otherwise
**
** NOTES:      None
**
*****************************************************************************/
static int cbGetParamInfo(const json_object *jmsg, int param_count, json_object *jreply)
{
   int index = 0;
   hal_param_t param_request;
   hal_param_t param_response;
   int rc = RETURN_OK;
   char **fullpathArray = NULL;
   UINT32 numFullpaths = (UINT32) param_count;
   UINT32 numFullpathsMapped = 0;

   char *brcmParam;

   if (jmsg == NULL || jreply == NULL)
   {
      bcmuLog_error("null input params %p/%p", jmsg, jreply);
      return RETURN_ERR;
   }

   bcmuLog_notice("Entered: param_count=%d", param_count);

   bindServerMsgHandle();

   memset(&param_request, 0, sizeof(param_request));
   memset(&param_response, 0, sizeof(param_response));

   // Allocate array of string ptrs to hold all the requested names/fullpaths
   fullpathArray = cmsMem_alloc(numFullpaths * sizeof(char *), ALLOC_ZEROIZE);
   if (fullpathArray == NULL)
   {
      bcmuLog_error("Could not allocate %d fullpaths", numFullpaths);
      return RETURN_ERR;
   }

   for(index = 0; index <param_count; index++)
   {
      // BRCM: jmsg should be treated as const all the way down into the lib
      // code, but too much to change for now.
      if( json_hal_get_param((json_object *) jmsg, index, GET_REQUEST_MESSAGE, &param_request) != RETURN_OK)
      {
         bcm_generic_freeArrayOfStrings(&fullpathArray, numFullpaths);
         return RETURN_ERR;
      }

      /* First, handle data model exceptions */
      if (strstr(param_request.name, "X_RDK_DnsServers"))
      {
         /* Depending on the IP address family, obtain the correct DNS server address */
         bcmuLog_debug("[%d] %s", numFullpathsMapped, param_request.name);
         if (isIpv4)
         {
            fullpathArray[numFullpathsMapped] = cmsMem_strdup("Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_Ipv4DnsServers");
         }
         else
         {
            fullpathArray[numFullpathsMapped] = cmsMem_strdup("Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_Ipv6DnsServers");
         }          
         numFullpathsMapped++;
      }
      /* There is currently no corresponding voice parameter for X_RDK_FactoryReset. Usage TBD */
      else if (strstr(param_request.name, "X_RDK_FactoryReset"))
      {
         continue;
      }
      else if (strstr(param_request.name, "X_RDK_Enable"))
      {
         fullpathArray[numFullpathsMapped] = cmsMem_strdup("Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_IsPhyUp");
         numFullpathsMapped++;
      }
      else if (strstr(param_request.name, "X_RDK_BoundIpAddr"))
      {
         /* Set IP address according to IP family config */
         if (isIpv4)
         {
            fullpathArray[numFullpathsMapped] = cmsMem_strdup("Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_Ipv4Addr");
         }
         else
         {
            fullpathArray[numFullpathsMapped] = cmsMem_strdup("Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_Ipv6Addr"); 
         }
         numFullpathsMapped++;
      }
      /* If the exception has not occurred, remap 1:1 mapped parameters from RDK to Broadcom */
      else if ((brcmParam = mapRdkParamToBroadcom(param_request.name)) != NULL)
      {
         bcmuLog_debug("[%d] %s", numFullpathsMapped, brcmParam);
         fullpathArray[numFullpathsMapped] = cmsMem_strdup(brcmParam);
         numFullpathsMapped++;
      }
      /* Handle all other parameters generically and replace X_RDK with X_BROADCOM_COM if needed */
      else
      {
         bcmuLog_debug("[%d] %s", numFullpathsMapped, param_request.name);
         /* Provide a large enough buffer so that X_RDK can be replaced with X_BROADCOM_COM */
         UINT32 bufLen = (UINT32) strlen(param_request.name) * 2;
         fullpathArray[numFullpathsMapped] = cmsMem_alloc(bufLen, ALLOC_ZEROIZE);
         snprintf(fullpathArray[numFullpathsMapped], bufLen, "%s", param_request.name);
         /* Replace X_RDK string with X_BROADCOM_COM */
         str_replace(fullpathArray[numFullpathsMapped], "X_RDK", "X_BROADCOM_COM", bufLen);
         numFullpathsMapped++;
      }
   }

   /**
    * Once unpacking done, do the platform side actions.
    * Do all the lower layer driver calls.
    */
   {
      UBOOL8 nextLevelOnly = FALSE; // RDK wants next levels (nextLevelOnly=FALSE)
      UINT32 flags = 0;
      BcmGenericParamInfo *paramInfoArray = NULL;
      UINT32 numParamInfos = 0;
      UINT32 p;
      BcmRet ret;

      ret = bcm_generic_getParameterValues((const char **) fullpathArray, numFullpathsMapped,
                                           nextLevelOnly, flags,
                                           &paramInfoArray, &numParamInfos);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("bcm_generic_getParamValues for %s failed, ret=%d",
                       fullpathArray[0], ret);
         bcm_generic_freeArrayOfStrings(&fullpathArray, numFullpaths);
         rc = RETURN_ERR;
      }
      else
      { 
         for (p=0; p < numParamInfos; p++)
         {
            param_response.type = stringToJsonHalType(paramInfoArray[p].type);
            if (param_response.type == PARAM_BOOLEAN)
            {
               copyBooleanValue(param_response.value, paramInfoArray[p].value,
                                sizeof(param_response.value)-1);
            }
            else
            {
               if (strlen(paramInfoArray[p].value))
                  strncpy(param_response.value, paramInfoArray[p].value,
                          sizeof(param_response.value)-1);
               else
                  strncpy(param_response.value, "****", sizeof(param_response.value)-1); 
            }

            /* First, handle 'exception' Broadcom items that require special handling */
            if (strstr(paramInfoArray[p].fullpath, "Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_Ipv4DnsServers"))
            {
               /* If the client asked specifically for X_RDK_DnsServers, we will obtain either Ipv4 or Ipv6 DNS servers, but not both
                *  due to transtation from RDK to Broadcom at the beginning of this function. isIpv4 check is redundant in this case
                * If, however, the client asked for the entire tree Device.Services.VoiceService.1. we need to use isIpv4 check to 
                *  know which address to return in X_RDK_DnsServers parameter to the client
                */
               strncpy(param_response.name, "Devices.Services.VoiceService.1.X_RDK_DnsServers",
                  sizeof(param_response.name)-1);

               if (isIpv4)
               {
                  strncpy(param_response.value, paramInfoArray[p].value, sizeof(param_response.value)-1);
               }
            }
            else if (strstr(paramInfoArray[p].fullpath, "Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_Ipv6DnsServers"))
            {
               /* See above comment. Same logic applies to IPv6 */
               strncpy(param_response.name, "Devices.Services.VoiceService.1.X_RDK_DnsServers",
                  sizeof(param_response.name)-1);

               if (!isIpv4)
               {
                  strncpy(param_response.value, paramInfoArray[p].value, sizeof(param_response.value)-1);
               }
            }
            else if (strstr(paramInfoArray[p].fullpath, "Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_IsPhyUp"))
            {
               strncpy(param_response.name, "Devices.Services.VoiceService.1.X_RDK_Enable",
                  sizeof(param_response.name)-1);
               param_response.type = PARAM_UNSIGNED_INTEGER;
               if (!strcmp(paramInfoArray[p].value, "true"))
               {
                  strcpy(param_response.value, "1");
               }
               else
               {
                  strcpy(param_response.value, "0");
               }     
            }
            else if (strstr(paramInfoArray[p].fullpath, "Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_Ipv4Addr"))
            {
               strncpy(param_response.name, "Devices.Services.VoiceService.1.X_RDK_BoundIpAddr",
                  sizeof(param_response.name)-1);

               if (isIpv4)
               {
                  strncpy(param_response.value, paramInfoArray[p].value, sizeof(param_response.value)-1);
               }
            }
            else if (strstr(paramInfoArray[p].fullpath, "Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_Ipv6Addr"))
            {
               strncpy(param_response.name, "Devices.Services.VoiceService.1.X_RDK_BoundIpAddr",
                  sizeof(param_response.name)-1);

               if (!isIpv4)
               {
                  strncpy(param_response.value, paramInfoArray[p].value, sizeof(param_response.value)-1);
               }
            }
            else
            {
               /* handle mapped parameters and replace X_BROADCOM if needed */
               char *rdkParam = mapBroadcomParamToRdk(paramInfoArray[p].fullpath);
			
               if (rdkParam != NULL)
               {
                  /* Use remapped RDK parameter instead of Broadcom's */
                  strncpy(param_response.name, rdkParam,
                     sizeof(param_response.name)-1);
               }
               else
               {
                  strncpy(param_response.name, paramInfoArray[p].fullpath,
                     sizeof(param_response.name)-1);
               }

               /* Finally, replace X_BROADCOM_COM string with X_RDK. Space is sufficient as X_RDK takes less than X_BROADCOM_COM */
               str_replace(param_response.name, "X_BROADCOM_COM", "X_RDK", strlen(param_response.name));
            }

            if (json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
            {
               bcmuLog_error("json_hal_add_param failed! %s/%s/%s(%d)",
                             param_response.name,
                             param_response.value,
                             paramInfoArray[p].type,
                             param_response.type);
               rc = RETURN_ERR;
               break;
            }
         }

         bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
      }
   }

   bcm_generic_freeArrayOfStrings(&fullpathArray, numFullpaths);

   bcmuLog_notice("rc=%d length = %d jreply =\n%s\n", rc, strlen(json_object_to_json_string_ext(jreply, JSON_C_TO_STRING_PRETTY)),
            json_object_to_json_string_ext(jreply, JSON_C_TO_STRING_PRETTY));

   return rc;
}

/*****************************************************************************
** FUNCTION:   cbSetParamInfo
**
** PURPOSE:    Voice-specific call back to set the TR-104 parameters. This function 
**              applies filters to JSON messages to make JSON server work with
**              the Telco Voice Manager, which is currently in development by RDK team
**
** PARAMETERS: jmsg - JSON message with list of parameters to set
**             param_count - number of parameters in jmsg
**             jreply - response from voice component
**
** RETURNS:    RETURN_OK if successful, RETURN_ERR otherwise
**
** NOTES:      None
**
*****************************************************************************/
static int cbSetParamInfo(const json_object *jmsg, int param_count, json_object *jreply)
{
   int index = 0, finalNumParamInfos = 0;
   hal_param_t param;
   BcmGenericParamInfo *paramInfoArray = NULL;
   BcmGenericParamInfo *finalParamInfoArray = NULL;
   UINT32 numParamInfos = (UINT32) param_count + 10; // Additional parameters may be needed if IP address information is not provisioned
   int rc = RETURN_ERR;
   int result = RESULT_FAILURE;

   char *brcmParam = NULL;

   if (jmsg == NULL || jreply == NULL)
   {
      bcmuLog_error("null input params %p/%p", jmsg, jreply);
      return RETURN_ERR;
   }

   bcmuLog_notice("Entered: param_count=%d", param_count);

   bindServerMsgHandle();

   bcmuLog_notice("[%s] json msg = %s \n", __FUNCTION__, json_object_to_json_string_ext((json_object *)jmsg, JSON_C_TO_STRING_PRETTY));

   // Allocate array of BcmGenericParamInfo to hold all the requested fullpath
   // and values
   paramInfoArray = cmsMem_alloc(numParamInfos * sizeof(BcmGenericParamInfo), ALLOC_ZEROIZE);
   if (paramInfoArray == NULL)
   {
      bcmuLog_error("Could not allocate %d BcmGenericParamInfos", numParamInfos);
      return RETURN_ERR;
   }

   for(index = 0; index <param_count; index++)
   {
      /* Unpack the JSON and polulate the data into request_param object */
      // BRCM: jmsg should be treated as const all the way down into the lib
      // code, but too much to change for now.
      if( json_hal_get_param((json_object *) jmsg, index, SET_REQUEST_MESSAGE, &param) != RETURN_OK)
      {
         bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
         return RETURN_ERR;
      }

      if (!strcmp(param.name, "Devices.Services.VoiceHalInit"))
      {
         result = RESULT_SUCCESS;
         rc = RETURN_OK;
         continue;
      }
      else if (strstr(param.name, "X_RDK_DnsServers"))
      {
         bcmuLog_debug("[%d] %s", finalNumParamInfos, param.name);
         if (isIpv4)
         {
            paramInfoArray[finalNumParamInfos].fullpath = cmsMem_strdup("Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_Ipv4DnsServers");
         }
         else
         {
            paramInfoArray[finalNumParamInfos].fullpath = cmsMem_strdup("Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_Ipv6DnsServers");
         }
         paramInfoArray[finalNumParamInfos].type = cmsMem_strdup("string");
         paramInfoArray[finalNumParamInfos].value = cmsMem_strdup(param.value);
      }
      else if (strstr(param.name, "X_RDK_FactoryReset"))
      {
         /* These parameters currently don't map to Broadcom parameters and/or are very specific to RDK. Mapping TBD */
         continue;
      }
      else if (strstr(param.name, "X_RDK_Enable"))
      {
         paramInfoArray[finalNumParamInfos].fullpath = cmsMem_strdup("Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_IsPhyUp");
         paramInfoArray[finalNumParamInfos].type = cmsMem_strdup(jsonHalTypeToString(PARAM_BOOLEAN));
         if (!strcmp(param.value, "0"))
         {
            /* RDK_Enable is set to 0. Set IsPhyUp to false */
            paramInfoArray[finalNumParamInfos].value = cmsMem_strdup("false");
         }
         else
         {
            paramInfoArray[finalNumParamInfos].value = cmsMem_strdup("true");
         }
      }
      else if (!strcmp(param.name, "Device.Services.VoiceService.1.X_RDK_BoundIpAddr"))
      {
         /* Set IP address according to IP family config */
         if (isIpv4)
         {
            paramInfoArray[finalNumParamInfos].fullpath = cmsMem_strdup("Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_Ipv4Addr");
         }
         else
         {
            paramInfoArray[finalNumParamInfos].fullpath = cmsMem_strdup("Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_Ipv6Addr"); 
         }

         paramInfoArray[finalNumParamInfos].type = cmsMem_strdup("string");
         paramInfoArray[finalNumParamInfos].value = cmsMem_strdup(param.value);
         finalNumParamInfos++;

         /* Set the IPv4Up/IPv6Up parameter according to IP family config */
         if (isIpv4)
         {
            paramInfoArray[finalNumParamInfos].fullpath = cmsMem_strdup("Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_IsIpv4Up");
         }
         else
         {
            paramInfoArray[finalNumParamInfos].fullpath = cmsMem_strdup("Device.Services.VoiceService.1.X_BROADCOM_COM_SysAccess.X_BROADCOM_COM_IsIpv6Up"); 
         }

         paramInfoArray[finalNumParamInfos].type = cmsMem_strdup("boolean");
         paramInfoArray[finalNumParamInfos].value = cmsMem_strdup("true");
      }
      else if ((brcmParam = mapRdkParamToBroadcom(param.name)) != NULL)
      {
         bcmuLog_debug("[%d] %s", finalNumParamInfos, brcmParam);
         paramInfoArray[finalNumParamInfos].fullpath = cmsMem_strdup(brcmParam);
         paramInfoArray[finalNumParamInfos].type = cmsMem_strdup(jsonHalTypeToString(param.type));
         paramInfoArray[finalNumParamInfos].value = cmsMem_strdup(param.value);
      }
      else
      {
         bcmuLog_debug("[%d] %s", finalNumParamInfos, param.name);
         /* Need to allocate sufficient space to allow for X_RDK replacement with X_BROADCOM.
          *  Hence, allocating same length as param.name may not be enough
          */ 
         UINT32 bufLen = (UINT32) strlen(param.name) * 2;
         paramInfoArray[finalNumParamInfos].fullpath = cmsMem_alloc(bufLen, ALLOC_ZEROIZE);
         snprintf(paramInfoArray[finalNumParamInfos].fullpath, bufLen, "%s", param.name);
         /* Replace X_RDK string with X_BROADCOM_COM */
         str_replace(paramInfoArray[finalNumParamInfos].fullpath, "X_RDK", "X_BROADCOM_COM", bufLen);
         paramInfoArray[finalNumParamInfos].type = cmsMem_strdup(jsonHalTypeToString(param.type));
         paramInfoArray[finalNumParamInfos].value = cmsMem_strdup(param.value);
      }

      if (!strcmp(paramInfoArray[finalNumParamInfos].fullpath, "Device.Services.VoiceService.1.X_BROADCOM_COM_IpAddressFamily"))
      {
         /* Only needed to set the local isIpv4 flag. Otherwise, RDK<->Broadcom translation is automatic */
         if (!strcmp(param.value, "IPv4"))
         {
            isIpv4 = 1;
         }
         else
         {
            isIpv4 = 0;
         }
      }

      if (jsonHalTypeToString(param.type) == NULL || !strcmp(jsonHalTypeToString(param.type), "invalid"))
      {
         bcmuLog_error("Invalid param type detected %d", param.type);
         // keep going anyways, the set will generate an error.
      }

      finalNumParamInfos++;
  
      brcmParam = NULL;
   }

   finalParamInfoArray = cmsMem_alloc(finalNumParamInfos * sizeof(BcmGenericParamInfo), ALLOC_ZEROIZE);
   for(index = 0; index <finalNumParamInfos; index++)
   {
      finalParamInfoArray[index].type = cmsMem_strdup(paramInfoArray[index].type);
      finalParamInfoArray[index].value = cmsMem_strdup(paramInfoArray[index].value);
      finalParamInfoArray[index].fullpath = cmsMem_strdup(paramInfoArray[index].fullpath);

      bcmuLog_notice("[%d] %s (%s) = %s", index,
               finalParamInfoArray[index].fullpath,
               finalParamInfoArray[index].type,
               finalParamInfoArray[index].value);
   }

   /**
    * Once unpacking done, do the platform side actions.
    * Do all the lower layer driver calls.
    */

   // In the JSON HAL, a setParameter operation implies create the object
   // if it does not aleady exist.
   BcmRet ret = BCMRET_SUCCESS;
   if (finalNumParamInfos > 0)
   {
      ret = autoCreateObject(finalParamInfoArray, finalNumParamInfos);
   }
   if (ret == BCMRET_SUCCESS)
   {
      ret = bcm_generic_setParameterValues(finalParamInfoArray, finalNumParamInfos, 0);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("bcm_generic_setParamValues failed, ret=%d", ret);
      }
      else
      {
         result = RESULT_SUCCESS;
         rc = RETURN_OK;
      }
   }

   bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
   bcm_generic_freeParamInfoArray(&finalParamInfoArray, finalNumParamInfos);

   /*
    * Response back with success/failure.
    * Pack the json response and reply back.
    */
   if (json_hal_add_result_status(jreply, result) != RETURN_OK)
   {
      return RETURN_ERR;
   }

   bcmuLog_notice("rc=%d jreply =\n%s\n", rc,
               json_object_to_json_string_ext(jreply, JSON_C_TO_STRING_PRETTY));

   return rc;
}


static int got_signalNum = 0;

static void sig_handler(int signo)
{
    // it is not 100% safe to call printf (or any other non-reentrant function)
    // inside a signal handle, although it probably works most of the time.
    // To be 100% correct, just set a variable here and return.
    // printf("json_hal_server_voice: got signal %d\n", signo);
    got_signalNum = signo;
    return;
}

static void usage(void)
{
    printf("Usage: json_hal_server_voice [-v verbosity] <fullpath_to_config_file> \n");
    printf("  e.g. json_hal_server_voice -v 2 /etc/json_hal/json_hal_server_voice_config.json &\n");
    printf("  verbosity: 0=errors only; 1=sparse; 2=full debug\n");
    exit(-1);
}

int main(int argc, char **argv)
{
    char *configFile = NULL;
    int opt, verbosity=0;
    int rc = RETURN_ERR;

    // Linux may deliver a signal to any thread in a multi-threaded process,
    // but we only want the main thread to handle these signals.  So first
    // block/ignore these signals so that all threads created after this point
    // will inherit the SIG_IGN setting.  Then below, we enable the
    // signal handler for the main thread only (each thread has its own signal
    // mask) to ensure the signal is delivered to the main thread.
    signal(SIGINT, SIG_IGN);
    signal(SIGTERM, SIG_IGN);
    signal(SIGUSR1, SIG_IGN);

    while ((opt = getopt(argc, argv, "v:")) != -1)
    {
        switch (opt)
        {
            case 'v':
                verbosity = atoi(optarg);
                break;
            default:
                usage();
                break;
       }
    }
    if (optind >= argc)
    {
        usage();
    }

    configFile = argv[optind];
    printf("%s starting with config file %s\n", argv[0], configFile);

    /**
     * RPC Server Initialisation.
     * Entry point for the server. Initialise the server software.
     */
    rc = json_hal_server_init(configFile);
    if (rc != RETURN_OK)
    {
       bcmuLog_error("json_hal_server_init (%s) failed", configFile);
       exit(-1);
    }

    // Since this is a multi-threaded app, add threadId to log lines.
    bcmuLog_setHdrMask(BCMULOG_DEFAULT_HDRMASK|BCMULOG_HDRMASK_THREAD_ID);
    if (verbosity == 0)
    {
        bcmuLog_setLevel(BCMULOG_LEVEL_ERR);
    }
    else if (verbosity == 1)
    {
        bcmuLog_setLevel(BCMULOG_LEVEL_NOTICE);
    }
    else
    {
        bcmuLog_setLevel(BCMULOG_LEVEL_DEBUG);
    }
    // set name explicitly because it is too long for auto-set from /proc
    bcmuLog_setName("json_hal_server_voice");


    // First init the HAL (southbound), which will init the voice stack.
    {
        /* Call HAL initialization */
        if (!bcmvoicesys_init())
        {
            bcmuLog_error("error initializing voice HAL (%s)", argv[1]);
            exit(-1);
        }
    }

    void *nbMsgHandle = NULL;

    // Init the northbound interface
    // This code is the same as compMd_initVoiceNorth(), except it does not
    // register the namespace.
    {
        CmsEntityId eid=EID_JSON_HAL_SERVER_VOICE;
        const char *busName=VOICE_MSG_BUS;
        UBOOL8 isBusManager=FALSE;
        BcmRet ret;

        // Connect to message bus (but not as bus manager).
        ret = compMd_connectToMsgBus(eid, busName, isBusManager, &nbMsgHandle);
        if (ret != BCMRET_SUCCESS)
        {
            bcmuLog_error("Could not init connection to %s, ret=%d", busName, ret);
            return ret;
        }

        // bind the nbMsgHandle to this thread.
        bcmuLog_notice("binding main thread %d (eid=%d) to nbMsgHandle %p",
                    sysUtl_getThreadId(), eid, nbMsgHandle);
        cmsMdm_registerThreadMsgHandle(TRUE, nbMsgHandle);
    }

    /* Register callback functions */
    bcmvoicesys_hal_register_cb(cbSubsIfInfo, cbSetFirewallRule, cbGetCertInfo);
    generic_hal_register_cb(json_hal_server_glue_publishKeyValueCb);


    /**
     *  Register RPC methods and its callback function.
     *  Register all the supported methods and its action callback with rpc server library.
     */
    
    json_hal_server_glue_init(nbMsgHandle);
    json_hal_server_register_action_callback("getSchema", json_hal_server_glue_getSchemaCb);

    /* Use voice-specific functions for set/get callbacks */
    json_hal_server_register_action_callback("getParameters", cbGetParamInfo);
    json_hal_server_register_action_callback("setParameters", cbSetParamInfo);
    json_hal_server_register_action_callback("deleteObject", json_hal_server_glue_deleteObjectCb);
    json_hal_server_register_action_callback("subscribeEvent", json_hal_server_glue_subscribeEventCb);

    /**
     *  Started the server socket.
     *  Server socket created and listen for the client connections at this point.
     * // BRCM: json_hal_server_run creates another thread to handle the server socket.
     **/
    rc = json_hal_server_run();
    if (rc != RETURN_OK)
    {
       bcmuLog_error("json_hal_server_run failed!");
       exit(-1);
    }

    /* Signal Handling for the main thread only. */
    signal(SIGINT, sig_handler);
    signal(SIGTERM, sig_handler);
    signal(SIGUSR1, sig_handler);

    // BRCM: the main thread just sits here and waits to be killed.
    // BRCM: the example code from RDK did not daemonize, maybe because
    // systemd expects that?  When we run in BDK, just add & at end of command
    // line to run in background.
    while (1)
    {
        unsigned int rc;
        rc = sleep(900000);
        if ((rc != 0) &&
            (errno == EINTR) &&
            ((got_signalNum == SIGINT) || (got_signalNum == SIGTERM) || (got_signalNum == SIGUSR1)))
        {
            printf("json_hal_server_voice: got signalNum %d in main thread, cleanup and exit\n",
                   got_signalNum);
            json_hal_server_terminate();
            {
                UINT32 timeoutMs=1000;  // 1 sec, same as voice_md.sh
                compMd_sendTerminateMsg(nbMsgHandle, EID_VOICE_HAL_THREAD, timeoutMs);
            }
            exit(0);
        }
    }
    return 0;
}

