/***********************************************************************
 *
 *  Copyright (c) 2024 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:voice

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
*      EPTAPP Inter Process Communication client API implementation.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "ept_ipc.h"

/* ---- Private Constants and Types --------------------------------------- */

#define MSECS_IN_SEC 1000

/* ---- Macro API definitions --------------------------------------------- */

#define _LOG_NAME "eptapp_ipcc"

#define EPT_IPC_CLIENT_ERROR

#ifdef EPT_IPC_CLIENT_ERROR
#define VOICE_LOGERROR(fmt, arg...)     \
  printf("[ERROR " "%s" "] %-10s, %d: " fmt "\n",  \
  _LOG_NAME, __FUNCTION__, __LINE__, ##arg);
#else
#define VOICE_LOGERROR(fmt, arg...)
#endif

#ifdef EPT_IPC_CLIENT_DEBUG
#define VOICE_LOG(fmt, arg...)      \
    printf("[INFO " "%s" "] %-10s, %d: " fmt "\n", \
    _LOG_NAME, __FUNCTION__, __LINE__, ##arg);
#else
#define VOICE_LOG(fmt, arg...)
#endif


/* ---- Private Function Prototypes --------------------------------------- */

/* ---- Private Variables ------------------------------------------------- */

static bcmIpcMsgQueue_t clientQ;

/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  eptIpc_clientInit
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
int eptIpc_clientInit(void)
{
    int ret = 0;
    bcmIpcMsgQueueParam_t clientQueueParam;

    memset(&clientQueueParam, 0x0, sizeof(bcmIpcMsgQueueParam_t));

    (void)unlink(EPTCLI_ENDPOINT);

    clientQueueParam.name = EPTCLI_TX_Q_NAME;
    clientQueueParam.local_ep_address = EPTCLI_ENDPOINT;
    clientQueueParam.ep_type = BCM_IPC_MSG_QUEUE_EP_DOMAIN_SOCKET;
    clientQueueParam.remote_ep_address = EPTAPP_ENDPOINT;

    VOICE_LOG("Client queue initialization");

    ret = bcm_ipc_msg_queue_create(&clientQ, &clientQueueParam);
    if (ret)
    {
        VOICE_LOGERROR("Client queue initialization failed, ret=%d", ret);
        return ret;
    }

    VOICE_LOG("Client queue initialization DONE");

    return ret;
}

/*****************************************************************************
*  FUNCTION:  eptIpc_clientShutdown
*  PURPOSE:   IPC client shutdown.
*  PARAMETERS:
*      None.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      An IPC client may call this function when the client process exits.
*****************************************************************************/
int eptIpc_clientShutdown(void)
{
    int ret = 0;

    ret = bcm_ipc_msg_queue_destroy(&clientQ);
    if (ret)
    {
        VOICE_LOGERROR("IPC client queue destruction failed, ret=%d", ret);
        return ret;
    }

    VOICE_LOG("IPC client queue destroyed");

    return ret;
}

/*****************************************************************************
*  FUNCTION:  eptIpc_sendCmdData
*  PURPOSE:   Send cmd data (various eptapp commands) request to EPTAPP.
*  PARAMETERS:
*      cmdDataP - pointer to the cmd data.
*  RETURNS:
*      0 - success.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int eptIpc_sendCmdData(VoiceDiagMsgBody *cmdDataP)
{
    int ret = 0;
    bcmIpcMsg_t *msgReqP = NULL;

    msgReqP = (bcmIpcMsg_t*)malloc(sizeof(bcmIpcMsg_t));
    if ( msgReqP == NULL )
    {
        VOICE_LOGERROR("internal error");
        return -1;
    }

    msgReqP->type = cmdDataP->type;
    msgReqP->size = sizeof(VoiceDiagMsgBody);
    msgReqP->send_flags = 0;
    msgReqP->data = (void*)cmdDataP;
    msgReqP->sender = 0;

    /* msg will be freed within function */
    if ((ret = bcm_ipc_msg_send_std(&clientQ, msgReqP)) != 0)
    {
        VOICE_LOGERROR("Send %u failed, ret=%d", cmdDataP->type, ret);
        return -1;
    }

    return 0;
}
