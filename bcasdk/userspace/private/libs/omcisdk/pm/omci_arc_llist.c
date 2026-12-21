/***********************************************************************
 *
 *  Copyright (c) 2014 Broadcom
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

/* ---- Include Files ----------------------------------------------------- */

#include <time.h>

#include "omci_pm_priv.h"
#include "omci_pm.h"
#include "omciutl_misc.h"

#include "bcm_ploam_api.h"
#include "gponctl_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

static BCM_COMMON_DECLARE_LL(arcEntryLL);


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  arc_test_enet
*  PURPOSE:   ARC callback function for Ethernet.
*  PARAMETERS:
*      cbParam - callback context.
*  RETURNS:
       TRUE if connection is problem-free, FALSE if not.
*  NOTES:
*      None.
*****************************************************************************/
static UINT8 arc_test_enet(UINT32 cbParam)
{
    UINT16 portIndex = omci_pm_findEnetPort((UINT16)cbParam);
    UINT32 linkState = 0;
    UINT8 omciSpeed = 0;
    UINT8 omciDuplex = 0;

    linkState = omci_alarm_getEnetStatus(portIndex, &omciSpeed, &omciDuplex);
    return (linkState == 0) ? FALSE : TRUE;
}

/*****************************************************************************
*  FUNCTION:  arc_test_ani_g
*  PURPOSE:   ARC callback function for ANI-G.
*  PARAMETERS:
*      cbParam - callback context.
*  RETURNS:
       TRUE if connection is problem-free, FALSE if not.
*  NOTES:
*      None.
*****************************************************************************/
static UINT8 arc_test_ani_g(UINT32 cbParam __attribute__((unused)))
{
    BCM_Ploam_AlarmStatusInfo alarmStatusInfo = {0};
    UINT8 ret = FALSE;

    // Attempt to get GPON alarm status.
    if (gponCtl_getAlarmStatus(&alarmStatusInfo) == 0)
    {
        // Test for SF and/or SD alarm.
        if ((alarmStatusInfo.alarmEventBitmap &
          (BCM_PLOAM_ALARM_ID_SF | BCM_PLOAM_ALARM_ID_SD)) == 0)
        {
            // Signal connection is valid and problem-free.
            ret = TRUE;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omci_arc_create
*  PURPOSE:   Create an ARC entry.
*  PARAMETERS:
*      class_ID - object id.
*      obj_ID - ME id.
*  RETURNS:
*      OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_arc_create(UINT16 class_ID, UINT16 obj_ID)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_ERROR;
    BCM_OMCIPM_ARC_ENTRY *arcEntryPtr = NULL;

    // Test on object type.
    if (class_ID != MDMOID_ANI_G && class_ID != MDMOID_PPTP_ETHERNET_UNI)
    {
        // Report invalid object error.
        omciLog_error("Invalid object type: %d", class_ID);
        return pmRet;
    }

    if (omci_arc_get(class_ID, obj_ID) != NULL)
    {
        return OMCI_PM_STATUS_SUCCESS;
    }

    // Attempt to allocate memory for ARC record.
    arcEntryPtr = (BCM_OMCIPM_ARC_ENTRY*)omciMem_alloc(
      sizeof(BCM_OMCIPM_ARC_ENTRY));

    // Test for success.
    if (arcEntryPtr != NULL)
    {
        // Init ARC entry.
        memset(arcEntryPtr, 0, sizeof(BCM_OMCIPM_ARC_ENTRY));

        // Setup ARC entry.
        arcEntryPtr->objectType = class_ID;
        arcEntryPtr->objectID = obj_ID;

        // Setup ARC callback function.
        switch (class_ID)
        {
            case MDMOID_ANI_G:
                arcEntryPtr->cbFunction = arc_test_ani_g;
                break;
            case MDMOID_PPTP_ETHERNET_UNI:
                arcEntryPtr->cbFunction = arc_test_enet;
                break;
        }

        // Add new ARC entry to list
        BCM_COMMON_LL_APPEND(&arcEntryLL, arcEntryPtr);

        pmRet = OMCI_PM_STATUS_SUCCESS;
    }

    return pmRet;
}

/*****************************************************************************
*  FUNCTION:  omci_arc_delete
*  PURPOSE:   Delete an ARC entry.
*  PARAMETERS:
*      class_ID - object id.
*      obj_ID - ME id.
*  RETURNS:
*      OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_arc_delete(UINT16 class_ID, UINT16 obj_ID)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_ERROR;
    BCM_OMCIPM_ARC_ENTRY *arcEntryPtr = NULL;

    // Get 1st entry (if any).
    arcEntryPtr = BCM_COMMON_LL_GET_HEAD(arcEntryLL);

    // Loop until all entries hace been searched or end-of-list.
    while (arcEntryPtr != NULL)
    {
        // Test for specified ARC object.
        if ((arcEntryPtr->objectType == class_ID) &&
          (arcEntryPtr->objectID == obj_ID))
        {
            // Remove entry from list.
            BCM_COMMON_LL_REMOVE(&arcEntryLL, arcEntryPtr);

            // Release entry's memory.
            omciMem_freeAndNullPtr(arcEntryPtr);

            pmRet = OMCI_PM_STATUS_SUCCESS;

            // Done.
            break;
        }

        // Get list's next entry.
        arcEntryPtr = BCM_COMMON_LL_GET_NEXT(arcEntryPtr);
    }

    return pmRet;
}

/*****************************************************************************
*  FUNCTION:  omci_arc_get
*  PURPOSE:   Get an ARC entry.
*  PARAMETERS:
*      class_ID - object id.
*      obj_ID - ME id.
*  RETURNS:
*      Return valid entry if ARC object found, NULL if not.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCIPM_ARC_ENTRY* omci_arc_get(UINT16 class_ID, UINT16 obj_ID)
{
    BCM_OMCIPM_ARC_ENTRY *arcEntryPtr = NULL;

    // Get 1st entry (if any).
    arcEntryPtr = BCM_COMMON_LL_GET_HEAD(arcEntryLL);

    // Loop until all entries have been searched or end-of-list.
    while (arcEntryPtr != NULL)
    {
        // Test for specified ARC object.
        if ((arcEntryPtr->objectType == class_ID) &&
          (arcEntryPtr->objectID == obj_ID))
        {
            // Done.
            break;
        }

        // Get list's next entry.
        arcEntryPtr = BCM_COMMON_LL_GET_NEXT(arcEntryPtr);
    }

    return arcEntryPtr;
}

/*****************************************************************************
*  FUNCTION:  omci_arc_getDelPendingArray
*  PURPOSE:   Get delete-pending ARC array.
*  PARAMETERS:
*      num - array number.
*      objArrayP - pointer to the array.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_arc_getDelPendingArray(UINT32 arrayNum, BCM_OMCIPM_OBJ *objArrayP)
{
    BCM_OMCIPM_ARC_ENTRY *arcEntryPtr = NULL;
    BCM_OMCIPM_OBJ *objEntryP = objArrayP;
    UINT32 copyNum = 0;

    arcEntryPtr = BCM_COMMON_LL_GET_HEAD(arcEntryLL);

    // Loop until all entries have been searched or end-of-list.
    while (arcEntryPtr != NULL)
    {
        if (arcEntryPtr->delPending == TRUE)
        {
            objEntryP->objectType = arcEntryPtr->objectType;
            objEntryP->objectID = arcEntryPtr->objectID;
            objEntryP++;
            if (++copyNum >= arrayNum)
            {
                break;
            }
        }

        // Get list's next entry.
        arcEntryPtr = BCM_COMMON_LL_GET_NEXT(arcEntryPtr);
    }
}

/*****************************************************************************
*  FUNCTION:  omci_arc_set
*  PURPOSE:   Set ARC entry interval.
*  PARAMETERS:
*      class_ID - object id.
*      obj_ID - ME id.
*      arc_Interval - arc interval.
*  RETURNS:
*      OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_arc_set(UINT16 class_ID, UINT16 obj_ID,
  UINT16 arc_Interval)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_ERROR;
    BCM_OMCIPM_ARC_ENTRY *arcEntryPtr = NULL;

    // Test on object type.
    if (class_ID != MDMOID_ANI_G && class_ID != MDMOID_PPTP_ETHERNET_UNI)
    {
        // Report invalid object error.
        omciLog_error("Invalid object type: %d", class_ID);
        return pmRet;
    }

    // Attempt to find existing ARC entry.
    arcEntryPtr = omci_arc_get(class_ID, obj_ID);

    if (arcEntryPtr != NULL)
    {
        // Setup ARC rec fields.
        arcEntryPtr->arcInterval = arc_Interval;
        arcEntryPtr->expireTime = time(NULL) +
          (arc_Interval * SECS_PER_MINUTE);

        pmRet = OMCI_PM_STATUS_SUCCESS;
    }

    return pmRet;
}

/*****************************************************************************
*  FUNCTION:  omci_arc_exist
*  PURPOSE:   Check whether an ARC entry exists.
*  PARAMETERS:
*      class_ID - object id.
*      obj_ID - ME id.
*  RETURNS:
*      Return TRUE if ARC entry exists and alarm suppressed, FALSE if not.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omci_arc_exist(UINT16 class_ID, UINT16 obj_ID)
{
    BCM_OMCIPM_ARC_ENTRY *arcEntryPtr = NULL;

    // Attempt to find existing ARC entry.
    arcEntryPtr = omci_arc_get(class_ID, obj_ID);

    return (arcEntryPtr != NULL);
}

/*****************************************************************************
*  FUNCTION:  omci_arc_refresh_timer
*  PURPOSE:   Reset ARC entry timer.
*  PARAMETERS:
*      class_ID - object id.
*      obj_ID - ME id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_arc_refresh_timer(UINT16 class_ID, UINT16 obj_ID)
{
    BCM_OMCIPM_ARC_ENTRY *arcEntryPtr = NULL;

    // Attempt to find existing ARC entry.
    arcEntryPtr = omci_arc_get(class_ID, obj_ID);

    // Test if ARC entry has been found.
    if (arcEntryPtr != NULL)
    {
        // Reset ARC timeout.
        arcEntryPtr->expireTime = time(NULL) +
          (arcEntryPtr->arcInterval * SECS_PER_MINUTE);
    }
}

/*****************************************************************************
*  FUNCTION:  omci_arc_poll
*  PURPOSE:   Scan the linked list for timed out entries.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Number of arc-delete-pending entries.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omci_arc_poll(void)
{
    BCM_OMCIPM_ARC_ENTRY *arcEntryPtr = NULL;
    BCM_OMCIPM_ARC_ENTRY *nextArcEntryPtr = NULL;
    time_t currentTime = time(NULL);
    UBOOL8 disableARC = FALSE;
    UINT32 delPendingNum = 0;

    // Get 1st entry (if any).
    arcEntryPtr = BCM_COMMON_LL_GET_HEAD(arcEntryLL);

    // Loop until all entries are processed or end-of-list.
    while (arcEntryPtr != NULL)
    {
        // Setup flag.
        disableARC = FALSE;

        nextArcEntryPtr = BCM_COMMON_LL_GET_NEXT(arcEntryPtr);

        // Test for not indefinite ARC interval.
        // Test if ARC entry has expired.
        // Test for valid callback. NOTE Could be NULL if DisableARC() fails.
        if ((arcEntryPtr->arcInterval != ARC_INTERVAL_INDEF) &&
          (currentTime >= arcEntryPtr->expireTime) &&
          (arcEntryPtr->cbFunction != NULL))
        {
            // Execute ARC callback function to determine if system
            // is in problem-free state.
            disableARC = arcEntryPtr->cbFunction(arcEntryPtr->objectID);

            // Test if ARC callback function determines system is
            // not in problem-free state.
            if (disableARC == FALSE)
            {
                // System is NOT in problem-free state
                // Reset ARC timeout.
                arcEntryPtr->expireTime = currentTime +
                  (arcEntryPtr->arcInterval * SECS_PER_MINUTE);
            }
            else
            {
                // System is in problem-free state
                // Attempt to disable ARC on timeout & test result
                // And remove entry from linked-list.
                arcEntryPtr->delPending = TRUE;
                delPendingNum++;
            }
        }

        // Get list's next entry.
        arcEntryPtr = nextArcEntryPtr;
    }

    return delPendingNum;
}

/*****************************************************************************
*  FUNCTION:  omci_arc_releaseAll
*  PURPOSE:   Release all ARC entries.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_arc_releaseAll(void)
{
    BCM_OMCIPM_ARC_ENTRY *arcEntry = NULL;
    BCM_OMCIPM_ARC_ENTRY *nextArcEntry = NULL;

    // Get 1st entry (if any).
    arcEntry = BCM_COMMON_LL_GET_HEAD(arcEntryLL);

    // Loop until all entries are released (including stat buffers)
    while (arcEntry != NULL)
    {
        // Get list's next entry.
        nextArcEntry = BCM_COMMON_LL_GET_NEXT(arcEntry);

        // Free current entry.
        omciMem_freeAndNullPtr(arcEntry);

        // Setup list's next entry.
        arcEntry = nextArcEntry;
    }

    // Re-initialize head and tail to NULL
    BCM_COMMON_LL_INIT(&arcEntryLL);
}
