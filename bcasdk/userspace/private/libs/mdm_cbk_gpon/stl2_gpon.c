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

#include <sys/ioctl.h>
#include "number_defs.h"
#include "mdm_validstrings.h"
#include "cms_log.h"
#include "cms_math.h"
#include "cms_strconv.h"
#include "cms_mem.h"
#include "rut_util.h"
#include "gponctl_api.h"
#include "omcipm_drv_api.h"
#include "stl.h"


#define isDirDownstream(dir) \
  (strncmp(dir, "downstream", strlen("downstream")) == 0)


CmsRet stl_rdkGponObject(_RdkGponObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* Placeholder. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponPhysicalMediaObject(
    _GponPhysicalMediaObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object, except the lastChange parameter. */

    /* Calculate and return the TR-181 LastChange. */
    IF_OBJ_NOT_NULL_GET_LASTCHANGE(obj);

    return CMSRET_SUCCESS;
}

CmsRet stl_gponPhysicalMediaPmThrObject(
    _GponPhysicalMediaPmThrObject *obj __attribute__((unused)),
     const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the status. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponPhysicalMediaRxPowerObject(
    _GponPhysicalMediaRxPowerObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the status. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponPhysicalMediaTxPowerObject(
    _GponPhysicalMediaTxPowerObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the status. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponPhysicalMediaVoltageObject(
    _GponPhysicalMediaVoltageObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the status. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponPhysicalMediaBiasObject(
    _GponPhysicalMediaBiasObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the status. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponPhysicalMediaTempObject(
    _GponPhysicalMediaTempObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the status. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponPhysicalMediaAlarmsObject(
    _GponPhysicalMediaAlarmsObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the status. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponGtcObject(
    _GponGtcObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    int rv = 0;
    BCM_Ploam_StatCounters ponStat;

    memset(&ponStat, 0, sizeof(ponStat));

    rv = gponCtl_getStats(&ponStat);
    if (rv)
    {
        cmsLog_error("gponCtl_getStats() failed, rv=%d", rv);
        return CMSRET_SUCCESS_OBJECT_UNCHANGED;
    }

    obj->correctedFecBytes = ponStat.fecCorrectedBits;
    obj->correctedFecCodeWords =  ponStat.fecCorrectedCw;
    obj->unCorrectedFecCodeWords = ponStat.fecUcCw;
    obj->totalFecCodeWords = ponStat.fecTotalCw;
    obj->hecErrorCount = ponStat.fsHecErr;
    obj->PSBdHecErrors = ponStat.psbdHecErr;

    return CMSRET_SUCCESS;
}

CmsRet stl_gponPloamObject(
    _GponPloamObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    int rv = 0;
    BCM_Ploam_StatCounters ponStat;

    memset(&ponStat, 0, sizeof(BCM_Ploam_StatCounters));

    rv = gponCtl_getStats(&ponStat);
    if (rv)
    {
        cmsLog_error("gponCtl_getStats() failed, rv=%d", rv);
        return CMSRET_SUCCESS_OBJECT_UNCHANGED;
    }

    obj->txMessageCount = ponStat.txPloam;
    obj->rxMessageCount = ponStat.rxPloam;
    obj->micErrors = ponStat.crcErr;

    return CMSRET_SUCCESS;
}

CmsRet stl_gponPloamRegistrationTimersObject(
    _GponPloamRegistrationTimersObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    return CMSRET_SUCCESS;
}

CmsRet stl_gponOmciObject(
    _GponOmciObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    int rv = 0;
    BCM_Omci_Counters omciStat;

    memset(&omciStat, 0, sizeof(BCM_Omci_Counters));
    rv = gponCtl_getOmciCounters(&omciStat);
    if (rv)
    {
        cmsLog_error("gponCtl_getOmciCounters() failed, rv=%d", rv);
        return CMSRET_SUCCESS_OBJECT_UNCHANGED;
    }

    obj->rxBaseLineMessageCountValid = omciStat.rxBaseLinePackets;
    obj->rxExtendedMessageCountValid = omciStat.rxExtendedPackets;
    obj->micErrors = omciStat.rxMicCrcErrCnt;

    return CMSRET_SUCCESS;
}

CmsRet stl_gponTcLayerStatusObject(
    _GponTcLayerStatusObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the status. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponWanLinkStatusObject(
    _GponWanLinkStatusObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the status. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponVeipObject(_GponVeipObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}


#ifdef DMP_X_BROADCOM_COM_GPON_ETHFLOW_1

CmsRet stl_gponVeipEthFlowObject(
    _GponVeipEthFlowObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponVeipEthFlowIngressObject(
    _GponVeipEthFlowIngressObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponVeipEthFlowIngressQvlanObject(
    _GponVeipEthFlowIngressQvlanObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponVeipEthFlowEgressObject(
    _GponVeipEthFlowEgressObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponVeipEthFlowEgressQvlanObject(
    _GponVeipEthFlowEgressQvlanObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

#endif  /* DMP_X_BROADCOM_COM_GPON_ETHFLOW_1 */


CmsRet stl_gponTr069MgmtServerObject(
    _GponTr069MgmtServerObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponStatsObject(_GponStatsObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* Placeholder. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponVeipStatObject(_GponVeipStatObject *obj,
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 veipStat;
    BCM_OMCI_PM_STATUS pmRet;

    memset(&veipStat, 0, sizeof(veipStat));
    if (isDirDownstream(obj->direction))
    {
        pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_ENETDN, PORT_VEIP,
          (void*)&veipStat);
    }
    else
    {
        pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_ENETUP, PORT_VEIP,
          (void*)&veipStat);
    }

    if (pmRet == OMCI_PM_STATUS_SUCCESS)
    {
        obj->dropEvents = veipStat.dropEvents;
        obj->octets = veipStat.octets;
        obj->frames = veipStat.packets;
        obj->broadcastFrames = veipStat.broadcastPackets;
        obj->multicastFrames = veipStat.multicastPackets;
        obj->crcErroredFrames = veipStat.crcErroredPackets;
        obj->undersizeFrames = veipStat.undersizePackets;
        obj->oversizeFrames = veipStat.oversizePackets;
        obj->frames64Octets = veipStat.packets64Octets;
        obj->frames65to127Octets = veipStat.packets127Octets;
        obj->frames128to255Octets = veipStat.packets255Octets;
        obj->frames256to511Octets = veipStat.packets511Octets;
        obj->frames512to1023Octets = veipStat.packets1023Octets;
        obj->frames1024to1518Octets = veipStat.packets1518Octets;
    }
    else
    {
        cmsLog_error("bcm_omcipm_getCounters() failed, ret=%d", pmRet);
    }

    return CMSRET_SUCCESS;
}

CmsRet stl_gponGemStatObject(_GponGemStatObject *obj,
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    int ret;
    BCM_Ploam_GemPortCounters gemStat;
    BCM_Ploam_GemPortInfo gemInfo;

    memset(&gemStat, 0, sizeof(BCM_Ploam_GemPortCounters));
    gemStat.reset = 0;
    gemStat.gemPortIndex = BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED;
    gemStat.gemPortID = obj->portId;

    ret = gponCtl_getGemPortCounters(&gemStat);
    if (ret == 0)
    {
        obj->receivedFrames = gemStat.rxFrames;
        obj->transmittedFrames = gemStat.txFrames;
        obj->receivedPayloadBytes = gemStat.rxBytes;
        obj->transmittedPayloadBytes = gemStat.txBytes;
    }
    else
    {
        cmsLog_error("gponCtl_getGemPortCounters() failed, gemPortId=%u",
          obj->portId);
    }

    memset(&gemInfo, 0, sizeof(BCM_Ploam_GemPortInfo));
    gemInfo.gemPortIndex = BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED;
    gemInfo.gemPortID = obj->portId;
    ret = gponCtl_getGemPort(&gemInfo);
    if (ret == 0)
    {
        obj->allocId = gemInfo.allocID;
    }
    else
    {
        cmsLog_error("gponCtl_getGemPort() failed, gemPortId=%u",
          obj->portId);
    }

    return CMSRET_SUCCESS;
}

#ifdef DMP_X_BROADCOM_COM_GPON_ETHFLOW_1

CmsRet stl_gponGemEthFlowObject(
    _GponGemEthFlowObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponGemEthFlowIngressObject(
    _GponGemEthFlowIngressObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponGemEthFlowIngressCVlanObject(
    _GponGemEthFlowIngressCVlanObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponGemEthFlowIngressSVlanObject(
    _GponGemEthFlowIngressSVlanObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponGemEthFlowEgressObject(
    _GponGemEthFlowEgressObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponGemEthFlowEgressCVlanObject(
    _GponGemEthFlowEgressCVlanObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_gponGemEthFlowEgressSVlanObject(
    _GponGemEthFlowEgressSVlanObject *obj __attribute__((unused)),
    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}
#endif /* DMP_X_BROADCOM_COM_GPON_ETHFLOW_1 */

#endif  /* DMP_X_RDK_ONT_1 */
