/*
 * PCIEDEV device API
 * pciedev is the bus device for pcie full dongle
 * Core bus operations are as below
 * 1. interrupt mechanism
 * 2. circular buffer
 * 3. message buffer protocol
 * 4. DMA handling
 * pciedev.h exposes pciedev functions required outside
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
 * $Id: pciedev.h 877811 2026-08-23 21:37:16Z $
 */

#ifndef	_pciedev_h_
#define	_pciedev_h_

#include <typedefs.h>
#include <osl.h>
#include <bcmpcie.h>

/*
 * Latency Tolerance Reporting (LTR) time tolerance
 */
#define LTR_LATENCY_60US		60	/* unit in usec */
#define LTR_LATENCY_100US		100	/* unit in usec */
#define LTR_LATENCY_140US		140	/* unit in usec */
#define LTR_LATENCY_150US		150	/* unit in usec */
#define LTR_LATENCY_200US		200	/* unit in usec */
#define LTR_LATENCY_300US		300	/* unit in usec */
#define LTR_LATENCY_3MS			3	/* unit in msec */

/* Unit of latency stored in LTR registers
 * 2 => latency in microseconds
 * 4 => latency in milliseconds
 */
#define LTR_SCALE_US			2
#define LTR_SCALE_MS			4

/* Chip operations */
struct dngl_bus *pciedev_attach(void *drv, uint vendor, uint device, osl_t *osh,
	volatile void *regs, enum bustype_e bustype);

/* Exported APIs/Macros */
struct dngl_bus* pciedev_get_handle(void);
void *pciedev_dngl(struct dngl_bus *pciedev);
uint32 pcie_h2ddma_tx_get_burstlen(struct dngl_bus *pciedev);
uint32 pcie_h2ddma_rx_get_burstlen(struct dngl_bus *pciedev);

typedef enum bcmpcie_ipc_path {
	BCMPCIE_IPC_PATH_CONTROL  = 0, /* Control  path transactions */
	BCMPCIE_IPC_PATH_RECEIVE  = 1, /* Receive  path transactions */
	BCMPCIE_IPC_PATH_TRANSMIT = 2, /* Transmit path transactions */
	BCMPCIE_IPC_PATH_MAX      = 3
} bcmpcie_ipc_path_t;

typedef enum bcmpcie_ipc_trans {
	BCMPCIE_IPC_TRANS_REQUEST  = 0,  /* H2D request  ring's transaction id */
	BCMPCIE_IPC_TRANS_RESPONSE = 1, /* D2H response ring's transaction id */
	BCMPCIE_IPC_TRANS_ROLLBACK = 2, /* TxPost flowring requests rollbacks */
	BCMPCIE_IPC_TRANS_MAX = 3
} bcmpcie_ipc_trans_t;

/** PCIE IPC Host PacketId Audit */
/**
 * Audit pktid received from host.
 *
 * HOST_PKTID_AUDIT is not defined within the PCIE IPC specification. IPC does
 * not enforce a semantics on the values used in a closed transaction's
 * "request_id" exchanged between a request and a response. Host side driver is
 * permitted to use any mapping of a transaction id. The transaction Id may be
 * global scoped or per control|rx|tx paths. The transaction Id need not be a
 * value between [0..N] and could be a pointer to a packet or a disjoint map.
 * Dongle firmware carries a 32bit transaction Id opaquely from a request to
 * a response. Often, it may be required to debug transaction id corruptions.
 *
 * Disclaimers:
 *
 * Dongle Host Driver built with DHD_PCIE_PKTID, typically derive a request_id
 * using a packet pointer to a PKTID Mapper, with a PKTID passed as request_id.
 * PKTID values would be in a range [1..MAX_PKTID_ITEMS). Packets used for all
 * transactions (control, receive and transmit), share a single PKTID mapper.
 * PCIE IPC does not govern nor provides an ability for DHD to convey the PKTID
 * allocation policy. Hence the following need to be explicitly matched:
 *     BCMPCIE_IPC_HPA_PKTID_TOTAL must match dhd_msgbuf.c MAX_PKTID_ITEMS
 * PktId stored in PCIE IPC Common message header is assumed to be in LENDIAN.
 *
 * As new forms of host side transaction id formats are introduced, HPA support
 * for these forms would need to be designed in.
 *     E.g. DoR support for FPM/BPM/SKB/FKB/CPUTX.
 *
 * HPA may be moved into a top level library. Currently in pcie bus layer.
 */

#define BCMPCIE_IPC_HPA_DHD_PCIE_PKTID      /* DHD built with DHD_PCIE_PKTID */
#define DHD_MSGBUF_MAX_PKTID_ITEMS          ((36 * 1024) - 1) /* dhd_msgbuf.c */

#define BCMPCIE_IPC_HPA_PKTID_TOTAL         (DHD_MSGBUF_MAX_PKTID_ITEMS)

#define BCMPCIE_IPC_HPA_MWBMAP_ITEMS        (8 * 1024) /* power of 2 */
#define BCMPCIE_IPC_HPA_MWBMAP_INDEX(pktid) ((pktid) >> 13)     /* 8K */
#define BCMPCIE_IPC_HPA_MWBMAP_BITIX(pktid) ((pktid) & 0x1fff)  /* 0 .. 8K-1 */

#define BCMPCIE_IPC_HPA_MWBMAP_TOTAL \
	(ROUNDUP(BCMPCIE_IPC_HPA_PKTID_TOTAL, BCMPCIE_IPC_HPA_MWBMAP_ITEMS) \
		/ BCMPCIE_IPC_HPA_MWBMAP_ITEMS)

#define BCMPCIE_IPC_HPA_PKTID_ERR_LOG       /* Enable history logging */
#define BCMPCIE_IPC_HPA_PKTID_ERR_MAX       (16)

#if defined(BCMPCIE_IPC_HPA_PKTID_ERR_LOG)
#define BCMPCIE_IPC_HPA_PKTID_ERR(hpa, pktid) \
	(hpa)->log[(hpa)->errors++ % BCMPCIE_IPC_HPA_PKTID_ERR_MAX] = pktid;
#else
#define BCMPCIE_IPC_HPA_PKTID_ERR(hpa, host_pktid)  (hpa)->errors++
#endif

#if defined(BCMPCIE_IPC_HPA)

#if !defined(BCMPCIE_IPC_HPA_DHD_PCIE_PKTID)
#error "HPA supported only for DHD compiled with DHD_PCIE_PKTID (BuPC STA)"
#endif

typedef struct bcmpcie_ipc_hpa_stats {
	uint32 test[BCMPCIE_IPC_TRANS_MAX]; /* Request, Response, Rollback */
	uint32 fail[BCMPCIE_IPC_TRANS_MAX]; /* Request, Response, Rollback */
} bcmpcie_ipc_hpa_stats_t;

typedef struct bcmpcie_ipc_hpa {
	struct bcm_mwbmap *mwbmap[BCMPCIE_IPC_HPA_MWBMAP_TOTAL];
	/* Host Pktid Audit statistics [ctrl,rx,tx] */
	uint32 errors;
	bcmpcie_ipc_hpa_stats_t stats[BCMPCIE_IPC_PATH_MAX];
#ifdef BCMPCIE_IPC_HPA_PKTID_ERR_LOG
	uint32 log[BCMPCIE_IPC_HPA_PKTID_ERR_MAX];
#endif /* BCMPCIE_IPC_HPA_PKTID_ERR_LOG */
} bcmpcie_ipc_hpa_t;

#define BCMPCIE_IPC_HPA_NULL			    ((bcmpcie_ipc_hpa_t *)NULL)

/** Host PktId Audit implementation in pciedev bus layer (covers HWA) */
bcmpcie_ipc_hpa_t *bcmpcie_ipc_hpa_init(osl_t *osh);
void bcmpcie_ipc_hpa_dump(bcmpcie_ipc_hpa_t *hpa);
void bcmpcie_ipc_hpa_trap(bcmpcie_ipc_hpa_t *hpa, uint32 pktid,
	const bcmpcie_ipc_path_t hpa_path, const bcmpcie_ipc_trans_t hpa_trans);
void bcmpcie_ipc_hpa_test(struct dngl_bus *pciedev, uint32 pktid,
	const bcmpcie_ipc_path_t hpa_path, const bcmpcie_ipc_trans_t hpa_trans);
#endif   /* BCMPCIE_IPC_HPA */

#if defined(BCMPCIE_IPC_HPA)

#define PCIEDEV_TO_HPA(pciedev)     ((bcmpcie_ipc_hpa_t *)((pciedev)->hpa_hndl))

#define BCMPCIE_IPC_HPA_INIT(osh)           bcmpcie_ipc_hpa_init(osh)

#define BCMPCIE_IPC_HPA_DUMP(pciedev) \
	bcmpcie_ipc_hpa_dump(PCIEDEV_TO_HPA(pciedev))

#define BCMPCIE_IPC_HPA_TRAP(pciedev, pktid, hpa_path, hpa_trans) \
	bcmpcie_ipc_hpa_trap(PCIEDEV_TO_HPA(pciedev), pktid, hpa_path, hpa_trans)

#define BCMPCIE_IPC_HPA_TEST(pciedev, pktid, hpa_path, hpa_trans) \
	bcmpcie_ipc_hpa_test(pciedev, pktid, hpa_path, hpa_trans)

#else  /* ! BCMPCIE_IPC_HPA */
#define BCMPCIE_IPC_HPA_INIT(b)             ((void *)NULL)
#define BCMPCIE_IPC_HPA_DUMP(b)             do { /* no-op */ } while (0)
#define BCMPCIE_IPC_HPA_TRAP(b, i, p, t)    do { /* no-op */ } while (0)
#define BCMPCIE_IPC_HPA_TEST(b, i, p, d)    do { /* no-op */ } while (0)
#endif /* ! BCMPCIE_IPC_HPA */

#ifdef PCIE_D2H_DOORBELL_RINGER
void pciedev_d2h_txcpl_doorbell_toggle(struct dngl_bus *pciedev);
void pciedev_d2h_rxcpl_doorbell_toggle(struct dngl_bus *pciedev);
#define PCIEDEV_D2H_TXCPL_DOORBELL_TOGGLE(pciedev)	pciedev_d2h_txcpl_doorbell_toggle(pciedev)
#else
#define PCIEDEV_D2H_TXCPL_DOORBELL_TOGGLE(pciedev)	do { /* no-op */ } while (0)
#endif

/* Flow ring state exchanged between pciedev and HWA after the fetch complete */
typedef enum flow_ring_state
{
	FLOW_RING_STATE_ACTIVE		= 0,
	FLOW_RING_STATE_SUPPRESS_PEND	= 1,
	FLOW_RING_STATE_FLUSH_PEND	= 2
} flow_ring_stae_t;

#ifdef BCMMLO
int pciedev_mlo_d2h_inform(struct dngl_bus *pciedev, uint8 state);
#endif /* BCMMLO */
#if defined(CPUDBG_XFER)
void pciedev_cpudbg_xfer_d2h_wridx(struct dngl_bus *pciedev);
#endif /* CPUDBG_XFER */

#define FLRING_DUMP(pciedev, flow_ring) \
	printf("%s: ID %d:%d<%d>  WR %d Wr qd %d  WRp %d  wrp qd %d RD %d "\
		"fetch %d fetch pend (%d,%d,%d)\n "\
		"spp pend %d inflight %d  V pkts %d  FL pkts %d sup %d status %x\n", \
		__FUNCTION__, flow_ring->cmn.ringid, flow_ring->scb_flowid, \
		MSGBUF_TID(flow_ring), MSGBUF_WR(flow_ring), \
		MSGBUF_QD(flow_ring), MSGBUF_WR_IDX_PEEKED(flow_ring), \
		MSGBUF_WR_QD_PEEKED(flow_ring), MSGBUF_RD(flow_ring), \
		flow_ring->cmn.fetch_ptr, MSGBUF_V2R_SCHED(flow_ring), \
		MSGBUF_V2R_UNSCHED(flow_ring), MSGBUF_V2R_SUPPRESS(flow_ring), \
		MSGBUF_SPP_PKTS(flow_ring), flow_ring->pktinflight, MSGBUF_V_PKTS(flow_ring), \
		MSGBUF_FLRNG_PKTS(flow_ring), FLOW_RING_SUP_PEND_ISSET(flow_ring), \
		flow_ring->status);

#if defined(BCM_BUZZZ) && defined(BCM_BUZZZ_STREAMING_BUILD)
/* D2H mem2mem transfer of buzzz logs to host */
extern int pciedev_buzzz_d2h_copy(uint32 buf_idx,
	uint32 daddr32, uint64 haddr_u64, uint16 len, uint16 index, uint32 offset);
extern int pciedev_buzzz_d2h_done(uint32 buf_idx);
#endif /* BCM_BUZZZ && BCM_BUZZZ_STREAMING_BUILD */

#if defined(HNDUCLS)
extern uint32 pciedev_ucls_doorbell_addr(void *pciedev);
#endif /* HNDUCLS */

#if defined(HMO_EVENT_DOORBELL) || defined(BCM_WCM)
extern uint32 pciedev_doorbell_addr(void *pciedev);
#endif /* BCM_HMO_EVENT */

#ifdef BCM_PCAP
uint32 wlc_pcap_log_clr_pktid(void *wlc_hdl, uint32 pkt_hdl);
#endif /* BCM_PCAP */
void
pciedev_bme_xfer(struct dngl_bus *pciedev, int bme_key, uint64 src64,
	uint64 dst64, uint16 len);
#endif	/* _pciedev_h_ */
