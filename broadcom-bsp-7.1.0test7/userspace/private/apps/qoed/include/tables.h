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
#ifndef _TABLES_H
#define _TABLES_H

#include <string.h>
#include <netinet/in.h>
#include <linux/if_ether.h>
#include <list.h>
#include <types.h>
#include <telemetry.h>
#include <refcount.h>
#include <util.h>
#include <classifier.h>

/* --- consts and defines --- */
#define DEV_ID_INVALID		((u64)-1)
#define NDI_ID_INVALID		((u32)-1)

/* --- types --- */
struct bw {
	u64	min;
	u64	max;
};

struct stats_dir {
	u64			pkts;
	u64			bytes;
};

struct stats {
	struct stats_dir	us;
	struct stats_dir	ds;
	struct stats_dir	orig;
	struct stats_dir	repl;
};

enum intf_type {
	INTF_TYPE_ETH,
	INTF_TYPE_PON,
	INTF_TYPE_DSL,
	INTF_TYPE_WIFI,
	INTF_TYPE_LOOPBACK,
	INTF_TYPE_UNKNOWN,
};

static const char * const intf_type_str[] = {
	[INTF_TYPE_ETH] = "ethernet",
	[INTF_TYPE_PON] = "pon",
	[INTF_TYPE_DSL] = "dsl",
	[INTF_TYPE_WIFI] = "wifi",
	[INTF_TYPE_LOOPBACK] = "loopback",
	[INTF_TYPE_UNKNOWN] = "unknown",
};

static inline const char *intf_type_name(int type)
{
	if (type < 0 || type >= (int)ARRAY_SIZE(intf_type_str) ||
	    !intf_type_str[type])
		return "invalid";
	return intf_type_str[type];
}

enum intf_flag_bits {
	INTF_IS_WAN_BIT,
};

struct interface {
	char			*name;
	int			ifindex;
	u8			mac[ETH_ALEN];
	struct in_addr		ipv4;
	struct in6_addr		ipv6;
	int			type;
	unsigned int		flags;		/* internal qoed flags */
	unsigned int		iff_flags;	/* kernel IFF_* flags */
	struct refcount		refcount;
	struct list_head	node;
};

struct llapi_tid_setting {
	u8			tid;
	u8			dir;
	u16			data_rate;
	u8			svc_interval;
	struct list_head	node;
};

struct llapi_dev {
	struct list_head	conntracks;
	struct list_head	settings;
};

struct device {
	u32			ndi_id;
	u8			mac[ETH_ALEN];
	struct in_addr		ip4;
	struct in6_addr		ip6;
	u8			online;
	char			*hostname;
	char			*name;
	char			*intf;
	struct classifier_dev	classifiers;
	u64			actual_dev_id;
	u64			ndi_flags;
	struct stats		stats;
	struct llapi_dev	llapi;
	u64			last_stats_epoch;
	unsigned long		flags;

	unsigned long		__set_mask;
	struct refcount		refcount;
	struct hlist_node	node;
};

enum ti_flags_bits {
	TI_LLAPI_ENABLED_BIT,
	TI_LLAPI_OVERRIDE_BIT,
	TI_NEEDS_UPDATE_BIT,
};

struct qos_rule;
struct qos_group;
struct traffic_inst {
	u64			id;
	struct classifier_app	classifiers;
	struct device		*dev;

	s16			ds_queue;
	u8			eg_prio;

	struct qos_rule		*rule;
	struct qos_group	*group;
	struct stats		stats;
	struct list_head	conntracks;
	unsigned long		wan_ct_count;
	u64			last_stats_epoch;
	unsigned long		flags;

	/* internal */
	struct refcount		refcount;
	struct hlist_node	node;
	struct list_head	active_node;
};

struct ti_change {
	struct classifier_app	classifiers;
	unsigned long		__set_mask;
};

enum ct_direction {
	ORIG,
	REPL,
};

struct ct_tuple_dir {
	union {
		struct in_addr	v4;
		struct in6_addr	v6;
	} ip;
	u16			port;
};

struct ct_tuple {
	u8			family;
	u8			proto;
	struct ct_tuple_dir	src;
	struct ct_tuple_dir	dst;
};

enum ct_dir_flags_bits {
	/* set mask */
	CT_DIR_IFINDEX_BIT,
	CT_DIR_QUEUE_BIT,
	CT_DIR_IN_DSCP_BIT,
	CT_DIR_EG_DSCP_BIT,
	CT_DIR_IN_TID_BIT,
	CT_DIR_EG_TID_BIT,
	/* flags */
	CT_DIR_IS_WAN_BIT,
	CT_DIR_IS_DSCP_NONZERO_BIT,
};

struct ct_dir {
	struct ct_tuple		tuple;
	struct stats_dir	stats;
	struct stats_dir	stats_start;
	int			ifindex;	/* ingress interface */
	u16			queue;
	u8			in_dscp;
	u8			eg_dscp;
	u8			in_tid;
	u8			eg_tid;
	unsigned long		flags;
};

enum conntrack_flags {
	CT_F_RESYNC_DELETE_BIT,
};

struct conntrack {
	u64			id;
	struct ct_dir		orig;
	struct ct_dir		repl;
	struct device		*dev;
	struct traffic_inst	*ti;
	unsigned long		flags;

	/* internal */
	pthread_mutex_t		lock;
	unsigned long		__set_mask;
	struct refcount		refcount;
	struct hlist_node	node;
	struct list_head	ti_node;
	struct list_head	telemetry_node;
	struct list_head	ll_node;
};

struct matcher {
	struct classifier_app	classifiers;
	struct classifier_dev	dev;
	u8			mac[ETH_ALEN];

	/* internal */
	unsigned long		__set_mask;
};

enum rule_bits {
	RULE_COMBINE_BIT,
	RULE_BW_MIN_BIT,
	RULE_BW_MAX_BIT,
	RULE_EG_PRIO_BIT,
	RULE_DATA_RATE_BIT,
	RULE_SVC_INTERVAL_BIT,
	RULE_DSCP_BIT,

	__RULE_MAX_BIT,
};

#define RULE_LL_MASK		((1 << RULE_DATA_RATE_BIT) | \
				 (1 << RULE_SVC_INTERVAL_BIT))

struct qos_rule {
	struct matcher		matcher;

	/* rule action fields */
	unsigned int		combine;
	struct bw		bw;
	u8			eg_prio;
	u16			data_rate; /* in kbps */
	u8			svc_interval;
	u8			dscp;

	/* internal */
	unsigned long		__set_mask;
	unsigned int		__specificity;
	unsigned int		__priority;
	struct refcount		refcount;
	struct list_head	node;
	struct list_head	prio_node;
};

struct subscriptions {
	unsigned int		rate;
	struct timespec		last_ts;
	u8			needs_publish;
	u8			traffic_instances;
	u8			devices;
	u8			connections;
	u8			queues;
	u8			interfaces;
	struct telemetry_cfg	telemetry;
};

enum event_rule_type {
	EVR_TYPE_TRAFFIC_INST,
	EVR_TYPE_DEVICE,
	EVR_TYPE_CONNTRACK,
};

enum event_rule_action {
	EVR_ACT_NEW,
	EVR_ACT_DEL,
};

struct ipc_client;
struct event_rule_matcher {
	enum event_rule_type	type;
	enum event_rule_action	action;
	struct matcher		matcher;
	struct ipc_client	*client;
	struct list_head	node;
};

enum ipc_extra_types {
	IPC_EXTRA_INTF_IGNORE,
};

struct ipc_extra {
	int			type;
	void			*data;
	struct list_head	node;
};

struct ipc_client {
	int			fd;
	struct sockaddr		addr;
	socklen_t		addrlen;
	char			*buf;
	int			alloc_len;
	int			cur;
	struct subscriptions	subscriptions;
	struct list_head	telemetry;
	struct list_head	event_rules;
	struct list_head	extras;
	struct list_head	write_queue;
	unsigned int		write_queue_len;
	void			*ws_data;
	pthread_mutex_t		lock;
	struct refcount		refcount;
	struct list_head	node;
};

struct ipc_tx_msg {
	struct ipc_client	*client;
	void			*buf;
	unsigned int		buflen;
	unsigned int		cur;
	unsigned int		len;
	struct list_head	node;
};

struct ipc_request_result {
	int	ret;
	char	*msg;
};

/* --- variables --- */
extern DECLARE_TABLE(conntracks);
extern DECLARE_TABLE(traffic_insts);
extern DECLARE_TABLE(devices);
extern DECLARE_LIST(rules);
extern DECLARE_LIST(interfaces);
extern DECLARE_LIST_RWLOCK(ipc_clients);
extern struct list_head rules_by_priority;
extern struct list_head active_tis;
extern struct qos_rule *catchall;
extern struct qos_rule default_catchall;

/* --- functions --- */
char *format_device(struct device *entry);
char *format_device_concise(struct device *entry);
struct device *find_device_by_mac(u8 *mac);
struct device *find_device_by_mac_allow_zero(u8 *mac);
struct device *find_device_by_id(u32 id);
struct device *alloc_device(void);
int add_device(struct device *entry);
void rehash_device(struct device *entry);
void delete_device(struct device *entry);
DECLARE_OB_REFCOUNT(device, struct device);

char *format_traffic_inst(struct traffic_inst *entry);
char *format_traffic_inst_concise(struct traffic_inst *entry);
struct traffic_inst *find_traffic_inst_by_id(u64 id);
struct traffic_inst *find_or_alloc_traffic_inst(const struct classifier_app *key,
						struct device *dev);
int traffic_inst_add_conntrack(struct traffic_inst *ti, struct conntrack *ct);
int traffic_inst_remove_conntrack(struct conntrack *ct);
void delete_traffic_inst(struct traffic_inst *entry);
DECLARE_OB_REFCOUNT(traffic_inst, struct traffic_inst);

static inline int __ct_dir_is_wan(unsigned long flags)
{
	return test_bit(CT_DIR_IS_WAN_BIT, &flags);
}

static inline int ct_dir_is_wan(struct ct_dir *ctd)
{
	return __ct_dir_is_wan(ctd->flags);
}

static inline int ct_orig_is_wan(struct conntrack *ct)
{
	return ct_dir_is_wan(&ct->orig);
}

static inline int ct_repl_is_wan(struct conntrack *ct)
{
	return ct_dir_is_wan(&ct->repl);
}

static inline int ct_on_wan(struct conntrack *ct)
{
	return ct_orig_is_wan(ct) || ct_repl_is_wan(ct);
}

static inline int __ct_dir_ignore_ds_qos(unsigned long flags)
{
	return __ct_dir_is_wan(flags) &&
	       test_bit(CT_DIR_IN_DSCP_BIT, &flags) &&
	       test_bit(CT_DIR_IS_DSCP_NONZERO_BIT, &flags);
}

static inline int ct_dir_ignore_ds_qos(struct ct_dir *ctd)
{
	return __ct_dir_ignore_ds_qos(ctd->flags);
}

static inline int ct_ignore_ds_qos(struct conntrack *ct)
{
	return ct_dir_ignore_ds_qos(&ct->orig) ||
	       ct_dir_ignore_ds_qos(&ct->repl);
}

static inline int __ct_dirs_ds_eligible(unsigned long orig_flags,
					unsigned long repl_flags)
{
	return (__ct_dir_is_wan(orig_flags) || __ct_dir_is_wan(repl_flags)) &&
	       !(__ct_dir_ignore_ds_qos(orig_flags) ||
		 __ct_dir_ignore_ds_qos(repl_flags));
}

static inline int ct_dir_ignore_dscp(struct ct_dir *ctd)
{
	return ct_dir_ignore_ds_qos(ctd) ||
	       !test_bit(CT_DIR_IN_DSCP_BIT, &ctd->flags);
}

char *format_conntrack_tuple(struct ct_tuple *entry);
char *format_conntrack_tuple_dir(struct ct_tuple *entry, int dir);
char *format_conntrack(struct conntrack *entry);
char *format_conntrack_concise(struct conntrack *entry);
void add_ct_stats_relative(struct conntrack *ct, struct stats *dest);
void add_ct_stats_absolute(struct conntrack *ct, struct stats *dest);
void restart_ct_stats(struct conntrack *ct);
struct conntrack *find_conntrack(struct ct_tuple *tuple);
struct conntrack *find_conntrack_by_id(u64 id);
struct conntrack *find_or_alloc_conntrack(struct ct_tuple *orig,
					  struct ct_tuple *repl);
int conntrack_change_traffic_inst(struct conntrack *ct,
				  struct ti_change *change);
void delete_conntrack(struct conntrack *entry);
DECLARE_OB_REFCOUNT(conntrack, struct conntrack);

void check_event_rules(void *data, int type, int action);

char *format_rule(struct qos_rule *r);
void add_rule(struct qos_rule *entry, unsigned int priority);
void sort_rules(void);
struct qos_rule *match_rule(struct traffic_inst *ti);
void delete_rule(struct qos_rule *entry);
void clear_rules(void);
DECLARE_OB_REFCOUNT(rule, struct qos_rule);

char *format_interface(struct interface *entry);
char *format_interface_concise(struct interface *entry);
struct interface *find_interface(const char *name);
struct interface *find_interface_by_ifindex(int ifindex);
struct interface *find_or_alloc_interface(const char *name);
void delete_interface(struct interface *entry);
DECLARE_OB_REFCOUNT(interface, struct interface);

struct ipc_client *alloc_ipc_client(int fd, struct sockaddr *addr,
				    socklen_t addrlen);
void delete_ipc_client(struct ipc_client *entry);
DECLARE_OB_REFCOUNT(ipc_client, struct ipc_client);

int tables_init(void);
void tables_exit(void);

#endif /* _TABLES_H */
