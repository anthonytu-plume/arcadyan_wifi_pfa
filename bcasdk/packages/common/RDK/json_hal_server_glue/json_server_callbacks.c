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

/*!\file json_server_callbacks.c
 * \brief Callback functions called by the json_hal_server.  These are 
 *        "southbound" or "inbound" calls from the RDK DBUS/RBUS to RDK manager to
 *        RDK JSON HAL client to
 *        BCM JSON HAL server, and these functions will then call into the BCM Generic
 *        HAL to access the MDM.  These functions are executed in the context
 *        of the json_hal_server.
 */
 
#include <stdio.h>
#include <stddef.h>
#include <sys/types.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <errno.h>

#include <json-c/json.h>

#include "json_hal_server.h"
#include "json_hal_server_glue.h"

#include "number_defs.h"
#include "os_defs.h"
#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "cms_mem.h"
#include "bcm_generic_hal.h"

// Technically, bcm_generic_hal should hide all the low level details of the
// MDM, but we need cmsMdm_registerThreadMsgHandle() from cms_mdm.h.
extern BcmRet cmsMdm_registerThreadMsgHandle(UBOOL8 add, void *msgHandle);

static void *serverMsgHandle = NULL;
static int isServerMsgHandleBound = 0;

// Returns 1 if virtual name, otherwise 0.
// By virtual name, this means a non-MDM item.
// Clients can subscribe to virtual events, and events can be published
// using the same name without affecting the MDM.
static int isSubscribeEventVirtualName(char *name)
{
   // Firewall event is handled through the bcm_voice_sys_hal.
   if (0 == strcasecmp(name, "Device.Services.VoiceService.1.X_RDK_Firewall_Rule_Data"))
   {
      return 1;
   }
   return 0;
}

void bindServerMsgHandle()
{
   // If we have not done so yet, bind this thread with the serverMsgHandle,
   // which will be used by the RCL/STL/RUT functions when when handling
   // inbound MDM requests from the BCM Generic HAL.
   // We have to do this extra binding step here because the json server
   // thread which handles the inbound requests is dynamically created
   // AFTER the serverMsgHandle was initially created and bound to the app's
   // main thread.
   if (isServerMsgHandleBound == 0)
   {
      cmsMdm_registerThreadMsgHandle(TRUE, serverMsgHandle);
      isServerMsgHandleBound = 1;
   }
   return;
}

int json_hal_server_glue_init(void *msgHandle)
{
   serverMsgHandle = msgHandle;
   return RETURN_OK;
}


const char *jsonHalTypeToString(eParamType paramType)
{
   const char *str;

   switch(paramType)
   {
   case PARAM_BOOLEAN:
      str = "boolean";
      break;
      
   case PARAM_STRING:
      str = "string";
      break;
      
   case PARAM_INTEGER:
      str = "int";
      break;
      
   case PARAM_UNSIGNED_INTEGER:
      str = "unsignedInt";
      break;

   case PARAM_LONG:
      str = "long";
      break;
      
   case PARAM_UNSIGNED_LONG:
      str = "unsignedLong";
      break;
      
   case PARAM_HEXBINARY:
      str = "hexBinary";
      break;

   case PARAM_BASE64:
      str = "base64";
      break;

#ifdef missing_from_json_hal
   case MPT_DATE_TIME:
      str = "dateTime";
      break;

   case MPT_UUID:
      str = "UUID";
      break;

   case MPT_IP_ADDR:
      str = "IPAddress";
      break;

   case MPT_MAC_ADDR:
      str = "MACAddress";
      break;

   case MPT_STATS_COUNTER32:
      str = "StatsCounter32";
      break;

   case MPT_STATS_COUNTER64:
      str = "StatsCounter64";
      break;
#endif

   default:
      bcmuLog_error("invalid paramType enum %d", paramType);
      str = "invalid";
      break;
   }

   return str;
}

eParamType stringToJsonHalType(const char *str)
{
   eParamType paramType;

   if (!strcasecmp(str, "boolean"))
      paramType = PARAM_BOOLEAN;
   else if (!strcasecmp(str, "string") || !strcasecmp(str, "dateTime") )
      paramType = PARAM_STRING;
   else if (!strcasecmp(str, "int"))
      paramType = PARAM_INTEGER;
   else if (!strcasecmp(str, "unsignedInt"))
      paramType = PARAM_UNSIGNED_INTEGER;
   else if (!strcasecmp(str, "long"))
      paramType = PARAM_LONG;
   else if (!strcasecmp(str, "unsignedLong"))
      paramType = PARAM_UNSIGNED_LONG;
   else if (!strcasecmp(str, "hexBinary"))
      paramType = PARAM_HEXBINARY;
   else if (!strcasecmp(str, "base64"))
      paramType = PARAM_BASE64;
   else
   {
      bcmuLog_error("unsupported paramType %s", str);
      paramType = (eParamType) 0;
   }

   return paramType;
}

// The MDM uses "1" for true boolean value, so convert to "true"
void copyBooleanValue(char *dst, const char *src, UINT32 dstLen)
{
   if (!strcmp(src, "1") ||
       !strcasecmp(src, "true"))
   {
      strncpy(dst, "true", dstLen);
   }
   else
   {
      strncpy(dst, "false", dstLen);
   }
}


int json_hal_server_glue_getSchemaCb(const json_object *jmsg __attribute__((unused)), int param_count __attribute__((unused)), json_object *jreply)
{
  // expected response is the json schema filename in the jreply(?)
  // see prepare_json_response_header in json_hal_server.c
  // see example_getSchemaResponse_msg.json:
  // 
//{
//  "module": "xdslhal",
//  "version": "0.0.1",
//  "action": "getSchemaResponse",
//  "reqId" : "100002",
//  "SchemaInfo": {
//    "FilePath": "/etc/sky/hal_schemas/xdsl_hal_schema.json"
//   }
//  }
   int rc;
   hal_schema_response_t param;
   memset(&param, 0, sizeof(param));
   // TODO: we should get the filepath from the config file.
   snprintf(param.filepath, sizeof(param.filepath), "%s",
            "/etc/json_hal/xdsl_hal_schema.json");

   rc = json_hal_add_schema_response(jreply, &param);

   return rc;
}


/**
 * RPC callback function. getParameters()
 * This callback invoked when a client request received and it has the action name matched with registered methods.
 **/
int json_hal_server_glue_getParametersCb(const json_object *jmsg, int param_count, json_object *jreply)
{
   int index = 0;
   hal_param_t param_request;
   hal_param_t param_response;
   int rc = RETURN_OK;
   char **fullpathArray = NULL;
   UINT32 numFullpaths = (UINT32) param_count;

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

      bcmuLog_debug("[%d] %s", index, param_request.name);
      fullpathArray[index] = cmsMem_strdup(param_request.name);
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

      ret = bcm_generic_getParameterValues((const char **) fullpathArray, numFullpaths,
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
            // Broadcom MDM has many proprietary params, which the JSON schema
            // does not allow.  Do not include them in response.
            if (strstr(paramInfoArray[p].fullpath, "X_BROADCOM_COM"))
            {
               continue;
            }

            strncpy(param_response.name, paramInfoArray[p].fullpath,
                    sizeof(param_response.name)-1);
            param_response.type = stringToJsonHalType(paramInfoArray[p].type);
            if (param_response.type == PARAM_BOOLEAN)
            {
               copyBooleanValue(param_response.value, paramInfoArray[p].value,
                                sizeof(param_response.value)-1);
            }
            else
            {
               strncpy(param_response.value, paramInfoArray[p].value,
                       sizeof(param_response.value)-1);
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

    bcmuLog_notice("rc=%d jreply =\n%s\n", rc,
            json_object_to_json_string_ext(jreply, JSON_C_TO_STRING_PRETTY));

    return rc;
}


BcmRet autoCreateObject(const BcmGenericParamInfo *paramInfoArray,
                        UINT32 numParamInfos)
{
   char fullpath[BUF_1024] = {0};
   const char *fullpathArray[1] = {fullpath};
   BcmGenericParamInfo *resParamInfoArray = NULL;
   UINT32 numResParamInfos = 0;
   UINT32 instanceId = 0;
   BcmRet ret = BCMRET_INTERNAL_ERROR;

   if (numParamInfos == 0)
   {
      bcmuLog_error("numParamInfos == 0?!?");
      // Weird, but as far as this function is concerned, no work needed.
      return BCMRET_SUCCESS;
   }

   // In theory, we should check every path in the array, but in practice,
   // each group of sets will probably require at most 1 obj to be created.
   strncpy(fullpath, paramInfoArray[0].fullpath, sizeof(fullpath)-1);

   ret = bcm_generic_getParameterValues(fullpathArray, 1, TRUE, 0,
                                        &resParamInfoArray, &numResParamInfos);
   if (ret == BCMRET_SUCCESS)
   {
      // Object/param exists, free the return paramInfo array and return
      bcm_generic_freeParamInfoArray(&resParamInfoArray, numResParamInfos);
      return ret;
   }

   // We have to create this object.  Do some prep work.
   {
      char *p = rindex(fullpath, '.');
      if (p == NULL)
      {
         // There should be at least 1 dot somewhere in the fullpath
         bcmuLog_error("invalid fullpath %s", fullpath);
         return BCMRET_INVALID_ARGUMENTS;
      }

      // null out the param name
      p++;
      *p = '\0';

      // there should be a number preceding the last dot, if not, this is
      // not a multi-instance object we need to create.
      p -= 2;
      if (!isdigit(*p))
      {
         bcmuLog_debug("not a multi-instance object %s", fullpath);
         return BCMRET_SUCCESS;
      }
   }

   // now create object.
   bcmuLog_debug("creating object at %s", fullpath);
   ret = bcm_generic_addObject(fullpath, 0, &instanceId);
   if (ret == BCMRET_SUCCESS)
   {
      bcmuLog_notice("%s created at %d", fullpath, instanceId);
   }
   else
   {
      bcmuLog_error("addObject %s failed, ret=%d", fullpath, ret);
   }

   return ret;
}

/**
 * RPC callback function. setParameters()
 * This callback invoked when a client request received and it has the action name matched with registered methods.
 **/
int json_hal_server_glue_setParametersCb(const json_object *jmsg, int param_count, json_object *jreply)
{
    int index = 0;
    hal_param_t param;
    const char *paramType;
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = (UINT32) param_count;
    int rc = RETURN_ERR;
    int result = RESULT_FAILURE;
    BcmRet ret;

    if (jmsg == NULL || jreply == NULL)
    {
        bcmuLog_error("null input params %p/%p", jmsg, jreply);
        return RETURN_ERR;
    }

    bcmuLog_notice("Entered: param_count=%d", param_count);

    bindServerMsgHandle();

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
      
      paramInfoArray[index].fullpath = cmsMem_strdup(param.name);
      paramType = jsonHalTypeToString(param.type);
      if (paramType == NULL || !strcmp(paramType, "invalid"))
      {
         bcmuLog_error("Invalid param type detected %d", param.type);
         // keep going anyways, the set will generate an error.
      }
      paramInfoArray[index].type = cmsMem_strdup(paramType);
      paramInfoArray[index].value = cmsMem_strdup(param.value);
      bcmuLog_notice("[%d] %s (%s) = %s", index,
                     paramInfoArray[index].fullpath,
                     paramInfoArray[index].type,
                     paramInfoArray[index].value);
   }

   /**
    * Once unpacking done, do the platform side actions.
    * Do all the lower layer driver calls.
    */

   // In the JSON HAL, a setParameter operation implies create the object
   // if it does not aleady exist.
   ret = autoCreateObject(paramInfoArray, numParamInfos);
   if (ret == BCMRET_SUCCESS)
   {
      ret = bcm_generic_setParameterValues(paramInfoArray, numParamInfos, 0);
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


/**
 * RPC callback function. deleteObj callback method.
 * This callback invoked when a client request received and it has the action name matched with registered methods.
 **/
int json_hal_server_glue_deleteObjectCb(const json_object *jmsg, int param_count, json_object *jreply)
{
    int index = 0;
    hal_param_t param;
    BcmRet ret = BCMRET_INTERNAL_ERROR;
    int result = RESULT_FAILURE;

    if (jmsg == NULL || jreply == NULL)
    {
        bcmuLog_error("null input params %p/%p", jmsg, jreply);
        return RETURN_ERR;
    }

    bcmuLog_notice("Entered: param_count=%d", param_count);

    bindServerMsgHandle();

    for(index = 0; index <param_count; index++)
    {
        /* Unpack the JSON and polulate the data into request_param object */
        // BRCM: jmsg should be treated as const all the way down into the lib
        // code, but too much to change for now.
        if( json_hal_get_param((json_object *) jmsg, index, DELETE_REQUEST_MESSAGE, &param) != RETURN_OK)
        {
            return RETURN_ERR;
        }

        /**
         * Once unpacking done, do the platform side actions.
         * Do all the lower layer driver calls. The param object 
         * can be parsed to get the name of the object to be deleted
        */
        bcmuLog_notice("delete %s", param.name);
        ret = bcm_generic_deleteObject(param.name, 0);
        if (ret == BCMRET_SUCCESS)
        {
           result = RESULT_SUCCESS;
        }
        else
        {
           bcmuLog_error("Delete of %s failed, ret=%d", param.name, ret);
        }

        /*
         * Response back with success/failure.
         * Pack the json response and reply back.
         */
        if (json_hal_add_result_status(jreply, result) != RETURN_OK)
        {
            return RETURN_ERR;
        }
    }

    bcmuLog_notice("result=%d jreply =\n%s\n", result,
            json_object_to_json_string_ext(jreply, JSON_C_TO_STRING_PRETTY));

    return RETURN_OK;
}


int json_hal_server_glue_subscribeEventCb(const json_object *jmsg, int param_count, json_object *jreply)
{
   int index = 0;
   hal_subscribe_event_request_t request_param;
   int result = RESULT_SUCCESS;
   BcmGenericParamAttr *paramAttrArray = NULL;
   UINT32 numParamAttrs = (UINT32) param_count;
   int numNonVirtParams = 0;

   if (jmsg == NULL || jreply == NULL)
   {
      bcmuLog_error("null input params %p/%p", jmsg, jreply);
      return RETURN_ERR;
   }

   bcmuLog_notice("Entered: param_count=%d", param_count);

   bindServerMsgHandle();

   // Allocate mem for paramAttrs
   paramAttrArray = cmsMem_alloc(numParamAttrs * sizeof(BcmGenericParamAttr), ALLOC_ZEROIZE);
   if (paramAttrArray == NULL)
   {
      bcmuLog_error("Could not allocate %d BcmGenericParamAttr", numParamAttrs);
      return RETURN_ERR;
   }

   for(index = 0; index < param_count; index++)
   {
      /* Unpack the JSON and polulate the data into request_param object */
      // BRCM: jmsg should be treated as const all the way down into the lib
      // code, but too much to change for now.
      if( json_hal_get_subscribe_event_request((json_object *) jmsg, index, &request_param) != RETURN_OK)
      {
         bcm_generic_freeParamAttrArray(&paramAttrArray, numParamAttrs);
         return RETURN_ERR;
      }

      bcmuLog_notice("subscribe %s (type=%d)",
                    request_param.name, request_param.type);

      // If the subscribeEvent name is not a virtual name, then we write to the MDM.
      if (!isSubscribeEventVirtualName(request_param.name))
      {
         if (request_param.type != NOTIFICATION_TYPE_ON_CHANGE)
         {
            bcmuLog_error("Only ON_CHANGE type is supported right now, got %d",
                          request_param.type);
            result = RESULT_FAILURE;
            break;
         }

         // Set paramAttr
         // We use the TR69 notification bits for this mechanism because in the
         // RDK environment, we do not deal with TR69 directly.
         paramAttrArray[numNonVirtParams].fullpath = cmsMem_strdup(request_param.name);
         paramAttrArray[numNonVirtParams].setNotif = 1;
         paramAttrArray[numNonVirtParams].notif = GENATTR_ACTIVE_NOTIFICATION;  // NDA_TR69_ACTIVE_NOTIFICATION
         numNonVirtParams++;
      }
   }

   /**
    * Once unpacking done, do the platform side actions.
    * Do all the lower layer driver calls.
    */
   bcmuLog_debug("result=%d numNonVirtParams=%d", result, numNonVirtParams);
   if (result == RESULT_SUCCESS && numNonVirtParams > 0)
   {
      BcmRet ret;
      ret = bcm_generic_setParameterAttributes(paramAttrArray, numNonVirtParams, 0);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("bcm_generic_setParamAttrs failed, ret=%d", ret);
         result = RESULT_FAILURE;
      }
   }

   bcm_generic_freeParamAttrArray(&paramAttrArray, numParamAttrs);

   /*
    * Response back with success/failure.
    * Pack the json response and reply back.
    */
   if (json_hal_add_result_status(jreply, result) != RETURN_OK)
   {
      return RETURN_ERR;
   }

   bcmuLog_notice("result=%d jreply =\n%s\n", result,
              json_object_to_json_string_ext(jreply, JSON_C_TO_STRING_PRETTY));

   return RETURN_OK;
}

