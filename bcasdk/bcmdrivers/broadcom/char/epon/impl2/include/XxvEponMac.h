/*
 *  Copyright 2026, Broadcom Corporation
 *
 * <:copyright-BRCM:2026:proprietary:standard
 *
 *    Copyright (c) 2026 Broadcom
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

/*                        Copyright(c) 2026 Broadcom                          */

#if !defined(XxvEponMac_h)
#define XxvEponMac_h
////////////////////////////////////////////////////////////////////////////////
/// \file XxvEponMac.h
/// \brief Routines to manipulate XXV EPN module
///
////////////////////////////////////////////////////////////////////////////////

#include "Ethernet.h"
#ifdef EPON_NORMAL_MODE
#include "PonConfigDb.h"
#endif
#include "Laser.h"

typedef U8 L1Index;
typedef U8 L2Index;
typedef U32 L1Map;
typedef U32 L2Map;

typedef enum
{
    XXV_TOP_PBI_RESET_TOD,
    XXV_TOP_PBI_RESET_PMC_RX0,
    XXV_TOP_PBI_RESET_PMC_TX0,
    XXV_TOP_PBI_RESET_MPRS0,
    XXV_TOP_PBI_RESET_PCS0,
    XXV_TOP_PBI_RESET_XXV_IF,
    XXV_TOP_PBI_RESET_EPN,
    XXV_TOP_PBI_RESET_1G_PATH,
    XXV_TOP_PBI_RESET_TOP
} XxvTopPbiResetId_e;

////////////////////////////////////////////////////////////////////////////////
/// \brief Clear XXV Top reset
///
/// \param id  Reset element ID
/// \param en  clear or not
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvTopClearReset(U8 id, BOOL en);

////////////////////////////////////////////////////////////////////////////////
/// \brief Clear XXV EPN shaper configuration
///
/// \param shpr  Shaper element
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnClearShaperConfig(EponShpElement shpr);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set XXV EPN shaper rate
///
/// \param shpr  Shaper element
/// \param rate  Shaper rate
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnSetShaperRate(EponShpElement shpr, EponShaperRate shaperRate);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set XXV EPN shaper MBS
///
/// \param shpr  Shaper element
/// \param mbs   Shaper MBS
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnSetShaperMbs(EponShpElement shpr, EponMaxBurstSize mbs);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set XXV EPN shaper L1 map
///
/// \param shpr  Shaper element
/// \param map   Map of L1s for element to shape on above port
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnSetShaperL1Map(EponShpElement shpr, U32 map);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get XXV EPN shaper L1 map
///
/// \param shpr  Shaper element
/// \param map   Map of L1s for element to shape on above port
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnGetShaperL1Map(EponShpElement shpr, U32 *map);

////////////////////////////////////////////////////////////////////////////////
/// \brief Flush XXV EPN L2 queues
///
/// \param l2map  Bitmap of L2 queues
/// \param l1map  Bitmap of L1 queues
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEponFlushL2Fifo(U32 l2map, U32 l1map);

////////////////////////////////////////////////////////////////////////////////
/// \brief Put XXV EPN L1 queues into reset
///
/// \param l21Map  Bitmap of L1 queues
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnSetL1Reset(L2Map l21Map);

////////////////////////////////////////////////////////////////////////////////
/// \brief Clear XXV EPN L1 queues into reset
///
/// \param l2Map  Bitmap of L1 queues
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnClearL1Reset(L2Map l2Map);

////////////////////////////////////////////////////////////////////////////////
/// \brief Put XXV EPN L2 queues into reset
///
/// \param l2Map  Bitmap of L2 queues
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnSetL2Reset(L2Map l2Map);

////////////////////////////////////////////////////////////////////////////////
/// \brief Clear XXV EPN L2 queues into reset
///
/// \param l2Map  Bitmap of L2 queues
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnClearL2Reset(L2Map l2Map);

////////////////////////////////////////////////////////////////////////////////
/// \brief Drop unmapped link
///
/// \param flag  Drop or not
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnDropUnmapLink(BOOL flag);

////////////////////////////////////////////////////////////////////////////////
/// \brief provision L2 Event Queue
///
/// See description to the function this one is calling and apply it to L1
///
/// \param  l2            Indicates the l2 queue we are talking about (0 based)
/// \param  sizeInFrames  Max number of frames in the queue
/// \param  startAddress  What is the current end address in the table
///
/// \return
/// next available address that can be used as start address for next l1
////////////////////////////////////////////////////////////////////////////////
extern U16 XxvEpnSetL2EventQueue(L2Index l2, U32 sizeInFrames, U16 startAddress);

////////////////////////////////////////////////////////////////////////////////
/// \brief  Returns source MAC address for report
///
/// \param mac      Pointer to return MAC addr to get
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEponGetReportSaMac(MacAddr *mac);

////////////////////////////////////////////////////////////////////////////////
/// \brief  Sets source MAC address for report
///
/// \param mac      Pointer to MAC addr to set
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEponSetReportSaMac(const MacAddr *mac);

////////////////////////////////////////////////////////////////////////////////
/// \brief  Returns destination MAC address for report
///
/// \param mac      Pointer to return MAC addr to get
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEponGetReportDaMac(MacAddr *mac);

////////////////////////////////////////////////////////////////////////////////
/// \brief  Sets destination MAC address for report
///
/// \param mac      Pointer to MAC addr to set
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEponSetReportDaMac(const MacAddr *mac);

////////////////////////////////////////////////////////////////////////////////
/// \brief Enable gates to go to processor for some given links
///
/// \param  linkMap Map of link index for which we want to allow gates
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnAllowGates(LinkMap linkMap);

////////////////////////////////////////////////////////////////////////////////
/// \brief Disable gates to go to processor for some given links
///
/// \param  linkMap Map of link index for which we want to disallow gates
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnDisallowGates(LinkMap linkMap);

////////////////////////////////////////////////////////////////////////////////
/// \brief config upstrem PLID
///
/// \param  plid PLID value
/// \param  mpcpUpdateEn mpcp update enable or disable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnConfigUpstreamPlid(PhyLlid plid, BOOL mpcpUpdateEn);

////////////////////////////////////////////////////////////////////////////////
/// \brief config upstrem MLID
///
/// \param  mlid MLID value
/// \param  mpcpUpdateEn mpcp update enable or disable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnConfigUpstreamMlid(PhyLlid mlid, BOOL mpcpUpdateEn);

////////////////////////////////////////////////////////////////////////////////
/// \brief config broadcast LLID
///
/// \param  llid LLID value
/// \param  mpcpUpdateEn mpcp update enable or disable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnConfigBroadcastLlid(PhyLlid llid, BOOL mpcpUpdateEn);

////////////////////////////////////////////////////////////////////////////////
/// \brief config broadcast MLID
///
/// \param  mlid MLID value
/// \param  mpcpUpdateEn mpcp update enable or disable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnConfigBroadcastMlid(PhyLlid mlid, BOOL mpcpUpdateEn);

////////////////////////////////////////////////////////////////////////////////
/// \brief config broadcast PLID
///
/// \param  plid PLID value
/// \param  mpcpUpdateEn mpcp update enable or disable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnConfigBroadcastPlid(PhyLlid plid, BOOL mpcpUpdateEn);

////////////////////////////////////////////////////////////////////////////////
/// \brief config Downstream LLID
///
/// \param  index LLID index
/// \param  llid LLID value
/// \param  grantEn grant enable or disable
/// \param  fcsCheckDisable fcs check disable or enable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnConfigDnsLlid(uint8_t index, PhyLlid llid, BOOL grantEn, BOOL fcsCheckDisable);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set the link index for discovery use
///
/// \param link  Link index
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnSetDiscoveryLink(LinkIndex link);

////////////////////////////////////////////////////////////////////////////////
/// \brief enable or disable the data path for the given link
///
/// \param link  Link index
/// \param enable  Enable or disable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnUpsLlidDataPathSet(LinkIndex link, BOOL enable);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set the RSSI value for discovery
///
/// \param value  RSSI value
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnDiscoveryRssiSet(U16 value);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set the discovery offset
///
/// \param value  Discovery offset
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnDiscoveryOffsetSet(U32 value);

////////////////////////////////////////////////////////////////////////////////
/// \brief Initialize XXV EPN
///
/// \param upRate  Upstream rate
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEpnInit(LaserRate upRate);

////////////////////////////////////////////////////////////////////////////////
/// \brief Initialize XXV Top
///
/// \param
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvEponTopInit(void);

#endif // XxvEponMac.h
