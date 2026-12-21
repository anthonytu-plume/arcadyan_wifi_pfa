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
*      OMCI PM lib utility functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omci_pm_priv.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omci_pm_testThreshholdValue
*  PURPOSE:   Check whether the given test value across the threshold.
*  PARAMETERS:
*      thrVal - threshold value.
*      testValue - test value.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omci_pm_testThreshholdValue(UINT32 thrVal, UINT32 testValue)
{
    UBOOL8 result = FALSE;

    // Test for valid threshold value.
    if ((thrVal != 0) && (thrVal != MAX_THRESHOLD_VALUE))
    {
        // Test for threshold crossing alert (TCA).
        if (testValue >= thrVal)
        {
            // Signal threshold crossing alert (TCA).
            result = TRUE;
        }
    }

    // Return TRUE if threshold value is valid, FALSE if not.
    return result;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_testThreshholdValue_64
*  PURPOSE:   Check whether the given test value across the threshold.
*  PARAMETERS:
*      thrVal - threshold value.
*      testValue - test value.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omci_pm_testThreshholdValue_64(UINT64 thrVal, UINT64 testValue)
{
    UBOOL8 result = FALSE;

    // Test for valid threshold value.
    if ((thrVal != 0) && (thrVal != MAX_THRESHOLD_VALUE64))
    {
        // Test for threshold crossing alert (TCA).
        if (testValue >= thrVal)
        {
            // Signal threshold crossing alert (TCA).
            result = TRUE;
        }
    }

    // Return TRUE if threshold value is valid, FALSE if not.
    return result;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_form64BitValue
*  PURPOSE:   Construct a 64-bit data from two 32-bit variables.
*  PARAMETERS:
*      destPtr - output.
*      hiVal - 32-bit variable #1.
*      loVal - 32-bit variable #2.
*      validByteCount - number of valid bytes in those two variables.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_form64BitValue(UINT64 *destPtr, UINT32 hiVal, UINT32 loVal,
  UINT32 validByteCount)
{
    UINT64 dataVal;
    UINT32 bitShiftCount = (8 - validByteCount) * 8;

    // Form 64-bit value.
    dataVal = hiVal;
    dataVal <<= 32;
    dataVal |= loVal;

    // Test for mask.
    if (bitShiftCount > 0)
    {
        // Shift off invalid most-significant bytes.
        dataVal <<= bitShiftCount;

        // Shift remaining bytes into least-significant position.
        dataVal >>= bitShiftCount;
    }

    // Write 64-bit value to destination.
    *destPtr = dataVal;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_calcStatDelta
*  PURPOSE:   Calculate the delta between base value and current value,
*             consider the roll over case.
*  PARAMETERS:
*      baseValue - base value.
*      currentValue - current value.
*  RETURNS:
*      Delta.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omci_pm_calcStatDelta(UINT32 baseValue, UINT32 currentValue)
{
    UINT32 deltaValue;

    // Test for register rollover.
    if (baseValue > currentValue)
    {
        // Calc delta when register rolls over.
        deltaValue = ~baseValue + currentValue + 1;
    }
    else
    {
        // Calc delta when register doesn't roll over.
        deltaValue = currentValue - baseValue;
    }

    // Return delta value accounting for register rollover.
    return deltaValue;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_calcStatDelta_64
*  PURPOSE:   Calculate the delta between base value and current value,
*             consider the roll over case.
*  PARAMETERS:
*      baseValue - base value.
*      currentValue - current value.
*  RETURNS:
*      Delta.
*  NOTES:
*      None.
*****************************************************************************/
UINT64 omci_pm_calcStatDelta_64(UINT64 baseValue, UINT64 currentValue)
{
    UINT64 deltaValue;

    // Test for register wrap.
    if (baseValue > currentValue)
    {
        // Calc delta when register rolls over.
        deltaValue = ~baseValue + currentValue + 1;
    }
    else
    {
        // Calc delta when register doesn't roll over.
        deltaValue = currentValue - baseValue;
    }

    // Return delta value accounting for register rollover.
    return deltaValue;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_incStatWithCeiling
*  PURPOSE:   Increase the counter with ceiling.
*  PARAMETERS:
*      statPtr - pointer to the counter.
*      statIncVal - increased counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_incStatWithCeiling(UINT32 *statPtr, UINT32 statIncVal)
{
    // Test for stat wrap.
    if ((*statPtr + statIncVal) < *statPtr)
    {
        // Setup 0xFFFFFFFF ceiling value on overflow detected.
        *statPtr = MAX_UINT32;
    }
    else
    {
        // Inc non-overflow stat.
        *statPtr += statIncVal;
    }
}

/*****************************************************************************
*  FUNCTION:  omci_pm_incStatWithCeiling_64
*  PURPOSE:   Increase the counter with ceiling.
*  PARAMETERS:
*      statPtr_H - Initial/output counter.
*      statPtr_L - Initial/output counter.
*      statPtr_64 - Initial/output counter.
*      statIncVal - increased counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_incStatWithCeiling_64(UINT32 *statPtr_H, UINT32 *statPtr_L,
  UINT64 *statPtr_64, UINT64 statIncVal)
{
    UINT64 statValue = 0;
    UINT32 hi_32;
    UINT32 lo_32;

    // Test for valid 64-bit pointer.
    if (statPtr_64 != NULL)
    {
        // Form 64-bit current stat value.
        statValue = *statPtr_64;
    }
    else
    {
        // Test for valid 32-bit pointers.
        if ((statPtr_H != NULL) && (statPtr_L != NULL))
        {
            // Form 64-bit current stat value from two 32-bit pointers.
            statValue = ((UINT64)*statPtr_H << 32) | *statPtr_L;
        }
    }

    // Test for stat wrap.
    if ((statValue + statIncVal) < statValue)
    {
        // Setup 0xFFFFFFFF ceiling value on overflow detected.
        hi_32 = lo_32 = MAX_UINT32;

        // Setup 64-bit ceiling value on overflow detected.
        statValue = MAX_UINT64;
    }
    else
    {
        // Inc non-overflow stat.
        statValue += statIncVal;

        // Setup most significant 32-bit value.
        hi_32 = (UINT32)(statValue >> 32);

        // Setup least significant 32-bit value.
        lo_32 = (UINT32)(statValue & MAX_UINT32);
    }

    // Test for valid UINT32* for most significant 32-bits.
    if (statPtr_H != NULL)
    {
        // Write most significant 32-bits.
        *statPtr_H = hi_32;
    }

    // Test for valid UINT32* for least significant 32-bits.
    if (statPtr_L != NULL)
    {
        // Write least significant 32-bits.
        *statPtr_L = lo_32;
    }

    // Test for valid UINT64* for 64-bit result.
    if (statPtr_64 != NULL)
    {
        // Write 64-bit result.
        *statPtr_64 = statValue;
    }
}

/*****************************************************************************
*  FUNCTION:  omci_pm_debugStatOutput
*  PURPOSE:   Dump a counter.
*  PARAMETERS:
*      hdrStrPtr - counter name description.
*      statRawVal - raw counter.
*      statBaseVal - baseline counter.
*      statDeltaVal - delta counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_debugStatOutput(char *hdrStrPtr, UINT32 statRawVal,
  UINT32 statBaseVal, UINT32 statDeltaVal)
{
    pmPrintf("%-20.20s (R:%20u B:%20u D:%20u)\n",
      hdrStrPtr, statRawVal, statBaseVal, statDeltaVal);
}

/*****************************************************************************
*  FUNCTION:  omci_pm_debugOutput_MAC
*  PURPOSE:   Dump MOCA MAC addresses.
*  PARAMETERS:
*      hdrStrPtr - counter name description.
*      curMacP - current MAC address.
*      newMacP - new MAC address.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_debugOutput_MAC(char *hdrStrPtr, UINT8 *curMacP,
  UINT8 *newMacP)
{
    pmPrintf("%s Cur: %02X-%02X-%02X-%02X-%02X-%02X "
      "New: %02X-%02X-%02X-%02X-%02X-%02X\n",
      hdrStrPtr,
      curMacP[0], curMacP[1], curMacP[2], curMacP[3], curMacP[4], curMacP[5],
      newMacP[0], newMacP[1], newMacP[2], newMacP[3], newMacP[4], newMacP[5]);
}

/*****************************************************************************
*  FUNCTION:  omci_pm_debugStatOutput_64
*  PURPOSE:   Dump a counter.
*  PARAMETERS:
*      hdrStrPtr - counter name description.
*      statRawVal - raw counter.
*      statBaseVal - baseline counter.
*      statDeltaVal - delta counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_debugStatOutput_64(char *hdrStrPtr, UINT64 statRawVal,
  UINT64 statBaseVal, UINT64 statDeltaVal)
{
    pmPrintf("%-20.20s (R:%20" PRIu64 " B:%20" PRIu64 " D:%20" PRIu64 ")\n",
       hdrStrPtr, statRawVal, statBaseVal, statDeltaVal);
}
