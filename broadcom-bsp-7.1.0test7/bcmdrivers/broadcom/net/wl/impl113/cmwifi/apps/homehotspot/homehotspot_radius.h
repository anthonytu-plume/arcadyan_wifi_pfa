/*
 * Home Hotspot Manager - Radius Support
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
 * $Id: homehotspot_radius.h 832801 2023-11-13 20:14:38Z $
 */

/* This file includes Radius support for Home Hotspot Manager */

typedef enum {
	RADIUS_ACC_START=1,
	RADIUS_ACC_STOP=2,
	RADIUS_ACC_UPDATE=3,
	RADIUS_ACC_ON=7,
	RADIUS_ACC_OFF=8,
} radius_acc_type_t;

typedef enum {
	RADIUS_ACC_TERM_USER_REQ=1,
	RADIUS_ACC_TERM_IDLE_TO=4,
	RADIUS_ACC_TERM_SESSION_TO=5,
	RADIUS_ACC_TERM_ADMIN_RESET=6,
	RADIUS_ACC_TERM_NAS_REBOOT=11,
} radius_acc_term_t;

#define NAS_PORTTYPE_WIRELESS_IEEE_80211 19

int hhs_radius_open(hhs_wksp_t *hwksp, hhs_ssid_t *ssid);
void hhs_radius_close(hhs_wksp_t *hwksp, hhs_ssid_t *ssid);
int hhs_wksp_open_radius(hhs_wksp_t *hwksp);
void hhs_wksp_close_radius(hhs_wksp_t *hwksp);
int hhs_radius_send_packet(hhs_ssid_t *ssid, radius_header_t *packet, int length);
void radius_dispatch(hhs_ssid_t *ssid, radius_header_t *response);
void radius_forward(int type, int term, hhs_ssid_t *ssid, hhs_sta_t *sta);
void hhs_wksp_select_radius(hhs_wksp_t *hwksp, fd_set *fdset, int *max_fd);
void hhs_wksp_dispatch_radius(hhs_wksp_t *hwksp, fd_set *fdset);
