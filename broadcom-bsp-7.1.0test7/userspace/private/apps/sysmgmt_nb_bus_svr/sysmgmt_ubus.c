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
#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "bcm_zbus_intf.h"
#include "bcm_ubus_intf.h"
#include "sysmgmt_md_private.h"

#undef container_of

#include "libubus.h"
#include "libubox/blobmsg_json.h"

typedef struct
{
   char *name;
   const struct blobmsg_policy *policy;
   int n_policy;
   void (*handler)(const void *ctx, const void *req, void *method, void *msg);
}bus_method;

static void wanconf_handler(const void *ctx, const void *req, void *method, void *msg);
static void reload_mcastCtl_handler(const void *ctx, const void *req, void *method, void *msg);

/**
* Input arguments of method wanConf
* Return:
*  name: "result", type: u32
*/
static const struct blobmsg_policy wanconf_policy[ ] = 
{
   [ 0 ] = { .name = "cmd", .type = BLOBMSG_TYPE_STRING },
   [ 1 ] = { .name = "arg", .type = BLOBMSG_TYPE_STRING },
};

/**
* Input arguments of method reloadMcastCtrl
* Now only the first argument is used
* Return:
*  name: "result", type: u32
*/
static const struct blobmsg_policy reloadMcastCtl_policy[ ] = 
{
   [ 0 ] = { .name = "cmd",                .type = BLOBMSG_TYPE_STRING },
   [ 1 ] = { .name = "igmpadmission",      .type = BLOBMSG_TYPE_BOOL },
   [ 2 ] = { .name = "joinforceforward",   .type = BLOBMSG_TYPE_BOOL },
   [ 3 ] = { .name = "igmpmcastifnames",   .type = BLOBMSG_TYPE_STRING },
   [ 4 ] = { .name = "mcastbridgeifnames", .type = BLOBMSG_TYPE_STRING },
};

static bus_method sysmgmt_md_methods[] = 
{
   { 
      .name = "wanConf", 
      .handler = wanconf_handler, 
      .policy = wanconf_policy, 
      .n_policy = ARRAY_SIZE(wanconf_policy),
   },
   { 
      .name = "reloadMcastCtrl", 
      .handler = reload_mcastCtl_handler, 
      .policy = reloadMcastCtl_policy, 
      .n_policy = ARRAY_SIZE(reloadMcastCtl_policy),
   }
};

static int bus_connected_callback(void *v __attribute__((unused)))
{
   /* Now only pop up below info in this callback */
   bcmuLog_notice("sysmgmt_md has connected to ubus");
   
   return 0;
}

static void wanconf_handler(const void *ctx, const void *req, 
            void *method __attribute__((unused)), 
            void *msg)
{
   struct blob_buf blobBuffer = {};
   struct blob_attr *argsTable[ARRAY_SIZE(wanconf_policy)] = {};
   struct blob_attr *attrs = (struct blob_attr *)msg;
   char *cmd = NULL;
   char *opts = NULL;
   BcmRet result = BCMRET_SUCCESS;
   int ret;

   bcmuLog_debug("Enter");
   // coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
   if(0 != blob_buf_init(&blobBuffer, 0))
   {
      bcmuLog_error("Failed to init blobBuffer!");
      return;  //Just return, can't send ubus reply
   }
 
   ret = blobmsg_parse(wanconf_policy, ARRAY_SIZE(wanconf_policy), 
               argsTable, 
               blob_data(attrs), 
               blob_len(attrs));
   if (ret != 0)
   {
      bcmuLog_error("Failed to parse input arguments: ret=%d", ret);
      result = BCMRET_INVALID_ARGUMENTS;
   }
   else
   {
      if(argsTable[0])
      {
         cmd = blobmsg_get_string(argsTable[0]);
      }
      if(argsTable[1])
      {
         opts = blobmsg_get_string(argsTable[1]);
      }
      
      /* Let the underlying API to validate the input arguments */
      result = zbus_in_wanConf(cmd, opts);
   }
   
   blobmsg_add_u32(&blobBuffer, "result", result);
   ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req, blobBuffer.head);
   blob_buf_free(&blobBuffer);

   bcmuLog_debug("Exit: ret=%d", result);
}

static void reload_mcastCtl_handler(const void *ctx, const void *req, 
            void *method __attribute__((unused)), 
            void *msg)
{
   struct blob_buf blobBuffer = {};
   struct blob_attr *argsTable[ARRAY_SIZE(reloadMcastCtl_policy)] = {};
   struct blob_attr *attrs = (struct blob_attr *)msg;
   char *cmd = NULL;
   BcmRet result = BCMRET_SUCCESS;
   int ret;

   bcmuLog_notice("Enter:");

   // coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
   if(0 != blob_buf_init(&blobBuffer, 0))
   {
      bcmuLog_error("Failed to init blobBuffer!");
      return;  //Just return, can't send ubus reply
   }
   
   ret = blobmsg_parse(reloadMcastCtl_policy, ARRAY_SIZE(reloadMcastCtl_policy), 
               argsTable, 
               blob_data(attrs), 
               blob_len(attrs));
   if (ret != 0)
   {
      bcmuLog_error("Failed to parse input arguments: ret=%d", ret);
      result = BCMRET_INVALID_ARGUMENTS;
   }
   else
   {
      /* Only the cmd argumet is used */
      if(argsTable[0] && (cmd = blobmsg_get_string(argsTable[0])))
      {
         result = zbus_in_reloadMcastCtrl(cmd);
      }
      else
      {
         bcmuLog_error("Failed to retrieve the cmd argument");
         result = BCMRET_INVALID_ARGUMENTS;
      }
   }

   blobmsg_add_u32(&blobBuffer, "result", result);
   ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req, blobBuffer.head);
   blob_buf_free(&blobBuffer);

   bcmuLog_notice("Exit: ret=%d", result);
}

int ubus_installCallback(void *busConfig)
{
   ZbusConfig *config = busConfig;

   if(NULL == config)
   {
      bcmuLog_error("Invalid parameter");
      return -1;
   }

   config->busNameAcquiredFp = bus_connected_callback;
   return 0;
}

int ubus_addMethods(void *methodCtx)
{
   ZbusMethodInfo ubusMethod;
   ZbusMethodContext *mctx = methodCtx;
   bus_method *method;
   unsigned int i;

   if(!mctx)
   {
      bcmuLog_error("Invalid parameter");
      return -1;
   }

   for(i = 0; i < ARRAY_SIZE(sysmgmt_md_methods); i++)
   {
      method = &sysmgmt_md_methods[i];
      memset(&ubusMethod, 0, sizeof(ZbusMethodInfo));

      snprintf(ubusMethod.name, ZBUS_METHOD_NAME_LEN - 1, "%s", method->name);
      ubusMethod.intfHandler = method->handler;
      ubusMethod.policy = (void *)method->policy;
      ubusMethod.policyEntries = method->n_policy;
		
      zbusIntf_addMethod(mctx, &ubusMethod);
   }
	
   bcmuLog_notice("Total %d ubus methods added", i);
	
   return 0;
}
