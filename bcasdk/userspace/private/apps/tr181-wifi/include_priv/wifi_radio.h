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
#ifndef __WIFI_INTERNAL_H__
#define __WIFI_INTERNAL_H__

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>

typedef struct _radio_stats_t {
   uint64_t bytes_sent;
   uint64_t bytes_received;
   uint64_t packets_sent;
   uint64_t packets_received;
   uint32_t errors_sent;
   uint32_t errors_received;
   uint32_t discard_packets_sent;
   uint32_t discard_packets_received;    
   uint32_t manual_channel_change_count;
   uint32_t PLCP_error_count;
   uint32_t FCS_error_count;
   uint32_t invalid_mac_count;
   uint32_t packets_other_received;
   int32_t noise;
    //TODO: Add more stats

} radio_stats_t;

void radio_handle_object_changed(const amxc_var_t* const data);

/* Get the supported operating channel bandwidths for the radio.
* @param[in] radio_object: The radio object
* @param[in] supported_channel_bandwidth: The supported channel bandwidth
* @param[in] operating_frequency_band: The operating frequency band
* @param[out] str_bandwidths: The supported operating channel bandwidths
* @return: 0 if successful, -1 if error
*/
int radio_get_supported_operating_channel_bandwidths(const amxd_object_t* radio_object, const char* supported_channel_bandwidth,
    const char* operating_frequency_band,
    amxc_string_t* str_bandwidths);

int radio_create_private_data(amxd_object_t* radio_object);
int radio_destroy_private_data(amxd_object_t* radio_object);

int radio_get_standards(const amxd_object_t* radio_object, const char* operating_frequency_band, amxc_string_t* str_standards);

/* Update the values of rate(BasicDataTransmitRates, SupportedDataTransmitRates, OperationalDataTransmitRates) for the radio.
* @param[in] name: The radio name
* @param[in] args_to_update(hashtable): The arguments to update
* @return: 0 if successful, -1 if error
*/
int radio_update_rate(const char* name, amxc_var_t* args_to_update);


int radio_get_capabilities(const amxd_object_t* radio_object, bool* support11be, bool* support11ax, bool* support11ac);

int radio_get_possible_channels(const char* name, amxc_string_t* str_channels);

int radio_get_channelspec(const char* name, uint32_t* channel, amxc_string_t* str_bandwidth);

/* Get the rate for the radio.
* @param[in] name: The radio name
* @param[out] rate: The rate in Mbps
* @return: 0 if successful, -1 if error
*/
int radio_get_rate(const char* name, uint32_t* rate);

/* Get the transmit power for the radio.
* @param[in] name: The radio name
* @param[out] power: The transmit power in dBm
* @return: 0 if successful, -1 if error
* Note: The transmit power represents the percentage of full power.
*/
int radio_get_transmit_power(const char* name, uint32_t* power);

int radio_get_last_changed_timestamp(const amxd_object_t* radio_object, uint32_t* timestamp);

int radio_get_stats(const amxd_object_t* radio_object, radio_stats_t* stats);

int radio_get_version(const char* name, amxc_string_t* str_version);

int radio_dump_private_data(const amxd_object_t* radio_object, amxc_var_t* data);

int radio_adjust_existing_instances(void);
#endif /* __WIFI_INTERNAL_H__ */