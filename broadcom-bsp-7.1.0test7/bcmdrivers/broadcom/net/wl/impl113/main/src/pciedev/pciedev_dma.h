/*
 * Generic Broadcom PCIE DMA engine SW interface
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
 * $Id: pciedev_dma.h $
 */

#ifndef _PCIEDEV_DMA_H_
#define _PCIEDEV_DMA_H_

#include <typedefs.h>
#include <osl_decl.h>
#include <siutils.h>
#include <sbhnddma.h>
#include <bcmutils.h>

/* for pktpool_t */
#ifdef BCMHME
#include <bcmpcie.h>
#endif

/* debug/trace */
#ifdef BCMDBG
#define	DMA_ERROR(args) if (di && (!(*di->msg_level & 1))); else printf args
#define	DMA_TRACE(args) if (di && (!(*di->msg_level & 2))); else printf args
#elif defined(BCMDBG_ERR) || defined(BCMDBG_TXSTALL)
#define	DMA_ERROR(args) if (di && (!(*di->msg_level & 1))); else printf args
#define	DMA_TRACE(args)
#else
#define	DMA_ERROR(args)
#define	DMA_TRACE(args)
#endif /* BCMDBG */

#define DMA_PRINT(args) printf args
#define	DMA_NONE(args)

#define d32txregs	dregs.d32_u.txregs_32
#define d32rxregs	dregs.d32_u.rxregs_32
#define txd32		dregs.d32_u.txd_32
#define rxd32		dregs.d32_u.rxd_32

#define d64txregs	dregs.d64_u.txregs_64
#define d64rxregs	dregs.d64_u.rxregs_64
#define txd64		dregs.d64_u.txd_64
#define rxd64		dregs.d64_u.rxd_64

/* BCM_DMA_TRANSCOHERENT */
#define DMA_TRANSCOHERENT(di)		((di)->trans_coherent)

#if defined(HNDDMA_RECLAIM_DMA_ATTACH)
	#define BCMATTACHFN_DMA_ATTACH(_fn)	BCMATTACHFN(_fn)
#else
	#define BCMATTACHFN_DMA_ATTACH(_fn)	(_fn)
#endif

#define	MAXNAMEL	14		/* 14 char names */

typedef void (*setup_context_t)(void *ctx, void *p, uint8 **desc0, uint16 *len0,
	uint8 **desc1, uint16 *len1);

/** dma engine software state */
typedef struct pciedev_dma {
	uint		*msg_level;	/* message level pointer */

	void		*osh;		/* os handle */
	si_t		*sih;		/* sb handle */

	union {
		struct {
			dma32regs_t	*txregs_32;	/* 32-bit dma tx engine registers */
			dma32regs_t	*rxregs_32;	/* 32-bit dma rx engine registers */
			dma32dd_t	*txd_32;	/* pointer to dma32 tx descriptor ring */
			dma32dd_t	*rxd_32;	/* pointer to dma32 rx descriptor ring */
		} d32_u;
		struct {
			dma64regs_t	*txregs_64;	/* 64-bit dma tx engine registers */
			dma64regs_t	*rxregs_64;	/* 64-bit dma rx engine registers */
			dma64dd_t	*txd_64;	/* pointer to dma64 tx descriptor ring */
			dma64dd_t	*rxd_64;	/* pointer to dma64 rx descriptor ring */
		} d64_u;
	} dregs;

	/** the number of lsb address bits that need to be zero for start of dma descriptor ring */
	uint16		dmadesc_align;

	uint16		ntxd;		/* # tx descriptors tunable */
	uint16		txin;		/* index of next descriptor to reclaim */
	uint16		txout;		/* index of next descriptor to post */
	void		**txp;		/* pointer to parallel array of pointers to packets */
	osldma_t	*tx_dmah;	/* DMA TX descriptor ring handle */
	dmaaddr_t	txdpa;		/* Aligned physical address of descriptor ring */
	uint32		txdalloc;	/* #bytes allocated for the ring */
	uint32		xmtptrbase;	/* When using unaligned descriptors, the ptr register
					 * is not just an index, it needs all 13 bits to be
					 * an offset from the addr register.
					 */
	uint16		txdalign;	/* #bytes added to alloc'd mem to align txd */

	uint16		nrxd;		/* # rx descriptors tunable */
	/**
	 * @rxin  Index of first posted descriptor to be reclaimed by firmware. The buffer that the
	 * descriptor points at may currently be either empty or filled by DMA.
	 */
	uint16		rxin;
	uint16		rxout;		/* index of next descriptor to post */
	void		**rxp;		/* pointer to parallel array of pointers to packets */
	osldma_t	*rx_dmah;	/* DMA RX descriptor ring handle */
	dmaaddr_t	rxdpa;		/* Aligned physical address of descriptor ring */
	uint32		rxdalloc;	/* #bytes allocated for the ring */
	uint32		rcvptrbase;	/* Base for ptr reg when using unaligned descriptors */
	uint32		rxdpahi;	/* High address of rxdpa for dongle uses BCMHME */
	uint16		rxdalign;	/* #bytes added to alloc'd mem to align rxd */

	/* tunables */
	uint16		rxbufsize;	/* rx buffer size in bytes,
					 * not including the extra headroom
					 */
	uint		nrxpost;	/* # rx buffers to keep posted */
	uint		rxoffset;	/* rxcontrol offset */
	uint		ddoffsetlow;	/* add to get dma address of descriptor ring, low 32 bits */
	uint		rxddoffsethigh;	/*   high 32 bits for rx direction */
	uint		txddoffsethigh;	/*   high 32 bits for tx direction */
	uint		dataoffsetlow;	/* add to get dma address of data buffer, low 32 bits */
	uint		dataoffsethigh;	/*   high 32 bits */
	uint8		rxburstlen;	/* burstlen field for rx (for cores supporting burstlen) */
	uint8		txburstlen;	/* burstlen field for tx (for cores supporting burstlen) */
	uint8		txmultioutstdrd;	/* tx multiple outstanding reads */
	uint8		txprefetchctl;	/* prefetch control for tx */
	uint8		txprefetchthresh;	/* prefetch threshold for tx */
	uint8		rxprefetchctl;	/* prefetch control for rx */
	uint8		rxprefetchthresh;	/* prefetch threshold for rx */
	uint8		txchanswitch;	/* channel switch for rx */
	pktpool_t	*pktpool;	/* pktpool */

	uint32		d64_xs0_cd_mask; /* tx current descriptor pointer mask */
	uint32		d64_xs1_ad_mask; /* tx active descriptor mask */
	uint32		d64_rs0_cd_mask; /* rx current descriptor pointer mask */
	uint16		rs0cd;		/* cached value of rcvstatus0 currdescr */
	uint16		xs0cd;		/* cached value of xmtstatus0 currdescr */
	uint		txavail;	/* txavail descriptor */
	uint		rxavail;	/* rxavail descriptor */

	/* bools combined into as few bytes as possible */
	bool		addrext:1;	/* this dma engine supports DmaExtendedAddrChanges */
	uint8		rxwaitforcomplt;
	char		name[MAXNAMEL];	/* callers name for diag msgs */

	/* PLEASE READ THE BELOW before adding new fields
	 * before adding new small fields at the end, please look at the above struct and see
	 * if you could Squeeze the field in the known alignment holes...point is dma_attach is not
	 * an aatachfn, because there are cases where this gets called run time for some compiles
	*/
	uint32		d64_rs1_ad_mask; /* rx active descriptor pointer mask */

	uint32          trans_coherent; /* coherent per transaction */
	void		*ctx;		/* context for dma users */
	setup_context_t	fn;		/* callback function for dma users */
	uint32		dd64_size;	/* size of dma64 descriptor */
	void		*wlc_ctx;

} pciedev_dma_t;

/* descriptor bumping macros */
#define	XXD(x, n)	((x) & ((n) - 1))	/* faster than %, but n must be power of 2 */
#define	TXD(x)		XXD((x), di->ntxd)
#define	RXD(x)		XXD((x), di->nrxd)
#define	RXDPERHANDLE(x, handler)		(XXD((x), handler->nrxd))

#define	NEXTTXD(i)	TXD((i) + 1)
#define	PREVTXD(i)	TXD((i) - 1)
#define	NEXTRXD(i)	RXD((i) + 1)
#define	PREVRXD(i)	RXD((i) - 1)
#define	PREVNRXD(i, n)	((i < n) ? (di->nrxd - (n - i)) : (i - n))

#define	NTXDACTIVE(h, t)	TXD((t) - (h))
/**
 * @NRXDACTIVE  From the firmware perspective: the number of yet empty descriptors that are
 *              available for hardware to be filled. Note that since the last time firmware
 *              updated its status, it could well be that dma hardware already filled (part of)
 *              these descriptors. In that case, NRXDACTIVE() would return a stale status, unless
 *              the firmware re-reads hardware registers and updated its di->rxin and di->rxout
 *              pointers accordingly.
 */
#define	NRXDACTIVE(h, t)	RXD((t) - (h))
#define	NRXDACTIVEPERHANDLE(h, t, handler)		(RXDPERHANDLE(((t) - (h)), handler))

/* macros to convert between byte offsets and indexes */
#define	B2I(bytes, size)	((uint16)((bytes) / (size)))
#define	I2B(index, size)	((index) * (size))

#define	PCI32ADDR_HIGH		0xc0000000	/* address[31:30] */
#define	PCI32ADDR_HIGH_SHIFT	30		/* address[31:30] */

#define	PCI64ADDR_HIGH		0x80000000	/* address[63] */
#define	PCI64ADDR_HIGH_SHIFT	31		/* address[63] */

void pciedev_dma64_dd_upd_64_from_params(pciedev_dma_t *di, dma64dd_t *ddring, dma64addr_t pa,
	uint outidx, uint32 *flags, uint32 bufcount);

#define DMA64_DD_PARITY(dd)  parity32((dd)->addrlow ^ (dd)->addrhigh ^ (dd)->ctrl1 ^ (dd)->ctrl2)
#define DMA64_DD_SHORT_PARITY(dd)  parity32((dd)->ctrl1 ^ (dd)->ctrl2)

#define PCIEDEV_DMA64_LD_UPD(di, new_ld, tx) \
({ \
	dma64regs_t *_d64regs = (tx) ? (di)->d64txregs : (di)->d64rxregs; \
	uint32 _ptrbase = (tx) ? (di)->xmtptrbase : (di)->rcvptrbase; \
	W_REG((di)->osh, &_d64regs->ptr, \
		    (uint32)(_ptrbase + I2B((new_ld), (di)->dd64_size))); \
})
#define PCIEDEV_DMA64_TX_LD_UPD(di, new_ld) PCIEDEV_DMA64_LD_UPD((di), (new_ld), 1)
#define PCIEDEV_DMA64_RX_LD_UPD(di, new_ld) PCIEDEV_DMA64_LD_UPD((di), (new_ld), 0)

#define PCIEDEV_DMA64_LD(di, tx) \
({ \
	dma64regs_t *_d64regs = (tx) ? (di)->d64txregs : (di)->d64rxregs; \
	uint32 _desc_mask = (tx) ? (di)->d64_xs0_cd_mask : (di)->d64_rs0_cd_mask; \
	uint32 _ptrbase = (tx) ? (di)->xmtptrbase : (di)->rcvptrbase; \
	uint16 _ld; \
	{ \
		_ld = (uint16)(B2I(((R_REG((di)->osh, &_d64regs->ptr) & _desc_mask) \
			- _ptrbase) & _desc_mask, (di)->dd64_size)); \
	} \
	_ld; \
})
#define PCIEDEV_DMA64_TX_LD(di) PCIEDEV_DMA64_LD((di), 1)
#define PCIEDEV_DMA64_RX_LD(di) PCIEDEV_DMA64_LD((di), 0)

#define PCIEDEV_DMA64_CD(di, tx) \
({ \
	dma64regs_t *_d64regs = (tx) ? (di)->d64txregs : (di)->d64rxregs; \
	uint32 _desc_mask = (tx) ? (di)->d64_xs0_cd_mask : (di)->d64_rs0_cd_mask; \
	uint32 _ptrbase = (tx) ? (di)->xmtptrbase : (di)->rcvptrbase; \
	uint16 _cd; \
	{ \
		_cd = (uint16)(B2I(((R_REG((di)->osh, &_d64regs->status0) & _desc_mask) \
			- _ptrbase) & _desc_mask, (di)->dd64_size)); \
	} \
	_cd; \
})
#define PCIEDEV_DMA64_TX_CD(di) PCIEDEV_DMA64_CD((di), 1)
#define PCIEDEV_DMA64_RX_CD(di) PCIEDEV_DMA64_CD((di), 0)

#define PCIEDEV_DMA64_AD(di, tx) \
({ \
	dma64regs_t *_d64regs = (tx) ? (di)->d64txregs : (di)->d64rxregs; \
	uint32 _desc_mask = (tx) ? (di)->d64_xs1_ad_mask : (di)->d64_rs1_ad_mask; \
	uint32 _ptrbase = (tx) ? (di)->xmtptrbase : (di)->rcvptrbase; \
	uint16 _ad; \
	{ \
		_ad = (uint16)(B2I(((R_REG((di)->osh, &_d64regs->status1) & _desc_mask) \
			- _ptrbase) & _desc_mask, (di)->dd64_size)); \
	} \
	_ad; \
})
#define PCIEDEV_DMA64_TX_AD(di) PCIEDEV_DMA64_AD((di), 1)
#define PCIEDEV_DMA64_RX_AD(di) PCIEDEV_DMA64_AD((di), 0)

/**
 * Helper routine to do commit only operation on descriptors
 */
/* Local inline copy, the macro causes inlining to happen in the dongle case */
#define pciedev_dma64_txcommit_local(di) PCIEDEV_DMA64_TX_LD_UPD((di), (di)->txout)

/* range param for dma_getnexttxp() and dma_txreclaim */
typedef enum pciedev_txd_range {
	PCIEDEV_DMA_RANGE_ALL		= 1,
	PCIEDEV_DMA_RANGE_TRANSMITTED,
	PCIEDEV_DMA_RANGE_TRANSFERED
} pciedev_txd_range_t;

/* dma parameters id */
enum pciedev_dma_param_id {
	PCIEDEV_DMA_PID_TX_MULTI_OUTSTD_RD	= 0,
	PCIEDEV_DMA_PID_TX_PREFETCH_CTL,
	PCIEDEV_DMA_PID_TX_PREFETCH_THRESH,
	PCIEDEV_DMA_PID_TX_BURSTLEN,

	PCIEDEV_DMA_PID_RX_PREFETCH_CTL	= 0x100,
	PCIEDEV_DMA_PID_RX_PREFETCH_THRESH,
	PCIEDEV_DMA_PID_RX_BURSTLEN,
	PCIEDEV_DMA_PID_BURSTLEN_CAP,
	PCIEDEV_DMA_PID_LAST
};

/* Public funcitons */
extern void pciedev_dma_detach(pciedev_dma_t *di);
extern void pciedev_dma_txinit(pciedev_dma_t *di);
extern bool pciedev_dma_txreset(pciedev_dma_t *di);
extern uint pciedev_dma_txactive(pciedev_dma_t *di);
extern void pciedev_dma_rxinit(pciedev_dma_t *di);
extern bool pciedev_dma_rxreset(pciedev_dma_t *di);
extern void pciedev_dma_rxenable(pciedev_dma_t *di);

extern void pciedev_dma_rxreclaim(pciedev_dma_t *di);
extern void *pciedev_dma_getnextrxp(pciedev_dma_t *di, bool forceall);

extern uint pciedev_dma_rxactive(pciedev_dma_t *di);
extern uint pciedev_dma_txpending(pciedev_dma_t *di);
extern void pciedev_dma_param_set(pciedev_dma_t *di, uint16 paramid, uint16 paramval);

/**
 * Exported data structure (read-only)
 */
extern pciedev_dma_t * pciedev_dma_attach(osl_t *osh, const char *name, si_t *sih,
	volatile void *dmaregstx, volatile void *dmaregsrx,
	uint ntxd, uint nrxd, uint rxbufsize, int rxextheadroom, uint nrxpost,
	uint rxoffset, uint *msg_level);

extern void pciedev_dma_rxchan_reset(pciedev_dma_t *di);
extern void pciedev_dma_txchan_reset(pciedev_dma_t *di);

/* Following M2M Request applies to PCIECORE Mem2Mem channels (not M2MCORE) */
#define PCIE_M2M_REQ_VEC_MAX	4

#define XFER_FROM_LBUF	0x1
#define XFER_TO_LBUF	0x2
#define XFER_INJ_ERR	0x4

/* PCIECORE Mem2Mem request is specified as a table of RX and TX <address,len>
 * vectors, in the PCIE bus layer and passed to the hnddma layer, where the
 * actual DMA descriptors in the Rx and Tx DMA descriptor rings are programmed.
 */
typedef struct pcie_m2m_vec_s {
	dma64addr_t	addr64;
	uint32		len;
} pcie_m2m_vec_t;

typedef struct pcie_m2m_req_s {
	uint8		num_rx_vec;
	uint8		num_tx_vec;
	uint8		flags;
	bool		commit;
	uint32		vec_max;
	pcie_m2m_vec_t	vec[];
} pcie_m2m_req_t;

#define PCIE_M2M_REQ_INIT(req) \
{ \
	(req)->num_rx_vec = 0; \
	(req)->num_tx_vec = 0; \
	(req)->flags = 0; \
	(req)->commit = TRUE; \
}

#define PCIE_M2M_REQ_RX_SETUP(req, rxaddr64, rxlen) \
{ \
	pcie_m2m_vec_t *vec = &((req)->vec[(req)->num_rx_vec]); \
	ASSERT((req)->num_tx_vec == 0); \
	vec->addr64 = rxaddr64; \
	vec->len = rxlen; \
	(req)->num_rx_vec++; \
}

#define PCIE_M2M_REQ_TX_SETUP(req, txaddr64, txlen) \
{ \
	pcie_m2m_vec_t *vec = &((req)->vec[(req)->num_rx_vec + (req)->num_tx_vec]); \
	vec->addr64 = txaddr64; \
	vec->len = txlen; \
	(req)->num_tx_vec++; \
}

#define PCIE_M2M_REQ_FLAGS_SETUP(req, flag) \
{ \
	(req)->flags |= flag; \
}

extern int pcie_m2m_req_submit(pciedev_dma_t *di, pcie_m2m_req_t *m2m_req,
	bool implicit);
#endif	/* _PCIEDEV_DMA_H_ */
