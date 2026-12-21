/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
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

/*
 * WiFi.* TR-181 access via Ambiorix (amxb) on ubus.
 * Requires amxb_ubus backend and tr181-wifi exposing WiFi.* objects.
 * Use when BUILD_NEO_BDK and MESSAGE_BUS_UBUS are defined.
 *
 **************************************************************************/

#ifndef __WIFI_MD_AMXB_H__
#define __WIFI_MD_AMXB_H__

#include "bcm_retcodes.h"
#include <stddef.h>

#ifdef BUILD_NEO_BDK

#include <stdbool.h>
#include <amxc/amxc.h>

/**
 * Initialize Ambiorix ubus connection for WiFi.* access.
 * Loads the ubus backend if needed and connects to "ubus:".
 * @return BCMRET_SUCCESS on success, BCMRET_* on error.
 */
BcmRet wmd_amxb_init(void);

/**
 * Map TR-181 full path (Device.*) to Ambiorix/ubus object path for WiFi MD.
 * Rules: Device.WiFi.* -> WiFi.* ; Device.InterfaceStack.* unchanged ;
 * Device.QoS.* -> QoS.* ; otherwise copied unchanged.
 * @return true if @a out is null-terminated without truncation.
 */
bool wmd_fullpath_to_amxb_path(const char *fullpath, char *out, size_t out_len);

/**
 * Inverse of @ref wmd_fullpath_to_amxb_path for values returned from the bus.
 * @return true if @a out is null-terminated without truncation.
 */
bool wmd_amxb_path_to_fullpath(const char *amxb_path, char *out, size_t out_len);

/**
 * Clean up Ambiorix connection and free resources.
 */
void wmd_amxb_cleanup(void);

/**
 * Get parameter(s) from a WiFi.* object via Ambiorix _get.
 * @param parameter_path TR-181 path without "Device." (e.g. "WiFi.Radio.1.Enable" or "WiFi.Radio.1.").
 * @param ret Initialized amxc_var_t; on success receives result (htable/array).
 * @param depth 0 = full subtree, 1 = direct children only.
 * @param timeout_sec Timeout in seconds for the invoke.
 * @return BCMRET_SUCCESS on success, BCMRET_* on error.
 */
BcmRet wmd_amxb_get_parameter(const char *parameter_path,
                                amxc_var_t *ret,
                                int depth,
                                int timeout_sec);

/**
 * Set a parameter on a WiFi.* object via Ambiorix _set.
 * @param parameter_path TR-181 path without "Device." (e.g. "WiFi.Radio.1.Enable").
 * @param value Value to set (amxc_var_t: string, int, bool, etc.).
 * @param timeout_sec Timeout in seconds for the invoke.
 * @return BCMRET_SUCCESS on success, BCMRET_* on error.
 */
BcmRet wmd_amxb_set_parameter(const char *parameter_path,
                               const amxc_var_t *value,
                               int timeout_sec);

/**
 * Add only getParameterValues and setParameterValues to the bus method context
 * (getParameterValues, setParameterValues). Call after bus_addIntfMethods.
 * @param methodCtx ZbusMethodContext from zbusIntf_getMethodBuilder.
 * @return 0 on success, -1 on error.
 */
int wmd_amxb_add_methods(void *methodCtx);

#endif /* BUILD_NEO_BDK */

#endif /* __WIFI_MD_AMXB_H__ */
