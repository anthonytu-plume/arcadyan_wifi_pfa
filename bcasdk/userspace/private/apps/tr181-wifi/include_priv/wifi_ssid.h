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
#ifndef __wifi_ssid_h__
#define __wifi_ssid_h__

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>

typedef struct _ssid_stats_t {
    uint64_t bytes_sent;
    uint64_t bytes_received;
    uint64_t packets_sent;
    uint64_t packets_received;
    uint64_t multicast_packets_sent;
    uint64_t multicast_packets_received;
    uint64_t unicast_packets_sent;
    uint64_t unicast_packets_received;
    uint64_t broadcast_packets_sent;
    uint64_t broadcast_packets_received;
    uint32_t errors_sent;
    uint32_t errors_received;
    uint32_t discard_packets_sent;
    uint32_t discard_packets_received;
    uint32_t unknown_proto_packets_received;
    uint32_t retrans_count;
    uint32_t failed_retrans_count;
    uint32_t retry_count;
    uint32_t multiple_retry_count;
    uint32_t ack_failure_count;
    uint32_t aggregated_packet_count;
} ssid_stats_t;

int ssid_create_private_data(amxd_object_t* ssid_object);
int ssid_destroy_private_data(amxd_object_t* ssid_object);

int ssid_get_last_changed_timestamp(const amxd_object_t* ssid_object, uint32_t* timestamp);

int ssid_get_stats(const amxd_object_t* ssid_object, ssid_stats_t* stats);

int ssid_add_qos_queues(const amxd_object_t* ssid_object);

int ssid_remove_qos_queues(const amxd_object_t* ssid_object, uint32_t* removed);

void ssid_handle_object_changed(const amxc_var_t* const data);

/**
 * Set the queues_enabled flag in the SSID private data.
 * This is called by wifi_qos when pending ADD actions are updated.
 * @param ssid_object: The SSID object.
 * @param enabled: The new value for queues_enabled.
 * @return: 0 if successful, -1 otherwise.
 */
int ssid_set_queues_enabled(const amxd_object_t* ssid_object, bool enabled);

int ssid_add_interface_stack(const amxd_object_t* ssid_object);

int ssid_remove_interface_stack(const amxd_object_t* ssid_object);

void ssid_handle_netlink_event(const char* ifname, bool linkup);

int ssid_dump_private_data(const amxd_object_t* ssid_object, amxc_var_t* data);

int ssid_adjust_existing_instances(void);
#endif // __wifi_ssid_h__