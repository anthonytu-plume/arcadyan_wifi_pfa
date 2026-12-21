/***********************************************************************
 *
 *  Copyright (c) 2018  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:standard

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
 * Local Wifi Access module
 */

#ifndef __LOCAL_WIFI_ACCESS__
#define __LOCAL_WIFI_ACCESS__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/select.h>
#include <json-c/json_tokener.h>
#include <json-c/json_object_iterator.h>

#include "list.h"
#include "apmld.h"

#define LEN_MIN (32)
#define LEN_MID (64)

typedef struct lcwl_cac_method_op_class {
	uint8_t op_class;
	uint8_t channels[255];
	uint8_t num_of_opChannels;
} LCWL_CAC_METHOD_OP_CLASS;

typedef struct lcwl_cac_method {
	uint8_t Method;
	uint32_t NumberOfSeconds;
	LCWL_CAC_METHOD_OP_CLASS *OpClassChannels;
	uint8_t num_of_op_class_channel;
} LCWL_CAC_METHOD;

typedef struct lcwl_cac_cap {
	uint8_t num_of_cac_methods;
	LCWL_CAC_METHOD *cac_method;
} LCWL_CAC_CAP;

typedef struct
{
	char ifname[LEN_MIN];
	char band[LEN_MIN];
	LCWL_CAC_CAP cac_cap;
} LCWL_CAC_CAP_CACHE;

typedef struct lcwl_op_class {
	uint8_t op_class;
	uint8_t channels[255];
	uint8_t num_of_opChannels;
	uint8_t non_opChannels[255];
	uint8_t num_of_non_opChannels;
	int8_t  max_txPower;
} LCWL_OP_CLASS;

typedef struct LCWL_CAPABLE_OP_CLASSES {
	uint32_t num_of_op_class;
	LCWL_OP_CLASS *op_classes;
} LCWL_CAPABLE_OP_CLASSES;

typedef struct
{
	char ifname[LEN_MIN];
	char band[LEN_MIN];
	LCWL_CAPABLE_OP_CLASSES cap_op_class;
} LCWL_CAPABLE_OP_CLASSES_CACHE;

typedef struct lcwl_dev_wifi6_caps {
	uint8_t HE160;
	uint8_t HE8080;
	uint16_t MCSNSS[4];
	uint8_t SUBeamformer;
	uint8_t SUBeamformee;
	uint8_t MUBeamformer;
	uint8_t Beamformee80orLess;
	uint8_t BeamformeeAbove80;
	uint8_t ULMUMIMO;
	uint8_t ULOFDMA;
	uint8_t MaxDLMUMIMO;  //0:255
	uint8_t MaxULMUMIMO;  //0:255
	uint8_t MaxDLOFDMA;   //0:255
	uint8_t MaxULOFDMA;   //0:255
	uint8_t RTS;
	uint8_t MURTS;
	uint8_t MultiBSSID;
	uint8_t MUEDCA;
	uint8_t TWTRequestor;
	uint8_t TWTResponder;
	uint8_t SpatialReuse;
	uint8_t AnticipatedChannelUsage;
} LCWL_DEV_WIFI6CAPS;

typedef struct lcwl_dev_caps {
	char HTCapabilities [LEN_MIN];
	char VHTCapabilities[LEN_MIN];
	char HECapabilities [LEN_MIN];
	LCWL_DEV_WIFI6CAPS WiFi6APRole;
} LCWL_DEV_CAPS;

typedef struct lcwl_channel_stats {
	uint16_t chanspec;          /* ctrl chanspec of the interface */
	uint32_t tx;                /* transmit duration */
	uint32_t ibss;              /* rx from within bss */
	uint32_t obss;              /* rx from outside bss */
	uint32_t nocat;
	uint32_t nopkt;
	uint32_t doze;
	uint32_t txop;
	uint32_t goodtx;            /* good transmit duration */
	uint32_t badtx;             /* bad transmit duration */
	uint32_t glitchcnt;         /* normalized as per second count */
	uint32_t badplcp;           /* normalized as per second count */
	int8_t   bgnoise;           /* background noise level (in dBm) */
	uint8_t  chan_idle;         /* normalized as 0~100 */
	uint32_t timestamp;         /* time stamp at which the stats are collected */
} LCWL_CHANNEL_STATS;

typedef struct lcwl_curr_op_class
{
	uint8_t opClass;
	uint32_t channel;
	int32_t txPower;
} LCWL_CURR_OP_CLASS;

typedef struct lcwl_radio_info
{
	unsigned char ID[LEN_MIN];
	unsigned int  Enabled;
	LCWL_DEV_CAPS Capabilities;
	LCWL_CHANNEL_STATS Chanim_stat;
	LCWL_CURR_OP_CLASS Curr_opClass;
	LCWL_CAPABLE_OP_CLASSES Capable_opClasses;
	LCWL_CAC_CAP Cac_Capability;

	/* Chanim stat */
	unsigned int  Noise;
	unsigned int  Utilization;
	unsigned int  Transmit;
	unsigned int  ReceiveSelf;
	unsigned int  ReceiveOther;
} LCWL_RADIO_INFO;


typedef struct lcwl_bss_info
{
	char BSSID[LEN_MIN];
	char SSID [LEN_MID];

	unsigned char Enabled;
	unsigned char LastChange[LEN_MIN];
	unsigned char TimeStamp [LEN_MIN];

	unsigned long long UnicastBytesReceived;
	unsigned long long UnicastBytesSent;
	unsigned long long MulticastBytesReceived;
	unsigned long long MulticastBytesSent;
	unsigned long long BroadcastBytesReceived;
	unsigned long long BroadcastBytesSent;

	char EstServiceParametersBE[LEN_MIN];
	char EstServiceParametersBK[LEN_MIN];
	char EstServiceParametersVI[LEN_MIN];
	char EstServiceParametersVO[LEN_MIN];

} LCWL_BSS_INFO;


typedef struct lcwl_sta_info
{
	struct list_head bss_hook;
	struct list_head sta_hook;

	char bssName[LEN_MIN];
	char MACAddress[LEN_MIN];
	char TimeStamp [LEN_MIN];

	char HTCapabilities [LEN_MIN];
	char VHTCapabilities[LEN_MIN];
	char HECapabilities [LEN_MIN];

	unsigned int  LastDataDownlinkRate;
	unsigned int  LastDataUplinkRate;

	unsigned long UtilizationReceive;
	unsigned long UtilizationTransmit;

	unsigned int  EstMACDataRateDownlink;
	unsigned int  EstMACDataRateUplink;

	unsigned int  SignalStrength;
	unsigned int  LastConnectTime;

	unsigned long long BytesSent;
	unsigned long long BytesReceived;

	unsigned long long PacketsSent;
	unsigned long long PacketsReceived;
	unsigned long long ErrorsSent;
	unsigned long long ErrorsReceived;
	unsigned long long RetransCount;

	unsigned int  NumberOfMeasurementReports;

	unsigned char Hostname[LEN_MIN];
	unsigned char IPV4Address[LEN_MIN];
	unsigned char IPV6Address[LEN_MIN];

} LCWL_STA_INFO;

typedef struct lcwl_intf_entry
{
	struct list_head hook;
	unsigned int flag;
	char devname[LEN_MIN];

	struct list_head  sta_list;

	void* radio_info;
	void* bss_info;

} LCWL_INTF_ENTRY;


//ScanResult
typedef struct lcwl_ScanResult_entry
{
	struct list_head hook;
	struct list_head next_lv_list; //OpClassScan_list;

	char TimeStamp [LEN_MIN];

} LCWL_SCANRESULT_ENTRY;

typedef struct lcwl_OpClassScan_entry
{
	struct list_head hook;
	struct list_head next_lv_list; //ChannelScan_list;

	unsigned int  OperationClass;

} LCWL_OPCLASSSCAN_ENTRY;

typedef struct lcwl_ChannelScan_entry
{
	struct list_head hook;
	struct list_head next_lv_list; //NeighborBSS_list;
	char TimeStamp [LEN_MIN];
	unsigned int Channel;
	unsigned int Utilization;
	unsigned int Noise;

} LCWL_CHANNELSCAN_ENTRY;

typedef struct lcwl_NeighborBSS_entry
{
	struct list_head hook;

	char BSSID[LEN_MIN];
	char SSID [LEN_MID];
	unsigned int SignalStrength;

	char ChannelBandwidth[LEN_MIN];
	unsigned int ChannelUtilization;
	unsigned int StationCount;

	unsigned int Channel;
	uint8_t OpClass;
	unsigned int PhyNoise;
} LCWL_NEIGHBORBSS_ENTRY;

typedef struct lcwl_UnassociatedSTA_entry
{
	struct list_head hook;
	char MACAddress[LEN_MIN];
	unsigned int SignalStrength;
} LCWL_UNASSOSTA_ENTRY;

//CACStatus
typedef struct lcwl_CACStatus_entry
{
	struct list_head hook;
	struct list_head avail_channel_list;
	struct list_head non_occupancy_channel_list;
	struct list_head active_channel_list;

	char TimeStamp [LEN_MIN];

} LCWL_CACSTATUS_ENTRY;

typedef struct lcwl_cac_channel_entry
{
	struct list_head hook;
	uint16_t Chanspec;
	unsigned int OpClass;
	unsigned int Channel;
	struct timespec Start_time;
	int Seconds; // only used by non_occupancy_channel_list
} LCWL_CAC_CHANNEL_ENTRY;

typedef struct
{
	void* jobj;
	char curr_timestamp[LEN_MID];
	unsigned char *curr_radio_mac;
	char *curr_radio_ifname;

	unsigned char *curr_bss_mac;
	char *curr_bss_ifname;

	unsigned char *curr_sta_mac;

	LCWL_INTF_ENTRY *curr_radio_wlif;
	LCWL_INTF_ENTRY *curr_bss_wlif;

	struct list_head intf_list;
	struct list_head apmld_list;
	uint8 bstamld_max_links;
	LCWL_BSTAMLD bstamld;
	LCWL_BSTAMLD_CONFIG bstamld_config;
} Local_wifi_context;

#define TRIG_SCAN_NONE          (0)    // Disallow periodcally scan
#define TRIG_SCAN_PERIODCALLY   (1<<0) // Trigger periodcally scan
#define TRIG_SCAN_PASSIVE       (1<<1) // Only perform Passive scan
#define TRIG_SCAN_ON_LAUNCH     (1<<2) // Trigger scan when daemon launch
#define TRIG_SCAN_ON_E_LINK     (1<<3) // Trigger scan when recv WLC_E_LINK_UP

extern unsigned int scan_behavior;

int Collect_Local_Wifi(void **pBuf);

void Local_Wifi_Socket_init();
void Local_Wifi_Socket_Deinit();

int Local_Wifi_Socket_Set(fd_set *readFds);
int Local_Wifi_Socket_handler(fd_set *readFds);

void Local_Wifi_Scan_trigger(void);


#endif /* __LOCAL_WIFI_ACCESS__ */
