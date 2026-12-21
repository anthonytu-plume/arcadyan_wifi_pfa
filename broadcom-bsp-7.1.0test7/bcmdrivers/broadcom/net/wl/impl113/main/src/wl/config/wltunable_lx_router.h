/*
 * Broadcom 802.11 Networking Device Driver Configuration file
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: wltunable_lx_router.h 878532 2026-09-04 05:02:52Z $
 *
 * wl driver tunables
 */

#ifndef D11CONF
#define D11CONF		0x0
#define D11CONF2	0x0
#define D11CONF3	0x0
#define D11CONF4	0x0
#if defined(CMWIFI)
#if defined(CM3390)
#define D11CONF5	0x00000440	/* D11 Core Rev > 127,
					 * 134(6726), 138(6711)
					 */
#else /* !CM3390 */
#define D11CONF5	0x00000400	/* D11 Core Rev > 127,
					 * 138(6711)
					 */
#endif /* CM3390 */
#else  /* !CMWIFI */
#define D11CONF5	0x1980e440	/* D11 Core Revs
					 * 134(6726B0), 138(6711)
					 * 141(6718), 142(6719bw40), 143(6719bw160)
					 * 151(6719C0/6721C0 bw40),
					 * 152(6719C0/6712C0 bw160),
					 * 155(6712bw40), 156(6712bw160)
					 */
#endif  /* CMWIFI */
#endif  /* D11CONF */

#define ACCONF		0x0
#define ACCONF2		0x0
#if defined(CMWIFI)
#if defined(CM3390)
#define ACCONF5		0x00000220	/* AC-Phy Rev > 127,
					   133(6726B0), 137(6711)
					 */
#else /* !CM3390 */
#define ACCONF5		0x00000200	/* AC-Phy Rev > 127,
					   137(6711)
					 */
#endif /* CM3390 */
#else /* !CMWIFI */
#define ACCONF5		0x0000CA20	/* AC-Phy Rev > 127,
					 * 133(6726B0),
					 * 137(6711), 139(6718)
					 * 142(6719bw40), 143(6719bw160)
					 */
#endif /* CMWIFI */

#define NRXBUFPOST	56	/* # rx buffers posted */
#define RXBND		64	/* max # rx frames to process */

#define NTXD_AC3X3		512	/* TX descriptor ring */
#define NRXD_AC3X3		512	/* RX descriptor ring */
#define NTXD_LARGE_AC3X3	2048	/* TX descriptor ring */
#define NRXD_LARGE_AC3X3	2048	/* RX descriptor ring */
#define NRXBUFPOST_AC3X3	500	/* # rx buffers posted */
#define NTXD_VIP_FIFO		4096	/* VIP TX descriptor ring */
#define RXBND_AC3X3		64	/* max # rx frames to process */
#define NRXBUFPOST_CLASSIFIED_FIFO	16 /* rxpost for classified fifo */
#define NRXD_CLASSIFIED_FIFO		64 /* rxd for classified fifo */
#define BCMRX_PCN_PKTPOOL_LEN		64 /* max pcn pktpool length */

#define TXMR			2	/* number of outstanding reads */
#define TXPREFTHRESH		8	/* prefetch threshold */
#define TXPREFCTL		16	/* max descr allowed in prefetch request */
#define TXBURSTLEN		256	/* burst length for dma reads */

#define RXPREFTHRESH		1	/* prefetch threshold */
#define RXPREFCTL		8	/* max descr allowed in prefetch request */
#define RXBURSTLEN		256	/* burst length for dma writes */

#define MRRS			512	/* Max read request size */

/* AC2 settings */
#define TXMR_AC2		12	/* number of outstanding reads */
#define TXPREFTHRESH_AC2	8	/* prefetch threshold */
#define TXPREFCTL_AC2		16	/* max descr allowed in prefetch request */
#define TXBURSTLEN_AC2		1024	/* burst length for dma reads */
#define RXPREFTHRESH_AC2	8	/* prefetch threshold */
#define RXPREFCTL_AC2		16	/* max descr allowed in prefetch request */
#define RXBURSTLEN_AC2		128	/* burst length for dma writes */
#define MRRS_AC2		1024	/* Max read request size */
/* AC2 settings */

#if defined(CM3390)
#define AMPDU_PKTQ_LEN		32768
#elif defined(BCM_WKB) || defined(WL_SPC)
#define AMPDU_PKTQ_LEN		1024
#else /* ! (BCM_WKB || WL_SPC) */
#define AMPDU_PKTQ_LEN		8192
#endif /* CM3390 */

#define WLRXEXTHDROOM -1        /* to reserve extra headroom in DMA Rx buffer */

#define TX_STATUS_MACTXS_RING_DEPTH	1024	/* TxStatus Ring depth */
#define PHYRX_STATUS_RING_DEPTH		2048	/* PhyRx Status Ring depth */

/* D11 Core Rev > 133 11BE Tunables */
#define NTXD_LARGE_BE		2048	/* TX descriptor ring */
#define NRXD_LARGE_BE		2048	/* RX descriptor ring */
#define NRXBUFPOST_BE		1024	/* # rx buffers posted for 11BE chips */

/* D11 Core Rev >= 141 11BN Tunables */
#define NRXD_LARGE_BN		4096	/* RX descriptor ring */
#define NRXBUFPOST_BN		2048	/* # rx buffers posted for 11BN chips */

/* MSGBUF tunables */
#define MAX_HOST_RXBUFS		16384	/* MAX Host buffers a WLAN device can hold in
					 * RxFIFOs, AMPDU RxReordering, SPC and RxPost rings
					 */
