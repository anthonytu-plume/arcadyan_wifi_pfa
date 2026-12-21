/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2026:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
************************************************************************/

#ifdef BUILD_NEO_BDK

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <stdarg.h>
#include <inttypes.h>

#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "cms_log.h"
#include "wifi_md_amxb.h"
#include "wifi_md_zbus.h"
#include "bcm_zbus_intf.h"
#include "bcm_ubus_intf.h"
#include "libubus.h"
#include "libubox/blobmsg.h"
#include "libubox/blobmsg_json.h"
#include <stdbool.h>

#include <amxc/amxc.h>
#include <amxp/amxp_signal.h>
#include <amxp/amxp_slot.h>
#include <amxd/amxd_types.h>
#include <amxb/amxb.h>

#define WLMDM_UBUS_URI_DEFAULT "ubus:"
#define WLMDM_DEFAULT_TIMEOUT 5
#define PROXY_GET_VALUE_MAX   4096
#define WMD_PATH_BUF 512
#define WMD_PARAM_NAMES_MAX_DEPTH 128

#define WMD_DBG(...) //printf("[wifi_md_amxb2] " __VA_ARGS__)

static int wmd_snprintf_ok(char *buf, size_t sz, const char *fmt, ...)
{
	va_list ap;
	int n;

	if (!buf || sz == 0)
		return 0;
	va_start(ap, fmt);
	n = vsnprintf(buf, sz, fmt, ap);
	va_end(ap);
	return (n >= 0 && (size_t)n < sz);
}

typedef struct {
	const char *fullpath_prefix;
	const char *amxb_prefix;
} wmd_path_map_t;

static const wmd_path_map_t wmd_path_map_table[] = {
	{ "Device.WiFi", "WiFi" },
	{ "Device.QoS",  "QoS"  }
};

bool wmd_fullpath_to_amxb_path(const char *fullpath, char *out, size_t out_len)
{
	if (!fullpath || !out || out_len == 0)
		return false;

	for (size_t i = 0; i < sizeof(wmd_path_map_table) / sizeof(wmd_path_map_table[0]); i++)
	{
		const wmd_path_map_t *map = &wmd_path_map_table[i];
		size_t full_len = strlen(map->fullpath_prefix);

		if (strncmp(fullpath, map->fullpath_prefix, full_len) == 0)
		{
			if (fullpath[full_len] == '\0')
				return wmd_snprintf_ok(out, out_len, "%s", map->amxb_prefix);
			if (fullpath[full_len] == '.')
				return wmd_snprintf_ok(out, out_len, "%s.%s", map->amxb_prefix, fullpath + full_len + 1);
		}
	}

	return wmd_snprintf_ok(out, out_len, "%s", fullpath);
}

bool wmd_amxb_path_to_fullpath(const char *amxb_path, char *out, size_t out_len)
{
	if (!amxb_path || !out || out_len == 0)
		return false;

	for (size_t i = 0; i < sizeof(wmd_path_map_table) / sizeof(wmd_path_map_table[0]); i++)
	{
		const wmd_path_map_t *map = &wmd_path_map_table[i];
		size_t amxb_len = strlen(map->amxb_prefix);

		if (strcmp(amxb_path, map->amxb_prefix) == 0)
			return wmd_snprintf_ok(out, out_len, "%s", map->fullpath_prefix);

		if (strncmp(amxb_path, map->amxb_prefix, amxb_len) == 0 && amxb_path[amxb_len] == '.')
			return wmd_snprintf_ok(out, out_len, "%s.%s", map->fullpath_prefix, amxb_path + amxb_len + 1);
	}

	return wmd_snprintf_ok(out, out_len, "%s", amxb_path);
}

static int wmd_amxb_status_to_bcmret(int amxb_status)
{
	return (amxb_status == AMXB_STATUS_OK) ? BCMRET_SUCCESS : BCMRET_INTERNAL_ERROR;
}

static const char *wmd_last_dot(const char *path)
{
	return strrchr(path, '.');
}

/* TR-181 leaf -> object path without trailing dot (same rules as wifi_md_amxb path_to_object). */
static void wmd_path_to_object(const char *path, char *object_buf, size_t object_size)
{
	const char *last = wmd_last_dot(path);

	if (!last || object_size == 0)
	{
		if (object_size > 0)
			object_buf[0] = '\0';
		return;
	}
	{
		size_t len = (size_t)(last - path);

		if (len >= object_size)
			len = object_size - 1;
		memcpy(object_buf, path, len);
		object_buf[len] = '\0';
	}
}

static const amxc_var_t *wmd_amxb_object_result_params(const amxc_var_t *var)
{
	const amxc_var_t *v = var;
	uint32_t type_id;

	if (!v)
		return NULL;
	type_id = amxc_var_type_of(v);
	if (type_id == AMXC_VAR_ID_LIST)
	{
		amxc_var_t *first = amxc_var_get_index(v, 0, AMXC_VAR_FLAG_DEFAULT);

		return first ? wmd_amxb_object_result_params(first) : NULL;
	}
	if (type_id == AMXC_VAR_ID_HTABLE)
	{
		const amxc_htable_t *ht = amxc_var_constcast(amxc_htable_t, v);
		amxc_htable_it_t *it;

		if (!ht || amxc_htable_size(ht) == 0)
			return NULL;
		if (amxc_htable_size(ht) == 1)
		{
			it = amxc_htable_get_first(ht);
			if (it)
			{
				amxc_var_t *val = amxc_var_from_htable_it(it);

				if (val && amxc_var_type_of(val) == AMXC_VAR_ID_HTABLE)
					return val;
			}
		}
		return v;
	}
	return NULL;
}

static void wmd_amxb_key_trim_trailing_dot(const char *key, char *buf, size_t buf_size)
{
	size_t len;

	if (!key || buf_size == 0)
		return;
	len = strlen(key);
	while (len > 0 && key[len - 1] == '.')
		len--;
	if (len >= buf_size)
		len = buf_size - 1;
	memcpy(buf, key, len);
	buf[len] = '\0';
}

static int wmd_amxb_scalar_to_type_and_value(const amxc_var_t *var,
                                             char *type_name_out,
                                             size_t type_name_size,
                                             char *value_out,
                                             size_t value_out_size);

static void wmd_amxb_append_htable_params_recursive(struct blob_buf *buf,
                                                    const amxc_htable_t *ht,
                                                    const char *base_fullpath)
{
	char type_name[32];
	char value_str[PROXY_GET_VALUE_MAX];
	char param_fullpath[WMD_PATH_BUF];
	char next_base[WMD_PATH_BUF];
	char key_buf[256];
	const char *key;
	size_t base_len = strlen(base_fullpath);
	const char *base_tr181 = (base_len >= 7 && strncmp(base_fullpath, "Device.", 7) == 0)
		? base_fullpath + 7 : NULL;
	size_t base_tr181_len = base_tr181 ? strlen(base_tr181) : 0;

	if (base_len >= sizeof(param_fullpath))
		return;
	amxc_htable_iterate(it, ht)
	{
		void *table_cookie;
		const char *k;
		int use_device_plus_key;
		uint32_t type_id;

		key = amxc_htable_it_get_key(it);
		amxc_var_t *val = amxc_var_from_htable_it(it);

		if (!key || !val)
			continue;
		wmd_amxb_key_trim_trailing_dot(key, key_buf, sizeof(key_buf));
		k = key_buf;
		use_device_plus_key = (base_tr181_len > 0 && strncmp(k, base_tr181, base_tr181_len) == 0);
		type_id = amxc_var_type_of(val);
		if (type_id == AMXC_VAR_ID_HTABLE)
		{
			const amxc_htable_t *nested = amxc_var_constcast(amxc_htable_t, val);

			if (nested)
			{
				if (use_device_plus_key)
					snprintf(next_base, sizeof(next_base), "Device.%s.", k);
				else
					snprintf(next_base, sizeof(next_base), "%s%s%s.",
					         base_fullpath, (base_len > 0 && base_fullpath[base_len - 1] == '.') ? "" : ".", k);
				next_base[sizeof(next_base) - 1] = '\0';
				wmd_amxb_append_htable_params_recursive(buf, nested, next_base);
			}
			continue;
		}
		if (type_id == AMXC_VAR_ID_LIST)
		{
			amxc_var_t *first = amxc_var_get_index(val, 0, AMXC_VAR_FLAG_DEFAULT);

			if (first && amxc_var_type_of(first) == AMXC_VAR_ID_HTABLE)
			{
				const amxc_htable_t *nested = amxc_var_constcast(amxc_htable_t, first);

				if (nested)
				{
					if (use_device_plus_key)
						snprintf(next_base, sizeof(next_base), "Device.%s.", k);
					else
						snprintf(next_base, sizeof(next_base), "%s%s%s.",
						         base_fullpath, (base_len > 0 && base_fullpath[base_len - 1] == '.') ? "" : ".", k);
					next_base[sizeof(next_base) - 1] = '\0';
					wmd_amxb_append_htable_params_recursive(buf, nested, next_base);
				}
			}
			continue;
		}
		if (use_device_plus_key)
			snprintf(param_fullpath, sizeof(param_fullpath), "Device.%s", k);
		else
			snprintf(param_fullpath, sizeof(param_fullpath), "%s%s%s",
			         base_fullpath, (base_len > 0 && base_fullpath[base_len - 1] == '.') ? "" : ".", k);
		param_fullpath[sizeof(param_fullpath) - 1] = '\0';
		{
			size_t flen = strlen(param_fullpath);

			if (flen > 0 && param_fullpath[flen - 1] == '.')
				param_fullpath[flen - 1] = '\0';
		}
		type_name[0] = '\0';
		value_str[0] = '\0';
		(void)wmd_amxb_scalar_to_type_and_value(val, type_name, sizeof(type_name), value_str, sizeof(value_str));
		if (type_name[0] == '\0')
			snprintf(type_name, sizeof(type_name), "string");
		table_cookie = blobmsg_open_table(buf, NULL);
		blobmsg_add_string(buf, "fullpath", param_fullpath);
		blobmsg_add_string(buf, "type", type_name);
		blobmsg_add_string(buf, "value", value_str);
		blobmsg_add_string(buf, "profile", "");
		blobmsg_add_u8(buf, "writable", 0);
		blobmsg_add_u8(buf, "isPassword", 0);
		blobmsg_close_table(buf, table_cookie);
	}
}

static void wmd_amxb_append_object_params_to_blob(struct blob_buf *buf,
                                                   const amxc_var_t *result,
                                                   const char *base_fullpath)
{
	const amxc_var_t *params = wmd_amxb_object_result_params(result);
	const amxc_htable_t *ht;

	if (!params || amxc_var_type_of(params) != AMXC_VAR_ID_HTABLE)
		return;
	ht = amxc_var_constcast(amxc_htable_t, params);
	wmd_amxb_append_htable_params_recursive(buf, ht, base_fullpath);
}

static const char *wmd_amxb_type_id_to_name(uint32_t type_id)
{
	switch (type_id)
	{
	case AMXC_VAR_ID_BOOL: return "boolean";
	case AMXC_VAR_ID_CSTRING:
	case AMXC_VAR_ID_CSV_STRING:
	case AMXC_VAR_ID_SSV_STRING: return "string";
	case AMXC_VAR_ID_INT8:
	case AMXC_VAR_ID_INT16:
	case AMXC_VAR_ID_INT32:
	case AMXC_VAR_ID_INT64: return "int";
	case AMXC_VAR_ID_UINT8:
	case AMXC_VAR_ID_UINT16:
	case AMXC_VAR_ID_UINT32:
	case AMXC_VAR_ID_UINT64: return "unsignedInt";
	case AMXC_VAR_ID_FLOAT:
	case AMXC_VAR_ID_DOUBLE: return "string";
	case AMXC_VAR_ID_NULL: return "string";
	default: return "string";
	}
}

static int wmd_amxb_scalar_to_type_and_value(const amxc_var_t *var,
                                             char *type_name_out,
                                             size_t type_name_size,
                                             char *value_out,
                                             size_t value_out_size)
{
	uint32_t type_id;
	amxc_var_t tmp;
	int r;

	if (!var || !type_name_out || !value_out || type_name_size == 0 || value_out_size == 0)
		return -1;
	type_id = amxc_var_type_of(var);
	snprintf(type_name_out, type_name_size, "%s", wmd_amxb_type_id_to_name(type_id));
	switch (type_id)
	{
	case AMXC_VAR_ID_BOOL:
		snprintf(value_out, value_out_size, "%s", amxc_var_constcast(bool, var) ? "true" : "false");
		return 0;
	case AMXC_VAR_ID_CSTRING:
	case AMXC_VAR_ID_CSV_STRING:
	case AMXC_VAR_ID_SSV_STRING:
		{
			const char *s = amxc_var_constcast(cstring_t, var);

			snprintf(value_out, value_out_size, "%s", s ? s : "");
		}
		return 0;
	case AMXC_VAR_ID_INT8:
		snprintf(value_out, value_out_size, "%d", (int)amxc_var_constcast(int8_t, var));
		return 0;
	case AMXC_VAR_ID_INT16:
		snprintf(value_out, value_out_size, "%d", (int)amxc_var_constcast(int16_t, var));
		return 0;
	case AMXC_VAR_ID_INT32:
		snprintf(value_out, value_out_size, "%" PRId32, amxc_var_constcast(int32_t, var));
		return 0;
	case AMXC_VAR_ID_INT64:
		snprintf(value_out, value_out_size, "%" PRId64, amxc_var_constcast(int64_t, var));
		return 0;
	case AMXC_VAR_ID_UINT8:
		snprintf(value_out, value_out_size, "%u", (unsigned int)amxc_var_constcast(uint8_t, var));
		return 0;
	case AMXC_VAR_ID_UINT16:
		snprintf(value_out, value_out_size, "%u", (unsigned int)amxc_var_constcast(uint16_t, var));
		return 0;
	case AMXC_VAR_ID_UINT32:
		snprintf(value_out, value_out_size, "%" PRIu32, amxc_var_constcast(uint32_t, var));
		return 0;
	case AMXC_VAR_ID_UINT64:
		snprintf(value_out, value_out_size, "%" PRIu64, amxc_var_constcast(uint64_t, var));
		return 0;
	case AMXC_VAR_ID_FLOAT:
	case AMXC_VAR_ID_DOUBLE:
		snprintf(value_out, value_out_size, "%g", amxc_var_dyncast(double, var));
		return 0;
	case AMXC_VAR_ID_NULL:
		value_out[0] = '\0';
		return 0;
	default:
		amxc_var_init(&tmp);
		r = amxc_var_convert(&tmp, var, AMXC_VAR_ID_CSTRING);
		if (r == 0)
		{
			const char *s = amxc_var_constcast(cstring_t, &tmp);

			snprintf(value_out, value_out_size, "%s", s ? s : "");
			amxc_var_clean(&tmp);
			return 0;
		}
		amxc_var_clean(&tmp);
		value_out[0] = '\0';
		return 0;
	}
}

static const amxc_var_t *wmd_amxb_result_leaf(const amxc_var_t *var, const char *parameter_path)
{
	uint32_t type_id;

	if (!var)
		return NULL;
	type_id = amxc_var_type_of(var);
	if (type_id == AMXC_VAR_ID_LIST)
	{
		amxc_var_t *first = amxc_var_get_index(var, 0, AMXC_VAR_FLAG_DEFAULT);

		return first ? wmd_amxb_result_leaf(first, parameter_path) : NULL;
	}
	if (type_id == AMXC_VAR_ID_HTABLE)
	{
		amxc_var_t *val = NULL;
		const char *last_dot_p = wmd_last_dot(parameter_path);
		const char *param_name = last_dot_p ? last_dot_p + 1 : parameter_path;

		val = amxc_var_get_key(var, param_name, AMXC_VAR_FLAG_DEFAULT);
		if (!val && parameter_path && parameter_path[0])
			val = amxc_var_get_key(var, parameter_path, AMXC_VAR_FLAG_DEFAULT);
		if (!val)
		{
			const amxc_htable_t *ht = amxc_var_constcast(amxc_htable_t, var);

			if (ht && amxc_htable_size(ht) == 1)
			{
				amxc_htable_it_t *it = amxc_htable_get_first(ht);

				if (it)
					val = amxc_var_from_htable_it(it);
			}
		}
		return val ? wmd_amxb_result_leaf(val, parameter_path) : NULL;
	}
	return var;
}

/* object path for describe/get-style ops: ensure trailing '.' when it names an object */
static void wmd_amxb_object_path_for_op(const char *amxb_in, char *out, size_t out_len)
{
	size_t len;

	if (!amxb_in || !out || out_len == 0)
	{
		if (out && out_len)
			out[0] = '\0';
		return;
	}
	len = strlen(amxb_in);
	if (len > 0 && amxb_in[len - 1] == '.')
		wmd_snprintf_ok(out, out_len, "%s", amxb_in);
	else
		wmd_snprintf_ok(out, out_len, "%s.", amxb_in);
}

static int wmd_amxb_describe_find_access(const amxc_var_t *param_entry, uint16_t *access_out)
{
	const amxc_var_t *attrs;
	const amxc_var_t *ro;
	bool is_ro = false;

	if (!param_entry || !access_out)
		return -1;
	attrs = amxc_var_get_key(param_entry, "attributes", AMXC_VAR_FLAG_DEFAULT);
	if (attrs && amxc_var_type_of(attrs) == AMXC_VAR_ID_HTABLE)
	{
		ro = amxc_var_get_key(attrs, "read-only", AMXC_VAR_FLAG_DEFAULT);
		if (ro && amxc_var_type_of(ro) == AMXC_VAR_ID_BOOL)
			is_ro = amxc_var_constcast(bool, ro);
	}
	*access_out = is_ro ? (uint16_t)1 : (uint16_t)0;
	return 0;
}

static const amxc_var_t *wmd_describe_first_entry_params(const amxc_var_t *dret, const amxc_var_t **params_out)
{
	const amxc_var_t *root = dret;
	const amxc_var_t *first = NULL;
	const amxc_var_t *params = NULL;

	if (!dret || !params_out)
		return NULL;
	*params_out = NULL;
	if (amxc_var_type_of(root) == AMXC_VAR_ID_LIST)
	{
		first = amxc_var_get_index(root, 0, AMXC_VAR_FLAG_DEFAULT);
		if (!first)
			return NULL;
		root = first;
	}
	if (amxc_var_type_of(root) == AMXC_VAR_ID_HTABLE)
	{
		params = amxc_var_get_key(root, "parameters", AMXC_VAR_FLAG_DEFAULT);
		if (params && amxc_var_type_of(params) == AMXC_VAR_ID_HTABLE)
		{
			*params_out = params;
			return root;
		}
	}
	return NULL;
}

/* Object path with trailing '.' for amxb_describe; if @a amxb_path is a leaf param, set *leaf_param_out. */
static int wmd_amxb_object_dot_for_describe(const char *amxb_path, char *obj_dot, size_t obj_sz,
                                            const char **leaf_param_out)
{
	size_t len;

	if (!amxb_path || !obj_dot || obj_sz == 0 || !leaf_param_out)
		return -1;
	*leaf_param_out = NULL;
	len = strlen(amxb_path);
	if (len == 0)
		return -1;
	if (amxb_path[len - 1] == '.')
	{
		snprintf(obj_dot, obj_sz, "%s", amxb_path);
		obj_dot[obj_sz - 1] = '\0';
		return 0;
	}
	{
		const char *lastd = strrchr(amxb_path, '.');

		if (!lastd || lastd == amxb_path)
			return -1;
		snprintf(obj_dot, obj_sz, "%.*s.", (int)(lastd - amxb_path), amxb_path);
		obj_dot[obj_sz - 1] = '\0';
		*leaf_param_out = lastd + 1;
	}
	return 0;
}

/* Unwrap amxb_describe() result to the object description htable (handles LIST wrapper). */
static const amxc_var_t *wmd_describe_unwrap_to_htable(const amxc_var_t *dret)
{
	const amxc_var_t *root = dret;

	if (!root)
		return NULL;
	if (amxc_var_type_of(root) == AMXC_VAR_ID_LIST)
	{
		root = amxc_var_get_index(dret, 0, AMXC_VAR_FLAG_DEFAULT);
		if (!root)
			return NULL;
	}
	if (amxc_var_type_of(root) != AMXC_VAR_ID_HTABLE)
		return NULL;
	return root;
}

static void wmd_param_names_add_blob_row(struct blob_buf *bb, const char *amxb_path,
					 const char *type_str, uint8_t writable)
{
	char full[WMD_PATH_BUF];
	void *tbl;

	if (!bb || !amxb_path || !type_str)
		return;
	if (!wmd_amxb_path_to_fullpath(amxb_path, full, sizeof(full)))
	{
		WMD_DBG("param_names_add_row: amxb_to_fullpath fail amxb=\"%s\"\n", amxb_path);
		return;
	}
	tbl = blobmsg_open_table(bb, NULL);
	blobmsg_add_string(bb, "fullpath", full);
	blobmsg_add_string(bb, "type", type_str);
	blobmsg_add_string(bb, "profile", "");
	blobmsg_add_u8(bb, "writable", writable);
	blobmsg_add_u8(bb, "isPassword", 0);
	blobmsg_close_table(bb, tbl);
	WMD_DBG("param_names_add_row: fullpath=%s type=%s writable=%u\n", full, type_str,
	        (unsigned)writable);
}

/* amxd uses variant type ids as type_name (e.g. cstring_t); map to TR-181-style labels for clients */
static void wmd_param_names_normalize_type_name(char *buf, size_t sz)
{
	if (!buf || sz == 0 || buf[0] == '\0')
		return;
	if (strcmp(buf, "cstring_t") == 0 || strcmp(buf, "csv_string_t") == 0 || strcmp(buf, "ssv_string_t") == 0)
		wmd_snprintf_ok(buf, sz, "string");
	else if (strcmp(buf, "uint8_t") == 0 || strcmp(buf, "uint16_t") == 0 ||
		 strcmp(buf, "uint32_t") == 0 || strcmp(buf, "uint64_t") == 0)
		wmd_snprintf_ok(buf, sz, "unsignedInt");
	else if (strcmp(buf, "int8_t") == 0 || strcmp(buf, "int16_t") == 0 ||
		 strcmp(buf, "int32_t") == 0 || strcmp(buf, "int64_t") == 0)
		wmd_snprintf_ok(buf, sz, "int");
	else if (strcmp(buf, "bool") == 0)
		wmd_snprintf_ok(buf, sz, "boolean");
	else if (strcmp(buf, "double") == 0 || strcmp(buf, "float") == 0)
		wmd_snprintf_ok(buf, sz, "string");
}

static void wmd_param_names_type_writable_from_pentry(const amxc_var_t *pentry,
						      char *type_out, size_t type_sz,
						      uint8_t *writable_out)
{
	const amxc_var_t *tnv;
	const char *tn;
	uint16_t access = 0;

	if (!type_out || type_sz == 0 || !writable_out)
		return;
	type_out[0] = '\0';
	*writable_out = 0;
	if (!pentry)
	{
		wmd_snprintf_ok(type_out, type_sz, "string");
		return;
	}
	tnv = amxc_var_get_key(pentry, "type_name", AMXC_VAR_FLAG_DEFAULT);
	tn = NULL;
	if (tnv && amxc_var_type_of(tnv) == AMXC_VAR_ID_CSTRING)
		tn = amxc_var_constcast(cstring_t, tnv);
	if (tn && tn[0])
		wmd_snprintf_ok(type_out, type_sz, "%s", tn);
	else
		wmd_snprintf_ok(type_out, type_sz, "string");
	wmd_param_names_normalize_type_name(type_out, type_sz);
	(void)wmd_amxb_describe_find_access(pentry, &access);
	*writable_out = (access == 0) ? 1 : 0;
}

/*
 * On a multi-instance *template* (amxd type_name "template"), describe.parameters are
 * instance parameter *definitions* — TR-181 paths must be Radio.{i}.Param, not Radio.Param.
 */
static bool wmd_describe_object_is_template(const amxc_var_t *root)
{
	const amxc_var_t *tn;
	const char *stype;

	if (!root)
		return false;
	tn = amxc_var_get_key(root, "type_name", AMXC_VAR_FLAG_DEFAULT);
	if (!tn || amxc_var_type_of(tn) != AMXC_VAR_ID_CSTRING)
		return false;
	stype = amxc_var_constcast(cstring_t, tn);
	return (stype && strcmp(stype, "template") == 0);
}

/*
 * Walk one object (amxb path ending with '.') using _describe only (no _list).
 * next_level_only: if true, do not recurse into child object/instance paths.
 */
static int wmd_param_names_describe_walk(amxb_bus_ctx_t *bus, struct blob_buf *bb,
					 const char *parent_amxb_dot, bool next_level_only,
					 unsigned depth)
{
	amxc_var_t dret;
	int st;
	const amxc_var_t *root;
	const amxc_var_t *params;
	const amxc_var_t *objs;
	const amxc_var_t *inst;
	const amxc_htable_t *pht;
	uint32_t i;
	char child[WMD_PATH_BUF];
	size_t plen;

	if (!bus || !bb || !parent_amxb_dot)
		return -1;
	if (depth >= WMD_PARAM_NAMES_MAX_DEPTH)
	{
		WMD_DBG("param_names_walk: max depth %u at %s\n", WMD_PARAM_NAMES_MAX_DEPTH, parent_amxb_dot);
		return 0;
	}
	plen = strlen(parent_amxb_dot);
	if (plen == 0 || parent_amxb_dot[plen - 1] != '.')
	{
		WMD_DBG("param_names_walk: bad parent (need trailing dot) \"%s\"\n", parent_amxb_dot);
		return -1;
	}

	WMD_DBG("param_names_walk: depth=%u describe \"%s\" next_level_only=%d\n", depth, parent_amxb_dot,
	        next_level_only ? 1 : 0);
	amxc_var_init(&dret);
	st = amxb_describe(bus, parent_amxb_dot,
			   AMXB_FLAG_PARAMETERS | AMXB_FLAG_OBJECTS | AMXB_FLAG_INSTANCES,
			   &dret, WLMDM_DEFAULT_TIMEOUT);
	if (st != AMXB_STATUS_OK)
	{
		WMD_DBG("param_names_walk: amxb_describe FAIL st=%d path=%s\n", st, parent_amxb_dot);
		amxc_var_clean(&dret);
		return -1;
	}
	root = wmd_describe_unwrap_to_htable(&dret);
	if (!root)
	{
		WMD_DBG("param_names_walk: unwrap describe failed path=%s\n", parent_amxb_dot);
		amxc_var_clean(&dret);
		return -1;
	}

	{
		bool template_obj = wmd_describe_object_is_template(root);

		if (template_obj)
			WMD_DBG("param_names_walk: template object \"%s\" — skip parameters at template path\n",
			        parent_amxb_dot);

		params = amxc_var_get_key(root, "parameters", AMXC_VAR_FLAG_DEFAULT);
		if (!template_obj && params && amxc_var_type_of(params) == AMXC_VAR_ID_HTABLE)
		{
			pht = amxc_var_constcast(amxc_htable_t, params);
			amxc_htable_iterate(hit, pht)
			{
				const char *pname = amxc_htable_it_get_key(hit);
				amxc_var_t *pentry = amxc_var_from_htable_it(hit);
				char type_buf[64];
				uint8_t wr;

				if (!pname || !pentry)
					continue;
				if (!wmd_snprintf_ok(child, sizeof(child), "%s%s", parent_amxb_dot, pname))
					continue;
				wmd_param_names_type_writable_from_pentry(pentry, type_buf, sizeof(type_buf), &wr);
				wmd_param_names_add_blob_row(bb, child, type_buf, wr);
			}
		}
	}

	objs = amxc_var_get_key(root, "objects", AMXC_VAR_FLAG_DEFAULT);
	if (objs && amxc_var_type_of(objs) == AMXC_VAR_ID_LIST)
	{
		for (i = 0;; i++)
		{
			amxc_var_t *cv = amxc_var_get_index(objs, i, AMXC_VAR_FLAG_DEFAULT);
			const char *oname;

			if (!cv)
				break;
			oname = amxc_var_constcast(cstring_t, cv);
			if (!oname || !oname[0])
				continue;
			if (!wmd_snprintf_ok(child, sizeof(child), "%s%s.", parent_amxb_dot, oname))
				continue;
			wmd_param_names_add_blob_row(bb, child, "object", 0);
			if (!next_level_only &&
			    wmd_param_names_describe_walk(bus, bb, child, false, depth + 1) != 0)
				WMD_DBG("param_names_walk: subtree skip after fail child=%s\n", child);
		}
	}

	inst = amxc_var_get_key(root, "instances", AMXC_VAR_FLAG_DEFAULT);
	if (inst && amxc_var_type_of(inst) == AMXC_VAR_ID_LIST)
	{
		for (i = 0;; i++)
		{
			amxc_var_t *cv = amxc_var_get_index(inst, i, AMXC_VAR_FLAG_DEFAULT);
			const char *inum;

			if (!cv)
				break;
			inum = amxc_var_constcast(cstring_t, cv);
			if (!inum || !inum[0])
				continue;
			if (!wmd_snprintf_ok(child, sizeof(child), "%s%s.", parent_amxb_dot, inum))
				continue;
			wmd_param_names_add_blob_row(bb, child, "object", 0);
			if (!next_level_only &&
			    wmd_param_names_describe_walk(bus, bb, child, false, depth + 1) != 0)
				WMD_DBG("param_names_walk: subtree skip after fail child=%s\n", child);
		}
	}

	amxc_var_clean(&dret);
	return 0;
}

static int wmd_param_names_from_describe_tree(amxb_bus_ctx_t *bus, struct blob_buf *bb,
					      const char *root_amxb_dot, bool next_level_only)
{
	WMD_DBG("param_names tree: root=%s nextLevel=%d (using _describe, not _list)\n", root_amxb_dot,
	        next_level_only ? 1 : 0);
	return wmd_param_names_describe_walk(bus, bb, root_amxb_dot, next_level_only, 0);
}

/*innner data type: table: 
* { "fullpath": string, "type": string, "value":string}
*/
static const struct blobmsg_policy spv_inner_policy[3] =
{
   [0] = { .name = "fullpath", .type = BLOBMSG_TYPE_STRING},
   [1] = { .name = "type", .type = BLOBMSG_TYPE_STRING},
   [2] = { .name = "value", .type = BLOBMSG_TYPE_STRING},
};

/*innner data type: table: 
* { "fullpath": string, "setAccess": boolean, "access":int16,
* "setNotif":boolean, "notif": int16,
* "setAltNotif":boolean, "altNotif": int16, "clearAltValue": boolean}
*/
static const struct blobmsg_policy spa_inner_policy[8] =
{
   [0] = { .name = "fullpath", .type = BLOBMSG_TYPE_STRING},
   [1] = { .name = "setAccess", .type = BLOBMSG_TYPE_BOOL},
   [2] = { .name = "access", .type = BLOBMSG_TYPE_INT16},
   [3] = { .name = "setNotif", .type = BLOBMSG_TYPE_BOOL},
   [4] = { .name = "notif", .type = BLOBMSG_TYPE_INT16},
   [5] = { .name = "setAltNotif", .type = BLOBMSG_TYPE_BOOL},
   [6] = { .name = "altNotif", .type = BLOBMSG_TYPE_INT16},
   [7] = { .name = "clearAltValue", .type = BLOBMSG_TYPE_BOOL},
};

const struct blobmsg_policy get_param_name_policy[3] =
{
   [0] = { .name = "fullpath", .type = BLOBMSG_TYPE_STRING },
   [1] = { .name = "nextlevel", .type = BLOBMSG_TYPE_BOOL},
   [2] = { .name = "flags", .type = BLOBMSG_TYPE_INT32},
};

const struct blobmsg_policy get_param_value_policy[3] =
{
   /* inner data type: "fullpath": string */
   [0] = { .name = "fullpath_array", .type = BLOBMSG_TYPE_ARRAY},
   [1] = { .name = "nextlevel", .type = BLOBMSG_TYPE_BOOL},
   [2] = { .name = "flags", .type = BLOBMSG_TYPE_INT32},
};

const struct blobmsg_policy set_param_value_policy[2] =
{
   /*innner data type: table: { "fullpath": string, "type": string, "value": string } */
   [0] = { .name = "fullpath_type_value_array", .type = BLOBMSG_TYPE_ARRAY},
   [1] = { .name = "flags", .type = BLOBMSG_TYPE_INT32},
};

const struct blobmsg_policy get_param_attribute_policy[3] =
{
   /* inner data type: "fullpath": string */
   [0] = { .name = "fullpath_array", .type = BLOBMSG_TYPE_ARRAY},
   [1] = { .name = "nextlevel", .type = BLOBMSG_TYPE_BOOL},
   [2] = { .name = "flags", .type = BLOBMSG_TYPE_INT32},
};

const struct blobmsg_policy set_param_attribute_policy[2] =
{
   /*innner data type: table: { "fullpath": string, "setAccess": boolean, "access":int16,
   * "setNotif":boolean, "notif": int16,
   * "setAltNotif":boolean, "altNotif": int16, "clearAltValue": boolean}
   */
   [0] = { .name = "fullpath_setAccess_access_setNotif_notif_setAltNotif_altNotif_clearAltValue_array", .type = BLOBMSG_TYPE_ARRAY},
   [1] = { .name = "flags", .type = BLOBMSG_TYPE_INT32},
};

const struct blobmsg_policy adddel_object_policy[2] =
{
   [0] = { .name = "fullpath", .type = BLOBMSG_TYPE_STRING},
   [1] = { .name = "flags", .type = BLOBMSG_TYPE_INT32},
};

const struct blobmsg_policy get_next_object_policy[3] =
{
   [0] = { .name = "fullpath", .type = BLOBMSG_TYPE_STRING},
   [1] = { .name = "limitSubtree", .type = BLOBMSG_TYPE_STRING},
   [2] = { .name = "flags", .type = BLOBMSG_TYPE_INT32},
};

const struct blobmsg_policy mdm_op_policy[2] =
{
   [0] = { .name = "op", .type = BLOBMSG_TYPE_STRING},
   [1] = { .name = "arg", .type = BLOBMSG_TYPE_STRING},
};

static void getParameterNames_handler(const void *ctx, const void *req, void *method, void *msg);
static void getParameterValues_handler(const void *ctx, const void *req, void *method, void *msg);
static void setParameterValues_handler(const void *ctx, const void *req, void *method, void *msg);
static void getParameterAttributes_handler(const void *ctx, const void *req, void *method, void *msg);
static void setParameterAttributes_handler(const void *ctx, const void *req, void *method, void *msg);
static void addObject_handler(const void *ctx, const void *req, void *method, void *msg);
static void deleteObject_handler(const void *ctx, const void *req, void *method, void *msg);
static void getNextObject_handler(const void *ctx, const void *req, void *method, void *msg);
static void mdmOp_handler(const void *ctx, const void *req, void *method, void *msg);


#if 0
/*
* Parse and verify input arguments of ubus call based on the policy of that ubus method
* after parsing number of arguments, argument type will be verified
*/
static bool parseAndVerifyParameters(const struct blobmsg_policy *policy,
         uint32_t entries,
         struct blob_attr *msg,
         struct blob_attr **tb)
{
   uint32_t i;

   if(! policy || (0 == entries) || !msg || !tb)
      return FALSE;

   blobmsg_parse(policy, entries, tb, blob_data(msg), blob_len(msg));
   for(i = 0; i < entries; i++)
   {
      if(!tb[i] || (policy[i].type != (uint32_t) blobmsg_type(tb[i])))
      {
         return FALSE;
      }
   }

   return TRUE;
}
#endif

static char *getErrorResp(BcmRet ret)
{
   char *resp;
   switch(ret)
   {
      case BCMRET_INVALID_ARGUMENTS:
         resp = "invalid arguments";
         break;
      case BCMRET_RESOURCE_EXCEEDED:
         resp = "not enough memory";
         break;
      case BCMRET_INVALID_PARAM_NAME:
         resp = "invalid parameter name";
         break;
      case CMSRET_SUCCESS_REBOOT_REQUIRED:
         resp = "need reboot";
         break;
      case BCMRET_METHOD_NOT_SUPPORTED:
         resp = "method not supported";
         break;
      case BCMRET_NO_MORE_INSTANCES:
         resp = "no more instances";
         break;
      default:
         resp = "unknown error";
         break;
   }

   return resp;
}

#if 0
static void fillParameterInfoIntoTable(const void *paramInfo,
                                        struct blob_buf *blobBuf)
{
   void * blobTable = blobmsg_open_table(blobBuf, NULL);

   blobmsg_add_string(blobBuf, "fullpath", "");
   blobmsg_add_string(blobBuf, "type", "");
   if (paramInfo->value == NULL)
   {
      bcmuLog_error("paramInfo of %s has null value!", "");
   }
   else
   {
      blobmsg_add_string(blobBuf, "value", "");
   }
   blobmsg_add_string(blobBuf, "profile", "");
   blobmsg_add_u8(blobBuf, "writable", 0);
   blobmsg_add_u8(blobBuf, "isPassword", 0);

   blobmsg_close_table(blobBuf, blobTable);
}
#endif

static amxb_bus_ctx_t *amxb_ctx = NULL;
static int amxb_ref_count = 0;
//static struct blob_buf amxb_blob_buf;


static ZbusMethodInfo amxbMethods[] =
{
   {
      .name = "getParameterNames",
      .intfHandler = getParameterNames_handler,
      .policy = get_param_name_policy,
      .policyEntries = ARRAY_SIZE(get_param_name_policy),
   },

   {
      .name = "getParameterValues",
      .intfHandler = getParameterValues_handler,
      .policy = get_param_value_policy,
      .policyEntries = ARRAY_SIZE(get_param_value_policy),
   },

   {
      .name = "setParameterValues",
      .intfHandler = setParameterValues_handler,
      .policy = set_param_value_policy,
      .policyEntries = ARRAY_SIZE(set_param_value_policy),
   },

   {
      .name = "getParameterAttributes",
      .intfHandler = getParameterAttributes_handler,
      .policy = get_param_attribute_policy,
      .policyEntries = ARRAY_SIZE(get_param_attribute_policy),
   },

   {
      .name = "setParameterAttributes",
      .intfHandler = setParameterAttributes_handler,
      .policy = set_param_attribute_policy,
      .policyEntries = ARRAY_SIZE(set_param_attribute_policy),
   },

   {
      .name = "addObject",
      .intfHandler = addObject_handler,
      .policy = adddel_object_policy,
      .policyEntries = ARRAY_SIZE(adddel_object_policy),
   },

   {
      .name = "deleteObject",
      .intfHandler = deleteObject_handler,
      .policy = adddel_object_policy,
      .policyEntries = ARRAY_SIZE(adddel_object_policy),
   },

   {
      .name = "getNextObject",
      .intfHandler = getNextObject_handler,
      .policy = get_next_object_policy,
      .policyEntries = ARRAY_SIZE(get_next_object_policy),
   },

   {
      .name = "mdmOp",
      .intfHandler = mdmOp_handler,
      .policy = mdm_op_policy,
      .policyEntries = ARRAY_SIZE(mdm_op_policy),
   },

};

/* Try to load the ubus backend so that amxb_connect("ubus:") can succeed. */
static int try_load_ubus_backend(void)
{
	/* Search order: env, then paths used by this tree's build (Bcmbuild.mk), then common locations. */
	const char *paths[] =
	{
		"/usr/bin/mods/amxb/mod-amxb-ubus.so",
		"/lib/mod-amxb-ubus.so",
		"/usr/lib/amx/mod-amxb-ubus.so",
		"/usr/lib/mod-amxb-ubus.so",
		"mod-amxb-ubus.so",
		NULL
	};
	const char *env_path = getenv("WIFI_AMXB_UBUS_BE_PATH");
	if (env_path && amxb_be_load(env_path) == 0)
		return 0;
	for (int i = 0; paths[i] != NULL; i++)
	{
		if (amxb_be_load(paths[i]) == 0)
			return 0;
	}
	return -1;
}

BcmRet wmd_amxb_init(void)
{
	int ret;

	if (amxb_ctx != NULL)
	{
		amxb_ref_count++;
		return BCMRET_SUCCESS;
	}

	if (try_load_ubus_backend() != 0)
		bcmuLog_notice("wifi_amxb: ubus backend not loaded (amxb_connect may still succeed if already loaded)");

	ret = amxb_connect(&amxb_ctx, WLMDM_UBUS_URI_DEFAULT);
	if (ret != 0 || amxb_ctx == NULL)
	{
		bcmuLog_error("wifi_amxb: amxb_connect failed: %d", ret);
		return BCMRET_INTERNAL_ERROR;
	}
	amxb_ref_count = 1;
	atexit(wmd_amxb_cleanup);
	return BCMRET_SUCCESS;
}

void wmd_amxb_cleanup(void)
{
	if (amxb_ctx == NULL)
		return;
	amxb_ref_count--;
	if (amxb_ref_count <= 0)
	{
		amxb_disconnect(amxb_ctx);
		amxb_free(&amxb_ctx);
		amxb_ref_count = 0;
	}
}

int wmd_amxb_add_methods(void *ctx)
{
   int numMethods = sizeof(amxbMethods)/sizeof(ZbusMethodInfo);
   ZbusMethodContext *mctx = (ZbusMethodContext*)ctx;
   int i;
   BcmRet ret;

   ret = wmd_amxb_init();
   if (ret != BCMRET_SUCCESS)
   {
       bcmuLog_error("wmd_amxb_init failed ret=%d", ret);
       return ret;
   }

   // Go through our array and use the zbusIntf to add one-by-one.
   for (i = 0; i < numMethods; i++)
   {
      ret = zbusIntf_addMethod(mctx, &(amxbMethods[i]));
      BCM_RETURN_IF_NOT_SUCCESS(ret);
   }

   // Also add the notify method, which is in bcm_dbus_intf (non-MDM)
   ret = zbusIntf_addNotifyMethod(ctx);

   bcmuLog_notice("added %d methods, num=%d (max=%d)",
                  numMethods+1, mctx->numMethods, mctx->maxMethods);
   return ret;
}


static void getParameterNames_handler(const void *ctx, const void *req, void *method, void *msg)
{
	struct blob_buf blobBuffer = {};
	struct blob_attr *argsTable[ARRAY_SIZE(get_param_name_policy)] = {};
	char *fullpath = NULL;
	uint8_t nextLevel;
	uint32_t flags;
	void *blobArray;
	BcmRet ret = BCMRET_INVALID_ARGUMENTS;
	char tmpResp[BUFLEN_128] = {0};
	char *resp = NULL;
	char amxb_path[WMD_PATH_BUF];
	char list_obj[WMD_PATH_BUF];
	int dtree;

	bcmuLog_debug("Entered");
	WMD_DBG("getParameterNames: enter (describe-based, no amxb_list)\n");

	/*
	 * Prepare the return values in case we return early. Here inserting an array.
	 * if the method call returns early, an arry is created with 0 entries so that we
	 * can make sure that number of arguments returned matches the number of entries
	 * of output policy
	 */
	// coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
	if(UBUS_STATUS_OK != blob_buf_init(&blobBuffer, 0))
	{
		WMD_DBG("getParameterNames: blob_buf_init failed\n");
		bcmuLog_error("Failed to init blobBuffer!");
		return;  //Just return, can't send ubus reply
	}
	/*
	 * The array name matches the key of the first field of struct
	 * blobmsg_policy get_param_name_out_policy
	 */
	blobArray = blobmsg_open_array(&blobBuffer, "fullpath_type_profile_writable_isPassword_array");

	/* parse and verify input arguments */
	if(!parseAndVerifyParameters(get_param_name_policy,
				ARRAY_SIZE(get_param_name_policy),
				(struct blob_attr *)msg,
				argsTable))
	{
		bcmuLog_error("invalid parameters");
		goto EXIT_GETPARAMNAMES;
	}

	fullpath = blobmsg_get_string(argsTable[0]);
	nextLevel = blobmsg_get_bool(argsTable[1]);
	flags = blobmsg_get_u32(argsTable[2]);
	(void)flags;

	if (!fullpath || fullpath[0] == '\0' || amxb_ctx == NULL)
	{
		ret = BCMRET_INVALID_ARGUMENTS;
		snprintf(tmpResp, sizeof(tmpResp), "invalid path or amxb not ready");
		resp = tmpResp;
		goto EXIT_GETPARAMNAMES;
	}
	if (!wmd_fullpath_to_amxb_path(fullpath, amxb_path, sizeof(amxb_path)))
	{
		ret = BCMRET_INTERNAL_ERROR;
		snprintf(tmpResp, sizeof(tmpResp), "path too long");
		resp = tmpResp;
		goto EXIT_GETPARAMNAMES;
	}
	wmd_amxb_object_path_for_op(amxb_path, list_obj, sizeof(list_obj));

	dtree = wmd_param_names_from_describe_tree(amxb_ctx, &blobBuffer, list_obj, nextLevel != 0);
	if (dtree != 0)
	{
		WMD_DBG("getParameterNames: describe tree failed for root=%s\n", list_obj);
		ret = BCMRET_INTERNAL_ERROR;
		snprintf(tmpResp, sizeof(tmpResp), "getParameterNames via describe failed");
		resp = tmpResp;
		goto EXIT_GETPARAMNAMES;
	}
	ret = BCMRET_SUCCESS;
	snprintf(tmpResp, sizeof(tmpResp), "%s: ok", (char *)method);
	resp = tmpResp;
	WMD_DBG("getParameterNames: describe tree ok root=%s\n", list_obj);

EXIT_GETPARAMNAMES:
	WMD_DBG("getParameterNames: EXIT ret=%d\n", (int)ret);
	blobmsg_close_array(&blobBuffer, blobArray);
	blobmsg_add_string(&blobBuffer, "response", resp? resp : getErrorResp(ret));
	blobmsg_add_u32(&blobBuffer, "result", ret);

	ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req, blobBuffer.head);

	blob_buf_free(&blobBuffer);
	bcmuLog_debug("Exit, ret=%d", ret);

	return;
}

static void getParameterValues_handler(const void *ctx, const void *req, void *method, void *msg)
{
	struct blob_attr *argsTable[ARRAY_SIZE(get_param_value_policy)] = {};
	char *fullpath;
	uint32_t numFullpaths = 0;
	uint32_t flags;
	UINT32 i = 0;
	void *attr;
	unsigned int len = 0;
	struct blob_buf blobBuffer = {};
	void *blobArray;
	void *param_table;
	BcmRet ret = BCMRET_INVALID_ARGUMENTS;
	char tmpResp[BUFLEN_128] = {0};
	char *resp = NULL;
	bool nextlevel_bool = true;
	int depth;
	char amxb_path[WMD_PATH_BUF];
	char path_with_dot[WMD_PATH_BUF+1];
	const char *get_path;
	char type_name[32];
	char value_str[PROXY_GET_VALUE_MAX];
	const amxc_var_t *leaf;
	int gst;
	amxc_var_t result;

	bcmuLog_debug("Entered");

	/*
	 * Prepare the return values in case we return early. Here inserting an array
	 * if the method call returns early, an arry is created with 0 entries so that we
	 * can make sure that number of arguments returned matches the number of entries
	 * of output policy
	 */
	// coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
	if(UBUS_STATUS_OK != blob_buf_init(&blobBuffer, 0))
	{
		bcmuLog_error("Failed to init blobBuffer!");
		return;  //Just return, can't send ubus reply
	}
	/*
	 * The array name matches the key of the first field of struct
	 * blobmsg_policy get_param_value_out_policy
	 */
	blobArray = blobmsg_open_array(&blobBuffer,
			"fullpath_type_value_profile_writable_isPassword_array");

	/* parse and verify input arguments
	 * example: '{"fullpath_array":["Device.DeviceInfo."], "nextLevel":false,"flags":0}'
	 */
	if(!parseAndVerifyParameters(get_param_value_policy,
				ARRAY_SIZE(get_param_value_policy),
				(struct blob_attr *)msg,
				argsTable))
	{
		bcmuLog_error("invalid parameters");
		goto EXIT_GETPARAM;
	}

	/* Get number of fullpaths in the request (fullpath_array) */
	numFullpaths = getNumberOfArrayEntries(argsTable[0]);
	if(0 == numFullpaths)
	{
		bcmuLog_error("%s is called with 0 fullpath", (char *)method);
		goto EXIT_GETPARAM;
	}

	if (argsTable[1])
		nextlevel_bool = blobmsg_get_bool(argsTable[1]);
	flags = argsTable[2] ? blobmsg_get_u32(argsTable[2]) : 0;
	(void)flags;

	if (amxb_ctx == NULL)
	{
		ret = BCMRET_INVALID_ARGUMENTS;
		snprintf(tmpResp, sizeof(tmpResp), "amxb not connected");
		resp = tmpResp;
		goto EXIT_GETPARAM;
	}

	ret = BCMRET_SUCCESS;
	len = blobmsg_data_len(argsTable[0]);
	__blob_for_each_attr(attr, blobmsg_data(argsTable[0]), len)
	{
		size_t plen;
		int dots;
		const char *p;

		fullpath = blobmsg_get_string(attr);
		if (!fullpath)
			continue;
		bcmuLog_debug("fullpath[%u]: %s", (unsigned)i, fullpath);
		if (!wmd_fullpath_to_amxb_path(fullpath, amxb_path, sizeof(amxb_path)))
		{
			ret = BCMRET_INTERNAL_ERROR;
			snprintf(tmpResp, sizeof(tmpResp), "path too long");
			resp = tmpResp;
			break;
		}
		plen = strlen(amxb_path);
		dots = 0;
		for (p = amxb_path; p && *p; p++)
		{
			if (*p == '.')
				dots++;
		}
		if (plen > 0 && amxb_path[plen - 1] == '.')
			depth = 1;
		else if (nextlevel_bool && dots >= 3)
			depth = 0;
		else
			depth = nextlevel_bool ? 1 : 0;

		amxc_var_init(&result);
		if (depth == 1)
		{
			size_t tlen = strlen(amxb_path);

			if (tlen > 0 && amxb_path[tlen - 1] != '.' && tlen < sizeof(path_with_dot) - 1)
			{
				snprintf(path_with_dot, sizeof(path_with_dot), "%s.", amxb_path);
				get_path = path_with_dot;
			}
			else
				get_path = amxb_path;
			gst = amxb_get(amxb_ctx, get_path, depth, &result, WLMDM_DEFAULT_TIMEOUT);
		}
		else
		{
			gst = amxb_get(amxb_ctx, amxb_path, depth, &result, WLMDM_DEFAULT_TIMEOUT);
		}
		if (gst != AMXB_STATUS_OK)
		{
			ret = wmd_amxb_status_to_bcmret(gst);
			snprintf(tmpResp, sizeof(tmpResp), "amxb_get failed: %d", gst);
			resp = tmpResp;
			amxc_var_clean(&result);
			break;
		}
		if (depth == 1)
			wmd_amxb_append_object_params_to_blob(&blobBuffer, &result, fullpath);
		else
		{
			type_name[0] = '\0';
			value_str[0] = '\0';
			leaf = wmd_amxb_result_leaf(&result, amxb_path);
			if (leaf)
				wmd_amxb_scalar_to_type_and_value(leaf, type_name, sizeof(type_name),
				                                  value_str, sizeof(value_str));
			if (type_name[0] == '\0')
				snprintf(type_name, sizeof(type_name), "string");
			param_table = blobmsg_open_table(&blobBuffer, NULL);
			blobmsg_add_string(&blobBuffer, "fullpath", fullpath);
			blobmsg_add_string(&blobBuffer, "type", type_name);
			blobmsg_add_string(&blobBuffer, "value", value_str);
			blobmsg_add_string(&blobBuffer, "profile", "");
			blobmsg_add_u8(&blobBuffer, "writable", 0);
			blobmsg_add_u8(&blobBuffer, "isPassword", 0);
			blobmsg_close_table(&blobBuffer, param_table);
		}
		amxc_var_clean(&result);
		i++;
	}
	if (ret == BCMRET_SUCCESS && resp == NULL)
	{
		snprintf(tmpResp, sizeof(tmpResp), "%s: ok", (char *)method);
		resp = tmpResp;
	}

EXIT_GETPARAM:
	blobmsg_close_array(&blobBuffer, blobArray);
	blobmsg_add_string(&blobBuffer, "response", resp? resp : getErrorResp(ret));
	blobmsg_add_u32(&blobBuffer, "result", ret);
	ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req,
			blobBuffer.head);

	blob_buf_free(&blobBuffer);

	bcmuLog_debug("Exit, ret=%d", ret);
	return;
}

static void setParameterValues_handler(const void *ctx, const void *req, void *method, void *msg)
{
	struct blob_buf blobBuffer = {};
	struct blob_attr *argsTable[ARRAY_SIZE(set_param_value_policy)] = {NULL};

	/*argsTable[0] is an array of argument table, each table carries info of a paramter, looks like
	 * { "fullpath": "String", "type": "String", "value": "String" }.
	 * innerArgsTable is used to parse argsTable[0]
	 */
	struct blob_attr *innerArgsTable[ARRAY_SIZE(spv_inner_policy)] = {};
	uint32_t numParamValues = 0;
	uint32_t i = 0;
	uint32_t flags;
//	BcmGenericParamInfo *paramInfoArray = NULL;
	struct blob_attr *attr;
	unsigned int len = 0;
	void *blobArray;
	BcmRet ret = BCMRET_INVALID_ARGUMENTS;
	char tmpResp[BUFLEN_128] = {0};
	char *resp = NULL;

	bcmuLog_debug("Entered");

	/*
	 * Prepare the return values in case we return early. Here inserting an array.
	 * if the method call returns early, an arry is created with 0 entries so that we
	 * can make sure that number of arguments returned matches the number of entries
	 * of output policy
	 */
	// coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
	if(UBUS_STATUS_OK != blob_buf_init(&blobBuffer, 0))
	{
		bcmuLog_error("Failed to init blobBuffer!");
		return;  //Just return, can't send ubus reply
	}
	/*
	 * The array name matches the key of the first field of struct
	 * blobmsg_policy set_param_value_out_policy
	 */
	blobArray = blobmsg_open_array(&blobBuffer, "fullpath_error_array");

	/* parse and verify input arguments */
	if(!parseAndVerifyParameters(set_param_value_policy,
				ARRAY_SIZE(set_param_value_policy),
				(struct blob_attr *)msg,
				argsTable))
	{
		bcmuLog_error("invalid parameters");
		goto EXIT_SETPARAM;
	}

	/* get number of parameter tables in the array */
	numParamValues = getNumberOfArrayEntries(argsTable[0]);
	if(0 == numParamValues)
	{
		bcmuLog_error("%s is called with 0 parameters", (char *)method);
		goto EXIT_SETPARAM;
	}

	flags = blobmsg_get_u32(argsTable[1]);
	(void)flags;
	bcmuLog_debug("setParameterValues flags=%u", flags);

	if (amxb_ctx == NULL)
	{
		ret = BCMRET_INVALID_ARGUMENTS;
		snprintf(tmpResp, sizeof(tmpResp), "amxb not connected");
		resp = tmpResp;
		goto EXIT_SETPARAM;
	}

	ret = BCMRET_SUCCESS;
	snprintf(tmpResp, sizeof(tmpResp), "%s ok", (char *)method);
	resp = tmpResp;

	len = blobmsg_data_len(argsTable[0]);
	__blob_for_each_attr(attr, blobmsg_data(argsTable[0]), len)
	{
		char *fp, *type, *value;
		char amxb_path[WMD_PATH_BUF];
		char object_buf[256];
		char object_dot[260];
		const char *param_name;
		amxc_var_t values;
		amxc_var_t set_ret;
		int st;
		void *blobTable;
		BcmRet one_ret = BCMRET_SUCCESS;

		if (BLOBMSG_TYPE_TABLE != blobmsg_type(attr))
		{
			bcmuLog_error("invalid parameters(inner parameter not a tabe)");
			ret = BCMRET_INVALID_ARGUMENTS;
			goto EXIT_SETPARAM;
		}

		blobmsg_parse(spv_inner_policy, ARRAY_SIZE(spv_inner_policy),
				innerArgsTable,
				blobmsg_data(attr),
				blobmsg_data_len(attr));
		if (!innerArgsTable[0] || !innerArgsTable[1] || !innerArgsTable[2])
		{
			bcmuLog_error("missing fullpath, type or value");
			ret = BCMRET_INVALID_ARGUMENTS;
			goto EXIT_SETPARAM;
		}

		fp = blobmsg_get_string(innerArgsTable[0]);
		type = blobmsg_get_string(innerArgsTable[1]);
		value = blobmsg_get_string(innerArgsTable[2]);
		(void)type;
		bcmuLog_debug("[%u] fullpath: %s value: %s", (unsigned)i, fp, value);

		if (!fp || !value)
			one_ret = BCMRET_INVALID_ARGUMENTS;
		else if (!wmd_fullpath_to_amxb_path(fp, amxb_path, sizeof(amxb_path)))
			one_ret = BCMRET_INTERNAL_ERROR;
		else
		{
			wmd_path_to_object(amxb_path, object_buf, sizeof(object_buf));
			if (object_buf[0] == '\0')
				one_ret = BCMRET_INVALID_PARAM_NAME;
			else
			{
				size_t obl = strlen(object_buf);

				if (obl > 0 && object_buf[obl - 1] != '.')
					snprintf(object_dot, sizeof(object_dot), "%s.", object_buf);
				else
					snprintf(object_dot, sizeof(object_dot), "%s", object_buf);
				param_name = amxb_path + obl;
				if (*param_name == '.')
					param_name++;
				if (*param_name == '\0')
					one_ret = BCMRET_INVALID_PARAM_NAME;
				else
				{
					amxc_var_init(&values);
					amxc_var_set_type(&values, AMXC_VAR_ID_HTABLE);
					amxc_var_add_key(cstring_t, &values, param_name, value);
					amxc_var_init(&set_ret);
					st = amxb_set(amxb_ctx, object_dot, &values, &set_ret, WLMDM_DEFAULT_TIMEOUT);
					one_ret = wmd_amxb_status_to_bcmret(st);
					amxc_var_clean(&set_ret);
					amxc_var_clean(&values);
				}
			}
		}

		blobTable = blobmsg_open_table(&blobBuffer, NULL);
		blobmsg_add_string(&blobBuffer, "fullpath", fp ? fp : "");
		blobmsg_add_u32(&blobBuffer, "status", (uint32_t)one_ret);
		blobmsg_close_table(&blobBuffer, blobTable);
		if (one_ret != BCMRET_SUCCESS)
			ret = one_ret;
		i++;
	}

EXIT_SETPARAM:
	blobmsg_close_array(&blobBuffer, blobArray);
	blobmsg_add_string(&blobBuffer, "response", resp? resp : getErrorResp(ret));
	blobmsg_add_u32(&blobBuffer, "result", ret);

	ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req, blobBuffer.head);

	blob_buf_free(&blobBuffer);

	bcmuLog_debug("Exit, ret=%d", ret);
	return;
}

static void getParameterAttributes_handler(const void *ctx, const void *req, void *method, void *msg)
{
	struct blob_buf blobBuffer = {};
	struct blob_attr *argsTable[ARRAY_SIZE(get_param_attribute_policy)] = {};
	uint32_t numFullpaths = 0;
	uint8_t nextLevel;
	uint32_t flags;
	char *fullpath;
	UINT32 i = 0;
	unsigned int remainLen = 0;
	void *attr;
	void *retTableArray=NULL;
	BcmRet ret = BCMRET_SUCCESS;
	char tmpResp[BUFLEN_128] = {0};
	char *resp = NULL;
	char amxb_path[WMD_PATH_BUF];
	char obj_dot[WMD_PATH_BUF];
	char amxb_leaf[WMD_PATH_BUF];
	char out_full[WMD_PATH_BUF];
	const char *leaf_param;
	amxc_var_t dret;
	const amxc_var_t *params_ht;
	int dst;
	const amxc_htable_t *pht;

	bcmuLog_debug("Entered:");

	/*
	 * Prepare the return values in case we return early. Here inserting an array.
	 * if the method call returns early, an arry is created with 0 entries so that we
	 * can make sure that number of arguments returned matches the number of entries
	 * of output policy
	 */
	// coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
	if(UBUS_STATUS_OK != blob_buf_init(&blobBuffer, 0))
	{
		bcmuLog_error("Failed to init blobBuffer!");
		return;  //Just return, can't send ubus reply
	}

	/*
	 * The array name matches the key of the first field of struct
	 * blobmsg_policy get_param_attribute_out_policy
	 */
	retTableArray = blobmsg_open_array(&blobBuffer,
			"fullpath_access_notif_valueChanged_altNotif_altValue_array");

	/* parse and verify input arguments */
	if(!parseAndVerifyParameters(get_param_attribute_policy,
				ARRAY_SIZE(get_param_attribute_policy),
				(struct blob_attr *)msg,
				argsTable))
	{
		bcmuLog_error("invalid parameters");
		ret = BCMRET_INVALID_ARGUMENTS;
		goto EXIT_GETPARAMATTRI;
	}

	numFullpaths = getNumberOfArrayEntries(argsTable[0]);
	if(0 == numFullpaths)
	{
		bcmuLog_error("%s is called with 0 parameters", (char *)method);
		ret = BCMRET_INVALID_ARGUMENTS;
		goto EXIT_GETPARAMATTRI;
	}

	nextLevel = blobmsg_get_bool(argsTable[1]);
	flags = blobmsg_get_u32(argsTable[2]);
	(void)nextLevel;
	(void)flags;
	bcmuLog_debug("getParameterAttributes nextLevel=%u flags=%u", nextLevel, flags);

	if (amxb_ctx == NULL)
	{
		ret = BCMRET_INVALID_ARGUMENTS;
		snprintf(tmpResp, sizeof(tmpResp), "amxb not connected");
		resp = tmpResp;
		goto EXIT_GETPARAMATTRI;
	}

	i = 0;
	remainLen = blobmsg_data_len(argsTable[0]);
	__blob_for_each_attr(attr, blobmsg_data(argsTable[0]), remainLen)
	{
		void *blobTable;
		uint16_t access = 0;

		fullpath = blobmsg_get_string(attr);
		if (!fullpath)
			continue;
		if (!wmd_fullpath_to_amxb_path(fullpath, amxb_path, sizeof(amxb_path)))
		{
			ret = BCMRET_INTERNAL_ERROR;
			snprintf(tmpResp, sizeof(tmpResp), "path too long");
			resp = tmpResp;
			goto EXIT_GETPARAMATTRI;
		}
		if (wmd_amxb_object_dot_for_describe(amxb_path, obj_dot, sizeof(obj_dot), &leaf_param) != 0)
		{
			ret = BCMRET_INVALID_PARAM_NAME;
			snprintf(tmpResp, sizeof(tmpResp), "invalid path");
			resp = tmpResp;
			goto EXIT_GETPARAMATTRI;
		}
		amxc_var_init(&dret);
		dst = amxb_describe(amxb_ctx, obj_dot, AMXB_FLAG_PARAMETERS, &dret, WLMDM_DEFAULT_TIMEOUT);
		if (dst != AMXB_STATUS_OK)
		{
			ret = wmd_amxb_status_to_bcmret(dst);
			amxc_var_clean(&dret);
			snprintf(tmpResp, sizeof(tmpResp), "amxb_describe failed: %d", dst);
			resp = tmpResp;
			goto EXIT_GETPARAMATTRI;
		}
		if (!wmd_describe_first_entry_params(&dret, &params_ht))
		{
			ret = BCMRET_INTERNAL_ERROR;
			amxc_var_clean(&dret);
			snprintf(tmpResp, sizeof(tmpResp), "describe: no parameters");
			resp = tmpResp;
			goto EXIT_GETPARAMATTRI;
		}
		if (leaf_param && leaf_param[0] != '\0')
		{
			amxc_var_t *pentry = amxc_var_get_key((amxc_var_t *)params_ht, leaf_param,
			                                      AMXC_VAR_FLAG_DEFAULT);

			if (!pentry)
			{
				ret = BCMRET_INVALID_PARAM_NAME;
				amxc_var_clean(&dret);
				snprintf(tmpResp, sizeof(tmpResp), "unknown parameter");
				resp = tmpResp;
				goto EXIT_GETPARAMATTRI;
			}
			(void)wmd_amxb_describe_find_access(pentry, &access);
			blobTable = blobmsg_open_table(&blobBuffer, NULL);
			blobmsg_add_string(&blobBuffer, "fullpath", fullpath);
			blobmsg_add_u16(&blobBuffer, "access", access);
			blobmsg_add_u16(&blobBuffer, "notif", 0);
			blobmsg_add_u16(&blobBuffer, "valueChanged", 0);
			blobmsg_add_u16(&blobBuffer, "altNotif", 0);
			blobmsg_add_u16(&blobBuffer, "altValue", 0);
			blobmsg_close_table(&blobBuffer, blobTable);
			i++;
		}
		else
		{
			pht = amxc_var_constcast(amxc_htable_t, params_ht);
			amxc_htable_iterate(hit, pht)
			{
				const char *pname = amxc_htable_it_get_key(hit);
				amxc_var_t *pentry = amxc_var_from_htable_it(hit);

				if (!pname || !pentry)
					continue;
				snprintf(amxb_leaf, sizeof(amxb_leaf), "%s%s", obj_dot, pname);
				amxb_leaf[sizeof(amxb_leaf) - 1] = '\0';
				if (!wmd_amxb_path_to_fullpath(amxb_leaf, out_full, sizeof(out_full)))
				{
					ret = BCMRET_INTERNAL_ERROR;
					amxc_var_clean(&dret);
					snprintf(tmpResp, sizeof(tmpResp), "path map failed");
					resp = tmpResp;
					goto EXIT_GETPARAMATTRI;
				}
				access = 0;
				(void)wmd_amxb_describe_find_access(pentry, &access);
				blobTable = blobmsg_open_table(&blobBuffer, NULL);
				blobmsg_add_string(&blobBuffer, "fullpath", out_full);
				blobmsg_add_u16(&blobBuffer, "access", access);
				blobmsg_add_u16(&blobBuffer, "notif", 0);
				blobmsg_add_u16(&blobBuffer, "valueChanged", 0);
				blobmsg_add_u16(&blobBuffer, "altNotif", 0);
				blobmsg_add_u16(&blobBuffer, "altValue", 0);
				blobmsg_close_table(&blobBuffer, blobTable);
				i++;
			}
		}
		amxc_var_clean(&dret);
	}

	ret = BCMRET_SUCCESS;
	snprintf(tmpResp, sizeof(tmpResp), "%s success, return %u attrs", (char *)method, (unsigned)i);
	resp = tmpResp;

EXIT_GETPARAMATTRI:
	blobmsg_close_array(&blobBuffer, retTableArray);
	blobmsg_add_string(&blobBuffer, "response", resp? resp : getErrorResp(ret));
	blobmsg_add_u32(&blobBuffer, "result", ret);
	ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req, blobBuffer.head);

	blob_buf_free(&blobBuffer);

	bcmuLog_debug("Exit, ret=%d", ret);
	return;
}

static void setParameterAttributes_handler(const void *ctx, const void *req, void *method, void *msg)
{
	struct blob_buf blobBuffer = {};
	struct blob_attr *argsTable[ARRAY_SIZE(set_param_attribute_policy)] = {};
	struct blob_attr *innerArgsTable[ARRAY_SIZE(spa_inner_policy)] = {};
	uint32_t flags;
	uint32_t numParams = 0;
//	BcmGenericParamAttr *paramAttrArray = NULL;
	void *attr;
	void *blobArray;
	unsigned int len = 0, i = 0;
	BcmRet ret = BCMRET_INVALID_ARGUMENTS;
//	char tmpResp[BUFLEN_128] = {0};
	char *resp = NULL;

	bcmuLog_debug("Entered:");

	// coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
	if(UBUS_STATUS_OK != blob_buf_init(&blobBuffer, 0))
	{
		bcmuLog_error("Failed to init blobBuffer!");
		return;  //Just return, can't send ubus reply
	}
	/*
	 * The array name matches the key of the first field of struct
	 * blobmsg_policy set_param_attribute_out_policy
	 */
	blobArray = blobmsg_open_array(&blobBuffer, "fullpath_error_array");

	/* parse and verify input arguments */
	if(!parseAndVerifyParameters(set_param_attribute_policy,
				ARRAY_SIZE(set_param_attribute_policy),
				(struct blob_attr *)msg,
				argsTable))
	{
		bcmuLog_error("invalid parameters");
		goto EXIT_SETPARAMATTRI;
	}

	numParams = getNumberOfArrayEntries(argsTable[0]);
	if(0 == numParams)
	{
		bcmuLog_error("%s is called with 0 parameters", (char *)method);
		goto EXIT_SETPARAMATTRI;
	}

	/* parsing the first argument: array of tables */
	len = blobmsg_data_len(argsTable[0]);
	__blob_for_each_attr(attr, blobmsg_data(argsTable[0]), len)
	{
		if(BLOBMSG_TYPE_TABLE != blobmsg_type(attr))
		{
			bcmuLog_error("invalid parameters(inner parameter not a tabe)");
			goto EXIT_SETPARAMATTRI;
		}

		blobmsg_parse(spa_inner_policy, ARRAY_SIZE(spa_inner_policy),
				innerArgsTable,
				blobmsg_data(attr),
				blobmsg_data_len(attr));
		if(!innerArgsTable[0])
		{
			bcmuLog_error("missing fullpath");
			goto EXIT_SETPARAMATTRI;
		}
		i++;
	}

	flags = blobmsg_get_u32(argsTable[1]);
	(void)flags;
	bcmuLog_debug("setParameterAttributes flags=%u (not supported via amxb)", flags);

	ret = BCMRET_METHOD_NOT_SUPPORTED;
	resp = getErrorResp(ret);

EXIT_SETPARAMATTRI:
	blobmsg_close_array(&blobBuffer, blobArray);
	blobmsg_add_string(&blobBuffer, "response", resp? resp : getErrorResp(ret));
	blobmsg_add_u32(&blobBuffer, "result", ret);

	ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req, blobBuffer.head);

	blob_buf_free(&blobBuffer);

	bcmuLog_debug("Exit, ret=%d", ret);
	return;
}

static void addObject_handler(const void *ctx, const void *req, void *method, void *msg)
{
	struct blob_buf blobBuffer = {};
	struct blob_attr *argsTable[ARRAY_SIZE(adddel_object_policy)] = {};
	char *fullpath;
	uint32_t flags;
	uint32_t instance = 0;
	BcmRet ret = BCMRET_INVALID_ARGUMENTS;
	char tmpResp[BUFLEN_128];
	char *resp = NULL;
	char amxb_path[WMD_PATH_BUF];
	char obj_dot[WMD_PATH_BUF];
	amxc_var_t add_ret;
	int st;
	amxc_var_t *first;
	amxc_var_t *idxv;

	bcmuLog_debug("Entered:");

	// coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
	if(UBUS_STATUS_OK != blob_buf_init(&blobBuffer, 0))
	{
		bcmuLog_error("Failed to init blobBuffer!");
		return;  //Just return, can't send ubus reply
	}

	/* parse and verify input arguments */
	if(!parseAndVerifyParameters(adddel_object_policy,
				ARRAY_SIZE(adddel_object_policy),
				(struct blob_attr *)msg,
				argsTable))
	{
		bcmuLog_error("invalid parameters");
		goto EXIT_ADDOBJECT;
	}

	fullpath = blobmsg_get_string(argsTable[0]);
	if((fullpath == NULL) || (*fullpath == '\0'))
	{
		goto EXIT_ADDOBJECT;
	}
	flags = blobmsg_get_u32(argsTable[1]);

	bcmuLog_notice("got fullpath=%s flags=0x%x", fullpath, flags);
	fprintf(stderr, "got fullpath=%s flags=0x%x\n", fullpath, flags);

	if (amxb_ctx == NULL)
	{
		snprintf(tmpResp, sizeof(tmpResp), "amxb not connected");
		resp = tmpResp;
		goto EXIT_ADDOBJECT;
	}
	if (!wmd_fullpath_to_amxb_path(fullpath, amxb_path, sizeof(amxb_path)))
	{
		ret = BCMRET_INTERNAL_ERROR;
		snprintf(tmpResp, sizeof(tmpResp), "path too long");
		resp = tmpResp;
		goto EXIT_ADDOBJECT;
	}
	wmd_amxb_object_path_for_op(amxb_path, obj_dot, sizeof(obj_dot));
	amxc_var_init(&add_ret);
	st = amxb_add(amxb_ctx, obj_dot, 0, NULL, NULL, &add_ret, WLMDM_DEFAULT_TIMEOUT);
	ret = wmd_amxb_status_to_bcmret(st);
	if (ret == BCMRET_SUCCESS)
	{
		first = amxc_var_get_index(&add_ret, 0, AMXC_VAR_FLAG_DEFAULT);
		if (first)
		{
			idxv = amxc_var_get_key(first, "index", AMXC_VAR_FLAG_DEFAULT);
			if (idxv)
			{
				if (amxc_var_type_of(idxv) == AMXC_VAR_ID_UINT32)
					instance = amxc_var_constcast(uint32_t, idxv);
				else if (amxc_var_type_of(idxv) == AMXC_VAR_ID_INT32)
					instance = (uint32_t)amxc_var_constcast(int32_t, idxv);
			}
		}
	}
	amxc_var_clean(&add_ret);

	if (ret == BCMRET_SUCCESS)
	{
		snprintf(tmpResp, sizeof(tmpResp), "Add object of %s OK", fullpath);
	}
	else if(ret == BCMRET_SUCCESS_REBOOT_REQUIRED)
	{
		snprintf(tmpResp, sizeof(tmpResp), "Add object of %s OK, but reboot required", fullpath);
	}
	else
	{
		snprintf(tmpResp, sizeof(tmpResp), "Add object of %s failed", fullpath);
	}
	resp = tmpResp;

EXIT_ADDOBJECT:
	blobmsg_add_u32(&blobBuffer, "instancenumber", instance);
	blobmsg_add_string(&blobBuffer, "response", resp? resp : getErrorResp(ret));
	blobmsg_add_u32(&blobBuffer, "result", ret);

	ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req, blobBuffer.head);

	blob_buf_free(&blobBuffer);

	bcmuLog_debug("Exit, ret=%d", ret);
	return;
}

static void deleteObject_handler(const void *ctx, const void *req, void *method, void *msg)
{
	struct blob_buf blobBuffer = {};
	struct blob_attr *argsTable[ARRAY_SIZE(adddel_object_policy)] = {};
	char *fullpath;
	uint32_t flags;
	BcmRet ret = BCMRET_INVALID_ARGUMENTS;
	char tmpResp[BUFLEN_128];
	char *resp = NULL;
	char amxb_path[WMD_PATH_BUF];
	char obj_dot[WMD_PATH_BUF];
	amxc_var_t del_ret;
	int st;

	bcmuLog_debug("Entered:");

	// coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
	if(UBUS_STATUS_OK != blob_buf_init(&blobBuffer, 0))
	{
		bcmuLog_error("Failed to init blobBuffer!");
		return;  //Just return, can't send ubus reply
	}

	/* parse and verify input arguments: use same input arguments policy as addObject */
	if(!parseAndVerifyParameters(adddel_object_policy,
				ARRAY_SIZE(adddel_object_policy),
				(struct blob_attr *)msg,
				argsTable))
	{
		bcmuLog_error("invalid parameters");
		goto EXIT_DELOBJECT;
	}

	fullpath = blobmsg_get_string(argsTable[0]);
	if((fullpath == NULL) || (*fullpath == '\0'))
	{
		goto EXIT_DELOBJECT;
	}

	flags = blobmsg_get_u32(argsTable[1]);
	bcmuLog_notice("got fullpath=%s flags=0x%x", fullpath, flags);

	if (amxb_ctx == NULL)
	{
		snprintf(tmpResp, sizeof(tmpResp), "amxb not connected");
		resp = tmpResp;
		goto EXIT_DELOBJECT;
	}
	if (!wmd_fullpath_to_amxb_path(fullpath, amxb_path, sizeof(amxb_path)))
	{
		ret = BCMRET_INTERNAL_ERROR;
		snprintf(tmpResp, sizeof(tmpResp), "path too long");
		resp = tmpResp;
		goto EXIT_DELOBJECT;
	}
	wmd_amxb_object_path_for_op(amxb_path, obj_dot, sizeof(obj_dot));
	amxc_var_init(&del_ret);
	st = amxb_del(amxb_ctx, obj_dot, 0, NULL, &del_ret, WLMDM_DEFAULT_TIMEOUT);
	ret = wmd_amxb_status_to_bcmret(st);
	amxc_var_clean(&del_ret);

	if (ret == BCMRET_SUCCESS)
	{
		snprintf(tmpResp, sizeof(tmpResp), "Delete object %s OK", fullpath);
	}
	else if (ret == BCMRET_SUCCESS_REBOOT_REQUIRED)
	{
		snprintf(tmpResp, sizeof(tmpResp), "Delete object %s OK, but reboot required", fullpath);
	}
	else
	{
		snprintf(tmpResp, sizeof(tmpResp), "Delete of %s failed", fullpath);
	}
	resp = tmpResp;

EXIT_DELOBJECT:
	blobmsg_add_string(&blobBuffer, "response", resp? resp : getErrorResp(ret));
	blobmsg_add_u32(&blobBuffer, "result", ret);

	ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req, blobBuffer.head);

	blob_buf_free(&blobBuffer);

	bcmuLog_debug("Exit, ret=%d", ret);
	return;
}

#define WMD_GNO_MAX_SEG 96
#define WMD_GNO_MAX_INST 128

static bool wmd_gno_segment_all_digits(const char *s)
{
	if (!s || !*s)
		return false;
	for (; *s; s++)
	{
		if (!isdigit((unsigned char)*s))
			return false;
	}
	return true;
}

static void wmd_gno_strip_trailing_char(char *s, char c)
{
	size_t len;

	if (!s)
		return;
	len = strlen(s);
	while (len > 0 && s[len - 1] == c)
		s[--len] = '\0';
}

static bool wmd_gno_tr181_one_trailing_dot(const char *in, char *out, size_t outsz)
{
	size_t len;

	if (!in || !out || outsz == 0)
		return false;
	len = strlen(in);
	while (len > 0 && in[len - 1] == '.')
		len--;
	if (len == 0)
		return false;
	return wmd_snprintf_ok(out, outsz, "%.*s.", (int)len, in);
}

static bool wmd_gno_fullpath_under_limit(const char *limit_dot, const char *fullpath_dot)
{
	size_t limlen;

	if (!limit_dot || !fullpath_dot)
		return false;
	limlen = strlen(limit_dot);
	return limlen > 0 && strncmp(limit_dot, fullpath_dot, limlen) == 0;
}

static int wmd_gno_path_to_segptrs(char *mutable_path, char *segv[], int maxseg)
{
	int n = 0;
	char *p = mutable_path;

	if (!p || !*p)
		return 0;
	for (;;)
	{
		char *q = strchr(p, '.');

		if (q)
		{
			*q = '\0';
			if (*p && n < maxseg)
				segv[n++] = p;
			p = q + 1;
		}
		else
		{
			if (*p && n < maxseg)
				segv[n++] = p;
			break;
		}
	}
	return n;
}

static bool wmd_gno_resolve_parent_template(const char *amxb_path_in,
					    char *parent_dot, size_t parent_sz,
					    unsigned long *cur_inst,
					    bool *have_last_numeric_instance)
{
	char buf[WMD_PATH_BUF];
	char *segv[WMD_GNO_MAX_SEG];
	int n;
	int nparent;

	if (!amxb_path_in || !parent_dot || parent_sz == 0 || !cur_inst || !have_last_numeric_instance)
		return false;
	if (!wmd_snprintf_ok(buf, sizeof(buf), "%s", amxb_path_in))
		return false;
	wmd_gno_strip_trailing_char(buf, '.');
	n = wmd_gno_path_to_segptrs(buf, segv, WMD_GNO_MAX_SEG);
	if (n <= 0)
		return false;
	if (wmd_gno_segment_all_digits(segv[n - 1]))
	{
		*cur_inst = strtoul(segv[n - 1], NULL, 10);
		*have_last_numeric_instance = true;
		nparent = n - 1;
	}
	else
	{
		*cur_inst = 0;
		*have_last_numeric_instance = false;
		nparent = n;
	}
	if (nparent <= 0)
		return false;
	parent_dot[0] = '\0';
	{
		size_t pos = 0;
		int i;

		for (i = 0; i < nparent; i++)
		{
			int w;

			if (pos >= parent_sz)
				return false;
			w = snprintf(parent_dot + pos, parent_sz - pos, "%s%s",
				     (i > 0) ? "." : "", segv[i]);
			if (w < 0 || (size_t)w >= parent_sz - pos)
				return false;
			pos += (size_t)w;
		}
		if (pos + 2 > parent_sz)
			return false;
		parent_dot[pos++] = '.';
		parent_dot[pos] = '\0';
	}
	return true;
}

static void wmd_gno_sort_instance_ids_numeric(char ids[][16], int n)
{
	int a;
	int b;

	for (a = 0; a < n - 1; a++)
	{
		for (b = a + 1; b < n; b++)
		{
			unsigned long ua = strtoul(ids[a], NULL, 10);
			unsigned long ub = strtoul(ids[b], NULL, 10);

			if (ua > ub)
			{
				char tmp[16];

				memcpy(tmp, ids[a], sizeof(tmp));
				memcpy(ids[a], ids[b], 16);
				memcpy(ids[b], tmp, sizeof(tmp));
			}
		}
	}
}

static int wmd_gno_fetch_instance_ids(amxb_bus_ctx_t *bus, const char *parent_dot,
				      char ids[][16], int max_ids)
{
	amxc_var_t dret;
	int st;
	const amxc_var_t *root;
	const amxc_var_t *inst;
	uint32_t i;
	int count = 0;

	if (!bus || !parent_dot)
		return -1;
	amxc_var_init(&dret);
	st = amxb_describe(bus, parent_dot,
			   AMXB_FLAG_PARAMETERS | AMXB_FLAG_OBJECTS | AMXB_FLAG_INSTANCES,
			   &dret, WLMDM_DEFAULT_TIMEOUT);
	if (st != AMXB_STATUS_OK)
	{
		amxc_var_clean(&dret);
		return -1;
	}
	root = wmd_describe_unwrap_to_htable(&dret);
	if (!root)
	{
		amxc_var_clean(&dret);
		return -1;
	}
	inst = amxc_var_get_key(root, "instances", AMXC_VAR_FLAG_DEFAULT);
	if (!inst || amxc_var_type_of(inst) != AMXC_VAR_ID_LIST)
	{
		amxc_var_clean(&dret);
		return 0;
	}
	for (i = 0; count < max_ids; i++)
	{
		amxc_var_t *cv = amxc_var_get_index(inst, i, AMXC_VAR_FLAG_DEFAULT);
		const char *inum;

		if (!cv)
			break;
		inum = amxc_var_constcast(cstring_t, cv);
		if (!inum || !inum[0])
			continue;
		if (!wmd_snprintf_ok(ids[count], 16, "%s", inum))
			continue;
		count++;
	}
	amxc_var_clean(&dret);
	return count;
}

static bool wmd_gno_pick_next_instance(char ids[][16], int n, const char *parent_dot,
				       const char *limit_dot_full,
				       unsigned long cur_inst, bool had_specific,
				       char *next_amxb_dot, size_t next_amxb_sz,
				       char *next_fullpath_dot, size_t next_fp_sz)
{
	char cand_fp[WMD_PATH_BUF];
	char cand_norm[WMD_PATH_BUF];
	int i;

	if (!parent_dot || !limit_dot_full || !next_amxb_dot || next_amxb_sz == 0 || !next_fullpath_dot || next_fp_sz == 0)
		return false;
	wmd_gno_sort_instance_ids_numeric(ids, n);
	for (i = 0; i < n; i++)
	{
		unsigned long idv = strtoul(ids[i], NULL, 10);

		if (had_specific && idv <= cur_inst)
			continue;
		if (!wmd_snprintf_ok(next_amxb_dot, next_amxb_sz, "%s%s.", parent_dot, ids[i]))
			continue;
		if (!wmd_amxb_path_to_fullpath(next_amxb_dot, cand_fp, sizeof(cand_fp)))
			continue;
		if (!wmd_gno_tr181_one_trailing_dot(cand_fp, cand_norm, sizeof(cand_norm)))
			continue;
		if (!wmd_gno_fullpath_under_limit(limit_dot_full, cand_norm))
			continue;
		return wmd_snprintf_ok(next_fullpath_dot, next_fp_sz, "%s", cand_norm);
	}
	return false;
}

static void getNextObject_handler(const void *ctx, const void *req, void *method, void *msg)
{
	struct blob_buf blobBuffer = {};
	struct blob_attr *argsTable[ARRAY_SIZE(get_next_object_policy)] = {};
	char *fullpath, *limitSubtree = NULL;
	uint32_t flags;
	char *nextFullpath = NULL;
	void *blobArray;
	BcmRet ret = BCMRET_INVALID_ARGUMENTS;
	char tmpResp[BUFLEN_128];
	char *resp = NULL;
	char limit_norm[WMD_PATH_BUF];
	char cur_amxb[WMD_PATH_BUF];
	char cur_fp_norm[WMD_PATH_BUF];
	char parent_dot[WMD_PATH_BUF], *p = NULL;
	char next_amxb[WMD_PATH_BUF];
	char next_fp[WMD_PATH_BUF];
	unsigned long cur_inst = 0;
	bool had_inst = false;
	char inst_ids[WMD_GNO_MAX_INST][16];
	int ninst;
	int gst;
	amxc_var_t result;

	bcmuLog_debug("Entered:");

	/*
	 * Prepare the return values in case we return early. Here inserting an array.
	 * if the method call returns early, an arry is created with 0 entries so that we
	 * can make sure that number of arguments returned matches the number of entries
	 * of output policy
	 */
	// coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
	if(UBUS_STATUS_OK != blob_buf_init(&blobBuffer, 0))
	{
		bcmuLog_error("Failed to init blobBuffer!");
		return;  //Just return, can't send ubus reply
	}
	/*
	 * The array name matches the key of the first field of struct
	 * blobmsg_policy get_next_object_out_policy
	 */
	blobArray = blobmsg_open_array(&blobBuffer,
			"fullpath_type_value_profile_writable_isPassword_array");

	/* parse and verify input arguments */
	if(!parseAndVerifyParameters(get_next_object_policy,
				ARRAY_SIZE(get_next_object_policy),
				(struct blob_attr *)msg,
				argsTable))
	{
		bcmuLog_error("invalid parameters");
		goto EXIT_GETNEXTOBJECT;
	}

	fullpath = blobmsg_get_string(argsTable[0]);
	limitSubtree = blobmsg_get_string(argsTable[1]);
	flags = blobmsg_get_u32(argsTable[2]);
	WMD_DBG("fullpath:%s limitSubtree:%s flags:%u \n", fullpath, limitSubtree, flags);
	(void)flags;

	if (!fullpath || fullpath[0] == '\0')
	{
		snprintf(tmpResp, sizeof(tmpResp), "invalid fullpath");
		resp = tmpResp;
		goto EXIT_GETNEXTOBJECT;
	}
	if (amxb_ctx == NULL)
	{
		ret = BCMRET_INVALID_ARGUMENTS;
		snprintf(tmpResp, sizeof(tmpResp), "amxb not connected");
		resp = tmpResp;
		goto EXIT_GETNEXTOBJECT;
	}
	if (!wmd_gno_tr181_one_trailing_dot((limitSubtree && limitSubtree[0]) ? limitSubtree : "Device.",
					   limit_norm, sizeof(limit_norm)))
	{
		ret = BCMRET_INVALID_ARGUMENTS;
		snprintf(tmpResp, sizeof(tmpResp), "invalid limitSubtree");
		resp = tmpResp;
		goto EXIT_GETNEXTOBJECT;
	}
	if (!wmd_gno_tr181_one_trailing_dot(fullpath, cur_fp_norm, sizeof(cur_fp_norm)))
	{
		ret = BCMRET_INVALID_ARGUMENTS;
		snprintf(tmpResp, sizeof(tmpResp), "invalid fullpath");
		resp = tmpResp;
		goto EXIT_GETNEXTOBJECT;
	}
	if (!wmd_gno_fullpath_under_limit(limit_norm, cur_fp_norm))
	{
		ret = BCMRET_INVALID_ARGUMENTS;
		snprintf(tmpResp, sizeof(tmpResp), "fullpath outside limitSubtree");
		resp = tmpResp;
		goto EXIT_GETNEXTOBJECT;
	}
	if (!wmd_fullpath_to_amxb_path(fullpath, cur_amxb, sizeof(cur_amxb)))
	{
		ret = BCMRET_INTERNAL_ERROR;
		snprintf(tmpResp, sizeof(tmpResp), "path too long");
		resp = tmpResp;
		goto EXIT_GETNEXTOBJECT;
	}
	if (!wmd_gno_resolve_parent_template(cur_amxb, parent_dot, sizeof(parent_dot), &cur_inst, &had_inst))
	{
		ret = BCMRET_INVALID_PARAM_NAME;
		snprintf(tmpResp, sizeof(tmpResp), "cannot resolve object template from fullpath");
		resp = tmpResp;
		goto EXIT_GETNEXTOBJECT;
	}

	if ((p = strstr(parent_dot, "{i}")) != NULL)
		*p ='\0';

	ninst = wmd_gno_fetch_instance_ids(amxb_ctx, parent_dot, inst_ids, WMD_GNO_MAX_INST);
	if (ninst < 0)
	{
		ret = BCMRET_INTERNAL_ERROR;
		snprintf(tmpResp, sizeof(tmpResp), "amxb_describe failed for parent path");
		resp = tmpResp;
		goto EXIT_GETNEXTOBJECT;
	}
	if (ninst == 0 || !wmd_gno_pick_next_instance(inst_ids, ninst, parent_dot, limit_norm,
						      cur_inst, had_inst,
						      next_amxb, sizeof(next_amxb),
						      next_fp, sizeof(next_fp)))
	{
		ret = BCMRET_NO_MORE_INSTANCES;
		snprintf(tmpResp, sizeof(tmpResp), "no more instances");
		resp = tmpResp;
		goto EXIT_GETNEXTOBJECT;
	}

	WMD_DBG("next_amxb:%s \n", next_amxb);

	amxc_var_init(&result);
	gst = amxb_get(amxb_ctx, next_amxb, 1, &result, WLMDM_DEFAULT_TIMEOUT);
	if (gst != AMXB_STATUS_OK)
	{
		amxc_var_clean(&result);
		ret = wmd_amxb_status_to_bcmret(gst);
		snprintf(tmpResp, sizeof(tmpResp), "amxb_get failed: %d", gst);
		resp = tmpResp;
		goto EXIT_GETNEXTOBJECT;
	}
	wmd_amxb_append_object_params_to_blob(&blobBuffer, &result, next_fp);
	amxc_var_clean(&result);

	nextFullpath = strdup(next_fp);
	if (!nextFullpath)
	{
		ret = BCMRET_RESOURCE_EXCEEDED;
		snprintf(tmpResp, sizeof(tmpResp), "out of memory");
		resp = tmpResp;
		goto EXIT_GETNEXTOBJECT;
	}
	ret = BCMRET_SUCCESS;
	snprintf(tmpResp, sizeof(tmpResp), "getNextObject OK");
	resp = tmpResp;
	bcmuLog_notice("getNextObject (amxb): nextFullpath=%s parent=%s cur=%lu had_inst=%d",
		       next_fp, parent_dot, (unsigned long)cur_inst, had_inst ? 1 : 0);

EXIT_GETNEXTOBJECT:
	blobmsg_close_array(&blobBuffer, blobArray);
	if(!nextFullpath)
		nextFullpath = strdup(" ");
	blobmsg_add_string(&blobBuffer, "nextFullpath", nextFullpath);
	blobmsg_add_string(&blobBuffer, "response", resp? resp : getErrorResp(ret));
	blobmsg_add_u32(&blobBuffer, "result", ret);
	if (resp)
	{
		WMD_DBG("nextFullpath:%s response:%s ret:%u\n", nextFullpath, resp, ret);
	}
	else
	{
		WMD_DBG("nextFullpath:%s response:%s ret:%u\n", nextFullpath, getErrorResp(ret), ret);
	}


	ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req, blobBuffer.head);

	blob_buf_free(&blobBuffer);
	free(nextFullpath);

	bcmuLog_debug("Exit, ret=%d", ret);
	return;

}

static void mdmOp_handler(const void *ctx, const void *req, void *method, void *msg)
{
   struct blob_buf blobBuffer = {};
   struct blob_attr *blogMsg = (struct blob_attr *)msg;
   struct blob_attr *argsTable[ARRAY_SIZE(mdm_op_policy)] = {};

   char *op;
   char *args;
   BcmRet ret = BCMRET_SUCCESS;
   char *retData = NULL;

   bcmuLog_debug("Entered:");

   // coverity[var_deref_model] Coverity mistakenly thinks we might go down the wrong path in blob_add and deref a NULL attr ptr, but it's impossible
   if(UBUS_STATUS_OK != blob_buf_init(&blobBuffer, 0))
   {
      bcmuLog_error("Failed to init blobBuffer!");
      return;  //Just return, can't send ubus reply
   }

   if(0 != blobmsg_parse(mdm_op_policy, ARRAY_SIZE(mdm_op_policy),
            argsTable,
            blob_data(blogMsg),
            blob_len(blogMsg)))
   {
      goto EXIT_MDMOP;
   }

   op = blobmsg_get_string(argsTable[0]);
   args = blobmsg_get_string(argsTable[1]);
   bcmuLog_notice("mdmOp=%s args=%s", op, args);
   fprintf(stderr, "[%s]mdmOp=%s args=%s\n", __func__,op, args);


EXIT_MDMOP:
   blobmsg_add_string(&blobBuffer, "retData", retData? retData : "");
   blobmsg_add_u32(&blobBuffer, "result", ret);
   ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req, blobBuffer.head);

   blob_buf_free(&blobBuffer);

   bcmuLog_debug("Exit, ret=%d", ret);

   return;

}

#endif /* BUILD_NEO_BDK */
