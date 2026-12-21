/***********************************************************************
 *
 *  Copyright (c) 2013  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2013:proprietary:standard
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
 *
 * $Change: 116460 $
 ***********************************************************************/

#ifndef _IEEE1905_WLCFG_H_
#define _IEEE1905_WLCFG_H_

#if defined(WIRELESS)
#include "i5ctl.h"
#include "ieee1905_socket.h"
#include "ieee1905_message.h"
#include "ieee1905_tlv.h"

#define I5_WLCFG_NVRAM_AL_MAC "multiap_almac"
#define I5_WLCFG_NVRAM_CTL_AL_MAC "multiap_ctl_almac"
#define I5_WLCFG_NVRAM_CTLAGT_AL_MAC "multiap_ctlagt_almac"
#define I5_WLCFG_NVRAM_LAN_HWADDR "lan_hwaddr"
#define I5_WLCFG_NVRAM_BACKHAUL_TYPE  "multiap_backhaultype"
#define I5_WLCFG_NVRAM_AGENT_CONFIGURED "map_agent_configured"
#define I5_WLCFG_NVRAM_LOOPBACK       "map_lo_listen"
#define I5_WLCFG_NVRAM_MAP_CERT       "map_cert"
#define I5_WLCFG_NVRAM_MAP_SECURED    "map_secured"
#define I5_WLCFG_NVRAM_MAP_ONBOARDED  "map_onboarded"
#define I5_WLCFG_NVRAM_MAP_TS_ADD_FH_RULE "map_ts_add_fh_rule"
#define I5_WLCFG_NVRAM_MAP_TS_ENABLE_ETH_VTAG "map_ts_enable_eth_vtag"
#define I5_WLCFG_NVRAM_AGENT_ACTIVE_BH_TYPE "map_agent_active_bh_type"
#define I5_WLCFG_NVRAM_MAP_CERT_NO_6G "map_cert_no_6g"
#define I5_WLCFG_NVRAM_QOSMGMT_ENABLE		"qosmgmt_enable"
#define I5_WLCFG_NVRAM_MAP_CONFIG_FLAGS "map_config_flags"
#define I5_WLCFG_NVRAM_MAP_CERT_LEVEL "map_cert_level"
#define I5_WLCFG_NVRAM_MAP_AGENT_SEARCH_CTL_TIMEOUT "map_agent_search_ctl_timeout"
#define I5_WLCFG_NVRAM_MAP_INGRESS_QOS "map_ingress_qos"

#define I5_WLCFGMAP_CERT_LEVEL_R6DOT1 61  /* EasyMesh R6.1 */

#define MAP_CERT_LEVEL_LT_6D1(x) ((x) && ((x) < I5_WLCFGMAP_CERT_LEVEL_R6DOT1))

#define I5_WLCFG_BACKHAUL_ETH   0x01
#define I5_WLCFG_BACKHAUL_WIFI  0x02

/* Extension of Authentication Types for MultiAP R2*/
#define MAP_WPS_AUTHTYPE_SAE  0x0040

/* WPS RF Bands for MultiAP/EasyMesh */
#define MAP_WPS_RFBAND_24GHZ  0x01
#define MAP_WPS_RFBAND_5GHZ   0x02
#define MAP_WPS_RFBAND_6GHZ   0x08

#define SIZE_128_BITS       16
#define SIZE_256_BITS       32
/* Master shared key / message authentication constants */
#define I5_VNDR_AUTH_MIC_SIZE	16U		/* 16-byte MIC from 32-byte HMAC-SHA256 */

/* MIC inner-TLV value is extensible:
 *   flags   (1 octet)  - bitmask of present fields (I5_VNDR_AUTH_MIC_FLAG_*)
 *   mic_len (1 octet)  - length of the MIC field that follows
 *   mic     (mic_len)  - the HMAC-SHA256 MIC
 * Future fields (e.g. a replay counter) can be appended and signalled with a new flag bit; any
 * field that must be authenticated has to be folded into the MIC input (see i5WlCfgComputeMic).
 */
#define I5_VNDR_AUTH_MIC_FLAG_MIC_PRESENT	0x01	/* MIC field is present in the TLV value */
#define I5_VNDR_AUTH_MIC_TLV_HDR_SIZE		2U	/* flags(1) + mic_len(1) */
#define I5_VNDR_AUTH_MIC_TLV_VALUE_SIZE		(I5_VNDR_AUTH_MIC_TLV_HDR_SIZE + I5_VNDR_AUTH_MIC_SIZE)

int i5ctlWlcfgHandler(i5_socket_type *psock,t_I5_API_WLCFG_MSG *pMsg);
unsigned int i5WlCfgAreMediaTypesCompatible(unsigned short mediaType1, unsigned short mediaType2);
unsigned short i5WlCfgFetchWirelessIfInfo(char const *ifname, unsigned char *pMediaInfo, int *pMediaLen,
                                          unsigned char *netTechOui, unsigned char *netTechVariant, unsigned char *netTechName, unsigned char *url, int sizeUrl);
char *i5WlcfgGetWlParentInterface(char const *ifname, char *wlParentIf);
char *i5WlcfgGetIfnameFromWlParent(const char *wlParent);
int i5WlCfgGetWdsMacFromName(char const * ifname, char *macString, int maxLen);
void i5WlcfgApAutoconfigurationRenew(const char *ifname);
int i5WlcfgApAutoConfigProcessMessage( i5_message_type *pmsg, unsigned int freqband,
unsigned char *pWscData, int wscDataLen, unsigned char *mac);
void i5WlcfgMarkAllInterfacesUnconfigured();
int i5WlcfgApAutoconfigurationRenewProcess(i5_message_type * pmsg, unsigned int freqband,
  unsigned char *neighbor_al_mac_address);
int i5WlCfgInit(void);
void i5WlCfgDeInit(void);
int i5WlCfgGet1905MacAddress(unsigned int multiapMode, unsigned char *MACAddress);
char *i5WlCfgGetNvVal(const char *ifname, const char *name);
/* Set the NVRAM */
void i5WlCfgSetNvVal(const char *ifname, const char *nvName, char *val);
int wl_ioctl(char *name, int cmd, void *buf, int len);
#ifdef MULTIAP

typedef struct wsc_data
{
  unsigned char mac[MAC_ADDR_LEN];
  unsigned char rf_band;
  unsigned char msg_type;
} wsc_data_t;

/* Vendor specific information in the M1 */
typedef struct {
  unsigned short version_flags; /* Of type WLCFG_VNDR_VERSION_FLAGS_XXX */
} wlcfg_m1_brcm_vndr_data;

/* Structure to store Information after parsing M1 */
typedef struct i5_m1_parsed_data
{
  unsigned char *m1; /* M1 Message to Parse */
  int m1_len; /* Length of M1 Message to Parse */
  unsigned char m1_mac[MAC_ADDR_LEN]; /* MAC Address received in M1 Message */
  unsigned char m1_nonce[SIZE_128_BITS]; /* Nounce received in M1 Message */
  unsigned char *m1_pubkey; /* Public Key received in M1 Message */
  int m1_pubkey_len; /* Length of Public Key received in M1 Message */
  wlcfg_m1_brcm_vndr_data m1_vndr_data; /* Vendor data received in M1 Message */
  unsigned char DHKey[SIZE_256_BITS]; /* Secret Key Derived from M1's Public Key &
                   * Controller's Private Key, used in M2 Creation
                   */
} i5_m1_parsed_data_t;

/* Structure to store Information after parsing M2 */
typedef struct i5_m2_parsed_data
{
  unsigned char *m2; /* M2 Message to Parse */
  int m2_len; /* Length of M2 Message to Parse */
  unsigned char m2_nonce[SIZE_128_BITS]; /* Registrar Nounce received in M2 Message */
  unsigned char *m2_pubkey; /* Public Key received in M2 Message */
  unsigned short m2_pubkey_len; /* Length of Public Key received in M2 Message */
  unsigned char *m2_encrypted_settings; /* Encrypted Settings received in M2 Message */
  unsigned short m2_encrypted_settings_len; /* Length of Encrypted Settings received in M2 Message */
  unsigned char m2_authenticator[8]; /* Authenticator received in M2 Message */
  unsigned char DHKey[SIZE_256_BITS]; /* Secret Key Derived from M2's Public Key &
                   * Agent's Private Key, used to Decrypt the Encrypted settings received in M2 Message
                   */
  char bssidx; /* Optional bssidx */
} i5_m2_parsed_data_t;

/* Creates and updates the media type and media specific info from chanspec */
void i5WlCfgUpdateMediaInfo(unsigned char *InterfaceId, unsigned short chanspec,
  unsigned char *bssid, unsigned char mapflags);
/* Get chanspec from Mediaspecific info */
void i5WlCfgGetChanspecFromMediaInfo(unsigned char *MediaSpecificInfo,
  unsigned char band, unsigned short *outChanspec);
/* Get Regulatory class of Interface */
int i5WlCfgGetRclass(char* ifname, unsigned short chspec, unsigned short *out_rclass);
/* Get chanspec of the interface */
int i5WlCfgGetChanspec(char *ifname, chanspec_t *out_chanspec);
int i5WlCfgIsInterfaceEnabled(char *ifname);
void i5WlCfgHandleWPSPBC(char* ifname, int mode);
uint32 wlcfg_get_nvram_val_uint(const char *nvram);
int Wlcfg_proto_create_m1(unsigned char band);
/* Create M2 of M8. Same function is used to create M2 and M8. If it is M8 it skips adding
 * some of the attributes
 */
int Wlcfg_proto_create_m2(unsigned char band, i5_m1_parsed_data_t *parsed_m1_data,
  ieee1905_client_bssinfo_type *bssinfo, i5_dm_device_type *pdevice, unsigned char wsc_msg_type);
/* Process M2 or M8 from parsed Data */
int Wlcfg_proto_process_m2(i5_m2_parsed_data_t *parsed_m2_data,
  ieee1905_client_bssinfo_type *bssinfo, unsigned char wsc_msg_type);
int Wlcfg_parse_m1(i5_m1_parsed_data_t *parsed_m1_data);
/* Parse M2 or M8 Message and store Information in a Structure */
int Wlcfg_parse_m2(i5_m2_parsed_data_t *parsed_m2_data,
  unsigned char **prev_m2_pubkey, unsigned char *prev_DHKey, unsigned char wsc_msg_type);
void wlcfg_wsc_keys_free(i5_wps_wscKey *keys);
int wlcfg_wsc_keys_alloc(i5_wps_wscKey **out_keys);
void wlcfg_wsc_get_data(unsigned char *msg, int len, wsc_data_t *data, i5_dm_wsc_device_info_t *device_info);
/* Get WSC Message Type */
unsigned char wlcfg_get_wsc_msg_type(unsigned char *msg, unsigned int len);
/* Process the Ap autoconfiguration search and response */
int i5WlCfgProcessAPAutoConfigSearch(i5_message_type *pmsg, unsigned int freqband,
  unsigned char *searcher_al_mac_address, i5_dpp_chirp_value_t *dpp_chirp);
/* Process the Ap autoconfiguration WSC M1 message */
int i5WlCfgProcessAPAutoConfigWSCM1(i5_message_type *pmsg, i5_dm_device_type *pdevice,
  unsigned char *pWscData, int wscDataLen, unsigned char *radioMac,
  ieee1905_radio_caps_type *RadioCaps);
/* Process the Ap autoconfiguration WSC M2 message */
int i5WlCfgProcessAPAutoConfigWSCM2(i5_message_type *pmsg, unsigned char *radioMac,
  unsigned char ts_policy_flag);
/* Create mediaspecific info */
void i5WlCfgCreateMediaInfo(unsigned char *InterfaceId, unsigned char *bssid,
  unsigned short chanspec, unsigned char mapflags, unsigned char *MediaSpecificInfo);
int i5WlCfgGetPrefix(const char *ifname, char *prefix, int prefix_len);
/* Get wlX_ or wlX.y_ Prefix from OS specific interface name */
int i5WlCfgMakeWlPrefix(const char *ifname, char *prefix, int prefix_len);
int i5WlCfgIsVirtualInterface(const char *ifname);
void i5WlCfgMultiApControllerSearch(void *arg);
/* Checks whether the interface is backhaul or not */
int i5WlCfgIsBackHaulInterface(const char *ifname);
/* Timeout after sending M1 or BSS configuration Request */
void i5WlCfgMultiApWSCOrBSSConfigReqTimeout(void *arg);
/* Get band based on channel */
int i5WlCfgChannelToband(unsigned char opclass, unsigned char channel);
/* Check if the AL MAC address present in the BSS info table which the controller has */
int i5WlCfgIsALMACPresentInControllerTable(unsigned char *al_mac);
/* Check is the wireless interface is in bridge or not */
int i5WlCfgIsInterfaceInFwder(const char *ifname);
/* Get Device type */
int i5WlCfgGetDevType(char *name, void *buf, int len);
/* Sends M1 for the unconfigured radio */
int i5WlCfgSendM1ForUnConfiguredRadio(i5_dm_device_type *pdeviceController);
/* Get 5G or 2G media type if it is AC */
unsigned short i5WlCfgACMediaTypeFromChanspec(unsigned short chanspec);
/* Get chanspec first and return WL band from chanspec */
unsigned int i5WlcfgWlBandFromChanspec(char *ifname);
/* Get traffic separation policy flag by extracting traffic separation tlv and 80211Q settings tlv  */
unsigned char i5WlcfgGetTrafficSeparationPolicyFlag(i5_message_type *pmsg);
/* Generates dpp config response objects using client bss_info objects */
int i5WlCfgGenerateDPPConfigResponseObjects(i5_dm_device_type *pdevice,
  i5_bss_config_req_attrs_t *attr);
/* Configure Device using dpp config response data */
int i5WlCfgConfigureDevice(i5_dm_device_type *pdevice, unsigned char ts_policy_flag);
/* Send Agent List message for All Agent devices */
void i5WlCfgSendToAllAgentListMessage(void);
/* Get onboard agent count to tear down agent onboraded using map max agent count set using nvram */
void i5WlcfgCheckForTearDown(i5_dm_device_type *pdevice);
/* Create teardown M2 info for the agent device */
void i5WlcfgCreateTearDownM2(unsigned char wcs_band, i5_m1_parsed_data_t *parsed_m1_data,
  i5_dm_device_type *pdevice);
/* Create teardown dpp config response info for the agent device */
void i5WlcfgCreateTearDownDPPConfigResponse(i5_dm_device_type *pdevice);
/* Encodes security ie using the security params from bss info object */
int i5WlCfgEncodeSecurityIe(ieee1905_client_bssinfo_type *bss_info,
  unsigned char **security_ie, unsigned short *security_ie_len);
/* Decodes security ie and updates the security params of the bss info object */
int i5WlCfgDecodeSecurityIe(unsigned char *security_ie, unsigned short security_ie_len,
  ieee1905_client_bssinfo_type *bss_info);
/* Reconfigures agent device to operate on owe-trantion mode. */
void i5WlCfgReconfigureDeviceForOweTransition(i5_dm_device_type *pdevice);
/* Routine to reconfigure self bss of agent device */
void i5WlCfgProcessReconfigRequest();
/* HLD (Higher Layer Data) message MIC: computed over (protocol || payload).
 * Build inserts the MIC inner TLV; verify checks it (fail-closed when the key exists).
 */
int i5WlCfgBuildHldAuthMicTlv(unsigned char protocol, unsigned char *payload,
  unsigned int payload_len, unsigned char *out_tlv, unsigned int out_sz, unsigned int *out_len);
int i5WlCfgVerifyHldAuthMicTlv(unsigned char protocol, unsigned char *payload,
	unsigned int payload_len, unsigned char *vndr_data, unsigned int vndr_len);

/* Broadcom vendor specific message MIC: computed over the payload (no protocol byte).
 * Build inserts the MIC inner TLV; verify checks it (fail-closed when the key exists).
 */
int i5WlCfgBuildVndrAuthMicTlv(unsigned char *payload, unsigned int payload_len,
  unsigned char *out_tlv, unsigned int out_sz, unsigned int *out_len);
int i5WlCfgVerifyVndrAuthMicTlv(unsigned char *payload, unsigned int payload_len,
	unsigned char *vndr_data, unsigned int vndr_len);
#endif /* MULTIAP */
#endif /* WIRELESS */
#endif /* _IEEE1905_WLCFG_H_ */
