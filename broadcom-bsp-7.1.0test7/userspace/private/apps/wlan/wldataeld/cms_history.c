/***********************************************************************
 *
 *  Copyright (c) 2018  Broadcom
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

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)

#include <assert.h>

#include "sysutil.h"
#include "cms.h"
#include "cms_mdm.h"
#include "cms_util.h"
#include "cms_core.h"
#include "debug.h"
#include "bcm_retcodes.h"
#include "bcm_ulog.h"

#include "cms_helper.h"
#include "history.h"


/* ============  Global Var  ============ */


/* ============  Function    ============ */


int CmsDM_Clean_History_Objects(void)
{
	NOTICE("### Clean History_Objects. ###");
#ifdef DE_VER_2_15
	cms_clean_object(MDMOID_DEV2_DATA_ELM_ASSOC_EVENT_DATA);
	cms_clean_object(MDMOID_DEV2_DATA_ELM_DISASSOC_EVENT_DATA);
#endif /* DE_VER_2_15 */
	return RET_OK;
}

#ifdef DE_VER_2_15
//TODO: use PHL(Full path) to update param instead of use cmsObj_set()

int CmsDM_Add_SteeringHistory(time_t timestamp,
		const char* staMAC,
		const char* origAP,
		const char* destAP,
		const unsigned int duration)
{
	Dev2DataElmStaObject *staObj = NULL;
	Dev2DataElmMultiAPSTASteerHistoryObject *steerHistoryObj = NULL;
	InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
	int ret = RET_FAIL;
	UBOOL8 locked = FALSE;

	ERROR("Enter");
	if (RET_OK != cms_try_lock(&locked))
		return ret;

	// find target STA
	while (cmsObj_getNextFlags(MDMOID_DEV2_DATA_ELM_STA, &iidStack,
		OGF_NO_VALUE_UPDATE, (void**)&staObj) == CMSRET_SUCCESS)
	{
		if (cmsUtl_strcmp(staObj->MACAddress, staMAC) != 0)
		{
			cmsObj_free((void**)&staObj);
			continue;
		}

		cmsObj_addInstance(MDMOID_APSTA_STEER_HISTORY, &iidStack);
		NOTICE("Add MDMOID_APSTA_STEER_HISTORY instance");

		if (cmsObj_get(MDMOID_APSTA_STEER_HISTORY, &iidStack,
			OGF_NO_VALUE_UPDATE, (void**)&steerHistoryObj) == CMSRET_SUCCESS)
		{
			char buf[1024] = {0};
			cmsTms_getXSIDateTime(timestamp, buf, 1024);
			CMSMEM_REPLACE_STRING(steerHistoryObj->time, buf);
			CMSMEM_REPLACE_STRING(steerHistoryObj->APOrigin, origAP);
			CMSMEM_REPLACE_STRING(steerHistoryObj->APDestination, destAP);
			steerHistoryObj->steeringDuration = duration;
			if (cmsObj_set(steerHistoryObj, &iidStack) == CMSRET_SUCCESS)
				ret = RET_OK;
			cmsObj_free((void**)&steerHistoryObj);
		}
		else
			ERROR("Can not get new history instance!");

		// found
		cmsObj_free((void**)&staObj);
		break;
	}

	cms_try_unlock(&locked);
	return ret;
}

int CmsDM_Add_AssocEventData(HistoryNode *assocNode)
{
	Dev2DataElmAssocEventDataObject *assocObj = NULL;
	InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
	MdmObjectId oid = MDMOID_DEV2_DATA_ELM_ASSOC_EVENT_DATA;
	char buf[1024] = {0};
	int ret = RET_FAIL;
	UBOOL8 locked = FALSE;

	DEBUG("Enter");
	if (RET_OK != cms_try_lock(&locked))
		return ret;

	if (cmsObj_addInstance(oid, &iidStack) != CMSRET_SUCCESS)
	{
		cms_try_unlock(&locked);
		return ret;
	}

	NOTICE("Add MDMOID_DEV2_DATA_ELM_ASSOC_EVENT_DATA instance");
	if (cmsObj_get(oid, &iidStack, OGF_NO_VALUE_UPDATE, (void**)&assocObj) == CMSRET_SUCCESS)
	{
		cmsTms_getXSIDateTime(assocNode->timestamp, buf, 1024);
		CMSMEM_REPLACE_STRING(assocObj->timeStamp, buf);
		CMSMEM_REPLACE_STRING(assocObj->MACAddress, assocNode->sta_info.sta_mac);
		CMSMEM_REPLACE_STRING(assocObj->BSSID, assocNode->sta_info.bss_mac);
		CMSMEM_REPLACE_STRING(assocObj->HTCapabilities, assocNode->sta_info.htCaps);
		CMSMEM_REPLACE_STRING(assocObj->VHTCapabilities, assocNode->sta_info.vhtCaps);
		CMSMEM_REPLACE_STRING(assocObj->HECapabilities, assocNode->sta_info.heCaps);
		if (cmsObj_set(assocObj, &iidStack) == CMSRET_SUCCESS)
		{
			ret = RET_OK;
		}
		cmsObj_free((void**)&assocObj);
	}
	else
		ERROR("get MDMOID_DEV2_DATA_ELM_ASSOC_EVENT_DATA failed");

	cms_try_unlock(&locked);
	return ret;
}

int CmsDM_Add_DisassocEventData(HistoryNode *disassocNode)
{
	Dev2DataElmDisassocEventDataObject *disassocObj = NULL;
	InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
	MdmObjectId oid = MDMOID_DEV2_DATA_ELM_DISASSOC_EVENT_DATA;
	char buf[1024] = {0};
	int ret = RET_FAIL;
	UBOOL8 locked = FALSE;

	DEBUG("Enter");
	if (RET_OK != cms_try_lock(&locked))
		return ret;

	if (cmsObj_addInstance(oid, &iidStack) != CMSRET_SUCCESS)
	{
		cms_try_unlock(&locked);
		return ret;
	}

	NOTICE("Add MDMOID_DEV2_DATA_ELM_DISASSOC_EVENT_DATA instance");
	if (cmsObj_get(oid, &iidStack, OGF_NO_VALUE_UPDATE, (void**)&disassocObj) == CMSRET_SUCCESS)
	{
		cmsTms_getXSIDateTime(disassocNode->timestamp, buf, 1024);
		CMSMEM_REPLACE_STRING(disassocObj->timeStamp, buf);
		CMSMEM_REPLACE_STRING(disassocObj->MACAddress, disassocNode->sta_info.sta_mac);
		CMSMEM_REPLACE_STRING(disassocObj->BSSID, disassocNode->sta_info.bss_mac);
		disassocObj->bytesSent = disassocNode->sta_info.bytesSent;
		disassocObj->bytesReceived = disassocNode->sta_info.bytesReceived;
		disassocObj->packetsSent = disassocNode->sta_info.packetsSent;
		disassocObj->packetsReceived = disassocNode->sta_info.packetsReceived;
		disassocObj->errorsSent = disassocNode->sta_info.errorsSent;
		disassocObj->errorsReceived = disassocNode->sta_info.errorsReceived;

		if (cmsObj_set(disassocObj, &iidStack) == CMSRET_SUCCESS)
		{
			ret = RET_OK;
		}
		cmsObj_free((void**)&disassocObj);
	}
	else
		ERROR("get MDMOID_DEV2_DATA_ELM_DISASSOC_EVENT_DATA failed");

	cms_try_unlock(&locked);
	return ret;
}
#endif /* DE_VER_2_15 */

#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */
