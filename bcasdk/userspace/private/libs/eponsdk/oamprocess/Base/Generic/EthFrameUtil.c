/*
* <:copyright-BRCM:2013:proprietary:epon
* 
*    Copyright (c) 2013 Broadcom 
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
/// \file EthFrameUtil.h
/// \brief Useful functions for manipulating Ethernet frames
///
/// Contains routines for parsing and transmitting frames.
///
////////////////////////////////////////////////////////////////////////////////

// generic includes
#include <string.h>
#include "Teknovus.h"

// base includes
#include "EthFrameUtil.h"
#include "Timer.h"

// interface includes
#include "Oam.h"

// platform includes
#include "TkOamCommon.h"
#include "PonManager.h"

BOOL throwawayOamMsg; // Default = FALSE:
                      // TRUE - don't enqueue if congested,
                      // FALSE - always enqueue

////////////////////////////////////////////////////////////////////////////////
/// AddToMacAddr:  Adds a value to a MAC address
///
// Parameters:
/// \param macAddr  MAC address to which to add count
/// \param count    Amount by which to increment MAC address
///
/// \return
/// None.  macAddr is changed.
////////////////////////////////////////////////////////////////////////////////
//extern
void AddToMacAddr(MacAddr *macAddr, U8 count)
{
    U8 FAST lsb;
    U8 FAST i = MacAddressLen - 1;

    lsb = macAddr->byte[i];
    macAddr->byte[i] += count;

    if (macAddr->byte[i] < lsb)
    { // overflow
        --i;
        do
        {
            macAddr->byte[i]++;
            if (macAddr->byte[i] != 0)
            { // no carry
                break;
            }
        } while (i-- != 0);
    }
} // AddToMacAddr

////////////////////////////////////////////////////////////////////////////////
/// BufferUp:  Send specified buffer upstream
///
/// Note use of rx buffer, rather than the tx buffer used by the "Send"
/// routines. The frame is forwarded unchanged.
///
// Parameters:
/// \param size     Number of bytes in packet (total)
///
/// thowawayOamMsg  TRUE - don't enqueue if congested, FALSE - always enqueue
///                 Here because of lack of code size for Tk3711
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//static
void BufferUp(const EthernetFrame BULK *buffer, LinkIndex link, U16 size)
{
    MacAddr *da = (MacAddr *)&(buffer->da);

    TkOamEthSend(link, da, (U8 BULK *)buffer, size);

} // BufferUp

////////////////////////////////////////////////////////////////////////////////
/// \brief  Send upstream frame
///
/// This function will fill in the provided MAC DA and the appropriate MAC SA
/// for the indicated link. The rest of the frame (starting with the ethertype)
/// should be filled by the caller.
///
/// \param  da      Destination Address for frame
/// \param  link    Link on which to transmit packet
/// \param  size    Number of bytes in packet (exclusive of DA + SA)
///
/// \return Actual number of bytes buffered
////////////////////////////////////////////////////////////////////////////////
//extern
U16 FrameSendUp(const MacAddr *da, LinkIndex link, U16 size)
{
    // fill in Ethernet header
    memcpy(&TxFrame->da, da, sizeof(MacAddr));
    PonMgrGetMacForLink(link, &TxFrame->sa);

    size = FixEthFrame(size);

    BufferUp(TxFrame, link, size);

    return size;
} // FrameSendUp

////////////////////////////////////////////////////////////////////////////////
//extern
U16 FixEthFrame(U16 size)
{
    size += sizeof(MacAddr) * 2;
    if (size < 60)
    { // finish out packet with zeros
        memset(((unsigned char *)TxFrame) + size, 0, 60 - size);
        size = 60;
    }
    return size;
} // FixEthFrame

// end EthFrameUtil.c
