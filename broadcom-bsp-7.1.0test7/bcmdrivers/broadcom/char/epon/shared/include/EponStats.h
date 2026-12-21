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

#if !defined(Stats_h)
#define Stats_h
////////////////////////////////////////////////////////////////////////////////
/// \file Stats.h
/// \brief General Statistics support
///
/// This file contains the routines needed to handle statistics gathering
/// and retrieval
///
////////////////////////////////////////////////////////////////////////////////
#include "Teknovus.h"
#include "EponMac.h"
#include "EponTypes.h"
#include "Lif.h"
#ifdef CONFIG_EPON_10G_SUPPORT
#include "Xif.h"
#endif

#if defined(__cplusplus)
extern "C"
{
#endif

#define StatsGatherTimer 10 // 10MS

////////////////////////////////////////////////////////////////////////////////
/// Typedef definition
////////////////////////////////////////////////////////////////////////////////
typedef struct
{
    EponLinkStatId eponStat;       // EPON stats
    EponLinkStatId biDirLlidStat;  // Link bidirectional(Rx and Tx) stats
    EponLinkStatId rxOnlyLlidStat; // Link receive only stats
    char *statStr;                 // Stats name string
    U8 initialized;                // Mark the statid mapped.
} PACK HwStatIdMap;

typedef struct
{
    StatId statId;
    U8 initialized; // Mark the statid mapped.
} PACK SwStatIdMap;

extern const HwStatIdMap hwStatIdMap[];

extern BOOL FAST statsGatherEnabled;

////////////////////////////////////////////////////////////////////////////////
/// StatsGetSwStatId:  get the software calculated statistic id for the statId
///
// Parameters:
/// \param statId The statId to get
///
/// \return
/// SwStatId when found, SwStatIdNum otherwise
////////////////////////////////////////////////////////////////////////////////
extern SwStatId StatsGetSwStatId(StatId statId);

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
extern BOOL StatsGetEpon(StatId id, U64 BULK *dst);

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
extern BOOL StatsGetLink(LinkIndex link, StatId id, U64 BULK *dst);

////////////////////////////////////////////////////////////////////////////////
/// StatsGetLif:  Get lif stat
///
// Parameters:
/// \param stat    id
/// \param dptr    pointer to the stat value
///
/// \return
/// TRUE if stat is supported, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
extern BOOL StatsGetLif(StatId id, U64 BULK *dst);

#ifdef CONFIG_EPON_10G_SUPPORT
////////////////////////////////////////////////////////////////////////////////
/// StatsGetXif:  Get xif stat
///
// Parameters:
/// \param stat    id
/// \param dptr    pointer to the stat value
///
/// \return
/// TRUE if stat is supported, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////

extern BOOL StatsGetXif(StatId id, U64 BULK *dst);

////////////////////////////////////////////////////////////////////////////////
/// StatsGetXif:  Get Xpcs32 stat
///
// Parameters:
/// \param stat    id
/// \param dptr    pointer to the stat value
///
/// \return
/// TRUE if stat is supported, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////

extern BOOL StatsGetXpcs32(StatId id, U64 BULK *dst);

////////////////////////////////////////////////////////////////////////////////
/// StatsGetXif:  Get Xpcs40 stat
///
// Parameters:
/// \param stat    id
/// \param dptr    pointer to the stat value
///
/// \return
/// TRUE if stat is supported, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////

extern BOOL StatsGetXpcs40(StatId id, U64 BULK *dst);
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
extern void StatsClearLif(void);

#ifdef CONFIG_EPON_10G_SUPPORT
////////////////////////////////////////////////////////////////////////////////
/// StatsClearLif:  Reset all XIF stats to zero
///
/// Parameters:
/// \param None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void StatsClearXif(void);

////////////////////////////////////////////////////////////////////////////////
/// StatsClearXpcs32:  Reset all Xpcs32 stats to zero
///
/// Parameters:
/// \param None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void StatsClearXpcs32(void);

////////////////////////////////////////////////////////////////////////////////
/// StatsClearXpcs40:  Reset all Xpcs40 stats to zero
///
/// Parameters:
/// \param None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void StatsClearXpcs40(void);

#endif
////////////////////////////////////////////////////////////////////////////////
/// StatsClearEpon: Reset all epon stats to zero
///
/// \param None
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
extern void StatsClearEpon(void);

////////////////////////////////////////////////////////////////////////////////
/// StatsGetL2cp:  Get port L2cp stats
///
// Parameters:
/// \param port     UNI port
///
/// \param dptr    pointer to the stat value
///
/// \return
/// void
////////////////////////////////////////////////////////////////////////////////
extern void StatsGetL2cp(U8 port, L2cpStats *dst);

////////////////////////////////////////////////////////////////////////////////
/// StatsClearL2cpAll:  clear all port L2cp stat
///
// Parameters: None
///
///
////////////////////////////////////////////////////////////////////////////////
extern void StatsClearL2cpAll(void);

////////////////////////////////////////////////////////////////////////////////
/// updateUniPortName:  update the name of UNI port name
///
// Parameters:
/// \param portIdx:     UNI port index
/// \param portName:    UNI port name
///
/// \return
/// void
////////////////////////////////////////////////////////////////////////////////
extern void updateUniPortName(U8 portIdx, const char *portName);

////////////////////////////////////////////////////////////////////////////////
/// updateUniPortNum:  update the port name
///
// Parameters:
/// \param portNum     UNI port Num
///
///
/// \return
/// void
////////////////////////////////////////////////////////////////////////////////
extern void updateUniPortNum(U8 portNum);

////////////////////////////////////////////////////////////////////////////////
/// StatsClearAll:  Zeroes all stats counters
///
// Parameters:
/// \param None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void StatsClearAll(void);

extern void StatsGatherSet(BOOL flag);

////////////////////////////////////////////////////////////////////////////////
/// StatsClearEponLinkStats: Clear EPON link stats
///
/// \param argc Argument count
/// \param argv Argument values
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
extern void StatsClearEponLinkStats(U8 linkStart, U8 linkEnd);

////////////////////////////////////////////////////////////////////////////////
/// StatsInit:  Initialize Statistics Manager
///
// Parameters:
/// \param  None
///
/// \return
/// none
////////////////////////////////////////////////////////////////////////////////
extern void StatsInit(void);

////////////////////////////////////////////////////////////////////////////////
/// StatsUnInit:  Uninitialize Statistics Manager
///
// Parameters:
/// \param  None
///
/// \return
/// none
////////////////////////////////////////////////////////////////////////////////
extern void StatsUninit(void);

#if defined(__cplusplus)
}
#endif

#endif // Stats.h
