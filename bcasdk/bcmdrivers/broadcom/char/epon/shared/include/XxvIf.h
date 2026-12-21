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

#if !defined(XxvIf_h)
#define XxvIf_h
////////////////////////////////////////////////////////////////////////////////
/// \file XxvIf.h
/// \brief Routines to manipulate XXV IF and XXV PCS0 module
///
////////////////////////////////////////////////////////////////////////////////

#include "Teknovus.h"
#include "Laser.h"
#include "drv_xxv_onu_wan_xxvif_ag.h"
#include "drv_xxv_onu_wan_pcs0_ag.h"

typedef enum
{
    XxvIfStatFirst,
    XxvIfStatIdRxFrames = XxvIfStatFirst,
    XxvIfStatIdRxBytes,
    XxvIfStatIdRxCrc8Errors,
    XxvIfStatIdTxDataFrames,
    XxvIfStatIdTxDataBytes,
    XxvIfStatIdTxMpcpFrames,
    XxvIfStatIdTxOamFrames,
    XxvIfStatIdTxOamBytes,
    XxvIfStatIdRxSecAbortFrames,
    XxvIfStatCount
} XxvIfStatId;

////////////////////////////////////////////////////////////////////////////////
/// \brief Get XXV PCS0 RX interrupt status
///
/// \param rx_int_stat     RX interrupt status
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
extern void XxvPcsRxInrpStatGet(wan_pcs0_xxv_pcs_rx_int *rx_int_stat);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get XXV PCS0 TX interrupt status
///
/// \param tx_int_stat     TX interrupt status
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
extern void XxvPcsTxInrpStatusGet(wan_pcs0_xxv_pcs_tx_interupt *tx_int_stat);

////////////////////////////////////////////////////////////////////////////////
/// \brief Does the XXV PCS0 have code word lock?
///
/// \return
/// TRUE if XXV PCS0 has code word lock, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
extern BOOL XxvPcsLocked(void);

////////////////////////////////////////////////////////////////////////////////
/// \brief Disable XXV PCS0 RX framer
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvPcsRxDisable(void);

////////////////////////////////////////////////////////////////////////////////
/// \brief Enable XXV PCS0 RX framer
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvPcsRxEnable(void);

////////////////////////////////////////////////////////////////////////////////
/// \brief Reads XXV IF statistic
///
/// \param statistic to read
///
/// \return
/// statistic value
////////////////////////////////////////////////////////////////////////////////
extern U32 XxvIfReadStat(XxvIfStatId statId);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set encryption for a given link/key
///
/// \param mode security decrytion mode
/// \param direction direction of interest
/// \param link link of interest
/// \param keyIdx index of the key
/// \param key pointer to the key to set or NULL if encryption is disabled
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvIfKeySet(EncryptMode mode, Direction direction,
                        LinkIndex link, U8 keyIdx, U32 const BULK *key,
                        const U32 BULK *sci, U8 tci, U32 pn);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get the current security enable status for link
///
/// This function gets the security enable status for link
///
/// \param  link Link index to check
///
/// \return
/// the current security encrypt enable status
////////////////////////////////////////////////////////////////////////////////
extern BOOL XxvIfEncryptEnGet(LinkIndex link, Direction dir);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get the current security key for a link
///
/// This function gets the active key for a given link.  It is used to detect a
/// key switch over.
///
/// \param  link Link index to check
///
/// \return
/// Active security key index
////////////////////////////////////////////////////////////////////////////////
extern BOOL XxvIfKeyInUse(LinkIndex link, Direction dir);

////////////////////////////////////////////////////////////////////////////////
/// \brief Disable upstream encryption global configuration
///
/// \param none
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvIfEncryptUpDisable(void);

////////////////////////////////////////////////////////////////////////////////
/// \brief Delete physical LLID value associated with a link
///
/// Logical links are numbered from 0; the packet preamble has a 16-bit
///
/// \param link     Logical link number
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvIfDeleteLink(LinkIndex link);

////////////////////////////////////////////////////////////////////////////////
/// \brief sets physical LLID value associated with a link
///
/// Logical links are numbered from 0; the packet preamble has a 16-bit
/// LLID value within it that is not necessarily the same.
///
/// \param link     Logical link number
/// \param phy      Physical LLID value for this link
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
extern void XxvIfCreateLink(LinkIndex link, PhyLlid phy);

////////////////////////////////////////////////////////////////////////////////
/// \brief Return a PhyLlid associated to a link index
///
/// \param link     Logical link number
///
/// \return Physical Llid
////////////////////////////////////////////////////////////////////////////////
extern PhyLlid XxvIfGetPhyLlid(LinkIndex link);

////////////////////////////////////////////////////////////////////////////////
/// \brief  Return a link index associated to a phy llid
///
/// \param phy     Phy LLID
///
/// \return Link index
////////////////////////////////////////////////////////////////////////////////
extern LinkIndex XxvIfPhyLlidToIndex(PhyLlid phy);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get XXV IF interrupt status
///
/// \param int_status     Interrupt status
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
extern void XxvIfInrpStatusGet(wan_xxvif_int_status *int_status);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set XXV IF interrupt mask
///
/// \param int_mask     Interrupt mask
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
extern void XxvIfInrpMaskSet(const wan_xxvif_int_mask *int_mask);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set XXV IF Transport time
///
/// \param time Transport time
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
extern void XxvIfTransportTimeSet(U32 time);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get XXV IF MPCP time
///
/// \return MPCP time
////////////////////////////////////////////////////////////////////////////////
extern U32 XxvIfMpcpTimeGet(void);

////////////////////////////////////////////////////////////////////////////////
/// \brief  Plid used to consctruct SCI for encryption
///
/// \param  llid              PLID value
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
extern void XxvIfPlidSciSet(PhyLlid llid);

////////////////////////////////////////////////////////////////////////////////
/// \brief  Initialize XXV IF and XXV PCS0 module
///
/// \param  upRate              Upstream laser rate
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
extern void XxvIfInit(LaserRate upRate);

#endif // XxvIf.h
