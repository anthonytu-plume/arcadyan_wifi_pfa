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
#include <stdlib.h>
#include <getopt.h>
#include <errno.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <inttypes.h>
#include <linux/types.h>
#include <qoed.h>
#include <qoed_local.h>
#include <list.h>

/* --- types and consts --- */
#define QOS_FREE_EVENTS	512
#define KBPS		((u64)1000)
#define MBPS		(1000 * KBPS)
#define GBPS		(1000 * MBPS)

#define GRP_IMPORTANT	1
#define GRP_DEFAULT	2
#define GRP_BACKGROUND	3
#define GRP_MASK	0xffff
#define GRP_DEF_FOUND	16

/* ----- variables ----- */
struct qos_config qoscfg = {
	/* default configuration */
	.bw_available	= 10 * GBPS,
	.bw_default	= 1 * MBPS,
	.rules_table	= "/data/qos_rules.yaml",
	.us		= {
		.dir	= KQ_DIR_US,
	},
	.ds		= {
		.dir	= KQ_DIR_DS,
	},
};

static pthread_t qos_event_tid;
static pthread_cond_t ev_condition;
static pthread_mutex_t ev_lock = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;
static LIST_HEAD(events);
static LIST_HEAD(free_events);
static int regroup_needed;
static int resort_needed;

struct qos_event {
	int			event;
	void			*data;
	struct list_head	node;
};

pthread_mutex_t qos_lock = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;
u64 last_resync_nsec;

/* ----- function declarations ----- */
static void queue_set_bw(struct qos_queue *q, struct bw *bw);
static void queue_set_enabled(struct qos_queue *q, int enable);
static int queue_program(struct qos_queue *q);
static int config_program(struct qos_cfg_dir *c);

/* ----- functions ----- */
static int groups_count(unsigned int groups_needed)
{
	return count_bits(groups_needed & GRP_MASK);
}

static u64 groups_calc_bw_needed(unsigned int groups_needed,
				 struct bw *group_bw, u64 remaining)
{
	u64 bw = catchall->bw.min;

	/* only important and default groups need bandwidth */
	clear_bit(GRP_BACKGROUND, &groups_needed);
	if (!groups_count(groups_needed))
		return 0;

	group_bw[GRP_IMPORTANT].min	= bw;
	group_bw[GRP_DEFAULT].min	= bw;
	group_bw[GRP_DEFAULT].max	= catchall->bw.max;

	return (groups_count(groups_needed) * bw);
}

static void groups_map_queues(struct qos_group *groups, int num_groups,
			      struct qos_queue *queues, int num_queues)
{
	struct qos_queue *group_queues[GRP_BACKGROUND + 1] = {0};
	unsigned int group_flags = 0;
	u32 default_queue = (u32)-1;
	int queue = 0;
	int i;

	/* find the specialty groups and allocate the last queues for them */
	for (i = 0; i < num_groups; i++)
		set_bit(groups[i].type, &group_flags);

	queue = num_queues - 1;
	if (test_bit(GRP_BACKGROUND, &group_flags)) {
		debug("using queue %d for remaining background traffic\n",
		      queue);
		group_queues[GRP_BACKGROUND]	= &queues[queue--];
	}
	if (test_bit(GRP_DEFAULT, &group_flags)) {
		debug("using queue %d for default traffic\n", queue);
		group_queues[GRP_DEFAULT]	= &queues[queue--];
	}
	if (test_bit(GRP_IMPORTANT, &group_flags)) {
		debug("using queue %d for remaining important traffic\n",
		      queue);
		group_queues[GRP_IMPORTANT]	= &queues[queue--];
	}

	queue = 0;
	for (i = 0; i < num_groups; i++) {
		if (groups[i].type)
			groups[i].queue = group_queues[groups[i].type];
		else
			groups[i].queue = &queues[queue++];
		debug("group %d -> queue %d\n", i, groups[i].queue->id);
	}

	/* remove settings for unallocated groups */
	for (i = num_groups; i < num_queues; i++)
		groups[i].queue = NULL;

	/* update default queue */
	if (group_queues[GRP_DEFAULT])
		default_queue = group_queues[GRP_DEFAULT]->id;

	if (qoscfg.ds.def != default_queue) {
		if ((s32)default_queue < 0) {
			debug("default queue %d unused - deallocating\n",
			      qoscfg.ds.def);
		} else {
			debug("default queue set to %d\n", default_queue);
		}

		qoscfg.ds.def = default_queue;
		qoscfg.ds.needs_update = 1;
	}
}

static void groups_needed_update(struct traffic_inst *ti,
				 unsigned int *groups_needed, int fwd)
{
	/* If the catch-all rule has not been encountered yet, mark all traffic
	 * as default. If it is not found at all, then all traffic will be
	 * grouped as default. If it is encountered, then make sure to mark the
	 * previous traffic as either background or important, depending on
	 * whether we're iterating forward or backwards.
	 */
	if (!test_bit(GRP_DEF_FOUND, groups_needed)) {
		if (ti->rule == catchall) {
			set_bit(GRP_DEF_FOUND, groups_needed);

			if (test_bit(GRP_DEFAULT, groups_needed))
				set_bit(fwd ? GRP_IMPORTANT : GRP_BACKGROUND,
					groups_needed);
		}
		set_bit(GRP_DEFAULT, groups_needed);
	} else if (test_bit(GRP_DEFAULT, groups_needed)) {
		set_bit(fwd ? GRP_BACKGROUND : GRP_IMPORTANT, groups_needed);
	} else {
		set_bit(GRP_BACKGROUND, groups_needed);
	}
}

static void traffic_inst_group_assign(struct traffic_inst *ti,
				      struct qos_group *group)
{
	if (group) {
		debug("%s -- assign to group %d, rule %s, type %d\n",
		      format_traffic_inst_concise(ti), group->id,
		      format_rule(group->rule), group->type);
	} else {
		debug("%s -- assign to no group\n",
		      format_traffic_inst_concise(ti));
	}
	ti->group = group;
}

/* When the traffic instance assignment algorithm runs out of queues or
 * bandwidth, we have to group all remaining traffic into some subset of
 * queues. This function determines what those new groups are and how much
 * bandwidth they will need, and deallocates previously-allocated groups until
 * it has enough queues and bandwidth to fit all remaining application
 * instances.
 */
static int groups_fit_remaining(struct qos_group *groups, int num_groups,
				int group, struct traffic_inst *ti, u64 bw,
				u64 maxbw, unsigned int groups_needed)
{
	struct bw group_bw[GRP_BACKGROUND + 1] = {
		[0 ... GRP_BACKGROUND] = { .max = maxbw },
	};
	struct traffic_inst *tmp = ti;
	struct qos_group *last_group;

	pthread_mutex_lock(&traffic_insts.lock);

	/* determine what groups we need for the remaining traffic_insts */
	list_for_each_entry_from(tmp, &active_tis, active_node)
		groups_needed_update(tmp, &groups_needed, 1);

	notice("deallocating groups until bandwidth & # queues can fit\n");

	/* go backwards through traffic insts, deallocating groups until there
	 * is enough bandwidth and groups available for all remaining traffic
	 */
	last_group = NULL;
	list_for_each_entry_continue_reverse(ti, &active_tis, active_node) {
		if (last_group != ti->group) {
			unsigned int groups_available;
			u64 bw_needed;

			groups_available = (num_groups - group + 1);
			bw_needed = groups_calc_bw_needed(groups_needed,
							  group_bw, bw);
			if (groups_count(groups_needed) < groups_available &&
			    bw_needed <= bw && last_group)
				break;

			/* deallocate group */
			last_group = &groups[group];
			debug("deallocated group %d\n", group);
			group--;

			bw += last_group->rule->bw.min;
		}

		groups_needed_update(ti, &groups_needed, 0);
		ti->group = NULL;
	}

	/* handle corner cases where there are fewer than the needed groups
	 * available
	 */
	if (groups_count(groups_needed) > (num_groups - group + 1)) {
		debug("group remaining important traffic with default\n");
		clear_bit(GRP_IMPORTANT, &groups_needed);
	}
	if (groups_count(groups_needed) > (num_groups - group + 1)) {
		debug("group remaining background traffic with default\n");
		clear_bit(GRP_BACKGROUND, &groups_needed);
	}
	debug("remaining traffic requires %d groups, groups_needed=0x%08x\n",
	      groups_count(groups_needed), groups_needed);

	/* continue through the remaining traffic insts, assigning the new
	 * group queues as required
	 */
	last_group = NULL;
	list_for_each_entry_continue(ti, &active_tis, active_node) {
		int type;

		if (!test_bit(GRP_DEF_FOUND, &groups_needed)) {
			type = GRP_DEFAULT;
		} else if (ti->rule == catchall) {
			type = GRP_DEFAULT;
			/* if we have seen the catchall rule, stop matching
			 * non-default traffic insts as important traffic
			 */
			clear_bit(GRP_IMPORTANT, &groups_needed);
		} else if (test_bit(GRP_IMPORTANT, &groups_needed)) {
			type = GRP_IMPORTANT;
		} else {
			type = GRP_BACKGROUND;
		}

		/* allocate new group */
		if (!last_group || last_group->type != type) {
			if (group + 1 < num_groups)
				group++;
			groups[group].type	= type;
			groups[group].bw	= group_bw[type];
			groups[group].rule	= NULL;
			last_group		= &groups[group];
		}

		traffic_inst_group_assign(ti, &groups[group]);
	}

	pthread_mutex_unlock(&traffic_insts.lock);

	return group;
}

static inline int group_need_new(struct qos_rule *rule,
				 struct qos_rule *last_rule)
{
	debug("rule %s", format_rule(rule));
	debug_cont(", last_rule %s\n", format_rule(last_rule));

	if (!last_rule) {
		trace("  no last rule\n");
		return 1;
	} else if (rule != last_rule && rule->__priority != last_rule->__priority) {
		debug("  last rule or category does not match\n");
		return 1;
	} else if (!rule->combine) {
		debug("  new traffic inst in uncombined rule\n");
		return 1;
	}

	return 0;
}

static int groups_assign(struct qos_group *groups, int num_groups, u64 bw)
{
	struct traffic_inst *ti;
	struct qos_rule *last_rule = NULL;
	u64 maxbw = bw;
	int group = -1;
	unsigned int groups_needed = 0;

	pthread_mutex_lock(&traffic_insts.lock);

	/* assign traffic insts to queue groups */
	list_for_each_entry(ti, &active_tis, active_node) {
		struct qos_rule *rule = ti->rule;
		int new_group = 0;

		if (!atomic_read(&ti->wan_ct_count) ||
		    !qoedcfg.ds_qos_enabled) {
			traffic_inst_group_assign(ti, NULL);
			continue;
		}

		/* determine if we need to allocate a new group */
		new_group = group_need_new(rule, last_rule);
		if (!new_group)
			goto assign_group;

		last_rule = rule;

		/* determine if it's possible to allocate another group */
		if (rule->bw.min > bw) {
			notice("new group requires %llu bps, but only %llu is available\n",
			       rule->bw.min, bw);
			new_group = 0;
		} else if (group + 1 >= num_groups) {
			notice("not enough queues available\n");
			new_group = 0;
		}

		if (!new_group) {
			if (group >= 0)
				group = groups_fit_remaining(groups, num_groups,
							     group, ti, bw,
							     maxbw,
							     groups_needed);
			goto out;
		}

		/* allocate new group */
		group++;
		if (groups[group].rule != rule)
			debug("allocated new group %d\n", group);
		groups[group].rule	= rule;
		groups[group].bw	= rule->bw;
		groups[group].type	= 0;
		if (rule == catchall) {
			groups[group].type = GRP_DEFAULT;
			set_bit(GRP_DEF_FOUND, &groups_needed);
		}

		bw -= rule->bw.min;
		debug("%llu bps remaining\n", bw);

assign_group:
		traffic_inst_group_assign(ti, &groups[group]);
	}

out:
	pthread_mutex_unlock(&traffic_insts.lock);

	return (group + 1);
}

static int traffic_inst_compare(struct list_head *_a, struct list_head *_b)
{
	struct traffic_inst *a = list_entry(_a, struct traffic_inst,
					    active_node);
	struct traffic_inst *b = list_entry(_b, struct traffic_inst,
					    active_node);

	return a->rule->__priority - b->rule->__priority;
}

static void traffic_inst_match(struct traffic_inst *ti)
{
	struct qos_rule *old_rule = ti->rule;

	ti->rule = match_rule(ti);
	if (ti->rule != old_rule) {
		debug("%s rule %s\n", format_traffic_inst_concise(ti),
		      format_rule(ti->rule));
		if (!test_bit(RULE_BW_MIN_BIT, &ti->rule->__set_mask)) {
			notice("rule %p matches, but no bandwidth set\n",
			       ti->rule);
		}

		/* enable LLAPI if we haven't explicitly disabled in from the
		 * UI
		 */
		if (RULE_LL_MASK & ti->rule->__set_mask &&
		    !test_bit(TI_LLAPI_OVERRIDE_BIT, &ti->flags)) {
			set_bit(TI_LLAPI_ENABLED_BIT, &ti->flags);
		}
	}

	put(rule, old_rule);
}

static void traffic_inst_assign(struct traffic_inst *ti, struct qos_queue *q)
{
	struct qos_rule *rule = ti->rule;
	int qid = q ? q->id : KQ_BYPASS_QUEUE;

	if ((q || !qoedcfg.ds_qos_enabled) && ti->ds_queue != qid) {
		ti->ds_queue = qid;
		set_bit(TI_NEEDS_UPDATE_BIT, &ti->flags);
	}

	if (ti->eg_prio != rule->eg_prio) {
		ti->eg_prio = rule->eg_prio;
		set_bit(TI_NEEDS_UPDATE_BIT, &ti->flags);
	}
}

static void traffic_insts_assign(void)
{
	struct traffic_inst *ti;
	struct qos_group *groups = qoscfg.ds.groups;
	int num_queues = qoscfg.ds.num_queues;
	int num_groups;
	int i;

	if (!groups || !num_queues) {
		debug("no queues configured\n");
		return;
	}

	/* 1. assign traffic insts to groups */
	num_groups = groups_assign(groups, num_queues, qoscfg.bw_available);
	debug("allocated %d groups\n", num_groups);

	/* 2. map groups to queues */
	groups_map_queues(groups, num_groups, qoscfg.ds.queues, num_queues);

	/* 3. program qos bandwidth changes if required */
	if (qoscfg.ds.needs_update)
		config_program(&qoscfg.ds);

	/* 4. program queue bandwidths */
	for (i = 0; i < num_groups; i++) {
		if (!groups[i].bw.max)
			groups[i].bw.max = qoscfg.bw_available;
		debug("group %d, queue %d\n", i, groups[i].queue->id);

		queue_set_enabled(groups[i].queue, 1);
		queue_set_bw(groups[i].queue, &groups[i].bw);
	}

	/* 5. update queues with new bandwidth and enabled status */
	for (i = 0; i < num_queues; i++)
		queue_program(&qoscfg.ds.queues[i]);

	/* 6. update traffic insts with new queue assignments */
	list_for_each_entry(ti, &active_tis, active_node)
		traffic_inst_assign(ti, ti->group ? ti->group->queue : NULL);
}

static int traffic_inst_program(struct traffic_inst *ti)
{
	struct conntrack *ct, *tmp;
	int ret = 0, err;

	if (!test_bit(TI_NEEDS_UPDATE_BIT, &ti->flags))
		return 0;

	debug("%s\n", format_traffic_inst(ti));

	list_for_each_entry_safe(ct, tmp, &ti->conntracks, ti_node) {
		if (ct->ti != ti)
			continue;

		/* for each conntrack in traffic inst, program the queue if
		 * changed.
		 */
		err = conntrack_program(ct);
		if (err) {
			warn("ct=%" U64 " failed: %d\n", ct->id, err);
			ret = err;
		}
	}

	if (!ret)
		clear_bit(TI_NEEDS_UPDATE_BIT, &ti->flags);

	return ret;
}

static void traffic_insts_program(void)
{
	struct traffic_inst *ti;

	list_for_each_entry(ti, &active_tis, active_node)
		traffic_inst_program(ti);
}

static void traffic_insts_group(void)
{
	pthread_mutex_lock(&traffic_insts.lock);
	traffic_insts_assign();
	traffic_insts_program();
	pthread_mutex_unlock(&traffic_insts.lock);
	regroup_needed = 0;
}

static void traffic_insts_match(void)
{
	struct traffic_inst *ti;

	pthread_mutex_lock(&traffic_insts.lock);
	list_for_each_entry(ti, &active_tis, active_node)
		traffic_inst_match(ti);
	pthread_mutex_unlock(&traffic_insts.lock);
}

static void traffic_insts_sort(void)
{
	debug("sorting by priority\n");
	pthread_mutex_lock(&traffic_insts.lock);
	list_sort(&active_tis, traffic_inst_compare);
	pthread_mutex_unlock(&traffic_insts.lock);

	resort_needed = 0;
	regroup_needed = 1;
}

static void queue_set_bw(struct qos_queue *q, struct bw *bw)
{
	if (q->bw.min != bw->min) {
		q->bw.min = bw->min;
		q->needs_update = 1;
	}
	if (q->bw.max != bw->max) {
		q->bw.max = bw->max;
		q->needs_update = 1;
	}
}

static void queue_set_enabled(struct qos_queue *q, int enable)
{
	int mask = (1 << KQ_A_QUEUE_STATUS_ENABLED_BIT);

	enable = enable ? mask : 0;
	if ((q->status & mask) != enable) {
		q->status &= ~mask;
		q->status |= enable;
		q->needs_update = 1;
	}
}

static int queue_program(struct qos_queue *q)
{
	int ret;

	if (!q->needs_update)
		return 0;

	info("queue %d bw [%llu %llu]\n", q->id, q->bw.min, q->bw.max);
	ret = kqoe_set_queue(q);
	q->needs_update = 0;

	return ret;
}

static int config_program(struct qos_cfg_dir *c)
{
	int ret;

	if (!c->needs_update)
		return 0;

	info("overall bw [%llu]\n", c->bw.max);
	ret = kqoe_set_config(c);
	c->needs_update = 0;

	return ret;
}

int qos_queue_event(unsigned int evt, void *data)
{
	struct qos_event *e;

	if (evt >= EVT_MAX) {
		err("invalid event %u\n", evt);
		return 0;
	}

	pthread_mutex_lock(&ev_lock);
	e = list_first_entry_or_null(&free_events, struct qos_event, node);
	if (e)
		list_del(&e->node);
	pthread_mutex_unlock(&ev_lock);
	if (!e)
		return -ENOMEM;

	if (evt == EVT_CT_PROGRAM) {
		get(conntrack, data);
		trace("queue EVT_CT_PROGRAM %" U64 "\n",
		      ((struct conntrack *)data)->id);
	} else if (evt == EVT_TI_MATCH) {
		get(traffic_inst, data);
		trace("queue EVT_TI_MATCH %" U64 "\n",
		      ((struct traffic_inst *)data)->id);
	} else if (evt == EVT_TI_RESORT) {
		resort_needed = 1;
		trace("queue EVT_TI_RESORT\n");
	} else if (evt == EVT_TI_REGROUP) {
		regroup_needed = 1;
		trace("queue EVT_TI_REGROUP\n");
	} else if (evt == EVT_TI_PROGRAM) {
		get(traffic_inst, data);
		trace("queue EVT_TI_PROGRAM %" U64 "\n",
		      ((struct traffic_inst *)data)->id);
	}

	e->event = evt;
	e->data = data;

	pthread_mutex_lock(&ev_lock);
	list_add_tail(&e->node, &events);
	pthread_cond_signal(&ev_condition);
	pthread_mutex_unlock(&ev_lock);

	return 0;
}

static void qos_process_event(struct qos_event *e)
{
	switch (e->event) {
	case EVT_CT_PROGRAM:
		trace("EVT_CT_PROGRAM %" U64 "\n",
		      ((struct conntrack *)e->data)->id);
		conntrack_program(e->data);
		put(conntrack, e->data);
		break;
	case EVT_TI_MATCH:
		trace("EVT_TI_MATCH %" U64 "\n",
		      ((struct traffic_inst *)e->data)->id);
		traffic_inst_match(e->data);
		put(traffic_inst, e->data);
		resort_needed = 1;
		break;
	case EVT_TI_MATCH_ALL:
		trace("queue EVT_TI_MATCH_ALL\n");
		traffic_insts_match();
		resort_needed = 1;
		/* fall_through */
	case EVT_TI_RESORT:
		trace("queue EVT_TI_RESORT? %d\n", resort_needed);
		if (!resort_needed)
			break;
		traffic_insts_sort();
		break;
	case EVT_TI_REGROUP:
		trace("queue EVT_TI_REGROUP? %d\n", regroup_needed);
		if (!regroup_needed)
			break;
		traffic_insts_group();
		break;
	case EVT_TI_PROGRAM:
		trace("EVT_TI_PROGRAM %" U64 "\n",
		      ((struct traffic_inst *)e->data)->id);
		traffic_inst_program(e->data);
		put(traffic_inst, e->data);
		break;
	default:
		err("unhandled event %d\n", e->event);
		break;
	}
}

static void *qos_event_thread(void *unused)
{
	struct timespec ts;
	struct qos_event *e;

	pthread_mutex_lock(&ev_lock);

	while (!qoedrt.quit) {
		/* when queued events list is empty, perform the QoS grouping
		 * and queue assignment, then wait for the next events
		 */
		if (list_empty(&events)) {
			pthread_mutex_unlock(&ev_lock);

			if (resort_needed)
				traffic_insts_sort();
			if (regroup_needed)
				traffic_insts_group();
			clock_gettime(CLOCK_REALTIME, &ts);
			ts.tv_sec += 1;

			pthread_mutex_lock(&ev_lock);
			pthread_cond_timedwait(&ev_condition, &ev_lock, &ts);
		} else {
			/* remove event from event list */
			e = list_entry(events.next, struct qos_event, node);
			list_del(&e->node);
			pthread_mutex_unlock(&ev_lock);

			qos_process_event(e);

			pthread_mutex_lock(&ev_lock);
			list_add_tail(&e->node, &free_events);
		}
	}

	pthread_mutex_unlock(&ev_lock);
	return NULL;
}

static const char *short_opts = "+a:d:r:";
static struct option long_opts[] = {
	/* normal arguments */
	{"available",		required_argument,	0,	'a'},
	{"default",		required_argument,	0,	'd'},
	{"rules",		required_argument,	0,	'r'},
	{"no-ds-qos",		no_argument,		0,	'q'},
	{0, 0, 0, 0},
};

void qos_print_help(void)
{
	printf("\n");
	printf("===== QoS options =====\n");
	printf("   -a, --available <bandwidth>\n");
	printf("           Set how much WAN bandwidth is available for the QoS algorithm to\n"
	       "           use when allocating guaranteed bandwidths.\n"
	       "           Default: %" PRIu64 "\n",
	       qoscfg.bw_available);
	printf("   -d, --default <bandwidth>\n");
	printf("           Set how much default bandwidth to give to applications instances\n"
	       "           that are not prioritised. This can be used to override the bandwidth\n"
	       "           set in the rule table.\n");
	printf("   -r, --rules <file>\n");
	printf("           The QoS rules table. If left unspecified, dpid will use the default\n"
	       "           table '%s'.\n",
	       qoscfg.rules_table);
	printf("   --no-ds-qos\n");
	printf("           Disable QoS sorting & queue allocation in downstream (ie, DS service queues).\n");

	printf("\n");
	printf("Bandwidth values are in bits per second (bps).\n");
}

static int check_file(char *file)
{
	struct stat st = {};

	if (!file || !strlen(file))
		return 0;

	if (stat(file, &st)) {
		err("unable to stat file '%s'.\n", file);
		return 1;
	}
	if (!S_ISREG(st.st_mode)) {
		err("'%s' is not a file.\n", file);
		return 1;
	}

	return 0;
}

static int qos_config(int argc, char *argv[])
{
	int ret = 0;

	/* initialize options parsing */
	optind = 1;
	opterr = 0;

	while (!ret) {
		int index = -1;
		int bit = -1;
		int c;

		c = getopt_long(argc, argv, short_opts, long_opts, &index);
		if (c == -1) {
			break;
		} else if (c == '?' || (optarg && optarg[0] == '-')) {
			if (index >= 0 && index < ARRAY_SIZE(long_opts)) {
				err("No parameter passed for argument '%s'\n",
				    long_opts[index].name);
				ret = 1;
			}
		} else if (c == 'a') {
			qoscfg.bw_available = strtoull(optarg, NULL, 0);
			bit = QOSCFG_BW_AVAILABLE_BIT;
		} else if (c == 'd') {
			qoscfg.bw_default = strtoull(optarg, NULL, 0);
			bit = QOSCFG_BW_DEFAULT_BIT;
		} else if (c == 'r') {
			qoscfg.rules_table = optarg;
			bit = QOSCFG_RULES_TABLE_BIT;

			ret = check_file(optarg);
		} else if (c == 'q') {
			qoedcfg.ds_qos_enabled = 0;
		}

		if (bit >= 0)
			set_bit(bit, &qoscfg.__set_mask);
	}

	return ret;
}

static void qos_print_config(void)
{
	notice_cont("--------------------------------\n");
	notice_cont("  QoE Configuration\n");
	notice_cont("--------------------------------\n");
	notice_cont("       Max bandwidth (bps): %llu\n", qoscfg.bw_available);
	notice_cont("   Default bandwidth (bps): %llu\n", catchall->bw.min);
	notice_cont("               # QoS rules: %lu\n", rules.size);
	notice_cont("--------------------------------\n");
}

int qos_init(int argc, char **argv)
{
	pthread_attr_t attr;
	int ret;
	int i;

	/* configuration */
	ret = qos_config(argc, argv);
	if (ret)
		return ret;

	ret = qos_parse_rules(qoscfg.rules_table);
	if (ret)
		return ret;
	sort_rules();

	for (i = 0; i < QOS_FREE_EVENTS; i++) {
		struct qos_event *e = zalloc(sizeof(*e));

		list_add_tail(&e->node, &free_events);
	}

	ret = pthread_cond_init(&ev_condition, NULL);
	if (ret) {
		perror("pthread_cond_init");
		return ret;
	}

	pthread_mutex_lock(&qos_lock);

	/* program configuration */
	qoscfg.ds.bw.max = qoscfg.bw_available;
	qoscfg.ds.needs_update = 1;
	config_program(&qoscfg.ds);
	qos_print_config();

	traffic_insts_group();

	pthread_mutex_unlock(&qos_lock);

	/* start qos thread */
	ret = pthread_attr_init(&attr);
	if (ret) {
		perror("pthread_attr_init");
		return ret;
	}
	ret = pthread_create(&qos_event_tid, &attr, &qos_event_thread, NULL);
	if (ret) {
		perror("pthread_create");
		return ret;
	}

	return 0;
}

void qos_exit(void)
{
	struct qos_event *e, *tmp;

	debug("waiting for qos...\n");
	pthread_mutex_lock(&ev_lock);
	pthread_cond_signal(&ev_condition);
	pthread_mutex_unlock(&ev_lock);

	pthread_join(qos_event_tid, NULL);
	debug("qos exited\n");

	list_for_each_entry_safe(e, tmp, &events, node)
		free(e);

	list_for_each_entry_safe(e, tmp, &free_events, node)
		free(e);
}
