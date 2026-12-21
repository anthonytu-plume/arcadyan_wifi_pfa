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
*      OMCI PAL per-module performance measurement.
*
*      Maintains one accumulator per PAL module. Each _owpal_update* /
*      _owpal_get* function calls omcipal_perf_add() with its module ID and
*      the elapsed milliseconds. omcid resets the accumulators at the start
*      of each message and queries totals when a slow-response event occurs,
*      via osapi_perfReset() and osapi_perfLog() in omcisdk_api.
*
*      Portions of this code may have been modified by generative ai.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omcicust_defs.h"
#include "owsvc_api.h"
#include "omcipal_perf.h"

#ifdef ENABLE_OMCIPAL_PROFILING

/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

/* Access serialized by top-level OMCI MIB lock (see omcimib_wrap.h). */
/* Per-module elapsed-ms accumulator for the current OMCI message. */
static UINT32 PalPerfMs[OMCIPAL_MOD_MAX];

/* Human-readable module names, indexed by eOmciPalMod. */
static const char *PalPerfModNames[] = OMCIPAL_MOD_NAMES;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omcipal_perf_reset
*  PURPOSE:   Clear all per-module accumulators for a new OMCI message.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      Must be called at the start of omci_msg_handler() before dispatching.
*****************************************************************************/
void omcipal_perf_reset(void)
{
    eOmciPalMod mod;

    for (mod = OMCIPAL_MOD_TM; mod < OMCIPAL_MOD_MAX; mod++)
    {
        PalPerfMs[mod] = 0;
    }
}

/*****************************************************************************
*  FUNCTION:  omcipal_perf_add
*  PURPOSE:   Add elapsed time to a module's accumulator.
*  PARAMETERS:
*      mod - The PAL module identifier.
*      ms  - Elapsed milliseconds to accumulate.
*  RETURNS:
*      None.
*  NOTES:
*      Called by every _owpal_update* / _owpal_get* function.
*****************************************************************************/
void omcipal_perf_add(eOmciPalMod mod, UINT32 ms)
{
    if (mod < OMCIPAL_MOD_MAX)
    {
        PalPerfMs[mod] += ms;
    }
}

/*****************************************************************************
*  FUNCTION:  omcipal_perf_getTotal
*  PURPOSE:   Return the sum of all per-module accumulators.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Total accumulated PAL time in milliseconds.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omcipal_perf_getTotal(void)
{
    eOmciPalMod mod;
    UINT32 total = 0;

    for (mod = OMCIPAL_MOD_TM; mod < OMCIPAL_MOD_MAX; mod++)
    {
        total += PalPerfMs[mod];
    }

    return total;
}

/*****************************************************************************
*  FUNCTION:  omcipal_perf_log
*  PURPOSE:   Log a per-module breakdown at notice level.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcipal_perf_log(void)
{
    eOmciPalMod mod;

    omciPrintf("PAL breakdown (total=%u ms):\n", omcipal_perf_getTotal());
    for (mod = OMCIPAL_MOD_MIN; mod < OMCIPAL_MOD_MAX; mod++)
    {
        omciPrintf("  %-6s = %6u ms\n", PalPerfModNames[mod], PalPerfMs[mod]);
    }
}

#endif /* ENABLE_OMCIPAL_PROFILING */
