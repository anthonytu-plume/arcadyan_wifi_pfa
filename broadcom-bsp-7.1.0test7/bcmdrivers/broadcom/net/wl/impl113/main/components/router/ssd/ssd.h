/*
 * SSD shared include file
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
 *
 * <<Broadcom-WL-IPTag/Proprietary>>
 *
 * $Id: ssd.h $
 */

#define NVRAM_SSD_ENABLE "ssd_enable"
#define NVRAM_SSD_SSID_TYPE "ssd_type"

#define BCM_EVENT_HEADER_LEN	(sizeof(bcm_event_t))
#define MAX_EVENT_BUFFER_LEN	1400
#define MAX_LINE_LEN			16

/* wait for security check */
#define INTERVAL_ASSOC_CONFIRM 5
#define DISCONNECT_EVENT(e) ((e == WLC_E_DISASSOC_IND) ||\
							(e == WLC_E_DEAUTH) ||\
							(e == WLC_E_DEAUTH_IND))
#ifndef IFNAMSIZ
#define IFNAMSIZ		16
#endif	/* IFNAMSIZ */

typedef enum {
	SSD_TYPE_DISABLE = 0,
	SSD_TYPE_PRIVATE = 1,
	SSD_TYPE_PUBLIC = 2
} ssd_type_t;

typedef struct ssd_maclist {
	struct ether_addr addr;
	time_t timestamp;		/* assoc timestamp */
	uint8  ifidx;			/* destination OS i/f index */
	uint8  bsscfgidx;		/* source bsscfg index */
	char   ssid[MAX_SSID_LEN + 1];
	uint8  security;		/* open, WEP or WPA/WPA2 */
	uint8  softblocked;		/* flag after adding to deny list on public interface */
	char   ifname[IFNAMSIZ];
	struct ssd_maclist *next;
} ssd_maclist_t;

#define SSD_DEBUG_ERROR		0x000001
#define SSD_DEBUG_WARNING	0x000002
#define SSD_DEBUG_INFO		0x000004

#define SSD_PRINT_ERROR(fmt, arg...) \
		do { if (ssd_msglevel & SSD_DEBUG_ERROR) \
			printf("SSD >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); } while (0)

#define SSD_PRINT_WARNING(fmt, arg...) \
		do { if (ssd_msglevel & SSD_DEBUG_WARNING) \
			printf("SSD >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); } while (0)

#define SSD_PRINT_INFO(fmt, arg...) \
		do { if (ssd_msglevel & SSD_DEBUG_INFO) \
			printf("SSD >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); } while (0)

/* enhancement for softblock clear/list */
#define SSD_OK				0
#define SSD_FAIL			-1

#define SSD_SOFTBLOCK_LIST_FILE		"/tmp/ssd_softblock_list.log"
#define SSD_SOFTBLOCK_LIST_FILE_TMP	"/tmp/ssd_softblock_list.log.tmp"

#define NVRAM_SSD_DEBUG_LEVEL		"ssd_msglevel"

/* cli to daemon socket */
#define SSD_DEFAULT_FD			-1
#define EAPD_WKSP_SSD_CLI_PORT		EAPD_WKSP_SSD_UDP_PORT + 65
#define SSD_DEFAULT_SERVER_HOST		"127.0.0.1"

typedef enum {
	SSD_CMD_SET_MSGLEVEL = 0,
	SSD_CMD_SOFTBLOCK_CLEAR = 1,
	SSD_CMD_SOFTBLOCK_LIST = 2
} ssd_cmd_id_t;

static int ssd_daemon_proc_cli_req(void);
