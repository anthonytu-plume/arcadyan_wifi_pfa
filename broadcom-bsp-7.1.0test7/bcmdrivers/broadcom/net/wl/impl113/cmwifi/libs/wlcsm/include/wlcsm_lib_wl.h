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
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: wlcsm_lib_wl.h 865645 2025-12-20 01:36:34Z $
 */
/**  @file wlcsm_lib_wl.h
 *    @brief wlcsm wl related definisions and API prototypes
 */
#ifndef __WLCSM_LIB_WL_H__
#define __WLCSM_LIB_WL_H__

/* #define WL_MAX_NUM_BSSID 4 */
/* #define WL_MAX_NUM_SSID  WL_MAX_NUM_BSSID */

#ifndef IFNAMESIZE
#define IFNAMESIZE 16
#endif
#define DEV_TYPE_LEN		3
#ifdef CMWIFI
#define MAX_WLIF_NUM		24	/* 3 (radios) x 8 (BSSs per radio) */
#else
#define MAX_WLIF_NUM		8
#endif

#ifndef ETHER_ADDR_LEN
#define ETHER_ADDR_LEN		6
#endif

#define CSIMON_GRP_BIT		2	/* Multicast group bit for CSI record transfer */
#define CSI_MAX_PAYLOAD		2048
#define CSI_MAX_STA		5

int wlcsm_wl_get_intf_no(int idx);
int wlcsm_wl_get_adapter_no(void);

int wl_get_br_names(char *brnames);
int wl_get_br_ifnames(char *br, char *ifnames);

extern int wl_ioctl(char *name, int cmd, void *buf, int len);
extern int wl_iovar_set(char *ifname, char *iovar, void *param, int paramlen);
extern int wl_iovar_getbuf(char *ifname, char *iovar, void *param,
	int paramlen, void *bufptr, int buflen);
extern int wl_iovar_getint(char *ifname, char *iovar, int *val);
extern int wlcsm_wl_getRadioAbsoluteTransmitPower(char *ifname, int *power);

/* some parameters for wifi_getRadioTrafficStats2 */
typedef struct wlcsm_radio_stats {
	int ch_util;
	int act_factor;
	int cst_exc;
	int retx_metric;
} wlcsm_radio_stats_t;

extern int wlcsm_getRadioStats2(char *ifname, wlcsm_radio_stats_t *pstats);

/* CSI storage structure */
typedef struct wl_csi_rec {
	char mac[ETHER_ADDR_LEN];
	time_t time;
	char buf[CSI_MAX_PAYLOAD];
} wl_csi_rec_t;

/* BCM_CSIMON_VER 1 for the new cfo field for csi record, to allow HAL to read cfo */
/* BCM_CSIMON_VER 2 support of BE CSI format */
#define BCM_CSIMON_VER	2

typedef union bcm_csimon_hdr {
	unsigned char u8[64];
	struct {
		unsigned int format_id;				/*  Id/version */
		unsigned char client_ea[ETHER_ADDR_LEN];	/*  client MAC address */
		unsigned char bss_ea[ETHER_ADDR_LEN];		/*  BSS MAC address */
		unsigned short chanspec;			/*  band, channel, bandwidth */
		unsigned char txstreams;			/*  number of tx spatial streams */
		unsigned char rxstreams;			/*  number of rx spatial streams */
		unsigned int report_ts;				/*  CSI Rx TSF timer timestamp */
		unsigned int assoc_ts;				/*  TSF at association time */
		char rssi[4];					/*  RSSI for each rx chain */
		unsigned int cfo;				/* Carrier Freqency Offset */
	} data;
} bcm_csimon_hdr_t;

/* CSI report config format: 8 32bits words, to decode the csi rec */
/* pkt_bw: word:0, bit 14, 15 */
/* 0:20 MHz, 1: 40 MHz, 2:80 MHz, 4:160 MHz */
#define CSI_CONFIG_PKTBW_AX_IDX 0
#define CSI_CONFIG_PKTBW_AX_LSB 14
#define CSI_CONFIG_PKTBW_AX_MSK 0x3

/* phy_bw: word:0, bit 16, 17 */
/* 0:20 MHz, 1: 40 MHz, 2:80 MHz, 4:160 MHz */
#define CSI_CONFIG_PHYBW_AX_IDX 0
#define CSI_CONFIG_PHYBW_AX_LSB 16
#define CSI_CONFIG_PHYBW_AX_MSK 0x3

/* ntx: word:0, bit 21, 22 */
#define CSI_CONFIG_NTX_AX_IDX 0
#define CSI_CONFIG_NTX_AX_LSB 21
#define CSI_CONFIG_NTX_AX_MSK 0x3

/* num_tones: word:6, bit 30, 31 (as least 2 bits) and word:7, bit 0~8 (as high 9 bits) */
#define CSI_CONFIG_NUM_TONES_AX_IDX 6
#define CSI_CONFIG_NUM_TONES_AX_LSB 30
#define CSI_CONFIG_NUM_TONES_AX_MSK 0x3
#define CSI_CONFIG_NUM_TONES_AX_EXT_IDX 7
#define CSI_CONFIG_NUM_TONES_AX_EXT_SHIFT 2
#define CSI_CONFIG_NUM_TONES_AX_EXT_MSK 0x1FF

/* pkt_bw: word:0, bit 2-4 */
/* 0:20 MHz, 1: 40 MHz, 2:80 MHz, 4:160 MHz, 5:320 MHz */
#define CSI_CONFIG_PKTBW_BE_IDX 0
#define CSI_CONFIG_PKTBW_BE_LSB 2
#define CSI_CONFIG_PKTBW_BE_MSK 0x7

/* phy_bw: word:0, bit 5-7 */
/* 0:20 MHz, 1: 40 MHz, 2:80 MHz, 4:160 MHz, 5:320 MHz */
#define CSI_CONFIG_PHYBW_BE_IDX 0
#define CSI_CONFIG_PHYBW_BE_LSB 5
#define CSI_CONFIG_PHYBW_BE_MSK 0x7

/* num_tones: word:6, bit 16-26 */
#define CSI_CONFIG_NUM_TONES_BE_IDX 6
#define CSI_CONFIG_NUM_TONES_BE_LSB 16
#define CSI_CONFIG_NUM_TONES_BE_MSK 0x7ff

/* Macro to fetch the config field */
#define CSI_EXTRACT_CONFIG_WORD(a, b) \
	(((a)[CSI_CONFIG_##b##_IDX] >> CSI_CONFIG_##b##_LSB) & CSI_CONFIG_##b##_MSK)

#define CSI_EXTRACT_CONFIG_WORD_SPILL(a, b) \
	((((a)[CSI_CONFIG_##b##_IDX] >> CSI_CONFIG_##b##_LSB) & CSI_CONFIG_##b##_MSK) + \
	(((a)[CSI_CONFIG_##b##_EXT_IDX] & CSI_CONFIG_##b##_EXT_MSK) << CSI_CONFIG_##b##_EXT_SHIFT))

#define CSI_CHIP_TYPE_AX 1
#define CSI_CHIP_TYPE_BE 2

typedef union bcm_csi_rpt_config {
	unsigned int config[8];
} bcm_csi_rpt_config_t;

typedef int (* csi_cb_t)(unsigned int radioIndex, char *buf);

extern int wl_csi_get_chip_type(unsigned int radioIndex);

extern int wl_set_csimon(unsigned int radioIndex, unsigned char *sta,
	unsigned char enable, unsigned int period);
extern int wl_csi_start(unsigned int radioIndex);
extern int wl_csi_stop(unsigned int radioIndex);
void wl_csi_register(csi_cb_t cb);
#endif /* __WLCSM_LIB_WL_H__ */
