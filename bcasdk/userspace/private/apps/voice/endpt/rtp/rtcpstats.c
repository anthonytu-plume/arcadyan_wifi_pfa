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

#include <netinet/in.h>
#include <voiceLog.h>

#include "rtp.h"
#include "rtcpprivate.h"


/*
*****************************************************************************
** CONSTANTS
*****************************************************************************
*/
/*
*****************************************************************************
** LOCAL FUNCTION PROTOTYPES
*****************************************************************************
*/
static void rtcpRecordRRInfo(rtcpstats_t *rtcpstats, int count, rtcprr_t *rrlst, BOOL bIncoming);

/*
*****************************************************************************
** LOCAL FUNCTIONS
*****************************************************************************
*/
/*
*****************************************************************************
** FUNCTION:   rtcpProcessRR
**
** PURPOSE:    This function processes received receiver report
**
** PARAMETERS: rtcpstat  - [IN] Pointer to RTCP stats for this session
**             rtcpbuf   - [IN] Ptr to the RTCP packet
**             bIncoming - [IN] Indicates whether it is an incoming RTCP or
**                              outgoing RTCP
**
** RETURNS:    None
**
** NOTE:       Only NTP timestamp is needed to calculate round-trip statistics
*****************************************************************************
*/
void rtcpProcessRR(rtcpstats_t *rtcpstats, rtcppacket_t *rtcpbuf, BOOL bIncoming)
{
   if (rtcpbuf->common.count)
   {
      /* Process RR info */
      rtcpRecordRRInfo(rtcpstats, rtcpbuf->common.count, &rtcpbuf->r.rr.rr[0], bIncoming);
   }
}


/*
*****************************************************************************
** FUNCTION:   rtcpProcessSR
**
** PURPOSE:    This function processes received sender report
**
** PARAMETERS: rtcpstat  - [IN] Pointer to RTCP stats for this session
**             rtcpbuf - [IN] Ptr to the RTCP packet
**             bIncoming - [IN] Indicates whether it is an incoming RTCP or
**                              outgoing RTCP
**
** RETURNS:    None
**
** NOTE:       Only NTP timestamp is needed to calculate round-trip statistics
*****************************************************************************
*/
void rtcpProcessSR(rtcpstats_t *rtcpstats, rtcppacket_t *rtcpbuf, BOOL bIncoming)
{
   rtcpsr_t   *sr = &rtcpbuf->r.sr;;
   UINT32 psent = ntohl(sr->psent);
   UINT32 osent = ntohl(sr->osent);
   rtpLogDebug("Processing SR");
   
   if ( bIncoming )
   {
 
      /* RTCP SR packet received */
      rtcpstats->rtcpSRRecv = TRUE;
      /* Record sender's NTP values for last SR timestamp (LSR) */
      rtcpstats->lastntpsec = ntohl(sr->ntp_sec);
      rtcpstats->lastntpfrac = ntohl(sr->ntp_frac);
      /* Update far-end delta values */
      if( psent < rtcpstats->dwPrevCumRemotePacketSent )
      {
          /* This is a goodbay packet, the conuter may be cleared */
          rtcpstats->dwRemotePacketSent = psent;
          rtcpstats->dwRemoteOctetSent  = osent;
          /* Update far-end cumulative values */
          rtcpstats->dwPrevCumRemotePacketSent += psent;
          rtcpstats->dwPrevCumRemoteOctetSent  += osent;          
      }
      else
      {
          rtcpstats->dwRemotePacketSent = psent - rtcpstats->dwPrevCumRemotePacketSent;
          rtcpstats->dwRemoteOctetSent  = osent - rtcpstats->dwPrevCumRemoteOctetSent;
          /* Update far-end cumulative values */
          rtcpstats->dwPrevCumRemotePacketSent = psent;
          rtcpstats->dwPrevCumRemoteOctetSent  = osent;
      }
   }
   else
   {
      /* RTCP SR packet sent */
      rtcpstats->rtcpSRSent = TRUE;
      /* Update local delta values */
      if( psent < rtcpstats->dwPrevCumRemotePacketSent )
      {
          /* This is a goodbay packet, the conuter may be cleared */
          rtcpstats->dwLocalPacketSent = psent;
          rtcpstats->dwLocalOctetSent  = osent;
          /* Update local cumulative values */
          rtcpstats->dwPrevCumLocalPacketSent += psent;
          rtcpstats->dwPrevCumLocalOctetSent  += osent;
      }
      else
      {
          rtcpstats->dwLocalPacketSent = psent - rtcpstats->dwPrevCumLocalPacketSent;
          rtcpstats->dwLocalOctetSent  = osent - rtcpstats->dwPrevCumLocalOctetSent;
          /* Update local cumulative values */
          rtcpstats->dwPrevCumLocalPacketSent = psent;
          rtcpstats->dwPrevCumLocalOctetSent  = osent;        
      }
   }
   if (rtcpbuf->common.count)
   {
      /* Process RR info */
      rtcpRecordRRInfo(rtcpstats, rtcpbuf->common.count, &sr->rr[0], bIncoming);
   }
}

/*
*****************************************************************************
** FUNCTION:   rtcpRecordRRInfo
**
** PURPOSE:    This function process received receiver report
**
** PARAMETERS: rtcpstat  - [IN] Pointer to RTCP stats for this session
**             count   - [IN] Number of RR
**             rrlst   - [IN] List of RRs
**             bIncoming - [IN] Indicates whether it is an incoming RTCP or
**                         outgoing RTCP
**
** RETURNS:    None
**
** NOTE:       Only NTP timestamp is needed to calculate round-trip statistics
**             The control structure indexed by the handle is updated
*****************************************************************************
*/
static void rtcpRecordRRInfo(rtcpstats_t *rtcpstats, int count, rtcprr_t *rrlst, BOOL bIncoming)
{
   int         i;
   UINT32 ilost, last_seq;
   rtcprr_t    *rr;
   /* Iterate through the RRs to find our own RR */
   for (i = 0; i < count; i++)
   {
        rr = &rrlst[i];
        /* convert 24bits to 32bits */
        ilost = ntohl(rr->lost) >> 8;
        last_seq = ntohl(rr->last_seq);
        if ( bIncoming )
        {
            /* Update far-end pkt lost delta */
            rtcpstats->dwRemotePacketLost = ilost - rtcpstats->dwPrevCumRemotePacketLost;
            /* Update far-end pkt lost cumulative */
            rtcpstats->dwPrevCumRemotePacketLost = ilost;
            /* Update far-end jitter */
            rtcpstats->dwRemoteJitter = ntohl(rr->jitter);
            /* Convert jitter from 8kHz samples to msec */
            rtcpstats->dwRemoteJitter = (rtcpstats->dwRemoteJitter >> 3);
            /* Calculation for local packet loss rate */
            if ( rtcpstats->bFirstRtcpReceived == TRUE )
            {
               if ( rtcpstats->dwPrevRemoteLastSeqNum != last_seq )
               {
                    rtcpstats->wRemotePktLossRate = 100 * ( ilost - rtcpstats->dwPrevRemoteNumLost) / ( last_seq - rtcpstats->dwPrevRemoteLastSeqNum );
                    rtcpstats->bCalRemotePktLossRate = TRUE;
               }
            }
            else
            {
                rtcpstats->bFirstRtcpReceived = TRUE;
            }
            rtcpstats->dwPrevRemoteNumLost = ilost;
            rtcpstats->dwPrevRemoteLastSeqNum = last_seq;
        }
        else
        {
            /* Update local pkt lost delta, the packets are saved in memory, they are little-endian already. */
            rtcpstats->dwLocalPacketLost = ilost- rtcpstats->dwPrevCumLocalPacketLost;
            /* Update local pkt lost cumulative */
            rtcpstats->dwPrevCumLocalPacketLost = ilost;
            /* Update local jitter */
            rtcpstats->dwLocalJitter = ntohl(rr->jitter);
            /* Convert jitter from 8kHz samples to msec */
            rtcpstats->dwLocalJitter = (rtcpstats->dwLocalJitter >> 3);
            /* Update local latency */
            rtcpstats->dwLocalLatency = ntohl(rr->dlsr);
            /* Convert it from 1/65536 s samples to msec */
            rtcpstats->dwLocalLatency = (rtcpstats->dwLocalLatency * 1000) >> 16;
            /* Calculation for local packet loss */
            if ( rtcpstats->bFirstRtcpSent )
            {
               if ( rtcpstats->dwPrevLocalLastSeqNum != last_seq )
               {
                  rtcpstats->wLocalPktLossRate = 100 * ( ilost - rtcpstats->dwPrevLocalNumLost) / ( last_seq - rtcpstats->dwPrevLocalLastSeqNum );
                  rtcpstats->bCalLocalPktLossRate = TRUE;
               }
            }
            else
            {
               rtcpstats->bFirstRtcpSent = TRUE;
            }
            rtcpstats->dwPrevLocalNumLost = ilost;
            rtcpstats->dwPrevLocalLastSeqNum = last_seq;
        }
    }
}
/*
*****************************************************************************
** FUNCTION:   rtcpProcess
**
** PURPOSE:    This function processes the received RTCP control packet.  It
**             parses RTCP packet and store packet information for future
**             reference (e.g., SR recept time)
**
** PARAMETERS: rtcpstat  - [IN] Pointer to RTCP stats for this session
**             buf    - [IN] Buffer of the RTCP packet to process
**             len    - [IN] Packet (i.e. header + payload) size in byte
**
** RETURNS:    None
**
** NOTE:       The control structure indexed by the handle is updated
*****************************************************************************
*/
void rtcpProcess(rtcpstats_t *rtcpstats, void *buf, int len)
{
   if( !buf )
   {
      rtpLogErr("Buf is NULL.");
      return;
   }
   if ( len < 0 )
   {
      rtpLogErr("Invalid len=%d", len);
      return;
   }
   /* Check for minimum length of any RTCP packet */
   if( len <= sizeof(rtcpcommon_t) )
   {
      rtpLogErr("Unexpected packet, len=%d, sizeof(rtcpcommon_t)=%u", len, sizeof(rtcpcommon_t));
      return;
   }
   
   rtcppacket_t *rtcpbuf = (rtcppacket_t *)buf;
   
   /*
   ** Validate rtcp packet
   */
   if ((rtcpbuf->common.pt != RTCP_SR && rtcpbuf->common.pt != RTCP_RR) ||
       rtcpbuf->common.version != RTP_VERSION)
   {
      /* Ensure that the packet is either a SR or an RR */
      return;
   }

   /* Only read SR / RR now */
   switch (rtcpbuf->common.pt)
   {
      case RTCP_SR:
      {
         /* Validate SR packet */
         if (ntohs(rtcpbuf->common.length) < (MIN_RTCPSR / 4 - 1) || len < MIN_RTCPSR)
         {
            /* Ensure that the SR packet has the correct size */
            return;
         }

         /* Clamp the RC field to the number of RR blocks that actually fit in
         ** the bytes received; count/length are attacker-controlled and must
         ** not be trusted past the true socket receive length. len is
         ** already known non-negative (checked at function entry) and
         ** >= MIN_RTCPSR (checked above), so maxrr cannot be negative here.
         */
         {
            int maxrr = (len - (int)MIN_RTCPSR) / (int)sizeof(rtcprr_t);
            if ((int)rtcpbuf->common.count > maxrr)
            {
               rtcpbuf->common.count = (unsigned int)maxrr;
            }
         }

         rtcpProcessSR(rtcpstats, rtcpbuf, TRUE);
      }
      break;

      case RTCP_RR:
      {
         /* Validate RR packet */
         if (ntohs(rtcpbuf->common.length) < (MIN_RTCPRR / 4 - 1) || len < MIN_RTCPRR)
         {
            /* Ensure that the RR packet has the correct size */
            return;
         }

         /* Clamp the RC field to the number of RR blocks that actually fit in
         ** the bytes received; count/length are attacker-controlled and must
         ** not be trusted past the true socket receive length. len is
         ** already known non-negative (checked at function entry) and
         ** >= MIN_RTCPRR (checked above), so maxrr cannot be negative here.
         */
         {
            int maxrr = (len - (int)MIN_RTCPRR) / (int)sizeof(rtcprr_t);
            if ((int)rtcpbuf->common.count > maxrr)
            {
               rtcpbuf->common.count = (unsigned int)maxrr;
            }
         }

         rtcpProcessRR(rtcpstats, rtcpbuf, TRUE);
      }
      break;

      default:
      break;
   }
   
   dumpSessionRtcpStats(rtcpstats);
}

/*
*****************************************************************************
** FUNCTION:   dumpSessionRtcpStats
**
** PURPOSE:    This function outputs the session RTCP stats 
**
** PARAMETERS: pointer to RTCP statistics to output
**
** RETURNS:    None
**
** NOTE:       
*****************************************************************************
*/
void dumpSessionRtcpStats(rtcpstats_t *rtcpstats)
{
   if (rtcpstats == NULL)
   {
      return;
   }

   rtpLogDebug("----SR-----");

   rtpLogDebug("rtcpSRRecv %d", rtcpstats->rtcpSRRecv);

   rtpLogDebug("lastntpsec %u", rtcpstats->lastntpsec);
   rtpLogDebug("lastntpfrac %u", rtcpstats->lastntpfrac);

   rtpLogDebug("dwRemotePacketSent %d", rtcpstats->dwRemotePacketSent);
   rtpLogDebug("dwRemoteOctetSent %d", rtcpstats->dwRemoteOctetSent);

   rtpLogDebug("dwPrevCumRemotePacketSent %d", rtcpstats->dwPrevCumRemotePacketSent);
   rtpLogDebug("dwPrevCumRemoteOctetSent %d", rtcpstats->dwPrevCumRemoteOctetSent);

   rtpLogDebug("----RR-----");

   rtpLogDebug("dwRemotePacketLost %d", rtcpstats->dwRemotePacketLost);
   rtpLogDebug("dwPrevCumRemotePacketLost %d", rtcpstats->dwPrevCumRemotePacketLost);

   rtpLogDebug("dwRemoteJitter %d", rtcpstats->dwRemoteJitter);
   rtpLogDebug("dwRemoteJitter %d", rtcpstats->dwRemoteJitter);

   rtpLogDebug("bFirstRtcpReceived %d", rtcpstats->bFirstRtcpReceived);
   rtpLogDebug("wRemotePktLossRate %d", rtcpstats->wRemotePktLossRate);
   rtpLogDebug("bCalRemotePktLossRate %d", rtcpstats->bCalRemotePktLossRate);

   rtpLogDebug("dwPrevRemoteNumLost %d", rtcpstats->dwPrevRemoteNumLost);
   rtpLogDebug("dwPrevRemoteLastSeqNum %d", rtcpstats->dwPrevRemoteLastSeqNum);
   /* local and remote packet loss rate */
   rtpLogDebug("dwPrevLocalNumLost %d",               rtcpstats->dwPrevLocalNumLost);
   rtpLogDebug("dwPrevLocalLastSeqNum %d",            rtcpstats->dwPrevLocalLastSeqNum);
   rtpLogDebug("wLocalPktLossRate %d",                rtcpstats->wLocalPktLossRate);
   rtpLogDebug("bCalLocalPktLossRate %d",             rtcpstats->bCalLocalPktLossRate);    /* flag to indicate that a recalculation of the local pkt loss rate is needed */
   rtpLogDebug("bFirstRtcpSent %d",                   rtcpstats->bFirstRtcpSent);
   /* cumulative connection statistics from previous RTP sessions */
   rtpLogDebug("dwPrevCumLocalOctetSent %d",          rtcpstats->dwPrevCumLocalOctetSent);    /* cumulative octet count of data sent */
   rtpLogDebug("dwPrevCumLocalPacketSent %d",         rtcpstats->dwPrevCumLocalPacketSent);   /* cumulative packet count of data sent */
   rtpLogDebug("dwPrevCumLocalOctetRecvd %d",         rtcpstats->dwPrevCumLocalOctetRecvd);   /* cumulative octet count of data received */
   rtpLogDebug("dwPrevCumLocalPacketRecvd %d",        rtcpstats->dwPrevCumLocalPacketRecvd);  /* cumulative packet count of data received */
   rtpLogDebug("dwPrevCumLocalPacketLost %d",         rtcpstats->dwPrevCumLocalPacketLost);   /* cumulative number of packets lost */
   /* average statistics */
   rtpLogDebug("avgLocalJitter %d",               rtcpstats->avgLocalJitter);      /* average local interarrival jitter */
   rtpLogDebug("avgRemoteJitter %d",              rtcpstats->avgRemoteJitter);     /* average remote interarrival jitter */
   rtpLogDebug("avgLocalLatency %d",              rtcpstats->avgLocalLatency);     /* average local latency */
   /* delta connection statistics from the local endpoint */
   rtpLogDebug("dwLocalOctetSent %d",             rtcpstats->dwLocalOctetSent);    /* delta octet count of data sent */
   rtpLogDebug("dwLocalPacketSent %d",            rtcpstats->dwLocalPacketSent);   /* delta packet count of data sent */
   rtpLogDebug("dwLocalOctetRecvd %d",            rtcpstats->dwLocalOctetRecvd);   /* delta octet count of data received */
   rtpLogDebug("dwLocalPacketRecvd %d",           rtcpstats->dwLocalPacketRecvd);  /* delta packet count of data received */
   rtpLogDebug("dwLocalPacketLost %d",            rtcpstats->dwLocalPacketLost);   /* delta number of packets lost */
   rtpLogDebug("dwLocalJitter %d",                rtcpstats->dwLocalJitter);       /* inter-packet arrival jitter */
   rtpLogDebug("dwLocalLatency %d",               rtcpstats->dwLocalLatency);      /* latency */
   rtpLogDebug("dwLocalOverruns %d",              rtcpstats->dwLocalOverruns);     /* jitter buffer overrun count */
   rtpLogDebug("dwLocalUnderruns %d",             rtcpstats->dwLocalUnderruns);    /* jitter buffer underrun count */
   rtpLogDebug("ssrc %d",                         rtcpstats->ssrc);            /* Remote side SSRC (network byte ordering) */
   rtpLogDebug("lastrtpts %d",                    rtcpstats->lastrtpts);       /* Last RTP time stamp sent */

   rtpLogDebug("\n");
}
