/*
 * +--------------------------------------------------------------------------+
 * MLC HWA-Lite interface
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
 * $Id: mlc_hwalite.c 880303 2026-10-09 07:13:04Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * +--------------------------------------------------------------------------+
 */
#include <typedefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <bcm_context.h>
#include <bcmudp.h>
#include <d11_cfg.h>
#include <hndsoc.h>
#include <pcicfg.h>
#include <pcie_core.h>
#include <bcm_globals.h>
#include <mlc_lib.h>
#include <siutils.h>
#include <hndpmu.h>
#include <mlo_ipc.h>
#if defined(BCMHWA)
#include <hwa_lib.h>
#endif /* BCMHWA */
#include <bcmdevs.h>

#include <wlc.h>
#include <wlc_bmac.h>
#include <wlc_mlo.h>
#include <wlc_hw_priv.h>
#if defined(HWSPC_SOUP_BUILD)
#include <hwspc_lib.h>
#endif /* HWSPC_SOUP_BUILD */

#ifdef DONGLEBUILD
#error "HWALite is not meant for Dongle Build"
#endif /* DONGLEBUILD */

#ifndef MLC_ENAB_BLOCKS
#error "MLC BLOCKS needs to be enabled for HWALITE"
#endif /* MLC_ENAB_BLOCKS */

#define HWALITE_PREFIX	    IN_YELLOW"[HWALITE]"IN_NORMAL

#define HWALITE_MODE_NIC	    1		// Operating in NIC Mode
#define HWALITE_MODE_FD		    0		// Operating in FD Mode
#define HWALITE_TXBCAST_MODE_PROD   0		// LD update in Tx with Producer Table
#define HWALITE_TXBCAST_MODE_BMAP   1		// LD update in Tx with BMAP filed
#define HWALITE_RXMODE_MSDU	    0		// MSDU based Rx in non-MLO path at local AP
#define HWALITE_RXMODE_MPDU	    1		// MPDU based Rx in non-MLO path at local AP
#define HWALITE_RXMLO_MODE_MSDU	    0		// MSDU based Rx in MLO path at local AP
#define HWALITE_RXMLO_MODE_MPDU	    1		// MPDU based Rx in MLO path at local AP
#define HWALITE_RXMLO_PRX_8IN1      8		// MAC only can support 8in1 before rev141

/**
 * lazy count and timer usage in HWA:MAC_COUNTER_R2M and HWALITE:TIMER_MLO_CTRL registers.
 * HWA: mac_cnt_mlc_th is a "minimum threshold", so set value 1 means triggered by 2
 * HWALITE: TimerCntMLO_Lazy is a "counter", so set value 1 means triggered by 1
 * The timer value usage is different in HWA and HWALITE. Assume the timer value set to 16 us
 *    CD1.............CD2.............CD3.................CD4.................................CD5
 *    ^t1             ^t2             ^t3                 ^t4                                 ^t5
 *    In HWA, the timer is triggered when the delta between t4~t5 reaches to 16.
 *    In HWALITE, the timer is triggered when t1~tx reaches to 16
 */
#define MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY_CNT		WLC_INTRCVLAZY_FRAME_CNT
#define MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER_VAL		WLC_INTRCVLAZY_TIMEOUT

#define MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY_CNT_DISABLE	1
#define MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER_VAL_DISABLE	40 // in us

/* For MLO, use timer values same as FD */
/* mirrors HWA_MLO_R2M_MAC_CNT_MLC_TH_MSDU/MPDU in hwa_lib.h, duplicated here since
 * hwa_lib.h is not always included in this file (only when BCMHWA is defined)
 */
#define MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY_MLO_CNT_MSDU	(31 + 1)
#define MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY_MLO_CNT_MPDU	(5 + 1)
#define MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER_MLO_VAL	MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER_VAL

/* HWALite register access macros */
#define HWALITE_SET_MODE(dev, val) \
({ \
	uint32 v32; \
	v32 = MLC_RD_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg); \
	v32 = BCM_CBF(v32, MLC_TOP_MLO_LD_UPDATE_CFG_MODESEL); \
	v32 |= BCM_SBF(val, MLC_TOP_MLO_LD_UPDATE_CFG_MODESEL); \
	MLC_WR_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg, v32); \
})

#define HWALITE_RXFIFO_LD_UPD(dev, fifo_idx, bmap, ld) \
({ \
	uint32 v32; \
	v32 = fifo_idx << MLC_TOP_MLO_RXFIFO_LD_UPDATE_FIFOID_SHIFT | \
		bmap << MLC_TOP_MLO_RXFIFO_LD_UPDATE_BMAP_SHIFT | \
		ld << MLC_TOP_MLO_RXFIFO_LD_UPDATE_LDINDEX_SHIFT; \
	MLC_WR_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.rxfifo_ld_upd, v32); \
})

#define HWALITE_TXFIFO_LD_UPD(dev, fifo_idx, bmap, ld) \
({ \
	uint32 v32; \
	v32 = fifo_idx << MLC_TOP_MLO_TXFIFO_LD_UPDATE_FIFOID_SHIFT | \
		bmap << MLC_TOP_MLO_TXFIFO_LD_UPDATE_BMAP_SHIFT | \
		ld << MLC_TOP_MLO_TXFIFO_LD_UPDATE_LDINDEX_SHIFT; \
	MLC_WR_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.txfifo_ld_upd, v32); \
})

#define HWALITE_AQM_LD_UPD(dev, fifo_idx, bmap, ld) \
({ \
	uint32 v32; \
	v32 = fifo_idx << MLC_TOP_MLO_AQM_LD_UPDATE_FIFOID_SHIFT | \
		bmap << MLC_TOP_MLO_AQM_LD_UPDATE_BMAP_SHIFT | \
		ld << MLC_TOP_MLO_AQM_LD_UPDATE_LDINDEX_SHIFT; \
	MLC_WR_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.aqm_ld_upd, v32); \
})

#define HWALITE_SET_APID(dev, val) \
({ \
	uint32 v32; \
	v32 = MLC_RD_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg); \
	v32 = BCM_CBF(v32, MLC_TOP_MLO_LD_UPDATE_CFG_CURRENTAPID); \
	v32 |= BCM_SBF(val, MLC_TOP_MLO_LD_UPDATE_CFG_CURRENTAPID); \
	MLC_WR_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg, v32); \
})

#define HWALITE_RXMLO_MODE(dev, val) \
({ \
	uint32 v32; \
	v32 = MLC_RD_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg); \
	v32 = BCM_CBF(v32, MLC_TOP_MLO_LD_UPDATE_CFG_RXMLOMODE); \
	v32 |= BCM_SBF(val, MLC_TOP_MLO_LD_UPDATE_CFG_RXMLOMODE); \
	MLC_WR_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg, v32); \
})

#define HWALITE_RX_MODE(dev, val) \
({ \
	uint32 v32; \
	v32 = MLC_RD_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg); \
	v32 = BCM_CBF(v32, MLC_TOP_MLO_LD_UPDATE_CFG_RXMODE); \
	v32 |= BCM_SBF(val, MLC_TOP_MLO_LD_UPDATE_CFG_RXMODE); \
	MLC_WR_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg, v32); \
})

#define HWALITE_TX_BCAST_MODE(dev, val) \
({ \
	uint32 v32; \
	v32 = MLC_RD_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg); \
	v32 = BCM_CBF(v32, MLC_TOP_MLO_LD_UPDATE_CFG_TXBCASTMODE); \
	v32 |= BCM_SBF(val, MLC_TOP_MLO_LD_UPDATE_CFG_TXBCASTMODE); \
	MLC_WR_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg, v32); \
})

#define HWALITE_TX_MLO_ENABLE(dev) \
({ \
	uint32 v32; \
	v32 = MLC_RD_REG_NAME(MLC_HWALITE, dev->regs, top, txqmap.txdma_mlo_cfg); \
	v32 = BCM_SBF(1, MLC_TOP_TXDMA_MLO_CFG_TXDMLOEN); \
	MLC_WR_REG_NAME(MLC_HWALITE, dev->regs, top, txqmap.txdma_mlo_cfg, v32); \
})

#define HWALITE_TX_MLO_DISABLE(dev) \
({ \
	uint32 v32; \
	v32 = MLC_RD_REG_NAME(MLC_HWALITE, dev->regs, top, txqmap.txdma_mlo_cfg); \
	v32 = BCM_CBF(v32, MLC_TOP_TXDMA_MLO_CFG_TXDMLOEN); \
	MLC_WR_REG_NAME(MLC_HWALITE, dev->regs, top, txqmap.txdma_mlo_cfg, v32); \
})

#define HWALITE_MODULE_ENABLE(dev) \
({ \
	uint32 v32; \
	v32 = MLC_RD_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg); \
	v32 |= BCM_SBF(1, MLC_TOP_MLO_LD_UPDATE_CFG_MODULEEN); \
	MLC_WR_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg, v32); \
})

#define HWALITE_MODULE_DISABLE(dev) \
({ \
	uint32 v32; \
	v32 = MLC_RD_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg); \
	v32 = BCM_CBF(v32, MLC_TOP_MLO_LD_UPDATE_CFG_MODULEEN); \
	MLC_WR_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg, v32); \
})

#define HWALITE_SET_HWSPCEN(dev) \
({ \
	uint32 v32; \
	MLC_ASSERT(MLCREV_GE(dev->corerev, MLC_COREREV13)); \
	v32 = MLC_RD_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg); \
	v32 |= BCM_SBF(1, MLC_TOP_MLO_LD_UPDATE_CFG_HWSPCEN); \
	MLC_WR_REG_NAME(MLC_HWALITE, dev->regs, top, hwalite_regs.ld_upd_cfg, v32); \
})

#define MAC_RX_FHR_REGION_SIZE_1MB		0x00100000 // 1MB region size

static uint16	mlc_hwalite_calculate_intmask(mlc_hwalite_t* hwalite);
static void	mlc_hwalite_mac_config(mlc_dev_t *dev);

bool
mlc_hwalite_is_enable(mlc_dev_t * dev)
{
	return (dev ? dev->hwalite.enab : FALSE);
}

/* MLC corerevs -
 *   Rev0  (6717A0)
 *   Rev1  (6716B0)
 *   Rev2  (6765A0)-- same as Rev1 + CRBCAWLMLC-45.
 *   Rev3  (6766A0)
 *   Rev4  (6711A0) ? SDTC interface
 *   Rev5  (6716B1) ? Keep rev to 1 in ipxact. but still uses
 *		    REV5 branch for 6716B1. same as Rev1 + CRBCAWLMLC-59
 *   Rev6  (6765A1) ? same as Rev2 + CRBCAWLMLC-59
 *   Rev7 ? Reserved
 *   Rev8 (6764A0)
 *
 * NOTE: Configuration of LazyTimer
 *
 * We always program D11 LazyTimer when HWALite is not enabled,
 * When enabled, we skip this programming in wlc_bmac.c and let the
 * HW aggregate based on HWALite timer config. Without HWALite config
 * D11 core will interrupt MLC for every packet and host will also be
 * interrupted for exery packet.
 *
 * Today HWALite timer_ctrl, fifo2_ctrl are programmed to interrupt
 * host for every packet or 40us. fifo2_ctrl programming is right But
 * we need to change timer_ctrl so that for fifo0 HWALite aggregates
 * packets as we were doing for non HWALite case.
 *
 * HWALite aap1_ctrl, aap2_ctrl are programmed to interrupt host for
 * every CD update received. cnt value of 1 in these registers means
 * interrupt per CD update (not packets) - Ken/Sean clarified.
 *
 * For 6765, mlo_ctrl is programmed for 32pkts or 40us in both MAP and AAPs.
 * Which means -
 *    - AAP will send CD update to MAP for every 32 packets received on fifo
 *    5/7. And since aap1/2_ctrl is programmed for 1 packets, host will be
 *    interrupted for every CD update i.e 32 pkts received on fifo 5/7.
 *    - MAP will interrupt hosts for every 32 packets received on fifo3
 */
/*
 * Configure Timers
 *	Bits	Name		Function
 *	31:24	TimerCnt_Lazy	Lazy count. disabled when the value is set to 0.
 *	23:0	TimerCnt_Timer	Lazy timer.
*/
static int
mlc_hwalite_timer_configure(mlc_hwalite_t *hwalite)
{
	mlc_dev_t * dev		= hwalite->dev;
	mlc_regs_t * regs	= dev->regs;
	uint32 v32 = 0;

	/* LazyTimer for RxFIFO-0 */
	if (MLCREV_GE(dev->corerev, MLC_COREREV8) ||
		MLCREV_IS(dev->corerev, MLC_COREREV3) ||
		MLCREV_IS(dev->corerev, MLC_COREREV4)) {
		/* Corerev >= 8, 6766A0, 6711A0 */
		v32 = BCM_SBF(MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY_CNT,
			MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY);
		v32 |= BCM_SBF(MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER_VAL,
			MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER);
	} else {
		/* MLC misses CD update from MAC if we enable LazyTimer on
		 * 6765A1. This causes ping failure or ping takes longer time
		 * to respond.
		 */
		v32 = BCM_SBF(MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY_CNT_DISABLE,
			MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY);
		v32 |= BCM_SBF(MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER_VAL_DISABLE,
			MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER);
	}
	MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.timer_ctrl, v32);

	/* LazyTimer for RxFIFO-2 */
	v32 = BCM_SBF(MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY_CNT_DISABLE,
		MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY);
	v32 |= BCM_SBF(MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER_VAL_DISABLE,
		MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER);
	MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.timer_rx2_ctrl, v32);

	/* LazyTimer for AAP RxFIFOs - interrupt for every CD update received from AAP */
	MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.timer_aap1_ctrl, v32);
	MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.timer_aap2_ctrl, v32);

	/**
	 * For the role of AAP, timer_mlo_ctrl controls the lazy count/timer to send
	 * a "RxFIFO CD update" MLC message from AAP to MAP.
	 */
	if (MLCREV_GE(dev->corerev, MLC_COREREV3)) {	/* 6766A0/6765A1 or latest */
		v32 = BCM_SBF(MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY_CNT,
			MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY);
		v32 |= BCM_SBF(MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER_MLO_VAL,
			MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER);
	} else if (MLCREV_GE(dev->corerev, MLC_COREREV2)) {	/* 6765A0 */
		v32 = BCM_SBF(1, MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY);
		v32 |= BCM_SBF(0xFFFF, MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER);
	} else {						/* 6726 */
		if (BCM6726_HW_CFG0(dev->sih->otpflag)) {
			/* Set the values same as FD (HWA) */
			v32 = BCM_SBF(MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY_MLO_CNT_MSDU,
				MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY);
			v32 |= BCM_SBF(MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER_MLO_VAL,
				MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER);
		} else {
			/* Lower lazy count value is causing AAP MLC queue (depth 4) overflow
			* in 6726b0 NIC mode. So setting the Lazy count to 32.
			*
			* Note: Larger Lazy count and timer will cause PING latencies in 6726b0
			*/
			v32 = BCM_SBF(32, MLC_TOP_TIMER_CTRL_TIMERCNT_LAZY);
			v32 |= BCM_SBF(0xFFFF, MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER);
		}
	}

	MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.timer_mlo_ctrl, v32);

	MLC_PRINT(HWALITE_PREFIX MLC_FMT "HWALite Timer Config\n", MLC_HWALITE_VAL);
	MLC_PRINT(HWALITE_PREFIX MLC_FMT "\ttimer_ctrl - 0x%X \tfifo2_ctrl - 0x%X\n",
		MLC_HWALITE_VAL,
		MLC_RD_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.timer_ctrl),
		MLC_RD_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.timer_rx2_ctrl));

	MLC_PRINT(HWALITE_PREFIX MLC_FMT "\tmlo_ctrl - 0x%X \taap1_ctrl - 0x%X \taap2_ctrl "
		" - 0x%X\n", MLC_HWALITE_VAL,
		MLC_RD_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.timer_mlo_ctrl),
		MLC_RD_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.timer_aap1_ctrl),
		MLC_RD_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.timer_aap2_ctrl));

	return BCME_OK;
} // mlc_hwalite_timer_configure

#if defined(MLC_REGS_DUMP_BUILD)
void
BCMPAGEABLEFN(mlc_hwalite_regs_dump)(mlc_hwalite_t *hwalite, struct bcmstrbuf * b)
{
	mlc_dev_t     * dev     = MLC_DEV(hwalite);

	MLC_BPRINT(b, MLC_FMT "regs %p mlo d11 regs %p\n",
		MLC_VAL(dev, MLC_HWALITE), dev->regs, hwalite->mlo_mac_regs);

	MLC_BPR_REG(b, top, hwalite.intstatus);
	MLC_BPR_REG(b, top, hwalite.intmask);
	MLC_BPR_REG(b, top, hwalite_regs.ld_upd_cfg);
	MLC_BPR_REG(b, top, hwalite_regs.rxfifo_ld_upd);
	MLC_BPR_REG(b, top, hwalite_regs.txfifo_ld_upd);
	MLC_BPR_REG(b, top, hwalite_regs.aqm_ld_upd);
	MLC_BPR_REG(b, top, hwalite_regs.ld_upd_sts);
	MLC_BPR_REG(b, top, txqmap.map_tbl_ctrl);
	MLC_BPR_REG(b, top, txqmap.map_tbl_wdata);
	MLC_BPR_REG(b, top, txqmap.map_tbl_rdata);
	MLC_BPR_REG(b, top, txqmap.txdma_mlo_cfg);
	MLC_BPR_REG(b, top, hwalite_rxfifo.cfg);
	MLC_BPR_REG(b, top, hwalite_rxfifo.sts);
	MLC_BPR_REG(b, top, hwalite_rxfifo.fifo0_ctrl);
	MLC_BPR_REG(b, top, hwalite_rxfifo.fifo2_ctrl);
	MLC_BPR_REG(b, top, hwalite_rxfifo.fifo3_ctrl);
	MLC_BPR_REG(b, top, hwalite_rxfifo.fifo5_ctrl);
	MLC_BPR_REG(b, top, hwalite_rxfifo.fifo7_ctrl);
	MLC_BPR_REG(b, top, hwalite_rxfifo.timer_ctrl);
	MLC_BPR_REG(b, top, hwalite_rxfifo.timer_rx2_ctrl);
	MLC_BPR_REG(b, top, hwalite_rxfifo.timer_mlo_ctrl);
	MLC_BPR_REG(b, top, hwalite_rxfifo.timer_aap1_ctrl);
	MLC_BPR_REG(b, top, hwalite_rxfifo.timer_aap2_ctrl);

	if (BCMSPLITRX_ENAB(dev->wlc)) {
		MLC_BPR_REG(b, top, hwalite_rxfifo.fifo1_ctrl);
		MLC_BPR_REG(b, top, hwalite_rxfifo.fifo4_ctrl);
		MLC_BPR_REG(b, top, hwalite_rxfifo.fifo6_ctrl);
		MLC_BPR_REG(b, top, hwalite_rxfifo.fifo8_ctrl);
	}
} // mlc_h2s_regs_dump
#endif /* MLC_REGS_DUMP_BUILD */

void // Dump the MLC HWALITE registers
BCMPAGEABLEFN(mlc_hwalite_dump)(mlc_hwalite_t *hwalite, struct bcmstrbuf *b, bool verbose,
	bool regs_dump)
{
	uint16 cd;
	uint32 fifo, mlo_unit;
	hwa_mlo_rxmode_ctx_t *mlo_rxmode;
	mlc_dev_t *dev = MLC_DEV(hwalite);
	mlc_hwalite_rxfill_t *rxfill = &hwalite->rxfill;
	uint32 i, splitidx, core;

	if (!mlc_hwalite_is_enable(dev))
		return;

	mlo_rxmode = &hwalite->mlo_rxmode;

	MLC_BPRINT(b, MLC_FMT "%s mode\n", MLC_VAL(dev, MLC_HWALITE),
		mlo_rxmode->prx_en ? "MPDU" : "MSDU");

	/* Dump Rx CD */
	for (splitidx = 0; splitidx < MLO_RXFIFO_NUM(dev); splitidx++) {
		MLC_BPRINT(b, "DMA\n");
		fifo = RX_FIFO + splitidx;
		cd = mlc_hwalite_rxfifo_cd(dev, fifo);
		MLC_BPRINT(b, "  RX%d: rcvstatus0 0x%04x\n", fifo, cd);
	}

	fifo = RX_FIFO2;
	cd = mlc_hwalite_rxfifo_cd(dev, fifo);
	MLC_BPRINT(b, "  RX%d: rcvstatus0 0x%04x\n", fifo, cd);

	for (splitidx = 0; splitidx < MLO_RXFIFO_NUM(dev); splitidx++) {
		fifo = RX_MLO_FIFO3 + splitidx;
		cd = mlc_hwalite_rxfifo_cd(dev, fifo);
		MLC_BPRINT(b, "  RX%d: rcvstatus0 0x%04x (MLO)\n", fifo, cd);
	}

	if (mlo_role(dev) == MLC_ROLE_MAP) {
		FOREACH_MLO_AAP(dev, mlo_unit) {
			for (splitidx = 0; splitidx < MLO_RXFIFO_NUM(dev); splitidx++) {
				fifo = MLO_MLOUNIT_TO_RXFIFO(mlo_unit, splitidx);
				cd = mlc_hwalite_rxfifo_cd(dev, fifo);
				MLC_BPRINT(b, "  RX%d: rcvstatus0 0x%04x (AAP%d)\n",
					fifo, cd, mlo_unit);
			}
		}
	}

	mlo_rxmode = &hwalite->mlo_rxmode;
	MLC_BPRINT(b, "MPDU mode info\n");
	MLC_BPRINT(b, "\tfifo3_rxbufsz 0x%04x fifo3_rxoffset 0x%04x\n"
		"\tfifo4_rxbufsz 0x%04x fifo4_rxoffset 0x%04x copycount 0x%04x\n"
		"\tprx_max_msdu_cnt 0x%04x prx_ext_offset 0x%04x\n",
		mlo_rxmode->fifo3_rxbufsz, mlo_rxmode->fifo3_rxoffset,
		mlo_rxmode->fifo4_rxbufsz, mlo_rxmode->fifo4_rxoffset,
		mlo_rxmode->copycount, mlo_rxmode->prx_max_msdu_cnt,
		mlo_rxmode->prx_ext_offset);

#if defined(MLC_REGS_DUMP_BUILD)
	if (regs_dump) mlc_hwalite_regs_dump(hwalite, b);
#endif

	if (mlo_role(dev) == MLC_ROLE_MAP) {
		MLC_BPRINT(b, "RXFILL Dump\n");

		FOREACH_MLO_AAP(dev, i) {
			core = i + 1;
			for (splitidx = 0; splitidx < MLO_RXFIFO_NUM(dev); splitidx++) {
				ASSERT((splitidx == 0) || BCMSPLITRX_ENAB(dev->wlc));
				MLC_BPRINT(b, "  [AAP%d Split%d] depth %d recvptr 0x%x "
					"macifs %d nrxpost %d fifo_addr_va %llx rcvptrbase %x\n",
					i, splitidx, rxfill->fifo_depth[core][splitidx],
					rxfill->dmarcv_ptr[core][splitidx],
					rxfill->hme_macifs[core][splitidx],
					rxfill->nrxpost[core][splitidx],
					rxfill->fifo_addr_va[core][splitidx],
					rxfill->rcvptrbase[core][splitidx]);
			}
		}
	}

	MLC_BPRINT(b, "\n");
}

static uint32
mlc_hwalite_hwalite_intr_to_rxintr(mlc_hwalite_t *hwalite, uint32 hwalite_intr)
{
	uint32 rxintr = 0;
	mlc_dev_t *dev  = hwalite->dev;
	wlc_info_t *wlc = dev->wlc;

	/* Only one HWALite interrupt is generated per link even if splitrx is enabled
	 * So, set both RxFIFO interrupt for both fifos in a SplitRx pair
	 */
#if defined(BCMSPLITRX)
	ASSERT(!BCMSPLITRX_ENAB(wlc) || D11REV_GE(wlc->hw->corerev, 141));
#endif /* BCMSPLITRX */

	if (hwalite_intr & MLC_HWALITE_FIFO0_INTMASK_MASK) {
		rxintr |= RX_INTR_FIFO_0;

#if defined(BCMSPLITRX)
		if (BCMSPLITRX_ENAB(wlc)) {
			rxintr |= RX_INTR_FIFO_1;
		}
#endif /* BCMSPLITRX */
	}

	if (hwalite_intr & MLC_HWALITE_FIFO2_INTMASK_MASK) {
		rxintr |= RX_INTR_FIFO_2;
	}

	if (wlc->pub->mlo_active == FALSE) {
		/* Don't process MLO RxFIFOs if MLO is down */
		goto done;
	}

	if (hwalite_intr & MLC_HWALITE_MLOFIFO_INTMASK_MASK) {
		rxintr |= RX_INTR_MLO_FIFO_3;
#if defined(BCMSPLITRX)
		if (BCMSPLITRX_ENAB(wlc)) {
			rxintr |= RX_INTR_MLO_FIFO_4;
		}
#endif /* BCMSPLITRX */
	}

	if (hwalite_intr & MLC_HWALITE_AAP1FIFO_INTMASK_MASK) {
		rxintr |= RX_INTR_MLO_FIFO_5;
#if defined(BCMSPLITRX)
		if (BCMSPLITRX_ENAB(wlc)) {
			rxintr |= RX_INTR_MLO_FIFO_6;
		}
#endif /* BCMSPLITRX */
	}

	if (hwalite_intr & MLC_HWALITE_AAP2FIFO_INTMASK_MASK) {
		rxintr |= RX_INTR_MLO_FIFO_7;
#if defined(BCMSPLITRX)
		if (BCMSPLITRX_ENAB(wlc)) {
			rxintr |= RX_INTR_MLO_FIFO_8;
		}
#endif /* BCMSPLITRX */
	}

done:
	return rxintr;
}

/* Schedule WLAN Rx processing for RxFIFOs */
static uint32
mlc_hwalite_process(mlc_hwalite_t *hwalite, uint32 intstatus)
{
	mlc_dev_t *dev  = hwalite->dev;
	wlc_info_t *wlc = dev->wlc;
	wlc_hw_info_t *wlc_hw = wlc->hw;
	uint32 pending_rx_fifos = 0, reschedule_rx_fifos = 0;
	int_lock_state_t saved;

	MLC_TRACE((HWALITE_PREFIX "wl%d mlc_hwalite_process intstatus 0x%X\n",
		dev->ap_unit, intstatus));

	if (wlc->pub->up == FALSE) {
		return 0;
	}

	int_lock(dev->osh, saved);
	pending_rx_fifos = wlc_hw->pending_rx_fifos;
	pending_rx_fifos |= mlc_hwalite_hwalite_intr_to_rxintr(hwalite, intstatus);
	wlc_hw->pending_rx_fifos = 0;
	int_unlock(dev->osh, saved);
	reschedule_rx_fifos = wlc_mac_process_rx_fifos(wlc, pending_rx_fifos);

	if (reschedule_rx_fifos != 0) {
		int_lock(dev->osh, saved);
		wlc_hw->pending_rx_fifos |= reschedule_rx_fifos;
		int_unlock(dev->osh, saved);
		return hwalite->intmask;
	}

	return 0;
}

/**
 * ISR for processing top level MLC HWALITE interrupt (MLC_INTSTATUS.HWALITE_INT).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static bool
mlc_isr_hwalite_top(uint32 intstatus, void *cbdata)
{
	mlc_hwalite_t *hwalite  = (mlc_hwalite_t*)cbdata;
	mlc_dev_t *dev  = hwalite->dev;

	ASSERT(intstatus & MLC_TOP_SYS_INTMASK_HWALITE_MASK);

	/* Read HWALITE interrupt status and call any registered handlers */
	mlc_intr_process(dev->osh, MLC_INTR_HWALITE);

	/* Don't request handler function */
	return FALSE;
}

/**
 * Interrupt handler for processing top level MLC HWALITE interrupts (HWALITE_INTSTATUS).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mlc_handler_hwalite(uint32 intstatus, void *cbdata)
{
	mlc_hwalite_t *hwalite  = (mlc_hwalite_t*)cbdata;

	/* Process pending HWALITE indications, reschedule if needed */
	return mlc_hwalite_process(hwalite, intstatus);
}

/* Dump PCIE BAR programming */
static void
BCMPAGEABLEFN(mlc_dump_pcie_conf_enum_space)(osl_t *osh, si_t *sih)
{
#ifdef BCMMLCDBG
	printk("PCIE Bar0 Dumping Configuration space registers -\n");
	printk("\tPCI_BAR0_WIN[0x%X] -> 0x%X\n",
		PCI_BAR0_WIN, OSL_PCI_READ_CONFIG(osh, PCI_BAR0_WIN, 4));
	printk("\tPCIE2_BAR0_WIN2[0x%X] -> 0x%X\n",
		PCIE2_BAR0_WIN2, OSL_PCI_READ_CONFIG(osh, PCIE2_BAR0_WIN2, 4));
	printk("\tPCIE2_BAR0_CORE2_WIN[0x%X] -> 0x%X\n",
		PCIE2_BAR0_CORE2_WIN,
		OSL_PCI_READ_CONFIG(osh, PCIE2_BAR0_CORE2_WIN, 4));
	printk("\tPCIE2_BAR0_CORE2_WIN2[0x%X] -> 0x%X\n\n",
		PCIE2_BAR0_CORE2_WIN2,
		OSL_PCI_READ_CONFIG(osh, PCIE2_BAR0_CORE2_WIN2, 4));

	printk("PCIE Bar0 Enumeration space registers -\n");
	printk("\tPCIE_ENUM_BAR0_WIN_EXT0[0x%X] -> 0x%X\n",
		PCIE_ENUM_BAR0_WIN_EXT0,
		si_corereg(sih, sih->buscoreidx, PCIE_ENUM_BAR0_WIN_EXT0, 0, 0));
	printk("\tPCIE_ENUM_BAR0_WIN_EXT1[0x%X] -> 0x%X\n",
		PCIE_ENUM_BAR0_WIN_EXT1,
		si_corereg(sih, sih->buscoreidx, PCIE_ENUM_BAR0_WIN_EXT1, 0, 0));
	printk("\tPCIE_ENUM_BAR0_WIN_EXT2[0x%X] -> 0x%X\n",
		PCIE_ENUM_BAR0_WIN_EXT2,
		si_corereg(sih, sih->buscoreidx, PCIE_ENUM_BAR0_WIN_EXT2, 0, 0));
	printk("\tPCIE_ENUM_BAR0_WIN_EXT3[0x%X] -> 0x%X\n",
		PCIE_ENUM_BAR0_WIN_EXT3,
		si_corereg(sih, sih->buscoreidx, PCIE_ENUM_BAR0_WIN_EXT3, 0, 0));
	printk("\tPCIE_ENUM_BAR0_WIN_EXT4[0x%X] -> 0x%X\n",
		PCIE_ENUM_BAR0_WIN_EXT4,
		si_corereg(sih, sih->buscoreidx, PCIE_ENUM_BAR0_WIN_EXT4, 0, 0));
	printk("\tPCIE_ENUM_BAR0_WIN_EXT5[0x%X] -> 0x%X\n",
		PCIE_ENUM_BAR0_WIN_EXT5,
		si_corereg(sih, sih->buscoreidx, PCIE_ENUM_BAR0_WIN_EXT5, 0, 0));
	printk("\tPCIE_ENUM_BAR0_WIN_EXT6[0x%X] -> 0x%X\n",
		PCIE_ENUM_BAR0_WIN_EXT6,
		si_corereg(sih, sih->buscoreidx, PCIE_ENUM_BAR0_WIN_EXT6, 0, 0));
#endif /* BCMMLCDBG */

	return;
}

#define HWALITE_MACREG_RECV0_OFFSET	0x220
#define HWALITE_D11_MAC1_APB_BASE_ADDR(osh, corerev)	((MLCREV_GE(corerev, MLC_COREREV2)) ? \
					D11_MAC1_APB_BASE_ADDR_REV2 : D11_MAC1_APB_BASE_ADDR(osh))
/* Returns rx dma regs for a given FiFo */
void *
mlc_hwalite_mlo_rx_dma_regs(mlc_dev_t *dev, uint32 splitfifo_idx)
{
	mlc_hwalite_t * hwalite = &dev->hwalite;
	void *macregs;

	macregs = (void *)(uintptr)(((volatile uint8*)(hwalite->mlo_mac_regs) +
		HWALITE_MACREG_RECV0_OFFSET) + (sizeof(fifo64_t) * splitfifo_idx));

	MLC_TRACE((HWALITE_PREFIX "MAC Rx regs for MLO FIFO%d - %p\n",
		fifo, macregs));

	return macregs;
}

static int
mlc_hwalite_s2s_cmd_send(mlc_hwalite_t *hwalite, uint32 peer_unit, uint32 cmd,
	uint8 *param, uint param_len)
{
	mlc_dev_t *dev;
	hwa_mlc_s2s_msg_t *s2s_msg;
	hwa_mlc_s2s_data_t *data;
	const enum mlc_s2s_svc_e svc_idx = MLC_S2S_SVC_HWA;
	uint32 s2s_prio;
	int avail, seq_num;

	dev = hwalite->dev;

	// Setup locals
	s2s_prio = MLC_S2S_PRIO_LO;
	s2s_msg = &(hwalite->s2s_msg);

	ASSERT((peer_unit != mlo_unit(dev)) && (peer_unit < PCIE_IPC_MLO_UNIT_MAX));
	ASSERT(s2s_msg);

	// Avail space in S2S ring
	avail = mlc_s2s_prod_avail(dev, peer_unit, s2s_prio, FALSE);
	if (avail <= 0) { // No space, bail out
		MLC_PRINT(HWALITE_PREFIX MLC_FMT"===> S2S_SVC_HWA: XMIT: NO RESOURCE "
			"peer %u prio %u\n",
			MLC_HWALITE_VAL, peer_unit, s2s_prio);
		return BCME_NORESOURCE;
	}

	s2s_msg->hdr.rtg.mlo_unit = peer_unit;
	s2s_msg->hdr.rtg.s2s_prio = s2s_prio;
	s2s_msg->hdr.bytes = sizeof(mlc_s2s_msg_t) + sizeof(hwa_mlc_s2s_data_t) + param_len;
	s2s_msg->hdr.context = dev->mlo_unit;

	data = (hwa_mlc_s2s_data_t*)s2s_msg->data;
	data->command = cmd;
	data->length = param_len;
	if (param) {
		memcpy(data->buffer, param, param_len);
	}

	MLC_INFO((HWALITE_PREFIX MLC_FMT "===> S2S_SVC_HWA: XMIT MESSAGE %s"
		"" MLC_S2S_MSG_RTG_FMT "\n",
		MLC_HWALITE_VAL, (cmd == HWA_MLC_S2S_TXFIFO_CTX) ? "TX" : "RX",
		MLC_S2S_MSG_VAL(&s2s_msg->hdr)));
	seq_num = mlc_s2s_msg_xfer(dev, svc_idx, &s2s_msg->hdr); // cannot fail

	BCM_REFERENCE(seq_num);
	MLC_INFO((HWALITE_PREFIX MLC_FMT "===> S2S_SVC_HWA: SUCCESS: seq_num %d\n",
		MLC_HWALITE_VAL, seq_num));

	return BCME_OK;
}

static void
mlc_hwalite_mlo_txfifo_config(mlc_hwalite_t *hwalite, uint32 fifo_map,
	uint32 peer_unit, uint32 fifo_aap)
{
	mlc_hwalite_txfifo_t *txfifo;
	hwa_mlo_txfifo_ctx_t mlo_txfifo_ctx;

	txfifo = &hwalite->txfifo;
	ASSERT(mlo_role(hwalite->dev) == MLC_ROLE_MAP);

	mlo_txfifo_ctx.fifo_base      = txfifo->fifo_base[fifo_map];
	mlo_txfifo_ctx.fifo_depth     = txfifo->fifo_depth[fifo_map];
	mlo_txfifo_ctx.aqm_fifo_base  = txfifo->aqm_fifo_base[fifo_map];
	mlo_txfifo_ctx.aqm_fifo_depth = txfifo->aqm_fifo_depth[fifo_map];
	mlo_txfifo_ctx.hme_macifs     = txfifo->hme_macifs[fifo_map];
	mlo_txfifo_ctx.fifo_idx       = (uint8)fifo_aap;

	mlc_hwalite_s2s_cmd_send(hwalite, peer_unit, HWA_MLC_S2S_TXFIFO_CTX,
		(uint8 *)&mlo_txfifo_ctx, sizeof(hwa_mlo_txfifo_ctx_t));
}

static void
mlc_hwalite_mlo_rxmode_config(mlc_hwalite_t *hwalite)
{
	mlc_dev_t *dev;
	hwa_mlo_rxmode_ctx_t mlo_rxmode; // MLO RX mode
	uint32 peer_unit;
	wlc_info_t *wlc;

	dev = hwalite->dev;

	ASSERT(dev->mlo_unit == MLC_UNIT_MAP);

	wlc = (wlc_info_t *)dev->wlc;

	/* Reset previous MLO RxDMA configuration as MLO role might have changed */
	wlc_bmac_mlo_reset_dmarx_config(dev->wlc);

	bzero(&mlo_rxmode, sizeof(hwa_mlo_rxmode_ctx_t));
	wlc_bmac_get_mlo_rxmode(wlc, &mlo_rxmode);

#ifdef WL_HWSPC
	if (HWSPC_ENAB(wlc->pub) && hwspc_rxpath_get_mpdu_mode(WL_HWSPC_DEVP(wlc))) {
		mlc_mlo_mpdu_mode_configure(dev);
	} else
#endif /* WL_HWSPC */
	{
		HWALITE_RXMLO_MODE(dev, HWALITE_RXMLO_MODE_MSDU);
	}

	hwalite->mlo_rxmode = mlo_rxmode;

	mlc_hwalite_timer_configure(hwalite);

#if defined(HWSPC_SOUP_BUILD)
	if (HWSPC_RXPATH_ENAB(wlc->pub)) {
		return;
	}
#endif /* HWSPC_SOUP_BUILD */

	/* Loop for all AAPs */
	for (peer_unit = 1; peer_unit < mlo_total(dev); peer_unit++) {
		if (dev->state < mlc_state_sync_e) {
			/* send MAP MLO RX mode to all active AAPs */
			if (!MLO_UNIT_IS_ACTIVE(dev, peer_unit)) {
				continue;
			}
		}
#if defined(MLC_REBIND)
		else {
			/* send MAP MLO RX mode to the pending active AAP */
			if (!MLO_UNIT_IS_PEND_ACTIVE(dev, peer_unit)) {
				continue;
			}
		}
#endif /* MLC_REBIND */

		mlc_hwalite_s2s_cmd_send(hwalite, peer_unit, HWA_MLC_S2S_RXMODE_CTX,
			(uint8 *)&mlo_rxmode, sizeof(hwa_mlo_rxmode_ctx_t));
	}
}

static void
mlc_hwalite_mlo_rxfill_config(mlc_hwalite_t *hwalite)
{
	mlc_hwalite_rxfill_t *rxfill;
	dma64addr_t fifo_addr;
	uint32 splitidx;
	hwa_mlo_rxfifo_ctx_t mlo_rxfifo_ctx;

#if defined(HWSPC_SOUP_BUILD)
	{
		wlc_info_t *wlc;

		wlc = (wlc_info_t *)hwalite->dev->wlc;
		if (HWSPC_RXPATH_ENAB(wlc->pub)) {
			return;
		}
	}
#endif /* HWSPC_SOUP_BUILD */

	rxfill = &hwalite->rxfill;

	for (splitidx = 0; splitidx < PEER_HWA_RXFIFO_MAX; splitidx++) {

		PHYSADDR64HISET(fifo_addr,
			PHYSADDR64HI(rxfill->fifo_addr[HWA_MLO_RX_CORE][splitidx]));
		PHYSADDR64LOSET(fifo_addr,
			PHYSADDR64LO(rxfill->fifo_addr[HWA_MLO_RX_CORE][splitidx]));

		bcopy(&fifo_addr, &mlo_rxfifo_ctx.fifo_addr[splitidx], sizeof(dma64addr_t));
		mlo_rxfifo_ctx.fifo_depth[splitidx] =
			rxfill->fifo_depth[HWA_MLO_RX_CORE][splitidx];
		mlo_rxfifo_ctx.dmarcv_ptr[splitidx] =
			rxfill->dmarcv_ptr[HWA_MLO_RX_CORE][splitidx];
		mlo_rxfifo_ctx.hme_macifs[splitidx] =
			rxfill->hme_macifs[HWA_MLO_RX_CORE][splitidx];
		mlo_rxfifo_ctx.nrxpost[splitidx] =
			rxfill->nrxpost[HWA_MLO_RX_CORE][splitidx];
		mlo_rxfifo_ctx.fifo_addr_va[splitidx] =
			rxfill->fifo_addr_va[HWA_MLO_RX_CORE][splitidx];
		mlo_rxfifo_ctx.rcvptrbase[splitidx] =
			rxfill->rcvptrbase[HWA_MLO_RX_CORE][splitidx];
	}

	MLC_INFO((HWALITE_PREFIX "Rx MLO FIFO CONFIG >\n"));
	for (splitidx = 0; splitidx < PEER_HWA_RXFIFO_MAX; splitidx++) {
		MLC_INFO((HWALITE_PREFIX "\t [SPLITFIFO %d] addr <"DADDR64_FMT">"
			"depth %d recvptr 0x%x macifs %d nrxpost %d\n",
			splitidx, DADDR64_VAL(mlo_rxfifo_ctx.fifo_addr[splitidx]),
			mlo_rxfifo_ctx.fifo_depth[splitidx], mlo_rxfifo_ctx.dmarcv_ptr[splitidx],
			mlo_rxfifo_ctx.hme_macifs[splitidx], mlo_rxfifo_ctx.nrxpost[splitidx]));
	}

	mlc_hwalite_s2s_cmd_send(hwalite, PCIE_IPC_MLO_UNIT_MAP, HWA_MLC_S2S_RXFIFO_CTX,
		(uint8 *)&mlo_rxfifo_ctx, sizeof(hwa_mlo_rxfifo_ctx_t));
}

void // Configure a TxFIFO's pkt and aqm ring context in HWA AXI memory
mlc_hwalite_txfifo_config(mlc_dev_t *dev, uint32 core, uint32 fifo_idx,
	dma64addr_t fifo_base, uint32 fifo_depth, dma64addr_t aqm_fifo_base,
	uint32 aqm_fifo_depth, bool hme_macifs)
{
	mlc_hwalite_t *hwalite = &dev->hwalite;
	mlc_hwalite_txfifo_t *txfifo;

	MLC_INFO((HWALITE_PREFIX MLC_FMT "TX MLO FIFO config dev<%p> core<%u> fifo_idx<%u>"
		" depth<%u> addr<0x%08x,0x%08x>aqm depth<%u> aqm addr<0x%08x,0x%08x>\n",
		MLC_HWALITE_VAL, dev, core, fifo_idx, fifo_depth, fifo_base.loaddr,
		fifo_base.hiaddr, aqm_fifo_depth, aqm_fifo_base.loaddr, aqm_fifo_base.hiaddr));

	MLC_ASSERT(fifo_depth != 0U);
	MLC_ASSERT(aqm_fifo_depth != 0U);

	// Setup locals
	txfifo = &hwalite->txfifo;

	// Save settings in local state
	txfifo->fifo_base[fifo_idx] = fifo_base;
	txfifo->fifo_depth[fifo_idx] = fifo_depth;
	txfifo->aqm_fifo_base[fifo_idx] = aqm_fifo_base;
	txfifo->aqm_fifo_depth[fifo_idx] = aqm_fifo_depth;
	txfifo->hme_macifs[fifo_idx] = hme_macifs;
} // mlc_hwalite_txfifo_config

void // WL layer may directly configure HWA MAC FIFOs
mlc_hwalite_rxfill_fifo_attach(mlc_dev_t *dev, uint32 core, uint32 splitidx,
	uint32 depth, dma64addr_t fifo_addr, uintptr dmarcv_ptr,
	bool hme_macifs, uint32 nrxpost, uint64 fifo_addr_va,
	uint32 rcvptrbase)
{
	mlc_hwalite_t *hwalite = &dev->hwalite;
	mlc_hwalite_rxfill_t *rxfill;

	MLC_TRACE((HWALITE_PREFIX "RX MLO FIFO ATTACH dev<%p> core<%u> splitidx<%u>"
		" depth<%u> addr<0x%08x,0x%08x> dmarecv_ptr<0x%llx>\n",
		dev, core, splitidx,
		depth, fifo_addr.loaddr, fifo_addr.hiaddr, dmarcv_ptr));

	// Audit parameters and pre-conditions
	MLC_ASSERT(dev != (void*)NULL);
	MLC_ASSERT(core < PEER_HWA_RX_CORES_MAX);
	MLC_ASSERT(splitidx < PEER_HWA_RXFIFO_MAX);
	MLC_ASSERT(depth != 0U);
	MLC_ASSERT((fifo_addr.loaddr | fifo_addr.hiaddr) != 0U);

	// Setup locals
	rxfill = &hwalite->rxfill;

	// Save settings in local state
	rxfill->fifo_depth[core][splitidx] = depth;
	rxfill->dmarcv_ptr[core][splitidx] =
		HWALITE_D11_MAC1_APB_BASE_ADDR(dev->osh, dev->corerev) +
		(HWALITE_MACREG_RECV0_OFFSET + (sizeof(fifo64_t) * splitidx)) +
		OFFSETOF(dma64regs_t, ptr);
	rxfill->fifo_addr[core][splitidx].loaddr = fifo_addr.loaddr;
	rxfill->fifo_addr[core][splitidx].hiaddr = fifo_addr.hiaddr;
	rxfill->hme_macifs[core][splitidx] = hme_macifs;
	rxfill->nrxpost[core][splitidx] = nrxpost;
	rxfill->fifo_addr_va[core][splitidx] = fifo_addr_va;
	rxfill->rcvptrbase[core][splitidx] = rcvptrbase;

	// Mark FIFO as initialized. Used in construction of H2S RxFIFO interface
	rxfill->inited[core][splitidx] = TRUE;

} // mlc_hwalite_rxfill_fifo_attach

static void
mlc_hwalite_mlo_txfifo_queue_mapping(mlc_dev_t *dev)
{
	mlc_regs_t * regs;
	wlc_info_t *wlc;
	int j;
	uint32 fifo_map, fifo_aap;
	uint32 v32, wdata, wdata_ext;

	regs = dev->regs;
	wlc = (wlc_info_t *)dev->wlc;

	// Default setting is used for MAP.
	// Set TXDAAP1IDLIDX and TXDAAP2IDLIDX to MAP ID(0) for AAP.
	// As this will be used in Consumer table ID field to update the current index.
	if (mlo_role(dev) == MLC_ROLE_AAP) {
		v32 = MLC_RD_REG_NAME(MLC_HWALITE, regs, top, txqmap.txdma_mlo_cfg);
		v32 = BCM_CBF(v32, MLC_TOP_HWALITE_TXDMA_TXDMA_MLO_CFG_TXDAAP1IDLIDX);
		v32 = BCM_CBF(v32, MLC_TOP_HWALITE_TXDMA_TXDMA_MLO_CFG_TXDAAP2IDLIDX);
		MLC_WR_REG_NAME(MLC_HWALITE, regs, top, txqmap.txdma_mlo_cfg, v32);
	}

	// Only configure producer table and consumer table on MAP
	if (mlo_role(dev) == MLC_ROLE_MAP) {
		int iter;

		fifo_map = WLC_HW_TX_FIFO_MLO_START(wlc);
		for (iter = 0; iter < WLC_HW_NFIFO_MLO(wlc); iter++, fifo_map++) {

			fifo_aap = fifo_map;

			// Producer Queue Mapping Table Format:
			// |Valid bits|    AAP2    |	 AAP1   |    MAP     |
			// |  1  1  1 | 11-bit qID | 11-bit qID | 11-bit qID |
			wdata = BCM_SBF(fifo_map, MLC_TOP_TXQ_MAP_TBL_WDATA_MAP_QID);
			wdata_ext = BCM_SBIT(MLC_TOP_HWALITE_MLO_PQMT_EXT_MAP_VALID);
			for (j = 1; j < mlo_total(dev); j++) {
				if (!MLO_UNIT_IS_ACTIVE(dev, j) &&
					!MLO_UNIT_IS_PEND_ACTIVE(dev, j)) {
					continue;
				}
				wdata |= ((fifo_aap << (MLC_TOP_HWALITE_MLO_PQMT_QID_WIDTH * j)) &
				    (MLC_TOP_HWALITE_MLO_PQMT_QID_MASK <<
				    (MLC_TOP_HWALITE_MLO_PQMT_QID_WIDTH * j)));
				wdata_ext |= BCM_BIT(MLC_TOP_HWALITE_MLO_PQMT_EXT_VALID_WIDTH * j);
			}

			wdata_ext = wdata_ext << 1;

			MLC_WR_REG_NAME(MLC_HWALITE, regs, top, txqmap.map_tbl_wdata, wdata);
			// CTRL register. bit0/1/2 are "1"
			v32 = BCM_SBIT(MLC_TOP_TXQ_MAP_TBL_CTRL_TXQMAPTABLEEN) |
				BCM_SBIT(MLC_TOP_TXQ_MAP_TBL_CTRL_TXQMAPTABLEWR) |
				BCM_SBIT(MLC_TOP_TXQ_MAP_TBL_CTRL_TXQPRODUCERTABLEWR) |
				BCM_SBF(wdata_ext, MLC_TOP_TXQ_MAP_TBL_CTRL_TXQMAPTBLEXTWDATA) |
				BCM_SBF(fifo_map, MLC_TOP_TXQ_MAP_TBL_CTRL_TXQMAPTBLADDR);
			MLC_WR_REG_NAME(MLC_HWALITE, regs, top, txqmap.map_tbl_ctrl, v32);

			// all of configuration are done. CTRL register bit0/1/2 set to 3'b000.
			MLC_WR_REG_NAME(MLC_HWALITE, regs, top, txqmap.map_tbl_ctrl, 0);

			// Consumer Queue Mapping Table
			// Consumer Queue Mapping table Format:
			// |Valid |ID  |TxShadowQ|
			// |1bit  |2bit|8-bit	 |
			wdata = BCM_SBIT(MLC_TOP_HWALITE_MLO_CQMT_VALID) |
				BCM_SBF(0, MLC_TOP_HWALITE_MLO_CQMT_ID)|
				fifo_map;
			MLC_WR_REG_NAME(MLC_HWALITE, regs, top, txqmap.map_tbl_wdata, wdata);
			// CTRL register. bit0/1/3 are "1"
			v32 = BCM_SBIT(MLC_TOP_TXQ_MAP_TBL_CTRL_TXQMAPTABLEEN) |
				BCM_SBIT(MLC_TOP_TXQ_MAP_TBL_CTRL_TXQMAPTABLEWR) |
				BCM_SBIT(MLC_TOP_TXQ_MAP_TBL_CTRL_TXQCONSUMERTABLEWR) |
				BCM_SBF(fifo_map, MLC_TOP_TXQ_MAP_TBL_CTRL_TXQMAPTBLADDR);
			MLC_WR_REG_NAME(MLC_HWALITE, regs, top, txqmap.map_tbl_ctrl, v32);
			// all of configuration are done. CTRL register bit0/1/3 set to 3'b000.
			MLC_WR_REG_NAME(MLC_HWALITE, regs, top, txqmap.map_tbl_ctrl, 0);
		}
	}
}

void
BCMATTACHMLOFN(mlc_hwalite_mlo_config)(mlc_dev_t *dev)
{
	mlc_hwalite_t *hwalite = &dev->hwalite;
	wlc_info_t *wlc;

	wlc = (wlc_info_t *)dev->wlc;

	ASSERT(is_mlo_capable(dev->ap_unit));

	MLC_TRACE((HWALITE_PREFIX MLC_FMT "MLO CONFIG BGN\n", MLC_HWALITE_VAL));

	/* In Full model, HWSPC will take care of MLO TxFIFO configuration */
	if ((dev->mlo_unit == MLC_UNIT_MAP) &&
#if defined(HWSPC_SOUP_BUILD)
		!HWSPC_ENAB(wlc->pub) &&
#endif /* HWSPC_SOUP_BUILD */
		TRUE) {

		int fifo_map, fifo_aap, iter;
		uint32 peer_unit;

		fifo_map = WLC_HW_TX_FIFO_MLO_START(wlc);
		for (iter = 0; iter < WLC_HW_NFIFO_MLO(wlc); iter++, fifo_map++) {
			for (peer_unit = 1; peer_unit < mlo_total(dev); peer_unit++) {
				if (dev->state < mlc_state_sync_e) {
					/* send MAP MLO txfifo config to all active AAPs */
					if (!MLO_UNIT_IS_ACTIVE(dev, peer_unit)) {
						continue;
					}
				}
#if defined(MLC_REBIND)
				else {
					/* send MAP MLO txfifo config to the pending active AAP */
					if (!MLO_UNIT_IS_PEND_ACTIVE(dev, peer_unit)) {
						continue;
					}
				}
#endif /* MLC_REBIND */
				if (iter < mlo_nfifo(dev, peer_unit)) {
					fifo_aap = mlo_hw_fifo_start(dev, peer_unit);
					fifo_aap += iter;
					mlc_hwalite_mlo_txfifo_config(hwalite, fifo_map,
						peer_unit, fifo_aap);
				}
			}
		}
	}

	if (dev->mlo_unit == MLC_UNIT_MAP) {
		// Send MAP MLO RX mode to AAP
		mlc_hwalite_mlo_rxmode_config(hwalite);
	} else {
		// Send MLO rxfifo context from AAP to MAP
		mlc_hwalite_mlo_rxfill_config(hwalite);
	}

	/* Tx Queue Mapping */
	mlc_hwalite_mlo_txfifo_queue_mapping(dev);

	MLC_TRACE((HWALITE_PREFIX MLC_FMT "MLO CONFIG END\n", MLC_HWALITE_VAL));
}

void
mlc_hwalite_get_aux_rxdma_info(struct mlc_dev *dev, uint32 fifo, uint32 *nrxd,
	uint32 *nrxpost, uint64 *fifo_addr_va, uint32 *rcvptrbase)
{
	mlc_hwalite_t *hwalite = &dev->hwalite;
	mlc_hwalite_rxfill_t *rxfill = &hwalite->rxfill;
	uint32 mlo_unit = MLO_RXFIFO_TO_MLOUNIT(fifo);
	uint32 splitidx = MLO_RXFIFO_TO_SPLITIDX(fifo);
	uint core = mlo_unit + 1;

	/* caller verified */
	ASSERT(IS_MLO_RXFIFO(fifo));

	ASSERT((mlo_role(dev) == MLC_ROLE_MAP));

	/* Fifo# will always be 0 as NIC does not operate on split rx mode */
	if (nrxd) *nrxd = rxfill->fifo_depth[core][splitidx];
	if (nrxpost) *nrxpost = rxfill->nrxpost[core][splitidx];
	if (fifo_addr_va) *fifo_addr_va = rxfill->fifo_addr_va[core][splitidx];
	if (rcvptrbase) *rcvptrbase = rxfill->rcvptrbase[core][splitidx];

	return;
}

static void
mlc_hwalite_mlo_rxmode_process(mlc_dev_t *dev, uint8 *param, uint16 param_len)
{
	wlc_info_t * wlc = (wlc_info_t *)dev->wlc;
	mlc_hwalite_t * hwalite = &dev->hwalite;
	mlc_regs_t * regs	= dev->regs;
	hwa_mlo_rxmode_ctx_t *mlo_rxmode;

	mlo_rxmode = (hwa_mlo_rxmode_ctx_t *)param;
	ASSERT(param_len == sizeof(hwa_mlo_rxmode_ctx_t));

	/* MAC only can support PRX 8in1 before rev 141 */
	if (mlo_rxmode->prx_max_msdu_cnt > HWALITE_RXMLO_PRX_8IN1 &&
		D11REV_LT(wlc->pub->corerev, 141)) {
		mlo_rxmode->prx_max_msdu_cnt = HWALITE_RXMLO_PRX_8IN1;
		MLC_PRINT(HWALITE_PREFIX MLC_FMT "MAC rev %d only can support PRX 8in1\n",
			MLC_HWALITE_VAL, wlc->pub->corerev);
	}

	hwalite->mlo_rxmode = *mlo_rxmode;

	MLC_INFO((HWALITE_PREFIX MLC_FMT "Rx PROCESS MLO RX MODE CONFIG >\n", MLC_HWALITE_VAL));

	/* Set the MAP MLO RX mode */
	wlc_bmac_set_mlo_rxmode(wlc, mlo_rxmode);

	/* MAP is FD and in Paired RxLfrag mode aka MPDU mode */
	/* Do more MPDU specific setting */
	if ((mlo_is_map_splitfifo(dev) && mlo_rxmode->prx_en) || mlo_rxmode->mpdu_mode) {
		uint32 timer_mlo_ctrl = 0;
		bool hwspc_timer = FALSE;

		BCM_REFERENCE(hwspc_timer);

		/* LE Rev1 dosen't support MPDU mode */
		if (MLCREV_LE(dev->corerev, MLC_COREREV1)) {
			ASSERT(0);
		}

		HWALITE_RXMLO_MODE(dev, HWALITE_RXMLO_MODE_MPDU);

#ifdef WL_HWSPC
		if (MLCREV_GE(dev->corerev, MLC_COREREV18) && mlo_is_map_HWSPC(dev)) {
			mlo_ipc_ap_t *mlo_ipc_ap_map = NULL;

			mlo_ipc_ap_map = dev->mlo_ipc_ap_peer[MLC_UNIT_MAP];

			/* Update timer ctrl if Phys-HWSPC is enabled for Rx blocks in MAP */
			if (!(mlo_ipc_ap_map->hwspc_virt_blk_cfg & HWSPC_RXDATA_ID_MASK)) {
				hwspc_timer = TRUE;
			}
		}

		if (hwspc_timer) {
			timer_mlo_ctrl = BCM_SBF(HWSPC_TIMER_CTRL_TIMERCNT_LAZY_CNT_MPDU,
				MLC_TOP_TIMER_MLO_CTRL_TIMERCNTMLO_LAZY);
			timer_mlo_ctrl |= BCM_SBF(HWSPC_TIMER_CTRL_TIMERCNT_TIMER_MPDU,
				MLC_TOP_TIMER_MLO_CTRL_TIMERCNTMLO_TIMER);
		} else
#endif /* WL_HWSPC */
		if (MLCREV_GE(dev->corerev, MLC_COREREV9)) {
			timer_mlo_ctrl = BCM_SBF(5, MLC_TOP_TIMER_MLO_CTRL_TIMERCNTMLO_LAZY);
			timer_mlo_ctrl |= BCM_SBF(MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER_MLO_VAL,
				MLC_TOP_TIMER_MLO_CTRL_TIMERCNTMLO_TIMER);
		} else if (MLCREV_IS(dev->corerev, MLC_COREREV4) ||
			MLCREV_IS(dev->corerev, MLC_COREREV8)) {
			timer_mlo_ctrl = BCM_SBF(5, MLC_TOP_TIMER_MLO_CTRL_TIMERCNTMLO_LAZY);
			timer_mlo_ctrl |= BCM_SBF(MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER_MLO_VAL,
				MLC_TOP_TIMER_MLO_CTRL_TIMERCNTMLO_TIMER);
		} else {
			timer_mlo_ctrl = BCM_SBF(1, MLC_TOP_TIMER_MLO_CTRL_TIMERCNTMLO_LAZY);
			timer_mlo_ctrl |= BCM_SBF(MLC_TOP_TIMER_CTRL_TIMERCNT_TIMER_MLO_VAL,
				MLC_TOP_TIMER_MLO_CTRL_TIMERCNTMLO_TIMER);
		}
		MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.timer_mlo_ctrl,
			timer_mlo_ctrl);
	} else {
		HWALITE_RXMLO_MODE(dev, HWALITE_RXMLO_MODE_MSDU);
		mlc_hwalite_timer_configure(hwalite);
	}
}

static void
mlc_hwalite_mlo_rxfill_process_fifo_ctx(mlc_dev_t *dev, uint32 peer_unit,
	uint8 *param, uint16 param_len)
{
	mlc_hwalite_t * hwalite = &dev->hwalite;
	uint32 splitidx, core;
	hwa_mlo_rxfifo_ctx_t *mlo_rxfifo_ctx;
	mlc_hwalite_rxfill_t *rxfill = &hwalite->rxfill;
	hnddma_t *di;
	wlc_info_t *wlc;

	core = peer_unit + 1;
	mlo_rxfifo_ctx = (hwa_mlo_rxfifo_ctx_t *)param;
	ASSERT(param_len == sizeof(hwa_mlo_rxfifo_ctx_t));
	ASSERT(mlo_role(dev) == MLC_ROLE_MAP);

	for (splitidx = 0; splitidx < MLO_RXFIFO_NUM(dev); splitidx++) {
		ASSERT((splitidx == 0) || BCMSPLITRX_ENAB(dev->wlc));
		// Save settings in local state
		rxfill->fifo_depth[core][splitidx] = mlo_rxfifo_ctx->fifo_depth[splitidx];
		rxfill->dmarcv_ptr[core][splitidx] = mlo_rxfifo_ctx->dmarcv_ptr[splitidx];
		rxfill->fifo_addr[core][splitidx].loaddr =
			mlo_rxfifo_ctx->fifo_addr[splitidx].loaddr;
		rxfill->fifo_addr[core][splitidx].hiaddr =
			mlo_rxfifo_ctx->fifo_addr[splitidx].hiaddr;
		rxfill->hme_macifs[core][splitidx] = mlo_rxfifo_ctx->hme_macifs[splitidx];
		rxfill->nrxpost[core][splitidx] = mlo_rxfifo_ctx->nrxpost[splitidx];
		rxfill->fifo_addr_va[core][splitidx] = mlo_rxfifo_ctx->fifo_addr_va[splitidx];
		rxfill->rcvptrbase[core][splitidx] = mlo_rxfifo_ctx->rcvptrbase[splitidx];

		// Mark FIFO as initialized. Used in construction of H2S RxFIFO interface
		rxfill->inited[core][splitidx] = TRUE;
		MLC_INFO((HWALITE_PREFIX MLC_FMT "Rx PROCESS MLO FIFO CONFIG >\n",
			MLC_HWALITE_VAL));

		MLC_INFO((HWALITE_PREFIX MLC_FMT "\t [Core%d SPLITIDX%d] depth %d recvptr 0x%x "
			"macifs %d nrxpost %d fifo_addr_va %llx rcvptrbase %x\n", MLC_HWALITE_VAL,
			core, splitidx, rxfill->fifo_depth[core][splitidx],
			rxfill->dmarcv_ptr[core][splitidx], rxfill->hme_macifs[core][splitidx],
			rxfill->nrxpost[core][splitidx], rxfill->fifo_addr_va[core][splitidx],
			rxfill->rcvptrbase[core][splitidx]));

		wlc = (wlc_info_t *)dev->wlc;
		di = WLC_HW_MLO_RX_DI(wlc, MLO_SPLITIDX_TO_RXFIFO(splitidx));
		dma_mlo_aux_init(di);
#ifdef PP_XPM
		/* NOTE: dma_ppm_xpm_mlo_aux_init needs aux info to be
		 * synced across the radios. So can't be called during attach
		 */
		dma_pp_xpm_mlo_aux_init(di, peer_unit, rxfill->fifo_depth[core][splitidx]);
#endif /* PP_XPM */
	}
}

static void
mlc_hwalite_mlo_txfifo_process_fifo_ctx(mlc_dev_t *dev, uint8 *param, uint16 param_len)
{
	hwa_mlo_txfifo_ctx_t *mlo_txfifo_ctx;
	dma64addr_t     fifo_base;
	wlc_info_t *wlc;
	hnddma_t *di;
	mlc_hwalite_t * hwalite = &dev->hwalite;

	mlo_txfifo_ctx = (hwa_mlo_txfifo_ctx_t *)param;
	ASSERT(param_len == sizeof(hwa_mlo_txfifo_ctx_t));
	wlc = (wlc_info_t *)dev->wlc;

	if (param_len < sizeof(hwa_mlo_txfifo_ctx_t)) {
		MLC_ERROR((HWALITE_PREFIX MLC_FMT "HWA TxFifo CONFIG bad param_len %u\n",
			MLC_HWALITE_VAL, param_len));
		return;
	}

	if (!WLC_HW_FIFO_IS_MLO(wlc, mlo_txfifo_ctx->fifo_idx)) {
		MLC_ERROR((HWALITE_PREFIX MLC_FMT "HWA TxFifo CONFIG bad fifo_idx %u\n",
			MLC_HWALITE_VAL, mlo_txfifo_ctx->fifo_idx));
		return;
	}

	/* fifo_base/aqm_fifo_base are host physical addresses supplied by the
	 * peer and are programmed directly into this chip's own DMA engine.
	 * A valid DMA ring base/depth is never zero -- reject degenerate
	 * values before they are used anywhere. (These were previously
	 * unchecked; fifo_depth == 0 was only asserted deeper in
	 * mlc_hwalite_txfifo_config(), and ASSERT compiles out in release
	 * builds.)
	 */
	if (PHYSADDR64ISZERO(mlo_txfifo_ctx->fifo_base) ||
		mlo_txfifo_ctx->fifo_depth == 0U) {
		MLC_ERROR((HWALITE_PREFIX MLC_FMT "HWA TxFifo CONFIG bad fifo_base"
			" <"DADDR64_FMT"> depth %u\n",
			MLC_HWALITE_VAL, DADDR64_VAL(mlo_txfifo_ctx->fifo_base),
			mlo_txfifo_ctx->fifo_depth));
		return;
	}

	if (PHYSADDR64ISZERO(mlo_txfifo_ctx->aqm_fifo_base) ||
		mlo_txfifo_ctx->aqm_fifo_depth == 0U) {
		MLC_ERROR((HWALITE_PREFIX MLC_FMT "HWA TxFifo CONFIG bad aqm_fifo_base"
			" <"DADDR64_FMT"> depth %u\n",
			MLC_HWALITE_VAL, DADDR64_VAL(mlo_txfifo_ctx->aqm_fifo_base),
			mlo_txfifo_ctx->aqm_fifo_depth));
		return;
	}

	BCM_REFERENCE(hwalite);
	MLC_INFO((HWALITE_PREFIX MLC_FMT "HWA TxFifo CONFIG fifo [%d] "
		"fifobase<"DADDR64_FMT">/<"DADDR64_FMT">\n",
		MLC_HWALITE_VAL, mlo_txfifo_ctx->fifo_idx,
		DADDR64_VAL(mlo_txfifo_ctx->fifo_base),
		DADDR64_VAL(mlo_txfifo_ctx->aqm_fifo_base)));

	mlc_hwalite_txfifo_config(dev, 0, mlo_txfifo_ctx->fifo_idx,
		mlo_txfifo_ctx->fifo_base, mlo_txfifo_ctx->fifo_depth,
		mlo_txfifo_ctx->aqm_fifo_base, mlo_txfifo_ctx->aqm_fifo_depth,
		mlo_txfifo_ctx->hme_macifs);

#if defined(HWSPC_SOUP_BUILD)
	if (HWSPC_ENAB(wlc->pub)) {
		/* In Full model, HWSPC will take care of HNDMA TxFIFO configuration */
		return;
	}
#endif /* HWSPC_SOUP_BUILD */

	// Update base address for TXD and AQM.
	di = WLC_HW_DI(wlc, mlo_txfifo_ctx->fifo_idx);
	if (di) {
		fifo_base = mlo_txfifo_ctx->fifo_base;
		ASSERT((PHYSADDR64HI(fifo_base) & SI_PCIE_DMA_H32) == 0);
		dma64_mlo_hme_tx_update(di, fifo_base, mlo_txfifo_ctx->fifo_depth);
	}

	di = WLC_HW_AQM_DI(wlc, mlo_txfifo_ctx->fifo_idx);
	if (di) {
		fifo_base = mlo_txfifo_ctx->aqm_fifo_base;
		ASSERT((PHYSADDR64HI(fifo_base) & SI_PCIE_DMA_H32) == 0);
		dma64_mlo_hme_tx_update(di, fifo_base, mlo_txfifo_ctx->aqm_fifo_depth);
	}
}

/**
 * This is a callback function, registered as MLC_S2S_SVC_HWA.
 */
static void
mlc_hwalite_s2s_cmd_recv(enum mlc_s2s_svc_e svc_idx, void *svc_cbdata,
	mlc_s2s_msg_t *s2s_msg, S2S_CONSUME_E *consumed)
{
	mlc_dev_t *dev = (mlc_dev_t*)svc_cbdata;
	hwa_mlc_s2s_data_t *data = (hwa_mlc_s2s_data_t *)s2s_msg->data;
	uint8 cmd = data->command;
	uint8 *param = data->buffer;
	uint16 param_len = data->length;
	mlc_hwalite_t * hwalite = &dev->hwalite;
	uint32 peer_unit;

	MLC_ASSERT(svc_idx == MLC_S2S_SVC_HWA);
	BCM_REFERENCE(hwalite);

	peer_unit = s2s_msg->rtg.mlo_unit;
	MLC_TRACE((HWALITE_PREFIX MLC_FMT "<=== s2s_msg @ %p S2S_SVC_HWA: "
		"RECV MESSAGE %s" MLC_S2S_MSG_RTG_FMT " peer_unit %d\n",
		MLC_HWALITE_VAL, s2s_msg, (cmd == HWA_MLC_S2S_TXFIFO_CTX) ? "TX" : "RX",
		MLC_S2S_MSG_VAL(s2s_msg), peer_unit));

	BCM_REFERENCE(dev);
	BCM_REFERENCE(param);
	BCM_REFERENCE(param_len);

	switch (cmd) {
	case HWA_MLC_S2S_TXFIFO_CTX:
		mlc_hwalite_mlo_txfifo_process_fifo_ctx(dev, param, param_len);
		break;
	case HWA_MLC_S2S_RXFIFO_CTX:
		mlc_hwalite_mlo_rxfill_process_fifo_ctx(dev, peer_unit, param, param_len);
		break;
	case HWA_MLC_S2S_RXMODE_CTX:
		mlc_hwalite_mlo_rxmode_process(dev, param, param_len);
		break;
	default:
		break;
	}
}

#if defined(HWSPC_SOUP_BUILD) || (defined(WL_HWSPC) && !defined(HWSPC_RXPATH_BUILD))
/* When HWSPC is enabled, MLC_S2S_SVC_HWA wil be taken over by HWSPC device driver
 * but with SOUP MODEL, both HWSPC and HWALite should exists
 *
 * so S2S messages received by HWSPC will be forwarded to HWALite also
 */
void
mlc_hwalite_process_hwspc_s2s_cmd(mlc_dev_t *dev, enum mlc_s2s_svc_e svc_idx,
	mlc_s2s_msg_t *s2s_msg, S2S_CONSUME_E *consumed)
{
	void *svc_cbdata = (void *)dev;

	ASSERT(mlc_hwalite_is_enable(dev));

	mlc_hwalite_s2s_cmd_recv(svc_idx, svc_cbdata, s2s_msg, consumed);

}
#endif /* HWSPC_SOUP_BUILD || (WL_HWSPC && !HWSPC_RXPATH_BUILD) */

int
mlc_hwalite_mlo_start(mlc_dev_t * dev)
{
	uint32 nrxpost, rcvptrbase, nrxd, i, splitidx;

	// Configure MAP TXFIFO Producer/Consumer table again
	// when each APs nfifo_mlo attribute is ready after link state.
	mlc_hwalite_mlo_txfifo_queue_mapping(dev);

	/* Program Rx fifo ctrl for Aux */
	FOREACH_MLO_AAP(dev, i) {
		for (splitidx = 0; splitidx < MLO_RXFIFO_NUM(dev); splitidx++) {
			mlc_hwalite_get_aux_rxdma_info(dev, MLO_MLOUNIT_TO_RXFIFO(i, splitidx),
				&nrxd, &nrxpost, NULL, &rcvptrbase);

			mlc_hwalite_rxfifoctrl_upd(dev, MLO_MLOUNIT_TO_RXFIFO(i, splitidx),
				nrxd, rcvptrbase);
		}
	}

	/* Post RxBuffers to MLO RxFIFOs */
	wlc_update_mlo_rxfill(dev->wlc);

	return BCME_OK;
}

void
BCMPAGEABLEFN(mlc_hwalite_macreg_dump)(mlc_dev_t *dev)
{
	wlc_info_t *wlc		= (wlc_info_t *)dev->wlc;
	mlc_hwalite_t * hwalite = &dev->hwalite;
	uint	orig_core_idx, saved_intr_val;
	uint32  v32 = 0;
	void *rxdma_hwif_ctrl;
	void *regs;

	/* Switch to d11 and save the coreidx */
	si_switch_core(dev->sih, D11_CORE_ID, &orig_core_idx, &saved_intr_val);

	/* hc_hin_regs - mlo_ctl */
	regs = (void *)(uintptr)(((volatile uint8*)(hwalite->macregs) +
		HC_HIN_MLO_CTRL_REGS_OFFSET));

	rxdma_hwif_ctrl = (void *)(uintptr)((volatile uint8*)(hwalite->mlo_mac_regs) +
		D11_HC_MLO_HIN_RXDMA_HWIF_CTRL_OFFSET);

	v32 = MLC_RD_REG_ADDR(MLC_HWALITE, rxdma_hwif_ctrl);

	MLC_PRINT(HWALITE_PREFIX MLC_FMT "MAC Regs hwa_macif_ctl 0x%X "
		"rxdma_hwif_ctrl 0x%X mlo_ctl 0x%X\n",
		MLC_HWALITE_VAL, MLC_RD_REG16_ADDR(MLC_HWALITE, D11_HWA_MACIF_CTL(wlc)), v32,
		MLC_RD_REG_ADDR(MLC_HWALITE, regs));

	MLC_PRINT(HWALITE_PREFIX MLC_FMT "PMU_CHIPCTL3 0x%X\n", MLC_HWALITE_VAL,
		si_pmu_chipcontrol(dev->sih, PMU_CHIPCTL3, 0, 0));

	/* Restore original core */
	si_restore_core(dev->sih, orig_core_idx, saved_intr_val);
}

/* Configure mlo mac registers */
static void
mlc_hwalite_mlo_mac_config(mlc_dev_t *dev)
{
	wlc_info_t *wlc		= (wlc_info_t *)dev->wlc;
	mlc_hwalite_t * hwalite = &dev->hwalite;
	hwa_mlo_rxmode_ctx_t *mlo_rxmode = &hwalite->mlo_rxmode;
	uint	orig_core_idx, saved_intr_val;
	uint16	v16;
	uint32  v32 = 0;
	void *rxdma_hwif_ctrl;

	/* Switch to d11 and save the coreidx */
	si_switch_core(dev->sih, D11_CORE_ID, &orig_core_idx, &saved_intr_val);

	/* Enable TXDMA LD update in HWA_MACIF_CTL */
	v16 = BCM_SBF(1, _HWA_MACIF_CTL_TXDMAEN);

	MLC_UPD_REG16_ADDR(MLC_HWALITE, D11_HWA_MACIF_CTL(wlc),
		v16, _HWA_MACIF_CTL_TXDMAEN);

	/* Enable RXDMA LD update in HWA_MACIF_CTL */
	v16 = BCM_SBF(1, _HWA_MACIF_CTL_RXDMAEN);
	MLC_UPD_REG16_ADDR(MLC_HWALITE, D11_HWA_MACIF_CTL(wlc),
		v16, _HWA_MACIF_CTL_RXDMAEN);

	/* Update RXDMA_HWIF_CTRL */
	rxdma_hwif_ctrl = (void *)(uintptr)((volatile uint8*)(hwalite->mlo_mac_regs) +
		D11_HC_MLO_HIN_RXDMA_HWIF_CTRL_OFFSET);
	/* enabling following
	 * RxDma_LD_Upd_en
	 * RxDma2_LD_Upd_en
	 * Mlo_RxDma_LD_Upd_en
	 * RxDma_Mpdu_Upd_en
	 * RxDma2_Mpdu_Upd_en
	 * Mlo_RxDma_Mpdu_Upd_en
	 */
	v32 = BCM_SBIT(HWALITE_RXDMA_HWIF_CTRL_RXDMA_LD_UPD_EN) |
		BCM_SBIT(HWALITE_RXDMA_HWIF_CTRL_RXDMA2_LD_UPD_EN) |
		BCM_SBIT(HWALITE_RXDMA_HWIF_CTRL_MLO_RXDMA_LD_UPD_EN) |
		BCM_SBIT(HWALITE_RXDMA_HWIF_CTRL_RXDMA_MSDU_UPD_EN) |
		BCM_SBIT(HWALITE_RXDMA_HWIF_CTRL_RXDMA2_MPDU_UPD_EN) |
		BCM_SBIT(HWALITE_RXDMA_HWIF_CTRL_MLO_RXDMA_MSDU_UPD_EN);

	if (BCMSPLITRX_ENAB(dev->wlc)) {
		v32 |= BCM_SBIT(HWALITE_RXDMA_HWIF_CTRL_RXDMA1_LD_UPD_EN);
	}

	if (mlo_is_map_splitfifo(dev)) {

		v32 |= BCM_SBIT(HWALITE_RXDMA_HWIF_CTRL_MLO_RXDMA1_LD_UPD_EN);

		/* PAIRRX or HWSPC/MPDU mode */
		if (mlo_rxmode->prx_en || mlo_rxmode->mpdu_mode) {
			v32 = BCM_CBIT(v32, HWALITE_RXDMA_HWIF_CTRL_MLO_RXDMA_MSDU_UPD_EN);
			v32 |= BCM_SBIT(HWALITE_RXDMA_HWIF_CTRL_MLO_RXDMA_MPDU_UPD_EN);
		}
	} else {
		MLC_ASSERT(!BCMSPLITRX_ENAB(dev->wlc));
	}

	MLC_WR_REG_ADDR(MLC_HWALITE, rxdma_hwif_ctrl, v32);

	/* Read back */
	v32 = MLC_RD_REG_ADDR(MLC_HWALITE, rxdma_hwif_ctrl);
	MLC_PRINT(HWALITE_PREFIX MLC_FMT "hwa_macif_ctl 0x%X rxdma_hwif_ctrl 0x%X\n",
		MLC_HWALITE_VAL, MLC_RD_REG16_ADDR(MLC_HWALITE, D11_HWA_MACIF_CTL(wlc)), v32);

	/* Restore original core */
	si_restore_core(dev->sih, orig_core_idx, saved_intr_val);
}

static uint16 // Returns HWALite intmask for map and aap
BCMATTACHFN(mlc_hwalite_calculate_intmask)(mlc_hwalite_t* hwalite)
{
	mlc_dev_t	* dev = hwalite->dev;
	uint16		intmask = 0;
	wlc_info_t	* wlc = (wlc_info_t *)dev->wlc;

	intmask = (BCM_SBIT(MLC_TOP_HWALITE_RX_FIFO_INTR) |
		BCM_SBIT(MLC_TOP_HWALITE_RX_FIFO2_INTR));

	if (!MLO_DOWN(wlc->pub) && (mlo_role(dev) == MLC_ROLE_MAP)) {
		intmask |= (BCM_SBIT(MLC_TOP_HWALITE_RX_MAP_FIFO_INTR) |
			BCM_SBIT(MLC_TOP_HWALITE_RX_AAP1_FIFO_INTR) |
			BCM_SBIT(MLC_TOP_HWALITE_RX_AAP2_FIFO_INTR));
	}

	MLC_INFO((HWALITE_PREFIX MLC_FMT "hwalite intr mask 0x%X\n",
		MLC_HWALITE_VAL, intmask));

	return intmask;
}

/* MLC hwalite module init (WLAN UP) */
void
mlc_hwalite_init(mlc_dev_t *dev)
{
	mlc_hwalite_t	* hwalite = &dev->hwalite;
	wlc_info_t	* wlc = dev->wlc;
	hnddma_t	* di;
	dmaaddr_t	fifo_base;
	uint64		fifo_base_va;
	uint32		nrxpost, rcvptrbase, nrxd;

	MLC_TRACE((MLC_FMT "ENTER\n", MLC_HWALITE_VAL));

	HWALITE_TX_MLO_ENABLE(dev);
	HWALITE_MODULE_ENABLE(dev);

	mlc_hwalite_mac_config(dev);

	/* program hwalite rxfifo0ctrl */
	di = WLC_HW_DI(wlc, RX_FIFO);
	dma_get_fifo_info(di, &fifo_base, &nrxd, FALSE);
	dma_get_di_rxinfo(di, &nrxpost, &fifo_base_va, &rcvptrbase);
	mlc_hwalite_rxfifoctrl_upd(wlc->mlc_dev, RX_FIFO, nrxd, rcvptrbase);

	if (BCMSPLITRX_ENAB(dev->wlc)) {
		/* program hwalite rxfifo1ctrl */
		di = WLC_HW_DI(wlc, RX_FIFO1);
		dma_get_fifo_info(di, &fifo_base, &nrxd, FALSE);
		dma_get_di_rxinfo(di, &nrxpost, &fifo_base_va, &rcvptrbase);
		mlc_hwalite_rxfifoctrl_upd(wlc->mlc_dev, RX_FIFO1, nrxd, rcvptrbase);
	}

	/* program hwalite rxfifo2ctrl */
	di = WLC_HW_DI(wlc, RX_FIFO2);
	dma_get_fifo_info(di, &fifo_base, &nrxd, FALSE);
	dma_get_di_rxinfo(di, &nrxpost, &fifo_base_va, &rcvptrbase);
	mlc_hwalite_rxfifoctrl_upd(wlc->mlc_dev, RX_FIFO2, nrxd, rcvptrbase);

	hwalite->intmask = mlc_hwalite_calculate_intmask(hwalite);

	mlc_intr_enable(dev->osh, MLC_INTR_HWALITE, hwalite->intmask);

	// HW need 10 us delay to restore producer and consumer table def values.
	OSL_DELAY(20);

	mlc_hwalite_mlo_txfifo_queue_mapping(dev);

	return;
}

/* MLC hwalite module reset */
void
mlc_hwalite_reset(mlc_dev_t *dev)
{
	mlc_hwalite_t	* hwalite = &dev->hwalite;

	HWALITE_TX_MLO_DISABLE(dev);
	HWALITE_MODULE_DISABLE(dev);

	mlc_intr_disable(dev->osh, MLC_INTR_HWALITE, hwalite->intmask);

	return;
}

int // Link to peer AP's MLO IPC
BCMATTACHMLOFN(mlc_hwalite_link_mlo_ipc)(mlc_hwalite_t* hwalite, mlo_ipc_t * mlo_ipc)
{
	return 0;
}

/*
 * +--------------------------------------------------------------------------+
 *  Implementation of MLC HWA-Lite Detach / Attach
 * +--------------------------------------------------------------------------+
 */
int
BCMATTACHFN(mlc_hwalite_attach)(mlc_dev_t * dev, mlc_hwalite_t * hwalite)
{
	int     bcme    = BCME_OK;
	wlc_info_t *wlc;

	MLC_ASSERT(dev);
	MLC_ASSERT(dev == MLC_DEV(hwalite));

	hwalite->dev        = dev;
	wlc = (wlc_info_t *)dev->wlc;

	MLC_TRACE((HWALITE_PREFIX MLC_FMT "ATTACH BGN\n", MLC_HWALITE_VAL));

	ASSERT(mlc_hwalite_is_enable(dev));

	MLC_ASSERT(BUSTYPE(dev->sih->bustype) == PCI_BUS ||
		EMBEDDED_11BE_CORE(dev->sih->chip) || EMBEDDED_11BN_CORE(dev->sih->chip));

	if (BUSTYPE(dev->sih->bustype) == PCI_BUS) {
		/* Map 2nd D11 Core register region */
		hwalite->mlo_mac_regs = pcie_bar_window_map_fixed(dev->osh,
			PCIE_BAR(0), PCIE_BAR_WINDOW_CONFIG, PCIE_BAR_WINDOW_4K,
			pcie_bar_get_core_pa(dev->sih,
				D11_CORE_ID, 0, CORE_SLAVE_PORT_0, CORE_BASE_ADDR_1, 0),
				PCIE_BAR_ATTR_NONE, NULL, "MLC_HWALITE");

		/* Map Axi slave Tx win1 region */
		hwalite->mlc_axi_slave_txmem_win1 = pcie_bar_window_map_dynamic(dev->osh,
			PCIE_BAR(0), PCIE_BAR_WINDOW_CONFIG, PCIE_BAR_WINDOW_4K,
			MLC_AXI_BASE_ADDR(dev->osh, dev->corerev, dev->chip_id) +
				MLC_AXI_TXMEM_WIN1_OFFSET,
			PCIE_BAR_ATTR_NONE, NULL, "MLC_HWALITE_0");

		/* Map Axi slave Tx win2 region */
		hwalite->mlc_axi_slave_txmem_win2 = pcie_bar_window_map_dynamic(dev->osh,
			PCIE_BAR(0), PCIE_BAR_WINDOW_CONFIG, PCIE_BAR_WINDOW_4K,
			MLC_AXI_BASE_ADDR(dev->osh, dev->corerev, dev->chip_id) +
				MLC_AXI_TXMEM_WIN2_OFFSET,
			PCIE_BAR_ATTR_NONE, NULL, "MLC_HWALITE_1");

		/* Map Axi slave Rx region */
		hwalite->mlc_axi_slave_rxmem = pcie_bar_window_map_dynamic(dev->osh,
			PCIE_BAR(0), PCIE_BAR_WINDOW_CONFIG, PCIE_BAR_WINDOW_4K,
			MLC_AXI_BASE_ADDR(dev->osh, dev->corerev, dev->chip_id) +
				MLC_AXI_RXMEM_OFFSET,
			PCIE_BAR_ATTR_NONE, NULL, "MLC_HWALITE_2");

		mlc_dump_pcie_conf_enum_space(dev->osh, dev->sih);
	} else {
		uint32 mlc_cpu_addr_pa = SI_AXI_TO_CPU_ADDR_PA(dev->sih,
			MLC_AXI_BASE_ADDR(dev->osh, dev->corerev, dev->chip_id));
		uchar *axi_base = (uchar*)(uintptr)SI_PA_TO_VA(dev->sih, mlc_cpu_addr_pa);

		/* no DOT11MAC register region1 in 6765, so manually compute base addr */
		uint32 mac_cpu_addr_pa = SI_AXI_TO_CPU_ADDR_PA(dev->sih,
			D11_MAC1_APB_BASE_ADDR_REV2);
		hwalite->mlo_mac_regs = (uchar*)(uintptr)SI_PA_TO_VA(dev->sih, mac_cpu_addr_pa);

		WL_PRINT(("%s, mlo_mac_regs = %p, axi_base = %p (va=%p)\n", __FUNCTION__,
			hwalite->mlo_mac_regs, axi_base, (uchar*)SI_ENUM_BASE_VA(dev->sih)));
		/* Map Axi slave Tx regions */
		hwalite->mlc_axi_slave_txmem_win1 = (volatile void *)
			(axi_base + MLC_AXI_TXMEM_WIN1_OFFSET);
		hwalite->mlc_axi_slave_txmem_win2 = (volatile void *)
			(axi_base + MLC_AXI_TXMEM_WIN2_OFFSET);
		/* Map Axi slave Rx region */
		hwalite->mlc_axi_slave_rxmem = (volatile void *) (axi_base + MLC_AXI_RXMEM_OFFSET);
	}

	hwalite->macregs = wlc->regs;
	/* Native default copycount */
	hwalite->mlo_rxmode.copycount = COPY_CNT_BYTES;

#if defined(HWSPC_SOUP_BUILD) || (defined(WL_HWSPC) && !defined(HWSPC_RXPATH_BUILD))
	/* In Full model, HWSPC owns the MLC_S2S_SVC_HWA service and HWSPC will route
	 * S2S messages to hwalite using mlc_hwalite_process_hwspc_s2s_cmd()
	 */
	if (!HWSPC_ENAB(wlc->pub))
#endif /* HWSPC_SOUP_BUILD || (WL_HWSPC && !HWSPC_RXPATH_BUILD) */
	{
		mlc_s2s_svc_config(dev, MLC_S2S_SVC_HWA, mlc_hwalite_s2s_cmd_recv, dev);
	}

	hwalite->intmask = mlc_hwalite_calculate_intmask(hwalite);

	/* Register handler for top level MLC HWALITE interface update interrupt */
	mlc_intr_register_and_enable(dev->osh, MLC_INTR_SYS,
		MLC_TOP_SYS_INTMASK_HWALITE_MASK, mlc_isr_hwalite_top, hwalite, NULL, NULL);

	/* Register handler for MLC HWALITE interrupts */
	mlc_intr_register_ex(dev->osh, MLC_INTR_HWALITE, MLC_TOP_HWALITE_INTMASK_MASK,
		NULL, NULL, mlc_handler_hwalite, hwalite, SCHEDULER_DEFAULT_INT_PRIORITY,
		SCHEDULER_DEFAULT_INT_QUOTA, NULL, INTR_HANDLER_FLAG_UPDATE);

	mlc_rxcfg_configure(dev);
	mlc_hwalite_timer_configure(hwalite);

	HWALITE_TX_BCAST_MODE(dev, HWALITE_TXBCAST_MODE_PROD);
	//HWALITE_TX_BCAST_MODE(dev, HWALITE_TXBCAST_MODE_BMAP);

	HWALITE_SET_APID(dev, mlo_unit(dev));

	HWALITE_SET_MODE(dev, HWALITE_MODE_NIC);

	if (MLCREV_GE(dev->corerev, MLC_COREREV13)) {
		if (mlo_is_map_HWSPC(dev)) {
			MLC_PRINT(HWALITE_PREFIX MLC_FMT "Setting HWSPC mode in MLC\n",
				MLC_HWALITE_VAL);
			HWALITE_SET_HWSPCEN(dev);
		}
	}

	HWALITE_TX_MLO_ENABLE(dev);

	/* TODO:SET TXDMA APID for aap2 */

	/* Enable module */
	HWALITE_MODULE_ENABLE(dev);

	MLC_PRINT(HWALITE_PREFIX MLC_FMT "ATTACH END %s ENAB %d mlo_macregs %p chipctrl3 0x%X\n",
		MLC_HWALITE_VAL, bcme ? "KO" : "OK", dev->hwalite.enab, hwalite->mlo_mac_regs,
		si_pmu_chipcontrol(dev->sih, PMU_CHIPCTL3, 0, 0));

	return bcme;
}

int // Detach the MLC HWA-Lite
BCMATTACHFN(mlc_hwalite_detach)(mlc_hwalite_t * hwalite)
{
	mlc_dev_t	  * dev = hwalite->dev;

	if (!mlc_hwalite_is_enable(dev))
		return BCME_OK;

	/* for an embedded WLAN core chip */
	if (dev->sih != NULL && BUSTYPE(dev->sih->bustype) == SI_BUS) {
		if (hwalite->mac_mlo_fhr_base != NULL) {
			REG_UNMAP(hwalite->mac_mlo_fhr_base);
		}
	}

	HWALITE_MODULE_DISABLE(dev);

	return BCME_OK;
}

static void
mlc_hwalite_mac_config(mlc_dev_t *dev)
{
	mlc_hwalite_t *hwalite = &dev->hwalite;
	hwa_mlo_rxmode_ctx_t *mlo_rxmode = &hwalite->mlo_rxmode;
	volatile void *macregs;
	void *regs;
	uint32 v32;
	bool map_is_splitfifo;

	map_is_splitfifo = mlo_is_map_splitfifo(dev);

	macregs = hwalite->macregs;
	/* hc_hin_regs - mlo_ctl */
	regs = (void *)(uintptr)(((volatile uint8*)(macregs) +
		HC_HIN_MLO_CTRL_REGS_OFFSET));

	/* [rx_host_nic_mode] is always NIC
	 * [dma_idx_unit_mode] must be descriptor basis
	 */
	v32 = BCM_SBIT(D11_HC_HIN_MLO_CTRL_IDX_MODE) |
		BCM_SBIT(D11_HC_HIN_MLO_CTRL_HOST_NIC_MODE);

	if (map_is_splitfifo) {
		/* Paired RxLfrag */
		if (mlo_rxmode->prx_en) {
			// Enable LFRAG Pack feature enable.
			v32 |= BCM_SBIT(D11_HC_HIN_MLO_CTRL_MLO_RX_LFRAG_PACK_EN);
		}
	} else {
		/* [mlo_rx_host_nic_mode] is NIC if MAP is not splitfifo */
		v32 |= BCM_SBIT(D11_HC_HIN_MLO_CTRL_MLO_HOST_NIC_MODE);
	}

	v32 |= BCM_SBIT(D11_HC_HIN_MLO_CTRL_QREMAP_MODE_EN);

	MLC_WR_REG_ADDR(MLC_HWALITE, regs, v32);
#ifdef BCMQT
	OSL_DELAY(100);
#endif /* BCMQT */
	/* Read back */
	v32 = MLC_RD_REG_ADDR(MLC_HWALITE, regs);
	MLC_PRINT(HWALITE_PREFIX MLC_FMT "%s: Set mlo_ctl 0x%X\n",
		MLC_HWALITE_VAL, __FUNCTION__, v32);

	/* Paired RxLfrag */
	if (map_is_splitfifo && mlo_rxmode->prx_en) {
		uint16 v16;

		/* hc_hin_regs - ctdma_ctl */
		regs = (void *)(uintptr)(((volatile uint8*)(macregs) +
			HC_HIN_CTDMA_CTL_REGS_OFFSET));
		/* ctdma_ctl:mpduext_data_offset */
		v32 = BCM_SBF(mlo_rxmode->prx_ext_offset,
			D11_HC_HIN_CTDMA_CTL_MPDUEXT_DATA_OFFSET);

		MLC_WR_REG_ADDR(MLC_HWALITE, regs, v32);
#ifdef BCMQT
		OSL_DELAY(100);
#endif /* BCMQT */
		/* Read back */
		v32 = MLC_RD_REG_ADDR(MLC_HWALITE, regs);
		MLC_PRINT(HWALITE_PREFIX MLC_FMT "%s: Set ctdma_ctl 0x%X\n",
			MLC_HWALITE_VAL, __FUNCTION__, v32);

		/* hc_hin_regs - dagg_ctl */
		regs = (void *)(uintptr)(((volatile uint8*)(macregs) +
			HC_HIN_DAGG_CTL_REGS_OFFSET));

		/* dagg_ctl: en_max_msdu_count_check, max_msdu_count */
		v16 = MLC_RD_REG16_ADDR(MLC_HWALITE, regs);
		v16 = BCM_CBF(v16, D11_HC_HIN_DAGG_CTL_MAX_MSDU_COUNT);
		v16 |= BCM_SBF(mlo_rxmode->prx_max_msdu_cnt,
			D11_HC_HIN_DAGG_CTL_MAX_MSDU_COUNT)
			| BCM_SBIT(D11_HC_HIN_DAGG_CTL_EN_MAX_MSDU_COUNT_CHECK);

		MLC_WR_REG16_ADDR(MLC_HWALITE, regs, v16);
#ifdef BCMQT
		OSL_DELAY(100);
#endif /* BCMQT */
		/* Read back */
		v16 = MLC_RD_REG16_ADDR(MLC_HWALITE, regs);
		MLC_PRINT(HWALITE_PREFIX MLC_FMT "%s: Set dagg_ctl 0x%X\n",
			MLC_HWALITE_VAL, __FUNCTION__, v16);
	}

	mlc_hwalite_mlo_mac_config(dev);
}

#define	B2I(bytes, size)	((uint16)((bytes) / (size)))
/* Rxfifo ctrl update for mlo rxfifo */
void
mlc_hwalite_rxfifoctrl_upd(mlc_dev_t *dev, uint32 fifo, uint32 fifo_depth, uint32 rcvptrbase)
{
	mlc_regs_t * regs	= dev->regs;
	uint32 v32 = 0;
	uint16 idx = (B2I(rcvptrbase, sizeof(dma64dd_t)));

	switch (fifo) {
	    case RX_FIFO:
		    v32 |= BCM_SBF(fifo_depth, MLC_TOP_RXFIFO0_CTRL_RX0DEPTH);
		    v32 |= BCM_SBF(idx, MLC_TOP_RXFIFO0_CTRL_RX0INDEX);
		    MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.fifo0_ctrl, v32);
		    break;
	    case RX_FIFO1:
		    v32 |= BCM_SBF(fifo_depth, MLC_TOP_RXFIFO1_CTRL_RX1DEPTH);
		    v32 |= BCM_SBF(idx, MLC_TOP_RXFIFO1_CTRL_RX1INDEX);
		    MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.fifo1_ctrl, v32);
		    break;
	    case RX_FIFO2:
		    v32 |= BCM_SBF(fifo_depth, MLC_TOP_RXFIFO2_CTRL_RX2DEPTH);
		    v32 |= BCM_SBF(idx, MLC_TOP_RXFIFO2_CTRL_RX2INDEX);
		    MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.fifo2_ctrl, v32);
		    break;
	    case RX_MLO_FIFO3:
		    v32 |= BCM_SBF(fifo_depth, MLC_TOP_RXFIFO3_CTRL_RX3DEPTH);
		    v32 |= BCM_SBF(idx, MLC_TOP_RXFIFO3_CTRL_RX3INDEX);
		    MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.fifo3_ctrl, v32);
		    break;
	    case RX_MLO_FIFO4:
		    v32 |= BCM_SBF(fifo_depth, MLC_TOP_RXFIFO4_CTRL_RX4DEPTH);
		    v32 |= BCM_SBF(idx, MLC_TOP_RXFIFO4_CTRL_RX4INDEX);
		    MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.fifo4_ctrl, v32);
		    break;
	    case RX_MLO_FIFO5:
		    v32 |= BCM_SBF(fifo_depth, MLC_TOP_RXFIFO5_CTRL_RX5DEPTH);
		    v32 |= BCM_SBF(idx, MLC_TOP_RXFIFO5_CTRL_RX5INDEX);
		    MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.fifo5_ctrl, v32);
		    break;
	    case RX_MLO_FIFO6:
		    v32 |= BCM_SBF(fifo_depth, MLC_TOP_RXFIFO6_CTRL_RX6DEPTH);
		    v32 |= BCM_SBF(idx, MLC_TOP_RXFIFO6_CTRL_RX6INDEX);
		    MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.fifo6_ctrl, v32);
		    break;
	    case RX_MLO_FIFO7:
		    v32 |= BCM_SBF(fifo_depth, MLC_TOP_RXFIFO7_CTRL_RX7DEPTH);
		    v32 |= BCM_SBF(idx, MLC_TOP_RXFIFO7_CTRL_RX7INDEX);
		    MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.fifo7_ctrl, v32);
		    break;
	    case RX_MLO_FIFO8:
		    v32 |= BCM_SBF(fifo_depth, MLC_TOP_RXFIFO8_CTRL_RX8DEPTH);
		    v32 |= BCM_SBF(idx, MLC_TOP_RXFIFO8_CTRL_RX8INDEX);
		    MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_rxfifo.fifo8_ctrl, v32);
		    break;
	    default:
		ASSERT(0);
	}

	MLC_INFO((HWALITE_PREFIX "wl%d RxFifo CTRL update fifo %d idx %d depth %d val 0x%X\n",
		dev->ap_unit, fifo, idx, fifo_depth, v32));
}

void
mlc_hwalite_rxfifo_ld_upd(mlc_dev_t *dev, uint32 fifo, uint16 idx)
{
	mlc_regs_t * regs	= dev->regs;
	uint32 v32 = 0;

	v32 |= BCM_SBF(fifo, MLC_TOP_MLO_RXFIFO_LD_UPDATE_FIFOID);
	v32 |= BCM_SBF(1, MLC_TOP_MLO_RXFIFO_LD_UPDATE_BMAP);
	v32 |= BCM_SBF(idx, MLC_TOP_MLO_RXFIFO_LD_UPDATE_LDINDEX);

	MLC_TRACE((HWALITE_PREFIX "wl%d RxFifo LD update fifo[%d] idx %d[0x%x] val 0x%X\n",
		dev->ap_unit, fifo, idx, idx, v32));

	MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_regs.rxfifo_ld_upd, v32);
}

void
mlc_hwalite_txfifo_ld_upd(mlc_dev_t *dev, uint32 fifo, uint16 idx, bool aqm_fifo)
{
	mlc_regs_t * regs	= dev->regs;
	uint32 v32 = 0;

	v32 |= BCM_SBF(fifo, MLC_TOP_MLO_TXFIFO_LD_UPDATE_FIFOID);
	/* all bits set in bitaqm_fifoumap. Need bit details */
	v32 |= BCM_SBF(0xf, MLC_TOP_MLO_TXFIFO_LD_UPDATE_BMAP);
	v32 |= BCM_SBF(idx, MLC_TOP_MLO_TXFIFO_LD_UPDATE_LDINDEX);

	MLC_TRACE((HWALITE_PREFIX "wl%d %s Fifo LD update fifo[%d] idx %d[0x%x] val 0x%X\n",
		dev->ap_unit, aqm_fifo ? "AQM" : "TX", fifo, idx, idx, v32));

	if (aqm_fifo)
		MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_regs.aqm_ld_upd, v32);
	else
		MLC_WR_REG_NAME(MLC_HWALITE, regs, top, hwalite_regs.txfifo_ld_upd, v32);
}

void
mlc_hwalite_mlo_rcvlazy_update(mlc_dev_t *dev, uint32 intrcvlazy)
{
	mlc_hwalite_t * hwalite = &dev->hwalite;
	void *intrrcvlzy_addr;

	intrrcvlzy_addr = (void *)(uintptr)
	    ((volatile uint8*)(hwalite->mlo_mac_regs) + D11_HC_MLO_HIN_INTRCVLZY0_OFFSET);

	MLC_WR_REG_ADDR(MLC_HWALITE, intrrcvlzy_addr, intrcvlazy);

	intrrcvlzy_addr = (void *)(uintptr)
	    ((volatile uint8*)(hwalite->mlo_mac_regs) + D11_HC_MLO_HIN_INTRCVLZY1_OFFSET);

	MLC_WR_REG_ADDR(MLC_HWALITE, intrrcvlzy_addr, intrcvlazy);

	intrrcvlzy_addr = (void *)(uintptr)
	    ((volatile uint8*)(hwalite->mlo_mac_regs) + D11_HC_MLO_HIN_INTRCVLZY2_OFFSET);

	MLC_WR_REG_ADDR(MLC_HWALITE, intrrcvlzy_addr, intrcvlazy);
}

uint16
mlc_hwalite_rxfifo_cd(mlc_dev_t *dev, uint32 fifo)
{
	mlc_hwalite_t *hwalite = &dev->hwalite;
	uintptr axi_mem_addr;
	uint32 v32 = 0;
	uint16 idx = 0;

	axi_mem_addr = (uintptr)(hwalite->mlc_axi_slave_rxmem);
	axi_mem_addr += (fifo) * sizeof(uint32);

	MLC_RD_MEM32(MLC_HWALITE, uint32, axi_mem_addr, &v32);

	/* Mask lower 16 bits */
	idx = v32 & MLC_HWALITE_RXFIFO_CD_MASK;

	MLC_TRACE((HWALITE_PREFIX "wl%d RxFifo CD read fifo[%d] idx %d val 0x%X\n",
		dev->ap_unit, fifo, idx, v32));

	return idx;
}

#define MLC_AXI_SLAVE_TXMEM_AP_WIDTH            0x400

uint16
mlc_hwalite_txfifo_cd(mlc_dev_t *dev, uint32 fifo, bool is_aqm, int ap_mlo_unit)
{
	mlc_hwalite_t *hwalite = &dev->hwalite;
	uintptr axi_mem_addr;
	uint32 v32 = 0;
	uint16 idx = 0;

	/* HWALite Tx Collection memory (6K) is divided into two windows, win1
	 * 0x28720000-0x28721000 and win2 0x28721000-0x287217ff. Win1 is used for
	 * reading TXDMA descriptors for all APs and for reading AQM descriptors
	 * for MAP, Win2 is used for reading AQM descriptors for AAP1 and AAP2
	 *
	 *	----------------------------------------- 0x287217ff
	 *	|	AQM CD/LD for AAP2		|
	 *	----------------------------------------- 0x28721400
	 *	|	AQM CD/LD for AAP1		|
	 *	----------------------------------------- 0x28721000
	 *	|	AQM CD/LD for MAP (own AP)	|
	 *	----------------------------------------- 0x28720C00
	 *	|	TXDMA CD/LD for AAP2		|
	 *	----------------------------------------- 0x28720800
	 *	|	TADMA CD/LD for AAP1		|
	 *	----------------------------------------- 0x28720400
	 *	|	TXDMA CD/LD for MAP (own AP)	|
	 *	----------------------------------------- 0x28720000
	 */
	if (is_aqm) {
		if (ap_mlo_unit == mlo_unit(dev)) {
			axi_mem_addr = (uintptr)(hwalite->mlc_axi_slave_txmem_win1);
			/* Adjust to AQM offset */
			axi_mem_addr += (MLC_UNIT_MAX-1) * MLC_AXI_SLAVE_TXMEM_AP_WIDTH;
		} else {
			/* Only MAP may save AAPs AQM CD based on AAP's txdma_mlo_cfg config */
			MLC_ASSERT(mlo_unit(dev) == MLC_UNIT_MAP);
			MLC_ASSERT((ap_mlo_unit > MLC_UNIT_MAP) &&
				(ap_mlo_unit < (MLC_UNIT_MAX-1)));
			axi_mem_addr = (uintptr)(hwalite->mlc_axi_slave_txmem_win2);
			/* Adjust to AQM offset */
			axi_mem_addr += (uintptr)(ap_mlo_unit-1) * MLC_AXI_SLAVE_TXMEM_AP_WIDTH;
		}
	} else {
		axi_mem_addr = (uintptr)(hwalite->mlc_axi_slave_txmem_win1);
		if (ap_mlo_unit != mlo_unit(dev)) {
			/* Only MAP may save AAPs TXDMA CD based on AAP's txdma_mlo_cfg config */
			MLC_ASSERT(mlo_unit(dev) == MLC_UNIT_MAP);
			MLC_ASSERT((ap_mlo_unit > MLC_UNIT_MAP) &&
				(ap_mlo_unit < (MLC_UNIT_MAX-1)));
			/* Adjust to TXDMA offset */
			axi_mem_addr += (uintptr)ap_mlo_unit * MLC_AXI_SLAVE_TXMEM_AP_WIDTH;
		}
	}

	/* Adjust for fifo */
	axi_mem_addr += (fifo) * sizeof(uint32);

	MLC_RD_MEM32(MLC_HWALITE, uint32, axi_mem_addr, &v32);

	/* Mask lower 16 bits */
	idx = v32 & MLC_HWALITE_TXFIFO_CD_MASK;

	/* Note: AQM, TXDMA LD info only save in MAP Tx Collection memory */

	MLC_TRACE((HWALITE_PREFIX "wl%d %sFifo cd for fifo%d  idx %d val 0x%X\n",
		dev->ap_unit, is_aqm ? "AQM" : "TX", fifo, idx, v32));

	return idx;
}

uint16
mlc_hwalite_mlo_rxmode_copycount(mlc_dev_t *dev)
{
	mlc_hwalite_t *hwalite = &dev->hwalite;

	return hwalite->mlo_rxmode.copycount;
}

void
mlc_hwalite_mlo_role_reconfig(mlc_dev_t *dev)
{
	mlc_rxcfg_configure(dev);

	mlc_hwalite_rxfifoctrl_upd(dev, RX_MLO_FIFO5, 0, 0);
	mlc_hwalite_rxfifoctrl_upd(dev, RX_MLO_FIFO7, 0, 0);

	/* if splitfifo is enabled for nic */
	if (BCMSPLITRX_ENAB(dev->wlc)) {
		mlc_hwalite_rxfifoctrl_upd(dev, RX_MLO_FIFO6, 0, 0);
		mlc_hwalite_rxfifoctrl_upd(dev, RX_MLO_FIFO8, 0, 0);
	}

	HWALITE_SET_APID(dev, mlo_unit(dev));
}
