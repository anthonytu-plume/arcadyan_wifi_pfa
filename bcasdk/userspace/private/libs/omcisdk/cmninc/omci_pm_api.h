/***********************************************************************
 *
 *  Copyright (c) 2018 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:omcid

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
*      OMCI Performance Monitoring (PM) API definition.
*      APIs are used by omcipm thread and omcisdk library.
*
*****************************************************************************/

#ifndef __OMCI_PM_API_H__
#define __OMCI_PM_API_H__

/* ---- Include Files ----------------------------------------------------- */

#include "omcipm_drv_api.h"
#include "bcm_common_llist.h"
#include "omci_pm_defs.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define pmapi_freePmData(dataP) \
  if (dataP != NULL) \
  {\
      omciMem_free(dataP); \
  }\


/* ---- Function Prototypes ----------------------------------------------- */

void pmapi_init(OmciPmInitCtrl *initCtrlP);
void pmapi_release(UBOOL8 mibReset);
CmsRet pmapi_statusToCmsRet(BCM_OMCI_PM_STATUS pmStatus);

void pmapi_debugDumpInfo(UINT32 flag);

CmsRet pmapi_pm_createObject(UINT16 oid, UINT16 meId,
  UINT16 portId, UINT16 thrId);
void pmapi_pm_deleteObject(UINT16 oid, UINT16 meId);
void pmapi_pm_getObject(UINT16 oid, UINT16 meId, void **ppData,
  UINT16 *pDataLen);
void pmapi_pm_getCurrentObject(UINT16 oid, UINT16 meId, void **ppData,
  UINT16 *pDataLen);
void pmapi_pm_setObject(UINT16 oid, UINT16 meId, UINT16 thrId);

void pmapi_th_createObject(UINT16 oid, UINT16 meId, const void *pData);
void pmapi_th_deleteObject( UINT16 oid, UINT16 meId);
void pmapi_th_getObject(UINT16 oid, UINT16 meId, void *pData,
  UINT16 *pDataLen);
void pmapi_th_setObject(UINT16 oid, UINT16 meId, const void *pData);
UBOOL8 pmapi_th_isObjectExisted(UINT16 oid, UINT16 meId);

CmsRet pmapi_extPm_createObject(UINT16 oid, UINT16 meId, UINT8 *control);
void pmapi_extPm_setObject(UINT16 oid, UINT16 meId, UINT8 *control);

void pmapi_arc_poll(void);
void pmapi_alarm_poll_enet(void);
void pmapi_alarm_poll_gpon(void);

void pmapi_pm_proc15Min(void);

void pmapi_pm_syncTime(void);
void pmapi_releaseAll(void);
void pmapi_threshold_releaseAll(void);
CmsRet pmapi_pm_admin_create(UINT16 oid, UINT16 meId, UINT8 adminState);
CmsRet pmapi_pm_admin_set(UINT16 oid, UINT16 meId, UINT8 adminState);
void pmapi_pm_admin_releaseall(void);
void pmapi_pm_pollByObjectType(UINT16 oid);
void pmapi_pm_increaseIntervalCounter(void);
void pmapi_pm_resetIntervalCounter(void);
UINT8 pmapi_pm_getIntervalCounter(void);
void pmapi_setIntervalFlag(UBOOL8 intervalEndFlag);
UBOOL8 pmapi_getIntervalFlag(void);
UINT16 pmapi_alarm_getFrozenAll(UINT8 arcFlag);
BCM_OMCIPM_ALARM_ENTRY* pmapi_alarm_getFrozen(UINT16 alarmIndex);
void pmapi_alarm_releaseAll(UBOOL8 mibReset);
CmsRet pmapi_alarm_init(void);
void pmapi_alarm_clear(UINT16 alarmSoakId);
void pmapi_alarm_poll_optical_signals(void);
UINT32 pmapi_getEnetStatus(UINT32 portIndex, UINT8 *omciSpeedP,
  UINT8 *omciDuplexP);

UINT8 pmapi_test_iphost_ping(UINT16 tcId, UINT16 meOid, UINT16 meId,
  OmciIcmpTestReqData *reqDataP);
void pmapi_test_iphost_ping_result(OmciPingDataMsgBody *msgPtr);
UINT8 pmapi_test_iphost_trace_route(UINT16 tcId, UINT16 meOid, UINT16 meId,
  UINT8 testType, char *srcIPStrP, UINT8 *ipAddr);
void pmapi_test_iphost_trace_route_result(OmciTracertDataMsgBody *msgPtr);
UINT8 pmapi_test_aniG(UINT16 tcId, UINT16 meOid, UINT16 meId);

void pmapi_poll_test(void);
void pmapi_test_releaseAll(void);
CmsRet pmapi_pm_findEntryById(UINT16 oid, UINT16 meId);
CmsRet pmapi_arc_create(UINT16 oid, UINT16 meId);
CmsRet pmapi_arc_delete(UINT16 oid, UINT16 meId);
BCM_OMCIPM_ARC_ENTRY* pmapi_arc_get(UINT16 oid, UINT16 meId);
CmsRet pmapi_arc_set(UINT16 oid, UINT16 meId, UINT16 arc_Interval);
UBOOL8 pmapi_arc_exist(UINT16 oid, UINT16 meId);
void pmapi_arc_releaseAll(void);
void pmapi_mcast_poll(void);
CmsRet pmapi_mcast_get(UINT16 phyId, UINT16 portId, UINT32 *pCounter);

void pmapi_intf_setVeipCreatedFlag(UINT16 oid, UINT16 meId, UBOOL8 createdFlag);


#endif /* __OMCI_PM_API_H__ */
