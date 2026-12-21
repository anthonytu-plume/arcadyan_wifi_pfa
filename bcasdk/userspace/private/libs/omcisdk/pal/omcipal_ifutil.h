/***********************************************************************
 *
 *  Copyright (c) 2020 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:omcid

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

#ifndef _OMCIPAL_IFUTIL_H
#define _OMCIPAL_IFUTIL_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicmn_defs.h"
#include "omci_dm_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef struct
{
    char *ifNameP;
    UBOOL8 isShared; /* TRUE: visible to Gateway, FALSE: exclusive to OMCI. */
} OmciIfOwnerInfo;

typedef void (*PAL_ETHUNICB)(OmciUniTp_t *uniPortP, char *ifNameP);


/* ---- Macro API definitions --------------------------------------------- */

/* Add an interface ethx to the default LAN bridge. */
#define palUtil_addIfToLanBrg(_devIfname) \
{ \
    char cmd[BUFLEN_128] = {0}; \
 \
    snprintf(cmd, sizeof(cmd), "brctl addif %s %s >/dev/null 2>&1", \
      palGetLanBrgName(), _devIfname); \
    palSystemAction("omci_pal", cmd); \
}

/* Move an interface ethx out of the default LAN bridge. */
#define palUtil_removeIfFromLanBrg(_devIfname) \
{ \
    char cmd[BUFLEN_128] = {0}; \
 \
    snprintf(cmd, sizeof(cmd), "brctl delif %s %s >/dev/null 2>&1", \
      palGetLanBrgName(), _devIfname); \
    palSystemAction("omci_pal", cmd); \
}


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

SINT32 palUtil_getInterfaceIndex(const char *ifName);
BcmRet palUtil_addInterfaceToBridge(const char *ifName, const char *toBridge);
UBOOL8 palUtil_isInterfaceUp(const char *ifName);
BcmRet palUtil_getEthUniIfName(UINT32 portIdx, OmciIfName *ifNameP);

void palUtil_initOmciManagedDevNames(void);
UINT32 palUtil_getOmciDomainDevNum(void);
OmciIfOwnerInfo *palUtil_getOmciDomainDevNames(void);
void palUtil_traverseOmciManagedEthPorts(PAL_ETHUNICB cbFuncP);
void palUtil_debugDumpOmciManagedDevNames(void);


#endif /* _OMCIPAL_IFUTIL_H */
