/****************************************************************************
*
* <:copyright-BRCM:2011:proprietary:sip
* 
*    Copyright (c) 2011 Broadcom 
*    All Rights Reserved
* 
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
* 
*  Except as expressly set forth in the Authorized License,
* 
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
* 
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
* 
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
* :>
*
****************************************************************************
*    Filename: voiceMsgProcess.h
*    Creation Date: 2000 14 June 2000 (v0.00)
*    VSS Info:
*        $Revision: 8 $
*        $Date: 5/10/01 11:28a $
*
****************************************************************************
*    Description:
*
*      This file contains the API for the voice CMS message processing Interface.
*
****************************************************************************/

#ifndef _VOICE_MSGPROC_H_
#define _VOICE_MSGPROC_H_

/* ---- Includes  -------------------------------------------- */
#include <cms_msg.h>
#include <voiceMainFsm.h>

/* ---- Functions  -------------------------------------------- */

/*****************************************************************************
**  FUNCTION:       voiceMsgSendToVoice
**
**  PURPOSE:        Sends a message to voice application.
**
**  INPUT PARMS:    type     - message type
**                  wordData - word data
**
**  OUTPUT PARMS:
**
**  RETURNS:        None
**
*****************************************************************************/
void voiceMsgSendToVoice(CmsMsgType type, UINT32 wordData);

/******************************************************************************
* FUNCTION:   voiceMsgSendIntMsg
*
* PURPOSE:    Send an internal voice CMS message
*
* PARAMETERS: intEvt - internal voice event
*
* RETURNS:    None
*
* NOTE:
*****************************************************************************/
void voiceMsgSendIntMsg(CmsMsgVoiceInternalEvent intEvt);

#if BRCM_BDK_BUILD
/*****************************************************************************
**  FUNCTION:       voiceMsgSendToCbThread
**
**  PURPOSE:        Sends a message to callback application.
**
**  INPUT PARMS:    type     - message type
**                  wordData - word data
**
**  OUTPUT PARMS:
**
**  RETURNS:        None
**
*****************************************************************************/
void voiceMsgSendToCbThread(CmsMsgType type, UINT32 wordData);
#endif /* BRCM_BDK_BUILD */

/******************************************************************************
* FUNCTION:   voiceMsgProcessCmsMsg
*
* PURPOSE:    processes a CMS message
*
* PARAMETERS: msgHdr - Pointer to message header
*
* RETURNS:    CMSRET_SUCCESS if message processing should continue,
*             CMSRET_INTERNAL_ERROR otherwise.
*
* NOTE:
*****************************************************************************/
CmsRet voiceMsgProcessCmsMsg(CmsMsgHeader *msgHdr);

/******************************************************************************
* FUNCTION:   voiceMsgSetTimer
*
* PURPOSE:    Set timeout timer
*
* PARAMETERS: seconds - Number of seconds
*             event   - Event to be triggered
*
* RETURNS:    ID of timer, -1 if a failure occurred.
*
* NOTE:
*****************************************************************************/
int voiceMsgSetTimer(int seconds, VOICEMAINFSMEVENT eEvent);

/******************************************************************************
* FUNCTION:   voiceMsgDelTimer
*
* PURPOSE:    Delete timeout timer
*
* PARAMETERS: id - ID of timer
*
* RETURNS:    None
*
* NOTE:
*****************************************************************************/
void voiceMsgDelTimer(int id);

/******************************************************************************
* FUNCTION:   voiceMsgClearAllTimers
*
* PURPOSE:    Delete all timeout timers
*
* PARAMETERS: None
*
* RETURNS:    None
*
* NOTE:
*****************************************************************************/
void voiceMsgClearAllTimers();

/******************************************************************************
* FUNCTION:   voiceMsgProcessTimeout
*
* PURPOSE:    Process timeout
*
* PARAMETERS: None
*
* RETURNS:    None
*
* NOTE:
*****************************************************************************/
void voiceMsgProcessTimeout();

/**********************************************************************************
** FUNCTION:   voiceMsgDiagMsgReply
**
** PURPOSE:    Helper function to handle diag messages.
**
** PARAMETERS: msgHdr - Pointer to message
**             result - Response result
**
** RETURNS:    None.
**
** NOTE:
***********************************************************************************/
void voiceMsgDiagMsgReply(CmsMsgHeader *msgHdr, CmsRet result);

/**********************************************************************************
** FUNCTION:   voiceMsgDiagMsgHandler
**
** PURPOSE:    Helper function to handle diag messages.
**
** PARAMETERS: msgHdr - Pointer to message
**
** RETURNS:    None.
**
** NOTE:
***********************************************************************************/
void voiceMsgDiagMsgHandler(CmsMsgHeader *msgHdr);

/**********************************************************************************
** FUNCTION:   voiceMsgClearVoiceChangedFlag
**
** PURPOSE:    Helper function to clear the voice changed flag.
**
** PARAMETERS: None.
**
** RETURNS:    None.
**
** NOTE:
***********************************************************************************/
void voiceMsgClearVoiceChangedFlag();

#endif /* _VOICE_MSGPROC_H_ */
