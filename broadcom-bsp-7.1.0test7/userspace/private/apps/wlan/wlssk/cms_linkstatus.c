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

#include "cms.h"
#include "cms_msg.h"
#include "cms_util.h"
#include "cms_core.h"
#include "qdm_intf.h"
#include "ssk_util.h"
#include "wlsysutil.h"

/* From rut_qos.h -- declared by prototype only to avoid pulling in the
 * full rut_qos.h header chain (which drags in rdpactl_api.h / rdpa_types.h
 * that are not in wlssk's include path).
 */
extern void rutQos_reconfigAllQueuesOnLayer2Intf_dev2(const char *l2IntfName);
extern void rutQos_reconfigAllClassifications_dev2(const char *intfName);


#ifdef DMP_DEVICE2_WIFIRADIO_1

// both the main wlssk thread and the link monitor thread connect to the same
// CMS msg bus.
extern char *cmsMsgBusName;

// linkMonMsgHandle, which uses EID_WLSSK_LINK_MONITOR, is used by
// link_monitor_thread only.
static void *linkMonMsgHandle = NULL;

/* initialize the msgHandle used by the link monitor thread */
static CmsRet initLinkMonMsgHandle()
{
	CmsRet ret;

	cmsLog_notice("initializing link monitor msgHandle on %s", cmsMsgBusName);

	ret = cmsMsg_initOnBus(EID_WLSSK_LINK_MONITOR, 0, cmsMsgBusName,
		&linkMonMsgHandle);
	if (ret != CMSRET_SUCCESS)
	{
		cmsLog_error("msg initialization on %s failed, ret=%d",
			cmsMsgBusName, ret);
	}

	return ret;
}

/* The lowerLayer pointer of an SSID object points to a Wifi Radio object.
 * Return TRUE if the Wifi Radio object is Upstream (WAN).
 */
static UBOOL8 isSsidLowerLayerRadioUpstream(const char *lowerLayer)
{
	UBOOL8 isUpstream = FALSE;
	MdmPathDescriptor pathDesc = EMPTY_PATH_DESCRIPTOR;
	Dev2WifiRadioObject *wifiRadioObj = NULL;
	CmsRet ret;

	/* I assume SSID lowerLayer will only have one fullpath */
	ret = cmsMdm_fullPathToPathDescriptor(lowerLayer, &pathDesc);
	if (ret != CMSRET_SUCCESS)
	{
		cmsLog_error("Could not convert lowerLayer %s, ret=%d", lowerLayer, ret);
		return FALSE;
	}

	if (pathDesc.oid != MDMOID_DEV2_WIFI_RADIO)
	{
		cmsLog_error("Expected LowerLayers to point to Wifi Radio (%d) got %d",
			MDMOID_DEV2_WIFI_RADIO, pathDesc.oid);
		return FALSE;
	}

	ret = cmsObj_get(pathDesc.oid, &pathDesc.iidStack, 0, (void **)&wifiRadioObj);
	if (ret != CMSRET_SUCCESS)
	{
		cmsLog_error("Could not get Wifi Radio object, ret=%d", ret);
		return FALSE;
	}

	isUpstream = wifiRadioObj->upstream;

	cmsObj_free((void **)&wifiRadioObj);

	return isUpstream;
}

/** Notify SMD and the interface stack of a WiFi link status change.
 *
 *  For upstream (WAN) SSIDs, sends CMS_MSG_WAN_LINK_UP/DOWN.
 *  For LAN SSIDs, sends CMS_MSG_WIFI_LINK_UP/DOWN and a layer-2
 *  interface event so the interface stack can react.
 */
static void notifyLinkStatusChange(const Dev2WifiSsidObject *ssidObj,
	const InstanceIdStack *iidStack, UBOOL8 isUpstream)
{
	UBOOL8 isUp = !cmsUtl_strcmp(ssidObj->status, MDMVS_UP);
	const char *side = isUpstream ? "Wan" : "Lan";
	CmsMsgType msgType;

	printf("(%s) Wifi %s %s link %s\n", _myAppName, side,
		ssidObj->name, isUp ? "up" : "down");

	if (isUpstream)
		msgType = isUp ? CMS_MSG_WAN_LINK_UP : CMS_MSG_WAN_LINK_DOWN;
	else
		msgType = isUp ? CMS_MSG_WIFI_LINK_UP : CMS_MSG_WIFI_LINK_DOWN;

	sendStatusMsgToSmd(linkMonMsgHandle, msgType, ssidObj->name);

	if (!isUpstream)
	{
		MdmPathDescriptor pathDesc = EMPTY_PATH_DESCRIPTOR;

		pathDesc.oid = MDMOID_DEV2_WIFI_SSID;
		pathDesc.iidStack = *iidStack;
		sendLayer2InterfaceEventMsg(linkMonMsgHandle,
			isUp ? MDMVS_UP : MDMVS_DOWN, &pathDesc);
	}
}

/** Check if the underlying radio object is disabled.
 *  Must be called with MDM zone locks held.
 */
static UBOOL8 isRadioDisabled(const char *lowerLayers)
{
	MdmPathDescriptor pathDesc = EMPTY_PATH_DESCRIPTOR;
	Dev2WifiRadioObject *radioObj = NULL;
	UBOOL8 disabled;
	CmsRet ret;

	ret = cmsMdm_fullPathToPathDescriptor(lowerLayers, &pathDesc);
	if (ret != CMSRET_SUCCESS || pathDesc.oid != MDMOID_DEV2_WIFI_RADIO)
	{
		cmsLog_error("Could not convert lowerLayers %s, ret=%d", lowerLayers, ret);
		return FALSE;
	}

	ret = cmsObj_get(pathDesc.oid, &pathDesc.iidStack,
		OGF_NO_VALUE_UPDATE, (void **)&radioObj);
	if (ret != CMSRET_SUCCESS)
	{
		cmsLog_error("Could not get radio object, ret=%d", ret);
		return FALSE;
	}

	disabled = !radioObj->enable;
	cmsObj_free((void **)&radioObj);
	return disabled;
}

/** Update the SSID object status in MDM based on pre-fetched hardware state
 *  and apply WMM ebtables policy accordingly.
 *
 *  This function must be called with MDM zone locks held.
 *  It uses cmsObj_setFlags(OSF_NO_RCL_CALLBACK) to write status without
 *  triggering the RCL handler side effects (rut2_sendWifiChange).
 */
static void updateSsidObjStatus(Dev2WifiSsidObject *ssidObj,
	const InstanceIdStack *iidStack,
	UBOOL8 isLinkUp, UBOOL8 isBssUp)
{
	const char *newStatus = NULL;

	/* TR-181: if the radio (lower layer) is disabled while the SSID is
	 * enabled, the SSID status must be LowerLayerDown.
	 */
	if (ssidObj->enable && isRadioDisabled(ssidObj->lowerLayers))
	{
		newStatus = MDMVS_LOWERLAYERDOWN;
	}
	else if (!ssidObj->enable)
	{
		if (!isBssUp && !cmsUtl_strcmp(ssidObj->status, MDMVS_UP))
		{
			newStatus = MDMVS_DOWN;
		}
	}
	else
	{
		if (isLinkUp && cmsUtl_strcmp(ssidObj->status, MDMVS_UP))
		{
			/* Link has come UP */
			newStatus = MDMVS_UP;
		}
		else if (!isLinkUp && !cmsUtl_strcmp(ssidObj->status, MDMVS_UP))
		{
			/* Link has gone down */
			newStatus = MDMVS_DORMANT;
		}
	}

	if (newStatus == NULL)
		return;  /* no status change */

	if (!cmsUtl_strcmp(ssidObj->status, newStatus))
		return;  /* status already correct */

	CMSMEM_REPLACE_STRING(ssidObj->status, newStatus);
	ssidObj->X_BROADCOM_COM_LastChange = cmsTms_getSeconds();

	/* Write updated status to MDM without triggering the RCL handler
	 * (which would send a WifiChange message and potentially restart wifi).
	 */
	if (cmsObj_setFlags(ssidObj, iidStack,
		OSF_NO_RCL_CALLBACK) != CMSRET_SUCCESS)
	{
		cmsLog_error("cmsObj_setFlags for %s failed", ssidObj->name);
	}

	rutQos_reconfigAllQueuesOnLayer2Intf_dev2(ssidObj->name);
	rutQos_reconfigAllClassifications_dev2(ssidObj->name);
}

static void checkWifiLinkStatusLocked_dev2(const char *intfName,
	UBOOL8 isLinkUp, UBOOL8 isBssUp)
{
	InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
	Dev2WifiSsidObject *ssidObj = NULL;
	UBOOL8 isLinkStatusChanged;
	UBOOL8 isUpstream;
	UBOOL8 found = FALSE;

	cmsLog_debug("Enter: intfName=%s isLinkUp=%d isBssUp=%d",
		intfName, isLinkUp, isBssUp);

	if (linkMonMsgHandle == NULL)
	{
		if (initLinkMonMsgHandle() != CMSRET_SUCCESS)
			return;
	}

	/*
	 * Use OGF_NO_VALUE_UPDATE to find the exact right ssidObj without
	 * calling the STL handler function.  The hardware status (isLinkUp,
	 * isBssUp) was already queried before locks were acquired.
	 */
	while (!found &&
		cmsObj_getNextFlags(MDMOID_DEV2_WIFI_SSID, &iidStack,
		OGF_NO_VALUE_UPDATE, (void **) &ssidObj) == CMSRET_SUCCESS)
	{
		if (intfName)
		{
			if (cmsUtl_strcmp(ssidObj->name, intfName))
			{
				/* not the intf that has changed status, go to next */
				cmsObj_free((void **) &ssidObj);
				continue;
			}
			else
			{
				found = TRUE;
			}
		}

		cmsLog_debug("processing status for %s", ssidObj->name);

		updateSsidObjStatus(ssidObj, &iidStack, isLinkUp, isBssUp);

		isUpstream = isSsidLowerLayerRadioUpstream(ssidObj->lowerLayers);
		cmsLog_debug("ssid %s LowerLayer %s, isUpstream=%d",
			ssidObj->name, ssidObj->lowerLayers, isUpstream);

		isLinkStatusChanged = comparePreviousLinkInfo(ssidObj->name,
				isUpstream, ssidObj->status,
				ssidObj->X_BROADCOM_COM_WlBrIndex);
		cmsLog_debug("%s: WlBrIndex=%d linkStatuschanged=%d",
				intfName, ssidObj->X_BROADCOM_COM_WlBrIndex,
				isLinkStatusChanged);


		// "linkStatusChange" includes change of parent bridge name.  That means
		// we will generate an extra WIFI_LINK_UP message in the event of a
		// parent bridge change, but that should be ok.
		if (isLinkStatusChanged)
		{
			notifyLinkStatusChange(ssidObj, &iidStack, isUpstream);
		}
		cmsObj_free((void **) &ssidObj);
	}

	return;
}
#endif /* DMP_DEVICE2_WIFIRADIO_1 */

void updateLinkStatus_dev2(const char *intfName __attribute__ ((unused)))
{
#ifdef DMP_DEVICE2_WIFIRADIO_1
	UBOOL8 gotLock = FALSE;
	CmsRet ret;
	UBOOL8 isLinkUp = FALSE;
	UBOOL8 isBssUp = FALSE;
	char bssStatus[BUFLEN_16] = {0};

	// only checks wifi interface
	if (intfName && (strncmp(intfName, WLAN_IFC_STR, strlen(WLAN_IFC_STR))))
	{
		return;
	}

	/*
	 * Query hardware status BEFORE acquiring MDM locks.
	 * wlgetBssStatus() calls "wl -i wlX bss" which can block for a long
	 * time if the driver is in a transitional state (e.g., during
	 * wlssk_restart).  Doing this outside the lock prevents holding MDM
	 * zone locks while waiting for the driver.
	 */
	isLinkUp = cmsNet_isInterfaceLinkUp(intfName);
	if (isLinkUp)
	{
		wlgetBssStatus(intfName, bssStatus, BUFLEN_16);
		if (strncasecmp(bssStatus, MDMVS_UP, strlen(MDMVS_UP)) == 0)
			isBssUp = TRUE;
	}

	/* Very important to process linkstatus events, make sure we get lock. */
	while (!gotLock)
	{
		ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT);
		if (ret != CMSRET_SUCCESS)
		{
			cmsLog_error("could not get lock, ret=%d, sleep 1 and try again...", ret);
			sleep(1);
		}
		else
		{
			gotLock = TRUE;
		}
	}

	checkWifiLinkStatusLocked_dev2(intfName, isLinkUp, isBssUp);

	cmsLck_releaseAllZoneLocks();
#endif /* DMP_DEVICE2_WIFIRADIO_1 */
	return;
}

#ifdef DMP_BASELINE_1
/**wanLinkInfoHead is the head of a linked list of WanLinkInfo structs.
 * This is used by TR98 WAN side code only.
 */
DLIST_HEAD(wanLinkInfoHead);

void updateLinkStatus_igd(const char *intfName)
{
	return;
}
#endif
