/*
 * This file declares the private API for common delegate module functions. It is not intended
 * to be used by external code.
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
 * $Id: wlc_taf_delegate_priv.h 879349 2026-09-21 08:19:32Z $
 */
#ifndef ___TAF_DELEGATE_PRIV_H__
#define ___TAF_DELEGATE_PRIV_H__

#if !defined(TAF_DELEGATE_MODULE)
#error This header file is intended for taf_delegate internal use. Do not include it from your code.
#else

/*
 * Local debug conditionals, essentially for use during development.
 */
#ifdef BCMDBG
#define TAF_DELEGATE_DEBUG_ENABLED      1  /* general debugging functionality */
#define TIMING_DEBUG_ENABLED            1  /* mlc request and handler timings */
#else
#define TAF_DELEGATE_DEBUG_ENABLED      0
#define TIMING_DEBUG_ENABLED            0
#endif

#define CALL_DEBUG_ENABLED              0  /* poor man's profiling - always disabled */
#define TAF_DELEGATE_MLC_DEBUG_ENABLED	1 /* check mlc release response id matches request id */

/*
 * wlc_taf_delegate_rpc enums, shared here so we can dump statistics about them.
 */
typedef enum {
	taf_delegate_msg_prio_normal,
	taf_delegate_msg_prio_high
} taf_delegate_msg_prio_t;

typedef enum {
	taf_delegate_async_msg_type_flowring_update,
	taf_delegate_async_msg_type_generic_message,
	taf_delegate_async_msg_type_enable_ts,
	taf_delegate_async_msg_type_memory,
	taf_delegate_async_msg_type_count
} taf_delegate_async_msg_type_t;

typedef enum {
	taf_delegate_sync_req_type_ping,		/* AAP/MAP ping request */
	taf_delegate_sync_req_type_release,		/* AAP requesting a packet release */
	taf_delegate_sync_req_type_generic_message,	/* AAP or MAP generic message */
	taf_delegate_sync_req_type_count
} taf_delegate_sync_req_type_t;

typedef enum {
	taf_delegate_generic_msg_type_remote_schedule,	/* Trigger remote scheduler */
	taf_delegate_generic_msg_type_eops_request,	/* End of pull set request */
	taf_delegate_generic_msg_type_eops_response,	/* End of pull set response */
	taf_delegate_generic_msg_type_data_block,	/* Remote (MAP) data block */
	taf_delegate_generic_msg_type_flow_control,	/* suspend/resume a flow */
	taf_delegate_generic_msg_type_get_map_dmaptr,	/* Ask MAP for its DMA pointers */
	taf_delegate_generic_msg_type_count
} taf_delegate_generic_msg_type_t;

typedef enum {
	taf_delegate_mlc_access_type_dma_rd,
	taf_delegate_mlc_access_type_count
} taf_delegate_mlc_access_type_t;

typedef enum {
	taf_delegate_rpc_state_unknown,		/* Link has not been verified yet */
	taf_delegate_rpc_state_disabled,	/* administratively disabled link, do not use */
	taf_delegate_rpc_state_up,		/* Link is up, peer is responding */
	taf_delegate_rpc_state_count		/* number of link states */
} taf_delegate_rpc_state_t;

typedef struct {
	uint8 type;				/* message type (set by layers above) */
	uint16 sched_index;
} taf_delegate_rpc_async_req_header_t;

#if CALL_DEBUG_ENABLED
typedef struct {
	uint32 count; /* number of times this function was called */
	intstats_val_t timings; /*  function processing times (min/avg/max) */
} taf_delegate_call_stats_t;

typedef enum {
	taf_delegate_call_type_db_update_full,
	taf_delegate_call_type_db_update_flow,
	taf_delegate_call_type_count
} taf_delegate_call_type_t;

#endif /* CALL_DEBUG_ENABLED */

#if TIMING_DEBUG_ENABLED

typedef struct {
	uint32 counts_tx; /* number of messages transmitted */
	uint32 counts_rx; /* number of messages received */
	uint32 errors_tx; /* number of message transmission errors */
	uint32 errors_rx; /* number of message processing errors */
	intstats_val_t timings_tx; /* req timings - tx (turnaround time) */
	intstats_val_t timings_rx; /* req timings - rx (processing time) */
} delegate_message_stats_t;

typedef struct {
	delegate_message_stats_t sync[taf_delegate_sync_req_type_count];
	delegate_message_stats_t generic[taf_delegate_generic_msg_type_count];
	delegate_message_stats_t async[taf_delegate_async_msg_type_count];
	delegate_message_stats_t mlc_access[taf_delegate_mlc_access_type_count];
	uint32 cache_misses;
	uint32 cache_hits;
} taf_delegate_rpc_stats_t;

#define DEBUG_STATS_INC(v)	do { (v) += 1; } while (0)
#define DEBUG_STATS_ADD(v, n)	do { (v) += (n); } while (0)

#else /* TIMING_DEBUG_ENABLED */

#define DEBUG_STATS_INC(v) /* nada */
#define DEBUG_STATS_ADD(v, n) /* nada */

#endif /* (TIMING_DEBUG_ENABLED) */

typedef struct {
	wlc_taf_delegate_info_t *delegate_info;	/* back link to taf delegate */
	wlc_taf_info_t* taf_info;
#if TAF_DELEGATE_MLC_DEBUG_ENABLED
	uint32	latest_request_id;
#endif
	mlo_link_id_t link_id;	/* The peer we are associated with (MLO ID, 0..3) */
	taf_delegate_rpc_state_t link_state;	/* link state */
	wlc_taf_delegate_rpc_sync_request_handler_t sync_handler_fn;
	wlc_taf_delegate_rpc_async_msg_handler_t async_msg_handler_fn;
#if TIMING_DEBUG_ENABLED
	taf_delegate_rpc_stats_t stats;
#endif /* (TIMING_DEBUG_ENABLED) */
} wlc_taf_delegate_rpc_info_t;

typedef uint16 map_flowid_t; /* a flow id (SCB/RSB identifier), as seen on the MAP */

typedef struct {
	uint16 maxflows;	/* max number of flows on the MAP */
	uint16 local_flowid[0];	/* array dimensioned by number of flows on the MAP */
} wlc_taf_delegate_flow_map_t;
#define TAF_DELEGATE_MAX_LINKS          MIN(((mlo_link_id_t)TAF_NUM_INSTANCE_ID), MLO_NUM_LINKID)

typedef struct {
	uint16 start_offset;	/* dma start offset in bytes */
	uint16 bytes;		/* number of bytes to dma */
} taf_delegate_dma_entry_t;

struct wlc_taf_delegate_info {
	wlc_info_t *wlc;		/* back link to wlc */
	wlc_taf_info_t* taf_info;
	uint32 options;			/* bitmask, see TAF_DELEGATE_OPTION_BIT_xxx */
#if TAF_DELEGATE_DEBUG_ENABLED
	uint32 debug_bits;		/* bitmask, see TAF_DELEGATE_DEBUG_BIT_xxx */
	uint32 error_count;		/* counts TAF_DELEGATE_ERROR() messages */
#endif /* (TAF_DELEGATE_DEBUG_ENABLED) */
	wlc_taf_delegate_rpc_info_t *link_info[TAF_DELEGATE_MAX_LINKS];
	wlc_taf_delegate_flow_map_t *flow_map;	/* MAP to AAP flowid, allocated on AAP only */
#if TIMING_DEBUG_ENABLED
	uint32 accum_mlc_sync_wait_time;
#endif /* TIMING_DEBUG_ENABLED */
#if CALL_DEBUG_ENABLED
	taf_delegate_call_stats_t calls[taf_delegate_call_type_count];
#endif
	taf_delegate_traffic_info_t *delegate_database; /* pulled from MAP to AAPs using DMA */
	haddr64_t delegate_database_map_ptr; /* On the AAP, holds the MAP memory DMA address */
	taf_delegate_dma_entry_t *delegate_database_dma_entry; /* dma entries for database pull */
	uint8  database_dma_entry_max_cnt; /* dma entries enough to pull full database table */
	uint8  database_dma_entry_cnt; /* number of dma entries populated */
	bool   update_database_dma_entries; /* update dma entries for database pull */
	uint16 delegate_database_cycle; /* AAP TAF cycle for which the traffic info is valid */
	map_flowid_t map_scb_first; /* first SCB number (flowid) on the MAP */
	uint16 map_scb_count; /* count of SCBs on the MAP */
#if defined(WDS_FREXP)
	map_flowid_t map_rsb_first; /* first RSB number on the MAP */
	uint16 map_rsb_count; /* count of RSBs on the MAP */
#endif
};

#define TDI_FROM_WLC(_wlc)	(_wlc)->taf_handle->delegate_info
#define TDI_FROM_TAF_INFO(_ti)	(_ti)->delegate_info

#define TAF_DELEGATE_LINK_INFO_P(tdi, lid) ({ \
	TAF_ASSERT(lid < TAF_DELEGATE_MAX_LINKS); \
	(lid < TAF_DELEGATE_MAX_LINKS) ? tdi->link_info[lid] : NULL; \
	})

#define TAF_DELEGATE_IS_DISABLED(tdi)	(!TAF_DELEGATE_IS_ENABLED(tdi))
#define TAF_DELEGATE_IS_ENABLED(tdi)	(TAB_ENABLED(tdi->taf_info) && MLO_ENAB((tdi)->wlc->pub))

#if CALL_DEBUG_ENABLED

static inline void
td_call_debug_stop(wlc_taf_delegate_info_t *tdi, uint32 *usecs, taf_delegate_call_type_t callid)
{
	*usecs = taf_timestamp(tdi->taf_info) - *usecs;

	TAF_ASSERT(callid < taf_delegate_call_type_count);

	if (callid < taf_delegate_call_type_count) {
		intstats_value_update(&tdi->calls[callid].timings, *usecs);
		tdi->calls[callid].count++;
	}
}

#define CALL_DEBUG_START(_tdi, _var) \
	uint32 (_var) = taf_timestamp((_tdi)->taf_info)

#define CALL_DEBUG_STOP(_tdi, _var, _msgid)  do { \
	td_call_debug_stop((_tdi), &(_var), (_msgid)); \
	} while (0)

#else
#define CALL_DEBUG_START(_tdi, _var)
#define CALL_DEBUG_STOP(_tdi, _var, _msgid)
#endif // CALL_DEBUG_ENABLED

#if TAF_DELEGATE_DEBUG_ENABLED

#define TAF_DELEGATE_DEBUG_BIT_PROXY (1 << 1)	/* MAP-side delegate functionality */
#define TAF_DELEGATE_DEBUG_BIT_SRC   (1 << 2)	/* AAP-side Traffic source functionality */
#define TAF_DELEGATE_DEBUG_BIT_LINK  (1 << 3)	/* AAP<->MAP communications (rpc functionality) */

#define TAF_DELEGATE_DEFAULT_DEBUG_BITS \
	(TAF_DELEGATE_DEBUG_BIT_PROXY | \
	TAF_DELEGATE_DEBUG_BIT_SRC)

#define TAF_DELEGATE_ERROR(tdi, s...) do { \
	tdi->error_count++; \
	WL_TAFERR(tdi->wlc, s); \
} while (0)

#define TAF_DELEGATE_DEBUG(tdi, s...) do { \
	if (tdi->debug_bits & TAF_DELEGATE_DEBUG_BIT_PROXY) { \
		WL_TAFF(tdi->wlc, s); \
	} \
} while (0)

#define TAF_LINK_DEBUG(tdli, s...) do { \
	if (tdli->delegate_info->debug_bits & TAF_DELEGATE_DEBUG_BIT_LINK) { \
		WL_TAFF(tdli->delegate_info->wlc, s); \
	} \
} while (0)

#define TAF_DELEGATE_SRC_DEBUG(tdi, s...) do { \
	if (tdi->debug_bits & TAF_DELEGATE_DEBUG_BIT_SRC) { \
		WL_TAFF(tdi->wlc, s); \
	} \
} while (0)

/* ...N is to switch off the message */
#define TAF_DELEGATE_SRC_DEBUGN(tdi, s...) do {} while (0)

/*
 * Debug functions.
 */
const char *wlc_taf_delegate_rpc_peer_name(mlo_link_id_t lid);
const char *wlc_taf_delegate_rpc_state_name(taf_delegate_rpc_state_t t);

#else

#define TAF_DELEGATE_ERROR(tdi, s...)		/* nada */
#define TAF_DELEGATE_DEBUG(tdi, s...)		/* nada */
#define TAF_LINK_DEBUG(tdi, s...)		/* nada */
#define TAF_DELEGATE_SRC_DEBUG(tdi, s...)	/* nada */
#define TAF_DELEGATE_SRC_DEBUGN(tdi, s...)	/* nada */

#endif /* (TAF_DELEGATE_DEBUG_ENABLED) */

void
wlc_taf_delegate_rpc_state_set(wlc_taf_delegate_rpc_handle_t h, taf_delegate_rpc_state_t newstate);

#endif /* defined TAF_DELEGATE_MODULE */

#endif /* ___TAF_DELEGATE_PRIV_H__ */
