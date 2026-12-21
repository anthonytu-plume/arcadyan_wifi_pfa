/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2026:proprietary:standard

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

#include <stdlib.h>
#include <string.h>
#include <amxc/amxc.h>

#include "amxb_bus.h"
#include "debug.h"
#include "event_neo_bdk.h"

extern void sendWifiLayer2InterfaceEventMsg(const char *intfName, const char *status,
	int wlBrIndex, const char *fullpath);
extern void sendApClientAssocChangedMsg(const char *ifname, unsigned int staInstance,
	unsigned int op, const char *macAddr);

/*
 * Query SSID object and publish Layer2 interface event
 */
void publish_ssid_layer2_event(const char* path,
	const char* status_override,
	int brindex_override)
{
	amxc_var_t result;
	int rc;
	const char* intfName = NULL;
	const char* status = status_override;
	int wlBrIndex = brindex_override;
	char fullpath[256] = {0};

	amxc_var_init(&result);
	rc = amxb_bus_get(path, &result);
	if (rc != 0) {
		ERROR("Failed to get SSID object %s: rc=%d", path, rc);
		amxc_var_clean(&result);
		return;
	}

	{
		const amxc_var_t* obj_data = GETP_ARG(&result, "0");
		if (obj_data == NULL) {
			ERROR("Empty result for %s", path);
			amxc_var_clean(&result);
			return;
		}

		obj_data = GET_ARG(obj_data, path);
		if (obj_data == NULL) {
			ERROR("Object %s not found in result", path);
			amxc_var_clean(&result);
			return;
		}

		const amxc_var_t* nameVar = GET_ARG(obj_data, "Name");
		if (nameVar != NULL) {
			intfName = amxc_var_constcast(cstring_t, nameVar);
		}

		if (status == NULL) {
			const amxc_var_t* statusVar = GET_ARG(obj_data, "Status");
			if (statusVar != NULL) {
				status = amxc_var_constcast(cstring_t, statusVar);
			}
		}

		if (wlBrIndex < 0) {
			const amxc_var_t* brIndexVar =
				GET_ARG(obj_data, "X_BROADCOM_COM_WlBrIndex");
			if (brIndexVar != NULL) {
				wlBrIndex = amxc_var_dyncast(int32_t, brIndexVar);
			}
		}
	}

	if (intfName == NULL) {
		ERROR("Could not get interface name for %s", path);
		amxc_var_clean(&result);
		return;
	}

	if (status == NULL) {
		ERROR("Could not get status for %s", path);
		amxc_var_clean(&result);
		return;
	}

	snprintf(fullpath, sizeof(fullpath), "Device.%s", path);
	size_t len = strlen(fullpath);
	if (len > 0 && fullpath[len - 1] == '.') {
		fullpath[len - 1] = '\0';
	}

	NOTICE("Publishing Layer2 event: intfName=%s status=%s wlBrIndex=%d fullpath=%s",
		intfName, status, wlBrIndex, fullpath);

	sendWifiLayer2InterfaceEventMsg(intfName, status, wlBrIndex, fullpath);

	amxc_var_clean(&result);
}

/*
 * Handle WiFi SSID Status change
 *
 * When Status changes to/from "Up", publish the interface event to sys_directory
 * so other components can track WiFi interface state.
 */
static void handle_ssid_status_change(const char* path,
	const char* old_status,
	const char* new_status)
{
	if (path == NULL || old_status == NULL || new_status == NULL) {
		return;
	}

	if (strcmp(old_status, new_status) == 0) {
		return;
	}

	if (strcmp(old_status, STATUS_UP) != 0 && strcmp(new_status, STATUS_UP) != 0) {
		return;
	}

	NOTICE("SSID Status changed: %s -> %s for %s",
		old_status, new_status, path);

	publish_ssid_layer2_event(path, new_status, -1);
}

/*
 * Handle WiFi SSID WlBrIndex change
 *
 * When X_BROADCOM_COM_WlBrIndex changes, publish the interface event to
 * sys_directory so sysmgmt can update bridge assignments.
 */
static void handle_ssid_brindex_change(const char* path,
	const char* old_val,
	const char* new_val)
{
	int new_brindex;

	if (path == NULL || new_val == NULL) {
		return;
	}

	if (old_val != NULL && strcmp(old_val, new_val) == 0) {
		return;
	}

	new_brindex = atoi(new_val);

	NOTICE("SSID WlBrIndex changed: %s -> %s for %s",
		old_val ? old_val : "(null)", new_val, path);

	publish_ssid_layer2_event(path, NULL, new_brindex);
}

/*
 * Get the BSS interface name for a given WiFi.AccessPoint path
 *
 * Queries SSIDReference from the AccessPoint object, strips the "Device."
 * prefix, then queries the SSID object for its Name field.
 *
 * @param ap_path    Object path (e.g., "WiFi.AccessPoint.1.")
 * @param ifname_out Buffer to receive the interface name (e.g., "wl0.1")
 * @param ifname_len Size of ifname_out buffer
 *
 * @return 0 on success, -1 on failure
 */
static int get_ap_ifname(const char *ap_path, char *ifname_out, size_t ifname_len)
{
	amxc_var_t result;
	const char *ssid_ref = NULL;
	char ssid_path[128] = {0};
	int rc = -1;

	amxc_var_init(&result);

	if (amxb_bus_get(ap_path, &result) != 0) {
		ERROR("Failed to get AccessPoint object %s", ap_path);
		goto exit;
	}

	{
		const amxc_var_t *obj = GETP_ARG(&result, "0");
		if (obj) obj = GET_ARG(obj, ap_path);
		if (obj == NULL) {
			ERROR("AccessPoint object %s not found in result", ap_path);
			goto exit;
		}
		const amxc_var_t *ref = GET_ARG(obj, "SSIDReference");
		if (ref) ssid_ref = amxc_var_constcast(cstring_t, ref);
	}

	if (ssid_ref == NULL) {
		ERROR("No SSIDReference in AccessPoint %s", ap_path);
		goto exit;
	}

	/* SSIDReference is a full TR-181 path (e.g. "Device.WiFi.SSID.2.").
	 * Strip the "Device." prefix for amxb_bus_get.
	 */
	if (strncmp(ssid_ref, "Device.", 7) == 0) {
		snprintf(ssid_path, sizeof(ssid_path), "%s", ssid_ref + 7);
	} else {
		snprintf(ssid_path, sizeof(ssid_path), "%s", ssid_ref);
	}

	/* Ensure path ends with '.' */
	{
		size_t len = strlen(ssid_path);
		if (len > 0 && ssid_path[len - 1] != '.') {
			strncat(ssid_path, ".", sizeof(ssid_path) - len - 1);
		}
	}

	amxc_var_clean(&result);
	amxc_var_init(&result);

	if (amxb_bus_get(ssid_path, &result) != 0) {
		ERROR("Failed to get SSID object %s", ssid_path);
		goto exit;
	}

	{
		const amxc_var_t *obj = GETP_ARG(&result, "0");
		if (obj) obj = GET_ARG(obj, ssid_path);
		if (obj == NULL) {
			ERROR("SSID object %s not found in result", ssid_path);
			goto exit;
		}
		const amxc_var_t *name = GET_ARG(obj, "Name");
		if (name) {
			const char *ifname = amxc_var_constcast(cstring_t, name);
			if (ifname) {
				snprintf(ifname_out, ifname_len, "%s", ifname);
				rc = 0;
			}
		}
	}

exit:
	amxc_var_clean(&result);
	return rc;
}

/*
 * Event handler for WiFi AccessPoint AssociatedDevice instance events
 *
 * Called on dm:instance-added and dm:instance-removed for AssociatedDevice
 * objects under WiFi.AccessPoint.{i}. Publishes AP_CLIENT_ASSOC_CHANGED
 * key-value events to sys_directory so other components track connected
 * clients.
 *
 * Event data structure (tr181-wifi):
 * {
 *     "notification": "dm:instance-added" | "dm:instance-removed",
 *     "path": "WiFi.AccessPoint.1.AssociatedDevice." or "...AssociatedDevice.N.",
 *     "index": N,
 *     "keys": { },   // often empty
 *     "parameters": { "MACAddress", "X_BROADCOM_COM_BssIfname", ... }
 * }
 */
void wifi_ap_assocdev_event_handler(const char* const sig_name,
	const amxc_var_t* const data,
	void* const priv)
{
	const char *notification;
	const char *path;
	const char *mac = NULL;
	const char *bss_if = NULL;
	const char *assocdev_marker;
	const amxc_var_t *params;
	char ap_path[128] = {0};
	char ifname[64] = {0};
	unsigned int instance = 0;
	unsigned int op;

	(void)priv;
	(void)sig_name;

	if (data == NULL) {
		return;
	}

	notification = GETP_CHAR(data, "notification");
	path = GETP_CHAR(data, "path");

	if (notification == NULL || path == NULL) {
		return;
	}

	NOTICE("AssocDev event: notification='%s', path='%s'", notification, path);

	if (strcmp(notification, "dm:instance-added") == 0) {
		op = ASSOCDEV_OP_ACTIVE;
	} else if (strcmp(notification, "dm:instance-removed") == 0) {
		op = ASSOCDEV_OP_INACTIVE;
	} else {
		return;
	}

	params = GETP_ARG(data, "parameters");
	if (params != NULL && amxc_var_type_of(params) == AMXC_VAR_ID_HTABLE) {
		const amxc_var_t *mac_var = GET_ARG(params, "MACAddress");
		const amxc_var_t *bss_var = GET_ARG(params, "X_BROADCOM_COM_BssIfname");

		if (mac_var != NULL) {
			mac = amxc_var_constcast(cstring_t, mac_var);
		}
		if (bss_var != NULL) {
			bss_if = amxc_var_constcast(cstring_t, bss_var);
		}
	}

	if (mac == NULL || mac[0] == '\0') {
		ERROR("No parameters.MACAddress in AssocDev event for %s", path);
		return;
	}

	/* Extract AP path and instance number from the AssociatedDevice path.
	 * e.g. "WiFi.AccessPoint.1.AssociatedDevice.3."
	 *   -> ap_path  = "WiFi.AccessPoint.1."
	 *   -> instance = 3, or use top-level "index" if path has no trailing N
	 */
	assocdev_marker = strstr(path, "AssociatedDevice.");
	if (assocdev_marker == NULL) {
		ERROR("Unexpected AssocDev path format: %s", path);
		return;
	}

	{
		size_t ap_path_len = (size_t)(assocdev_marker - path);
		if (ap_path_len >= sizeof(ap_path)) {
			ERROR("AP path too long in: %s", path);
			return;
		}
		strncpy(ap_path, path, ap_path_len);
		ap_path[ap_path_len] = '\0';
	}

	{
		const char *instp = assocdev_marker + strlen("AssociatedDevice.");

		if (*instp >= '0' && *instp <= '9') {
			instance = (unsigned int)atoi(instp);
		}
	}
	if (instance == 0) {
		const amxc_var_t *idx_var = GETP_ARG(data, "index");

		if (idx_var != NULL) {
			instance = (unsigned int)amxc_var_dyncast(uint32_t, idx_var);
		}
	}
	if (instance == 0) {
		ERROR("Could not resolve AssociatedDevice instance index for %s", path);
		return;
	}

	if (bss_if != NULL && bss_if[0] != '\0') {
		snprintf(ifname, sizeof(ifname), "%s", bss_if);
	} else if (get_ap_ifname(ap_path, ifname, sizeof(ifname)) != 0) {
		ERROR("Could not get ifname for AccessPoint %s", ap_path);
		return;
	}

	NOTICE("AssocDev %s: ifname=%s instance=%u op=%u mac=%s",
		notification, ifname, instance, op, mac);

	sendApClientAssocChangedMsg(ifname, instance, op, mac);
}

/*
 * Event handler for WiFi SSID object change notifications
 *
 * Called when subscribed events are received from WiFi.SSID.
 * Event data structure for dm:object-changed:
 * {
 *     "notification": "dm:object-changed",
 *     "parameters": {
 *         "<param_name>": { "from": <old_value>, "to": <new_value> },
 *         ...
 *     },
 *     "path": "WiFi.SSID.1."
 * }
 */
void wifi_ssid_event_handler(const char* const sig_name,
	const amxc_var_t* const data,
	void* const priv)
{
	const char* notification = NULL;
	const char* path = NULL;
	const amxc_var_t* params = NULL;

	(void)priv;
	(void)sig_name;

	if (data == NULL) {
		DEBUG("WiFi SSID event received with NULL data");
		return;
	}

	notification = GETP_CHAR(data, "notification");
	path = GETP_CHAR(data, "path");

	NOTICE("WiFi SSID event: notification='%s', path='%s'",
		notification ? notification : "(null)",
		path ? path : "(null)");

	params = GETP_ARG(data, "parameters");
	if (params != NULL && amxc_var_type_of(params) == AMXC_VAR_ID_HTABLE) {
		amxc_var_for_each(param, params) {
			const char* param_name = amxc_var_key(param);
			const amxc_var_t* from_var = GET_ARG(param, "from");
			const amxc_var_t* to_var = GET_ARG(param, "to");
			char* old_str = from_var ? amxc_var_dyncast(cstring_t, from_var) : NULL;
			char* new_str = to_var ? amxc_var_dyncast(cstring_t, to_var) : NULL;

			NOTICE("  Parameter changed: %s='%s' -> '%s'",
				param_name ? param_name : "(null)",
				old_str ? old_str : "(null)",
				new_str ? new_str : "(null)");

			if (param_name != NULL) {
				if (strcmp(param_name, "Status") == 0) {
					handle_ssid_status_change(path, old_str, new_str);
				} else if (strcmp(param_name, "X_BROADCOM_COM_WlBrIndex") == 0) {
					handle_ssid_brindex_change(path, old_str, new_str);
				}
			}

			free(old_str);
			free(new_str);
		}
	}
}
