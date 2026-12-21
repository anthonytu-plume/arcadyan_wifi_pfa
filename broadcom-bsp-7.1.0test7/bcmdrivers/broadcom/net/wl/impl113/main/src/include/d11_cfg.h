/**
 * Common header file shared between bus layer and wl layer
 * As of today, splitrx related and cached flow processing related headers are shared here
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
 * $Id: d11_cfg.h 879503 2026-09-24 02:40:35Z $
 */

/*
 * Explains different splitrx modes, macros for classify, conversion.
 * splitrx twiki: http://hwnbu-twiki.broadcom.com/bin/view/Mwgroup/SplitRXModes
 * header conversion twiki: http://hwnbu-twiki.broadcom.com/bin/view/Mwgroup/Dot11MacHdrConversion
 */

#ifndef _d11_cfg_h_
#define _d11_cfg_h_
#include <wlconf.h>
#ifdef BCMPCIEDEV_ENABLED
#include <bcmpcie.h>
#endif

#define	RXMODE1	1	/* descriptor split */
#define	RXMODE2	2	/* descriptor split + classification */
#define	RXMODE3	3	/* fifo split + classification */
#define	RXMODE4	4	/* fifo split + classification + hdr conversion */
#define	RXMODE5	5	/* fifo 0 data packets + fifo2 classified packets */

#ifdef BCMSPLITRX
#if !defined(DONGLEBUILD)
	#define BCMSPLITRX_ENAB(wlc)	wlc_splitrx_enabled(wlc)
	#define BCMSPLITRX_MODE(wlc)	wlc_splitrx_mode(wlc)
#elif defined(BCMSPLITRX_DISABLED)
	#define BCMSPLITRX_ENAB(wlc)	(0)
	#define BCMSPLITRX_MODE(wlc)	(0)
#else
	#define BCMSPLITRX_ENAB(wlc)	(1)
	#define BCMSPLITRX_MODE(wlc)	(SPLIT_RXMODE)
#endif
#else /* ! BCMSPLITRX */
	#define BCMSPLITRX_ENAB(wlc)	(0)
	#define BCMSPLITRX_MODE(wlc)	(0)
#endif /* ! BCMSPLITRX */

#define SPLIT_RXMODE1(wlc)	((BCMSPLITRX_MODE(wlc) == RXMODE1))
#define SPLIT_RXMODE2(wlc)	((BCMSPLITRX_MODE(wlc) == RXMODE2))
#define SPLIT_RXMODE3(wlc)	((BCMSPLITRX_MODE(wlc) == RXMODE3))
#define SPLIT_RXMODE4(wlc)	((BCMSPLITRX_MODE(wlc) == RXMODE4))

#define PKT_CLASSIFY(wlc)	(SPLIT_RXMODE2(wlc) || SPLIT_RXMODE3(wlc) || SPLIT_RXMODE4(wlc))
#define RXFIFO_SPLIT(wlc)	(SPLIT_RXMODE3(wlc) || SPLIT_RXMODE4(wlc))
#define HDR_CONV(wlc)		(SPLIT_RXMODE4(wlc))

#define HW_HDR_CONV_PAD		2
#define HDRCONV_PAD		HW_HDR_CONV_PAD

#define SPLITRX_DYN_MODE3(wlc, p)	(RXFIFO_SPLIT(wlc) && !PKTISHDRCONVTD(wlc->osh, p))
#define SPLITRX_DYN_MODE4(wlc, p)	(PKTISHDRCONVTD(wlc->osh, p))

#ifndef BCMRX_PCN
#define PKT_CLASSIFY_EN(wlc, x)		((PKT_CLASSIFY(wlc)) && (PKT_CLASSIFY_FIFO == (x)))
#else
#define PKT_CLASSIFY_EN(wlc, x)		((BCMRX_PCN_ENAB(wlc->pub)) && (PKT_CLASSIFY_FIFO == (x)))
#endif /* BCMRX_PCN */

/**
 *  CFP opens up a direct path between wl and bus layers.
 *  It skips regular dongle/rte layers.
 *  Inorder to achieve that below macros and functions
 *  are externed to be accessible by both layers
 */
#define SCB_ALL_FLOWS                   (-1)
/**
 * Max SCB Flows = 1 per STA + SCB INTERNAL[1 BCMC per bsscfg + 1 HWRS + 1 OLPC]
 * HWRS and OLPC are internal SCBs and allocated per radio band, adding 6 for triband radio
 * Since flowid=0 is reserved, we add 1 more to SCB_MAX_FLOWS
 *
 * See wl_pktfwd.h where SCB flowids in the [0 .. MAXSCB) range are used. A
 * SCB flowid of N is essentially a pktlist::dest value of N-1, with a dest=0
 * being a valid value.
 *
 * Following are used in wlc_cfp.c, to carve out two flowid allocators service
 * SCB flowids in the ranges [1 .. MAXSCB] and [MAXSCB+1 .. SCB_MAX_FLOWS -1]
 */
#define SCB_FLOWID_RSVD_TOTAL 		(1)
#define SCB_USER_FLOWID_TOTAL		(MAXSCB)
#define	CFP_FLOWID_SCB_TOTAL		SCB_USER_FLOWID_TOTAL /* dupliate till we fix wl_pktfd.c */
/* 6 additional internal SCBs for primary BSS and triband radio */
#define SCB_INT_FLOWID_TOTAL		(WLC_MAXBSSCFG + 6)

#define SCB_USER_FLOWID_STARTID		(1)
#define SCB_INT_FLOWID_STARTID		(MAXSCB + 1)

/* enumeration for msgbuf_flowring iftype_ap */
enum flowring_type {
    FLOWRING_TYPE_STA,
    FLOWRING_TYPE_AP,
    FLOWRING_TYPE_RSB,
    FLOWRING_TYPE_WDS,
    FLOWRING_TYPE_COUNT			/* Keep it as the last enumeration */
};

#ifdef WDS_FREXP
#define FLOWRING_HAS_4ADDR(flow_type) \
	((flow_type) == FLOWRING_TYPE_WDS || (flow_type) == FLOWRING_TYPE_RSB)
#else
#define FLOWRING_HAS_4ADDR(flow_type) ((flow_type) == FLOWRING_TYPE_WDS)
#endif /* WDS_FREXP */

#ifdef WDS_FREXP
#define WDS_RSB_MAX_FLOWS		64
#else
#define WDS_RSB_MAX_FLOWS		0
#endif /* WDS_FREXP */

#define SCB_MAX_LOCAL_FLOWS(_maxscb) (SCB_FLOWID_RSVD_TOTAL + (_maxscb) + SCB_INT_FLOWID_TOTAL)
#define SCB_MAX_FLOWS(_maxscb) \
	(SCB_FLOWID_RSVD_TOTAL + (_maxscb) + SCB_INT_FLOWID_TOTAL + WDS_RSB_MAX_FLOWS)
#define RSB_FLOWID_STARTID(_wlc) (SCB_MAX_FLOWS(_wlc->maxscb) - WDS_RSB_MAX_FLOWS)

#define SCB_FLOWID_INVALID		(SCB_MAX_FLOWS(SCB_USER_FLOWID_TOTAL))
#define SCB_FLOWID_RESERVED		(0)
#define SCB_FLOWID_VALID(id, _max_flows)	(((uint16)(id) != SCB_FLOWID_INVALID) && \
					((uint16)(id) != SCB_FLOWID_RESERVED) && \
					((uint16)(id) < (_max_flows)))
/** Debug Asserts */
#define ASSERT_SCB_FLOWID(id, max_flows)	ASSERT(SCB_FLOWID_VALID(id, (max_flows)))
#define ASSERT_SCB_PRIO(prio)		ASSERT(prio < NUMPRIO)

/* Host Flow ringid max values */
#if defined(BCMPCIEDEV_ENABLED) || defined(WL_MSGBUF)
#if defined(BCMPCIEDEV_ENABLED)
uint16 pciedev_get_max_tx_flows(void);
#define BCMPCIE_GET_MAX_TX_FLOWS	pciedev_get_max_tx_flows()
#else /* WL_MSGBUF */
uint16 wl_msgbuf_get_max_tx_flows(void);
#define BCMPCIE_GET_MAX_TX_FLOWS	wl_msgbuf_get_max_tx_flows()
#endif /* WL_MSGBUF */
#define SCB_HOST_RINGID_MAX		(BCMPCIE_GET_MAX_TX_FLOWS + BCMPCIE_H2D_COMMON_MSGRINGS)
#define SCB_HOST_RINGID_INVALID		SCB_HOST_RINGID_MAX
#define SCB_HOST_RINGID_VALID(id) \
	(((uint16)(id) < SCB_HOST_RINGID_MAX) && ((uint16)(id) >= BCMPCIE_H2D_COMMON_MSGRINGS))
#define ASSERT_SCB_HOST_RINGID(id)	ASSERT(SCB_HOST_RINGID_VALID(id))
#endif /* BCMPCIEDEV_ENABLED || WL_MSGBUF */

#ifdef WLCFP
/** Fetch wireless tx packet exptime. */
/** Check if CFP enabled for given ID. Fetch wireless tx packet exptime. */
struct wlc_info;
#if defined(DONGLEBUILD)
extern bool wlc_cfp_tx_enabled(int cfp_unit, uint16 cfp_flowid,	uint8 prio, uint32* cfp_exptime);
#else  /* ! DONGLEBUILD */
extern bool wlc_cfp_tx_enabled(int cfp_unit, uint16 cfp_flowid, uint8 prio);
#endif /* ! DONGLEBUILD */

/** Prepare a CFP capable packet by setting up its PKTTAG */
extern void wlc_cfp_pkt_prepare(int cfp_unit, uint16 cfp_flowid, uint8 pkt_prio,
	void *pkt, uint32 cfp_exptime);

/** Entry point of Wireless CFP capable transmit fast path */
extern void wlc_cfp_tx_sendup(int cfp_unit, uint16 cfp_flowid, uint8 pkt_prio,
	void *pktlist_head, void *pktlist_tail, uint16 pkt_count);

#endif /* WLCFP */

#if defined(WLTAF) && defined(WLBTS)
#error WLTAF and WLBTS cannot be defined at the same time
#endif /* defined(WLTAF) && defined(WLBTS) */

#ifdef WLSQS
typedef uint16 (*pkt_pull_cb_t)(void *arg, uint16 ringid, uint16 request_cnt,
	uint8 sqs_client, bool enq_head);
extern void wlc_sqs_pull_packets_register(void* ctx, pkt_pull_cb_t cb, void* arg);
typedef bool (*flow_ring_status_cb_t)(void *arg, uint16 ringid);
extern void wlc_sqs_flowring_status_register(void* ctx, flow_ring_status_cb_t cb, void* arg);
extern void wlc_sqs_pciedev_register(void* ctx, void* arg);
extern void wlc_sqs_v2r_dequeue(void* ctx, uint16 flowid, uint8 prio,
	uint16 pkt_count, uint8 sqs_client, bool taf_release);
extern void wlc_sqs_vpkts_enqueue(void* ctx, uint16 flowid, uint8 prio, uint16 v_pkts);
extern void wlc_sqs_bq_trim(void* ctx, uint16 flowid, uint8 prio, uint16 count);
extern void wlc_sqs_vpkts_delete(void* ctx, uint16 flowid, uint8 prio, uint16 v_pkts);
extern void wlc_sqs_vpkts_rewind(void* ctx, uint16 flowid, uint8 prio, uint16 count);
extern void wlc_sqs_taf_txeval_trigger(void* ctx);
extern void wlc_sqs_bts_txeval_trigger(void *ctx);
#ifdef WLTAF
extern void wlc_sqs_eops_response(void* ctx, bool taf_reset);
extern void wlc_sqs_client_eops_response(void* ctx, uint8 sqs_client, bool taf_reset);
#endif /* WLTAF */
extern uint16 pciedev_flow_ring_data_cancel(void* ctx, uint16 ringid,
	bool relinquish, uint32 rewind_cnt);
extern uint16 pciedev_d2h_req_len(void* ctx);
extern void pciedev_txpost_sendup_block(void* ctx, bool block);
extern void pciedev_flow_ring_update_rdptr(void* ctx, uint32 ringid, uint16 pkt_cnt);
void pciedev_lfrag_suppress_to_host(void* ctx, uint16 flowid, void* lfrag);
extern bool pciedev_txpost_sendup_is_blocked(void* ctx);
extern void wlc_sqs_flow_empty(void *ctx, uint16 flowid, uint8 prio);
#endif /* WLSQS */

#ifdef BCM_SBFTBL
extern void wlc_sbf_pciedev_set_capability(void* ctx, bool dhd_sbfv2_cap);
#endif /* BCM_SBFTBL */

#if defined(WLSPP)
#ifndef SPP_TID_UNUSED
/* SPP_TID_UNUSED is only for TXP and is chosen not to conflict with possible TIDs or,
 * to be on the safer side, for HWA_PP_PAGEIN_* and HWA_PP_PAGEMGR_* commands.
 */
#define SPP_TID_UNUSED 0xFF
#endif /* SPP_TID_UNUSED */

typedef uint16 (*pgi_cb_fn)(void *arg, uint8 trans, uint16 ringid,
	uint16 request_cnt, uint32 flags);
extern void wlc_spp_pgi_register(void* ctx, uint8 src_idx, pgi_cb_fn cb, void* arg);
extern uint16 wlc_spp_txp_req(void* ctx, uint8 trans, uint16 ringid,
	uint16 req_cnt, uint32 flags, bool head);
extern uint16 wlc_spp_txp_delete(void* ctx, uint16 ringid, uint16 flowid, uint8 tid,
		int16 req_cnt, bool taf_reset);
extern uint16 wlc_spp_txp_client_delete(void* ctx, uint8 txp_src, uint16 ringid,
		uint16 flowid, uint8 tid, int16 req_cnt, bool taf_reset);
extern bool wlc_spp_src_is_enabled(void* ctx, uint8 src_idx);
extern bool wlc_spp_is_enabled(void* ctx);
extern void wlc_spp_schedule(void* ctx);
extern void wlc_spp_schedule_ovr(void* ctx, uint8 src_idx, bool use_resv_pool);
/* SPP Scheduler sources for FD mode */
/* --IMPORTANT-- make sure the src ordering matches with sqs_client_e */
typedef enum {
	SPP_SCHED_SRC_TXP_BEGIN,		/* 0.	*/
	SPP_SCHED_SRC_TXP_UNSCHED = SPP_SCHED_SRC_TXP_BEGIN, /**< 0. unscheduled TX Post request */
	SPP_SCHED_SRC_TXP_SCHED_BEGIN,		/* 1.	*/
	/* Local TX Post request.
	 * For TAF: LOCAL (and for MLO +AAP1+AAP2) inflight/active DBM aggregate
	 * For BTS: BTS sched counters are stored here
	 */
	SPP_SCHED_SRC_TXP_LOCAL = SPP_SCHED_SRC_TXP_SCHED_BEGIN, /* 1. */
#if defined(WLTAF)
	SPP_SCHED_SRC_TXP_TAF_LOCAL = SPP_SCHED_SRC_TXP_SCHED_BEGIN, /* 1. */
#if defined(WL_MLO)	/* clients below these lines are valid only for MAP */
	SPP_SCHED_SRC_TXP_AAP1,			/* 2. TAF proxy AAP 1 TX Post request */
	SPP_SCHED_SRC_TXP_AAP2,			/* 3. TAF proxy AAP 2 TX Post request */
	SPP_SCHED_SRC_TXP_TAF_MAX = SPP_SCHED_SRC_TXP_AAP2,	/* 3 */
#else
	SPP_SCHED_SRC_TXP_TAF_MAX = SPP_SCHED_SRC_TXP_TAF_LOCAL, /* 1 */
#endif /* WL_MLO */
#else
	SPP_SCHED_SRC_TXP_TAF_MAX = SPP_SCHED_SRC_TXP_LOCAL,	/* 1 */
#endif /* WLTAF */
#ifdef WLBTS
	SPP_SCHED_SRC_TXP_BTS = SPP_SCHED_SRC_TXP_SCHED_BEGIN,	/* 1, same as TCP_LOCAL */
#endif /* WLBTS */
#ifdef WLBTS
	SPP_SCHED_SRC_TXP_MAX = SPP_SCHED_SRC_TXP_BTS,
#else /* TAF */
	SPP_SCHED_SRC_TXP_MAX = SPP_SCHED_SRC_TXP_TAF_MAX,
#endif /* WLBTS */
	SPP_SCHED_SRC_PMP,			/* Page Mgr Pull request	*/
	SPP_SCHED_SRC_RXP,			/* RX processing request	*/
	SPP_SCHED_SRC_TXS,			/* TX Status request	*/
	SPP_SCHED_SRC_MAX
} spp_sched_src_enum_t;

/* Packet pager counter types */
typedef enum {
	SPP_CTR_INFLIGHT,
	SPP_CTR_ACTIVE,
	SPP_CTR_PEND_CNT,
	SPP_CTR_LAST
} spp_pgin_ctr_type_t;

#define FOREACH_TXP_SRC(txp_src)		for (txp_src = SPP_SCHED_SRC_TXP_BEGIN; \
							txp_src <= SPP_SCHED_SRC_TXP_MAX; txp_src++)
#define FOREACH_TXP_SCHED_SRC(txp_src)		for (txp_src = SPP_SCHED_SRC_TXP_SCHED_BEGIN; \
							txp_src <= SPP_SCHED_SRC_TXP_MAX; txp_src++)
#define TXP_SRC_IS_SCHED(txp_src)		((txp_src >= SPP_SCHED_SRC_TXP_SCHED_BEGIN) && \
							(txp_src <= SPP_SCHED_SRC_TXP_MAX))
#define TXP_SRC_IS_UNSCHED(txp_src)		(txp_src == SPP_SCHED_SRC_TXP_UNSCHED)
#define	TXP_SRC_IS_VALID(txp_src)		(txp_src <= SPP_SCHED_SRC_TXP_MAX)

#if defined(DONGLEBUILD)
/* Counter update: HWA/PktPgr DBM inflight counter update for SPP scheduler */
extern void wlc_spp_sched_ctr_incr(void * sppi,
	uint8 src_idx, uint8 ctr_type, uint16 val);
extern void wlc_spp_sched_ctr_decr(void * sppi,
	uint8 src_idx, uint8 ctr_type, uint16 val);
#endif /* DONGLEBUILD */
#endif /* WLSPP */

#if defined(BCMHME)
extern int wlc_link_hme(void *ctx);
#endif /* BCMHME */

#ifdef WL_MLO
extern void wlc_mlo_ready_all(void *ctx);
extern int wlc_mlo_ipc_process_state_change(void *ctx, int state);
extern int wlc_mlo_ipc_down(void* ctx, uint8 ap_unit);
extern int wlc_mlo_ipc_down_bh(void *ctx, uint8 ap_unit);
#if defined(BCMMLO_GR)
extern int wlc_mlo_ipc_bh(void* ctx, uint8 ap_unit);
#endif /* BCMMLO_GR */
#if defined(WL_SMAC)
extern bool wlc_icc_is_enab(void *ctx);
extern bool wlc_icc_is_link_ready(void *ctx);
#endif /* WL_SMAC */
#endif /* WL_MLO */

#ifdef DONGLEBUILD
/* BUS-SCB FLow Link command IDs */
#define FLOW_RING_CREATE        1
#define FLOW_RING_DELETE        2
#define FLOW_RING_FLUSH         3
#define FLOW_RING_FLUSH_TXFIFO  4
#define FLOW_RING_GET_PKT_MAX	5
#endif /* DONGLEBUILD */

#ifdef BCMMLC
extern struct mlc_dev* wlc_pub_2_mlc_dev(void *wlc_pub);
extern void *wlc_mlc_dev(void *wlc);
#endif /* BCMMLC */

#ifdef WL_HWSPC
extern struct hwspc_dev* wlc_pub_2_hwspc_dev(void *wlc_pub);
#endif

#ifdef DONGLEBUILD
extern int wlc_ampdu_link_pcie_ipc(void *arg, bool extba);
extern void wlc_bmac_rxfifo0_bfsz_upd(void *arg, uint16 bfsz);
#endif /* DONGLEBUILD */

#ifdef BCM_PCAP
extern void *wlc_bme_pktfetch_wrapper(void *arg, uint64 haddr_u64, uint16 len);
extern int wlc_recv_mgmt_wrapper(void *arg, void *p);
#endif /* BCM_PCAP */

extern uint16 wl_rxcpl_get_data_offset(void *ctx);
#if defined(PCIE_HBQD) && defined(BCMDBG)
void pciedev_vpkts_audit(void* ctx, const char* fn, uint16 ringid);
#else
#define pciedev_vpkts_audit(ctx, fn, ringid)
#endif

/* SQS client types */
typedef enum {
	SQS_CLIENT_BEGIN     = 0,
#ifdef WLSQS
	SQS_CLIENT_UNSCHEDULED = SQS_CLIENT_BEGIN,   /* non-scheduled clients e.g. PS */
	SQS_CLIENT_SCHED_BEGIN, /* 1 */
#if defined(WLTAF)
	SQS_CLIENT_TAF_LOCAL = SQS_CLIENT_SCHED_BEGIN,	/* 1 */
#if defined(WL_MLO)
	SQS_CLIENT_TAF_PROXY_AAP1,	/* 2 */
	SQS_CLIENT_TAF_PROXY_AAP2,	/* 3 */
	SQS_CLIENT_TAF_MAX = SQS_CLIENT_TAF_PROXY_AAP2,	/* 3 */
#else
	SQS_CLIENT_TAF_MAX = SQS_CLIENT_TAF_LOCAL,		/* 1 */
#endif /* WL_MLO */
#else
	SQS_CLIENT_TAF_MAX = SQS_CLIENT_SCHED_BEGIN,		/* 1 */
#endif /* WLTAF */

#ifdef WLBTS
	SQS_CLIENT_BTS = SQS_CLIENT_SCHED_BEGIN,	/* 1 */
	SQS_CLIENT_MAX = SQS_CLIENT_BTS,
#else
	SQS_CLIENT_MAX = SQS_CLIENT_TAF_MAX,
#endif /* WLBTS */
	SQS_CLIENT_SCHED_ALL,		/* across all scheduled clients */
	SQS_CLIENT_ALL			    /* across all clients */
#endif /* WLSQS */
} sqs_client_e;

#if defined(WLSQS)
#define FOREACH_SQS_CLIENT(sqs_client)		for (sqs_client = SQS_CLIENT_BEGIN; \
							sqs_client <= SQS_CLIENT_MAX; sqs_client++)
#define FOREACH_SQS_SCHED_CLIENT(sqs_client)	for (sqs_client = SQS_CLIENT_SCHED_BEGIN; \
							sqs_client <= SQS_CLIENT_MAX; sqs_client++)
#define SQS_CLIENT_IS_SCHED(sqs_client)		((sqs_client >= SQS_CLIENT_SCHED_BEGIN) && \
							(sqs_client <= SQS_CLIENT_MAX))
#define SQS_CLIENT_IS_UNSCHED(sqs_client)	(sqs_client == SQS_CLIENT_UNSCHEDULED)
#define SQS_CLIENT_IS_ALL(sqs_client)		(sqs_client == SQS_CLIENT_ALL)
#define	SQS_CLIENT_VALID(sqs_client)		(sqs_client <= SQS_CLIENT_MAX)

/* Debug statistics */
typedef struct sqs_dbg_stats {
	int32 min;
	int32 avg;
	int32 max;
} sqs_dbg_stats_t;

typedef struct	sqs_client_info {
	uint32          spp_pkts;        /** < SPP sched pkts per client */
	uint32          v2r_pkts;        /** < V2R sched across all flows */
	uint32          svc_cnt;         /** < pkts serviced by each client */
#ifdef WLTAF
	uint32          eops_intransit;  /** < EoPS Request cnt */
	uint32          eops_rqst_time;  /** < TAF EOPS request time */
	uint32          eops_v2r_cnt;    /** < TAF pending V2R req cnt */
#endif /* WLTAF */
#if defined(SQS_DBG) && defined(WLTAF)
	sqs_dbg_stats_t v2r_dly;
	sqs_dbg_stats_t v2r_req;
#endif /* SQS_DBG && WLTAF */
} sqs_client_info_t;

#if defined(WLSPP_NIC)
#include <osl.h>

/* TXP workitem in a request queue */
typedef struct sqs_txp_req {
	dll_t	node;
	uint16	flowid;
	uint16	tid;
	uint16	count;
	uint16	flags;
} sqs_txp_req_t;

#define SQS_TXP_SIZE	(sizeof(sqs_txp_req_t))
#define SQS_TXP_NUM	(1024)

typedef struct sqs_txp_req_queue {
	sqs_txp_req_t	req[SQS_TXP_NUM];
	dll_t		req_list;
	dll_t		free_list;
#ifdef SQS_DBG
	uint32		enqueue_cnt;
	uint32		dequeue_cnt;
	uint32          slow_cnt;                   /**< V2R drops due to disabled CFP */
#endif /* SQS_DBG */
} sqs_txp_req_queue_t;
#endif /* WLSPP_NIC */

typedef struct	sqs_info {
	uint32                v_pkts;                 /** < V pkts across all flows */
	uint32                v2r_suppress;           /** < V2R suppress - all flows */
	uint32                dump_ts;                /** < Last dump time stamp */
	sqs_client_info_t     client[SQS_CLIENT_MAX + 1]; /** < Per client pkt counters */
#if defined(WLSPP_NIC)
	dll_t                 active_flow_list;     /**< Active flow list */
	uint32                active_flows;         /**< number of active flows */
	dll_t                 idle_flow_list;       /**< Idle flow list */
	uint32                idle_flows;           /**< number of idle flows */
	sqs_txp_req_queue_t   txp_req_queue;        /**< TXP req queue for V2R requests handoff */
	struct worklet        *txp_rsp_worklet;     /**< worklet to dequeue/process V2R requests */
	struct worklet        *flow_sched_worklet;  /**< worklet to stride through the pktlists */
#endif /* WLSPP_NIC */
} sqs_info_t;

#if defined(WLSPP_NIC)
#define SQS_TXP_REQ_QUEUE(sqs_info)	(&(sqs_info)->sqs_counters->txp_req_queue)
#define SQS_TXP_REQ(sqs_info, _id)	(&((sqs_info)->sqs_counters->txp_req_queue.req[_id]))
#define SQS_FETCH_PEND(sqs_info)	((sqs_info)->sqs_counters->sched_fetch_pending + \
	(sqs_info)->sqs_counters->unsched_fetch_pending)
#endif /* WLSPP_NIC */

typedef struct sqs_client_virt_q {
	uint16 spp_pkts;	/* virtual count in spp layer */
	uint16 v2r_pkts;	/* hwa fetch pending count */
} sqs_client_virt_q_t;

#define SQS_VQ_STATUS_INIT	(1 << 0)
#define SQS_VQ_STATUS_ACTIVE	(1 << 1)	/* Flow is active with new packets from PKTFWD */
#define	SQS_VQ_STATUS_TAF_INIT	(1 << 2)	/* Flow started with TAF */

typedef struct sqs_virt_q {
#if defined(WLSPP_NIC)
	dll_t	node;			/* Active/Idle sqs_virt_q link node */
	struct scb *scb;		/* Back pointer to the scb */
	uint8	prio;			/* saved priority */
	void   *pktlist_push_head;	/* PKTFWD pktlist push head */
	void   *pktlist_push_tail;	/* PKTFWD pktlist push tail */
	uint16 pktlist_push_count;	/* PKTFWD pktlist push pktcnt */
	void   *pktlist_head;		/* PKTFWD pktlist head */
	void   *pktlist_tail;		/* PKTFWD pktlist tail */
	uint16 pktlist_count;		/* PKTFWD pktlist pktcnt */

	/* Variables from the msgbuf_flowring_t struct */
	uint16 status;
#endif /* WLSPP_NIC */
	uint16 v_pkts;		/* virtual count from flow ring + BQ */
	uint16 v2r_suppress;	/* hwa fetch pending count */
	sqs_client_virt_q_t	client[SQS_CLIENT_MAX + 1];
#if defined(SQS_DBG) || defined(PCIEDEV_SQS_DBG)
	uint16 v_pkts_max;	/* Debug - Max V pkts enqueud at any time */
	uint32 cum_pkts;	/* Debug - Cummulative pkts processed by SQS */
	uint32 rewind_cnt;	/* Flushed pkt cnt form SPP and BUS layer */
	uint32	bq_trim_cnt; /* backup queue trim count */
#endif /* SQS_DBG || PCIEDEV_SQS_DBG */
} sqs_virt_q_t;
#endif /* WLSQS */

uint16 pciedev_msgbuf_sqs_v_pkts(void* ctx, uint16 ringid);
uint16 pciedev_msgbuf_sqs_spp_sched(void* ctx, uint16 ringid);
uint16 pciedev_msgbuf_sqs_spp_unsched(void* ctx, uint16 ringid);
uint16 pciedev_msgbuf_sqs_client_spp_pkts(void* ctx, uint16 ringid, uint8 sqs_client);
uint16 pciedev_msgbuf_sqs_spp_pkts(void* ctx, uint16 ringid);
uint16 pciedev_msgbuf_sqs_v2r_sched(void* ctx, uint16 ringid);
uint16 pciedev_msgbuf_sqs_v2r_unsched(void* ctx, uint16 ringid);
uint16 pciedev_msgbuf_sqs_v2r_suppress(void* ctx, uint16 ringid);
uint16 pciedev_msgbuf_sqs_client_v2r_pkts(void* ctx, uint16 ringid, uint8 sqs_client);
uint16 pciedev_msgbuf_sqs_v2r_pkts(void* ctx, uint16 ringid);

void pciedev_sqs_msgbuf_stats_init(void* ctx, uint16 ringid);
#ifdef WLSPP
void pciedev_sqs_msgbuf_spp_enqueue(void* ctx, uint16 ringid, uint16 pkt_cnt, uint8 sqs_client);
void pciedev_sqs_msgbuf_spp_rewind(void* ctx, uint16 ringid, uint16 pkt_cnt,
        uint8 sqs_client, bool bq_trim);
#endif
#ifdef PCIEDEV_SQS_DBG
uint16 pciedev_msgbuf_sqs_v_pkts_max(void* ctx, uint16 ringid);
uint32 pciedev_msgbuf_sqs_cum_pkts(void* ctx, uint16 ringid);
uint32 pciedev_msgbuf_sqs_rewind_cnt(void* ctx, uint16 ringid);
uint32 pciedev_msgbuf_sqs_bq_trim_cnt(void* ctx, uint16 ringid);
#endif /* PCIEDEV_SQS_DBG */

void pciedev_sqs_msgbuf_v2r_dequeue(void* ctx, uint16 ringid, uint16 pkt_cnt, bool unsched_req);
void pciedev_sqs_msgbuf_v_pkts_rewind(void* ctx, uint16 ringid, uint16 pkt_cnt);
void pciedev_sqs_msgbuf_v_pkts_delete(void* ctx, uint16 ringid, uint16 pkt_cnt);
void pciedev_sqs_msgbuf_v_pkts_enqueue(void* ctx, uint16 ringid, uint16 pkt_cnt);
void pciedev_msgbuf_bq_drain(void* ctx, uint16 ringid);
extern uint16 wlc_sqs_v2r_pkts(void* ctx, uint8 sqs_client);
extern void *wlc_sqs_get_glbl_cntrs(void *wlc_ctx);

#if defined(BCMSPLITRX) && !defined(DONGLEBUILD)
extern uint8 wlc_splitrx_mode(void *wlc_ctx);
extern uint8 wlc_splitrx_enabled(void *wlc_ctx);
#endif /* BCMSPLITRX && !DONGLEBUILD */
#endif /* _d11_cfg_h_ */
