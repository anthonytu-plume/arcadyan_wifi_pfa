/******************************************************************************
*
* <:copyright-BRCM:2016:proprietary:voice
* 
*    Copyright (c) 2016 Broadcom 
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
******************************************************************************/

#ifndef _RTP_H
#define _RTP_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include <endpoint_api.h>
#include <bosIpAddr.h>
#include <endpt.h>
#include "rtcpstats.h"

/* --- Types and Constants -------------------------------------------------- */
enum
{
   RTP_SUCCESS = 0,
   RTP_NETFAIL,      /* Network / socket error */
   RTP_NORSC,        /* RTP stack runs out of resource */
};

/*******************************************************************************
** FUNCTION:   RTPRECVCB
**
** PURPOSE:    Callback function for receiving RTP or RTCP packets
**
** PARAMETERS: handle - handle of the session
**             packet - pointer to RTP packet received
**             length - length of packet
**
** RETURNS:    Nothing
*******************************************************************************/
typedef void (*RTPRECVCB)(int handle, void *packet, int length);


/* --- Functions ------------------------------------------------------------ */
/******************************************************************************
** FUNCTION:   rtpInit
**
** PURPOSE:    Initialize RTP socket interface
**
** PARAMETERS: nothing
**
** RETURNS:    nothing
*******************************************************************************/
void rtpInit(void);

/******************************************************************************
** FUNCTION:   rtpDeinit
**
** PURPOSE:    Deinitialize the RTP module
**
** PARAMETERS: None
**
** RETURNS:    None
*******************************************************************************/
void rtpDeinit(void);

/******************************************************************************
** FUNCTION:   rtpOpen
**
** PURPOSE:    Open an RTP and/or RTCP session
**
** PARAMETERS: rtp_port   - local RTP port to be used
**             rtcp_port  - local RTCP port to be used
**             local_addr - IP address on which to bind the new sockets
**             rtp_cb     - callback function when an RTP packet is received
**             rtcp_cb    - callback function when an RTP packet is received
**             tos        - Type of Service field
**             handle     - Handle of newly opened session
**
** RETURNS:    RTPSTATUS
**                RTP_SUCCESS
**                RTP_NORSC
**                RTP_NETFAIL
**
** NOTES:      If a NULL callback is passed, the corresponding socket will not
**             be created. This is useful for creating a session with only a
**             single socket (eg, T38).
*******************************************************************************/
int rtpOpen(int rtp_port, int rtcp_port, BOS_IP_ADDRESS *local_addr,
            RTPRECVCB rtp_cb, RTPRECVCB rtcp_cb, unsigned char tos,
            int *handle);

/******************************************************************************
** FUNCTION:   rtpUpdate
**
** PURPOSE:    updates an RTP session
**
** PARAMETERS: rtp_port   - local RTP port to be used
**             rtcp_port  - local RTCP port to be used
**             local_addr - IP address on which to bind the new sockets
**             rtp_cb     - callback function when an RTP packet is received
**             rtcp_cb    - callback function when an RTP packet is received
**             tos        - Type of Service field
**             handle     - Handle of previously-assigned session
**
** RETURNS:    RTPSTATUS
**                RTP_SUCCESS
**                RTP_NORSC
**                RTP_NETFAIL
**
** NOTES:      Any callbacks that are NULL will not update their corresponding
**             stream.
*******************************************************************************/
int rtpUpdate(int rtp_port, int rtcp_port, BOS_IP_ADDRESS *local_addr,
              RTPRECVCB rtp_cb, RTPRECVCB rtcp_cb, unsigned char tos,
              int handle);

/*******************************************************************************
** FUNCTION:   rtpSetRTPRemote
**
** PURPOSE:    Set the destination address / port that packet will route to
**
** PARAMETERS: handle - RTP session handle
**             addr   - remote address
**             port   - remote RTP port
**
** RETURNS:    nothing
*******************************************************************************/
void rtpSetRTPRemote(int handle, BOS_IP_ADDRESS *addr, int port);

/*******************************************************************************
** FUNCTION:   rtpSetRTCPRemote
**
** PURPOSE:    Set the destination address / port that packet will route to
**
** PARAMETERS: handle - RTP session handle
**             addr   - remote address
**             port   - remote RTCP port
**
** RETURNS:    nothing
*******************************************************************************/
void rtpSetRTCPRemote(int handle, BOS_IP_ADDRESS *addr, int port);

/******************************************************************************
** FUNCTION:   rtpSend
**
** PURPOSE:    Send an RTP packet
**
** PARAMETERS: handle    - RTP session handle
**             rtpPacket - pointer to the RTP packet to be sent
**             length    - length of the RTP packet (packet + payload)
**             tos       - IPv4 TOS field to set
**
** RETURNS:    nothing
**
** NOTE:       rtpSetRTPRemote and rtpSetRTCPRemote must be called before
**             calling this function.
*******************************************************************************/
void rtpSend(int handle, RTPPACKET *rtpPacket, int length, unsigned char tos);

/******************************************************************************
** FUNCTION:   rtpClose
**
** PURPOSE:    Close the rtp session
**
** PARAMETERS: handle - pointer to RTP session handle
**
** RETURNS:    nothing
*******************************************************************************/
void rtpClose(int* handle);

/******************************************************************************
** FUNCTION:   rtcpSend
**
** PURPOSE:    Send an RTCP packet
**
** PARAMETERS: handle - RTP session handle
**             packet - pointer to RTCP packet
**             length - length of RTCP packet
**
** RETURNS:    nothing
*******************************************************************************/
void rtcpSend(int handle, RTPPACKET* packet, int length);

/*
*****************************************************************************
** FUNCTION:   rtpGetRtcpStats
**
** PURPOSE:    This function returns RTCP statistics for the session of interest
**
** PARAMETERS: handle - handle to the session for which to return statistics
**             rtcpStats - pointer to the caller-supplied stats structure to populate
**
** RETURNS:    None
**
** NOTE:       
*****************************************************************************
*/
void rtpGetRtcpStats(int handle, rtcpstats_t *rtcpStats);

/*
*****************************************************************************
** FUNCTION:   rtpCompareSSRC
**
** PURPOSE:    This function returns TRUE if current SSRC for the
**             ingress / egress session matches the expected value
**
** PARAMETERS: handle    - [IN] RTP session handle
**             ssrc      - [IN] ssrc to match
**
** RETURNS:    True if match otherwise false.
**
** NOTE:       This function is used specifically for classifying a packet
**             as a T.38 or RTP packet.  If SSRC match, we return TRUE, the
**             packet will be interpreted as an RTP packet.  If SSRC mismatch,
**             we re-init the SSRC and return FALSE, the packet will be
**             interpreted as a T.38 packet.
*****************************************************************************
*/
bool rtpCompareSSRC(int handle, unsigned int ssrc);

/***********************************
** Error logging                   *
***********************************/
#define rtpLogStr(fmt, ...)     voiceLog(VOICE_MODULE_RTP, VOICE_LOGLEVEL_ALWAYS,  __FUNCTION__, fmt, ##__VA_ARGS__)
#define rtpLogEmerg(fmt, ...)   voiceLog(VOICE_MODULE_RTP, VOICE_LOGLEVEL_EMERG,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define rtpLogCrit(fmt, ...)    voiceLog(VOICE_MODULE_RTP, VOICE_LOGLEVEL_CRIT,    __FUNCTION__, fmt, ##__VA_ARGS__)
#define rtpLogAlert(fmt, ...)   voiceLog(VOICE_MODULE_RTP, VOICE_LOGLEVEL_ALERT,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define rtpLogErr(fmt, ...)     voiceLog(VOICE_MODULE_RTP, VOICE_LOGLEVEL_ERROR,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define rtpLogWarning(fmt, ...) voiceLog(VOICE_MODULE_RTP, VOICE_LOGLEVEL_WARNING, __FUNCTION__, fmt, ##__VA_ARGS__)
#define rtpLogNotice(fmt, ...)  voiceLog(VOICE_MODULE_RTP, VOICE_LOGLEVEL_NOTICE,  __FUNCTION__, fmt, ##__VA_ARGS__)
#define rtpLogInfo(fmt, ...)    voiceLog(VOICE_MODULE_RTP, VOICE_LOGLEVEL_INFO,    __FUNCTION__, fmt, ##__VA_ARGS__)
#define rtpLogDebug(fmt, ...)   voiceLog(VOICE_MODULE_RTP, VOICE_LOGLEVEL_DEBUG,   __FUNCTION__, fmt, ##__VA_ARGS__)


#endif /* _RTP_H */
