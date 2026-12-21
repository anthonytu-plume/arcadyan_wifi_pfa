/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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

/*****************************************************************************
*    Description:
*
*      Inter Process Communication utilities for OMCI daemon.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <string.h>

#include "owsvc_api.h"
#include "omci_ipc.h"
#include "omcid_priv.h"
#include "omcid_debug.h"
#include "omcisdk_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static bcmIpcMsgQueue_t *omciIpc_getReplyQ(bcmIpcMsg_t *msgReq);
static void omciIpc_sendErrorRsp(bcmIpcMsgQueue_t *replyQ, bcmIpcMsgId_t
  msgId, SINT32 retCode);
static int omcidIpcTx(bcmIpcMsgQueue_t *replyQ, UINT32 rspType, bcmIpcMsg_t
  *msgRsp, UINT32 rspPayloadSize, void *rspDataP, UINT32 txFlags);


/* ---- Private Variables ------------------------------------------------- */

static bcmIpcMsgQueue_t omcidQ;
static bcmIpcMsgQueue_t mcpdQ;
static bcmIpcMsgQueue_t httpdQ;
static bcmIpcMsgQueue_t consoledQ;
static bcmIpcMsgQueue_t basgponQ;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omcid_ipc_init
*  PURPOSE:   OMCI IPC initialization.
*  PARAMETERS:
*      None.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      The IPC is based on the queue abstraction where queue is an entity
*      connecting two endpoints: local and remote.
*      Since OMCID is built around "many-to-one" communication paradigm, IPC
*      queues are used in this way:
*        (RX) queue with valid local endpoint and NULL remote endpoint is used
*          to receive messages addressed to OMCID.
*        N (TX) queues with NULL local endpoint and valid remote endpoint will
*          be used to communicate with MCPD, CLID, HTTPD etc.
*      Addition of the client will require definition of yet another queue,
*      but since the number of clients is limited this would not be a
*      serious disadvantage.
*
*      Each client defines a queue where:
*        Local endpoint matches that used by OMCId Tx queue; remote endpoint
*        is that of OMCId Rx queue.
*****************************************************************************/
int omcid_ipc_init(void)
{
    int ret = 0;
    bcmIpcMsgQueueParam_t omciQueueParam = {0};
    bcmIpcMsgQueueParam_t clientQueueParam = {0};

    (void)unlink(OMCID_ENDPOINT);

    omciQueueParam.name = OMCI_RX_Q_NAME;
    omciQueueParam.ep_type = BCM_IPC_MSG_QUEUE_EP_DOMAIN_SOCKET;
    omciQueueParam.local_ep_address = OMCID_ENDPOINT;
    omciQueueParam.remote_ep_address = NULL;

    ret = bcm_ipc_msg_queue_create(&omcidQ, &omciQueueParam);
    if (ret)
    {
        omciLog_error("OMCID queue initialization failed, ret=%d", ret);
        return ret;
    }

    clientQueueParam.name = MCPD_TX_Q_NAME;
    clientQueueParam.ep_type = BCM_IPC_MSG_QUEUE_EP_DOMAIN_SOCKET;
    clientQueueParam.local_ep_address = NULL;
    clientQueueParam.remote_ep_address = MCPD_ENDPOINT;

    ret = bcm_ipc_msg_queue_create(&mcpdQ, &clientQueueParam);
    if (ret)
    {
        omciLog_error("MCPD-OMCID queue initialization failed, ret=%d", ret);
        goto err_destroy_omcid;
    }

    clientQueueParam.name = HTTPD_TX_Q_NAME;
    clientQueueParam.ep_type = BCM_IPC_MSG_QUEUE_EP_DOMAIN_SOCKET;
    clientQueueParam.local_ep_address = NULL;
    clientQueueParam.remote_ep_address = HTTPD_ENDPOINT;

    ret = bcm_ipc_msg_queue_create(&httpdQ, &clientQueueParam);
    if (ret)
    {
        omciLog_error("HTTPD-OMCID queue initialization failed, ret=%d", ret);
        goto err_destroy_mcpd;
    }

    clientQueueParam.name = CONSOLED_TX_Q_NAME;
    clientQueueParam.ep_type = BCM_IPC_MSG_QUEUE_EP_DOMAIN_SOCKET;
    clientQueueParam.local_ep_address = NULL;
    clientQueueParam.remote_ep_address = CONSOLED_ENDPOINT;

    ret = bcm_ipc_msg_queue_create(&consoledQ, &clientQueueParam);
    if (ret)
    {
        omciLog_error("CONSOLED-OMCID queue initialization failed, ret=%d", ret);
        goto err_destroy_httpd;
    }

#if defined(SUPPORT_BAS2)
    clientQueueParam.name = BASGPON_TX_Q_NAME;
    clientQueueParam.ep_type = BCM_IPC_MSG_QUEUE_EP_DOMAIN_SOCKET;
    clientQueueParam.local_ep_address = NULL;
    clientQueueParam.remote_ep_address = BASGPON_ENDPOINT;

    ret = bcm_ipc_msg_queue_create(&basgponQ, &clientQueueParam);
    if (ret)
    {
        omciLog_error("BASGPON-OMCID queue initialization failed, ret=%d", ret);
        goto err_destroy_consoled;
    }
#endif /* SUPPORT_BAS2 */

    return ret;

#if defined(SUPPORT_BAS2)
err_destroy_consoled:
    bcm_ipc_msg_queue_destroy(&consoledQ);
#endif /* SUPPORT_BAS2 */
err_destroy_httpd:
    bcm_ipc_msg_queue_destroy(&httpdQ);
err_destroy_mcpd:
    bcm_ipc_msg_queue_destroy(&mcpdQ);
err_destroy_omcid:
    bcm_ipc_msg_queue_destroy(&omcidQ);
    (void)unlink(OMCID_ENDPOINT);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_mcpd_send_reply_handler
*  PURPOSE:   Perform OMCI admission control and send response back to MCPD.
*  PARAMETERS:
*      msgReq - pointer to the received IPC message.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      None.
*****************************************************************************/
static int omciIpc_mcpd_send_reply_handler(bcmIpcMsg_t *msgReq)
{
    int ret = 0;
    CmsRet cmsRet = CMSRET_SUCCESS;
    UINT32 rspPayloadSize = 0;
    UINT32 mcastVlan = OMCI_INVALID_VLAN;
    bcmIpcMsgQueue_t *replyQ = NULL;
    OmciIgmpMsgBody *msgBody = (OmciIgmpMsgBody*)(msgReq->data);
    char *bufP = NULL;
    bcmIpcMsg_t *msgRsp = NULL;
    omciMsgMcastAclReply_t *rspDataP = NULL;

    replyQ = omciIpc_getReplyQ(msgReq);
    if (replyQ == NULL)
    {
        omciLog_error("omciIpc_getReplyQ() failed");
        return -1;
    }

    if ((msgReq->data == NULL) || (msgReq->size < sizeof(OmciIgmpMsgBody)))
    {
        omciLog_error("IGMP_ACL_REQ: malformed request, data=%p size=%u",
          msgReq->data, msgReq->size);
        omciIpc_sendErrorRsp(replyQ, OMCI_IPC_IGMP_ACL_RSP, OMCI_IPC_RET_ERROR);
        return -1;
    }

    cmsRet = osapi_handleIgmpReq(msgBody, &mcastVlan);

    rspPayloadSize = sizeof(omciMsgMcastAclReply_t);
    bufP = (char*)malloc(sizeof(bcmIpcMsg_t) + rspPayloadSize);
    if (bufP == NULL)
    {
        omciLog_error("malloc() failed");
        return -1;
    }
    msgRsp = (bcmIpcMsg_t*)bufP;

    rspDataP = (omciMsgMcastAclReply_t*)((char*)msgRsp +
      sizeof(bcmIpcMsg_t));
    rspDataP->retCode = (cmsRet == CMSRET_SUCCESS) ?
      (UINT32)OMCI_IPC_RET_SUCCESS : (UINT32)OMCI_IPC_RET_NOT_FOUND;
    rspDataP->vlan = mcastVlan;

    msgRsp->type = OMCI_IPC_IGMP_ACL_RSP;
    msgRsp->send_flags = 0;
    msgRsp->data = (void*)rspDataP;
    msgRsp->size = rspPayloadSize;

    if ((ret = bcm_ipc_msg_send_std(replyQ, msgRsp)) != 0)
    {
        omciLog_error("bcm_ipc_msg_send_std() failed, ret=%d.", ret);
    }
    else
    {
        omciLog_debug("bcm_ipc_msg_send_std() OK.");
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_setDebugDataHandler
*  PURPOSE:   Perform debug data processing and send the response back.
*  PARAMETERS:
*      msgReq - pointer to the received IPC message.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      None.
*****************************************************************************/
static int omciIpc_setDebugDataHandler(bcmIpcMsg_t *msgReq)
{
    bcmIpcMsgQueue_t *replyQ = NULL;
    CmsRet cmsRet = CMSRET_SUCCESS;
    OmciDebugData *msgBody = (OmciDebugData*)(msgReq->data);

    replyQ = omciIpc_getReplyQ(msgReq);
    if (replyQ == NULL)
    {
        omciLog_error("omciIpc_getReplyQ() failed");
        return -1;
    }

    cmsRet = omcidDebug_setDebugData(msgBody);
    if (cmsRet == CMSRET_SUCCESS)
    {
        omciIpc_sendErrorRsp(replyQ, OMCI_IPC_SET_DEBUG_DATA_RSP,
          OMCI_IPC_RET_SUCCESS);
    }
    else
    {
        omciIpc_sendErrorRsp(replyQ, OMCI_IPC_SET_DEBUG_DATA_RSP,
          OMCI_IPC_RET_UNSUPPORTED);
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_getDebugFlagsHandler
*  PURPOSE:   OMCI server-side implementation to get the OMCI debug flags.
*  PARAMETERS:
*      msgReq - pointer to the received IPC message.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      None.
*****************************************************************************/
static int omciIpc_getDebugFlagsHandler(bcmIpcMsg_t *msgReq)
{
    int ret = 0;
    bcmIpcMsgQueue_t *replyQ = NULL;
    UINT32 rspPayloadSize;
    char *bufP = NULL;
    bcmIpcMsg_t *msgRsp = NULL;
    omciMsgDebugFlagsReply_t *rspDataP = NULL;

    replyQ = omciIpc_getReplyQ(msgReq);
    if (replyQ == NULL)
    {
        omciLog_error("omciIpc_getReplyQ() failed");
        return -1;
    }

    rspPayloadSize = sizeof(omciMsgDebugFlagsReply_t);

    bufP = (char*)malloc(sizeof(bcmIpcMsg_t) + rspPayloadSize);
    if (bufP == NULL)
    {
        omciLog_error("malloc() failed");
        return -1;
    }

    msgRsp = (bcmIpcMsg_t*)bufP;

    rspDataP = (omciMsgDebugFlagsReply_t*)((char*)msgRsp + sizeof(bcmIpcMsg_t));
    rspDataP->retCode = OMCI_IPC_RET_SUCCESS;
    rspDataP->debugFlags = getOmcidDebugInfo();

    msgRsp->type = OMCI_IPC_GET_DEBUG_FLAGS_RSP;
    msgRsp->send_flags = 0;
    msgRsp->data = (void*)rspDataP;
    msgRsp->size = rspPayloadSize;

    if ((ret = bcm_ipc_msg_send_std(replyQ, msgRsp)) != 0)
    {
        omciLog_error("bcm_ipc_msg_send_std() failed, ret=%d.", ret);
    }
    else
    {
        omciLog_debug("bcm_ipc_msg_send_std() OK.");
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_setDebugFlagsHandler
*  PURPOSE:   OMCI server-side implementation to set the OMCI debug flags.
*  PARAMETERS:
*      msgReq - pointer to the received IPC message.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      None.
*****************************************************************************/
static int omciIpc_setDebugFlagsHandler(bcmIpcMsg_t *msgReq)
{
    int ret = 0;
    bcmIpcMsgQueue_t *replyQ = NULL;
    UINT32 rspPayloadSize;
    UINT32 debugFlags = 0;
    char *bufP = NULL;
    bcmIpcMsg_t *msgRsp = NULL;
    omciMsgDebugFlagsReply_t *rspDataP = NULL;

    replyQ = omciIpc_getReplyQ(msgReq);
    if (replyQ == NULL)
    {
        omciLog_error("omciIpc_getReplyQ() failed");
        return -1;
    }

    if ((msgReq->data == NULL) || (msgReq->size < sizeof(UINT32)))
    {
        omciLog_error("SET_DEBUG_FLAGS: malformed request, data=%p size=%u",
          msgReq->data, msgReq->size);
        omciIpc_sendErrorRsp(replyQ, OMCI_IPC_SET_DEBUG_FLAGS_RSP,
          OMCI_IPC_RET_ERROR);
        return -1;
    }

    debugFlags = *(UINT32*)(msgReq->data);

    osapi_setOmciDebugInfo(debugFlags);
    setOmcidDebugInfo(debugFlags);

    rspPayloadSize = sizeof(omciMsgDebugFlagsReply_t);

    bufP = (char*)malloc(sizeof(bcmIpcMsg_t) + rspPayloadSize);
    if (bufP == NULL)
    {
        omciLog_error("malloc() failed");
        return -1;
    }

    msgRsp = (bcmIpcMsg_t*)bufP;

    rspDataP = (omciMsgDebugFlagsReply_t*)((char*)msgRsp + sizeof(bcmIpcMsg_t));
    rspDataP->retCode = OMCI_IPC_RET_SUCCESS;
    rspDataP->debugFlags = getOmcidDebugInfo();

    msgRsp->type = OMCI_IPC_SET_DEBUG_FLAGS_RSP;
    msgRsp->send_flags = 0;
    msgRsp->data = (void*)rspDataP;
    msgRsp->size = rspPayloadSize;

    if ((ret = bcm_ipc_msg_send_std(replyQ, msgRsp)) != 0)
    {
        omciLog_error("bcm_ipc_msg_send_std() failed, ret=%d.", ret);
    }
    else
    {
        omciLog_debug("bcm_ipc_msg_send_std() OK.");
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_getInsightsHandler
*  PURPOSE:   OMCI server-side implementation to get the OMCI insights.
*  PARAMETERS:
*      msgReq - pointer to the received IPC message.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omciIpc_getInsightsHandler(bcmIpcMsg_t *msgReq)
{
    bcmIpcMsgQueue_t *replyQ = NULL;
    UINT32 rspPayloadSize;
    char *bufP = NULL;
    char *dataP = NULL;
    UINT32 len = 0;
    bcmIpcMsg_t *msgRsp = NULL;
    omciMsgInsightsReply_t *rspDataP = NULL;
    CmsRet cmsRet = CMSRET_SUCCESS;
    int ret = 0;

    if (msgReq == NULL)
    {
        omciLog_error("msgReq is NULL");
        return -1;
    }

    replyQ = omciIpc_getReplyQ(msgReq);
    if (replyQ == NULL)
    {
        omciLog_error("omciIpc_getReplyQ() failed");
        return -1;
    }

    cmsRet = osapi_getInsights(&dataP, &len);
    if (cmsRet != CMSRET_SUCCESS)
    {
        omciLog_error("osapi_getInsights() failed, ret=%d", cmsRet);
        omciIpc_sendErrorRsp(replyQ, OMCI_IPC_GET_INSIGHTS_RSP,
          OMCI_IPC_RET_ERROR);
        return -1;
    }

    rspPayloadSize = sizeof(omciMsgInsightsReply_t) + len;

    bufP = (char*)malloc(sizeof(bcmIpcMsg_t) + rspPayloadSize);
    if (bufP == NULL)
    {
        omciLog_error("malloc() failed");
        ret = -1;
        goto out;
    }

    msgRsp = (bcmIpcMsg_t*)bufP;

    rspDataP = (omciMsgInsightsReply_t*)((char*)msgRsp +
      sizeof(bcmIpcMsg_t));
    rspDataP->retCode = OMCI_IPC_RET_SUCCESS;
    rspDataP->len = len;
    /* Payload. */
    if (len != 0)
    {
        memcpy(rspDataP->buf, dataP, len);
    }

    ret = omcidIpcTx(replyQ, OMCI_IPC_GET_INSIGHTS_RSP, msgRsp, rspPayloadSize,
      rspDataP, 0);

out:
    cmsMem_free(dataP);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_mcpd_send_mib_reset
*  PURPOSE:   Send OMCI MIB reset command to MCPD.
*  PARAMETERS:
*      None.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      An example of sending IPC message from OMCI to another process.
*****************************************************************************/
int omciIpc_mcpd_send_mib_reset(void)
{
    int ret = 0;
    bcmIpcMsg_t *msgP = (bcmIpcMsg_t*)calloc(1, sizeof(bcmIpcMsg_t));

    if (msgP == NULL)
    {
        omciLog_error("calloc() failed; cannot send OMCI_IPC_MCPD_MIB_RESET");
        return -1;
    }

    msgP->type = OMCI_IPC_MCPD_MIB_RESET;
    msgP->size = 0;
    msgP->send_flags = 0;
    msgP->data = NULL;

    if ((ret = bcm_ipc_msg_send_std(&mcpdQ, msgP)) != 0)
    {
        omciLog_error("could not send out OMCI_IPC_MCPD_MIB_RESET, ret=%d", ret);
    }
    else
    {
        omciLog_notice("sent out OMCI_IPC_MCPD_MIB_RESET from OMCID");
    }
    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_getReplyQ
*  PURPOSE:   Get OMCI response queue ID.
*  PARAMETERS:
*      msgReq - pointer to the received IPC message.
*  RETURNS:
*      Pointer to the Tx queue.
*  NOTES:
*      None.
*****************************************************************************/
static bcmIpcMsgQueue_t *omciIpc_getReplyQ(bcmIpcMsg_t *msgReq)
{
    bcmIpcMsgQueue_t *replyQ = (bcmIpcMsgQueue_t*)NULL;
    const char *expectedEp = NULL;

    if (msgReq != NULL)
    {
        switch (msgReq->sender)
        {
           case HTTPD_CLIENT:
               replyQ = &httpdQ;
               expectedEp = HTTPD_ENDPOINT;
               break;
           case CONSOLED_CLIENT:
               replyQ = &consoledQ;
               expectedEp = CONSOLED_ENDPOINT;
               break;
           case MCPD_CLIENT:
               replyQ = &mcpdQ;
               expectedEp = MCPD_ENDPOINT;
               break;
           case BASGPON_CLIENT:
               replyQ = &basgponQ;
               expectedEp = BASGPON_ENDPOINT;
               break;
           default:
               omciLog_error("Message type=%d illegal sender=%d\n",
                 msgReq->type, msgReq->sender);
               return (bcmIpcMsgQueue_t*)NULL;
        }

        if (expectedEp != NULL)
        {
            if (msgReq->src_ep[0] == '\0' || strcmp(msgReq->src_ep, expectedEp) != 0)
            {
                omciLog_error("Message type=%d sender spoofing detected, "
                  "claimed sender=%d (%s), actual src_ep=%s\n",
                  msgReq->type, msgReq->sender, expectedEp,
                  msgReq->src_ep[0] ? msgReq->src_ep : "unbound/none");
                return (bcmIpcMsgQueue_t*)NULL;
            }
        }
    }

    return replyQ;
}

/*****************************************************************************
*  FUNCTION:  omcidIpcTx
*  PURPOSE:   Common IPC Tx logic.
*  PARAMETERS:
*      replyQ - pointer to reply queue.
*      rspType - response type.
*      msgRspP - pointer to response message.
*      rspPayloadSize - response payload size.
*      rspDataP - pointer to response payload.
*      txFlags - send flags.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
static int omcidIpcTx(bcmIpcMsgQueue_t *replyQ, UINT32 rspType, bcmIpcMsg_t
  *msgRspP, UINT32 rspPayloadSize, void *rspDataP, UINT32 txFlags)
{
    int ret = 0;

    /* Header. */
    msgRspP->type = rspType;
    msgRspP->send_flags = txFlags;
    msgRspP->data = rspDataP;
    msgRspP->size = rspPayloadSize;

    if ((ret = bcm_ipc_msg_send_std(replyQ, msgRspP)) != 0)
    {
        omciLog_error("bcm_ipc_msg_send_std() failed, ret=%d", ret);
    }
    else
    {
        omciLog_debug("bcm_ipc_msg_send_std() OK");
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_sendErrorRsp
*  PURPOSE:   Generic error response function.
*  PARAMETERS:
*      replyQ - pointer to reply queue.
*      msgId - IPC message id.
*      retCode - error code.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omciIpc_sendErrorRsp(bcmIpcMsgQueue_t *replyQ, bcmIpcMsgId_t msgId,
  SINT32 retCode)
{
    UINT32 rspPayloadSize;
    char *bufP = NULL;
    omciMsgErrorReply_t *rspDataP = NULL;
    bcmIpcMsg_t *msgRsp = NULL;

    rspPayloadSize = sizeof(omciMsgErrorReply_t);

    bufP = (char*)malloc(sizeof(bcmIpcMsg_t) + rspPayloadSize);
    if (bufP == NULL)
    {
        omciLog_error("malloc() failed");
        return;
    }

    msgRsp = (bcmIpcMsg_t*)bufP;

    rspDataP = (omciMsgErrorReply_t*)((char*)msgRsp + sizeof(bcmIpcMsg_t));
    rspDataP->retCode = (UINT32)retCode;

    if (omcidIpcTx(replyQ, msgId, msgRsp, rspPayloadSize, rspDataP, 0) != 0)
    {
        omciLog_error("omcidIpcTx() failed, msgId=%u", msgId);
    }
}

/*****************************************************************************
*  FUNCTION:  omciIpc_getMeObjHandler
*  PURPOSE:   OMCI server-side implementation to get the OMCI object instance
*             of the specified oid and instance id.
*  PARAMETERS:
*      msgReq - pointer to the IPC message.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omciIpc_getMeObjHandler(bcmIpcMsg_t *msgReq)
{
    bcmIpcMsgQueue_t *replyQ = NULL;
    omciMsgGetMeObj_t *reqDataP = NULL;
    UBOOL8 found = FALSE;
    OmciMeObjData objData;
    UINT32 rspPayloadSize;
    char *bufP = NULL;
    int ret = 0;
    bcmIpcMsg_t *msgRsp = NULL;
    omciMsgGetMeReply_t *rspDataP = NULL;

    if (msgReq == NULL)
    {
        omciLog_error("msgReq is NULL");
        return -1;
    }

    replyQ = omciIpc_getReplyQ(msgReq);
    if (replyQ == NULL)
    {
        omciLog_error("omciIpc_getReplyQ() failed");
        return -1;
    }

    reqDataP = (omciMsgGetMeObj_t*)(msgReq->data);
    if ((reqDataP == NULL) || (msgReq->size < sizeof(omciMsgGetMeObj_t)))
    {
        omciLog_error("reqDataP is NULL or size %u < %u",
          msgReq->size, (UINT32)sizeof(omciMsgGetMeObj_t));
        return -1;
    }

    omciLog_debug("Enter, oid=%u, meId=%u, opcode=%u",
      reqDataP->oid, reqDataP->meId, reqDataP->opCode);

    found = osapi_getOmciMe(reqDataP->opCode, reqDataP->oid, reqDataP->meId,
      &objData);
    if (found != TRUE)
    {
        omciIpc_sendErrorRsp(replyQ, OMCI_IPC_GET_ME_RSP,
          OMCI_IPC_RET_NOT_FOUND);
        return -1;
    }

    /* Check whether the data exceeds the response buffer. */
    if ((objData.objSize + objData.extSize) > OMCI_IPC_OBJ_BUF_MAXLEN)
    {
        omciLog_error("Unexpected large response %u, max %u",
          objData.objSize + objData.extSize, OMCI_IPC_OBJ_BUF_MAXLEN);
        ret = -1;
        goto out;
    }

    rspPayloadSize = sizeof(omciMsgGetMeReply_t);

    bufP = (char*)malloc(sizeof(bcmIpcMsg_t) + rspPayloadSize);
    if (bufP == NULL)
    {
        omciLog_error("malloc() failed");
        ret = -1;
        goto out;
    }

    msgRsp = (bcmIpcMsg_t*)bufP;

    rspDataP = (omciMsgGetMeReply_t*)((char*)msgRsp + sizeof(bcmIpcMsg_t));
    rspDataP->retCode = OMCI_IPC_RET_SUCCESS;

    /* Payload. */
    rspDataP->paramNum = objData.paramNum;
    rspDataP->objSize = objData.objSize;
    rspDataP->extSize = objData.extSize;

    memcpy(&rspDataP->paramInfo, &objData.paramInfo,
      objData.paramNum * sizeof(OmciParamExtInfo_t));
    memcpy(&rspDataP->obj, objData.objP, objData.objSize);

    if (objData.extSize != 0)
    {
        memcpy(&rspDataP->obj[objData.objSize], objData.extP, objData.extSize);
    }

    ret = omcidIpcTx(replyQ, OMCI_IPC_GET_ME_RSP, msgRsp, rspPayloadSize,
      rspDataP, 0);

#ifdef IPC_DEBUG
    {
        UINT8 *extP = &rspDataP->obj[objData.objSize];
        while (extP <= rspDataP->obj + rspDataP->objSize + rspDataP->extSize)
        {
            omciPrintf("%s\n", (char*)extP);
            extP += strlen((char*)extP) + 1;
        }
    }
#endif /* IPC_DEBUG */

out:
    if (objData.objP != NULL)
    {
        mibWrapper_checkAndFreeObj(objData.objP);
    }
    if (objData.extP != NULL)
    {
        cmsMem_free(objData.extP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_getMeListHandler
*  PURPOSE:   OMCI server-side implementation to get the list of OMCI
*             object instances, excluding place holders.
*  PARAMETERS:
*      msgReq - pointer to the IPC message.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omciIpc_getMeListHandler(bcmIpcMsg_t *msgReq)
{
    bcmIpcMsgQueue_t *replyQ = NULL;
    int ret = 0;
    CmsRet cmsRet = CMSRET_SUCCESS;
    OmciObjKey *omciMeListP = NULL;
    OmciObjKey *omciEntryP = NULL;
    SINT32 entryNum;
    char *bufP = NULL;
    bcmIpcMsg_t *msgRsp = NULL;
    omciIpcArrayReplyHdr_t *rspDataP = NULL;
    omciMsgObject_t *rspEntryP = NULL;
    SINT32 entryI;
    UINT32 rspPayloadSize;

    if (msgReq == NULL)
    {
        omciLog_error("msgReq is NULL");
        return -1;
    }

    replyQ = omciIpc_getReplyQ(msgReq);
    if (replyQ == NULL)
    {
        omciLog_error("omciIpc_getReplyQ() failed");
        return -1;
    }

    cmsRet = osapi_getMeList(&omciMeListP, &entryNum);
    if (cmsRet != CMSRET_SUCCESS)
    {
        omciLog_error("osapi_getMeList() failed, ret=%d",
          cmsRet);
        omciIpc_sendErrorRsp(replyQ, OMCI_IPC_GET_ME_LIST_RSP,
          OMCI_IPC_RET_ERROR);
        return -1;
    }

    rspPayloadSize = entryNum * sizeof(omciMsgObject_t);
    rspPayloadSize += sizeof(omciIpcArrayReplyHdr_t);
    bufP = (char*)malloc(sizeof(bcmIpcMsg_t) + rspPayloadSize);
    if (bufP == NULL)
    {
        omciLog_error("malloc() failed");
        ret = -1;
        goto out;
    }

    msgRsp = (bcmIpcMsg_t*)bufP;

    rspDataP = (omciIpcArrayReplyHdr_t*)((char*)msgRsp + sizeof(bcmIpcMsg_t));
    rspDataP->retCode = OMCI_IPC_RET_SUCCESS;
    /* Payload. */
    rspDataP->entryNum = entryNum;
    rspEntryP = (omciMsgObject_t*)&rspDataP->obj[0];
    omciEntryP = omciMeListP;
    for (entryI = 0; entryI < entryNum; entryI++)
    {
        rspEntryP->oid = omciEntryP->oid;
        rspEntryP->meId = omciEntryP->meId;
        rspEntryP++;
        omciEntryP++;
    }

    ret = omcidIpcTx(replyQ, OMCI_IPC_GET_ME_LIST_RSP, msgRsp,
      rspPayloadSize, rspDataP, 0);

out:
    cmsMem_free(omciMeListP);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_getParamInfoHandler
*  PURPOSE:   OMCI server-side implementation to get the list of OMCI
*             attributes (not the actual values).
*  PARAMETERS:
*      msgReq - pointer to the IPC message.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omciIpc_getParamInfoHandler(bcmIpcMsg_t *msgReq)
{
    bcmIpcMsgQueue_t *replyQ = NULL;
    int ret = 0;
    CmsRet cmsRet = CMSRET_SUCCESS;
    SINT32 entryNum = 0;
    char *bufP = NULL;
    bcmIpcMsg_t *msgRsp = NULL;
    omciMsgGetParamInfo_t *reqDataP = NULL;
    omciIpcArrayReplyHdr_t *rspDataP = NULL;
    OmciParamInfo_t *rspEntryP = NULL;
    OmciParamInfo_t *omciParamInfoListP = NULL;
    OmciParamInfo_t *omciEntryP = NULL;
    SINT32 entryI;
    UINT32 rspPayloadSize;

    if (msgReq == NULL)
    {
        omciLog_error("msgReq is NULL");
        return -1;
    }

    replyQ = omciIpc_getReplyQ(msgReq);
    if (replyQ == NULL)
    {
        omciLog_error("omciIpc_getReplyQ() failed");
        return -1;
    }

    reqDataP = (omciMsgGetParamInfo_t*)(msgReq->data);
    if ((reqDataP == NULL) || (msgReq->size < sizeof(omciMsgGetParamInfo_t)))
    {
        omciLog_error("reqDataP is NULL or size %u < %u",
          msgReq->size, (UINT32)sizeof(omciMsgGetParamInfo_t));
        return -1;
    }

    cmsRet = osapi_getParamInfo(reqDataP->oid, &omciParamInfoListP,
      &entryNum);
    if (cmsRet != CMSRET_SUCCESS)
    {
        omciLog_error("omcimib_getParamInfo() failed, ret=%d",
          cmsRet);
        omciIpc_sendErrorRsp(replyQ, OMCI_IPC_GET_PARAM_INFO_RSP,
          OMCI_IPC_RET_ERROR);
        return -1;
    }

    rspPayloadSize = entryNum * sizeof(OmciParamInfo_t);
    rspPayloadSize += sizeof(omciIpcArrayReplyHdr_t);
    bufP = (char*)malloc(sizeof(bcmIpcMsg_t) + rspPayloadSize);
    if (bufP == NULL)
    {
        omciLog_error("malloc() failed");
        ret = -1;
        goto out;
    }

    msgRsp = (bcmIpcMsg_t*)bufP;

    rspDataP = (omciIpcArrayReplyHdr_t*)((char*)msgRsp +
      sizeof(bcmIpcMsg_t));
    rspDataP->retCode = OMCI_IPC_RET_SUCCESS;
    /* Payload. */
    rspDataP->entryNum = entryNum;
    rspEntryP = (OmciParamInfo_t*)&rspDataP->obj[0];
    omciEntryP = omciParamInfoListP;
    for (entryI = 0; entryI < entryNum; entryI++)
    {
        memcpy(rspEntryP, omciEntryP, sizeof(OmciParamInfo_t));
        rspEntryP++;
        omciEntryP++;
    }

    ret = omcidIpcTx(replyQ, OMCI_IPC_GET_PARAM_INFO_RSP, msgRsp,
      rspPayloadSize, rspDataP, 0);

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcid_ipc_msg_handler
*  PURPOSE:   Read and process messages on the Rx queue.
*  PARAMETERS:
*      None.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omcid_ipc_msg_handler(void)
{
    bcmIpcMsg_t *pMsg = NULL;
    int rv;

    rv = bcm_ipc_msg_recv(&omcidQ, 0, &pMsg);
    if (rv > 0)
    {
        switch (pMsg->type)
        {
        case OMCI_IPC_GET_ME_REQ:
            rv = omciIpc_getMeObjHandler(pMsg);
            break;

        case OMCI_IPC_SET_ME_REQ:
        case OMCI_IPC_GET_OBJ_REQ:
        case OMCI_IPC_CVRT_FP_2_PD_REQ:
        case OMCI_IPC_CVRT_PD_2_FP_REQ:
        case OMCI_IPC_STATS_RESET:
            omciLog_error("Message type %d obsolete", pMsg->type);
            rv = -1;
            break;

        case OMCI_IPC_IGMP_ACL_REQ:
            rv = omciIpc_mcpd_send_reply_handler(pMsg);
            break;

        case OMCI_IPC_GET_ME_LIST_REQ:
            rv = omciIpc_getMeListHandler(pMsg);
            break;

        case OMCI_IPC_GET_PARAM_INFO_REQ:
            rv = omciIpc_getParamInfoHandler(pMsg);
            break;

        case OMCI_IPC_SET_DEBUG_DATA_REQ:
            rv = omciIpc_setDebugDataHandler(pMsg);
            break;

        case OMCI_IPC_GET_DEBUG_FLAGS_REQ:
            rv = omciIpc_getDebugFlagsHandler(pMsg);
            break;

        case OMCI_IPC_SET_DEBUG_FLAGS_REQ:
            rv = omciIpc_setDebugFlagsHandler(pMsg);
            break;

        case OMCI_IPC_GET_INSIGHTS_REQ:
            rv = omciIpc_getInsightsHandler(pMsg);
            break;

        default:
            omciLog_error("Message type %d handling not implemented yet",
              pMsg->type);
            rv = -1;
        }

        free(pMsg);
    }
    return rv;
}

/*****************************************************************************
*  FUNCTION:  omcid_get_queue_fd
*  PURPOSE:   Get OMCI Rx queue ID.
*  PARAMETERS:
*      None.
*  RETURNS:
*      OMCI Rx queue ID.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omcid_get_queue_fd(void)
{
    return (UINT32)omcidQ.ep;
}
