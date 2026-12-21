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

#include "board.h"
#include "OptCtrl.h"
#include "PonConfigDb.h"
#include "PonManager.h"
#include "EponUser.h"
#include "OsAstMsgQ.h"
#include "bcm_epon_common.h"
#include "bcm_ext_timer.h"
#include "CtcAlarms.h"
#include "EponFrame.h"
#include "PowerSaving.h"
#include <linux/kthread.h>
#include <linux/time.h>

#define PowerSavingDebug(lvl, args)      eponUsrDebug(lvl, args)
#define PowerSavingDebugDefault          DebugEponPowerSaving

typedef struct tagPowerSaveCfg
{
    Bool earlyWake;
    Bool sleepRx;
    U32 sleepTime;
    U32 wakeTime;
    U64 refreshTime; // Unit us
    U64 refreshTimeInTq;
} EponPowerSavingConfig;

#define TimerUnitInuSec 100
#define ConvertTqTouSec(tq)     (((tq) * 16)/(1000 * TimerUnitInuSec))
#define DefaultRefreshValueTq   0x03B9AC9F
#define DefaultAdjustment       0x5F5E0F

static EponPowerSavingRunningState runningState;
static EponPowerSavingConfig curConfig;
EXT_TIMER_NUMBER pwr_sleep_timer_id = EXT_TIMER_INVALID;
static struct timespec64 time_value_first = {0, 0};
static U64 refreshCount_first;

////////////////////////////////////////////////////////////////////////////////
/// \brief Shutdown/unshutdown the laser
///
///
/// \param  enable  -- TRUE or FALSE
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void EponPowerSavingTxShutdown(Bool enable)
{
    PortInstance ponPort = PonCfgDbGetActivePon();
    struct timespec64 time_value = {0, 0};

    if (enable)
    {
        ktime_get_real_ts64(&time_value);
        PonMgrPauseLinks(AllLinks);
        OptCtrlSetLaserState(ponPort, LaserStateDisOptFail, LaserStateUnchanged);
    }
    else
    {
        ktime_get_real_ts64(&time_value);
        PonMgrResumeLinks(AllLinks);
        OptCtrlClearLaserState(ponPort, LaserStateDisOptFail, LaserStateUnchanged);
    }

#if 0
#if defined(CONFIG_BCM96858) || defined(CONFIG_BCM96856)   
    XifLaserTxModeSet (mode);
#endif
    LifLaserTxModeSet(mode);
#endif
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Set Sleep Parameter
///
///
/// \param  sleepCtrl
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void EponPowerSavingSetSleepPara(SleepCtrlPara *sleepCtrl)
{
    curConfig.sleepTime = ConvertTqTouSec(sleepCtrl->sleep_duration);
    curConfig.wakeTime = ConvertTqTouSec(sleepCtrl->wake_duration);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Timer Handler function.
///
///
/// \param  none
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void EponPowerSaveTimerHandle(unsigned long param)
{
    struct timespec64 time_value = {0, 0};
    Bool isNoData = TRUE;
    // Check early wakeup

    if (curConfig.earlyWake)
    {
        isNoData = EponIsEmpty();
    }

    // Check wakeup and sleep time
    if (EponGetRunningOamOuiType() == OuiDpoe)
    {
        runningState.sleepCount++;
        if ((runningState.sleepCount > (curConfig.sleepTime - 1)) || (isNoData == FALSE))
        {
            EponPowerSavingTxShutdown(FALSE);
            runningState.isRunning = FALSE;
            runningState.isWake = TRUE;

            if (isNoData == FALSE)
            {
                OsAstMsgQNotify(OsAstAlmOntSleepStateUpdate, 0, 0, 3);
            }

            ext_timer_free(pwr_sleep_timer_id);
        }
    }
    else
    {
        if (runningState.isWake)
        {
            runningState.wakeCount++;
            if (runningState.wakeCount > (curConfig.wakeTime - 1))
            {
                runningState.isWake = FALSE;
                EponPowerSavingTxShutdown(TRUE);
                runningState.wakeCount = 0;
                runningState.switchCount++;
            }
        }
        else
        {
            runningState.sleepCount++;
            if (runningState.sleepCount > (curConfig.sleepTime - 1))
            {
                runningState.isWake = TRUE;
                EponPowerSavingTxShutdown(FALSE);
                runningState.sleepCount = 0;
                runningState.switchCount++;
            }
        }

        if (runningState.refreshCount == 0)
        {
            ktime_get_real_ts64(&time_value);
            time_value_first.tv_sec = time_value.tv_sec;
            time_value_first.tv_nsec = time_value.tv_nsec;
            refreshCount_first = runningState.refreshCount;
        }

        runningState.refreshCount++;

        if (((runningState.refreshCount > curConfig.refreshTime) && (curConfig.refreshTime != 0)) ||
            (isNoData == FALSE))
        {
            runningState.isRunning = FALSE;

            if ((curConfig.earlyWake) && (isNoData == FALSE))
            {
                OamCtcPowerSaveExit(SleepFailEarlyWake);
            }
            else
            {
                OamCtcPowerSaveExit(SleepFailTimeout);
            }
            EponPowerSavingTxShutdown(FALSE);
            runningState.isWake = TRUE;
            ktime_get_real_ts64(&time_value);
            PowerSavingDebug(PowerSavingDebugDefault,
                             ("\r\n exit power saving, time1 [%lld (s), %ld (ns)], refreshcount %lld,\r\n    "
                              "                time2 [%lld (s), %ld (ns)], refreshcount %lld\r\n",
                              time_value_first.tv_sec, time_value_first.tv_nsec, refreshCount_first,
                              time_value.tv_sec, time_value.tv_nsec, runningState.refreshCount));

            ext_timer_free(pwr_sleep_timer_id);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Power Saving Initialization
///
///
/// \param  None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void EponPowerSavingInit(void)
{
    memset(&curConfig, 0, sizeof(EponPowerSavingConfig));
    memset(&runningState, 0, sizeof(EponPowerSavingRunningState));
    // CTC need set refreshTime by default, but DPoE do not use this variant.
    curConfig.refreshTimeInTq = DefaultRefreshValueTq;
    curConfig.refreshTime = ConvertTqTouSec(DefaultRefreshValueTq - DefaultAdjustment);
    curConfig.earlyWake = TRUE;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Transfer power saving configration
///
///
/// \param  cfg  -- PowerSaveCfgPara
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void EponPowerSavingSetPwrSaveConfig(PowerSaveCfgPara *cfg)
{
#if defined(__AARCH64EL__)
    curConfig.refreshTime = ConvertTqTouSec(cfg->refreshTime);
#else
    if (cfg->refreshTime <= 0xFFFFFFFF)
    {
        U32 refreshTimeTmp = 0;
        refreshTimeTmp = cfg->refreshTime;
        curConfig.refreshTime = ConvertTqTouSec(refreshTimeTmp);
    }
    else
    {
#define ConvertTqTouSecLarge(tq) (((tq) + ((tq) >> 2) + ((tq) >> 4)) >> 13)
        curConfig.refreshTime = ConvertTqTouSecLarge(cfg->refreshTime);
        PowerSavingDebug(PowerSavingDebugDefault,
                         ("\r\n EponPowerSavingSetPwrSaveConfig %lld\r\n", curConfig.refreshTime));
    }
#endif
    curConfig.earlyWake = cfg->earlyWakupEnable;
    curConfig.refreshTimeInTq = cfg->refreshTime;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Get power saving configration
///
///
/// \param  cfg  -- PowerSaveCfgPara
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void EponPowerSavingGetPwrSaveConfig(PowerSaveCfgPara *cfg)
{
    cfg->earlyWakupEnable = curConfig.earlyWake;
    cfg->refreshTime = curConfig.refreshTimeInTq;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Set power saving Sleep Parameter
///
///
/// \param  sleepCtrl -- SleepCtrlPara
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void EponPowerSavingGetSleepPara(SleepCtrlPara *sleepCtrl)
{
    sleepCtrl->sleep_duration = curConfig.sleepTime;
    sleepCtrl->wake_duration = curConfig.wakeTime;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Process the sleep mode change message
///
///
/// \param  sleepCtrl -- SleepCtrlPara
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void EponPowerSavingProcess(SleepCtrlPara *sleepCtrl)
{
    U8 timerMode = EXT_TIMER_MODE_PERIODIC;

    switch (sleepCtrl->sleep_flag)
    {
    case SleepFlagEnter:
    case SleepFlagModify:
        if (runningState.isRunning == FALSE)
        {
            if (EXT_TIMER_INVALID != pwr_sleep_timer_id)
            {
                ext_timer_free(pwr_sleep_timer_id);
                EponPowerSavingTxShutdown(FALSE);
            }

            EponPowerSavingSetSleepPara(sleepCtrl);

            runningState.isRunning = TRUE;
            runningState.isWake = FALSE;
            runningState.refreshCount = 0;
            runningState.sleepCount = 0;
            runningState.wakeCount = 0;
            runningState.switchCount = 0;
            // Shutdown laser
            EponPowerSavingTxShutdown(TRUE);

            pwr_sleep_timer_id = ext_timer_alloc_only(-1, EponPowerSaveTimerHandle, 0);

            ext_timer_set_period(pwr_sleep_timer_id, (TimerUnitInuSec));
            ext_timer_set_mode(pwr_sleep_timer_id, timerMode);
            ext_timer_start(pwr_sleep_timer_id);
        }
        break;

    case SleepFlagLeave:
    default:
        if (((curConfig.earlyWake) && (EponGetRunningOamOuiType() == OuiDpoe)) ||
            (EponGetRunningOamOuiType() == OuiCtc))
        {
            runningState.isRunning = FALSE;
            ext_timer_free(pwr_sleep_timer_id);
            EponPowerSavingTxShutdown(FALSE);

            if (EponGetRunningOamOuiType() == OuiCtc)
            {
                if (runningState.isWake)
                {
                    OamCtcPowerSaveExit(SleepFailDisable);
                }
                else
                {
                    OamCtcPowerSaveExit(SleepFailEarlyWake);
                }
            }
        }

        memset(&runningState, 0, sizeof(EponPowerSavingRunningState));

        break;
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Get Power Saving running state
///
///
/// \param  state -- EponPowerSavingRunningState
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void EponPowerSavingRunningStateGet(EponPowerSavingRunningState *state)
{
    memcpy(state, &runningState, sizeof(EponPowerSavingRunningState));
}
// End of File PowerSaving.c
