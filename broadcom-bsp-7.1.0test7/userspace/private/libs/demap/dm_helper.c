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

#include <stdbool.h>
#include "dm_helper.h"
#include "cms_phl.h"
#include "cms_obj.h"
#include "cms_util.h"
#include "cms_mdm.h"
#include "cms_log.h"
#include "bcm_generic_hal_utils.h"
#include "bcm_retcodes.h"
#include "dm_key_param_table.h"

typedef struct
{
	char *type_str;
	MdmParamTypes paramType;
} DmParamType;

DmParamType dm_param_type_table[] = 
{
    {"string"           ,MPT_STRING},
    {"int"              ,MPT_INTEGER},
    {"unsignedInt"      ,MPT_UNSIGNED_INTEGER},
    {"boolean"          ,MPT_BOOLEAN},
    {"dateTime"         ,MPT_DATE_TIME},
    {"base64"           ,MPT_BASE64},
    {"hexBinary"        ,MPT_HEX_BINARY},
    {"unsignedLong"     ,MPT_UNSIGNED_LONG64},
    {"long"             ,MPT_LONG64},
    {"UUID"             ,MPT_UUID},
    {"IPAddress"        ,MPT_IP_ADDR},
    {"MACAddress"       ,MPT_MAC_ADDR}, 
    {"StatsCounter32"   ,MPT_STATS_COUNTER32},
    {"StatsCounter64"   ,MPT_STATS_COUNTER64},
    {NULL               ,0}
};

MdmParamTypes fixup_MdmParamType (const char *type)
{
	DmParamType *entry;
	entry = (DmParamType *) &dm_param_type_table;
	while (entry->type_str != NULL)
	{
		if (cmsUtl_strcmp(entry->type_str, type) == 0)
		{
			return entry->paramType;
		}
		entry++;
	}
	return MPT_STRING;
}

int add_dm_instance(const char *dm_generic_obj_path,
					const InstanceIdStack *dm_stack,
					const KeyParamInfo *key_info,
					KeyParamValue *dm_key_value,
					UINT32 *instance_id)
{
	MdmObjectId oid = 0;
	int i;
	CmsRet ret;
	InstanceIdStack iidStack = *dm_stack;
	BcmGenericParamInfo *paramInfoArray;
	MdmPathDescriptor pathDesc = {0};
	const char *type;

	for (i = 0; i < dm_key_param_table_size; i++)
	{
		if (cmsUtl_strcmp(dm_key_param_table[i].dm_generic_obj_path, dm_generic_obj_path) == 0)
		{
			oid = dm_key_param_table[i].oid;
			break;
		}
	}

	if (oid == 0)
	{
		cmsLog_error("Failed to find oid for %s", dm_generic_obj_path);
		return -1;
	}

	if (cmsObj_addInstance(oid, &iidStack) != CMSRET_SUCCESS)
	{
		cmsLog_error("Failed to add an instance for %s", dm_generic_obj_path);
		return -1;
	}

	cmsLog_notice("added instance for oid %d iidStack %s", oid, cmsMdm_dumpIidStack(&iidStack));

	/* Fill in the values of key parameters to the newly created dm instance. */
	paramInfoArray = cmsMem_alloc(sizeof(BcmGenericParamInfo) * key_info->num_keys,
									ALLOC_ZEROIZE);
	if (paramInfoArray == NULL)
	{
		cmsLog_error("Failed to allocate memory!");
		cmsObj_deleteInstance(oid, &iidStack);
		return -1;
	}

	pathDesc.oid = oid;
	pathDesc.iidStack = iidStack;
	for (i = 0; i < key_info->num_keys; i++)
	{
		memset(pathDesc.paramName, 0x0, sizeof(pathDesc.paramName));
		strncpy((char *)&pathDesc.paramName, key_info->key_map[i].dm_param_name,
				sizeof(pathDesc.paramName) - 1);
		if ((ret = cmsMdm_pathDescriptorToFullPath(&pathDesc, &paramInfoArray[i].fullpath)) != CMSRET_SUCCESS)
		{
			cmsLog_error("Failed to get Full Path for %s, ret=%d", pathDesc.paramName, ret);
			cmsObj_deleteInstance(oid, &iidStack);
			cmsUtl_freeParamInfoArray(&paramInfoArray, key_info->num_keys);
			return -1;
		}
		type = cmsMdm_paramTypeToString(dm_key_value->val[i].u.dpv.type);
		paramInfoArray[i].type = cmsMem_strdup(type);
		paramInfoArray[i].value = cmsMem_strdup(dm_key_value->val[i].u.dpv.data);
		if (paramInfoArray[i].type == NULL || paramInfoArray[i].value == NULL)
		{
			cmsLog_error("Failed to allocate memory for key param!");
			cmsObj_deleteInstance(oid, &iidStack);
			cmsUtl_freeParamInfoArray(&paramInfoArray, key_info->num_keys);
			return -1;
		}
		cmsLog_notice("setting DM: %s to %s\n", paramInfoArray[i].fullpath,
				paramInfoArray[i].value);
	}

	ret = bcmGeneric_setParameterValuesFlags(paramInfoArray, key_info->num_keys, 0);
	cmsUtl_freeParamInfoArray(&paramInfoArray, key_info->num_keys);
	if (ret == CMSRET_SUCCESS)
	{
		*instance_id = PEEK_INSTANCE_ID(&iidStack);
		return 0;
	}
	return -1;
}

int search_dm_instance(const char *generic_obj_path,
					   const InstanceIdStack *parent_stack,
					   const KeyParamInfo *key_info,
					   const KeyParamValue *dm_key_value,
					   UINT32 *instance_id)
{
	size_t i;
	void *mdmObj;
	MdmObjectId oid = 0;
	InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
	CmsRet ret = CMSRET_SUCCESS;
	BcmGenericParamInfo *paramInfoList = NULL;
	SINT32 numParamInfos = 0;
	char dm_generic_path[MAX_PATH_LEN];
	size_t remaining;
	bool matched = false;

	if (key_info->num_keys != dm_key_value->num_keys)
	{
		return -1;
	}

	for (i = 0; i < dm_key_param_table_size; i++)
	{
		if (cmsUtl_strcmp(dm_key_param_table[i].dm_generic_obj_path, generic_obj_path) == 0)
		{
			oid = dm_key_param_table[i].oid;
			break;
		}
	}

	if (oid == 0)
	{
		cmsLog_error("Failed to find oid for %s", generic_obj_path);
		return -1;
	}

	cmsLog_debug("oid is %d", oid);
	while (matched == false &&
		   cmsObj_getNextInSubTreeFlags(oid, parent_stack, &iidStack,
		   OGF_NO_VALUE_UPDATE, (void **)&mdmObj) == CMSRET_SUCCESS)
	{
		bool keepon = true;
		char *fullpath = NULL;
		size_t len;

		cmsLog_debug("got instance %s for oid[%d]", cmsMdm_dumpIidStack(&iidStack), oid);

		for (i = 0; keepon && i < key_info->num_keys; i++)
		{
			memset(dm_generic_path, 0x0, sizeof(dm_generic_path));
			remaining = sizeof(dm_generic_path);
			len = strlen(generic_obj_path);
			if (len < remaining)
			{
				cmsUtl_strncpy(dm_generic_path, generic_obj_path, sizeof(dm_generic_path));
				remaining -= len;
			}
			/* Construct the generic path of the dm parameter. */
			strncat(dm_generic_path, key_info->key_map[i].dm_param_name, remaining - 1);

			/* Construct the full path of the dm parameter. */
			ret = cmsUtl_genericPathToFullPath(dm_generic_path, &iidStack, &fullpath, 0);
			if (ret != CMSRET_SUCCESS)
			{
				cmsLog_error("Failed to construct full path from %s %s", dm_generic_path,
						cmsMdm_dumpIidStack(&iidStack));
				break;
			}

			/* Retrieve the value of the dm parameter by using its fullpath. */
			ret = bcmGeneric_getParameterValuesFlags((const char **)&fullpath, 1,
					TRUE, OGF_NO_VALUE_UPDATE, &paramInfoList, &numParamInfos);
			if (ret == CMSRET_SUCCESS)
			{
				cmsLog_notice("[%s]=%s, expect:%s", fullpath, paramInfoList[0].value,
						dm_key_value->val[i].u.dpv.data);
				if ((numParamInfos != 1) || 
					(fixup_MdmParamType(paramInfoList[0].type) !=
							dm_key_value->val[i].u.dpv.type) ||
					(cmsUtl_strcmp(paramInfoList[0].value, dm_key_value->val[i].u.dpv.data) != 0))
				{
					cmsLog_debug("value mismatch, skip this dm instance...");
					keepon = false;
				}
				else
				{
					cmsLog_notice("value[%zu] match, continue checking next key param...", i);
				}
				cmsUtl_freeParamInfoArray(&paramInfoList, numParamInfos);
			}
			else
			{
				cmsLog_error("Failed to read [%s], ret=%d", fullpath, ret);
				keepon = false;
			}
			cmsMem_free(fullpath);
		}

		if (i == key_info->num_keys && keepon)
		{
			/* We have found the instance, return the result. */
			matched = true;
			*instance_id = PEEK_INSTANCE_ID(&iidStack);
			cmsLog_notice("found dm instance %d", *instance_id);
		}

		cmsObj_free((void **)&mdmObj);
	}
	return matched ? 0 : -1;
}

int apply_dm_value(const char *target_generic_path,
				   const InstanceIdStack *iidStack,
				   GenericParamValue *target_val)
{
	BcmGenericParamInfo paramInfoArray[1] = {0};
	CmsRet cret;
	int ret = 0;

	cret = cmsUtl_genericPathToFullPath(target_generic_path, iidStack,
			&(paramInfoArray[0].fullpath), 0);
	if (cret == CMSRET_SUCCESS)
	{
		paramInfoArray[0].type = cmsMem_strdup(cmsMdm_paramTypeToString(target_val->u.dpv.type));
		paramInfoArray[0].value = cmsMem_strdup(target_val->u.dpv.data);
		if (paramInfoArray[0].type == NULL || paramInfoArray[0].value == NULL)
		{
			cmsLog_error("Failed to allocate memory!");
			cmsMem_free(paramInfoArray[0].fullpath);
			cmsMem_free(paramInfoArray[0].type);
			cmsMem_free(paramInfoArray[0].value);
			return -1;
		}
		if (bcmGeneric_setParameterValuesFlags((BcmGenericParamInfo *)&paramInfoArray, 1, 0)
				!= CMSRET_SUCCESS)
		{
			cmsLog_error("Failed to set %s with value %s", paramInfoArray[0].fullpath,
					paramInfoArray[0].value);
			ret = -1;
		}
		cmsMem_free(paramInfoArray[0].fullpath);
		cmsMem_free(paramInfoArray[0].type);
		cmsMem_free(paramInfoArray[0].value);
	}
	else
	{
		cmsLog_error("Failed to convert %s%s to fullpath!", target_generic_path,
				cmsMdm_dumpIidStack(iidStack));
		ret = -1;
	}
	return ret;
}

int get_dm_key_values(const char *generic_obj_path,
					  const InstanceIdStack *iidStack,
					  const KeyParamInfo *key_info,
					  KeyParamValue *key_value)
{
	int ret = 0;
	BcmRet bret;
	CmsRet cret;
	SINT32 numParamInfos = 0;
	BcmGenericParamInfo *paramInfoList = NULL;
	char *dm_obj_fullpath = NULL;
	char dm_key_param_fullpath[MAX_PATH_LEN];
	const char *fullpathArray[1] = {dm_key_param_fullpath};
	int j;

	/* Construct the fullpath of the dm object.
	 * Alternatively, we can get the key param value directly from the dm object value.
	 * However that approach will use more obscure internal data structures of MDM.
	 * Hence we access MDM again, but use more user-friendly interfaces.
	 */
	cret = cmsUtl_genericPathToFullPath(generic_obj_path, iidStack,
			&dm_obj_fullpath, 0);
	if (cret != CMSRET_SUCCESS)
	{
		cmsLog_error("Failed to covert to dm_obj_fullpath from %s %s", generic_obj_path,
				cmsMdm_dumpIidStack(iidStack));
		ret = -1;
	}
	else
	{
		for (j = 0; j < key_info->num_keys; j++)
		{
			/* Construct the fullpath of the dm key parameter. */
			memset(dm_key_param_fullpath, 0x0, sizeof(dm_key_param_fullpath));
			cmsUtl_strncpy((char *)&dm_key_param_fullpath, dm_obj_fullpath,
					sizeof(dm_key_param_fullpath));
			cmsUtl_strcat((char *)&dm_key_param_fullpath, key_info->key_map[j].dm_param_name);

			/* Retrieve the value of the dm key parameter */
			bret = bcmGeneric_getParameterValuesFlags(fullpathArray, 1,
					TRUE, OGF_NO_VALUE_UPDATE, &paramInfoList, &numParamInfos);
			if (bret == BCMRET_SUCCESS)
			{
				key_value->val[j].u.dpv.data = cmsMem_strdup(paramInfoList[0].value);
				key_value->val[j].u.dpv.type = fixup_MdmParamType(paramInfoList[0].type);
				cmsUtl_freeParamInfoArray(&paramInfoList, numParamInfos);
			}
			else
			{
				cmsLog_error("Failed to look up DM key param values");
				ret = -1;
				break;
			}
		}
		cmsMem_free(dm_obj_fullpath);
	}
	return ret;
}

const KeyParamEntry *get_dm_key_params(const char *dm_generic_obj_path)
{
	int i;
	for (i = 0; i < dm_key_param_table_size; i++)
	{
		if (cmsUtl_strcmp(dm_key_param_table[i].dm_generic_obj_path, dm_generic_obj_path) == 0)
		{
			return &dm_key_param_table[i];
		}
	}
	return NULL;
}
