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
#include <errno.h>
#include <types.h>
#include <arpa/inet.h>
#include <linux/if_link.h>
#include <net/if.h>
#include <netlink/netlink.h>
#include <netlink/cache.h>
#include <netlink/route/addr.h>
#include <netlink/route/link.h>
#include <netlink/route/link/veth.h>
#include <netlink/route/route.h>
#include <linux/ndi.h>
#include <linux/bcm_netdevice.h>
#include <json-c/json.h>
#include <qoed_local.h>

#define RCV_BUF_SIZE			(128 * 1024)
#define SND_BUF_SIZE			(32 * 1024)

/* --- data types --- */
struct nl_info {
	struct nl_sock		*s;
	struct nl_cache_mngr	*mngr;
	struct nl_cache		*acache;
	struct nl_cache		*lcache;
	int			protocol;
};

/* --- variables --- */
static pthread_t tid;
static struct nl_info nlroute = {
	.protocol = NETLINK_ROUTE,
};

/* --- functions --- */
static void propagate_flags_to_parent(struct interface *intf,
				      struct rtnl_link *link)
{
	struct interface *parent;
	struct rtnl_link_bcm_ext *bcmext;
	char parent_name[IFNAMSIZ];
	char *dot;
	int len;

	bcmext = rtnl_link_get_bcm_ext(link);

	if (bcmext->lbe_flags & BCM_IFF_WANDEV) {
		set_bit(INTF_IS_WAN_BIT, &intf->flags);

		/* The WAN flag is typically set on the VLAN interface
		 * (e.g. eth0.1), but traffic is reported against the
		 * physical parent (e.g. eth0). Propagate is_wan to
		 * the parent so conntrack lookups on the physical
		 * ifindex find it marked as WAN.
		 */
		dot = strchr(intf->name, '.');
		if (!dot)
			return;

		len = dot - intf->name;
		if (!len || len >= sizeof(parent_name))
			return;

		memcpy(parent_name, intf->name, len);
		parent_name[len] = '\0';
		parent = find_interface(parent_name);
		if (!parent)
			return;
		set_bit(INTF_IS_WAN_BIT, &parent->flags);
	}
}

static void addr_change_cb(struct nl_cache *cache, struct nl_object *obj,
			   int action, void *arg)
{
	struct interface *intf = NULL;
	struct rtnl_addr *addr = (void *)obj;
	struct rtnl_link *link;
	struct nl_addr *mac, *local;
	const char *name;
	int ifindex, family;
	void *ip;

	link = rtnl_addr_get_link(addr);
	if (!link) {
		err("no link for addr\n");
		return;
	}
	name = rtnl_link_get_name(link);
	if (!name)
		goto out_put_link;

	trace("name %s, action %d\n", name, action);

	intf = find_or_alloc_interface(name);
	if (!intf)
		goto out_put_link;

	mac = rtnl_link_get_addr(link);
	if (mac && nl_addr_get_len(mac) == sizeof(intf->mac))
		memcpy(intf->mac, nl_addr_get_binary_addr(mac),
		       sizeof(intf->mac));

	ifindex = rtnl_link_get_ifindex(link);
	if (ifindex && intf->ifindex != ifindex)
		intf->ifindex = ifindex;

	intf->iff_flags = rtnl_link_get_flags(link);

	propagate_flags_to_parent(intf, link);

	local = rtnl_addr_get_local(addr);
	if (!local)
		goto out_put_link;

	family = rtnl_addr_get_family(addr);
	ip = nl_addr_get_binary_addr(local);
	if (family == AF_INET && !ip_addr_equal(&intf->ipv4.s_addr, ip))
		memcpy(&intf->ipv4.s_addr, ip, sizeof(intf->ipv4));
	if (family == AF_INET6 && !ip6_addr_equal(intf->ipv6.s6_addr, ip))
		memcpy(intf->ipv6.s6_addr, ip, sizeof(intf->ipv6.s6_addr));

	if (strstr(name, "eth"))
		intf->type = INTF_TYPE_ETH;
	else if (strstr(name, "pon") || strstr(name, "veip"))
		intf->type = INTF_TYPE_PON;
	else if (strstr(name, "xtm"))
		intf->type = INTF_TYPE_DSL;
	else if (strstr(name, "wl"))
		intf->type = INTF_TYPE_WIFI;
	else if (strstr(name, "lo"))
		intf->type = INTF_TYPE_LOOPBACK;
	else
		intf->type = INTF_TYPE_UNKNOWN;

	debug("%s\n", format_interface(intf));

out_put_link:
	nl_object_put((void *)link);
}

static void addr_refresh_cb(struct nl_object *o, void *arg)
{
	addr_change_cb(arg, o, NL_ACT_NEW, NULL);
}

static void publish_interface_event(struct interface *intf, const char *action)
{
	struct json_object *ob, *data;
	char ip4[INET6_ADDRSTRLEN], ip6[INET6_ADDRSTRLEN];

	ob = init_event("interface_event", NULL);
	data = json_object_new_object();

	inet_ntop(AF_INET, &intf->ipv4, ip4, sizeof(ip4));
	inet_ntop(AF_INET6, &intf->ipv6, ip6, sizeof(ip6));

	json_object_object_add(data, "action", json_object_new_string(action));
	json_object_object_add(data, "id", json_object_new_int(intf->ifindex));
	json_object_object_add(data, "name",
			       json_object_new_string(intf->name));
	json_object_object_add(data, "ifindex",
			       json_object_new_int(intf->ifindex));
	json_object_object_add(data, "type",
			       json_object_new_string(intf_type_name(intf->type)));
	json_object_object_add(data, "mac",
			       json_object_new_string(format_mac(intf->mac)));
	json_object_object_add(data, "ip4", json_object_new_string(ip4));
	json_object_object_add(data, "ip6", json_object_new_string(ip6));
	json_object_object_add(data, "iff_flags",
			       json_object_new_int(intf->iff_flags));
	json_object_object_add(data, "is_wan",
			       json_object_new_boolean(test_bit(INTF_IS_WAN_BIT, &intf->flags)));
	json_object_object_add(data, "is_up",
			       json_object_new_boolean(!!(intf->iff_flags & IFF_UP)));

	if (intf->type == INTF_TYPE_WIFI) {
		json_object_object_add(data, "wifi",
				       json_object_new_wl_intf_info(intf));
	}

	json_object_object_add(ob, "data", data);

	broadcast_event(ob);
	json_object_put(ob);
}

static void link_change_cb(struct nl_cache *cache, struct nl_object *obj,
			   int action, void *arg)
{
	struct rtnl_link *link = (void *)obj;
	struct interface *intf;
	const char *name;
	unsigned int flags;
	int ifindex;
	int was_up, is_up;

	name = rtnl_link_get_name(link);
	if (!name)
		return;

	ifindex = rtnl_link_get_ifindex(link);
	flags = rtnl_link_get_flags(link);
	is_up = !!(flags & IFF_UP);

	intf = find_interface(name);

	switch (action) {
	case NL_ACT_NEW:
		if (intf)
			break;

		intf = find_or_alloc_interface(name);
		if (!intf)
			return;

		intf->ifindex = ifindex;
		intf->iff_flags = flags;
		publish_interface_event(intf, "added");
		break;

	case NL_ACT_DEL:
		if (!intf)
			return;
		publish_interface_event(intf, "removed");
		delete_interface(intf);
		break;

	default:
		if (!intf)
			return;

		was_up = !!(intf->iff_flags & IFF_UP);
		intf->iff_flags = flags;

		if (was_up != is_up)
			publish_interface_event(intf, is_up ? "up" : "down");

		break;
	}

	// coverity[pass_freed_arg] put takes care of freeing based on refcount
	put(interface, intf);
}

static void *interfaces_thread(void *_)
{
	struct nl_info *nl = &nlroute;
	int err = 0;

	debug("INTF thread started!\n");

	nl_cache_refill(nl->s, nl->lcache);
	nl_cache_refill(nl->s, nl->acache);
	nl_cache_foreach(nl->acache, addr_refresh_cb, nl);

	while (!qoedrt.quit) {
		err = nl_cache_mngr_poll(nl->mngr, 200);
		if (err < 0) {
			if (errno == EINTR || errno == EAGAIN ||
			    errno == EWOULDBLOCK)
				continue;
			nl_perror(err, "polling failed");
		}
	}

	debug("INTF thread done!\n");

	nl_cache_mngr_free(nl->mngr);
	nl_socket_free(nl->s);

	return NULL;
}

int interfaces_init(void)
{
	struct nl_info *nl = &nlroute;
	int err = -ENOMEM;

	nl->s = nl_socket_alloc();
	if (!nl->s) {
		nl_perror(err, "unable to allocate netlink socket");
		return err;
	}

	err = nl_cache_mngr_alloc(nl->s, NETLINK_ROUTE, NL_AUTO_PROVIDE,
				  &nl->mngr);
	if (err) {
		nl_perror(err, "cache manager alloc failed");
		return err;
	}

	nl_socket_set_msg_buf_size(nl->s, 8 * 1024);
	err = nl_socket_set_buffer_size(nl->s, RCV_BUF_SIZE, SND_BUF_SIZE);
	if (err) {
		nl_perror(err, "nl_socket_set_buffer_size");
		return err;
	}

	err = rtnl_link_alloc_cache(nl->s, AF_UNSPEC, &nl->lcache);
	if (err < 0) {
		nl_perror(err, "Unable to allocate lcache");
		return err;
	}
	err = nl_cache_mngr_add_cache(nl->mngr, nl->lcache, link_change_cb,
				      NULL);
	if (err) {
		nl_perror(err, "unable to add lcache to manager");
		return err;
	}

	err = rtnl_addr_alloc_cache(nl->s, &nl->acache);
	if (err < 0) {
		nl_perror(err, "Unable to allocate acache");
		return err;
	}
	err = nl_cache_mngr_add_cache(nl->mngr, nl->acache, addr_change_cb,
				      NULL);
	if (err) {
		nl_perror(err, "unable to add acache to manager");
		return err;
	}

	pthread_create(&tid, NULL, interfaces_thread, NULL);

	return 0;
}

void interfaces_exit(void)
{
	int err;

	debug("waiting for netlink/interfaces...\n");
	err = pthread_join(tid, NULL);
	if (err)
		nl_perror(err, "pthread_join interfaces thread error");
	debug("netlink/interfaces exited\n");
}
