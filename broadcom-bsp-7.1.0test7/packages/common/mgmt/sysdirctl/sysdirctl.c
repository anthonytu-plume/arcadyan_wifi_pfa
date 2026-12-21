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


/*!\file sysdirctl.c
 * \brief A debug app for the sys_directory server.  Allows users to send
 *        various commands to sys_directory.
 */

#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <errno.h>

#include "json_tokener.h"
#include "json_util.h"

#include "bdk.h"
#include "bdk_dbus.h"
#include "bcm_retcodes.h"
#include "cms_util.h"
#include "bcm_ulog.h"
#include "cms_msg.h"
#include "cms_msg_pubsub.h"
#include "bcm_zbus_intf.h"


// Forward declarations
int processPublish(UBOOL8 publish, const char *key, const char *value);
int processPubIntf(UBOOL8 publish, int argc, char **argv);
int processGetIntf(const char *intfName);
int processGetKey(const char *key);
int processGetNs(void);
int processQueryIntf(const char *queryStr);
int processSubscribe(UBOOL8 subscribe, const char *key);
int waitForEvent();


static void usage()
{
   printf("usage: sysdirctl cmd [optional additional args]\n");
   printf("       sysdirctl publish key value\n");
   printf("       sysdirctl unpublish key\n");
   printf("       sysdirctl pubintf intfName compName upstream(0/1) layer2/3(0/1) up(0/1) [ipv4Addr] [netmask] [ipv4Gateway] isIpv6up (0/1) [ipv6GlobalAddr] [ipv6NextHop] [dns] [tags(Default_LAN/WAN)]\n");
   printf("                 publish layer 2 or 3 interface status.  If layer 3, must provide ipv4Addr, netmask, ipv4Gateway, ipv6GlobalAddr, ipv6NextHop and optionally dns, tags\n");
   printf("       sysdirctl unpubintf intfName compName\n");
   printf("       sysdirctl [--wait] subscribe key (optional: wait to be notified)\n");
   printf("       sysdirctl unsubscribe key\n");
   printf("       sysdirctl getintf intfname\n");
   printf("       sysdirctl getkey key\n");
   printf("       sysdirctl getns (get all namespace registrations)\n");
   printf("       sysdirctl queryintf querystring (e.g. \\*, isLayer2=1, isLayer3=1, ipIntfFullPath or fullpath=Device.....)\n");
   exit(-1);
}


int main(int argc, char **argv)
{
   SINT32 r=0;

   /* parse command line args */
   if (argc < 2)
   {
      usage();
   }

   if (!strcasecmp(argv[1], "publish"))
   {
      if (argc != 4)
      {
         printf("Must have 2 args (key value), got %d\n", argc-2);
         usage();
      }
      r = processPublish(TRUE, argv[2], argv[3]);
   }
   else if (!strcasecmp(argv[1], "unpublish"))
   {
      if (argc != 3)
      {
         printf("Must have 1 arg (key), got %d\n", argc-2);
         usage();
      }
      r = processPublish(FALSE, argv[2], "");
   }
   else if (!strcasecmp(argv[1], "pubintf") ||
            !strcasecmp(argv[1], "unpubintf"))
   {
      UBOOL8 pub = (!strcasecmp(argv[1], "pubintf"));
      int minArgs = (pub ? 10 : 4);  // publish requires more args

      printf("got argc=%d pub=%d\n", argc, pub);
      if (argc < minArgs)
      {
         printf("Not enough args, got %d, expected at least %d\n",
                argc-2, minArgs-2);
         usage();
      }
      r = processPubIntf(pub, argc, argv);
   }
   else if (!strcasecmp(argv[1], "--wait") &&
            !strcasecmp(argv[2], "subscribe"))
   {
      // Subscribe to a key, and wait for notification of key value change.
      if (argc != 4)
      {
         printf("Must have 1 arg (key), got %d\n", argc-2);
         usage();
      }
      r = processSubscribe(TRUE, argv[3]);
      if (r)
      {
         printf("Subscribe of %s failed\n", argv[3]);
         return r;
      }
      // Now give up control of main loop to wait for event.
      printf("Now jump into Z-Bus main loop, give up control, and wait for notification...\n");
      fflush(stdout);
      r = waitForEvent();
   }
   else if (!strcasecmp(argv[1], "subscribe"))
   {
      // Subscribe to a key, but do not wait for notification.
      if (argc != 3)
      {
         printf("Must have 1 arg (key), got %d\n", argc-2);
         usage();
      }
      r = processSubscribe(TRUE, argv[2]);
   }
   else if (!strcasecmp(argv[1], "unsubscribe"))
   {
      if (argc != 3)
      {
         printf("Must have 1 arg (key), got %d\n", argc-2);
         usage();
      }
      r = processSubscribe(FALSE, argv[2]);
   }
   else if (!strcasecmp(argv[1], "getintf"))
   {
      if (argc != 3)
      {
         printf("Must have 1 arg (intf), got %d\n", argc-2);
         usage();
      }
      r = processGetIntf(argv[2]);
   }
   else if (!strcasecmp(argv[1], "getkey"))
   {
   if (argc != 3)
      {
         printf("Must have 1 arg (intf), got %d\n", argc-2);
         usage();
      }
      r = processGetKey(argv[2]);
   }
   else if (!strcasecmp(argv[1], "getns"))
   {
      if (argc != 2)
      {
         printf("getns does not take any args\n");
         usage();
      }
      r = processGetNs();
   }
   else if (!strcasecmp(argv[1], "queryintf"))
   {
      if (argc != 3)
      {
         printf("queryintf requires the querystring\n");
         usage();
      }
      r = processQueryIntf(argv[2]);
   }
   else
   {
      printf("Unsupported cmd %s\n", argv[1]);
      usage();
   }

   return r;
}


int processPublish(UBOOL8 publish, const char *key, const char *value)
{
   BcmRet ret;
   char msgBuf[sizeof(CmsMsgHeader)+sizeof(PubSubKeyValueMsgBody)+1024]={0};
   CmsMsgHeader *msg = (CmsMsgHeader *) msgBuf;
   PubSubKeyValueMsgBody *body = (PubSubKeyValueMsgBody *)(msg+1);
   char *valuePtr = (char *)(body+1);
   char *compName = BDK_COMP_SYSDIRCTL;

   // Fill out the parts of the msg structure needed by zbus_out_publishEvent.
   // Kind of silly to fill in a CMS msg, TODO: another version of this func
   // that just takes a sting of key=value.
   msg->type = (publish ? CMS_MSG_PUBLISH_EVENT : CMS_MSG_UNPUBLISH_EVENT);
   msg->flags_event = 1;
   msg->wordData = PUBSUB_EVENT_KEY_VALUE;
   msg->dataLength = sizeof(PubSubKeyValueMsgBody) + strlen(value) + 1; // add null term

   strncpy(body->key, key, sizeof(body->key)-1);
   body->valueLen = strlen(value);

   // BDK does not have limit on value, but this app hardcodes limit of 1024.
   strncpy(valuePtr, value, 1024-1);

   ret = zbus_out_publishEvent(compName, msg);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("publishEvent failed, ret=%d", ret);
      return -1;
   }
   return 0;
}

int processPubIntf(UBOOL8 publish, int argc, char **argv)
{
   char *intfName = argv[2];
   char *compName = argv[3];
   UBOOL8 isUpstream = FALSE;
   UBOOL8 isLayer3 = FALSE;
   UBOOL8 isUp = FALSE;
   char *ipv4Addr = NULL;
   char *netmask = NULL;
   char *ipv4Gateway = NULL;
   UBOOL8 isIpv6Up = FALSE;
   char *ipv6GlobalAddr = NULL;
   char *ipv6NextHop = NULL;
   char *dns = NULL;
   char *tags = NULL;
   UINT32 flags = 0;

   printf("publish=%d intfName=%s compName=%s\n", publish, intfName, compName);
   if (publish)
   {
      isUpstream = !strcmp(argv[4], "1");
      isLayer3 = !strcmp(argv[5], "1");
      isUp = !strcmp(argv[6], "1");
      ipv4Addr = argv[7];
      netmask = argv[8];
      ipv4Gateway = argv[9];
      isIpv6Up = !strcmp(argv[10], "1");
      ipv6GlobalAddr = argv[11];
      ipv6NextHop = argv[12];

      printf("isUpstream=%d isLayer3=%d isUp=%d ipv4Addr=%s netmask=%s ipv4Gateway=%s isIpv6Up=%d ipv6GlobalAddr=%s ipv6NextHop=%s ",
             isUpstream, isLayer3, isUp, ipv4Addr, netmask, ipv4Gateway, isIpv6Up, ipv6GlobalAddr, ipv6NextHop);

      if (argc > 13)
      {
         dns = argv[13];
         printf("dns=%s ", dns);
      }
      printf("\n");

      if (argc > 14)
      {
         tags = argv[14];
         printf("tags=%s ", tags);
      }
      printf("\n");

      if (argc > 15)
         printf("Too many args for publish, extra args ignored (starting from %s)\n", argv[15]);
   }
   else
   {
      if (argc > 4)
         printf("Too many args for unpublish, extra args ignored (starting from %s)\n", argv[4]);

      flags |= ZBUS_FLAG_UNPUBLISH;
   }

   // Now we got all the args in convient variables, build up the JSON msg.
   // See also zbusUtil_encodePubSubInterfaceMsgBodyToJson
   {
      json_object *obj = NULL;
      const char *strDataOut = NULL;
      UINT32 eventType = PUBSUB_EVENT_INTERFACE;
      BcmRet ret = BCMRET_INTERNAL_ERROR;

      // Allocate the top level container object for all params.
      obj = json_object_new_object();
      json_object_object_add(obj, "pubCompName", json_object_new_string(compName));
      json_object_object_add(obj, "intfName", json_object_new_string(intfName));
      json_object_object_add(obj, "isUpstream", json_object_new_boolean(isUpstream));
      if (isLayer3)
      {
         json_object_object_add(obj, "isLayer3", json_object_new_boolean(1));
         json_object_object_add(obj, "isIpv4Up", json_object_new_boolean(isUp));
         if (isUp)
            json_object_object_add(obj, "isIpv4Enabled", json_object_new_boolean(isUp));
         json_object_object_add(obj, "ipv4Addr", json_object_new_string(ipv4Addr));
         json_object_object_add(obj, "ipv4Netmask", json_object_new_string(netmask));
         json_object_object_add(obj, "ipv4Gateway", json_object_new_string(ipv4Gateway));

         json_object_object_add(obj, "isIpv6Up", json_object_new_boolean(isIpv6Up));
         if (isIpv6Up)
            json_object_object_add(obj, "isIpv6Enabled", json_object_new_boolean(isIpv6Up));
         json_object_object_add(obj, "ipv6GlobalAddr", json_object_new_string(ipv6GlobalAddr));
         json_object_object_add(obj, "ipv6NextHop", json_object_new_string(ipv6NextHop));

         if (dns != NULL)
            json_object_object_add(obj, "dnsServers", json_object_new_string(dns));
      }
      else
      {
         json_object_object_add(obj, "isLayer2", json_object_new_boolean(1));
         json_object_object_add(obj, "isLinkUp", json_object_new_boolean(isUp));
      }
      if (tags != NULL)
         json_object_object_add(obj, "tags", json_object_new_string(tags));

      strDataOut = json_object_to_json_string(obj);

      // Send it out
      ret = zbus_out_publishEventGeneric(compName, 0, eventType, flags,
                                         strDataOut);
      if (ret != BCMRET_SUCCESS)
         printf("Publish %s failed, ret=%d", strDataOut, ret);

      json_object_put(obj);  // release mem for the JSON obj and strDataOut
   }

   return 0;
}

int processGetIntf(const char *intfName)
{
   BcmRet ret;
   char msgBuf[sizeof(CmsMsgHeader)+sizeof(PubSubInterfaceMsgBody)]={0};
   CmsMsgHeader *msg = (CmsMsgHeader *) msgBuf;
   CmsMsgHeader *msgResp = NULL;
   PubSubInterfaceMsgBody *body = (PubSubInterfaceMsgBody *)(msg+1);

   // Fill out the parts of the msg structure needed by zbus
   msg->type = CMS_MSG_GET_EVENT_STATUS;
   // msg->src = EID_SYSDIRCTL;  sysdirctl does not have an EID, but probably not needed anyways.
   msg->dst = EID_SYS_DIRECTORY;
   msg->flags_request = 1;
   msg->wordData = PUBSUB_EVENT_INTERFACE;
   msg->dataLength = sizeof(PubSubInterfaceMsgBody);

   // When we send out the request, we only need to fill in the intfName.
   strncpy(body->intfName, intfName, sizeof(body->intfName)-1);
   body->intfName[sizeof(body->intfName)-1] = '\0';

   // TODO: we need a generic version of this call which takes JSON strings, not CMS msg.
   ret = zbus_out_getEventStatus(msg, &msgResp);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("publishEvent failed, ret=%d", ret);
      return -1;
   }

   if (msgResp->dataLength != sizeof(PubSubInterfaceMsgBody))
   {
      printf("Unexpected length in response, got %d, expected %zu\n",
             msgResp->dataLength, sizeof(PubSubInterfaceMsgBody));
      CMSMEM_FREE_BUF_AND_NULL_PTR(msgResp);
      return -1;
   }

   // point to the returned data
   body = (PubSubInterfaceMsgBody *)(msgResp+1);
   printf("Got interface status for %s\n", intfName);
   printf("  Published by = %s\n", body->pubCompName);
   printf("  isUpStream   = %d\n", body->isUpstream);
   printf("  isLayer3     = %d\n", body->isLayer3);
   printf("  isLayer2     = %d\n", body->isLayer2);
   if (body->isLayer3)
   {
      printf("  isIpv4Enabled= %d\n", body->isIpv4Enabled);
      if (body->isIpv4Enabled)
      {
         printf("  isIpv4Up     = %d\n", body->isIpv4Up);
         if (body->isIpv4Up)
            printf("  ipv4Addr/netmask = %s/%s\n", body->ipv4Addr, body->ipv4Netmask);
      }

      printf("  isIpv6Enabled= %d\n", body->isIpv6Enabled);
      if (body->isIpv6Enabled)
      {
         printf("  isIpv6Up     = %d\n", body->isIpv6Up);
         if (body->isIpv6Up)
         {
            printf("  ipv6GlobalAddr = %s\n", body->ipv6GlobalAddr);
            printf("  ipv6NextHop = %s\n", body->ipv6NextHop);
         }
      }

      printf("  dnsServers   = %s\n", body->dnsServers);
   }
   else
   {
      printf("  isLinkUp     = %d\n", body->isLinkUp);
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(msgResp);
   return 0;
}

int processGetKey(const char *key)
{
   BcmRet ret;
   char msgBuf[sizeof(CmsMsgHeader)+sizeof(PubSubKeyValueMsgBody)]={0};
   CmsMsgHeader *msg = (CmsMsgHeader *) msgBuf;
   CmsMsgHeader *msgResp = NULL;
   PubSubKeyValueMsgBody *body = (PubSubKeyValueMsgBody *)(msg+1);
   char *valuePtr = NULL;


   // Fill out the parts of the msg structure needed by zbus_out_publishEvent.
   // Kind of silly to fill in a CMS msg, TODO: another version of this func
   // that just takes the key string.
   msg->type = CMS_MSG_GET_EVENT_STATUS;
   msg->flags_request = 1;
   msg->wordData = PUBSUB_EVENT_KEY_VALUE;
   msg->dataLength = sizeof(PubSubKeyValueMsgBody); // no value, just key body
   strncpy(body->key, key, sizeof(body->key)-1);

   ret = zbus_out_getEventStatus(msg, &msgResp);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("getEventStatus failed, ret=%d", ret);
      return -1;
   }

   // sanity check the length
   if (msgResp->dataLength < sizeof(PubSubKeyValueMsgBody))
   {
      printf("response msg body too small, got %d, expected at least %zu\n",
             msgResp->dataLength, sizeof(PubSubKeyValueMsgBody));
      CMSMEM_FREE_BUF_AND_NULL_PTR(msgResp);
      return -1;
   }

   // set the pointers to the response msg.
   body = (PubSubKeyValueMsgBody *)(msgResp+1);
   valuePtr = (char *) (body+1);
   printf("Got key: %s valueLen=%d\n", body->key, body->valueLen);
   if (body->valueLen > 0)
   {
      printf("Value: %s\n", valuePtr);
   }
   else
   {
      // Even if not published, value probably has at least a termination null.
      printf("no value (not published yet?)");
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(msgResp);
   return 0;

}

int processGetNs()
{
   BcmRet ret;
   char *strResult = NULL;

   // DBus does not like a null or empty string arg, so just pass in "ALL",
   // which will be ignored by sys_directory anyways.  In the future, we can
   //  pass in a fullpath and get back the component which owns that namespace.
   ret = zbus_out_getNamespaces("ALL", &strResult);
   if (ret == BCMRET_SUCCESS)
   {
      printf("Namespaces (and MDM owners): \n");
      printf("%s\n\n", strResult);
      CMSMEM_FREE_BUF_AND_NULL_PTR(strResult);
   }
   else
   {
      printf("Error while getting namespaces, ret=%d", ret);
      // There is a chance that the strResult is non-NULL with ret != BCMRET_SUCCESS.
      CMSMEM_FREE_BUF_AND_NULL_PTR(strResult);
   }
   return 0;
}

int processQueryIntf(const char *queryStr)
{
   UINT32 flags = 0;
   char *respStr = NULL;
   BcmRet ret;

   ret = zbus_out_queryEventStatusGeneric(PUBSUB_EVENT_INTERFACE, flags,
                                          queryStr, &respStr);
   if (ret != BCMRET_SUCCESS)
   {
      printf("queryEventStatus (%s) failed, ret=%d\n", queryStr, ret);
      // There is a chance that the respStr is non-NULL with ret != BCMRET_SUCCESS.
      CMSMEM_FREE_BUF_AND_NULL_PTR(respStr);
      return -1;
   }

   printf("Result: %s\n", respStr);
   CMSMEM_FREE_BUF_AND_NULL_PTR(respStr);
   return 0;
}

int processSubscribe(UBOOL8 subscribe, const char *key)
{
   BcmRet ret;
   CmsMsgHeader *msgResp=NULL;
   char msgBuf[sizeof(CmsMsgHeader)+sizeof(PubSubKeyValueMsgBody)+1]={0};
   CmsMsgHeader *msg = (CmsMsgHeader *) msgBuf;
   PubSubKeyValueMsgBody *body = (PubSubKeyValueMsgBody *)(msg+1);
   char *valuePtr = (char *)(body+1);
   char *compName = BDK_COMP_SYSDIRCTL;

   // Fill out the parts of the msg structure needed by zbus_out_publishEvent.
   // Kind of silly to fill in a CMS msg, TODO: another version of this func
   // that just takes a sting of key=value.
   msg->type = (subscribe ? CMS_MSG_SUBSCRIBE_EVENT : CMS_MSG_UNSUBSCRIBE_EVENT);
   msg->flags_request = (subscribe ? 1 : 0);  // subscribe is a request/response
   msg->flags_event = (subscribe ? 0 : 1);  // unsubscribe is an event
   msg->wordData = PUBSUB_EVENT_KEY_VALUE;
   msg->dataLength = sizeof(PubSubKeyValueMsgBody) + 1; // add null term

   strncpy(body->key, key, sizeof(body->key)-1);
   body->valueLen = 0;

   ret = zbus_out_subscribeEvent(compName, msg, &msgResp);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("subscribeEvent failed, ret=%d", ret);
      return -1;
   }
   
   if (msg->type == CMS_MSG_SUBSCRIBE_EVENT)
   {
      body = (PubSubKeyValueMsgBody *)(msgResp+1);
      valuePtr = (char *)(body+1);
      if (body->valueLen == 0)
      {
         printf("Got response with 0 valueLen (key=%s)\n", body->key);
      }
      else
      {
         printf("Got response %s=%s\n", body->key, valuePtr);
      }
      cmsMem_free(msgResp);
   }
   return 0;
}


void processNotifyEvent(void *ctxData __attribute__((unused)), CmsMsgHeader *msg)
{
   PubSubKeyValueMsgBody *keyValueBody = (PubSubKeyValueMsgBody *)(msg+1);

   printf("Received notifyEvent callback!!\n");
   printf("key=%s valueLen=%d value=%s\n\n",
          keyValueBody->key, keyValueBody->valueLen, (char *)(keyValueBody+1));
   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   return;
}

int processTimeoutFunc(void *ctxData __attribute__((unused)))
{
   static UINT32 count=0;
   CmsTimestamp ts;
   cmsTms_get(&ts);

   printf("[%03u:%03u] Received timeout callback (count=%d)\n",
          ts.sec % 1000, ts.nsec / NSECS_IN_MSEC, count++);
   return 0;
}

ZbusMethodContext *methodCtx=NULL;

int waitForEvent()
{
   BcmRet ret;
   ZbusConfig zbusConfig;

   memset(&zbusConfig, 0, sizeof(zbusConfig));
   // For now, support D-Bus only by filling out just the D-Bus fields.
   // TODO: verify on U-Bus.
   snprintf(zbusConfig.busName, sizeof(zbusConfig.busName), SYSDIRCTL_BUS_NAME);
   snprintf(zbusConfig.intfName, sizeof(zbusConfig.intfName), SYSDIRCTL_INTERFACE_NAME);
   snprintf(zbusConfig.objPath, sizeof(zbusConfig.objPath), SYSDIRCTL_OBJECT_PATH);
   zbusConfig.msgFd = -1;
   zbusConfig.processNotifyEventFp = processNotifyEvent;
   // While we are waiting for the event notification, we can demonstrate the
   // periodic timer callback feature, every 15 seconds.
   zbusConfig.periodicTimeoutMs = 15 * MSECS_IN_SEC;
   zbusConfig.periodicTimeoutFp = processTimeoutFunc;

   // Fill in method context, just the notify method is needed.
   zbusIntf_getMethodBuilder(&methodCtx);
   zbusIntf_addNotifyMethod(methodCtx);

   ret = zbusIntf_init(&zbusConfig, methodCtx);
   if (ret != BCMRET_SUCCESS)
   {
      printf("zbusIntf_init failed, ret=%d\n", ret);
      exit(-1);
   }

   // Now we give up control of the main loop and wait to be notified of
   // change in the key we subscribed to.
   zbusIntf_mainLoop();
   return 0;
}

