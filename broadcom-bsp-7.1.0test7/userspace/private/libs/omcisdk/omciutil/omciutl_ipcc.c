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
*      OMCI Inter Process Communication client API implementation.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omci_ipc.h"
#include "omciobj_defs.h"
#include "omciutl_cmn.h"


/* ---- Private Constants and Types --------------------------------------- */

#define MSECS_IN_SEC 1000
#define IPC_RX_TIMEOUT 30000 /* ms */


/* ---- Macro API definitions --------------------------------------------- */

#define _LOG_NAME "omci_ipcc"

#define OMCI_IPC_CLIENT_ERROR
/* #define OMCI_IPC_CLIENT_DEBUG */

#ifdef OMCI_IPC_CLIENT_ERROR
#define omciIpc_logError(fmt, arg...)     \
  printf("[ERROR " "%s" "] %-10s, %d: " fmt "\n",  \
  _LOG_NAME, __FUNCTION__, __LINE__, ##arg);
#else
#define omciIpc_logError(fmt, arg...)
#endif

#ifdef OMCI_IPC_CLIENT_DEBUG
#define omciIpc_logInfo(fmt, arg...)      \
    printf("[INFO " "%s" "] %-10s, %d: " fmt "\n", \
    _LOG_NAME, __FUNCTION__, __LINE__, ##arg);
#else
#define omciIpc_logInfo(fmt, arg...)
#endif


/* ---- Private Function Prototypes --------------------------------------- */

static bcmIpcMsg_t* omciIpc_keepReading(bcmIpcMsgQueue_t *clientQp,
  bcmIpcMsgId_t expectedMsgType);
static int omciIpcTxRx(bcmIpcModuleId_t src, bcmIpcMsg_t *msgReqP,
  UINT32 reqType, UINT32 reqSize, void *reqDataP, UINT32 txFlags,
  UINT32 expectedRspType, bcmIpcMsg_t **msgRspPP);


/* ---- Private Variables ------------------------------------------------- */

static bcmIpcMsgQueue_t clientQ;
static bcmIpcModuleId_t sender = -1;
static char* clientIdToName[] =
{
    "MCPD",
    "HTTPD",
    "CONSOLED",
    "BASGPON"
};


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omciIpcTxRx
*  PURPOSE:   Common IPC Tx & Rx logic.
*  PARAMETERS:
*      src - sender.
*      msgReqP - pointer to message request.
*      reqType - message request type.
*      reqSize - request size.
*      reqDataP - pointer to request payload.
*      txFlags - send flags.
*      expectedRspType - expected response type.
*      msgRspPP - pointer to message response.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
static int omciIpcTxRx(bcmIpcModuleId_t src, bcmIpcMsg_t *msgReqP,
  UINT32 reqType, UINT32 reqSize, void *reqDataP, UINT32 txFlags,
  UINT32 expectedRspType, bcmIpcMsg_t **msgRspPP)
{
    int ipcRc;
    bcmIpcMsg_t *msgRspP = NULL;
    bcmIpcMsgQueue_t *clientQp = NULL;

    msgReqP->type = reqType;
    msgReqP->size = reqSize;
    msgReqP->send_flags = txFlags;
    msgReqP->data = (void*)reqDataP;
    msgReqP->sender = src;

    clientQp = omciIpc_getQ();

    if ((ipcRc = bcm_ipc_msg_send_std(clientQp, msgReqP)) != 0)
    {
        omciIpc_logError("Send %u failed, ret=%d", reqType, ipcRc);
        return -1;
    }
    else
    {
        omciIpc_logInfo("Sent out %u", reqType);
    }

    ipcRc = bcm_ipc_msg_recv(clientQp, IPC_RX_TIMEOUT, &msgRspP);
    if (ipcRc <= 0)
    {
        omciIpc_logInfo("Recv failed, ret=%d", ipcRc);
        return -1;
    }

    if (msgRspP->type != expectedRspType)
    {
        free(msgRspP);
        msgRspP = omciIpc_keepReading(clientQp, expectedRspType);
        if (msgRspP == NULL)
        {
            omciIpc_logError("Get rsp type %u failed", expectedRspType);
            return -1;
        }
    }

    *msgRspPP = msgRspP;
    return 0;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_clientInit
*  PURPOSE:   IPC client initialization.
*  PARAMETERS:
*      client - IPC client ID.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      An IPC client must call this function before sending or receiving
*      any IPC messages.
*****************************************************************************/
int omciIpc_clientInit(OMCI_IPC_Clients client)
{
    int ret = 0;
    bcmIpcMsgQueueParam_t clientQueueParam = {0};

    if ((client < 0) || (client >=
      (sizeof(clientIdToName)/sizeof(clientIdToName[0]))))
    {
        omciIpc_logError("Client ID %d out of bounds", client);
        return -1;
    }

    sender = client;

    switch (client)
    {
    case MCPD_CLIENT:
         (void)unlink(MCPD_ENDPOINT);
         clientQueueParam.name = MCPD_TX_Q_NAME;
         clientQueueParam.local_ep_address = MCPD_ENDPOINT;
         break;

    case HTTPD_CLIENT:
         (void)unlink(HTTPD_ENDPOINT);
         clientQueueParam.name = HTTPD_TX_Q_NAME;
         clientQueueParam.local_ep_address = HTTPD_ENDPOINT;
         break;

    case CONSOLED_CLIENT:
         (void)unlink(CONSOLED_ENDPOINT);
         clientQueueParam.name = CONSOLED_TX_Q_NAME;
         clientQueueParam.local_ep_address = CONSOLED_ENDPOINT;
         break;

    case BASGPON_CLIENT:
         (void)unlink(BASGPON_ENDPOINT);
         clientQueueParam.name = BASGPON_TX_Q_NAME;
         clientQueueParam.local_ep_address = BASGPON_ENDPOINT;
         break;

    default:
        omciIpc_logError("Unknown client code %d -- queue not created\n",
          client);
        return -1;
    }

    clientQueueParam.ep_type = BCM_IPC_MSG_QUEUE_EP_DOMAIN_SOCKET;
    clientQueueParam.remote_ep_address = OMCID_ENDPOINT;

    omciIpc_logInfo("Client %s queue initialization",
      clientIdToName[client]);

    ret = bcm_ipc_msg_queue_create(&clientQ, &clientQueueParam);
    if (ret)
    {
        omciIpc_logError("Client %s queue initialization failed, ret=%d",
          clientIdToName[client], ret);
        return ret;
    }

    omciIpc_logInfo("Client %s queue initialization DONE",
      clientIdToName[client]);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_clientShutdown
*  PURPOSE:   IPC client shutdown.
*  PARAMETERS:
*      None.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      An IPC client may call this function when the client process exits.
*****************************************************************************/
int omciIpc_clientShutdown(void)
{
    int ret = 0;

    ret = bcm_ipc_msg_queue_destroy(&clientQ);
    if (ret)
    {
        omciIpc_logError("IPC client queue destruction failed, ret=%d",
          ret);
        return ret;
    }

    omciIpc_logInfo("IPC client queue destroyed");

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getMeObj
*  PURPOSE:   Get OMCI object of the specified oid and instance.
*  PARAMETERS:
*      oid - OMCI object id.
*      meInst - OMCI ME instance.
*      opCode - GET or GET_NEXT.
*      objPP - pointer to the returned object instance. Caller should use
*              omciIpc_free(), not cmsObj_free(), to free the buffer.
*      retCodeP - pointer to the return code.
*      infoP -> pointer to obj and extension size.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      MIB operation APIs omciIpc_getMeObj() and omciIpc_getMeObjNext()
*      can be used by an external (non-OMCI) process to get the OMCI ME
*      instances. Note it is not expected that these APIs would be
*      constantly used during the normal operations.
*      The APIs do not operate on the place holder objects such as
*      MDMOID_EQUIPMENT_MANAGEMENT and MDMOID_LAYER2_DATA_SERVICES, or
*      table attribute objects such as
*      MDMOID_RX_FRAME_VLAN_TAG_OPER_TABLE.
*      Usage examples:
*      - To retrieve OMCI MEs that may have only one instance in the MIB
*        (ex. OLT_G), possible options are
*        * If ME id is known:
*          omciIpc_getMeObj(MDMOID_OLT_G, 0, objPP);
*        * If ME id is unknown:
*          omciIpc_getMeObjNext(MDMOID_OLT_G, INVALID_MEID, objPP);
*      - To retrieve OMCI MEs that may have more than one instances in the
*        MIB (ex. PPTP ETH UNI), possible options are
*       * If oid and ME id is known:
*         omciIpc_getMeObj(MDMOID_PPTP_ETHERNET_UNI, 257, objPP);
*         omciIpc_getMeObj(MDMOID_PPTP_ETHERNET_UNI, 258, objPP);
*         omciIpc_getMeObj(MDMOID_PPTP_ETHERNET_UNI, 259, objPP);
*       * If ME id is unknown (assume OMCI MIB has 4 PPTP ETH UNI ME instances
*         with ME id values 257, 258, 259, 260.
*         omciIpc_getMeObjNext(MDMOID_PPTP_ETHERNET_UNI, INVALID_MEID, objPP)
*           returns ME instance with ME id = 257.
*         omciIpc_getMeObjNext(MDMOID_PPTP_ETHERNET_UNI, 257, objPP)
*           returns ME instance with ME id = 258.
*         omciIpc_getMeObjNext(MDMOID_PPTP_ETHERNET_UNI, 258, objPP)
*           returns ME instance with ME id = 259.
*         omciIpc_getMeObjNext(MDMOID_PPTP_ETHERNET_UNI, 259, objPP)
*           returns ME instance with ME id = 260.
*         omciIpc_getMeObjNext(MDMOID_PPTP_ETHERNET_UNI, 260, objPP)
*           returns NOT_FOUND.
*****************************************************************************/
static int getMeObj(MdmObjectId oid, UINT32 meInst, UINT32 opCode,
  void **objPP, int *retCodeP, omciObjInfo_t *infoP)
{
    int ret = 0;
    bcmIpcMsg_t *msgReqP = NULL;
    bcmIpcMsg_t *msgRspP = NULL;
    omciMsgGetMeObj_t *reqDataP = NULL;
    omciMsgGetMeReply_t *rspDataP = NULL;
    UINT8 *objP = NULL;
    OmciParamExtInfo_t *paramInfoP = NULL;

    msgReqP = (bcmIpcMsg_t*)malloc(sizeof(bcmIpcMsg_t) +
      sizeof(omciMsgGetMeObj_t));
    if (msgReqP == NULL)
    {
        omciIpc_logError("malloc() failed");
        return -1;
    }

    /* Fill the request message. */
    reqDataP = (omciMsgGetMeObj_t*)((char*)msgReqP + sizeof(bcmIpcMsg_t));
    reqDataP->oid = oid;
    reqDataP->meId = meInst;
    reqDataP->opCode = opCode;

    ret = omciIpcTxRx(sender, msgReqP, OMCI_IPC_GET_ME_REQ,
      sizeof(omciMsgGetMeObj_t), (void*)reqDataP, 0, OMCI_IPC_GET_ME_RSP,
      &msgRspP);
    if ((ret != 0) || (msgRspP == NULL))
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP=%p, ret=%d",
          msgRspP, ret);
        return -1;
    }

    if (msgRspP->data == NULL)
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP->data is NULL");
        free(msgRspP);
        return -1;
    }

    rspDataP = (omciMsgGetMeReply_t*)(msgRspP->data);
    if (rspDataP->retCode != OMCI_IPC_RET_SUCCESS)
    {
        free(msgRspP);
        return -1;
    }

    if (((rspDataP->objSize + rspDataP->extSize) >
      OMCI_IPC_OBJ_BUF_MAXLEN) ||
      (rspDataP->paramNum > OMCI_IPC_OBJ_MAXPARAMS))
    {
        omciIpc_logError("Invalid parameter, "
          "objSize=%u, extSize=%u, paramNum=%u",
          rspDataP->objSize, rspDataP->extSize, rspDataP->paramNum);
        free(msgRspP);
        return -1;
    }

    objP = omciIpc_alloc(OMCI_IPC_OBJ_BUF_MAXLEN);
    if (objP == NULL)
    {
        omciIpc_logError("malloc() failed");
        free(msgRspP);
        return -1;
    }

    paramInfoP = &rspDataP->paramInfo[0];
    /* The buffer includes both obj and extension. */
    memcpy(objP, &rspDataP->obj, rspDataP->objSize + rspDataP->extSize);
    *objPP = (void*)objP;

    omciUtl_updateObjExtParam(paramInfoP, objP, objP + rspDataP->objSize,
      rspDataP->paramNum);

    if (retCodeP != NULL)
    {
        *retCodeP = rspDataP->flags;
    }

    if (infoP != NULL)
    {
        infoP->objSize = rspDataP->objSize;
        infoP->extSize = rspDataP->extSize;
    }

    free(msgRspP);

    return 0;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_getMeObj
*  PURPOSE:   Get OMCI object instance with the specified oid and instance.
*  PARAMETERS:
*      oid - OMCI object id.
*      meInst - OMCI ME instance.
*      objPP - pointer to the returned object instance.
*      retCodeP - pointer to the return code.
*      infoP -> pointer to obj and extension size.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omciIpc_getMeObj(MdmObjectId oid, UINT32 meInst, void **objPP, int *retCodeP,
  omciObjInfo_t *infoP)
{
    return getMeObj(oid, meInst, OBJ_OP_GET, objPP, retCodeP, infoP);
}

/*****************************************************************************
*  FUNCTION:  omciIpc_getMeObjNext
*  PURPOSE:   Get the next OMCI object instance with the specified ME oid
*             and instance.
*  PARAMETERS:
*      oid - OMCI object id.
*      meInst - OMCI ME instance.
*      nextObjPP - pointer to the returned object instance.
*      retCodeP - pointer to the return code.
*      infoP -> pointer to obj and extension size.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omciIpc_getMeObjNext(MdmObjectId oid, UINT32 meInst, void **nextObjPP,
  int *retCodeP, omciObjInfo_t *infoP)
{
    return getMeObj(oid, meInst, OBJ_OP_GETNEXT, nextObjPP, retCodeP, infoP);
}

/*****************************************************************************
*  FUNCTION:  omciIpc_getMeList
*  PURPOSE:   Get the list of OMCI ME instances, excluding place holders.
*             Created object instances are included.
*  PARAMETERS:
*      meListPP - pointer to the obtained list of object instances.
*      entryNumP - pointer to obtained number of entries.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omciIpc_getMeList(OmciObjKey **meListPP, SINT32 *entryNumP)
{
    int ret = 0;
    bcmIpcMsg_t *msgReqP = NULL;
    bcmIpcMsg_t *msgRspP = NULL;
    omciIpcArrayReplyHdr_t *rspDataP = NULL;
    OmciObjKey *clientMeListP = NULL;
    OmciObjKey *omciEntryP = NULL;
    omciMsgObject_t *rspEntryP = NULL;
    UINT32 entryI;

    if ((meListPP == NULL) || (entryNumP == NULL))
    {
        omciIpc_logError("Invalid argument, meListPP=%p, entryNumP=%p",
          meListPP, entryNumP);
        return -1;
    }

    msgReqP = (bcmIpcMsg_t*)malloc(sizeof(bcmIpcMsg_t));
    if (msgReqP == NULL)
    {
        omciIpc_logError("malloc() failed");
        return -1;
    }

    ret = omciIpcTxRx(sender, msgReqP, OMCI_IPC_GET_ME_LIST_REQ, 0,
      NULL, 0, OMCI_IPC_GET_ME_LIST_RSP, &msgRspP);
    if ((ret != 0) || (msgRspP == NULL))
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP=%p, ret=%d",
          msgRspP, ret);
        return -1;
    }

    if (msgRspP->data == NULL)
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP->data is NULL");
        free(msgRspP);
        return -1;
    }

    rspDataP = (omciIpcArrayReplyHdr_t*)msgRspP->data;
    if (rspDataP->entryNum == 0)
    {
        omciIpc_logError("OMCI_IPC_GET_OBJ_INFO_RSP failed, "
          "rx msg type=%d, entryNum=%d",
          msgRspP->type, rspDataP->entryNum);
        free(msgRspP);
        return -1;
    }

    if (rspDataP->retCode != OMCI_IPC_RET_SUCCESS)
    {
        omciIpc_logError("OMCI_IPC_GET_OBJ_INFO_RSP failed, "
          "ret=%d.", rspDataP->retCode);
        free(msgRspP);
        return -1;
    }

    omciIpc_logInfo("OMCI_IPC_GET_OBJ_INFO_RSP OK.");

    clientMeListP = omciIpc_alloc(rspDataP->entryNum * sizeof(OmciObjKey));
    if (clientMeListP == NULL)
    {
        omciIpc_logError("omciIpc_alloc() failed, num=%d",
          rspDataP->entryNum);
        free(msgRspP);
        return -1;
    }

    omciEntryP = clientMeListP;
    rspEntryP = (omciMsgObject_t*)&rspDataP->obj[0];
    for (entryI = 0; entryI < rspDataP->entryNum; entryI++)
    {
        omciEntryP->oid = rspEntryP->oid;
        omciEntryP->meId = rspEntryP->meId;
        omciEntryP++;
        rspEntryP++;
    }

    *meListPP = clientMeListP;
    *entryNumP = rspDataP->entryNum;

    omciIpc_logInfo("%p, %d\n", meListPP, *entryNumP);
    free(msgRspP);

    return 0;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_getParamInfo
*  PURPOSE:   Get the list of OMCI attributes (not the actual values).
*  PARAMETERS:
*      oid - OID.
*      paramInfoListPP - pointer to the obtained list of parameters.
*      entryNumP - pointer to obtained number of entries.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omciIpc_getParamInfo(MdmObjectId oid, OmciParamInfo_t
  **paramInfoListPP, SINT32 *entryNumP)
{
    int ret = 0;
    bcmIpcMsg_t *msgReqP = NULL;
    bcmIpcMsg_t *msgRspP = NULL;
    omciMsgGetParamInfo_t *reqDataP = NULL;
    omciIpcArrayReplyHdr_t *rspDataP = NULL;
    OmciParamInfo_t *clientParamInfoListP = NULL;
    OmciParamInfo_t *omciEntryP = NULL;
    OmciParamInfo_t *rspEntryP = NULL;
    UINT32 entryI;

    msgReqP = (bcmIpcMsg_t*)malloc(sizeof(bcmIpcMsg_t) +
      sizeof(omciMsgGetParamInfo_t));
    if (msgReqP == NULL)
    {
        omciIpc_logError("malloc() failed");
        return -1;
    }

    omciIpc_logInfo("OMCI_IPC_GET_PARAM_INFO_REQ oid=%d.", oid);
    /* Fill the request message. */
    reqDataP = (omciMsgGetParamInfo_t*)((char*)msgReqP + sizeof(bcmIpcMsg_t));
    reqDataP->oid = oid;

    ret = omciIpcTxRx(sender, msgReqP, OMCI_IPC_GET_PARAM_INFO_REQ,
      sizeof(omciMsgGetParamInfo_t), reqDataP, 0, OMCI_IPC_GET_PARAM_INFO_RSP,
      &msgRspP);
    if ((ret != 0) || (msgRspP == NULL))
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP=%p, ret=%d",
          msgRspP, ret);
        return -1;
    }

    if (msgRspP->data == NULL)
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP->data is NULL");
        free(msgRspP);
        return -1;
    }

    rspDataP = (omciIpcArrayReplyHdr_t*)msgRspP->data;

    if (rspDataP->entryNum == 0)
    {
        omciIpc_logError("OMCI_IPC_GET_PARAM_INFO_RSP failed, "
          "rx msg type=%d, entryNum=%d",
          msgRspP->type, rspDataP->entryNum);
        free(msgRspP);
        return -1;
    }

    if (rspDataP->retCode != OMCI_IPC_RET_SUCCESS)
    {
        omciIpc_logError("OMCI_IPC_GET_PARAM_INFO_RSP failed, "
          "ret=%d.", rspDataP->retCode);
        free(msgRspP);
        return -1;
    }

    omciIpc_logInfo("OMCI_IPC_GET_PARAM_INFO_RSP OK.");

    clientParamInfoListP = omciIpc_alloc(rspDataP->entryNum *
      sizeof(OmciParamInfo_t));
    if (clientParamInfoListP == NULL)
    {
        omciIpc_logError("omciIpc_alloc() failed, num=%d",
          rspDataP->entryNum);
        free(msgRspP);
        return -1;
    }

    omciEntryP = clientParamInfoListP;
    rspEntryP = (OmciParamInfo_t*)&rspDataP->obj[0];
    for (entryI = 0; entryI < rspDataP->entryNum; entryI++)
    {
        memcpy(omciEntryP, rspEntryP, sizeof(OmciParamInfo_t));
        omciEntryP++;
        rspEntryP++;
    }

    *paramInfoListPP = clientParamInfoListP;
    *entryNumP = rspDataP->entryNum;

    omciIpc_logInfo("%p, %d\n", clientParamInfoListP, *entryNumP);
    free(msgRspP);

    return 0;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_sendIgmpAdmissionControl
*  PURPOSE:   Send IGMP admission control request to OMCID.
*  PARAMETERS:
*      igmpReqP - pointer to the IGMP admission control request.
*      mcastVlan - pointer to the mcast_vlan.
*      retCodeP - pointer to the return code.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omciIpc_sendIgmpAdmissionControl(const OmciIgmpMsgBody *igmpReqP,
  int *mcastVlanP,
  int *retCodeP)
{
    int ret = 0;
    bcmIpcMsg_t *msgReqP = NULL;
    bcmIpcMsg_t *msgRspP = NULL;
    OmciIgmpMsgBody *reqDataP = NULL;
    omciMsgMcastAclReply_t *rspDataP = NULL;

    msgReqP = (bcmIpcMsg_t*)malloc(sizeof(bcmIpcMsg_t) +
      sizeof(OmciIgmpMsgBody));
    if (msgReqP == NULL)
    {
        omciIpc_logError("malloc() failed");
        return -1;
    }

    /* Fill the request message. */
    reqDataP = (OmciIgmpMsgBody*)((char*)msgReqP + sizeof(bcmIpcMsg_t));
    memcpy(reqDataP, igmpReqP, sizeof(OmciIgmpMsgBody));

    ret = omciIpcTxRx(sender, msgReqP, OMCI_IPC_IGMP_ACL_REQ,
      sizeof(OmciIgmpMsgBody), reqDataP, 0,
      OMCI_IPC_IGMP_ACL_RSP, &msgRspP);
    if ((ret != 0) || (msgRspP == NULL))
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP=%p, ret=%d",
          msgRspP, ret);
        return -1;
    }

    if (msgRspP->data == NULL)
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP->data is NULL");
        free(msgRspP);
        return -1;
    }

    rspDataP = (omciMsgMcastAclReply_t*)msgRspP->data;
    *retCodeP = rspDataP->retCode;
    *mcastVlanP = rspDataP->vlan;

    omciIpc_logInfo("OMCI_IPC_IGMP_ACL_RSP OK.");
    free(msgRspP);

    return 0;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_getOmciDebugFlags
*  PURPOSE:   Get OMCI debug flags (runtime).
*  PARAMETERS:
*      debugFlagsP - pointer to the debug flags (result).
*      retCodeP - pointer to the return code.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omciIpc_getOmciDebugFlags(UINT32 *debugFlagsP, int *retCodeP)
{
    int ret = 0;
    bcmIpcMsg_t *msgReqP = NULL;
    bcmIpcMsg_t *msgRspP = NULL;
    omciMsgDebugFlagsReply_t *rspDataP = NULL;

    msgReqP = (bcmIpcMsg_t*)malloc(sizeof(bcmIpcMsg_t));
    if (msgReqP == NULL)
    {
        omciIpc_logError("malloc() failed");
        return -1;
    }

    ret = omciIpcTxRx(sender, msgReqP, OMCI_IPC_GET_DEBUG_FLAGS_REQ, 0,
      NULL, 0, OMCI_IPC_GET_DEBUG_FLAGS_RSP, &msgRspP);
    if ((ret != 0) || (msgRspP == NULL))
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP=%p, ret=%d",
          msgRspP, ret);
        return -1;
    }

    if (msgRspP->data == NULL)
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP->data is NULL");
        free(msgRspP);
        return -1;
    }

    rspDataP = (omciMsgDebugFlagsReply_t*)msgRspP->data;
    *retCodeP = rspDataP->retCode;
    *debugFlagsP = rspDataP->debugFlags;

    omciIpc_logInfo("OMCI_IPC_GET_DEBUG_FLAGS_RSP OK.");
    free(msgRspP);

    return 0;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_setOmciDebugFlags
*  PURPOSE:   Set OMCI debug flags (runtime).
*  PARAMETERS:
*      debugFlags - debug flags to set.
*      debugFlagsOutP - pointer to the returned resulting debug flags.
*      retCodeP - pointer to the return code.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omciIpc_setOmciDebugFlags(UINT32 debugFlags, UINT32 *debugFlagsOutP,
  int *retCodeP)
{
    int ret = 0;
    bcmIpcMsg_t *msgReqP = NULL;
    bcmIpcMsg_t *msgRspP = NULL;
    UINT32 *reqDataP = NULL;
    omciMsgDebugFlagsReply_t *rspDataP = NULL;

    msgReqP = (bcmIpcMsg_t*)malloc(sizeof(bcmIpcMsg_t) + sizeof(UINT32));
    if (msgReqP == NULL)
    {
        omciIpc_logError("malloc() failed");
        return -1;
    }

    /* Fill the request message. */
    reqDataP = (UINT32*)((char*)msgReqP + sizeof(bcmIpcMsg_t));
    *reqDataP = debugFlags;

    ret = omciIpcTxRx(sender, msgReqP, OMCI_IPC_SET_DEBUG_FLAGS_REQ,
      sizeof(UINT32), reqDataP, 0, OMCI_IPC_SET_DEBUG_FLAGS_RSP, &msgRspP);
    if ((ret != 0) || (msgRspP == NULL))
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP=%p, ret=%d",
          msgRspP, ret);
        return -1;
    }

    if (msgRspP->data == NULL)
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP->data is NULL");
        free(msgRspP);
        return -1;
    }

    rspDataP = (omciMsgDebugFlagsReply_t*)msgRspP->data;
    *retCodeP = rspDataP->retCode;
    *debugFlagsOutP = rspDataP->debugFlags;

    omciIpc_logInfo("OMCI_IPC_SET_DEBUG_FLAGS_RSP OK.");
    free(msgRspP);

    return 0;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_sendDebugData
*  PURPOSE:   Send debug data (various debug commands) request to OMCID.
*  PARAMETERS:
*      debugDataP - pointer to the debug data.
*      retCodeP - pointer to the return code.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omciIpc_sendDebugData(OmciDebugData *debugDataP,
  int *retCodeP)
{
    int ret = 0;
    bcmIpcMsg_t *msgReqP = NULL;
    bcmIpcMsg_t *msgRspP = NULL;
    OmciDebugData *reqDataP = NULL;
    omciMsgErrorReply_t *rspDataP = NULL;

    msgReqP = (bcmIpcMsg_t*)malloc(sizeof(bcmIpcMsg_t) +
      sizeof(OmciDebugData));
    if (msgReqP == NULL)
    {
        omciIpc_logError("malloc() failed");
        return -1;
    }

    /* Fill the request message. */
    reqDataP = (OmciDebugData*)((char*)msgReqP + sizeof(bcmIpcMsg_t));
    memcpy(reqDataP, debugDataP, sizeof(OmciDebugData));

    ret = omciIpcTxRx(sender, msgReqP, OMCI_IPC_SET_DEBUG_DATA_REQ,
      sizeof(OmciDebugData), reqDataP, 0,
      OMCI_IPC_SET_DEBUG_DATA_RSP, &msgRspP);
    if ((ret != 0) || (msgRspP == NULL))
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP=%p, ret=%d",
          msgRspP, ret);
        return -1;
    }

    if (msgRspP->data == NULL)
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP->data is NULL");
        free(msgRspP);
        return -1;
    }

    rspDataP = (omciMsgErrorReply_t*)msgRspP->data;
    *retCodeP = rspDataP->retCode;

    omciIpc_logInfo("OMCI_IPC_SET_DEBUG_DATA_RSP OK.");
    free(msgRspP);

    return 0;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_getOmciInsights
*  PURPOSE:   Get the content of OMCI insights.
*  PARAMETERS:
*      bufPP - bufPP - pointer to the returned buffer.
*      lenP - pointer to the buffer size.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omciIpc_getOmciInsights(char **bufPP, UINT32 *lenP)
{
    int ret = 0;
    bcmIpcMsg_t *msgReqP = NULL;
    bcmIpcMsg_t *msgRspP = NULL;
    char *clientRspP = NULL;
    omciMsgInsightsReply_t *rspDataP = NULL;

    msgReqP = (bcmIpcMsg_t*)malloc(sizeof(bcmIpcMsg_t));
    if (msgReqP == NULL)
    {
        omciIpc_logError("malloc() failed");
        return -1;
    }

    ret = omciIpcTxRx(sender, msgReqP, OMCI_IPC_GET_INSIGHTS_REQ, 0,
      NULL, 0, OMCI_IPC_GET_INSIGHTS_RSP, &msgRspP);
    if ((ret != 0) || (msgRspP == NULL))
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP=%p, ret=%d",
          msgRspP, ret);
        return -1;
    }

    if (msgRspP->data == NULL)
    {
        omciIpc_logError("omciIpcTxRx() failed, msgRspP->data is NULL");
        free(msgRspP);
        return -1;
    }

    rspDataP = (omciMsgInsightsReply_t*)msgRspP->data;

    if (rspDataP->retCode != OMCI_IPC_RET_SUCCESS)
    {
        omciIpc_logError("OMCI_IPC_GET_INSIGHTS_RSP failed, "
          "ret=%d.", rspDataP->retCode);
        free(msgRspP);
        return -1;
    }

    omciIpc_logInfo("OMCI_IPC_GET_INSIGHTS_RSP OK.");

    if (rspDataP->len != 0)
    {
        clientRspP = omciIpc_alloc(rspDataP->len + 1);
        if (clientRspP == NULL)
        {
            omciIpc_logError("omciIpc_alloc() failed, len=%u",
              rspDataP->len);
            free(msgRspP);
            return -1;
        }
        memcpy(clientRspP, rspDataP->buf, rspDataP->len);
        clientRspP[rspDataP->len] = 0x0;
    }

    *bufPP = clientRspP;
    *lenP = rspDataP->len;

    omciIpc_logInfo("%p\n", *bufPP);
    free(msgRspP);

    return 0;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_getQ
*  PURPOSE:   Get the IPC client queue handler.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Pointer to the client queue.
*  NOTES:
*      None.
*****************************************************************************/
bcmIpcMsgQueue_t *omciIpc_getQ(void)
{
    return &clientQ;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_getQueueFd
*  PURPOSE:   Get the IPC client queue fd.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Client queue fd.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omciIpc_getQueueFd(void)
{
    return (UINT32)clientQ.ep;
}

/*****************************************************************************
*  FUNCTION:  omciIpc_keepReading
*  PURPOSE:   Keep reading the queue in case of REQ/RSP mismatch.
*  PARAMETERS:
*      clientQp - pointer to the client queue.
*      expectedMsgType - expected message type.
*  RETURNS:
*      A valid response message or NULL.
*  NOTES:
*      None.
*****************************************************************************/
static bcmIpcMsg_t* omciIpc_keepReading(bcmIpcMsgQueue_t *clientQp,
  bcmIpcMsgId_t expectedMsgType)
{
    bcmIpcMsg_t *msgRspP = NULL;

    while (bcm_ipc_msg_recv(clientQp, 0, &msgRspP) > 0)
    {
        if (msgRspP->type != expectedMsgType)
        {
            omciIpc_logError("Get expected msg type %d failed, rx msg type=%d.",
              expectedMsgType, msgRspP->type);
            free(msgRspP);
        }
        else
        {
            return msgRspP;
        }
    };

    return NULL;
}
