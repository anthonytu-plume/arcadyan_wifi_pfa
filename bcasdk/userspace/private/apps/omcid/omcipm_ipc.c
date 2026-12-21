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
*      Inter Process Communication utilities between OMCID and PM.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omci_ipc.h"
#include "omci_pm_api.h"
#include "omcid_priv.h"
#include "omcid_pm_timer.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

/*
 * Actions before sending the exit response back to omcid:
 * - Release all PM and alarm link lists.
 * - Clean up timer.
 */
#define omcipm_exitPreAction() \
{ \
    pmapi_release(FALSE); \
    cmsTmr_cleanup(&pmTmrHandle); \
}

/*
 * Actions after sending the exit response back to omcid.
 * sleep is used to make sure the response is delivered.
 */
#define omcipm_exitPostAction() \
{ \
    sleep(3); \
    pthread_exit(0); \
}

#define omcipm_exitSendRsp() \
{ \
    int ret = 0; \
    bcmIpcMsg_t *msgP = NULL; \
 \
    msgP = (bcmIpcMsg_t*)malloc(sizeof(bcmIpcMsg_t)); \
    if (msgP == NULL) \
    { \
        omciLog_error("malloc(%zu) failed", sizeof(bcmIpcMsg_t)); \
    } \
    else \
    { \
        msgP->type = OMCI_IPC_EXIT_RSP; \
        msgP->size = 0; \
        msgP->send_flags = 0; \
        msgP->data = NULL; \
 \
        if ((ret = bcm_ipc_msg_send_std(&omcipmIntQ, msgP)) != 0) \
        { \
            omciLog_error("bcm_ipc_msg_send_std() failed, ret=%d", ret); \
        } \
    } \
}


/* ---- Private Function Prototypes --------------------------------------- */

static UBOOL8 omcipm_isUp(void);


/* ---- Private Variables ------------------------------------------------- */

/* Internal queues. */
static bcmIpcMsgQueue_t omcidIntQ;
static bcmIpcMsgQueue_t omcipmIntQ;

/* mutex, cond for synchronization between omcid main and omcipm thread. */
static pthread_mutex_t comm_mutex = PTHREAD_MUTEX_INITIALIZER;
static UBOOL8 omciPmUp = FALSE;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omcid_im_init
*  PURPOSE:   Initialize OMCID-side queue for OMCID/PM internal messaging.
*  PARAMETERS:
*      None.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omcid_im_init(void)
{
    int ret = 0;
    bcmIpcMsgQueueParam_t omciQueueParam = {0};

    (void)unlink(OMCIDINT_ENDPOINT);
    (void)unlink(OMCIPMINT_ENDPOINT);

    omciQueueParam.name = OMCIDINT_RX_Q_NAME;
    omciQueueParam.ep_type = BCM_IPC_MSG_QUEUE_EP_DOMAIN_SOCKET;
    omciQueueParam.local_ep_address = OMCIDINT_ENDPOINT;
    omciQueueParam.remote_ep_address = OMCIPMINT_ENDPOINT;

    ret = bcm_ipc_msg_queue_create(&omcidIntQ, &omciQueueParam);
    if (ret)
    {
        omciLog_error("OMCID queue initialization failed, ret=%d", ret);
        return ret;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcipm_im_init
*  PURPOSE:   Initialize PM-side queue for OMCID/PM internal messaging.
*  PARAMETERS:
*      None.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omcipm_im_init(void)
{
    int ret = 0;
    bcmIpcMsgQueueParam_t omciQueueParam = {0};

    omciQueueParam.name = OMCIPMINT_RX_Q_NAME;
    omciQueueParam.ep_type = BCM_IPC_MSG_QUEUE_EP_DOMAIN_SOCKET;
    omciQueueParam.local_ep_address = OMCIPMINT_ENDPOINT;
    omciQueueParam.remote_ep_address = OMCIDINT_ENDPOINT;

    ret = bcm_ipc_msg_queue_create(&omcipmIntQ, &omciQueueParam);
    if (ret)
    {
        omciLog_error("OMCID queue initialization failed, ret=%d", ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcipm_send_simple_ipc
*  PURPOSE:   OMCI PM sends simple IPC message.
*  PARAMETERS:
*      msgId - IPC message id.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      This function may be used as a callback function from PM lib.
*****************************************************************************/
int omcipm_send_simple_ipc(UINT32 msgId)
{
    int ret = 0;
    bcmIpcMsg_t *msgP = (bcmIpcMsg_t*)calloc(1, sizeof(bcmIpcMsg_t));

    if (msgP == NULL)
    {
        omciLog_error("calloc(%zu) failed for msgId=%u", sizeof(bcmIpcMsg_t), msgId);
        return -1;
    }

    msgP->type = msgId;
    msgP->size = 0;
    msgP->send_flags = 0;
    msgP->data = NULL;

    if ((ret = bcm_ipc_msg_send_std(&omcipmIntQ, msgP)) != 0)
    {
        omciLog_error("bcm_ipc_msg_send_std() failed, ret=%d", ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcid_im_msg_handler
*  PURPOSE:   OMCID internal messaging handler.
*  PARAMETERS:
*      None.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      None.
*****************************************************************************/

int omcid_im_msg_handler(void)
{
    bcmIpcMsg_t *pMsg = NULL;
    int rv;

    rv = bcm_ipc_msg_recv(&omcidIntQ, 0, &pMsg);
    if (rv > 0)
    {
        switch (pMsg->type)
        {
        case OMCI_IPC_GPON_LINK_STATUS_CHANGE:
            omcidHelper_gponLinkStatusChangeHandler();
            rv = 0;
            break;

        case OMCI_IPC_REBOOT_PLOAM:
            omcidHelper_ploamRebootHandler();
            rv = 0;
            break;

        default:
            omciLog_error("Invalid message type %d", pMsg->type);
            rv = -1;
            break;
        }

        free(pMsg);
    }
    return rv;
}

/*****************************************************************************
*  FUNCTION:  omcipm_im_msg_handler
*  PURPOSE:   OMCIPM internal messaging handler.
*  PARAMETERS:
*      None.
*  RETURNS:
*      < 0 for failed operation, 0 - successful operation.
*  NOTES:
*      None.
*****************************************************************************/
int omcipm_im_msg_handler(void)
{
    bcmIpcMsg_t *pMsg = NULL;
    int rv;

    rv = bcm_ipc_msg_recv(&omcipmIntQ, 0, &pMsg);
    if (rv > 0)
    {
        switch (pMsg->type)
        {
        case OMCI_IPC_PM_SYNC_TIME:
        {
            OmciPmSyncTimePayload_t *payloadP =
              (OmciPmSyncTimePayload_t *)pMsg->data;
            if ((payloadP != NULL) &&
              (pMsg->size >= sizeof(OmciPmSyncTimePayload_t)) &&
              (payloadP->timePresent))
            {
                omcipm_alignTimers(payloadP->offsetSeconds);
            }
            else
            {
                omcipm_syncTimers();
            }
            rv = 0;
            break;
        }

        case OMCI_IPC_EXIT_REQ:
            omcipm_exitPreAction();
            omcipm_exitSendRsp();
            omcipm_exitPostAction();
            rv = 0;
            break;

        default:
            omciLog_error("Invalid message type %d", pMsg->type);
            rv = -1;
            break;
        }
        free(pMsg);
    }
    return rv;
}

/*****************************************************************************
*  FUNCTION:  omcid_get_im_queue_fd
*  PURPOSE:   Get OMCID-side internal messaging queue ID.
*  PARAMETERS:
*      None.
*  RETURNS:
*      OMCID queue ID.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omcid_get_im_queue_fd(void)
{
    return (UINT32)omcidIntQ.ep;
}

/*****************************************************************************
*  FUNCTION:  omcipm_get_im_queue_fd
*  PURPOSE:   Get OMCIPM-side internal messaging queue ID.
*  PARAMETERS:
*      None.
*  RETURNS:
*      OMCIPM queue ID.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omcipm_get_im_queue_fd(void)
{
    return (UINT32)omcipmIntQ.ep;
}

/*****************************************************************************
*  FUNCTION:  omcipm_send_sync_time
*  PURPOSE:   OMCID sends SYNC TIME command to OMCI PM.
*  PARAMETERS:
*      timePresent - FALSE: full PM reset (time absent); TRUE: align-only.
*      offsetSeconds - seconds past last 15-min boundary (0-899); used when
*        timePresent is TRUE.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      Header and payload are co-allocated in a single buffer. A single
*      free(pMsg) on the receiver side releases both the header and
*      the embedded payload.
*****************************************************************************/
int omcipm_send_sync_time(UBOOL8 timePresent, UINT16 offsetSeconds)
{
    int ret = 0;
    char *bufP = NULL;
    bcmIpcMsg_t *msgP = NULL;
    OmciPmSyncTimePayload_t *payloadP = NULL;

    bufP = (char*)calloc(1, sizeof(bcmIpcMsg_t) +
      sizeof(OmciPmSyncTimePayload_t));
    if (bufP == NULL)
    {
        omciLog_error("calloc failed for OMCI_IPC_PM_SYNC_TIME");
        return -1;
    }

    msgP = (bcmIpcMsg_t*)bufP;
    payloadP = (OmciPmSyncTimePayload_t*)(bufP + sizeof(bcmIpcMsg_t));

    payloadP->timePresent = timePresent;
    payloadP->offsetSeconds = offsetSeconds;

    msgP->type = OMCI_IPC_PM_SYNC_TIME;
    msgP->size = sizeof(OmciPmSyncTimePayload_t);
    msgP->send_flags = 0;
    msgP->data = payloadP;

    if ((ret = bcm_ipc_msg_send_std(&omcidIntQ, msgP)) != 0)
    {
        omciLog_error("could not send out OMCI_IPC_PM_SYNC_TIME, ret=%d", ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcipm_send_exitReq
*  PURPOSE:   OMCID sends EXIT request to OMCI PM.
*  PARAMETERS:
*      None.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      OMCID and OMCI PM may share external resources (such as MDM in the
*      shared memory). Therefore, OMCI PM needs to exit first before the
*      main OMCID process cleans up everything.
*****************************************************************************/
int omcipm_send_exitReq(void)
{
    int ret = 0;
    bcmIpcMsg_t *msgReqP = NULL;
    bcmIpcMsg_t *msgRspP = NULL;

    msgReqP = (bcmIpcMsg_t*)malloc(sizeof(bcmIpcMsg_t));
    if (msgReqP == NULL)
    {
        omciLog_error("malloc(%zu) failed", sizeof(bcmIpcMsg_t));
        return -1;
    }
    else
    {
        msgReqP->type = OMCI_IPC_EXIT_REQ;
        msgReqP->size = 0;
        msgReqP->send_flags = 0;
        msgReqP->data = NULL;

        if ((ret = bcm_ipc_msg_send_std(&omcidIntQ, msgReqP)) != 0)
        {
            omciLog_error("could not send out OMCI_IPC_EXIT_REQ, ret=%d", ret);
        }
    }

    ret = bcm_ipc_msg_recv(&omcidIntQ, 3000, &msgRspP);
    if (ret <= 0)
    {
        omciLog_error("Recv failed, ret=%d", ret);
        return -1;
    }

    if (msgRspP->type != OMCI_IPC_EXIT_RSP)
    {
        omciLog_error("Get rsp type %u failed", msgRspP->type);
        ret = -1;
    }
    else
    {
        cmsLog_debug("Got rsp type OMCI_IPC_EXIT_RSP");
        ret = 0;
    }

    free(msgRspP);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcipm_isUp
*  PURPOSE:   Check omciPmUp indication.
*  PARAMETERS:
*      None.
*  RETURNS:
*      TRUE if omcipm is UP, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 omcipm_isUp(void)
{
    UBOOL8 isUp = FALSE;

    pthread_mutex_lock(&comm_mutex);
    isUp = omciPmUp;
    pthread_mutex_unlock(&comm_mutex);

    return isUp;
}

/*****************************************************************************
*  FUNCTION:  omcipm_wait_up
*  PURPOSE:   Wait OMCIPM UP indication (completes initialization).
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcipm_wait_up(void)
{
    while (omcipm_isUp() != TRUE)
    {
        sleep(1);
        cmsLog_debug("Wait omcipm");
    }
}

/*****************************************************************************
*  FUNCTION:  omcipm_up
*  PURPOSE:   Send OMCIPM UP indication.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcipm_up(void)
{
    pthread_mutex_lock(&comm_mutex);
    omciPmUp = TRUE;
    pthread_mutex_unlock(&comm_mutex);
}
