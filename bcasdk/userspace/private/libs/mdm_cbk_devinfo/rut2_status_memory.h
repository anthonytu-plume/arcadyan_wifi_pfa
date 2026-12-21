/***********************************************************************
 *
 *  Copyright (c) 2007  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard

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

#ifndef __RUT_STATUS_MEMORY_H__
#define __RUT_STATUS_MEMORY_H__


/*!\file rut_status_memory.h
 * \brief memory status functions for various system functionality.
 *
 * The functions in this file should only be called by
 * RCL, STL, and other RUT functions.
 */

#include "cms.h"
#include "cms_core.h"

/** Get System Total Memory and System Free Memory
 *
 * @param total    (OUT) The Total Memory.
 * @param free     (OUT) The Free Memory.
 * @param avail    (OUT) The Available Memory.
 * 
 * Return CmsRet
 */
CmsRet rutSys_getMemoryStatus(UINT32 *total, UINT32 *free, UINT32 *avail);

/** Get the current memory utilization, as a percentage (0-100), derived
 * from (Total - Available) / Total.  Used by Device.DeviceInfo.MemoryStatus.
 * MemoryMonitor.MemUtilization.
 *
 * @param pct (OUT) The memory utilization percentage.
 *
 * Return CmsRet
 */
CmsRet rutSys_getMemUtilizationPercent(UINT32 *pct);


/** One-time init: create the cmsTmr handle used to schedule MemoryMonitor's
 * periodic poll.  Must be called before compMd_initDevinfo() -- MDM object
 * activation (which can call rutMemMonitor_reschedule() via RCL's ADD_NEW
 * path) happens inside that call.
 */
CmsRet rutMemMonitor_init(void);


/** Pump the MemoryMonitor cmsTmr handle: executes the scheduled poll event
 * if it is due.  Must be called periodically by the hosting daemon
 * (devinfo_md); see devinfoMd_periodicTimeoutFunc().  This is backend
 * agnostic -- it does not depend on glib or libubox, just needs to be
 * ticked at least as often as the finest PollingInterval you want to honor.
 */
void rutMemMonitor_pump(void);


/** (Re)schedule the MemoryMonitor poll timer to match the given Enable/
 * PollingInterval.  Cancels any existing scheduled poll first.  If enable
 * is FALSE, the timer is left cancelled (not rearmed).  A pollingIntervalSecs
 * of 0 means the device picks its own interval (RUT_MEMMONITOR_DEFAULT_POLL_SECS).
 * Called by the RCL handler on initial creation and on any Enable/
 * PollingInterval change.
 */
#define RUT_MEMMONITOR_DEFAULT_POLL_SECS   30
void rutMemMonitor_reschedule(UBOOL8 enable, UINT32 pollingIntervalSecs);


/** Periodic-poll entry point for Device.DeviceInfo.MemoryStatus.MemoryMonitor.
 * Implemented in stl2_status_memory.c (it is the "runtime status update
 * handler" for this object); declared here so the hosting daemon
 * (devinfo_md) can drive it from a timer.  No-ops unless Enable is set and
 * PollingInterval has elapsed since the last sample.
 */
void stl_dev2MemoryMonitorPeriodicPoll(void);

#endif /* __RUT_STATUS_MEMORY_H__  */
