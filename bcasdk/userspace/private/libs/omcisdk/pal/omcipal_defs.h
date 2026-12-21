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

#ifndef _OMCIPAL_DEFS_H
#define _OMCIPAL_DEFS_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicmn_defs.h"
#include "omcicust_defs.h"
#include "omciflow_defs.h"
#include "omciutl_misc.h"


/* ---- Constants and Types ----------------------------------------------- */

/*
 * One entry per PAL source module. Used by omcipal_perf and any future
 * module that needs to identify a PAL subsystem generically.
 */
typedef enum
{
    OMCIPAL_MOD_MIN     = 0,
    OMCIPAL_MOD_TM      = OMCIPAL_MOD_MIN,
    OMCIPAL_MOD_GPON    = 1,
    OMCIPAL_MOD_ETH     = 2,
    OMCIPAL_MOD_IF      = 3,
    OMCIPAL_MOD_L2DATA  = 4,
    OMCIPAL_MOD_SYS     = 5,
    OMCIPAL_MOD_FLOW    = 6,
    OMCIPAL_MOD_MAX     = 7
} eOmciPalMod;

/*
 * Initializer for a string array indexed by eOmciPalMod.
 * Must stay in sync with the enum above.
 */
#define OMCIPAL_MOD_NAMES \
{ \
    "TM",     \
    "GPON",   \
    "ETH",    \
    "IF",     \
    "L2DATA", \
    "SYS",    \
    "FLOW",   \
}

typedef struct
{
    /* Linux bridge forwarding mask setting. */
    UINT32 brgFwdMask;
    /* "Multicast host control" mode. */
    UBOOL8 mcastHostCtrlMode;
    /* Name of the default lan-side bridge owned by Gateway. */
    char lanBrgName[OMCI_IFNAME_LEN];
    /* QoS ownership and the QID/priority scheme. */
    UINT32 qosTmOwner;
    UINT32 qosQueueMap;

    UINT32 numberOfDSQueuesPerUni;

    UINT32 ethUniNumHw;
    OmciInvEthPortInfo ethPortInfo[OMCI_PHY_ETH_PORT_MAX];

    OmciXponCfgParams xponCfg;

    /* Callback functions. */

    /*
     * Use pathflow parser callback function. The reason to use callback
     * instead of passing a pathflow table in OMCI PAL API is because
     * OmciPathFlow_t structure size is relatively big, therefore the
     * pathflow table can be large when multiplying by total number of
     * flow entries.
     */
    CmsRet (*extractPathFlows)(UINT16 inputTpid, UINT16 outputTpid,
      UINT8 vlanDsMode, UBOOL8 mapperDsMode, OmciExtVlanTagOper_t *tagRuleP,
      UINT8 fwdOper, OmciVlanTciFilter_t *vlanTciP, UINT8 mapperPbits,
      OmciPathFlow_t *pathFlowUsP, OmciPathFlow_t *pathFlowDsP);

    void (*systemActionCb)(char *taskP, char *cmdP);
    void (*traceCb)(OmciDebugModule module, const char *subModuleNameP,
      const char *funcNameP, const char *formatP, ...);
} OwPalSysInitCfg;

typedef struct
{
    /*
     * The omciMibResetState in the OMCI meta data is for the OMCISDK Core,
     * and it is not accessible by PAL. The definition here is PAL specific,
     * and can be used for cases that one particular PAL implementation
     * may take advantage of the state. For example, Linux tc-based
     * implementation may use the state for better performance.
     */
    UBOOL8 omciMibResetState;
} OwPalSysStatus;

/* QoS end-point (scheduler) type. */
typedef enum
{
    OWPAL_TM_ENDPT_TYPE_MIN,
    OWPAL_TM_ENDPT_TYPE_TCONT = OWPAL_TM_ENDPT_TYPE_MIN,
    OWPAL_TM_ENDPT_TYPE_UNI,
    OWPAL_TM_ENDPT_TYPE_MAX
} OwPalTmEndPtType;

/*
 * When endPtType is UNI, and phyPort is OMCI_PHY_VEIP, linkedPort
 * specifies the ETH UNI associated with the VEIP. This is useful
 * for cases (such as BBF.247 for ONU/RG) where the OMCI QoS
 * configuration on VEIP needs to be applied to a physical ETH UNI.
 *
 * For example, with the following configuration, the linkedPort
 * of VEIP will be OMCI_PHY_ETHERNET/2.
 *
 * OAM IDX  PHY  TYPE  CLASS   MEID
 * -------- --- ----- ------ ------
 *      0   ETH   ONT   PPTP 0x0101
 *      1   ETH   ONT   PPTP 0x0102
 *      2   ETH    RG   VEIP 0x0401
 *      3   ETH    RG   VEIP 0x0401
 */
typedef struct
{
    OwPalTmEndPtType endPtType;
    OmciPhyInfo_t phyPort;
    OmciPhyInfo_t linkedPort;
} OwPalTmEndPtInfo;

typedef OmciBrgId OwPalBrgId;

typedef struct
{
    OwPalBrgId brgId;
    OmciPhyInfo_t phyPort;
} OwPalBrgPort;

/* Used as a resource key. */
typedef union
{
    OmciGenRcId genId;
    OmciPhyInfo_t phyPort;
    OmciGenRcIdAni ani;
    OwPalTmEndPtInfo endPt;
    OwPalBrgId brgId;
    OwPalBrgPort brgPort;
    char *ifNameP;
} OwPalResourceId;

#define PAL_RCID_INITIALIZER    {.genId.rcType = 0, .genId.rcId = 0}


/* ---- Macro API definitions --------------------------------------------- */

#define setEthRcId(_rcId, _portIdx) \
{ \
    (_rcId).phyPort.phyType = OMCI_PHY_ETHERNET; \
    (_rcId).phyPort.phyId = (_portIdx); \
}

#define setGponRcId(_rcId, _portIdx) \
{ \
    (_rcId).phyPort.phyType = OMCI_PHY_GPON; \
    (_rcId).phyPort.phyId = (_portIdx); \
}

#define setTcontRcId(_rcId, _tcontIdx) \
{ \
    (_rcId).ani.rcType = OMCI_RCTYPE_ANI_TCONT; \
    (_rcId).ani.rcId = (_tcontIdx); \
}

#define setTcontTmRcId(_rcId, _tcontIdx) \
{ \
    (_rcId).endPt.endPtType = OWPAL_TM_ENDPT_TYPE_TCONT; \
    (_rcId).endPt.phyPort.phyType = OMCI_PHY_TCONT; \
    (_rcId).endPt.phyPort.phyId = (_tcontIdx); \
}

#define setGemRcId(_rcId, _gemPortId) \
{ \
    (_rcId).ani.rcType = OMCI_RCTYPE_ANI_GEM; \
    (_rcId).ani.rcId = (_gemPortId); \
}


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCIPAL_DEFS_H */
