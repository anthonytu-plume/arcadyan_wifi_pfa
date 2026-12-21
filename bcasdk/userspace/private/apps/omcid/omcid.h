/***********************************************************************
 *
 *  Copyright (c) 2007 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:omcid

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
*      OMCID internal header file.
*
*****************************************************************************/

#ifndef _GPON_OMCID_H_
#define _GPON_OMCID_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omci_object.h"
#include "omciutl_cmn.h"
#include "omcipkt_defs.h"
#include "omci_msg.h"


/* ---- Constants and Types ----------------------------------------------- */

#define OMCI_FLAG_PROMISC         0x0001
#define OMCI_FLAG_SAFE_CAPTURE    0x0002
#define OMCI_REPLAY_BUF_MAX       256

/* Model path handling state machine states. */
typedef enum
{
    /* Idle state, or change processing completed. */
    OMCI_MODEL_STATE_IDLE = 0,
    /* Change detected, processing. */
    OMCI_MODEL_STATE_CHANGE,
} OmciModelState;

/* omcid's operational state, statistics, and configuration. */
typedef struct
{
    /* OMCI configuration/operation fields. */
    volatile sig_atomic_t omcidDoExit;
    int logLevel;
    UINT16 flags;
    omciDebug_t debugFlags;
    int consoleFd;

    /* OMCI stack fields. */
    omciPacket rxBuffer;
    UINT32 prevTcId[OMCI_PACKET_PRIORITY_MAX];
    omciPacket prevRspPacket[OMCI_PACKET_PRIORITY_MAX];
    UINT32 omccVersion;
    UINT8 mibDataSync;
    UINT8 alarmSeqNum;
    UBOOL8 ponLinkUp;

    /* Model path handling state machine fields. */
    OmciModelState modelState;
    UINT32 modelDataSync;

    /* Statistics. */
    OmciPacketStats stats;

} OmcidCtrl_t;

/*
 * STOP_ON_EOF: Capture terminates when eof is reached.
 * WRAP_ON_EOF: Capture wraps when eof is reached and overwrites the whole file.
 * HYBRID: File divided into two capture buffers of 3/4 and 1/4 of the file size.
 *   Whole file is written first time thru, but once eof is reached capture
 *   continues in the 1/4 dedicated to overflow.
 */
typedef enum
{
    STOP_ON_EOF = 0,
    WRAP_ON_EOF,
    HYBRID
} EofOption_t;

typedef struct OmciCaptureReplay
{
    EofOption_t eofOption;  /* How to handle EOF... */

    FILE *pSrcLogFile;
    FILE *pDstLogFile;

    char tagFormatStr[BUFLEN_64];
    char directory[BUFLEN_16];
    char baseFileName[BUFLEN_16];
    char fullFileName[BUFLEN_256];
    char textBuffer[OMCI_REPLAY_BUF_MAX];
    char startTimeStamp[BUFLEN_32];
    char stopTimeStamp[BUFLEN_32];

    UINT32 logFileAllocSize;   /* in bytes */
    /* Value can change if user specifies a log file size larger than the default. */
    UINT32 maxMsgCount;
    UINT32 actualMsgCnt;
    UINT32 replayedMsgCount;

    struct
    {
        UINT32 maxMsgCnt;
        UINT32 actualMsgCnt;
        UINT32 lostMsgCnt;
        UINT32 oldestMsg;
        UINT32 nextMsg;
    } section[2];

    struct
    {
        UINT32 capturing:1;
        UINT32 replaying :1;
        UINT32 viewing:1;
        UINT32 overwriteFile:1;
    } flags;

} OmciCaptureReplay_t;

/* OMCI vital process data. */
typedef struct OmciVpd
{
    FILE *pVpdLogFile;
    char vpdBuf[BUFLEN_1024];
} OmciVpd_t;

typedef enum
{
    STOP = 0,
    START,
    RESTART
} OmciCaptureState_t;


/* ---- Macro API definitions --------------------------------------------- */

#define getOmcidCtrl() (&OmcidCtrl)
#define getOmcidStats() (&OmcidCtrl.stats)
#define getOmcidPromiscMode() (OmcidCtrl.flags & OMCI_FLAG_PROMISC)
#define setOmcidPromiscMode(_m) \
{ \
    if ((_m) == 1) \
    { \
        OmcidCtrl.flags |= OMCI_FLAG_PROMISC; \
    } \
    else if ((_m) == 0) \
    { \
        OmcidCtrl.flags &= ~OMCI_FLAG_PROMISC; \
    } \
    else \
    { \
        omciLog_error("Invalid promisc value=%d", (_m)); \
    } \
}

#define getOmcidExitFlag() (OmcidCtrl.omcidDoExit)
#define setOmcidExitFlag(val) (OmcidCtrl.omcidDoExit = val)
#define getOmcidRxBuf() (&OmcidCtrl.rxBuffer)
#define setOmcidMibDataSync(val) (OmcidCtrl.mibDataSync = val)
#define getOmcidMibDataSync() (OmcidCtrl.mibDataSync)
#define setOmcidModelDataSync(val) (OmcidCtrl.modelDataSync = val)
#define getOmcidModelDataSync() (OmcidCtrl.modelDataSync)
#define setOmcidModelState(val) (OmcidCtrl.modelState = val)
#define getOmcidModelState() (OmcidCtrl.modelState)
#define getOmcidDebugInfo() OmcidCtrl.debugFlags.flags.all
#define setOmcidDebugInfo(val) (OmcidCtrl.debugFlags.flags.all = val)
#define getOmcidDebugFlagOmci() OmcidCtrl.debugFlags.flags.bits.omci
#define getOmcidDebugFlagFile() OmcidCtrl.debugFlags.flags.bits.file
#define getOmcidPonLinkUp() OmcidCtrl.ponLinkUp
#define setOmcidLogLevel(val) (OmcidCtrl.logLevel = val)
#define getOmcidLogLevel() (OmcidCtrl.logLevel)
#define setOmcidPonLinkUp(flag) (OmcidCtrl.ponLinkUp = flag)
#define getOmcidConsoleFd() (OmcidCtrl.consoleFd)
#define setOmcidConsoleFd(val) (OmcidCtrl.consoleFd = val)
#define closeOmcidConsoleFd() \
{ \
  if (OmcidCtrl.consoleFd != -1) \
  { \
    close(OmcidCtrl.consoleFd); \
  } \
}
#define getOmcidAlarmSeqNum() (OmcidCtrl.alarmSeqNum)
#define setOmcidAlarmSeqNum(val) (OmcidCtrl.alarmSeqNum = val)
#define incOmcidAlarmSeqNum() \
{ \
    if (++OmcidCtrl.alarmSeqNum == 0) \
    { \
        OmcidCtrl.alarmSeqNum = INIT_ALARM_SEQ_VALUE; \
    } \
}

/* OMCI Capture flag access macros - read-only macros. */
#define omciCaptureIsActive()           (OmciCapture.flags.capturing)
#define omciCaptureIsReplaying()        (OmciCapture.flags.replaying)
#define omciCaptureIsViewing()          (OmciCapture.flags.viewing)
#define omciCaptureIsOverwriteMode()    (OmciCapture.flags.overwriteFile)

/* OMCI Capture flag access macros - common compound checks. */
#define omciCaptureIsActiveOrReplaying() \
  (OmciCapture.flags.capturing || OmciCapture.flags.replaying)
#define omciCaptureIsReplayingOrViewing() \
  (OmciCapture.flags.replaying || OmciCapture.flags.viewing)

/* OMCI Capture flag access macros - write macros. */
#define omciCaptureSetActive(_v)     (OmciCapture.flags.capturing = (_v))
#define omciCaptureSetReplaying(_v)  (OmciCapture.flags.replaying = (_v))
#define omciCaptureSetViewing(_v)    (OmciCapture.flags.viewing = (_v))
#define omciCaptureSetOverwrite(_v)  (OmciCapture.flags.overwriteFile = (_v))

#define updateMibDataSync(op, val) \
  (op == MIB_DATA_SYNC_OP_RESET) ?  val = 0 : \
  ((val == 255) ? val = 1 : ++val);

#define OMCID_DUMP_PACKET(...)                                          \
    do {                                                                \
        if (getOmcidLogLevel() == 1 ||                                  \
           getOmcidDebugFlagOmci() == 1)                                \
        {                                                               \
            FILE *fs = omciUtl_getOmciDebugFile();                      \
            if (fs != NULL)                                             \
                omciUtl_dumpPacketToFile(fs, __VA_ARGS__);              \
            else                                                        \
                omciUtl_dumpPacket(__VA_ARGS__);                        \
        }                                                               \
    } while (0)

#define OMCID_DUMP_OMCI(fmt, arg...)                                    \
    do {                                                                \
        if (getOmcidLogLevel() == 1 ||                                  \
           getOmcidDebugFlagOmci() == 1)                                \
        {                                                               \
            FILE *fs = omciUtl_getOmciDebugFile();                      \
            if (fs != NULL)                                             \
            {                                                           \
                fprintf(fs, fmt, ##arg);                                \
            }                                                           \
            else                                                        \
            {                                                           \
                omciPrintf(fmt, ##arg);                                 \
            }                                                           \
        }                                                               \
    } while (0)

#define OMCID_DUMP_OBJECT(_omciObj)                                     \
    do {                                                                \
        if (omciLog_getLevel() >= LOG_LEVEL_NOTICE)                     \
        {                                                               \
            UINT32 _headerMask = omciLog_getHdrMask();                  \
            if (getOmcidLogLevel() == 1 ||                              \
              getOmcidDebugFlagOmci() == 1)                             \
            {                                                           \
                bcmuLog_setHdrMask(0);                                  \
                mibWrapper_dumpObject((_omciObj));                      \
                bcmuLog_setHdrMask(_headerMask);                        \
            }                                                           \
        }                                                               \
    } while (0)

/*
 * Display OMCI command in human readable format. Example:
 *
 *   omciReq(A,MIBReset,OnuData,0);
 *
 * - OMCID_DUMP_OMCICMD_HDR() dumps OMCI message header to a command buffer.
 * - OMCID_DUMP_OMCICMD_FLUSH() flushes the command buffer.
 *   Note: If OMCID_DUMP_OMCICMD_HDR() is called, OMCID_DUMP_OMCICMD_FLUSH()
 *   MUST be called before any early return to avoid leaving unflushed text
 *   in the shared command log buffer.
 * - OMCID_DUMP_OMCICMD_HDR_FLUSH() combines the above two, it can be used
 *   for an OMCI request with no attribute content (such as MIBReset, Delete).
 * - dumpMeInfoToCmdBuf() in omcid_msghelper.c dumps OMCI message content to
 *   the command buffer.
 */
#define OMCID_DUMP_OMCICMD_HDR(_pkt) \
{ \
    if (getOmcidLogLevel() == 1 || getOmcidDebugFlagOmci() == 1) \
    { \
        msgHelper_dumpOmciCmdHdr(_pkt); \
    } \
}

#define OMCID_DUMP_OMCICMD_FLUSH() \
{ \
    if (getOmcidLogLevel() == 1 || getOmcidDebugFlagOmci() == 1) \
    { \
        msgHelper_dumpOmciCmdFlush(); \
    } \
}

#define OMCID_DUMP_OMCICMD_HDR_FLUSH(_pkt) \
{ \
    if (getOmcidLogLevel() == 1 || getOmcidDebugFlagOmci() == 1) \
    { \
        msgHelper_dumpOmciCmdHdr(_pkt); \
        msgHelper_dumpOmciCmdFlush(); \
    } \
}

#define OMCID_DUMP_OMCICMD_MEINFO(enableDump, fmt, args...) \
{ \
    if (getOmcidLogLevel() == 1 || getOmcidDebugFlagOmci() == 1) \
    { \
        msgHelper_dumpMeInfoToCmdBuf(enableDump, fmt, ##args); \
    } \
}

#ifdef OMCI_DEBUG_SUPPORT
#define omcidDebugPrint(fmt, arg...)                                    \
    do {                                                                \
        if (getOmcidDebugFlagOmci() == 1)                               \
        {                                                               \
            FILE *fs = omciUtl_getOmciDebugFile();                      \
            if ((fs != NULL) && (getOmcidDebugFlagFile() == 1))         \
            {                                                           \
                fprintf(fs, fmt, ##arg);                                \
            }                                                           \
            else                                                        \
            {                                                           \
                omciPrintf(fmt, ##arg);                                 \
            }                                                           \
        }                                                               \
    } while (0)
#else
#define omcidDebugPrint(fmt, arg...)
#endif

#define OMCID_STATS_INC(_counter)               \
    do {                                        \
        OmcidCtrl.stats._counter++;             \
    } while (0)

#define getOmcidStat(_counter) OmcidCtrl.stats._counter

#define SHORT_NOTICE(...)                               \
    do {                                                \
        UINT32 _headerMask = omciLog_getHdrMask();      \
        omciLog_setHdrMask(0);                          \
        omciLog_notice(__VA_ARGS__);                    \
        omciLog_setHdrMask(_headerMask);                \
    } while (0)

#define OMCID_GET_OBJ_OID(_omciObj) ((unsigned int)(*((UINT16*)_omciObj)))


/* ---- Variable Externs -------------------------------------------------- */

extern OmcidCtrl_t OmcidCtrl; /* OMCID execution control data. */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _GPON_OMCID_H_ */

