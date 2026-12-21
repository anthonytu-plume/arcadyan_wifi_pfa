/*
 * bas_wlhal module internal interface.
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
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 */

#ifndef _bas_wlhal_h_
#define _bas_wlhal_h_

#include <typedefs.h>
#include <wlioctl_defs.h>
#include <wlioctl.h>
#ifndef BCM_DHDHDR
#include <wlc_types.h>
#endif
#include <osl.h>
#include <bas_wlhal_ioctl2fdt.h>

#define BAS_WLHAL_SOCKET_BUF_SIZE (512 * 1024u)
#define BAS_WLHAL_DHD_NETLINK         17u
#define BAS_WLHAL_NIC_NETLINK         1u
#define BAS_WLHAL_MAX_BSS_INFO     512u

typedef struct bas_wlhal {
	uint32_t unit;
	char intf[IFNAMSIZ];
	struct sock *fd;
	uint32_t notification_process_id;
	uint32_t group_id;
	wl_bss_info_t bss_info[BAS_WLHAL_MAX_BSS_INFO];
	spinlock_t bss_info_lock;
	uint32_t bss_write_index;
	uint32_t bss_count;
	uint32_t escan_result_version;
	void *pub;
} bas_wlhal_t;

void bas_wlhal_nl_create(unsigned netlink_id);
void bas_wlhal_nl_destroy(void);
bas_wlhal_t* bas_wlhal_attach(const char *intf, unsigned unit, void *dhd_pub);
void bas_wlhal_dettach(bas_wlhal_t *wlhal);
void bas_wlhal_event(bas_wlhal_t *wlhal, wl_event_msg_t *e, void *data);
void bas_wlhal_nlsocket_dump(uint8_t *dump_buf, unsigned nbytes);

#endif  /* _bas_wlhal_h_ */
