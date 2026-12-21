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

#ifndef _OMCIPAL_IF_H
#define _OMCIPAL_IF_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicmn_defs.h"
#include "bcm_retcodes.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef enum
{
    OWPAL_UPDTIF_MIN,
    OWPAL_UPDTIF_BRGIF,
    OWPAL_UPDTIF_ADMINMODE,
    OWPAL_UPDTIF_MAX
} eOwPalUpdateIfType;

typedef struct
{
    UBOOL8 adminMode;
    OmciObjectAction action;
} OwPalUpdateIfParams;

typedef enum
{
    OWPAL_GETIF_MIN,
    OWPAL_GETIF_IFNAME,
    OWPAL_GETIF_VIFNAME,
    OWPAL_GETIF_UNIVIFNAMES,
    OWPAL_GETIF_STATUS,
    OWPAL_GETIF_MAX
} eOwPalGetIfType;

typedef struct
{
    OwPalBrgId brgId;   /* Input. */
    UINT32 devId;       /* Input. */
    char *ifNameP;
    UBOOL8 isExisted;
    OmciDmVlanIfNames portIfNames;
} OwPalGetIfParams;


/* ---- Macro API definitions --------------------------------------------- */

#define owpal_ifUp(ifName)   owpal_if_setInterfaceState(ifName, TRUE)
#define owpal_ifDown(ifName) owpal_if_setInterfaceState(ifName, FALSE)


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

void owpal_if_initModule(void);
void owpal_if_reset(void);
void owpal_if_reinit(void);
void owpal_if_exit(void);

UBOOL8 owpal_if_isInterfaceExisted(const char *ifName);
BcmRet owpal_if_addBridgeInterface(const char *ifName);
BcmRet owpal_if_deleteBridgeInterface(const char *ifName);
BcmRet owpal_if_getInterfaceName(OmciPhyType phyType, UINT32 phyId,
  char **ifNameP);
BcmRet owpal_if_getVirtualInterfaceName(OmciPhyType phyType, UINT32 phyId,
  UINT32 devId, char **virtualName);
BcmRet owpal_if_getUniVlanInterfaces(OmciUniTp_t *uniPortP, OwPalBrgId *brgIdP,
  OmciDmVlanIfNames *ifNamesP);
BcmRet owpal_if_setInterfaceState(const char *ifName, UBOOL8 up);


#endif /* _OMCIPAL_IF_H */
