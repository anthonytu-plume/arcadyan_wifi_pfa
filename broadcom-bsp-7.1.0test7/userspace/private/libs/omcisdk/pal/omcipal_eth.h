/***********************************************************************
 *
 *  Copyright (c) 2019 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:omcid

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
 *
 ************************************************************************/

#ifndef _OMCIPAL_ETH_H
#define _OMCIPAL_ETH_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicmn_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef struct
{
    struct
    {
        int linkState;
        int speed;
        int duplex;
        int phycfg;
    } raw;
    struct
    {
        UINT8 speed;
        UINT8 duplex;
        UINT8 unitType;
        UINT8 portState;
    } omci;
} EthUniStatus;

typedef enum
{
    OWPAL_UPDTETH_MIN,
    OWPAL_UPDTETH_ADMINMODE,
    OWPAL_UPDTETH_ADC,
    OWPAL_UPDTETH_LOOPBACK,
    OWPAL_UPDTETH_MTU,
    OWPAL_UPDTETH_MAX
} eOwPalUpdateEthType;

typedef struct
{
    UINT32 adminState;
    UINT32 adc;
    UINT32 lpbkCfg;
    UINT32 mtu;
    UINT32 anyData;
} OwPalUpdateEthParams;

typedef enum
{
    OWPAL_GETETH_MIN,
    OWPAL_GETETH_STATUS,
    OWPAL_GETETH_UNIQMAP,
    OWPAL_GETETH_IFNAME,
    OWPAL_GETETH_VIFNAME,
    OWPAL_GETETH_MAX
} eOwPalGetEthType;

typedef struct
{
    UINT32 devIdx;
    char *ifNameP;
    UINT32 ifNameLen;
} OmciIfNameData;

typedef struct
{
    UINT32 altQueueMap;
    EthUniStatus uniStatus;
    OmciIfNameData vifName;
} OwPalGetEthParams;


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

void owpal_eth_initModule(void);
void owpal_eth_reset(void);
void owpal_eth_exit(void);

BcmRet owpal_eth_setAdminState(UINT32 portIdx, UINT32 adminState);
BcmRet owpal_eth_setAutoDetectCode(UINT32 portIdx, UINT32 adc);
BcmRet owpal_eth_setLoopback(UINT32 portIdx, UINT32 lpbkCfg);
BcmRet owpal_eth_setMtu(UINT32 portIdx, UINT32 mtu);
BcmRet owpal_eth_getStatus(UINT32 portIdx, EthUniStatus *statusP);
void owpal_eth_getUniQueueMap(UINT32 *altQueueMapP);

int owpal_eth_getUniIfName(UINT32 portIdx, char *ifName, UINT32 ifNameLen);
int owpal_eth_getVirtualIfName(UINT32 portIdx, UINT32 devIdx, char *ifName,
  UINT32 ifNameLen);


#endif /* _OMCIPAL_ETH_H */
