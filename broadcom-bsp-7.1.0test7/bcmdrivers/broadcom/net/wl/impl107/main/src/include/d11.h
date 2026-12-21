/*
 * Chip-specific hardware definitions for
 * Broadcom 802.11abg Networking Device Driver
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
 * $Id: d11.h 876486 2026-07-23 16:30:49Z $
 */

#ifndef	_D11_H
#define	_D11_H

/*
 * Notes:
 * 1. pre40/pre rev40: corerev < 40
 * 2. pre80/pre rev80: 40 <= corerev < 80
 * 3. rev40/D11AC: 128 > corerev >= 40
 * 4. rev128: corerev >= 128
 */

#include <typedefs.h>
#include <hndsoc.h>
#include <sbhndpio.h>
#include <sbhnddma.h>
#include <802.11.h>

#if defined(BCMDONGLEHOST)|| defined(WL_UNITTEST)
typedef struct {
	uint32 pad;
} shmdefs_t;
#else	/* defined(BCMDONGLEHOST)|| defined(WL_UNITTEST) */
#include <d11shm.h>
#endif /* !defined(BCMDONGLEHOST)|| !defined(WL_UNITTEST) */

#include <d11regs.h>

/* This marks the start of a packed structure section. */
#include <packed_section_start.h>

/* cpp contortions to concatenate w/arg prescan */
#ifndef	PAD
#define	_PADLINE(line)	pad ## line
#define	_XSTR(line)	_PADLINE(line)
#define	PAD		_XSTR(__LINE__)
#endif

#define NBITSZ(name)	((name##_LB) - (name##_NBIT) + 1)

#define D11AC_BCN_TMPL_LEN 	1024 /**< length of the BCN template area for 11AC */

#define	D11_MBSSID_BCN_TMPL_LEN	 1820	/* max beacon size defined by WFA */

#ifndef NFIFO_TX_MAX
#ifdef WL_PUQ
#define NFIFO_TX_MAX		NFIFO_PUQ_REV134	/* Largest FIFO count */
#else
#define NFIFO_TX_MAX		NFIFO_TX_REV133		/* Largest FIFO count */
#endif /* WL_PUQ */
#define NFIFO_TX_AX_MAX		NFIFO_TX_REV128		/* AX chip Largest FIFO count */
#endif /* !NFIFO_TX_MAX */

#define TX_FIFO_BITMAP_SIZE_MAX	((NFIFO_TX_MAX + NBBY - 1) / NBBY) /* Largest FIFO bitmap size */

/**
 * TxFIFO#  assignment
 * 0..X     MU
 * X+1..Y   MLO
 * Y+1..Z   SU fifo/BCMC/UTxd (legacy fifos)
 */

/* Offset of SU (legacy) TX FIFOs */
#define TX_FIFO_SU_OFFSET_REV128	(NFIFO_TX_REV128 - NFIFO_LEGACY) /* 64 */
#define TX_FIFO_SU_OFFSET_REV130	(NFIFO_TX_REV130 - NFIFO_LEGACY) /* 32 */
#define TX_FIFO_SU_OFFSET_REV131	(NFIFO_TX_REV131 - NFIFO_LEGACY) /* 16 */
#define TX_FIFO_SU_OFFSET_REV132	(NFIFO_TX_REV132 - NFIFO_LEGACY) /* 64 */
#define TX_FIFO_SU_OFFSET_REV133	(NFIFO_TX_REV133 - NFIFO_LEGACY) /* 80 */
#define TX_FIFO_SU_OFFSET_REV134	(NFIFO_TX_REV134 - NFIFO_LEGACY) /* 64 */
#define TX_FIFO_SU_OFFSET_REV135	(NFIFO_TX_REV135 - NFIFO_LEGACY) /* 32 */
#define TX_FIFO_SU_OFFSET_REV136	(NFIFO_TX_REV136 - NFIFO_LEGACY) /* 64 */
#define TX_FIFO_SU_OFFSET_REV_GE137	(NFIFO_TX_REV_GE137 - NFIFO_LEGACY) /* 32 */
#define TX_FIFO_SU_OFFSET_REV141	(NFIFO_TX_REV141 - NFIFO_LEGACY) /* 64 */

#define TX_FIFO_SU_OFFSET(corerev) \
	(D11REV_GE((corerev), 141) ? TX_FIFO_SU_OFFSET_REV141 : \
	(D11REV_GE((corerev), 137) ? TX_FIFO_SU_OFFSET_REV_GE137 : \
	(D11REV_GE((corerev), 136) ? TX_FIFO_SU_OFFSET_REV136 : \
	(D11REV_GE((corerev), 135) ? TX_FIFO_SU_OFFSET_REV135 : \
	(D11REV_GE((corerev), 134) ? TX_FIFO_SU_OFFSET_REV134 : \
	(D11REV_GE((corerev), 133) ? TX_FIFO_SU_OFFSET_REV133 : \
	(D11REV_GE((corerev), 132) ? TX_FIFO_SU_OFFSET_REV132 : \
	(D11REV_GE((corerev), 131) ? TX_FIFO_SU_OFFSET_REV131 : \
	(D11REV_GE((corerev), 130) ? TX_FIFO_SU_OFFSET_REV130 : \
	                             TX_FIFO_SU_OFFSET_REV128)))))))))

/* These are the numbers of TX fifo's (SU + MU/AQM + MLO) */
#define NFIFO_TX_REV141	70
#define NFIFO_TX_REV_GE137	38	/* (8MU_users * 4prio) + 6 legacy FIFOs = 38 */
#define NFIFO_TX_REV136	70	/* (16MU_users * 4prio) + 6 legacy FIFOs = 70 */
#define NFIFO_TX_REV135	38	/* (8MU_users * 4prio) + 6 legacy FIFOs = 38 */
#define NFIFO_TX_REV134	70
#define NFIFO_TX_REV133	86
#define NFIFO_TX_REV132	70
#define NFIFO_TX_REV131	22
#define NFIFO_TX_REV130	38	/* embedded 2x2 AX core */
#define NFIFO_TX_REV128	70

/** @return  The numbers of TX fifo's (SU + MU/AQM + MLO) */
#define NFIFO_TX(corerev) \
	(D11REV_GE(corerev, 141) ? NFIFO_TX_REV141 : \
	(D11REV_GE(corerev, 137) ? NFIFO_TX_REV_GE137 : \
	(D11REV_IS(corerev, 136) ? NFIFO_TX_REV136 : \
	(D11REV_IS(corerev, 135) ? NFIFO_TX_REV135 : \
	(D11REV_IS(corerev, 134) ? NFIFO_TX_REV134 : \
	(D11REV_IS(corerev, 133) ? NFIFO_TX_REV133 : \
	(D11REV_IS(corerev, 132) ? NFIFO_TX_REV132 : \
	(D11REV_IS(corerev, 131) ? NFIFO_TX_REV131 : \
	(D11REV_IS(corerev, 130) ? NFIFO_TX_REV130 : \
	                           NFIFO_TX_REV128)))))))))

#define NBMC_USERS_REV141        16
#define NBMC_USERS_REV_GE137     8
#define NBMC_USERS_REV136        16
#define NBMC_USERS_REV135        8
#define NBMC_USERS_REV134        16

#define NFIFO_MAX_U16		(CEIL(NFIFO_TX_MAX, NUM_BITS_U16))
#define NFIFO_U16(wlc)		(CEIL(WLC_NFIFO_TX_HW(wlc), NUM_BITS_U16))

/** ---------  Legacy (SU) TX FIFO numbers ------------ */
#define	NFIFO_LEGACY		6	/* Legacy FIFO count */
#define NFIFO_LEGACY_MASK	0x3f

/* TX FIFO numbers using WME Access Classes - when PUQs not enabled */
#define	TX_AC_BK_FIFO			0	/**< Access Category Background TX FIFO */
#define	TX_AC_BE_FIFO			1	/**< Access Category Best-Effort TX FIFO */
#define	TX_AC_VI_FIFO			2	/**< Access Class Video TX FIFO */
#define	TX_AC_VO_FIFO			3	/**< Access Class Voice TX FIFO */
#define	TX_BCMC_FIFO_LEGACY		4	/**< Broadcast/Multicast TX FIFO */
#define	TX_ULMU_TRIG_FIFO_LEGACY	5	/**< ULMU trigger TX FIFO */
#define TX_TAB_FIFO_LEGACY		5	/**< TAB fifo */
#define	TX_DATA_FIFO			TX_AC_BE_FIFO
#define	TX_CTL_FIFO			TX_AC_VO_FIFO

/* Below FIFO definitions valid when PUQs are enabled */
#define	TX_AC_VI_VO_FIFO                0	/**< TX FIFO AC VO VI */
#define	TX_BCMC_FIFO_PUQ		1	/**< Broadcast/Multicast TX FIFO */
#define	TX_ULMU_TRIG_FIFO_PUQ		2	/**< ULMU trigger TX FIFO */
#define	TX_TAB_FIFO_PUQ			2	/**< TAB TX FIFO */
#define	TX_EXCURSION_FIFO               3	/**< Excursion TX FIFO */
#define	TX_AC_BE_BK_FIFO                5	/**< AC BE BK TX FIFO */

/* Broadcast/Multicast TX FIFO */
#define	TX_BCMC_FIFO(wlc) \
	((PUQ_ENAB((wlc)->pub)) ? TX_BCMC_FIFO_PUQ : TX_BCMC_FIFO_LEGACY)
/* ULMU trigger TX FIFO */
#define	TX_ULMU_TRIG_FIFO(wlc) \
	((PUQ_ENAB((wlc)->pub)) ? TX_ULMU_TRIG_FIFO_PUQ : TX_ULMU_TRIG_FIFO_LEGACY)

/* TAB TX FIFO */
#define	TX_TAB_FIFO(wlc) \
	((PUQ_ENAB((wlc)->pub)) ? TX_TAB_FIFO_PUQ : TX_TAB_FIFO_LEGACY)

/** ----------- MU TX FIFO numbers -------------- */
#define TX_FIFO_HE_MU_START	6	/* di[] starting index of 11ax MU FIFOs */

/* Largest MU FIFO bitmap size */
#define MU_TX_FIFO_BITMAP_SIZE_MAX	(((NFIFO_TX_MAX-NFIFO_LEGACY)+NBBY-1)/NBBY)

/** ----------- MU-VIP TX FIFO numbers -------------- */
#define NFIFO_MU_VIP_LEGACY	4
#define NFIFO_MU_VIP_REV135	20
#define NFIFO_MU_VIP_REV134	36
#define NFIFO_MU_VIP_REV133	36
#define NFIFO_MU_VIP(corerev, mlo) \
	((mlo) ? NFIFO_MU_VIP_LEGACY : \
	((D11REV_IS((corerev), 136) ? NFIFO_MU_VIP_REV134 : \
	(D11REV_GE((corerev), 135) ? NFIFO_MU_VIP_REV135 : /* also for 137, 138, 139 and 140 */ \
	(D11REV_IS((corerev), 134) ? NFIFO_MU_VIP_REV134 : \
	(D11REV_IS((corerev), 133) ? NFIFO_MU_VIP_REV133 : \
	NFIFO_MU_VIP_LEGACY))))))

/** ----------- MLO TX FIFO numbers -------------- */
/* Total no of MLO TxFIFOs supported by Hardware */
#define NFIFO_MLO_NONE			0
#define NFIFO_MLO_REV_GE137		16
#define NFIFO_MLO_REV136		32
#define NFIFO_MLO_REV135		16
#define NFIFO_MLO_REV134		32
#define NFIFO_MLO_REV133		32
#define NFIFO_MLO(corerev) \
	(D11REV_GE((corerev), 137) ? NFIFO_MLO_REV_GE137 : \
	(D11REV_IS((corerev), 136) ? NFIFO_MLO_REV136 : \
	(D11REV_IS((corerev), 135) ? NFIFO_MLO_REV135 : \
	(D11REV_IS((corerev), 134) ? NFIFO_MLO_REV134 : \
	(D11REV_IS((corerev), 133) ? NFIFO_MLO_REV133 : NFIFO_MLO_NONE)))))

/* di[] starting index of MLO TxFIFOs */
#define TX_FIFO_MLO_START_REV_GE137	22
#define TX_FIFO_MLO_START_REV136	38	/* .11be 4x4 5/6G 160MHz embedded core */
#define TX_FIFO_MLO_START_REV135	22	/* 6765 */
#define TX_FIFO_MLO_START_REV134	38	/* 6726 */
#define TX_FIFO_MLO_START_REV133	54	/* 6717 */

/** di[] starting index of MLO TxFIFOs */
#define TX_FIFO_MLO_START(corerev) \
	(D11REV_GE((corerev), 137) ? TX_FIFO_MLO_START_REV_GE137 : \
	(D11REV_GE((corerev), 136) ? TX_FIFO_MLO_START_REV136 : \
	(D11REV_GE((corerev), 135) ? TX_FIFO_MLO_START_REV135 : \
	(D11REV_GE((corerev), 134) ? TX_FIFO_MLO_START_REV134 : TX_FIFO_MLO_START_REV133))))

/** ----------- PUQ TX FIFO numbers definition -------------- */
/* Total no of TX FIFOs */
#define NFIFO_PUQ_REV134		256	/* 6726 */
#define NFIFO_PUQ(corerev) \
	(NFIFO_PUQ_REV134)

/* Total no of LCL Tx FIFOs */
#define NFIFO_LCL_PUQ_REV134		128	/* 6726 */
#define NFIFO_LCL_PUQ(corerev) \
	(NFIFO_LCL_PUQ_REV134)

#define NFIFO_LCL_PUQ_SMALL_REV134	64	/* 6726 */
#if defined(PUQMGR_LARGEPUQ_POOL)
#define NFIFO_LCL_PUQ_LARGE_REV134	4	/* 6726 */
#else
#define NFIFO_LCL_PUQ_LARGE_REV134	0	/* 6726 */
#endif

/* Total no of LCL Small sized TX FIFOs */
#define NFIFO_LCL_PUQ_SMALL(corerev) \
	(NFIFO_LCL_PUQ_SMALL_REV134)

/* Total no of LCL Medium sized TX FIFOs */
#define NFIFO_LCL_PUQ_MED(corerev) \
	(NFIFO_LCL_PUQ(corerev) -\
	NFIFO_LCL_PUQ_SMALL(corerev) - NFIFO_LCL_PUQ_LARGE(corerev))

/* Total no of LCL Large sized TX FIFOs */
#define NFIFO_LCL_PUQ_LARGE(corerev) \
	(NFIFO_LCL_PUQ_LARGE_REV134)

/* Total no of MLO TX FIFOs */
#define NFIFO_MLO_PUQ_REV134		128	/* 6726 */
#define NFIFO_MLO_PUQ(corerev) \
	(NFIFO_MLO_PUQ_REV134)

#if defined(MLO_PUQMGR_NO_SMALLPUQ_POOL)
#define NFIFO_MLO_PUQ_SMALL_REV134	0	/* 6726 */
#else
#define NFIFO_MLO_PUQ_SMALL_REV134	64	/* 6726 */
#endif

#if defined(PUQMGR_LARGEPUQ_POOL)
#define NFIFO_MLO_PUQ_LARGE_REV134	4	/* 6726 */
#else
#define NFIFO_MLO_PUQ_LARGE_REV134	0	/* 6726 */
#endif

/* Total no of MLO Small sized TX FIFOs */
#define NFIFO_MLO_PUQ_SMALL(corerev) \
	(NFIFO_MLO_PUQ_SMALL_REV134)

/* Total no of MLO Medium sized TX FIFOs */
#define NFIFO_MLO_PUQ_MED(corerev) \
	(NFIFO_MLO_PUQ(corerev) -\
	NFIFO_MLO_PUQ_SMALL(corerev) - NFIFO_MLO_PUQ_LARGE(corerev))

/* Total no of MLO Large sized TX FIFOs */
#define NFIFO_MLO_PUQ_LARGE(corerev) \
	(NFIFO_MLO_PUQ_LARGE_REV134)

/** di[] starting index of MLO TxFIFOs for PUQ */
#define TX_FIFO_MLO_PUQ_START_REV134	128	/* 6726 */
#define TX_FIFO_MLO_PUQ_START(corerev) \
	(TX_FIFO_MLO_PUQ_START_REV134)

/* Reserve the first MLO TX FIFO index (PUQ_IDX) for MLO MGMT */
#define TX_MLO_PUQ_MGMT_FIFO(corerev)	TX_FIFO_MLO_PUQ_START(corerev)

/* AQM index for ULMU trigger TX FIFO */
#define TX_ULMU_TRIG_AQM_IDX_REV134	69	/* 6726 */
#define TX_ULMU_TRIG_AQM_IDX(corerev) \
	(TX_ULMU_TRIG_AQM_IDX_REV134)

/* RX FIFO numbers */

#define SPLIT_RX_FIFO_NUM       2

/* Legacy AP:
 * - RxFIFO 0/1 - Data frames (Split RxMode)
 * - RxFIFO 2	- Packet Classfication (Mgmt, Ctrl or HDRCONV/Decryption failed)
 * - RxFIFO 3	- PhyRx Status (Rev128 to Rev133)
 */
#define	RX_FIFO			0	/**< data and ctl frames */
#define	RX_FIFO1		1	/**< data or ctl frames */
#define RX_FIFO2		2	/**< ctl frames */
#define STS_FIFO		3	/**< phyrxstatus frames (Rev128 to Rev132) */

#ifdef WL_MLO
/* MLO AP: Each MLO AP also one set (Split Mode) of RxFIFO for Data frames */
#define RX_MLO_FIFO_BASE	(3)       /**< GE133 */
#define RX_MLO_FIFO3            (3)       /**< MLO 802D3 Rx Fifo MAP */
#define RX_MLO_FIFO4		(4)       /**< MLO 802D11 Rx Fifo MAP */
#define RX_MLO_FIFO5	        (5)       /**< MLO 802D3 Rx Fifo AAP1 */
#define RX_MLO_FIFO6		(6)       /**< MLO 802D11 Rx Fifo AAP1 */
#define RX_MLO_FIFO7	        (7)       /**< MLO 802D3 Rx Fifo AAP2 */
#define RX_MLO_FIFO8		(8)       /**< MLO 802D11 Rx Fifo AAP2 */

#define IS_MLO_RXFIFO(fifo)		((fifo >= RX_MLO_FIFO3) && (fifo <= RX_MLO_FIFO8))
#define IS_MLO_RXFIFO_AAP(fifo)		((fifo >= RX_MLO_FIFO5) && (fifo <= RX_MLO_FIFO8))

#define MLO_RXFIFO_TO_MLOUNIT(fifo)	\
({ \
	ASSERT(fifo >= RX_MLO_FIFO_BASE); \
	(((fifo) - RX_MLO_FIFO_BASE) / SPLIT_RX_FIFO_NUM); \
})

#define MLO_MLOUNIT_TO_RXFIFO(mlo_unit) \
({ \
	(((mlo_unit) * SPLIT_RX_FIFO_NUM) + RX_MLO_FIFO_BASE); \
})

#define MLO_SPLITIDX_TO_RXFIFO(split_idx)	(RX_MLO_FIFO_BASE + (split_idx))

#define RX_FIFOS_MAX		9	/* Legacy 0-2 and MLO 3-8 */
#else /* ! WL_MLO */
#define RX_FIFOS_MAX		4	/* Legacy 0-2 and STS_FIFO 3 */
#endif /* ! WL_MLO */

#define RX_FIFOS_LEGACY_MAX	3	/* Legacy 0-2 */

/**< word/byte address of packed IHR region beyond host registers */
#define D11REG_IHR_WBASE	0x200
#define D11REG_IHR_BASE		(D11REG_IHR_WBASE << 1)

/* biststatus */
#define	BT_DONE		(1U << 31)	/**< bist done */
#define	BT_B2S		(1 << 30)	/**< bist2 ram summary bit */

/* DMA intstatus and intmask */
#define	I_PC		(1 << 10)	/**< pci descriptor error */
#define	I_PD		(1 << 11)	/**< pci data error */
#define	I_DE		(1 << 12)	/**< descriptor protocol error */
#define	I_RU		(1 << 13)	/**< receive descriptor underflow */
#define	I_RO		(1 << 14)	/**< receive fifo overflow */
#define	I_XU		(1 << 15)	/**< transmit fifo underflow */
#define	I_RI		(1 << 16)	/**< receive interrupt */
#define	I_XI		(1 << 24)	/**< transmit interrupt */

/* MLO feature control */
#define MLOCTL_QREMAP_EN	(1U << 31)	/**< enable QREMAP */
#define MLOCTL_RX_HOST_NIC	(1 << 16)	/**< The MAC is operation in NIC mode */
#define MLOCTL_DMA_IDX_UNIT	(1 << 0)	/**< 1: descriptor basis or 0: byte basis */

/* interrupt receive lazy */
#define	IRL_TO_MASK		0x00ffffff	/**< timeout */
#define	IRL_TO_SHIFT		0		/**< timeout */
#define	IRL_FC_MASK		0xff000000	/**< frame count */
#define	IRL_FC_SHIFT		24		/**< frame count */
#define	IRL_DISABLE		0x01000000	/**< Disabled value: int on 1 frame, zero time */

/* maccontrol register */
#define	MCTL_FREE		(1U << 31)
#define	MCTL_DISCARD_PMQ	(1 << 30)
#define	MCTL_DISCARD_TXSTATUS	(1 << 29)
#define	MCTL_TBTT_HOLD		(1 << 28)
#define	MCTL_FRCHAN		(1 << 27) /* corerev ge128 only */
#define	MCTL_WAKE		(1 << 26)
#define	MCTL_HPS		(1 << 25)
#define	MCTL_PROMISC		(1 << 24)
#define	MCTL_KEEPBADFCS		(1 << 23)
#define	MCTL_KEEPCONTROL	(1 << 22)
#define	MCTL_HETB		(1 << 21)
#define	MCTL_BCNS_PROMISC	(1 << 20)
#define	MCTL_LOCK_RADIO		(1 << 19)
#define	MCTL_AP			(1 << 18)
#define	MCTL_INFRA		(1 << 17)
#define	MCTL_BIGEND		(1 << 16)
#define	MCTL_GPOUT_SEL_MASK	(3 << 14)
#define	MCTL_GPOUT_SEL_SHIFT	14
#define	MCTL_EN_PSMDBG		(1 << 13)
#define	MCTL_IHR_EN		(1 << 10)
#define	MCTL_SHM_UPPER		(1 <<  9)
#define	MCTL_SHM_EN		(1 <<  8)
#define	MCTL_PSM_JMP_0		(1 <<  2)
#define	MCTL_PSM_RUN		(1 <<  1)
#define	MCTL_EN_MAC		(1 <<  0)

/* maccontrol_x register, rev128 */
#define	MCTLX_UPDPEND		MCTL_INFRA
#define	MCTLX_FRCHAN		MCTL_FRCHAN

#if defined(WL_PSMR1)
/* Mask of valid MCTL bits */
#define MCTL_PSMR1_MASK (\
		MCTL_DISCARD_PMQ | \
		MCTL_FRCHAN | MCTL_WAKE | MCTL_HPS | \
		MCTL_PROMISC | MCTL_KEEPBADFCS | MCTL_KEEPCONTROL | \
		MCTL_AP | MCTL_INFRA | MCTL_BIGEND | \
		MCTL_EN_PSMDBG | MCTL_IHR_EN | MCTL_SHM_UPPER | \
		MCTL_SHM_EN | MCTL_PSM_JMP_0 | MCTL_PSM_RUN)
#endif /* defined(WL_PSMR1) */

/* maccontrol1 register */
#define	MCTL1_GCPS		0x00000001
#define MCTL1_EGS_MASK		0x0000c000
#define MCTL1_EGS_SHIFT		14
#define MCTL1_AVB_ENABLE	2
#define MCTL1_AVB_TRIGGER	4
#define MCTL1_GPIOSEL_SHIFT	8
#define MCTL1_GPIOSEL_MASK	(0x3F << MCTL1_GPIOSEL_SHIFT)

/* maccontrol2 */
#define MCTL2_FIXED_SCHIDX	0
#define MCTL2_TRIVIAL_SCHIDX	1

#define MCTL2_INVALID_SCHPOS	-1
#define MCTL2_SCHIDX_MASK	0x0001
#define MCTL2_SCHIDX_SHIFT	0
#define MCTL2_SCHED_PRIO	0x0002
#define MCTL2_SCHPOS_MASK	0x003c
#define MCTL2_SCHPOS_SHIFT	2
#define MCTL2_UCINTERNAL_MASK	0x0fc0 /* ucode internal use */
#define MCTL2_UCINTERNAL_SHIFT	6
#define MCTL2_NSS_CONTROL	0x8000  /* NSS flag to utilize information from UMAC */

/* ucode_features register */
#define UCFEAT_SUBANK_MASK	0xE000
#define UCFEAT_SUBANK_SHIFT	13
#define UCFEAT_EAP_FLAG		0x0800

/* maccommand register */
#define MCMD_BCN0VLD		(1 << 0)
#define MCMD_BCN1VLD		(1 << 1)
#define MCMD_DIRFRMQVAL		(1 << 2)
#define MCMD_CCA		(1 << 3)
#define MCMD_BG_NOISE		(1 << 4)
#define MCMD_SKIP_SHMINIT	(1 << 5)	/**< only used for simulation */
#define MCMD_SLOWCAL		(1 << 6)
#define MCMD_SAMPLECOLL		MCMD_SKIP_SHMINIT	/**< reuse for sample collect */
#define MCMD_PSMWD		(1 << 7)	/**< request ucode to cause psm wd */
#define MCMD_BCNREL		(1 << 8)	/**< release anybuffered bcns from ucode */
#define MCMD_TOF		(1 << 9)	/**< wifi ranging processing in ucode rxd frames */
#define MCMD_TSYNC		(1 << 10)	/**< start timestamp sync process in ucode */
#define MCMD_TWT		(1 << 11)	/**< TWT activation/deactivation */
#define MCMD_UPRS		(1 << 12)	/**< request updating UPRS template */
#define MCMD_MBS_NBCN		(1 << 14)	/**< request updating M_MBS_NBCN */
#define MCMD_HALT		(1 << 31)	/**< request lmac fw to halt (cm7 or cm4) */

// M_MBS_BCN_MCMD and M_UPRS_MCMD
#define BCNPRS_MCMD_WAIT4DRV	1	/* Driver request to update template */
#define BCNPRS_MCMD_DRV_DONE	2	/* Driver done updating template */
// M_MBS_BCN_SCHED  and M_UPRS_SCHED states
#define BCNPRS_SCHED_INIT	0	/* Init state */
#define BCNPRS_SCHED_WAIT4DRV	1	/* Ucode recieves maccomand for driver
					 * request to update template
					 */
#define BCNPRS_SCHED_DRV_DONE	2	/* Ucode recieves maccomand for driver
					 * done updating template
					 */
#define BCNPRS_SCHED_ABORT	3	/* Ucode aborts if TBTT fired or BCN in progress
					 * before updating template
					 */
#define MBS_MCMD_TIMEOUT	100	/* MCMD timeout for ucode to process interrupt */

/* maccommand_x register */
#define MCMDX_SND		(1 << 0)
#define MCMDX_CLR_MUBF		(1 << 1)
#define MCMDX_REQ		(1 << 8)
#define MCMDX_PUQINIT		(1 << 15)	/**< PUQ INIT */

/* macintstatus/macintmask */
#define MI_MACSSPNDD		(1 << 0)	/**< MAC has gracefully suspended */
#define MI_BCNTPL		(1 << 1)	/**< beacon template available */
#define MI_TBTT			(1 << 2)	/**< TBTT indication */
#define MI_BCNSUCCESS		(1 << 3)	/**< beacon successfully tx'd */
#define MI_MLOINT		(1 << 4)	/**< interrupt from MLO processor */
#define MI_ATIMWINEND		(1 << 5)	/**< end of ATIM-window (IBSS) */
#define MI_PMQ			(1 << 6)	/**< PMQ entries available */
#define MI_ALTTFS		(1 << 7)	/**< TX status interrupt for ARM offloads */
#define MI_NSPECGEN_1		(1 << 8)	/**< non-specific gen-stat bits set by PSM */
#define MI_MACTXERR		(1 << 9)	/**< MAC level Tx error */
#define MI_PMQERR		(1 << 10)
#define MI_PHYTXERR		(1 << 11)	/**< PHY Tx error */
#define MI_PME			(1 << 12)	/**< Power Management Event */
#define MI_GP0			(1 << 13)	/**< General-purpose timer0 */
#define MI_GP1			(1 << 14)	/**< General-purpose timer1 */
#define MI_DMAINT		(1 << 15)	/**< (ORed) DMA-interrupts */
#define MI_TXSTOP		(1 << 16)	/**< MAC has completed a TX FIFO Suspend/Flush */
#define MI_CCA			(1 << 17)	/**< MAC has completed a CCA measurement */
#define MI_BG_NOISE		(1 << 18)	/**< MAC has collected background noise samples */
#define MI_DTIM_TBTT		(1 << 19)	/**< MBSS DTIM TBTT indication */
#define MI_PRQ			(1 << 20)	/**< Probe response queue needs attention */
#define MI_HEB			(1 << 21)	/**< HEB (Hardware Event Block) interrupt - 11ax */
#define MI_BT_RFACT_STUCK	(1 << 22)	/**< MAC has detected invalid BT_RFACT pin,
						 * valid when rev < 15
						 */
#define MI_TTTT			(1 << 22)	/**< Target TIM Transmission Time,
						 * valid in rev = 26/29, or rev >= 42
						 */
#define MI_BT_PRED_REQ		(1 << 23)	/**< MAC requested driver BTCX predictor calc */
#define MI_BCNTRIM_RX		(1 << 24)	/**< PSM received a partial beacon */
#define MI_P2P			(1 << 25)	/**< WiFi P2P interrupt */
#define MI_DMATX		(1 << 26)	/**< MAC new frame ready */
#define MI_TSSI_LIMIT		(1 << 27)	/**< Tssi Limit Reach, TxIdx=0/127 Interrupt */
#define MI_HWACI_NOTIFY		(1 << 27)	/**< HWACI detects ACI, Apply Mitigation settings */
#define MI_PRETWT		(1 << 27)	/**< PRE-TWT interrupt. (corerev >= 128) */
#define MI_RFDISABLE		(1 << 28)	/**< MAC detected a change on RF Disable input
						 * (corerev >= 10)
						 */
#define MI_TFS			(1 << 29)	/**< MAC has completed a TX (corerev >= 5) */
#define MI_BUS_ERROR		(1 << 30)	/**< uCode indicated bus error */
#define MI_PSMX			(1 << 30)	/**< PSMx interrupt (corerev >= 65) */
#define MI_TO			(1U << 31)	/**< general purpose timeout (corerev >= 3) */

#define MI_RXOV			MI_NSPECGEN_1	/**< rxfifo overflow interrupt */
#define MIX_AIRIQ		(1 << 16)	/**< Air-IQ interrupt */

/* macintstatus_cm4/macintmask_cm4 */
#define MI_MLO_MLOSSPNDD	(1 << 0)	/**< MLO has gracefully suspended */
#define MI_MLO_FAULT		(1 << 1)	/**< MLO fw hit a fault */

/* Mac capabilities registers */
/* machwcap for corerev < 128 */
#define MCAP_TKIPMIC		0x80000000	/**< TKIP MIC hardware present */
#define MCAP_TKIPPH2KEY		0x40000000	/**< TKIP phase 2 key hardware present */
#define MCAP_BTCX		0x20000000	/**< BT coexistence hardware and pins present */
#define MCAP_MBSS		0x10000000	/**< Multi-BSS hardware present */
#define MCAP_RXFSZ_MASK		0x0ff80000	/**< Rx fifo size in blocks (revid >= 16) */
#define MCAP_RXFSZ_SHIFT	19
#define MCAP_NRXQ_MASK		0x00070000	/**< Max Rx queues supported - 1 */
#define MCAP_NRXQ_SHIFT		16
#define MCAP_UCMSZ_MASK		0x0000e000	/**< Ucode memory size */
#define MCAP_UCMSZ_3K3		0		/**< 3328 Words Ucode memory, in unit of 50-bit */
#define MCAP_UCMSZ_4K		1		/**< 4096 Words Ucode memory */
#define MCAP_UCMSZ_5K		2		/**< 5120 Words Ucode memory */
#define MCAP_UCMSZ_6K		3		/**< 6144 Words Ucode memory */
#define MCAP_UCMSZ_8K		4		/**< 8192 Words Ucode memory */
#define MCAP_UCMSZ_SHIFT	13
#define MCAP_TXFSZ_MASK		0x00000ff8	/**< Tx fifo size (* 512 bytes) */
#define MCAP_TXFSZ_SHIFT	3
#define MCAP_NTXQ_MASK		0x00000007	/**< Max Tx queues supported - 1 */
#define MCAP_NTXQ_SHIFT		0

/* machwcap for corerev >= 128 */
#define	MCAP_BTCX_GE128		0x80000000	/**< BT coexistence hardware and pins present */
#define	MCAP_UCMSZ_MASK_GE128	0x001e0000	/**< Ucode memory size */
#define	MCAP_UCMSZ_SHIFT_GE128	17
#define	MCAP_TXFSZ_MASK_GE128	0x0001ff80	/**< Tx fifo size (* 512 bytes) */
#define	MCAP_TXFSZ_SHIFT_GE128	7
#define	MCAP_NTXQ_MASK_GE128	0x0000007f	/**< Max Tx queues supported - 1 */

#define	MCAP_BTCX_SUP(corerev)	MCAP_BTCX_GE128

/* machwcap for corerev >= 130 */
#define	MCAP_UCMSZ_MASK_GE130	0x003c0000	/**< Ucode memory size */
#define	MCAP_UCMSZ_SHIFT_GE130	18
#define	MCAP_TXFSZ_MASK_GE130	0x0003ff80	/**< Tx fifo size (* 512 bytes) */
#define	MCAP_TXFSZ_SHIFT_GE130	7

#define	MCAP_UCMSZ_TYPES_GE128	9		/**< different Ucode memory size types */

/* drv->ucode capability interface, shm(M_MACHW_CAP_L) */
#define MSWCAP_GE128_DEFRAG_ON_NBIT	12	/**< turn on dynami defragment feature */
#define MSWCAP_GE128_DEAGG_OFF_NBIT	14	/**< turn off rx-deagg, override TKIPPH2 cap */

/* drv->ucode capability interface, shm(M_MACHW_CAP_H) */
#define C_MCAP_TKIPMIC_NBIT	15		/** TKIP MIC hardware to be used */

/* machwcap1 */
#define MCAP1_BTCX_GE130	0x80000000 /**< this field moved from maccap to hwcap1 register */
#define	MCAP1_ERC_MASK		0x00000001	/**< external radio coexistence */
#define	MCAP1_ERC_SHIFT		0
#define	MCAP1_SHMSZ_MASK	0x0000000e	/**< shm size (corerev >= 16) */
#define	MCAP1_SHMSZ_SHIFT	1
#define MCAP1_SHMSZ_1K		0		/**< 1024 words in unit of 32-bit */
#define MCAP1_SHMSZ_2K		1		/**< 1536 words in unit of 32-bit */
#define MCAP1_AVB_MASK		0x00000040	/**< AVB supported */
#define MCAP1_NUMMACCHAINS	0x00001000 /**< Indicates one less than the number of MAC chains */
#define MCAP1_NUMMACCHAINS_SHIFT	12

/* BTCX control */
#define BTCX_CTRL_EN		0x0001	/**< Enable BTCX module */
#define BTCX_CTRL_SW		0x0002	/**< Enable software override */

#define BTCX_CTRL_PRI_POL	0x0080  /* Invert prisel polarity */

/* BTCX status */
#define BTCX_STAT_RA		0x0001	/**< RF_ACTIVE state */

/* BTCX transaction control */
#define BTCX_TRANS_ANTSEL	0x0040	/**< ANTSEL output */
#define BTCX_TRANS_TXCONF	0x0080	/**< TX_CONF output */

/* pmqhost data */
#define	PMQH_DATA_MASK		0xffff0000	/**< data entry of head pmq entry */
#define	PMQH_BSSCFG		0x00100000	/**< PM entry for BSS config */
#define	PMQH_PMOFF		0x00010000	/**< PM Mode OFF: power save off */
#define	PMQH_PMON		0x00020000	/**< PM Mode ON: power save on */
#define	PMQH_PMPS		0x00200000	/**< PM Mode PRETEND */
#define	PMQH_DASAT		0x00040000	/**< Dis-associated or De-authenticated */
#define	PMQH_ATIMFAIL		0x00080000	/**< ATIM not acknowledged */
#define	PMQH_OMI		0x00400000	/**< OMI control (HTC+) */
#define	PMQH_DEL_ENTRY		0x00000001	/**< delete head entry */
#define	PMQH_DEL_MULT		0x00000002	/**< delete head entry to cur read pointer -1 */
#define	PMQH_OFLO		0x00000004	/**< pmq overflow indication */
#define	PMQH_NOT_EMPTY		0x00000008	/**< entries are present in pmq */
#define PMQH_OMI_RXNSS_MASK	0x7		/**< OMI PMQ Rx Nss field data mask */
#define PMQH_OMI_RXNSS_SHIFT	23		/**< OMI PMQ Rx Nss field data offset */
#define PMQH_OMI_BW_MASK	0x7		/**< OMI PMQ Bandwidth field data mask */
#define PMQH_OMI_BW_SHIFT	26		/**< OMI PMQ Bandwidth field data offset */

/* phydebug (corerev >= 3) */
#define	PDBG_CRS		(1 << 0)  /**< phy is asserting carrier sense */
#define	PDBG_TXA		(1 << 1)  /**< phy is taking xmit byte from mac this cycle */
#define	PDBG_TXF		(1 << 2)  /**< mac is instructing the phy to transmit a frame */
#define	PDBG_TXE		(1 << 3)  /**< phy is signaling a transmit Error to the mac */
#define	PDBG_RXF		(1 << 4)  /**< phy detected the end of a valid frame preamble */
#define	PDBG_RXS		(1 << 5)  /**< phy detected the end of a valid PLCP header */
#define	PDBG_RXFRG		(1 << 6)  /**< rx start not asserted */
#define	PDBG_RXV		(1 << 7)  /**< mac is taking receive byte from phy this cycle */
#define	PDBG_RFD		(1 << 16) /**< RF portion of the radio is disabled */

/* objaddr register */
#define	OBJADDR_SEL_MASK	0x000F0000
#define	OBJADDR_UCM_SEL		0x00000000
#define	OBJADDR_SHM_SEL		0x00010000
#define	OBJADDR_SCR_SEL		0x00020000
#define	OBJADDR_IHR_SEL		0x00030000
#define	OBJADDR_AMT_SEL		0x00040000
#define	OBJADDR_SRCHM_SEL	0x00060000
#define	OBJADDR_AUXPMQ_SEL	0x00070000
#define	OBJADDR_UCMX_SEL	0x00080000
#define	OBJADDR_SHMX_SEL	0x00090000
#define	OBJADDR_SCRX_SEL	0x000a0000
#define	OBJADDR_IHRX_SEL	0x000b0000
#define	OBJADDR_KEYTBL_SEL	0x000c0000
#define OBJADDR_UCM1_SEL	0x00100000
#define OBJADDR_SHM1_SEL	0x00110000
#define OBJADDR_SCR1_SEL	0x00120000
#define OBJADDR_IHR1_SEL	0x00130000
#define	OBJADDR_HEB_SEL		0x00120000
#define	OBJADDR_WINC		0x01000000
#define	OBJADDR_RINC		0x02000000
#define	OBJADDR_AUTO_INC	0x03000000
/* SHM/SCR/IHR/SHMX/SCRX/IHRX allow 2 bytes read/write, else only 4 bytes */
#define	OBJADDR_2BYTES_ACCESS(sel)	\
	(((sel & 0x70000) == OBJADDR_SHM_SEL) || \
	((sel & 0x70000) == OBJADDR_SCR_SEL) || \
	((sel & 0x70000) == OBJADDR_IHR_SEL))

/* clk_ctl_st, corerev >= 17 */
#define CCS_ERSRC_REQ_D11PLL	0x00000100	/**< d11 core pll request */
#define CCS_ERSRC_REQ_PHYPLL	0x00000200	/**< PHY pll request */
#define CCS_ERSRC_AVAIL_D11PLL	0x01000000	/**< d11 core pll available */
#define CCS_ERSRC_AVAIL_PHYPLL	0x02000000	/**< PHY pll available */

/* d11_pwrctl, corerev16 only */
#define D11_PHYPLL_AVAIL_REQ	0x000010000	/**< request PHY PLL resource */
#define D11_PHYPLL_AVAIL_STS	0x001000000	/**< PHY PLL is available */

/* tsf_cfprep register */
#define	CFPREP_CBI_MASK		0xffffffc0
#define	CFPREP_CBI_SHIFT	6
#define	CFPREP_CFPP		0x00000001

/* transmit fifo control for 2-byte pio */
#define	XFC_BV_MASK		0x3		/**< bytes valid */
#define	XFC_LO			(1 << 0)	/**< low byte valid */
#define	XFC_HI			(1 << 1)	/**< high byte valid */
#define	XFC_BOTH		(XFC_HI | XFC_LO) /**< both bytes valid */
#define	XFC_EF			(1 << 2)	/**< end of frame */
#define	XFC_FR			(1 << 3)	/**< frame ready */
#define	XFC_FL			(1 << 5)	/**< flush request */
#define	XFC_FP			(1 << 6)	/**< flush pending */
#define	XFC_SE			(1 << 7)	/**< suspend request */
#define	XFC_SP			(1 << 8)
#define	XFC_CC_MASK		0xfc00		/**< committed count */
#define	XFC_CC_SHIFT		10

/* transmit fifo control for 4-byte pio */
#define	XFC4_BV_MASK		0xf		/**< bytes valid */
#define	XFC4_EF			(1 << 4)	/**< end of frame */
#define	XFC4_FR			(1 << 7)	/**< frame ready */
#define	XFC4_SE			(1 << 8)	/**< suspend request */
#define	XFC4_SP			(1 << 9)
#define	XFC4_FL			(1 << 10)	/**< flush request */
#define	XFC4_FP			(1 << 11)	/**< flush pending */

/* receive fifo control */
#define	RFC_FR			(1 << 0)	/**< frame ready */
#define	RFC_DR			(1 << 1)	/**< data ready */

/* tx fifo sizes for corerev >= 9 */
/* tx fifo sizes values are in terms of 256 byte blocks */
#define TXFIFOCMD_RESET_MASK	(1 << 15)	/**< reset */
#define TXFIFOCMD_FIFOSEL_SHIFT	8		/**< fifo */
#define TXFIFOCMD_FIFOSEL_SET(val)	((val & 0x7) << TXFIFOCMD_FIFOSEL_SHIFT)	/* fifo */
#define TXFIFOCMD_FIFOSEL_GET(val)	((val >> TXFIFOCMD_FIFOSEL_SHIFT) & 0x7)	/* fifo */
#define TXFIFO_FIFOTOP_SHIFT	8		/**< fifo start */

#define TXFIFO_FIFO_START(def, def1)	((def & 0xFF) | ((def1 & 0xFF) << 8))
#define TXFIFO_FIFO_END(def, def1)	(((def & 0xFF00) >> 8) | (def1 & 0xFF00))

/* Must redefine to 65 for 16 MBSS */
#define TXFIFO_START_BLK16	65	/**< Base address + 32 * 512 B/P */
#define TXFIFO_START_BLK	6	/**< Base address + 6 * 256 B */
#define TXFIFO_START_BLK_NIN	7	/**< Base address + 6 * 256 B */
#define TXFIFO_AC_SIZE_PER_UNIT	512	/**< one unit corresponds to 512 bytes */

#define MBSS16_TEMPLMEM_MINBLKS	65	/**< one unit corresponds to 256 bytes */

/* phy versions, PhyVersion:Revision field */
#define	PV_AV_MASK		0xf000		/**< analog block version */
#define	PV_AV_SHIFT		12		/**< analog block version bitfield offset */
#define	PV_PT_MASK		0x0f00		/**< phy type */
#define	PV_PT_SHIFT		8		/**< phy type bitfield offset */
#define	PV_PV_MASK		0x00ff		/**< phy version */
#define	PHY_TYPE(v)		((v & PV_PT_MASK) >> PV_PT_SHIFT)

/* phy types, PhyVersion:PhyType field */
#define	PHY_TYPE_A		0	/**< A-Phy value */
#define	PHY_TYPE_B		1	/**< B-Phy value */
#define	PHY_TYPE_G		2	/**< G-Phy value */
#define	PHY_TYPE_N		4	/**< N-Phy value */
/* #define	PHY_TYPE_LP		5 */	/**< LP-Phy value */
/* #define	PHY_TYPE_SSN		6 */	/**< SSLPN-Phy value */
#define	PHY_TYPE_HT		7	/**< 3x3 HTPhy value */
#define	PHY_TYPE_LCN		8	/**< LCN-Phy value */
#define	PHY_TYPE_LCNXN		9	/**< LCNXN-Phy value */
#define	PHY_TYPE_LCN40		10	/**< LCN40-Phy value */
#define	PHY_TYPE_AC		11	/**< AC-Phy value */
#define	PHY_TYPE_LCN20		12	/**< LCN20-Phy value */
#define	PHY_TYPE_AX		13	/**< AX-Phy value */
#define	PHY_TYPE_NULL		0xf	/**< Invalid Phy value */

/* analog types, PhyVersion:AnalogType field */
#define	ANA_11G_018		1
#define	ANA_11G_018_ALL		2
#define	ANA_11G_018_ALLI	3
#define	ANA_11G_013		4
#define	ANA_11N_013		5
#define	ANA_11LP_013		6

#define	D11A_PHY_HDR_GRATE(phdr)	((phdr)->rlpt[0] & 0x0f)
#define	D11A_PHY_HDR_GRES(phdr)		(((phdr)->rlpt[0] >> 4) & 0x01)
#define	D11A_PHY_HDR_GLENGTH(phdr)	(((*((uint32 *)((phdr)->rlpt))) >> 5) & 0x0fff)
#define	D11A_PHY_HDR_GPARITY(phdr)	(((phdr)->rlpt[3] >> 1) & 0x01)
#define	D11A_PHY_HDR_GTAIL(phdr)	(((phdr)->rlpt[3] >> 2) & 0x3f)

/** rate encoded per 802.11a-1999 sec 17.3.4.1 */
#define	D11A_PHY_HDR_SRATE(phdr, rate)		\
	((phdr)->rlpt[0] = ((phdr)->rlpt[0] & 0xf0) | ((rate) & 0xf))
/** set reserved field to zero */
#define	D11A_PHY_HDR_SRES(phdr)		((phdr)->rlpt[0] &= 0xef)
/** length is number of octets in PSDU */
#define	D11A_PHY_HDR_SLENGTH(phdr, length)	\
	(*(uint32 *)((phdr)->rlpt) = *(uint32 *)((phdr)->rlpt) | \
	(((length) & 0x0fff) << 5))
/** set the tail to all zeros */
#define	D11A_PHY_HDR_STAIL(phdr)	((phdr)->rlpt[3] &= 0x03)

#define	D11A_PHY_HDR_LEN_L	3	/**< low-rate part of PLCP header */
#define	D11A_PHY_HDR_LEN_R	2	/**< high-rate part of PLCP header */

#define	D11A_PHY_TX_DELAY	(2)	/**< 2.1 usec */

#define	D11A_PHY_HDR_TIME	(4)	/**< low-rate part of PLCP header */
#define	D11A_PHY_PRE_TIME	(16)
#define	D11A_PHY_PREHDR_TIME	(D11A_PHY_PRE_TIME + D11A_PHY_HDR_TIME)

#define	D11B_PHY_HDR_LEN	6

#define	D11B_PHY_TX_DELAY	(3)	/**< 3.4 usec */

#define	D11B_PHY_LHDR_TIME	(D11B_PHY_HDR_LEN << 3)
#define	D11B_PHY_LPRE_TIME	(144)
#define	D11B_PHY_LPREHDR_TIME	(D11B_PHY_LPRE_TIME + D11B_PHY_LHDR_TIME)

#define	D11B_PHY_SHDR_TIME	(D11B_PHY_LHDR_TIME >> 1)
#define	D11B_PHY_SPRE_TIME	(D11B_PHY_LPRE_TIME >> 1)
#define	D11B_PHY_SPREHDR_TIME	(D11B_PHY_SPRE_TIME + D11B_PHY_SHDR_TIME)

#define	D11B_PLCP_SIGNAL_LOCKED	(1 << 2)
#define	D11B_PLCP_SIGNAL_LE	(1 << 7)

/* AMPDUXXX: move to ht header file once it is ready: Mimo PLCP */
#define MIMO_PLCP_MCS_MASK	0x7f	/**< mcs index */
#define MIMO_PLCP_40MHZ		0x80	/**< 40 Hz frame */
#define MIMO_PLCP_AMPDU		0x08	/**< ampdu */

#define WLC_GET_CCK_PLCP_LEN(plcp) (plcp[4] + (plcp[5] << 8))
#define WLC_GET_MIMO_PLCP_LEN(plcp) (plcp[1] + (plcp[2] << 8))
#define WLC_SET_MIMO_PLCP_LEN(plcp, len) \
	plcp[1] = len & 0xff; plcp[2] = ((len >> 8) & 0xff);

#define WLC_SET_MIMO_PLCP_AMPDU(plcp) (plcp[3] |= MIMO_PLCP_AMPDU)
#define WLC_CLR_MIMO_PLCP_AMPDU(plcp) (plcp[3] &= ~MIMO_PLCP_AMPDU)
#define WLC_IS_MIMO_PLCP_AMPDU(plcp) (plcp[3] & MIMO_PLCP_AMPDU)

/**
 * The dot11a PLCP header is 5 bytes.  To simplify the software (so that we don't need eg different
 * tx DMA headers for 11a and 11b), the PLCP header has padding added in the ucode.
 */
#define	D11_PHY_HDR_LEN	6

/** For the AC phy PLCP is 12 bytes and not all bytes are used for all the modulations */
#define D11AC_PHY_HDR_LEN		12
#define D11AC_PHY_BEACON_PLCP_OFFSET	0

/** For 43684 PHY, RX PLCP is 14 bytes and not all bytes are used for all the modulations */
#define	D11_RXPLCP_LEN_GE128		14
#define D11_PHY_RXPLCP_LEN(rev)		D11_RXPLCP_LEN_GE128

#define D11_RXPLCP_LEN_MAX		D11_RXPLCP_LEN_GE128

/* HT/VHT/HE-SIG-A start from plcp[4] in rev128 */
#define D11_RXPLCP_OFF_GE128		4
#define D11_PHY_RXPLCP_OFF		D11_RXPLCP_OFF_GE128

#define TXC_PPDU_FMT_MASK		0x0018	/* HE PPDU FORMAT stored in phyctl  */
#define TXC_PPDU_FMT_SHIFT		3

#define TXC_REV133_PPDU_FMT_MASK	0x0070
#define TXC_REV133_PPDU_FMT_SHIFT	4

#define TXC_PPDU_FMT(r)		(TXC_PPDU_FMT_MASK & ((r) << TXC_PPDU_FMT_SHIFT))
#define TXC_REV133_PPDU_FMT(r)	(TXC_REV133_PPDU_FMT_MASK & ((r) << TXC_REV133_PPDU_FMT_SHIFT))

/* Position of MPDU inside A-MPDU; indicated with bits 10:9 of MacTxControlLow */
#define TXC_AMPDU_SHIFT		9	/**< shift for ampdu settings */
#define TXC_AMPDU_NONE		0	/**< Regular MPDU, not an A-MPDU */
#define TXC_AMPDU_FIRST		1	/**< first MPDU of an A-MPDU */
#define TXC_AMPDU_MIDDLE	2	/**< intermediate MPDU of an A-MPDU */
#define TXC_AMPDU_LAST		3	/**< last (or single) MPDU of an A-MPDU */

/* MacTxControlLow */
#define TXC_AMIC		0x8000
#define TXC_LIFETIME		0x2000
#define	TXC_FRAMEBURST		0x1000
#define	TXC_SENDCTS		0x0800
#define TXC_AMPDU_MASK		0x0600
#define TXC_BW_40		0x0100
#define TXC_FREQBAND_5G		0x0080
#define	TXC_DFCS		0x0040
#define	TXC_IGNOREPMQ		0x0020
#define	TXC_HWSEQ		0x0010
#define	TXC_STARTMSDU		0x0008
#define	TXC_SENDRTS		0x0004
#define	TXC_LONGFRAME		0x0002
#define	TXC_IMMEDACK		0x0001

/* MacTxControlHigh */
#define TXC_PREAMBLE_RTS_FB_SHORT	0x8000	/* RTS fallback preamble type 1 = SHORT 0 = LONG */
#define TXC_PREAMBLE_RTS_MAIN_SHORT	0x4000	/* RTS main rate preamble type 1 = SHORT 0 = LONG */
#define TXC_PREAMBLE_DATA_FB_SHORT	0x2000	/**< Main fallback rate preamble type
					 * 1 = SHORT for OFDM/GF for MIMO
					 * 0 = LONG for CCK/MM for MIMO
					 */
/* TXC_PREAMBLE_DATA_MAIN is in PhyTxControl bit 5 */
#define	TXC_AMPDU_FBR		0x1000	/**< use fallback rate for this AMPDU */
#define	TXC_SECKEY_MASK		0x0FF0
#define	TXC_SECKEY_SHIFT	4
#define	TXC_ALT_TXPWR		0x0008	/**< Use alternate txpwr defined at loc. M_ALT_TXPWR_IDX */
#define	TXC_SECTYPE_MASK	0x0007
#define	TXC_SECTYPE_SHIFT	0

/* Null delimiter for Fallback rate */
#define AMPDU_FBR_NULL_DELIM	5	/**< Location of Null delimiter count for AMPDU */

/* PhyTxControl for Mimophy */
#define	PHY_TXC_PWR_MASK	0xFC00
#define	PHY_TXC_PWR_SHIFT	10
#define	PHY_TXC_ANT_MASK	0x03C0	/**< bit 6, 7, 8, 9 */
#define	PHY_TXC_ANT_SHIFT	6
#define	PHY_TXC_ANT_0_1		0x00C0	/**< auto, last rx */
#define	PHY_TXC_LPPHY_ANT_LAST	0x0000
#define	PHY_TXC_ANT_3		0x0200	/**< virtual antenna 3 */
#define	PHY_TXC_ANT_2		0x0100	/**< virtual antenna 2 */
#define	PHY_TXC_ANT_1		0x0080	/**< virtual antenna 1 */
#define	PHY_TXC_ANT_0		0x0040	/**< virtual antenna 0 */

#define	PHY_TXC_SHORT_HDR	0x0010
#define PHY_TXC_FT_MASK		0x0003
#define	PHY_TXC_FT_CCK		0x0000
#define	PHY_TXC_FT_OFDM		0x0001
#define	PHY_TXC_FT_HT		0x0002
#define	PHY_TXC_FT_VHT		0x0003
#define PHY_TXC_FT_HE		0x0004

#define	PHY_TXC_OLD_ANT_0	0x0000
#define	PHY_TXC_OLD_ANT_1	0x0100
#define	PHY_TXC_OLD_ANT_LAST	0x0300

/** PhyTxControl_1 for Mimophy */
#define PHY_TXC1_BW_MASK		0x0007
#define PHY_TXC1_BW_10MHZ		0
#define PHY_TXC1_BW_10MHZ_UP		1
#define PHY_TXC1_BW_20MHZ		2
#define PHY_TXC1_BW_20MHZ_UP		3
#define PHY_TXC1_BW_40MHZ		4
#define PHY_TXC1_BW_40MHZ_DUP		5
#define PHY_TXC1_MODE_SHIFT		3
#define PHY_TXC1_MODE_MASK		0x0038
#define PHY_TXC1_MODE_SISO		0
#define PHY_TXC1_MODE_CDD		1
#define PHY_TXC1_MODE_STBC		2
#define PHY_TXC1_MODE_SDM		3
#define PHY_TXC1_CODE_RATE_SHIFT	8
#define PHY_TXC1_CODE_RATE_MASK		0x0700
#define PHY_TXC1_CODE_RATE_1_2		0
#define PHY_TXC1_CODE_RATE_2_3		1
#define PHY_TXC1_CODE_RATE_3_4		2
#define PHY_TXC1_CODE_RATE_4_5		3
#define PHY_TXC1_CODE_RATE_5_6		4
#define PHY_TXC1_CODE_RATE_7_8		6
#define PHY_TXC1_MOD_SCHEME_SHIFT	11
#define PHY_TXC1_MOD_SCHEME_MASK	0x3800
#define PHY_TXC1_MOD_SCHEME_BPSK	0
#define PHY_TXC1_MOD_SCHEME_QPSK	1
#define PHY_TXC1_MOD_SCHEME_QAM16	2
#define PHY_TXC1_MOD_SCHEME_QAM64	3
#define PHY_TXC1_MOD_SCHEME_QAM256	4

/* PhyTxControl for HTphy that are different from Mimophy */
#define	PHY_TXC_HTANT_MASK		0x3fC0	/**< bit 6, 7, 8, 9, 10, 11, 12, 13 */
#define	PHY_TXC_HTCORE_MASK		0x03C0	/**< core enable core3:core0, 1=enable, 0=disable */
#define	PHY_TXC_HTCORE_SHIFT		6	/**< bit 6, 7, 8, 9 */
#define	PHY_TXC_HTANT_IDX_MASK		0x3C00	/**< 4-bit, 16 possible antenna configuration */
#define	PHY_TXC_HTANT_IDX_SHIFT		10
#define	PHY_TXC_HTANT_IDX0		0
#define	PHY_TXC_HTANT_IDX1		1
#define	PHY_TXC_HTANT_IDX2		2
#define	PHY_TXC_HTANT_IDX3		3

/* PhyTxControl_1 for HTphy that are different from Mimophy */
#define PHY_TXC1_HTSPARTIAL_MAP_MASK	0x7C00	/**< bit 14:10 */
#define PHY_TXC1_HTSPARTIAL_MAP_SHIFT	10
#define PHY_TXC1_HTTXPWR_OFFSET_MASK	0x01f8	/**< bit 8:3 */
#define PHY_TXC1_HTTXPWR_OFFSET_SHIFT	3

/* IFS ctl */
#define IFS_USEEDCF		(1 << 2)

/* IFS ctl1 */
#define IFS_CTL1_EDCRS		(1 << 3)
#define IFS_CTL1_EDCRS_20L	(1 << 4)
#define IFS_CTL1_EDCRS_40	(1 << 5)
#define IFS_EDCRS_MASK		(IFS_CTL1_EDCRS | IFS_CTL1_EDCRS_20L | IFS_CTL1_EDCRS_40)
#define IFS_EDCRS_SHIFT		3

/* IFS ctl sel pricrs  */
#define IFS_CTL_CRS_SEL_20LL    1
#define IFS_CTL_CRS_SEL_20LU    2
#define IFS_CTL_CRS_SEL_20UL    4
#define IFS_CTL_CRS_SEL_20UU    8
#define IFS_CTL_CRS_SEL_MASK    (IFS_CTL_CRS_SEL_20LL | IFS_CTL_CRS_SEL_20LU | \
				IFS_CTL_CRS_SEL_20UL | IFS_CTL_CRS_SEL_20UU)
#define IFS_CTL_ED_SEL_20LL     (1 << 8)
#define IFS_CTL_ED_SEL_20LU     (1 << 9)
#define IFS_CTL_ED_SEL_20UL     (1 << 10)
#define IFS_CTL_ED_SEL_20UU     (1 << 11)
#define IFS_CTL_ED_SEL_MASK     (IFS_CTL_ED_SEL_20LL | IFS_CTL_ED_SEL_20LU | \
				IFS_CTL_ED_SEL_20UL | IFS_CTL_ED_SEL_20UU)

#define IFS_CTL_ED_SEL_MASK_GE133 0xffff

#define EDCA_PRI_VAL	0xe4
#define FT_HIPRI_VAL	0x4
#define FT_HIPRI_SHIFT	8
#define IFS_SEL_VAL	0x0
#define IFS_SEL_SHIFT	12
#define IFS1_SEL_VAL	0x1
#define IFS2_SEL_VAL	0x2
#define IFS_EDCAPRI_VAL		(IFS_SEL_VAL << IFS_SEL_SHIFT | \
				(FT_HIPRI_VAL << FT_HIPRI_SHIFT) | EDCA_PRI_VAL)
#define IFS1_EDCAPRI_VAL	(IFS1_SEL_VAL << IFS_SEL_SHIFT | \
				(FT_HIPRI_VAL << FT_HIPRI_SHIFT) | EDCA_PRI_VAL)
#define IFS2_EDCAPRI_VAL	(IFS2_SEL_VAL << IFS_SEL_SHIFT |\
				(FT_HIPRI_VAL << FT_HIPRI_SHIFT) | EDCA_PRI_VAL)

/* MacTxControlLow */
#define D11AC_TXC_UPD_CACHE		0x0002
#define D11AX_TXC_FIXTXPWR		0x0004	/**< set for tx power override, e.g. OLPC */
#define D11AX_TXC_TXPWRIDX_MASK		0x0018	/**< txpower offset in shmem */
#define D11AX_TXC_TXPWRIDX_SHIFT	3
#define D11REV128_TXC_ENC		0x0020	/**< HW encryption */
#define D11AC_TXC_AMPDU			0x0040	/**< Is aggregate-able */
#define D11AC_TXC_IACK			0x0080	/**< Expect immediate ACK */
#define D11AC_TXC_LFRM			0x0100	/**< Use long/short retry frame count/limit */
#define D11AC_TXC_IPMQ			0x0200	/**< Ignore PMQ */
#define D11AC_TXC_MBURST		0x0400	/**< Burst mode */
#define D11AC_TXC_ASEQ			0x0800	/**< Add ucode generated seq num */
#define D11AC_TXC_AGING			0x1000	/**< Use lifetime */
#define D11AC_TXC_AMIC			0x2000	/**< Compute and add TKIP MIC */
#define D11AC_TXC_STMSDU		0x4000	/**< First MSDU */
#define D11AC_TXC_URIFS			0x8000	/**< Use RIFS */

/* MacTxControlHigh */
#define D11AC_TXC_DISFCS		0x0001	/**< Discard FCS */
#define D11AC_TXC_FIX_RATE		0x0002	/**< Use primary rate only */
#define D11AC_TXC_SVHT			0x0004	/**< Single VHT mpdu ampdu */
#define D11AC_TXC_PPS			0x0008	/**< Enable PS Pretend feature */
#define D11AX_TXC_RANGING		0x0010	/**< Ranging frame (11az NDPA) */
#ifdef TESTBED_AP_11AX
/* Override: assumption is that the testbed AP will not need to support 11az ranging */
#define D11AC_TXC_FIXDUR		0x0010	/**< Fixed Duration only applicable for WFA ucode */
#endif /* TESTBED_AP_11AX */
#define D11AC_TXC_TIMBC_TSF		0x0020	/**< Enable TIMBC tsf field present */
#define D11AC_TXC_TCPACK		0x0040
#define D11AC_TXC_TOF			0x0100	/**< Enab wifi ranging processing for rxd frames */
#define D11AC_TXC_MU			0x0200	/**< MU Tx data, any MU (HE, VHT) */
#define MCTL1_TX_THROTTLE		0x0400  /**< DL throttle */
#define MCTL1_ADDIV			0x0800  /**< add ucode generated IV seqnum */
#define D11REV128_TXC_TWT		0x1000	/**< TWT Tx data */
#define D11REV128_TXC_INSHTC		0x4000	/**< Insert HTC field */
#define D11REV128_TXC_INSAVB		0x8000	/**< Insert 10-byte AVB Tx timestamp */
#define D11AC_TXC_BFIX			0x0800	/**< BFI from SHMx */

#ifdef BCM_CSIMON
#define C_CTX_MCTL1_CSI_NBIT		13
#define D11REV128_TXC_CSI		(0x1 << C_CTX_MCTL1_CSI_NBIT) /**< Enable CSI */
#endif /* BCM_CSIMON */

#define D11AC_TSTAMP_SHIFT		8	/**< Tstamp in 256us units */
/* TXPWR overide indicies */
#define D11AX_TXC_TXPWRIDX_0		0	/**< used for OLPC training packets */
#define D11AX_TXC_TXPWRIDX_1		1	/**< used for SCAN_TX_MAX_POWER packets */
#define D11AX_TXC_TXPWRIDX_2		2	/* spare */
#define D11AX_TXC_TXPWRIDX_3		3	/* spare */

/* PhyTxControlWord_0 */
#define D11AC_PHY_TXC_FT_MASK		0x0003

/* vht txctl0 */
#define D11AC_PHY_TXC_NON_SOUNDING	0x0004
#define D11AC_PHY_TXC_BFM		0x0008
#define D11AC_PHY_TXC_SHORT_PREAMBLE	0x0010
#define D11AC2_PHY_TXC_STBC		0x0020
#define D11AC_PHY_TXC_ANT_MASK		0x3FC0
#define D11AC_PHY_TXC_CORE_MASK		0x03C0
#define D11AC_PHY_TXC_CORE_SHIFT	6
#define D11AC_PHY_TXC_ANT_IDX_MASK	0x3C00
#define D11AC_PHY_TXC_ANT_IDX_SHIFT	10
#define D11AC_PHY_TXC_BW_MASK		0xC000
#define D11AC_PHY_TXC_BW_SHIFT		14
#define D11AC_PHY_TXC_BW_20MHZ		0x0000
#define D11AC_PHY_TXC_BW_40MHZ		0x4000
#define D11AC_PHY_TXC_BW_80MHZ		0x8000
#define D11AC_PHY_TXC_BW_160MHZ		0xC000

/* PhyTxControlWord_1 */
#define D11AC_PHY_TXC_PRIM_SUBBAND_MASK		0x0007
#define D11AC_PHY_TXC_PRIM_SUBBAND_LLL		0x0000
#define D11AC_PHY_TXC_PRIM_SUBBAND_LLU		0x0001
#define D11AC_PHY_TXC_PRIM_SUBBAND_LUL		0x0002
#define D11AC_PHY_TXC_PRIM_SUBBAND_LUU		0x0003
#define D11AC_PHY_TXC_PRIM_SUBBAND_ULL		0x0004
#define D11AC_PHY_TXC_PRIM_SUBBAND_ULU		0x0005
#define D11AC_PHY_TXC_PRIM_SUBBAND_UUL		0x0006
#define D11AC_PHY_TXC_PRIM_SUBBAND_UUU		0x0007
#define D11AC_PHY_TXC_TXPWR_OFFSET_MASK		0x01F8
#define D11AC_PHY_TXC_TXPWR_OFFSET_SHIFT	3
#define D11AC2_PHY_TXC_TXPWR_OFFSET_MASK	0x03F8
#define D11AC2_PHY_TXC_TXPWR_OFFSET_SHIFT	3
#define D11AC_PHY_TXC_TXBF_USER_IDX_MASK	0x7C00
#define D11AC_PHY_TXC_TXBF_USER_IDX_SHIFT	10
#define D11AC2_PHY_TXC_DELTA_TXPWR_OFFSET_MASK	0x7C00
#define D11AC2_PHY_TXC_DELTA_TXPWR_OFFSET_SHIFT	10
#define D11AC2_PHY_TXC_MU			0x8000

/* PhyTxControlWord_2 phy rate */
#define D11AC_PHY_TXC_PHY_RATE_MASK		0x003F
#define D11AC2_PHY_TXC_PHY_RATE_MASK		0x007F

/* 11b phy rate */
#define D11AC_PHY_TXC_11B_PHY_RATE_MASK		0x0003
#define D11AC_PHY_TXC_11B_PHY_RATE_1		0x0000
#define D11AC_PHY_TXC_11B_PHY_RATE_2		0x0001
#define D11AC_PHY_TXC_11B_PHY_RATE_5_5		0x0002
#define D11AC_PHY_TXC_11B_PHY_RATE_11		0x0003

/* 11a/g phy rate */
#define D11AC_PHY_TXC_11AG_PHY_RATE_MASK	0x0007
#define D11AC_PHY_TXC_11AG_PHY_RATE_6		0x0000
#define D11AC_PHY_TXC_11AG_PHY_RATE_9		0x0001
#define D11AC_PHY_TXC_11AG_PHY_RATE_12		0x0002
#define D11AC_PHY_TXC_11AG_PHY_RATE_18		0x0003
#define D11AC_PHY_TXC_11AG_PHY_RATE_24		0x0004
#define D11AC_PHY_TXC_11AG_PHY_RATE_36		0x0005
#define D11AC_PHY_TXC_11AG_PHY_RATE_48		0x0006
#define D11AC_PHY_TXC_11AG_PHY_RATE_54		0x0007

/* 11ac phy rate */
#define D11AC_PHY_TXC_11AC_MCS_MASK		0x000F
#define D11AC_PHY_TXC_11AC_NSS_MASK		0x0030
#define D11AC_PHY_TXC_11AC_NSS_SHIFT		4

/* 11n phy rate */
#define D11AC_PHY_TXC_11N_MCS_MASK		0x003F
#define D11AC2_PHY_TXC_11N_MCS_MASK		0x007F

/* PhyTxControlWord_2 rest */
#define D11AC_PHY_TXC_STBC			0x0040
#define D11AC_PHY_TXC_DYN_BW_IN_NON_HT_PRESENT	0x0080
#define D11AC_PHY_TXC_DYN_BW_IN_NON_HT_DYNAMIC	0x0100
#define D11AC2_PHY_TXC_TXBF_USER_IDX_MASK	0xFE00
#define D11AC2_PHY_TXC_TXBF_USER_IDX_SHIFT	9

/* RtsCtsControl */
#define D11AC_RTSCTS_FRM_TYPE_MASK	0x0001	/**< frame type */
#define D11AC_RTSCTS_FRM_TYPE_11B	0x0000	/**< 11b */
#define D11AC_RTSCTS_FRM_TYPE_11AG	0x0001	/**< 11a/g */
#define D11AC_RTSCTS_USE_RTS		0x0004	/**< Use RTS */
#define D11AC_RTSCTS_USE_CTS		0x0008	/**< Use CTS */
#define D11AC_RTSCTS_SHORT_PREAMBLE	0x0010	/**< Long/short preamble: 0 - long, 1 - short? */
#define D11AC_RTSCTS_LAST_RATE		0x0020	/**< this is last rate */
#define D11AC_RTSCTS_IMBF		0x0040	/**< Implicit TxBF */
#define D11AX_RTCTL_BFM			0x0080	/**< beamforming */
#define D11AX_RTCTL_BFM0STBC		0x1000	/**< stbc on/off when bfm=0 */
#define D11BE_RTCTL_BFM0STBC_EHTLDPC	0x1000	/**< for EHT: ldpc on/off, non-EHT: stbc */
#define D11AX_RTCTL_DTPCPROBE		0x2000  /**< dtpc probing frame */
#define D11AX_RTCTL_BWPROBE		0x4000	/**< bw probing */

#define D11AC_RTSCTS_BF_IDX_MASK	0xF000	/**< 4-bit index to the beamforming block */
#define D11AC_RTSCTS_BF_IDX_SHIFT	12
#define D11AC_RTSCTS_RATE_MASK		0x0F00	/**< Rate table offset: bit 3-0 of PLCP byte 0 */
#define D11AC_RTSCTS_USE_RATE_SHIFT	8

/* BssIdEncAlg */
#define D11AC_BSSID_MASK		0x000F	/**< BSS index */
#define D11AC_BSSID_SHIFT		0
#define D11AC_ENCRYPT_ALG_MASK		0x00F0	/**< Encryption algoritm */
#define D11AC_ENCRYPT_ALG_SHIFT		4
#define D11AC_ENCRYPT_ALG_NOSEC		0x0000	/**< No security */
#define D11AC_ENCRYPT_ALG_WEP		0x0010	/**< WEP */
#define D11AC_ENCRYPT_ALG_TKIP		0x0020	/**< TKIP */
#define D11AC_ENCRYPT_ALG_AES		0x0030	/**< AES */
#define D11AC_ENCRYPT_ALG_WEP128	0x0040	/**< WEP128 */
#define D11AC_ENCRYPT_ALG_NA		0x0050	/**< N/A */
#define D11AC_ENCRYPT_ALG_WAPI		0x0060	/**< WAPI */

/* AmpduDur */
#define D11AC_AMPDU_MIN_DUR_IDX_MASK	0x000F	/**< AMPDU minimum duration index */
#define D11AC_AMPDU_MIN_DUR_IDX_SHIFT	0
#define D11AC_AMPDU_MAX_DUR_MASK	0xFFF0	/**< AMPDU maximum duration in unit 16 usec */
#define D11AC_AMPDU_MAX_DUR_SHIFT	4

/**
 * Macros used for filling PhyTxCtlWord
 */

/* PhyTxCtl Word 0 Byte 0 */
#define D11_REV80_PHY_TXC_FT_MASK		0x0007
#define D11_REV80_PHY_TXC_FMT_MASK		0x0018
#define D11_REV80_PHY_TXC_FMT_SHIFT		3
#define D11_REV80_PHY_TXC_NON_SOUNDING		0x0040
#define D11_REV80_PHY_TXC_SHORT_PREAMBLE	0x0080
/* PhyTxCtl Word 0 Byte 1 */
#define D11_REV80_PHY_RATE_MASK			0x007F
#define D11_REV80_PHY_TXC_STBC			0x0080

/* PhyTxCtl Word 1 (Bytes 2 - 3) */
#define D11_REV80_PHY_TXC_MU			0x8000
#define D11_REV80_PHY_TXC_BW_20MHZ		0x0000
#define D11_REV80_PHY_TXC_BW_40MHZ		0x0001
#define D11_REV80_PHY_TXC_BW_80MHZ		0x0002
#define D11_REV80_PHY_TXC_BW_160MHZ		0x0003
/* PhyTxCtl Word 2 (Bytes 4 -5) */
/* Though the width antennacfg, coremask fields are 8-bits,
 * only 4 bits is valid for 4369a0, hence masking only 4 bits
 */
#define D11_REV80_PHY_TXC_ANT_CONFIG_MASK		0x00F0
#define D11_REV80_PHY_TXC_CORE_MASK			0x000F
#define D11_REV80_PHY_TXC_ANT_CONFIG_SHIFT		4
/* upper byte- Ant. cfg, lower byte - Core  */
#define D11_REV80_PHY_TXC_ANT_CORE_MASK		0x0F0F

/* Phytx Ctl Sub band location */
#define D11_REV80_PHY_TXC_SB_SHIFT		2
#define D11_REV80_PHY_TXC_SB_MASK		0x001C

/* 11n phy rate */
#define D11_REV80_PHY_TXC_11N_MCS_MASK		0x003F
#define D11_REV80_PHY_TXC_11N_PROP_MCS		0x0040 /* this represents bit mcs[6] */

/* 11ac phy rate */
#define D11_REV80_PHY_TXC_11AC_NSS_SHIFT	4

/* PhyTxCtl Word0  */
#define D11_REV80_PHY_TXC_MCS_NSS_SHIFT		8

/* 11ax phy rate */
#define D11_REV80_PHY_TXC_11AX_NSS_SHIFT	4

/* PHY control word definitions for Corerev 133 (and up) */

/* PhyTxCtl Word 0 Byte 0: */
#define D11_REV133_PHY_TXC_FT_MASK		0x0F
#define D11_REV133_PHY_TXC_FT_SHIFT		0
#define D11_REV133_PHY_TXC_PPDU_FMT_MASK	0x70
#define D11_REV133_PHY_TXC_PPDU_FMT_SHIFT	4
#define D11_REV133_PHY_TXC_NON_SOUNDING		0x80

/* PhyTxCtl Word 0 Byte 1: 8 bits of MCS+NSS */

/* PhyTxCtl Word 1 */
#define D11_REV133_PHY_TXC_BW_MASK		0x0007
#define D11_REV133_PHY_TXC_BW_20MHZ		0x0000
#define D11_REV133_PHY_TXC_BW_40MHZ		0x0001
#define D11_REV133_PHY_TXC_BW_80MHZ		0x0002
#define D11_REV133_PHY_TXC_BW_160MHZ		0x0003
#define D11_REV133_PHY_TXC_BW_320_1MHZ		0x0004
#define D11_REV133_PHY_TXC_BW_320_2MHZ		0x0005
/* 6 is reserved, 7=240MHz; note: for 11ax 20MHz Range extension frames: 0 = RU242, 1 = RU106 */
#define D11_REV133_PHY_TXC_SUBBAND_MASK		0x0078
#define D11_REV133_PHY_TXC_SUBBAND_SHIFT	3
#define D11_REV133_PHY_TXC_MU			0x0080
#define D11_REV133_PHY_TXC_SHORT_PREAMBLE	0x0100
#define D11_REV133_PHY_TXC_STBC			0x0200
#define D11_REV133_PHY_TXC_DYNBW_PRESENT	0x0400
#define D11_REV133_PHY_TXC_DYNBW_MODE		0x0800
#define D11_REV133_PHY_TXC_RSVD			0xf000
/* remaining bits reserved */

/* PhyTxCtl Word 2 (Bytes 4 & 5): partial ofdma subband */

/* PhyTxCtl Word 3 */
#define D11_REV133_PHY_TXC_CORE_MASK		0x000F /* really 8 bits, but only support 4 */
#define D11_REV133_PHY_TXC_RSVD0_MASK		0xFF00

#define D11_PHY_TXC_FT(corerev, txc)	\
	((D11REV_GE(corerev, 133)) ? ((txc) & D11_REV133_PHY_TXC_FT_MASK) : \
	((txc) & D11_REV80_PHY_TXC_FT_MASK))

#define D11_PHY_TXC_FMT(corerev, txc)	\
	((D11REV_GE(corerev, 133)) ? \
	(((txc) & D11_REV133_PHY_TXC_PPDU_FMT_MASK) >> D11_REV133_PHY_TXC_PPDU_FMT_SHIFT) : \
	(((txc) & D11_REV80_PHY_TXC_FMT_MASK) >> D11_REV80_PHY_TXC_FMT_SHIFT))

/**
 * TX Descriptor definitions for supporting rev128 (HE AP)
 */
/** TXDescriptor for Corerev 128 */
typedef struct d11pktinfo_rev128 d11txh_rev128_t;
BWL_PRE_PACKED_STRUCT struct d11pktinfo_rev128 {
	uint16	TSOInfo;			/* 0. Not used */
	uint16	MacControl_0;			/* 2. MacTxControlLow */
	uint16	MacControl_1;			/* 4. MacTxControlHigh */
	uint16	MacControl_2;			/* 6. HE control */
	uint16	Chanspec;			/* 8 */
	uint16	FrameID;			/* 10. Ucode expects queue ID in lower 7 bits */
	uint16	SeqCtl;				/* 12 */
	uint16	FrmLen;				/* 14. From FC to FCS. In [bytes] units. */
	uint8	IVOffset_Lifetime_lo;		/* 16  6 bits IV Offset, 2 lo bits Exp time */
	uint8	Lifetime_hi;			/* 17. Expiration time hi 8bits. 1024 usec units */
	uint16	EnqueueTimestamp_L;		/* 18. 32-bit timestamp (TSF) when posted */
	uint16	EnqueueTimestamp_ML;		/* 20 */
	uint16	LinkMemIdxTID;			/* 22. Idx link table AMTIdx b0-11. TID b12-15 */
	uint16	RateMemIdxRateIdx;		/* 24. Idx rate table AMTIdx b0-8. b11-13 blk idx */
	uint16	OrderSeq;			/* 26. order seq number (valid for revid < 133) */
	uint16	TWTSPStart;			/* 28. TWT Service Period Start time */
	uint8	PUQID;				/* 30. PUQ ID */
	uint8	reserved;			/* 31. unused */
} BWL_POST_PACKED_STRUCT;

/** Ul-Ofdma Trigger Descriptor for Corerev 128 */
#define D11_ULOFDMA_MAX_NUSERS	32
typedef struct d11ulo_trig_txcfg d11ulo_trig_txcfg_t;
BWL_PRE_PACKED_STRUCT struct d11ulo_trig_txcfg {
	uint16  macctl;		/* 0 mac-control info */
	uint16	macctl1;	/* 1 mac-control1 */
	uint16	txcnt;		/* 2 some txmode info */
	uint16	maxdur;		/* 3 max ppdu dur */
	uint16	txctl;		/* 4 tx control info */
	uint16	macctl2;	/* 5 mac-control2 */
	uint16	pad;		/* 6 free */
	uint16	interval;	/* 7 fixed poll interval */
	uint16	pad1[4];	/* 8-11 free */
	uint16	rtupd_intvl;	/* 12 min interval to do OMU to get ratesel update */
	uint16	mmlen;		/* 13 min mpdu length in bytes */
	uint16	mlen;		/* 14 fixed avg min mpdu length in bytes. =0: auto */
	uint16	hold_timeout;	/* 15 timeout value for users on hold */
	uint16	internal0[5];	/* 16-20 internal usage */
	uint16	pad2[2];	/* 21-22 real-time trigger interval, read only */
	uint16	internal1[2];	/* 23-24 internal usage */
	uint16	mctl0;		/* 25 mctl0 */
	uint16	internal2[2];	/* 26-28 internal usage */
	uint16	minn;		/* 28 min # of users to start ul ofdma */
	uint16	nvld;		/* 29 # of valid entries in RLMEM[] */
	uint16	chanspec;	/* 30 chanspec */
	uint16	lmem[D11_ULOFDMA_MAX_NUSERS]; /* 31-62 rlmem idx list for upto 32 users */
	uint16	rmem[D11_ULOFDMA_MAX_NUSERS]; /* 63-94 rlmem idx list for upto 32 users */
	uint16	ucfg[D11_ULOFDMA_MAX_NUSERS]; /* 95-126 per user config */
} BWL_POST_PACKED_STRUCT;

typedef struct d11ulmu_txd d11ulmu_txd_t;
BWL_PRE_PACKED_STRUCT struct d11ulmu_txd {
	/* scheduler info */
	uint16	frameid;	/* 0 frame id */
	uint16	mctl0;		/* 1 mac control word, same offset as txfifo mctl */
	uint16	chanspec;	/* 2 chan spec info */
	uint16	utxdcmd;	/* 3 utxd command, see bit def below */
	uint16	ts_l;		/* 4 time stamp lower 16bits */
	uint16	ts_h;		/* 5 time stamp higher 16bits */
	uint16	pad[10];
	/* per user info */
	uint16	tagid;		/* 16 tagid for grouping */
	uint16	glmem;		/* 17 main linkmem index */
	uint16	urmem;		/* 18 ul ratemem index */
	uint16	intvl_min;	/* 19 ASR min interval */
	uint16	intvl_max;	/* 20 ASR max interval */
	uint16	byterate;	/* 21 ASR byterate */
	uint16	pad1[6];
	/* rate info */
	uint16	ucfg;		/* 28 user configuration */
	uint16	pad2;
	uint16	rtctl;		/* 30 rate control */
	uint16	trssi;		/* 31 target RSSI */
	uint16	rt0;		/* 32 rate 0 info */
	uint16	rt1;		/* 33 rate 1 info */
	uint16	rt2;		/* 34 rate 2 info */
	uint16	rt3;		/* 35 rate 3 info */
	uint16	mcsbmp[4];	/* 36 - 39 mcs bitmap */
} BWL_POST_PACKED_STRUCT;

typedef struct d11tab_txd d11tab_txd_t;

#define D11TAB_METHOD_TYPE_BITS   3
BWL_PRE_PACKED_STRUCT struct d11tab_txd {
	/* scheduler info */
	uint16	frameid;	/* 0 frame id */

	uint16	puqidx:8;	/* 1 info */
	uint16	type:1;		/* 1 info */
	uint16	score:3;	/* 1 info */
	uint16	nss:2;		/* 1 info */
	uint16	unused0:1;	/* 1 info */
	uint16	hpp:1;		/* 1 info */

	uint16	mucount:5;	/* 2 group */
	uint16	unused1:1;	/* 2 group */
	uint16	mufirst:1;	/* 2 group */
	uint16	mulast:1;	/* 2 group */
	uint16	unused2:8;	/* 2 group */

	uint16	duration;	/* 3 airtime duration us */

	uint16	lifetime;	/* 4 lifetime us */

	uint16	flags;		/* 5 internal use */
	uint16	scb_flowid;	/* 6 internal TAF use */

	uint16	prio:3;		/* 7 internal TAF use */
	uint16	index:3;	/* 7 internal TAF use */
	uint16	level2:1;	/* 7 internal TAF use */
	uint16	puq_ps_clear:1;	/* 7 internal TAF use */
	uint16	dontq:1;	/* 7 internal TAF use */
	uint16	remote:1;	/* 7 internal TAF use */
	uint16	method_type:D11TAB_METHOD_TYPE_BITS;
		/* 7 internal TAF use */
	uint16	tafunused0:3;	/* 7 internal TAF use */

	uint16	tafdur_scale;	/* 8 internal TAF use */

	uint16	tafduration[2];	/* 9-10  internal TAF use */

	uint16	time[2];	/* 11 - 12 internal TAF use */
	uint16  taf_scb_idx;	/* 13 internal TAF use */
	uint16	pad0[8];	/* reserved */
} BWL_POST_PACKED_STRUCT;

#define D11_UCTX_CMD_TYPE_MASK		0x000f /* command type */
#define D11_UCTX_CMD_TYPE_SHIFT		0
#define D11_UCTX_CMD_PARAMS_MASK	0x00f0 /* command params */
#define D11_UCTX_CMD_PARAMS_SHIFT	4
#define D11_UCTX_CMD_TYPE(a)		(((a) & D11_UCTX_CMD_TYPE_MASK) >> \
						D11_UCTX_CMD_TYPE_SHIFT)

#define D11_UCTX_CMD_GLBUPD		0 /* global update */
#define D11_UCTX_CMD_USRUPD		1 /* user update */
#define D11_UCTX_CMD_USRDEL		2 /* user delete */
#define D11_UCTX_CMD_ASRUPD		3 /* ASR Update */
#define D11_UCTX_CMD_ASRSTP		4 /* ASR Stop */

/* bit definition for user update cmd params */
#define D11_UCTXCMD_USRUPD_TRFC_MASK	0x0010	/* traffic update */
#define D11_UCTXCMD_USRUPD_RATE_MASK	0x0020	/* rate update */
#define D11_UCTXCMD_USRUPD_R2C_MASK		0x0040	/* run2complete mode */
#define D11_UCTXCMD_USRUPD_AIR_RFSH_MASK	0x0080	/* 1: refresh rem air; 0: accumulation */
#define D11_UCTXCMD_USRUPD_BYTE_RFSH_MASK	0x00100	/* 1: refresh rem byte; 0: accumulation */
#define D11_UCTXCMD_USRUPD_RFSH_MASK	(D11_UCTXCMD_USRUPD_AIR_RFSH_MASK |\
		D11_UCTXCMD_USRUPD_BYTE_RFSH_MASK)
#define D11_UCTXCMD_USRUPD_ADD_MASK	0x0200	/* add user */

/* bit definition for user delete cmd params */
#define D11_UCTXCMD_USRDEL_SOFT_MASK	0x0010	/* 1: soft; 0: hard */

/* bit definition for ASR cmd AC param bit 14 and 15 */
#define D11_UCTXCMD_ASRUPD_AC_MASK	0xC000	/* ASR upd/del AC param mask */
#define D11_UCTXCMD_ASRUPD_AC_SHIFT	14	/* ASR upd/del AC param shift */

#define DOT11_HETB_1XLTF_1U6S_GI    0
#define DOT11_HETB_2XLTF_1U6S_GI    1

#define DOT11_HETB_1XHELTF_NLTF     0
#define DOT11_HETB_2XHELTF_NLTF     1

#define D11_ULOTXD_MACTL_MODE_NBIT			0
#define D11_ULOTXD_MACTL_FIXDUR_NBIT			1
#define D11_ULOTXD_MACTL_UTXD_SHIFT			2
#define D11_ULOTXD_MACTL_UTXD_MASK			0x0004
#define D11_ULOTXD_MACTL_ULMLOFB_SHIFT			3
#define D11_ULOTXD_MACTL_ULMLOFB_MASK			0x0008
#define D11_ULOTXD_MACTL_ACBMP_SHIFT			4
#define D11_ULOTXD_MACTL_ACBMP_MASK			0x00f0
#define D11_ULOTXD_MACTL_PTYPE_SHIFT			8
#define D11_ULOTXD_MACTL_PTYPE_MASK			0x0f00
#define D11_ULOTXD_MACTL_DURCFG_SHIFT			12
#define D11_ULOTXD_MACTL_DURCFG_MASK			0x3000
#define D11_ULOTXD_MACTL_MIXBWOP_SHIFT			14
#define D11_ULOTXD_MACTL_MIXBWOP_MASK			0x4000
#define D11_ULOTXD_MACTL_MIXEDBW_SHIFT			15
#define D11_ULOTXD_MACTL_MIXEDBW_MASK			0x8000

/* gap */
#define D11_ULOTXD_MACTL1_DSCHED_SHIFT			2	/* driver scheduler */
#define D11_ULOTXD_MACTL1_DSCHED_MASK			0x0004
/* skip ratesel for resp_tmput specific to emlsr cases
 * LMAC skips FBR as well for rsp_tmput cases
 */
#define D11_ULOTXD_MACTL1_LCNT0_RTUPD_SHIFT		3
#define D11_ULOTXD_MACTL1_LCNT0_RTUPD_MASK		0x0008
#define D11_ULOTXD_MACTL1_SKIPBSRP_SHIFT		4
#define D11_ULOTXD_MACTL1_SKIPBSRP_MASK			0x0010
#define D11_ULOTXD_MACTL1_SKIPMUSNR_SHIFT		5
#define D11_ULOTXD_MACTL1_SKIPMUSNR_MASK		0x0020
#define D11_ULOTXD_MACTL1_MUSNRDIFF_SHIFT		7
#define D11_ULOTXD_MACTL1_MUSNRDIFF_MASK		0x0080
#define D11_ULOTXD_MACTL1_NOFBCTSOMU_SHIFT		10
#define D11_ULOTXD_MACTL1_NOFBCTSOMU_MASK		0x0400
#define D11_ULOTXD_MACTL1_NOFBCTSMMU_SHIFT		11
#define D11_ULOTXD_MACTL1_NOFBCTSMMU_MASK		0x0800
#define D11_ULOTXD_MACTL1_NOPEAKSCHED_SHIFT		14
#define D11_ULOTXD_MACTL1_NOPEAKSCHED_MASK		0x4000
#define D11_ULOTXD_MACTL1_RUCFG_SHIFT			15
#define D11_ULOTXD_MACTL1_RUCFG_MASK			0x8000

#define D11_ULOTXD_TXCTL_CPF_SHIFT	0
#define D11_ULOTXD_TXCTL_CPF_MASK	0x0003
#define D11_ULOTXD_TXCTL_NLTF_SHIFT	2
#define D11_ULOTXD_TXCTL_NLTF_MASK	0x001c

// definition for ucfg
#define D11_ULOTXD_UCFG_MCS_SHIFT		0
#define D11_ULOTXD_UCFG_MCS_MASK		0x000f
#define D11_ULOTXD_UCFG_NSS_SHIFT		4
#define D11_ULOTXD_UCFG_NSS_MASK		0x0030
#define D11_ULOTXD_UCFG_MCSNSS_MASK		0x003f
#define D11_ULOTXD_UCFG_FIXRT_SHIFT		6
#define D11_ULOTXD_UCFG_FIXRT_MASK		0x0040
#define D11_ULOTXD_UCFG_FIXTAGID_SHIFT		7
#define D11_ULOTXD_UCFG_FIXTAGID_MASK		0x0080
#define D11_ULOTXD_UCFG_TRSSI_SHIFT		8
#define D11_ULOTXD_UCFG_TRSSI_MASK		0x7f00
#define D11_ULOTXD_UCFG_FIXRSSI_SHIFT		15
#define D11_ULOTXD_UCFG_FIXRSSI_MASK		0x8000

// definition for ucfg1
#define D11_ULOTXD_UCFG1_FIXMLEN_MASK		0x0002

#define D11_ULOTXD_UCFG_SET_MCS(a, v)	((a) = ((a) & ~D11_ULOTXD_UCFG_MCS_MASK) | (((v) << \
					D11_ULOTXD_UCFG_MCS_SHIFT) & D11_ULOTXD_UCFG_MCS_MASK))
#define D11_ULOTXD_UCFG_GET_MCS(a)	(((a) & D11_ULOTXD_UCFG_MCS_MASK) >> \
					D11_ULOTXD_UCFG_MCS_SHIFT)
#define D11_ULOTXD_UCFG_SET_NSS(a, v)	((a) = ((a) & ~D11_ULOTXD_UCFG_NSS_MASK) | (((v) << \
					D11_ULOTXD_UCFG_NSS_SHIFT) & D11_ULOTXD_UCFG_NSS_MASK))
#define D11_ULOTXD_UCFG_GET_NSS(a)	(((a) & D11_ULOTXD_UCFG_NSS_MASK) >> \
					D11_ULOTXD_UCFG_NSS_SHIFT)
#define D11_ULOTXD_UCFG_SET_MCSNSS(a, v) ((a) = ((a) & ~D11_ULOTXD_UCFG_MCSNSS_MASK) | (((v) << \
					D11_ULOTXD_UCFG_MCS_SHIFT) & D11_ULOTXD_UCFG_MCSNSS_MASK))
#define D11_ULOTXD_UCFG_GET_MCSNSS(a)	(((a) & D11_ULOTXD_UCFG_MCSNSS_MASK) >> \
					D11_ULOTXD_UCFG_MCS_SHIFT)
#define D11_ULOTXD_UCFG_SET_TRSSI(a, v)	((a) = ((a) & ~D11_ULOTXD_UCFG_TRSSI_MASK) | (((v) << \
					D11_ULOTXD_UCFG_TRSSI_SHIFT) & D11_ULOTXD_UCFG_TRSSI_MASK))
#define D11_ULOTXD_UCFG_GET_TRSSI(a)	(((a) & D11_ULOTXD_UCFG_TRSSI_MASK) >> \
					D11_ULOTXD_UCFG_TRSSI_SHIFT)

#define D11_REV128_TXH_LEN			sizeof(d11txh_rev128_t)	/* 32 bytes */
#define D11_REV128_TXFID_FIFO_MASK		0x007F		/* TX FIFO index */
#define D11_REV128_TXFID_SEQ_MASK		0xFF80		/* Frame sequence number */
#define D11_REV128_TXFID_SEQ_SHIFT		7		/* Frame sequence number shifts */
#define D11_REV128_TXFID_MAX_BCMC_FID \
		((D11_REV128_TXFID_SEQ_MASK >> D11_REV128_TXFID_SEQ_SHIFT)+1) /* 512 */
#define D11_REV128_LIFETIME_SHIFT		10		/* Lifetime in 1024us units */
#define D11_REV128_LIFETIME_LO_SHIFT		6		/* 2 Highest bits are for lo part */
#define D11_REV128_LIFETIME_LO_MASK		0x3		/* 2 Highest bits are for lo part */
#define D11_REV128_LIFETIME_MAX			0x3FF		/* Max value is 1023 (10bits) */
#define D11_REV128_LINKIDX_MASK			0xFFF
#define D11_REV128_LINKTID_SHIFT		12
#define D11_REV128_RATEIDX_MASK			0x1FF
#define D11_REV128_RATE_BSRT_NBIT		10
#define D11_REV128_RATE_BSRTFT_NBIT		11
#define D11_REV128_RATE_SPECRATEIDX_SHIFT	12
#define D11_REV128_RATE_SPECRATEIDX_MASK	0x7000
#define	D11_TXH_LEN				D11_REV128_TXH_LEN
#define D11_LINKENTRY_NUM_TIDS			8
#define D11_RATE_LINK_MEM_IDX_INVALID		AMT_SIZE_512 /* 0x200 */

/** Per-TID info in LinkMem entry for LinkMem table (new in corerev 128) */
typedef struct d11linkmem_ptid d11linkmem_ptid_t;
BWL_PRE_PACKED_STRUCT struct d11linkmem_ptid {
	uint8  BAWin;         /* BA window -1. 0 means 1, 255 means 256 */
	uint8  ampdu_mpdu;    /* Max ampdu mpdu num - 1. 0 means 1, 255 means 256 */
} BWL_POST_PACKED_STRUCT;

/** LinkMem entry for LinkMem table (new in corerev 128) */
/* contains ONLY the fields that are placed and used identically between rev128 and rev133 */
BWL_PRE_PACKED_STRUCT struct d11linkmem_entry_common {
	/* first part is shared with/written by all of SW and consumed by ucode */
	uint8               BssIdx;            /* 5 bits P2P/MBSS BssIdx, 2 epoch bits and SecBSS */
	uint8               BssColor_valid;    /* 6 bits:bss color, bit 7:valid */
	uint16              StaID_IsAP;        /* 12 bits AID, bit14=DEFRAG, bit15=IsAP */
	uint16              EncryptInfo;       /* 4 bits of EncryptAlgo, 10 of KeyIdx */
	uint16              rsvd1;             /* OMI, different format for different corerevs */
	uint16              RtsDurThresh;      /* unit: usec */
	uint16              ampdu_info;        /* 6 bits MaxRxFactor, 10 bits ampdu_mpdu_all */
	uint16              rsvd2[D11_LINKENTRY_NUM_TIDS]; /* ampdu_info, format rev specific */
	uint8               MultiTIDAggBitmap; /* TID bitmap that can be aggregated; 0 = disabled */
	uint8               MultiTIDAggNum;    /* Max nr of TIDs that can be aggregated */
	uint16              AmpMaxDurIdx;      /* AMPDU max dur in usec. Mixed-mode << 5 msec */
	uint32              reserved3;         /* PPET and/or AmpMinDur, different formats */
	uint16              reserved4;         /* BA len, different formats */
	uint16              fragTx_minru;      /* frag tx params, 4 bits minRU */
	uint16              BFIConfig0;        /* 3 bits bfenss, 3 bits bfrnss, 8 bits BFIIdx */
	uint16              BFIConfig1;        /* 3 bits bf conf, rest misc capabilities */
} BWL_POST_PACKED_STRUCT;

/* format as used by rev 128 - rev 132; contains all fields, even commons ones (prefixed with _) */
BWL_PRE_PACKED_STRUCT struct d11linkmem_entry_rev128 {
	/* first part is shared with/written by all of SW and consumed by ucode */
	uint8              _BssIdx;            /* 5 bits P2P/MBSS BssIdx, 2 epoch bits and SecBSS */
	uint8              _BssColor_valid;    /* 6 bits:bss color, bit 7:valid */
	uint16             _StaID_IsAP;        /* 12 bits AID, bit14=DEFRAG, bit15=IsAP */
	uint16             _EncryptInfo;       /* 4 bits of EncryptAlgo, 10 of KeyIdx */
	uint16              OMI;               /* 12 bits OMI HE-control field, 4 misc cap bits */
	uint16             _RtsDurThresh;      /* unit: usec */
	uint16             _ampdu_info;        /* 6 bits MaxRxFactor, 10 bits ampdu_mpdu_all */
	d11linkmem_ptid_t   ampdu_ptid[D11_LINKENTRY_NUM_TIDS];
	uint8              _MultiTIDAggBitmap; /* TID bitmap that can be aggregated; 0 = disabled */
	uint8              _MultiTIDAggNum;    /* Max nr of TIDs that can be aggregated */
	uint16             _AmpMaxDurIdx;      /* AMPDU max dur in usec. Mixed-mode << 5 msec */
	uint32              PPET_AmpMinDur;    /* 24 bits of PPET for all NSS, 8 bits AmpMinDur */
	uint16              baLen;             /* BA len for each tid */
	uint16             _fragTx_minru;      /* frag tx params, 4 bits minRU */
	uint16             _BFIConfig0;        /* 3 bits bfenss, 3 bits bfrnss, 8 bits BFIIdx */
	uint16             _BFIConfig1;        /* 3 bits bf conf, rest misc capabilities */
	/* next part is ucode internal data initialized by SW, maintained by ucode */
	uint32              TWTSPstart_end;    /* Ucode internal (written back by SW) */
	uint16              BFRStat0;          /* Ucode internal (TXBF related) */
	uint16              BFRStat1;          /* Ucode internal (TXBF related) */
	uint16              BFRStat2;          /* Ucode internal (TXBF related) */
	uint16              OMIStat;           /* Ucode internal (TXBF related) */
	uint16              txv;               /* Ucode internal (TXBF related) */
	uint16              mtxv;              /* Ucode internal (TXBF related) */
	uint16              UrMem;             /* Ucode internal (TXBF related) */
	uint16              pad;              /* Ucode internal (TXBF related) */
	/* another 32 bytes reserved exclusively for ucode usage */
	// uint8 RESERVED[32]; /* not defined to reserve SW memory */
} BWL_POST_PACKED_STRUCT;

/* format as used by rev 133-; contains all fields, even commons ones (prefixed with _) */
BWL_PRE_PACKED_STRUCT struct d11linkmem_entry_rev133 {
	/* first part is shared with/written by all of SW and consumed by ucode */
	uint8      _BssIdx;            /* 5 bits P2P/MBSS BssIdx, 2 epoch bits and SecBSS */
	uint8      _BssColor_valid;    /* 6 bits:bss color, bit 7:valid */
	uint16     _StaID_IsAP;        /* 12 bits AID, bit14=DEFRAG, bit15=IsAP */
	uint16     _EncryptInfo;       /* 4 bits of EncryptAlgo, 10 of KeyIdx */
	uint16      OMI;               /* OMI HE-control + EHT OM */
	uint16     _RtsDurThresh;      /* unit: usec */
	uint16     _ampdu_info;        /* 6 bits MaxRxFactor, 10 bits ampdu_mpdu_all */
	uint16      ampdu_ptid[D11_LINKENTRY_NUM_TIDS]; /* 12 bits ampdu_mpdu 4 bits log_2(BAwin) */
	uint8      _MultiTIDAggBitmap; /* TID bitmap that can be aggregated; 0 = disabled */
	uint8      _MultiTIDAggNum;    /* Max nr of TIDs that can be aggregated */
	uint16     _AmpMaxDurIdx;      /* AMPDU max dur in usec. Mixed-mode << 5 msec */
	uint32      PPET;              /* 30 bits of PPET for all NSS */
	uint16      baLen;             /* BA len for each tid, 2 bits per TID */
	uint16     _fragTx_minru;      /* frag tx params, 4 bits minRU */
	uint16     _BFIConfig0;        /* 3 bits bfenss, 3 bits bfrnss, 8 bits BFIIdx */
	uint16     _BFIConfig1;        /* 3 bits bf conf, rest misc capabilities */
	uint16      MLO;               /* DL_TIDBMP [7:0], Mode [9:8], Enabled [11], JT [15:12] */
	uint16      AmpMinDur_HdrDur;  /* 10bits Min MPDU spacing, 6 bits TDC headrm dur */
	uint16      MTIDRX;
	uint16      MLD_ADDR_L;
	uint16      MLD_ADDR_M;
	uint16      MLD_ADDR_H;
	uint16      LINK_ADDR_L;
	uint16      LINK_ADDR_M;
	uint16      LINK_ADDR_H;
	uint16      MiscCap;           /* Misc Capabilities */
	uint16      RangingAz;         /* Ranging 11az */
	uint16      MLO1;              /* UL Trig [7:0] */
	uint16      MYMLD_ADDR_L;
	uint16      MYMLD_ADDR_M;
	uint16      MYMLD_ADDR_H;
	uint16      HPP;               /* HPP [7:0] */
	uint16      RangingAz1;        /* more az ranging config */
	uint16      RangingAz2;        /* more az ranging config */
	uint16      MLO2;              /* more MLO config */
	uint16      reserved[7];       /* words 41:47 */
	/* next part is ucode internal data initialized by SW, maintained by ucode */
	uint16      BFRStat0;          /* Ucode internal (TXBF related) */
	uint16      BFRStat1;          /* Ucode internal (TXBF related) */
	uint16      BFRStat2;          /* Ucode internal (TXBF related) */
	uint16      OMIStat;           /* Ucode internal (TXBF related) */
	uint16      txv;               /* Ucode internal (TXBF related) */
	uint16      mtxv;              /* Ucode internal (TXBF related) */
	uint16      UrMem;             /* Ucode internal (TXBF related) */
	uint16      pad;
	uint32      TWTSPstart_end;    /* Ucode internal */
	uint16      pad1[2];            /* make sure struct is 8byte aligned */
	/* another 8 bytes reserved exclusively for ucode usage */
	// uint8 RESERVED[8]; /* not defined to reserve SW memory */
} BWL_POST_PACKED_STRUCT;

typedef union d11linkmem_entry {
	struct d11linkmem_entry_common common;
	struct d11linkmem_entry_rev128 rev128;
	struct d11linkmem_entry_rev133 rev133;
} d11linkmem_entry_t;

#define D11_REV128_RATEENTRY_NUM_RATES			4 /* primary + 3 fallback rates */
#define D11_REV128_RATEENTRY_TXPHYCTL_WORDS		5
#define D11_REV128_RATEENTRY_NUM_BWS			6 /* 20, 40, 80, 160MHz, 320MHz, rsrvd */
#define D11_REV128_RATEENTRY_FBWPWR_WORDS		3

/** enum d11_rev128_bw_enum is used for all AX and later chips */
enum d11_rev128_bw_enum {
	D11_REV128_BW_20MHZ = 0,
	D11_REV128_BW_40MHZ = 1,
	D11_REV128_BW_80MHZ = 2,
	D11_REV128_BW_160MHZ = 3,
	D11_REV128_BW_SZ = 4,
	D11_REV133_BW_320MHZ = 4,
	D11_REV133_BW_SZ = 5
};

#ifdef WL11BE
#define D11_MAX_BW_ARRAY_SZ		D11_REV133_BW_SZ
#else
#define D11_MAX_BW_ARRAY_SZ		D11_REV128_BW_SZ
#endif /* WL11BE */
#define D11REV_BW_ARRAY_SZ(corerev)	(D11REV_GE((corerev), 133) ? \
					D11_REV133_BW_SZ : D11_REV128_BW_SZ)

/* C_LTX_OMI_POS */
typedef enum
{
	C_LTX_OMI_BW_NBIT	= 3,	// BW
	C_LTX_OMI_BW_LB		= 4,
	C_LTX_OMI_DLQ1024_NBIT	= 12,	// Not OMI field. DL supports 1024QAM for < 242 tones
	C_LTX_OMI_ULQ1024_NBIT	= 13,	// Not OMI field. UL supports 1024QAM for < 242 tones
	C_LTX_OMI_LDPC_NBIT	= 14,	// Not OMI field. Link layer ldpc cap indicator
	C_LTX_OMI_BSR_NBIT	= 15	// Not OMI field. BSR capable indicator
} eLnkOmiBitsDefinitions;
#define D11_LTX_OMISTAT_MASK	((1 << C_LTX_OMI_DLQ1024_NBIT) - 1)

/* C_LTX_FRAGTX_POS */
typedef enum
{
	C_LTX_FRAGTX_MINSZ_NBIT		= 0,	// Min fragment size.
	C_LTX_FRAGTX_MINSZ_LB		= 10,
	C_LTX_FRAGTXEN_NBIT		= 11,	// frag tx enable
	C_LTX_FRAGTX_MINRU_NBIT		= 12,	// Min RU selection
	C_LTX_FRAGTX_MINRU_LB		= 15
} eLnkFragTxBitsDefinitions;

/* C_LTX_BFICONFIG0_POS */
typedef enum
{
	C_LTX_TXTYPE_NBIT      = 0,    // tx type(0:ht, 1:vht, 2:he, 3:eht)
	C_LTX_TXTYPE_LB        = 1,    // last bit
	C_LTX_BFRNC_NBIT       = 2,    // Nc- min(#oBFE RX, #mBFR STS)- used in NDPA STA info
	C_LTX_BFRNC_LB         = 4,    // last bit
	C_LTX_BFRNDPS_NBIT     = 5,    // ndp NSS = min(#oBFR STS, #mBFR STS)
	C_LTX_BFRNDPS_LB       = 7,    // last bit
	C_LTX_MMU_NBIT         = 8,    // MU-MIMO
	C_LTX_OMU_NBIT         = 9,    // OFDMA
	C_LTX_TBCAP_NBIT       = 10,   // TB PPDU base Cap
	C_LTX_PBWCAP_NBIT      = 11,   // Partial BW Cap
	C_LTX_MUNG_NBIT        = 12,   // MU Ng bfe capability
	C_LTX_DISAMB_NBIT      = 13,   // DisAmb bit(set to 1)
	C_LTX_MUCB_NBIT        = 14,   // MU Cb bfe capability
	C_LTX_BFIVLD_NBIT      = 15    // valid indication
} eLnkBfiCfg0BitsDefinitions;
#define C_LTX_TXTYPE_BMSK	0x0003
#define C_LTX_BFRNDPS_BSZ	(C_LTX_BFRNDPS_LB - C_LTX_BFRNDPS_NBIT + 1)
#define C_LTX_BFRNC_BMSK	0x1c
#define C_LTX_BFRNDPS_BMSK	0xe0

/* C_LTX_BFICONFIG1_POS */
typedef enum
{
	C_LTX_BFENR_NBIT	= 0, // bfe Nr = min(bfe_sts, bfr_sts)
	C_LTX_BFENR_LB		= 2, // last bit
	C_LTX_TWTACT_NBIT	= 3, // in active TWT session
	C_LTX_PPDU160_NBIT	= 4, // pktBW 160 supported
	C_LTX_DYSMPS_NBIT	= 5, // client is in dynamic SMPS
	C_LTX_UL2x996_NBIT	= 6, // UL 2x996 RU capability
	C_LTX_SPP_AMSDU_EN_NBIT	= 7, // SPP AMSDU support
	C_LTX_CQICAP_NBIT	= 8, // CQI Cap
	// value only when bficonfig0.mmu is set
	C_LTX_MCIDX_NBIT	= 9, // MU client index
	C_LTX_MCIDX_LB		= 13, // last bit
	C_LTX_TBFB_RTLMT_NBIT	= 14  // 11BE only: TB Sounding feedback Rate Limit
} eLnkBfiCfg1BitsDefinitions;
#define C_LTX_MCIDX_BMSK	0x3e00

/* C_LTX_BFRSTAT0_POS */
typedef enum
{
	C_LTX_MCLNC_NBIT	= 0,  // last Nc from mimoctl
	C_LTX_MCLNC_LB		= 2,  // last bit
	C_LTX_BFRNG_NBIT	= 3,  // Ng16 report
	// below 4 bits for corerev < 133 only
	C_LTX_BFRLBW_NBIT	= 8,  // last_bw. Init'd and maintained by ucode.
	C_LTX_BFRLBW_LB		= 9,  // last bit
	C_LTX_BFRLPBW_NBIT	= 10, // last phy bw
	C_LTX_BFRLPBW_LB	= 11, // last bit

	// below 4 bits for corerev >= 133 only
	C_LTX_BFRLBW_GE133_NBIT	= 6,  // last_bw. Init'd and maintained by ucode.
	C_LTX_BFRLBW_GE133_LB	= 8,  // last bit
	C_LTX_BFRLPBW_GE133_NBIT = 9, // last phy bw
	C_LTX_BFRLPBW_GE133_LB	= 11, // last bit

	C_LTX_FBTY_NBIT		= 12, // Feedback type in last ndpa
	C_LTX_FBTY_LB		= 13, // last bit
	C_LTX_BFRSTY_NBIT	= 14, // last sounding type completed
	C_LTX_BFRSTY_LB		= 15  // last bit
} eLtxBfiStat0BitsDefinitions;

/* C_LTX_BFRSTAT1_POS */
typedef enum
{
	C_LTX_TXMCS_NBIT	= 0,   // last mcs in use
	C_LTX_TXMCS_LB		= 3,   // last bit
	C_LTX_TXNSS_NBIT	= 4,   // last nss in use
	C_LTX_TXNSS_LB		= 5,   // last bit
	// keep CM and SB together
	C_LTX_BFRCMASK_NBIT	= 8,   // Ucode stores BFM coremask
	C_LTX_BFRCMASK_LB	= 11,  // last bit
	C_LTX_BFRSB_NBIT	= 12,  // Subband, maintained in phyreg bfrconfig0
	C_LTX_BFRSB_LB		= 14,  // last bit
	C_LTX_BFRSB_GE133_LB	= 15   // last bit
} eLtxBfiStat1BitsDefinitions;

/* C_LTX_TXV_POS */
typedef enum
{
	C_LTX_TXV_IDX_NBIT	= 0,  // txv index, 0-63
	C_LTX_TXV_IDX_LB	= 6,  // 7 bits
	C_LTX_TXV_RDY_NBIT	= 7,  // map to txephyct.bfm
	C_LTX_SURPT_RDY_NBIT	= 7,  // su report valid
	C_LTX_MURPT_RDY_NBIT	= 8,  // mu report valid
	C_LTX_CQI_RDY_NBIT	= 9,  // cqi report ready
	C_LTX_RSVD10		= 10,
	C_LTX_RSVD11		= 11,
	// RPTOVRD_WAR
	C_LTX_RPT_OVRD_NBIT	= 10, // report override needed
	C_LTX_RPT_IDX_VLD_NBIT	= 11, // report slot idx in BFI2RPTI blk
	// gap
	C_LTX_NDPA_TXCNT_NBIT	= 12, // NDPA txcnt.
	C_LTX_NDPA_TXCNT_LB	= 15  // last bit
} eLtxTxvBitsDefinitions;
#define C_LTX_TXVIDX_INVLD	0x7f

#define D11_REV128_PHYCTL1_BW_SHIFT		0	/* bw */
#define D11_REV128_PHYCTL1_BW_MASK		0x0003
#define D11_REV128_PHYCTL1_POSB_SHIFT		5	/* partial ofdma subband */
#define D11_REV128_PHYCTL1_POSB_MASK		0x1FE0

/** Per rate info in RateMem entry for RateMem table (new in corerev 128) */
typedef struct d11ratemem_rev128_rate d11ratemem_rev128_rate_t;
BWL_PRE_PACKED_STRUCT struct d11ratemem_rev128_rate {
	uint16      RateCtl;
	uint8       plcp[D11_PHY_HDR_LEN];              /* 6 bytes */
	 /* txphyctl word offsets {0, 1, 2, 6, 7} */
	uint16      TxPhyCtl[D11_REV128_RATEENTRY_TXPHYCTL_WORDS];
	uint16      DtpcPwr;                                /* Probing txpwr for DTPC */
	uint8       txpwr_bw[D11_REV128_RATEENTRY_NUM_BWS]; /* indexed by enum d11_rev128_bw_enum */
	/* 1 word for txmode for each of 3 bw, 2x3 sets of txpwr for each fallback bw. Unused */
	uint16      FbwPwr[D11_REV128_RATEENTRY_FBWPWR_WORDS];
} BWL_POST_PACKED_STRUCT;

#define D11_REV133_USIG_OFLOW	2
#define D11_REV133_RATEENTRY_FBWPWR_WORDS 2

typedef struct d11ratemem_rev133_rate d11ratemem_rev133_rate_t;
BWL_PRE_PACKED_STRUCT struct d11ratemem_rev133_rate {
	uint16      RateCtl;
	uint8       plcp[D11_PHY_HDR_LEN + D11_REV133_USIG_OFLOW]; /* 8 bytes */
	 /* txphyctl word offsets {0, 1, 3, 7, 8} */
	uint16      TxPhyCtl[D11_REV128_RATEENTRY_TXPHYCTL_WORDS];
	uint16      DtpcPwr;                                /* Probing txpwr for DTPC */
	uint8       txpwr_bw[D11_REV128_RATEENTRY_NUM_BWS]; /* indexed by enum d11_rev128_bw_enum */
	/* 1 word for txmode for each of 3 bw, 2x3 sets of txpwr for each fallback bw. Unused */
	uint16      FbwPwr[D11_REV133_RATEENTRY_FBWPWR_WORDS];
} BWL_POST_PACKED_STRUCT;

typedef union d11ratemem_rate {
	struct d11ratemem_rev128_rate rev128;
	struct d11ratemem_rev133_rate rev133;
} d11ratemem_rate_t;

/** RateMem entry for RateMem table (new in corerev 128) */
typedef struct d11ratemem_entry d11ratemem_entry_t;
BWL_PRE_PACKED_STRUCT struct d11ratemem_entry {
	uint16                     flags;   /* flags: (probe | epoch | cnt) */
	uint8                      reserved[2];
	/* Rate info for primary and 3 fallback rates */
	d11ratemem_rate_t          rate_info_block[D11_REV128_RATEENTRY_NUM_RATES];
	d11ratemem_rate_t          rate_info_block_tpl; /* Rsrvd for ucode. E.g. MU-mimo/OFDMA. */
	uint32                     freq_offset;         /* 21bit RX freq offset, rev >= 133 only */
	uint32                     lock_tsf;            /* ucode internal use only */
	uint16			   chanspec;
	uint16                     pad;
	/* This structure needs to be 8-byte aligned */
} BWL_POST_PACKED_STRUCT;

/* Ratemem entry for ul ofdma */
typedef struct d11ulmu_rmem d11ulmu_rmem_t;
BWL_PRE_PACKED_STRUCT struct d11ulmu_rmem {
	uint16  mcsbmp[4]; 	/* w[3:0] */
	uint16  rtctl;		/* w[4] */
	uint16  rtsts;		/* w[5] */
	uint16  internal1[34];	/* w[39:6] used by ucode */
	uint16  rssima;		/* w[40] */
	uint16  aggnma;		/* w[41] */
	uint16  mlenma[2];	/* w[43:42] */
	uint16  internal2[14];	/* w[57:44] used by ucode */
} BWL_POST_PACKED_STRUCT;

#define D11_ULORMEM_RTCTL_MCS_MASK		0x000f
#define D11_ULORMEM_RTCTL_MCS_SHIFT		0
#define D11_ULORMEM_RTCTL_NSS_MASK		0x0030 /* 0-based NSS mask; range [0..3] */
#define D11_ULORMEM_RTCTL_NSS_SHIFT		4
#define D11_ULORMEM_RTCTL_SP_MASK		0x0040
#define D11_ULORMEM_RTCTL_SP_SHIFT		6
#define D11_ULORMEM_RTCTL_URTOFF_MASK		0x0400
#define D11_ULORMEM_RTCTL_URTOFF_SHIFT		10
#define D11_ULORMEM_RTCTL_UCMA_MASK		0x0800
#define D11_ULORMEM_RTCTL_UCMA_SHIFT		11
#define D11_ULORMEM_RTCTL_EPOCH_MASK		0x7000
#define D11_ULORMEM_RTCTL_EPOCH_SHIFT		12
#define D11_ULORMEM_RTCTL_INIT_MASK		0x8000
#define D11_ULORMEM_RTCTL_INIT_SHIFT		15
#define D11_ULORMEM_RTCTL_SET_MCS(a, v)	((a) = ((a) & ~D11_ULORMEM_RTCTL_MCS_MASK) | (((v) << \
					D11_ULORMEM_RTCTL_MCS_SHIFT) & D11_ULORMEM_RTCTL_MCS_MASK))
#define D11_ULORMEM_RTCTL_GET_MCS(a)	(((a) & D11_ULORMEM_RTCTL_MCS_MASK) >> \
					D11_ULORMEM_RTCTL_MCS_SHIFT)
#define D11_ULORMEM_RTCTL_SET_NSS(a, v)	((a) = ((a) & ~D11_ULORMEM_RTCTL_NSS_MASK) | (((v) << \
					D11_ULORMEM_RTCTL_NSS_SHIFT) & D11_ULORMEM_RTCTL_NSS_MASK))
#define D11_ULORMEM_RTCTL_GET_NSS(a)	(((a) & D11_ULORMEM_RTCTL_NSS_MASK) >> \
					D11_ULORMEM_RTCTL_NSS_SHIFT)
#define D11_ULORMEM_RTCTL_SET_SP(a, v)	((a) = ((a) & ~D11_ULORMEM_RTCTL_SP_MASK) | (((v) << \
					D11_ULORMEM_RTCTL_SP_SHIFT) & D11_ULORMEM_RTCTL_SP_MASK))
#define D11_ULORMEM_RTCTL_GET_SP(a)	(((a) & D11_ULORMEM_RTCTL_SP_MASK) >> \
					D11_ULORMEM_RTCTL_SP_SHIFT)
#define D11_ULORMEM_RTCTL_SET_URTOFF(a, v)	((a) = ((a) & ~D11_ULORMEM_RTCTL_URTOFF_MASK) | \
					(((v) << D11_ULORMEM_RTCTL_URTOFF_SHIFT)))
#define D11_ULORMEM_RTCTL_GET_URTOFF(a)	(((a) & D11_ULORMEM_RTCTL_URTOFF_MASK) >> \
					D11_ULORMEM_RTCTL_URTOFF_SHIFT)

#define D11_ULORMEM_RTCTL_GET_EPOCH(a)	(((a) & D11_ULORMEM_RTCTL_EPOCH_MASK) >> \
					D11_ULORMEM_RTCTL_EPOCH_SHIFT)
#define D11_ULORMEM_RTCTL_SET_EPOCH(a, v)	((a) = ((a) & ~D11_ULORMEM_RTCTL_EPOCH_MASK) | \
					(((v) << D11_ULORMEM_RTCTL_EPOCH_SHIFT)))
#define D11_ULORMEM_RTCTL_SET_INIT(a, v) ((a) = ((a) & ~D11_ULORMEM_RTCTL_INIT_MASK) | \
					(((v) << D11_ULORMEM_RTCTL_INIT_SHIFT) & \
					D11_ULORMEM_RTCTL_INIT_MASK))

#define D11_ULORMEM_ORT_HE_MASK			0x003f
#define D11_ULORMEM_ORT_HE_SHIFT		0
#define D11_ULORMEM_ORT_MCS_MASK		0x000f
#define D11_ULORMEM_ORT_MCS_SHIFT		0
#define D11_ULORMEM_ORT_NSS_MASK		0x0030 /* 0-based NSS mask; range [0..3] */
#define D11_ULORMEM_ORT_NSS_SHIFT		4
#define D11_ULORMEM_ORT_SP_MASK			0x0040
#define D11_ULORMEM_ORT_SP_SHIFT		6
#define D11_ULORMEM_ORT_LAST_MASK		0x0080
#define D11_ULORMEM_ORT_LAST_SHIFT		7
#define D11_ULORMEM_ORT_RUMA_MASK		0xff00
#define D11_ULORMEM_ORT_RUMA_SHIFT		8
#define D11_ULORMEM_ORT_SET_HE(a, v)	((a) = ((a) & ~D11_ULORMEM_ORT_HE_MASK) | (((v) << \
					D11_ULORMEM_ORT_HE_SHIFT) & D11_ULORMEM_ORT_HE_MASK))
#define D11_ULORMEM_ORT_GET_HE(a)	(((a) & D11_ULORMEM_ORT_HE_MASK) >> \
					D11_ULORMEM_ORT_HE_SHIFT)
#define D11_ULORMEM_ORT_SET_MCS(a, v)	((a) = ((a) & ~D11_ULORMEM_ORT_MCS_MASK) | (((v) << \
					D11_ULORMEM_ORT_MCS_SHIFT) & D11_ULORMEM_ORT_MCS_MASK))
#define D11_ULORMEM_ORT_GET_MCS(a)	(((a) & D11_ULORMEM_ORT_MCS_MASK) >> \
					D11_ULORMEM_ORT_MCS_SHIFT)
#define D11_ULORMEM_ORT_SET_NSS(a, v)	((a) = ((a) & ~D11_ULORMEM_ORT_NSS_MASK) | (((v) << \
					D11_ULORMEM_ORT_NSS_SHIFT) & D11_ULORMEM_ORT_NSS_MASK))
#define D11_ULORMEM_ORT_GET_NSS(a)	(((a) & D11_ULORMEM_ORT_NSS_MASK) >> \
					D11_ULORMEM_ORT_NSS_SHIFT)
#define D11_ULORMEM_ORT_SET_SP(a, v)	((a) = ((a) & ~D11_ULORMEM_ORT_SP_MASK) | (((v) << \
					D11_ULORMEM_ORT_SP_SHIFT) & D11_ULORMEM_ORT_SP_MASK))
#define D11_ULORMEM_ORT_GET_SP(a)	(((a) & D11_ULORMEM_ORT_SP_MASK) >> \
					D11_ULORMEM_ORT_SP_SHIFT)
#define D11_ULORMEM_ORT_SET_LAST(a, v)	((a) = ((a) & ~D11_ULORMEM_ORT_LAST_MASK) | (((v) << \
					D11_ULORMEM_ORT_LAST_SHIFT) & D11_ULORMEM_ORT_LAST_MASK))
#define D11_ULORMEM_ORT_GET_LAST(a)	(((a) & D11_ULORMEM_ORT_LAST_MASK) >> \
					D11_ULORMEM_ORT_LAST_SHIFT)
#define D11_ULORMEM_ORT_SET_RUMA(a, v)	((a) = ((a) & ~D11_ULORMEM_ORT_RUMA_MASK) | (((v) << \
					D11_ULORMEM_ORT_RUMA_SHIFT) & D11_ULORMEM_ORT_RUMA_MASK))
#define D11_ULORMEM_ORT_GET_RUMA(a)	(((a) & D11_ULORMEM_ORT_RUMA_MASK) >> \
					D11_ULORMEM_ORT_RUMA_SHIFT)

/* rtflags (rate_flags) format:
 * bits 15:9: free bits
 * bit  8  : rts/cts full BW
 * bit  7  : RATE PROBE flag
 * bits 6:4: RATE_EPOCH maintained by ratesel module
 * bits 3:0: rmem_nupd
 */
#define D11_REV128_RCTS_FULL_BW			0x0100
#define D11_REV128_RATE_PROBE_FLAG		0x0080
#define D11_REV128_RATE_EPOCH_MASK		0x0070
#define D11_REV128_RATE_EPOCH_SHIFT		4
#define D11_REV128_RATE_NUPD_MASK		0x000F
#define D11_REV128_RATE_NUPD_SHIFT		0
#define D11_REV128_RATE_TXS_MASK		\
	(D11_REV128_RATE_NUPD_MASK | D11_REV128_RATE_EPOCH_MASK)
#define D11_REV128_PPETX_MASK			0x00FFFFFF
#define D11_REV128_AMPMINDUR_MASK		0xFF000000
#define D11_REV128_AMPMINDUR_SHIFT		24
#define D11_REV128_PEDEF_MASK			0x1F000000
#define D11_REV128_PEDEF_SHIFT			24
#define D11_REV128_TRIGMACPADDUR_MASK		0x1F000000
#define D11_REV128_TRIGMACPADDUR_SHIFT		24
#define D11_REV128_BSSIDX_MASK			0x1F
#define D11_REV128_LMEM_EPOCH_MASK		0x60
#define D11_REV128_LMEM_EPOCH_SHIFT		5
#define D11_REV128_SECBSS_NBIT			7
#define D11_REV128_COLOR_MASK			0x3F
#define D11_REV128_LMEMVLD_NBIT			7
#define D11_REV128_ACKMCAST			0x4000
#define D11_REV128_STAID_MASK			0x0FFF
#define D11_REV128_STAID_MONITOR_MODE		0x1000
#define D11_REV128_STAID_DEFRAG			0x4000
#define D11_REV128_STAID_ISAP			0x8000
#define D11_REV128_ENCRYPTALGO_MASK		0xF
#define D11_REV128_ENCRYPTALGO_SHIFT		0
#define D11_REV128_KEYIDX_MASK			0x3FF0
#define D11_REV128_KEYIDX_SHIFT			4
#define D11_REV128_MAXRXFACTOR_MASK		0x3F
#define D11_REV128_MAXRXFACTOR_SHIFT		0
#define D11_REV128_AMPDUMPDUALL_MASK		0xFFC0
#define D11_REV128_AMPDUMPDUALL_SHIFT		6
#define D11_REV128_MINRU_MASK			0xF000
#define D11_REV128_MINRU_SHIFT			12

#define D11_REV133_MAXMPDU_MASK			0x0FFF
#define D11_REV133_MAXMPDU_SHIFT		0
#define D11_REV133_BAWIN_MASK			0xF000
#define D11_REV133_BAWIN_SHIFT			12
#define D11_REV133_AMPMINDUR_MASK		0x03FF
#define D11_REV133_AMPMINDUR_SHIFT		0
#define D11_REV133_HDRDUR_MASK			0xFC00
#define D11_REV133_HDRDUR_SHIFT			10

#define D11_REV133_OMI_RX_NSS_MASK			0x000F
#define D11_REV133_OMI_RX_NSS_SHIFT			0
/* gap (bit 4) */
#define D11_REV133_OMI_UL_MU_DISABLE_MASK		0x0020
#define D11_REV133_OMI_UL_MU_DISABLE_SHIFT		5
#define D11_REV133_OMI_CHANNEL_WIDTH_MASK		0x01C0
#define D11_REV133_OMI_CHANNEL_WIDTH_SHIFT		6
#define D11_REV133_OMI_ER_SU_DISABLE_MASK		0x0200
#define D11_REV133_OMI_ER_SU_DISABLE_SHIFT		9
#define D11_REV133_OMI_DL_MUMIMO_RESOUND_MASK		0x0400
#define D11_REV133_OMI_DL_MUMIMO_RESOUND_SHIFT		10
#define D11_REV133_OMI_UL_MU_DATA_DISABLE_MASK		0x0800
#define D11_REV133_OMI_UL_MU_DATA_DISABLE_SHIFT		11
#define D11_REV133_OMI_TX_NSTS_MASK			0xF000
#define D11_REV133_OMI_TX_NSTS_SHIFT			12

#define D11_REV133_MISC_CAP_DLQ1024_NBIT	0 // DL supports 1024QAM for < 242 tones
#define D11_REV133_MISC_CAP_ULQ1024_NBIT	1 // UL supports 1024QAM for < 242 tones
#define D11_REV133_MISC_CAP_LDPC_NBIT		2 // Link layer ldpc cap indicator
#define D11_REV133_MISC_CAP_BSR_NBIT		3 // BSR capable indicator
#define D11_REV133_MISC_CAP_NLTF8_NBIT		4 // NLTF8 capable indicator

#define D11_REV133_MLO_SET_ALL_DL_TID			0X00FFu
#define D11_REV133_MLO_DL_TID_MASK			0X00FFu
#define D11_REV133_MLO_GET_DL_TID_BITMAP(mlo)		(mlo & D11_REV133_MLO_DL_TID_MASK)
#define D11_REV133_MLO_MODE_SHIFT			8
#define D11_REV133_MLO_MODE_MASK			0x0700
#define D11_REV133_MLO_ENABLE_SHIFT			11
#define D11_REV133_MLO_ENABLE_MASK			0x0800
#define D11_REV133_MLO_ENABLE				(0X01 << D11_REV133_MLO_ENABLE_SHIFT)
#define D11_REV133_MLO_RXFIFO_SHIFT			10
#define D11_REV133_MLO_RXFIFO				(0X01 << D11_REV133_MLO_RXFIFO_SHIFT)
#define D11_REV133_ENABLE_MLO_TID_BIT(mlo, tid)		((mlo & D11_REV133_MLO_TID_MASK) \
								| (0x01 << tid))
#define D11_REV133_MLO_MODE_SHIFT                       8
#define D11_REV133_MLO_MODE_NSTR                        (0X02 << D11_REV133_MLO_MODE_SHIFT)
#define D11_REV133_MLO_MODE_EMLSR                       (0X01 << D11_REV133_MLO_MODE_SHIFT)

#define D11_REV133_MLO_NSTR_BITMAP_SHIFT		 12
#define D11_REV133_MLO_NSTR_BITMAP(nstr_bitmap)	 (nstr_bitmap << D11_REV133_MLO_NSTR_BITMAP_SHIFT)
#define D11_REV133_MLO_EML_BITMAP_SHIFT		 12
#define D11_REV133_MLO_EML_BITMAP(eml_bitmap)	 (eml_bitmap << D11_REV133_MLO_EML_BITMAP_SHIFT)

#define D11_REV133_MLO_EML_PAD_DLY_SHIFT		 12
#define D11_REV133_MLO_EML_PAD_DLY(eml_cap)	 (eml_cap << D11_REV133_MLO_EML_PAD_DLY_SHIFT)

#define D11_REV133_MLO1_SET_ALL_UL_TID			0X00FFu
#define D11_REV133_MLO1_UL_TID_MASK			0X00FFu
#define D11_REV133_MLO1_GET_UL_TID_BITMAP(mlo1)		(mlo1 & D11_REV133_MLO1_UL_TID_MASK)
#define D11_REV133_OMI_STAT_PM                       (0X0001 << 4)

#define D11_REV133_MLO2_MAX_LINKBW_SHIFT	0
#define D11_REV133_MLO2_MAX_LINKBW_MASK		0x7
#define D11_REV133_MLO2_MAX_LINKBW(bit)		((bit << D11_REV133_MLO2_MAX_LINKBW_SHIFT) & \
							D11_REV133_MLO2_MAX_LINKBW_MASK)

#define D11_REV133_MLO2_EMLSR_TYPE_SHIFT		3
#define D11_REV133_MLO2_EMLSR_TYPE_MASK		0x18
#define D11_REV133_MLO2_EMLSR_TYPE(bit)		((bit << D11_REV133_MLO2_EMLSR_TYPE_SHIFT) & \
							D11_REV133_MLO2_EMLSR_TYPE_MASK)

#define D11_REV133_MLO2_EML_TRN_DLY_SHIFT		5
#define D11_REV133_MLO2_EML_TRN_DLY_MASK	0xE0
#define D11_REV133_MLO2_EML_TRN_DLY(bit)	((bit << D11_REV133_MLO2_EML_TRN_DLY_SHIFT) & \
							D11_REV133_MLO2_EML_TRN_DLY_MASK)

// Trigger frame fields
#define TRIG_AID_MASK			0xfff
#define TRIG_RU0_MASK			0xf000
#define TRIG_RU0_SHIFT			13
#define TRIG_RU1_MASK			0xf
#define TRIG_RU1_SHIFT			3
#define TRIG_MCS_MASK			0x1e0
#define TRIG_MCS_SHIFT			5
#define TRIG_NSTS_SHIFT			13

/* A wrapper structure for all versions of TxD/d11txh structures */
typedef union d11txhdr {
	d11txh_rev128_t rev128;
} d11txhdr_t;

/*
 * ================================================================================================
 * SECTION: Tx Status Data types - See Twiki/Confluence [TxStatus]
 *
 * MAC handoff TxStatus as packages and one TxStatus is made of multiple packages.
 * Package size and packages per Status are dependent on corerev.
 * - Corerev >= 130	: 80Byte TxStatus transferred in one 80byte package.
 * - Corerev >= 129	: 32Byte TxStatus transferred in two 16byte packages.
 *
 * Mode of TxStatus transfer from MAC memory to sysmem is dependent on corerev.
 * - Corerev >= 130	: TxStatus is transferred to a circular ring using M2M DMA Ch#3 (STS_XFER)
 * - Corerev >= 129     : TxStatus is transferred to a circular ring using HWA4A.
 *
 * TxStatus either read using D11MAC regs or DMAed will be typecast to generic Tx Status
 * (d11txsts_t) and sentup for processing.
 * ================================================================================================
 */

/**
 * Generic TxStatus structure for software use. This is independent of hardware
 * structure for a particular core. Hardware structure (DMAed or Read from MAC registers)
 * should be cast to this structure before being sent for the sofware consumption.
 *
 * Length is defined to max of all corerevs.
 * Based on corerev, WLAN has to access the elements within its limit.
 * - Corerev >= 130	: 80Byte TxStatus (S1 to S20)
 * - Corerev >= 129	: 32Byte TxStatus (S1 to S8)
 */
typedef struct d11txsts_sw {
	uint32	s1;
	uint32	s2;
	uint32	s3;
	uint32	s4;
	uint32	s5;
	uint32	s6;
	uint32	s7;
	uint32	s8;
	uint32	s9;
	uint32	s10;
	uint32	s11;
	uint32	s12;
	uint32	s13;
	uint32	s14;
	uint32	s15;
	uint32	s16;
	uint32	s17;
	uint32	s18;
	uint32	s19;
	uint32	s20;
} d11txsts_sw_t;

/* ------------- TxStatus definitions for corerev >= 129; 2x16Byte Packages ------------------ */

/** 16Byte TxStatus Package */
typedef struct d11txsts_pkg16 {
	uint32 word[4];
} d11txsts_pkg16_t;

#define D11TXSTS_GE129_PKGS			(2)
/** TxStatus 32 bytes (2x16) for D11 rev >= 129 */
typedef struct d11txsts_ge129 {
	d11txsts_pkg16_t	pkg16[D11TXSTS_GE129_PKGS];
} d11txsts_ge129_t;

/* ------------- TxStatus definitions for corerev >= 129; HEPHY --------------------- */
/* S1 */
#define D11TXSTS_GE129_FIRST_MASK		0x00000002
#define D11TXSTS_GE129_INTERMEDIATE_MASK	0x00000004
#define D11TXSTS_GE129_PMINDCTD_MASK		0x00000008
#define D11TXSTS_GE129_SUPPR_IND_MASK		0x000000F0
#define D11TXSTS_GE129_SUPPR_IND_SHIFT		4
#define D11TXSTS_GE129_NCONS_MASK		0x00007F00
#define D11TXSTS_GE129_NCONS_SHIFT		8
#define D11TXSTS_GE129_ACK_RCV_MASK		0x00008000
#define D11TXSTS_GE129_ACK_RCV_SHIFT		15

#define D11TXSTS_GE129_INTERMEDIATE(txsts)	((txsts)->sw.s1 & D11TXSTS_GE129_INTERMEDIATE_MASK)
#define D11TXSTS_GE129_PMINDCTD(txsts)		((txsts)->sw.s1 & D11TXSTS_GE129_PMINDCTD_MASK)
#define D11TXSTS_GE129_SUPPR_IND(txsts)		(((txsts)->sw.s1 & D11TXSTS_GE129_SUPPR_IND_MASK)  \
						>> D11TXSTS_GE129_SUPPR_IND_SHIFT)
#define D11TXSTS_GE129_NCONS(txsts)		(((txsts)->sw.s1 & D11TXSTS_GE129_NCONS_MASK) >>   \
						D11TXSTS_GE129_NCONS_SHIFT)
#define D11TXSTS_GE129_ACK_RCV(txsts)		(((txsts)->sw.s1 & D11TXSTS_GE129_ACK_RCV_MASK) >> \
						D11TXSTS_GE129_ACK_RCV_SHIFT)

/* S2 */
#define D11TXSTS_GE129_SEQ_MASK			0x0000FFFF
#define D11TXSTS_GE129_SEQ_SHIFT		0

#define D11TXSTS_GE129_SEQ(txsts)		(((txsts)->sw.s2 & D11TXSTS_GE129_SEQ_MASK) >>     \
						D11TXSTS_GE129_SEQ_SHIFT)

/* S3 */
/* tx status bytes 8-16 */
#define D11TXSTS_GE129_TXCNT_MASK		0x000000FF
#define D11TXSTS_GE129_TXCNT_SHIFT	0
#define D11TXSTS_GE129_ACKCNT_MASK	0x0000FF00
#define D11TXSTS_GE129_ACKCNT_SHIFT	8

/* S4 */

/* MPDU TxCount */
#define D11TXSTS_GE129_TXCNT(txsts)	(((txsts)->sw.s3 & D11TXSTS_GE129_TXCNT_MASK)\
						>> D11TXSTS_GE129_TXCNT_SHIFT)

/* MPDU Ack Count */
#define D11TXSTS_GE129_ACKCNT(txsts)	\
	(((txsts)->sw.s3 & D11TXSTS_GE129_ACKCNT_MASK) \
	 >> D11TXSTS_GE129_ACKCNT_SHIFT)

/* If using fix rate, retrying 64 mpdus >= 4 times can overflow 8-bit cnt.
 * So ucode treats fixedrate specially unless it is MUTX.
 */
#define D11TXSTS_GE129_FIXRATE_SU_TXCNT(txsts)	((txsts)->sw.s3 & 0x0000FFFF)
#define D11TXSTS_GE129_FIXRATE_SU_ACKCNT(txsts)	(((txsts)->sw.s3 & 0xFFFF0000) >> 16)

/* S5 */
/* chip rev 129 pkg 2 fields */
#define D11TXSTS_GE129_IMPBF_MASK		0x0000000C	/* implicit bf applied */
#define D11TXSTS_GE129_IMPBF_BAD_MASK		0x00000010	/* ack frame has no bfm */
#define D11TXSTS_GE129_IMPBF_LOW_MASK		0x00000020	/* ack received with low rssi */
#define D11TXSTS_GE129_TXBF_MASK		0x00000040	/* Beamformed pkt TXed */
#define D11TXSTS_GE129_RTS_TX_CNT_MASK		0x00FF0000
#define D11TXSTS_GE129_RTS_TX_CNT_SHIFT		16
#define D11TXSTS_GE129_CTS_RX_CNT_MASK		0xFF000000
#define D11TXSTS_GE129_CTS_RX_CNT_SHIFT		24

#define D11TXSTS_GE129_IMPBF(txsts)		((txsts)->sw.s5 & D11TXSTS_GE129_IMPBF_MASK)
#define D11TXSTS_GE129_IMPBF_BAD(txsts)		((txsts)->sw.s5 & D11TXSTS_GE129_IMPBF_BAD_MASK)
#define D11TXSTS_GE129_IMPBF_LOW(txsts)		((txsts)->sw.s5 & D11TXSTS_GE129_IMPBF_LOW_MASK)
#define D11TXSTS_GE129_TXBF(txsts)		((txsts)->sw.s5 & D11TXSTS_GE129_TXBF_MASK)
#define	D11TXSTS_GE129_RTS_TX_CNT(txsts)	(((txsts)->sw.s5 & D11TXSTS_GE129_RTS_TX_CNT_MASK) \
						>> D11TXSTS_GE129_RTS_TX_CNT_SHIFT)
#define	D11TXSTS_GE129_CTS_RX_CNT(txsts)	(((txsts)->sw.s5 & D11TXSTS_GE129_CTS_RX_CNT_MASK) \
						>> D11TXSTS_GE129_CTS_RX_CNT_SHIFT)

/* S8 */
#define D11TXSTS_GE129_MEDIUM_DELAY_MASK	0x0000FFFF
#define D11TXSTS_GE129_MEDIUM_DELAY(txsts)	((txsts)->sw.s5 & D11TXSTS_GE129_MEDIUM_DELAY_MASK)

/* ------------- TxStatus definitions for MU --------------------- */
/* MU supported.
 * There is no change in TxStatus bytes and packages (2x16) but some fields are repurposed
 * to include MU info
 */

/* S5 */
#define D11TXSTS_GE129_MUTX_MASK		0x00000080

#define	D11TXSTS_GE129_MUTX(txsts)		((txsts)->sw.s5 & D11TXSTS_GE129_MUTX_MASK)

/* Package2.MACStatus (S5) indicates Tx Status type (SU/MU).
 * For MU TxStatus type, S3 & S4 contains MU info.
 */
/* S3 (MU0) */
/* MU group info txstatus field (s3 b[31:16]) */
#define D11TXSTS_GE129_MU_GID_MASK		0x003F0000
#define D11TXSTS_GE129_MU_GID_SHIFT		16

#define D11TXSTS_GE129_MU_BW_MASK		0x00C00000
#define D11TXSTS_GE129_MU_BW_SHIFT		22
#define D11TXSTS_GE129_MU_TXPWR_MASK		0x7F000000
#define D11TXSTS_GE129_MU_TXPWR_SHIFT		24

#define D11TXSTS_GE133_MU_BW_MASK		0x01C00000
#define D11TXSTS_GE133_MU_BW_SHIFT		22
#define D11TXSTS_GE133_MU_TXPWR_MASK		0x7E000000
#define D11TXSTS_GE133_MU_TXPWR_SHIFT		25

#define D11TXSTS_GE129_MU_SGI_MASK		0x80000080
#define D11TXSTS_GE129_MU_SGI_SHIFT		31

#define D11TXSTS_GE129_MU_NUSR_MASK		0x07000000
#define D11TXSTS_GE129_MU_NUSR_SHIFT		24
#define D11TXSTS_GE129_MU_NGRP_MASK		0x38000000
#define D11TXSTS_GE129_MU_NGRP_SHIFT		27
#define D11TXSTS_GE129_MU_EPOCH_MASK		0x40000000
#define D11TXSTS_GE129_MU_EPOCH_SHIFT		30

/* S4 (MU1) */
/* MU user info0 txstatus field (s4 b[15:0]) */
#define D11TXSTS_GE129_MU_MCS_MASK		0x0000000F
#define D11TXSTS_GE129_MU_MCS_SHIFT		0
#define D11TXSTS_GE129_MU_NSS_MASK		0x00000070
#define D11TXSTS_GE129_MU_NSS_SHIFT		4
#define D11TXSTS_GE129_MU_NSSMCS_MASK		0x0000007F
#define D11TXSTS_GE129_MU_NSSMCS_SHIFT		0
#define D11TXSTS_GE129_MU_GRPSEQ_MASK		0x0000FF00
#define D11TXSTS_GE129_MU_GRPSEQ_SHIFT		8
#define D11TXSTS_GE129_MU_GRPSEQ_LO_MASK	0x00000F00 /* least significant 4 bits of GRPSEQ */
#define D11TXSTS_GE129_MU_GRPSEQ_LO_SHIFT	8
#define D11TXSTS_GE129_MU_GRPSEQ_HI_MASK	0x0000F000 /* most significant 4 bits of GRPSEQ */
#define D11TXSTS_GE129_MU_GRPSEQ_HI_SHIFT	13

/* MU user info0 txstatus field (s4 b[15:0]) for MU boost */
#define D11TXSTS_GE129_MU_NGCNT_MASK		0x00000380
#define D11TXSTS_GE129_MU_NGCNT_SHIFT		7
#define D11TXSTS_GE129_MU_TOTMCS_MASK		0x0000FC00
#define D11TXSTS_GE129_MU_TOTMCS_SHIFT		10
#define D11TXSTS_GE129_MU_TOTNSS_MASK		0xF0000000
#define D11TXSTS_GE129_MU_TOTNSS_SHIFT		28

/* MU user info1 txstatus field (s4 b[31:16]) */
#define D11TXSTS_GE129_MU_GBMP_MASK		0x000F0000
#define D11TXSTS_GE129_MU_GBMP_SHIFT		16
#define D11TXSTS_GE129_MU_GPOS_MASK		0x00300000
#define D11TXSTS_GE129_MU_GPOS_SHIFT		20
#define D11TXSTS_GE129_MU_TXCNT_MASK		0x0FC00000
#define D11TXSTS_GE129_MU_TXCNT_SHIFT		22

/* ------------- TxStatus definitions for HE (OFDMA) --------------------- */
/* HE (OFDMA) supported.
 * There is no change in TxStatus bytes and packages (2x16) but some fields are repurposed
 * to include HE info
 */

/* M2SQ (MMU -> SU) Reason */
typedef enum {
	C_M2SQ_REASON_NONE	= 0,
	C_M2SQ_NOT_IN_ANYGRP	= 1,
	C_M2SQ_RETRY_LMT_RCHD	= 2,
	C_M2SQ_SOUNDNG_FAIL	= 3,
	C_M2SQ_TXDUR_LTTHRSH	= 4,
	C_M2SQ_REASON_MAX	= 5,

	/* M2SQ reason 4~6 are available for future use */

	/* ucode will return 7 if sounding failure with epoch 1,
	 * and driver still increments the counter of C_M2SQ_SOUNDNG_FAIL
	 */
	C_M2SQ_SOUNDNG_FAILEP1	= 7
} eM2SqReasonCode_t;
#define C_M2SQ_REASON_MAX_ENTRIES 8

#define C_M2SQ_SNDFAIL_BMP	((1 << C_M2SQ_SOUNDNG_FAIL) | (1 << C_M2SQ_SOUNDNG_FAILEP1))

/* S2 */
#define	D11TXSTS_GE129_PHYTX_MASK		0x7FFF0000
#define	D11TXSTS_GE129_PHYTX_SHIFT		16
#define	D11TXSTS_GE129_PHYTX_FLAG_MASK		0x80000000
#define	D11TXSTS_GE129_PHYTX_FLAG_SHIFT		31
#define D11TXSTS_GE129_TXDUR_MASK		0x7FFF0000
#define D11TXSTS_GE129_TXDUR_SHIFT		16

#define D11TXSTS_GE129_PHYTX_FLAG(txsts)	(((txsts)->sw.s2 & D11TXSTS_GE129_PHYTX_FLAG_MASK) \
						>> D11TXSTS_GE129_PHYTX_FLAG_SHIFT)
#define D11TXSTS_GE129_PHYTX_VAL(txsts)		(((txsts)->sw.s2 & D11TXSTS_GE129_PHYTX_MASK)      \
						>> D11TXSTS_GE129_PHYTX_SHIFT)
#define D11TXSTS_GE129_PHYTX(txsts)		(D11TXSTS_GE129_PHYTX_FLAG(txsts) ?                \
						D11TXSTS_GE129_PHYTX_VAL(txsts) : 0)

/* TxDur converted to us (Register value is in the unit of 2us) */
#define	D11TXSTS_GE129_TXDUR_VAL(txsts)		((((txsts)->sw.s2 & D11TXSTS_GE129_TXDUR_MASK) >>  \
						D11TXSTS_GE129_TXDUR_SHIFT) << 1)
#define D11TXSTS_GE129_TXDUR(txsts)		(D11TXSTS_GE129_PHYTX_FLAG(txsts) ?                \
						0 : D11TXSTS_GE129_TXDUR_VAL(txsts))

/* S5: Package 2 - Indicate Status Type */
#define D11TXSTS_GE129_TXBF_MASK		0x00000040
#define D11TXSTS_GE129_MUTX_MASK		0x00000080	/* Frame was transmitted as MU
								 * (either VHT or HE). It is VHTMU
								 * if bits 8-9 are not set.
								 */
#define D11TXSTS_GE129_HEMM_MASK		0x00000100	/* Indicates HE MU MIMO was used */
#define D11TXSTS_GE129_HEOM_MASK		0x00000200	/* Indicates HE MU OFDMA was used */
#define	D11TXSTS_GE129_HEMOM_MASK		0x00000300	/* HE MUMIMO or OFMDA */
#define D11TXSTS_GE129_HEMOM_SHIFT		8
#define D11TXSTS_GE129_EPOCH_MASK		0x00000400
#define D11TXSTS_GE129_EPOCH_SHIFT		10
#define D11TXSTS_GE129_M2SQ_MASK		0x00003800	/* Reason for MMU -> SU */
#define D11TXSTS_GE129_M2SQ_SHIFT		11
#define D11TXSTS_GE129_HETB_MASK		0x00004000	/* Frame transmitted as HETB. */
#define D11TXSTS_GE129_HETB_SHIFT		14

/** MOM = MU-DLMIMO or MU-DLOFMDA */
#define D11TXSTS_GE129_HEMOM(txsts)		((enum d11_txs_mutype_e) (\
						 ((txsts)->sw.s5 & D11TXSTS_GE129_HEMOM_MASK) >> \
						  D11TXSTS_GE129_HEMOM_SHIFT))
#define D11TXSTS_GE129_EPOCH(txsts)		(((txsts)->sw.s5 & D11TXSTS_GE129_EPOCH_MASK) >>  \
						D11TXSTS_GE129_EPOCH_SHIFT)
#define D11TXSTS_GE129_M2SQ(txsts)		(((txsts)->sw.s5 & D11TXSTS_GE129_M2SQ_MASK) >>   \
						D11TXSTS_GE129_M2SQ_SHIFT)
#define D11TXSTS_GE129_HETB(txsts)		(((txsts)->sw.s5 & D11TXSTS_GE129_HETB_MASK) >>   \
						D11TXSTS_GE129_HETB_SHIFT)

/* Package2.MACStatus (S5) indicates Tx Status type (BF, MU, MIMO, HE).
 * S3 (MU0) & S4 (MU1) field definitions varies based on TxStatus type.
 */
#define D11TXSTS_GE129_MU0(txsts)		((txsts)->sw.s3)
#define D11TXSTS_GE129_MU1(txsts)		((txsts)->sw.s4)

/* TxStatus Type: HE OFDMA */
/* Package2.MACStatus.MUTX == 1 && Package2.MACStatus.HEMM == 0 && Package2.MACStatus.HEOM == 1) */
/* MU0 */
#define D11TXSTS_GE129_HEOM_NUSRS_MASK		0x001F0000
#define D11TXSTS_GE129_HEOM_NUSRS_SHIFT		16

/* MU1 */
#define D11TXSTS_GE133_EHTOM_RUIDX8_MASK	0x00000080	/**< d[8] of an ruidx */
#define D11TXSTS_GE133_EHTOM_RUIDX8_SHIFT	7
#define D11TXSTS_GE129_HEOM_RUIDX_MASK		0x0000FF00
#define D11TXSTS_GE129_HEOM_RUIDX_SHIFT		8

#define D11TXSTS_GE129_HEOM_RTIDX_MASK		0x30000000
#define D11TXSTS_GE129_HEOM_RTIDX_SHIFT		28
#define D11TXSTS_GE129_HEOM_CPLTF_MASK		0xC0000000
#define D11TXSTS_GE129_HEOM_CPLTF_SHIFT		30

/* TxStatus Type: HETB */
/* Package2.MACStatus.HETB == 1 */
/* MU0 */
#define D11TXSTS_GE129_HETB_PKTBW_MASK		0x00C00000
#define D11TXSTS_GE129_HETB_PKTBW_SHIFT		22
#define D11TXSTS_GE129_HETB_TXPWR_MASK		0xFF000000
#define D11TXSTS_GE129_HETB_TXPWR_SHIFT		24

/* MU1 */
#define D11TXSTS_GE129_HETB_MCS_MASK		0x0000000F
#define D11TXSTS_GE129_HETB_MCS_SHIFT		0
#define D11TXSTS_GE129_HETB_NSS_MASK		0x000000F0
#define D11TXSTS_GE129_HETB_NSS_SHIFT		4
#define D11TXSTS_GE129_HETB_RUIDX_MASK		0x0000FF00
#define D11TXSTS_GE129_HETB_RUIDX_SHIFT		8
#define D11TXSTS_GE129_HETB_TRSSI_MASK		0x007F0000
#define D11TXSTS_GE129_HETB_TRSSI_SHIFT		16
#define D11TXSTS_GE129_HETB_CPLTF_MASK		0xC0000000
#define D11TXSTS_GE129_HETB_CPLTF_SHIFT		30

/* S8 */
#define D11TXSTS_GE129_RTFLAGS_MASK		0x007F0000
#define D11TXSTS_GE129_RTFLAGS_SHIFT		16
#define D11TXSTS_GE129_RATEMEM_ID_MASK		0xFF000000
#define D11TXSTS_GE129_RATEMEM_ID_SHIFT		24

#define D11TXSTS_GE129_RTFLAGS(txsts)	(((txsts)->sw.s8 & D11TXSTS_GE129_RTFLAGS_MASK) >> \
						D11TXSTS_GE129_RTFLAGS_SHIFT)
#define D11TXSTS_GE129_RATEMEM_ID(txsts) (((txsts)->sw.s8 & D11TXSTS_GE129_RATEMEM_ID_MASK) >> \
						D11TXSTS_GE129_RATEMEM_ID_SHIFT)

/* ------------- TxStatus definitions for corerev >= 130; 1x80Byte Packages ------------------ */

/** 80Byte TxStatus Package */
typedef struct d11txsts_pkg80 {
	uint32 word[20];
} d11txsts_pkg80_t;

/** TxStatus 80 bytes (1x80) for D11 rev >= 130 */
typedef struct d11txsts_ge130 {
	d11txsts_pkg80_t	pkg80[1];
} d11txsts_ge130_t;

/* S1 */
#define D11TXSTS_GE130_INTERMEDIATE_MASK	0x00000002
#define D11TXSTS_GE130_PMINDCTD_MASK		0x00000004
#define D11TXSTS_GE130_IMPBF_MASK		0x00000018	/* implicit bf applied */
#define D11TXSTS_GE130_IMPBF_BAD_MASK		0x00000020	/* implicit bf applied but acked
								 * frame has no bfm.
								 */
#define D11TXSTS_GE130_IMPBF_LOW_MASK		0x00000040	/* ACK received with low rssi */
#define D11TXSTS_GE130_TXBF_MASK		0x00000080	/* Packet beamformed for tx */
/* Indicate Status Type */
#define D11TXSTS_GE130_MUTX_MASK		0x00000100	/* Frame was transmitted as MU
								 * (VHT/HE/EHT). It is VHTMU if
								 * bits 9-11 are not set.
								 */
#define D11TXSTS_GE130_EHT_MASK			0x00000200	/* Indicates EHT PPDU */
#define D11TXSTS_GE130_EHT_SHIFT		9
#define D11TXSTS_GE130_HEMM_MASK		0x00000400	/* Indicates HE/EHT MU MIMO */
#define D11TXSTS_GE130_HEOM_MASK		0x00000800	/* Indicates HE/EHT MU OFDMA */
#define D11TXSTS_GE130_HEMOM_MASK		0x00000C00	/* HE/EHT MU MIMO or OFDMA */
#define D11TXSTS_GE130_HEMOM_SHIFT		10
#define D11TXSTS_GE130_ACK_RCV_MASK		0x00001000	/* Iff ncons==1, this bit tells
								 * whether the frame has been acked
								 */
#define D11TXSTS_GE130_ACK_RCV_SHIFT		12
#define D11TXSTS_GE130_M2SQ_MASK		0x0000E000	/* Reason for MMU -> SU */
#define D11TXSTS_GE130_M2SQ_SHIFT		13

#define D11TXSTS_GE130_INTERMEDIATE(txsts)	((txsts)->sw.s1 & D11TXSTS_GE130_INTERMEDIATE_MASK)
#define D11TXSTS_GE130_PMINDCTD(txsts)		((txsts)->sw.s1 & D11TXSTS_GE130_PMINDCTD_MASK)
#define D11TXSTS_GE130_IMPBF(txsts)		((txsts)->sw.s1 & D11TXSTS_GE130_IMPBF_MASK)
#define D11TXSTS_GE130_IMPBF_BAD(txsts)		((txsts)->sw.s1 & D11TXSTS_GE130_IMPBF_BAD_MASK)
#define D11TXSTS_GE130_IMPBF_LOW(txsts)		((txsts)->sw.s1 & D11TXSTS_GE130_IMPBF_LOW_MASK)
#define	D11TXSTS_GE130_TXBF(txsts)		((txsts)->sw.s1 & D11TXSTS_GE130_TXBF_MASK)
#define	D11TXSTS_GE130_MUTX(txsts)		((txsts)->sw.s1 & D11TXSTS_GE130_MUTX_MASK)
#define	D11TXSTS_GE130_EHT(txsts)		(((txsts)->sw.s1 & D11TXSTS_GE130_EHT_MASK) >>	\
						D11TXSTS_GE130_EHT_SHIFT)

#define D11TXSTS_MUTYPE_EHT_BIT			(1 << 2)	/** d11_txs_mutype_e */
/** HEMOM: indicates either HE or EHT DL-MUMIMO or DL-OFDMA */
#define D11TXSTS_GE130_HEMOM(txsts) ((enum d11_txs_mutype_e)	\
	((((txsts)->sw.s1 & D11TXSTS_GE130_HEMOM_MASK) >> D11TXSTS_GE130_HEMOM_SHIFT) | \
	 (((txsts)->sw.s1 & D11TXSTS_GE130_EHT_MASK) ? D11TXSTS_MUTYPE_EHT_BIT : 0)))

#define D11TXSTS_GE130_ACK_RCV(txsts)		(((txsts)->sw.s1 & D11TXSTS_GE130_ACK_RCV_MASK) >> \
						D11TXSTS_GE130_ACK_RCV_SHIFT)
#define D11TXSTS_GE130_M2SQ(txsts)		(((txsts)->sw.s1 & D11TXSTS_GE130_M2SQ_MASK) >> \
						D11TXSTS_GE130_M2SQ_SHIFT)

/* S2 */
#define D11TXSTS_GE130_NCONS_MASK		0x00000FFF
#define D11TXSTS_GE130_NCONS_SHIFT		0
#define D11TXSTS_GE130_SUPPR_IND_MASK		0x0000F000
#define D11TXSTS_GE130_SUPPR_IND_SHIFT		12
#define D11TXSTS_GE130_HETB_MASK		0x00010000	/* Frame transmitted as HETB. */
#define D11TXSTS_GE130_HETB_SHIFT		16
#define D11TXSTS_GE130_EPOCH_MASK		0x00020000
#define D11TXSTS_GE130_EPOCH_SHIFT		17
#define D11TXSTS_GE130_NORTSELUPD_MASK		0x20000000
#define D11TXSTS_GE130_NORTSELUPD_SHIFT		29
#define D11TXSTS_GE130_MBURST_MASK		0x40000000
#define D11TXSTS_GE130_MBURST_SHIFT		30

#define	D11TXSTS_GE130_NCONS(txsts)		(((txsts)->sw.s2 & D11TXSTS_GE130_NCONS_MASK)	\
						>> D11TXSTS_GE130_NCONS_SHIFT)
#define D11TXSTS_GE130_SUPPR_IND(txsts)		(((txsts)->sw.s2 & D11TXSTS_GE130_SUPPR_IND_MASK) \
						>> D11TXSTS_GE130_SUPPR_IND_SHIFT)
#define D11TXSTS_GE130_HETB(txsts)		(((txsts)->sw.s2 & D11TXSTS_GE130_HETB_MASK)	\
						>> D11TXSTS_GE130_HETB_SHIFT)
#define D11TXSTS_GE130_EPOCH(txsts)		(((txsts)->sw.s2 & D11TXSTS_GE130_EPOCH_MASK)	\
						>> D11TXSTS_GE130_EPOCH_SHIFT)
#define D11TXSTS_GE130_NORTSELUPD(txsts)	(((txsts)->sw.s2 & \
						D11TXSTS_GE130_NORTSELUPD_MASK) ? TRUE : FALSE)
#define D11TXSTS_GE130_MBURST(txsts)		(((txsts)->sw.s2 & \
						D11TXSTS_GE130_MBURST_MASK) ? TRUE : FALSE)

/* S3 */
#define D11TXSTS_GE130_SEQ_MASK			0x0000FFFF
#define D11TXSTS_GE130_SEQ_SHIFT		0

#define D11TXSTS_GE130_SEQ(txsts)		(((txsts)->sw.s3 & D11TXSTS_GE130_SEQ_MASK) >>	\
						D11TXSTS_GE130_SEQ_SHIFT)

/* S4 */
#define D11TXSTS_GE130_RTS_TX_CNT_MASK		0x000000FF
#define D11TXSTS_GE130_RTS_TX_CNT_SHIFT		0
#define D11TXSTS_GE130_CTS_RX_CNT_MASK		0x0000FF00
#define D11TXSTS_GE130_CTS_RX_CNT_SHIFT		8
#define	D11TXSTS_GE130_PHYTX_MASK		0x7FFF0000
#define	D11TXSTS_GE130_PHYTX_SHIFT		16
#define	D11TXSTS_GE130_PHYTX_FLAG_MASK		0x80000000
#define	D11TXSTS_GE130_PHYTX_FLAG_SHIFT		31
#define D11TXSTS_GE130_TXDUR_MASK		0x7FFF0000
#define D11TXSTS_GE130_TXDUR_SHIFT		16

#define	D11TXSTS_GE130_RTS_TX_CNT(txsts)	(((txsts)->sw.s4 & D11TXSTS_GE130_RTS_TX_CNT_MASK) \
						>> D11TXSTS_GE130_RTS_TX_CNT_SHIFT)
#define	D11TXSTS_GE130_CTS_RX_CNT(txsts)	(((txsts)->sw.s4 & D11TXSTS_GE130_CTS_RX_CNT_MASK) \
						>> D11TXSTS_GE130_CTS_RX_CNT_SHIFT)

#define D11TXSTS_GE130_PHYTX_FLAG(txsts)	(((txsts)->sw.s4 & D11TXSTS_GE130_PHYTX_FLAG_MASK) \
						>> D11TXSTS_GE130_PHYTX_FLAG_SHIFT)
#define D11TXSTS_GE130_PHYTX_VAL(txsts)		(((txsts)->sw.s4 & D11TXSTS_GE130_PHYTX_MASK)	\
						>> D11TXSTS_GE130_PHYTX_SHIFT)
#define D11TXSTS_GE130_PHYTX(txsts)		(D11TXSTS_GE130_PHYTX_FLAG(txsts) ? \
						D11TXSTS_GE130_PHYTX_VAL(txsts) : 0)

/* TxDur converted to us (Register value is in the unit of 2us) */
#define	D11TXSTS_GE130_TXDUR_VAL(txsts)		((((txsts)->sw.s4 & D11TXSTS_GE130_TXDUR_MASK) \
						>> D11TXSTS_GE130_TXDUR_SHIFT) << 1)
#define D11TXSTS_GE130_TXDUR(txsts)		(D11TXSTS_GE130_PHYTX_FLAG(txsts) ? \
						0 : D11TXSTS_GE130_TXDUR_VAL(txsts))

/* S5 */
#define D11TXSTS_GE130_TXCNT_MASK		0x0000FFFF
#define D11TXSTS_GE130_TXCNT_SHIFT	0

/* S6 */

/* MPDU TxCount */
#define D11TXSTS_GE130_TXCNT(txsts)	(((txsts)->sw.s5 & D11TXSTS_GE130_TXCNT_MASK)\
						>> D11TXSTS_GE130_TXCNT_SHIFT)

/* S7 */
#define D11TXSTS_GE130_ACKCNT_MASK		0x0000FFFF
#define D11TXSTS_GE130_ACKCNT_SHIFT		0
#define D11TXSTS_GE130_SCHED_DELAY_MASK		0xFFFF0000U
#define D11TXSTS_GE130_SCHED_DELAY_SHIFT	16

/* MPDU Ack Count */
#define D11TXSTS_GE130_ACKCNT(txsts)	\
	(((txsts)->sw.s7 & D11TXSTS_GE130_ACKCNT_MASK) >> D11TXSTS_GE130_ACKCNT_SHIFT)
/* scheduler delay in units of 8us */
#define D11TXSTS_GE130_SCHED_DELAY(rev, txsts)	\
	(((txsts)->sw.s7 & D11TXSTS_GE130_SCHED_DELAY_MASK) >> D11TXSTS_GE130_SCHED_DELAY_SHIFT)

/* S8 */
#define D11TXSTS_GE130_QUEUING_DELAY_MASK		0x0000FFFF
#define D11TXSTS_GE130_QUEUING_DELAY_SHIFT		0
#define D11TXSTS_GE130_MEDACC_DELAY_MASK		0xFFFF0000U
#define D11TXSTS_GE130_MEDACC_DELAY_SHIFT		16

/* medium access delay in units of 8us */
#define D11TXSTS_GE130_MEDACC_DELAY(rev, txsts)	\
	(((txsts)->sw.s8 & D11TXSTS_GE130_MEDACC_DELAY_MASK) >> D11TXSTS_GE130_MEDACC_DELAY_SHIFT)

/* queuing delay in units of 8us */
#define D11TXSTS_GE130_QUEUING_DELAY(rev, txsts)	\
	(((txsts)->sw.s8 & D11TXSTS_GE130_QUEUING_DELAY_MASK) >> D11TXSTS_GE130_QUEUING_DELAY_SHIFT)

/* S9 */
#define D11TXSTS_GE130_RTFLAGS_MASK		0x0000007F
#define D11TXSTS_GE130_RTFLAGS_SHIFT		0
#define D11TXSTS_GE130_RATEMEM_ID_MASK		0x0000FF00
#define D11TXSTS_GE130_RATEMEM_ID_SHIFT		8
#define D11TXSTS_GE132_RATEMEM_ID_MASK		0x0000FF80
#define D11TXSTS_GE132_RATEMEM_ID_SHIFT		7

#define D11TXSTS_GE130_RTFLAGS(txsts)	(((txsts)->sw.s9 & D11TXSTS_GE130_RTFLAGS_MASK) \
						>> D11TXSTS_GE130_RTFLAGS_SHIFT)
#define D11TXSTS_GE130_RATEMEM_ID(txsts) (((txsts)->sw.s9 & D11TXSTS_GE130_RATEMEM_ID_MASK) \
						>> D11TXSTS_GE130_RATEMEM_ID_SHIFT)
#define D11TXSTS_GE132_RATEMEM_ID(txsts) (((txsts)->sw.s9 & D11TXSTS_GE132_RATEMEM_ID_MASK) \
						>> D11TXSTS_GE132_RATEMEM_ID_SHIFT)

/* S11
 * TXS timestamps
 * b15-8: TX_STAT - TX_STRT  unit of 128us
 * b7-0 : TX_STRT - TX_ENQ   unit of 128us
 * PUQID
 * b23-16 : PUQ ID
 */
#define D11TXSTS_GE130_TXSTART2STAT_MASK	0x0000FF00
#define D11TXSTS_GE130_TXSTART2STAT_SHIFT	8
#define D11TXSTS_GE130_TXSTART2STAT(txsts)	\
	(((txsts)->sw.s11 & D11TXSTS_GE130_TXSTART2STAT_MASK) >> D11TXSTS_GE130_TXSTART2STAT_SHIFT)
#define D11TXSTS_GE130_TXENQ2START_MASK		0x000000FF
#define D11TXSTS_GE130_TXENQ2START_SHIFT	0
#define D11TXSTS_GE130_TXENQ2START(txsts)	\
	(((txsts)->sw.s11 & D11TXSTS_GE130_TXENQ2START_MASK) >> D11TXSTS_GE130_TXENQ2START_SHIFT)
#define D11TXSTS_GE130_PUQID_MASK		0x00FF0000
#define D11TXSTS_GE130_PUQID_SHIFT		16
#define D11TXSTS_GE130_PUQID(txsts)	\
	(((txsts)->sw.s11 & D11TXSTS_GE130_PUQID_MASK) >> D11TXSTS_GE130_PUQID_SHIFT)
/* S12 */
#define	D11TXSTS_GE130_AQMTXD_TSTAMP_MASK	0x0000FFFF
#define	D11TXSTS_GE130_AQMTXD_TSTAMP_SHIFT	0
#define	D11TXSTS_GE130_NCONS_TSTAMP_MASK	0xFFFF0000U
#define	D11TXSTS_GE130_NCONS_TSTAMP_SHIFT	16

/* aqm txd timestamp in units of 8us */
#define D11TXSTS_GE130_AQMTXD_TSTAMP(rev, txsts)			\
	(((txsts)->sw.s12 & D11TXSTS_GE130_AQMTXD_TSTAMP_MASK) >>	\
	D11TXSTS_GE130_AQMTXD_TSTAMP_SHIFT)

/* tx status commit time in 8us */
#define D11TXSTS_GE130_NCONS_TSTAMP(rev, txsts)				\
	(((txsts)->sw.s12 & D11TXSTS_GE130_NCONS_TSTAMP_MASK) >>	\
	D11TXSTS_GE130_NCONS_TSTAMP_SHIFT)
/* S1 indicates Tx Status type (BF, MU, MIMO, HE).
 * S5 (MU0) & S5 (MU1) field definitions varies based on TxStatus type.
 */
#define D11TXSTS_GE130_MU0(txsts)		((txsts)->sw.s5)
#define D11TXSTS_GE130_MU1(txsts)		((txsts)->sw.s6)

/* For rev >= 130, bit positions of MUMIMO and OFDMA fields in MU0 and MU1 are same as rev 129.
 * Only the MU0 and MU1 position inside the package varies.
 * So using the rev129 MU, HEOM, HETB macros for rev >= 130 also.
 */
/* <<<<<<<<<    USE THIS SPACE FOR GE130 SPECIFIC MU/HE/EHT MACROS >>>>>>>>> */

/* Macinfo status definition for corerev > 134; 16 byte package */
typedef struct d11_tabsts_pkg16
{
	uint16 valid:1;
	uint16 status:3;
	uint16 unused0:4;
	uint16 reason:4;
	uint16 unused1:4;

	uint16 fid;
	uint16 requested_dur;
	uint16 consumed_dur;
} d11_tabsts_pkg16_t;

typedef struct d11_macinfosts_pkg16 {
	uint32	pkg[4];
} d11_macinfosts_pkg16_t;

typedef union d11_macinfosts {
	d11_macinfosts_pkg16_t pkg[1];
	d11_tabsts_pkg16_t tab_sts;
} d11_macinfosts_t;

#define D11_MACINFOSTS_VALID_MASK		0x00000001
#define D11_MACINFOSTS_TYPE_MASK		0x0000000E
#define D11_MACINFOSTS_TYPE_SHIFT		1
#define D11_MACINFOSTS_USR_UPD_MASK		0x00000010
#define D11_MACINFOSTS_NCONS_MASK		0x0000FF00
#define D11_MACINFOSTS_NCONS_SHIFT		8
#define D11_MACINFOSTS_FRAMEID_MASK		0xFFFF0000
#define D11_MACINFOSTS_FRAMEID_SHIFT		16
#define D11_MACINFOSTS_TABNCONS_MASK		0x000000FF

#define D11_MACINFOSTS_TYPE_CONS	0
#define D11_MACINFOSTS_TYPE_CMPL	1
#define D11_MACINFOSTS_TYPE_INTR	2

/* s1 */
#define	D11_MACINFOSTS_IS_VALID(sts) \
	(((sts)->sw.s1 & D11_MACINFOSTS_VALID_MASK) ? TRUE : FALSE)
#define	D11_MACINFOSTS_TYPE(sts) \
	((sts)->sw.s1 & D11_MACINFOSTS_TYPE_MASK) >> D11_MACINFOSTS_TYPE_SHIFT
#define D11_MACINFOSTS_IS_CONSUME(sts) \
	(D11_MACINFOSTS_TYPE(sts) == D11_MACINFOSTS_TYPE_CONS)
#define	D11_MACINFOSTS_IS_COMPLETE(sts) \
	(D11_MACINFOSTS_TYPE(sts) == D11_MACINFOSTS_TYPE_CMPL)
#define	D11_MACINFOSTS_IS_INTERMEDIATE(sts) \
	(D11_MACINFOSTS_TYPE(sts) == D11_MACINFOSTS_TYPE_INTR)
#define	D11_MACINFOSTS_UTXD_USR_UPD(sts) \
	((sts)->sw.s1 & D11_MACINFOSTS_USR_UPD_MASK)
#define D11_MACINFOSTS_NCONS(sts) \
	(((sts)->sw.s1 & D11_MACINFOSTS_NCONS_MASK) >> D11_MACINFOSTS_NCONS_SHIFT)
#define D11_MACINFOSTS_FRAMEID(sts) \
	(((sts)->sw.s1 & D11_MACINFOSTS_FRAMEID_MASK) >> D11_MACINFOSTS_FRAMEID_SHIFT)
/* s2 */
#define D11_MACINFOSTS_TABNCONS(sts) \
	((sts)->sw.s2 & D11_MACINFOSTS_TABNCONS_MASK)

#define D11_TAB_FID_GET_SEQ(fid)	(fid)
/* -------- TxStatus MLO Ncons definitions for corerev >= 133; 1x64Byte Package -------- */

/**
 * Generic TxStatus MLO Ncons structure for software use. This is independent of hardware
 * structure for a particular core. Hardware structure (DMAed or Read from MAC registers)
 * should be cast to this structure before being sent for the sofware consumption.
 *
 * Length is defined to max of all corerevs.
 * Based on corerev, WLAN has to access the elements within its limit.
 * Corerev >= 133       : 64Byte TxStatus (S1 to S16)
 */

/** 64Byte TxStatus MLO Ncons Package for BA256 */
typedef struct d11txsts_mn_pkg64 {
	uint32 word[16];
} d11txsts_mn_pkg64_t;

/** TxStatus MLO Ncons 64 bytes (1x64) for D11 rev >= 133 */
typedef struct d11txsts_mn_ge133 {
	d11txsts_mn_pkg64_t	pkg64[1];
} d11txsts_mn_ge133_t;

/* A wrapper structure for all versions of TxStatuses MLO Ncons */
typedef union d11txsts_mn {
	d11txsts_mn_ge133_t	ge133;
} d11txsts_mn_t;

/* S1 */
#define D11TXSTS_MN_MACSTATUS_MASK		0x0000FFFF
#define D11TXSTS_MN_VALID_MASK			0x00000001
#define D11TXSTS_MN_ACK_CONS_RDY_MASK		0x00000002
#define D11TXSTS_MN_ACK_CONS_RDY_SHIFT		1
#define D11TXSTS_MN_TXCNT_CONS_RDY_MASK		0x00000004
#define D11TXSTS_MN_TXCNT_CONS_RDY_SHIFT	2
#define D11TXSTS_MN_SUPPR_IND_MASK		0x000000F0
#define D11TXSTS_MN_SUPPR_IND_SHIFT		4
#define D11TXSTS_MN_LINKID_MASK			0x00000300
#define D11TXSTS_MN_LINKID_SHIFT		8
#define D11TXSTS_MN_UNHOOK_STS_MASK		0x00000400
#define D11TXSTS_MN_UNHOOK_STS_SHIFT		10
#define D11TXSTS_MN_CMT_MASK			0x00000800
#define D11TXSTS_MN_CMT_SHIFT			11
#define D11TXSTS_MN_LINKMEM_IDX_MASK		0xFFFF0000
#define D11TXSTS_MN_LINKMEM_IDX_SHIFT		16

/* S2 */
#define D11TXSTS_MN_NCONS_MASK			0x00000FFF
#define D11TXSTS_MN_NCONS_SHIFT			0
#define D11TXSTS_MN_ACKNCONS_MASK		0x00FFF000
#define D11TXSTS_MN_ACKNCONS_SHIFT		12
#define	D11TXSTS_MN_PUQID_MASK			0xFF000000
#define	D11TXSTS_MN_PUQID_SHIFT			24
#define	D11TXSTS_MN_UNHOOK_PUQID_MASK		0x000000FF
#define	D11TXSTS_MN_UNHOOK_PUQID_SHIFT		0

/* S3 */
#define D11TXSTS_MN_FRAMEID_MASK		0x0000FFFF
#define	D11TXSTS_MN_FRAMEID_SHIFT		0
#define D11TXSTS_MN_SEQ_MASK			0xFFFF0000
#define D11TXSTS_MN_SEQ_SHIFT			16

/* S4 */
#define D11TXSTS_MN_TXDUR_MASK			0x00007FFF
#define D11TXSTS_MN_TXDUR_SHIFT			0
#define D11TXSTS_MN_PHYTX_FLAG_MASK		0x00008000
#define D11TXSTS_MN_PHYTX_FLAG_SHIFT		15
#define D11TXSTS_MN_PHYTX_VAL_MASK		0x00007FFF
#define D11TXSTS_MN_PHYTX_VAL_SHIFT		0
#define	D11TXSTS_MN_PHYTX_MASK			0x0000FFFF
#define	D11TXSTS_MN_PHYTX_SHIFT			0
#define	D11TXSTS_MN_NCONS_TXS_SEQ_MASK		0xFFFF0000
#define	D11TXSTS_MN_NCONS_TXS_SEQ_SHIFT		16

/* S6 */
#define	D11TXSTS_MN_NCONS_G_TXS_SEQ_MASK	0xFFFF0000
#define	D11TXSTS_MN_NCONS_G_TXS_SEQ_SHIFT	16

/* S7 */
#define	D11TXSTS_MN_NCONS_TSTAMP_MASK		0x0000FFFF
#define	D11TXSTS_MN_NCONS_TSTAMP_SHIFT		0
#define	D11TXSTS_MN_UMAC_ENQUE_MASK		0xFFFF0000
#define	D11TXSTS_MN_UMAC_ENQUE_SHIFT		16

/* S8 */
#define	D11TXSTS_MN_AQMTXD_TSTAMP_MASK		0x0000FFFF
#define	D11TXSTS_MN_AQMTXD_TSTAMP_SHIFT		0
#define	D11TXSTS_MN_FFQADD_TSTAMP_MASK		0xFFFF0000
#define	D11TXSTS_MN_FFQADD_TSTAMP_SHIFT		16

/* S9 ~ S16 ACKBmp BA256 */

#define	D11TXSTS_MN_IS_VALID(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MN_VALID_MASK) ? TRUE : FALSE)
#define	D11TXSTS_MN_MACSTATUS(rev, txsts) \
	((txsts)->sw.s1 & D11TXSTS_MN_MACSTATUS_MASK)
#define	D11TXSTS_MN_IS_ACK_CONS_RDY(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MN_ACK_CONS_RDY_MASK) ? TRUE : FALSE)
#define	D11TXSTS_MN_IS_TXCNT_CONS_RDY(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MN_TXCNT_CONS_RDY_MASK) ? TRUE : FALSE)
#define	D11TXSTS_MN_IS_UNHOOK_STS(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MN_UNHOOK_STS_MASK) ? TRUE : FALSE)
#define D11TXSTS_MN_IS_CMT(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MN_CMT_MASK) ? TRUE : FALSE)
#define D11TXSTS_MN_SUPPR_IND(txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MN_SUPPR_IND_MASK) >> D11TXSTS_MN_SUPPR_IND_SHIFT)
#define D11TXSTS_MN_LINKID(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MN_LINKID_MASK) >> D11TXSTS_MN_LINKID_SHIFT)
#define D11TXSTS_MN_LINKMEM_IDX(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MN_LINKMEM_IDX_MASK) >> D11TXSTS_MN_LINKMEM_IDX_SHIFT)
#define	D11TXSTS_MN_NCONS(rev, txsts) \
	(((txsts)->sw.s2 & D11TXSTS_MN_NCONS_MASK) >> D11TXSTS_MN_NCONS_SHIFT)
#define D11TXSTS_MN_ACKNCONS(rev, txsts) \
	(((txsts)->sw.s2 & D11TXSTS_MN_ACKNCONS_MASK) >> D11TXSTS_MN_ACKNCONS_SHIFT)
#define D11TXSTS_MN_PUQID(txsts) \
	(((txsts)->sw.s2 & D11TXSTS_MN_PUQID_MASK) >> D11TXSTS_MN_PUQID_SHIFT)
#define D11TXSTS_MN_UNHOOK_STS_PUQID(txsts) \
	(((txsts)->sw.s2 & D11TXSTS_MN_UNHOOK_PUQID_MASK) >> D11TXSTS_MN_UNHOOK_PUQID_SHIFT)
#define D11TXSTS_MN_FRAMEID(rev, txsts) \
	(((txsts)->sw.s3 & D11TXSTS_MN_FRAMEID_MASK) >> D11TXSTS_MN_FRAMEID_SHIFT)
#define D11TXSTS_MN_SEQ(txsts) \
	(((txsts)->sw.s3 & D11TXSTS_MN_SEQ_MASK) >> D11TXSTS_MN_SEQ_SHIFT)
#define D11TXSTS_MN_PHYTX_FLAG(txsts) \
	(((txsts)->sw.s4 & D11TXSTS_MN_PHYTX_FLAG_MASK) >> D11TXSTS_MN_PHYTX_FLAG_SHIFT)
#define D11TXSTS_MN_PHYTX_VAL(txsts) \
	(((txsts)->sw.s4 & D11TXSTS_MN_PHYTX_VAL_MASK) >> D11TXSTS_MN_PHYTX_VAL_SHIFT)
#define D11TXSTS_MN_PHYTX_ERR(txsts) \
	(D11TXSTS_MN_PHYTX_FLAG(txsts) ? D11TXSTS_MN_PHYTX_VAL(txsts) : 0)
#define D11TXSTS_MN_TXDUR(rev, txsts) \
	((((txsts)->sw.s4 & D11TXSTS_MN_TXDUR_MASK) >> D11TXSTS_MN_TXDUR_SHIFT) << 1)
#define D11TXSTS_MN_NCONS_TXS_SEQ(rev, txsts) \
	(((txsts)->sw.s4 & D11TXSTS_MN_NCONS_TXS_SEQ_MASK) >> D11TXSTS_MN_NCONS_TXS_SEQ_SHIFT)
#define D11TXSTS_MN_NCONS_G_TXS_SEQ(rev, txsts) \
	(((txsts)->sw.s6 & D11TXSTS_MN_NCONS_G_TXS_SEQ_MASK) >> D11TXSTS_MN_NCONS_G_TXS_SEQ_SHIFT)
#define D11TXSTS_MN_NCONS_TSTAMP(rev, txsts) \
	(((txsts)->sw.s7 & D11TXSTS_MN_NCONS_TSTAMP_MASK) >> D11TXSTS_MN_NCONS_TSTAMP_SHIFT)
#define D11TXSTS_MN_UMAC_ENQUE(rev, txsts) \
	(((txsts)->sw.s7 & D11TXSTS_MN_UMAC_ENQUE_MASK) >> D11TXSTS_MN_UMAC_ENQUE_SHIFT)
#define D11TXSTS_MN_AQMTXD_TSTAMP(rev, txsts) \
	(((txsts)->sw.s8 & D11TXSTS_MN_AQMTXD_TSTAMP_MASK) >> D11TXSTS_MN_AQMTXD_TSTAMP_SHIFT)
#define D11TXSTS_MN_FFQADD_TSTAMP(rev, txsts) \
	(((txsts)->sw.s8 & D11TXSTS_MN_FFQADD_TSTAMP_MASK) >> D11TXSTS_MN_FFQADD_TSTAMP_SHIFT)

/* Bits in txe_mloncontxs_cfg */
#define TXE_MLONCONTXS_CFG_TXS_BLKSIZE_SHIFT      0
#define TXE_MLONCONTXS_CFG_TXS_BLKSIZE_MASK \
	(0Xf << TXE_MLONCONTXS_CFG_TXS_BLKSIZE_SHIFT)
#define TXE_MLONCONTXS_CFG_TXS_HWA_PKT_CNT_SHIFT      4
#define TXE_MLONCONTXS_CFG_TXS_HWA_PKT_CNT_MASK \
	(0X7 << TXE_MLONCONTXS_CFG_TXS_HWA_PKT_CNT_SHIFT)
#define TXE_MLONCONTXS_CFG_TXS_FIFO_DBGEN_SHIFT      7
#define TXE_MLONCONTXS_CFG_TXS_FIFO_DBGEN_MASK \
	(0X1 << TXE_MLONCONTXS_CFG_TXS_FIFO_DBGEN_SHIFT)
#define TXE_MLONCONTXS_CFG_TXS_HWA_REQ_EN_SHIFT      8
#define TXE_MLONCONTXS_CFG_TXS_HWA_REQ_EN_MASK \
	(0X1 << TXE_MLONCONTXS_CFG_TXS_HWA_REQ_EN_SHIFT)
#define TXE_MLONCONTXS_CFG_TXS_FIFO_MODE_SHIFT      14
#define TXE_MLONCONTXS_CFG_TXS_FIFO_MODE_MASK \
	(0X1 << TXE_MLONCONTXS_CFG_TXS_FIFO_MODE_SHIFT)
#define TXE_MLONCONTXS_CFG_TXS_RESET_SHIFT      15
#define TXE_MLONCONTXS_CFG_TXS_RESET_MASK \
	(0X1 << TXE_MLONCONTXS_CFG_TXS_RESET_SHIFT)
/* txe_mloncontxs_cfg txs_blksize (0:16 bytes 1:32 bytes 2:48 bytes 3:64 bytes ....) */
#define MLONCONTXS_BLKSIZE_16		0
#define MLONCONTXS_BLKSIZE_32		1
#define MLONCONTXS_BLKSIZE_48		2
#define MLONCONTXS_BLKSIZE_64		3

/* -------- MLO Ratesel TxStatus definitions for corerev >= 133; 1x32Byte Package -------- */
/**
 * Generic TxStatus MLO Ratesel structure for software use. This is independent of hardware
 * structure for a particular core. Hardware structure (DMAed or Read from MAC registers)
 * should be cast to this structure before being sent for the sofware consumption.
 *
 * Length is defined to max of all corerevs.
 * Based on corerev, WLAN has to access the elements within its limit.
 * Corerev >= 133       : 48 Byte TxStatus (S1 to S12)
 */

/** 48 Byte MLO ratesel Package */
typedef struct d11txsts_mr_pkg48 {
	uint32 word[12];
} d11txsts_mr_pkg48_t;

/** MLO ratesel 48 bytes (1x48) for D11 rev >= 133 */
typedef struct d11txsts_mr_ge133 {
	d11txsts_mr_pkg48_t   pkg48[1];
} d11txsts_mr_ge133_t;

/* A wrapper structure for all versions of MLO Ratesel TxStatuses */
typedef union d11txsts_mr {
	d11txsts_mr_ge133_t   ge133;
} d11txsts_mr_t;

/* S1 */
#define D11TXSTS_MR_MACSTATUS_MASK		0x0000FFFF
#define D11TXSTS_MR_VALID_MASK			0x00000001	/* bit 0 */
#define D11TXSTS_MR_INTERM_MASK			0x00000002	/* bit 1 */

#define D11TXSTS_MR_EPOCH_MASK			0x00000010	/* bit 4 */
#define D11TXSTS_MR_EPOCH_SHIFT			4

#define D11TXSTS_MR_M2SQ_MASK			0x000000E0	/* bit 5 - 7 */
#define D11TXSTS_MR_M2SQ_SHIFT			5

#define D11TXSTS_MR_FIXMCS_MASK			0x00000100	/* bit 8 */
#define D11TXSTS_MR_FIXMCS_SHIFT		8

#define D11TXSTS_MR_TXBF_MASK			0x00000200	/* bit 9 */
#define D11TXSTS_MR_TXBF_SHIFT			9

#define D11TXSTS_MR_MBURST_MASK			0x00000400	/* bit 10 */
#define D11TXSTS_MR_MBURST_SHIFT		10

#define D11TXSTS_MR_NORTSELUPD_MASK		0x800		/* bit 11 */

#define D11TXSTS_MR_SUPR_MASK			0X0000F000	/* bit 12 - 15 */
#define D11TXSTS_MR_SUPR_SHIFT			12

/* S1 */
#define D11TXSTS_MR_RTS_TX_CNT_MASK		0x00FF0000
#define D11TXSTS_MR_RTS_TX_CNT_SHIFT		16
#define D11TXSTS_MR_CTS_RX_CNT_MASK		0xFF000000U
#define D11TXSTS_MR_CTS_RX_CNT_SHIFT		24

/* s2 */
#define D11TXSTS_MR_MPDU_TX_MASK		0x0000FFFF
#define D11TXSTS_MR_MPDU_TX_SHIFT		0
#define D11TXSTS_MR_MPDU_ACKED_MASK		0xFFFF0000U
#define D11TXSTS_MR_MPDU_ACKED_SHIFT		16

/* s3 */
#define D11TXSTS_MR_TIME_LAST_TX		0x0000FFFF
#define D11TXSTS_MR_TIME_LAST_TX_SHIFT		0
#define D11TXSTS_MR_TXS_COMMIT_TIME		0xFFFF0000U
#define D11TXSTS_MR_TXS_COMMIT_TIME_SHIFT	16

/* s4 */
#define D11TXSTS_MR_RATEIDX_MASK		0x00000003
#define D11TXSTS_MR_RATEIDX_SHIFT		0
#define D11TXSTS_MR_IS_AUTORT_MASK		0x00000008
#define D11TXSTS_MR_ISMU_MASK			0x00000010
#define D11TXSTS_MR_MOM_MASK			0x000000C0
#define D11TXSTS_MR_MOM_SHIFT			6
#define D11TXSTS_MR_EHT_MASK			0x00000020
#define D11TXSTS_MR_TXASMU_MASK			0x00008000

#define D11TXSTS_MR_RTFLAGS_MASK		0x00007F00U
#define D11TXSTS_MR_RTFLAGS_SHIFT		8
#define D11TXSTS_MR_RATEMEM_IDX_MASK		0X01FF0000U
#define D11TXSTS_MR_RATEMEM_IDX_SHIFT		16
#define D11TXSTS_MR_MCSNSS_MASK			0xFE000000U
#define D11TXSTS_MR_MCSNSS_SHIFT		25

/* s5 */
#define D11TXSTS_MR_LMEM_INFO_MASK		0x000007FF /* bit [10:0] */
#define D11TXSTS_MR_LMEM_INFO_SHIFT		0
#define D11TXSTS_MR_TID_MASK			0x0000F000 /* bit [15:12] */
#define D11TXSTS_MR_TID_SHIFT			12
#define D11TXSTS_MR_TXDUR_MASK			0X7FFF0000U
#define D11TXSTS_MR_TXDUR_SHIFT			16

/* s7 */
#define D11TXSTS_MR_SCHED_DELAY_MASK		0x0000FFFF
#define D11TXSTS_MR_SCHED_DELAY_SHIFT		0

/* s8 */
#define D11TXSTS_MR_QUEUING_DELAY_MASK		0x0000FFFF
#define D11TXSTS_MR_QUEUING_DELAY_SHIFT		0
#define D11TXSTS_MR_MEDACC_DELAY_MASK		0xFFFF0000U
#define D11TXSTS_MR_MEDACC_DELAY_SHIFT		16

/* ------------- TxStatus definitions for MU --------------------- */
/* MU supported.
 * There is no change in TxStatus bytes and packages (2x16) but some fields are repurposed
 * to include MU info
 */

/* S9 */

/* Package2.MACStatus (S5) indicates Tx Status type (SU/MU).
 * For MU TxStatus type, S3 & S4 contains MU info.
 */
/* S9 (MU0) */
/* MU group info txstatus field (s9 b[15:0]) */
#define D11TXSTS_MR_MU_GID_MASK		0x0000003F
#define D11TXSTS_MR_MU_GID_SHIFT		0

#define D11TXSTS_MR_MU_BW_MASK		0x000001C0
#define D11TXSTS_MR_MU_BW_SHIFT			6
#define D11TXSTS_MR_MU_TXPWR_MASK	0x00007E00
#define D11TXSTS_MR_MU_TXPWR_SHIFT		9

#define D11TXSTS_MR_MU_SGI_MASK		0x00008000
#define D11TXSTS_MR_MU_SGI_SHIFT		15

/* S9 (MU1) */
/* MU user info0 txstatus field (s9 b[31:16]) */
#define D11TXSTS_MR_MU_MCS_MASK		0x000F0000
#define D11TXSTS_MR_MU_MCS_SHIFT		16
#define D11TXSTS_MR_MU_NSS_MASK		0x00700000
#define D11TXSTS_MR_MU_NSS_SHIFT		20
#define D11TXSTS_MR_MU_NSSMCS_MASK		0x007F0000
#define D11TXSTS_MR_MU_NSSMCS_SHIFT		16
#define D11TXSTS_MR_MU_GRPSEQ_MASK		0xFF000000
#define D11TXSTS_MR_MU_GRPSEQ_SHIFT		24
#define D11TXSTS_MR_MU_GRPSEQ_LO_MASK	0x0F000000 /* least significant 4 bits of GRPSEQ */
#define D11TXSTS_MR_MU_GRPSEQ_LO_SHIFT	24
#define D11TXSTS_MR_MU_GRPSEQ_HI_MASK	0xF0000000 /* most significant 4 bits of GRPSEQ */
#define D11TXSTS_MR_MU_GRPSEQ_HI_SHIFT	28

#define D11TXSTS_MR_EHTOM_RUIDX8_MASK	0x00800000	/**< d[8] of an ruidx */
#define D11TXSTS_MR_EHTOM_RUIDX8_SHIFT	23

#define D11TXSTS_MR_HEOM_RUIDX_MASK		0xFF000000
#define D11TXSTS_MR_HEOM_RUIDX_SHIFT	24

/* S10 */
/* MU user info1 txstatus field (s10 b[15:0]) */

#define D11TXSTS_MR_MU_GBMP_MASK		0x0000000F
#define D11TXSTS_MR_MU_GBMP_SHIFT		0
#define D11TXSTS_MR_HEOM_NUSRS_MASK		0x0000000F
#define D11TXSTS_MR_HEOM_NUSRS_SHIFT		0
#define D11TXSTS_MR_MU_GPOS_MASK		0x00000030
#define D11TXSTS_MR_MU_GPOS_SHIFT		4
#define D11TXSTS_MR_MU_TXCNT_MASK		0x00000FC0
#define D11TXSTS_MR_MU_TXCNT_SHIFT		6
#define D11TXSTS_MR_HEOM_RTIDX_MASK		0x00003000
#define D11TXSTS_MR_HEOM_RTIDX_SHIFT	12
#define D11TXSTS_MR_HEOM_CPLTF_MASK		0x0000C000
#define D11TXSTS_MR_HEOM_CPLTF_SHIFT	14

#define D11TXSTS_MR_IS_VALID(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MR_VALID_MASK) ? TRUE : FALSE)

#define D11TXSTS_MR_IS_INTERM(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MR_INTERM_MASK) ? TRUE : FALSE)

#define D11TXSTS_MR_EPOCH(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MR_EPOCH_MASK) >> D11TXSTS_MR_EPOCH_SHIFT)

#define D11TXSTS_MR_M2SQ(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MR_M2SQ_MASK) >> D11TXSTS_MR_M2SQ_SHIFT)

#define D11TXSTS_MR_NORTSEL_UPD(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MR_NORTSELUPD_MASK) ? TRUE : FALSE)

#define D11TXSTS_MR_TXBF(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MR_TXBF_MASK) >> D11TXSTS_MR_TXBF_SHIFT)

#define D11TXSTS_MR_MBURST(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MR_MBURST_MASK) >> D11TXSTS_MR_MBURST_SHIFT)

#define D11TXSTS_MR_SUPR_CODE(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MR_SUPR_MASK) >> D11TXSTS_MR_SUPR_SHIFT)

#define D11TXSTS_MR_RTS_TX_CNT(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MR_RTS_TX_CNT_MASK) >> D11TXSTS_MR_RTS_TX_CNT_SHIFT)

#define D11TXSTS_MR_CTS_RX_CNT(rev, txsts) \
	(((txsts)->sw.s1 & D11TXSTS_MR_CTS_RX_CNT_MASK) >> D11TXSTS_MR_CTS_RX_CNT_SHIFT)

#define D11TXSTS_MR_MPDU_ACKED(rev, txsts) \
	(((txsts)->sw.s2 & D11TXSTS_MR_MPDU_ACKED_MASK) >> D11TXSTS_MR_MPDU_ACKED_SHIFT)

#define D11TXSTS_MR_MPDU_TX(rev, txsts) \
	(((txsts)->sw.s2 & D11TXSTS_MR_MPDU_TX_MASK) >> D11TXSTS_MR_MPDU_TX_SHIFT)

#define D11TXSTS_MR_RATEMEM_IDX(rev, txsts) \
	(((txsts)->sw.s4 & D11TXSTS_MR_RATEMEM_IDX_MASK) >> D11TXSTS_MR_RATEMEM_IDX_SHIFT)

#define D11TXSTS_MR_IS_AUTORT(rev, txsts) \
	(((txsts)->sw.s4 & D11TXSTS_MR_IS_AUTORT_MASK) ? TRUE : FALSE)

#define D11TXSTS_MR_RATEIDX(rev, txsts) \
	(((txsts)->sw.s4 & D11TXSTS_MR_RATEIDX_MASK) >> D11TXSTS_MR_RATEIDX_SHIFT)

#define D11TXSTS_MR_ISMU(rev, txsts) \
	(((txsts)->sw.s4 & D11TXSTS_MR_ISMU_MASK) ? TRUE : FALSE)

#define D11TXSTS_MR_TXASMU(rev, txsts) \
	(((txsts)->sw.s4 & D11TXSTS_MR_TXASMU_MASK) ? TRUE : FALSE)

#define D11TXSTS_MR_RTFLAGS(rev, txsts) \
	(((txsts)->sw.s4 & D11TXSTS_MR_RTFLAGS_MASK) >> D11TXSTS_MR_RTFLAGS_SHIFT)

#define D11TXSTS_MR_MCSNSS(rev, txsts) \
	(((txsts)->sw.s4 & D11TXSTS_MR_MCSNSS_MASK) >> D11TXSTS_MR_MCSNSS_SHIFT)

#define D11TXSTS_MR_LMEM_INFO(rev, txsts) \
	(((txsts)->sw.s5 & D11TXSTS_MR_LMEM_INFO_MASK) >> D11TXSTS_MR_LMEM_INFO_SHIFT)

#define D11TXSTS_MR_TID(rev, txsts) \
	(((txsts)->sw.s5 & D11TXSTS_MR_TID_MASK) >> D11TXSTS_MR_TID_SHIFT)

#define D11TXSTS_MR_PHYTX_FLAG(txsts)		(((txsts)->sw.s5 & D11TXSTS_GE130_PHYTX_FLAG_MASK) \
						>> D11TXSTS_GE130_PHYTX_FLAG_SHIFT)

#define D11TXSTS_MR_PHYTX_VAL(txsts)		(((txsts)->sw.s5 & D11TXSTS_GE130_PHYTX_MASK)	\
						>> D11TXSTS_GE130_PHYTX_SHIFT)

#define D11TXSTS_MR_PHYTX_ERR(rev, txsts)	(D11TXSTS_MR_PHYTX_FLAG(txsts) ? \
						D11TXSTS_MR_PHYTX_VAL(txsts) : 0)

#define D11TXSTS_MR_TXDUR(rev, txsts) \
	((((txsts)->sw.s5 & D11TXSTS_MR_TXDUR_MASK) >> D11TXSTS_MR_TXDUR_SHIFT) << 1)

#define D11TXSTS_MR_AMPDU_LEN(rev, txsts) \
			((txsts)->sw.s6)

/* scheduler delay in units of 8us */
#define D11TXSTS_MR_SCHED_DELAY(rev, txsts)	\
	(((txsts)->sw.s7 & D11TXSTS_MR_SCHED_DELAY_MASK) >> D11TXSTS_MR_SCHED_DELAY_SHIFT)

/* medium access delay in units of 8us */
#define D11TXSTS_MR_MEDACC_DELAY(rev, txsts)	\
	(((txsts)->sw.s8 & D11TXSTS_MR_MEDACC_DELAY_MASK) >> D11TXSTS_MR_MEDACC_DELAY_SHIFT)

/* queuing delay in units of 8us */
#define D11TXSTS_MR_QUEUING_DELAY(rev, txsts)	\
	(((txsts)->sw.s8 & D11TXSTS_MR_QUEUING_DELAY_MASK) >> D11TXSTS_MR_QUEUING_DELAY_SHIFT)

/* TxStatus Type: VHT MUMIMO */
/* MU0 */
#define D11TXSTS_MR_MU_GID(rev, txsts)		\
	(((txsts)->sw.s9 & D11TXSTS_MR_MU_GID_MASK) >> D11TXSTS_MR_MU_GID_SHIFT)

#define D11TXSTS_MR_MU_BW(rev, txsts)	\
	(((txsts)->sw.s9 & D11TXSTS_MR_MU_BW_MASK) >> D11TXSTS_MR_MU_BW_SHIFT)

#define D11TXSTS_MR_MU_TXPWR(rev, txsts) \
	(((txsts)->sw.s9 & D11TXSTS_MR_MU_TXPWR_MASK) >> D11TXSTS_MR_MU_TXPWR_SHIFT)

#define D11TXSTS_MR_MU_SGI(rev, txsts)		\
	(((txsts)->sw.s9 & D11TXSTS_MR_MU_SGI_MASK) >> D11TXSTS_MR_MU_SGI_SHIFT)

/* MU1 MU user info0 b[31:16] */
#define D11TXSTS_MR_MU_MCS(rev, txsts)		\
	(((txsts)->sw.s9 & D11TXSTS_MR_MU_MCS_MASK) >> D11TXSTS_MR_MU_MCS_SHIFT)
#define D11TXSTS_MR_MU_NSS(rev, txsts)		\
	(((txsts)->sw.s9 & D11TXSTS_MR_MU_NSS_MASK) >> D11TXSTS_MR_MU_NSS_SHIFT)
#define D11TXSTS_MR_MU_NSSMCS(rev, txsts)		\
	(((txsts)->sw.s9 & D11TXSTS_MR_MU_NSSMCS_MASK) >> D11TXSTS_MR_MU_NSSMCS_SHIFT)
#define D11TXSTS_MR_MU_GRPSEQ(rev, txsts)		\
	(((txsts)->sw.s9 & D11TXSTS_MR_MU_GRPSEQ_MASK) >> D11TXSTS_MR_MU_GRPSEQ_SHIFT)
#define D11TXSTS_MR_MU_GRPSEQ_LO(rev, txsts)	\
	(((txsts)->sw.s9 & D11TXSTS_MR_MU_GRPSEQ_LO_MASK) >> D11TXSTS_MR_MU_GRPSEQ_LO_SHIFT)
#define D11TXSTS_MR_MU_GRPSEQ_HI(rev, txsts)	\
	(((txsts)->sw.s9 & D11TXSTS_MR_MU_GRPSEQ_HI_MASK) >> D11TXSTS_MR_MU_GRPSEQ_HI_SHIFT)

/* MU Tx Status rspec field (NSS | MCS) */
#define D11TXSTS_MR_MU_RSPEC_MASK			\
	(D11TXSTS_MR_MU_NSS_MASK | D11TXSTS_MR_MU_MCS_MASK)
#define D11TXSTS_MR_MU_RSPEC_SHIFT			16
#define D11TXSTS_MR_MU_RSPEC(rev, txsts)		\
	(((txsts)->sw.s9 & D11TXSTS_MR_MU_RSPEC_MASK) >>D11TXSTS_MR_MU_RSPEC_SHIFT)

#define D11TXSTS_MR_HEOM_NUSRS(rev, txsts)		\
	(((txsts)->sw.s9 & D11TXSTS_MR_HEOM_NUSRS_MASK) >> D11TXSTS_MR_HEOM_NUSRS_SHIFT)

#define D11TXSTS_MR_HEOM_RUIDX(rev, txsts)	({	\
	uint _ruidx;										\
	_ruidx = (((txsts)->sw.s9 & D11TXSTS_MR_HEOM_RUIDX_MASK) >>	\
	          D11TXSTS_MR_HEOM_RUIDX_SHIFT);					\
	_ruidx |= (((txsts)->sw.s9 & D11TXSTS_MR_EHTOM_RUIDX8_MASK) >>	\
	          (D11TXSTS_MR_EHTOM_RUIDX8_SHIFT - 8));				\
	(_ruidx);										\
})

/* MU user info1 TxStatus field [15:0] */
#define D11TXSTS_MR_MU_GBMP(rev, txsts)		\
	(((txsts)->sw.s10 & D11TXSTS_MR_MU_GBMP_MASK) >> D11TXSTS_MR_MU_GBMP_SHIFT)
#define D11TXSTS_MR_MU_GPOS(rev, txsts)		\
	(((txsts)->sw.s10 & D11TXSTS_MR_MU_GPOS_MASK) >> D11TXSTS_MR_MU_GPOS_SHIFT)
#define D11TXSTS_MR_MU_TXCNT(rev, txsts)		\
	(((txsts)->sw.s10 & D11TXSTS_MR_MU_TXCNT_MASK) >> D11TXSTS_MR_MU_TXCNT_SHIFT)

#define D11TXSTS_MR_HEOM_RTIDX(rev, txsts)		\
	(((txsts)->sw.s10 & D11TXSTS_MR_HEOM_RTIDX_MASK) >> D11TXSTS_MR_HEOM_RTIDX_SHIFT)

#define D11TXSTS_MR_HEOM_CPLTF(rev, txsts)		\
	(((txsts)->sw.s10 & D11TXSTS_MR_HEOM_CPLTF_MASK) >> \
	D11TXSTS_MR_HEOM_CPLTF_SHIFT)
#define D11TXSTS_MR_EHTOM_CPLTF(rev, txsts, mlo)	D11TXSTS_MR_HEOM_CPLTF(rev, txsts, mlo)

/* Bits in txe_mloratetxs_cfg */
#define TXE_MLORATETXS_CFG_TXS_BLKSIZE_SHIFT      0
#define TXE_MLORATETXS_CFG_TXS_BLKSIZE_MASK \
	(0Xf << TXE_MLORATETXS_CFG_TXS_BLKSIZE_SHIFT)
#define TXE_MLORATETXS_CFG_TXS_HWA_PKT_CNT_SHIFT      4
#define TXE_MLORATETXS_CFG_TXS_HWA_PKT_CNT_MASK \
	(0X7 << TXE_MLORATETXS_CFG_TXS_HWA_PKT_CNT_SHIFT)
#define TXE_MLORATETXS_CFG_TXS_FIFO_DBGEN_SHIFT      7
#define TXE_MLORATETXS_CFG_TXS_FIFO_DBGEN_MASK \
	(0X1 << TXE_MLORATETXS_CFG_TXS_FIFO_DBGEN_SHIFT)
#define TXE_MLORATETXS_CFG_TXS_HWA_REQ_EN_SHIFT      8
#define TXE_MLORATETXS_CFG_TXS_HWA_REQ_EN_MASK \
	(0X1 << TXE_MLORATETXS_CFG_TXS_HWA_REQ_EN_SHIFT)
#define TXE_MLORATETXS_CFG_TXS_FIFO_MODE_SHIFT      14
#define TXE_MLORATETXS_CFG_TXS_FIFO_MODE_MASK \
	(0X1 << TXE_MLORATETXS_CFG_TXS_FIFO_MODE_SHIFT)
#define TXE_MLORATETXS_CFG_TXS_RESET_SHIFT      15
#define TXE_MLORATETXS_CFG_TXS_RESET_MASK \
	(0X1 << TXE_MLORATETXS_CFG_TXS_RESET_SHIFT)

/* txe_mloratetxs_cfg txs_blksize (0:16 bytes 1:32 bytes 2:48 bytes 3:64 bytes ....) */
#define MLORATETXS_BLKSIZE_16		0
#define MLORATETXS_BLKSIZE_32		1
#define MLORATETXS_BLKSIZE_48		2
#define MLORATETXS_BLKSIZE_64		3

/* delay reported in tx status is in unit of 8us */
#define D11TXSTS_DELAY_FACTOR           8

/* --------------- Corerev Independent TxStatus Accessors ----------------------- */

/* A wrapper structure for all versions of TxStatuses */
typedef union d11txsts {
	d11txsts_sw_t		sw;
	d11txsts_ge129_t	ge129;
	d11txsts_ge130_t	ge130;
	d11txsts_mn_t		mn;	/* mlo ncons */
	d11txsts_mr_t		mr;	/* mlo ratesel */
	d11_macinfosts_t	macinfo_sts; /* macinfo status */
} d11txsts_t;

/* AMPDU BA Acknowledgement Bitmaps */
#define _D11TXSTS_ACK_MAP1(rev, txsts)		/*  31 -   0 Acked bit Status */ \
	(D11REV_GE(rev, 130) ? ((txsts)->sw.s13) : ((txsts)->sw.s6))
#define _D11TXSTS_ACK_MAP2(rev, txsts)		/*  63 -  32 Acked bit Status */ \
	(D11REV_GE(rev, 130) ? ((txsts)->sw.s14) : ((txsts)->sw.s7))

/* Applicable only for rev >= 130 (BA256/Suppression) */
#define _D11TXSTS_ACK_MAP3(rev, txsts)		((txsts)->sw.s15) /*  95 -  64 Acked bit Status */
#define _D11TXSTS_ACK_MAP4(rev, txsts)		((txsts)->sw.s16) /* 127 -  96 Acked bit Status */
#define _D11TXSTS_ACK_MAP5(rev, txsts)		((txsts)->sw.s17) /* 159 - 128 Acked bit Status */
#define _D11TXSTS_ACK_MAP6(rev, txsts)		((txsts)->sw.s18) /* 191 - 160 Acked bit Status */
#define _D11TXSTS_ACK_MAP7(rev, txsts)		((txsts)->sw.s19) /* 223 - 192 Acked bit Status */
#define _D11TXSTS_ACK_MAP8(rev, txsts)		((txsts)->sw.s20) /* 255 - 224 Acked bit Status */

/* Following S1 fields are same for all corerevs */
#define D11TXSTS_VALID_MASK			0x0000001
#define D11TXSTS_FRAMEID_MASK			0xFFFF0000
#define	D11TXSTS_FRAMEID_SHIFT			16
#define D11TXSTS_MACSTATUS_MASK			0x0000FFFF

#define	_D11TXSTS_IS_VALID(rev, txsts)		(((txsts)->sw.s1 & D11TXSTS_VALID_MASK) ? \
						TRUE : FALSE)
#define _D11TXSTS_FRAMEID(rev, txsts)		(((txsts)->sw.s1 & D11TXSTS_FRAMEID_MASK) >> \
						D11TXSTS_FRAMEID_SHIFT)
#define	_D11TXSTS_MACSTATUS(rev, txsts)		((txsts)->sw.s1 & D11TXSTS_MACSTATUS_MASK)

#define _D11TXSTS_IS_INTERMEDIATE(rev, txsts)	\
	((D11REV_GE(rev, 130) ? D11TXSTS_GE130_INTERMEDIATE(txsts) : \
	D11TXSTS_GE129_INTERMEDIATE(txsts)) ? TRUE : FALSE)
#define D11TXSTS_IS_PMINDCTD(rev, txsts)	\
	((D11REV_GE(rev, 130) ? D11TXSTS_GE130_PMINDCTD(txsts) : \
	D11TXSTS_GE129_PMINDCTD(txsts)) ? TRUE : FALSE)
#define _D11TXSTS_NCONS(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_NCONS(txsts) : D11TXSTS_GE129_NCONS(txsts))
#define D11TXSTS_ACK_RCV(rev, txsts)		\
	((D11REV_GE(rev, 130) ? D11TXSTS_GE130_ACK_RCV(txsts) : \
	D11TXSTS_GE129_ACK_RCV(txsts)) ? TRUE : FALSE)
#define _D11TXSTS_SEQ(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_SEQ(txsts) : D11TXSTS_GE129_SEQ(txsts))
#define _D11TXSTS_MBURST(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_MBURST(txsts) : FALSE)

/* PhyTx Error or TxDuration */
#define _D11TXSTS_PHYTX(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_PHYTX(txsts) : D11TXSTS_GE129_PHYTX(txsts))
#define _D11TXSTS_TXDUR(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_TXDUR(txsts) : D11TXSTS_GE129_TXDUR(txsts))

/* Implicit BF */
#define D11TXSTS_IMPBF(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_IMPBF(txsts) : D11TXSTS_GE129_IMPBF(txsts))
#define D11TXSTS_IMPBF_BAD(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_IMPBF_BAD(txsts) : D11TXSTS_GE129_IMPBF_BAD(txsts))
#define D11TXSTS_IMPBF_LOW(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_IMPBF_LOW(txsts) : D11TXSTS_GE129_IMPBF_LOW(txsts))

/* RTS and CTS counts */
#define D11TXSTS_RTS_TX_CNT(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_RTS_TX_CNT(txsts) : D11TXSTS_GE129_RTS_TX_CNT(txsts))
#define D11TXSTS_CTS_RX_CNT(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_CTS_RX_CNT(txsts) : D11TXSTS_GE129_CTS_RX_CNT(txsts))

/* Transmission type BF/MU/HE */
#define _D11TXSTS_TXBF(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_TXBF(txsts) : D11TXSTS_GE129_TXBF(txsts))
#define _D11TXSTS_MUTX(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_MUTX(txsts) : D11TXSTS_GE129_MUTX(txsts))
#define _D11TXSTS_M2SQ(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_M2SQ(txsts) : D11TXSTS_GE129_M2SQ(txsts))
#define D11TXSTS_HETB(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_HETB(txsts) : D11TXSTS_GE129_HETB(txsts))
#define _D11TXSTS_EPOCH(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_EPOCH(txsts) : D11TXSTS_GE129_EPOCH(txsts))
#define _D11TXSTS_NORTSELUPD(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_NORTSELUPD(txsts) : FALSE)

/* RATE info */
#define D11TXSTS_RTFLAGS(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_RTFLAGS(txsts) : D11TXSTS_GE129_RTFLAGS(txsts))
#define D11TXSTS_RATEMEM_ID(rev, txsts)		\
	(D11REV_GE(rev, 132) ? D11TXSTS_GE132_RATEMEM_ID(txsts) : \
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_RATEMEM_ID(txsts) : \
	D11TXSTS_GE129_RATEMEM_ID(txsts)))

/* Tx MPDUs count */
#define D11TXSTS_TXCNT(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_TXCNT(txsts) : D11TXSTS_GE129_TXCNT(txsts))

/* Acked MPDUs count */
#define D11TXSTS_ACKCNT(rev, txsts)		\
	(D11REV_GE(rev, 130) ?	D11TXSTS_GE130_ACKCNT(txsts) : D11TXSTS_GE129_ACKCNT(txsts))

/* ------ Suppression Indication ------ */
/* WARNING: Modifying suppress reason codes?  Update wlc_txs_t::suppr_ind */
/** Suppress status reason codes */
enum  {
	TX_STATUS_SUPR_NONE		= 0,
	TX_STATUS_SUPR_PMQ		= 1,	/**< PMQ entry */
	TX_STATUS_SUPR_FLUSH		= 2,	/**< flush request */
	TX_STATUS_SUPR_DISASSOC		= 2,	/**< disassoc PMQ entry. reuse */
	TX_STATUS_SUPR_FRAG		= 3,	/**< previous frag failure */
	TX_STATUS_SUPR_TBTT		= 3,	/**< SHARED: Probe response supr for TBTT */
	TX_STATUS_SUPR_BADCH		= 4,	/**< channel mismatch */
	TX_STATUS_SUPR_EXPTIME		= 5,	/**< lifetime expiry */
	TX_STATUS_SUPR_UF		= 6,	/**< underflow */
#ifdef WLP2P_UCODE
	TX_STATUS_SUPR_NACK_ABS		= 7,	/**< BSS entered ABSENCE period */
#endif
	TX_STATUS_SUPR_PPS		= 8,	/**< Pretend PS */
	TX_STATUS_SUPR_PHASE1_KEY	= 9,	/**< Request new TKIP phase-1 key */
	TX_STATUS_SUPR_BTC_PREMPT	= 10,	/**< rev >= 130: BTC Preemption */
	TX_STATUS_SUPR_AGG0		= 11,	/**< rev >= 129: continuous AGG0 */
	TX_STATUS_SUPR_LMEM_INVLD       = 12,   /**< rev >= 129: linkmem is not valid */
	TX_STATUS_SUPR_TWT		= 13,	/**< rev >= 129: TWT suppression due to out of SP */
	NUM_TX_STATUS_SUPR
};

/**
 * This defines the collection of supp reasons (including none)
 * for which mac has done its (re-)transmission in any of ucode retx schemes
 * which include ucode/hw/aqm agg
 */
#define TXS_SUPR_MAGG_DONE_MASK ((1 << TX_STATUS_SUPR_NONE) | \
		(1 << TX_STATUS_SUPR_UF) |   \
		(1 << TX_STATUS_SUPR_FRAG) | \
		(1 << TX_STATUS_SUPR_EXPTIME))
#define TXS_SUPR_MAGG_DONE(suppr_ind) \
		((1 << (suppr_ind)) & TXS_SUPR_MAGG_DONE_MASK)

#define _D11TXSTS_SUPPR_IND(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_SUPPR_IND(txsts) : D11TXSTS_GE129_SUPPR_IND(txsts))

#define _D11TXSTS_PUQID(rev, txsts)	(D11TXSTS_GE130_PUQID(txsts))

#ifdef WL_MLO
/* AMPDU BA Acknowledgement Bitmaps for MLO Ncons */
#define D11TXSTS_MN_ACK_MAP1(rev, txsts)	((txsts)->sw.s9)  /*  31 -   0 Acked bit Status */
#define D11TXSTS_MN_ACK_MAP2(rev, txsts)	((txsts)->sw.s10)  /*  63 -  32 Acked bit Status */
#define D11TXSTS_MN_ACK_MAP3(rev, txsts)	((txsts)->sw.s11)  /*  95 -  64 Acked bit Status */
#define D11TXSTS_MN_ACK_MAP4(rev, txsts)	((txsts)->sw.s12)  /* 127 -  96 Acked bit Status */
#define D11TXSTS_MN_ACK_MAP5(rev, txsts)	((txsts)->sw.s13)  /* 159 - 128 Acked bit Status */
#define D11TXSTS_MN_ACK_MAP6(rev, txsts)	((txsts)->sw.s14) /* 191 - 160 Acked bit Status */
#define D11TXSTS_MN_ACK_MAP7(rev, txsts)	((txsts)->sw.s15) /* 223 - 192 Acked bit Status */
#define D11TXSTS_MN_ACK_MAP8(rev, txsts)	((txsts)->sw.s16) /* 255 - 224 Acked bit Status */
/* -------- Wrap Macros to integrate MLO -------- */
#define D11TXSTS_ACK_MAP1(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MN_ACK_MAP1(rev, txsts) : _D11TXSTS_ACK_MAP1(rev, txsts))
#define D11TXSTS_ACK_MAP2(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MN_ACK_MAP2(rev, txsts) : _D11TXSTS_ACK_MAP2(rev, txsts))
#define D11TXSTS_ACK_MAP3(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MN_ACK_MAP3(rev, txsts) : _D11TXSTS_ACK_MAP3(rev, txsts))
#define D11TXSTS_ACK_MAP4(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MN_ACK_MAP4(rev, txsts) : _D11TXSTS_ACK_MAP4(rev, txsts))
#define D11TXSTS_ACK_MAP5(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MN_ACK_MAP5(rev, txsts) : _D11TXSTS_ACK_MAP5(rev, txsts))
#define D11TXSTS_ACK_MAP6(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MN_ACK_MAP6(rev, txsts) : _D11TXSTS_ACK_MAP6(rev, txsts))
#define D11TXSTS_ACK_MAP7(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MN_ACK_MAP7(rev, txsts) : _D11TXSTS_ACK_MAP7(rev, txsts))
#define D11TXSTS_ACK_MAP8(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MN_ACK_MAP8(rev, txsts) : _D11TXSTS_ACK_MAP8(rev, txsts))
#define D11TXSTS_IS_VALID(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MN_IS_VALID(rev, txsts) : _D11TXSTS_IS_VALID(rev, txsts))
#define D11TXSTS_FRAMEID(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MN_FRAMEID(rev, txsts) : _D11TXSTS_FRAMEID(rev, txsts))
#define	D11TXSTS_MACSTATUS(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MN_MACSTATUS(rev, txsts) : _D11TXSTS_MACSTATUS(rev, txsts))
#define D11TXSTS_IS_INTERMEDIATE(rev, txsts, mlo)	\
	((mlo) ? FALSE : _D11TXSTS_IS_INTERMEDIATE(rev, txsts))
#define D11TXSTS_NCONS(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MN_ACKNCONS(rev, txsts) : _D11TXSTS_NCONS(rev, txsts))
#define D11TXSTS_SEQ(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MN_SEQ(txsts) : _D11TXSTS_SEQ(rev, txsts))
#define D11TXSTS_PHYTX(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MN_PHYTX(txsts) : _D11TXSTS_PHYTX(rev, txsts))
#define D11TXSTS_SUPPR_IND(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MN_SUPPR_IND(txsts) : _D11TXSTS_SUPPR_IND(rev, txsts))
#define D11TXSTS_PUQID(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MN_PUQID(txsts) : _D11TXSTS_PUQID(rev, txsts))
#define D11TXSTS_AQMTXD_TSTAMP(rev, txsts, mlo)	    \
	((mlo) ? D11TXSTS_MN_AQMTXD_TSTAMP(rev, txsts) : D11TXSTS_GE130_AQMTXD_TSTAMP(rev, txsts))
#define D11TXSTS_NCONS_TSTAMP(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MN_NCONS_TSTAMP(rev, txsts) : D11TXSTS_GE130_NCONS_TSTAMP(rev, txsts))
#else /* ! WL_MLO */
#define D11TXSTS_ACK_MAP1(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_ACK_MAP1(rev, txsts);})
#define D11TXSTS_ACK_MAP2(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_ACK_MAP2(rev, txsts);})
#define D11TXSTS_ACK_MAP3(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_ACK_MAP3(rev, txsts);})
#define D11TXSTS_ACK_MAP4(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_ACK_MAP4(rev, txsts);})
#define D11TXSTS_ACK_MAP5(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_ACK_MAP5(rev, txsts);})
#define D11TXSTS_ACK_MAP6(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_ACK_MAP6(rev, txsts);})
#define D11TXSTS_ACK_MAP7(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_ACK_MAP7(rev, txsts);})
#define D11TXSTS_ACK_MAP8(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_ACK_MAP8(rev, txsts);})
#define D11TXSTS_IS_VALID(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_IS_VALID(rev, txsts);})
#define D11TXSTS_FRAMEID(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_FRAMEID(rev, txsts);})
#define	D11TXSTS_MACSTATUS(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_MACSTATUS(rev, txsts);})
#define D11TXSTS_IS_INTERMEDIATE(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_IS_INTERMEDIATE(rev, txsts);})
#define D11TXSTS_NCONS(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_NCONS(rev, txsts);})
#define D11TXSTS_SEQ(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_SEQ(rev, txsts);})
#define D11TXSTS_PHYTX(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_PHYTX(rev, txsts);})
#define D11TXSTS_SUPPR_IND(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_SUPPR_IND(rev, txsts);})
#define D11TXSTS_PUQID(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_PUQID(rev, txsts);})
#define D11TXSTS_AQMTXD_TSTAMP(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); D11TXSTS_GE130_AQMTXD_TSTAMP(rev, txsts);})
#define D11TXSTS_NCONS_TSTAMP(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); D11TXSTS_GE130_NCONS_TSTAMP(rev, txsts);})
#endif /* ! WL_MLO */

/* -------- MU Group info TxStatus field -------- */

/** MU type enum (SW) for d11 rev >= 129 */
enum d11_txs_mutype_e {
	TX_STATUS_MUTP_VHTMU	= 0, /**< VHT MUMIMO */
	TX_STATUS_MUTP_HEMM	= 1, /**< HE MUMIMO */
	TX_STATUS_MUTP_HEOM	= 2, /**< HE MU OFDMA */
	TX_STATUS_MUTP_HEMOM	= 3, /**< HE MUMIMO + OFDMA */
#ifdef WL11BE
	/* combination 4 (EHT=1, both MM and MO not set) does not exist */
	TX_STATUS_MUTP_EHTMM	= (TX_STATUS_MUTP_HEMM | D11TXSTS_MUTYPE_EHT_BIT),  /**< = 5 */
	TX_STATUS_MUTP_EHTOM	= (TX_STATUS_MUTP_HEOM | D11TXSTS_MUTYPE_EHT_BIT),  /**< = 6 */
	TX_STATUS_MUTP_EHTMOM	= (TX_STATUS_MUTP_HEMOM | D11TXSTS_MUTYPE_EHT_BIT), /**< = 7 */
#endif /* WL11BE */
	TX_STATUS_MUTP_MAX
};

/* Get MIMO, OFDMA, HE state from Status and return MU type in d11_txs_mutype_e format */
#define _D11TXSTS_MUTYPE(rev, txsts) ((enum d11_txs_mutype_e) (\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_HEMOM(txsts) : D11TXSTS_GE129_HEMOM(txsts))))

#define D11TXSTS_MR_MUTYPE(rev, txsts) ((enum d11_txs_mutype_e) (\
	(((txsts)->sw.s4 & D11TXSTS_MR_MOM_MASK) >> D11TXSTS_MR_MOM_SHIFT) | \
	(((txsts)->sw.s4 & D11TXSTS_MR_EHT_MASK) ? D11TXSTS_MUTYPE_EHT_BIT : 0)))

/* MU0 & MU1 field definitions varies based on TxStatus type. */
#define D11TXSTS_MU0(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_MU0(txsts) : D11TXSTS_GE129_MU0(txsts))
#define D11TXSTS_MU1(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_GE130_MU1(txsts) : D11TXSTS_GE129_MU1(txsts))

/* TxStatus Type: VHT MUMIMO */
/* MU0 */
#define _D11TXSTS_MU_GID(rev, txsts)		\
	((D11TXSTS_MU0(rev, txsts) & D11TXSTS_GE129_MU_GID_MASK) >> D11TXSTS_GE129_MU_GID_SHIFT)

#define _D11TXSTS_MU_BW(rev, txsts)	\
	(\
	D11REV_GE(rev, 133) ? \
	((D11TXSTS_MU0(rev, txsts) & D11TXSTS_GE133_MU_BW_MASK) >> \
	D11TXSTS_GE133_MU_BW_SHIFT) : \
	((D11TXSTS_MU0(rev, txsts) & D11TXSTS_GE129_MU_BW_MASK) >> \
	D11TXSTS_GE129_MU_BW_SHIFT))

#define _D11TXSTS_MU_TXPWR(rev, txsts) \
	(D11REV_GE(rev, 133) ?\
	((D11TXSTS_MU0(rev, txsts) & D11TXSTS_GE133_MU_TXPWR_MASK) >> \
		D11TXSTS_GE133_MU_TXPWR_SHIFT) : \
	((D11TXSTS_MU0(rev, txsts) & D11TXSTS_GE129_MU_TXPWR_MASK) >> \
		D11TXSTS_GE129_MU_TXPWR_SHIFT))

#define _D11TXSTS_MU_SGI(rev, txsts)		\
	((D11TXSTS_MU0(rev, txsts) & D11TXSTS_GE129_MU_SGI_MASK) >> D11TXSTS_GE129_MU_SGI_SHIFT)
#define D11TXSTS_MU_NUSR(rev, txsts)		\
	((D11TXSTS_MU0(rev, txsts) & D11TXSTS_GE129_MU_NUSR_MASK) >> D11TXSTS_GE129_MU_NUSR_SHIFT)
#define D11TXSTS_MU_NGRP(rev, txsts)		\
	((D11TXSTS_MU0(rev, txsts) & D11TXSTS_GE129_MU_NGRP_MASK) >> D11TXSTS_GE129_MU_NGRP_SHIFT)
#define D11TXSTS_MU_EPOCH(rev, txsts)		\
	((D11TXSTS_MU0(rev, txsts) & D11TXSTS_GE129_MU_EPOCH_MASK) >> D11TXSTS_GE129_MU_EPOCH_SHIFT)

/* MU1 MU user info0 b[15:0] */
#define _D11TXSTS_MU_MCS(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_MU_MCS_MASK) >> D11TXSTS_GE129_MU_MCS_SHIFT)
#define _D11TXSTS_MU_NSS(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_MU_NSS_MASK) >> D11TXSTS_GE129_MU_NSS_SHIFT)
#define _D11TXSTS_MU_NSSMCS(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_MU_NSSMCS_MASK) >> \
	 D11TXSTS_GE129_MU_NSSMCS_SHIFT)
#define _D11TXSTS_MU_GRPSEQ(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_MU_GRPSEQ_MASK) >> \
	 D11TXSTS_GE129_MU_GRPSEQ_SHIFT)
#define _D11TXSTS_MU_GRPSEQ_LO(rev, txsts)	\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_MU_GRPSEQ_LO_MASK) >> \
	D11TXSTS_GE129_MU_GRPSEQ_LO_SHIFT)
#define _D11TXSTS_MU_GRPSEQ_HI(rev, txsts)	\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_MU_GRPSEQ_HI_MASK) >> \
	D11TXSTS_GE129_MU_GRPSEQ_HI_SHIFT)

/* MU Tx Status rspec field (NSS | MCS) */
#define D11TXSTS_MU_RSPEC_MASK			\
	(D11TXSTS_GE129_MU_NSS_MASK | D11TXSTS_GE129_MU_MCS_MASK)
#define D11TXSTS_MU_RSPEC_SHIFT			0
#define _D11TXSTS_MU_RSPEC(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_MU_RSPEC_MASK) >>	D11TXSTS_MU_RSPEC_SHIFT)

/* MU user info0 TxStatus field b[15:0] for MU boost */
#define D11TXSTS_MU_NGCNT(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_MU_NGCNT_MASK) >> D11TXSTS_GE129_MU_NGCNT_SHIFT)
#define D11TXSTS_MU_TOTMCS(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_MU_TOTMCS_MASK) >> \
	 D11TXSTS_GE129_MU_TOTMCS_SHIFT)
#define D11TXSTS_MU_TOTNSS(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_MU_TOTNSS_MASK) >> \
	 D11TXSTS_GE129_MU_TOTNSS_SHIFT)
/* MU user info1 TxStatus field [31:16] */
#define _D11TXSTS_MU_GBMP(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_MU_GBMP_MASK) >> D11TXSTS_GE129_MU_GBMP_SHIFT)
#define _D11TXSTS_MU_GPOS(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_MU_GPOS_MASK) >> D11TXSTS_GE129_MU_GPOS_SHIFT)
#define _D11TXSTS_MU_TXCNT(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_MU_TXCNT_MASK) >> D11TXSTS_GE129_MU_TXCNT_SHIFT)

/* TxStatus Type: HE OFDMA */
/* MU0 */
#define _D11TXSTS_HEOM_NUSRS(rev, txsts)		\
	((D11TXSTS_MU0(rev, txsts) & D11TXSTS_GE129_HEOM_NUSRS_MASK) >>	\
	D11TXSTS_GE129_HEOM_NUSRS_SHIFT)

/* MU1 */
#if defined(WL11BE) /* EHT ruidx has grown from 8 to 9 bits */
#define _D11TXSTS_HEOM_RUIDX(rev, txsts)	({	\
	uint _ruidx;								\
	if (D11REV_GE(rev, 133)) {								\
		_ruidx = ((D11TXSTS_GE130_MU1(txsts) & D11TXSTS_GE129_HEOM_RUIDX_MASK) >>	\
		          D11TXSTS_GE129_HEOM_RUIDX_SHIFT);					\
		_ruidx |= ((D11TXSTS_GE130_MU1(txsts) & D11TXSTS_GE133_EHTOM_RUIDX8_MASK) <<	\
		          (8 - D11TXSTS_GE133_EHTOM_RUIDX8_SHIFT));				\
	} else {										\
		_ruidx = ((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HEOM_RUIDX_MASK) >>	\
		          D11TXSTS_GE129_HEOM_RUIDX_SHIFT);					\
	}											\
	(_ruidx);										\
})

#else /* !WL11BE */

#define _D11TXSTS_HEOM_RUIDX(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HEOM_RUIDX_MASK) >> \
	D11TXSTS_GE129_HEOM_RUIDX_SHIFT)

#endif /* WL11BE */

#define _D11TXSTS_HEOM_RTIDX(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HEOM_RTIDX_MASK) >> \
	D11TXSTS_GE129_HEOM_RTIDX_SHIFT)
#define _D11TXSTS_HEOM_CPLTF(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HEOM_CPLTF_MASK) >> \
	D11TXSTS_GE129_HEOM_CPLTF_SHIFT)

/* TxStatus Type: HETB */
/* MU0 */
#define D11TXSTS_HETB_PKTBW(rev, txsts)		\
	((D11TXSTS_MU0(rev, txsts) & D11TXSTS_GE129_HETB_PKTBW_MASK) >>	\
	D11TXSTS_GE129_HETB_PKTBW_SHIFT)
#define D11TXSTS_HETB_TXPWR(rev, txsts)		\
	((D11TXSTS_MU0(rev, txsts) & D11TXSTS_GE129_HETB_TXPWR_MASK) >>	\
	D11TXSTS_GE129_HETB_TXPWR_SHIFT)
/* MU1 */
#define D11TXSTS_HETB_MCS(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HETB_MCS_MASK) >> \
	D11TXSTS_GE129_HETB_MCS_SHIFT)
#define D11TXSTS_HETB_NSS(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HETB_NSS_MASK) >> \
	D11TXSTS_GE129_HETB_NSS_SHIFT)
#define D11TXSTS_HETB_RUIDX(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HETB_RUIDX_MASK) >> \
	D11TXSTS_GE129_HETB_RUIDX_SHIFT)
#define D11TXSTS_HETB_TRSSI(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HETB_TRSSI_MASK) >> \
	D11TXSTS_GE129_HETB_TRSSI_SHIFT)
#define D11TXSTS_HETB_CPLTF(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HETB_CPLTF_MASK) >>	\
	D11TXSTS_GE129_HETB_CPLTF_SHIFT)

#ifdef WL_MLO
#define D11TXSTS_MUTX(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MR_ISMU(rev, txsts) : _D11TXSTS_MUTX(rev, txsts))
#define D11TXSTS_TXBF(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MR_TXBF(rev, txsts) : _D11TXSTS_TXBF(rev, txsts))

#define D11TXSTS_MBURST(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MR_MBURST(rev, txsts) : _D11TXSTS_MBURST(rev, txsts))

#define D11TXSTS_TXDUR(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MR_TXDUR(rev, txsts) : _D11TXSTS_TXDUR(rev, txsts))

#define D11TXSTS_TXASMU(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MR_TXASMU(rev, txsts) : 0)

#define D11TXSTS_EPOCH(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MR_EPOCH(rev, txsts) : _D11TXSTS_EPOCH(rev, txsts))

#define D11TXSTS_M2SQ(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MR_M2SQ(rev, txsts) : _D11TXSTS_M2SQ(rev, txsts))

#define D11TXSTS_MUTYPE(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MR_MUTYPE(rev, txsts) : _D11TXSTS_MUTYPE(rev, txsts))
#define D11TXSTS_MU_GID(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_MU_GID(rev, txsts) : _D11TXSTS_MU_GID(rev, txsts))
#define D11TXSTS_MU_BW(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MR_MU_BW(rev, txsts) : _D11TXSTS_MU_BW(rev, txsts))
#define D11TXSTS_MU_TXPWR(rev, txsts, mlo) \
	((mlo) ? D11TXSTS_MR_MU_TXPWR(rev, txsts) : _D11TXSTS_MU_TXPWR(rev, txsts))
#define D11TXSTS_MU_SGI(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_MU_SGI(rev, txsts) : _D11TXSTS_MU_SGI(rev, txsts))
#define D11TXSTS_MU_MCS(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_MU_MCS(rev, txsts) : _D11TXSTS_MU_MCS(rev, txsts))
#define D11TXSTS_MU_NSS(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_MU_NSS(rev, txsts) : _D11TXSTS_MU_NSS(rev, txsts))
#define D11TXSTS_MU_NSSMCS(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_MU_NSSMCS(rev, txsts) : _D11TXSTS_MU_NSSMCS(rev, txsts))
#define D11TXSTS_MU_GRPSEQ(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_MU_GRPSEQ(rev, txsts) : _D11TXSTS_MU_GRPSEQ(rev, txsts))
#define D11TXSTS_MU_GRPSEQ_LO(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MR_MU_GRPSEQ_LO(rev, txsts) : _D11TXSTS_MU_GRPSEQ_LO(rev, txsts))
#define D11TXSTS_MU_GRPSEQ_HI(rev, txsts, mlo)	\
	((mlo) ? D11TXSTS_MR_MU_GRPSEQ_HI(rev, txsts) : _D11TXSTS_MU_GRPSEQ_HI(rev, txsts))
#define D11TXSTS_MU_RSPEC(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_MU_RSPEC(rev, txsts) : _D11TXSTS_MU_RSPEC(rev, txsts))
#define D11TXSTS_MU_GBMP(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_MU_GBMP(rev, txsts) : _D11TXSTS_MU_GBMP(rev, txsts))
#define D11TXSTS_MU_GPOS(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_MU_GPOS(rev, txsts) : _D11TXSTS_MU_GPOS(rev, txsts))
#define D11TXSTS_MU_TXCNT(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_MU_TXCNT(rev, txsts) : _D11TXSTS_MU_TXCNT(rev, txsts))
#define D11TXSTS_HEOM_NUSRS(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_HEOM_NUSRS(rev, txsts) : _D11TXSTS_HEOM_NUSRS(rev, txsts))
#define D11TXSTS_HEOM_CPLTF(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_HEOM_CPLTF(rev, txsts) : _D11TXSTS_HEOM_CPLTF(rev, txsts))
#define D11TXSTS_EHTOM_CPLTF(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_HEOM_CPLTF(rev, txsts) : _D11TXSTS_HEOM_CPLTF(rev, txsts))
#define D11TXSTS_HEOM_RUIDX(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_HEOM_RUIDX(rev, txsts) : _D11TXSTS_HEOM_RUIDX(rev, txsts))
#define D11TXSTS_RTIDX(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_RATEIDX(rev, txsts) : _D11TXSTS_HEOM_RTIDX(rev, txsts))
#define D11TXSTS_SCHED_DELAY(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_SCHED_DELAY(rev, txsts) : D11TXSTS_GE130_SCHED_DELAY(rev, txsts))
#define D11TXSTS_MEDACC_DELAY(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_MEDACC_DELAY(rev, txsts) : D11TXSTS_GE130_MEDACC_DELAY(rev, txsts))
#define D11TXSTS_QUEUING_DELAY(rev, txsts, mlo)		\
	((mlo) ? D11TXSTS_MR_QUEUING_DELAY(rev, txsts) : D11TXSTS_GE130_QUEUING_DELAY(rev, txsts))

#if defined(WL11BE) /* EHT ruidx has grown from 8 to 9 bits */
#define _D11TXSTS_HEOM_RUIDX(rev, txsts)	({	\
	uint _ruidx;										\
	if (D11REV_GE(rev, 133)) {								\
		_ruidx = ((D11TXSTS_GE130_MU1(txsts) & D11TXSTS_GE129_HEOM_RUIDX_MASK) >>	\
			D11TXSTS_GE129_HEOM_RUIDX_SHIFT);					\
		_ruidx |= ((D11TXSTS_GE130_MU1(txsts) & D11TXSTS_GE133_EHTOM_RUIDX8_MASK) <<	\
			(8 - D11TXSTS_GE133_EHTOM_RUIDX8_SHIFT));				\
	} else {										\
		_ruidx = ((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HEOM_RUIDX_MASK) >>	\
			D11TXSTS_GE129_HEOM_RUIDX_SHIFT);					\
	}											\
	(_ruidx);										\
})

#else /* !WL11BE */

#define _D11TXSTS_HEOM_RUIDX(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HEOM_RUIDX_MASK) >> \
	D11TXSTS_GE129_HEOM_RUIDX_SHIFT)

#endif /* WL11BE */

#define _D11TXSTS_HEOM_RTIDX(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HEOM_RTIDX_MASK) >> \
	D11TXSTS_GE129_HEOM_RTIDX_SHIFT)
#define _D11TXSTS_HEOM_CPLTF(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HEOM_CPLTF_MASK) >> \
	D11TXSTS_GE129_HEOM_CPLTF_SHIFT)

/* TxStatus Type: HETB */
/* MU0 */
#define D11TXSTS_HETB_PKTBW(rev, txsts)		\
	((D11TXSTS_MU0(rev, txsts) & D11TXSTS_GE129_HETB_PKTBW_MASK) >>	\
	D11TXSTS_GE129_HETB_PKTBW_SHIFT)
#define D11TXSTS_HETB_TXPWR(rev, txsts)		\
	((D11TXSTS_MU0(rev, txsts) & D11TXSTS_GE129_HETB_TXPWR_MASK) >>	\
	D11TXSTS_GE129_HETB_TXPWR_SHIFT)
/* MU1 */
#define D11TXSTS_HETB_MCS(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HETB_MCS_MASK) >> \
	D11TXSTS_GE129_HETB_MCS_SHIFT)
#define D11TXSTS_HETB_NSS(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HETB_NSS_MASK) >> \
	D11TXSTS_GE129_HETB_NSS_SHIFT)
#define D11TXSTS_HETB_RUIDX(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HETB_RUIDX_MASK) >> \
	D11TXSTS_GE129_HETB_RUIDX_SHIFT)
#define D11TXSTS_HETB_TRSSI(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HETB_TRSSI_MASK) >> \
	D11TXSTS_GE129_HETB_TRSSI_SHIFT)
#define D11TXSTS_HETB_CPLTF(rev, txsts)		\
	((D11TXSTS_MU1(rev, txsts) & D11TXSTS_GE129_HETB_CPLTF_MASK) >>	\
	D11TXSTS_GE129_HETB_CPLTF_SHIFT)

#else
#define D11TXSTS_MUTX(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_MUTX(rev, txsts);})
#define D11TXSTS_TXBF(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_TXBF(rev, txsts);})
#define D11TXSTS_M2SQ(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_M2SQ(rev, txsts);})
#define D11TXSTS_MUTYPE(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_MUTYPE(rev, txsts);})
#define D11TXSTS_MU_GID(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_MU_GID(rev, txsts);})
#define D11TXSTS_MU_BW(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_MU_BW(rev, txsts);})
#define D11TXSTS_MU_TXPWR(rev, txsts, mlo) \
	({BCM_REFERENCE(mlo); _D11TXSTS_MU_TXPWR(rev, txsts);})
#define D11TXSTS_MU_SGI(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_MU_SGI(rev, txsts);})
#define D11TXSTS_MU_MCS(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_MU_MCS(rev, txsts);})
#define D11TXSTS_MU_NSS(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_MU_NSS(rev, txsts);})
#define D11TXSTS_MU_NSSMCS(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_MU_NSSMCS(rev, txsts);})
#define D11TXSTS_MU_GRPSEQ(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_MU_GRPSEQ(rev, txsts);})
#define D11TXSTS_MU_GRPSEQ_LO(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_MU_GRPSEQ_LO(rev, txsts);})
#define D11TXSTS_MU_GRPSEQ_HI(rev, txsts, mlo)	\
	({BCM_REFERENCE(mlo); _D11TXSTS_MU_GRPSEQ_HI(rev, txsts);})
#define D11TXSTS_MU_RSPEC(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_MU_RSPEC(rev, txsts);})
#define D11TXSTS_MU_GBMP(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_MU_GBMP(rev, txsts);})
#define D11TXSTS_MU_GPOS(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_MU_GPOS(rev, txsts);})
#define D11TXSTS_MU_TXCNT(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_MU_TXCNT(rev, txsts);})
#define D11TXSTS_HEOM_NUSRS(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_HEOM_NUSRS(rev, txsts);})
#define D11TXSTS_HEOM_CPLTF(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_HEOM_CPLTF(rev, txsts);})
#define D11TXSTS_EHTOM_CPLTF(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_HEOM_CPLTF(rev, txsts);})
#define D11TXSTS_HEOM_RUIDX(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_HEOM_RUIDX(rev, txsts);})
#define D11TXSTS_RTIDX(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_HEOM_RTIDX(rev, txsts);})
#define D11TXSTS_EPOCH(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_EPOCH(rev, txsts);})
#define D11TXSTS_MBURST(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_MBURST(rev, txsts);})
#define D11TXSTS_TXDUR(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); _D11TXSTS_TXDUR(rev, txsts);})
#define D11TXSTS_SCHED_DELAY(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); D11TXSTS_GE130_SCHED_DELAY(rev, txsts);})
#define D11TXSTS_MEDACC_DELAY(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); D11TXSTS_GE130_MEDACC_DELAY(rev, txsts);})
#define D11TXSTS_QUEUING_DELAY(rev, txsts, mlo)		\
	({BCM_REFERENCE(mlo); D11TXSTS_GE130_QUEUING_DELAY(rev, txsts);})
#endif /* !WL_MLO */
/* -------------- UL Trigger TxStatus Definitions ---------------------------- */

/* ------------- Trigger Status definitions for corerev >=129  ------ */

/* first package */
/* s1 */
#define D11TXSTS_TG_GE129_USRIDX_MASK		0x00000F00
#define D11TXSTS_TG_GE129_USRIDX_SHIFT		8
#define D11TXSTS_TG_GE129_NUSR_MASK		0x0000F000
#define D11TXSTS_TG_GE129_NUSR_SHIFT		12
#define D11TXSTS_TG_GE129_FRAMEID_MASK		0x00FF0000	// fake-frameid
#define D11TXSTS_TG_GE129_FRAMEID_SHIFT		16
#define D11TXSTS_TG_GE129_SEQ_MASK		0xFF000000	// txs seqno
#define D11TXSTS_TG_GE129_SEQ_SHIFT		24

#define D11TXSTS_TG_GE129_USRIDX(txsts)		(((txsts)->sw.s1 & D11TXSTS_TG_GE129_USRIDX_MASK) \
						>> D11TXSTS_TG_GE129_USRIDX_SHIFT)
#define D11TXSTS_TG_GE129_NUSR(txsts)		((((txsts)->sw.s1 & D11TXSTS_TG_GE129_NUSR_MASK)  \
						>> D11TXSTS_TG_GE129_NUSR_SHIFT) + 1)
#define D11TXSTS_TG_GE129_FRAMEID(txsts)	(((txsts->sw.s1) & D11TXSTS_TG_GE129_FRAMEID_MASK) \
						>> D11TXSTS_TG_GE129_FRAMEID_SHIFT)
#define D11TXSTS_TG_GE129_SEQ(txsts)		(((txsts->sw.s1) & D11TXSTS_TG_GE129_SEQ_MASK)    \
						>> D11TXSTS_TG_GE129_SEQ_SHIFT)

/* s2 */
#define D11TXSTS_TG_GE129_GDRSP_MASK		0x0000FFFF	// goodrsp bitmap
#define D11TXSTS_TG_GE129_GDRSP_SHIFT		0
#define D11TXSTS_TG_GE129_CMNINFOP1_MASK	0xFFFF0000	// Commmon Info Bytes 0-1
#define D11TXSTS_TG_GE129_CMNINFOP1_SHIFT	16
#define D11TXSTS_TG_GE129_TYPE_MASK		0x000F0000
#define D11TXSTS_TG_GE129_TYPE_SHIFT		16
#define D11TXSTS_TG_GE129_LSIG_MASK		0xFFF00000
#define D11TXSTS_TG_GE129_LSIG_SHIFT		20

#define D11TXSTS_TG_GE129_GDRSP(txsts)		(((txsts)->sw.s2 & D11TXSTS_TG_GE129_GDRSP_MASK)  \
						>> D11TXSTS_TG_GE129_GDRSP_SHIFT)
#define D11TXSTS_TG_GE129_CMNINFOP1(txsts)	\
	(((txsts)->sw.s2 & D11TXSTS_TG_GE129_CMNINFOP1_MASK) >>	D11TXSTS_TG_GE129_CMNINFOP1_SHIFT)
#define D11TXSTS_TG_GE129_TYPE(txsts)		(((txsts)->sw.s2 & D11TXSTS_TG_GE129_TYPE_MASK)   \
						>>  D11TXSTS_TG_GE129_TYPE_SHIFT)
#define D11TXSTS_TG_GE129_LSIG(txsts)		(((txsts)->sw.s2 & D11TXSTS_TG_GE129_LSIG_MASK)  \
						>> D11TXSTS_TG_GE129_LSIG_SHIFT)

/* s3 */
#define D11TXSTS_TG_GE129_CMNINFOP2_MASK	0x0000FFFF	// Common Info Bytes 2-3
#define D11TXSTS_TG_GE129_CMNINFOP2_SHIFT	0
#define D11TXSTS_TG_GE129_TRIGBW_MASK		0x0000000C
#define D11TXSTS_TG_GE129_TRIGBW_SHIFT		2
#define D11TXSTS_TG_GE129_CMNINFOP3_MASK	0xFFFF0000	// Common Info Byte 4-5
#define D11TXSTS_TG_GE129_CMNINFOP3_SHIFT	16

#define D11TXSTS_TG_GE129_CMNINFOP2(txsts)	\
	(((txsts)->sw.s3 & D11TXSTS_TG_GE129_CMNINFOP2_MASK) >>	D11TXSTS_TG_GE129_CMNINFOP2_SHIFT)
#define D11TXSTS_TG_GE129_TRIGBW(txsts)		\
	(((txsts)->sw.s3 & D11TXSTS_TG_GE129_TRIGBW_MASK) >> D11TXSTS_TG_GE129_TRIGBW_SHIFT)
#define D11TXSTS_TG_GE129_CMNINFOP3(txsts)	\
	(((txsts)->sw.s3 & D11TXSTS_TG_GE129_CMNINFOP3_MASK) >>	D11TXSTS_TG_GE129_CMNINFOP3_SHIFT)

/* s4 */
#define D11TXSTS_TG_GE129_USRINFOP1_MASK	0x0000FFFF		// User info Bytes 0-1
#define D11TXSTS_TG_GE129_USRINFOP1_SHIFT	0
#define D11TXSTS_TG_GE129_USRINFOP2_MASK	0xFFFF0000		// User info Bytes 2-3
#define D11TXSTS_TG_GE129_USRINFOP2_SHIFT	16
#define D11TXSTS_TG_GE129_AID_MASK		0x00000FFF
#define D11TXSTS_TG_GE129_AID_SHIFT		0
#define D11TXSTS_TG_GE129_RUALLOCLSB_MASK	0x00001000
#define D11TXSTS_TG_GE129_RUALLOCLSB_SHIFT	12
#define D11TXSTS_TG_GE129_RUIDX_MASK		0x000FE000
#define D11TXSTS_TG_GE129_RUIDX_SHIFT		13
#define D11TXSTS_TG_GE129_MCS_MASK		0x01E00000
#define D11TXSTS_TG_GE129_MCS_SHIFT		21
#define D11TXSTS_TG_GE129_NSS_MASK		0x60000000
#define D11TXSTS_TG_GE129_NSS_SHIFT		29

#define D11TXSTS_TG_GE129_USRINFOP1(txsts)	\
	(((txsts)->sw.s4 & D11TXSTS_TG_GE129_USRINFOP1_MASK) >> D11TXSTS_TG_GE129_USRINFOP1_SHIFT)
#define D11TXSTS_TG_GE129_USRINFOP2(txsts)	\
	(((txsts)->sw.s4 & D11TXSTS_TG_GE129_USRINFOP2_MASK) >> D11TXSTS_TG_GE129_USRINFOP2_SHIFT)
#define D11TXSTS_TG_GE129_AID(txsts)		\
	(((txsts)->sw.s4 & D11TXSTS_TG_GE129_AID_MASK) >> D11TXSTS_TG_GE129_AID_SHIFT)
#define D11TXSTS_TG_GE129_RUALLOCLSB(txsts)	\
	(((txsts)->sw.s4 & D11TXSTS_TG_GE129_RUALLOCLSB_MASK) >> D11TXSTS_TG_GE129_RUALLOCLSB_SHIFT)
#define D11TXSTS_TG_GE129_RUIDX(txsts)		\
	(((txsts)->sw.s4 & D11TXSTS_TG_GE129_RUIDX_MASK) >> D11TXSTS_TG_GE129_RUIDX_SHIFT)
#define D11TXSTS_TG_GE129_MCS(txsts)		\
	(((txsts)->sw.s4 & D11TXSTS_TG_GE129_MCS_MASK) >> D11TXSTS_TG_GE129_MCS_SHIFT)
#define D11TXSTS_TG_GE129_NSS(txsts)		\
	(((txsts)->sw.s4 & D11TXSTS_TG_GE129_NSS_MASK) >> D11TXSTS_TG_GE129_NSS_SHIFT)

/* second package */
/* s5 */
#define D11TXSTS_TG_GE129_ULMM_MASK		0x00000004
#define D11TXSTS_TG_GE129_ULMM_SHIFT		2
#define D11TXSTS_TG_GE129_LAST_MASK		0x00000008
#define D11TXSTS_TG_GE129_LAST_SHIFT		3
#define D11TXSTS_TG_GE129_LFIFOCNT_MASK		0x0000FFF0
#define D11TXSTS_TG_GE129_LFIFOCNT_SHIFT	4
#define D11TXSTS_TG_GE129_GDFCSCNT_MASK		0x01FF0000
#define D11TXSTS_TG_GE129_GDFCSCNT_SHIFT	16
#define D11TXSTS_TG_GE129_RATEEPOCH_MASK	0x0E000000
#define D11TXSTS_TG_GE129_RATEEPOCH_SHIFT	25
#define D11TXSTS_TG_GE129_SP_MASK		0x10000000
#define D11TXSTS_TG_GE129_SP_SHIFT		28
#define D11TXSTS_TG_GE129_MCSOVRD_MASK		0x20000000
#define D11TXSTS_TG_GE129_MCSOVRD_SHIFT		29

#define D11TXSTS_TG_GE129_ULMM(txsts)		\
	(((txsts)->sw.s5 & D11TXSTS_TG_GE129_ULMM_MASK) >> D11TXSTS_TG_GE129_ULMM_SHIFT)
#define D11TXSTS_TG_GE129_LAST(txsts)		\
	(((txsts)->sw.s5 & D11TXSTS_TG_GE129_LAST_MASK) >> D11TXSTS_TG_GE129_LAST_SHIFT)
#define D11TXSTS_TG_GE129_LFIFOCNT(txsts)	\
	(((txsts)->sw.s5 & D11TXSTS_TG_GE129_LFIFOCNT_MASK) >> D11TXSTS_TG_GE129_LFIFOCNT_SHIFT)
#define D11TXSTS_TG_GE129_GDFCSCNT(txsts)	\
	(((txsts)->sw.s5 & D11TXSTS_TG_GE129_GDFCSCNT_MASK) >> D11TXSTS_TG_GE129_GDFCSCNT_SHIFT)
#define D11TXSTS_TG_GE129_RATEEPOCH(txsts)	\
	(((txsts)->sw.s5 & D11TXSTS_TG_GE129_RATEEPOCH_MASK) >> D11TXSTS_TG_GE129_RATEEPOCH_SHIFT)
#define D11TXSTS_TG_GE129_SP(txsts)		\
	(((txsts)->sw.s5 & D11TXSTS_TG_GE129_SP_MASK) >> D11TXSTS_TG_GE129_SP_SHIFT)
#define D11TXSTS_TG_GE129_MCSOVRD(txsts)	\
	(((txsts)->sw.s5 & D11TXSTS_TG_GE129_MCSOVRD_MASK) >> D11TXSTS_TG_GE129_MCSOVRD_SHIFT)

/* s6 */
#define D11TXSTS_TG_GE129_AGGLEN_MASK		0x00FFFFFF
#define D11TXSTS_TG_GE129_AGGLEN_SHIFT		0
#define D11TXSTS_TG_GE129_QNCNT_MASK		0xFF000000
#define D11TXSTS_TG_GE129_QNCNT_SHIFT		24

#define D11TXSTS_TG_GE129_AGGLEN(txsts)		(((txsts)->sw.s6 & D11TXSTS_TG_GE129_AGGLEN_MASK) \
						>> D11TXSTS_TG_GE129_AGGLEN_SHIFT)
#define D11TXSTS_TG_GE129_QNCNT(txsts)		(((txsts)->sw.s6 & D11TXSTS_TG_GE129_QNCNT_MASK)  \
						>> D11TXSTS_TG_GE129_QNCNT_SHIFT)

/* s7 */
#define D11TXSTS_TG_GE129_QOS_MASK		0x0000FFFF
#define D11TXSTS_TG_GE129_QOS_SHIFT		0
#define D11TXSTS_TG_GE129_USRINFOP3_MASK	0xFFFF0000	// User info Bytes 4-5
#define D11TXSTS_TG_GE129_USRINFOP3_SHIFT	16
#define D11TXSTS_TG_GE129_FID_INFO_MASK		0xFFFF0000	// For TAF UL
#define D11TXSTS_TG_GE129_FID_INFO_SHIFT	16

#define D11TXSTS_TG_GE129_QOS(txsts)		(((txsts)->sw.s7 & D11TXSTS_TG_GE129_QOS_MASK)    \
						>> D11TXSTS_TG_GE129_QOS_SHIFT)
#define D11TXSTS_TG_GE129_USRINFOP3(txsts)	\
	(((txsts)->sw.s7 & D11TXSTS_TG_GE129_USRINFOP3_MASK) >>	D11TXSTS_TG_GE129_USRINFOP3_SHIFT)
/* reuse userinfo3 field for rem KByte reported by ucode */
#define D11TXSTS_TG_GE129_REMKB(txsts)		D11TXSTS_TG_GE129_USRINFOP3(txsts)

#define D11TXSTS_TG_GE129_FID_INFO(txsts)	\
	(((txsts)->sw.s7 & D11TXSTS_TG_GE129_FID_INFO_MASK) >> D11TXSTS_TG_GE129_FID_INFO_SHIFT)

/* s8 */
#define D11TXSTS_TG_GE129_UPH_MASK		0x000000FF
#define D11TXSTS_TG_GE129_UPH_SHIFT		0
#define D11TXSTS_TG_GE129_TXTSFM_MASK		0x0000FF00 /* in the unit of ms */
#define D11TXSTS_TG_GE129_TXTSFM_SHIFT		8
#define D11TXSTS_TG_GE129_PHYRSSI_MASK		0x03FF0000
#define D11TXSTS_TG_GE129_PHYRSSI_SHIFT		16
#define D11TXSTS_TG_GE129_RTIDX_MASK		0x0C000000
#define D11TXSTS_TG_GE129_RTIDX_SHIFT		26
#define D11TXSTS_TG_GE129_TXCNT_MASK		0xF0000000
#define D11TXSTS_TG_GE129_TXCNT_SHIFT		28

#define D11TXSTS_TG_GE129_UPH(txsts)		(((txsts)->sw.s8 & D11TXSTS_TG_GE129_UPH_MASK)    \
						>> D11TXSTS_TG_GE129_UPH_SHIFT)
#define D11TXSTS_TG_GE129_TXTSFM(txsts)		(((txsts)->sw.s8 & D11TXSTS_TG_GE129_TXTSFM_MASK) \
						>> D11TXSTS_TG_GE129_TXTSFM_SHIFT)
#define D11TXSTS_TG_GE129_PHYRSSI(txsts)	(((txsts)->sw.s8 & D11TXSTS_TG_GE129_PHYRSSI_MASK)\
						>> D11TXSTS_TG_GE129_PHYRSSI_SHIFT)
#define D11TXSTS_TG_GE129_RTIDX(txsts)		(((txsts)->sw.s8 & D11TXSTS_TG_GE129_RTIDX_MASK)  \
						>> D11TXSTS_TG_GE129_RTIDX_SHIFT)
#define D11TXSTS_TG_GE129_TXCNT(txsts)		(((txsts)->sw.s8 & D11TXSTS_TG_GE129_TXCNT_MASK)  \
						>> D11TXSTS_TG_GE129_TXCNT_SHIFT)

/* ------------- Trigger Status definitions for corerev >=130  ------ */

/* S2 */
#define D11TXSTS_TG_GE130_RTIDX_MASK		0x00030000
#define D11TXSTS_TG_GE130_RTIDX_SHIFT		16
#define D11TXSTS_TG_GE130_RATEEPOCH_MASK	0x001C0000
#define D11TXSTS_TG_GE130_RATEEPOCH_SHIFT	18
#define D11TXSTS_TG_GE130_LAST_MASK		0x00200000
#define D11TXSTS_TG_GE130_LAST_SHIFT		21
#define D11TXSTS_TG_GE130_ULMM_MASK		0x00400000
#define D11TXSTS_TG_GE130_ULMM_SHIFT		22
#define D11TXSTS_TG_GE130_MCSOVRD_MASK		0x00800000
#define D11TXSTS_TG_GE130_MCSOVRD_SHIFT		23
#define D11TXSTS_TG_GE130_TXCNT_MASK		0x7F000000
#define D11TXSTS_TG_GE130_TXCNT_SHIFT		24
#define D11TXSTS_TG_GE130_SP_MASK		0x80000000
#define D11TXSTS_TG_GE130_SP_SHIFT		31

#define D11TXSTS_TG_GE130_RTIDX(txsts)		(((txsts)->sw.s2 & D11TXSTS_TG_GE130_RTIDX_MASK) \
						>> D11TXSTS_TG_GE130_RTIDX_SHIFT)
#define D11TXSTS_TG_GE130_RATEEPOCH(txsts)	\
	(((txsts)->sw.s2 & D11TXSTS_TG_GE130_RATEEPOCH_MASK) >> D11TXSTS_TG_GE130_RATEEPOCH_SHIFT)
#define D11TXSTS_TG_GE130_LAST(txsts)		(((txsts)->sw.s2 & D11TXSTS_TG_GE130_LAST_MASK) \
						>> D11TXSTS_TG_GE130_LAST_SHIFT)
#define D11TXSTS_TG_GE130_ULMM(txsts)		(((txsts)->sw.s2 & D11TXSTS_TG_GE130_ULMM_MASK) \
						>> D11TXSTS_TG_GE130_ULMM_SHIFT)
#define D11TXSTS_TG_GE130_MCSOVRD(txsts)	(((txsts)->sw.s2 & D11TXSTS_TG_GE130_MCSOVRD_MASK) \
						>> D11TXSTS_TG_GE130_MCSOVRD_SHIFT)
#define D11TXSTS_TG_GE130_TXCNT(txsts)		(((txsts)->sw.s2 & D11TXSTS_TG_GE130_TXCNT_MASK) \
						>> D11TXSTS_TG_GE130_TXCNT_SHIFT)
#define D11TXSTS_TG_GE130_SP(txsts)		(((txsts)->sw.s2 & D11TXSTS_TG_GE130_SP_MASK)	\
						>> D11TXSTS_TG_GE130_SP_SHIFT)

/* S3 */
#define D11TXSTS_TG_GE130_LFIFOCNT_MASK		0x0000FFFF
#define D11TXSTS_TG_GE130_LFIFOCNT_SHIFT	0
#define D11TXSTS_TG_GE130_GDFCSCNT_MASK		0xFFFF0000
#define D11TXSTS_TG_GE130_GDFCSCNT_SHIFT	16

#define D11TXSTS_TG_GE130_LFIFOCNT(txsts)	(((txsts)->sw.s3 & D11TXSTS_TG_GE130_LFIFOCNT_MASK)\
						>> D11TXSTS_TG_GE130_LFIFOCNT_SHIFT)
#define D11TXSTS_TG_GE130_GDFCSCNT(txsts)	(((txsts)->sw.s3 & D11TXSTS_TG_GE130_GDFCSCNT_MASK)\
						>> D11TXSTS_TG_GE130_GDFCSCNT_SHIFT)

/* S4 */
#define	D11TXSTS_TG_GE130_AGGLEN_MASK		0xFFFFFFFF
#define	D11TXSTS_TG_GE130_AGGLEN_SHIFT		0

#define D11TXSTS_TG_GE130_AGGLEN(txsts)		((txsts)->sw.s4 & D11TXSTS_TG_GE130_AGGLEN_MASK)\
						>> D11TXSTS_TG_GE130_AGGLEN_SHIFT

/* S5 */
#define D11TXSTS_TG_GE130_QOS_MASK		0x0000FFFF
#define D11TXSTS_TG_GE130_QOS_SHIFT		0
#define D11TXSTS_TG_GE130_UPH_MASK		0xFFFF0000
#define D11TXSTS_TG_GE130_UPH_SHIFT		16

#define D11TXSTS_TG_GE130_QOS(txsts)		(((txsts)->sw.s5 & D11TXSTS_TG_GE130_QOS_MASK) >> \
						D11TXSTS_TG_GE130_QOS_SHIFT)
#define D11TXSTS_TG_GE130_UPH(txsts)		(((txsts)->sw.s5 & D11TXSTS_TG_GE130_UPH_MASK) >> \
						D11TXSTS_TG_GE130_UPH_SHIFT)
/* S6 */
#define D11TXSTS_TG_GE130_QNCNT_MASK		0x0000FFFF
#define D11TXSTS_TG_GE130_QNCNT_SHIFT		0
#define D11TXSTS_TG_GE130_MUSNRRSSI_MASK	0xFFFF0000
#define D11TXSTS_TG_GE130_MUSNRRSSI_SHIFT	16
#define D11TXSTS_TG_GE130_PHYRSSI_MASK		0x03FF0000
#define D11TXSTS_TG_GE130_PHYRSSI_SHIFT		16
#define D11TXSTS_TG_GE130_MUSNR_MASK		0xFC000000
#define D11TXSTS_TG_GE130_MUSNR_SHIFT		26

#define D11TXSTS_TG_GE130_QNCNT(txsts)		(((txsts)->sw.s6 & D11TXSTS_TG_GE130_QNCNT_MASK) \
						>> D11TXSTS_TG_GE130_QNCNT_SHIFT)
#define D11TXSTS_TG_GE130_MUSNRRSSI(txsts)	(((txsts)->sw.s6 &			\
						D11TXSTS_TG_GE130_MUSNRRSSI_MASK)	\
						>> D11TXSTS_TG_GE130_MUSNRRSSI_SHIFT)
#define D11TXSTS_TG_GE130_PHYRSSI(txsts)	(((txsts)->sw.s6 & D11TXSTS_TG_GE130_PHYRSSI_MASK) \
						>> D11TXSTS_TG_GE130_PHYRSSI_SHIFT)
#define D11TXSTS_TG_GE130_MUSNR(txsts)		(((txsts)->sw.s6 & D11TXSTS_TG_GE130_MUSNR_MASK) \
						>> D11TXSTS_TG_GE130_MUSNR_SHIFT)

/* S7 */
#define D11TXSTS_TG_GE130_FID_INFO_MASK		0x0000FFFF	// FID info and stop reason
#define D11TXSTS_TG_GE130_FID_INFO_SHIFT	0

#define D11TXSTS_TG_GE130_FID_INFO(txsts)	(((txsts)->sw.s7 &				\
						D11TXSTS_TG_GE130_FID_INFO_MASK)		\
						>> D11TXSTS_TG_GE130_FID_INFO_SHIFT)

#define D11TXSTS_TG_GE130_MU1RATE_MASK		0xFFFF0000	// txdur
#define D11TXSTS_TG_GE130_MU1RATE_SHIFT		16

#define D11TXSTS_TG_GE130_MU1RATE(txsts)	(((txsts)->sw.s7 &				\
						D11TXSTS_TG_GE130_MU1RATE_MASK)		\
						>> D11TXSTS_TG_GE130_MU1RATE_SHIFT)

/* S8 */
#define D11TXSTS_TG_GE130_AID_MASK		0x00000FFF	// AMT index
#define D11TXSTS_TG_GE130_AID_SHIFT		0
#define	D11TXSTS_TG_GE130_MUSNRADJ_MASK		0xFFFF0000
#define	D11TXSTS_TG_GE130_MUSNRADJ_SHIFT	16

#define D11TXSTS_TG_GE130_AID(txsts)		(((txsts)->sw.s8 & D11TXSTS_TG_GE130_AID_MASK) \
						>> D11TXSTS_TG_GE130_AID_SHIFT)
#define D11TXSTS_TG_GE130_MUSNRADJ(txsts)	((txsts)->sw.s8 & D11TXSTS_TG_GE130_MUSNRADJ_MASK) \
						>> D11TXSTS_TG_GE130_MUSNRADJ_SHIFT

/* S9 */
#define D11TXSTS_TG_GE130_CMNINFOP1_MASK	0x0000FFFF	// Common Info Bytes 0-1
#define D11TXSTS_TG_GE130_CMNINFOP1_SHIFT	0
#define D11TXSTS_TG_GE130_TYPE_MASK		0x0000000F
#define D11TXSTS_TG_GE130_TYPE_SHIFT		0
#define D11TXSTS_TG_GE130_LSIG_MASK		0x0000FFF0
#define D11TXSTS_TG_GE130_LSIG_SHIFT		4
#define D11TXSTS_TG_GE130_CMNINFOP2_MASK	0xFFFF0000	// Common Info Bytes 2-3
#define D11TXSTS_TG_GE130_CMNINFOP2_SHIFT	16
#define D11TXSTS_TG_GE130_TRIGBW_MASK		0x000C0000
#define D11TXSTS_TG_GE130_TRIGBW_SHIFT		18

#define D11TXSTS_TG_GE130_CMNINFOP1(txsts)	\
	(((txsts)->sw.s9 & D11TXSTS_TG_GE130_CMNINFOP1_MASK) >> D11TXSTS_TG_GE130_CMNINFOP1_SHIFT)
#define D11TXSTS_TG_GE130_TYPE(txsts)		(((txsts)->sw.s9 & D11TXSTS_TG_GE130_TYPE_MASK) \
						>> D11TXSTS_TG_GE130_TYPE_SHIFT)
#define D11TXSTS_TG_GE130_LSIG(txsts)		(((txsts)->sw.s9 & D11TXSTS_TG_GE130_LSIG_MASK) \
						>> D11TXSTS_TG_GE130_LSIG_SHIFT)

#define D11TXSTS_TG_GE130_CMNINFOP2(txsts)	\
	(((txsts)->sw.s9 & D11TXSTS_TG_GE130_CMNINFOP2_MASK) >> D11TXSTS_TG_GE130_CMNINFOP2_SHIFT)
#define D11TXSTS_TG_GE130_TRIGBW(txsts)		(((txsts)->sw.s9 & D11TXSTS_TG_GE130_TRIGBW_MASK) \
						>> D11TXSTS_TG_GE130_TRIGBW_SHIFT)

/* S10 */
#define D11TXSTS_TG_GE130_CMNINFOP3_MASK	0x0000FFFF	// Common Info Bytes 4-5
#define D11TXSTS_TG_GE130_CMNINFOP3_SHIFT	0
#define D11TXSTS_TG_GE130_CMNINFOP4_MASK	0xFFFF0000	// Common Info Bytes 6-7
#define D11TXSTS_TG_GE130_CMNINFOP4_SHIFT	16
#define D11TXSTS_TG_GE130_CMNINFOP_P160_MASK	0x00400000	// HE/EHT P160, 1: HE, 0: EHT
#define D11TXSTS_TG_GE130_CMNINFOP_P160_SHIFT	22

#define D11TXSTS_TG_GE130_CMNINFOP3(txsts)	\
	(((txsts)->sw.s10 & D11TXSTS_TG_GE130_CMNINFOP3_MASK) >> D11TXSTS_TG_GE130_CMNINFOP3_SHIFT)
#define D11TXSTS_TG_GE130_CMNINFOP4(txsts)	\
	(((txsts)->sw.s10 & D11TXSTS_TG_GE130_CMNINFOP4_MASK) >> D11TXSTS_TG_GE130_CMNINFOP4_SHIFT)
#define D11TXSTS_TG_GE130_CMNINFO_P160(txsts)	\
	(((txsts)->sw.s10 & D11TXSTS_TG_GE130_CMNINFOP_P160_MASK)	\
	 >> D11TXSTS_TG_GE130_CMNINFOP_P160_SHIFT)

/* S12 */
#define D11TXSTS_TG_GE130_USRINFOP3_MASK	0xFFFF0000	// User Info Bytes 4-5
#define D11TXSTS_TG_GE130_USRINFOP3_SHIFT	16

#define D11TXSTS_TG_GE130_USRINFOP3(txsts)	\
	(((txsts)->sw.s12 & D11TXSTS_TG_GE130_USRINFOP3_MASK) >> D11TXSTS_TG_GE130_USRINFOP3_SHIFT)

#define D11TXSTS_TG_GE130_PS160_MASK		0x00800000
#define D11TXSTS_TG_GE130_PS160_SHIFT		23

#define D11TXSTS_TG_GE130_PS160(txsts)	\
	(((txsts)->sw.s12 & D11TXSTS_TG_GE130_PS160_MASK) >> D11TXSTS_TG_GE130_PS160_SHIFT)

/* S13 */
#define D11TXSTS_TG_GE130_USRINFOP1_MASK	0x0000FFFF	// User Info Bytes 0-1
#define D11TXSTS_TG_GE130_USRINFOP1_SHIFT	0
#define D11TXSTS_TG_GE130_USRINFOP2_MASK	0xFFFF0000	// User Info Bytes 2-3
#define D11TXSTS_TG_GE130_USRINFOP2_SHIFT	16

#define D11TXSTS_TG_GE130_USRINFOP1(txsts)	\
	(((txsts)->sw.s13 & D11TXSTS_TG_GE130_USRINFOP1_MASK) >> D11TXSTS_TG_GE130_USRINFOP1_SHIFT)
#define D11TXSTS_TG_GE130_USRINFOP2(txsts)	\
	(((txsts)->sw.s13 & D11TXSTS_TG_GE130_USRINFOP2_MASK) >> D11TXSTS_TG_GE130_USRINFOP2_SHIFT)

#define D11TXSTS_TG_GE130_RUALLOCLSB_MASK	0x00001000
#define D11TXSTS_TG_GE130_RUALLOCLSB_SHIFT	12
#define D11TXSTS_TG_GE130_RUIDX_MASK		0x000FE000
#define D11TXSTS_TG_GE130_RUIDX_SHIFT		13
#define D11TXSTS_TG_GE130_LDPC_MASK		0x00100000
#define D11TXSTS_TG_GE130_LDPC_SHIFT		20
#define D11TXSTS_TG_GE130_MCS_MASK		0x01E00000
#define D11TXSTS_TG_GE130_MCS_SHIFT		21
#define D11TXSTS_TG_GE130_NSS_MASK		0x60000000
#define D11TXSTS_TG_GE130_NSS_SHIFT		29
#define D11TXSTS_TG_GE130_NSS_EHT_MASK		0xC0000000
#define D11TXSTS_TG_GE130_NSS_EHT_SHIFT		30

#define D11TXSTS_TG_GE130_RUALLOCLSB(txsts)				\
	(((txsts)->sw.s13 & D11TXSTS_TG_GE130_RUALLOCLSB_MASK) >>	\
	D11TXSTS_TG_GE130_RUALLOCLSB_SHIFT)
#define D11TXSTS_TG_GE130_RUIDX(txsts)		(((txsts)->sw.s13 & D11TXSTS_TG_GE130_RUIDX_MASK) \
						>> D11TXSTS_TG_GE130_RUIDX_SHIFT)
#define D11TXSTS_TG_GE130_LDPC(txsts)		(((txsts)->sw.s13 & D11TXSTS_TG_GE130_LDPC_MASK) \
						>> D11TXSTS_TG_GE130_LDPC_SHIFT)
#define D11TXSTS_TG_GE130_MCS(txsts)		(((txsts)->sw.s13 & D11TXSTS_TG_GE130_MCS_MASK) \
						>> D11TXSTS_TG_GE130_MCS_SHIFT)
#define D11TXSTS_TG_GE130_NSS(txsts)		(((txsts)->sw.s13 & D11TXSTS_TG_GE130_NSS_MASK) \
						>> D11TXSTS_TG_GE130_NSS_SHIFT)
#define D11TXSTS_TG_GE130_NSS_EHT(txsts)	\
	(((txsts)->sw.s13 & D11TXSTS_TG_GE130_NSS_EHT_MASK) \
	>> D11TXSTS_TG_GE130_NSS_EHT_SHIFT)

/* S14 */
/* this is datarate.psr_ma (PSRMA) for TAF UL 0 */
#define D11TXSTS_TG_GE130_REMKB_MASK		0x0000FFFF	// Remaining buffer or airtype
#define D11TXSTS_TG_GE130_REMKB_SHIFT		0
/* this is datarate.nsyms_pad_ma (NSYMSPMA) for TAF UL 0 */
#define D11TXSTS_TG_GE130_NEW_REM_AIRTIME_MASK	0xFFFF0000	// projected new rem byte count
#define D11TXSTS_TG_GE130_NEW_REM_AIRTIME_SHIFT	16

#define D11TXSTS_TG_GE130_REMKB(txsts)		(((txsts)->sw.s14 & D11TXSTS_TG_GE130_REMKB_MASK) \
						>> D11TXSTS_TG_GE130_REMKB_SHIFT)
#define D11TXSTS_TG_GE130_NEW_REM_AIRTIME(txsts) \
	(((txsts)->sw.s14 & D11TXSTS_TG_GE130_NEW_REM_AIRTIME_MASK) >> \
	D11TXSTS_TG_GE130_NEW_REM_AIRTIME_SHIFT)

/* S15 */
#define D11TXSTS_TG_GE130_ORDERSEQ_MASK		0x0000FFFF	// User scheduling order_seq
#define D11TXSTS_TG_GE130_ORDERSEQ_SHIFT		0
#define D11TXSTS_TG_GE130_TAGID_MASK		0x00FF0000
#define D11TXSTS_TG_GE130_TAGID_SHIFT		16
#define	D11TXSTS_TG_GE130_POLLSEQ_MASK		0x1F000000
#define	D11TXSTS_TG_GE130_POLLSEQ_SHIFT		24
#define	D11TXSTS_TG_GE130_ULMU1RSN_MASK		0xE0000000
#define	D11TXSTS_TG_GE130_ULMU1RSN_SHIFT	29

#define D11TXSTS_TG_GE130_ORDERSEQ(txsts) \
	(((txsts)->sw.s15 & D11TXSTS_TG_GE130_ORDERSEQ_MASK) >> D11TXSTS_TG_GE130_ORDERSEQ_SHIFT)
#define D11TXSTS_TG_GE130_TAGID(txsts) \
	(((txsts)->sw.s15 & D11TXSTS_TG_GE130_TAGID_MASK) >> D11TXSTS_TG_GE130_TAGID_SHIFT)
#define D11TXSTS_TG_GE130_POLLSEQ(txsts) \
	(((txsts)->sw.s15 & D11TXSTS_TG_GE130_POLLSEQ_MASK) >> D11TXSTS_TG_GE130_POLLSEQ_SHIFT)
#define D11TXSTS_TG_GE130_ULMU1RSN(txsts) \
	(((txsts)->sw.s15 & D11TXSTS_TG_GE130_ULMU1RSN_MASK) >> D11TXSTS_TG_GE130_ULMU1RSN_SHIFT)

/* S16 */
/* this is datarate.rem_bits for TAF UL 0 */
#define D11TXSTS_TG_GE130_NEW_REM_QLEN_MASK	0xFFFFFFFF
#define D11TXSTS_TG_GE130_NEW_REM_QLEN_SHIFT	0

#define D11TXSTS_TG_GE130_NEW_REM_QLEN(txsts) \
	(((txsts)->sw.s16 & D11TXSTS_TG_GE130_NEW_REM_QLEN_MASK) >> \
	D11TXSTS_TG_GE130_NEW_REM_QLEN_SHIFT)

/* S17 */
#define D11TXSTS_TG_GE130_TXTSF(txsts)		((txsts)->sw.s17) /* Trigger Tx timestamp */

/* S18 */
#define D11TXSTS_TG_GE130_ASR_MASK		0x1		/* bit 0 indicates ASR */
#define D11TXSTS_TG_GE130_ISASR(txsts)		((txsts)->sw.s18 & D11TXSTS_TG_GE130_ASR_MASK)
#define D11TXSTS_TG_GE130_S18(txsts)		((txsts)->sw.s18)

/* S19 */
#define D11TXSTS_TG_GE130_NDBPS_MASK		0xFFFFFFFF
#define D11TXSTS_TG_GE130_NDBPS_SHIFT		0
#define D11TXSTS_TG_GE130_NDBPS(txsts)		(((txsts)->sw.s19 & D11TXSTS_TG_GE130_NDBPS_MASK) \
						>> D11TXSTS_TG_GE130_NDBPS_SHIFT)

/* --------------- Corerev Independent UL Trigger Status Accessors ----------------------- */

#define D11TXSTS_TG_FRAMEID_TRIGGERTP		0xFF
#define D11TXSTS_IS_TRIGGERTP(rev, txsts)	\
	(D11TXSTS_TG_FRAMEID(rev, txsts) == D11TXSTS_TG_FRAMEID_TRIGGERTP)

#define D11TXSTS_TG_USRIDX(rev, txsts)		D11TXSTS_TG_GE129_USRIDX(txsts)
#define D11TXSTS_TG_NUSR(rev, txsts)		D11TXSTS_TG_GE129_NUSR(txsts)
#define D11TXSTS_TG_FRAMEID(rev, txsts)		D11TXSTS_TG_GE129_FRAMEID(txsts)
#define D11TXSTS_TG_SEQ(rev, txsts)		D11TXSTS_TG_GE129_SEQ(txsts)
#define D11TXSTS_TG_GDRSP(rev, txsts)		D11TXSTS_TG_GE129_GDRSP(txsts)

#define D11TXSTS_TG_MUSNRADJ(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_MUSNRADJ(txsts) : 0)
#define D11TXSTS_TG_CMNINFOP1(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_CMNINFOP1(txsts) : \
	D11TXSTS_TG_GE129_CMNINFOP1(txsts))
#define D11TXSTS_TG_TYPE(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_TYPE(txsts) : D11TXSTS_TG_GE129_TYPE(txsts))
#define D11TXSTS_TG_LSIG(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_LSIG(txsts) : D11TXSTS_TG_GE129_LSIG(txsts))

#define D11TXSTS_TG_CMNINFOP2(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_CMNINFOP2(txsts) : \
	D11TXSTS_TG_GE129_CMNINFOP2(txsts))
#define D11TXSTS_TG_TRIGBW(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_TRIGBW(txsts) : D11TXSTS_TG_GE129_TRIGBW(txsts))
#define D11TXSTS_TG_CMNINFOP3(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_CMNINFOP3(txsts) : \
	D11TXSTS_TG_GE129_CMNINFOP3(txsts))
#define D11TXSTS_TG_IS_EHT(rev, txsts)	\
	(D11REV_GE(rev, 130) ? !D11TXSTS_TG_GE130_CMNINFO_P160(txsts) : 0)
/* Applicable only for rev >= 130 */
#define D11TXSTS_TG_CMNINFOP4(rev, txsts)	D11TXSTS_TG_GE130_CMNINFOP4(txsts)

#define D11TXSTS_TG_USRINFOP1(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_USRINFOP1(txsts) : \
	D11TXSTS_TG_GE129_USRINFOP1(txsts))
#define D11TXSTS_TG_USRINFOP2(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_USRINFOP2(txsts) : \
	D11TXSTS_TG_GE129_USRINFOP2(txsts))
#define D11TXSTS_TG_AID(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_AID(txsts) : D11TXSTS_TG_GE129_AID(txsts))
#define D11TXSTS_TG_RUALLOCLSB(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_RUALLOCLSB(txsts) : \
	D11TXSTS_TG_GE129_RUALLOCLSB(txsts))
#define D11TXSTS_TG_RUIDX(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_RUIDX(txsts) : D11TXSTS_TG_GE129_RUIDX(txsts))
#define D11TXSTS_TG_MCS(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_MCS(txsts) : D11TXSTS_TG_GE129_MCS(txsts))
#define D11TXSTS_TG_NSS(rev, txsts)		\
	(D11REV_GE(rev, 130) ? (D11TXSTS_TG_IS_EHT(rev, txsts) ? \
		D11TXSTS_TG_GE130_NSS_EHT(txsts) : D11TXSTS_TG_GE130_NSS(txsts)) : \
		D11TXSTS_TG_GE129_NSS(txsts))

#define D11TXSTS_TG_ULMM(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_ULMM(txsts) : D11TXSTS_TG_GE129_ULMM(txsts))
#define D11TXSTS_TG_LAST(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_LAST(txsts) : D11TXSTS_TG_GE129_LAST(txsts))
#define D11TXSTS_TG_LFIFOCNT(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_LFIFOCNT(txsts) : \
	D11TXSTS_TG_GE129_LFIFOCNT(txsts))
#define D11TXSTS_TG_GDFCSCNT(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_GDFCSCNT(txsts) : \
	D11TXSTS_TG_GE129_GDFCSCNT(txsts))
#define D11TXSTS_TG_RATEEPOCH(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_RATEEPOCH(txsts) : \
	D11TXSTS_TG_GE129_RATEEPOCH(txsts))
#define D11TXSTS_TG_IS_SP(rev, txsts)		\
	((D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_SP(txsts) : \
	D11TXSTS_TG_GE129_SP(txsts)) ? TRUE : FALSE)
#define D11TXSTS_TG_IS_MCSOVRD(rev, txsts)		\
	((D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_MCSOVRD(txsts) : \
	D11TXSTS_TG_GE129_MCSOVRD(txsts)) ? TRUE: FALSE)

#define D11TXSTS_TG_AGGLEN(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_AGGLEN(txsts) : D11TXSTS_TG_GE129_AGGLEN(txsts))
#define D11TXSTS_TG_QNCNT(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_QNCNT(txsts) : D11TXSTS_TG_GE129_QNCNT(txsts))

#define D11TXSTS_TG_QOS(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_QOS(txsts) : D11TXSTS_TG_GE129_QOS(txsts))
#define D11TXSTS_TG_USRINFOP3(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_USRINFOP3(txsts) : \
	D11TXSTS_TG_GE129_USRINFOP3(txsts))
#define D11TXSTS_TG_REMKB(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_REMKB(txsts) : D11TXSTS_TG_GE129_REMKB(txsts))
#define D11TXSTS_TG_ORDERSEQ(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_ORDERSEQ(txsts) : 0)
#define D11TXSTS_TG_FID_INFO(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_FID_INFO(txsts) : \
	D11TXSTS_TG_GE129_FID_INFO(txsts))
#define D11TXSTS_TG_MU1RATE(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_MU1RATE(txsts) : 0)

#define D11TXSTS_TG_UPH(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_UPH(txsts) : D11TXSTS_TG_GE129_UPH(txsts))

#define D11TXSTS_TG_MUSNRRSSI(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_MUSNRRSSI(txsts) :\
	D11TXSTS_TG_GE129_PHYRSSI(txsts))
#define D11TXSTS_TG_PHYRSSI(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_PHYRSSI(txsts) : D11TXSTS_TG_GE129_PHYRSSI(txsts))
#define D11TXSTS_TG_RTIDX(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_RTIDX(txsts) : D11TXSTS_TG_GE129_RTIDX(txsts))
#define D11TXSTS_TG_TXCNT(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_TXCNT(txsts) : D11TXSTS_TG_GE129_TXCNT(txsts))

#define D11TXSTS_TG_NEW_REM_AIRTIME(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_NEW_REM_AIRTIME(txsts) : 0)
#define D11TXSTS_TG_TAGID(rev, txsts)	\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_TAGID(txsts) : 0)
#define D11TXSTS_TG_POLLSEQ(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_POLLSEQ(txsts) : 0)
#define D11TXSTS_TG_ULMU1RSN(rev, txsts)		\
	(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_ULMU1RSN(txsts) : 0)

#define D11TXSTS_TG_NEW_REM_QLEN(rev, txsts)	\
		(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_NEW_REM_QLEN(txsts) : 0)
/* in the unit of us */
#define D11TXSTS_TG_TXTSF(rev, txsts)	\
		(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_TXTSF(txsts) :	\
		(D11TXSTS_TG_GE129_TXTSFM(txsts) * 1000))
/* in the unit of ms */
#define D11TXSTS_TG_TXTSFM(rev, txsts)	\
		(D11REV_GE(rev, 130) ? (D11TXSTS_TG_GE130_TXTSF(txsts) / 1000) :	\
		D11TXSTS_TG_GE129_TXTSFM(txsts))

#define D11TXSTS_TG_ISASR(rev, txsts)	\
		(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_ISASR(txsts) :	0)

#define D11TXSTS_TG_NDBPS(rev, txsts)	\
		(D11REV_GE(rev, 130) ? D11TXSTS_TG_GE130_NDBPS(txsts) : 0)

#define D11TXSTS_TG_DTRNEWBITS		D11TXSTS_TG_NEW_REM_QLEN
#define D11TXSTS_TG_DTRNSYMSPMA		D11TXSTS_TG_NEW_REM_AIRTIME
#define D11TXSTS_TG_DTRPSRMA		D11TXSTS_TG_REMKB
#define D11TXSTS_TG_DTRPEAKAGGN		D11TXSTS_TG_FID_INFO
#define D11TXSTS_TG_DTRPAGGNTM		D11TXSTS_TG_TXDUR

#define PHYRSSI_SIGN_MASK		0x200
#define PHYRSSI_2SCOMPLEMENT		0x400
#define PHYRSSI_2SCOMPLEMENT_SHIFT	10
#define ULMU_PHYRSSI_MAX		((1 << (PHYRSSI_2SCOMPLEMENT_SHIFT - 1)) - 1)

/* within dword byte0-3 */
#define D11TRIGCI_TYPE_MASK	0x0000000f
#define D11TRIGCI_TYPE_SHIFT	0
#define D11TRIGCI_LSIG_MASK	0x0000fff0
#define D11TRIGCI_LSIG_SHIFT	4
#define D11TRIGCI_BW_MASK	0x000c0000
#define D11TRIGCI_BW_SHIFT	18
#define D11TRIGCI_CPLTF_MASK	0x00300000
#define D11TRIGCI_CPLTF_SHIFT	20
#define D11TRIGCI_NLTF_MASK	0x03800000
#define D11TRIGCI_NLTF_SHIFT	23
#define D11TRIGCI_LEXT_MASK	0x08000000
#define D11TRIGCI_LEXT_SHIFT	27
/* within dword byte2-5 */
#define D11TRIGCI_TXPWR_MASK	0x0003f000
#define D11TRIGCI_TXPWR_SHIFT	12
#define D11TRIGCI_PE_MASK	0x001c0000
#define D11TRIGCI_PE_SHIFT	18

#define D11TRIGCI_TYPE(val32)	(((val32) & D11TRIGCI_TYPE_MASK) >> D11TRIGCI_TYPE_SHIFT)
#define D11TRIGCI_LSIG(val32)	(((val32) & D11TRIGCI_LSIG_MASK) >> D11TRIGCI_LSIG_SHIFT)
#define D11TRIGCI_BW(val32)	(((val32) & D11TRIGCI_BW_MASK) >> D11TRIGCI_BW_SHIFT)
#define D11TRIGCI_CPLTF(val32)	(((val32) & D11TRIGCI_CPLTF_MASK) >> D11TRIGCI_CPLTF_SHIFT)
#define D11TRIGCI_NLTF(val32)	(((val32) & D11TRIGCI_NLTF_MASK) >> D11TRIGCI_NLTF_SHIFT)
#define D11TRIGCI_LEXT(val32)	(((val32) & D11TRIGCI_LEXT_MASK) >> D11TRIGCI_LEXT_SHIFT)
#define D11TRIGCI_TXPWR(val32)	(((val32) & D11TRIGCI_TXPWR_MASK) >> D11TRIGCI_TXPWR_SHIFT)
#define D11TRIGCI_PE(val32)	(((val32) & D11TRIGCI_PE_MASK) >> D11TRIGCI_PE_SHIFT)

/* within 16-bit word */
/* w0 */
#define D11TRIGUI_AID_MASK		0x0fff
#define D11TRIGUI_AID_SHIFT		0
#define D11TRIGUI_RUB0_MASK		0x0001000
#define D11TRIGUI_RUB0_SHIFT		12

/* w0-w1 */
#define D11TRIGUI_RU7MSB_MASK		0x000f7000
#define D11TRIGUI_RU7MSB_SHIFT		13
#define D11TRIGUI_HERU_BSZ		8
#define D11TRIGUI_EHTRU_BSZ		9
#define D11TRIGUI_PS2EHTMSB_SHIFT	1
#define D11TRIGUI_BWEXT_MASK		0x00018000
#define D11TRIGUI_BWEXT_SHIFT		15

/* w1 */
#define D11TRIGUI_LDPC_MASK		0x0010
#define D11TRIGUI_LDPC_SHIFT		4
#define D11TRIGUI_MCS_MASK		0x01e0
#define D11TRIGUI_MCS_SHIFT		5
#define D11TRIGUI_DCM_MASK		0x0200
#define D11TRIGUI_DCM_SHIFT		9
#define D11TRIGUI_HENSS_START_MASK	0x1c00
#define D11TRIGUI_HENSS_START_SHIFT	10
#define D11TRIGUI_EHTNSS_START_MASK	0x3c00
#define D11TRIGUI_EHTNSS_START_SHIFT	10
#define D11TRIGUI_HENSS_MASK		0xe000
#define D11TRIGUI_HENSS_SHIFT		13
#define D11TRIGUI_EHTNSS_MASK		0xc000
#define D11TRIGUI_EHTNSS_SHIFT		14

/* w2 */
#define D11TRIGUI_TRSSI_MASK		0x007f
#define D11TRIGUI_TRSSI_SHIFT		0
#define D11TRIGUI_VAR_MASK		0xff00
#define D11TRIGUI_PS_MASK		0x0080
#define D11TRIGUI_PS_SHIFT		7
#define D11TRIGUI_VAR_SHIFT		8

#define D11TRIGUI_EHTRU_MSB(val16)	(((val16) & D11TRIGUI_PS_MASK) << D11TRIGUI_PS2EHTMSB_SHIFT)
#define D11TRIGUI_AID(val16)	(((val16) & D11TRIGUI_AID_MASK) >> D11TRIGUI_AID_SHIFT)
#define D11TRIGUI_RUIDX(val32)	((((val32) & D11TRIGUI_RU7MSB_MASK) >> D11TRIGUI_RU7MSB_SHIFT) \
		| (((val32) & D11TRIGUI_RUB0_MASK) >> (D11TRIGUI_RUB0_SHIFT-D11TRIGUI_HERU_BSZ+1)))
#define D11TRIGUI_BWEXT(val16)	(((val16) & D11TRIGUI_BWEXT_MASK) >> D11TRIGUI_BWEXT_SHIFT)
#define D11TRIGUI_LDPC(val16)	(((val16) & D11TRIGUI_LDPC_MASK) >> D11TRIGUI_LDPC_SHIFT)
#define D11TRIGUI_MCS(val16)	(((val16) & D11TRIGUI_MCS_MASK) >> D11TRIGUI_MCS_SHIFT)
#define D11TRIGUI_DCM(val16)	(((val16) & D11TRIGUI_DCM_MASK) >> D11TRIGUI_DCM_SHIFT)
#define D11TRIGUI_NSS_START(val16, is_eht) ((is_eht) ? \
		(((val16) & D11TRIGUI_EHTNSS_START_MASK) >> D11TRIGUI_EHTNSS_START_SHIFT) : \
		(((val16) & D11TRIGUI_HENSS_START_MASK) >> D11TRIGUI_HENSS_START_SHIFT))
#define D11TRIGUI_NSS(val16, is_eht) ((is_eht) ? \
		(((val16) & D11TRIGUI_EHTNSS_MASK) >> D11TRIGUI_EHTNSS_SHIFT) : \
		(((val16) & D11TRIGUI_HENSS_MASK) >> D11TRIGUI_HENSS_SHIFT))
#define D11TRIGUI_TRSSI(val16)	(((val16) & D11TRIGUI_TRSSI_MASK) >> D11TRIGUI_TRSSI_SHIFT)
#define D11TRIGUI_VAR(val16)	(((val16) & D11TRIGUI_VAR_MASK) >> D11TRIGUI_VAR_SHIFT)

/* AMT - Address Match Table */

/* AMT Attribute bits */
#define AMT_ATTR_VALID			0x8000	/**< Mark the table entry valid */
#define AMT_ATTR_A1			0x0008	/**< Match for A1 */
#define AMT_ATTR_A2			0x0004	/**< Match for A2 */
#define AMT_ATTR_A3			0x0002	/**< Match for A3 */
#define AMT_ATTR_ADDR_MASK		0xF	/**< Address Mask */
#define AMT_ATTR_INCARN_SHIFT		4       /**< Used for SW incarnation */
#define __AMT_ATTR_INCARN_MASK		0x3	/**< used for SW incarnation */
#define AMT_ATTR_INCARN_MASK \
	(__AMT_ATTR_INCARN_MASK << AMT_ATTR_INCARN_SHIFT)

#define SCB_UCODE_STS_AMT_IDX_MASK	0x1FF
#define __SCB_UCODE_STS_AMT_INCARN_MASK	__AMT_ATTR_INCARN_MASK
#define SCB_UCODE_STS_AMT_INCARN_SHIFT   9
#define SCB_UCODE_STS_AMT_INCARN_MASK \
	(__SCB_UCODE_STS_AMT_INCARN_MASK << SCB_UCODE_STS_AMT_INCARN_SHIFT)
#define SCB_UCODE_STS_AMT_INVALID_MASK   (0x1 << 11)

/* AMT Index defines */
#define AMT_SIZE_256			256	/**< number of AMT entries for corerev >= 128 */
#define AMT_SIZE_512			512	/**< number of AMT entries for corerev >= 132 */
#define AMT_IDX_MAC			63	/**< device MAC */
#define AMT_IDX_BSSID			62	/**< BSSID match */

/* AMT size in case of rate link mem */
#define AMT_IDX_SIZE_11AX		AMT_SIZE_256 /* use as reference also for AMT size>256 */

/* TWT schedule blk size */
#define TWT_SCHED_BLK_SIZE		18

/* Reservation of Link mem */
#define AMT_IDX_TWT_RSVD_SIZE		4	/**< TWT uses up to 4 link entries */
#define AMT_IDX_TWT_RSVD_START		(AMT_IDX_SIZE_11AX - AMT_IDX_TWT_RSVD_SIZE)
#define AMT_IDX_MBSS_RSVD_SIZE		WLC_MAXBSSCFG
#define AMT_IDX_MBSS_RSVD_START		(AMT_IDX_SIZE_11AX - AMT_IDX_TWT_RSVD_SIZE - \
						AMT_IDX_MBSS_RSVD_SIZE)

#define AMT_IDX_RSVD_LINK_SIZE		(AMT_IDX_MBSS_RSVD_SIZE + AMT_IDX_TWT_RSVD_SIZE)
#define AMT_IDX_RSVD_LINK_START		(AMT_IDX_SIZE_11AX - AMT_IDX_RSVD_LINK_SIZE)

/* Reservation of Rate mem */
#define AMT_IDX_RSVD_RATE_SIZE		39	/**< reserve upper rate entries for ucode / musched;
						 * these indexes are also used for Virtual BSS RLM
						 * DL OFDMA: 6
						 * UL OFDMA: 32
						 * FTM: 1
						 */
#define AMT_IDX_FTM_RSVD_START		(AMT_IDX_SIZE_11AX - AMT_IDX_RSVD_RATE_SIZE)
#define AMT_IDX_FTM_RSVD_SIZE		1
#define AMT_IDX_ULOFDMA_RSVD_START	(AMT_IDX_FTM_RSVD_START + AMT_IDX_FTM_RSVD_SIZE)
#define AMT_IDX_ULOFDMA_RSVD_SIZE	32
#define AMT_IDX_DLOFDMA_RSVD_START	(AMT_IDX_ULOFDMA_RSVD_START + AMT_IDX_ULOFDMA_RSVD_SIZE)
#define AMT_IDX_DLOFDMA_RSVD_SIZE	6

#define AMT_IDX_RSVD_RATE_START		(AMT_IDX_SIZE_11AX - AMT_IDX_RSVD_RATE_SIZE)

/* Find max of reserved rate and lin mem entries */
#define AMT_IDX_RLM_RSVD_SIZE		(MAX(AMT_IDX_RSVD_RATE_SIZE, AMT_IDX_RSVD_LINK_SIZE))
#define AMT_IDX_RLM_RSVD_START		(AMT_IDX_SIZE_11AX - AMT_IDX_RLM_RSVD_SIZE)

#define	AP_D11_MAX_AID			2007

#define AMT_SIZE(_corerev)	(D11REV_GE((_corerev), 132) ? AMT_SIZE_512 : AMT_SIZE_256)

#define AMT_FLOWID_INVALID(_corerev)	(AMT_SIZE((_corerev)))
#define CCA_MESH_MAX		 8
#ifdef WL_CCA_STATS_MESH
#if defined(WL_RELMCAST) && !defined(WL_RELMCAST_DISABLED)
#error "CCA_STATS_MESH and Reliable Mcast have over lapping amt indices"
#else
#define AMT_IDX_CCA_MESH_START	51
#define AMT_IDX_CCA_MESH_END	(AMT_IDX_CCA_MESH_START + CCA_MESH_MAX -2)
#endif /* WL_RELMCAST */
#endif /* WL_CCA_STATS_MESH */
/* RMC entries */
#define AMT_IDX_MCAST_ADDR	61	/**< MCAST address for Reliable Mcast feature */
#define AMT_IDX_MCAST_ADDR1	59	/**< MCAST address for Reliable Mcast feature */
#define AMT_IDX_MCAST_ADDR2	58	/**< MCAST address for Reliable Mcast feature */
#define AMT_IDX_MCAST_ADDR3	57	/**< MCAST address for Reliable Mcast feature */

#define AMT_MAXIDX_P2P_USE	60	/**< Max P2P entry to use */

#define AMT_MAX_TXBF_ENTRIES	7	/**< Max tx beamforming entry */
/* PSTA AWARE AP: Max PSTA Tx beamforming entry */
#define AMT_MAX_TXBF_PSTA_ENTRIES	20

#define AUXPMQ_ENTRY_SIZE       8
#define AUXPMQ_ENTRIES_GE129	128  /* revid >= 129 */
#define AUXPMQ_ENTRIES_GE132	256  /* revid >= 132 */

/* M_AMT_INFO SHM bit field definition */
#define AMTINFO_BMP_BSSID       (1u << 2u)      /* BSSID-only */

/* PSM Block */

/* psm_phy_hdr_param bits */
#define MAC_PHY_RESET		1
#define MAC_PHY_CLOCK_EN	2
#define MAC_PHY_FORCE_CLK	4
#define MAC_IHRP_CLOCK_EN	15

/* PSMCoreControlStatus (IHR Address 0x078) bit definitions */
#define PSM_CORE_CTL_AR		(1 << 0)
#define PSM_CORE_CTL_HR		(1 << 1)
#define PSM_CORE_CTL_IR		(1 << 2)
#define PSM_CORE_CTL_AAR	(1 << 3)
#define PSM_CORE_CTL_HAR	(1 << 4)
#define PSM_CORE_CTL_PPAR	(1 << 5)
#define PSM_CORE_CTL_SS		(1 << 6)
#define PSM_CORE_CTL_REHE	(1 << 7)
#define PSM_CORE_CTL_PPAS	(1 << 13)
#define PSM_CORE_CTL_AAS	(1 << 14)
#define PSM_CORE_CTL_HAS	(1 << 15)

#define PSM_CORE_CTL_LTR_BIT	9
#define PSM_CORE_CTL_LTR_MASK	0x3

/* WEP Block */

/* WEP_WKEY */
#define	WKEY_START		(1 << 8)
#define	WKEY_SEL_MASK		0x1F

/* WEP data formats */

/* max keys in M_TKMICKEYS_BLK - 96 * sizeof(uint16) */
#define	WSEC_MAX_TKMIC_ENGINE_KEYS(_corerev)	AMT_SIZE(_corerev)

/* max keys in M_WAPIMICKEYS_BLK - 64 * sizeof(uint16) */
#define	WSEC_MAX_SMS4MIC_ENGINE_KEYS(_corerev)	AMT_SIZE(_corerev)

/* max RXE match registers */
#define WSEC_MAX_RXE_KEYS	4

/* SECKINDXALGO (Security Key Index & Algorithm Block) word format */
/* SKL (Security Key Lookup) */
#define	SKL_ALGO_MASK		0x000F
#define	SKL_ALGO_SHIFT		0
#define	SKL_WAPI_KEYID_MASK	0x0008
#define	SKL_WAPI_KEYID_SHIFT	3
#define	SKL_INDEX_SHIFT		4

#define SKL_INDEX_MASK(_corerev)	(D11REV_GE((_corerev), 132) ? 0x1FF0 : 0x0FF0)
#define SKL_GRP_ALGO_MASK(_corerev)	0xe000
#define SKL_GRP_ALGO_SHIFT(_corerev)	13

#define	SKL_STAMON_NBIT		0x8000 /* STA monitor bit */

/* additional bits defined for IBSS group key support */
#define	SKL_IBSS_INDEX_MASK	0x01F0
#define	SKL_IBSS_INDEX_SHIFT	4
#define	SKL_IBSS_KEYID1_MASK	0x0600
#define	SKL_IBSS_KEYID1_SHIFT	9
#define	SKL_IBSS_KEYID2_MASK	0x1800
#define	SKL_IBSS_KEYID2_SHIFT	11
#define	SKL_IBSS_KEYALGO_MASK	0xE000
#define	SKL_IBSS_KEYALGO_SHIFT	13

#define	WSEC_MODE_OFF		0
#define	WSEC_MODE_HW		1
#define	WSEC_MODE_SW		2

#define	WSEC_ALGO_OFF			0
#define	WSEC_ALGO_WEP1			1
#define	WSEC_ALGO_TKIP			2
#define	WSEC_ALGO_WEP128		3
#define	WSEC_ALGO_AES_LEGACY		4
#define	WSEC_ALGO_AES			5
#define	WSEC_ALGO_SMS4			6
#define	WSEC_ALGO_SMS4_DFT_2005_09_07	7
#define	WSEC_ALGO_NALG			8
#define	WSEC_ALGO_GCM			8
#define	WSEC_ALGO_GCM256		9
#define	WSEC_ALGO_BIP_CMAC128		12
#define	WSEC_ALGO_BIP_CMAC256		13
#define	WSEC_ALGO_BIP_GMAC128		14
#define	WSEC_ALGO_BIP_GMAC256		15

/* D11 COREREV 80 TTAK KEY INDEX SHIFT */
#define	SKL_TTAK_INDEX_SHIFT	13

#define	D11_PRE40_WSEC_ALGO_AES		3
#define	D11_PRE40_WSEC_ALGO_WEP128	4
#define	D11_PRE40_WSEC_ALGO_AES_LEGACY	5
#define	D11_PRE40_WSEC_ALGO_SMS4	6
#define	D11_PRE40_WSEC_ALGO_NALG	7

#define	AES_MODE_NONE		0
#define	AES_MODE_CCM		1
#define	AES_MODE_OCB_MSDU	2
#define	AES_MODE_OCB_MPDU	3
#define	AES_MODE_CMAC		4
#define	AES_MODE_GCM		5
#define	AES_MODE_GMAC		6

/* WEP_CTL (Rev 0) */
#define	WECR0_KEYREG_SHIFT	0
#define	WECR0_KEYREG_MASK	0x7
#define	WECR0_DECRYPT		(1 << 3)
#define	WECR0_IVINLINE		(1 << 4)
#define	WECR0_WEPALG_SHIFT	5
#define	WECR0_WEPALG_MASK	(0x7 << 5)
#define	WECR0_WKEYSEL_SHIFT	8
#define	WECR0_WKEYSEL_MASK	(0x7 << 8)
#define	WECR0_WKEYSTART		(1 << 11)
#define	WECR0_WEPINIT		(1 << 14)
#define	WECR0_ICVERR		(1 << 15)

/* Frame template map byte offsets */
#define	T_ACTS_TPL_BASE		(0)
#define	T_NULL_TPL_BASE		(0xc * 2)
#define	T_QNULL_TPL_BASE	(0x1c * 2)
#define	T_RR_TPL_BASE		(0x2c * 2)
#define	T_BCN0_TPL_BASE		(0x34 * 2)
#define	T_PRS_TPL_BASE		(0x134 * 2)
#define	T_BCN1_TPL_BASE		(0x234 * 2)
#define	T_P2P_NULL_TPL_BASE	(0x340 * 2)
#define	T_P2P_NULL_TPL_SIZE	(32)

/* FCBS base addresses and sizes in BM */

#define FCBS_DS0_BM_CMD_SZ_CORE0	0x0200	/* 512 bytes */
#define FCBS_DS0_BM_DAT_SZ_CORE0	0x0200	/* 512 bytes */

#define FCBS_DS0_BM_CMDPTR_BASE_CORE0	0x3000
#define FCBS_DS0_BM_DATPTR_BASE_CORE0	(FCBS_DS0_BM_CMDPTR_BASE_CORE0 + FCBS_DS0_BM_CMD_SZ_CORE0)

#define FCBS_DS0_BM_CMD_SZ_CORE1	0x0200	/* 512 bytes */
#define FCBS_DS0_BM_DAT_SZ_CORE1	0x0200	/* 512 bytes */

#define FCBS_DS0_BM_CMDPTR_BASE_CORE1	0x2400
#define FCBS_DS0_BM_DATPTR_BASE_CORE1	(FCBS_DS0_BM_CMDPTR_BASE_CORE1 + FCBS_DS0_BM_CMD_SZ_CORE1)

#define FCBS_DS1_BM_CMD_SZ_CORE0	0x2000	/* Not used */
#define FCBS_DS1_BM_DAT_SZ_CORE0	0x2000	/* Not used */

#define FCBS_DS1_BM_CMDPTR_BASE_CORE0	0x17B4
#define FCBS_DS1_BM_DATPTR_BASE_CORE0	(FCBS_DS1_BM_CMDPTR_BASE_CORE0 + FCBS_DS1_BM_CMD_SZ_CORE0)

#define FCBS_DS1_BM_CMD_SZ_CORE1	0x2000	/* Not used */
#define FCBS_DS1_BM_DAT_SZ_CORE1	0x2000	/* Not used */

#define FCBS_DS1_BM_CMDPTR_BASE_CORE1	0x17B4
#define FCBS_DS1_BM_DATPTR_BASE_CORE1	(FCBS_DS1_BM_CMDPTR_BASE_CORE1 + FCBS_DS1_BM_CMD_SZ_CORE1)

#define T_BA_TPL_BASE		T_QNULL_TPL_BASE	/**< template area for BA */

#define T_RAM_ACCESS_SZ		4	/**< template ram is 4 byte access only */

#define TPLBLKS_PER_BCN_NUM	2
#define TPLBLKS_AC_PER_BCN_NUM	1

#define TPLBLKS_PER_PRS_NUM	2
#define TPLBLKS_AC_PER_PRS_NUM	1

/* MAC Sample Collect Params */

/* SampleCapture set-up options in
 * different registers based on CoreRev
 */
/* CoreRev >= 50, use SMP_CTRL in TXE_IHR */
#define SC_SRC_MAC		2 /* MAC as Sample Collect Src */
#define SC_SRC_SHIFT		3 /* SC_SRC bits [3:4] */
#define SC_STOP_SHIFT		2 /* stop mode bit 2 */
#define SC_TRIG_SHIFT		5
#define SC_TRANS_SHIFT		6
#define SC_MATCH_SHIFT		7
#define SC_STORE_SHIFT		8
#define SC_STRIG_SHIFT		14
#define SC_ENABLE_SHIFT		15

#define SC_STRT		1
#define SC_STOP_EN	(1 << SC_STOP_SHIFT)  // smp_ctrl stop mode
#define SC_TRIG_EN	(1 << SC_TRIG_SHIFT)
#define SC_TRANS_EN	(1 << SC_TRANS_SHIFT)
#define SC_MATCH_EN	(1 << SC_MATCH_SHIFT)
#define SC_STORE_EN	(1 << SC_STORE_SHIFT)
#define SC_STRIG_EN	(1 << SC_STRIG_SHIFT)
#define SC_ENABLE	(1 << SC_ENABLE_SHIFT)

/* CoreRev < 50, use PHY_CTL in PSM_IHR */
#define PHYCTL_PHYCLKEN		(1 << 1)
#define PHYCTL_SC_STRT		(1 << 4)
#define PHYCTL_SC_SRC_LB	(1 << 7)
#define PHYCTL_SC_TRIG_EN	(1 << 8)
#define PHYCTL_SC_TRANS_EN	(1 << 9)
#define PHYCTL_SC_STR_EN	(1 << 10)
/* End MAC Sample Collect Params */

/* REVID >= 128 */
#define PHYCTL_PHYRST_SHIFT      0
#define PHYCTL_PHYFGC_SHIFT      2

#define PHYCTL_PHYRST            (1 << PHYCTL_PHYRST_SHIFT)
#define PHYCTL_PHYCLKEN_GE128    (1 << 1)
#define PHYCTL_PHYFGC            (1 << PHYCTL_PHYFGC_SHIFT)
#define PHYCTL_PHYRSTVAISP_GE128 (1 << 5)
#define PHYCTL_PHYRSTSMCSW_GE128 (1 << 6)
#define PHYCTL_PHYRSTSMC_GE128   (1 << 7)

#define ANTSEL_CLKDIV_4MHZ	6
#define MIMO_ANTSEL_BUSY	0x4000		/**< bit 14 (busy) */
#define MIMO_ANTSEL_SEL		0x8000		/**< bit 15 write the value */
#define MIMO_ANTSEL_WAIT	50		/**< 50us wait */
#define MIMO_ANTSEL_OVERRIDE	0x8000		/**< flag */

typedef struct shm_acparams shm_acparams_t;
BWL_PRE_PACKED_STRUCT struct shm_acparams {
	uint16	txop;
	uint16	cwmin;
	uint16	cwmax;
	uint16	cwcur;
	uint16	aifs;
	uint16	bslots;
	uint16	reggap;
	uint16	status;
	uint16  txcnt;
	uint16	rsvd[7];
} BWL_POST_PACKED_STRUCT;

#define WME_STATUS_NEWAC	(1 << 8)

/* M_HOST_FLAGS */
#define MHFMAX		6 /* Number of valid hostflag half-word (uint16) */
#define MHF1		0 /* Hostflag 1 index */
#define MHF2		1 /* Hostflag 2 index */
#define MHF3		2 /* Hostflag 3 index */
#define MHF4		3 /* Hostflag 4 index */
#define MHF5		4 /* Hostflag 5 index */
#define MHF6		5 /* Hostflag 6 index */

#if defined(WL_PSMX) || defined(WL_SMAC)
#define MXHFMAX		4  /* Number of valid PSMx hostflag half-word (uint16) */
#define MXHF0		64 /* PSMx Hostflag 0 index */
#define MXHF1		65 /* PSMx Hostflag 1 index */
#define MXHF2		66 /* PSMx Hostflag 2 index */
#define MXHF3		67 /* PSMx Hostflag 3 index */
#define MXHF_OFFSET(mxhf) (mxhf - MXHF0 + MHFMAX)
#else
#define MXHFMAX		0  /* Number of valid PSMx hostflag half-word (uint16) */
#endif

#define NUM_HOST_FLAGS		(MHFMAX + MXHFMAX)

/* Flags in M_HOST_FLAGS */
#define	MHF1_ANTDIV		0x0001	/**< Enable ucode antenna diversity help */
#define MHF1_WLAN_CRITICAL	0x0002	/**< WLAN is in critical state */
#define	MHF1_MBSS_EN		0x0004	/**< Enable MBSS: RXPUWAR deprecated for rev >= 9 */
#define MHF1_PERBSSTXPWR_EN     0x0008  /**< Enable txpwr backoff for bcn/prs per BSS */
#define	MHF1_BTCOEXIST		0x0010	/**< Enable Bluetooth / WLAN coexistence */
#define	MHF1_PACTL		0x0040	/**< Enable PA gain boost for OFDM frames */
#define	MHF1_HDRCONVENABLE	0x0040	/**< Enable header conversion (mode 4) */
#define	MHF1_ACPRWAR		0x0080	/**< Enable ACPR.  Disable for Japan, channel 14 */
#define	MHF1_RXFIFO1		0x0080	/**< Switch data reception from RX fifo 0 to fifo 1 */
#define	MHF1_EDCF		0x0100	/**< Enable EDCF access control */
#define MHF1_IQSWAP_WAR		0x0200
#define MHF1_ULP		0x0200	/**< Force Ucode to put chip in low power state */
#define	MHF1_FORCEFASTCLK	0x0400	/**< Disable Slow clock request, for corerev < 11 */
#define	MHF1_ACIWAR		0x0800	/**< Enable ACI war: shiftbits by 2 on PHY_CRS */
#define	MHF1_FORCE_SEND_BCN	0x0800	/**< Force send bcn, even if rcvd from peer STA (IBSS) */
#define	MHF1_PLL1_WAR_EN	0x1000	/**< Enable WAR to resolve PLL1 coupling */
#define MHF1_RADARWAR		0x2000
#define MHF1_DEFKEYVALID	0x4000	/**< Enable use of the default keys */
#define	MHF1_CTS2SELF		0x8000	/**< Enable CTS to self full phy bw protection */

/* Definition changed in corerev >= 40 */
#define	MHF1_D11AC_DYNBW	0x0001	/**< dynamic bw */
#define MHF2_RSPBW20		0x0020	/**< Uses bw20 for response frames ack/ba/cts */

/* Definition changed in corerev >= 128 */
#define MHF2_RXWDT		0x0080	/**< RXWDT */

/* Flags in M_HOST_FLAGS2 */
#define MHF2_DISABLE_PRB_RESP	0x0001		/**< disable Probe Response in ucode */
#define MHF2_SR_ENABLE		0x0002		/* Enable OBSS PD Spatial Reuse */
#define MHF2_SYNTHPUWAR		0x0004
#define MHF2_HIB_FEATURE_ENABLE	0x0008		/* Enable HIB feature in ucode */
#define MHF2_LPF_SPARE_WAR      0x0008          /**< 6715 lpf_spare war to toggle between tx & rx */
#define MHF2_SKIP_ADJTSF	0x0010		/**< skip TSF update when receiving bcn/probeRsp */
#define MHF2_4317PIORXWAR	0x0020		/**< PR38778WAR : PIO receiving */
#define MHF2_TXBCMC_NOW		0x0040		/**< Flush BCMC FIFO immediately */
#define MHF2_PPR_HWPWRCTL	0x0080		/**< For corerev24+, ppr; for GPHY, Hwpwrctrl */
#define MHF2_BTC2WIRE_ALTGPIO	0x0100		/**< BTC 2wire in alternate pins */
#define MHF2_BTCPREMPT		0x0200		/**< BTC enable bluetooth check during tx */
#define MHF2_SKIP_CFP_UPDATE	0x0400		/**< Skip CFP update */
#define MHF2_UNSOL_PRS		0x0800		/**< enable unsolicited Probe Response in ucode */
#define MHF2_LMT_TXOP		0x1000		/* Enable txop limit */
#define MHF2_PRELD_GE64		0x2000		/**< preloading, used in ctdma path */
#define MHF2_BTCANTMODE		0x4000		/**< BTC ant mode ?? */
#define MHF2_NITRO_MODE		0x8000		/**< Enable Nitro mode */

/* GE128 setting */
#define MHF2_RXWDT		0x0080		/**< RXWDT, 128/129 */

/* Flags in M_HOST_FLAGS3 */
#define MHF3_ANTSEL_EN		0x0001	/**< enabled mimo antenna selection */
#define MHF3_ANTSEL_MODE	0x0002	/**< antenna selection mode: 0: 2x3, 1: 2x4 */
#define MHF3_BTCX_DEF_BT	0x0004	/**< corerev >= 13 BT Coex. */
#define MHF3_BTCX_ACTIVE_PROT	0x0008	/**< corerev >= 13 BT Coex. */
#define MHF3_PKTENG_PROMISC	0x0010	/**< pass frames to driver in packet engine Rx mode */
#define MHF3_KNOISE		0x0020	/**< Use this to enable/disable knoise. */
#define MHF3_UCAMPDU_RETX	0x0040	/**< wait till getting ampdu_mpdu to aggregate */
#define MHF3_BTCX_DELL_WAR	0x0080
#define MHF3_PM_BCNRX		0x0080	/**< PM single core beacon RX for power reduction */
#define MHF3_BTCX_SIM_RSP	0x0100	/**< allow limited lwo power tx when BT is active */
#define MHF3_BTCX_PS_PROTECT	0x0200	/**< use PS mode to protect BT activity */
#define MHF3_BTCX_SIM_TX_LP	0x0400	/**< use low power for simultaneous tx responses */
#define MHF3_PR45960_WAR	0x0800
#define MHF3_SELECT_RXF1	0x0800	/**< enable frame classification in pcie FD */
#define MHF3_BTCX_ECI		0x1000	/**< Enable BTCX ECI interface */
#define MHF3_DUP6G_MODE		0x2000  /**< ge128, 6g DUP mode */
#define MHF3_PAPD_OFF_OFDM	0x8000	/**< Disable PAPD comp for OFDM frames */

/* Flags in M_HOST_FLAGS4 */
// 0: no force RTS/CTS inside FB
// 1: check RTS/CTS inside FB, follow what host programs
// 2: check RTS/CTS inside FB, if true, then do CTSA
// 3: reserved
#define MHF4_RTS_INFB		0x0001	/**< Change WME timings under certain conditions */
#define MHF4_RTS_INFB_LB	0x0002	/**< Change WME timings under certain conditions */

#define	MHF4_BCN_ROT_RR		0x0004	/**< MBSSID: beacon rotate in round-robin fashion */
#define	MHF4_DYNBW_EN		0x0008	/**< ge134 dynamic BW feature enable */
#define	MHF4_PROXY_STA		0x0010	/**< enable proxy-STA feature */
#define MHF4_AGING		0x0020	/**< Enable aging threshold for RF awareness */
#define MHF4_RETXLMT_NCONS	0x0040	/**< 0/1 : on retry limit consume 1/agg end idx */
#define MHF4_CLOSED_NETWORK	0x0100  /**< rev ge128 only, enable closed network */
#define MHF4_SISO_BCMC_RX	0x1000	/* Disable switch to MIMO on recving multicast TIM */
#define MHF4_MAC_AIDED_WAR	0x0400	/**< ULOFDMA MAC-aided WAR enable, rev < 133 only */
#define MHF4_PRELOAD_WAIT_ENABLE 0x0800	/**< enable preload_wait, rev < 133 only */

/* Flags in M_HOST_FLAGS5 */
#define MHF5_TXERR_SPIN		0x0001  /**< dead spin on phy tx error */
#define MHF5_BTCX_LIGHT         0x0002	/**< light coex mode, off txpu only for critical BT */
#define MHF5_BTCX_PARALLEL      0x0004	/**< BT and WLAN run in parallel. */
#define MHF5_BTCX_DEFANT        0x0008	/**< default position for shared antenna */
#define MHF5_LEGACY_PRS		0x0020	/**< Enable legacy probe resp support */
#define MHF5_TRIGTXS		0x0100	/**< Enable trigger status (ax). revids >= 128 */
#define MHF5_HWRSSI_EN		0x0800	/**< Enable HW RSSI (ac) */
#define MHF5_TXLOFT_WAR		0x1000	/**< Enable TX LOFT supression war (dcf). revid 24 */
#define MHF5_NAVUPD_DIS		0x2000	/**< Disable NAV update (dcf). revid 24 */
#define MHF5_BTCX_GPIO_DEBUG	0x4000	/**< Enable gpio pins for btcoex ECI signals */
#define MHF5_SUPPRESS_PRB_REQ	0x8000	/**< Suppress probe requests at ucode level */

/* Flags in M_HOST_FLAGS6 */
#define MHF6_TXPWRCAP_EN        0x0002 /** < Enable TX power capping in ucode */
#define MHF6_TSYNC_EN		0x0020 /** < Enable 3rd txstatus package */
#define MHF6_UNUSED		0x0040 /** < Spare. Used to be 'enable SDB TDM in ucode' */
#define MHF6_ULTPC_DIS		0x0008 /** < Disable STA UL TRSSI Power Control */
#define MHF6_PWR_OVRD		0x0080 /** < Load STA UL 0 PWR offset */
#define MHF6_AVOID_HETB_RU26	0x0100 /** < Discard HE TB in RU26 based on DFS and OBSS ext cap */
#define MHF6_MBSSID		0x0200 /** < Enable mbssid support */
#define MHF6_CBPWAR		0x0400 /** < 6g adaptivity WAR */
#define MHF6_CSISTRM		0x0800 /** < CSI streaming feature (0: enable, 1: disable) */
#define MHF6_CFO_SU		0x2000 /** < enable pre-correction for SU data frames */
#define MHF6_MLO_SUSPFLUSH	0x4000 /** < Inform LMAC to perform suspend/flush on MLO TxFIFOs */

/* MX_HOST_FLAGS */
/* Flags for MX_HOST_FLAGS0 */
#define MXHF0_ULOFDMA		0x0001		/* Enable UL OFDMA */
#define MXHF0_CHKFID		0x0004		/* check if frameid->fifo matches hw txfifo idx */
#define MXHF0_DISWAR		0x0008		/* disable some WAR. */
#define MXHF0_MUFBRDIS		0x0010		/* disable MUTX rate fallback */
#define MXHF0_URSSI_WAR		0x0020		/* disables HETB_RXRSSI_WAR */
#define MXHF0_DYNSND		0x0040		/* traffic based sounding interval management */
#define MXHF0_AGGX		0x0080		/* aggx feature */
#define MXHF0_MUAGGOPT		0x0100		/* MU aggregation optimization */
#define MXHF0_MUTXUFWAR		0x0200		/* vasip wds handling for revid == 65 only */
#define MXHF0_STNDMBSS		0x0200		/* standard mbss for revid >= 128 */
#define MXHF0_UCODEORDER	0x0800		/* ucode order_seq mode (valid for revid < 133) */

/* Flags for MX_HOST_FLAGS1 */
#define MXHF1_MTXVADD		0x0001		/* mxtv auto add */
#define MXHF1_MTXVDEL		0x0002		/* mxtv auto del */
#define MXHF1_HE_RUALLOC_MASK	0x0070		/* he ru alloc mode */
#define MXHF1_HE_RUALLOC_SHIFT	4
#define MXHF1_NOMIXBW		0x0080		/* 0-mixbw dlofdma, 1-single bw dlofdma only */
#define MXHF1_UMACREORDER	0x0100		/* reorder users based on umac order_seq */
#define MXHF1_MIXTXTECH		0x0200		/* 1: allow dynamic scheduling of mmu to omu */
#define MXHF1_MBS_DISABLE	0x0800		/* 1: disable, 0: enable, grouping across MBSS */
#define MXHF1_MMU2_ROT_DISABLE	0x1000		/* don't rotate mandatory user for 2users mmu */
#define MXHF1_HOLD_PREPMU	0x2000		/* hold prepare mu until skip_prep_mu clears */
#define MXHF1_MMU_NSS2RECC	0x4000		/* check for last mpdu indication */

/* Flags for MX_HOST_FLAGS2 */
#define MXHF2_PUQ		0x0001		/* Enable PUQ feature */
#define MXHF2_EHT_RUALLOC_MASK	0x000E		/* eht ru alloc mode */
#define MXHF2_EHT_RUALLOC_SHIFT	1
#define MXHF2_EHT_PUNCTURE_SET	0x0020		/* 1: any non-zero eht puncture is set */
#define MXHF2_FORCE_MU_FB	0x0040		/* always set sounding feedback to MU */
#define MXHF2_MLD_LNK_ADDR_XLATE	0x0100	/* enable MLD link address translation */
#define MXHF2_PUQ_DYNAMIC	0x0200		/* Enable PUQ dynamic hooking features */
#define MXHF2_OTF_MUSND		0x0400		/* Enable on the fly sounding */
#define MXHF2_MUSND_TMR_SKIP	0x0800		/* Skip MUSND interval if no traffic */

/* Flags for MX_HOST_FLAGS3 */
#define MXHF3_EMLSR_EBW_EN	0x0001		/* Enable measure the effecitve bw for dls-emlsr */
#define MXHF3_EMLSR_DIS		0x0004		/* Disable dls-emlsr */
#define MXHF3_EAP_FIPS_EN       0x0008		/* Enable FIPS Loopback mode */
#define MXHF3_TAB_EN		0x0010		/* Enable TABS based scheduling */
#define MXHF3_DLBSRP_EN		0x0020		/* Downlink icf MURTS -> BSRP */
#define MXHF3_SNDBSRP_EN	0x0040		/* Sounding icf MURTS -> BSRP */
#define MXHF3_ULBSRP_EN		0x0080		/* Uplink icf MURTS -> BSRP */
#define MXHF3_BSRP_MASK		0x00E0
#define MXHF3_BSRP_SHIFT	5
#define MXHF3_SNGLBW_OMU_EHT	0x0100		/* Disable mixed bw for eht */
#define MXHF3_SND_LSA		0X0400		/* Do sounding for lsa (ping) traffic */

/* M_HOST_FLAGS6 */
#define MHF6_RESERVED		0x0001
#define MHF6_HTC_SUPPORT_SHIFT	1		/* 11AX HTC field support */
#define MHF6_HTC_SUPPORT	(1 << MHF6_HTC_SUPPORT_SHIFT)
/* Flags in M_HOST_FLAGS6 */
#define MHF6_HEB_CONFIG_SHIFT	2u		/* HEB Configured or not */
#define MHF6_HEB_CONFIG		(1u << MHF6_HEB_CONFIG_SHIFT)	/* HEB Configured or not */

/** RX Status definition - rev129 */
typedef struct d11rxhdr_ge129 d11rxhdr_ge129_t;
BWL_PRE_PACKED_STRUCT struct d11rxhdr_ge129 {
	/**
	 * only one format in rev129
	 */

	/**< HW Generated Status (20 Bytes) */
	uint16 RxFrameSize;	/**< Actual byte length of the frame data received */
	/**
	 * These two 8-bit fields remain in the same order regardless of
	 * processor byte order.
	 */
	uint8 dma_flags;	/* bit 0 indicates short or long rx status. 1 == short. */
	uint8 fifo;		/* rx fifo number */
	uint16 mrxs;		/**< MAC Rx Status */
	uint16 RxFrameSize_0;	/**< size of rx-frame in fifo-0 in case frame is copied to fifo-1 */
	uint16 HdrConvSt;	/**< hdr conversion status. Copy of ihr(RCV_HDR_CTLSTS). */
	uint32 filtermap;	/**< 32 bit bitmap indicates which "Filters" have matched. */
	/**
	 * 16 bit bitmap is a result of Packet (or Flow ) Classification.
	 *
	 *	0	:	Flow ID Different
	 *	1,2,3	:	A1, A2, A3 Different
	 *	4	:	TID Different
	 *	5	:	AMPDU boundary
	 *	6, 7	:	DA, SA from AMSDU SubFrame Different
	 *	8	:	FC Different
	 *	9 - 15	:	Reserved
	 */
	uint16 pktclass;
	uint16 flowid;		/**< result of Flow ID Look Up performed by the HW. */
	/**
	 * These bits indicate specific errors detected by the HW on the Rx Path.
	 * However, these will be relevant for Last MSDU Status only.
	 *
	 * Whenever there is an error at any MSDU, HW treats it as last
	 * MSDU and send out last MSDU status.
	 */
	uint16 errflags;

	/**< Ucode Generated Status (16 Bytes) */
	uint16 RxStatus1;		/**< MRXS1: MAC Rx Status */
	uint16 RxStatus2;		/**< MRXS2: extended MAC Rx status */
	uint16 RxChan;			/**< Rx channel info or chanspec */
	uint16 AvbRxTimeL;		/**< AVB RX timestamp low16 */
	uint16 UlRtInfo;		/**< Trigger Frame user rate info */
	uint16 RxTSFTime;		/**< Lower 16 bits of Rx timestamp */
	uint16 RxTsfTimeH;		/**< Higher 16 bits of Rx timestamp */
	uint16 RxStatus3;		/**< MRXS3: (bit11:0 Rx Status sequence number) */
	uint32 pad;
} BWL_POST_PACKED_STRUCT;

/* A wrapper structure for all versions of d11rxh short structures */
typedef union d11rxhdrshort {
	d11rxhdr_ge129_t ge129; /* only 1 hdr length */
} d11rxhdrshort_t;

/* A wrapper structure for all versions of d11rxh structures */
typedef union d11rxhdr {
	d11rxhdr_ge129_t ge129;
} d11rxhdr_t;

#define D11RXHDR_GE129_ACCESS_REF(rxh, member) \
	(&((rxh)->ge129).member)

#define D11RXHDR_GE129_ACCESS_VAL(rxh, member) \
	(((rxh)->ge129).member)

/** For accessing members of d11rxhdrshort_t by value (only value stored inside members accessed) */
#define D11RXHDRSHORT_ACCESS_VAL(srxh, member)	D11RXHDR_GE129_ACCESS_VAL(srxh, member)

/** For accessing members of d11rxhdr_t by reference (address of members) */
#define D11RXHDR_ACCESS_REF(rxh, member)	D11RXHDR_GE129_ACCESS_REF(rxh, member)

/** For accessing members of d11rxhdr_t by value (only value stored inside members accessed) */
#define D11RXHDR_ACCESS_VAL(rxh, member)	D11RXHDR_GE129_ACCESS_VAL(rxh, member)

/** Length of HW RX status + ucode RX status + PHY RX status + padding(if need align) */
#define D11_RXHDR_LEN_REV_GE129	(sizeof(d11rxhdr_ge129_t))		/*  40 bytes */
#define D11_RXHDR_LEN		D11_RXHDR_LEN_REV_GE129

/** Length of HW RX status in RxStatus */
#define HW_RXHDR_LEN_REV_GE128	20					/* 20 bytes */
#define HW_RXHDR_LEN		HW_RXHDR_LEN_REV_GE128

#define	D11RXHDR_FRAMELEN(corerev, rxh)	D11RXHDR_ACCESS_VAL(rxh, RxFrameSize)

/* For 6717/6726/6765, PhyRx Status is copied after ucode RxStatus without any padding */
#define D11_RXHDR_PHYRXPKT_WAR_PHYRXS_OFFSET		(D11_RXHDR_LEN_REV_GE129 - 4)

/** Rx Status Type */

/* The following are for corerev >= 128 */
enum dmaflags_rxs_type {
	RXS_MAC_UCODE		= 0x0,	/**< MAC+uCode RX status in dma_flags of d11rxhdr */
	RXS_MAC			= 0x1,	/**< MAC RX status in dma_flags of d11rxhdr */
	RXS_MAC_UCODE_PHY	= 0x2,	/**< MAC+uCode+PHY RX status in dma_flags of d11rxhdr */
	RXS_INVALID		= 0x3	/**< Invalid value in dma_flags of d11rxhdr */
};

#define RXS_DMA_FLAGS_RXS_TYPE_MASK	0x03	/**< Rx Status type d11rxhdr::dma_flags  */
#define RXS_DMA_FLAGS_RXS_TYPE_SHIFT	0

#define RXS_DMA_FLAGS_RXS_NUMDESC_MASK	0x0F	/**< Rx Status type d11rxhdr::fifo (num decr) */
#define RXS_DMA_FLAGS_RXS_NUMDESC_SHIFT	0

#define RXHDR_DMA_FLAGS_RXS_TYPE(rxh)							\
	(D11RXHDR_ACCESS_VAL(rxh, dma_flags) & RXS_DMA_FLAGS_RXS_TYPE_MASK)

#define RXHDR_DMA_FLAGS_RXS_NUMDESC(rxh)							\
	(D11RXHDR_ACCESS_VAL(rxh, fifo) & RXS_DMA_FLAGS_RXS_NUMDESC_MASK)

#define RXHDR_GE129_DMA_FLAGS_RXS_TYPE(rxh)						\
	(D11RXHDR_GE129_ACCESS_VAL(rxh, dma_flags) & RXS_DMA_FLAGS_RXS_TYPE_MASK)

#define RXS_GE129_VALID_UCODE_STS(rxh, corerev)						\
	((RXHDR_DMA_FLAGS_RXS_TYPE(rxh) == RXS_MAC_UCODE) ||				\
	 (RXHDR_DMA_FLAGS_RXS_TYPE(rxh) == RXS_MAC_UCODE_PHY))

#define RXS_GE129_VALID_PHYRXSTS(rxh, corerev)						\
	(RXHDR_DMA_FLAGS_RXS_TYPE(rxh) == RXS_MAC_UCODE_PHY)

#define RXHDR_GE129_SET_DMA_FLAGS_RXS_TYPE(rxh, rxs_type)				\
	({										\
		uint8 *dma_flags = D11RXHDR_GE129_ACCESS_REF(rxh, dma_flags);		\
		*dma_flags = ((*dma_flags & ~RXS_DMA_FLAGS_RXS_TYPE_MASK) |		\
				(((rxs_type) << RXS_DMA_FLAGS_RXS_TYPE_SHIFT) &		\
					RXS_DMA_FLAGS_RXS_TYPE_MASK));			\
	 })

#define RXSTATUS2_PROMISC	(1 << 14)
#define RXHDR_GE129_PROMISC(rxh, corerev)						\
	(D11RXHDR_ACCESS_VAL(rxh, RxStatus2) & RXSTATUS2_PROMISC)

/** Frame ID */
#define D11_TXFID_GET_FIFO_REV_GE128(wlc, fid) \
	wlc_hw_unmap_txfifo(((wlc)->hw), (fid) & D11_REV128_TXFID_FIFO_MASK)
#define D11_TXFID_GET_FIFO(wlc, fid)	D11_TXFID_GET_FIFO_REV_GE128((wlc), (fid))
#define D11_TXFID_GET_MAX(wlc)		D11_REV128_TXFID_MAX_BCMC_FID

#define D11_TXFID_GET_SEQ_REV_GE128(fid) \
	(((fid) & D11_REV128_TXFID_SEQ_MASK) >> D11_REV128_TXFID_SEQ_SHIFT)
#define D11_TXFID_GET_SEQ(wlc, fid)	D11_TXFID_GET_SEQ_REV_GE128(fid)
/* Ucode add AQM index in the frameid for PUQ, clear it to avoid assertion. */
#define D11_TXFID_CLR_AQM(wlc, fid)	BCM_CBF((fid), D11_REV128_TXFID_FIFO)
#define D11_TXFID_SANITY_CHECK(wlc, txs_fid, txh_fid) \
	(PUQ_ENAB((wlc)->pub) ? \
	(D11_TXFID_CLR_AQM(wlc, (txs_fid)) != (txh_fid)) : ((txs_fid) != (txh_fid)))

/* FIFO */
#define D11_TXH_INFO_GET_FIFO(wlc, txh_info) \
	(PUQ_ENAB((wlc)->pub) ? \
	(txh_info)->PUQID : D11_TXFID_GET_FIFO(wlc, ltoh16((txh_info)->TxFrameID)))

#define D11_TXH_GET_FIFO(wlc, txh) \
	(PUQ_ENAB((wlc)->pub) ? \
	(txh)->PUQID : D11_TXFID_GET_FIFO(wlc, ltoh16((txh)->FrameID)))

#define D11_TXSTS_GET_FIFO(wlc, rev, txsts, mlo) \
	(PUQ_ENAB((wlc)->pub) ? \
	D11TXSTS_PUQID(rev, txsts, mlo) : \
	D11_TXFID_GET_FIFO(wlc, D11TXSTS_FRAMEID(rev, txsts, mlo)))

#define D11_TXSTS_IS_PUQ_ULMU_TRIG(wlc, rev, fid)	\
	(D11_TXFID_GET_FIFO(wlc, fid) == TX_ULMU_TRIG_AQM_IDX(rev))

/* For corerev >= 65 */
#define RXS_SHORT_MASK		RXS_MAC	/**< Short RX status in dma_flags of d11rxhdr */

/* Header conversion status register bit fields */
#define HDRCONV_USR_ENAB	0x0001
#define HDRCONV_ENAB		0x0100
#define HDRCONV_ETH_FRAME	0x0200
#define HDRCONV_STATUS_VALID	0x8000

/*
 * ================================================================================================
 *  SECTION: PhyRx Status ADT's
 * ================================================================================================
 */

#define N_PRXS_AC		6	/* Total number of PhyRx status words for corerev < 80 */

/*
 * ------------------------------------------------------------------------------------------------
 * Section: PhyRx Status ADT's for corerev 129 to 132
 * ------------------------------------------------------------------------------------------------
 */

#define N_PRXS_GE129		76	/* Total number of PhyRx status words for corerev >= 129 */
/* number of PhyRx status words newly added for (corerev >= 129) */
#define N_PRXS_REM_GE129	(N_PRXS_GE129 - N_PRXS_AC - 1)

typedef struct d11phyrxsts_ge129 d11phyrxsts_ge129_t;
BWL_PRE_PACKED_STRUCT struct d11phyrxsts_ge129 {

	/**< PHY Generated Status (152 Bytes) */
	uint16 PhyRxStatusLen;
	uint16 PhyRxStatus_0;		/**< PhyRxStatus 15:0 */
	uint16 PhyRxStatus_1;		/**< PhyRxStatus 31:16 */
	uint16 PhyRxStatus_2;		/**< PhyRxStatus 47:32 */
	uint16 PhyRxStatus_3;		/**< PhyRxStatus 63:48 */
	uint16 PhyRxStatus_4;		/**< PhyRxStatus 79:64 */
	uint16 PhyRxStatus_5;		/**< PhyRxStatus 95:80 */
	/**< bytes of remaining prxs (corerev >= 129) */
	uint16 PhyRxStatus_rem[N_PRXS_REM_GE129];
} BWL_POST_PACKED_STRUCT;

/* for rev 129, Each PhyRx Status is DMA'ed into an 8-byte aligned buffer */
#define D11PHYRXSTS_GE129_ALIGN_BYTES		8

/**< Number of PhyRx Generated Status bytes for corerev >= 129 - 152 Bytes */
#define D11PHYRXSTS_GE129_PHYRXS_LEN		(sizeof(d11phyrxsts_ge129_t))

#define D11PHYRXSTS_GE129_ACCESS_REF(rxh, member) \
	HNDD11_PHYRXSTS_GE129_ACCESS_REF(rxh, member)

#define D11PHYRXSTS_GE129_ACCESS_VAL(rxh, member) \
	HNDD11_PHYRXSTS_GE129_ACCESS_VAL(rxh, member)

/*
 * ------------------------------------------------------------------------------------------------
 * Section: PhyRx Status ADT's for corerev >= 133
 * ------------------------------------------------------------------------------------------------
 */

#define N_PRXS_GE133		70	/* Total number of PhyRx status words for corerev >= 133 */

/* number of PhyRx status words newly added for (corerev >= 133) */
#define N_PRXS_REM_GE133	(N_PRXS_GE133 - N_PRXS_AC - 1)

typedef struct d11phyrxsts_ge133 d11phyrxsts_ge133_t;
BWL_PRE_PACKED_STRUCT struct d11phyrxsts_ge133 {

	/**< PHY Generated Status (140 Bytes) */
	uint16	PhyRxStatusLen;
	uint16	PhyRxStatus_0;		/**< PhyRxStatus 15:0 */
	uint16	PhyRxStatus_1;		/**< PhyRxStatus 31:16 */
	uint16	PhyRxStatus_2;		/**< PhyRxStatus 47:32 */
	uint16	PhyRxStatus_3;		/**< PhyRxStatus 63:48 */
	uint16	PhyRxStatus_4;		/**< PhyRxStatus 79:64 */
	uint16	PhyRxStatus_5;		/**< PhyRxStatus 95:80 */
	/**< bytes of remaining prxs (corerev >= 133) */
	uint16	PhyRxStatus_rem[N_PRXS_REM_GE133];
} BWL_POST_PACKED_STRUCT;

/**< Number of PhyRx Generated Status bytes for corerev >= 133 - 140 Bytes */
#define D11PHYRXSTS_GE133_PHYRXS_LEN	(sizeof(d11phyrxsts_ge133_t))

#define D11PHYRXSTS_GE133_ACCESS_REF(rxh, member) \
	HNDD11_PHYRXSTS_GE133_ACCESS_REF(rxh, member)

#define D11PHYRXSTS_GE133_ACCESS_VAL(rxh, member) \
	HNDD11_PHYRXSTS_GE133_ACCESS_VAL(rxh, member)

/*
 * ------------------------------------------------------------------------------------------------
 * Section: PhyRx Status Accessors and Macros independent of corerev
 * ------------------------------------------------------------------------------------------------
 */

/* A wrapper structure for all versions of all PhyRxStatus structures */
typedef union d11phyrxsts {
	d11phyrxsts_ge129_t	ge129;
	d11phyrxsts_ge133_t	ge133;
} d11phyrxsts_t;

#define D11PHYRXSTS_NULL        ((d11phyrxsts_t *) NULL)

#define D11PHYRXSTS_LEN(corerev)						\
	(D11REV_GE(corerev, 133) ? D11PHYRXSTS_GE133_PHYRXS_LEN :		\
	D11PHYRXSTS_GE129_PHYRXS_LEN)

/** For accessing members of d11rxhdr_t by reference (address of members) */
#define D11PHYRXSTS_ACCESS_REF(rxh, corerev, member)				\
	(D11REV_GE(corerev, 133) ? D11PHYRXSTS_GE133_ACCESS_REF(rxh, member) :	\
	D11PHYRXSTS_GE129_ACCESS_REF(rxh, member))

/** For accessing members of d11rxhdr_t by value (only value stored inside members accessed) */
#define D11PHYRXSTS_ACCESS_VAL(rxh, corerev, member)				\
	(D11REV_GE(corerev, 133) ? D11PHYRXSTS_GE133_ACCESS_VAL(rxh, member) :	\
	D11PHYRXSTS_GE129_ACCESS_VAL(rxh, member))

#define D11PHYRXSTS_GE129_IS_VALID(wrxh, rxh, corerev)				\
	(D11RXHDR_IS_PHYRXPKT(wrxh) ? TRUE :					\
	 (RXS_GE129_VALID_PHYRXSTS(rxh, corerev) ? TRUE : FALSE))

#define D11PHYRXSTS_UCODE_WAR_FLAGS_REV133		(1 << 15)
/* If D11 MAC didn't receive (or not valid) PhyRx Status then D11MAC will fill the
 * length field of PhyRx Status with value 0xdead
 */
#define D11PHYRXSTS_MISSING_PRXS_LEN			(0xdead)

#define D11PHYRXSTS_PRXS_LEN_REV133(d11phyrxsts)				\
	 ((d11phyrxsts)->ge133.PhyRxStatusLen &	(~D11PHYRXSTS_UCODE_WAR_FLAGS_REV133))

#define _D11PHYRXSTS_PRXS_LEN(d11phyrxsts, corerev)				\
	(D11REV_GE(corerev, 133) ? ((d11phyrxsts)->ge133.PhyRxStatusLen) :	\
	 (d11phyrxsts)->ge129.PhyRxStatusLen)

#define D11PHYRXSTS_PRXS_LEN_INVALID(d11phyrxsts, corerev)			\
	((_D11PHYRXSTS_PRXS_LEN(d11phyrxsts, corerev) == (uint16)(-1)) ||	\
	 (_D11PHYRXSTS_PRXS_LEN(d11phyrxsts, corerev) == D11PHYRXSTS_MISSING_PRXS_LEN) || \
	 (_D11PHYRXSTS_PRXS_LEN(d11phyrxsts, corerev) == 0) ||			\
	 (D11REV_IS(corerev, 133) && (((d11phyrxsts)->ge133.PhyRxStatusLen &	\
			D11PHYRXSTS_UCODE_WAR_FLAGS_REV133) == 0)))

#define D11PHYRXSTS_PRXS_LEN(d11phyrxsts, corerev)				\
	(D11REV_IS(corerev, 133) ? D11PHYRXSTS_PRXS_LEN_REV133(d11phyrxsts) :	\
	 _D11PHYRXSTS_PRXS_LEN(d11phyrxsts, corerev))

/*
 * ------------------------------------------------------------------------------------------------
 * Section: PhyRx Status Types: Seqnum based and PhyRx Packet
 * ------------------------------------------------------------------------------------------------
 */

/** ------------- Section: PhyRx Seqnum ADT's - Supports from rev >= 129 -------------- */
typedef struct d11phyrxsts_seq	d11phyrxsts_seq_t;
BWL_PRE_PACKED_STRUCT struct d11phyrxsts_seq {
	uint16 len;
	uint16 seq;
	uint16 pad0;
	uint16 pad1;

	/**< PHY Generated Status (corerev dependent) */
	d11phyrxsts_t phyrxsts;

} BWL_POST_PACKED_STRUCT;

/**< Receive Offset of Seqnum based PhyRx status */
#define D11PHYRXSTS_SEQ_RECV_OFFSET		8

#define D11PHYRXSTS_SEQ_SIZE(corerev)		\
	(D11PHYRXSTS_SEQ_RECV_OFFSET + D11PHYRXSTS_LEN(corerev))

#define D11PHYRXSTS_SEQ_SEQNUM(d11phyrxsts_seq)		\
	((((d11phyrxsts_seq)->seq & 0xf000) >> 4) | ((d11phyrxsts_seq)->seq & 0xff))

#define D11PHYRXSTS_SEQ_SEQNUM_MAX		4096	/* 12 bit sequence number */

/** ------------- Section: PhyRx Packet ADT's - Supports from rev >= 133 -------------- */
#define D11PHYRXPKT_FLOWID_LEN		4
#define D11PHYRXPKT_UCODESTS_LEN	16
#define D11PHYRXPKT_D11HDR_LEN		64
#define D11PHYRXPKT_SPLUCODESTS_LEN	16
#define D11PHYRXPKT_PHYRXS_LEN(corerev) D11PHYRXSTS_LEN(corerev)

/** PhyRxPkt Length 240 Bytes */
#define D11PHYRXPKT_SIZE(corerev)	\
	(D11PHYRXPKT_FLOWID_LEN + D11PHYRXPKT_UCODESTS_LEN + D11PHYRXPKT_D11HDR_LEN +	\
	D11PHYRXPKT_SPLUCODESTS_LEN + D11PHYRXPKT_PHYRXS_LEN(corerev))

typedef struct d11phyrx_splucsts d11phyrx_splucsts_t;
BWL_PRE_PACKED_STRUCT struct d11phyrx_splucsts {
	uint16		agg_num;
	uint8		pad[D11PHYRXPKT_SPLUCODESTS_LEN - 2];
} BWL_POST_PACKED_STRUCT;

typedef struct d11phyrxpkt	d11phyrxpkt_t;
BWL_PRE_PACKED_STRUCT struct d11phyrxpkt {

	uint32	flowid;			/**< result of Flow ID Look Up performed by the HW. */

	/**< Ucode Generated Status (16 Bytes) */
	uint16	RxStatus1;		/**< MRXS1: MAC Rx Status */
	uint16	RxStatus2;		/**< MRXS2: extended MAC Rx status */
	uint16	RxChan;			/**< Rx channel info or chanspec */
	uint16	AvbRxTimeL;		/**< AVB RX timestamp low16 */
	uint16	UlRtInfo;		/**< Trigger Frame user rate info */
	uint16	RxTSFTime;		/**< Lower 16 bits of Rx timestamp */
	uint16	RxTsfTimeH;		/**< Higher 16 bits of Rx timestamp */
	uint16	RxStatus3;		/**< MRXS3: (bit11:0 Rx Status sequence number) */

	/**< 802.11 Header (64 Bytes) */
	uint8	dot11_header_u8[D11PHYRXPKT_D11HDR_LEN];

	/**< Special Ucode Status (16 Bytes) */
	d11phyrx_splucsts_t	splucsts;

	/**< PHY Generated Status (corerev dependent) */
	d11phyrxsts_t phyrxsts;

} BWL_POST_PACKED_STRUCT;

#define D11PHYRXPKT_NULL        ((d11phyrxpkt_t *) NULL)

#define D11PHYRXPKT_ACCESS_REF(wrxh, rev, member) HNDD11_PHYRXPKT_ACCESS_REF(wrxh, rev, member)
#define D11PHYRXPKT_ACCESS_VAL(wrxh, rev, member) HNDD11_PHYRXPKT_ACCESS_VAL(wrxh, rev, member)

#define D11PHYRXPKT_SPLUCSTS_ACCESS_VAL(wrxh, rev, member) \
	HNDD11_PHYRXPKT_SPLUCSTS_ACCESS_VAL(wrxh, rev, member)

#define D11RXHDR_IS_PHYRXPKT(wrxh)             HNDD11_IS_PHYRXPKT(wrxh)

/** ----------------------------  NPHY PhyRx Status defs ---------------------------- */
/* PhyRxStatus_0: */
#define	PRXS0_FT_MASK		0x0003	/**< [PRE-HE] NPHY only: CCK, OFDM, HT, VHT */
#define	PRXS0_CLIP_MASK		0x000C	/**< NPHY only: clip count adjustment steps by AGC */
#define	PRXS0_CLIP_SHIFT	2	/**< SHIFT bits for clip count adjustment */
#define	PRXS0_UNSRATE		0x0010	/**< PHY received a frame with unsupported rate */
#define	PRXS0_RXANT_UPSUBBAND	0x0020	/**< GPHY: rx ant, NPHY: upper sideband */
#define	PRXS0_LCRS		0x0040	/**< CCK frame only: lost crs during cck frame reception */
#define	PRXS0_SHORTH		0x0080	/**< Short Preamble */
#define	PRXS0_PLCPFV		0x0100	/**< PLCP violation */
#define	PRXS0_PLCPHCF		0x0200	/**< PLCP header integrity check failed */
#define	PRXS0_GAIN_CTL		0x4000	/**< legacy PHY gain control */
#define PRXS0_ANTSEL_MASK	0xF000	/**< NPHY: Antennas used for received frame, bitmask */
#define PRXS0_ANTSEL_SHIFT	12	/**< SHIFT bits for Antennas used for received frame */

/* subfield PRXS0_FT_MASK [PRXS0_PRE_HE_FT_MASK] */
#define	PRXS0_CCK		0x0000
#define	PRXS0_OFDM		0x0001	/**< valid only for G phy, use rxh->RxChan for A phy */
#define	PRXS0_PREN		0x0002
#define	PRXS0_STDN		0x0003

/* subfield PRXS0_ANTSEL_MASK */
#define PRXS0_ANTSEL_0		0x0	/**< antenna 0 is used */
#define PRXS0_ANTSEL_1		0x2	/**< antenna 1 is used */
#define PRXS0_ANTSEL_2		0x4	/**< antenna 2 is used */
#define PRXS0_ANTSEL_3		0x8	/**< antenna 3 is used */

/* PhyRxStatus_1: */
#define	PRXS1_JSSI_MASK		0x00FF
#define	PRXS1_JSSI_SHIFT	0
#define	PRXS1_SQ_MASK		0xFF00
#define	PRXS1_SQ_SHIFT		8

/* nphy PhyRxStatus_1: */
#define PRXS1_nphy_PWR0_MASK	0x00FF
#define PRXS1_nphy_PWR1_MASK	0xFF00

/* PhyRxStatus_2: */
#define	PRXS2_LNAGN_MASK	0xC000
#define	PRXS2_LNAGN_SHIFT	14
#define	PRXS2_PGAGN_MASK	0x3C00
#define	PRXS2_PGAGN_SHIFT	10
#define	PRXS2_FOFF_MASK		0x03FF

/* nphy PhyRxStatus_2: */
#define PRXS2_nphy_SQ_ANT0	0x000F	/**< nphy overall signal quality for antenna 0 */
#define PRXS2_nphy_SQ_ANT1	0x00F0	/**< nphy overall signal quality for antenna 0 */
#define PRXS2_nphy_cck_SQ	0x00FF	/**< bphy signal quality(when FT field is 0) */
#define PRXS3_nphy_SSQ_MASK	0xFF00	/**< spatial conditioning of the two receive channels */
#define PRXS3_nphy_SSQ_SHIFT	8

/* PhyRxStatus_3: */
#define	PRXS3_DIGGN_MASK	0x1800
#define	PRXS3_DIGGN_SHIFT	11
#define	PRXS3_TRSTATE		0x0400

/* nphy PhyRxStatus_3: */
#define PRXS3_nphy_MMPLCPLen_MASK	0x0FFF	/**< Mixed-mode preamble PLCP length */
#define PRXS3_nphy_MMPLCP_RATE_MASK	0xF000	/**< Mixed-mode preamble rate field */
#define PRXS3_nphy_MMPLCP_RATE_SHIFT	12

/** ----------------------------  HTPHY PhyRx Status defs ---------------------------- */
/* htphy PhyRxStatus_1: */
#define PRXS1_HTPHY_CORE_MASK	0x000F	/**< core enables for {3..0}, 0=disabled, 1=enabled */
#define PRXS1_HTPHY_ANTCFG_MASK	0x00F0	/**< antenna configuration */
#define PRXS1_HTPHY_MMPLCPLenL_MASK	0xFF00	/**< Mixmode PLCP Length low byte mask */

/* htphy PhyRxStatus_2: */
#define PRXS2_HTPHY_MMPLCPLenH_MASK	0x000F	/**< Mixmode PLCP Length high byte maskw */
#define PRXS2_HTPHY_MMPLCH_RATE_MASK	0x00F0	/**< Mixmode PLCP rate mask */
#define PRXS2_HTPHY_RXPWR_ANT0	0xFF00	/**< Rx power on core 0 */

/* htphy PhyRxStatus_3: */
#define PRXS3_HTPHY_RXPWR_ANT1	0x00FF	/**< Rx power on core 1 */
#define PRXS3_HTPHY_RXPWR_ANT2	0xFF00	/**< Rx power on core 2 */

/* htphy PhyRxStatus_4: */
#define PRXS4_HTPHY_RXPWR_ANT3	0x00FF	/**< Rx power on core 3 */
#define PRXS4_HTPHY_CFO		0xFF00	/**< Coarse frequency offset */

/* htphy PhyRxStatus_5: */
#define PRXS5_HTPHY_FFO	        0x00FF	/**< Fine frequency offset */
#define PRXS5_HTPHY_AR	        0xFF00	/**< Advance Retard */

/** ----------------------------  ACPHY PhyRx Status defs ---------------------------- */
/* ACPHY PhyRxStatus_0: */
#define PRXS0_ACPHY_FT_MASK      0x0003  /**< CCK, OFDM, HT, VHT */
#define PRXS0_ACPHY_CLIP_MASK    0x000C  /**< clip count adjustment steps by AGC */
#define PRXS0_ACPHY_CLIP_SHIFT        2
#define PRXS0_ACPHY_UNSRATE      0x0010  /**< PHY received a frame with unsupported rate */
#define PRXS0_ACPHY_BAND5G       0x0020  /**< Rx Band indication: 0 -> 2G, 1 -> 5G */
#define PRXS0_ACPHY_LCRS         0x0040  /**< CCK frame only: lost crs during cck frame reception */
#define PRXS0_ACPHY_SHORTH       0x0080  /**< Short Preamble (CCK), GF preamble (HT) */
#define PRXS0_ACPHY_PLCPFV       0x0100  /**< PLCP violation */
#define PRXS0_ACPHY_PLCPHCF      0x0200  /**< PLCP header integrity check failed */
#define PRXS0_ACPHY_MFCRS        0x0400  /**< Matched Filter CRS fired */
#define PRXS0_ACPHY_ACCRS        0x0800  /**< Autocorrelation CRS fired */
#define PRXS0_ACPHY_SUBBAND_MASK 0xF000  /**< FinalBWClassification:
	                                  * lower nibble Bitfield of sub-bands occupied by Rx frame
	                                  */
/* ACPHY PhyRxStatus_1: */
#define PRXS1_ACPHY_ANT_CORE0	0x0001	/* Antenna Config for core 0 */
#define PRXS1_ACPHY_BIT_HACK	0x0008
#define PRXS1_ACPHY_ANTCFG	0x00F0	/* Antenna Config */
#define PRXS1_ACPHY_COREMAP	0x000F	/**< Core enable bits for core0/1/2/3 */
#define PRXS1_ACPHY_SUBBAND_MASK_GEN2 0xFF00  /**< FinalBWClassification:
					 * lower byte Bitfield of sub-bands occupied by Rx frame
					 */
#define PRXS0_ACPHY_SUBBAND_SHIFT    12
#define PRXS1_ACPHY_SUBBAND_SHIFT_GEN2    8

/* acphy PhyRxStatus_3: */
#define PRXS2_ACPHY_RXPWR_ANT0	0xFF00	/**< Rx power on core 1 */
#define PRXS3_ACPHY_RXPWR_ANT1	0x00FF	/**< Rx power on core 1 */
#define PRXS3_ACPHY_RXPWR_ANT2	0xFF00	/**< Rx power on core 2 */
#define PRXS3_ACPHY_SNR_ANT0 0xFF00     /* SNR on core 0 */

/* acphy PhyRxStatus_4: */
/** FinalBWClassification:upper nibble of sub-bands occupied by Rx frame */
#define PRXS4_ACPHY_SUBBAND_MASK 0x000F
#define PRXS4_ACPHY_RXPWR_ANT3	0x00FF	/**< Rx power on core 3 */
#define PRXS4_ACPHY_SNR_ANT1 0xFF00     /* SNR on core 1 */

#define PRXS5_ACPHY_CHBWINNONHT_MASK 0x0003
#define PRXS5_ACPHY_CHBWINNONHT_20MHZ	0
#define PRXS5_ACPHY_CHBWINNONHT_40MHZ	1
#define PRXS5_ACPHY_CHBWINNONHT_80MHZ	2
#define PRXS5_ACPHY_CHBWINNONHT_160MHZ	3 /* includes 80+80 */
#define PRXS5_ACPHY_DYNBWINNONHT_MASK 0x0004

/** ----------------------------  ACPHY Gen2 PhyRx Status defs ---------------------------- */

/* ACPHY Gen2 PhyRxStatus_0: */
#define PRXS0_ACPHY2_MUPPDU     0x1000	/**< 0: SU PPDU; 1: MU PPDU */
#define PRXS0_ACPHY2_OBSS       0xE000	/**< OBSS mitigation state */

/* ACPHY Gen2 PhyRxStatus_1: */
#define PRXS1_ACPHY2_SUBBAND_MASK 0xFF00  /**< FinalBWClassification:
	                                   * 8-bit bitfield of sub-bands occupied by Rx frame
	                                   */
#define PRXS1_ACPHY2_SUBBAND_SHIFT     8

/* ACPHY Gen2 PhyRxStatus_2: */
#define PRXS2_ACPHY2_MU_INT     0x003F	/**< MU interference processing type */

/* ACPHY Gen2 PhyRxStatus_5: */
#define PRXS5_ACPHY2_RSSI_FRAC  0xFF00	/**< RSSI fractional bits */

/** --------------------  HEPHY (rev >= 129) PhyRx Status defs ----------------------- */

/* HEPHY PhyRxStatus_0 */
#define	PRXS0_FT_MASK_GE129		0x0007	/**< 0-5: CCK, OFDM, HT, VHT, HE, AH. 6-15 Rsvd */
#define	PRXS0_FMT_MASK_GE129		0x0018	/**< HE/EHT format. 0-3: HE_SU, HE_SU_Range Ext,
						 * HE_MU, HE_TRIG
						 */
#define	PRXS0_FMT_SHIFT_GE129		3	/**< SHIFT bits for HE Format */
#define	PRXS0_FTFMT_MASK_GE129		0x1F	/**< FT and HE format */

#define	PRXS0_SHORTH_GE129		0x0020	/**< Short Preamble */
#define PRXS0_BAND_GE129		0x0040	/**< 0 = 2.4G, 1 = 5G */
#define	PRXS0_UNSRATE_GE129		0x0080	/**< PHY received a frame with unsupported rate */

#define	PRXS0_PLCPFV_GE129		0x0100	/**< PLCP violation */
#define	PRXS0_PLCPHCF_GE129		0x0200	/**< PLCP header integrity check failed */
#define PRXS0_MFCRS_GE129		0x0400	/**< Matched Filter CRS fired */
#define PRXS0_ACCRS_GE129		0x0800	/**< Autocorrelation CRS fired */
#define	PRXS0_LCRS_GE129		0x1000	/**< lost CRS during cck frame reception */
#define PRXS0_OBSS_GE129		0xE000	/**< OBSS mitigation state */

/* HEPHY PhyRxStatus_2: */
#define PRXS2_RXPWR_ANT0_REV_GE129	0x00FF	/**< Rx power on first antenna */
#define PRXS2_RXPWR_ANT1_REV_GE129	0xFF00	/**< Rx power on second antenna */

/* HEPHY PhyRxStatus_3: */
#define PRXS3_RXPWR_ANT2_REV_GE129	0x00FF	/**< Rx power on third antenna */
#define PRXS3_RXPWR_ANT3_REV_GE129	0xFF00	/**< Rx power on fourth antenna.
						 *
						 * Note: For PHY revs 3 and > 4, OCL Status
						 * byte 0 will be reported if PHY register
						 * OCL_RxStatus_Ctrl is set to 0x2 or 0x6.
						 */
/** Get Rx power on ANT 0 */
#define RXPWR_ANT0_REV_GE129(rxh)		(D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_2) & (PRXS2_RXPWR_ANT0_REV_GE129))

/** Get Rx power on ANT 1 */
#define RXPWR_ANT1_REV_GE129(rxh)		(((D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_2) & \
						(PRXS2_RXPWR_ANT1_REV_GE129)) >> 8))

/** Get Rx power on ANT 2 */
#define RXPWR_ANT2_REV_GE129(rxh)		(D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_3) & (PRXS3_RXPWR_ANT2_REV_GE129))

/** Get Rx power on ANT 3 */
#define RXPWR_ANT3_REV_GE129(rxh)		(((D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_3) & \
						(PRXS3_RXPWR_ANT3_REV_GE129)) >> 8))

/* HECAPPHY PhyRxStatus_4: */
#define PRXS4_DYNBWINNONHT_MASK_REV_GE129	0x2000
#define PRXS4_DYNBWINNONHT_REV_GE129(rxh)	(D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_4) & \
						PRXS4_DYNBWINNONHT_MASK_REV_GE129)

#define PRXS4_CHBWINNONHT_MASK_REV_GE129	0xC000
#define PRXS4_CHBWINNONHT_REV_GE129(rxh)	(D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_4) & \
						PRXS4_CHBWINNONHT_MASK_REV_GE129)

/* common info for ulofdma stats (rxstatus bytes v2p4) */
#define PRXS_NUM_ULOFDMA_USERS_REV_GE129(rxh)	(D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_rem[15]) & 0x00FF)

#define PRXS_MU_FSTR_ERROR_REV_GE129(rxh)	(D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_rem[20]) & 0x00FF)

#define PRXS_MU_ERROR_CODE_REV_GE129(rxh)	((D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_rem[20]) & 0xF800) >> 11)

/* per user info for ulofdma stats (rxstatus bytes v2p4) */
#define PRXS_USER_MAC_IDX_MASK_REV_GE129	0x00FF
#define PRXS_USER_MAC_IDX_REV_GE129(rxh, user)	(D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_rem[21 + user*3]) & \
						PRXS_USER_MAC_IDX_MASK_REV_GE129)

#define PRXS_USER_SNR_MASK_REV_GE129		0xFC00
#define PRXS_USER_SNR_REV_GE129(rxh, user)	((D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_rem[22 + user*3]) & \
						PRXS_USER_SNR_MASK_REV_GE129) >> 10)

#define PRXS_USER_RSSI_MASK_REV_GE129		0x03FF
#define PRXS_USER_RSSI_REV_GE129(rxh, user)	(D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_rem[22 + user*3]) & \
						PRXS_USER_RSSI_MASK_REV_GE129)

#define PRXS_USER_FREQ_ERROR_MASK_REV_GE129		0xFFFF
#define PRXS_USER_FREQ_ERROR_REV_GE129(rxh, user)	(D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_rem[23 + user*3]) & \
						PRXS_USER_FREQ_ERROR_MASK_REV_GE129)

/* per user info for ulmumimo stats (rxstatus bytes v2p6) */
#define PRXS_USER_SNRDELTA_MASK_REV_GE129		0xFC00
#define PRXS_USER_SNRDELTA_REV_GE129(rxh, user)	((D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_rem[21 + user*3]) & \
						PRXS_USER_SNRDELTA_MASK_REV_GE129) >> 10)

#define PRXS_USER_PREEMPTED_MASK_REV_GE129		0x0100
#define PRXS_USER_PREEMPTED_REV_GE129(rxh, user)	((D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_rem[21 + user*3]) & \
						PRXS_USER_PREEMPTED_MASK_REV_GE129) >> 8)

/* tracked freq offset infor */
#define PRXS_TRACKED_FREQ_L_MASK_REV_GE129 	0xFC00
#define PRXS_TRACKED_FREQ_L_REV_GE129(rxh)	((D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_rem[18]) & \
						PRXS_TRACKED_FREQ_L_MASK_REV_GE129) >> 10)

#define PRXS_TRACKED_FREQ_H_MASK_REV_GE129	0x3FFF
#define PRXS_TRACKED_FREQ_H_REV_GE129(rxh)	(D11PHYRXSTS_GE129_ACCESS_VAL(rxh, \
						PhyRxStatus_rem[19]) & \
						PRXS_TRACKED_FREQ_H_MASK_REV_GE129)

#define PRXS_TRACKED_FREQ_REV_GE129(rxh)	((uint32)PRXS_TRACKED_FREQ_L_REV_GE129(rxh) + \
						((uint32)PRXS_TRACKED_FREQ_H_REV_GE129(rxh) << 6))

/** --------------------  11BE/EHTPHY (rev >= 133) PhyRx Status defs ----------------------- */
/* BE PhyRxStatus_0: */
#define PRXS0_INV_UNSRATE_GE133		0x0040		/**< Invalidate if EHT, rsvd otherwise */
#define PRXS0_HWRSSI_FORMAT_GE133	0x0400		/**< HW RSSI Format; 0- old, 1- new */
#define PRXS0_PKT_ABORT_GE133		0x0800		/**< Indicates if packet abort happened */
#define PRXS0_UNUSED_GE133		0x2000
#define PRXS0_CPLTF_SZ_GE133		0xC000		/**<
							 * Indicate ngi/sgi or CP_LTF_SIZE
							 * 11n/11ac: 0, ngi; 1, sgi
							 * 11ax: CP_LTF_SIZE
							 */

/* BE PhyRxStatus_1: */
#define PRXS1_BEPHY_SUBBAND_MASK	0xFFFF		/**< FinalBWClassification: 16-bit field
							 * of sub-bands occupied by Rx fram
							 */
#define PRXS1_BEPHY_SUBBAND_SHIFT	0

/* BE PhyRxStatus_5: */
#define PRXS5_CHBWINNONHT_MASK_REV_GE133	0x1800
#define PRXS5_CHBWINNONHT_REV_GE133(rxh)	(D11PHYRXSTS_GE133_ACCESS_VAL(rxh, \
						PhyRxStatus_5) & \
						PRXS5_CHBWINNONHT_MASK_REV_GE133)

#define PRXS5_DYNBWINNONHT_MASK_REV_GE133	0x2000
#define PRXS5_DYNBWINNONHT_REV_GE133(rxh)	(D11PHYRXSTS_GE133_ACCESS_VAL(rxh, \
						PhyRxStatus_5) & \
						PRXS5_DYNBWINNONHT_MASK_REV_GE133)

#define PRXS5_OBSS_GE133			0xC000		/**< OBSS mitigation state */

/* common info for ULOFDMA stats */
#define PRXS_NUM_ULOFDMA_USERS_MASK_REV_GE133		0xFF00
#define PRXS_NUM_ULOFDMA_USERS_SHIFT_REV_GE133		8
#define PRXS_NUM_ULOFDMA_USERS_REV_GE133(rxh)		\
	((D11PHYRXSTS_GE133_ACCESS_VAL(rxh, PhyRxStatus_rem[8]) & \
	PRXS_NUM_ULOFDMA_USERS_MASK_REV_GE133) >> PRXS_NUM_ULOFDMA_USERS_SHIFT_REV_GE133)

#define PRXS_LEN_REV_GE133(rxh)		\
	D11PHYRXSTS_GE133_ACCESS_VAL(rxh, PhyRxStatusLen)

#define PRXS_LEN_REV_GE129(rxh)		\
	D11PHYRXSTS_GE129_ACCESS_VAL(rxh, PhyRxStatusLen)

#define PRXS_MU_FSTR_ERROR_MASK_REV_GE133		0x00FF
#define PRXS_MU_FSTR_ERROR_REV_GE133(rxh)		\
	(D11PHYRXSTS_GE133_ACCESS_VAL(rxh, PhyRxStatus_rem[14]) & PRXS_MU_FSTR_ERROR_MASK_REV_GE133)

#define PRXS_MU_ERROR_CODE_MASK_REV_GE133		0xF800
#define PRXS_MU_ERROR_CODE_SHIFT_REV_GE133		11
#define PRXS_MU_ERROR_CODE_REV_GE133(rxh)		\
	((D11PHYRXSTS_GE133_ACCESS_VAL(rxh, PhyRxStatus_rem[14]) & \
	PRXS_MU_ERROR_CODE_MASK_REV_GE133) >> PRXS_MU_ERROR_CODE_SHIFT_REV_GE133)

/* per user info for UL OFDMA/MUMIMO stats */
#define PRXS_USER_MAC_IDX_MASK_REV_GE133		0x00FF
#define PRXS_USER_MAC_IDX_REV_GE133(rxh, user)		\
	(D11PHYRXSTS_GE133_ACCESS_VAL(rxh, PhyRxStatus_rem[15 + (user * 3)]) & \
	PRXS_USER_MAC_IDX_MASK_REV_GE133)

#define PRXS_USER_PREEMPTED_MASK_REV_GE133		0x0100
#define PRXS_USER_PREEMPTED_REV_GE133(rxh, user)	\
	((D11PHYRXSTS_GE133_ACCESS_VAL(rxh, PhyRxStatus_rem[15 + (user * 3)]) & \
	PRXS_USER_PREEMPTED_MASK_REV_GE133) >> 8)

#define PRXS_USER_SNRDELTA_MASK_REV_GE133		0xFC00
#define PRXS_USER_SNRDELTA_SHIFT_REV_GE133		10
#define PRXS_USER_SNRDELTA_REV_GE133(rxh, user)		\
	((D11PHYRXSTS_GE133_ACCESS_VAL(rxh, PhyRxStatus_rem[15 + (user * 3)]) & \
	PRXS_USER_SNRDELTA_MASK_REV_GE133) >> PRXS_USER_SNRDELTA_SHIFT_REV_GE133)

#define PRXS_USER_RSSI_MASK_REV_GE133			0x03FF
#define PRXS_USER_RSSI_REV_GE133(rxh, user)		\
	(D11PHYRXSTS_GE133_ACCESS_VAL(rxh, PhyRxStatus_rem[16 + (user * 3)]) & \
	PRXS_USER_RSSI_MASK_REV_GE133)

#define PRXS_USER_SNR_MASK_REV_GE133			0xFC00
#define PRXS_USER_SNR_SHIFT_REV_GE133			10
#define PRXS_USER_SNR_REV_GE133(rxh, user)		\
	((D11PHYRXSTS_GE133_ACCESS_VAL(rxh, PhyRxStatus_rem[16 + (user * 3)]) & \
	PRXS_USER_SNR_MASK_REV_GE133) >> PRXS_USER_SNR_SHIFT_REV_GE133)

#define PRXS_USER_FREQ_ERROR_MASK_REV_GE133		0xFFFF
#define PRXS_USER_FREQ_ERROR_REV_GE133(rxh, user)	\
	(D11PHYRXSTS_GE133_ACCESS_VAL(rxh, PhyRxStatus_rem[17 + (user * 3)]) & \
	PRXS_USER_FREQ_ERROR_MASK_REV_GE133)

/* Tracked frequency offset (High-resolution) */
#define PRXS_TRACKED_FREQ_L_MASK_REV_GE133	0xFFFF
#define PRXS_TRACKED_FREQ_L_REV_GE133(rxh)	\
	(D11PHYRXSTS_GE133_ACCESS_VAL(rxh, PhyRxStatus_rem[12]) & \
	PRXS_TRACKED_FREQ_L_MASK_REV_GE133)

#define PRXS_TRACKED_FREQ_H_MASK_REV_GE133	0x001F
#define PRXS_TRACKED_FREQ_H_REV_GE133(rxh)	\
	(D11PHYRXSTS_GE133_ACCESS_VAL(rxh, PhyRxStatus_rem[13]) & \
	PRXS_TRACKED_FREQ_H_MASK_REV_GE133)

#define PRXS_TRACKED_FREQ_REV_GE133(rxh)	((uint32)PRXS_TRACKED_FREQ_L_REV_GE133(rxh) + \
						((uint32)PRXS_TRACKED_FREQ_H_REV_GE133(rxh) << 16))

/** --------------------  Phy type independent PhyRx Status defs ----------------------- */

/**
 * ACPHY PhyRxStatus0 SubBand (FinalBWClassification) bit defs
 * FinalBWClassification is a 4 bit field, each bit representing one 20MHz sub-band
 * of a channel.
 */
enum prxs_subband {
	PRXS_SUBBAND_20LL = 0x0001,
	PRXS_SUBBAND_20LU = 0x0002,
	PRXS_SUBBAND_20UL = 0x0004,
	PRXS_SUBBAND_20UU = 0x0008,
	PRXS_SUBBAND_40L  = 0x0003,
	PRXS_SUBBAND_40U  = 0x000C,
	PRXS_SUBBAND_80   = 0x000F,
	PRXS_SUBBAND_20LLL = 0x0001,
	PRXS_SUBBAND_20LLU = 0x0002,
	PRXS_SUBBAND_20LUL = 0x0004,
	PRXS_SUBBAND_20LUU = 0x0008,
	PRXS_SUBBAND_20ULL = 0x0010,
	PRXS_SUBBAND_20ULU = 0x0020,
	PRXS_SUBBAND_20UUL = 0x0040,
	PRXS_SUBBAND_20UUU = 0x0080,
	PRXS_SUBBAND_40LL = 0x0003,
	PRXS_SUBBAND_40LU = 0x000c,
	PRXS_SUBBAND_40UL = 0x0030,
	PRXS_SUBBAND_40UU = 0x00c0,
	PRXS_SUBBAND_80L = 0x000f,
	PRXS_SUBBAND_80U = 0x00f0,
	PRXS_SUBBAND_160 = 0x00ff,
	PRXS_SUBBAND_20LLLL = 0x0001,
	PRXS_SUBBAND_20LLLU = 0x0002,
	PRXS_SUBBAND_20LLUL = 0x0004,
	PRXS_SUBBAND_20LLUU = 0x0008,
	PRXS_SUBBAND_20LULL = 0x0010,
	PRXS_SUBBAND_20LULU = 0x0020,
	PRXS_SUBBAND_20LUUL = 0x0040,
	PRXS_SUBBAND_20LUUU = 0x0080,
	PRXS_SUBBAND_20ULLL = 0x0100,
	PRXS_SUBBAND_20ULLU = 0x0200,
	PRXS_SUBBAND_20ULUL = 0x0400,
	PRXS_SUBBAND_20ULUU = 0x0800,
	PRXS_SUBBAND_20UULL = 0x1000,
	PRXS_SUBBAND_20UULU = 0x2000,
	PRXS_SUBBAND_20UUUL = 0x4000,
	PRXS_SUBBAND_20UUUU = 0x8000,
	PRXS_SUBBAND_40LLL  = 0x0003,
	PRXS_SUBBAND_40LLU  = 0x000c,
	PRXS_SUBBAND_40LUL  = 0x0030,
	PRXS_SUBBAND_40LUU  = 0x00c0,
	PRXS_SUBBAND_40ULL  = 0x0300,
	PRXS_SUBBAND_40ULU  = 0x0c00,
	PRXS_SUBBAND_40UUL  = 0x3000,
	PRXS_SUBBAND_40UUU  = 0xc000,
	PRXS_SUBBAND_80LL   = 0x000f,
	PRXS_SUBBAND_80LU   = 0x00f0,
	PRXS_SUBBAND_80UL   = 0x0f00,
	PRXS_SUBBAND_80UU   = 0xf000,
	PRXS_SUBBAND_160L   = 0x00ff,
	PRXS_SUBBAND_160U   = 0xff00,
	PRXS_SUBBAND_320    = 0xffff
};

enum prxs_subband_bphy {
	PRXS_SUBBAND_BPHY_20L = 0x0000,
	PRXS_SUBBAND_BPHY_20U = 0x0001
};

/** Get Rx power on ANT 0 */
#define PHY_RXPWR_ANT0(rev, rxh)	RXPWR_ANT0_REV_GE129(rxh)

/** Get Rx power on ANT 1 */
#define PHY_RXPWR_ANT1(rev, rxh)	RXPWR_ANT1_REV_GE129(rxh)

/** Get Rx power on ANT 2 */
#define PHY_RXPWR_ANT2(rev, rxh)	RXPWR_ANT2_REV_GE129(rxh)

/** Get Rx power on ANT 3 */
#define PHY_RXPWR_ANT3(rev, rxh)	RXPWR_ANT3_REV_GE129(rxh)

/* PHY RX status "Frame Type" field mask. */
#define PRXS_FT_MASK			PRXS0_FT_MASK_GE129

#define D11PPDU_FT(wrxh, rxh, rev)		\
	((D11RXHDR_IS_PHYRXPKT(wrxh) ? (D11PHYRXPKT_ACCESS_VAL(wrxh, rev, RxStatus2) >> 8) :	\
	(D11RXHDR_ACCESS_VAL(rxh, RxStatus2) >> 8)) & PRXS_FT_MASK)

#define PRXS_FMT_MASK			PRXS0_FMT_MASK_GE129

#define PRXS_FMT_SHIFT			PRXS0_FMT_SHIFT_GE129

#define D11PPDU_FMT(wrxh, rxh, rev)		\
	(((D11RXHDR_IS_PHYRXPKT(wrxh) ? (D11PHYRXPKT_ACCESS_VAL(wrxh, rev, RxStatus2) >> 8) :	\
	(D11RXHDR_ACCESS_VAL(rxh, RxStatus2) >> 8)) &						\
	PRXS_FMT_MASK) >> PRXS_FMT_SHIFT)
#define D11PPDU_HEF D11PPDU_FMT /* defined for compat with PHY component; to be removed */

#define PRXS_FTFMT_MASK			PRXS0_FTFMT_MASK_GE129

#define D11PPDU_FTFMT(wrxh, rxh, rev)		\
	((D11RXHDR_IS_PHYRXPKT(wrxh) ? (D11PHYRXPKT_ACCESS_VAL(wrxh, rev, RxStatus2) >> 8) :	\
	(D11RXHDR_ACCESS_VAL(rxh, RxStatus2) >> 8)) & PRXS_FTFMT_MASK)

/* Short Preamble bitmask */
#define PRXS_SHORTPMBL			PRXS0_SHORTH_GE129

/* HETB Rate info. */
#define HETB_ULRTINFO(rxh, rev)			D11RXHDR_GE129_ACCESS_VAL(rxh, UlRtInfo)

/* Dynamic Bandwidth support info */
#define PRXS_PHY_DYNBWINNONHT(rev, rxh)		(D11REV_GE(rev, 133) ? \
	PRXS5_DYNBWINNONHT_REV_GE133(rxh) : PRXS4_DYNBWINNONHT_REV_GE129(rxh))

/* Packet Bandwidth info */
#define PRXS_PHY_CHBWINNONHT(rev, rxh)		(D11REV_GE(rev, 133) ? \
	PRXS5_CHBWINNONHT_REV_GE133(rxh) : PRXS4_CHBWINNONHT_REV_GE129(rxh))

/* Phy Independent ULOFMA stats Macros */
#define	PRXS_COMMON_INFO_LEN_GE133	 42
#define	PRXS_ULOFDMA_PER_USER_LEN_GE133	 6

/* common info for ulofdma stats */
#define PRXS_LEN(rev, rxh) \
	(D11REV_GE(rev, 133) ? PRXS_LEN_REV_GE133(rxh) : \
	 PRXS_LEN_REV_GE129(rxh))

#define PRXS_NUM_ULOFDMA_USERS(rev, rxh) \
	(D11REV_GE(rev, 133) ? PRXS_NUM_ULOFDMA_USERS_REV_GE133(rxh) : \
	 PRXS_NUM_ULOFDMA_USERS_REV_GE129(rxh))

#define PRXS_MU_FSTR_ERROR(rev, rxh) \
	(D11REV_GE(rev, 133) ? PRXS_MU_FSTR_ERROR_REV_GE133(rxh) : \
	PRXS_MU_FSTR_ERROR_REV_GE129(rxh))

#define PRXS_MU_ERROR_CODE(rev, rxh) \
	(D11REV_GE(rev, 133) ? PRXS_MU_ERROR_CODE_REV_GE133(rxh) : \
	PRXS_MU_ERROR_CODE_REV_GE129(rxh))

/* per user info for ulofdma stats */
#define PRXS_USER_MAC_IDX(rev, rxh, user) \
	(D11REV_GE(rev, 133) ? PRXS_USER_MAC_IDX_REV_GE133(rxh, user) : \
	PRXS_USER_MAC_IDX_REV_GE129(rxh, user))

#define PRXS_USER_SNR(rev, rxh, user) \
	(D11REV_GE(rev, 133) ? PRXS_USER_SNR_REV_GE133(rxh, user) : \
	PRXS_USER_SNR_REV_GE129(rxh, user))

#define PRXS_USER_RSSI(rev, rxh, user) \
	(D11REV_GE(rev, 133) ? PRXS_USER_RSSI_REV_GE133(rxh, user) : \
	PRXS_USER_RSSI_REV_GE129(rxh, user))

#define PRXS_USER_FREQ_ERROR(rev, rxh, user) \
	(D11REV_GE(rev, 133) ? PRXS_USER_FREQ_ERROR_REV_GE133(rxh, user) : \
	PRXS_USER_FREQ_ERROR_REV_GE129(rxh, user))

/* per user info for ulmumimo stats */
#define PRXS_USER_SNRDELTA(rev, rxh, user) \
	(D11REV_GE(rev, 133) ? PRXS_USER_SNRDELTA_REV_GE133(rxh, user) : \
	PRXS_USER_SNRDELTA_REV_GE129(rxh, user))

#define PRXS_USER_PREEMPTED(rev, rxh, user) \
	(D11REV_GE(rev, 133) ? PRXS_USER_PREEMPTED_REV_GE133(rxh, user) : \
	PRXS_USER_PREEMPTED_REV_GE129(rxh, user))

/* Tracked freq offset (High-resolution) */
#define PRXS_TRACKED_FREQ_L(rev, rxh) \
	(D11REV_GE(rev, 133) ? PRXS_TRACKED_FREQ_L_REV_GE133(rxh) : \
	PRXS_TRACKED_FREQ_L_REV_GE129(rxh))

#define PRXS_TRACKED_FREQ_H(rev, rxh) \
	(D11REV_GE(rev, 133) ? PRXS_TRACKED_FREQ_H_REV_GE133(rxh) : \
	PRXS_TRACKED_FREQ_H_REV_GE129(rxh))

#define PRXS_TRACKED_FREQ(rev, rxh) \
	(D11REV_GE(rev, 133) ? PRXS_TRACKED_FREQ_REV_GE133(rxh) : PRXS_TRACKED_FREQ_REV_GE129(rxh))

/** Get RxStatus1 */
#define PHY_RXSTATUS1(rev, wrxh, rxh)	\
	(D11RXHDR_IS_PHYRXPKT(wrxh) ? D11PHYRXPKT_ACCESS_VAL(wrxh, rev, RxStatus1) :	\
	D11RXHDR_ACCESS_VAL(rxh, RxStatus1))

/* ------------------------------- Ucode RxStatus Defs --------------------------- */
/* ucode RxStatus1: */
#define	RXS_BCNSENT		0x8000
#define	RXS_GRANTBT		0x2000		/* Indicate medium given to BT */
#define	RXS_SECKINDX_MASK	0x7FE0
#define	RXS_SECKINDX_SHIFT	5
#define	RXS_DECERR		(1 << 4)
#define	RXS_DECATMPT		(1 << 3)
#define	RXS_PBPRES		(1 << 2)	/**< PAD bytes to make IP data 4 bytes aligned */
#define	RXS_FMPDU		(1 << 2)	/**< First MPDU in AMPDU (rev >=128) */
#define	RXS_RESPFRAMETX		(1 << 1)
#define	RXS_FCSERR		(1 << 0)

/* ucode RxStatus2: */
#define RXS_AMSDU_MASK		1
#define RXS_AGGTYPE_MASK	0x6
#define RXS_AGGTYPE_SHIFT	1
#define RXS_AMSDU_FIRST		1
#define RXS_AMSDU_INTERMEDIATE	0
#define RXS_AMSDU_LAST		2
#define RXS_AMSDU_N_ONE		3
#define RXS_TKMICATMPT		(1 << 3)
#define RXS_TKMICERR		(1 << 4)
#define RXS_PHYRXST_PRISEL_CLR	(1 << 5)
						/* packet was received while the antenna	*/
						/* (prisel) had been granted to BT.		*/
#define	RXS_S_MPDU		(1 << 7)	/**< Identify S MPDU frame */
#define RXS_PHYRXST_VALID	(1 << 8)
#define RXS_BCNCLSG		(1 << 9)	/**< Coleasced beacon packet */
#define RXS_RXANT_MASK		0x3
#define RXS_RXANT_SHIFT_LT80	12
#define RXS_RXANT_SHIFT_GE80	5

#define RXS_TOF_AVB_INDEX_MASK	0x7
#define RXS_TOF_AVB_INDEX_SHIFT	12
#define	RXS_TOFINFO		0x8000		/**< Rxed measurement frame processed by ucode */

/* ucode RxStatus3 */
#define RXS_SEQNUM_MASK		0xFFF		/* Rx Status Sequence number */

/* Bit definitions for MRXS word for short rx status. */
/* RXSS = RX Status Short */
#define RXSS_AMSDU_MASK         1	/**< 1: AMSDU */
#define RXSS_AGGTYPE_MASK     0x6	/**< 0 intermed, 1 first, 2 last, 3 single/non-AMSDU */
#define	RXSS_AGGTYPE_SHIFT      1
#define RXSS_PBPRES       (1 << 3)	/**< two-byte PAD prior to plcp */
#define RXSS_HDRSTS       (1 << 4)	/**< header conversion status. 1 enabled, 0 disabled */
#define RXSS_RES_MASK        0xE0	/**< reserved */
#define RXSS_MSDU_CNT_MASK 0xFF00	/**< index of this AMSDU sub-frame in the AMSDU */
#define RXSS_MSDU_CNT_SHIFT     8

/* RxChan */
#define RXS_CHAN_40		0x1000
#define RXS_CHAN_5G		0x0800
#define	RXS_CHAN_ID_MASK	0x07f8
#define	RXS_CHAN_ID_SHIFT	3

/** RxStatus3: PhyRx Status seqeunce number */
#define	D11RXHDR_GE129_SEQNUM(rxh)								\
	(D11RXHDR_GE129_ACCESS_VAL(rxh, RxStatus3) & RXS_SEQNUM_MASK)

/* uCode M_MY_BSSCOLOR definition */
#define D11_HE_AP_BSSCOLOR_MASK		0x3f	/* bit 0..5 */
#define D11_HE_AP_BSSCOLOR_SHIFT	0
#define D11_HE_AP_BSSCOLOR_DIS_MASK	0x80	/* bit 7 */
#define D11_HE_AP_BSSCOLOR_DIS_SHIFT	7
#define D11_HE_STA_BSSCOLOR_MASK	0x3f00	/* bit 8..13 */
#define D11_HE_STA_BSSCOLOR_SHIFT	8
#define D11_HE_STA_BSSCOLOR_DIS_MASK	0x8000	/* bit 15 */
#define D11_HE_STA_BSSCOLOR_DIS_SHIFT	15

#define C_BTCX_AGGOFF_BLE		(1 << 0)
#define C_BTCX_AGGOFF_A2DP		(1 << 1)
#define C_BTCX_AGGOFF_PER		(1 << 2)

#define BTCX_HFLG_NO_A2DP_BFR		(1 << 0) /**< no check a2dp buffer */
#define BTCX_HFLG_NO_CCK		(1 << 1) /**< no cck rate for null or cts2self */
#define BTCX_HFLG_NO_OFDM_FBR		(1 << 2) /**< no ofdm fbr for null or cts2self */
#define	BTCX_HFLG_NO_INQ_DEF		(1 << 3) /**< no defer inquery */
#define	BTCX_HFLG_GRANT_BT		(1 << 4) /**< always grant bt */
#define BTCX_HFLG_ANT2WL		(1 << 5) /**< force prisel to wl */
#define BTCX_HFLG_PS4ACL		(1 << 7) /**< use ps null for unsniff acl */
#define BTCX_HFLG_DYAGG			(1 << 8) /**< dynamic tx aggregation */
#define BTCX_HFLG_SKIPLMP		(1 << 10) /**< no LMP check for 4331 (w 20702 A1/A3) */

#define BTCX_HFLG2_TRAP_RFACTIVE		(1 << 0) /* trap when RfActive too long */
#define BTCX_HFLG2_TRAP_TXCONF		(1 << 1) /* trap when coex grants txconf late */
#define BTCX_HFLG2_TRAP_ANTDLY		(1 << 2) /* trap when coex grants antdly late */
#define BTCX_HFLG2_TRAP_BTTYPE		(1 << 3) /* trap when illegal BT tasktype receive */
/* Bit definitions for M_BTCX_CONFIG */
#define BTCX_CONFIG_FORCE_TRAP		(1 << 13) /* Force a specific BTCoex TRAP when set */

/* BTCX_CONFIG bits */
#define	C_BTCX_CONFIG_LOW_RSSI		(1 << 7)
#define C_BTCX_CONFIG_BT_STROBE		(1 << 9)
#define C_BTCX_CONFIG_SCO_PROT		(1 << 10)
#define C_BTCX_CFG_CMN_CTS2SELF		(1 << 11)

#define BTC_PARAMS_FW_START_IDX		1000	/**< starting index of FW only btc params */
/** BTC_PARAMS_FW definitions */
typedef enum
{
	// allow rx-agg to be re-enabled after SCO session completes
	BTC_FW_RX_REAGG_AFTER_SCO	= BTC_PARAMS_FW_START_IDX,
	// RSSI threshold at which SCO grant/deny limits are changed dynamically
	BTC_FW_RSSI_THRESH_SCO		= BTC_PARAMS_FW_START_IDX + 1,
	// Enable the dynamic LE scan priority
	BTC_FW_ENABLE_DYN_LESCAN_PRI	= BTC_PARAMS_FW_START_IDX + 2,
	// If Tput(mbps) is above this, then share antenna with BT's LE_SCAN packet type.
	BTC_FW_LESCAN_LO_TPUT_THRESH	= BTC_PARAMS_FW_START_IDX + 3,
	// If Tput(mbps) is below this, then share antenna with BT's LE_SCAN packet type.
	// sampled once a second.
	BTC_FW_LESCAN_HI_TPUT_THRESH	= BTC_PARAMS_FW_START_IDX + 4,
	// Numbers of denials before granting LS scans
	BTC_FW_LESCAN_GRANT_INT		= BTC_PARAMS_FW_START_IDX + 5,
	// number of times algorighm changes lescn pri
	BTC_FW_LESCAN_ALG_CNT		= BTC_PARAMS_FW_START_IDX + 6,
	// RSSI threshold at which aggregation will be disabled during frequent BLE activity
	BTC_FW_RSSI_THRESH_BLE		= BTC_PARAMS_FW_START_IDX + 7,
	// AMPDU Aggregation state requested by BTC
	BTC_FW_AGG_STATE_REQ		= BTC_PARAMS_FW_START_IDX + 8,
	// Reserving space for parameters used in other projects
	BTC_FW_RSVD_1			= BTC_PARAMS_FW_START_IDX + 9,
	BTC_FW_HOLDSCO_LIMIT		= BTC_PARAMS_FW_START_IDX + 10,	// Lower Limit
	BTC_FW_HOLDSCO_LIMIT_HI		= BTC_PARAMS_FW_START_IDX + 11,	// Higher Limit
	BTC_FW_SCO_GRANT_HOLD_RATIO	= BTC_PARAMS_FW_START_IDX + 12,	// Low Ratio
	BTC_FW_SCO_GRANT_HOLD_RATIO_HI	= BTC_PARAMS_FW_START_IDX + 13,	// High Ratio
	BTC_FW_HOLDSCO_HI_THRESH	= BTC_PARAMS_FW_START_IDX + 14,	// BT Period Threshold
	BTC_FW_MOD_RXAGG_PKT_SZ_FOR_SCO	= BTC_PARAMS_FW_START_IDX + 15,
	/* Modify Rx Aggregation size when SCO/eSCO detected */
	BTC_FW_AGG_SIZE_LOW	= BTC_PARAMS_FW_START_IDX + 16,
	/* Agg size when BT period < 7500 ms */
	BTC_FW_AGG_SIZE_HIGH	= BTC_PARAMS_FW_START_IDX + 17,
	/* Agg size when BT period >= 7500 ms */
	BTC_FW_MOD_RXAGG_PKT_SZ_FOR_A2DP = BTC_PARAMS_FW_START_IDX + 18,
	BTC_FW_MAX_INDICES		// Maximum number of btc_fw sw registers
} btcParamsFirmwareDefinitions;

#define BTC_FW_NUM_INDICES		(BTC_FW_MAX_INDICES - BTC_PARAMS_FW_START_IDX)

// 1: Re-enable aggregation after SCO
#define BTC_FW_RX_REAGG_AFTER_SCO_INIT_VAL	1
#define BTC_FW_MOD_RXAGG_PKT_SZ_FOR_SCO_INIT_VAL	1
#define BTC_FW_MOD_RXAGG_PKT_SZ_FOR_A2DP_INIT_VAL	1
/* RX aggregation packet size when SCO */
#define BTC_FW_AGG_SIZE_LOW_INIT_VAL			1
/* aggregation size when BT period < BT_AMPDU_RESIZE_THRESH */
#define BTC_FW_AGG_SIZE_HIGH_INIT_VAL			2
/* aggregation size when BT period > BT_AMPDU_RESIZE_THRESH */
// 0: disable weak-rssi SCO coex feature. If > 0, adjust SCO COEX algorithm for weak RSSI scenario.
#define BTC_FW_RSSI_THRESH_SCO_INIT_VAL		0
// Enable LE Scan Priority Algorithm  0: Disable, 1: Enable
#define BTC_FW_ENABLE_DYN_LESCAN_PRI_INIT_VAL	0
// If WL Tput below 7 mbps, don't grant background LE Scans
#define BTC_FW_LESCAN_LO_TPUT_THRESH_INIT_VAL	7
// If WL Tput above 30 mbps, don't grant background LE Scans
#define BTC_FW_LESCAN_HI_TPUT_THRESH_INIT_VAL	30
// If LE Priority algorithm is triggered, grant one out of 2 LE_SCAN requests
#define BTC_FW_LESCAN_GRANT_INT_INIT_VAL	2
// If RSSI is weaker than -70 dBm and BLE activity is frequent, then disable
// RX aggregation, and clamp TX aggregation.
#define	BTC_FW_RSSI_THRESH_BLE_INIT_VAL		70
#define	BTC_FW_HOLDSCO_LIMIT_INIT_VAL		100
#define	BTC_FW_HOLDSCO_LIMIT_HI_INIT_VAL	10
#define	BTC_FW_SCO_GRANT_HOLD_RATIO_INIT_VAL	1500
#define	BTC_FW_SCO_GRANT_HOLD_RATIO_HI_INIT_VAL	1000
#define	BTC_FW_HOLDSCO_HI_THRESH_INIT_VAL	7400

#ifdef GPIO_TXINHIBIT
/* GPIO based TX_INHIBIT:SWWLAN-109270 */
typedef enum shm_macintstatus_ext_e {
	C_MISE_GPIO_TXINHIBIT_VAL_NBIT	= 0,
	C_MISE_GPIO_TXINHIBIT_INT_NBIT	= 1
} shm_macintstatus_ext_t;
#define C_MISE_GPIO_TXINHIBIT_VAL_MASK (1 << C_MISE_GPIO_TXINHIBIT_VAL_NBIT)
#define C_MISE_GPIO_TXINHIBIT_INT_MASK (1 << C_MISE_GPIO_TXINHIBIT_INT_NBIT)
#endif

/* Pktclass bit definitions from rxstatus */
#define PKTCLASS_FLOWID_MASK	0x0001
#define PKTCLASS_A1_MASK	0x0002
#define PKTCLASS_A2_MASK	0x0004
#define PKTCLASS_A3_MASK	0x0008
#define PKTCLASS_TID_MASK	0x0010
#define PKTCLASS_AMPDU_MASK	0x0020
#define PKTCLASS_AMSDU_DA_MASK	0x0040
#define PKTCLASS_AMSDU_SA_MASK	0x0080
#define PKTCLASS_FC_MASK	0x0100

/* HWA2.a block in 43684 behaves slightly different than expected.
 * Instead of marking AMPDU boundary on bit-5, its marking bit-5
 * as an ampdu epoch which just flips on every AMPDU.
 * So to check for a fast path, exclude AMPDU bit.
 * Below bits are also skipped.
 *
 * 1. FLOWID is not checked by HW. So skip that.
 * 2. A3 address would change when AMSDU/non-AMSDU frames come in.
 * 3. SA/DA address would change if there are multiple end points behind router.
 * With HW header conversion enabled, no need to tag same DA/SA frames.
 * Mixed frames could be sent up.
 *
 */
#define PKTCLASS_FAST_PATH_MASK		(PKTCLASS_A1_MASK | PKTCLASS_A2_MASK | PKTCLASS_FC_MASK)

/** Scratch Reg defs */
typedef enum
{
	S_RSV0 = 0,
	S_RSV1,
	S_RSV2,

	/* scratch registers for Dot11-constants */
	S_DOT11_CWMIN,		/**< CW-minimum					0x03 */
	S_DOT11_CWMAX,		/**< CW-maximum					0x04 */
	S_DOT11_CWCUR,		/**< CW-current					0x05 */
	S_DOT11_SRC_LMT,	/**< short retry count limit			0x06 */
	S_DOT11_LRC_LMT,	/**< long retry count limit			0x07 */
	S_DOT11_DTIMCOUNT,	/**< DTIM-count					0x08 */

	/* Tx-side scratch registers */
	S_SEQ_NUM,		/**< hardware sequence number reg			0x09 */
	S_SEQ_NUM_FRAG,		/**< seq-num for frags (Set at the start os MSDU	0x0A */
	S_FRMRETX_CNT,		/**< frame retx count				0x0B */
	S_SSRC,			/**< Station short retry count			0x0C */
	S_SLRC,			/**< Station long retry count			0x0D */
	S_EXP_RSP,		/**< Expected response frame			0x0E */
	S_OLD_BREM,		/**< Remaining backoff ctr			0x0F */
	S_OLD_CWWIN,		/**< saved-off CW-cur				0x10 */
	S_TXECTL,		/**< TXE-Ctl word constructed in scr-pad		0x11 */
	S_CTXTST,		/**< frm type-subtype as read from Tx-descr	0x12 */

	/* Rx-side scratch registers */
	S_RXTST,		/**< Type and subtype in Rxframe			0x13 */

	/* Global state register */
	S_STREG,		/**< state storage actual bit maps below		0x14 */

	S_TXPWR_SUM,		/**< Tx power control: accumulator		0x15 */
	S_TXPWR_ITER,		/**< Tx power control: iteration			0x16 */
	S_RX_FRMTYPE,		/**< Rate and PHY type for frames			0x17 */
	S_THIS_AGG,		/**< Size of this AGG (A-MSDU)			0x18 */

	S_KEYINDX,		/*						0x19 */
	S_RXFRMLEN,		/**< Receive MPDU length in bytes			0x1A */

	/* Receive TSF time stored in SCR */
	S_RXTSFTMRVAL_WD3,	/**< TSF value at the start of rx			0x1B */
	S_RXTSFTMRVAL_WD2,	/**< TSF value at the start of rx			0x1C */
	S_RXTSFTMRVAL_WD1,	/**< TSF value at the start of rx			0x1D */
	S_RXTSFTMRVAL_WD0,	/**< TSF value at the start of rx			0x1E */
	S_RXSSN,		/**< Received start seq number for A-MPDU BA	0x1F */
	S_RXQOSFLD,		/**< Rx-QoS field (if present)			0x20 */

	/* Scratch pad regs used in microcode as temp storage */
	S_TMP0,			/**< stmp0					0x21 */
	S_TMP1,			/**< stmp1					0x22 */
	S_TMP2,			/**< stmp2					0x23 */
	S_TMP3,			/**< stmp3					0x24 */
	S_TMP4,			/**< stmp4					0x25 */
	S_TMP5,			/**< stmp5					0x26 */
	S_PRQPENALTY_CTR,	/**< Probe response queue penalty counter		0x27 */
	S_ANTCNT,		/**< unsuccessful attempts on current ant.	0x28 */
	S_SYMBOL,		/**< flag for possible symbol ctl frames		0x29 */
	S_RXTP,			/**< rx frame type				0x2A */
	S_STREG2,		/**< extra state storage				0x2B */
	S_STREG3,		/**< even more extra state storage		0x2C */
	S_STREG4,		/**< ...						0x2D */
	S_STREG5,		/**< remember to initialize it to zero		0x2E */

	S_RXBW,			/**< rx bandwidth, from phyreg 0x143		0x2F */
	S_UPTR,			/* Use this to initialize utrace */
	S_ADJPWR_IDX,
	S_CUR_PTR,		/**< Temp pointer for A-MPDU re-Tx SHM table	0x32 */
	S_REVID4,		/**< 0x33 */
	S_INDX,			/**< 0x34 */
	S_MBS_NBCN,		/**< 0x35 */
	S_BTCX_RF_ACTIVE,	/**< 0x36 RF_ACTIVE bits from mult-core BT */
	S_BTCX_STATE,		/**< 0x37 BTCX state bits */
	S_BTCX_WLAN_GPIO,	/**< 0x38 3-wire BT Coex WLAN active/TX_CONF GPIO bit */
	S_ADDR4,		/**< 0x39 */
	S_ADDR5,		/**< 0x3A */
	S_TMP6,			/**< 0x3B */
	S_KEYINDX_BU,		/**< Backup for Key index			0x3C */
	S_MFGTEST_TMP0,		/**< Temp register used for RX test calculations	0x3D */
	S_RXESN,		/**< Received end sequence number for A-MPDU BA	0x3E */
	S_STREG6,		/**< 0x3F */
} ePsmScratchPadRegDefinitions;

#define C_STREG_SLOWCAL_PD_NBIT 0x00000004        /* BIT 2 slow clock cal is pending */
#define C_STREG_SLOWCAL_DN_NBIT 0x00000008        /* BIT 3 slow clock cal is done */

#define S_BEACON_INDX	S_OLD_BREM
#define S_PRS_INDX	S_OLD_CWWIN
#define S_BTCX_BT_DUR	S_REVID4
#define S_PHYTYPE	S_SSRC
#define S_PHYVER	S_SLRC
#define S_TXVFREE_BMP	0x58
#define	S_TXVUSE_BMP	0x59
#define	S_SNDAGE_THRSH	0x63

/* IHR PHY_CTRL STAT values */
#define PHY_CTRL_MC		(1 << 1)
#define PHY_CTRL_RESTORESTART	(1 << 14)

/* IHR TSF_GPT STAT values */
#define TSF_GPT_PERIODIC	(1 << 12)
#define TSF_GPT_ADJTSF		(1 << 13)
#define TSF_GPT_USETSF		(1 << 14)
#define TSF_GPT_ENABLE		(1 << 15)

/* IHR SLOW_CTRL values */
#define SLOW_CTRL_PDE		(1 << 0)
#define SLOW_CTRL_FD		(1 << 8)

/* PSO CTRL values */
#define PSO_FRM_SUPPRESS	(1 << 8)
#define PSO_MODE		(1 << 0)

/** ucode mac statistic counters in shared memory */
#define MACSTAT_OFFSET_SZ 64

/* MACSTAT offset to SHM address */
#define MACSTAT_ADDR(x, offset) (M_PSM2HOST_STATS(x) + 2 * (offset))

/** ucode mac statistic counters offset in shared memory */
typedef enum {
	MCSTOFF_TXFRAME = 0,
	MCSTOFF_TXRTSFRM = 1,
	MCSTOFF_TXCTSFRM = 2,
	MCSTOFF_TXACKFRM = 3,
	MCSTOFF_TXDNLFRM = 4,
	MCSTOFF_TXBCNFRM = 5,		/**< 5 */
	MCSTOFF_TXFUNFL = 6,		/**< 6ea (number of tx/rx fifo) */
	MCSTOFF_TXAMPDU = 12,
	MCSTOFF_TXMPDU = 13,
	MCSTOFF_TXTPLUNFL = 14,
	MCSTOFF_TXPHYERR = 15,
	MCSTOFF_RXGOODUCAST = 16,
	MCSTOFF_RXGOODOCAST = 17,
	MCSTOFF_RXFRMTOOLONG = 18,
	MCSTOFF_RXFRMTOOSHRT = 19,
	MCSTOFF_RXANYERR = 20,		/**< 20 */
	MCSTOFF_RXBADFCS = 21,
	MCSTOFF_RXBADPLCP = 22,
	MCSTOFF_RXCRSGLITCH = 23,
	MCSTOFF_RXSTRT = 24,
	MCSTOFF_RXDFRMUCASTMBSS = 25,	/**< 25 */
	MCSTOFF_RXMFRMUCASTMBSS = 26,
	MCSTOFF_RXCFRMUCAST = 27,
	MCSTOFF_RXRTSUCAST = 28,
	MCSTOFF_RXCTSUCAST = 29,
	MCSTOFF_RXACKUCAST = 30,		/**< 30 */
	MCSTOFF_RXDFRMOCAST = 31,
	MCSTOFF_RXMFRMOCAST = 32,
	MCSTOFF_RXCFRMOCAST = 33,
	MCSTOFF_RXRTSOCAST = 34,
	MCSTOFF_RXCTSOCAST = 35,		/**< 35 */
	MCSTOFF_RXDFRMMCAST = 36,
	MCSTOFF_RXMFRMMCAST = 37,
	MCSTOFF_RXCFRMMCAST = 38,
	MCSTOFF_RXBEACONMBSS = 39,
	MCSTOFF_RXDFRMUCASTOBSS = 40,	/**< 40 */
	MCSTOFF_RXBEACONOBSS = 41,
	MCSTOFF_RXRSPTMOUT = 42,
	MCSTOFF_BCNTXCANCL = 43,
	MCSTOFF_RXNODELIM = 44,
	MCSTOFF_RXF0OVFL = 45,		/**< 45 */
	MCSTOFF_RXF1OVFL = 46,		/**< correv >= 40 */
	MCSTOFF_DBGOFF46_CNT = 46,		/**< correv < 40 */
	MCSTOFF_RXHLOVFL = 47,		/**< correv >= 40 */
	MCSTOFF_DBGOFF47_CNT = 47,		/**< correv < 40 */
	MCSTOFF_MISSBCNDBG = 48,		/**< correv >= 40 */
	MCSTOFF_DBGOFF48_CNT = 48,		/**< correv < 40 */
	MCSTOFF_PMQOVFL = 49,
	MCSTOFF_RXCGPRQFRM = 50,		/**< 50 */
	MCSTOFF_RXCGPRSQOVFL = 51,
	MCSTOFF_TXCGPRSFAIL = 52,
	MCSTOFF_TXCGPRSSUC = 53,
	MCSTOFF_PRS_TIMEOUT = 54,
	MCSTOFF_TXRTSFAIL = 55,		/**< 55 */
	MCSTOFF_TXUCAST = 56,
	MCSTOFF_TXINRTSTXOP = 57,
	MCSTOFF_RXBACK = 58,
	MCSTOFF_TXBACK = 59,
	MCSTOFF_BPHYGLITCH = 60,		/**< 60 */
	MCSTOFF_RXDROP20S = 61,		/**< correv >= 40 */
	MCSTOFF_PHYWATCH = 61,		/**< correv < 40 */
	MCSTOFF_RXTOOLATE = 62,
	MCSTOFF_BPHY_BADPLCP = 63
} macstat_offset_t;

/** ucode mac statistic counters in shared memory, base addr defined in M_UCODE_MACSTAT1 */
typedef struct macstat1 {
	uint16 txndpa;			/* + 0 (0x0) */
	uint16 txndp;			/* + 1*2 (0x2) */
	uint16 txsf;			/* + 2*2 (0x4) */
	uint16 txcwrts;			/* + 3*2 (0x6) */
	uint16 txcwcts;			/* + 4*2 (0x8) */
	uint16 txbfm;			/* + 5*2 (0xa) */
	uint16 rxndpaucast;		/* + 6*2 (0xc) */
	uint16 bferptrdy;		/* + 7*2 (0xe) */
	uint16 rxsfucast;		/* + 8*2 (0x10) */
	uint16 rxcwrtsucast;		/* + 9*2 (0x12) */
	uint16 rxcwctsucast;		/* +10*2 (0x14) */
	uint16 rx20s;			/* +11*2 (0x16) */
	uint16 bcntrim;			/* +12*2 (0x18) */
	uint16 btc_rfact_l;		/* +13*2 (0x1a) */
	uint16 btc_rfact_h;		/* +14*2 (0x1c) */
	uint16 btc_txconf_l;		/* +15*2 (0x1e) : cnt */
	uint16 btc_txconf_h;		/* +16*2 (0x20) : cnt */
	uint16 btc_txconf_durl;		/* +17*2 (0x22) : dur */
	uint16 btc_txconf_durh;		/* +18*2 (0x24) : dur */
	uint16 rxsecrssi0;		/* +19*2 (0x26) : high bin */
	uint16 rxsecrssi1;		/* +20*2 (0x28) : med bin */
	uint16 rxsecrssi2;		/* +21*2 (0x2a) : low bin */
	uint16 rxpri_durl;		/* +22*2 (0x2c) : dur */
	uint16 rxpri_durh;		/* +23*2 (0x2e) : dur */
	uint16 rxsec20_durl;		/* +24*2 (0x30) : dur */
	uint16 rxsec20_durh;		/* +25*2 (0x32) : dur */
	uint16 rxsec40_durl;		/* +26*2 (0x34) : dur */
	uint16 rxsec40_durh;		/* +27*2 (0x36) : dur */
} macstat1_t;

/* dot11 core-specific control flags */
#define SICF_MCLKE		0x0001          /* Mac core clock Enable */
#define SICF_FCLKON		0x0002          /* Force clocks On */
#define	SICF_PCLKE		0x0004		/**< PHY clock enable */
#define	SICF_PRST		0x0008		/**< PHY reset */
#define	SICF_MPCLKE_SHIFT	4
#define	SICF_MPCLKE		0x0010		/**< MAC PHY clockcontrol enable */
#define	SICF_FASTCLKRQ		0x0020		/**< bit5, introduced in rev 130 */

/* NOTE: the following bw bits only apply when the core is attached
 * to a NPHY (and corerev >= 11 which it will always be for NPHYs).
 */
#define	SICF_BWMASK		0x08c0		/**< phy clock mask (b6 & b7 & b11) */
#define SICF_BW320		0x0840		/**< 320MHz BW */
#define	SICF_BW160		0x0800		/**< 160MHz BW */
#define	SICF_BW80		0x00c0		/**< 80MHz BW */
#define	SICF_BW40		0x0080		/**< 40MHz BW (160MHz phyclk) */
#define	SICF_BW20		0x0040		/**< 20MHz BW (80MHz phyclk) */
#define	SICF_BW10		0x0000		/**< 10MHz BW (40MHz phyclk) */
#define	SICF_DAC		0x0300		/**< Highspeed DAC mode control field */
#define	SICF_GMODE		0x2000		/**< gmode enable */

/* Macmode / Phymode / Opmode are used interchangebly sometimes
 * even though they all mean the same. Going ahead with the HW
 * signal name - using phymode here on (even though we know its
 * a misnomer). Applicable to d11 corerev >= 50 ---- ACPHY only
 */
#define SICF_PHYMODE_SHIFT	16
#define	SICF_PHYMODE		0xf0000		/**< mask */

/* dot11 core-specific status flags */
#define	SISF_2G_PHY		0x0001		/**< 2.4G capable phy (corerev >= 5) */
#define	SISF_5G_PHY		0x0002		/**< 5G capable phy (corerev >= 5) */
#define	SISF_FCLKA		0x0004		/**< FastClkAvailable (corerev >= 5) */
#define	SISF_DB_PHY		0x0008		/**< Dualband phy (corerev >= 11) */

/* === End of MAC reg, Beginning of PHY(b/a/g/n) reg, radio and LPPHY regs are separated === */

#define	BPHY_REG_OFT_BASE	0x0
/* offsets for indirect access to bphy registers */
#define	BPHY_BB_CONFIG		0x01
#define	BPHY_ADCBIAS		0x02
#define	BPHY_ANACORE		0x03
#define	BPHY_PHYCRSTH		0x06
#define	BPHY_TEST		0x0a
#define	BPHY_PA_TX_TO		0x10
#define	BPHY_SYNTH_DC_TO	0x11
#define	BPHY_PA_TX_TIME_UP	0x12
#define	BPHY_RX_FLTR_TIME_UP	0x13
#define	BPHY_TX_POWER_OVERRIDE	0x14
#define	BPHY_RF_OVERRIDE	0x15
#define	BPHY_RF_TR_LOOKUP1	0x16
#define	BPHY_RF_TR_LOOKUP2	0x17
#define	BPHY_COEFFS		0x18
#define	BPHY_PLL_OUT		0x19
#define	BPHY_REFRESH_MAIN	0x1a
#define	BPHY_REFRESH_TO0	0x1b
#define	BPHY_REFRESH_TO1	0x1c
#define	BPHY_RSSI_TRESH		0x20
#define	BPHY_IQ_TRESH_HH	0x21
#define	BPHY_IQ_TRESH_H		0x22
#define	BPHY_IQ_TRESH_L		0x23
#define	BPHY_IQ_TRESH_LL	0x24
#define	BPHY_GAIN		0x25
#define	BPHY_LNA_GAIN_RANGE	0x26
#define	BPHY_JSSI		0x27
#define	BPHY_TSSI_CTL		0x28
#define	BPHY_TSSI		0x29
#define	BPHY_TR_LOSS_CTL	0x2a
#define	BPHY_LO_LEAKAGE		0x2b
#define	BPHY_LO_RSSI_ACC	0x2c
#define	BPHY_LO_IQMAG_ACC	0x2d
#define	BPHY_TX_DC_OFF1		0x2e
#define	BPHY_TX_DC_OFF2		0x2f
#define	BPHY_PEAK_CNT_THRESH	0x30
#define	BPHY_FREQ_OFFSET	0x31
#define	BPHY_DIVERSITY_CTL	0x32
#define	BPHY_PEAK_ENERGY_LO	0x33
#define	BPHY_PEAK_ENERGY_HI	0x34
#define	BPHY_SYNC_CTL		0x35
#define	BPHY_TX_PWR_CTRL	0x36
#define BPHY_TX_EST_PWR 	0x37
#define	BPHY_STEP		0x38
#define	BPHY_WARMUP		0x39
#define	BPHY_LMS_CFF_READ	0x3a
#define	BPHY_LMS_COEFF_I	0x3b
#define	BPHY_LMS_COEFF_Q	0x3c
#define	BPHY_SIG_POW		0x3d
#define	BPHY_RFDC_CANCEL_CTL	0x3e
#define	BPHY_HDR_TYPE		0x40
#define	BPHY_SFD_TO		0x41
#define	BPHY_SFD_CTL		0x42
#define	BPHY_DEBUG		0x43
#define	BPHY_RX_DELAY_COMP	0x44
#define	BPHY_CRS_DROP_TO	0x45
#define	BPHY_SHORT_SFD_NZEROS	0x46
#define	BPHY_DSSS_COEFF1	0x48
#define	BPHY_DSSS_COEFF2	0x49
#define	BPHY_CCK_COEFF1		0x4a
#define	BPHY_CCK_COEFF2		0x4b
#define	BPHY_TR_CORR		0x4c
#define	BPHY_ANGLE_SCALE	0x4d
#define	BPHY_TX_PWR_BASE_IDX	0x4e
#define	BPHY_OPTIONAL_MODES2	0x4f
#define	BPHY_CCK_LMS_STEP	0x50
#define	BPHY_BYPASS		0x51
#define	BPHY_CCK_DELAY_LONG	0x52
#define	BPHY_CCK_DELAY_SHORT	0x53
#define	BPHY_PPROC_CHAN_DELAY	0x54
#define	BPHY_DDFS_ENABLE	0x58
#define	BPHY_PHASE_SCALE	0x59
#define	BPHY_FREQ_CONTROL	0x5a
#define	BPHY_LNA_GAIN_RANGE_10	0x5b
#define	BPHY_LNA_GAIN_RANGE_32	0x5c
#define	BPHY_OPTIONAL_MODES	0x5d
#define	BPHY_RX_STATUS2		0x5e
#define	BPHY_RX_STATUS3		0x5f
#define	BPHY_DAC_CONTROL	0x60
#define	BPHY_ANA11G_FILT_CTRL	0x62
#define	BPHY_REFRESH_CTRL	0x64
#define	BPHY_RF_OVERRIDE2	0x65
#define	BPHY_SPUR_CANCEL_CTRL	0x66
#define	BPHY_FINE_DIGIGAIN_CTRL	0x67
#define	BPHY_RSSI_LUT		0x88
#define	BPHY_RSSI_LUT_END	0xa7
#define	BPHY_TSSI_LUT		0xa8
#define	BPHY_TSSI_LUT_END	0xc7
#define	BPHY_TSSI2PWR_LUT	0x380
#define	BPHY_TSSI2PWR_LUT_END	0x39f
#define	BPHY_LOCOMP_LUT		0x3a0
#define	BPHY_LOCOMP_LUT_END	0x3bf
#define	BPHY_TXGAIN_LUT		0x3c0
#define	BPHY_TXGAIN_LUT_END	0x3ff

/* Bits in BB_CONFIG: */
#define	PHY_BBC_ANT_MASK	0x0180
#define	PHY_BBC_ANT_SHIFT	7
#define	BB_DARWIN		0x1000
#define BBCFG_RESETCCA		0x4000
#define BBCFG_RESETRX		0x8000

/* Bits in phytest(0x0a): */
#define	TST_DDFS		0x2000
#define	TST_TXFILT1		0x0800
#define	TST_UNSCRAM		0x0400
#define	TST_CARR_SUPP		0x0200
#define	TST_DC_COMP_LOOP	0x0100
#define	TST_LOOPBACK		0x0080
#define	TST_TXFILT0		0x0040
#define	TST_TXTEST_ENABLE	0x0020
#define	TST_TXTEST_RATE		0x0018
#define	TST_TXTEST_PHASE	0x0007

/* phytest txTestRate values */
#define	TST_TXTEST_RATE_1MBPS	0
#define	TST_TXTEST_RATE_2MBPS	1
#define	TST_TXTEST_RATE_5_5MBPS	2
#define	TST_TXTEST_RATE_11MBPS	3
#define	TST_TXTEST_RATE_SHIFT	3

typedef struct shm_mbss_prq_entry_s shm_mbss_prq_entry_t;
BWL_PRE_PACKED_STRUCT struct shm_mbss_prq_entry_s {
	struct ether_addr ta;
	uint8 prq_info[2];
	uint8 time_stamp;
	uint8 flags;	/**< bit 0 HT STA Indication, bit 7:1 Reserved */
} BWL_POST_PACKED_STRUCT;

typedef enum shm_mbss_prq_ft_e {
	SHM_MBSS_PRQ_FT_CCK,
	SHM_MBSS_PRQ_FT_OFDM,
	SHM_MBSS_PRQ_FT_MIMO,
	SHM_MBSS_PRQ_FT_RESERVED
} shm_mbss_prq_ft_t;

#define SHM_MBSS_PRQ_FT_COUNT SHM_MBSS_PRQ_FT_RESERVED

#define SHM_MBSS_PRQ_ENT_FRAMETYPE(entry)      ((entry)->prq_info[0] & 0x3)
#define SHM_MBSS_PRQ_ENT_UPBAND(entry)         ((((entry)->prq_info[0] >> 2) & 0x1) != 0)

/** What was the index matched? */
#define SHM_MBSS_PRQ_ENT_UC_BSS_IDX(entry)     (((entry)->prq_info[0] >> 2) & 0x3)
#define SHM_MBSS_PRQ_ENT_PLCP0(entry)          ((entry)->prq_info[1])

/** Was this directed to a specific SSID or BSSID? If bit clear, quantity known */
#define SHM_MBSS_PRQ_ENT_DIR_SSID(entry) \
	((((entry)->prq_info[0] >> 6) == 0) || ((entry)->prq_info[0] >> 6) == 1)
#define SHM_MBSS_PRQ_ENT_DIR_BSSID(entry) \
	((((entry)->prq_info[0] >> 6) == 0) || ((entry)->prq_info[0] >> 6) == 2)

#define SHM_MBSS_PRQ_ENT_TIMESTAMP(entry)	((entry)->time_stamp)
/** Was the probe request from a ht STA or a legacy STA */
#define SHM_MBSS_PRQ_ENT_HTSTA(entry)		((entry)->flags & 0x1)

typedef struct d11ac_tso_s d11ac_tso_t;

BWL_PRE_PACKED_STRUCT struct d11ac_tso_s {
	uint8 flag[4];
} BWL_POST_PACKED_STRUCT;

#define TSO_F0_PASSTHROUGH     (1 << 1)

#define TSO_F1_FRAG_ALLOW      (1 << 5)
#define TSO_F1_FRAMETYPE_1     (1 << 6)
#define TSO_F1_FRAMETYPE_2     (1 << 7)
#define TSO_F1_FT_MASK         (TSO_F1_FRAMETYPE_1 | TSO_F1_FRAMETYPE_2)
#define TSO_F1_FT_SHIFT        6

#define TSO_F2_TXD_HEAD_SHORT  (1 << 0)
#define TSO_F2_EPOCH           (1 << 1)
#define TSO_F2_EPOCH_EXT       (1 << 2)
#define TSO_F2_EPOCH_MASK      (TSO_F2_EPOCH | TSO_F2_EPOCH_EXT)
#define TSO_F2_EPOCH_SHIFT     1
#define TSO_F2_AMSDU_AGGR_EN   (1 << 4)
#define TSO_F2_AMSDU_CSUM_EN   (1 << 5)
#define TSO_F2_AMSDU_FS_MID    (1 << 6)
#define TSO_F2_AMSDU_FS_LAST   (1 << 7)

/* This marks the end of a packed structure section. */
#include <packed_section_end.h>

#define SHM_BYT_CNT	0x2			/**< IHR location */
#define MAX_BYT_CNT	0x600			/**< Maximum frame len */

typedef struct {
	uint16 MacTxControlLow;		/**< mac-tx-ctl-low word */
	uint16 MacTxControlHigh;	/**< mac-tx-ctl-high word */
	uint16 PhyTxControlWord;	/**< phy control word */
	uint16 PhyTxControlWord_1;	/**< extra phy control word for mimophy */
	union {
		uint16 XtraFrameTypes;	/**< frame type for RTS/FRAG fallback (used only for AES) */
		uint16 bssenc_pos;	/**< BssEnc includes key ID , for corerev >= 42 */
	} u1;
	uint8 plcp[D11_PHY_HDR_LEN];			/**< plcp of template */

	/* For detailed definition of the above field,
	 * please see the general description of the tx descriptor
	 * at http://hwnbu-twiki.broadcom.com/bin/view/Mwgroup/TxDescriptor.
	 */

	uint16 mac_frmtype; /**< MAC frame type for GTK MSG2, can be
			     * dot11_data frame (0x20) or dot11_QoS_Data frame (0x22).
			     */
	uint16 frm_bytesize; /**< number of bytes in the template, it includes:
			      * PLCP, MAC header, IV/EIV, the data payload
			      * (eth-hdr and EAPOL-Key), TKIP MIC
			      */
	uint16 payload_wordoffset;	/**< the word offset of the data payload */

	uint16 seqnum;		/**< Sequence number for this frame */
	uint8  seciv[18]; /**< 10-byte TTAK used for TKIP, 8-byte IV/EIV.
			   * See <SecurityInitVector> in the general tx descriptor.
			   */
} wowl_templ_ctxt_t;

#define WOWL_TEMPL_CTXT_LEN 42	/**< For making sure that no PADs are needed */
#define WOWL_TEMPL_CTXT_FRMTYPE_DATA    0x2
#define WOWL_TEMPL_CTXT_FRMTYPE_QOS     0x22

/** constant tables required for AES key unwrapping for key rotation */
extern uint16 aes_invsbox[128];
extern uint16 aes_xtime9dbe[512];

/* Bits in TXE_BMCCTL */
#define BMCCTL_INITREQ_SHIFT	0
#define BMC_CTL_DONE		(1 << BMCCTL_INITREQ_SHIFT)
#define BMCCTL_RESETSTATS_SHIFT	1
#define BMCCTL_TXBUFSIZE_SHIFT	2
#define BMCCTL_LOOPBACK_SHIFT	5
#define BMCCTL_TXBUFSZ_MASK	((1 << BMCCTL_LOOPBACK_SHIFT) - (1 << BMCCTL_TXBUFSIZE_SHIFT))
#define BMCCTL_CLKGATEEN_SHIFT  8

/* Bits in TXE_BMCConfig */
#define BMCCONFIG_BUFCNT_SHIFT		0
#define BMCCONFIG_DISCLKGATE_SHIFT	13
#define BMCCONFIG_BUFCNT_MASK	((1 << BMCCONFIG_DISCLKGATE_SHIFT) - (1 << BMCCONFIG_BUFCNT_SHIFT))
#define BMCCONFIG_BUFCNT_MASK_GE128	0x7fff

/* Bits in TXE_BMCStartAddr */
#define BMCSTARTADDR_STRTADDR_MASK	0x3ff

/* Bits in TXE_BMCDescrLen */
#define BMCDescrLen_ShortLen_SHIFT	0
#define BMCDescrLen_LongLen_SHIFT	8

/* Bits in TXE_BMCAllocCtl */
#define BMCAllocCtl_AllocCount_SHIFT		0
/* Rev==50 || Rev>52
*	BMCAllocCtl.AllocCount [0:10]
*	BMCAllocCtl.AllocThreshold [11:14]
* !Rev50
*	BMCAllocCtl.AllocCount [0:7]
*	BMCAllocCtl.AllocThreshold [8:15]
*/
#define BMCAllocCtl_AllocThreshold_SHIFT_Rev50	11
#define BMCAllocCtl_AllocThreshold_SHIFT	8

/* Bits in TXE_BMCCmd1 */
#define BMCCMD1_TIDSEL_SHIFT		1
#define BMCCMD1_RDSRC_SHIFT_LT128	6
#define BMCCmd1_RXMapPassThru_SHIFT	12

#define BMCCMD1_SELNUM_NBIT		1
#define BMCCMD1_SELTYPE_NBIT		9
#define BMCCMD1_SEL_LDEN_NBIT		11
#define BMCCMD1_RDSRC_SHIFT_GE128	12

/* Bits in TXE_BMCCmd */
#define BMCCmd_TIDSel_SHIFT		0
#define BMCCmd_Enable_SHIFT		4
#define BMCCmd_ReleasePreAlloc_SHIFT	5
#define BMCCmd_ReleasePreAllocAll_SHIFT	6
#define BMCCmd_UpdateBA_SHIFT		7
#define BMCCmd_Consume_SHIFT		8
#define BMCCmd_Aggregate_SHIFT		9
#define BMCCmd_UpdateRetryCount_SHIFT	10
#define BMCCmd_DisableTID_SHIFT		11

#define BMCCmd_BQSelType_TX	0
#define BMCCmd_BQSelType_RX	1
#define BMCCmd_BQSelType_Templ	2

/* Bits in TXE_BMCCMD for rev >= 128 */
#define BMCCmd_BQSelType_MASK_Rev128	0x0300
#define BMCCmd_BQSelType_SHIFT_Rev128	8
#define BMCCmd_Enable_SHIFT_rev128	10
#define BMCCmd_ReleasePreAllocAll_SHIFT_rev128	12

/* Bits in TXE_BMCCMD for rev >= 80 */
#define BMCCmd_BQSelType_MASK_Rev80	0x00c0
#define BMCCmd_BQSelType_SHIFT_Rev80	6
#define BMCCmd_Enable_SHIFT_rev80	8
#define BMCCmd_ReleasePreAllocAll_SHIFT_rev80	10

/* Bits in TXE_BMCCmd1 */
#define BMCCmd1_Minmaxappall_SHIFT	0
#define BMCCmd1_Minmaxlden_SHIFT	5
#define BMCCmd1_Minmaxffszlden_SHIFT	8
#define BMCCmd_Core1_Sel_MASK		0x2000

/* Bits in BMVpConfig */
#define BMCVPConfig_SingleVpModePortA_SHIFT	4

/* Bits in TXE_PsmMSDUAccess */
#define PsmMSDUAccess_TIDSel_SHIFT	0
#define PsmMSDUAccess_MSDUIdx_SHIFT	4
#define PsmMSDUAccess_ReadBusy_SHIFT	14
#define PsmMSDUAccess_WriteBusy_SHIFT	15

/* Bits in TXE_PsmMSDUAccess for rev >= 80 */
#define PsmMSDUAccess_BQSelType_SHIFT	5
#define PsmMSDUAccess_MSDUIdx_SHIFT_rev80	7
#define PsmMSDUAccess_BQSelType_Templ	2
#define PsmMSDUAccess_BQSelType_TX	0
#define PsmMSDUAccess_BQSel_SHIFT_rev128	0
#define PsmMSDUAccess_MSDUIdx_SHIFT_rev128	4

#define MAX_RSDB_MAC_NUM 1
#define MAX_MIMO_MAC_NUM 1

#define MAC_CORE_UNIT_0				0x0 /**< First mac core unit */
#define MAC_CORE_UNIT_1				0x1 /**< Second mac core unit */

/* Supported phymodes / macmodes / opmodes */
#define SINGLE_MAC_MODE				0x0 /**< only single mac is enabled */
#define DUAL_MAC_MODE				0x1 /**< enables dual mac */
#define SUPPORT_EXCLUSIVE_REG_ACCESS_CORE0	0x2
#define SUPPORT_EXCLUSIVE_REG_ACCESS_CORE1	0x4 /**< not functional in 4349A0 */
#define SUPPORT_CHANNEL_BONDING			0x8 /**< enables channel bonding,
						     * supported in single mac mode only
						     */
#define SCAN_CORE_ACTIVE			0x10 /* scan core enabled for background DFS */

#define PHYMODE_MIMO		(SINGLE_MAC_MODE)
#define PHYMODE_80P80		(SINGLE_MAC_MODE | SUPPORT_CHANNEL_BONDING)
#define PHYMODE_RSDB_SISO_0	(DUAL_MAC_MODE | SUPPORT_EXCLUSIVE_REG_ACCESS_CORE0)
#define PHYMODE_RSDB_SISO_1	(DUAL_MAC_MODE | SUPPORT_EXCLUSIVE_REG_ACCESS_CORE1)
#define PHYMODE_RSDB		(PHYMODE_RSDB_SISO_0 | PHYMODE_RSDB_SISO_1)
#define PHYMODE_BGDFS		31
#define PHYMODE_3x3_1x1		31

#define RX_INTR_FIFO_0		0x1		/**< FIFO-0 interrupt */
#define RX_INTR_FIFO_1		0x2		/**< FIFO-1 interrupt */
#define RX_INTR_FIFO_2		0x4		/**< FIFO-2 interrupt */
#define RX_INTR_MLO_FIFO	0x8		/**< MLO FIFO interrupt */
#define RX_INTR_AAP1_FIFO	0x10		/**< AAP1 FIFO interrupt */
#define RX_INTR_AAP2_FIFO	0x20		/**< AAP2 FIFO interrupt */

#define RXFIFO_CTL_FIFOSEL_MASK		(0x3 << 8)

#define RX_CTL_FIFOSEL_SHIFT	8
#define RX_CTL_FIFOSEL_MASK	(0x3 << RX_CTL_FIFOSEL_SHIFT)

/* For corerev >= 64
 * Additional DMA descriptor flags for AQM Descriptor. These are used in
 * conjunction with the descriptor control flags defined in sbhnddma.h
 */
/* AQM DMA Descriptor control flags 1 */
#define D64_AQM_CTRL1_SOFPTR		0x0000FFFF	/* index of the descr which
							 * is SOF decriptor in DMA table
							 */
#define D64_AQM_CTRL1_EPOCH		0x00010000	/* Epoch bit for the frame */
#define D64_AQM_CTRL1_NUMD_MASK		0x00F00000	/* NumberofDescriptors(NUMD) */
#define D64_AQM_CTRL1_NUMD_SHIFT	20

#define D64_AQM_CTRL1_AC_MASK        0x03000000    /* AC of the current frame */
#define D64_AQM_CTRL1_AC_SHIFT        24
#define D64_AQM_CTRL1_LAST_MASK        0x04000000    /* last bit */
#define D64_AQM_CTRL1_LAST_SHIFT        26
/* AQM DMA Descriptor control flags 2 */
#define D64_AQM_CTRL2_MPDULEN_MASK	0x00003FFF	/* Length of the entire MPDU */
#define D64_AQM_CTRL2_TXDTYPE		0x00080000	/* When set to 1 the long form of the
							 * TXD is used for the frame.
							 */
/* For corerev >= 128
 * There are some additional flags.
 */
#define D64_AQM_CTRL2_EPOCH		0x00100000	/* Epoch bit for the frame */
#define D64_AQM_CTRL2_EPOCH_EXT		0x00200000	/* Epoch ext bit for the frame */
#define D64_AQM_CTRL2_EPOCH_MASK	0x00300000
#define D64_AQM_CTRL2_FRAMETYPE_1	0x00400000	/* Frame Type, Indicate whether frame is
							 * Data, Management or Control Frame. 2bits
							 * 2'b00=Data, 2'b01=Management,
							 * 2'b10=Control, 2'b11=Invalid value
							 */
#define D64_AQM_CTRL2_FRAMETYPE_2	0x00800000
#define D64_AQM_CTRL2_FRAG_ALLOW	0x01000000	/* Indicate whether the frame allow
							 * to fragment
							 */

/* For corerev >=134 */
#define D11_RXE_FSTP_CTL_FP_MICERR_BAUPDT_DIS_MASK	0x0004	/* Enable/Disable BA bitmap update
								 * for fastpath MPDU with mic error
								 */
#define D11_RXE_FSTP_CTL_FP_MICERR_FWD2HOST_DIS		0x0008	/* Enable/Disable host forwarding
								 * for fastpath MPDU with mic err
								 */

/* values for psm_patchcopy_ctrl (0x1AC) post corerev 60 */
#define PSM_PATCHCC_PMODE_MASK		(0x3)
#define PSM_PATCHCC_PMODE_RAM		(0)	/* default */
#define PSM_PATCHCC_PMODE_ROM_RO	(1)
#define PSM_PATCHCC_PMODE_ROM_PATCH	(2)

#define PSM_PATCHCC_PENG_TRIGGER_SHIFT	(2)
#define PSM_PATCHCC_PENG_TRIGGER_MASK	(1 << PSM_PATCHCC_PENG_TRIGGER_SHIFT)
#define PSM_PATCHCC_PENG_TRIGGER	(1 << PSM_PATCHCC_PENG_TRIGGER_SHIFT)

#define PSM_PATCHCC_PCTRL_RST_SHIFT	(3)
#define PSM_PATCHCC_PCTRL_RST_MASK	(0x3 << PSM_PATCHCC_PCTRL_RST_SHIFT)
#define PSM_PATCHCC_PCTRL_RST_RESET	(0x0 << PSM_PATCHCC_PCTRL_RST_SHIFT)
#define PSM_PATCHCC_PCTRL_RST_HW	(0x1 << PSM_PATCHCC_PCTRL_RST_SHIFT)

#define PSM_PATCHCC_COPYEN_SHIFT	(5)
#define PSM_PATCHCC_COPYEN_MASK		(1 << PSM_PATCHCC_COPYEN_SHIFT)
#define PSM_PATCHCC_COPYEN		(1 << PSM_PATCHCC_COPYEN_SHIFT)

#define PSM_PATCHCC_UCIMGSEL_SHIFT	(16)
#define PSM_PATCHCC_UCIMGSEL_MASK	(0x30000)
#define PSM_PATCHCC_UCIMGSEL_DS0	(0x00000)	/* default image */
#define PSM_PATCHCC_UCIMGSEL_DS1	(0x10000)	/* image 1 */

/* patch copy delay for psm: 2millisec */
#define PSM_PATCHCOPY_DELAY		(2000)

/* Addr is byte address used by SW; offset is word offset used by uCode */

/** Per AC TX limit settings */
#define M_AC_TXLMT_ADDR(x, _ac)         (M_AC_TXLMT_BLK(x) + (2 * (_ac)))

/** delay from end of PLCP reception to RxTSFTime */
#define	M_APHY_PLCPRX_DLY	3
#define	M_BPHY_PLCPRX_DLY	4
#define C_BTCX_DBGBLK_EXT_SZ	10	/**< Number of 16bit words  */
#define C_BTCX_DBGBLK2_SZ	11 /* size of statistics at 2nd SHM segment */

#define D11_DMA_CHANNELS	6

/* WME shared memory */
#define M_EDCF_STATUS_OFF(x)	(0x007 * 2)

#define D11_MAX_KEY_SIZE	32

#define	C_CTX_PCTLWD_POS	(0x4 * 2)

#define D11_MAX_TX_FRMS		32		/**< max frames allowed in tx fifo */

/* Current channel number plus upper bits */
#define D11_CURCHANNEL_5G	0x0100;
#define D11_CURCHANNEL_40	0x0200;
#define D11_CURCHANNEL_MAX	0x00FF;

#define INVALIDFID		0xffff

#define	D11_RT_DIRMAP_SIZE	16

/** Rate table entry offsets */
#define	M_RT_PRS_PLCP_POS(x)	10
#define	M_RT_PRS_DUR_POS(x)	16
#define	M_RT_OFDM_PCTL1_POS(x)	18
#define	M_RT_TXPWROFF_POS(x)	20
#define	M_REV40_RT_TXPWROFF_POS(x)	14

#define MIMO_MAXSYM_DEF		0x8000 /* 32k */
#define MIMO_MAXSYM_MAX		0xffff /* 64k */

#define WATCHDOG_8TU_DEF_LT42	5
#define WATCHDOG_8TU_MAX_LT42	10
#define WATCHDOG_8TU_DEF	3
#define WATCHDOG_8TU_MAX	4
#define WATCHDOG_8TU_MAX_EXTRA_LONG_RXFRAME 6 /* ~55 msecs for extra long 11n frames */

/* M_MFGTEST_NUM (pkt eng) bit definitions */
#define MFGTEST_TXMODE			0x0001 /* TX frames indefinitely */
#define MFGTEST_RXMODE			0x0002 /* RX frames */
#define MFGTEST_RXMODE_ACK		0x0402 /* RX frames with sending ACKs back */
#define MFGTEST_TXMODE_FRMCNT		0x0101 /* TX frames by frmcnt */
#define MFGTEST_HETB_TXMODE		0x0041 /* HE PPDU TX frames */
#define MFGTEST_HETB_TXMODE_FRMCNT	0x0141 /* HE PPDU TX frames by frmcnt */
#define MFGTEST_HETBTRG_TXMODE		0x0081	/* TX HETB with trigger frame */
#define MFGTEST_HETBTRG_TXMODE_FRMCNT	0x0181 /* TX HETB with trigger frame by frmcnt */
#define MFGTEST_ULOFDMA_PKTENG_EN	0x0800 /* UL OFDMA pkt eng mode */

#define MFGTEST_FRMCNT_MASK		0x0100 /* bitmap mask for frmcnt mode */

#define M_EDCF_QLEN(x)			(M_EDCF_QINFO1_OFFSET(x))
#define M_PWRIND_MAP(x, core)		(M_PWRIND_BLKS(x) + ((core)<<1))

#define BTCX_SHM_BACKUP_SIZE		201
#define BTCX_AMPDU_MAX_DUR		2500

#ifdef WLP2P_UCODE

/** The number of scheduling blocks */
#define M_P2P_BSS_MAX		4

/** WiFi P2P interrupt block positions */
#define M_P2P_I_BLK_SZ		4
#define M_P2P_I_BLK_OFFSET(x)	(M_P2P_INTR_BLK(x) - M_P2P_INTF_BLK(x))
#define M_P2P_I_BLK(x, b)	(M_P2P_I_BLK_OFFSET(x) + (M_P2P_I_BLK_SZ * (b) * 2))
#define M_P2P_I(x, b, i)	(M_P2P_I_BLK(x, b) + ((i) * 2))

#define M_P2P_I_PRE_TBTT	0	/**< pretbtt, wake up just before beacon reception */
#define M_P2P_I_CTW_END		1	/**< CTWindow ends */
#define M_P2P_I_ABS		2	/**< absence period start, trigger for switching channels */
#define M_P2P_I_PRS		3	/**< presence period starts */

/** P2P hps flags */
#define M_P2P_HPS_CTW(b)	(1 << (b))
#define M_P2P_HPS_NOA(b)	(1 << ((b) + M_P2P_BSS_MAX))

/** WiFi P2P address attribute block */
#define M_ADDR_BMP_BLK(x, b)	(M_ADDR_BMP_BLK_OFFSET(x) + ((b) * 2))

#define ADDR_BMP_RA		(1 << 0)	/**< Receiver Address (RA) */
#define ADDR_BMP_TA		(1 << 1)	/**< Transmitter Address (TA) */
#define ADDR_BMP_BSSID		(1 << 2)	/**< BSSID */
#define ADDR_BMP_AP		(1 << 3)	/**< Infra-BSS Access Point (AP) */
#define ADDR_BMP_STA		(1 << 4)	/**< Infra-BSS Station (STA) */
#define ADDR_BMP_P2P_DISC	(1 << 5)	/**< P2P Device */
#define ADDR_BMP_P2P_GO		(1 << 6)	/**< P2P Group Owner */
#define ADDR_BMP_P2P_GC		(1 << 7)	/**< P2P Client */
#define ADDR_BMP_BSS_IDX_MASK	(3 << 8)	/**< BSS control block index */
#define ADDR_BMP_BSS_IDX_SHIFT	8

/* WiFi P2P per BSS control block positions.
 * all time related fields are in units of (1<<P2P_UCODE_TIME_SHIFT)us unless noted otherwise.
 */

#define P2P_UCODE_TIME_SHIFT		7
#define M_P2P_BSS_BLK_SZ		12
#define M_P2P_BSS_BLK_OFFSET(x)		(M_P2P_PERBSS_BLK(x) - M_P2P_INTF_BLK(x))
#define M_P2P_BSS_BLK(x, b)		(M_P2P_BSS_BLK_OFFSET(x) + (M_P2P_BSS_BLK_SZ * (b) * 2))
#define M_P2P_BSS(x, b, p)		(M_P2P_BSS_BLK(x, b) + (p) * 2)
#define M_P2P_BSS_BCN_INT(x, b)		(M_P2P_BSS_BLK(x, b) + (0 * 2))	/**< beacon interval */
#define M_P2P_BSS_DTIM_PRD(x, b)	(M_P2P_BSS_BLK(x, b) + (1 * 2))	/**< DTIM period */
#define M_P2P_BSS_ST(x, b)		(M_P2P_BSS_BLK(x, b) + (2 * 2))	/**< current state */
#define M_P2P_BSS_N_PRE_TBTT(x, b)	(M_P2P_BSS_BLK(x, b) + (3 * 2))	/**< next pretbtt time */
#define M_P2P_BSS_CTW(x, b)		(M_P2P_BSS_BLK(x, b) + (4 * 2))	/**< CTWindow duration */
#define M_P2P_BSS_N_CTW_END(x, b)	(M_P2P_BSS_BLK(x, b) + (5 * 2))	/**< next CTWindow end */
#define M_P2P_BSS_NOA_CNT(x, b)		(M_P2P_BSS_BLK(x, b) + (6 * 2))	/**< NoA count */
#define M_P2P_BSS_N_NOA(x, b)		(M_P2P_BSS_BLK(x, b) + (7 * 2))	/**< next absence time */
#define M_P2P_BSS_NOA_DUR(x, b)		(M_P2P_BSS_BLK(x, b) + (8 * 2))	/**< absence period */
/**< presence period (int - dur) */
#define M_P2P_BSS_NOA_TD(x, b)		(M_P2P_BSS_BLK(x, b) + (9 * 2))
/* last 7 bits of interval in us */
#define M_P2P_BSS_NOA_OFS(x, b)		(M_P2P_BSS_BLK(x, b) + (10 * 2))
#define M_P2P_BSS_DTIM_CNT(x, b)	(M_P2P_BSS_BLK(x, b) + (11 * 2)) /**< DTIM count */

/* M_P2P_BSS_ST word positions. */
#define M_P2P_BSS_ST_CTW	(1 << 0)	/**< BSS is in CTWindow */
#define M_P2P_BSS_ST_SUPR	(1 << 1)	/**< BSS is suppressing frames */
#define M_P2P_BSS_ST_ABS	(1 << 2)	/**< BSS is in absence period */
#define M_P2P_BSS_ST_WAKE	(1 << 3)
#define M_P2P_BSS_ST_AP		(1 << 4)	/**< BSS is Infra-BSS AP */
#define M_P2P_BSS_ST_STA	(1 << 5)	/**< BSS is Infra-BSS STA */
#define M_P2P_BSS_ST_GO		(1 << 6)	/**< BSS is P2P Group Owner */
#define M_P2P_BSS_ST_GC		(1 << 7)	/**< BSS is P2P Client */
#define M_P2P_BSS_ST_IBSS	(1 << 8)	/**< BSS is an IBSS */
#define M_P2P_BSS_ST_MULTIDTIM	(1 << 11)	/**< BSS is Muti-DTIM enabled */

/** WiFi P2P TSF block positions */
#define M_P2P_TSF_BLK_SZ		4
#define M_P2P_TSF_BLK_OFFSET(x)		(M_P2P_TSF_OFFSET_BLK(x) - M_P2P_INTF_BLK(x))
#define M_P2P_TSF_BLK(x, b)		(M_P2P_TSF_BLK_OFFSET(x) + (M_P2P_TSF_BLK_SZ * (b) * 2))
#define M_P2P_TSF(x, b, w)		(M_P2P_TSF_BLK(x, b) + (w) * 2)

#define M_P2P_TSF_DRIFT_OFFSET(x) (M_P2P_TSF_DRIFT_WD0(x) - M_P2P_INTF_BLK(x))
#define M_P2P_TSF_DRIFT(x, w)	(M_P2P_TSF_DRIFT_OFFSET(x) + (w) * 2)

#define M_P2P_GO_CHANNEL_OFFSET(x)	(M_P2P_GO_CHANNEL(x) - M_P2P_INTF_BLK(x))
#define M_P2P_GO_IND_BMP_OFFSET(x)	(M_P2P_GO_IND_BMP(x) - M_P2P_INTF_BLK(x))

/**
 * M_P2P_GO_IND_BMP now has multiple fields:
 *	7:0	- GO_IND_BMP
 *	10:8	- BSS Index
 *	15:11	- Reserved
*/
#define M_P2P_GO_IND_BMP_MASK		(0xFF)
#define M_P2P_BSS_INDEX_MASK		(0x700)
#define M_P2P_BSS_INDEX_SHIFT_BITS	(8)

/* per BSS PreTBTT */
#define M_P2P_PRE_TBTT_OFFSET(x)	(M_P2P_PRETBTT_BLK(x) - M_P2P_INTF_BLK(x))
#define M_P2P_PRE_TBTT(x, b)		(M_P2P_PRE_TBTT_OFFSET(x) + ((b) * 2))	/**< in us */

#endif	/* WLP2P_UCODE */

#define TXCOREMASK		0x0F
#define SPATIAL_SHIFT		8
#define MAX_COREMASK_BLK	5

#define BPHY_ONE_CORE_TX	(1 << 15)	/**< enable TX ant diversity for 11b frames */

#define M_WLCX_CONFIG_EN(x)	0x1				/**< 1: enable wifi coex */
#define M_WLCX_CONFIG_MASTER(x)	0x2				/**< 1: Coex Master(5357) */

/* ucode debug status codes */
#define	DBGST_INACTIVE		0		/**< not valid really */
#define	DBGST_INIT		1		/**< after zeroing SHM, before suspending at init */
#define	DBGST_ACTIVE		2		/**< "normal" state */
#define	DBGST_SUSPENDED		3		/**< suspended */
#define	DBGST_ASLEEP		4		/**< asleep (PS mode) */

/**
 * Defines for Self Mac address (used currently for CTS2SELF frames
 * generated by BTCX ucode for protection purposes) in SHM. GE40 only.
 */
#define M_MYMAC_ADDR_L(x)	(M_MYMAC_ADDR(x))
#define M_MYMAC_ADDR_M(x)	(M_MYMAC_ADDR(x) + (1*2))
#define M_MYMAC_ADDR_H(x)	(M_MYMAC_ADDR(x) + (2*2))

/**
 * Defines for Self MLD address (used for MLD RX address conversion).
 */
#define M_MYMLD_ADDR_L(x)	(M_MYMAC_ADDR(x) + (3*2))
#define M_MYMLD_ADDR_M(x)	(M_MYMAC_ADDR(x) + (4*2))
#define M_MYMLD_ADDR_H(x)	(M_MYMAC_ADDR(x) + (5*2))

/* Re-uses M_SSID */
#define SHM_MBSS_BCNLEN0(x)		M_SSID(x)

#define SHM_MBSS_CLOSED_NET(x)		(0x80)	/**< indicates closed network */

/** SSID Search Engine entries */
#define SHM_MBSS_SSIDSE_BASE_ADDR(x)	(0)
#define SHM_MBSS_SSIDSE_BLKSZ(x)	(36)
#define SHM_MBSS_SSIDLEN_BLKSZ		(4)
#define SHM_MBSS_SSID_BLKSZ		(32)

/* END New for ucode template based mbss */

/** Definitions for PRQ fifo data as per MultiBSSUcode Twiki page */

#define SHM_MBSS_PRQ_ENTRY_BYTES 10	/**< Size of each PRQ entry */
#define SHM_MBSS_PRQ_ENTRY_COUNT 12	/**< Number of PRQ entries */
#define SHM_MBSS_PRQ_TOT_BYTES   (SHM_MBSS_PRQ_ENTRY_BYTES * SHM_MBSS_PRQ_ENTRY_COUNT)

#define M_KEK(x)		M_EAPOLMICKEY_BLK(x) + (0x10 * 2) /* < KEK for WEP/TKIP */

#define M_ARPRESP_BYTESZ_OFFSET		0	/**< 2 bytes; ARP resp pkt size */
#define M_NA_BYTESZ_0_OFFSET		2	/**< 2 bytes ; NA pkt size */
#define M_NA_BYTESZ_1_OFFSET		4	/**< 2 bytes ; NA pkt size */
#define M_KEEPALIVE_BYTESZ_0_OFFSET	6	/**< 2 bytes; size of first keepalive */
#define M_KEEPALIVE_BYTESZ_1_OFFSET	8	/**< 2 bytes; size of second keepalive */
#define M_NPAT_ARPIDX_OFFSET		10	/**< 2 bytes; net pattern index of ARP */
#define M_NPAT_NS0IDX_OFFSET		12	/**< 2 bytes; net pattern index of NS 0 */
#define M_NPAT_NS1IDX_OFFSET		14	/**< 2 bytes; net pattern index of NS 1 */
#define M_EXTWAKEPATTERN_0_OFFSET	16	/**< 6 bytes; ext magic pattern */
#define M_EXTWAKEPATTERN_U0_OFFSET	22	/**< 8 bytes; unaligned ext magic pattern */
#define M_KEEPALIVE_INTVL_0_OFFSET	30	/**< 2 bytes; in no of beacon intervals */
#define M_KEEPALIVE_INTVL_1_OFFSET	32	/**< 2 bytes; in no of beacon intervals */

/** # of bins for mpdu density histogram : this ony exists for aqm agg */
#define C_MPDUDEN_NBINS		64
#define C_MPDUDEN_NBINS_GE132	256
/** # of bins for frameburst length histogram : this ony exists for aqm agg */
#define C_MBURST_NBINS          8

#define C_AGGSTOP_NBINS         8

#define	M_EXTLNA_PWRSAVE(x)	M_RADIO_PWR(x)	/**< External LNA power control support */
/* D11AC shm location changes */
#define	D11AC_T_NULL_TPL_BASE		(0x16 * 2)
#define D11AC_T_NULL_TPL_SIZE_BYTES	(24)
#define D11AC_T_BCN0_TPL_BASE		(0x100 * 2)
#define D11AC_T_BCN1_TPL_BASE		(0x240 * 2)
#define D11AC_T_BCN1_TPL_BASE_REV133	(0x200 * 2)

/* The response (ACK/BA) phyctrl words */
#define D11_T_PRS_TPL_BASE T_PRS_TPL_BASE
#define D11AC_T_PRS_TPL_BASE    (0x380 * 2)

#define	D11_M_RT_PRS_PLCP_POS(x) M_RT_PRS_PLCP_POS(x)
#define	D11_M_RT_PRS_DUR_POS(x) M_RT_PRS_DUR_POS(x)
#define D11AC_M_RT_PRS_PLCP_POS 8
#define D11AC_M_RT_PRS_DUR_POS 12

/* Field definitions for M_REV40_RT_TXPWROFF_POS */
#define M_REV40_RT_HTTXPWR_OFFSET_MASK	0x01f8	/**< bit 8:3 */
#define M_REV40_RT_HTTXPWR_OFFSET_SHIFT	3

#define PHYCTL_TXPWR_CORE1_SHIFT	8
#define M_REV128_RT_HTTXPWR_OFFSET_MASK	0xffff

/* shmem locations for Beamforming */
/* shmem defined with prefix M_ are in shmem */
#define shm_addr(base, offset)  (((base)+(offset))*2)

/* BFI block definitions (Beamforming) */
#define C_BFI_BFRIDX_POS		0
#define	C_BFI_NDPA_TST_POS		1
#define	C_BFI_NDPA_TXCNT_POS		2
#define C_BFI_NDPA_SEQ_POS		3
#define C_BFI_NDPA_FCTST_POS		4
#define C_BFI_BFRCTL_POS		5
#define C_BFI_BFR_CONFIG0_POS		6
#define C_BFI_AVAIL_POS			7
#define C_BFI_BFE_MIMOCTL_POS		8
#define C_BFI_BSSID0_POS		9
#define C_BFI_BSSID1_POS		10
#define C_BFI_BSSID2_POS		11
#define C_BFI_STAINFO_POS		12
#define C_BFI_BFE_MYAID_POS		13
#define C_BFI_BFMSTAT_POS		14
/* used by BFR */
#define C_BFI_STA_ADDR_POS C_BFI_BSSID0_POS

/* Phy cache index Bit<8> indicates the validity. Cleared during TxBf link Init
 * to trigger a new sounding sequence.
 */
#define	C_BFRIDX_MASK         0x001F
#define C_BFRIDX_VLD_NBIT     8   /* valid */
#define C_BFRIDX_EN_NBIT      7   /* BFI block is enabled (has valid info),
				   * applicable only for MU BFI block in shmemx
				   */
#define C_STAINFO_FBT_NBIT   12   /* 0: SU; 1: MU */
#define C_STAINFO_NCIDX_NBIT 13 /* Bits13-15: NC IDX; Reserved if Feedback Type is SU */

#define C_BFI_BFRCTL_POS_NDP_TYPE_SHIFT	0	/* 0 HT NDP; 1 VHT NDP */
#define C_BFI_BFRCTL_POS_NSTS_SHIFT	1
/* 0: 2 stream; 1: 3 streams 2: 4 streams */
#define C_BFI_BFRCTL_NSTS_SHFT(_rev)	2
#define C_BFI_BFRCTL_POS_MLBF_SHIFT	4	/* 1  enable MLBF(used for corerev < 64) */
#define C_BFI_BFRCTL_POS_BFM_SHIFT	8	/* Bits15-8: BFM mask for BFM frame tx */
#define C_BFI_MUMBSS_NBIT		9	/* MU MBSS feature 0=disabled, 1=enabled */
#define C_BFI_BSSID_NBIT		10	/* bssid for C_BFI_NDPA_FCTST_POS */

/** dynamic rflo ucode WAR defines */
#define UCODE_WAR_EN		1
#define UCODE_WAR_DIS		0

/** LTE coex definitions */
#define LTECX_FLAGS_LPBK_OFF 0

/** LTECX shares BTCX shmem block */
#define M_LTECX_BLK_PTR(x)				M_BTCX_BLK_PTR(x)

#define HWACI_SET_SW_MITIGATION_MODE	(0x0008)

/* split RX war shm locations  */
#define RXFIFO_0_OFFSET 0x1A0
#define RXFIFO_1_OFFSET 0x19E
#define HDRCONV_FIFO0_STSLEN    0x4	/* status length in header conversion mode */
#define DEFAULT_FIFO0_STSLEN    0x24	/* status length in default mode */

#define M_TOF_TRIG_DLY		(0x33*2)	/* Trigger Delay from ACK for ranging */
#define RX_INTR_FIFO_0		0x1		/* FIFO-0 interrupt */
#define RX_INTR_FIFO_1		0x2		/* FIFO-1 interrupt */
#define RX_INTR_FIFO_2		0x4		/* FIFO-2 interrupt */

/* M_TOF_UCODE_SET bits */
typedef enum {
	TOF_RX_FTM_NBIT		= 0,
	TOF_SHARED_ANT		= 1,
	TOF_AVB_ACK_ON_NBIT	= 2,	/* Ucode sees next ACK as TOF ACK */
} eTOFFlags;

/* TOF feature flags */
#define M_UCODE_F2_TOF_BIT	7 /* part of features_2 shm */
#define M_UCODE_F3_AVB_BIT	2 /* part of features_3 shm */
#define M_UCODE_F3_SEQ_BIT	3 /* part of features_3 shm */

#define FTM_TXSTATUS_ACK_RSPEC_BLOCK_MASK	0x1FF
#define FTM_TXSTATUS_ACK_RSPEC_BW_MASK		0x3
#define FTM_TXSTATUS_ACK_RSPEC_BW_SHIFT		0
#define FTM_TXSTATUS_ACK_RSPEC_BW_20		0
#define FTM_TXSTATUS_ACK_RSPEC_BW_40		1
#define FTM_TXSTATUS_ACK_RSPEC_BW_80		2
#define FTM_TXSTATUS_ACK_RSPEC_BW_160		3
#define FTM_TXSTATUS_ACK_RSPEC_TYPE_SHIFT	2
#define FTM_TXSTATUS_ACK_RSPEC_TYPE_MASK	0x7
#define FTM_TXSTATUS_ACK_RSPEC_TYPE_CCK		0
#define FTM_TXSTATUS_ACK_RSPEC_TYPE_LEG		1 /* Legacy */
#define FTM_TXSTATUS_ACK_RSPEC_TYPE_HT		2
#define FTM_TXSTATUS_ACK_RSPEC_TYPE_VHT		3
#define FTM_TXSTATUS_ACK_RSPEC_TYPE_HE		4
#define FTM_TXSTATUS_ACK_RSPEC_RATE_SHIFT	5
#define FTM_TXSTATUS_ACK_RSPEC_RATE_MASK	0xF
#define FTM_TXSTATUS_ACK_RSPEC_RATE_6M(ackword)	(ackword == 0xB)

#define M_NOISE_CAL_TIMEOUT_OFFSET(x)		19
#define M_NOISE_CAL_CMD_OFFSET(x)			20
#define M_NOISE_CAL_RSP_OFFSET(x)			21
#define M_NOISE_CAL_DATA_OFFSET(x)			23

/* Bit masks for ClkGateUcodeReq2: Ucode MAC Clock Request2 (IHR Address 0x375)  register */
#define D11_FUNC16_MAC_CLOCKREQ_MASK (0x3)

/* Clock gating registers
 * http://hwnbu-twiki.broadcom.com/bin/view/Mwgroup/Dot11macRev61
 */
#define CLKREQ_BLOCK	0
#define CLKREQ_MAC_ILP	1
#define CLKREQ_MAC_ALP	2
#define CLKREQ_MAC_HT	3

/* ClkGateSts */
#define CLKGTE_FORCE_MAC_CLK_REQ_SHIFT			0
#define CLKGTE_MAC_PHY_CLK_REQ_SHIFT			4

/* ClkGateReqCtrl0 */
#define CLKGTE_PSM_PATCHCOPY_CLK_REQ_SHIFT		0
#define CLKGTE_RXKEEP_OCP_CLK_REQ_SHIFT			2
#define CLKGTE_PSM_MAC_CLK_REQ_SHIFT			4
#define CLKGTE_TSF_CLK_REQ_SHIFT			6
#define CLKGTE_AQM_CLK_REQ_SHIFT			8
#define CLKGTE_SERIAL_CLK_REQ_SHIFT			10
#define CLKGTE_TX_CLK_REQ_SHIFT				12
#define CLKGTE_POSTTX_CLK_REQ_SHIFT			14

/* ClkGateReqCtrl1 */
#define CLKGTE_RX_CLK_REQ_SHIFT				0
#define CLKGTE_TXKEEP_OCP_CLK_REQ_SHIFT			2
#define CLKGTE_HOST_RW_CLK_REQ_SHIFT			4
#define CLKGTE_IHR_WR_CLK_REQ_SHIFT			6
#define CLKGTE_TKIP_KEY_CLK_REQ_SHIFT			8
#define CLKGTE_TKIP_MISC_CLK_REQ_SHIFT			10
#define CLKGTE_AES_CLK_REQ_SHIFT			12
#define CLKGTE_WAPI_CLK_REQ_SHIFT			14

/* ClkGateReqCtrl2 */
#define CLKGTE_WEP_CLK_REQ_SHIFT			0
#define CLKGTE_PSM_CLK_REQ_SHIFT			2
#define CLKGTE_MACPHY_CLK_REQ_BY_PHY_SHIFT		4
#define CLKGTE_FCBS_CLK_REQ_SHIFT			6
#define CLKGTE_HIN_AXI_MAC_CLK_REQ_SHIFT		8

/* ClkGateStretch0 */
#define CLKGTE_MAC_HT_CLOCK_STRETCH_SHIFT		0
#define CLKGTE_MAC_ALP_CLOCK_STRETCH_SHIFT		8
#define CLKGTE_MAC_HT_CLOCK_STRETCH_VAL			0x4

/* ClkGateStretch1 */
#define CLKGTE_MAC_PHY_CLOCK_STRETCH_SHIFT		13

/* ClkGateMisc */
#define CLKGTE_TPF_CLK_REQTHRESH			0xF
#define CLKGTE_AQM_CLK_REQEXT				0x70

/* ClkGateDivCtrl */
#define CLKGTE_MAC_ILP_OFF_COUNT_MASK			0x0007
#define CLKGTE_MAC_ILP_OFF_COUNT_SHIFT			0
#define CLKGTE_MAC_ILP_ON_COUNT_MASK			0x0020
#define CLKGTE_MAC_ILP_ON_COUNT_MASK_GE_REV80		0x0030
#define CLKGTE_MAC_ALP_OFF_COUNT_MASK			0x03C0
#define CLKGTE_MAC_ALP_OFF_COUNT_SHIFT			6

/* ClkGatePhyClkCtrl */
#define CLKGTE_PHY_MAC_PHY_CLK_REQ_EN_SHIFT		0
#define CLKGTE_O2C_HIN_PHY_CLK_EN_SHIFT			1
#define CLKGTE_HIN_PHY_CLK_EN_SHIFT			2
#define CLKGTE_IHRP_PHY_CLK_EN_SHIFT			3
#define CLKGTE_CCA_MAC_PHY_CLK_REQ_EN_SHIFT		4
#define CLKGTE_TX_MAC_PHY_CLK_REQ_EN_SHIFT		5
#define CLKGTE_HRP_MAC_PHY_CLK_REQ_EN_SHIFT		6
#define CLKGTE_SYNC_MAC_PHY_CLK_REQ_EN_SHIFT		7
#define CLKGTE_RX_FRAME_MAC_PHY_CLK_REQ_EN_SHIFT	8
#define CLKGTE_RX_START_MAC_PHY_CLK_REQ_EN_SHIFT	9
#define CLKGTE_FCBS_MAC_PHY_CLK_REQ_SHIFT		10
#define CLKGTE_POSTRX_MAC_PHY_CLK_REQ_EN_SHIFT		11
#define CLKGTE_DOT11_MAC_PHY_RXVALID_SHIFT		12
#define CLKGTE_NOT_PHY_FIFO_EMPTY_SHIFT			13
#define CLKGTE_DOT11_MAC_PHY_BFE_REPORT_DATA_READY	14
#define CLKGTE_DOT11_MAC_PHY_CLK_BIT15			15

/* ClkGateExtReq0 */
#define CLKGTE_TSO_SYNC_MAC_CLK_REQ_SHIFT		0
#define CLKGTE_TXBF_SYNC_MAC_CLK_REQ_SHIFT		2
#define CLKGTE_HIN_SYNC_MAC_CLK_REQ_SHIFT		4
#define CLKGTE_SLOW_SYNC_CLK_REQ_SHIFT			6
#define CLKGTE_ERCX_SYNC_CLK_REQ_SHIFT			8
#define CLKGTE_BTCX_SYNC_CLK_REQ_SHIFT			10
#define CLKGTE_IFS_CRS_SYNC_CLK_REQ_SHIFT		12
#define CLKGTE_IFS_GCI_SYNC_CLK_REQ_SHIFT		14

/* ClkGateExtReq1 */
#define CLKGTE_PHY_FIFO_SYNC_CLK_REQ_SHIFT		0
#define CLKGTE_RXE_CHAN_SYNC_CLK_REQ_SHIFT		2
#define CLKGTE_PMU_MDIS_SYNC_MAC_CLK_REQ_SHIFT		4
#define CLKGTE_PSM_IPC_SYNC_CLK_REQ_SHIFT		6

#define AUTO_MEM_STBY_RET_SHIFT	4
#define D11_AUTO_MEM_STBY_RET_SHIFT		(4u)
#define D11_AUTO_MEM_STBY_RET_83_SHIFT		(5u)
#define D11_AUTO_MEM_STBY_NON_RET_SHIFT		(6u)
#define D11_AUTO_MEM_STBY_BM_SHIFT		(9u)

#define D11_AUTO_MEM_STBY_RET_SHIFT_REV(d11rev) D11_AUTO_MEM_STBY_RET_83_SHIFT

#define D11_BSR_SF_2048_SHIFT		11
#define D11_BSR_SF_2048			(1 << D11_BSR_SF_2048_SHIFT)

/* 2 bits for HE signature and 4 bits for control ID */
#define D11_BSR_HE_SIG_SHIFT		6
/* HE Variant with BSR control ID */
#define D11_BSR_HE_SIG			(0xf)
#define D11_BSR_ACI_BMAP_SHIFT		(0 + D11_BSR_HE_SIG_SHIFT)
#define D11_BSR_DELTA_TID_SHIFT		(4 + D11_BSR_HE_SIG_SHIFT)
#define D11_BSR_SF_SHIFT		(8 + D11_BSR_HE_SIG_SHIFT)
#define D11_BSR_SF_MASK			(3 << D11_BSR_SF_SHIFT)
#define D11_BSR_QUEUE_SIZE_ALL_SHIFT	(18 + D11_BSR_HE_SIG_SHIFT)

#define D11_BSR_DELTA_TID_ALLTID_SIGNATURE	3
#define D11_BSR_QUEUE_SIZE_ALL_WIDTH		8
#define D11_BSR_QUEUE_SIZE_ALL_MAX		((1 << D11_BSR_QUEUE_SIZE_ALL_WIDTH) - 1)
#define D11_BSR_QUEUE_SIZE_ALL_MASK		(D11_BSR_QUEUE_SIZE_ALL_MAX <<\
		D11_BSR_QUEUE_SIZE_ALL_SHIFT)

#define D11_BSR_WD1_SHIFT			16

enum {
	D11_BSR_SF_ID_16 = 0,	/* 0 */
	D11_BSR_SF_ID_256 = 1,	/* 1 */
	D11_BSR_SF_ID_2048 = 2,	/* 2 */
	D11_BSR_SF_ID_32768 = 3	/* 3 */
};

enum {
	D11_BSR_SHIFT_SF0 = 4,  /* 16    */
	D11_BSR_SHIFT_SF1 = 8,  /* 256   */
	D11_BSR_SHIFT_SF2 = 11, /* 2048  */
	D11_BSR_SHIFT_SF3 = 15  /* 32768 */
};

enum {
	D11_PING_BLOCK_VALID = 0,		/* 0 */
	D11_PONG_BLOCK_VALID = 1,		/* 1 */
	D11_UC_READING_PING_BLOCK = 2,	/* 2 */
	D11_UC_READING_PONG_BLOCK = 3	/* 3 */
};

enum {
	D11_BSR_TID0_POS = 0,	/* 0  */
	D11_BSR_TID1_POS = 1,	/* 1 */
	D11_BSR_TID2_POS = 2,	/* 2 */
	D11_BSR_TID3_POS = 3,	/* 3 */
	D11_BSR_TID4_POS = 4,	/* 4 */
	D11_BSR_TID5_POS = 5,	/* 5 */
	D11_BSR_TID6_POS = 6,	/* 6 */
	D11_BSR_TID7_POS = 7,	/* 7 */
	D11_BSR_WD0_POS = 8,	/* 8 */
	D11_BSR_WD1_POS = 9,	/* 9 */
};

#define D11_IS_PING_PONG_IN_RESET(i)	(((i) & ((1 << D11_PING_BLOCK_VALID) |\
	(1 << D11_UC_READING_PING_BLOCK) | (1 << D11_PONG_BLOCK_VALID) |\
	(1 << D11_UC_READING_PONG_BLOCK))) == 0)
#define D11_PING_BLOCK_VALID_MASK		((1 << D11_PONG_BLOCK_VALID) |\
		(1 << D11_UC_READING_PING_BLOCK))
#define D11_PONG_BLOCK_VALID_MASK		((1 << D11_PING_BLOCK_VALID) |\
		(1 << D11_UC_READING_PONG_BLOCK))
#define D11_IS_PING_BLOCK_WRITABLE(i)	(((i) & D11_PING_BLOCK_VALID_MASK) == \
		(1 << D11_PONG_BLOCK_VALID))
#define D11_IS_PONG_BLOCK_WRITABLE(i)	(((i) & D11_PONG_BLOCK_VALID_MASK) == \
		(1 << D11_PING_BLOCK_VALID))
#define D11_SET_PING_BLOCK_VALID(i)		(((i) & ~(1 << D11_PONG_BLOCK_VALID)) |\
		(1 << D11_PING_BLOCK_VALID))
#define D11_SET_PONG_BLOCK_VALID(i)		(((i) & ~(1 << D11_PING_BLOCK_VALID)) |\
		(1 << D11_PONG_BLOCK_VALID))

#define D11_GET_RX_MPDU_EPOCH(wlc, rxh) \
		(D11RXHDR_ACCESS_VAL((rxh), RxStatus1) & RXS_FMPDU)

#define T_WOWL_BASE		(0x4c0 * 2) /* (256+320+320+320) = 0x4c0 */

#ifdef WL_EAP_NOISE_MEASUREMENTS
/* ucode  knoise gain override shmem */
#define RxGAIN_HI_5G 0x5d7
#define RxGAIN_LO_5G 0x457
#define RxGAIN_HI_2G 0x1d5
#define RxGAIN_LO_2G 0x55

/* Noise Cal Functional Bitmap  - from ucode PsmSoftRegDefinitions.h */
#define C_NCALCFG_FGAIN_NBIT	0x1 // Force Gain
#define C_NCALCFG_KNOISE_NBIT	0x2 // Use Knoise as opposed to "regular" noise measurement
#define C_NCALCFG_IMM_MEAS	0x4 // Used by LTE-Coex; Immediate measurement
#define C_NCALCFG_IMM_MEAS2	0x8 // Used by LTE-Coex sub case; Immediate measurement
#endif /* WL_EAP_NOISE_MEASUREMENTS */

/* Define D11 WAR FLAGS HERE, 32bits */
#define D11_WAR_BFD_TXVMEM_RESET		0x00000001
#define D11_CHKWAR_BFD_TXVMEM_RESET(wlc_hw)	\
	(wlc_bmac_check_d11war((wlc_hw), D11_WAR_BFD_TXVMEM_RESET))

#define D11_COREVMAJOR_MASK	0x0fff
#define D11_COREVMINOR_MASK	0xf000
#define D11_COREVMINOR_SHIFT	12
#define D11_MACHW_VER(major, minor)	\
	((major & D11_COREVMAJOR_MASK) | ((minor << D11_COREVMINOR_SHIFT) & D11_COREVMINOR_MASK))

#define D11AX_COREVMINOR_MASK 0xc000
#define D11AX_COREVMINOR_SHIFT 14

#if defined(WL_EAP_FFT_SAMPLE)
/* 32-byte header used for FFT data */
typedef struct {
	uint8  reserved1[4];    /* 0x0 - 0x3 */
	uint32 timestamp;       /* 0x4 - 0x7 */
	uint16 seq_num;         /* 0x8 - 0x9 */
	uint16 chanspec;        /* 0xa - 0xb */
	uint16 latency;         /* 0xc - 0xd */
	uint16 rxgain;          /* 0xe - 0xf */
	uint8  reserved3[16];   /* 0x10 - 0x1f */
} fft_sample_collect_header_t;
#endif /* WL_EAP_FFT_SAMPLE */

#define D11_TXE_DBG_BUSCTL_CONV_SHIFT		7
#define D11_TXE_DBG_BUSCTL_CONV_MASK		0x0380
#define D11_TXE_XMTDMA_DBG_CTL_SIGNAL_SHIFT	13
#define D11_TXE_XMTDMA_DBG_CTL_SIGNAL_MASK	0xe000
#define D11_TXE_XMTDMA_DBG_CTL_ENGINE_SHIFT	7
#define D11_TXE_XMTDMA_DBG_CTL_ENGINE_MASK	0x0f80
#define D11_TXE_XMTDMA_DBG_CTL_VAL(signal, engine)	\
				((((engine) << D11_TXE_XMTDMA_DBG_CTL_ENGINE_SHIFT) & \
				D11_TXE_XMTDMA_DBG_CTL_ENGINE_MASK) | \
				(((signal) << D11_TXE_XMTDMA_DBG_CTL_SIGNAL_SHIFT) & \
				D11_TXE_XMTDMA_DBG_CTL_SIGNAL_MASK))

#define D11_MAX_DMATX_ENGINES_REV129			24
#define D11_MAX_DMATX_ENGINES_REV130			12
#define D11_MAX_DMATX_ENGINES_REV131			6
#define D11_MAX_DMATX_ENGINES_REV132			24
#define D11_MAX_DMATX_ENGINES_REV133			24
#define D11_MAX_DMATX_ENGINES_REV134			16
#define D11_MAX_DMATX_ENGINES_REV135			8
#define D11_MAX_DMATX_ENGINES_REV136			16
#define D11_MAX_DMATX_ENGINES_REV_GE137			8

/** #dma engines that can be addressed through d11 register D11_TXE_XMTDMA_DBG_CTL */
#define D11_MAX_DMATX_ENGINES(corerev)	\
	(D11REV_GE((corerev), 137) ? D11_MAX_DMATX_ENGINES_REV_GE137 : \
	(D11REV_IS((corerev), 136) ? D11_MAX_DMATX_ENGINES_REV136 : \
	(D11REV_IS((corerev), 135) ? D11_MAX_DMATX_ENGINES_REV135 : \
	(D11REV_IS((corerev), 134) ? D11_MAX_DMATX_ENGINES_REV134 : \
	(D11REV_GE((corerev), 132) ? D11_MAX_DMATX_ENGINES_REV132 : \
	(D11REV_GE((corerev), 131) ? D11_MAX_DMATX_ENGINES_REV131 : \
	(D11REV_GE((corerev), 130) ? D11_MAX_DMATX_ENGINES_REV130 : \
	D11_MAX_DMATX_ENGINES_REV129)))))))

#define D11_MAX_DMATX_SIGNAL_BMP		7

/* MAC region 1 APB base */
#define D11_MAC1_APB_BASE_ADDR_		0x28017000
#define D11_MAC1_APB_BASE_ADDR_REV2	0x90003000

/* Bit definitions for PUQLMIDX_PTR */
#define D11_PUQLMIDX_PTR_PUQNUM_SHIFT			0
#define D11_PUQLMIDX_PTR_PUQNUM_MASK \
	(0x000000ff << D11_PUQLMIDX_PTR_PUQNUM_SHIFT)

/* Bit definitions for PUQLMIDX_DATA */
#define D11_PUQLMIDX_DATA_LINKMEM_IDX_SHIFT			0
#define D11_PUQLMIDX_DATA_LINKMEM_IDX_MASK \
	(0x000001ff << D11_PUQLMIDX_DATA_LINKMEM_IDX_SHIFT)

#define D11_PUQLMIDX_DATA_OTHERLINKACTIVE_SHIFT			9
#define D11_PUQLMIDX_DATA_OTHERLINKACTIVE_MASK \
	(0x00000001 << D11_PUQLMIDX_DATA_OTHERLINKACTIVE_SHIFT)

/* This bit can't be used as it is reserved at hardware */
#define D11_PUQLMIDX_DATA_UNUSABLE_SHIFT			10
#define D11_PUQLMIDX_DATA_UNUSABLE_MASK \
	(0x00000001 << D11_PUQLMIDX_DATA_UNUSABLE_SHIFT)

#define D11_PUQLMIDX_DATA_TID_SHIFT				11
#define D11_PUQLMIDX_DATA_TID_MASK \
	(0x00000007 << D11_PUQLMIDX_DATA_TID_SHIFT)
/* bit-14 (and 15) for PM */
#define D11_PUQLMIDX_DATA_UNHOOK_SHIFT				14
#define D11_PUQLMIDX_DATA_UNHOOK_MASK \
	(0x00000001 << D11_PUQLMIDX_DATA_UNHOOK_SHIFT)
/* bit-15 overload for active link indication */
#define D11_PUQLMIDX_DATA_LINKACTIVE_SHIFT			15
#define D11_PUQLMIDX_DATA_LINKACTIVE_MASK \
	(0x00000001 << D11_PUQLMIDX_DATA_LINKACTIVE_SHIFT)

/* Bit definitions for MLO_PUQLMIDX_PTR */
#define D11_MLO_PUQLMIDX_PTR_PUQNUM_SHIFT			0
#define D11_MLO_PUQLMIDX_PTR_PUQNUM_MASK \
	(0x000000ff << D11_MLO_PUQLMIDX_PTR_PUQNUM_SHIFT)

/* Bit definitions for MLO_PUQLMIDX_DATA */
#define D11_MLO_PUQLMIDX_DATA_LINKMEM_IDX_SHIFT			0
#define D11_MLO_PUQLMIDX_DATA_LINKMEM_IDX_MASK \
	(0x000001ff << D11_MLO_PUQLMIDX_DATA_LINKMEM_IDX_SHIFT)

#define D11_MLO_PUQLMIDX_DATA_OTHERLINKACTIVE_SHIFT		9
#define D11_MLO_PUQLMIDX_DATA_OTHERLINKACTIVE_MASK \
	(0x00000001 << D11_MLO_PUQLMIDX_DATA_OTHERLINKACTIVE_SHIFT)

/* This bit can't be used as it is reserved at hardware */
#define D11_MLO_PUQLMIDX_DATA_UNUSABLE_SHIFT			10
#define D11_MLO_PUQLMIDX_DATA_UNUSABLE_MASK \
	(0x00000001 << D11_MLO_PUQLMIDX_DATA_UNUSABLE_SHIFT)

#define D11_MLO_PUQLMIDX_DATA_TID_SHIFT				11
#define D11_MLO_PUQLMIDX_DATA_TID_MASK \
	(0x00000007 << D11_MLO_PUQLMIDX_DATA_TID_SHIFT)

#define D11_MLO_PUQLMIDX_DATA_UNHOOK_SHIFT			14
#define D11_MLO_PUQLMIDX_DATA_UNHOOK_MASK \
	(0x00000001 << D11_MLO_PUQLMIDX_DATA_UNHOOK_SHIFT)

#define D11_MLO_PUQLMIDX_DATA_LINKACTIVE_SHIFT			15
#define D11_MLO_PUQLMIDX_DATA_LINKACTIVE_MASK \
	(0x00000001 << D11_MLO_PUQLMIDX_DATA_LINKACTIVE_SHIFT)

#define WLTAB_PKT_SZ	64
#define WLTAB_PAD_SZ    4
#define	WLTAB_MAX_PKTS	256

#endif	/* _D11_H */
