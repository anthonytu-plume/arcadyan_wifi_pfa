/***********************************************************************
 *
 *  Copyright (c) 2007 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2007:proprietary:omcid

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
*      OMCI message handler functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>
#include <pthread.h>

#include "owsvc_api.h"
#include "omcisdk_api.h"
#include "owrut_api.h"
#include "omciutl_cmn.h"
#include "omci_pm_api.h"
#include "omcid_priv.h"
#include "omcid_pktapi.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    int (*pMsgHandler)(omciPacket *, int);
    UINT8 incMibDataSync;
    char name[BUFLEN_32];
} omciMsgHandler_t;

typedef struct
{
    CmsTimestamp start;
    CmsTimestamp current;
    CmsTimestamp delta;
} MibUploadTime_t;

/*
 * Parsed date/time fields from the incoming frame defined in G.988
 * A.3.33/A.2.33.
 * Both timePresent and datePresent are FALSE when all seven bytes are zero
 * (legacy "time absent" case - backward compatible with pre-extension OLTs).
 */
typedef struct
{
    UINT16 year;
    UINT8 month;
    UINT8 day;
    UINT8 hour;
    UINT8 minute;
    UINT8 second;
    UBOOL8 timePresent;   /* TRUE: any field non-zero. */
    UBOOL8 datePresent;   /* TRUE: year, month, and day all non-zero. */
} OmciSyncTimeInfo_t;


/* ---- Macro API definitions --------------------------------------------- */

#define OMCI_MSG_GET_ATTR_MASK(_pPacket)            \
    ( (OMCI_PACKET_MSG(_pPacket)[0] << 8) | OMCI_PACKET_MSG(_pPacket)[1] )
#define OMCI_MSG_GET_SEQUENCE_NUM(_pPacket)            \
    ( (OMCI_PACKET_MSG(_pPacket)[2] << 8) | OMCI_PACKET_MSG(_pPacket)[3] )
#define OMCI_MSG_SET_ATTR_MASK(_pPacket, off, mask) \
    do {                                                 \
        OMCI_PACKET_MSG(_pPacket)[off] = (UINT8)((mask >> 8) & 0xff); \
        OMCI_PACKET_MSG(_pPacket)[off+1] = (UINT8)(mask & 0xff);      \
    } while (0)

/* Send OMCI response with error code and return. */
#define omciSendErrRspRet(pkt, reason, pad) \
{ \
    OMCI_PACKET_MSG(pkt)[0] = reason; \
    omci_msg_padding(pkt, pad); \
    omci_msg_send_response(pkt); \
    return OMCI_PACKET_MSG(pkt)[0]; \
}

#define isOnuDataMeInst(c, i) ((c == 2) && (i == 0))

/*
 * For several OMCI actions/message types (MIB Upload, MIB Upload Next,
 * Get All Alarms, Get All Alarms Next, etc.), the response messages do
 * not include the result and reason code field. In these instances, if
 * errors occur during the request processing, the response message
 * content should be padded with all zeros.
 */
#define omciSendEmptyContentRsp(pkt) \
{ \
    /* Padding with all 0 in message content. */ \
    omci_msg_padding(pPacket, 0); \
    omci_msg_send_response(pPacket); \
}

#define getOmccBackwardMode() omccBackwardMode
#define isOmccVersionBackward(ov) (ov <= OMCC_VERSION_2009AMD2A)

static inline UINT8 getIncOmcidAlarmSeqNum(void)
{
    incOmcidAlarmSeqNum();
    return getOmcidAlarmSeqNum();
}

/* Whether the 16-byte buffer is an IPv4 address. */
#define isBufAddrIpv4(_p) \
  (omciUtl_isBufEmpty(((UINT8*)(_p) + OMCI_IPV4_ADDR_LEN), \
  (OMCI_IPV6_ADDR_LEN - OMCI_IPV4_ADDR_LEN)) == TRUE)


/* ---- Private Function Prototypes --------------------------------------- */

/* OMCI transmission utility functions. */
typedef enum
{
    OMCI_TX_TYPE_RESPONSE,
    OMCI_TX_TYPE_RETRANSMISSION,
    OMCI_TX_TYPE_NOTIFICATION
} omciTxType_e;

/* OMCI command handlers. */
static int omci_msg_handler_InvalidCmd(omciPacket *pPacket, int len);
static int omci_msg_handler_Create(omciPacket *pPacket, int len);
static int omci_msg_handler_Delete(omciPacket *pPacket, int len);
static int omci_msg_handler_Set(omciPacket *pPacket, int len);
static int omci_msg_handler_Get(omciPacket *pPacket, int len);
static int omci_msg_handler_GetAllAlarms(omciPacket *pPacket, int len);
static int omci_msg_handler_GetAllAlarmsNext(omciPacket *pPacket, int len);
static int omci_msg_handler_MIBUpload(omciPacket *pPacket, int len);
static int omci_msg_handler_MIBUploadNext(omciPacket *pPacket, int len);
static int omci_msg_handler_MIBReset(omciPacket *pPacket, int len);
static int omci_msg_handler_Test(omciPacket *pPacket, int len);
static int omci_msg_handler_StartSoftwareDownload(omciPacket *pPacket, int len);
static int omci_msg_handler_DownloadSection(omciPacket *pPacket, int len);
static int omci_msg_handler_EndSoftwareDownload(omciPacket *pPacket, int len);
static int omci_msg_handler_ActivateImage(omciPacket *pPacket, int len);
static int omci_msg_handler_CommitImage(omciPacket *pPacket, int len);
static int omci_msg_handler_SynchronizeTime(omciPacket *pPacket, int len);
static int omci_msg_handler_Reboot(omciPacket *pPacket, int len);
static int omci_msg_handler_GetNext(omciPacket *pPacket, int len);
static int omci_msg_handler_GetCurrent(omciPacket *pPacket, int len);
static int omci_msg_handler_SetTable(omciPacket *pPacket, int len);
static int omci_msg_handler_notms(omciPacket *pPacket, int len);

/* OMCI message handling utility functions. */
static omciMsgResult checkUnsupportedAttrMask(const omciMeInfo_t *meInfoP,
  UINT16 attrMask, UINT16 *optAttrMaskP, UINT16 *exeAttrMaskP);
static omciMsgResult getCmdPreCheck(UINT16 meClass, UINT32 meInst,
  UINT16 attrMask, UINT16 *optAttrMaskP, UINT16 *exeAttrMaskP);
static omciMsgResult setCmdPreCheck(UINT16 meClass, UINT32 meInst,
  UINT16 attrMask, UBOOL8 isSetTableCmd, UINT16 *optAttrMaskP,
  UINT16 *exeAttrMaskP);
static UBOOL8 isDataPathlAttrUpdatedBySet(UINT16 meClass, UINT16 attrMask);
static int commonGetHandler(omciPacket *pPacket, int len,
  UBOOL8 isGetCurrent);
static int mibUploadError(omciPacket *pPacket);
static void synchronizeTime(void *handle);
static SINT32 setMeTypesEntry(UINT32 meClass, omciMeInfo_t *meInfoP,
  void *contextP);
static CmsRet buildAvc(omciPacket *omciPktP, UINT8 devId, UINT16 meOid,
  UINT16 meId, UINT8 paramNum, va_list ap);
static int transmitOmciMsg(omciPacket *pPacket, omciTxType_e txType,
  const char *contextP);
static int validateOmciMsgSize(omciPacket *pPacket, int len);
static int validateOmciMsgDevId(omciPacket *pPacket);
static void updateOmciMsgStats(omciPacket *pPacket);
static void logOmciMsgError(omciPacket *pPacket, UINT8 msgType,
  omciMsgResult msgResult);
static int handleOmciMsgRetransmission(omciPacket *pPacket, int len,
  UINT8 prio, OmcidCtrl_t *omcidCtrlP);

static void testIpHostConfig(UINT16 tcIdPrio, UINT16 meOid,
  UINT16 meInst, omciPacket *pPacket);


/* ---- Private Variables ------------------------------------------------- */

static MibUploadTime_t MibUploadTime;

/* To work with OLT implementations still based on G.984.4. */
static UBOOL8 omccBackwardMode = FALSE;

static UINT16 numberOf15MinInterval = 0;

/*
 * Flag set by message handlers to request model path scheduling. It is
 * checked in the dispatch loop after mibHelper_updateDataSync() so that
 * omcid_scheduleHandleModelPath() sees the already-incremented
 * mibDataSync value.
 */
static UBOOL8 pendingModelPathSchedule = FALSE;

static char resultMessageTable[OMCI_MSG_RESULT_MAX][BUFLEN_64] =
{
    [OMCI_MSG_RESULT_SUCCESS]         = "Success",
    [OMCI_MSG_RESULT_PROC_ERROR]      = "Process error",
    [OMCI_MSG_RESULT_NOT_SUPPORTED]   = "Not Supported",
    [OMCI_MSG_RESULT_PARM_ERROR]      = "Parameter error",
    [OMCI_MSG_RESULT_UNKNOWN_ME]      = "Unknown managed entity",
    [OMCI_MSG_RESULT_UNKNOWN_ME_INST] = "Unknown managed entity instance",
    [OMCI_MSG_RESULT_DEV_BUSY]        = "Device is busy",
    [OMCI_MSG_RESULT_ME_INST_EXISTS]  = "Managed entity instance already exists",
    [OMCI_MSG_RESULT_ATTR_FAILED]     = "Attribute(s) failed or unknown"
};

/* G.988 - OMCI Message Types */
static omciMsgHandler_t omciMsgHandler[OMCI_PACKET_MT_MAX] = {
    [0]  = {&omci_msg_handler_InvalidCmd, 0, "Invalid"},
    [1]  = {&omci_msg_handler_InvalidCmd, 0, "Invalid"},
    [2]  = {&omci_msg_handler_InvalidCmd, 0, "Invalid"},
    [3]  = {&omci_msg_handler_InvalidCmd, 0, "Invalid"},
    [4]  = {&omci_msg_handler_Create, 1, "Create"},
    [5]  = {&omci_msg_handler_InvalidCmd, 0, "Invalid"},
    [6]  = {&omci_msg_handler_Delete, 1, "Delete"},
    [7]  = {&omci_msg_handler_InvalidCmd, 0, "Invalid"},
    [8]  = {&omci_msg_handler_Set, 1, "Set"},
    [9]  = {&omci_msg_handler_Get, 0, "Get"},
    [10] = {&omci_msg_handler_InvalidCmd, 0, "Invalid"},
    [11] = {&omci_msg_handler_GetAllAlarms, 0, "Get All Alarms"},
    [12] = {&omci_msg_handler_GetAllAlarmsNext, 0, "Get All Alarms Next"},
    [13] = {&omci_msg_handler_MIBUpload, 0, "MIB Upload"},
    [14] = {&omci_msg_handler_MIBUploadNext, 0, "MIB Upload Next"},
    [15] = {&omci_msg_handler_MIBReset, 0, "MIB Reset"},
    [16] = {&omci_msg_handler_InvalidCmd, 0, "Alarm"},
    [17] = {&omci_msg_handler_InvalidCmd, 0, "Attribute Value Change"},
    [18] = {&omci_msg_handler_Test, 0, "Test"},
    [19] = {&omci_msg_handler_StartSoftwareDownload, 1, "Start Software Download"},
    [20] = {&omci_msg_handler_DownloadSection, 0, "Download Section"},
    [21] = {&omci_msg_handler_EndSoftwareDownload, 1, "End Software Download"},
    [22] = {&omci_msg_handler_ActivateImage, 1, "Activate Image"},
    [23] = {&omci_msg_handler_CommitImage, 1, "Commit Image"},
    [24] = {&omci_msg_handler_SynchronizeTime, 0, "Synchronize Time"},
    [25] = {&omci_msg_handler_Reboot, 0, "Reboot"},
    [26] = {&omci_msg_handler_GetNext, 0, "Get Next"},
    [27] = {&omci_msg_handler_InvalidCmd, 0, "Test result"},
    [28] = {&omci_msg_handler_GetCurrent, 0, "Get Current Data"},
    [29] = {&omci_msg_handler_SetTable, 1, "Set Table"},
    [30] = {&omci_msg_handler_InvalidCmd, 0, "Invalid"},
    [31] = {&omci_msg_handler_InvalidCmd, 0, "Invalid"}
};


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  transmitOmciMsg
*  PURPOSE:   Common function for transmitting an OMCI message.
*  PARAMETERS:
*      pPacket - pointer to OMCI message to transmit.
*      txType - type of transmission (response, retransmission, notification).
*      contextP - context string for error messages.
*  RETURNS:
*      0 on success, -1 on failure.
*  NOTES:
*      None.
*****************************************************************************/
static int transmitOmciMsg(omciPacket *pPacket, omciTxType_e txType,
  const char *contextP)
{
    int txSize = OMCI_PACKET_SIZE(pPacket) - OMCI_PACKET_MIC_SIZE;
    int txCount = gpon_omci_api_transmit(pPacket, txSize);

    if ((txCount == -1) && (errno == ENOLINK))
    {
        /* OMCI Port has been deleted, this is not an error condition. */
        omciLog_notice("OMCI Port has been deleted, continue");
        return 0;
    }
    else if (txCount != txSize)
    {
        /* Transmission failed. */
        omciLog_error("Failed to transmit %s (sent=%d, expected=%d)",
          contextP, txCount, txSize);
        OMCID_STATS_INC(txErrors);
        return -1;
    }
    else
    {
        /* Transmission successful, update statistics. */
        switch (txType)
        {
            case OMCI_TX_TYPE_RESPONSE:
                OMCID_STATS_INC(txResponsePackets);
                break;
            case OMCI_TX_TYPE_RETRANSMISSION:
                OMCID_STATS_INC(txRetransmissions);
                break;
            case OMCI_TX_TYPE_NOTIFICATION:
                /* Notification stats are handled separately by message type. */
                if (pPacket->msgType == OMCI_MSG_TYPE_ATTRIBUTEVALUECHANGE)
                {
                    OMCID_STATS_INC(txAvcPackets);
                }
                else if (pPacket->msgType == OMCI_MSG_TYPE_ALARM)
                {
                    OMCID_STATS_INC(txAlarmPackets);
                }
                break;
            default:
                break;
        }
        return 0;
    }
}

/*****************************************************************************
*  FUNCTION:  omci_msg_padding
*  PURPOSE:   Pad the OMCI message with 0.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      start - padding starting offset.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_msg_padding(omciPacket *pPacket, int start)
{
    int n = OMCI_PACKET_A_MSG_SIZE - start;

    /* No padding for Extended messages, set msglen instead */
    if (OMCI_CHECK_DEV_ID_B(pPacket))
    {
        if ((start < 0) || (start > OMCI_PACKET_B_MSG_SIZE_MAX))
        {
            omciLog_error("Invalid Extended msgLen (start %d, max %d)",
              start, OMCI_PACKET_B_MSG_SIZE_MAX);
            return;
        }
        OMCI_HTONS(&pPacket->B.msgLen, start);
        return;
    }

    if (n < 0)
    {
        omciLog_error("Invalid Padding Size (n %d, start %d)", n, start);
        return;
    }

    memset(&OMCI_PACKET_MSG(pPacket)[start], 0, n);
}

/*****************************************************************************
*  FUNCTION:  omci_msg_send_response
*  PURPOSE:   Construct and send OMCI response message.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*  RETURNS:
*      None.
*  NOTES:
*      Key operations:
*      1. Response construction:
*      - Preserve transaction ID and ME class/instance information.
*      - Handle both baseline (0x0A) and extended (0x0B) formats.
*
*      2. Transmission handling:
*      - Update transmission statistics for monitoring.
*      - Store response (per-priority-based) for potential retransmission.
*****************************************************************************/
void omci_msg_send_response(omciPacket *pPacket)
{
    /* If request bit is 0, then do not send response. */
    if (OMCI_PACKET_AR(pPacket) == 0)
    {
        return;
    }

#if !defined(OMCID_DISABLE_RESPONSE)
    int prio = OMCI_PACKET_PRIORITY(pPacket);
    OmcidCtrl_t *omcidCtrlP = getOmcidCtrl();
    omciPacket *rspPacketP = &omcidCtrlP->prevRspPacket[prio];

    /* Update response message header. */
    memset(rspPacketP, 0x0, sizeof(omciPacket));
    rspPacketP->tcId[0] = pPacket->tcId[0];
    rspPacketP->tcId[1] = pPacket->tcId[1];
    rspPacketP->msgType = 0x20 | OMCI_PACKET_MT(pPacket);
    rspPacketP->devId   = pPacket->devId;
    rspPacketP->classNo[0] = pPacket->classNo[0];
    rspPacketP->classNo[1] = pPacket->classNo[1];
    rspPacketP->instId[0]  = pPacket->instId[0];
    rspPacketP->instId[1]  = pPacket->instId[1];

    /* Save the response message. */
    (void)memcpy_s(OMCI_PACKET_MSG(rspPacketP),
      OMCI_PACKET_MSG_LEN_MAX(rspPacketP->devId),
      OMCI_PACKET_MSG(pPacket), OMCI_PACKET_MSG_LEN(pPacket));

    if (OMCI_CHECK_DEV_ID_A(pPacket))
    {
        rspPacketP->A.trailer[3] = OMCI_PACKET_CPCS_SDU_LEN;
    }
    else if (OMCI_CHECK_DEV_ID_B(pPacket))
    {
        rspPacketP->B.msgLen[0] = pPacket->B.msgLen[0];
        rspPacketP->B.msgLen[1] = pPacket->B.msgLen[1];
    }

    /* Save TC ID. */
    omcidCtrlP->prevTcId[prio] = OMCI_PACKET_TC_ID(pPacket);

    omciLog_notice(" Response Message:\n");
    OMCID_DUMP_PACKET(rspPacketP, OMCI_PACKET_SIZE(rspPacketP));

    /* If replay is active, then do not send response. */
    if (omciCaptureIsReplaying())
    {
        return;
    }

    /* Capture every OMCI response packet. */
    omci_capture_msg((UINT8*)rspPacketP, OMCI_PACKET_SIZE(rspPacketP));

    /* Send response packet to driver if requester is not HTTPD. */
    if ((pPacket->src_eid != EID_HTTPD) && (pPacket->src_eid != EID_MHD_GPON))
    {
        /* Transmit response message using the common function. */
        (void)transmitOmciMsg(rspPacketP, OMCI_TX_TYPE_RESPONSE,
          "OMCI response");
    }
#endif
}

/*****************************************************************************
*  FUNCTION:  checkUnsupportedAttrMask
*  PURPOSE:   Classify unsupported bits in attrMask against the ME's optional
*             and supported masks. Shared by getCmdPreCheck/setCmdPreCheck.
*  PARAMETERS:
*      meInfoP - pointer to ME info.
*      attrMask - attribute mask from the OMCI command.
*      optAttrMaskP - returned optional attribute mask (may be NULL).
*      exeAttrMaskP - returned execution attribute mask (may be NULL).
*  RETURNS:
*      OMCI_MSG_RESULT_SUCCESS if all requested attributes are supported,
*      OMCI_MSG_RESULT_ATTR_FAILED otherwise.
*  NOTES:
*      Reference: Table A.1.1-1 "Result and reason codes" in G.988.
*      Two kinds of attribute masks are used when ATTR_FAILED result/reason
*      is raised:
*      - optional attribute mask coding, which indicates whether the
*      optional attribute is supported; the OLT is expected to tolerate
*      their absence.
*      - attribute execution mask coding, which indicates whether the
*      mandatory/optional attribute was executed.
*      If one or more optional attributes are not supported by the
*      ONU, the optional attribute mask coding for each unsupported
*      optional attribute becomes 1 while the corresponding attribute
*      execution mask coding remains 0.
*      If one or more mandatory or optional attributes were not
*      executed by the ONU, the optional attribute mask coding
*      remains 0, while the attribute execution mask coding becomes 1
*      for each failed attribute.
*****************************************************************************/
static omciMsgResult checkUnsupportedAttrMask(const omciMeInfo_t *meInfoP,
  UINT16 attrMask, UINT16 *optAttrMaskP, UINT16 *exeAttrMaskP)
{
    /*
     * Isolate the requested attributes that this ONU does not implement.
     * supportedMask is the set of attributes whose implementation is compiled
     * in; any bit set in attrMask but clear in supportedMask is unsupported.
     */
    UINT16 unsupportMask = attrMask & (~meInfoP->supportedMask);

    if (!unsupportMask)
    {
        /* All requested attributes are supported — nothing more to do. */
        return OMCI_MSG_RESULT_SUCCESS;
    }

    if (optAttrMaskP && exeAttrMaskP)
    {
        /*
         * Classification rule: if every unsupported attribute is optional,
         * all failures are "absent optional" and go into the optional mask.
         * If at least one bit falls outside optionalMask (i.e. a
         * mandatory attribute is missing), the whole unsupportMask is
         * treated as an execution failure.
         */
        if ((unsupportMask & (~meInfoP->optionalMask)) == 0)
        {
            /* All unsupported attributes are optional. */
            *optAttrMaskP = unsupportMask;
            *exeAttrMaskP = 0;
        }
        else
        {
            *optAttrMaskP = 0;
            *exeAttrMaskP = unsupportMask;
        }
    }

    return OMCI_MSG_RESULT_ATTR_FAILED;
}

/*****************************************************************************
*  FUNCTION:  getCmdPreCheck
*  PURPOSE:   Verify OMCI get command with the MIB.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - ME instance.
*      attrMask - attribute mask in the OMCI Get command.
*      optAttrMaskP - returned optional attribute mask.
*      exeAttrMaskP - returned execution attribute mask.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static omciMsgResult getCmdPreCheck(UINT16 meClass, UINT32 meInst,
  UINT16 attrMask, UINT16 *optAttrMaskP, UINT16 *exeAttrMaskP)
{
    omciMeInfo_t *meInfoP = NULL;
    omciMsgResult msgResult = OMCI_MSG_RESULT_SUCCESS;

    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP == NULL)
    {
        return OMCI_MSG_RESULT_UNKNOWN_ME;
    }

    msgResult = mibHelper_checkMeInstExist(meClass, meInst);
    if (msgResult != OMCI_MSG_RESULT_SUCCESS)
    {
        omciLog_error("OMCI object (meClass=%d, meInst=%d) not found, ret=%d",
          meClass, meInst, msgResult);
        return OMCI_MSG_RESULT_UNKNOWN_ME_INST;
    }

    /* Check supported attribute mask. */
    if (!getOmcidPromiscMode())
    {
        msgResult = checkUnsupportedAttrMask(meInfoP, attrMask,
          optAttrMaskP, exeAttrMaskP);
        if (msgResult != OMCI_MSG_RESULT_SUCCESS)
        {
            omciLog_error("Get ME failed (attr failed or unknown): "
              "meClass=%d attrMask=0x%04X supportMask=0x%04X "
              "optionMask=0x%04X unsupportMask=0x%04X",
              meClass, attrMask, meInfoP->supportedMask,
              meInfoP->optionalMask,
              (UINT16)(attrMask & ~meInfoP->supportedMask));
        }
    }

    return msgResult;
}

/*****************************************************************************
*  FUNCTION:  setCmdPreCheck
*  PURPOSE:   Verify OMCI set/set-table command with the MIB.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - ME instance.
*      attrMask - attribute mask in the OMCI Set command.
*      isSetTableCmd - whether the command is set or set-table.
*      optAttrMaskP - returned optional attribute mask.
*      exeAttrMaskP - returned execution attribute mask.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static omciMsgResult setCmdPreCheck(UINT16 meClass, UINT32 meInst,
  UINT16 attrMask, UBOOL8 isSetTableCmd, UINT16 *optAttrMaskP,
  UINT16 *exeAttrMaskP)
{
    omciMeInfo_t *meInfoP = NULL;
    omciMsgResult msgResult = OMCI_MSG_RESULT_SUCCESS;

    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP == NULL)
    {
        return OMCI_MSG_RESULT_UNKNOWN_ME;
    }

    msgResult = mibHelper_checkMeInstExist(meClass, meInst);
    if (msgResult != OMCI_MSG_RESULT_SUCCESS)
    {
        omciLog_error("OMCI object (meClass=%d, meInst=%d) not found, ret=%d",
          meClass, meInst, msgResult);
        return OMCI_MSG_RESULT_UNKNOWN_ME_INST;
    }

    if (attrMask & meInfoP->roAttrMask)
    {
        omciLog_error("Set operation on RO attribute, ME class %d, inst %d, "
          "attrMask=0x%04X",
          meClass, meInst, attrMask);
        return OMCI_MSG_RESULT_PARM_ERROR;
    }

    /* The following check is applicable to the set-table command. */
    if ((isSetTableCmd == TRUE) &&
      (((attrMask & meInfoP->tableAttrMask) != attrMask) ||
      (IS_ONE_BIT_SET(attrMask) != TRUE)))
    {
        omciLog_error("Set table only applies to one table attribute, "
          "ME:'%s', set mask 0x%08x, table mask 0x%08x", meInfoP->name,
          attrMask, meInfoP->tableAttrMask);
        return OMCI_MSG_RESULT_PROC_ERROR;
    }

    /* Check supported attribute mask. */
    if (!getOmcidPromiscMode())
    {
        msgResult = checkUnsupportedAttrMask(meInfoP, attrMask,
          optAttrMaskP, exeAttrMaskP);
        if (msgResult != OMCI_MSG_RESULT_SUCCESS)
        {
            omciLog_error("Set ME failed (attr failed or unknown): "
              "meClass=%d attrMask=0x%04X supportMask=0x%04X "
              "optionMask=0x%04X unsupportMask=0x%04X",
              meClass, attrMask, meInfoP->supportedMask,
              meInfoP->optionalMask,
              (UINT16)(attrMask & ~meInfoP->supportedMask));
        }
    }

    return msgResult;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_InvalidCmd
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_InvalidCmd(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    omciMsgResult msgResult = OMCI_MSG_RESULT_NOT_SUPPORTED;

    omciLog_notice("Invalid Message Type: %d", OMCI_PACKET_MT(pPacket));

    OMCI_PACKET_MSG(pPacket)[0] = msgResult;
    omci_msg_padding(pPacket, 1);

    /* Send response message. */
    omci_msg_send_response(pPacket);

    return msgResult;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_NotSupported
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_NotSupported(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    omciMsgResult msgResult = OMCI_MSG_RESULT_NOT_SUPPORTED;

    omciLog_notice("Message Type '%s' is not supported",
      omciUtl_getOmciMsgName(OMCI_PACKET_MT(pPacket)));

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCI_PACKET_MSG(pPacket)[0] = msgResult;

    omci_msg_padding(pPacket, 1);

    /* Send response message. */
    omci_msg_send_response(pPacket);

    return msgResult;
}

/*****************************************************************************
*  FUNCTION:  isDataPathlAttrUpdatedBySet
*  PURPOSE:   Check whether the OMCI Set command updates the MEs in the
*             forwarding data model.
*  PARAMETERS:
*      meClass - ME class.
*      attrMask - attribute mask.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      This function is used by the Set and SetTable handlers to avoid
*      triggering data path reconfiguration (via omcid_scheduleHandleModelPath)
*      for OMCI Set commands that do not affect the data path.
*      The incMibDataSync flag in the handler table is not sufficient for
*      this purpose, because it applies to all successful Set commands
*      regardless of whether the modified attribute is data-path-relevant.
*      Without this filter, every successful Set would trigger the
*      time-consuming data path reconfiguration unnecessarily.
*****************************************************************************/
static UBOOL8 isDataPathlAttrUpdatedBySet(UINT16 meClass,
  UINT16 attrMask __attribute__((unused)))
{
    omciMeInfo_t *meInfoP = NULL;
    UBOOL8 updated = FALSE;
    UINT32 oid;

    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP == NULL)
    {
        omciLog_error("omciUtl_getOmciMeInfo() failed, meClass=%d", meClass);
        return FALSE;
    }

    oid = meInfoP->mdmOid;

    if ((oid == MDMOID_MAPPER_SERVICE_PROFILE) ||
      (oid == MDMOID_VLAN_TAGGING_FILTER_DATA) ||
      (oid == MDMOID_EXTENDED_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA) ||
      (oid == MDMOID_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA) ||
      (oid == MDMOID_MAC_BRIDGE_SERVICE_PROFILE) ||
      (oid == MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA) ||
      (oid == MDMOID_T_CONT) ||
      (oid == MDMOID_GEM_PORT_NETWORK_CTP) ||
      (oid == MDMOID_MULTICAST_GEM_INTERWORKING_TP) ||
      (oid == MDMOID_GEM_INTERWORKING_TP) ||
      (oid == MDMOID_MULTICAST_SUBSCRIBER_CONFIG_INFO) ||
      (oid == MDMOID_MULTICAST_OPERATIONS_PROFILE) ||
      (oid == MDMOID_PRIORITY_QUEUE) ||
      (oid == MDMOID_TRAFFIC_SCHEDULER) ||
      (oid == MDMOID_TRAFFIC_DESCRIPTOR) ||
      (oid == MDMOID_PPTP_ETHERNET_UNI) ||
      (oid == MDMOID_IP_HOST_CONFIG_DATA) ||
      (oid == MDMOID_PPTP_MOCA_UNI) ||
      (oid == MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT) ||
      (oid == MDMOID_IPV6_HOST_CONFIG_DATA))
    {
        updated = TRUE;
    }

    return updated;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_Create
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_Create(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    UINT16 meClass = OMCI_PACKET_ME_CLASS(pPacket);
    UINT16 meInst = OMCI_PACKET_ME_INST(pPacket);
    omciMsgResult msgResult = OMCI_MSG_RESULT_SUCCESS;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR(pPacket);

    msgResult = mibHelper_createOmciObj(meClass, meInst, pPacket);
    if (msgResult == OMCI_MSG_RESULT_SUCCESS)
    {
        pendingModelPathSchedule = TRUE;
    }
    else
    {
        if (getOmcidPromiscMode())
        {
            omciLog_notice("Promisc mode on: meClass=%d, meInst=%d",
              meClass, meInst);
            msgResult = OMCI_MSG_RESULT_SUCCESS;
        }
    }

    OMCID_DUMP_OMCICMD_FLUSH();

    /* Set execution attribute mask to 0. */
    OMCI_MSG_SET_ATTR_MASK(pPacket, 1, 0x0);

    /* Send response message. */
    omciSendErrRspRet(pPacket, msgResult, 3);
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_Delete
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_Delete(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    UINT16 meClass = OMCI_PACKET_ME_CLASS(pPacket);
    UINT16 meInst = OMCI_PACKET_ME_INST(pPacket);
    omciMsgResult msgResult = OMCI_MSG_RESULT_SUCCESS;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR_FLUSH(pPacket);

    msgResult = mibHelper_deleteOmciObj(meClass, meInst);
    if (msgResult == OMCI_MSG_RESULT_SUCCESS)
    {
        pendingModelPathSchedule = TRUE;
    }
    else
    {
        if (getOmcidPromiscMode())
        {
            omciLog_notice("Promisc mode on: meClass=%d, meInst=%d",
              meClass, meInst);
            msgResult = OMCI_MSG_RESULT_SUCCESS;
        }
    }

    /* Send response message. */
    omciSendErrRspRet(pPacket, msgResult, 1);
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_Set
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_Set(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    UINT16 meClass = OMCI_PACKET_ME_CLASS(pPacket);
    UINT16 meInst = OMCI_PACKET_ME_INST(pPacket);
    UINT16 attrMask = OMCI_MSG_GET_ATTR_MASK(pPacket);
    UINT16 optAttrMask = 0;
    UINT16 exeAttrMask = 0;
    omciMsgResult msgResult = OMCI_MSG_RESULT_SUCCESS;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR(pPacket);

    msgResult = setCmdPreCheck(meClass, meInst, attrMask, FALSE,
      &optAttrMask, &exeAttrMask);
    msgResult = (msgResult != OMCI_MSG_RESULT_SUCCESS) ? msgResult :
      mibHelper_setOmciObj(meClass, meInst, attrMask, pPacket, 0);

    OMCID_DUMP_OMCICMD_FLUSH();

    if (msgResult == OMCI_MSG_RESULT_SUCCESS)
    {
        if (isDataPathlAttrUpdatedBySet(meClass, attrMask) == TRUE)
        {
            pendingModelPathSchedule = TRUE;
        }
    }
    else
    {
        if (getOmcidPromiscMode())
        {
            omciLog_notice("Promisc mode on: meClass=%d, meInst=%d",
              meClass, meInst);
            msgResult = OMCI_MSG_RESULT_SUCCESS;
        }
    }

    /* Prepare and send response. */
    if (msgResult == OMCI_MSG_RESULT_ATTR_FAILED)
    {
        OMCI_PACKET_MSG(pPacket)[0] = msgResult;

        if (optAttrMask != 0)
        {
            /* Set optional attribute mask. */
            OMCI_MSG_SET_ATTR_MASK(pPacket, 1, optAttrMask);
            omci_msg_padding(pPacket, 3);
        }
        else
        {
            /* Set optional attribute mask to 0. */
            OMCI_PACKET_MSG(pPacket)[1] = 0;
            OMCI_PACKET_MSG(pPacket)[2] = 0;
            /* Set execution attribute mask. */
            OMCI_MSG_SET_ATTR_MASK(pPacket, 3, exeAttrMask);
            omci_msg_padding(pPacket, 5);
        }
    }
    else
    {
        OMCI_PACKET_MSG(pPacket)[0] = msgResult;
        omci_msg_padding(pPacket, 1);
    }

    /* Send response message. */
    omci_msg_send_response(pPacket);

    return OMCI_PACKET_MSG(pPacket)[0];
}

/*****************************************************************************
*  FUNCTION:  commonGetHandler
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*      isGetCurrent - TRUE: get current, FALSE: get.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int commonGetHandler(omciPacket *pPacket,
  int len __attribute__((unused)), UBOOL8 isGetCurrent)
{
    UINT16 meClass = OMCI_PACKET_ME_CLASS(pPacket);
    UINT16 meInst = OMCI_PACKET_ME_INST(pPacket);
    UINT16 attrMask = OMCI_MSG_GET_ATTR_MASK(pPacket);
    UINT16 optAttrMask = 0;
    UINT16 exeAttrMask = 0;
    UINT16 copyLen = 0;
    UINT8 offset = 0;
    omciMsgResult msgResult = OMCI_MSG_RESULT_SUCCESS;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR(pPacket);

    /* Copy attribute mask to the response packet. */
    OMCI_PACKET_MSG(pPacket)[2] = OMCI_PACKET_MSG(pPacket)[1];
    OMCI_PACKET_MSG(pPacket)[1] = OMCI_PACKET_MSG(pPacket)[0];

    /* Clear optional attribute mask. */
    offset = GETRSP_OPTATTRMASK_OFFSET(pPacket);
    OMCI_MSG_SET_ATTR_MASK(pPacket, offset, 0);
    /* Clear execution attribute mask. */
    offset = GETRSP_EXEATTRMASK_OFFSET(pPacket);
    OMCI_MSG_SET_ATTR_MASK(pPacket, offset, 0);

    /* Get the object and copy the content to OMCI packet. */
    offset = GETRSP_ATTRVAL_OVERHEAD(pPacket);
    msgResult = getCmdPreCheck(meClass, meInst, attrMask,
      &optAttrMask, &exeAttrMask);
    if (msgResult == OMCI_MSG_RESULT_SUCCESS)
    {
        msgResult = isGetCurrent ?
          mibHelper_getCurrentOmciObj(meClass, meInst, attrMask,
          pPacket, offset, &copyLen) :
          mibHelper_getOmciObj(meClass, meInst, attrMask,
          pPacket, offset, &copyLen);
    }

    OMCID_DUMP_OMCICMD_FLUSH();

    if (msgResult != OMCI_MSG_RESULT_SUCCESS)
    {
        if (getOmcidPromiscMode())
        {
            omciLog_notice("Promisc mode on: meClass=%d, meInst=%d",
              meClass, meInst);
            msgResult = OMCI_MSG_RESULT_SUCCESS;
        }
    }

    /* Prepare and send response. */
    if (msgResult == OMCI_MSG_RESULT_ATTR_FAILED)
    {
        OMCI_PACKET_MSG(pPacket)[0] = msgResult;

        offset = GETRSP_ATTRVAL_OVERHEAD(pPacket);
        omci_msg_padding(pPacket, offset);

        if (optAttrMask != 0)
        {
            /* Set optional attribute mask. */
            offset = GETRSP_OPTATTRMASK_OFFSET(pPacket);
            OMCI_MSG_SET_ATTR_MASK(pPacket, offset, optAttrMask);
        }
        else
        {
            /* Set execution attribute mask. */
            offset = GETRSP_EXEATTRMASK_OFFSET(pPacket);
            OMCI_MSG_SET_ATTR_MASK(pPacket, offset, exeAttrMask);
        }
    }
    else if (msgResult == OMCI_MSG_RESULT_SUCCESS)
    {
        OMCI_PACKET_MSG(pPacket)[0] = msgResult;
        offset = GETRSP_ATTRVAL_OVERHEAD(pPacket);
        omci_msg_padding(pPacket, offset + copyLen);
    }
    else
    {
        OMCI_PACKET_MSG(pPacket)[0] = msgResult;
        offset = GETRSP_ATTRVAL_OVERHEAD(pPacket);
        omci_msg_padding(pPacket, offset);
    }

    /* Send response message. */
    omci_msg_send_response(pPacket);

    return OMCI_PACKET_MSG(pPacket)[0];
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_Get
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_Get(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    return commonGetHandler(pPacket, len, FALSE);
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_GetCurrent
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_GetCurrent(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    return commonGetHandler(pPacket, len, TRUE);
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_GetAllAlarms
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      GetAllAlarms response message does not have the result code field.
*****************************************************************************/
static int omci_msg_handler_GetAllAlarms(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    UINT16 meClass = OMCI_PACKET_ME_CLASS(pPacket);
    UINT16 meInst = OMCI_PACKET_ME_INST(pPacket);
    UINT16 alarmCount = 0;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR_FLUSH(pPacket);

    /* Action applies to ONU-data ME only. */
    if (isOnuDataMeInst(meClass, meInst) != TRUE)
    {
        omciLog_error("Invalid GetAllAlarms action on meClass=%d, meInst=%d",
          OMCI_PACKET_ME_CLASS(pPacket), OMCI_PACKET_ME_INST(pPacket));
        omciSendEmptyContentRsp(pPacket);
        return OMCI_MSG_RESULT_PROC_ERROR;
    }

    setOmcidAlarmSeqNum(INIT_ALARM_SEQ_VALUE);

    alarmCount = pmapi_alarm_getFrozenAll(OMCI_PACKET_MSG(pPacket)[0] & 0x01);

    omciLog_notice("GetAllAlarms: number of alarms %d, arcFlag %d",
      alarmCount, OMCI_PACKET_MSG(pPacket)[0]);

    OMCI_PACKET_MSG(pPacket)[0] = (UINT8)((alarmCount >> 8) & 0xff);
    OMCI_PACKET_MSG(pPacket)[1] = (UINT8)(alarmCount & 0xff);

    omci_msg_padding(pPacket, 2);

    /* Send response message. */
    omci_msg_send_response(pPacket);

    return OMCI_MSG_RESULT_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_GetAllAlarmsNext
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      GetAllAlarmsNext response message does not have the result code field.
*****************************************************************************/
static int omci_msg_handler_GetAllAlarmsNext(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    UINT16 meClass = OMCI_PACKET_ME_CLASS(pPacket);
    UINT16 meInst = OMCI_PACKET_ME_INST(pPacket);
    UINT16 seqNumber = 0;
    BCM_OMCIPM_ALARM_ENTRY *pAlarm = NULL;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR_FLUSH(pPacket);

    /* Action applies to ONU-data ME only. */
    if (isOnuDataMeInst(meClass, meInst) != TRUE)
    {
        omciLog_error("Invalid GetAllAlarmsNext action on meClass=%d, meInst=%d",
          OMCI_PACKET_ME_CLASS(pPacket), OMCI_PACKET_ME_INST(pPacket));
        omciSendEmptyContentRsp(pPacket);
        return OMCI_MSG_RESULT_PROC_ERROR;
    }

    seqNumber = (OMCI_PACKET_MSG(pPacket)[0] << 8) |
      OMCI_PACKET_MSG(pPacket)[1];

    pAlarm = pmapi_alarm_getFrozen(seqNumber);

    if (pAlarm != NULL)
    {
        OmciMdmOidClassId_t info = {0};

        info.mdmOid = pAlarm->objectType;
        omciUtl_oidToClassId(&info);

        omciLog_notice("GetAllAlarmsNext: seqNumber %d, meClass %d, "
          "meInst %d, bitmap %p",
          seqNumber, info.classId, pAlarm->objectID, pAlarm->alarmBitmap);

        /* Setup response data. */
        OMCI_PACKET_MSG(pPacket)[0] = (UINT8)((info.classId >> 8) & 0xff);
        OMCI_PACKET_MSG(pPacket)[1] = (UINT8)(info.classId & 0xff);
        OMCI_PACKET_MSG(pPacket)[2] = (UINT8)((pAlarm->objectID >> 8) & 0xff);
        OMCI_PACKET_MSG(pPacket)[3] = (UINT8)(pAlarm->objectID & 0xff);

        initAlarmBits(&OMCI_PACKET_MSG(pPacket)[4]);
        copyAlarmBits(&OMCI_PACKET_MSG(pPacket)[4], pAlarm->alarmBitmap);

        /* Pad the remaining OMCI message with 0. */
        omci_msg_padding(pPacket, GET_ALL_ALARMS_NEXT_RSP_B_CONTENT_OFFSET(1));

        pmapi_freePmData(pAlarm);
    }
    else
    {
        omciLog_notice("GetAllAlarmsNext: Cannot find alarm with "
          "sequence number %d", seqNumber);

        /* Padding with all 0 in message. */
        omci_msg_padding(pPacket, 0);
    }

    /* Send response message. */
    omci_msg_send_response(pPacket);

    return OMCI_MSG_RESULT_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_SetTable
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_SetTable(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    UINT16 meClass = OMCI_PACKET_ME_CLASS(pPacket);
    UINT16 meInst = OMCI_PACKET_ME_INST(pPacket);
    UINT16 attrMask = OMCI_MSG_GET_ATTR_MASK(pPacket);
    omciMsgResult msgResult = OMCI_MSG_RESULT_SUCCESS;
    UINT16 setTableBufSize = 0;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR(pPacket);

    if (!OMCI_CHECK_DEV_ID_B(pPacket) ||
      OMCI_NTOHS(&pPacket->B.msgLen) <= OMCI_SET_OVERHEAD)
    {
        omciLog_error("SetTable: invalid format or msgLen, meClass=%d, "
          "meInst=%d", meClass, meInst);
        OMCID_DUMP_OMCICMD_FLUSH();
        omciSendErrRspRet(pPacket, OMCI_MSG_RESULT_PROC_ERROR, 1);
    }

    setTableBufSize = OMCI_NTOHS(&pPacket->B.msgLen) - OMCI_SET_OVERHEAD;

    msgResult = setCmdPreCheck(meClass, meInst, attrMask, TRUE,
      NULL, NULL);
    msgResult = (msgResult != OMCI_MSG_RESULT_SUCCESS) ? msgResult :
      mibHelper_setOmciObj(meClass, meInst, attrMask, pPacket,
      setTableBufSize);
    if (msgResult == OMCI_MSG_RESULT_SUCCESS)
    {
        if (isDataPathlAttrUpdatedBySet(meClass, attrMask) == TRUE)
        {
            pendingModelPathSchedule = TRUE;
        }
    }
    else
    {
        if (getOmcidPromiscMode())
        {
            omciLog_notice("Promisc mode on: meClass=%d, meInst=%d",
              meClass, meInst);
            msgResult = OMCI_MSG_RESULT_SUCCESS;
        }
    }

    OMCID_DUMP_OMCICMD_FLUSH();

    omciSendErrRspRet(pPacket, msgResult, 1);
}

/*****************************************************************************
*  FUNCTION:  mibUploadError
*  PURPOSE:   MIB upload error handling.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      MIBUpload response message does not have the result code field.
*****************************************************************************/
static int mibUploadError(omciPacket *pPacket)
{
    /* Cleanup MIB upload allocations. */
    msgHelper_clearUploadData();

    /*
     * Padding with all 0 in message, consequently, the "Number of subsequent
     * MIB upload next commands" in the response message is set to zero.
     */
    omci_msg_padding(pPacket, 0);

    /* Send response message. */
    omci_msg_send_response(pPacket);

    return OMCI_MSG_RESULT_PROC_ERROR;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_MIBUpload
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      The purpose of this routine is to process the OMCI MibUpload
*      msg from the OLT. This routine does so by compiling a list
*      of Managed Entities to include in the upload, and a count of
*      the number of fragments that must be sent to complete the
*      MibUpload operation. The OLT will receive this data as the
*      number of MibUploadNext msgs it must send to complete the
*      full MIB audit.
*
*      MIBUpload response message does not have the result code field.
*****************************************************************************/
static int omci_msg_handler_MIBUpload(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    UINT16 meClassPkt;
    UINT16 meInstPkt;
    uploadData_t uploadData = {0};
    UINT16 msgCount;
    CmsRet ret = CMSRET_SUCCESS;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR_FLUSH(pPacket);

    meClassPkt = OMCI_PACKET_ME_CLASS(pPacket);
    meInstPkt = OMCI_PACKET_ME_INST(pPacket);

    /* Action applies to ONU-data ME only. */
    if (isOnuDataMeInst(meClassPkt, meInstPkt) != TRUE)
    {
        /* Send response and return. */
        omciLog_error("Invalid MIBUpload action on meClass=%d, meInst=%d",
          OMCI_PACKET_ME_CLASS(pPacket), OMCI_PACKET_ME_INST(pPacket));
        omciSendEmptyContentRsp(pPacket);
        return OMCI_MSG_RESULT_PROC_ERROR;
    }

    msgHelper_getUploadData(&uploadData);

    if (uploadData.fragsRemain)
    {   /* Last MIB Upload is still in progress. */

        /* Get current timestamp. */
        cmsTms_get(&MibUploadTime.current);

        /* Get Delta time. */
        cmsTms_delta(&MibUploadTime.current, &MibUploadTime.start,
          &MibUploadTime.delta);

        /* Compare to start of MIB upload to check for timeout. */
        if (MibUploadTime.delta.sec >= 60)
        {
            /*
             * The previous mib upload has timed out so cleanup and
             * allow a new one to start.
             */
            omciLog_error("MIB Upload time out detected while "
              "starting new MIB Upload");
            msgHelper_clearUploadData();
        }
        else
        {
            omciLog_error("Attempt to start MIB Upload while "
              "previous MIB Upload is still in progress");
            omciSendEmptyContentRsp(pPacket);
            return OMCI_MSG_RESULT_PROC_ERROR;
        }
    }

    ret = mibHelper_createUploadData(pPacket->devId, getOmccBackwardMode(),
      &msgCount);
    if (ret != CMSRET_SUCCESS)
    {
        return mibUploadError(pPacket);
    }

    /* Send MIB Upload response. */
    OMCI_PACKET_MSG(pPacket)[0] = msgCount >> 8;
    OMCI_PACKET_MSG(pPacket)[1] = msgCount & 0xFF;
    omci_msg_padding(pPacket, 2);

    /* Get timestamp of start of MIB upload. */
    cmsTms_get(&MibUploadTime.start);

    omci_msg_send_response(pPacket);

    return OMCI_MSG_RESULT_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_MIBUploadNext
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      MIBUploadNext response message does not have the result code field.
*****************************************************************************/
static int omci_msg_handler_MIBUploadNext(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    UINT16 meClass;
    UINT16 meInst;
    UINT16 packetSeqNbr;
    uploadData_t uploadData = {0};

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR_FLUSH(pPacket);

    meClass = OMCI_PACKET_ME_CLASS(pPacket);
    meInst = OMCI_PACKET_ME_INST(pPacket);

    /* Action applies to ONU-data ME only. */
    if (isOnuDataMeInst(meClass, meInst) != TRUE)
    {
        omciLog_error("Invalid MIBUploadNext action on meClass=%d, meInst=%d",
          OMCI_PACKET_ME_CLASS(pPacket), OMCI_PACKET_ME_INST(pPacket));
        omciSendEmptyContentRsp(pPacket);
        return OMCI_MSG_RESULT_PROC_ERROR;
    }

    /* Check sequence number. */
    packetSeqNbr = (OMCI_PACKET_MSG(pPacket)[0] << 8) |
      OMCI_PACKET_MSG(pPacket)[1];

    msgHelper_getUploadNextData(packetSeqNbr, &uploadData);
    if ((!uploadData.fragsCount) || (uploadData.copyLen == 0) ||
      (uploadData.expectedSeqNum != packetSeqNbr))
    {
        return mibUploadError(pPacket);
    }

    /* MIB Upload is in progress so check for timeout. */

    /* Get current timestamp. */
    cmsTms_get(&MibUploadTime.current);

    /* Get Delta time. */
    cmsTms_delta(&MibUploadTime.current, &MibUploadTime.start,
      &MibUploadTime.delta);

    /* Compare to start of mibupload to check for timeout. */
    if (MibUploadTime.delta.sec >= 60)
    {
        /*
         * The previous mib upload has timed out so cleanup and
         * allow a new one to start.
         */
        omciLog_error("MIB Upload time out has occurred");
        return mibUploadError(pPacket);
    }

    (void)memcpy_s(&OMCI_PACKET_MSG(pPacket)[0], uploadData.copyLen,
      uploadData.copyP, uploadData.copyLen);

    omci_msg_padding(pPacket, uploadData.copyLen);

    /* Send MIB Upload Next response. */
    omci_msg_send_response(pPacket);

    /* Reset timestamp of start of 60 second msg to msg timeout period. */
    cmsTms_get(&MibUploadTime.start);

    msgHelper_updateUploadData();

    return OMCI_MSG_RESULT_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_MIBReset
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      This handler calls omcidHelper_mibResetExt(), which performs
*      the complete MIB reset sequence.
*****************************************************************************/
static int omci_msg_handler_MIBReset(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    UINT16 meClass = OMCI_PACKET_ME_CLASS(pPacket);
    UINT16 meInst = OMCI_PACKET_ME_INST(pPacket);
    CmsRet ret = CMSRET_SUCCESS;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR_FLUSH(pPacket);

    /* Action applies to ONU-data ME only. */
    if (isOnuDataMeInst(meClass, meInst) != TRUE)
    {
        omciLog_error("Invalid MIBReset action on meClass=%d, meInst=%d",
          OMCI_PACKET_ME_CLASS(pPacket), OMCI_PACKET_ME_INST(pPacket));
        omciSendErrRspRet(pPacket, OMCI_MSG_RESULT_PROC_ERROR, 1);
    }

    /* Perform complete MIB reset sequence. */
    ret = omcidHelper_mibResetExt();
    if (ret != CMSRET_SUCCESS)
    {
        /* Send response, indicating the cause of the error. */
        omciSendErrRspRet(pPacket, OMCI_MSG_RESULT_PROC_ERROR, 1);
    }

    OMCI_PACKET_MSG(pPacket)[0] = OMCI_MSG_RESULT_SUCCESS;
    omci_msg_padding(pPacket, 1);
    omci_msg_send_response(pPacket);

    return OMCI_PACKET_MSG(pPacket)[0];
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_Test
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_Test(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    UINT16 meClass = OMCI_PACKET_ME_CLASS(pPacket);
    UINT16 meInst = OMCI_PACKET_ME_INST(pPacket);
    UINT16 tcIdPrio = OMCI_PACKET_TC_ID_PRIO(pPacket);
    omciMsgResult msgResult = OMCI_MSG_RESULT_SUCCESS;
    omciMeInfo_t *meInfoP = NULL;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR(pPacket);

    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP == NULL)
    {
        OMCI_PACKET_MSG(pPacket)[0] = OMCI_MSG_RESULT_UNKNOWN_ME;
        goto out;
    }

    if (isTestCmdSupported(meClass) != TRUE)
    {
        omciLog_error("Unsupported ME class %d", meClass);
        /* Send response, indicating the cause of the error. */
        OMCI_PACKET_MSG(pPacket)[0] = OMCI_MSG_RESULT_UNKNOWN_ME;
        goto out;
    }

    msgResult = mibHelper_checkMeInstExist(meClass, meInst);
    if (msgResult != OMCI_MSG_RESULT_SUCCESS)
    {
        omciLog_error("OMCI object (meClass=%d, meInst=%d) not found, ret=%d",
          meClass, meInst, msgResult);
        OMCI_PACKET_MSG(pPacket)[0] = msgResult;
        goto out;
    }

    switch (meInfoP->mdmOid)
    {
        case MDMOID_IP_HOST_CONFIG_DATA:
            testIpHostConfig(tcIdPrio, meInfoP->mdmOid, meInst, pPacket);
            break;
        case MDMOID_ANI_G:
            /*
             * Send AniG Test Response and then Test Result immediately,
             * refer to omci_test_aniG() for the reason.
             */
            OMCI_PACKET_MSG(pPacket)[0] = OMCI_MSG_RESULT_SUCCESS;
            break;
        case MDMOID_CIRCUIT_PACK:
        case MDMOID_PPTP_POTS_UNI:
        case MDMOID_ONU_G:
        default:
            /* Not supported. */
            OMCI_PACKET_MSG(pPacket)[0] = OMCI_MSG_RESULT_NOT_SUPPORTED;
            break;
    }

out:

    OMCID_DUMP_OMCICMD_FLUSH();

    /* Send response with result. */
    omci_msg_padding(pPacket, 1);
    omci_msg_send_response(pPacket);

    if ((meInfoP != NULL) && (meInfoP->mdmOid == MDMOID_ANI_G) &&
      (OMCI_PACKET_MSG(pPacket)[0] == OMCI_MSG_RESULT_SUCCESS))
    {
        /* Send Test Result. */
        (void)pmapi_test_aniG(tcIdPrio, meInfoP->mdmOid, meInst);
    }

    return OMCI_PACKET_MSG(pPacket)[0];
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_StartSoftwareDownload
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_StartSoftwareDownload(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    return omciswdl_StartSoftwareDownload(pPacket, len);
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_DownloadSection
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_DownloadSection(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    return omciswdl_DownloadSection(pPacket, len);
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_EndSoftwareDownload
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_EndSoftwareDownload(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    return omciswdl_EndSoftwareDownload(pPacket, len);
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_ActivateImage
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_ActivateImage(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    return omciswdl_ActivateImage(pPacket, len);
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_CommitImage
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_CommitImage(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    return omciswdl_CommitImage(pPacket, len);
}

/*****************************************************************************
*  FUNCTION:  omci_synctime_parse_datetime
*  PURPOSE:   Parse date/time fields from a baseline (A.3.33) or extended
*             (A.2.33) SynchronizeTime packet into OmciSyncTimeInfo_t.
*  PARAMETERS:
*      pPacket - pointer to received OMCI packet.
*      infoP - output structure; zeroed on entry.
*  RETURNS:
*      TRUE - parsed successfully (or time absent - check infoP->timePresent).
*      FALSE - malformed extended packet (0 < msgLen < 7).
*  NOTES:
*      OMCI_PACKET_MSG() offsets [0]-[6] are identical for both device IDs.
*****************************************************************************/
static UBOOL8 omci_synctime_parse_datetime(const omciPacket *pPacket,
  OmciSyncTimeInfo_t *infoP)
{
    const UINT8 *msgP = OMCI_PACKET_MSG(pPacket);

    memset(infoP, 0, sizeof(*infoP));

    if (OMCI_CHECK_DEV_ID_B(pPacket))
    {
        UINT16 msgLen = OMCI_NTOHS(&pPacket->B.msgLen);

        if (msgLen == 0)
        {
            return TRUE;   /* Time absent - all fields stay zero. */
        }

        if (msgLen < 7)
        {
            omciLog_error("Malformed extended SynchronizeTime: "
              "msgLen=%u (expected 0 or >=7)", msgLen);
            return FALSE;
        }

        /* msgLen >= 7 - fall through to field extraction. */
    }

    infoP->year = ((UINT16)msgP[0] << 8) | msgP[1];
    infoP->month = msgP[2];
    infoP->day = msgP[3];
    infoP->hour = msgP[4];
    infoP->minute = msgP[5];
    infoP->second = msgP[6];

    infoP->timePresent = ((infoP->year != 0) || (infoP->month != 0) ||
      (infoP->day != 0) || (infoP->hour != 0) ||
      (infoP->minute != 0) || (infoP->second != 0));

    infoP->datePresent = ((infoP->year != 0) && (infoP->month != 0) &&
      (infoP->day != 0));

    if (infoP->timePresent)
    {
        if ((infoP->month > 12) || (infoP->day > 31) ||
          (infoP->hour > 23) || (infoP->minute > 59) || (infoP->second > 59))
        {
            omciLog_error("SynchronizeTime: invalid datetime field(s): "
              "%04u-%02u-%02u %02u:%02u:%02u",
              infoP->year, infoP->month, infoP->day,
              infoP->hour, infoP->minute, infoP->second);
            return FALSE;
        }

        if (infoP->datePresent &&
          ((infoP->year < 1900) || (infoP->month < 1) || (infoP->day < 1)))
        {
            omciLog_error("SynchronizeTime: invalid date field(s): "
              "%04u-%02u-%02u",
              infoP->year, infoP->month, infoP->day);
            return FALSE;
        }
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  omci_synctime_pm_reset
*  PURPOSE:   Time-absent path: reset the 15-min interval counter, restart the
*             omcid-side timer at a full 900s, and notify omcipm to do a full
*             PM ME data counter reset (legacy G.988 behavior).
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*****************************************************************************/
static void omci_synctime_pm_reset(void)
{
    CmsRet cmsRet = CMSRET_SUCCESS;

    omciLog_notice("OMCID starts to synchronize time (time absent)");

    numberOf15MinInterval = 0;
    cmsTmr_cancel(tmrHandle, synchronizeTime, NULL);
    cmsRet = cmsTmr_set(tmrHandle, synchronizeTime, NULL, OMCI_PM_INTERVAL_MS,
      "omci_synchronizeTime");
    if (cmsRet != CMSRET_SUCCESS)
    {
        omciLog_error("cmsTmr_set(synchronizeTime) failed (%d)", cmsRet);
    }

#ifdef BUILD_BCMIPC
    omcipm_send_sync_time(FALSE, 0);
#endif /* BUILD_BCMIPC */
}

/*****************************************************************************
*  FUNCTION:  omci_synctime_pm_align
*  PURPOSE:   Time-present path: reset the 15-min interval counter, restart
*             the omcid-side timer to fire at the next 15-min wall-clock
*             boundary, and notify omcipm to align its timers without resetting
*             PM ME data counters.
*  PARAMETERS:
*      offsetS - seconds elapsed since last 15-min boundary (0-899).
*      firstFireMs - milliseconds until the next 15-min boundary.
*  RETURNS:
*      None.
*****************************************************************************/
static void omci_synctime_pm_align(UINT32 offsetS, UINT32 firstFireMs)
{
    CmsRet cmsRet = CMSRET_SUCCESS;

    numberOf15MinInterval = 0;
    cmsTmr_cancel(tmrHandle, synchronizeTime, NULL);
    cmsRet = cmsTmr_set(tmrHandle, synchronizeTime, NULL, firstFireMs,
      "omci_synchronizeTime");
    if (cmsRet != CMSRET_SUCCESS)
    {
        omciLog_error("cmsTmr_set(synchronizeTime) failed (%d)", cmsRet);
    }

#ifdef BUILD_BCMIPC
    omcipm_send_sync_time(TRUE, (UINT16)offsetS);
#endif /* BUILD_BCMIPC */
}

/*****************************************************************************
*  FUNCTION:  synchronizeTime
*  PURPOSE:   Synchronize timer callback function.
*  PARAMETERS:
*      handle - pointer to callback handler.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void synchronizeTime(void *handle __attribute__((unused)))
{
    numberOf15MinInterval++;
    /* Value of numberOf15MinInterval should not greater than 255. */
    if (numberOf15MinInterval > 255)
    {
        numberOf15MinInterval = 0;
    }
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_SynchronizeTime
*  PURPOSE:   OMCI command handler for Synchronize Time (A.3.33 / A.2.33).
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      Two behavioral modes per G.988:
*        - Time absent  (all bytes zero / extended msgLen==0):
*            PM interval counter reset to 0; PM ME data counters zeroed.
*            successResultInfo = 0x00.
*        - Time present (any byte non-zero / extended msgLen>=7):
*            PM interval counter set to wall-clock offset (0-899 s);
*            PM ME data counters preserved.
*            If date fields also present, CLOCK_REALTIME set via UTC conversion
*            using the Time qualification block from ME 457.
*            successResultInfo = 0x01 on clock-set success, else 0x00.
*****************************************************************************/
static int omci_msg_handler_SynchronizeTime(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    OmciSyncTimeInfo_t info = {0};
    OmciTimeQualBlock_t qual = {0};
    UINT8 successResultInfo = 0x00;
    UINT32 offsetS, firstFireMs;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);
    OMCID_DUMP_OMCICMD_HDR_FLUSH(pPacket);

    /* Parse date/time fields; reject malformed extended messages. */
    if (!omci_synctime_parse_datetime(pPacket, &info))
    {
        OMCI_PACKET_MSG(pPacket)[0] = OMCI_MSG_RESULT_PARM_ERROR;
        omci_msg_padding(pPacket, 1);
        omci_msg_send_response(pPacket);
        return OMCI_MSG_RESULT_PARM_ERROR;
    }

    if (!info.timePresent)
    {
        /* Time absent - full PM reset (legacy G.988 behavior). */
        omci_synctime_pm_reset();
    }
    else
    {
        /* Time present - align PM boundary without resetting PM data. */
        offsetS = ((UINT32)info.hour * 3600 +
          (UINT32)info.minute * 60 +
          (UINT32)info.second) % OMCI_PM_INTERVAL_SEC;
        firstFireMs = omcipm_firstFireMs((UINT16)offsetS);

        omciLog_notice("SynchronizeTime: %04u-%02u-%02u %02u:%02u:%02u "
          "offsetS=%u firstFireMs=%u",
          info.year, info.month, info.day,
          info.hour, info.minute, info.second,
          offsetS, firstFireMs);

        omci_synctime_pm_align(offsetS, firstFireMs);

        /* Set system clock when a full date is present. */
        if (info.datePresent)
        {
            /* Read ME 457 Time qualification block (UTC assumption on failure). */
            mibHelper_readSyncTimeQualBlock(&qual);
            successResultInfo = mibHelper_syncTimeSetClock(
              info.year, info.month, info.day, info.hour,
              info.minute, info.second, &qual);
        }
    }

    /* Build and send response (successResultInfo is now known). */
    OMCI_PACKET_MSG(pPacket)[0] = OMCI_MSG_RESULT_SUCCESS;
    OMCI_PACKET_MSG(pPacket)[1] = successResultInfo;
    omci_msg_padding(pPacket, 2);
    omci_msg_send_response(pPacket);

    return OMCI_MSG_RESULT_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_Reboot
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      None.
*****************************************************************************/
static int omci_msg_handler_Reboot(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    OmciRebootInfo *rebootInfoP = NULL;
    CmsRet cmsRet = CMSRET_SUCCESS;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR_FLUSH(pPacket);

    rebootInfoP = cmsMem_alloc(sizeof(OmciRebootInfo), ALLOC_ZEROIZE);
    if (rebootInfoP == NULL)
    {
        omciLog_error("failed to allocate memory, size %d",
          sizeof(OmciRebootInfo));
        omciSendErrRspRet(pPacket, OMCI_MSG_RESULT_PROC_ERROR, 1);
    }

    rebootInfoP->slotId = (OMCI_PACKET_ME_INST(pPacket) >> 8);
    rebootInfoP->reason = REBOOT_REASON_REBOOT;
    if (OMCI_CHECK_DEV_ID_B(pPacket) &&
      (OMCI_NTOHS(&pPacket->B.msgLen) == 0))
    {
        rebootInfoP->flag = REBOOT_UC;
    }
    else
    {
        rebootInfoP->flag = OMCI_PACKET_MSG(pPacket)[0];
    }

    omciLog_notice("OMCID sleeps 2s before sending Reboot message");
    cmsRet = cmsTmr_set(tmrHandle, omcidHelper_systemReboot,
      rebootInfoP, 2000, "omci_reboot");
    if (cmsRet != CMSRET_SUCCESS)
    {
        omciLog_error("cmsTmr_set() failed (%d); reboot aborted", cmsRet);
        cmsMem_free(rebootInfoP);
        /* omciSendErrRspRet is a macro that sends the response and returns. */
        omciSendErrRspRet(pPacket, OMCI_MSG_RESULT_PROC_ERROR, 1);
    }

    /* Timer armed successfully - send SUCCESS response to the OLT. */
    OMCI_PACKET_MSG(pPacket)[0] = OMCI_MSG_RESULT_SUCCESS;
    omci_msg_padding(pPacket, 1);
    omci_msg_send_response(pPacket);

    return OMCI_MSG_RESULT_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_GetNext
*  PURPOSE:   OMCI command handler.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      omciMsgResult - result code in the OMCI response message.
*  NOTES:
*      As per G.988, there is no structure in the get next response; it
*      simply regards the table as a byte string.
*****************************************************************************/
static int omci_msg_handler_GetNext(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    UINT16 meClass = OMCI_PACKET_ME_CLASS(pPacket);
    UINT16 meInst = OMCI_PACKET_ME_INST(pPacket);
    UINT16 attrMask = OMCI_MSG_GET_ATTR_MASK(pPacket);
    UINT16 sequenceNum = OMCI_MSG_GET_SEQUENCE_NUM(pPacket);
    void *tableP = NULL;
    UINT32 tableSize = 0;
    omciMsgResult msgResult = OMCI_MSG_RESULT_SUCCESS;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR_FLUSH(pPacket);

    /* Copy attribute mask to the response packet. */
    OMCI_PACKET_MSG(pPacket)[2] = OMCI_PACKET_MSG(pPacket)[1];
    OMCI_PACKET_MSG(pPacket)[1] = OMCI_PACKET_MSG(pPacket)[0];

    msgResult = mibHelper_getOmciObjTable(meClass, meInst, attrMask,
      &tableP, &tableSize);
    if (msgResult != OMCI_MSG_RESULT_SUCCESS)
    {
        /* Send response, indicating the cause of the error. */
        OMCI_PACKET_MSG(pPacket)[0] = msgResult;
        omci_msg_padding(pPacket, OMCI_GETNEXT_OVERHEAD);
    }
    else
    {
        /* A: OMCI_PACKET_A_MSG_SIZE - OMCI_GETNEXT_OVERHEAD (32 - 3) */
        UINT16 respSize = (OMCI_CHECK_DEV_ID_B(pPacket)) ?
          (OMCI_PACKET_B_MSG_SIZE_MAX - OMCI_GETNEXT_OVERHEAD): 29;
        UINT32 offset = (UINT32)sequenceNum * (UINT32)respSize;

        /* Verify buffer validity and that sequence number is within range. */
        if ((tableP != NULL) && (offset < tableSize))
        {
            UINT32 rspLen = tableSize - offset;

            OMCI_PACKET_MSG(pPacket)[0] = OMCI_MSG_RESULT_SUCCESS;
            /* response data >= response size so only return response size */
            if (rspLen >= respSize)
            {
                (void)memcpy_s(&OMCI_PACKET_MSG(pPacket)[OMCI_GETNEXT_OVERHEAD],
                  respSize, &((UINT8 *)tableP)[offset], respSize);
                omci_msg_padding(pPacket, respSize + OMCI_GETNEXT_OVERHEAD);
            }
            /* response data < response size so return data with padding */
            else
            {
                (void)memcpy_s(&OMCI_PACKET_MSG(pPacket)[OMCI_GETNEXT_OVERHEAD],
                  rspLen, &((UINT8 *)tableP)[offset], rspLen);
                omci_msg_padding(pPacket, (UINT16)rspLen + OMCI_GETNEXT_OVERHEAD);
            }
        }
        /* Sequence number is out of range or empty table, send response with error. */
        else
        {
            OMCI_PACKET_MSG(pPacket)[0] = OMCI_MSG_RESULT_PARM_ERROR;
            omci_msg_padding(pPacket, OMCI_GETNEXT_OVERHEAD);
        }

        cmsMem_free(tableP);
    }

    /* Send response message. */
    omci_msg_send_response(pPacket);

    return OMCI_PACKET_MSG(pPacket)[0];
}

/*****************************************************************************
*  FUNCTION:  setMeTypesEntry
*  PURPOSE:   Callback function to set the OMCI ME Type entry.
*  PARAMETERS:
*      meClass - ME class.
*      meInfoP - pointer to ME info.
*      contextP - pointer to callback context.
*  RETURNS:
*      0 - success, < 0 failure.
*  NOTES:
*      None.
*****************************************************************************/
static SINT32 setMeTypesEntry(UINT32 meClass, omciMeInfo_t *meInfoP
  __attribute__((unused)), void *contextP)
{
    UINT8 **meTypesPP = (UINT8**)contextP;

    if (meInfoP->mdmOid != 0)
    {
        OMCI_HTONS(*meTypesPP, meClass);
        (*meTypesPP) += 2;
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_initOmciObject
*  PURPOSE:   Initialize the OMCI ME instance (class 287).
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_msg_initOmciObject(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    SINT32 rc;
    char *meTypesHexString = NULL, *msgTypesHexString = NULL;
    UINT8 meTypes[OMCI_ME_SUPPORTED_MAX * 2] = {0};
    UINT8 msgTypes[OMCI_PACKET_MT_MAX] = {0};
    UINT8 *meTypesP = &meTypes[0];
    UINT16 i = 0, j = 0;

    rc = omciUtl_traverseSupportedMeInfo(setMeTypesEntry, &meTypesP);
    if (rc == 0)
    {
        j = meTypesP - &meTypes[0];
        ret = cmsUtl_binaryBufToHexString(meTypes, j, &meTypesHexString);
    }
    else
    {
        omciLog_error("traverseSupportedMeInfo() failed");
        return;
    }

    for (i = 0, j = 0; i < OMCI_PACKET_MT_MAX; i++)
    {
        if (omciMsgHandler[i].pMsgHandler != omci_msg_handler_InvalidCmd &&
            omciMsgHandler[i].pMsgHandler != omci_msg_handler_NotSupported)
        {
            msgTypes[j++] = i;
        }
    }
    if (j > 0)
    {
        ret = cmsUtl_binaryBufToHexString(msgTypes, j, &msgTypesHexString);
    }

    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("binaryBufToHexString() failed, ret=%d", ret);
        cmsMem_free(meTypesHexString);
        cmsMem_free(msgTypesHexString);
        return;
    }

    if ((ret = mibHelper_setOmciMeObject(meTypesHexString, msgTypesHexString))
      != CMSRET_SUCCESS)
    {
        omciLog_error("setOmciMeObject() failed, ret=%d", ret);
        cmsMem_free(meTypesHexString);
        cmsMem_free(msgTypesHexString);
    }
}

/*****************************************************************************
*  FUNCTION:  validateOmciMsgSize
*  PURPOSE:   Validate OMCI message size for both baseline (0x0A) and
*             extended (0x0B) message formats.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      0 on success, -1 on failure.
*  NOTES:
*      Do not send an OMCI response if rx OMCI message length is invalid.
*      When OMCIWA_ALLOW_EXT_MSG_PADDING is enabled, extended frames with
*      trailing padding are logged as an error but treated as valid frames.
*****************************************************************************/
static int validateOmciMsgSize(omciPacket *pPacket, int len)
{
    if ((len < (OMCI_PACKET_B_HDR_SIZE + OMCI_PACKET_MIC_SIZE)) ||
      ((OMCI_CHECK_DEV_ID_A(pPacket)) && (len != OMCI_PACKET_A_SIZE)) ||
      ((OMCI_CHECK_DEV_ID_B(pPacket)) &&
      ((len > OMCI_PACKET_B_SIZE_MAX) ||
      (OMCI_NTOHS(&pPacket->B.msgLen) > OMCI_PACKET_B_MSG_SIZE_MAX) ||
      ((int)(OMCI_NTOHS(&pPacket->B.msgLen) + OMCI_PACKET_B_HDR_SIZE +
      OMCI_PACKET_MIC_SIZE) != len))))
    {
        if ((OMCI_CHECK_DEV_ID_B(pPacket)) &&
          (len > (OMCI_PACKET_B_HDR_SIZE + OMCI_PACKET_MIC_SIZE)))
        {
            omciLog_error("Extended message length mismatch: "
              "msgLen=%d (expected total %d), received len=%d",
              OMCI_NTOHS(&pPacket->B.msgLen),
              (int)(OMCI_NTOHS(&pPacket->B.msgLen) + OMCI_PACKET_B_HDR_SIZE +
              OMCI_PACKET_MIC_SIZE), len);

#if defined(OMCIWA_ALLOW_EXT_MSG_PADDING)
            if ((len <= OMCI_PACKET_B_SIZE_MAX) &&
              (OMCI_NTOHS(&pPacket->B.msgLen) <= OMCI_PACKET_B_MSG_SIZE_MAX) &&
              (len > (int)(OMCI_NTOHS(&pPacket->B.msgLen) +
              OMCI_PACKET_B_HDR_SIZE + OMCI_PACKET_MIC_SIZE)))
            {
                return 0;
            }
#endif /* OMCIWA_ALLOW_EXT_MSG_PADDING */
        }
        else
        {
            omciLog_error("Invalid OMCI message length: %d", len);
        }

        OMCID_STATS_INC(rxLengthErrors);
        return -1;
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  validateOmciMsgDevId
*  PURPOSE:   Validate OMCI device ID, must be either baseline (0x0A) or
*             extended (0x0B).
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*  RETURNS:
*      0 on success, -1 on failure.
*  NOTES:
*      Send OMCI error response for invalid device IDs.
*****************************************************************************/
static int validateOmciMsgDevId(omciPacket *pPacket)
{
    if (!OMCI_CHECK_DEV_ID_A(pPacket) && !(OMCI_CHECK_DEV_ID_B(pPacket)))
    {
        omciLog_error("Invalid OMCI Device ID devId=0x%X", pPacket->devId);

        OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

        OMCI_PACKET_MSG(pPacket)[0] = OMCI_MSG_RESULT_PARM_ERROR;
        omci_msg_padding(pPacket, 1);
        omci_msg_send_response(pPacket);

        OMCID_STATS_INC(rxOtherErrors);
        return -1;
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  updateOmciMsgStats
*  PURPOSE:   Update packet reception statistics based on message format.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateOmciMsgStats(omciPacket *pPacket)
{
    if (OMCI_CHECK_DEV_ID_A(pPacket))
    {
        OMCID_STATS_INC(rxBaseLinePackets);
    }
    else if (OMCI_CHECK_DEV_ID_B(pPacket))
    {
        OMCID_STATS_INC(rxExtendedPackets);
    }
}

/*****************************************************************************
*  FUNCTION:  logOmciMsgError
*  PURPOSE:   Log error information when message processing fails.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      msgType - OMCI message message type.
*      msgResult - error code returned by message handler.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void logOmciMsgError(omciPacket *pPacket, UINT8 msgType,
  omciMsgResult msgResult)
{
    UINT16 meClass = OMCI_PACKET_ME_CLASS(pPacket);
    UINT16 meInst = OMCI_PACKET_ME_INST(pPacket);
    UINT16 attrMask = OMCI_MSG_GET_ATTR_MASK(pPacket);
    UINT16 sequenceNum = OMCI_MSG_GET_SEQUENCE_NUM(pPacket);

    omciPrintf("\n====================================================\n");
    omciPrintf("OMCI Message Processing Error Details:\n");
    omciPrintf("    Message type:                   %d (%s)\n",
      msgType, omciMsgHandler[msgType].name);
    omciPrintf("    Error code:                     %d (%s)\n",
      msgResult, (msgResult < OMCI_MSG_RESULT_MAX) ?
      resultMessageTable[msgResult] : "Unknown");
    omciPrintf("    Managed entity class:           %d (0x%04X)\n",
      meClass, meClass);
    omciPrintf("    Managed entity instance:        %d (0x%04X)\n",
      meInst, meInst);
    omciPrintf("    Attribute mask:                 0x%04X\n",
      attrMask);
    omciPrintf("    Transaction ID:                 %d (0x%04X)\n",
      OMCI_PACKET_TC_ID(pPacket), OMCI_PACKET_TC_ID(pPacket));
    omciPrintf("    Sequence number:                %d (0x%04X)\n",
      sequenceNum, sequenceNum);
    omciPrintf("======================================================\n");
}

/*****************************************************************************
*  FUNCTION:  handleOmciMsgRetransmission
*  PURPOSE:   Handle retransmission of previous OMCI response.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*      prio - OMCI message priority.
*      omcidCtrlP - pointer to OMCID execution control data.
*  RETURNS:
*      0 on success, -1 on failure.
*  NOTES:
*      None.
*****************************************************************************/
static int handleOmciMsgRetransmission(omciPacket *pPacket, int len,
  UINT8 prio, OmcidCtrl_t *omcidCtrlP)
{
    int rv = 0;

    if (omcidCtrlP->prevTcId[prio] == OMCI_PACKET_TC_ID_INIT)
    {
        /* No previous transaction to retransmit. */
        return 0;
    }

    omciLog_notice("Response Message: Re-transmission (tcId = %d)",
      OMCI_PACKET_TC_ID(pPacket));

    OMCID_DUMP_PACKET(&omcidCtrlP->prevRspPacket[prio], OMCI_PACKET_A_SIZE);

    /* Send response message to driver if requester is not HTTPD. */
    if ((pPacket->src_eid != EID_HTTPD) && (pPacket->src_eid != EID_MHD_GPON))
    {
        /* Retransmit response message using the common function. */
        rv = transmitOmciMsg(&omcidCtrlP->prevRspPacket[prio],
          OMCI_TX_TYPE_RETRANSMISSION, "response retransmission");
    }
    else
    {
        /* Copy previous response for HTTPD requester. */
        (void)memcpy_s(pPacket, len, &omcidCtrlP->prevRspPacket[prio], len);
        rv = 0;
    }

    return rv;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler_notms
*  PURPOSE:   Main OMCI message handler without timestamp processing.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      0 - success; < 0 failed operation.
*  NOTES:
*      Processing flow:
*      1. Packet validation (size, device ID, format).
*      2. Duplicate detection via transaction ID comparison.
*      3. Software download busy state checking.
*      4. Message handler dispatch.
*      5. MIB synchronization updates.
*      6. Error logging and statistics updates.
*****************************************************************************/
static int omci_msg_handler_notms(omciPacket *pPacket, int len)
{
    int rv = 0;
    omciMsgResult msgResult = OMCI_MSG_RESULT_SUCCESS;
    UINT8 msgType = OMCI_PACKET_MT(pPacket);
    UINT8 prio = OMCI_PACKET_PRIORITY(pPacket);
    OmcidCtrl_t *omcidCtrlP = getOmcidCtrl();

    /* Capture every OMCI message for debugging/analysis. */
    omci_capture_msg((UINT8*)pPacket, len);

    updateOmciMsgStats(pPacket);

    rv = validateOmciMsgSize(pPacket, len);
    rv = (rv != 0) ? rv : validateOmciMsgDevId(pPacket);
    if (rv != 0)
    {
        goto out1;
    }

    OMCID_STATS_INC(rxGoodPackets);

    /* Check for duplicate transaction ID (retransmission handling). */
    if (omcidCtrlP->prevTcId[prio] != OMCI_PACKET_TC_ID(pPacket))
    {
        /* Process new message. */

        /*
         * If software download is still in progress, then send
         * device busy response back.
         */
        if (omciswdl_isFlashImageInProgress() == TRUE)
        {
            OMCI_PACKET_MSG(pPacket)[0] = OMCI_MSG_RESULT_DEV_BUSY;
            omci_msg_padding(pPacket, 1);
            omci_msg_send_response(pPacket);
            goto out1;
        }

        /* Dispatch message to appropriate handler. */
        pendingModelPathSchedule = FALSE;
        msgResult = omciMsgHandler[msgType].pMsgHandler(pPacket, len);
        if (msgResult == OMCI_MSG_RESULT_SUCCESS)
        {
            /* Update MIB data synchronization counter if required. */
            if (omciMsgHandler[msgType].incMibDataSync)
            {
                mibHelper_updateDataSync(MIB_DATA_SYNC_OP_INC);

#if defined(ENABLE_OMCI_MIB_PERSIST)
                /*
                 * Schedule MIB persistence save for any MIB-modifying command.
                 * This is independent of data path scheduling below - persistence
                 * must cover ALL MIB changes, not just data-path-relevant ones.
                 */
                omcid_schedulePersistSave();
#endif /* ENABLE_OMCI_MIB_PERSIST */
            }

            /*
             * Schedule model path handling after mibDataSync is incremented
             * so that omcid_scheduleHandleModelPath() sees the updated value.
             * The flag is set by handlers that detect a data-path-relevant
             * configuration change.
             */
            if (pendingModelPathSchedule)
            {
                omcid_scheduleHandleModelPath(OMCISM_INPUT_CSD);
            }
        }
        else
        {
            /* Log error information for debugging. */
            logOmciMsgError(pPacket, msgType, msgResult);
        }

        /*
         * Do not return error even when msgResult != OMCI_MSG_RESULT_SUCCESS
         * to avoid omci stack exits pre-maturely.
         */
        rv = 0;
    }
    else
    {
        /* Handle retransmission of previous response. */
        rv = handleOmciMsgRetransmission(pPacket, len, prio, omcidCtrlP);
    }

out1:

#ifdef ENABLE_OMCID_VPD
    /* Update the VPD log but do not flush. */
    omcidHelper_updateVpdLog(FALSE);
#endif /* ENABLE_OMCID_VPD */

    return rv;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_handler
*  PURPOSE:   Top-level entry point for all OMCI message processing. It wraps
*             omci_msg_handler_notms() with performance timing measurement.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*      len - OMCI message length.
*  RETURNS:
*      0 - success; < 0 failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int omci_msg_handler(omciPacket *pPacket, int len)
{
    CmsTimestamp start_tms, end_tms;
    UINT32 startTime __attribute__((unused)) = 0;
    UINT32 endTime __attribute__((unused)) = 0;
    UINT32 deltaMs = 0;
    int rv = 0;

    /* Reset per-message performance accumulator. */
    osapi_perfReset();

    cmsTms_get(&start_tms);
    startTime = start_tms.sec;

    rv = omci_msg_handler_notms(pPacket, len);

    cmsTms_get(&end_tms);
    endTime = end_tms.sec;
    deltaMs = cmsTms_deltaInMilliSeconds(&end_tms, &start_tms);

    omcidDebugPrint(
      "\n========================================================================\n");
    omcidDebugPrint(
      "OMCI message (tcId=%u) response time: %d ms, receive: %d sec., send: %d sec.\n",
       OMCI_PACKET_TC_ID(pPacket), deltaMs, startTime, endTime);
    omcidDebugPrint(
      "========================================================================\n\n");

    if (deltaMs >= MSECS_PER_SEC)
    {
        omciLog_error("Long OMCI message response time %u ms, \n"
          "(tcId=%u, msgType=%d, meClass=%u, result=%d)",
          deltaMs, OMCI_PACKET_TC_ID(pPacket), OMCI_PACKET_MT(pPacket),
          OMCI_PACKET_ME_CLASS(pPacket), OMCI_PACKET_MSG(pPacket)[0]);
        osapi_perfLog();
    }

    return rv;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_init
*  PURPOSE:   Initialize OMCI message handler.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet omci_msg_init(UINT32 omccVersion)
{
    CmsRet ret = CMSRET_SUCCESS;

    msgHelper_clearUploadData();

    omci_msg_setOmccBackwardMode(isOmccVersionBackward(omccVersion));

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_send_notification
*  PURPOSE:   Send an OMCI notification.
*  PARAMETERS:
*      pPacket - pointer to OMCI message.
*  RETURNS:
*      None.
*  NOTES:
*      This function may be used as a callback function from PM lib.
*****************************************************************************/
void omci_msg_send_notification(omciPacket *pPacket)
{
    OMCID_DUMP_PACKET(pPacket, (int)OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR_FLUSH(pPacket);

    omci_capture_msg((UINT8*)pPacket, OMCI_PACKET_SIZE(pPacket));

    /* Transmit notification using the common function. */
    (void)transmitOmciMsg(pPacket, OMCI_TX_TYPE_NOTIFICATION,
      "notification message");
}

/*****************************************************************************
*  FUNCTION:  buildAvc
*  PURPOSE:   Build an OMCI AVC based on argument list.
*  PARAMETERS:
*      omciPktP - pointer to OMCI message.
*      devId - OMCI message device id.
*      meOid - ME oid.
*      meId - ME instance.
*      paramNum - number of arguments, a name/val pair is counted as one
*        argument.
*      ap - pointer to the argument list.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      If needed, add support to use the extended message set.
*****************************************************************************/
static CmsRet buildAvc(omciPacket *omciPktP, UINT8 devId, UINT16 meOid,
  UINT16 meId, UINT8 paramNum, va_list ap)
{
    OmciMdmOidClassId_t info = {0};
    SINT32 attrNum;
    char attrName[BUFLEN_128] = {0};
    char attrValStr[BUFLEN_128] = {0};
    OmciParamInfo_t *attrInfoListP = NULL;
    UINT16 offset = OMCI_AVC_OVERHEAD;
    UINT16 attrMask = 0;
    UINT16 idx = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if (devId != OMCI_PACKET_DEV_ID_A)
    {
        omciLog_error("devId %u not supported", devId);
        return CMSRET_METHOD_NOT_SUPPORTED;
    }

    /*
     * Find number of attributes for this ME. attrInfoListP is also used to
     * store the attribute values extracted from cmdStrP.
     */
    if (osapi_getParamInfo(meOid, &attrInfoListP, &attrNum)
      != CMSRET_SUCCESS)
    {
        omciLog_error("omcimib_getParamInfo() failed, meOid=%d", meOid);
        return CMSRET_INVALID_ARGUMENTS;
    }

    /* Convert oid to OMCI class ID. */
    info.mdmOid = meOid;
    omciUtl_oidToClassId(&info);

    /* Update OMCI packet header. */
    memset(omciPktP, 0, sizeof(omciPacket));
    omciPktP->tcId[0] = 0;
    omciPktP->tcId[1] = 0;
    omciPktP->msgType = OMCI_MSG_TYPE_ATTRIBUTEVALUECHANGE;
    omciPktP->devId   = devId;
    OMCI_HTONS(&omciPktP->classNo, info.classId);
    OMCI_HTONS(&omciPktP->instId, meId);

    /* Parse the argument list: each attribute consumes exactly two tokens. */
    for (idx = 0; idx < paramNum; idx++)
    {
        const char *nameToken = va_arg(ap, char *);
        const char *valToken  = va_arg(ap, char *);

        if (snprintf(attrName, sizeof(attrName), "%s", nameToken) >=
            (int)sizeof(attrName))
        {
            omciLog_error("buildAvc: attribute name truncated (meOid=%u, idx=%u)",
              meOid, idx);
            return CMSRET_INVALID_ARGUMENTS;
        }
        if (snprintf(attrValStr, sizeof(attrValStr), "%s", valToken) >=
            (int)sizeof(attrValStr))
        {
            omciLog_error("buildAvc: attribute value truncated (meOid=%u, "
              "attr='%s', idx=%u)", meOid, attrName, idx);
            return CMSRET_INVALID_ARGUMENTS;
        }

        /*
         * Use OMCI_PACKET_MSG_LEN_MAX instead of OMCI_PACKET_MSG_LEN
         * below, as OMCI_PACKET_MSG_LEN (the actual OMCI message length)
         * may be unknown before the OMCI message is fully assembled.
         */
        ret = msgHelper_buildAttrBinBufFromNameStr(
          OMCI_MSG_TYPE_ATTRIBUTEVALUECHANGE,
          info.classId, attrNum, attrInfoListP, attrName, attrValStr,
          (UINT8*)&OMCI_PACKET_MSG(omciPktP)[0],
          OMCI_PACKET_MSG_LEN_MAX(OMCI_PACKET_DEV_ID_A),
          &offset, &attrMask);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("buildAvc: failed to convert attr '%s', ret=%d",
              attrName, ret);
            return ret;
        }
        omciLog_debug("idx=%u, name=%s, val=%s, offset=%u, attrMask=0x%x",
          idx, attrName, attrValStr, offset, attrMask);
    }

    /* Update attribute mask in OMCI packet header. */
    OMCI_HTONS(&OMCI_PACKET_MSG(omciPktP)[0], attrMask);

    omci_msg_padding(omciPktP, offset);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omci_msg_send_avc
*  PURPOSE:   Build and send an OMCI AVC based on argument list.
*  PARAMETERS:
*      meOid - ME oid.
*      meId - ME instance.
*      paramNum - number of arguments, a name/val pair is counted as one
*        argument.
*      ap - pointer to the argument list, each attribute is represented as
*        "name" and "val" in string format.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_msg_send_avc(UINT16 meOid __attribute__((unused)),
  UINT16 meId __attribute__((unused)), UINT8 paramNum __attribute__((unused)),
  va_list ap __attribute__((unused)))
{
#if !defined(OMCID_DISABLE_AVC)
    omciPacket packet = {0};

    if (buildAvc(&packet, OMCI_PACKET_DEV_ID_A, meOid, meId, paramNum, ap)
      == CMSRET_SUCCESS)
    {
        omci_msg_send_notification(&packet);
    }
    else
    {
        omciLog_error("buildAvc() failed, meOid=%u, meId=%u, paramNum=%u",
          meOid, meId, paramNum);
    }
#endif /* OMCID_DISABLE_AVC */
}

/*****************************************************************************
*  FUNCTION:  omci_msg_send_alarm
*  PURPOSE:   Build and send an OMCI alarm to the OLT.
*  PARAMETERS:
*      meOid - ME oid.
*      meId - ME instance.
*      alarmBitmap - alarm bitmap array.
*  RETURNS:
*      None.
*  NOTES:
*      - Create baseline format alarm message (devId 0x0A).
*      - Automatically increment and assign alarm sequence number.
*      - This function is typically called by the PM (Performance Monitoring)
*        module when alarm thresholds are crossed or equipment failures
*        are detected.
*****************************************************************************/
void omci_msg_send_alarm(UINT16 meOid, UINT16 meId, UINT8 alarmBitmap[])
{
    omciPacket packet = {0};
    OmciMdmOidClassId_t info = {0};

    /* Convert oid to OMCI class ID. */
    info.mdmOid = meOid;
    omciUtl_oidToClassId(&info);

    /* Update OMCI packet header. */
    packet.tcId[0] = 0;
    packet.tcId[1] = 0;
    packet.msgType = OMCI_MSG_TYPE_ALARM;
    packet.devId   = OMCI_PACKET_DEV_ID_A;
    OMCI_HTONS(&packet.classNo, info.classId);
    OMCI_HTONS(&packet.instId, meId);

    /* Setup alarmBitmap. */
    copyAlarmBits(&OMCI_PACKET_MSG(&packet)[0], alarmBitmap);

    /* Setup Alarm Sequence Number at message end. */
    OMCI_PACKET_MSG(&packet)[OMCI_PACKET_A_MSG_SIZE - 1] =
      getIncOmcidAlarmSeqNum();

    omci_msg_send_notification(&packet);
}

/*****************************************************************************
*  FUNCTION:  omci_msg_send_testResult
*  PURPOSE:   Build and send an OMCI AVC based on argument list.
*  PARAMETERS:
*      meOid - ME oid.
*      meId - ME instance.
*      tcId - OMCI transaction Id that identifies a test operation.
*      type - OMCI test result type.
*      testResultP - pointer to the internal OMCI test result.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_msg_send_testResult(UINT16 meOid, UINT16 meId, UINT16 tcId,
  OmciTestResultType type, void *testResultP)
{
    omciPacket packet = {0};
    OmciMdmOidClassId_t info = {0};
    CmsRet ret = CMSRET_METHOD_NOT_SUPPORTED;

    /* Convert oid to OMCI class ID. */
    info.mdmOid = meOid;
    omciUtl_oidToClassId(&info);

    ret = msgHelper_buildTestResultMsg(&packet, OMCI_PACKET_DEV_ID_A,
      info.classId, meId, tcId, type, testResultP);
    if (ret == CMSRET_SUCCESS)
    {
        omci_msg_send_notification(&packet);
    }
    else
    {
        omciLog_error("buildTestResult() failed, "
          "meOid=%u, meId=%u, tcId=%u, type=%u",
          meOid, meId, tcId, type);
    }
}

/*****************************************************************************
*  FUNCTION:  omci_msg_setOmccBackwardMode
*  PURPOSE:   Set OMCC version backward mode.
*  PARAMETERS:
*      mode - OMCC version backward mode, true/false.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_msg_setOmccBackwardMode(UBOOL8 mode)
{
    omccBackwardMode = mode;
}

/*****************************************************************************
*  FUNCTION:  testIpHostConfig
*  PURPOSE:   IP host config data ME test function.
*  PARAMETERS:
*      tcIdPrio - OMCI TC id/priority.
*      meOid - ME class.
*      meInst - ME instance.
*      pPacket - pointer to OMCI message.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void testIpHostConfig(UINT16 tcIdPrio, UINT16 meOid,
  UINT16 meInst, omciPacket *pPacket)
{
    UINT8 testType = OMCI_PACKET_MSG(pPacket)[0];
    UBOOL8 useSrcIp = FALSE;
    char currIpAddr[BUFLEN_16] = {0};
    OmciIcmpTestReqData reqData = {0};

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    /* Specify source ip address of icmp packet. */
    if (mibHelper_getCurrentIpAddress(meOid, meInst, currIpAddr,
      sizeof(currIpAddr)) == TRUE)
    {
        useSrcIp = TRUE;
    }
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

    if (testType == OMCI_ICMP_TEST_TYPE_PING)
    {
        reqData.testType = testType;
        reqData.numOfPings = OMCI_PACKET_MSG(pPacket)[17];
        reqData.isIpv4 = isBufAddrIpv4(&(OMCI_PACKET_MSG(pPacket)[1]));
        (void)memcpy_s(&(reqData.targetAddr8[0]), OMCI_IPV6_ADDR_LEN,
          &(OMCI_PACKET_MSG(pPacket)[1]), OMCI_IPV6_ADDR_LEN);
        /* TODO: look up large string ME for the extended ping test. */
        reqData.targetNameP = NULL;
        reqData.srcIPStrP = (useSrcIp == TRUE) ? currIpAddr : NULL;
        OMCI_PACKET_MSG(pPacket)[0] = pmapi_test_iphost_ping(tcIdPrio,
          meOid, meInst, &reqData);
    }
    else if (testType == OMCI_ICMP_TEST_TYPE_TRACEROUTE)
    {
        OMCI_PACKET_MSG(pPacket)[0] = pmapi_test_iphost_trace_route(
          tcIdPrio, meOid, meInst,
          OMCI_PACKET_MSG(pPacket)[0],
          (useSrcIp == TRUE) ? currIpAddr : NULL,
          &OMCI_PACKET_MSG(pPacket)[1]);
    }
    else
    {
        /* Not supported. */
        OMCI_PACKET_MSG(pPacket)[0] = OMCI_MSG_RESULT_NOT_SUPPORTED;
    }
}
