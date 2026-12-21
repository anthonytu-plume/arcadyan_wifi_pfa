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
#include <gio/gio.h>
#include "bcm_zbus_intf.h"
#include "bcm_dbus_intf.h"

BcmRet nvram_dbus_out_get(const char *nvname, char *result, size_t size)
{
	const ZbusAddr *destAddr;
	GVariant *gresult = NULL;
	GError *gerror = NULL;
	GDBusProxy *proxy = NULL;
	BcmRet ret = BCMRET_SUCCESS;

	bcmuLog_debug("Entered: nvname=%s", nvname);

	destAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_WIFI);
	if (destAddr == NULL)
	{
		bcmuLog_error("Couldn't find bus address for wifi component!");
		return BCMRET_INTERNAL_ERROR;
	}

	proxy = dbusIntf_getOutboundHandle(destAddr);
	if (proxy == NULL)
	{
		bcmuLog_error("Failed to create proxy!");
		return BCMRET_INTERNAL_ERROR;
	}

	gresult = g_dbus_proxy_call_sync(proxy,
		"nvramGet",
		g_variant_new("(s)", nvname),
		G_DBUS_CALL_FLAGS_NONE,
		-1,
		NULL,
		&gerror);

	dbusIntf_freeOutboundHandle(proxy);

	if (gerror != NULL)
	{
		bcmuLog_error("g_dbus_proxy_call_sync error for %s: %s",
			destAddr->compName, gerror->message);
		g_error_free(gerror);
		ret = BCMRET_INTERNAL_ERROR;
	}
	else
	{
		const gchar *response = NULL;

		g_variant_get(gresult, "(&su)", &response, &ret);
		bcmuLog_notice("dbus method returned %d (%s)", ret, response);
		if (ret == BCMRET_SUCCESS)
		{
			strncpy(result, response, size-1);
		}
		g_variant_unref(gresult);
	}

	bcmuLog_debug("ret=%d", ret);
	return ret;
}

BcmRet nvram_dbus_out_set(const char *nvname, const char *value)
{
	const ZbusAddr *destAddr;
	GDBusProxy *proxy = NULL;
	GVariant *gresult = NULL;
	GError *gerror = NULL;
	BcmRet ret = BCMRET_SUCCESS;

	bcmuLog_debug("Entered: nvname=%s", nvname);

	destAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_WIFI);
	if (destAddr == NULL)
	{
		bcmuLog_error("Couldn't find bus address for wifi component!");
		return BCMRET_INTERNAL_ERROR;
	}

	proxy = dbusIntf_getOutboundHandle(destAddr);
	if (proxy == NULL)
	{
		bcmuLog_error("Failed to create proxy!");
		return BCMRET_INTERNAL_ERROR;
	}

	gresult = g_dbus_proxy_call_sync(proxy,
		"nvramSet",
		g_variant_new("(ss)", nvname, value),
		G_DBUS_CALL_FLAGS_NONE,
		-1,
		NULL,
		&gerror);

	dbusIntf_freeOutboundHandle(proxy);

	if (gerror != NULL)
	{
		bcmuLog_error("g_dbus_proxy_call_sync error for %s: %s",
			destAddr->compName, gerror->message);
		g_error_free(gerror);
		ret = BCMRET_INTERNAL_ERROR;
	}
	else
	{
		g_variant_get(gresult, "(u)", &ret);
		bcmuLog_notice("dbus method returned %d", ret);
		g_variant_unref(gresult);
	}

	bcmuLog_debug("ret=%d", ret);
	return ret;
}

BcmRet nvram_dbus_out_unset(const char *nvname)
{
	const ZbusAddr *destAddr;
	GDBusProxy *proxy = NULL;
	GVariant *gresult = NULL;
	GError *gerror = NULL;
	BcmRet ret = BCMRET_SUCCESS;

	bcmuLog_debug("Entered: nvname=%s", nvname);

	destAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_WIFI);
	if (destAddr == NULL)
	{
		bcmuLog_error("Couldn't find bus address for wifi component!");
		return BCMRET_INTERNAL_ERROR;
	}

	proxy = dbusIntf_getOutboundHandle(destAddr);
	if (proxy == NULL)
	{
		bcmuLog_error("Failed to create proxy!");
		return BCMRET_INTERNAL_ERROR;
	}

	gresult = g_dbus_proxy_call_sync(proxy,
		"nvramUnset",
		g_variant_new("(s)", nvname),
		G_DBUS_CALL_FLAGS_NONE,
		-1,
		NULL,
		&gerror);

	dbusIntf_freeOutboundHandle(proxy);

	if (gerror != NULL)
	{
		bcmuLog_error("g_dbus_proxy_call_sync error for %s: %s",
			destAddr->compName, gerror->message);
		g_error_free(gerror);
		ret = BCMRET_INTERNAL_ERROR;
	}
	else
	{
		g_variant_get(gresult, "(u)", &ret);
		bcmuLog_notice("dbus method returned %d", ret);
		g_variant_unref(gresult);
	}

	bcmuLog_debug("ret=%d", ret);
	return ret;
}

BcmRet nvram_dbus_out_commit()
{
	const ZbusAddr *destAddr;
	GDBusProxy *proxy = NULL;
	GVariant *gresult = NULL;
	GError *gerror = NULL;
	BcmRet ret = BCMRET_SUCCESS;

	bcmuLog_debug("Entered:");

	destAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_WIFI);
	if (destAddr == NULL)
	{
		bcmuLog_error("Couldn't find bus address for wifi component!");
		return BCMRET_INTERNAL_ERROR;
	}

	proxy = dbusIntf_getOutboundHandle(destAddr);
	if (proxy == NULL)
	{
		bcmuLog_error("Failed to create proxy!");
		return BCMRET_INTERNAL_ERROR;
	}

	gresult = g_dbus_proxy_call_sync(proxy,
		"nvramCommit",
		NULL,
		G_DBUS_CALL_FLAGS_NONE,
		-1,
		NULL,
		&gerror);

	dbusIntf_freeOutboundHandle(proxy);

	if (gerror != NULL)
	{
		bcmuLog_error("g_dbus_proxy_call_sync error for %s: %s",
			destAddr->compName, gerror->message);
		g_error_free(gerror);
		ret = BCMRET_INTERNAL_ERROR;
	}
	else
	{
		g_variant_get(gresult, "(u)", &ret);
		bcmuLog_notice("dbus method returned %d", ret);
		g_variant_unref(gresult);
	}

	bcmuLog_debug("ret=%d", ret);
	return ret;
}
