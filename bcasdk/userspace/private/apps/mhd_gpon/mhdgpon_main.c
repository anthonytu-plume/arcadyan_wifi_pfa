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

/* MHD_GPON initialization and main loop. */


/* Include Files. */

#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <signal.h>
#include <time.h>
#include <microhttpd.h>

#include "cms_msg.h"
#include "cms_mdm.h"
#include "cms_util.h"
#include "mhdgpon.h"
#include "mhdgpon_util.h"
#include "mhdgpon_helper.h"
#include "mhdgpon_cmds.h"


/* Private Constants and Types. */

typedef struct
{
    CmsEntityId entityId;
    SINT32 shmId;
    UBOOL8 isDistributedMdm;
} CmsBdKContext;


/* Macro API definitions. */


/* Private Function Prototypes. */

static CmsRet initCmsBdk(CmsBdKContext *cxtP);
static void dummyCatcher(int sigNum);
static void ignoreSigpipe(void);


/* Private Variables. */

void *msgHandle = NULL;
static CmsBdKContext cmsBdKContext = {EID_MHD_GPON, -1, FALSE};
static MhdGponContext mhdGponContext = {-1};


/* Functions. */

static CmsRet initCmsBdk(CmsBdKContext *cxtP)
{
    const char *busName = GPON_MSG_BUS;
    CmsMsgHeader *bufP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    if (cxtP->isDistributedMdm)
    {
        ret = cmsMsg_initOnBus(cxtP->entityId, 0, busName, &msgHandle);
    }
    else
    {
        ret = cmsMsg_initWithFlags(EID_MHD_GPON, 0, &msgHandle);
    }

    if (ret != CMSRET_SUCCESS)
    {
        bcmuLog_error("msg initialization failed, ret=%d", ret);
        return ret;
    }

    ret = cmsMsg_receiveWithTimeout(msgHandle, &bufP, 100);
    if (ret == CMSRET_SUCCESS)
    {
        cmsMem_free(bufP);
    }

    return CMSRET_SUCCESS;
}

static void dummyCatcher(int sigNum __attribute__((unused)))
{
    /* Do nothing. */
}

static void ignoreSigpipe(void)
{
    struct sigaction sig;

    sig.sa_handler = &dummyCatcher;
    sigemptyset(&sig.sa_mask);
    sig.sa_flags = SA_RESTART;

    sigaction(SIGPIPE, (struct sigaction*)&sig, NULL);
}

static void usage(void)
{
    printf("usage: mhd_gpon [-m shmId] [-v num] [-p port] [-n]\n");
}

static void parseCmdLine(int argc, char **argv)
{
    int opt;
    SINT32 mhdPortNum = -1;
    SINT32 logLevelNum;
    UBOOL8 useConfiguredLogLevel = TRUE;
    BcmuLogLevel logLevel = BCMULOG_DEFAULT_LEVEL;

    while ((opt = getopt(argc, argv, "m:p:v:n")) != -1)
    {
        switch (opt)
        {
        case 'm':
            cmsBdKContext.shmId = atoi(optarg);
            break;

        case 'n':
            cmsBdKContext.isDistributedMdm = TRUE;
            break;

        case 'p':
            mhdPortNum = atoi(optarg);
            break;

        case 'r':
            mhdGpon_setWebRoot(optarg);
            break;

        case 'v':
            logLevelNum = atoi(optarg);
            if (logLevelNum == 0)
            {
               logLevel = BCMULOG_LEVEL_ERR;
            }
            else if (logLevelNum == 1)
            {
                logLevel = BCMULOG_LEVEL_NOTICE;
            }
            else
            {
                logLevel = BCMULOG_LEVEL_DEBUG;
            }
            bcmuLog_setLevel(logLevel);
            useConfiguredLogLevel = FALSE;
            break;

        default:
            usage();
            exit(-1);
        }
    }

    if (mhdPortNum < 0)
    {
        usage();
        bcmuLog_error("-p is mandatory.\n");
        exit(-1);
    }
    else
    {
        mhdGponContext.portNum = mhdPortNum;
    }

    if (useConfiguredLogLevel)
    {
        /* TODO: read saved logLevel from MDM. */
        bcmuLog_setLevel(logLevel);
    }
}

/* mhd_gpon main entry function. Never terminates. */
int main(int argc, char **argv)
{
    struct MHD_Daemon *d;
    struct timeval tv;
    struct timeval *tvp = NULL;
    fd_set rs;
    fd_set ws;
    fd_set es;
    fd_set readFdsMaster;
    SINT32 maxFd = 0;
    MHD_socket mhdSock;
    MHD_UNSIGNED_LONG_LONG mhd_timeout;
    SINT32 cmsMsgFd = 0;
    CmsRet ret = CMSRET_SUCCESS;
    int rv;

    ignoreSigpipe();

    parseCmdLine(argc, argv);

    mhdGpon_init();

    mhdGpon_initCmdHandler();

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    /* Initialize the CMS/BDK framework. */
    if ((ret = initCmsBdk(&cmsBdKContext)) != CMSRET_SUCCESS)
    {
        bcmuLog_error("initCmsBdk() failed (%d), exit.", ret);
        return -1;
    }
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

    srand((unsigned int)time(NULL));

    d = MHD_start_daemon(MHD_USE_DEBUG,
      mhdGponContext.portNum,
      NULL, NULL,
      &mhdGpon_answerToConnection, NULL,
      MHD_OPTION_CONNECTION_TIMEOUT, (unsigned int) 60 * 5,
      MHD_OPTION_NOTIFY_COMPLETED, &mhdGpon_requestCompleted,
      NULL, MHD_OPTION_END);
    if (d == NULL)
    {
        return 1;
    }

    /* Get the CMS messaging handle. */
    cmsMsg_getEventHandle(msgHandle, &cmsMsgFd);

    while (1)
    {
        mhdSock = 0;
        FD_ZERO(&rs);
        FD_ZERO(&ws);
        FD_ZERO(&es);

        if (MHD_get_fdset(d, &rs, &ws, &es, &mhdSock) != MHD_YES)
        {
            /* Fatal internal error. */
            bcmuLog_error("MHD_get_fdset() failed.");
            continue;
        }

        FD_ZERO(&readFdsMaster);
        FD_SET(cmsMsgFd, &readFdsMaster);
        FD_SET(mhdSock, &readFdsMaster);
        rs = readFdsMaster;

        maxFd = (mhdSock > cmsMsgFd) ? mhdSock : cmsMsgFd;

        if (MHD_get_timeout(d, &mhd_timeout) == MHD_YES)
        {
            tv.tv_sec = mhd_timeout / 100000;
            tv.tv_usec = (mhd_timeout % 1000) * 1000;
            tvp = &tv;
            /* Wakeup every one second to handle CMS messages. */
            if (tv.tv_sec > 1)
            {
                tv.tv_sec = 1;
            }
        }
        else
        {
            tvp = NULL;
        }

        if (-1 == select(maxFd + 1, &rs, &ws, &es, tvp))
        {
            if (EINTR != errno)
            {
                bcmuLog_error("Aborting due to error during select: %s",
                  strerror(errno));
            }
            continue;
        }

        if (FD_ISSET(cmsMsgFd, &rs))
        {
            rv = mhdGpon_cmsmsgHandler();
            /* In case of fatal error. */
            if (rv < -2)
            {
                break;
            }
        }

        MHD_run(d);
    }

    MHD_stop_daemon(d);

    return 0;
}
