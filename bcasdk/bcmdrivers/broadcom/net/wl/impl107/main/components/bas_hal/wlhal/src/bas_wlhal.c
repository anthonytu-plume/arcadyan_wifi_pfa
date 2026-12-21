/*

  BAS HAL interface (ABI -> Application Binary Interface) from DHD module
  to applications for exchanging data with WLAN driver/FW. Just like applications
  communicate with WLAN driver/FW using wlcfg_802.11 interface and IOCTL/IOVAR,
  applications can use this BAS HAL/ABI interface with an added advantage that this
  module shall allow the WLAN applications to compiled and executed without
  direct dependency on any version of WLAN driver header files for any Broadcom
  wireless product line.

  In other words, a BAS WLAN application once developed by a customer
  or us (Broadcom) can work on different Broadcom wireless products without depending
  on any specific version of IOCTL/IOVAR structures which would aid in unification
  of wireless applications for different products without needing to unify the
  WLAN driver, firwmare and uCode.

  In summary, this BAS HAL/ABI module helps decouple applications from drivers.

  Design:
  Application and DHD driver shall use a net link socket as a transport protocol
  between user land and kernel land. There will be 2 kernel netlink sockets per wireless
  interface which shall be made accessible to use land.
  One netlink socket shall be used for request and response. Another one would be used
  for routing events. Multiple WLAN applications can open these sockets and use it
  for their request and response and for receiving events.

  DTB (Device Tree Blob) shall be as a data format for the data to be exchanged between
  user land and kernel land.
  DTB is a simple tree structure of nodes and properties. DTB Properties are key-value
  pairs, and node may contain both properties and child nodes.
  DTB blob would be of 3 kinds -
   1. HAL Request
       a. method name like chanim_stats
       b. request parmaters
       c. version num
       d. process id
       e. request id
       f. interface name
   2. HAL Response
       a. method name
       b. response parameters
       c. version
       d. process id
       e. request id
       f. interface name
   3. HAL notification
       a. name
       b. version
       c. event parameters
       d. interface name
  WLAN HAL/ABI shall have to source components
   1. libfdt ( for encapsulating and decapsulating name values pairs)
   2. bas_wlhal (to be attached and detached in DHD module per wireless interface)

  Copyright 2026 Broadcom

  This program is the proprietary software of Broadcom and/or
  its licensors, and may only be used, duplicated, modified or distributed
  pursuant to the terms and conditions of a separate, written license
  agreement executed between you and Broadcom (an "Authorized License").
  Except as set forth in an Authorized License, Broadcom grants no license
  (express or implied), right to use, or waiver of any kind with respect to
  the Software, and Broadcom expressly reserves all rights in and to the
  Software and all intellectual property rights therein.  IF YOU HAVE NO
  AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
  WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
  THE SOFTWARE.

  Except as expressly set forth in the Authorized License,

  1. This program, including its structure, sequence and organization,
  constitutes the valuable trade secrets of Broadcom, and you shall use
  all reasonable efforts to protect the confidentiality thereof, and to
  use this information only in connection with your use of Broadcom
  integrated circuit products.

  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
  "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
  REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
  OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
  DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
  NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
  ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
  CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
  OUT OF USE OR PERFORMANCE OF THE SOFTWARE.

  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
  BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
  SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
  IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
  IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
  ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
  OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
  NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.

  <<Broadcom-WL-IPTag/Proprietary:>> */

#include <linux/spinlock.h>
#include <linux/netlink.h>
#include <linux/skbuff.h>
#include <net/sock.h>
#include <linux/libfdt_env.h>
#include <linux/libfdt.h>
#include <bas_wlhal.h>
#include <bcmendian.h>
#include <bcmutils.h>
#include <bas_wlhal_fdt.h>
#include <bas_wlhal_dbg.h>
#include <typedefs.h>
#include <wlioctl_defs.h>
#include <wlioctl.h>
#include <osl.h>
#include <bcmevent.h>

#define BAS_WLHAL_MAX_DHD_INSTANCES 4
static bas_wlhal_t *g_bas_wlhal[BAS_WLHAL_MAX_DHD_INSTANCES] = { NULL, NULL, NULL, NULL };
static struct sock *g_bas_wlhal_nls;

typedef struct bas_wlhal_map {
	char *io_func;
	int (*func)(void *hal, void *hal_request, struct sk_buff *hal_response_skb);
} bas_wlhal_map_t;

static int bas_wlhal_build_response(void *hal, char *io_function, void *hal_request,
		struct sk_buff *hal_response_skb);

static const bas_wlhal_map_t g_bas_wlhal_map[] = {
	{ "chanim_stats", bas_wlhal_ioctl2fdt_chanim_stats },
	{ "bss_info", bas_wlhal_ioctl2fdt_bss_info },
	{ "escan", bas_wlhal_ioctl2fdt_escan },
	{ "escan_results", bas_wlhal_ioctl2fdt_escan_results },
	{ "sta_info", bas_wlhal_ioctl2fdt_sta_info },
	{ "last", NULL }
};

static void
bas_wlhal_priv_handler(struct sk_buff *skb)
{
	struct nlmsghdr *nlh_request = NULL;
	int rc;
	signed pid;
	void *hal_request = NULL, *hal_response = NULL;
	char *function = NULL;
	int param_len;
	int node_offset = 0;
	uint32_t request_id, group_id;
	struct sk_buff *hal_response_skb = NULL;
	uint32_t wlan_hwidx = 0;

	BAS_WLHAL_TRACE(("%s >>\n", __FUNCTION__));

	hal_response_skb = nlmsg_new(BAS_WLHAL_SOCKET_BUF_SIZE, in_atomic() ? GFP_ATOMIC : GFP_KERNEL);
	if (!hal_response_skb) {
		BAS_WLHAL_ERROR(("Failed to allocate hal_response_skb"));
		return;
	}

	nlh_request = (struct nlmsghdr *)skb->data;
	pid = nlh_request->nlmsg_pid;
	hal_request = nlmsg_data(nlh_request);
	node_offset = fdt_subnode_offset(hal_request, 0, bas_wlhal_tag_request);
	function = (char *)fdt_getprop(hal_request, node_offset, bas_wlhal_tag_function, &param_len);
	if (function == NULL) {
		goto error;
	}
	group_id = bas_wlhal_fdt_getprop32(hal_request, node_offset, bas_wlhal_tag_group_id);
	request_id = bas_wlhal_fdt_getprop32(hal_request, node_offset, bas_wlhal_tag_request_id);
	wlan_hwidx = bas_wlhal_fdt_getprop32(hal_request, node_offset, bas_wlhal_tag_wlan_hwidx);

	if (!strcmp(function, "register")) {
		struct nlmsghdr *nlh_response = NULL;
		g_bas_wlhal[wlan_hwidx]->notification_process_id = pid;
		g_bas_wlhal[wlan_hwidx]->group_id = group_id;

		NETLINK_CB(hal_response_skb).dst_group = 0; /* not in mcast group */
		nlh_response = nlmsg_put(hal_response_skb, 0, 0,
		    NLMSG_DONE, BAS_WLHAL_SOCKET_BUF_SIZE - NLMSG_HDRLEN, 0);
		hal_response = nlmsg_data(nlh_response);

		rc = fdt_create_empty_tree(hal_response,
		    BAS_WLHAL_SOCKET_BUF_SIZE - NLMSG_HDRLEN);
		node_offset = fdt_add_subnode(hal_response, 0, bas_wlhal_tag_response);
		if (node_offset < 0) {
			goto error;
		}
		fdt_setprop_u32(hal_response, node_offset, bas_wlhal_tag_group_id, group_id);
		fdt_setprop_u32(hal_response, node_offset, bas_wlhal_tag_request_id, request_id);
		fdt_setprop_u32(hal_response, node_offset, bas_wlhal_tag_process_id, pid);
		fdt_setprop_string(hal_response, node_offset, bas_wlhal_tag_return, "ok");
		fdt_pack(hal_response);
		//bas_wlhal_fdt_dump(hal_response);
	} else {
		if (bas_wlhal_build_response((void *)g_bas_wlhal[wlan_hwidx],
			function, hal_request, hal_response_skb) < 0) {
			BAS_WLHAL_ERROR(("Unsupported hal request %s \n", function));
		}

	}
	rc = nlmsg_unicast(g_bas_wlhal[wlan_hwidx]->fd, hal_response_skb, pid);
	if (rc < 0) {
		BAS_WLHAL_ERROR(("%s:error while sending response back to user %d:%d",
			__FUNCTION__, rc, pid));
	}
	BAS_WLHAL_TRACE(("Exiting: %s\n", __FUNCTION__));
	return;
error:
	if (hal_response_skb) {
		nlmsg_free(hal_response_skb);
	}
	return;
}

void bas_wlhal_nl_create(unsigned netlink_id)
{
	struct netlink_kernel_cfg cfg = {
		.input = bas_wlhal_priv_handler
	};
	g_bas_wlhal_nls = netlink_kernel_create(&init_net, netlink_id, &cfg);
	if (g_bas_wlhal_nls == NULL) {
		BAS_WLHAL_ERROR(("%s: netlink_kernel_create failed \n", __FUNCTION__));
	}
	return;
}

void bas_wlhal_nl_destroy(void)
{
	if (g_bas_wlhal_nls) {
		netlink_kernel_release(g_bas_wlhal_nls);
	}
	return;
}

bas_wlhal_t*
bas_wlhal_attach(const char *intf, unsigned unit, void *context)
{
	bas_wlhal_t *wlhal = NULL;

	BAS_WLHAL_TRACE(("%s >>> %d\n",
		__FUNCTION__,(int)BAS_WLHAL_SOCKET_BUF_SIZE));

	if (unit >= BAS_WLHAL_MAX_DHD_INSTANCES || g_bas_wlhal_nls == NULL) {
		BAS_WLHAL_TRACE(("%s:wl%d g_bas_wlhal_nls is null >>> \n", __FUNCTION__, wlhal->unit));
		goto error;
	}

	wlhal = kzalloc(sizeof(bas_wlhal_t), in_atomic() ? GFP_ATOMIC : GFP_KERNEL);
	if (wlhal == NULL) {
		goto error;
	}

	wlhal->pub = context;
	spin_lock_init(&wlhal->bss_info_lock);
	wlhal->fd = g_bas_wlhal_nls;
	wlhal->notification_process_id = -1;
	wlhal->unit = unit;
	strlcpy(wlhal->intf, intf, strlen(intf) + 1);
	g_bas_wlhal[unit] = wlhal;

	BAS_WLHAL_TRACE(("%s:wl%d:%p << \n", __FUNCTION__, wlhal->unit, wlhal));
	return wlhal;
error:
	if (wlhal) {
		kfree(wlhal);
	}
	return NULL;
}

void
bas_wlhal_dettach(bas_wlhal_t *wlhal)
{
	if (wlhal != NULL) {
		BAS_WLHAL_TRACE(("%s:wl%d:%p >> \n", __FUNCTION__, wlhal->unit, wlhal));
		kfree(wlhal);
	} else {
		BAS_WLHAL_ERROR(("%s wlhal is null \n", __FUNCTION__));

	}
	return;
}

void
bas_wlhal_event(bas_wlhal_t *wlhal, wl_event_msg_t *e, void *data)
{
	unsigned long flags = 0;
	uint8_t bssid_str[6 * 3 + 2];
	uint32_t type = ntoh32_ua((void *)&e->event_type);
	uint32_t status = ntoh32_ua((void *)&e->status);
	spin_lock_irqsave(&wlhal->bss_info_lock, flags);
	if (type == WLC_E_ESCAN_RESULT) {
		unsigned i;
		wl_escan_result_t *escan_data = (wl_escan_result_t *)data;
		wl_bss_info_t *bi = (wl_bss_info_t *)escan_data->bss_info;
		BAS_WLHAL_TRACE(("WLC_E_ESCAN_RESULT %u:%d:i=%d:c=%d>> \n",
			status, escan_data->bss_count, wlhal->bss_write_index,
			wlhal->bss_count));
		if (status == WLC_E_STATUS_NEWSCAN) {
			wlhal->bss_write_index = 0;
		}
		wlhal->escan_result_version = escan_data->version;
		for (i = 0;
		    i < (escan_data->bss_count && wlhal->bss_write_index < BAS_WLHAL_MAX_BSS_INFO);
		    i++) {
			BAS_WLHAL_TRACE(("add %s: %s:i=%d:c=%d\n",
				bcm_ether_ntoa(&bi->BSSID, bssid_str),
				bi->SSID, wlhal->bss_write_index, wlhal->bss_count));
			memcpy_s(&wlhal->bss_info[wlhal->bss_write_index++], sizeof(wl_bss_info_t),
				bi, sizeof(wl_bss_info_t));
			if (wlhal->bss_count < BAS_WLHAL_MAX_BSS_INFO)
				wlhal->bss_count++;
			bi = (wl_bss_info_t *)((int8_t *)bi + bi->length);
		}
		if (status == WLC_E_STATUS_SUCCESS) {
			BAS_WLHAL_TRACE(("WLC_E_ESCAN_RESULT %u:%u:%u:%d>>\n",
				status,
				wlhal->bss_write_index,
				wlhal->bss_count,
				(int)(BAS_WLHAL_MAX_BSS_INFO * sizeof(wl_bss_info_t))));
			wlhal->bss_write_index = 0;
		}
	}
	spin_unlock_irqrestore(&wlhal->bss_info_lock, flags);
	return;
}

int
bas_wlhal_build_response(void *hal, char *io_function,
		void *hal_request, struct sk_buff *hal_response_skb)
{
	unsigned i = 0;
	int rc = -1;
	BAS_WLHAL_TRACE(("io_function:%s \n", io_function));
	for (i = 0; i < sizeof(g_bas_wlhal_map) / sizeof(g_bas_wlhal_map[0]); i++) {
		if (0 != strcmp(g_bas_wlhal_map[i].io_func, io_function)) {
			continue;
		}
		rc = g_bas_wlhal_map[i].func(hal, hal_request, hal_response_skb);
		break;
	}
	if (rc < 0) {
		BAS_WLHAL_ERROR(("Unable to find matching function for: %s", io_function));
		goto error;
	}
error:
	return rc;
}

void
bas_wlhal_nlsocket_dump(uint8_t *dump_buf, unsigned nbytes)
{
	char line[256];
	char *p;
	unsigned i;
	if (nbytes == 0) {
		BAS_WLHAL_PRINT(("\n"));
		return;
	}
	p = line;
	for (i = 0; i < nbytes; i++) {
		if (i % 16 == 0 && nbytes > 16) {
			p += snprintf(p, sizeof(line), "%04d: ", i);   /* line prefix */
		}
		p += snprintf(p, sizeof(line), "%02x ", dump_buf[i]);
		if (i % 16 == 15) {
			BAS_WLHAL_PRINT(("%s\n", line));           /* flush line */
			p = line;
		}
	}
	/* flush last partial line */
	if (p != line) {
		BAS_WLHAL_PRINT(("%s\n", line));
	}
}
