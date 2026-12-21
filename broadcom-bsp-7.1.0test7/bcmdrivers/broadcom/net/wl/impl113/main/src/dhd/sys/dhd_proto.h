/*
 * Header file describing the internal (inter-module) DHD interfaces.
 *
 * Provides type definitions and function prototypes used to link the
 * DHD OS, bus, and protocol modules.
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
 * $Id: dhd_proto.h 878571 2026-09-04 18:37:18Z $
 */

#ifndef _dhd_proto_h_
#define _dhd_proto_h_

#include <dhdioctl.h>
#include <wlioctl.h>
#ifdef BCMPCIE
#include <dhd_flowring.h>
#endif

#define DEFAULT_IOCTL_RESP_TIMEOUT	12000
#ifndef IOCTL_RESP_TIMEOUT
#ifdef BCMQT
#define IOCTL_RESP_TIMEOUT  30000 /* In milli second */
#else
/* In milli second default value for Production FW */
#define IOCTL_RESP_TIMEOUT  DEFAULT_IOCTL_RESP_TIMEOUT
#endif /* BCMQT */
#endif /* IOCTL_RESP_TIMEOUT */

#ifndef MFG_IOCTL_RESP_TIMEOUT
#define MFG_IOCTL_RESP_TIMEOUT  20000  /* In milli second default value for MFG FW */
#endif /* MFG_IOCTL_RESP_TIMEOUT */

/*
 * when driver unloads during reboot there is a 30 second
 * budget so we reduce timeout so ioctl including retries
 * takes approximately 6 seconds.
 */
#define REBOOT_IOCTL_RESP_TIMEOUT	2000
#define IOCTL_DISABLE_TIMEOUT 0
/*
 * Exported from the dhd protocol module
 */

/* Linkage, sets prot link and updates hdrlen in pub */
extern int dhd_prot_attach(dhd_pub_t *dhdp);

/* Initializes the index block for dma'ing indices */
extern int dhd_prot_dma_indx_init(dhd_pub_t *dhdp, uint32 rw_index_sz,
	uint8 type, uint32 length);

/* Unlink, frees allocated protocol memory (including dhd_prot) */
extern void dhd_prot_detach(dhd_pub_t *dhdp);

/* Initialize protocol: sync w/dongle state.
 * Sets dongle media info (iswl, drv_version, mac address).
 */
extern int dhd_sync_with_dongle(dhd_pub_t *dhdp);

/* Protocol initialization needed for IOCTL/IOVAR path */
extern int dhd_prot_init(dhd_pub_t *dhd);

#ifdef WL_CSIMON_CUST_SENDUP
typedef int (* dhd_csimon_cb_t)(dhd_pub_t *dhd, void *buf, ssize_t len);
extern int dhd_csimon_cb_register(dhd_pub_t *dhd, dhd_csimon_cb_t cb);
#endif

#ifdef BCM_WCM
extern void dhd_prot_wcm_rd_idx_upd(dhd_pub_t *dhd, uint32 rd_idx);
extern int dhd_prot_wcm_init(dhd_pub_t *dhd);
extern int dhd_prot_wcm_fini(dhd_pub_t *dhd);
extern void dhd_prot_wcm_dump_state(dhd_pub_t *dhd, struct bcmstrbuf *b);
#endif

/* Stop protocol: sync w/dongle state. */
extern void dhd_prot_stop(dhd_pub_t *dhdp);

/* Add any protocol-specific data header.
 * Caller must reserve prot_hdrlen prepend space.
 */
extern void dhd_prot_hdrpush(dhd_pub_t *, int ifidx, void *txp);
extern uint dhd_prot_hdrlen(dhd_pub_t *, void *txp);

/* Use protocol to issue ioctl to dongle */
extern int dhd_prot_ioctl(dhd_pub_t *dhd, int ifidx, wl_ioctl_t * ioc, void * buf, int len);
extern void dhd_prot_ioctl_abort(dhd_pub_t *dhdp);

/** Sends an ioctl/iovar to the dongle */
extern int dhd_msgbuf_set_ioctl(dhd_pub_t *dhd, int ifidx, uint cmd, void *buf, uint len,
	uint8 action);

extern bool dhd_prot_ioctl_in_progress(dhd_pub_t * dhd);

/* Check for and handle local prot-specific iovar commands */
extern int dhd_prot_iovar_op(dhd_pub_t *dhdp, const char *name,
                             void *params, int plen, void *arg, int len, bool set);

/* Add prot dump output to a buffer */
extern void dhd_prot_dump(dhd_pub_t *dhdp, struct bcmstrbuf *strbuf);

/* Update local copy of dongle statistics */
extern void dhd_prot_dstats(dhd_pub_t *dhdp);

extern int dhd_ioctl(dhd_pub_t * dhd_pub, dhd_ioctl_t *ioc, void * buf, uint buflen);

extern int dhd_preinit_ioctls(dhd_pub_t *dhd);

#ifdef BCMPCIE
/* Initializes the ACWI messaging configuration requested by dongle */
extern int dhd_prot_preinit(dhd_pub_t *dhdp,
	bool use_haddr64, uint32 host_physaddrhi, /* 32bit host addressing config */
	uint16 rxcpln_dataoffet, uint8 max_rxcpln_rings,
	uint8 txpost_format, uint8 rxpost_format, /* legacy, cwi or acwi formats  */
	uint8 txcpln_format, uint8 rxcpln_format,
	uint32 flags);
extern bool dhd_prot_process_msgbuf_txcpl(dhd_pub_t *dhd, uint bound);
extern bool dhd_prot_process_msgbuf_rxcpl(dhd_pub_t *dhd, uint bound);
extern int dhd_prot_process_ctrlbuf(dhd_pub_t * dhd);
#ifdef BCM_PCAP
extern int dhd_prot_process_pcap_completion(dhd_pub_t * dhd);
int dhd_prot_pcap_init(dhd_pub_t *dhd);
#endif /* BCM_PCAP */
#ifdef BCM_HMO_EVENT_RING
extern int dhd_prot_d2h_hmo_event_ring_init(dhd_pub_t *dhdp);
extern int dhd_prot_process_hmo_event_completion(dhd_pub_t * dhd);
#endif /* BCM_HMO_EVENT_RING */
extern int dhdmsgbuf_lpbk_req(dhd_pub_t *dhd, uint len);
extern void dhd_prot_dma_rxoffset(dhd_pub_t *dhd, uint32 dma_rxoffset);
extern int dhd_prot_txdata(dhd_pub_t *dhd, void *p, uint8 ifidx);
extern int dhdmsgbuf_dmaxfer_req(dhd_pub_t *dhd, uint len, uint src_delay, uint dst_delay);
extern int dhd_prot_hme_init(dhd_pub_t *dhdp, uint32 tot_users);
extern int dhd_prot_hme_reset(dhd_pub_t *dhdp);
extern dhd_dma_buf_t * dhd_prot_hme_get_dma_buf(dhd_pub_t *dhd, uint32 user_id);
extern int dhd_prot_hme_get_buf_info(dhd_pub_t *dhdp, dhd_buf_info_t *buf_info, uint32 user_count);
extern void dhd_prot_hme_get_sgmt_buf_info(dhd_pub_t *dhdp, uint32 user_id,
	dhd_buf_info_t *sgmt_buf_info, uint16 sgmt_idx);
extern uint32 dhd_prot_hme_get_user_cnt(dhd_pub_t *dhdp);
extern uint8 dhd_prot_hme_get_sgmt_cnt(dhd_pub_t *dhdp, uint32 user_id);
extern void dhd_prot_flowrings_pool_release(dhd_pub_t *dhd,
	uint16 flowid, void *msgbuf_ring);
extern int dhd_prot_flow_ring_create(dhd_pub_t *dhd, flow_ring_node_t *flow_ring_node);
extern int dhd_prot_flow_ring_delete(dhd_pub_t *dhd, flow_ring_node_t *flow_ring_node);
extern int dhd_prot_flow_ring_flush(dhd_pub_t *dhd, flow_ring_node_t *flow_ring_node);
extern int dhd_prot_flow_ring_avail_space(dhd_pub_t *dhdp, flow_ring_node_t *flow_ring_node);
extern int dhd_prot_ringupd_dump(dhd_pub_t *dhd, struct bcmstrbuf *b);
extern uint32 dhd_prot_metadata_dbg_set(dhd_pub_t *dhd, bool val);
extern uint32 dhd_prot_metadata_dbg_get(dhd_pub_t *dhd);
extern uint32 dhd_prot_metadatalen_set(dhd_pub_t *dhd, uint32 val, bool rx);
extern uint32 dhd_prot_metadatalen_get(dhd_pub_t *dhd, bool rx);
extern void dhd_prot_print_flow_ring(dhd_pub_t *dhd, void *msgbuf_flow_info,
	struct bcmstrbuf *strbuf, const char * fmt);
extern uint16 dhd_msgbuf_get_max_items(dhd_pub_t *dhdp, uint16 flowid);
#ifdef BCMHWA
extern void dhd_prot_set_hwa_caps(dhd_pub_t *dhd, uint32 caps);
extern void dhd_prot_set_hwa_attributes(dhd_pub_t *dhd);
extern void dhd_prot_rxpost_upd(dhd_pub_t *dhd);
extern void dhd_prot_process_hwa_event(dhd_pub_t *dhd, uint32 reason);
#endif
extern void dhd_prot_print_info(dhd_pub_t *dhd, struct bcmstrbuf *strbuf);
extern void dhd_prot_update_txflowring(dhd_pub_t *dhdp, uint16 flow_id, void *msgring_info);
extern void dhd_prot_txdata_write_flush(dhd_pub_t *dhd, uint16 flow_id, bool in_lock);
extern uint32 dhd_prot_txp_threshold(dhd_pub_t *dhd, bool set, uint32 val);
extern void dhd_prot_reset(dhd_pub_t *dhd);
extern void dhd_msgbuf_watchdog(dhd_pub_t *dhd);
#if defined(BCM_ROUTER) && defined(DHD_USE_PERIM)
extern int dhd_prot_txqueue_flush(dhd_pub_t *dhd, void *flow_ring);
#endif /* BCM_ROUTER && DHD_USE_PERIM */
#ifdef DHD_LB
extern void dhd_lb_tx_compl_handler(unsigned long data);
extern void dhd_lb_rx_compl_handler(unsigned long data);
#endif /* DHD_LB */
/* CPUDBG DMA header dropped entry counts */
typedef struct cpudbg_dropcts {
	uint16 cpu0_drop_ct;
	uint16 cpu1_drop_ct;
	uint16 cpu2_drop_ct;
	uint16 cpu3_drop_ct;
} cpudbg_dropcts_t;

extern int dhd_prot_cpudbg_process_entries(dhd_pub_t *dhdp, int *entry_ct, uint32 **entry_p,
	bool d11dump, cpudbg_dropcts_t *dropcts);
extern char *dhd_prot_cpudbg_decode(dhd_pub_t *dhdp, wl_cpudbg_entry_t *cpudbg_entry,
	uint cpudbg_kconsole);
extern int dhd_prot_cpudbg_load_hmedata(dhd_pub_t *dhd);
#endif /* BCMPCIE */
/********************************
 * For version-string expansion *
 */
#if defined(BDC)
#define DHD_PROTOCOL "bdc"
#elif defined(CDC)
#define DHD_PROTOCOL "cdc"
#else
#define DHD_PROTOCOL "unknown"
#endif /* proto */

#if defined(BCM_DHD_RUNNER)
extern void dhd_prot_schedule_runner(dhd_pub_t *dhd);

#if defined(BCM_PCAP)
/* PCAP */
typedef struct pcap_pkt {
	void *data;
	union {
		uint16 flags;
		struct {
			uint8 sdu_flags:4;
			uint8 sdu_id:4;
			uint8 sdu_cnt:4;
			uint8 PAD:4;
		};
	};
	uint16 pkt_len;
	uint16 buf_len;
	uint16 data_offset;
	uint16 seq;
	uint8  buf_type;
} pcap_pkt_t;

/* PCAP RCH offset */
#define PCAP_RCH_OFFSET	10

extern void dhd_prot_runner_pcap_txcopy(dhd_pub_t *dhd, pcap_pkt_t *pkt);
extern void dhd_prot_runner_pcap_rxcopy(dhd_pub_t *dhd, pcap_pkt_t *pkt);
#endif /* BCM_PCAP */
#endif /* BCM_DHD_RUNNER */

/** CSI Monitor */
extern int dhd_csimon_dump(dhd_pub_t *dhd);
extern int dhd_csimon_watchdog(dhd_pub_t *dhd);
extern int dhd_proto_get_ringmem_info(dhd_pub_t *dhd, int ring_id, dhd_buf_info_t *ring_buf);

/** PCAP TAP */
extern int dhd_pcap_tap_watchdog(dhd_pub_t *dhdp);

/** Dump ranging CSI data to a file */
/* From wlc_ftm_hw.h. Shared with dhd_linux.c, which frees dhd->rngcsi_dump_buf
 * (sized RNGCSI_DUMP_DATA_LEN) after dhd_deferred_work_deinit().
 */
#define CIR_BFR_NUM_ENTRIES  16
#define CIR_BFR_ENTRY_SIZE   8192
#define RNGCSI_DUMP_DATA_LEN  (CIR_BFR_NUM_ENTRIES * CIR_BFR_ENTRY_SIZE)
extern int dhd_rngcsi_dump(dhd_pub_t *dhd, uint32 is_rsta);
extern void dhd_prot_runner_txstatus_process(dhd_pub_t *dhd, void* msg);
#endif /* _dhd_proto_h_ */
