/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom
 *  All Rights Reserved
 *
 * <:label-BRCM:2026:proprietary:standard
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
 * :>
 *
 ************************************************************************/

#ifndef __NVXLATE_NVN_H__
#define __NVXLATE_NVN_H__

/**
 * @file nvxlate_nvn.h
 * @brief NVRAM Name (NVN) parsing and generation utilities
 *
 * This module handles the parsing and generation of NVRAM variable names
 * following Broadcom's naming conventions:
 *   - "wl%d.%d_XXXX" - radio index, VIF index, config name
 *   - "wl%d_XXXX"    - radio index only, config name
 *   - "lan[N]_suffix" - LAN bridge index (decimal or single hex digit)
 */

#include <stddef.h>
#include <stdbool.h>
#include "nvxlate_ret.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Parse nvram variable name into components
 *
 * Parses names following Broadcom convention:
 * - "wl%d.%d_XXXX" -> radio_index, vif_index, conf_name
 * - "wl%d_XXXX"    -> radio_index, vif_index=-1, conf_name
 *
 * @param nvname      Input nvram name (e.g., "wl0.1_ssid")
 * @param radio_index Output: radio index (0-based)
 * @param vif_index   Output: VIF index (0-based), -1 if not present
 * @param conf_name   Output: configuration name (e.g., "ssid")
 * @param size        Size of conf_name buffer
 *
 * @return NVXLATE_OK on success
 * @return NVXLATE_INVALID_PARAM if parameters are NULL or name too short
 * @return NVXLATE_PARSE_ERROR if name doesn't match expected format
 */
NvxlateRet nvxlate_nvn_disassemble(const char *nvname,
                                    int *radio_index,
                                    int *vif_index,
                                    char *conf_name,
                                    size_t size);

/**
 * @brief Generate nvram variable name from components
 *
 * Generates nvram name from a pattern and indices. Supports patterns
 * with optional sections using [...] syntax:
 * - "wl%d[.%d]_ssid" with vif_index > 0 -> "wl0.1_ssid"
 * - "wl%d[.%d]_ssid" with vif_index <= 0 -> "wl0_ssid"
 *
 * If pattern is a simple config name (no %d), prepends "wl%d[.%d]_":
 * - "ssid" with radio_index=0, vif_index=1 -> "wl0.1_ssid"
 * - "ssid" with radio_index=0, vif_index=0 -> "wl0_ssid"
 *
 * @param pattern     Pattern or simple conf name
 * @param radio_index Radio index (0-based)
 * @param vif_index   VIF index (0-based), <= 0 to omit
 * @param nvname      Output buffer for generated name
 * @param size        Size of output buffer
 *
 * @return NVXLATE_OK on success
 * @return NVXLATE_INVALID_PARAM if parameters are NULL
 * @return NVXLATE_BUFFER_TOO_SMALL if output buffer too small
 */
NvxlateRet nvxlate_nvn_generate(const char *pattern,
                                 int radio_index,
                                 int vif_index,
                                 char *nvname,
                                 size_t size);

/**
 * @brief Check if nvram name follows wl%d[.%d]_XXX convention
 *
 * @param nvname Name to check
 * @return true if name matches convention, false otherwise
 */
bool nvxlate_nvn_is_wl_format(const char *nvname);

/**
 * @brief Extract configuration name from nvram name
 *
 * For "wl0.1_ssid" returns "ssid"
 * For "wl0_channel" returns "channel"
 * For names not matching wl format, returns the original name
 *
 * @param nvname      Input nvram name
 * @param conf_name   Output buffer for configuration name
 * @param size        Size of output buffer
 *
 * @return NVXLATE_OK on success
 * @return NVXLATE_INVALID_PARAM if parameters are NULL
 */
NvxlateRet nvxlate_nvn_get_conf_name(const char *nvname,
                                      char *conf_name,
                                      size_t size);

/**
 * @brief Parse bridge index from LAN-style nvram variable name
 *
 * Extracts the bridge index from names like "lan_ifnames" (index 0),
 * "lan1_ifnames" (index 1), "lana_ifnames" (index 10, hex digit).
 *
 * Supports decimal indices and single hex digits a-f / A-F for 10-15.
 *
 * @param nvname       Input nvram name (e.g., "lan1_ifnames", "lana_ifname")
 * @param prefix       Prefix to match (e.g., "lan")
 * @param suffix       Suffix to match (e.g., "_ifnames", "_ifname")
 * @param bridge_index Output: parsed bridge index (0 if no index between
 *                     prefix and suffix)
 *
 * @return NVXLATE_OK on success
 * @return NVXLATE_INVALID_PARAM if any parameter is NULL
 * @return NVXLATE_PARSE_ERROR if name doesn't match prefix/suffix or
 *         the index portion cannot be parsed
 */
NvxlateRet nvxlate_nvn_parse_lan_bridge_index(const char *nvname,
                                               const char *prefix,
                                               const char *suffix,
                                               int *bridge_index);

#ifdef __cplusplus
}
#endif

#endif /* __NVXLATE_NVN_H__ */
