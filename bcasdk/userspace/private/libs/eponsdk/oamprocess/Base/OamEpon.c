/*
* <:copyright-BRCM:2012:proprietary:epon
* 
*    Copyright (c) 2012 Broadcom 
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
/// \file OamEpon.c
/// \brief Support for OAM "Get" operatios
///
/// This code handles setting of attributes as found in OAM frames
///
////////////////////////////////////////////////////////////////////////////////

#include <string.h>
#include "Build.h"
#include "Alarms.h"
#include "CtcOnuUtils.h"
#include "CtcOamDiscovery.h"
#if REGISTER_NACK_BACKOFF_SUPPORT
#include "CtcAuthentication.h"
#endif
#include "PonMgrEncrypt.h"
#include "Ethernet.h"
#include "Holdover.h"
#include "EponDevInfo.h"
#include "Oam.h"
#include "OamIeee.h"
#include "OamUtil.h"
#include "PonManager.h"
#if STATS_COLLECT
//#include "OamStats.h"
#endif
#include "SysInfo.h"
#include "Teknovus.h"
#include "OamEpon.h"
#include "OamOnu.h"
#include "Stream.h"
#include "MacLearning.h"
#include "eponctl_api.h"
#include "VlanUtil_defs.h"

#define DefaultBridgeName "br0"

////////////////////////////////////////////////////////////////////////////////
/// OamHdlEponPowerMonitorStats :  Handle power monitoring stats
///
// Parameters:
/// \param port     Port to query
/// \param cont     Location for result
/// \param src      Source descriptor
///
/// \return
/// none
////////////////////////////////////////////////////////////////////////////////
//extern
void OamHdlEponPowerMonitorStats(OamVarContainer BULK *cont, const OamVarDesc BULK *src)
{
    MultiByte64 BULK *pwrReg = (MultiByte64 BULK *)(cont->value);
    BOOL FAST rdSuccess = FALSE;
    memset((void *)pwrReg, 0, sizeof(MultiByte64));

    switch (OAM_NTOHS(src->leaf))
    {
        case OamExtAttrPowerMonTemperature:
            rdSuccess = optical_temp(&pwrReg->warray[3]);
            if (rdSuccess)
            {
                memset(pwrReg, (((pwrReg->array[6] & 0x80) != 0) ? 0xFF : 0),
                       sizeof(MultiByte64) - sizeof(U16));
            }
            break;
        case OamExtAttrPowerMonVcc:
            rdSuccess = optical_vcc(&pwrReg->warray[3]);
            break;
        case OamExtAttrPowerMonTxBias:
            rdSuccess = optical_bias(&pwrReg->warray[3]);
            break;
        case OamExtAttrPowerMonTxPower:
            rdSuccess = optical_txpower(&pwrReg->warray[3]);
            break;
        case OamExtAttrPowerMonRxPower:
            rdSuccess = optical_rxpower(&pwrReg->warray[3]);
            break;
        default:
            break;
    }

    cont->length = rdSuccess ? sizeof(MultiByte64) : OamVarErrActBadParameters;

} // OamHdlEponPowerMonitorStats

static int OamEponLinkFlush(char *realDevName, int link)
{
    char cmdStr[BUFLEN_1024] = {0};
    int __unused_ret __attribute__((unused));

    snprintf(cmdStr, BUFLEN_1024 - 1, "fc flush --if %s --chan %d", realDevName, link);
    __unused_ret = system(cmdStr);
    return 0;
}
////////////////////////////////////////////////////////////////////////////////
/// OamEponLinkLoopbackEnable:  Enable loopback per link
///
// Parameters:
/// \param link     Link to loop back
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//extern
BOOL OamEponLinkLoopbackEnable(LinkIndex link)
{
    EponVlanLinkLoopbackEnable(EponGetEponRealIfName(), link);
    OamEponLinkFlush(EponGetEponRealIfName(), link);
    return TRUE;
} // OamEponLinkLoopbackEnable

////////////////////////////////////////////////////////////////////////////////
/// OamEponLinkLoopbackDisable:  Disable loopback per link
///
// Parameters:
/// \param link     Link to remove from loopback loop back
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//extern
BOOL OamEponLinkLoopbackDisable(LinkIndex link)
{
    EponVlanLinkLoopbackDisable(EponGetEponRealIfName(), link);
    OamEponLinkFlush(EponGetEponRealIfName(), link);
    return TRUE;
} // OamEponLinkLoopbackDisable
