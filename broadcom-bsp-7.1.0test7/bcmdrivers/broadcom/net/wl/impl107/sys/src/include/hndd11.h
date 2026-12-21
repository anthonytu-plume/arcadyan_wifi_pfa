/*
 * Generic functions for d11 access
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
 * $Id: hndd11.h 821234 2023-02-06 14:16:52Z $
 */

#ifndef	_hndd11_h_
#define	_hndd11_h_

#include <typedefs.h>
#include <osl_decl.h>
#include <bcmutils.h>
#include <siutils.h>
#include <d11.h>
/* This marks the start of a packed structure section. */
#include <packed_section_start.h>

#ifndef WL_RSSI_ANT_MAX
#define WL_RSSI_ANT_MAX		4	/**< max possible rx antennas */
#elif WL_RSSI_ANT_MAX != 4
#error "WL_RSSI_ANT_MAX does not match"
#endif

/* SW RXHDR + HW RXHDR */
typedef struct wlc_d11rxhdr wlc_d11rxhdr_t;
BWL_PRE_PACKED_STRUCT struct wlc_d11rxhdr {
	/* SW header */
	uint32	tsf_l;		/**< TSF_L reading */
	int8	rssi;		/**< computed instantaneous rssi */
	int8	rssi_qdb;	/**< qdB portion of the computed rssi */
	uint8	radio_unit;	/**< WLAN radio unit */
	uint8	is_phyrxpkt;	/**< PhyRx packet ? */
	int8	rxpwr[ROUNDUP(WL_RSSI_ANT_MAX,2)];	/**< rssi for supported antennas */
	/**
	 * Even though rxhdr can be in short or long format, always declare it here
	 * to be in long format. So the offsets for the other fields are always the same.
	 */
	d11rxhdr_t rxhdr;
} BWL_POST_PACKED_STRUCT;

/* Length of SW header */
#define WLC_RXHDR_LEN		(OFFSETOF(wlc_d11rxhdr_t, rxhdr))
/* Length of RX headers - SW header + HW/ucode/PHY RX status */
#define WL_RXHDR_LEN		(WLC_RXHDR_LEN + D11_RXHDR_LEN)
/* RxOffset used by fifo-0 in splitrxmode-4.
 * we need minimum 8 bytes of rxoffset for DMA engines to work, even though
 * 4 bytes was enough for header coversion.
 */
#define WL_DATA_FIFO_OFFSET	8	/* used by fifo-0 in splitrxmode-4 */

/* This marks the end of a packed structure section. */
#include <packed_section_end.h>

/* ulp dbg macro */
#define HNDD11_DBG(x)
#define HNDD11_ERR(x) printf x

extern void hndd11_read_shm(si_t *sih, uint coreunit, uint offset, void* buf);
extern void hndd11_write_shm(si_t *sih, uint coreunit, uint offset, const void* buf);

extern void hndd11_copyto_shm(si_t *sih, uint coreunit, uint offset,
		const void* buf, int len);

extern void hndd11_copyfrom_shm(si_t *sih, uint coreunit, uint offset, void* buf, int len);
extern void hndd11_copyto_shm(si_t *sih, uint coreunit, uint offset, const void* buf, int len);

extern uint32 hndd11_write_reg32(osl_t *osh, volatile uint32 *reg, uint32 mask, uint32 val);

extern uint32 hndd11_bm_read(osl_t *osh, d11regs_info_t *regsinfo, uint32 offset, uint32 len,
	uint32 *buf);
extern uint32 hndd11_bm_write(osl_t *osh, d11regs_info_t *regsinfo, uint32 offset, uint32 len,
	const uint32 *buf);
extern void hndd11_bm_dump(osl_t *osh, d11regs_info_t *regsinfo, uint32 offset, uint32 len);

extern int hndd11_get_reginfo(si_t *sih, d11regs_info_t *regsinfo, uint coreunit);

/*
 * ------------------------------------------------------------------------------------------------
 *  Section: D11 PhyRx Status
 *
 *  For MAC rev >= 129, PhyRxStatus is sent to a seperate PhyRx Status buffer asynchronous to
 *  ucode status.
 *  WLAN subsystem will process one Rx packet at a time and if Rx packet has a valid PhyRx Status
 *  then WLAN will set the hndd11_phyrxs_cur_status[] to corresponding PhyRx Status buffer.
 * ------------------------------------------------------------------------------------------------
 */

#if defined(DONGLEBUILD)
#define HNDD11_RADIO_UNIT_MAX		(1)
#else /* ! DONGLEBUILD */
#define HNDD11_RADIO_UNIT_MAX		(4)
#endif /* ! DONGLEBUILD */

#define HNDD11_RADIO_UNIT_INVALID	(-1)

extern d11phyrxsts_t *hndd11_phyrxs_cur_status[HNDD11_RADIO_UNIT_MAX];

/** Accessor MACROS to set/reset current PhyRx Status */
#define HNDD11_PHYRXSTS_GET_CUR_STATUS(unit)			\
	hndd11_phyrxs_cur_status[unit]

#define HNDD11_PHYRXSTS_SET_CUR_STATUS(unit, d11phyrxsts)	\
	hndd11_phyrxs_cur_status[unit] = (d11phyrxsts)

/* Accessor MACROS for GE129 PhyRx Status (d11phyrxsts_ge129_t) members */
#define HNDD11_PHYRXSTS_GE129_ACCESS_REF(rxh, member)						\
({												\
	wlc_d11rxhdr_t	* hnd_wrxh = CONTAINEROF((rxh), wlc_d11rxhdr_t, rxhdr);			\
	d11phyrxsts_t	* d11phyrxsts;								\
	ASSERT(hnd_wrxh->radio_unit < HNDD11_RADIO_UNIT_MAX);					\
	d11phyrxsts = hndd11_phyrxs_cur_status[hnd_wrxh->radio_unit];				\
	ASSERT(d11phyrxsts != NULL);								\
	(&(d11phyrxsts->ge129.member));								\
})

#define HNDD11_PHYRXSTS_GE129_ACCESS_VAL(rxh, member)						\
({												\
	wlc_d11rxhdr_t	* hnd_wrxh = CONTAINEROF((rxh), wlc_d11rxhdr_t, rxhdr);			\
	d11phyrxsts_t	* d11phyrxsts;								\
	ASSERT(hnd_wrxh->radio_unit < HNDD11_RADIO_UNIT_MAX);					\
	d11phyrxsts = hndd11_phyrxs_cur_status[hnd_wrxh->radio_unit];				\
	ASSERT(d11phyrxsts != NULL);								\
	(d11phyrxsts->ge129.member);								\
})

/* Accessor MACROS for GE133 PhyRx Status (d11phyrxsts_ge133_t) members */
#define HNDD11_PHYRXSTS_GE133_ACCESS_REF(rxh, member)						\
({												\
	wlc_d11rxhdr_t	* hnd_wrxh = CONTAINEROF((rxh), wlc_d11rxhdr_t, rxhdr);			\
	d11phyrxsts_t	* d11phyrxsts;								\
	ASSERT(hnd_wrxh->radio_unit < HNDD11_RADIO_UNIT_MAX);					\
	d11phyrxsts = hndd11_phyrxs_cur_status[hnd_wrxh->radio_unit];				\
	ASSERT(d11phyrxsts != NULL);								\
	(&(d11phyrxsts->ge133.member));								\
})

#define HNDD11_PHYRXSTS_GE133_ACCESS_VAL(rxh, member)						\
({												\
	wlc_d11rxhdr_t	* hnd_wrxh = CONTAINEROF((rxh), wlc_d11rxhdr_t, rxhdr);			\
	d11phyrxsts_t	* d11phyrxsts;								\
	ASSERT(hnd_wrxh->radio_unit < HNDD11_RADIO_UNIT_MAX);					\
	d11phyrxsts = hndd11_phyrxs_cur_status[hnd_wrxh->radio_unit];				\
	ASSERT(d11phyrxsts != NULL);								\
	(d11phyrxsts->ge133.member);								\
})

extern d11phyrxpkt_t *hndd11_phyrxs_cur_pkt[HNDD11_RADIO_UNIT_MAX];

/** Accessor MACROS to set/reset current PhyRx Packet */
#define HNDD11_PHYRXSTS_GET_CUR_PKT(unit)			\
	hndd11_phyrxs_cur_pkt[unit]

#define HNDD11_PHYRXSTS_SET_CUR_PKT(unit, d11phyrxpkt)		\
	hndd11_phyrxs_cur_pkt[unit] = (d11phyrxpkt)

/* Accessor MACROS for PhyRx Packet (d11phyrxpkt_t) members */
#define HNDD11_PHYRXPKT_ACCESS_REF(wrxh, rev, member)						\
({												\
	d11phyrxpkt_t	* hnd_d11phyrxpkt;							\
	ASSERT(wrxh->radio_unit < HNDD11_RADIO_UNIT_MAX);					\
	hnd_d11phyrxpkt = hndd11_phyrxs_cur_pkt[wrxh->radio_unit];				\
	ASSERT(hnd_d11phyrxpkt != NULL);							\
	(&(hnd_d11phyrxpkt->member));								\
})

#define HNDD11_PHYRXPKT_ACCESS_VAL(wrxh, rev, member)						\
({												\
	d11phyrxpkt_t	* hnd_d11phyrxpkt;							\
	ASSERT(wrxh->radio_unit < HNDD11_RADIO_UNIT_MAX);					\
	hnd_d11phyrxpkt = hndd11_phyrxs_cur_pkt[wrxh->radio_unit];				\
	ASSERT(hnd_d11phyrxpkt != NULL);							\
	(hnd_d11phyrxpkt->member);								\
})

#define HNDD11_PHYRXPKT_SPLUCSTS_ACCESS_VAL(wrxh, rev, member)					\
({												\
	d11phyrxpkt_t	* hnd_d11phyrxpkt;							\
	ASSERT(wrxh->radio_unit < HNDD11_RADIO_UNIT_MAX);					\
	hnd_d11phyrxpkt = hndd11_phyrxs_cur_pkt[wrxh->radio_unit];				\
	ASSERT(hnd_d11phyrxpkt != NULL);							\
	(hnd_d11phyrxpkt->splucsts.member);							\
})

#if defined(STS_XFER_PHYRXS_PKT)
#define HNDD11_IS_PHYRXPKT(wrxh)								\
({												\
	(wrxh->is_phyrxpkt);									\
})
#else /* ! STS_XFER_PHYRXS_PKT */
#define HNDD11_IS_PHYRXPKT(wrxh)								\
({												\
	ASSERT(wrxh->is_phyrxpkt == FALSE);							\
	(wrxh->is_phyrxpkt);									\
})
#endif /* ! STS_XFER_PHYRXS_PKT */

#endif	/* _hndd11_h_ */
