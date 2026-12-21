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

#include "bdk_dbus.h"
#include <stdio.h>
#include <errno.h>

#include "bcm_ulog.h"
#include "libubox/blobmsg_json.h"
#include "bcm_zbus_intf.h"
#include "nvram_utils.h"
#include "bcm_ubus_intf.h"


typedef struct
{
	uint32_t result;
	char resp[NVRAM_MAX_VALUE_SIZE]; //same as MAX_NVRAM_VALUE_SIZE
} GenericRet;

const struct blobmsg_policy generic_ret_policy[2] =
{
	[0] = { .name = "response", .type = BLOBMSG_TYPE_STRING},
	[1] = { .name = "result", .type = BLOBMSG_TYPE_INT32}
};

static void callback_handleRet(struct ubus_request *req,
            int type,
            struct blob_attr *msg)
{
	struct blob_attr *retArgsTable[ARRAY_SIZE(generic_ret_policy)] = {};
	GenericRet *GenericRet = req->priv;

	if (!GenericRet)
	{
		bcmuLog_error("no private data to hold result of method call");
		return;
	}

	if (!parseAndVerifyParameters(generic_ret_policy,
		ARRAY_SIZE(generic_ret_policy),
		msg,
		retArgsTable))
	{
		bcmuLog_error("returned arguments don't match the policy");
		return;
	}

	snprintf(GenericRet->resp, sizeof(GenericRet->resp), "%s",
		blobmsg_get_string(retArgsTable[0]));
	GenericRet->result = blobmsg_get_u32(retArgsTable[1]);
}

BcmRet nvram_ubus_out_get(const char *nvname, char *result, size_t size)
{
	const ZbusAddr *destAddr;
	GenericRet gret = { .result = BCMRET_INTERNAL_ERROR, };
	int mret;
	UbusOutboundHandle *handle = NULL;
	BcmRet ret = BCMRET_SUCCESS;

	bcmuLog_debug("Entered: nvname=%s", nvname);

	memset(&gret, 0, sizeof(GenericRet));

	destAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_WIFI);
	if (destAddr == NULL)
	{
		bcmuLog_error("Couldn't find bus address for wifi component!");
		return BCMRET_INTERNAL_ERROR;
	}

	handle = ubusIntf_getOutboundHandle(destAddr);
	if (handle == NULL)
	{
		bcmuLog_error("%s offline", destAddr->busName);
		return BCMRET_INTERNAL_ERROR;
	}

	blobmsg_add_string(handle->buf, "nvname", nvname);

	mret = ubus_invoke(handle->ctx, handle->id, "nvramGet",
		handle->buf->head,
		callback_handleRet,
		&gret,
		TIMEOUT_DEFAULT_MDMACCESS);
	bcmuLog_notice("ubus invoked [%s]", ubus_strerror(mret));

	if (UBUS_STATUS_OK == mret)
	{
		bcmuLog_debug("nvramGet method returned %d (%s)", gret.result, gret.resp);

		if (BCMRET_SUCCESS == gret.result)
		{
			strncpy(result, gret.resp, size-1);
		}
		ret = gret.result;
	}

	ubusIntf_freeOutboundHandle(handle);

	bcmuLog_debug("ret=%d", ret);
	return ret;
}

BcmRet nvram_ubus_out_set(const char *nvname, const char *value)
{
	const ZbusAddr *destAddr;
	GenericRet gret = { .result = BCMRET_INTERNAL_ERROR, };
	int mret;
	UbusOutboundHandle *handle = NULL;
	BcmRet ret = BCMRET_SUCCESS;

	bcmuLog_debug("Entered: nvname=%s", nvname);

	memset(&gret, 0, sizeof(GenericRet));

	destAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_WIFI);
	if (destAddr == NULL)
	{
		bcmuLog_error("Couldn't find bus address for wifi component!");
		return BCMRET_INTERNAL_ERROR;
	}

	handle = ubusIntf_getOutboundHandle(destAddr);
	if (handle == NULL)
	{
		bcmuLog_error("%s offline", destAddr->busName);
		return BCMRET_INTERNAL_ERROR;
	}

	blobmsg_add_string(handle->buf, "nvname", nvname);
	blobmsg_add_string(handle->buf, "value", value);

	mret = ubus_invoke(handle->ctx, handle->id, "nvramSet",
		handle->buf->head,
		callback_handleRet,
		&gret,
		TIMEOUT_DEFAULT_MDMACCESS);
	bcmuLog_notice("ubus invoked [%s]", ubus_strerror(mret));

	if (UBUS_STATUS_OK == mret)
	{
		bcmuLog_debug("nvramSet method returned %d (%s)", gret.result, gret.resp);
		ret = gret.result;
	}

	ubusIntf_freeOutboundHandle(handle);

	bcmuLog_debug("ret=%d", ret);
	return ret;
}

BcmRet nvram_ubus_out_unset(const char *nvname)
{
	const ZbusAddr *destAddr;
	GenericRet gret = { .result = BCMRET_INTERNAL_ERROR, };
	int mret;
	UbusOutboundHandle *handle = NULL;
	BcmRet ret = BCMRET_SUCCESS;

	bcmuLog_debug("Entered: nvname=%s", nvname);

	memset(&gret, 0, sizeof(GenericRet));

	destAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_WIFI);
	if (destAddr == NULL)
	{
		bcmuLog_error("Couldn't find bus address for wifi component!");
		return BCMRET_INTERNAL_ERROR;
	}

	handle = ubusIntf_getOutboundHandle(destAddr);
	if (handle == NULL)
	{
		bcmuLog_error("%s offline", destAddr->busName);
		return BCMRET_INTERNAL_ERROR;
	}

	blobmsg_add_string(handle->buf, "nvname", nvname);

	mret = ubus_invoke(handle->ctx, handle->id, "nvramUnset",
		handle->buf->head,
		callback_handleRet,
		&gret,
		TIMEOUT_DEFAULT_MDMACCESS);
	bcmuLog_notice("ubus invoked [%s]", ubus_strerror(mret));

	if (UBUS_STATUS_OK == mret)
	{
		bcmuLog_debug("nvramUnset method returned %d (%s)", gret.result, gret.resp);
		ret = gret.result;
	}

	ubusIntf_freeOutboundHandle(handle);

	bcmuLog_debug("ret=%d", ret);
	return ret;
}

BcmRet nvram_ubus_out_commit()
{
	const ZbusAddr *destAddr;
	GenericRet gret = { .result = BCMRET_INTERNAL_ERROR, };
	int mret;
	UbusOutboundHandle *handle = NULL;
	BcmRet ret = BCMRET_SUCCESS;

	bcmuLog_debug("Entered:");

	memset(&gret, 0, sizeof(GenericRet));

	destAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_WIFI);
	if (destAddr == NULL)
	{
		bcmuLog_error("Couldn't find bus address for wifi component!");
		return BCMRET_INTERNAL_ERROR;
	}

	handle = ubusIntf_getOutboundHandle(destAddr);
	if (handle == NULL)
	{
		bcmuLog_error("%s offline", destAddr->busName);
		return BCMRET_INTERNAL_ERROR;
	}

	mret = ubus_invoke(handle->ctx, handle->id, "nvramCommit",
		handle->buf->head,
		callback_handleRet,
		&gret,
		TIMEOUT_DEFAULT_MDMACCESS);
	bcmuLog_notice("ubus invoked [%s]", ubus_strerror(mret));

	if (UBUS_STATUS_OK == mret)
	{
		bcmuLog_debug("nvramCommit method returned %d (%s)", gret.result, gret.resp);
		ret = gret.result;
	}

	ubusIntf_freeOutboundHandle(handle);

	bcmuLog_debug("ret=%d", ret);
	return ret;
}
