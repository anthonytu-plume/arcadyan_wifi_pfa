/*****************************************************************************
 *
 *  Copyright (c) 2025  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2025:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
*********************************************************************/

#ifndef __POWER_VENDOR_H__
#define __POWER_VENDOR_H__

#include "bas_network.h"


typedef enum
{
    PWR_STATE_MIN,
    PWR_STATE_UNKNOWN  = PWR_STATE_MIN,
    PWR_STATE_ACTIVE,
    PWR_STATE_ACTIVE_LP,
    PWR_STATE_STANDBY,
    PWR_STATE_DEEP_SLEEP,
    PWR_STATE_MAX
} pwrState_t;

typedef enum
{
    CORE_DVFS_MIN,
    CORE_DVFS_UNKNOWN  = CORE_DVFS_MIN,
    CORE_DVFS_BASE,
    CORE_DVFS_FULL,
    CORE_DVFS_MAX
} coreDvfs_t;


bool isPowerMeterPresent(void);
float get_power(void);
float get_current(void);
float get_voltage(void);
int get_dsTime(uint64_t *time);
bool is_dsBoot(void);
pwrState_t get_pwrState(void);
coreDvfs_t get_coreDvfsMode(void);
pwrSavMod_t get_ifPwrMode(const char *ifName, ifType_t ift);
const char *pwrSavState_str(pwrState_t state);
const char *coreDvfsMode_str(coreDvfs_t mode);
const char *pwrSavMode_str(pwrSavMod_t mode);
const char *pwrSavType_str(ifType_t ift);

#endif /* ifndef __POWER_VENDOR_H__ */
