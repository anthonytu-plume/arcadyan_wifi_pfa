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

/*****************************************************************************
*    Description:
*
*      OMCI PM lib threshold linked list implementation. The list is
*      shared by Threshold Data 1/2 and Threshold Data 64bit.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omci_pm_priv.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define omci_threshold_getEntryListPtr() &thresholdLL
#define setThrEntryVal(a, b, idx) a->thresholdValue##idx = b->thresholdValue##idx


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

static BCM_COMMON_DECLARE_LL(thresholdLL);


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  threshold_set
*  PURPOSE:   Set a threshold entry content.
*  PARAMETERS:
*      thrP - pointer to a threshold entry.
*      obj_Type - threshold object oid, THRESHOLD_DATA1/2 or 64BIT.
*      obj_ID - threshold object ME id.
*      pData - data to be set.
*  RETURNS:
*     OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS threshold_set(OMCIPM_THRENTRY_HDR *thrP,
  UINT16 obj_Type, UINT16 obj_ID __attribute__((unused)), const void *pData)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_ERROR;

    // Test for valid data.
    if ((pData == NULL) || (thrP == NULL))
    {
        return pmRet;
    }

    switch (obj_Type)
    {
        case MDMOID_THRESHOLD_DATA1:
        {
            ThresholdData1Object *pData1Obj = NULL;
            BCM_OMCIPM_THRESHOLD_ENTRY *thrEntryP = NULL;

            thrEntryP = (BCM_OMCIPM_THRESHOLD_ENTRY*)thrP;
            pData1Obj = (ThresholdData1Object*)pData;

            setThrEntryVal(thrEntryP, pData1Obj, 1);
            setThrEntryVal(thrEntryP, pData1Obj, 2);
            setThrEntryVal(thrEntryP, pData1Obj, 3);
            setThrEntryVal(thrEntryP, pData1Obj, 4);
            setThrEntryVal(thrEntryP, pData1Obj, 5);
            setThrEntryVal(thrEntryP, pData1Obj, 6);
            setThrEntryVal(thrEntryP, pData1Obj, 7);
            pmRet = OMCI_PM_STATUS_SUCCESS;
            break;
        }

        case MDMOID_THRESHOLD_DATA2:
        {
            ThresholdData2Object *pData2Obj = NULL;
            BCM_OMCIPM_THRESHOLD_ENTRY *thrEntryP = NULL;

            thrEntryP = (BCM_OMCIPM_THRESHOLD_ENTRY*)thrP;
            pData2Obj = (ThresholdData2Object*)pData;

            setThrEntryVal(thrEntryP, pData2Obj, 8);
            setThrEntryVal(thrEntryP, pData2Obj, 9);
            setThrEntryVal(thrEntryP, pData2Obj, 10);
            setThrEntryVal(thrEntryP, pData2Obj, 11);
            setThrEntryVal(thrEntryP, pData2Obj, 12);
            setThrEntryVal(thrEntryP, pData2Obj, 13);
            setThrEntryVal(thrEntryP, pData2Obj, 14);
            pmRet = OMCI_PM_STATUS_SUCCESS;
            break;
        }

        case MDMOID_THRESHOLD_DATA64_BIT:
        {
            ThresholdData64BitObject *pData64Obj = NULL;
            BCM_OMCIPM_THRESHOLD_ENTRY64 *thrEntryP = NULL;

            thrEntryP = (BCM_OMCIPM_THRESHOLD_ENTRY64*)thrP;
            pData64Obj = (ThresholdData64BitObject*)pData;

            setThrEntryVal(thrEntryP, pData64Obj, 1);
            setThrEntryVal(thrEntryP, pData64Obj, 2);
            setThrEntryVal(thrEntryP, pData64Obj, 3);
            setThrEntryVal(thrEntryP, pData64Obj, 4);
            setThrEntryVal(thrEntryP, pData64Obj, 5);
            setThrEntryVal(thrEntryP, pData64Obj, 6);
            setThrEntryVal(thrEntryP, pData64Obj, 7);
            setThrEntryVal(thrEntryP, pData64Obj, 8);
            setThrEntryVal(thrEntryP, pData64Obj, 9);
            setThrEntryVal(thrEntryP, pData64Obj, 10);
            setThrEntryVal(thrEntryP, pData64Obj, 11);
            setThrEntryVal(thrEntryP, pData64Obj, 12);
            setThrEntryVal(thrEntryP, pData64Obj, 13);
            setThrEntryVal(thrEntryP, pData64Obj, 14);
            pmRet = OMCI_PM_STATUS_SUCCESS;
            break;
        }
        default:
            omciLog_error("Unknown threshold oid:%d", obj_Type);
            break;
    }

#ifdef THRESHOLD_TEST
    omci_threshold_dumpAll();
#endif // THRESHOLD_TEST

    return pmRet;
}

/*****************************************************************************
*  FUNCTION:  omci_threshold_create
*  PURPOSE:   Create a threshold object.
*  PARAMETERS:
*      obj_Type - threshold object oid.
*      obj_ID - threshold object ME id.
*      pData - data to be set.
*  RETURNS:
*      OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_threshold_create(UINT16 obj_Type, UINT16 obj_ID,
  const void *pData)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_ERROR;
    OMCIPM_THRENTRY_HDR *thrEntryP = NULL;

    // Attempt to find already created entry.
    thrEntryP = omci_threshold_get(obj_Type, obj_ID);

    // Test if entry has not yet been created since it is two parts and
    // either part can come first.
    if (thrEntryP == NULL)
    {
        // Allocate a new threshold entry.
        thrEntryP = (OMCIPM_THRENTRY_HDR*)omciMem_alloc(
          getThrEntrySize(obj_Type));

        // Test for valid threshold entry.
        if (thrEntryP != NULL)
        {
            // Setup object type and ID.
            thrEntryP->objectType = (obj_Type == MDMOID_THRESHOLD_DATA2) ?
              MDMOID_THRESHOLD_DATA1 : obj_Type;
            thrEntryP->objectID = obj_ID;

            // Add new threshold entry to linked-list.
            BCM_COMMON_LL_APPEND(&thresholdLL, thrEntryP);

            // Signal success.
            pmRet = OMCI_PM_STATUS_SUCCESS;
        }
        else
        {
            omciLog_error("Could not allocate threshold entry memory, "
              "objType: %d, objID: %d", obj_Type, obj_ID);
            pmRet = OMCI_PM_STATUS_ALLOC_ERROR;
        }
    }

    // Test for valid threshold entry.
    if (thrEntryP != NULL)
    {
        // Re-assign managed entity's ID to new ID.
        thrEntryP->objectID = obj_ID;

        // Set threshold values from message's data fields (if any).
        pmRet = threshold_set(thrEntryP,
          obj_Type, obj_ID, pData);
    }

#ifdef THRESHOLD_TEST
    omci_threshold_dumpAll();
#endif // THRESHOLD_TEST

    return pmRet;
}

/*****************************************************************************
*  FUNCTION:  omci_threshold_delete
*  PURPOSE:   Delete a threshold object.
*  PARAMETERS:
*      obj_Type - threshold object oid.
*      obj_ID - threshold object ME id.
*  RETURNS:
*      OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_threshold_delete(UINT16 obj_Type, UINT16 obj_ID)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_ERROR;
    OMCIPM_THRENTRY_HDR *thrEntryP = NULL;

    // Attempt to find already created entry.
    thrEntryP = omci_threshold_get(obj_Type, obj_ID);

    // Test for valid threshold entry.
    while (thrEntryP != NULL)
    {
        // Test for specified threshold entry.
        if (thrEntryP->objectID == obj_ID)
        {
            // Remove entry from list.
            BCM_COMMON_LL_REMOVE(&thresholdLL, thrEntryP);

            // Free current entry.
            omciMem_freeAndNullPtr(thrEntryP);

            // Signal success.
            pmRet = OMCI_PM_STATUS_SUCCESS;

            // Done.
            break;
        }

        // Get next threshold entry.
        thrEntryP = BCM_COMMON_LL_GET_NEXT(thrEntryP);
    }

#ifdef THRESHOLD_TEST
    omci_threshold_dumpAll();
#endif // THRESHOLD_TEST

    return pmRet;
}

/*****************************************************************************
*  FUNCTION:  omci_threshold_get
*  PURPOSE:   Get a threshold object based on given ME type and id.
*  PARAMETERS:
*      obj_Type - threshold object oid.
*      obj_ID - threshold object ME id.
*  RETURNS:
*      Threshold object.
*  NOTES:
*      None.
*****************************************************************************/
OMCIPM_THRENTRY_HDR* omci_threshold_get(UINT16 obj_Type, UINT16 obj_ID)
{
    OMCIPM_THRENTRY_HDR *thrEntryP = NULL;

    // Get 1st threshold entry (if any).
    thrEntryP = BCM_COMMON_LL_GET_HEAD(thresholdLL);

    /* The PM lib combines DATA1/2. */
    if (obj_Type == MDMOID_THRESHOLD_DATA2)
    {
        obj_Type = MDMOID_THRESHOLD_DATA1;
    }

    // Loop until specified threshold entry is found or end-of-list.
    while (thrEntryP != NULL)
    {
        // Test for specified threshold entry.
        if ((thrEntryP->objectType == obj_Type) &&
          (thrEntryP->objectID == obj_ID))
        {
            // Done, specified threshold entry found.
            break;
        }

        // Get next threshold entry.
        thrEntryP = BCM_COMMON_LL_GET_NEXT(thrEntryP);
    }

    // Return valid threshold entry on success, NULL on failure.
    return thrEntryP;
}

/*****************************************************************************
*  FUNCTION:  omci_threshold_getObject
*  PURPOSE:   Get a threshold object.
*  PARAMETERS:
*      obj_Type - threshold object oid.
*      obj_ID - threshold object ME id.
*      pData - pointer to retrieved data.
*      pDataLen - PM data len.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_threshold_getObject(UINT16 obj_Type, UINT16 obj_ID, void *pData,
  UINT16 *pDataLen)
{
    if (pData == NULL)
    {
        return;
    }

    *pDataLen = 0;

    switch (obj_Type)
    {
        case MDMOID_THRESHOLD_DATA1:
        {
            BCM_OMCIPM_THRESHOLD_ENTRY *thrEntryP = NULL;
            ThresholdData1Object *pData1Object = NULL;

            thrEntryP = (BCM_OMCIPM_THRESHOLD_ENTRY*)omci_threshold_get(
              MDMOID_THRESHOLD_DATA1, obj_ID);
            if (thrEntryP != NULL)
            {
                pData1Object = (ThresholdData1Object *)pData;
                pData1Object->thresholdValue1 = thrEntryP->thresholdValue1;
                pData1Object->thresholdValue2 = thrEntryP->thresholdValue2;
                pData1Object->thresholdValue3 = thrEntryP->thresholdValue3;
                pData1Object->thresholdValue4 = thrEntryP->thresholdValue4;
                pData1Object->thresholdValue5 = thrEntryP->thresholdValue5;
                pData1Object->thresholdValue6 = thrEntryP->thresholdValue6;
                pData1Object->thresholdValue7 = thrEntryP->thresholdValue7;

                *pDataLen = sizeof(ThresholdData1Object);
            }
            break;
        }
        case MDMOID_THRESHOLD_DATA2:
        {
            BCM_OMCIPM_THRESHOLD_ENTRY *thrEntryP = NULL;
            ThresholdData2Object *pData2Object = NULL;

            thrEntryP = (BCM_OMCIPM_THRESHOLD_ENTRY*)omci_threshold_get(
              MDMOID_THRESHOLD_DATA1, obj_ID);
            if (thrEntryP != NULL)
            {
                pData2Object = (ThresholdData2Object *)pData;
                pData2Object->thresholdValue8  = thrEntryP->thresholdValue8;
                pData2Object->thresholdValue9  = thrEntryP->thresholdValue9;
                pData2Object->thresholdValue10 = thrEntryP->thresholdValue10;
                pData2Object->thresholdValue11 = thrEntryP->thresholdValue11;
                pData2Object->thresholdValue12 = thrEntryP->thresholdValue12;
                pData2Object->thresholdValue13 = thrEntryP->thresholdValue13;
                pData2Object->thresholdValue14 = thrEntryP->thresholdValue14;

                *pDataLen = sizeof(ThresholdData2Object);
            }
            break;
        }
        case MDMOID_THRESHOLD_DATA64_BIT:
        {
            BCM_OMCIPM_THRESHOLD_ENTRY64 *thr64EntryP = NULL;
            ThresholdData64BitObject *pData64Obj = NULL;

            thr64EntryP = (BCM_OMCIPM_THRESHOLD_ENTRY64*)omci_threshold_get(
              MDMOID_THRESHOLD_DATA64_BIT, obj_ID);
            if (thr64EntryP != NULL)
            {
                pData64Obj = (ThresholdData64BitObject *)pData;
                pData64Obj->thresholdValue8  = thr64EntryP->thresholdValue8;
                pData64Obj->thresholdValue9  = thr64EntryP->thresholdValue9;
                pData64Obj->thresholdValue10 = thr64EntryP->thresholdValue10;
                pData64Obj->thresholdValue11 = thr64EntryP->thresholdValue11;
                pData64Obj->thresholdValue12 = thr64EntryP->thresholdValue12;
                pData64Obj->thresholdValue13 = thr64EntryP->thresholdValue13;
                pData64Obj->thresholdValue14 = thr64EntryP->thresholdValue14;

                *pDataLen = sizeof(ThresholdData64BitObject);
            }
            break;
        }
        default:
            omciLog_error("Unknown threshold oid:%d", obj_Type);
            break;
    }
}

/*****************************************************************************
*  FUNCTION:  omci_th_isObjectExisted
*  PURPOSE:   Check whether a threshold entry exists.
*  PARAMETERS:
*      obj_Type - PM object oid.
*      obj_ID - PM object ME id.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omci_th_isObjectExisted(UINT16 obj_Type, UINT16 obj_ID)
{
    UBOOL8 ret = FALSE;

    switch (obj_Type)
    {
        case MDMOID_THRESHOLD_DATA1:
        case MDMOID_THRESHOLD_DATA2:
            if (omci_threshold_get(MDMOID_THRESHOLD_DATA1, obj_ID) != NULL)
            {
                ret = TRUE;
            }
            break;
        case MDMOID_THRESHOLD_DATA64_BIT:
            if (omci_threshold_get(MDMOID_THRESHOLD_DATA64_BIT, obj_ID) != NULL)
            {
                ret = TRUE;
            }
            break;
        default:
            // Log error.
            omciLog_error("Unknown threshold object-type identifier: %d",
              obj_Type);
            break;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omci_threshold_set
*  PURPOSE:   Set a threshold object based on given ME id.
*  PARAMETERS:
*      obj_Type - threshold object oid.
*      obj_ID - threshold object ME id.
*      pData - data to be set.
*  RETURNS:
*      OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_threshold_set(UINT16 obj_Type, UINT16 obj_ID,
  const void *pData)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_ERROR;
    OMCIPM_THRENTRY_HDR *thrEntryP = NULL;

    // Attempt to find already created entry.
    thrEntryP = omci_threshold_get(obj_Type, obj_ID);

    // Test if entry has not yet been created since it is two parts
    // and either part can come first.
    if (thrEntryP != NULL)
    {
        // Re-assign managed entity's ID to new ID.
        thrEntryP->objectID = obj_ID;

        // Set threshold values from message's data fields.
        pmRet = threshold_set(thrEntryP, obj_Type, obj_ID, pData);
    }

#ifdef THRESHOLD_TEST
    omci_threshold_dumpAll();
#endif // THRESHOLD_TEST

    return pmRet;
}

/*****************************************************************************
*  FUNCTION:  omci_threshold_releaseAll
*  PURPOSE:   Release all threshold records.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_threshold_releaseAll(void)
{
    OMCIPM_THRENTRY_HDR *thrEntryP = NULL;
    OMCIPM_THRENTRY_HDR *nextThresholdEntryPtr = NULL;

    // Get 1st threshold entry (if any).
    thrEntryP = BCM_COMMON_LL_GET_HEAD(thresholdLL);

    // Loop until all threshold entries are released as defined by end-of-list.
    while (thrEntryP != NULL)
    {
        // Get list's next entry.
        nextThresholdEntryPtr = BCM_COMMON_LL_GET_NEXT(thrEntryP);

        // Remove entry from list.
        BCM_COMMON_LL_REMOVE(&thresholdLL, thrEntryP);

        // Free current entry.
        omciMem_freeAndNullPtr(thrEntryP);

        // Setup list's next entry,
        thrEntryP = nextThresholdEntryPtr;
    }

    // Re-initialize head and tail to NULL
    BCM_COMMON_LL_INIT(&thresholdLL);
}

/*****************************************************************************
*  FUNCTION:  omci_threshold_dump
*  PURPOSE:   Dump the given threshold record.
*  PARAMETERS:
*      thrEntryP - pointer to the threshold record.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_threshold_dump(BCM_OMCIPM_THRESHOLD_ENTRY *thrEntryP)
{
    pmPrintf("\n");
    pmPrintf("  Entry ptr: %p\n", thrEntryP);
    pmPrintf("      meOid: %u\n",   thrEntryP->objectType);
    pmPrintf("       meId: %u\n",   thrEntryP->objectID);

    pmPrintf("    thrVal1: %u\n", thrEntryP->thresholdValue1);
    pmPrintf("    thrVal2: %u\n", thrEntryP->thresholdValue2);
    pmPrintf("    thrVal3: %u\n", thrEntryP->thresholdValue3);
    pmPrintf("    thrVal4: %u\n", thrEntryP->thresholdValue4);
    pmPrintf("    thrVal5: %u\n", thrEntryP->thresholdValue5);
    pmPrintf("    thrVal6: %u\n", thrEntryP->thresholdValue6);
    pmPrintf("    thrVal7: %u\n", thrEntryP->thresholdValue7);

    pmPrintf("    thrVal8: %u\n", thrEntryP->thresholdValue8);
    pmPrintf("    thrVal9: %u\n", thrEntryP->thresholdValue9);
    pmPrintf("   thrVal10: %u\n", thrEntryP->thresholdValue10);
    pmPrintf("   thrVal11: %u\n", thrEntryP->thresholdValue11);
    pmPrintf("   thrVal12: %u\n", thrEntryP->thresholdValue12);
    pmPrintf("   thrVal13: %u\n", thrEntryP->thresholdValue13);
    pmPrintf("   thrVal14: %u\n", thrEntryP->thresholdValue14);
}

/*****************************************************************************
*  FUNCTION:  omci_threshold64_dump
*  PURPOSE:   Dump the given threshold record.
*  PARAMETERS:
*      thrEntryP - pointer to the threshold record.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_threshold64_dump(BCM_OMCIPM_THRESHOLD_ENTRY64 *thrEntryP)
{
    pmPrintf("\n");
    pmPrintf("  Entry ptr: %p\n", thrEntryP);
    pmPrintf("      meOid: %u\n",   thrEntryP->objectType);
    pmPrintf("       meId: %u\n",   thrEntryP->objectID);

    pmPrintf("    thrVal1: %"PRIu64"\n", thrEntryP->thresholdValue1);
    pmPrintf("    thrVal2: %"PRIu64"\n", thrEntryP->thresholdValue2);
    pmPrintf("    thrVal3: %"PRIu64"\n", thrEntryP->thresholdValue3);
    pmPrintf("    thrVal4: %"PRIu64"\n", thrEntryP->thresholdValue4);
    pmPrintf("    thrVal5: %"PRIu64"\n", thrEntryP->thresholdValue5);
    pmPrintf("    thrVal6: %"PRIu64"\n", thrEntryP->thresholdValue6);
    pmPrintf("    thrVal7: %"PRIu64"\n", thrEntryP->thresholdValue7);

    pmPrintf("    thrVal8: %"PRIu64"\n", thrEntryP->thresholdValue8);
    pmPrintf("    thrVal9: %"PRIu64"\n", thrEntryP->thresholdValue9);
    pmPrintf("   thrVal10: %"PRIu64"\n", thrEntryP->thresholdValue10);
    pmPrintf("   thrVal11: %"PRIu64"\n", thrEntryP->thresholdValue11);
    pmPrintf("   thrVal12: %"PRIu64"\n", thrEntryP->thresholdValue12);
    pmPrintf("   thrVal13: %"PRIu64"\n", thrEntryP->thresholdValue13);
    pmPrintf("   thrVal14: %"PRIu64"\n", thrEntryP->thresholdValue14);
}


/*****************************************************************************
*  FUNCTION:  omci_threshold_dumpAll
*  PURPOSE:   Dump all threshold records.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_threshold_dumpAll(void)
{
    OMCIPM_THRENTRY_HDR *thrEntryP = NULL;

    pmPrintf("\n-----------------------------------------------------\n");
    pmPrintf("PM threshold data: \n");

    // Get 1st entry (if any).
    thrEntryP = BCM_COMMON_LL_GET_HEAD(thresholdLL);

    // Loop until all entries are output or end-of-list.
    while (thrEntryP != NULL)
    {
        // Dump threshold contents.
        (thrEntryP->objectType != MDMOID_THRESHOLD_DATA64_BIT) ? \
          omci_threshold_dump((BCM_OMCIPM_THRESHOLD_ENTRY*)thrEntryP) : \
          omci_threshold64_dump((BCM_OMCIPM_THRESHOLD_ENTRY64*)thrEntryP);

        // Get list's next entry.
        thrEntryP = BCM_COMMON_LL_GET_NEXT(thrEntryP);
    }

    pmPrintf("-----------------------------------------------------\n");
}
