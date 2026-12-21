/***********************************************************************
 *
 *  Copyright (c) 2024 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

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
#include <assert.h>
#include <json-c/json_object.h>
#include "cms_util.h"
#include "cms_log.h"
#include "nfm_helper.h"
#include "common_util.h"

int search_nfm_instance(json_object *jso_root,
						const char *nfm_generic_path,
						const InstanceIdStack *parent_iidStack,
						const KeyParamInfo *key_info,
						const KeyParamValue *nfm_key_value,
						UINT32 *instance_id)
{
	const json_object *jso;
	size_t array_len;
	size_t i, j;
	bool matched;

	jso = walk_nfm_fullpath(jso_root, nfm_generic_path, parent_iidStack, false);
	if (jso == NULL)
	{
		cmsLog_notice("Failed to locate %s %s", nfm_generic_path,
				cmsMdm_dumpIidStack(parent_iidStack));
		return -1;
	}

	/* jso must be of json_type_array, or the
	 * nfm_generic_path must match one
	 * of the wfa fake list items.
	 */
	if (json_object_get_type(jso) != json_type_array &&
		!is_wfa_fake_list(nfm_generic_path))
	{
		cmsLog_error("search_nfm_instance: %s %s is not json_type_array or a wfa fake list!",
				nfm_generic_path,
				cmsMdm_dumpIidStack(parent_iidStack));
		return -1;
	}

	/* if nfm_generic_path is a fake list, it means it is just a json_object
	 * here in the nfm json tree. Just pretend it is a json array with length
	 * 1, and check if the value of key parameters match.
	 */
	if (is_wfa_fake_list(nfm_generic_path))
	{
		matched = true;

		for (j = 0; j < key_info->num_keys; j++)
		{
			json_object *jval;
			if (json_object_object_get_ex(jso,
						key_info->key_map[j].nfm_param_name, &jval))
			{
				const char *val = json_object_get_string(jval);
				const char *in = json_object_get_string(nfm_key_value->val[j].u.npv.data);
				if (cmsUtl_strcmp(val, in) != 0)
				{
					cmsLog_debug("value mismatch, skip this nfm instance...");
					matched = false;
				}
			}
			else
			{
				cmsLog_error("Failed to read %s%s at %s", nfm_generic_path,
						key_info->key_map[j].nfm_param_name,
						cmsMdm_dumpIidStack(parent_iidStack));
				matched = false;
			}
		}

		if (matched)
		{
			*instance_id = 1;
			cmsLog_notice("found nfm instance at %d", *instance_id);
		}
		return matched ? 0 : -1;
	}

	/* Handle the case of real json array. */
	matched = false;
	array_len = json_object_array_length(jso);
	for (i = 0; (matched == false) && i < array_len; i++)
	{
		bool keepon = true;
		json_object *child = json_object_array_get_idx(jso, i);

		for (j = 0; keepon && j < key_info->num_keys; j++)
		{
			json_object *jval;

			if (json_object_object_get_ex(child,
					key_info->key_map[j].nfm_param_name, &jval))
			{
				const char *val = json_object_get_string(jval);
				const char *in = json_object_get_string(nfm_key_value->val[j].u.npv.data);
				if (cmsUtl_strcmp(val, in) != 0)
				{
					cmsLog_debug("value mismatch, skip this nfm instance...");
					keepon = false;
				}
			}
			else
			{
				cmsLog_error("Failed to read %s%s", json_object_get_string(child),
						key_info->key_map[j].nfm_param_name);
				keepon = false;
			}
		}

		if (j == key_info->num_keys && keepon)
		{
			/* We have found the instance, return the result. */
			matched = true;
			*instance_id = i + 1;
			cmsLog_notice("found nfm instance at %d", *instance_id);
		}
	}
	return matched ? 0 : -1;
}

json_object *walk_nfm_fullpath(json_object *jso_root,
							   const char *nfm_generic_path,
							   const InstanceIdStack *iidStack,
							   bool create)
{
	int ret = 0;
	int i;
	int len;
	char *buf;
	char *p, *q;
	size_t current_depth = 0;
	json_object *jobj = jso_root;
	json_object *jnext = NULL;

	buf = cmsMem_strdup(nfm_generic_path);
	assert(buf != NULL);

	p = NULL;
	q = buf;
	len = strlen(buf);
	for (i = 0; i < len; i++)
	{
		if (buf[i] != '.')
		{
			continue;
		}

		if (p != NULL)
		{
			q = p + 1;
		}
		p = &buf[i];
		*p = '\0';
		/* between q and p is the current token. */
		cmsLog_debug("token=%s", q);
		if (cmsUtl_strcmp(q, "{i}") == 0)
		{
			UINT32 index;
			index = INSTANCE_ID_AT_DEPTH(iidStack, current_depth);
			if (index == 0)
			{
				cmsLog_notice("Running out of iidStack %s, nfm_generic_path=%s",
						cmsMdm_dumpIidStack(iidStack), nfm_generic_path);
				break;
			}

			if (json_object_get_type(jobj) == json_type_array)
			{
				jnext = json_object_array_get_idx(jobj, index-1);
				if (jnext == NULL)
				{
					cmsLog_notice("Failed to locate at depth %zu", current_depth);
					ret = -1;
					break;
				}
			}
			else
			{
				if (index != 1)
				{
					cmsLog_error("wfa fake list node instanceId is always 1!\n");
					ret = -1;
					break;
				}
				jnext = jobj;
			}
			current_depth++;
		}
		else
		{
			if (!json_object_object_get_ex(jobj, q, &jnext))
			{
				if (create)
				{
					json_object *jchild;
					char subtree_path[MAX_PATH_LEN]={0};

					cmsUtl_strncpy(subtree_path, nfm_generic_path, p - buf + 2);
					/* peek ahead to see if we should add a new json array. */
					cmsLog_debug("p+1=%s", p + 1);
					cmsLog_debug("subtree_path=%s", subtree_path);
					if (strncmp(p + 1, "{i}.", strlen("{i}.")) == 0 &&
						!is_wfa_fake_list(subtree_path))
					{
						/* Create a json array to the subtree if it is followed by ".{i}."
						 * notation and if this node is NOT a wfa fake list node.
						 */
						jchild = json_object_new_array();
						cmsLog_notice("Created new json array at %s", q);
					}
					else
					{
						jchild = json_object_new_object();
						cmsLog_notice("Created new json object at %s", q);
					}
					ret = json_object_object_add(jobj, q, jchild);
					if (ret == 0)
					{
						jnext = jchild;
					}
					else
					{
						json_object_put(jchild);
						break;
					}
				}
				else
				{
					cmsLog_notice("Failed to locate %s", q);
					ret = -1;
					break;
				}
			}
			else
			{
				cmsLog_debug("Found jnext at %s", q);
			}
		}
		jobj = jnext;
	}
	cmsMem_free(buf);
	return (ret == 0) ? jobj : NULL;
}

int add_nfm_instance(json_object *jso_root,
					 const char *nfm_generic_obj_path,
					 const InstanceIdStack *nfm_stack,
					 const KeyParamInfo *key_info,
					 KeyParamValue *nfm_key_value,
					 UINT32 *instance_id)
{
	int i;
	int ret = 0;
	json_object *jso, *jchild;
	size_t len;

	/* Add a new instance in the json array specified by nfm_generic_obj_path and nfm_stack. */
	jso = walk_nfm_fullpath(jso_root, nfm_generic_obj_path, nfm_stack, true);
	if (jso == NULL)
	{
		cmsLog_notice("Failed to locate %s %s", nfm_generic_obj_path, cmsMdm_dumpIidStack(nfm_stack));
		return -1;
	}
	/* jso can be of json_type_array, but it can also be json_type_object if
	 * nfm_generic_obj_path is a wfa fake list node.
	 */
	if (json_object_get_type(jso) == json_type_array)
	{
		jchild = json_object_new_object();
		if (jchild == NULL)
		{
			return -1;
		}

		if (json_object_array_add(jso, jchild) == -1)
		{
			json_object_put(jchild);
			return -1;
		}
		len = json_object_array_length(jso);
	}
	else
	{
		/* If we reach here it means jso is a wfa fake list.*/
		jchild = jso;
		len = 1;
	}

	cmsLog_notice("added instance for %s iidStack %s", nfm_generic_obj_path,
			cmsMdm_dumpIidStack(nfm_stack));

	/* Fill in the values of key parameters to the newly created dm instance. */
	for (i = 0; i < key_info->num_keys; i++)
	{
		ret = json_object_object_add(jchild, key_info->key_map[i].nfm_param_name,
							   nfm_key_value->val[i].u.npv.data);
		if (ret != 0)
		{
			break;
		}
		else
		{
			/* the value of nfm key parameter is stolen (it is a json_object),
			 * its owner ship is transferred to jchild.
			 */
			nfm_key_value->val[i].u.npv.data = NULL;
		}
	}

	if (ret == 0)
	{
		*instance_id = (UINT32) len;
	}
	return ret;
}

int apply_nfm_value(json_object *jso_root,
					const char *target_generic_path,
					const InstanceIdStack *iidStack,
					GenericParamValue *val)
{
	json_object *jparent;
	char *parent = NULL, *key = NULL;
	int ret;

	ret = get_parent_obj(target_generic_path, &parent, &key);
	if (ret == 0)
	{
		jparent = walk_nfm_fullpath(jso_root, parent, iidStack, true);
		if (jparent != NULL)
		{
			if (json_object_object_add(jparent, key, val->u.npv.data) == 0)
			{
				/* steal the json value from val. */
				cmsLog_notice("Added %s to %s", key, parent);
				val->u.npv.data = NULL;
			}
			else
			{
				cmsLog_error("Failed to add json object");
				ret = -1;
			}
		}
		else
		{
			cmsLog_error("Failed to locate jparent!");
		}
		cmsMem_free(parent);
		cmsMem_free(key);
	}
	else
	{
		cmsLog_error("Failed to extract parent/key from %s", target_generic_path);
	}
	return ret;
}

int get_nfm_key_values(const void *parent, const KeyParamInfo *key_info, KeyParamValue *key_value)
{
	int ret = 0;
	const json_object *parent_jso = (const json_object *)parent;
	json_bool found;
	json_object *jkey;
	int j;

	for (j = 0; j < key_info->num_keys; j++)
	{
		found = json_object_object_get_ex(parent_jso,
										  key_info->key_map[j].nfm_param_name,
										  &jkey);

		/* Need to increase ref count to jkey as the key_value will be freed in the caller. */
		jkey = json_object_get(jkey);
		key_value->val[j].u.npv.data = jkey;
		if (!found)
		{
			cmsLog_error("couldn't find key param value for %s", 
					key_info->key_map[j].nfm_param_name);
			ret = -1;
			break;
		}
	}
	return ret;
}
