/***********************************************************************
 *
 *
<:copyright-BRCM:2025:proprietary:standard

   Copyright (c) 2025 Broadcom 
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

/*!\file voice_dhcp_hal.c
 * \brief Implementation of the (RDK) Voice DHCP HAL.
 *
 * Note that we expect the voice_dhcp_hal.h's definitions to be consistent
 * with bcm_voice_sys_hal.h.
 */
#include <stddef.h> // for size_t
#include "voice_dhcp_hal.h"
#include "bcm_voice_sys_hal.h"
#include "bcm_ulog.h"
#include "bcm_generic_hal.h"
#include "mdm_validstrings.h"

#define MAX_STR_LEN 64

/**********************************************************************************
** FUNCTION:   getParamString
**
** PURPOSE:    Get the string value from a TR104 object
**
** PARAMETERS: fullpath - TR104 path string
**             pValue   - Pointer to where the string value will be copied
**             valueLen - Length of the pValue buffer
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTE:       None
***********************************************************************************/
static uint8_t getParamString (char *fullpath,
                               char *pValue,
                               size_t valueLen)
{
   uint8_t ret = 0;
   BcmRet rc = BCMRET_SUCCESS;
   char *nameArray[1] = { fullpath };
   BcmGenericParamInfo *getParamInfoArray = NULL;
   UINT32 numParamInfo = 0;

   rc = bcm_generic_getParameterValues((const char **)nameArray, 1, FALSE, 0, 
                                       &getParamInfoArray, &numParamInfo);
   if (BCMRET_SUCCESS == rc)
   {
      if (1 == numParamInfo && strlen(getParamInfoArray[0].value) < valueLen - 1)
      {
         snprintf(pValue, valueLen, "%s", getParamInfoArray[0].value);
         ret = 1;
      }
      else
      {
         bcmuLog_error("bcm_generic_getParameterValues failed for %s, %d, %d",
                       fullpath, numParamInfo, strlen(getParamInfoArray[0].value));
      }

      bcm_generic_freeParamInfoArray(&getParamInfoArray, numParamInfo);
   }
   else
   {
      bcmuLog_error("bcm_generic_getParameterValues failed for %s", fullpath);
   }

   return ret;
}

/**********************************************************************************
** FUNCTION:   setParamString
**
** PURPOSE:    Set the string value to a TR104 object
**
** PARAMETERS: fullpath - TR104 path string
**             pString  - String to set
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTE:       None
***********************************************************************************/
static uint8_t setParamString(char *fullpath,
                              char *pString)
{
   BcmRet rc = BCMRET_SUCCESS;
   BcmGenericParamInfo setParamInfoArray[1] = { 0 };

   /* Fill config structure */
   setParamInfoArray[0].fullpath = fullpath;
   setParamInfoArray[0].type = "string";
   setParamInfoArray[0].value = pString;

   // Set value(s).
   rc = bcm_generic_setParameterValues(setParamInfoArray, 1, 0);
   if (BCMRET_SUCCESS != rc)
   {
      bcmuLog_error("bcm_generic_setParameterValues failed for %s", fullpath);
      return 0;
   }

   return 1;
}

uint8_t voice_hal_init(void)
{
   return bcmvoicesys_init();
}

uint8_t voice_hal_register_cb(VOICE_CB_SUBS_IF_INFO    cbSubIfInfo,
                              VOICE_CB_SET_FIREWALL_RULE cbSetFwRule,
                              VOICE_CB_GET_CERT_INFO   cbGetCertInfo)
{
   return bcmvoicesys_hal_register_cb((BCMVOICESYS_CB_SUBS_IF_INFO)      cbSubIfInfo,
                                      (BCMVOICESYS_CB_SET_FIREWALL_RULE) cbSetFwRule,
                                      (BCMVOICESYS_CB_GET_CERT_INFO)     cbGetCertInfo);
}

uint8_t voice_hal_interface_info_notify(VoiceInterfaceInfoType *info)
{
   // Ensure the structures are compatible
   if (sizeof(VoiceInterfaceInfoType) != sizeof(BcmVoiceSysInterfaceInfoType))
   {
      bcmuLog_error("voice_hal_interface_info_notify: structures are not compatible");
      return 0;
   }
   return bcmvoicesys_hal_interface_info_notify((BcmVoiceSysInterfaceInfoType *)info);
}

uint8_t voice_hal_get_pktc_capabilities(VoicePktcCapabilitiesType *cap)
{
   // Ensure the structures are compatible
   if (sizeof(VoicePktcCapabilitiesType) != sizeof(BcmVoiceSysPktcblCapType))
   {
      bcmuLog_error("voice_hal_get_pktc_capabilities: structures are not compatible");
      return 0;
   }
   return bcmvoicesys_hal_get_pktcbl_capabilities((BcmVoiceSysPktcblCapType *)cap);
}

uint8_t voice_hal_get_bound_interface_name(char *ifName, size_t len)
{
   char fullpath[] = "Device.Services.VoiceService.1.X_BROADCOM_COM_BoundIfName";

   return getParamString(fullpath, ifName, len);
}

uint8_t voice_hal_set_bound_interface_name(const char *ifName, size_t len)
{
   char fullpath[] = "Device.Services.VoiceService.1.X_BROADCOM_COM_BoundIfName";

   // It is not clear if ifName is NULL terminated or not
   // Only copy len bytes from ifName to ensure we don't exceed the provided length
   char ifNameCopy[MAX_STR_LEN] = { 0 };
   size_t copyLen = (len < sizeof(ifNameCopy) - 1) ? len : sizeof(ifNameCopy) - 1;
   memcpy(ifNameCopy, ifName, copyLen);
   ifNameCopy[copyLen] = '\0';  // Ensure null termination

   return setParamString(fullpath, ifNameCopy);
}

uint8_t voice_hal_get_ip_mode(IP_MODE *pIpMode)
{
   char fullpath[] = "Device.Services.VoiceService.1.X_BROADCOM_COM_IpAddressFamily";
   char ipFamily[MAX_STR_LEN] = { 0 };

   if (0 == getParamString(fullpath, ipFamily, sizeof(ipFamily)))
   {
      return 0;
   }

   if (0 == strcmp(ipFamily, MDMVS_IPV6))
   {
      *pIpMode = IPV6_ONLY;
   }
   else
   {
      *pIpMode = IPV4_ONLY;
   }
   
   return 1;
}

uint8_t voice_hal_set_ip_mode(IP_MODE ipMode)
{
   char fullpath[] = "Device.Services.VoiceService.1.X_BROADCOM_COM_IpAddressFamily";
   char ipFamily[MAX_STR_LEN] = { 0 };

   if (IPV6_ONLY == ipMode)
   {
      snprintf(ipFamily, sizeof(ipFamily), "%s", MDMVS_IPV6);
   }
   else
   {
      /* We do not support DUAL_MODE at this time */
      snprintf(ipFamily, sizeof(ipFamily), "%s", MDMVS_IPV4);
   }

   return setParamString(fullpath, ipFamily);
}

