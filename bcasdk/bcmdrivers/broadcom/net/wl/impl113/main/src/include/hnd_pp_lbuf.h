/*
 * HND Packet Pager packet buffer definitions.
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
 * $Id: hnd_pp_lbuf.h 880313 2026-10-09 10:28:24Z $
 */

#ifndef _hnd_pp_lbuf_h_
#define	_hnd_pp_lbuf_h_

#include <typedefs.h>
#include <hnd_lbuf_cmn.h>

#ifdef BCMPKTIDMAP
#error "BCMPKTIDMAP is not support in PKTPGR mode"
#endif

/* Global PairRxLfrag feature flag declaration */
#if defined(PAIRRXLFRAG_DYN)
extern bool g_prx_en;
extern bool g_prx_locked;
#elif defined(PAIRRXLFRAG)
#define g_prx_en	TRUE
#define g_prx_locked	TRUE
#else
#define g_prx_en	FALSE
#define g_prx_locked	TRUE
#endif /* PAIRRXLFRAG_DYN */

#if defined(HNDRCH_HW)
extern bool g_rch_hw_en;
#else
#define g_rch_hw_en	FALSE
#endif

// Forward declarations
struct lbuf;
struct lbuf_ext;

// HWA2.4 PairRxLfrag for 8-in-2 RxLfrag
#if defined(PAIRRXLFRAG)
#define HND_PP_PRX_EXPR(expr)	expr
// HWA2.5 MPDURxLfrag for 16-in-3 RxLfrag
#if defined(MPDURXLFRAG)
#define HND_PP_MRX_EXPR(expr)	expr
#else
#define HND_PP_MRX_EXPR(expr)
#endif /* MPDURXLFRAG */
#else
#define HND_PP_PRX_EXPR(expr)
#define HND_PP_MRX_EXPR(expr)
#endif /* PAIRRXLFRAG */

// +--------------------------------------------------------------------------+
//  Layout of a Packet known to the Packet Pager
// +--------------------------------------------------------------------------+

// 320-Bytes TxLfrag:
//   32 Bytes Control, 32-Bytes PKTTAG
//   120(64 + 56) Bytes FragInfo, allowing 8-in-1 Host fragments for TxLfrag
//   136(128+8) Bytes DataBuf
// 256-Bytes TxLfrag:
//   32 Bytes Control, 32 Bytes PKTTAG
//   64 Bytes FragInfo, allowing 4-in-1 Host fragments for TxLfrag
//   128 Bytes DataBuf
// In RxLfrag, a portion of the unused Lfrag.FRAGINFO may be used as data buffer
#define HWA_PP_PKTCONTROL_WORDS     8
#define HWA_PP_PKTCONTROL_BYTES     (HWA_PP_PKTCONTROL_WORDS * NBU32)

#define HWA_PP_PKTTAG_WORDS         8
#define HWA_PP_PKTTAG_BYTES         (HWA_PP_PKTTAG_WORDS * NBU32)

#ifdef HWA_PP_PKT_320B
#define HWA_PP_PKT_FRAGINFO_MAX     8
#else
#define HWA_PP_PKT_FRAGINFO_MAX     4
#endif
// see struct hwa_pp_lbuf_fraginfo below
// 1B Frag Num + 1B SW lfrag flags + 2B Flowing id + 2B Flowring_RD_index +
// 4B HostPktid * HWA_PP_PKT_FRAGINFO_MAX + 2B HostDatalen * HWA_PP_PKT_FRAGINFO_MAX +
// 8B HostDataAddr64 * HWA_PP_PKT_FRAGINFO_MAX
#define HWA_PP_FRAGINFO_WORDS \
	((1 + 1 + 2 + 2 + 2 + (4 * HWA_PP_PKT_FRAGINFO_MAX) + \
	(2 * HWA_PP_PKT_FRAGINFO_MAX) + (8 * HWA_PP_PKT_FRAGINFO_MAX)) / NBU32)
#define HWA_PP_FRAGINFO_BYTES       (HWA_PP_FRAGINFO_WORDS * NBU32)

#define HWA_PP_PKTCONTEXT_WORDS \
	(HWA_PP_PKTCONTROL_WORDS + HWA_PP_PKTTAG_WORDS + HWA_PP_FRAGINFO_WORDS)
#define HWA_PP_PKTCONTEXT_BYTES     (HWA_PP_PKTCONTEXT_WORDS * NBU32)

#ifdef HWA_PP_PKT_320B
#define HWA_PP_PKTDATABUF_WORDS     34	// 136 bytes
#else
#define HWA_PP_PKTDATABUF_WORDS     32
#endif
#define HWA_PP_PKTDATABUF_BYTES     (HWA_PP_PKTDATABUF_WORDS * NBU32)

// HNDPQP needs 3 x 4B = 12B hbm_pkt { u32 page, u32 next, u32 link } and 4B RSVD_FIELD
#define HWA_PP_PKTDATABUF_TXFRAG_RESV_EXT_WORDS 4
// Repurpose first 3 words of databuffer for LBF_TX_FRAG
// head_int:4B end_int:4B
// headroom:2B poolstate:4b/poolid:4b or 1B, RSVD_FIELD:1B
#define HWA_PP_PKTDATABUF_TXFRAG_RESV_WORDS \
	(3 + HWA_PP_PKTDATABUF_TXFRAG_RESV_EXT_WORDS) // LBF_TX_FRAG + HNDPQP
#define HWA_PP_PKTDATABUF_TXFRAG_RESV_BYTES \
	(HWA_PP_PKTDATABUF_TXFRAG_RESV_WORDS * NBU32)
#define HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES \
	(HWA_PP_PKTDATABUF_BYTES - HWA_PP_PKTDATABUF_TXFRAG_RESV_BYTES)

typedef struct hwa_pp_lbuf_control {
	uint16 pkt_mapid;                           // HW: slot index in HostPktPool
	union {
		uint16 flowid;                          // SW: e.g. CFP flowid
		uint16 fifo_idx;                        // SW: WLCCFP: FIFO index
	};
	struct lbuf *next;                          // HW: frame(MPDU) fragment list
	struct lbuf *link;                          // HW: frame(MPDU) list
	uint32 flags;                               // SW: lbuf flags
	uchar  *data;                               // HW: start of data
	uint16 len;                                 // HW: length of data buffer
	uint8  ifid;                                // HW/SW: interface
	uint8  prio;                                // HW/SW: packet prio

	union {
		uint32 misc[2];                         // SW: RX and TxStatus path
		struct {                                // SW
			union {
				uint16 rxcpl_id;	// SW: RxCpl infoID "RXCPL_INFO_RXCPL_ID"
				uint16 dma_index;	// index into DMA ring
			};
			// offset to beginning of data in 4-byte words
			uint8  dataOff;
			uint8  txstatus;
			struct lbuf_ext *mpduext;           // HW: MPDUext. Hwa2.4: PairRxLfrag
		};
		struct {                                //
			uint32 info             :  4;       // HW: Host field for future use
			uint32 flowid_override  : 12;       // HW: Host flowid override
			uint32 mlo_bcmc_seqno	: 16;       // mlo bcmc seqno

			uint32 copy             :  1;       // HW: COPY as-is bit
			uint32 flags            :  7;       // HW: flags
			uint32 lfrags_ind       :  2;       // HW: 2'b00: first 2'b01: second
			uint32 continue_agg     :  1;       // HW: first pkt of 2Txlfrag 16-in-1
			uint32 PAD              :  1;       //
			uint32 classid          : 16;       // SW: Class ID(Multiple GTK per BSS)
			uint32 sada_miss        :  1;       // HW: SADA Lkup Miss
			uint32 flow_miss        :  1;       // HW: flowid LUT / SADA miss
			uint32 copy_asis        :  1;       // HW: copy as-is
			uint32 audit_fail       :  1;       // HW: audit failure
		} txpost;                               // HW: HWA3a facing layout

		struct {                                //
			uint8  num_desc;                    // HW: see hwa_txfifo_pkt
			uint8  LLCSNAP_ins_flags;           // flag to enable MAC TX LLC offload
			uint16 amsdu_total_len;             // HW: see hwa_txfifo_pkt

			uint32 txdma_flags;                 // HW: see hwa_txfifo_pkt
		} txfifo;                               // HW: HWA3b facing layout
	};
} hwa_pp_lbuf_control_t;

typedef union hwa_pp_lbuf_pkttag {
	uint8   u8[HWA_PP_PKTTAG_BYTES];
	uint32 u32[HWA_PP_PKTTAG_WORDS];
} hwa_pp_lbuf_pkttag_t;

typedef struct hwa_pp_lbuf_fraginfo {
	union {
		struct {
			uint8 frag_num_hw  : 7;    // HW: total number of fragments
			uint8 mac2hwa_err  : 1;    // HW: mac2hwa_rxlfrag_err, GE140
		};
		struct {
			uint8 frag_num  : 6;       // SW: frag number of pairrxlfrag
			uint8 elbuf     : 1;       // end of lbuf
			uint8 slbuf     : 1;       // start of lbuf
		};
		uint8 frag_num_std;                // SW: total number of fragments (!PairRxLfrag)
	};
	union {
		uint8  flags;                       // SW: lbuf flags extension
		uint8  wi_cnt;                      // SW: Total WI cnt
	};
	uint16 frag_len;                            // SW: misc: total length of fragments
	union {                                     //
		// for LBF_RX_FRAG
		struct {
			uint16 rx_misc16;           // SW: unused in RX
			uint8  prx_flags;           // SW: PairRxLfrag flags
#if defined(BCMDBG_POOL)
			uint8  poolstate : 4;	/**< BCMDBG_POOL stats collection */
			uint8  poolid    : 4;	/**< pktpool ID */
#else  /* ! BCMDBG_POOL byte access is faster than 4bit access */
			uint8  poolid;			/**< entire byte is used for performance */
#endif /* ! BCMDBG_POOL */
		};
		struct {                                //
			uint16 flowring_id;             // HW: Flowring Id
			// Stale value in non-PROP_TXSTATUS builds; SW shouldn't use rd_idx.
			// Can be re-purposed
			uint16 rd_idx;			// HW: Flowring RD index
		} tx;                                   // HW: used in TX
	};                                          //

	union {
		uint32 host_pktid[HWA_PP_PKT_FRAGINFO_MAX];
		// RX only has one FRAGINFO and FRAGINFO1-(LB_FRAG2) is repurposed for RCH.
		// so we can repurpose FRAGINFO2..(max-1).
		// TX may use all 4 FRAGINFO, we cannot repurpose FRAGINFO1..(max-1).
		// Since TX only need PKTFRAGSZ size of data buffer, so we repurpose
		// first 7 or 9 words of data_buffer.

		// for LBF_RX_FRAG, HWA2.3
		struct {
			uint32 RSVD_FIELD[HWA_PP_PKT_FRAGINFO_MAX-2];	//host_pktid[0..(max-3)]
			// Repurpose host_pktid[2..3] for LBF_RX_FRAG
			uchar  *head;	//host_pktid[max-2]
			uchar  *end;	//host_pktid[max-1]
		} ptrs_hwa23;
	};

	union {
		uint16 host_datalen[HWA_PP_PKT_FRAGINFO_MAX];

		// for LBF_RX_FRAG, HWA2.3
		struct {
			uint16 RSVD_FIELD;			// host_datalen[0]
			union {
				uint16 RSVD_FIELD;		// host_datalen[1]
				uint16 sduidx;			// RCH: Repurposed to save sduidx
			};
			uint16 RSVD_FIELD[HWA_PP_PKT_FRAGINFO_MAX-2];	// host_datalen[2..(max-1)]
		};
	};

	union {
		dma64addr_t data_buf_haddr64[HWA_PP_PKT_FRAGINFO_MAX];
		// Rx: 24 or 56 Bytes data_buf_haddr64[1..(max-1)] memory can
		// be used for data_buffer
		// Note: RX: in HWA_PP_PKT_320B mode, we can drain more memory
		// from host_pktid and host_datalen.

		// for LBF_RX_FRAG, HWA2.4: PairRxLfrag
		// Repurpose last data_buf_haddr64
		// It only be used when frag_num < HWA_PP_PKT_FRAGINFO_MAX
		struct {
			dma64addr_t RSVD_FIELD[HWA_PP_PKT_FRAGINFO_MAX-1];
			uchar       *head;
			uchar       *end;
		} ptrs_hwa24;
	};
} hwa_pp_lbuf_fraginfo_t;

// Packet Pager compliant Lbuf Context structure
struct lbuf {
	union {
		uint8   u8[HWA_PP_PKTCONTEXT_BYTES];
		uint32 u32[HWA_PP_PKTCONTEXT_WORDS];
		struct {
		    hwa_pp_lbuf_control_t  control;         // Lbuf Control Header
		    hwa_pp_lbuf_pkttag_t   pkttag;          // Lbuf Packet Tage
		    hwa_pp_lbuf_fraginfo_t fraginfo;        // Lbuf Host Fragment Info
		};
	};
};

typedef struct lbuf hwa_pp_lbuf_context_t;

// Set the LBUFSZ equal to LBUFFRAGSZ.  Because we need head, end pointers we
// only can use the space in hwa_pp_lbuf_fraginfo_t
#define	LBP(lb)               ((struct lbuf *)(lb))
#define	LBUFSZ                ((int)sizeof(struct lbuf))
#define	LBFP(lb)              LBP(lb)
#define LBUFFRAGSZ            LBUFSZ
// Reserve 7 or 9 words for MGMT pkt when allocate from heap
// First 3 words is repurposed for for LBF_TX_FRAG.
// For non-PQP driver, HWA_PP_PKTDATABUF_TXFRAG_RESV_EXT_WORDS is 4 or 6
// depending on the value of HWA_PP_PKT_FRAGINFO_MAX
// For PQP driver, HWA_PP_PKTDATABUF_TXFRAG_RESV_EXT_WORDS is 4.
// So reserved size will be 7(3+4) or 9(3+6) words.
#define	LBUFMGMTSZ            ((int)sizeof(struct lbuf) + HWA_PP_PKTDATABUF_TXFRAG_RESV_BYTES)

#define LBUFBASIC             LBUFSZ

// Packet Pager manages Lbuf packets in Dongle and Host Packet Pools
// Packet Pager compliant Lbuf Context structure and Data buffer
typedef union hwa_pp_lbuf {
	uint8   u8[HWA_PP_PKTCONTEXT_BYTES + HWA_PP_PKTDATABUF_BYTES];
	uint32 u32[HWA_PP_PKTCONTEXT_WORDS + HWA_PP_PKTDATABUF_WORDS];
	struct {
		hwa_pp_lbuf_context_t context;
		union {
			uint8             data_buffer[HWA_PP_PKTDATABUF_BYTES];

			// TX may use all FRAGINFO, we cannot repurpose above FRAGINFO 1..(max-1).
			// Since TX only need PKTFRAGSZ size of data buffer, so we repurpose
			// first 7 or 9 words of data_buffer here.

			// for LBF_TX_FRAG, 7 or 9 words
			struct {
				// Repurpose 7 or 9 words of databuffer for LBF_TX_FRAG
				// MGMT pkt also need these fields for processing
				union {
					uchar	  *txreset; // zero from here for 7 or 9 words
					uchar	  *head;
				};
				uchar	      *end;
				uint16	      headroom;
#if defined(BCMDBG_POOL)
				uint8	      poolstate : 4;
				uint8	      poolid	: 4;
#else
				uint8	      poolid;
#endif /* ! BCMDBG_POOL */
				uint8	      RSVD_FIELD;

				union {
#if defined(HNDPQP)
					struct { // HNDPQP: Packet's Host BM context
						union {
							uint32 page;
							struct {
								uint16  id; // HBM pkt ID
								// next HBM seg's tail HBM id
								uint16  seg_id;
							};
						};
						uintptr next; // Host BM PKTNEXT list
						uintptr link; // Host BM PKTLINK list
						uint32 RSVD_FIELD;
					} hbm_pkt;
#endif /* HNDPQP */
					uint32 RSVD_FIELD[4];
				};
				uint8   databuf_txfrag[HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES];
			};
		};
	};
} hwa_pp_lbuf_t;

#define	PPLBUF(lb)                  ((hwa_pp_lbuf_t *)(lb))
#define HWA_PP_LBUF_SZ              (sizeof(hwa_pp_lbuf_t))

// HWA2.4: PairRxLfrag
// HWA2.5: MPDURxLfrag

// MPDUext Lfrag Control Header
#if defined(MPDURXLFRAG)
#define HWA_PP_EXT_PKTCONTROL_WORDS     4
#define HWA_PP_EXT_FRAGINFO_WORDS       29
#define HWA_PP_EXT_DATABUF_RESV_WORDS   6 // head 4B, end 4B, rxcpl_id 2B*8 = 16B
/* Note: In MRX mode, use the HWA_PP_EXT_DATABUF_ALIGN_WORDS to make
 * the HWA_PP_EXT_DATABUF_OFFSET_BYTES in 8 bytes alignment.
 * After SW driver grabs the extra info from MAC::FragNum, SW can reuse this 4B
 * space as the rxcpl_id space.
 */
#define HWA_PP_EXT_DATABUF_ALIGN_WORDS -1
#else
#define HWA_PP_EXT_PKTCONTROL_WORDS     3
#define HWA_PP_EXT_FRAGINFO_WORDS       0
#define HWA_PP_EXT_DATABUF_RESV_WORDS   7 // head 4B, end 4B, rxcpl_id 2B*7 = 14B, pad 6B
#define HWA_PP_EXT_DATABUF_ALIGN_WORDS  0
#endif // MPDURXLFRAG
#define HWA_PP_EXT_PKTCONTEXT_WORDS     (HWA_PP_EXT_PKTCONTROL_WORDS + HWA_PP_EXT_FRAGINFO_WORDS)
#define HWA_PP_EXT_PKTCONTROL_BYTES     (HWA_PP_EXT_PKTCONTROL_WORDS * NBU32)
#define HWA_PP_EXT_FRAGINFO_BYTES       (HWA_PP_EXT_FRAGINFO_WORDS * NBU32)
#define HWA_PP_EXT_PKTCONTEXT_BYTES     (HWA_PP_EXT_PKTCONTEXT_WORDS * NBU32)

// MPDUext Lfrag DataBuf
#define HWA_PP_EXT_DATABUF_RESV_BYTES   (HWA_PP_EXT_DATABUF_RESV_WORDS * NBU32)
#define HWA_PP_EXT_DATABUF_WORDS \
	(HWA_PP_PKTCONTEXT_WORDS + HWA_PP_PKTDATABUF_WORDS - HWA_PP_EXT_PKTCONTEXT_WORDS)
#define HWA_PP_EXT_DATABUF_BYTES        (HWA_PP_EXT_DATABUF_WORDS * NBU32)
#define HWA_PP_EXT_DATABUF_MAX_BYTES \
	(HWA_PP_EXT_DATABUF_BYTES - HWA_PP_EXT_DATABUF_RESV_BYTES)
#define HWA_PP_EXT_DATABUF_OFFSET_WORDS \
	(HWA_PP_EXT_PKTCONTEXT_WORDS + HWA_PP_EXT_DATABUF_RESV_WORDS + \
	HWA_PP_EXT_DATABUF_ALIGN_WORDS)
#define HWA_PP_EXT_DATABUF_OFFSET_BYTES (HWA_PP_EXT_DATABUF_OFFSET_WORDS * NBU32)

/* Generic flags information of MPDUext */
#define LBEXTF_DROP                     0x00000001 // Truncated MSDU, drop indication

// MPDUext Lfrag Control Header
typedef struct hwa_pp_lbuf_ext_control {
	uint16       pkt_mapid;               // HW: slot index in HostPktPool
	union {
		uint8    frag_num_hw;         // HW: total number of fragments
		struct {
			uint8 frag_num : 6;   // SW: frag number of mpduext
			uint8 elbuf    : 1;   // SW: end of lbuf
			uint8 slbuf    : 1;   // SW: start of lbuf
		};
	};
	uint8        flags;                   // HW: i.e. MSDU count over the limit
	uchar       *data;                    // HW: address of start of data in Lbufext
	struct lbuf *link;                    // SW: frame(MPDU) list
#if defined(MPDURXLFRAG)
	struct lbuf_ext *next;                // HW: frame(MPDUext) list
#endif
} hwa_pp_lbuf_ext_control_t;

#if defined(MPDURXLFRAG)

// 8 RPH in MPDUEXT.FRAGINFO
#define HWA_PP_EXT_FRAGINFO_MAX     HWA_PP_PKT_FRAGINFO_MAX

// MPDUext Lfrag Host Fragment Info
typedef struct hwa_pp_lbuf_ext_fraginfo {
	union {
		uint8   u8[HWA_PP_EXT_FRAGINFO_BYTES];
		uint32 u32[HWA_PP_EXT_FRAGINFO_WORDS];
		struct {
			/*
			 * Indicates number of HW Rx Status (MSDUs) in next
			 * MPDUext Lbufext DataBuf. (0~7)
			 * It also indicates how many RPH is valid in current MPDUext.
			 */
			uint8       frag_num;      // HW: number of fragments in next MPDUext
			uint8       RSVD_FIELD[3]; // SW
			uint32      host_pktid[HWA_PP_EXT_FRAGINFO_MAX];   // HW
			dma64addr_t data_buf_haddr64[HWA_PP_EXT_FRAGINFO_MAX]; // HW
			uint16      host_datalen[HWA_PP_EXT_FRAGINFO_MAX]; // HW
		};
	};
} hwa_pp_lbuf_ext_fraginfo_t;
#define HWA_PP_EXT_FRAGNUM_MAX      HWA_PP_PKT_FRAGINFO_MAX
#else
#define HWA_PP_EXT_FRAGNUM_MAX      HWA_PP_PKT_FRAGINFO_MAX-1
#endif /* MPDURXLFRAG */

struct lbuf_ext {
	union {
		uint8   u8[HWA_PP_EXT_PKTCONTEXT_BYTES];
		uint32 u32[HWA_PP_EXT_PKTCONTEXT_WORDS];
		struct {
		    hwa_pp_lbuf_ext_control_t  control;  // Lbufext Control Header
#if defined(MPDURXLFRAG)
		    hwa_pp_lbuf_ext_fraginfo_t fraginfo; // Lbufext Host Fragment Info
#endif
		};
	};
};

typedef struct lbuf_ext hwa_pp_lbuf_ext_context_t;

// MPDUext Lfrag Context structure
// MPDUext Lfrag has same size as hwa_pp_lbuf.
typedef union hwa_pp_lbuf_ext {
	uint8   u8[HWA_PP_PKTCONTEXT_BYTES + HWA_PP_PKTDATABUF_BYTES];
	uint32 u32[HWA_PP_PKTCONTEXT_WORDS + HWA_PP_PKTDATABUF_WORDS];
	struct {
		hwa_pp_lbuf_ext_context_t context;
		// SW Reserve area
		union {
			uint8   resv_u8[HWA_PP_EXT_DATABUF_RESV_BYTES];
			uint32 resv_u32[HWA_PP_EXT_DATABUF_RESV_WORDS];
			struct {
				uchar   *head;                             //  4B: for LB_HEAD_R_EXT
				uchar   *end;                              //  4B: for LB_END_R_EXT
				uint16  rxcpl_id[HWA_PP_PKT_FRAGINFO_MAX]; // 16B: RxCpl infoID
			};
		};
		uint8            databuf[HWA_PP_EXT_DATABUF_MAX_BYTES];
	};
} hwa_pp_lbuf_ext_t;

#define PRX_MAC_FRAGNUM_START_SHIFT 31
#define PRX_MAC_FRAGNUM_START_MASK  (0x1 << PRX_MAC_FRAGNUM_START_SHIFT)
#define PRX_MAC_FRAGNUM_END_SHIFT   30
#define PRX_MAC_FRAGNUM_END_MASK    (0x1 << PRX_MAC_FRAGNUM_END_SHIFT)
#define PRX_MAC_FRAGNUM_DROP_SHIFT  20
#define PRX_MAC_FRAGNUM_DROP_MASK   (0x1 << PRX_MAC_FRAGNUM_DROP_SHIFT)
#define PRX_MAC_FRAGNUM_FN_SHIFT    0
#define PRX_MAC_FRAGNUM_FN_MASK     0xFF

#define	LBEXTP(lb)                     ((struct lbuf_ext *)(lb))
#define	PPLBUFEXT(lb)                  ((hwa_pp_lbuf_ext_t *)(lb))

// PairRxLfrag use all FRAGINFO fields for 8-in-1 MSDU
#define HWA_PP_RXLFRAG_DATABUF_OFFSET_WORDS_PAIR   HWA_PP_PKTCONTEXT_WORDS

// Below are specified in 4B words
// Only a single dma64addr_t needed for RxLfrag, re-purposed for databuffer
#define HWA_PP_RXLFRAG_DATABUF_OFFSET_WORDS_STD    \
	(HWA_PP_PKTCONTEXT_WORDS - \
	 ((sizeof(dma64addr_t) * (HWA_PP_PKT_FRAGINFO_MAX - 1)) / NBU32))

#define HWA_PP_RXLFRAG_DATABUF_OFFSET_WORDS \
	(g_prx_en ? HWA_PP_RXLFRAG_DATABUF_OFFSET_WORDS_PAIR : \
	HWA_PP_RXLFRAG_DATABUF_OFFSET_WORDS_STD)

#define HWA_PP_RXLFRAG_DATABUF_OFFSET	(HWA_PP_RXLFRAG_DATABUF_OFFSET_WORDS * NBU32)

#define HWA_PP_RXLFRAG_DATABUF_LEN_WORDS ((HWA_PP_LBUF_SZ / NBU32) - \
	HWA_PP_RXLFRAG_DATABUF_OFFSET_WORDS)
#define HWA_PP_RXLFRAG_DATABUF_LEN	(HWA_PP_RXLFRAG_DATABUF_LEN_WORDS * NBU32)

/* Request HW to copy dasa_type 14B to data_offset unit is word(32-bit) for TxLfrag */
#ifndef HWA_ETHER_TYPE_2_OFFSET
#define HWA_ETHER_TYPE_2_OFFSET		14
#endif

#define HWA_TXPOST_DATA_OFFSET_WORDS \
	(ROUNDUP((HWA_PP_PKTDATABUF_TXFRAG_RESV_BYTES + PKTFRAGSZ - HWA_ETHER_TYPE_2_OFFSET), \
	NBU32) / NBU32)
#define HWA_TXPOST_DATA_OFFSET_BYTES	(HWA_TXPOST_DATA_OFFSET_WORDS * NBU32)
#define HWA_TXPOST_ETHTYPE_OFFSET_BYTES	(HWA_TXPOST_DATA_OFFSET_BYTES + HWA_ETHER_ADDR_LEN*2)

/* Total maximum packet buffer size including lbuf header */
#define MAXPKTBUFSZ (MAXPKTDATABUFSZ + LBUFSZ)

/* 4 bytes tso header + 32 bytes of PSM descriptor + 56 bytes of d11 header */
#define MAXPKTFRAGDATABUFSZ TXOFF

/* Total maximum Tx packet buffer size including lbuf_frag header */
#define MAXPKTFRAGSZ	(MAXPKTFRAGDATABUFSZ + LBUFFRAGSZ)

/* 12bytes [RPH] + 12bytes SWRxstatus + 40bytesHWRxstatus + 14bytes plcp
 *  + 4bytes pad + 50bytes d11 hdr + 16 bytes copy count  =  148
 */
#ifndef MAXPKTRXFRAGDATABUFSZ
#define MAXPKTRXFRAGDATABUFSZ 148
#endif

#define MAXPKTRXFRAGSZ  (MAXPKTRXFRAGDATABUFSZ + LBUFFRAGSZ)

#define LB_FRAG1			0
#define LB_FRAG2			1
#define LB_FRAG3			2
#define LB_FRAG4			3
#if defined(HWA_PP_PKT_320B)
#define LB_FRAG5			4
#define LB_FRAG6			5
#define LB_FRAG7			6
#define LB_FRAG8			7
#endif

#if defined(HWA_PP_PKT_320B)
#define LB_FRAG_PCAP			LB_FRAG7
#define LB_FRAG_HME			LB_FRAG8
#define LB_FRAG_EXTBUF			LB_FRAG8
#else
#define LB_FRAG_PCAP			LB_FRAG3
#define LB_FRAG_HME			LB_FRAG4
#define LB_FRAG_EXTBUF			LB_FRAG4
#endif

/* prototypes */
extern struct lbuf *lb_init(struct lbuf *lb, enum lbuf_type lb_type, uint lb_sz);

extern struct lbuf *lb_alloc_header(void *data, uint size, enum lbuf_type lbuf_type,
	void *call_site);
extern struct lbuf *lb_alloc(uint size, enum lbuf_type lbuf_type, void *call_site);
extern struct lbuf *lb_clone(struct lbuf *lb, int offset, int len, void *call_site);
extern struct lbuf *lb_dup(struct lbuf *lb, void *call_site);

extern void lb_free(struct lbuf *lb);
#if defined(HNDPQP) && !defined(HWA_PKTPGR_PQP)
extern void pqp_lb_free(struct lbuf *lb);
#endif /* HNDPQP  && !HWA_PKTPGR_PQP */
extern void mgmt_lb_free(struct lbuf *lb);
extern void lb_resetpool(struct lbuf *lb, uint16 len);

typedef bool (*lbuf_free_cb_t)(void* arg, void* p);
extern void lbuf_free_register(lbuf_free_cb_t cb, void* arg);

typedef void (*lbuf_free_global_cb_t)(struct lbuf *lb);
extern void lbuf_free_cb_set(lbuf_free_global_cb_t lbuf_free_cb);
extern void lb_clear_pkttag(struct lbuf *lb);

/* Attach data buffer to lbuf */
extern void lb_set_buf(struct lbuf *lb, void *buf, uint size);
extern void lb_set_txbuf(struct lbuf *lb, void *buf, uint size);

/* The head, end are in different location in different mode */
/* In Paired RxLfrag mode, we still set COPY_CNT_BYTES to 4 (16 bytes).
 * The reservation of 8 bytes for head and end pointers in DataBuf is not allow anymore.
 * The head and end pointers of a Paired RxLfrag packet can be in two locations.
 * 1. In fraginfo::data_buf_haddr64[7] when the FragNum of the Paired RxLfrag is less then 8
 * 2. In the MPDUext Lfrag reserved area, when the FragNum of the Paired RxLfrag is 8
 */
#define LB_HEAD_R_EXT(lb) (PPLBUFEXT(LBP(lb)->control.mpduext)->head)
#define LB_END_R_EXT(lb) (PPLBUFEXT(LBP(lb)->control.mpduext)->end)

#define LB_HEAD_R(lb) (g_prx_en ? \
	((LBFP(lb)->fraginfo.prx_flags & PRX_LBF_RPH_FULL) ? LB_HEAD_R_EXT(lb) : \
	(LBFP(lb)->fraginfo.ptrs_hwa24.head)) : (LBFP(lb)->fraginfo.ptrs_hwa23.head))

#define LB_END_R(lb) (g_prx_en ? \
	((LBFP(lb)->fraginfo.prx_flags & PRX_LBF_RPH_FULL) ? LB_END_R_EXT(lb) : \
	(LBFP(lb)->fraginfo.ptrs_hwa24.end)) : (LBFP(lb)->fraginfo.ptrs_hwa23.end))

#define LB_SET_HEAD_R(lb, h) do { \
	if (g_prx_en) { \
		if (LBFP(lb)->fraginfo.prx_flags & PRX_LBF_RPH_FULL) \
			LB_HEAD_R_EXT(lb) = (h); \
		else { \
			LBFP(lb)->fraginfo.ptrs_hwa24.head = (h); \
			if (!g_prx_locked) \
				LBFP(lb)->fraginfo.ptrs_hwa23.head = (h); \
		} \
	} else { \
		LBFP(lb)->fraginfo.ptrs_hwa23.head = (h); \
	} \
} while (0)

#define LB_SET_END_R(lb, e) do { \
	if (g_prx_en) { \
		if (LBFP(lb)->fraginfo.prx_flags & PRX_LBF_RPH_FULL) \
			LB_END_R_EXT(lb) = (e); \
		else { \
			LBFP(lb)->fraginfo.ptrs_hwa24.end = (e); \
			if (!g_prx_locked) \
				LBFP(lb)->fraginfo.ptrs_hwa23.end = (e); \
		} \
	} else { \
		LBFP(lb)->fraginfo.ptrs_hwa23.end = (e); \
	} \
} while (0)

#define LB_HEAD_T(lb) (PPLBUF(lb)->head)
#define LB_END_T(lb) (PPLBUF(lb)->end)
#define LB_HEAD(lb) ((LBFP(lb)->control.flags & (LBF_TX_FRAG | LBF_MGMT_TX_PKT)) ? \
	LB_HEAD_T(lb) : LB_HEAD_R(lb))
#define LB_END(lb)  ((LBFP(lb)->control.flags & (LBF_TX_FRAG | LBF_MGMT_TX_PKT)) ? \
	LB_END_T(lb) : LB_END_R(lb))

/* poolstate, poolid in fraginfo field or data buffer */
#if defined(BCMDBG_POOL)
#define LB_POOLSTATE(lb) ((LBFP(lb)->control.flags & (LBF_TX_FRAG | LBF_MGMT_TX_PKT)) ? \
	PPLBUF(lb)->poolstate : LBFP(lb)->fraginfo.poolstate)
#endif
#define LB_POOL(lb) ((LBFP(lb)->control.flags & (LBF_TX_FRAG | LBF_MGMT_TX_PKT)) ? \
	PPLBUF(lb)->poolid : LBFP(lb)->fraginfo.poolid)

/* GNU macro versions avoid the -fno-inline used in ROM builds. */
#define lb_sane(lb)  TRUE

#define lb_set_head(lb, head) ({ \
	if (LBFP(lb)->control.flags & (LBF_TX_FRAG | LBF_MGMT_TX_PKT)) { \
		LB_HEAD_T(lb) = (head); \
	} else { \
		LB_SET_HEAD_R(lb, head); \
	} \
})

#define lb_set_end(lb, end) ({ \
	if (LBFP(lb)->control.flags & (LBF_TX_FRAG | LBF_MGMT_TX_PKT)) { \
		LB_END_T(lb) = (end); \
	} else { \
		LB_SET_END_R(lb, end); \
	} \
})

#define lb_head(lb) ({ \
	ASSERT(lb_sane(lb)); \
	LB_HEAD(lb); \
})

#define lb_end(lb) ({ \
	ASSERT(lb_sane(lb)); \
	LB_END(lb); \
})

#define lb_push(lb, _len) ({ \
	uint __len = (_len); \
	ASSERT(lb_sane(lb)); \
	ASSERT(((lb)->control.data - __len) >= LB_HEAD(lb)); \
	if (__len > (uint)((lb)->control.data - LB_HEAD(lb))) \
		__len = (uint)((lb)->control.data - LB_HEAD(lb)); \
	(lb)->control.data -= __len; \
	(lb)->control.len += __len; \
	(lb)->control.data; \
})

#define lb_pull(lb, _len) ({ \
	uint __len = (_len); \
	ASSERT(lb_sane(lb)); \
	ASSERT(__len <= (lb)->control.len); \
	if (__len > (lb)->control.len) __len = (lb)->control.len; \
	(lb)->control.data += __len; \
	(lb)->control.len -= __len; \
	(lb)->control.data; \
})

#define lb_setlen(lb, _len) ({ \
	uint __len = (_len); \
	ASSERT(lb_sane(lb)); \
	ASSERT((lb)->control.data + __len <= LB_END(lb)); \
	if (((lb)->control.data + __len) > LB_END(lb)) \
		__len = (uint)(LB_END(lb) - (lb)->control.data); \
	(lb)->control.len = (__len); \
})

#define lb_pri(lb) ({ \
	ASSERT(lb_sane(lb)); \
	((lb)->control.flags & LBF_PRI); \
})

#define lb_setpri(lb, pri) ({ \
	uint _pri = (pri); \
	ASSERT(lb_sane(lb)); \
	ASSERT((_pri & LBF_PRI) == _pri); \
	(lb)->control.flags = ((lb)->control.flags & ~LBF_PRI) | (_pri & LBF_PRI); \
})

#define lb_msgtrace(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_MSGTRACE) != 0); \
})

#define lb_setmsgtrace(lb, set) ({ \
	ASSERT(lb_sane(lb)); \
	if (set) \
		(lb)->control.flags |= LBF_MSGTRACE; \
	else \
		(lb)->control.flags &= ~LBF_MSGTRACE; \
})

#define lb_dataoff(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.dataOff; \
})

#define lb_setdataoff(lb, _dataOff) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.dataOff = _dataOff; \
})

#define lb_isclone(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_CLONE) != 0); \
})

#define lb_is_txfrag(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_TX_FRAG) != 0); \
})

#define lb_set_txfrag(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_TX_FRAG; \
})

#define lb_clr_txfrag(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_TX_FRAG; \
})

/* TXP frag */
#define lb_is_txpfrag(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_TXP_FRAG) != 0); \
})

#define lb_set_txpfrag(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_TXP_FRAG; \
})

#define lb_clr_txpfrag(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_TXP_FRAG; \
})

/* TXS frag */
#define lb_is_txsfrag(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_TXS_FRAG) != 0); \
})

#define lb_set_txsfrag(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_TXS_FRAG; \
})

#define lb_clr_txsfrag(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_TXS_FRAG; \
})

#define lb_is_rxfrag(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_RX_FRAG) != 0); \
})

#define lb_set_rxfrag(lb) ({ \
	(lb)->control.flags |= LBF_RX_FRAG; \
})
#define lb_clr_rxfrag(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_RX_FRAG; \
})
#define lb_is_frag(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & (LBF_TX_FRAG | LBF_RX_FRAG)) != 0); \
})

/* mlo bcmc seq */
#define PKTMLOBCMCSEQNO(lb) ({ \
	ASSERT(lb_sane(lb)); \
	LBFP(lb)->control.txpost.mlo_bcmc_seqno; \
})

#define PKTSETMLOBCMCSEQNO(lb, seqno) ({ \
	ASSERT(lb_sane(lb)); \
	LBFP(lb)->control.txpost.mlo_bcmc_seqno = (seqno); \
})

/** Cache Flow Processing lbuf macros */
#define lb_is_cfp(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_CFP_PKT) != 0); \
})

#define lb_get_cfp_flowid(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flowid; \
})

#define PKTCLASSID(lb) ({ \
	ASSERT(lb_sane(lb)); \
	LBFP(lb)->control.txpost.classid; \
})

#define PKTSETCLASSID(lb, id) ({ \
	ASSERT(lb_sane(lb)); \
	LBFP(lb)->control.txpost.classid = (id); \
})

#define lb_set_cfp_flowid(lb, cfp_flowid) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_CFP_PKT; \
	(lb)->control.flowid = (cfp_flowid); \
})

#define lb_clr_cfp_flowid(lb, cfp_flowid) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_CFP_PKT; \
	(lb)->control.flowid = (cfp_flowid); \
})

#define lb_typeevent(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_PKT_EVENT) != 0); \
})

#define lb_settypeevent(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_PKT_EVENT; \
})

#define lb_ischained(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_CHAINED) != 0); \
})

#define lb_setchained(lb) ({ \
	ASSERT(lb_sane(lb)); \
	((lb)->control.flags |= LBF_CHAINED); \
})

#define lb_clearchained(lb) ({ \
	ASSERT(lb_sane(lb)); \
	((lb)->control.flags &= ~LBF_CHAINED); \
})

#define lb_has_metadata(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_METADATA) != 0); \
})

#define lb_set_has_metadata(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_METADATA; \
})
#define lb_clr_has_metadata(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_METADATA; \
})

#define lb_has_heapbuf(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_HEAPBUF) != 0); \
})

#define lb_set_heapbuf(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_HEAPBUF; \
})

#define lb_clr_heapbuf(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_HEAPBUF; \
})

#define lb_set_norxcpl(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_NORXCPL; \
})

#define lb_clr_norxcpl(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_NORXCPL; \
})

#define lb_need_rxcpl(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_NORXCPL) == 0); \
})

#define lb_set_rch(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_RCH; \
})

#define lb_clr_rch(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_RCH; \
})

#define lb_is_rch(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_RCH) != 0); \
})

#define lb_altinterface(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_ALT_INTF) != 0); \
})

#define lb_set_pktfetched(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_PKTFETCHED; \
})

#define lb_clr_pktfetched(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_PKTFETCHED; \
})

#define lb_is_pktfetched(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_PKTFETCHED) != 0); \
})

#define lb_set_frwd_pkt(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_FRWD_PKT; \
})

#define lb_clr_frwd_pkt(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_FRWD_PKT; \
})

#define lb_is_frwd_pkt(lb) ({	\
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_FRWD_PKT) != 0); \
})

#define lb_setaltinterface(lb, set) ({ \
	ASSERT(lb_sane(lb)); \
	if (set) { \
		(lb)->control.flags |= LBF_ALT_INTF; \
	} else { \
		(lb)->control.flags &= ~LBF_ALT_INTF; \
	} \
})

#define lb_is_hwa_pkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_HWA_PKT) != 0); \
})

#define lb_set_hwa_pkt(lb) ({ \
	(lb)->control.flags |= LBF_HWA_PKT; \
})

#define lb_clr_hwa_pkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_HWA_PKT; \
})

#define lb_is_buf_alloc(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_BUF_ALLOC) != 0); \
})

#define lb_set_buf_alloc(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_BUF_ALLOC; \
})

#define lb_clr_buf_alloc(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_BUF_ALLOC; \
})

#define lb_is_rx_corrupted(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_RX_CORRUPTED) != 0); \
})

#define lb_set_rx_corrupted(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_RX_CORRUPTED; \
})

#define lb_clr_rx_corrupted(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_RX_CORRUPTED; \
})

#define lb_is_tx_corrupted(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_TX_CORRUPTED) != 0); \
})

#define lb_set_tx_corrupted(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_TX_CORRUPTED; \
})

#define lb_clr_tx_corrupted(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_TX_CORRUPTED; \
})

#define lb_is_hwa_3bpkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_HWA_3BPKT) != 0); \
})

#define lb_set_hwa_3bpkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_HWA_3BPKT; \
})

#define lb_clr_hwa_3bpkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_HWA_3BPKT; \
})

#define lb_is_mgmt_tx_pkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_MGMT_TX_PKT) != 0); \
})

#define lb_is_local_mgmt_tx_pkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & (LBF_MGMT_TX_PKT | LBF_HWA_DDBM_PKT)) == LBF_MGMT_TX_PKT); \
})

#define lb_data_is_local(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & (LBF_MGMT_TX_PKT | LBF_BUF_ALLOC)) != 0); \
})

#define lb_set_mgmt_tx_pkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_MGMT_TX_PKT; \
})

#define lb_clr_mgmt_tx_pkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_MGMT_TX_PKT; \
})

#define lb_is_hwa_hostreorder(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_HWA_HOSTREORDER) != 0); \
})

#define lb_set_hwa_hostreorder(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_HWA_HOSTREORDER; \
})

#define lb_clr_hwa_hostreorder(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_HWA_HOSTREORDER; \
})

/* PACK N WI */
#define lb_is_hwa_pack_n_wi(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_HWA_PACKNWI) != 0); \
})

#define lb_set_hwa_pack_n_wi(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_HWA_PACKNWI; \
})

#define lb_clr_hwa_pack_n_wi(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_HWA_PACKNWI; \
})

/* DDBM packet */
#define lb_is_hwa_ddbm_pkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_HWA_DDBM_PKT) != 0); \
})

#define lb_set_hwa_ddbm_pkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_HWA_DDBM_PKT; \
})

#define lb_clr_hwa_ddbm_pkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_HWA_DDBM_PKT; \
})

/* if set, lb_free() skips de-alloc
 * Keep the below as macros for now, as PKTPOOL macros are not defined here
 */
#define lb_setpool_tx(lb, set, _pool) ({ \
	if (set) { \
		ASSERT(POOLID(_pool) <= PKTPOOL_MAXIMUM_ID); \
		PPLBUF(lb)->poolid = POOLID(_pool); \
	} else { \
		PPLBUF(lb)->poolid = PKTPOOL_INVALID_ID; \
	} \
})

#define lb_setpool_rx(lb, set, _pool) ({ \
	if (set) { \
		ASSERT(POOLID(_pool) <= PKTPOOL_MAXIMUM_ID); \
		LBFP(lb)->fraginfo.poolid = POOLID(_pool); \
	} else { \
		LBFP(lb)->fraginfo.poolid = PKTPOOL_INVALID_ID; \
	} \
})

#define lb_setpool(lb, set, _pool) ({ \
	if (set) { \
		ASSERT(POOLID(_pool) <= PKTPOOL_MAXIMUM_ID); \
		if (LBFP(lb)->control.flags & (LBF_TX_FRAG | LBF_MGMT_TX_PKT)) { \
			PPLBUF(lb)->poolid = POOLID(_pool); \
		} else { \
			LBFP(lb)->fraginfo.poolid = POOLID(_pool); \
		} \
	} else { \
		if (LBFP(lb)->control.flags & (LBF_TX_FRAG | LBF_MGMT_TX_PKT)) { \
			PPLBUF(lb)->poolid = PKTPOOL_INVALID_ID; \
		} else { \
			LBFP(lb)->fraginfo.poolid = PKTPOOL_INVALID_ID; \
		} \
	} \
})

#define lb_getpool(lb) ({ \
	ASSERT(lb_sane(lb)); \
	ASSERT(LB_POOL(lb) <= PKTPOOL_MAXIMUM_ID); \
	PKTPOOL_ID2PTR(LB_POOL(lb)); \
})

#define lb_pool(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(LB_POOL(lb) != PKTPOOL_INVALID_ID); \
})

#ifdef BCMDBG_POOL
#define lb_poolstate(lb) ({ \
	ASSERT(lb_sane(lb)); \
	ASSERT(LB_POOLSTATE(lb) != PKTPOOL_INVALID_ID); \
	LB_POOLSTATE(lb); \
})

#define lb_setpoolstate(lb, state) ({ \
	ASSERT(lb_sane(lb)); \
	ASSERT(LB_POOL(lb) != PKTPOOL_INVALID_ID); \
	LB_POOLSTATE(lb) = (state); \
})
#endif

#define lb_80211pkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_80211_PKT) != 0); \
})

#define lb_set80211pkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_80211_PKT; \
})

#if defined(WL_MONITOR) || defined(BCM_PCAP)
#define lb_monpkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_MON_PKT) != 0); \
})

#define lb_setmonpkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_MON_PKT; \
})
#endif /* WL_MONITOR || BCM_PCAP */

#define lb_fragpush(lb, ix, _len) ({ \
	uint __len = (_len); \
	(lb)->fraginfo.data_buf_haddr64[ix].lo -= __len; \
	(lb)->fraginfo.host_datalen[(ix)] += __len; \
})

#define lb_fragpull(lb, ix, _len) ({ \
	uint __len = (_len); \
	ASSERT(__len <= (lb)->fraginfo.host_datalen[(ix)]); \
	(lb)->fraginfo.data_buf_haddr64[ix].lo += __len; \
	(lb)->fraginfo.host_datalen[(ix)] -= __len; \
})

#define lb_adj_data(lb, buf, sz, h) ({ \
	LB_HEAD_T(lb) = (uchar *)(buf); \
	LB_END_T(lb) = LB_HEAD_T(lb) + (sz); \
	(lb)->control.data = LB_HEAD_T(lb) + (h); \
})

#if defined(SW_PAGING_SWAP)
#define lb_is_dvmalloc_pkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(((lb)->control.flags & LBF_DVMALLOC_PKT) != 0); \
})

#define lb_set_dvmalloc_pkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags |= LBF_DVMALLOC_PKT; \
})

#define lb_clr_dvmalloc_pkt(lb) ({ \
	ASSERT(lb_sane(lb)); \
	(lb)->control.flags &= ~LBF_DVMALLOC_PKT; \
})
#endif /* SW_PAGING_SWAP */
#endif	/* _hnd_pp_lbuf_h_ */
