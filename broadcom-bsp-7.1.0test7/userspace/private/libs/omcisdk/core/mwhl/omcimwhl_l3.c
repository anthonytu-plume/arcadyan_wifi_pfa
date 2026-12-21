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
*      OMCI MiddleWare Higher Layer (MWHL) implementation.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omci_cfg_lkup.h"
#include "rut_mib_lkup.h"
#include "omci_mib_init.h"
#include "omci_dm_util.h"
#include "me_handlers.h"
#include "omcimwll_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  mwHL_ipHostConfigDataObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      failFlagsP is not used in this function.
*****************************************************************************/
BcmRet mwHL_ipHostConfigDataObj_set(OmciMwObjInfo *iObjInfoP)
{
    IpHostConfigDataObject *objP =
      (IpHostConfigDataObject*)iObjInfoP->objP;
    IpHostConfigDataObjectAttr *execFlagsP =
      (IpHostConfigDataObjectAttr*)(iObjInfoP->attrExecFlagsP);
    OmciDmIpHostPrivateData *bcmIpHostP = NULL;
    OmciIpv4HostUpdateContext ctx = {0};
    BcmRet ret = BCMRET_SUCCESS;

    /* Get IP host private data. */
    bcmIpHostP = omciDm_getIpHostPrivateData(MEID(objP));
    if (bcmIpHostP == NULL)
    {
        omciLog_error("bcmIpHostP meId=%d not found", MEID(objP));
        ret = BCMRET_INTERNAL_ERROR;
        goto out1;
    }

    if (isAnyExecAttrFlagSet(*execFlagsP) == TRUE)
    {
        ctx.ipHostP = objP;
        ctx.bcmIpHostP = bcmIpHostP;

        if (bcmIpHostP->ifName[0] != '\0')
        {
            /* Invoking mwLL with extra action to activate the interface. */
            ctx.action = IPHCACT_ACTHOSTV4;
            ret = mwLL_ipHostConfigDataObj_set(iObjInfoP, &ctx);
            if (ret != BCMRET_SUCCESS)
            {
                omciLog_error("mwLL failed, meId=%u, ret=%d",
                  MEID(objP), ret);
            }
            else
            {
                /* Apply TCP/UDP rules. */
                rutGpon_configTcpUdpTosRulesByIpHostObj(objP,
                  bcmIpHostP, FALSE);
                rutGpon_configTcpUdpTosRulesByIpHostObj(objP,
                  bcmIpHostP, TRUE);
            }
        }
        else
        {
            /* Invoking mwLL without extra action. */
            ret = mwLL_ipHostConfigDataObj_set(iObjInfoP, &ctx);
            omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);
        }
    }

    rutGpon_checkObjActionInModelPath(OID(objP), MEID(objP),
      OMCI_ACTION_EDIT);

out1:
    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_ipHostConfigDataObj_delete
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_ipHostConfigDataObj_delete(OmciMwObjInfo *iObjInfoP)
{
    IpHostConfigDataObject *objP =
      (IpHostConfigDataObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS;

    ret = mwLL_ipHostConfigDataObj_delete(iObjInfoP, NULL);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

    /* Delete all existed flows for this IpHostConfigDataObject. */
    rutGpon_checkObjActionInModelPath(OID(objP),
      MEID(objP), OMCI_ACTION_DELETE);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_ipv6HostConfigDataObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_ipv6HostConfigDataObj_set(OmciMwObjInfo *iObjInfoP)
{
    Ipv6HostConfigDataObject *objP =
      (Ipv6HostConfigDataObject*)iObjInfoP->objP;
    Ipv6HostConfigDataObjectAttr *execFlagsP =
      (Ipv6HostConfigDataObjectAttr*)(iObjInfoP->attrExecFlagsP);
    OmciDmIpv6HostPrivateData *bcmIpv6HostP = NULL;
    OmciIpv6HostUpdateContext ctx = {0};
    BcmRet ret = BCMRET_SUCCESS;

    /* Get IPv6 host private data. */
    bcmIpv6HostP = omciDm_getIpv6HostPrivateData(MEID(objP));
    if (bcmIpv6HostP == NULL)
    {
        omciLog_error("bcmIpv6HostP meId=%d not found", MEID(objP));
        ret = BCMRET_INTERNAL_ERROR;
        goto out1;
    }

    if (isAnyExecAttrFlagSet(*execFlagsP) == TRUE)
    {
        ctx.ipv6HostP = objP;
        ctx.bcmIpv6HostP = bcmIpv6HostP;

        if (bcmIpv6HostP->ifName[0] != '\0')
        {
            /* Invoking mwLL with extra action to activate the interface. */
            ctx.action = IPHCACT_ACTHOSTV6;
            ret = mwLL_ipv6HostConfigDataObj_set(iObjInfoP, &ctx);
            omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);
        }
        else
        {
            /* Invoking mwLL without extra action. */
            ret = mwLL_ipv6HostConfigDataObj_set(iObjInfoP, &ctx);
            omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);
        }
    }

    rutGpon_checkObjActionInModelPath(OID(objP), MEID(objP),
      OMCI_ACTION_EDIT);

out1:
    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_ipv6HostConfigDataObj_delete
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_ipv6HostConfigDataObj_delete(OmciMwObjInfo *iObjInfoP)
{
    Ipv6HostConfigDataObject *objP =
      (Ipv6HostConfigDataObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS;

    ret = mwLL_ipv6HostConfigDataObj_delete(iObjInfoP, NULL);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

    /* Delete all existed flows for this IpHostConfigDataObject. */
    rutGpon_checkObjActionInModelPath(OID(objP),
      MEID(objP), OMCI_ACTION_DELETE);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_tcpUdpConfigDataObj_create
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_tcpUdpConfigDataObj_create(OmciMwObjInfo *iObjInfoP)
{
    TcpUdpConfigDataObject *objP =
      (TcpUdpConfigDataObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS;

   /* Add TcpUdpTosRules. */
    rutGpon_configTcpUdpTosRules(objP, TRUE);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_tcpUdpConfigDataObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_tcpUdpConfigDataObj_set(OmciMwObjInfo *iObjInfoP)
{
    TcpUdpConfigDataObject *objP =
      (TcpUdpConfigDataObject*)iObjInfoP->objP;
    TcpUdpConfigDataObject *currObjP =
      (TcpUdpConfigDataObject*)iObjInfoP->currObjP;
    BcmRet ret = BCMRET_SUCCESS;

    /*
     * Update TcpUdpTosRules. First delete existing rules using currObjP,
     * then add new rules using objP.
     */
    rutGpon_configTcpUdpTosRules(currObjP, FALSE);
    rutGpon_configTcpUdpTosRules(objP, TRUE);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_tcpUdpConfigDataObj_delete
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_tcpUdpConfigDataObj_delete(OmciMwObjInfo *iObjInfoP)
{
    TcpUdpConfigDataObject *objP =
      (TcpUdpConfigDataObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS;

    /* Remove TcpUdpTosRules. */
    rutGpon_configTcpUdpTosRules(objP, FALSE);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

