/***************************************************************************
*    <:copyright-BRCM:2000:proprietary:voice
*    
*       Copyright (c) 2000 Broadcom 
*       All Rights Reserved
*    
*     This program is the proprietary software of Broadcom and/or its
*     licensors, and may only be used, duplicated, modified or distributed pursuant
*     to the terms and conditions of a separate, written license agreement executed
*     between you and Broadcom (an "Authorized License").  Except as set forth in
*     an Authorized License, Broadcom grants no license (express or implied), right
*     to use, or waiver of any kind with respect to the Software, and Broadcom
*     expressly reserves all rights in and to the Software and all intellectual
*     property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*     NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*     BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*    
*     Except as expressly set forth in the Authorized License,
*    
*     1. This program, including its structure, sequence and organization,
*        constitutes the valuable trade secrets of Broadcom, and you shall use
*        all reasonable efforts to protect the confidentiality thereof, and to
*        use this information only in connection with your use of Broadcom
*        integrated circuit products.
*    
*     2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*        AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*        WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*        RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*        ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*        FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*        COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*        TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*        PERFORMANCE OF THE SOFTWARE.
*    
*     3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*        ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*        INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*        WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*        IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*        OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*        SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*        SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*        LIMITED REMEDY.
*    :>
****************************************************************************
*
*    Filename: hdspCmd.h
*
****************************************************************************
*    Description:
*
*      This file contains functions prototypes for the DSP interface
*
****************************************************************************/

#ifndef HDSP_CMD_H
#define HDSP_CMD_H

#include <env.h>
#include <hapi.h>
#include <payload.h>

typedef enum HDSPSTATUS
{
   HDSPSTATUS_SUCCESS,
   HDSPSTATUS_FAILED,
   HDSPSTATUS_PENDING_RESET,

} HDSPSTATUS;

#define HDSP_SYNCCMD_ERR_IGN      0xCAFE0000    /* Ignore any error handling if command fails */
#define HDSP_SYNCCMD_ERR_IGN_MASK 0xFFFF0000

/*
*****************************************************************************
** EXTERNAL FUNCTION PROTOTYPES
*****************************************************************************
*/


SINT16 hdspSendCmd( UINT16 hdl, UINT32 cmd, UINT16 id, UINT16 op1, UINT16 op2 );
SINT16 hdspSendCmdAsync( UINT16 hdl, UINT16 cmd, UINT16 id, UINT16 op1, UINT16 op2 );
SINT16 hdspSendCmdData( UINT16 hdl, UINT32 cmd, UINT16 id, UINT16 op1, void* op2 );
SINT16 hdspSendCmdDataAsync( UINT16 hdl, UINT16 cmd, UINT16 id, UINT16 op1, void* op2 );
SINT16 hdspSendDataPacket( UINT16 vhdHdl, void *packet );
SINT16 hdspSendVoicePacket( UINT16 vhdHdl, void *packet );
void hdspSetVbdPayloadType( HAPI_PKT_HDR *netPacket, BOOL bVbdEnabled );
SINT16 hdspSendT38Packet( UINT16 vhdHdl, UINT16 length, void *packetp );

#if HDSP_ERR_RECOVERY_MECHANISM
void hdspErrorInit( HAPICALLBKP    eventCallbackp );
void hdspErrorDeinit( void );
#endif

HDSPSTATUS hdspGetOperationalStatus( UINT16 vhdHdl );

#endif /* HDSP_CMD_H */
