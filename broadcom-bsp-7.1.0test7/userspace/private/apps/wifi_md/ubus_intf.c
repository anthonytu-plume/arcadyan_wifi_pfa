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

#include "cms_phl.h"
#include "cms_util.h"
#include "cms_msg.h"
#include "cms_lck.h"
#include "cms_obj.h"

#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "bcm_zbus_intf.h"
#include "bcm_ubus_intf.h"
#include "os_defs.h"
#include "wifi_config.h"
#include "wifi_md_zbus.h"

#include "libubus.h"
#include "libubox/blobmsg_json.h"

typedef struct
{
   char *name; //char * and char name[]
   const struct blobmsg_policy *policy;
   int n_policy;
   void (*handler)(const void *ctx, const void *req, void *method, void *msg);
}wifi_md_method;

static struct blob_buf blob_buffer;

/*There are there ways to get ubus context:
* - install busNameAcquiredFp callback
* - use API ubusIntf_getOutboundHandle, it will return bus context, blob buffer of
*   ubus_intf module and object id
* - incoming call carries bus context
*/
static struct ubus_context *bus_context = NULL;

extern unsigned int radio_count;
extern unsigned int radioCaps[8];

static void get_wificaps_handler(const void *ctx, const void *req, void *method, void *msg);

static wifi_md_method wifi_md_methods[] =
{
   {
      .name = "getWiFiCaps",
      .handler = get_wificaps_handler,
      .policy = NULL,
      .n_policy = 0,
   },
   {
      .name = NULL,
   }
};


static void get_wificaps_handler(const void *ctx, const void *req, void *method, void *msg)
{
   void *tbl;
   int ret;

   bcmuLog_notice("enter..");

   blob_buf_init(&blob_buffer, 0);
   blobmsg_add_u32(&blob_buffer, "radioNum", radio_count);

   tbl = blobmsg_open_table(&blob_buffer, "radioCaps");
   for (int i = 0 ; i < radio_count ; i++)
   {
      char name[16] = {0};
      snprintf(name, sizeof(name) - 1, "wl%d", i);
      blobmsg_add_u32(&blob_buffer, name, radioCaps[i]);
   }
   blobmsg_close_table(&blob_buffer, tbl);

   ret = ubus_send_reply((struct ubus_context *)ctx,
      (struct ubus_request_data *)req,
      blob_buffer.head);
   bcmuLog_notice("send reply: %s", ubus_strerror(ret));
}

static int bus_connected_callback(void *v)
{
   bcmuLog_notice("connected to ubus. v=%p", v);
   bus_context = v;
   return 0;
}

int bus_initConfig(void *busConfig)
{
   ZbusConfig *config = busConfig;

   wifi_config_init();

   if(NULL == config)
   {
      bcmuLog_error("invalid parameter");
      return -1;
   }

   config->busNameAcquiredFp = bus_connected_callback;
   return 0;
}

int bus_addIntfMethods(void *methodCtx)
{
   ZbusMethodInfo ubusMethod;
   ZbusMethodContext *mctx = methodCtx;
   wifi_md_method *method;
   int i = 0;

   if(!mctx)
   {
      bcmuLog_error("invalid parameter");
      return -1;
   }

   method = &wifi_md_methods[i];
   while(NULL != method->name)
   {
      memset(&ubusMethod, 0, sizeof(ZbusMethodInfo));
      
      snprintf(ubusMethod.name, ZBUS_METHOD_NAME_LEN - 1, "%s", method->name);
      ubusMethod.intfHandler = method->handler;
      ubusMethod.policy = (void *)method->policy;
      ubusMethod.policyEntries = method->n_policy;

      zbusIntf_addMethod(mctx, &ubusMethod);
      method = &wifi_md_methods[++i];
   }

   bcmuLog_notice("total %d ubus methods added", i);

   return 0;
}

