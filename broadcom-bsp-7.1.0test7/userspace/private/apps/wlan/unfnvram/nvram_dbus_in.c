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
#include <gio/gio.h>
#include "bcm_ulog.h"
#include "bcm_zbus_intf.h"
#include "nvram_dbus_in.h"
#include "nvram_api.h"

static void nvram_dbus_in_get(void *input, void **output);
static void nvram_dbus_in_set(void *input, void **output);
static void nvram_dbus_in_unset(void *input, void **output);
static void nvram_dbus_in_commit(void *input, void **output);

static ZbusMethodInfo nvramMethods[] =
{
	{
		.name = "nvramGet",
		.introspection = DBUS_NVRAMGET_METHOD_INTROSPECTION,
		.handler = nvram_dbus_in_get,
		.intfHandler = NULL,
		.objPath = ""
	},
	{
		.name = "nvramSet",
		.introspection = DBUS_NVRAMSET_METHOD_INTROSPECTION,
		.handler = nvram_dbus_in_set,
		.intfHandler = NULL,
		.objPath = ""
	},
	{
		.name = "nvramUnset",
		.introspection = DBUS_NVRAMUNSET_METHOD_INTROSPECTION,
		.handler = nvram_dbus_in_unset,
		.intfHandler = NULL,
		.objPath = ""
	},
	{
		.name = "nvramCommit",
		.introspection = DBUS_NVRAMCOMMIT_METHOD_INTROSPECTION,
		.handler = nvram_dbus_in_commit,
		.intfHandler = NULL,
		.objPath = ""
	}
};

BcmRet nvram_dbus_in_addMethods(ZbusMethodContext *ctx)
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

static void nvram_dbus_in_get(void *input, void **output)
{
	GVariant *parameters = (GVariant *) input;
	GVariant **result = (GVariant **) output;
	const gchar *nvName = NULL;
	char *value;
	BcmRet ret = BCMRET_SUCCESS;

	g_variant_get(parameters, "(&s)", &nvName);
	value = nvram_unf_get(nvName);
	if (value == NULL)
	{
		ret = BCMRET_OBJECT_NOT_FOUND;
		value = strdup("");
	}
	*result = g_variant_new("(su)", value, ret);
	free(value);
	return;
}

static void nvram_dbus_in_set(void *input, void **output)
{
	GVariant *parameters = (GVariant *) input;
	GVariant **result = (GVariant **) output;
	gchar *nvName = NULL;
	gchar *nvValue = NULL;
	BcmRet ret = BCMRET_SUCCESS;

	g_variant_get(parameters, "(ss)", &nvName, &nvValue);
	ret = nvram_set(nvName, nvValue);
	*result = g_variant_new("(u)", ret);
	g_free(nvName);
	g_free(nvValue);
	return;
}

static void nvram_dbus_in_unset(void *input, void **output)
{
	GVariant *parameters = (GVariant *) input;
	GVariant **result = (GVariant **) output;
	gchar *nvName = NULL;
	BcmRet ret = BCMRET_SUCCESS;

	g_variant_get(parameters, "(s)", &nvName);
	ret = nvram_unset(nvName);
	*result = g_variant_new("(u)", ret);
	g_free(nvName);
	return;
}

static void nvram_dbus_in_commit(void *input, void **output)
{
	GVariant **result = (GVariant **) output;
	BcmRet ret = BCMRET_SUCCESS;

	ret = nvram_commit();
	*result = g_variant_new("(u)", ret);
	return;
}
