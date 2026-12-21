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
*      OMCI PM lib alarm functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "ethswctl_api.h"
#include "gponctl_api.h"
#include "bcm_optrx.h"

#include "omci_pm_priv.h"
#include "omci_ipc.h"
#include "owrut_api.h"


/* ---- Private Constants and Types --------------------------------------- */

/*
 * OMCI ANI-G ME definition:
 * Optical threshold (1 byte) in 0.5 dB increments.
 * Optical level (2 bytes) with 0.002 dB granularity.
 */
#define ANIG_OPTICAL_THR_UNIT_FACTOR 250


/* ---- Macro API definitions --------------------------------------------- */

/*
 * Rx threshold definition: valid values are -127 dBm (coded as 254) to
 * 0 dBm (coded as 0) in 0.5 dB increments. For example,
 *    0 dBM ---   0 (0x00)
 *   -1 dBM ---   2 (0x02)
 *   -5 dBM ---  10 (0x0A)
 *  -10 dBM ---  20 (0x14)
 * -127 dBM --- 254 (0xFE)
 */
#define RX_THR_CONV(thr) ((SINT32)~(thr * ANIG_OPTICAL_THR_UNIT_FACTOR) + 1)

/*
 * Tx threshold definition: a 2s complement integer referred to 1 dBm.
 * Valid values are -64 dBm (coded as 128) to 63.5 dBm (coded as 127)
 * with 0.5 dB granularity. For example,
 *   60 dBM --- 120 (0x78)
 *    5 dBM ---  10 (0x0A)
 *    0 dBM ---   0 (0x00)
 *   -1 dBM --- 254 (0xFE)
 *   -5 dBM --- 246 (0xF6)
 *  -10 dBM --- 235 (0xEC)
 *  -60 dBM --- 136 (0x88)
 */
#define TX_THR_CONV(thr) \
  ((((UINT8)thr) < 0x80) ? ((SINT32)(thr * ANIG_OPTICAL_THR_UNIT_FACTOR)) : \
  ((SINT32)~((((UINT8)(~thr) + 1) * ANIG_OPTICAL_THR_UNIT_FACTOR)) + 1))

#define alarm_gpon_link_change() \
  omci_pm_sendIpcMsg(OMCI_IPC_GPON_LINK_STATUS_CHANGE)

#define setLineSpeed(i, state, speed, duplex, objId) \
{ \
    enetLineArray[i].linkState = state; \
    enetLineArray[i].lineSpeed = speed; \
    enetLineArray[i].lineDuplex = duplex; \
    enetLineArray[i].objectID = (UINT16)objId; \
    enetLineArray[i].updtPending = TRUE; \
}

#define clearUpdtFlag(i) enetLineArray[i].updtPending = FALSE

#define setIfReq(ir, id, pi) \
{ \
    memset(&ir, 0, sizeof(ir)); \
    memset(&id, 0, sizeof(id)); \
    ir.ifr_data = (char *)(&id); \
    omci_pm_getPptpUniIfName(pi, ir.ifr_name, sizeof(ir.ifr_name)); \
}

#define tempRawToPoint1Celsius(x)   (SINT16)(((x >> 8) & 0xff) * 10)
#define voltageRawToMVolt(x)        (x/10)
#define currentRawToUA(x)           (x*2)
#define powerRawToPoint1dBm(x)      ((x == 0) ? INT16_MIN : \
  omciUtl_pointOneMicroWattsTodB(x, 1) / 100)
#define isRawTrxDataSynced() \
  ((rawTrxData.biasCurrent != (UINT32)OMCI_DONT_CARE) ? TRUE : FALSE)


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

/*
 * Optical transceiver data polled most recently.
 * Initialize biasCurrent to OMCI_DONT_CARE, as the biasCurrent value
 * can not be negative.
 */
static OpticalTrxData rawTrxData = {0, 0, (UINT32)OMCI_DONT_CARE, 0, 0};
static BCM_OMCIPM_LINE_SENSE_REC enetLineArray[ETHERNET_PORT_MAX];
static BCM_ALARM_SOAK_REC alarmSoakArray[MAX_ALARM_SOAK_LIST];
static UINT16 alarmTotalNumber = 0;
static int enetFd = -1;

/* Debug data. */
static UBOOL8 debugAlarmFlag = FALSE;
static BCM_Ploam_EventStatusInfo debugEventStatusInfo;
static BCM_Ploam_AlarmStatusInfo debugAlarmStatusInfo;
static BCM_PloamGemEncryptUpd debugGemEncryptInfo;
static struct ethswctl_data debugEthUniData;

/* Alarm mapping from PLOAM level to OMCI Wrapper API level. */
static UINT32 alarmMap[] =
{
    0,                  /* BCM_PLOAM_ALARM_ID_APC_FAIL  (1<<0) */
    TC_ALARM_ID_LOS,    /* BCM_PLOAM_ALARM_ID_LOS       (1<<1) */
    0,                  /* BCM_PLOAM_ALARM_ID_LOL       (1<<2) */
    TC_ALARM_ID_LOF,    /* BCM_PLOAM_ALARM_ID_LOF       (1<<3) */
    TC_ALARM_ID_LCDG,   /* BCM_PLOAM_ALARM_ID_LCDG      (1<<4) */
    TC_ALARM_ID_SF,     /* BCM_PLOAM_ALARM_ID_SF        (1<<5) */
    TC_ALARM_ID_SD,     /* BCM_PLOAM_ALARM_ID_SD        (1<<6) */
    TC_ALARM_ID_SUF,    /* BCM_PLOAM_ALARM_ID_SUF       (1<<7) */
    TC_ALARM_ID_MEM,    /* BCM_PLOAM_ALARM_ID_MEM       (1<<8) */
    TC_ALARM_ID_DACT,   /* BCM_PLOAM_ALARM_ID_DACT      (1<<9) */
    TC_ALARM_ID_DIS,    /* BCM_PLOAM_ALARM_ID_DIS       (1<<10) */
    TC_ALARM_ID_PEE,    /* BCM_PLOAM_ALARM_ID_PEE       (1<<11) */
};

static UINT32 alarmMapSize = sizeof(alarmMap)/sizeof(UINT32);


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omci_alarm_isEmpty
*  PURPOSE:   Check whether the alarm bitmap array is empty.
*  PARAMETERS:
*      alarmBitsP - pointer to the alarm bitmap array.
*      len - alarm bitmap length.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omci_alarm_isEmpty(UINT8 *alarmBitsP, UINT32 len)
{
    while (len--)
    {
        if (*alarmBitsP++) return FALSE;
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_debug_setFlag
*  PURPOSE:   Set alarm debug flag.
*  PARAMETERS:
*      alarmDebug - alarm debug flag enable/disable.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_alarm_debug_setFlag(UBOOL8 alarmDebug)
{
    debugAlarmFlag = alarmDebug;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_debug_setPonEvent
*  PURPOSE:   Set alarm debug PON event.
*  PARAMETERS:
*      eventBitmap - event bitmap.
*      eventMask - event mask.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_alarm_debug_setPonEvent(UINT32 eventBitmap, UINT32 eventMask)
{
    debugEventStatusInfo.eventBitmap = eventBitmap;
    debugEventStatusInfo.eventMask = eventMask;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_debug_setPonAlarm
*  PURPOSE:   Set alarm debug PON alarms.
*  PARAMETERS:
*      alarmStatusBitmap - alarm status bitmap.
*      alarmEventBitmap - alarm event bitmap.
*      alarmMaskBitmap - alarm mask bitmap.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_alarm_debug_setPonAlarm(UINT32 alarmStatusBitmap,
  UINT32 alarmEventBitmap, UINT32 alarmMaskBitmap)
{
    debugAlarmStatusInfo.alarmStatusBitmap = alarmStatusBitmap;
    debugAlarmStatusInfo.alarmEventBitmap = alarmEventBitmap;
    debugAlarmStatusInfo.alarmMaskBitmap = alarmMaskBitmap;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_debug_setEthUniState
*  PURPOSE:   Set alarm debug ETH UNI state.
*  PARAMETERS:
*      state - ETH UNI state, 1: up, 0: down.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_alarm_debug_setEthUniState(int state)
{
    debugEthUniData.op = state;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_debug_setGemEncryptInfo
*  PURPOSE:   Set alarm debug GEM encrypt info.
*  PARAMETERS:
*      state - ETH UNI state, 1: up, 0: down.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_alarm_debug_setGemEncryptInfo(UINT16 gemPortId, UBOOL8 encrypted)
{
    debugGemEncryptInfo.numOfEntries = 1;
    debugGemEncryptInfo.encryptState[0].gemPortId = gemPortId;
    debugGemEncryptInfo.encryptState[0].encrypted = encrypted;
}

/*****************************************************************************
*  FUNCTION:  omciIoctlWrap
*  PURPOSE:   Wrapper function for normal operation and debugging.
*  PARAMETERS:
*      fd - file descriptor.
*      req - ioctl req.
*      argp - pointer to ioctl argument.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static int omciIoctlWrap(int fd, int req, void *argp)
{
    int ret = 0;

    if (debugAlarmFlag == FALSE)
    {
        ret = omciUtil_ioctlWrap(fd, req, argp);
    }
    else
    {
        switch (req)
        {
            case SIOCGLINKSTATE:
            {
                struct ifreq *ifReq = (struct ifreq*)argp;

                memcpy(ifReq->ifr_data, &debugEthUniData,
                  sizeof(struct ethswctl_data));
                break;
            }
            case SIOCMIBINFO:
            {
                struct ifreq *ifReq = (struct ifreq*)argp;
                IOCTL_MIB_INFO *infoP = (IOCTL_MIB_INFO*)(ifReq->ifr_data);

                infoP->ulIfSpeed = SPEED_1000MBIT;
                break;
            }
            default:
                break;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_debug_setPonAlarm
*  PURPOSE:   Wrapper function for normal operation and debugging.
*  PARAMETERS:
*      infoP - pointer to event status.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
int gponCtl_getEventStatusWrap(BCM_Ploam_EventStatusInfo *infoP)
{
    int ret = 0;

    if (debugAlarmFlag == FALSE)
    {
        ret = gponCtl_getEventStatus(infoP);
    }
    else
    {
        memcpy(infoP, &debugEventStatusInfo,
          sizeof(BCM_Ploam_EventStatusInfo));
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  gponCtl_getAlarmStatusWrap
*  PURPOSE:   Wrapper function for normal operation and debugging.
*  PARAMETERS:
*      infoP - pointer to alarm status.
*  RETURNS:
*      int.
*  NOTES:
*      None.
*****************************************************************************/
int gponCtl_getAlarmStatusWrap(BCM_Ploam_AlarmStatusInfo *infoP)
{
    int ret = 0;

    if (debugAlarmFlag == FALSE)
    {
        ret = gponCtl_getAlarmStatus(infoP);
    }
    else
    {
        memcpy(infoP, &debugAlarmStatusInfo,
          sizeof(BCM_Ploam_AlarmStatusInfo));
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_getEncryptStateUpdateWrap
*  PURPOSE:   Wrapper function for normal operation and debugging.
*  PARAMETERS:
*      infoP - pointer to GEM port encryption info.
*  RETURNS:
*      int.
*  NOTES:
*      None.
*****************************************************************************/
int omci_alarm_getEncryptStateUpdateWrap(BCM_PloamGemEncryptUpd *infoP)
{
    int ret = 0;

    if (debugAlarmFlag == FALSE)
    {
        ret = gponCtl_getEncryptStateUpdate(infoP);
    }
    else
    {
        memcpy(infoP, &debugGemEncryptInfo, sizeof(BCM_PloamGemEncryptUpd));
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  alarm_data_reset
*  PURPOSE:   Clear the tables for ETH UNI status and soaked alarms.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void alarm_data_reset(void)
{
    memset(enetLineArray, 0, sizeof(enetLineArray));
    memset(alarmSoakArray, 0, sizeof(alarmSoakArray));
}

/*****************************************************************************
*  FUNCTION:  alarm_testDuplication
*  PURPOSE:   Check whether the given alarm is already listed.
*  PARAMETERS:
*      class_ID - object id.
*      obj_ID - ME id.
*      alarm_Num - alarm number (0-based).
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 alarm_testDuplication(UINT16 class_ID, UINT16 obj_ID,
  UINT16 alarm_Num)
{
    UBOOL8 ret = FALSE;
    BCM_OMCIPM_ALARM_ENTRY *alarmEntryPtr = NULL;
    BCM_COMMON_LLIST *pNonTcaList = omci_alarm_getNonTcaListPtr();

    if (pNonTcaList == NULL)
    {
        omciLog_error("Invalid Head of non TCA alarm link-list");
        return ret;
    }

    alarmEntryPtr = omci_alarm_get(pNonTcaList, class_ID, obj_ID);

    if (alarmEntryPtr != NULL)
    {
        // Test for alarm not previously reported.
        if (testAlarmBit(alarmEntryPtr->alarmBitmap, alarm_Num) == 0)
        {
            setAlarmBit(alarmEntryPtr->alarmBitmap, alarm_Num);
            // Send new alarm for object already listed.
            omci_alarm_send(class_ID, obj_ID,
              alarmEntryPtr->alarmBitmap);
        }

        // Add new alarm bits
        setAlarmBit(alarmEntryPtr->alarmBitmap, alarm_Num);

        // Signal duplicate.
        ret = TRUE;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  alarm_addNonTca
*  PURPOSE:   Add alarm to non-TCA list & send alarm to the OLT.
*  PARAMETERS:
*      class_ID - object id.
*      obj_ID - ME id.
*      alarm_Num - alarm number (0-based).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void alarm_addNonTca(UINT16 class_ID, UINT16 obj_ID,
  UINT16 alarm_Num)
{
    BCM_COMMON_LLIST *pNonTcaList = omci_alarm_getNonTcaListPtr();
    UINT8 alarmBitmap[BCM_ALARM_BYTE_NUM_MAX] = {0};

    // Test for duplicate alarm already listed.
    if (alarm_testDuplication(class_ID, obj_ID, alarm_Num) == FALSE)
    {
        initAlarmBits(alarmBitmap);
        setAlarmBit(alarmBitmap, alarm_Num);
        // Attempt to create entry.
        if (omci_alarm_create(pNonTcaList, class_ID, obj_ID, alarmBitmap)
          == OMCI_PM_STATUS_SUCCESS)
        {
            // Send new alarm for object already listed.
            omci_alarm_send(class_ID, obj_ID, alarmBitmap);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  alarm_deleteNonTca
*  PURPOSE:   Remove alarm from non-TCA list.
*  PARAMETERS:
*      class_ID - object id.
*      obj_ID - ME id.
*      alarm_Num - alarm number (0-based).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void alarm_deleteNonTca(UINT16 class_ID, UINT16 obj_ID,
  UINT16 alarm_Num)
{
    BCM_OMCIPM_ALARM_ENTRY *alarmEntryPtr = NULL;
    BCM_COMMON_LLIST *pNonTcaList = omci_alarm_getNonTcaListPtr();

    alarmEntryPtr = omci_alarm_get(pNonTcaList, class_ID, obj_ID);

    if (alarmEntryPtr != NULL)
    {
        // Clear alarm bit.
        clearAlarmBit(alarmEntryPtr->alarmBitmap, alarm_Num);

        // Send closing alarm for object already listed.
        omci_alarm_send(class_ID, obj_ID, alarmEntryPtr->alarmBitmap);

        // Test if all object's alarms clear.
        if (omciUtl_isBufEmpty(alarmEntryPtr->alarmBitmap,
          BCM_ALARM_BYTE_NUM_MAX) == TRUE)
        {
            // Remove entry from list.
            (void)omci_alarm_delete(pNonTcaList, class_ID, obj_ID);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  alarm_soak
*  PURPOSE:   Process alarm soak.
*  PARAMETERS:
*      array_Index - alarm soak index.
*      obj_Type - object id.
*      obj_ID - ME id.
*      alarm_Num - alarm number (0-based).
*      alarm_SetFlag - alarm set/clear.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void alarm_soak(UINT16 array_Index, UINT16 obj_Type, UINT16 obj_ID,
  UINT16 alarm_Num, UINT8 alarm_SetFlag)
{
    time_t currentTime = time(NULL);

    // Test if alarm being set, not cleared.
    if (alarm_SetFlag != FALSE)
    {
        // refresh ARC timer under existing ARC.
        omci_arc_refresh_timer(obj_Type, obj_ID);
    }

    // Switch on current alarm soak state.
    switch (alarmSoakArray[array_Index].soakState)
    {
        case ALARM_SOAK_IDLE:
            // Test for new alarm.
            if (alarm_SetFlag == TRUE)
            {
                // Test for GPON alarms which are already soaked.
                // Send alarm immediately.
                if ((array_Index == ALARM_SOAK_GPON_SF) ||
                  (array_Index == ALARM_SOAK_GPON_SD))
                {
                    // Add alarm to non-TCA list & send alarm to OLT.
                    alarm_addNonTca(obj_Type, obj_ID, alarm_Num);

                    // Setup soak ACTIVE state.
                    alarmSoakArray[array_Index].soakState = ALARM_SOAK_ACTIVE;
                }
                else
                {
                    // Setup soak start time for new alarm.
                    alarmSoakArray[array_Index].soakStartTime = currentTime;

                    // Setup soak DECLARE state.
                    alarmSoakArray[array_Index].soakState = ALARM_SOAK_DECLARE;
                }
            }
            break;

        case ALARM_SOAK_ACTIVE:
            // Test for current alarm.
            if (alarm_SetFlag == FALSE)
            {
                // Test for GPON alarms which are already soaked.
                // Clear alarm immediately.
                if ((array_Index == ALARM_SOAK_GPON_SF) ||
                  (array_Index == ALARM_SOAK_GPON_SD))
                {
                    // Remove alarm from non-TCA list.
                    alarm_deleteNonTca(obj_Type, obj_ID, alarm_Num);

                    // Setup soak ACTIVE state.
                    alarmSoakArray[array_Index].soakState = ALARM_SOAK_IDLE;
                }
                else
                {
                    // Setup soak start time for new alarm.
                    alarmSoakArray[array_Index].soakStartTime = currentTime;

                    // Setup soak DECLARE state.
                    alarmSoakArray[array_Index].soakState = ALARM_SOAK_RETIRE;
                }
            }
            break;

        case ALARM_SOAK_DECLARE:
            // Test for new alarm soaking to declare.
            if (alarm_SetFlag == TRUE)
            {
                // Test soak start time for new alarm.
                if (currentTime > (alarmSoakArray[array_Index].soakStartTime +
                  BCM_SOAK_DECLARE_SECS))
                {
                    // Add alarm to non-TCA list & send alarm to OLT.
                    alarm_addNonTca(obj_Type, obj_ID, alarm_Num);

                    // Setup soak ACTIVE state.
                    alarmSoakArray[array_Index].soakState = ALARM_SOAK_ACTIVE;
                }
            }
            else
            {
                // Return to soak IDLE state,
                // alarm was not present long enough to notify OLT.
                alarmSoakArray[array_Index].soakState = ALARM_SOAK_IDLE;
            }
            break;

        case ALARM_SOAK_RETIRE:
            // Test for current alarm soaking to retire.
            if (alarm_SetFlag == FALSE)
            {
                // Test soak start time for new alarm.
                if (currentTime > (alarmSoakArray[array_Index].soakStartTime +
                  BCM_SOAK_RETIRE_SECS))
                {
                    // Remove alarm from non-TCA list.
                    alarm_deleteNonTca(obj_Type, obj_ID, alarm_Num);

                    // Setup soak ACTIVE state.
                    alarmSoakArray[array_Index].soakState = ALARM_SOAK_IDLE;
                }
            }
            else
            {
                // Return to soak ACTIVE state,
                // alarm was not clear long enough to consider retired.
                alarmSoakArray[array_Index].soakState = ALARM_SOAK_ACTIVE;
            }
            break;

        default:
            // Report error.
            omciLog_error("Invalid alarm soak state: %d",
              alarmSoakArray[array_Index].soakState);
            break;
    }
}

/*****************************************************************************
*  FUNCTION:  alarm_publish
*  PURPOSE:   Remap and publish the alarms for external modules to access.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void alarm_publish(BCM_Ploam_AlarmStatusInfo *ploamAlarmInfoP)
{
    UINT32 alarmBitMap = 0;
    UINT32 idx;
    OwSalUpdateParams salParams = {0};

    for (idx = 0; idx < alarmMapSize; idx++)
    {
        if ((ploamAlarmInfoP->alarmStatusBitmap & (1 << idx)) != 0)
        {
            alarmBitMap |= alarmMap[idx];
        }
    }

    salParams.tcLayerStatus.alarmMap = alarmBitMap;
    (void)_owsal_updateGen(OWSAL_UPDT_TCALARMS, NULL, &salParams);
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_getTotalNumber
*  PURPOSE:   Get total number of alarms.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Total number of alarms.
*  NOTES:
*      None.
*****************************************************************************/
UINT16 omci_alarm_getTotalNumber(void)
{
    // return alarm total number.
    return alarmTotalNumber;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_send
*  PURPOSE:   Generate and send OMCI alarm.
*  PARAMETERS:
*      objType - object id.
*      objID - ME id.
*      alarmMaskP - alarm bitmap array.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_alarm_send(UINT16 objType, UINT16 objID, UINT8 *alarmMaskP)
{
    // Test if object is under ARC alarm suppression.
    if (omci_arc_exist(objType, objID) == TRUE)
    {
        omciLog_notice("objType %d, objID %d is under ARC alarm suppression",
          objType, objID);
        return;
    }

    omci_pm_sendAlarm(objType, objID, alarmMaskP);
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_getFrozen
*  PURPOSE:   Get snapshot alarm entry based on sequence number.
*  PARAMETERS:
*      alarmIndex - alarm sequence number.
*  RETURNS:
*      Pointer to alarm entry.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCIPM_ALARM_ENTRY* omci_alarm_getFrozen(UINT16 alarmIndex)
{
    BCM_OMCIPM_ALARM_ENTRY *frozenEntry = NULL;
    BCM_COMMON_LLIST *pFrozenList = omci_alarm_getFrozenListPtr();

    frozenEntry = omci_alarm_getByIndex(pFrozenList, alarmIndex);

    // Return next entry on success, NULL on error.
    return frozenEntry;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_getFrozenAll
*  PURPOSE:   Get a snapshot of current alarms.
*  PARAMETERS:
*      arcFlag - 0: get all alarms regardless of ARC status; 1: get all
*        alarms not currently under ARC.
*  RETURNS:
*      Total number of alarms.
*  NOTES:
*      Freeze current alarms, count alarm entries (depending on ARC flag)
*      and lock alarm state.
*****************************************************************************/
UINT16 omci_alarm_getFrozenAll(UINT8 arcFlag)
{
    UBOOL8 addEntryFlag = TRUE;
    BCM_OMCIPM_ENTRY *omcipmEntry = NULL;
    BCM_OMCIPM_ALARM_ENTRY *nonTcaAlarmEntry = NULL;
    BCM_COMMON_LLIST *pFrozenList = omci_alarm_getFrozenListPtr();
    BCM_COMMON_LLIST *pNonTcaList = omci_alarm_getNonTcaListPtr();
    BCM_COMMON_LLIST *pPmList = omci_pm_getListPtr();

    // Release existing frozen alarm records (if any).
    omci_alarm_releaseByHeadList(pFrozenList);

    // Init alarm total number.
    alarmTotalNumber = 0;

    omcipmEntry = BCM_COMMON_LL_GET_HEAD(*pPmList);

    // Loop until PM entry end-of-list.
    while (omcipmEntry != NULL)
    {
        // Test for active alarm.
        if (omciUtl_isBufEmpty(omcipmEntry->reportedAlarmBits,
          BCM_ALARM_BYTE_NUM_MAX) != TRUE)
        {
            if (omci_alarm_create(pFrozenList,
              omcipmEntry->omcipm.objType,
              omcipmEntry->omcipm.objID,
              omcipmEntry->reportedAlarmBits) == OMCI_PM_STATUS_SUCCESS)
            {
                // Increment alarm total number.
                alarmTotalNumber++;
            }
        }

        // Get list's next entry.
        omcipmEntry = BCM_COMMON_LL_GET_NEXT(omcipmEntry);
    }

    nonTcaAlarmEntry = BCM_COMMON_LL_GET_HEAD(*pNonTcaList);

    // Loop until non-TCA alarm end-of-list.
    while (nonTcaAlarmEntry != NULL)
    {
        // Signal add entry by default.
        addEntryFlag = TRUE;

        // Test if OLT wants only non-ARC alarms.
        if (arcFlag != 0)
        {
            // Test if alarm's object is currently under ARC and ignore if so.
            addEntryFlag = (omci_arc_exist(nonTcaAlarmEntry->objectType,
              nonTcaAlarmEntry->objectID) == FALSE);
        }

        // Test if OLT wants only non-ARC alarms.
        if (addEntryFlag == TRUE)
        {
            // Attempt to create entry
            if (omci_alarm_create(pFrozenList,
              nonTcaAlarmEntry->objectType,
              nonTcaAlarmEntry->objectID,
              nonTcaAlarmEntry->alarmBitmap) == OMCI_PM_STATUS_SUCCESS)
            {
                // Increment alarm total number.
                alarmTotalNumber++;
            }
        }

        // Get list's next entry.
        nonTcaAlarmEntry = BCM_COMMON_LL_GET_NEXT(nonTcaAlarmEntry);
    }

    // Return alarm total number.
    return alarmTotalNumber;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_init
*  PURPOSE:   Initialize alarm module.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_alarm_init(void)
{
    if (enetFd >= 0)
    {
        close(enetFd);
        enetFd = -1;
    }

    // Attempt to open a basic socket for polling Ethernet ports.
    if ((enetFd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        omciLog_error("Cannot open basic socket for polling Ethernet ports");
        return OMCI_PM_STATUS_ERROR;
    }

    alarm_data_reset();

    return OMCI_PM_STATUS_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_poll_gpon
*  PURPOSE:   Poll GPON MAC status and soak the alarm.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omci_alarm_poll_gpon(void)
{
    BCM_Ploam_EventStatusInfo eventStatusInfo = {0};
    BCM_Ploam_AlarmStatusInfo alarmStatusInfo = {0};
    UINT32 maskedEventBitmap = 0;
    int result = 0;
    UBOOL8 isGponLinkChanged = FALSE;

    // Get GPON event status.
    if ((result = gponCtl_getEventStatusWrap(&eventStatusInfo)) != 0)
    {
        // Report error.
        omciLog_error("gponCtl_getEventStatus failed, ret = %d", result);
        return 0;
    }

    // Mask event bitmap.
    maskedEventBitmap =
      (eventStatusInfo.eventBitmap & ~eventStatusInfo.eventMask);

    // Test for ALARM event.
    if ((maskedEventBitmap & BCM_PLOAM_EVENT_ALARM) != 0)
    {
        // Attempt to get GPON alarm status.
        if ((result = gponCtl_getAlarmStatusWrap(&alarmStatusInfo)) == 0)
        {
            if (omci_pm_isAdminStateEnabled(MDMOID_ANI_G,
              omci_pm_getAniGMeId()))
            {
                // Test (and process) BCM_PLOAM_ALARM_ID_SF alarm.
                // NOTE: Alarm soaked in GPON driver.
                alarm_soak(ALARM_SOAK_GPON_SF, MDMOID_ANI_G,
                  omci_pm_getAniGMeId(), BCM_ALARM_ID_ANIG_SF_VAL,
                  ((alarmStatusInfo.alarmEventBitmap &
                  BCM_PLOAM_ALARM_ID_SF) != 0));

                // Test (and process) BCM_PLOAM_ALARM_ID_SF alarm.
                // NOTE: Alarm soaked in GPON driver.
                alarm_soak(ALARM_SOAK_GPON_SD, MDMOID_ANI_G,
                  omci_pm_getAniGMeId(), BCM_ALARM_ID_ANIG_SD_VAL,
                  ((alarmStatusInfo.alarmEventBitmap &
                  BCM_PLOAM_ALARM_ID_SD) != 0));
            }

            // Notify OMCID about link status change
            if (alarmStatusInfo.alarmEventBitmap &
              (BCM_PLOAM_ALARM_ID_LOS | BCM_PLOAM_ALARM_ID_LOL |
              BCM_PLOAM_ALARM_ID_LOF))
            {
                isGponLinkChanged = TRUE;
                alarm_gpon_link_change();
            }

            // Publish GPON alarm status.
            alarm_publish(&alarmStatusInfo);

        }
        else
        {
            // Report error.
            omciLog_error("gponCtl_getAlarmStatus failed, ret = %d",
              result);
        }
    }

    if ((isGponLinkChanged == FALSE) &&
      ((maskedEventBitmap & BCM_PLOAM_EVENT_GEM_STATE_CHANGE) != 0))
    {
        alarm_gpon_link_change();
    }

    return maskedEventBitmap;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_getEnetStatus
*  PURPOSE:   Get ETH UNI link status.
*  PARAMETERS:
*      portIndex - Ethernet port index.
*      omciSpeedP - pointer to speed in OMCI format.
*      omciDuplexP - pointer to duplex in OMCI format.
*  RETURNS:
*      Link state.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omci_alarm_getEnetStatus(UINT32 portIndex, UINT8 *omciSpeedP,
  UINT8 *omciDuplexP)
{
    int linkState = 0;
    struct ifreq ifReq = {0};
    struct ethswctl_data ifData = {0};
    UINT64 line_Speed = 0;
    UINT32 duplex_State = 0;
    IOCTL_MIB_INFO *portMibInfoPtr = NULL;

    *omciSpeedP = OMCI_LINE_SENSE_UNK;
    *omciDuplexP = OMCI_LINE_FULL_DUPLEX;

    setIfReq(ifReq, ifData, portIndex);

    // Get link-state through IOCTL & test for successful result.
    if (omciIoctlWrap(enetFd, SIOCGLINKSTATE, &ifReq) == 0)
    {
        // Read port's current link-state.
        linkState = *((int*)&ifData);
    }

    // Test for valid ENET connection, do not test sensed-type
    // unless link state is up.
    if (linkState == 0)
    {
        return linkState;
    }

    setIfReq(ifReq, ifData, portIndex);

    // Get link's sensed type through IOCTL.
    if (omciIoctlWrap(enetFd, SIOCMIBINFO, &ifReq) == 0)
    {
        // Setup MIB info pointer
        portMibInfoPtr = (IOCTL_MIB_INFO*)&ifData;

        // Setup sensed line speed on active port.
        line_Speed = portMibInfoPtr->ulIfSpeed;

        switch (line_Speed)
        {
            case SPEED_10MBIT:
                *omciSpeedP = OMCI_LINE_SENSE_10;
                break;
            case SPEED_100MBIT:
                *omciSpeedP = OMCI_LINE_SENSE_100;
                break;
            case SPEED_1000MBIT:
                *omciSpeedP = OMCI_LINE_SENSE_1000;
                break;
            case SPEED_2500MBIT:
                *omciSpeedP = OMCI_LINE_SENSE_2500;
                break;
            case SPEED_5000MBIT:
                *omciSpeedP = OMCI_LINE_SENSE_5000;
                break;
            case SPEED_10000MBIT:
                *omciSpeedP = OMCI_LINE_SENSE_10000;
                break;
            default:
                *omciSpeedP = OMCI_LINE_SENSE_UNK;
                break;
        }

        // Setup sensed line speed on active port.
        duplex_State = (UINT32)portMibInfoPtr->ulIfDuplex;

        *omciDuplexP = (duplex_State == 0) ?
          OMCI_LINE_HALF_DUPLEX : OMCI_LINE_FULL_DUPLEX;
    }

    return linkState;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_poll_enet
*  PURPOSE:   Poll Ethernet link status and soak the alarm.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Number of ETH ports in which the status to be updated in the OMCI MIB.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omci_alarm_poll_enet(void)
{
    UINT32 portIndex = 0;
    int linkState = 0;
    UINT8 lineSpeed = 0;
    UINT8 lineDuplex = 0;
    UINT32 pptpObjID = INVALID_OBJ_ID;
    UINT32 ethLanNum = omci_pm_getEthLanNum();
    UINT32 updatePendingNum = 0;

    if (ethLanNum > ETHERNET_PORT_MAX)
    {
        omciLog_error("ethLanNum (%u) exceeds ETHERNET_PORT_MAX (%u), clamping",
          ethLanNum, ETHERNET_PORT_MAX);
        ethLanNum = ETHERNET_PORT_MAX;
    }

    // Loop through Ethernet ports.
    for (portIndex = 0; portIndex < ethLanNum; portIndex++)
    {
        clearUpdtFlag(portIndex);

        // Test Ethernet PPTP's Administrative State.
        if (omci_pm_getOmciMaeEnetPortMeId(portIndex, &pptpObjID) == TRUE)
        {
            linkState = omci_alarm_getEnetStatus(portIndex,
              &lineSpeed, &lineDuplex);

            // Process alarm soak.
            alarm_soak(ALARM_SOAK_ENET_LOS_PORT0 + portIndex,
              MDMOID_PPTP_ETHERNET_UNI, pptpObjID,
              BCM_ALARM_ID_LOS_VAL, (linkState == 0));

            // Test if port record has not yet been initialized.
            if (enetLineArray[portIndex].initFlag == FALSE)
            {
                // Init line speed.
                setLineSpeed(portIndex, linkState, lineSpeed,
                  lineDuplex, pptpObjID);
                updatePendingNum++;

                // Set Init flag.
                enetLineArray[portIndex].initFlag = TRUE;
            }
            else
            {
                // Test current line speed against previous.
                if (enetLineArray[portIndex].lineSpeed != lineSpeed)
                {
                    // Set new line speed.
                    setLineSpeed(portIndex, linkState, lineSpeed,
                      lineDuplex, pptpObjID);
                    updatePendingNum++;
                }
            }
        }
    }

    return updatePendingNum;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_getEnetUpdtPendingArray
*  PURPOSE:   Get update-pending ARC array.
*  PARAMETERS:
*      num - array number.
*      objArrayP - pointer to the array.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_alarm_getEnetUpdtPendingArray(UINT32 arrayNum,
  BCM_OMCIPM_LINE_SENSE_REC *objArrayP)
{
    UINT32 portIndex = 0;
    UINT32 ethLanNum = omci_pm_getEthLanNum();
    BCM_OMCIPM_LINE_SENSE_REC *objEntryP = objArrayP;
    UINT32 copyNum = 0;

    if (ethLanNum > ETHERNET_PORT_MAX)
    {
        omciLog_error("ethLanNum (%u) exceeds ETHERNET_PORT_MAX (%u), clamping",
          ethLanNum, ETHERNET_PORT_MAX);
        ethLanNum = ETHERNET_PORT_MAX;
    }

    for (portIndex = 0; portIndex < ethLanNum; portIndex++)
    {
        if (enetLineArray[portIndex].updtPending == TRUE)
        {
            objEntryP->linkState = enetLineArray[portIndex].linkState;
            objEntryP->lineSpeed = enetLineArray[portIndex].lineSpeed;
            objEntryP->lineDuplex = enetLineArray[portIndex].lineDuplex;
            objEntryP->objectID = enetLineArray[portIndex].objectID;
            objEntryP->initFlag = enetLineArray[portIndex].initFlag;
            objEntryP++;
            if (++copyNum >= arrayNum)
            {
                break;
            }
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_poll_optical_signals
*  PURPOSE:   Poll optical transceiver parameters and soak the alarm.
*  PARAMETERS:
*      aniGParamsP - pointer to updated ANI-G parameters (output).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_alarm_poll_optical_signals(AniGOpticalParms_t *aniGParamsP)
{
    OpticalTrxData trxData = {0};
    SINT32 rxPower = 0, txPower = 0;
    UBOOL8 existed = FALSE;
    UINT16 dataLen = 0;
    ThresholdData1Object data = {0};
    OwSalUpdateParams salParams = {0};
    BcmRet bcmRet = BCMRET_SUCCESS;

    memset(aniGParamsP, 0x0, sizeof(AniGOpticalParms_t));

    if (omci_pm_isAdminStateEnabled(MDMOID_ANI_G, omci_pm_getAniGMeId())
      == FALSE)
    {
        // if admin state is disabled then do nothing
        return;
    }

    bcmRet = bcmOpTrx_getOpticalTrxInfo(&trxData);
    if (bcmRet != BCMRET_SUCCESS)
    {
        omciLog_notice("bcmOpTrx_getOpticalTrxInfo() failed, bcmRet=%d", bcmRet);
        salParams.trxData.isPresent = FALSE;
    }
    else
    {
        if ((trxData.rxPower != rawTrxData.rxPower) ||
          (trxData.txPower != rawTrxData.txPower))
        {
            aniGParamsP->updtPending = TRUE;

            /* Convert to OMCI units. */
            aniGParamsP->rxPower =
              omciUtl_convertPointOneMicroWattsToOmcidB(
              "RX", trxData.rxPower, -32768, 32767, 2, 1);
            aniGParamsP->txPower =
              omciUtl_convertPointOneMicroWattsToOmcidB(
              "TX", trxData.txPower, -32768, 32767, 2, 1);
        }

        memcpy(&rawTrxData, &trxData, sizeof(OpticalTrxData));

        salParams.trxData.isPresent = TRUE;

        salParams.trxData.temperature =
          tempRawToPoint1Celsius(rawTrxData.temperature);
        salParams.trxData.voltage =
          voltageRawToMVolt(rawTrxData.voltage);
        salParams.trxData.biasCurrent =
          currentRawToUA(rawTrxData.biasCurrent);
        salParams.trxData.rxPower =
          powerRawToPoint1dBm(rawTrxData.rxPower);
        salParams.trxData.txPower =
          powerRawToPoint1dBm(rawTrxData.txPower);
    }

    /* Publish data for external modules to access. */
    (void)_owsal_updateGen(OWSAL_UPDT_TRXDATA, NULL, &salParams);

    existed = omci_th_isObjectExisted(MDMOID_THRESHOLD_DATA1, MDMOID_ANI_G);
    if (existed == FALSE)
    {
        // if no threshold then do nothing
        return;
    }

    memset(&data, 0, sizeof(ThresholdData1Object));
    omci_threshold_getObject(MDMOID_THRESHOLD_DATA1, MDMOID_ANI_G,
      (void*)&data, &dataLen);

    rxPower = omciUtl_convertPointOneMicroWattsToOmcidB("RX",
      rawTrxData.rxPower, -32768, 32767, 2, 1);

    // thresholdValue1 = lowerOpticalThr
    if (data.thresholdValue1 != DEFAULT_RX_THRESHOLD_VAL_NP)
    {
        alarm_soak(ALARM_SOAK_ANIG_LO_RX_PWR, MDMOID_ANI_G,
          omci_pm_getAniGMeId(), BCM_ALARM_ID_ANIG_LO_RX_OPTICAL_PWR,
          (rxPower <= RX_THR_CONV(data.thresholdValue1)));
    }

    // thresholdValue2 = upperOpticalThr
    if (data.thresholdValue2 != DEFAULT_RX_THRESHOLD_VAL_NP)
    {
        alarm_soak(ALARM_SOAK_ANIG_HI_RX_PWR, MDMOID_ANI_G,
          omci_pm_getAniGMeId(), BCM_ALARM_ID_ANIG_HI_RX_OPTICAL_PWR,
          (rxPower >= RX_THR_CONV(data.thresholdValue2)));
    }

    txPower = omciUtl_convertPointOneMicroWattsToOmcidB("TX",
      rawTrxData.txPower, -32768, 32767, 2, 1);

    // thresholdValue3 = lowerTxPowerThr
    if (data.thresholdValue3 != DEFAULT_TX_THRESHOLD_VAL_NP)
    {
        alarm_soak(ALARM_SOAK_ANIG_LO_TX_PWR, MDMOID_ANI_G,
          omci_pm_getAniGMeId(), BCM_ALARM_ID_ANIG_LO_TX_OPTICAL_PWR,
          (txPower <= TX_THR_CONV(data.thresholdValue3)));
    }

    // thresholdValue4 = upperTxPowerThr
    if (data.thresholdValue4 != DEFAULT_TX_THRESHOLD_VAL_NP)
    {
        alarm_soak(ALARM_SOAK_ANIG_HI_TX_PWR, MDMOID_ANI_G,
          omci_pm_getAniGMeId(), BCM_ALARM_ID_ANIG_HI_TX_OPTICAL_PWR,
          (txPower >= TX_THR_CONV(data.thresholdValue4)));
    }
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_getOpticalTrxData
*  PURPOSE:   Copy the optical transceiver data polled most recently. Poll
*             the transceiver data if it has not been done yet.
*  PARAMETERS:
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_alarm_getOpticalTrxData(RawOpticalTrxData *dataP)
{
    /* Sync up rawTrxData with transceiver if it has not been done yet. */
    if (isRawTrxDataSynced() != TRUE)
    {
        AniGOpticalParms_t aniGParams;

        omci_alarm_poll_optical_signals(&aniGParams);
    }

    dataP->temperature = rawTrxData.temperature;
    dataP->voltage = rawTrxData.voltage;
    dataP->biasCurrent = rawTrxData.biasCurrent;
    dataP->txPower = rawTrxData.txPower;
    dataP->rxPower = rawTrxData.rxPower;
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_data_reset
*  PURPOSE:   Reset alarm data.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_alarm_data_reset(void)
{
    alarm_data_reset();
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_clear
*  PURPOSE:   Clear the given alarm id.
*  PARAMETERS:
*      alarmSoakId - alarm id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_alarm_clear(UINT16 alarmSoakId)
{
    switch (alarmSoakId)
    {
        case ALARM_SOAK_ANIG_LO_RX_PWR:
            alarmSoakArray[alarmSoakId].soakState = ALARM_SOAK_IDLE;
            alarm_deleteNonTca(MDMOID_ANI_G, omci_pm_getAniGMeId(),
              BCM_ALARM_ID_ANIG_LO_RX_OPTICAL_PWR);
            break;
        case ALARM_SOAK_ANIG_HI_RX_PWR:
            alarmSoakArray[alarmSoakId].soakState = ALARM_SOAK_IDLE;
            alarm_deleteNonTca(MDMOID_ANI_G, omci_pm_getAniGMeId(),
              BCM_ALARM_ID_ANIG_HI_RX_OPTICAL_PWR);
            break;
        case ALARM_SOAK_ANIG_LO_TX_PWR:
            alarmSoakArray[alarmSoakId].soakState = ALARM_SOAK_IDLE;
            alarm_deleteNonTca(MDMOID_ANI_G, omci_pm_getAniGMeId(),
              BCM_ALARM_ID_ANIG_LO_TX_OPTICAL_PWR);
            break;
        case ALARM_SOAK_ANIG_HI_TX_PWR:
            alarmSoakArray[alarmSoakId].soakState = ALARM_SOAK_IDLE;
            alarm_deleteNonTca(MDMOID_ANI_G, omci_pm_getAniGMeId(),
              BCM_ALARM_ID_ANIG_HI_TX_OPTICAL_PWR);
            break;
        default:
            omciLog_error("Invalid alarm soak ID: 0x%x", alarmSoakId);
            break;
    }
}

/*****************************************************************************
*  FUNCTION:  omci_alarm_releaseAll
*  PURPOSE:   Release all alarm records.
*  PARAMETERS:
*      mibReset - TRUE: MIB reset, FALSE: PM thread exit.
*  RETURNS:
*      None.
*  NOTES:
*      The expected ONU behavior on alarms upon MIB reset:
*      - Alarms associated with ONU-created ME instances (such as ANI-G,
*        PPTP ETH UNI, etc.)
*        -> MIB reset may change the criteria (e.g., threshold attributes)
*           related to the alarms. If the alarm condition is not met,
*           do not clear the alarms.
*      - Alarms associated with OLT-created ME instances (such as GEM port
*        network CTP).
*        -> Clear outstanding alarms as those MEs are deleted.
*      - Alarms (Threshold Crossing Alarm, TCA) associated with PM MEs.
*        -> No impact. TCA is cleared at the end of the 15 min interval.
*      - ARC: Only ONU-created MEs may have ARC. Since the default ARC
*        value is "disabled" upon MIB reset, release existing ARC alarm
*        records.
*****************************************************************************/
void omci_alarm_releaseAll(UBOOL8 mibReset)
{
    /* Release existing frozen alarm records (if any). */
    omci_alarm_releaseByHeadList(omci_alarm_getFrozenListPtr());

    omci_arc_releaseAll();

    if (mibReset != TRUE)
    {
        /* Release existing non-TCA alarm records (if any). */
        omci_alarm_releaseByHeadList(omci_alarm_getNonTcaListPtr());

        omci_alarm_data_reset();
    }
}

