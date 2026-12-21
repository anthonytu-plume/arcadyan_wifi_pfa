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

#ifdef DMP_DEVICE2_MEMORYSTATUS_1


#include "cms.h"
#include "cms_util.h"
#include "cms_tmr.h"
#include "cms_tms.h"
#include "sysutil_proc.h"
#include "rut2_status_memory.h"


CmsRet rutSys_getMemoryStatus(UINT32 *total, UINT32 *free, UINT32 *avail)
{
   int rval;

   rval = sysUtl_getMemInfo(total, free, avail);
   if (rval != 0)
   {
      cmsLog_error("Could not get system memory info");
      return CMSRET_OBJECT_NOT_FOUND;
   }

   return CMSRET_SUCCESS;
}

CmsRet rutSys_getMemUtilizationPercent(UINT32 *pct)
{
   UINT32 total = 0, free = 0, available = 0;
   CmsRet ret;

   ret = rutSys_getMemoryStatus(&total, &free, &available);
   if (ret != CMSRET_SUCCESS)
   {
      return ret;
   }

   if (total == 0)
   {
      *pct = 0;
      return CMSRET_SUCCESS;
   }

   if (available > total)
   {
      available = total;
   }

   *pct = (100 * (total - available)) / total;

   return CMSRET_SUCCESS;
}


static void *memMonitor_tmrHandle = NULL;
static UINT32 memMonitor_intervalMs = RUT_MEMMONITOR_DEFAULT_POLL_SECS * MSECS_IN_SEC;

static void memMonitor_timerFired(void *ctxData __attribute__((unused)))
{
   stl_dev2MemoryMonitorPeriodicPoll();

   /* cmsTmr events are one-shot (consumed on fire); rearm for next interval. */
   cmsTmr_set(memMonitor_tmrHandle, memMonitor_timerFired, NULL,
              memMonitor_intervalMs, "memMonitorPoll");
}

CmsRet rutMemMonitor_init(void)
{
   return cmsTmr_init(&memMonitor_tmrHandle);
}

void rutMemMonitor_pump(void)
{
   cmsTmr_executeExpiredEvents(memMonitor_tmrHandle);
}

void rutMemMonitor_reschedule(UBOOL8 enable, UINT32 pollingIntervalSecs)
{
   cmsTmr_cancel(memMonitor_tmrHandle, memMonitor_timerFired, NULL);

   if (!enable)
   {
      return;
   }

   memMonitor_intervalMs = (pollingIntervalSecs > 0 ? pollingIntervalSecs
                                                     : RUT_MEMMONITOR_DEFAULT_POLL_SECS)
                           * MSECS_IN_SEC;
   cmsTmr_set(memMonitor_tmrHandle, memMonitor_timerFired, NULL,
              memMonitor_intervalMs, "memMonitorPoll");
}

#endif /* DMP_DEVICE2_MEMORYSTATUS_1 */

