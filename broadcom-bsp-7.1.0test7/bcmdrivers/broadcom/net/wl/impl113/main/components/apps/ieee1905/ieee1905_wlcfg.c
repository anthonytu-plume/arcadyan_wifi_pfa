/***********************************************************************
 *
 *  Portions from GENAI: <Claude-Sonnet-4, Cursor>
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

/*
 * IEEE1905 WLCFG AUTO CONFIGURATION
 */
#if defined(WIRELESS)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <arpa/inet.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/time.h>
#include <bcmnvram.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <wlioctl.h>
#include "i5ctl.h"
#include "i5ctl_wlcfg.h"
#include "ieee1905_wlcfg.h"
#include "ieee1905_trace.h"
#include "ieee1905_wlmetric.h"
#include "ieee1905_message.h"
#include "ieee1905_datamodel_priv.h"
#include "ieee1905_glue.h"
#include "ieee1905_tlv.h"
#include "ieee1905_interface.h"
#include <wldefs.h>
#if defined(DSLCPE_WLCSM_EXT)
#include <stdarg.h>
#include <wlcsm_lib_api.h>
#endif
#include <wps.h>
#include <wpsdefs.h>
#include "shutils.h"
#include <ethernet.h>
#ifdef MULTIAP
#include <dh.h>
#include <md5.h>
#include <bn.h>
#include <sha256.h>
#include <hmac_sha256.h>
#include <aes.h>
#include <linux/sockios.h>
#include <linux/ethtool.h>
#endif	/* MULTIAP */

#define I5_TRACE_MODULE i5TraceWlcfg

#define SIZE_1_BYTE         1
#define SIZE_2_BYTES        2
#define SIZE_3_BYTES        3
#define SIZE_4_BYTES        4
#define SIZE_6_BYTES        6
#define SIZE_8_BYTES        8
#define SIZE_16_BYTES       16
#define SIZE_32_BYTES       32
#define SIZE_64_BYTES       64
#define SIZE_192_BYTES      192

#define SIZE_UUID           SIZE_16_BYTES
#define SIZE_PUB_KEY        SIZE_192_BYTES /* 1536 BITS */

#ifdef MULTIAP
#define BUF_SIZE_1536_BITS	192
#define txt  "Wi-Fi Easy and Secure Key Derivation"
#define KDF_KEY_BITS            640

/* Flags for Broadcom specific MultiAP Vendor extension subelement */
#define WLCFG_WPS_MAP_BSS_GUEST           I5_BIT(7)
#define WLCFG_WPS_MAP_BSS_CLOSED          I5_BIT(6)
#define WLCFG_WPS_MAP_BSS_BLOCK_STA_ON_BH I5_BIT(5)
#define WLCFG_WPS_MAP_BSS_DISABLED        I5_BIT(4)
#define WLCFG_WPS_MAP_BSS_ISOLATE         I5_BIT(3)
#define WLCFG_WPS_MAP_BSS_MRSNO           I5_BIT(2)         /* MRSNO enabled on a BSS */

/* Flags2 for Broadcom Vednor Specific data in IEEE1905 WSC M2 message */
#define WLCFG_WPS_VS_MLO_EHT_VALID      I5_BIT(0)  /* Bit 0: Valid flag, indicates next two bits are valid */
#define WLCFG_WPS_VS_BSS_MLO_ENABLE     I5_BIT(1)  /* Bit 1: Enable MLO if set */
#define WLCFG_WPS_VS_BSS_EHT_ENABLE     I5_BIT(2)  /* Bit 2: Enable EHT if set */

#define WLCFG_WPS_MAP_BCM_VENDOR_EXT_ID         "\x00\x10\x18"
#define WLCFG_WPS_MAP_SUBID_BCM_VENDOR_EXT_ATTR 0x01
#define WLCFG_WPS_VER_SUBID_BCM_VENDOR_EXT_ATTR 0x02  /* For sending version */
#define WLCFG_WPS_FBT_SUBID_BCM_VENDOR_EXT_ATTR 0x03  /* For sending FBT data */
#define WLCFG_WPS_FLAGS2_SUBID_BCM_VENDOR_EXT_ATTR 0x04  /* For sending flags2 */
#define WLCFG_WPS_MKEY_SUBID_BCM_VENDOR_EXT_ATTR 0x05  /* For sending the master shared key. Carried
                                                        * inside the encrypted+authenticated M2
                                                        * settings (controller -> agent only)
                                                        */

/* These flags are sent in broadcoms vendor extension attribute
 * version(WLCFG_WPS_VER_SUBID_BCM_VENDOR_EXT_ATTR). This flags indicate the features(bug fixes)
 * it supports
 */
#define WLCFG_VNDR_VERSION_FLAGS_OUI_PARSE_IN_M2  I5_BIT(0) /* Includes Vendor OUI parse */
#define WLCFG_VNDR_VERSION_FLAGS_RESERVED         I5_BIT(1) /* Reserved flags */
#define WLCFG_VNDR_VERSION_FLAGS_CTRL_CHAN_SELECT I5_BIT(2) /* Channel selection with control channel */
#define WLCFG_VNDR_VERSION_FLAGS_GEN_REQ_CAPAB    I5_BIT(3) /* Agent Capable to Send Generic Req */
#define WLCFG_VNDR_VERSION_FLAGS_SEND_MASTER_KEY  I5_BIT(4) /* Agent Capable to receive Master Key */

#define I5_WSC_IS_M8(x)  (x == WPS_ID_MESSAGE_M8)
#define I5_WSC_IS_M2(x)  (x == WPS_ID_MESSAGE_M2)
#define I5_WSC_MSG_TYPE_STR(x)  (I5_WSC_IS_M8(x) ? "M8" : (I5_WSC_IS_M2(x) ? "M2" : "Unknown"))

#define WPS_ID_BSS_INDEX    0x1BBC

#define EHT_ENAB 0x01

/* RSNE IE Types */
typedef enum {
  I5_WLCFG_RSNE,  /* RSNE element */
  I5_WLCFG_RSNEO, /* RSNE Override element */
  I5_WLCFG_RSNEO2 /* RSNE Override 2 element */
} i5_wlcfg_rsne_type_t;

// Structure to fetch the data from wsc msgs.
typedef struct {
  unsigned char MapFlags; // Mapflags indicating fronthaul/backhaul.
  unsigned char band; // Band indicating 2G/5G/6G
  unsigned int flags; // Interface specific flags.
} i5_wlcfg_data_t;

// Callback function to enable owe transition mode on agent device.
static void i5WlCfgOweTransitionTimerCb(void *arg);

static uint8 DH_P_VALUE[BUF_SIZE_1536_BITS] =
{
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xC9, 0x0F, 0xDA, 0xA2, 0x21, 0x68, 0xC2, 0x34,
        0xC4, 0xC6, 0x62, 0x8B, 0x80, 0xDC, 0x1C, 0xD1,
        0x29, 0x02, 0x4E, 0x08, 0x8A, 0x67, 0xCC, 0x74,
        0x02, 0x0B, 0xBE, 0xA6, 0x3B, 0x13, 0x9B, 0x22,
        0x51, 0x4A, 0x08, 0x79, 0x8E, 0x34, 0x04, 0xDD,
        0xEF, 0x95, 0x19, 0xB3, 0xCD, 0x3A, 0x43, 0x1B,
        0x30, 0x2B, 0x0A, 0x6D, 0xF2, 0x5F, 0x14, 0x37,
        0x4F, 0xE1, 0x35, 0x6D, 0x6D, 0x51, 0xC2, 0x45,
        0xE4, 0x85, 0xB5, 0x76, 0x62, 0x5E, 0x7E, 0xC6,
        0xF4, 0x4C, 0x42, 0xE9, 0xA6, 0x37, 0xED, 0x6B,
        0x0B, 0xFF, 0x5C, 0xB6, 0xF4, 0x06, 0xB7, 0xED,
        0xEE, 0x38, 0x6B, 0xFB, 0x5A, 0x89, 0x9F, 0xA5,
        0xAE, 0x9F, 0x24, 0x11, 0x7C, 0x4B, 0x1F, 0xE6,
        0x49, 0x28, 0x66, 0x51, 0xEC, 0xE4, 0x5B, 0x3D,
        0xC2, 0x00, 0x7C, 0xB8, 0xA1, 0x63, 0xBF, 0x05,
        0x98, 0xDA, 0x48, 0x36, 0x1C, 0x55, 0xD3, 0x9A,
        0x69, 0x16, 0x3F, 0xA8, 0xFD, 0x24, 0xCF, 0x5F,
        0x83, 0x65, 0x5D, 0x23, 0xDC, 0xA3, 0xAD, 0x96,
        0x1C, 0x62, 0xF3, 0x56, 0x20, 0x85, 0x52, 0xBB,
        0x9E, 0xD5, 0x29, 0x07, 0x70, 0x96, 0x96, 0x6D,
        0x67, 0x0C, 0x35, 0x4E, 0x4A, 0xBC, 0x98, 0x04,
        0xF1, 0x74, 0x6C, 0x08, 0xCA, 0x23, 0x73, 0x27,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

static uint32 DH_G_VALUE = 2;

static int wlcfg_encrypt_data(unsigned char *plain_txt, int txt_len, unsigned char *encr_key,
	unsigned char **cipherText, int *cipher_len, unsigned char *iv);
static void wlcfg_decrypt_data(unsigned char *cipher, int cipher_len, unsigned char *iv,
	unsigned char *keyWrapKey, unsigned char **plain_txt, int *plain_len);

/* Get phytype of the interface */
static int i5WlCfgGetPhyType(char *ifname, int *out_phytype);
/* Get revinfo of the interface */
static int i5WlCfgGetRevInfo(char *ifname, wlc_rev_info_t *out_rev);
/* Get g info of the interface */
static int i5WlCfgGetGInfo(char *ifname, uint32 *out_ginfo);
/* Get ht info of the interface */
static int i5WlCfgGetHtInfo(char *ifname, uint32 *out_htinfo);
/* Get vht info of the interface */
static int i5WlCfgGetVhtInfo(char *ifname, uint32 *out_vhtinfo);
/* Get he info of the interface */
static int i5WlCfgGetHeInfo(char *ifname, uint32 *out_heinfo);
/* Get eht info of the interface */
static int i5WlCfgGetEhtInfo(char *ifname, uint32 *out_ehtinfo);

extern void RAND_linux_init();
extern void bcm_RAND_bytes(unsigned char *buf, int num);
/* Remove all get BSSID timer except in pdmif */
extern void i5RemoveAllGetBSSIDTimer(i5_dm_interface_type *pdmif);
/* Create teardown dpp config response info for an interface */
static void i5WlcfgCreateInterfaceTearDownDPPConfigResponse(i5_dm_device_type *pdevice,
  i5_dm_interface_type *pdmif);
/* Check whether this BSS needs to be configured on the agent or not */
static int i5WlCIsBSSInfoValidForAgent(i5_dm_device_type *pdevice,
  ieee1905_client_bssinfo_type *bss_info, int band_in_use);
#endif	/* MULTIAP */
/* Master shared key / message authentication helper functions */
/* Load master shared key from NVRAM into i5_config.master_shared_key and set the exist flag */
int i5WlCfgLoadMasterKey(void);
/* Controller: generate (if absent) or load the master shared key, persist to NVRAM */
static int i5WlCfgGenerateOrLoadMasterKey();
/* Agent: store a master shared key received in WSC M2 into i5_config + NVRAM, set exist flag */
int i5WlCfgStoreMasterKey(const unsigned char *key);

/*
 * ===  FUNCTION  ======================================================================
 *         Name:  _i5WlcfgCtlResponse
 *  Description:  internal function to send response to i5ctl command line.
 * =====================================================================================
 */
static void _i5WlcfgCtlResponse(i5_socket_type *psock, t_I5_API_CMD_NAME cmd, char subcmd, int status, char *buf, int len)
{
    char               *pMsgBuf;
    int                 retMsgLen;
    t_I5_API_WLCFG_MSG *pRetMsg;

    if((buf!=NULL)&&len==0)
        len=strlen(buf)+1; /*  this is for for sending string case */
    retMsgLen = len + sizeof(t_I5_API_WLCFG_MSG);
    pMsgBuf = malloc(retMsgLen);
    if (NULL == pMsgBuf) {
      i5TraceError("Malloc Failed len %d\n", retMsgLen);
      return;
    }
    if((buf!=NULL) && (len>0))
    {
        memcpy(pMsgBuf + sizeof(t_I5_API_WLCFG_MSG), buf, len);
    }
    pRetMsg = (t_I5_API_WLCFG_MSG *)pMsgBuf;
    pRetMsg->subcmd = subcmd;
    pRetMsg->status = status;
    i5apiSendMessage(psock->sd, cmd, pMsgBuf, retMsgLen);
    free(pMsgBuf);
}

unsigned int i5WlCfgAreMediaTypesCompatible(unsigned short mediaType1, unsigned short mediaType2)
{
  if (mediaType1 == mediaType2) {
    return 1;
  }
  else if ((mediaType1 == I5_MEDIA_TYPE_WIFI_N24) &&
           ((mediaType2 == I5_MEDIA_TYPE_WIFI_A) || (mediaType2 == I5_MEDIA_TYPE_WIFI_B) || (mediaType2 == I5_MEDIA_TYPE_WIFI_G))
          ) {
    return 1;
  }
  else if ((mediaType2 == I5_MEDIA_TYPE_WIFI_N24) &&
           ((mediaType1 == I5_MEDIA_TYPE_WIFI_A) || (mediaType1 == I5_MEDIA_TYPE_WIFI_B) || (mediaType1 == I5_MEDIA_TYPE_WIFI_G))
          ) {
    return 1;
  }
  else if (((mediaType2 == I5_MEDIA_TYPE_WIFI_N5) && (mediaType1 == I5_MEDIA_TYPE_WIFI_AC)) ||
             ((mediaType1 == I5_MEDIA_TYPE_WIFI_N5) && (mediaType2 == I5_MEDIA_TYPE_WIFI_AC))
            ) {
    return 1;
  }
  return 0;
}

static unsigned short i5WlCfgFetchWirelessNBand(char const *ifname)
{
  char *line = NULL;

  line = i5WlCfgGetNvVal(ifname, "nband");
  if (line != NULL) {
    i5TraceInfo("nband: %s", line);
    switch(line[0]) {
      case '2':
        return I5_MEDIA_TYPE_WIFI_N24;
      case '1':
        return I5_MEDIA_TYPE_WIFI_N5;
      default:
        return I5_MEDIA_TYPE_UNKNOWN;
    }
  }

  return I5_MEDIA_TYPE_UNKNOWN;
}

/* Get wlX_ or wlX.y Prefix from OS specific interface name */
int
i5WlCfgGetPrefix(const char *ifname, char *prefix, int prefix_len)
{
	int ret = 0;
	char wl_name[I5_MAX_IFNAME];

	/* Convert eth name to wl name - returns 0 if success */
	ret = osifname_to_nvifname(ifname, wl_name, sizeof(wl_name));
	if (ret != 0) {
		i5TraceError("osifname_to_nvifname failed for %s\n\n", ifname);
		return ret;
	}

	/* Get prefix of the interface from Driver */
	if (make_wl_prefix(prefix, prefix_len, 1, wl_name) == NULL) {
		i5TraceError("failed to get prefix for %s\n\n", ifname);
		return -1;
	}
	prefix[strlen(prefix) - 1] = '\0';
	i5TraceInfo("Interface: %s, wl_name: %s, Prefix: %s\n", ifname, wl_name, prefix);

	return ret;
}

/* Get wlX_ or wlX.y_ Prefix from OS specific interface name */
int
i5WlCfgMakeWlPrefix(const char *ifname, char *prefix, int prefix_len)
{
	int ret = 0;
	char wl_name[I5_MAX_IFNAME];

	/* Convert eth name to wl name - returns 0 if success */
	ret = osifname_to_nvifname(ifname, wl_name, sizeof(wl_name));
	if (ret != 0) {
		i5TraceError("osifname_to_nvifname failed for %s\n\n", ifname);
		return ret;
	}

	/* Get prefix of the interface from Driver */
	if (make_wl_prefix(prefix, prefix_len, 1, wl_name) == NULL) {
		i5TraceError("failed to get prefix for %s\n\n", ifname);
		return -1;
	}

	i5TraceInfo("Interface: %s, wl_name: %s, Prefix: %s\n", ifname, wl_name, prefix);

	return ret;
}

/* returns : media_type on success,
 *         : I5_MEDIA_TYPE_UNKNOWN on failure
 */
unsigned short i5WlCfgFetchWirelessIfInfo(char const *ifname, unsigned char *pMediaInfo, int *pMediaLen,
                                          unsigned char *netTechOui, unsigned char *netTechVariant, unsigned char *netTechName, unsigned char *url, int sizeUrl)
{
  const char *wlName;
  char wlParentIf[I5_MAX_IFNAME];
  chanspec_t chanspec;
  wlc_rev_info_t rev = {0};
  int ret = 0, phytype;
  uint32 out_info = 0;

  if ( pMediaInfo ) {
    if ( *pMediaLen < i5TlvMediaSpecificInfoWiFi_Length ) {
      i5TraceError("invalid media info length\n");
      return I5_MEDIA_TYPE_UNKNOWN;
    }
    else {
      /* all zero media info for now */
      bzero(pMediaInfo, i5TlvMediaSpecificInfoWiFi_Length);
      *pMediaLen = i5TlvMediaSpecificInfoWiFi_Length;
    }
  }

  if ( 0 == strncmp(I5_GLUE_WLCFG_WDS_NAME_STRING, ifname, strlen(I5_GLUE_WLCFG_WL_NAME_STRING)) ) {
    strcpy(&wlParentIf[0], I5_GLUE_WLCFG_WL_NAME_STRING);
    wlParentIf[strlen(I5_GLUE_WLCFG_WL_NAME_STRING)] = ifname[strlen(I5_GLUE_WLCFG_WDS_NAME_STRING)];
    wlParentIf[strlen(I5_GLUE_WLCFG_WL_NAME_STRING) + 1] = '\0';
    i5TraceInfo("Interface: %s, wl_name: %s, Prefix: %s\n", ifname, wlParentIf, wlParentIf);
    wlName = wlParentIf;
  } else if (i5WlCfgGetPrefix(ifname, wlParentIf, sizeof(wlParentIf)) == 0) {
    wlName = wlParentIf;
  } else {
    wlName = (char *)ifname;
  }

  ret = i5WlCfgGetPhyType((char *)wlName, &phytype);
  if (ret == 1) {
    i5TraceInfo("ifname %s phytype: %d \n", ifname, phytype);
    if (phytype == WL_PHYTYPE_A) {
      return I5_MEDIA_TYPE_WIFI_A;
    }
    else if (phytype == WL_PHYTYPE_B) {
      return I5_MEDIA_TYPE_WIFI_B;
    }
    else if (phytype == WL_PHYTYPE_G) {
      return I5_MEDIA_TYPE_WIFI_G;
    }
    else if ((phytype == WL_PHYTYPE_N) ||
      (phytype == WL_PHYTYPE_HT) ||
      (phytype == WL_PHYTYPE_LP)) {
      return i5WlCfgFetchWirelessNBand(wlName);
    }
    else if (phytype == WL_PHYTYPE_AC) {
      i5WlCfgGetChanspec((char *)ifname, &chanspec);
      i5WlCfgGetRevInfo((char *)wlName, &rev);
      i5TraceInfo("ifname %s corerev %d \n", ifname, rev.corerev);
      if (rev.corerev >= 133) {
        /* As per Map R6 spec Section 6 Table 12 : MediaType as Wi-Fi 7 */
        if (i5WlCfgGetEhtInfo((char *)ifname, &out_info) && (out_info & EHT_ENAB)) {
          return I5_MEDIA_TYPE_WIFI_BE;
        } else if (i5WlCfgGetHeInfo((char *)ifname, &out_info) && out_info) {
          return I5_MEDIA_TYPE_WIFI_AX;
        } else if (i5WlCfgGetVhtInfo((char*)ifname, &out_info) && out_info) {
          return I5_MEDIA_TYPE_WIFI_AC;
        } else if (i5WlCfgGetHtInfo((char*)ifname, &out_info) && out_info) {
          if (CHSPEC_BAND(chanspec) == WL_CHANSPEC_BAND_5G) {
            return I5_MEDIA_TYPE_WIFI_N5;
          } else {
            return I5_MEDIA_TYPE_WIFI_N24;
          }
        } else {
          if (CHSPEC_BAND(chanspec) == WL_CHANSPEC_BAND_6G) {
            return I5_MEDIA_TYPE_WIFI_BE;
          } else if (CHSPEC_BAND(chanspec) == WL_CHANSPEC_BAND_5G) {
            return I5_MEDIA_TYPE_WIFI_A;
          } else { /* 2G */
            if (i5WlCfgGetGInfo((char*)ifname, &out_info) && out_info) {
              return I5_MEDIA_TYPE_WIFI_G;
            } else {
              return I5_MEDIA_TYPE_WIFI_B;
            }
          }
       }
      } else if (rev.corerev > 128) {
        /* As per Map R2 spec Section 6 Table 5 : MediaType as Wi-Fi 6 */
        if (i5WlCfgGetEhtInfo((char *)ifname, &out_info) && (out_info & EHT_ENAB)) {
          i5TraceError("ifname %s, corerev err, return default\n", ifname);
          return I5_MEDIA_TYPE_WIFI_BE;
        }
        if (i5WlCfgGetHeInfo((char *)ifname, &out_info) && out_info) {
          return I5_MEDIA_TYPE_WIFI_AX;
        } else if (i5WlCfgGetVhtInfo((char*)ifname, &out_info) && out_info) {
          return I5_MEDIA_TYPE_WIFI_AC;
        } else if (i5WlCfgGetHtInfo((char*)ifname, &out_info) && out_info) {
          if (CHSPEC_BAND(chanspec) == WL_CHANSPEC_BAND_5G) {
            return I5_MEDIA_TYPE_WIFI_N5;
          } else {
            return I5_MEDIA_TYPE_WIFI_N24;
          }
        } else {
          if (CHSPEC_BAND(chanspec) == WL_CHANSPEC_BAND_6G) {
            return I5_MEDIA_TYPE_WIFI_BE;
          } else if (CHSPEC_BAND(chanspec) == WL_CHANSPEC_BAND_5G) {
            return I5_MEDIA_TYPE_WIFI_A;
          } else { /* 2G */
            if (i5WlCfgGetGInfo((char*)ifname, &out_info) && out_info) {
              return I5_MEDIA_TYPE_WIFI_G;
            } else {
              return I5_MEDIA_TYPE_WIFI_B;
            }
          }
        }
      } else if (CHSPEC_BAND(chanspec) == WL_CHANSPEC_BAND_5G) {
        if (i5WlCfgGetVhtInfo((char*)ifname, &out_info) && out_info) {
          return I5_MEDIA_TYPE_WIFI_AC;
        } else if (i5WlCfgGetHtInfo((char*)ifname, &out_info) && out_info) {
          return I5_MEDIA_TYPE_WIFI_N5;
        } else {
          return I5_MEDIA_TYPE_WIFI_A;
        }
      } else { /* 2G */
        if (i5WlCfgGetVhtInfo((char*)ifname, &out_info) && out_info) {
          return I5_MEDIA_TYPE_WIFI_AC;
        } else if (i5WlCfgGetHtInfo((char*)ifname, &out_info) && out_info) {
          return I5_MEDIA_TYPE_WIFI_N24;
        } else {
          if (i5WlCfgGetGInfo((char*)ifname, &out_info) && out_info) {
            return I5_MEDIA_TYPE_WIFI_G;
          } else {
            return I5_MEDIA_TYPE_WIFI_B;
          }
        }
      }
    }
    /* The codes for AD and AF, supported by 1905, are not supported in wldefs.h
    } else if (strncmp(line,WL_PHY_TYPE_AD,1)) {
      return I5_MEDIA_TYPE_WIFI_AD;
    } else if (strncmp(line,WL_PHY_TYPE_AF,1)) {
        return I5_MEDIA_TYPE_WIFI_AF;
    } */
    return I5_MEDIA_TYPE_UNKNOWN;
  }
  return I5_MEDIA_TYPE_UNKNOWN;
}

char *i5WlcfgGetWlParentInterface(char const *ifname, char *wlParentIf)
{
  /* if ifname matches the wds string then we want to return the wl name string plus the wlindex
     (first number after name string) - ifname = wdsx.y, return wlx */
  if ( 0 == strncmp(I5_GLUE_WLCFG_WDS_NAME_STRING, ifname, strlen(I5_GLUE_WLCFG_WDS_NAME_STRING)) ) {
    snprintf(wlParentIf, I5_MAX_IFNAME, "%s%c", I5_GLUE_WLCFG_WL_NAME_STRING, ifname[strlen(I5_GLUE_WLCFG_WDS_NAME_STRING)]);
    return wlParentIf;
  }
  else {
    if ( 0 == strncmp(I5_GLUE_WLCFG_WL_NAME_STRING, ifname, strlen(I5_GLUE_WLCFG_WL_NAME_STRING)) ) {
      return (char *)ifname;
    } else if (i5WlCfgGetPrefix(ifname, wlParentIf, I5_MAX_IFNAME) == 0) {
      i5Trace("ifname %s and wlParentIf %s\n", ifname, wlParentIf);
      return wlParentIf;
    }
    else {
      return NULL;
    }
  }
}

char *i5WlcfgGetIfnameFromWlParent(const char *wlParent)
{
  char cmd[256];
  char *ifname;

  sprintf(cmd, "%s_ifname", wlParent);
  ifname = nvram_safe_get(cmd);
  return ifname;
}

int i5WlCfgGetWdsMacFromName(char const *ifname, char *macString, int maxLen)
{
  char const *wdsIdxStr;
  int         wlIndex;
  int         wdsIndex;
  char       *endptr;
  /* format is <name><wlidx>.<wdsidx> */
  if ( 0 == strncmp(I5_GLUE_WLCFG_WDS_NAME_STRING, ifname, strlen(I5_GLUE_WLCFG_WDS_NAME_STRING)) ) {
    int i;
    char cmdStr[256] = "";

    /* find first digit in string */
    for ( i = 0; i < strlen(ifname); i++ )
    {
       if ( isdigit(ifname[i]) ) {
         break;
       }
    }

    if ( i == strlen(ifname) ) {
      return -1;
    }

    wdsIdxStr = strstr(ifname, ".");
    if ( NULL == wdsIdxStr ) {
      return -1;
    }

    errno = 0;
    wlIndex = strtol(&ifname[i], &endptr, 10);
    if ( (errno != 0) || (endptr == &ifname[i])) {
      return -1;
    }

    errno = 0;
    wdsIndex = strtol(&wdsIdxStr[1], &endptr, 10);
    if ( (errno != 0) || (endptr == wdsIdxStr)) {
      return -1;
    }

    snprintf(cmdStr, sizeof(cmdStr), "wl -i %s%d wds > /tmp/wlwds", I5_GLUE_WLCFG_WL_NAME_STRING, wlIndex);
    system(cmdStr);
    return i5InterfaceSearchFileForIndex("/tmp/wlwds", wdsIndex, macString, maxLen);
  }
  return -1;
}

unsigned int i5WlCfgIsApConfigured(char const *ifname)
{
    i5_dm_device_type *pdevice = i5DmGetSelfDevice();

    if ( pdevice != NULL )
    {
        if (I5_IS_REGISTRAR(i5_config.flags))
        {
            return 1;
        }
        else
        {
            i5_dm_interface_type *pinterface = pdevice->interface_list.ll.next;
            while ( pinterface )
            {
                if ( 0 == strcmp(pinterface->wlParentName, ifname) )
                {
                    if ( pinterface->isConfigured )
                    {
                        return 1;
                    }
                    break;
                }
                pinterface = pinterface->ll.next;
            }
        }
    }
    return 0;
}

#ifdef MULTIAP

/* Check if the AL MAC address present in the BSS info table which the controller has */
int i5WlCfgIsALMACPresentInControllerTable(unsigned char *al_mac)
{
  ieee1905_client_bssinfo_type *list;

  foreach_iglist_item(list, ieee1905_client_bssinfo_type, i5_config.client_bssinfo_list) {
    if (memcmp(list->ALID, al_mac, sizeof(list->ALID)) == 0) {
      return 1;
    }
  }

  return 0;
}

/* Returns client bss info object matching bss_name from bss info table */
static ieee1905_client_bssinfo_type* i5WlCfgFindBssMatchingBssName(char *bss_name)
{
  ieee1905_client_bssinfo_type *list;

  foreach_iglist_item(list, ieee1905_client_bssinfo_type, i5_config.client_bssinfo_list) {
    if (strncmp(list->bss_name, bss_name, sizeof(list->bss_name)) == 0) {
      return list;
    }
  }

  return NULL;
}

/* Calls the function to create and send M1 */
static int i5WlCfgCreateAndSendM1(i5_dm_device_type *pdeviceController,
  unsigned int freqband, unsigned char *ifr_mac)
{
  unsigned int random_val = 0;

  /* Fetch M1 from Wireless */
  i5Trace("freqband[%d] RadioMAC "I5_MAC_DELIM_FMT" Fetch M1\n", freqband, I5_MAC_PRM(ifr_mac));
  /* Agent Reset Stored M1 Data */
  i5DmM1StoredDataReset();

  if (Wlcfg_proto_create_m1(freqband) == 0) {
    i5TraceError("freqband[%d] RadioMAC "I5_MAC_DELIM_FMT" Fetch M1 Failed\n", freqband,
      I5_MAC_PRM(ifr_mac));
    return -1;
  }

  i5Trace("Send M1 freqband[%d] RadioMAC "I5_MAC_DELIM_FMT"\n", freqband, I5_MAC_PRM(ifr_mac));

  i5MessageApAutoconfigurationWscM1Send(pdeviceController, ifr_mac);

  if (i5_config.ptmrWSCOrConfigReq) {
    i5TimerFree(i5_config.ptmrWSCOrConfigReq);
    i5_config.ptmrWSCOrConfigReq = NULL;
  }

  /* Create timer after sending M1. If the M2 is not received within the timeout, send M1 for
   * other unconfigured interface
   */
  if (i5_config.m1_max_timeout) {
    bcm_RAND_bytes((unsigned char *)&random_val, sizeof(random_val));
    random_val = random_val % I5_SEC_MSEC(i5_config.m1_max_timeout);
  }
  i5Trace("Backoff %u ms\n", random_val);

  i5_config.ptmrWSCOrConfigReq = i5TimerNew(I5_MESSAGE_MIN_M1_M2_WAITING_MSEC + random_val,
    i5WlCfgMultiApWSCOrBSSConfigReqTimeout, NULL);

  if (i5_config.ptmrWSCOrConfigReq == NULL) {
    i5TraceError("Failed to create WSC/Config Request timer. Memory allocation failed\n");
    return -1;
  }
  return 0;
}

/* Sends M1 for the unconfigured radio */
int i5WlCfgSendM1ForUnConfiguredRadio(i5_dm_device_type *pdeviceController)
{
  i5_dm_device_type *pdevice = i5DmGetSelfDevice();
  i5_dm_interface_type *pinterface = NULL, *pdmMainLinkIf = NULL;
  unsigned int freqband;

  if ((pdevice == NULL) || (pdeviceController == NULL)) {
    return -1;
  }

configstart:
  if (i5DmIsAllInterfacesConfigured()) {
    i5Trace("All the interfaces are configured\n");
    return 0;
  }

  /* First send M1 for the Main MLO link */
  pdmMainLinkIf = i5DmFindMainMLOLinkInterface();
  if (pdmMainLinkIf && !pdmMainLinkIf->isConfigured) {
    i5TraceInfo("Send M1 from Main link ["I5_MAC_DELIM_FMT"] first\n",
      I5_MAC_PRM(pdmMainLinkIf->InterfaceId));
    pinterface = pdmMainLinkIf;
    goto sendm1;
  }

  i5Trace("curWSCMac["I5_MAC_DELIM_FMT"] Config START with controller["I5_MAC_DELIM_FMT"]\n",
    I5_MAC_PRM(i5_config.curWSCMac), I5_MAC_PRM(pdeviceController->DeviceId));

  for (pinterface = pdevice->interface_list.ll.next; pinterface; pinterface = pinterface->ll.next) {
    /* For wireless interface */
    if (!I5_IS_IFR_WIRELESS(pinterface->flags)) {
	    continue;
    }
    /* If the MAC is NULL and if its not configured send M1 for this radio */
    if (i5DmIsMacNull(i5_config.curWSCMac)) {
      if (!pinterface->isConfigured) {
        /* Interface is not configured so M1 has to be sent for this interface */
        break;
      }
    } else if (memcmp(i5_config.curWSCMac, pinterface->InterfaceId,
      sizeof(i5_config.curWSCMac)) == 0) {
      /* Current WSC M1 has sent for this interface so, choose next interface to send M1 */
      continue;
    } else if (!pinterface->isConfigured) {
      /* Interface is not configured so M1 has to be sent for this interface */
      break;
    }
  }

sendm1:
  if (pinterface) {
    i5Trace("curWSCMac["I5_MAC_DELIM_FMT"] and Interface["I5_MAC_DELIM_FMT"] is not configured\n",
            I5_MAC_PRM(i5_config.curWSCMac), I5_MAC_PRM(pinterface->InterfaceId));
    freqband = pinterface->band;
    if (freqband & BAND_2G) {
      freqband = MAP_WPS_RFBAND_24GHZ;
      i5Trace("freqband[%d] for "I5_MAC_DELIM_FMT" \n",freqband, I5_MAC_PRM(pinterface->InterfaceId));
    } else if (freqband & (BAND_5GL | BAND_5GH)) {
      freqband = MAP_WPS_RFBAND_5GHZ;
      i5Trace("freqband[%d] for "I5_MAC_DELIM_FMT" \n",freqband, I5_MAC_PRM(pinterface->InterfaceId));
    } else if (freqband & BAND_6G) {
      freqband = MAP_WPS_RFBAND_6GHZ;
      i5Trace("freqband[%d] for "I5_MAC_DELIM_FMT" \n",freqband, I5_MAC_PRM(pinterface->InterfaceId));
    }

   memcpy(i5_config.curWSCMac, pinterface->InterfaceId, sizeof(i5_config.curWSCMac));
   if (i5WlCfgCreateAndSendM1(pdeviceController, freqband, pinterface->InterfaceId) != 0) {
     i5TraceError("Failed to create and send M1 for interface ["I5_MAC_DELIM_FMT"]. Skipping this interface\n",
                     I5_MAC_PRM(pinterface->InterfaceId));
     bzero(i5_config.curWSCMac, sizeof(i5_config.curWSCMac));
     goto configstart;
   }
  } else {
    i5Trace("curWSCMac["I5_MAC_DELIM_FMT"] and pinterface is NULL so continue\n",
            I5_MAC_PRM(i5_config.curWSCMac));
    bzero(i5_config.curWSCMac, sizeof(i5_config.curWSCMac));
    goto configstart;
  }

  return 0;
}

/* Process the Ap autoconfiguration search and response */
int i5WlCfgProcessAPAutoConfigSearch(i5_message_type *pmsg, unsigned int freqband,
  unsigned char *searcher_al_mac_address, i5_dpp_chirp_value_t *dpp_chirp)
{
  i5_dm_device_type *pdevice = pmsg->pDevice;
  i5_dm_device_type *selfDevice;

  if (I5_IS_MULTIAP_CONTROLLER(i5_config.flags) && !I5_IS_START_MESSAGE(i5_config.flags)) {
      i5TraceDirPrint("Ignoring autoconfig search msg processing from device["I5_MAC_DELIM_FMT"] "
         "since messaging is not started\n", I5_MAC_PRM(searcher_al_mac_address));
      return 0;
  }

  selfDevice = i5DmGetSelfDevice();

  i5Trace("MessageType[%d] Registrar[%d] freqband[%d]\n", i5MessageTypeGet(pmsg),
    I5_IS_REGISTRAR(i5_config.flags), freqband);

  /* If registrar process the AP-autoconfiguration search message recieved from agent */
  if (I5_IS_REGISTRAR(i5_config.flags)) {
    i5_dpp_chirp_value_t *peer_dpp_chirp = NULL;
    int peer_bi_id = 0;

    /* If the device is not discovered yet, send topology query find */
    if (pdevice == NULL) {
      i5MessageTopologyQuerySend(pmsg->psock, searcher_al_mac_address, pdevice);
      i5Trace("Even though Device["I5_MAC_DELIM_FMT"] Not detected, send search response.\n",
        I5_MAC_PRM(searcher_al_mac_address));
    }

    if (dpp_chirp && dpp_chirp->hash && dpp_chirp->hash_len &&
      i5_config.cbs.process_ap_auto_config_search_chirp) {
      peer_bi_id = i5_config.cbs.process_ap_auto_config_search_chirp(dpp_chirp, searcher_al_mac_address);
        i5Trace("Controller %s Found Peer Bootstrap ID[%d] matching with DPP Chirp Value of "
          "Agent["I5_MAC_DELIM_FMT"] in its Bootstrap List : Fields: Flags[0x%x] Hash Length[%d]\n",
        (peer_bi_id ? "" : "NOT"), peer_bi_id, I5_MAC_PRM(searcher_al_mac_address),
        dpp_chirp->flags, dpp_chirp->hash_len);
      peer_dpp_chirp = (peer_bi_id ? dpp_chirp : NULL);
    }

    i5MessageApAutoconfigurationResponseSend(pmsg, freqband, searcher_al_mac_address, peer_dpp_chirp);
  } else {
    i5_dm_interface_type *pdmif;
    i5_dpp_chirp_value_t *recv_dpp_chirp = NULL;
    i5_socket_type *pctrlsock = NULL;

    if (i5_config.ptmrApSearch) {
      i5TimerFree(i5_config.ptmrApSearch);
      i5_config.ptmrApSearch = NULL;
    }

    pdmif = i5DmInterfaceFind(selfDevice, pmsg->psock->u.sll.mac_address);
    if (pdmif) {
      if (I5_IS_IFR_WIRELESS(pdmif->flags)) {
        i5Trace("Bakchaul interface %s ["I5_MAC_DELIM_FMT"] is wireless."
          "Enable Backhaul STA roaming\n", pdmif->ifname, I5_MAC_PRM(pdmif->InterfaceId));
        if (i5_config.cbs.set_bh_sta_params) {
          i5_config.cbs.set_bh_sta_params(IEEE1905_BH_STA_ROAM_ENAB_VAP_FOLLOW, pdmif);
        }
        nvram_set(I5_WLCFG_NVRAM_AGENT_ACTIVE_BH_TYPE, "wireless");
        I5_TOPO_SET_BH_TYPE_WIRELESS(&i5_dm_network_topology);
      } else {
        /* Remove all get BSSID timer */
        i5RemoveAllGetBSSIDTimer(NULL);
        i5Trace("Bakchaul interface %s ["I5_MAC_DELIM_FMT"] is not wireless."
          "Disable Backhaul STA roaming\n", pdmif->ifname, I5_MAC_PRM(pdmif->InterfaceId));
        if (i5_config.cbs.set_bh_sta_params) {
          i5_config.cbs.set_bh_sta_params(IEEE1905_BH_STA_ROAM_DISB_VAP_UP, NULL);
        }
        nvram_set(I5_WLCFG_NVRAM_AGENT_ACTIVE_BH_TYPE, "wire");
        I5_TOPO_UNSET_BH_TYPE_WIRELESS(&i5_dm_network_topology);
      }
    }

    /* DPP Chirp TLV values sent by Controller recv by Agent */
    recv_dpp_chirp = ((dpp_chirp && dpp_chirp->hash && dpp_chirp->hash_len) ? dpp_chirp : NULL);

    /* Set controller psock */
    if (pdevice != NULL) {
      pdevice->psock = pmsg->psock;
    }

    /* In case Agent NOT received DPP Chirp AND If Controller is found already,
     * or self device is Controller, don't continue */
    if ((!recv_dpp_chirp && I5_IS_CONTROLLER_FOUND(i5_config.flags)) ||
      I5_IS_MULTIAP_CONTROLLER(i5_config.flags)) {
      return 0;
    }

    /* If agent process the AP-autoconfiguration response from controller update controller found
     * flag and update controller device pointer & Local Interface with Controller */
    i5_config.flags |= I5_CONFIG_FLAG_CONTROLLER_FOUND;
    i5_dm_network_topology.currentControllerDevice = pdevice;
    pctrlsock = (i5_socket_type *)pdevice->psock;
    eacopy(pctrlsock->u.sll.mac_address, i5_dm_network_topology.upstream_lcif);

   /* Callback to inform auto configuration response received */
    if (i5_config.cbs.ap_auto_config_resp) {
      i5_config.cbs.ap_auto_config_resp(pdevice, recv_dpp_chirp);
    }
  }

  return 0;
}

/* Timeout after sending M1 */
void i5WlCfgMultiApWSCOrBSSConfigReqTimeout(void *arg)
{
  i5_dm_device_type *pdeviceController;
  i5Trace("Multi AP %s Timeout\n",
    (I5_IS_ACCEPT_RECONFIG_TRIGGER(i5_config.flags) ? "BSS Configuration Request" : "WSC"));

  if (i5_config.ptmrWSCOrConfigReq != NULL ) {
    i5TimerFree(i5_config.ptmrWSCOrConfigReq);
    i5_config.ptmrWSCOrConfigReq = NULL;
  }

  /* Set the currently sent M1 to NULL. So that it should not accept */
  bzero(i5_config.curWSCMac, sizeof(i5_config.curWSCMac));

  if (arg == NULL) {
    pdeviceController = i5DmFindController();
  } else {
    pdeviceController = (i5_dm_device_type *)arg;
  }

  i5_config.n_wsc_m1_timeout++;

  if (pdeviceController == NULL || pdeviceController->psock == NULL) {
    /* Controller not found search again */
    i5WlCfgMultiApControllerSearch(NULL);

    return;
  } else if (i5_config.n_wsc_m1_timeout_thld > 0 &&
      i5_config.n_wsc_m1_timeout > i5_config.n_wsc_m1_timeout_thld) {
    /* If WSC M1 timeout exceeds map_wsc_m1_timeout_thld nvram, fallback to AutoConfigSearch. */
    i5TraceError("WSC M1 timed out %d times. Remove Controller and fall back to "
      "autoconfig search.\n", i5_config.n_wsc_m1_timeout);

    i5DmDeviceFree(pdeviceController);
    i5_config.n_wsc_m1_timeout = 0;
    i5WlCfgMultiApControllerSearch(NULL);

    return;
  }

  if (I5_IS_ACCEPT_RECONFIG_TRIGGER(i5_config.flags)) {
    /* Controller found send BSS configuration request */
    i5MessageBSSConfigurationRequestSend(pdeviceController->psock, pdeviceController->DeviceId);
  } else {
    /* Controller found send M1 */
    if (i5WlCfgSendM1ForUnConfiguredRadio(pdeviceController) != 0) {
      i5TraceError("Failed to send M1 for unconfigured radio. Timer timeout handling may be incomplete\n");
    }
  }
}

/* Generate M8 for the backhaul STA from backhaul BSS details */
static int i5WlCfgGenerateM8(i5_m1_parsed_data_t *parsed_m1_data, i5_dm_device_type *pdevice)
{
  bool found = FALSE;
  ieee1905_client_bssinfo_type *bss_info = NULL;

  /* If the M8_bSTA_Reconfiguration bit is not in the AP Capability TLV from agent, don't send
   * M8 in 1905 AP-Autoconfiguration WSC message
   */
  if (!(pdevice->BasicCaps & IEEE1905_AP_CAPS_FLAGS_M8_BSTA_RECONFIG)) {
    i5TraceInfo("M8_bSTA_Reconfiguration bit is not set in device["I5_MAC_DELIM_FMT"]\n",
      I5_MAC_PRM(pdevice->DeviceId));
    return 0;
  }

  /* Find the fist backahul BSS from BSS list */
  foreach_iglist_item(bss_info, ieee1905_client_bssinfo_type, i5_config.client_bssinfo_list) {
    if (I5_IS_BSS_BACKHAUL(bss_info->map_flag)) {
      found = TRUE;
      break;
    }
  }

  /* If backhaul BSS found, then create a M8. The created M8 will be there in i5_config.m2_list
   * along with the M2s
   */
  if (found && bss_info) {
    i5Trace("M8 For device["I5_MAC_DELIM_FMT"] ssid_len[%d] ssid[%s] auth[0x%x] "
        "encr[0x%x]\n",
        I5_MAC_PRM(pdevice->DeviceId), bss_info->ssid.SSID_len,
        bss_info->ssid.SSID, bss_info->AuthType, bss_info->EncryptType);
    return Wlcfg_proto_create_m2(BAND_INV, parsed_m1_data, bss_info, pdevice, WPS_ID_MESSAGE_M8);
  }

  return 0;
}

/* Generate all M2 from BSS info table based on the radio capability supported */
static int i5WlCfgGenerateAllM2s(unsigned char *almac, ieee1905_radio_caps_type *RadioCaps,
  unsigned int wcs_band, unsigned char *m1, int m1_len, i5_wlcfg_data_t *out_data,
  i5_dm_device_type *pdevice, unsigned char *radioMac)
{
  ieee1905_client_bssinfo_type *list;
  unsigned char count;
  unsigned char tmpALMac[MAC_ADDR_LEN], found = 0;
  int band_in_use;
  i5_m1_parsed_data_t parsed_m1_data;
  char bssidx = 0;

  out_data->band = BAND_INV;
  if (!RadioCaps->Valid) {
    i5TraceError("RadioCaps not valid\n");
    return 0;
  }

  /* Number of Operating classes supported for the radio */
  count = RadioCaps->List ? RadioCaps->List[0] : 0;
  if (count <= 0) {
    i5TraceError("Operating classes supported for this radio is 0\n");
    return 0;
  }

  out_data->band = band_in_use = ieee1905_get_band_from_radiocaps(RadioCaps);
  i5TraceInfo("band from radiocaps: 0x%x\n", band_in_use);

  if (band_in_use == BAND_INV) {
    i5TraceError("Failed to get band from Radio capabilities\n");
    return 0;
  }

  /* Just to handle the case where the BSS info for agent is not specified. In that case
   * Try to provide the default set
   */
  if (!i5WlCfgIsALMACPresentInControllerTable(almac)) {
    bzero(tmpALMac, sizeof(tmpALMac));
  } else {
    eacopy(almac, tmpALMac);
  }

  /* Parse M1 Message and store Information in a Structure */
  bzero(&parsed_m1_data, sizeof(parsed_m1_data));
  parsed_m1_data.m1 = m1;
  parsed_m1_data.m1_len = m1_len;
  if (Wlcfg_parse_m1(&parsed_m1_data) != 1) {
    i5TraceError("Failed to parse WSC M1 Message Data\n");
    goto end;
  }

  /* Check the agent teardown device flag, if set then send
   * teardown set to 1 in the M2 response message
   * from the Controller to agent device to not onboard
   */
  if (I5_IS_MAP_AGENT_TEARDOWN(pdevice->flags)) {
    i5WlcfgCreateTearDownM2(wcs_band, &parsed_m1_data, pdevice);
    i5Trace("TearDown M2 created for device ["I5_MAC_DELIM_FMT"], M2 count=%d\n",
      I5_MAC_PRM(pdevice->DeviceId), i5_config.m2_count);
    goto end;
  }

  /* For each BSS info in controller table check the matching AL MAC address */
  foreach_iglist_item(list, ieee1905_client_bssinfo_type,
    i5_config.client_bssinfo_list) {
    unsigned short AuthType = 0, EncrType = 0;

    i5TraceInfo("Bss Info: ALID["I5_MAC_DELIM_FMT"] band_flag: [0x%x]\n",
      I5_MAC_PRM(list->ALID), list->band_flag);
    /* Check whether this BSS needs to be configured on the agent or not */
    if (!i5WlCIsBSSInfoValidForAgent(pdevice, list, band_in_use)) {
     continue;
    }

    /* If the MAX BSS supported exceeds stop it */
    if (i5_config.m2_count >= RadioCaps->maxBSSSupported) {
      goto end;
    }

    if (memcmp(list->ALID, tmpALMac, sizeof(list->ALID)) == 0) {
      /* for owe transition case in the M2 provide owe bss in open security */
      if ((list->AuthType == IEEE1905_AUTH_INVALID) &&
        (list->owe_transition_bss_name[0] != '\0')) {
        AuthType = list->AuthType;
        EncrType = list->EncryptType;
        list->AuthType = IEEE1905_AUTH_OPEN;
        list->EncryptType = IEEE1905_ENCR_NONE;
        out_data->flags |= I5_FLAG_IFR_OWE_TRANS_ENAB;
      }

      i5Trace("M2 For ALID["I5_MAC_DELIM_FMT"] band_flag[0x%x] ssid_len[%d] ssid[%s] auth[0x%x] "
        "encr[0x%x] map_flag[0x%x]\n",
        I5_MAC_PRM(list->ALID), list->band_flag, list->ssid.SSID_len,
        list->ssid.SSID, list->AuthType, list->EncryptType, list->map_flag);

      found = 1;
      list->bssidx = bssidx;
      if (Wlcfg_proto_create_m2(wcs_band, &parsed_m1_data, list, pdevice, WPS_ID_MESSAGE_M2) == 1) {
        out_data->MapFlags |= list->map_flag;
        i5Trace("band[%d] M2 Created Total[%d] ifrMapFlags[0x%x] bssidx %d\n", list->band_flag,
          i5_config.m2_count, out_data->MapFlags, bssidx);

        if ((pdevice->BasicCaps & IEEE1905_AP_CAPS_FLAGS_RSNO) &&
          (list->AuthType != IEEE1905_AUTH_OPEN)) {
          unsigned char *security_ie = NULL;
          unsigned short security_ie_len = 0;
          unsigned char bss_adv_config_flag = 0;
          list->current_band = out_data->band;
          (void)i5WlCfgEncodeSecurityIe(list, &security_ie, &security_ie_len);
          ieee1905_update_rsn_params_obj_to_list(radioMac, NULL, bssidx,
            security_ie, security_ie_len);
          if (!list->Closed) {
            bss_adv_config_flag |= I5_BSS_ADV_CFG_SSID_ADVERTISEMENT;
          }
          (void)ieee1905_update_adv_config_to_rsn_params_obj_list(radioMac, NULL,
            bssidx, bss_adv_config_flag);
          free(security_ie);
        }

        bssidx++;
      }

      // Restore AuthType
      if (AuthType || EncrType) {
        list->AuthType = AuthType;
        list->EncryptType = EncrType;
      }
    }
  }

  /* Generate M8. Do not generate for certification tests */
  if (!I5_IS_MAP_CERT(i5_config.flags)) {
    (void)i5WlCfgGenerateM8(&parsed_m1_data, pdevice);
  }

  /* If no BSS is matching send Tear down for this radio */
  if (!found) {
    i5WlcfgCreateTearDownM2(wcs_band, &parsed_m1_data, pdevice);
    i5Trace("TearDown M2 created for device ["I5_MAC_DELIM_FMT"], M2 count=%d\n",
      I5_MAC_PRM(pdevice->DeviceId), i5_config.m2_count);
  }

end:
  if (parsed_m1_data.m1_pubkey) {
    free(parsed_m1_data.m1_pubkey);
    parsed_m1_data.m1_pubkey = NULL;
  }
  return i5_config.m2_count;
}

/* Process the Ap autoconfiguration WSC M1 message */
int i5WlCfgProcessAPAutoConfigWSCM1(i5_message_type *pmsg, i5_dm_device_type *pdevice,
  unsigned char *pWscData, int wscDataLen, unsigned char *radioMac,
  ieee1905_radio_caps_type *RadioCaps)
{
  int msgType;
  wsc_data_t wscDetails;
  i5_dm_interface_type *pdmif;
  i5_wlcfg_data_t wsc_data = {0};

  if ((pmsg == NULL) || (pWscData == NULL) || (RadioCaps == NULL)) {
    i5TraceInfo("pmsg or WSC Data or RadioCaps empty\n");
    return -1;
  }

  msgType = i5MessageTypeGet(pmsg);
  i5Trace("MessageType[%d], Registrar[%d] radioMac[" I5_MAC_DELIM_FMT"]\n", msgType,
    I5_IS_REGISTRAR(i5_config.flags), I5_MAC_PRM(radioMac));

  if (!I5_IS_REGISTRAR(i5_config.flags)) {
    i5TraceError("Not Registrar. Dont process\n");
    return -1;
  }

  /* Check agent count to set agent teardown device flag on this agent */
  i5WlcfgCheckForTearDown(pdevice);

  wlcfg_wsc_get_data(pWscData, wscDataLen, &wscDetails, &pdevice->dev_info);

  i5DmM2ListFree();
  ieee1905_cleanup_rsn_params_obj_list();
  if (i5WlCfgGenerateAllM2s(i5MessageSrcMacAddressGet(pmsg), RadioCaps,
    wscDetails.rf_band, pWscData, wscDataLen, &wsc_data, pdevice, radioMac) > 0) {
    i5Trace("Total M2s/M8[%d] For ["I5_MAC_DELIM_FMT"] ifrMapFlags[%x]\n", i5_config.m2_count,
      I5_MAC_PRM(radioMac), wsc_data.MapFlags);
    i5MessageApAutoconfigurationWscM2Send(pmsg->psock, pdevice, radioMac);
  }

  /* Get the interface, update the band and MAP Flags */
  pdmif = i5DmInterfaceFind(pdevice, radioMac);
  if (pdmif) {
    pdmif->flags |= I5_FLAG_IFR_WIRELESS;
    pdmif->flags |= I5_FLAG_IFR_MAIN_WIRELESS;
    pdmif->band = wsc_data.band;
    pdmif->mapFlags = wsc_data.MapFlags;
    i5DmUpdateMAPFlagsFromControllerBSSTable(pdevice, pdmif);
    if (I5_IS_BSS_BACKHAUL(wsc_data.MapFlags)) {
      pdevice->bh_bss_band |= pdmif->band;
    }
    if (pdmif->MediaSpecificInfo[MAC_ADDR_LEN] & I5_MEDIA_INFO_ROLE_STA) {
      pdmif->mapFlags |= IEEE1905_MAP_FLAG_STA;
    }
    if (I5_IS_BSS_STA(pdmif->mapFlags)) {
      pdevice->bsta_band |= pdmif->band;
    }
    if (wsc_data.flags & I5_FLAG_IFR_OWE_TRANS_ENAB) {
      pdmif->flags |= I5_FLAG_IFR_OWE_TRANS_ENAB;
    }
  }

  if (i5_config.cbs.ap_configured) {
    i5_config.cbs.ap_configured(pdevice, pdmif, (int)wsc_data.band);
  }

  /* In wbd_master check M2 is sent to all the interface and configured for particular agent
   * If all interface configured, callback from master to device_update for agent.
   */
  if (i5DmIsM2SentToAllInterfaces(pdevice) && !I5_DEV_IS_UPDATED(pdevice) &&
    i5_config.cbs.device_update) {
    i5_config.cbs.device_update(pdevice);
    pdevice->dev_flags |= I5_DEV_FLAG_UPDATED;
    if (i5DmOweTransitionEnabledInAnyIfr(pdevice)) {
      if (pdevice->oweTransTimer) {
        i5TimerFree(pdevice->oweTransTimer);
      }
      pdevice->oweTransTimer = i5TimerNew(I5_MESSAGE_OWE_TRANSITION_DELAY_MSEC,
        i5WlCfgOweTransitionTimerCb, (void*)pdevice);
    }
    i5TraceInfo("send agent list to all agent devices\n");
    /* Send Agent List message for All Agent devices */
    i5WlCfgSendToAllAgentListMessage();
  }
  i5DmM2ListFree();

  return 0;
}

/* Process the Ap autoconfiguration WSC M2 message */
int i5WlCfgProcessAPAutoConfigWSCM2(i5_message_type *pmsg, unsigned char *radioMac,
  unsigned char ts_policy_flag)
{
  i5_wsc_m2_type *m2s;
  ieee1905_client_bssinfo_type *bssinfo;
  ieee1905_glist_t bssinfo_list; /* List of type ieee1905_client_bssinfo_type */
  i5_dm_device_type *pdmdev;
  i5_dm_interface_type *pdmif;
  int ret = 0, msgType;
  ieee1905_radio_caps_type *RadioCaps = NULL;
  int if_band = BAND_INV;
  ieee1905_ssid_list_type *ssid_type;
  unsigned short vlan_id;
  i5_m2_parsed_data_t parsed_m2_data;
  unsigned char *prev_m2_pubkey = NULL; /* Previous M2's Public Key */
  unsigned char prev_DHKey[SIZE_256_BITS]; /* Secret DH Key Derived fm Previous M2's Public Key */
  unsigned char wsc_msg_type;

  /* Initialize list of BSS info */
  ieee1905_glist_init(&bssinfo_list);

  bzero(&parsed_m2_data, sizeof(parsed_m2_data));

  if (i5_config.ptmrWSCOrConfigReq) {
    i5TimerFree(i5_config.ptmrWSCOrConfigReq);
    i5_config.ptmrWSCOrConfigReq = NULL;
  }

  if (pmsg == NULL) {
    i5TraceError("pmsg NULL\n");
    ret = -1;
    goto end;
  }

  if (i5_config.m2_count <= 0) {
    i5TraceError("No WSC M2/M8 Messages\n");
    ret = -1;
    goto end;
  }

  msgType = i5MessageTypeGet(pmsg);
  i5Trace("MessageType[%d], Registrar[%d] radioMac[" I5_MAC_DELIM_FMT"]\n", msgType,
    I5_IS_REGISTRAR(i5_config.flags), I5_MAC_PRM(radioMac));

  if (memcmp(i5_config.curWSCMac, radioMac, sizeof(i5_config.curWSCMac)) != 0) {
    /* unexpected message - ignore */
    i5TraceInfo("Unexpected Current MAC[" I5_MAC_DELIM_FMT"] radioMac[" I5_MAC_DELIM_FMT"]\n",
      I5_MAC_PRM(i5_config.curWSCMac), I5_MAC_PRM(radioMac));
    ret = -1;
    goto end;
  }

  pdmdev = i5DmGetSelfDevice();
  if ( NULL == pdmdev ) {
    i5TraceError("Local Device Not Found\n");
    ret = -1;
    goto end;
  }
  pdmif = i5DmInterfaceFind(pdmdev, radioMac);
  if (pdmif == NULL) {
    i5TraceError("RadioMac["I5_MAC_DELIM_FMT"] Not Found\n", I5_MAC_PRM(radioMac));
    ret = -1;
    goto end;
  }

  /* MAP MLO agent: WSC must apply MAIN link configuration before AUX (same ordering as
   * i5WlCfgSendM1ForUnConfiguredRadio). If the registrar delivers AUX M2 first, ignore this
   * message for configuration, re-send M1 targeting MAIN, and drop the out-of-order M2
   * payload; the next M1/M2 cycle should deliver AUX M2 again after MAIN completes.
   */
  if (I5_IS_MULTIAP_AGENT(i5_config.flags) && i5_config.m2_count > 0) {
    i5_dm_interface_type *pdmMainIf = i5DmFindMainMLOLinkInterface();

    m2s = (i5_wsc_m2_type *)i5_config.m2_list.ll.next;
    if (pdmMainIf && m2s && !pdmMainIf->isConfigured &&
        !I5_IS_M2_RECEIVED(pdmMainIf->flags) &&
        I5_IS_IFR_MLO_ENAB(pdmif->flags) && !I5_IFR_IS_MAIN_LINK(pdmif)) {
      wsc_msg_type = wlcfg_get_wsc_msg_type(m2s->m2, m2s->m2_len);
      if (I5_WSC_IS_M2(wsc_msg_type)) {
        i5TraceError("M2 for AUX radio [" I5_MAC_DELIM_FMT "] before MAIN [" I5_MAC_DELIM_FMT
          "] WSC M2; re-send M1 for MAIN link\n",
          I5_MAC_PRM(pdmif->InterfaceId), I5_MAC_PRM(pdmMainIf->InterfaceId));
        if (i5WlCfgSendM1ForUnConfiguredRadio(pmsg->pDevice) != 0) {
          i5TraceError("Failed to re-send M1 for MAIN after out-of-order AUX M2\n");
          ret = -1;
          goto end;
        }
        /* i5WlCfgCreateAndSendM1 already armed ptmrWSCOrConfigReq; do not goto end (that
         * would arm a second M1/M2 wait timer).
         */
        i5DmBSSInfoListCleanup(&bssinfo_list);
        return 0;
      }
    }
  }

  i5_config.n_wsc_m1_timeout = 0;

  /* Now process each M2 */
  m2s = (i5_wsc_m2_type*)i5_config.m2_list.ll.next;
  while (m2s != NULL) {

    /* Parse M2 Message and store Information in a Structure */
    bzero(&parsed_m2_data, sizeof(parsed_m2_data));
    parsed_m2_data.m2 = m2s->m2;
    parsed_m2_data.m2_len = m2s->m2_len;

    /* Get the WSC Message type. Because now WSC TLV can contain one or more WSC M2 and zero or
     * one M8
     */
    wsc_msg_type = wlcfg_get_wsc_msg_type(m2s->m2, m2s->m2_len);
    if (!I5_WSC_IS_M2(wsc_msg_type) && !I5_WSC_IS_M8(wsc_msg_type)) {
      i5TraceDirPrint("Unknown WSC message type 0x%x\n", wsc_msg_type);
      m2s = m2s->ll.next;
      continue;
    }

    parsed_m2_data.bssidx = -1;
    if (Wlcfg_parse_m2(&parsed_m2_data, &prev_m2_pubkey, prev_DHKey, wsc_msg_type) != 1) {
      i5TraceError("RadioMac["I5_MAC_DELIM_FMT"] Failed to parse WSC %s Message Data\n",
        I5_MAC_PRM(radioMac), I5_WSC_MSG_TYPE_STR(wsc_msg_type));
      ret = -1;
      goto end;
    }

    /* Allocate memory for this bssinfo */
    bssinfo = (ieee1905_client_bssinfo_type *)malloc(sizeof(*bssinfo));
    if (!bssinfo) {
      i5TraceDirPrint("Insufficient memory\n");
      ret = -1;
      goto end;
    }
    bzero(bssinfo, sizeof(*bssinfo));
    if (Wlcfg_proto_process_m2(&parsed_m2_data, bssinfo, wsc_msg_type) != 0) {
      i5TraceError("%s: RadioMac["I5_MAC_DELIM_FMT"] Failed to configure\n",
        I5_WSC_MSG_TYPE_STR(wsc_msg_type), I5_MAC_PRM(radioMac));
      free(bssinfo);
      goto end;
    }

    /* For M2, set the guest flag if it is present in traffic separation policy and append it to
     * bss info list
     */
    if (I5_WSC_IS_M2(wsc_msg_type)) {
      i5TraceInfo("ssid len: %d ssid: %s \n", bssinfo->ssid.SSID_len, bssinfo->ssid.SSID);

      /* If the traffic separation policy has SSID whose VLAN ID is not primary label it as Guest */
      ssid_type = i5DmTSPolicyFindSSID(&i5_config.policyConfig.ts_policy_list, bssinfo->ssid.SSID,
        &vlan_id);
      i5TraceInfo("SSID[%s] VLAN ID[%d] Primary VLAN ID[%d]. SSID %s\n", bssinfo->ssid.SSID,
        vlan_id, i5_config.policyConfig.prim_vlan_id, ssid_type ? "Present" : "Not Present");
      if (ssid_type && vlan_id != i5_config.policyConfig.prim_vlan_id) {
        bssinfo->map_flag |= IEEE1905_MAP_FLAG_GUEST;
      }

      eacopy(radioMac, bssinfo->RUID);
      (void)ieee1905_is_bssinfo_valid(bssinfo);
      /* Append this BSS info obj to list, for this M2 TLV */
      ieee1905_glist_append(&bssinfo_list, (dll_t*)bssinfo);
    } else {
      /* If it is M8, just store it in separate variable */
      i5_config.bsta_info = bssinfo;
    }

    if (parsed_m2_data.m2_pubkey) {
     free(parsed_m2_data.m2_pubkey);
     parsed_m2_data.m2_pubkey = NULL;
    }
    if (parsed_m2_data.m2_encrypted_settings) {
     free(parsed_m2_data.m2_encrypted_settings);
     parsed_m2_data.m2_encrypted_settings = NULL;
    }
	/* If we get tear down no need to process further */
    if (bssinfo->TearDown == 1) {
      break;
    }

    m2s = m2s->ll.next;
  }
  if (prev_m2_pubkey) {
   free(prev_m2_pubkey);
   prev_m2_pubkey = NULL;
  }

  if ((ret = i5_config.cbs.create_bss_on_ifr(pdmif->ifname, &bssinfo_list,
    &i5_config.policyConfig, ts_policy_flag)) == 0) {
    i5_config.flags |= I5_CONFIG_FLAG_RESTART_REQUIRED;
  }

  /* Free memory and cleanup bssinfo_list */
  i5DmBSSInfoListCleanup(&bssinfo_list);
  if (i5_config.bsta_info) {
    free(i5_config.bsta_info);
    i5_config.bsta_info = NULL;
  }

  pdmif->flags |= I5_FLAG_IFR_M2_RECEIVED;
  /* If restart required and M1 is sent to all interfaces at least once, restart */
  if (i5DmIsM1SentToAllWirelessInterfaces()) {
    if (i5_config.cbs.create_bss_on_ifr(pdmif->ifname, NULL, NULL, 0) == 0) {
      i5_config.flags &= ~I5_CONFIG_FLAG_RESTART_REQUIRED;
    }
  }

  /* Agent Reset Stored M1 Data */
  i5DmM1StoredDataReset();

  /* set wl interface to configured */
  pdmif->isConfigured = 1;

  /* If Agent's wl interface is configured, Callback to Vendor Specific Requests */
  if (I5_IS_MULTIAP_AGENT(i5_config.flags)) {

     RadioCaps = &pdmif->ApCaps.RadioCaps;
     if_band = ieee1905_get_band_from_radiocaps(RadioCaps);

     if (i5_config.cbs.ap_configured) {
       i5_config.cbs.ap_configured(pmsg->pDevice, pdmif, if_band);
     }
  }

  /* Send M1 for next interface if not configured */
  if (i5WlCfgSendM1ForUnConfiguredRadio(pmsg->pDevice) != 0) {
    i5TraceError("Failed to send M1 for next unconfigured interface\n");
  }
  return 0;

end:

  if (prev_m2_pubkey) {
   free(prev_m2_pubkey);
   prev_m2_pubkey = NULL;
  }

  if (parsed_m2_data.m2_pubkey) {
   free(parsed_m2_data.m2_pubkey);
   parsed_m2_data.m2_pubkey = NULL;
  }
  if (parsed_m2_data.m2_encrypted_settings) {
   free(parsed_m2_data.m2_encrypted_settings);
   parsed_m2_data.m2_encrypted_settings = NULL;
  }

  /* Free memory and cleanup bssinfo_list */
  i5DmBSSInfoListCleanup(&bssinfo_list);
  if (i5_config.bsta_info) {
    free(i5_config.bsta_info);
    i5_config.bsta_info = NULL;
  }

  /* Something failed, so start the WSC process */
  i5_config.ptmrWSCOrConfigReq = i5TimerNew(i5_config.searchControllerTimeoutMsec,
    i5WlCfgMultiApWSCOrBSSConfigReqTimeout, NULL);
  return ret;
}
#endif /* MULTIAP */

#ifdef MULTIAP
void i5WlCfgMultiApControllerSearch(void *arg)
{
    unsigned char *ifr_mac = (unsigned char*)arg;
    int timeout_val;

    i5Trace("Multi AP Controller search Timeout\n");

    /* For controller device timeout value is 60 secs while for agent it is 5 secs */
    timeout_val = I5_MESSAGE_CTRL_AP_SEARCH_START_INTERVAL_MSEC;
    /* Before starting the search, kill the WSC message timer */
    if (i5_config.ptmrWSCOrConfigReq  != NULL ) {
        i5TimerFree(i5_config.ptmrWSCOrConfigReq );
        i5_config.ptmrWSCOrConfigReq  = NULL;
    }

    /* Before starting the search, kill the controller search timer */
    if (i5_config.ptmrApSearch != NULL ) {
        i5TimerFree(i5_config.ptmrApSearch);
        i5_config.ptmrApSearch = NULL;
    }

    if (!I5_IS_START_MESSAGE(i5_config.flags)) {
      i5Trace("Messaging not started\n");
      return;
    }

    if (I5_IS_MULTIAP_AGENT(i5_config.flags)) {
      /* If restart required and M1 is sent to all interfaces at least once, restart */
      if (i5DmIsM1SentToAllWirelessInterfaces()) {
        if (i5_config.cbs.create_bss_on_ifr(NULL, NULL, NULL, 0) == 0) {
          i5_config.flags &= ~I5_CONFIG_FLAG_RESTART_REQUIRED;
        }
      }

      /* make it as cotroller not found */
      i5_config.flags &= ~I5_CONFIG_FLAG_CONTROLLER_FOUND;

      /* reset active backhaul type */
     nvram_set(I5_WLCFG_NVRAM_AGENT_ACTIVE_BH_TYPE, "unknown");
     I5_TOPO_UNSET_BH_TYPE_WIRELESS(&i5_dm_network_topology);

      /* If the MAC is provided, mark ALL interfaces unconfigured.
       * Clearing only the triggered interface leaves stale M1_SENT/M2_RECEIVED flags
       * on the remaining interfaces, causing i5DmIsM2ReceivedByAllWirelessInterfaces()
       * to return TRUE prematurely after only the triggered interface completes M2,
       * which fires the rc_restart timer before the other radios exchange M1/M2.
       */
      if (ifr_mac != NULL) {
        i5Trace(I5_MAC_DELIM_FMT" MAC Provided. Mark all interfaces unconfigured\n", I5_MAC_PRM(ifr_mac));
        i5WlcfgMarkAllInterfacesUnconfigured();
      }
      /* Make all virtual interfaces as configured */
      i5DmPreConfigureVirtualInterfaces();
      timeout_val = i5_config.searchControllerTimeoutMsec;
    }

    i5MessageApAutoconfigurationSearchSend(I5_FREQ_BAND_2G, FALSE);

    /* On the controller bootup sending the autoconfig msgs every second for 5 times to
     * detect another controller in the network
     */
    if (I5_IS_MULTIAP_CONTROLLER(i5_config.flags) && i5_config.ctrl_autoconfig_msg_count < 5) {
      i5_config.ctrl_autoconfig_msg_count++;
      timeout_val = I5_MESSAGE_CTRL_AP_SEARCH_BOOT_INTERVAL_MSEC;
    }

    i5_config.ptmrApSearch = i5TimerNew(timeout_val, i5WlCfgMultiApControllerSearch, NULL);
}
#endif /* MULTIAP */

#ifdef MULTIAP
/* make all the interface as not configured */
void i5WlcfgMarkAllInterfacesUnconfigured()
{
    i5_dm_device_type *pdevice = i5DmGetSelfDevice();
    i5_dm_interface_type *pdmif;

    pdmif = (i5_dm_interface_type *)pdevice->interface_list.ll.next;
    while (pdmif != NULL) {
      if (I5_IS_IFR_WIRELESS(pdmif->flags) && !i5WlCfgIsVirtualInterface(pdmif->ifname)) {
        pdmif->isConfigured = 0;
	pdmif->flags &= ~I5_FLAG_IFR_M1_SENT;
	pdmif->flags &= ~I5_FLAG_IFR_M2_RECEIVED;
      }
      pdmif = pdmif->ll.next;
    }

  /* set current WSC MAC to NULL to make sure that it sends M1 for all interfaces */
  bzero(i5_config.curWSCMac, sizeof(i5_config.curWSCMac));

  /* Set agent configured to 0. This will get set once all the interfaces configured */
  nvram_set(I5_WLCFG_NVRAM_AGENT_CONFIGURED, "0");
}

int i5WlcfgApAutoconfigurationRenewProcess(i5_message_type *pmsg, unsigned int freqband,
  unsigned char *neighbor_al_mac_address)
{
    i5_dm_device_type *pdevice = pmsg->pDevice;
    i5_dm_interface_type *ifr = NULL;

    if (NULL == pdevice) {
        i5MessageTopologyQuerySend(pmsg->psock, neighbor_al_mac_address, pdevice);
        i5TraceError("NO device found with almac "I5_MAC_DELIM_FMT"\n",
            I5_MAC_PRM(neighbor_al_mac_address));
        return -1;
    }

    i5Trace("band %d renew almac source "I5_MAC_DELIM_FMT"\n",
        freqband, I5_MAC_PRM(neighbor_al_mac_address));

    if (I5_IS_REGISTRAR(i5_config.flags)) {
        i5Trace(" Device is registrar - ignore renew\n");
        return -1;
    }

    if (i5_config.ptmrWSCOrConfigReq || i5_config.ptmrApSearch) {
        i5Trace("M1 already sent!!!! - ignore renew\n");
        return -1;
    }

    ifr = i5DmFindPoweredDownIfrInSelfDev(NULL);
    if (ifr != NULL) {
        i5TraceError("Device has interface %s waiting for power up "
            "finish !!! - ignore renew\n", ifr->ifname);
        return -1;
    }

    /* make all the interface as not configured */
    i5WlcfgMarkAllInterfacesUnconfigured();

    if (pdevice->psock && (pdevice->psock != pmsg->psock)) {
      /* Renew received from different controller socket. Start with search */
      pdevice->psock = pmsg->psock;
      i5WlCfgMultiApControllerSearch(NULL);
    } else if (I5_IS_ACCEPT_RENEW(i5_config.flags)) {
      /* Send Early or normal AP Capability Report Message */
      if (!I5_IS_MAP_CERT(i5_config.flags) && I5_IS_EARLY_AP_CAP_PREF(i5_config.flags)) {
        if (pdevice->psock == NULL) {
          pdevice->psock = pmsg->psock;
        }
        i5MessageAllAPCapabilityReportSend(NULL, pdevice, 1);
      }
      /* Start the WSC message timer(M1) to renew all the interfaces */
      i5WlCfgMultiApWSCOrBSSConfigReqTimeout(pdevice);
    }

    return 0;
}
#endif /* MULTIAP */

#if defined(DSLCPE_WLCSM_EXT)
void wlcsm_event_handler(t_WLCSM_EVENT_TYPE type,...) {
   va_list arglist;
   va_start(arglist,type);

   switch ( type ) {
      case WLCSM_EVT_NVRAM_CHANGED:
         {
            char * name=va_arg(arglist,char *);
            char * value=va_arg(arglist,char *);
            char * oldvalue=va_arg(arglist,char *);
            printf("--:%s:%d  nvram change received name:%s,value:%s,oldvalue:%s\r\n",__FUNCTION__,__LINE__ ,name,value,oldvalue);

         }
         break;
      case WLCSM_EVT_NVRAM_COMMITTED:
         printf("---:%s:%d  nvram committed \r\n",__FUNCTION__,__LINE__ );
         break;

      default:
         break;
   }

   va_end(arglist);
}
#endif

/*
 * ===  FUNCTION  ======================================================================
 *         Name:  i5ctlWlcfgHandler
 *  Description:  function handler to handle i5ctl command
 * =====================================================================================
 */
int i5ctlWlcfgHandler(i5_socket_type *psock, t_I5_API_WLCFG_MSG *pMsg)
{
    int status = 0;
    int cmd    = I5_API_CMD_WLCFG;

    i5Trace("sub command is %d, interface %s\n", pMsg->subcmd, pMsg->ifname);
    switch(pMsg->subcmd) {
#if defined(DSLCPE_WLCSM_EXT)
    case  I5_CTL_WLCFG_NVRAM_SET: {
        char buf[100];
        char *name,*value;
        strncpy(value = buf,(char *)(pMsg+1), 100);
        name = strsep(&value, "=");
        wlcsm_nvram_set(name, value);
        _i5WlcfgCtlResponse(psock,cmd,pMsg->subcmd,status,NULL,0);
    }
    break;
    case  I5_CTL_WLCFG_NVRAM_UNSET: {
        wlcsm_nvram_unset((char *)(pMsg+1));
        _i5WlcfgCtlResponse(psock,cmd,pMsg->subcmd,status,"OK",3);
    }
    break;
    case  I5_CTL_WLCFG_NVRAM_COMMIT: {
        wlcsm_nvram_commit();
        _i5WlcfgCtlResponse(psock,cmd,pMsg->subcmd,status,"OK",3);
    }
    break;
    case  I5_CTL_WLCFG_NVRAM_GET: {
        char *value=wlcsm_nvram_get((char *)(pMsg+1));
        if(value)
            _i5WlcfgCtlResponse(psock,cmd,pMsg->subcmd,status,value,strlen(value)+1);
        else
            _i5WlcfgCtlResponse(psock,cmd,pMsg->subcmd,status,NULL,0);
    }
    break;
    case I5_CTL_WLCFG_NVRAM_TRACE:
        wlcsm_set_trace_level((char *)(pMsg+1));
        _i5WlcfgCtlResponse(psock,cmd,pMsg->subcmd,status,"OK",3);
        break;
#endif

    case  I5_CTL_WLCFG_APISCONFIGURED:
        status=i5WlCfgIsApConfigured(pMsg->ifname);
        _i5WlcfgCtlResponse(psock,cmd,pMsg->subcmd,status,NULL,0);
        break;
    default:
        status=wlm_1905_i5ctl_handler(psock,pMsg);
        if(status<0)
        {
            i5Trace("Unsupported wlcfg sub command\n");
            _i5WlcfgCtlResponse(psock,cmd,pMsg->subcmd,1,"unsupported sub command",0);
        }
        else
            _i5WlcfgCtlResponse(psock,cmd,pMsg->subcmd,1,"success",0);
        break;
    }
    return status;
}

int i5WlCfgInit( void )
{
#if defined(DSLCPE_WLCSM_EXT)
    wlcsm_register_event_generic_hook(wlcsm_event_handler);
    wlcsm_set_trace(3);
#endif

  if (I5_IS_MULTIAP_CONTROLLER(i5_config.flags)) {
    (void)i5WlCfgGenerateOrLoadMasterKey(); /* Generate master key */
  } else {
    (void)i5WlCfgLoadMasterKey(); /* Load master key */
  }
  /* Create Own Public Private Key Pair for this i5_config */
  return wlcfg_wsc_keys_alloc(&i5_config.keys);
}

void i5WlCfgDeInit( void )
{
#if defined(DSLCPE_WLCSM_EXT)
   wlcsm_shutdown();
#endif

  /* Delete Own Public Private Key Pair for this i5_config */
  return wlcfg_wsc_keys_free(i5_config.keys);
}

/* Get the AL MAC address */
int i5WlCfgGet1905MacAddress(unsigned int multiapMode, unsigned char *MACAddress)
{
  int i = 0;
  char *nvval = NULL;
  char strMAC[20] = {0};
  char *nvvar = I5_WLCFG_NVRAM_AL_MAC;

  if (I5_IS_MULTIAP_CONTROLLER(multiapMode)) {
    nvvar = I5_WLCFG_NVRAM_CTL_AL_MAC;
  }

  nvval = nvram_get(nvvar);
  if (nvval) {
    if (ether_atoe(nvval, MACAddress)) {
      return 0;
    }
  }

  /* Generate the AL MAC. The MAC address will be hardware address with local administrator
   * bit set plus 1
   */
  nvval = nvram_get(I5_WLCFG_NVRAM_LAN_HWADDR);
  if (nvval) {
    ether_atoe(nvval, MACAddress);
  } else {
    i5TraceError("Error : nvram %s not set. Device ALMAC address will not be proper\n", I5_WLCFG_NVRAM_LAN_HWADDR);
  }

  ETHER_SET_LOCALADDR(MACAddress);

  /* Increment the address by 1 */
  for (i = MAC_ADDR_LEN - 1; i >= 0; i--) {
    if (MACAddress[i] == 0xFF) {
      MACAddress[i] = 0;
    } else {
      MACAddress[i]++;
      break;
    }
  }

  if (I5_IS_MULTIAP_CONTROLLER(multiapMode)) {
    if (MACAddress[MAC_ADDR_LEN - 1] == 0xFF) {
      MACAddress[MAC_ADDR_LEN - 1] = 0;
    } else {
      MACAddress[MAC_ADDR_LEN - 1]++;
    }
  }

  ether_etoa(MACAddress, strMAC);
  nvram_set(nvvar, strMAC);
  nvram_commit();

  return 0;
}

/*
 * ===  FUNCTION  ======================================================================
 *         Name:  wl_ioctl
 *  Description:  function to ioctl to wl driver
 * =====================================================================================
 */
int wl_ioctl(char *name, int cmd, void *buf, int len)
{
    struct ifreq ifr;
    wl_ioctl_t ioc;
    int ret = 0;
    int s;
    /*  open socket to kernel */
    if ((s = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        perror("socket");
        return errno;
    }
    ioc.cmd = cmd;
    ioc.buf = buf;
    ioc.len = len;
    /*  initializing the remaining fields */
    ioc.set = 0;
    ioc.used = 0;
    ioc.needed = 0;
    bzero((void *)&ifr, sizeof(ifr));
    strncpy(ifr.ifr_name, name, I5_MAX_IFNAME-1);
    ifr.ifr_data = (caddr_t) &ioc;
    if ((ret = ioctl(s, SIOCDEVPRIVATE, &ifr)) < 0)
        printf("%s:%d  wl_ioctl error:%d \r\n",__FUNCTION__,__LINE__,ret );
    close(s);
    return ret;
}

/* Get the interface mode sta/ap */
char *i5WlCfgGetNvVal(const char *ifname, const char *nvName)
{
  char tmp[32] = {0};

  if (ifname) {
    snprintf(tmp, sizeof(tmp), "%s_%s", ifname, nvName);
  } else {
    snprintf(tmp, sizeof(tmp), "%s", nvName);
  }

  return nvram_safe_get(tmp);
}

/* Set the NVRAM */
void i5WlCfgSetNvVal(const char *ifname, const char *nvName, char *val)
{
  char tmp[256] = {0};

  if (ifname) {
    snprintf(tmp, sizeof(tmp), "%s_%s", ifname, nvName);
  } else {
    snprintf(tmp, sizeof(tmp), "%s", nvName);
  }

  nvram_set(tmp, val);
}

#ifdef MULTIAP
/* Get dot11CurrentChannelBandwidth from chanspec */
static unsigned char i5WlCfgDot11BWFromChanspec(unsigned short chanspec)
{
  if (CHSPEC_IS20(chanspec)) {
    return WL_WIDE_BW_CHAN_WIDTH_20;
  } else if (CHSPEC_IS40(chanspec)) {
    return WL_WIDE_BW_CHAN_WIDTH_40;
  } else if (CHSPEC_IS80(chanspec)) {
    return WL_WIDE_BW_CHAN_WIDTH_80;
  } else if (CHSPEC_IS160(chanspec)) {
    return WL_WIDE_BW_CHAN_WIDTH_160;
  } else if (CHSPEC_IS8080(chanspec)) {
    return WL_WIDE_BW_CHAN_WIDTH_80_80;
  } else if (CHSPEC_IS320(chanspec)) {
    return WL_WIDE_BW_CHAN_WIDTH_320;
  }

  return WL_WIDE_BW_CHAN_WIDTH_20;
}

/* Get dot11CurrentChannelBandwidth from chanspec */
static unsigned int i5WlCfgBWFromDot11BW(unsigned char dot11bw)
{
  if (dot11bw == WL_WIDE_BW_CHAN_WIDTH_20) {
    return WL_CHANSPEC_BW_20;
  } else if (dot11bw == WL_WIDE_BW_CHAN_WIDTH_40) {
    return WL_CHANSPEC_BW_40;
  } else if (dot11bw == WL_WIDE_BW_CHAN_WIDTH_80) {
    return WL_CHANSPEC_BW_80;
  } else if (dot11bw == WL_WIDE_BW_CHAN_WIDTH_160) {
    return WL_CHANSPEC_BW_160;
  } else if (dot11bw == WL_WIDE_BW_CHAN_WIDTH_80_80) {
    return WL_CHANSPEC_BW_8080;
  } else if (dot11bw == WL_WIDE_BW_CHAN_WIDTH_320) {
    return WL_CHANSPEC_BW_320;
  }

  return WL_WIDE_BW_CHAN_WIDTH_20;
}

/* Create mediaspecific info */
void i5WlCfgCreateMediaInfo(unsigned char *InterfaceId, unsigned char *bssid,
  unsigned short chanspec, unsigned char mapflags, unsigned char *MediaSpecificInfo)
{
  unsigned char index = 0;

  /* if the interface is STA we should add BSSID of the bSTA */
  if (mapflags & IEEE1905_MAP_FLAG_STA) {
    if (bssid) {
      eacopy(bssid, MediaSpecificInfo);
    }
    index += MAC_ADDR_LEN;
    MediaSpecificInfo[index++] = I5_MEDIA_INFO_ROLE_STA;
  } else {
    eacopy(InterfaceId, MediaSpecificInfo);
    index += MAC_ADDR_LEN;
    MediaSpecificInfo[index++] = I5_MEDIA_INFO_ROLE_AP;
  }
  MediaSpecificInfo[index++] = i5WlCfgDot11BWFromChanspec(chanspec);
  if (I5_IS_CTR_CHAN_MEDIA_INFO(i5_config.flags)) {
    /* Send Center channel in Media Information */
    MediaSpecificInfo[index++] = (unsigned char)CHSPEC_CHANNEL(chanspec);
  } else {
    MediaSpecificInfo[index++] = (unsigned char)wf_chspec_ctlchan(chanspec);
  }
}

/* Creates and updates the media type and media specific info from chanspec */
void i5WlCfgUpdateMediaInfo(unsigned char *InterfaceId, unsigned short chanspec,
  unsigned char *bssid, unsigned char mapflags)
{
  i5_dm_device_type *pdmdev;
  i5_dm_interface_type *pdmif;

  /* Find the local Device */
  pdmdev = i5DmGetSelfDevice();
  if (pdmdev == NULL) {
    i5TraceError("Device " I5_MAC_FMT "Not Found\n", I5_MAC_PRM(i5_config.i5_mac_address));
    return;
  }

  /* Find the interface in the device */
  pdmif = i5DmInterfaceFind(pdmdev, InterfaceId);
  if (pdmif == NULL) {
    i5TraceError("Interface " I5_MAC_FMT "Not Found\n", I5_MAC_PRM(InterfaceId));
    return;
  }

  /* MediaType updated from i5WlCfgFetchWirelessIfInfo() :
   * (except I5_MEDIA_TYPE_WIFI_AD aand I5_MEDIA_TYPE_WIFI_AF)
   * According to Mesh Specification, wireless mode could be changed to 11n,
   * 11g, 11b or 11a with 11ac, 11ax, 11be
   */
  if ((pdmif->MediaType == I5_MEDIA_TYPE_FAST_ETH) || (pdmif->MediaType == I5_MEDIA_TYPE_GIGA_ETH)
      || (pdmif->MediaType == I5_MEDIA_TYPE_WIFI_B) || (pdmif->MediaType == I5_MEDIA_TYPE_WIFI_G)
      || (pdmif->MediaType == I5_MEDIA_TYPE_WIFI_A) || (pdmif->MediaType == I5_MEDIA_TYPE_WIFI_N24)
      || (pdmif->MediaType == I5_MEDIA_TYPE_WIFI_N5) || (pdmif->MediaType == I5_MEDIA_TYPE_WIFI_AC)
      || (pdmif->MediaType == I5_MEDIA_TYPE_WIFI_AX) || (pdmif->MediaType == I5_MEDIA_TYPE_WIFI_BE)) {
    i5TraceInfo("%s Agent Interface MediaType : 0x%x\n", pdmif->ifname, pdmif->MediaType);
  } else if (CHSPEC_BAND(chanspec) == WL_CHANSPEC_BAND_5G) {
    pdmif->MediaType = I5_MEDIA_TYPE_WIFI_AC;
  } else {
    pdmif->MediaType = I5_MEDIA_TYPE_WIFI_N24;
  }

  i5WlCfgCreateMediaInfo(InterfaceId, bssid, chanspec, mapflags, pdmif->MediaSpecificInfo);
  pdmif->MediaSpecificInfoSize = i5TlvMediaSpecificInfoWiFi_Length;
}

/* Get 5G or 2G media type if it is AC */
unsigned short i5WlCfgACMediaTypeFromChanspec(unsigned short chanspec)
{
  if (chanspec == 0) {
    return I5_MEDIA_TYPE_WIFI_AC;
  }

  if (CHSPEC_BAND(chanspec) == WL_CHANSPEC_BAND_5G) {
    return I5_MEDIA_TYPE_WIFI_AC;
  }

  return I5_MEDIA_TYPE_WIFI_N24;
}

/* Get chanspec first and return WL band from chanspec */
unsigned int i5WlcfgWlBandFromChanspec(char *ifname)
{
  chanspec_t chanspec = 0;

  if (i5WlCfgGetChanspec(ifname, &chanspec) == 0) {
    return CHSPEC_BAND(chanspec);
  }

  i5TraceError("Failed to get chanspec for interface %s\n", ifname);
  return 0;
}

/* Get WL_CHANSPEC_BAND_XX type band from 1905 band */
static unsigned int i5WlCfgGetWlbandfromband(unsigned char band)
{
  if (band & BAND_6G ) {
    return BANDTYPE_CHSPEC(WLC_BAND_6G);
  } else if (band & BAND_2G) {
    return BANDTYPE_CHSPEC(WLC_BAND_2G);
  } else {
    return BANDTYPE_CHSPEC(WLC_BAND_5G);
  }
}

/* Get chanspec from Mediaspecific info */
void i5WlCfgGetChanspecFromMediaInfo(unsigned char *MediaSpecificInfo,
  unsigned char band, unsigned short *outChanspec)
{
  unsigned char index = 0;
  unsigned char dot11bw = 0;
  unsigned char center_ch1 = 0;
  unsigned int bw = 0, wl_band;
  unsigned short chanspec = 0;

  if (MediaSpecificInfo == NULL) {
    return;
  }

  index += 6; /* networkMembership */
  index++; /* role */
  dot11bw = MediaSpecificInfo[index++];
  center_ch1 = MediaSpecificInfo[index++];
  bw = i5WlCfgBWFromDot11BW(dot11bw);

  if (band) {
    wl_band = i5WlCfgGetWlbandfromband(band);
  } else {
    wl_band = WL_CHANNEL_2G5G_BAND(center_ch1);
  }

  chanspec = wf_channel2chspec(center_ch1, bw, wl_band);
  if (!chanspec) {
    chanspec = CHBW_CHSPEC(bw, center_ch1, wl_band);
  }

  i5Trace("band[0x%x] wl_band[0x%x] chanspec[0x%x]\n", band, wl_band, chanspec);
  if (outChanspec) {
    *outChanspec = chanspec;
  }
}

static int
i5WlCfgIOVARGetBuf(char *ifname, char *iovar, void *param, int paramlen, void *bufptr, int buflen)
{
  int err;
  uint namelen;
  uint iolen;

  namelen = strlen(iovar) + 1;     /* length of iovar name plus null */
  iolen = namelen + paramlen;

  /* check for overflow */
  if (iolen > buflen)
    return -1;

  memcpy(bufptr, iovar, namelen); /* copy iovar name including null */
  memcpy((int8*)bufptr + namelen, param, paramlen);

  err = wl_ioctl(ifname, WLC_GET_VAR, bufptr, buflen);

  return (err);
}

/* Get Regulatory class of Interface */
int
i5WlCfgGetRclass(char* ifname, unsigned short chspec, unsigned short *out_rclass)
{
  int ret = 0;
  unsigned char buf[16] = {0};

  ret = i5WlCfgIOVARGetBuf(ifname, "rclass", &chspec, sizeof(chspec), buf, sizeof(buf));
  if (ret == 0) {
    *out_rclass = (*((unsigned short *)buf));
  }

  return 0;
}

/* Get chanspec of the interface */
int
i5WlCfgGetChanspec(char *ifname, chanspec_t *out_chanspec)
{
  int ret = 0;
  unsigned char buf[16] = {0};

  ret = i5WlCfgIOVARGetBuf(ifname, "chanspec", NULL, 0, buf, sizeof(buf));
  if (ret == 0)
  {
    *out_chanspec = (*((chanspec_t *)buf));
  }

  return ret;
}

/* Get phytype of the interface */
int
i5WlCfgGetPhyType(char *ifname, int *out_phytype)
{
  int ret = 0;

  ret = wl_ioctl(ifname, WLC_GET_PHYTYPE, out_phytype, sizeof(*out_phytype));
  if (ret == 0)
  {
   ret = 1;
  }

  return ret;
}

/* Get revinfo of the interface */
int
i5WlCfgGetRevInfo(char *ifname, wlc_rev_info_t *out_rev)
{
  int ret = 0;

  ret = wl_ioctl(ifname, WLC_GET_REVINFO, out_rev, sizeof(*out_rev));
  if (ret == 0)
  {
    ret = 1;
  }

  return ret;
}

/* Get G info of the interface */
int
i5WlCfgGetGInfo(char *ifname, uint32 *out_ginfo) {
  int ret = 0;

  ret = wl_ioctl(ifname, WLC_GET_GMODE, out_ginfo, sizeof(*out_ginfo));
  if (ret == 0)
  {
    ret = 1;
  }

  return ret;
}

/* Get HT info of the interface */
int
i5WlCfgGetHtInfo(char *ifname, uint32 *out_htinfo) {
  int ret = 0;
  unsigned char buf[16] = {0};

  ret = i5WlCfgIOVARGetBuf(ifname, "nmode", NULL, 0, buf, sizeof(buf));
  if (ret == 0)
  {
    *out_htinfo = (*((uint32 *)buf));
    ret = 1;
  }
  return ret;
}

/* Get VHT info of the interface */
int
i5WlCfgGetVhtInfo(char *ifname, uint32 *out_vhtinfo) {
  int ret = 0;
  unsigned char buf[16] = {0};

  ret = i5WlCfgIOVARGetBuf(ifname, "vhtmode", NULL, 0, buf, sizeof(buf));
  if (ret == 0)
  {
    *out_vhtinfo = (*((uint32 *)buf));
    ret = 1;
  }
  return ret;
}

/* Get HE info of the interface */
int
i5WlCfgGetHeInfo(char *ifname, uint32 *out_heinfo) {
  int ret = 0;
  unsigned char buf[16] = {0};

  ret = i5WlCfgIOVARGetBuf(ifname, "he", NULL, 0, buf, sizeof(buf));
  if (ret == 0)
  {
    *out_heinfo = (*((uint32 *)buf));
    ret = 1;
  }
  return ret;
}

/* Get EHT info of the interface */
int
i5WlCfgGetEhtInfo(char *ifname, uint32 *out_ehtinfo) {
  int ret = 0;
  unsigned char buf[16] = {0};

  ret = i5WlCfgIOVARGetBuf(ifname, "eht", NULL, 0, buf, sizeof(buf));
  if (ret == 0)
  {
    *out_ehtinfo = (*((uint32 *)buf));
    ret = 1;
  }
  return ret;
}

int i5WlCfgIsInterfaceEnabled(char *ifname)
{
	char wlname[I5_MAX_IFNAME];
	char *wlparent, *nv;
	char nvname[50];

	wlparent = i5WlcfgGetWlParentInterface(ifname, &wlname[0]);
	if (!wlparent)
		return 0;

	snprintf(nvname, sizeof(nvname), "%s_bss_enabled", wlparent);
	nv = nvram_safe_get(nvname);
	if (strcmp(nv, "1") == 0)
		return 1;

	return 0;
}

void
i5WlCfgHandleWPSPBC(char *rfband, int mode)
{
  i5_dm_device_type *pdmdev;
  i5_dm_interface_type *pdmif = NULL, *pdmif_bh = NULL;
  i5_dm_bss_type *item, *pbss = NULL, *pbss_fh = NULL;
  int found = 0;

  /* In cli cmd args user can specify the interface name instead of the rfband so
   * that wps can run on the specified interface. */
  if (!strstr("5GH 24G 5GL", rfband)) {
#ifdef CONFIG_HOSTAPD
    if (i5GlueIsHapdEnabled()) {
	    i5GlueWpsPbc(rfband, NULL);
    }
#endif	/* CONFIG_HOSTAPD */
    return;
  }

  /* Find the interface matching the PBC band */
  if ((pdmdev = i5DmGetSelfDevice()) != NULL) {
    pdmif = (i5_dm_interface_type *)pdmdev->interface_list.ll.next;
    while (pdmif != NULL) {
      if (pdmif->MediaSpecificInfoSize <= 8)
        goto next;
      i5TraceInfo("ifname: %s channel: %d band: 0x%x\n", pdmif->ifname,
        pdmif->MediaSpecificInfo[8], pdmif->band);
      if ((strncmp("5GH", rfband, 3) == 0) && (pdmif->band & BAND_5GH)) {
        break;
      } else if ((strncmp("24G", rfband, 3) == 0) && (pdmif->band & BAND_2G)) {
        break;
      } else if ((strncmp("5GL", rfband, 3) == 0) && (pdmif->band & BAND_5GL)) {
        break;
      }
next:
      pdmif = pdmif->ll.next;
    }
  }

  if (!pdmif) {
    i5TraceError("No interface matching PBC band: %s\n", rfband);
    return;
  }

  if (mode == 1) { /* AP */
    /* Find a backhaul BSS in the current inteface */
    item = (i5_dm_bss_type *)pdmif->bss_list.ll.next;
    while (item != NULL) {
      i5TraceInfo("ifname:%s map: 0x%x\n", item->ifname, item->mapFlags);
      if (item->mapFlags & IEEE1905_MAP_FLAG_BACKHAUL) {
        if (!pbss) {
          pbss = item;
        }
        /* Check if is dedicated backhaul */
        if ((item->mapFlags & IEEE1905_MAP_FLAG_FRONTHAUL) == 0)
          break;
      }
      item = item->ll.next;
    }

    /* If backhaul is not found in the current interface where WPS is started, find a dedicated
     * backhaul from all the other interfaces in this device
     */
    if (pbss == NULL) {
      i5TraceDirPrint("Backhaul is not in the same interface where WPS started\n");
      for (pdmif_bh = pdmdev->interface_list.ll.next; pdmif_bh; pdmif_bh = pdmif_bh->ll.next) {
        for (item = pdmif_bh->bss_list.ll.next; item; item = item->ll.next) {
          i5TraceInfo("ifname:%s map: 0x%x\n", item->ifname, item->mapFlags);
          if (item->mapFlags & IEEE1905_MAP_FLAG_BACKHAUL) {
            if (!pbss) {
              pbss = item;
            }
            /* Check if is dedicated backhaul */
            if ((item->mapFlags & IEEE1905_MAP_FLAG_FRONTHAUL) == 0) {
              i5TraceDirPrint("ifname[%s] map[0x%x] Dedicated backhaul found\n", item->ifname,
                item->mapFlags);
              found = 1;
              break;
            }
          }
        }
        if (found) {
          break;
        }
      }
    }

    /* Find a Fronthaul bss in the current interface where WPS started */
    item = (i5_dm_bss_type *)pdmif->bss_list.ll.next;
    while (item != NULL) {
      if ((item->mapFlags & IEEE1905_MAP_FLAG_FRONTHAUL) &&
        !(item->mapFlags & IEEE1905_MAP_FLAG_GUEST)) { /* No onboarding through Guest bss */
        pbss_fh = item;
        break;
      }
      item = item->ll.next;
    }

    if (!pbss || !pbss_fh) {
      i5TraceError("No bss configured as backhaul/fronthaul in band: %s\n", rfband);
      return;
    }
#ifdef CONFIG_HOSTAPD
    if (i5GlueIsHapdEnabled()) {
	    i5GlueWpsPbc(pbss_fh->ifname, pbss->ifname);
    }
#endif	/* CONFIG_HOSTAPD */
  } else {
#ifdef CONFIG_HOSTAPD
      if (i5GlueIsHapdEnabled()) {
	    i5GlueWpsPbc(pdmif->ifname, NULL);
      }
#endif	/* CONFIG_HOSTAPD */
  }

#ifdef CONFIG_HOSTAPD
  if (!i5GlueIsHapdEnabled()) {
     i5TraceDirPrint("Hostapd is not enabled\n");
  }
#endif	/* CONFIG_HOSTAPD */
}

static int
wlcfg_generate_dh_key_pair(unsigned char **priv, unsigned short *priv_len,
	unsigned char **pub, unsigned short *pub_len)
{
    DH *dh;
    unsigned int g;
    int ret = 0;
    int pub_bytes;

    if ((dh = DH_new()) == NULL) {
	i5TraceDirPrint("Insufficient memory\n");
        goto end;
    }

    if ((dh->p = BN_new()) == NULL) {
	i5TraceDirPrint("Insufficient memory\n");
	goto end;
    }

    if ((dh->g = BN_new()) == NULL) {
	i5TraceDirPrint("Insufficient memory\n");
	goto end;
    }

    if (BN_bin2bn(DH_P_VALUE, BUF_SIZE_1536_BITS, dh->p) == NULL) {
	i5TraceDirPrint("BN_bin2bn failed\n");
	goto end;
    }

    g = htonl(DH_G_VALUE);
    if (BN_bin2bn((uint8 *)&g, 4, dh->g) == NULL) {
	i5TraceDirPrint("BN_bin2bn failed\n");
	goto end;
    }
    RAND_linux_init();
    if (DH_generate_key(NULL, dh) == 0) {
	i5TraceDirPrint("DH_generate_key failed\n");
	goto end;
    }

    *priv_len = BN_num_bytes(dh->priv_key);
    *priv = (unsigned char*)malloc(*priv_len);
    if (!(*priv)) {
	i5TraceDirPrint("Insufficient memory\n");
	goto end;
    }
    BN_bn2bin(dh->priv_key, *priv);

    /* WSC requires the DH Public Key attribute to be exactly SIZE_PUB_KEY (192) bytes.
     * BN_num_bytes()/BN_bn2bin() yield the minimal big-endian encoding, which omits
     * leading zero bytes. A key whose most significant byte is zero (~1 in 256) would
     * therefore be emitted 191 bytes long and rejected as malformed by the peer, so the
     * registrar never answers M1 with M2. Left pad with zeros to a fixed SIZE_PUB_KEY,
     * same as done for the secret key in wlcfg_generate_dh_secret_key().
     */
    pub_bytes = BN_num_bytes(dh->pub_key);
    if ((pub_bytes <= 0) || (pub_bytes > SIZE_PUB_KEY)) {
	i5TraceDirPrint("Unexpected DH public key length %d\n", pub_bytes);
	goto end;
    }

    *pub_len = SIZE_PUB_KEY;
    *pub = (unsigned char*)malloc(*pub_len);
    if (!(*pub)) {
	i5TraceDirPrint("Insufficient memory\n");
	goto end;
    }
    bzero(*pub, *pub_len);
    BN_bn2bin(dh->pub_key, *pub + (SIZE_PUB_KEY - pub_bytes));

    ret = 1;	/* Sucess */
end:

   if (dh) {
	DH_free(dh);
   }
   if (!ret && *pub) {
	free(*pub);
	*pub = NULL;
   }
   if (!ret && *priv) {
	free(*priv);
	*priv = NULL;
   }

   return ret;
}

static int
wlcfg_generate_dh_secret_key(unsigned char *secret_key, unsigned short *secret_len,
	unsigned char *pubkey, int pub_len, unsigned char *privkey, int priv_len)
{
    DH *dh;
    unsigned int g;
    int keylen = 0;
    int ret = 0;
    BIGNUM *pub = NULL;

    if ((dh = DH_new()) == NULL) {
	i5TraceDirPrint("Insufficient Memory\n");
        goto end;
    }

    if ((dh->p = BN_new()) == NULL) {
	i5TraceDirPrint("Insufficient Memory\n");
	goto end;
    }

    if ((dh->g = BN_new()) == NULL) {
	i5TraceDirPrint("Insufficient Memory\n");
	goto end;
    }

    if (BN_bin2bn(DH_P_VALUE, BUF_SIZE_1536_BITS, dh->p) == NULL) {
	i5TraceDirPrint("BN_bin2bn failed\n");
	goto end;
    }

    g = htonl(DH_G_VALUE);
    if (BN_bin2bn((uint8 *)&g, 4, dh->g) == NULL) {
	i5TraceDirPrint("BN_bin2bn failed\n");
	goto end;
    }

    if ((dh->priv_key = BN_bin2bn(privkey, priv_len, NULL)) == NULL) {
	i5TraceDirPrint("BN_bin2bn failed\n");
        goto end;
    }

    pub = BN_new();
    if (!pub){
	i5TraceDirPrint("BN_new failed\n");
	goto end;
    }

    if (BN_bin2bn(pubkey, pub_len, pub) == NULL) {
	i5TraceDirPrint("BN_bin2bn failed\n");
	BN_free(pub);
	pub = NULL;
	goto end;
    }

    /* DH_compute_key_bn takes care of freeing pub in both error and success case. */
    keylen = DH_compute_key_bn(secret_key, pub, dh);
    pub = NULL;

    if(keylen < 0) {
	i5TraceDirPrint("DH_compute_key failed\n");
	goto end;
    } else if(keylen < SIZE_PUB_KEY) {
	/* Zero padding */
	int i, j = SIZE_PUB_KEY - keylen;

	for (i = keylen - 1; i >= 0; i--) {
	  secret_key[i + j] = secret_key[i];
	}
	bzero(secret_key, j);
	keylen = SIZE_PUB_KEY;
    }

    *secret_len = keylen;
    ret = 1;	/* Success */
end:
   if (dh) {
	DH_free(dh);
   }
   return ret;
}

static int
wlcfg_encrypt_data(unsigned char *plain_txt, int txt_len, unsigned char *encr_key,
   unsigned char **cipherText, int *cipher_len, unsigned char *iv)
{
   unsigned char ivBuf[SIZE_128_BITS];
   /*  10 rounds for cbc 128  = (10+1) * 4 uint32 */
   unsigned int rk[44];
   unsigned char outBuf[1024];
   int encrypt_len;
   int ret = 0;

   if (txt_len == 0) {
      i5TraceDirPrint("Invalid parameters \n");
      return ret;
   }

   /* Generate a random iv */
   bcm_RAND_bytes(ivBuf, SIZE_128_BITS);
   memcpy(iv, ivBuf, SIZE_128_BITS);

   /* Now encrypt the plaintext and mac using the encryption key and IV. */
   rijndaelKeySetupEnc(rk, encr_key, 128);
   encrypt_len = aes_cbc_encrypt_pad(rk, 16, ivBuf, txt_len, plain_txt, outBuf, PAD_LEN_PADDING);
   *cipherText = (unsigned char*)malloc(encrypt_len);
   if (!(*cipherText)) {
      return ret;
   }
   memcpy(*cipherText, outBuf, encrypt_len);
   *cipher_len = encrypt_len;

   ret = 1;	/* Success */

   return ret;
}

static void
wlcfg_decrypt_data(unsigned char *cipher, int cipher_len, unsigned char *iv,
  unsigned char *keyWrapKey, unsigned char **plain_txt, int *plain_len)
{
   /*  10 rounds for cbc 128  = (10+1) * 4 uint32 */
   unsigned int rk[44];
   unsigned char outBuf[1024];
   int plaintext_len;

   if ((cipher_len <= 0) || (cipher_len > (int)sizeof(outBuf))) {
      i5TraceDirPrint("Invalid cipher_len %d (expected > 0 and <= %zu)\n",
        cipher_len, sizeof(outBuf));
      return;
   }

   rijndaelKeySetupDec(rk, keyWrapKey, 128);
   plaintext_len = aes_cbc_decrypt_pad(rk, 16, iv, cipher_len,
      cipher, outBuf, PAD_LEN_PADDING);
   *plain_txt = (unsigned char *)malloc(plaintext_len);
   if (!(*plain_txt)) {
      i5TraceDirPrint("Malloc failed\n");
      return;
   }
   memcpy(*plain_txt, outBuf, plaintext_len);
   *plain_len = plaintext_len;

   i5TraceInfo("Plain text len after decryption = %d\n", plaintext_len);
}

static int
wlcfg_wps_insertbyte(unsigned short id, unsigned char *buf, int bufIdx, unsigned char val)
{
    int ctr = 0;
    unsigned short len = 1;

    *((unsigned short *)&buf[bufIdx + ctr]) = htons(id);
    ctr += 2;

    *((unsigned short *)&buf[bufIdx + ctr]) = htons(len);
    ctr += 2;

    buf[bufIdx + ctr] = val;
    ctr++;

    return ctr;
}

static int
wlcfg_wps_insertshort(unsigned short id, unsigned char *buf, int bufIdx, unsigned short val)
{
    int ctr = 0;
    unsigned short len = 2;

    *((unsigned short *)&buf[bufIdx + ctr]) = htons(id);
    ctr += 2;

    *((unsigned short *)&buf[bufIdx + ctr]) = htons(len);
    ctr += 2;

    *((unsigned short *)&buf[bufIdx + ctr]) = htons(val);
    ctr += 2;

    return ctr;
}

static int
wlcfg_wps_insertbytes(unsigned short id, unsigned short len, unsigned char *buf,
  int bufIdx, void *val)
{
    int ctr = 0;

    *((unsigned short *)&buf[bufIdx + ctr]) = htons(id);
    ctr += 2;

    *((unsigned short *)&buf[bufIdx + ctr]) = htons(len);
    ctr += 2;

    memcpy(&buf[bufIdx + ctr], val, len);
    ctr += len;

    return ctr;
}

static void
wlcfg_derivekey(unsigned char *KDK,  unsigned char *prsnlString,
   int str_len, unsigned char *digest, int digest_len)
{
        unsigned char input[128] = {0}, output[1024];
        unsigned char hmac[SIZE_256_BITS];
        unsigned char *inPtr;
        unsigned int i = 0, iterations = 0;
        unsigned int temp, hmacLen = 0;
        int len = 0, outlen = 0;

        i5TraceInfo("Deriving a key of %d bits\n", digest_len);

        iterations = ((digest_len/8) + SIZE_256_BITS - 1)/SIZE_256_BITS;

        /*
         * Prepare the input buffer. During the iterations, we need only replace the
         * value of i at the start of the buffer.
         */
        temp = htonl(i);
        memcpy(&input[len], (uint8 *)&temp, SIZE_4_BYTES);
        len += SIZE_4_BYTES;
        memcpy(&input[len], prsnlString, str_len);
        len += str_len;
        temp = htonl(digest_len);
        memcpy(&input[len], (uint8 *)&temp, SIZE_4_BYTES);
        len += SIZE_4_BYTES;
        inPtr = &input[0];

        for (i = 0; i < iterations; i++) {
               /* Set the current value of i at the start of the input buffer */
               *(uint32 *)inPtr = htonl(i+1) ; /* i should start at 1 */
               hmac_sha256(KDK, SIZE_256_BITS, input, len, hmac, &hmacLen);
               memcpy(&output[outlen], hmac, hmacLen);
               outlen += hmacLen;
        }
        i5TraceInfo("Req Len = %d Total %d bytes copied to output\n", digest_len/8, outlen);

        /* Sanity check */
        if ((digest_len/8) > outlen) {
                i5TraceDirPrint("Key derivation generated less bits "
                        "than asked\n");
                return;
        }

        /*
         * We now have at least the number of key bits requested.
         * Return only the number of bits asked for. Discard the excess.
         */
        memcpy(digest, output, (digest_len/8));
        i5TraceInfo("End Deriving a key of %d bits\n", digest_len/8);
}

/* Insert broadcom vendor extension subelement in M1 */
static int
wlcfg_wps_insert_brcm_vndr_ext_m1_attr_elem(unsigned char *buf, int bufIdx)
{
   unsigned short aux16;
   int len = 0, len_idx;

   /* Vendor Extension */
   aux16 = WPS_ID_VENDOR_EXT;
   *((unsigned short *)&buf[bufIdx + len]) = htons(aux16);
   len += 2;

   /* Save the index to store length in the end */
   len_idx = (bufIdx + len);
   len += 2;

   memcpy(&buf[bufIdx + len], WLCFG_WPS_MAP_BCM_VENDOR_EXT_ID, SIZE_3_BYTES);
   len += SIZE_3_BYTES;

   /* Vendor attribute version flags */
   buf[bufIdx + len] = WLCFG_WPS_VER_SUBID_BCM_VENDOR_EXT_ATTR;
   len++;
   buf[bufIdx + len] = SIZE_2_BYTES;
   len++;

   aux16 = 0;
   aux16 |= WLCFG_VNDR_VERSION_FLAGS_OUI_PARSE_IN_M2;
   aux16 |= WLCFG_VNDR_VERSION_FLAGS_CTRL_CHAN_SELECT;
   aux16 |= WLCFG_VNDR_VERSION_FLAGS_GEN_REQ_CAPAB;
   aux16 |= WLCFG_VNDR_VERSION_FLAGS_SEND_MASTER_KEY;
   *((unsigned short *)&buf[bufIdx + len]) = htons(aux16);
   len += 2;

   /* Add the length field here */
   aux16 = (unsigned short)(len - 4); /* Exclude header of 2 bytes id and 2 bytes of length */
   *((unsigned short *)&buf[len_idx]) = htons(aux16);

   return len;
}

uint32
wlcfg_get_nvram_val_uint(const char *nvram)
{
	char *val = NULL;
	uint32 ret = 0;

	val = nvram_safe_get(nvram);

	if (val && (val[0] != '\0')) {
		ret = (uint32)strtoul(val, NULL, 0);
	} else {
		i5TraceInfo("NVRAM is not defined: %s\n", nvram);
	}

	return ret;
}

int
Wlcfg_proto_create_m1(unsigned char band)
{
   unsigned char *buf, *pmem;
   unsigned short aux16;
   int len, num;
   char *tmp;
   unsigned char oui[4] = {0x00, 0x50, 0xf2, 0x00};
   uint os_version = 0x80000000;
   unsigned char nonce[SIZE_128_BITS], uuid[SIZE_UUID];
   int ret = 0;

   pmem = i5_config.g_tlv_buf;

   buf = pmem;

   len = 0;
   /* Version */
   len += wlcfg_wps_insertbyte(WPS_ID_VERSION, buf, len, 0x10);
   /* Mesage Type */
   len += wlcfg_wps_insertbyte(WPS_ID_MSG_TYPE, buf, len, WPS_ID_MESSAGE_M1);
   /* Enrolee UUID */
   bcm_RAND_bytes(uuid, sizeof(uuid));
   len += wlcfg_wps_insertbytes(WPS_ID_UUID_E, SIZE_UUID, buf, len, uuid);

   /* Enrolee MAC */
   len += wlcfg_wps_insertbytes(WPS_ID_MAC_ADDR, MAC_ADDR_LEN, buf, len, i5_config.i5_mac_address);
   eacopy(i5_config.i5_mac_address, i5_config.stored_m1_data.m1_mac);

   /* Enrolee Nonce */
   bcm_RAND_bytes(nonce, sizeof(nonce));
   len += wlcfg_wps_insertbytes(WPS_ID_ENROLLEE_NONCE, SIZE_128_BITS, buf, len, nonce);
   memcpy(i5_config.stored_m1_data.m1_nonce, nonce, SIZE_128_BITS);

   /* Public key */
   len += wlcfg_wps_insertbytes(WPS_ID_PUBLIC_KEY, i5_config.keys->pub_len, buf, len, i5_config.keys->pub_key);

   /* Auth type */
   aux16 = WPS_AUTHTYPE_OPEN | WPS_AUTHTYPE_WPAPSK | WPS_AUTHTYPE_WPA2PSK;
  aux16 |= MAP_WPS_AUTHTYPE_SAE;
   len += wlcfg_wps_insertshort(WPS_ID_AUTH_TYPE_FLAGS, buf, len, aux16);

   /* Encryption type */
   aux16 = WPS_ENCRTYPE_NONE | WPS_ENCRTYPE_TKIP | WPS_ENCRTYPE_AES | WPS_ENCRTYPE_GCMP256;
   len += wlcfg_wps_insertshort(WPS_ID_ENCR_TYPE_FLAGS, buf, len, aux16);

   /* Connection type */
   len += wlcfg_wps_insertbyte(WPS_ID_CONN_TYPE_FLAGS, buf, len, WPS_CONNTYPE_ESS);

   /* Configuration Method */
   aux16 = WPS_CONFMET_VIRT_PBC | WPS_CONFMET_PHY_PBC; /* VPBC | HPBC */
   len += wlcfg_wps_insertshort(WPS_ID_CONFIG_METHODS, buf, len, aux16);

   /* WPS State */
   len += wlcfg_wps_insertbyte(WPS_ID_SC_STATE, buf, len, 0x1);

   /* Manufecturer */
   tmp = nvram_safe_get("wps_mfstring");
   num = strlen(tmp);
   len += wlcfg_wps_insertbytes(WPS_ID_MANUFACTURER, num, buf, len, tmp);

   /* Model */
   tmp = nvram_safe_get("wps_modelname");
   num = strlen(tmp);
   len += wlcfg_wps_insertbytes(WPS_ID_MODEL_NAME, num, buf, len, tmp);

   /* Model No */
   tmp = nvram_safe_get("wps_modelnum");
   num = strlen(tmp);
   len += wlcfg_wps_insertbytes(WPS_ID_MODEL_NUMBER, num, buf, len, tmp);

   /* Serial Number */
   tmp = nvram_safe_get("boardnum");
   num = strlen(tmp);
   len += wlcfg_wps_insertbytes(WPS_ID_SERIAL_NUM, num, buf, len, tmp);

   /* Primary Device Type */
   aux16 = WPS_ID_PRIM_DEV_TYPE;
   *((unsigned short *)&buf[len]) = htons(aux16);
   len += 2;

   aux16 = SIZE_8_BYTES;
   *((unsigned short *)&buf[len]) = htons(aux16);
   len += 2;

   aux16 = WPS_DEVICE_TYPE_CAT_NW_INFRA;
   *((unsigned short *)&buf[len]) = htons(aux16);
   len += 2;
   memcpy(&buf[len], oui, sizeof(oui));
   len += sizeof(oui);

   aux16 = WPS_DEVICE_TYPE_SUB_CAT_NW_ROUTER;
   *((unsigned short *)&buf[len]) = htons(aux16);
   len += 2;

   /* Device Name */
   tmp = nvram_safe_get("wps_device_name");
   num = strlen(tmp);
   len += wlcfg_wps_insertbytes(WPS_ID_DEVICE_NAME, num, buf, len, tmp);

   /* RF Bands */
   len += wlcfg_wps_insertbyte(WPS_ID_RF_BAND, buf, len, band);	/* 0x1: 2GHz, 0x2: 5GHz */

   /* Association State */
   aux16 = 0;	/* Not ASSOC */
   len += wlcfg_wps_insertshort(WPS_ID_ASSOC_STATE, buf, len, aux16);

   /* DEV Password ID */
   aux16 = WPS_DEVICEPWDID_PUSH_BTN;	/* PBC */
   len += wlcfg_wps_insertshort(WPS_ID_DEVICE_PWD_ID, buf, len, aux16);

   /* Config Error */
   aux16 = WPS_ERROR_NO_ERROR;	/* No ERR */
   len += wlcfg_wps_insertshort(WPS_ID_CONFIG_ERROR, buf, len, aux16);

   /* OS Version */
   os_version |= wlcfg_get_nvram_val_uint("wps_os_version");
   os_version = htonl(os_version);
   len += wlcfg_wps_insertbytes(WPS_ID_OS_VERSION, 4, buf, len, &os_version);

   /* Vendor Extension */
   aux16 = WPS_ID_VENDOR_EXT;
   *((unsigned short *)&buf[len]) = htons(aux16);
   len += 2;

   aux16 = SIZE_6_BYTES;
   *((unsigned short *)&buf[len]) = htons(aux16);
   len += 2;

   memcpy(&buf[len], WFA_VENDOR_EXT_ID, SIZE_3_BYTES);
   len += SIZE_3_BYTES;

   buf[len] = WPS_WFA_SUBID_VERSION2;
   len++;
   buf[len] = SIZE_1_BYTE;
   len++;
   buf[len] = 0x20;     /* WPS Version - 2 */
   len++;

   /* Add broadcom vendor specific attribute */
   len += wlcfg_wps_insert_brcm_vndr_ext_m1_attr_elem(buf, len);

   i5_config.stored_m1_data.m1 = (unsigned char*)malloc(len);
   if (!(i5_config.stored_m1_data.m1)) {
    i5TraceDirPrint("malloc error\n");
    goto end;
   }
   i5_config.stored_m1_data.m1_len = len;
   memcpy(i5_config.stored_m1_data.m1, buf, len);
   ret = 1;	/* Sucess */
   i5TraceDirPrint("M1 creation is successful m1 len=[%d] \n", len);

end:

   if (!ret) {
    i5TraceDirPrint("M1 creation is failed \n");
   }
   return ret;
}

/* Get the MAP attribute from client BSS info for M2 or M8 message */
static unsigned char
wlcfg_get_map_attr(ieee1905_client_bssinfo_type *bssinfo, unsigned char wsc_msg_type)
{
  unsigned char aux8 = 0;

  /* For M8 directly set the attribute as backhaul STA */
  if (I5_WSC_IS_M8(wsc_msg_type)) {
    aux8 |= IEEE1905_BACKHAUL_STA;
    goto end;
  }

  if (I5_IS_BSS_FRONTHAUL(bssinfo->map_flag))
    aux8 |= IEEE1905_FRONTHAUL_BSS;

  if (I5_IS_BSS_BACKHAUL(bssinfo->map_flag))
    aux8 |= IEEE1905_BACKHAUL_BSS;

  if (bssinfo->TearDown)
    aux8 |= IEEE1905_TEAR_DOWN;

  if (I5_IS_BSS_PROF1_DISALLOWED(bssinfo->map_flag))
    aux8 |= IEEE1905_PROFILE1_BHSTA_DIS;

  if (I5_IS_BSS_PROF2_DISALLOWED(bssinfo->map_flag))
    aux8 |= IEEE1905_PROFILE2_BHSTA_DIS;

end:
  return aux8;
}

/* Insert vendor extension MAP attribute subelement */
static int
wlcfg_wps_insert_vndr_ext_map_attr_elem(unsigned char *buf, int bufIdx,
  ieee1905_client_bssinfo_type *bssinfo, unsigned char wsc_msg_type)
{
   unsigned short aux16, len_idx;
   int len = 0;

   /* Vendor Extension */
   aux16 = WPS_ID_VENDOR_EXT;
   *((unsigned short *)&buf[bufIdx + len]) = htons(aux16);
   len += 2;

   /* Save the index to store length in the end */
   len_idx = (bufIdx + len);
   len += 2;

   memcpy(&buf[bufIdx + len], WFA_VENDOR_EXT_ID, SIZE_3_BYTES);
   len += SIZE_3_BYTES;

   buf[bufIdx + len] = WPS_WFA_SUBID_VERSION2;
   len++;
   buf[bufIdx + len] = SIZE_1_BYTE;
   len++;
   buf[bufIdx + len] = 0x20;     /* WPS Version - 2 */
   len++;

   /* Multiap attributes */
   buf[bufIdx + len] = WPS_WFA_SUBID_MAP_EXT_ATTR;
   len++;
   buf[bufIdx + len] = SIZE_1_BYTE;
   len++;

   buf[bufIdx + len] = wlcfg_get_map_attr(bssinfo, wsc_msg_type);
   len++;

   /* Add the length field here */
   aux16 = (unsigned short)(len - 4); /* Exclude header of 2 bytes id and 2 bytes of length */
   *((unsigned short *)&buf[len_idx]) = htons(aux16);

   return len;
}

/* Insert broadcom vendor extension subelement */
static int
wlcfg_wps_insert_brcm_vndr_ext_map_attr_elem(unsigned char *buf, int bufIdx,
  ieee1905_client_bssinfo_type *bssinfo)
{
  unsigned char aux8, flags2 = 0;
  unsigned short aux16;
  int len = 0, len_idx, aux32;

  /* Vendor Extension */
  aux16 = WPS_ID_VENDOR_EXT;
  *((unsigned short *)&buf[bufIdx + len]) = htons(aux16);
  len += 2;

  /* Save the index to store length in the end */
  len_idx = (bufIdx + len);
  len += 2;

  memcpy(&buf[bufIdx + len], WLCFG_WPS_MAP_BCM_VENDOR_EXT_ID, SIZE_3_BYTES);
  len += SIZE_3_BYTES;

  /* Multiap attributes */
  buf[bufIdx + len] = WLCFG_WPS_MAP_SUBID_BCM_VENDOR_EXT_ATTR;
  len++;
  buf[bufIdx + len] = SIZE_1_BYTE;
  len++;

  aux8 = 0;

  if (I5_IS_BSS_GUEST(bssinfo->map_flag)) {
    aux8 |= WLCFG_WPS_MAP_BSS_GUEST;
  }

  if (bssinfo->Closed) {
    aux8 |= WLCFG_WPS_MAP_BSS_CLOSED;
  }

  if (I5_IS_BSS_BLOCK_STA_ON_BH(bssinfo->map_flag)) {
    aux8 |= WLCFG_WPS_MAP_BSS_BLOCK_STA_ON_BH;
  }

  if (bssinfo->disabled) {
    aux8 |= WLCFG_WPS_MAP_BSS_DISABLED;
  }

  if (bssinfo->isolate) {
    aux8 |= WLCFG_WPS_MAP_BSS_ISOLATE;
  }

  if (IS_MAP_BSSINFO_MRSNO_ENAB(bssinfo->flags)) {
    aux8 |= WLCFG_WPS_MAP_BSS_MRSNO;
  }

  buf[bufIdx + len] = aux8;
  len++;

  /* FBT data for this BSS */
  buf[bufIdx + len] = WLCFG_WPS_FBT_SUBID_BCM_VENDOR_EXT_ATTR;
  len++;
  buf[bufIdx + len] = SIZE_2_BYTES + SIZE_1_BYTE + SIZE_4_BYTES;
  len++;

  aux16 = bssinfo->fbt_info.mdid;
  *((unsigned short *)&buf[bufIdx + len]) = htons(aux16);
  len += SIZE_2_BYTES;
  buf[bufIdx + len] = bssinfo->fbt_info.ft_cap_policy;
  len++;
  aux32 = bssinfo->fbt_info.tie_reassoc_interval;
  *((unsigned int *)&buf[bufIdx + len]) = htonl(aux32);
  len += SIZE_4_BYTES;

  /* Flags2 data for Broadcom Vendor Specificc */
  buf[bufIdx + len] = WLCFG_WPS_FLAGS2_SUBID_BCM_VENDOR_EXT_ATTR;
  len++;
  buf[bufIdx + len] = SIZE_1_BYTE;  /* Length is 1 byte for flags2 */
  len++;

  /* Set individual bits based on flags */
  flags2 |= WLCFG_WPS_VS_MLO_EHT_VALID;  /* Valid bit is always set if we're here */
  if (IS_MAP_BSSINFO_VS_BSS_MLO_ENABLED(bssinfo->flags)) {
    flags2 |= WLCFG_WPS_VS_BSS_MLO_ENABLE;
  }
  if (IS_MAP_BSSINFO_VS_BSS_EHT_ENABLED(bssinfo->flags)) {
    flags2 |= WLCFG_WPS_VS_BSS_EHT_ENABLE;
  }

  buf[bufIdx + len] = flags2;
  len++;

  /* Master shared key (controller -> agent). Carried inside the encrypted+authenticated M2
   * settings. Its already generated in init time.
   */
  {
    buf[bufIdx + len] = WLCFG_WPS_MKEY_SUBID_BCM_VENDOR_EXT_ATTR;
    len++;
    buf[bufIdx + len] = I5_HLD_AUTH_KEY_SIZE;
    len++;
    (void)memcpy_s(&buf[bufIdx + len], I5_HLD_AUTH_KEY_SIZE, i5_config.master_shared_key,
      I5_HLD_AUTH_KEY_SIZE);
    len += I5_HLD_AUTH_KEY_SIZE;
    i5TraceInfo("Master shared key inserted into M2\n");
  }

  /* Add the length field here */
  aux16 = (unsigned short)(len - 4); /* Exclude header of 2 bytes id and 2 bytes of length */
  *((unsigned short *)&buf[len_idx]) = htons(aux16);

  return len;
}

/* Parse broadcom specific vendor extension attribute subelement from M1 */
static int
Wlcfg_parse_m1_brcm_vndr_data(unsigned char *p, unsigned short vndr_data_len,
		  wlcfg_m1_brcm_vndr_data *m1_vndr_data)
{
  bool present = FALSE;
  int ret = -1;
  unsigned char id, len;
  unsigned char *q = p;

  while (((q - p) + 2) <= vndr_data_len) {
    id = *q;
    q++;
    len = *q;
    q++;
    if (len > vndr_data_len - (q - p)) {
      i5TraceDirPrint("Incorrect len [%d] exceeds remaining vendor data (available %zu)\n",
        len, vndr_data_len - (q - p));
      goto end;
    }
    if (id == WLCFG_WPS_VER_SUBID_BCM_VENDOR_EXT_ATTR) {
      if (len < SIZE_2_BYTES) {
        i5TraceDirPrint("Invalid length for M1 multiap broadcom vendor extension attr %d \n", len);
        goto end;
      }
      m1_vndr_data->version_flags = ntohs(*((unsigned short *)q));
      present = TRUE;
      break;
    }
    q += len;
  }

  if (!present) {
    i5TraceInfo("MultiAp extension M1 broadcom vendor attribute is not present\n");
    goto end;
  }
  ret = 0;
  i5TraceInfo("version is 0x%02x\n\n", m1_vndr_data->version_flags);

end:
  return ret;
}

/* Create M2 of M8. This same function is used to create M2 and M8. If it is M8 it skips adding
 * some of the attributes
 */
int
Wlcfg_proto_create_m2(unsigned char band, i5_m1_parsed_data_t *parsed_m1_data,
  ieee1905_client_bssinfo_type *bssinfo, i5_dm_device_type *pdevice, unsigned char wsc_msg_type)
{
  char *tmp;
  unsigned char *m2 = NULL, *pmem = NULL, *buf;
  unsigned char nonce[SIZE_128_BITS], hmac[SIZE_256_BITS], *hmacData = NULL, uuid[SIZE_UUID];
  unsigned char authKey[SIZE_256_BITS], keyWrapKey[SIZE_128_BITS], emsk[SIZE_256_BITS];
  unsigned short aux16 = 0;
  unsigned char oui[4] = {0x00, 0x50, 0xf2, 0x00};
  int m2_len = 0, len=0, num, ret = 0;
  uint os_version = 0x80000000;

  if (!bssinfo || !parsed_m1_data || !parsed_m1_data->m1_len || !parsed_m1_data->m1) {
    i5TraceDirPrint("Invalid data \n");
    goto end;
  }

  /* M2 msg build started */
  pmem = i5_config.g_tlv_buf;
  buf = pmem;
  len = 0;

  /* Version */
  len += wlcfg_wps_insertbyte(WPS_ID_VERSION, buf, len, 0x10);
  /* Mesage Type(M2 or M8) */
  if (I5_WSC_IS_M2(wsc_msg_type)) {
    len += wlcfg_wps_insertbyte(WPS_ID_MSG_TYPE, buf, len, WPS_ID_MESSAGE_M2);
  } else if (I5_WSC_IS_M8(wsc_msg_type)) {
    len += wlcfg_wps_insertbyte(WPS_ID_MSG_TYPE, buf, len, WPS_ID_MESSAGE_M8);
  } else {
    i5TraceDirPrint("Unknown WSC Message Type 0x%x\n", wsc_msg_type);
    goto end;
  }
  /* Enrolee Nonce */
  len += wlcfg_wps_insertbytes(WPS_ID_ENROLLEE_NONCE, SIZE_128_BITS, buf, len, parsed_m1_data->m1_nonce);

  /* Registrar Nonce */
  bcm_RAND_bytes(nonce, sizeof(nonce));
  len += wlcfg_wps_insertbytes(WPS_ID_REGISTRAR_NONCE, SIZE_128_BITS, buf, len, nonce);

  /* Below attribute required only in M2. Not required in M8 */
  if (I5_WSC_IS_M2(wsc_msg_type)) {
    /* Registrar UUID */
    bcm_RAND_bytes(uuid, sizeof(uuid));
    len += wlcfg_wps_insertbytes(WPS_ID_UUID_R, SIZE_UUID, buf, len, uuid);
  }

  /* Public key */
  len += wlcfg_wps_insertbytes(WPS_ID_PUBLIC_KEY, i5_config.keys->pub_len, buf, len, i5_config.keys->pub_key);

  /* Key derivation (no bytes are written to the output buffer in the next
  * block of code, we just obtain three cryptographic keys that are needed
  * later
  */
  {
    unsigned char kdk[SIZE_256_BITS], digest[3*SIZE_256_BITS];
    unsigned char data[SIZE_128_BITS + MAC_ADDR_LEN + SIZE_128_BITS];
    unsigned int data_len = 0;

    memcpy(&data[data_len], parsed_m1_data->m1_nonce, SIZE_128_BITS);
    data_len += SIZE_128_BITS;
    eacopy(parsed_m1_data->m1_mac, &data[data_len]);
    data_len += MAC_ADDR_LEN;
    memcpy(&data[data_len], nonce, SIZE_128_BITS);
    data_len += SIZE_128_BITS;

    hmac_sha256(parsed_m1_data->DHKey, SIZE_256_BITS, data, data_len, kdk, NULL);
    wlcfg_derivekey(kdk, (unsigned char *)txt, (unsigned int)strlen(txt), digest, KDF_KEY_BITS);
    memcpy(authKey, digest, SIZE_256_BITS);
    memcpy(keyWrapKey, digest + SIZE_256_BITS, SIZE_128_BITS);
    memcpy(emsk, digest + SIZE_256_BITS + SIZE_128_BITS, SIZE_256_BITS);
  }

  /* Below attributes required only in M2. Not required in M8 */
  if (I5_WSC_IS_M2(wsc_msg_type)) {
    /* Auth type */
    aux16 = WPS_AUTHTYPE_OPEN | WPS_AUTHTYPE_WPAPSK | WPS_AUTHTYPE_WPA2PSK;
    if (bssinfo->AuthType & MAP_WPS_AUTHTYPE_SAE) {
      aux16 |= MAP_WPS_AUTHTYPE_SAE;
    }
    len += wlcfg_wps_insertshort(WPS_ID_AUTH_TYPE_FLAGS, buf, len, aux16);

    /* Encryption type */
    aux16 = WPS_ENCRTYPE_NONE | WPS_ENCRTYPE_TKIP | WPS_ENCRTYPE_AES | WPS_ENCRTYPE_GCMP256;
    len += wlcfg_wps_insertshort(WPS_ID_ENCR_TYPE_FLAGS, buf, len, aux16);

    /* Connection type */
    len += wlcfg_wps_insertbyte(WPS_ID_CONN_TYPE_FLAGS, buf, len, WPS_CONNTYPE_ESS);

    /* Configuration Method */
    aux16 = WPS_CONFMET_VIRT_PBC | WPS_CONFMET_PHY_PBC; /* VPBC | HPBC */
    len += wlcfg_wps_insertshort(WPS_ID_CONFIG_METHODS, buf, len, aux16);

    /* Manufecturer */
    tmp = nvram_safe_get("wps_device_name");
    num = strlen(tmp);
    len += wlcfg_wps_insertbytes(WPS_ID_MANUFACTURER, num, buf, len, tmp);

    /* Model */
    tmp = nvram_safe_get("wps_device_name");
    num = strlen(tmp);
    len += wlcfg_wps_insertbytes(WPS_ID_MODEL_NAME, num, buf, len, tmp);

    /* Model No */
    tmp = nvram_safe_get("wps_modelnum");
    num = strlen(tmp);
    len += wlcfg_wps_insertbytes(WPS_ID_MODEL_NUMBER, num, buf, len, tmp);

    /* Serial Number */
    tmp = nvram_safe_get("boardnum");
    num = strlen(tmp);
    len += wlcfg_wps_insertbytes(WPS_ID_SERIAL_NUM, num, buf, len, tmp);

    /* Primary Device Type */
    aux16 = WPS_ID_PRIM_DEV_TYPE;
    *((unsigned short *)&buf[len]) = htons(aux16);
    len += 2;

    aux16 = SIZE_8_BYTES;
    *((unsigned short *)&buf[len]) = htons(aux16);
    len += 2;

    aux16 = WPS_DEVICE_TYPE_CAT_NW_INFRA;
    *((unsigned short *)&buf[len]) = htons(aux16);
    len += 2;
    memcpy(&buf[len], oui, sizeof(oui));
    len += sizeof(oui);

    aux16 = WPS_DEVICE_TYPE_SUB_CAT_NW_ROUTER;
    *((unsigned short *)&buf[len]) = htons(aux16);
    len += 2;

    /* Device Name */
    tmp = nvram_safe_get("wps_device_name");
    num = strlen(tmp);
    len += wlcfg_wps_insertbytes(WPS_ID_DEVICE_NAME, num, buf, len, tmp);

    /* RF Bands */
    len += wlcfg_wps_insertbyte(WPS_ID_RF_BAND, buf, len, band);	/* 0x1: 2GHz, 0x2: 5GHz */

    /* Association State */
    aux16 = 1;	/* 0 Not ASSOC, 1 ASSOC */
    len += wlcfg_wps_insertshort(WPS_ID_ASSOC_STATE, buf, len, aux16);

    /* Config Error */
    aux16 = WPS_ERROR_NO_ERROR;	/* No ERR */
    len += wlcfg_wps_insertshort(WPS_ID_CONFIG_ERROR, buf, len, aux16);

    /* DEV Password ID */
    aux16 = WPS_DEVICEPWDID_PUSH_BTN;	/* PBC */
    len += wlcfg_wps_insertshort(WPS_ID_DEVICE_PWD_ID, buf, len, aux16);

    /* OS Version */
    os_version |= wlcfg_get_nvram_val_uint("wps_os_version");
    os_version = htonl(os_version);
    len += wlcfg_wps_insertbytes(WPS_ID_OS_VERSION, 4, buf, len, &os_version);
  } /* I5_WSC_IS_M2(wsc_msg_type) */

  {
    /* Encryption Settings */
    unsigned char settings[512], hash[SIZE_256_BITS];
    int settings_len = 0, cipher_len = 0;
    unsigned char *cipher = NULL, iv[SIZE_128_BITS];
    unsigned short AuthType; /* Of Type IEEE1905_AUTH_XXX */

    /* SSID */
    settings_len += wlcfg_wps_insertbytes(WPS_ID_SSID, (unsigned short)bssinfo->ssid.SSID_len,
      settings, settings_len, bssinfo->ssid.SSID);

    /* Auth Type */
    if (I5_WSC_IS_M2(wsc_msg_type) &&
      (bssinfo->AuthType != IEEE1905_AUTH_OPEN) &&
      (pdevice->BasicCaps & IEEE1905_AP_CAPS_FLAGS_RSNO)) {
      AuthType = IEEE1905_AUTH_INVALID;
    } else {
      AuthType = bssinfo->AuthType;
      AuthType &= ~IEEE1905_AUTH_DPP; /* Remove DPP auth type in WSC M2/M8 */
    }
    settings_len += wlcfg_wps_insertshort(WPS_ID_AUTH_TYPE, settings, settings_len,
      AuthType);

    /* Encryption Type */
    settings_len += wlcfg_wps_insertshort(WPS_ID_ENCR_TYPE, settings, settings_len,
      bssinfo->EncryptType);

    /* Network Key */
    settings_len += wlcfg_wps_insertbytes(WPS_ID_NW_KEY,
      (unsigned short)bssinfo->NetworkKey.key_len, settings, settings_len, bssinfo->NetworkKey.key);

    /* MAC */
    settings_len += wlcfg_wps_insertbytes(WPS_ID_MAC_ADDR, MAC_ADDR_LEN, settings,
      settings_len, parsed_m1_data->m1_mac);

    /* Vendor  Extension elements */
    settings_len += wlcfg_wps_insert_vndr_ext_map_attr_elem(settings, settings_len, bssinfo,
      wsc_msg_type);

    /* BRCM vendor specific attribute required only in M2. Not required in M8 */
    if (I5_WSC_IS_M2(wsc_msg_type)) {
      /* If the sending device supports BRCM vendor OUI parse, send it */
      if (parsed_m1_data->m1_vndr_data.version_flags & WLCFG_VNDR_VERSION_FLAGS_OUI_PARSE_IN_M2) {
        settings_len += wlcfg_wps_insert_brcm_vndr_ext_map_attr_elem(settings, settings_len, bssinfo);
      }

      if (parsed_m1_data->m1_vndr_data.version_flags & WLCFG_VNDR_VERSION_FLAGS_CTRL_CHAN_SELECT) {
        pdevice->flags |= I5_CONFIG_FLAG_CTRL_CHAN_SELECT;
      }

      if (parsed_m1_data->m1_vndr_data.version_flags & WLCFG_VNDR_VERSION_FLAGS_GEN_REQ_CAPAB) {
        pdevice->dev_flags |= I5_DEV_FLAG_GEN_REQ_CAPAB;
      }

      /* Agent asked to send master key. So, we can think that the agent will get master key */
      if (parsed_m1_data->m1_vndr_data.version_flags & WLCFG_VNDR_VERSION_FLAGS_SEND_MASTER_KEY) {
        pdevice->dev_flags |= I5_DEV_FLAG_HAS_MASTER_KEY;
      }
    } /* I5_WSC_IS_M2(wsc_msg_type) */

    i5TraceInfo("%s Configuration settings \n", I5_WSC_MSG_TYPE_STR(wsc_msg_type));
    i5TraceInfo("SSID => %s\n", bssinfo->ssid.SSID);
    i5TraceInfo("Auth Type => 0x%x\n", AuthType);
    i5TraceInfo("Encr Type => 0x%x\n", bssinfo->EncryptType);
    i5TraceInfo("Flags => 0x%x\n", bssinfo->flags);

    hmac_sha256(authKey, SIZE_256_BITS, settings, settings_len, hash, NULL);

    /* Hash */
    settings_len += wlcfg_wps_insertbytes(WPS_ID_KEY_WRAP_AUTH, 8, settings, settings_len, hash);
    wlcfg_encrypt_data(settings, settings_len, keyWrapKey, &cipher, &cipher_len, iv);

    /* Add encrypted settings */
    aux16 =  WPS_ID_ENCR_SETTINGS;
    *((unsigned short *)&buf[len]) = htons(aux16);
    len += 2;

    aux16 = sizeof(iv) + cipher_len;
    *((unsigned short *)&buf[len]) = htons(aux16);
    len += 2;

    memcpy(&buf[len], iv, sizeof(iv));
    len += sizeof(iv);
    memcpy(&buf[len], cipher, cipher_len);
    len += cipher_len;
    if (cipher) {
      free(cipher);
      cipher = NULL;
    }
  }

  /* BSS index attribute */
  if (I5_WSC_IS_M2(wsc_msg_type) &&
    (pdevice->BasicCaps & IEEE1905_AP_CAPS_FLAGS_RSNO)) {
    len += wlcfg_wps_insertbyte(WPS_ID_BSS_INDEX, buf, len, bssinfo->bssidx);
  }

  /* Authenticator */
  hmacData = (unsigned char *)malloc(len + parsed_m1_data->m1_len);
  if (!hmacData) {
    i5TraceDirPrint("malloc failed \n");
    goto end;
  }
  memcpy(hmacData, parsed_m1_data->m1, parsed_m1_data->m1_len);
  memcpy(hmacData + parsed_m1_data->m1_len, buf, len);
  hmac_sha256(authKey, SIZE_256_BITS, hmacData, len + parsed_m1_data->m1_len, hmac, NULL);
  len += wlcfg_wps_insertbytes(WPS_ID_AUTHENTICATOR, SIZE_8_BYTES, buf, len, hmac);

  /* Both M2 and M8 will be in single list */
  m2 = (unsigned char*)malloc(len);
  if(!(m2)) {
    i5TraceDirPrint("malloc failed \n");
    goto end;
  }
  m2_len = len;
  memcpy(m2, buf, len);
  i5DmM2New(m2, m2_len);

  ret = 1;	/* Success */
  i5TraceInfo("%s creation is successful data len=[%d] \n", I5_WSC_MSG_TYPE_STR(wsc_msg_type), len);

end:
  if (!ret) {
    i5TraceDirPrint("%s creation is failed \n", I5_WSC_MSG_TYPE_STR(wsc_msg_type));
  }

  if (hmacData) {
    free(hmacData);
    hmacData = NULL;
  }

   return ret;
}

/* Parse M1 Message and store Information in a Structure */
int
Wlcfg_parse_m1(i5_m1_parsed_data_t *parsed_m1_data)
{
  int ret = 0;
  bool m1_mac_present, m1_nonce_present, m1_pubkey_present;
  unsigned char *p, *q;
  unsigned short attr_type, attr_len;
  unsigned char secret[SIZE_PUB_KEY];
  unsigned short secret_len;

  if (!parsed_m1_data || !parsed_m1_data->m1_len || !parsed_m1_data->m1) {
    i5TraceDirPrint("Invalid data \n");
    goto end;
  }

  m1_mac_present = m1_nonce_present = m1_pubkey_present = FALSE;
  p = parsed_m1_data->m1;

  while ((p - parsed_m1_data->m1) < parsed_m1_data->m1_len) {
    if ((parsed_m1_data->m1_len - (p - parsed_m1_data->m1)) < 4) {
      i5TraceDirPrint("Truncated m1 attribute header (expected >= 4, got %zu)\n",
        parsed_m1_data->m1_len - (p - parsed_m1_data->m1));
      goto end;
    }

    attr_type = ntohs(*((unsigned short *)p));
    p += 2;
    attr_len = ntohs(*((unsigned short *)p));
    p += 2;

    if (attr_len > (parsed_m1_data->m1_len - (p - parsed_m1_data->m1))) {
      i5TraceDirPrint("Incorrect len [%d] exceeds remaining m1 data (available %zu)\n",
        attr_len, parsed_m1_data->m1_len - (p - parsed_m1_data->m1));
      goto end;
    }

    /* MAC Address received in M1 Message */
    if (attr_type == WPS_ID_MAC_ADDR) {

      if (attr_len != MAC_ADDR_LEN) {
        i5TraceDirPrint("Incorrect len [%d] for mac addr\n", attr_len);
        goto end;
      }
      memcpy(parsed_m1_data->m1_mac, p, attr_len);
      m1_mac_present = TRUE;

    /* Nounce received in M1 Message */
    } else if (attr_type == WPS_ID_ENROLLEE_NONCE) {

      if (attr_len != SIZE_128_BITS) {
        i5TraceDirPrint("Incorrect len [%d] for enrolee nonce\n", attr_len);
        goto end;
      }
      memcpy(parsed_m1_data->m1_nonce, p, attr_len);
      m1_nonce_present = TRUE;

    /* Public Key received in M1 Message */
    } else if (attr_type == WPS_ID_PUBLIC_KEY) {

      if (attr_len != SIZE_PUB_KEY) {
        i5TraceDirPrint("Incorrect len [%d] for public key\n", attr_len);
        goto end;
      }

      parsed_m1_data->m1_pubkey_len = attr_len;
      parsed_m1_data->m1_pubkey = (unsigned char *)malloc(attr_len);
      if (!parsed_m1_data->m1_pubkey) {
        i5TraceDirPrint("Malloc failed\n");
        goto end;
      }
      memcpy(parsed_m1_data->m1_pubkey, p, attr_len);
      m1_pubkey_present = TRUE;

    /* Vendor data received in M1 Message */
    } else if (attr_type == WPS_ID_VENDOR_EXT) {
      q = p;

      if ((attr_len >= SIZE_3_BYTES) &&
        (memcmp(q, WLCFG_WPS_MAP_BCM_VENDOR_EXT_ID, SIZE_3_BYTES) == 0)) {
        Wlcfg_parse_m1_brcm_vndr_data(q + 3, attr_len - 3, &parsed_m1_data->m1_vndr_data);
      }
    }

    p += attr_len;
  } /* While ends */

  if (!m1_mac_present || !m1_nonce_present || !m1_pubkey_present) {
    i5TraceDirPrint("Inclomplete m1 message received\n");
    goto end;
  }

  /* Secret DH Key derivation from M1's Public Key & Controller's Private Key, used in M2 Creation */
  if (wlcfg_generate_dh_secret_key(secret, &secret_len, parsed_m1_data->m1_pubkey,
    parsed_m1_data->m1_pubkey_len, i5_config.keys->priv_key, i5_config.keys->priv_len) != 1) {

    i5TraceDirPrint("Secret DH key derivation failed \n");
    goto end;
  }

  if (SHA256(secret, secret_len, parsed_m1_data->DHKey) == NULL) {
    i5TraceDirPrint("Secret key generation failed \n");
    goto end;
  }

  ret = 1; /* Success */
  i5TraceInfo("M1 parsing is successful m1 len=[%d] \n", parsed_m1_data->m1_len);

end:
  if (!ret) { /* Failure */
    i5TraceDirPrint("M1 parsing is failed \n");
  }
  return ret;
}

/* Parse vendor extension MAP attribute subelement */
static int
Wlcfg_parse_map_ext_attribute(unsigned char *p, unsigned short vndr_data_len,
		  ieee1905_client_bssinfo_type *bssinfo)
{
  bool present = FALSE;
  int ret = -1;
  unsigned char id, len, map_attr = 0;
  unsigned char *q = p;

  while (((q - p) + 2) <= vndr_data_len) {
    id = *q;
    q++;
    len = *q;
    q++;
    if (len > vndr_data_len - (q - p)) {
      i5TraceDirPrint("Incorrect len [%d] exceeds remaining vendor data (available %zu)\n",
        len, vndr_data_len - (q - p));
      goto end;
    }
    if (id == WPS_WFA_SUBID_MAP_EXT_ATTR) {
      if (len < SIZE_1_BYTE) {
        i5TraceDirPrint("Invalid length for multiap extension attr %d \n", len);
        goto end;
      }
      map_attr = *q;
      present = TRUE;
      break;
    }
    q += len;
  }
  if (!present) {
    i5TraceDirPrint("MultiAp extension attribute is not present\n");
    goto end;
  }
  if (map_attr & IEEE1905_BACKHAUL_BSS) {
    bssinfo->map_flag |= IEEE1905_MAP_FLAG_BACKHAUL;
  }
  if (map_attr & IEEE1905_FRONTHAUL_BSS) {
    bssinfo->map_flag |= IEEE1905_MAP_FLAG_FRONTHAUL;
  }
  bssinfo->TearDown = (unsigned char)(map_attr & IEEE1905_TEAR_DOWN ? 1 : 0);
  if (map_attr & IEEE1905_PROFILE1_BHSTA_DIS) {
    bssinfo->map_flag |= IEEE1905_MAP_FLAG_PROF1_DISALLOWED;
  }
  if (map_attr & IEEE1905_PROFILE2_BHSTA_DIS) {
    bssinfo->map_flag |= IEEE1905_MAP_FLAG_PROF2_DISALLOWED;
  }
  if (map_attr & IEEE1905_BACKHAUL_STA) {
    bssinfo->map_flag |= IEEE1905_MAP_FLAG_STA;
  }
  ret = 0;

end:
  return ret;
}

/* Parse broadcom specific vendor extension MAP attribute subelement */
static int
Wlcfg_parse_map_brcm_vndr_data(unsigned char *p, unsigned short vndr_data_len,
		  ieee1905_client_bssinfo_type *bssinfo)
{
  int ret = 0;
  unsigned char idx, map_attr = 0;
  bcm_tlv_t *tlv = NULL;
  int tlv_len = (int)vndr_data_len;

  for (tlv = (bcm_tlv_t *)p; tlv != NULL;
    tlv = (bcm_tlv_t *)bcm_next_tlv(tlv, &tlv_len)) {
    if (tlv->id == WLCFG_WPS_MAP_SUBID_BCM_VENDOR_EXT_ATTR) {
      if (tlv->len < SIZE_1_BYTE) {
        i5TraceInfo("Invalid length for multiap broadcom vendor extension attr %d \n", tlv->len);
        continue;
      }
      bssinfo->flags |= MAP_BSSINFO_BRCM_VS_TLV;
      map_attr = tlv->data[0];
      bssinfo->Closed = (unsigned char)(map_attr & WLCFG_WPS_MAP_BSS_CLOSED ? 1 : 0);
      bssinfo->disabled = (unsigned char)(map_attr & WLCFG_WPS_MAP_BSS_DISABLED ? 1 : 0);
      bssinfo->isolate = (unsigned char)(map_attr & WLCFG_WPS_MAP_BSS_ISOLATE ? 1 : 0);
      if(map_attr & WLCFG_WPS_MAP_BSS_GUEST) {
        bssinfo->map_flag |= IEEE1905_MAP_FLAG_GUEST;
      }
      if(map_attr & WLCFG_WPS_MAP_BSS_BLOCK_STA_ON_BH) {
        bssinfo->map_flag |= IEEE1905_MAP_FLAG_BLOCK_STA_ON_BH;
      }
      if(map_attr & WLCFG_WPS_MAP_BSS_MRSNO) {
        bssinfo->flags |= MAP_BSSINFO_MRSNO;
      }
    } else if (tlv->id == WLCFG_WPS_FBT_SUBID_BCM_VENDOR_EXT_ATTR) {
      if (tlv->len < (SIZE_2_BYTES + SIZE_1_BYTE + SIZE_4_BYTES)) {
        i5TraceInfo("Invalid length for mdid broadcom vendor extension attr %d \n", tlv->len);
        continue;
      }
      bssinfo->flags |= MAP_BSSINFO_BRCM_VS_FBT_TLV;
      idx = 0;
      bssinfo->fbt_info.mdid = ntohs(*((unsigned short *)&tlv->data[idx]));
      idx += SIZE_2_BYTES;
      bssinfo->fbt_info.ft_cap_policy = tlv->data[idx];
      idx += SIZE_1_BYTE;
      bssinfo->fbt_info.tie_reassoc_interval = ntohl(*((unsigned int *)&tlv->data[idx]));
    } else if (tlv->id == WLCFG_WPS_FLAGS2_SUBID_BCM_VENDOR_EXT_ATTR) {
      unsigned char flags2;

      if (tlv->len < SIZE_1_BYTE) {
        i5TraceInfo("Invalid length for flags2 broadcom vendor extension attr %d \n", tlv->len);
        continue;
      }

      flags2 = tlv->data[0];

      /* Parse individual bits into bssinfo flags */
      if (flags2 & WLCFG_WPS_VS_MLO_EHT_VALID) {
        bssinfo->flags |= MAP_BSSINFO_VS_MLO_EHT_VALID;
        if (flags2 & WLCFG_WPS_VS_BSS_MLO_ENABLE) {
          bssinfo->flags |= MAP_BSSINFO_VS_BSS_MLO_ENABLED;
        }
        if (flags2 & WLCFG_WPS_VS_BSS_EHT_ENABLE) {
          bssinfo->flags |= MAP_BSSINFO_VS_BSS_EHT_ENABLED;
        }
      }
    } else if (tlv->id == WLCFG_WPS_MKEY_SUBID_BCM_VENDOR_EXT_ATTR) {
      /* Master shared key from controller (inside encrypted M2 settings) */
      if (tlv->len != I5_HLD_AUTH_KEY_SIZE) {
        i5TraceInfo("Invalid length for master key vendor extension attr %d \n", tlv->len);
        continue;
      }
      if (i5WlCfgStoreMasterKey(tlv->data) != 0) {
        i5TraceError("Failed to store master shared key received in M2\n");
      } else {
        i5Trace("Master shared key received and stored from M2\n");
      }
    } else {
      i5TraceInfo("Unknow Vendor extension attribute id[%d] len[%d]\n", tlv->id, tlv->len);
      continue;
    }
  }

  return ret;
}

/* Process M2 or M8 from parsed Data */
int
Wlcfg_proto_process_m2(i5_m2_parsed_data_t *parsed_m2_data, ieee1905_client_bssinfo_type *bssinfo,
  unsigned char wsc_msg_type)
{
  int ret = -1;
  unsigned char *p;
  unsigned int i;
  unsigned char diff = 0;
  /* Data from m1 and m2 */
  unsigned char *plain_txt = NULL;
  unsigned char authKey[SIZE_256_BITS], keyWrapKey[SIZE_128_BITS], emsk[SIZE_256_BITS];

  if (!i5_config.stored_m1_data.m1 || !parsed_m2_data->m2 || !bssinfo) {
    i5TraceDirPrint("%s: Invalid data \n", I5_WSC_MSG_TYPE_STR(wsc_msg_type));
    goto end;
  }

  /* Compute keys */
  {
  unsigned char kdk[SIZE_256_BITS], digest[3*SIZE_256_BITS];
  unsigned char data[SIZE_128_BITS + MAC_ADDR_LEN + SIZE_128_BITS];
  unsigned int len = 0;

  memcpy(&data[len], i5_config.stored_m1_data.m1_nonce, SIZE_128_BITS);
  len += SIZE_128_BITS;
  eacopy(i5_config.stored_m1_data.m1_mac, &data[len]);
  len += MAC_ADDR_LEN;
  memcpy(&data[len], parsed_m2_data->m2_nonce, SIZE_128_BITS);
  len += SIZE_128_BITS;

  hmac_sha256(parsed_m2_data->DHKey, SIZE_256_BITS, data, len, kdk, NULL);
  wlcfg_derivekey(kdk, (unsigned char *)txt, (unsigned int)strlen(txt), digest, KDF_KEY_BITS);
  memcpy(authKey, digest, SIZE_256_BITS);
  memcpy(keyWrapKey, digest + SIZE_256_BITS, SIZE_128_BITS);
  memcpy(emsk, digest + SIZE_256_BITS + SIZE_128_BITS, SIZE_256_BITS);
  }

  /* Check Autentication */
  {
  /* Concatenate M1 and M2 (excluding the last 12 bytes, where the
  * authenticator attribute is contained) and calculate the HMAC, then
  * check it against the actual authenticator attribute value.
  */
  unsigned char hash[SIZE_256_BITS];
  int len = i5_config.stored_m1_data.m1_len + parsed_m2_data->m2_len - 12;
  unsigned char *hashData = (unsigned char *)malloc(len);
  if (!hashData) {
    i5TraceDirPrint("Malloc failed \n");
    goto end;
  }
  memcpy(hashData, i5_config.stored_m1_data.m1, i5_config.stored_m1_data.m1_len);
  memcpy(hashData + i5_config.stored_m1_data.m1_len, parsed_m2_data->m2, parsed_m2_data->m2_len -12);
  hmac_sha256(authKey, SIZE_256_BITS, hashData, len, hash, NULL);
  /* Constant-time compare to avoid a timing side-channel on the secret hash */
  for (i = 0; i < SIZE_8_BYTES; i++) {
    diff |= (parsed_m2_data->m2_authenticator[i] ^ hash[i]);
  }
  free(hashData);
  hashData = NULL;
  if (diff != 0) {
    i5TraceDirPrint("%s authentication is failed \n", I5_WSC_MSG_TYPE_STR(wsc_msg_type));
    goto end;
  }
  }

  /* Decrypt the encryption settings */
  {
  unsigned char *cipher, iv[SIZE_128_BITS];
  int cipher_len = 0, plain_len = 0;

  memcpy(iv, parsed_m2_data->m2_encrypted_settings, SIZE_128_BITS);
  cipher = parsed_m2_data->m2_encrypted_settings + SIZE_128_BITS;
  cipher_len = parsed_m2_data->m2_encrypted_settings_len - SIZE_128_BITS;
  wlcfg_decrypt_data(cipher, cipher_len, iv, keyWrapKey, &plain_txt, &plain_len);

  i5TraceInfo("After decrypt text len = %d\n", plain_len);
  p = plain_txt;
  while ((p - plain_txt) < plain_len) {
    unsigned short attr_type, attr_len;

    if ((plain_len - (p - plain_txt)) < 4) {
      i5TraceDirPrint("Truncated decrypted attribute header (expected >= 4, got %zu)\n",
        plain_len - (p - plain_txt));
      goto end;
    }

    attr_type = ntohs(*((unsigned short *)p));
    p += 2;
    attr_len = ntohs(*((unsigned short *)p));
    p += 2;

    if (attr_len > (plain_len - (p - plain_txt))) {
      i5TraceDirPrint("Incorrect len [%d] exceeds remaining decrypted data (available %zu)\n",
        attr_len, plain_len - (p - plain_txt));
      goto end;
    }

    if (attr_type == WPS_ID_SSID) {
      if (attr_len > IEEE1905_MAX_SSID_LEN) {
        i5TraceError("attr_len [%d] greater than max ssid len %d\n", attr_len, IEEE1905_MAX_SSID_LEN);
        goto end;
      }
      memcpy(bssinfo->ssid.SSID, p, attr_len);
      bssinfo->ssid.SSID_len = (unsigned char)attr_len;
      p += attr_len;
    } else if (attr_type == WPS_ID_AUTH_TYPE) {
      if (attr_len != 2)
        goto end;
      bssinfo->AuthType = ntohs(*((unsigned short *)p));
      p += attr_len;
    } else if (attr_type == WPS_ID_ENCR_TYPE) {
      if (attr_len != 2)
        goto end;
      bssinfo->EncryptType = ntohs(*((unsigned short *)p));
      p += attr_len;
    } else if (attr_type == WPS_ID_NW_KEY) {
      if (attr_len > IEEE1905_MAX_KEY_LEN) {
        i5TraceError("attr_len [%d] greater than max key len %d\n", attr_len, IEEE1905_MAX_KEY_LEN);
        goto end;
      }
      memcpy(bssinfo->NetworkKey.key, p, attr_len);
      bssinfo->NetworkKey.key_len = (unsigned char)attr_len;
      p += attr_len;
    } else if (attr_type == WPS_ID_MAC_ADDR) {
      if (attr_len != MAC_ADDR_LEN)
        goto end;
      memcpy(bssinfo->ALID, p, attr_len);
      p += attr_len;
    } else if (attr_type == WPS_ID_VENDOR_EXT) {
      unsigned char *q = p;

      if (attr_len >= SIZE_3_BYTES && memcmp(q, WFA_VENDOR_EXT_ID, SIZE_3_BYTES) == 0) {
        if (Wlcfg_parse_map_ext_attribute(q + 3, attr_len - 3, bssinfo) != 0) {
          goto end;
        }
      } else if (attr_len >= SIZE_3_BYTES && memcmp(q, WLCFG_WPS_MAP_BCM_VENDOR_EXT_ID, SIZE_3_BYTES) == 0) {
        Wlcfg_parse_map_brcm_vndr_data(q + 3, attr_len - 3, bssinfo);
      }
      p += attr_len;
    } else {
      p += attr_len;
    }
  }

  i5TraceInfo("Retrieved %s Configuration settings from wsc %s \n",
    (I5_WSC_IS_M2(wsc_msg_type) ? "AP" : "bSTA"), I5_WSC_MSG_TYPE_STR(wsc_msg_type));
  i5TraceInfo("SSID => %s\n", bssinfo->ssid.SSID);
  i5TraceInfo("Auth Type => %x\n", bssinfo->AuthType);
  i5TraceInfo("Encr Type => %x\n", bssinfo->EncryptType);
  i5TraceInfo("Backhaul BSS => %d\n", I5_IS_BSS_BACKHAUL(bssinfo->map_flag));
  i5TraceInfo("Fronthaul BSS => %d\n", I5_IS_BSS_FRONTHAUL(bssinfo->map_flag));
  i5TraceInfo("Tear Down => %d\n", bssinfo->TearDown);
  i5TraceInfo("Profile1 Backhaul STA Disallowed => %d\n", I5_IS_BSS_PROF1_DISALLOWED(bssinfo->map_flag));
  i5TraceInfo("Profile2 Backhaul STA Disallowed => %d\n", I5_IS_BSS_PROF2_DISALLOWED(bssinfo->map_flag));
  i5TraceInfo("Guest => %d\n", I5_IS_BSS_GUEST(bssinfo->map_flag));
  i5TraceInfo("Closed => %d\n", bssinfo->Closed);
  i5TraceInfo("Disabled => %d\n", bssinfo->disabled);
  i5TraceInfo("mdid => %d\n", bssinfo->fbt_info.mdid);
  i5TraceInfo("ft_cap_policy => %d\n", bssinfo->fbt_info.ft_cap_policy);
  i5TraceInfo("tie_reassoc_interval => %d\n", bssinfo->fbt_info.tie_reassoc_interval);
  i5TraceInfo("Isolate => %d\n", bssinfo->isolate);
  i5TraceInfo("MRSNO => %d\n", IS_MAP_BSSINFO_MRSNO_ENAB(bssinfo->flags) ? 1 : 0);
  i5TraceInfo("Flags => 0x%x\n", bssinfo->flags);
  }

  if (I5_WSC_IS_M2(wsc_msg_type)) {
    bssinfo->bssidx = parsed_m2_data->bssidx;
    i5TraceInfo("BSSIDX => %d\n", bssinfo->bssidx);
    if (bssinfo->AuthType == IEEE1905_AUTH_INVALID) {
      i5_bss_security_obj_t *bss_security_obj;
      bss_security_obj = ieee1905_find_bss_security_obj(i5_config.curWSCMac,
        bssinfo->bssidx);
      if (bss_security_obj != NULL) {
        i5WlCfgDecodeSecurityIe(bss_security_obj->security_ie,
          bss_security_obj->security_ie_len, bssinfo);
        bssinfo->Closed = !I5_IS_BSS_SSID_ADVERTISEMENT_ENABLED(bss_security_obj->adv_config_flag);
        i5TraceInfo("SecurityIe_Auth_Flag => 0x%x\n", bssinfo->SecurityIe_Auth_Flag);
        i5TraceInfo("SSID Advertisement => %d\n",
          I5_IS_BSS_SSID_ADVERTISEMENT_ENABLED(bss_security_obj->adv_config_flag));
      }
    }
  }
  /* Successfull */
  ret = 0;

end:
  if (plain_txt) {
   free(plain_txt);
   plain_txt = NULL;
  }

  return ret;
}

/* Parse M2 or M8 Message and store Information in a Structure */
int
Wlcfg_parse_m2(i5_m2_parsed_data_t *parsed_m2_data,
  unsigned char **prev_m2_pubkey, unsigned char *prev_DHKey, unsigned char wsc_msg_type)
{
  int ret = 0;
  unsigned char m2_nonce_present, m2_pubkey_present, m2_encrypted_settings_present, m2_authenticator_present;
  unsigned char *p;
  unsigned short attr_type, attr_len;
  unsigned char secret[SIZE_PUB_KEY];
  unsigned short secret_len;

  if (!parsed_m2_data || !parsed_m2_data->m2_len || !parsed_m2_data->m2) {
    i5TraceDirPrint("Invalid data \n");
    goto end;
  }
  i5TraceInfo("m1_privkey_len = %d\n", i5_config.keys->priv_len);

  /* Extract data from m2 */
  m2_nonce_present = m2_pubkey_present = m2_encrypted_settings_present = m2_authenticator_present = 0;
  p = parsed_m2_data->m2;

  while ((p - parsed_m2_data->m2) < parsed_m2_data->m2_len) {

    /* Check if enough bytes remain for attribute header */
    if ((parsed_m2_data->m2_len - (p - parsed_m2_data->m2)) < 4) {
      i5TraceError("WSC M2: insufficient data for attribute header (need 4 bytes, have %u)\n",
        (parsed_m2_data->m2_len - (unsigned int)(p - parsed_m2_data->m2)));
      goto end;
    }

    attr_type = ntohs(*((unsigned short *)p));
    p += 2;
    attr_len = ntohs(*((unsigned short *)p));
    p += 2;

    /* Check if enough bytes remain for attribute data */
    if (attr_len > (parsed_m2_data->m2_len - (p - parsed_m2_data->m2))) {
      i5TraceError("WSC M2: insufficient data for attribute 0x%x "
        "(need %u bytes, have %u)\n", attr_type, attr_len,
        (parsed_m2_data->m2_len - (unsigned int)(p - parsed_m2_data->m2)));
      goto end;
    }

    /* Registrar Nonce received in M2 Message */
    if (attr_type == WPS_ID_REGISTRAR_NONCE) {

      if (attr_len != SIZE_128_BITS) {
        i5TraceDirPrint("Incorrect len [%d] for registrar nonce\n", attr_len);
        goto end;
      }
      memcpy(parsed_m2_data->m2_nonce, p, attr_len);
      m2_nonce_present = 1;

    /* Public Key received in M2 Message */
    } else if (attr_type == WPS_ID_PUBLIC_KEY) {

      if (attr_len != SIZE_PUB_KEY) {
        i5TraceDirPrint("Incorrect len [%d] for public key\n", attr_len);
        goto end;
      }

      parsed_m2_data->m2_pubkey_len = attr_len;
      parsed_m2_data->m2_pubkey = (unsigned char *)malloc(parsed_m2_data->m2_pubkey_len);
      if (!parsed_m2_data->m2_pubkey) {
        i5TraceDirPrint("Malloc error\n");
        goto end;
      }
      memcpy(parsed_m2_data->m2_pubkey, p, parsed_m2_data->m2_pubkey_len);
      m2_pubkey_present = 1;

    /* Encryption Settings received in M2 Message */
    } else if (attr_type == WPS_ID_ENCR_SETTINGS) {

      parsed_m2_data->m2_encrypted_settings_len = attr_len;
      parsed_m2_data->m2_encrypted_settings =
        (unsigned char*)malloc(parsed_m2_data->m2_encrypted_settings_len);
      if (!parsed_m2_data->m2_encrypted_settings) {
        i5TraceDirPrint("Malloc error\n");
        goto end;
      }
      memcpy(parsed_m2_data->m2_encrypted_settings, p, parsed_m2_data->m2_encrypted_settings_len);
      m2_encrypted_settings_present = 1;

    /* Authenticator received in M2 Message */
    } else if (attr_type == WPS_ID_AUTHENTICATOR) {
      if (attr_len != 8) {
        i5TraceDirPrint("Incorrect len [%d] for authenticator\n", attr_len);
        goto end;
      }
      memcpy(parsed_m2_data->m2_authenticator, p, attr_len);
      m2_authenticator_present = 1;
    } else if (attr_type == WPS_ID_BSS_INDEX) {
      if (attr_len != 1) {
        i5TraceDirPrint("Incorrect len [%d] BSS Index\n", attr_len);
        goto end;
      }
      parsed_m2_data->bssidx = *p;
    }

    p += attr_len;

    if (m2_nonce_present && m2_pubkey_present && m2_encrypted_settings_present &&
      m2_authenticator_present) {
      break;
    }
  } /* While ends */

  if (!m2_nonce_present || !m2_pubkey_present || !m2_encrypted_settings_present ||
    !m2_authenticator_present) {
    i5TraceDirPrint("Missing attributes in the received %s message"
      "nonce = %d, pubkey = %d,  settings = %d authenticator = %d\n",
      I5_WSC_MSG_TYPE_STR(wsc_msg_type), m2_nonce_present, m2_pubkey_present,
      m2_encrypted_settings_present,
      m2_authenticator_present);
    goto end;
  }

  /* If Previous M2 Public Key is Different, Go for Secret DH Key derivation */
  if ((*prev_m2_pubkey == NULL) ||
    memcmp(parsed_m2_data->m2_pubkey, *prev_m2_pubkey, parsed_m2_data->m2_pubkey_len) != 0) {

    /* Secret DH Key derivation from M1's Public Key & Controller's Private Key, used in M2 Creation */
    if (wlcfg_generate_dh_secret_key(secret, &secret_len, parsed_m2_data->m2_pubkey, parsed_m2_data->m2_pubkey_len,
      i5_config.keys->priv_key, i5_config.keys->priv_len) != 1) {

      i5TraceDirPrint("Secret DH key derivation failed \n");
      goto end;
    }

    if (SHA256(secret, secret_len, parsed_m2_data->DHKey) == NULL) {
      i5TraceDirPrint("Secret key generation failed \n");
      goto end;
    }

    /* Reset & Save Previous M2 Public Key & Secret DH Key as Current */
    if (*prev_m2_pubkey) {
      free(*prev_m2_pubkey);
      *prev_m2_pubkey = NULL;
    }
    *prev_m2_pubkey = (unsigned char *)malloc(parsed_m2_data->m2_pubkey_len);
    if (!(*prev_m2_pubkey)) {
      i5TraceDirPrint("Malloc error\n");
      goto end;
    }
    memcpy(*prev_m2_pubkey, parsed_m2_data->m2_pubkey, parsed_m2_data->m2_pubkey_len);
    bzero(prev_DHKey, SIZE_256_BITS);
    memcpy(prev_DHKey, parsed_m2_data->DHKey, SIZE_256_BITS);

  /* If Previous M2 Public Key is Same, Use Previous Secret DH Key as current */
  } else {
    memcpy(parsed_m2_data->DHKey, prev_DHKey, SIZE_256_BITS);
  }

  ret = 1; /* Success */
  i5TraceInfo("%s parsing is successful data len=[%d] \n", I5_WSC_MSG_TYPE_STR(wsc_msg_type),
    parsed_m2_data->m2_len);

end:
  if (!ret) { /* Failure */
    i5TraceDirPrint("%s parsing is failed \n", I5_WSC_MSG_TYPE_STR(wsc_msg_type));
  }
  return ret;
}

/* Free wsc keys */
void
wlcfg_wsc_keys_free(i5_wps_wscKey *keys)
{
  if (keys) {
    if (keys->pub_key) {
      free(keys->pub_key);
      keys->pub_key = NULL;
    }
    if (keys->priv_key) {
      free(keys->priv_key);
      keys->priv_key = NULL;
    }

    free(keys);
    keys = NULL;
  }
}

/* Allocate wsc keys */
int
wlcfg_wsc_keys_alloc(i5_wps_wscKey **out_keys)
{
  i5_wps_wscKey *keys = (i5_wps_wscKey *)malloc(sizeof(*keys));
  if (!keys) {
    i5TraceDirPrint("malloc error\n");
    return -1;
  }
  bzero(keys, sizeof(*keys));

  if (!wlcfg_generate_dh_key_pair(&keys->priv_key, &keys->priv_len,
    &keys->pub_key, &keys->pub_len)) {
    i5TraceDirPrint("wlcfg_generate_dh_key_pair failed \n");
    wlcfg_wsc_keys_free(keys);
    return -1;
  }

  *out_keys = keys;
  return 0;
}

/* Fetch wsc data  from wsc message */
void
wlcfg_wsc_get_data(unsigned char *msg, int len, wsc_data_t *data, i5_dm_wsc_device_info_t *device_info)
{
  unsigned char *p = msg;
  uint8 parsed_attr_count = 0;

  /* Max no of attributes in M1 msg parsed inside this function.Once parsed_attr_count reaches this
   * value the remaining attributes will be skipped */
#define MAX_ATTR_TO_BE_PARSED		8

  if (!data || !device_info) {
     i5TraceDirPrint("Invalid input\n");
     return;
  }

  bzero(device_info, sizeof(*device_info));

  while ((p - msg) < len) {
     unsigned short attr_type, attr_len;

     /* Check that at least 4 bytes remain for attribute header (type + length) */
     if ((len - (p - msg)) < 4) {
        i5TraceError("WSC attribute header truncated: need 4 bytes, have %d\n",
          (int)(len - (p - msg)));
        return;
     }
     attr_type = ntohs(*((unsigned short *)p));
     p += 2;
     attr_len = ntohs(*((unsigned short *)p));
     p += 2;
     /* Check that attribute length doesn't exceed remaining buffer */
     if ((len - (p - msg)) < attr_len) {
        i5TraceError("WSC attribute length %u exceeds remaining buffer "
          "(need %u bytes, have %d)\n", attr_len, attr_len, (int)(len - (p - msg)));
        return;
     }

     switch(attr_type) {
	case WPS_ID_MSG_TYPE:
	   if (attr_len != SIZE_1_BYTE) {
             i5TraceDirPrint("Incorrect len [%d] for wsc msg type\n", attr_len);
	   } else {
	     data->msg_type = *p;
	   }
           p += attr_len;
           parsed_attr_count++;
	break;

        case WPS_ID_MAC_ADDR:
           if (attr_len != MAC_ADDR_LEN) {
              i5TraceDirPrint("Incorrect len [%d] for mac addr\n", attr_len);
           } else {
	      eacopy(p, data->mac);
	   }
           p += attr_len;
           parsed_attr_count++;
	break;

        case WPS_ID_RF_BAND:
	   if (attr_len != SIZE_1_BYTE) {
              i5TraceDirPrint("Incorrect len [%d] for rf band\n", attr_len);
	   } else {
	      data->rf_band = *p;
	   }
	   p += attr_len;
           parsed_attr_count++;
	break;

        case WPS_ID_MANUFACTURER:
	   if (attr_len > SIZE_64_BYTES) {
              i5TraceDirPrint("Incorrect len [%d] for manufacturer\n", attr_len);
	   } else {
	      memcpy(device_info->manufacturer, p, attr_len);
	   }
	   p += attr_len;
           parsed_attr_count++;
	break;

        case WPS_ID_MODEL_NAME:
	   if (attr_len > SIZE_32_BYTES) {
              i5TraceDirPrint("Incorrect len [%d] for model name\n", attr_len);
	   } else {
	      memcpy(device_info->model_name, p, attr_len);
	   }
	   p += attr_len;
           parsed_attr_count++;
	break;

        case WPS_ID_MODEL_NUMBER:
	   if (attr_len > SIZE_32_BYTES) {
              i5TraceDirPrint("Incorrect len [%d] for model number\n", attr_len);
	   } else {
	      memcpy(device_info->model_num, p, attr_len);
	   }
	   p += attr_len;
           parsed_attr_count++;
	break;

        case WPS_ID_SERIAL_NUM:
	   if (attr_len > SIZE_32_BYTES) {
              i5TraceDirPrint("Incorrect len [%d] for serial number\n", attr_len);
	   } else {
	      memcpy(device_info->serial_num, p, attr_len);
	   }
	   p += attr_len;
           parsed_attr_count++;
	break;

        case WPS_ID_DEVICE_NAME:
	   if (attr_len > SIZE_32_BYTES) {
              i5TraceDirPrint("Incorrect len [%d] for device name\n", attr_len);
	   } else {
	      memcpy(device_info->device_name, p, attr_len);
	   }
	   p += attr_len;
           parsed_attr_count++;
	break;
	default:
	   p += attr_len;
     }

     if (parsed_attr_count >= MAX_ATTR_TO_BE_PARSED) {
        device_info->is_present = TRUE;
        break;
     }
  }
}

/* Get WSC Message Type */
unsigned char wlcfg_get_wsc_msg_type(unsigned char *msg, unsigned int len)
{
  unsigned char *p = msg;
  unsigned char wsc_msg_type = 0x00;

  while ((p - msg) < len) {
    unsigned short attr_type, attr_len;

    if ((len - (p - msg)) < 4) {
      i5TraceDirPrint("WSC msg truncated: header underrun (expected >= 4, got %zu)\n",
        len - (p - msg));
      break;
    }

    attr_type = ntohs(*((unsigned short *)p));
    p += 2;
    attr_len = ntohs(*((unsigned short *)p));
    p += 2;

    if (attr_len > (len - (p - msg))) {
      i5TraceDirPrint("WSC msg truncated: attr_len[%d] exceeds remaining (available %zu)\n",
        attr_len, len - (p - msg));
      break;
    }

    if (attr_type == WPS_ID_MSG_TYPE) {
      wsc_msg_type = *p;
      break;
    }
    p += attr_len;
  }

  return wsc_msg_type;
}

/* Checks whether the interface is virtual or not */
int i5WlCfgIsVirtualInterface(const char *ifname)
{
	int unit = -1, subunit = -1;

  /* Dont add if its virtual */
  if (get_ifname_unit(ifname, &unit, &subunit) < 0) {
    return 1;
  }
  if (unit < 0) {
    return 1;
  }
  if (subunit >= 0) {
    /* Its a virtual interface */
    i5Trace("ifname[%s] unit[%d] subunit[%d] is virtual\n", ifname, unit, subunit);
    return 1;
  }

  return 0;
}

/* Checks whether the interface is backhaul or not */
int i5WlCfgIsBackHaulInterface(const char *ifname)
{
  int iVal = 0;
  char *tmp = i5WlCfgGetNvVal(ifname, "map");

  if (tmp) {
    iVal = strtoul(tmp, NULL, 0);
    if (iVal & IEEE1905_MAP_FLAG_BACKHAUL) {
      return 1;
    }
  }

  return 0;
}

/* use opearting class to get band for 2g and 6G
 * for 5Gl and 5gh use extra channe info
 */
int
i5WlCfgChannelToband(unsigned char opclass, unsigned char channel)
{
  if ((opclass < REGCLASS_24G_FIRST) || (opclass > REGCLASS_6G_LAST)) {
    return BAND_INV;
  }

  if ((opclass >= REGCLASS_24G_FIRST) && (opclass <= REGCLASS_24G_LAST)) {
    return BAND_2G;
  }

  if ((opclass >= REGCLASS_6G_FIRST) && (opclass <= REGCLASS_6G_LAST)) {
    if (i5_config.chan_6gl_boundry == 0 && i5_config.chan_6gh_boundry == 0) {
      return BAND_6G;
    }
    if (!channel) {
      return BAND_INV;
    }
    if (channel <= i5_config.chan_6gl_boundry) {
      return BAND_6GL;
    }
    if (channel >= i5_config.chan_6gh_boundry) {
      return BAND_6GH;
    }
    return BAND_6G;
  }

  if (channel >= 36 && channel <= 64) {
    return BAND_5GL;
  }

  if (channel >= 100) {
    return BAND_5GH;
  }
  return BAND_INV;
}

/* Check is the wireless interface is in forwarder or not */
int i5WlCfgIsInterfaceInFwder(const char *ifname)
{
  char name[IFNAMSIZ], *next = NULL;
  char *ifnames;

  ifnames = nvram_safe_get("fwd_wlandevs");
  foreach(name, ifnames, next) {
    /* Check for the ifname */
    if (strcmp(name, ifname) == 0) {
      i5TraceInfo("ifname[%s] is in fwd_wlandevs=[%s]\n", ifname, ifnames);
      return 1;
    }
  }

  return 0;
}

/* Get Device type */
int i5WlCfgGetDevType(char *name, void *buf, int len)
{
  int s, ret;
  struct ifreq ifr;
  struct ethtool_drvinfo info;

  /* open socket to kernel */
  if ((s = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
    perror("socket");
    return -1;
  }

  /* get device type */
  bzero((void *)&ifr, sizeof(ifr));
  bzero(&info, sizeof(info));
  info.cmd = ETHTOOL_GDRVINFO;
  ifr.ifr_data = (caddr_t)&info;
  strlcpy(ifr.ifr_name, name, IFNAMSIZ);
  if ((ret = ioctl(s, SIOCETHTOOL, &ifr)) < 0) {
    *(char *)buf = '\0';
  } else {
    strlcpy(buf, info.driver, len);
  }

  close(s);
  return ret;
}

/* Get traffic separation policy flag by extracting traffic separation tlv and 80211Q settings tlv  */
unsigned char i5WlcfgGetTrafficSeparationPolicyFlag(i5_message_type *pmsg)
{
  unsigned char ts_policy_flag = 0;
  uint ts_policy_count;

  /* Keep the old traffic separation policy count */
  ts_policy_count = i5_config.policyConfig.ts_policy_list.count;
  if (i5TlvTrafficSeparationPolicyTypeExtract(pmsg) == 0) {
    ts_policy_flag |= MAP_POLICY_TYPE_FLAG_TS_POLICY;
    i5_config.self_flags |= I5_SELF_FLAG_TS_POLICY_IN_M2_OR_ASSOC;
  } else {
    i5_config.self_flags &= ~I5_SELF_FLAG_TS_POLICY_IN_M2_OR_ASSOC;
  }
  if (i5TlvDefault8021QSettingsTypeExtract(pmsg) == 0) {
    ts_policy_flag |= MAP_POLICY_TYPE_FLAG_TS_8021QSET;
  }

  /* If there is no traffic separation policy in Multi AP policy configuration message and also if
   * we didn't get any traffic separation policy in M2 message, and in local agent, the traffic
   * separation is enabled, then we need to remove the policy
   */
  if (!(ts_policy_flag & MAP_POLICY_TYPE_FLAG_TS_POLICY) &&
    (I5_IS_MAP_POLICY_CFG_RCVD(i5_config.self_flags) &&
    !I5_IS_TS_POLICY_IN_MAP_POLICY_CFG(i5_config.self_flags)) &&
    (i5_config.policyConfig.ts_policy_list.count > 0)) {
    i5TraceInfo("There is no traffic separation policy now. policy_flag[0x%x] Self_flags[0x%x] "
      "Number of TS SSIDs[%d]\n", ts_policy_flag, i5_config.self_flags,
      i5_config.policyConfig.ts_policy_list.count);
    i5DmTSPolicyCleanup(&i5_config.policyConfig.ts_policy_list);
    ieee1905_glist_init(&i5_config.policyConfig.ts_policy_list);
    /* To remove just add the flag saying we got the traffic separation policy and application
     * will take care of removing it when the callback is called by seeing number of policies
     * received as zero
     */
    ts_policy_flag |= (MAP_POLICY_TYPE_FLAG_TS_POLICY | MAP_POLICY_TYPE_FLAG_TS_8021QSET);
  }

  /* If the old traffic separation policy count is 0 and the new count is also 0, then no need
   * to process that policy. This is to prevent processing traffic separation policy when the
   * controller sends empty TLVs
   */
   if ((ts_policy_count == 0) && (i5_config.policyConfig.ts_policy_list.count == 0)) {
     ts_policy_flag &= ~(MAP_POLICY_TYPE_FLAG_TS_POLICY | MAP_POLICY_TYPE_FLAG_TS_8021QSET);
   }

   return ts_policy_flag;
}

/* Validate attributes received as part of dpp config request msg */
static int isI5WlCfgBssConfigReqAttrsValid(i5_bss_config_req_attrs_t *attrs)
{
  i5Trace("Received attributes name:%s, netrole:%s wifitech:%s\n",
    attrs->name, attrs->netrole, attrs->wifi_tech);

  return (!strcmp(attrs->netrole, "mapAgent") && !strcmp(attrs->wifi_tech, "map"));
}

/* Generates dpp config response objects using client bss_info objects */
int i5WlCfgGenerateDPPConfigResponseObjects(i5_dm_device_type *pdevice,
  i5_bss_config_req_attrs_t *attrs)
{
  i5_dm_interface_type *pdmif;
  unsigned char tmpALMac[MAC_ADDR_LEN] = {0};
  int band_in_use, count = 0;
  ieee1905_client_bssinfo_type *bss_info, resp_bss_info;
  char *config_resp_obj;
  unsigned int obj_len;

  if (!isI5WlCfgBssConfigReqAttrsValid(attrs)) {
    i5TraceError("Attributes in BSS configuration request is not valid\n");
    return -1;
  }

  i5DmDPPConfigRespListFree();
  ieee1905_glist_init(&i5_config.dpp_config_resp_str_list);
  if (i5WlCfgIsALMACPresentInControllerTable(pdevice->DeviceId)) {
    eacopy(pdevice->DeviceId, tmpALMac);
  }

  /* Check the agent teardown device flag, if set then send
   * teardown set to 1 in the BSSConfig response message
   * from the Controller to agent device to not onboard
   */
  if (I5_IS_MAP_AGENT_TEARDOWN(pdevice->flags)) {
    i5WlcfgCreateTearDownDPPConfigResponse(pdevice);
    i5Trace("TearDown created for device ["I5_MAC_DELIM_FMT"]\n", I5_MAC_PRM(pdevice->DeviceId));
    return 0;
  }

  foreach_i5glist_item(pdmif, i5_dm_interface_type, pdevice->interface_list) {
    count = 0;
    if (!I5_IS_IFR_WIRELESS(pdmif->flags)) {
      continue;
    }
    if (!pdmif->ApCaps.RadioCaps.Valid ||
      (band_in_use = ieee1905_get_band_from_radiocaps(&pdmif->ApCaps.RadioCaps)) == BAND_INV) {
      continue;
    }

    pdmif->band = (unsigned char)band_in_use;

    foreach_iglist_item(bss_info, ieee1905_client_bssinfo_type, i5_config.client_bssinfo_list) {
      /* Check whether this BSS needs to be configured on the agent or not */
      if (!i5WlCIsBSSInfoValidForAgent(pdevice, bss_info, band_in_use)) {
       continue;
      }

      if (memcmp(bss_info->ALID, tmpALMac, sizeof(bss_info->ALID)) == 0) {
        i5Trace("For dev["I5_MAC_DELIM_FMT"] ifr["I5_MAC_DELIM_FMT"] selected bssinfo "
          "band_flag[0x%x] ssid_len[%d] ssid[%s] auth[0x%x] encr[0x%x] "
          "map_flag[0x%x]\n", I5_MAC_PRM(pdevice->DeviceId), I5_MAC_PRM(pdmif->InterfaceId),
          bss_info->band_flag, bss_info->ssid.SSID_len, bss_info->ssid.SSID, bss_info->AuthType,
          bss_info->EncryptType, bss_info->map_flag);
        memcpy(&resp_bss_info, bss_info, sizeof(resp_bss_info));
        eacopy(pdmif->InterfaceId, &resp_bss_info.RUID);
        resp_bss_info.pAgentDevice = pdevice;
        if (i5_config.cbs.get_dpp_config_resp_obj) {
          resp_bss_info.current_band = pdmif->band;
          i5_config.cbs.get_dpp_config_resp_obj(&resp_bss_info, &config_resp_obj,
            &obj_len);
          if (config_resp_obj) {
            if (i5DmDPPConfigRespNew(config_resp_obj, obj_len) == NULL) {
              i5TraceError("For dev["I5_MAC_DELIM_FMT"] ifr["I5_MAC_DELIM_FMT"], failed to add dpp "
                "config response object [%s] to the list\n", I5_MAC_PRM(pdevice->DeviceId),
                I5_MAC_PRM(pdmif->InterfaceId), config_resp_obj);
              free(config_resp_obj);
              return -1;
            } else {
              if ((bss_info->AuthType == IEEE1905_AUTH_INVALID) &&
                (bss_info->owe_transition_bss_name[0] != '\0')) {
                pdmif->flags |= I5_FLAG_IFR_OWE_TRANS_ENAB;
              }
              pdmif->mapFlags |= bss_info->map_flag;
              if (I5_IS_BSS_BACKHAUL(bss_info->map_flag)) {
                pdevice->bh_bss_band |= pdmif->band;
              }
              if (pdmif->MediaSpecificInfo[MAC_ADDR_LEN] & I5_MEDIA_INFO_ROLE_STA) {
                pdmif->mapFlags |= IEEE1905_MAP_FLAG_STA;
              }
              if (I5_IS_BSS_STA(pdmif->mapFlags)) {
                pdevice->bsta_band |= pdmif->band;
              }
              count++;
              /* If the MAX BSS supported exceeds stop it */
              if (count >= pdmif->ApCaps.RadioCaps.maxBSSSupported) {
                goto end;;
              }
            }
          }
        }
      }
    }

    if (!count) {
      i5WlcfgCreateInterfaceTearDownDPPConfigResponse(pdevice, pdmif);
    }
  }
end:
  return 0;
}

/* Use dpp config response data received as part of BSS configuration response message
 * to create the fronthaul and backhaul bss on the interface */
static int i5WlCfgConfigureInterface(i5_dm_device_type *pdevice, i5_dm_interface_type *pdmif,
  i5_dpp_config_objs_t *obj, unsigned char ts_policy_flag)
{
  int ret = 0;
  ieee1905_radio_caps_type *RadioCaps = NULL;
  int if_band = BAND_INV;

  if (i5_config.cbs.create_bss_on_ifr &&
    ((ret = i5_config.cbs.create_bss_on_ifr(pdmif->ifname, &obj->client_bssinfo_list,
    &i5_config.policyConfig, ts_policy_flag)) == 0)) {
    i5_config.flags |= I5_CONFIG_FLAG_RESTART_REQUIRED;
  }
  obj->is_processed = 1;
  pdmif->isConfigured = 1;
  pdmif->flags |= I5_FLAG_IFR_M2_RECEIVED;
  RadioCaps = &pdmif->ApCaps.RadioCaps;
  if_band = ieee1905_get_band_from_radiocaps(RadioCaps);
  if (if_band != BAND_INV && i5_config.cbs.ap_configured) {
    i5_config.cbs.ap_configured(pdevice, pdmif, if_band);
  }

  return ret;
}

/* Use dpp config response data received as part of BSS configuration response message
 * to create the fronthaul and backhaul bss on the device */
int i5WlCfgConfigureDevice(i5_dm_device_type *pdevice, unsigned char ts_policy_flag)
{
  i5_dm_interface_type *pdmif, *pdmMainLinkIf = NULL;
  int ret = 0;
  i5_dm_device_type *pDeviceController;
  i5_dpp_config_objs_t *obj;

  /* BSS configuration reached. Close the BSS configuration request timer */
  if (i5_config.ptmrWSCOrConfigReq) {
    i5TimerFree(i5_config.ptmrWSCOrConfigReq);
    i5_config.ptmrWSCOrConfigReq = NULL;
  }

  /* First configure the interface which is Main MLO link */
  pdmMainLinkIf = i5DmFindMainMLOLinkInterface();
  if (pdmMainLinkIf) {
    /* Find the DPP onject for the main MLO link interface */
    obj = i5DmFindDppConfigObj(pdmMainLinkIf->InterfaceId);
    if (obj) {
      i5TraceInfo("DPP config object found for Main MLO link Interface["I5_MAC_DELIM_FMT"]. "
        "Configure it first\n", I5_MAC_PRM(pdmMainLinkIf->InterfaceId));
      ret = i5WlCfgConfigureInterface(pdevice, pdmMainLinkIf, obj, ts_policy_flag);
    }
  }

  foreach_iglist_item(obj, i5_dpp_config_objs_t, i5_config.dpp_config_objs_list) {
    if (obj->is_processed) {
      continue;
    }

    if ((pdmif = i5DmInterfaceFind(pdevice, obj->InterfaceId)) == NULL) {
      i5Trace("Could not find the interface in device ["I5_MAC_DELIM_FMT"] corresponding to "
        "the DPP configuration object received for RUID["I5_MAC_DELIM_FMT"]\n",
        I5_MAC_PRM(pdevice->DeviceId), I5_MAC_PRM(obj->InterfaceId));
      continue;
    }

    if (!I5_IS_IFR_WIRELESS(pdmif->flags)) {
      continue;
    }

    ret = i5WlCfgConfigureInterface(pdevice, pdmif, obj, ts_policy_flag);
  }

  i5DmDppConfigObjsListFree();

  if (i5_config.cbs.create_bss_on_ifr(NULL, NULL, NULL, 0) == 0) {
    i5_config.flags &= ~I5_CONFIG_FLAG_RESTART_REQUIRED;
  }

  pDeviceController = i5DmFindController();
  if (pDeviceController) {

    int is_map_secured = wlcfg_get_nvram_val_uint(I5_WLCFG_NVRAM_MAP_SECURED);

    /* if device has ptk than set map_secured nvram to 1 otherwise unset it */
    if (pDeviceController->ptk && !is_map_secured) {
      nvram_set(I5_WLCFG_NVRAM_MAP_SECURED, "1");
      nvram_commit();
    } else if (!pDeviceController->ptk && is_map_secured) {
      nvram_unset(I5_WLCFG_NVRAM_MAP_SECURED);
      nvram_commit();
    }

    i5MessageBSSConfigurationResultSend(pDeviceController->psock, pDeviceController->DeviceId);
  }

  return ret;
}

/* Send Agent List message for All Agent devices */
void i5WlCfgSendToAllAgentListMessage(void)
{
  i5_dm_device_type *iter_device;

  /* Loop for all the Devices in Controller, to send AgentList msg to all Agents */
  foreach_i5glist_item(iter_device, i5_dm_device_type, i5_dm_network_topology.device_list) {

    if (I5_IS_MULTIAP_CONTROLLER(iter_device->flags)) {
      continue;
    }

    i5Trace("Sending AgentList to ["I5_MAC_DELIM_FMT"]\n",
	I5_MAC_PRM(iter_device->DeviceId));

    i5MessageAgentListSend(iter_device);
  }
}

/* Get onboard agent count to tear down agent onboraded using map max agent count set using nvram */
void i5WlcfgCheckForTearDown(i5_dm_device_type *pdevice)
{
  i5_dm_device_type *pCurrDev = NULL;
  unsigned int agent_onboard_count = 0;

  foreach_i5glist_item(pCurrDev, i5_dm_device_type, i5_dm_network_topology.device_list) {
    if (!I5_IS_MULTIAP_AGENT(pCurrDev->flags)) {
      continue;
    }
    if ((memcmp(pCurrDev->DeviceId, pdevice->DeviceId, MAC_ADDR_LEN) != 0) &&
      !I5_IS_MAP_AGENT_TEARDOWN(pCurrDev->flags)) {
      ++agent_onboard_count;
      i5Trace("Exising agent device ["I5_MAC_DELIM_FMT"] in onboard list\n",
        I5_MAC_PRM(pCurrDev->DeviceId));
    }
  }

  if (agent_onboard_count >= i5_config.map_max_agent_count) {
    pdevice->flags |= I5_CONFIG_FLAG_TEARDOWN_AGENT;
    i5Trace("Marking device ["I5_MAC_DELIM_FMT"] for teardown as max agent count %d is reached\n",
      I5_MAC_PRM(pdevice->DeviceId), i5_config.map_max_agent_count);
  }
}

/* Create M2 teardown info for the agent device */
void i5WlcfgCreateTearDownM2(unsigned char wcs_band, i5_m1_parsed_data_t *parsed_m1_data,
  i5_dm_device_type *pdevice)
{
    ieee1905_client_bssinfo_type teardown_bss;

    bzero(&teardown_bss, sizeof(teardown_bss));
    teardown_bss.TearDown = 1;

    if (Wlcfg_proto_create_m2(wcs_band, parsed_m1_data, &teardown_bss, pdevice,
      WPS_ID_MESSAGE_M2) == 1) {
      i5Trace("TearDown proto M2 created for device ["I5_MAC_DELIM_FMT"], M2 count=%d\n",
	I5_MAC_PRM(pdevice->DeviceId), i5_config.m2_count);
    }
    return;
}

/* Create teardown dpp config response info for an interface */
static void i5WlcfgCreateInterfaceTearDownDPPConfigResponse(i5_dm_device_type *pdevice,
  i5_dm_interface_type *pdmif)
{
  ieee1905_client_bssinfo_type resp_bss_info;
  char *config_resp_obj;
  unsigned int obj_len;

  /* Prepare dpp config response object for teardown bss */
  bzero(&resp_bss_info, sizeof(resp_bss_info));
  resp_bss_info.TearDown = 1;
  eacopy(pdmif->InterfaceId, &resp_bss_info.RUID);
  resp_bss_info.pAgentDevice = pdevice;
  if (i5_config.cbs.get_dpp_config_resp_obj) {
    resp_bss_info.current_band = pdmif->band;
    i5_config.cbs.get_dpp_config_resp_obj(&resp_bss_info, &config_resp_obj, &obj_len);
    if (config_resp_obj) {
      if (i5DmDPPConfigRespNew(config_resp_obj, obj_len) == NULL) {
        i5Trace("For dev["I5_MAC_DELIM_FMT"] ifr["I5_MAC_DELIM_FMT"], failed to add dpp "
          "config response object [%s] to the list\n", I5_MAC_PRM(pdevice->DeviceId),
          I5_MAC_PRM(pdmif->InterfaceId), config_resp_obj);
        free(config_resp_obj);
        return;
      }
    }
  }
  i5Trace("TearDown DPP config response object created for Interface ["I5_MAC_DELIM_FMT"] "
    "of Agent["I5_MAC_DELIM_FMT"]\n",
    I5_MAC_PRM(pdmif->InterfaceId), I5_MAC_PRM(pdevice->DeviceId));
  return;
}

/* Create teardown dpp config response info for the agent device */
void i5WlcfgCreateTearDownDPPConfigResponse(i5_dm_device_type *pdevice)
{
  i5_dm_interface_type *pdmif;
  int band_in_use;

  foreach_i5glist_item(pdmif, i5_dm_interface_type, pdevice->interface_list) {
    if (!I5_IS_IFR_WIRELESS(pdmif->flags)) {
      continue;
    }
    if (!pdmif->ApCaps.RadioCaps.Valid ||
      (band_in_use = ieee1905_get_band_from_radiocaps(&pdmif->ApCaps.RadioCaps)) == BAND_INV) {
      continue;
    }
    i5WlcfgCreateInterfaceTearDownDPPConfigResponse(pdevice, pdmif);
  }
  i5Trace("TearDown DPP config response created for device ["I5_MAC_DELIM_FMT"]\n",
     I5_MAC_PRM(pdevice->DeviceId));
  return;
}

/* Check whether this BSS needs to be configured on the agent or not */
static int i5WlCIsBSSInfoValidForAgent(i5_dm_device_type *pdevice,
  ieee1905_client_bssinfo_type *bss_info, int band_in_use)
{
  /* if the bands got from radio capabilities not matching this bss band flag, skip it */
  if (!(band_in_use & bss_info->band_flag)) {
   return 0;
  }

  /* Configure 'RootAP only' bss, only on controller agent */
  if (I5_IS_BSS_ROOTAP_ONLY(bss_info->map_flag) && !I5_IS_CTRLAGENT(pdevice->flags)) {
   return 0;
  }

  /* Send guest configuration only to profile 2 or greater agents and MultiAP R4 device(profile1)
   * Also check whether it supports Traffic separation or not by checking maximum VIDs it
   * supports(Minimum should be 2)
   */
  /* TODO: Restrict it to R2 network segment */
  if (I5_IS_BSS_GUEST(bss_info->map_flag) &&
   ((pdevice->profile < ieee1905_map_profile1) || (pdevice->p2ApCap.max_vids < 2))) {
   i5Trace("Do not send BSS with ssid[%s] map_flag[0x%x] to device["I5_MAC_DELIM_FMT" whose "
    "profile is %d and MAX VIDs supported %d\n",
    bss_info->ssid.SSID, bss_info->map_flag, I5_MAC_PRM(pdevice->DeviceId),
    pdevice->profile, pdevice->p2ApCap.max_vids);
    return 0;
  }

  /* While Traffic Separation (see section 19) was introduced as mandatory in Profile-2, it
   * became optional and a bit was defined in Profile-2 AP Capability TLV format to indicate
   * support. A Multi-AP Profile-1 Agent that supports Traffic Separation sets the Traffic
   * Separation bit to one
   */
  if (I5_IS_BSS_GUEST(bss_info->map_flag) && ((pdevice->profile == ieee1905_map_profile1) &&
   !I5_IS_P2_AP_CAP_TS(pdevice->p2ApCap.flags))) {
   i5Trace("Do not send BSS with ssid[%s] map_flag[0x%x] to device["I5_MAC_DELIM_FMT" because "
    "Traffic Separation bit is not set in profile-2 AP capability by profile1 device\n",
    bss_info->ssid.SSID, bss_info->map_flag, I5_MAC_PRM(pdevice->DeviceId));
   return 0;
  }

  /* Before sending bss having owe security check if device supporting rsn
   * overriding or not and additionally check if owe akm suite type is
   * supported by device for corresponding map flags or not.
   */
  if ((bss_info->AuthType == IEEE1905_AUTH_INVALID) &&
      (bss_info->SecurityIe_Auth_Flag & IEE1905_SECURITY_IE_AUTH_FLAG_OWE) &&
      (!(pdevice->BasicCaps & IEEE1905_AP_CAPS_FLAGS_RSNO) ||
      !ieee1905_is_akm_supported_on_device(pdevice, bss_info->map_flag,
        I5_RSN_AKM_SUITE_OWE))) {
    i5Trace("Do not send BSS with ssid[%s] map_flag[0x%x] flags[0x%x] to "
      "device["I5_MAC_DELIM_FMT" because device either does not support rsn "
      "overriding or does not support owe device basic_caps 0x%x\n",
      bss_info->ssid.SSID, bss_info->map_flag, bss_info->flags,
      I5_MAC_PRM(pdevice->DeviceId), pdevice->BasicCaps);
    return 0;
  }

  return 1;
}

/* Helper function to encode cipher suite */
static int
i5WlCfgEncodeCipherSuites(ieee1905_client_bssinfo_type *bss_info, unsigned char *pmem,
  i5_wlcfg_rsne_type_t rsne_type)
{
  unsigned char *count;
  unsigned short total;
  unsigned char *pbuf = pmem;
  bool mrsno = IS_MAP_BSSINFO_MRSNO_ENAB(bss_info->flags) ? TRUE : FALSE;

  // Pairwise cipher count to be filled at the end.
  count = pbuf;
  pbuf += 2;

  total = 0;
  /* Add if MRSNO is disbaled, in case of MRSNO add it only on RSNE and RSNE override */
  if (!mrsno || (rsne_type == I5_WLCFG_RSNE) || (rsne_type == I5_WLCFG_RSNEO)) {
    if (bss_info->EncryptType & IEEE1905_ENCR_AES) {
      pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_RSN_CIPHER_SUITE_CCMP);
      total++;
    }
  }

  /* Add if MRSNO is disbaled, in case of MRSNO add it only on RSNE override 2 */
  if (!mrsno || (rsne_type == I5_WLCFG_RSNEO2)) {
    if (bss_info->EncryptType & IEEE1905_ENCR_GCMP256) {
      pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_RSN_CIPHER_SUITE_GCMP_256);
      total++;
    }
  }

  i5_cpy_to_LE16(count, total);

  return (pbuf - pmem);
}

/* Helper function to encode akm suite */
static int
i5WlCfgEncodeAKMSuites(ieee1905_client_bssinfo_type *bss_info,
  unsigned char *pmem, i5_wlcfg_rsne_type_t rsne_type)
{
  unsigned char *count;
  unsigned short total;
  unsigned char *pbuf = pmem;
  bool mrsno = IS_MAP_BSSINFO_MRSNO_ENAB(bss_info->flags) ? TRUE : FALSE;
  bool is_band_6g = (bss_info->current_band & BAND_6G) ? TRUE : FALSE;

  // AKM suites count to be filled at the end.
  count = pbuf;
  pbuf += 2;

  total = 0;
  if (bss_info->AuthType & IEEE1905_AUTH_INVALID) {
    if (bss_info->SecurityIe_Auth_Flag & IEE1905_SECURITY_IE_AUTH_FLAG_OWE) {
      pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_RSN_AKM_SUITE_OWE);
      total++;
    }
  }

  /* Add if MRSNO is disabled, for non 6G add it only for RSNE IE */
  if (!mrsno || (!is_band_6g && (rsne_type == I5_WLCFG_RSNE))) {
    if (bss_info->AuthType & IEEE1905_AUTH_WPA2PSK) {
      pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_RSN_AKM_SUITE_WPA2PSK);
      total++;
    }

    if (bss_info->SecurityIe_Auth_Flag & IEE1905_SECURITY_IE_AUTH_FLAG_WPA2PSK_SHA256) {
      pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_RSN_AKM_SUITE_WPA2PSK_SHA256);
      total++;
    }
  }

  /* Add if MRSNO is disabled, For all RSNE Override IE(RSNE override will not get called for 6G)
   * and for 6G add it in RSNE IE
   */
  if (!mrsno || (rsne_type == I5_WLCFG_RSNEO) || (is_band_6g && (rsne_type == I5_WLCFG_RSNE))) {
    if (bss_info->AuthType & IEEE1905_AUTH_SAE) {
      pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_RSN_AKM_SUITE_SAE);
      total++;
    }

    if (bss_info->AuthType & IEEE1905_AUTH_DPP) {
      pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_RSN_AKM_SUITE_DPP);
      total++;
    }
  }

  /* Add If MRSNO is disabled or if MRSNO, then add it only in RSNE override 2 */
  if (!mrsno || (rsne_type == I5_WLCFG_RSNEO2)) {
    if (bss_info->AuthType & IEEE1905_AUTH_SAE_EXT) {
      pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_RSN_AKM_SUITE_SAE_EXT);
      total++;
    }
  }

  i5_cpy_to_LE16(count, total);

  return (pbuf - pmem);
}

/* Encodes Information field of RSNE from bss info object */
static int
i5WlCfgEncodeRSNIeData(ieee1905_client_bssinfo_type *bss_info,
  unsigned char *pmem, unsigned short bufsize, i5_wlcfg_rsne_type_t rsne_type)
{
  unsigned char *pbuf;
  unsigned short ver = WPA2_VERSION;
  unsigned short RsnCaps = bss_info->RsnCaps;

  pbuf = pmem;

  // version
  i5_cpy_to_LE16(pbuf, ver);
  pbuf += 2;

  // encode group data ciphers
  pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_RSN_CIPHER_SUITE_CCMP);

  // encode pairwise ciphers
  pbuf += i5WlCfgEncodeCipherSuites(bss_info, pbuf, rsne_type);

  // encode AKM suite selectors
  pbuf += i5WlCfgEncodeAKMSuites(bss_info, pbuf, rsne_type);

  /* encode rsn caps. If MRSNO is enabled, then for all MFP capable is set to 1. For 6G, override
   * and override 2, MFP required also set to 1
   */
  if (IS_MAP_BSSINFO_MRSNO_ENAB(bss_info->flags)) {
    RsnCaps = I5_RSN_CAPS_MFPC;
    if ((bss_info->current_band & BAND_6G) || (rsne_type == I5_WLCFG_RSNEO) ||
      (rsne_type == I5_WLCFG_RSNEO2)) {
      RsnCaps |= I5_RSN_CAPS_MFPR;
    }
  }
  pbuf += i5_cpy_to_LE16(pbuf, RsnCaps);

  // PMKID count as 0
  pbuf += i5_cpy_to_LE16(pbuf, 0);

  // Group mgmt cipher suite by default BIP-CMAC-128
  pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_RSN_CIPHER_SUITE_BIP_CMAC_128);

  return (pbuf - pmem);
}

/* Encodes RSN ie using the security params from bss info object */
static int
i5WlCfgEncodeRSNIe(ieee1905_client_bssinfo_type *bss_info,
  unsigned char *pmem, unsigned short bufsize, i5_wlcfg_rsne_type_t rsne_type)
{
  unsigned char *pbuf, *plen;

  pbuf = pmem;

  *pbuf++ = DOT11_MNG_RSN_ID;

  plen = pbuf;	/* length to be filled at the end */
  pbuf++;

  pbuf += i5WlCfgEncodeRSNIeData(bss_info, pbuf, bufsize - (pbuf - pmem), rsne_type);

  *plen = pbuf - pmem - TLV_HDR_LEN;

  return (pbuf - pmem);
}

/* Encodes Extended RSN Capabilities(RSNXE) from bss info object */
static int
i5WlCfgEncodeRSNXEIe(ieee1905_client_bssinfo_type *bss_info,
  unsigned char *pmem, unsigned short bufsize)
{
  unsigned char *pbuf;
  unsigned char rsnxe = 0x00;

  pbuf = pmem;

  if (bss_info->rsnxe & I5_RSNXE_SAE_H2E) {
    rsnxe |= I5_BIT(DOT11_CAP_SAE_HASH_TO_ELEMENT);
  }

  if (!rsnxe) {
    return 0;
  }

  *pbuf++ = DOT11_MNG_RSNXE_ID;
  *pbuf++ = 1;
  *pbuf++ = rsnxe;

  i5TraceInfo("bss_info->rsnxe[0x%x] rsnxe[0x%x]\n",bss_info->rsnxe, rsnxe);

  return (pbuf - pmem);
}

/* Encodes Opportunistic Wireless Encryption (OWE) IE from bss info object */
static int
i5WlCfgEncodeOweIe(ieee1905_client_bssinfo_type *bss_info,
  unsigned char *pmem, unsigned short bufsize)
{
  unsigned char *pbuf;

  if (bufsize < (OWE_TRANS_MODE_IE_FIXED_LEN + bss_info->ssid.SSID_len)) {
    i5TraceInfo("Not enough buffer size[%u] to encode owe Ie. Minimum "
      "required buffer size[%u]\n",
      bufsize, OWE_TRANS_MODE_IE_FIXED_LEN + bss_info->ssid.SSID_len);
    return 0;
  }

  pbuf = pmem;
  *pbuf++ = DOT11_MNG_VS_ID;
  *pbuf++ = OWE_TRANS_MODE_IE_FIXED_LEN + bss_info->ssid.SSID_len - TLV_HDR_LEN;
  pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_WFA_IE_TYPE_OWE);
  eacopy(bss_info->BSSID, pbuf);
  pbuf += MAC_ADDR_LEN;
  *pbuf++ = bss_info->ssid.SSID_len;
  (void)memcpy_s(pbuf, bufsize - (pbuf - pmem), bss_info->ssid.SSID,
    bss_info->ssid.SSID_len);
  pbuf += bss_info->ssid.SSID_len;

  if (i5TraceGet(i5TraceNoMod)) {
    prhex("Encoded OWE IE:\n", pmem, pbuf - pmem);
  }

  return (pbuf - pmem);
}

/* Encodes RSNE Override element from bss info object */
static int
i5WlCfgEncodeRSNEOverrideIE(ieee1905_client_bssinfo_type *bss_info,
  unsigned char *pmem, unsigned short bufsize)
{
  unsigned char *pbuf, *plen;

  if (bufsize < (TLV_HDR_LEN + WPA_IE_OUITYPE_LEN)) {
    i5TraceInfo("Not enough buffer size[%u] to encode RSNE Override IE. Minimum "
      "required buffer size[%u]\n",
      bufsize, (TLV_HDR_LEN + WPA_IE_OUITYPE_LEN));
    return 0;
  }

  pbuf = pmem;

  *pbuf++ = DOT11_MNG_VS_ID;

  plen = pbuf;	/* length to be filled at the end */
  pbuf++;

  pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_WFA_IE_TYPE_RSNE_OVERRIDE);

  pbuf += i5WlCfgEncodeRSNIeData(bss_info, pbuf, bufsize - (pbuf - pmem), I5_WLCFG_RSNEO);

  *plen = pbuf - pmem - TLV_HDR_LEN;

  if (i5TraceGet(i5TraceNoMod)) {
    prhex("Encoded RSNE Override IE:\n", pmem, pbuf - pmem);
  }

  return (pbuf - pmem);
}

/* Encodes RSNE Override 2 element from bss info object */
static int
i5WlCfgEncodeRSNEOverride2IE(ieee1905_client_bssinfo_type *bss_info,
  unsigned char *pmem, unsigned short bufsize)
{
  unsigned char *pbuf, *plen;

  if (bufsize < (TLV_HDR_LEN + WPA_IE_OUITYPE_LEN)) {
    i5TraceInfo("Not enough buffer size[%u] to encode RSNE Override 2 IE. Minimum "
      "required buffer size[%u]\n",
      bufsize, (TLV_HDR_LEN + WPA_IE_OUITYPE_LEN));
    return 0;
  }

  pbuf = pmem;

  *pbuf++ = DOT11_MNG_VS_ID;

  plen = pbuf;	/* length to be filled at the end */
  pbuf++;

  pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_WFA_IE_TYPE_RSNE_OVERRIDE_2);

  pbuf += i5WlCfgEncodeRSNIeData(bss_info, pbuf, bufsize - (pbuf - pmem), I5_WLCFG_RSNEO2);

  *plen = pbuf - pmem - TLV_HDR_LEN;

  if (i5TraceGet(i5TraceNoMod)) {
    prhex("Encoded RSNE Override 2 IE:\n", pmem, pbuf - pmem);
  }

  return (pbuf - pmem);
}

/* Encodes RSNXE Override element from bss info object */
static int
i5WlCfgEncodeRSNXEOverrideIE(ieee1905_client_bssinfo_type *bss_info,
  unsigned char *pmem, unsigned short bufsize)
{
  unsigned char *pbuf, *plen;

  if (bufsize < (TLV_HDR_LEN + WPA_IE_OUITYPE_LEN + 1u)) {
    i5TraceInfo("Not enough buffer size[%u] to encode RSNXE Override IE. Minimum "
      "required buffer size[%u]\n",
      bufsize, (TLV_HDR_LEN + WPA_IE_OUITYPE_LEN + 1u));
    return 0;
  }

  pbuf = pmem;

  *pbuf++ = DOT11_MNG_VS_ID;

  plen = pbuf;	/* length to be filled at the end */
  pbuf++;

  pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_WFA_IE_TYPE_RSNXE_OVERRIDE);

  pbuf += i5WlCfgEncodeRSNXEIe(bss_info, pbuf, bufsize - (pbuf - pmem));

  *plen = pbuf - pmem - TLV_HDR_LEN;

  if (i5TraceGet(i5TraceNoMod)) {
    prhex("Encoded RSNXE Override IE:\n", pmem, pbuf - pmem);
  }

  return (pbuf - pmem);
}

/* Encodes vendor specific wpa ie for supporting mixed mode security */
static int
i5WlCfgEncodeVsWPAIe(ieee1905_client_bssinfo_type *bss_info,
  unsigned char *pmem, unsigned short bufsize)
{
  unsigned char *pbuf;
  unsigned short ver = WPA2_VERSION;
  unsigned short total_len = 0;
  unsigned short encrypt_type = bss_info->EncryptType &
    (IEEE1905_ENCR_TKIP | IEEE1905_ENCR_AES);
  unsigned short cipher_count = bcm_bitcount((uint8*)&encrypt_type, 2);

  if (!cipher_count) {
    i5TraceInfo("For bss %s there are no ciphers[%u] supporting mixed mode "
      "security to encode wpa vendor specific IE.",
      bss_info->bss_name, bss_info->EncryptType);
    return 0;
  }

  /*
   * OUI type + ver + multicast cipher + unicast_count +
   * unicast cipher suites + akm suite count + akm suite
   */
  total_len = WPA_IE_OUITYPE_LEN + WPA2_VERSION_LEN + WPA_SUITE_LEN +
    WPA_IE_SUITE_COUNT_LEN + (cipher_count * WPA_SUITE_LEN) +
    WPA_IE_SUITE_COUNT_LEN + WPA_SUITE_LEN;

  if (bufsize < (total_len + TLV_HDR_LEN)) {
    i5TraceInfo("Not enough buffer size[%u] to encode wpa vendor specific IE."
      "Minimum required buffer size[%u]\n", bufsize, (total_len + TLV_HDR_LEN));
    return 0;
  }

  pbuf = pmem;

  *pbuf++ = DOT11_MNG_VS_ID;
  *pbuf++ = total_len;

  // OUI Type
  pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_WPA_VS_IE_TYPE_WPA);

  // version
  pbuf += i5_cpy_to_LE16(pbuf, ver);

  // encode multicast ciphers
  if (bss_info->EncryptType & IEEE1905_ENCR_TKIP) {
    pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_WPA_VS_CIPHER_SUITE_TKIP);
  } else if(bss_info->EncryptType & IEEE1905_ENCR_AES) {
    pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_WPA_VS_CIPHER_SUITE_CCMP);
  }

  // encode unicast ciphers
  pbuf += i5_cpy_to_LE16(pbuf, cipher_count);
  if (bss_info->EncryptType & IEEE1905_ENCR_TKIP) {
    pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_WPA_VS_CIPHER_SUITE_TKIP);
  }
  if(bss_info->EncryptType & IEEE1905_ENCR_AES) {
    pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_WPA_VS_CIPHER_SUITE_CCMP);
  }

  // encode AKM suite selector
  pbuf += i5_cpy_to_LE16(pbuf, 1);
  pbuf += i5_cpy_host32_to_netbuf(pbuf, I5_WPA_VS_AKM_SUITE_PSK);

  if (i5TraceGet(i5TraceNoMod)) {
    prhex("Encoded vendor specific wpa ie:\n", pmem, pbuf - pmem);
  }

  return (pbuf - pmem);
}

/* Encodes security ie based on the bssinfo data.
 * Return 0 on success -1 otherwise.
 */
int
i5WlCfgEncodeSecurityIe(ieee1905_client_bssinfo_type *bss_info,
  unsigned char **security_ie, unsigned short *security_ie_len)
{
  unsigned char *pbuf, *pmem;
  unsigned short rem_len;

  BCM_REFERENCE(pbuf);

  if (bss_info->security_ie && bss_info->security_ie_len) {
    pmem = bss_info->security_ie;
    *security_ie_len = bss_info->security_ie_len;
    goto done;
  }

  bzero(i5_config.g_tlv_buf, i5_config.g_tlv_buf_sz);
  pbuf = pmem = i5_config.g_tlv_buf;

  rem_len = i5_config.g_tlv_buf_sz;

  if (bss_info->AuthType != IEEE1905_AUTH_OPEN) {
    pbuf += i5WlCfgEncodeRSNIe(bss_info, pbuf, rem_len - (pbuf - pmem), I5_WLCFG_RSNE);

    /* Insert vendor specific wpa ie for mixed mode security */
    if ((bss_info->AuthType & IEEE1905_AUTH_WPAPSK) && !(bss_info->current_band & BAND_6G)) {
      pbuf += i5WlCfgEncodeVsWPAIe(bss_info, pbuf, rem_len - (pbuf - pmem));
    }

    /* RSNXE override IE should not be present in 2G and 5G if MRSNO is enabled. So, insert RSNXE
     * override always if MRSNO is not enabled or for 6G
     */
    if (!IS_MAP_BSSINFO_MRSNO_ENAB(bss_info->flags) || (bss_info->current_band & BAND_6G)) {
      pbuf += i5WlCfgEncodeRSNXEIe(bss_info, pbuf, rem_len - (pbuf - pmem));
    }
  }

  if (bss_info->owe_transition_bss_name[0] != '\0') {
    pbuf += i5WlCfgEncodeOweIe(bss_info, pbuf, rem_len - (pbuf - pmem));
  }

  /* For MRSNO, insert RSNE override, Override 2 and RSNXE override IE */
  if (IS_MAP_BSSINFO_MRSNO_ENAB(bss_info->flags)) {
    /* For 6G RSNE override IE is not present */
    if (!(bss_info->current_band & BAND_6G)) {
      pbuf += i5WlCfgEncodeRSNEOverrideIE(bss_info, pbuf, rem_len - (pbuf - pmem));
    }
    pbuf += i5WlCfgEncodeRSNEOverride2IE(bss_info, pbuf, rem_len - (pbuf - pmem));
    pbuf += i5WlCfgEncodeRSNXEOverrideIE(bss_info, pbuf, rem_len - (pbuf - pmem));
  }

  *security_ie_len = pbuf - pmem;

done:
  *security_ie = (unsigned char*)calloc(1, *security_ie_len);
  if (*security_ie == NULL) {
    i5TraceErrPrint("Failed to allocate memory of %u bytes\n", *security_ie_len);
    return -1;
  }

  (void)memcpy_s(*security_ie, *security_ie_len, pmem, *security_ie_len);

  if (i5TraceGet(i5TraceNoMod)) {
    prhex("Encoded Security IE:\n", *security_ie, *security_ie_len);
  }

  return 0;
}

/* Helper function to validate cipher suite */
static unsigned short
i5WlCfgValidateCipherSuite(uint32 suite)
{
  if ((suite == I5_RSN_CIPHER_SUITE_TKIP) ||
    (suite == I5_WPA_VS_CIPHER_SUITE_TKIP)) {
    return IEEE1905_ENCR_TKIP;
  }

  if ((suite == I5_RSN_CIPHER_SUITE_CCMP) ||
    (suite == I5_WPA_VS_CIPHER_SUITE_CCMP)) {
    return IEEE1905_ENCR_AES;
  }
  if (suite == I5_RSN_CIPHER_SUITE_GCMP_256) {
    return IEEE1905_ENCR_GCMP256;
  }

  i5TraceError("Uknown cipher suite 0x%x\n", suite);

  return 0;
}

/* Helper function to validate cipher suite */
static unsigned short
i5WlCfgValidateAKMSuite(uint32 suite, unsigned short *auth_flags)
{
  if (suite == I5_RSN_AKM_SUITE_OWE) {
    *auth_flags = IEE1905_SECURITY_IE_AUTH_FLAG_OWE;
    return IEEE1905_AUTH_INVALID;
  }
  if (suite == I5_RSN_AKM_SUITE_WPA2PSK) {
    return IEEE1905_AUTH_WPA2PSK;
  }
  if (suite == I5_RSN_AKM_SUITE_WPA2PSK_SHA256) {
    *auth_flags = IEE1905_SECURITY_IE_AUTH_FLAG_WPA2PSK_SHA256;
    return 0;
  }
  if (suite == I5_RSN_AKM_SUITE_SAE) {
    return IEEE1905_AUTH_SAE;
  }
  if (suite == I5_RSN_AKM_SUITE_SAE_EXT) {
    return IEEE1905_AUTH_SAE_EXT;
  }
  if (suite == I5_RSN_AKM_SUITE_DPP) {
    return IEEE1905_AUTH_DPP;
  }
  if (suite == I5_WPA_VS_AKM_SUITE_PSK) {
    return IEEE1905_AUTH_WPAPSK;
  }

  i5TraceError("Uknown AKM suite 0x%x\n", suite);

  return 0;
}

/* Decodes RSN ie and updates the security params of the bss info object */
static int
i5WlCfgDecodeRSNIe(bcm_tlv_t *rsnie, ieee1905_client_bssinfo_type *bss_info, uint32 vndr_ie_type)
{
  unsigned short ver;
  unsigned char *buf, rem_len;
  uint32 parsed_data;
  char *group_cipher = "None";
  unsigned short count = 0, idx;
  unsigned short cipher = 0;
  unsigned short rsn_caps = 0;
  int rc = -1;    // Nonzero value indicates failure in ie processing.
  uint8 rsnie_len;
  char *ie_type = "rsn";

  /*
   * RSNE Override, RSNE Override_2 and vendor specific wpa Ie will have
   * additional 4 bytes(3 bytes OUI and 1 byte OUI type
   */
  if ((vndr_ie_type == I5_WFA_IE_TYPE_RSNE_OVERRIDE) ||
    (vndr_ie_type == I5_WFA_IE_TYPE_RSNE_OVERRIDE_2) ||
    (vndr_ie_type == I5_WPA_VS_IE_TYPE_WPA)) {
    buf = (unsigned char*)rsnie->data + WPA_IE_OUITYPE_LEN;
    rsnie_len = rsnie->len - WPA_IE_OUITYPE_LEN;
    switch (vndr_ie_type) {
      case I5_WFA_IE_TYPE_RSNE_OVERRIDE:
        ie_type = "rsn override";
        break;
      case I5_WFA_IE_TYPE_RSNE_OVERRIDE_2:
        ie_type = "rsn override 2";
        break;
      case I5_WPA_VS_IE_TYPE_WPA:
        ie_type = "wpa vendor specific";
        break;
    }
  } else {
    buf = (unsigned char*)rsnie->data;
    rsnie_len = rsnie->len;
  }

  if (rsnie_len < WPA2_VERSION_LEN) {
    i5TraceErrPrint("Invalid RSN ie len %d\n", rsnie_len);
    return rc;
  }

  // Validate version.
  i5_cpy_from_LE16(&ver, buf);
  if (ver != WPA2_VERSION) {
    i5TraceErrPrint("ver is %d expected version is %d\n", ver, WPA2_VERSION);
    return rc;
  }

  buf += WPA2_VERSION_LEN;
  rem_len = rsnie_len - WPA2_VERSION_LEN;

  // Parse group data / multicast cipher suite
  if (rem_len >= WPA_SUITE_LEN) {
    i5_cpy_netbuf_to_host32(&parsed_data, buf);
    buf += WPA_SUITE_LEN;
    rem_len -= WPA_SUITE_LEN;
    if (parsed_data == I5_WPA_VS_CIPHER_SUITE_TKIP) {
      group_cipher = "TKIP";
    } else if ((parsed_data == I5_RSN_CIPHER_SUITE_CCMP) ||
        (parsed_data == I5_WPA_VS_CIPHER_SUITE_CCMP)) {
      group_cipher = "CCMP";
    } else if (parsed_data == I5_RSN_CIPHER_SUITE_GCMP_256) {
      group_cipher = "GCMP256";
    } else {
      i5TraceError("Unknown group cipher %u\n", parsed_data);
    }
  }

  // Parse pairwise / unicast cipher suites
  if (rem_len >= WPA_IE_SUITE_COUNT_LEN) {
    buf += i5_cpy_from_LE16(&count, buf);
    rem_len -= WPA_IE_SUITE_COUNT_LEN;
    if (!count || (count > (rem_len / WPA_SUITE_LEN))) {
      i5TraceError("invalid ie pairwise count %d, remaining length %d \n",
        count, rem_len);
      goto end;
    }
    for (idx = 0; idx < count; idx++) {
      i5_cpy_netbuf_to_host32(&parsed_data, buf);
      buf += WPA_SUITE_LEN;
      rem_len -= WPA_SUITE_LEN;
      cipher |= i5WlCfgValidateCipherSuite(parsed_data);
    }
    bss_info->EncryptType |= cipher;
  }

  // Parse AKM suites
  if (rem_len >= WPA_IE_SUITE_COUNT_LEN) {
    buf += i5_cpy_from_LE16(&count, buf);
    rem_len -= WPA_IE_SUITE_COUNT_LEN;
    if (!count || (count > (rem_len / WPA_SUITE_LEN))) {
      i5TraceError("invalid ie akm suites count %d, remaining length %d \n",
        count, rem_len);
      goto end;
    }
    for (idx = 0; idx < count; idx++) {
      unsigned short tmp_auth_flags = 0;
      i5_cpy_netbuf_to_host32(&parsed_data, buf);
      buf += WPA_SUITE_LEN;
      rem_len -= WPA_SUITE_LEN;
      bss_info->AuthType |= i5WlCfgValidateAKMSuite(parsed_data, &tmp_auth_flags);
      bss_info->SecurityIe_Auth_Flag |= tmp_auth_flags;
    }
  }

  // Parse RSN capabilities
  if (rem_len >= RSN_CAP_LEN) {
    buf += i5_cpy_from_LE16(&rsn_caps, buf);
    rem_len -= RSN_CAP_LEN;
    bss_info->RsnCaps |= rsn_caps;
  }

  // Parse pmkid
  if (rem_len >= WPA2_PMKID_COUNT_LEN) {
    buf += i5_cpy_from_LE16(&count, buf);
    rem_len -= WPA2_PMKID_COUNT_LEN;
    if (count > (rem_len / WPA2_PMKID_LEN)) {
      i5TraceError("invalid ie pmkid scount %d, remaining length %d \n",
          count, rem_len);
      goto end;
    }
    buf += (count * WPA2_PMKID_LEN);
    rem_len -= (count * WPA2_PMKID_LEN);
  }

  // Parse group mgmt cipher suite
  if (rem_len >= WPA_SUITE_LEN) {
    i5_cpy_netbuf_to_host32(&parsed_data, buf);
    buf += WPA_SUITE_LEN;
    rem_len -= WPA_SUITE_LEN;
    if (parsed_data == I5_RSN_CIPHER_SUITE_BIP_CMAC_128) {
      i5Trace("group mgmt cipher is BIP-CMAC-128\n");
    }
  }

  if (rem_len > 0) {
    i5TraceInfo("Ignore remaining %d bytes\n", rem_len);
  }

  i5Trace("After decoding %s ie: AuthType[0x%x] Encryption[0x%x] "
    "SecurityIe_AuthFlags[0x%x] Group Cipher[%s] RSN Capabilities[0x%x]\n",
    ie_type, bss_info->AuthType, bss_info->EncryptType,
    bss_info->SecurityIe_Auth_Flag, group_cipher, bss_info->RsnCaps);

  rc = 0;    // Ie Processed successfully.

end:
  return 0;
}

/* Decodes Extended RSN Capabilities(RSNXE) and updates bss info object */
static int
i5WlCfgDecodeRSNXEIe(bcm_tlv_t *rsnxe, ieee1905_client_bssinfo_type *bss_info)
{
  int rc = -1;  // Non zero value indicates error
  dot11_rsnxe_t *rsnxe_ie_tlv = (dot11_rsnxe_t *)rsnxe;
  uint8 *cap = rsnxe_ie_tlv->cap;

  if (rsnxe_ie_tlv->len < 1) {
    i5TraceError("Invalid RSNXE ie or length %d, minimum expected "
      "length 1\n", rsnxe_ie_tlv->len);
    goto end;
  }

  if (cap && isset(cap, DOT11_CAP_SAE_HASH_TO_ELEMENT)) {
    bss_info->rsnxe |= I5_RSNXE_SAE_H2E;
  }

  i5Trace("RSNXE 0x%x\n", bss_info->rsnxe);
  rc = 0; //  Successfully decoded RSNXE ie.

end:
  return rc;
}

/* Decodes Extended RSN Capabilities override(RSNXE override) and updates bss info object */
static int
i5WlCfgDecodeRSNXEOverrideIe(bcm_tlv_t *rsnxe, ieee1905_client_bssinfo_type *bss_info)
{
  int rc = -1;  // Non zero value indicates error
  uint8 *cap;

  if (rsnxe->len < (WPA_IE_OUITYPE_LEN + 1)) {
    i5TraceError("Invalid RSNXE override ie or length %d, minimum expected "
      "length %d\n", rsnxe->len, (WPA_IE_OUITYPE_LEN + 1));
    goto end;
  }

  cap = (uint8*)(rsnxe->data + WPA_IE_OUITYPE_LEN);
  if (cap && isset(cap, DOT11_CAP_SAE_HASH_TO_ELEMENT)) {
    bss_info->rsnxe |= I5_RSNXE_SAE_H2E;
  }

  i5Trace("RSNXE override 0x%x\n", bss_info->rsnxe);
  rc = 0; //  Successfully decoded RSNXE ie.

end:
  return rc;
}

/* Decodes Owe Ie and updates bss info object */
static int
i5WlCfgDecodeOweIe(bcm_tlv_t *owe_ie, ieee1905_client_bssinfo_type *bss_info)
{
  int rc = -1;  // Non zero value indicates error
  unsigned char *buf;
  unsigned char bssid[MAC_ADDR_LEN];
  i5_dm_bss_type *pbss;
  i5_dm_device_type *selfDev = i5DmGetSelfDevice();
  unsigned char expected_ssid_len = 0;

  if (!selfDev) {
    i5TraceError("Failed to find self device\n");
    goto end;
  }

  if (owe_ie->len < OWE_TRANS_MODE_IE_FIXED_LEN) {
    i5TraceError("Invalid owe ie or length %d, minimum expected "
      "length %d\n", owe_ie->len, OWE_TRANS_MODE_IE_FIXED_LEN);
    goto end;
  }

  buf = (unsigned char*)owe_ie->data + WPA_IE_OUITYPE_LEN;

  // decode BSSID
  eacopy(buf, bssid);
  buf += MAC_ADDR_LEN;
  pbss = i5DmFindBSSFromDevice(selfDev, bssid);
  if (!pbss) {
    i5TraceError("Failed to find BSS for BSSID  "I5_MAC_DELIM_FMT" in self"
      "device\n", I5_MAC_PRM(bssid));
    goto end;
  }

  // decode SSID_len and SSID
  bss_info->ssid.SSID_len = *buf;
  buf++;
  expected_ssid_len = owe_ie->len - (OWE_TRANS_MODE_IE_FIXED_LEN - TLV_HDR_LEN);
  if (bss_info->ssid.SSID_len != expected_ssid_len) {
    i5TraceError("Malformed ie. Mismatch in expected ssid len %u vs ssid "
        "len in ie %u\n", expected_ssid_len, bss_info->ssid.SSID_len);
    goto end;
  }

  (void)memcpy_s(bss_info->ssid.SSID, sizeof(bss_info->ssid.SSID),
      buf, bss_info->ssid.SSID_len);
  buf += bss_info->ssid.SSID_len;

  if (!I5_SSIDS_MATCH(bss_info->ssid, pbss->ssid)) {
    i5TraceError("SSID match failed bss_ssid/oweie_ssid[%s/%s] len[%u/%u]\n",
      (char*)pbss->ssid.SSID, (char*)bss_info->ssid.SSID, pbss->ssid.SSID_len,
      bss_info->ssid.SSID_len);
    goto end;
  }

  snprintf(bss_info->owe_transition_bss_name,
    sizeof(bss_info->owe_transition_bss_name), "%s", pbss->ifname);

  i5Trace("RUID: "I5_MAC_DELIM_FMT" BSSID: "I5_MAC_DELIM_FMT" "
    "auth_type 0x%x OWE IE ssid %s, BSSID  "I5_MAC_DELIM_FMT"\n",
    I5_MAC_PRM(bss_info->RUID),I5_MAC_PRM(bss_info->BSSID),
    bss_info->AuthType, (char*)bss_info->ssid.SSID, I5_MAC_PRM(bssid));

  rc = 0; //  Successfully decoded OWE ie.

end:
  return rc;
}

/* Decodes security ie and updates the security params of the bss info object
 * Returns 0 on success -1 otherwise.
 */
int
i5WlCfgDecodeSecurityIe(unsigned char *security_ie, unsigned short security_ie_len,
  ieee1905_client_bssinfo_type *bss_info)
{
  int rc = -1;  // Non zero value indicates error
  bcm_tlv_t *tlv = NULL;
  int tlv_len = security_ie_len;

  if (!security_ie || security_ie_len < TLV_HDR_LEN) {
    i5TraceErrPrint("Invalid security ie or length %d, minimum expected "
      "length %d\n", security_ie_len, TLV_HDR_LEN);
    goto end;
  }

  if (i5TraceGet(i5TraceNoMod)) {
    prhex("RSN ie:\n", (unsigned char*)security_ie, security_ie_len);
  }

  /* Reset EncryptType and AuthType. Use the one come in Security IE */
  bss_info->EncryptType = 0;
  bss_info->AuthType = IEEE1905_AUTH_INVALID;

  /* Disable MRSNO. Enable it based on the IE */
  bss_info->flags &= ~MAP_BSSINFO_MRSNO;

  /* Traverse through each IE */
  for (tlv = (bcm_tlv_t *)security_ie; tlv != NULL;
    tlv = (bcm_tlv_t *)bcm_next_tlv((bcm_tlv_t *)tlv, &tlv_len)) {

    i5Trace("ID %d len %d\n", tlv->id, tlv->len);

    if (i5TraceGet(i5TraceNoMod)) {
      prhex("ie:\n", (unsigned char*)tlv, (tlv->len + TLV_HDR_LEN));
    }

    if (tlv->id == DOT11_MNG_RSN_ID) {
      rc = i5WlCfgDecodeRSNIe(tlv, bss_info, 0);
      if (rc) {
        i5TraceError("Failed to parse RSN ie rc %d\n", rc);
        goto end;
      }
    } else if (tlv->id == DOT11_MNG_RSNXE_ID) {
      rc = i5WlCfgDecodeRSNXEIe(tlv, bss_info);
      if (rc) {
        i5TraceError("Failed to parse RSNXE IE rc %d\n", rc);
        goto end;
      }
    } else if (tlv->id == DOT11_MNG_VS_ID) {
      uint32 vndr_ie_type = 0;

      (void)i5_cpy_netbuf_to_host32(&vndr_ie_type, tlv->data);
      if (vndr_ie_type == I5_WFA_IE_TYPE_OWE) {
        rc = i5WlCfgDecodeOweIe(tlv, bss_info);
        if (rc) {
          i5TraceError("Failed to parse OWE IE rc %d\n", rc);
          goto end;
        }
      } else if ((vndr_ie_type == I5_WFA_IE_TYPE_RSNE_OVERRIDE) ||
        (vndr_ie_type == I5_WFA_IE_TYPE_RSNE_OVERRIDE_2) ||
        (vndr_ie_type == I5_WPA_VS_IE_TYPE_WPA)) {
        rc = i5WlCfgDecodeRSNIe(tlv, bss_info, vndr_ie_type);
        if (rc) {
          i5TraceError("Failed to parse RSN override ie rc %d\n", rc);
          goto end;
        }

        /* If RSNE Override and Override 2 IE's are present means,
         * MRSNO should be enabled
         */
        if (vndr_ie_type != I5_WPA_VS_IE_TYPE_WPA) {
          bss_info->flags |= MAP_BSSINFO_MRSNO;
        }
      } else if (vndr_ie_type == I5_WFA_IE_TYPE_RSNXE_OVERRIDE) {
        rc = i5WlCfgDecodeRSNXEOverrideIe(tlv, bss_info);
        if (rc) {
          i5TraceError("Failed to parse RSNXE override IE rc %d\n", rc);
          goto end;
        }
      } else {
        i5TraceError("Unknown Vendor IE Type 0x%x len %d\n", vndr_ie_type, tlv->len);
      }
    } else {
      i5TraceError("Unknown ie type %d len %d\n", tlv->id, tlv->len);
    }
  }

  rc = 0; //  Successfully decoded security ie.

end:
  return rc;
}

/* Helper function to store the rsn obj for owe transition */
static void
i5WlCfgStoreRSNObjForOweTransition(unsigned char *RUID, unsigned char *BSSID,
    ieee1905_client_bssinfo_type *bssinfo, unsigned char *transition_BSSID,
    ieee1905_ssid_type *transition_ssid)
{
  ieee1905_client_bssinfo_type tmp_bssinfo;
  unsigned char *security_ie = NULL;
  unsigned short security_ie_len = 0;
  unsigned char bss_adv_config_flag = 0;

  // Copy the bssinfo and overwrite the ssid and bssid with transition_ssid and
  // transition_BSSID respective to generate owe ie.
  bzero(&tmp_bssinfo, sizeof(tmp_bssinfo));
  (void)memcpy_s(&tmp_bssinfo, sizeof(tmp_bssinfo), bssinfo, sizeof(*bssinfo));
  eacopy(transition_BSSID, tmp_bssinfo.BSSID);
  (void)memcpy_s(&tmp_bssinfo.ssid, sizeof(tmp_bssinfo.ssid),
      transition_ssid, sizeof(*transition_ssid));

  (void)i5WlCfgEncodeSecurityIe(&tmp_bssinfo, &security_ie, &security_ie_len);
  (void)ieee1905_update_rsn_params_obj_to_list(RUID, BSSID, -1,
      security_ie, security_ie_len);
  if (!bssinfo->Closed) {
    bss_adv_config_flag |= I5_BSS_ADV_CFG_SSID_ADVERTISEMENT;
  }
  (void)ieee1905_update_adv_config_to_rsn_params_obj_list(RUID, BSSID, -1,
    bss_adv_config_flag);
  free(security_ie);
}

// Reconfigures agent devices to owe-transition mode security.
void i5WlCfgReconfigureDeviceForOweTransition(i5_dm_device_type *pdevice)
{
  i5_dm_interface_type *pdmif;
  ieee1905_client_bssinfo_type *owe_bssinfo, *open_bssinfo, *list;
  i5_dm_bss_type *pbss, *pbss_open, *pbss_owe;

  ieee1905_cleanup_rsn_params_obj_list();

  // Loop through each client bssinfo object of the controller.
  // Find bssinfo corrosponding to open security and owe security.
  foreach_iglist_item(list, ieee1905_client_bssinfo_type,
    i5_config.client_bssinfo_list) {
    open_bssinfo = owe_bssinfo = NULL;

    if ((list->AuthType == IEEE1905_AUTH_OPEN) &&
      (list->owe_transition_bss_name[0] != '\0')) {
      owe_bssinfo = i5WlCfgFindBssMatchingBssName(list->owe_transition_bss_name);
      open_bssinfo = list;
    }

    if (!owe_bssinfo || !open_bssinfo) {
      continue;
    }

    // Loop through each interface of the input device. Interfaces for which
    // owe transition needs to be enabled, fetch the bss objects which matches
    // open ssid and owe ssid.
    foreach_i5glist_item(pdmif, i5_dm_interface_type, pdevice->interface_list) {
      if (!I5_IS_IFR_OWE_TRANSITON_ENAB(pdmif->flags)) {
        continue;
      }

      pbss_open = pbss_owe = NULL;
      foreach_i5glist_item(pbss, i5_dm_bss_type, pdmif->bss_list) {
        if (I5_SSIDS_MATCH(pbss->ssid, open_bssinfo->ssid)) {
            pbss_open = pbss;
        }
        if (I5_SSIDS_MATCH(pbss->ssid, owe_bssinfo->ssid)) {
          pbss_owe = pbss;
        }
        if (pbss_open && pbss_owe) {
          break;
        }
      }

      if (!pbss_open || !pbss_owe) {
        i5TraceError("For dev["I5_MAC_DELIM_FMT"] IFR["I5_MAC_DELIM_FMT"] "
          "could not find bss operating on open_ssid[%s] or owe_ssid[%s] "
          "Hence skip owe transition enable on it.\n",
          I5_MAC_PRM(pdevice->DeviceId), I5_MAC_PRM(pdmif->InterfaceId),
          open_bssinfo->ssid.SSID, owe_bssinfo->ssid.SSID);
        return;
      }

      // Create RSN object for owe bss and add to the list.
      owe_bssinfo->current_band = pdmif->band;
      i5WlCfgStoreRSNObjForOweTransition(pdmif->InterfaceId, pbss_owe->BSSID,
        owe_bssinfo, pbss_open->BSSID, &pbss_open->ssid);
      // Create RSN object for open bss and add to the list
      open_bssinfo->current_band = pdmif->band;
      i5WlCfgStoreRSNObjForOweTransition(pdmif->InterfaceId, pbss_open->BSSID,
        open_bssinfo, pbss_owe->BSSID, &pbss_owe->ssid);
    }
  }

  pdevice->dev_flags &= ~I5_DEV_FLAG_RECONFIG_TO_OWE_TRANSITION;
  if (pdevice->oweTransTimer) {
    i5TimerFree(pdevice->oweTransTimer);
    pdevice->oweTransTimer = NULL;
  }

  i5Trace("sending extended configuration request to device "
    "["I5_MAC_DELIM_FMT"]\n", I5_MAC_PRM(pdevice->DeviceId));
  i5MessageBSSConfigurationExtendedRequestSend(pdevice);
}

// Performs the bss reconfiguration on agent device.
void i5WlCfgProcessReconfigRequest()
{
  i5_rsn_params_obj_t *rsn_params_obj;

  foreach_iglist_item(rsn_params_obj, i5_rsn_params_obj_t,
    i5_config.rsn_params_obj_list) {
    if (i5_config.cbs.reconfig_bss_on_ifr) {
      i5_config.cbs.reconfig_bss_on_ifr(rsn_params_obj);
    }
  }
  if (i5_config.cbs.notify_command) {
    i5_config.cbs.notify_command(I5_NOTIFY_CMD_UPDATE_BSS_CONFIG_TO_HOSTAPD, NULL);
  }
}

// Timer callback for owe transition configuration on the agent device.
void i5WlCfgOweTransitionTimerCb(void *arg)
{
  i5_dm_device_type *device = (i5_dm_device_type*)arg;

  if (!device) {
    i5TraceInfo("Invalid device pointer\n");
    return;
  }

  device->dev_flags |= I5_DEV_FLAG_RECONFIG_TO_OWE_TRANSITION;

  i5Trace("Sending Topology Query to device["I5_MAC_DELIM_FMT"]\n",
    I5_MAC_PRM(device->DeviceId));

  i5MessageRawTopologyQuerySend(device->psock, device->DeviceId, 0,
    i5MessageTopologyQueryValue, device);
}

/* Master shared key / message authentication helper functions */

/* NVRAM variable holding the hex-encoded master shared key.
 * MUST stay in sync with WBD_NVRAM_MASTER_SHARED_KEY defined in
 * components/apps/wbd2/trunk/shared/wbd.h.
 */
#define I5_WLCFG_NVRAM_MASTER_SHARED_KEY    "map_master_shared_key"

/* Compile-time agreement check: I5_HLD_AUTH_KEY_SIZE (ieee1905_socket.h) must
 * equal SHA256_DIGEST_LENGTH from the crypto library.  This fires at build time
 * if the two definitions ever drift apart.
 */
_Static_assert(I5_HLD_AUTH_KEY_SIZE == SHA256_DIGEST_LENGTH,
               "I5_HLD_AUTH_KEY_SIZE out of sync with SHA256_DIGEST_LENGTH");

/* Convert binary key to hex string. out must hold (I5_HLD_AUTH_KEY_SIZE * 2 + 1) bytes */
static void
i5WlCfgMasterKeyToHex(const unsigned char *key, char *out)
{
	int i;

	for (i = 0; i < I5_HLD_AUTH_KEY_SIZE; i++) {
		snprintf(&out[i * 2], 3, "%02x", key[i]);
	}
	out[I5_HLD_AUTH_KEY_SIZE * 2] = '\0';
}

/* Load master shared key from NVRAM into i5_config.master_shared_key and set the exist flag */
int
i5WlCfgLoadMasterKey(void)
{
	char *key_hex;
	int i;

	/* Get key from NVRAM */
	key_hex = nvram_safe_get(I5_WLCFG_NVRAM_MASTER_SHARED_KEY);
	if (strlen(key_hex) != (I5_HLD_AUTH_KEY_SIZE * 2)) {
		i5TraceError("No master shared key found in NVRAM or invalid length\n");
		return -1;
	}

	/* Convert hex string to binary */
	for (i = 0; i < I5_HLD_AUTH_KEY_SIZE; i++) {
		char hex_byte[3] = {key_hex[i*2], key_hex[i*2+1], '\0'};
		i5_config.master_shared_key[i] = (unsigned char)strtoul(hex_byte, NULL, 16);
	}

	i5DmGetSelfDevice()->dev_flags |= I5_DEV_FLAG_HAS_MASTER_KEY;
	i5Trace("Master shared key loaded from NVRAM\n");
	return 0;
}

/* Controller: generate (if absent) or load the master shared key, persist to NVRAM */
static int
i5WlCfgGenerateOrLoadMasterKey()
{
	char key_hex[(I5_HLD_AUTH_KEY_SIZE * 2) + 1];

	/* Already available (in memory or NVRAM) */
	if (i5WlCfgLoadMasterKey() == 0) {
		return 0;
	}

	/* Generate a fresh random key */
	bcm_RAND_bytes(i5_config.master_shared_key, I5_HLD_AUTH_KEY_SIZE);
	i5WlCfgMasterKeyToHex(i5_config.master_shared_key, key_hex);

	nvram_set(I5_WLCFG_NVRAM_MASTER_SHARED_KEY, key_hex);
	nvram_commit();

	i5DmGetSelfDevice()->dev_flags |= I5_DEV_FLAG_HAS_MASTER_KEY;
	i5Trace("Master shared key generated and stored in NVRAM\n");
	return 0;
}

/* Agent: store a master shared key received in WSC M2 into i5_config + NVRAM, set exist flag */
int
i5WlCfgStoreMasterKey(const unsigned char *key)
{
	char key_hex[(I5_HLD_AUTH_KEY_SIZE * 2) + 1];
	i5_dm_device_type *controller_device = i5DmFindController();

	if (key == NULL) {
		return -1;
	}

	(void)memcpy_s(i5_config.master_shared_key, I5_HLD_AUTH_KEY_SIZE,
		key, I5_HLD_AUTH_KEY_SIZE);
	i5WlCfgMasterKeyToHex(i5_config.master_shared_key, key_hex);

	/* Persist only if changed to avoid unnecessary flash writes */
	if (!nvram_match(I5_WLCFG_NVRAM_MASTER_SHARED_KEY, key_hex)) {
		nvram_set(I5_WLCFG_NVRAM_MASTER_SHARED_KEY, key_hex);
		nvram_commit();
		i5Trace("Master shared key received in M2 stored in NVRAM\n");
	}

	i5DmGetSelfDevice()->dev_flags |= I5_DEV_FLAG_HAS_MASTER_KEY;
	if (controller_device) {
		controller_device->dev_flags |= I5_DEV_FLAG_HAS_MASTER_KEY;
	}
	return 0;
}

/* Shared core: calculate HMAC-SHA256 MIC over 'data', storing the first 16 bytes in mic.
 * Used by both the HLD and the Broadcom vendor-specific MIC helpers.
 */
static void
i5WlCfgComputeMic(const unsigned char *data, unsigned int data_len, unsigned char *mic)
{
	unsigned char digest[SHA256_DIGEST_LENGTH];

	hmac_sha256(i5_config.master_shared_key, I5_HLD_AUTH_KEY_SIZE,
		(unsigned char *)data, data_len, digest, NULL);

	(void)memcpy_s(mic, I5_VNDR_AUTH_MIC_SIZE, digest, I5_VNDR_AUTH_MIC_SIZE);
}

/* Shared core: build the MIC inner TLV {type, len, [flags, mic_len, MIC]} over 'data'.
 * Returns 0 if the TLV was built (key exists), -1 otherwise.
 */
static int
i5WlCfgBuildMicTlv(const unsigned char *data, unsigned int data_len,
	unsigned char *out_tlv, unsigned int out_sz, unsigned int *out_len)
{
	i5_tlv_t *ptlv;
	unsigned char *pval;

	if (out_tlv == NULL || out_len == NULL) {
		return -1;
	}

	if (out_sz < (sizeof(i5_tlv_t) + I5_VNDR_AUTH_MIC_TLV_VALUE_SIZE)) {
		i5TraceError("MIC TLV buffer too small (%u)\n", out_sz);
		return -1;
	}

	ptlv = (i5_tlv_t *)out_tlv;
	ptlv->type = I5_HLD_AUTH_MIC_TLV_TYPE;
	ptlv->length = htons(I5_VNDR_AUTH_MIC_TLV_VALUE_SIZE);

	/* Value: flags(1) || mic_len(1) || MIC */
	pval = out_tlv + sizeof(i5_tlv_t);
	pval[0] = I5_VNDR_AUTH_MIC_FLAG_MIC_PRESENT;
	pval[1] = I5_VNDR_AUTH_MIC_SIZE;

	i5WlCfgComputeMic(data, data_len, pval + I5_VNDR_AUTH_MIC_TLV_HDR_SIZE);

	*out_len = sizeof(i5_tlv_t) + I5_VNDR_AUTH_MIC_TLV_VALUE_SIZE;
	return 0;
}

/* Shared core: locate the MIC inner TLV in vndr_data and verify it against 'data'.
 * Returns 0 if acceptable (no key provisioned, or MIC present and valid), -1 if rejected.
 */
static int
i5WlCfgVerifyMicTlv(const unsigned char *data, unsigned int data_len,
	unsigned char *vndr_data, unsigned int vndr_len)
{
	unsigned char *mic = NULL;
	unsigned char mic_len = 0;
	unsigned char calc_mic[I5_VNDR_AUTH_MIC_SIZE];
	unsigned char result = 0;
	size_t i;

	/* Key exists -> a valid MIC TLV is mandatory (fail-closed). The TLV layer parses the
	 * extensible value (flags || mic_len || MIC) and returns the MIC field.
	 */
	if (i5TlvBRCMVendorMicTlvGet(vndr_data, vndr_len, &mic, &mic_len) != 0) {
		i5TraceError("MIC verify: MIC TLV missing/malformed while key provisioned - rejected\n");
		return -1;
	}

	if (mic_len != I5_VNDR_AUTH_MIC_SIZE) {
		i5TraceError("MIC verify: unexpected MIC length %d (expected %d)\n",
			mic_len, I5_VNDR_AUTH_MIC_SIZE);
		return -1;
	}

	i5WlCfgComputeMic(data, data_len, calc_mic);

	/* Constant-time comparison to prevent timing attacks */
	for (i = 0; i < I5_VNDR_AUTH_MIC_SIZE; i++) {
		result |= (calc_mic[i] ^ mic[i]);
	}

	if (result != 0) {
		i5TraceError("MIC verify: MIC mismatch (len=%d) - rejected\n", data_len);
		return -1;
	}

	i5TraceInfo("MIC verify: OK (len=%d)\n", data_len);
	return 0;
}

/* ---- HLD (Higher Layer Data) message MIC: computed over (protocol || payload) ---- */

/* Build the MIC inner TLV for an HLD message into out_tlv. Returns 0 on success, -1 otherwise. */
int
i5WlCfgBuildHldAuthMicTlv(unsigned char protocol, unsigned char *payload, unsigned int payload_len,
  unsigned char *out_tlv, unsigned int out_sz, unsigned int *out_len)
{
	unsigned char *combined;
	unsigned int combined_len;
	int ret;

	/* MIC input = protocol(1) || payload */
	combined_len = 1 + payload_len;
	combined = (unsigned char *)malloc(combined_len);
	if (combined == NULL) {
		return -1;
	}
	combined[0] = protocol;
	(void)memcpy_s(&combined[1], combined_len - 1, payload, payload_len);

	ret = i5WlCfgBuildMicTlv(combined, combined_len, out_tlv, out_sz, out_len);

	free(combined);
	return ret;
}

/* Verify the MIC inner TLV of an HLD message. Returns 0 if acceptable, -1 if rejected. */
int
i5WlCfgVerifyHldAuthMicTlv(unsigned char protocol, unsigned char *payload,
	unsigned int payload_len, unsigned char *vndr_data, unsigned int vndr_len)
{
	unsigned char *combined;
	unsigned int combined_len;
	int ret;

	/* MIC input = protocol(1) || payload */
	combined_len = 1 + payload_len;
	combined = (unsigned char *)malloc(combined_len);
	if (combined == NULL) {
		return -1;
	}
	combined[0] = protocol;
	(void)memcpy_s(&combined[1], combined_len - 1, payload, payload_len);

	ret = i5WlCfgVerifyMicTlv(combined, combined_len, vndr_data, vndr_len);

	free(combined);
	return ret;
}

/* ---- Broadcom vendor specific message MIC: computed over the payload (no protocol byte) ---- */

/* Build the MIC inner TLV for a Broadcom vendor specific message. Returns 0 on success, -1 else. */
int
i5WlCfgBuildVndrAuthMicTlv(unsigned char *payload, unsigned int payload_len, unsigned char *out_tlv,
  unsigned int out_sz, unsigned int *out_len)
{
	return i5WlCfgBuildMicTlv(payload, payload_len, out_tlv, out_sz, out_len);
}

/* Verify the MIC inner TLV of a Broadcom vendor specific message. Returns 0/-1. */
int
i5WlCfgVerifyVndrAuthMicTlv(unsigned char *payload, unsigned int payload_len,
	unsigned char *vndr_data, unsigned int vndr_len)
{
	return i5WlCfgVerifyMicTlv(payload, payload_len, vndr_data, vndr_len);
}
#endif /* MULTIAP */
#endif /* WIRELESS */
