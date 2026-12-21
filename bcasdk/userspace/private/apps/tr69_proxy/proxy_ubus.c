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
#include <signal.h>

#include "bcm_retcodes.h"
#include "bcm_comp_md.h"
#include "bcm_zbus_intf.h"
#include "bcm_ubus_intf.h"
#include "bcm_ulog.h"
#include "cms_util.h"
#include "cms_msg_modsw.h"
#include "openplat.h"
#include "proxy_ubus.h"
#include "proxy_zbus.h"

extern void *msgHandle;
static UbusOutboundHandle *swmodules_handle = NULL;
enum dustate_type { DU_STATE_INSTALL = 1, DU_STATE_UPDATE, DU_STATE_UNINSTALL };

struct change_du_state_res {
   uint16_t  reqId;
   enum dustate_type type;
};

static ZbusMethodInfo proxy_methods[] = 
{
#if 0 //an example to add a method
   { 
      .name = "ChangeDuStateCompleteResponse", 
      .intfHandler = chg_du_state_complete_response_handler, 
      .policy = chg_du_state_complete_response_policy, 
      .policyEntries = ARRAY_SIZE(chg_du_state_complete_response_policy),
   },
#endif
   {
      .name = {0},
   }

};

enum 
{
   CHG_DU_STATE_COMP_RESP_STATUS,
   CHG_DU_STATE_COMP_RESP_ERROR,
   CHG_DU_STATE_COMP_RESP_NAME,
   CHG_DU_STATE_COMP_RESP_VERSION,
   CHG_DU_STATE_COMP_RESP_UUID,
   CHG_DU_STATE_COMP_RESP_URL,
   CHG_DU_STATE_COMP_RESP_DULIST,
   CHG_DU_STATE_COMP_RESP_EULIST,
   CHG_DU_STATE_COMP_RESP_START_TIME,
   CHG_DU_STATE_COMP_RESP_COMPLETE_TIME,
   CHG_DU_STATE_COMP_RESP_ENVIRONMENT,
   CHG_DU_STATE_COMP_RESP_MAX
};

static const struct blobmsg_policy chg_du_state_complete_response_policy[CHG_DU_STATE_COMP_RESP_MAX] = 
{
   [CHG_DU_STATE_COMP_RESP_STATUS]  = { .name = "status", .type = BLOBMSG_TYPE_INT8 },
   [CHG_DU_STATE_COMP_RESP_ERROR] = { .name = "error", .type = BLOBMSG_TYPE_STRING },
   [CHG_DU_STATE_COMP_RESP_NAME] = { .name = "name", .type = BLOBMSG_TYPE_STRING },
   [CHG_DU_STATE_COMP_RESP_VERSION] = { .name = "version", .type = BLOBMSG_TYPE_STRING },
   [CHG_DU_STATE_COMP_RESP_UUID] = { .name = "uuid", .type = BLOBMSG_TYPE_STRING },
   [CHG_DU_STATE_COMP_RESP_URL] = { .name = "url", .type = BLOBMSG_TYPE_STRING },
   [CHG_DU_STATE_COMP_RESP_DULIST] = { .name = "dulist", .type = BLOBMSG_TYPE_STRING },
   [CHG_DU_STATE_COMP_RESP_EULIST] = { .name = "eulist", .type = BLOBMSG_TYPE_STRING },
   [CHG_DU_STATE_COMP_RESP_START_TIME] = { .name = "startTime", .type = BLOBMSG_TYPE_STRING },
   [CHG_DU_STATE_COMP_RESP_COMPLETE_TIME] = { .name = "completeTime", .type = BLOBMSG_TYPE_STRING },
   [CHG_DU_STATE_COMP_RESP_ENVIRONMENT] = { .name = "environment", .type = BLOBMSG_TYPE_STRING },
};

BcmRet bus_addIntfMethods(const void *methodCtx)
{
   BcmRet ret = BCMRET_SUCCESS;
   ZbusMethodContext *mctx = (ZbusMethodContext *)methodCtx;
   ZbusMethodInfo customMethod;
   ZbusMethodInfo *method;
   int i = 0;

   memset(&customMethod, 0, sizeof(customMethod));
   snprintf(customMethod.objPath, sizeof(customMethod.objPath),
            TR69_PROXY_OBJECT_PATH);
   snprintf(customMethod.name, sizeof(customMethod.name),
            TR69_PROXY_INTERFACE_NAME);

   method = &proxy_methods[i];
   while(0 != method->name[0])
   {
      snprintf(customMethod.name, sizeof(customMethod.name), "%s", method->name);
      customMethod.intfHandler = method->intfHandler;
      customMethod.policy = (void *)method->policy;
      customMethod.policyEntries = method->policyEntries;

      zbusIntf_addMethod(mctx, &customMethod);
      method = &proxy_methods[++i];
   }

   bcmuLog_notice("total %d ubus methods added", i);

   return ret;
}

static void* getSwmodulesHandle(void)
{
   if (!swmodules_handle)
   {
      ZbusAddr swmodd_addr;

      snprintf(swmodd_addr.busName, ZBUS_INTF_NAME_LEN - 1, "%s", "swmodules");
      swmodules_handle = ubusIntf_getOutboundHandle(&swmodd_addr);
   }

   return swmodules_handle;
}

BcmRet bus_freeOutboundHandle(void)
{
   BcmRet ret = BCMRET_SUCCESS;

   if (swmodules_handle)
   {
      ubusIntf_freeOutboundHandle(swmodules_handle);
      swmodules_handle = NULL;
   }

   return ret;
}

static void print_chg_du_state_comp_resp_data(struct blob_attr **tb)
{
   if (tb[CHG_DU_STATE_COMP_RESP_STATUS])
      bcmuLog_debug("status =[%d]!", blobmsg_get_u8(tb[CHG_DU_STATE_COMP_RESP_STATUS]));
   else if (tb[CHG_DU_STATE_COMP_RESP_NAME])
      bcmuLog_debug("name =[%s]!", blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_NAME]));
   else if (tb[CHG_DU_STATE_COMP_RESP_VERSION])
      bcmuLog_debug("version =[%s]!", blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_VERSION]));
   else if (tb[CHG_DU_STATE_COMP_RESP_UUID])
      bcmuLog_debug("uuid =[%s]!", blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_UUID]));
   else if (tb[CHG_DU_STATE_COMP_RESP_URL])
      bcmuLog_debug("url =[%s]!", blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_URL]));
   else if (tb[CHG_DU_STATE_COMP_RESP_DULIST])
      bcmuLog_debug("dulist =[%s]!", blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_DULIST]));
   else if (tb[CHG_DU_STATE_COMP_RESP_EULIST])
      bcmuLog_debug("eulist =[%s]!", blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_EULIST]));
   else if (tb[CHG_DU_STATE_COMP_RESP_START_TIME])
      bcmuLog_debug("startTime =[%s]!", blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_START_TIME]));
   else if (tb[CHG_DU_STATE_COMP_RESP_COMPLETE_TIME])
      bcmuLog_debug("completeTime =[%s]!", blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_COMPLETE_TIME]));
   return;
}
static void ubus_request_du_state_change_data_callback(struct ubus_request *req, int type __attribute__((unused)), struct blob_attr *msg)
{
   struct change_du_state_res *result = (struct change_du_state_res *)req->priv;
   struct blob_attr *tb[CHG_DU_STATE_COMP_RESP_MAX];
   CmsEntityId eid = EID_INVALID;
   DUresponseStateChangedMsgBody *pdu_resp = NULL;
   CmsMsgHeader *rep_msg = NULL;
   BcmRet ret = BCMRET_SUCCESS;

   bcmuLog_debug("enter==>");

   rep_msg = cmsMem_alloc(sizeof(CmsMsgHeader) +
                      sizeof(DUresponseStateChangedMsgBody),
                      ALLOC_ZEROIZE);
   if (rep_msg == NULL)
   {
      bcmuLog_notice("Could not allocate response msg!");
      ret = BCMRET_RESOURCE_EXCEEDED;
      return;
   }

   /* fill in response msg header */
   rep_msg->type = (CmsMsgType) CMS_MSG_RESPONSE_DU_STATE_CHANGE;
   rep_msg->src = EID_TR69_PROXY;
   rep_msg->dataLength = sizeof(DUresponseStateChangedMsgBody);
   rep_msg->wordData = 1; /* just one response in this message */

   /* point to the 1st DU in response message */
   pdu_resp = (DUresponseStateChangedMsgBody *) (rep_msg + 1);

   if (result->type == DU_STATE_INSTALL)
   {
      cmsUtl_strncpy(pdu_resp->operation, SW_MODULES_OPERATION_INSTALL, sizeof(pdu_resp->operation));
   }
   else if (result->type == DU_STATE_UPDATE)
   {
      cmsUtl_strncpy(pdu_resp->operation, SW_MODULES_OPERATION_UPDATE, sizeof(pdu_resp->operation));
   }
   else if (result->type == DU_STATE_UNINSTALL)
   {
      cmsUtl_strncpy(pdu_resp->operation, SW_MODULES_OPERATION_UNINSTALL, sizeof(pdu_resp->operation));
   }
   else
   {
      bcmuLog_notice("unsupported type [%d]!", result->type);
      ret = BCMRET_INVALID_ARGUMENTS;
      goto exit;
   }

   blobmsg_parse(chg_du_state_complete_response_policy, 
                  ARRAY_SIZE(chg_du_state_complete_response_policy), 
                  tb, blob_data(msg), blob_len(msg));

   //for debug
   print_chg_du_state_comp_resp_data(tb);

   cmsUtl_strncpy(pdu_resp->version, tb[CHG_DU_STATE_COMP_RESP_VERSION] ? blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_VERSION]) : "", sizeof(pdu_resp->version));
   cmsUtl_strncpy(pdu_resp->UUID, tb[CHG_DU_STATE_COMP_RESP_UUID] ? blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_UUID]) : "", sizeof(pdu_resp->UUID));
   cmsUtl_strncpy(pdu_resp->URL, tb[CHG_DU_STATE_COMP_RESP_URL] ? blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_URL]) : "", sizeof(pdu_resp->URL));
   cmsUtl_strncpy(pdu_resp->DUlist, tb[CHG_DU_STATE_COMP_RESP_DULIST] ? blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_DULIST]) : "", sizeof(pdu_resp->DUlist));
   cmsUtl_strncpy(pdu_resp->EUlist, tb[CHG_DU_STATE_COMP_RESP_EULIST] ? blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_EULIST]) : "", sizeof(pdu_resp->EUlist));
   cmsUtl_strncpy(pdu_resp->startTime, tb[CHG_DU_STATE_COMP_RESP_START_TIME] ? blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_START_TIME]) : "", sizeof(pdu_resp->startTime));
   cmsUtl_strncpy(pdu_resp->completeTime, tb[CHG_DU_STATE_COMP_RESP_COMPLETE_TIME] ? blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_COMPLETE_TIME]) : "", sizeof(pdu_resp->completeTime));

   if (tb[CHG_DU_STATE_COMP_RESP_STATUS] && blobmsg_get_u8(tb[CHG_DU_STATE_COMP_RESP_STATUS]) == 1)
   {
      if (result->type == DU_STATE_UNINSTALL)
         cmsUtl_strncpy(pdu_resp->currentState, "Uninstalled", sizeof(pdu_resp->currentState));
      else
         cmsUtl_strncpy(pdu_resp->currentState, "Installed", sizeof(pdu_resp->currentState));
      pdu_resp->resolved = 1;
      pdu_resp->faultCode = 0;
   }
   else
   {
      cmsUtl_strncpy(pdu_resp->currentState, "Failed", sizeof(pdu_resp->currentState));
      pdu_resp->resolved = 0;
      pdu_resp->faultCode = tb[CHG_DU_STATE_COMP_RESP_ERROR] ? atoi(blobmsg_get_string(tb[CHG_DU_STATE_COMP_RESP_ERROR])) : 9002;
   }

   pdu_resp->reqId = result->reqId;

   bcmuLog_debug("===>%s:%d<===DU \n \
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
faultCode: <%d>\n\n", __FUNCTION__, __LINE__, 
pdu_resp->reqId, pdu_resp->operation, pdu_resp->UUID, pdu_resp->URL, pdu_resp->version, pdu_resp->currentState,
pdu_resp->resolved, pdu_resp->DUlist, pdu_resp->EUlist, pdu_resp->startTime, pdu_resp->completeTime, pdu_resp->faultCode);

   ret = get_du_request_source_eid(pdu_resp->reqId, &eid);

   bcmuLog_debug("reqId <%d>, eid <%d>, ret <%d>\n\n",
                 pdu_resp->reqId, eid, ret);

   /* Request List (keeps reqId and resquester's eid) contains only
    * request(s) initiated from TR69 and httpd in system management.
    * Request made from other applications, other than TR69c,
    * the destination eid for CMS event message is SMD. If the request
    * is from TR69c, a CMS response message is sent to TR69c. */
   if (ret == BCMRET_SUCCESS)
   {
      remove_du_request_info(pdu_resp->reqId);
   }

   /* if source eid is tr69c then send response for DU state change response
    * otherwise send event to tr69c for Autonomous DU state change response */
   if (eid != EID_TR69C)
   {
      /* notify tr69c to send Autonomous DU State Change Response to ACS */
      rep_msg->flags_event = 1;
      eid = EID_TR69C;
   }
   else
   {
      /* send the response to tr69c who made the request */
      rep_msg->flags_response = 1;
   }

   rep_msg->dst = eid;

   ret = (BcmRet) cmsMsg_send(msgHandle, rep_msg);

   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Cannot send DuStateChange event message");
   }
   else
   {
      bcmuLog_error("Send response message to eid<%d>, ret:%d successfully", eid, ret);
   }


exit:
   if (rep_msg)
   {
      CMSMEM_FREE_BUF_AND_NULL_PTR(rep_msg);
   }
   bcmuLog_debug("<== return");
}

static void ubus_request_complete_callback(struct ubus_request *req, int ret)
{
   free(req->priv);
   free(req);
   bcmuLog_debug("completed request [%s]", ubus_strerror(ret));
}

BcmRet bus_invoke_change_du_state(const DUrequestStateChangedMsgBody *body)
{
   BcmRet ret = BCMRET_SUCCESS;
   UbusOutboundHandle *handle = getSwmodulesHandle();
   struct ubus_request *req = NULL;
   struct change_du_state_res *cds_res = NULL;

   bcmuLog_debug("enter");

   if (NULL == handle)
   {
      bcmuLog_error("could not get handle to swmodules! Check if swmodd is running or not... ");
      ret = BCMRET_INTERNAL_ERROR;
      goto exit;
   }

   if (body->execEnvFullPath[0] == '\0')
   {
      if (0 == strcmp(body->operation, "install"))
      {
         //if execEnvFullPath is not specified, choose the HOST EE as default EE(EE ID is 1)
         blobmsg_add_u32(handle->buf, "eid", 1);
      }
      else if (0 == strcmp(body->operation, "uninstall"))
      {
         blobmsg_add_u32(handle->buf, "eid", 0);
      }
   }
   else
   {
      int ee_instance = 0;

      if (1 == sscanf(body->execEnvFullPath, "Device.SoftwareModules.ExecEnv.%d", &ee_instance))
      {
         blobmsg_add_u32(handle->buf, "eid", ee_instance);
         bcmuLog_debug("eid = %d", ee_instance);
      }
      else
      {
         bcmuLog_error("could not retrieve EE instance number from execEnvFullPath:%s", body->execEnvFullPath);
         ret = BCMRET_INVALID_ARGUMENTS;
         goto exit;
      }
   }

   req = calloc(1, sizeof(struct ubus_request));
   if (!req)
   {
      bcmuLog_error("Failed to allocate memory...");
      ret = BCMRET_RESOURCE_EXCEEDED;
      goto exit;
   }
   cds_res = calloc(1, sizeof(struct change_du_state_res));
   if (!cds_res)
   {
      bcmuLog_error("Failed to allocate memory...");
      ret = BCMRET_RESOURCE_EXCEEDED;
      free(req);
      goto exit;
   }

   if (0 == strcmp(body->operation, "install"))
   {
      bcmuLog_notice("<<< INSTALL >>>");
      blobmsg_add_string(handle->buf, "url", body->URL);
      blobmsg_add_string(handle->buf, "uuid", body->UUID);
      blobmsg_add_string(handle->buf, "username", body->username);
      blobmsg_add_string(handle->buf, "password", body->password);

      cds_res->type = DU_STATE_INSTALL;
      cds_res->reqId = body->reqId;

      ubus_invoke_async(handle->ctx, handle->id, "du_install", handle->buf->head, req);
   }
   else if (0 == strcmp(body->operation, "uninstall"))
   {
      bcmuLog_notice("<<< UNINSTALL >>>");
      blobmsg_add_string(handle->buf, "version", body->version);
      blobmsg_add_string(handle->buf, "uuid", body->UUID);

      cds_res->type = DU_STATE_UNINSTALL;
      cds_res->reqId = body->reqId;

      ubus_invoke_async(handle->ctx, handle->id, "du_uninstall", handle->buf->head, req);
   }
   else if (0 == strcmp(body->operation, "update"))
   {
      bcmuLog_notice("<<< UPDATE >>>");
      blobmsg_add_string(handle->buf, "url", body->URL);
      blobmsg_add_string(handle->buf, "uuid", body->UUID);
      blobmsg_add_string(handle->buf, "username", body->username);
      blobmsg_add_string(handle->buf, "password", body->password);

      cds_res->type = DU_STATE_UPDATE;
      cds_res->reqId = body->reqId;

      ubus_invoke_async(handle->ctx, handle->id, "du_update", handle->buf->head, req);
   }
   else
   {
      bcmuLog_error("operation<%s> not supported", body->operation);
      ret = BCMRET_METHOD_NOT_SUPPORTED;

      /* free req and cds_res here since the complete_cb will not be called */
      free(req);
      free(cds_res);
      goto exit;
   }

   req->data_cb = ubus_request_du_state_change_data_callback;
   req->complete_cb = ubus_request_complete_callback;

   /* req and req->priv should be freed in complete_cb */
   req->priv = (void*)cds_res;
   ubus_complete_request_async(handle->ctx, req);

exit:
   bcmuLog_debug("ret<%d>", ret);
   bus_freeOutboundHandle();
   return ret;
}

