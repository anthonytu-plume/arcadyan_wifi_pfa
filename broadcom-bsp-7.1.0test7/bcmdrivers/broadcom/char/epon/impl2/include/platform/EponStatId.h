/*
 *  Copyright 2011, Broadcom Corporation
 *
 * <:copyright-BRCM:2011:proprietary:standard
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
 */

#ifndef Epon_Stat_Id_h
#define Epon_Stat_Id_h

// EPON Link statistics ID
typedef enum
{
    // Downstream link stats
    EponDnTotalBytesRx,
    EponDnFcsErrors,
    EponDnOamFramesRx,
    EponDnGateFramesRx,
    EponDn64ByteFramesRx,
    EponDn65to127ByteFramesRx,
    EponDn128to255ByteFramesRx,
    EponDn256to511ByteFramesRx,
    EponDn512to1023ByteFramesRx,
    EponDn1024to1518ByteFramesRx,
    EponDn1518PlusByteFramesRx,
#if !defined(EPON_1G_ONLY)
    EponDn2048to4095ByteFramesRx,
    EponDn4096to9216ByteFramesRx,
    EponDn9216PlusByteFramesRx,
#endif
    EponDnOversizedFramesRx,
    EponDnBroadcastFramesRx,
    EponDnMulticastFramesRx,
    EponDnUnicastFramesRx,
    EponDnUndersizedFramesRx,
    EponDnOamBytesRx,
    EponDnRegisterFramesRx,

    // Upstream link stats
    EponUpTotalBytesTx,
#if defined(EPON_1G_ONLY)
    EponUpReserved,
#endif
    EponUpOamFramesTx,
    EponUpReportFramesTx,
    EponUp64ByteFramesTx,
    EponUp65To127ByteFramesTx,
    EponUp128To255ByteFramesTx,
    EponUp256To511ByteFramesTx,
    EponUp512To1023ByteFramesTx,
    EponUp1024To1518ByteFramesTx,
    EponUp1518PlusByteFramesTx,
#if !defined(EPON_1G_ONLY)
    EponUp2048to4095ByteFramesTx,
    EponUp4096to9216ByteFramesTx,
    EponUp9216PlusByteFramesTx,
#endif
    EponUpOamBytesTx,
    EponUpBroadcastFramesTx,
    EponUpMulticastFramesTx,
    EponUpUnicastFramesTx,

    // special, counted by software
    EponLinkMPCPRegReq,
    EponLinkMPCPRegAck,

    // for l2cp, counted by software
    EponDnL2cpFramesRx,
    EponDnL2cpOctetsRx,
    EponDnL2cpFramesDiscarded,
    EponDnL2cpOctetsDiscarded,
    EponDnL2ErrorsRx,
    EponUpL2cpFramesTx,
    EponUpL2cpOctetsTx,
    EponUpL2ErrorsTx,

    EponStatLineCodeErr, // read from xif&xpcs40
    EponStatErrFrames,   // accumulation of all Rx link Fcs error
    EponLinkHwStatCount,
    EponLinkStatNotSupport = 0xFF
} EponLinkStatId;

#define FirstLinkStat EponDnTotalBytesRx
#define LastLinkStat EponLinkHwStatCount

#endif
