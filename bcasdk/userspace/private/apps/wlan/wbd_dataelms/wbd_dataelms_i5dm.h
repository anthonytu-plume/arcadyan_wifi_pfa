/***********************************************************************
 *
 *  Copyright (c) 2023  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard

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

#ifndef __WBD_DATAELMS_I5DM_H__
#define __WBD_DATAELMS_I5DM_H__

#include <stdint.h>
#include "ieee1905.h"
#include "wbd.h"

#include "wbd_dataelms_utils.h"
#include "wbd_dataelms_dm.h"

short i5_controller_port __attribute__ ((weak)) = -1;
extern char collect_TS[WBD_MAX_BUF_64];

typedef enum
{
	HINT_NONE,
	HINT_OFFSET,
	HINT_OFFSET_BIT,
	HINT_OFFSET_BIT_INV,
	HINT_CONSTANT_STR,
	HINT_CONSTANT_INT,
	HINT_STRING,
	HINT_NVRAM,
	HINT_SPECIAL
} HINT_TYPE;

#define RETRIEVE_BIT (4)
#define RETR_FLAG_MEMREL (0x01)  //Indicate the buf should be release by caller

typedef enum
{
	RETRIEVE_UCHAR,
	RETRIEVE_USHORT,
	RETRIEVE_INT16,
	RETRIEVE_UINT16,
	RETRIEVE_INT32,
	RETRIEVE_UINT32,
	RETRIEVE_INT64,
	RETRIEVE_UINT64,
	RETRIEVE_STR,
	RETRIEVE_MACBYTE,
	RETRIEVE_MACSTR,
	RETRIEVE_BOOLEANSTR,
	RETRIEVE_BASE64STR,
	RETRIEVE_OUI,
	RETRIEVE_MAX = ((1<<(RETRIEVE_BIT))-1)
} RETRIEVE_TYPE;

static char* RETRIEVE_TYPE_STRING[RETRIEVE_MAX+1] __attribute__ ((unused)) =
{
	ENUM_TO_SPECFIC_STR(RETRIEVE_UCHAR,     "UCHAR"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_USHORT,    "USHORT"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_INT16,     "INT16"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_UINT16,    "UINT16"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_INT32,     "INT32"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_UINT32,    "UINT32"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_INT64,     "INT64"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_UINT64,    "UINT64"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_STR,       "STR"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_MACBYTE,   "MACBYTE"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_MACSTR,    "MACSTR"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_BOOLEANSTR, "BOOLEANSTR"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_BASE64STR,	"BASE64STR"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_OUI,       "OUI"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_MAX,       "MAX")
};

typedef struct
{
	HINT_TYPE type;
	union {
		//For HINT_OFFSET_BIT
		struct {
			//For HINT_OFFSET
			struct {
				uintptr_t src_data_ptr;
				uintptr_t offset;
				INSTANCE_TYPE inst_type;
			};
			unsigned short sz;
			unsigned int mask;
			unsigned short shift;
		};
		//For HINT_CONSTANT_STR
		char* str;
		//For HINT_CONSTANT_INT
		int val;
		//For HINT_NVRAM
		struct {
			char* name;
			/* wlX.X index level :
			  * 0:non_idx_nvram  1:wlX_yyyy  2:wlX.X_yyyy
			  */
			unsigned short idx_lv;
		};
	};
} hint_data, *hint_data_p;

typedef int (*retrieve_hook)(INSTANCE_TYPE inst_type, void *src_data_ptr,
	void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
typedef int (*inst_traverse_func)(INSTANCE_TYPE inst_type, WDE_ObjectID oid,
	wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);

/* struct to represent a parameter in i5dm, each parameter will
 * connect to a corresponding WDE parameter
 */
typedef struct
{
	// fullpath of the corresponding WDE parameter, i.e., Network.DeviceList.RadioList.ID
	char *fullpath;
	// type of the parameter in i5dm
	RETRIEVE_TYPE  data_type;
	// callback func to get the value of the parameter
	retrieve_hook  retrieve_func;
	hint_data  hint; // hint to know
} retrieve_param_desc;

typedef struct {
	unsigned short	vlan_id;      /* vlan id corresponding to ssid */
	ieee1905_ssid_type	ssid;  /* ssid corresponding to vlan id. List of */
} _SSIDtoVIDMapping_t;

typedef struct {
	uint8 tid;
	uint8 queue_size;
} _TIDtoQSizeMapping_t;

typedef struct {
	uint8 opclass;
	uint8 num_of_chan;
	uint8 *chanlist;
	uint8 tx_power_limit;
} _OpClassCh_t;

typedef struct
{
	unsigned char opclass;
	int num_of_chan;
} _OpClassScan_t;

typedef struct {
	unsigned char timestamp[WBD_MAX_BUF_32];
	uint32 num_of_opclass;
	uint32 aggregate_scan_duration;
	bool scan_type;
} _ScanResult_t;

typedef struct
{
	unsigned char mld_addr[MAC_ADDR_LEN];
	unsigned char bssid[MAC_ADDR_LEN];
	unsigned char *affSTA_list;
} _bstaMLD_info_t;

typedef struct
{
	uint8 mld_mode;  /* MLD mode of type I5_MLD_MODE_XXX */
} _bstaMLD_conf_t;

typedef struct {
	uint8 onboarding_proto;
	uint8 integrity_algo;
	uint8 encryption_algo;
} _IEEE1905Sec_t;

typedef struct
{
	unsigned char  linktype[WBD_MAX_BUF_32];
	unsigned char  peer_addr[MAC_ADDR_LEN];
	unsigned char  peer_devid[MAC_ADDR_LEN];
	unsigned char  local_addr[MAC_ADDR_LEN];
} _MultiAPBackhaul_t;

/* Temporary structure for parsed WiFi6 capabilities
 * Used during STA traversal to avoid re-parsing HE IE for each parameter
 * Pattern: Parse once in traverse function, retrieve with HINT_OFFSET
 */
typedef struct {
	/* Boolean capabilities (1 byte each) */
	unsigned char he160;
	unsigned char he8080;
	unsigned char su_beamformer;
	unsigned char su_beamformee;
	unsigned char mu_beamformer;
	unsigned char beamformee_80orless;
	unsigned char beamformee_above80;
	unsigned char ul_mu_mimo;
	unsigned char ul_ofdma;
	unsigned char dl_ofdma;
	unsigned char multi_bssid;
	unsigned char mu_edca;
	unsigned char rts;
	unsigned char mu_rts;
	unsigned char twt_requestor;
	unsigned char twt_responder;
	unsigned char spatial_reuse;
	unsigned char anticipated_channel_usage;

	/* Integer capabilities (4 bytes each) */
	unsigned int max_dl_mumimo;
	unsigned int max_ul_mumimo;
	unsigned int max_dl_ofdma;
	unsigned int max_ul_ofdma;

	/* MCSNSS data (variable length, 4-12 bytes) */
	unsigned char mcsnss[12];
	unsigned int mcsnss_len;

	/* Flag indicating if data is valid (non-WiFi6 STA = valid but empty) */
	unsigned char valid;
} _WiFi6Cap_t;

int wbd_dataelms_i5dm_traverse(wde_dm_update_cb walk_func, void* priv_data);

/* ===================== Common retrieve functions ===================== */
int wbd_dataelms_i5dm_retrieve(INSTANCE_TYPE inst_type, void* src_data_ptr,
	void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_inst_type(INSTANCE_TYPE inst_type, void* src_data_ptr,
	void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_none(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_curr_timestamp(INSTANCE_TYPE inst_type,
	void* src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_timestamp(INSTANCE_TYPE inst_type,
	void* src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_constant(INSTANCE_TYPE inst_type,
	void* src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_bit_is_set(INSTANCE_TYPE inst_type,
	void* src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_bit_is_set_inst_type(INSTANCE_TYPE inst_type,
	void* src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_bit_val(INSTANCE_TYPE inst_type,
	void* src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_ether_addr(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
/* =========================================================== */

/* ===================== Specific retrieve functions ===================== */
int wbd_dataelms_i5dm_retrieve_radio_is_enabled(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_controllerID(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_colocatedAgentID(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_steeringPolicy(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_byteCounterUnits(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_sta_lastConnectTime(INSTANCE_TYPE inst_type,
	void* src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_bss_band_list(INSTANCE_TYPE inst_type, void *src_data_ptr,
	void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_bss_akm_list(INSTANCE_TYPE inst_type, void *src_data_ptr,
	void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_bss_akm_suite_selector(INSTANCE_TYPE inst_type, void *src_data_ptr,
	void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_bss_hual_type_list(INSTANCE_TYPE inst_type, void *src_data_ptr,
	void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_maclist(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_coordinatedCACAllowed(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_staSteeringState(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_steeringConfig(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_metricReportConfig(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_estServiceParameters(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_VHTCapabilities(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_sta_HTCapabilities(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_sta_VHTCapabilities(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
/* Custom WiFi6 retrieval functions */
int wbd_dataelms_i5dm_retrieve_wifi6_mcsnss_asframe(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_WiFi6_MCSNSS(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_clientCapabilities(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_measurementReport(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_numberOfMeasureReports(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_operatingChannel(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_fronthaulAKMsAllowed(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_fronthaulSuiteSelector(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_backhaulAKMsAllowed(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_backhaulSuiteSelector(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_channelList(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_opclass_from_radioCaps(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_bstaMLD_afflist(INSTANCE_TYPE inst_type, void* src_data_ptr,
	void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_affsta_rcpi(INSTANCE_TYPE inst_type, void* src_data_ptr,
	void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_sta_mldconf_bit(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_controller_operation_mode(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_agent_operation_mode(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_bSTA_peer_bssid(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_bSTA_peer_al_mac(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_backhaul_down_mac(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_media_type(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
int wbd_dataelms_i5dm_retrieve_bSTA_phy_rate(INSTANCE_TYPE inst_type,
	void *src_data_ptr, void* priv_data, hint_data *hint,
	void** out, unsigned int *out_len, unsigned int *out_flag);
/* =========================================================== */

int wbd_dataelms_i5dm_traverse_ts_policy_list(INSTANCE_TYPE type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_client_bssinfo_list(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_fh_akm_suites(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_bh_akm_suites(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_wifi6_sta_status(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_ch_scan_caps(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_cac_cap(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_radioCaps(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_cac_active_info(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_cac_inactive_info(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_cac_ongoing_info(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_bstamld(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_monitorlist(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_scan_result(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_sta_wifi6cap(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_APMLD(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_STAMLD(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_ieee1905_sec_info(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_freq_sepa_list(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_bSTA_mac(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);
int wbd_dataelms_i5dm_traverse_multiap_backhaul(INSTANCE_TYPE inst_type,
	WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data);

#endif /* __WBD_DATAELMS_I5DM_H__ */
