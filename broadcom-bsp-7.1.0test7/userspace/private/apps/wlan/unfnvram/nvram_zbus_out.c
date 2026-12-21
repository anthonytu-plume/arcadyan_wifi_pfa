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
#include "bcm_ulog.h"
#include "nvram_zbus_out.h"
#if defined(BUILD_DBUS)
#include "nvram_dbus_out.h"
#elif defined(BUILD_UBUS)
#include "nvram_ubus_out.h"
#endif


BcmRet nvram_zbus_out_get(const char *nvname, char *result, size_t size)
{
	BcmRet ret = BCMRET_SUCCESS;

#if defined(BUILD_DBUS)
	ret = nvram_dbus_out_get(nvname, result, size);
#elif defined(BUILD_UBUS)
	ret = nvram_ubus_out_get(nvname, result, size);
#endif

	return ret;
}

BcmRet nvram_zbus_out_set(const char *nvname, const char *value)
{
	BcmRet ret = BCMRET_SUCCESS;

#if defined(BUILD_DBUS)
	ret = nvram_dbus_out_set(nvname, value);
#elif defined(BUILD_UBUS)
	ret = nvram_ubus_out_set(nvname, value);
#endif

	return ret;
}

BcmRet nvram_zbus_out_unset(const char *nvname)
{
	BcmRet ret = BCMRET_SUCCESS;

#if defined(BUILD_DBUS)
	ret = nvram_dbus_out_unset(nvname);
#elif defined(BUILD_UBUS)
	ret = nvram_ubus_out_unset(nvname);
#endif

	return ret;
}

BcmRet nvram_zbus_out_commit()
{
	BcmRet ret = BCMRET_SUCCESS;

#if defined(BUILD_DBUS)
	ret = nvram_dbus_out_commit();
#elif defined(BUILD_UBUS)
	ret = nvram_ubus_out_commit();
#endif

	return ret;
}
