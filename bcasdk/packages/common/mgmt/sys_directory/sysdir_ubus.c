/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom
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
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <errno.h>

#include "libubus.h"
#undef container_of

#include "cms_util.h"
#include "cms_msg.h"
#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "bcm_zbus_intf.h"
#include "bcm_ubus_intf.h"
#include "os_defs.h"
#include "sysdir_zbus.h"

typedef struct 
{
   char *name;
   const struct blobmsg_policy *policy;
   int n_policy;
   void (*handler)(const void *ctx, const void *req, void *method, void *msg);
}sysdir_method;

static void handle_publishEvent(const void *ctx, const void *req, void *method, void *msg);
static void handle_subscribeEvent(const void *ctx, const void *req, void *method, void *msg);
static void handle_getEventStatus(const void *ctx, const void *req, void *method, void *msg);
static void handle_queryEventStatus(const void *ctx, const void *req, void *method, void *msg);

/* policy for pubishEvent/subscribeEvent input parameters.
* output
*  publishEvent: type: int32, name: "result"
*  subscribeEvent: type: string, name: "strDataOut"; type: int32, name: "result"
*/
static const struct blobmsg_policy pubsubEvent_policy[5] = 
{
   [ 0 ] = { .name = "eventType", .type = BLOBMSG_TYPE_INT32 },
   [ 1 ] = { .name = "compName", .type = BLOBMSG_TYPE_STRING },
   [ 2 ] = { .name = "eid", .type = BLOBMSG_TYPE_INT64 },
   [ 3 ] = { .name = "flags", .type = BLOBMSG_TYPE_INT32 },
   [ 4 ] = { .name = "strDataIn", .type = BLOBMSG_TYPE_STRING },
};

/* policy for getEventStatus input parameters.
* output: 
*  type: string, name: "strDataOut"; type: int32, name: "result"
*/
static const struct blobmsg_policy getEventStatus_policy[3] = 
{
   [ 0 ] = { .name = "eventType", .type = BLOBMSG_TYPE_INT32 },
   [ 1 ] = { .name = "flags", .type = BLOBMSG_TYPE_INT32 },
   [ 2 ] = { .name = "strDataIn", .type = BLOBMSG_TYPE_STRING },
};

static const struct blobmsg_policy queryEventStatus_policy[3] = 
{
   [ 0 ] = { .name = "eventType", .type = BLOBMSG_TYPE_INT32 },
   [ 1 ] = { .name = "flags", .type = BLOBMSG_TYPE_INT32 },
   [ 2 ] = { .name = "strDataIn", .type = BLOBMSG_TYPE_STRING },
};

static sysdir_method sysdir_methods[] = 
{
   { 
      .name = "publishEvent", 
      .handler = handle_publishEvent, 
      .policy = pubsubEvent_policy, 
      .n_policy = ARRAY_SIZE(pubsubEvent_policy),
   },
   { 
      .name = "subscribeEvent", 
      .handler = handle_subscribeEvent, 
      .policy = pubsubEvent_policy, 
      .n_policy = ARRAY_SIZE(pubsubEvent_policy),
   },
   { 
      .name = "getEventStatus", 
      .handler = handle_getEventStatus, 
      .policy = getEventStatus_policy, 
      .n_policy = ARRAY_SIZE(getEventStatus_policy),
   },
   { 
      .name = "queryEventStatus", 
      .handler = handle_queryEventStatus, 
      .policy = queryEventStatus_policy, 
      .n_policy = ARRAY_SIZE(queryEventStatus_policy),
   },
   {
      .name = NULL,
   }
};

static void handle_publishEvent(const void *ctx, const void *req, 
         void *method __attribute__((unused)), 
         void *msg)
{
   struct blob_buf blobBuffer = {};
   struct blob_attr *argsTable[ARRAY_SIZE(pubsubEvent_policy)] = {};
   struct blob_attr *attrs = (struct blob_attr *)msg;
   uint32_t eventType = 0;
   uint64_t eid = 0;
   uint32_t flags = 0;
   char *compName = NULL;
   char *strDataIn = NULL;
   UINT32 missingArgsMap = 0;
   BcmRet ret = 0;

   bcmuLog_debug("enter");

   // coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
   if(UBUS_STATUS_OK != blob_buf_init(&blobBuffer, 0))
   {
      bcmuLog_error("Failed to init blobBuffer!");
      return;  //Just return, can't send ubus reply
   }

   blobmsg_parse(pubsubEvent_policy, ARRAY_SIZE(pubsubEvent_policy), 
               argsTable, blob_data(attrs), 
               blob_len(attrs));

   if(argsTable[0])
      eventType = blobmsg_get_u32(argsTable[0]);
   else
      missingArgsMap |= 0x01;

   if(argsTable[1])
      compName = blobmsg_get_string(argsTable[1]);
   else
      missingArgsMap |= 0x02;

   if(argsTable[2])
      eid = blobmsg_get_u64(argsTable[2]);
   else
      missingArgsMap |= 0x04;

   if(argsTable[3])
      flags = blobmsg_get_u32(argsTable[3]);
   else
      missingArgsMap |= 0x08;

   if(argsTable[4])
      strDataIn = blobmsg_get_string(argsTable[4]);
   else
      missingArgsMap |= 0x10;

   if (missingArgsMap)
   {
      bcmuLog_error("missing args! 0x%x", missingArgsMap);
      ret = BCMRET_INVALID_ARGUMENTS;
   }
   else
   {
      bcmuLog_debug("eventType=%d compName=%s eid=0x%" PRIx64 " flags=0x%x strDataIn=%s.",
                    eventType, compName, 
                    eid, flags, strDataIn);

      ret = zbus_in_publishEvent(eventType, compName, eid, flags, strDataIn);
   }
   
   blobmsg_add_u32(&blobBuffer, "result", ret);   
   ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req, blobBuffer.head);

   blob_buf_free(&blobBuffer);
   bcmuLog_debug("Exit: ret=%d", ret);
}

static void handle_subscribeEvent(const void *ctx, const void *req, 
         void *method __attribute__((unused)), 
         void *msg)
{
   struct blob_buf blobBuffer = {};
   struct blob_attr *argsTable[ARRAY_SIZE(pubsubEvent_policy)] = {};
   struct blob_attr *attrs = (struct blob_attr *)msg;
   uint32_t eventType = 0;
   uint64_t eid = 0;
   uint32_t flags = 0;
   char *compName = NULL;
   char *strDataIn = NULL;
   char *strDataOut = NULL;
   char *resp = NULL;
   UINT32 missingArgsMap = 0;
   BcmRet ret = 0;

   bcmuLog_debug("enter");

   // coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
   if(UBUS_STATUS_OK != blob_buf_init(&blobBuffer, 0))
   {
      bcmuLog_error("Failed to init blobBuffer!");
      return;  //Just return, can't send ubus reply
   }

   blobmsg_parse(pubsubEvent_policy, ARRAY_SIZE(pubsubEvent_policy), 
               argsTable, blob_data(attrs), 
               blob_len(attrs));

   if(argsTable[0])
      eventType = blobmsg_get_u32(argsTable[0]);
   else
      missingArgsMap |= 0x01;

   if(argsTable[1])
      compName = blobmsg_get_string(argsTable[1]);
   else
      missingArgsMap |= 0x02;

   if(argsTable[2])
      eid = blobmsg_get_u64(argsTable[2]);
   else
      missingArgsMap |= 0x04;

   if(argsTable[3])
      flags = blobmsg_get_u32(argsTable[3]);
   else
      missingArgsMap |= 0x08;

   if(argsTable[4])
      strDataIn = blobmsg_get_string(argsTable[4]);
   else
      missingArgsMap |= 0x10;


   if (missingArgsMap)
   {
      bcmuLog_error("missing args! 0x%x", missingArgsMap);
      resp = "MISSING ARGS";
      ret = BCMRET_INVALID_ARGUMENTS;
   }
   else
   {
      bcmuLog_debug("eventType=%d compName=%s eid=%llu flags=0x%x strDataIn=%s.",
                    eventType, compName, 
                    (unsigned long long)eid, flags, strDataIn);

      /*
       * Call common (Z-Bus) handler method.
       */
      ret = zbus_in_subscribeEvent(eventType, compName, eid, flags, 
                                   strDataIn, &strDataOut);
      if(ret == BCMRET_SUCCESS)
      {
         resp = (strDataOut != NULL) ? strDataOut : "";
      }
      else
      {
         resp = "ERROR";
      }
   }

   blobmsg_add_string(&blobBuffer, "strDataOut", resp);  
   blobmsg_add_u32(&blobBuffer, "result", ret);   
   ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req, blobBuffer.head);

   blob_buf_free(&blobBuffer);
   CMSMEM_FREE_BUF_AND_NULL_PTR(strDataOut);
   
   bcmuLog_debug("Exit: ret=%d", ret);
}

static void handle_getEventStatus(const void *ctx, const void *req, 
         void *method __attribute__((unused)), 
         void *msg)
{
   struct blob_buf blobBuffer = {};
   struct blob_attr *argsTable[ARRAY_SIZE(getEventStatus_policy)] = {};
   struct blob_attr *attrs = (struct blob_attr *)msg;
   uint32_t eventType = 0;
   uint32_t flags = 0;
   char *strDataIn = NULL;
   char *strDataOut = NULL;
   char *resp = NULL;
   UINT32 missingArgsMap = 0;
   BcmRet ret = 0;

   bcmuLog_debug("enter");

   // coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
   if(UBUS_STATUS_OK != blob_buf_init(&blobBuffer, 0))
   {
      bcmuLog_error("Failed to init blobBuffer!");
      return;  //Just return, can't send ubus reply
   }

   blobmsg_parse(getEventStatus_policy, ARRAY_SIZE(getEventStatus_policy), 
               argsTable, blob_data(attrs), 
               blob_len(attrs));

   if(argsTable[0])
      eventType = blobmsg_get_u32(argsTable[0]);
   else
      missingArgsMap |= 0x01;

   if(argsTable[1])
      flags = blobmsg_get_u32(argsTable[1]);
   else
      missingArgsMap |= 0x02;

   if(argsTable[2])
      strDataIn = blobmsg_get_string(argsTable[2]);
   else
      missingArgsMap |= 0x04;

   if (missingArgsMap)
   {
      bcmuLog_error("missing args! 0x%x", missingArgsMap);
      resp = "MISSING ARGS";
      ret = BCMRET_INVALID_ARGUMENTS;
   }
   else
   {
      bcmuLog_debug("eventType=%d flags=0x%x strDataIn=%s.",
                    eventType, flags, strDataIn);

      /*
       * Call common (Z-Bus) handler method.
       */
      ret = zbus_in_getEventStatus(eventType, flags, strDataIn, &strDataOut);
      if (ret == BCMRET_SUCCESS)
      {
         resp = (strDataOut != NULL) ? strDataOut : "";
      }
      else
      {
         resp = "ERROR";
      }
   }

   blobmsg_add_string(&blobBuffer, "strDataOut", resp);  
   blobmsg_add_u32(&blobBuffer, "result", ret);   
   ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req, blobBuffer.head);

   blob_buf_free(&blobBuffer);
   CMSMEM_FREE_BUF_AND_NULL_PTR(strDataOut);
   
   bcmuLog_debug("Exit: ret=%d", ret);
}

static void handle_queryEventStatus(const void *ctx, const void *req, 
         void *method __attribute__((unused)), 
         void *msg)
{
   struct blob_buf blobBuffer = {};
   struct blob_attr *argsTable[ARRAY_SIZE(queryEventStatus_policy)] = {};
   struct blob_attr *attrs = (struct blob_attr *)msg;
   uint32_t eventType = 0;
   uint32_t flags = 0;
   char *strDataIn = NULL;
   char *strDataOut = NULL;
   char *resp = NULL;
   UINT32 missingArgsMap = 0;
   BcmRet ret = 0;

   bcmuLog_debug("enter");

   // coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
   if(UBUS_STATUS_OK != blob_buf_init(&blobBuffer, 0))
   {
      bcmuLog_error("Failed to init blobBuffer!");
      return;  //Just return, can't send ubus reply
   }

   blobmsg_parse(queryEventStatus_policy, ARRAY_SIZE(queryEventStatus_policy), 
               argsTable, blob_data(attrs), 
               blob_len(attrs));
               
   if(argsTable[0])
      eventType = blobmsg_get_u32(argsTable[0]);
   else
      missingArgsMap |= 0x01;

   if(argsTable[1])
      flags = blobmsg_get_u32(argsTable[1]);
   else
      missingArgsMap |= 0x02;

   if(argsTable[2])
      strDataIn = blobmsg_get_string(argsTable[2]);
   else
      missingArgsMap |= 0x04;

   if (missingArgsMap)
   {
      bcmuLog_error("missing args! 0x%x", missingArgsMap);
      resp = "MISSING ARGS";
      ret = BCMRET_INVALID_ARGUMENTS;
   }
   else
   {
      bcmuLog_debug("eventType=%d flags=0x%x strDataIn=%s.",
                    eventType, flags, strDataIn);

      /*
       * Call common (Z-Bus) handler method.
       */
      ret = zbus_in_queryEventStatus(eventType, flags, strDataIn, &strDataOut);
      if (ret == BCMRET_SUCCESS)
      {
         resp = (strDataOut != NULL) ? strDataOut : "";
      }
      else
      {
         resp = "ERROR";
      }
   }

   blobmsg_add_string(&blobBuffer, "strDataOut", resp);  
   blobmsg_add_u32(&blobBuffer, "result", ret);   
   ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req, blobBuffer.head);

   blob_buf_free(&blobBuffer);
   CMSMEM_FREE_BUF_AND_NULL_PTR(strDataOut);
   
   bcmuLog_debug("Exit: ret=%d", ret);
}

int bus_addIntfMethods(void *methodCtx)
{
   ZbusMethodInfo ubusMethod;
   ZbusMethodContext *mctx = methodCtx;
   sysdir_method *method;
   int i = 0;

   if(!mctx)
   {
      bcmuLog_error("invalid parameter");
      return -1;
   }

   method = &sysdir_methods[i];
   while(NULL != method->name)
   {
      memset(&ubusMethod, 0, sizeof(ZbusMethodInfo));
      
      snprintf(ubusMethod.name, ZBUS_METHOD_NAME_LEN - 1, "%s", method->name);
      ubusMethod.intfHandler = method->handler;
      ubusMethod.policy = (void *)method->policy;
      ubusMethod.policyEntries = method->n_policy;
		
      zbusIntf_addMethod(mctx, &ubusMethod);
      method = &sysdir_methods[++i];
   }
	
   bcmuLog_notice("total %d ubus methods added", i);
	
   return 0;
}


