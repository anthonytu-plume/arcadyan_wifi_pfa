/***********************************************************************
 *
 *  Copyright (c) 2008 Broadcom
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
*      OMCI initialization and main loop.
*
*****************************************************************************/


/* ---- Include Files ----------------------------------------------------- */

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <pthread.h>
#include <sys/wait.h>
#include <unistd.h> /* dup2() */

#include "bcm_fsutils.h" /* bcmUtl_isOpenwrtSystem() */
#include "owsvc_api.h"
#include "owrut_api.h"

#include "omcisdk_api.h"
#include "omci_pm_api.h"
#include "omciutl_cmn.h"
#include "omciversion.h"
#include "omcid_pktapi.h"
#include "omcid_priv.h"
#include "omcid_persist.h"


/* ---- Private Constants and Types --------------------------------------- */

#define COMMAND_ARG_MAX 4

#define OMCID_KEEP_ALIVE_TIMER          (10 * MSECS_IN_SEC)
#define OMCID_SANITY_FAIL_TIME          60    /* 60s. */

/*
 * Adjust OMCID_HANDLE_MODELPATH_TIMER value if the omcid_scheduleHandleModelPath()
 * execution time > OMCI Tmax.
 */
#ifdef OMCIWA_LONG_MODELPATH_TIMER
#define OMCID_HANDLE_MODELPATH_TIMER 5000
#else
#define OMCID_HANDLE_MODELPATH_TIMER 1000
#endif /* OMCIWA_LONG_MODELPATH_TIMER */

/*
 * MIB persist save debounce timer. Uses the same interval as the model path
 * timer so that rapid successive OMCI commands are batched into a single save.
 */
#define OMCID_PERSIST_SAVE_TIMER OMCID_HANDLE_MODELPATH_TIMER

/* Select timeout optimization constants. */
#define SELECT_TIMEOUT_MS_MIN          10
#define SELECT_TIMEOUT_MS_MAX          (30 * 1000)  /* 30 seconds. */


/* ---- Macro API definitions --------------------------------------------- */

/* Initialize the OMCID control data. */
#define initOmcidCtrlData(_omcidCtrlP) \
{ \
    SINT32 i = 0; \
 \
    memset((_omcidCtrlP), 0x0, sizeof(OmcidCtrl_t)); \
    for (i = 0; i < OMCI_PACKET_PRIORITY_MAX; i++) \
    { \
        (_omcidCtrlP)->prevTcId[i] = OMCI_PACKET_TC_ID_INIT; \
    } \
    (_omcidCtrlP)->alarmSeqNum = INIT_ALARM_SEQ_VALUE; \
    (_omcidCtrlP)->ponLinkUp = FALSE; \
    (_omcidCtrlP)->consoleFd = -1; \
    (_omcidCtrlP)->modelState = OMCI_MODEL_STATE_IDLE; \
    (_omcidCtrlP)->modelDataSync = 0; \
}

/* Set the OMCID control data based on omcid configuration. */
#define setOmcidCtrlData(_omcidCfg, _omcidCtrlP) \
{ \
    if ((_omcidCfg).promiscMode != 0) \
    { \
        (_omcidCtrlP)->flags |= OMCI_FLAG_PROMISC; \
    } \
 \
    (_omcidCtrlP)->debugFlags.flags.all = (_omcidCfg).debugFlags; \
    (_omcidCtrlP)->omccVersion = (_omcidCfg).omccVersion; \
    (_omcidCtrlP)->mibDataSync = (_omcidCfg).mibDataSync; \
}

#ifdef ENABLE_OMCID_VPD
#define initSanityCheck() \
{ \
    (void)cmsTmr_set(tmrHandle, keepAliveTmrFunc, NULL, \
      OMCID_KEEP_ALIVE_TIMER, "omcid_keep_alive"); \
    signal(SIGALRM, catchAlarm); \
    alarm(OMCID_SANITY_FAIL_TIME); \
}
#endif /* ENABLE_OMCID_VPD */

#define omcidUsage() \
{ \
    omciPrintf(" Usage:\n"); \
    omciPrintf("   omcid [-m shmId] [-v num] [-n] [-promisc] start\n\n"); \
}

static inline void catchException(int sig)
{
    int fd;

    /* Prevent recursive signals. */
    signal(sig, SIG_DFL);

    /* Save backtrace. */
    fd = open(OMCI_BACKTRACE_FILE_NAME, O_WRONLY|O_CREAT|O_SYNC, 0666);
    if (fd != -1)
    {
        char hdr[BUFLEN_128] = {0};
        int hdrLen = snprintf(hdr, sizeof(hdr), "PID: %d, signal %d (%s)\n",
          getpid(), sig, strsignal(sig));
        if (hdrLen > 0)
        {
            int _wrote;
            _wrote = write(fd, hdr, hdrLen);
            if (_wrote != hdrLen)
            {
                omciPrintf("write length doesn't match, wrote=%d, hdrLen=%d\n",
                  _wrote, hdrLen);
            }
        }

        omciUtl_backtrace(fd);
        close(fd);
    }

    /* Reissue signal to cause crash. */
    raise(sig);
}

static inline void dumpBackTrace(int sig __attribute__((unused)))
{
    omciUtl_backtrace(STDERR_FILENO);
}

/* Bound timeout values for better system stability and performance. */
static inline void optimizeSelectTimeout(struct timeval *tmP, UINT32 nextEventMs)
{
    /* Ensure minimum/maximum timer interval. */
    if (nextEventMs > SELECT_TIMEOUT_MS_MAX)
    {
        nextEventMs = SELECT_TIMEOUT_MS_MAX;
    }
    else if (nextEventMs < SELECT_TIMEOUT_MS_MIN)
    {
        nextEventMs = SELECT_TIMEOUT_MS_MIN;
    }

    /* Convert to timeval structure. */
    tmP->tv_sec = nextEventMs / MSECS_IN_SEC;
    tmP->tv_usec = (nextEventMs % MSECS_IN_SEC) * USECS_IN_MSEC;
}


/* ---- Private Function Prototypes --------------------------------------- */

static void omcidInitSetupSignalHandlers(void);
static void omcidInitSetupConsole(void);
static CmsRet omcidInitSetupFrameworks(void);
static int omcidInitStartOmciPmThread(void);
static CmsRet omcidInitSetupOmciStack(ProtoHandlerCfg *omcidCfgP);
static CmsRet omcidInitFinalizeStartup(void);
static void omcidExitStopServices(void);
static void omcidExitStopOmciPmThread(void);
static void omcidExitCleanupOmciStack(void);
static void omcidExitCleanupFrameworks(void);
static void omcidExitCleanupConsole(void);
static int omcidInit(void);
static void omcidExit(void);
static int omcidStack(void);
static int omciMsgHandler(void);
static void expireHandleModelPath(void *handle);
#if defined(ENABLE_OMCI_MIB_PERSIST)
static void expirePersistSave(void *handle);
#endif /* ENABLE_OMCI_MIB_PERSIST */
static void catchTermination(int sig);

#ifdef ENABLE_OMCID_VPD
static void keepAliveTmrFunc(void *handle);
static void catchAlarm(int sig);
#endif /* ENABLE_OMCID_VPD */


/* ---- Public Variables -------------------------------------------------- */

OmcidCtrl_t OmcidCtrl;      /* OMCID execution control data. */

void *msgHandle = NULL;     /* Used in omcid.c, omcid_cms.c. */
void *tmrHandle = NULL;     /* Used in omcid.c, omcid_msg.c. */


/* ---- Private Variables ------------------------------------------------- */

/* CMS or BDK specific context. */
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
static OmciCmsBdKContext cmsBdKContext = {EID_OMCID, -1, FALSE, TRUE};
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  expireHandleModelPath
*  PURPOSE:   Timer expiration callback function.
*  PARAMETERS:
*      handle - timer handle (unused).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void expireHandleModelPath(void *handle __attribute__((unused)))
{
    omcid_scheduleHandleModelPath(OMCISM_INPUT_TIMER);
}

#if defined(ENABLE_OMCI_MIB_PERSIST)
/*****************************************************************************
*  FUNCTION:  expirePersistSave
*  PURPOSE:   Timer expiration callback for MIB persistence.
*  PARAMETERS:
*      handle - timer handle (unused).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void expirePersistSave(void *handle __attribute__((unused)))
{
    (void)mibPersist_saveMibDelta();
}

/*****************************************************************************
*  FUNCTION:  omcid_schedulePersistSave
*  PURPOSE:   Schedule a debounced MIB persistence save.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This is called from the OMCI message dispatch loop after any successful
*      command that increments mibDataSync. It arms a debounce timer so that
*      rapid successive OMCI commands result in a single save operation.
*
*      This is independent of omcid_scheduleHandleModelPath() which only
*      triggers for data-path-relevant changes. MIB persistence must cover
*      ALL MIB modifications, including MEs not on the data path.
*****************************************************************************/
void omcid_schedulePersistSave(void)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsTmr_cancel(tmrHandle, expirePersistSave, NULL);
    ret = cmsTmr_set(tmrHandle, expirePersistSave, NULL,
      OMCID_PERSIST_SAVE_TIMER, "omci_persist_save");
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("cmsTmr_set(persist) failed, ret=%d", ret);
    }
}
#endif /* ENABLE_OMCI_MIB_PERSIST */

/*****************************************************************************
*  FUNCTION:  omcid_isExitInProgress
*  PURPOSE:   Check whether omcid termination is in progress.
*  PARAMETERS:
*      None.
*  RETURNS:
*      TRUE if omcid is exiting, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omcid_isExitInProgress(void)
{
    return ((getOmcidExitFlag() != 0) ? TRUE : FALSE);
}

/*****************************************************************************
*  FUNCTION:  omcid_scheduleHandleModelPath
*  PURPOSE:   State machine to schedule and manage OMCI MIB model path
*             handling. Defers osapi_handleModelPath() execution to reduce
*             processing overhead.
*  PARAMETERS:
*      input - the source of the ONU model path handling state machine.
*        input = OMCISM_INPUT_MIBRESET: Reset the state. OMCI MIB Reset
*        operation does not need to invoke osapi_handleModelPath(), because
*        the configuration cleanup is done as part of the MIB Reset handling.
*        not in osapi_handleModelPath().
*        input = OMCISM_INPUT_TIMER: Call osapi_handleModelPath() to parse
*        the OMCI MIB and configure services. When the ONU receives numerous
*        OMCI messages at intervals shorter than OMCID_HANDLE_MODELPATH_TIMER,
*        the state machine ensures osapi_handleModelPath() is executed only
*        after the last OMCI message is received.
*        input = OMCISM_INPUT_CSD: OMCI Create/Set/Delete operations do not
*        directly invoke osapi_handleModelPath(). Start a timer instead.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcid_scheduleHandleModelPath(OmciStateInput input)
{
    omciLog_debug("input=%d, modelState=%d, mibDataSync=%u, modelDataSync=%u",
      input, getOmcidModelState(), getOmcidMibDataSync(),
      getOmcidModelDataSync());

    switch (input)
    {
        case OMCISM_INPUT_MIBRESET:
        {
            cmsTmr_cancel(tmrHandle, expireHandleModelPath, NULL);
            setOmcidModelState(OMCI_MODEL_STATE_IDLE);
            setOmcidModelDataSync(0);

#if defined (ENABLE_OMCI_MIB_PERSIST)
            /* Cancel pending persist save and clear all persist state. */
            cmsTmr_cancel(tmrHandle, expirePersistSave, NULL);
            mibPersist_clearSavedMib();
            mibPersist_clearTrackTree();
            mibPersist_clearDirty();
            omciLog_notice("MIB reset: persist files and track tree cleared");
#endif /* ENABLE_OMCI_MIB_PERSIST */

            break;
        }
        case OMCISM_INPUT_TIMER:
        {
            if (getOmcidModelState() == OMCI_MODEL_STATE_CHANGE)
            {
                CmsTimestamp startTms, endTms;
                UINT32 deltaMs = 0;

                /* Reset per-message performance accumulator. */
                osapi_perfReset();

                cmsTms_get(&startTms);
                osapi_handleModelPath();
                cmsTms_get(&endTms);

                /* Assess the performance of osapi_handleModelPath(). */
                deltaMs = cmsTms_deltaInMilliSeconds(&endTms, &startTms);
                if (deltaMs >= OMCID_HANDLE_MODELPATH_TIMER)
                {
                    omciLog_error("Long OMCI processing time %d ms", deltaMs);
                    osapi_perfLog();
                }

                setOmcidModelState(OMCI_MODEL_STATE_IDLE);
            }
            break;
        }
        case OMCISM_INPUT_CSD:
        {
            UINT8 mibDataSync = getOmcidMibDataSync();
            CmsRet ret = CMSRET_SUCCESS;

            if (getOmcidModelDataSync() != mibDataSync)
            {
                cmsTmr_cancel(tmrHandle, expireHandleModelPath, NULL);
                ret = cmsTmr_set(tmrHandle, expireHandleModelPath, NULL,
                  OMCID_HANDLE_MODELPATH_TIMER, "omci_handle_model");
                if (ret != CMSRET_SUCCESS)
                {
                    omciLog_error("cmsTmr_set() failed, ret=%d", ret);
                    /*
                     * Do not update modelDataSync or modelState. Leaving
                     * them unchanged guarantees the next CSD event will
                     * re-enter this block and retry scheduling.
                     */
                }
                else
                {
                    setOmcidModelDataSync(mibDataSync);
                    setOmcidModelState(OMCI_MODEL_STATE_CHANGE);
                }
            }
            break;
        }
        default:
        {
            omciLog_error("Invalid input parameter %d", input);
            break;
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omciMsgHandler
*  PURPOSE:   Receive OMCI packets or replay OMCI message capture file.
*  PARAMETERS:
*      None.
*  RETURNS:
*      < 0 - failure. 0 - successful operation.
*  NOTES:
*      None.
*****************************************************************************/
static int omciMsgHandler(void)
{
    int len;
    int rv = 0;
    omciPacket *rxBufP = getOmcidRxBuf();

    /* Replay capture. */
    if (omciCaptureIsReplaying())
    {
        omci_capture_get_msg_to_replay(rxBufP);

        /*
         * omci_capture_get_msg_to_replay() uses errno == EBADMSG to signal
         * three conditions: malformed capture record, non-REQ packet,
         * or end of replay file. Check before OMCI_PACKET_SIZE because
         * rxBufP may not be populated on error.
         */
        if (errno == EBADMSG)
        {
            return 0;
        }

        /* OMCI message total size: OMCI_PACKET_SIZE. */
        len = (int)OMCI_PACKET_SIZE(rxBufP);
    }
    else
    {
        len = gpon_omci_api_receive(rxBufP, (int)sizeof(omciPacket));
        if (len <= 0)
        {
            omciLog_error("gpon_omci_api_receive() failed, len=%d", len);
            return -1;
        }

        /*
         * No errno == EBADMSG check here: the PON MAC driver discards
         * MIC/CRC-failed packets and never sets EBADMSG.
         */
    }

    /* Handle the OMCI message from the OLT. */
    rv = omci_msg_handler(rxBufP, len);

    return rv;
}

/*****************************************************************************
*  FUNCTION:  omcidStack
*  PURPOSE:   OMCI process main loop.
*  PARAMETERS:
*      None.
*  RETURNS:
*      < 0 - fatal error. Otherwise never returns.
*  NOTES:
*      None.
*****************************************************************************/
static int omcidStack(void)
{
    int rv = 0;
    SINT32 omciFd = 0;
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    SINT32 cmsMsgFd = 0;
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
#if defined (BUILD_BCMIPC)
    SINT32 ipcMsgFd = 0;
    SINT32 imMsgFd = 0;
#endif /* BUILD_BCMIPC */
    SINT32 maxFd = 0;
    fd_set readFdsMaster, readFds;
    struct timeval tm;
    UINT32 nextEventMs = 0;  /* Number of milli-seconds until next event. */

    /* Get the OMCI handle. */
    gpon_omci_api_get_handle(&omciFd);
    if ((omciFd < 0) || (omciFd >= FD_SETSIZE))
    {
        omciLog_error("gpon_omci_api_get_handle() failed, fd=%d", omciFd);
        return -1;
    }

    /* Set up all the fd stuff for select. */
    FD_ZERO(&readFdsMaster);
    FD_SET(omciFd, &readFdsMaster);
    maxFd = omciFd;

#if defined (BUILD_BCMIPC)
    /* Get the IPC messaging handle. */
    ipcMsgFd = omcid_get_queue_fd();
    imMsgFd = omcid_get_im_queue_fd();

    if ((ipcMsgFd < 0) || (ipcMsgFd >= FD_SETSIZE) ||
      (imMsgFd < 0) || (imMsgFd >= FD_SETSIZE))
    {
        omciLog_error("Invalid IPC/IM queue fd: ipcMsgFd=%d, imMsgFd=%d",
          ipcMsgFd, imMsgFd);
        return -1;
    }

    FD_SET(ipcMsgFd, &readFdsMaster);
    FD_SET(imMsgFd, &readFdsMaster);
    maxFd = (maxFd > ipcMsgFd)? maxFd : ipcMsgFd;
    maxFd = (maxFd > imMsgFd)? maxFd : imMsgFd;
#endif /* BUILD_BCMIPC */

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    /* Get the CMS messaging handle. */
    if ((cmsMsg_getEventHandle(msgHandle, &cmsMsgFd) != CMSRET_SUCCESS) ||
      (cmsMsgFd < 0) || (cmsMsgFd >= FD_SETSIZE))
    {
        omciLog_error("cmsMsg_getEventHandle() failed, fd=%d", cmsMsgFd);
        return -1;
    }

    FD_SET(cmsMsgFd, &readFdsMaster);
    maxFd = (maxFd > cmsMsgFd) ? maxFd : cmsMsgFd;
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

    while (1)
    {
        /*
        * Set our select timeout based on time to next event
        * in our timer handle.
        */
        if (getOmcidExitFlag() != 0)
        {
            omciPrintf("omcid exiting...\n");
            rv = -3;
            break;
        }

        (void)cmsTmr_getTimeToNextEvent(tmrHandle, &nextEventMs);
        optimizeSelectTimeout(&tm, nextEventMs);

        /* Disable the select timeout if we are doing replay. */
        if (omciCaptureIsReplaying())
        {
            tm.tv_sec = 0;
            tm.tv_usec = 0;
        }

        readFds = readFdsMaster;

        rv = select(maxFd + 1, &readFds, NULL, NULL, &tm);
        if (rv < 0)
        {
            if (errno == EINTR)
            {
                rv = 0;
                continue;
            }

            omciLog_error("select() failed, errno=%d (%s); exiting main loop",
              errno, strerror(errno));
            rv = -1;
            break;
        }

        /*
         * Service all timer events that are due (there may be no events due
         * if we woke up from select because of activity on the fds).
         */
        cmsTmr_executeExpiredEvents(tmrHandle);

        if (FD_ISSET(omciFd, &readFds) || omciCaptureIsReplaying())
        {
           /* Handle received OMCI packets or replaying a capture file. */
            rv = omciMsgHandler();
        }
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
        if (FD_ISSET(cmsMsgFd, &readFds))
        {
           /* Handle received CMS messages. */
            rv = omcid_cmsmsgHandler();
            if (rv < -2)
            {
                /* In case of fatal error. */
                break;
            }
        }
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
#if defined (BUILD_BCMIPC)
        if (FD_ISSET(imMsgFd, &readFds))
        {
           /* Handle received inter-thread(internal) messages. */
            rv = omcid_im_msg_handler();
        }
        if (FD_ISSET(ipcMsgFd, &readFds))
        {
           /* Handle received inter-process messages. */
            rv = omcid_ipc_msg_handler();
        }

#endif /* BUILD_BCMIPC */
    }

    omciPrintf("\n%s: EXITING (%d)\n\n", __FUNCTION__, rv);

    return rv;
}

/*****************************************************************************
*  FUNCTION:  omcidMonitor
*  PURPOSE:   Debug function to read received OMCI messages.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcidMonitor(void)
{
    int count = 1;
    int size;
    omciPacket *rxBufP = getOmcidRxBuf();

    omciPrintf("\nStarting OMCI Monitor...\n");

    while (1)
    {
        omciPrintf("\n%s: Waiting for OMCI packet...\n", __FUNCTION__);

        /* gpon_omci_api_receive blocks if no packets are available */
        size = gpon_omci_api_receive(rxBufP, OMCI_PACKET_A_SIZE);
        if ((size <= 0) || (size > OMCI_PACKET_A_SIZE))
        {
            omciLog_error("Invalid OMCI packet size: %d", size);
            break;
        }

        omciPrintf("\n%s: New OMCI packet:\n", __FUNCTION__);
        OMCID_DUMP_PACKET(rxBufP, size);

        omciPrintf("%s: Total OMCI packets = %d\n", __FUNCTION__, count++);
    }
}

/*****************************************************************************
*  FUNCTION:  createTestPacket
*  PURPOSE:   Debug function to create an OMCI message.
*  PARAMETERS:
*      pPacket - pointer to OMCI packet buffer.
*      seed - packet content seed.
*      size - packet size.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void createTestPacket(omciPacket *pPacket, int seed, int size)
{
    int i;
    unsigned char *pBuf = (unsigned char *)pPacket;

    for (i = 0; i < size; i++)
    {
        *pBuf++ = (unsigned char)(seed + i);
    }
}

/*****************************************************************************
*  FUNCTION:  sendTestPacket
*  PURPOSE:   Debug function to send a test OMCI packet.
*  PARAMETERS:
*      arg - argument array with num_of_packets and msgType information.
*  RETURNS:
*      < 0 - failure. 0 - successful operation.
*  NOTES:
*      None.
*****************************************************************************/
static int sendTestPacket(int *arg)
{
    int num_of_packets = arg[0];
    int msgType = arg[1];
    int size;
    int count = 0;
    omciPacket txBuffer = {0};
    omciPacket *p = &txBuffer;

    while (num_of_packets--)
    {
        omciLog_notice("Transmitting OMCI packet %d...", count);

        createTestPacket(&txBuffer, count, OMCI_PACKET_A_SIZE);

        p->tcId[0] = 0;
        p->tcId[1] = 0;
        p->msgType = 0x40 | msgType; /* ack request */
        p->devId   = OMCI_PACKET_DEV_ID_A;

        count++;

        size = gpon_omci_api_transmit(&txBuffer, OMCI_PACKET_A_SIZE);
        if ((size == -1) && (errno == ENOLINK))
        {
            /* Return success: the OMCI Port has been deleted */
            omciLog_notice("OMCI Port has been deleted, continue");
        }
        else if (size != OMCI_PACKET_A_SIZE)
        {
            omciLog_error("Failed to transmit packet (%d)", size);
            return -1;
        }
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  omcid_setLogLevel
*  PURPOSE:   Helper function to set logging level.
*  PARAMETERS:
*      logLevel - logging level.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcid_setLogLevel(UINT8 logLevel)
{
    BcmuLogLevel omciLogLevel = BCMULOG_LEVEL_ERR;

    if (logLevel == 0)
    {
        omciLogLevel = BCMULOG_LEVEL_ERR;
    }
    else if (logLevel == 1)
    {
        omciLogLevel = BCMULOG_LEVEL_NOTICE;
    }
    else
    {
        omciLogLevel = BCMULOG_LEVEL_DEBUG;
    }

    /* Save log level. */
    setOmcidLogLevel(omciLogLevel);

    omciLog_setLevel(omciLogLevel);

    omciPrintf("omcid: set loglevel to %u\n", omciLogLevel);
}

/*****************************************************************************
*  FUNCTION:  getNumericArg
*  PURPOSE:   Helper function to parse command line arguments.
*  PARAMETERS:
*      argc - number of command line arguments.
*      argv - array of command line argument strings.
*      arg - parsed numeric argument array.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static int getNumericArg(int *argc, char ***argv, int *arg)
{
    if (--(*argc))
    {
        (*argv)++;
        errno = 0;
        *arg = strtol(**argv, NULL, 0);
        if (errno != 0)
        {
            omciLog_notice("%s: %d", strerror(errno), *arg);
            return -1;
        }

        return 0;
    }

    omciLog_error("Missing argument");
    return -1;
}

/*****************************************************************************
*  FUNCTION:  getCmdArgs
*  PURPOSE:   Helper function to parse command line arguments.
*  PARAMETERS:
*      argc - number of command line arguments.
*      argv - array of command line argument strings.
*      arg - parsed numeric argument array.
*      count - number of arguments.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static int getCmdArgs(int *argc, char ***argv, int *arg, int count)
{
    int i;
    int rv = 0;

    if (count > COMMAND_ARG_MAX)
    {
        omciLog_error("Internal Error");
        return -1;
    }

    for (i = 0; (rv == 0) && (i < count); i++)
    {
        rv = getNumericArg(argc, argv, &arg[i]);
    }

    return rv;
}

/*****************************************************************************
*  FUNCTION:  omcidInitStartOmciPmThread
*  PURPOSE:   To start OMCI PM thread.
*  PARAMETERS:
*      None.
*  RETURNS:
*      0 on success, -1 on failure.
*  NOTES:
*      This function is blocked until the PM thread completes initialization.
*****************************************************************************/
static int omcidInitStartOmciPmThread(void)
{
    struct sched_param omcipmtSched = {0};
    pthread_t omcipmt;
    pthread_attr_t omcipmtAttr = {0};
    int rc;

    rc = pthread_attr_init(&omcipmtAttr);
    if (rc != 0)
    {
        omciLog_error("pthread_attr_init() failed, rc=%d", rc);
        return -1;
    }

    /* sched_priority remains to be 0 for default SCHED_OTHER. */
    omcipmtSched.sched_priority = 0;
    rc = pthread_attr_setschedparam(&omcipmtAttr, &omcipmtSched);
    if (rc != 0)
    {
        omciLog_error("pthread_attr_setschedparam() failed, rc=%d", rc);
        (void)pthread_attr_destroy(&omcipmtAttr);
        return -1;
    }

    rc = pthread_attr_setdetachstate(&omcipmtAttr, PTHREAD_CREATE_DETACHED);
    if (rc != 0)
    {
        omciLog_error("pthread_attr_setdetachstate() failed, rc=%d", rc);
        (void)pthread_attr_destroy(&omcipmtAttr);
        return -1;
    }

    /* Create omcipmt thread. */
    rc = pthread_create(&omcipmt, &omcipmtAttr, (void*)&omcipm_stack, NULL);
    (void)pthread_attr_destroy(&omcipmtAttr);
    if (rc != 0)
    {
        omciLog_error("pthread_create(omcipm_stack) failed, rc=%d", rc);
        return -1;
    }

    omcipm_wait_up();
    return 0;
}

/*****************************************************************************
*  FUNCTION:  omcidInitSetupSignalHandlers
*  PURPOSE:   Setup signal handlers for OMCI process.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      Do not use signal(SIGCHLD) with wait signal handler to collect child
*      client that may run indefinitely, omcid may get blocked if wait() is
*      used here. The module that creates a child process is responsible
*      for collecting that child process.
*      The self-pipe trick, despite its advantages, is not suitable for
*      dumpBackTrace(), catchTermination(), or catchException(). These
*      functions must remain operational even when omcid is not returning
*      to its main loop.
*****************************************************************************/
static void omcidInitSetupSignalHandlers(void)
{
    /* Ignore broken pipes. */
    (void)signal(SIGINT, SIG_IGN);
    (void)signal(SIGPIPE, SIG_IGN);
    (void)signal(SIGTERM, catchTermination);

    /* Catch exceptions. */
    (void)signal(SIGABRT, catchException);
    (void)signal(SIGSEGV, catchException);
    (void)signal(SIGBUS, catchException);

    /* Dump backtrace and continue. */
    (void)signal(SIGUSR1, dumpBackTrace);
}

/*****************************************************************************
*  FUNCTION:  omcidInitSetupConsole
*  PURPOSE:   Setup console redirection for OpenWRT systems.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      On OpenWRT builds, stdout and stderr are not connected to /dev/console.
*      Reconnect them so commands like 'omci debug --dump 2' and
*      'omci debug --info 0' from omcicli will come out on console.
*****************************************************************************/
static void omcidInitSetupConsole(void)
{
    if (bcmUtl_isOpenwrtSystem())
    {
        int consoleFd;

        consoleFd = open("/dev/console", O_RDWR);
        if (consoleFd != -1)
        {
            /*
             * consoleFd was successfully opened. Assign it to stdout (fd 1)
             * and stderr (fd 2). (If those fds were previously open, dup2
             * closes them.) Only store consoleFd when both dup2 calls succeed;
             * on failure close it so the fd is not leaked.
             * stdout for printf; stderr for bcmuLog_error, notice, debug.
             */
            if (dup2(consoleFd, STDOUT_FILENO) == -1 ||
              dup2(consoleFd, STDERR_FILENO) == -1)
            {
                omciPrintf("dup2(/dev/console) failed, errno=%d\n", errno);
                close(consoleFd);
            }
            else
            {
                setOmcidConsoleFd(consoleFd);
            }
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omcidInitSetupFrameworks
*  PURPOSE:   Initialize IPC and CMS/BDK frameworks.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CMSRET_SUCCESS on success, error code on failure.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet omcidInitSetupFrameworks(void)
{
    int rc;
    CmsRet ret = CMSRET_SUCCESS;

    /* Initialize file folders. If folders do not exist then create. */
    rc = mkdir(OMCI_DATA_DIR, 0777);
    if ((rc < 0) && (errno != EEXIST))
    {
        omciLog_error("mkdir(%s) failed, rc=%d, errno=%d",
          OMCI_DATA_DIR, rc, errno);
        return CMSRET_OPEN_FILE_ERROR;
    }

    rc = mkdir(OMCI_VAR_DIR, 0777);
    if ((rc < 0) && (errno != EEXIST))
    {
        omciLog_error("mkdir(%s) failed, rc=%d, errno=%d",
          OMCI_VAR_DIR, rc, errno);
        return CMSRET_OPEN_FILE_ERROR;
    }

#if defined (BUILD_BCMIPC)
    /* Initialize the IPC framework. */
    if (omcid_ipc_init() != 0)
    {
        omciLog_error("omcid_ipc_init() failed");
        return CMSRET_INTERNAL_ERROR;
    }
    if (omcid_im_init() != 0)
    {
        omciLog_error("omcid_im_init() failed");
        return CMSRET_INTERNAL_ERROR;
    }
#endif /* BUILD_BCMIPC */

    omciLog_setHdrMask(BCMULOG_DEFAULT_HDRMASK);

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    /* Initialize the CMS/BDK framework. */
    ret = omcid_initCmsBdk(&cmsBdKContext);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omcid_initCmsBdk() failed (%d), exit.", ret);
        return ret;
    }
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

    /* Initialize timer framework. */
    ret = cmsTmr_init(&tmrHandle);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("cmsTmr_init failed, ret=%d", ret);
        return ret;
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omcidInitSetupOmciStack
*  PURPOSE:   Initialize OMCI SDK and related components.
*  PARAMETERS:
*      omcidCfgP - pointer to configuration structure to be filled.
*  RETURNS:
*      CMSRET_SUCCESS on success, error code on failure.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet omcidInitSetupOmciStack(ProtoHandlerCfg *omcidCfgP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /*
     * Generate the crc32 table, used by both MIB persistence
     * and OMCI message.
     */
    omciUtl_initCrc32Table();

    /* Initialize OMCI SDK. */
    ret = osapi_initSdk(omcidCfgP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("osapi_initSdk() failed, ret=%d", ret);
        return ret;
    }

#if defined (ENABLE_OMCI_MIB_PERSIST)
    /* Initialize MIB persistence module. */
    ret = (CmsRet)mibPersist_init();
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("mibPersist_init() failed, ret=%d", ret);
        goto cleanup_persist;
    }
#endif /* ENABLE_OMCI_MIB_PERSIST */

    /* Initialize default OMCI MIB. */
    ret = omcidHelper_mibDataReset();
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omcidHelper_mibDataReset() failed, ret=%d", ret);
        goto cleanup_persist;
    }

    /* Initialize OMCI message handler. */
    ret = omci_msg_init(omcidCfgP->omccVersion);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omci_msg_init() failed, ret=%d", ret);
        goto cleanup_persist;
    }

    /* Initialize OMCI capture functionality. */
    omci_capture_init();

    /* Register ME callbacks. */
    omcidHelper_registerMeCallback();

    return CMSRET_SUCCESS;

cleanup_persist:
#if defined (ENABLE_OMCI_MIB_PERSIST)
    mibPersist_cleanup();
#endif /* ENABLE_OMCI_MIB_PERSIST */

    osapi_terminateSdk();
    mibWrapper_cleanUpMib();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcidInitFinalizeStartup
*  PURPOSE:   Complete the OMCI initialization and start services.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CMSRET_SUCCESS on success, error code on failure.
*  NOTES:
*      Initialization sequence:
*      - omcidHelper_startPonDrv() will trigger the ranging process if the
*        ONU is connected with the OLT. It should be called after the OMCI
*        initialization (including PM thread) is completed.
*      - MIB restoration must be performed after omcidHelper_startPonDrv().
*      - The OMCI API initialization (gpon_omci_api_init) should be called
*        after MIB restoration is complete, to prevent race conditions with
*        OLT MIB synchronization.
*      - The omcipm timers may trigger the generation of OMCI notifications.
*        It should be started after the ONU is ready for the OMCI message
*        exchanges.
*****************************************************************************/
static CmsRet omcidInitFinalizeStartup(void)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Display version information. */
    omciPrintf("\nBroadcom OMCI Stack v%s (%s, %s)\n", OMCISDK_VERSION,
        __DATE__, __TIME__);

    /* Start PON driver. */
    ret = omcidHelper_startPonDrv();
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omcidHelper_startPonDrv() failed, ret=%d", ret);
        return ret;
    }

#if defined (ENABLE_OMCI_MIB_PERSIST)
    /* Restore persisted MIB delta if available. */
    (void)mibPersist_restoreMibDelta();

    /*
     * Update omcidCfg.mibDataSync with the restored value.
     * The mibDataSync may have been set by mibPersist_restoreMibDelta()
     * during omcidInitSetupOmciStack(), so we need to update omcidCfg
     * to reflect the restored value before calling setOmcidCtrlData().
     */
    {
        OmcidCtrl_t *omcidCtrlP = getOmcidCtrl();
        omcidCtrlP->mibDataSync = getOmcidMibDataSync();
    }

#endif /* ENABLE_OMCI_MIB_PERSIST */

    /* Initialize the OMCI API. Ready to Rx/Tx OMCI messages. */
    {
        SINT32 rv = gpon_omci_api_init(OMCI_ACCESS_TYPE_BLOCKING);
        if (rv != 0)
        {
            omciLog_error("gpon_omci_api_init() failed (%d)", rv);
            return CMSRET_INTERNAL_ERROR;
        }
    }

#ifdef BUILD_BCMIPC
    /* Send synchronization time to PM thread (full reset on startup). */
    omcipm_send_sync_time(FALSE, 0);
#endif /* BUILD_BCMIPC */

    /* Check and dump timer events for debugging. */
    if (cmsTmr_getNumberOfEvents(tmrHandle) > 0)
    {
        cmsTmr_dumpEvents(tmrHandle);
    }

    omcidHelper_init();

#ifdef ENABLE_OMCID_VPD
    initSanityCheck();
#endif /* ENABLE_OMCID_VPD */

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omcidInit
*  PURPOSE:   OMCI process initialization.
*  PARAMETERS:
*      None.
*  RETURNS:
*      < 0 if failed.
*  NOTES:
*      This function orchestrates the complete OMCI initialization process
*      by calling specialized initialization functions in the correct order.
*****************************************************************************/
static int omcidInit(void)
{
    ProtoHandlerCfg omcidCfg = {0};
    OmcidCtrl_t *omcidCtrlP = getOmcidCtrl();
    int pmRc = 0;
    CmsRet ret = CMSRET_SUCCESS;

    /* Setup signal handlers. */
    omcidInitSetupSignalHandlers();

    /* Setup console redirection. */
    omcidInitSetupConsole();

    /* Initialize frameworks (IPC, CMS/BDK, timers). */
    ret = omcidInitSetupFrameworks();
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omcidInitSetupFrameworks() failed, ret=%d", ret);
        return -1;
    }

    /* Initialize OMCI stack components. */
    ret = omcidInitSetupOmciStack(&omcidCfg);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omcidInitSetupOmciStack() failed, ret=%d", ret);
        omcidExitCleanupFrameworks();
        return -1;
    }

    /* Create and start OMCI PM thread. */
    pmRc = omcidInitStartOmciPmThread();
    if (pmRc != 0)
    {
        omciLog_error("omcidInitStartOmciPmThread() failed");
        omcidExitCleanupOmciStack();
        omcidExitCleanupFrameworks();
        return -1;
    }

    /* Set the OMCID control data. */
    setOmcidCtrlData(omcidCfg, omcidCtrlP);

    /* Finalize startup and start services. */
    ret = omcidInitFinalizeStartup();
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omcidInitFinalizeStartup() failed, ret=%d", ret);
        omcidExitStopOmciPmThread();
        omcidExitCleanupOmciStack();
        omcidExitCleanupFrameworks();
        return -1;
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  omcidExitStopServices
*  PURPOSE:   Stop OMCI services and PON driver.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This is the reverse of omcidInitFinalizeStartup().
*****************************************************************************/
static void omcidExitStopServices(void)
{
    omcidHelper_exit();
    gpon_omci_api_exit();
}

/*****************************************************************************
*  FUNCTION:  omcidExitStopOmciPmThread
*  PURPOSE:   Stop OMCI PM thread.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This is the reverse of omcidInitStartOmciPmThread().
*****************************************************************************/
static void omcidExitStopOmciPmThread(void)
{
    /* Stop OMCI PM thread. */
    int rc = omcipm_send_exitReq();

    if (rc < 0)
    {
        /*
         * PM thread did not ack exit (e.g. IPC timeout). It may still be
         * running and touching shared MDM/SDK state, so tearing that state
         * down next is unsafe. At minimum this must be surfaced.
         */
        omciLog_error("omcipm_send_exitReq() failed (%d), PM thread may "
          "still be running during teardown", rc);
    }
}

/*****************************************************************************
*  FUNCTION:  omcidExitCleanupOmciStack
*  PURPOSE:   Cleanup OMCI SDK and related components.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This is the reverse of omcidInitSetupOmciStack().
*****************************************************************************/
static void omcidExitCleanupOmciStack(void)
{
#if defined (ENABLE_OMCI_MIB_PERSIST)
    /* Clean up MIB persistence module. */
    mibPersist_cleanup();
#endif /* ENABLE_OMCI_MIB_PERSIST */

    if (!bcmUtl_isShutdownInProgress())
    {
        /*
         * Normal termination (explicit kill, daemon restart, etc.) -
         * perform full MIB reset to cleanly uninitialize hardware state.
         */
        omcidHelper_mibDataReset();
    }
    else
    {
        /*
         * System reboot/shutdown in progress. Drivers (RDPA, PLOAM) may
         * already be unreachable after /bin/umount -a -l detaches /dev, and
         * all hardware state will be reset on the next boot regardless.
         * Skip the MIB reset to avoid the cascade of OMCIDB delete-handler
         * errors seen when omcid is still alive but kernel modules are
         * torn down.
         */
        omciPrintf("System shutdown in progress, skipping MIB data reset");
    }

    osapi_terminateSdk();
    mibWrapper_cleanUpMib();
}

/*****************************************************************************
*  FUNCTION:  omcidExitCleanupFrameworks
*  PURPOSE:   Cleanup CMS/BDK frameworks.
*             IPC cleanup is handled automatically when the process exits.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This is the reverse of omcidInitSetupFrameworks().
*****************************************************************************/
static void omcidExitCleanupFrameworks(void)
{
    cmsTmr_cleanup(&tmrHandle);

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    omcid_cleanupCmsBdk();
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
}

/*****************************************************************************
*  FUNCTION:  omcidExitCleanupConsole
*  PURPOSE:   Cleanup console redirection.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This is the reverse of omcidInitSetupConsole().
*****************************************************************************/
static void omcidExitCleanupConsole(void)
{
    closeOmcidConsoleFd();
}

/*****************************************************************************
*  FUNCTION:  omcidExit
*  PURPOSE:   Clean up functions when OMCID exits.
*             This function should always be invoked in the main omcid context,
*             i.e., not from a signal handler or an external process.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This function orchestrates the complete OMCI cleanup process
*      by calling specialized cleanup functions in the correct order.
*      Signal handlers are automatically reset on process exit.
*****************************************************************************/
static void omcidExit(void)
{
    /* Stop services. */
    omcidExitStopServices();

    /* Stop OMCI PM thread. */
    omcidExitStopOmciPmThread();

    /* Cleanup OMCI stack components. */
    omcidExitCleanupOmciStack();

    /* Cleanup frameworks. */
    omcidExitCleanupFrameworks();

    /* Close console redirection. */
    omcidExitCleanupConsole();

    omciPrintf("omcidExit()\n");
}

/*****************************************************************************
*  FUNCTION:  catchTermination
*  PURPOSE:   Signal handler for TERM.
*  PARAMETERS:
*      sig - signal number.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void catchTermination(int sig __attribute__((unused)))
{
    fprintf(stderr, "omcid signal handler: %d\n", sig);

    if (getOmcidExitFlag() != 0)
    {
        fprintf(stderr, "omcid termination already in progress\n");
        return;
    }

    setOmcidExitFlag(1);
}

#ifdef ENABLE_OMCID_VPD

/*****************************************************************************
*  FUNCTION:  keepAliveTmrFunc
*  PURPOSE:   OMCID timer callback function.
*  PARAMETERS:
*      data - pointer to the callback context data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void keepAliveTmrFunc(void *handle __attribute__((unused)))
{
    /* Restart the periodic keep alive timer. */
    CmsRet ret = cmsTmr_set(tmrHandle, keepAliveTmrFunc, NULL,
      OMCID_KEEP_ALIVE_TIMER, "omcid_keep_alive");
    alarm(OMCID_SANITY_FAIL_TIME);

    if (ret != CMSRET_SUCCESS)
    {
        /*
         * Timer re-arm failed. Suppress the alarm so a timer infrastructure
         * issue does not cause a false-positive watchdog abort on an otherwise
         * healthy daemon.
         */
        alarm(0);
        omciLog_error("cmsTmr_set() failed (%d), VPD watchdog disabled", ret);
    }

    /* Update the VPD log and flush. */
    omcidHelper_updateVpdLog(TRUE);
}

/*****************************************************************************
*  FUNCTION:  catchAlarm
*  PURPOSE:   Signal handler for ALARM.
*  PARAMETERS:
*      sig - signal number.
*  RETURNS:
*      None.
*  NOTES:
*      The following is a brief description of the OMCID deadlock detection
*      approach:
*      - OMCID wakes up every OMCID_KEEP_ALIVE_TIMER (10s), and calls
*        alarm(OMCID_SANITY_FAIL_TIME) (60s).
*      - In case OMCID stops calling alarm(), catchAlarm() will be triggered
*        in 60s.
*      - For debugging purpose, user may run the following commands.
*        A coredump will be generated when OMCID aborts.
*
*        # ulimit -c unlimited
*        # echo "/data/core.%e.%p" > /proc/sys/kernel/core_pattern
*****************************************************************************/
static void catchAlarm(int sig __attribute__((unused)))
{
    omciLog_error("omcid signal handler: %d. Sanity check failed, abort", sig);

    /* In abort case, do not call omcidExit() to clean up. */
    abort();
}

#endif /* ENABLE_OMCID_VPD */

/*****************************************************************************
*  FUNCTION:  main
*  PURPOSE:   OMCID process main entry function.
*  PARAMETERS:
*      argc - number of command line arguments.
*      argv - array of command line argument strings.
*  RETURNS:
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int main(int argc, char **argv)
{
    int rv = 0;
    int arg[COMMAND_ARG_MAX] = {0};
    UINT32 commandCount = 0;

    /* Only start omcid when gpon link is active. */
    if (omcidHelper_isGponLinkActive() == FALSE)
    {
        omciPrintf("omcid can only be started when xPON link is active, exit");
        return -1;
    }

    initOmcidCtrlData(getOmcidCtrl());

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    /* Initialize CMS logging. */
    cmsLog_init(cmsBdKContext.entityId);
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

    omciLog_debug("initializing %s...", *argv);

    /* Parse commands. */
    argc--, argv++;
    while ((rv == 0) && (argc > 0))
    {
        if (strcmp(*argv, "start") == 0)
        {
            /* Normal OMCI start up routine. */
            rv = omcidInit();
            if (rv == 0)
            {
                commandCount++;
                rv = omcidStack();
                /* omcidExit() only called when init succeeded. */
                omcidExit();
            }
        }
        else if (strcmp(*argv, "monitor") == 0)
        {
            /* Debug function to check Rx packets. */
            commandCount++;
            omcidMonitor();
        }
        else if (strcmp(*argv, "send") == 0)
        {
            /* Debug function to send Tx packets. */
            commandCount++;
            rv = getCmdArgs(&argc, &argv, arg, 2);
            if (rv == 0)
            {
                rv = sendTestPacket(arg);
            }
        }
        else if (strcmp(*argv, "-v") == 0)
        {
            /* Change default CMS log level. */
            rv = getCmdArgs(&argc, &argv, arg, 1);
            if (rv == 0)
            {
                omcid_setLogLevel(arg[0]);
            }
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
            cmsBdKContext.useConfiguredLogLevel = FALSE;
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
        }
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
        else if (strcmp(*argv, "-m") == 0)
        {
            /* Change CMS share memory ID. */
            rv = getCmdArgs(&argc, &argv, arg, 1);
            if (rv == 0)
            {
                cmsBdKContext.shmId = (SINT32)arg[0];
                omciLog_notice("Setting shmId = %d", cmsBdKContext.shmId);
            }
        }
        else if (strcmp(*argv, "-n") == 0)
        {
            /* Change isDistributedMdm setting. */
            cmsBdKContext.isDistributedMdm = TRUE;
        }
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
        else if (strcmp(*argv, "-promisc") == 0)
        {
            commandCount++;
            setOmcidPromiscMode(1);
        }
        else
        {
            omciLog_error("Invalid command");
            omcidUsage();
            rv = -1;
        }

        if (argc > 0)
        {
            argc--, argv++;
        }
    }

    if ((rv == 0) && (commandCount == 0))
    {
        omciLog_error("missing command");
        omcidUsage();
        rv = -1;
    }

    omciLog_notice("exiting with code %d", rv);

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    /* Cleanup CMS logging. */
    cmsLog_cleanup();
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

    return (int)rv;
}
