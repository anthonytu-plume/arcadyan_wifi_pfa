/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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

#ifndef _OMCIDB_INIT_H
#define _OMCIDB_INIT_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcicmn_defs.h"
#include "omcicust_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef void (*ETHUNI_CB)(UINT32 portIdx, OmciInvEthPortInfo *portInfoP);


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

void omciInv_initOnuInvData(void);
void omciInv_getOnuInvData(OnuInvData *onuInvDataP);

UINT16 omciInv_getTcontIdxFromMeId(UINT16 tcontMeId);

UBOOL8 omciInv_getEthPortInfo(UINT32 portIdx, OmciInvEthPortInfo *portInfoP);
UBOOL8 omciInv_getEthPortOamIdxFromIfName(const char *ifName,
  UINT32 *portIdxP);
void omciInv_initEthPortInfo(void);
UINT32 omciInv_getEthPortOamIdxFromOmciMeId(UINT16 omciEthMeId);
UINT32 omciInv_getEthPortOamIdxFromEthVeipMeId(UINT16 omciEthMeId,
  UBOOL8 pptpOnly);
void omciInv_traverseEthPorts(ETHUNI_CB actionP);
UBOOL8 omciInv_getEthUniOidByMeIdOnly(UINT16 omciEthMeId, UINT16 *oidP);
UBOOL8 omciInv_isEthUniAsVeip(UINT16 *omciEthMeIdP);
UBOOL8 omciInv_getFirstUniMeId(UINT32 phyType, UINT16 *meIdP);

UINT32 omciInv_getDsQOmciDevOffset(void);

UINT32 omciInv_getPotsPortOamIdxFromOmciMeId(UINT16 omciPotsMeId);

void mibInit_initCfgData(OmciInitSysCfg *initDataP);
void mibInit_updateRunTimeCfgData(OmciInitSysCfg *sysCfgP);
CmsRet mibInit_createDefaultMib(void);
CmsRet mibInit_addDefaultGenObject(char *objName, UINT16 omciOid,
  UINT32 meId, UINT32 setFlags);
void mibInit_postInit(void);
void mibInit_deleteMib(void);


#endif /* _OMCIDB_INIT_H */
