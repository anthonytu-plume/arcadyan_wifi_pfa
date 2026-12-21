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

#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include <json-c/json_object.h>

#include "cms_phl.h"
#include "cms_obj.h"
#include "cms_util.h"
#include "cms_mdm.h"
#include "cms_log.h"
#include "bcm_generic_hal_utils.h"
#include "bcm_retcodes.h"

#include "traversal_context.h"
#include "common_util.h"
#include "dm_key_param_table.h"
#include "instance_mapping.h"
#include "dm_helper.h"
#include "nfm_helper.h"

static int get_key_values(DataDomain domain, const void *parent, const char *generic_obj_path,
		const InstanceIdStack *iidStack, const KeyParamInfo *key_info, KeyParamValue *key_value)
{
	int ret = 0;

	if (domain == DOMAIN_NFM)
	{
		ret = get_nfm_key_values(parent, key_info, key_value);
	}
	else
	{
		ret = get_dm_key_values(generic_obj_path, iidStack, key_info, key_value);
	}

	return ret;
}

static int search_target_instance(DataDomain domain,
								  json_object *jso_root,
								  const char *generic_obj_path,
								  const InstanceIdStack *parent_stack,
								  const KeyParamInfo *key_info,
								  const KeyParamValue *target_key_value,
								  UINT32 *instance_id)
{
	if (domain == DOMAIN_NFM)
	{
		return search_nfm_instance(jso_root, generic_obj_path, parent_stack,
				key_info, target_key_value, instance_id);
	}
	else if (domain == DOMAIN_DM)
	{
		return search_dm_instance(generic_obj_path, parent_stack,
				key_info, target_key_value, instance_id);
	}
	return -1;
}

static int add_target_instance(DataDomain domain,
							   json_object *jso_root,
							   const char *target_generic_obj_path,
							   const InstanceIdStack *target_parent_stack,
							   const KeyParamInfo *key_info,
							   KeyParamValue *target_key_value,
							   UINT32 *instance_id)
{
	if (domain == DOMAIN_NFM)
	{
		return add_nfm_instance(jso_root, target_generic_obj_path,
				target_parent_stack, key_info, target_key_value, instance_id);
	}
	else if (domain == DOMAIN_DM)
	{
		return add_dm_instance(target_generic_obj_path,
							   target_parent_stack,
							   key_info,
							   target_key_value,
							   instance_id);
	}
	return -1;
}

int do_instance_mapping(struct traversal_context *context,
						const void *parent,
						const NfmDmMappingParam *p,
						InstanceIdStack *iidStack, 
						DIRECTION direction,
						bool add_if_not_found)
{
	char *src_subtree_path = NULL;
	char *src_parent_subtree_path = NULL;
	char *target_subtree_path = NULL;
	char *target_parent_subtree_path = NULL;
	DataDomain src_domain;
	DataDomain target_domain;
	InstanceIdStack target_parent_stack = EMPTY_INSTANCE_ID_STACK;
	int ret = 0;
	const KeyParamEntry *dp;
	const KeyParamInfo *key_info;
	KeyParamValue src_key_value = {0};
	KeyParamValue target_key_value = {0};
	int j;
	char buf[256] = {0};
	char buf_1[256] = {0};

	if (direction == N2D)
	{
		src_subtree_path = get_subtree_path(p->ni.generic_path);
		target_subtree_path = get_subtree_path(p->mi.generic_path);
		src_domain = DOMAIN_NFM;
		target_domain = DOMAIN_DM;
	}
	else
	{
		src_subtree_path = get_subtree_path(p->mi.generic_path);
		target_subtree_path = get_subtree_path(p->ni.generic_path);
		src_domain = DOMAIN_DM;
		target_domain = DOMAIN_NFM;
	}

	if (src_subtree_path == NULL || target_subtree_path == NULL)
	{
		/* if src_subtree_path or target_subtree_path is NULL,
		 * it means this node is not an instance node or in an 
		 * instance subtree (a.b.{i}.c.}. Simply return empty
		 * instanceIdStack for instance mapping.
		 */
		memset(iidStack, 0x0, sizeof(InstanceIdStack));
		return 0;
	}

	cmsLog_notice("src_subtree_path=%s, iidstack=%s", src_subtree_path,
			cmsMdm_dumpIidStack(&context->stack));

	cmsLog_notice("target_subtree_path=%s", target_subtree_path);

	cmsMdm_dumpIidStackToBuf(&context->im_cache.src_stack, (char *)&buf, sizeof(buf));
	cmsMdm_dumpIidStackToBuf(&context->im_cache.target_stack, (char *)&buf_1, sizeof(buf_1));
	cmsLog_notice("im_cache:{src_subtree_path=%s, src_stack=%s, target_stack=%s}",
			context->im_cache.src_subtree_path,
			buf, buf_1);

	/* Sometimes the src_subtree_path ends with ".{i}." but the context->stack
	 * doesn't have that depth of iidStack. For example:
	 * dir = N2D,
	 * src_subtree_path = "wfa-dataelements:Network.DeviceList.{i}.BTMSteeringDisallowedSTAList.{i}."
	 * context->stack={1}
	 * It is possible because at this point, we are mapping againt the whole array in wfa, not any
	 * item inside that array. In this case, we need to trim the src_subtree_path based on the depth
	 * of context->stack in reflect the real subtree, which is
	 * "wfa-dataelements:Network.DeviceList.{i}."
	 */
	ret = trim_subtree_to_depth(src_subtree_path, context->stack.currentDepth);
	if (ret == -1)
	{
		cmsLog_notice("Failed to trim src_subtree_path %s with iidStack depth %d",
				src_subtree_path, context->stack.currentDepth);
		ret = MAPPING_INTERNAL_ERROR;
		goto exit;
	}

	/* Search in the cache for possible hit. */
	ret = strncmp(context->im_cache.src_subtree_path, src_subtree_path, strlen(src_subtree_path));
	if (ret == 0)
	{
		/* static path match, but it doesn't mean a cache hit yet.
		 * We need to further check the instanceIdStack.
		 */
		InstanceIdStack cached_stack;
		cached_stack = context->im_cache.src_stack;
		if (cached_stack.currentDepth > context->stack.currentDepth)
		{
			cached_stack.currentDepth = context->stack.currentDepth;
		}

		if (0 == compare_iidStack(&context->stack, &cached_stack))
		{
			/* cache hit, set iidStack. Note the depth of the iidStack
			 * should be the same as contex->stack. This is to accommodate the case as below:
			 * im_cache.src_subtree_path="A.B.C.{i}.D.{i}, im_cache.src_stack=[1,2]
			 * im_cache.target_stack=[4,5]
			 * src_subtree_path="A.B.C.{i}.", stack=[1]
			 * Here the returned iidStack should be for the current subtree should be:
			 * [4]
			 */
			*iidStack = context->im_cache.target_stack;
			iidStack->currentDepth = context->stack.currentDepth;
			ret = 0;
			cmsLog_notice("cache hit: target_stack=%s", cmsMdm_dumpIidStack(iidStack));
			goto exit;
		}
	}

	/* If we reach here, it means we need to do instance mapping.
	 * We assumed that the parent subtree has already been resolved during
	 * the NFM traversal, as that is a depth-first traversal and the
	 * instances should be resolved along the way. We also relied on the
	 * assumption that the tree structures of NFM wfa and TR181 dataelements are
	 * identical, with instance numbers and node names differ only.
	 */
	cmsLog_notice("cache miss: resolving %s stack %s", src_subtree_path,
													   cmsMdm_dumpIidStack(&context->stack));

	src_parent_subtree_path = cmsMem_strdup(src_subtree_path);
	if (src_parent_subtree_path == NULL)
	{
		cmsLog_error("Failed to allocate src_parent_subtree_path!");
		ret = MAPPING_INTERNAL_ERROR;
		goto exit;
	}

	ret = trim_subtree_to_depth(src_parent_subtree_path,
			(context->stack.currentDepth > 0) ? context->stack.currentDepth - 1 : 0);
	if (ret == 0)
	{
		cmsLog_notice("src_parent_subtree_path = %s", src_parent_subtree_path);
		ret = strncmp(context->im_cache.src_subtree_path, src_parent_subtree_path,
					  strlen(src_parent_subtree_path));
		if (ret == 0)
		{
			InstanceIdStack cached_stack;
			InstanceIdStack src_parent_stack;

			src_parent_stack = context->stack;
			src_parent_stack.currentDepth--;
			cached_stack = context->im_cache.src_stack;
			cached_stack.currentDepth = src_parent_stack.currentDepth;
			if (0 == compare_iidStack(&src_parent_stack, &cached_stack))
			{
				target_parent_stack = context->im_cache.target_stack;
				target_parent_stack.currentDepth = src_parent_stack.currentDepth;
				cmsMdm_dumpIidStackToBuf(&src_parent_stack, (char *)&buf, sizeof(buf));
				cmsMdm_dumpIidStackToBuf(&target_parent_stack, (char *)&buf_1, sizeof(buf_1));
				cmsLog_notice("cache hit for src_parent_subtree_path %s, src_parent_stack=%s, target_parent_stack=%s",
						src_parent_subtree_path,
						buf, buf_1);
			}
		}
		else
		{
			cmsLog_error("Unexpected: parent subtree is not resolved! %s, %s",
					src_parent_subtree_path, cmsMdm_dumpIidStack(&context->stack));
			ret = MAPPING_INTERNAL_ERROR;
			goto exit;
		}
	}
	else
	{
		cmsLog_notice("No parent subtree, just set parent_iidStack to empty iidStack.");
		ret = 0;
	}

	dp = get_key_param_info(target_subtree_path, target_domain);
	if (dp == NULL)
	{
		cmsLog_error("Unable to locate key parameter names for %s", target_subtree_path);
		ret = MAPPING_INTERNAL_ERROR;
		goto exit;
	}

	key_info = &dp->key_info;
	initialize_key_value(&src_key_value, key_info, src_domain);
	initialize_key_value(&target_key_value, key_info, target_domain);

	cmsLog_notice("retrieving values of the key parameters in src domain...");
	/* retrieve the value of key parameters from src domain,
	 * and convert it to target domain values.
	 */
	ret = get_key_values(src_domain, parent, src_subtree_path,
				&context->stack, key_info, &src_key_value);

	if (ret != 0)
	{
		cmsLog_error("Failed to look up source key param values");
		ret = MAPPING_INTERNAL_ERROR;
		goto exit;
	}

	for (j = 0; ret == 0 && j < key_info->num_keys; j++)
	{
		src_key_value.val[j].domain = src_domain;
		target_key_value.val[j].domain = target_domain;
		ret = do_value_mapping(key_info->key_map[j].vmapper,
							   &src_key_value.val[j],
							   &target_key_value.val[j]);
		if (ret != 0)
		{
			cmsLog_error("Failed to convert key value from source format to target format!");
			ret = MAPPING_INTERNAL_ERROR;
		}
	}

	if (ret == 0)
	{
		UINT32 instance_id = 0;

		cmsLog_notice("Searching for target instance using the value of key parameters...");
		ret = search_target_instance(target_domain,
									 context->jso_root,
									 target_subtree_path,
									 &target_parent_stack,
									 &dp->key_info,
									 &target_key_value,
									 &instance_id);

		if (ret != 0)
		{
			if (!add_if_not_found)
			{
				cmsLog_notice("couldn't find matched target instance!");
				ret = MAPPING_NOT_FOUND;
				goto exit;
			}
			/* the case of adding an instance to dm */
			cmsLog_notice("couldn't find matched target instance, add one...");
			ret = add_target_instance(target_domain,
									  context->jso_root,
									  target_subtree_path,
									  &target_parent_stack,
									  &dp->key_info,
									  &target_key_value,
									  &instance_id);
		}
		else
		{
			cmsLog_notice("found target instance %d", instance_id);
		}

		if (ret == 0)
		{
			/* Store the resolved [nfm_subtree_path <-> DM instance id stack] mapping */
			cmsLog_notice("update im_cache...");
			cmsUtl_strncpy(context->im_cache.src_subtree_path, src_subtree_path,
						   sizeof(context->im_cache.src_subtree_path));
			context->im_cache.src_stack = context->stack;
			context->im_cache.target_stack = target_parent_stack;
			PUSH_INSTANCE_ID(&context->im_cache.target_stack, instance_id);
			*iidStack = context->im_cache.target_stack;
			dump_context(context);
		}
	}

exit:
	cmsMem_free(src_parent_subtree_path);
	cmsMem_free(src_subtree_path);
	cmsMem_free(target_parent_subtree_path);
	cmsMem_free(target_subtree_path);
	free_key_value(&src_key_value);
	free_key_value(&target_key_value);
	return ret;
}

const KeyParamEntry* get_key_param_info(const char *generic_path, DataDomain domain)
{
	int i;
	for (i = 0; i < dm_key_param_table_size; i++)
	{
		switch (domain)
		{
			case DOMAIN_DM:
				if (cmsUtl_strcmp(dm_key_param_table[i].dm_generic_obj_path, generic_path) == 0)
				{
					return &dm_key_param_table[i];
				}
				break;

			case DOMAIN_NFM:
				if (cmsUtl_strcmp(dm_key_param_table[i].nfm_generic_obj_path, generic_path) == 0)
				{
					return &dm_key_param_table[i];
				}
				break;

			default:
				break;
		}
	}
	return NULL;
}

