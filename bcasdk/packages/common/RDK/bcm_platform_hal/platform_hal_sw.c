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

/*!\file platform_hal_sw.c
 * \brief Implementation of the RDK Platform HAL.  RDK does not specify this
 *        split, but BCA believes the functions in this file are the 
 *        responsibility of the software integrator because they deal with
 *        high/system level functionality.
 */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>  // for system()
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

#include "cms_dhcp_common.h"
#include "bcm_ulog.h"
#include "platform_hal.h" // This is the RDK hal header file

int telnetEnable = 0;
int sshEnable = 0;
int snmpEnable = 0;
int snmpOnboardRebootEnable = 0;
unsigned long int webTimeOut = 0;



INT platform_hal_GetDeviceConfigStatus(CHAR *pValue)
{
   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   // TODO: For SW integrator.  What string is supposed to be returned?
   sprintf(pValue, "Complete");
   return RETURN_OK;
}


INT platform_hal_GetTelnetEnable(BOOLEAN *pFlag)
{
   if (pFlag == NULL)
   {
      bcmuLog_error("NULL pFlag!");
      return RETURN_ERR;
   }

   // TODO: SW integrator to implement.
   bcmuLog_error("Not implemented");
   *pFlag = telnetEnable;
   return RETURN_OK;
}

INT platform_hal_SetTelnetEnable(BOOLEAN Flag)
{
   // TODO: SW integrator to implement.
   bcmuLog_error("Not implemented");
   telnetEnable = Flag;
   return RETURN_OK;
}


INT platform_hal_GetSSHEnable(BOOLEAN *pFlag)
{
   if (pFlag == NULL)
   {
      bcmuLog_error("NULL pFlag!");
      return RETURN_ERR;
   }

   // TODO: SW integrator to implement.
   bcmuLog_error("Not implemented");
   *pFlag = sshEnable;
   return RETURN_OK;
}

INT platform_hal_SetSSHEnable(BOOLEAN Flag)
{
   // TODO: SW integrator to implement.
   bcmuLog_error("Not implemented");
   sshEnable = Flag;
   return RETURN_OK;
}


INT platform_hal_GetSNMPEnable(CHAR *pValue)
{
   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   // TODO: SW integrator to implement.
   bcmuLog_error("Not implemented");
  
   if (snmpEnable)
      sprintf(pValue, "started");
   else
      sprintf(pValue, "stopped");
   return RETURN_OK;
}

INT platform_hal_SetSNMPEnable(CHAR *pValue)
{
   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   // TODO: SW integrator to implement.
   bcmuLog_error("Not implemented");

   if (!strncmp(pValue, "started", strlen("started")))
      snmpEnable = 1;
   else if(!strncmp(pValue, "stopped", strlen("stopped")))
      snmpEnable = 0;
   else
      return RETURN_ERR;

   return RETURN_OK;
}


INT platform_hal_SetSNMPOnboardRebootEnable(CHAR* pValue)
{
   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   // TODO: SW integrator to implement.
   bcmuLog_error("not implemented");

   if (!strncmp(pValue, "enable", strlen("enable")))
      snmpOnboardRebootEnable = 1;
   else if(!strncmp(pValue, "disable", strlen("disable")))
      snmpOnboardRebootEnable = 0;
   else
      return RETURN_ERR;

   return RETURN_OK;
}


INT platform_hal_GetWebUITimeout(ULONG *pValue)
{
   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   // TODO: SW integrator to implement.
   bcmuLog_error("Not implemented");
   *pValue = webTimeOut;
   return RETURN_OK;
}

INT platform_hal_SetWebUITimeout(ULONG value)
{
   // TODO: SW integrator to implement.
   bcmuLog_error("Not implemented");
   webTimeOut = value;
   return RETURN_OK;
}

INT platform_hal_GetWebAccessLevel(INT userIndex __attribute((unused)), INT ifIndex __attribute((unused)), ULONG *pValue)
{
   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   // TODO: SW integrator to implement.
   bcmuLog_error("Not implemented");
   *pValue = 0;
   return RETURN_OK;
}

INT platform_hal_SetWebAccessLevel(INT userIndex __attribute((unused)), INT ifIndex __attribute((unused)), ULONG value __attribute((unused)))
{
   // TODO: SW integrator to implement.
   bcmuLog_error("Not implemented");
   return RETURN_OK;
}


INT platform_hal_PandMDBInit(void)
{
   // TODO: SW integrator to implement.
   return RETURN_OK;
}

INT platform_hal_DocsisParamsDBInit(void)
{
   // This is not a Docsis system.  So I guess just return OK.
   return RETURN_OK;
}


INT platform_hal_GetFactoryResetCount(ULONG *pulSize)
{
   if (pulSize == NULL)
   {
      bcmuLog_error("NULL pulSize!");
      return RETURN_ERR;
   }

   // TODO: SW integrator to implement.
   *pulSize = 0;
   bcmuLog_error("not implemented");
   return RETURN_OK;
}

INT platform_hal_ClearResetCount(BOOLEAN bFlag __attribute((unused)))
{
   // TODO: SW integrator to implement.
   bcmuLog_error("not implemented");
   return RETURN_OK;
}


INT platform_hal_getTimeOffSet(CHAR *timeOffSet)
{
   if (timeOffSet == NULL)
   {
      bcmuLog_error("NULL timeOffSet!");
      return RETURN_ERR;
   }

   // TODO: SW integrator to implement.
   sprintf(timeOffSet, "0");
   bcmuLog_error("not implemented");
   return RETURN_OK;
}

INT platform_hal_GetDhcpv4_Options ( dhcp_opt_list ** req_opt_list, dhcp_opt_list ** send_opt_list)
{
   dhcp_opt_list* opt = NULL;
   char optionValue[VDR_MAX_DHCP_OPTION_LEN] = {0};
   char* buffPtr = &optionValue[0];
   int valueLen = 0;

   if ((req_opt_list == NULL) || (send_opt_list == NULL))
   {
      bcmuLog_error("Invalid parameters!");
      return RETURN_ERR;
   }

   // Support report options.
   // Generate option60, option43 and option125 if the option is required.
   opt = *send_opt_list;
   while (opt != NULL)
   {
      if ((opt->dhcp_opt == DHCPV4_OPT_60) && (opt->dhcp_opt_val != NULL))
      {
         if (0 != cmsDhcp_constructOption60Value(buffPtr, &valueLen))
         {
            bcmuLog_error("failed to contruct option 60!");
            return RETURN_ERR;
         }

         memcpy(opt->dhcp_opt_val, buffPtr, valueLen);
      }

      if ((opt->dhcp_opt == DHCPV4_OPT_43) && (opt->dhcp_opt_val != NULL))
      {
         if (0 != cmsDhcp_constructOption43Value(WAN_PKTCBL_EMTA, NULL, buffPtr, &valueLen))
         {
            bcmuLog_error("failed to contruct option 43!");
            return RETURN_ERR;
         }

         memcpy(opt->dhcp_opt_val, buffPtr, valueLen);
      }

      if ((opt->dhcp_opt == DHCPV4_OPT_125) && (opt->dhcp_opt_val != NULL))
      {
         if (0 != cmsDhcp_constructOption125Value(buffPtr, &valueLen))
         {
            bcmuLog_error("failed to contruct option 125!");
            return RETURN_ERR;
         }
         // Hex to Hex ASCII string, example 0000118b0401020206.
         // If report hex, strlen(opt->dhcp_opt_val) will be 0.
         for (int i = 0; i < valueLen && i < VDR_MAX_DHCP_OPTION_LEN; i++)
         {
            sprintf(&(opt->dhcp_opt_val[i*2]), "%02x", buffPtr[i]);
         }
      }

      // For next loop.
      memset(buffPtr, 0, VDR_MAX_DHCP_OPTION_LEN);
      valueLen = 0;
      opt = opt->next;
   }

   return RETURN_OK;
}

INT platform_hal_GetDhcpv6_Options ( dhcp_opt_list ** req_opt_list, dhcp_opt_list ** send_opt_list)
{
   dhcp_opt_list* opt = NULL;
   char optionValue[VDR_MAX_DHCP_OPTION_LEN] = {0};
   char* buffPtr = &optionValue[0];
   int valueLen = 0;

   if ((req_opt_list == NULL) || (send_opt_list == NULL))
   {
      bcmuLog_error("Invalid parameters!");
      return RETURN_ERR;
   }

   // Support report options.
   // Generate option17 if the option is required.
   opt = *send_opt_list;
   while (opt != NULL)
   {
      if ((opt->dhcp_opt == DHCPV6_OPT_17) && (opt->dhcp_opt_val != NULL))
      {
         if (0 != cmsDhcp_constructOption17Value(WAN_PKTCBL_EMTA, NULL, buffPtr, &valueLen))
         {
            bcmuLog_error("failed to contruct option 17!");
            return RETURN_ERR;
         }
         // Hex to Hex ASCII string, example 0000118b0401020206.
         // If report hex, strlen(opt->dhcp_opt_val) will be 0.
         for (int i = 0; i < valueLen && i < VDR_MAX_DHCP_OPTION_LEN; i++)
         {
            sprintf(&(opt->dhcp_opt_val[i*2]), "%02x", buffPtr[i]);
         }
      }
      else if ((opt->dhcp_opt == DHCPV6_OPT_16) && (opt->dhcp_opt_val != NULL))
      {
         // Hard code options:
         //   Enterprise ID (4491): 0000 118b
         //   Vendor-class-data ("pktc2.0"): 0007 706b7463322e30
         snprintf(opt->dhcp_opt_val, VDR_MAX_DHCP_OPTION_LEN, "0000118b0007706b7463322e30");
      }

      // For next loop.
      memset(buffPtr, 0, VDR_MAX_DHCP_OPTION_LEN);
      valueLen = 0;
      opt = opt->next;
   }

   return RETURN_OK;
}

INT platform_hal_SetPppUserName(CHAR* pUserName __attribute__((unused)), ULONG maxSize __attribute__((unused)))
{
    // TODO: SW integrator to implement.
    bcmuLog_error("not implemented");
    return RETURN_OK; 
}

INT platform_hal_SetPppPassword(CHAR* pPassword __attribute__((unused)), ULONG maxSize __attribute__((unused)))
{
    // TODO: SW integrator to implement.
    bcmuLog_error("not implemented");
    return RETURN_OK; 
}

INT platform_hal_GetPppUserName(CHAR* pUserName, ULONG maxSize) 
{
   if (pUserName == NULL)
   {
      bcmuLog_error("NULL pUserName!");
      return RETURN_ERR;
   }

   // TODO: SW integrator to implement.
   snprintf(pUserName, maxSize, "test");
   return RETURN_OK; 
}

INT platform_hal_GetPppPassword(CHAR* pPassword, ULONG maxSize)
{
   if (pPassword == NULL)
   {
      bcmuLog_error("NULL pPassword!");
      return RETURN_ERR;
   }

   // TODO: SW integrator to implement.
   snprintf(pPassword, maxSize, "test");
   return RETURN_OK;
}

