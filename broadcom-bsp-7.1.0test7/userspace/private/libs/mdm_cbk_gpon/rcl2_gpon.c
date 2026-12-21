/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:gpon

   Copyright (c) 2019 Broadcom
   All Rights Reserved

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

#ifdef DMP_X_RDK_ONT_1

#include "mdm_validstrings.h"
#include "cms_log.h"
#include "cms_msg.h"
#include "cms_mem.h"
#include "cms_mdm.h"
#include "cms_obj.h"
#include "cms_strconv.h"
#include "sysutil.h"
#include "rut_util.h"
#include "omci_dm_defs.h"


#ifdef DMP_X_BROADCOM_COM_GPON_ETHFLOW_1

#define getNbrOfTagsFromStr(_name, _nbr) \
{ \
  _nbr = strncmp(_name, MDMVS_SINGLE, strlen(MDMVS_SINGLE)) == 0 ? \
    1 : (strncmp(_name, MDMVS_DOUBLE, strlen(MDMVS_DOUBLE)) == 0 ? \
    2 : 0); \
}


static CmsRet getNbrOfTags(MdmObjectId ethFlowOid, MdmObjectId qvlanOid,
  const InstanceIdStack *ethFlowIidStack, UINT32 *nbrOfTagsP)
{
    InstanceIdStack iidStack = *ethFlowIidStack;
    GponVeipEthFlowIngressObject *ethFlowObjP = NULL;
    UINT32 nbrOfTags = 0;
    CmsRet ret = CMSRET_SUCCESS;

    /* Get nbrOfTags. */
    ret = cmsObj_getAncestorFlags(ethFlowOid, qvlanOid, &iidStack,
      OGF_NO_VALUE_UPDATE, (void**)&ethFlowObjP);
    if (ret == CMSRET_SUCCESS)
    {
        getNbrOfTagsFromStr(ethFlowObjP->tagged, nbrOfTags);
        *nbrOfTagsP = nbrOfTags;
        cmsObj_free((void**)&ethFlowObjP);
    }
    else
    {
        cmsLog_error("Get VEIP_ETH_FLOW_INGRESS failed, ret=%d", ret);
    }

    return ret;
}

static CmsRet getEthFlowQVlanData(MdmObjectId qvlanOid,
  const InstanceIdStack *ethFlowIidStack, OmciEthFlow *ethFlowP)
{
    GponVeipEthFlowIngressQvlanObject *qvlanObj = NULL;
    InstanceIdStack qVlanIidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    /* Get Q-VLAN object. */
    ret = cmsObj_getNextInSubTreeFlags(qvlanOid, ethFlowIidStack,
      &qVlanIidStack, OGF_NO_VALUE_UPDATE, (void**)&qvlanObj);
    if (ret == CMSRET_SUCCESS)
    {
        ethFlowP->vlanTags[0].vlanId = qvlanObj->vid;
        ethFlowP->vlanTags[0].pbits = qvlanObj->pcp;
        ethFlowP->vlanTags[0].dei = qvlanObj->dei;
        cmsObj_free((void**)&qvlanObj);
    }
    else
    {
        cmsLog_error("Get VEIP_ETH_FLOW_QVLAN failed, ret=%d", ret);
    }

    return ret;
}

static CmsRet notifyOmcid(CmsMsgType msgType, OmciEthFlows *ethFlowsP)
{
    char msgBuf[sizeof(CmsMsgHeader) + sizeof(OmciEthFlows)] = {0};
    CmsMsgHeader *msgHdrP = (CmsMsgHeader*)msgBuf;
    OmciEthFlows *msgBodyP = (OmciEthFlows*)&(msgBuf[sizeof(CmsMsgHeader)]);
    void *msgHandle = cmsMdm_getThreadMsgHandle();
    CmsRet ret = CMSRET_SUCCESS;

    msgHdrP->type = msgType;
    msgHdrP->src = cmsMsg_getHandleEid(msgHandle);
    msgHdrP->dst = EID_OMCID;
    msgHdrP->dataLength = sizeof(OmciEthFlows);

    cmsLog_debug("uniFlow: dir=%d, nbrOfTags=%d, vlanid=%d, pbits=%d, dei=%d",
      ethFlowsP->uniFlow.dir, ethFlowsP->uniFlow.nbrOfTags,
      ethFlowsP->uniFlow.vlanTags[0].vlanId,
      ethFlowsP->uniFlow.vlanTags[0].pbits,
      ethFlowsP->uniFlow.vlanTags[0].dei);

    memcpy(msgBodyP, ethFlowsP, sizeof(OmciEthFlows));

    if ((ret = cmsMsg_send(msgHandle, msgHdrP)) != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to send message (ret=%d)", ret);
    }

    return ret;
}
#endif /* DMP_X_BROADCOM_COM_GPON_ETHFLOW_1 */

CmsRet rcl_rdkGponObject(
                _RdkGponObject *newObj __attribute__((unused)),
                const _RdkGponObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponPhysicalMediaObject(
                _GponPhysicalMediaObject *newObj __attribute__((unused)),
                const _GponPhysicalMediaObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   /*
    * If needed, add code here to support enabling or disabling the
    * transceiver. It may be useful for a multi-WAN type CPE
    * (such as PON + 5G, PON + DSL) case.
    */
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponPhysicalMediaPmThrObject(
                _GponPhysicalMediaPmThrObject *newObj __attribute__((unused)),
                const _GponPhysicalMediaPmThrObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponPhysicalMediaRxPowerObject(
                _GponPhysicalMediaRxPowerObject *newObj __attribute__((unused)),
                const _GponPhysicalMediaRxPowerObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponPhysicalMediaTxPowerObject(
                _GponPhysicalMediaTxPowerObject *newObj __attribute__((unused)),
                const _GponPhysicalMediaTxPowerObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponPhysicalMediaVoltageObject(
                _GponPhysicalMediaVoltageObject *newObj __attribute__((unused)),
                const _GponPhysicalMediaVoltageObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponPhysicalMediaBiasObject(
                _GponPhysicalMediaBiasObject *newObj __attribute__((unused)),
                const _GponPhysicalMediaBiasObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponPhysicalMediaTempObject(
                _GponPhysicalMediaTempObject *newObj __attribute__((unused)),
                const _GponPhysicalMediaTempObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponPhysicalMediaAlarmsObject(
                _GponPhysicalMediaAlarmsObject *newObj __attribute__((unused)),
                const _GponPhysicalMediaAlarmsObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponGtcObject(
                _GponGtcObject *newObj __attribute__((unused)),
                const _GponGtcObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponPloamObject(
                _GponPloamObject *newObj __attribute__((unused)),
                const _GponPloamObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponPloamRegistrationTimersObject(
                _GponPloamRegistrationTimersObject *newObj __attribute__((unused)),
                const _GponPloamRegistrationTimersObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponOmciObject(
                _GponOmciObject *newObj __attribute__((unused)),
                const _GponOmciObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponTcLayerStatusObject(
                _GponTcLayerStatusObject *newObj __attribute__((unused)),
                const _GponTcLayerStatusObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponWanLinkStatusObject(
                _GponWanLinkStatusObject *newObj __attribute__((unused)),
                const _GponWanLinkStatusObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponVeipObject(
                _GponVeipObject *newObj __attribute__((unused)),
                const _GponVeipObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

#ifdef DMP_X_BROADCOM_COM_GPON_ETHFLOW_1

CmsRet rcl_gponVeipEthFlowObject(
                _GponVeipEthFlowObject *newObj __attribute__((unused)),
                const _GponVeipEthFlowObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponVeipEthFlowIngressObject(
                _GponVeipEthFlowIngressObject *newObj,
                const _GponVeipEthFlowIngressObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    OmciEthFlows ethFlows;

    if (ADD_NEW(newObj, currObj))
    {
        /* Do nothing. This object is auto-created by the CPE. */
    }
    else if (DELETE_EXISTING(newObj, currObj))
    {
        /* Do nothing. This object is auto-created by the CPE. */
    }
    else
    {
        /* Modify existing object. */
        if (cmsUtl_strcmp(newObj->tagged, currObj->tagged) != 0)
        {
            memset(&ethFlows, 0x0, sizeof(ethFlows));
            initEthFlowData(ethFlows.uniFlow);
            getNbrOfTagsFromStr(newObj->tagged, ethFlows.uniFlow.nbrOfTags);
            ethFlows.uniFlow.dir = OMCI_ETHFLOW_INGRESS;

            if (getEthFlowQVlanData(MDMOID_GPON_VEIP_ETH_FLOW_INGRESS_QVLAN,
              iidStack, &ethFlows.uniFlow) == CMSRET_SUCCESS)
            {
                notifyOmcid(CMS_MSG_GPON_DMOBJ_CHANGED, &ethFlows);
            }
        }
    }

    return CMSRET_SUCCESS;
}

CmsRet rcl_gponVeipEthFlowIngressQvlanObject(
                _GponVeipEthFlowIngressQvlanObject *newObj,
                const _GponVeipEthFlowIngressQvlanObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    InstanceIdStack ethFlowIidStack = *iidStack;
    OmciEthFlows ethFlows;
    UINT32 nbrOfTags = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if (ADD_NEW(newObj, currObj))
    {
        /* Do nothing. This object is auto-created by the CPE. */
    }
    else if (DELETE_EXISTING(newObj, currObj))
    {
        /* Do nothing. This object is auto-created by the CPE. */
    }
    else
    {
        /* Modify existing object. */

        if (getNbrOfTags(MDMOID_GPON_VEIP_ETH_FLOW_INGRESS,
          MDMOID_GPON_VEIP_ETH_FLOW_INGRESS_QVLAN, &ethFlowIidStack,
          &nbrOfTags) == CMSRET_SUCCESS)
        {
            memset(&ethFlows, 0x0, sizeof(ethFlows));
            ethFlows.uniFlow.nbrOfTags = nbrOfTags;
            ethFlows.uniFlow.dir = OMCI_ETHFLOW_INGRESS;
            ethFlows.uniFlow.vlanTags[0].vlanId = newObj->vid;
            ethFlows.uniFlow.vlanTags[0].pbits = newObj->pcp;
            ethFlows.uniFlow.vlanTags[0].dei = newObj->dei;
            notifyOmcid(CMS_MSG_GPON_DMOBJ_CHANGED, &ethFlows);
        }
        else
        {
            cmsLog_error("getNbrOfTags() failed, ret=%d", ret);
        }
    }

    return ret;
}

CmsRet rcl_gponVeipEthFlowEgressObject(
                _GponVeipEthFlowEgressObject *newObj,
                const _GponVeipEthFlowEgressObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    OmciEthFlows ethFlows;

    if (ADD_NEW(newObj, currObj))
    {
    }
    else if (DELETE_EXISTING(newObj, currObj))
    {
    }
    else
    {
        /* Modify existing object. */
        if (cmsUtl_strcmp(newObj->tagged, currObj->tagged) != 0)
        {
            memset(&ethFlows, 0x0, sizeof(ethFlows));
            initEthFlowData(ethFlows.uniFlow);
            getNbrOfTagsFromStr(newObj->tagged, ethFlows.uniFlow.nbrOfTags);
            ethFlows.uniFlow.dir = OMCI_ETHFLOW_EGRESS;

            if (getEthFlowQVlanData(MDMOID_GPON_VEIP_ETH_FLOW_EGRESS_QVLAN,
              iidStack, &ethFlows.uniFlow) == CMSRET_SUCCESS)
            {
                notifyOmcid(CMS_MSG_GPON_DMOBJ_CHANGED, &ethFlows);
            }
        }
    }

    return CMSRET_SUCCESS;
}

CmsRet rcl_gponVeipEthFlowEgressQvlanObject(
                _GponVeipEthFlowEgressQvlanObject *newObj,
                const _GponVeipEthFlowEgressQvlanObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    InstanceIdStack ethFlowIidStack = *iidStack;
    OmciEthFlows ethFlows;
    UINT32 nbrOfTags = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if (ADD_NEW(newObj, currObj))
    {
    }
    else if (DELETE_EXISTING(newObj, currObj))
    {
    }
    else
    {
        /* Modify existing object. */
        if (getNbrOfTags(MDMOID_GPON_VEIP_ETH_FLOW_EGRESS,
          MDMOID_GPON_VEIP_ETH_FLOW_EGRESS_QVLAN, &ethFlowIidStack,
          &nbrOfTags) == CMSRET_SUCCESS)
        {
            memset(&ethFlows, 0x0, sizeof(ethFlows));
            ethFlows.uniFlow.nbrOfTags = nbrOfTags;
            ethFlows.uniFlow.dir = OMCI_ETHFLOW_EGRESS;
            ethFlows.uniFlow.vlanTags[0].vlanId = newObj->vid;
            ethFlows.uniFlow.vlanTags[0].pbits = newObj->pcp;
            ethFlows.uniFlow.vlanTags[0].dei = newObj->dei;
            notifyOmcid(CMS_MSG_GPON_DMOBJ_CHANGED, &ethFlows);
        }
        else
        {
            cmsLog_error("getNbrOfTags() failed, ret=%d", ret);
        }
    }

    return ret;
}

#endif /* DMP_X_BROADCOM_COM_GPON_ETHFLOW_1 */

CmsRet rcl_gponTr069MgmtServerObject(
                _GponTr069MgmtServerObject *newObj __attribute__((unused)),
                const _GponTr069MgmtServerObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponStatsObject(
                _GponStatsObject *newObj __attribute__((unused)),
                const _GponStatsObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponVeipStatObject(
                _GponVeipStatObject *newObj __attribute__((unused)),
                const _GponVeipStatObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponGemStatObject(
                _GponGemStatObject *newObj __attribute__((unused)),
                const _GponGemStatObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}


#ifdef DMP_X_BROADCOM_COM_GPON_ETHFLOW_1

CmsRet rcl_gponGemEthFlowObject(
                _GponGemEthFlowObject *newObj __attribute__((unused)),
                const _GponGemEthFlowObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponGemEthFlowIngressObject(
                _GponGemEthFlowIngressObject *newObj __attribute__((unused)),
                const _GponGemEthFlowIngressObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponGemEthFlowIngressCVlanObject(
                _GponGemEthFlowIngressCVlanObject *newObj __attribute__((unused)),
                const _GponGemEthFlowIngressCVlanObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponGemEthFlowIngressSVlanObject(
                _GponGemEthFlowIngressSVlanObject *newObj __attribute__((unused)),
                const _GponGemEthFlowIngressSVlanObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponGemEthFlowEgressObject(
                _GponGemEthFlowEgressObject *newObj __attribute__((unused)),
                const _GponGemEthFlowEgressObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponGemEthFlowEgressCVlanObject(
                _GponGemEthFlowEgressCVlanObject *newObj __attribute__((unused)),
                const _GponGemEthFlowEgressCVlanObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet rcl_gponGemEthFlowEgressSVlanObject(
                _GponGemEthFlowEgressSVlanObject *newObj __attribute__((unused)),
                const _GponGemEthFlowEgressSVlanObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

#endif  /* DMP_X_BROADCOM_COM_GPON_ETHFLOW_1 */


#endif  /* DMP_X_RDK_ONT_1 */
