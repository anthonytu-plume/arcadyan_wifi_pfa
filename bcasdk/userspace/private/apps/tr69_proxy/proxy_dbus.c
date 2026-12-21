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

#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <gio/gio.h>
#include <glib-unix.h>

#include "bcm_retcodes.h"
#include "bcm_comp_md.h"
#include "bcm_zbus_intf.h"
#include "bcm_dbus_intf.h"
#include "bcm_ulog.h"
#include "cms_util.h"
#include "cms_msg_modsw.h"
#include "openplat.h"
#include "bdk_dbus.h"

#include "proxy_dbus.h"
#include "proxy_zbus.h"


/* Introspection data for the service we are exporting */
const gchar proxy_introspection_xml[] =
  "<node>"
  "  <interface name='" TR69_PROXY_INTERFACE_NAME "'>"
  "    <method name='ChangeDuStateCompleteResponse'>"
  "      <arg direction='in' type='a*' name='responseInfo'>"
  "        <doc:doc><doc:summary>"
  "          An array of DU affected along with the following information: \
resolved, startTime, endTime, (and a bunch of fields that you have). \
In the case of an Install, this is the DU that was created. \
In the case of an Update, this is the DU that was updated. \
In the case of an Uninstall, this is the DU that was removed"
  "        </doc:summary></doc:doc>"
  "      </arg>"
  "      <arg direction='in' type='u' name='numOfResponses'>"
  "        <doc:doc><doc:summary>"
  "          Number of deployment unit responses in array"
  "        </doc:summary></doc:doc>"
  "      </arg>"
  "      <arg direction='out' type='s' name='faultString'>"
  "        <doc:doc><doc:summary>"
  "          Text description (up to 256 bytes) of faultCode or success"
  "        </doc:summary></doc:doc>"
  "      </arg>"
  "      <arg direction='out' type='u' name='faultCode'>"
  "        <doc:doc><doc:summary>"
  "          Fault code defined by BcmRet enum in bcm_retcodes.h"
  "        </doc:summary></doc:doc>"
  "      </arg>"
  "      <doc:doc><doc:description>"
  "        This method is called by openplat_md in response to ChangeDuState request made by the system to report the status of the request."
  "      </doc:description></doc:doc>"
  "    </method>"
  "  </interface>"
  "</node>";


extern void *msgHandle;
GDBusProxy *ops_proxy = NULL;

static void changeDuStateCompleteResponse(GVariant *parameters,
                                          GDBusMethodInvocation *invocation,
                                          const gchar *sender);

static METHOD_SENDER_INFO proxy_methods[] =
{
   {
      "ChangeDuStateCompleteResponse",
      changeDuStateCompleteResponse
   },
};


static BcmRet getOpsProxyHandle(void)
{
   ZbusAddr dest;

   snprintf(dest.busName, sizeof(dest.busName), "%s", OPENPLAT_MD_BUS_NAME);
   snprintf(dest.objPath, sizeof(dest.objPath), "%s", OPENPLAT_MD_OBJECT_PATH);
   snprintf(dest.intfName, sizeof(dest.intfName), "%s",
            OPENPLAT_MD_MODSW_INTERFACE);

   ops_proxy = dbusIntf_getOutboundHandle(&dest);
   if (ops_proxy == NULL)
   {
      bcmuLog_error("could not get handle to %s", dest.busName);
      return BCMRET_INTERNAL_ERROR;
   }

   return BCMRET_SUCCESS;
}

/* Return the unique name that currently owns OPENPLAT_MD_BUS_NAME, or NULL.
 * Asks the bus daemon directly.  Do NOT use a GDBusProxy to openplat_md here:
 * g_dbus_proxy_new_sync() calls into openplat_md, whose main thread is blocked
 * waiting for our reply to ChangeDuStateCompleteResponse -> deadlock until the
 * 25s DBus timeout. */
static gchar *getOpsNameOwner(GDBusConnection *conn)
{
   GError *error = NULL;
   GVariant *res;
   gchar *owner = NULL;

   res = g_dbus_connection_call_sync(conn,
            "org.freedesktop.DBus", "/org/freedesktop/DBus",
            "org.freedesktop.DBus", "GetNameOwner",
            g_variant_new("(s)", OPENPLAT_MD_BUS_NAME),
            G_VARIANT_TYPE("(s)"), G_DBUS_CALL_FLAGS_NONE,
            2000 /* ms; daemon replies immediately */, NULL, &error);
   if (res == NULL)
   {
      bcmuLog_error("GetNameOwner(%s) failed: %s", OPENPLAT_MD_BUS_NAME,
                    error ? error->message : "unknown");
      g_clear_error(&error);
      return NULL;
   }
   g_variant_get(res, "(s)", &owner);
   g_variant_unref(res);
   return owner;
}

static void changeDuStateCompleteResponse(GVariant *parameters,
                                    GDBusMethodInvocation *invocation,
                                    const gchar *sender)
{
   BcmRet ret = BCMRET_SUCCESS;
   const gchar *operation=NULL, *URL=NULL, *UUID=NULL, *DUlist=NULL;
   const gchar *version=NULL, *currentState=NULL, *EUlist=NULL;
   const gchar *startTime=NULL, *completeTime=NULL, *endpointId=NULL;
   gboolean   resolved = 0;
   guint16    reqId = 0;
   gint32     faultCode = 0;
   gint32 num_du_resp = 0, counter = 0, i = 0;
   gchar *response = NULL;
   GVariantIter *iter = NULL;
   CmsEntityId eid = EID_INVALID;
   DUresponseStateChangedMsgBody *pdu_resp = NULL;
   CmsMsgHeader *msg = NULL;
   gchar *authorized_sender = NULL;

   /* Authz gate: only openplat_md (owner of OPENPLAT_MD_BUS_NAME) may call this. */
   authorized_sender =
      getOpsNameOwner(g_dbus_method_invocation_get_connection(invocation));
   if (sender == NULL || authorized_sender == NULL ||
       g_strcmp0(sender, authorized_sender) != 0)
   {
      g_free(authorized_sender);
      bcmuLog_error("reject ChangeDuStateCompleteResponse from unauthorized sender <%s>",
                    sender ? sender : "(null)");
      response = g_strdup_printf("Unauthorized sender");
      ret = BCMRET_INVALID_ARGUMENTS;
      goto out;
   }
   g_free(authorized_sender);

   /* retrieve array of parameters */
   g_variant_get (parameters, "(a*u)", &iter, &num_du_resp);

   /* get number of DU packages  */
   counter = g_variant_iter_n_children (iter);

   if (counter != num_du_resp)
   {
      /* something is really wrong */
      response = g_strdup_printf("Number of DUs %u is different with number of children %u in params",
                                 num_du_resp, counter);
      ret = BCMRET_INVALID_ARGUMENTS;
      goto out;
   }

   msg = cmsMem_alloc(sizeof(CmsMsgHeader) +
                      (sizeof(DUresponseStateChangedMsgBody) * counter),
                      ALLOC_ZEROIZE);
   if (msg == NULL)
   {
      response = g_strdup_printf("Could not allocate response msg!");
      ret = BCMRET_RESOURCE_EXCEEDED;
      goto out;
   }

   /* fill in response msg header */
   msg->type = (CmsMsgType) CMS_MSG_RESPONSE_DU_STATE_CHANGE;
   msg->src = EID_TR69_PROXY;
   msg->dataLength = sizeof(DUresponseStateChangedMsgBody) * counter;
   msg->wordData = 1; /* just one response in this message */

   /* point to the 1st DU in response message */
   pdu_resp = (DUresponseStateChangedMsgBody *) (msg + 1);

   /* loop through list of DUs  */
   for (i = 0;
        i < counter &&
        g_variant_iter_loop (iter, "(&s&s&s&s&s&sb&s&s&siq&s)",
                             &operation, &URL, &UUID,
                             &DUlist, &version,
                             &currentState, &resolved,
                             &EUlist, &startTime, &completeTime,
                             &faultCode, &reqId, &endpointId);
        i++, pdu_resp++)
   {
      cmsUtl_strncpy(pdu_resp->operation, operation, sizeof(pdu_resp->operation));
      cmsUtl_strncpy(pdu_resp->URL, URL, sizeof(pdu_resp->URL));
      cmsUtl_strncpy(pdu_resp->UUID, UUID, sizeof(pdu_resp->UUID));
      cmsUtl_strncpy(pdu_resp->DUlist, DUlist, sizeof(pdu_resp->DUlist));
      cmsUtl_strncpy(pdu_resp->version, version, sizeof(pdu_resp->version));
      cmsUtl_strncpy(pdu_resp->currentState, currentState,
                     sizeof(pdu_resp->currentState));
      cmsUtl_strncpy(pdu_resp->uspEndpointId, endpointId,
                     sizeof(pdu_resp->uspEndpointId));

      pdu_resp->resolved = resolved;

      cmsUtl_strncpy(pdu_resp->EUlist, EUlist, sizeof(pdu_resp->EUlist));
      cmsUtl_strncpy(pdu_resp->startTime, startTime,
                     sizeof(pdu_resp->startTime));
      cmsUtl_strncpy(pdu_resp->completeTime, completeTime,
                     sizeof(pdu_resp->completeTime));

      pdu_resp->reqId = reqId;
      pdu_resp->faultCode = faultCode;

      bcmuLog_debug("===>%s:%d<===DU Index: %d\n \
   reqId: <%d>\n \
   operation: <%s>\n \
   UUID: <%s>\n \
   URL: <%s>\n \
   version: <%s>\n \
   currentState: <%s>\n \
   resolved: <%d>\n \
   DUlist: <%s>\n \
   EUlist: <%s>\n \
   startTime: <%s>\n \
   completeTime: <%s>\n \
   faultCode: <%d>\n\n", __FUNCTION__, __LINE__, i,
reqId, operation, UUID, URL, version, currentState,
resolved, DUlist, EUlist, startTime, completeTime, faultCode);
   }

   ret = get_du_request_source_eid(reqId, &eid);

   bcmuLog_debug("===>%s:%d<=== reqId <%d>, eid <%" PRIx64 ">, ret <%d>\n\n",
                 __FUNCTION__, __LINE__, reqId, eid, ret);

   /* Request List (keeps reqId and resquester's eid) contains only
    * request(s) initiated from TR69 and httpd in system management.
    * Request made from other applications, other than TR69c,
    * the destination eid for CMS event message is SMD. If the request
    * is from TR69c, a CMS response message is sent to TR69c. */
   if (ret == BCMRET_SUCCESS)
   {
      remove_du_request_info(reqId);
   }

   /* if source eid is tr69c then send response for DU state change response
    * otherwise send event to tr69c for Autonomous DU state change response */
   if (eid != EID_TR69C)
   {
      /* notify tr69c to send Autonomous DU State Change Response to ACS */
      msg->flags_event = 1;
      eid = EID_TR69C;
   }
   else
   {
      /* send the response to tr69c who made the request */
      msg->flags_response = 1;
   }

   msg->dst = eid;

   ret = (BcmRet) cmsMsg_send(msgHandle, msg);

   if (ret != BCMRET_SUCCESS)
   {
      response = g_strdup_printf("Cannot send DuStateChange event message");
   }
   else
   {
      response = g_strdup_printf("Send response message to eid<%" PRIx64 ">, ret:%d successfully", eid, ret);
   }

out:
   /* send response with info */
   g_dbus_method_invocation_return_value (invocation,
                                          g_variant_new ("(su)",
                                                         response,
                                                         ret));

   if (msg)
      CMSMEM_FREE_BUF_AND_NULL_PTR(msg);

   if (response)
      g_free(response);

   if (iter)
      g_variant_iter_free(iter);
}

BcmRet bus_freeOutboundHandle(void)
{
   BcmRet ret = BCMRET_SUCCESS;

   if (ops_proxy)
   {
      dbusIntf_freeOutboundHandle(ops_proxy);
   }

   return ret;
}

static void proxy_process_method_call(const void *arg1, const void *arg2,
                               void *arg3, void *arg4)
{
   const gchar *method_name = NULL;
   const gchar *sender = NULL;
   GVariant *parameters = NULL;
   GDBusMethodInvocation *invocation = NULL;

   method_name = arg1;
   sender = arg2;
   parameters = arg3;
   invocation = arg4;

   guint32 i = 0, num_methods = 0;

   num_methods = sizeof(proxy_methods) / sizeof(METHOD_SENDER_INFO);

   for (i = 0; i < num_methods; i++)
   {
      if (g_strcmp0(method_name, proxy_methods[i].method_name) == 0)
      {
         (*proxy_methods[i].method_handler)(parameters, invocation, sender);
         break;
      }
   }
}

BcmRet bus_addIntfMethods(const void *methodCtx)
{
   BcmRet ret = BCMRET_SUCCESS;
   ZbusMethodContext *mctx = (ZbusMethodContext *)methodCtx;
   ZbusMethodInfo customMethod;

   memset(&customMethod, 0, sizeof(customMethod));
   snprintf(customMethod.objPath, sizeof(customMethod.objPath),
            TR69_PROXY_OBJECT_PATH);
   snprintf(customMethod.name, sizeof(customMethod.name),
            TR69_PROXY_INTERFACE_NAME);

   customMethod.intfHandler = proxy_process_method_call;
   customMethod.introspection = proxy_introspection_xml;
   zbusIntf_addMethod(mctx, &customMethod);

   return ret;
}

BcmRet bus_invoke_change_du_state(const DUrequestStateChangedMsgBody *body)
{
   BcmRet ret = BCMRET_SUCCESS;
   unsigned int resp_id = 0;
   GVariant *result = NULL;
   GError *error = NULL;
   char eeFullPath[CMS_MAX_FULLPATH_LENGTH];
   int len;

   bcmuLog_debug("enter");

   ret = getOpsProxyHandle();

   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("failed to get ops_proxy");
      return ret;
   }

   /* 
    * openplat_md ChangeDuState method specifies that eeFullPath must
    * end with a dot
    */
   cmsUtl_strncpy(eeFullPath, body->execEnvFullPath, sizeof(eeFullPath));
   if ((len = strlen(eeFullPath)) && (eeFullPath[len-1] != '.'))
   {
      cmsUtl_strcat(eeFullPath, ".");
   }

   /* The last 4 input to ChangeDuState method, RequiredRoles, OptionalRoles,
    * privileged and registerTrustPaths are only applicable for TR369
    * Last argument is introduced to inform openplat whether this is triggered
    * by CWMP (0) or USP (1)
    */
   result = g_dbus_proxy_call_sync(ops_proxy, "ChangeDuState",
                                   g_variant_new ("(isssssssssisi)", body->reqId,
                                                  body->operation, body->URL,
                                                  body->UUID, body->username,
                                                  body->password,
                                                  eeFullPath,
                                                  body->version,"", "",
                                                  body->privileged,
                                                  body->registerTrustPaths,
                                                  OPS_CWMP_METHOD),
                                   G_DBUS_CALL_FLAGS_NONE,
                                   60000, NULL, &error);

   if (error != NULL)
   {
      bcmuLog_error("g_dbus_proxy_call_sync error: %s\n", error->message);
      ret = BCMRET_INTERNAL_ERROR;
      goto out;
   }

   g_variant_get(result, "(ui)", &ret, &resp_id);

out:
   if (error != NULL)
      g_clear_error (&error);

   if (result != NULL)
      g_variant_unref(result);

   bus_freeOutboundHandle();

   bcmuLog_debug("ret<%d>", ret);
   return ret;
}
