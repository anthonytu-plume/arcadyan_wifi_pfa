/***********************************************************************
 *
 *  Copyright (c) 2026 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2026:proprietary:omcid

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
*      OMCI PAL per-module performance measurement API.
*
*      Tracks cumulative time (ms) spent in each PAL dispatch function
*      (_owpal_update* and _owpal_get*) within a single OMCI message
*      processing cycle. Reset at the start of every message; queried and
*      logged when a "Long OMCI message response time" event occurs.
*
*      Overhead: two clock_gettime() calls + one addition per PAL dispatch
*      invocation — negligible compared to actual PAL operation latency.
*
*****************************************************************************/

#ifndef _OMCIPAL_PERF_H
#define _OMCIPAL_PERF_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcipal_defs.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#ifdef ENABLE_OMCIPAL_PROFILING

/*
 * OMCIPAL_PERF_START() - declare timestamp variables and capture start time.
 * OMCIPAL_PERF_END(mod) - capture end time and record elapsed ms for module.
 * Place START after all other local variable declarations, END before return.
 */
#define OMCIPAL_PERF_START() \
    CmsTimestamp _omcipalPerfTmsStart, _omcipalPerfTmsEnd; \
    cmsTms_get(&_omcipalPerfTmsStart)
#define OMCIPAL_PERF_END(_mod) \
    do { \
        cmsTms_get(&_omcipalPerfTmsEnd); \
        omcipal_perf_add((_mod), \
          cmsTms_deltaInMilliSeconds(&_omcipalPerfTmsEnd, \
            &_omcipalPerfTmsStart)); \
    } while (0)

#else /* !ENABLE_OMCIPAL_PROFILING */

#define OMCIPAL_PERF_START()     do {} while (0)
#define OMCIPAL_PERF_END(_mod)   do {} while (0)

#endif /* ENABLE_OMCIPAL_PROFILING */


/* ---- Function Prototypes ----------------------------------------------- */

#ifdef ENABLE_OMCIPAL_PROFILING

void omcipal_perf_reset(void);
void omcipal_perf_add(eOmciPalMod mod, UINT32 ms);
UINT32 omcipal_perf_getTotal(void);
void omcipal_perf_log(void);

#endif /* ENABLE_OMCIPAL_PROFILING */


#endif /* _OMCIPAL_PERF_H */
