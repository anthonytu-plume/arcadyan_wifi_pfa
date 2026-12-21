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
// \file Nco.c
// \brief Numerically Control Oscillator module definition
//
// This module implements the Numerically Control Oscillator which is used to
// drive the clock transport feature.
//
////////////////////////////////////////////////////////////////////////////////

#include "Teknovus.h"
#include "Nco.h"
#include "PonConfigDb.h"
#include "drv_epon_nco_addr_ag.h"
#if defined(EPON_NX25G_SUPPORT)
#include "drv_clk_out_gpon_nco_ag.h"
#endif

// NCO gains: - use higher gains when unsynced to let NCO move faster
//            - use lower gains when synced because the NCO needn't move quickly
//              to follow the OLT and low gains minimizes our own drift in case
//              of missed or infrequent sync messages.
#define UnsyncedNcoIntGainVal   0x1c0
#define UnsyncedNcoPropGainVal  0xc
#define SyncedNcoIntGainVal     0x70  // x/4 for now
#define SyncedNcoPropGainVal    0x3   // x/4 for now

static U32 EponNcoGetCurPeriodCount(void)
{
    U32 periodcnt;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_nco_addr_nco_period_cnt_get(&periodcnt);
    return periodcnt;
}

#if defined(EPON_NX25G_SUPPORT)
static U32 Nx25GNcoGetCurPeriodCount(void)
{
    U32 periodcnt;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_gpon_nco_addr_gpon_nco_period_cnt_get(&periodcnt);
    return periodcnt;
}
#endif

U32 NcoGetCurPeriodCount(void)
{
#if defined(EPON_NX25G_SUPPORT)
    if (PonCfgDbGetDnRate() == LaserRate25G)
    {
        return Nx25GNcoGetCurPeriodCount();
    }
    else
#endif
    {
        return EponNcoGetCurPeriodCount();
    }
}

static void EponNcoSetCfgReset(Bool flag)
{
    nco_addr_nco_cfg nco_cfg;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_nco_addr_nco_cfg_get(&nco_cfg);

    if (flag)
        nco_cfg.cfgncoclr = TRUE;
    else
        nco_cfg.cfgncoclr = FALSE;

    drv_error += ag_drv_nco_addr_nco_cfg_set(&nco_cfg);
}

#if defined(EPON_NX25G_SUPPORT)
static void Nx25GNcoSetCfgReset(Bool flag)
{
    gpon_nco_addr_gpon_nco_cfg nco_cfg;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_gpon_nco_addr_gpon_nco_cfg_get(&nco_cfg);

    if (flag)
        nco_cfg.cfgncoclr = TRUE;
    else
        nco_cfg.cfgncoclr = FALSE;

    drv_error += ag_drv_gpon_nco_addr_gpon_nco_cfg_set(&nco_cfg);
}
#endif

void NcoSetCfgReset(Bool flag)
{
#if defined(EPON_NX25G_SUPPORT)
    if (PonCfgDbGetDnRate() == LaserRate25G)
    {
        Nx25GNcoSetCfgReset(flag);
    }
    else
#endif
    {
        EponNcoSetCfgReset(flag);
    }
}

void NcoKeepIntPerInt(void)
{
}

static void EponNcoSetIntPerInt(U32 value)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_nco_addr_nco_center_frequency_set(value);
}

#if defined(EPON_NX25G_SUPPORT)
static void Nx25GNcoSetIntPerInt(U32 value)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_gpon_nco_addr_gpon_nco_center_frequency_set(value);
}
#endif

void NcoSetIntPerInt(U32 value)
{
#if defined(EPON_NX25G_SUPPORT)
    if (PonCfgDbGetDnRate() == LaserRate25G)
    {
        Nx25GNcoSetIntPerInt(value);
    }
    else
#endif
    {
        EponNcoSetIntPerInt(value);
    }
}

static void EponNcoSetGainSync(BOOL sync)
{
    U16 ncoIntGainVal = UnsyncedNcoIntGainVal;
    U16 ncoPropGainVal = UnsyncedNcoPropGainVal;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    if (sync)
    {
        ncoIntGainVal = SyncedNcoIntGainVal;
        ncoPropGainVal = SyncedNcoPropGainVal;
    }

    drv_error += ag_drv_nco_addr_nco_int_gain_set(ncoIntGainVal);
    drv_error += ag_drv_nco_addr_nco_pro_gain_set(ncoPropGainVal);
}

#if defined(EPON_NX25G_SUPPORT)
static void Nx25GNcoSetGainSync(BOOL sync)
{
    U16 ncoIntGainVal = UnsyncedNcoIntGainVal;
    U16 ncoPropGainVal = UnsyncedNcoPropGainVal;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    if (sync)
    {
        ncoIntGainVal = SyncedNcoIntGainVal;
        ncoPropGainVal = SyncedNcoPropGainVal;
    }

    drv_error += ag_drv_gpon_nco_addr_gpon_nco_int_gain_set(ncoIntGainVal);
    drv_error += ag_drv_gpon_nco_addr_gpon_nco_pro_gain_set(ncoPropGainVal);
}
#endif

void NcoSetGainSync(BOOL sync)
{
#if defined(EPON_NX25G_SUPPORT)
    if (PonCfgDbGetDnRate() == LaserRate25G)
    {
        Nx25GNcoSetGainSync(sync);
    }
    else
#endif
    {
        EponNcoSetGainSync(sync);
    }
}

static void EponClearSyncInterrupt(void)
{
    bdmf_boolean intnoncosync;
    bdmf_boolean intnoxifpps;
    bdmf_boolean intnolifpps;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_nco_addr_nco_int_get(&intnoncosync, &intnoxifpps, &intnolifpps);

    intnoncosync = TRUE;
    drv_error += ag_drv_nco_addr_nco_int_set(intnoncosync, intnoxifpps, intnolifpps);
}

#if defined(EPON_NX25G_SUPPORT)
static void Nx25GClearSyncInterrupt(void)
{
    gpon_nco_addr_gpon_nco_int nco_int;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_gpon_nco_addr_gpon_nco_int_get(&nco_int);

    nco_int.intnoncosync = TRUE;
    drv_error += ag_drv_gpon_nco_addr_gpon_nco_int_set(&nco_int);
}
#endif

void ClearSyncInterrupt(void)
{
#if defined(EPON_NX25G_SUPPORT)
    if (PonCfgDbGetDnRate() == LaserRate25G)
    {
        Nx25GClearSyncInterrupt();
    }
    else
#endif
    {
        EponClearSyncInterrupt();
    }
}

static BOOL EponSyncLocked(void)
{
    bdmf_boolean intnoncosync;
    bdmf_boolean intnoxifpps;
    bdmf_boolean intnolifpps;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_nco_addr_nco_int_get(&intnoncosync, &intnoxifpps, &intnolifpps);

    if (intnoncosync)
    {
        return FALSE;
    }
    else
    {
        return TRUE;
    }
}

#if defined(EPON_NX25G_SUPPORT)
static BOOL Nx25GSyncLocked(void)
{
    gpon_nco_addr_gpon_nco_int nco_int;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_gpon_nco_addr_gpon_nco_int_get(&nco_int);

    if (nco_int.intnoncosync)
    {
        return FALSE;
    }
    else
    {
        return TRUE;
    }
}
#endif

////////////////////////////////////////////////////////////////////////////////
/// syncLocked
/// \brief test the NcoInterrupt register to determine whether we are in sync
///
/// Note: the NcoInterrupt register goes high when sync is not locked.
///
/// Parameters:
/// \param none
///
/// \return
/// Bool true if sync has not been lost.
////////////////////////////////////////////////////////////////////////////////
BOOL SyncLocked(void)
{
#if defined(EPON_NX25G_SUPPORT)
    if (PonCfgDbGetDnRate() == LaserRate25G)
    {
        return Nx25GSyncLocked();
    }
    else
#endif
    {
        return EponSyncLocked();
    }
}

static void EponNcoSet1PpsHalfPeriod(U32 period)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_nco_addr_nco_1pps_half_set(period);
}

#if defined(EPON_NX25G_SUPPORT)
static void Nx25GNcoSet1PpsHalfPeriod(U32 period)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_gpon_nco_addr_gpon_nco_1pps_half_set(period);
}
#endif

////////////////////////////////////////////////////////////////////////////////
/// NcoSet1PpsHalfPeriod - Set 1PPS half period value
///
/// This function programs the half period (duty cycle) of the of the 1PPS.
/// The duty cycle is the amount of time in 100ns increments the pulse should
/// be high for each 1 second clock.
///
// Parameters:
/// \param period Half period value in 100ns time quanta
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void NcoSet1PpsHalfPeriod(U32 period)
{
#if defined(EPON_NX25G_SUPPORT)
    if (PonCfgDbGetDnRate() == LaserRate25G)
    {
        Nx25GNcoSet1PpsHalfPeriod(period);
    }
    else
#endif
    {
        EponNcoSet1PpsHalfPeriod(period);
    }
} // NcoSet1PpsHalfPeriod

static void EponNcoInit(NcoSrc input)
{
    nco_addr_nco_cfg nco_cfg;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    nco_cfg.cfgbypass = 0;
    nco_cfg.cfgsrcout = NcoSrcNco;
    nco_cfg.cfgsrcin = input;
    nco_cfg.cfgncoclr = TRUE;
    nco_cfg.cfgsrcout10mhz = 0;

    drv_error += ag_drv_nco_addr_nco_cfg_set(&nco_cfg);
}

#if defined(EPON_NX25G_SUPPORT)
static void Nx25GNcoInit(NcoSrc input)
{
    gpon_nco_addr_gpon_nco_cfg nco_cfg;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    nco_cfg.cfgbypass = 0;
    nco_cfg.cfgsrcout = NcoSrcNco;
    nco_cfg.cfgsrcin = input;
    nco_cfg.cfgncoclr = TRUE;
    nco_cfg.cfgengpiodebnc = FALSE;

    drv_error += ag_drv_gpon_nco_addr_gpon_nco_cfg_set(&nco_cfg);
}
#endif

////////////////////////////////////////////////////////////////////////////////
/// NcoInit - Initialize NCO Module
///
/// This function initialized the Numerically Control Oscillator module,
/// disabling the module by default and holding it in reset.
///
// Parameters:
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void NcoInit(NcoSrc input)
{
// We only want this code to be called once.  After the NCO has been put
// into XIF mode we do not want to take it out or the NCO will kick on
// and cause the clock to drift.  When the NCO gain is corrected this
// function can be called every init cycle.  ASIC is supposed to add a
// function to block the clock output, having that feature would also
// allow this function to be called in all cases.
#if defined(EPON_NX25G_SUPPORT)
    if (PonCfgDbGetDnRate() == LaserRate25G)
    {
        Nx25GNcoInit(input);
    }
    else
#endif
    {
        EponNcoInit(input);
    }
}
// End of file Nco.c
