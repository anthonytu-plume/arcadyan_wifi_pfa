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

#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <json-c/json_object.h>
#include <json-c/json_visit.h>
#include <json-c/linkhash.h>
#include <assert.h>
#include <stdbool.h>

#include "cms_log.h"
#include "cms_util.h"
#include "cms_obj.h"
#include "mdm_types.h"
#include "mdm.h"

#include "mdm_visit.h"
#include "traversal_context.h"
#include "NFM_generic_traversal.h"
#include "generic_mapping.h"
#include "static_mapping.h"
#include "instance_mapping.h"
#include "dm_key_param_table.h"
#include "common_util.h"

static int N2D_mapping(struct traversal_context *context, json_object *parent_jso, json_object *jso,
						size_t *jso_index)
{
	struct json_object *jchild = NULL;
	const char *nfm_key;
	const KeyParamEntry *dp;

	if (jso_index != NULL ||
		(is_wfa_fake_list(context->generic_path) && context->param_name[0] == '\0'))
	{
		/* if this item is in a list, it must be resolved first by mapping its key parameters.
		 * In this way its subtree mappings can be properly resolved by looking at their parent
		 * subtree instance mappings.
		 */
		dp = get_key_param_info(context->generic_path, DOMAIN_NFM);
		if (dp != NULL)
		{
			/* jso is an instance node we are interested in, resolve it now. */
			nfm_key = (const char *)&dp->key_info.key_map[0].nfm_param_name;
			strncpy((char *)&context->param_name, nfm_key, sizeof(context->param_name) - 1);
			cmsLog_notice("force resolving %s%s", context->generic_path, nfm_key);
			if (json_object_object_get_ex(jso, nfm_key, &jchild))
			{
				return do_mapping(context, jso, jchild, N2D);
			}
		}
	}
	return do_mapping(context, parent_jso, jso, N2D);
}

/* In this foreach function called during WFA json database traversal, a generic path
 * will be constructed based on the json objects visited. The notation for the generic
 * path is the same as the notation used in TR181 data model, with below rules:
 * 1. if a json object(can be json value, json object or a json array) B is referenced
 * as key "B" in anothor json object, we add ".B" notation to the generic path.
 * 2. if a json object is an array, add ".{i}." notation to present it as an array.
 * 3. the root node for a WFA json database is "wfa-dataelements:Network"
 * The purpose of this construction is for ease of representation for static mapping.
 * Example generic path representation of WFA json node:
 * "wfa-dataelements:Network.DeviceList.{i}.APMLD.{i}.APMLDConfig.EMLSREnabled"
 */
int foreach_jso_userfunc(json_object *jso, int flags, json_object *parent_jso,
		const char *jso_key, size_t *jso_index, void *userarg)
{
	struct traversal_context *context = (struct traversal_context *)userarg;

	if (flags != JSON_C_VISIT_SECOND)
	{
		size_t len; 
		int ret;

		memset(context->param_name, 0x0, sizeof(context->param_name));
		switch (json_object_get_type(jso))
		{
			case json_type_object:
				if (jso_key != NULL)
				{
					len = strlen(context->generic_path);
					strncat((char *)&context->generic_path, jso_key,
							sizeof(context->generic_path) - len - 1);
					len += strlen(jso_key);

					strncat((char *)&context->generic_path, ".",
							sizeof(context->generic_path) - len - 1);
					len++;

					if (is_wfa_fake_list(context->generic_path))
					{
						strncat((char *)&context->generic_path, "{i}.",
								sizeof(context->generic_path) - len - 1);
						cmsLog_notice("wfa fake list node: push instance id 1 to its stack");
						PUSH_INSTANCE_ID(&context->stack, 1);
					}
				}
				else if (jso_index != NULL)
				{
					cmsLog_notice("visiting json_type_object: push instance id %zu", *jso_index + 1);
					PUSH_INSTANCE_ID(&context->stack, *jso_index + 1);
				}
				break;

			case json_type_array:
				if (jso_key != NULL)
				{
					len = strlen(context->generic_path);
					strncat((char *)&context->generic_path, jso_key,
							sizeof(context->generic_path) - len - 1);
					len += strlen(jso_key);
					strncat((char *)&context->generic_path, ".{i}.",
							sizeof(context->generic_path) - len - 1);
				}
				else if (jso_index != NULL)
				{
					cmsLog_notice("visiting json_type_array: push instance id %zu", *jso_index + 1);
					PUSH_INSTANCE_ID(&context->stack, *jso_index + 1);
				}
				break;

			default:
				/* leaf nodes on the JSON tree. */
				if (jso_key != NULL)
				{
					strncpy((char *)&context->param_name, jso_key,
							sizeof(context->param_name) - 1);
				}
				else if (jso_index != NULL)
				{
					/* For leaf node which is also a member of an array, 
					 * this should be handled at its parent object level.
					 * */
					return JSON_C_VISIT_RETURN_POP;
				}
				break;
		}
		cmsLog_notice("\nvisiting %s%s [%s]", context->generic_path, context->param_name,
									   cmsMdm_dumpIidStack(&context->stack));
		ret = N2D_mapping(context, parent_jso, jso, jso_index);
		if (ret == MAPPING_NOT_FOUND && jso_index != NULL)
		{
			cmsLog_notice("poping traversal from %s", context->generic_path);
			/* As we pop traversal from this array item by returning
			 * JSON_C_VISIT_RETURN_POP, this item won't
			 * get the chance to run JSON_C_VISIT_SECOND processing to pop
			 * from contex->stack. So we do it here.
			 */
			POP_INSTANCE_ID(&context->stack);
			return JSON_C_VISIT_RETURN_POP;
		}
	}
	else
	{
		/* The second time the jso is visited. Need to pop out various
		 * stacks in the context. According to json traversal algorithm,
		 * the jso must be either an array or an object.
		 */
		cmsLog_notice("The second time visiting %s [%s]...",
				context->generic_path,
				cmsMdm_dumpIidStack(&context->stack));
		if (jso_key != NULL)
		{
			char *pos;

			cmsLog_debug("jso_key=%s", jso_key);

			if (is_wfa_fake_list(context->generic_path))
			{
				if (json_object_get_type(jso) == json_type_array)
				{
					cmsLog_error("%s: Unexpected fake list on real json array! [%s]",
							context->generic_path,
							cmsMdm_dumpIidStack(&context->stack));
				}
				else
				{
					cmsLog_notice("wfa fake list node: pop from its stack");
					POP_INSTANCE_ID(&context->stack);
				}
			}

			/* Remove the substring of the jso from the generic path.
			 * Below code assumes there is only one occurance for the jso_key
			 * in the nfm_generic_path, and it covers both cases of:
			 * nfm_generic_path = "A.B.C." or "A.B.C.{i}."
			 * with jso_key = "C".
			 */
			pos = strstr((const char *)&context->generic_path, jso_key);
			if (pos != NULL)
			{
				*pos = '\0';
			}
		}
		else if (jso_index != NULL)
		{
			cmsLog_notice("poping out instance id from context");
			POP_INSTANCE_ID(&context->stack);
		}
	}

	return JSON_C_VISIT_RETURN_CONTINUE;
}

/* Calculate the MDM instances which are not present in the wfa json database.
 * Those MDM instances should be pruned later, in effect implementing the "delete"
 * operation for N2D mapping. Note that we can't delete MDM instances in the
 * callback function of the traversal algorithm, as the MDM traversal algorithm
 * relies on information of mdmNodeInfo which resides in shared memory. If we do
 * in place MDM instance deletion, the MDM traversal algorithm would be affected
 * and not be able to traverse the tree properly.
 */
static bool dm_may_prune(struct traversal_context *context)
{
	bool to_prune = false;
	InstanceIdStack iidStack;
	NfmDmMappingParam *p;
	const KeyParamEntry* dp;
	int ret;
	const char *nfm_key;

	dp = get_key_param_info(context->generic_path, DOMAIN_DM);
	if (dp == NULL)
	{
		return false;
	}

	nfm_key = (const char *)&dp->key_info.key_map[0].nfm_param_name;
	strncpy((char *)&context->param_name, nfm_key, sizeof(context->param_name) - 1);
	cmsLog_notice("force resolving %s%s", context->generic_path, context->param_name);
	p = do_static_mapping(context->generic_path, context->param_name, D2N);
	if (p != NULL)
	{
		ret = do_instance_mapping(context, NULL, p, &iidStack, D2N, false);
		if (ret == MAPPING_NOT_FOUND)
		{
			struct mdm_prune_list *new;

			new = cmsMem_alloc(sizeof(struct mdm_prune_list), ALLOC_ZEROIZE);
			if (new == NULL)
			{
				cmsLog_error("Failed to allocate memory!");
				return to_prune;
			}
			memcpy(new->generic_path, context->generic_path, sizeof(new->generic_path));
			new->iidStack = context->stack;
			new->next = context->data;
			context->data = new;
			to_prune = true;
		}
	}
	return to_prune;
}

static int mdm_traversal_prune_callback(const char *generic_obj_path,
								 const char *param_name,
								 const InstanceIdStack *iidStack,
								 const void *data,
								 void *userarg,
								 int flags)
{
	struct traversal_context *context = (struct traversal_context *)userarg;
	bool to_prune = false;

	memset(context->generic_path, 0x0, sizeof(context->generic_path));
	memset(context->param_name, 0x0, sizeof(context->param_name));
	memset(&context->stack, 0x0, sizeof(context->stack));

	if (flags == MDM_VISIT_SECOND)
	{
		return MDM_VISIT_RETURN_CONTINUE;
	}

	if (generic_obj_path == NULL || iidStack == NULL)
	{
		return MDM_VISIT_RETURN_ERROR;
	}

	if (param_name != NULL)
	{
		return MDM_VISIT_RETURN_CONTINUE;
	}

	if (!is_instance_node(generic_obj_path))
	{
		return MDM_VISIT_RETURN_CONTINUE;
	}

	/* Only handles object instance in prune callback */
	cmsUtl_strncpy(context->generic_path, generic_obj_path, sizeof(context->generic_path));
	context->stack = *iidStack;
	cmsLog_notice("visiting %s at %s", context->generic_path,
									cmsMdm_dumpIidStack(&context->stack));
	to_prune = dm_may_prune(context);

	return to_prune ? MDM_VISIT_RETURN_SKIP : MDM_VISIT_RETURN_CONTINUE;
}

void demap_nfm_to_mdm(json_object *pBuf)
{
	struct traversal_context context = {0};
	CmsRet cret;
	MdmObjectId oid = MDMOID_DEV2_DATA_ELM_NETWORK;
	MdmObjectNode *objNode = NULL;
	MdmNode node = {0};
	InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
	struct mdm_prune_list *prune_list, *p;

	json_c_visit(pBuf, 0, foreach_jso_userfunc, &context);

	/* Now prune MDM instances which are statically mapped from NFM,
	 * but doesn't exist in NFM json tree. In other words, this step
	 * remove stale MDM instances as a "delete" operation based on the
	 * data in the NFM json tree.
	 */
	objNode = mdm_getObjectNode(oid);
	if (objNode == NULL)
	{
		cmsLog_error("Cannot get object node from OID=%d", oid);
		return;
	}

	node.type = MDM_OBJECT_NODE;
	node.data.objNode = objNode;

	memset(&context, 0x0, sizeof(context));
	context.jso_root = pBuf;

	if ((cret = lck_autoLockZone(oid, __FUNCTION__)) != CMSRET_SUCCESS)
	{
		return;
	}

	mdm_visit(&node, &iidStack, mdm_traversal_prune_callback, &context);

	lck_autoUnlockZone(oid, __FUNCTION__);

	/* Prune the stale instances in MDM */
	prune_list = (struct mdm_prune_list *)context.data;
	while (prune_list != NULL)
	{
		CmsRet cret;
		MdmObjectId oid;
		/* Prune current mdm object instance as we couldn't find a mapped
		 * counter-part in NFM json tree
		 */
		cret = cmsMdm_genericPathToOid((char *)&prune_list->generic_path, &oid);
		if (cret != CMSRET_SUCCESS)
		{
			cmsLog_error("Failed to get oid from %s", prune_list->generic_path);
			continue;
		}

		cret = cmsObj_deleteInstance(oid, &prune_list->iidStack);
		if (cret == CMSRET_SUCCESS)
		{
			cmsLog_error("pruned %s %s", prune_list->generic_path,
					cmsMdm_dumpIidStack(&prune_list->iidStack));
		}
		p = prune_list;
		prune_list = prune_list->next;
		cmsMem_free(p);
	}
}
