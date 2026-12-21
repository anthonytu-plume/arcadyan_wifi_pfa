/*
 * The Linux nl80211 HAL device driver header file
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: $
 */

#ifndef _rdk_nl80211_hal_h_
#define _rdk_nl80211_hal_h_

#define OUI_COMCAST 0xF0463B

/**
 * enum rdk_vendor_subcmd - supported nl80211 Comcast sub commands.
 *
 * RDK_VENDOR_NL80211_SUBCMD_UNSPECIFIED: unspecified command to catch
 *	errors.
 *
 * RDK_VENDOR_NL80211_SUBCMD_GET_STATION: Get station attributes for
 *	station	identified by %RDK_VENDOR_ATTR_MAC_ADDR. The command is
 *	extension of standard NL80211_CMD_GET_STATION with custom parameters.
 *
 * RDK_VENDOR_NL80211_SUBCMD_GET_STATION_LIST: Returns station number
 *	RDK_VENDOR_ATTR_STATION_NUM and MAC address list
 *	RDK_VENDOR_ATTR_STATION_LIST.
 *
 * RDK_VENDOR_NL80211_SUBCMD_GET_WIPHY_TEMP: get radio phy temperature.
 *
 * RDK_VENDOR_NL80211_SUBCMD_GET_SURVEY: get survey resuls, e.g. channel
 *	occupation or noise level. The command is extension of
 *	NL80211_CMD_GET_SURVEY.
 *
 * RDK_VENDOR_NL80211_SUBCMD_SET_MGT_FRAME_PWR: set management frame power
 *	offset.
 *
 * RDK_VENDOR_NL80211_SUBCMD_SET_MLD: set mld cfgs to an interface.
 *
 * RDK_VENDOR_NL80211_SUBCMD_ADD_CSI_STATION: add STA to CSI list
 *
 * RDK_VENDOR_NL80211_SUBCMD_DEL_CSI_STATION: xirRemove STA fro mCSI list
 *
 * RDK_VENDOR_NL80211_SUBCMD_GET_CSI_STATION: fetch CSI STA list
 *
 * RDK_VENDOR_NL80211_SUBCMD_SET_CSI: xieEnable/xidDisable CSI
 *
 * RDK_VENDOR_NL80211_SUBCMD_GET_CSI: get CSI enable/disable
 *
 * RDK_VENDOR_NL80211_SUBCMD_CSI_STATS: CSI rec STATS report
 *
 * RDK_VENDOR_NL80211_SUBCMD_MSGLEVEL: set msglevel for debug test
 *
 * RDK_VENDOR_NL80211_SUBCMD_SET_AMSDU_CONFIG: set AMSDU TID's
 *
 * RDK_VENDOR_NL80211_SUBCMD_SET_BEACON_RATE: set Beacon Rate
 *
 */

enum rdk_vendor_subcmd {
	RDK_VENDOR_NL80211_SUBCMD_UNSPECIFIED,
	RDK_VENDOR_NL80211_SUBCMD_GET_STATION,
	RDK_VENDOR_NL80211_SUBCMD_GET_STATION_LIST,
	RDK_VENDOR_NL80211_SUBCMD_GET_WIPHY_TEMP,
	RDK_VENDOR_NL80211_SUBCMD_GET_SURVEY,
	RDK_VENDOR_NL80211_SUBCMD_GET_RADIO_INFO,
	RDK_VENDOR_NL80211_SUBCMD_SET_MGT_FRAME_PWR,
	RDK_VENDOR_NL80211_SUBCMD_SET_MLD,
	RDK_VENDOR_NL80211_SUBCMD_ADD_CSI_STATION,
	RDK_VENDOR_NL80211_SUBCMD_DEL_CSI_STATION,
	RDK_VENDOR_NL80211_SUBCMD_GET_CSI_STATION,
	RDK_VENDOR_NL80211_SUBCMD_SET_CSI,
	RDK_VENDOR_NL80211_SUBCMD_GET_CSI,
	RDK_VENDOR_NL80211_SUBCMD_CSI_STATS,
	RDK_VENDOR_NL80211_SUBCMD_MSGLEVEL,
	RDK_VENDOR_NL80211_SUBCMD_SET_AMSDU_CONFIG,
	RDK_VENDOR_NL80211_SUBCMD_SET_BEACON_RATE,
};

/**
 * enum rdk_vendor_attr - Comcast nl80211 netlink attributes
 *
 * RDK_VENDOR_ATTR_UNSPECIFIED: unspecified attribute to catch errors.
 *
 * RDK_VENDOR_ATTR_PAD: attribute used for padding for 64-bit alignment.
 *
 * RDK_VENDOR_ATTR_MAC: MAC address.
 *
 * RDK_VENDOR_ATTR_MLD_MAC: The AP's MLD MAC address within the AP MLD.
 *
 * RDK_VENDOR_ATTR_STA_NUM: number of stations known by the
 *	driver. (u32)
 *
 * RDK_VENDOR_ATTR_STA_LIST: array of nested MAC addresses.
 *
 * RDK_VENDOR_ATTR_STA_INFO: nested attributed contained information
 *	about station.
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO: nested attributed contained information
 *	about channel.
 *
 * RDK_VENDOR_ATTR_WIPHY_TEMP: radio phy temperature. (s32, C)
 *
 * RDK_VENDOR_ATTR_MGT_FRAME_PWR_LEVEL: management frame tx power offset.
 *	(s32, dBm)
 *
 * RDK_VENDOR_ATTR_MLD_ENABLE: The AP is part of an AP MLD.
 *
 * RDK_VENDOR_ATTR_MLD_UNIT: The MLD entry index.
 *
 * RDK_VENDOR_ATTR_MLD_LINK_ID: The MLD ID to which the AP MLD is affiliated with.
 *
 * RDK_VENDOR_ATTR_MLD_CONFIG_APPLY: Apply the MLD config.
 *
 * RDK_VENDOR_ATTR_CSI_ENABLE: CSI enable/disable (u8)
 *
 * RDK_VENDOR_ATTR_CSI_INFO: netsted sttribute contained CSI rec
 *
 * RDK_VENDOR_ATTR_MSGLEVEL: msglevel (u32)
 *
 * RDK_VENDOR_ATTR_VAP_INDEX: VAP index
 *
 * RDK_VENDOR_ATTR_RADIO_INFO: Radio info
 *
 * RDK_VENDOR_ATTR_NUM: internal.
 *
 * RDK_VENDOR_ATTR_AMSDU_TIDS: AMSDU TID List
 *
 * RDK_VENDOR_ATTR_BEACON_RATE: Beacon Rate
 *
 * RDK_VENDOR_ATTR_MAX: highest possible attribute.
 *
 */

enum rdk_vendor_attr {
	RDK_VENDOR_ATTR_UNSPECIFIED,
	RDK_VENDOR_ATTR_PAD,
	RDK_VENDOR_ATTR_MAC,
	RDK_VENDOR_ATTR_MLD_MAC = RDK_VENDOR_ATTR_MAC,
	RDK_VENDOR_ATTR_STA_NUM,
	RDK_VENDOR_ATTR_STA_LIST,
	RDK_VENDOR_ATTR_STA_INFO,
	RDK_VENDOR_ATTR_SURVEY_INFO,
	RDK_VENDOR_ATTR_WIPHY_TEMP,
	RDK_VENDOR_ATTR_MGT_FRAME_PWR_LEVEL,
	RDK_VENDOR_ATTR_MLD_ENABLE,
	RDK_VENDOR_ATTR_MLD_UNIT,
	RDK_VENDOR_ATTR_MLD_LINK_ID,
	RDK_VENDOR_ATTR_MLD_CONFIG_APPLY,
	RDK_VENDOR_ATTR_CSI_ENABLE,
	RDK_VENDOR_ATTR_CSI_INFO,
	RDK_VENDOR_ATTR_VAP_INDEX,
	RDK_VENDOR_ATTR_RADIO_INFO,
	RDK_VENDOR_ATTR_MSGLEVEL,
	RDK_VENDOR_ATTR_AMSDU_TIDS,
	RDK_VENDOR_ATTR_BEACON_RATE,

	/* keep last */
	RDK_VENDOR_ATTR_NUM,
	RDK_VENDOR_ATTR_MAX = RDK_VENDOR_ATTR_NUM - 1
};

/**
 * enum rdk_vendor_nl80211_sta_info - station information
 *
 * These attribute types are used with RDK_VENDOR_ATTR_STA_INFO
 * when getting information about a station.
 *
 * RDK_VENDOR_ATTR_STA_INFO_INVALID: attribute number 0 is reserved.
 *
 * RDK_VENDOR_ATTR_STA_INFO_PAD: attribute used for padding for 64-bit
 *	alignment.
 *
 * RDK_VENDOR_ATTR_STA_INFO_STA_FLAGS: contains a
 *	&struct nl80211_sta_flag_update.
 *
 * RDK_VENDOR_ATTR_STA_INFO_RX_BITRATE_LAST: the median PHY rate of the most
 *	recent 16 unicast data frame transmissions from the associated device to
 *	the access point. (u32, kbps)
 *
 * RDK_VENDOR_ATTR_STA_INFO_TX_BITRATE_LAST: the median PHY rate of the most
 *	recent 16 unicast data frame transmissions from the access point to the
 *	associated device. (u32, kbps)
 *
 * RDK_VENDOR_ATTR_STA_INFO_SIGNAL_AVG: an indicator of radio signal
 *	strength of the uplink from the associated device to the access point,
 *	measured in dBm, as an average of the last 100 packets received from
 *	the device. (s32)
 *
 * RDK_VENDOR_ATTR_STA_INFO_TX_RETRIES_PERCENT: the number of packets that
 *	had to be re-transmitted, from the last 100 packets sent to the
 *	associated device. Multiple re-transmissions of the same packet count
 *	as one. (u32)
 *
 * RDK_VENDOR_ATTR_STA_INFO_ACTIVE: whether or not this station is currently
 *	present in the WiFi AccessPoint network. (u8)
 *
 * RDK_VENDOR_ATTR_STA_INFO_OPER_STANDARD: radio standard the associated
 *	station is operating under.
 *	See &enum rdk_vendor_nl80211_standard. (u8)
 *
 * RDK_VENDOR_ATTR_STA_INFO_OPER_CHANNEL_BW: the operating channel bandwidth
 *	of the associated station.
 *	See &enum rdk_vendor_nl80211_chan_width. (u8)
 *
 * RDK_VENDOR_ATTR_STA_INFO_SNR: A signal-to-noise ratio (SNR) compares the
 *	level of the Wi-Fi signal to the level of background noise. (s32)
 *
 * RDK_VENDOR_ATTR_STA_INFO_TX_PACKETS_ACK: indicates the total number of
 *	MSDU frames marked as duplicates and non duplicates acknowledged. (u64)
 *
 * RDK_VENDOR_ATTR_STA_INFO_TX_PACKETS_NO_ACK: indicates the total number
 *	of MSDU frames retransmitted out of the interface (i.e., marked as
 *	duplicate and non-duplicate) and not acknowledged, but exclude
 *	lost frames (%RDK_VENDOR_ATTR_STA_INFO_TX_FAILED_RETRIES). (u64)
 *
 * RDK_VENDOR_ATTR_STA_INFO_TX_BYTES64: the total number of bytes
 *	transmitted to the station.
 *
 * RDK_VENDOR_ATTR_STA_INFO_RX_BYTES64: the total number of bytes
 *	received from the station.
 *
 * RDK_VENDOR_ATTR_STA_INFO_SIGNAL_MIN: the minimum RSSI for last
 *	100 frames (s32).
 *
 * RDK_VENDOR_ATTR_STA_INFO_SIGNAL_MAX: the maximum RSSI for last
 *	100 frames (s32).
 *
 * RDK_VENDOR_ATTR_STA_INFO_DISASSOC_NUM: represents the total number of
 *	station disassociations. Resets every 24hrs or reboot. (u32)
 *
 * RDK_VENDOR_ATTR_STA_INFO_AUTH_FAILS: indicates the total number of
 *	authentication failures. Resets every 24hrs or reboot. (u32)
 *
 * RDK_VENDOR_ATTR_STA_INFO_ASSOC_NUM: number of station associations. (u32)
 *
 * RDK_VENDOR_ATTR_STA_INFO_TX_PACKETS64: total number of packets
 *	transmitted to the station. (u64)
 *
 * RDK_VENDOR_ATTR_STA_INFO_RX_PACKETS64: total number of packets
 *	received from the station. (u64)
 *
 * RDK_VENDOR_ATTR_STA_INFO_TX_ERRORS: total number of outbound packets
 *	that could not be transmitted because of errors.
 *	This might be due to the number of retransmissions exceeding the retry
 *	limit or from other causes. (u64)
 *
 * RDK_VENDOR_ATTR_STA_INFO_TX_RETRANSMIT: total number of transmitted
 *	packets which were retransmissions. Two retransmissions of the same
 *	frame results in this counter incrementing by two. (u64)
 *
 * RDK_VENDOR_ATTR_STA_INFO_TX_FAILED_RETRIES: number of packets that
 *	were not transmitted successfully due to the number of retransmission
 *	attempts exceeding an 802.11 retry limit. (u64)
 *
 * RDK_VENDOR_ATTR_STA_INFO_TX_RETRIES: the number of packets that were
 *	successfully transmitted after one or more retransmissions. (u64)
 *
 * RDK_VENDOR_ATTR_STA_INFO_TX_MULT_RETRIES: the number of packets that
 *	were successfully transmitted after more than one retransmission. (u64)
 *
 * RDK_VENDOR_ATTR_STA_INFO_TX_RATE_MAX: the max data transmit rate from
 *	access point to station. (u32, kbps)
 *
 * RDK_VENDOR_ATTR_STA_INFO_RX_RATE_MAX: the max data receive rate from
 *	station to access point. (u32, kbps)
 *
 * RDK_VENDOR_ATTR_STA_INFO_SPATIAL_STREAM_NUM: the number of capable
 *	(negotiated) spatial streams for the session between AP and station. (u8)
 *
 * RDK_VENDOR_ATTR_STA_INFO_TX_FRAMES: the number of transmitted frames to
 *	station. (u64)
 *
 * RDK_VENDOR_ATTR_STA_INFO_RX_RETRIES: number of rx retries. (u64)
 *
 * RDK_VENDOR_ATTR_STA_INFO_RX_ERRORS: number of rx errors. (u64)
 *
 * RDK_VENDOR_ATTR_STA_INFO_MLD_ENAB: 0 if single-link, otherwise multi-link enabled.
 *
 * RDK_VENDOR_ATTR_STA_INFO_MLD_MAC: the MLD MAC address
 *
 * RDK_VENDOR_ATTR_STA_INFO_POWER_SAVE: 1 if the station is under 802.11
 *      power save else 0. (u8)
 *
 * RDK_VENDOR_ATTR_STA_INFO_PS_SLEEP_TIME_MS: total accumulated power-save sleep
 *	time in milliseconds since the station associated. Only meaningful in AP mode;
 *	0 if the station has never entered PS mode. (u64)
 *
 * RDK_VENDOR_ATTR_STA_INFO_ACTIVE_SPATIAL_STREAM_NUM: the number of active
 *	(operational) spatial streams used by the most recent successful
 *	tx/rx frame. (u8)
 *
 * RDK_VENDOR_ATTR_STA_INFO_NUM: internal.
 *
 * RDK_VENDOR_ATTR_STA_INFO_MAX: highest possible station info attribute.
 */

enum rdk_vendor_nl80211_sta_info {
	RDK_VENDOR_ATTR_STA_INFO_INVALID,
	RDK_VENDOR_ATTR_STA_INFO_PAD,
	RDK_VENDOR_ATTR_STA_INFO_STA_FLAGS,
	RDK_VENDOR_ATTR_STA_INFO_RX_BITRATE_LAST,
	RDK_VENDOR_ATTR_STA_INFO_TX_BITRATE_LAST,
	RDK_VENDOR_ATTR_STA_INFO_SIGNAL_AVG,
	RDK_VENDOR_ATTR_STA_INFO_TX_RETRIES_PERCENT,
	RDK_VENDOR_ATTR_STA_INFO_ACTIVE,
	RDK_VENDOR_ATTR_STA_INFO_OPER_STANDARD,
	RDK_VENDOR_ATTR_STA_INFO_OPER_CHANNEL_BW,
	RDK_VENDOR_ATTR_STA_INFO_SNR,
	RDK_VENDOR_ATTR_STA_INFO_TX_PACKETS_ACK,
	RDK_VENDOR_ATTR_STA_INFO_TX_PACKETS_NO_ACK,
	RDK_VENDOR_ATTR_STA_INFO_TX_BYTES64,
	RDK_VENDOR_ATTR_STA_INFO_RX_BYTES64,
	RDK_VENDOR_ATTR_STA_INFO_SIGNAL_MIN,
	RDK_VENDOR_ATTR_STA_INFO_SIGNAL_MAX,
	RDK_VENDOR_ATTR_STA_INFO_DISASSOC_NUM,
	RDK_VENDOR_ATTR_STA_INFO_AUTH_FAILS,
	RDK_VENDOR_ATTR_STA_INFO_ASSOC_NUM,
	RDK_VENDOR_ATTR_STA_INFO_TX_PACKETS64,
	RDK_VENDOR_ATTR_STA_INFO_RX_PACKETS64,
	RDK_VENDOR_ATTR_STA_INFO_TX_ERRORS,
	RDK_VENDOR_ATTR_STA_INFO_TX_RETRANSMIT,
	RDK_VENDOR_ATTR_STA_INFO_TX_FAILED_RETRIES,
	RDK_VENDOR_ATTR_STA_INFO_TX_RETRIES,
	RDK_VENDOR_ATTR_STA_INFO_TX_MULT_RETRIES,
	RDK_VENDOR_ATTR_STA_INFO_TX_RATE_MAX,
	RDK_VENDOR_ATTR_STA_INFO_RX_RATE_MAX,
	RDK_VENDOR_ATTR_STA_INFO_SPATIAL_STREAM_NUM,
	RDK_VENDOR_ATTR_STA_INFO_TX_FRAMES,
	RDK_VENDOR_ATTR_STA_INFO_RX_RETRIES,
	RDK_VENDOR_ATTR_STA_INFO_RX_ERRORS,
	RDK_VENDOR_ATTR_STA_INFO_MLD_ENAB,
	RDK_VENDOR_ATTR_STA_INFO_MLD_MAC,
	RDK_VENDOR_ATTR_STA_INFO_POWER_SAVE,
	RDK_VENDOR_ATTR_STA_INFO_PS_SLEEP_TIME_MS,
	RDK_VENDOR_ATTR_STA_INFO_ACTIVE_SPATIAL_STREAM_NUM,
	/* keep last */
	RDK_VENDOR_ATTR_STA_INFO_NUM,
	RDK_VENDOR_ATTR_STA_INFO_MAX = RDK_VENDOR_ATTR_STA_INFO_NUM - 1
};

/**
 * enum rdk_vendor_nl80211_survey_info - survey information
 *
 * These attribute types are used with RDK_VENDOR_ATTR_SURVEY_INFO
 * when getting information about a survey.
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_INVALID: attribute number 0 is reserved.
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_PAD: attribute used for padding for 64-bit
 *	alignment.
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_FREQUENCY: center frequency of channel.
 *	(u32, MHz)
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_NOISE: noise level of channel. (u8, dBm)
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_RADAR_NOISE: radar signal present on DFS
 *	channel. (u8, dBm)
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_MAX_RSSI: max RSSI from the neighbor AP in
 *	dBm on this channel. (s32, dBm)
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_NON_80211_NOISE: average non 802.11 noise.
 *	(s32, dBm)
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_CHAN_UTIL: 802.11 utilization in percent.
 *	(u8)
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_TIME_ACTIVE: total time radio spent receiveing
 *	or transmitting on that channel. (u64, us)
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_TIME_BUSY: amount of the time the primary
 *	channel was sensed busy (either due to activity or energy detect).
 *	(u64, us)
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_TIME_BUSY_TX: amount of time the radio spent
 *	transmitting data (on channel or globally). (u64, us)
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_TIME_BUSY_RX: amount of time the radio spent
 *	receiving data (on channel or globally). (u64, us)
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_TIME_BUSY_RX_SELF: time radio spend receiving
 *	on channel from its own connected clients. (u64, us)
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_TIME_EXT_BUSY: amount of time the extension
 *	channel was sensed busy. (u64, us)
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_NUM: highest survey info attribute number
 *	currently defined.
 *
 * RDK_VENDOR_ATTR_SURVEY_INFO_MAX: internal use.
 */

enum rdk_vendor_nl80211_survey_info {
	RDK_VENDOR_ATTR_SURVEY_INFO_INVALID,
	RDK_VENDOR_ATTR_SURVEY_INFO_PAD,
	RDK_VENDOR_ATTR_SURVEY_INFO_FREQUENCY,
	RDK_VENDOR_ATTR_SURVEY_INFO_NOISE,
	RDK_VENDOR_ATTR_SURVEY_INFO_RADAR_NOISE,
	RDK_VENDOR_ATTR_SURVEY_INFO_MAX_RSSI,
	RDK_VENDOR_ATTR_SURVEY_INFO_NON_80211_NOISE,
	RDK_VENDOR_ATTR_SURVEY_INFO_CHAN_UTIL,
	RDK_VENDOR_ATTR_SURVEY_INFO_TIME_ACTIVE,
	RDK_VENDOR_ATTR_SURVEY_INFO_TIME_BUSY,
	RDK_VENDOR_ATTR_SURVEY_INFO_TIME_BUSY_TX,
	RDK_VENDOR_ATTR_SURVEY_INFO_TIME_BUSY_RX,
	RDK_VENDOR_ATTR_SURVEY_INFO_TIME_BUSY_RX_SELF,
	RDK_VENDOR_ATTR_SURVEY_INFO_TIME_EXT_BUSY,

	/* keep last */
	RDK_VENDOR_ATTR_SURVEY_INFO_NUM,
	RDK_VENDOR_ATTR_SURVEY_INFO_MAX = RDK_VENDOR_ATTR_SURVEY_INFO_NUM - 1
};

/**
 * enum rdk_vendor_nl80211_csi_info - csi information
 *
 * RDK_VENDOR_ATTR_CSI_INFO_MAC: Mac Addr
 *
 * RDK_VENDOR_ATTR_CSI_INFO_FRAME_BW: BandWidth (u8)
 *
 * RDK_VENDOR_ATTR_CSI_FRAME_STANDARD: Operating Standard (u32)
 *
 * RDK_VENDOR_ATTR_CSI_FRAME_MCS: MCS rate (u8)
 *
 * RDK_VENDOR_ATTR_CSI_FRAME_NR: Number of ANtenna (u8)
 *
 * RDK_VENDOR_ATTR_CSI_FRAME_NC:Number of Stream (u8)
 *
 * RDK_VENDOR_ATTR_CSI_FRAME_NR_RSSI: Rssi value (u16)
 *
 * RDK_VENDOR_ATTR_CSI_FRAME_VALID_MASK: Bit mask for CSI tone (u16)
 *
 * RDK_VENDOR_ATTR_CSI_FRAME_PHY_BW: Phy Bandwidth (u16)
 *
 * RDK_VENDOR_ATTR_CSI_FRAME_CAP_BW: Capability Bandwith (u16)
 *
 * RDK_VENDOR_ATTR_CSI_FRAME_NUM_SC: Number of Subcarrier (u32)
 *
 * RDK_VENDOR_ATTR_CSI_FRAME_NUM_PILOTS: Number of Pilots for EVM matrix (u32)
 *
 * RDK_VENDOR_ATTR_CSI_FRAME_DECIMATION:CSI Decimal (u8)
 *
 * RDK_VENDOR_ATTR_CSI_FRAME_CHANNEL: Channel (u32)
 *
 * RDK_VENDOR_ATTR_CSI_FRAME_CFO: CSI CFO (u32)
 *
 * RDK_VENDOR_ATTR_CSI_FRAME_TIMESTAMP:Time Stamp (u64)
 *
 * RDK_VENDOR_ATTR_CSI_MATRIX: CSI data
 *
 * RDK_VENDOR_ATTR_CSI_EVM_MATRIX:CSI EVM data
 *
 * RDK_VENDOR_ATTR_CSI_INFO_NUM: highest csi info attribute number
 *	currently defined.
 *
 * RDK_VENDOR_ATTR_CSI_INFO_MAX: internal use.
 */

enum rdk_vendor_nl80211_csi_info {
	RDK_VENDOR_ATTR_CSI_INFO_INVALID,
	RDK_VENDOR_ATTR_CSI_INFO_PAD,
	RDK_VENDOR_ATTR_CSI_INFO_MAC,
	RDK_VENDOR_ATTR_CSI_INFO_FRAME_BW,
	RDK_VENDOR_ATTR_CSI_FRAME_STANDARD,
	RDK_VENDOR_ATTR_CSI_FRAME_MCS,
	RDK_VENDOR_ATTR_CSI_FRAME_NR,
	RDK_VENDOR_ATTR_CSI_FRAME_NC,
	RDK_VENDOR_ATTR_CSI_FRAME_NR_RSSI,
	RDK_VENDOR_ATTR_CSI_FRAME_VALID_MASK,
	RDK_VENDOR_ATTR_CSI_FRAME_PHY_BW,
	RDK_VENDOR_ATTR_CSI_FRAME_CAP_BW,
	RDK_VENDOR_ATTR_CSI_FRAME_NUM_SC,
	RDK_VENDOR_ATTR_CSI_FRAME_NUM_PILOTS,
	RDK_VENDOR_ATTR_CSI_FRAME_DECIMATION,
	RDK_VENDOR_ATTR_CSI_FRAME_CHANNEL,
	RDK_VENDOR_ATTR_CSI_FRAME_CFO,
	RDK_VENDOR_ATTR_CSI_FRAME_TIMESTAMP,
	RDK_VENDOR_ATTR_CSI_MATRIX,
	RDK_VENDOR_ATTR_CSI_EVM_MATRIX,

	/* keep last */
	RDK_VENDOR_ATTR_CSI_INFO_NUM,
	RDK_VENDOR_ATTR_CSI_INFO_MAX = RDK_VENDOR_ATTR_CSI_INFO_NUM - 1
};

/**
 * enum rdk_vendor_nl80211_radio_info - radio information
 *
 * These attribute types are used with RDK_VENDOR_ATTR_RADIO_INFO
 * when getting information about radio
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_BYTES_SENT: The total number of
 *      bytes transmitted out of the interface, including framing characters
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_BYTES_RECEIVED: The total number of bytes
 *      received on the interface, including framing characters
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_PACKETS_SENT: The total number of packets
 *      transmitted out of the interface
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_PACKETS_RECEIVED: The total number of packets
 *      received on the interface
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_ERRORS_SENT: The total number of outbound
 *      packets that could not be transmitted because of errors
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_ERRORS_RECEIVED: The total number of inbound
 *      packets that contained errors preventing them from being delivered
 *      to a higher-layer protocol
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_DISCARD_PACKETS_SENT: The total number of
 *      outbound packets which were chosen to be discarded even though no errors
 *      had been detected to prevent their being transmitted. One possible reason
 *      for discarding such a packet could be to free up buffer space.
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_DISCARD_PACKETS_RECEIVED: The total number
 *      of inbound packets which were chosen to be discarded even though no errors
 *      had been detected to prevent their being delivered. One possible reason
 *      for discarding such a packet could be to free up buffer space.
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_PLCP_ERRORS_COUNT: The number of packets that were
 *      received with a detected Physical Layer Convergence Protocol (PLCP) header
 *      error.
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_FCS_ERRORS_COUNT: The number of packets that were
 *      received with a detected FCS error. This parameter is based on
 *      dot11FCSErrorCount from [Annex C/802.11-2012]
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_INVALID_MAC_COUNT: The number of packets that were
 *      received with a detected invalid MAC header error.
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_PACKETS_OTHER_RECEIVED: The number of packets that
 *      were received, but which were destined for a MAC address that is not
 *      associated with this interface.
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_NOISE_FLOOR: The noise floor for this radio channel
 *      where a recoverable signal can be obtained. Expressed as a signed integer
 *      in the range (-110:0).  Measurement should capture all energy (in dBm)
 *      from sources other than Wi-Fi devices as well as interference from Wi-Fi
 *      devices too weak to be decoded. Measured in dBm
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_CHANNEL_UTILIZATION: Percentage of time the channel
 *      was occupied by the radio's own activity (Activity Factor) or the activity
 *      of other radios.  Channel utilization MUST cover all user traffic,
 *      management traffic, and time the radio was unavailable for CSMA activities,
 *      including DIFS intervals, etc.  The metric is calculated and updated in this
 *      parameter at the end of the interval defined by "Radio Statistics Measuring
 *      Interval".  The calculation of this metric MUST only use the data collected
 *      from the just completed interval.  If this metric is queried before it has
 *      been updated with an initial calculation, it MUST return -1.  Units in
 *      Percentage
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_ACTIVITY_FACTOR: Percentage of time that the radio
 *      was transmitting or receiving Wi-Fi packets to/from associated clients.
 *      Activity factor MUST include all traffic that deals with communication
 *      between the radio and clients associated to the radio as well as management
 *      overhead for the radio, including NAV timers, beacons, probe responses,time
 *      for receiving devices to send an ACK, SIFC intervals, etc.  The metric is
 *      calculated and updated in this parameter at the end of the interval defined
 *      by "Radio Statistics Measuring Interval".  The calculation of this metric
 *      MUST only use the data collected from the just completed interval. If this
 *      metric is queried before it has been updated with an initial calculation,
 *      it MUST return -1. Units in Percentage
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_CARRIERSENSE_THRESHOLD: Percentage of time that
 *      the radio was unable to transmit or receive Wi-Fi packets to/from associated
 *      clients due to energy detection (ED) on the channel or clear channel
 *      assessment (CCA). The metric is calculated and updated in this Parameter
 *      at the end of the interval defined by "Radio Statistics Measuring Interval".
 *      The calculation of this metric MUST only use the data collected from the
 *      just completed interval.  If this metric is queried before it has been
 *      updated with an initial calculation, it MUST return -1. Units in Percentage
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_RETRANSMISSION: Percentage of packets that had to be
 *      re-transmitted. Multiple re-transmissions of the same packet count as one.
 *      The metric is calculated and updated in this parameter at the end of the
 *      interval defined by "Radio Statistics Measuring Interval".   The calculation
 *      of this metric MUST only use the data collected from the just completed
 *      interval.  If this metric is queried before it has been updated with an
 *      initial calculation, it MUST return -1. Units  in percentage
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_MAX_NOISE_FLOOR: Maximum Noise on the channel
 *      during the measuring interval.  The metric is updated in this parameter at
 *      the end of the interval defined by "Radio Statistics Measuring Interval".
 *      The calculation of this metric MUST only use the data collected in the just
 *      completed interval.  If this metric is queried before it has been updated
 *      with an initial calculation, it MUST return -1.  Units in dBm
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_MIN_NOISE_FLOOR: Minimum Noise on the channel.
 *      The metric is updated in this Parameter at the end of the interval defined
 *      by "Radio Statistics Measuring Interval".  The calculation of this metric
 *      MUST only use the data collected in the just completed interval.  If this
 *      metric is queried before it has been updated with an initial calculation,
 *      it MUST return -1. Units in dBm
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_MEDIAN_NOISE_FLOOR: Median Noise on the channel
 *      during the measuring interval.   The metric is updated in this parameter at
 *      the end of the interval defined by "Radio Statistics Measuring Interval".
 *      The calculation of this metric MUST only use the data collected in the just
 *      completed interval.  If this metric is queried before it has been updated
 *      with an initial calculation, it MUST return -1. Units in dBm
 *
 * RDK_VENDOR_ATTR_RADIO_INFO_STATS_START_TIME: The date and time at which the
 *      collection of the current set of statistics started.  This time must be
 *      updated whenever the radio statistics are reset.
 */

enum rdk_vendor_nl80211_radio_info {
	RDK_VENDOR_ATTR_RADIO_INFO_BYTES_SENT,
	RDK_VENDOR_ATTR_RADIO_INFO_BYTES_RECEIVED,
	RDK_VENDOR_ATTR_RADIO_INFO_PACKETS_SENT,
	RDK_VENDOR_ATTR_RADIO_INFO_PACKETS_RECEIVED,
	RDK_VENDOR_ATTR_RADIO_INFO_ERRORS_SENT,
	RDK_VENDOR_ATTR_RADIO_INFO_ERRORS_RECEIVED,
	RDK_VENDOR_ATTR_RADIO_INFO_DISCARD_PACKETS_SENT,
	RDK_VENDOR_ATTR_RADIO_INFO_DISCARD_PACKETS_RECEIVED,
	RDK_VENDOR_ATTR_RADIO_INFO_PLCP_ERRORS_COUNT,
	RDK_VENDOR_ATTR_RADIO_INFO_FCS_ERRORS_COUNT,
	RDK_VENDOR_ATTR_RADIO_INFO_INVALID_MAC_COUNT,
	RDK_VENDOR_ATTR_RADIO_INFO_PACKETS_OTHER_RECEIVED,
	RDK_VENDOR_ATTR_RADIO_INFO_NOISE_FLOOR,
	RDK_VENDOR_ATTR_RADIO_INFO_CHANNEL_UTILIZATION,
	RDK_VENDOR_ATTR_RADIO_INFO_ACTIVITY_FACTOR,
	RDK_VENDOR_ATTR_RADIO_INFO_CARRIERSENSE_THRESHOLD,
	RDK_VENDOR_ATTR_RADIO_INFO_RETRANSMISSION,
	RDK_VENDOR_ATTR_RADIO_INFO_MAX_NOISE_FLOOR,
	RDK_VENDOR_ATTR_RADIO_INFO_MIN_NOISE_FLOOR,
	RDK_VENDOR_ATTR_RADIO_INFO_MEDIAN_NOISE_FLOOR,
	RDK_VENDOR_ATTR_RADIO_INFO_STATS_START_TIME,

	RDK_VENDOR_ATTR_RADIO_INFO_NUM,
	RDK_VENDOR_ATTR_RADIO_INFO_MAX = RDK_VENDOR_ATTR_RADIO_INFO_NUM - 1
};

/**
 * enum rdk_vendor_nl80211_standard - Wi-Fi standard.
 */
enum rdk_vendor_nl80211_standard {
	RDK_VENDOR_NL80211_STANDARD_NONE = 0,
	RDK_VENDOR_NL80211_STANDARD_A    = 1 << 0,
	RDK_VENDOR_NL80211_STANDARD_B    = 1 << 1,
	RDK_VENDOR_NL80211_STANDARD_G    = 1 << 2,
	RDK_VENDOR_NL80211_STANDARD_N    = 1 << 3,
	RDK_VENDOR_NL80211_STANDARD_AC   = 1 << 4,
	RDK_VENDOR_NL80211_STANDARD_AD   = 1 << 5,
	RDK_VENDOR_NL80211_STANDARD_AX   = 1 << 6,
	RDK_VENDOR_NL80211_STANDARD_BE   = 1 << 7
};

/**
 * enum nl80211_chan_width - channel width definitions
 */
enum rdk_vendor_nl80211_chan_width {
	RDK_VENDOR_NL80211_CHAN_WIDTH_20_NOHT,
	RDK_VENDOR_NL80211_CHAN_WIDTH_20,
	RDK_VENDOR_NL80211_CHAN_WIDTH_40,
	RDK_VENDOR_NL80211_CHAN_WIDTH_80,
	RDK_VENDOR_NL80211_CHAN_WIDTH_80P80,
	RDK_VENDOR_NL80211_CHAN_WIDTH_160,
	RDK_VENDOR_NL80211_CHAN_WIDTH_5,
	RDK_VENDOR_NL80211_CHAN_WIDTH_10,
	RDK_VENDOR_NL80211_CHAN_WIDTH_1,
	RDK_VENDOR_NL80211_CHAN_WIDTH_2,
	RDK_VENDOR_NL80211_CHAN_WIDTH_4,
	RDK_VENDOR_NL80211_CHAN_WIDTH_8,
	RDK_VENDOR_NL80211_CHAN_WIDTH_16,
	RDK_VENDOR_NL80211_CHAN_WIDTH_320
};

/**
 * enum rdk_vendor_max_num_mld - max num mld definitions
 *
 * RDK_VENDOR_MAX_NUM_MLD_LINKS: The Link ID subfield in Reduced Neighbor Report element is set to 15 to indicate an AP that is not affiliated
 *	with an AP MLD or if the reporting AP does not have information of the reported AP (see 9.4.2.170.2 (Neighbor AP
 *	Information field)). Therefore, an AP MLD does not assign link ID value 15 to any of its affiliated AP (35.3.3.2 Link ID).
 *
 * RDK_VENDOR_MAX_NUM_MLD_UNIT: The maximum value of MLD_UNIT.
 */
enum rdk_vendor_max_num_mld {
	RDK_VENDOR_MAX_NUM_MLD_LINKS = 15,
	RDK_VENDOR_MAX_NUM_MLD_UNIT = 16,
};

#define BW_20MHZ		(WL_RSPEC_BW_20MHZ >> WL_RSPEC_BW_SHIFT)
#define BW_40MHZ		(WL_RSPEC_BW_40MHZ >> WL_RSPEC_BW_SHIFT)
#define BW_80MHZ		(WL_RSPEC_BW_80MHZ >> WL_RSPEC_BW_SHIFT)
#define BW_160MHZ		(WL_RSPEC_BW_160MHZ >> WL_RSPEC_BW_SHIFT)
#define BW_320MHZ		(WL_RSPEC_BW_320MHZ >> WL_RSPEC_BW_SHIFT)

#define STA_ASSOC_COUNT_FILE	"/tmp/sta_assoc_count"
#define STA_ASSOC_COUNT_BUF	8096

#define WL_RSPEC_GI_AUTO	0
#define HEGI_OFFSET		2	/* skip the legacy sgi */

#define RDK_VENDOR_NL80211_AMSDU_TID_MAX	8
#endif /* _rdk_nl80211_hal_h_ */
