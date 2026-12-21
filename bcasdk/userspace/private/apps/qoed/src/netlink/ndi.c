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
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <pthread.h>
#include <errno.h>
#include <arpa/inet.h>

#include <netlink/netlink.h>
#include <netlink/cache.h>
#include <netlink/attr.h>
#include <netlink/utils.h>
#include <netlink/object.h>
#include <netlink/msg.h>
#include <netlink/hashtable.h>
#include <linux/types.h>
#include <linux/netfilter.h>
#include <linux/bcm_netlink.h>
#include <linux/netlink.h>
#include <linux/ndi.h>

#include <qoed_local.h>
#include <tables.h>

/* --- data types --- */
struct nl_info {
	struct nl_sock		*s;
	struct event_inst	*event;
	int			protocol;
};

/* --- variables --- */
static struct nl_info nlndi = {
	.protocol	= NETLINK_NDI,
};

/* --- functions --- */
static int ndi_event_handler(struct event_inst *inst)
{
	struct nl_info *nl = inst->data;
	int ret;

	ret = nl_recvmsgs_default(nl->s);
	if (ret < 0) {
		if (ret == -NLE_AGAIN)
			return 0;
		warn("nl_recvmsgs_default: %s\n", nl_geterror(ret));
	}

	return 0;
}

struct nla_policy device_policy[NDIA_DEV_MAX + 1] = {
	[NDIA_DEV_ID]			= { .type = NLA_U32 },
	[NDIA_DEV_MAC]			= { .minlen = ETH_ALEN },
	[NDIA_DEV_IP4]			= { .type = NLA_U32 },
	[NDIA_DEV_IP6]			= { .minlen = sizeof(struct in6_addr) },
	[NDIA_DEV_HOSTNAME]		= { .type = NLA_STRING,
					    .maxlen = NDI_HOSTNAME_MAX_LEN },
	[NDIA_DEV_ONLINE]		= { .type = NLA_U8 },
	[NDIA_DEV_FLAGS]		= { .type = NLA_U64 },
	[NDIA_DEV_INTF]			= { .type = NLA_STRING },
	[NDIA_DEV_DPI_VENDOR]		= { .type = NLA_U16 },
	[NDIA_DEV_DPI_OS]		= { .type = NLA_U16 },
	[NDIA_DEV_DPI_OS_CLASS]		= { .type = NLA_U16 },
	[NDIA_DEV_DPI_ID]		= { .type = NLA_U32 },
	[NDIA_DEV_DPI_CATEGORY]		= { .type = NLA_U16 },
	[NDIA_DEV_DPI_FAMILY]		= { .type = NLA_U16 },
	[NDIA_DEV_DPI_PRIO]		= { .type = NLA_U16 },
};

static int
device_msg_parser(struct nl_msg *msg, void *arg)
{
	struct nlmsghdr *nlh = nlmsg_hdr(msg);
	struct nlattr *tb[NDIA_DEV_MAX + 1];
	struct device *dev;
	u32 ndi_id;
	u8 mac[ETH_ALEN];
	int ret;
	int new = 0;
	int readd = 0;

	if (nlh->nlmsg_type != NDINL_NEWDEVICE)
		return NL_SKIP;

	ret = nla_parse(tb, NDIA_DEV_MAX, nlmsg_data(nlh), nlmsg_datalen(nlh),
			device_policy);
	if (ret < 0) {
		warn("nla_parse failed: %s\n", nl_geterror(ret));
		return ret;
	}

	if (!tb[NDIA_DEV_ID])
		return NL_SKIP;

	ndi_id = nla_get_u32(tb[NDIA_DEV_ID]);
	dev = find_device_by_id(ndi_id);
	if (dev) {
		pthread_mutex_lock(&devices.lock);
	} else {
		dev = alloc_device();
		if (!dev)
			return NL_SKIP;
		dev->ndi_id = ndi_id;
		new = 1;
	}

	if (tb[NDIA_DEV_MAC]) {
		nla_memcpy(mac, tb[NDIA_DEV_MAC], sizeof(mac));
		if (!new && !ether_addr_equal(dev->mac, mac)) {
			/* if the mac address has changed, we need to re-hash the
			 * device since the table key is the mac address
			 */
			memcpy(dev->mac, mac, sizeof(dev->mac));
			readd = 1;
		} else if (new) {
			memcpy(dev->mac, mac, sizeof(dev->mac));
		}
	}

	if (tb[NDIA_DEV_IP4])
		nla_memcpy(&dev->ip4, tb[NDIA_DEV_IP4], sizeof(dev->ip4));

	if (tb[NDIA_DEV_IP6])
		nla_memcpy(&dev->ip6, tb[NDIA_DEV_IP6], sizeof(dev->ip6));

	if (tb[NDIA_DEV_HOSTNAME]) {
		if (dev->hostname)
			free(dev->hostname);
		dev->hostname = strdup(nla_get_string(tb[NDIA_DEV_HOSTNAME]));
	}

	if (tb[NDIA_DEV_ONLINE])
		dev->online = nla_get_u8(tb[NDIA_DEV_ONLINE]);

	if (tb[NDIA_DEV_FLAGS])
		dev->ndi_flags = nla_get_u64(tb[NDIA_DEV_FLAGS]);

	if (tb[NDIA_DEV_INTF]) {
		if (dev->intf)
			free(dev->intf);
		dev->intf = strdup(nla_get_string(tb[NDIA_DEV_INTF]));
	}

#if DPI_SUPPORT
	if (tb[NDIA_DEV_DPI_VENDOR])
		dev->classifiers.dpi.vendor = nla_get_u16(tb[NDIA_DEV_DPI_VENDOR]);

	if (tb[NDIA_DEV_DPI_OS])
		dev->classifiers.dpi.os = nla_get_u16(tb[NDIA_DEV_DPI_OS]);

	if (tb[NDIA_DEV_DPI_OS_CLASS])
		dev->classifiers.dpi.os_class = nla_get_u16(tb[NDIA_DEV_DPI_OS_CLASS]);

	if (tb[NDIA_DEV_DPI_ID])
		dev->classifiers.dpi.id = nla_get_u32(tb[NDIA_DEV_DPI_ID]);

	if (tb[NDIA_DEV_DPI_CATEGORY])
		dev->classifiers.dpi.cat = nla_get_u16(tb[NDIA_DEV_DPI_CATEGORY]);

	if (tb[NDIA_DEV_DPI_FAMILY])
		dev->classifiers.dpi.family = nla_get_u16(tb[NDIA_DEV_DPI_FAMILY]);

	if (tb[NDIA_DEV_DPI_PRIO])
		dev->classifiers.dpi.prio = nla_get_u16(tb[NDIA_DEV_DPI_PRIO]);
#endif

	if (new) {
		add_device(dev);
	} else {
		if (readd)
			rehash_device(dev);
		pthread_mutex_unlock(&devices.lock);
		put(device, dev);
	}

	return NL_OK;
}

static int device_request_update(struct nl_sock *sk)
{
	int err;

	err = nl_send_simple(sk, NDINL_GETDEVICE, NLM_F_DUMP, NULL, 0);

	return err >= 0 ? 0 : err;
}

int ndi_init(void)
{
	struct nl_info *nl = &nlndi;
	int err = -ENOMEM;

	nl->s = nl_socket_alloc();
	if (!nl->s) {
		nl_perror(err, "unable to allocate netlink socket");
		return err;
	}

	nl_socket_disable_seq_check(nl->s);

	err = nl_connect(nl->s, nl->protocol);
	if (err < 0) {
		nl_perror(err, "nl_connect failed");
		goto err_free;
	}

	err = nl_socket_add_memberships(nl->s, NDINLGRP_DEV, 0);
	if (err < 0) {
		nl_perror(err, "nl_socket_add_memberships failed");
		goto err_close;
	}

	nl_socket_set_msg_buf_size(nl->s, 8 * 1024);
	err = nl_socket_set_buffer_size(nl->s, NDI_RCV_BUF_SIZE,
					NDI_SND_BUF_SIZE);
	if (err) {
		nl_perror(err, "nl_socket_set_buffer_size");
		goto err_close;
	}

	nl_socket_modify_cb(nl->s, NL_CB_VALID, NL_CB_CUSTOM,
			    device_msg_parser, NULL);

	nl->event = event_alloc(nl_socket_get_fd(nl->s), ndi_event_handler, nl,
				0);
	if (!nl->event) {
		err = -ENOMEM;
		goto err_close;
	}

	err = event_register(nl->event);
	if (err)
		goto err_free_event;

	device_request_update(nl->s);

	return 0;

err_free_event:
	event_free(nl->event);
err_close:
	nl_close(nl->s);
err_free:
	nl_socket_free(nl->s);
	return err;
}

void ndi_exit(void)
{
	struct nl_info *nl = &nlndi;

	if (nl->event) {
		event_deregister(nl->event);
		event_free(nl->event);
	}

	if (nl->s) {
		nl_close(nl->s);
		nl_socket_free(nl->s);
	}
}
