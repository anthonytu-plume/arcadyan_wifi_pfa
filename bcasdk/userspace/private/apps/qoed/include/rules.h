/******************************************************************************
 *
 * <:copyright-BRCM:2026:proprietary:standard
 *
 *    Copyright (c) 2026 Broadcom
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
#ifndef _RULES_H
#define _RULES_H

#include <stddef.h>
#include <yaml.h>
#include <list.h>

struct rule_parser_state;

struct rule_parser_entry {
	void			*data;
	unsigned long		*mask;
	struct list_head	node;

	const char		*name;
	const char		*key;
	int			start;
	int			end;
	unsigned long		offset;
	int			bit;
	int			(*on_start)(struct rule_parser_state *s,
					    struct rule_parser_entry *e,
					    yaml_event_t *event);
	int			(*on_end)(struct rule_parser_state *s,
					  struct rule_parser_entry *e,
					  yaml_event_t *event);
	struct rule_parser_entry	*events[];
};

#define RULE_SCALAR_ENTRY(__key, __hdlr, __bit, __field) \
	&(struct rule_parser_entry) { \
		.name = __key, \
		.key = __key, \
		.start = YAML_SCALAR_EVENT, \
		.end = YAML_SCALAR_EVENT, \
		.on_end = __hdlr, \
		.bit = __bit, \
		.offset = offsetof(struct qos_rule, __field), \
	}

int rules_parse_u8(struct rule_parser_state *s, struct rule_parser_entry *e,
		   yaml_event_t *event);
int rules_parse_u16(struct rule_parser_state *s, struct rule_parser_entry *e,
		    yaml_event_t *event);
int rules_parse_u32(struct rule_parser_state *s, struct rule_parser_entry *e,
		    yaml_event_t *event);
int rules_parse_u64(struct rule_parser_state *s, struct rule_parser_entry *e,
		    yaml_event_t *event);
int rules_parse_s8(struct rule_parser_state *s, struct rule_parser_entry *e,
		   yaml_event_t *event);
int rules_parse_s16(struct rule_parser_state *s, struct rule_parser_entry *e,
		    yaml_event_t *event);
int rules_parse_s32(struct rule_parser_state *s, struct rule_parser_entry *e,
		    yaml_event_t *event);
int rules_parse_s64(struct rule_parser_state *s, struct rule_parser_entry *e,
		    yaml_event_t *event);
int rules_parse_uint(struct rule_parser_state *s,
		     struct rule_parser_entry *e, yaml_event_t *event);
int rules_parse_int(struct rule_parser_state *s, struct rule_parser_entry *e,
		    yaml_event_t *event);
int rules_parse_bool(struct rule_parser_state *s,
		     struct rule_parser_entry *e, yaml_event_t *event);
int rules_parse_mac(struct rule_parser_state *s, struct rule_parser_entry *e,
		    yaml_event_t *event);

#endif /* _RULES_H */
