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
/// \file   OamCtcPowerSave.c
/// \brief  China Telecom 3.0 power save module implementation
////////////////////////////////////////////////////////////////////////////////

// generic includes
#include <string.h>
#include "CtcOam.h"
#include "bcm_epon_cfg.h"
#include "Oam.h"
#include "Teknovus.h"
#include "MultiByte.h"

// base includes
#include "OntmTimer.h"

// interface includes
#include "OamCtcPowerSave.h"

// app includes
#include "CtcAlarms.h"
#include "eponctl_api.h"

// convert 16ns TQ to PBI ticks (100us)
#define TqToPbi(time)   ((U16)((((time) * 16U) / 1000U) / 100U))
// convert 16ns TQ to timer ticks (5ms)
#define TqToTicks(time) (((((time) * 16U) / 1000U) / 1000U) / TkOsMsPerTick)

#define IsCtcEarlyWakeUpSupport() TRUE

////////////////////////////////////////////////////////////////////////////////
//extern
void OamCtcPowerSaveCapGet(OamVarContainer BULK *reply)
{
    OamCtcTlvPowerSavingCap BULK *cap = (OamCtcTlvPowerSavingCap BULK *)reply->value;

    cap->sleepModeCap = OamCtcSleepModeCapTx;
    cap->earlyWakeCap =
        IsCtcEarlyWakeUpSupport() ? OamCtcEarlyWakeupCapSupport : OamCtcEarlyWakeupCapNotSupport;
    reply->length = sizeof(OamCtcTlvPowerSavingCap);
}

////////////////////////////////////////////////////////////////////////////////
//extern
void OamCtcPowerSaveCfgGet(OamVarContainer BULK *reply)
{
    Bool earlyWakeEnable;
    U64 max_duration;

    OamCtcTlvPowerSavingCfg BULK *cfg = (OamCtcTlvPowerSavingCfg BULK *)reply->value;

    (void)eponStack_CtlPowerSaveCfg(EponGetOpe, &earlyWakeEnable, &max_duration);

    max_duration = OAM_HTONLL(max_duration);

    if (IsCtcEarlyWakeUpSupport())
    {
        cfg->earlyWake = (earlyWakeEnable) ? OamCtcEarlyWakeEnable : OamCtcEarlyWakeDisable;
    }
    else
    {
        cfg->earlyWake = OamCtcEarlyWakeNotSupport;
    }

    memset(&cfg->maxDuration, 0, sizeof(cfg->maxDuration));
    memcpy((U8 *)(&cfg->maxDuration), (U8 *)&max_duration + 2, sizeof(U48));
    reply->length = sizeof(OamCtcTlvPowerSavingCfg);
}

////////////////////////////////////////////////////////////////////////////////
//extern
void OamCtcPowerSaveCfgSet(const OamVarContainer BULK *src, OamVarContainer BULK *reply)
{
    Bool earlyWakeEnable = TRUE;
    U64 max_duration = 0;

    OamCtcTlvPowerSavingCfg BULK *cfg = (OamCtcTlvPowerSavingCfg BULK *)src->value;

    if (cfg->earlyWake != OamCtcEarlyWakeEnable)
    {
        earlyWakeEnable = FALSE;
    }

    memcpy((U8 *)&max_duration + 2, (U8 *)(&cfg->maxDuration), sizeof(U48));
    max_duration = OAM_NTOHLL((max_duration));

    (void)eponStack_CtlPowerSaveCfg(EponSetOpe, &earlyWakeEnable, &max_duration);
}

////////////////////////////////////////////////////////////////////////////////
//extern
void OamCtcSleepCtrlAct(const OamVarContainer BULK *src, OamVarContainer BULK *reply)
{
    SleepCtrlPara sleepCtrl;
    OamCtcTlvActSleepCtrl BULK *sleep = (OamCtcTlvActSleepCtrl BULK *)src->value;

    UNUSED(reply);

    sleepCtrl.sleep_duration = OAM_NTOHL(sleep->sleepDuration);
    sleepCtrl.wake_duration = OAM_NTOHL(sleep->wakeDuration);
    sleepCtrl.sleep_flag = sleep->sleepCtrlFlag;
    sleepCtrl.sleep_mode = sleep->sleepCtrlMode;

    (void)eponStack_CtlSleepCtrl(EponSetOpe, &sleepCtrl);
}
// end of OamCtcPowerSave.c
