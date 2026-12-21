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
*      OMCI PM lib PM linked list implementation.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omci_pm_priv.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static void createLLEthFrameExtFilters(BCM_OMCI_PM *omcipmP);
static void deleteLLEthFrameExtFilters(BCM_OMCI_PM *omcipmP);
static void initExtPmEntryStatBuf(BCM_OMCIPM_ENTRY *omcipmEntry);


/* ---- Private Variables ------------------------------------------------- */

static BCM_COMMON_DECLARE_LL(omcipmLL);


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  pm_findEntryById
*  PURPOSE:   Find the given PM entry.
*  PARAMETERS:
*      obj_Type - object oid.
*      obj_ID - object ME id.
*  RETURNS:
*      Return specified entry if found, NULL if not.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCIPM_ENTRY* pm_findEntryById(UINT16 obj_Type, UINT16 obj_ID)
{
    BCM_OMCIPM_ENTRY *omcipmEntry = BCM_COMMON_LL_GET_HEAD(omcipmLL);

    // Loop until specified entry is found or end-of-list.
    while (omcipmEntry != NULL)
    {
        // Test for specified entry.
        if ((omcipmEntry->omcipm.objType == (UINT16)obj_Type) &&
            (omcipmEntry->omcipm.objID == obj_ID))
        {
            // Specified entry found.
            break;
        }

        // Get list's next entry.
        omcipmEntry = BCM_COMMON_LL_GET_NEXT(omcipmEntry);
    }

    return omcipmEntry;
}

/*****************************************************************************
*  FUNCTION:  pm_freeEntry
*  PURPOSE:   Free the given pm entry.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_freeEntry(BCM_OMCIPM_ENTRY *omcipmEntry)
{
    UINT32 idx;

    // Test for valid omcipmEntry pointer.
    if (omcipmEntry != NULL)
    {
        if ((isExtPmType(omcipmEntry->omcipm.objType) == TRUE) &&
          (isLLExtPmFilterNeeded(omcipmEntry->omcipm.controlFields,
          omcipmEntry->omcipm.tpType) == TRUE))
        {
            deleteLLEthFrameExtFilters(&(omcipmEntry->omcipm));
        }

        // Remove entry from list.
        BCM_COMMON_LL_REMOVE(&omcipmLL, omcipmEntry);

        // Loop through omcipmEntry's stat rec array.
        for (idx = OMCIPM_COUNTER_TYPE_A; idx < OMCIPM_COUNTER_TYPE_MAX; idx++)
        {
            // Test for valid pointer.
            if (omcipmEntry->pm[idx] != NULL)
            {
                // Release omcipmEntry's stat rec pointer.
                omciMem_freeAndNullPtr(omcipmEntry->pm[idx]);
            }
        }

        // Free memory for this entry
        omciMem_freeAndNullPtr(omcipmEntry);
    }
}

/*****************************************************************************
*  FUNCTION:  pm_allocEntry
*  PURPOSE:   Allocate a pm entry.
*  PARAMETERS:
*      obj_Type - object oid.
*      obj_ID - object ME id.
*      port_ID - physical port id.
*      threshold_ID - threshold id.
*  RETURNS:
*      Valid omcipmEntry on success, NULL on failure.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCIPM_ENTRY* pm_allocEntry(UINT16 obj_Type, UINT16 obj_ID,
    UINT16 port_ID, UINT16 threshold_ID)
{
    BCM_OMCIPM_ENTRY *omcipmEntry = NULL;
    UINT32 idx = 0;
    UINT32 bufSize = 0;

    // Attempt to allocate entry & test result.
    omcipmEntry = (BCM_OMCIPM_ENTRY*)omciMem_alloc(sizeof(BCM_OMCIPM_ENTRY));
    if (omcipmEntry != NULL)
    {
        // Initialize omcipmEntry fields.
        omcipmEntry->omcipm.objType = obj_Type;
        omcipmEntry->omcipm.objID = obj_ID;
        omcipmEntry->omcipm.portID = port_ID;
        omcipmEntry->omcipm.thresholdID = threshold_ID;
        omcipmEntry->omcipm.handle = (UINT64)OMCI_DONT_CARE;

        initAlarmBits(omcipmEntry->reportedAlarmBits);
        omcipmEntry->initBaseFlag = 0;
        omcipmEntry->debugFlag = 0;

        // Switch on oid to determine stat buffer size
        // (ENET, GPON, MOCA, ...).
        bufSize = omci_pm_getObjTypeCounterBufSize(obj_Type);

        // Test for valid buffer page size.
        if (bufSize > 0)
        {
            // Loop through stat buffer pages.
            for (idx = OMCIPM_COUNTER_TYPE_A; idx < OMCIPM_COUNTER_TYPE_MAX;
              idx++)
            {
                // Attempt to allocate buffer stat page & test result.
                omcipmEntry->pm[idx] = omciMem_alloc(bufSize);
                if (omcipmEntry->pm[idx] == NULL)
                {
                    // Release OMCI PM memory on error
                    pm_freeEntry(omcipmEntry);
                    omcipmEntry = NULL;

                    // Stop loop.
                    break;
                }
            }
        }
    }

    return omcipmEntry;
}

/*****************************************************************************
*  FUNCTION:  createLLEthFrameExtFilters
*  PURPOSE:   Create counter filters at device level.
*  PARAMETERS:
*      omcipmP - pointer to pm entry.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void createLLEthFrameExtFilters(BCM_OMCI_PM *omcipmP)
{
    BCM_OMCI_EXTPM_CTRL ctl = {.counters = NULL};

    setExtPmCtlData(ctl, omcipmP);

    if (bcm_omcipm_createEthFrameExtFilters(&ctl) != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("createEthFrameExtFilters() failed");
    }
}

/*****************************************************************************
*  FUNCTION:  deleteLLEthFrameExtFilters
*  PURPOSE:   Delete counter filters at device level.
*  PARAMETERS:
*      omcipmP - pointer to pm entry.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void deleteLLEthFrameExtFilters(BCM_OMCI_PM *omcipmP)
{
    BCM_OMCI_EXTPM_CTRL ctl = {.counters = NULL};

    setExtPmCtlData(ctl, omcipmP);

    if (bcm_omcipm_deleteEthFrameExtFilters(&ctl) != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("deleteEthFrameExtFilters() failed");
    }
}

/*****************************************************************************
*  FUNCTION:  omci_pm_getObjTypeCounterBufSize
*  PURPOSE:   Get counter data structure size.
*  PARAMETERS:
*      obj_Type - object oid.
*  RETURNS:
*      Counter data structure size.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omci_pm_getObjTypeCounterBufSize(UINT16 objType)
{
    UINT32 bufSize = 0;

    switch (objType)
    {
        case MDMOID_GEM_PORT_PM_HISTORY_DATA:
#ifdef ENABLE_ME_GEM_PMHD_9844
        case MDMOID_GEM_PORT_PM_HISTORY_DATA9844:
#endif /* ENABLE_ME_GEM_PMHD_9844 */
            bufSize = sizeof(BCM_OMCI_PM_GEM_PORT_COUNTER_64);
            break;
        case MDMOID_FEC_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_FEC_COUNTER);
            break;
        case MDMOID_X_GPON_TC_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_XGTC_COUNTER);
            break;
        case MDMOID_X_GPON_DS_MGMT_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_XG_DSMGMT_COUNTER);
            break;
        case MDMOID_X_GPON_US_MGMT_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_XG_USMGMT_COUNTER);
            break;
        case MDMOID_ENHANCED_FEC_PM_HD:
            bufSize = sizeof(BCM_OMCI_PM_EFEC_COUNTER);
            break;
        case MDMOID_ENHANCED_TC_PM_HD:
            bufSize = sizeof(BCM_OMCI_PM_ETC_COUNTER);
            break;
        case MDMOID_ETHERNET_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_ETHERNET_COUNTER);
            break;
        case MDMOID_ETHERNET_PM_HISTORY_DATA2:
            bufSize = sizeof(BCM_OMCI_PM_ETHERNET_2_COUNTER);
            break;
        case MDMOID_ETHERNET_PM_HISTORY_DATA3:
            bufSize = sizeof(BCM_OMCI_PM_ETHERNET_3_COUNTER);
            break;
        case MDMOID_DOWNSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_ETHERNET_UPDN_COUNTER);
            break;
        case MDMOID_UPSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_ETHERNET_UPDN_COUNTER);
            break;
        case MDMOID_MOCA_ETHERNET_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_MOCA_ETHERNET_COUNTER);
            break;
        case MDMOID_MOCA_INTERFACE_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_MOCA_INTERFACE_COUNTER);
            break;
        case MDMOID_GAL_ETHERNET_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_GAL_ETHERNET_COUNTER);
            break;
        case MDMOID_RTP_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_RTP_COUNTER);
            break;
        case MDMOID_IP_HOST_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_IP_HOST_COUNTER);
            break;
        case MDMOID_MAC_BRIDGE_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_MAC_BRIDGE_COUNTER);
            break;
        case MDMOID_MAC_BRIDGE_PORT_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_MAC_BRIDGE_PORT_COUNTER);
            break;
        case MDMOID_ETHERNET_FRAME_EXTENDED_PM:
            bufSize = sizeof(BCM_OMCI_PM_ETHERNET_UPDN_COUNTER);
            break;
        case MDMOID_ETHERNET_FRAME_EXTENDED_PM64_BIT:
            bufSize = sizeof(BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64);
            break;
        case MDMOID_ENERGY_CONSUMPTION_PM_HISTORY_DATA:
            bufSize = sizeof(BCM_OMCI_PM_ENERGY_COUNTER);
            break;
        default:
            omciLog_error("Invalid objType: %d", objType);
            break;
    }

    return bufSize;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_findEntryById
*  PURPOSE:   Find whether a given pm entry exists.
*  PARAMETERS:
*      obj_Type - object oid.
*      obj_ID - object ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_pm_findEntryById(UINT16 obj_Type, UINT16 obj_ID)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_NOT_FOUND;
    BCM_OMCIPM_ENTRY *omcipmEntry = BCM_COMMON_LL_GET_HEAD(omcipmLL);

    // Loop until specified entry is found or end-of-list.
    while (omcipmEntry != NULL)
    {
        // Test for specified entry.
        if ((omcipmEntry->omcipm.objType == (UINT16)obj_Type) &&
            (omcipmEntry->omcipm.objID == obj_ID))
        {
            pmRet = OMCI_PM_STATUS_SUCCESS;
            // Specified entry found.
            break;
        }

        // Get list's next entry.
        omcipmEntry = BCM_COMMON_LL_GET_NEXT(omcipmEntry);
    }

    return pmRet;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_create
*  PURPOSE:   Create a pm entry.
*  PARAMETERS:
*      obj_Type - object oid.
*      obj_ID - object ME id.
*      port_ID - physical port id.
*      threshold_ID - threshold id.
*  RETURNS:
*      OMCI_PM_STATUS.
*  NOTES:
*      This function is used by the Classical PM objects only.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_pm_create(UINT16 obj_Type, UINT16 obj_ID,
  UINT16 port_ID, UINT16 threshold_ID)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    BCM_OMCIPM_ENTRY *omcipmEntryPtr = NULL;

    // Allocate a new OMCI PM entry & test result.
    omcipmEntryPtr = pm_allocEntry(obj_Type, obj_ID, port_ID, threshold_ID);
    if (omcipmEntryPtr != NULL)
    {
        /* Add new omcipmEntry to linked-list. */
        /* coverity[copy_paste_error] */
        BCM_COMMON_LL_INSERT(&omcipmLL, omcipmEntryPtr, LL_POSITION_BEFORE,
          (BCM_OMCIPM_ENTRY*)BCM_COMMON_LL_GET_HEAD(omcipmLL));

        /* Poll immediately to establish the baseline counters. */
        omci_pm_poll(omcipmEntryPtr);
    }
    else
    {
        // Signal entry-not-found error.
        omciLog_error("pm_allocEntry() failed, oidMeId(%u,%u), port:%d",
          obj_Type, obj_ID, port_ID);
        pmRet = OMCI_PM_STATUS_ERROR;
    }

    return pmRet;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_delete
*  PURPOSE:   Delete a pm entry.
*  PARAMETERS:
*      obj_Type - object oid.
*      obj_ID - object ME id.
*  RETURNS:
*      OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_pm_delete(UINT16 obj_Type, UINT16 obj_ID)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    BCM_OMCIPM_ENTRY *omcipmEntry = NULL;

    // Find specified omcipmEntry by oid and object ID & test result.
    omcipmEntry = pm_findEntryById(obj_Type, obj_ID);
    if (omcipmEntry != NULL)
    {
        // Release allocated memory.
        pm_freeEntry(omcipmEntry);
    }
    else
    {
        // Signal entry-not-found error.
        omciLog_error("pm_findEntryById() failed, oidMeId(%u,%u)",
          obj_Type, obj_ID);
        pmRet = OMCI_PM_STATUS_NOT_FOUND;
    }

    return pmRet;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_get
*  PURPOSE:   Get a pm entry data.
*  PARAMETERS:
*      obj_Type - object oid.
*      obj_ID - object ME id.
*      currentDataFlag - current flag.
*  RETURNS:
*      Pointer to the pm entry data.
*  NOTES:
*      None.
*****************************************************************************/
void* omci_pm_get(UINT16 obj_Type, UINT16 obj_ID, UINT16 currentDataFlag)
{
    void *dataPtr = NULL;
    BCM_OMCIPM_ENTRY *omcipmEntry = NULL;
    UINT8 dataArrayIndex = 0;

    // Find specified omcipmEntry by oid and object ID & test result.
    omcipmEntry = pm_findEntryById(obj_Type, obj_ID);
    if (omcipmEntry != NULL)
    {
        // Test for get/get_current request.
        // continuous accumulation always return current
        if (isExtPmType(omcipmEntry->omcipm.objType) &&
          (isExtPmContAccum(omcipmEntry->omcipm.controlFields) == TRUE))
        {
            // Read current entry's counters.
            omci_pm_poll(omcipmEntry);

            // Setup array index for current stats.
            dataArrayIndex = 0;
        }
        else if (currentDataFlag == TRUE)
        {
            // Read current entry's counters.
            omci_pm_poll(omcipmEntry);

            // Setup array index for current stats.
            dataArrayIndex = omci_pm_getIntervalCounter() & 1;
        }
        else
        {
            // Setup array index for saved stats.
            dataArrayIndex = (omci_pm_getIntervalCounter() + 1) & 1;
        }

        // Setup appropriate data array pointer.
        dataPtr = omcipmEntry->pm[dataArrayIndex];
    }
    else
    {
        // Signal entry-not-found error.
        dataPtr = NULL;
    }

    return dataPtr;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_set
*  PURPOSE:   Set a pm entry.
*  PARAMETERS:
*      obj_Type - object oid.
*      obj_ID - object ME id.
*      threshold_ID - threshold id.
*  RETURNS:
*      OMCI_PM_STATUS_SUCCESS if object set, OMCI_PM_STATUS_NOT_FOUND
*      if not.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_pm_set(UINT16 obj_Type, UINT16 obj_ID,
  UINT16 threshold_ID)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    BCM_OMCIPM_ENTRY *omcipmEntry = NULL;

    // Find specified omcipmEntry by oid and object ID & test result.
    omcipmEntry = pm_findEntryById(obj_Type, obj_ID);

    // Test for valid entry.
    if (omcipmEntry != NULL)
    {
        // Set threshold ID in entry.
        omcipmEntry->omcipm.thresholdID = threshold_ID;

        // Signal success.
        pmRet = OMCI_PM_STATUS_SUCCESS;
    }
    else
    {
        // Signal entry-not-found error.
        omciLog_error("omci_pm_set: Could not find OMCI PM entry "
          "oidMeId(%u,%u)",
          obj_Type, obj_ID);
        pmRet = OMCI_PM_STATUS_NOT_FOUND;
    }

    return pmRet;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_initStatBuffers
*  PURPOSE:   Init pm entry data buffer.
*  PARAMETERS:
*      intervalCounter - interval counter.
*      resetBase - TRUE: initialize the base stats, FALSE: otherwise.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_initStatBuffers(UINT8 intervalCounter, UBOOL8 resetBase)
{
    BCM_OMCIPM_ENTRY *omcipmEntry = NULL;
    UINT32 bufSize;

    // Get omcipmEntry linked-list 1st item.
    omcipmEntry = BCM_COMMON_LL_GET_HEAD(omcipmLL);

    // Loop until every linked-list item examined.
    while (omcipmEntry != NULL)
    {
        bufSize = omci_pm_getObjTypeCounterBufSize(omcipmEntry->omcipm.objType);
        if (bufSize != 0)
        {
            if (isExtPmType(omcipmEntry->omcipm.objType))
            {
                /* Skip memset() if continuous accumulation enabled. */
                if (isExtPmContAccum(omcipmEntry->omcipm.controlFields) == FALSE)
                {
                    memset(omcipmEntry->pm[intervalCounter & 1], 0x0, bufSize);
                }
            }
            else
            {
                memset(omcipmEntry->pm[intervalCounter & 1], 0x0, bufSize);
            }

            if (omci_alarm_isEmpty(omcipmEntry->reportedAlarmBits,
              BCM_ALARM_BYTE_NUM_MAX) != TRUE)
            {
                // Send OLT an alarm clear message with all reported alarm bits.
                omci_th_send_alarm(omcipmEntry, 0, FALSE);
            }
        }

        if (resetBase == TRUE)
        {
            omcipmEntry->initBaseFlag = 0;
        }

        // Get next linked-list item (if any).
        omcipmEntry = BCM_COMMON_LL_GET_NEXT(omcipmEntry);
    }
}

/*****************************************************************************
*  FUNCTION:  initExtPmEntryStatBuf
*  PURPOSE:   Init Extended PM entry stat buffer.
*  PARAMETERS:
*      omcipmEntry - pointer to the pm entry.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initExtPmEntryStatBuf(BCM_OMCIPM_ENTRY *omcipmEntry)
{
    UINT32 bufSize;
    UINT32 idx;

    bufSize = omci_pm_getObjTypeCounterBufSize(omcipmEntry->omcipm.objType);
    if (bufSize > 0)
    {
        for (idx = OMCIPM_COUNTER_TYPE_A; idx < OMCIPM_COUNTER_TYPE_MAX; idx++)
        {
            if (omcipmEntry->pm[idx] != NULL)
            {
                memset(omcipmEntry->pm[idx], 0x0, bufSize);
            }
        }
    }

    omcipmEntry->initBaseFlag = 0;

    omciLog_debug("objType=%u, objId=%u, portID=%u, bufSize=%u",
      omcipmEntry->omcipm.objType,
      omcipmEntry->omcipm.objID,
      omcipmEntry->omcipm.portID,
      bufSize);
}

/*****************************************************************************
*  FUNCTION:  omci_pm_releaseAll
*  PURPOSE:   Release all pm entries.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_releaseAll(void)
{
    BCM_OMCIPM_ENTRY *omcipmEntry = NULL;
    BCM_OMCIPM_ENTRY *nextOmcipmEntry = NULL;

    // Get 1st entry (if any).
    omcipmEntry = BCM_COMMON_LL_GET_HEAD(omcipmLL);

    // Loop until all entries are released (including stat buffers)
    while (omcipmEntry != NULL)
    {
        // Get list's next entry.
        nextOmcipmEntry = BCM_COMMON_LL_GET_NEXT(omcipmEntry);

        // Free current entry.
        pm_freeEntry(omcipmEntry);

        // Setup list's next entry.
        omcipmEntry = nextOmcipmEntry;
    }

    // Re-initialize head and tail to NULL
    BCM_COMMON_LL_INIT(&omcipmLL);
}

/*****************************************************************************
*  FUNCTION:  omci_pm_getListPtr
*  PURPOSE:   Get the pm entry linked list.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Pointer to the linked list.
*  NOTES:
*      None.
*****************************************************************************/
BCM_COMMON_LLIST* omci_pm_getListPtr(void)
{
    // Return pm entry linked-list.
    return &omcipmLL;
}

/*****************************************************************************
*  FUNCTION:  set_extPm_entry
*  PURPOSE:   Set an extended PM entry.
*  PARAMETERS:
*      omcipmEntry - pointer to the pm entry.
*      control - control field.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void set_extPm_entry(BCM_OMCIPM_ENTRY *omcipmEntry, UINT8 *control,
  UINT16 portId, UINT8 tpType)
{
    UINT32 bufSize;

    omcipmEntry->omcipm.thresholdID = getExtPmThrId(control);
    omcipmEntry->omcipm.parentMeClass = getExtPmParentMeClass(control);
    omcipmEntry->omcipm.parentMeInstance = getExtPmParentMeInst(control);
    omcipmEntry->omcipm.accumulationDisable = getExtPmAccumDisable(control);
    omcipmEntry->omcipm.tcaDisable = getExtPmTcaDisable(control);
    omcipmEntry->omcipm.controlFields = getExtPmCtlFields(control);
    omcipmEntry->omcipm.tci = getExtPmTci(control);
    omcipmEntry->omcipm.portID = portId;
    omcipmEntry->omcipm.tpType = tpType;

    omciLog_notice("EXT PM: thrID=0x%02x, PClass=0x%02x, PInst=0x%02x, "
      "accDis=0x%02x, tcaDis=0x%02x, ctrl=0x%02x, tci=0x%02x\n",
      omcipmEntry->omcipm.thresholdID,
      omcipmEntry->omcipm.parentMeClass,
      omcipmEntry->omcipm.parentMeInstance,
      omcipmEntry->omcipm.accumulationDisable,
      omcipmEntry->omcipm.tcaDisable,
      omcipmEntry->omcipm.controlFields,
      omcipmEntry->omcipm.tci);

    /* Test for valid control block. */
    if (omci_pm_validateExtPmPort(&(omcipmEntry->omcipm)) != TRUE)
    {
        omciLog_error("omci_pm_validateExtPmPort(): not a valid port, "
          "instance=%d parentClass=%d tpType=%d, parentInst=%d, portId=%d",
          omcipmEntry->omcipm.objID,
          omcipmEntry->omcipm.parentMeClass,
          omcipmEntry->omcipm.tpType,
          omcipmEntry->omcipm.parentMeInstance,
          omcipmEntry->omcipm.portID);
    }

    /* Global clear. */
    if (omcipmEntry->omcipm.accumulationDisable & (1 << 15))
    {
        bufSize = omci_pm_getObjTypeCounterBufSize(omcipmEntry->omcipm.objType);
        memset(omcipmEntry->pm[0], 0x0, bufSize);
        memset(omcipmEntry->pm[1], 0x0, bufSize);
        omcipmEntry->initBaseFlag = 0;

        omci_th_send_alarm(omcipmEntry, 0, FALSE);

        /* Poll immediately to establish the baseline counters. */
        omci_pm_poll(omcipmEntry);
    }
}

/*****************************************************************************
*  FUNCTION:  omci_extPm_create
*  PURPOSE:   Create an extended PM entry.
*  PARAMETERS:
*      obj_Type - object oid.
*      obj_ID - object ME id.
*      control - control field.
*      portId - physical port ID.
*      tpType - termination point type.
*  RETURNS:
*      OMCI_PM_STATUS_SUCCESS if object allocated, OMCI_PM_STATUS_ERROR if not.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_extPm_create(UINT16 obj_Type, UINT16 obj_ID,
  UINT8 *control, UINT16 portId, UINT8 tpType)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    BCM_OMCIPM_ENTRY *omcipmEntry = NULL;

    // Allocate a new OMCI PM entry & test result.
    omcipmEntry = pm_allocEntry(obj_Type, obj_ID, 0, 0);

    if (omcipmEntry != NULL)
    {
        set_extPm_entry(omcipmEntry, control, portId, tpType);
        /* Add new omcipmEntry to linked-list. */
        /* coverity[copy_paste_error] */
        BCM_COMMON_LL_INSERT(&omcipmLL, omcipmEntry, LL_POSITION_BEFORE,
          (BCM_OMCIPM_ENTRY*)BCM_COMMON_LL_GET_HEAD(omcipmLL));

        if (isLLExtPmFilterNeeded(omcipmEntry->omcipm.controlFields,
          omcipmEntry->omcipm.tpType) == TRUE)
        {
            createLLEthFrameExtFilters(&(omcipmEntry->omcipm));
        }

        /* Poll immediately to establish the baseline counters. */
        omci_pm_poll(omcipmEntry);
    }
    else
    {
        // Signal entry-not-found error.
        omciLog_error("pm_allocEntry() failed for oidMeId(%u,%u)",
          obj_Type, obj_ID);
        pmRet = OMCI_PM_STATUS_ERROR;
    }

    return pmRet;
}

/*****************************************************************************
*  FUNCTION:  omci_extPm_set
*  PURPOSE:   Set an extended PM entry.
*  PARAMETERS:
*      obj_Type - object oid.
*      obj_ID - object ME id.
*      control - control field.
*  RETURNS:
*      OMCI_PM_STATUS_SUCCESS if object set, OMCI_PM_STATUS_NOT_FOUND if not.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_extPm_set(UINT16 obj_Type, UINT16 obj_ID,
  UINT8 *control, UINT16 portId, UINT8 tpType)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    BCM_OMCIPM_ENTRY *omcipmEntry = NULL;
    UBOOL8 isCtrlFieldsUpdated = FALSE;
    UBOOL8 isGlobalDisableToEnable = FALSE;

    // Find specified omcipmEntry by oid and object ID & test result.
    omcipmEntry = pm_findEntryById(obj_Type, obj_ID);

    // Test for valid entry.
    if (omcipmEntry != NULL)
    {
        /* Check if controlfields is updated. */
        if (omcipmEntry->omcipm.controlFields != getExtPmCtlFields(control))
        {
            isCtrlFieldsUpdated = TRUE;
            /* Clear collected counters if controlfields is updated. */
            initExtPmEntryStatBuf(omcipmEntry);
        }

        if ((omcipmEntry->omcipm.accumulationDisable & EXTPM_GLOBAL_DISABLE)
          && !(getExtPmAccumDisable(control) & EXTPM_GLOBAL_DISABLE))
        {
            /* From disable to enable. */
            isGlobalDisableToEnable = TRUE;
        }

        /* Delete original filter if controlfields is updated. */
        if ((isLLExtPmFilterNeeded(omcipmEntry->omcipm.controlFields,
          omcipmEntry->omcipm.tpType) == TRUE) &&
          (isCtrlFieldsUpdated == TRUE))
        {
            deleteLLEthFrameExtFilters(&(omcipmEntry->omcipm));
        }

        set_extPm_entry(omcipmEntry, control, portId, tpType);

        if (isCtrlFieldsUpdated == TRUE)
        {
            /* Create new filter if controlfields is updated. */
            if (isLLExtPmFilterNeeded(omcipmEntry->omcipm.controlFields,
              omcipmEntry->omcipm.tpType) == TRUE)
            {
                createLLEthFrameExtFilters(&(omcipmEntry->omcipm));
            }

            /* Poll immediately to establish the baseline counters. */
            omci_pm_poll(omcipmEntry);
        }
        else if (isGlobalDisableToEnable == TRUE)
        {
            /* Poll immediately to establish the baseline counters. */
            omci_pm_poll(omcipmEntry);
        }

        // Signal success.
        pmRet = OMCI_PM_STATUS_SUCCESS;
    }
    else
    {
        // Signal entry-not-found error.
        omciLog_error("pm_findEntryById() failed, oidMeId(%u,%u)",
          obj_Type, obj_ID);
        pmRet = OMCI_PM_STATUS_NOT_FOUND;
    }

    return pmRet;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_dumpSinglePmEntry
*  PURPOSE:   Dump one PM entry stat buffer (base, active, and history bins).
*  PARAMETERS:
*      pmEntryP - pointer to the pm entry.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_dumpSinglePmEntry(BCM_OMCIPM_ENTRY *pmEntryP)
{
    UINT16 meOid = pmEntryP->omcipm.objType;
    UINT16 pmClassId = omci_pm_oidToPmClass(meOid);
    BCM_OMCI_PM_SCHEMA *schemaP = NULL;
    UINT32 paramNum = 0;
    UINT32 intervalCounter = omci_pm_getIntervalCounter();
    void *baseStatP = NULL;
    void *actStatP = NULL;
    void *histStatP = NULL;
    UINT32 idx;
    OmciMdmOidClassId_t info = {0};
    UINT16 meClass = 0;
    omciMeInfo_t *meInfoP = NULL;

    pmClassId = omci_pm_oidToPmClass(meOid);
    if (pmClassId >= BCM_OMCI_PM_CLASS_MAX)
    {
        omciLog_error("Invalid meOid=%d", meOid);
        return;
    }

    info.mdmOid = meOid;
    omciUtl_oidToClassId(&info);
    meClass = info.classId;
    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP == NULL)
    {
        omciLog_error("Invalid meOid=%d", meOid);
        return;
    }

    schemaP = getOmciPmSchema(pmClassId);
    paramNum = getOmciPmStatSize(pmClassId);
    if ((schemaP == NULL) || (paramNum == 0))
    {
        pmPrintf("\n%s ME (%u), oidMeId(%d, %u), no PM schema, skip\n",
          meInfoP->name, meClass,
          meOid, pmEntryP->omcipm.objID);
        return;
    }

    baseStatP = (void*)pmEntryP->pm[OMCIPM_COUNTER_TYPE_BASE];
    actStatP = (void*)pmEntryP->pm[intervalCounter & 1];
    histStatP = (void*)pmEntryP->pm[(intervalCounter + 1) & 1];

    pmPrintf("\n%s ME (%u), oidMeId(%d, %u), controlFields=0x%x, "
      "tci=0x%x, handle=0x%" PRIx64 ":\n",
      meInfoP->name, meClass, meOid, pmEntryP->omcipm.objID,
      pmEntryP->omcipm.controlFields, pmEntryP->omcipm.tci,
      pmEntryP->omcipm.handle);

    for (idx = 0; idx < paramNum; idx++, schemaP++)
    {
        /* 32-bit counter handling. */
        if (schemaP->size == sizeof(UINT32))
        {
            UINT32 *counterValP = NULL;

            /* Active bin. */
            counterValP = getCounterVal32bit(actStatP, schemaP->offset);
            pmPrintf("%-20.20s (A:%20u) ", schemaP->name, *counterValP);
            /* History bin. */
            counterValP = getCounterVal32bit(histStatP, schemaP->offset);
            pmPrintf("(H:%20u) ", *counterValP);
            /* Base bin. */
            counterValP = getCounterVal32bit(baseStatP, schemaP->offset);
            pmPrintf("(B:%20u)\n", *counterValP);
        }
        /* 64-bit counter handling. */
        else if (schemaP->size == sizeof(UINT64))
        {
            UINT64 *counterValP = NULL;

            /* Active bin. */
            counterValP = getCounterVal64bit(actStatP, schemaP->offset);
            pmPrintf("%-20.20s (A:%20" PRIu64 ") ",
                schemaP->name, *counterValP);
            /* History bin. */
            counterValP = getCounterVal64bit(histStatP, schemaP->offset);
            pmPrintf("(H:%20" PRIu64 ") ", *counterValP);
            /* Base bin. */
            counterValP = getCounterVal64bit(baseStatP, schemaP->offset);
            pmPrintf("(B:%20" PRIu64 ")\n", *counterValP);
        }
        else
        {
            omciLog_error("Invalid PM counter, idx:%d, "
              "name:%s, size:%d, offset:%d",
              idx,
              schemaP->name, schemaP->size, schemaP->offset);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omci_pm_counter_dumpAll
*  PURPOSE:   Dump counters in all PM entries.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      Only display PM entries with schema support.
*****************************************************************************/
void omci_pm_counter_dumpAll(void)
{
    BCM_OMCIPM_ENTRY *omcipmEntry = NULL;

    pmPrintf("\n-----------------------------------------------------\n");
    pmPrintf("PM counters: \n");

    omcipmEntry = BCM_COMMON_LL_GET_HEAD(omcipmLL);

    while (omcipmEntry != NULL)
    {
        omci_pm_dumpSinglePmEntry(omcipmEntry);
        omcipmEntry = BCM_COMMON_LL_GET_NEXT(omcipmEntry);
    }

    pmPrintf("-----------------------------------------------------\n");
}
