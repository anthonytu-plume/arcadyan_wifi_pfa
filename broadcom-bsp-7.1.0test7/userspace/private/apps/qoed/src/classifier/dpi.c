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
#include <compiler.h>
#include <classifier.h>
#include <time.h>
#include <json-c/json.h>
#include <dpictl_api.h>
#include <netlink/netfilter/ct.h>
#include <qoed_local.h>
#include <rules.h>
#include <util.h>

/* --- functions --- */
static unsigned int dpi_hash(const void *data)
{
	const struct dpi_app *d = data;

	return d->id;
}

static int dpi_cmp(const void *a, const void *b)
{
	const struct dpi_app *da = a, *db = b;

	return da->id != db->id;
}

static struct json_object *dpi_to_json(const void *data)
{
	const struct dpi_app *d = data;
	struct json_object *ob;

	ob = json_object_new_object();
	json_object_object_add(ob, "app_id", json_object_new_int(d->id));
	json_object_object_add(ob, "category",
			       json_object_new_int(d->category));

	return ob;
}

static const char *dpi_app_format(const void *data, int concise)
{
	static char __thread buf[128];
	const struct dpi_app *d = data;
	char *name;

	if (concise) {
		snprintf(buf, sizeof(buf), "app=0x%x", d->id);
	} else {
		name = dpictl_get_name(d->id, db_app);
		snprintf(buf, sizeof(buf), "app=0x%x (%s)", d->id, name);
		free(name);
	}

	return buf;
}

static void dpi_fill_db(struct json_object *root, char *key, int db_type)
{
	struct json_object *arr;
	struct dc_table *table;
	struct dc_id_name_map *entry;
	int i;

	table = dpictl_get_db(db_type);
	if (!table)
		return;

	arr = json_object_new_array();
	json_object_object_add(root, key, arr);

	entry = (struct dc_id_name_map *)table->data;
	for (i = 0; i < table->entries; i++) {
		struct json_object *data = json_object_new_object();

		json_object_object_add(data, "id",
				       json_object_new_int(entry[i].id));
		json_object_object_add(data, "name",
				       json_object_new_string(entry[i].name));
		json_object_array_add(arr, data);
	}

	for (i = 0; i < table->entries; i++)
		free(entry[i].name);
	free(table);
}

static void dpi_get_db(struct json_object *parent)
{
	struct json_object *ob;

	ob = json_object_new_object();

	dpi_fill_db(ob, "app_id", db_app);
	dpi_fill_db(ob, "app_category", db_appcat);
	dpi_fill_db(ob, "device_id", db_dev);
	dpi_fill_db(ob, "device_category", db_dev_category);
	dpi_fill_db(ob, "device_family", db_dev_family);
	dpi_fill_db(ob, "device_os", db_dev_os);
	dpi_fill_db(ob, "device_os_class", db_dev_os_class);
	dpi_fill_db(ob, "device_vendor", db_dev_vendor);

	json_object_object_add(parent, "dpi", ob);
}

void dpi_update_ti_from_netlink(struct nfnl_ct *nfct, struct ti_change *change)
{
	if (!nfnl_ct_test_dpi_app_id(nfct))
		return;

	change->classifiers.dpi.id = nfnl_ct_get_dpi_app_id(nfct);
	change->classifiers.dpi.category =
		(change->classifiers.dpi.id >> 24) & 0xFF;
	set_bit(APP_CLASSIFIER_DPI, &change->__set_mask);

	debug("dpi app_id=0x%x category=%u from NL\n",
	      change->classifiers.dpi.id, change->classifiers.dpi.category);
}

static const struct classifier_field dpi_app_fields[] = {
	{
		.key			= "app_id",
		.description		= "DPI Application",
		.type			= FIELD_U32,
		.data_offset		= offsetof(struct dpi_app, id),
		.is_primary		= 1,
		.specificity		= 90,
		.specificity_group	= 0,
	},
	{
		.key			= "app_cat",
		.description		= "DPI Application Category",
		.type			= FIELD_U16,
		.data_offset		= offsetof(struct dpi_app, category),
		.specificity		= 50,
		.specificity_group	= 0,
	},
};

const struct app_classifier dpi_app_classifier = {
	.name		= "dpi",
	.display	= "DPI",
	.fields		= dpi_app_fields,
	.num_fields	= ARRAY_SIZE(dpi_app_fields),
	.bit_base	= MATCHER_BIT_DPI_APP_ID,
	.hash		= dpi_hash,
	.cmp		= dpi_cmp,
	.to_json	= dpi_to_json,
	.format		= dpi_app_format,
	.get_db		= dpi_get_db,
};

static struct json_object *dpi_dev_to_json(const void *data)
{
	const struct dpi_dev *d = data;
	struct json_object *ob;

	ob = json_object_new_object();
	json_object_object_add(ob, "id", json_object_new_int(d->id));
	json_object_object_add(ob, "category", json_object_new_int(d->cat));
	json_object_object_add(ob, "family", json_object_new_int(d->family));
	json_object_object_add(ob, "os", json_object_new_int(d->os));
	json_object_object_add(ob, "os_class", json_object_new_int(d->os_class));
	json_object_object_add(ob, "vendor", json_object_new_int(d->vendor));
	json_object_object_add(ob, "prio", json_object_new_int(d->prio));

	return ob;
}

static void append_dpi_field(struct field_printer *fp, const char *key,
			     u32 id, int db_type, int concise)
{
	char *name = concise ? NULL : dpictl_get_name(id, db_type);

	if (name) {
		field_sprintf(fp, "%s=0x%x (%s)", key, id, name);
		free(name);
	} else {
		field_sprintf(fp, "%s=0x%x", key, id);
	}
}

static const char *dpi_dev_format(const void *data, int concise)
{
	static char __thread buf[256];
	struct field_printer fp = {
		.cur = buf, .sep_start = buf, .separator = " ", .buf = buf,
	};
	const struct dpi_dev *d = data;

	append_dpi_field(&fp, "dev", d->id, db_dev, concise);
	if (concise)
		return buf;

	append_dpi_field(&fp, "cat", d->cat, db_dev_category, concise);
	append_dpi_field(&fp, "fam", d->family, db_dev_family, concise);
	append_dpi_field(&fp, "vendor", d->vendor, db_dev_vendor, concise);
	append_dpi_field(&fp, "os", d->os, db_dev_os, concise);
	append_dpi_field(&fp, "os_class", d->os_class, db_dev_os_class, concise);

	return buf;
}

/* prio is excluded from rule matching */
static const struct classifier_field dpi_dev_fields[] = {
	{
		.key			= "dev_id",
		.description		= "DPI Device",
		.type			= FIELD_U32,
		.data_offset		= offsetof(struct dpi_dev, id),
		.is_primary		= 1,
		.specificity		= 90,
		.specificity_group	= 2,
	},
	{
		.key			= "dev_cat",
		.description		= "DPI Device Category",
		.type			= FIELD_U16,
		.data_offset		= offsetof(struct dpi_dev, cat),
		.specificity		= 20,
		.specificity_group	= 2,
	},
	{
		.key			= "dev_family",
		.description		= "DPI Device Family",
		.type			= FIELD_U16,
		.data_offset		= offsetof(struct dpi_dev, family),
		.specificity		= 20,
		.specificity_group	= 2,
	},
	{
		.key			= "dev_vendor",
		.description		= "DPI Device Vendor",
		.type			= FIELD_U16,
		.data_offset		= offsetof(struct dpi_dev, vendor),
		.specificity		= 20,
		.specificity_group	= 2,
	},
	{
		.key			= "dev_os",
		.description		= "DPI Device OS",
		.type			= FIELD_U16,
		.data_offset		= offsetof(struct dpi_dev, os),
		.specificity		= 20,
		.specificity_group	= 2,
	},
	{
		.key			= "dev_os_class",
		.description		= "DPI Device OS Class",
		.type			= FIELD_U16,
		.data_offset		= offsetof(struct dpi_dev, os_class),
		.specificity		= 20,
		.specificity_group	= 2,
	},
};

const struct dev_classifier dpi_dev_classifier = {
	.name			= "dpi",
	.fields			= dpi_dev_fields,
	.num_fields		= ARRAY_SIZE(dpi_dev_fields),
	.specificity_group	= 2,
	.bit_base		= MATCHER_BIT_DPI_DEV_ID,
	.to_json		= dpi_dev_to_json,
	.format			= dpi_dev_format,
};

struct rule_parser_entry dpi_app_yaml_entry = {
	.name	= "dpi_app_entry",
	.key	= "dpi",
	.start	= YAML_MAPPING_START_EVENT,
	.end	= YAML_MAPPING_END_EVENT,
	.events = {
		RULE_SCALAR_ENTRY("app_id", rules_parse_u32,
				  MATCHER_BIT_DPI_APP_ID,
				  matcher.classifiers.dpi.id),
		RULE_SCALAR_ENTRY("app_cat", rules_parse_u16,
				  MATCHER_BIT_DPI_APP_CAT,
				  matcher.classifiers.dpi.category),
		NULL
	},
};

struct rule_parser_entry dpi_dev_yaml_entry = {
	.name	= "dpi_dev_entry",
	.key	= "dpi",
	.start	= YAML_MAPPING_START_EVENT,
	.end	= YAML_MAPPING_END_EVENT,
	.events = {
		RULE_SCALAR_ENTRY("dev_id", rules_parse_u16,
				  MATCHER_BIT_DPI_DEV_ID,
				  matcher.dev.dpi.id),
		RULE_SCALAR_ENTRY("dev_cat", rules_parse_u16,
				  MATCHER_BIT_DPI_DEV_CAT,
				  matcher.dev.dpi.cat),
		RULE_SCALAR_ENTRY("dev_family", rules_parse_u16,
				  MATCHER_BIT_DPI_DEV_FAMILY,
				  matcher.dev.dpi.family),
		RULE_SCALAR_ENTRY("dev_vendor", rules_parse_u16,
				  MATCHER_BIT_DPI_DEV_VENDOR,
				  matcher.dev.dpi.vendor),
		RULE_SCALAR_ENTRY("dev_os", rules_parse_u16,
				  MATCHER_BIT_DPI_DEV_OS,
				  matcher.dev.dpi.os),
		RULE_SCALAR_ENTRY("dev_os_class", rules_parse_u16,
				  MATCHER_BIT_DPI_DEV_OS_CLASS,
				  matcher.dev.dpi.os_class),
		NULL
	},
};
