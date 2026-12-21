/*
 * bas_wlhal_ioctl module internal interface for DHD mode.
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
 */

#include <linux/spinlock.h>
#include <typedefs.h>
#include <osl.h>
#include <dngl_stats.h>
#include <hnd_pktq.h>
#include <dhd.h>
#include <bas_wlhal_dbg.h>

int
bas_wlhal_ioctl(void *context, char *wlan_iface, int cmd, uint8_t *buf,
    size_t len)
{
	int ifidx;
	int ret = 0;
	wl_ioctl_t ioc;
	dhd_pub_t *dhd = (dhd_pub_t *)context;

	ifidx = dhd_ifname2idx(dhd->info, wlan_iface);
	if (ifidx == DHD_BAD_IF) {
		BAS_WLHAL_ERROR(("\n %s bad ifidx\n", __FUNCTION__));
		return -ENODEV;
	} else {
		BAS_WLHAL_TRACE(("\n%s:%s:wl%d\n", __FUNCTION__, wlan_iface, ifidx));
	}

	bzero(&ioc, sizeof(ioc));
	ioc.cmd = cmd;
	ioc.buf = buf;
	ioc.len = len;
	ioc.set = 1;

	DHD_OS_WAKE_LOCK(dhd);
#ifdef BAS_WLHAL_STB
	DHD_PERIM_LOCK(dhd);
#else
	dhd_perim_lock(dhd);
#endif
	ret = dhd_wl_ioctl(dhd, ifidx, &ioc, ioc.buf, ioc.len);
#ifdef BAS_WLHAL_STB
	DHD_PERIM_UNLOCK(dhd);
#else
	dhd_perim_unlock(dhd);
#endif
	DHD_OS_WAKE_UNLOCK(dhd);
	return ret;
}
