/***********************************************************************
 *
 *  Copyright (c) 2023 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard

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
*      This file implements BCM OMCI Debug Control APIs. A client
*      application can use those APIs for OMCI troubleshooting purposes.
*      The OMCI Debug Control APIs are implemented on the top of OMCI IPC.
*
*****************************************************************************/

#ifndef _OMCIDBGCTL_API_H_
#define _OMCIDBGCTL_API_H_

/* ---- Include Files ----------------------------------------------------- */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "os_defs.h"
#include "genutil_bcmstdlib_s.h"
#include "omci_ipc.h"
#include "omcidbgctl_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

/* Debug functions in OMCID. */

/* Parameters to fill: <adminMode>, <overwriteFlag>. */
#define OMCIDBG_CMD_SET_OMCI_CAPTURE_MODE \
  "omcidDebug_setOmciCaptureMode %u %u "

/* Parameters to fill: <adminMode>, <useAltFile>, <altFileName>. */
#define OMCIDBG_CMD_SET_OMCI_CAPTURE_REPLAY_MODE \
  "omcidDebug_setOmciCaptureReplayMode %u %u \"%s\" "

/* Parameters to fill: <useAltFile>, <altFileName>. */
#define OMCIDBG_CMD_SET_OMCI_CAPTURE_VIEW_MODE \
  "omcidDebug_setOmciCaptureViewMode %u \"%s\" "

/* Parameters to fill: <useAltFile>, <altFileName>. */
#define OMCIDBG_CMD_SAVE_OMCI_CAPTURE \
  "omcidDebug_saveOmciCapture %u \"%s\" "

/* Parameters to fill: <useAltFile>, <altFileName>. */
#define OMCIDBG_CMD_RESTORE_OMCI_CAPTURE \
  "omcidDebug_restoreOmciCapture %u \"%s\" "

/* Parameters to fill: <flag>. */
#define OMCIDBG_CMD_DUMP_INFO \
  "omcidDebug_dumpInfo %u "

/* Parameters to fill: <meClass>. */
#define OMCIDBG_CMD_DUMP_ME_CLASS \
  "omcidDebug_dumpInfo %u "

/* Parameters to fill: <meClass>. */
#define OMCIDBG_CMD_DUMP_ME_SCHEMA \
  "omcidDebug_dumpMeSchema %u "

/* Parameters to fill: <meClass=2>. */
#define OMCIDBG_CMD_GET_MIB_SYNC \
  "omcidDebug_dumpInfo %u "

/* Parameters to fill: None. */
#define OMCIDBG_CMD_DUMP_ALARM_SEQNUM \
  "omcidDebug_dumpAlarmSeqNum "

/* Parameters to fill: <seqNum>. */
#define OMCIDBG_CMD_SET_ALARM_SEQNUM \
  "omcidDebug_setAlarmSeqNum %u "

/* Parameters to fill: <adminMode>. */
#define OMCIDBG_CMD_SET_PROMISC_MODE \
  "omcidDebug_setOmcidPromiscMode %u "

/* Parameters to fill: <errMode>. */
#define OMCIDBG_CMD_SET_SWDL_ERRMODE \
  "omcidDebug_setSwdlErrMode %u "

/* Parameters to fill: <logLevel>. */
#define OMCIDBG_CMD_SET_LOGLEVEL \
  "omcidDebug_setLogLevel %u "

/* Parameters to fill: <meClass>, <meId>, <alarmNum>, <setFlagB>. */
#define OMCIDBG_CMD_GEN_OMCI_ALARM_MSG \
  "omcidDebug_sendAlarmByNum %u %u %u %u "

/* Parameters to fill: <meClass>, <meId>, <attrMask>. */
#define OMCIDBG_CMD_GEN_OMCI_AVC_MSG \
  "omcidDebug_sendAvcByAttrMask %u %u %u "

/* Debug functions in OMCISDK. */

/* Parameters to fill: None. */
#define OMCIDBG_CMD_DUMP_MCAST_INFO \
  "omciDebug_dumpMcastInfoAll "


/* ---- Macro API definitions --------------------------------------------- */

#define OMCIDBGCTL_CLIENT_ERROR

#define _OMCIDBGCTL_LOG_NAME "omcidbg_ctl"

#ifdef OMCIDBGCTL_CLIENT_ERROR
#define omciDbgCtl_logError(fmt, arg...)     \
  fprintf(stderr, "[ERROR " "%s" "] %-10s, %d: " fmt "\n",  \
  _OMCIDBGCTL_LOG_NAME, __FUNCTION__, __LINE__, ##arg);
#else
#define omciDbgCtl_logError(fmt, arg...)
#endif


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Inline functions -------------------------------------------------- */

static inline void readOmcidDumpOutput(void)
{
    char *fileNameP = OMCI_DUMPOUT_FILE_NAME;
    FILE *fp = NULL;
    char buf[BUFLEN_512] = {0};

    /* Open the file in read mode. */
    if ((fp = fopen(fileNameP, "r")) != NULL)
    {
        /* Read the file until EOF. */
        while (fgets(buf, sizeof(buf), fp) != NULL)
        {
            printf("%s", buf);
        }

        /* Close and delete the file. */
        (void)fclose(fp);
        (void)unlink(fileNameP);
    }
}

static inline int omciDbgCtl_txCmd(UINT32 msgType, char *cmdP, int cmdLen)
{
    OmciDebugData debugData;
    int retCode = OMCI_IPC_RET_SUCCESS;
    int ipcRet;
    int rc = 0;

    if (memcpy_s(debugData.data, sizeof(debugData.data), cmdP, cmdLen) != 0)
    {
        rc = -1;
        omciDbgCtl_logError("memcpy_s() failed, dsz=%zu, cmdLen=%u",
          sizeof(debugData.data), cmdLen);
    }
    else
    {
        debugData.msgType = msgType;
        debugData.dataLen = cmdLen;

        ipcRet = omciIpc_sendDebugData(&debugData, &retCode);
        if ((ipcRet < 0) || (retCode != OMCI_IPC_RET_SUCCESS))
        {
            rc = -1;
            omciDbgCtl_logError("omciIpc_sendDebugData() failed, ret=%d",
              ipcRet);
        }
        else
        {
            readOmcidDumpOutput();
        }
    }

    return rc;
}

static inline int omciDbgCtl_setOmciCaptureMode(UBOOL8 adminMode,
  UBOOL8 overwriteFlag)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_SET_OMCI_CAPTURE_MODE,
      adminMode, overwriteFlag);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_setOmciCaptureReplayMode(UBOOL8 adminMode,
  UBOOL8 useAltFile, char *altFileNameP)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_SET_OMCI_CAPTURE_REPLAY_MODE,
      adminMode, useAltFile, altFileNameP);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_setOmciCaptureViewMode(UBOOL8 useAltFile,
  char *altFileNameP)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_SET_OMCI_CAPTURE_VIEW_MODE,
      useAltFile, altFileNameP);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_saveOmciCapture(UBOOL8 useAltFile,
  char *altFileNameP)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_SAVE_OMCI_CAPTURE,
      useAltFile, altFileNameP);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_restoreOmciCapture(UBOOL8 useAltFile,
  char *altFileNameP)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_RESTORE_OMCI_CAPTURE,
      useAltFile, altFileNameP);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_setSwdlError(eOmciDbgErr errMode)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_SET_SWDL_ERRMODE,
      errMode);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_setLogLevel(UINT8 logLevel)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_SET_LOGLEVEL,
      logLevel);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_getMibSync(void)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    /* meClass of MDMOID_ONT_DATA is 2. */
    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_GET_MIB_SYNC, 2);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_setPromiscMode(UBOOL8 adminMode)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_SET_PROMISC_MODE, adminMode);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_dumpMeClass(UINT16 meClass)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_DUMP_ME_CLASS, meClass);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_dumpMeSchema(UINT16 meClass)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_DUMP_ME_SCHEMA, meClass);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_dumpMcastInfo(void)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_DUMP_MCAST_INFO);

    /* Use OMCI_DEBUG_DATA_DDI since the command is in OMCISDK. */
    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_dumpInfo(char *inputStrP)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;
    UINT32 flag = 0;

    if (inputStrP == NULL)
    {
        flag = OMCI_DUMP_MIB_ALL;
    }
    else if (strcasecmp(inputStrP, "mib") == 0)
    {
        flag = OMCI_DUMP_MIB_ALL;
    }
    else if (strcasecmp(inputStrP, "metadata") == 0)
    {
        flag = OMCI_DUMP_DM;
    }
    else if (strcasecmp(inputStrP, "pm") == 0)
    {
        flag = OMCI_DUMP_PM_ALL;
    }
    else if (strcasecmp(inputStrP, "paltc") == 0)
    {
        flag = OMCI_DUMP_PAL_TC;
    }
    else if (strcasecmp(inputStrP, "conf") == 0)
    {
        flag = OMCI_DUMP_PAL_CONF;
    }
    else
    {
        flag = atoi(inputStrP);
    }

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_DUMP_INFO, flag);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_dumpAlarmSeqNum(void)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_DUMP_ALARM_SEQNUM);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_setAlarmSeqNum(UINT8 seqNum)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_SET_ALARM_SEQNUM, seqNum);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_genOmciAlarmMsg(UINT16 meClass, UINT16 meId,
  UINT16 alarmNum, UBOOL8 setFlagB)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_GEN_OMCI_ALARM_MSG,
      meClass, meId, alarmNum, setFlagB);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}

static inline int omciDbgCtl_genOmciAvcMsg(UINT16 meClass, UINT16 meId,
  UINT16 attrMask)
{
    char cmdBuf[BUFLEN_128] = {0};
    int cmdLen;

    cmdLen = snprintf(cmdBuf, sizeof(cmdBuf),
      OMCIDBG_CMD_GEN_OMCI_AVC_MSG,
      meClass, meId, attrMask);

    return omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI_OMCID, cmdBuf, cmdLen);
}


#endif /* _OMCIDBGCTL_API_H_ */
