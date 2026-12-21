/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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
*      CRUD handlers for equipment management related OMCI MEs.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <time.h>
#include <errno.h>
#include "owsvc_api.h"
#include "omcimwhl_api.h"
#include "omcimwll_api.h"
#include "omci_dm_util.h"
#include "bcm_ploam_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

CmsRet onuGObject_set(
  OnuGObject *newObjP,
  OnuGObject *currObjP)
{
    OnuGObjectAttr attrExecFlags = {._anyData = 0};
    OnuGObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, adminState);

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwHL_onuGObj_set(&iObjInfo);
        omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet onu2GObject_get(
  Onu2GObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;
    CmsTimestamp ts;

    omciTms_get(&ts);
    /*
     * The unit is 10ms. Group (MSECS_IN_SEC / 10) to prevent
     * 32-bit overflow.
     */
    objP->sysUpTime = ts.sec * (MSECS_IN_SEC / 10) +
      (ts.nsec % NSECS_IN_SEC) / NSECS_IN_MSEC / 10;

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet circuitPackObject_set(
  CircuitPackObject *newObjP,
  CircuitPackObject *currObjP)
{
    CircuitPackObjectAttr attrExecFlags = {._anyData = 0};
    CircuitPackObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, adminState);

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwHL_circuitPackObj_set(&iObjInfo);
        omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet onuTimeConfigObject_get(
  OnuTimeConfigurationObject *objP)
{
    struct timespec ts = {0};
    struct tm tmResult = {0};
    UINT8 timeBuf[7] = {0};
    UINT16 year;
    char *hexStrP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    if (clock_gettime(CLOCK_REALTIME, &ts) != 0)
    {
        omciLog_notice("clock_gettime() failed: errno=%d", errno);
        ret = CMSRET_INTERNAL_ERROR;
        goto out;
    }

    if (gmtime_r(&ts.tv_sec, &tmResult) == NULL)
    {
        omciLog_notice("ME 457 gmtime_r() failed");
        ret = CMSRET_INTERNAL_ERROR;
        goto out;
    }

    year = (UINT16)(tmResult.tm_year + 1900);
    timeBuf[0] = (UINT8)(year >> 8);
    timeBuf[1] = (UINT8)(year & 0xFF);
    timeBuf[2] = (UINT8)(tmResult.tm_mon + 1);
    timeBuf[3] = (UINT8)(tmResult.tm_mday);
    timeBuf[4] = (UINT8)(tmResult.tm_hour);
    timeBuf[5] = (UINT8)(tmResult.tm_min);
    timeBuf[6] = (UINT8)(tmResult.tm_sec);

    ret = (CmsRet)omciUtl_binaryBufToHexString(timeBuf,
      sizeof(timeBuf), &hexStrP);
    if ((ret != CMSRET_SUCCESS) || (hexStrP == NULL))
    {
        omciLog_error("binaryBufToHexString() failed, ret=%d", ret);
        ret = CMSRET_INTERNAL_ERROR;
        goto out;
    }

    omciMem_strrep(objP->currentLocalOnuTime, hexStrP);
    omciMem_free(hexStrP);

out:
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet onuTimeConfigObject_set(
  OnuTimeConfigurationObject *newObjP,
  OnuTimeConfigurationObject *currObjP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

    /* No hardware action is needed. */
    omciLog_notice("timeQualificationBlock set: 0x%04X",
      newObjP->timeQualificationBlock);

    omciMibMeExecTrace(newObjP, 0, 0, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet dynamicPowerMgmtObject_set(
  DynamicPowerMgmtObject *newObjP,
  DynamicPowerMgmtObject *currObjP __attribute__((unused)))
{
    DynamicPowerMgmtObjectAttr attrExecFlags = {._anyData = 0};
    DynamicPowerMgmtObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /*
     * GPON power management parameters are bounded by MAX_UINT32 / 125
     * to prevent uint32_t overflow when converting 125usec ticks into usec.
     */
    if ((newObjP->maxSleepInterval > BCM_PLOAM_PWM_MAX_TIME_IN_125US) ||
      (newObjP->maxReceiverOffInterval > BCM_PLOAM_PWM_MAX_TIME_IN_125US) ||
      (newObjP->minAwareInterval > BCM_PLOAM_PWM_MAX_TIME_IN_125US) ||
      ((UINT32)(newObjP->maxiSleepIntervalExtension >> 32) >
        BCM_PLOAM_PWM_MAX_TIME_IN_125US) ||
      ((UINT32)(newObjP->maxiSleepIntervalExtension & 0xFFFFFFFF) >
      BCM_PLOAM_PWM_MAX_TIME_IN_125US))
    {
        omciLogMeIdMsgOnErr("Parameter value exceeds limit",
          MEID(newObjP), CMSRET_INVALID_ARGUMENTS);
        return CMSRET_INVALID_ARGUMENTS;
    }

    /* Step: Construct ExecAttrFlags. TBA. */

    /* Step: Actions. */
    {
        ret = (CmsRet)mwLL_dynamicPowerMgmtObj_set(&iObjInfo, NULL);
        omciLogMeIdMsgOnErr("mwLL failed", MEID(newObjP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}
