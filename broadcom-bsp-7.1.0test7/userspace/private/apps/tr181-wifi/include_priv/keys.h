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
#ifndef __KEYS_H__
#define __KEYS_H__

#define PREFIX_DEVICE "Device."

#ifdef RUN_SIMULATION
#define PREFIX_FS "/workroom/fs_root"
#else
#define PREFIX_FS ""
#endif

#define FULLPATH_WIFI "WiFi."
#define FULLPATH_RADIO "WiFi.Radio."
#define FULLPATH_SSID "WiFi.SSID."
#define FULLPATH_ACCESS_POINT "WiFi.AccessPoint."

#define PARAM_RADIO_ENABLE "Enable"
#define PARAM_RADIO_STATUS "Status"
#define PARAM_RADIO_MAX_SUPPORTED_SSIDS "MaxSupportedSSIDs"
#define PARAM_RADIO_NAME "Name"
#define PARAM_RADIO_CHANNEL "Channel"
#define PARAM_RADIO_X_BROADCOM_COM_CHANNELCONFIGURED "X_BROADCOM_COM_ChannelConfigured"
#define PARAM_RADIO_SUPPORTED_FREQUENCY_BANDS "SupportedFrequencyBands"
#define PARAM_RADIO_AUTO_CHANNEL_SUPPORTED "AutoChannelSupported"
#define PARAM_RADIO_AUTO_CHANNEL_ENABLE "AutoChannelEnable"
#define PARAM_RADIO_OPERATING_FREQUENCY_BAND "OperatingFrequencyBand"
#define PARAM_RADIO_GUARD_INTERVAL "GuardInterval"
#define PARAM_RADIO_TRANSMIT_POWER_SUPPORTED "TransmitPowerSupported"
#define PARAM_RADIO_SUPPORTED_OPERATING_CHANNEL_BANDWIDTHS "SupportedOperatingChannelBandwidths"
#define PARAM_RADIO_SUPPORTED_CHANNEL_BANDWIDTH "SupportedChannelBandwidth"
#define PARAM_RADIO_OPERATING_STANDARDS "OperatingStandards"
#define PARAM_RADIO_SUPPORTED_STANDARDS "SupportedStandards"
#define PARAM_RADIO_TRANSMIT_POWER "TransmitPower"
#define PARAM_RADIO_EXTENSION_CHANNEL "ExtensionChannel"
#define PARAM_RADIO_OPERATING_CHANNEL_BANDWIDTH "OperatingChannelBandwidth"
#define PARAM_RADIO_MAX_BIT_RATE "MaxBitRate"
#define PARAM_RADIO_CURRENT_OPERATING_CHANNEL_BANDWIDTH "CurrentOperatingChannelBandwidth"
#define PARAM_RADIO_POSSIBLE_CHANNELS "PossibleChannels"
#define PARAM_RADIO_CHANNELS_IN_USE "ChannelsInUse"
#define PARAM_RADIO_LAST_CHANGE "LastChange"


/* Broadcom specific parameters */
#define PARAM_RADIO_X_BROADCOM_COM_WLEHTFEATURES "X_BROADCOM_COM_WlEhtFeatures"
#define PARAM_RADIO_X_BROADCOM_COM_WLHEFEATURES "X_BROADCOM_COM_WlHeFeatures"
#define PARAM_RADIO_X_BROADCOM_COM_WLVHTFEATURES "X_BROADCOM_COM_WlVhtFeatures"
#define PARAM_RADIO_X_BROADCOM_COM_WLVHTMODE "X_BROADCOM_COM_WlVhtMode"
#define PARAM_RADIO_X_BROADCOM_COM_WLBASICRATE "X_BROADCOM_COM_WlBasicRate"
#define PARAM_RADIO_X_BROADCOM_COM_WLNMODE "X_BROADCOM_COM_WlNmode"

#define PARAM_RADIO_STATS_MANUAL_CHANNEL_CHANGE_COUNT "ManualChannelChangeCount"

#define PARAM_SSID_NAME "Name"
#define PARAM_SSID_SSID "SSID"
#define PARAM_SSID_ENABLE "Enable"
#define PARAM_SSID_STATUS "Status"
#define PARAM_SSID_LAST_CHANGE "LastChange"
#define PARAM_SSID_LOWER_LAYERS "LowerLayers"
#define PARAM_SSID_ADAPTER "X_BROADCOM_COM_Adapter"
#define PARAM_SSID_INDEX "X_BROADCOM_COM_Index"
#define PARAM_SSID_MAC_ADDRESS "MACAddress"
#define PARAM_SSID_WLBRINDEX "X_BROADCOM_COM_WlBrIndex"

#define PARAM_ACCESS_POINT_ENABLE "Enable"
#define PARAM_ACCESS_POINT_STATUS "Status"
#define PARAM_ACCESS_POINT_ADAPTER PARAM_SSID_ADAPTER
#define PARAM_ACCESS_POINT_INDEX PARAM_SSID_INDEX
#define PARAM_ACCESS_POINT_SSID_REFERENCE "SSIDReference"
#define PARAM_ACCESS_POINT_ASSOCIATION_TIME "AssociationTime"


#define PARAM_SECURITY_RESET "Reset"
#define PARAM_SECURITY_MODE_ENABLED "ModeEnabled"
#define PARAM_SECURITY_WEP_KEY "WEPKey"
#define PARAM_SECURITY_SHA256_ENABLED "X_BROADCOM_COM_SHA256Enabled"
#define PARAM_SECURITY_WLAUTAKM "WlAuthAkm"
#define PARAM_SECURITY_WLAUTMODE "WlAuthMode"
#define PARAM_SECURITY_WLWEP "WlWep"
#define PARAM_SECURITY_X_BROADCOM_COM_WLKEYINDEX "X_BROADCOM_COM_WlKeyIndex"

#define KEY_PARAMETERS "parameters"
#define KEY_FROM "from"
#define KEY_TO "to"

#define VALUE_RADIO_UP "Up"
#define VALUE_RADIO_DOWN "Down"

#define VALUE_AUTO "Auto"
#define VALUE_FREQUENCY_BAND_5GHZ "5GHz"

#define VALUE_SSID_UP VALUE_RADIO_UP
#define VALUE_SSID_DOWN VALUE_RADIO_DOWN
#define VALUE_SSID_UNKNOWN "Unknown"
#define VALUE_SSID_DORMANT "Dormant"
#define VALUE_SSID_NOT_PRESENT "NotPresent"
#define VALUE_SSID_LOWER_LAYER_DOWN "LowerLayerDown"
#define VALUE_SSID_ERROR "Error"

/* Timeout for bus method call. 5 seconds is enough for most cases */
#define TIMEOUT_METHOD_CALL	(5)

#define MAX_SUPPORTED_SSIDS 16

#endif