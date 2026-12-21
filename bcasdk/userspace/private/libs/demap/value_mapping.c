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
#include <stdio.h>
#include <string.h>
#include <json-c/json_object.h>

#include "value_mapping.h"
#include "cms_util.h"
#include "cms_log.h"

int value_mapper_GENERIC_ARRAY(const GenericParamValue *src, GenericParamValue *target)
{
	int ret = -1;
	char buffer[1024] = {0};
	size_t len = 0;
	const char *jval;

	if (src->domain == DOMAIN_NFM && target->domain == DOMAIN_DM)
	{
		if (src->u.npv.type == json_type_array &&
			target->u.dpv.type == MPT_STRING)
		{
			size_t array_len = json_object_array_length(src->u.npv.data);
			size_t i;
			for (i = 0; i < array_len; i++)
			{
				json_object *child = json_object_array_get_idx(src->u.npv.data, i);
				switch (src->u.npv.sub_type)
				{
					case json_type_string:
					case json_type_int:
						jval = json_object_get_string(child);
						if (jval == NULL)
						{
							cmsLog_error("Failed to allocate memory!");
							break;
						}
						if (len + 1 < sizeof(buffer))
						{
							size_t space_remaining = sizeof(buffer) - len;
							int written = snprintf(buffer + len, space_remaining, "%s%s",
							                       (len != 0) ? ", " : "", jval);
							if (written > 0)
							{
								if ((size_t)written < space_remaining)
								{
									len += written;
								}
								else
								{
									len = sizeof(buffer) - 1;
								}
							}
						}
						break;

					default:
						cmsLog_error("Failed to handle array item type");
						break;
				}
			}
			target->u.dpv.data = cmsMem_alloc(len + 1, ALLOC_ZEROIZE);
			if (target->u.dpv.data == NULL)
			{
				cmsLog_error("Failed to allocate memory!");
				return -1;
			}
			memcpy(target->u.dpv.data, buffer, len + 1);
			ret  = 0;
		}
	}
	else if (src->domain == DOMAIN_DM && target->domain == DOMAIN_NFM)
	{
		if (src->u.dpv.type == MPT_STRING && target->u.npv.type == json_type_array)
		{
			char *p;
			char *buf;
			char *saveptr;
			json_object *jarray;

			buf = cmsMem_strdup(src->u.dpv.data);
			if (buf != NULL)
			{
				jarray = json_object_new_array();	
				if (jarray != NULL)
				{
					p = strtok_r(buf, ", ", &saveptr);
					while (p != NULL)
					{
						json_object *jchild = NULL;;
						int num;
						switch (target->u.npv.sub_type)
						{
							case json_type_string:
								jchild = json_object_new_string(p);
								break;

							case json_type_int:
								num = atoi(p);
								jchild = json_object_new_int(num);
								break;

							default:
								cmsLog_error("Can't handle json type %d", target->u.npv.sub_type);
								break;
						}	
						if (jchild != NULL)
						{
							json_object_array_add(jarray, jchild);
						}
						p = strtok_r(NULL, ", ", &saveptr);
					}
					target->u.npv.data = jarray;
					ret = 0;
				}
				cmsMem_free(buf);
			}
		}
	}
	return ret;
}

int do_value_mapping(ValueMapper *vmapper,
					 const GenericParamValue *src,
					 GenericParamValue *target)
{
	if (vmapper != NULL)
	{
		return vmapper(src, target);
	}

	if (src->domain == target->domain)
	{
		cmsLog_notice("no need to do value mapping, src domain is the same as target domain!");
		return -1;
	}
	if (src->domain == DOMAIN_NFM && target->domain == DOMAIN_DM)
	{
		const char *jval;
		jval = json_object_get_string(src->u.npv.data);
		if (jval == NULL)
		{
			cmsLog_error("Failed to allocate memory!");
			return -1;
		}
		target->u.dpv.data = cmsMem_strdup(jval);
		if (target->u.dpv.data == NULL)
		{
			cmsLog_error("Failed to allocate memory!");
			return -1;
		}
	}
	else if (src->domain == DOMAIN_DM && target->domain == DOMAIN_NFM)
	{
		json_object *jval = NULL;
		switch (target->u.npv.type)
		{
			case json_type_int:
				jval = json_object_new_int(atoi(src->u.dpv.data));
				break;

			case json_type_boolean:
				if (cmsUtl_strcmp(src->u.dpv.data, "TRUE") == 0)
				{
					jval = json_object_new_boolean(1);
				}
				else
				{
					jval = json_object_new_boolean(0);
				}
				break;

			default:
				jval = json_object_new_string(src->u.dpv.data);
				break;
		}

		if (jval == NULL)
		{
			return -1;
		}
		target->u.npv.data = jval;
	}
	return 0;
}

int value_mapper_CREATE_EMPTY_ARRAY(const GenericParamValue *src, GenericParamValue *target)
{
	json_object *jval = NULL;

	/* This value mapper only handles D2N direction to create empty json array if there is 
	 * no corresponding MDM instances in order to comply with wfa specification.
	 * */
	if (src->domain == DOMAIN_DM && target->domain == DOMAIN_NFM)
	{
		switch (target->u.npv.type)
		{
			case json_type_array:
				jval = json_object_new_array();
				break;

			default:
				break;
		}
	}
	if (jval == NULL)
	{
		return -1;
	}
	target->u.npv.data = jval;
	return 0;
}
