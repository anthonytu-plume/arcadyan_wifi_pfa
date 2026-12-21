/***********************************************************************
 *
 *	Copyright (c) 2024 Broadcom
 *	All Rights Reserved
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
#include <assert.h>
#include <stdbool.h>
#include <json-c/json_object.h>

#include "mdm.h"
#include "cms_util.h"
#include "cms_phl.h"
#include "cms_obj.h"
#include "bcm_generic_hal_defs.h"
#include "bcm_generic_hal_utils.h"
#include "mdm_visit.h"
#include "constants.h"
#include "common_util.h"
#include "generic_mapping.h"
#include "dm_key_param_table.h"
#include "dm_helper.h"

static int D2N_mapping(struct traversal_context *context,
						const void *current)
{ 
	int ret = 0;
	CmsRet cret;
	const char *dm_key;
	char *subtree_path;
	char *fullpath = NULL;
	BcmGenericParamInfo *paramInfoList = NULL;
	SINT32 numParamInfos = 0;
	const KeyParamEntry *ke;
	char dm_generic_path[MAX_PATH_LEN];
	bool processed = false;

	if (context->param_name[0] == '\0' && is_instance_node(context->generic_path))
	{
		subtree_path = cmsMem_strdup(context->generic_path);
		if (subtree_path == NULL)
		{
			cmsLog_error("Failed to allocate subtree_path");
			return -1;
		}

		ret = trim_subtree_to_depth(subtree_path, context->stack.currentDepth);
		if (ret == -1)
		{
			cmsLog_notice("couldn't trim subtree_path %s to stack depth %d!",
					      subtree_path, context->stack.currentDepth);
			cmsMem_free(subtree_path);
			goto next;
		}

		if (cmsUtl_strcmp(subtree_path, context->generic_path) != 0)
		{
			cmsLog_notice("subtree_path[%s] is not the same as generic_path[%s]",
					subtree_path, context->generic_path);
			cmsMem_free(subtree_path);
			goto next;
		}

		/* force resolving this instance node by mapping its first key parameter into NFM */
		ke = get_dm_key_params(subtree_path);
		if (ke == NULL)
		{
			cmsLog_notice("Failed to find key param info for %s", subtree_path);
			cmsMem_free(subtree_path);
			goto next;
		}

		cmsUtl_strncpy((char *)&dm_generic_path, subtree_path, sizeof(dm_generic_path));
		dm_key = (const char *)&ke->key_info.key_map[0].dm_param_name;
		cmsUtl_strcat((char *)&dm_generic_path, dm_key);
		strncpy((char *)&context->param_name, dm_key, sizeof(context->param_name) - 1);

		cmsLog_notice("force resolving %s", dm_generic_path);

		/* Construct the full path of the dm parameter. */
		cret = cmsUtl_genericPathToFullPath((char *)&dm_generic_path,
											&context->stack, &fullpath, 0);
		if (cret != CMSRET_SUCCESS)
		{
			cmsLog_error("error! failed to construct full path from %s %s",
						subtree_path,
						cmsMdm_dumpIidStack(&context->stack));
			cmsMem_free(subtree_path);
			return -1;
		}

		cmsMem_free(subtree_path);

		/* Retrieve the value of the dm parameter by using its fullpath. */
		cret = bcmGeneric_getParameterValuesFlags((const char **)&fullpath, 1,
				TRUE, OGF_NO_VALUE_UPDATE, &paramInfoList, &numParamInfos);
		if (cret != CMSRET_SUCCESS)
		{
			cmsLog_error("Failed to read [%s], ret=%d", fullpath, cret);
			cmsMem_free(fullpath);
			return -1;
		}

		cmsLog_debug("[%s]=%s", fullpath, paramInfoList[0].value);
		ret = do_mapping(context, NULL, paramInfoList[0].value, D2N);
		cmsUtl_freeParamInfoArray(&paramInfoList, numParamInfos);
		cmsMem_free(fullpath);
		processed = true;
		return ret;
	}

next:
	if (processed)
	{
		return ret;
	}

	return do_mapping(context, NULL, current, D2N);
}

int mdm_traversal_callback(const char *generic_obj_path,
						   const char *param_name,
						   const InstanceIdStack *iidStack,
						   const void *data,
						   void *userarg,
						   int flags)
{
	struct traversal_context *context = (struct traversal_context *)userarg;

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

	cmsUtl_strncpy(context->generic_path, generic_obj_path, sizeof(context->generic_path));

	if (param_name != NULL)
	{
		cmsUtl_strncpy(context->param_name, param_name, sizeof(context->param_name));
	}
	context->stack = *iidStack;

	cmsLog_notice("\nvisiting %s%s at %s", context->generic_path, context->param_name,
									  cmsMdm_dumpIidStack(&context->stack));
	if (context->param_name[0] != '\0')
	{
		cmsLog_debug("param val=%s", (char *)data);
	}

	D2N_mapping(context, data);

	return MDM_VISIT_RETURN_CONTINUE;
}

json_object* demap_mdm_to_nfm(const MdmObjectId oid)
{
	CmsRet cret;
	MdmObjectNode *objNode = NULL;
	InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
	MdmNode node = {0};
	struct traversal_context context = {0};
	json_object *jso_root = NULL;

	objNode = mdm_getObjectNode(oid);
	if (objNode == NULL)
	{
		cmsLog_error("Cannot get object node from OID=%d", oid);
		return NULL;
	}

	node.type = MDM_OBJECT_NODE;
	node.data.objNode = objNode;

	if (jso_root == NULL)
	{
		jso_root = json_object_new_object();
	}

	if ((cret = lck_autoLockZone(oid, __FUNCTION__)) != CMSRET_SUCCESS)
	{
		json_object_put(jso_root);
		return NULL;
	}

	context.jso_root = jso_root;

	mdm_visit(&node, &iidStack, mdm_traversal_callback, &context);

	lck_autoUnlockZone(oid, __FUNCTION__);

	return jso_root;
}

