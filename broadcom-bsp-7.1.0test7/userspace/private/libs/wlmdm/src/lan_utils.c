/*
 *  Copyright 2025, Broadcom Corporation
 * <:label-BRCM:2025:proprietary:standard
 * 
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 * 
 *  Except as expressly set forth in the Authorized License,
 * 
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 * 
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 * 
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
*/
#include <string.h>
#include <stdio.h>

#include "cms_util.h"
#include "lan_utils.h"

/**
 * Parse bridge index from nvram name that may contain either decimal or hex format.
 * Supports both "lan10_ifnames" (decimal) and "lana_ifnames" (hex, where a=10).
 * 
 * @param nvname    The nvram name (e.g., "lan_ifnames", "lan10_ifnames", "lana_ifnames")
 * @param prefix    The prefix to match (e.g., "lan", must end before the number)
 * @param suffix    The suffix to match (e.g., "_ifnames", "_ifname")
 * @param bi        Pointer to store the parsed bridge index (0 if no number found)
 * @return          0 on success, -1 on failure
 */
int parse_lan_bridge_index(const char *nvname, const char *prefix, const char *suffix, int *bi)
{
    int prefix_len, suffix_len, name_len;
    char index_str[16] = {0};
    int index_len;

    if (!nvname || !prefix || !suffix || !bi)
        return -1;

    *bi = 0;  // Default to 0 if no index found

    prefix_len = strlen(prefix);
    suffix_len = strlen(suffix);
    name_len = strlen(nvname);

    // Check if nvname starts with prefix and ends with suffix
    if (cmsUtl_strncmp(nvname, prefix, prefix_len) != 0)
        return -1;

    if (name_len < suffix_len || cmsUtl_strcmp(nvname + name_len - suffix_len, suffix) != 0)
        return -1;

    // Extract the index part between prefix and suffix
    index_len = name_len - prefix_len - suffix_len;

    if (index_len < 0)
    {
        // Malformed nvram name
        cmsLog_error("Malformed nvram name: %s", nvname);
        return -1;
    }

    if (index_len == 0)
    {
        // No index means bridge 0 (e.g., "lan_ifnames")
        *bi = 0;
        return 0;
    }

    if (index_len >= sizeof(index_str))
        return -1;  // Index too long

    memcpy(index_str, nvname + prefix_len, index_len);
    index_str[index_len] = '\0';

    // Try to parse as decimal first
    if (sscanf(index_str, "%d", bi) == 1)
    {
        // Successfully parsed as decimal
        return 0;
    }
    
    // Try to parse as hex (single hex digit: a-f or A-F for 10-15)
    if (index_len == 1)
    {
        char c = index_str[0];
        if (c >= 'a' && c <= 'f')
        {
            *bi = 10 + (c - 'a');
            cmsLog_notice("Converted hex nvram name %s to bridge index %d", nvname, *bi);
            return 0;
        }
        else if (c >= 'A' && c <= 'F')
        {
            *bi = 10 + (c - 'A');
            cmsLog_notice("Converted hex nvram name %s to bridge index %d", nvname, *bi);
            return 0;
        }
    }
    
    // Could not parse
    cmsLog_error("Failed to parse bridge index from nvram name: %s", nvname);
    return -1;
}

