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

/*!\file mac_hal.c
 * \brief Implementation of the MAC SEC portion of the Platform HAL.
 *        Note that the Broadcom implementation of the MAC SEC standard is
 *        much more rich than this API.  The RDK MAC SEC API is not enough
 *        for a real deployment of MAC SEC.
 */

#include <stddef.h>
#include <string.h>

#include "bcm_ulog.h"
#include "macsec_api.h"  // Broadcom MAC SEC API.
#include "platform_hal.h"

#define MAX_ETH_PORT_NUM 8
#define MAX_IFNAME_LEN 16


// TODO: Broadcom does not have a API to report kernel state, so track it
// with this varible.  In the future, it would be better for the Broadcom
// API to provide a way to get current enable state.
static BOOLEAN kernelEnableState[MAX_ETH_PORT_NUM]={FALSE};

// automatically initialize on first enable.
static BOOLEAN portInitialized[MAX_ETH_PORT_NUM]={FALSE};

/* static int platform_hal_port_id_to_name() function */
/**
* @description Get interface name
*
* @param portId - Ethernet port (zero-based)
* @param intfName - The interface name identified by portId
*                   Should point a string with length MAX_IFNAME_LEN
*
* @return The status of the operation
* @retval RETURN_OK if successful
* @retval RETURN_ERR if any error is detected
*/
static int platform_hal_port_id_to_name(INT portId, char* intfName)
{
    if ((portId >= 0) && (portId < MAX_ETH_PORT_NUM))
    {
        snprintf(intfName, MAX_IFNAME_LEN, "eth%d", portId);
        return RETURN_OK;
    }
    return RETURN_ERR;
}

// Initialize the port
static int init_port_for_macsec(const char *intfName)
{
   // Copied from ethctl_cmd.c
   macsec_api_settings_t settings = {0,0,0,0,0,0,0,0,1,0,0,0,1};
   return bcm_macsec_init((char *) intfName, &settings);
}


INT platform_hal_GetMACsecEnable(INT ethPort, BOOLEAN *pFlag)
{
   INT rc=RETURN_ERR;
   char intfName[MAX_IFNAME_LEN]={0};

   if(pFlag == NULL)
   {
       bcmuLog_error("NULL pointer");
	   return RETURN_ERR;
   }

   // Do a port to name conversion as a way to verify valid port number.
   rc = platform_hal_port_id_to_name(ethPort, intfName);
   if (rc == RETURN_ERR)
   {
      bcmuLog_error("Invalid port %d", ethPort);
      return RETURN_ERR;
   }

   // Just return our local state because kernel does not have API to report it.
   *pFlag = portInitialized[ethPort];
   bcmuLog_notice("ethPort=%d intfName=%s Flag=%d", ethPort, intfName, *pFlag);
   return RETURN_OK;
}


INT platform_hal_SetMACsecEnable(INT ethPort, BOOLEAN Flag)
{
   int rc=RETURN_ERR;
   char intfName[MAX_IFNAME_LEN]={0};

   rc = platform_hal_port_id_to_name(ethPort, intfName);
   if (rc == RETURN_ERR)
   {
      bcmuLog_error("Invalid port %d", ethPort);
      return RETURN_ERR;
   }

   bcmuLog_notice("ethPort=%d intfName=%s Flag=%d", ethPort, intfName, Flag);

   // If we have never initialized this port, do it now.
   if ((Flag == TRUE) && (portInitialized[ethPort] == FALSE))
   {
      rc = init_port_for_macsec(intfName);
      if (rc)
      {
          bcmuLog_error("macsec init on %s failed, rc=%d", intfName, rc);
          return RETURN_ERR;
      }
      portInitialized[ethPort] = TRUE;
   }

   // Now do the actual enable/disable.
   rc = bcm_macsec_enable_disable((char *) intfName, Flag);
   if (rc)
   {
      bcmuLog_error("macsec_enable_disable failed, rc=%d", rc);
      return RETURN_ERR;
   }

   // Record the enable/disable state locally because kernel does not have
   // API to report state.
   kernelEnableState[ethPort] = Flag;

   return RETURN_OK;
}


INT platform_hal_GetMACsecOperationalStatus(INT ethPort, BOOLEAN *pFlag)
{
   // Operational status is the same as Enable state.
   return (platform_hal_GetMACsecEnable(ethPort, pFlag));
}

INT platform_hal_StartMACsec(INT ethPort, INT timeoutSec)
{
   int rc=RETURN_ERR;
   char intfName[MAX_IFNAME_LEN]={0};

   rc = platform_hal_port_id_to_name(ethPort, intfName);
   if (rc == RETURN_ERR)
   {
      bcmuLog_error("Invalid port %d", ethPort);
      return RETURN_ERR;
   }

   bcmuLog_notice("ethPort=%d intfName=%s timeoutSec=%d", ethPort, intfName, timeoutSec);

   // TODO: To be implemented.
   return RETURN_OK;
}

INT platform_hal_StopMACsec(INT ethPort)
{
   int rc=RETURN_ERR;
   char intfName[MAX_IFNAME_LEN]={0};

   rc = platform_hal_port_id_to_name(ethPort, intfName);
   if (rc == RETURN_ERR)
   {
      bcmuLog_error("Invalid port %d", ethPort);
      return RETURN_ERR;
   }

   bcmuLog_notice("ethPort=%d intfName=%s", ethPort, intfName);

   // TODO: To be implemented.
   return RETURN_OK;
}

