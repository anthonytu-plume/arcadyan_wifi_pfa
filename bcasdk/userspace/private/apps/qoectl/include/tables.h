/******************************************************************************
 *
 * <:copyright-BRCM:2025:proprietary:standard
 *
 *    Copyright (c) 2025 Broadcom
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

#include <netinet/in.h>
#include <compiler.h>
#include <types.h>
#include <list.h>
#include <util.h>

#ifndef ETH_ALEN
#define ETH_ALEN 6
#endif

/* --- types --- */
struct dpi_app {
	u32	id;
	u16	category;
};

struct tcaml {
	u32	cat_id;
	u32	confidence;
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

struct device_dpi {
	u32			id;
	u16			category;
	u16			family;
	u16			os;
	u16			os_class;
	u16			vendor;
};

struct device {
	u64			id;
	u8			mac[ETH_ALEN];
	char			*intf;
	char			*hostname;
	struct device_dpi	dpi;
	struct stats		stats;
	struct hlist_node	node;
};

struct traffic_qos {
	int			queue;
	u8			eg_prio;
	u8			dscp;
	u8			svc_interval;
	u32			data_rate;
};

struct traffic_inst {
	u64			id;
	u64			dev;
	u64			intf;
	struct dpi_app		dpi;
	struct tcaml		tcaml;
	struct list_head	classifications;
	struct traffic_qos	qos;
	struct stats		stats;
	int			is_active;
	int			llapi;
	struct hlist_node	node;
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

struct ct_qos {
	int			queue;
	u8			eg_prio;
	u8			dscp;
	u8			in_tid;
	u8			eg_tid;
};

struct ct_dir {
	u64			interface;
	struct ct_tuple		tuple;
	struct ct_qos		qos;
	struct stats_dir	stats;
};

struct connection {
	u64			id;
	struct ct_dir		orig;
	struct ct_dir		repl;
	u64			device;
	u64			traffic_instance;
	u32			flags;
	struct hlist_node	node;
};

struct classification {
	const char		*classifier;
	const char		*key;
	u64			id;
	struct list_head	node;
};

struct classifier {
	const char		*name;
	struct list_head	node;
};

struct db_entry {
	const char		*classifier;
	const char		*key;
	u64			id;
	const char		*name;
	struct hlist_node	node;
};

struct system_cfg {
	int			dpi_supported;
	int			tcaml_supported;
	struct list_head	supported_classifiers;
};

/* --- variables --- */
extern DECLARE_TABLE(traffic_insts);
extern DECLARE_TABLE(devices);
extern DECLARE_TABLE(connections);
extern DECLARE_TABLE(dbs);
extern struct system_cfg system_cfg;

/* -- functions --- */
struct device *find_device_by_id(u64 id);
struct device *find_or_alloc_device(u64 id);
struct traffic_inst *find_traffic_inst_by_id(u64 id);
struct traffic_inst *find_or_alloc_traffic_inst(u64 id);
struct connection *find_connection_by_id(u64 id);
struct connection *find_or_alloc_connection(u64 id);
void delete_connection(struct connection *ct);
const char *db_to_str(const char *classifier, const char *key, u64 id);
struct db_entry *find_or_alloc_db_entry(const char *classifier,
					const char *key, u64 id,
					const char *name);
struct classification *get_classification(const char *classifier,
					  const char *key,
					  struct list_head *list);

#define for_each_classifier(__name) \
	const char *__name; \
	struct classifier *__entry; \
	list_for_each_entry(system_cfg.supported_classifiers, __entry, node)

#endif /* _TABLES_H */
