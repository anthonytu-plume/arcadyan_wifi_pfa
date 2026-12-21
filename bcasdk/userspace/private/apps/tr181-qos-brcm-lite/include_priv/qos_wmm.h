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

#ifndef __QOS_WMM_H__
#define __QOS_WMM_H__

#include <stdbool.h>
#include <amxc/amxc.h>
#include <amxd/amxd_types.h>
#include <amxb/amxb.h>

/**
 * @brief Initialize WMM marking handler
 *
 * Uses amxb_wait_for_object to wait for WiFi.SSID. to become available,
 * then subscribes to status change events. This allows QoS module to start
 * before WiFi module is ready.
 *
 * @return 0 on success, non-zero on failure
 */
int qos_wmm_init(void);

/**
 * @brief Cleanup WMM marking handler
 *
 * Unsubscribes from WiFi events and cleans up resources.
 */
void qos_wmm_cleanup(void);

/**
 * @brief Set WMM marking rules for a WiFi interface
 *
 * Adds or removes ebtables wmm-mark rules for the specified interface.
 * Rules are added for IPv4, IPv6, and VLAN traffic.
 *
 * @param ifname Interface name (e.g., "wl0", "wl0.1")
 * @param enable TRUE to add rules, FALSE to remove
 * @return 0 on success, non-zero on failure
 */
int qos_wmm_set_policy(const char* ifname, bool enable);

/**
 * @brief Event handler for WiFi SSID status changes
 *
 * Called via ODL event subscription when WiFi.SSID.{i}. object changes.
 * Checks if Status parameter changed and applies/removes WMM rules.
 *
 * This function is registered in ODL %populate section and called by
 * Ambiorix when dm:object-changed event is received for WiFi.SSID.{i}.
 *
 * @param sig_name Signal name (unused)
 * @param data Event data containing path and parameters
 * @param priv Private data (unused)
 */
void _wifi_ssid_status_handler(const char* const sig_name,
                               const amxc_var_t* const data,
                               void* const priv);

#endif /* __QOS_WMM_H__ */
