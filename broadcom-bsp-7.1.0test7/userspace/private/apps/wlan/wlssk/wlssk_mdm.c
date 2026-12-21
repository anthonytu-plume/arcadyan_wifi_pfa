/***********************************************************************
 *
 *  Copyright (c) 2021 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:standard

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

#include "cms.h"
#include "cms_msg.h"
#include "cms_mdm.h"
#include "cms_util.h"
#include "cms.h"
#include "bcm_retcodes.h"
#include "bcm_ulog.h"

extern SINT32 shmId;

CmsRet wlssk_mdm_init(UBOOL8 isDistributedMdm, void *msgHandle)
{
	CmsRet ret = CMSRET_SUCCESS;

	if (isDistributedMdm)
	{
		MdmInitConfig mdmConfig;

		// In BDK, wlssk is responsible for doing full MDM initialization, so
		// set shmId to -1.
		shmId = UNINITIALIZED_SHM_ID;
		// Just like in CMS Classic, the wlssk initializes the MDM.  Need to
		// do this for intfstack processing to work the same.
		memset(&mdmConfig, 0, sizeof(MdmInitConfig));
		mdmConfig.mdmLibName = "libmdm2_wifi.so";
		mdmConfig.shmSize = MAX_MDM_SHM_SIZE_WIFI;  // probably don't need this much.
		mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_WIFI;
		mdmConfig.lockKeyOffset = WIFI_KEY_OFFSET;
		mdmConfig.eid = EID_WLSSK;
		mdmConfig.mgmtEid = EID_WIFI_MD;
		mdmConfig.intfStackEid = EID_WLSSK;
		mdmConfig.multiCompFirstInstanceId = COMP_WIFI_FIRST_INSTANCE_ID;
		mdmConfig.multiCompLastInstanceId = COMP_WIFI_LAST_INSTANCE_ID;
		ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle, &shmId);
		if (ret != CMSRET_SUCCESS)
		{
			bcmuLog_error("MdmInit failed, ret=%d", ret);
			return ret;
		}
		bcmuLog_notice("Distributed MDM initialized, shmId=%d", shmId);

		bcmuLog_notice("done, ret=%d", ret);
	}
	else
	{
		/* Regular MDM init (attach to existing MDM) */
		ret = cmsMdm_init(EID_WLSSK, msgHandle, &shmId);
	}
	return ret;
}
