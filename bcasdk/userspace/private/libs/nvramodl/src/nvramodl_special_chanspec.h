/*
 * Copyright (c) 2026 Broadcom Corporation
 * All Rights Reserved
 *
 *<:label-BRCM:2026:proprietary:standard
 *
 * This program is the proprietary software of Broadcom and/or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate, written license agreement executed
 * between you and Broadcom (an "Authorized License").  Except as set forth in
 * an Authorized License, Broadcom grants no license (express or implied), right
 * to use, or waiver of any kind with respect to the Software, and Broadcom
 * expressly reserves all rights in and to the Software and all intellectual
 * property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 * NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 * BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 *    constitutes the valuable trade secrets of Broadcom, and you shall use
 *    all reasonable efforts to protect the confidentiality thereof, and to
 *    use this information only in connection with your use of Broadcom
 *    integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *    PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *    LIMITED REMEDY.
 *:>
 *
 * nvramodl_special_chanspec.h - Special handlers for wl%d_chanspec NVRAM variables
 *
 * Handles chanspec (channel specification) NVRAM variables that encode
 * channel, band, bandwidth, and sideband information in composite format.
 * Provides utilities for converting between chanspec strings and TR-181
 * data model parameters via UBUS/Ambiorix calls.
 */

#ifndef __NVRAMODL_SPECIAL_CHANSPEC_H__
#define __NVRAMODL_SPECIAL_CHANSPEC_H__

#include <nvxlate/nvxlate_ret.h>
#include <nvxlate/nvxlate_chanspec.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * GET handler for wl%d_chanspec NVRAM variables.
 * Retrieves the current chanspec configuration from the TR-181 data model
 * and converts it to chanspec string format.
 */
NvxlateRet nvramodl_special_chanspec_get(const char *nvname, char *value, size_t size);

/**
 * SET handler for wl%d_chanspec NVRAM variables.
 * Parses chanspec string and updates corresponding TR-181 data model
 * parameters via UBUS/Ambiorix.
 */
NvxlateRet nvramodl_special_chanspec_set(const char *nvname, const char *value);

NvxlateRet nvramodl_special_nctrlsb_get(const char *nvname, char *value, size_t size);

/**
 * SET handler for wl%d_nctrlsb NVRAM variables.
 */
NvxlateRet nvramodl_special_nctrlsb_set(const char *nvname, const char *value);

/**
 * Foreach handler for wl%d_nctrlsb NVRAM variables.
 */
NvxlateRet nvramodl_special_nctrlsb_foreach(nvxlate_foreach_func foreach_func, void *data);

/**
 * Foreeach handler for wl%d_chanspec NVRAM variables.
 */
NvxlateRet nvramodl_special_chanspec_foreach(nvxlate_foreach_func foreach_func, void *data);

/**
 * GET handler for wl%d_channel NVRAM variables.
 * Reads X_BROADCOM_COM_ChannelConfigured instead of Channel, since Channel's
 * own read action live-queries the wl driver.
 */
NvxlateRet nvramodl_special_channel_get(const char *nvname, char *value, size_t size);

/**
 * SET handler for wl%d_channel NVRAM variables.
 * Writes Channel directly (unchanged from the plain mapping this replaces).
 */
NvxlateRet nvramodl_special_channel_set(const char *nvname, const char *value);

/**
 * Foreach handler for wl%d_channel NVRAM variables.
 */
NvxlateRet nvramodl_special_channel_foreach(nvxlate_foreach_func foreach_func, void *data);

#ifdef __cplusplus
}
#endif

#endif /* __NVRAMODL_SPECIAL_CHANSPEC_H__ */
