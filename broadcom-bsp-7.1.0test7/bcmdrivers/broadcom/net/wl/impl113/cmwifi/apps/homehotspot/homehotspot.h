/*
 * Home Hotspot Manager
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
 * $Id: homehotspot.h 832801 2023-11-13 20:14:38Z $
 */

/* This file includes Home Hotspot Manager */

#ifndef _homehotspot_h_
#define _homehotspot_h_

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <assert.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>
#include <sys/wait.h>
#include <signal.h>
#include <ctype.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <net/if.h>
#include <linux/if_packet.h>

#include <netinet/in.h>
#include <arpa/inet.h>
#include <typedefs.h>
#include <proto/ethernet.h>
#include <wlif_utils.h>
#include <radius.h>

#include <bcmnvram.h>
#include <shutils.h>
#include <wlutils.h>
#include <bcmcrypto/md5.h>

#define MAX_RADIO      2
#define MAX_SSID_RADIO 32

#define MAX_NAS_ID_LEN                  32
#define MAX_CALLED_STA_ID_LEN           32
#define MAX_ACCT_ID_LEN                 16
#define ETHER_ADDR_STR_LEN              18
#define MAX_USER_KEY_LEN                80

#define MAX_SUPPLICANTS                 128  /* Based on nas MAX_SUPPLICANTS */
#define HHS_MAX_NUM_INTERFACES          (MAX_SSID_RADIO*MAX_RADIO)

/* debug stuff */
#define BCMDBG
#ifdef BCMDBG
extern int debug_hhs;
#define HHSDBG(fmt, arg...)	(\
{ \
	if (debug_hhs) { \
		fprintf(stderr, "%s: "fmt, __FUNCTION__ , ##arg); \
	} \
} \
)
#define HHSHEX(mem, size)	(\
{ \
	if (debug_hhs) { \
		char buf[80]; \
		int i, j, k; \
		for (i = 0; i < size; ) { \
			j = sprintf(buf, "%04X: ", i); \
			for (k = 0; k < 16 && i < size; k++, i++) \
				j += sprintf(&buf[j], " %02X", mem[i]); \
			printf("%s\n", buf); \
		} \
	} \
} \
)
#else	/* #if BCMDBG */
#define HHSDBG(fmt, arg...)
#define HHSHEX(mem, size)
#endif	/* #if BCMDBG */
#define HHSMSG(fmt, arg...)	printf(fmt , ##arg)

/* Timeout */
typedef struct timeout {
	/* Running Value */
	uint32 value;
	/* Configurable Threshold */
	uint32 threshold;
} timeout_t;

/* Binary String */
typedef struct binstring {
	unsigned int length;
	uint8 data[MAX_USER_KEY_LEN + 1];
} binstring_t;

/* Radius Accounting */
typedef struct radius_acct {
	/* Client interface IP address */
	struct sockaddr_storage client;
	/* server IP address */
	struct sockaddr_storage server;
	/* Secret key */
	binstring_t secret;
	/* Socket Descriptor */
	int wan;
	/* Interim Interval */
	uint32 interim_to;
	/* nas mac address */
	char nas_id[MAX_NAS_ID_LEN+1];
	char called_sta_id[MAX_CALLED_STA_ID_LEN+1];
	uint32 nas_type;
	uint8  packet_id;
	uint32 packet_sent;
	uint32 packet_rcvd;
} radius_acc_t;

/* Station Radius Accounting */
typedef struct sta_acct {
	radius_acc_t	*radius;
	radius_header_t *request;
	/* Accouting Session ID */
	uint8 id[MAX_ACCT_ID_LEN+1];
	/* Accounting Interim Interval */
	timeout_t interim_timer;
} sta_acct_t;

/* DHCP Lease */
typedef struct dhcp_lease {
	/* IP Address */
	/* Lease time */
} dhcp_lease_t;

/* Connection Monitoring */
typedef struct connection_mon {
	/* Current rate */
	uint32 cur_rate;
	/* Min Rate threshold */
	uint32 min_rate;
	/* Timer */
	timeout_t timer;
} connection_mon_t;

typedef enum {
	MODE_DISABLE=1,
	MODE_BRIDGE,
	MODE_L2OGRE,
} hhs_mode_t;

/* Home Hotspot Station */
typedef struct hhs_sta {
	/* Pointer to next STA in list */
	struct hhs_sta *next;
	/* Ponint back to SSID struct */
	struct hhs_ssid *ssid;
	/* Flags use of item */
	ushort used;
	/* Runtime flags */
	uint16 flags;
	/* Authentication/Authorization Status */
	uint32 status;
	/* Use timestamp */
	time_t last_use;
	/* MAC Address */
	struct ether_addr ea;
	dhcp_lease_t lease;
	/* Accounting Info */
	sta_acct_t acct;
	/* Sesion Timer */
	timeout_t sess_timer;
	/* Idle Timer */
	timeout_t idle_timer;
	/* Connection Monitoring */
	connection_mon_t cmon;
	/* Driver Info */
	sta_info_t	stainfo;
} hhs_sta_t;

/* Home Hotspot SSID */
typedef struct hhs_ssid {
	/* Interface Name */
	char interface[IFNAMSIZ+1];
	/* SSID Name */
	char ssid[MAX_SSID_LEN+1];
	/* MAC Address */
	struct ether_addr ea;
	/* STA Array */
	hhs_sta_t sta[MAX_SUPPLICANTS];
	/* Hashed STA  Array */
	hhs_sta_t *sta_hashed[MAX_SUPPLICANTS];
	/* Station Info falgs Mask */
	uint32 stainfo_flags;
	/* Authentication Mode */
	unsigned int akm;
	/* Mode */
	hhs_mode_t mode;
	/* Radius Accouting Configuration */
	radius_acc_t radius;
	/* STA Idle Timeout */
	uint32 sta_idle_to;
	/* STA Session Timeout */
	uint32 sta_session_to;
	/* STA Speed Monitoring Timeout */
	uint32 sta_speed_to;
	/* STA Speed Monitoring Min Rate */
	uint32 sta_speed_min;
	/* Packet Filter Mask */
	uint32 packet_filter_mask;
	/* DSP Snoop */
	uint32 dhcp_option_mask;
	/* Ignore CPE */
	uint8  ignore_max_cpe;
	/* Ponint back to WKSP struct */
	struct hhs_wksp *hwksp;
	radius_header_t *request;
	uint8  status;
} hhs_ssid_t;

/* Home Hotspot Workspace */
typedef struct hhs_wksp {
	/* packet buffer for reading socket */
	uint8 packet[RADIUS_MAX_LEN];
	/* # of i/f (in/out) */
	int nssid;
	int nactive_sta_gre;
	int nactive_sta_bridge;
	int l2ogre_keepalive_state;
	/* Size of mac_list */
	struct maclist *mac_list;
	int mac_list_size;
	/* SSID struct Array */
	hhs_ssid_t *ssid[HHS_MAX_NUM_INTERFACES];
} hhs_wksp_t;

/* Supplicant cache */
#define hhs_hash(ea) \
((((unsigned char *) ea)[3] ^ ((unsigned char *) ea)[4] ^ ((unsigned char *) ea)[5]) & \
(MAX_SUPPLICANTS - 1))

bool hhs_getAddr(struct sockaddr_storage* hhsServer, char *hostBuf, size_t hostLen);
bool hhs_setAddr(struct sockaddr_storage* hhsServer, const char *address, const unsigned short port);

#endif
