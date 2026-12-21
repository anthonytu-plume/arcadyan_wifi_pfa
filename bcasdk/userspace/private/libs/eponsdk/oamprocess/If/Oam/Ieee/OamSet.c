/*
 *<:copyright-BRCM:2013:proprietary:epon 
 *
 *   Copyright (c) 2013 Broadcom 
 *   All Rights Reserved
 *
 * This program is the proprietary software of Broadcom and/or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate, written license agreement executed
 * between you and Broadcom (an "Authorized License").  Except as set forth in
 * an Authorized License, Broadcom grants no license (express or implied), right
 * to use, or waiver of any kind with respect to the Software, and Broadcom
 * expressly reserves all rights in and to the Software and all intellectual
 * property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 * NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 * BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 *    constitutes the valuable trade secrets of Broadcom, and you shall use
 *    all reasonable efforts to protect the confidentiality thereof, and to
 *    use this information only in connection with your use of Broadcom
 *    integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *    PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *    LIMITED REMEDY.
:>
 */

////////////////////////////////////////////////////////////////////////////////
/// \file OntmOamSet.c
/// \brief Support for OAM "Set" frames
///
/// This code handles setting of attributes as found in OAM frames
///
////////////////////////////////////////////////////////////////////////////////

// generic includes
#include "Build.h"
#include <string.h> // memcpy
#include "TkOs.h"

// interface includes
#include "Oam.h"
#include "OamIeee.h"
#include "OamIeeeAutoNeg.h"
#include "OamIeeeFec.h"
#include "OamIeeeMac.h"
#include "OamIeeePhy.h"
#if OAM_POLICER
#include "OamPolicer.h"
#endif
#include "OamSet.h"
#if OAM_SHAPER
#include "OamShaper.h"
#endif
#include "OamUtil.h"
#include "Alarms.h"

// app includes
#if CLOCK_TRANSPORT
#include "ClockTransport.h"
#endif
#include "Holdover.h"
#include "Laser.h"

// platform includes
#include "EponDevInfo.h"

#define ConvOam2Rstp(val) ((val) / 100)

////////////////////////////////////////////////////////////////////////////////
/// \brief  Sets attributes for Ethernet port
///
/// \param  port    Port to affect
/// \param  src     Source container for attribute
/// \param  reply   Location for response
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
static void OamSetAttrEth (TkOnuEthPort port,
                           OamVarContainer BULK* src,
                           OamVarContainer BULK* reply)
{
    switch (OAM_NTOHS(src->leaf))
    {
        // standard
        // MAC
        case OamAttrMacDuplexStatus:
            OamIeeeUniMacDuplexStatusSet(port, src);
            break;

        case OamAttrMacEnableStatus:
            if (!OamIeeeMacEnableStatusSet(port, src))
            {
                reply->length = OamVarErrActBadParameters;
            }
            break;

        // Auto-negotiation
        //this is the auto-negotiation advertisement
        case OamAttrAutoNegAdTech:
            if (!OamIeeeAdTechSet(port, src, reply))
            {
                reply->length = OamVarErrActBadParameters;
            }
            break;

        //this is the auto-negotiation vs forced mode provisioning
        case OamAttrAutoNegAutoCfg:
            OamIeeeAutoCfgSet(port, src);
            break;

        case OamAttrMacCtrlFuncsSupported:
            OamIeeeMacCtrlFuncsSet(port, src);
            break;

        default:
            reply->length = OamVarErrAttrUnsupported;
            break;
    }
} // OamSetAttrEth

////////////////////////////////////////////////////////////////////////////////
/// \brief  Set attribute for EPON port
///
/// \param  src     Source container for attribute
/// \param  reply   Location for response
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
static void OamSetAttrEpon(OamVarContainer BULK *src, OamVarContainer BULK *reply)
{
    switch (OAM_NTOHS(src->leaf))
    {
        case OamAttrFecMode:
            OamIeeeFecModeSet(src);
            break;

        case OamExtAttrAlarmIdThreshold:
            OamAlarmSetEponThdVal((OamVarContainer BULK *)src, reply);
            break;

        default:
            reply->length = OamVarErrAttrUnsupported;
            break;
    }
} // OamSetAttrEpon

////////////////////////////////////////////////////////////////////////////////
/// \brief  Set attribute for port
///
/// \param  src     Source container for attribute
/// \param  reply   Location for response
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
//extern
void OamSetAttr(OamVarContainer BULK *src, OamVarContainer BULK *reply)
{
    U8 FAST port = OamContextPort();

    //OntmDebug (OntmDebugStd, ("OAM : set attr %04x port %bu\n",
    //    OAM_NTOHS(src->leaf), port));

    reply->length = OamVarErrNoError;
    if (port == 0)
    {
        OamSetAttrEpon(src, reply);
    }
    else
    {
        OamSetAttrEth(port - 1, src, reply);
    }
} // OamSetAttr

////////////////////////////////////////////////////////////////////////////////
/// OamActEth:  Execute OAM Actions for Ethernet ports (only)
///
// Parameters:
/// \param port     Port to affect
/// \param src      Source container for action parameters
/// \param reply    Location for response
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//extern
void OamActEth(TkOnuEthPort port, OamVarContainer const BULK *src, OamVarContainer BULK *reply)
{
    reply->length = OamVarErrNoError; // let's be optimistic

    switch (OAM_NTOHS(src->leaf))
    {
        // standard
        case OamActPhyAdminControl:
        {
            OamCtcAction action = ContGetU32(src);

            if ((action != OamCtcActionDisable) && (action != OamCtcActionEnable))
            {
                reply->length = OamVarErrActBadParameters;
                break;
            }
            OamIeeePhyAdminControl(port, src);
        }
        break;

        // AutoNeg
        case OamActAutoRenegotiate:
            OamIeeeAutoRenegotiate(port, src);
            break;

        case OamActAutoAdminCtrl:
            OamIeeeAutoAdminCtrl(port, src);
            break;

        default:
            reply->length = OamVarErrAttrUnsupported;
            break;
    }

} // OamActEth

////////////////////////////////////////////////////////////////////////////////
//extern
void OamAct(const OamVarContainer BULK *src, OamVarContainer BULK *reply)
{
    TkOnuEthPort port = OamContextPort();
    EponSdkNotice("leaf = 0x%x,port=%d", OAM_NTOHS(src->leaf), port);

    reply->length = OamVarErrNoError; // let's be optimistic

    switch (OAM_NTOHS(src->leaf))
    {
        // standard
        // actions that apply only to Ethernet ports
        case OamActAutoRenegotiate:
        case OamActAutoAdminCtrl:
        case OamActPhyAdminControl:
            if (port == 0)
            {
                reply->length = OamVarErrActBadParameters;
            }
            else
            {
                OamActEth(port - 1, src, reply);
            }
            break;

#if OAM_POLICER
        case OamExtActEnablePolicer:
            OamPolicerEnable(src, reply);
            break;

        case OamExtActDisablePolicer:
            OamPolicerDisable(src, reply);
            break;
#endif

        case OamExtActClearStats:
            break;

        default:
            reply->length = OamVarErrAttrUnsupported;
            break;
    }
} // OamAct

// end OamSet.c
