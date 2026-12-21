/***********************************************************************
 *
 *  Copyright (c) 2022 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:omcid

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

#ifndef _OMCIPAL_FLOW_H
#define _OMCIPAL_FLOW_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicmn_defs.h"
#include "omcipal_defs.h"
#include "omcipal_flowwrap.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef enum
{
    OWPAL_UPDTFLOW_MIN,
    OWPAL_UPDTFLOW_ANIRULE,
    OWPAL_UPDTFLOW_ANIIF,
    OWPAL_UPDTFLOW_UNIRULE,
    OWPAL_UPDTFLOW_UNIDSMCASTRULE,
    OWPAL_UPDTFLOW_ACTION,
    OWPAL_UPDTFLOW_MAX
} eOwPalUpdateFlowType;

typedef enum
{
    OWPAL_FLOWACTION_MIN,
    OWPAL_FLOWACTION_CREATE,
    OWPAL_FLOWACTION_DELETE,
    OWPAL_FLOWACTION_DELBYGEM,
    OWPAL_FLOWACTION_DELALL,
    OWPAL_FLOWACTION_TRIGGER,
    OWPAL_FLOWACTION_FLUSHTC,
    OWPAL_FLOWACTION_MAX
} OwPalFlowAction;

typedef struct
{
    OmciPhyInfo_t *aniPortP;
    OmciAniInfo_t *aniInfoP;
    OmciUniTp_t *uniPortP;
    OmciUniInfo_t *uniInfoP;
    OmciDmVlanIfNames *aniIfNames;
    OmciDmVlanIfNames *uniIfNames;
} OwPalFlowData;

typedef struct
{
    OmciEthPortType portType;
    char *lanBrgName;
    char *devInterface;
    char *vlanInterface;
} OwPalEthVlanIntf;

typedef struct
{
    OwPalFlowAction action;
    union
    {
        OwPalFlowData flowData;
        OwPalEthVlanIntf eth;
        OmciAniUniIfPair *pair;
        UINT32 anyData; /* Placeholder for initialization. */
    };
} OwPalUpdateFlowParams;

typedef enum
{
    OWPAL_GETFLOW_MIN,
    OWPAL_GETFLOW_MAX
} eOwPalGetFlowType;

typedef struct
{
    UINT32 anyData; /* Placeholder for initialization. */
} OwPalGetFlowParams;


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCIPAL_FLOW_H */
