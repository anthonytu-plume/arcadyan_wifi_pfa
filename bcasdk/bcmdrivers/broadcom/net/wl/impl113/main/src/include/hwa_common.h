/**
 * -----------------------------------------------------------------------------
 *
 * Common definitions for HWA and HWA-Lite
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
 * $Id: hwa_common.h 878532 2026-09-04 05:02:52Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * -----------------------------------------------------------------------------
 */
#ifndef _HWA_COMMON_H
#define _HWA_COMMON_H

#include <typedefs.h>
#include <bcmdefs.h>
#include <sbhnddma.h>
#include <d11_hc_hin.h>
#ifdef BCMHWA
#include <hwa_export.h>
#endif /* BCMHWA */
#ifdef WL_HWSPC
#include <hwspc_export.h>
#endif /* WL_HWSPC */

#define HWA_PREFIX	IN_RED
#define HWA_POSTFIX	IN_NORMAL"\n"

#define PEER_HWA_TX_FIFOS	    256
#define PEER_HWA_RX_CORES_MAX	    5
#define PEER_HWA_RXFIFO_MAX         2     // number of RxFIFO filled
#define HWA_MLO_RX_CORE		    1
// MAC FIFO0 and FIFO1 Configuration
#define HWA_RXFIFO_MAX              2     // number of RxFIFO filled

#define HWSPC_PEER_RX_CORES_MAX     (PEER_HWA_RX_CORES_MAX)
#define HWSPC_PEER_RXFIFO_MAX       (PEER_HWA_RXFIFO_MAX)
#define HWSPC_MLO_RX_CORE           (HWA_MLO_RX_CORE)

/* Bits in rxdma_hwif_ctrl */
#define _RXDMA_HWIF_CTRL_RXDMA_LD_UPD_EN_SHIFT      0
#define _RXDMA_HWIF_CTRL_RXDMA_LD_UPD_EN_MASK \
	(0x1 << _RXDMA_HWIF_CTRL_RXDMA_LD_UPD_EN_SHIFT)
#define _RXDMA_HWIF_CTRL_RXDMA1_LD_UPD_EN_SHIFT      1
#define _RXDMA_HWIF_CTRL_RXDMA1_LD_UPD_EN_MASK \
	(0x1 << _RXDMA_HWIF_CTRL_RXDMA1_LD_UPD_EN_SHIFT)
#define _RXDMA_HWIF_CTRL_RXDMA2_LD_UPD_EN_SHIFT      2
#define _RXDMA_HWIF_CTRL_RXDMA2_LD_UPD_EN_MASK \
	(0x1 << _RXDMA_HWIF_CTRL_RXDMA2_LD_UPD_EN_SHIFT)
#define _RXDMA_HWIF_CTRL_MLO_RXDMA_LD_UPD_EN_SHIFT      4
#define _RXDMA_HWIF_CTRL_MLO_RXDMA_LD_UPD_EN_MASK \
	(0x1 << _RXDMA_HWIF_CTRL_MLO_RXDMA_LD_UPD_EN_SHIFT)
#define _RXDMA_HWIF_CTRL_MLO_RXDMA1_LD_UPD_EN_SHIFT      5
#define _RXDMA_HWIF_CTRL_MLO_RXDMA1_LD_UPD_EN_MASK \
	(0x1 << _RXDMA_HWIF_CTRL_MLO_RXDMA1_LD_UPD_EN_SHIFT)
#define _RXDMA_HWIF_CTRL_RXDMA_MSDU_UPD_EN_SHIFT      8
#define _RXDMA_HWIF_CTRL_RXDMA_MSDU_UPD_EN_MASK \
	(0x1 << _RXDMA_HWIF_CTRL_RXDMA_MSDU_UPD_EN_SHIFT)
#define _RXDMA_HWIF_CTRL_RXDMA_MPDU_UPD_EN_SHIFT      9
#define _RXDMA_HWIF_CTRL_RXDMA_MPDU_UPD_EN_MASK \
	(0x1 << _RXDMA_HWIF_CTRL_RXDMA_MPDU_UPD_EN_SHIFT)
#define _RXDMA_HWIF_CTRL_RXDMA2_MPDU_UPD_EN_SHIFT      10
#define _RXDMA_HWIF_CTRL_RXDMA2_MPDU_UPD_EN_MASK \
	(0x1 << _RXDMA_HWIF_CTRL_RXDMA2_MPDU_UPD_EN_SHIFT)
#define _RXDMA_HWIF_CTRL_MLO_RXDMA_MSDU_UPD_EN_SHIFT      11
#define _RXDMA_HWIF_CTRL_MLO_RXDMA_MSDU_UPD_EN_MASK \
	(0x1 << _RXDMA_HWIF_CTRL_MLO_RXDMA_MSDU_UPD_EN_SHIFT)
#define _RXDMA_HWIF_CTRL_MLO_RXDMA_MPDU_UPD_EN_SHIFT      12
#define _RXDMA_HWIF_CTRL_MLO_RXDMA_MPDU_UPD_EN_MASK \
	(0x1 << _RXDMA_HWIF_CTRL_MLO_RXDMA_MPDU_UPD_EN_SHIFT)

#define HWALITE_RXDMA_HWIF_CTRL_RXDMA_LD_UPD_EN_SHIFT \
	_RXDMA_HWIF_CTRL_RXDMA_LD_UPD_EN_SHIFT
#define HWALITE_RXDMA_HWIF_CTRL_RXDMA_LD_UPD_EN_MASK \
	_RXDMA_HWIF_CTRL_RXDMA_LD_UPD_EN_MASK
#define HWALITE_RXDMA_HWIF_CTRL_RXDMA1_LD_UPD_EN_SHIFT \
	_RXDMA_HWIF_CTRL_RXDMA1_LD_UPD_EN_SHIFT
#define HWALITE_RXDMA_HWIF_CTRL_RXDMA1_LD_UPD_EN_MASK \
	_RXDMA_HWIF_CTRL_RXDMA1_LD_UPD_EN_MASK
#define HWALITE_RXDMA_HWIF_CTRL_RXDMA2_LD_UPD_EN_SHIFT \
	_RXDMA_HWIF_CTRL_RXDMA2_LD_UPD_EN_SHIFT
#define HWALITE_RXDMA_HWIF_CTRL_RXDMA2_LD_UPD_EN_MASK \
	_RXDMA_HWIF_CTRL_RXDMA2_LD_UPD_EN_MASK
#define HWALITE_RXDMA_HWIF_CTRL_MLO_RXDMA_LD_UPD_EN_SHIFT \
	_RXDMA_HWIF_CTRL_MLO_RXDMA_LD_UPD_EN_SHIFT
#define HWALITE_RXDMA_HWIF_CTRL_MLO_RXDMA_LD_UPD_EN_MASK \
	_RXDMA_HWIF_CTRL_MLO_RXDMA_LD_UPD_EN_MASK
#define HWALITE_RXDMA_HWIF_CTRL_MLO_RXDMA1_LD_UPD_EN_SHIFT \
	_RXDMA_HWIF_CTRL_MLO_RXDMA1_LD_UPD_EN_SHIFT
#define HWALITE_RXDMA_HWIF_CTRL_MLO_RXDMA1_LD_UPD_EN_MASK \
	_RXDMA_HWIF_CTRL_MLO_RXDMA1_LD_UPD_EN_MASK
#define HWALITE_RXDMA_HWIF_CTRL_RXDMA_MSDU_UPD_EN_SHIFT \
	_RXDMA_HWIF_CTRL_RXDMA_MSDU_UPD_EN_SHIFT
#define HWALITE_RXDMA_HWIF_CTRL_RXDMA_MSDU_UPD_EN_MASK \
	_RXDMA_HWIF_CTRL_RXDMA_MSDU_UPD_EN_MASK
#define HWALITE_RXDMA_HWIF_CTRL_RXDMA_MPDU_UPD_EN_SHIFT \
	_RXDMA_HWIF_CTRL_RXDMA_MPDU_UPD_EN_SHIFT
#define HWALITE_RXDMA_HWIF_CTRL_RXDMA_MPDU_UPD_EN_MASK \
	_RXDMA_HWIF_CTRL_RXDMA_MPDU_UPD_EN_MASK
#define HWALITE_RXDMA_HWIF_CTRL_RXDMA2_MPDU_UPD_EN_SHIFT \
	_RXDMA_HWIF_CTRL_RXDMA2_MPDU_UPD_EN_SHIFT
#define HWALITE_RXDMA_HWIF_CTRL_RXDMA2_MPDU_UPD_EN_MASK \
	_RXDMA_HWIF_CTRL_RXDMA2_MPDU_UPD_EN_MASK
#define HWALITE_RXDMA_HWIF_CTRL_MLO_RXDMA_MSDU_UPD_EN_SHIFT \
	_RXDMA_HWIF_CTRL_MLO_RXDMA_MSDU_UPD_EN_SHIFT
#define HWALITE_RXDMA_HWIF_CTRL_MLO_RXDMA_MSDU_UPD_EN_MASK \
	_RXDMA_HWIF_CTRL_MLO_RXDMA_MSDU_UPD_EN_MASK
#define HWALITE_RXDMA_HWIF_CTRL_MLO_RXDMA_MPDU_UPD_EN_SHIFT \
	_RXDMA_HWIF_CTRL_MLO_RXDMA_MPDU_UPD_EN_SHIFT
#define HWALITE_RXDMA_HWIF_CTRL_MLO_RXDMA_MPDU_UPD_EN_MASK \
	_RXDMA_HWIF_CTRL_MLO_RXDMA_MPDU_UPD_EN_MASK

/* Bits in RMO_UCONTROL */
#define D11_RMO_UCONTROL_RMEM_IDX_SHIFT		0
#define D11_RMO_UCONTROL_RMEM_IDX_MASK		0xFFFF
#define D11_RMO_UCONTROL_ACCESS_TYPE_SHIFT	20
#define D11_RMO_UCONTROL_ACCESS_TYPE_MASK	(0xF << D11_RMO_UCONTROL_ACCESS_TYPE_SHIFT)
#define D11_RMO_UCONTROL_ACCESS_TYPE_WRITE	(0 << D11_RMO_UCONTROL_ACCESS_TYPE_SHIFT)
#define D11_RMO_UCONTROL_ACCESS_TYPE_READ	(1 << D11_RMO_UCONTROL_ACCESS_TYPE_SHIFT)
#define D11_RMO_UCONTROL_CMD_OP_SHIFT		24
#define D11_RMO_UCONTROL_CMD_OP_MASK		(0xF << D11_RMO_UCONTROL_CMD_OP_SHIFT)
#define D11_RMO_UCONTROL_CMD_OP_TAKE		(0 << D11_RMO_UCONTROL_CMD_OP_SHIFT)
#define D11_RMO_UCONTROL_CMD_OP_GIVE		(1 << D11_RMO_UCONTROL_CMD_OP_SHIFT)
#define D11_RMO_UCONTROL_DONE_SHIFT		31
#define D11_RMO_UCONTROL_DONE_MASK		(1 << D11_RMO_UCONTROL_DONE_SHIFT)
#define D11_RMO_UCONTROL_NOTDONE		(0 << D11_RMO_UCONTROL_DONE_SHIFT)
#define D11_RMO_UCONTROL_DONE			(1 << D11_RMO_UCONTROL_DONE_SHIFT)

/* Bits in RMO_DATASEL */
#define D11_RMO_DATASEL_DATASEL_ENAB		1

/* MLO unit to HWA MLO index */
#define HWA_MLO_NON_MLO_IDX	(0) // Not MLO
/* MLO index start from 1.  MLO unit start from 0. */
#define HWA_MLO_IS_MLO_IDX(i)	((i) > HWA_MLO_NON_MLO_IDX)
#define HWA_MLO_I2U(i)		((i) - 1)
#define HWA_MLO_U2I(u)		((u) + 1)

#ifdef BCMMLC
#include <mlc_export.h>
/* HWA MLC S2S commands */
typedef enum hwa_mlc_s2s_cmd {
	HWA_MLC_S2S_TXFIFO_CTX    =  0,
	HWA_MLC_S2S_RXFIFO_CTX    =  1,
	HWA_MLC_S2S_RXMODE_CTX    =  2,
	HWA_MLC_S2S_CMD_MAX
} hwa_mlc_s2s_cmd_t;

#define HWA_S2S_DATA_SZ		(MLC_S2S_MSGSZ_LO - sizeof(mlc_s2s_msg_t))

typedef struct hwa_mlo_txfifo_ctx {
	dma64addr_t     fifo_base;
	uint32          fifo_depth;
	dma64addr_t     aqm_fifo_base;
	uint32          aqm_fifo_depth;
	bool            hme_macifs;
	uint8           fifo_idx;
} hwa_mlo_txfifo_ctx_t, hwspc_mlo_txfifo_ctx_t;

typedef struct hwa_mlo_rxfifo_ctx {
	dma64addr_t     fifo_addr[HWA_RXFIFO_MAX];
	uint32          fifo_depth[HWA_RXFIFO_MAX];
	uint32          dmarcv_ptr[HWA_RXFIFO_MAX];
	bool            hme_macifs[HWA_RXFIFO_MAX];
	/* BCM_HWALITE */
	uint32		nrxpost[HWA_RXFIFO_MAX];
	uint64		fifo_addr_va[HWA_RXFIFO_MAX];
	uint32		rcvptrbase[HWA_RXFIFO_MAX];
} hwa_mlo_rxfifo_ctx_t, hwspc_mlo_rxfifo_ctx_t;

typedef struct hwa_mlo_rxmode_ctx {
	uint16          fifo3_rxbufsz;
	uint16          fifo3_rxoffset;   /* Offset required for HW (& Ucode) RxStatus */
	uint16          fifo4_rxbufsz;
	uint16          fifo4_rxoffset;   /* Offset requried for HW (& Ucode) RxStatus */
	uint16          copycount;        /* Copy count */
	uint16          prx_en;           /* Paired RxLfrag mode */
	uint16          prx_max_msdu_cnt; /* Maximum MSDU in Paired RxLfrag */
	uint16          prx_ext_offset;   /* MPDUext page data offset of Paired RxLfrag */
	uint16          mpdu_mode;        /* MPDU mode, 0: MSDU mode, 1: MPDU mode */
} hwa_mlo_rxmode_ctx_t, hwspc_mlo_rxmode_ctx_t;

typedef struct hwa_mlc_s2s_msg {
	mlc_s2s_msg_t hdr;
	uint8 data[HWA_S2S_DATA_SZ];
} hwa_mlc_s2s_msg_t, hwspc_mlc_s2s_msg_t;

/* HWA wrapper for s2s_msg::data */
typedef struct hwa_mlc_s2s_data {
	uint8 command;		/* Command - 8bit */
	uint8 version;		/* MLC Version */
	uint16 length;          /* length of buffer */
	uint8 buffer[];        /* command parameter */
} hwa_mlc_s2s_data_t, hwspc_mlc_s2s_data_t;

#endif /* BCMMLC */

/* hwa_macif_ctl(1) are plain MAC/D11 registers (not gated behind BCMHWA in
 * silicon). Their bitfield mask/shift constants live here rather than in
 * hwa_reg_defs.h/hwspc_reg_defs.h (both regdb-generated), since consumers
 * span both BCMHWA and non-BCMHWA builds (hwa_mac.c, hwspc_d11.c,
 * wlc_sts_xfer.c, mlc_hwalite.c), and every one of them already reaches
 * hwa_common.h unconditionally.
 */

/* Bits in hwa_macif_ctl1 */
#define _HWA_MACIF_CTL1_MACINFOSTATUSEN_SHIFT      0
#define _HWA_MACIF_CTL1_MACINFOSTATUSEN_MASK \
	(0x1 << _HWA_MACIF_CTL1_MACINFOSTATUSEN_SHIFT)

#define _HWA_MACIF_CTL1_MACINFOSTATUSMEM_APB      0
#define _HWA_MACIF_CTL1_MACINFOSTATUSMEM_AXI      1

#define _HWA_MACIF_CTL1_MACINFOSTATUSMEM_SHIFT      2
#define _HWA_MACIF_CTL1_MACINFOSTATUSMEM_MASK \
	(0x1 << _HWA_MACIF_CTL1_MACINFOSTATUSMEM_SHIFT)

#define _HWA_MACIF_CTL1_MACINFOSTATUS_COUNT_SHIFT      4
#define _HWA_MACIF_CTL1_MACINFOSTATUS_COUNT_MASK \
	(0x7 << _HWA_MACIF_CTL1_MACINFOSTATUS_COUNT_SHIFT)

#define	_HWA_MACIF_CTL1_MACINFOSTATUS_XFER_MASK \
	(_HWA_MACIF_CTL1_MACINFOSTATUSEN_MASK \
	 | _HWA_MACIF_CTL1_MACINFOSTATUS_COUNT_MASK \
	 | _HWA_MACIF_CTL1_MACINFOSTATUSMEM_MASK)

/* Bits in hwa_macif_ctl */
#define _HWA_MACIF_CTL_TXSTATUSEN_SHIFT      0
#define _HWA_MACIF_CTL_TXSTATUSEN_MASK \
	(0x1 << _HWA_MACIF_CTL_TXSTATUSEN_SHIFT)

#define _HWA_MACIF_CTL_TXDMAEN_SHIFT      1
#define _HWA_MACIF_CTL_TXDMAEN_MASK \
	(0x1 << _HWA_MACIF_CTL_TXDMAEN_SHIFT)

#define _HWA_MACIF_CTL_TXSTATUSMEM_APB      0
#define _HWA_MACIF_CTL_TXSTATUSMEM_AXI      1

#define _HWA_MACIF_CTL_TXSTATUSMEM_SHIFT      2
#define _HWA_MACIF_CTL_TXSTATUSMEM_MASK \
	(0x1 << _HWA_MACIF_CTL_TXSTATUSMEM_SHIFT)

#define _HWA_MACIF_CTL_RXDMAEN_SHIFT      3
#define _HWA_MACIF_CTL_RXDMAEN_MASK \
	(0x1 << _HWA_MACIF_CTL_RXDMAEN_SHIFT)

#define _HWA_MACIF_CTL_TXSTATUS_COUNT_SHIFT      4
#define _HWA_MACIF_CTL_TXSTATUS_COUNT_MASK \
	(0x7 << _HWA_MACIF_CTL_TXSTATUS_COUNT_SHIFT)

#define	_HWA_MACIF_CTL_TXSTATUS_XFER_MASK \
	(_HWA_MACIF_CTL_TXSTATUSEN_MASK \
	 | _HWA_MACIF_CTL_TXSTATUS_COUNT_MASK \
	 | _HWA_MACIF_CTL_TXSTATUSMEM_MASK)

#define _HWA_MACIF_CTL_TXSTATUSFIFO_AXI_SHIFT      7
#define _HWA_MACIF_CTL_TXSTATUSFIFO_AXI_MASK \
	(0x1 << _HWA_MACIF_CTL_TXSTATUSFIFO_AXI_SHIFT)

#define _HWA_MACIF_CTL_PHYRXSTATUSEN_SHIFT      8
#define _HWA_MACIF_CTL_PHYRXSTATUSEN_MASK \
	(0x1 << _HWA_MACIF_CTL_PHYRXSTATUSEN_SHIFT)

#define _HWA_MACIF_CTL_PHYRXSTATUSMEM_SHIFT      10
#define _HWA_MACIF_CTL_PHYRXSTATUSMEM_MASK \
	(0x1 << _HWA_MACIF_CTL_PHYRXSTATUSMEM_SHIFT)

#define _HWA_MACIF_CTL_PHYRXSTATUS_COUNT_SHIFT      12
#define _HWA_MACIF_CTL_PHYRXSTATUS_COUNT_MASK \
	(0x7 << _HWA_MACIF_CTL_PHYRXSTATUS_COUNT_SHIFT)

#define _HWA_MACIF_CTL_PHYRXSTATUS_XFER_MASK \
	(_HWA_MACIF_CTL_PHYRXSTATUSEN_MASK \
	 | _HWA_MACIF_CTL_PHYRXSTATUSMEM_MASK \
	 | _HWA_MACIF_CTL_PHYRXSTATUS_COUNT_MASK)

#define _HWA_MACIF_CTL_PHYRXSTATUSFIFO_AXI_SHIFT      15
#define _HWA_MACIF_CTL_PHYRXSTATUSFIFO_AXI_MASK \
	(0x1 << _HWA_MACIF_CTL_PHYRXSTATUSFIFO_AXI_SHIFT)

#endif /* _HWA_COMMON_H */
