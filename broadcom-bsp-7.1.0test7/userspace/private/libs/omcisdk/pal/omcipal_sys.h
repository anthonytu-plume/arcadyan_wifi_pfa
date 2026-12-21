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

#ifndef _OMCIPAL_SYS_H
#define _OMCIPAL_SYS_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicmn_defs.h"
#include "omcipal_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef enum
{
    OWPAL_UPDTSYS_MIN,
    OWPAL_UPDTSYS_MIBRESETSTATE,
    OWPAL_UPDTSYS_MAX
} eOwPalUpdateSysType;

typedef struct
{
    UBOOL8 mibResetState;
} OwPalUpdateSysParams;

typedef enum
{
    OWPAL_GETSYS_MIN,
    OWPAL_GETSYS_CPSN,
    OWPAL_GETSYS_BASEMAC,
    OWPAL_GETSYS_REBOOTREASON,
    OWPAL_GETSYS_INITCONF,
    OWPAL_GETSYS_MFGDATA,
    OWPAL_GETSYS_MAX
} eOwPalGetSysType;

typedef struct
{
    OmciCircuitPackType type;
    char buf[BUFLEN_16 + 1];
} OwPalCircuitPackSerialNum;

typedef struct
{
    OMCICONF_UPDT_CALLBACK cbFuncP;
    OmciSysConf **omciConfPP;
} OwPalGetInitSysConf;

typedef union
{
    OwPalCircuitPackSerialNum cpSn;
    UINT8 macAddr[MAC_ADDR_LEN];
    OmciLatestRestartReason rebootReason;
    OwPalGetInitSysConf initSysconf;
    OmciMfgData mfgData;
} OwPalGetSysParams;


/* ---- Macro API definitions --------------------------------------------- */

#define isPalOmciMibResetInProgress() owpal_getOmciMibResetState()


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

void owpal_setOmciMibResetState(UBOOL8 state);
UBOOL8 owpal_getOmciMibResetState(void);


#endif /* _OMCIPAL_SYS_H */
