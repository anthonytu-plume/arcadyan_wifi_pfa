/***********************************************************************
 *
 *
<:copyright-BRCM:2023:proprietary:gpon

   Copyright (c) 2023 Broadcom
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

#ifdef DMP_DEVICE2_XPON_1

#include "mdm_validstrings.h"
#include "cms_log.h"
#include "cms_msg.h"
#include "cms_mem.h"
#include "cms_mdm.h"
#include "cms_obj.h"
#include "cms_strconv.h"
#include "rut_system.h"
#include "rut_util.h"
#include "gponctl_api.h"
#include "stl.h"


#define GPON_ANI_IFNAME         "gpondef"
#define GPON_VEIP_IFNAME        "veip0"

#define U32_MAX                 ((UINT32)~0U)
#define U64_MAX                 ((UINT64)~0ULL)

#define rolloverDiff(a, b, max) (((a) >= (b)) ? ((a) - (b)) : ((max) - (b) + (a) + 1))
#define rolloverDiff32(a, b)    rolloverDiff(a, b, U32_MAX)
#define rolloverDiff64(a, b)    rolloverDiff(a, b, U64_MAX)


CmsRet stl_dev2XponObject(_Dev2XponObject *obj __attribute__((unused)),
                          const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}


CmsRet stl_dev2XponOnuObject(_Dev2XponOnuObject *obj __attribute__((unused)),
                             const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_dev2XponOnuSoftwareObject(_Dev2XponOnuSoftwareObject *obj __attribute__((unused)),
                                     const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_dev2XponOnuEthUniObject(_Dev2XponOnuEthUniObject *obj __attribute__((unused)),
                                   const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object, except the lastChange parameter. */

    /* Calculate and return the TR-181 LastChange. */
    IF_OBJ_NOT_NULL_GET_LASTCHANGE(obj);

    return CMSRET_SUCCESS;
}

CmsRet stl_dev2XponOnuEthUniStatsObject(_Dev2XponOnuEthUniStatsObject *obj __attribute__((unused)),
                                        const InstanceIdStack *iidStack __attribute__((unused)))
{
    UINT64 bytesReceived = 0, packetsReceived = 0;
    UINT64 multicastBytesReceived = 0, multicastPacketsReceived = 0;
    UINT64 unicastPacketsReceived = 0, broadcastPacketsReceived = 0;
    UINT64 errorsReceived = 0, discardPacketsReceived = 0;
    UINT64 bytesSent = 0, packetsSent = 0;
    UINT64 multicastBytesSent = 0, multicastPacketsSent = 0;
    UINT64 unicastPacketsSent = 0, broadcastPacketsSent = 0;
    UINT64 errorsSent = 0, discardPacketsSent = 0;

    rut_getIntfStats_uint64(GPON_VEIP_IFNAME,
      &bytesReceived, &packetsReceived,
      &multicastBytesReceived, &multicastPacketsReceived,
      &unicastPacketsReceived, &broadcastPacketsReceived,
      &errorsReceived, &discardPacketsReceived,
      &bytesSent, &packetsSent,
      &multicastBytesSent, &multicastPacketsSent,
      &unicastPacketsSent, &broadcastPacketsSent,
      &errorsSent, &discardPacketsSent);

    obj->bytesReceived = bytesReceived;
    obj->packetsReceived = packetsReceived;
    obj->errorsReceived = (UINT32)errorsReceived;
    obj->unicastPacketsReceived = unicastPacketsReceived;
    obj->discardPacketsReceived = (UINT32)discardPacketsReceived;
    obj->multicastPacketsReceived = multicastPacketsReceived;
    obj->broadcastPacketsReceived = broadcastPacketsReceived;

    obj->bytesSent = bytesSent;
    obj->packetsSent = packetsSent;
    obj->errorsSent = (UINT32)errorsSent;
    obj->unicastPacketsSent = unicastPacketsSent;
    obj->discardPacketsSent = (UINT32)discardPacketsSent;
    obj->multicastPacketsSent = multicastPacketsSent;
    obj->broadcastPacketsSent = broadcastPacketsSent;

    obj->unknownProtoPacketsReceived = 0;

    return CMSRET_SUCCESS;
}

CmsRet stl_dev2XponOnuAniObject(_Dev2XponOnuAniObject *obj __attribute__((unused)),
                                const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object, except the lastChange parameter. */

    /* Calculate and return the TR-181 LastChange. */
    IF_OBJ_NOT_NULL_GET_LASTCHANGE(obj);

    return CMSRET_SUCCESS;
}

CmsRet stl_dev2XponOnuAniStatsObject(_Dev2XponOnuAniStatsObject *obj __attribute__((unused)),
                                     const InstanceIdStack *iidStack __attribute__((unused)))
{
    UINT64 bytesReceived = 0, packetsReceived = 0;
    UINT64 multicastBytesReceived = 0, multicastPacketsReceived = 0;
    UINT64 unicastPacketsReceived = 0, broadcastPacketsReceived = 0;
    UINT64 errorsReceived = 0, discardPacketsReceived = 0;
    UINT64 bytesSent = 0, packetsSent = 0;
    UINT64 multicastBytesSent = 0, multicastPacketsSent = 0;
    UINT64 unicastPacketsSent = 0, broadcastPacketsSent = 0;
    UINT64 errorsSent = 0, discardPacketsSent = 0;

    rut_getIntfStats_uint64(GPON_ANI_IFNAME,
      &bytesReceived, &packetsReceived,
      &multicastBytesReceived, &multicastPacketsReceived,
      &unicastPacketsReceived, &broadcastPacketsReceived,
      &errorsReceived, &discardPacketsReceived,
      &bytesSent, &packetsSent,
      &multicastBytesSent, &multicastPacketsSent,
      &unicastPacketsSent, &broadcastPacketsSent,
      &errorsSent, &discardPacketsSent);

    obj->bytesReceived = bytesReceived;
    obj->packetsReceived = packetsReceived;
    obj->errorsReceived = (UINT32)errorsReceived;
    obj->unicastPacketsReceived = unicastPacketsReceived;
    obj->discardPacketsReceived = (UINT32)discardPacketsReceived;
    obj->multicastPacketsReceived = multicastPacketsReceived;
    obj->broadcastPacketsReceived = broadcastPacketsReceived;

    obj->bytesSent = bytesSent;
    obj->packetsSent = packetsSent;
    obj->errorsSent = (UINT32)errorsSent;
    obj->unicastPacketsSent = unicastPacketsSent;
    obj->discardPacketsSent = (UINT32)discardPacketsSent;
    obj->multicastPacketsSent = multicastPacketsSent;
    obj->broadcastPacketsSent = broadcastPacketsSent;

    obj->unknownProtoPacketsReceived = 0;

    return CMSRET_SUCCESS;
}

CmsRet stl_dev2XponOnuAniTcObject(_Dev2XponOnuAniTcObject *obj __attribute__((unused)),
                                  const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* Placeholder. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_dev2XponOnuAniTcActivationObject(_Dev2XponOnuAniTcActivationObject *obj __attribute__((unused)),
                                            const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_dev2XponOnuAniTcAuthenticationObject(_Dev2XponOnuAniTcAuthenticationObject *obj __attribute__((unused)),
                                               const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* Placeholder. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_dev2XponOnuAniTcPmObject(_Dev2XponOnuAniTcPmObject *obj __attribute__((unused)),
                                    const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* Placeholder. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_dev2XponOnuAniTcPmPhyObject(_Dev2XponOnuAniTcPmPhyObject *obj __attribute__((unused)),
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

    /*
     * In most cases (when error rate is reasonably low) FEC would correct
     * a single bit in the byte, therefore correctedFECBytes will be close
     * to fecCorrectedBits.
     */
    obj->correctedFECBytes = ponStat.fecCorrectedBits;
    obj->correctedFECCodewords = ponStat.fecCorrectedCw;
    obj->uncorrectableFECCodewords = ponStat.fecUcCw;
    obj->totalFECCodewords = ponStat.fecTotalCw;
    obj->PSBdHECErrorCount = ponStat.psbdHecErr;
    obj->headerHECErrorCount = ponStat.fsHecErr;
    /* Not Compliant. Always returns 0. */
    obj->unknownProfile = 0;

    return CMSRET_SUCCESS;
}

CmsRet stl_dev2XponOnuAniTcPmGemObject(_Dev2XponOnuAniTcPmGemObject *obj __attribute__((unused)),
                                       const InstanceIdStack *iidStack __attribute__((unused)))
{
    int rv = 0;
    BCM_Ploam_StatCounters ponStat;
    BCM_Ploam_GemPortCounters gemStat;

    memset(&ponStat, 0, sizeof(BCM_Ploam_StatCounters));
    memset(&gemStat, 0, sizeof(BCM_Ploam_GemPortCounters));

    rv = gponCtl_getStats(&ponStat);
    if (rv != 0)
    {
        cmsLog_error("gponCtl_getStats() failed, rv=%d", rv);
        return CMSRET_SUCCESS_OBJECT_UNCHANGED;
    }

    gemStat.reset = 0;
    gemStat.gemPortIndex = BCM_PLOAM_GEM_PORT_IDX_ALL;
    gemStat.gemPortID = BCM_PLOAM_GEM_PORT_ID_UNASSIGNED;
    rv = gponCtl_getGemPortCounters(&gemStat);
    if (rv != 0)
    {
        cmsLog_error("gponCtl_getGemPortCounters() failed, rv=%d", rv);
        return CMSRET_SUCCESS_OBJECT_UNCHANGED;
    }

    obj->framesSent = gemStat.txFrames;
    obj->framesReceived = gemStat.rxFrames;
    obj->frameHeaderHECErrors = ponStat.gemHecErr;
    obj->keyErrors = ponStat.gemKeyErr;

    return CMSRET_SUCCESS;
}

CmsRet stl_dev2XponOnuAniTcPmPloamObject(_Dev2XponOnuAniTcPmPloamObject *obj __attribute__((unused)),
                                         const InstanceIdStack *iidStack __attribute__((unused)))
{
    int rv = 0;
    BCM_Ploam_StatCounters ploamStat;

    memset(&ploamStat, 0, sizeof(BCM_Ploam_StatCounters));

    rv = gponCtl_getStats(&ploamStat);
    if (rv)
    {
        cmsLog_error("gponCtl_getStats() failed, rv=%d", rv);
        return CMSRET_SUCCESS_OBJECT_UNCHANGED;
    }

    obj->MICErrors = ploamStat.crcErr;
    obj->downstreamMessageCount = ploamStat.rxPloam;
    /* Ranging_Time message count. */
    obj->rangingTime = ploamStat.rxRanging;
    /* upstreamMessageCount: count of messages (other than Ack.) sent by the ONU. */
    obj->upstreamMessageCount = rolloverDiff32(ploamStat.txPloam, ploamStat.txAck);

    return CMSRET_SUCCESS;
}

CmsRet stl_dev2XponOnuAniTcPmOmciObject(_Dev2XponOnuAniTcPmOmciObject *obj __attribute__((unused)),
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

    obj->baselineMessagesReceived = omciStat.rxBaseLinePackets;
    obj->extendedMessagesReceived = omciStat.rxExtendedPackets;
    obj->MICErrors = omciStat.rxMicCrcErrCnt;

    return CMSRET_SUCCESS;
}

CmsRet stl_dev2XponOnuAniTcGemObject(_Dev2XponOnuAniTcGemObject *obj __attribute__((unused)),
                                     const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_dev2XponOnuAniTcGemPortObject(_Dev2XponOnuAniTcGemPortObject *obj __attribute__((unused)),
                                         const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_dev2XponOnuAniTcGemPortPmObject(_Dev2XponOnuAniTcGemPortPmObject *obj __attribute__((unused)),
                                           const InstanceIdStack *iidStack __attribute__((unused)))
{
    InstanceIdStack iidStackGem;
    CmsRet ret = CMSRET_SUCCESS;
    Dev2XponOnuAniTcGemPortObject *gemObjP = NULL;
    BCM_Ploam_GemPortCounters gemStat;
    UINT32 gemPortId = 0;
    int rv;

    memcpy(&iidStackGem, iidStack, sizeof(InstanceIdStack));

    if ((ret = cmsObj_getAncestorFlags(MDMOID_DEV2_XPON_ONU_ANI_TC_GEM_PORT,
      MDMOID_DEV2_XPON_ONU_ANI_TC_GEM_PORT_PM, &iidStackGem, OGF_NO_VALUE_UPDATE,
      (void**)&gemObjP)) != CMSRET_SUCCESS)
    {
        cmsLog_error("cmsObj_getAncestorFlags() failed, ret=%d", ret);
        return CMSRET_SUCCESS_OBJECT_UNCHANGED;
    }

    gemPortId = gemObjP->portID;
    cmsObj_free((void**)&gemObjP);

    memset(&gemStat, 0, sizeof(BCM_Ploam_GemPortCounters));
    gemStat.reset = 0;
    gemStat.gemPortIndex = BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED;
    gemStat.gemPortID = gemPortId;

    rv = gponCtl_getGemPortCounters(&gemStat);
    if (rv == 0)
    {
        obj->framesReceived = gemStat.rxFrames;
        obj->framesSent = gemStat.txFrames;
    }
    else
    {
        cmsLog_error("gponCtl_getGemPortCounters() failed, gemPortId=%u",
          gemPortId);
    }

    return CMSRET_SUCCESS;
}

CmsRet stl_dev2XponOnuAniTcPerfThreshObject(_Dev2XponOnuAniTcPerfThreshObject *obj __attribute__((unused)),
                                            const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_dev2XponOnuAniTcAlarmsObject(_Dev2XponOnuAniTcAlarmsObject *obj __attribute__((unused)),
                                        const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

CmsRet stl_dev2XponOnuAniTransceiverObject(_Dev2XponOnuAniTransceiverObject *obj __attribute__((unused)),
                                           const InstanceIdStack *iidStack __attribute__((unused)))
{
    /* OMCID updates the object. */
    return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}


#endif  /* DMP_DEVICE2_XPON_1 */
