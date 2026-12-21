/****************************************************************************
*
* <:copyright-BRCM:2009:proprietary:voice
* 
*    Copyright (c) 2009 Broadcom 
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
*****************************************************************************
*
*    Filename: hdspCmd.c
*
****************************************************************************
*    Description:
*
*      This file contains functions for the DSP interface
*
****************************************************************************/

#include <env.h>
#include <vrgLog.h>
#include <hapi.h>
#include <hapi_net.h>
#include <hapi_pkt.h>
#include <hapi_t38.h>
#include <hdspCfg.h>
#include "hdspCmd.h"
#include "hdspHal.h"

#include <istw.h>


#define HDSP_CMD_DEBUG              0


/*
*****************************************************************************
** FUNCTION:   hdspSendCmd
**
** PURPOSE:    Send a HAPI command (IOCTL) to a hausware object
**
** PARAMETERS: hdl - the vhd handle
**             cmd - command type
**             id  -
**             op1 - 1st single word parameter
**             op2 - 2nd single word parameter
**
** RETURNS:    status - HAPISUCCESS == 0
**
** NOTE:       This function is synchronous, it blocks waiting for a response
**             from the DSP before returning.
**
*****************************************************************************
*/
SINT16 hdspSendCmd( UINT16 hdl, UINT32 cmd, UINT16 id, UINT16 op1, UINT16 op2 )
{
   HSZCMD      command;
   SINT16      status;

   command.hsxdevhdl = hdl;
   command.hsxcmd = (cmd & ~HDSP_SYNCCMD_ERR_IGN_MASK);
   command.hsxreqid = id;
   command.hsxop1 = op1;
   command.hsxop2.val = op2;

#if HDSP_CMD_DEBUG
   VRG_LOG_DBG((VRG_LOG_MOD_HDSP,  "ENDPT: hdspSendCmd DSP %d, VHD 0x%x, cmd 0x%x, op1 0x%x, op2 0x%x",
             hdspHalGetDspIndex(hdl), hdl, (cmd & ~HDSP_SYNCCMD_ERR_IGN_MASK), op1, op2));
#endif

   istwEvent(hdl, ISTW_GENERIC_EVT, 0);
   status = hapiIOctl( &command, hdspHalGetDspIndex(hdl) );

   return ( status );
}


/*
*****************************************************************************
** FUNCTION:   hdspSendCmdAsync
**
** PURPOSE:    Send a HAPI command (IOCTL) to a hausware object
**
** PARAMETERS: hdl - the vhd handle
**             cmd - command type
**             id  -
**             op1 - 1st single word parameter
**             op2 - 2nd single word parameter
**
** RETURNS:    status - HAPISUCCESS == 0
**
** NOTE:       This function is asynchronous, it does not block waiting for a
**             response from the DSP. It returns immediately after sending
**             the command.
**
*****************************************************************************
*/
SINT16 hdspSendCmdAsync( UINT16 hdl, UINT16 cmd, UINT16 id, UINT16 op1, UINT16 op2 )
{
   HSZCMD      command;
   SINT16      status;

   command.hsxdevhdl = hdl;
   command.hsxcmd = cmd;
   command.hsxreqid = id;
   command.hsxop1 = op1;
   command.hsxop2.val = op2;

#if HDSP_CMD_DEBUG
   VRG_LOG_DBG((VRG_LOG_MOD_HDSP,  "ENDPT: hdspSendCmdAsync DSP %d, VHD 0x%x, cmd 0x%x, op1 0x%x, op2 0x%x",
             hdspHalGetDspIndex(hdl), hdl, cmd, op1, op2));
#endif

   istwEvent(hdl, ISTW_GENERIC_EVT, 0);
   status = hapiAsyncIOctl( &command, hdspHalGetDspIndex(hdl) );

   return status;
}


/*
*****************************************************************************
** FUNCTION:   hdspSendCmdData
**
** PURPOSE:    Send a HAPI command (IOCTL) with associated data to a hausware object
**
** PARAMETERS: hdl - the vhd handle
**             cmd - command type
**             id  -
**             op1 - size in words (UINT16) of the data buffer to send/receive
**             op2 - pointer to the data buffer (must be UINT16 aligned)
**
** RETURNS:    status - HAPISUCCESS == 0
**
** NOTE:       This function is synchronous, it blocks waiting for a response
**             from the DSP before returning.
**
*****************************************************************************
*/
SINT16 hdspSendCmdData( UINT16 hdl, UINT32 cmd, UINT16 id, UINT16 op1, void* op2 )
{
   HSZCMD      command;
   SINT16      status;

   command.hsxdevhdl = hdl;
   command.hsxcmd = (cmd & ~HDSP_SYNCCMD_ERR_IGN_MASK) ;
   command.hsxreqid = id;
   command.hsxop1 = op1;
   command.hsxop2.ref = op2;

#if HDSP_CMD_DEBUG
   VRG_LOG_DBG((VRG_LOG_MOD_HDSP,  "ENDPT: hdspSendCmdData DSP %d, VHD 0x%x, cmd 0x%x, op1 0x%x, op2 0x%x",
             hdspHalGetDspIndex(hdl), hdl, (cmd & ~HDSP_SYNCCMD_ERR_IGN_MASK), op1, op2));
#endif

   istwEvent(hdl, ISTW_GENERIC_EVT, 0);
   status = hapiIOctl( &command, hdspHalGetDspIndex(hdl) );

   return ( status );
}


/*
*****************************************************************************
** FUNCTION:   hdspSendCmdDataAsync
**
** PURPOSE:    Send a HAPI command (IOCTL) with associated data to a hausware object
**
** PARAMETERS: hdl - the vhd handle
**             cmd - command type
**             id  -
**             op1 - size in words (UINT16) of the data buffer to send/receive
**             op2 - pointer to the data buffer (must be UINT16 aligned)
**
** RETURNS:    status - HAPISUCCESS == 0
**
** NOTE:       This function is asynchronous, it does not block waiting for a
**             response from the DSP. It returns immediately after sending
**             the command. Currently only supported for HAPINET_EGRESSPACKET.
**
*****************************************************************************
*/
SINT16 hdspSendCmdDataAsync( UINT16 hdl, UINT16 cmd, UINT16 id, UINT16 op1, void* op2 )
{
   HSZCMD            command;
   SINT16            status;

   command.hsxdevhdl = hdl;
   command.hsxcmd = cmd;
   command.hsxreqid = id;
   command.hsxop1 = op1;
   command.hsxop2.ref = op2;

#if HDSP_CMD_DEBUG
   VRG_LOG_DBG((VRG_LOG_MOD_HDSP,  "ENDPT: hdspSendCmdDataAsync DSP %d, VHD 0x%x, cmd 0x%x, op1 0x%x, op2 0x%x",
             hdspHalGetDspIndex(hdl), hdl, cmd, op1, op2));
#endif

   istwEvent(hdl, ISTW_GENERIC_EVT, 0);
   status = hapiAsyncIOctl( &command, hdspHalGetDspIndex(hdl) );

   return status;
}


/*
*****************************************************************************
** FUNCTION:   hdspSendDataPacket
**
** PURPOSE:    Send a packet to a VHD. This function does not block waiting
**             for a response from the DSP. It returns immediately after
**             sending the command. The packet release mechanism is
**             synchronous; therefore, the packet is free for re-use
**             upon return from this function.
**
** PARAMETERS: vhdHdl - the vhd handle
**             packet - a pointer to the voice packet
**
** RETURNS:    status - HAPISUCCESS == 0
**
** NOTE:       Currently only supported for HAPINET_EGRESSPACKET.
**
*****************************************************************************
*/
SINT16 hdspSendDataPacket( UINT16 vhdHdl, void *packet )
{
   HAPI_PKT_HDR* netPacket = (HAPI_PKT_HDR*) packet;

   istwEvent(vhdHdl, ISTW_GENERIC_EVT, 0);
   return( hdspSendCmdDataAsync( vhdHdl,
                                 HAPINET_EGRESSPACKET,
                                 HSCMDEXTDATA_ASYNC,
                                 (UINT16) ( sizeof (HAPI_PKT_HDR ) + netPacket->payloadLength ),
                                 packet ));
}


/*
*****************************************************************************
** FUNCTION:   hdspSendVoicePacket
**
** PURPOSE:    Send a packet to a VHD. This function does not block waiting
**             for a response from the DSP. It returns immediately after
**             sending the command. The packet release mechanism is
**             synchronous; therefore, the packet is free for re-use
**             upon return from this function.
**
** PARAMETERS: vhdHdl      - the vhd handle
**             packet      - a pointer to the voice packet
**
** RETURNS:    status - HAPISUCCESS == 0
**
** NOTE:       Currently only supported for HAPINET_EGRESSPACKET.
**
*****************************************************************************
*/
SINT16 hdspSendVoicePacket( UINT16 vhdHdl, void *packet )
{
   HSZCMD         command;
   HAPI_PKT_HDR*  netPacket = (HAPI_PKT_HDR*) packet;

   /* Prevent UINT16 overflow */
   if ( netPacket->payloadLength > (UINT16)( 0xFFFF - sizeof( HAPI_PKT_HDR ) ) )
   {
      return ( HAPIFAILURE );
   }

   command.hsxdevhdl = vhdHdl;
   command.hsxcmd = HAPINET_EGRESSPACKET;
   command.hsxreqid = HSCMDEXTDATA_ASYNC;
   command.hsxop1 = (UINT16)( sizeof ( HAPI_PKT_HDR ) + netPacket->payloadLength );
   command.hsxop2.ref = packet;

   return ( hapiAsyncIOctl( &command, hdspHalGetDspIndex(vhdHdl) ));
}


/*
*****************************************************************************
** FUNCTION:   hdspSendT38Packet
**
** PURPOSE:    Send a T.38 packet to a vhd
**
** PARAMETERS: vhdHdl - the vhd handle
**             length - packet length
**             packet - a pointer to the T.38 packet
**
** RETURNS:    status - HAPISUCCESS == 0
**
** NOTE:
**
*****************************************************************************
*/
SINT16 hdspSendT38Packet( UINT16 vhdHdl, UINT16 length, void *packetp )
{
   HSZCMD         command;

   command.hsxdevhdl = vhdHdl;
   command.hsxcmd = HAPIT38_EGRESSPACKET;
   command.hsxreqid = HSCMDEXTDATA_ASYNC;
   command.hsxop1 = length;
   command.hsxop2.ref = packetp;

   return ( hapiAsyncIOctl( &command, hdspHalGetDspIndex(vhdHdl) ));
}


/*
*****************************************************************************
** FUNCTION:   hdspSetVbdPayloadType
**
** PURPOSE:    If VBD mode enabled, convert the payload type of voice
**             packets into voiceband data.
**
** PARAMETERS: netPacket   - a pointer to the voice packet
**             bVbdEnabled - flag indicating voiceband data mode
**
** RETURNS:
**
** NOTE:
**
*****************************************************************************
*/
void hdspSetVbdPayloadType( HAPI_PKT_HDR *netPacket, BOOL bVbdEnabled )
{
   /*
   ** IN LDX Stack model, voiceband data payload type is not supported
   ** so there is nothing to do here.
   */

   (void) netPacket;
   (void) bVbdEnabled;
}


/*
*****************************************************************************
** FUNCTION:   hdspGetOperationalStatus
**
** PURPOSE:    Retrieve the operational status of a particular vhd
**
** PARAMETERS: vhdHdl - vhd handle
**
** RETURNS:    operational status of the VHD:
**                HDSPSTATUS_PENDING_RESET - VHD is un-operational 
**                                           (pending a reset)
**                HDSPSTATUS_SUCCESS       - VHD is operational
**
** NOTE:       none
**
*****************************************************************************
*/
HDSPSTATUS hdspGetOperationalStatus( UINT16 vhdHdl )
{
   return ( HDSPSTATUS_SUCCESS );
}
