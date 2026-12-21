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
#include <stdbool.h>
#include "cms_util.h"
#include "cms_mdm.h"
#include "bcm_retcodes.h"
#include "traversal_context.h"
#include "generic_mapping.h"
#include "special_mapping.h"
#include "static_mapping.h"
#include "instance_mapping.h"
#include "value_mapping.h"
#include "nfm_helper.h"
#include "dm_helper.h"
#include "common_util.h"

static void prepare_generic_param_values(const NfmDmMappingParam *p,
		GenericParamValue *src_val,
		GenericParamValue *target_val,
		const void *src_data,
		DIRECTION dir)
{
	if (dir == N2D)
	{
		src_val->domain = DOMAIN_NFM;
		src_val->u.npv.type = p->ni.type;
		src_val->u.npv.sub_type = p->ni.sub_type;
		src_val->u.npv.data = (json_object *) src_data;

		target_val->domain = DOMAIN_DM;
		target_val->u.dpv.type = p->mi.type;
	}
	else
	{
		src_val->domain = DOMAIN_DM;
		src_val->u.dpv.data = (char *) src_data;
		src_val->u.dpv.type = p->mi.type;

		target_val->domain = DOMAIN_NFM;
		target_val->u.npv.type = p->ni.type;
		target_val->u.npv.sub_type = p->ni.sub_type;
	}
}

static void dump_static_mapping(const char *npm_generic_path,
		const char *mdm_generic_path, DIRECTION dir)
{
	const char *src_generic_path;
	const char *target_generic_path;

	if (dir == N2D)
	{
		src_generic_path = npm_generic_path;
		target_generic_path = mdm_generic_path;
	}
	else
	{
		src_generic_path = mdm_generic_path;
		target_generic_path = npm_generic_path;
	}

	cmsLog_notice("static mapping:%s => %s", src_generic_path,
											target_generic_path);
}

static void dump_instance_mapping(const InstanceIdStack *src_stack,
		const InstanceIdStack *target_stack)
{
	char buf[256] = {0};
	char buf_1[256] = {0};

	cmsMdm_dumpIidStackToBuf(src_stack, (char *)&buf, sizeof(buf));
	cmsMdm_dumpIidStackToBuf(target_stack, (char *)&buf_1, sizeof(buf_1));
		cmsLog_notice("instance mapping:%s => %s", buf, buf_1);
}

static void dump_value_mapping(const GenericParamValue *src_val,
		const GenericParamValue *target_val)
{
	cmsLog_notice("value mapping:%s => %s",
			get_generic_param_value_string(src_val),
			get_generic_param_value_string(target_val));
}

int do_mapping(struct traversal_context *context,
		const void *parent, const void *current, DIRECTION dir)
{
	int ret = 0;

	ret = do_special_mapping(context, parent, current, dir);
	if (ret == MAPPING_NOT_FOUND)
	{
		return do_automatic_mapping(context, parent, current, dir);
	}
	return ret;
}

int do_automatic_mapping(struct traversal_context *context,
		const void *parent, const void *current, DIRECTION dir)
{
	NfmDmMappingParam *p;
	InstanceIdStack iidStack;
	int ret = 0;

	p = do_static_mapping(context->generic_path, context->param_name, dir);
	if (p != NULL)
	{
		ret = do_instance_mapping(context, parent, p, &iidStack, dir, true);
		if (ret == 0)
		{
			GenericParamValue src_val = {0};
			GenericParamValue target_val = {0};

			prepare_generic_param_values(p, &src_val, &target_val, current, dir);
			ret = do_value_mapping(p->vmapper, &src_val, &target_val);
			if (ret == 0)
			{
				/* Dump the mapping result for debugging */
				dump_static_mapping(p->ni.generic_path,
									p->mi.generic_path, dir);
				dump_instance_mapping(&context->stack, &iidStack);
				dump_value_mapping(&src_val, &target_val);

				/* apply the mapping result to target domain */
				if (dir == D2N)
				{
					apply_nfm_value(context->jso_root,
									(const char *)(p->ni.generic_path),
									&iidStack,
									&target_val);
				}
				else
				{
					apply_dm_value((const char *)(p->mi.generic_path),
									&iidStack,
									&target_val);
				}

				free_generic_param_value(&target_val);
			}
			else
			{
				cmsLog_error("value mapping failed");
			}
		}
		else
		{
			cmsLog_error("instance mapping failed");
		}
	}
	else
	{
		cmsLog_notice("no mapping found!");
		ret = MAPPING_NOT_FOUND;
	}

	return ret;
}

