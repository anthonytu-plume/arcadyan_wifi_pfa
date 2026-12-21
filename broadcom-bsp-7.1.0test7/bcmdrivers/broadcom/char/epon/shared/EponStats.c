/*
 *  Copyright 2011, Broadcom Corporation
 *
 * <:copyright-BRCM:2011:proprietary:epon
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

////////////////////////////////////////////////////////////////////////////////
/// \file Stats.c
/// \brief General Statistics support
///
/// This file contains the routines needed to handle statistics gathering
/// and retrieval
///
////////////////////////////////////////////////////////////////////////////////
#include <linux/string.h>
#include "bcm_epon_cfg.h"
#include "Teknovus.h"
#include "PonConfigDb.h"
#include "EponStats.h"
#include "EponUser.h"
#include "OntmMpcp.h"
#include <rdpa_api.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/netfilter.h>
#include <linux/netfilter_bridge.h>
#include "bcmnet.h"

////////////////////////////////////////////////////////////////////////////////
/// Macro definition
////////////////////////////////////////////////////////////////////////////////
#define GetU32Stat(stat) ((stat)&0xffffffffUL)
#define L2CP_STATS_DEBUG 0
#define MAX_HOOK_DEVICES (MAX_SYS_ETH_PORT + 1)

////////////////////////////////////////////////////////////////////////////////
/// Typedef enum definition
////////////////////////////////////////////////////////////////////////////////
// possible states of state collection
typedef enum
{
    // Link RX are bidirectional link downstream stats
    StatGatherLinkRx1,
    StatGatherLinkRx2,
    // Link TX are bidirectional link upstream stats
    StatGatherLinkTx1,
    StatGatherLinkTx2,
    // Lif
    StatGatherLif,
#ifdef CONFIG_EPON_10G_SUPPORT
    // Xif,Xpcs32,Xpcs40
    StatGatherXif,
    StatGatherXpcs32,
    StatGatherXpcs40,
#endif
    NumStatGatherStates
} StatGatherState;

////////////////////////////////////////////////////////////////////////////////
/// Typedef struct definition
////////////////////////////////////////////////////////////////////////////////

/// statistic ehternet bound
typedef struct
{
    U8 first;
    U8 last;
    U8 comp;
} PACK StatsEthBound;

typedef struct
{
    int ifindex;
} PACK HookDevice;

typedef struct
{
    int valid;
    char portName[IFNAMSIZ];
} PACK RealUniPortInfo;

// L2CP statistics for PON and Ether ports
int realUniPortNum = 0;
RealUniPortInfo realUniPort[MAX_SYS_ETH_PORT] = {};
L2cpStats statsPortL2cpStats[MAX_SYS_ETH_PORT] = {};
HookDevice hookDevice[MAX_HOOK_DEVICES] = {};
U8 hookRegistered = FALSE;

extern rdpa_epon_mode oam_mode;
extern bdmf_object_handle *rdpa_port_obj;

////////////////////////////////////////////////////////////////////////////////
/// Constant definition
////////////////////////////////////////////////////////////////////////////////

const U8 CODE statGatherPollCtrl[NumStatGatherStates] =
{
    TkOnuNumTotalLlids,    // StatGatherLinkRx1
    TkOnuNumTotalLlids,    // StatGatherLinkRx2
    TkOnuNumTxLlids,       // StatGatherLinkTx1
    TkOnuNumTxLlids,       // StatGatherLinkTx2
#ifdef CONFIG_EPON_10G_SUPPORT
    1,                     // StatGatherLif
    1,                     // StatGatherXif
    1,                     // StatGatherXpcs32
#endif
    1                      // StatGatherLif  or  StatGatherXpcs40
};

////////////////////////////////////////////////////////////////////////////////
/// Constant definition
////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
/// hwStatIdMap - StatId to Epon, Llid(rx/tx-direction) stat mapping
///
/// Notice:
/// Some of case need special process, for example, Frames Receive and Frames
/// Transmit Which is the sum of Unicast Frames, Broadcast Frames and Multicast
/// Frames.
///
////////////////////////////////////////////////////////////////////////////////
const HwStatIdMap hwStatIdMap[] =
{
    // Rx stats
    [StatIdBytesRx]                   = {EponDnTotalBytesRx,            EponDnTotalBytesRx,            EponDnTotalBytesRx,            StatIdBytesRxStr,            			1},
    [StatIdTotalFramesRx]             = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTotalFramesRxStr,        		1}, // Special Process for Epon
    [StatIdUnicastFramesRx]           = {EponDnUnicastFramesRx,         EponDnUnicastFramesRx,         EponDnUnicastFramesRx,         StatIdUnicastFramesRxStr,        		1},
    [StatIdMcastFramesRx]             = {EponDnMulticastFramesRx,       EponDnMulticastFramesRx,       EponDnMulticastFramesRx,       StatIdMcastFramesRxStr,        		1},
    [StatIdBcastFramesRx]             = {EponDnBroadcastFramesRx,       EponDnBroadcastFramesRx,       EponDnBroadcastFramesRx,       StatIdBcastFramesRxStr,        		1},
    [StatIdFcsErr]                    = {EponDnFcsErrors,               EponDnFcsErrors,               EponDnFcsErrors,               StatIdFcsErrStr,          			1},
    [StatIdCrc8Err]                   = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdCrc8ErrStr,         			1},
    [StatIdLineCodeErr]               = {EponStatLineCodeErr,           EponLinkStatNotSupport,        EponStatLineCodeErr,           StatIdLineCodeErrStr,     			1},
    [StatIdFrameTooShort]             = {EponDnUndersizedFramesRx,      EponDnUndersizedFramesRx,      EponDnUndersizedFramesRx,      StatIdFrameTooShortStr,     			1},
    [StatIdFrameTooLong]              = {EponDnOversizedFramesRx,       EponDnOversizedFramesRx,       EponDnOversizedFramesRx,       StatIdFrameTooLongStr,      			1},
    [StatIdInRangeLenErr]             = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdInRangeLenErrStr,   			1},
    [StatIdOutRangeLenErr]            = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdOutRangeLenErrStr,  			1},
    [StatIdAlignErr]                  = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdAlignErrStr,        			1},
    [StatIdRx64Bytes]                 = {EponDn64ByteFramesRx,          EponDn64ByteFramesRx,          EponDn64ByteFramesRx,          StatIdRx64BytesStr,              		1},
    [StatIdRx65_127Bytes]             = {EponDn65to127ByteFramesRx,     EponDn65to127ByteFramesRx,     EponDn65to127ByteFramesRx,     StatIdRx65_127BytesStr,          		1},
    [StatIdRx128_255Bytes]            = {EponDn128to255ByteFramesRx,    EponDn128to255ByteFramesRx,    EponDn128to255ByteFramesRx,    StatIdRx128_255BytesStr,         		1},
    [StatIdRx256_511Bytes]            = {EponDn256to511ByteFramesRx,    EponDn256to511ByteFramesRx,    EponDn256to511ByteFramesRx,    StatIdRx256_511BytesStr,         		1},
    [StatIdRx512_1023Bytes]           = {EponDn512to1023ByteFramesRx,   EponDn512to1023ByteFramesRx,   EponDn512to1023ByteFramesRx,   StatIdRx512_1023BytesStr,        		1},
    [StatIdRx1024_1518Bytes]          = {EponDn1024to1518ByteFramesRx,  EponDn1024to1518ByteFramesRx,  EponDn1024to1518ByteFramesRx,  StatIdRx1024_1518BytesStr,       		1},
    [StatIdRx1519PlusBytes]           = {EponDn1518PlusByteFramesRx,    EponDn1518PlusByteFramesRx,    EponDn1518PlusByteFramesRx,    StatIdRx1519PlusBytesStr,       		1},
#if defined(EPON_1G_ONLY)
    [StatIdRx2048_4095Bytes]          = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdRx2048_4095BytesStr,       		1},
    [StatIdRx4096_9216Bytes]          = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdRx4096_9216BytesStr,       		1},
    [StatIdRx9216PlusBytes]           = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdRx9216PlusBytesStr,           	1},
#else
    [StatIdRx2048_4095Bytes]          = {EponDn2048to4095ByteFramesRx,  EponDn2048to4095ByteFramesRx,  EponDn2048to4095ByteFramesRx,  StatIdRx2048_4095BytesStr,       		1},
    [StatIdRx4096_9216Bytes]          = {EponDn4096to9216ByteFramesRx,  EponDn4096to9216ByteFramesRx,  EponDn4096to9216ByteFramesRx,  StatIdRx4096_9216BytesStr,       		1},
    [StatIdRx9216PlusBytes]           = {EponDn9216PlusByteFramesRx,    EponDn9216PlusByteFramesRx,    EponDn9216PlusByteFramesRx,    StatIdRx9216PlusBytesStr,           	1},
#endif
    [StatIdRxFramesDropped]           = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdRxFramesDroppedStr,         	1},
    [StatIdRxBytesDropped]            = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdRxBytesDroppedStr,        		1},
    [StatIdRxBytesDelayed]            = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdRxBytesDelayedStr,       		1},
    [StatIdRxMaxDelay]                = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdRxMaxDelayStr,        			1},
    [StatIdRxDelayThresh]             = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdRxDelayThreshStr,     			1},
    [StatIdRxPauseFrames]             = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdRxPauseFramesStr,        		1},
    [StatIdRxControlFrames]           = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdRxControlFramesStr,         	1},
    [StatIdErrFrames]                 = {EponStatErrFrames,             EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdErrFramesStr,          			1},
    [StatIdErrFramePeriods]           = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdErrFramePeriodsStr,    			1},
    [StatIdErrFrameSummary]           = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdErrFrameSummaryStr,   			1},
    [StatIdMpcpRxMacCtrlFrames]       = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdMpcpRxMacCtrlFramesStr,      	1},
    [StatIdMpcpRxGate]                = {EponDnGateFramesRx,            EponDnGateFramesRx,            EponDnGateFramesRx,            StatIdMpcpRxGateStr,         			1},
    [StatIdMpcpRxRegister]            = {EponDnRegisterFramesRx,        EponDnRegisterFramesRx,        EponDnRegisterFramesRx,        StatIdMpcpRxRegisterStr,          	1},
    [StatIdMpcpRxOamFrames]           = {EponDnOamFramesRx,             EponDnOamFramesRx,             EponDnOamFramesRx,             StatIdMpcpRxOamFramesStr,          	1},
    [StatIdMpcpRxOamBytes]            = {EponDnOamBytesRx,              EponDnOamBytesRx,              EponDnOamBytesRx,              StatIdMpcpRxOamBytesStr,        		1},

    // Tx stats
    [StatIdBytesTx]                   = {EponUpTotalBytesTx,            EponUpTotalBytesTx,            EponLinkStatNotSupport,        StatIdBytesTxStr,            			1},
    [StatIdTotalFramesTx]             = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTotalFramesTxStr,        		1}, // Special Process for Epon
    [StatIdUnicastFramesTx]           = {EponUpUnicastFramesTx,         EponUpUnicastFramesTx,         EponLinkStatNotSupport,        StatIdUnicastFramesTxStr,        		1},
    [StatIdMcastFramesTx]             = {EponUpMulticastFramesTx,       EponUpMulticastFramesTx,       EponLinkStatNotSupport,        StatIdMcastFramesTxStr,        		1},
    [StatIdBcastFramesTx]             = {EponUpBroadcastFramesTx,       EponUpBroadcastFramesTx,       EponLinkStatNotSupport,        StatIdBcastFramesTxStr,        		1},
    [StatIdSingleColl]                = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdSingleCollStr,      			1},
    [StatIdMultiColl]                 = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdMultiCollStr,       			1},
    [StatIdLateColl]                  = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdLateCollStr,        			1},
    [StatIdFrAbortXsColl]             = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdFrAbortXsCollStr,   			1},
    [StatIdTx64Bytes]                 = {EponUp64ByteFramesTx,          EponUp64ByteFramesTx,          EponLinkStatNotSupport,        StatIdTx64BytesStr,              		1},
    [StatIdTx65_127Bytes]             = {EponUp65To127ByteFramesTx,     EponUp65To127ByteFramesTx,     EponLinkStatNotSupport,        StatIdTx65_127BytesStr,          		1},
    [StatIdTx128_255Bytes]            = {EponUp128To255ByteFramesTx,    EponUp128To255ByteFramesTx,    EponLinkStatNotSupport,        StatIdTx128_255BytesStr,         		1},
    [StatIdTx256_511Bytes]            = {EponUp256To511ByteFramesTx,    EponUp256To511ByteFramesTx,    EponLinkStatNotSupport,        StatIdTx256_511BytesStr,         		1},
    [StatIdTx512_1023Bytes]           = {EponUp512To1023ByteFramesTx,   EponUp512To1023ByteFramesTx,   EponLinkStatNotSupport,        StatIdTx512_1023BytesStr,        		1},
    [StatIdTx1024_1518Bytes]          = {EponUp1024To1518ByteFramesTx,  EponUp1024To1518ByteFramesTx,  EponLinkStatNotSupport,        StatIdTx1024_1518BytesStr,       		1},
    [StatIdTx1519PlusBytes]           = {EponUp1518PlusByteFramesTx,    EponUp1518PlusByteFramesTx,    EponLinkStatNotSupport,        StatIdTx1519PlusBytesStr,       		1},
#if defined(EPON_1G_ONLY)
    [StatIdTx2048_4095Bytes]          = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTx2048_4095BytesStr,       		1},
    [StatIdTx4096_9216Bytes]          = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTx4096_9216BytesStr,       		1},
    [StatIdTx9216PlusBytes]           = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTx9216PlusBytesStr,           	1},
#else
    [StatIdTx2048_4095Bytes]          = {EponUp2048to4095ByteFramesTx,  EponUp2048to4095ByteFramesTx,  EponLinkStatNotSupport,        StatIdTx2048_4095BytesStr,       		1},
    [StatIdTx4096_9216Bytes]          = {EponUp4096to9216ByteFramesTx,  EponUp4096to9216ByteFramesTx,  EponLinkStatNotSupport,        StatIdTx4096_9216BytesStr,       		1},
    [StatIdTx9216PlusBytes]           = {EponUp9216PlusByteFramesTx,    EponUp9216PlusByteFramesTx,    EponLinkStatNotSupport,        StatIdTx9216PlusBytesStr,           	1},
#endif
    [StatIdTxFramesDropped]           = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTxFramesDroppedStr,         	1},
    [StatIdTxBytesDropped]            = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTxBytesDroppedStr,        		1},
    [StatIdTxBytesDelayed]            = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTxBytesDelayedStr,       		1},
    [StatIdTxMaxDelay]                = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTxMaxDelayStr,        			1},
    [StatIdTxDelayThresh]             = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTxDelayThreshStr,     			1},
    [StatIdTxUpUnusedBytes]           = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTxUpUnusedBytesStr,     		1},
    [StatIdTxPauseFrames]             = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTxPauseFramesStr,        		1},
    [StatIdTxControlFrames]           = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTxControlFramesStr,         	1},
    [StatIdTxDeferredFrames]          = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTxDeferredFramesStr,        	1},
    [StatIdTxExcessiveDeferralFrames] = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdTxExcessiveDeferralFramesStr,	1},

    [StatIdMpcpTxMacCtrlFrames]       = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdMpcpTxMacCtrlFramesStr,      	1},
    [StatIdMpcpTxRegAck]              = {EponLinkMPCPRegAck,            EponLinkMPCPRegAck,            EponLinkStatNotSupport,        StatIdMpcpTxRegAckStr,          		1},
    [StatIdMpcpTxRegRequest]          = {EponLinkMPCPRegReq,            EponLinkMPCPRegReq,            EponLinkStatNotSupport,        StatIdMpcpTxRegRequestStr,          	1},
    [StatIdMpcpTxReport]              = {EponUpReportFramesTx,          EponUpReportFramesTx,          EponLinkStatNotSupport,        StatIdMpcpTxReportStr,       			1},
    [StatIdMpcpTxOamFrames]           = {EponUpOamFramesTx,             EponUpOamFramesTx,             EponLinkStatNotSupport,        StatIdMpcpTxOamFramesStr,          	1},
    [StatIdMpcpTxOamBytes]            = {EponUpOamBytesTx,              EponUpOamBytesTx,              EponLinkStatNotSupport,        StatIdMpcpTxOamBytesStr,        		1},

    [StatIdL2cpFramesRx]              = {EponDnL2cpFramesRx,            EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdL2cpFramesRxStr,         		1},
    [StatIdL2cpOctetsRx]              = {EponDnL2cpOctetsRx,            EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdL2cpOctetsRxStr,      			1},
    [StatIdL2cpFramesTx]              = {EponUpL2cpFramesTx,            EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdL2cpFramesTxStr,         		1},
    [StatIdL2cpOctetsTx]              = {EponUpL2cpOctetsTx,            EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdL2cpOctetsTxStr,      			1},
    [StatIdL2cpFramesDiscarded]       = {EponDnL2cpFramesDiscarded,     EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdL2cpFramesDiscardedStr,    		1},
    [StatIdL2cpOctetsDiscarded]       = {EponDnL2cpOctetsDiscarded,     EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdL2cpOctetsDiscardedStr, 		1},
    [StatIdL2ErrorsTx]                = {EponUpL2ErrorsTx,              EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdL2ErrorsTxStr,         			1},
    [StatIdL2ErrorsRx]                = {EponDnL2ErrorsRx,              EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdL2ErrorsRxStr,         			1},

    [StatIdEponIfRxFecCorrBlocks]     = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfRxFecCorrBlocksStr,    	1},
    [StatIdEponIfRxFecUnCorrBlocks]   = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfRxFecUnCorrBlocksStr,  	1},
    [StatIdEponIfRxGoodFrames]        = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfRxGoodFramesStr,         	1},
    [StatIdEponIfRxErroredFrames]     = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfRxErroredFramesStr,       1},
    [StatIdEponIfRx64b66bErr]         = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfRx64b66bErrStr,       	1},
    [StatIdEponIfRxFrms]              = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfRxFrmsStr,             	1},
    [StatIdEponIfRxCwErr]             = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfRxCwErrStr,           	1},
    [StatIdEponIfRxSecAbortFrames]    = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfRxSecAbortFramesStr,     	1},
    [StatIdEponIfTxDataFrames]        = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfTxDataFramesStr,         	1},
    [StatIdEponIfTxMpcpFrames]        = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfTxMpcpFramesStr,         	1},
    [StatIdEponIfTxOamFrames]         = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfTxOamFramesStr,          	1},
    [StatIdEponIfTxOverSizeFrames]    = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfTxOverSizeFramesStr,     	1},
    [StatIdEponIfRxFecFrames]         = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfRxFecFramesStr,          	1},
    [StatIdEponIfRxNonFecFrames]      = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfRxNonFecFramesStr,       	1},
    [StatIdEponIfRxFecNoErrBlocks]    = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfRxFecNoErrBlocksStr,   	1},
    [StatIdEponIfTxFrames]            = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfTxFramesStr,             	1},
    [StatIdEponIfTxNonFecFrames]      = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfTxNonFecFramesStr,       	1},
    [StatIdEponIfTxFecFrames]         = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfTxFecFramesStr,          	1},
    [StatIdEponIfRxFecCorrBytes]      = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfRxFecCorrBytesStr,       	1},
    [StatIdEponIfRxFecBytes]          = {EponLinkStatNotSupport,        EponLinkStatNotSupport,        EponLinkStatNotSupport,        StatIdEponIfRxFecBytesStr,          	1}
};

const SwStatIdMap CODE swStatIdMap[] =
{
    [SwStatIdTxBytesDropped]  = {StatIdTxBytesDropped,  1},
    [SwStatIdTxFramesDropped] = {StatIdTxFramesDropped, 1},
    [SwStatIdTxTotalFrames]   = {StatIdTotalFramesTx,   1},
    [SwStatIdRxBytesDropped]  = {StatIdRxBytesDropped,  1},
    [SwStatIdRxFramesDropped] = {StatIdRxFramesDropped, 1},
    [SwStatIdRxTotalFrames]   = {StatIdTotalFramesRx,   1}
};

////////////////////////////////////////////////////////////////////////////////
/// Stats Buffer Definition
////////////////////////////////////////////////////////////////////////////////

// The Epon stats uses the sum of all Link stats.
// ----------------------------------------------------------
// |        (1)         |       (2)     |       (3)         |
// ----------------------------------------------------------
// The Epon stats table is most same as Link stats table. For Block 1 is records
// the sum of Bidirectional Link stats Plus the sum of Receive only stats.
// Block 2 is leave empty. Block 3 is the sum of Tx Link stats
U64 BULK statsPon[EponLinkHwStatCount];
U64 BULK statsLif[LifStatCount];
#ifdef CONFIG_EPON_10G_SUPPORT
U64 BULK statsXif[XifStatCount];
U64 BULK statsXpcs32[Xpcs32RxStatCount];
U64 BULK statsXpcs40[Xpcs40RxStatCount];
#endif

// Although we have 32 Links,  we use this table(16 * EponLinkHwStatCount) to
// save all the Link stats.
// This design is smart enough to save the code space and cut down the code
// difficulty.
// ----------------------------------------------------------
// |        (1)         |       (2)     |       (3)         |
// ----------------------------------------------------------
// Block 1 records the 16 bidirectional Rx stats, Block 2 records the 16 Receive
// only Stats. Block 3 records the 16 bidirectional Tx stats. So the dimension
// of 16 * EponLinkHwStatCount is enough to save all the 32 Links
U64 BULK statsLink[TkOnuNumTotalLlids][EponLinkHwStatCount];

// For Link stats, it don't support Total Frames receive and transmit stats, we
// caculate this stats by software and use this array to store the stats.
U64 BULK statsLinkSwStats[TkOnuNumTotalLlids][SwStatIdNum];

// For Epon/Port stats, it don't support Total Frames receive and transmit
// stats, we caculate this stats by software and use this array to store the
// stats. For port Frame stats EPON will be port = 0, UNI ports will be
// port =  index + 1
U64 BULK statsPortSwStats[1][SwStatIdNum];

////////////////////////////////////////////////////////////////////////////////
/// Stats Poll Varible Definition
////////////////////////////////////////////////////////////////////////////////

/// current state of stats collection
StatGatherState FAST collectState = StatGatherLinkRx1;
U8 FAST collectInstance = 0;
BOOL FAST statsGatherEnabled = TRUE;

////////////////////////////////////////////////////////////////////////////////
///
/// Collect Stats Section
///
////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////
/// CollectLinkRx:  Store RX statistics for link
///
// Parameters:
/// \param link link to collect
/// \param statStatrt first stat to collect
/// \param statEnd last stat to collect
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void CollectLinkRx(LinkIndex BULK lnk, U8 statStart, U8 statEnd)
{
    U8 FAST stat;
    U64 BULK dbuf;
    // stats collected directly
    // downstream

    if (!IsLinkRegistered(lnk))
        return;

    for (stat = statStart; stat <= statEnd; ++stat)
    {
        EponReadLinkStat(lnk, (EponLinkStatId)stat, &dbuf, FALSE);
        if ((stat >= EponDnBroadcastFramesRx) && (stat <= EponDnUnicastFramesRx))
        {
            U64AddEqU64(&statsLinkSwStats[lnk][SwStatIdRxTotalFrames], &dbuf);
            U64AddEqU64(&statsPortSwStats[0][SwStatIdRxTotalFrames], &dbuf);
        }
        U64AddEqU64(&statsLink[lnk][stat], &dbuf);
        U64AddEqU64(&statsPon[stat], &dbuf);
        if (stat == EponDnFcsErrors)
        {
            U64AddEqU64(&statsPon[EponStatErrFrames], &dbuf);
        }
    }
} // CollectLinkRx

////////////////////////////////////////////////////////////////////////////////
/// CollectLinkTx:  Store TX statistics for link
///
// Parameters:
/// \param link link to collect
/// \param statStatrt first stat to collect
/// \param statEnd last stat to collect
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void CollectLinkTx(LinkIndex BULK lnk, U8 statStart, U8 statEnd)
{
    U8 FAST stat;
    U64 BULK dbuf;
    // stats collected directly
    // upstream

    if (!IsLinkRegistered(lnk))
        return;

    for (stat = statStart; stat <= statEnd; ++stat)
    {
        EponReadLinkStat(lnk, (EponLinkStatId)stat, &dbuf, FALSE);
        if ((stat >= EponUpBroadcastFramesTx) && (stat <= EponUpUnicastFramesTx))
        {
            U64AddEqU64(&statsLinkSwStats[lnk][SwStatIdTxTotalFrames], &dbuf);
            U64AddEqU64(&statsPortSwStats[0][SwStatIdTxTotalFrames], &dbuf);
        }
        U64AddEqU64(&statsLink[lnk][stat], &dbuf);
        U64AddEqU64(&statsPon[stat], &dbuf);
    }
} // CollectLinkTx

////////////////////////////////////////////////////////////////////////////////
/// CollectLif:  Store statistics for Wan port
///
// Parameters:
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void CollectWanStats(void)
{
    rdpa_port_stat_t port_stat;
    int rc;

    bdmf_lock();

    rc = rdpa_port_stat_get(*rdpa_port_obj, &port_stat);
    if (rc)
        goto unlock_exit;

    U64AddEqU32(&statsPortSwStats[0][SwStatIdRxFramesDropped],
                calcStatDelta(statsPortSwStats[0][SwStatIdRxFramesDropped], port_stat.rx_discard_1));
    U64AddEqU32(&statsPortSwStats[0][SwStatIdTxFramesDropped],
                calcStatDelta(statsPortSwStats[0][SwStatIdTxFramesDropped], port_stat.tx_discard));

unlock_exit:
    bdmf_unlock();
} // CollectLinkRxOnly

////////////////////////////////////////////////////////////////////////////////
/// CollectLif:  Store statistics for Lif
///
// Parameters:
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void CollectLif(void)
{
    LifStatId lifStat;
    for (lifStat = LifStatFirst; lifStat < LifStatCount; ++lifStat)
    {
        U64AddEqU32(&statsLif[lifStat], LifReadStat(lifStat));
    }
} // CollectLinkRxOnly

#ifdef CONFIG_EPON_10G_SUPPORT
////////////////////////////////////////////////////////////////////////////////
/// CollectXif:  Store statistics for Xif
///
// Parameters:
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void CollectXif(void)
{
    XifStatId xifStat;
    U32 stats = 0;
    for (xifStat = XifStatFirst; xifStat < XifStatCount; ++xifStat)
    {
        stats = XifReadStat(xifStat);
        U64AddEqU32(&statsXif[xifStat], stats);
        if ((xifStat == XifCodewordErrorRx) || (xifStat == XifCrc8ErrorRx))
        {
            U64AddEqU32(&statsPon[EponStatLineCodeErr], stats);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
/// CollectXpcs32:  Store statistics for Xpcs32
///
// Parameters:
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void CollectXpcs32(void)
{
    Xpcs32RxStatId xpcs32Stat;
    for (xpcs32Stat = Xpcs32RxStatFirst; xpcs32Stat < Xpcs32RxStatCount; ++xpcs32Stat)
    {
        U64AddEqU32(&statsXpcs32[xpcs32Stat], XifXpcsRead32Stat(xpcs32Stat));
    }
}

////////////////////////////////////////////////////////////////////////////////
/// CollectXpcs40:  Store statistics for Xpcs40
///
// Parameters:
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void CollectXpcs40(void)
{
    Xpcs40RxStatId xpcs40Stat;
    U64 BULK dbuf;
    for (xpcs40Stat = Xpcs40RxStatFirst; xpcs40Stat < Xpcs40RxStatCount; ++xpcs40Stat)
    {
        dbuf = XifXpcsRead40Stat(xpcs40Stat);
        U64AddEqU64(&statsXpcs40[xpcs40Stat], &dbuf);
        U64AddEqU64(&statsPon[EponStatLineCodeErr], &dbuf);
    }
}
#endif

////////////////////////////////////////////////////////////////////////////////
/// StatsGather:  gather stats
///
/// This function gather the ONU stats including Epon, Uni, Llid and Fifo.
/// The Epon stats use the sum of all the Llid stats. The Uni stats use Xmc
/// stats for 10G Uni port, use Gmc stats for 1G Uni port and use Emc stats for
/// 100M Uni port. The Llid stats including 16 bidirectional Llids and 16
/// receive only Llids. The Fifo stats including Processor, Epon and Uni Fifo
/// stats.
///
// Parameters:
/// \param None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void StatsGather(void)
{
    U8 FAST i;
    for (i = 0; i < 5; i++)
    {
        switch (collectState)
        {
        case StatGatherLinkRx1:
            CollectLinkRx(collectInstance, EponDnTotalBytesRx, EponDn512to1023ByteFramesRx);
            break;
        case StatGatherLinkRx2:
            CollectLinkRx(collectInstance, EponDn1024to1518ByteFramesRx, EponDnRegisterFramesRx);
            break;
        case StatGatherLinkTx1:
            CollectLinkTx(collectInstance, EponUpTotalBytesTx, EponUp128To255ByteFramesTx);
            break;
        case StatGatherLinkTx2:
            CollectLinkTx(collectInstance, EponUp256To511ByteFramesTx, EponUpUnicastFramesTx);
            break;

        case StatGatherLif:
            CollectWanStats();
            CollectLif();
            break;

#ifdef CONFIG_EPON_10G_SUPPORT
        case StatGatherXif:
            CollectXif();
            break;

        case StatGatherXpcs32:
            CollectXpcs32();
            break;

        case StatGatherXpcs40:
            CollectXpcs40();
            break;
#endif
        default:
            break;
        }

        // Cycle through instances and states
        if (++collectInstance >= statGatherPollCtrl[collectState])
        {
            collectInstance = 0;
            collectState++;
            if (collectState >= NumStatGatherStates)
            {
                collectState = StatGatherLinkRx1;
            }
        }
    }
} // StatsGather

////////////////////////////////////////////////////////////////////////////////
/// StatsGetSwStatId:  get the software calculated statistic id for the statId
///
// Parameters:
/// \param statId The statId to get
///
/// \return
/// SwStatId when found, SwStatIdNum otherwise
////////////////////////////////////////////////////////////////////////////////
// extern
SwStatId StatsGetSwStatId(StatId statId)
{
    SwStatId swStatId;
    for (swStatId = 0; swStatId < SwStatIdNum; swStatId++)
    {
        if (swStatIdMap[swStatId].statId == statId)
        {
            break;
        }
    }
    return swStatId;
} // StatsGetSwStatId

////////////////////////////////////////////////////////////////////////////////
/// StatsPoll:  Statistics Polling Routine
///
// Parameters:
/// \param  None
///
/// \return
/// none
////////////////////////////////////////////////////////////////////////////////
// extern
static void StatsPoll(EponTimerModuleId moduleId)
{
    if (statsGatherEnabled)
    {
        StatsGather();
    }
} // StatsPoll

////////////////////////////////////////////////////////////////////////////////
/// StatsGetEpon:  Get Epon port stat
///
// Parameters:
/// \param stat    id
/// \param dptr    pointer to the stat value
///
/// \return
/// TRUE if stat is supported, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL StatsGetEpon(StatId id, U64 BULK *dst)

{
    EponLinkStatId FAST stat;

    if (id >= StatIdNumStats)
        return FALSE;

    stat = hwStatIdMap[id].eponStat;

    if (stat != EponLinkStatNotSupport)
    {
        memcpy(dst, &statsPon[stat], sizeof(U64));

        if (id == StatIdTx1519PlusBytes && stat == EponUp1518PlusByteFramesTx)
        {
#if !defined(EPON_1G_ONLY)
            U64AddEqU64(dst, &statsPon[EponUp2048to4095ByteFramesTx]);
            U64AddEqU64(dst, &statsPon[EponUp4096to9216ByteFramesTx]);
            U64AddEqU64(dst, &statsPon[EponUp9216PlusByteFramesTx]);
#endif
        }
        else if (id == StatIdRx1519PlusBytes && stat == EponDn1518PlusByteFramesRx)
        {
#if !defined(EPON_1G_ONLY)
            U64AddEqU64(dst, &statsPon[EponDn2048to4095ByteFramesRx]);
            U64AddEqU64(dst, &statsPon[EponDn4096to9216ByteFramesRx]);
            U64AddEqU64(dst, &statsPon[EponDn9216PlusByteFramesRx]);
#endif
        }
    }
    else
    {
        SwStatId FAST swStatId = StatsGetSwStatId(id);
        if (swStatId != SwStatIdNum)
        {
            memcpy(dst, &statsPortSwStats[0][swStatId], sizeof(U64));
        }
        else
        {
            return FALSE;
        }
    }
    return TRUE;
} // StatsGetEpon

////////////////////////////////////////////////////////////////////////////////
/// StatsGetLink:  Get epon link stat
///
// Parameters:
/// \param lnk     link index
/// \param stat    id
/// \param dptr    pointer to the stat value
///
/// \return
/// TRUE if stat is supported, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL StatsGetLink(LinkIndex link, StatId id, U64 BULK *dst)
{
    EponLinkStatId FAST stat;

    if (id >= StatIdNumStats)
        return FALSE;

    if (link < TkOnuNumBiDirLlids)
        stat = hwStatIdMap[id].biDirLlidStat;
    else if (link >= TkOnuFirstRxOnlyLlid && link < (TkOnuFirstRxOnlyLlid + TkOnuNumRxOnlyLlids))
        stat = hwStatIdMap[id].rxOnlyLlidStat;
    else
        return FALSE;

    if (stat != EponLinkStatNotSupport)
    {
        memcpy(dst, &statsLink[link][stat], sizeof(U64));

        if (id == StatIdTx1519PlusBytes && stat == EponUp1518PlusByteFramesTx)
        {
#if !defined(EPON_1G_ONLY)
            U64AddEqU64(dst, &statsLink[link][EponUp2048to4095ByteFramesTx]);
            U64AddEqU64(dst, &statsLink[link][EponUp4096to9216ByteFramesTx]);
            U64AddEqU64(dst, &statsLink[link][EponUp9216PlusByteFramesTx]);
#endif
        }
        else if (id == StatIdRx1519PlusBytes && stat == EponDn1518PlusByteFramesRx)
        {
#if !defined(EPON_1G_ONLY)
            U64AddEqU64(dst, &statsLink[link][EponDn2048to4095ByteFramesRx]);
            U64AddEqU64(dst, &statsLink[link][EponDn4096to9216ByteFramesRx]);
            U64AddEqU64(dst, &statsLink[link][EponDn9216PlusByteFramesRx]);
#endif
        }
    }
    else
    {
        SwStatId FAST swStatId = StatsGetSwStatId(id);
        if (swStatId != SwStatIdNum)
        {
            memcpy(dst, &statsLinkSwStats[link][swStatId], sizeof(U64));
        }
        else
        {
            return FALSE;
        }
    }
    return TRUE;
} // StatsGetLink

////////////////////////////////////////////////////////////////////////////////
/// StatsGetLif:  Get lif stat
///
// Parameters:
/// \param lnk     link index
/// \param stat    id
/// \param dptr    pointer to the stat value
///
/// \return
/// TRUE if stat is supported, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL StatsGetLif(StatId id, U64 BULK *dst)
{
    LifStatId FAST stat = LifStatCount;
    switch (id)
    {
    case StatIdCrc8Err:
        stat = LifRxCrc8ErrorsFrames;
        break;
    case StatIdFrameTooShort:
        stat = LifRxUndersizedFrames;
        break;
    case StatIdFrameTooLong:
        stat = LifRxOversizeFrames;
        break;
    case StatIdEponIfRxFecCorrBlocks:
        stat = LifRxFecCorrBlocks;
        break;
    case StatIdEponIfRxFecUnCorrBlocks:
        stat = LifRxFecUnCorrBlocks;
        break;
    case StatIdEponIfRxGoodFrames:
        stat = LifRxGoodFrames;
        break;
    case StatIdEponIfRxErroredFrames:
        stat = LifRxErroredFrames;
        break;
    case StatIdEponIfRxFecFrames:
        stat = LifRxFecFrames;
        break;
    case StatIdEponIfRxNonFecFrames:
        stat = LifRxNonFecFrames;
        break;
    case StatIdEponIfRxFecNoErrBlocks:
        stat = LifRxFecNoErrorBlocks;
        break;
    case StatIdEponIfRxFecCorrBytes:
        stat = LifRxFecErrorBytes;
        break;
    case StatIdEponIfRxFecBytes:
        stat = LifRxFecBytes;
        break;
    case StatIdBytesRx:
        stat = LifRxGoodBytes;
        break;
    case StatIdLineCodeErr:
        stat = LifRxLineCodeErrors;
        break;
    case StatIdEponIfTxFrames:
        stat = LifTxFrames;
        break;
    case StatIdEponIfTxNonFecFrames:
        stat = LifTxNonFecFrames;
        break;
    case StatIdEponIfTxFecFrames:
        stat = LifTxFecFrames;
        break;
    case StatIdEponIfTxMpcpFrames:
        stat = LifTxReportFrames;
        break;
    default:
        break;
    }

    if (stat < LifStatCount)
    {
        memcpy(dst, &statsLif[stat], sizeof(U64));
        return TRUE;
    }
    else
        return FALSE;
} // StatsGetLink

#ifdef CONFIG_EPON_10G_SUPPORT
////////////////////////////////////////////////////////////////////////////////
/// StatsGetXif:  Get xif stat
///
// Parameters:
/// \param lnk     link index
/// \param stat    id
/// \param dptr    pointer to the stat value
///
/// \return
/// TRUE if stat is supported, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
BOOL StatsGetXif(StatId id, U64 BULK *dst)
{
    XifStatId FAST stat = XifStatCount;
    switch (id)
    {
    case StatIdCrc8Err:
        stat = XifCrc8ErrorRx;
        break;
    case StatIdFrameTooShort:
        stat = XifRuntsRx;
        break;
    case StatIdEponIfRxFrms:
        stat = XifFrameRx;
        break;
    case StatIdEponIfRxCwErr:
        stat = XifCodewordErrorRx;
        break;
    case StatIdEponIfRxSecAbortFrames:
        stat = XifXpnSecAbortFrame;
        break;
    case StatIdEponIfTxDataFrames:
        stat = XifXpnDataFrame;
        break;
    case StatIdEponIfTxMpcpFrames:
        stat = XifXpnMpcpFrame;
        break;
    case StatIdEponIfTxOamFrames:
        stat = XifXpnOamFrame;
        break;
    case StatIdEponIfTxOverSizeFrames:
        stat = XifXpnOversizeFrame;
        break;
    case StatIdBytesRx:
        stat = XifBytesRx;
        break;
    default:
        break;
    }

    if (stat < XifStatCount)
    {
        memcpy(dst, &statsXif[stat], sizeof(U64));
        return TRUE;
    }
    else
        return FALSE;
}

////////////////////////////////////////////////////////////////////////////////
/// StatsGetXpcs32:  Get Xpcs32 stat
///
// Parameters:
/// \param lnk     link index
/// \param stat    id
/// \param dptr    pointer to the stat value
///
/// \return
/// TRUE if stat is supported, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
BOOL StatsGetXpcs32(StatId id, U64 BULK *dst)
{
    Xpcs32RxStatId FAST stat = Xpcs32RxStatCount;
    switch (id)
    {
    case StatIdEponIfRxFecUnCorrBlocks:
        stat = Xpcs32RxFecDecFailCnt;
        break;
    case StatIdTotalFramesRx:
        stat = Xpcs32RxFecDecTotalCnt;
        break;
    case StatIdEponIfRx64b66bErr:
        stat = Xpcs32Rx64b66bDecErrCnt;
        break;
    default:
        break;
    }

    if (stat < Xpcs32RxStatCount)
    {
        memcpy(dst, &statsXpcs32[stat], sizeof(U64));
        return TRUE;
    }
    else
        return FALSE;
}

////////////////////////////////////////////////////////////////////////////////
/// StatsGetXpcs40:  Get Xpcs40 stat
///
// Parameters:
/// \param lnk     link index
/// \param stat    id
/// \param dptr    pointer to the stat value
///
/// \return
/// TRUE if stat is supported, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
BOOL StatsGetXpcs40(StatId id, U64 BULK *dst)
{
    Xpcs40RxStatId FAST stat = Xpcs40RxStatCount;
    switch (id)
    {
    case StatIdEponIfRxFecCorrBlocks:
        stat = Xpcs40RxFecDecErrCorCnt;
        break;
    default:
        break;
    }

    if (stat < Xpcs40RxStatCount)
    {
        memcpy(dst, &statsXpcs40[stat], sizeof(U64));
        return TRUE;
    }
    else
        return FALSE;
}
#endif

////////////////////////////////////////////////////////////////////////////////
/// StatsClearLif:  Reset all LIF stats to zero
///
// Parameters:
/// \param None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void StatsClearLif(void)
{
    LifStatId lifStat;

    for (lifStat = LifStatFirst; lifStat < LifStatCount; ++lifStat)
    {
        (void)LifReadStat(lifStat);
    }
    memset(statsLif, 0, sizeof(statsLif));
} // StatsClearLif

#ifdef CONFIG_EPON_10G_SUPPORT
////////////////////////////////////////////////////////////////////////////////
/// StatsClearXif:  Reset all XIF stats to zero
///
// Parameters:
/// \param None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
void StatsClearXif(void)
{
    XifStatId xifStat;

    for (xifStat = XifStatFirst; xifStat < XifStatCount; ++xifStat)
    {
        (void)XifReadStat(xifStat);
    }
    memset(statsXif, 0, sizeof(statsXif));
} // StatsClearXLif

////////////////////////////////////////////////////////////////////////////////
/// StatsClearXpcs32:  Reset all Xpcs32 stats to zero
///
// Parameters:
/// \param None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
void StatsClearXpcs32(void)
{
    Xpcs32RxStatId xpcs32Stat;

    for (xpcs32Stat = Xpcs32RxStatFirst; xpcs32Stat < Xpcs32RxStatCount; ++xpcs32Stat)
    {
        (void)XifXpcsRead32Stat(xpcs32Stat);
    }
    memset(statsXpcs32, 0, sizeof(statsXpcs32));
} // StatsClearXpcs32

////////////////////////////////////////////////////////////////////////////////
/// StatsClearXpcs40:  Reset all Xpcs40 stats to zero
///
// Parameters:
/// \param None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
void StatsClearXpcs40(void)
{
    Xpcs40RxStatId xpcs40Stat;

    for (xpcs40Stat = Xpcs40RxStatFirst; xpcs40Stat < Xpcs40RxStatCount; ++xpcs40Stat)
    {
        (void)XifXpcsRead40Stat(xpcs40Stat);
    }
    memset(statsXpcs40, 0, sizeof(statsXpcs40));
} // StatsClearXpcs40

#endif
////////////////////////////////////////////////////////////////////////////////
/// StatsClearNonLinkStats: Reset all non-link stats to zero
///
/// \param None
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
static void StatsClearNonLinkStats(void)
{
    U8 FAST stat;

    // general EPON stats
    for (stat = 0; stat <= EponUnmappedLlidSmallFrameCount; ++stat)
    {
        (void)EponReadStat(stat);
    }
} // StatsClearNonLinkStats

////////////////////////////////////////////////////////////////////////////////
/// StatsClearEponLinkStats: Clear EPON link stats
///
/// \param argc Argument count
/// \param argv Argument values
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void StatsClearEponLinkStats(U8 linkStart, U8 linkEnd)
{
    EponLinkStatId FAST stat;
    U8 link;

    if (linkEnd > TkOnuNumTotalLlids)
        linkEnd = TkOnuNumTotalLlids;

    for (link = linkStart; link < linkEnd; ++link)
    {
        for (stat = EponDnTotalBytesRx; stat <= EponDnRegisterFramesRx; ++stat)
        {
            U64 buf;
            EponReadLinkStat(link, stat, &buf, FALSE);

            if ((link < TkOnuNumTxLlids) && ((EponUpTotalBytesTx + stat) <= EponUpUnicastFramesTx))
            {
                EponReadLinkStat(link, (EponUpTotalBytesTx + stat), &buf, FALSE);
            }
        }

        if (link == 0)
        {
            memset(statsLink, 0, sizeof(statsLink));
            memset(statsLinkSwStats, 0, sizeof(statsLinkSwStats));
        }
        else
        {
            memset(statsLink[link], 0, (sizeof(U64) * EponLinkHwStatCount));
            memset(statsLinkSwStats[link], 0, (sizeof(U64) * SwStatIdNum));
        }
    }
} // StatsClearEponLinkStats

void updateUniPortName(U8 portIdx, const char *portName)
{
    if (portIdx >= MAX_SYS_ETH_PORT)
        return;

    strscpy(realUniPort[portIdx].portName, portName, IFNAMSIZ);
    realUniPort[portIdx].valid = 1;
}

void updateUniPortNum(U8 portNum)
{
    if (portNum > MAX_SYS_ETH_PORT)
        return;

    realUniPortNum = portNum;
}

////////////////////////////////////////////////////////////////////////////////
/// StatsGetL2cp:  Get port L2cp stat
///
// Parameters:
/// \param port     UNI port
///
/// \param dptr    pointer to the stat value
///
/// \return
/// TRUE if stat is supported, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
void StatsGetL2cp(U8 port, L2cpStats *dst)
{
    if (port >= MAX_SYS_ETH_PORT)
    {
        memset(dst, 0, sizeof(L2cpStats));
        return;
    }

    memcpy(dst, &statsPortL2cpStats[port], sizeof(L2cpStats));
}

////////////////////////////////////////////////////////////////////////////////
/// StatsClearL2cpAll:  clear all port L2cp stat
///
// Parameters: None
///
///
////////////////////////////////////////////////////////////////////////////////
void StatsClearL2cpAll(void)
{
    memset(&statsPortL2cpStats[0], 0, sizeof(L2cpStats) * MAX_SYS_ETH_PORT);
}

////////////////////////////////////////////////////////////////////////////////
/// StatsClearEpon: Reset all epon stats to zero
///
/// \param None
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void StatsClearEpon(void)
{
    StatsClearNonLinkStats();
    StatsClearEponLinkStats(0, 4);
    memset(statsLink, 0, sizeof(statsLink));
    memset(statsPon, 0, sizeof(statsPon));
    memset(statsLinkSwStats, 0, sizeof(statsLinkSwStats));
    memset(statsPortSwStats[0], 0, sizeof(statsPortSwStats[0]));
    StatsClearLif();
#ifdef CONFIG_EPON_10G_SUPPORT
    StatsClearXif();
    StatsClearXpcs32();
    StatsClearXpcs40();
#endif
} // StatsClearEpon

////////////////////////////////////////////////////////////////////////////////
/// StatsClearAll:  Zeroes all stats counters
///
// Parameters:
/// \param None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void StatsClearAll(void)
{
    memset(statsPon, 0, sizeof(statsPon));
    memset(statsLink, 0, sizeof(statsLink));
    memset(statsLinkSwStats, 0, sizeof(statsLinkSwStats));

    memset(statsPortSwStats, 0, sizeof(statsPortSwStats));
    memset(statsPortL2cpStats, 0, sizeof(statsPortL2cpStats));

    StatsClearLif();
#ifdef CONFIG_EPON_10G_SUPPORT
    StatsClearXif();
    StatsClearXpcs32();
    StatsClearXpcs40();
#endif
} // StatsClearAll

void StatsGatherSet(BOOL flag)
{
    statsGatherEnabled = flag;
}

static int findDevInCashe(const struct nf_hook_state *state, unsigned int hooknum)
{
    int i;
    int ifidx, ifindex;
    int devIdex = -1;
    struct net_device *rootDev, *dev;
    int search_limit = realUniPortNum + 1;

    if (hooknum == NF_BR_LOCAL_IN)
    {
        ifindex = state->in->ifindex;
        dev = state->in;
    }
    else
    {
        ifindex = state->out->ifindex;
        dev = state->out;
    }

    if (search_limit > MAX_HOOK_DEVICES)
        search_limit = MAX_HOOK_DEVICES;

    for (i = 0; i < search_limit; i++)
    {
        if (hookDevice[i].ifindex == ifindex) // find dev in the cashe
        {
            return i;
        }
    }

    // did't find the dev in cashe, store it
    if (is_netdev_wan(dev))
    {
        hookDevice[0].ifindex = ifindex; // epon0 stored in hookDevice[0]
        devIdex = 0;
    }
    else if (!is_netdev_wlan(dev) && realUniPortNum) // DPOE don't care wifi
    {
        /*BR hook only handles the interface which under the bridge.
          dev may be a vlan port,here need to find the real port*/
        rootDev = netdev_path_get_root(dev);
        if (!rootDev) // the root dev is itself
        {
            rootDev = dev;
        }

        for (ifidx = 0; ifidx < realUniPortNum; ifidx++)
        {
            if (realUniPort[ifidx].valid)
            {
                if (!strcmp(realUniPort[ifidx].portName, rootDev->name))
                {
                    if (ifidx + 1 < MAX_HOOK_DEVICES)
                    {
                        hookDevice[ifidx + 1].ifindex = ifindex; // ethx stored from hookDevice[1]
                        devIdex = ifidx + 1;
                    }
                }
            }
        }
    }

    return devIdex;
}

static unsigned int hook_func(struct sk_buff *skb, const struct nf_hook_state *state, int hooknum)
{
    struct ethhdr *mac_header = NULL;

    if (!statsGatherEnabled)
        return NF_ACCEPT;

    mac_header = (struct ethhdr *)skb_mac_header(skb);
    if (is_link_local_ether_addr(mac_header->h_dest))
    {
        int devIndex = findDevInCashe(state, hooknum);

        if (devIndex < 0)
            return NF_ACCEPT;

        if (hooknum == NF_BR_LOCAL_IN)
        {
            if (!devIndex)
            {
                statsPon[EponDnL2cpFramesRx]++;
                statsPon[EponDnL2cpOctetsRx] += skb->len + 14; // eth header
            }
            else
            {
                statsPortL2cpStats[devIndex - 1].rxL2cpFrames++;
                statsPortL2cpStats[devIndex - 1].rxL2cpBytes += skb->len + 14; // eth header
            }
        }
        else
        {
            if (!devIndex)
            {
                statsPon[EponUpL2cpFramesTx]++;
                statsPon[EponUpL2cpOctetsTx] += skb->len + 14; // eth header
            }
            else
            {
                statsPortL2cpStats[devIndex - 1].txL2cpFrames++;
                statsPortL2cpStats[devIndex - 1].txL2cpBytes += skb->len + 14; // eth header
            }
        }

#if L2CP_STATS_DEBUG
        {
            int i;
            printk("=====================L2CP Statistics===================\n");
            printk("%10s%15s%15s%15s%15s\n", "Interface", "Rx Frame", "Rx Bytes", "Tx Frame", "Tx Bytes");
            printk("%-10s%15lld%15lld%15lld%15lld\n", "epon0", 
                    statsPon[EponDnL2cpFramesRx], statsPon[EponDnL2cpOctetsRx],
                    statsPon[EponUpL2cpFramesTx], statsPon[EponUpL2cpOctetsTx]);
            for (i = 0; i < realUniPortNum; i++)
            {
                printk("%-10s%15lld%15lld%15lld%15lld\n", realUniPort[i].portName,
                       statsPortL2cpStats[i].rxL2cpFrames, statsPortL2cpStats[i].rxL2cpBytes,
                       statsPortL2cpStats[i].txL2cpFrames, statsPortL2cpStats[i].txL2cpBytes);
            }
            printk("-------------------------------------------------------\n");
        }
#endif
    }

    return NF_ACCEPT;
}

static unsigned int epon_br_nf_local_out(void *priv, struct sk_buff *skb, const struct nf_hook_state *state)
{
    hook_func(skb, state, NF_BR_LOCAL_OUT);
    return NF_ACCEPT;
}

static unsigned int epon_br_nf_local_in(void *priv, struct sk_buff *skb, const struct nf_hook_state *state)
{
    hook_func(skb, state, NF_BR_LOCAL_IN);
    return NF_ACCEPT;
}

static struct nf_hook_ops epon_br_nf_ops[] __read_mostly =
{
    {
     .hook = epon_br_nf_local_out,
     .pf = NFPROTO_BRIDGE,
     .hooknum = NF_BR_LOCAL_OUT,
     .priority = NF_BR_PRI_FIRST
    },
    {
     .hook = epon_br_nf_local_in,
     .pf = NFPROTO_BRIDGE,
     .hooknum = NF_BR_LOCAL_IN,
     .priority = NF_BR_PRI_FIRST
    },
};

static int __init hook_init(void)
{
    int ret;
    if (!hookRegistered)
    {
        ret = nf_register_net_hooks(&init_net, epon_br_nf_ops, ARRAY_SIZE(epon_br_nf_ops));
        if (ret < 0)
        {
            return ret;
        }
        hookRegistered = TRUE;
    }
    return 0;
}

static void __exit hook_exit(void)
{
    if (hookRegistered)
        nf_unregister_net_hooks(&init_net, epon_br_nf_ops, ARRAY_SIZE(epon_br_nf_ops));
}

static void StatIdMapCheck(void)
{
    int id, num;

    num = ARRAYSIZE(hwStatIdMap);
    if (num != StatIdNumStats)
    {
        printk("BUG, hwStatId mapping error, total:%d, mapped:%d!\n", StatIdNumStats, num);
        BUG_ON(1);
    }

    for (id = 0; id < StatIdNumStats; id++)
    {
        if (hwStatIdMap[id].initialized == 0)
        {
            printk("BUG, hwStatId:%d %s %s not mapped!\n", 
                    id, id? "after" : "", id? hwStatIdMap[id-1].statStr : "StatIdBytesRx");
            BUG_ON(1);
        }
    }

    num = ARRAYSIZE(swStatIdMap);
    if (num != SwStatIdNum)
    {
        printk("BUG, swStatId mapping error, total:%d, mapped:%d!\n", SwStatIdNum, num);
        BUG_ON(1);
    }

    for (id = 0; id < SwStatIdNum; id++)
    {
        if (swStatIdMap[id].initialized == 0)
        {
            printk("BUG, swStatId:%d not mapped!\n", id);
            BUG_ON(1);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
/// StatsInit:  Initialize Statistics Manager
///
// Parameters:
/// \param  None
///
/// \return
/// none
////////////////////////////////////////////////////////////////////////////////
// extern
void StatsInit(void)
{
    StatIdMapCheck();
    StatsClearAll();

    // init L2cp stats for Dpoe
    if (oam_mode == rdpa_epon_dpoe)
    {
        int i = 0;

        for (i = 0; i < MAX_HOOK_DEVICES; i++)
        {
            hookDevice[i].ifindex = -1;
        }

        hook_init();
    }

    EponUsrModuleTimerRegister(EPON_TIMER_TO1, StatsGatherTimer, StatsPoll);
} // StatsInit

////////////////////////////////////////////////////////////////////////////////
/// StatsUnInit:  Uninitialize Statistics Manager
///
// Parameters:
/// \param  None
///
/// \return
/// none
////////////////////////////////////////////////////////////////////////////////
// extern
void StatsUninit(void)
{
    if (oam_mode == rdpa_epon_dpoe)
    {
        hook_exit();
    }
}
// end Stats.c
