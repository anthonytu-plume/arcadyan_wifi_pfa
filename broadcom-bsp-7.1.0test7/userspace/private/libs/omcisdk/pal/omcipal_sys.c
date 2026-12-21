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

/*****************************************************************************
*    Description:
*
*      The implementation of Platform Adaptation Layer (PAL) for system-wide
*      configurations.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omcicust_defs.h"
#include "owsvc_api.h"
#include "ctlutils_api.h"
#include "omcipal_api.h"
#include "omcipal_util.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

/* Trace. */
#define palSysTrace(fmt, arg...) \
  omciPalTrace(OMCI_DEBUG_MODULE_PAL, "palsys", __FUNCTION__, fmt, ##arg)


/* ---- Private Function Prototypes --------------------------------------- */

void owpal_sys_initModule(void);
void owpal_sys_reset(void);
void owpal_sys_exit(void);


/* ---- Private Variables ------------------------------------------------- */

/* Access serialized by top-level OMCI MIB lock (see omcimib_wrap.h). */
OwPalSysInitCfg palInitCfg;
static OwPalSysStatus palStatus = {FALSE};


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  _owpal_init
*  PURPOSE:   PAL initialization.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void _owpal_init(void)
{
    palSysTrace("\n");

    owpal_sys_initModule();
    owpal_if_initModule();
    owpal_tm_initModule();
    owpal_gpon_initModule();
    owpal_eth_initModule();
    owpal_l2data_initModule();
    owpal_rule_initModule();
}

/*****************************************************************************
*  FUNCTION:  _owpal_reinit
*  PURPOSE:   PAL re-initialization after the OMCI process obtains settings.
*  PARAMETERS:
*      sysInitCfgP - pointer to the initialization control data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void _owpal_reinit(const OwPalSysInitCfg *sysInitCfgP)
{
    palSysTrace("\n");

    if (sysInitCfgP == NULL)
    {
        omciLog_error("sysInitCfgP is NULL");
        return;
    }

    memcpy(&palInitCfg, sysInitCfgP, sizeof(OwPalSysInitCfg));

    owpal_if_reinit();

    owpal_l2data_reinit();

    owpal_rule_reinit();
}

/*****************************************************************************
*  FUNCTION:  _owpal_reset
*  PURPOSE:   Additional actions when OMCI is restored to default.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void _owpal_reset(void)
{
    palSysTrace("\n");

    owpal_sys_reset();
    owpal_if_reset();
    owpal_tm_reset();
    owpal_gpon_reset();
    owpal_eth_reset();
    owpal_l2data_reset();
    owpal_rule_reset();
}

/*****************************************************************************
*  FUNCTION:  _owpal_exit
*  PURPOSE:   Additional actions when the OMCI process exits.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void _owpal_exit(void)
{
    palSysTrace("\n");

    owpal_sys_exit();
    owpal_if_exit();
    owpal_tm_exit();
    owpal_gpon_exit();
    owpal_eth_exit();
    owpal_l2data_exit();
    owpal_rule_exit();
}

/*****************************************************************************
*  FUNCTION:  _owpal_start
*  PURPOSE:   Final actions to start OMCISDK (the OMCI process is ready).
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void _owpal_start(void)
{
    owpal_gpon_start(&(palInitCfg.xponCfg));
}

/*****************************************************************************
*  FUNCTION:  owpal_sys_initModule
*  PURPOSE:   PAL System module initialization.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_sys_initModule(void)
{
    palSysTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_sys_reset
*  PURPOSE:   Additional actions when OMCI is restored to default.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void owpal_sys_reset(void)
{
    palSysTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_sys_exit
*  PURPOSE:   Additional actions when the OMCI process exits.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void owpal_sys_exit(void)
{
    palSysTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_setOmciMibResetState
*  PURPOSE:   Set PAL OMCI MIB reset state.
*  PARAMETERS:
*      state - TRUE: MIB reset starts. FALSE: MIB reset ends.
*  RETURNS:
*      None.
*  NOTES:
*      The OMCI MIB reset setting and checking is to avoid the repetitive
*      and time consuming operations triggered by the ME deletion.
*****************************************************************************/
void owpal_setOmciMibResetState(UBOOL8 state)
{
    palStatus.omciMibResetState = state;

    palSysTrace("state=%d\n", state);
}

/*****************************************************************************
*  FUNCTION:  owpal_getOmciMibResetState
*  PURPOSE:   Get PAL OMCI MIB reset state.
*  PARAMETERS:
*      None.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 owpal_getOmciMibResetState(void)
{
    return palStatus.omciMibResetState;
}

/*****************************************************************************
*  FUNCTION:  _owpal_updateSys
*  PURPOSE:   OMCI PAL update operations.
*  PARAMETERS:
*      updateType - update type.
*      rcIdP - pointer to resource id.
*      paramsP - pointer to update parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet _owpal_updateSys(eOwPalUpdateSysType updateType,
  OwPalResourceId *rcIdP __attribute__((unused)),
  OwPalUpdateSysParams *paramsP)
{
    BcmRet ret = BCMRET_SUCCESS;
    OMCIPAL_PERF_START();

    retOnInvalidArg(paramsP);

    switch (updateType)
    {
        case OWPAL_UPDTSYS_MIBRESETSTATE:
        {
            owpal_setOmciMibResetState(paramsP->mibResetState);
            break;
        }
        default:
        {
            omciLog_error("Unknown updateType=%d", updateType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    OMCIPAL_PERF_END(OMCIPAL_MOD_SYS);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  _owpal_getSys
*  PURPOSE:   OMCI PAL get operations.
*  PARAMETERS:
*      getType - get type.
*      rcIdP - pointer to resource id.
*      paramsP - pointer to get parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet _owpal_getSys(eOwPalGetSysType getType,
  OwPalResourceId *rcIdP __attribute__((unused)),
  OwPalGetSysParams *paramsP)
{
    BcmRet ret = BCMRET_SUCCESS;
    OMCIPAL_PERF_START();

    retOnInvalidArg(paramsP);

    switch (getType)
    {
        case OWPAL_GETSYS_CPSN:
        {
            owpal_eqpt_getCircuitPackSerialNum(&(paramsP->cpSn));
            break;
        }
        case OWPAL_GETSYS_BASEMAC:
        {
            ret = owpal_eqpt_getBaseMacAddr(paramsP->macAddr);
            break;
        }
        case OWPAL_GETSYS_REBOOTREASON:
        {
            ret = owpal_eqpt_getLatestRebootReason(&(paramsP->rebootReason));
            break;
        }
        case OWPAL_GETSYS_INITCONF:
        {
            ret = owpal_conf_init(paramsP->initSysconf.cbFuncP,
              paramsP->initSysconf.omciConfPP);
            break;
        }
        case OWPAL_GETSYS_MFGDATA:
        {
            ret = owpal_eqpt_getMfgData(&(paramsP->mfgData));
            break;
        }
        default:
        {
            omciLog_error("Unknown getType=%d", getType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    OMCIPAL_PERF_END(OMCIPAL_MOD_SYS);
    return ret;
}
