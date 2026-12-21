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

#include <netlink/netlink.h>
#include <netlink/cache.h>
#include <netlink/genl/ctrl.h>
#include <netlink/genl/genl.h>
#include <netlink/genl/mngt.h>
#include <linux/types.h>
#include <linux/genetlink.h>
#include <linux/netfilter.h>
#include <linux/netlink.h>
#include <linux/kqoe.h>

#include <qoed_local.h>
#include <tables.h>

/* --- types --- */
struct nl_info {
	struct nl_sock		*s;
	struct event_inst	*event;
	int			family;
};

/* --- variables --- */
static struct nl_info nl_kqoe;

/* --- functions --- */
static struct nl_msg *__genl_msg_start(struct nl_info *nl, int cmd, int flags)
{
	struct nl_msg *msg;

	msg = nlmsg_alloc();
	if (!msg) {
		error("error allocating nlmsg\n");
		return NULL;
	}

	genlmsg_put(msg, NL_AUTO_PORT, NL_AUTO_SEQ, nl->family, 0, flags, cmd,
		    KQOE_GENL_VERSION);

	return msg;
}

static void __genl_msg_cancel(struct nl_msg *msg)
{
	if (msg)
		nlmsg_free(msg);
}

static int __genl_msg_complete(struct nl_info *nl, struct nl_msg *msg)
{
	int ret;

	ret = nl_send_auto(nl->s, msg);
	ret = ret < 0 ? ret : 0;
	if (ret)
		error("error sending genl msg: %s\n", nl_geterror(ret));

	nlmsg_free(msg);

	return ret;
}

static int kqoe_genl_send_simple(struct nl_info *nl, int cmd, int flags)
{
	struct nl_msg *msg;

	msg = __genl_msg_start(nl, cmd, flags);
	if (!msg)
		return -ENOMEM;
	return __genl_msg_complete(nl, msg);
}

static struct nla_policy bw_policy[KQ_A_BW_MAX + 1] = {
	[KQ_A_BW_MIN]	= { .type = NLA_U64 },
	[KQ_A_BW_MAX]	= { .type = NLA_U64 },
};

static int parse_bw(struct nlattr *attr, struct bw *bw)
{
	struct nlattr *tb[KQ_A_BW_MAX + 1];
	int err;

	err = nla_parse_nested(tb, KQ_A_BW_MAX, attr, bw_policy);
	if (err < 0) {
		nl_perror(err, "Error while parsing generic netlink message");
		return err;
	}

	if (tb[KQ_A_BW_MIN])
		bw->min = nla_get_u64(tb[KQ_A_BW_MIN]);
	if (tb[KQ_A_BW_MAX])
		bw->max = nla_get_u64(tb[KQ_A_BW_MAX]);

	return 0;
}

static int fill_bw(struct nl_msg *msg, struct bw *bw)
{
	if (nla_put_u64(msg, KQ_A_BW_MIN, bw->min) ||
	    nla_put_u64(msg, KQ_A_BW_MAX, bw->max))
		goto nla_put_failure;

	return 0;

nla_put_failure:
	return -ENOMEM;
}

static struct nla_policy queue_policy[KQ_A_QUEUE_MAX + 1] = {
	[KQ_A_QUEUE_DIR]	= { .type = NLA_U8 },
	[KQ_A_QUEUE_ID]		= { .type = NLA_U16 },
	[KQ_A_QUEUE_BW]		= { .type = NLA_NESTED },
	[KQ_A_QUEUE_STATUS]	= { .type = NLA_U32 },
};

static int parse_queue(struct nlmsghdr *nlh)
{
	struct nlattr *tb[KQ_A_QUEUE_MAX + 1];
	struct qos_cfg_dir *c = NULL;
	struct qos_queue *q = NULL;
	int err;
	u16 id;
	u8 dir;

	err = genlmsg_parse(nlh, 0, tb, KQ_A_QUEUE_MAX, queue_policy);
	if (err < 0) {
		warn("genlmsg_parse queue failed: %s\n", nl_geterror(err));
		return err;
	}

	if (!tb[KQ_A_QUEUE_DIR] || !tb[KQ_A_QUEUE_ID]) {
		err = NL_SKIP;
		goto out;
	}

	pthread_mutex_lock(&qos_lock);

	dir = nla_get_u8(tb[KQ_A_QUEUE_DIR]);
	if (dir == KQ_DIR_US)
		c = &qoscfg.us;
	else if (dir == KQ_DIR_DS)
		c = &qoscfg.ds;
	else
		goto out_unlock;

	id = nla_get_u16(tb[KQ_A_QUEUE_ID]);
	if (id >= c->num_queues) {
		error("%s nl queue %u out of range (max %u)\n",
		      dir == KQ_DIR_US ? "us" : "ds", id, c->num_queues);
		goto out_unlock;
	}
	q = &c->queues[id];
	q->id = id;
	q->dir = dir;

	if (tb[KQ_A_QUEUE_BW]) {
		err = parse_bw(tb[KQ_A_QUEUE_BW], &q->bw);
		if (err)
			goto out_unlock;
	}

	if (tb[KQ_A_QUEUE_STATUS])
		q->status = nla_get_u32(tb[KQ_A_QUEUE_STATUS]);

	debug("%s queue %d, bw [%llu, %llu]\n", dir == KQ_DIR_US ? "US" : "DS",
	      q->id, q->bw.min, q->bw.max);
	err = 0;

out_unlock:
	pthread_mutex_unlock(&qos_lock);
out:
	return err;
}

int kqoe_set_queue(struct qos_queue *q)
{
	struct nl_msg *msg;
	struct nlattr *nla;

	msg = __genl_msg_start(&nl_kqoe, KQ_CMD_SET_QUEUE, 0);
	if (!msg)
		return -ENOMEM;

	if (nla_put_u8(msg, KQ_A_QUEUE_DIR, q->dir) ||
	    nla_put_u16(msg, KQ_A_QUEUE_ID, htons(q->id)))
		goto nla_put_failure;

	nla = nla_nest_start(msg, KQ_A_QUEUE_BW);
	if (!nla)
		goto nla_put_failure;
	if (fill_bw(msg, &q->bw))
		goto nla_put_failure;
	nla_nest_end(msg, nla);

	return __genl_msg_complete(&nl_kqoe, msg);

nla_put_failure:
	__genl_msg_cancel(msg);
	return -ENOMEM;
}

static struct nla_policy config_policy[KQ_A_CFG_MAX + 1] = {
	[KQ_A_CFG_DIR]		= { .type = NLA_U8 },
	[KQ_A_CFG_NUM_QUEUES]	= { .type = NLA_U8 },
	[KQ_A_CFG_BW]		= { .type = NLA_NESTED },
};

static int parse_config(struct nlmsghdr *nlh)
{
	struct nlattr *tb[KQ_A_CFG_MAX + 1];
	struct qos_cfg_dir *c = NULL;
	int err;
	int i;
	u8 dir;

	trace("enter\n");

	err = genlmsg_parse(nlh, 0, tb, KQ_A_CFG_MAX, config_policy);
	if (err < 0) {
		warn("genlmsg_parse config failed: %s\n", nl_geterror(err));
		goto out;
	}

	if (!tb[KQ_A_CFG_DIR]) {
		err = NL_SKIP;
		goto out;
	}

	pthread_mutex_lock(&qos_lock);

	dir = nla_get_u8(tb[KQ_A_CFG_DIR]);
	if (dir == KQ_DIR_US)
		c = &qoscfg.us;
	else if (dir == KQ_DIR_DS)
		c = &qoscfg.ds;
	else
		goto out_unlock;

	if (tb[KQ_A_CFG_NUM_QUEUES]) {
		u8 num_queues = nla_get_u8(tb[KQ_A_CFG_NUM_QUEUES]);

		if (num_queues != c->num_queues) {
			c->queues = realloc(c->queues, num_queues *
					    sizeof(*c->queues));
			c->groups = realloc(c->groups, num_queues *
					    sizeof(*c->groups));
			c->num_queues = num_queues;

			for (i = 0; i < num_queues; i++) {
				c->queues[i].id = i;
				c->groups[i].id = i;
			}
			/* TODO - trigger rerun of QoS algorithm */
		}
	}

	if (tb[KQ_A_CFG_BW])
		err = parse_bw(tb[KQ_A_CFG_BW], &c->bw);

	debug("%s num_queues %d, bw [%llu, %llu]\n",
	      dir == KQ_DIR_US ? "US" : "DS", c->num_queues, c->bw.min,
	      c->bw.max);

	err = 0;

out_unlock:
	pthread_mutex_unlock(&qos_lock);
out:
	return err;
}

int kqoe_set_config(struct qos_cfg_dir *c)
{
	struct nl_msg *msg;
	struct nlattr *nla;

	msg = __genl_msg_start(&nl_kqoe, KQ_CMD_SET_CONFIG, 0);
	if (!msg)
		return -ENOMEM;

	if (nla_put_u8(msg, KQ_A_CFG_DIR, c->dir))
		goto nla_put_failure;

	nla = nla_nest_start(msg, KQ_A_CFG_BW);
	if (!nla)
		goto nla_put_failure;
	if (fill_bw(msg, &c->bw))
		goto nla_put_failure;
	nla_nest_end(msg, nla);

	return __genl_msg_complete(&nl_kqoe, msg);

nla_put_failure:
	__genl_msg_cancel(msg);
	return -ENOMEM;
}

static int kqoe_event_callback(struct nl_msg *msg, void *opaque)
{
	struct nlmsghdr *nlh = nlmsg_hdr(msg);
	struct genlmsghdr *gnlh = genlmsg_hdr(nlh);
	int ret;

	switch (gnlh->cmd) {
	case KQ_CMD_GET_CONFIG:
		ret = parse_config(nlh);
		break;
	case KQ_CMD_GET_QUEUE:
		ret = parse_queue(nlh);
		break;
	default:
		debug("invalid genl cmd: %d\n", gnlh->cmd);
		ret = NL_SKIP;
		break;
	}

	return ret;
}

static int kqoe_dump_config(void)
{
	return kqoe_genl_send_simple(&nl_kqoe, KQ_CMD_GET_CONFIG, NLM_F_DUMP);
}

static int kqoe_dump_queues(void)
{
	return kqoe_genl_send_simple(&nl_kqoe, KQ_CMD_GET_QUEUE, NLM_F_DUMP);
}

static int kqoe_event_handler(struct event_inst *inst)
{
	struct nl_info *nl = inst->data;
	int ret;

	ret = nl_recvmsgs_default(nl->s);
	if (ret < 0)
		warn("nl_recvmsgs_default: %d (%s)\n", ret, nl_geterror(ret));

	return 0;
}

static int kqoe_open(struct nl_info *nl)
{
	int err;

	nl->s = nl_socket_alloc();
	if (!nl->s) {
		error("unable to allocate netlink socket\n");
		return -ENOMEM;
	}

	nl_socket_disable_seq_check(nl->s);

	err = genl_connect(nl->s);
	if (err)
		return err;

	nl->family = genl_ctrl_resolve(nl->s, KQOE_GENL_NAME);
	if (nl->family < 0) {
		error("genl family \'%s\' did not resolve: %s\n",
		      KQOE_GENL_NAME, strerror(-nl->family));
		return -EINVAL;
	}

	nl_socket_modify_cb(nl->s, NL_CB_VALID, NL_CB_CUSTOM,
			    &kqoe_event_callback, 0);

	return 0;
}

int kqoe_init(void)
{
	struct nl_info *nl = &nl_kqoe;
	int err;

	err = kqoe_open(nl);
	if (err)
		return err;

	/* Retrieve the initial configuration. Each dump must be fully
	 * received before the next is issued; back-to-back dump requests
	 * on the same socket cause the kernel to set sk_err (ENOBUFS /
	 * EINVAL) when netlink_recvmsg retries the second dump while the
	 * first response is still queued. The event fd is registered only
	 * after the synchronous init dumps complete so the epoll thread
	 * does not race with us on the blocking socket.
	 */
	err = kqoe_dump_config();
	if (err)
		return err;
	nl_recvmsgs_default(nl->s);

	err = kqoe_dump_queues();
	if (err)
		return err;
	nl_recvmsgs_default(nl->s);

	nl->event = event_alloc(nl_socket_get_fd(nl->s), kqoe_event_handler,
				nl, 0);
	if (!nl->event)
		return -ENOMEM;

	return event_register(nl->event);
}

void kqoe_exit(void)
{
	struct nl_info *nl = &nl_kqoe;

	debug("waiting for netlink/kqoe...\n");

	if (nl->event) {
		event_deregister(nl->event);
		event_free(nl->event);
	}

	if (nl->s) {
		nl_close(nl->s);
		nl_socket_free(nl->s);
	}

	debug("netlink/kqoe exited\n");
}
