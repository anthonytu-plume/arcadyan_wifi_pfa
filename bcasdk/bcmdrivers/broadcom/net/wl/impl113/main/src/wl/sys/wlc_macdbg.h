/*
 * MAC debug and print functions
 * Broadcom 802.11bang Networking Device Driver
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
 * $Id: wlc_macdbg.h 879746 2026-09-30 03:49:49Z $
 */
#ifndef WLC_MACDBG_H_
#define WLC_MACDBG_H_

#include <typedefs.h>
#include <wlc_types.h>
#include <wlioctl.h>

/* fatal reason code */
#define PSM_FATAL_ANY		0
#define PSM_FATAL_PSMWD		1
#define PSM_FATAL_SUSP		2
#define PSM_FATAL_WAKE		3
#define PSM_FATAL_TXSUFL	4
#define PSM_FATAL_PSMXWD	5
#define PSM_FATAL_TXSTUCK	6
#define PSM_FATAL_MLOWD		7
#define PSM_FATAL_LAST		8

#define PSMX_FATAL_ANY		0
#define PSMX_FATAL_PSMWD	1
#define PSMX_FATAL_SUSP		2
#define PSMX_FATAL_TXSTUCK	3
#define PSMX_FATAL_LAST		4

#define PSMR1_FATAL_ANY		0
#define PSMR1_FATAL_PSMWD	1
#define PSMR1_FATAL_SUSP	2
#define PSMR1_FATAL_TXSTUCK	3
#define PSMR1_FATAL_LAST	4

enum macdbg_psmwd_reason {
	WLC_MACDBG_PSMWD_AMPDU    = 0,	/* 0x0001 */
	WLC_MACDBG_PSMWD_TXBCN    = 1,	/* 0x0002 */
	WLC_MACDBG_PSMWD_MACSUSP  = 2,	/* 0x0004 */
	WLC_MACDBG_PSMWD_ULMU     = 3,	/* 0x0008 */
	WLC_MACDBG_PSMWD_PKTENG   = 4,	/* 0x0010 */
	WLC_MACDBG_PSMWD_DECERR   = 5,	/* 0x0020 */
	WLC_MACDBG_PSMWD_NOUPRS   = 6,	/* 0x0040 */
	WLC_MACDBG_PSMWD_PS_TO    = 7,	/* 0x0080 */
	WLC_MACDBG_PSMWD_BCNSCHED = 8,	/* 0x0100 */
	WLC_MACDBG_PSMWD_MQFAIL   = 9,	/* 0x0200 */
	WLC_MACDBG_PSMWD_TAF_WD1  = 10,	/* 0x0400 */
	WLC_MACDBG_PSMWD_TAF_WD2  = 11	/* 0x0800 */
};

// value in usec unit divided by 800msec window [%]
#define SCHED_IDLE_DIV 8000 // (N/800000)*100
#define SCHED_IDLE_LIST 8
#ifdef WL_UTRACE
#define UTRACE_SPTR_MASK 0xFFFE
#define T_UTRACE_BLK_STRT D11AC_WOWL_PSP_TPL_BASE
#define T_UTRACE_TPL_RAM_SIZE_BYTES (1024 * 4)
#define T_UTRACE_TPL_RAM_SIZE_BYTES_SHARED_MAC (512 * 3)
void wlc_utrace_capture_get(wlc_info_t *wlc, void *data, int length);
void wlc_utrace_init(wlc_info_t *wlc);
#endif /* WL_UTRACE */

/* attach/detach */
extern wlc_macdbg_info_t *wlc_macdbg_attach(wlc_info_t *wlc);
extern void wlc_macdbg_detach(wlc_macdbg_info_t *macdbg);

extern void wlc_dump_ucode_fatal(wlc_info_t *wlc, uint reason, struct bcmstrbuf *b);
void wlc_macdbg_bmac_smpl_capture_init(wlc_info_t *wlc);

/* catch any interrupts from psmx */
#if defined(WL_SMAC)
void wlc_dump_psmx_fatal(wlc_info_t *wlc, uint reason);
int wlc_ffq_assert(wlc_info_t *wlc, uint8 val);
int wlc_ffq_tsf_reset(wlc_info_t *wlc);
#endif /* WL_SMAC */

#ifdef DONGLEBUILD
#ifdef WLC_HOSTPMAC
void wlc_macdbg_hostpmac_event(wlc_info_t *wlc);
#endif /* HOSTPMAC */
#else
extern void wlc_macdbg_set_dumpname(wlc_info_t *wlc, const char *dumpname);
extern void wlc_macdbg_panic_dump(wlc_info_t *wlc);
#endif /* DONGLEBUILD */

#if defined(BCMDBG_DUMP_D11CNTS)
extern void wlc_macdbg_upd_d11cnts(wlc_info_t *wlc);
extern uint32 wlc_macdbg_get_some_cnts(wlc_info_t *wlc, char *name);
#else
#define wlc_macdbg_upd_d11cnts(wlc) do {} while (0)
#endif /* BCMDBG_DUMP_D11CNTS */

extern void wlc_dump_phytxerr(wlc_info_t *wlc, uint16 PhyErr);

/* enable frameid trace facility for internal/macdbg build */
#if defined(WL_MACDBG) && !defined(BCMQT) && defined(BCMDBG)
#define WLC_MACDBG_FRAMEID_TRACE
#define WLC_MACDBG_RXH_TRACE
#endif

#ifdef WLC_MACDBG_RXH_TRACE
void wlc_macdbg_trace_rxh(wlc_macdbg_info_t *macdbg, struct dot11_header *hdr, d11rxhdr_t *rxhdr);
#endif /* WLC_MACDBG_RXH_TRACE */

#ifdef WLC_MACDBG_FRAMEID_TRACE

void wlc_macdbg_frameid_trace_pkt(wlc_macdbg_info_t *macdbg, void *pkt, d11txhdr_t *txh,
	uint8 fifo, uint16 txFrameID, uint8 epoch, void *scb);
void wlc_macdbg_frameid_trace_excursion_pkt(wlc_macdbg_info_t *macdbg, void *pkt, uint8 fifo,
	void *scb);
void wlc_macdbg_frameid_trace_lmi(wlc_macdbg_info_t *macdbg, void *pkt, d11ulmu_txd_t *utxd);
#if defined(BCMHWA)
void wlc_macdbg_frameid_trace_pktmapid_upd(wlc_macdbg_info_t * macdbg, void *pkt);
#endif
void wlc_macdbg_frameid_trace_hist_cnt_dec(wlc_macdbg_info_t *macdbg);
void wlc_macdbg_frameid_trace_txs(wlc_macdbg_info_t *macdbg, void *pkt, wlc_txs_t *txs,
	wlc_txs_rtc_t *rtc);
void wlc_macdbg_frameid_trace_minfo_sts(wlc_macdbg_info_t *macdbg, void *pkt, uint16 ncons,
	uint16 frameid, d11txsts_t *d11txsts);
void wlc_macdbg_frameid_trace_sync_start(wlc_macdbg_info_t *macdbg);
void wlc_macdbg_frameid_trace_sync(wlc_macdbg_info_t *macdbg, void *pkt);
void wlc_macdbg_frameid_trace_dump(wlc_macdbg_info_t *macdbg, uint fifo);
#if defined(WLTAB)
void wlc_macdbg_frameid_trace_tab(wlc_macdbg_info_t *macdbg,
	d11tab_txd_t *tab_txd);
void wlc_macdbg_frameid_trace_tabsts(wlc_macdbg_info_t *macdbg,
	d11tab_txd_t *tab_txd, d11_tabsts_pkg16_t *tab_sts);
#endif /* WLTAB */

#elif !defined(TXS_LOG_DISABLED)

/* WL_TXS_LOG is compiled by default */
#define WL_TXS_LOG
/* tunable history length */
#ifndef WLC_UC_TXS_HIST_LEN
#define WLC_UC_TXS_HIST_LEN 10
#endif

/* configurable timestap option - off by default to save memory */
/* WLC_UC_TXS_TIMESTAMP */

#endif /* WLC_MACDBG_FRAMEID_TRACE */
#ifdef BCMDBG
extern void wlc_macdbg_dtrace_log_txs(wlc_macdbg_info_t *macdbg, struct scb *scb,
	ratespec_t *txrspec, wlc_txs_t *txs, wlc_txs_rtc_t *rtc);
extern void wlc_macdbg_dtrace_log_txd(wlc_macdbg_info_t *macdbg, struct scb *scb,
	ratespec_t *txrspec, d11txh_rev128_t *txh);
extern void wlc_macdbg_dtrace_log_txr(wlc_macdbg_info_t *macdbg, struct scb *scb,
	uint16 link_idx, d11ratemem_entry_t *rate);
extern void wlc_macdbg_dtrace_log_str(wlc_macdbg_info_t *macdbg, struct scb *scb,
	const char *format, ...);
extern void wlc_macdbg_dtrace_log_ps(wlc_macdbg_info_t *macdbg, struct scb *scb,
	const char *format, ...);
extern int wlc_macdbg_psmwd_trigger(wlc_macdbg_info_t *macdbg, uint16 reason);
extern void wlc_macdbg_psmwd_trigger_int(wlc_info_t *wlc);
extern void wlc_macdbg_decerr_print_rxh(wlc_macdbg_info_t *macdbg, wlc_d11rxhdr_t *wrxh,
	d11rxhdr_t * rxh, const char *caller, int line, int err);
extern void wlc_macdbg_dtrace_log_utxs(wlc_macdbg_info_t *macdbg, struct scb *scb,
	wlc_txs_t *txs, wlc_txs_rtc_t *rtc);
extern void wlc_macdbg_dtrace_log_utxd(wlc_macdbg_info_t *macdbg, struct scb *scb,
	d11ulmu_txd_t *utxd);
extern void wlc_macdbg_dtrace_log_rtsel(wlc_macdbg_info_t *macdbg, struct scb *scb,
	uint32 tag, int count, ...);
extern void wlc_macdbg_txs_ppdu_info(wlc_macdbg_info_t *macdbg, wlc_txs_t* txs,
	wlc_txs_rtc_t *rtc);
extern void wlc_macdbg_txs_ulmu_info(wlc_macdbg_info_t *macdbg, wlc_txs_rtc_t *rtc);
#else /* BCMDBG */
#define wlc_macdbg_dtrace_log_txs(a, b, c, d, e) do {} while (0)
#define wlc_macdbg_dtrace_log_txd(a, b, c, d) do {} while (0)
#define wlc_macdbg_dtrace_log_txr(a, b, c, d) do {} while (0)
#define wlc_macdbg_dtrace_log_str(a, b, c, ...) do {} while (0)
#define wlc_macdbg_dtrace_log_ps(a, b, c, ...) do {} while (0)
#define wlc_macdbg_psmwd_trigger(a, b) do {} while (0)
#define wlc_macdbg_psmwd_trigger_int(a) do {} while (0)
#define wlc_macdbg_decerr_print_rxh(a, b, c, d, e, f) do {} while (0)
#define wlc_macdbg_dtrace_log_utxs(a, b, c, d) do {} while (0)
#define wlc_macdbg_dtrace_log_utxd(a, b, c) do {} while (0)
#define wlc_macdbg_dtrace_log_rtsel(a, b, c, d, ...)
#define wlc_macdbg_txs_ppdu_info(a, b, c)
#define wlc_macdbg_txs_ulmu_info(a, b);
#endif /* BCMDBG */

extern struct bcmstrbuf *wlc_macdbg_get_dmadump_bstr(wlc_info_t *wlc);
extern void    wlc_macdbg_dump_misc(wlc_info_t *wlc, bool dump_dma, struct bcmstrbuf *b);
#if defined(BCMDBG) || defined(WL_MACDBG)
extern void    wlc_macdbg_dump_dma(wlc_info_t *wlc);
#ifdef WL_MLO
extern void wlc_macdbg_trace_emlomn(wlc_macdbg_info_t *macdbg, struct scb *scb,
	uint8 link_id, uint8 eml_bitmap, uint8 link_bitmap, uint8 tid_bitmap,
	bool pmi, uint32 tsf);
#endif /* WL_MLO */
#else
#define wlc_macdbg_dump_dma(a) NULL
#endif

#if defined(BCMDBG) || defined(BCMDBG_AMPDU) || defined(BCMDBG_TXSTALL) || \
	defined(WL_DP_DBG)
struct mac_dbg {
	uint16 txallfrm;
	uint16 txbcn;
	uint16 txrts;
	uint16 rxcts;
	uint16 rsptmout;
	uint16 rxstrt;
	uint16 glitch;
	uint32 txop;
	uint16 txtrig;
};

/* offset of cntmember by sizeof(uint32) from the first cnt variable. */
#define NUM_MCST_IN_MAC_DBG_T 7
static const uint8 mac_dbg_t_to_macstat_t[NUM_MCST_IN_MAC_DBG_T] = {
	MCSTOFF_TXFRAME,
	MCSTOFF_TXBCNFRM,
	MCSTOFF_TXRTSFRM,
	MCSTOFF_RXCTSUCAST,
	MCSTOFF_RXRSPTMOUT,
	MCSTOFF_RXSTRT,
	MCSTOFF_RXCRSGLITCH
};
#endif

#if defined(CPUDBG_XFER)
/* CPUDBG DMA header dropped entry counts */
typedef struct cpudbg_dropcts {
	uint16 cpu0_drop_ct;
	uint16 cpu1_drop_ct;
	uint16 cpu2_drop_ct;
	uint16 cpu3_drop_ct;
} cpudbg_dropcts_t;

extern wlc_cpudbg_xfer_info_t * wlc_macdbg_cpudbg_xfer_attach(wlc_info_t *wlc);
extern void   wlc_macdbg_cpudbg_xfer_detach(wlc_cpudbg_xfer_info_t *cpudbg_xfer);
extern int    wlc_macdbg_cpudbg_xfer_init(wlc_cpudbg_xfer_info_t *cpudbg_xfer);
extern int    wlc_macdbg_cpudbg_strs_sync(wlc_info_t *wlc);
extern void   wlc_macdbg_cpudbg_xfer_intr_control(wlc_info_t *wlc, bool enable);
extern void   wlc_macdbg_cpudbg_xfer_hw_disable(wlc_info_t *wlc);
extern void   wlc_macdbg_cpudbg_update_shmx(wlc_info_t *wlc);
extern void   wlc_macdbg_cpudbg_xfer_wridx_update(wlc_cpudbg_xfer_info_t *cpudbg_xfer,
	bool lmac_fault);
#if !defined(DONGLEBUILD)
extern char  *wlc_macdbg_cpudbg_decode(wlc_info_t *wlc, wl_cpudbg_entry_t *cpudbg_entry,
	uint cpudbg_kconsole);
extern int    wlc_macdbg_cpudbg_process_entries(wlc_info_t *wlc, int *entry_ct, uint32 **entry_p,
	bool d11dump, cpudbg_dropcts_t *dropcts);
extern uint   wlc_macdbg_cpudbg_si_flag(wlc_info_t *wlc);
extern void   wlc_macdbg_cpudbg_updt_rdidx(wlc_info_t *wlc);
#endif /* !defined(DONGLEBUILD) */
#endif /* CPUDBG_XFER */

#ifdef BCM_HMO_MACDBG
extern int	wlc_macdbg_link_hme(wlc_info_t *wlc);
#endif /* BCM_HMO_MACDBG */

#if defined(BCMDBG_DUMP_D11CNTS) && defined(WLCNT) && defined(WL_LSAD)
extern int wlc_get_lsa_mac_cnts(wlc_info_t *wlc, uint16 *cnt_txth, uint16 *cnt_schp);
#endif /* BCMDBG_DUMP_D11CNTS && WLCNT && WL_LSAD */

#ifdef WL_MLO
extern enum mlo_err_reason_e wlc_macdbg_pmsx_mlo_err_reason(wlc_info_t *wlc, char **str_err_reason);
#endif /* WL_MLO */

#if defined(BCMDBG) && defined(WL_MLO)
void wlc_macdbg_upd_ncons_lat_hist(wlc_info_t *wlc, d11txsts_t *d11txsts, uint16 ac,
	uint32 enqts, uint32 cur_tsf, bool mlo);
void wlc_macdbg_upd_ratesel_lat_hist(wlc_info_t *wlc, d11txsts_t *d11txsts, uint16 ac, bool mlo);
#endif /* BCMDBG && WL_MLO */

#if defined(WL_DBW)
extern void wlc_macdbg_dynbw_mcsthresh_set(wlc_info_t *wlc);
#endif

#if defined(WL_SMAC) && !defined(DONGLEBUILD)
struct bcm_dump_context;
int wlc_macdbg_lmacreg_collect(wlc_info_t *wlc, const char *name, struct bcm_dump_context *dump);
#endif

#if defined(BCMDBG) && defined(CONFIG_BCM_TINY_KCORE)
void wlc_macdbg_add_dma_to_tkcore(wlc_info_t *wlc);
#endif /* BCMDBG && CONFIG_BCM_TINY_KCORE */
#if defined(BCMHWA)
void wlc_macdbg_hwa_fatal_error(wlc_info_t *wlc);
#endif

#ifdef NOT_YET /* manually compile in when necessary */
#define WL_DPRINT(x)	wlc_macdbg_dtrace_log_str x
#else
#define WL_DPRINT(x) do {} while (0)
#endif

#define TXERR_WD_SHIFT 15
#define PRINT_PHYTXERR(wlc, buf) \
	bcm_bprintf_ex(buf, "txerr mac %04x phy %04x %04x %04x tst %02x dur %04x\n" \
	"pctlen %04x pctls %04x %04x %04x %04x %04x %04x\n" \
	"plcp %04x %04x || %04x %04x %04x || %04x %04x || %02x\n" \
	"ehtsig %04x %04x|| %04x %04x %04x %04x\n" \
	"txbyte %04x %04x unflsts %04x usr %04x\n" \
	"phytxerrcode %04x phytxerrpktproc %04x\n", \
	wlc_read_shm(wlc, M_TXERR_NOWRITE(wlc)), \
	wlc_read_shm(wlc, M_TXERR_PHYSTS(wlc)), \
	wlc_read_shm(wlc, M_TXERR_REASON0(wlc)), \
	wlc_read_shm(wlc, M_TXERR_REASON1(wlc)), \
	wlc_read_shm(wlc, M_TXERR_CTXTST(wlc)), \
	wlc_read_shm(wlc, M_TXERR_TXDUR(wlc)), \
	wlc_read_shm(wlc, M_TXERR_PCTLEN(wlc)), \
	wlc_read_shm(wlc, M_TXERR_PCTL0(wlc)), \
	wlc_read_shm(wlc, M_TXERR_PCTL1(wlc)), \
	wlc_read_shm(wlc, M_TXERR_PCTL2(wlc)), \
	wlc_read_shm(wlc, M_TXERR_PCTL4(wlc)), \
	wlc_read_shm(wlc, M_TXERR_PCTL9(wlc)), \
	wlc_read_shm(wlc, M_TXERR_PCTL10(wlc)), \
	wlc_read_shm(wlc, M_TXERR_LSIG0(wlc)), \
	wlc_read_shm(wlc, M_TXERR_LSIG1(wlc)), \
	wlc_read_shm(wlc, M_TXERR_PLCP0(wlc)), \
	wlc_read_shm(wlc, M_TXERR_PLCP1(wlc)), \
	wlc_read_shm(wlc, M_TXERR_PLCP2(wlc)), \
	wlc_read_shm(wlc, M_TXERR_SIGB0(wlc)), \
	wlc_read_shm(wlc, M_TXERR_SIGB1(wlc)), \
	wlc_read_shm(wlc, M_TXERR_CCLEN(wlc)), \
	wlc->pub->corerev >= 134 ? wlc_read_shm(wlc, M_TXERR_EHTLSIG0(wlc)) : 0, \
	wlc->pub->corerev >= 134 ? wlc_read_shm(wlc, M_TXERR_EHTLSIG1(wlc)) : 0, \
	wlc->pub->corerev >= 134 ? wlc_read_shm(wlc, M_TXERR_EHTUSIG0(wlc)) : 0, \
	wlc->pub->corerev >= 134 ? wlc_read_shm(wlc, M_TXERR_EHTUSIG1(wlc)) : 0, \
	wlc->pub->corerev >= 134 ? wlc_read_shm(wlc, M_TXERR_EHTUSIG2(wlc)) : 0, \
	wlc->pub->corerev >= 134 ? wlc_read_shm(wlc, M_TXERR_EHTUSIG3(wlc)) : 0, \
	wlc_read_shm(wlc, M_TXERR_TXBYTES_L(wlc)), \
	wlc_read_shm(wlc, M_TXERR_TXBYTES_H(wlc)), \
	wlc_read_shm(wlc, M_TXERR_UNFLSTS(wlc)), \
	wlc_read_shm(wlc, M_TXERR_USR(wlc)), \
	wlc->pub->corerev >= 134 ? wlc_read_shm(wlc, M_TXERR_ERRCODE(wlc)) : 0, \
	wlc->pub->corerev >= 134 ? wlc_read_shm(wlc, M_TXERR_PKTPROC_ST(wlc)) : 0);
#endif /* WLC_MACDBG_H_ */
