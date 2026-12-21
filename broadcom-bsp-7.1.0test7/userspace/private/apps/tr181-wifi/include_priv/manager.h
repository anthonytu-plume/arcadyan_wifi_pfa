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
#ifndef __MANAGER_H__
#define __MANAGER_H__

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>

/**
 * @brief Add a SSID instance to the data model
 * @param radio_index The index of the radio: 0-based index
 * @param radio_instance The radio instance object
 * @param ssid_index The index of the SSID: 0-based index
 * @return amxd_status_t The status of the add operation
 */
amxd_status_t manager_add_ssid_instance(uint32_t radio_index, amxd_object_t* radio_instance, uint32_t ssid_index);

/**
 * @brief Delete all the SSID instances under a radio instance
 * @param radio_instance The radio instance object
 * @param dm The data model
 * @return amxd_status_t The status of the delete operation
 */
amxd_status_t manager_delete_ssid_instances(amxd_object_t* radio_instance, amxd_dm_t* const dm);

/**
 * @brief Add an Access Point instance to the data model
 * @param radio_index The index of the radio: 0-based index
 * @param ssid_instance The SSID instance object
 * @param ssid_index The index of the SSID: 0-based index
 * @return amxd_status_t The status of the add operation
 */
amxd_status_t manager_add_access_point_instance(uint32_t radio_index, amxd_object_t* ssid_instance, uint32_t ssid_index);

/**
 * @brief Delete the access point instances under a SSID instance
 * @param ssid_instance The SSID instance object
 * @return amxd_status_t The status of the delete operation
 */
amxd_status_t manager_delete_access_point_instance(amxd_object_t* ssid_instance);

/**
 * @brief Add or update an associated device instance to the data model
 * @param ifname The interface name
 * @param client_mac The client MAC address
 * @param auth_type The authentication type
 * @return amxd_status_t The status of the add operation
 */
amxd_status_t manager_add_associated_device_instance(const char* ifname,
            const char* client_mac,
            uint32_t auth_type);

/**
 * @brief Delete an associated device instance from the data model
 * @param ifname The interface name
 * @param client_mac The client MAC address
 * @return amxd_status_t The status of the delete operation
 */
amxd_status_t manager_delete_associated_device_instance(const char* ifname,
            const char* client_mac);

/**
 * @brief Get the mode based on the interface name
 * @param ifname The interface name
 * @return const char* The mode
 */
const char* manager_get_mode_based_on_ifname(const char* ifname);

/**
 * @brief Reconcile the bridge-port membership of a wifi interface to match its
 *        configured WlBrIndex. Membership is a pure function of wl_br_index -
 *        link state is intentionally not a factor (see manager.c for rationale).
 *        No-op (returns 0) when built without BUILD_SMARTMESH_FOR_PRPL, since
 *        Bridging. does not exist on Neo BDK builds.
 * @param ifname The network interface name, e.g. "wl0", "wl0.1"
 * @param ssid_fullpath The fullpath of the SSID instance, e.g. "Device.WiFi.SSID.1."
 * @param wl_br_index The configured bridge index (0-based, maps to
 *        Bridging.Bridge.{wl_br_index+1}.). -1 means "not under any bridge".
 * @return int 0 on success, negative error code on failure
 */
int manager_bridge_reconcile_port(const char* ifname, const char* ssid_fullpath, int32_t wl_br_index);

/**
 * @brief Initialize the manager
 * @return int The status of the initialization
 */
int manager_init(void);

/**
 * @brief Cleanup the manager
 * @return int The status of the cleanup
 */
int manager_cleanup(void);

#endif