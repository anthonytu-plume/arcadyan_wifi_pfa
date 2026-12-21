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
#include <errno.h>
#include <assert.h>

#include "bcm_retcodes.h"
#include "cms_msg.h"
#include "cms_msg_remoteobj.h"
#include "cms_msg_pubsub.h"
#include "cms_mdm.h"
#include "cms_util.h"
#include "cms_phl.h"
#include "cms_obj.h"
#include "bcm_fsutils.h"
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "parray.h"
#include "remote_zbus.h"
#include "remote_database.h"
#include "bcm_zbus_intf.h"
#include "bcm_generic_hal_utils.h"


char compName[32] = {0};
static void *msgHandle = NULL;

static SINT32 remote_objd_init(const char *compName);
static SINT32 remote_objd_main();
static void remote_objd_cleanup();

static CmsVbuf* serializeParamInfoArray(const ParamArray *parray);
static CmsVbuf* serializeParamAttrArray(const ParamArray *parray);
static SINT32 cmsMsgBus_init(CmsEntityId eid, const char *busName);
static void prepareResponseHeader(CmsMsgHeader *response, const CmsMsgHeader *req);
static int processCmsMessage(void *user_data __attribute__((unused)));
static void handleRequest(CmsMsgHeader *msgHdr);
static void processGetNextObj(CmsMsgHeader *msgHdr);
static void processGetAncestorObj(CmsMsgHeader *msgHdr);
static void processAddInstance(CmsMsgHeader *msgHdr);
static void processDelInstance(CmsMsgHeader *msgHdr);
static void processClearStatistics(CmsMsgHeader *msgHdr);
static void processGetParamValues(CmsMsgHeader *msgHdr);
static void processSetParams(CmsMsgHeader *msgHdr);
static void processGetParamNames(CmsMsgHeader *msgHdr);
static void processGetParamAttrs(CmsMsgHeader *msgHdr);
static void processSetParamAttrs(CmsMsgHeader *msgHdr);
static void processSaveConfig(CmsMsgHeader *msgHdr);
static void processInvalidateConfig(CmsMsgHeader *msgHdr);
static void processReadConfig(CmsMsgHeader *msgHdr);
static void processWriteConfig(CmsMsgHeader *msgHdr);
static void processValidateConfig(CmsMsgHeader *msgHdr);
static void processNotifyEvent(CmsMsgHeader *msgHdr);
static void processGetChangedParams(CmsMsgHeader *msgHdr);
static void processClearAllParamValueChanges(CmsMsgHeader *msgHdr);
static void processGetNumberOfParamValueChanges(CmsMsgHeader *msgHdr);
// in remote_zbus.c
void processNsLookup(const char *fullpath);


void usage()
{
    printf("usage: remote_objd [-c compName -v loglevel]\n");
    return;
}

int main(int argc, char **argv)
{
    SINT32 r, c, logLevelNum;
    UBOOL8 useConfiguredLogLevel = TRUE;
    BcmuLogLevel logLevel = BCMULOG_DEFAULT_LEVEL;
    char uniqueName[256] = {0};

    bcmuLog_notice("===>Entered: argv[0]=%s", argv[0]);

    /* parse command line args */
    while ((c = getopt(argc, argv, "c:v:")) != -1)
    {
        switch(c)
        {
            case 'v':
                logLevelNum = atoi(optarg);
                if (logLevelNum == 0)
                {
                    logLevel = BCMULOG_LEVEL_ERR;
                }
                else if (logLevelNum == 1)
                {
                    logLevel = BCMULOG_LEVEL_NOTICE;
                }
                else
                {
                    logLevel = BCMULOG_LEVEL_DEBUG;
                }
                bcmuLog_setLevel(logLevel);
                useConfiguredLogLevel = FALSE;
                break;

            case 'c':
                strncpy((char *)&compName, optarg, sizeof(compName)-1);
                break;

            default:
                usage();
                bcmuLog_error("bad arguments, exit");
                exit(-1);
        }
    }

    if (strlen(compName) == 0)
    {
        usage();
        exit(-1);
    }

    if (useConfiguredLogLevel)
    {
        // TODO: read saved logLevel from MDM.
        bcmuLog_setLevel(logLevel);
    }

    // There are multiple remote_objd, so add unique info to name for logging.
    snprintf(uniqueName, sizeof(uniqueName), "remote_objd[%s]", (char *)&compName);
    bcmuLog_setName(uniqueName);

    r = remote_objd_init(compName);
    if (r != 0)
    {
        goto exit;
    }

    r = remote_objd_main();

exit:
    remote_objd_cleanup();
    return r;
}


static SINT32 remote_objd_init(const char *compName)
{
    SINT32 r = 0;

    r = cmsMsgBus_init(EID_REMOTE_OBJD, compName);
    if (r != 0) {
        bcmuLog_error("Failed to initialize connection to cms msg bus!");
        return r;
    }

    r = database_init(compName);
    if (r != 0)
    {
        bcmuLog_error("Failed to initialize database module!");
        return r;
    }

    return r;
}

static void remote_objd_cleanup()
{
    database_close();
    cmsMsg_cleanup(&msgHandle);
}

static void remote_objd_sendReply(void *msgHandle, CmsMsgHeader *msg, CmsRet rv)
{
   CmsEntityId tmpSrc;

   tmpSrc = msg->src;
   msg->src = msg->dst;
   msg->dst = tmpSrc;
   msg->flags_request = 0;
   msg->flags_response = 1;
   msg->dataLength = 0;
   msg->wordData = rv;

   cmsMsg_send(msgHandle, msg);
   return;
}

SINT32 remote_objd_main()
{
    int r, msgFd=0;
    CompMdProcessMsgConfig msgConfig;
    ZbusConfig busConfig;

    memset(&msgConfig, 0, sizeof(msgConfig));
    msgConfig.msgHandle = msgHandle;

    memset(&busConfig, 0, sizeof(busConfig));
    cmsMsg_getEventHandle(msgHandle, &msgFd);
    busConfig.msgFd = msgFd;
    busConfig.processBcmMsgFp = processCmsMessage;
    busConfig.msgData = &msgConfig;

    zbusIntf_init(&busConfig, NULL);

    r = zbusIntf_mainLoop();

    return r;
}


static SINT32 cmsMsgBus_init(CmsEntityId eid, const char *compName)
{
    const char *busName = NULL;
    CmsRet ret;

    busName = cmsMsg_componentNameToBusName(compName);
    if (busName == NULL)
    {
        bcmuLog_error("Unsupported component name %s", compName);
        return -1;
    }

    ret = cmsMsg_initOnBus(eid, 0, busName, &msgHandle);
    if (ret != CMSRET_SUCCESS)
    {
        bcmuLog_error("Could not init connection to %s, ret=%d", busName, ret);
        return -1;
    }
    return 0;
}

static int processCmsMessage(void *user_data __attribute__ ((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;
    CmsMsgHeader *msg = NULL;

    if ((ret = cmsMsg_receiveWithTimeout(msgHandle, &msg, 1))
            == CMSRET_SUCCESS)
    {
        handleRequest(msg);
        CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
    }
    else if (ret == CMSRET_DISCONNECTED)
    {
        if (bcmUtl_isShutdownInProgress())
        {
            bcmuLog_notice("Disconnected from cms message bus, shutdown_in_progress, exiting...");
        }
        else
        {
            bcmuLog_error("Disconnected from cms message bus, exiting...");
        }
        remote_objd_cleanup();
        exit(0);
    }
    else if (ret != CMSRET_TIMED_OUT)
    {
        bcmuLog_notice("Failed to receive message (ret=%d)", ret);
        return ret;
    }

    return CMSRET_SUCCESS;
}

static void handleRequest(CmsMsgHeader *msgHdr)
{
    switch ((UINT32) msgHdr->type)
    {
        case CMS_MSG_REMOTE_OBJ_GETNEXT:
            processGetNextObj(msgHdr);
            break;

        case CMS_MSG_REMOTE_OBJ_GETANCESTOR:
            processGetAncestorObj(msgHdr);
            break;

        case CMS_MSG_REMOTE_OBJ_ADD_INSTANCE:
            processAddInstance(msgHdr);
            break;

        case CMS_MSG_REMOTE_OBJ_DEL_INSTANCE:
            processDelInstance(msgHdr);
            break;

        case CMS_MSG_REMOTE_OBJ_CLEAR_STATISTICS:
            processClearStatistics(msgHdr);
            break;

        case CMS_MSG_REMOTE_OBJ_GET_PARAMS:
            processGetParamValues(msgHdr);
            break;

        case CMS_MSG_REMOTE_OBJ_SET_PARAMS:
            processSetParams(msgHdr);
            break;

        case CMS_MSG_REMOTE_OBJ_GET_PARAMNAMES:
            processGetParamNames(msgHdr);
            break;

        case CMS_MSG_REMOTE_GET_CHANGED_PARAMS:
            processGetChangedParams(msgHdr);
            break;

        case CMS_MSG_REMOTE_CLEAR_ALL_PARAM_VALUE_CHANGES:
            processClearAllParamValueChanges(msgHdr);
            break;

        case CMS_MSG_REMOTE_OBJ_GET_PARAMATTRS:
            processGetParamAttrs(msgHdr);
            break;

        case CMS_MSG_REMOTE_OBJ_SET_PARAMATTRS:
            processSetParamAttrs(msgHdr);
            break;

        case CMS_MSG_REMOTE_GET_NUM_PARAM_VALUE_CHANGES:
            processGetNumberOfParamValueChanges(msgHdr);
            break;

        case CMS_MSG_REMOTE_OBJ_SAVE_CONFIG:
            processSaveConfig(msgHdr);
            break;

        case CMS_MSG_REMOTE_OBJ_INVALIDATE_CONFIG:
            processInvalidateConfig(msgHdr);
            break;

        case CMS_MSG_REMOTE_OBJ_READ_CONFIG:
        case CMS_MSG_REMOTE_OBJ_READ_MDM:
            processReadConfig(msgHdr);
            break;

        case CMS_MSG_VALIDATE_CONFIG_FILE:
            processValidateConfig(msgHdr);
            break;

        case CMS_MSG_WRITE_CONFIG_FILE:
            processWriteConfig(msgHdr);
            break;
            
        case CMS_MSG_REMOTE_OBJ_ADD_VENDOR_CONFIG:
        {
            char *output = NULL;
            BcmRet ret;
            bcmuLog_notice("Entered: add instance");
            ret = zbus_out_mdmOp(BDK_COMP_DEVINFO,
                                 BCM_DATABASEOP_ADD_VENDOR_CONFIG,
                                 NULL, &output);
            if (ret == BCMRET_SUCCESS)
            {
               char replyBuf[sizeof(CmsMsgHeader) + CMS_MAX_FULLPATH_LENGTH] = {0};
               CmsMsgHeader *replyMsg = (CmsMsgHeader *) replyBuf;

               replyMsg->dst = msgHdr->src;
               replyMsg->src = msgHdr->dst;
               replyMsg->type = msgHdr->type;
               replyMsg->flags_response = 1;
               if (output == NULL)
               {
                  bcmuLog_error("output is NULL?!?");  // being paranoid, should never happen.
                  ret = BCMRET_INTERNAL_ERROR;
               }
               else
               {
                  strncpy((void *)(replyMsg+1), output, CMS_MAX_FULLPATH_LENGTH-1);
                  replyMsg->dataLength = strlen(output)+1;
                  bcmuLog_debug("added new instance %s", (char *)(replyMsg+1));
                  CMSMEM_FREE_BUF_AND_NULL_PTR(output);
               }
               // send reply msg with output in the payload
               cmsMsg_send(msgHandle, replyMsg);
            }
            else
            {
               // on failure, just send the error code back.
               remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);
            }
            break;
        }
        case CMS_MSG_REMOTE_OBJ_DEL_VENDOR_CONFIG:
        {
            BcmRet ret;
            bcmuLog_notice("Entered: delete %s", (char *)(msgHdr+1));
            ret = zbus_out_mdmOp(BDK_COMP_DEVINFO,
                                 BCM_DATABASEOP_DEL_VENDOR_CONFIG,
                                 (char *)(msgHdr+1), NULL);
            bcmuLog_debug("delete of %s, ret=%d", (char *)(msgHdr+1), ret);
            msgHdr->dataLength = 0;
            remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);
            break;
        }

        case CMS_MSG_REMOTE_OBJ_NS_LOOKUP:
            processNsLookup((char *)(msgHdr+1));
            remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_SUCCESS);
            break;

#ifdef SUPPORT_DEBUG_TOOLS
         case CMS_MSG_MEM_DUMP_STATS:
            cmsMem_dumpMemStats();
            break;
#endif

#ifdef CMS_MEM_LEAK_TRACING
         case CMS_MSG_MEM_DUMP_TRACEALL:
            cmsMem_dumpTraceAll();
            break;

         case CMS_MSG_MEM_DUMP_TRACE50:
            cmsMem_dumpTrace50();
            break;

         case CMS_MSG_MEM_DUMP_TRACECLONES:
            cmsMem_dumpTraceClones();
            break;
#endif

        case CMS_MSG_NOTIFY_EVENT:
            processNotifyEvent(msgHdr);
            break;

        case CMS_MSG_TERMINATE:
            bcmuLog_notice("got CMS_MSG_TERMINATE, cleanup and exit");
            remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_SUCCESS);
            remote_objd_cleanup();
            exit(0);
            break;

        default:
            bcmuLog_error("Unrecognized msg 0x%x", (UINT32) msgHdr->type);
            break;
    }
}

static void processGetNextObj(CmsMsgHeader *msgHdr)
{
    CmsMsgHeader *response;
    RemoteObjGetNextRequest *req;
    ParamArray *objParams = NULL;
    char *nextFullpath = NULL;
    BcmRet ret;
    CmsVbuf *vbuf;
    int msg_len, data_len, inner_len;

    if (msgHdr->dataLength < sizeof(RemoteObjGetNextRequest))
    {
        bcmuLog_error("Invalid dataLength %u for RemoteObjGetNextRequest", msgHdr->dataLength);
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_INVALID_ARGUMENTS);
        return;
    }

    req = (RemoteObjGetNextRequest *)(msgHdr + 1);
    bcmuLog_debug("genericPath:%s, flags=0x%x", req->genericPath, req->flags);

    ret = zbus_out_getNextObj((const char*)&req->genericPath,
                              req->isMultiCompGetNext,
                              &req->parentIidStack,
                              &req->iidStack,
                              req->flags,
                              &nextFullpath,
                              &objParams);

    if (ret != BCMRET_SUCCESS)
    {
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);

        return;
    }

    vbuf = serializeParamInfoArray(objParams);
    if (vbuf == NULL)
    {
        bcmuLog_error("Failed to create vbuf!");
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);
        parray_free(objParams);

        return;
    }

    inner_len = cmsVbuf_getSize(vbuf);
    data_len = sizeof(RemoteObjGetNextResponse) + inner_len;
    msg_len = sizeof(CmsMsgHeader) + data_len;
    bcmuLog_notice("inner_len=%d, data_len=%d, msg_len=%d", inner_len, data_len, msg_len);

    response = cmsMem_alloc(msg_len, ALLOC_ZEROIZE);
    if (response == NULL)
    {
        bcmuLog_error("Failed to allocate!");
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);
    }
    else
    {
        RemoteObjGetNextResponse *res_data;
        void *data;

        prepareResponseHeader(response, msgHdr);
        response->dataLength = data_len;
        res_data = (RemoteObjGetNextResponse *)(response + 1);
        strncpy(res_data->nextFullpath, nextFullpath, sizeof(res_data->nextFullpath));
        res_data->numEntries = parray_get_count(objParams);
        res_data->size = inner_len;
        data = (void *)(res_data + 1);
        memcpy(data, vbuf->data, vbuf->size);
        cmsMsg_send(msgHandle, response);
        cmsMem_free(response);
        cmsMem_free(nextFullpath);
    }
    cmsVbuf_destroy(vbuf);
    parray_free(objParams);

    return;
}

static void processGetAncestorObj(CmsMsgHeader *msgHdr)
{
    RemoteObjGetAncestorRequest *req;
    ParamArray *objParams = NULL;
    BcmRet ret;

    if (msgHdr->dataLength < sizeof(RemoteObjGetAncestorRequest))
    {
        bcmuLog_error("Invalid dataLength %u for RemoteObjGetAncestorRequest", msgHdr->dataLength);
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_INVALID_ARGUMENTS);
        return;
    }

    req = (RemoteObjGetAncestorRequest *)(msgHdr + 1);
    req->flags |= OGF_OMIT_NULL_VALUES;
    bcmuLog_debug("got CMS_REMOTE_OBJ_GETANCESTOR, flags=0x%x", req->flags);
    ret = zbus_out_getAncestorObj((const char *)&req->ancestorGenericPath,
                                  (const char *)&req->decendentGenericPath,
                                  &req->iidStack,
                                  req->flags,
                                  &objParams);
    if (ret != BCMRET_SUCCESS)
    {
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);

        return;
    }
    else
    {
        CmsMsgHeader *response;
        RemoteObjGetAncestorResponse *body;
        CmsVbuf *vbuf;
        void *data;
        int msg_len, data_len, inner_len;

        assert(objParams != NULL);
        vbuf = serializeParamInfoArray(objParams);
        if (vbuf == NULL)
        {
            bcmuLog_error("Failed to create vbuf!");
            remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);
            goto exit;
        }

        inner_len = cmsVbuf_getSize(vbuf);
        data_len = sizeof(RemoteObjGetAncestorResponse) + inner_len;
        msg_len = sizeof(CmsMsgHeader) + data_len;
        bcmuLog_notice("inner_len=%d, data_len=%d, msg_len=%d", inner_len, data_len, msg_len);

        response = cmsMem_alloc(msg_len, ALLOC_ZEROIZE);
        if (response == NULL)
        {
            bcmuLog_error("Failed to allocate!");
            remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);
        }
        else
        {
            prepareResponseHeader(response, msgHdr);
            response->dataLength = data_len;
            body = (RemoteObjGetAncestorResponse *)(response + 1);
            body->iidStack = req->iidStack;
            body->numEntries = parray_get_count(objParams);
            body->size = inner_len;
            data = (void *)(body + 1);
            memcpy(data, vbuf->data, vbuf->size);
            cmsMsg_send(msgHandle, response);
            cmsMem_free(response);
        }
        cmsVbuf_destroy(vbuf);
    }

exit:
    parray_free(objParams);

    return;
}

static void processAddInstance(CmsMsgHeader *msgHdr)
{
    RemoteObjAddInstanceRequest *req;
    UINT32 newInstanceId=0;
    BcmRet ret;

    if (msgHdr->dataLength < sizeof(RemoteObjAddInstanceRequest))
    {
        bcmuLog_error("Invalid dataLength %u for RemoteObjAddInstanceRequest", msgHdr->dataLength);
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_INVALID_ARGUMENTS);
        return;
    }

    req = (RemoteObjAddInstanceRequest *)(msgHdr + 1);
    bcmuLog_notice("got CMS_MSG_REMOTE_OBJ_ADD_INSTANCE for %s", req->fullpath);

    // This should work, but even if it does not, we are only interested in
    // the OID for performance tracking.  So just keep going.

    ret = zbus_out_addInstance(req->fullpath, req->flags, &newInstanceId);
    if (ret != BCMRET_SUCCESS)
    {
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);
    }
    else
    {
        char msgBuf[sizeof(CmsMsgHeader) + sizeof(RemoteObjAddInstanceResponse)] = {0};
        CmsMsgHeader *respMsg = (CmsMsgHeader *)&msgBuf;
        RemoteObjAddInstanceResponse *respBody = (RemoteObjAddInstanceResponse *)(respMsg+1);

        prepareResponseHeader(respMsg, msgHdr);
        respMsg->dataLength = sizeof(RemoteObjAddInstanceResponse);
        respBody->newInstanceId = newInstanceId;
        cmsMsg_send(msgHandle, respMsg);
    }

    return;
}

static void processDelInstance(CmsMsgHeader *msgHdr)
{
    RemoteObjDelInstanceRequest *req;
    BcmRet ret;

    if (msgHdr->dataLength < sizeof(RemoteObjDelInstanceRequest))
    {
        bcmuLog_error("Invalid dataLength %u for RemoteObjDelInstanceRequest", msgHdr->dataLength);
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_INVALID_ARGUMENTS);
        return;
    }

    req = (RemoteObjDelInstanceRequest *)(msgHdr + 1);
    bcmuLog_notice("got CMS_MSG_REMOTE_OBJ_DEL_INSTANCE for %s", req->fullpath);

    ret = zbus_out_delInstance(req->fullpath, req->flags);
    remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);

    return;
}

static void processClearStatistics(CmsMsgHeader *msgHdr)
{
    RemoteObjClearStatisticsRequest *req;
    BcmRet ret;

    if (msgHdr->dataLength < sizeof(RemoteObjClearStatisticsRequest))
    {
        bcmuLog_error("Invalid dataLength %u for RemoteObjClearStatisticsRequest", msgHdr->dataLength);
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_INVALID_ARGUMENTS);
        return;
    }

    req = (RemoteObjClearStatisticsRequest *)(msgHdr + 1);
    bcmuLog_notice("got CMS_MSG_REMOTE_OBJ_CLEAR_STATISTICS for %s", req->fullpath);

    ret = zbus_out_clearStatistics(req->fullpath, req->flags);
    remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);

    return;
}

static void processNotifyEvent(CmsMsgHeader *msgHdr)
{
    UINT32 eventType = msgHdr->wordData;
    if (eventType == PUBSUB_EVENT_NAMESPACE)
    {
        database_refresh();
    }
    else
    {
        bcmuLog_error("Unhandled eventType %d", eventType);
    }
}

static void prepareResponseHeader(CmsMsgHeader *response, const CmsMsgHeader *req)
{
    assert(response != NULL);
    assert(req != NULL);

    response->type = req->type;
    response->src = req->dst;
    response->dst = req->src;
    response->sequenceNumber = req->sequenceNumber;
    response->flags_response = 1;
    response->wordData = CMSRET_SUCCESS;
}

static CmsVbuf* serializeParamInfoArray(const ParamArray *parray)
{
    CmsVbuf *vbuf = NULL;
    UINT32 i, numParams;
    BcmGenericParamInfo *param;

    //Serialize parameter values into vbuf
    vbuf = cmsVbuf_new();
    if (vbuf != NULL)
    {
        numParams = parray_get_count(parray);
        for (i = 0; i < numParams; i++)
        {
            param = (BcmGenericParamInfo *)(parray->data) + i;
            bcmuLog_debug("pName=%s, pType=%s, pValue=%s",
                               param->fullpath, param->type, param->value);
            cmsVbuf_putString(vbuf, param->fullpath);
            cmsVbuf_putString(vbuf, param->type);
            cmsVbuf_putString(vbuf, (param->value == NULL) ? "" : param->value);
            cmsVbuf_putString(vbuf, param->profile);
            cmsVbuf_putUBOOL8(vbuf, param->writable);
            cmsVbuf_putUBOOL8(vbuf, param->isPassword);
        }
    }
    return vbuf;
}

static CmsVbuf* serializeParamAttrArray(const ParamArray *parray)
{
    CmsVbuf *vbuf = NULL;
    UINT32 i, numParams;
    BcmGenericParamAttr *param;

    //Serialize parameter attributes (resultParams) into vbuf
    vbuf = cmsVbuf_new();
    if (vbuf != NULL)
    {
        numParams = pAttrArray_get_count(parray);
        for (i = 0; i < numParams; i++)
        {
            param = (BcmGenericParamAttr *)(parray->data) + i;
            cmsVbuf_putString(vbuf, param->fullpath);
            cmsVbuf_putUINT16(vbuf, param->access);
            cmsVbuf_putUINT16(vbuf, param->notif);
            cmsVbuf_putUINT16(vbuf, param->valueChanged);
            cmsVbuf_putUINT16(vbuf, param->altNotif);
            cmsVbuf_putUINT16(vbuf, param->altNotifValue);
        }
    }
    return vbuf;
}

static void processGetParamValues(CmsMsgHeader *msgHdr)
{
    RemoteObjGetParamsRequest *req;
    ParamArray *resultParams = NULL;
    char **fullpathArray = NULL;
    CmsVbuf *vbuf = NULL;
    BcmRet ret = BCMRET_SUCCESS;
    SINT32 i;

    // Sanity check lengths and sizes to make Coverity happy
    if ((msgHdr->dataLength < sizeof(RemoteObjGetParamsRequest)) ||
        (msgHdr->dataLength > CMS_MSG_MAX_LENGTH))
    {
        bcmuLog_error("Invalid dataLength %u", msgHdr->dataLength);
        ret = BCMRET_INVALID_ARGUMENTS;
    }
    else
    {
       req = (RemoteObjGetParamsRequest *)(msgHdr + 1);
       if ((req->numEntries <= 0) || (req->numEntries > REMOTE_OBJ_MAX_NUMENTRIES))
       {
           bcmuLog_error("invalid numEntries %d", req->numEntries);
           ret = BCMRET_INVALID_ARGUMENTS;
       }
    }

    if (ret != BCMRET_SUCCESS)
    {
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);
        return;
    }

    bcmuLog_debug("got CMS_MSG_REMOTE_OBJ_GET_PARAMS");


    // Extract the serialized fullpaths from the message
    fullpathArray = (char **) cmsMem_alloc(req->numEntries * sizeof(char *), ALLOC_ZEROIZE);
    vbuf = cmsVbuf_new();
    if (fullpathArray == NULL || vbuf == NULL)
    {
        bcmuLog_error("Memory allocation failed!");
        cmsMem_free(fullpathArray);
        if (vbuf)
        {
             cmsVbuf_destroy(vbuf);
        }
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);

        return;
    }
    cmsVbuf_put(vbuf, (char *)(req+1), msgHdr->dataLength - sizeof(RemoteObjGetParamsRequest));
    for (i=0; i<req->numEntries; i++)
    {
        cmsVbuf_getString(vbuf, &(fullpathArray[i]));
        bcmuLog_debug("extracted[%d] %s", i, fullpathArray[i]);
    }

    cmsVbuf_destroy(vbuf);
    vbuf = NULL;

    /*
     * Call lower layer.
     */
    ret = zbus_out_getParamValues((const char **) fullpathArray, req->numEntries,
                                  req->nextLevelOnly, req->flags,
                                  &resultParams);

    // done with string array, free it.
    cmsUtl_freeArrayOfStrings(&fullpathArray, req->numEntries);

    if (ret != BCMRET_SUCCESS)
    {
        bcmuLog_error("Failed to get data via bus!");
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);
    }
    else
    {
        CmsMsgHeader *response;
        RemoteObjGetParamsResponse *body;
        CmsVbuf *vbuf;
        void *data;
        int msg_len, data_len, inner_len;

        vbuf = serializeParamInfoArray(resultParams);
        if (vbuf == NULL)
        {
            bcmuLog_error("Failed to create vbuf!");
            remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);
            parray_free(resultParams);

            return;
        }

        inner_len = cmsVbuf_getSize(vbuf);
        data_len = sizeof(RemoteObjGetParamsResponse) + inner_len;
        msg_len = sizeof(CmsMsgHeader) + data_len;
        bcmuLog_notice("inner_len=%d, data_len=%d, msg_len=%d", inner_len, data_len, msg_len);

        response = cmsMem_alloc(msg_len, ALLOC_ZEROIZE);
        if (response == NULL)
        {
            bcmuLog_error("Failed to allocate!");
            remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);
        }
        else
        {
            prepareResponseHeader(response, msgHdr);
            response->dataLength = data_len;
            body = (RemoteObjGetParamsResponse *)(response + 1);
            body->numEntries = parray_get_count(resultParams);
            body->size = inner_len;
            data = (void *)(body + 1);
            memcpy(data, vbuf->data, vbuf->size);
            cmsMsg_send(msgHandle, response);
            cmsMem_free(response);
        }
        cmsVbuf_destroy(vbuf);
    }

    /* It is possible to have ret is not success and still we get partial
     * result in resultParams. So free it here for all cases. */
    parray_free(resultParams);

    return;
}

static void processGetParamNames(CmsMsgHeader *msgHdr)
{
    RemoteObjGetParamNamesRequest *req;
    ParamArray *resultParams = NULL;  // CmsVBuf containing array of BcmGenericParamInfo's
    BcmRet ret;

    bcmuLog_debug("got CMS_MSG_REMOTE_OBJ_GET_PARAMNAMES");

    if (msgHdr->dataLength < sizeof(RemoteObjGetParamNamesRequest))
    {
        bcmuLog_error("Invalid dataLength %u for RemoteObjGetParamNamesRequest", msgHdr->dataLength);
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_INVALID_ARGUMENTS);
        return;
    }

    req = (RemoteObjGetParamNamesRequest *)(msgHdr + 1);

    ret = zbus_out_getParamNames(req->fullPath, req->nextLevelOnly, req->flags, &resultParams);
    if (ret != BCMRET_SUCCESS)
    {
        bcmuLog_error("Failed to get data via bus!");
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);
    }
    else
    {
        CmsMsgHeader *response;
        RemoteObjGetParamNamesResponse *body;
        void *data;
        int inner_len, data_len, msg_len;
        CmsVbuf *vbuf;

        vbuf = serializeParamInfoArray(resultParams);
        if (vbuf == NULL)
        {
            bcmuLog_error("Failed to create vbuf!");
            remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);
            parray_free(resultParams);

            return;
        }

        inner_len = cmsVbuf_getSize(vbuf);
        data_len = sizeof(RemoteObjGetParamsResponse) + inner_len;
        msg_len = sizeof(CmsMsgHeader) + data_len;
        bcmuLog_notice("inner_len=%d, data_len=%d, msg_len=%d", inner_len, data_len, msg_len);

        response = cmsMem_alloc(msg_len, ALLOC_ZEROIZE);
        if (response == NULL)
        {
            bcmuLog_error("Failed to allocate!");
            remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);
        }
        else
        {
            prepareResponseHeader(response, msgHdr);
            response->dataLength = data_len;

            body = (RemoteObjGetParamNamesResponse *)(response + 1);
            body->numEntries = parray_get_count(resultParams);
            body->size = inner_len;
            data = (void *)(body + 1);
            memcpy(data, vbuf->data, inner_len);
            cmsMsg_send(msgHandle, response);
            cmsMem_free(response);
        }
        cmsVbuf_destroy(vbuf);
    }

    parray_free(resultParams);


    return;
}

static void processSetParams(CmsMsgHeader *msgHdr)
{
    RemoteObjSetParamsRequest *req;
    CmsMsgHeader *response;
    RemoteObjSetParamsResponse *body;
    int i, msg_len, data_len;
    UINT32 *data;
    void *sData;
    ParamArray *pList;
    CmsVbuf *vbuf;
    BcmRet ret;
    CmsRet cret = CMSRET_SUCCESS;

    // Sanity check lengths and sizes to make Coverity happy
    if ((msgHdr->dataLength < sizeof(RemoteObjSetParamsRequest)) ||
        (msgHdr->dataLength > CMS_MSG_MAX_LENGTH))
    {
        bcmuLog_error("Invalid dataLength %u", msgHdr->dataLength);
        cret = CMSRET_INVALID_ARGUMENTS;
    }
    else
    {
       req = (RemoteObjSetParamsRequest *)(msgHdr + 1);
       if (req->size + sizeof(RemoteObjSetParamsRequest) != msgHdr->dataLength)
       {
           bcmuLog_error("size mismatch: dataLength %u, size %u",
                         msgHdr->dataLength, req->size);
           cret = CMSRET_INVALID_ARGUMENTS;
       }
       else if ((req->numEntries <= 0) || (req->numEntries > REMOTE_OBJ_MAX_NUMENTRIES))
       {
           bcmuLog_error("invalid numEntries %d", req->numEntries);
           cret = CMSRET_INVALID_ARGUMENTS;
       }
    }

    if (cret != CMSRET_SUCCESS)
    {
        remote_objd_sendReply(msgHandle, msgHdr, cret);
        return;
    }

    bcmuLog_debug("got CMS_MSG_REMOTE_OBJ_SET_PARAMS");


    vbuf = cmsVbuf_new();
    if (vbuf == NULL)
    {
        bcmuLog_error("Failed to create vbuf!");
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);

        return;
    }

    sData = (void *)(req + 1);
    // coverity[taint_sink_lv_call] req->size was sanity checked above
    cret = cmsVbuf_put(vbuf, sData, req->size);
    if (cret != CMSRET_SUCCESS)
    {
        bcmuLog_error("Error initialing vbuf with data! code=%d", cret);
        cmsVbuf_destroy(vbuf);
        remote_objd_sendReply(msgHandle, msgHdr, cret);

        return;
    }

    /* Start de-serialization */
    pList = parray_new();
    if (pList == NULL)
    {
        bcmuLog_error("Failed to create parray!");
        cmsVbuf_destroy(vbuf);
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);

        return;
    }

    for (i = 0; i < req->numEntries; i++)
    {
        BcmGenericParamInfo p;
        memset(&p, 0, sizeof(p));
        cmsVbuf_getString(vbuf, &p.fullpath);
        cmsVbuf_getString(vbuf, &p.type);
        cmsVbuf_getString(vbuf, &p.value);
        parray_insert(pList, &p, 1);
    }
    //De-serialization done.
    cmsVbuf_destroy(vbuf);

    ret = zbus_out_setParamValues(pList, req->flags);

    data_len = sizeof(RemoteObjSetParamsResponse) +
               req->numEntries * sizeof(UINT32);
    msg_len = sizeof(CmsMsgHeader) + data_len;
    response = cmsMem_alloc(msg_len, ALLOC_ZEROIZE);
    if (response == NULL)
    {
        bcmuLog_error("Failed to allocate!");
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);
    }
    else
    {
        prepareResponseHeader(response, msgHdr);
        response->dataLength = data_len;
        response->wordData = ret;

        body = (RemoteObjSetParamsResponse *)(response + 1);
        body->numEntries = req->numEntries;
        data = (UINT32 *)(body + 1);
        for (i = 0; i < req->numEntries; i++)
        {
            BcmGenericParamInfo *p;
            p = (BcmGenericParamInfo *)(pList->data) + i;
            *(data + i) = p->errorCode;
        }
        cmsMsg_send(msgHandle, response);
        cmsMem_free(response);
    }

    parray_free(pList);

    return;
}

static void processGetParamAttrs(CmsMsgHeader *msgHdr)
{
    RemoteObjGetParamAttributesRequest *req;
    ParamAttrArray *resultParams = NULL;
    char **fullpathArray = NULL;
    CmsVbuf *vbuf = NULL;
    BcmRet ret;
    SINT32 k;

    bcmuLog_debug("got CMS_MSG_REMOTE_OBJ_GET_PARAMATTRS");

    if ((msgHdr->dataLength < sizeof(RemoteObjGetParamAttributesRequest)) ||
        (msgHdr->dataLength > CMS_MSG_MAX_LENGTH))
    {
        bcmuLog_error("Invalid dataLength %u", msgHdr->dataLength);
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_INVALID_ARGUMENTS);
        return;
    }

    req = (RemoteObjGetParamAttributesRequest *)(msgHdr + 1);
    if ((req->numEntries <= 0) || (req->numEntries > REMOTE_OBJ_MAX_NUMENTRIES))
    {
        bcmuLog_error("invalid numEntries %d", req->numEntries);
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_INVALID_ARGUMENTS);
        return;
    }

    // Extract the serialized fullpaths from the message
    fullpathArray = (char **) cmsMem_alloc(req->numEntries * sizeof(char *), ALLOC_ZEROIZE);
    vbuf = cmsVbuf_new();
    if (fullpathArray == NULL || vbuf == NULL)
    {
        bcmuLog_error("Memory allocation failed!");
        cmsMem_free(fullpathArray);
        if (vbuf)
        {
             cmsVbuf_destroy(vbuf);
        }
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);

        return;
    }
    cmsVbuf_put(vbuf, (char *)(req+1), msgHdr->dataLength - sizeof(RemoteObjGetParamAttributesRequest));
    for (k=0; k < req->numEntries; k++)
    {
        cmsVbuf_getString(vbuf, &(fullpathArray[k]));
        bcmuLog_debug("extracted[%d] %s", k, fullpathArray[k]);
    }

    cmsVbuf_destroy(vbuf);
    vbuf = NULL;

    /*
     * Call lower layer.
     */
    ret = zbus_out_getParamAttributes((const char **)fullpathArray, req->numEntries,
                                      req->nextLevelOnly, req->flags,
                                      &resultParams);

    // done with string array, free it.
    cmsUtl_freeArrayOfStrings(&fullpathArray, req->numEntries);

    if (ret != BCMRET_SUCCESS)
    {
        bcmuLog_error("Failed to get data via bus!");
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);
    }
    else
    {
        CmsMsgHeader *response;
        RemoteObjGetParamAttributesResponse *body;
        int msg_len, data_len, inner_len;

        vbuf = serializeParamAttrArray(resultParams);
        if (vbuf == NULL)
        {
            bcmuLog_error("Failed to create vbuf!");
            remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);
            pAttrArray_free(resultParams);

            return;
        }

        inner_len = cmsVbuf_getSize(vbuf);
        data_len = sizeof(RemoteObjGetParamAttributesResponse) + inner_len;
        msg_len = sizeof(CmsMsgHeader) + data_len;
        bcmuLog_notice("inner_len=%d, data_len=%d, msg_len=%d", inner_len, data_len, msg_len);

        response = cmsMem_alloc(msg_len, ALLOC_ZEROIZE);
        if (response == NULL)
        {
            bcmuLog_error("Failed to allocate!");
            remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);
        }
        else
        {
            void *data;
            prepareResponseHeader(response, msgHdr);
            response->dataLength = data_len;
            body = (RemoteObjGetParamAttributesResponse *)(response + 1);
            body->numEntries = pAttrArray_get_count(resultParams);
            body->size = inner_len;
            data = (void *)(body + 1);
            memcpy(data, vbuf->data, inner_len);
            cmsMsg_send(msgHandle, response);
            cmsMem_free(response);
        }
        cmsVbuf_destroy(vbuf);
    }

    pAttrArray_free(resultParams);


    return;
}

static void processSetParamAttrs(CmsMsgHeader *msgHdr)
{
    RemoteObjSetParamAttributesRequest *req;
    BcmGenericParamAttr *paramAttrArray;
    ParamAttrArray *pa;  // this is a vbuf of BcmGenericParamAttr's
    CmsVbuf *vbuf = NULL;
    size_t serialized_len;
    SINT32 i;
    BcmRet ret;

    bcmuLog_debug("got CMS_MSG_REMOTE_OBJ_SET_PARAMATTRS");

    if ((msgHdr->dataLength < sizeof(RemoteObjSetParamAttributesRequest)) ||
        (msgHdr->dataLength > CMS_MSG_MAX_LENGTH))
    {
        bcmuLog_error("Invalid dataLength %u for RemoteObjSetParamAttributesRequest", msgHdr->dataLength);
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_INVALID_ARGUMENTS);
        return;
    }

    req = (RemoteObjSetParamAttributesRequest *)(msgHdr + 1);
    if ((req->numEntries <= 0) || (req->numEntries > REMOTE_OBJ_MAX_NUMENTRIES) ||
        ((size_t)req->numEntries >
         (msgHdr->dataLength - sizeof(RemoteObjSetParamAttributesRequest)) / sizeof(BcmGenericParamAttr)))
    {
        bcmuLog_error("invalid numEntries %d for dataLength %u", req->numEntries, msgHdr->dataLength);
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_INVALID_ARGUMENTS);
        return;
    }

    vbuf = cmsVbuf_new();
    if (vbuf == NULL)
    {
        bcmuLog_error("Failed to allocate vbuf!");
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);

        return;
    }

   /*
     * The format of this message is:
     * CmsMsgHeader
     * RemoteObjSetParamAttributesRequest
     * The entire paramAttrArray
     * All the fullpaths from the paramAttrArray (serialized into vbuf).
     */
    paramAttrArray = (BcmGenericParamAttr *)(req + 1);

    // The serialized fullpaths are after the paramAttrArray.
    // Extract them and put them into the paramAttrArray.
    serialized_len = msgHdr->dataLength -
                     sizeof(RemoteObjSetParamAttributesRequest) -
                     (req->numEntries * sizeof(BcmGenericParamAttr));
    cmsVbuf_put(vbuf, (char *) &(paramAttrArray[req->numEntries]), serialized_len);
    for (i=0; i < req->numEntries; i++)
    {
        cmsVbuf_getString(vbuf, &(paramAttrArray[i].fullpath));
    }
    cmsVbuf_destroy(vbuf);
    vbuf = NULL;

    pa = pAttrArray_new();
    if (pa == NULL)
    {
        bcmuLog_error("Failed to create pAttrArray!");
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);

        return;
    }

    for (i = 0; i < req->numEntries; i++)
    {
        // This insert op will transfer ownership of fullpath from paramAttrArray
        // to pa.
        ret = pAttrArray_insert(pa, &(paramAttrArray[i]), 1);
        if (ret != BCMRET_SUCCESS)
        {
            goto exit;
        }
    }
    ret = zbus_out_setParamAttributes(pa);

exit:
    pAttrArray_free(pa);
    remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);

    return;
}

static void processSaveConfig(CmsMsgHeader *msgHdr)
{
    BcmRet ret;

    bcmuLog_debug("got CMS_MSG_REMOTE_OBJ_SAVE_CONFIG");


    ret = zbus_out_saveConfig();

    remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);

    return;
}

static void processInvalidateConfig(CmsMsgHeader *msgHdr)
{
    BcmRet ret;

    bcmuLog_debug("got CMS_MSG_REMOTE_OBJ_INVALIDATE_CONFIG");


    ret = zbus_out_invalidateConfig();

    remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);

    return;
}

/* Read the configuration from psi or MDM, return it in the given buffer */
static void processReadConfig(CmsMsgHeader *msgHdr)
{
    BcmRet ret;
    char *configRead = NULL;


    bcmuLog_notice("Entered: msgType 0x%x", msgHdr->type);

    /* CMS request message to specify component list to read, and config file type: psi, mdm */
    /* zbus out will gather all the config read and concatinate to configRead */
    if (msgHdr->type == CMS_MSG_REMOTE_OBJ_READ_CONFIG)
    {
       ret = zbus_out_readConfig(&configRead, REMOTE_CONFIG_READ_PSI);
    }
    else
    {
       ret = zbus_out_readConfig(&configRead, REMOTE_CONFIG_READ_MDM);
    }

    if (ret != BCMRET_SUCCESS)
    {
        bcmuLog_error("Failed to get data via bus!");
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);
    }
    else
    {
       CmsMsgHeader *replyMsg = NULL;
       UINT32 dataLen = 0;

       // if there are no remote components, then ret == CMSRET_SUCCESS and
       // configRead == NULL.  In this case, return no data (not even a null
       // termination).
       if (configRead)
       {
          dataLen = strlen(configRead) + 1;
       }
       bcmuLog_debug("configRead=%p dataLen=%d", configRead, dataLen);
       replyMsg = cmsMem_alloc(sizeof(CmsMsgHeader) + dataLen, ALLOC_ZEROIZE);
       if (replyMsg == NULL)
       {
          bcmuLog_error("Could not allocate buffer %d bytes",
                        sizeof(CmsMsgHeader) + dataLen);
          remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) BCMRET_RESOURCE_EXCEEDED);
       }
       else
       {
          prepareResponseHeader(replyMsg, msgHdr);
          replyMsg->dataLength = dataLen;
          if (dataLen > 0)
          {
             char *body = (char *)(replyMsg + 1);
             memcpy(body, configRead, dataLen-1);
          }

          ret = (BcmRet) cmsMsg_send(msgHandle, replyMsg);
          if (ret != BCMRET_SUCCESS)
          {
             cmsLog_error("fail to send reply msg, ret=%d",ret);
          }
          CMSMEM_FREE_BUF_AND_NULL_PTR(replyMsg);
       }

       cmsMem_free(configRead);
    }

    return;
}

static void processValidateConfig(CmsMsgHeader *msgHdr)
{
    BcmRet ret;
    char *body;

    // Another check to make Coverity happy
    if (!cmsMsg_endsWithNullTermString(msgHdr))
    {
        bcmuLog_error("Did not get a NULL terminated config file, length=%u", msgHdr->dataLength);
        remote_objd_sendReply(msgHandle, msgHdr, CMSRET_INVALID_ARGUMENTS);
        return;
    }

    bcmuLog_debug("got CMS_MSG_VALIDATE_CONFIG_FILE");


    body = (char*)(msgHdr + 1);

    /* take a configuration buffer, let remote component validate it, and expect the status */
    // coverity[string_null] : we verify config file has a null termination byte when it enters the system, so no need to verify here.
    ret = zbus_out_validateConfig(body);

    remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);


    return;
}

/* given a configuration buffer, write it to PSI */
static void processWriteConfig(CmsMsgHeader *msgHdr)
{
    BcmRet ret;
    char *body;

    if (!cmsMsg_endsWithNullTermString(msgHdr))
    {
        bcmuLog_error("Did not get a NULL terminated config file, length=%u", msgHdr->dataLength);
        remote_objd_sendReply(msgHandle, msgHdr, CMSRET_INVALID_ARGUMENTS);
        return;
    }

    bcmuLog_debug("got CMS_MSG_REMOTE_OBJ_WRITE_CONFIG");


    body = (char*)msgHdr+sizeof(CmsMsgHeader);

    /* re-run validation so a direct WRITE cannot bypass CMS_MSG_VALIDATE_CONFIG_FILE checks */
    ret = zbus_out_validateConfig(body);
    if (ret != BCMRET_SUCCESS)
    {
        bcmuLog_error("config validation failed on write, ret=%d", ret);
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);
        return;
    }
    /* take a configuration buffer, let remote component validate it, and expect the status */
    ret = zbus_out_writeConfig(body);

    remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);


    return;
}

static void processGetChangedParams(CmsMsgHeader *msgHdr)
{
    BcmRet ret;
    char *stringOfChangedParams=NULL;

    bcmuLog_debug("got CMS_MSG_REMOTE_GET_CHANGED_PARAMS");


    /* CMS request message asks for a list of params changed in all the remote components*/
    ret = zbus_out_getChangedParams(&stringOfChangedParams);

    if (ret != BCMRET_SUCCESS)
    {
        bcmuLog_error("Failed to get changed params from components!");
        remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);
    }
    else
    {
       CmsMsgHeader *replyMsg;
       char *body;
       UINT32 totalLen=0;
       UINT32 dataLen=0;

       if (stringOfChangedParams == NULL)
       {
           dataLen = 0;
       }
       else
       {
          dataLen = strlen(stringOfChangedParams);
       }

       /* +1 for null terminated */
       totalLen = sizeof(CmsMsgHeader) + dataLen + 1;

       replyMsg = (CmsMsgHeader*)cmsMem_alloc(totalLen, ALLOC_ZEROIZE);
       body = (char*)(replyMsg+1);

       prepareResponseHeader(replyMsg, msgHdr);
       replyMsg->dataLength = dataLen + 1;
       memcpy(body, stringOfChangedParams,dataLen);

       ret = (BcmRet) cmsMsg_send(msgHandle, replyMsg);

       if (ret != BCMRET_SUCCESS)
       {
          cmsLog_error("fail to send reply msg, ret=%d",ret);
       }

       cmsMem_free(stringOfChangedParams);
       cmsMem_free(replyMsg);
    }


}

static void processClearAllParamValueChanges(CmsMsgHeader *msgHdr)
{
    BcmRet ret;

    bcmuLog_debug("got CMS_MSG_REMOTE_CLEAR_ALL_PARAM_VALUE_CHANGES");


    ret = zbus_out_clearAllParamValueChanges();

    remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) ret);

}

static void processGetNumberOfParamValueChanges(CmsMsgHeader *msgHdr)
{
    UINT32 num=0;

    bcmuLog_debug("got CMS_MSG_REMOTE_GET_NUM_PARAM_VALUE_CHANGES");


    /* return the count in wordData */
    zbus_out_getNumberOfParamValueChanges(&num);
    remote_objd_sendReply(msgHandle, msgHdr, (CmsRet) num);

}
