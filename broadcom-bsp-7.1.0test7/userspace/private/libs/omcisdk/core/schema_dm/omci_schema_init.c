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
*     OMCI schema initialization from generated data.
*
*     This file calculates offsetInObject at compile time to ensure correct
*     pointer sizes for both 32-bit and 64-bit builds. The Python script
*     (generate_from_json.py) generates omci_schema_data.c with
*     offsetInObject=0 (placeholder), and this file calculates the correct
*     values at runtime.
*
*     Portions of this code may have been modified by generative ai.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omci_schema_data.h"
#include "omciutl_cmn.h"
#include "omcilog_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  isParam64Bit
*  PURPOSE:   Check if parameter type is 64-bit.
*  PARAMETERS:
*      paramType - Parameter type to check
*  RETURNS:
*      TRUE if parameter is 64-bit type, FALSE otherwise.
*  NOTES:
*      64-bit types include:
*      - OMCI_ATTR_TYPE_LONG64, OMCI_ATTR_TYPE_UINT64 (always 64-bit)
*      - Pointer types on 64-bit builds (__LP64__): STRING, DATE_TIME,
*        BASE64, HEXBINARY.
*****************************************************************************/
static inline UBOOL8 isParam64Bit(UINT32 paramType)
{
    if ((paramType == OMCI_ATTR_TYPE_LONG64) ||
      (paramType == OMCI_ATTR_TYPE_UINT64))
    {
        return TRUE;
    }

#ifdef __LP64__
    /* In 64-bit mode, pointers (strings, etc.) are 8 bytes. */
    if ((paramType == OMCI_ATTR_TYPE_STRING) ||
      (paramType == OMCI_ATTR_TYPE_DATE_TIME) ||
      (paramType == OMCI_ATTR_TYPE_BASE64) ||
      (paramType == OMCI_ATTR_TYPE_HEXBINARY))
    {
        return TRUE;
    }
#endif

    return FALSE;
}

/*****************************************************************************
*  FUNCTION:  alignTo
*  PURPOSE:   Calculate padding needed to align offset to boundary.
*  PARAMETERS:
*      offset - Current offset value.
*      boundary - Alignment boundary (4 or 8 bytes).
*  RETURNS:
*      Number of padding bytes needed (0 if already aligned).
*  NOTES:
*      Calculates: (boundary - (offset % boundary)) % boundary
*      Returns 0 if offset is already aligned to boundary.
*****************************************************************************/
static inline UINT32 alignTo(UINT32 offset, UINT32 boundary)
{
    UINT32 remainder = offset % boundary;

    return (remainder == 0) ? 0 : (boundary - remainder);
}

/*****************************************************************************
*  FUNCTION:  calculateOffsetInObject
*  PURPOSE:   Calculate offsetInObject for each parameter at runtime
*             during initialization.
*  PARAMETERS:
*      paramInfoP - Array of parameter info structures (modified in place).
*      totalParams - Number of parameters.
*  RETURNS:
*      None.
*  NOTES:
*      This function calculates byte offsets for each parameter in the
*      object structure, accounting for alignment requirements on both
*      32-bit and 64-bit platforms (via isParam64Bit() helper).
*
*      Offset calculation rules:
*      - Start at offset 0 (MdmObjectId is implicit, not in paramInfoP).
*      - Booleans are packed consecutively (1 byte each) to save memory.
*      - Non-boolean parameters start at 4-byte aligned addresses.
*      - 64-bit parameters (LONG64, UINT64, and pointers on LP64 builds)
*        are 8-byte aligned.
*      - Padding is added before each parameter based on the previous
*        parameter's size and any preceding boolean sequence.
*
*      This alignment is critical: mdmlite_core.c accesses parameters via
*      pointer arithmetic, which requires proper alignment to avoid bus
*      errors and ensure correct data access.
*****************************************************************************/
static void calculateOffsetInObject(OmciParamInfo_t *paramInfoP,
  UINT32 totalParams)
{
    UINT32 i;
    UINT32 offset = 0;  /* Start at offset 0 (MdmObjectId is implicit) */
    UINT32 boolCount = 0;  /* Count of consecutive booleans */
    UBOOL8 prevWas64Bit = FALSE;
    UBOOL8 currIs64Bit = FALSE;

    for (i = 0; i < totalParams; i++)
    {
        currIs64Bit = isParam64Bit(paramInfoP[i].type);

        if (paramInfoP[i].type == OMCI_ATTR_TYPE_BOOLEAN)
        {
            /* Boolean parameter. */
            if (boolCount == 0)
            {
                /*
                 * First boolean in sequence: add padding from
                 * previous parameter.
                 */
                offset += prevWas64Bit ? 8 : 4;
            }
            else
            {
                /* Consecutive boolean: just 1 byte. */
                offset += 1;
            }
            boolCount++;
            prevWas64Bit = FALSE;
        }
        else
        {
            /*
             * Non-boolean parameter: advance offset and align to
             * 4-byte boundary.
             *
             * Case 1: No preceding booleans (boolCount == 0)
             * - Add size of previous parameter (4 or 8 bytes).
             *
             * Case 2: Single boolean before (boolCount == 1)
             * - Add size of previous non-boolean parameter (4 or 8 bytes).
             * - The single boolean (1 byte) was already added to offset.
             *
             * Case 3: Multiple consecutive booleans (boolCount >= 2)
             * - Booleans already consumed 'boolCount' bytes.
             * - Need to align to next 4-byte boundary.
             * - If boolCount is multiple of 4: already aligned, add 1 byte.
             * - Otherwise: add padding to reach next 4-byte boundary.
             * - Formula: padding = (4 - (boolCount % 4)) % 4, but we add 1
             *   when aligned, so:
             *   (boolCount % 4 == 0) ? 1 : (5 - boolCount % 4)
             */
            if (boolCount == 0 || boolCount == 1)
            {
                /*
                 * No booleans, or single boolean:
                 * add size of previous parameter.
                 */
                offset += prevWas64Bit ? 8 : 4;
            }
            else
            {
                /* Multiple booleans: align to 4-byte boundary. */
                if (boolCount % 4 == 0)
                {
                    /* Already at 4-byte boundary, add 1 byte padding. */
                    offset += 1;
                }
                else
                {
                    /* Add padding to reach next 4-byte boundary. */
                    offset += 5 - (boolCount % 4);
                }
            }
            boolCount = 0;

            /* If 64-bit parameter, ensure 8-byte alignment. */
            if (currIs64Bit)
            {
                offset += alignTo(offset, 8);
            }

            prevWas64Bit = currIs64Bit;
        }

        /* Store calculated offset. */
        paramInfoP[i].offsetInObject = offset;
    }
}

/*****************************************************************************
*  FUNCTION:  calculateObjSize
*  PURPOSE:   Calculate total object size based on last parameter offset.
*  PARAMETERS:
*      paramInfoP - Array of parameter info structures
*      totalParams - Number of parameters
*  RETURNS:
*      Object size in bytes (aligned)
*  NOTES:
*      Object size is calculated as:
*      - If last param is 64-bit: lastOffset + 8.
*      - Otherwise: (lastOffset + 4) aligned to 4-byte boundary.
*****************************************************************************/
static UINT32 calculateObjSize(const OmciParamInfo_t *paramInfoP,
  UINT32 totalParams)
{
    const OmciParamInfo_t *lastParamP = NULL;
    UINT32 lastOffset;
    UINT32 objSize;
    UBOOL8 is64bit;

    if (totalParams == 0)
    {
        return 4;  /* sizeof(MdmObjectId). */
    }

    /* Get last parameter info. */
    lastParamP = &paramInfoP[totalParams - 1];
    lastOffset = lastParamP->offsetInObject;

    /* Check if last parameter is 64-bit. */
    is64bit = isParam64Bit(lastParamP->type);

    if (is64bit)
    {
        objSize = lastOffset + 8;
    }
    else
    {
        objSize = (lastOffset + 4) & 0xFFFFFFFC;  /* Align to 4 bytes. */
    }

    return objSize;
}

/*****************************************************************************
*  FUNCTION:  omciSchemaInitFromGeneratedData
*  PURPOSE:   Initialize OMCI schema from generated static data structures.
*             Called during OMCSDK init.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      For each ME in omciObjectInfoTable[]:
*        a. Calculate offsetInObject for all parameters (platform-specific).
*        b. Calculate object size based on last parameter offset.
*        c. Insert into schema tree via omciUtl_insertOmciSchema().
*
*      The offsetInObject and objSize calculations use #ifdef __LP64__ to
*      ensure correct values for both 32-bit and 64-bit builds.
*****************************************************************************/
void omciSchemaInitFromGeneratedData(void)
{
    UINT32 paramIdx = 0;
    UINT32 i;
    OmciObjectInfo_t *objInfoP = NULL;
    OmciParamInfo_t *paramInfoP = NULL;

    for (i = 0; i < OMCI_SCHEMA_OBJECT_COUNT; i++)
    {
        objInfoP = (OmciObjectInfo_t*)&omciObjectInfoTable[i];

        if ((paramIdx + objInfoP->totalParams) > OMCI_SCHEMA_PARAM_COUNT)
        {
            omciLog_error("Param table overflow at obj OID %u "
              "(paramIdx=%u, totalParams=%u)",
              objInfoP->oid, paramIdx, objInfoP->totalParams);
            break;
        }

        paramInfoP = &omciParamInfoTable[paramIdx];

        /* Calculate offsetInObject for each parameter (platform-specific). */
        calculateOffsetInObject(paramInfoP, objInfoP->totalParams);

        /* Calculate object size based on last parameter offset. */
        objInfoP->objSize = calculateObjSize(paramInfoP, objInfoP->totalParams);

        /* Insert into schema tree. */
        omciUtl_insertOmciSchema(objInfoP, paramInfoP);

        paramIdx += objInfoP->totalParams;
    }
}
