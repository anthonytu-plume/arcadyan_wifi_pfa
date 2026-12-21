/***********************************************************************
 *
 *  Copyright (c) 2022  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard 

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

#include "firewalld.h"
#include "bcm_zbus_intf.h"
#include "bcm_ubus_intf.h"
#include <libubox/blobmsg_json.h>


extern SpdRet fwsIptables_set(const char *rule, const char *container);

static const struct blobmsg_policy hostRule_policy[] =
{
   [0] = { .name = "name", .type = BLOBMSG_TYPE_STRING },
   [1] = { .name = "rule", .type = BLOBMSG_TYPE_STRING },
};

#if 0
static const struct blobmsg_policy hostRule_out_policy[] =
{
   [0] = { .name = "result", .type = BLOBMSG_TYPE_INT32 },
   [1] = { .name = "errorStr", .type = BLOBMSG_TYPE_STRING },
};
#endif

static const struct blobmsg_policy dumpRule_policy[] =
{
};

static const struct blobmsg_policy ipsetRule_policy[] =
{
   [0] = { .name = "rule", .type = BLOBMSG_TYPE_STRING },
};

static void ubus_setHostIptablesRule(const void *ctx, const void *req,
                                     void *method, void *msg)
{
   struct blob_attr *blogMsg = (struct blob_attr*)msg;
   struct blob_attr *argsTable[ARRAY_SIZE(hostRule_policy)] = {};
   struct blob_buf blobBuffer = {};
   char *name, *rule;
   char resp[BUFLEN_128] = {0};
   SpdRet ret = SPDRET_SUCCESS;

   cmsLog_debug("%p, %p, %p, %p", ctx, req, method, msg);

   // coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
   if (blob_buf_init(&blobBuffer, 0) != UBUS_STATUS_OK)
   {
      cmsLog_error("Failed to init blobBuffer!");
      return;  //Just return, can't send ubus reply
   }

   if (blobmsg_parse(hostRule_policy, ARRAY_SIZE(hostRule_policy),
                     argsTable, blob_data(blogMsg), blob_len(blogMsg)) != 0)
   {
      cmsLog_error("Failed to parse paramList");
      return;
   }

   name = blobmsg_get_string(argsTable[0]);
   rule = blobmsg_get_string(argsTable[1]);

   ret = fwsIptables_set(rule, name);

   if (ret != SPDRET_SUCCESS)
   {
      cmsLog_error("fail to execute<%s> for <%s>", rule, name);
      snprintf(resp, sizeof(resp), "cmd<%s> failed", rule);
   }

   blobmsg_add_u32(&blobBuffer, "result", ret);
   blobmsg_add_string(&blobBuffer, "errorStr", resp);

   ubus_send_reply((struct ubus_context *)ctx,
                   (struct ubus_request_data *)req, blobBuffer.head);

   blob_buf_free(&blobBuffer);
}

static void runCmd(const char *cmd, struct blob_buf *blobBuffer)
{
   char buf[BUFLEN_1024]={0};
   FILE *fp;
   int rc;

   fp = popen(cmd, "r");

   if (fp == NULL)
   {
      cmsLog_error("fail to run <%s>", cmd);
      return;
   }

   memset(buf, 0, sizeof(buf));
   while (fgets(buf, sizeof(buf), fp) != NULL)
   {
      if (strlen(buf) > 0)
      {
         cmsLog_debug("%s", buf);
         blobmsg_add_string(blobBuffer, "", buf);
      }
   }

   rc = pclose(fp);

   if (WEXITSTATUS(rc) != 0)
   {
      cmsLog_error("fail to run: %s", cmd);
   }
}

static void ubus_dumpIptablesRules(const void *ctx, const void *req,
                                   void *method __attribute__((unused)), void *msg __attribute__((unused)))
{
   struct blob_buf blobBuffer = {};
   void *blobArray;

   // coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
   if (blob_buf_init(&blobBuffer, 0) != UBUS_STATUS_OK)
   {
      cmsLog_error("Failed to init blobBuffer!");
      return;  //Just return, can't send ubus reply
   }

#ifndef SUPPORT_NF_TABLES
   blobArray = blobmsg_open_array(&blobBuffer, "filter table INPUT chain");
   runCmd("iptables -t filter -L INPUT -n", &blobBuffer);
   blobmsg_close_array(&blobBuffer, blobArray);

   blobArray = blobmsg_open_array(&blobBuffer, "filter table FORWARD chain");
   runCmd("iptables -t filter -L FORWARD -n", &blobBuffer);
   blobmsg_close_array(&blobBuffer, blobArray);

   blobArray = blobmsg_open_array(&blobBuffer, "filter table OUTPUT chain");
   runCmd("iptables -t filter -L OUTPUT -n", &blobBuffer);
   blobmsg_close_array(&blobBuffer, blobArray);

   blobArray = blobmsg_open_array(&blobBuffer, "nat table PREROUTING chain");
   runCmd("iptables -t nat -L PREROUTING -n", &blobBuffer);
   blobmsg_close_array(&blobBuffer, blobArray);

   blobArray = blobmsg_open_array(&blobBuffer, "nat table INPUT chain");
   runCmd("iptables -t nat -L INPUT -n", &blobBuffer);
   blobmsg_close_array(&blobBuffer, blobArray);

   blobArray = blobmsg_open_array(&blobBuffer, "nat table OUTPUT chain");
   runCmd("iptables -t nat -L OUTPUT -n", &blobBuffer);
   blobmsg_close_array(&blobBuffer, blobArray);

   blobArray = blobmsg_open_array(&blobBuffer, "nat table POSTROUTING chain");
   runCmd("iptables -t nat -L POSTROUTING -n", &blobBuffer);
   blobmsg_close_array(&blobBuffer, blobArray);

   blobArray = blobmsg_open_array(&blobBuffer, "mangle table PREROUTING chain");
   runCmd("iptables -t mangle -L PREROUTING -n", &blobBuffer);
   blobmsg_close_array(&blobBuffer, blobArray);

   blobArray = blobmsg_open_array(&blobBuffer, "mangle table INPUT chain");
   runCmd("iptables -t mangle -L INPUT -n", &blobBuffer);
   blobmsg_close_array(&blobBuffer, blobArray);

   blobArray = blobmsg_open_array(&blobBuffer, "mangle table FORWARD chain");
   runCmd("iptables -t mangle -L FORWARD -n", &blobBuffer);
   blobmsg_close_array(&blobBuffer, blobArray);

   blobArray = blobmsg_open_array(&blobBuffer, "mangle table OUTPUT chain");
   runCmd("iptables -t mangle -L OUTPUT -n", &blobBuffer);
   blobmsg_close_array(&blobBuffer, blobArray);

   blobArray = blobmsg_open_array(&blobBuffer,
                                  "mangle table POSTROUTING chain");
   runCmd("iptables -t mangle -L POSTROUTING -n", &blobBuffer);
   blobmsg_close_array(&blobBuffer, blobArray);
#else
   blobArray = blobmsg_open_array(&blobBuffer, "nftable all chains");
   runCmd("nft list chains", &blobBuffer);
   blobmsg_close_array(&blobBuffer, blobArray);
#endif

   ubus_send_reply((struct ubus_context *)ctx,
                   (struct ubus_request_data *)req, blobBuffer.head);

   blob_buf_free(&blobBuffer);
}

static SpdRet executeIpsetCmd(const char *rule)
{
   char buf[BUFLEN_1024];
   FILE *fp;
   int rc;
   SpdRet ret = SPDRET_SUCCESS;

   if (!rule)
   {
      ret = SPDRET_INVALID_ARGUMENT;
      goto out;
   }

   if (strncmp(rule, "ipset ", 6) != 0 ||
       strlen(rule) >= sizeof(buf) ||
       strpbrk(rule, ";&|`$()<>\\\"'\n\r") != NULL)
   {
      cmsLog_error("reject unsafe ipset rule<%s>", rule);
      ret = SPDRET_INVALID_ARGUMENT;
      goto out;
   }

   fp = popen(rule, "r");

   if (fp == NULL)
   {
      ret = SPDRET_INTERNAL_ERROR;
      goto out;
   }

   memset(buf, 0, sizeof(buf));
   while (fgets(buf, sizeof(buf), fp) != NULL)
   {
      if (strlen(buf) > 0)
      {
         cmsLog_debug("%s", buf);
      }
   }

   rc = pclose(fp);

   if (WEXITSTATUS(rc) != 0)
   {
      cmsLog_error("fail cmd<%s> rc<%d>", rule, rc);
      ret = SPDRET_INTERNAL_ERROR;
   }

out:
   return ret;
}

static void ubus_setIpsetRule(const void *ctx, const void *req,
                              void *method, void *msg)
{
   struct blob_attr *blogMsg = (struct blob_attr*)msg;
   struct blob_attr *argsTable[ARRAY_SIZE(ipsetRule_policy)] = {};
   char *rule;
   SpdRet ret = SPDRET_SUCCESS;

   cmsLog_debug("%p, %p, %p, %p", ctx, req, method, msg);

   if (blobmsg_parse(ipsetRule_policy, ARRAY_SIZE(ipsetRule_policy),
                     argsTable, blob_data(blogMsg), blob_len(blogMsg)) != 0)
   {
      cmsLog_error("Failed to parse paramList");
      return;
   }

   rule = blobmsg_get_string(argsTable[0]);

   ret = executeIpsetCmd(rule);

   if (ret != SPDRET_SUCCESS)
   {
      cmsLog_error("fail to execute<%s>", rule);
   }
}

void bus_addCustomMethod(const void *methodCtx)
{
   ZbusMethodContext *mctx = (ZbusMethodContext *)methodCtx;
   ZbusMethodInfo customMethod;

   memset(&customMethod, 0, sizeof(customMethod));
   snprintf(customMethod.name, sizeof(customMethod.name),
            "bcm_setHostIptablesRule");
   customMethod.intfHandler = ubus_setHostIptablesRule;
   customMethod.policy = hostRule_policy;
   customMethod.policyEntries = ARRAY_SIZE(hostRule_policy);
   zbusIntf_addMethod(mctx, &customMethod);

   memset(&customMethod, 0, sizeof(customMethod));
   snprintf(customMethod.name, sizeof(customMethod.name),
            "bcm_dumpIptablesRules");
   customMethod.intfHandler = ubus_dumpIptablesRules;
   customMethod.policy = dumpRule_policy;
   customMethod.policyEntries = ARRAY_SIZE(dumpRule_policy);
   zbusIntf_addMethod(mctx, &customMethod);

   memset(&customMethod, 0, sizeof(customMethod));
   snprintf(customMethod.name, sizeof(customMethod.name), "bcm_setIpsetRule");
   customMethod.intfHandler = ubus_setIpsetRule;
   customMethod.policy = ipsetRule_policy;
   customMethod.policyEntries = ARRAY_SIZE(ipsetRule_policy);
   zbusIntf_addMethod(mctx, &customMethod);
}

void bus_addCustomHandler(void)
{
}

void bus_cleanupCustomHandler(void)
{
}
