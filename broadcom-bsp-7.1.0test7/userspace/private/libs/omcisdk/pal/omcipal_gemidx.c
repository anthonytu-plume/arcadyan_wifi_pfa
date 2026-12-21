/***********************************************************************
 *
 *  Copyright (c) 2025 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2025:proprietary:omcid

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
*      GEM Port Index Pool Management for OMCISDK PAL.
*      Manages allocation and deallocation of GEM port indices (1-128).
*      Uses a bitmap-based first-fit allocation strategy.
*
*      Portions of this code may have been modified by generative ai.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcipal_gemidx.h"
#include "omcipal_util.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    UINT32 bitmap[(OMCI_GEM_IDX_POOL_SIZE + 31) / 32];
    UINT32 usedCount;
    UINT32 peakUsedCount;
} OmciGemIdxPool;


/* ---- Macro API definitions --------------------------------------------- */

#define palGponTrace(fmt, arg...) \
  omciPalTrace(OMCI_DEBUG_MODULE_PAL, "palgpon", __FUNCTION__, fmt, ##arg)

#define BITMAP_WORD_IDX(idx)  (((idx) - 1) / 32)
#define BITMAP_BIT_IDX(idx)   (((idx) - 1) % 32)
#define BITMAP_IS_SET(idx) \
  ((gGemIdxPool.bitmap[BITMAP_WORD_IDX(idx)] & (1U << BITMAP_BIT_IDX(idx))) != 0)
#define BITMAP_SET(idx) \
  (gGemIdxPool.bitmap[BITMAP_WORD_IDX(idx)] |= (1U << BITMAP_BIT_IDX(idx)))
#define BITMAP_CLEAR(idx) \
  (gGemIdxPool.bitmap[BITMAP_WORD_IDX(idx)] &= ~(1U << BITMAP_BIT_IDX(idx)))

/* BCM963158 specific reserved GEM port indices. */
#ifdef CONFIG_BCM963158
#define GEM_IDX_RESERVED_1    56
#define GEM_IDX_RESERVED_2    58
#define IS_GEM_IDX_RESERVED(idx) \
  (((idx) == GEM_IDX_RESERVED_1) || ((idx) == GEM_IDX_RESERVED_2))
#else
#define IS_GEM_IDX_RESERVED(idx)  (0)
#endif /* CONFIG_BCM963158 */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

/* Note: Access serialized by top-level OMCI MIB lock (see omcimib_wrap.h). */
static OmciGemIdxPool gGemIdxPool;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  owpal_gemIdx_initPool
*  PURPOSE:   Initialize the GEM port index pool.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      Called during module initialization and reset.
*****************************************************************************/
void owpal_gemIdx_initPool(void)
{
    memset(&gGemIdxPool, 0, sizeof(gGemIdxPool));

#ifdef CONFIG_BCM963158
    /* Reserve GEM port indices 56 and 58 for BCM963158 internal use. */
    BITMAP_SET(GEM_IDX_RESERVED_1);
    BITMAP_SET(GEM_IDX_RESERVED_2);
    palGponTrace("GEM index pool initialized, max=%u (reserved: %u, %u)\n",
      OMCI_GEM_IDX_MAX, GEM_IDX_RESERVED_1, GEM_IDX_RESERVED_2);
#else
    palGponTrace("GEM index pool initialized, max=%u\n", OMCI_GEM_IDX_MAX);
#endif /* CONFIG_BCM963158 */
}

/*****************************************************************************
*  FUNCTION:  owpal_gemIdx_allocIndex
*  PURPOSE:   Allocate a GEM port index from the pool.
*  PARAMETERS:
*      indexP - pointer to return the allocated index.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Uses simple first-fit allocation strategy.
*      Index range is [1..CONFIG_BCM_MAX_GEM_PORTS].
*****************************************************************************/
BcmRet owpal_gemIdx_allocIndex(UINT16 *indexP)
{
    UINT16 idx = 0;

    if (indexP == NULL)
    {
        omciLog_error("indexP is NULL");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Check if pool is exhausted. */
    if (gGemIdxPool.usedCount >= OMCI_GEM_IDX_MAX)
    {
        omciLog_error("GEM index pool exhausted, used=%u, max=%u",
          gGemIdxPool.usedCount, OMCI_GEM_IDX_MAX);
        return BCMRET_RESOURCE_EXCEEDED;
    }

    /* Find first available index using first-fit. */
    for (idx = OMCI_GEM_IDX_MIN; idx <= OMCI_GEM_IDX_MAX; idx++)
    {
        /* Skip reserved indices. */
        if (IS_GEM_IDX_RESERVED(idx))
        {
            continue;
        }

        if (!BITMAP_IS_SET(idx))
        {
            /* Found free index, allocate it. */
            BITMAP_SET(idx);
            gGemIdxPool.usedCount++;

            /* Update peak usage. */
            if (gGemIdxPool.usedCount > gGemIdxPool.peakUsedCount)
            {
                gGemIdxPool.peakUsedCount = gGemIdxPool.usedCount;
            }

            *indexP = idx;
            palGponTrace("Allocated GEM index=%u, used=%u/%u\n",
              idx, gGemIdxPool.usedCount, OMCI_GEM_IDX_MAX);
            return BCMRET_SUCCESS;
        }
    }

    /* Should not reach here if usedCount check is correct. */
    omciLog_error("Pool allocation inconsistency, used=%u",
      gGemIdxPool.usedCount);

    return BCMRET_INTERNAL_ERROR;
}

/*****************************************************************************
*  FUNCTION:  owpal_gemIdx_freeIndex
*  PURPOSE:   Free a previously allocated GEM port index.
*  PARAMETERS:
*      index - the GEM port index to free.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Reserved indices cannot be freed.
*****************************************************************************/
BcmRet owpal_gemIdx_freeIndex(UINT16 index)
{
    /* Validate index range. */
    if ((index < OMCI_GEM_IDX_MIN) || (index > OMCI_GEM_IDX_MAX))
    {
        omciLog_error("Invalid GEM index=%u, valid range [%u..%u]",
          index, OMCI_GEM_IDX_MIN, OMCI_GEM_IDX_MAX);
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Prevent freeing reserved indices. */
    if (IS_GEM_IDX_RESERVED(index))
    {
        omciLog_error("GEM index=%u is reserved and cannot be freed", index);
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Check if index is allocated. */
    if (!BITMAP_IS_SET(index))
    {
        omciLog_error("GEM index=%u is not allocated", index);
        return BCMRET_OBJECT_NOT_FOUND;
    }

    /* Free the index. */
    BITMAP_CLEAR(index);
    gGemIdxPool.usedCount--;

    palGponTrace("Freed GEM index=%u, used=%u/%u\n",
      index, gGemIdxPool.usedCount, OMCI_GEM_IDX_MAX);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owpal_gemIdx_dumpPool
*  PURPOSE:   Dump GEM port index pool status for debugging.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      Logs pool statistics and allocated indices.
*****************************************************************************/
void owpal_gemIdx_dumpPool(void)
{
    UINT16 idx = 0;
    UINT32 freeCount = OMCI_GEM_IDX_MAX - gGemIdxPool.usedCount;

    omciPrintf("=== GEM Port Index Pool Status ===");
    omciPrintf("Total indices:  %u", OMCI_GEM_IDX_MAX);
    omciPrintf("Used indices:   %u", gGemIdxPool.usedCount);
    omciPrintf("Free indices:   %u", freeCount);
    omciPrintf("Peak usage:     %u", gGemIdxPool.peakUsedCount);

    if (gGemIdxPool.usedCount > 0)
    {
        omciPrintf("Allocated indices:");
        for (idx = OMCI_GEM_IDX_MIN; idx <= OMCI_GEM_IDX_MAX; idx++)
        {
            if (BITMAP_IS_SET(idx))
            {
                omciPrintf("  Index %u", idx);
            }
        }
    }

    palGponTrace("\n");
}

