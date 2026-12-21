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
*      OMCI Performance Monitoring (PM) internal API definition.
*
*****************************************************************************/

#ifndef __OMCI_PM_H__
#define __OMCI_PM_H__

/* ---- Include Files ----------------------------------------------------- */

#include "omcipm_drv_api.h"
#include "bcm_common_llist.h"
#include "omci_pm_defs.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/* Note: objType-> object id. meInst -> OMCI ME id. */

void omci_pm_initStatBuffers(UINT8 intervalCounter, UBOOL8 resetBase);
void omci_pm_releaseAll(void);
void omci_threshold_releaseAll(void);

/* Admin state. */
BCM_OMCI_PM_STATUS omci_pm_admin_create(UINT16 oid, UINT16 meId,
  UINT8 adminState);
BCM_OMCI_PM_STATUS omci_pm_admin_set(UINT16 oid, UINT16 meId, UINT8 adminState);
void omci_pm_admin_releaseall(void);

/* Poll. */
void omci_pm_pollByObjectType(UINT16 oid);
void omci_pm_increaseIntervalCounter(void);
void omci_pm_resetIntervalCounter(void);
UINT8 omci_pm_getIntervalCounter(void);
void omci_pm_setIntervalFlag(UBOOL8 intervalEndFlag);
UBOOL8 omci_pm_getIntervalFlag(void);

/* Alarm. */
UINT16 omci_alarm_getFrozenAll(UINT8 arcFlag);
BCM_OMCIPM_ALARM_ENTRY* omci_alarm_getFrozen(UINT16 alarmIndex);
void omci_alarm_releaseAll(UBOOL8 mibReset);
BCM_OMCI_PM_STATUS omci_alarm_init(void);
void omci_alarm_clear(UINT16 alarmSoakId);
void omci_alarm_data_reset(void);
UINT32 omci_alarm_poll_enet(void);
UINT32 omci_alarm_poll_gpon(void);
void omci_alarm_poll_optical_signals(AniGOpticalParms_t *aniGParamsP);
UINT32 omci_alarm_getEnetStatus(UINT32 portIndex, UINT8 *omciSpeedP,
  UINT8 *omciDuplexP);

/* Test. */
UINT8 omci_test_iphost_ping(UINT16 tcId, UINT16 meClass, UINT16 meId,
  OmciIcmpTestReqData *reqDataP);
void omci_test_iphost_ping_result(OmciPingDataMsgBody *msgPtr);
UINT8 omci_test_iphost_trace_route(UINT16 tcId, UINT16 meClass, UINT16 meId,
  UINT8 testType, char *srcIPStrP, UINT8 *ipAddr);
void omci_test_iphost_trace_route_result(OmciTracertDataMsgBody *msgPtr);
UINT8 omci_test_aniG(UINT16 tcId, UINT16 meClass, UINT16 meId);
void omci_poll_test(void);
void omci_test_releaseAll(void);

/* PM. */
BCM_OMCI_PM_STATUS omci_pm_findEntryById(UINT16 oid, UINT16 meId);

/* Threshold. */
UBOOL8 omci_th_isObjectExisted(UINT16 oid, UINT16 meId);

/* ARC. */
BCM_OMCI_PM_STATUS omci_arc_create(UINT16 oid, UINT16 meId);
BCM_OMCI_PM_STATUS omci_arc_delete(UINT16 oid, UINT16 meId);
BCM_OMCIPM_ARC_ENTRY* omci_arc_get(UINT16 oid, UINT16 meId);
BCM_OMCI_PM_STATUS omci_arc_set(UINT16 class_ID, UINT16 meId,
  UINT16 arc_Interval);
UBOOL8 omci_arc_exist(UINT16 oid, UINT16 meId);
UINT32 omci_arc_poll(void);
void omci_arc_releaseAll(void);

/* Multicast. */
void omci_pm_mcast_poll(void);
BCM_OMCI_PM_STATUS omci_pm_mcast_get(UINT16 phyId, UINT16 portId,
  UINT32 *pCounter);

/* Debug functions. */
void omci_alarm_debug_setFlag(UBOOL8 alarmDebug);
void omci_alarm_debug_setPonEvent(UINT32 eventBitmap, UINT32 eventMask);
void omci_alarm_debug_setPonAlarm(UINT32 alarmStatusBitmap,
  UINT32 alarmEventBitmap, UINT32 alarmMaskBitmap);
void omci_alarm_debug_setEthUniState(int state);
void omci_alarm_debug_setGemEncryptInfo(UINT16 gemPortId, UBOOL8 encrypted);


#endif /* __OMCI_PM_H__ */
