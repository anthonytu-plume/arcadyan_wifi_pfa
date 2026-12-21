/*
 * Monitor Mode routines.
 * This header file housing the define and function use by DHD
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
 * $Id: bcmwifi_monitor.h 878960 2026-09-14 18:42:53Z $
 */

#ifndef _BCMWIFI_MONITOR_H_
#define _BCMWIFI_MONITOR_H_

#include <monitor.h>
#include <bcmwifi_radiotap.h>
#include <d11.h>
#include <hndd11.h>

#define	MON_PKT_NON_AMSDU		1
#define	MON_PKT_AMSDU_FIRST		2
#define	MON_PKT_AMSDU_N_ONE		3
#define	MON_PKT_AMSDU_INTERMEDIATE	4
#define	MON_PKT_AMSDU_LAST		5
#define	MON_PKT_AMSDU_ERROR		6

#ifndef RXHDR_GET_AMSDU
#define RXHDR_GET_AMSDU(rxh)	((D11RXHDR_ACCESS_VAL(rxh, mrxs) & RXSS_AMSDU_MASK) != 0)
#endif /* RXHDR_GET_AMSDU */

#ifndef RXHDR_GET_AGG_TYPE
#define RXHDR_GET_AGG_TYPE(rxh) \
	((D11RXHDR_ACCESS_VAL(rxh, mrxs) & RXSS_AGGTYPE_MASK) >> RXSS_AGGTYPE_SHIFT)
#endif /* RXHDR_GET_AGG_TYPE */

#define HDRCONV_PAD 2

#ifndef RXHDR_GET_PAD_LEN
#define RXHDR_GET_PAD_LEN(rxh) \
	(((D11RXHDR_ACCESS_VAL(rxh, mrxs) & RXSS_PBPRES) != 0) ? HDRCONV_PAD : 0)
#endif /* RXHDR_GET_PAD_LEN */

typedef struct monitor_info monitor_info_t;

typedef struct rx_monitor_chain {
	uint            pkt_count;
	void            *pkthead;
	void            *pkttail;
} rx_monitor_chain_t;

struct monitor_info {
	ratespec_t		ampdu_rspec;	/* spec value for AMPDU sniffing */
	uint16			ampdu_counter;
	uint16			amsdu_len;
	uint8*			amsdu_pkt;
	int16			headroom;
	rx_monitor_chain_t	rxchain;
	uint32                  corerev;
#ifdef BCM_PCAP
	uint8*			tx_amsdu_pkt;
	uint16			tx_amsdu_len;
	bool			pcap;
	int8			rssi_rxcopy;
	int8			rssi_promsc;
	uint32			rspec_rxcopy;
	uint32			rspec_promsc;
#endif /* BCM_PCAP */
	wl_phyextract_t		phyextract;
};

#ifdef BCM_PCAP
/* Bit flags for RXCOPY packets from dongle */
#define PCAP_WL_PKTFLAG_FMPDU_IN_AMPDU	0x1
/* Bit flags for PCAP packets */
#define PCAP_PKTFLAG_LAST		0x01	/* Last MSDU trancated by maxlen operation */
#define PCAP_PKTFLAG_TRUNC		0x02	/* MSDU trancated by maxlen operation */
#define PCAP_PKTFLAG_FMPDU_IN_AMPDU	0x04	/* First MPDU in AMPDU */
#define PCAP_PKTFLAG_PROMISC		0x08	/* promiscuously received packet */
#define PCAP_PKTFLAG_RXCOPY		0x10	/* rxcopy packet */
#endif /* BCM_PCAP */

typedef struct monitor_pkt_ts {
	union {
		uint32	ts_low; /* time stamp low 32 bits */
		uint32	reserved; /* If timestamp not used */
	};
	union {
		uint32  ts_high; /* time stamp high 28 bits */
		union {
			uint32  ts_high_ext :28; /* time stamp high 28 bits */
			uint32  clk_id_ext :3; /* clock ID source  */
			uint32  phase :1; /* Phase bit */
			uint32	marker_ext;
		};
	};
} monitor_pkt_ts_t;

typedef struct monitor_pkt_info {
#ifdef BCM_PCAP
	uint32	flags;
#endif /* BCM_PCAP */
	/* timestamp */
	monitor_pkt_ts_t ts;
} monitor_pkt_info_t;

/* EHT/UHR U-SIG PPDU sub-type, for use with EHT_EXTRACT_FROM_PLCP()/
 * EHT_PACK_RTAP_FROM_PLCP() below. Per the WFA reference dissector
 * (dissect_radiotap_u_sig() in packet-ieee80211-radiotap.c), the U-SIG
 * "common" word (PHY version/BW/UL-DL/BSS-color/TXOP, extracted by the
 * VER/BW/UL_DL/BSS_COLOR/TXOP fields below) and the raw B26-B45 passthrough
 * (the B26B45 field) are bit-identical across SU/MU/TB/ELR PPDU -- the
 * dissector applies the common bitmask before it has even determined the
 * PPDU sub-type. So the fields extracted here do not currently vary by
 * ppdu_type; the parameter exists so callers state the sub-type explicitly
 * rather than hardcoding SU, and so a future divergent field can be added
 * without touching call sites.
 */
#define EHT_USIG_PPDU_TYPE_SU	0
#define EHT_USIG_PPDU_TYPE_MU	1
#define EHT_USIG_PPDU_TYPE_TB	2

#define EHT_EXTRACT_FROM_PLCP(plcp, ppdu_type, field)					\
		(getbits(plcp, D11_PHY_HDR_LEN,						\
			EHT_USIG ## _PPDU_ ## field ## _IDX,				\
			EHT_USIG ## _PPDU_ ## field ## _FSZ))
#define EHT_PACK_RTAP_FROM_PLCP(plcp, ppdu_type, field)					\
		(EHT_EXTRACT_FROM_PLCP(plcp, ppdu_type, field) <<			\
			EHT_RADIOTAP_ ## field ## _SHIFT)

extern uint16 bcmwifi_monitor_create(monitor_info_t**);
extern uint16 bcmwifi_monitor(monitor_info_t* info,
	monitor_pkt_info_t* pkt_info, void *pdata, uint16 len,
	void* pout, int16* offset, uint16 *pkt_type, uint8 dma_flags,
	void  *phyextract, d11rxhdr_t *rxhdr, uint16 maxlen);
extern int pcap_handle_multi_rx_promisc(monitor_info_t* info, uint8 type, void *pcap_pkt,
	wl_phyextract_t *phy_extract, d11rxhdr_t *rxhdr, int16 *offset, uint16 len, uint16 maxlen);

extern uint32 wlc_he_sig_a1_from_plcp(uint8 *plcp);
extern uint32 wlc_he_sig_a2_from_plcp(uint8 *plcp);

#endif /* _BCMWIFI_MONITOR_H_ */
