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

/*****************************************************************************
*    Description:
*
*      CRUD handlers for Layer3 related OMCI MEs.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcimwhl_api.h"
#include "omcimwll_api.h"
#include "omcimwll_pmutil.h"
#include "omci_dm_util.h"
#include "rut_gpon_l3.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

CmsRet ipHostConfigDataObject_create(
  IpHostConfigDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwLL_ipHostConfigDataObj_create(&iObjInfo, NULL);
    if (ret == CMSRET_SUCCESS)
    {
        ret = omciDm_createIpHostPrivateData(MEID(objP));
        omciLogMeIdMsgOnErr("createIpHostPrivateData() failed",
          MEID(objP), ret);
    }

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet ipHostConfigDataObject_set(
  IpHostConfigDataObject *newObjP,
  IpHostConfigDataObject *currObjP)
{
    IpHostConfigDataObjectAttr attrExecFlags = {._anyData = 0};
    IpHostConfigDataObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: OMCI MIB update before actions. */
    updateIpHostObjByIpOptions(newObjP, currObjP);

    /* Step: Construct ExecAttrFlags. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, ipOptions);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, ipAddress);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, mask);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, gateway);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, primaryDns);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, secondaryDns);

    /*
     * Include read-only attributes to trigger necessary SAL API calls.
     * These attributes are updated when omcid receives IP address
     * information from the DHCP client.
     */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, currentAddress);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, currentMask);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, currentGateway);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, currentPrimaryDns);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, currentSecondaryDns);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, domainName);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, hostName);

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwHL_ipHostConfigDataObj_set(&iObjInfo);
        omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet ipHostConfigDataObject_delete(
  IpHostConfigDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwHL_ipHostConfigDataObj_delete(&iObjInfo);

    omciDm_deleteIpHostPrivateData(MEID(objP));

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet ipHostPmHistoryDataObject_get(
  IpHostPmHistoryDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_ipHostPmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet ipv6HostConfigDataObject_create(
  Ipv6HostConfigDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwLL_ipv6HostConfigDataObj_create(&iObjInfo, NULL);
    if (ret == CMSRET_SUCCESS)
    {
        ret = omciDm_createIpv6HostPrivateData(MEID(objP));
        omciLogMeIdMsgOnErr("createIpv6HostPrivateData() failed",
          MEID(objP), ret);
    }

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet ipv6HostConfigDataObject_set(
  Ipv6HostConfigDataObject *newObjP,
  Ipv6HostConfigDataObject *currObjP)
{
    Ipv6HostConfigDataObjectAttr attrExecFlags = {._anyData = 0};
    Ipv6HostConfigDataObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: OMCI MIB update before actions. */
    rutGpon_updateIpv6HostObjByIpOptions(newObjP, currObjP);

    /* Step: Construct ExecAttrFlags. */
    (void)rutGpon_setIpv6HostObjAttrExecFlag(newObjP, currObjP,
      &attrExecFlags);

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwHL_ipv6HostConfigDataObj_set(&iObjInfo);
        omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet ipv6HostConfigDataObject_delete(
  Ipv6HostConfigDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwHL_ipv6HostConfigDataObj_delete(&iObjInfo);

    omciDm_deleteIpv6HostPrivateData(MEID(objP));

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet tcpUdpConfigDataObject_create(
  TcpUdpConfigDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */

    ret = (CmsRet)mwHL_tcpUdpConfigDataObj_create(&iObjInfo);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet tcpUdpConfigDataObject_set(
  TcpUdpConfigDataObject *newObjP,
  TcpUdpConfigDataObject *currObjP)
{
    TcpUdpConfigDataObjectAttr attrExecFlags = {._anyData = 0};
    TcpUdpConfigDataObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Actions. */

    ret = (CmsRet)mwHL_tcpUdpConfigDataObj_set(&iObjInfo);
    omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);
    ret = getRetFromAttrFailFlags(ret, attrFailFlags);

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet tcpUdpConfigDataObject_delete(
  TcpUdpConfigDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */

    ret = (CmsRet)mwHL_tcpUdpConfigDataObj_delete(&iObjInfo);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

