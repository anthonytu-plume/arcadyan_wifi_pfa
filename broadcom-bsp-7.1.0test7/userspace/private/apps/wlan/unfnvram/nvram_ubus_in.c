/***********************************************************************
 *
 *
<:copyright-BRCM:2021:proprietary:standard

   Copyright (c) 2021 Broadcom
   All Rights Reserved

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

#include <errno.h>
#include "bcm_ulog.h"
#include "bcm_zbus_intf.h"
#include "nvram_ubus_in.h"
#include "nvram_api.h"
#include "libubus.h"

static void nvram_ubus_in_get(const void *ctx, const void *req, void *method, void *msg);
static void nvram_ubus_in_set(const void *ctx, const void *req, void *method, void *msg);
static void nvram_ubus_in_unset(const void *ctx, const void *req, void *method, void *msg);
static void nvram_ubus_in_commit(const void *ctx, const void *req, void *method, void *msg);

const struct blobmsg_policy nvram_get_unset_in_policy[1] =
{
	[0] = { .name = "nvname", .type = BLOBMSG_TYPE_STRING}
};

const struct blobmsg_policy nvram_set_in_policy[2] =
{
	[0] = { .name = "nvname", .type = BLOBMSG_TYPE_STRING},
	[1] = { .name = "value", .type = BLOBMSG_TYPE_STRING}
};

static ZbusMethodInfo nvramMethods[] =
{
	{
		.name = "nvramGet",
		.intfHandler = nvram_ubus_in_get,
		.policy = nvram_get_unset_in_policy,
		.policyEntries = ARRAY_SIZE(nvram_get_unset_in_policy)
	},
	{
		.name = "nvramSet",
		.intfHandler = nvram_ubus_in_set,
		.policy = nvram_set_in_policy,
		.policyEntries = ARRAY_SIZE(nvram_set_in_policy)
	},
	{
		.name = "nvramUnset",
		.intfHandler = nvram_ubus_in_unset,
		.policy = nvram_get_unset_in_policy,
		.policyEntries = ARRAY_SIZE(nvram_get_unset_in_policy)
	},
	{
		.name = "nvramCommit",
		.intfHandler = nvram_ubus_in_commit
	}
};

BcmRet nvram_ubus_in_addMethods(ZbusMethodContext *ctx)
{
	int numMethods = sizeof(nvramMethods) / sizeof(ZbusMethodInfo);
	int i;
	BcmRet ret = BCMRET_SUCCESS;

	for (i = 0; i < numMethods; i++)
	{
		ret = zbusIntf_addMethod(ctx, &(nvramMethods[i]));
		BCM_RETURN_IF_NOT_SUCCESS(ret);
	}
	return ret;
}

static void nvram_ubus_in_get(const void *ctx, const void *req, void *method, void *msg)
{
	struct blob_buf blobBuffer = {};
	struct blob_attr *blogMsg = (struct blob_attr *)msg;
	struct blob_attr *argsTable[ARRAY_SIZE(nvram_get_unset_in_policy)] = {};
	char *nvName = NULL;
	char *value;
	BcmRet ret = BCMRET_SUCCESS;

	bcmuLog_debug("Entered:");

	/* ignore this Coverity defect, it should be a false alarm */
	/* coverity[var_deref_model] */
	if (blob_buf_init(&blobBuffer, 0) != 0)
	{
		bcmuLog_error("Failed to init blobBuffer!");
		return;
	}

	if (0 != blobmsg_parse(nvram_get_unset_in_policy, ARRAY_SIZE(nvram_get_unset_in_policy),
		argsTable,
		blob_data(blogMsg),
		blob_len(blogMsg)))
	{
		ret = BCMRET_INVALID_ARGUMENTS;
		value = strdup("");
		goto exit;
	}

	nvName = blobmsg_get_string(argsTable[0]);
	bcmuLog_notice("nvName=%s", nvName);

	value = nvram_unf_get(nvName);
	if (value == NULL)
	{
		ret = BCMRET_OBJECT_NOT_FOUND;
		value = strdup("");
	}

exit:
	blobmsg_add_string(&blobBuffer, "response", value);
	blobmsg_add_u32(&blobBuffer, "result", ret);
	ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req,
		blobBuffer.head);

	blob_buf_free(&blobBuffer);
	free(value);

	bcmuLog_debug("Exit, ret=%d", ret);
	return;
}

static void nvram_ubus_in_set(const void *ctx, const void *req, void *method, void *msg)
{
	struct blob_buf blobBuffer = {};
	struct blob_attr *blogMsg = (struct blob_attr *)msg;
	struct blob_attr *argsTable[ARRAY_SIZE(nvram_set_in_policy)] = {};
	char *nvName = NULL;
	char *nvValue = NULL;
	BcmRet ret = BCMRET_SUCCESS;

	bcmuLog_debug("Entered:");

	/* ignore this Coverity defect, it should be a false alarm */
	/* coverity[var_deref_model] */
	if (blob_buf_init(&blobBuffer, 0) != 0)
	{
		bcmuLog_error("Failed to init blobBuffer!");
		return;
	}

	if (0 != blobmsg_parse(nvram_set_in_policy, ARRAY_SIZE(nvram_set_in_policy),
		argsTable,
		blob_data(blogMsg),
		blob_len(blogMsg)))
	{
		ret = BCMRET_INVALID_ARGUMENTS;
		goto exit;
	}

	nvName = blobmsg_get_string(argsTable[0]);
	nvValue = blobmsg_get_string(argsTable[1]);
	bcmuLog_notice("nvName=%s", nvName);

	ret = nvram_set(nvName, nvValue);

exit:
	blobmsg_add_string(&blobBuffer, "response", "");
	blobmsg_add_u32(&blobBuffer, "result", ret);
	ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req,
		blobBuffer.head);

	blob_buf_free(&blobBuffer);

	bcmuLog_debug("Exit, ret=%d", ret);
	return;
}

static void nvram_ubus_in_unset(const void *ctx, const void *req, void *method, void *msg)
{
	struct blob_buf blobBuffer = {};
	struct blob_attr *blogMsg = (struct blob_attr *)msg;
	struct blob_attr *argsTable[ARRAY_SIZE(nvram_get_unset_in_policy)] = {};
	char *nvName = NULL;
	BcmRet ret = BCMRET_SUCCESS;

	bcmuLog_debug("Entered:");

	/* ignore this Coverity defect, it should be a false alarm */
	/* coverity[var_deref_model] */
	if (blob_buf_init(&blobBuffer, 0) != 0)
	{
		bcmuLog_error("Failed to init blobBuffer!");
		return;
	}

	if (0 != blobmsg_parse(nvram_get_unset_in_policy, ARRAY_SIZE(nvram_get_unset_in_policy),
		argsTable,
		blob_data(blogMsg),
		blob_len(blogMsg)))
	{
		ret = BCMRET_INVALID_ARGUMENTS;
		goto exit;
	}

	nvName = blobmsg_get_string(argsTable[0]);
	bcmuLog_notice("nvName=%s", nvName);

	ret = nvram_unset(nvName);

exit:
	blobmsg_add_string(&blobBuffer, "response", "");
	blobmsg_add_u32(&blobBuffer, "result", ret);
	ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req,
		blobBuffer.head);

	blob_buf_free(&blobBuffer);

	bcmuLog_debug("Exit, ret=%d", ret);
	return;
}

static void nvram_ubus_in_commit(const void *ctx, const void *req, void *method, void *msg)
{
	struct blob_buf blobBuffer = {};
	BcmRet ret = BCMRET_SUCCESS;

	bcmuLog_debug("Entered:");

	/* ignore this Coverity defect, it should be a false alarm */
	/* coverity[var_deref_model] */
	if (blob_buf_init(&blobBuffer, 0) != 0)
	{
		bcmuLog_error("Failed to init blobBuffer!");
		return;
	}

	ret = nvram_commit();

	blobmsg_add_string(&blobBuffer, "response", "");
	blobmsg_add_u32(&blobBuffer, "result", ret);
	ubus_send_reply((struct ubus_context *)ctx, (struct ubus_request_data *)req,
		blobBuffer.head);

	blob_buf_free(&blobBuffer);

	bcmuLog_debug("Exit, ret=%d", ret);
	return;
}
