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
#include <list.h>
#include <hashtable.h>
#include <util.h>
#include <tables.h>

DEFINE_TABLE(devices,		3);
DEFINE_TABLE(traffic_insts,	6);
DEFINE_TABLE(connections,	8);
DEFINE_TABLE(dbs,		8);
struct system_cfg system_cfg = {
	.supported_classifiers =
		LIST_HEAD_INIT(system_cfg.supported_classifiers),
};

/* --- functions --- */
static struct device *__find_device_by_id(u64 id)
{
	struct device *entry;

	table_for_each_possible(devices, entry, node, id) {
		if (entry->id == id)
			return entry;
	}

	return NULL;
}

struct device *find_device_by_id(u64 id)
{
	struct device *entry;

	pthread_mutex_lock(&devices.lock);
	entry = __find_device_by_id(id);
	pthread_mutex_unlock(&devices.lock);

	return entry;
}

struct device *find_or_alloc_device(u64 id)
{
	struct device *entry;

	pthread_mutex_lock(&devices.lock);
	entry = __find_device_by_id(id);
	if (entry)
		goto out;
	entry = zalloc(sizeof(*entry));
	if (!entry)
		goto out;

	entry->id = id;
	INIT_HLIST_NODE(&entry->node);
	table_add(&entry->node, id, devices);
	devices.size++;

out:
	pthread_mutex_unlock(&devices.lock);

	return entry;
}

static struct traffic_inst *__find_traffic_inst_by_id(u64 id)
{
	struct traffic_inst *entry;

	table_for_each_possible(traffic_insts, entry, node, id) {
		if (entry->id == id)
			return entry;
	}

	return NULL;
}

struct traffic_inst *find_traffic_inst_by_id(u64 id)
{
	struct traffic_inst *entry;

	pthread_mutex_lock(&traffic_insts.lock);
	entry = __find_traffic_inst_by_id(id);
	pthread_mutex_unlock(&traffic_insts.lock);

	return entry;
}

struct traffic_inst *find_or_alloc_traffic_inst(u64 id)
{
	struct traffic_inst *entry;

	pthread_mutex_lock(&traffic_insts.lock);
	entry = __find_traffic_inst_by_id(id);
	if (entry)
		goto out;
	entry = zalloc(sizeof(*entry));
	if (!entry)
		goto out;

	entry->id = id;
	INIT_LIST_HEAD(&entry->classifications);
	INIT_HLIST_NODE(&entry->node);
	table_add(&entry->node, id, traffic_insts);
	traffic_insts.size++;

out:
	pthread_mutex_unlock(&traffic_insts.lock);

	return entry;
}

static struct connection *__find_connection_by_id(u64 id)
{
	struct connection *entry;

	table_for_each_possible(connections, entry, node, id) {
		if (entry->id == id)
			return entry;
	}

	return NULL;
}

struct connection *find_connection_by_id(u64 id)
{
	struct connection *entry;

	pthread_mutex_lock(&connections.lock);
	entry = __find_connection_by_id(id);
	pthread_mutex_unlock(&connections.lock);

	return entry;
}

struct connection *find_or_alloc_connection(u64 id)
{
	struct connection *entry;

	pthread_mutex_lock(&connections.lock);
	entry = __find_connection_by_id(id);
	if (entry)
		goto out;
	entry = zalloc(sizeof(*entry));
	if (!entry)
		goto out;

	entry->id = id;
	entry->orig.qos.queue = -1;
	entry->orig.qos.eg_prio = 2;
	entry->orig.qos.in_tid = -1;
	entry->orig.qos.eg_tid = -1;
	entry->repl.qos.queue = -1;
	entry->repl.qos.eg_prio = 2;
	entry->repl.qos.in_tid = -1;
	entry->repl.qos.eg_tid = -1;
	INIT_HLIST_NODE(&entry->node);
	table_add(&entry->node, id, connections);
	connections.size++;

out:
	pthread_mutex_unlock(&connections.lock);

	return entry;
}

void delete_connection(struct connection *ct)
{
	pthread_mutex_lock(&connections.lock);
	hlist_del(&ct->node);
	pthread_mutex_unlock(&connections.lock);

	free(ct);
}

static int hash_db_entry(const char *classifier, const char *key, u64 id)
{
	int hash = 0, tmp;
	int i;

	for (i = 0; i < strlen(classifier) && i < 8; i++) {
		tmp = (hash << 24) | classifier[i];
		hash = hash ^ tmp;
	}
	for (i = 0; i < strlen(key) && i < 8; i++) {
		tmp = (hash << 24) | key[i];
		hash = hash ^ tmp;
	}

	hash = hash ^ (int)(id >> 32) ^ (int)(id & 0xFFFFFFFF);

	return hash;
}

static struct db_entry *__find_db_entry(const char *classifier,
					const char *key, u64 id)
{
	struct db_entry *entry;
	int hash = hash_db_entry(classifier, key, id);

	table_for_each_possible(dbs, entry, node, hash) {
		if (id != entry->id)
			continue;
		if (strcmp_nulls(classifier, entry->classifier))
			continue;
		if (strcmp_nulls(key, entry->key))
			continue;

		return entry;
	}

	return NULL;
}

const char *db_to_str(const char *classifier, const char *key, u64 id)
{
	struct db_entry *entry;

	pthread_mutex_lock(&dbs.lock);
	entry = __find_db_entry(classifier, key, id);
	pthread_mutex_unlock(&dbs.lock);

	return entry ? entry->name : NULL;
}

struct db_entry *find_or_alloc_db_entry(const char *classifier,
					const char *key, u64 id,
					const char *name)
{
	struct db_entry *entry;
	int hash;

	pthread_mutex_lock(&dbs.lock);
	entry = __find_db_entry(classifier, key, id);
	if (entry)
		goto out;

	entry = zalloc(sizeof(*entry));
	if (!entry)
		goto out;

	entry->id = id;
	entry->classifier = strdup(classifier);
	entry->key = strdup(key);
	entry->name = strdup(name);

	hash = hash_db_entry(classifier, key, id);
	INIT_HLIST_NODE(&entry->node);
	table_add(&entry->node, hash, dbs);
	dbs.size++;

out:
	pthread_mutex_unlock(&dbs.lock);

	return entry;
}

struct classification *get_classification(const char *classifier,
					  const char *key,
					  struct list_head *list)
{
	struct classification *c;

	list_for_each_entry(c, list, node) {
		if (strcmp_nulls(classifier, c->classifier))
			continue;
		if (strcmp_nulls(key, c->key))
			continue;

		return c;
	}

	return NULL;
}
