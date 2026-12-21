/*
 * HND Packet Pager packet operation primitives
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
 * $Id: hnd_pp_pkt.h 880313 2026-10-09 10:28:24Z $
 */

#ifndef _hnd_pp_pkt_h_
#define _hnd_pp_pkt_h_

#include <typedefs.h>
#include <osl_decl.h>
#include <hnd_pp_lbuf.h>
#include <hnd_pktid.h>

/* the largest reasonable packet buffer driver uses for ethernet MTU */
#define	PKTBUFSZ	(MAXPKTBUFSZ - LBUFSZ)        /**< per packet, in [bytes] */
#define	PKTFRAGSZ	(MAXPKTFRAGSZ - LBUFFRAGSZ)   /**< per packet, in [bytes] */
#define	PKTRXFRAGSZ	(MAXPKTRXFRAGSZ - LBUFFRAGSZ) /**< per packet, in [bytes] */

#define PKT_HEADROOM_DEFAULT 0

#include <hwa_export.h>

/* packet primitives */
#define HND_PKT_GET(osh, len, send) \
	((void *)hnd_pkt_get((osh), (len), (send), FALSE))
#define PKTGETHEADER(osh, data, size, lbuf_type) \
	(void *)hnd_pkt_get_header((osh), (data), (size), lbuf_type)
#define PKTDUP(osh, p) \
	hnd_pkt_dup((osh), (p))
#define PKTFRMNATIVE(osh, lb) \
	((void *)(hnd_pkt_frmnative((osh), (lb))))
#define PKTLIST_DUMP(osh, buf)		BCM_REFERENCE(osh)
/** len: [nbytes] to allocate in dongle memory */
#define PKTGETLF(osh, len, send, lbuf_type)	\
	(void *)hnd_pkt_alloc(osh, len, lbuf_type)
/** allocates packet in dongle/virtual memory. len: [nbytes] to allocate. */
#define PKTGET(osh, len, send)		(void *)hnd_pkt_get(osh, len, send, send)
#define PKTALLOC(osh, len, lbuf_type) \
	(void *)hnd_pkt_alloc(osh, len, lbuf_type)

#define PKTSWAPD11BUF(osh, p)	(BCME_OK)
/* PULL size of data to reset len */
#define PKTBUFFREE(osh, p)	lfbufpool_free_buf(osh, p)
#define PKTBUFEARLYFREE(osh, p)	lfbufpool_early_free_buf(osh, p)
void lfbufpool_early_free_buf(osl_t *osh, void *p);
void lfbufpool_free_buf(osl_t *osh, void *p);
#define PKTBINDD11BUF(osh, p)		(BCME_OK)

#define PKTFREE(osh, p, send)	hnd_pkt_free(osh, p, send)
#define PKTTONATIVE(osh, p)	((struct lbuf *)(hnd_pkt_tonative((osh), (p))))
#if defined(HNDPQP) && !defined(HWA_PKTPGR_PQP)
#define PQP_PKTFREE(osh, p)	hnd_pqp_pkt_free(osh, p)
#endif /* HNDPQP  && !HWA_PKTPGR_PQP */
#define MGMT_PKTFREE(osh, p)	hnd_mgmt_pkt_free(osh, p)
#define PKTPUT(osh, p)		hnd_pkt_put(osh, p)
#define	PKTDATA(osh, lb)	({BCM_REFERENCE(osh); LBP(lb)->control.data;})
#define	PKTSETDATA(osh, lb, x)	({BCM_REFERENCE(osh); LBP(lb)->control.data = ((uchar *)x);})
#define PKTADJDATA(osh, lb, buf, sz, h) \
	({BCM_REFERENCE(osh); lb_adj_data(LBP(lb), buf, sz, h);})

#define	PKTLEN(osh, lb)			({BCM_REFERENCE(osh); LBP(lb)->control.len;})
#define	PKTHEAD(osh, lb)		({BCM_REFERENCE(osh); LB_HEAD(LBP(lb));})
#define	PKTEND(osh, lb)			({BCM_REFERENCE(osh); LB_END(LBP(lb));})
#define	PKTHEADROOM(osh, lb) \
	({BCM_REFERENCE(osh); (LBP(lb)->control.data - lb_head(LBP(lb)));})
#define	PKTTAILROOM(osh, lb) \
	({ \
	BCM_REFERENCE(osh); \
	(lb_end(LBP(lb)) - (LBP(lb)->control.data + LBP(lb)->control.len)); \
	})
#define	PKTSETLEN(osh, lb, len)		({BCM_REFERENCE(osh); lb_setlen(LBP(lb), (len));})
#define	PKTPUSH(osh, lb, bytes)		({BCM_REFERENCE(osh); lb_push(LBP(lb), (bytes));})
#define	PKTPULL(osh, lb, bytes)		({BCM_REFERENCE(osh); lb_pull(LBP(lb), (bytes));})
#define	PKTTAG(lb)			((void *)(&(LBP(lb))->pkttag))
#define PKTTAGCLR(lb)			lb_clear_pkttag(LBP(lb))
/* PKTPRIO save priority in control.flags */
#define	PKTPRIO(lb)			lb_pri(LBP(lb))
#define	PKTSETPRIO(lb, x)		lb_setpri(LBP(lb), (x))
#define PKTSHARED(lb)			(lb_isclone(LBP(lb)))
#define PKTALLOCED(osh)			(((osl_t *)osh)->cmn->pktalloced)
#define PKTALLOCED_PERSISTENTLY(osh)	(((osl_t *)osh)->cmn->persistently)
#define PKTALLOCED_PERSISTENTLY_INC(osh, cnt)	(((osl_t *)osh)->cmn->persistently += (cnt))
#define PKTALLOCED_PERSISTENTLY_DEC(osh, cnt)	(((osl_t *)osh)->cmn->persistently -= (cnt))

/* message trace primitives */
#define PKTMSGTRACE(lb)			lb_msgtrace(LBP(lb))
#define PKTSETMSGTRACE(lb, x)		lb_setmsgtrace(LBP(lb), (x))

#define PKTDATAOFFSET(lb)		lb_dataoff(LBP(lb))
#define PKTSETDATAOFFSET(lb, dataOff)	lb_setdataoff(LBP(lb), dataOff)

#define PKTPTR(lb)			(lb)
#define PKTID(lb)			({BCM_REFERENCE(lb); 0;})
#define PKTSETID(lb, id)		({BCM_REFERENCE(lb); BCM_REFERENCE(id);})
#define	PKTNEXT(osh, lb)		({BCM_REFERENCE(osh); LBP(lb)->control.next;})
#define	PKTSETNEXT(osh, lb, x)		({BCM_REFERENCE(osh); (LBP(lb)->control.next = LBP(x));})
#define	PKTLINK(lb)			(LBP(lb)->control.link)
#define	PKTSETLINK(lb, x)		(LBP(lb)->control.link = LBP(x))
#define PKTFREELIST(lb)			PKTLINK(lb)
#define PKTSETFREELIST(lb, x)		PKTSETLINK((lb), (x))

/* packet pool */
#define PKTSETPOOL(osh, lb, x, y) \
	({BCM_REFERENCE(osh); lb_setpool(LBP(lb), (x), (y));})
#define PKTSETPOOL_TX(osh, lb, x, y) \
	({BCM_REFERENCE(osh); lb_setpool_tx(LBP(lb), (x), (y));})
#define PKTSETPOOL_RX(osh, lb, x, y) \
	({BCM_REFERENCE(osh); lb_setpool_rx(LBP(lb), (x), (y));})
#define PKTPOOL(osh, lb)		({BCM_REFERENCE(osh); lb_pool(LBP(lb));})
#ifdef BCMDBG_POOL
#define PKTPOOLSTATE(lb)		lb_poolstate(LBP(lb))
#define PKTPOOLSETSTATE(lb, s)		lb_setpoolstate(LBP(lb), (s))
#endif

#define PKTALTINTF(lb)			lb_altinterface(LBP(lb))
#define PKTSETALTINTF(lb, x)		lb_setaltinterface(LBP(lb), (x))

#define PKTDMAIDX(osh, lb)		({BCM_REFERENCE(osh); (LBP(lb)->control.dma_index);})
#define PKTSETDMAIDX(osh, lb, idx) \
	({BCM_REFERENCE(osh); (LBP(lb)->control.dma_index = (idx));})

#define PKTRXCPLID(osh, lb)		({BCM_REFERENCE(osh); (LBP(lb)->control.rxcpl_id);})
#define PKTSETRXCPLID(osh, lb, id) \
	({BCM_REFERENCE(osh); (LBP(lb)->control.rxcpl_id = (id));})
#define PKTCLRRXCPLID(osh, lb)		PKTSETRXCPLID(osh, lb, 0)

#define PKTSETTYPEEVENT(osh, lb)	({BCM_REFERENCE(osh); lb_settypeevent(LBP(lb));})
#define PKTTYPEEVENT(osh, lb)		({BCM_REFERENCE(osh); lb_typeevent(LBP(lb));})

#define PKTSET80211(lb)			lb_set80211pkt(LBP(lb))
#define PKT80211(lb)			lb_80211pkt(LBP(lb))

#if defined(WL_MONITOR) || defined(BCM_PCAP)
#define PKTSETMON(lb)			lb_setmonpkt(LBP(lb))
#define PKTMON(lb)			lb_monpkt(LBP(lb))
#endif /* WL_MONITOR || BCM_PCAP */

#define PKTIFINDEX(osh, lb)		(LBP(lb)->control.ifid)
#define PKTSETIFINDEX(osh, lb, idx)	(LBP(lb)->control.ifid = (idx))

#define PKTFLOWIDOVERRIDE(osh, lb)		(LBP(lb)->control.txpost.flowid_override)
#define PKTSETFLOWIDOVERRIDE(osh, lb, idx)	(LBP(lb)->control.txpost.flowid_override = (idx))

/* These macros used to set/get a 32-bit value in the pkttag */
#define PKTTAG_SET_VALUE(lb, val)	(*((uint32*)PKTTAG(lb)) = (uint32)val)
#define PKTTAG_GET_VALUE(lb)		(*((uint32*)PKTTAG(lb)))

#define PKTISBUFALLOC(osh, lb)		({BCM_REFERENCE(osh); lb_is_buf_alloc(LBP(lb));})
#define PKTSETBUFALLOC(osh, lb)		({BCM_REFERENCE(osh); lb_set_buf_alloc(LBP(lb));})
#define PKTCLRBUFALLOC(osh, lb)		({BCM_REFERENCE(osh); lb_clr_buf_alloc(LBP(lb));})

#define PKTISRXCORRUPTED(osh, lb)	({BCM_REFERENCE(osh); lb_is_rx_corrupted(LBP(lb));})
#define PKTSETRXCORRUPTED(osh, lb)	({BCM_REFERENCE(osh); lb_set_rx_corrupted(LBP(lb));})
#define PKTCLRRXCORRUPTED(osh, lb)	({BCM_REFERENCE(osh); lb_clr_rx_corrupted(LBP(lb));})

#if defined(HWA_TXPOST_CORRUPTED_WAR)
#define PKTISTXCORRUPTED(osh, lb)	({BCM_REFERENCE(osh); lb_is_tx_corrupted(LBP(lb));})
#define PKTSETTXCORRUPTED(osh, lb)	({BCM_REFERENCE(osh); lb_set_tx_corrupted(LBP(lb));})
#define PKTCLRTXCORRUPTED(osh, lb)	({BCM_REFERENCE(osh); lb_clr_tx_corrupted(LBP(lb));})
#else
#define PKTISTXCORRUPTED(osh, lb)	(FALSE)
#define PKTSETTXCORRUPTED(osh, lb)	do {} while (0)
#define PKTCLRTXCORRUPTED(osh, lb)	do {} while (0)
#endif

/* +===== start hwa related definitions =====+ */
#define PKTINIT(osh, lb, type, sz)	({BCM_REFERENCE(osh); lb_init(LBP(lb), type, sz);})

#define PKTISHWAPKT(osh, lb)		({BCM_REFERENCE(osh); lb_is_hwa_pkt(LBP(lb));})
#define PKTSETHWAPKT(osh, lb)		({BCM_REFERENCE(osh); lb_set_hwa_pkt(LBP(lb));})
#define PKTCLRHWAPKT(osh, lb)		({BCM_REFERENCE(osh); lb_clr_hwa_pkt(LBP(lb));})

#define PKTISHWA3BPKT(osh, lb)		({BCM_REFERENCE(osh); lb_is_hwa_3bpkt(LBP(lb));})
#define PKTSETHWA3BPKT(osh, lb)		({BCM_REFERENCE(osh); lb_set_hwa_3bpkt(LBP(lb));})
#define PKTCLRHWA3BPKT(osh, lb)		({BCM_REFERENCE(osh); lb_clr_hwa_3bpkt(LBP(lb));})

#define PKTISHWAHOSTREORDER(osh, lb)	({BCM_REFERENCE(osh); lb_is_hwa_hostreorder(LBP(lb));})
#define PKTSETHWAHOSTREORDER(osh, lb)	({BCM_REFERENCE(osh); lb_set_hwa_hostreorder(LBP(lb));})
#define PKTCLRHWAHOSTREORDER(osh, lb)	({BCM_REFERENCE(osh); lb_clr_hwa_hostreorder(LBP(lb));})

#define PKTISMGMTTXPKT(osh, lb)		({BCM_REFERENCE(osh); lb_is_mgmt_tx_pkt(LBP(lb));})
#define PKTSETMGMTTXPKT(osh, lb)	({BCM_REFERENCE(osh); lb_set_mgmt_tx_pkt(LBP(lb));})
#define PKTCLRMGMTTXPKT(osh, lb)	({BCM_REFERENCE(osh); lb_clr_mgmt_tx_pkt(LBP(lb));})

#define PKTISLOCALMGMTTXPKT(osh, lb)	({BCM_REFERENCE(osh); lb_is_local_mgmt_tx_pkt(LBP(lb));})

#define PKTDATAISLOCAL(osh, lb)		({BCM_REFERENCE(osh); lb_data_is_local(LBP(lb));})

#if defined(HWA_PKTPGR_PACKING_N_WI)
#define PKTISHWAPACKNWI(osh, lb)	({BCM_REFERENCE(osh); lb_is_hwa_pack_n_wi(LBP(lb));})
#define PKTSETHWAPACKNWI(osh, lb)	({BCM_REFERENCE(osh); lb_set_hwa_pack_n_wi(LBP(lb));})
#define PKTCLRHWAPACKNWI(osh, lb)	({BCM_REFERENCE(osh); lb_clr_hwa_pack_n_wi(LBP(lb));})
#if !defined(HWA_PKTPGR_SINGLE_TXLFRAG) && !defined(HWA_PKTPGR_PACKING_N_WI_SW)
#define PKTHWAPACKNWI2NDLFRAG(osh, lb)	(LBP(lb)->control.txpost.lfrags_ind == 1)
/* continue_agg: written by HW on the first txlfrag to indicate it is the first
 * packet of a 2Txlfrag 16-in-1 aggregation.  SW verifies this bit but never sets it.
 */
#define PKTHWAPACKNWI1STLFRAG(osh, lb)	(LBP(lb)->control.txpost.continue_agg == 1)
#else
#define PKTHWAPACKNWI2NDLFRAG(osh, lb)	(FALSE)
#define PKTHWAPACKNWI1STLFRAG(osh, lb)	(FALSE)
#endif
#else
#define PKTISHWAPACKNWI(osh, lb)	(FALSE)
#define PKTSETHWAPACKNWI(osh, lb)	do {} while (0)
#define PKTCLRHWAPACKNWI(osh, lb)	do {} while (0)
#define PKTHWAPACKNWI2NDLFRAG(osh, lb)	(FALSE)
#define PKTHWAPACKNWI1STLFRAG(osh, lb)	(FALSE)
#endif /* HWA_PKTPGR_PACKING_N_WI */

#define PKTCLRFLAGS(osh, lb)		(LBP(lb)->control.flags = 0)

/* +===== end hwa related definitions =====+ */

#define PKTCOPYFLAGS(osh, lb1, lb2) \
	({BCM_REFERENCE(osh); LBP(lb1)->control.flags = LBP(lb2)->control.flags;})
#define PKTFLAGS(lb)				(LBP(lb)->control.flags)

/* Lbuf with fraginfo */
/**
 * A fraginfo is an array of host memory fragments. One packet on the host may need more than one
 * fraginfo, so fraginfo can be chained. This means that e.g. PKTFRAGTOTLEN() is not guaranteed to
 * return the sum of all fragments of a host packet, use the functions for this instead.
 */
#define PKTFRAGPKTID(osh, lb)		(LBFP(lb)->fraginfo.host_pktid[LB_FRAG1])
#define PKTSETFRAGPKTID(osh, lb, id)	(LBFP(lb)->fraginfo.host_pktid[LB_FRAG1] = (id))
#define PKTHOSTPKTID(lb, fi)		(LBFP(lb)->fraginfo.host_pktid[fi])
#define PKTSETHOSTPKTID(lb, fi, id)	(LBFP(lb)->fraginfo.host_pktid[fi] = (id))

#define PKTSAVEHEADROOM(osh, lb, sz)	(PPLBUF(lb)->headroom = (sz))
#define PKTGETHEADROOM(osh, lb)		(PPLBUF(lb)->headroom)

/* Total number of MSDUs in current TxLfrag/RxLfrag */
#define PKTFRAGTOTNUM(osh, lb) \
	(g_prx_en ? LBFP(lb)->fraginfo.frag_num : LBFP(lb)->fraginfo.frag_num_std)
#define PKTSETFRAGTOTNUM(osh, lb, tot)	do { \
	if (g_prx_en) \
		LBFP(lb)->fraginfo.frag_num = (tot); \
	else \
		LBFP(lb)->fraginfo.frag_num_std = (tot); \
} while (0)
/* In tx path, total fragments len */
#define PKTFRAGTOTLEN(osh, lb)		(LBFP(lb)->fraginfo.frag_len)
#define PKTSETFRAGTOTLEN(osh, lb, len)	(LBFP(lb)->fraginfo.frag_len = (len))

/* In tx path, host address/len op */
#define	PKTFRAGPUSH(osh, lb, ix, bytes) \
	({BCM_REFERENCE(osh); lb_fragpush(LBP(lb), (ix), (bytes));})
#define	PKTFRAGPULL(osh, lb, ix, bytes) \
	({BCM_REFERENCE(osh); lb_fragpull(LBP(lb), (ix), (bytes));})

#define PKTFRAGFLOWRINGID(osh, lb)	(LBFP(lb)->fraginfo.tx.flowring_id)
#define PKTSETFRAGFLOWRINGID(osh, lb, ring) \
	(LBFP(lb)->fraginfo.tx.flowring_id = (ring))

/* in rx path, reuse totlen as used len */
#define PKTFRAGUSEDLEN(osh, lb)		(LBFP(lb)->fraginfo.frag_len)
#define PKTSETFRAGUSEDLEN(osh, lb, len)	(LBFP(lb)->fraginfo.frag_len = (len))
#define PKTFRAGLEN(osh, lb, ix)		(LBFP(lb)->fraginfo.host_datalen[ix])
#define PKTSETFRAGLEN(osh, lb, ix, len) (LBFP(lb)->fraginfo.host_datalen[ix] = (len))
#define PKTFRAGDATA_LO(osh, lb, ix)	(LBFP(lb)->fraginfo.data_buf_haddr64[ix].lo)
#define PKTSETFRAGDATA_LO(osh, lb, ix, addr) \
	(LBFP(lb)->fraginfo.data_buf_haddr64[ix].lo = (addr))
#define PKTFRAGDATA_HI(osh, lb, ix)	(LBFP(lb)->fraginfo.data_buf_haddr64[ix].hi)
#define PKTSETFRAGDATA_HI(osh, lb, ix, addr) \
	(LBFP(lb)->fraginfo.data_buf_haddr64[ix].hi = (addr))
#define PKTFRAGDATA64(lb, ix)		(LBFP(lb)->fraginfo.data_buf_haddr64[ix])

/* Non-PAIRRXLFRAG RCH operations
 * In Rx path, LB_FRAG2 is repurposed to save RCH information
 * host_pktid		: host_pktid of first SDU (Contains RCH) of PDU - NOT USED
 * host_datalen		: SDU index of the packet in RCH
 * data_buf_haddr64	: Host address of RCH
 */
//#define PKTRCHHOSTPKTID(osh, lb)		(LBFP(lb)->fraginfo.host_pktid[LB_FRAG2])
//#define PKTSETRCHHOSTPKTID(osh, lb, id)	(LBFP(lb)->fraginfo.host_pktid[LB_FRAG2] = (id))

#define PKTRCHSDUIDX(osh, lb)		(LBFP(lb)->fraginfo.sduidx)
#define PKTSETRCHSDUIDX(osh, lb, idx)	(LBFP(lb)->fraginfo.sduidx = (idx))

#define PKTRCHHOSTADDR64(osh, lb)	(LBFP(lb)->fraginfo.data_buf_haddr64[LB_FRAG2])
#define PKTSETRCHHOSTADDR64_LO(osh, lb, addr)	\
	(LBFP(lb)->fraginfo.data_buf_haddr64[LB_FRAG2].lo = (addr))
#define PKTSETRCHHOSTADDR64_HI(osh, lb, addr)	\
	(LBFP(lb)->fraginfo.data_buf_haddr64[LB_FRAG2].hi = (addr))

#define PKTFLAGSEXT(osh, lb)		(LBP(lb)->fraginfo.flags)
#define PKTCLRFLAGSEXT(osh, lb)		(LBP(lb)->fraginfo.flags = 0)

#if defined(HWA_PKTPGR_PACKING_N_WI)
#define PKTWICNT(osh, lb)		(LBFP(lb)->fraginfo.wi_cnt)
#define PKTSETWICNT(osh, lb, cnt)	(LBFP(lb)->fraginfo.wi_cnt = (cnt))
#else
#define PKTWICNT(osh, lb)		(1)
#define PKTSETWICNT(osh, lb, cnt)	do {} while (0)
#endif

// SET
#define PKTSETFIFO0INT(osh, lb) \
	({BCM_REFERENCE(osh); LBFP(lb)->fraginfo.flags |= LB_FIFO0_INT;})
#define PKTSETFIFO1INT(osh, lb) \
	({BCM_REFERENCE(osh); LBFP(lb)->fraginfo.flags |= LB_FIFO1_INT;})
#define PKTSETHDRCONVTD(osh, lb) \
	({BCM_REFERENCE(osh); LBFP(lb)->fraginfo.flags |= LB_HDR_CONVERTED;})
#define PKTSETTXSPROCESSED(osh, lb) \
	({BCM_REFERENCE(osh); LBFP(lb)->fraginfo.flags |= LB_TXS_PROCESSED;})
#define PKTSETTXSHOLD(osh, lb) \
	({BCM_REFERENCE(osh); LBFP(lb)->fraginfo.flags |= LB_TXS_HOLD;})
#define PKTSETPCAPPKTHDL(osh, lb, pkt_hdl) \
	({BCM_REFERENCE(osh); LBFP(lb)->fraginfo.flags |= LB_PCAP_PKTID; \
	  PKTSETHOSTPKTID((lb), LB_FRAG_PCAP, (pkt_hdl));})

// CLEAR
#define PKTCLRFIFO0INT(osh, lb) \
	({BCM_REFERENCE(osh); LBFP(lb)->fraginfo.flags &= ~LB_FIFO0_INT;})
#define PKTCLRFIFO1INT(osh, lb) \
	({BCM_REFERENCE(osh); LBFP(lb)->fraginfo.flags &= ~LB_FIFO1_INT;})
#define PKTCLRHDRCONVTD(osh, lb) \
	({BCM_REFERENCE(osh); LBFP(lb)->fraginfo.flags &= ~LB_HDR_CONVERTED;})
#define PKTCLRTXSPROCESSED(osh, lb) \
	({BCM_REFERENCE(osh); LBFP(lb)->fraginfo.flags &= ~LB_TXS_PROCESSED;})
#define PKTCLRTXSHOLD(osh, lb) \
	({BCM_REFERENCE(osh); LBFP(lb)->fraginfo.flags &= ~LB_TXS_HOLD;})
#define PKTCLRPCAPPKTHDL(osh, lb) \
	({BCM_REFERENCE(osh); LBFP(lb)->fraginfo.flags &= ~LB_PCAP_PKTID; \
	  PKTSETHOSTPKTID((lb), LB_FRAG_PCAP, 0);})

// ISSET
#define PKTISFIFO0INT(osh, lb) \
	({BCM_REFERENCE(osh); (LBFP(lb)->fraginfo.flags & LB_FIFO0_INT) ? 1 : 0;})
#define PKTISFIFO1INT(osh, lb) \
	({BCM_REFERENCE(osh); (LBFP(lb)->fraginfo.flags & LB_FIFO1_INT) ? 1 : 0;})
#define PKTISHDRCONVTD(osh, lb) \
	({BCM_REFERENCE(osh); (LBFP(lb)->fraginfo.flags & LB_HDR_CONVERTED) ? 1 : 0;})
#define PKTISTXSPROCESSED(osh, lb) \
	({BCM_REFERENCE(osh); (LBFP(lb)->fraginfo.flags & LB_TXS_PROCESSED) ? 1 : 0;})
#define PKTISTXSHOLD(osh, lb) \
	({BCM_REFERENCE(osh); (LBFP(lb)->fraginfo.flags & LB_TXS_HOLD) ? 1 : 0;})
#define PKTPCAPPKTHDL(osh, lb) \
	({BCM_REFERENCE(osh); (LBFP(lb)->fraginfo.flags & LB_PCAP_PKTID) ? \
	  PKTHOSTPKTID((lb), LB_FRAG_PCAP) : 0;})

/* TxStatus */
#define PKTFRAGTXSTATUS(osh, lb)  (LBP(lb)->control.txstatus)
#define PKTFRAGSETTXSTATUS(osh, lb, txs) \
	({BCM_REFERENCE(osh); LBP(lb)->control.txstatus = (txs);})

/* RX FRAG */
#define PKTISRXFRAG(osh, lb)		({BCM_REFERENCE(osh); lb_is_rxfrag(LBP(lb));})
#define PKTSETRXFRAG(osh, lb)		({BCM_REFERENCE(osh); lb_set_rxfrag(LBP(lb));})
#define PKTCLRRXFRAG(osh, lb)		({BCM_REFERENCE(osh); lb_clr_rxfrag(LBP(lb));})
#define PKTISPKTFETCHED(osh, lb)	({BCM_REFERENCE(osh); lb_is_pktfetched(LBP(lb));})
#define PKTSETPKTFETCHED(osh, lb)	({BCM_REFERENCE(osh); lb_set_pktfetched(LBP(lb));})
#define PKTCLRPKTFETCHED(osh, lb)	({BCM_REFERENCE(osh); lb_clr_pktfetched(LBP(lb));})

/* TX FRAG */
#define PKTISTXFRAG(osh, lb)		({BCM_REFERENCE(osh); lb_is_txfrag(LBP(lb));})
#define PKTSETTXFRAG(osh, lb)		({BCM_REFERENCE(osh); lb_set_txfrag(LBP(lb));})
#define PKTCLRTXFRAG(osh, lb)		({BCM_REFERENCE(osh); lb_clr_txfrag(LBP(lb));})

/* TXP FRAG */
#define PKTISTXPFRAG(osh, lb)		({BCM_REFERENCE(osh); lb_is_txpfrag(LBP(lb));})
#define PKTSETTXPFRAG(osh, lb)		({BCM_REFERENCE(osh); lb_set_txpfrag(LBP(lb));})
#define PKTCLRTXPFRAG(osh, lb)		({BCM_REFERENCE(osh); lb_clr_txpfrag(LBP(lb));})

/* TXS FRAG */
#define PKTISTXSFRAG(osh, lb)		({BCM_REFERENCE(osh); lb_is_txsfrag(LBP(lb));})
#define PKTSETTXSFRAG(osh, lb)		({BCM_REFERENCE(osh); lb_set_txsfrag(LBP(lb));})
#define PKTCLRTXSFRAG(osh, lb)		({BCM_REFERENCE(osh); lb_clr_txsfrag(LBP(lb));})

/* DVMALLOC PKT */
#if defined(SW_PAGING_SWAP)
#define PKTISDVM(osh, lb)		({BCM_REFERENCE(osh); lb_is_dvmalloc_pkt(LBP(lb));})
#define PKTSETDVM(osh, lb)		({BCM_REFERENCE(osh); lb_set_dvmalloc_pkt(LBP(lb));})
#define PKTCLRDVM(osh, lb)		({BCM_REFERENCE(osh); lb_clr_dvmalloc_pkt(LBP(lb));})
#else
#define PKTISDVM(osh, lb)		(FALSE)
#define PKTSETDVM(osh, lb)		do {} while (0)
#define PKTCLRDVM(osh, lb)		do {} while (0)
#endif /* SW_PAGING_SWAP */

/** Cache Flow Processing Packet Macros */
#define PKTISCFP(lb)			({lb_is_cfp(LBP(lb));})
#define PKTGETCFPFLOWID(lb)		({lb_get_cfp_flowid(LBP(lb));})
#define PKTSETCFPFLOWID(lb, cfp_flowid) ({lb_set_cfp_flowid(LBP(lb), cfp_flowid);})
#define PKTCLRCFPFLOWID(lb, cfp_flowid) ({lb_clr_cfp_flowid(LBP(lb), cfp_flowid);})

/* FIFO index storage access */
#define PKTGETFIFOIDX(lb)		({lb_get_fifo_idx(LBP(lb));})
#define PKTSETFIFOIDX(lb, fifo)		({lb_set_fifo_idx(LBP(lb), (fifo));})
#define PKTCLRFIFOIDX(lb, fifo)		({lb_clr_fifo_idx(LBP(lb), (fifo));})

/* Forwarded pkt indication */
#define PKTISFRWDPKT(osh, lb)		({BCM_REFERENCE(osh); lb_is_frwd_pkt(LBP(lb));})
#define PKTSETFRWDPKT(osh, lb)		({BCM_REFERENCE(osh); lb_set_frwd_pkt(LBP(lb));})
#define PKTCLRFRWDPKT(osh, lb)		({BCM_REFERENCE(osh); lb_clr_frwd_pkt(LBP(lb));})

/* Need Rx completion used for AMPDU reordering */
#define PKTNEEDRXCPL(osh, lb)		({BCM_REFERENCE(osh); lb_need_rxcpl(LBP(lb));})
#define PKTSETNORXCPL(osh, lb)		({BCM_REFERENCE(osh); lb_set_norxcpl(LBP(lb));})
#define PKTCLRNORXCPL(osh, lb)		({BCM_REFERENCE(osh); lb_clr_norxcpl(LBP(lb));})

/* RxCompletion in Headroom */
#define PKTISRCH(osh, lb)		({BCM_REFERENCE(osh); lb_is_rch(LBP(lb));})
#define PKTSETRCH(osh, lb)		({BCM_REFERENCE(osh); lb_set_rch(LBP(lb));})
#define PKTCLRRCH(osh, lb)		({BCM_REFERENCE(osh); lb_clr_rch(LBP(lb));})

/* TX FRAG is using heap allocated buffer */
#define PKTHASHEAPBUF(osh, lb)		({BCM_REFERENCE(osh); lb_has_heapbuf(LBP(lb));})
#define PKTSETHEAPBUF(osh, lb)		({BCM_REFERENCE(osh); lb_set_heapbuf(LBP(lb));})
#define PKTCLRHEAPBUF(osh, lb)		({BCM_REFERENCE(osh); lb_clr_heapbuf(LBP(lb));})

#define PKTFRAGRINGINDEX(osh, lb)	(LBFP(lb)->fraginfo.tx.rd_idx)

#define PKTISFRAG(osh, lb)		({BCM_REFERENCE(osh); lb_is_frag(LBP(lb));})

/* Should not use */
#define PKTFRAGISCHAINED(osh, i)	FALSE

/* packet has metadata */
#define PKTHASMETADATA(osh, lb) \
	({BCM_REFERENCE(osh); lb_has_metadata((struct lbuf *)lb);})
#define PKTSETHASMETADATA(osh, lb) \
	({BCM_REFERENCE(osh); lb_set_has_metadata((struct lbuf *)lb);})
#define PKTCLRHASMETADATA(osh, lb)\
	({BCM_REFERENCE(osh); lb_clr_has_metadata((struct lbuf *)lb);})

#define PKTSETBUF(osh, lb, buf, n) \
	({BCM_REFERENCE(osh); lb_set_buf((struct lbuf *)lb, buf, n);})
#define PKTSETTXBUF(osh, lb, buf, n) \
	({BCM_REFERENCE(osh); lb_set_txbuf((struct lbuf *)lb, buf, n);})
#define PKTSETTXBUFRANGE(osh, lb, buf, n) ({ \
	BCM_REFERENCE(osh); \
	PPLBUF(lb)->head = (uchar *)(buf); \
	PPLBUF(lb)->end = PPLBUF(lb)->head + (n); \
})
#define PKTSETRXBUFRANGE(osh, lb, buf, n) ({ \
	BCM_REFERENCE(osh); \
	LB_SET_HEAD_R(lb, (uchar *)(buf)); \
	LB_SET_END_R(lb, ((uchar *)(buf)) + (n)); \
})
#define PKTTXBUFSIZE(osh, lb) \
	({BCM_REFERENCE(osh); (LB_END_T(lb) - LB_HEAD_T(lb));})

#ifdef PKTC_DONGLE
#define	PKTCSETATTR(s, f, p, b)	BCM_REFERENCE(s)
#define	PKTCCLRATTR(s)		BCM_REFERENCE(s)
#define	PKTCGETATTR(s)		({BCM_REFERENCE(s); 0;})
#define	PKTCCNT(lb)		({BCM_REFERENCE(lb); 0;})
#define	PKTCLEN(lb)		({BCM_REFERENCE(lb); 0;})
#define	PKTCGETFLAGS(lb)	({BCM_REFERENCE(lb); 0;})
#define	PKTCSETFLAGS(lb, f)	BCM_REFERENCE(lb)
#define	PKTCCLRFLAGS(lb)	BCM_REFERENCE(lb)
#define	PKTCFLAGS(lb)		({BCM_REFERENCE(lb); 0;})
#define	PKTCSETCNT(lb, c)	BCM_REFERENCE(lb)
#define	PKTCINCRCNT(lb)		BCM_REFERENCE(lb)
#define	PKTCADDCNT(lb, c)	BCM_REFERENCE(lb)
#define	PKTCSETLEN(lb, l)	BCM_REFERENCE(lb)
#define	PKTCADDLEN(lb, l)	BCM_REFERENCE(lb)
#define	PKTCSETFLAG(lb, fb)	BCM_REFERENCE(lb)
#define	PKTCCLRFLAG(lb, fb)	BCM_REFERENCE(lb)
#define	PKTCLINK(lb)		PKTLINK(lb)
#define	PKTSETCLINK(lb, x)	PKTSETLINK(lb, x)
#define	FOREACH_CHAINED_PKT(lb, nlb) \
	for (; (lb) != NULL; (lb) = (nlb)) \
		if ((nlb) = PKTCLINK(lb), PKTSETCLINK((lb), NULL), 1)
#define	PKTCFREE(osh, lb, send) \
	do {			 \
		void *nlb;	 \
		ASSERT((lb) != NULL);	   \
		FOREACH_CHAINED_PKT((lb), nlb) {	\
			PKTFREE((osh), (struct lbuf *)(lb), (send));	\
		}					\
	} while (0)
#define PKTCENQTAIL(h, t, p) \
	do {		     \
		if ((t) == NULL) {		\
			(h) = (t) = (p);	\
		} else {			\
			PKTSETCLINK((t), (p));	\
			(t) = (p);		\
		}				\
	} while (0)
#endif /* PKTC_DONGLE */

#ifdef PKTC_TX_DONGLE
#define	PKTSETCHAINED(o, lb)		({BCM_REFERENCE(o); lb_setchained(LBP(lb));})
#define	PKTISCHAINED(lb)		lb_ischained(LBP(lb))
#define	PKTCLRCHAINED(o, lb)		({BCM_REFERENCE(o); lb_clearchained(LBP(lb));})
#endif /* PKTC_TX_DONGLE */

#define PKTPPBUFFERP(lb)		((void *)(PPLBUF(lb)->databuf_txfrag))

#define RPH_HOSTPKTID(lb)		(LBFP(lb)->fraginfo.host_pktid[LB_FRAG1])
#define RPH_HOSTDATALEN(lb)		(LBFP(lb)->fraginfo.host_datalen[LB_FRAG1])
#define RPH_HOSTADDR64(lb)		(LBFP(lb)->fraginfo.data_buf_haddr64[LB_FRAG1])

#define PKTISHWADDMBPKT(osh, lb)	({BCM_REFERENCE(osh); lb_is_hwa_ddbm_pkt(LBP(lb));})
#define PKTSETHWADDMBPKT(osh, lb)	({BCM_REFERENCE(osh); lb_set_hwa_ddbm_pkt(LBP(lb));})
#define PKTCLRHWADDMBPKT(osh, lb)	({BCM_REFERENCE(osh); lb_clr_hwa_ddbm_pkt(LBP(lb));})

#define	PKTMAPID(lb)			(LBP(lb)->control.pkt_mapid)

#define PKTLOCAL(osh, lb)		(LBFP(lb)->fraginfo.host_pktid[LB_FRAG1])
#define PKTSETLOCAL(osh, lb, x)		(LBFP(lb)->fraginfo.host_pktid[LB_FRAG1] = (uintptr)(x))
#define PKTCLRLOCAL(osh, lb)		(LBFP(lb)->fraginfo.host_pktid[LB_FRAG1] = 0)

/* TX related macro when using external buffer */
#define PKTHMELEN(osh, lb)             (LBFP(lb)->fraginfo.host_datalen[LB_FRAG_HME])
#define PKTSETHMELEN(osh, lb, len)     (LBFP(lb)->fraginfo.host_datalen[LB_FRAG_HME] = (len))
#define PKTHME_LO(osh, lb)             (LBFP(lb)->fraginfo.data_buf_haddr64[LB_FRAG_HME].lo)
#define PKTSETHME_LO(osh, lb, addr) \
	(LBFP(lb)->fraginfo.data_buf_haddr64[LB_FRAG_HME].lo = (addr))
#define PKTHME_HI(osh, lb)     (LBFP(lb)->fraginfo.data_buf_haddr64[LB_FRAG_HME].hi)
#define PKTSETHME_HI(osh, lb, addr) \
	(LBFP(lb)->fraginfo.data_buf_haddr64[LB_FRAG_HME].hi = (addr))

#define PKTEXTBUF(osh, lb) \
	(LBFP(lb)->fraginfo.host_pktid[LB_FRAG_EXTBUF])
#define PKTSETEXTBUF(osh, lb, x)       \
	(LBFP(lb)->fraginfo.host_pktid[LB_FRAG_EXTBUF] = (uintptr)(x))
#define PKTCLREXTBUF(osh, lb) \
	(LBFP(lb)->fraginfo.host_pktid[LB_FRAG_EXTBUF] = 0)

#define PKTFRAGTOTNUMHW(osh, lb)	(LBFP(lb)->fraginfo.frag_num_hw)
#define PKTMAC2HWA_ERR(osh, lb)		(LBFP(lb)->fraginfo.mac2hwa_err)
#define PKTSLBUF(lb)			(LBFP(lb)->fraginfo.slbuf)
#define	PKTSETSLBUF(lb, s)		(LBFP(lb)->fraginfo.slbuf = (s))
#define PKTELBUF(lb)			(LBFP(lb)->fraginfo.elbuf)
#define PKTSETELBUF(lb, e)		(LBFP(lb)->fraginfo.elbuf = (e))
#define	PKTISPRXRPHFULL(lb)		(LBFP(lb)->fraginfo.prx_flags & PRX_LBF_RPH_FULL)
#define	PKTSETPRXRPHFULL(lb)		(LBFP(lb)->fraginfo.prx_flags |= PRX_LBF_RPH_FULL)
#define	PKTCLRPRXRPHFULL(lb)		(LBFP(lb)->fraginfo.prx_flags &= ~(PRX_LBF_RPH_FULL))
#define	PKTMPDUEXT(lb)			(LBP(lb)->control.mpduext)
#define	PKTSETMPDUEXT(lb, x)		(LBP(lb)->control.mpduext = LBEXTP(x))

#define PKTMPDUEXT_PKTMAPID(ext)	(LBEXTP(ext)->control.pkt_mapid)
#define PKTMPDUEXT_FRAGNUMHW(ext)	(LBEXTP(ext)->control.frag_num_hw)
#define PKTMPDUEXT_SLBUF(ext)		(LBEXTP(ext)->control.slbuf)
#define PKTMPDUEXT_ELBUF(ext)		(LBEXTP(ext)->control.elbuf)
#define PKTMPDUEXT_FRAGNUM(ext)		(LBEXTP(ext)->control.frag_num)
#define PKTMPDUEXT_FLAGS(ext)		(LBEXTP(ext)->control.flags)
#define PKTMPDUEXT_DATA(ext)		(LBEXTP(ext)->control.data)
#define PKTMPDUEXT_PULL(ext, len)	(LBEXTP(ext)->control.data += (len))
#define PKTMPDUEXT_LINK(ext)		(LBEXTP(ext)->control.link)
#define PKTMPDUEXTSET_FRAGNUMHW(ext, n)	(LBEXTP(ext)->control.frag_num_hw = (n))
#define	PKTMPDUEXTSET_SLBUF(ext, s)	(LBEXTP(ext)->control.slbuf = (s))
#define PKTMPDUEXTSET_ELBUF(ext, e)	(LBEXTP(ext)->control.elbuf = (e))
#define PKTMPDUEXTSET_FLAGS(ext, f)	(LBEXTP(ext)->control.flags = (f))
#define PKTMPDUEXTSET_DATA(ext, d)	(LBEXTP(ext)->control.data = (d))
#define PKTMPDUEXTSET_LINK(ext, l)	(LBEXTP(ext)->control.link = (l))

#if defined(MPDURXLFRAG)
#define PKTMPDUEXT_NEXT(ext)		(LBEXTP(ext)->control.next)
#define PKTMPDUEXT_FRAGTOTNUM(ext)	(LBEXTP(ext)->fraginfo.frag_num)
#define PKTMPDUEXT_HOSTPKTID(ext, ix)	(LBEXTP(ext)->fraginfo.host_pktid[ix])
#define PKTMPDUEXT_FRAGLEN(ext, ix)	(LBEXTP(ext)->fraginfo.host_datalen[ix])
#define PKTMPDUEXT_FRAGDATA_LO(ext, ix)	(LBEXTP(ext)->fraginfo.data_buf_haddr64[ix].lo)
#define PKTMPDUEXT_FRAGDATA_HI(ext, ix)	(LBEXTP(ext)->fraginfo.data_buf_haddr64[ix].hi)
#define PKTMPDUEXT_FRAGDATA64(ext, ix)	(LBEXTP(ext)->fraginfo.data_buf_haddr64[ix])
#define PKTMPDUEXTSET_NEXT(ext, n)	(LBEXTP(ext)->control.next = (n))
#define PKTMPDUEXTSET_HOSTPKTID(ext, ix, id) \
	(LBEXTP(ext)->fraginfo.host_pktid[ix] = (id))
#define PKTMPDUEXTSET_FRAGLEN(ext, ix, len) \
	(LBEXTP(ext)->fraginfo.host_datalen[ix] = (len))
#define PKTMPDUEXTSET_FRAGDATA_LO(ext, ix, addr) \
	(LBEXTP(ext)->fraginfo.data_buf_haddr64[ix].lo = (addr))
#define PKTMPDUEXTSET_FRAGDATA_HI(ext, ix, addr) \
	(LBEXTP(ext)->fraginfo.data_buf_haddr64[ix].hi = (addr))
#define PKTMPDUEXT_LAST(ext) \
	({ \
		void *_ext_next = (ext);                        \
		while (PKTMPDUEXT_NEXT(_ext_next)) {            \
			_ext_next = PKTMPDUEXT_NEXT(_ext_next); \
		}                                               \
		_ext_next;                                      \
	})
#define	FOREACH_MPDUEXT_FRAGTOTNUM(ext, idx) \
	for (idx = 0; idx < PKTMPDUEXT_FRAGTOTNUM(ext); idx++)
#else
#define PKTMPDUEXT_NEXT(ext)		(NULL)
#endif /* MPDURXLFRAG */

#define	PKTMPDUEXT_RXCPLID(ext, i)	(PPLBUFEXT(ext)->rxcpl_id[(i)])
#define	PKTMPDUEXTSET_RXCPLID(ext, i, r)	(PPLBUFEXT(ext)->rxcpl_id[(i)] = (r))

#define	PKTMPDUEXT_HWSTATUS(ext, i)	\
	((PKTMPDUEXT_DATA(ext)+((i) * HW_RXHDR_LEN)))
#define	PKTMPDUEXT_UCSTATUS(ext)	\
	((PKTMPDUEXT_DATA(ext)+((PKTMPDUEXT_FRAGNUM(ext)) * HW_RXHDR_LEN)))
/* Get D11RXHDR of last msdu in mpduext lbuf */
#define	PKTMPDUEXT_LASTRXHDR(ext)	\
	((PKTMPDUEXT_DATA(ext)+((PKTMPDUEXT_FRAGNUM(ext) - 1) * HW_RXHDR_LEN)))

#define	FOREACH_MPDUEXT_FRAGNUM(ext, idx) \
	for (idx = 0; idx < PKTMPDUEXT_FRAGNUM(ext); idx++)

#define	FOREACH_MPDUEXT_HWSTATUS(ext, idx, rxh) \
	FOREACH_MPDUEXT_FRAGNUM(ext, idx) \
		if ((rxh = (void *)PKTMPDUEXT_HWSTATUS(ext, idx)))

#define	FOREACH_FRAGTOTNUM(lb, idx) \
	for (idx = 0; idx < PKTFRAGTOTNUM(NULL, lb) && idx < HWA_PP_PKT_FRAGINFO_MAX; idx++)

#if defined(HWA_PKTPGR_SINGLE_TXLFRAG)
#define PKTNEXT_SANITY_CHECK(osh, p) \
	ASSERT(PKTNEXT(osh, p) == NULL)
#define FOREACH_PP_PKT(osh, p, head) \
	if ((p = (head)))
#define FOREACH_PP_PKTNEXT(osh, pn, p) \
	ASSERT(p == NULL); \
	if (FALSE)
#else
#define PKTNEXT_SANITY_CHECK(osh, p)
#define FOREACH_PP_PKT(osh, p, head) \
	for (p = (head); p; p = PKTNEXT((osh), p))
#define FOREACH_PP_PKTNEXT(osh, pn, p) \
	for (pn = (p); pn; pn = PKTNEXT((osh), pn))
#endif

extern void * hnd_pkt_alloc(osl_t *osh, uint len, enum lbuf_type lbuf_type);
extern void * hnd_pkt_get_header(osl_t *osh, void *data, uint len, enum lbuf_type lbuf_type);
extern void * hnd_pkt_clone(osl_t *osh, void *p, int offset, int len);
extern void * hnd_pkt_dup(osl_t *osh, void *p);
extern void * hnd_pkt_frmnative(osl_t *osh, struct lbuf *lb);
extern void * hnd_pkt_get(osl_t *osh, uint len, bool send, bool dvm);
extern struct lbuf * hnd_pkt_tonative(osl_t *osh, void *p);
extern void hnd_pkt_put(osl_t *osh, void *p);
extern void hnd_pkt_free(osl_t *osh, void *p, bool send);
#ifdef HNDPQP
extern void hnd_pqp_pkt_free(osl_t *osh, void *p);
#endif /* HNDPQP */
extern void hnd_mgmt_pkt_free(osl_t *osh, void *p);
extern uchar * hnd_pkt_params(osl_t *osh, void **p, uint32 *len, uint32 *fragix,
	uint16 *ftot, uint8* fbuf, uint32 *lo_addr, uint32 *hi_addr);

#endif /* _hnd_pp_pkt_h_ */
