/*
 * HND generic packet buffer common definitions.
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
 * $Id: hnd_lbuf_cmn.h 858413 2025-07-15 03:48:52Z $
 */

#ifndef _hnd_lbuf_cmn_h_
#define _hnd_lbuf_cmn_h_

/* cpp contortions to concatenate w/arg prescan */
#ifndef PAD
#define _PADLINE(line)   pad ## line
#define _XSTR(line)      _PADLINE(line)
#define PAD              _XSTR(__LINE__)
#endif  /* PAD */

/* Enough to fit a 1500 MTU plus overhead */
#ifndef MAXPKTDATABUFSZ
#define MAXPKTDATABUFSZ  1920
#endif

/* Generic flag information of lbuf
 * private flags - don't reference directly
 */
#define LBF_PRI          0x00000007  /**< priority (low 3 bits of flags) */
#define LBF_ALT_INTF     0x00000008  /**< internal: indicate on alternate interface */
#define LBF_MSGTRACE     0x00000020
#define LBF_CLONE        0x00000040
#define LBF_80211_PKT    0x00000080  /**< Clash ? */
#define LBF_DVMALLOC_PKT 0x00000100  /**< indicates DVMALLOC packet */
#define LBF_TXP_FRAG     0x00000200  /**< TX Post Frag */
#define LBF_PKT_EVENT    0x00000800  /**< for PROP_TXSTATUS */
#define LBF_CHAINED      0x00001000
#define LBF_RX_FRAG      0x00002000
#define LBF_METADATA     0x00004000
#define LBF_NORXCPL      0x00008000
#define LBF_RCH          0x00010000  /**< indicates packets RxCompletion is in Headroom (RCH) */
#define LBF_PKTFETCHED   0x00040000  /**< indicates pktfetched packet */
#define LBF_FRWD_PKT     0x00080000
#if defined(WL_MONITOR) || defined(BCM_PCAP)
#define LBF_MON_PKT      0x00100000
#endif
#define LBF_HEAPBUF      0x00200000
#define LBF_TXS_FRAG     0x00400000  /**< TX Status Frag */
#define LBF_CFP_PKT      0x00800000  /**< Cache Flow Processing capable packet */
#define LBF_BUF_ALLOC    0x01000000  /**< indicates packet has external buffer allocated */
#define LBF_HWA_PKT      0x02000000  /**< Packet owned by HWA */
#define LBF_HWA_3BPKT    0x04000000  /**< Packet is HWA 3b SWPKT */
#define LBF_MGMT_TX_PKT  0x08000000  /**< indicates mgmt tx packet */
#define LBF_HWA_HOSTREORDER 0x10000000 /**< indicates packet has AMPDU_SET_HOST_HASPKT */
#define LBF_HWA_PACKNWI  0x10000000  /**< Indicate lbuf is packing with N WI */
#define LBF_HWA_DDBM_PKT 0x40000000  /**< indicates packet is from DDBM */
#define LBF_RX_CORRUPTED 0x80000000  /**<  Corrupted RX pkt */
#define LBF_TX_CORRUPTED 0x80000000  /**<  Corrupted TX pkt */
#define LBF_TX_FRAG      (LBF_TXP_FRAG | LBF_TXS_FRAG)

/* Generic flag information of lfrag */
#define LB_FIFO0_INT     0x01
#define LB_FIFO1_INT     0x02
#define LB_HDR_CONVERTED 0x04
#define LB_TXS_PROCESSED 0x08 /**< Indicate lbuf is txs processed */
#define LB_TXS_HOLD      0x20 /**< Indicate Tx status in the middle of AMPDU */
#define LB_PCAP_PKTID    0x40 /**< PCAP host packet id associated with this lbuf */

#define FC_TLV_SIZE      8

/* Buf (pool) type defines - To extend more check hnd_pktpool.h for latest type */
#define PKTPOOL_TYPE_BASIC	0
#define PKTPOOL_TYPE_FRAG	1
#define PKTPOOL_TYPE_RXFRAG	2
#define PKTPOOL_TYPE_MGMT_TX	3
#define PKTPOOL_TYPE_MGMT_TX_DVM 4

enum lbuf_type {
	lbuf_basic	= PKTPOOL_TYPE_BASIC,
	lbuf_frag	= PKTPOOL_TYPE_FRAG,	/**< tx frag */
	lbuf_rxfrag	= PKTPOOL_TYPE_RXFRAG,
	lbuf_mgmt_tx	= PKTPOOL_TYPE_MGMT_TX,	/**< HWA mode: legacy mgmt pkt */
	lbuf_mgmt_tx_dvm = PKTPOOL_TYPE_MGMT_TX_DVM /**< DVMALLOC mgmt pkt */
};

#define MGMT_TX_DVM_MAX 512

/* For PairRxLfrag mode, hwa_pp_lbuf_fraginfo. prx_flags */
#define PRX_LBF_RPH_FULL 0x01  /**< Indicate all RPH fields are occupited */

#endif /* _hnd_lbuf_cmn_h_ */
