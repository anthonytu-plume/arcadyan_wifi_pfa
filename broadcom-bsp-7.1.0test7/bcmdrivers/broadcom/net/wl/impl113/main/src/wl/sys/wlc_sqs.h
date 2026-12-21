/*
 * Single stage Queuing and Scheduling module header file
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
 * $Id: wlc_sqs.h 879746 2026-09-30 03:49:49Z $
 */

#ifndef _WLC_SQS_H_
#define _WLC_SQS_H_

#ifdef WLSQS

#include <wlc_types.h>			/* For wlc_info_t */
#include <wlc_bsscfg.h>
#include <wlc_wds.h>

#define WLC_SQS_NOOP                    do { /* noop */ } while (0)
/** debug prints */
#define WLC_SQS_ERROR(args)             printf args
#ifdef SQS_DEBUG
#define WLC_SQS_DEBUG(args)             printf args
#else
#define WLC_SQS_DEBUG(args)             WLC_SQS_NOOP
#endif

#if defined(DONGLEBUILD) && defined(WLTAB) && defined(BCMHWA)
#define PUQ_AVAIL_CHECK_WAR TRUE
#define RELINQUISH_DEBUG TRUE
#endif

#define SCB_SQS_AMPDU_TX(hdl)		(hdl)->scb_ampdu_tx
/* Packet pull call back fn pointer */
typedef uint16 (*pkt_pull_cb_t)(void *arg, uint16 ringid, uint16 request_cnt,
	uint8 sqs_client, bool enq_head);

typedef struct {
	pkt_pull_cb_t cb;
	void *arg;
} pkt_pull_cb_info_t;

/* Flow ring status  call back fn pointer */
typedef bool (*flow_ring_status_cb_t)(void *arg, uint16 ringid);

typedef struct {
	flow_ring_status_cb_t cb;
	void *arg;
} flow_ring_status_cb_info_t;

/** Single stage Queuing and Scheduling module */
struct wlc_sqs_info {
	wlc_info_t		*wlc;		   /**< Back pointer to wl */
	pkt_pull_cb_info_t	pkt_pull_cb_info;  /**< Packet pull fn registered with BUS layer */
	flow_ring_status_cb_info_t flow_ring_status_cb_info; /** Flow ring status CB */
	void			*pciedev_hdl;	   /** < Void storage ptr for pciedev */
	sqs_info_t *sqs_counters;
#if defined(PUQ_AVAIL_CHECK_WAR)
	uint16 fifo_resv[NFIFO_TX_MAX];
	bool   cert_test_mode;
#endif
};

#define WLC_SQS_SIZE	sizeof(wlc_sqs_info_t)

/*
 * Generate access functions for "queue" fields of the sqs_virt_q structure.
 * These functions check whether the txflow for a given prio exists, and returns
 * a pointer to the desired field (vpkts, sqq_pkts etc.) if they do. If not,
 * we use a static variable that is always zero of the given type.
 * Returning a pointer allows us to do left hand side assignment.
 */

/**
 * DONGLEBUILD: per-flow counters reside in the PCIE layer.
 */
#if defined(DONGLEBUILD)
#define SQS_CLIENT_GEN_ACC_FN_Q_FLD(field) \
	static inline uint32                                                                 \
		scb_sqs_client_qf_##field(wlc_info_t* wlc, uint16 flowid, uint8 prio,        \
		uint8 sqs_client)                                                            \
	{                                                                                    \
		uint16 ringid = wlc_scb_host_ringid_lookup(wlc, flowid, prio);               \
		if (!SCB_HOST_RINGID_VALID(ringid)) {                                        \
			return 0;                                                            \
		}                                                                            \
		return (uint32)pciedev_msgbuf_sqs_client_##field(WLC_SQS_PCIEDEV_HDL         \
			(wlc->sqs), ringid, sqs_client);			             \
	}

#define SQS_GEN_ACC_FN_Q_FLD(field) \
	static inline uint32                                                                 \
		scb_sqs_qf_##field(wlc_info_t* wlc, uint16 flowid, uint8 prio)               \
	{                                                                                    \
		uint16 ringid = wlc_scb_host_ringid_lookup(wlc, flowid, prio);               \
		if (!SCB_HOST_RINGID_VALID(ringid)) {                                        \
			return 0;                                                            \
		}                                                                            \
		return (uint32)pciedev_msgbuf_sqs_##field(WLC_SQS_PCIEDEV_HDL                \
			(wlc->sqs), ringid);					             \
	}
#endif /* DONGLEBUILD */

#if defined(WLSPP_NIC)
#include <wl_msgbuf.h>

/**
 * NIC builds: per-flow counters reside in the SCB_txflow layer for the
 * PKTFWD-based datapath. When WL_MSGBUF is also compiled in, a WL_MSGBUF-based
 * datapath may be active on some radios of the same driver; in that case the
 * counters come from the WL_MSGBUF layer and WL_MSGBUF_ENAB() selects the
 * correct path at runtime.
 *
 *   WLSPP_NIC (PKTFWD only)          -> WL_MSGBUF_ENAB() is always FALSE, so
 *                                       the MSGBUF branch compiles away.
 *   WLSPP_NIC + WL_MSGBUF            -> PKTFWD + WL_MSGBUF; pick at runtime.
 */

/* Prototypes for SQS flow counter access functions (PKTFWD path) */
uint16 wlc_sqs_scb_v_pkts(sqs_virt_q_t *sqs_q);
uint16 wlc_sqs_scb_v_pkts_max(sqs_virt_q_t *sqs_q);
uint32 wlc_sqs_scb_cum_pkts(sqs_virt_q_t *sqs_q);
uint32 wlc_sqs_scb_rewind_cnt(sqs_virt_q_t *sqs_q);
uint32 wlc_sqs_scb_bq_trim_cnt(sqs_virt_q_t *sqs_q);

uint16 wlc_sqs_scb_client_spp_pkts(sqs_virt_q_t *sqs_q, uint8 sqs_client);
uint16 wlc_sqs_scb_client_v2r_pkts(sqs_virt_q_t *sqs_q, uint8 sqs_client);
extern sqs_virt_q_t *
wlc_sqs_get_flow_counters(void *wlc_ctx, uint16 flowid, uint8 tid_ac);

/* PKTFWD (SCB_txflow) path */
#define SQS_CLIENT_GEN_ACC_FN_Q_FLD_PKTFWD(field) \
	({                                                                                    \
		sqs_virt_q_t *sqs_q = wlc_sqs_get_flow_counters(wlc, flowid, prio);           \
		((sqs_q != NULL)                                                              \
		        ? (uint32)wlc_sqs_scb_client_##field(sqs_q, sqs_client)               \
		        : 0);                                                                 \
	})

#define SQS_GEN_ACC_FN_Q_FLD_PKTFWD(field) \
	({                                                                                    \
		sqs_virt_q_t *sqs_q = wlc_sqs_get_flow_counters(wlc, flowid, prio);           \
		((sqs_q != NULL)                                                              \
		        ? (uint32)wlc_sqs_scb_##field(sqs_q)                                  \
		        : 0);                                                                 \
	})

#if defined(WL_MSGBUF)
#define SQS_CLIENT_GEN_ACC_FN_Q_FLD_MSGBUF(field) \
	({                                                                                    \
		uint16 ringid = wlc_scb_host_ringid_lookup(wlc, flowid, prio);                \
		(!SCB_HOST_RINGID_VALID(ringid)) ? 0 :                                        \
			(uint32)wl_msgbuf_sqs_client_##field(wlc->wl, ringid, sqs_client);    \
	})

#define SQS_GEN_ACC_FN_Q_FLD_MSGBUF(field) \
	({                                                                                    \
		uint16 ringid = wlc_scb_host_ringid_lookup(wlc, flowid, prio);                \
		(!SCB_HOST_RINGID_VALID(ringid)) ? 0 :                                        \
			(uint32)wl_msgbuf_sqs_##field(wlc->wl, ringid);                       \
	})
#else /* !WL_MSGBUF */
/* WL_MSGBUF_ENAB() is FALSE in this configuration, so these are never
 * evaluated at runtime; provide harmless no-op stand-ins to keep the
 * preprocessor output well-formed.
 */
#define SQS_CLIENT_GEN_ACC_FN_Q_FLD_MSGBUF(field)	((uint32)0)
#define SQS_GEN_ACC_FN_Q_FLD_MSGBUF(field)		((uint32)0)
#endif /* WL_MSGBUF */

#define SQS_CLIENT_GEN_ACC_FN_Q_FLD(field) \
	static inline uint32                                                                  \
		scb_sqs_client_qf_##field(wlc_info_t* wlc, uint16 flowid, uint8 prio,         \
		uint8 sqs_client)                                                             \
	{                                                                                     \
		if (WL_MSGBUF_ENAB(wlc->wl)) {                                                \
			return SQS_CLIENT_GEN_ACC_FN_Q_FLD_MSGBUF(field);                     \
		}                                                                             \
		return SQS_CLIENT_GEN_ACC_FN_Q_FLD_PKTFWD(field);                             \
	}

#define SQS_GEN_ACC_FN_Q_FLD(field) \
	static inline uint32                                                                  \
		scb_sqs_qf_##field(wlc_info_t* wlc, uint16 flowid, uint8 prio)                \
	{                                                                                     \
		if (WL_MSGBUF_ENAB(wlc->wl)) {                                                \
			return SQS_GEN_ACC_FN_Q_FLD_MSGBUF(field);                            \
		}                                                                             \
		return SQS_GEN_ACC_FN_Q_FLD_PKTFWD(field);                                    \
	}

#endif /* WLSPP_NIC */

/* Utility Macros */
#define SCB_SQS_SCB(hdl)                ((struct scb *)(hdl))

#define SCB_SQS_QF(wlc, flowid, prio, field)	(scb_sqs_qf_##field((wlc), (flowid), (prio)))

#define SCB_SQS_CLIENT_QF(wlc, flowid, prio, sqs_client, field)	\
	        (scb_sqs_client_qf_##field((wlc), (flowid), (prio), (sqs_client)))

/* Per flow counters */
#define SCB_SQS_V_PKTS(wlc, flowid, prio)		SCB_SQS_QF(wlc, (flowid), (prio), v_pkts)

#define SCB_SQS_V2R_PKTS(wlc, flowid, prio, cid)     \
			(SCB_SQS_CLIENT_QF(wlc, (flowid), (prio), cid, v2r_pkts))

#define SCB_SQS_SPP_PKTS(wlc, flowid, prio, cid)	\
			(SCB_SQS_CLIENT_QF(wlc, (flowid), (prio), cid, spp_pkts))

#ifdef SQS_DBG
#define SCB_SQS_V_PKTS_MAX(wlc, flowid, prio)	SCB_SQS_QF(wlc, (flowid), (prio), v_pkts_max)
#define SCB_SQS_CUM_V_PKTS(wlc, flowid, prio)	SCB_SQS_QF(wlc, (flowid), (prio), cum_pkts)
#define SCB_SQS_REWIND_CNT(wlc, flowid, prio)	SCB_SQS_QF(wlc, (flowid), (prio), rewind_cnt)
#define SCB_SQS_BQTRIM_CNT(wlc, flowid, prio)	SCB_SQS_QF(wlc, (flowid), (prio), bq_trim_cnt)
#endif /* SQS_DBG */

/* SQS module access fns */
#define WLC_SQS_WLC(sqs)			(((wlc_sqs_info_t *)sqs)->wlc)
#define WLC_SQS_PKTPULL_CB_INFO(sqs)		(((wlc_sqs_info_t *)sqs)->pkt_pull_cb_info)
#define WLC_SQS_PKTPULL_CB_FN(sqs)		((WLC_SQS_PKTPULL_CB_INFO(sqs)).cb)
#define WLC_SQS_PKTPULL_CB_ARG(sqs)		((WLC_SQS_PKTPULL_CB_INFO(sqs)).arg)

#define WLC_SQS_FLRING_STS_CB_INFO(sqs)		(((wlc_sqs_info_t *)sqs)->flow_ring_status_cb_info)
#define WLC_SQS_FLRING_STS_CB_FN(sqs)		((WLC_SQS_FLRING_STS_CB_INFO(sqs)).cb)
#define WLC_SQS_FLRING_STS_CB_ARG(sqs)		((WLC_SQS_FLRING_STS_CB_INFO(sqs)).arg)

/* SQS to PCI */
#define WLC_SQS_PCIEDEV_HDL(sqs)		(((wlc_sqs_info_t *)(sqs))->pciedev_hdl)

/* SQS module counters */
#define WLC_SQS_MDL_CNTR(sqs)			(sqs)->sqs_counters

#define WLC_SQS_V_PKTS(sqs)			WLC_SQS_MDL_CNTR(sqs)->v_pkts
#define WLC_SQS_V2R_SUPPRESS(sqs)		WLC_SQS_MDL_CNTR(sqs)->v2r_suppress
#define WLC_SQS_DUMP_TS(sqs)			WLC_SQS_MDL_CNTR(sqs)->dump_ts

#define WLC_SQS_CLIENT(sqs, cid)		WLC_SQS_MDL_CNTR(sqs)->client[cid]
#define WLC_SQS_SPP_UNSCHED(sqs)		WLC_SQS_CLIENT(sqs, SQS_CLIENT_UNSCHEDULED).spp_pkts
#define WLC_SQS_SPP_PKTS(sqs, cid)		WLC_SQS_CLIENT(sqs, cid).spp_pkts
#define WLC_SQS_V2R_SCHED(sqs) \
	wlc_sqs_cntr_clients_v2r_pkts(sqs, SQS_CLIENT_SCHED_BEGIN, SQS_CLIENT_MAX)
#define WLC_SQS_V2R_UNSCHED(sqs)		WLC_SQS_CLIENT(sqs, SQS_CLIENT_UNSCHEDULED).v2r_pkts
#define WLC_SQS_V2R_PKTS(sqs, cid)		WLC_SQS_CLIENT(sqs, cid).v2r_pkts
#define WLC_SQS_SVC_CNT(sqs, cid)		WLC_SQS_CLIENT(sqs, cid).svc_cnt

#ifdef WLTAF
#define WLC_SQS_EOPS_INTRANSIT(sqs, cid)	WLC_SQS_CLIENT(sqs, cid).eops_intransit
#define WLC_SQS_EOPS_RQST_TIME(sqs, cid)	WLC_SQS_CLIENT(sqs, cid).eops_rqst_time
#define WLC_SQS_EOPS_V2R_CNT(sqs, cid)		WLC_SQS_CLIENT(sqs, cid).eops_v2r_cnt
#endif /* WLTAF */

#if defined(SQS_DBG) && defined(WLTAF)
#define SQS_DBG_EOPS_STAT_MIN(stat)		((stat).min)
#define SQS_DBG_EOPS_STAT_AVG(stat)		((stat).avg)
#define SQS_DBG_EOPS_STAT_MAX(stat)		((stat).max)

#define SQS_EOPS_V2R_DLY(sqs, cid)		(WLC_SQS_CLIENT(sqs, cid).v2r_dly)
#define SQS_EOPS_V2R_REQ(sqs, cid)		(WLC_SQS_CLIENT(sqs, cid).v2r_req)

#define WLC_SQS_EOPS_V2R_DLY_MIN(sqs, cid) \
	SQS_DBG_EOPS_STAT_MIN(SQS_EOPS_V2R_DLY(sqs, cid))
#define WLC_SQS_EOPS_V2R_DLY_AVG(sqs, cid) \
	SQS_DBG_EOPS_STAT_AVG(SQS_EOPS_V2R_DLY(sqs, cid))
#define WLC_SQS_EOPS_V2R_DLY_MAX(sqs, cid) \
	SQS_DBG_EOPS_STAT_MAX(SQS_EOPS_V2R_DLY(sqs, cid))
#define WLC_SQS_EOPS_V2R_REQ_MIN(sqs, cid) \
	SQS_DBG_EOPS_STAT_MIN(SQS_EOPS_V2R_REQ(sqs, cid))
#define WLC_SQS_EOPS_V2R_REQ_AVG(sqs, cid) \
	SQS_DBG_EOPS_STAT_AVG(SQS_EOPS_V2R_REQ(sqs, cid))
#define WLC_SQS_EOPS_V2R_REQ_MAX(sqs, cid) \
	SQS_DBG_EOPS_STAT_MAX(SQS_EOPS_V2R_REQ(sqs, cid))
#endif /* SQS_DBG && WLTAF */

#if !defined(WLSPP_NIC)
#define SQS_FLID_FLRING_ACTIVE(sqs_info, flowid, prio) \
	sqs_flowid_ring_active(sqs_info, flowid, prio)
#else /* WLSPP_NIC */
#define SQS_FLID_FLRING_ACTIVE(sqs_info, flowid, prio) \
	({BCM_REFERENCE(sqs_info); BCM_REFERENCE(flowid); TRUE; })
#endif /* WLSPP_NIC */

extern wlc_sqs_info_t *wlc_sqs_attach(wlc_info_t *wlc);
extern void wlc_sqs_detach(wlc_sqs_info_t *sqs_info);
extern void wlc_sqs_stats_init(wlc_sqs_info_t  *sqs_info);

#ifdef SQS_DBG
extern void wlc_sqs_cmn_dump(void *ctx, struct bcmstrbuf *b);
void wlc_sqs_client_cmn_dump(void *ctx, struct bcmstrbuf *b, uint8 client);
extern int wlc_sqs_dump(void *ctx, struct bcmstrbuf *b);
#endif

/* Per flow counter access functions */
extern uint16 wlc_sqs_scb_prio_vpkts(void* ctx, uint16 sqs_flowid, uint8 prio);
extern uint16 wlc_sqs_scb_active_prio_vpkts(wlc_info_t *wlc, uint16 sqs_flowid, uint8 prio);
extern uint16 wlc_sqs_scb_vpkts(void* ctx, uint16 flowid);
extern uint16 wlc_sqs_vpkts_multi_ac(void* ctx, struct scb* scb, uint8 tid_bmp);
extern uint16 wlc_sqs_scb_v2r_pkts(void* ctx, uint16 flowid, uint8 sqs_client);
extern uint16 wlc_sqs_scb_spp_pkts(void* ctx, uint16 flowid, uint8 sqs_client);
extern uint16 wlc_sqs_scb_v2r_pkts_multi_ac(void* ctx, uint16 flowid, uint8 prio, uint8 sqs_client);
extern uint16 wlc_sqs_scb_prio_spp_pkts(void* ctx, uint16 flowid, uint8 prio, uint8 sqs_client);
extern uint16 wlc_sqs_scb_prio_v2r_pkts(void* ctx, uint16 flowid, uint8 prio, uint8 sqs_client);
extern uint16 wlc_sqs_fetch_pend(void* ctx, uint8 sqs_client);
extern uint16 wlc_sqs_v2r_pkts(void* ctx, uint8 sqs_client);
extern uint16 wlc_sqs_spp_pkts(void* ctx, uint8 sqs_client);

#ifdef WLTAF
extern uint16 wlc_sqs_eops_intransit(void* ctx, uint8 sqs_client);
extern void wlc_sqs_eops_response(void* ctx, bool taf_reset);
#endif /* WLTAF */

#define WLC_SQS_SCB_V_PKTS(sqs_q)        (sqs_q)->v_pkts
#define WLC_SQS_SCB_V2R_SUPPRESS(sqs_q)  (sqs_q)->v2r_suppress
#define WLC_SQS_SCB_VPKTS_MAX(sqs_q)     (sqs_q)->v_pkts_max
#define WLC_SQS_SCB_CUM_PKTS(sqs_q)      (sqs_q)->cum_pkts
#define WLC_SQS_SCB_REWIND_CNT(sqs_q)    (sqs_q)->rewind_cnt
#define WLC_SQS_SCB_BQTRIM_CNT(sqs_q)    (sqs_q)->bq_trim_cnt

#define WLC_SQS_SCB_CLIENT(sqs_q, cid)     ((sqs_q)->client[cid])
#define WLC_SQS_SCB_SPP_PKTS(sqs_q, cid) (WLC_SQS_SCB_CLIENT(sqs_q, cid).spp_pkts)
#define WLC_SQS_SCB_V2R_PKTS(sqs_q, cid) (WLC_SQS_SCB_CLIENT(sqs_q, cid).v2r_pkts)

/* Accounting functions */
extern void wlc_sqs_vpkts_enqueue(void* ctx, uint16 flowid, uint8 prio, uint16 count);
extern void wlc_sqs_vpkts_delete(void* ctx, uint16 flowid, uint8 prio, uint16 count);
extern void wlc_sqs_bq_trim(void* ctx, uint16 flowid, uint8 prio, uint16 count);
#if !defined(DONGLEBUILD)
#if defined(WLSPP_NIC)
extern void wlc_sqs_pktlist_push(void* ctx, struct scb *scb, uint8 prio, uint16 count,
	void *pktlist_head, void *pktlist_tail);
extern void wlc_sqs_vpkts_enqueue_nic(void* ctx, struct scb *scb, uint8 prio, uint16 v_pkts,
	void *pktlist_head, void *pktlist_tail);
extern uint16 wlc_sqs_v2r_dequeue_nic(wlc_info_t *wlc, uint16 flowid, uint8 tid,
	uint16 v2r_request, uint8 sched_flags);
extern uint16 sqs_v2r_request_nic(void* ctx, uint8 tid, uint16 flowid,
	uint16 v2r_request, uint32 sched_flags);
extern void wlc_sqs_schedule_trigger(wlc_info_t *wlc);
extern void wlc_sqs_txflow_init(wlc_info_t *wlc, struct scb *scb, uint8 prio);
extern void wlc_sqs_txflow_deinit(wlc_info_t *wlc, struct scb *scb, uint8 prio);
#endif /* WLSPP_NIC */
#endif /* !DONGLEBUILD */
extern void wlc_sqs_vpkts_rewind(void* ctx, uint16 cfp_flowid, uint8 prio, uint16 count);
#if defined(WLSPP_NIC)
extern void wlc_sqs_v2r_enqueue(void* ctx, uint16 flowid, uint8 prio,
	uint16 pkt_count, uint8 sqs_client);
#endif /* WLSPP_NIC */
extern void wlc_sqs_v2r_dequeue(void* ctx, uint16 cfp_flowid, uint8 prio,
	uint16 pkt_count, uint8 sqs_client, bool taf_release);
#ifdef WLSPP
extern void wlc_sqs_spp_rewind(void* ctx, uint16 flowid, uint16 ringid,
	uint8 prio, uint16 pkt_cnt, uint8 sqs_client, bool bq_trim);
#if defined(WLSPP_NIC)
extern void wlc_sqs_spp_enqueue(void* ctx, uint16 flowid,
	uint8 prio, uint16 pkt_cnt, uint8 sqs_client);
#endif /* WLSPP_NIC */
#endif /* WLSPP */

extern bool wlc_sqs_v2r_release_blocked(wlc_info_t* wlc, uint16 flowid,
	uint8 prio, uint8 sched_flags, bool caller_hwa);
#ifdef WLTAF
extern void wlc_sqs_taf_txeval_trigger(void* ctx);
extern void wlc_sqs_eops_rqst(wlc_sqs_info_t *sqs_info, uint8 sqs_client);
extern bool wlc_sqs_puq_avail_check(void *sqsh);
void * wlc_sqs_taf_get_scb_info(void *sqsh, uint16 flowid);
void * wlc_sqs_taf_get_scb_tid_info(void *sqsh, void *scb_h, int tid);
uint16 wlc_sqs_taf_get_scb_tid_pkts(void* sqsh, void* flowid, void *tidh, uint32 ts,
	uint16 * psize, uint8* aggsf);
bool wlc_sqs_taf_release(void* sqsh, void* flowidh, void* tidh, bool force,
	taf_scheduler_public_t* taf);
#endif /* WLTAF */

uint16 wlc_sqs_pull_packets(wlc_info_t* wlc, uint16 flowid,
	uint8 tid, uint16 request_cnt, uint8 sqs_client, bool enq_head);

#if defined(PUQ_AVAIL_CHECK_WAR)
uint16
wlc_sqs_pull_packets_new(wlc_info_t* wlc, uint16 flowid, uint8 tid,
	uint16 request_cnt, uint16 min_count, uint8 sqs_client, bool enq_head, int aggsf);
#endif /* defined(PUQ_AVAIL_CHECK_WAR) */

#ifdef WLTAF_DELEGATE
uint16
wlc_sqs_taf_delegate_release(wlc_info_t* wlc, uint16 flowid, uint8 prio,
	uint16 request_cnt, uint8 sqs_client, bool enq_head, bool ps_mode, int aggsf);
#endif /* WLTAF_DELEGATE */

extern uint16 wlc_sqs_psmode_pull_packets(wlc_info_t* wlc, struct scb* scb,
	uint8 ac_bitmap, uint16 request_cnt, uint8 aggsf);

extern uint16 wlc_sqs_scb_cancel_v2r(wlc_info_t* wlc, uint16 flowid, int tid, bool taf_reset);
extern uint16 wlc_sqs_scb_tid_cancel(wlc_info_t* wlc, uint16 flowid, int tid,
	bool relinquish, uint32 rewind_cnt, bool taf_reset);
extern void wlc_sqs_reset(wlc_info_t* wlc, bool taf_reset);
extern uint16 wlc_sqs_real_pkt_cnt(wlc_info_t* wlc, uint16 flowid, int prio);
extern uint16 wlc_sqs_scb_prio_fetch_pend(void* ctx, uint16 flowid, uint8 prio, uint8 sqs_client);
extern uint32 wlc_sqs_scb_fetch_pend(void* ctx, uint16 flowid, uint8 sqs_client);
#if defined(WLSPP) && defined(WLTAF)
extern int16 wlc_sqs_scb_taf_state(void* ctx, uint16 ringid, uint16 flowid, uint8 prio,
	uint16 pktcnt, uint8 state, bool* read_ptr_upd);
#endif /* WLSPP && WLTAF */
#if defined(DONGLEBUILD) || defined(WL_MSGBUF)
extern void wlc_sqs_suppress_frame(void* ctx, void* p);
#endif /* DONGLEBUILD || WL_MSGBUF */
extern bool wlc_sqs_vphase_is_blocked(void* ctx);

#if defined(DONGLEBUILD) && defined(WLTAB)
extern void wlc_sqs_bq_drain(void* ctx, uint16 ringid);
#endif /* DONGLEBUILD && WLTAB */
extern void* wlc_sqs_get_glbl_cntrs(void *wlc_ctx);

#ifdef WLTAF_DELEGATE
void wlc_sqs_taf_instance_set(void* ctx, uint8 sqs_client);
#endif /* WLTAF_DELEGATE */

#endif /* WLSQS */

#endif /* _WLC_SQS_H_ */
