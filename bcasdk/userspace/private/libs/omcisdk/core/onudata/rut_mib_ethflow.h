/***********************************************************************
 *
 *  Copyright (c) 2021 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:omcid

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

#ifndef _RUT_MIB_ETHFLOW_H
#define _RUT_MIB_ETHFLOW_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcicust_defs.h"
#include "omci_dm_defs.h"
#include "omciflow_defs.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define rutMib_updateAniEthFlowOnMatch(_dir, _uf, _df, _lp, _ef) \
{ \
    if (rutMib_isPathFlowMatched((_lp)->serviceType, _dir, _uf, \
      &((_ef)->uniFlow)) == TRUE) \
    { \
        rutMib_updateAniEthFlow(_lp, _df, _ef); \
    } \
}

#define rutMib_updateUniEthFlowOnMatch(_dir, _uf, _df, _lp, _ef) \
{ \
    if (rutMib_isPathFlowMatched((_lp)->serviceType, _dir, _df, \
      &((_ef)->aniFlow)) == TRUE) \
    { \
        rutMib_updateUniEthFlow(_uf, _ef); \
    } \
}


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

UBOOL8 rutMib_isPathFlowMatched(OmciGponWanServiceType serviceType,
  OmciFLowDirection dir, OmciPathFlow_t *pathFlowP, OmciEthFlow *srcFlowP);
void rutMib_updateAniEthFlow(GponWanLinkParams *linkParamsP,
  OmciPathFlow_t *pathFlowDsP, OmciEthFlows *ethFlowsP);
void rutMib_updateUniEthFlow(OmciPathFlow_t *pathFlowUsP,
   OmciUniEthFlow *ethFlowP);

UINT32 rutMib_getOmciL2EthFlows(OmciEthFlows *ethFlowsP);
void rutMib_dumpEthFlows(OmciEthFlows *ethFlowsP);

void omciDebug_getOmciL2EthFlows(UINT16 oid, UINT16 meId, OmciEthFlowDir dir,
  UINT16 etherType, UINT16 dscp, UINT8 nbrOfTags, UINT8 pbits0, UINT8 dei0,
  UINT16 vid0, UINT8 pbits1, UINT8 dei1, UINT16 vid1);


#endif /* _RUT_MIB_ETHFLOW_H */
