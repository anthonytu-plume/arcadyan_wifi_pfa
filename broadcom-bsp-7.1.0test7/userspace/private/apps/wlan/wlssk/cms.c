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

#include "wlssk.h"
#include "wlssk_common.h"
#include "wlssk_cms.h"
#include "wlssk_mdm.h"
#include "event.h"

#include "cms.h"
#include "cms_msg.h"
#include "cms_msg_wifi.h"
#include "cms_mdm.h"
#include "cms_util.h"
#include "mdm_object.h"
#include "ssk_util.h"
#include "rut2_wifi.h"
#include "wlssk_ops.h"

#include "cms_core.h"

#include "debug.h"
#include "nvram_api.h"

#include "bcm_retcodes.h"
#include "bcm_ulog.h"

#ifdef BUILD_NEO_BDK
#include "bcm_fsutils.h" // bcmUtl_isShutdownInProgress
#endif /* BUILD_NEO_BDK */

extern int terminalSignalReceived;
extern int restartRequired;
extern int wlssk_init_done;
extern int isBrReady;
extern unsigned long restartTargetMask;

char *cmsMsgBusName = NULL;
void *msgHandle = NULL;

int initLinkCheckDone = 0;

#define COLLECT_RESTART_MSG_PERIOD 50 //ms
#define RESTART_MSG_PERIOD 500 //ms
#define LATE_NVRAM_COMMIT_PERIOD 500 //ms


#ifdef BRCM_BDK_BUILD
#include "bdk.h"
#include "cms_msg_pubsub.h"
#endif /* BRCM_BDK_BUILD */

#include "ssk_util.h"

#ifndef RDK_BUILD
#include "thread.h"
#ifndef BUILD_NEO_BDK
// pthread identifer for the callback thread.
static pthread_t thread_ctx;

void updateLinkStatusWrapper(const char *intfName)
{
	updateLinkStatus(intfName);
}
#endif /* !BUILD_NEO_BDK */
#endif /* !RDK_BUILD */

struct wlssk_op_list ops_context = {0};
extern int act_wl_cnt;

static void mark_restart(void *data)
{
	restartRequired = 1;
	restartTargetMask |= RESTART_ALL;
}

static void execute_ops(void *data)
{
	struct wlssk_op_list *context = (struct wlssk_op_list *)data;
	wlssk_op_list_execute(context);
	memset(context, 0x0, sizeof(struct wlssk_op_list));
}

static void late_nvram_commit(void *data)
{
	nvram_commit();
}

static void handleWlanChangedEvent(CmsEntityId src, unsigned int data, char *cmd, UINT32 cmdLen)
{
	if (cmd == NULL || cmdLen == 0 || memchr(cmd, '\0', cmdLen) == NULL)
	{
		cmsLog_error("Invalid cmd: NULL or not NUL-terminated within cmdLen %u", cmdLen);
		return;
	}
	if (cmsUtl_strcmp(cmd, "Restart") == 0)
	{
#ifdef CONFIG_BDK_OPENWRT
		/* Ignore ALL restart requests while wlssk-initiated OWA sync is active.
		 * owa_sync_ignore_restart is set before requesting OWA sync,
		 * and cleared after wlssk_restart() completes.
		 * OWA's sync may trigger multiple CMS_MSG_WLAN_CHANGED events.
		 */
		if (owa_sync_ignore_restart)
		{
			cmsLog_notice("Ignoring restart request during OWA sync");
			return;
		}
#endif /* CONFIG_BDK_OPENWRT */
		/* Remove existing events for "ExecOps" as we are doing full-fledged "Restart". */
		cmsTmr_cancel(tmrHandle, execute_ops, &ops_context);
		cmsTmr_replaceIfSooner(tmrHandle, mark_restart, 0,
			RESTART_MSG_PERIOD, "WLANChangeRestart");
		return;
	}
	else if (cmsUtl_strcmp(cmd, "ExecOps") == 0)
	{
		if (cmdLen < sizeof(CmsMsgWlanChange))
		{
			cmsLog_error("Invalid cmdLen %u (expected at least %zu)",
				cmdLen, sizeof(CmsMsgWlanChange));
			return;
		}

		/* op_mapping_table[] contains privileged ops (stop hostapd/nas, kill eapd,
		 * reconfigure radios, ...). Only accept ExecOps from the EIDs that
		 * rut2_sendWifiChange() (rut2_unfwifi.c) already trusts to drive WLAN
		 * service lifecycle on BDK builds, same as processSubscribeEventMsg()
		 * does for msg->src above.
		 */
		if (src != EID_WIFI_MD && src != EID_MDM_CLI)
		{
			cmsLog_error("ExecOps request from unauthorized src eid %d", (int) src);
			return;
		}

		if (cmsTmr_isEventPresent(tmrHandle, mark_restart, NULL))
		{
			cmsLog_notice("Found Restart operation pending, skip ExecOps request!");
			return;
		}

		CmsMsgWlanChange *body;
		body = (CmsMsgWlanChange *)cmd;

		if (!wlssk_op_list_validate(&body->oplist))
		{
			return;
		}

		if (cmsTmr_isEventPresent(tmrHandle, execute_ops, &ops_context))
		{
			wlssk_op_list_merge(&ops_context, &body->oplist);
		}
		else
		{
			/* Not found existing WLANChangeExecOps events, add one here,
			 * along with its context.
			 */
			memset(&ops_context, 0x0, sizeof(ops_context));
			ops_context = body->oplist;
			cmsTmr_set(tmrHandle, execute_ops, &ops_context, RESTART_MSG_PERIOD,
					"WLANChangeExecOps");
		}
		wlssk_op_list_dump(&ops_context);
	}
	else if (strstr(cmd, "Hotplug") != NULL)
	{
		char ifname[BUF_SIZE_32] = {0}, action[BUF_SIZE_32] = {0};
		if (sscanf(cmd, "Hotplug %31s %31s", ifname, action) == 2) {
			DEBUG("ifname:%s action:%s\n", ifname, action);
			wlssk_hotplug_handler(ifname, action);
		} else {
			ERROR("Invalid hotplug command format: %s\n", cmd);
		}
	}
}

#ifdef BRCM_BDK_BUILD
static void sendSubscribeInterfaceMsg(const char *iface, UBOOL8 sub)
{
	char msgBuf[sizeof(CmsMsgHeader)+sizeof(PubSubInterfaceMsgBody)] = {0};
	CmsMsgHeader *msgHdr = (CmsMsgHeader *) msgBuf;
	PubSubInterfaceMsgBody *intfBody = (PubSubInterfaceMsgBody *) (msgHdr+1);
	CmsRet ret;

	if (iface == NULL)
	{
		cmsLog_error("iface is NULL!");
		return;
	}

	cmsLog_notice("Entered: iface=%s subscribe=%d", iface, sub);

#ifdef BUILD_NEO_BDK
	// Directly use EID_WLSSK instead of _myEid since
	// we didn't call sskUtil_setMyAppInfo() in cms_init()
	msgHdr->src = EID_WLSSK;
#else
	msgHdr->src = _myEid;
#endif /* BUILD_NEO_BDK */
	msgHdr->dst = EID_WIFI_MD;
	msgHdr->type = (sub ? CMS_MSG_SUBSCRIBE_EVENT : CMS_MSG_UNSUBSCRIBE_EVENT);
	msgHdr->wordData = PUBSUB_EVENT_INTERFACE;
	msgHdr->flags_request = (sub ? 1 : 0); // subscribe is request
	msgHdr->flags_event = (sub ? 0 : 1);   // unsubscribe is an event
	msgHdr->dataLength = sizeof(PubSubInterfaceMsgBody);

	snprintf(intfBody->intfName, sizeof(intfBody->intfName), "%s", iface);

	cmsLog_notice("Sending msgType 0x%x dataLength %d intfName %s",
		msgHdr->type, msgHdr->dataLength, intfBody->intfName);

	/** Subscribe is a request which expects a response, the reply message will
	 *  be handled in processSysMessage().
	 *  Unsubscribe is an event (no response)
	 */
	ret = cmsMsg_send(msgHandle, msgHdr);
	if (ret != CMSRET_SUCCESS)
	{
		const char *op = (sub ? "subscribe" : "unsubscribe");
		cmsLog_error("%s interface %s failed. (ret=%d)\n", op, iface, ret);
		return;
	}
	return;
}

static void processInterfaceEvent(const CmsMsgHeader *msg)
{
	PubSubInterfaceMsgBody *intfBody = (PubSubInterfaceMsgBody *) (msg+1);

	cmsLog_notice("Entered: dataLenght=%d, intfName=%s, isLinkUp=%d, isIpv4Up=%d, ipv4Addr=%s",
		msg->dataLength, intfBody->intfName, intfBody->isLinkUp, intfBody->isIpv4Up,
		intfBody->ipv4Addr);

	if (!cmsUtl_strcmp(intfBody->intfName, DFT_LAN_BRNAME) && !isBrReady)
	{
		// LinkUp: layer2, Ipv4Up/Ipv6Up: layer3
		isBrReady = intfBody->isLinkUp || intfBody->isIpv4Up || intfBody->isIpv6Up;
		cmsLog_notice("isBrReady=%d", isBrReady);
		if (isBrReady == 1)
		{
			/* Unsubscribe to default bridge interface event once we know it is ready */
			sendSubscribeInterfaceMsg(DFT_LAN_BRNAME, FALSE);
		}
	}
	return;
}

static void processSubscribeEventMsg(const CmsMsgHeader *msg)
{
	bcmuLog_notice("Entered: src=%d req=%d resp=%d event=%d wordData=%u dataLength=%d",
		msg->src, msg->flags_request, msg->flags_response,
		msg->flags_event, (unsigned int)msg->wordData, msg->dataLength);

	// The only time it makes sense for us to recieve this message is a
	// response to a subscribe of KeyValue and Interface event type from
	// wifi_md.  Reject everything else.
	if (msg->flags_response == 0)
	{
		bcmuLog_error("failed entry check! flags_response=%d wordData=%u",
			msg->flags_response, (unsigned int)msg->wordData);
		// caller will free msg.
		return;
	}

	if (msg->src != EID_WIFI_MD)
	{
		bcmuLog_error("Unexpected msg src, got %d", msg->src);
		// caller will free msg.
		return;
	}

	if (msg->wordData == PUBSUB_EVENT_INTERFACE)
	{
		processInterfaceEvent(msg);
	}
#ifndef BUILD_NEO_BDK
	else if (msg->wordData == PUBSUB_EVENT_KEY_VALUE)
	{
		processKeyValueEvent(msgHandle, msg);
	}
#endif /* !BUILD_NEO_BDK */
	else
	{
		cmsLog_error("Unsupported event type %u", (unsigned int)msg->wordData);
	}

	// caller will free msg.
	return;
}

static void processNotifyEventMsg(const CmsMsgHeader *msg)
{
	bcmuLog_notice("Entered: resp=%d wordData=%u dataLength=%d",
		msg->flags_response, (unsigned int)msg->wordData, msg->dataLength);

	if (msg->wordData == PUBSUB_EVENT_INTERFACE)
	{
		processInterfaceEvent(msg);
	}
#ifndef BUILD_NEO_BDK
	else if (msg->wordData == PUBSUB_EVENT_KEY_VALUE)
	{
		processKeyValueEvent(msgHandle, msg);
	}
#endif /* !BUILD_NEO_BDK */
	else
	{
		cmsLog_error("Unsupported event type %u", (unsigned int)msg->wordData);
	}

	// caller will free msg.
	return;
}
#endif /* BRCM_BDK_BUILD */

static void processSysMessage(CmsMsgHeader* msg)
{
	switch ((UINT32) msg->type)
	{
#ifdef BRCM_BDK_BUILD
#ifndef BUILD_NEO_BDK
#ifdef DMP_DEVICE2_BASELINE_1
	/* wlssk_mdm_init() registers EID_WLSSK as intfStackEid for its own
	 * wifi MDM instance (libmdm2_wifi.so), so these three msgs are sent
	 * here directly by mdm_send*Msg() in mdm_binaryHelper.c. Do not confuse
	 * with CMS_MSG_INTFSTACK_PROPAGATE_STATUS/STATIC_ADDRESS_CONFIG, which
	 * rut2_ip.c hardcodes to EID_SSK and wlssk never receives.
	 */
	case CMS_MSG_INTFSTACK_LOWERLAYERS_CHANGED:
		processIntfStackLowerLayersChangedMsg(msgHandle, msg);
		break;

	case CMS_MSG_INTFSTACK_OBJECT_DELETED:
		processIntfStackObjectDeletedMsg(msgHandle, msg);
		break;

	case CMS_MSG_INTFSTACK_ALIAS_CHANGED:
		processIntfStackAliasChangedMsg(msg);
		break;

#endif /* DMP_DEVICE2_BASELINE_1 */

	case CMS_MSG_MDM_INIT_DONE:
		cmsLog_notice("got MDM_INIT_DONE");
		// When we get this msg, all the intfStack msgs have been processed.
		// Do the same thing in dsl_ssk.
		if (!initLinkCheckDone)
		{
			processMdmInitDone(msgHandle, EID_WLSSK, EID_WIFI_MD, 0);
			initLinkCheckDone = TRUE;
		}
		// Subscribe to keys we want to monitor
		sendSubscribeKeyMsg(msgHandle, EID_WIFI_MD, BDK_KEY_X_BROADCOM_COM_TM);
		sendSubscribeKeyMsg(msgHandle, EID_WIFI_MD, BDK_KEY_DEVICE_QOS_PARAMS);
		break;
#endif /* !BUILD_NEO_BDK */

	case CMS_MSG_SUBSCRIBE_EVENT:
		// The response to sendSubscribeKeyMsg and sendSubscribeInterfaceMsg will come here.
		processSubscribeEventMsg(msg);
		break;

	case CMS_MSG_NOTIFY_EVENT:
		// Sys_directory is notifying us of a change in a subscribed key.
		processNotifyEventMsg(msg);
		break;

#ifndef BUILD_NEO_BDK
	case CMS_MSG_START_WL_DIAG:
		// Sys_directory is notifying us of a change in a subscribed key.
		processStartWlDiag_dev2(msg);
		break;

	case CMS_MSG_STOP_WL_DIAG:
		// Sys_directory is notifying us of a change in a subscribed key.
		processStopWlDiag_dev2();
		break;

	case CMS_MSG_WL_DIAG_COMPLETE:
		processWlDiagComplete_dev2();
		publishDiagCompleteMsg(msgHandle, msg->type);
		break;
#endif /* !BUILD_NEO_BDK */

	default:
		ERROR("unknown message type (0x%x)\n", msg->type);
#endif /* BRCM_BDK_BUILD */

	}
}

static void cmsMessageListener(void *data __attribute__ ((unused)))
{
	CmsMsgHeader* msg;
	char*         cmd = NULL;
	char          buf[BUF_SIZE_8] = {0};
	UBOOL8        commit_nvram = FALSE;
	CmsRet        ret;

	// consume all messages in queue
	while ((ret = cmsMsg_receiveWithTimeout(msgHandle, &msg,
			COLLECT_RESTART_MSG_PERIOD)) == CMSRET_SUCCESS)
	{
		switch ((UINT32) msg->type)
		{
		case CMS_MSG_SYSTEM_BOOT:
			break;

		case CMS_MSG_WLAN_CHANGED:
			cmd = (char*)(msg + 1);
			DEBUG("[%s] receive CMS_MSG_WLAN_CHANGED (data=%u)(cmdLen=%u)\n",
				__func__, (unsigned int)msg->wordData, msg->dataLength);
			handleWlanChangedEvent(msg->src, msg->wordData, cmd, msg->dataLength);
			break;

		case CMS_MSG_SET_LOG_LEVEL:
			cmsLog_setLevel(msg->wordData);
			if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS))
				!= CMSRET_SUCCESS)
			{
				cmsLog_error("send response for msg 0x%x failed, ret=%d",
					msg->type, ret);
				break;
			}
			snprintf(buf, 8, "%u", (unsigned int)msg->wordData);
			nvram_set("loglevel", buf);
			commit_nvram = TRUE;
			break;

		case CMS_MSG_SET_LOG_DESTINATION:
			cmsLog_error("SET_LOG_DESTINATION not supported."
				" Use SET_LOG_DESTINATION_MASK instead.");
			if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_INVALID_ARGUMENTS))
				!= CMSRET_SUCCESS)
			{
				cmsLog_error("send response for msg 0x%x failed, ret=%d",
					msg->type, ret);
			}
			break;

		case CMS_MSG_SET_LOG_DESTINATION_MASK:
			cmsLog_setDestination(msg->wordData);
			if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS))
				!= CMSRET_SUCCESS)
			{
				cmsLog_error("send response for msg 0x%x failed, ret=%d",
					msg->type, ret);
				break;
			}
			snprintf(buf, 8, "%u", (unsigned int)msg->wordData);
			nvram_set("logmode", buf);
			commit_nvram = TRUE;
			break;

		default:
			processSysMessage(msg);
			break;
		}

		CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
	}

	// In UNFCFG mode, nvram_commit() will try to grab the lock of D-MDM.
	// If the cms message is sent from an application which already holds
	// the D-MDM lock, and if we do nvram_commit() here, we could have a
	// dead lock. So cut loose the nvram_commit() operation in another execution cycle.
	if (commit_nvram == TRUE)
	{
		cmsTmr_set(tmrHandle, late_nvram_commit, NULL, LATE_NVRAM_COMMIT_PERIOD,
			"nvram_commit");
	}
	// if SMD is disconnected, whole system would not work properly
	// simplly terminate itself
	if (ret == CMSRET_DISCONNECTED)
	{
		terminalSignalReceived = 1;
	}
}

#ifdef BUILD_NEO_BDK
int cms_init(void)
#else
int cms_init(UBOOL8 isDistributedMdm)
#endif /* BUILD_NEO_BDK */
{
	CmsRet ret = CMSRET_SUCCESS;
	SINT32 fd;
#ifndef BUILD_NEO_BDK
	CmsMsgHeader* msg = NULL;
#ifndef RDK_BUILD
	int rc;
#endif

	cmsLog_notice("Entered: isDistributed=%d", isDistributedMdm);

	/* Same cmsTmr instance as wlssk; libssk_util uses it for debounced TR-181 stack saves. */
	sskUtil_setTmrHandle(tmrHandle);

	cmsTms_get(&bootTimestamp);

	if (isDistributedMdm)
		sskUtil_setMyAppInfo(BDK_COMP_WIFI, "wlssk", EID_WLSSK);
	else
		sskUtil_setMyAppInfo(BDK_COMP_CMS_CLASSIC, "wlssk", EID_WLSSK);

	// Connect to the "CMS message bus".
	// For classic CMS, wlssk will attach to SMD_MESSAGE_ADDR,
	// For distributed MDM, it will attach to WIFI_MSG_BUS
	cmsMsgBusName = (isDistributedMdm) ? WIFI_MSG_BUS : SMD_MESSAGE_ADDR;
#else
	cmsLog_notice("Entered");
	cmsMsgBusName = WIFI_MSG_BUS;
#endif /* !BUILD_NEO_BDK */
	cmsLog_notice("initializing msg bus %s", cmsMsgBusName);

	ret = cmsMsg_initOnBus(EID_WLSSK, 0, cmsMsgBusName, &msgHandle);
	if (ret != CMSRET_SUCCESS)
	{
		cmsLog_error("msg initialization on %s failed, ret=%d", cmsMsgBusName, ret);
		return ret;
	}

#ifndef BUILD_NEO_BDK
	ret = wlssk_mdm_init(isDistributedMdm, msgHandle);
	if (ret != CMSRET_SUCCESS)
	{
		cmsLog_error("MdmInit failed, ret=%d", ret);
		cmsMsg_cleanup(&msgHandle);
		return ret;
	}

	cmsLog_debug("consume messages before init\n");
	while ((ret = cmsMsg_receiveWithTimeout(msgHandle, &msg,
			COLLECT_RESTART_MSG_PERIOD)) == CMSRET_SUCCESS)
	{
		processSysMessage(msg);
		CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
	}

#ifndef RDK_BUILD
	// Create thread to handle async events and callbacks.
	rc = pthread_create(&thread_ctx, NULL, link_monitor_thread, &updateLinkStatusWrapper);
	if (rc != 0)
	{
		cmsLog_error("pthread_create failed, errno=%d\n", errno);
		return CMSRET_INTERNAL_ERROR;
	}
#endif
#endif /* !BUILD_NEO_BDK */

	ret = cmsMsg_getEventHandle(msgHandle, &fd);
	wlssk_register_listener(fd, cmsMessageListener, NULL);

#ifdef BRCM_BDK_BUILD
	/* Subscribe to default bridge interface event */
	sendSubscribeInterfaceMsg(DFT_LAN_BRNAME, TRUE);
#endif /* BRCM_BDK_BUILD */

	return ret;
}

void cms_cleanup()
{
	int fd;

#ifndef BUILD_NEO_BDK
#ifndef RDK_BUILD
	pthread_join(thread_ctx, NULL);
	cmsLog_debug("thread exit! \n");
#endif
#endif /* !BUILD_NEO_BDK */

	cmsMsg_getEventHandle(msgHandle, &fd);
	wlssk_deregister_listener(fd);
#ifndef BUILD_NEO_BDK
	cmsMdm_cleanup();
#endif /* !BUILD_NEO_BDK */
	cmsMsg_cleanup(&msgHandle);
}

#ifndef BUILD_NEO_BDK
#ifdef DMP_DEVICE2_WIFIACCESSPOINT_1
static void sendUpdateAssociatedDev(STAEVT_INFO event)
{
	unsigned int op = ACTIVE_ENTRY;

	if (event.type == STA_DISCONNECTED)
		op = INACTIVE_ENTRY;

	cmsLog_debug("ifname:%s mac:%s instance:%u op=%u",
		event.ifname, event.mac, event.instance, op);

	rutWifi_sendAPClientAssocChanged_dev2(event.ifname, event.mac, event.instance, op);
}

void cms_update_associated_device_dev2(STAEVT_INFO event)
{
	CmsRet ret;
	InstanceIdStack *p_apIidStack, apIidStack = EMPTY_INSTANCE_ID_STACK;
	InstanceIdStack adIidStack = EMPTY_INSTANCE_ID_STACK;
	Dev2WifiAccessPointObject *apObj = NULL;
	Dev2WifiAssociatedDeviceObject *associatedDeviceObj = NULL;
	int found = FALSE;
	UINT32 maxAllowed = MAX_ASSOCIATED_DEVICE_PER_AP;

	if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
	{
		cmsLog_error("could not get lock, ret=%d", ret);
		cmsLck_dumpInfo();
		return;
	}

	// find target AccessPoint object.
	while ((ret = cmsObj_getNextFlags(MDMOID_DEV2_WIFI_ACCESS_POINT, &apIidStack,
		OGF_NO_VALUE_UPDATE, (void **)&apObj)) == CMSRET_SUCCESS)
	{
		char nameBuf[IFNAME_LEN] = {0};
		if (qdmWifi_getIntfNameBySsidFullPathLocked_dev2(apObj->SSIDReference, nameBuf)
			== CMSRET_SUCCESS)
		{
			if (strcasecmp(nameBuf, event.ifname) == 0) // found
			{
				found = TRUE;
				if (apObj->maxAllowedAssociations > 0)
					maxAllowed = apObj->maxAllowedAssociations;
				cmsObj_free((void **)&apObj);
				break;
			}
		}
		cmsObj_free((void **)&apObj);
	}

	if (!found)
		goto exit;

	p_apIidStack = &apIidStack;

	if (event.type == STA_CONNECTED)
	{
		int adCount = 0;
		cmsLog_debug("To add or update sta\n");
		while ((ret = cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_WIFI_ASSOCIATED_DEVICE,
			p_apIidStack, &adIidStack, OGF_NO_VALUE_UPDATE,
			(void **)&associatedDeviceObj)) == CMSRET_SUCCESS)
		{
			if (cmsUtl_strcasecmp(event.mac, associatedDeviceObj->MACAddress) == 0)
			{
				// find matched associated device object
				cmsLog_debug("find associated device MAC:%s",
					associatedDeviceObj->MACAddress);
				break;
			}
			adCount++;
			cmsObj_free((void **) &associatedDeviceObj);
		}

		if (associatedDeviceObj)
		{
			// Update existed instance
			cmsLog_debug("find sta and update it\n");
			associatedDeviceObj->active = event.type;
			associatedDeviceObj->authenticationState = event.type;
			cmsObj_set(associatedDeviceObj, &adIidStack);
			event.instance = PEEK_INSTANCE_ID(&adIidStack);
			sendUpdateAssociatedDev(event);
			cmsObj_free((void **) &associatedDeviceObj);
		}
		else
		{
			if (adCount >= maxAllowed)
			{
				cmsLog_error("AssociatedDevice cap reached on %s (%d >= %u), "
					"dropping %s",
					event.ifname, adCount, maxAllowed, event.mac);
				goto exit;
			}
			cmsLog_debug("could not find sta, need to add a new one");
			memcpy(&adIidStack, p_apIidStack, sizeof(InstanceIdStack));
			if ((ret = cmsObj_addInstance(MDMOID_DEV2_WIFI_ASSOCIATED_DEVICE,
				&adIidStack)) == CMSRET_SUCCESS)
			{
				char assocTimeBuf[BUFLEN_128] = {0};

				cmsTms_getXSIDateTime(0, assocTimeBuf, sizeof(assocTimeBuf));
				if (cmsObj_get(MDMOID_DEV2_WIFI_ASSOCIATED_DEVICE,
					&adIidStack, OGF_NO_VALUE_UPDATE,
					(void **)&associatedDeviceObj) != CMSRET_SUCCESS)
				{
					cmsLog_error("failed to get associatedDeviceObj");
					cmsObj_deleteInstance(MDMOID_DEV2_WIFI_ASSOCIATED_DEVICE,
						&adIidStack);
					goto exit;
				}
				CMSMEM_REPLACE_STRING(associatedDeviceObj->MACAddress, event.mac);
				associatedDeviceObj->active = event.type;
				associatedDeviceObj->authenticationState = event.type;
				CMSMEM_REPLACE_STRING(associatedDeviceObj->associationTime,
					assocTimeBuf);
				CMSMEM_REPLACE_STRING(associatedDeviceObj->X_BROADCOM_COM_BssIfname,
					event.ifname);
				cmsObj_set(associatedDeviceObj, &adIidStack);
				event.instance = PEEK_INSTANCE_ID(&adIidStack);
				sendUpdateAssociatedDev(event);
				cmsObj_free((void **) &associatedDeviceObj);
			}
			else
			{
				cmsLog_error("could not add _Dev2WifiAssociatedDeviceObject"
					" instance, ret=%d", ret);
			}
		}
	}
	else if (event.type == STA_DISCONNECTED)
	{
		cmsLog_debug("To delete sta\n");
		while ((ret = cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_WIFI_ASSOCIATED_DEVICE,
				p_apIidStack, &adIidStack, OGF_NO_VALUE_UPDATE,
				(void **)&associatedDeviceObj)) == CMSRET_SUCCESS)
		{
			if (cmsUtl_strcasecmp(event.mac, associatedDeviceObj->MACAddress) == 0)
			{
				// find matched associated device object
				cmsLog_debug("find associated device MAC:%s",
					associatedDeviceObj->MACAddress);
				break;
			}
			cmsObj_free((void **) &associatedDeviceObj);
		}

		if (associatedDeviceObj)
		{
			// Update existed instance
			cmsLog_debug("find sta and delete it\n");
			cmsObj_deleteInstance(MDMOID_DEV2_WIFI_ASSOCIATED_DEVICE, &adIidStack);
			cmsObj_free((void **) &associatedDeviceObj);
		}
		else
			cmsLog_debug("could not find sta");
	}

exit:
	cmsLck_releaseLock();
	return;
}

void cms_remove_all_associated_devices_dev2(int radio_idx)
{
	CmsRet ret;
	InstanceIdStack *p_apIidStack, apIidStack = EMPTY_INSTANCE_ID_STACK;
	InstanceIdStack adIidStack = EMPTY_INSTANCE_ID_STACK;
	Dev2WifiAccessPointObject *apObj = NULL;
	Dev2WifiAssociatedDeviceObject *associatedDeviceObj = NULL;

	if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
	{
		cmsLog_error("could not get lock, ret=%d", ret);
		cmsLck_dumpInfo();
		return;
	}

	// find target AccessPoint object.
	while ((ret = cmsObj_getNextFlags(MDMOID_DEV2_WIFI_ACCESS_POINT, &apIidStack,
			OGF_NO_VALUE_UPDATE, (void **)&apObj)) == CMSRET_SUCCESS)
	{
		if (radio_idx == apObj->X_BROADCOM_COM_Adapter)
		{
			p_apIidStack = &apIidStack;
			cmsLog_debug("To delete all sta for wl%d.%d",
				apObj->X_BROADCOM_COM_Adapter, apObj->X_BROADCOM_COM_Index);
			while ((ret = cmsObj_getNextInSubTree(MDMOID_DEV2_WIFI_ASSOCIATED_DEVICE,
					p_apIidStack, &adIidStack, (void **)&associatedDeviceObj))
					== CMSRET_SUCCESS)
			{
				cmsLog_debug("Delete MDMOID_DEV2_WIFI_ASSOCIATED_DEVICE (%s)",
					cmsMdm_dumpIidStack(&adIidStack));
				cmsObj_deleteInstance(MDMOID_DEV2_WIFI_ASSOCIATED_DEVICE,
					&adIidStack);
				cmsObj_free((void **) &associatedDeviceObj);

				INIT_INSTANCE_ID_STACK(&adIidStack);
			}
		}
		cmsObj_free((void **)&apObj);
	}

	cmsLck_releaseLock();
	return;
}
#endif /* DMP_DEVICE2_WIFIACCESSPOINT_1 */

#ifdef DMP_X_BROADCOM_COM_WIFILAN_1
void cms_update_associated_device_igd(STAEVT_INFO event)
{
	CmsRet ret;
	InstanceIdStack *p_lanWlanIidStack, lanWlanIidStack = EMPTY_INSTANCE_ID_STACK;
	InstanceIdStack adIidStack = EMPTY_INSTANCE_ID_STACK;
	_LanWlanObject *lanWlanObj = NULL;
	_LanWlanAssociatedDeviceEntryObject *assocDevObj = NULL;
	int found = FALSE;

	if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
	{
		cmsLog_error("could not get lock, ret=%d", ret);
		cmsLck_dumpInfo();
		return;
	}
	cmsLck_setHoldTimeWarnThresh(SSK_LINK_LOCK_WARNTHRESH);

	// find target lanWlan object.
	while ((ret = cmsObj_getNext(MDMOID_LAN_WLAN, &lanWlanIidStack, (void **)&lanWlanObj))
		== CMSRET_SUCCESS)
	{
		if (cmsUtl_strcasecmp(event.ifname, lanWlanObj->X_BROADCOM_COM_IfName) == 0)
		{
			// find matched lanWlan object
			cmsLog_debug("find lanWlan ifname:%s", lanWlanObj->X_BROADCOM_COM_IfName);
			found = TRUE;
			break;
		}
		cmsObj_free((void **) &lanWlanObj);
	}

	if (!found)
		goto exit;

	p_lanWlanIidStack = &lanWlanIidStack;

	// add, update or delete LanWlanAssociatedDeviceEntryObject
	if (event.type == STA_CONNECTED)
	{
		int adCount = 0;
		cmsLog_debug("To add or update sta\n");
		while ((ret = cmsObj_getNextInSubTree(MDMOID_LAN_WLAN_ASSOCIATED_DEVICE_ENTRY,
			p_lanWlanIidStack, &adIidStack, (void **)&assocDevObj)) == CMSRET_SUCCESS)
		{
			if (cmsUtl_strcasecmp(event.mac, assocDevObj->associatedDeviceMACAddress)
				== 0)
			{
				// find matched associated device object
				cmsLog_debug("find associated device MAC:%s",
					assocDevObj->associatedDeviceMACAddress);
				break;
			}
			adCount++;
			cmsObj_free((void **) &assocDevObj);
		}

		if (assocDevObj)
		{
			// Update existed instance
			cmsLog_debug("find sta and update it\n");
			assocDevObj->X_BROADCOM_COM_Associated = event.type;
			assocDevObj->X_BROADCOM_COM_Authorized = event.type;
			cmsObj_set(assocDevObj, &adIidStack);
			cmsObj_free((void **) &assocDevObj);
		}
		else
		{
			if (adCount >= MAX_ASSOCIATED_DEVICE_PER_AP)
			{
				cmsLog_error("AssociatedDevice cap reached on %s, dropping %s",
					event.ifname, event.mac);
				goto exit;
			}
			cmsLog_debug("could not find sta, need to add a new one");
			memcpy(&adIidStack, p_lanWlanIidStack, sizeof(InstanceIdStack));
			if ((ret = cmsObj_addInstance(MDMOID_LAN_WLAN_ASSOCIATED_DEVICE_ENTRY,
				&adIidStack)) == CMSRET_SUCCESS)
			{
				if (cmsObj_get(MDMOID_LAN_WLAN_ASSOCIATED_DEVICE_ENTRY, &adIidStack,
					0, (void **)&assocDevObj) != CMSRET_SUCCESS)
				{
					cmsLog_error("failed to get assocDevObj");
					cmsObj_deleteInstance(
						MDMOID_LAN_WLAN_ASSOCIATED_DEVICE_ENTRY,
						&adIidStack);
					goto exit;
				}
				CMSMEM_REPLACE_STRING(assocDevObj->associatedDeviceMACAddress,
					event.mac);
				assocDevObj->X_BROADCOM_COM_Associated = event.type;
				assocDevObj->X_BROADCOM_COM_Authorized = event.type;
				CMSMEM_REPLACE_STRING(assocDevObj->X_BROADCOM_COM_Ifcname,
					event.ifname);
				CMSMEM_REPLACE_STRING(assocDevObj->X_BROADCOM_COM_Ssid,
					lanWlanObj->SSID);
				cmsObj_set(assocDevObj, &adIidStack);
				cmsObj_free((void **) &assocDevObj);
			}
			else
			{
				cmsLog_error("could not add _LanWlanAssociatedDeviceEntryObject"
					" instance, ret=%d", ret);
			}
		}
	}
	else if (event.type == STA_DISCONNECTED)
	{
		cmsLog_debug("To delete sta\n");
		while ((ret = cmsObj_getNextInSubTree(MDMOID_LAN_WLAN_ASSOCIATED_DEVICE_ENTRY,
			p_lanWlanIidStack, &adIidStack, (void **)&assocDevObj)) == CMSRET_SUCCESS)
		{
			if (cmsUtl_strcasecmp(event.mac, assocDevObj->associatedDeviceMACAddress)
				== 0)
			{
				// find matched associated device object
				cmsLog_debug("find associated device MAC:%s",
					assocDevObj->associatedDeviceMACAddress);
				break;
			}
			cmsObj_free((void **) &assocDevObj);
		}

		if (assocDevObj)
		{
			// Update existed instance
			cmsLog_debug("find sta and delete it\n");
			cmsObj_deleteInstance(MDMOID_LAN_WLAN_ASSOCIATED_DEVICE_ENTRY, &adIidStack);
			cmsObj_free((void **) &assocDevObj);
		}
		else
			cmsLog_debug("could not find sta");
	}

	cmsObj_free((void **) &lanWlanObj);

exit:
	cmsLck_releaseAllZoneLocks();
	return;
}

void cms_remove_all_associated_devices_igd(int radio_idx)
{
	CmsRet ret;
	InstanceIdStack *p_lanWlanIidStack, lanWlanIidStack = EMPTY_INSTANCE_ID_STACK;
	InstanceIdStack adIidStack = EMPTY_INSTANCE_ID_STACK;
	_LanWlanObject *lanWlanObj = NULL;
	_LanWlanAssociatedDeviceEntryObject *assocDevObj = NULL;
	char radioName[8] = {0};

	snprintf(radioName, sizeof(radioName)-1, "%s%d", WLAN_IFC_STR, radio_idx);

	if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
	{
		cmsLog_error("could not get lock, ret=%d", ret);
		cmsLck_dumpInfo();
		return;
	}
	cmsLck_setHoldTimeWarnThresh(SSK_LINK_LOCK_WARNTHRESH);

	// find target lanWlan object.
	while ((ret = cmsObj_getNext(MDMOID_LAN_WLAN, &lanWlanIidStack, (void **)&lanWlanObj))
		== CMSRET_SUCCESS)
	{
		if (cmsUtl_strstr(lanWlanObj->X_BROADCOM_COM_IfName, radioName) != NULL)
		{
			cmsLog_debug("To delete all sta for %s", lanWlanObj->X_BROADCOM_COM_IfName);
			p_lanWlanIidStack = &lanWlanIidStack;
			INIT_INSTANCE_ID_STACK(&adIidStack);
			while ((ret =
				cmsObj_getNextInSubTree(MDMOID_LAN_WLAN_ASSOCIATED_DEVICE_ENTRY,
					p_lanWlanIidStack, &adIidStack, (void **)&assocDevObj))
				== CMSRET_SUCCESS)
			{
				cmsLog_debug("Delete MDMOID_LAN_WLAN_ASSOCIATED_DEVICE_ENTRY (%s)",
					cmsMdm_dumpIidStack(&adIidStack));
				cmsObj_deleteInstance(MDMOID_LAN_WLAN_ASSOCIATED_DEVICE_ENTRY,
					&adIidStack);
				cmsObj_free((void **) &assocDevObj);

				INIT_INSTANCE_ID_STACK(&adIidStack);
			}
		}
		cmsObj_free((void **) &lanWlanObj);
	}

	cmsLck_releaseAllZoneLocks();
	return;
}
#endif /* DMP_X_BROADCOM_COM_WIFILAN_1 */
#endif /* !BUILD_NEO_BDK */

#ifdef BUILD_NEO_BDK
/**
 * @brief Send Layer2 interface event message to sys_directory
 *
 * Publishes WiFi SSID interface status changes to sys_directory so that
 * other components (e.g., sysmgmt) can track interface state.
 *
 * @param intfName    Interface name (e.g., "wl0", "wl1")
 * @param status      Status string: "Up" or "Down" (or other MDMVS_* values)
 * @param wlBrIndex   Bridge index for the WiFi interface
 * @param fullpath    TR-181 fullpath (e.g., "Device.WiFi.SSID.1")
 */
void sendWifiLayer2InterfaceEventMsg(const char *intfName, const char *status,
                                 int wlBrIndex, const char *fullpath)
{
	char msgBuf[sizeof(CmsMsgHeader) + sizeof(PubSubInterfaceMsgBody)] = {0};
	CmsMsgHeader *msgHdr = (CmsMsgHeader *)msgBuf;
	PubSubInterfaceMsgBody *msgBody = (PubSubInterfaceMsgBody *)(msgHdr + 1);
	CmsRet ret;

	if (bcmUtl_isShutdownInProgress())
	{
		cmsLog_notice("system shutdown in progress, do nothing");
		return;
	}

	if (msgHandle == NULL)
	{
		cmsLog_error("msgHandle is NULL, cannot send Layer2 interface event");
		return;
	}

	if (intfName == NULL || status == NULL)
	{
		cmsLog_error("Invalid parameters: intfName=%p status=%p", intfName, status);
		return;
	}

	cmsLog_notice("Entered: intfName=%s status=%s wlBrIndex=%d fullpath=%s",
	              intfName, status, wlBrIndex, fullpath ? fullpath : "(null)");

	/* Fill in interface-specific data */
	snprintf(msgBody->intfName, sizeof(msgBody->intfName), "%s", intfName);
	msgBody->wlBrIndex = wlBrIndex;
	msgBody->isLayer2 = 1;
	msgBody->isLinkUp = (cmsUtl_strcmp(status, "Up") == 0) ? 1 : 0;
	snprintf(msgBody->pubCompName, sizeof(msgBody->pubCompName), BDK_COMP_WIFI);

	if (fullpath != NULL)
	{
		snprintf(msgBody->fullpath, sizeof(msgBody->fullpath), "%s", fullpath);
	}

	/* Fill in message header */
	msgHdr->src = EID_WLSSK;
	msgHdr->dst = EID_SYSMGMT_MD;
	msgHdr->type = CMS_MSG_PUBLISH_EVENT;
	msgHdr->wordData = PUBSUB_EVENT_INTERFACE;
	msgHdr->flags_event = 1;
	msgHdr->dataLength = sizeof(PubSubInterfaceMsgBody);

	ret = cmsMsg_send(msgHandle, msgHdr);
	if (ret != CMSRET_SUCCESS)
	{
		cmsLog_error("Failed to send Layer2 interface event msg for %s: ret=%d",
		             intfName, ret);
	}
	else
	{
		cmsLog_notice("Published Layer2 interface event: %s status=%s wlBrIndex=%d",
		              intfName, status, wlBrIndex);
	}
}

void sendApClientAssocChangedMsg(const char *ifname, unsigned int staInstance,
                                 unsigned int op, const char *macAddr)
{
	char msgBuf[sizeof(CmsMsgHeader) + sizeof(PubSubKeyValueMsgBody) + 128] = {0};
	CmsMsgHeader *msgHdr = (CmsMsgHeader *)msgBuf;
	PubSubKeyValueMsgBody *kvBody = (PubSubKeyValueMsgBody *)(msgHdr + 1);
	char *value = (char *)(kvBody + 1);
	CmsRet ret;

	if (bcmUtl_isShutdownInProgress())
	{
		cmsLog_notice("system shutdown in progress, do nothing");
		return;
	}

	if (msgHandle == NULL)
	{
		cmsLog_error("msgHandle is NULL, cannot send AP_CLIENT_ASSOC_CHANGED");
		return;
	}

	if (ifname == NULL || macAddr == NULL)
	{
		cmsLog_error("Invalid params: ifname=%p macAddr=%p", ifname, macAddr);
		return;
	}

	/* Key: "AP_CLIENT_ASSOC_CHANGED:<ifname>" */
	snprintf(kvBody->key, sizeof(kvBody->key), "%s:%s",
	         BDK_KEY_AP_CLIENT_ASSOC_CHANGED_PREFIX, ifname);

	/* Value: "<instance>:<op>:<MAC>" */
	snprintf(value, 128, "%u:%u:%s", staInstance, op, macAddr);
	kvBody->valueLen = strlen(value) + 1;

	msgHdr->src = EID_WLSSK;
	msgHdr->dst = EID_SYSMGMT_MD;
	msgHdr->flags_event = 1;
	msgHdr->type = CMS_MSG_PUBLISH_EVENT;
	msgHdr->wordData = PUBSUB_EVENT_KEY_VALUE;
	msgHdr->dataLength = sizeof(PubSubKeyValueMsgBody) + kvBody->valueLen;

	ret = cmsMsg_send(msgHandle, msgHdr);
	if (ret != CMSRET_SUCCESS)
	{
		cmsLog_error("Failed to send AP_CLIENT_ASSOC_CHANGED for %s mac=%s: ret=%d",
		             ifname, macAddr, ret);
	}
	else
	{
		cmsLog_notice("Published AP_CLIENT_ASSOC_CHANGED: "
		              "ifname=%s instance=%u op=%u mac=%s",
		              ifname, staInstance, op, macAddr);
	}
}
#endif /* BUILD_NEO_BDK */

#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */
