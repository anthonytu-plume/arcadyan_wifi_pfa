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

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <assert.h>
#include <json-c/json_object.h>

#include "cms_util.h"
#include "cms_log.h"
#include "static_mapping.h"
#include "dm_key_param_table.h"

char* get_subtree_path(const char *generic_path)
{
	char *p, *q = NULL;
	char *buf, *result;

	result = buf = cmsMem_strdup(generic_path);
	if (buf == NULL)
	{
		cmsLog_error("Failed to allocate memory!");
		return NULL;
	}

	//search for the last occurance of ".{i}." and store it in q.
	for (;;)
	{
		p = strstr(buf, ".{i}.");
		if (p == NULL)
		{
			break;
		}
		q = p;
		buf = p + 1;
	}

	if (q != NULL)
	{
		*(q + strlen(".{i}.")) = '\0';
		return result;
	}
	cmsMem_free(result);
	return NULL;
}

int trim_subtree_to_depth(char *subtree, UINT32 depth)
{
	int i;
	char *p, *q, *buf;

	if (depth < 1)
	{
		return -1;
	}

	buf = subtree;
	q = NULL;
	for (i = 0; i < depth; i++)
	{
		p = strstr(buf, ".{i}.");
		if (p == NULL)
		{
			break;
		}
		q = p;
		buf = p + strlen(".{i}.");
	}

	if (i == depth && q != NULL)
	{
		*(q + strlen(".{i}.")) = '\0';
	}
	return 0;
}

void free_generic_param_value(GenericParamValue *val)
{
	switch (val->domain)
	{
		case DOMAIN_DM:
			cmsMem_free(val->u.dpv.data);
			break;

		case DOMAIN_NFM:
			json_object_put(val->u.npv.data);
			break;

		default:
			cmsLog_error("Unrecognized domain %d!", val->domain);
			break;
	}
	return;
}

void free_key_value(KeyParamValue *key_param_value)
{
	int i;
	for (i = 0; i < key_param_value->num_keys; i++)
	{
		free_generic_param_value(&key_param_value->val[i]);
	}
	return;
}

void initialize_key_value(KeyParamValue *key_param_value,
						  const KeyParamInfo *key_info,
						  DataDomain domain)
{
	int i;

	assert(key_param_value);
	assert(key_info);
	key_param_value->num_keys = key_info->num_keys;
	for (i = 0; i < key_info->num_keys; i++)
	{
		key_param_value->val[i].domain = domain;
		switch (domain)
		{
			case DOMAIN_NFM:
				key_param_value->val[i].u.npv.type = key_info->key_map[i].nfm_param_type;
				break;

			case DOMAIN_DM:
				key_param_value->val[i].u.dpv.type = key_info->key_map[i].dm_param_type;
				break;

			default:
				cmsLog_error("can't handle domain %d\n", domain);
				break;
		}
	}
}

int compare_iidStack(const InstanceIdStack *s1, const InstanceIdStack *s2)
{
	UINT32 i;
	if (s1->currentDepth != s2->currentDepth)
	{
		return -1;
	}

	for (i = 0; i < s1->currentDepth; i++)
	{
		if (s1->instance[i] != s2->instance[i])
		{
			return -1;
		}
	}
	return 0;
}

const char *get_generic_param_value_string(const GenericParamValue *val)
{
	if (val == NULL)
	{
		cmsLog_error("val is NULL");
		return NULL;
	}

	switch (val->domain)
	{
		case DOMAIN_DM:
			return val->u.dpv.data;
			break;

		case DOMAIN_NFM:
			return json_object_get_string(val->u.npv.data);
			break;

		default:
			cmsLog_error("Can't handle domain %d", val->domain);
			break;
	}
	return NULL;
}

int get_parent_obj(const char *generic_path, char **parent, char **key)
{
	char *buf, *p;
	size_t len, sublen;
	int i;
	int ret = -1;

	buf = cmsMem_strdup(generic_path);
	if (buf == NULL)
	{
		cmsLog_error("Failed to allocate memory!");
		return -1;
	}

	len = strlen(buf);
	sublen = strlen(".{i}.");
	if (len > sublen)
	{
		p = &buf[len - sublen];
		if (cmsUtl_strcmp(p, ".{i}.") == 0)
		{
			*p = '\0';
			len = strlen(buf);
		}
	}

	if (buf[len - 1] == '.')
	{
		cmsMem_free(buf);
		cmsLog_error("The last character can't be \'.\'");
		return -1;
	}

	p = NULL;
	cmsLog_debug("buf=%s, len=%zu", buf, len);
	for (i = 0; i < len; i++)
	{
		if (buf[i] == '.')
		{
			p = &buf[i];
		}
	}

	cmsLog_debug("p=%p, buf=%p", p, buf);
	if (p != NULL)
	{
		/* p should point to the last occurance of '.',
		 */
		*key = cmsMem_strdup(p + 1);
		*(p + 1) = '\0';
		*parent = cmsMem_strdup(buf);
		if (*key == NULL || *parent == NULL)
		{
			cmsLog_error("Failed to allocate memory!");
			cmsMem_free(*key);
			cmsMem_free(*parent);
			*key = NULL;
			*parent = NULL;
			ret = -1;
		}
		else
		{
			ret = 0;
			cmsLog_notice("Setting key=%s, parent=%s", *key, *parent);
		}
	}
	cmsMem_free(buf);
	return ret;
}

bool is_wfa_fake_list(const char *generic_path)
{
	int i;

	for (i = 0; i < wfa_fake_list_table_size; i++)
	{
		if (cmsUtl_strcmp(generic_path, wfa_fake_list_table[i]) == 0)
		{
			return true;
		}
	}
	return false;
}

bool is_instance_node(const char *generic_path)
{
	size_t len;
	size_t sublen;

	len = strlen(generic_path);
	sublen = strlen(".{i}.");
	if (len > sublen)
	{
		if (cmsUtl_strcmp(generic_path + len - sublen, ".{i}.") == 0)
		{
			return true;
		}
	}
	return false;
}

