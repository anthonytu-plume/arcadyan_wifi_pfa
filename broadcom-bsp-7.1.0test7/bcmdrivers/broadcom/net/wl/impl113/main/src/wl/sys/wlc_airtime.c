/*
 * wlc_airtime.c
 *
 * Airtime fairness calculation utilities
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
 * $Id: wlc_airtime.c 876582 2026-07-27 18:52:43Z $
 *
 */

/**
 * @file
 * @brief
 * Airtime fairness feature was implemented is to address the issue of slower data transfers
 * throttling the higher speed ones. A transfer using a low phy rate physically takes a longer time
 * to transmit over the air. The present driver releases packets held in the AMPDU and NAR Tx
 * modules based on equal number of frames over the air causing the high throughput transfers to be
 * held up. This is magnified when using TCP as the round trip time on the high speed transfer goes
 * up significantly when there is a slow transfer going on at the same time. In order to address
 * this, the feature releases packets to meet a time target instead of a packet target over the air.
 */

/*
 * Include files.
 */
#include <wlc_cfg.h>
#include <osl.h>
#include <bcmutils.h>
#include <siutils.h>
#include <bcmwifi_channels.h>
#include <802.11.h>
#include <d11.h>
#include <wlioctl.h>
#include <wlc_bsscfg.h>
#include <wlc.h>
#include <wlc_rate.h>
#include <wlc_airtime.h>
#include <wlc_qoscfg.h>

#define AIRTIME_PLCP_DSSSLONG_US		192
#define AIRTIME_PLCP_CCKSHORT_US	96
#define AIRTIME_PLCP_OFDM_US		20
#define AIRTIME_PLCP_HTGF_US		24
#define AIRTIME_PLCP_HTMM_US		32
#define AIRTIME_PLCP_VHT_US		32

#define AIRTIME_SHORT_SLOT_TIME_US	9
#define AIRTIME_LONG_SLOT_TIME_US	20

#define AIRTIME_SIFS_TIME_US		16
#define AIRTIME_MIN_SYMBOL_TIME_US	4
#define AIRTIME_ACK_BYTES		14
#define AIRTIME_BA_BYTES		32
#define AIRTIME_CTS_BYTES		14
#define AIRTIME_RTS_BYTES		20

/* Raw payload time */
/* Return packet time + SIFS given rate */
static INLINE uint
airtime_payload_time_us(uint32 flg, uint rate_kbps, uint size_in_bytes)
{
	BCM_REFERENCE(flg);

	return ROUNDUP(((8 * 1000 * size_in_bytes)/rate_kbps), AIRTIME_MIN_SYMBOL_TIME_US);
}

/*
 * Exported functions, externally visible
 */

/*
 * Packet payload only time based on number of bytes in frame and rate.
 * Returns time is microseconds.
 */
BCMFASTPATH uint
wlc_airtime_payload_time_us_rate(uint32 flg, uint32 rate, uint size_in_bytes)
{
	return airtime_payload_time_us(flg,  rate, size_in_bytes);
}

/*
 * Calculate the number of bytes of 802.11 Protocol overhead,
 * assuming a 3 address header and QoS format. Includes security wrapper and FCS.
 */
uint BCMFASTPATH
wlc_airtime_dot11hdrsize(uint32 wsec)
{
	uint pktbytes = DOT11_MAC_HDR_LEN + DOT11_QOS_LEN + DOT11_FCS_LEN;

	/* Add extra space for crypto headers
	 */
	if (WSEC_AES_ENABLED(wsec)) {
			pktbytes += 16;
	} else if (WSEC_TKIP_ENABLED(wsec)) {
			pktbytes += 20;
	} else if (WSEC_WEP_ENABLED(wsec)) {
			pktbytes += 8;
	}

	return pktbytes;
}
