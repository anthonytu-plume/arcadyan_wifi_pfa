/*
 * This is specific to pcie full dongle for now.
 * handles data structures and functions for rx completion operation
 * Shared utils between bus layer and WL layer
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
 * $Id: hnd_cplt.h 831677 2023-10-24 16:41:39Z $
 */

#ifndef _hnd_cplt_h_
#define _hnd_cplt_h_
#include <osl.h>
#include <bcmmsgbuf.h>

#define UP_TABLE_MAX	((IPV4_TOS_DSCP_MASK >> IPV4_TOS_DSCP_SHIFT) + 1)	/* 64 max */

/**
 * ------------------------------------------------------------------------------------------------
 * Section: RxCompletion info
 * WLAN driver after processing an RxPacket will copy the host packet info to an RxCpl info element
 * rxcpl_info_t and free up corresponding dongle packet (struct lbuf).
 * RxCpl info element is eiter hold in AMPDU RxReordering queue (scb_ampdu_tid_resp_t::rxq) for
 * ou-of-order packets or released to WLAN interface rxcpl_info list (wl_info_t::rxcpl_info_list)
 *
 * After processing the all packets (budget) from RxFIFO, WLAN driver will flush the rxcpl_info
 * list to PCIe bus layer. The  PCIe bus layer will then send RxCompletions to host using
 * HWA 2b block and free up RxCpl info element.
 *
 * Following are the types of RxCpl infos;
 *	1. RXCPL_INFO_TYPE_SDU: Each rxcpl_info_t element will hold the Host packet info of a
 *				single SDU.
 *	2. RXCPL_INFO_TYPE_PDU: An aggregated RxCpl info (rxcpl_info_pdu_t) holds the host info
 *				of all subframes in an 8-in-1 AMSDU.
 *	3. RXCPL_INFO_TYPE_RCH: WLAN UMAC/LMAC will DMA the RxCpl host info of a PDU (8-in-1 AMSDU)
 *				to the predefined offset in the headroom of first MSDU.
 *				WLAN driver will send the RxCompletion for the RCH to PCIe bus
 *				layer using rxcpl_info_rch_t and then to host driver (DHD) using
 *				hwa_cple_rch_t work item.
 * ------------------------------------------------------------------------------------------------
 */

/* RxCpl info types - 2Bits */
#define RXCPL_INFO_TYPE_SDU		(0)	/* Holds only 1 SDU's RxCpl host info */
#define RXCPL_INFO_TYPE_PDU		(1)	/* RxCpl host info of a PDU (8-in-1 AMSDU) */
#define RXCPL_INFO_TYPE_RCH		(2)	/* RxCpl host info of PDU in first SDU's headroom */

/* RxCpl info identifier */
typedef union rxcpl_id {
	uint16	u16;
	struct {
		uint16 tbl_idx	: 14;		/* Index to the RxCpl info pool */
		uint16 type	: 2;		/* RxCpl info type (Pool ID) */
	};
} rxcpl_id_t;

#define RXCPL_ID_TBL_IDX_SHIFT		0
#define RXCPL_ID_TBL_IDX_MASK		(0x3FFF << RXCPL_ID_TBL_IDX_SHIFT)
#define RXCPL_ID_TYPE_SHIFT		14
#define RXCPL_ID_TYPE_MASK		(0x3 << RXCPL_ID_TYPE_SHIFT)

#define RXCPL_ID_GET_TBL_IDX(rxcpl_id)	BCM_GBF(rxcpl_id, RXCPL_ID_TBL_IDX)
#define RXCPL_ID_GET_TYPE(rxcpl_id)	BCM_GBF(rxcpl_id, RXCPL_ID_TYPE)
/* Given a type and tbl_idx, prepare rxcpl_id */
#define RXCPL_ID(type, tbl_idx)	\
	((uint16)(BCM_SBF(type, RXCPL_ID_TYPE) | BCM_SBF(tbl_idx, RXCPL_ID_TBL_IDX)))

/* RxCpl info Control */
typedef union rxcpl_control {
	uint8	u8[2];
	uint16	u16;
	struct {
		uint8	ifid		: 5;	/* Max 32 interfaces. Inline with HWA_RXCPLE_IFID */
		uint8	wi_flags	: 3;	/* RxCpl WI - Inline with HWA_RXCPLE_FLAGS_XXX */
		uint8	flags;			/* RxCpl info transit flags */
	};
} rxcpl_control_t;

/* RxCpl info control fields */
#define RXCPL_INFO_IFID_SHIFT			0
#define RXCPL_INFO_IFID_MASK			(0x1F << RXCPL_INFO_IFID_SHIFT)
#define RXCPL_INFO_WI_FLAGS_SHIFT		5
#define RXCPL_INFO_WI_FLAGS_MASK		(0x7 << RXCPL_INFO_WI_FLAGS_SHIFT)
#define RXCPL_INFO_IFID_WI_FLAGS_SHIFT		0
#define RXCPL_INFO_IFID_WI_FLAGS_MASK		(0xFF << RXCPL_INFO_IFID_WI_FLAGS_SHIFT)

#define RXCPL_INFO_GET_IFID(rxcpl_info)		BCM_GBF((rxcpl_info)->control.u16, RXCPL_INFO_IFID)
#define RXCPL_INFO_GET_WI_FLAGS(rxcpl_info)	\
	BCM_GBF((rxcpl_info)->control.u16, RXCPL_INFO_WI_FLAGS)
#define RXCPL_INFO_GET_IFID_WI_FLAGS(rxcpl_info)	\
	BCM_GBF((rxcpl_info)->control.u16, RXCPL_INFO_IFID_WI_FLAGS)

#define RXCPL_INFO_FLAGS_IN_TRANSIT			0x1
#define RXCPL_INFO_FLAGS_FIRST_IN_FLUSHLIST		0x2
#define RXCPL_INFO_FLAGS_VALID				0x4

#define RXCPL_INFO_GET_FLAGS(rxcpl_info)		((rxcpl_info)->control.flags)
#define RXCPL_INFO_FLAGS_SET_IN_TRANSIT(rxcpl_info)	\
	((rxcpl_info)->control.flags |= RXCPL_INFO_FLAGS_IN_TRANSIT)
#define RXCPL_INFO_FLAGS_CLR_IN_TRANSIT(rxcpl_info)	\
	((rxcpl_info)->control.flags &= ~RXCPL_INFO_FLAGS_IN_TRANSIT)
#define RXCPL_INFO_FLAGS_IS_IN_TRANSIT(rxcpl_info)	\
	((rxcpl_info)->control.flags & RXCPL_INFO_FLAGS_IN_TRANSIT)

#define RXCPL_INFO_FLAGS_SET_FIRST_IN_FLUSHLIST(rxcpl_info) \
	((rxcpl_info)->control.flags |= RXCPL_INFO_FLAGS_FIRST_IN_FLUSHLIST)
#define RXCPL_INFO_FLAGS_CLR_FIRST_IN_FLUSHLIST(rxcpl_info) \
	 ((rxcpl_info)->control.flags &= ~RXCPL_INFO_FLAGS_FIRST_IN_FLUSHLIST)
#define RXCPL_INFO_FLAGS_IS_FIRST_IN_FLUSHLIST(rxcpl_info) \
	((rxcpl_info)->control.flags & RXCPL_INFO_FLAGS_FIRST_IN_FLUSHLIST)

#define RXCPL_INFO_FLAGS_SET_VALID(rxcpl_info)		\
	((rxcpl_info)->control.flags |= RXCPL_INFO_FLAGS_VALID)
#define RXCPL_INFO_FLAGS_CLR_VALID(rxcpl_info)		\
	((rxcpl_info)->control.flags &= ~RXCPL_INFO_FLAGS_VALID)
#define RXCPL_INFO_FLAGS_IS_VALID(rxcpl_info)		\
	((rxcpl_info)->control.flags & RXCPL_INFO_FLAGS_VALID)

/* RxCpl info datalen - Inline with hwa_rxcple_cwi_t::data_len */
typedef union rxcpl_data_len {
	uint16	u16;
	struct {
		uint16	len		: 12;
		uint16	prio		: 3;
		uint16	is_jumbo	: 1;
	} reg;
	struct {
		uint16	len		: 14;
		uint16	PAD		: 1;
		uint16	is_jumbo	: 1;
	} jumbo;
} rxcpl_data_len_t;

#define RXCPL_DATA_LEN_REG_LEN_SHIFT		0
#define RXCPL_DATA_LEN_REG_LEN_MASK		(0xFFF << RXCPL_DATA_LEN_REG_LEN_SHIFT)
#define RXCPL_DATA_LEN_REG_PRIO_SHIFT		12
#define RXCPL_DATA_LEN_REG_PRIO_MASK		(0x7 << RXCPL_DATA_LEN_REG_PRIO_SHIFT)
#define RXCPL_DATA_LEN_JUMBO_LEN_SHIFT		0
#define RXCPL_DATA_LEN_JUMBO_LEN_MASK		(0x3FFF << RXCPL_DATA_LEN_JUMBO_LEN_SHIFT)
#define RXCPL_DATA_LEN_IS_JUMBO_SHIFT		15
#define RXCPL_DATA_LEN_IS_JUMBO_MASK		(1 << RXCPL_DATA_LEN_IS_JUMBO_SHIFT)
#define RXCPL_DATA_LEN_SHIFT			0
#define RXCPL_DATA_LEN_MASK			(0xFFFF << RXCPL_DATA_LEN_SHIFT)

#define RXCPL_DATA_LEN_GET_REG_LEN(_dl)		BCM_GBF((_dl)->u16, RXCPL_DATA_LEN_REG_LEN)
#define RXCPL_DATA_LEN_GET_REG_PRIO(_dl)	BCM_GBF((_dl)->u16, RXCPL_DATA_LEN_REG_PRIO)
#define RXCPL_DATA_LEN_GET_JUMBO_LEN(_dl)	BCM_GBF((_dl)->u16, RXCPL_DATA_LEN_JUMBO_LEN)
#define RXCPL_DATA_LEN_IS_JUMBO(_dl)		\
	(((_dl)->u16 & RXCPL_DATA_LEN_IS_JUMBO_MASK) ? TRUE : FALSE)

/** Type independent RxCpl info */
typedef struct rxcpl_info {
	void		* next;			/* Next RxCpl info */
	rxcpl_id_t	rxcpl_id;		/* RxCPl info identifier */
	rxcpl_control_t control;
	/* Define Type dependent fields here */
} rxcpl_info_t;

#define	RXCPL_INFO_NEXT(rxcpl_info)		((rxcpl_info)->next)
#define	RXCPL_INFO_SET_NEXT(rxcpl_info, _next)	((rxcpl_info)->next = (_next))
/* MAX_HOST_RXBUFS limited to "64K - 1" (16bit lbuf::rxcpl_id) */
#define RXCPL_INFO_RXCPL_IDS_MAX		(0xFFFF)
#define RXCPL_INFO_RXCPL_ID(rxcpl_info)		((rxcpl_info)->rxcpl_id.u16)

#define RXCPL_INFO_TYPE(rxcpl_info)		(RXCPL_ID_GET_TYPE(RXCPL_INFO_RXCPL_ID(rxcpl_info)))

#define RXCPL_INFO_DRAIN_POLL_TIME		10	// 10 us
#define RXCPL_INFO_DRAIN_POLL_LOOP		100000	// 10us * 100000 = 1000ms

/** RxCpl info type - RXCPL_INFO_TYPE_SDU */

typedef struct rxcpl_info_sdu {
	rxcpl_info_t	* next;			/* Next RxCpl info */
	rxcpl_id_t	rxcpl_id;		/* RxCPl info identifier */
	rxcpl_control_t control;

	/* RxCpl info SDU specific info */
	uint16			data_offset;	/* Start of host packet data */
	rxcpl_data_len_t	data_len;	/* data_len and prio of SDU */
	uint32			host_pktid;
} rxcpl_info_sdu_t;

#define RXCPL_INFO_SDU_SIZE			(sizeof(rxcpl_info_sdu_t))	// 16 Bytes

#define RXCPL_INFO_SDU_GET_DATA_OFFSET(info)	(((rxcpl_info_sdu_t *)(info))->data_offset)
#define RXCPL_INFO_SDU_GET_DATA_LEN(info)	(((rxcpl_info_sdu_t *)(info))->data_len.u16)
#define RXCPL_INFO_SDU_GET_HOST_PKTID(info)	(((rxcpl_info_sdu_t *)(info))->host_pktid)

/** RxCpl info type - RXCPL_INFO_TYPE_PDU (8-in-1 AMSDU) */
#define RXCPL_INFO_PDU_SDU_MAX			8

typedef struct rxcpl_info_pdu {
	rxcpl_info_t	* next;			/** Next RxCpl info */
	rxcpl_id_t	rxcpl_id;		/* RxCPl info identifier */
	rxcpl_control_t control;

	uint32		sdu_cnt;		/* No of SDUs filled */

	/** Per SDU RxCpl info */
	struct {
		uint16			data_offset;	/* Start of host packet data */
		rxcpl_data_len_t	data_len;	/* data_len and prio of SDU */
		uint32			host_pktid;	/* Host PKTID of SDU */
	} sdu[RXCPL_INFO_PDU_SDU_MAX];

} rxcpl_info_pdu_t;

#define RXCPL_INFO_PDU_SIZE			(sizeof(rxcpl_info_pdu_t))	// 76 Bytes

#if defined(HNDRCH)

typedef struct rxcpl_info_rch {
	rxcpl_info_t	* next;			/** Next RxCpl info */
	rxcpl_id_t	rxcpl_id;		/* RxCPl info identifier */
	rxcpl_control_t	control;

	/* RxCpl info RCH  */
	uint8		prio;			/* PDU priority */
	uint8		PAD;
	uint16		rch_cnt;		/* rch_host_pktid count */
	uint32		* rch_host_pktid;	/* Pointer to RxReorder queue */

} rxcpl_info_rch_t;

#define RXCPL_INFO_RCH_SIZE			(sizeof(rxcpl_info_rch_t))	// 16 Bytes

#define RXCPL_INFO_RCH_GET_PRIO(info)		(((rxcpl_info_rch_t *)(info))->prio)
#define RXCPL_INFO_RCH_SET_PRIO(info, _prio)	(((rxcpl_info_rch_t *)(info))->prio = (_prio))

#define RXCPL_INFO_RCH_GET_RCH_CNT(info)	(((rxcpl_info_rch_t *)(info))->rch_cnt)
#define RXCPL_INFO_RCH_SET_RCH_CNT(info, cnt)	(((rxcpl_info_rch_t *)(info))->rch_cnt = (cnt))

#define RXCPL_INFO_RCH_GET_HOST_PKTID(info, idx) \
	(((rxcpl_info_rch_t *)(info))->rch_host_pktid[idx])
#define RXCPL_INFO_RCH_SET_HOST_PKTID(info, id) \
	(((rxcpl_info_rch_t *)(info))->rch_host_pktid = id)

#endif /* HNDRCH */

/** RxCpl info list */
typedef struct rxcpl_info_list {
	rxcpl_info_t	* head;
	rxcpl_info_t	* tail;
	uint32		count;
} rxcpl_info_list_t;

#define RXCPL_INFO_LIST_RESET(list)		\
({						\
	(list)->head = NULL;			\
	(list)->tail = NULL;			\
	(list)->count = 0;			\
})

/* rxcpl_info_t functional interfaces */
extern int	bcm_rxcpl_info_init(osl_t * osh, uint32 max, uint32 hcap2,
	uint16 max_rch_sdu_cnt, uint16 rxcpl_data_offset);
extern void	bcm_rxcpl_info_deinit(osl_t * osh);
extern void	bcm_rxcpl_info_set_tid_to_host(osl_t * osh, bool tid_to_host);
extern rxcpl_info_t * bcm_rxcpl_info_alloc(uint16 type);
extern void	bcm_rxcpl_info_free(rxcpl_info_t * info);

/* rxcpl_info_sdu_t functional interfaces */
extern uint16	bcm_rxcpl_info_sdu_avail(void);
extern void	bcm_rxcpl_info_sdu_data_fill(rxcpl_info_t * rxcpl_info, uint8 ifid, bool dot11,
	uint8 prio, uint8 data_offset, uint16 pktlen, uint32 host_pktid);

#if defined(HNDRCH)
/* Returns RCH capabilities - sud_cnt, rch_size and host cap */
extern void	bcm_rxcpl_info_get_rch_info(bool * rch_to_host, uint16 * max_rch_sdu_cnt,
	uint16 * bcmpcie_rxcple_rch_size, uint16 * rxcpl_data_offset);
extern uint16	bcmpcie_rxcple_get_rch_size(void);
/* Update SDU info in RCH */
extern void	bcm_rxcpl_info_rch_fill(rxcpl_info_t * rxcpl_info, uint8 ifid, uint16 prio,
	uint16 rch_cnt, uint32 *rch_host_pktid);
extern void	bcmpcie_rxcple_rch_update_sdu_data(haddr64_t * rch_haddr64, uint8 rch_sdu_idx,
	uint8 data_offset, uint16 data_len, uint32 host_pktid);
#if defined(HNDRCH_SW)
/* rxcpl_info_rch_t functional interfaces */
extern void	bcm_rxcpl_info_pageout_rch(haddr64_t * rch_haddr64,
	bcmpcie_rxcple_rch_t * rxcple_rch);
extern void	bcm_rxcpl_info_rch_sync_all(void);
extern bcmpcie_rxcple_rch_t * bcm_rxcpl_info_rxcple_rch_alloc(void);
#endif /* HNDRCH_SW */
#endif /* HNDRCH */

/* rxcpl_info_list functional interfaces */
extern void	bcm_rxcpl_info_list_enqueue(rxcpl_info_list_t *list, rxcpl_info_t *rxcpl_info);
extern void	bcm_rxcpl_info_list_enqueue_head(rxcpl_info_list_t *list, rxcpl_info_t *rxcpl_info);
extern rxcpl_info_t * bcm_rxcpl_info_list_dequeue(rxcpl_info_list_t *list);

/* rxcpl_id functional interfaces */
extern rxcpl_info_t * bcm_rxcpl_id_2_info(uint16 rxcpl_id);

extern void	bcm_rxcpl_info_dump(void);
extern void	bcm_rxcpl_info_mem_print(int * rxcpl_info_mem);

typedef void (*rxcpl_drain_cb_t)(void* ctx);
extern void     bcm_rxcpl_info_drain_register(uint16 type, rxcpl_drain_cb_t cb, void *ctx);
extern void	bcm_rxcpl_info_drain_stats_upd(uint32 drain_time);

#endif /* _hnd_cplt_h_ */
