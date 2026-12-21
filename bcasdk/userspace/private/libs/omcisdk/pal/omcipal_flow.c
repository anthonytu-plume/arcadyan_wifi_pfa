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
#include "omcipal_flow.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  _owpal_updateFlow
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
BcmRet _owpal_updateFlow(eOwPalUpdateFlowType updateType,
  OwPalResourceId *rcIdP __attribute__((unused)),
  OwPalUpdateFlowParams *paramsP)
{
    BcmRet ret = BCMRET_SUCCESS;
    OMCIPAL_PERF_START();

    retOnInvalidArg(paramsP);

    switch (updateType)
    {
        case OWPAL_UPDTFLOW_ANIRULE:
        {
            switch (paramsP->action)
            {
                case OWPAL_FLOWACTION_CREATE:
                {
                    ret = owpal_rule_createAniTagRules(
                      paramsP->flowData.aniPortP,
                      paramsP->flowData.aniInfoP,
                      paramsP->flowData.uniPortP,
                      paramsP->flowData.uniInfoP);
                    break;
                }
                case OWPAL_FLOWACTION_DELETE:
                {
                    ret = owpal_rule_deleteAniTagRules(
                      paramsP->flowData.aniPortP,
                      paramsP->flowData.aniIfNames);
                    break;
                }
                case OWPAL_FLOWACTION_DELBYGEM:
                {
                    ret = owpal_rule_deleteAniTagRulesByGem(
                      paramsP->flowData.aniPortP);
                    break;
                }
                default:
                {
                    omciLog_error("Unknown action=%d", paramsP->action);
                    ret = BCMRET_INVALID_ARGUMENTS;
                    break;
                }
            }
            break;
        }
        case OWPAL_UPDTFLOW_ANIIF:
        {
            if (paramsP->action == OWPAL_FLOWACTION_DELETE)
            {
                owpal_rule_teardownAniIf(
                  paramsP->flowData.aniIfNames);
            }
            else
            {
                omciLog_error("Unknown action=%d", paramsP->action);
                ret = BCMRET_INVALID_ARGUMENTS;
            }
            break;
        }
        case OWPAL_UPDTFLOW_UNIRULE:
        {
            if (paramsP->action == OWPAL_FLOWACTION_CREATE)
            {
                ret = owpal_rule_createUniTagRules(
                  paramsP->flowData.uniPortP,
                  paramsP->flowData.uniInfoP);
            }
            else if (paramsP->action == OWPAL_FLOWACTION_DELETE)
            {
                ret = owpal_rule_deleteUniTagRulesAndIf(
                  paramsP->flowData.uniPortP,
                  paramsP->flowData.uniIfNames);
            }
            else
            {
                omciLog_error("Unknown action=%d", paramsP->action);
                ret = BCMRET_INVALID_ARGUMENTS;
            }
            break;
        }
        case OWPAL_UPDTFLOW_UNIDSMCASTRULE:
        {
            owpal_rule_setUniDsIgmpMcastTag(
              paramsP->flowData.uniPortP,
              paramsP->flowData.uniInfoP,
              paramsP->flowData.aniPortP);
            break;
        }
        case OWPAL_UPDTFLOW_ACTION:
        {
            if (paramsP->action == OWPAL_FLOWACTION_DELALL)
            {
                owpal_rule_deleteAllRules();
            }
            else if (paramsP->action == OWPAL_FLOWACTION_FLUSHTC)
            {
                owpal_tcrule_flushAllCmds();
            }
            else if (paramsP->action == OWPAL_FLOWACTION_TRIGGER)
            {
                owpal_rule_createVlanFlowsAction(paramsP->pair);
            }
            else
            {
                omciLog_error("Unknown action=%d", paramsP->action);
                ret = BCMRET_INVALID_ARGUMENTS;
            }
            break;
        }

        default:
        {
            omciLog_error("Unknown updateType=%d", updateType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    OMCIPAL_PERF_END(OMCIPAL_MOD_FLOW);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  _owpal_getFlow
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
BcmRet _owpal_getFlow(eOwPalGetFlowType getType,
  OwPalResourceId *rcIdP, OwPalGetFlowParams *paramsP)
{
    BcmRet ret = BCMRET_SUCCESS;
    OMCIPAL_PERF_START();

    retOnInvalidArg(rcIdP);
    retOnInvalidArg(paramsP);

    switch (getType)
    {
        default:
        {
            omciLog_error("Unknown getType=%d", getType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    OMCIPAL_PERF_END(OMCIPAL_MOD_FLOW);
    return ret;
}
