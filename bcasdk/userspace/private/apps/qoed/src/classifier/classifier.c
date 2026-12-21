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
#include <stdio.h>
#include <string.h>
#include <json-c/json.h>
#include <compiler.h>
#include <hash.h>
#include <classifier.h>
#include <util.h>

static u64 field_read(const void *base, const struct classifier_field *f)
{
	const void *p = (const char *)base + f->data_offset;

	switch (f->type) {
	case FIELD_U8:	return *(const u8 *)p;
	case FIELD_U16:	return *(const u16 *)p;
	case FIELD_U32:	return *(const u32 *)p;
	case FIELD_U64:	return *(const u64 *)p;
	}
	return 0;
}

unsigned int classifier_hash(const struct classifier_field *fields,
			     int num_fields, const void *data)
{
	unsigned int h = 0;
	int i;

	for (i = 0; i < num_fields; i++) {
		if (!fields[i].is_primary)
			continue;
		h ^= (u32)field_read(data, &fields[i]) * GOLDEN_RATIO_32;
	}
	return h;
}

int classifier_cmp(const struct classifier_field *fields,
		   int num_fields, const void *a, const void *b)
{
	int i;

	for (i = 0; i < num_fields; i++) {
		if (!fields[i].is_primary)
			continue;
		if (field_read(a, &fields[i]) != field_read(b, &fields[i]))
			return 1;
	}
	return 0;
}

int classifier_match(const struct classifier_field *fields, int num_fields,
		     const void *matcher_data, unsigned long set_mask,
		     int bit_offset, const void *ti_data)
{
	int any_set = 0;
	int i;

	for (i = 0; i < num_fields; i++) {
		if (!test_bit(bit_offset + i, &set_mask))
			continue;
		any_set = 1;
		if (field_read(matcher_data, &fields[i]) !=
		    field_read(ti_data, &fields[i]))
			return -1;
	}
	return any_set ? 1 : 0;
}

struct json_object *classifier_to_json(const struct classifier_field *fields,
				       int num_fields, const void *data)
{
	struct json_object *ob;
	int i;

	ob = json_object_new_object();
	for (i = 0; i < num_fields; i++) {
		u64 val = field_read(data, &fields[i]);

		if (fields[i].type == FIELD_U64)
			json_object_object_add(ob, fields[i].key,
					       json_object_new_uint64(val));
		else
			json_object_object_add(ob, fields[i].key,
					       json_object_new_int((int)val));
	}
	return ob;
}

static int
parse_matcher_fields(const char *name, const struct classifier_field *fields,
		     int num_fields, struct json_object *root,
		     void *matcher_data, unsigned long *set_mask, int bit_base)
{
	struct json_object *sub, *token;
	const struct classifier_field *f;
	int i;

	if (!fields || !num_fields)
		return 0;

	if (!json_object_object_get_ex(root, name, &sub))
		return 0;

	for (i = 0; i < num_fields; i++) {
		f = &fields[i];

		if (!json_object_object_get_ex(sub, f->key, &token))
			continue;

		switch (f->type) {
		case FIELD_U8: {
			u8 v = (u8)json_object_get_int(token);

			memcpy((char *)matcher_data + f->data_offset, &v,
			       sizeof(v));
			break;
		}
		case FIELD_U16: {
			u16 v = (u16)json_object_get_int(token);

			memcpy((char *)matcher_data + f->data_offset, &v,
			       sizeof(v));
			break;
		}
		case FIELD_U32: {
			u32 v = (u32)json_object_get_int(token);

			memcpy((char *)matcher_data + f->data_offset, &v,
			       sizeof(v));
			break;
		}
		case FIELD_U64: {
			u64 v = json_object_get_uint64(token);

			memcpy((char *)matcher_data + f->data_offset, &v,
			       sizeof(v));
			break;
		}
		}
		set_bit(bit_base + i, set_mask);
	}
	return 0;
}

static struct json_object
*matcher_fields_to_json(const struct classifier_field *fields,
			int num_fields, const void *matcher_data,
			unsigned long set_mask, int bit_base)
{
	struct json_object *ob = NULL;
	const struct classifier_field *f;
	int i;

	if (!fields)
		return NULL;

	for (i = 0; i < num_fields; i++) {
		f = &fields[i];

		if (!test_bit(bit_base + i, &set_mask))
			continue;

		if (!ob)
			ob = json_object_new_object();

		u64 val = field_read(matcher_data, f);

		if (f->type == FIELD_U64)
			json_object_object_add(ob, f->key,
					       json_object_new_uint64(val));
		else
			json_object_object_add(ob, f->key,
					       json_object_new_int((int)val));
	}

	return ob;
}

const char *classifier_format(const struct classifier_field *fields,
			      int num_fields, const void *data, int concise)
{
	static char __thread buf[256];
	struct field_printer fp = {
		.cur = buf, .sep_start = buf, .separator = ", ", .buf = buf,
	};
	int i;

	for (i = 0; i < num_fields; i++) {
		u64 val = field_read(data, &fields[i]);

		if (fields[i].type == FIELD_U64)
			field_sprintf(&fp, "%s=%" U64, fields[i].key, val);
		else
			field_sprintf(&fp, "%s=%u", fields[i].key, (u32)val);
	}
	return buf;
}

static void build_specificity_for(const struct classifier_field *fields,
				  int num_fields, int bit_base,
				  struct specificity_group *table)
{
	int j;

	for (j = 0; j < num_fields; j++) {
		table[bit_base + j].value = fields[j].specificity;
		table[bit_base + j].group = fields[j].specificity_group;
	}
}

int app_classifier_parse_matcher(const struct app_classifier *mod,
				 struct json_object *root, void *matcher_data,
				 unsigned long *set_mask, int bit_offset)
{
	return parse_matcher_fields(mod->name, mod->fields, mod->num_fields,
				    root, matcher_data, set_mask, bit_offset);
}

struct json_object
*app_classifier_matcher_to_json(const struct app_classifier *mod,
				const void *matcher_data,
				unsigned long set_mask, int bit_offset)
{
	return matcher_fields_to_json(mod->fields, mod->num_fields,
				      matcher_data, set_mask, bit_offset);
}

void app_classifier_build_specificity(struct specificity_group *table)
{
	const struct app_classifier *mod;
	int i;

	for_each_app_classifier(mod, i)
		build_specificity_for(mod->fields, mod->num_fields,
				      mod->bit_base, table);
}

int dev_classifier_parse_matcher(const struct dev_classifier *mod,
				 struct json_object *root, void *matcher_data,
				 unsigned long *set_mask, int bit_base)
{
	return parse_matcher_fields(mod->name, mod->fields, mod->num_fields,
				    root, matcher_data, set_mask, bit_base);
}

struct json_object
*dev_classifier_matcher_to_json(const struct dev_classifier *mod,
				const void *matcher_data,
				unsigned long set_mask, int bit_base)
{
	return matcher_fields_to_json(mod->fields, mod->num_fields,
				      matcher_data, set_mask, bit_base);
}

void dev_classifier_build_specificity(struct specificity_group *table)
{
	const struct dev_classifier *mod;
	int i;

	for_each_dev_classifier(mod, i)
		build_specificity_for(mod->fields, mod->num_fields,
				      mod->bit_base, table);
}
