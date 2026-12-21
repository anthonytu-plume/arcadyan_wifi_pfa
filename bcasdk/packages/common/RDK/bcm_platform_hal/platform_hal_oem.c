/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom 
   All Rights Reserved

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

/*!\file platform_hal.c
 * \brief Implementation of the RDK Platform HAL.  RDK does not specify this
 *        split, but BCA believes the functions in this file are the 
 *        responsibility of the OEM integrator because they deal with
 *        customizations for a particular board.
 */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>  // for system()
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

#include "bcm_ulog.h"
#include "platform_hal.h" // This is the RDK hal header file

#ifdef FEATURE_RDKB_LED_MANAGER
int platform_hal_initLed (char * config_file_name)
{
   if (config_file_name == NULL)
   {
      bcmuLog_error("NULL config_file_name!");
      return RETURN_ERR;
   }

   // TODO: for OEM to implement.
   bcmuLog_error("not implemented");
   return RETURN_OK;
}
#endif

INT platform_hal_setLed(PLEDMGMT_PARAMS pValue)
{
   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   // TODO: for OEM to implement.
   bcmuLog_error("not implemented");
   return RETURN_OK;
}

INT platform_hal_getLed(PLEDMGMT_PARAMS pValue)
{
   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   // TODO: for OEM to implement.
   bcmuLog_error("not implemented");
   return RETURN_OK;
}

INT platform_hal_GetChipTemperature(UINT chipIndex, ULONG *pTempValue) 
{  
    //chipIndex:0 for main CPU, 1 for wifi chip.  TempValue is in degrees Celcius
    
    if (pTempValue == NULL)
    {
       bcmuLog_error("NULL pValue!");
       return RETURN_ERR;
    }
  
    if(chipIndex==0)
        *pTempValue=40;
    else if (chipIndex==1)
        *pTempValue=41;
    else
        *pTempValue=0;
    return RETURN_OK;
}

UINT platform_hal_getFanSpeed(UINT fanIndex)
{
   // TODO: for OEM to implement.
   bcmuLog_debug("fanIndex %u", fanIndex);
   bcmuLog_error("not implemented");
   return 100;
}

UINT platform_hal_getRPM(UINT fanIndex)
{
   // TODO: for OEM to implement.
   bcmuLog_debug("fanIndex %u", fanIndex);
   bcmuLog_error("not implemented");
   return 100;
}

INT platform_hal_getRotorLock(UINT fanIndex)
{
   // TODO: for OEM to implement.
   bcmuLog_debug("fanIndex %u", fanIndex);
   bcmuLog_error("not implemented");
   return 100;
}

BOOLEAN platform_hal_getFanStatus(UINT fanIndex)
{
   // TODO: for OEM to implement.
   bcmuLog_debug("fanIndex %u", fanIndex);
   bcmuLog_error("not implemented");
   return TRUE;
}

INT platform_hal_setFanMaxOverride(BOOLEAN bOverrideFlag, UINT fanIndex)
{
   // TODO: for OEM to implement.
   bcmuLog_debug("bOverrideFlag %s, fanIndex %u",
       bOverrideFlag?"TRUE":"FALSE", fanIndex);
   bcmuLog_error("not implemented");
   return RETURN_OK;
}

INT platform_hal_getFactoryPartnerId(CHAR *pValue)
{
   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   // TODO: for OEM to implement.
   bcmuLog_error("not implemented");

   sprintf(pValue, "RDKM");
   return RETURN_OK;
}

INT platform_hal_getFactoryCmVariant(CHAR *pValue)
{
   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   // TODO: for OEM to implement.
   sprintf(pValue, "pc20");
   bcmuLog_error("not implemented");
   return RETURN_OK;
}

INT platform_hal_setFactoryCmVariant(CHAR *pValue)
{
   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   // TODO: for OEM to implement.
   bcmuLog_error("not implemented");
   if (!strcmp(pValue, "pc20"))
      return RETURN_OK;
   return RETURN_ERR;
}

INT platform_hal_getCMTSMac(CHAR *pValue)
{ 
   // TODO: for OEM to implement.
   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }
   strcpy(pValue,"00:00:00:00:00:00");
   return RETURN_OK; 
}

INT platform_hal_GetRouterRegion(CHAR* pValue)
{
    if (pValue == NULL)
    {
        return RETURN_ERR;
    }
    // TODO: for OEM to implement.
    sprintf(pValue, "Default");
    return RETURN_OK;
}

INT platform_hal_GetMemoryPaths(RDK_CPUS index, PPLAT_PROC_MEM_INFO *ppinfo)
{
    if (ppinfo == NULL)
    {
        return RETURN_ERR;
    }

    if ((index != HOST_CPU) && (index != PEER_CPU))
    {
        return RETURN_ERR;
    }

    return RETURN_OK;
}

