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

#ifndef _RTCPPRIVATE_H_
#define _RTCPPRIVATE_H_

#include <bosTypes.h>
#include <endian.h>
#if defined(__cplusplus)
extern "C"
{
#endif

#define RTP_VERSION        2        /* Protocol version */

#define  MIN_RTCPSR      (sizeof(rtcpcommon_t) + sizeof(rtcpsr_t) - sizeof(rtcprr_t))
#define  MIN_RTCPRR      (sizeof(rtcpcommon_t) + sizeof(UINT32)) 

typedef enum {
    RTCP_SR   = 200,
    RTCP_RR   = 201,
    RTCP_SDES = 202,
    RTCP_BYE  = 203,
    RTCP_APP  = 204
} rtcptype_t;

/*
 * RTCP common header word
 */
typedef struct rtcpcommon_t {
#if __BYTE_ORDER == __BIG_ENDIAN
    unsigned int version:2;   /* protocol version */
    unsigned int p:1;         /* padding flag */
    unsigned int count:5;     /* varies by packet type */
#else
    unsigned int count:5;     /* varies by packet type */
    unsigned int p:1;         /* padding flag */
    unsigned int version:2;   /* protocol version */
#endif
    unsigned int pt:8;        /* RTCP packet type */
    UINT16 length;            /* pkt len in words, w/o this word */
} rtcpcommon_t;

/*
** Reception report block
*/
typedef struct rtcprr_t {
    UINT32 ssrc;             /* data source being reported */
    unsigned int fraction:8; /* fraction lost since last SR/RR */
    int lost:24;             /* cumul. no. pkts lost (signed!) */
    UINT32 last_seq;         /* extended last seq. no. received */
    UINT32 jitter;           /* interarrival jitter */
    UINT32 lsr;              /* last SR packet from this source */
    UINT32 dlsr;             /* delay since last SR packet */
} rtcprr_t;

/*
** SDES item
*/
typedef struct rtcpsdesitem_t {
    UINT8 type;               /* type of item (RTCPSDESTYPE) */
    UINT8 length;             /* length of item (in octets) */
    char data[1];             /* text, not null-terminated */
} rtcpsdesitem_t;

/*
** One RTCP packet
*/
typedef struct {
    rtcpcommon_t common;        /* common header */
    union {
        /* sender report (SR) */
        struct rtcpsr_t {
            UINT32   ssrc;      /* sender generating this report */
            UINT32   ntp_sec;   /* NTP timestamp */
            UINT32   ntp_frac;
            UINT32   rtp_ts;    /* RTP timestamp */
            UINT32   psent;     /* packets sent */
            UINT32   osent;     /* octets sent */
            rtcprr_t rr[1];     /* variable-length list */
        } sr;

        /* reception report (RR) */
        struct {
            UINT32   ssrc;      /* receiver generating this report */
            rtcprr_t rr[1];     /* variable-length list */
        } rr;

        /* source description (SDES) */
        struct rtcpsdes_t {
            UINT32 src;       /* first SSRC/CSRC */
            rtcpsdesitem_t item[1]; /* list of SDES items */
        } sdes;

        /* BYE */
        struct {
            UINT32 src[1];    /* list of sources */
            /* can't express trailing text for reason */
        } bye;
    } r;
} rtcppacket_t;

typedef struct rtcpsdes_t rtcpsdes_t;
typedef struct rtcpsr_t   rtcpsr_t;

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
void rtcpProcess(rtcpstats_t *rtcpstats, void *buf, int len);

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
void dumpSessionRtcpStats(rtcpstats_t *rtcpstats);

/*
*****************************************************************************
** FUNCTION:   rtcpProcessRR
**
** PURPOSE:    This function process the RTCP RR packets stats 
**
** PARAMETERS: rtcpstats  - [IN][OUT] Pointer to RTCP stats for this session
**             rtcpbuf    - [IN] Buffer of the RTCP packet to process
**             bIncoming    - [IN]  TRUE remote; FALSE local
**
** RETURNS:    None
**
** NOTE:       
*****************************************************************************
*/
void rtcpProcessRR(rtcpstats_t *rtcpstats, rtcppacket_t *rtcpbuf, BOOL bIncoming);
/*
*****************************************************************************
** FUNCTION:   rtcpProcessSR
**
** PURPOSE:    This function process the session RTCP SR packets stats 
**
** PARAMETERS: rtcpstats  - [IN][OUT] Pointer to RTCP stats for this session
**             rtcpbuf    - [IN] Buffer of the RTCP packet to process
**             bIncoming    - [IN]  TRUE remote; FALSE local
**
** RETURNS:    None
**
** NOTE:       
*****************************************************************************
*/
void rtcpProcessSR(rtcpstats_t *rtcpstats, rtcppacket_t *rtcpbuf, BOOL bIncoming);

#if defined(__cplusplus)
}
#endif

#endif /* #ifndef _RTCPPRIVATE_H_ */
