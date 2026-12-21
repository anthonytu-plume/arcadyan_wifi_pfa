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

#include <stdlib.h>
#include <assert.h>
#include <json-c/json_object.h>

#include "cms_util.h"
#include "traversal_context.h"
#include "special_mapping.h"
#include "generic_mapping.h"

/* TR181 2.17 spec for:
 * "Device.WiFi.DataElements.Network.Device.{i}.Radio.{i}.BSS.{i}.ByteCounterUnits"
 * doesn't define value 0, which means bytes. So we must convert any byte counts
 * when byte_unit value is 0 to KiB, as well as set ByteCounterUnits in TR181
 * MDM to 1.
 */
static int handle_byte_counter_units(struct traversal_context *context,
		const void *parent, const void *current)
{
	int ret = 0;
	int byte_unit;
	json_object *new_byte_unit;
	json_object *br, *bs, *new_br, *new_bs;
	json_object *ur, *us, *new_ur, *new_us;
	json_object *mr, *ms, *new_mr, *new_ms;
	int br_i, bs_i, ur_i, us_i, mr_i, ms_i;

	br = bs = ur = us = mr = ms = NULL;
	br_i = bs_i = ur_i = us_i = mr_i = ms_i = 0;

	byte_unit = json_object_get_int(current);

	if (json_object_object_get_ex(parent, "BroadcastBytesReceived", &br))
	{
		br_i = json_object_get_int(br);
	}

	if (json_object_object_get_ex(parent, "BroadcastBytesSent", &bs))
	{
		bs_i = json_object_get_int(bs);
	}

	if (json_object_object_get_ex(parent, "MulticastBytesReceived", &mr))
	{
		mr_i = json_object_get_int(mr);
	}

	if (json_object_object_get_ex(parent, "MulticastBytesSent", &ms))
	{
		ms_i = json_object_get_int(ms);
	}

	if (json_object_object_get_ex(parent, "UnicastBytesReceived", &ur))
	{
		ur_i = json_object_get_int(ur);
	}

	if (json_object_object_get_ex(parent, "UnicastBytesSent", &us))
	{
		us_i = json_object_get_int(us);
	}

	if (byte_unit == 0)
	{
		new_byte_unit = json_object_new_int(1);
		br_i /= 1024;
		bs_i /= 1024;
		mr_i /= 1024;
		ms_i /= 1024;
		ur_i /= 1024;
		us_i /= 1024;
	}
	else
	{
		new_byte_unit = json_object_new_int(byte_unit);
	}

	new_br = json_object_new_int(br_i);
	new_bs = json_object_new_int(bs_i);
	new_mr = json_object_new_int(mr_i);
	new_ms = json_object_new_int(ms_i);
	new_ur = json_object_new_int(ur_i);
	new_us = json_object_new_int(us_i);

	do_automatic_mapping(context, parent, new_byte_unit, N2D);
	json_object_put(new_byte_unit);

	strncpy(context->param_name, "BroadcastBytesReceived", sizeof(context->param_name));
	do_automatic_mapping(context, parent, new_br, N2D);
	json_object_put(new_br);

	strncpy(context->param_name, "BroadcastBytesSent", sizeof(context->param_name));
	do_automatic_mapping(context, parent, new_bs, N2D);
	json_object_put(new_bs);

	strncpy(context->param_name, "UnicastBytesReceived", sizeof(context->param_name));
	do_automatic_mapping(context, parent, new_ur, N2D);
	json_object_put(new_ur);

	strncpy(context->param_name, "UnicastBytesSent", sizeof(context->param_name));
	do_automatic_mapping(context, parent, new_us, N2D);
	json_object_put(new_us);

	strncpy(context->param_name, "MulticastBytesReceived", sizeof(context->param_name));
	do_automatic_mapping(context, parent, new_mr, N2D);
	json_object_put(new_mr);

	strncpy(context->param_name, "MulticastBytesSent", sizeof(context->param_name));
	do_automatic_mapping(context, parent, new_ms, N2D);
	json_object_put(new_ms);

	/* Proceed to handle byte counters under:
	 * "wfa-dataelements:Network.DeviceList.{i}.RadioList.{i}.BSSList.{i}.STA.{i}."
	 */
	json_object *sta_array = NULL;
	if (json_object_object_get_ex(parent, "STAList", &sta_array))
	{
		size_t array_len = json_object_array_length(sta_array);
		size_t ii;
		struct traversal_context sta_context;

		for (ii = 0; ii < array_len; ii++)
		{
			json_object *sta = json_object_array_get_idx(sta_array, ii);
			json_object *bs, *br;
			int bs_i, br_i;

			bs_i = br_i = 0;
			bs = br = NULL;

			cmsLog_notice("sta=%s", json_object_get_string(sta));
			if (json_object_object_get_ex(sta, "BytesSent", &bs))
			{
				bs_i = json_object_get_int(bs);
			}

			if (json_object_object_get_ex(sta, "BytesReceived", &br))
			{
				br_i = json_object_get_int(br);
			}

			cmsLog_notice("STAList[%zu]: BytesSent=%d, BytesReceived=%d", ii, bs_i, br_i);

			if (byte_unit == 0)
			{
				bs_i /= 1024;
				br_i /= 1024;
			}

			new_bs = json_object_new_int(bs_i);
			new_br = json_object_new_int(br_i);
			memcpy(&sta_context, context, sizeof(sta_context));
			strncpy((char *)&(sta_context.generic_path),
					"wfa-dataelements:Network.DeviceList.{i}.RadioList.{i}.BSSList.{i}.STAList.{i}.",
					sizeof(context->generic_path));
			PUSH_INSTANCE_ID(&(sta_context.stack), ii+1);

			strncpy((char *)&(sta_context.param_name),
					"BytesReceived",
					sizeof(sta_context.param_name));
			do_automatic_mapping(&sta_context, sta, new_br, N2D);
			json_object_put(new_br);
		
			strncpy((char *)&(sta_context.param_name),
					"BytesSent",
					sizeof(sta_context.param_name));
			do_automatic_mapping(&sta_context, sta, new_bs, N2D);
			json_object_put(new_bs);
		}
	}

	return ret;
}

static int handle_skip(struct traversal_context *context,
		const void *parent, const void *current)
{
	return 0;
}

DemapSpecialHandler N2D_special_handling_table[] = {
	{
		"wfa-dataelements:Network.DeviceList.{i}.RadioList.{i}.BSSList.{i}.ByteCounterUnits",
		handle_byte_counter_units,
	},
	{
		"wfa-dataelements:Network.DeviceList.{i}.RadioList.{i}.BSSList.{i}.UnicastBytesReceived",
		handle_skip,
	},
	{
		"wfa-dataelements:Network.DeviceList.{i}.RadioList.{i}.BSSList.{i}.UnicastBytesSent",
		handle_skip,
	},
	{
		"wfa-dataelements:Network.DeviceList.{i}.RadioList.{i}.BSSList.{i}.MulticastBytesReceived",
		handle_skip,
	},
	{
		"wfa-dataelements:Network.DeviceList.{i}.RadioList.{i}.BSSList.{i}.MulticastBytesSent",
		handle_skip,
	},
	{
		"wfa-dataelements:Network.DeviceList.{i}.RadioList.{i}.BSSList.{i}.BroadcastBytesReceived",
		handle_skip,
	},
	{
		"wfa-dataelements:Network.DeviceList.{i}.RadioList.{i}.BSSList.{i}.BroadcastBytesSent",
		handle_skip,
	},
	{
		"wfa-dataelements:Network.DeviceList.{i}.RadioList.{i}.BSSList.{i}.STAList.{i}.BytesReceived",
		handle_skip,
	},
	{
		"wfa-dataelements:Network.DeviceList.{i}.RadioList.{i}.BSSList.{i}.STAList.{i}.BytesSent",
		handle_skip,
	},
};

int N2D_special_table_size = sizeof(N2D_special_handling_table) / sizeof(DemapSpecialHandler);

int do_special_mapping(struct traversal_context *context,
		const void *parent, const void *current, DIRECTION dir)
{
	int i;
	int ret = MAPPING_NOT_FOUND;
	char generic_path[MAX_PATH_LEN] = {0};

	snprintf(generic_path, sizeof(generic_path), "%s%s", context->generic_path, context->param_name);

	if (dir == N2D)
	{
		const DemapSpecialHandler *s;

		for (i = 0; i < N2D_special_table_size; i++)
		{
			s = &N2D_special_handling_table[i];
			if (strcmp(generic_path, s->generic_path) == 0)
			{
				ret = s->handler(context, parent, current);
				break;
			}
		}
	}

	return ret;
}
