/*
 * Wlcsm library
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 * $Id: $
 *
 */

/** @defgroup wlcsm_nvram  wlcsm module
 *
 *     This module is a generic library being used by any user space application
 *     to retrieve/set the following wireless related information, and source code
 *     is located under <b>/userspace/private/libs/wlcsm</b>
 *     \image html images/wlcsm_functions.png "WLCSM nvram module functions"
 *
 *     -# nvram varaibles
 *
 *        wireless driver and user space application such as wlconf will mostly depends
 *        on nvram values to do wireless configuration, setting/getting right nvram value
 *        is the most important part to correctly configure wireles.
 *
 *     -# wireless configuration generic variables
 *
 *        This is the major part of the new wlmngr implemention, all user space application
 *        depends on wlcsm module to request wl configuration related information as it is
 *        centrally managed by wlmngr with the new design.
 *
 *     -# wireless misc information
 *
 *        this part provides a few generic wireless driver related information, so far
 *        the implemention is very limited, it can be extended to support any kind of iovar
 *        and ioctl etc.. request to wireless driver.
 *
 */

/**  @mainpage Broadcom Wireless Configuration System Module
 *
 *   @section Introduction
 *
 *   This document covers Broadcom WLAN Configuration and System
 *   Module(WLCSM). It includes two major mdoueles:
 *
 *   - \ref wlcsm_nvram "wlcsm components"
 *
 * 	This module is a generic library being used by any user space application to
 * 	retrieve/set nvram and any wireless related information. It is also the central
 * 	messaging system for WLCSM. This module implements netlink socket for applications
 * 	to communicate to/from kernel wlcsm module and wlmngr.
 *
 * 	The source code of this moduel inlcude two parts:
 *      <ul>
 *		<li> Kernel Module. This part is a separated kernel module(<b>wlcsm.ko</b>)
 *		<li> Kernel source is located under <b>/bcmdrivers/broadcom/net/wl/impl20/wl/wlcsm_ext</b>
 *		<li> Library module. This part is to be linked by applications for communicate with each other.(<b>libwlcsm.so</b>)
 *		<li> Library source is located under <b>/userspace/private/libs/wlcsm</b>
 *	</ul>
 *	<br/>
 *
 *   - \ref wlcsm_dm "wlcsm data model components"
 *
 * 	This module is a designed to provide data model support for wlmngr,which in turn
 * 	controls the behavior of the wireless adapters on the device by the settings in the
 * 	data model. Its primary goal is to provide an abstracted layer for wlmngr to support
 * 	any kind of data models without changing the implementation of wlmngr.  This moduel
 * 	builds on wlcsm module, more specically depends on wlcsm modules' netlink socket to
 * 	communicate between wlmngr and other applications.
 *
 * 	The source code of this moduel is located in private libary directory with name wlcsm.
 * 	<b>/userspace/private/apps/wlan/wlcsm_dm</b>
 *
 *  @file wlcsm_lib_api.h
 *  @brief shared wlcsm header file for API
 *
 *  this header file includes all general functions and structure definations
 *  used for this wlcsm module.
 *
 * */

#ifndef __WLCSM_API_H__
#define __WLCSM_API_H__
/**
 * \addtogroup wlcsm_nvram
 * @{
 * */
#include <wlcsm_defs.h>
#define WLCSM_MNGR_VARVALUE_MAX (1024)
#define WLCSM_MNGR_VARNAME_MAX (256)

#define MARK_IDX(idx) (idx|0x80)
#define REAL_IDX(idx) (idx&0x0f)
#define IS_IDX_MARKED(idx) (idx&0x80)

/** @brief NVRAM variable types enum */
typedef enum t_wlcsm_nvram_var_type {

    WLCSM_NVRAM_VAR_INT,                        /**< varible is integer value */
    WLCSM_NVRAM_VAR_STRING                     /**< variable is string value */

} t_WLCSM_NVRAM_VAR_TYPE;

/** @brief NVRAM variable struct to tell the name and type */
typedef struct t_wlcsm_nvram_var {

    char *name;                      /**< variable name */
    int type;                        /**< varaible type */
    char *value;

} t_WLCSM_NVRAM_VAR;

/** @brief holder structure for a few nvram variables which share the same prefix.  */

typedef struct t_wlcsm_nvram_names_set {
    char prefix[32];
    struct t_wlcsm_nvram_var vars[];
} t_WLCSM_NVRAM_NAMES_SET;

/** @brief CSM events which can fired to invoking application
 *
 * CSM implements notification mechanism to have invoking applice be aware
 * of interesting events which it may has to response.
 *
 */

typedef enum t_wlcsm_event_type {

    /** @brief event triggered when nvram item set or unset
     *
     *  the event handler for this will include three arguments:
     *    ___
     *    1. arg1: char * name
     *    2. arg2: char * value to be changed [NULL when unset]
     *    3. arg3: char * oldvalue
     */
    WLCSM_EVT_NVRAM_CHANGED,
    /** @brief  event when nvram is commited
     *
     * the event handler's three arguments will all be NULL
     * as no any value is required for this event.
     *
     * */
    WLCSM_EVT_NVRAM_COMMITTED,
    WLCSM_EVT_LAST

} t_WLCSM_EVENT_TYPE;

typedef struct {
    unsigned char wlEnbl;
    char wlSsid[35];
    unsigned char wlHide;
    unsigned char wlIsolation;
    unsigned char wlDisableWme;
    unsigned char wlWme;
    unsigned char wlEnableWmf;
    unsigned char wmfSupported;
    unsigned char wlEnableHspot;
    char  bssid[18];
    int  max_clients;
} WL_BSSID_SUMMARY;

typedef struct {
    int  num_of_bssid;
    int  wlSupportHspot;
    WL_BSSID_SUMMARY bssid_summary[];
} WL_BSSID_SUMMARIES;

typedef struct {
    int  num_of_stas;
    WL_STATION_LIST_ENTRY stalist_summary[];
} WL_STALIST_SUMMARIES;

typedef struct {
    char mac[WL_MID_SIZE_MAX];
    char ssid[WL_SSID_SIZE_MAX];
} WL_WDSAP_LIST_ENTRY, *PWL_WDSAP_LIST_ENTRY;

typedef struct {
    int  num_of_aps;
    WL_WDSAP_LIST_ENTRY wdsaplist_summary[];
} WL_WDSAPLIST_SUMMARIES;

typedef struct {
    int radio_idx;
    int sub_idx;
    int event_type;
    unsigned char mac[6];
} WL_STA_EVENT_DETAIL;

#ifndef _FOREACH_MACRO_
#define __FOREACH_MACRO_
#define foreach(word, wordlist, next) \
    for (next = &wordlist[strspn(wordlist, " ")], \
         strncpy(word, next, sizeof(word)), \
         word[strcspn(word, " ")] = '\0', \
         word[sizeof(word) - 1] = '\0', \
         next = strchr(next, ' '); \
         strlen(word); \
         next = next ? &next[strspn(next, " ")] : (char*)"", \
         strncpy(word, next, sizeof(word)), \
         word[strcspn(word, " ")] = '\0', \
         word[sizeof(word) - 1] = '\0', \
         next = strchr(next, ' '))

#define foreachcolon(word, wordlist, next) \
    for (next = &wordlist[strspn(wordlist, ":")], \
         strncpy(word, next, sizeof(word)), \
         word[strcspn(word, ":")] = '\0', \
         word[sizeof(word) - 1] = '\0', \
         next = strchr(next, ':'); \
         strlen(word); \
         next = next ? &next[strspn(next, ":")] : (char*)"", \
         strncpy(word, next, sizeof(word)), \
         word[strcspn(word, ":")] = '\0', \
         word[sizeof(word) - 1] = '\0', \
         next = strchr(next, ':'))
#endif
/** @brief event hook function prototype for specific event
 *
 * For all specific event, invoking function can define hook function to
 * respond to certain event, the functions always carry three arguments regardless
 * of event type. Check each event for the meaning of reach arguments.
 *
 */
typedef void (*WLCSM_EVENT_HOOK_FUNC)(char *arg1,char *arg2,char* arg3);

/** @brief event hook function prototype for responding to __ALL__ event
 *
 * For responding to all events, the arguements of the function will be variable
 * in hook function, it has to be analyzed event by event,
 * refer to ::wlcsm_register_event_hook for example.
 */
typedef void (*WLCSM_EVENT_HOOK_GENERICFUNC)(t_WLCSM_EVENT_TYPE event,...);

/*************************************************************//**
 * @brief get nvram value
 *
 *  get nvram item value by name
 *
 **/
char *wlcsm_nvram_get(char *name);

/*************************************************************//**
 * @brief set nvram value
 *
 *  set nvram item value by name
 *
 **/
int  wlcsm_nvram_set(char *name,char *value);

/*************************************************************//**
 * @brief unset nvram value
 *
 * unset nvram item value by name
 *
 **/
int  wlcsm_nvram_unset(char *name);

/*************************************************************//**
 * @brief getall nvram value
 *
 *  retrieve all nvram item values into buf with maximum length of count
 *
 **/
int wlcsm_nvram_getall(char *buf, int count);

/*************************************************************//**
 * @brief commit all nvram values into storage
 *
 * once commit, event will send over to APPs which are listening on the event, APPs should respond
 * to this event with corresponding actions.
 *
 **/
int wlcsm_nvram_commit (void);

/* Return 1 if nvram commit is required; 0 otherwise. */
int wlcsm_nvram_commit_reqd(void);

/*************************************************************//**
 * @brief set trace debug
 *
 * This API will take string input such as:
 *     +log [enable user space debugging log]
 *     -err
 *     k+log [kernel debugging level]
 ***************************************************************/
 int wlcsm_set_trace_level(char *tl);

/*************************************************************//**
 * @brief set userpace trace debug
 *
 ***************************************************************/
void wlcsm_set_trace(unsigned int level);

/*************************************************************//**
 * @brief enable listenging thread for event handling
 *
 * When an app often conduct nvram read/write operation, to improve performance
 * invoke this API at the beginning of the APP will enable local copy of nvram
 * value and it will get updated in time. If the application has registered event
 * , this API is being invoked automatically. [so do not need to call it again]
 *
 ***************************************************************/
int wlcsm_init();

/*************************************************************//**
 * @brief resource clean up api
 *
 * This API should be used as pair with ::wlcsm_init when app quite.
 **************************************************************/
int wlcsm_shutdown();

/*************************************************************//**
 * @brief API for app to register hook for specific event
 *
 * For some applications, they maybe only interested in certain events,but not
 * all events. For example, some application will be only interested in nvram
 * change event, in this case, the applications can use this function to register
 * funtion to respond to this specific event.
 *
 * ~~~~~
 *
 * void nvram_changed(char *name, char *value, char *oldvalue) {
 *        printf("nvram changed noticed:%s,from %s to %s \r\n",namme,oldvalue,value );
 * }
 *
 * wlcsm_register_event_hook(WLCSM_EVT_NVRAM_CHANGED,nvram_changed);
 * ~~~~~
 *
 * How to respond to this event is solely invoking application's responsibility.But take
 * notice that this function is invoked when the event happens, the hook function should
 * not occupy too long for processing.
 *
 * @return void
 ***************************************************************/
void wlcsm_register_event_hook(t_WLCSM_EVENT_TYPE type,WLCSM_EVENT_HOOK_FUNC hook);

/*************************************************************//**
 * @brief API for app to register hook to respond __ALL__ event.
 *
 * In rare case, one application is interested in all the events. In such a case, one
 * applicatoin can use this API to register its event handler.
 * @anchor allevent
 * ~~~~
 *    void wlcsm_event_handler(t_WLCSM_EVENT_TYPE type,...)
 *    {
 *        va_list arglist;
 *
 *        va_start(arglist,type);
 *
 *        switch ( type ) {
 *
 *        case WLCSM_EVT_NVRAM_CHANGED: {
 *
 *        char * name=va_arg(arglist,char *);
 *        char * value=va_arg(arglist,char *);
 *        char * oldvalue=va_arg(arglist,char *);
 *        printf("change received name:%s,value:%s,oldvalue:%s\r\n",name,value,oldvalue);
 *        }
 *        break;
 *
 *        case WLCSM_EVT_NVRAM_COMMITTED:
 *        printf("nvram commited, restart or not? \r\n");
 *        break;
 *
 *        default:
 *        break;
 *        }
 *
 *        va_end(arglist);
 *    }
 *
 *     wlcsm_register_event_generic_hook(wlcsm_event_handler);
 *~~~~
 * @return void
 ***************************************************************/
void     wlcsm_register_event_generic_hook(WLCSM_EVENT_HOOK_GENERICFUNC hook);

/*************************************************************//**
 * @brief register userspace process to wlcsm kernel to handle wlmngr or wldebug
 *
 * wlcsm netlink kernel need to know the pid of wlmngr (or wldebug) when it
 * receives mngr request or debug request. this API is used to register the
 * userspace application to kernel.
 **************************************************************/
int     wlcsm_register_process (char *process_name);

/* For RDK-B ChannelMetrics scan */
//---------------------------------------------------------------------------------------------------
// Dynamic Channel Selection HAL.
//---------------------------------------------------------------------------------------------------
#if !defined(__cplusplus) && __STDC_VERSION__ < 202311L
#ifndef bool
typedef unsigned char bool;
#endif
#endif
#ifndef __WIFI_HAL_H__
#define MAX_CH_AP_RSSI_LIST 64

typedef struct _wifi_apRssi {
	char ap_BSSID[6];               //BSSID
	unsigned int ap_channelWidth;   //The channel width; 1 for 20Mhz, 2 for 40 MHz, 4 for 80 MHz, 8 for 160 MHz, 10 for 80+80Mhz
	int ap_rssi;                    //RSSI of the neighboring AP in dBm.
} wifi_apRssi_t;

typedef struct _wifi_channelMetrics {
	int  channel_number;		//each channel is only 20MHz bandwidth
	bool channel_in_pool;       //If channel_in_pool is false, driver do not need to scan this channel
	int  channel_noise;		    //this is used to return the average noise floor in dbm
	bool channel_radar_noise;	//if channel_number is in DFS channel, this is used to return if radar signal is present on DFS channel (5G only)
	int  channel_non_80211_noise;			//average non 802.11 noise
	int  channel_utilization;	//this is used to return the 802.11 utilization in percent
	int  channel_txpower;		//this is used to return the current txpower in dbm on this channel

	wifi_apRssi_t channel_rssi_list[MAX_CH_AP_RSSI_LIST];	//RSSI list from the neighbor AP on this channel. The list should be sorted descendly based on ap_rssi. If there are more than 64 AP on this channel, return first 64.
	unsigned int channel_rssi_count; 	//RSSI counter in channel_rssi_list
} wifi_channelMetrics_t;

typedef struct _wifi_channelStats {
	int  ch_number;					/* each channel is only 20MHz bandwidth */
	bool ch_in_pool;				/*If ch_in_pool is false, driver do not need to scan this channel */
	int  ch_noise;					/*this is used to return the average noise floor in dbm */
	bool ch_radar_noise;				/* if ch_number is in DFS channel, this is used to return if radar signal is present on DFS channel (5G only) */
	int  ch_max_80211_rssi;				/* max RSSI from the neighbor AP in dbm on this channel. */
	int  ch_non_80211_noise;			/* average non 802.11 noise */
	int  ch_utilization;				/* this is used to return the 802.11 utilization in percent */
	unsigned long long int ch_utilization_total;	/* Total time radio spent receiveing or transmitting on that channel (ch_utilization_active) */
	unsigned long long int ch_utilization_busy;	/* Time radio detected that channel was busy (Busy = Rx + Tx + Interference) */
	unsigned long long int ch_utilization_busy_tx;	/* Time time radio spent transmitting on channel */
	unsigned long long int ch_utilization_busy_rx;	/* Time radio spent receiving on channel (Rx = Rx_obss + Rx_self + Rx_errr (self and obss errors) */
	unsigned long long int ch_utilization_busy_self; /* Time radio spend receiving on channel from its own connected clients */
	unsigned long long int ch_utilization_busy_ext; /* Time radio detected that extended channel was busy (40MHz extention channel busy */
} wifi_channelStats_t;					/* This data structure is for each channel */

typedef struct _wifi_channelStats2
{
	unsigned int ch_Frequency;				/* Current primary channel centre frequency */
	int ch_NoiseFloor;					/* Current noise floor on channel */
	int ch_Non80211Noise;				/* Current non 802.11 noise on channel */
	int ch_Max80211Rssi;				/* Max RSSI from the neighbor AP in dbm on this channel */
	unsigned int ch_ObssUtil;				/* Other bss utilization for last interval */
	unsigned int ch_SelfBssUtil;			/* Self bss utilization for last interval */
} wifi_channelStats2_t;

typedef unsigned char mac_address_t[6];

enum {
	HAS_BYTES,
	HAS_MSDUS,
	HAS_MPDUS,
	HAS_PPDUS,
	HAS_BW_80P80,
	HAS_RSSI_COMB,
	HAS_RSSI_ARRAY,
};

typedef struct _wifi_rssi_snapshot {
	unsigned char  rssi[4];				/* Last 4 RSSI frames received */
	unsigned char  time_s[4];			/* Time of when last 4 RSSI were received */
	unsigned short int count;			/* Sequence numer of received managemant (bcn, ack) frames */
} wifi_rssi_snapshot_t;

typedef struct _associatedDevStats {
	unsigned long long int cli_rx_bytes;		/* The total number of bytes transmitted to the client device, including framing characters. */
	unsigned long long int cli_tx_bytes;		/* The total number of bytes received from the client device, including framing characters. */
	unsigned long long int cli_rx_frames;		/* The total number of frames received from the client */
	unsigned long long int cli_tx_frames;		/* The total number of frames transmitted to the client */
	unsigned long long int cli_rx_retries;		/* Number of rx retries */
	unsigned long long int cli_tx_retries;		/* Number of tx retries //cli_Retransmissions */
	unsigned long long int cli_rx_errors;		/* Number of numer of rx error */
	unsigned long long int cli_tx_errors;		/* Number of tx errors */
	double cli_rx_rate;				/* average rx data rate used */
	double cli_tx_rate;				/* average tx data rate used} wifi_associated_dev_t; */
	wifi_rssi_snapshot_t cli_rssi_bcn;		/* RSSI from last 4 beacons received (STA) */
	wifi_rssi_snapshot_t cli_rssi_ack;		/* RSSI from last 4 ack received     (AP) */
} wifi_associatedDevStats_t;

typedef enum
{
    WIFI_RADIO_SCAN_MODE_NONE = 0,
    WIFI_RADIO_SCAN_MODE_FULL,
    WIFI_RADIO_SCAN_MODE_ONCHAN,
    WIFI_RADIO_SCAN_MODE_OFFCHAN,
    WIFI_RADIO_SCAN_MODE_SURVEY
} wifi_neighborScanMode_t;

/* Define types for wifi_neighbor_ap2_t below */
#ifndef CHAR
typedef char CHAR;
#endif
#ifndef UINT
typedef unsigned int UINT;
#endif
#ifndef INT
typedef int INT;
#endif

/* wifi_neighbor_ap2_t from wifi_hal.h */
//Please do not edit the elements for this data structure
typedef struct _wifi_neighbor_ap2
{
    //CHAR  ap_Radio[64];  //The value MUST be the path name of a row in theDevice.WiFi.Radiotable. The Radio that detected the neighboring WiFi SSID.
    CHAR  ap_SSID[64];     //<!The current service set identifier in use by the neighboring WiFi SSID. The value MAY be empty for hidden SSIDs.
    CHAR  ap_BSSID[64];    //<![MACAddress] The BSSID used for the neighboring WiFi SSID.
    CHAR  ap_Mode[64];     //<!The mode the neighboring WiFi radio is operating in. Enumeration of: AdHoc, Infrastructure
    UINT  ap_Channel;      //<!The current radio channel used by the neighboring WiFi radio.
    INT   ap_SignalStrength;       //<!An indicator of radio signal strength (RSSI) of the neighboring WiFi radio measured indBm, as an average of the last 100 packets received.
    CHAR  ap_SecurityModeEnabled[64];      //<!The type of encryption the neighboring WiFi SSID advertises. Enumeration of:None, WPA-WPA2 etc.
    CHAR  ap_EncryptionMode[64];   //<!Comma-separated list of strings. The type of encryption the neighboring WiFi SSID advertises. Each list item is an enumeration of: TKIP, AES
    CHAR  ap_OperatingFrequencyBand[16];   //<!Indicates the frequency band at which the radio this SSID instance is operating. Enumeration of:2.4GHz, 5GHz
    CHAR  ap_SupportedStandards[64];       //<!Comma-separated list of strings. List items indicate which IEEE 802.11 standards thisResultinstance can support simultaneously, in the frequency band specified byOperatingFrequencyBand. Each list item is an enumeration of:
    CHAR  ap_OperatingStandards[16];       //<!Comma-separated list of strings. Each list item MUST be a member of the list reported by theSupportedStandardsparameter. List items indicate which IEEE 802.11 standard that is detected for thisResult.
    CHAR  ap_OperatingChannelBandwidth[16];        //<!Indicates the bandwidth at which the channel is operating. Enumeration of:
    UINT  ap_BeaconPeriod; //<!Time interval (inms) between transmitting beacons.
    INT   ap_Noise;        //<!Indicator of average noise strength (indBm) received from the neighboring WiFi radio.
    CHAR  ap_BasicDataTransferRates[256];  //<!Comma-separated list (maximum list length 256) of strings. Basic data transmit rates (in Mbps) for the SSID. For example, ifBasicDataTransferRatesis "1,2", this indicates that the SSID is operating with basic rates of 1 Mbps and 2 Mbps.
    CHAR  ap_SupportedDataTransferRates[256];      //<!Comma-separated list (maximum list length 256) of strings. Data transmit rates (in Mbps) for unicast frames at which the SSID will permit a station to connect. For example, ifSupportedDataTransferRatesis "1,2,5.5", this indicates that the SSID will only permit connections at 1 Mbps, 2 Mbps and 5.5 Mbps.
    UINT  ap_DTIMPeriod;   //<!The number of beacon intervals that elapse between transmission of Beacon frames containing a TIM element whose DTIM count field is 0. This value is transmitted in the DTIM Period field of beacon frames. [802.11-2012]
    UINT  ap_ChannelUtilization;   //<!Indicates the fraction of the time AP senses that the channel is in use by the neighboring AP for transmissions.

} wifi_neighbor_ap2_t;  //COSA_DML_NEIGHTBOURING_WIFI_RESULT
#endif /* __WIFI_HAL_H__ */
int wlcsm_mngr_ci_scan_start(unsigned int radio_idx, unsigned int channel, unsigned int dwelltime);
int wlcsm_mngr_ci_scanresults(unsigned int radio_idx, wifi_channelMetrics_t *p_cms);
int wlcsm_mngr_chanim_stats(unsigned int radio_idx, wifi_channelMetrics_t *p_cms);
int wlcsm_mngr_send_csa(unsigned int radio_idx, unsigned int channel);
int wlcsm_mngr_send_csa2(unsigned int radio_idx, char *pcsa);
int wlcsm_mngr_channelstats(unsigned int radio_idx, wifi_channelStats_t *p_cms);
int wlcsm_mngr_clientRxTxStatsResult(unsigned int radio_idx, unsigned int sub_idx, char *clientMacAddress, bool isRx, char **stats_array, unsigned int *output_array_size);
int wlcsm_send_deauth(char *interface, char *client_mac);
int wlcsm_send_csa_deauth(char *interface, int mode);
int wlcsm_mngr_sta_info(unsigned int radio_idx, unsigned int sub_idx, char *clientMacAddress, char *pStats);
int wlcsm_mngr_scan_start(char *ifname, wifi_neighborScanMode_t scan_mode, int dwell_time, unsigned int chan_num, unsigned int *chan_list);
int wlcsm_mngr_scanresults_status(char *ifname);
int wlcsm_escan_start(int radio_idx, wifi_neighborScanMode_t scan_mode, int dwell_time, unsigned int chan_num, unsigned int *chan_list);
int wlcsm_escanresults_get(int radio_index, wifi_neighbor_ap2_t **neighbor_ap_array, unsigned int *output_array_size);
int wlcsm_mngr_start_stop_services(unsigned int radio_idx,unsigned int source, int wait, int cmd);
int wlcsm_mngr_macmode(char *ifname, int *macmode);
/** @} */
#endif
