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

/* A part of implementation in this file is ported from basd core: bas/vendors/shared/data_models/network/bas_network.h */

#ifndef __BAS_NETWORK_H__
#define __BAS_NETWORK_H__

#include <net/if.h>

#ifdef BRCM_WLAN
#include "bas_wifi.h"
#endif

#define NET_MAX_IF_NUM          32

/* Due to some mem reserved for upnp netdev, few ifStats may be empty. please see alloc_pwrStatsCache() */
#define IS_EMPTY_IFSTATS(ifs)  (ifs.name[0] == '\0')


typedef enum
{
    IFS_UN, /* unknown */
    IFS_UP,
    IFS_DOWN,
    IFS_MAX
} ifStatus_t;

typedef enum
{
    PWR_MOD_NA,   /* N/A */
    PWR_MOD_EN,   /* enabled */
    PWR_MOD_DIS,  /* dis-enabled */
    PWR_MOD_MAX
} pwrSavMod_t;

typedef enum
{
    IFT_UN,    /* unknown */
    IFT_GPON,
    IFT_EPON,
    IFT_ETH,
    IFT_WL,
    IFT_WAN    /* for workaround interfaces like veip0, not counted in ifNum */
} ifType_t;

typedef struct ifStats
{
    char name[IF_NAMESIZE]; /* interface name */
    ifType_t ift;
    ifStatus_t status;
    pwrSavMod_t pwrSav;  /* TODO: extend this to array if needed in future */
    uint32_t rxLineRate; /* Mbps*/
    uint32_t txLineRate; /* Mbps*/
    double   rxRate;     /* Mbps*/
    double   txRate;     /* Mbps*/
    uint64_t rxBytes;
    uint64_t txBytes;
    union
    {
#ifdef BRCM_WLAN
        wlPrivate_t wl;
#endif // BRCM_WLAN
        char dummy[4]; // TODO: replace this with real data if necessary
    }pri; /* private data */
} ifStats_t;


const char *ifStatus_str(ifStatus_t status);
int bas_get_ifNum(uint16_t *ifNum);
int bas_get_ifStats(ifStats_t *ifStats, uint16_t ifNum);

#endif /* ifndef __BAS_NETWORK_H__ */
