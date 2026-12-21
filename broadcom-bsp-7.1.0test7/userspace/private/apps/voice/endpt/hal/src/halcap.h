/***************************************************************************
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
****************************************************************************/
#ifndef _HALCAP_H
#define _HALCAP_H

#define HALCAP_NETWORK_INTF         "br0"
#define HALCAP_NETWORK_PORT         8110

/* Halcap network commands */
#define HC_CMD_START                0
#define HC_CMD_STOP                 1
#define HC_CMD_LINE_STATUS          2

/* Halcap network command ops */
#define HC_OP_EGRESS                0
#define HC_OP_INGRESS               1
#define HC_OP_DSP_EGRESS            2
#define HC_OP_DSP_INGRESS           3

/* Halcap network messages */
#define HC_MSG_ACK                  0
#define HC_MSG_DATA                 1
#define HC_MSG_STATUS               2
#define HC_MSG_LOG                  3

/* Masks */
#define HC_EGRESS_MASK              (1 << HC_OP_EGRESS)
#define HC_INGRESS_MASK             (1 << HC_OP_INGRESS)
#define HC_DSP_EGRESS_MASK          (DSPCAP_SUPPORT << HC_OP_DSP_EGRESS)
#define HC_DSP_INGRESS_MASK         (DSPCAP_SUPPORT << HC_OP_DSP_INGRESS)


#define _pack   __attribute__((__packed__))
struct _pack halcap_cmd
{
   unsigned char cmd;
   unsigned char line;
   unsigned char op;
   unsigned char op2;
};

struct _pack halcap_msg
{
   unsigned char  msg;
   unsigned char  line;
   unsigned short length;
   unsigned char  op;
};

struct _pack halcap_status
{
   unsigned int  dirs_supported;
   unsigned int  dirs_enabled;
   unsigned char rate_khz;
   unsigned char big_endian;
};

struct _pack halcap_time
{
   int tv_sec;
   int tv_usec;
};

#endif /* _HALCAP_H */
