/***********************************************************************
 *
 *  Copyright (c) 2006-2018  Broadcom Ltd.
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:standard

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

#ifdef DMP_DEVICE2_BASELINE_1

#include "cms_qdm.h"
#include "rut_util.h"
#include "rut2_ethlag.h"
#include "rut_iptables.h"
#include "genutil_validate.h"

/*!\file rut2_ethlag.c
 * \brief This file contains Ethernet LAG objects utility common functions.
 *
 */

extern UBOOL8 isModuleInserted(char *moduleName);

void rutEthLag_configEthIntfOnBridge(const char *brName, const char *ethIfName, UBOOL8 add)
{
   char cmd[BUFLEN_256] = {0};

   if (!genutil_validateIfname(brName) || !genutil_validateIfname(ethIfName))
   {
      cmsLog_error("Invalid interface name, brName='%s', ethIfName='%s'", brName, ethIfName);
      return;
   }

   if (qdmIntf_isLayer2IntfNameUpstreamLocked(ethIfName))
   {
      cmsLog_debug(" WAN eth.No brctl addif/delif action, return...");
      return;
   }

   if (add)
   {  
      snprintf(cmd, sizeof(cmd)-1, "brctl addif %s %s", brName, ethIfName);
      rut_doSystemAction(__FUNCTION__, cmd); 
      snprintf(cmd, sizeof(cmd)-1, "ifconfig %s up", ethIfName);
      rut_doSystemAction(__FUNCTION__, cmd);       
   }
   else
   {
      snprintf(cmd, sizeof(cmd)-1, "ifconfig %s down", ethIfName);
      rut_doSystemAction(__FUNCTION__, cmd); 
      snprintf(cmd, sizeof(cmd)-1, "brctl delif %s %s", brName, ethIfName);
      rut_doSystemAction(__FUNCTION__, cmd); 
   }
   
}

void rutEthLag_enableInterface(const char *ifName)
{
   char cmd[BUFLEN_256] = {0};

   if (!genutil_validateIfname(ifName))
   {
      cmsLog_error("Invalid interface name '%s'", ifName);
      return;
   }

   /* set eth bond interface up */
   snprintf(cmd, sizeof(cmd), "ifconfig %s up", ifName);
   rut_doSystemAction(__FUNCTION__, cmd); 
}

void rutEthLag_disableInterface(const char *ifName)
{
   char cmd[BUFLEN_256] = {0};

   if (!genutil_validateIfname(ifName))
   {
      cmsLog_error("Invalid interface name '%s'", ifName);
      return;
   }

   /* set  eth bond interface down */
   snprintf(cmd, sizeof(cmd), "ifconfig %s down", ifName);
   rut_doSystemAction(__FUNCTION__,  cmd); 
}

CmsRet rutEthLag_getAvailableIntf(char *ethLagIntfs, SINT32 ethLagIntfsLen)
{
 	Dev2EthernetInterfaceObject *ethLagObj=NULL;
	InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
	char b0[CMS_IFNAME_LENGTH]={0};
 	char b1[CMS_IFNAME_LENGTH]={0};
	CmsRet ret = CMSRET_SUCCESS;
	
	if (ethLagIntfs == NULL)
	{
		cmsLog_error("ethLagIntfs is NULL!");
		return CMSRET_INVALID_ARGUMENTS;
	}

	/* First get the system available EthLag interfaces */
	if (!systemEthLagIntfs(b0, sizeof(b0), b1, sizeof(b1)))
	{
		cmsLog_error("No ethernet LAG interfaces found - Ethernet LAG driver is not installed ?");			
		return CMSRET_INTERNAL_ERROR;
	}

	/* Look thru configured EthLag object */
	while (cmsObj_getNextFlags(MDMOID_LA_G,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **) &ethLagObj) == CMSRET_SUCCESS)
	{

		if (!cmsUtl_strcmp(ethLagObj->name, b0))
		{	
			b0[0] = '\0';
		}
		else if (!cmsUtl_strcmp(ethLagObj->name, b1))
		{
			b1[0] = '\0';
		}
		cmsObj_free((void **)&ethLagObj);
	}
	
	if (b0[0] != '\0')
	{
		cmsUtl_strncat(ethLagIntfs, ethLagIntfsLen, b0);
	}
	else if (b1[0] != '\0')
	{
		cmsUtl_strncat(ethLagIntfs, ethLagIntfsLen, b1);
	}
	else 
	{
	   *ethLagIntfs = '\0';
	   ret = CMSRET_INTERNAL_ERROR;   
	}
	
   cmsLog_debug("ethLagIntfs=%s, ret %d", ethLagIntfs, ret);

   return ret;
}

CmsRet insertEthLagModule(void)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("insmod %s module.", DEFAULT_ETHLAG_MODULE);
    if (isModuleInserted(DEFAULT_ETHLAG_MODULE))
    {
        cmsLog_debug("%s is already insmoded", DEFAULT_ETHLAG_MODULE);
        return ret;
    }
    else
    {
        struct utsname kernel;

        /* Try to get kernel version */
        if (uname(&kernel) == -1)
        {
            cmsLog_error("Failed to get kernel version");
            return CMSRET_INTERNAL_ERROR;
        }

        rutEthLag_loadModule(kernel);
    }

    cmsLog_debug("Exit");

    return ret;
}
#endif /* DMP_DEVICE2_BASELINE_1 */
