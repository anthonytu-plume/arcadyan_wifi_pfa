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
*      OMCI Performance Monitoring (PM) thread timer related functions.
*
*****************************************************************************/


/* ---- Include Files ----------------------------------------------------- */

#include <pthread.h>

#include "cms_utilc.h"
#include "omci_pm_api.h"
#include "omcid_priv.h"
#include "omciobj_defs.h"


/* ---- Private Constants and Types --------------------------------------- */

/*
 * Timer scale factor for debugging purpose.
 * - Example case to speed up the timer: to accelerate the 15-min interval
 *   boundary.
 * - Example case to slow down the timer: to suppress debug prints generated
 *   from the periodical PM collection.
 */
#define OMCI_TIMER_SCALE_FACTOR_MIN     1
#define OMCI_TIMER_SCALE_FACTOR_MAX     10000
#define OMCI_TIMER_SCALE_FACTOR_DFLT    100

#define MDMOID_DONT_CARE 0

typedef void (*OMCI_TMR_FNC)(void *data);
typedef void (*OMCI_POLL_FNC)(void);

typedef struct
{
    UINT32 mdmOid;
    UINT32 expiredTime;
    char   tmrName[BUFLEN_128];
    OMCI_TMR_FNC tmrFunc;
    OMCI_POLL_FNC pollFunc;
    UBOOL8 is15MinTimer;
} OmciTmrInfo_t;


/* ---- Macro API definitions --------------------------------------------- */

#define OMCI_TMR_MAX    (sizeof(omciTmrInfo)/sizeof(OmciTmrInfo_t))


/* ---- Private Function Prototypes --------------------------------------- */

static void tmrFunc_generic(void *data);
static UINT32 getAdjustedTime(UINT32 expiredTime, UINT32 remainInMs);

static const OmciTmrInfo_t omciTmrInfo[] =
{
    {MDMOID_GEM_PORT_NETWORK_CTP, WAIT_GEM_TIME,
      "omcipmd_GEM", tmrFunc_generic, NULL, FALSE},
    {MDMOID_ANI_G, WAIT_ANI_TIME,
      "omcipmd_ANI", tmrFunc_generic, NULL, FALSE},
    {MDMOID_PPTP_ETHERNET_UNI, WAIT_ENET_TIME,
      "omcipmd_ENET", tmrFunc_generic, NULL, FALSE},
    {MDMOID_GAL_ETHERNET_PM_HISTORY_DATA, WAIT_GAL_ENET_TIME,
      "omcipmd_GAL_ENET", tmrFunc_generic, NULL, FALSE},
    {MDMOID_RTP_PM_HISTORY_DATA, WAIT_VOIP_TIME,
      "omcipmd_VoIP", tmrFunc_generic, NULL, FALSE},
    {MDMOID_MOCA_ETHERNET_PM_HISTORY_DATA, WAIT_MOCA_ENET_TIME,
      "omcipmd_MOCA_ENET", tmrFunc_generic, NULL, FALSE},
    {MDMOID_MOCA_INTERFACE_PM_HISTORY_DATA, WAIT_MOCA_INTF_TIME,
      "omcipmd_MOCA_INTF", tmrFunc_generic, NULL, FALSE},
    {MDMOID_IP_HOST_PM_HISTORY_DATA, WAIT_IP_HOST_TIME,
      "omcipmd_IP_HOST", tmrFunc_generic, NULL, FALSE},
    {MDMOID_DONT_CARE, WAIT_15_MIN,
      "omcipmd_15", tmrFunc_generic, pmapi_pm_proc15Min, TRUE},
    {MDMOID_DONT_CARE, WAIT_MULTICAST_TIME,
      "omcipmd_MULTICAST", tmrFunc_generic, pmapi_mcast_poll, FALSE},
    {MDMOID_DONT_CARE, WAIT_TEST_TIME,
      "omcipmd_TEST", tmrFunc_generic, pmapi_poll_test, FALSE},
    {MDMOID_DONT_CARE, WAIT_ALARM_TEST_TIME,
      "omcipmd_ALARM_ENET", tmrFunc_generic, pmapi_alarm_poll_enet, FALSE},
    {MDMOID_DONT_CARE, WAIT_ALARM_TEST_TIME,
      "omcipmd_ALARM_GPON", tmrFunc_generic, pmapi_alarm_poll_gpon, FALSE},
    {MDMOID_DONT_CARE, WAIT_ALARM_ARC_TIME,
      "omcipmd_ALARM_OPTIC", tmrFunc_generic, pmapi_alarm_poll_optical_signals, FALSE},
    {MDMOID_DONT_CARE, WAIT_ALARM_ARC_TIME,
      "omcipmd_ALARM_ARC", tmrFunc_generic, pmapi_arc_poll, FALSE},
    {MDMOID_MAC_BRIDGE_PM_HISTORY_DATA, WAIT_MAC_BRIDGE_TIME,
      "omcipmd_MAC_BRIDGE", tmrFunc_generic, NULL, FALSE},
    {MDMOID_MAC_BRIDGE_PORT_PM_HISTORY_DATA, WAIT_ENET_TIME,
      "omcipmd_MAC_BRIDGE_PORT", tmrFunc_generic, NULL, FALSE},
};


/* ---- Private Variables ------------------------------------------------- */

/* Timestamps for calibration. */
static CmsTimestamp omcipm_beginTms;
static CmsTimestamp omcipm_endTms;
static UINT32 omcipm_remainInMs;

/* To slow down or speed up the PM timers for debugging purpose. */
static UINT32 omcipm_timerScaleFactor = OMCI_TIMER_SCALE_FACTOR_DFLT;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  getAdjustedTime
*  PURPOSE:   Get adjusted time based on the scale factor.
*  PARAMETERS:
*      expiredTime - expired time in normal (1:1 scale) condition.
*      remainInMs - actual remaining time calibrated by select().
*  RETURNS:
*      Adjusted time.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 getAdjustedTime(UINT32 expiredTime, UINT32 remainInMs)
{
    UINT32 scaledTime;
    UINT32 newTime;

    scaledTime = (expiredTime * omcipm_timerScaleFactor) /
      OMCI_TIMER_SCALE_FACTOR_DFLT;
    newTime = (scaledTime < remainInMs) ?
      scaledTime : (scaledTime - remainInMs);

    return newTime;
}

/*****************************************************************************
*  FUNCTION:  omciPmTmr_set
*  PURPOSE:   cmsTmr_set() wrapper.
*  PARAMETERS:
*      handle - pointer to timer handle.
*      func -  the handler func.
*      ctxData - optional data to be passed in with the handler func.
*      ms - timer expiration value in milliseconds.
*      name - optional name of this timer event.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet omciPmTmr_set(void *handle, CmsEventHandler func, void *ctxData,
  UINT32 ms, const char *name)
{
    CmsRet ret = CMSRET_SUCCESS;

    ret = cmsTmr_set(handle, func, ctxData,
      (ms / OMCI_TIMER_SCALE_FACTOR_DFLT) * omcipm_timerScaleFactor, name);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  tmrFunc_generic
*  PURPOSE:   Generic OMCI PM timer callback function.
*  PARAMETERS:
*      data - pointer to the callback context data (OmciTmrInfo_t).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void tmrFunc_generic(void *data)
{
    CmsRet ret = CMSRET_SUCCESS;
    const OmciTmrInfo_t *pInfo = (const OmciTmrInfo_t *)data;

    if (pInfo == NULL)
    {
        omciLog_error("Cannot find timer information");
        return;
    }

    omciLog_debug("PM timer expired: %s (oid=%u)", pInfo->tmrName, pInfo->mdmOid);

    /* Restart timer. */
    ret = cmsTmr_set(pmTmrHandle, pInfo->tmrFunc, data,
      getAdjustedTime(pInfo->expiredTime, omcipm_remainInMs),
      pInfo->tmrName);

    /* Test for failure. */
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("Timer restart failed, ret: %d", ret);
    }

    /* Execute poll action. */
    if (pInfo->pollFunc != NULL)
    {
        pInfo->pollFunc();
    }
    else if (pInfo->mdmOid != MDMOID_DONT_CARE)
    {
        pmapi_pm_pollByObjectType(pInfo->mdmOid);
    }
}

/*****************************************************************************
*  FUNCTION:  omcipm_setTimers
*  PURPOSE:   Start OMCI PM timers.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet omcipm_setTimers(void)
{
    UINT32 i = 0;
    CmsRet ret = CMSRET_SUCCESS;

    /* Test for timers already active (as in SYNC). */
    if (pmTmrHandle != NULL)
    {
        /* Stop ALL CMS timers. */
        cmsTmr_cleanup(&pmTmrHandle);

        /* Clear global CMS timer handle. */
        pmTmrHandle = NULL;
    }

    /* Init CMS timer handle. */
    if ((ret = cmsTmr_init(&pmTmrHandle)) == CMSRET_SUCCESS)
    {
        for (i = 0; i < OMCI_TMR_MAX; i++)
        {
            ret = cmsTmr_set(pmTmrHandle,
              omciTmrInfo[i].tmrFunc,
              (void*)&omciTmrInfo[i],
              omciTmrInfo[i].expiredTime,
              omciTmrInfo[i].tmrName);
            if (ret != CMSRET_SUCCESS)
            {
                break;
            }
        }
    }

    /* Test for CMS timer failure. */
    if (ret != CMSRET_SUCCESS)
    {
        /* Signal error. */
        omciLog_error("CMS timer failure, ret: %d", ret);
    }

    /* Return cummulative success or 1st failure result. */
    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcipm_syncTimers
*  PURPOSE:   Actions for the OMCI Synchronize time command. Refer G.988
*             Clause 9.1.1.
*             - Synchronizes the start time.
*             - Clear all PM ME counters to 0.
*             - Set its PM interval counter to 0.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet omcipm_syncTimers(void)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Restart timers. */
    ret = omcipm_setTimers();

    if (ret == CMSRET_SUCCESS)
    {
        /* Synctime handling. */
        pmapi_pm_syncTime();
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcipm_firstFireMs
*  PURPOSE:   Return the milliseconds until the next 15-minute PM boundary
*             for a given elapsed offset in seconds.
*  PARAMETERS:
*      offsetS - seconds elapsed since the last 15-min boundary (0-899).
*        0 means the ONU is exactly on a boundary; the next fire is
*        a full interval away.
*  RETURNS:
*      Milliseconds to next boundary (1000-900000).
*****************************************************************************/
UINT32 omcipm_firstFireMs(UINT16 offsetS)
{
    return (offsetS == 0) ? OMCI_PM_INTERVAL_MS
      : (OMCI_PM_INTERVAL_SEC - offsetS) * 1000u;
}

/*****************************************************************************
*  FUNCTION:  omcipm_alignTimers
*  PURPOSE:   Align the 15-minute PM boundary timer to a wall-clock offset
*             without resetting PM ME data counters. All other PM timers are
*             restarted at their normal intervals.
*  PARAMETERS:
*      offsetSeconds - seconds elapsed since the last 15-min boundary (0-899).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Unlike omcipm_syncTimers(), this function deliberately does NOT call
*      pmapi_pm_syncTime() so PM ME data counters are preserved.
*****************************************************************************/
CmsRet omcipm_alignTimers(UINT16 offsetSeconds)
{
    UINT32 i;
    UINT32 firstFire15Min;
    CmsRet ret = CMSRET_SUCCESS;

    if (offsetSeconds >= OMCI_PM_INTERVAL_SEC)
    {
        omciLog_error("omcipm_alignTimers: offsetSeconds=%u out of range [0,%u],"
          " clamping to 0", offsetSeconds, OMCI_PM_INTERVAL_SEC - 1u);
        offsetSeconds = 0;
    }

    firstFire15Min = omcipm_firstFireMs(offsetSeconds);

    if (pmTmrHandle != NULL)
    {
        cmsTmr_cleanup(&pmTmrHandle);
        pmTmrHandle = NULL;
    }

    if ((ret = cmsTmr_init(&pmTmrHandle)) == CMSRET_SUCCESS)
    {
        for (i = 0; i < OMCI_TMR_MAX; i++)
        {
            UINT32 fireTime = omciTmrInfo[i].expiredTime;

            if (omciTmrInfo[i].is15MinTimer)
            {
                fireTime = firstFire15Min;
            }

            ret = cmsTmr_set(pmTmrHandle, omciTmrInfo[i].tmrFunc,
              (void*)&omciTmrInfo[i], fireTime, omciTmrInfo[i].tmrName);
            if (ret != CMSRET_SUCCESS)
            {
                break;
            }
        }
    }

    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("PM timer alignment failed (offset=%u s), ret=%d",
          offsetSeconds, ret);
    }
    else
    {
        omciLog_notice("PM timers aligned: offset=%u s, "
          "first 15-min fire in %u ms",
          offsetSeconds, firstFire15Min);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcipm_calibratetimerInit
*  PURPOSE:   Init PM calibration timer omcipm_beginTms. This timer is used
*             as base.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      To avoid overflow, reset omcipm_beginTms.sec periodically. For
*      accuracy, always keep the usec from the base calibration timer.
*****************************************************************************/
void omcipm_calibratetimerInit(void)
{
    static UBOOL8 initDone = FALSE;
    CmsTimestamp new_tms;

    cmsTms_get(&new_tms);
    omcipm_beginTms.sec = new_tms.sec;
    if (initDone == FALSE)
    {
        omcipm_beginTms.nsec = new_tms.nsec;
        initDone = TRUE;
    }
    omcipm_remainInMs = 0;
}

/*****************************************************************************
*  FUNCTION:  omcipm_calibratetimerCheck
*  PURPOSE:   Calculate PM calibration result.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcipm_calibratetimerCheck(void)
{
    UINT32 remainInMs;

    cmsTms_get(&omcipm_endTms);
    remainInMs = cmsTms_deltaInMilliSeconds(&omcipm_endTms,
      &omcipm_beginTms) % MSECS_IN_SEC;
    omcipm_remainInMs = remainInMs;
}

/*****************************************************************************
*  FUNCTION:  omcipm_calibratetimerReset
*  PURPOSE:   Reset PM calibration result.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcipm_calibratetimerReset(void)
{
    omcipm_remainInMs = 0;
}

/*****************************************************************************
*  FUNCTION:  omcipm_setTimerScaleFactor
*  PURPOSE:   Set the timer scale factor for debugging purpose.
*  PARAMETERS:
*      scaleFactor - range defined in OMCI_TIMER_SCALE_FACTOR.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcipm_setTimerScaleFactor(UINT32 scaleFactor)
{
    if ((scaleFactor >= OMCI_TIMER_SCALE_FACTOR_MIN) &&
      (scaleFactor <= OMCI_TIMER_SCALE_FACTOR_MAX))
    {
        omcipm_timerScaleFactor = scaleFactor;
        omciLog_notice("PM timer scaleFactor set to %u",
          omcipm_timerScaleFactor);
    }
    else
    {
        omciLog_error("PM timer scaleFactor value %u out of range",
          scaleFactor);
    }
}
