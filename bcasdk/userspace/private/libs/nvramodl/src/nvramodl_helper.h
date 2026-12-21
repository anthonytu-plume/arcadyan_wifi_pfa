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
 * nvramodl_helper.h - Helper functions for nvramodl
 */

#ifndef __NVRAMODL_HELPER_H__
#define __NVRAMODL_HELPER_H__

#include <stddef.h>
#include <nvxlate/nvxlate_ret.h>
#include "nvramodl.h"

/**
 * Replace the {i} placeholder in tr181_object with instance, producing a
 * path with a trailing dot (ready for UBUS). Handles suffixed templates
 * like "Device.WiFi.AccessPoint.{i}.Security".
 *
 * @param tr181_object Object template with {i} placeholder
 * @param instance     Instance number (>0)
 * @param path         Output buffer
 * @param path_size    Size of output buffer
 */
void nvramodl_instance_build_path(const char *tr181_object, int instance,
	char *path, size_t path_size);

/**
 * Extract the instance number from a resolved TR-181 path using
 * the object template.
 *
 * E.g., template="Device.WiFi.Radio.{i}", path="Device.WiFi.Radio.2."
 *       -> returns 2.
 *       template="Device.WiFi.AccessPoint.{i}.Security",
 *       path="Device.WiFi.AccessPoint.3.Security."
 *       -> returns 3.
 *
 * @param tr181_object  Object template with {i} placeholder
 * @param instance_path Resolved path with actual instance number
 * @return Instance number (>0), or -1 on parse failure
 */
int nvramodl_instance_extract_number(const char *tr181_object,
	const char *instance_path);

/**
 * Get the number of radio instances.
 * The results are cached to avoid repeated ODL queries.
 *
 * @return The number of radio instances, or -1 on error
 */
int nvramodl_get_num_radio_instances(void);

#if defined(BUILD_NEO_BDK)
/**
 * Query a parameter from a generic MDM/UBUS component via strproto getParameterValues.
 *
 * @param comp      The component name (e.g., "devinfo")
 * @param fullpath  The full TR-181 path of the parameter
 * @param value     Output buffer for the parameter value
 * @param size      Size of the output buffer
 * @return NVXLATE_OK on success, error code otherwise
 */
NvxlateRet nvramodl_query_md_parameter(const char *comp, const char *fullpath, char *value, size_t size);
#endif

#endif /* __NVRAMODL_HELPER_H__ */
