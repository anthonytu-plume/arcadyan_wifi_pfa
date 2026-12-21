/******************************************************************************
*
* <:copyright-BRCM:2017:proprietary:voice
* 
*    Copyright (c) 2017 Broadcom 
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
/****************************************************************************
*    Description:
*
*      This file contains RTCP functionalities of the RTP module.  The RTP
*      module is designed to process RTCP events internally.
*
****************************************************************************/

#ifndef _RTCPSTATS_H_
#define _RTCPSTATS_H_

#if defined(__cplusplus)
extern "C"
{
#endif

typedef struct rtcpstats_t
{
   UINT8          bPaddingByte;    /* padding octet */
   UINT16         wExtensionByte;  /* extension octet */
   UINT16         wCSRCByte;       /* CSRC octet */

   /* local and remote packet loss rate */
   UINT32         dwPrevLocalNumLost;
   UINT32         dwPrevLocalLastSeqNum;
   UINT32         dwPrevRemoteNumLost;
   UINT32         dwPrevRemoteLastSeqNum;

   UINT16         wRemotePktLossRate;
   UINT16         wLocalPktLossRate;

   BOOL           bCalRemotePktLossRate;   /* flag to indicate that a recalculation of the remote pkt loss rate is needed */
   BOOL           bCalLocalPktLossRate;    /* flag to indicate that a recalculation of the local pkt loss rate is needed */

   BOOL           bFirstRtcpReceived;
   BOOL           bFirstRtcpSent;

   /* cumulative connection statistics from previous RTP sessions */
   UINT32         dwPrevCumLocalOctetSent;    /* cumulative octet count of data sent */
   UINT32         dwPrevCumLocalPacketSent;   /* cumulative packet count of data sent */
   UINT32         dwPrevCumLocalOctetRecvd;   /* cumulative octet count of data received */
   UINT32         dwPrevCumLocalPacketRecvd;  /* cumulative packet count of data received */
   SINT32         dwPrevCumLocalPacketLost;   /* cumulative number of packets lost */
   UINT32         dwPrevCumRemoteOctetSent;   /* cumulative octet count of data sent */
   UINT32         dwPrevCumRemotePacketSent;  /* cumulative packet count of data sent */
   SINT32         dwPrevCumRemotePacketLost;  /* cumulative number of packets lost */

   /* average statistics */
   UINT32         avgLocalJitter;      /* average local interarrival jitter */
   UINT32         avgRemoteJitter;     /* average remote interarrival jitter */
   UINT32         avgLocalLatency;     /* average local latency */

   /* delta connection statistics from the local endpoint */
   UINT32         dwLocalOctetSent;    /* delta octet count of data sent */
   UINT32         dwLocalPacketSent;   /* delta packet count of data sent */
   UINT32         dwLocalOctetRecvd;   /* delta octet count of data received */
   UINT32         dwLocalPacketRecvd;  /* delta packet count of data received */
   SINT32         dwLocalPacketLost;   /* delta number of packets lost */
   UINT32         dwLocalJitter;       /* inter-packet arrival jitter */
   UINT32         dwLocalLatency;      /* latency */
   UINT32         dwLocalOverruns;     /* jitter buffer overrun count */
   UINT32         dwLocalUnderruns;    /* jitter buffer underrun count */

   /* delta connection statistics from the remote endpoint */
   UINT32         dwRemoteOctetSent;   /* delta octet count of data sent */
   UINT32         dwRemotePacketSent;  /* delta packet count of data sent */
   SINT32         dwRemotePacketLost;  /* delta number of packets lost */
   UINT32         dwRemoteJitter;      /* inter-packet arrival jitter */

   BOOL           rxRecv;          /* Indicate if RTP packets are received */
   UINT16         wRecvSeqNum;     /* Current rx sequence number */
   UINT32         ssrc;            /* Remote side SSRC (network byte ordering) */

   BOOL           rtcpRRRecv;      /* Indicates if RTCP RR packets are received */
   BOOL           rtcpSRRecv;      /* Indicates if RTCP SR packets are received */
   BOOL           rtcpSRSent;      /* Indicates if RTCP packets are sent */
   UINT32         lastntpsec;      /* Last ntp sec received */
   UINT32         lastntpfrac;     /* Last ntp fraction received */

   BOOL           pktsent;         /* Indicate if an RTP packet is sent between
                                      the RTCP interval */
   UINT32         lastrtpts;       /* Last RTP time stamp sent */
   int            lastrtpticks;    /* System ticks for the last RTP time stamp */
   char           cname[16];       /* Local IPv4 address (for SDES/CNAME) */
                                   /* (xxx.xxx.xxx.xxx + \0) */
   int            cnamelen;        /* CNAME length */
} rtcpstats_t;

#if defined(__cplusplus)
}
#endif

#endif /* #ifndef _RTCPSTATS_H_ */
