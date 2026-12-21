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
#include <sys/epoll.h>
#include <pthread.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <linux/netfilter/nf_conntrack_common.h>
#include <linux/netfilter/nfnetlink_conntrack.h>
#include <netlink/netlink.h>
#include <netlink/errno.h>
#include <netlink/msg.h>
#include <netlink/cache.h>
#include <netlink/netfilter/nfnl.h>
#include <netlink/netfilter/ct.h>
#include <linux/ndi.h>
#include <qoed_local.h>

#define RESTART_COUNT_MAX	5

/* --- types --- */
struct nl_info {
	struct nl_sock		*s;
	struct nl_sock		*sync_s;
	struct nl_sock		*prog_s;
};

static const int nfnl_groups[] = {
	NFNLGRP_CONNTRACK_NEW,
	NFNLGRP_CONNTRACK_UPDATE,
	NFNLGRP_CONNTRACK_DESTROY,
};

enum ct_action_bits {
	CT_SORT_TI_BIT,
	CT_PROGRAM_BIT,
	CT_UPDATE_LLAPI_BIT,
};

struct qos_dir {
	u32 ifindex;
	s16 queue;
	u8 eg_prio;
	u8 eg_dscp;
	u8 in_dscp;
	u8 eg_tid;
	u8 in_tid;
};

struct qos_info {
	struct qos_dir dir[2];
};

/* --- variables --- */
static struct nl_info ct_nl;
static pthread_t nl_ct_tid;
static int nl_resync_needed;
static int epfd;

/* --- functions --- */
static int is_valid_nfct(struct nfnl_ct *nfct, struct ct_tuple *tuple)
{
	unsigned long status;

	status = nfnl_ct_get_status(nfct);
	if (!test_bit(IPS_CONFIRMED_BIT, &status) ||
	    test_bit(IPS_DYING_BIT, &status))
		return 0;

	/* only bother tracking tcp & udp conntracks */
	if (tuple->proto != 6 && tuple->proto != 17)
		return 0;

	return 1;
}

static void ct_update_stats(struct conntrack *ct, struct nfnl_ct *nfct)
{
	ct->orig.stats.pkts = nfnl_ct_get_packets(nfct, 0);
	ct->orig.stats.bytes = nfnl_ct_get_bytes(nfct, 0);
	ct->repl.stats.pkts = nfnl_ct_get_packets(nfct, 1);
	ct->repl.stats.bytes = nfnl_ct_get_bytes(nfct, 1);

	if (ct->ti)
		ct->ti->last_stats_epoch = atomic_read(&stats_epoch);
	if (ct->dev)
		ct->dev->last_stats_epoch = atomic_read(&stats_epoch);
}

static void
nfnl_fill_ct_tuple(struct nfnl_ct *nfct, struct ct_tuple *tuple, int dir)
{
	struct nl_addr *addr;

	memset(tuple, 0, sizeof(*tuple));

	tuple->family = nfnl_ct_get_family(nfct);
	tuple->proto = nfnl_ct_get_proto(nfct);
	tuple->src.port = nfnl_ct_get_src_port(nfct, dir);
	tuple->dst.port = nfnl_ct_get_dst_port(nfct, dir);

	addr = nfnl_ct_get_src(nfct, dir);
	memcpy(&tuple->src.ip, nl_addr_get_binary_addr(addr),
	       nl_addr_get_len(addr));
	addr = nfnl_ct_get_dst(nfct, dir);
	memcpy(&tuple->dst.ip, nl_addr_get_binary_addr(addr),
	       nl_addr_get_len(addr));
}

static void fill_qos_from_ct(struct conntrack *ct, struct qos_info *qos)
{
	memset(qos, 0, sizeof(*qos));

	pthread_mutex_lock(&conntracks.lock);

	qos->dir[ORIG].queue	= ct->orig.queue;
	qos->dir[ORIG].eg_dscp	= ct->orig.eg_dscp;
	qos->dir[ORIG].in_dscp	= ct->orig.in_dscp;
	qos->dir[ORIG].eg_tid	= ct->orig.eg_tid;
	qos->dir[ORIG].in_tid	= ct->orig.in_tid;
	qos->dir[REPL].queue	= ct->repl.queue;
	qos->dir[REPL].eg_dscp	= ct->repl.eg_dscp;
	qos->dir[REPL].in_dscp	= ct->repl.in_dscp;
	qos->dir[REPL].eg_tid	= ct->repl.eg_tid;
	qos->dir[REPL].in_tid	= ct->repl.in_tid;

	pthread_mutex_unlock(&conntracks.lock);
}

static int fill_qos_from_rules(struct conntrack *ct, struct qos_info *qos)
{
	int ret = 0;

	fill_qos_from_ct(ct, qos);

	pthread_mutex_lock(&conntracks.lock);

	qos->dir[ORIG].queue = KQ_BYPASS_QUEUE;
	qos->dir[REPL].queue = KQ_BYPASS_QUEUE;

	if (!ct->ti || !ct->ti->rule) {
		ret = 1;
		goto out;
	}

	qos->dir[ORIG].eg_prio = ct->ti->eg_prio;
	qos->dir[REPL].eg_prio = ct->ti->eg_prio;

	/* apply DSCP if set in the rule, and is not already set */
	if (test_bit(RULE_DSCP_BIT, &ct->ti->rule->__set_mask)) {
		/* check each direction independently for passthrough */
		if (ct_dir_ignore_ds_qos(&ct->orig)) {
			qos->dir[ORIG].eg_dscp = ct->orig.in_dscp;
			debug("ct %" U64 " passthrough orig dscp %x\n",
			      ct->id, ct->orig.in_dscp);
		} else {
			qos->dir[ORIG].eg_dscp = ct->ti->rule->dscp;
			debug("ct %" U64 " setting orig dscp to %x\n",
			      ct->id, ct->ti->rule->dscp);
		}

		if (ct_dir_ignore_ds_qos(&ct->repl)) {
			qos->dir[REPL].eg_dscp = ct->repl.in_dscp;
			debug("ct %" U64 " passthrough repl dscp %x\n",
			      ct->id, ct->repl.in_dscp);
		} else {
			qos->dir[REPL].eg_dscp = ct->ti->rule->dscp;
			debug("ct %" U64 " setting repl dscp to %x\n",
			      ct->id, ct->ti->rule->dscp);
		}
	} else {
		if (test_bit(CT_DIR_EG_DSCP_BIT, &ct->orig.flags)) {
			qos->dir[ORIG].eg_dscp = qos->dir[ORIG].in_dscp;
			clear_bit(CT_DIR_EG_DSCP_BIT, &ct->orig.flags);
		}
		if (test_bit(CT_DIR_EG_DSCP_BIT, &ct->repl.flags)) {
			qos->dir[REPL].eg_dscp = qos->dir[REPL].in_dscp;
			clear_bit(CT_DIR_EG_DSCP_BIT, &ct->repl.flags);
		}
	}

	if (ct_ignore_ds_qos(ct)) {
		ret = 0;
	} else if (ct_orig_is_wan(ct)) {
		qos->dir[ORIG].queue = ct->ti->ds_queue;
		qos->dir[REPL].queue = ct->ti->eg_prio;
	} else if (ct_repl_is_wan(ct)) {
		qos->dir[ORIG].queue = ct->ti->eg_prio;
		qos->dir[REPL].queue = ct->ti->ds_queue;
	} else {
		/* conntrack does not involve WAN */
		ret = 1;
	}

out:
	pthread_mutex_unlock(&conntracks.lock);

	return ret;
}

static int ct_update_flags(struct conntrack *ct, unsigned long old_flags,
			   unsigned long *old_dir_flags)
{
	unsigned long diff = ct->flags ^ old_flags;
	unsigned long orig_diff = ct->orig.flags ^ old_dir_flags[ORIG];
	unsigned long repl_diff = ct->repl.flags ^ old_dir_flags[REPL];
	int old_ds_eligible, new_ds_eligible;
	int actions = 0;

	if (!diff && !orig_diff && !repl_diff)
		return 0;

	trace("ct %" U64 " old_flags %lu new_flags %lu\n", ct->id, old_flags,
	      ct->flags);

	if (!ct->ti)
		goto out;

	if (test_bit(CT_DIR_IN_DSCP_BIT, &orig_diff) ||
	    test_bit(CT_DIR_IN_DSCP_BIT, &repl_diff) ||
	    test_bit(CT_DIR_IS_DSCP_NONZERO_BIT, &orig_diff) ||
	    test_bit(CT_DIR_IS_DSCP_NONZERO_BIT, &repl_diff)) {
		set_bit(CT_PROGRAM_BIT, &actions);
	}

	old_ds_eligible = __ct_dirs_ds_eligible(old_dir_flags[ORIG],
						old_dir_flags[REPL]);
	new_ds_eligible = __ct_dirs_ds_eligible(ct->orig.flags,
						ct->repl.flags);

	if (old_ds_eligible == new_ds_eligible)
		goto out;

	if (new_ds_eligible) {
		debug("ct %" U64 " now eligible for ds qos\n", ct->id);
		atomic_inc(&ct->ti->wan_ct_count);
	} else {
		debug("ct %" U64 " no longer eligible for ds qos\n", ct->id);
		atomic_dec(&ct->ti->wan_ct_count);
	}

	set_bit(CT_SORT_TI_BIT, &actions);
	set_bit(CT_PROGRAM_BIT, &actions);

out:
	return actions;
}

static int ct_update_dev(struct nfnl_ct *nfct, struct conntrack *ct)
{
	struct device *dev;
	u32 ndi_id;

	if (!nfnl_ct_test_ndi_id(nfct))
		return 0;

	ndi_id = nfnl_ct_get_ndi_id(nfct);
	if (ct->dev && ct->dev->ndi_id == ndi_id)
		return 0;

	debug("ct ndi diff (old %d, new %d)\n", ct->dev ? ct->dev->ndi_id : -1,
	      ndi_id);

	dev = find_device_by_id(ndi_id);
	if (!dev && ndi_id != NDI_ID_INVALID) {
		dev = alloc_device();
		dev->ndi_id = ndi_id;
		add_device(dev);
	}

	pthread_mutex_lock(&conntracks.lock);
	put(device, ct->dev);
	ct->dev = dev;
	pthread_mutex_unlock(&conntracks.lock);

	return 0;
}

static int ct_update_ti(struct nfnl_ct *nfct, struct conntrack *ct)
{
	struct ti_change change = {};
	int actions = 0;

#if TEST_CLASSIFIER_SUPPORT
	if (qoedcfg.test_classifier) {
		test_update_ti_from_ct(ct, &change);
	} else
#endif
	{
#if DPI_SUPPORT
		dpi_update_ti_from_netlink(nfct, &change);
#endif
	}

	if (conntrack_change_traffic_inst(ct, &change))
		set_bit(CT_SORT_TI_BIT, &actions);

	return actions;
}

static void ct_common_updates(struct nfnl_ct *nfct, struct conntrack *ct)
{
	DEFINE_FIELD_PRINTER(fp, 256, ", ");
	struct interface *intf;
	unsigned long old_flags;
	unsigned long old_dir_flags[2];
	int dir;
	int actions = 0;

	pthread_mutex_lock(&conntracks.lock);

	clear_bit(CT_F_RESYNC_DELETE_BIT, &ct->flags);
	old_flags = ct->flags;
	old_dir_flags[ORIG] = ct->orig.flags;
	old_dir_flags[REPL] = ct->repl.flags;

	for (dir = 0; dir < 2; dir++) {
		struct ct_dir *ctd = dir ? &ct->repl : &ct->orig;
		struct qos_dir old = {
			.ifindex	= ctd->ifindex,
			.eg_dscp	= ctd->eg_dscp,
			.in_dscp	= ctd->in_dscp,
			.eg_tid		= ctd->eg_tid,
			.in_tid		= ctd->in_tid,
		};

		field_start(&fp, "%s [", dir ? "repl" : "orig");

		if (nfnl_ct_test_qos_dir_queue(nfct, dir)) {
			ctd->queue = nfnl_ct_get_qos_dir_queue(nfct, dir);
			set_bit(CT_DIR_QUEUE_BIT, &ctd->flags);
			field_sprintf(&fp, "queue %u", ctd->queue);
		} else {
			ctd->queue = KQ_BYPASS_QUEUE;
		}
		if (nfnl_ct_test_qos_dir_ifindex(nfct, dir)) {
			ctd->ifindex = nfnl_ct_get_qos_dir_ifindex(nfct, dir);
			set_bit(CT_DIR_IFINDEX_BIT, &ctd->flags);
			field_sprintf(&fp, "ifindex %d", ctd->ifindex);
		}
		if (nfnl_ct_test_qos_dir_in_tid(nfct, dir)) {
			ctd->in_tid = nfnl_ct_get_qos_dir_in_tid(nfct, dir);
			set_bit(CT_DIR_IN_TID_BIT, &ctd->flags);
			field_sprintf(&fp, "in_tid %u", ctd->in_tid);
		}
		if (nfnl_ct_test_qos_dir_eg_tid(nfct, dir)) {
			ctd->eg_tid = nfnl_ct_get_qos_dir_eg_tid(nfct, dir);
			set_bit(CT_DIR_EG_TID_BIT, &ctd->flags);
			field_sprintf(&fp, "eg_tid %u", ctd->eg_tid);
		}
		if (nfnl_ct_test_qos_dir_in_dscp(nfct, dir)) {
			ctd->in_dscp = nfnl_ct_get_qos_dir_in_dscp(nfct, dir);
			set_bit(CT_DIR_IN_DSCP_BIT, &ctd->flags);
			field_sprintf(&fp, "in_dscp %u", ctd->in_dscp);
		}
		if (nfnl_ct_test_qos_dir_eg_dscp(nfct, dir)) {
			ctd->eg_dscp = nfnl_ct_get_qos_dir_eg_dscp(nfct, dir);
			field_sprintf(&fp, "eg_dscp %u", ctd->eg_dscp);
		}

		if (ctd->ifindex != old.ifindex) {
			intf = find_interface_by_ifindex(ctd->ifindex);
			trace("ct %" U64 " ifindex %d dir %d intf %s iff_flags %x flags %x\n",
			      ct->id, ctd->ifindex, dir,
			      intf ? intf->name : NULL,
			      intf ? intf->iff_flags : 0,
			      intf ? intf->flags : 0);
			if (intf) {
				if (test_bit(INTF_IS_WAN_BIT, &intf->flags)) {
					set_bit(CT_DIR_IS_WAN_BIT, &ctd->flags);
				} else {
					clear_bit(CT_DIR_IS_WAN_BIT,
						  &ctd->flags);
				}
			}
		}

		field_end(&fp, "]");
		if (!field_is_empty(&fp))
			debug("ct %" U64 " %s\n", ct->id, field_str(&fp));

		/* if dscp is set outside of qoed */
		if (ctd->in_dscp != old.in_dscp) {
			if (ctd->in_dscp) {
				set_bit(CT_DIR_IS_DSCP_NONZERO_BIT,
					&ctd->flags);
			} else {
				clear_bit(CT_DIR_IS_DSCP_NONZERO_BIT,
					  &ctd->flags);
			}
		}

		if (ctd->eg_tid != old.eg_tid || ctd->in_tid != old.in_tid)
			set_bit(CT_UPDATE_LLAPI_BIT, &actions);
	}

	if (nfnl_ct_test_ndi_flags(nfct)) {
		u64 ndi_flags = nfnl_ct_get_ndi_flags(nfct);

		if (test_bit(NDI_ORIG_IS_WAN_BIT, &ndi_flags))
			set_bit(CT_DIR_IS_WAN_BIT, &ct->orig.flags);
		if (test_bit(NDI_REPL_IS_WAN_BIT, &ndi_flags))
			set_bit(CT_DIR_IS_WAN_BIT, &ct->repl.flags);
	}
	pthread_mutex_unlock(&conntracks.lock);

	actions |= ct_update_dev(nfct, ct);
	actions |= ct_update_ti(nfct, ct);
	actions |= ct_update_flags(ct, old_flags, old_dir_flags);

	if (test_bit(CT_SORT_TI_BIT, &actions))
		qos_queue_event(EVT_TI_RESORT, NULL);
	if (test_bit(CT_PROGRAM_BIT, &actions))
		qos_queue_event(EVT_CT_PROGRAM, ct);
	if (test_bit(CT_UPDATE_LLAPI_BIT, &actions))
		llapi_update_conntrack(ct);
}

static void nl_ct_mngr_cb(struct nfnl_ct *nfct, struct conntrack *ct,
			  int action)
{
	if (!ct)
		return;

	trace("NL: %s %s\n", format_conntrack_tuple(&ct->orig.tuple),
	      action == NL_ACT_NEW ? "NEW" :
	      action == NL_ACT_CHANGE ? "CHANGE" :
	      action == NL_ACT_DEL ? "DEL" :
	      "UNKNOWN");

	switch (action) {
	case NL_ACT_NEW:
		ct_common_updates(nfct, ct);
		ct_update_stats(ct, nfct);

		check_event_rules(ct, EVR_TYPE_CONNTRACK, EVR_ACT_NEW);
		break;
	case NL_ACT_CHANGE:
		ct_common_updates(nfct, ct);
		ct_update_stats(ct, nfct);
		break;
	case NL_ACT_DEL:
		ct_update_stats(ct, nfct);
		set_bit(CT_F_RESYNC_DELETE_BIT, &ct->flags);
		break;
	default:
		debug("unsupported action %d\n", action);
		break;
	}

	put(conntrack, ct);
}

int conntrack_resync(void)
{
	struct conntrack *entry;
	struct hlist_node *tmp;
	int bkt;
	int ret;

	pthread_mutex_lock(&conntracks.lock);
	table_for_each_entry(conntracks, bkt, entry, node)
		set_bit(CT_F_RESYNC_DELETE_BIT, &entry->flags);
	pthread_mutex_unlock(&conntracks.lock);

	debug("requesting update from kernel netfilter/ct\n");
	ret = conntrack_refill();
	if (ret)
		return ret;

	pthread_mutex_lock(&conntracks.lock);
	table_for_each_entry_safe(conntracks, bkt, entry, tmp, node) {
		get(conntrack, entry);

		pthread_mutex_unlock(&conntracks.lock);
		if (test_bit(CT_F_RESYNC_DELETE_BIT, &entry->flags))
			delete_conntrack(entry);

		put(conntrack, entry);
		pthread_mutex_lock(&conntracks.lock);
	}
	pthread_mutex_unlock(&conntracks.lock);

	return 0;
}

static int update_msg_parser(struct nl_msg *msg, void *arg)
{
	struct nlmsghdr *nlh = nlmsg_hdr(msg);
	struct nfnl_ct *nfct;
	struct ct_tuple orig, repl;
	struct conntrack *ct;
	int is_del = 0;
	int is_new = 0;
	int ret;

	if (!nlmsg_valid_hdr(nlh, NFNL_HDRLEN))
		return -NLE_MSG_TOOSHORT;

	switch (nlh->nlmsg_type) {
	case NFNLMSG_TYPE(NFNL_SUBSYS_CTNETLINK, IPCTNL_MSG_CT_NEW):
	case NFNLMSG_TYPE(NFNL_SUBSYS_CTNETLINK, IPCTNL_MSG_CT_GET):
		break;
	case NFNLMSG_TYPE(NFNL_SUBSYS_CTNETLINK, IPCTNL_MSG_CT_DELETE):
		is_del = 1;
		break;
	default:
		debug("unsupported message type 0x%x\n", nlh->nlmsg_type);
		return -NLE_MSGTYPE_NOSUPPORT;
	}

	ret = nfnlmsg_ct_parse(nlh, &nfct);
	if (ret < 0) {
		debug("nfnlmsg_ct_parse returns %d\n", ret);
		return ret;
	}

	/* get tuple info */
	nfnl_fill_ct_tuple(nfct, &orig, 0);
	if (!is_valid_nfct(nfct, &orig))
		goto out;

	trace("%s %s\n", is_del ? "DEL" : "NEW",
	      format_conntrack_tuple(&orig));

	ct = find_conntrack(&orig);
	if (!ct && !is_del) {
		nfnl_fill_ct_tuple(nfct, &repl, 1);
		ct = find_or_alloc_conntrack(&orig, &repl);
		is_new = 1;
	} else if (ct && !is_del && !ct->repl.tuple.proto) {
		/* handle when reply tuple has arrived after a while */
		nfnl_fill_ct_tuple(nfct, &repl, 1);
		memcpy(&ct->repl.tuple, &repl, sizeof(repl));
	}
	nl_ct_mngr_cb(nfct, ct, is_del ? NL_ACT_DEL :
				is_new ? NL_ACT_NEW :
				NL_ACT_CHANGE);

out:
	nfnl_ct_put(nfct);
	return 0;
}

int conntrack_refill(void)
{
	struct nl_info *nl = &ct_nl;
	int count = RESTART_COUNT_MAX;
	int ret;

restart:
	count--;
	if (!count) {
		err("all attempts to restart netlink dump failed!\n");
		return ret;
	}

	ret = nfnl_send_simple(nl->sync_s, NFNL_SUBSYS_CTNETLINK,
			       IPCTNL_MSG_CT_GET, NLM_F_DUMP, AF_UNSPEC, 0);
	if (ret < 0) {
		err("error requesting conntrack refill: %d\n", ret);
		return ret;
	}

	debug("updating netfilter/ct, request sent, waiting for reply\n");

	nl_cb_set(nl_socket_get_cb(nl->sync_s), NL_CB_VALID, NL_CB_CUSTOM,
		  update_msg_parser, NULL);

	ret = nl_recvmsgs(nl->sync_s, nl_socket_get_cb(nl->sync_s));
	if (ret < 0) {
		debug("while picking up reply, recvmsgs() returned %d: %s\n",
		      ret, nl_geterror(ret));
	}

	if (ret == -NLE_DUMP_INTR) {
		debug("dump interrupted, restarting!\n");
		goto restart;
	}
	if (ret == -NLE_SEQ_MISMATCH) {
		debug("sequence mismatch, restarting!\n");
		goto restart;
	}

	debug("dump completed!\n");

	return ret;
}

static int nl_ct_reopen(struct nl_sock **s)
{
	int ret;

	if (!s)
		return -EINVAL;

	if (*s) {
		debug("close and reopen nl socket\n");
		nl_close(*s);
		nl_socket_free(*s);
		*s = NULL;
	}

	*s = nl_socket_alloc();
	if (!*s)
		return -ENOMEM;

	ret = nl_connect(*s, NETLINK_NETFILTER);
	if (ret < 0) {
		err("error during nl_connect: %d\n", ret);
		return ret;
	}

	nl_socket_set_buffer_size(*s, CT_RCV_BUF_SIZE, CT_SND_BUF_SIZE);

	return 0;
}

static int nl_ct_open(struct nl_info *nl)
{
	struct epoll_event ev;
	int ret, i;

	ret = nl_ct_reopen(&nl->s);
	if (ret)
		return ret;

	ret = nl_ct_reopen(&nl->sync_s);
	if (ret)
		return ret;

	ret = nl_ct_reopen(&nl->prog_s);
	if (ret)
		return ret;

	nl_socket_disable_seq_check(nl->s);
	ret = nl_socket_set_nonblocking(nl->s);
	if (ret < 0) {
		err("error setting main nl socket to nonblocking: %d\n", ret);
		return ret;
	}

	ev.events = EPOLLIN;
	ev.data.ptr = nl->s;
	ret = epoll_ctl(epfd, EPOLL_CTL_ADD, nl_socket_get_fd(nl->s), &ev);
	if (ret < 0) {
		err("failed to add nl socket to epollfd, errno %d (%s)\n",
		    errno, strerror(errno));
		return ret;
	}

	for (i = 0; i < ARRAY_SIZE(nfnl_groups); i++) {
		ret = nl_socket_add_membership(nl->s, nfnl_groups[i]);
		if (ret) {
			err("error adding group, %d (%s)\n", errno,
			    strerror(errno));
			return ret;
		}
	}

	debug("requesting update from kernel netfilter/ct\n");
	ret = conntrack_refill();
	if (ret) {
		err("error while syncing latest from kernel %d\n", ret);
		return ret;
	}

	return 0;
}

static void nl_ct_close(struct nl_info *nl)
{
	if (nl->s) {
		nl_close(nl->s);
		nl_socket_free(nl->s);
		nl->s = NULL;
	}
	if (nl->sync_s) {
		nl_close(nl->sync_s);
		nl_socket_free(nl->sync_s);
		nl->sync_s = NULL;
	}
	if (nl->prog_s) {
		nl_close(nl->prog_s);
		nl_socket_free(nl->prog_s);
		nl->prog_s = NULL;
	}
}

static int ct_addr_size(int family)
{
	if (family == AF_INET)
		return sizeof(struct in_addr);
	else if (family == AF_INET6)
		return sizeof(struct in6_addr);
	else
		return 0;
}

int conntrack_program(struct conntrack *ct)
{
	struct qos_info qos, orig_qos;
	struct nl_msg *msg;
	struct nlattr *tuple, *ip, *proto, *bcm, *bcmqos, *qosdir;
	struct ct_tuple *t;
	int family;
	int ret;

	trace("attempt to program ct %" U64 " (ti %" U64 ")\n", ct->id,
	      ct->ti ? ct->ti->id : -1);

	fill_qos_from_ct(ct, &orig_qos);
	fill_qos_from_rules(ct, &qos);

	if (!memcmp(&orig_qos, &qos, sizeof(qos))) {
		trace("qos for ct %" U64 " already matches\n", ct->id);
		return 0;
	}

	msg = nfnlmsg_alloc_simple(NFNL_SUBSYS_CTNETLINK, IPCTNL_MSG_CT_NEW,
				   NLM_F_REPLACE, AF_INET, 0);
	if (!msg)
		return -ENOMEM;

	t = &ct->orig.tuple;
	family = t->family;

	tuple = nla_nest_start(msg, CTA_TUPLE_ORIG);
	if (!tuple)
		goto nla_put_failure;

	ip = nla_nest_start(msg, CTA_TUPLE_IP);
	if (!ip)
		goto nla_put_failure;

	if (nla_put(msg, family == AF_INET ? CTA_IP_V4_SRC : CTA_IP_V6_SRC,
		    ct_addr_size(family), &t->src.ip))
		goto nla_put_failure;
	if (nla_put(msg, family == AF_INET ? CTA_IP_V4_DST : CTA_IP_V6_DST,
		    ct_addr_size(family), &t->dst.ip))
		goto nla_put_failure;

	nla_nest_end(msg, ip);

	proto = nla_nest_start(msg, CTA_TUPLE_PROTO);
	if (!proto)
		goto nla_put_failure;

	if (nla_put_u8(msg, CTA_PROTO_NUM, t->proto))
		goto nla_put_failure;

	if (nla_put_u16(msg, CTA_PROTO_SRC_PORT, htons(t->src.port)) ||
	    nla_put_u16(msg, CTA_PROTO_DST_PORT, htons(t->dst.port)))
		goto nla_put_failure;

	nla_nest_end(msg, proto);

	nla_nest_end(msg, tuple);

	bcm = nla_nest_start(msg, CTA_BROADCOM);
	if (!bcm)
		goto nla_put_failure;

	bcmqos = nla_nest_start(msg, CTA_BROADCOM_QOS);
	if (!bcmqos)
		goto nla_put_failure;

	/* orig */
	qosdir = nla_nest_start(msg, CTA_QOS_ORIG);
	if (!qosdir)
		goto nla_put_failure;
	if (qos.dir[ORIG].queue != orig_qos.dir[ORIG].queue) {
		if (nla_put_s16(msg, CTA_QOS_DIR_QUEUE,
				htons(qos.dir[ORIG].queue)))
			goto nla_put_failure;
	}
	if (qos.dir[ORIG].eg_prio != orig_qos.dir[ORIG].eg_prio) {
		if (nla_put_u8(msg, CTA_QOS_DIR_EG_PRIO,
			       qos.dir[ORIG].eg_prio))
			goto nla_put_failure;
	}
	if (qos.dir[ORIG].eg_dscp != orig_qos.dir[ORIG].eg_dscp) {
		if (nla_put_u8(msg, CTA_QOS_DIR_EG_DSCP,
			       qos.dir[ORIG].eg_dscp))
			goto nla_put_failure;
	}
	nla_nest_end(msg, qosdir);

	/* repl */
	qosdir = nla_nest_start(msg, CTA_QOS_REPL);
	if (!qosdir)
		goto nla_put_failure;
	if (qos.dir[REPL].queue != orig_qos.dir[REPL].queue) {
		if (nla_put_s16(msg, CTA_QOS_DIR_QUEUE,
				htons(qos.dir[REPL].queue)))
			goto nla_put_failure;
	}
	if (qos.dir[REPL].eg_prio != orig_qos.dir[REPL].eg_prio) {
		if (nla_put_u8(msg, CTA_QOS_DIR_EG_PRIO,
			       qos.dir[REPL].eg_prio))
			goto nla_put_failure;
	}
	if (qos.dir[REPL].eg_dscp != orig_qos.dir[REPL].eg_dscp) {
		if (nla_put_u8(msg, CTA_QOS_DIR_EG_DSCP,
			       qos.dir[REPL].eg_dscp))
			goto nla_put_failure;
	}
	nla_nest_end(msg, qosdir);

	nla_nest_end(msg, bcmqos);

	nla_nest_end(msg, bcm);

	ret = nl_send_auto_complete(ct_nl.prog_s, msg);
	nlmsg_free(msg);
	if (ret < 0) {
		warn("nl_send_auto_complete: ct=%" U64 " %s\n", ct->id,
		     nl_geterror(ret));
		ret = -1;
		goto out;
	}

	debug("%s orig [q %d eg_prio %d eg_dscp %x in_dscp %x]  repl [q %d eg_prio %d eg_dscp %x in_dscp %x]\n",
	      format_conntrack_concise(ct), qos.dir[ORIG].queue,
	      qos.dir[ORIG].eg_prio, qos.dir[ORIG].eg_dscp,
	      qos.dir[ORIG].in_dscp, qos.dir[REPL].queue,
	      qos.dir[REPL].eg_prio, qos.dir[REPL].eg_dscp,
	      qos.dir[REPL].in_dscp);

	ret = nl_wait_for_ack(ct_nl.prog_s);
	if (ret) {
		if (ABS(ret) == NLE_OBJ_NOTFOUND) {
			debug("ct=%" U64 " not found in kernel, marking for deletion\n",
			      ct->id);
			set_bit(CT_F_RESYNC_DELETE_BIT, &ct->flags);
			ret = 0;
		} else {
			warn("nl_wait_for_ack: ct=%" U64 " %s (nle=%d)\n",
			     ct->id, nl_geterror(ret), ret);
		}
		goto out;
	}

	/* update our local ct struct with the programmed values */
	pthread_mutex_lock(&conntracks.lock);
	ct->orig.queue = qos.dir[ORIG].queue;
	ct->orig.eg_dscp = qos.dir[ORIG].eg_dscp;
	ct->repl.queue = qos.dir[REPL].queue;
	ct->repl.eg_dscp = qos.dir[REPL].eg_dscp;
	pthread_mutex_unlock(&conntracks.lock);

out:
	return ret;

nla_put_failure:
	nlmsg_free(msg);
	return -ENOMEM;
}

static int data_ready(struct nl_sock *s)
{
	int ret, nread = 0;

	nl_cb_set(nl_socket_get_cb(s), NL_CB_VALID, NL_CB_CUSTOM,
		  update_msg_parser, NULL);
	while (1) {
		ret = nl_recvmsgs_report(s, nl_socket_get_cb(s));
		if (ret < 0)
			break;

		trace("recvmsgs read %d messages\n", ret);
		nread += ret;
	}

	if (ret < 0 && ret != -NLE_AGAIN)
		return 0;

	return nread;
}

static void *conntrack_thread(void *_)
{
	struct epoll_event ev;
	int ret;

	debug("conntrack thread started\n");
	while (!qoedrt.quit) {
		memset(&ev, 0, sizeof(ev));
		ret = epoll_wait(epfd, &ev, 1, POLL_TIMEOUT_MS);
		if (ret == 0)
			continue;

		if (ret < 0) {
			if (errno == EINTR || errno == EAGAIN ||
			    errno == EWOULDBLOCK)
				continue;

			warn("epoll wait failure errno %d ret %s\n", errno,
			     strerror(ret));
			nl_resync_needed = 1;
			continue;
		}

		if (qoedrt.quit)
			break;

		data_ready(ev.data.ptr);

		if (nl_resync_needed)
			conntrack_resync();
	}

	debug("conntrack thread done\n");

	return NULL;
}

int conntrack_init(void)
{
	pthread_attr_t attr;
	int ret;

	epfd = epoll_create1(0);
	if (epfd == -1) {
		err("epoll_create1 errno %d\n", errno);
		return -1;
	}

	ret = nl_ct_open(&ct_nl);
	if (ret)
		return ret;

	ret = pthread_attr_init(&attr);
	if (ret) {
		perror("conntrack pthread_attr_init");
		goto err_close_nl;
	}
	ret = pthread_create(&nl_ct_tid, &attr, &conntrack_thread, &ct_nl);
	if (ret) {
		perror("conntrack pthread_create");
		goto err_attr_destroy;
	}
	pthread_attr_destroy(&attr);

	return 0;

err_attr_destroy:
	pthread_attr_destroy(&attr);
err_close_nl:
	nl_ct_close(&ct_nl);
	return ret;
}

void conntrack_exit(void)
{
	debug("waiting for netlink/conntrack...\n");
	pthread_join(nl_ct_tid, NULL);
	nl_ct_close(&ct_nl);
	close(epfd);
	debug("netlink/conntrack exited\n");
}
