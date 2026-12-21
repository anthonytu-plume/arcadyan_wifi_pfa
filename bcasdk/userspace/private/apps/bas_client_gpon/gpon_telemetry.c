/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
*********************************************************************/


#include <sys/time.h>
#include <sys/sysinfo.h>
#include <math.h>

#include "bas_defines.h"
#include "bas_gpon.h"
#include "gpon_telemetry.h"
#include "gpon_ubm.h"

#include "sysutil_net.h"
#include "bcm_optrx.h"
#include "gponctl_api.h"


typedef enum
{
    TC_ALM_LOS,
    TC_ALM_LOF,
    TC_ALM_SF,
    TC_ALM_SD,
    TC_ALM_LCDG,
    TC_ALM_TF,
    TC_ALM_SUF,
    TC_ALM_MEM,
    TC_ALM_DACT,
    TC_ALM_DIS,
    TC_ALM_MIS,
    TC_ALM_PEE,
    TC_ALM_RDI,
    TC_ALM_LODS,
    TC_ALM_ROGUE,
    TC_ALM_MAX
} GponTcAlarm_t;

typedef struct MacStatus_s
{
    char linkType[8];
    char onuState[6];
    unsigned short onuId;
    char sn[18];
    char omciPrvSts[6];
    uint32_t eqdO5;
    uint32_t eqdCurrent;
} MacStatus_t;

typedef struct GponTcAlarmTable
{
    const char *name;
    const uint32_t mask;
} GponTcAlarmTable_t;

static GponTcAlarmTable_t g_GponTcAlarmTable [] =
{
    [TC_ALM_LOS]      = {.name = "los",    .mask = BCM_PLOAM_ALARM_ID_LOS},
    [TC_ALM_LOF]      = {.name = "lof",    .mask = BCM_PLOAM_ALARM_ID_LOF},
    [TC_ALM_SF]       = {.name = "sf",     .mask = BCM_PLOAM_ALARM_ID_SF},
    [TC_ALM_SD]       = {.name = "sd",     .mask = BCM_PLOAM_ALARM_ID_SD},
    [TC_ALM_LCDG]     = {.name = "lcdg",   .mask = BCM_PLOAM_ALARM_ID_LCDG},
    [TC_ALM_TF]       = {.name = "tf"},
    [TC_ALM_SUF]      = {.name = "suf",    .mask = BCM_PLOAM_ALARM_ID_SUF},
    [TC_ALM_MEM]      = {.name = "mem",    .mask = BCM_PLOAM_ALARM_ID_MEM},
    [TC_ALM_DACT]     = {.name = "dact",   .mask = BCM_PLOAM_ALARM_ID_DACT},
    [TC_ALM_DIS]      = {.name = "dis",    .mask = BCM_PLOAM_ALARM_ID_DIS},
    [TC_ALM_MIS]      = {.name = "mis"},
    [TC_ALM_PEE]      = {.name = "pee",    .mask = BCM_PLOAM_ALARM_ID_PEE},
    [TC_ALM_RDI]      = {.name = "rdi"},
    [TC_ALM_LODS]     = {.name = "lods"},
    [TC_ALM_ROGUE]    = {.name = "rogue"}
};

static long get_system_uptime(void)
{
    struct sysinfo info;

    info.uptime = 0;
    sysinfo(&info);
    return info.uptime; /* seconds since boot */
}

static int gpon_get_mac_status(MacStatus_t *macStatus)
{
    int i, off;
    BCM_Ploam_StackMode stackMode;
    BCM_Ploam_StateInfo stateInfo;
    BCM_Ploam_GetOnuIdInfo onuIdInfo;
    BCM_Ploam_SerialPasswdInfo spInfo;
    BCM_Ploam_EqD eqdInfo;
    const char *convTable[] = {
        [BCM_PLOAM_MODE_XGPON]       =  "XGPON",
        [BCM_PLOAM_MODE_NGPON2_10G]  =  "NGPON2_10G",
        [BCM_PLOAM_MODE_NGPON2_2_5G] =  "NGPON2_2_5G",
        [BCM_PLOAM_MODE_XGS]         =  "XGS",
        [BCM_PLOAM_MODE_GPON]        =  "GPON",
        [BCM_PLOAM_MODE_HSP_12_5G]   =  "HSP_12_5G",
        [BCM_PLOAM_MODE_HSP_25G]     =  "HSP_25G",
        [BCM_PLOAM_MODE_HSP_50G]     =  "HSP_50G"
    };

    if (gponCtl_getStackMode(&stackMode) != 0)
    {
        BAS_LOG_ERROR(("Get stackMode failed!"));
        goto err_exit;
    }
    snprintf(macStatus->linkType, sizeof(macStatus->linkType), "%s",
        (stackMode.stackMode < ARRAY_SIZE(convTable)) ? convTable[stackMode.stackMode] : "UNKNOWN");

    if (gponCtl_getControlStates(&stateInfo) != 0)
    {
        BAS_LOG_ERROR(("Get onuState failed!"));
        goto err_exit;
    }
    snprintf(macStatus->onuState, sizeof(macStatus->onuState), "O%d", stateInfo.operState);

    if (gponCtl_getOnuId(&onuIdInfo) != 0)
    {
        BAS_LOG_ERROR(("Get OnuId failed!"));
        goto err_exit;
    }
    macStatus->onuId = onuIdInfo.onuId;

    if (gponCtl_getSerialPasswd(&spInfo) != 0)
    {
        BAS_LOG_ERROR(("Get serialNumber failed!"));
        goto err_exit;
    }
    off = 0;
    for (i = 0; i < BCM_PLOAM_SERIAL_NUMBER_SIZE_BYTES; i++)
    {
        off += snprintf(&macStatus->sn[off], sizeof(macStatus->sn) - off, "%02X", spInfo.serialNumber[i]);
    }

    snprintf(macStatus->omciPrvSts, sizeof(macStatus->omciPrvSts), "%s", sysUtl_isInterfaceLinkUp("gpondef") ? "UP" : "DOWN");

    if (gponCtl_getEqD(&eqdInfo) != 0)
    {
        BAS_LOG_ERROR(("Get eqdInfo failed!"));
        goto err_exit;
    }
    macStatus->eqdO5 = eqdInfo.equalization_delay_o5_entry;
    macStatus->eqdCurrent = eqdInfo.equalization_delay;

    return 0;

err_exit:
    return -1;
}

int gpon_get_transceiver_status(TrxStatus_t *trxStatus)
{
    OpticalTrxData trxData;
    TRX_INFOMATION trxStaticInfo;
    char *form_factor = "UNKNOWN";

    if (bcmOpTrx_getOpticalTrxStaticInfo(&trxStaticInfo) != BCMRET_SUCCESS)
    {
        BAS_LOG_ERROR(("Get TrxStaticInfo failed!"));
        return -1;
    }

    switch (trxStaticInfo.form_factor)
    {
        case TRX_SFF:
            form_factor = "SFF";
            break;
        case TRX_SFP:
            form_factor = "SFP";
            break;
        case TRX_XFP:
            form_factor = "XFP";
            break;
        default:
            break;
    }

    snprintf(trxStatus->type, sizeof(trxStatus->type), "%s", form_factor);
    snprintf(trxStatus->vn, sizeof(trxStatus->vn), "%s", trxStaticInfo.vendor_name);
    snprintf(trxStatus->pn, sizeof(trxStatus->pn), "%s", trxStaticInfo.vendor_pn);
    snprintf(trxStatus->rev, sizeof(trxStatus->rev), "%s", trxStaticInfo.vendor_rev);

    if (bcmOpTrx_getOpticalTrxInfo(&trxData) != BCMRET_SUCCESS)
    {
        BAS_LOG_ERROR(("Get TrxInfo failed!"));
        return -1;
    }

    trxStatus->temp = precisionLimit(((trxData.temperature >> 8) & 0xff) + (trxData.temperature & 0xff) / 256.0, 1);
    trxStatus->txPwr = precisionLimit(10 * log10(trxData.txPower / 10000.0), 3);
    LASER_POWER_PROTECT(trxStatus->txPwr);
    trxStatus->rxPwr = precisionLimit(10 * log10(trxData.rxPower / 10000.0), 3);
    LASER_POWER_PROTECT(trxStatus->rxPwr);
    trxStatus->voltage = precisionLimit(trxData.voltage / 10000.0, 1);
    trxStatus->bCurrent = precisionLimit((trxData.biasCurrent * 2) / 1000.0, 3);

    return 0;
}

/**
 *  Function: This function will
 *     1.
 *     2. Convert to json format
 *     3. Return error code if any
 **/
int gpon_telemetry_get_data(BAS_ObjectHandle root, char* filter, const telPrivParams_t *privParams)
{
    int  rc = 0;
    int  i, j;
    char message[512];

    BAS_ObjectHandle          objectStatus            = NULL;
    BAS_ObjectHandle          objectMacStatus         = NULL;
    BAS_ObjectHandle          objectTcAlarmStatus     = NULL;
    BAS_ObjectHandle          objectTrxStatus         = NULL;

    BAS_ObjectHandle          objectStats             = NULL;
    BAS_ObjectHandle          objectPloam             = NULL;
    BAS_ObjectHandle          objectPhy               = NULL;
    BAS_ObjectHandle          objectOmci              = NULL;
    BAS_ObjectHandle          objectGem               = NULL;
    BAS_ArrayHandle           arrayGem                = NULL;
    BAS_ObjectHandle          objectItem              = NULL;
    BAS_ObjectHandle          objectLods              = NULL;
    BAS_ObjectHandle          objectInitData          = NULL;
    BAS_ArrayHandle           arrayUbm                = NULL;
    BAS_ArrayHandle           arrayUbmHistory         = NULL;

    MacStatus_t               macStatus;
    TrxStatus_t               trxStatus;
    initData_t                initData;
    BCM_Ploam_StatCounters    ploamStats;
    BCM_Omci_Counters         omciStats;
    BCM_Ploam_GemPortCounters gemStats;
    BCM_Ploam_GemPortsList    gemList;
    BCM_Ploam_AlarmStatusInfo tcAlmSts;
    GponTcAlarmTable_t *tcAlmTbl;
    bool isTcAlarmOn = false;
    bool isPloamStatsValid = false;

    memset(message, 0, sizeof(message));

    objectStatus = BAS_Object_AddObject(root, "status");
    CHECK_PTR_GOTO(objectStatus, skipStatus);

    BAS_Object_AddInt64(objectStatus, "systemUptimeSec", get_system_uptime());

    objectMacStatus = BAS_Object_AddObject(objectStatus, "mac");
    CHECK_PTR_GOTO(objectMacStatus, skipMacStatus);

    memset(&macStatus, 0, sizeof(macStatus));
    rc = gpon_get_mac_status(&macStatus);
    CHECK_ERROR_GOTO("Unable to get mac status", rc, skipMacStatus);
    BAS_Object_AddString(objectMacStatus, "linkType", macStatus.linkType );
    BAS_Object_AddString(objectMacStatus, "onuState", macStatus.onuState );
    BAS_Object_AddUint32(objectMacStatus, "onuId", macStatus.onuId );
    BAS_Object_AddString(objectMacStatus, "serialNumber", macStatus.sn );
    BAS_Object_AddString(objectMacStatus, "omciProvStatus", macStatus.omciPrvSts );
    BAS_Object_AddUint32(objectMacStatus, "eqdO5", macStatus.eqdO5 );
    BAS_Object_AddUint32(objectMacStatus, "eqdCurrent", macStatus.eqdCurrent );

    objectTcAlarmStatus = BAS_Object_AddObject(objectMacStatus, "tcAlarms");
    CHECK_PTR_GOTO(objectTcAlarmStatus, skipTcAlarmStatus);

    rc = gponCtl_getAlarmStatus(&tcAlmSts);
    CHECK_ERROR_GOTO("Unable to get TcAlarm status", rc, skipTcAlarmStatus);
    for (i = 0; i < sizeof(g_GponTcAlarmTable) / sizeof(GponTcAlarmTable_t); i++)
    {
        tcAlmTbl = &g_GponTcAlarmTable[i];
        isTcAlarmOn = false;

        switch (i)
        {
        case TC_ALM_LOS:
        case TC_ALM_LOF:
        case TC_ALM_SF:
        case TC_ALM_SD:
        case TC_ALM_LCDG:
        case TC_ALM_SUF:
        case TC_ALM_MEM:
        case TC_ALM_DACT:
        case TC_ALM_DIS:
        case TC_ALM_PEE:
            if (tcAlmSts.alarmStatusBitmap & tcAlmTbl->mask)
            {
                isTcAlarmOn = true;
            }
            break;

        case TC_ALM_TF:
        case TC_ALM_MIS:
        case TC_ALM_RDI:
        case TC_ALM_LODS:
        case TC_ALM_ROGUE:
            isTcAlarmOn = false; /* TODO: just tmp set false always */
            break;

        default:
            BAS_LOG_ERROR(("Invalid TC Alarm index(%d)!", i));
            continue;
        }

        BAS_Object_AddBool(objectTcAlarmStatus, tcAlmTbl->name, isTcAlarmOn);
    }

skipTcAlarmStatus:

skipMacStatus:

    objectTrxStatus = BAS_Object_AddObject(objectStatus, "transceiver");
    CHECK_PTR_GOTO(objectTrxStatus, skipTrxStatus);

    memset(&trxStatus, 0, sizeof(trxStatus));
    rc = gpon_get_transceiver_status(&trxStatus);
    CHECK_ERROR_GOTO("Unable to get transceiver status", rc, skipTrxStatus);
    BAS_Object_AddString(objectTrxStatus, "type", trxStatus.type );
    BAS_Object_AddString(objectTrxStatus, "vendorName", trxStatus.vn );
    BAS_Object_AddString(objectTrxStatus, "partNumber", trxStatus.pn );
    BAS_Object_AddString(objectTrxStatus, "vendorRev", trxStatus.rev );
    BAS_Object_AddDouble(objectTrxStatus, "temperatureCelsius", trxStatus.temp );
    BAS_Object_AddDouble(objectTrxStatus, "txPowerdBm", trxStatus.txPwr );
    BAS_Object_AddDouble(objectTrxStatus, "rxPowerdBm", trxStatus.rxPwr );
    BAS_Object_AddDouble(objectTrxStatus, "voltageV", trxStatus.voltage );
    BAS_Object_AddDouble(objectTrxStatus, "biasCurrentmA", trxStatus.bCurrent );

skipTrxStatus:

skipStatus:


    objectStats = BAS_Object_AddObject(root, "stats");
    CHECK_PTR_GOTO(objectStats, skipStats);

    /* omci counters */
    objectOmci = BAS_Object_AddObject(objectStats, "omci");
    CHECK_PTR_GOTO(objectOmci, skipOmciCnt);

    omciStats.reset = 0;
    rc = gponCtl_getOmciCounters(&omciStats);
    CHECK_ERROR_GOTO("Unable to getOmciCounters() for omci", rc, skipOmciCnt);

    BAS_Object_AddUint32(objectOmci, "rxMessages", omciStats.rxMessagesTotal);
    BAS_Object_AddUint32(objectOmci, "rxBaseline", omciStats.rxBaseLinePackets);
    BAS_Object_AddUint32(objectOmci, "rxExtended", omciStats.rxExtendedPackets);
    BAS_Object_AddUint32(objectOmci, "rxMicErr", omciStats.rxMicCrcErrCnt);

skipOmciCnt:

    ploamStats.reset = 0;
    rc = gponCtl_getStats(&ploamStats);
    CHECK_ERROR_GOTO("Unable to getStats", rc, skipPhyCnt);
    isPloamStatsValid = true;

    /* gem counters */
    objectGem = BAS_Object_AddObject(objectStats, "gem");
    CHECK_PTR_GOTO(objectGem, skipGemCnt);

    gemStats.reset = 0;
    gemStats.gemPortIndex = BCM_PLOAM_GEM_PORT_IDX_ALL;
    gemStats.gemPortID = BCM_PLOAM_GEM_PORT_ID_UNASSIGNED;
    rc = gponCtl_getGemPortCounters(&gemStats);
    CHECK_ERROR_GOTO("Unable to getGemPortCounters for gem", rc, skipGemCnt);

    BAS_Object_AddUint64(objectGem, "rxFrames", gemStats.rxFrames);
    BAS_Object_AddUint64(objectGem, "rxDroppedFrames", gemStats.rxDroppedFrames);
    BAS_Object_AddUint64(objectGem, "txFrames", gemStats.txFrames);
    BAS_Object_AddUint64(objectGem, "txDroppedFrames", gemStats.txDroppedFrames);
    BAS_Object_AddUint64(objectGem, "txFramesNoLF", gemStats.txFragments);
    BAS_Object_AddUint64(objectGem, "rxHecErr", ploamStats.gemHecErr);
    BAS_Object_AddUint64(objectGem, "rxFramesKeyErr", ploamStats.gemKeyErr);
    BAS_Object_AddUint64(objectGem, "rxFramesOnPonLink", ploamStats.xgemFramesOnPonLink);
    BAS_Object_AddUint64(objectGem, "txBytesInNonIdle", gemStats.txBytes);
    BAS_Object_AddUint64(objectGem, "rxBytesInNonIdle", gemStats.rxBytes);

    arrayGem = BAS_Object_AddArray( objectGem, "instance" );
    CHECK_PTR_GOTO( arrayGem, skipGemInstance );

    rc = gponCtl_getGemList(&gemList);
    CHECK_ERROR_GOTO("Unable to getGemList", rc, skipGemInstance);

    for (i = 0; i < gemList.gemPortNum; i++)
    {
        gemStats.reset = 0;
        gemStats.gemPortIndex = BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED;
        gemStats.gemPortID = gemList.gemPort[i].gemPortID;
        if (gponCtl_getGemPortCounters(&gemStats) != 0)
        {
            continue;
        }

        objectItem = BAS_Array_AddObject( arrayGem );
        if (objectItem == NULL)
        {
            continue;
        }

        BAS_Object_AddUint32(objectItem, "gemPortId", gemStats.gemPortID);
        BAS_Object_AddUint64(objectItem, "rxFrames", gemStats.rxFrames);
        BAS_Object_AddUint64(objectItem, "rxDroppedFrames", gemStats.rxDroppedFrames);
        BAS_Object_AddUint64(objectItem, "txFrames", gemStats.txFrames);
        BAS_Object_AddUint64(objectItem, "txDroppedFrames", gemStats.txDroppedFrames);
    }

skipGemInstance:

skipGemCnt:

    /* ploam counters */
    objectPloam = BAS_Object_AddObject(objectStats, "ploam");
    CHECK_PTR_GOTO(objectPloam, skipPloamCnt);

    BAS_Object_AddUint32(objectPloam, "rx", ploamStats.rxPloam);
    BAS_Object_AddUint32(objectPloam, "rxMicErr", ploamStats.crcErr);
    BAS_Object_AddUint32(objectPloam, "tx", ploamStats.txPloam);
    BAS_Object_AddUint32(objectPloam, "burstProfile", ploamStats.rxProfiles);
    BAS_Object_AddUint32(objectPloam, "assignOnuID", ploamStats.rxOnuId);
    BAS_Object_AddUint32(objectPloam, "rangingTime", ploamStats.rxRanging);
    BAS_Object_AddUint32(objectPloam, "deactivateOnuID", ploamStats.rxDeactivate);
    BAS_Object_AddUint32(objectPloam, "disableSN", ploamStats.rxDisable);
    BAS_Object_AddUint32(objectPloam, "assignAllocID", ploamStats.rxAllocId);
    BAS_Object_AddUint32(objectPloam, "registration", ploamStats.txReg);
    BAS_Object_AddUint32(objectPloam, "successAct", ploamStats.successAct);

skipPloamCnt:

    /* phy counters */
    objectPhy = BAS_Object_AddObject(objectStats, "phy");
    CHECK_PTR_GOTO(objectPhy, skipPhyCnt);

    if(!isPloamStatsValid)
    {
        ploamStats.reset = 0;
        rc = gponCtl_getStats(&ploamStats);
        CHECK_ERROR_GOTO("Unable to getStats", rc, skipPhyCnt);
        isPloamStatsValid = true;
    }
    BAS_Object_AddUint32(objectPhy, "bipErr", ploamStats.bipErr);
    BAS_Object_AddUint64(objectPhy, "dsFsBytes", ploamStats.dsFSbytes);
    BAS_Object_AddUint32(objectPhy, "psbdHecErr", ploamStats.psbdHecErr);
    BAS_Object_AddUint64(objectPhy, "psbdFrames", ploamStats.dsPSBdFrames);
    BAS_Object_AddUint32(objectPhy, "xgtcHecErr", ploamStats.fsHecErr);
    BAS_Object_AddUint64(objectPhy, "xgtcFrames", ploamStats.dsGtcFrames);
    BAS_Object_AddUint32(objectPhy, "correctedBits", ploamStats.fecCorrectedBits);
    BAS_Object_AddUint32(objectPhy, "correctedCodeWords", ploamStats.fecCorrectedCw);
    BAS_Object_AddUint32(objectPhy, "uncorrectedCodeWords", ploamStats.fecUcCw);
    BAS_Object_AddUint64(objectPhy, "totalCodeWords", ploamStats.fecTotalCw);

skipPhyCnt:

    /* lods counters */
    objectLods = BAS_Object_AddObject(objectStats, "lods");
    CHECK_PTR_GOTO(objectLods, skipLodsCnt);
    BAS_Object_AddUint32(objectLods, "totalLods", 0); /* TODO */
    BAS_Object_AddUint32(objectLods, "restoredLods", 0); /* TODO  */

skipLodsCnt:

skipStats:


    /* initData */
    objectInitData = BAS_Object_AddObject(root, "initData");
    CHECK_PTR_GOTO(objectInitData, skipInitData);

    rc = gpon_get_initData(&initData);
    (rc != 0) ? rc = TELEMETRY_RET_WARNING : rc; /* just warning */
    CHECK_ERROR_GOTO("Unable to get initData", rc, skipInitData);
    BAS_Object_AddDouble(objectInitData, "optTrxRxPowerdBm", initData.optTrx_rxPwr);

skipInitData:


    /* ubm counters */
    arrayUbm = BAS_Object_AddArray(root, "ubm");
    CHECK_PTR_GOTO(arrayUbm, skipUbmCnt);

    /* only support specific query */
    if (!filter || (filter && strcmp(filter, "ubm") && strcmp(filter, "?include=ubm")))
    {
        goto skipUbmCnt;
    }

    if (!gpon_isUbmStarted())
    {
        goto skipUbmCnt;
    }

    for (i = 0; i < MAX_UBM_MON_ALLOC_ID_NUM; i++)
    {
        ubmStats_t *ubmStats = NULL;
        ubmRtStats_t *ubmRtSts = NULL;
        BAS_ObjectHandle ubmInstObj = NULL;
        BAS_ArrayHandle array_avgAllocLatencyDist;
        BAS_ArrayHandle array_sample;
        ubmSample_t *sample;
        ubmDataDist_t *ubmDist = NULL;
        uint16_t validSmpNum =0; /* valid sample number */
        char activeEvents[BUFFER_LEN_512];

        ubmStats = gpon_ubmStats_get(i);
        if ((ubmStats == NULL) ||
            ((ubmStats != NULL) && !ubmStats->allocId_mon->isExisted))
        {
            continue;
        }

        ubmInstObj = BAS_Array_AddObject(arrayUbm);
        if (ubmInstObj == NULL)
        {
            BAS_LOG_ERROR(("Failed to add instance obj for mon allocId(%d)!\n", ubmStats->allocId_mon->allocId));
            continue;
        }

        /* do this before gpon_ubmStats_lock */
        activeEvents[0] = '\0';
        get_ubmActiveEvts(i, activeEvents, sizeof(activeEvents));

        gpon_ubmStats_lock();

        ubmRtSts = &ubmStats->rtSts;
        ubmDist = ubmRtSts->allocLatencyDist.last;

        BAS_Object_AddUint32(ubmInstObj, "tcontId", ubmStats->allocId_mon->tcontId);
        BAS_Object_AddUint32(ubmInstObj, "allocId", ubmStats->allocId_mon->allocId);

        array_avgAllocLatencyDist = BAS_Object_AddArray(ubmInstObj, "avgAllocLatencyDist");
        CHECK_PTR_GOTO(array_avgAllocLatencyDist, skipAvgAllocLatencyDist);
        for (j = 0; j < MAX_UBM_DATA_DIST_NUM; j++)
        {
            BAS_Array_AddDouble(array_avgAllocLatencyDist, precisionLimit(SAFE_DIV(ubmDist->numDist[j] * 100.0, ubmDist->numTotal), 2));
        }

skipAvgAllocLatencyDist:

        BAS_Object_AddString(ubmInstObj, "activeEvents", activeEvents);

        array_sample = BAS_Object_AddArray(ubmInstObj, "sample");
        CHECK_PTR_GOTO(array_sample, skipSample);

        /* ring cache. +: valid, =: invalid(empty)
        case 1: +++++++++++++++++++++pWr++++++++++
        case 2: +++++++++++++++++++++pWr==========
        */
        /* only consider case 1, ignore case 2 which only occurs at the moment of UBM starting */
        sample = ubmRtSts->pWr;
        validSmpNum = ubmRtSts->smp_maxNum;

        /* to support multiple readers, here always report all samples in cache to each reader.
        It is the reader's responsibility to filter out the olders if needs */
        for (j = 0; j < validSmpNum; j++)
        {
            objectItem = BAS_Array_AddObject(array_sample);
            if (objectItem == NULL)
            {
                BAS_LOG_ERROR(("Failed to add ubm instance(%d) obj for mon allocId(%d)!\n", j, ubmStats->allocId_mon->allocId));
                goto next;
            }

            BAS_Object_AddUint64(objectItem, "timestampMilliSec", sample->tsToday.tv_sec * 1000 + sample->tsToday.tv_usec / 1000);
            BAS_Object_AddUint32(objectItem, "numOfAllocs", sample->allocNum);
            BAS_Object_AddUint64(objectItem, "avgReqUsRatebps", sample->reqUsRate);
            BAS_Object_AddUint64(objectItem, "avgAllocUsRatebps", sample->allocUsRate);
            BAS_Object_AddUint64(objectItem, "avgAllocSizeByte", sample->allocSize);
            BAS_Object_AddUint32(objectItem, "avgAllocLatencyMicroSec", sample->allocLatency);
            BAS_Object_AddUint64(objectItem, "avgAboveOccThreshByte", sample->aboveThreshByte);
            BAS_Object_AddUint64(objectItem, "queueOccByte", sample->queueOcc);
            BAS_Object_AddUint64(objectItem, "queuePassPacket", sample->queuePassPkt);
            BAS_Object_AddUint64(objectItem, "queuePassByte", sample->queuePassByte);
            BAS_Object_AddUint64(objectItem, "queueDropPacket", sample->queueDropPkt);
            BAS_Object_AddUint64(objectItem, "queueDropByte", sample->queueDropByte);
            BAS_Object_AddDouble(objectItem, "queueDropRate", precisionLimit(sample->queueDropRate, 6));

next:
            sample++;
            if (sample > (ubmRtSts->sample + ubmRtSts->smp_maxNum - 1)) /* reach end */
            {
                sample = ubmRtSts->sample; /* back to start */
            }
        }

skipSample:

        gpon_ubmStats_unlock();
    }

skipUbmCnt:


    /* ubmHistory counters */
    arrayUbmHistory = BAS_Object_AddArray(root, "ubmHistory");
    CHECK_PTR_GOTO(arrayUbmHistory, skipUbmHistoryCnt);

    /* only support specific query */
    if (!filter || (filter && strcmp(filter, "ubmHistory") && strcmp(filter, "?include=ubmHistory")))
    {
        goto skipUbmHistoryCnt;
    }

    if (!gpon_isUbmStarted())
    {
        goto skipUbmHistoryCnt;
    }

    for (i = 0; i < MAX_UBM_MON_ALLOC_ID_NUM; i++)
    {
        struct timeval tvCurr = {0};
        ubmStats_t *ubmStats = NULL;
        ubmHistStats_t *ubmHtSts = NULL;
        ubmEvtStats_t evtStats[UBM_ALM_MAX];
        int evtId;
        BAS_ObjectHandle ubmHistInstObj = NULL;
        BAS_ArrayHandle array_reqUsRateDist;
        BAS_ArrayHandle array_allocUsRateDist;
        BAS_ArrayHandle array_allocSizeDist;
        BAS_ArrayHandle array_allocLatencyDist;
        BAS_ArrayHandle array_aboveThreshByteDist;
        BAS_ArrayHandle array_evtStats;

        ubmStats = gpon_ubmStats_get(i);
        if ((ubmStats == NULL) ||
            ((ubmStats != NULL) && !ubmStats->allocId_mon->isExisted))
        {
            continue;
        }

        ubmHistInstObj = BAS_Array_AddObject(arrayUbmHistory);
        if (ubmHistInstObj == NULL)
        {
            BAS_LOG_ERROR(("Failed to add ubmHist instance obj for mon allocId(%d)!\n", ubmStats->allocId_mon->allocId));
            continue;
        }

        gettimeofday(&tvCurr, NULL);

        gpon_ubmStats_lock();

        ubmHtSts = &ubmStats->htSts;

        BAS_Object_AddUint32(ubmHistInstObj, "tcontId", ubmStats->allocId_mon->tcontId);
        BAS_Object_AddUint32(ubmHistInstObj, "allocId", ubmStats->allocId_mon->allocId);
        BAS_Object_AddUint32(ubmHistInstObj, "periodSec", tvCurr.tv_sec - ubmHtSts->tvStart.tv_sec);

        BAS_Object_AddUint64(ubmHistInstObj, "minReqUsRatebps", ubmHtSts->reqUsRate_min);
        BAS_Object_AddUint64(ubmHistInstObj, "maxReqUsRatebps", ubmHtSts->reqUsRate_max);
        BAS_Object_AddUint64(ubmHistInstObj, "avgReqUsRatebps", SAFE_DIV(ubmHtSts->reqUsRate_sum, ubmHtSts->sample_num) << 13); /* KB(Byte)ps -> bps */
        array_reqUsRateDist = BAS_Object_AddArray(ubmHistInstObj, "reqUsRateDist");
        CHECK_PTR_GOTO(array_reqUsRateDist, skipReqUsRateDist);
        for (j = 0; j < MAX_UBM_DATA_DIST_NUM; j++)
        {
            BAS_Array_AddDouble(array_reqUsRateDist, precisionLimit(SAFE_DIV(ubmHtSts->reqUsRate_dist[j] * 100.0, ubmHtSts->sample_num), 2));
        }

skipReqUsRateDist:

        BAS_Object_AddUint64(ubmHistInstObj, "minAllocUsRatebps", ubmHtSts->allocUsRate_min);
        BAS_Object_AddUint64(ubmHistInstObj, "maxAllocUsRatebps", ubmHtSts->allocUsRate_max);
        BAS_Object_AddUint64(ubmHistInstObj, "avgAllocUsRatebps", SAFE_DIV(ubmHtSts->allocUsRate_sum, ubmHtSts->sample_num) << 13); /* KB(Byte)ps -> bps */
        array_allocUsRateDist = BAS_Object_AddArray(ubmHistInstObj, "allocUsRateDist");
        CHECK_PTR_GOTO(array_allocUsRateDist, skipAllocUsRateDist);
        for (j = 0; j < MAX_UBM_DATA_DIST_NUM; j++)
        {
            BAS_Array_AddDouble(array_allocUsRateDist, precisionLimit(SAFE_DIV(ubmHtSts->allocUsRate_dist[j] * 100.0, ubmHtSts->sample_num), 2));
        }

skipAllocUsRateDist:

        BAS_Object_AddUint64(ubmHistInstObj, "minAllocSizeByte", ubmHtSts->allocSize_min);
        BAS_Object_AddUint64(ubmHistInstObj, "maxAllocSizeByte", ubmHtSts->allocSize_max);
        BAS_Object_AddUint64(ubmHistInstObj, "avgAllocSizeByte", SAFE_DIV(ubmHtSts->allocSize_sum, ubmHtSts->sample_num));
        array_allocSizeDist = BAS_Object_AddArray(ubmHistInstObj, "allocSizeDist");
        CHECK_PTR_GOTO(array_allocSizeDist, skipAllocSizeDist);
        for (j = 0; j < MAX_UBM_DATA_DIST_NUM; j++)
        {
            BAS_Array_AddDouble(array_allocSizeDist, precisionLimit(SAFE_DIV(ubmHtSts->allocSize_dist[j] * 100.0, ubmHtSts->sample_num), 2));
        }

skipAllocSizeDist:

        BAS_Object_AddUint32(ubmHistInstObj, "minAllocLatencyMicroSec", ubmHtSts->allocLatency_min);
        BAS_Object_AddUint32(ubmHistInstObj, "maxAllocLatencyMicroSec", ubmHtSts->allocLatency_max);
        BAS_Object_AddUint32(ubmHistInstObj, "avgAllocLatencyMicroSec", SAFE_DIV(ubmHtSts->allocLatency_sum, ubmHtSts->sample_num));
        array_allocLatencyDist = BAS_Object_AddArray(ubmHistInstObj, "allocLatencyDist");
        CHECK_PTR_GOTO(array_allocLatencyDist, skipAllocLatencyDist);
        for (j = 0; j < MAX_UBM_DATA_DIST_NUM; j++)
        {
            BAS_Array_AddDouble(array_allocLatencyDist, precisionLimit(SAFE_DIV(ubmHtSts->allocLatency_dist[j] * 100.0, ubmHtSts->sample_num), 2));
        }

skipAllocLatencyDist:

        BAS_Object_AddUint64(ubmHistInstObj, "minAboveOccThreshByte", ubmHtSts->aboveThreshByte_min);
        BAS_Object_AddUint64(ubmHistInstObj, "maxAboveOccThreshByte", ubmHtSts->aboveThreshByte_max);
        BAS_Object_AddUint64(ubmHistInstObj, "avgAboveOccThreshByte", SAFE_DIV(ubmHtSts->aboveThreshByte_sum, ubmHtSts->sample_num));
        array_aboveThreshByteDist = BAS_Object_AddArray(ubmHistInstObj, "aboveOccThreshDist");
        CHECK_PTR_GOTO(array_aboveThreshByteDist, skipAboveOccThreshDist);
        for (j = 0; j < MAX_UBM_DATA_DIST_NUM; j++)
        {
            BAS_Array_AddDouble(array_aboveThreshByteDist, precisionLimit(SAFE_DIV(ubmHtSts->aboveThreshByte_dist[j] * 100.0, ubmHtSts->sample_num), 2));
        }

skipAboveOccThreshDist:

        BAS_Object_AddUint32(ubmHistInstObj, "numOfAllocs", ubmHtSts->allocNum_sum);
        BAS_Object_AddUint64(ubmHistInstObj, "avgQueueOccByte", SAFE_DIV(ubmHtSts->queueOcc_sum, ubmHtSts->sample_num));
        BAS_Object_AddUint64(ubmHistInstObj, "queuePassPacket", ubmHtSts->queuePassPkt_sum);
        BAS_Object_AddUint64(ubmHistInstObj, "queuePassByte", ubmHtSts->queuePassByte_sum);
        BAS_Object_AddUint64(ubmHistInstObj, "queueDropPacket", ubmHtSts->queueDropPkt_sum);
        BAS_Object_AddUint64(ubmHistInstObj, "queueDropByte", ubmHtSts->queueDropByte_sum);
        BAS_Object_AddDouble(ubmHistInstObj, "avgQueueDropRate", precisionLimit(SAFE_DIV(ubmHtSts->queueDropRate_sum, ubmHtSts->sample_num), 6));

        /* event stats */
        memset(evtStats, 0, sizeof(evtStats));
        get_ubmEvtStats(i, evtStats);
        array_evtStats = BAS_Object_AddArray(ubmHistInstObj, "eventStats");
        for (evtId = UBM_ALM_MIN; evtId < UBM_ALM_MAX; evtId++)
        {
            BAS_ObjectHandle objItem = NULL;

            objItem = BAS_Array_AddObject(array_evtStats);
            if (objItem == NULL)
            {
                BAS_LOG_WARNING(("Failed to add objItem(%d)!\n", evtId));
                continue;
            }

            BAS_Object_AddString(objItem, "name", evtStats[evtId].name);
            /* here report delta. if number = 0, and durationSec != 0, that means an old event is continuing */
            BAS_Object_AddUint32(objItem, "number", evtStats[evtId].num - ubmHtSts->evtStats[evtId].num);
            BAS_Object_AddUint32(objItem, "durationSec", evtStats[evtId].duration - ubmHtSts->evtStats[evtId].duration);
        }


        /* clear ubmHistStats if telemetry from bas core scheduler */
        if (privParams->telSrc == TEL_SRC_SCHEDULER)
        {
            gpon_ubmHistStats_clear(ubmHtSts, evtStats);

            ubmHtSts->tvStart.tv_sec = tvCurr.tv_sec;
        }

        gpon_ubmStats_unlock();
    }

skipUbmHistoryCnt:

    return(rc);
}

/*
 * Custom service: get allocIds list, e.g.
 * bas-s> request gpon getAllocId
 */
void gpon_csHandler_getAllocId(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    BAS_ObjectHandle root;
    BAS_ObjectHandle objReq = NULL;
    BAS_ArrayHandle arrayAllocId;
    uint32_t isIncludeAll = false;
    BCM_Ploam_AllocIDs info;
    int ret;
    int i;

    objReq = BAS_Message_GetData(req);
    BAS_Object_GetUint32(objReq, "includeAll", &isIncludeAll);

    // MetadataHandle is the actual data that goes up to portal
    root = BAS_Object_Create();
    ret = gponCtl_getAllocIds(&info);
    CHECK_ERROR_GOTO("Fail to getAllocIds!", ret, exit);

    arrayAllocId = BAS_Object_AddArray(root, "allocIds");
    CHECK_PTR_ERROR_GOTO("Fail to add array!", arrayAllocId, ret, -1, exit);
    for (i = 0; i < info.numAllocIDs && i < BCM_PLOAM_NUM_DATA_TCONTS; i++)
    {
        BAS_ObjectHandle objItem = NULL;

        /* skip management allocId if not requesting all */
        if (info.management[i] && (!isIncludeAll))
        {
            continue;
        }

        objItem = BAS_Array_AddObject(arrayAllocId);
        if (objItem == NULL)
        {
            BAS_LOG_WARNING(("Failed to add objItem(%d)!\n", i));
            continue;
        }

        BAS_Object_AddUint32(objItem, "tcontId", info.tcontIDs[i]);
        BAS_Object_AddUint32(objItem, "allocId", info.allocIDs[i]);
        BAS_Object_AddBool(objItem, "management", info.management[i]);
    }

exit:
    if (ret !=0 )
    {
        BAS_Object_AddString(root, "ret", "FAIL");
    }

    // passes ownership to caller so no need to close
    BAS_Message_SetData(resp, root);
}
