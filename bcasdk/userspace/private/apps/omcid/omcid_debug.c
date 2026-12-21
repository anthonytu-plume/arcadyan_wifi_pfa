/***********************************************************************
 *
 *  Copyright (c) 2020 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:omcid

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
*      OMCID debug functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omciutl_cmn.h"
#include "omcipkt_defs.h"
#include "omcid_priv.h"
#include "omcid_debug.h"
#include "omcid_persist.h"
#include "omcisdk_api.h"
#include "omci_pm_api.h"
#include "omcidbgctl_defs.h"
#include "omcipm_drv_api.h"


/* ---- Private Constants and Types --------------------------------------- */

/* The debug OMCI message control block. */
typedef struct
{
    UINT16 tcIdCur;
    UINT8 devId;
    SINT8 msgType;
    UINT16 seqNum;
    SINT32 meClass;
    UINT16 meId;
    UINT16 attrMask;
    int attrNum;
    UINT16 contentStartOffset;
    UINT16 offset;
    char cmdBuf[BUFLEN_1024];
    omciPacket omciPkt;
} debugOmciMsgCtrl_t;


/* ---- Macro API definitions --------------------------------------------- */

#define debugOmciMsgCtrlInit(_x) \
{ \
    (_x)->devId = 0; \
    (_x)->msgType = 0; \
    (_x)->meClass = 0; \
    (_x)->meId = 0; \
    (_x)->attrMask = 0; \
    (_x)->attrNum = 0; \
    (_x)->contentStartOffset = 0; \
    (_x)->offset = 0; \
}

#define retOnNullToken(_token) \
{ \
    if ((_token) == NULL) \
    { \
        omciLog_error("Null token"); \
        return; \
    } \
}


/* ---- Private Function Prototypes --------------------------------------- */

void omcidDebug_sendOmciReqRaw(char *inStrP);

static void omcidDebug_setOmciCaptureMode(UBOOL8 adminMode,
  UBOOL8 overwriteFlag);
static void omcidDebug_setOmciCaptureReplayMode(UBOOL8 adminMode,
  UBOOL8 useAltFile, char *altFileNameP);
static void omcidDebug_setOmciCaptureViewMode(UBOOL8 useAltFile,
  char *altFileNameP);
static void omcidDebug_saveOmciCapture(UBOOL8 useAltFile,
  char *altFileNameP);
static void omcidDebug_restoreOmciCapture(UBOOL8 useAltFile,
  char *altFileNameP);

static void omcidDebug_dumpOmcidCtrlData(void);
static void omcidDebug_dumpInfo(UINT32 flag);
static void omcidDebug_dumpMeSchema(UINT16 meClass);
static void omcidDebug_dumpAlarmSeqNum(void);
static void omcidDebug_setAlarmSeqNum(UINT8 seqNum);

static void omcidDebug_setOmcidPromiscMode(UBOOL8 mode);

static void omcidDebug_setSwdlErrMode(eOmciDbgErr mode);
static void omcidDebug_setLogLevel(UINT8 logLevel);
static void omcidDebug_sendAvcByAttrMask(UINT16 meClass, UINT16 meId,
  UINT16 attrMask);
static void omcidDebug_sendAlarmByNum(UINT16 meClass, UINT16 meInst,
  UINT16 alarmNum, UBOOL8 setFlagB);


/* ---- Private Variables ------------------------------------------------- */

static const OmciDebugCmd OmciDebugCmdTable[] =
{
    {
        "omcidDebug_setOmciCaptureMode",
        (OmciDebugFunc)omcidDebug_setOmciCaptureMode
    },
    {
        "omcidDebug_setOmciCaptureReplayMode",
        (OmciDebugFunc)omcidDebug_setOmciCaptureReplayMode
    },
    {
        "omcidDebug_setOmciCaptureViewMode",
        (OmciDebugFunc)omcidDebug_setOmciCaptureViewMode
    },
    {
        "omcidDebug_saveOmciCapture",
        (OmciDebugFunc)omcidDebug_saveOmciCapture
    },
    {
        "omcidDebug_restoreOmciCapture",
        (OmciDebugFunc)omcidDebug_restoreOmciCapture
    },
    {
        "omcidDebug_dumpInfo",
        (OmciDebugFunc)omcidDebug_dumpInfo
    },
    {
        "omcidDebug_dumpMeSchema",
        (OmciDebugFunc)omcidDebug_dumpMeSchema
    },
    {
        "omcidDebug_dumpAlarmSeqNum",
        (OmciDebugFunc)omcidDebug_dumpAlarmSeqNum
    },
    {
        "omcidDebug_setAlarmSeqNum",
        (OmciDebugFunc)omcidDebug_setAlarmSeqNum
    },
    {
        "omcidDebug_setOmcidPromiscMode",
        (OmciDebugFunc)omcidDebug_setOmcidPromiscMode
    },
    {
        "omcidDebug_setSwdlErrMode",
        (OmciDebugFunc)omcidDebug_setSwdlErrMode
    },
    {
        "omcidDebug_setLogLevel",
        (OmciDebugFunc)omcidDebug_setLogLevel
    },
    {
        "omcidDebug_sendAlarmByNum",
        (OmciDebugFunc)omcidDebug_sendAlarmByNum
    },
    {
        "omcidDebug_sendAvcByAttrMask",
        (OmciDebugFunc)omcidDebug_sendAvcByAttrMask
    },
    {
        "omcipm_setTimerScaleFactor",
        (OmciDebugFunc)omcipm_setTimerScaleFactor
    },
#if defined(OMCI_RAW_MSG_SUPPORT)
    {
        "omciReq",
        (OmciDebugFunc)omcidDebug_sendOmciReq
    },
    {
        "omciReqRaw",
        (OmciDebugFunc)omcidDebug_sendOmciReqRaw
    }
#endif /* OMCI_RAW_MSG_SUPPORT */
};

static UINT32 OmciDebugCmdTableSize =
  sizeof(OmciDebugCmdTable)/sizeof(OmciDebugCmd);

static debugOmciMsgCtrl_t debugOmciMsgCtrl;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omcidDebug_setOmciCaptureMode
*  PURPOSE:   Enable/disable OMCI message capturing.
*  PARAMETERS:
*      adminMode - TRUE: enable capture, FALSE: disable capture.
*      overwriteFlag - TRUE: overwrite the existing file; FALSE: append.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_setOmciCaptureMode(UBOOL8 adminMode,
 UBOOL8 overwriteFlag)
{
    if (adminMode == TRUE)
    {
        omci_capture_control(overwriteFlag, RESTART);
    }
    else
    {
        omci_capture_control(overwriteFlag, STOP);
    }
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_setOmciCaptureReplayMode
*  PURPOSE:   Replay control on captured OMCI messages.
*  PARAMETERS:
*      adminMode - TRUE: start replay, FALSE: stop replay.
*      useAltFile - indication of using altFileNameP instead of default name.
*      altFileNameP - OMCI capture file to replay (if useAltFile is TRUE).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_setOmciCaptureReplayMode(UBOOL8 adminMode,
  UBOOL8 useAltFile, char *altFileNameP)
{
    if (adminMode == TRUE)
    {
        omci_capture_replay_control(useAltFile, altFileNameP, START);
    }
    else
    {
        omci_capture_replay_control(FALSE, NULL, STOP);
    }
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_setOmciCaptureViewMode
*  PURPOSE:   Viewing control on captured OMCI messages.
*  PARAMETERS:
*      useAltFile - indication of using altFileNameP instead of default name.
*      altFileNameP - OMCI capture file to use (if useAltFile is TRUE).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_setOmciCaptureViewMode(UBOOL8 useAltFile,
  char *altFileNameP)
{
    omci_capture_view(useAltFile, altFileNameP);
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_saveOmciCapture
*  PURPOSE:   Saving captured OMCI messages.
*  PARAMETERS:
*      useAltFile - indication of using altFileNameP instead of default name.
*      altFileNameP - OMCI capture file to use (if useAltFile is TRUE).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_saveOmciCapture(UBOOL8 useAltFile, char *altFileNameP)
{
    omci_capture_save(useAltFile, altFileNameP);
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_restoreOmciCapture
*  PURPOSE:   Restoring saved OMCI capture file.
*  PARAMETERS:
*      useAltFile - indication of using altFileNameP instead of default name.
*      altFileNameP - OMCI capture file to use (if useAltFile is TRUE).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_restoreOmciCapture(UBOOL8 useAltFile, char *altFileNameP)
{
    omci_capture_restore(useAltFile, altFileNameP);
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_dumpOmcidCtrlData
*  PURPOSE:   Dump OMCID control data.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_dumpOmcidCtrlData(void)
{
    OmcidCtrl_t *omcidCtrlP = getOmcidCtrl();

    omciPrintf("\n=========================================================\n");
    omciPrintf("OMCID control data:\n\n");
    omciPrintf("  logLevel      : %d\n", omcidCtrlP->logLevel);
    omciPrintf("  prevTcId      : [%d, %d]\n",
      omcidCtrlP->prevTcId[0], omcidCtrlP->prevTcId[1]);
    omciPrintf("  flags         : 0x%x\n", omcidCtrlP->flags);
    omciPrintf("  debugFlags    : 0x%x\n", omcidCtrlP->debugFlags.flags.all);
    omciPrintf("  omccVersion   : %d(0x%x)\n",
      omcidCtrlP->omccVersion, omcidCtrlP->omccVersion);
    omciPrintf("  mibDataSync   : %d\n", omcidCtrlP->mibDataSync);
    omciPrintf("  alarmSeqNum   : %d\n", omcidCtrlP->alarmSeqNum);
    omciPrintf("  ponLinkUp     : %d\n", omcidCtrlP->ponLinkUp);
    omciPrintf("  modelState    : %d\n", omcidCtrlP->modelState);
    omciPrintf("  modelDataSync : %u\n", omcidCtrlP->modelDataSync);
    omciPrintf("=========================================================\n\n");
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_dumpInfo
*  PURPOSE:   OMCI debug function to dump internal data.
*  PARAMETERS:
*      flag - input flag.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_dumpInfo(UINT32 flag)
{
    if (flag == OMCI_DUMP_MIB_RESET)
    {
        (void)omcidHelper_mibDataReset();
    }
    else if (flag == OMCI_DUMP_OMCID)
    {
        omcidDebug_dumpOmcidCtrlData();
    }
#if defined (ENABLE_OMCI_MIB_PERSIST)
    else if (flag == OMCI_DUMP_PERSIST)
    {
        mibPersist_dumpTrackingTable();
        mibPersist_dumpPersistFile();
    }
#endif /* ENABLE_OMCI_MIB_PERSIST */
    else if ((flag >= OMCI_DUMP_PM_MIN) && (flag <= OMCI_DUMP_PM_MAX))
    {
        pmapi_debugDumpInfo(flag);
        bcm_omcipmdebug_dumpInfo();
    }
    else if ((flag >= OMCI_DUMP_PAL_MIN) && (flag <= OMCI_DUMP_PAL_MAX))
    {
        osapi_debugDumpInfo(flag);
    }
    else if (flag < OMCI_DUMP_MIB_RESET)
    {
        osapi_debugDumpInfo(flag);
    }
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_dumpMeSchema
*  PURPOSE:   Dump the schema for the given ME class.
*  PARAMETERS:
*      meClass - ME class.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_dumpMeSchema(UINT16 meClass)
{
    osapi_debugDumpMeSchema(meClass);
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_dumpAlarmSeqNum
*  PURPOSE:   Dump OMCI alarm sequence number.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_dumpAlarmSeqNum(void)
{
    omciPrintf("Current OMCI Alarm Sequence Number: %d\n",
      getOmcidAlarmSeqNum());
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_setAlarmSeqNum
*  PURPOSE:   Set OMCI alarm sequence number.
*  PARAMETERS:
*      seqNum - input alarm sequence number.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_setAlarmSeqNum(UINT8 seqNum)
{
    setOmcidAlarmSeqNum(seqNum);

    omciPrintf("New OMCI Alarm Sequence Number: %u\n", seqNum);
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_setOmcidPromiscMode
*  PURPOSE:   Set OMCI promisc mode, it defines how omciMsgResult returned
*             to the OLT is set.
*  PARAMETERS:
*      mode - TRUE: always set to OMCI_MSG_RESULT_SUCCESS;
*             FALSE: Based on the actual processing result.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_setOmcidPromiscMode(UBOOL8 mode)
{
    setOmcidPromiscMode(mode);
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_setSwdlErrMode
*  PURPOSE:   Debug code to cause SWDL errors.
*  PARAMETERS:
*      mode - SWDL error mode.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_setSwdlErrMode(eOmciDbgErr mode)
{
    omciswdl_setErrorMode(mode);
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_setLogLevel
*  PURPOSE:   Set omcid logging level.
*  PARAMETERS:
*      logLevel - logging level.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_setLogLevel(UINT8 logLevel)
{
    omcid_setLogLevel(logLevel);
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_sendAlarmByNum
*  PURPOSE:   Build and send an OMCI Alarm message.
*  PARAMETERS:
*      meClass - ME class associated with the alarm.
*      meId - ME id associated with the alarm.
*      alarmNum - 0-based alarm number as defined in G.988.
*      setFlagB - active/clear alarm indication.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_sendAlarmByNum(UINT16 meClass, UINT16 meInst,
  UINT16 alarmNum, UBOOL8 setFlagB)
{
    OmciMdmOidClassId_t info = {0};
    UINT8 alarmMask[OMCI_PACKET_ALARM_BITMAP_SIZE] = {0};

    if (alarmNum > OMCI_PACKET_ALARM_NUM_MAX)
    {
        omciLog_error("Invalid alarm number, valid range [0, %d]",
          OMCI_PACKET_ALARM_NUM_MAX);
        return;
    }

    info.classId = meClass;
    omciUtl_classIdToOid(&info);
    if (info.mdmOid == 0)
    {
        omciLog_error("ME Class %d is not supported\n", meClass);
        return;
    }

    if (setFlagB != 0)
    {
        setAlarmBit(alarmMask, alarmNum);
    }

    omci_msg_send_alarm(info.mdmOid, meInst, alarmMask);
}

/*****************************************************************************
*  FUNCTION:  buildAvcByAttrMask
*  PURPOSE:   Build an OMCI AVC based on attribute mask.
*  PARAMETERS:
*      omciPktP - pointer to OMCI message.
*      devId - OMCI message device id.
*      meClass - AVC ME class.
*      meInst - AVC ME id.
*      attrMask - attribute mask in AVC.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      If needed, add support to use the extended message set.
*****************************************************************************/
static CmsRet buildAvcByAttrMask(omciPacket *omciPktP, UINT8 devId,
  UINT16 meClass, UINT16 meInst, UINT16 attrMask)
{
    CmsRet ret = CMSRET_SUCCESS;
    omciMsgResult msgResult;
    UINT16 copyLen = 0;

    if (devId != OMCI_PACKET_DEV_ID_A)
    {
        omciLog_error("devId %u not supported", devId);
        return CMSRET_METHOD_NOT_SUPPORTED;
    }

    memset(omciPktP, 0, sizeof(omciPacket));
    omciPktP->msgType = OMCI_MSG_TYPE_ATTRIBUTEVALUECHANGE;
    omciPktP->devId = devId;
    OMCI_HTONS(&omciPktP->classNo, meClass);
    OMCI_HTONS(&omciPktP->instId, meInst);
    OMCI_HTONS(&OMCI_PACKET_MSG(omciPktP)[0], attrMask);

    msgResult = mibHelper_getOmciObj(meClass, meInst, attrMask,
      omciPktP, OMCI_AVC_OVERHEAD, &copyLen);
    if (msgResult != OMCI_MSG_RESULT_SUCCESS)
    {
        ret = CMSRET_OBJECT_NOT_FOUND;
        omciLog_error("mibHelper_getOmciObj() failed, "
          "meClass=%u, meInst=%u, attrMask=0x%04x, ret=%d",
          meClass, meInst, attrMask, ret);
    }
    else
    {
        omci_msg_padding(omciPktP, OMCI_AVC_OVERHEAD + copyLen);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_sendAvcByAttrMask
*  PURPOSE:   Build and send an OMCI AVC based on attribute mask.
*  PARAMETERS:
*      meClass - AVC ME class.
*      meInst - AVC ME id.
*      attrMask - attribute mask in AVC.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidDebug_sendAvcByAttrMask(UINT16 meClass, UINT16 meId,
  UINT16 attrMask)
{
    omciPacket packet = {0};

    if (buildAvcByAttrMask(&packet, OMCI_PACKET_DEV_ID_A, meClass, meId,
      attrMask) == CMSRET_SUCCESS)
    {
        omci_msg_send_notification(&packet);
    }
    else
    {
        omciLog_error("buildAvcByAttrMask() failed, "
          "meClass=%u, meId=%u, attrMask=0x%04x",
          meClass, meId, attrMask);
    }
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_setDebugData
*  PURPOSE:   Process the debug data request.
*  PARAMETERS:
*      debugDataP - pointer to the debug data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet omcidDebug_setDebugData(OmciDebugData *debugDataP)
{
    CmsRet ret = CMSRET_SUCCESS;

    if (debugDataP == NULL)
    {
        omciLog_error("debugDataP is NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    omciUtl_redirectOutputs();

    if (debugDataP->msgType == OMCI_DEBUG_DATA_CMAC_MSG)
    {
        UINT8 psk[ONU_PSK_LEN] = {0};
        UINT8 result[ONU_PSK_LEN] = {0};

        if (osapi_debugGetPsk(&psk[0]) == CMSRET_SUCCESS)
        {
            omcidHelper_cryptoAesCmac128(&psk[0], debugDataP->data,
              debugDataP->dataLen, &result[0], sizeof(result));
        }
    }
    else if (debugDataP->msgType == OMCI_DEBUG_DATA_DDI_OMCID)
    {
        omciUtl_ddi(debugDataP->dataLen, debugDataP->data,
          (OmciDebugCmd*)OmciDebugCmdTable, OmciDebugCmdTableSize);
    }
    else
    {
        ret = osapi_debugProcReq(debugDataP);
    }

    omciUtl_restoreOutputs();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_buildSyncTimePayload
*  PURPOSE:   Parse, validate, and copy a G.988 A.3.33/A.2.33 SynchronizeTime
*             7-byte binary date/time payload from the CLI token stream into
*             the OMCI packet message buffer.
*  PARAMETERS:
*      seps - token separator string shared with the caller's strtok_r.
*      savedP - strtok_r saved-state pointer; advanced by one hex token.
*      omciPktP - OMCI packet whose MSG[0..6] will be overwritten.
*      offsetP - content offset; incremented by 7 on success (drives B.msgLen).
*  RETURNS:
*      TRUE - payload written successfully.
*      FALSE - parse or validation error; omciLog_error already emitted.
*  NOTES:
*      Called after the caller has confirmed the "DateTime" keyword token.
*      The next CLI token must be a 14-hex-char (7-byte) value,
*      quotes optional:
*        bytes [0:1] = year (big-endian uint16, e.g. 0x07EA = 2026)
*        byte  [2]   = month  (1-12)
*        byte  [3]   = day    (1-31)
*        byte  [4]   = hour   (0-23)
*        byte  [5]   = minute (0-59)
*        byte  [6]   = second (0-59)
*****************************************************************************/
static UBOOL8 omcidDebug_buildSyncTimePayload(const char *seps, char **savedP,
  omciPacket *omciPktP, UINT16 *offsetP)
{
    char hexSeps[] = "\"";
    char *hexSaveP = NULL;
    char *hexStr = NULL;
    char *token = NULL;
    UINT8 *binP = NULL;
    UINT32 binSize = 0;
    CmsRet hexRet = CMSRET_SUCCESS;
    UINT16 dtYear = 0;
    UINT8 dtMonth = 0, dtDay = 0;
    UINT8 dtHour = 0, dtMinute = 0, dtSecond = 0;

    /* Consume the hex value token from the shared strtok_r stream. */
    token = strtok_r(NULL, seps, savedP);
    if (token == NULL)
    {
        omciLog_error("SynchronizeTime: missing hex value after 'DateTime'"
          " keyword");
        return FALSE;
    }

    /* Strip surrounding quote characters if present. */
    hexStr = strtok_r(token, hexSeps, &hexSaveP);
    if (hexStr == NULL)
    {
        omciLog_error("SynchronizeTime: empty DateTime value");
        return FALSE;
    }

    /* Convert hex string to binary - must be exactly 7 bytes (14 hex chars). */
    hexRet = omciUtl_hexStringToBinaryBuf(hexStr, &binP, &binSize);
    if ((hexRet != CMSRET_SUCCESS) || (binSize != 7))
    {
        omciLog_error("SynchronizeTime: DateTime must be 14 hex chars"
          " (7 bytes), got '%s' (binSize=%u, ret=%d)",
          hexStr, binSize, (int)hexRet);
        omciMem_freeAndNullPtr(binP);
        return FALSE;
    }

    /*
     * Validate field ranges.  Reject out-of-range values early so that the
     * handler receives a well-formed payload.
     *
     * binP layout: [0][1]=year(BE), [2]=month, [3]=day,
     *              [4]=hour, [5]=minute, [6]=second
     */
    dtYear = ((UINT16)binP[0] << 8) | binP[1];
    dtMonth = binP[2];
    dtDay = binP[3];
    dtHour = binP[4];
    dtMinute = binP[5];
    dtSecond = binP[6];

    if ((dtYear < 1970) || (dtMonth < 1 || dtMonth > 12) ||
      (dtDay < 1 || dtDay > 31) || (dtHour > 23) ||
      (dtMinute > 59) || (dtSecond > 59))
    {
        omciLog_error("SynchronizeTime: DateTime field out of range:"
          " year=%u month=%u day=%u hour=%u min=%u sec=%u",
          dtYear, dtMonth, dtDay, dtHour, dtMinute, dtSecond);
        omciMem_freeAndNullPtr(binP);
        return FALSE;
    }

    omciLog_notice("SynchronizeTime DateTime: "
      "%04u-%02u-%02u %02u:%02u:%02u (hex=%s)",
      dtYear, dtMonth, dtDay, dtHour, dtMinute, dtSecond, hexStr);

    /* Copy 7 bytes into MSG[0..6] and advance the content offset. */
    if (memcpy_s(&OMCI_PACKET_MSG(omciPktP)[0],
      OMCI_PACKET_MSG_LEN_MAX(omciPktP->devId), binP, 7) != 0)
    {
        omciLog_error("SynchronizeTime: memcpy_s() failed");
        omciMem_freeAndNullPtr(binP);
        return FALSE;
    }

    *offsetP += 7;  /* Drives B.msgLen = 7 at the send stage. */

    omciMem_freeAndNullPtr(binP);
    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_sendOmciReq
*  PURPOSE:   Debug function to convert a text-based OMCI command string into
*             an OMCI message, and send to OMCID.
*  PARAMETERS:
*      inStrP - pointer to the OMCI command string.
*  RETURNS:
*      None.
*  NOTES:
*      The command string format is
*        (deviceId,command,meClass,meId,{attrName,attrVal...};
*
*      For example,
*
*      (A,MIBReset,OnuData,0);
*      (A,Set,TCont,32768,AllocId,2299);
*      (B,Create,GemPortNetworkCtp,1,PortIdValue,2299,TContPtr,32768,
*         Direction,3,UsTrafficMgmtPtr,32775,UsTrafficDescProfilePtr,65535,
*         DsPriQueuePtr,1032,DsTrafficDescProfilePtr,65535,EncryptionKeyRing,0);
*      (B,Create,VlanTaggingFilterData,1,VlanFilterList,
*        "02eb08260000000000000000000000000000000000000000",ForwardOperation,16,
*        NumberOfEntries,2);
*      (B,Set,ExtendedVlanTaggingOperationConfigurationData,1,
*        RxFrameVlanTagOperTable,"f800000080010002400f000000000018");
*      (A,SynchronizeTime,OnuG,0);
*      (A,SynchronizeTime,OnuG,0,DateTime,"07ea051a0e1e07");
*      (B,SynchronizeTime,OnuG,0,DateTime,"07ea051a0e1e07");
*****************************************************************************/
void omcidDebug_sendOmciReq(char *inStrP)
{
    debugOmciMsgCtrl_t *x = &debugOmciMsgCtrl;
    char *cmdStrP = x->cmdBuf;
    omciPacket *omciPktP = &(x->omciPkt);
    char seps[] = ",)";
    char *token;
    char *savedP = NULL;
    int numOfParams = 0;
    UINT32 idx;
    omciMeInfo_t *meInfoP = NULL;
    char attrName[BUFLEN_128] = {0};
    char attrValStr[BUFLEN_128] = {0};
    OmciParamInfo_t *attrInfoListP = NULL;
    UBOOL8 buildFailed = FALSE;

    /* Copy the input command to a command buffer for further processing. */
    cmsUtl_strncpy(cmdStrP, inStrP, BUFLEN_1024);

    /* Skip the leading characters that are not used. */
    while (*cmdStrP == '(')
    {
        cmdStrP++;
    }

    omciLog_debug("cmd=%s", cmdStrP);

    /* Initialize the OMCI message control block. */
    debugOmciMsgCtrlInit(x);

    /* First parameter is OMCI device identifier. */
    token = strtok_r(cmdStrP, seps, &savedP);
    retOnNullToken(token);
    x->devId = strtoul(token, (char**)NULL, 16);
    if ((x->devId != OMCI_PACKET_DEV_ID_A) && (x->devId != OMCI_PACKET_DEV_ID_B))
    {
        omciLog_error("Invalid OMCI device id %s", token);
        return;
    }

    /* Next parameter is OMCI command type. */
    token = strtok_r(NULL, seps, &savedP);
    retOnNullToken(token);
    if ((x->msgType = omciUtl_getOmciMsgTypeByName(token)) < 0)
    {
        omciLog_error("Invalid OMCI message type %s", token);
        return;
    }

    numOfParams++;

    /* For certain OMCI commands, next parameter is the sequence number. */
    if ((x->msgType == OMCI_MSG_TYPE_GETALLALARMSNEXT) ||
      (x->msgType == OMCI_MSG_TYPE_MIBUPLOADNEXT) ||
      (x->msgType == OMCI_MSG_TYPE_GETNEXT))
    {
        int seqNum = 0;

        token = strtok_r(NULL, seps, &savedP);
        retOnNullToken(token);
        if (sscanf(token, "Seq%u", &seqNum) == 1)
        {
            x->seqNum = (UINT16)seqNum;
        }
        else
        {
            omciLog_error("Invalid format, expecting Seq%%u");
            return;
        }
    }

    /* Next parameter is OMCI ME name. */
    token = strtok_r(NULL, seps, &savedP);
    retOnNullToken(token);
    if ((x->meClass = omciUtl_getOmciMeClassByName(token)) < 0)
    {
        omciLog_error("Invalid OMCI ME class %s", token);
        return;
    }

    numOfParams++;

    /* Next parameter is OMCI ME ID. */
    token = strtok_r(NULL, seps, &savedP);
    retOnNullToken(token);
    x->meId = atoi(token);

    numOfParams++;

    meInfoP = omciUtl_getOmciMeInfo(x->meClass);
    if (meInfoP == NULL)
    {
        omciLog_error("getOmciMeInfo() failed, meClass=%d", x->meClass);
        return;
    }

    /*
     * Find number of attributes for this ME. attrInfoListP is also used to
     * store the attribute values extracted from cmdStrP.
     */
    if (osapi_getParamInfo(meInfoP->mdmOid, &attrInfoListP, &(x->attrNum))
      != CMSRET_SUCCESS)
    {
        omciLog_error("omcimib_getParamInfo() failed, meClass=%d", x->meClass);
        return;
    }

    omciLog_debug("meClass=%d, meId=%d", x->meClass, x->meId);

    x->tcIdCur++;
    x->contentStartOffset = x->offset;

    /* Update the message content starting offset. */
    if ((x->msgType == OMCI_MSG_TYPE_SET) || (x->msgType == OMCI_MSG_TYPE_SETTABLE))
    {
        x->offset += OMCI_SET_OVERHEAD;
    }

    /* Update omciPacket header. */
    memset(&(x->omciPkt), 0, sizeof(omciPacket));
    OMCI_HTONS(omciPktP->tcId, x->tcIdCur);
    omciPktP->msgType = OMCI_MSG_TYPE_AR(x->msgType);
    omciPktP->devId = x->devId;
    OMCI_HTONS(&omciPktP->classNo[0], x->meClass);
    OMCI_HTONS(&omciPktP->instId[0], x->meId);

    /* SynchronizeTime (G.988 A.3.33/A.2.33). */
    if (x->msgType == OMCI_MSG_TYPE_SYNCHRONIZETIME)
    {
        token = strtok_r(NULL, seps, &savedP);

        if (token != NULL && strcmp(token, "DateTime") == 0)
        {
            /* Time present - extract the 7-byte binary date/time payload. */
            if (!omcidDebug_buildSyncTimePayload(seps, &savedP, omciPktP,
              &x->offset))
            {
                return;
            }
        }
        else if (token != NULL && token[0] >= 'A')
        {
            /*
             * A token that starts with an upper-case letter is likely a
             * mistyped keyword (e.g. "Datetime" instead of "DateTime").
             * Flag it so the user can correct the command.
             */
            omciLog_error("SynchronizeTime: expected 'DateTime' keyword,"
              " got '%s'", token);
            return;
        }
        /*
         * else: time absent. NULL means no extra token (clean command
         * termination). Any single non-alpha character such as ';' or '"'
         * is a CLI artifact - treat as time absent and continue.
         */
    }

    /* Now check variable number of attributes. */
    idx = 0;
    token = strtok_r(NULL, seps, &savedP);
    while (token != NULL)
    {
        omciLog_debug("idx %d, token=%s", idx, token);

        /*
         * Each attribute has name and value. For Get/GetNext/GetCurrentData
         * commands, the value is ignored.
         */
        if ((idx % 2) == 0)
        {
            cmsUtl_strncpy(attrName, token, BUFLEN_128);
        }
        else
        {
            cmsUtl_strncpy(attrValStr, token, BUFLEN_128);

            /*
             * Use OMCI_PACKET_MSG_LEN_MAX instead of OMCI_PACKET_MSG_LEN
             * below, as OMCI_PACKET_MSG_LEN (the actual OMCI message length)
             * may be unknown before the OMCI message is fully assembled.
             */
            if (msgHelper_buildAttrBinBufFromNameStr(x->msgType,
              x->meClass, x->attrNum, attrInfoListP, attrName, attrValStr,
              (UINT8*)&OMCI_PACKET_MSG(omciPktP)[0],
              OMCI_PACKET_MSG_LEN_MAX(omciPktP->devId),
              &(x->offset), &(x->attrMask)) != CMSRET_SUCCESS)
            {
                buildFailed = TRUE;
            }
            omciLog_debug("idx=%u, name=%s, val=%s, offset=%u, attrMask=0x%x",
              idx, attrName, attrValStr, x->offset, x->attrMask);
        }

        token = strtok_r(NULL, seps, &savedP);
        numOfParams++;
        idx++;
    }

    omciLog_debug("OMCI content size %u", x->offset - x->contentStartOffset);

    /* Set the attribute mask. */
    if ((x->msgType == OMCI_MSG_TYPE_GET) ||
      (x->msgType == OMCI_MSG_TYPE_GETNEXT) ||
      (x->msgType == OMCI_MSG_TYPE_GETCURRENTDATA) ||
      (x->msgType == OMCI_MSG_TYPE_SET) ||
      (x->msgType == OMCI_MSG_TYPE_SETTABLE))
    {
        OMCI_HTONS(&OMCI_PACKET_MSG(omciPktP)[0], x->attrMask);
    }

    /* Set the command sequence number. */
    if (x->msgType == OMCI_MSG_TYPE_GETNEXT)
    {
        OMCI_HTONS(&OMCI_PACKET_MSG(omciPktP)[2], x->seqNum);
    }

    if (x->devId == OMCI_PACKET_DEV_ID_B)
    {
        OMCI_HTONS(&omciPktP->B.msgLen, x->offset - x->contentStartOffset);
    }

    if (buildFailed)
    {
        omciLog_error("One or more attribute values failed to convert");
        return;
    }

    /* Invoke OMCI message handler. */
    (void)omci_msg_handler(omciPktP, OMCI_PACKET_SIZE(omciPktP));
}

/*****************************************************************************
*  FUNCTION:  omcidDebug_sendOmciReqRaw
*  PURPOSE:   Debug function to convert a raw OMCI command string into
*             an OMCI message, and send to OMCID.
*  PARAMETERS:
*      inStrP - pointer to the OMCI command string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcidDebug_sendOmciReqRaw(char *inStrP)
{
    debugOmciMsgCtrl_t *x = &debugOmciMsgCtrl;
    char *cmdStrP = x->cmdBuf;
    omciPacket *omciPktP = &(x->omciPkt);
    UINT8 *bin = NULL;
    UINT32 binSize = 0;
    UINT32 crc32;
    CmsRet ret = CMSRET_SUCCESS;

    if (inStrP == NULL)
    {
        omciLog_error("inStrP is NULL");
        return;
    }

    /* Copy the input command to a command buffer for further processing. */
    cmsUtl_strncpy(cmdStrP, inStrP, BUFLEN_1024);

    omciLog_debug("cmd=%s", cmdStrP);

    ret = omciUtl_hexStringToBinaryBuf(cmdStrP, &bin, &binSize);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omciUtl_hexStringToBinaryBuf() failed: '%s' (len=%u)",
          cmdStrP, (UINT32)strlen(cmdStrP));
        return;
    }

    /*
     * OMCI_PACKET_SIZE() for device A is a fixed constant independent of
     * binSize; clear the persistent buffer so a short/partial raw command
     * cannot leak stale bytes from a previous debug request into the
     * packet handed to omci_msg_handler().
     */
    memset(&(x->omciPkt), 0, sizeof(x->omciPkt));

    if (memcpy_s(&(x->omciPkt), sizeof(x->omciPkt), bin, binSize) != 0)
    {
        omciLog_error("memcpy_s() failed, dsz=%zu, binSize=%u",
          sizeof(x->omciPkt), binSize);
    }
    else
    {
        crc32 = omciUtl_getCrc32(-1, (char*)omciPktP,
          OMCI_PACKET_SIZE(omciPktP) - OMCI_PACKET_MIC_SIZE);
        OMCI_HTONL(OMCI_PACKET_CRC(omciPktP), crc32);

        /* Invoke OMCI message handler. */
        (void)omci_msg_handler(omciPktP,
          (binSize > OMCI_PACKET_SIZE(omciPktP)) ?
          binSize : OMCI_PACKET_SIZE(omciPktP));
    }

    omciMem_freeAndNullPtr(bin);
}
