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
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <linux/types.h>
#include <yaml.h>
#include <qoed_local.h>
#include <util.h>
#include <rules.h>

/* --- types and constants --- */
#define YAML_MAX_STATE	(YAML_MAPPING_END_EVENT + 1)
#define YAML_FAILURE	0
#define YAML_SUCCESS	1

struct rule_parser_state {
	yaml_parser_t		yaml_parser;
	struct qos_rule		*matcher;
	struct qos_rule		actions;
	struct list_head	matchers;
	struct list_head	stack;
	int			done;
};

/* --- variables --- */
static int priority;

/* ----- functions ----- */
#define DEFINE_PARSER(name, type, converter) \
	int name(struct rule_parser_state *s, struct rule_parser_entry *e, \
		 yaml_event_t *event) \
	{ \
		char *val = (char *)event->data.scalar.value; \
		type data; \
		\
		trace("parse: %s, data %p, offset %lu, size %zu, bit %d, mask %p\n", \
		      val, e->data, e->offset, sizeof(data), e->bit, \
		      e->mask); \
		\
		if (!val || !strlen(val)) { \
			warn("no value to parse\n"); \
			return 0; \
		} \
		\
		data = converter(val, NULL, 0); \
		memcpy(e->data + e->offset, &data, sizeof(data)); \
		set_bit(e->bit, e->mask); \
		return 0; \
	}
DEFINE_PARSER(rules_parse_u8,	u8,		strtoul);
DEFINE_PARSER(rules_parse_u16,	u16,		strtoul);
DEFINE_PARSER(rules_parse_u32,	u32,		strtoul);
DEFINE_PARSER(rules_parse_u64,	u64,		strtoull);
DEFINE_PARSER(rules_parse_s8,	s8,		strtol);
DEFINE_PARSER(rules_parse_s16,	s16,		strtol);
DEFINE_PARSER(rules_parse_s32,	s32,		strtol);
DEFINE_PARSER(rules_parse_s64,	s64,		strtoll);
DEFINE_PARSER(rules_parse_uint,	unsigned int,	strtoul);
DEFINE_PARSER(rules_parse_int,	int,		strtol);

int rules_parse_bool(struct rule_parser_state *s, struct rule_parser_entry *e,
		     yaml_event_t *event)
{
	char *val = (char *)event->data.scalar.value;
	u8 data = 0;

	trace("%s", val);

	if (!val || !strlen(val))
		return 0;
	if (!strcmp(val, "0") || !strcmp(val, "false") ||
	    !strcmp(val, "FALSE") || !strcmp(val, "False") ||
	    !strcmp(val, "no") || !strcmp(val, "NO") || !strcmp(val, "No")) {
		memcpy(e->data + e->offset, &data, sizeof(data));
		set_bit(e->bit, e->mask);
	} else if (!strcmp(val, "1") || !strcmp(val, "true") ||
		   !strcmp(val, "TRUE") || !strcmp(val, "True") ||
		   !strcmp(val, "yes") || !strcmp(val, "YES") ||
		   !strcmp(val, "Yes")) {
		data = 1;
		memcpy(e->data + e->offset, &data, sizeof(data));
		set_bit(e->bit, e->mask);
	} else {
		warn("unexpected boolean value: %s\n", val);
	}

	return 0;
}

int rules_parse_mac(struct rule_parser_state *s, struct rule_parser_entry *e,
		    yaml_event_t *event)
{
	char *val = (char *)event->data.scalar.value;
	u8 m[6];

	trace("%s", val);

	if (!val || !strlen(val))
		return 0;

	if (ptomac(val, m)) {
		err("unable to parse mac: %s\n", val);
		return 1;
	}

	memcpy(e->data + e->offset, m, sizeof(m));
	set_bit(e->bit, e->mask);

	return 0;
}

/* --- yaml structure defined by parser entries --- */
struct rule_parser_entry bw_parser_entry = {
	.name = "bw_entry",
	.key = "bw",
	.start = YAML_MAPPING_START_EVENT,
	.end = YAML_MAPPING_END_EVENT,
	.events = {
		RULE_SCALAR_ENTRY("min", rules_parse_u64, RULE_BW_MIN_BIT,
				  bw.min),
		RULE_SCALAR_ENTRY("max", rules_parse_u64, RULE_BW_MAX_BIT,
				  bw.max),
		NULL
	},
};

static int actions_start(struct rule_parser_state *s,
			 struct rule_parser_entry *e, yaml_event_t *event)
{
	trace("\n");

	memset(&s->actions, 0, sizeof(s->actions));

	e->data = &s->actions;
	e->mask = &s->actions.__set_mask;

	return 0;
}

struct rule_parser_entry actions_entry = {
	.name = "actions_entry",
	.key = "actions",
	.start = YAML_MAPPING_START_EVENT,
	.end = YAML_MAPPING_END_EVENT,
	.on_start = actions_start,
	.events = {
		&bw_parser_entry,
		RULE_SCALAR_ENTRY("eg_prio", rules_parse_u8, RULE_EG_PRIO_BIT,
				  eg_prio),
		RULE_SCALAR_ENTRY("combine", rules_parse_bool,
				  RULE_COMBINE_BIT, combine),
		RULE_SCALAR_ENTRY("svc_interval", rules_parse_u8,
				  RULE_SVC_INTERVAL_BIT, svc_interval),
		RULE_SCALAR_ENTRY("data_rate", rules_parse_u16,
				  RULE_DATA_RATE_BIT, data_rate),
		RULE_SCALAR_ENTRY("dscp", rules_parse_u8, RULE_DSCP_BIT,
				  dscp),
		NULL
	},
};

static int matcher_start(struct rule_parser_state *s,
			 struct rule_parser_entry *e, yaml_event_t *event)
{
	s->matcher = zalloc(sizeof(*s->matcher));
	INIT_LIST_HEAD(&s->matcher->node);

	e->data = &s->matcher->matcher;
	e->mask = &s->matcher->matcher.__set_mask;

	trace("e->data %p, e->mask %p\n", e->data, e->mask);

	return 0;
}

static int matcher_end(struct rule_parser_state *s,
		       struct rule_parser_entry *e, yaml_event_t *event)
{
	trace("\n");

	if (!s->matcher) {
		err("matcher was NULL");
		return -1;
	}

	list_del(&s->matcher->node);
	list_add_tail(&s->matcher->node, &s->matchers);

	return 0;
}

#define _APP_YAML(lower, ...) &lower##_app_yaml_entry,
#define _DEV_YAML(lower, ...) &lower##_dev_yaml_entry,

struct rule_parser_entry matcher_entry = {
	.name = "matcher_entry",
	.start = YAML_MAPPING_START_EVENT,
	.end = YAML_MAPPING_END_EVENT,
	.on_start = matcher_start,
	.on_end = matcher_end,
	.events = {
		RULE_SCALAR_ENTRY("mac", rules_parse_mac, MATCHER_MAC_BIT,
				  matcher.mac),
		FOREACH_APP_CLASSIFIER(_APP_YAML)
		FOREACH_DEV_CLASSIFIER(_DEV_YAML)
		NULL
	},
};

struct rule_parser_entry matchers_entry = {
	.name = "matchers_entry",
	.key = "matchers",
	.start = YAML_SEQUENCE_START_EVENT,
	.end = YAML_SEQUENCE_END_EVENT,
	.events = {
		&matcher_entry,
		NULL
	},
};

static int rule_end(struct rule_parser_state *s, struct rule_parser_entry *e,
		    yaml_event_t *event)
{
	struct qos_rule *r, *tmp;
	struct qos_rule *a = &s->actions;
	int had_matchers = !list_empty(&s->matchers);

	trace("\n");

	/* drop matchers whose only fields were unsupported classifiers: they
	 * parsed to an empty match mask and would otherwise masquerade as
	 * catchall rules
	 */
	list_for_each_entry_safe(r, tmp, &s->matchers, node) {
		if (r->matcher.__set_mask)
			continue;
		info("ignoring matcher with no supported classifier fields\n");
		list_del(&r->node);
		free(r);
	}

	/* a true catchall has no matchers section at all; if the section was
	 * present but every matcher was unsupported, drop the whole rule
	 */
	if (had_matchers && list_empty(&s->matchers)) {
		warn("ignoring rule %d: only unsupported classifier matchers\n",
		     priority);
		goto done;
	}

	/* if we had no matchers, but valid actions, allocate an empty matcher
	 * to use as the new rule
	 */
	if (list_empty(&s->matchers) && a->__set_mask) {
		s->matcher = zalloc(sizeof(*s->matcher));
		INIT_LIST_HEAD(&s->matcher->node);
		list_add_tail(&s->matcher->node, &s->matchers);
	}

	list_for_each_entry_safe(r, tmp, &s->matchers, node) {
		r->combine = a->combine;
		r->bw = a->bw;
		r->eg_prio = a->eg_prio;
		r->data_rate = a->data_rate;
		r->svc_interval = a->svc_interval;
		r->dscp = a->dscp;

		r->__set_mask |= a->__set_mask;

		list_del(&r->node);
		add_rule(r, priority);
	}

done:
	priority++;
	return 0;
}

struct rule_parser_entry rule_entry = {
	.name = "rule_entry",
	.start = YAML_MAPPING_START_EVENT,
	.end = YAML_MAPPING_END_EVENT,
	.on_end = rule_end,
	.events = {
		&matchers_entry,
		&actions_entry,
		NULL
	},
};

struct rule_parser_entry rules_entry = {
	.name = "rules_entry",
	.key = "rules",
	.start = YAML_SEQUENCE_START_EVENT,
	.end = YAML_SEQUENCE_END_EVENT,
	.events = {
		&rule_entry,
		NULL
	},
};

struct rule_parser_entry document_parser_entry = {
	.name = "document_entry",
	.start = YAML_DOCUMENT_START_EVENT,
	.end = YAML_DOCUMENT_END_EVENT,
	.events = {
		&rules_entry,
		NULL
	},
};

static void parser_stack_enter(struct rule_parser_state *s,
			       struct rule_parser_entry *e)
{
	struct rule_parser_entry *cur =
		list_first_entry_or_null(&s->stack, struct rule_parser_entry,
					 node);
	struct rule_parser_entry *new_entry;
	struct rule_parser_entry *sub;
	size_t size = sizeof(*new_entry) + sizeof(sub);
	int i;

	trace("%s\n", e->name);

	for (i = 0; e->events[i]; i++) {
		sub = e->events[i];
		size += sizeof(sub);
	}

	new_entry = zalloc(size);
	memcpy(new_entry, e, size);

	/* copy from previous entry */
	if (cur) {
		new_entry->data = cur->data;
		new_entry->mask = cur->mask;
	}

	INIT_LIST_HEAD(&new_entry->node);
	list_add(&new_entry->node, &s->stack);
}

static void parser_stack_exit(struct rule_parser_entry *e)
{
	if (!e)
		return;

	trace("%s\n", e->name);

	list_del(&e->node);
	free(e);
}

static const char * const __event2str[] = {
	[YAML_NO_EVENT]			= "NO_EVENT",
	[YAML_STREAM_START_EVENT]	= "STREAM_START",
	[YAML_STREAM_END_EVENT]		= "STREAM_END",
	[YAML_DOCUMENT_START_EVENT]	= "DOCUMENT_START",
	[YAML_DOCUMENT_END_EVENT]	= "DOCUMENT_END",
	[YAML_ALIAS_EVENT]		= "ALIAS",
	[YAML_SCALAR_EVENT]		= "SCALAR",
	[YAML_SEQUENCE_START_EVENT]	= "SEQ_START",
	[YAML_SEQUENCE_END_EVENT]	= "SEQ_END",
	[YAML_MAPPING_START_EVENT]	= "MAP_START",
	[YAML_MAPPING_END_EVENT]	= "MAP_END",
};

static const char *event2str(int event)
{
	if (event >= 0 && event < ARRAY_SIZE(__event2str))
		return __event2str[event];
	return "INVALID";
}

static char *event_get_val(yaml_event_t *event)
{
	if (event->type != YAML_SCALAR_EVENT &&
	    event->type != YAML_ALIAS_EVENT)
		return NULL;
	return (char *)event->data.scalar.value;
}

static int skip_value(struct rule_parser_state *s)
{
	yaml_event_t ev;
	int depth = 0;
	int ret;

	/* consume exactly one value: a lone scalar, or a balanced
	 * map/seq subtree of any depth
	 */
	do {
		ret = yaml_parser_parse(&s->yaml_parser, &ev);
		if (ret == YAML_FAILURE)
			return -1;

		switch (ev.type) {
		case YAML_MAPPING_START_EVENT:
		case YAML_SEQUENCE_START_EVENT:
			depth++;
			break;
		case YAML_MAPPING_END_EVENT:
		case YAML_SEQUENCE_END_EVENT:
			depth--;
			break;
		default:
			break;
		}
		yaml_event_delete(&ev);
	} while (depth > 0);

	return 0;
}

static int consume_yaml_event(struct rule_parser_state *s,
			      yaml_event_t *event)
{
	struct rule_parser_entry *e;
	struct rule_parser_entry *sub;
	char *val = event_get_val(event);
	int ret = 0;
	int i;

	trace("event %s | %s\n", event2str(event->type), val);

	if (event->type == YAML_STREAM_START_EVENT)
		return 0;

	if (event->type == YAML_STREAM_END_EVENT) {
		s->done = 1;
		return 0;
	}

check_event_with_current_parser:
	e = list_first_entry_or_null(&s->stack, struct rule_parser_entry,
				     node);
	if (!e) {
		err("no parser entry to continue yaml parsing\n");
		return -1;
	}

	/* catch start and end events for this entry */
	if (event->type == e->end) {
		trace("matched end for %s\n", e->name);
		if (e->on_end)
			ret = e->on_end(s, e, event);

		parser_stack_exit(e);
		goto out;
	} else if (event->type == e->start) {
		trace("matched start for %s\n", e->name);
		if (e->on_start)
			ret = e->on_start(s, e, event);
		e->on_start = NULL;
		goto out;
	} else if (e->key && val && strcmp(e->key, val) == 0) {
		trace("matched key for %s\n", e->name);
		goto out;
	}

	/* attempt to match event to sub-entry */
	for (i = 0; e->events[i]; i++) {
		sub = e->events[i];
		if (!sub->start)
			sub->start = YAML_SCALAR_EVENT;

		if (sub->key && val) {
			if (strcmp(sub->key, val))
				continue;
			trace("matched sub entry key %s\n", sub->name);
			parser_stack_enter(s, sub);
			goto out;
		} else if (event->type == sub->start) {
			trace("matched sub entry %s\n", sub->name);
			parser_stack_enter(s, sub);
			goto check_event_with_current_parser;
		}
	}

	/* for unhandled events, log or error */
	switch (event->type) {
	case YAML_NO_EVENT:
		break;
	case YAML_SCALAR_EVENT:
		warn("skipping unknown key: %s\n", val);
		ret = skip_value(s);
		break;
	default:
		err("unhandled yaml event %s\n", event2str(event->type));
		ret = -1;
		break;
	}

out:
	return ret;
}

int qos_parse_rules(char *filename)
{
	struct rule_parser_state s = {};
	struct rule_parser_entry *e;
	yaml_event_t event;
	FILE *f;
	int ret = 0;

	INIT_LIST_HEAD(&s.matchers);
	INIT_LIST_HEAD(&s.stack);
	parser_stack_enter(&s, &document_parser_entry);

	f = fopen(filename, "rb");
	if (!f) {
		if (test_bit(QOSCFG_RULES_TABLE_BIT, &qoscfg.__set_mask)) {
			err("could not open qos rules file '%s'\n", filename);
			return -1;
		}
		return 0;
	}

	ret = yaml_parser_initialize(&s.yaml_parser);
	if (ret != 1) {
		err("yaml_parser_initialize() failed: %d\n", ret);
		ret = -1;
		goto out_close_file;
	}
	yaml_parser_set_input_file(&s.yaml_parser, f);

	ret = 0;
	while (!ret && !s.done) {
		ret = yaml_parser_parse(&s.yaml_parser, &event);
		if (ret == YAML_FAILURE) {
			err("yaml_parser_parse error\n");
			ret = -EINVAL;
			goto out;
		}

		ret = consume_yaml_event(&s, &event);

		yaml_event_delete(&event);
	}

	ret = 0;

out:
	/* clean parser entry stack */
	while (!list_empty(&s.stack)) {
		e = list_first_entry(&s.stack, struct rule_parser_entry, node);
		parser_stack_exit(e);
	}

	yaml_parser_delete(&s.yaml_parser);

out_close_file:
	fclose(f);

	return ret;
}
