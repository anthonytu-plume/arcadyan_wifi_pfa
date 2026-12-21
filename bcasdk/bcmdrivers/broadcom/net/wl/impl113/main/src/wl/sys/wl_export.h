/*
 * Required functions exported by the port-specific (os-dependent) driver
 * to common (os-independent) driver code.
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
 * $Id: wl_export.h 879349 2026-09-21 08:19:32Z $
 */

#ifndef _wl_export_h_
#define _wl_export_h_

/* misc callbacks */
struct wl_info;
struct wl_if;
struct wlc_if;
struct wlc_event;
struct timer;
struct wl_rxsts;
struct wl_txsts;
struct rxcpl_info;

#if defined(WL_CFG80211) && defined(BCM_WCM)
/* NIC-side wcm_init_params_t::vendor_event_fn glue -- see wl_linux.c. */
extern int wl_send_wcm_meta_vendor_event(struct wl_info *wl, const void *data, int len);
#endif /* WL_CFG80211 && BCM_WCM */

extern void wl_init(struct wl_info *wl);
extern void wl_reset(struct wl_info *wl);
extern void wl_lock(struct wl_info *wl);
extern void wl_unlock(struct wl_info *wl, bool tmp);
extern void wl_intrson(struct wl_info *wl);
extern bool wl_intrsoff(struct wl_info *wl);
extern void wl_intrsrestore(struct wl_info *wl, bool saved);
extern bool wl_intrs_enabled(struct wl_info *wl);
extern int wl_up(struct wl_info *wl);
extern void wl_down(struct wl_info *wl);
extern bool is_wl_reschedule(struct wl_info *wl);
extern void wl_dump_ver(struct wl_info *wl, struct bcmstrbuf *b);
extern void wl_txflowcontrol(struct wl_info *wl, struct wl_if *wlif, bool state, int prio);
extern void wl_set_copycount_bytes(struct wl_info *wl, uint16 copycount,
	uint16 d11rxoffset);
#if defined(WL_MONITOR) && !defined(WL_MONITOR_DISABLED)
extern void wl_set_monitor_mode(struct wl_info *wl, uint32  monitor_mode);
#endif /* WL_MONITOR && WL_MONITOR_DISABLED */
#if defined(linux)
extern void wl_reset_dump_signature(struct wl_info *wl);
extern int  wl_exec_or_sched_macdbg_dump(struct wl_info *wl, bool force_async);
extern void wl_sched_dtrace(struct wl_info *wl, uint8 *event_data, uint16 datalen);
#else
#define wl_reset_dump_signature(a);
#define wl_sched_dtrace(a, b, c)
#endif /* linux */
#ifdef BCMPCIEDEV
extern void wl_scb_flow_ring_delink(struct wl_info *wl, uint16 flowid);
#endif

#if defined(linux) && defined(CPUDBG_XFER) && defined(BCMDRIVER)
extern uint32 mac_cpudbg_config;
extern uint32 mac_cpudbg_msglevel[];
extern int wl_cpudbg_write_entry(struct wl_info *wl, uint32 *entry_p, uint32 *written,
	struct file *fp, struct bcmstrbuf *b, uint32 entry0_ts);
extern uint32 wl_cpudbg_write_entries(struct wl_info *wl, struct file *fp, struct bcmstrbuf *b,
	uint32 *skipped);
extern void *wl_cpudbg_fileopen(struct wl_info *wl);
extern void wl_cpudbg_fileclose(void *fp);
extern void wl_sched_cpudbg(struct wl_info *wl);
extern int wl_cpudbg_kconsole_get(uint32 *kconsole);
extern int wl_cpudbg_kconsole_set(uint32 kconsole);
extern void wl_cpudbg_load_params(void);
#else
#define wl_cpudbg_write_entry(wl, entry_p, written, fp, b, entry_ts) 0
#define wl_cpudbg_write_entries(wl, fp, b, skipped) 0
#define wl_cpudbg_fileopen(wl) NULL
#define wl_cpudbg_fileclose(fp)
#define wl_sched_cpudbg(a)
#define wl_cpudbg_kconsole_get(a) BCME_UNSUPPORTED
#define wl_cpudbg_kconsole_set(a) BCME_UNSUPPORTED
#define wl_cpudbg_load_params()
#endif /* defined(linux) && defined(CPUDBG_XFER) && defined(BCMDRIVER) */

/* data receive and interface management functions */
extern void wl_sendup(struct wl_info *wl, struct wl_if *wlif, void *p, int numpkt);
extern void wl_sendup_event(struct wl_info *wl, struct wl_if *wlif, void *pkt);
extern void wl_event(struct wl_info *wl, char *ifname, struct wlc_event *e);
extern void wl_event_sync(struct wl_info *wl, char *ifname, struct wlc_event *e);

/* interface manipulation functions */
extern char *wl_ifname(struct wl_info *wl, struct wl_if *wlif);
extern struct wl_if *wl_add_if(struct wl_info *wl, struct wlc_if* wlcif, uint unit,
	struct ether_addr *remote);
extern void wl_del_if(struct wl_info *wl, struct wl_if *wlif);
extern bool wl_max_if_reached(struct wl_info *wl);

/* contexts in wlif structure. Currently following are valid */
#define IFCTX_NDI	1
#define IFCTX_NETDEV	2
extern void *wl_get_ifctx(struct wl_info *wl, int ctx_id, struct wl_if *wlif);

/* monitor mode functions */
extern void wl_monitor(struct wl_info *wl, struct wl_rxsts *rxsts, void *p);
extern int wl_set_monitor(struct wl_info *wl, int val);

#ifdef BCMMLC
#ifdef BCM_ROUTER
int wl_pcie_bus_bridge_init(struct wl_info *wl);
int wl_pcie_bus_bridge_deinit(struct wl_info *wl);
#endif /* BCM_ROUTER */
#endif /* BCMMLC */

#ifdef LINUX_CRYPTO
struct wlc_key_info;
extern int wl_tkip_miccheck(struct wl_info *wl, void *p, int hdr_len, bool group_key, int id);
extern int wl_tkip_micadd(struct wl_info *wl, void *p, int hdr_len);
extern int wl_tkip_encrypt(struct wl_info *wl, void *p, int hdr_len);
extern int wl_tkip_decrypt(struct wl_info *wl, void *p, int hdr_len, bool group_key);
extern void wl_tkip_printstats(struct wl_info *wl, bool group_key);
extern int wl_tkip_keyset(struct wl_info *wl, const struct wlc_key_info *key_info,
	const uint8 *key_data, size_t key_len, const uint8 *rx_seq, size_t rx_seq_len);
#endif /* LINUX_CRYPTO */

#ifdef DONGLEBUILD
extern int wl_busioctl(struct wl_info *wl, uint32 cmd, void *buf, int len, int *used,
	int *needed, int set);
extern void wl_isucodereclaimed(uint8 *value);
extern void wl_reclaim(void);
extern void wl_reclaim_postattach(void);
extern void wl_indicate_maccore_state(struct wl_info *wl, uint8 state);
extern void wl_rxcpl_info_list_enqueue(struct wl_info *wl, struct rxcpl_info *rxcpl_info);
extern void wl_flush_rxcpl_info_list(struct wl_info *wl);
extern void wl_rxcmpl_fast(struct wl_info *wl, void *p);
extern void wl_inform_additional_buffers(struct wl_info *wl, uint16 buf_cnts);
#else /* ! DONGLEBUILD */
#define wl_indicate_maccore_state(a, b) do { } while (0)
#define wl_flush_rxcpl_info_list(a)	do { } while (0)
#define wl_inform_additional_buffers(a, b) do { } while (0)
#endif /* DONGLEBUILD */

extern bool wl_flush_queues(struct wl_info *wl);
extern int wl_fatal_error(void * wl, int rc);
#ifndef DONGLEBUILD
extern void wl_save_all_cpu_state(void);
#else
#define wl_save_all_cpu_state()	do {} while (0)
#endif

void *wl_create_fwdpkt(struct wl_info *wl, void *p, struct wl_if *wlif);

#ifdef HEALTH_CHECK

typedef int (*wl_health_check_fn)(uint8 *buffer, uint16 length, void *context,
		int16 *bytes_written);
typedef int (*health_check_event_mask_fn)(void *context, bool get, uint32 *evt_bits);

typedef struct health_check_info health_check_info_t;
typedef struct health_check_client_info health_check_client_info_t;

#endif /* HEALTH_CHECK */

extern void wl_bus_taf_scheduler_config(struct wl_info *wl, bool taf_enable);
#ifdef WLSQS
extern void wl_sqs_stride_resume(struct wl_info *wl);
#endif /* WLSQS */
#ifdef WL_MLO
extern int wl_mlo_aap_handle_bcmc(struct wl_info *wl, void *bcmc_xmit_msg);
extern int wl_mlo_map_handle_bcmc(struct wl_info *wl, struct wl_if *wlif,
	uint8 mld_unit, void *sdu);
extern void wl_mlo_sched_bh(struct wl_info *wl, bool is_halt);
#endif /* WL_MLO */
#if defined(WLCFP)
extern void wl_cfp_sendup(struct wl_info *wl, struct wl_if *wlif, void *pkt,
	uint16 flowid, uint32 *msdu_cnt);
#endif /* WLCFP */
extern int wl_macdbg_taftrace_dump(struct wl_info *wl, char* buf, uint32 buf_len, bool append);
extern void wl_bus_bts_enable_config(struct wl_info *wl, bool bts_enable);
#if defined(WL_MSGBUF)
extern int wl_flowring_node_pre_cleanup(struct wl_info *wl, uint16 flowid);
extern void wl_flowring_interface_role_update(struct wl_info *wl, uint8 ifindex,
	uint8 op, uint8 role);
extern void wl_flowring_interface_link_status_update(struct wl_info *wl,
	struct wl_if *wlif, bool isup);
extern int wl_msgbuf_tx_enq_and_schedule(struct wl_info *wl, void *pkt);
extern int wl_flowring_flowid_update(struct wl_info *wl, struct wl_if *wlif,
	uint8 prio, void *pkt);
#endif /* WL_MSGBUF */

/* CSIMON netlink cleanup APIs */
#if !defined(DONGLEBUILD) && !defined(CSIMON_FILE_BUILD)
extern void *wl_netlink_cleanup_init(void *wl);
extern int wl_netlink_cleanup_schedule(void *ctx, void *wl, void *nl_sock, int nl_sock_id);
extern void wl_netlink_cleanup_free(void *ctx, void *wl);
#endif /* !DONGLEBUILD && !CSIMON_FILE_BUILD */

#endif	/* _wl_export_h_ */
