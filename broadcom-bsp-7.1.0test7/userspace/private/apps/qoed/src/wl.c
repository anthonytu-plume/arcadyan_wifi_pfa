/******************************************************************************
 *
 * <:copyright-BRCM:2024:proprietary:standard
 *
 *    Copyright (c) 2024 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/
#include <stdio.h>
#include <json-c/json.h>
#include <types.h>
#include <unistd.h>

#if LLAPI_SUPPORT
#define TYPEDEF_BOOL /* don't attempt redefinition of bool */
#include <wlutils.h>
#endif /* LLAPI_SUPPORT */

#include <qoed_local.h>
#include <list.h>
#include <tables.h>

#define TID_MAX			8
#define SVC_INTERVAL_DEFAULT	50

#define find_sscanf(__line, pre, fmt, ...) \
	({ \
		char *__token = strstr(__line, pre); \
		int __ret = 0; \
		\
		if (__token) \
			__ret = sscanf(__token, pre fmt, __VA_ARGS__); \
		__ret; \
	})

/*
 * WiFi band enum values match the driver's chanspec band encoding.
 * Values are sparse (0, 1, 3) because band 2 is reserved/unused in the driver.
 */
enum wifi_band {
	WIFI_BAND_2G = 0,
	WIFI_BAND_6G = 1,
	WIFI_BAND_5G = 3,
	WIFI_BAND_MAX = 4,
};

static const char * const wifi_band_names[] = {
	[WIFI_BAND_2G] = "2G",
	[WIFI_BAND_5G] = "5G",
	[WIFI_BAND_6G] = "6G",
};

struct wifi_band_info {
	int	ifindex;
	int	band;
};

static struct wifi_band_info wifi_bands[WIFI_BAND_MAX];

/* --- functions --- */
int wl_get_band(struct interface *intf)
{
	FILE *fp;
	char *line = NULL;
	size_t len = 0;
	ssize_t ret;
	char cmd[256];
	int band = -1;
	char band_str[16];

	if (!intf || intf->type != INTF_TYPE_WIFI)
		return -1;

	snprintf(cmd, sizeof(cmd), "wl -i %s status", intf->name);
	fp = popen(cmd, "r");
	if (!fp)
		return -1;

	while ((ret = getline(&line, &len, fp)) != -1) {
		if (find_sscanf(line, "Chanspec: ", "%15s", band_str) != 1)
			continue;

		/* strip "GHz" suffix to get the bare band string */
		char *ghz = strstr(band_str, "GHz");
		if (ghz)
			*ghz = '\0';
		if (!strcmp(band_str, "2.4"))
			band = WIFI_BAND_2G;
		else if (!strcmp(band_str, "5"))
			band = WIFI_BAND_5G;
		else if (!strcmp(band_str, "6"))
			band = WIFI_BAND_6G;
		break;
	}

	free(line);
	pclose(fp);

	if (band >= 0 && band < WIFI_BAND_MAX) {
		pthread_mutex_lock(&interfaces.lock);
		wifi_bands[band].ifindex = intf->ifindex;
		pthread_mutex_unlock(&interfaces.lock);
	}

	return band;
}

const char *wl_get_band_name(int band)
{
	if (band < 0 || band >= WIFI_BAND_MAX)
		return NULL;
	return wifi_band_names[band];
}

struct json_object *json_object_new_wifi_interface_ids(void)
{
	struct json_object *arr;
	int i;

	arr = json_object_new_array();
	pthread_mutex_lock(&interfaces.lock);
	for (i = 0; i < WIFI_BAND_MAX; i++) {
		if (wifi_bands[i].ifindex <= 0)
			continue;
		json_object_array_add(arr,
				      json_object_new_int(wifi_bands[i].ifindex));
	}
	pthread_mutex_unlock(&interfaces.lock);
	return arr;
}

#if LLAPI_SUPPORT
static struct llapi_tid_setting
*find_llapi_setting(struct device *dev, int dir, int tid)
{
	struct llapi_tid_setting *s;

	list_for_each_entry(s, &dev->llapi.settings, node) {
		if (s->dir == dir && s->tid == tid)
			return s;
	}

	return NULL;
}

static struct llapi_tid_setting
*alloc_setting(struct device *dev, int dir, int tid)
{
	struct llapi_tid_setting *setting;

	setting = zalloc(sizeof(*setting));
	setting->dir = dir;
	setting->tid = tid;
	INIT_LIST_HEAD(&setting->node);

	pthread_mutex_lock(&devices.lock);
	list_add_tail(&setting->node, &dev->llapi.settings);
	pthread_mutex_unlock(&devices.lock);

	return setting;
}

static void free_setting(struct llapi_tid_setting *setting)
{
	pthread_mutex_lock(&devices.lock);
	list_del(&setting->node);
	free(setting);
	pthread_mutex_unlock(&devices.lock);
}

static void llapi_ct_settings(struct conntrack *ct, int dir, int tid,
			      u16 *data_rate, u8 *svc_interval)
{
	struct qos_rule *rule;

	// TODO TODO TODO HACK - match all directions & TIDs
	//if (dir == LSA_DL && ct->eg_tid != tid)
	//	return;
	//if (dir == LSA_UL && ct->in_tid != tid)
	//	return;

	if (!ct->ti || !ct->ti->rule) {
		warn("ct invalid? %s\n", format_conntrack_concise(ct));
		return;
	}

	rule = ct->ti->rule;
	if (test_bit(RULE_DATA_RATE_BIT, &rule->__set_mask))
		*data_rate = MAX(*data_rate, rule->data_rate);
	if (test_bit(RULE_SVC_INTERVAL_BIT, &rule->__set_mask))
		*svc_interval = MIN(*svc_interval, rule->svc_interval);

	/* if this is a low-latency flow, apply llapi with at least a default
	 * service interval.
	 */
	if (test_bit(RULE_EG_PRIO_BIT, &rule->__set_mask) &&
	    ct->ti->rule->eg_prio == EG_PRIO_LOW_LATENCY)
		*svc_interval = MIN(*svc_interval, SVC_INTERVAL_DEFAULT);

	/* for LLAPI overrides with traffic that has no svc_interval or
	 * data_rate in the rule, apply a default svc_interval.
	 */
	if (test_bit(TI_LLAPI_OVERRIDE_BIT, &ct->ti->flags))
		*svc_interval = MIN(*svc_interval, SVC_INTERVAL_DEFAULT);
}

static void llapi_set(struct device *dev, struct llapi_tid_setting *setting)
{
	info("device %s setting LLAPI %s svc_interval %d data_rate %d for tid %d\n",
	     format_device_concise(dev), setting->dir == LSA_DL ? "DL" : "UL",
	     setting->svc_interval, setting->data_rate, setting->tid);

	wl_ll_iovar_cmd(dev->intf, dev->mac, WL_LSA_CMD_LSA_ADD,
			setting->svc_interval, MAX_SVC_INTERVAL_MS,
			setting->data_rate, setting->dir, setting->tid,
			LL_API_HOST);
}

static void llapi_remove(struct device *dev, struct llapi_tid_setting *setting)
{
	info("device %s removing LLAPI %s for tid %d\n",
	     format_device_concise(dev), setting->dir == LSA_DL ? "DL" : "UL",
	     setting->tid);

	wl_ll_iovar_cmd(dev->intf, dev->mac, WL_LSA_CMD_LSA_DEL,
			setting->svc_interval, MAX_SVC_INTERVAL_MS,
			setting->data_rate, setting->dir, setting->tid,
			LL_API_HOST);
}

static void llapi_device_check_tid_dir(struct device *dev, int dir, int tid)
{
	struct llapi_tid_setting *setting;
	struct conntrack *ct;
	u16 data_rate = 0;
	u8 svc_interval = (u8)-1;

	pthread_mutex_lock(&devices.lock);
	setting = find_llapi_setting(dev, dir, tid);
	list_for_each_entry(ct, &dev->llapi.conntracks, ll_node)
		llapi_ct_settings(ct, dir, tid, &data_rate, &svc_interval);
	pthread_mutex_unlock(&devices.lock);

	if (svc_interval == (u8)-1)
		svc_interval = 0;

	if (data_rate || svc_interval) {
		if (!setting)
			setting = alloc_setting(dev, dir, tid);

		if (setting->data_rate != data_rate ||
		    setting->svc_interval != svc_interval) {
			setting->data_rate = data_rate;
			setting->svc_interval = svc_interval;

			llapi_set(dev, setting);
		}
	} else if (setting) {
		llapi_remove(dev, setting);
		free_setting(setting);
	}
}

static void llapi_device_updated(struct device *dev)
{
	int tid;

	for (tid = 0; tid < TID_MAX; tid++) {
		if (tid == 1 || tid == 2)
			continue;
		llapi_device_check_tid_dir(dev, LSA_DL, tid);
		llapi_device_check_tid_dir(dev, LSA_UL, tid);
	}
}

void llapi_ti_updated(struct traffic_inst *ti)
{
	struct conntrack *ct;
	int llapi_enabled;

	pthread_mutex_lock(&traffic_insts.lock);
	list_for_each_entry(ct, &ti->conntracks, ti_node) {
		llapi_enabled = test_bit(TI_LLAPI_ENABLED_BIT, &ti->flags);

		if (!llapi_enabled && !list_empty(&ct->ll_node)) {
			debug("disabling LLAPI on ct %s\n",
			      format_conntrack_concise(ct));
			llapi_delete_conntrack(ct);
		} else if (llapi_enabled && list_empty(&ct->ll_node)) {
			debug("enabling LLAPI on ct %s\n",
			      format_conntrack_concise(ct));
			llapi_add_conntrack(ct);
		}
	}
	pthread_mutex_unlock(&traffic_insts.lock);
}

int llapi_add_conntrack(struct conntrack *ct)
{
	struct device *dev;
	struct interface *intf;
	int enabled, override;

	if (!ct->ti || !ct->ti->rule) {
		debug("no ti or ti->rule\n");
		return 1;
	}

	enabled = test_bit(TI_LLAPI_ENABLED_BIT, &ct->ti->flags);
	override = test_bit(TI_LLAPI_OVERRIDE_BIT, &ct->ti->flags);

	if (!(RULE_LL_MASK & ct->ti->rule->__set_mask) && !override) {
		debug("rule has no ll mask and is not overridden\n");
		return 1;
	}

	if (!enabled && !override) {
		debug("enable llapi for traffic matching LSA rule\n");
		set_bit(TI_LLAPI_ENABLED_BIT, &ct->ti->flags);
		enabled = 1;
	}

	if (!enabled) {
		debug("LLAPI is not enabled for ti\n");
		return 1;
	}

	dev = ct->dev;
	if (!dev) {
		warn("ct has no dev\n");
		return 1;
	}

	intf = find_interface(dev->intf);
	if (intf && intf->type != INTF_TYPE_WIFI) {
		debug("skip LLAPI on non-wifi intf %s\n",
		      format_interface_concise(intf));
		goto out;
	}

	debug("ct %s tracking\n", format_conntrack_concise(ct));
	pthread_mutex_lock(&devices.lock);
	pthread_mutex_lock(&conntracks.lock);
	list_add_tail(&ct->ll_node, &dev->llapi.conntracks);
	pthread_mutex_unlock(&conntracks.lock);
	pthread_mutex_unlock(&devices.lock);

	llapi_device_updated(dev);

out:
	put(interface, intf);
	return 0;
}

void llapi_update_conntrack(struct conntrack *ct)
{
	int empty;

	if (!ct->dev)
		return;

	pthread_mutex_lock(&devices.lock);
	pthread_mutex_lock(&conntracks.lock);
	empty = list_empty(&ct->ll_node);
	pthread_mutex_unlock(&conntracks.lock);
	pthread_mutex_unlock(&devices.lock);

	if (!empty)
		llapi_device_updated(ct->dev);
}

void llapi_delete_conntrack(struct conntrack *ct)
{
	int updated = 0;

	pthread_mutex_lock(&devices.lock);
	pthread_mutex_lock(&conntracks.lock);
	if (!list_empty(&ct->ll_node)) {
		updated = 1;
		debug("ct %s untracking\n", format_conntrack_concise(ct));
		list_del_init(&ct->ll_node);
	}
	pthread_mutex_unlock(&conntracks.lock);
	pthread_mutex_unlock(&devices.lock);

	if (updated && ct->dev)
		llapi_device_updated(ct->dev);
}
#else
void llapi_ti_updated(struct traffic_inst *ti) {}
int llapi_add_conntrack(struct conntrack *ct) { return 0; }
void llapi_update_conntrack(struct conntrack *ct) {}
void llapi_delete_conntrack(struct conntrack *ct) {}
#endif

static int get_link_id(struct interface *intf)
{
	int link_id;

	if (sscanf(intf->name, "wl%d", &link_id) != 1) {
		err("unable to determine link id from intf name '%s'\n",
		    intf->name);
		return -1;
	}

	return link_id;
}

static int get_max_interfaces(void)
{
	struct interface *intf;
	int max = 0;

	pthread_mutex_lock(&interfaces.lock);
	list_for_each_entry(intf, &interfaces.head, node) {
		if (intf->type != INTF_TYPE_WIFI)
			continue;
		max = MAX(get_link_id(intf), max);
	}
	pthread_mutex_unlock(&interfaces.lock);

	return max;
}

int wl_set_mlo(struct interface *intf)
{
	char cmd[256];
	char *cur = cmd;
	int link_id, max_links, i;
	int ret;

	/* if we are trying to set the same interface, skip the WL command */
	if ((!intf && !qoedrt.mlo_force_intf) ||
	    !strcmp_nulls(intf ? intf->name : NULL, qoedrt.mlo_force_intf)) {
		return 0;
	}

	if (intf && intf->type != INTF_TYPE_WIFI) {
		err("unable to set MLO on non-wifi interface %s\n",
		    format_interface_concise(intf));
		return -1;
	}

	if (!intf) {
		/* on disable, set MLO tidmap settings to default */
		debug("configuring default MLO settings\n");
		cur += sprintf(cur, "wl mlo tidmap --def");
	} else {
		link_id = get_link_id(intf);
		if (link_id < 0)
			return link_id;
		max_links = get_max_interfaces();

		debug("forcing MLO to use %s only\n", intf->name);

		/* set tidmap:
		 *   - force (-f 1)
		 *   - in both directions (-d 2)
		 *   - for link id (-l <id> [<list>]),
		 */
		cur += sprintf(cur, "wl mlo tidmap -f 1 -d 2");
		for (i = 0; i < max_links; i++) {
			cur += sprintf(cur, " -l %d [%s]", i,
				       i == link_id ? "0 1 2 3 4 5 6 7" : "");
		}
	}

	trace("executing: %s\n", cmd);
	ret = system(cmd);
	if (ret)
		return ret;

	/* save forced mlo interface to runtime configuration */
	if (qoedrt.mlo_force_intf) {
		free(qoedrt.mlo_force_intf);
		qoedrt.mlo_force_intf = NULL;
	}
	if (intf)
		qoedrt.mlo_force_intf = strdup(intf->name);

	return 0;
}

struct json_object *json_object_new_wl_intf_info(struct interface *intf)
{
	FILE *fp;
	char *line;
	size_t len;
	struct json_object *ob = NULL;
	char cmd[256];
	int ret;

	snprintf(cmd, sizeof(cmd), "wl -i %s status", intf->name);

	trace("executing: %s\n", cmd);
	fp = popen(cmd, "r");
	if (!fp) {
		warn("couldn't run command: %s\n", cmd);
		return NULL;
	}

	ob = json_object_new_object();

	file_for_each_line(fp, line, len, ret) {
		char str[64];
		int tmp_int;

		trace("len %zu, line: %s", len, line);

		if (find_sscanf(line, "SSID: ", "\"%[^\"]\"", str) == 1) {
			json_object_object_add(ob, "ssid",
					       json_object_new_string(str));
		}

		if (find_sscanf(line, "SNR: ", "%d dB", &tmp_int) == 1) {
			json_object_object_add(ob, "snr",
					       json_object_new_int(tmp_int));
		}

		if (find_sscanf(line, "noise: ", "%d dBm", &tmp_int) == 1) {
			json_object_object_add(ob, "noise",
					       json_object_new_int(tmp_int));
		}

		if (find_sscanf(line, "Channel: ", "%d", &tmp_int) == 1) {
			json_object_object_add(ob, "channel",
					       json_object_new_int(tmp_int));
		}

		if (find_sscanf(line, "BSSID: ", "%s", str) == 1) {
			json_object_object_add(ob, "bssid",
					       json_object_new_string(str));
		}

		if (find_sscanf(line, "Chanspec: ", "%s channel %*d %dMHz",
				str, &tmp_int) == 2) {
			char *ghz = strstr(str, "GHz");

			if (ghz)
				*ghz = '\0';
			json_object_object_add(ob, "band",
					       json_object_new_string(str));
			json_object_object_add(ob, "channel_width",
					       json_object_new_int(tmp_int));
		}
	}

	if (line)
		free(line);
	pclose(fp);

	return ob;
}
