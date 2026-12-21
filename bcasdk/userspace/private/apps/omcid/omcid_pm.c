/***********************************************************************
 *
 *  Copyright (c) 2014 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2014:proprietary:omcid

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
*      OMCI Performance Monitoring (PM) thread main loop.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <errno.h>
#include <pthread.h>

#include "owsvc_api.h"
#include "omci_pm_api.h"
#include "owrut_api.h"
#include "omcisdk_api.h"
#include "omcid_priv.h"


/* ---- Private Constants and Types --------------------------------------- */

#define OMCI_PM_REQUEST_TIMEOUT (2 * MSECS_IN_SEC)
#define OMCI_PM_CALIBRATE_CYCLE  120


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Public Variables -------------------------------------------------- */

void *pmTmrHandle = NULL; /* Should be used in omcipm thread only. */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omcipm_init
*  PURPOSE:   Initialize PM internal data.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet omcipm_init(void)
{
    OmciPmInitCtrl pmInitCtrl = {0};
    CmsRet ret = CMSRET_SUCCESS;

    osapi_getOnuInvData(&pmInitCtrl.onuInvData);

    pmInitCtrl.traceCb = omciTrace;
    pmInitCtrl.sendOmciAlarmCb = omci_msg_send_alarm;
    pmInitCtrl.sendOmciAvcCb = omci_msg_send_avc;
    pmInitCtrl.sendOmciTestResultCb = omci_msg_send_testResult;
    pmInitCtrl.sendSimpleIpcCb = omcipm_send_simple_ipc;
    pmInitCtrl.setArcByOidMeIdCb = osapi_setArcByOidMeId;
    pmInitCtrl.setGemEncryptionStateCb = osapi_setGemEncryptionState;
    pmInitCtrl.updateOmciObjStatusCb = osapi_updateOmciObjStatus;
    pmInitCtrl.getOmciObjCb = osapi_getOmciObj;
    pmInitCtrl.getPhyPortIndexFromMeIdCb = osapi_getPhyPortIndexFromMeId;

    pmapi_init(&pmInitCtrl);

    ret = pmapi_alarm_init();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcipm_stack
*  PURPOSE:   OMCI PM thread main loopi, it handles performance monitoring
*             data collection, timer events, inter-process communication,
*             and periodic calibration of timing accuracy.
*  PARAMETERS:
*      pData - Thread parameter (unused).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcipm_stack(void *pData __attribute__((unused)))
{
    SINT32 commFd = 0;
    fd_set readFdsMaster, readFds;
#ifdef BUILD_BCMIPC
    SINT32 imMsgFd = 0;
    int rv;
#endif /* BUILD_BCMIPC */
    struct timeval tm;
    UINT32 nextEventMs = SCHED_LAG_TIME;  /* Number of ms until next event. */
    UINT32 calibrateCount = 0;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_debug("pData=%p", pData);

    /* Set up all the fd stuff for select. */
    FD_ZERO(&readFdsMaster);

#ifdef BUILD_BCMIPC
    if ((ret = omcipm_im_init()) != 0)
    {
        omciLog_error("omcipm_im_init() failed, ret=%d", ret);
        pthread_exit(0);
    }

    imMsgFd = omcipm_get_im_queue_fd();
    if ((imMsgFd < 0) || (imMsgFd >= FD_SETSIZE))
    {
        omciLog_error("Invalid PM internal queue fd: %d", imMsgFd);
        pthread_exit(0);
    }

    FD_SET(imMsgFd, &readFdsMaster);
    commFd = imMsgFd;
#endif /* BUILD_BCMIPC */

    /* Initialize timer events. */
    if ((ret = cmsTmr_init(&pmTmrHandle)) != CMSRET_SUCCESS)
    {
        omciLog_error("cmsTmr_init() failed, ret=%d", ret);
        pthread_exit(0); /* exit */
    }

    if (cmsTmr_getNumberOfEvents(pmTmrHandle) > 0)
    {
        cmsTmr_dumpEvents(pmTmrHandle);
    }

    /* Initialize PM objects and timers. */
    ret = omcipm_init();

    /* Exit if cannot initialize PM objects and timers. */
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("Failed to initialize PM objects and timers: ret=%d", ret);
        /* Clean up timer. */
        cmsTmr_cleanup(&pmTmrHandle);
        pthread_exit(0); /* exit */
    }

#ifdef DMP_X_ITU_ORG_VOICE_1
    bcm_omcipm_registerUsrRtpStatsCb(omcidHelper_getRtpStats);
#endif /* DMP_X_ITU_ORG_VOICE_1 */

    bcm_omcipm_registerUsrDnsStatsCb(omcidHelper_getDnsStats);

    omcipm_up();

    while (TRUE)
    {
        /*
        * Set our select timeout based on time to next event
        * in our timer handle.
        */

        /* Init PM calibration timer. */
        if (calibrateCount == 0)
        {
            omcipm_calibratetimerInit();
        }

        ret = cmsTmr_getTimeToNextEvent(pmTmrHandle, &nextEventMs);
        if ((ret != CMSRET_SUCCESS) && (ret != CMSRET_NO_MORE_INSTANCES))
        {
            omciLog_error("cmsTmr_getTimeToNextEvent() failed, ret=%d, "
              "forcing SCHED_LAG_TIME", ret);
            nextEventMs = SCHED_LAG_TIME;
        }

        /*
         * Add SCHED_LAG_TIME to the next scheduled event so that by the time
         * select() returns, it will definitely be time for that event to
         * execute.
         */
        if (nextEventMs < SCHED_LAG_TIME)
        {
            nextEventMs = SCHED_LAG_TIME;
        }

        tm.tv_sec = nextEventMs / MSECS_IN_SEC;
        tm.tv_usec = (nextEventMs % MSECS_IN_SEC) * USECS_IN_MSEC;

        readFds = readFdsMaster;

        if (select(commFd + 1, &readFds, NULL, NULL, &tm) < 0)
        {
            /* Interrupted by signal or something, continue. */
            continue;
        }

        /* Calculate PM calibration result. */
        if (calibrateCount != 0)
        {
            omcipm_calibratetimerCheck();
        }
        calibrateCount++;
        if (calibrateCount >= OMCI_PM_CALIBRATE_CYCLE)
        {
            calibrateCount = 0;
        }

        /* Service all timer events that are due. */
        cmsTmr_executeExpiredEvents(pmTmrHandle);

#ifdef BUILD_BCMIPC
        if (FD_ISSET(imMsgFd, &readFds))
        {
            rv = omcipm_im_msg_handler();
            if (rv < 0)
            {
                omciLog_error("omcipm_im_msg_handler() failed");
            }
        }
#endif /* BUILD_BCMIPC */

        /* Reset PM calibration result. */
        omcipm_calibratetimerReset();
    }
}
