/*
 * +--------------------------------------------------------------------------+
 * MLC Core Register Field Definitions
 * Assembled from various MLC top, dma, s2s, h2s, ipc reg_defs.h files
 *
 *                                                               xyz.txt
 *  mlc_top_reg_defs.h               Thu Apr 29 23:00:02 2021    f7be4f6
 *  mlc_dma_reg_defs.h               Thu Apr 29 22:59:59 2021    a6e6dc9
 *  mlc_s2s_reg_defs.h               Thu Apr 29 22:59:51 2021    14b8c14
 *  mlc_status_reg_defs.h            Thu Apr 29 22:59:49 2021    14b8c14
 *  mlc_mbox_ipc_reg_defs.h          Thu Apr 29 22:59:56 2021    32ef3ed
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
 * $Id: mlc_regs.h 879434 2026-09-23 01:42:26Z $
 *
 *  vim: set ts=4 noet sw=4 tw=80:
 *  -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * +--------------------------------------------------------------------------+
 */

#ifndef __mlc_regs_h_included__
#define __mlc_regs_h_included__

#include <typedefs.h>
#include <bcmdefs.h>
#include <mlc_reg_defs.h> // regdb.pl generated MLC SHIFT and MASK macros
#include <mlc_export.h>

#define MLC_REGS_NULL                   ((mlc_regs_t *)NULL)
#define MLC_AUDIT_REGS(_regs_)          MLC_ASSERT((_regs_) != MLC_REGS_NULL)

//  Maximum number of APs that can participate in MLO
#define MLC_UNIT_MAX            4

#define MLC_AP_AXIS_MAX_REV0		4
#define MLC_AP_AXIS_MAX_REV1		3

//  MLC Core instantiates a max of 8 M2M DMA channels
#define MLC_DMA_CH_MAX          8

// Two slot(ping, pong) pager per S2S and H2S circular ring
#define MLC_PGR_SLOT_MAX        2

/*
 *  S2S message rings are for AAPs to exchange messages with the MAP. There are
 *  no message rings between AAPs.
 *  There are two S2S directions, namely AAPtoMAP and MAPtoAAP.
 *  In each direction there are two S2S message rings, for LO and HI priority.
 *
 *  On an AAP, there are only two (low and high priority) AAPtoMAP S2S rings.
 *  On a MAP, for each AAP instance, there are two (low and high priority)
 *  MAPtoAAP[x] S2S rings, In a 4-AP MLO configuration, a max of (2 x (4-1))
 *  S2S rings are needed on a MAP. Hence, to cater to a MAP instance, a total
 *  of 6 S2S rings are instantiated in MLC.
 */
#define MLC_S2S_MAX             (2)     // S2S LO and HI message priority rings
#define MLC_S2S_PEER_MAX        (MLC_UNIT_MAX - 1) // Excluding self
#define MLC_S2S_REGS_MAX        (MLC_S2S_PEER_MAX * MLC_S2S_MAX)

/*
 *  4 H2S status rings per producing AP. Consumer may be MAP or AAP
 *  As each AP has MLC_H2S_MAX number of HW to SW status rings, and any one of
 *  the AAP's H2S status ring may have a consumer on the MAP, a total of
 *  [MLC_UNIT_MAX][MLC_H2S_MAX] mlc_h2s_regs_t are needed. See mlc_regs_t.
 */
#define MLC_H2S_MAX             (4)      // 4 H2S Status rings
#define MLC_H2S_PEER_MAX        (MLC_UNIT_MAX) // Including self
#define MLC_H2S_REGS_MAX        (MLC_H2S_PEER_MAX * MLC_H2S_MAX)

//  Number of 32b registers in a MLC over PCIE Transaction Register Set mailbox
#define MLC_TRS_U32_MAX         (4)     // 16 Byte Message using 4 x 32 bit regs
/*  Per peer AP, there are two mboxes: Request source and Response sink */
#define MLC_TRS_MAX             (2)     // Request TRS and Response TRS pair
#define MLC_MBOX_PEER_MAX       (MLC_UNIT_MAX - 1) // Excluding self
#define MLC_MBOX_MAX            (MLC_MBOX_PEER_MAX * MLC_TRS_MAX)

//  64 bit Host addresses: dma64addr_t as a pair of uint32
#define MLC_DECL_DMA64ADDR(name) \
	union { \
		struct { uint32 name##low;  uint32 name##high; }; \
		struct { uint32 name##lo;   uint32 name##hi; }; \
		struct { uint32 name##_lo;  uint32 name##_hi; }; \
		struct { uint32 name##_l;   uint32 name##_h; }; \
		dma64addr_t name; \
	}

//  AP's MLC AXI Slave Location Registers
typedef volatile struct mlc_ap_addr_regs                // 0x000
{
	MLC_DECL_DMA64ADDR(addr);                           // 0x000 - 0x007
} mlc_ap_addr_regs_t;                                   // 0x008   8B   2Regs

//  MLC IntStatus and IntMask Registers
typedef volatile struct mlc_int_regs                    // 0x000
{
	uint32 intstatus;                                   // 0x000
	uint32 intmask;                                     // 0x004
} mlc_int_regs_t;                                       // 0x008   8B   2Regs

//  MLC PGR Registers used in S2S and H2S
typedef volatile struct mlc_pgr_regs                    // 0x000
{
	uint32 mem_base_l;                                  // 0x000
	uint32 cfg;                                         // 0x004
	uint32 slot_ctrl[MLC_PGR_SLOT_MAX];                 // 0x008 - 0x00f
	uint32 slot_status[MLC_PGR_SLOT_MAX];               // 0x010 - 0x017
} mlc_pgr_regs_t;                                       // 0x018  24B   6Regs

//  MLC HWA-Lite Registers
typedef volatile struct mlc_hwalite_regs		// 0x000
{
	uint32 ld_upd_cfg;	                            // 0x000
	uint32 rxfifo_ld_upd;                               // 0x004
	uint32 txfifo_ld_upd;                               // 0x008
	uint32 aqm_ld_upd;	                            // 0x00C
	uint32 ld_upd_sts;	                            // 0x010
#if MLCCONF_GE(12)
	uint32 ld_fifo_cfg_sts;                             // 0x014
	uint32 mlo_msic_cfg;                                // 0x018
	uint32 PAD[PADSZ(0x1c, 0x1f)];			    // 0x01c - 0x01f
#else
	uint32 PAD[PADSZ(0x14, 0x1f)];			    // 0x01f - 0x014
#endif
} mlc_hwalite_regs_t;					// 0x01f

typedef volatile struct mlc_txqmap_regs			// 0x000
{
	uint32 map_tbl_ctrl;	                            // 0x000
	uint32 map_tbl_wdata;                               // 0x004
	uint32 map_tbl_rdata;                               // 0x008
	uint32 txdma_mlo_cfg;	                            // 0x00C
	uint32 PAD[PADSZ(0x10, 0x1f)];			    // 0x01f - 0x014
} mlc_txqmap_regs_t;					// 0x01f

//  MLC HWA-Lite RxFifo Registers
typedef volatile struct mlc_hwalite_rxfifo		// 0x000
{
	uint32 cfg;					    // 0x000
	uint32 sts;		                            // 0x004
	uint32 fifo0_ctrl;                                  // 0x008
	uint32 fifo2_ctrl;	                            // 0x00C
	uint32 fifo3_ctrl;	                            // 0x010
	uint32 fifo5_ctrl;	                            // 0x014
	uint32 fifo7_ctrl;	                            // 0x018
	uint32 PAD[PADSZ(0x1c, 0x1f)];			    // 0x01c - 0x01f
	uint32 timer_ctrl;				    // 0x020
	uint32 timer_rx2_ctrl;				    // 0x024
	uint32 timer_mlo_ctrl;				    // 0x028
	uint32 timer_aap1_ctrl;				    // 0x02c
	uint32 timer_aap2_ctrl;				    // 0x030
	uint32 fifo1_ctrl;				    // 0x034
	uint32 fifo4_ctrl;                                  // 0x038
	uint32 fifo6_ctrl;                                  // 0x03c
	uint32 fifo8_ctrl;                                  // 0x040
} mlc_hwalite_rxfifo_t;					// 0x044

//  MLC M2M DMA Engine, each a pair of Transmit and Receive DMA Processors
typedef volatile struct mlc_dma_eng_regs                // 0x000
{
	uint32 xmtctrl;                                     // 0x000
	uint32 xmtptr;                                      // 0x004
	MLC_DECL_DMA64ADDR(xmtaddr);                        // 0x008 - 0x00f
	uint32 xmtstatus0;                                  // 0x010
	uint32 xmtstatus1;                                  // 0x014
	uint32 PAD[PADSZ(0x018, 0x01f)];                    // 0x018 - 0x01f
	uint32 rcvctrl;                                     // 0x020
	uint32 rcvptr;                                      // 0x024
	MLC_DECL_DMA64ADDR(rcvaddr);                        // 0x028 - 0x12f
	uint32 rcvstatus0;                                  // 0x030
	uint32 rcvstatus1;                                  // 0x034
	uint32 PAD[PADSZ(0x038, 0x03f)];                    // 0x038 - 0x03f
} mlc_dma_eng_regs_t;                                   // 0x040  64B  16Regs

//  16 Byte MLC over PCIE Message as a 4 x 32 bit Transaction Register Set
typedef volatile struct mlc_trs_regs                    // 0x000
{
	uint32 w[MLC_TRS_U32_MAX];                          // 0x000 - 0x00f
} mlc_trs_regs_t;                                       // 0x010  16B   4Regs

//  Each Mailbox will need to be able to source a Tx and sink a Rx
typedef volatile struct mlc_mbox_regs                   // 0x000
{
	mlc_trs_regs_t tx;                                  // 0x000 - 0x00f
	mlc_trs_regs_t rx;                                  // 0x010 - 0x01f
} mlc_mbox_regs_t;                                      // 0x020  32B   8Regs

/*
 * +--------------------------------------+
 *  MLC_TOP REGISTERS: mlc_top_reg_defs.h
 * +--------------------------------------+
 */
/* mlc top rev0 registers Thu Apr 29 23:00:02 2021 */
/* mlc top rev1 registers Thu May 19 03:29:51 2022 */
/*
 * NOTE: dmawrctrl register offset changes between rev0 and rev1.
 * So this register is skipped in mlc_top_regs_t. This register
 * needs to be accessed through MLC_RD/WR_REG using
 * MLC_TOP_DMAWRCTRL_OFFSET defined in mlc_reg_defs.h
 */
typedef volatile struct mlc_top_regs                    // 0x000
{
	uint32 PAD[PADSZ(0x000, 0x01f)];                    // 0x000 - 0x01f
	mlc_int_regs_t sys;                                 // 0x020 - 0x027
	mlc_int_regs_t ipc;                                 // 0x028 - 0x02f
	uint32 ipc_poll_timeout;                            // 0x030
	uint32 ipc_timer_unit;                              // 0x034
	uint32 PAD[PADSZ(0x038, 0x03f)];                    // 0x038 - 0x03f
	mlc_int_regs_t h2s;                                 // 0x040 - 0x047
	mlc_int_regs_t hwalite;                             // 0x048 - 0x04f
	uint32 PAD[PADSZ(0x050, 0x0bf)];                    // 0x050 - 0x0bf
	mlc_ap_addr_regs_t ap_axis[MLC_AP_AXIS_MAX_REV1];   // 0x0c0 - 0x0d7
	uint32 PAD[PADSZ(0x0d8, 0x0df)];                    // 0x0d8 - 0x0df
	uint32 mlc_macrxudbgbus;                            // 0x0e0
	uint32 mlc_macrxsdbgbus;                            // 0x0e4
	uint32 mlc_mactxudbgbus;                            // 0x0e8
	uint32 mlc_mactxsdbgbus;                            // 0x0ec
	uint32 PAD[PADSZ(0x0f0, 0x0fb)];                    // 0x0f0 - 0x0fb
	uint32 hwaif;					    // 0x0fc
	mlc_hwalite_regs_t hwalite_regs;		    // 0x100 - 0x11f
	mlc_txqmap_regs_t txqmap;			    // 0x120 - 0x13f
	mlc_hwalite_rxfifo_t hwalite_rxfifo;		    // 0x140 - 0x183
#if MLCCONF_GE(12)
	uint32 PAD[PADSZ(0x184, 0x187)];		    // 0x184 - 0x187
	MLC_DECL_DMA64ADDR(hwspc_axis_addr);                // 0x188 - 0x18f
	MLC_DECL_DMA64ADDR(hwspc_mlo_axis_addr);            // 0x190 - 0x197
	uint32 PAD[PADSZ(0x198, 0x1df)];		    // 0x198 - 0x1df
#else
	uint32 PAD[PADSZ(0x184, 0x1df)];		    // 0x184 - 0x1df
#endif
	uint32 clkctlstatus;                                // 0x1e0
	uint32 workaround;                                  // 0x1e4
	uint32 powercontrol;                                // 0x1e8
	uint32 PAD[PADSZ(0x1ec, 0x1ff)];                    // 0x1ec - 0x1ff
} mlc_top_regs_t;                                       // 0x200 512B 128Regs

/*
 * +--------------------------------------------------------------------------+
 *  MLC_DMA REGISTERS: mlc_dma_reg_defs.h Thu Apr 29 22:59:59 2021
 * +--------------------------------------------------------------------------+
 */
typedef volatile struct mlc_dma_regs                    // 0x000
{
	uint32 corecontrol;                                 // 0x000
	uint32 corecapabilities;                            // 0x004
	uint32 intcontrol;                                  // 0x008
	uint32 intstatus;                                   // 0x00c
	uint32 PAD[PADSZ(0x010, 0x01f)];                    // 0x010 - 0x01f
	mlc_int_regs_t ch_int[MLC_DMA_CH_MAX];              // 0x020 - 0x05f
	uint32 ch_intrcvlazy[MLC_DMA_CH_MAX];               // 0x060 - 0x07f
	mlc_dma_eng_regs_t ch_eng[MLC_DMA_CH_MAX];          // 0x080 - 0x27f
	uint32 PAD[PADSZ(0x280, 0x2ff)];                    // 0x280 - 0x2ff

} mlc_dma_regs_t;                                       // 0x300 768B 192Regs

/*
 * +--------------------------------------------------------------------------+
 *  MLC_S2S REGISTERS: mlc_s2s_reg_defs.h Thu Apr 29 22:59:51 2021
 * +--------------------------------------------------------------------------+
 */
typedef volatile struct mlc_s2s_regs                    // 0x000
{
	uint32 cfg;                                         // 0x000
	uint32 ctl;                                         // 0x004
	uint32 sts;                                         // 0x008
	uint32 debug;                                       // 0x00c
	MLC_DECL_DMA64ADDR(sa_base);                        // 0x010 - 0x017
	uint32 size;                                        // 0x018
	uint32 cons_wridx;                                  // 0x01c
	uint32 cons_rdidx;                                  // 0x020
	uint32 dma_template;                                // 0x024
	mlc_pgr_regs_t pgr;                                 // 0x028 - 0x03f
	MLC_DECL_DMA64ADDR(peer_prod_rdidx);                // 0x040 - 0x047
	uint32 PAD[PADSZ(0x048, 0x04f)];                    // 0x048 - 0x04f
	uint32 prod_cfg;                                    // 0x050
	uint32 prod_status;                                 // 0x054
	uint32 prod_wridx;                                  // 0x058
	uint32 prod_rdidx;                                  // 0x05c
	MLC_DECL_DMA64ADDR(peer_cons_wridx);                // 0x060 - 0x067
	uint32 PAD[PADSZ(0x068, 0x07f)];                    // 0x068 - 0x07f

} mlc_s2s_regs_t;                                       // 0x080 128B  32Regs

/*
 * +--------------------------------------------------------------------------+
 *  MLC_H2S REGISTERS: mlc_status_reg_defs.h Thu Apr 29 22:59:49 2021
 * +--------------------------------------------------------------------------+
 */
typedef volatile struct mlc_h2s_regs                    // 0x000
{
	uint32 cfg;                                         // 0x000
	uint32 ctl;                                         // 0x004
	uint32 sts;                                         // 0x008
	uint32 debug;                                       // 0x00c
	MLC_DECL_DMA64ADDR(da_base);                        // 0x010 - 0x017
	uint32 size;                                        // 0x018
	uint32 wridx;                                       // 0x01c
	uint32 rdidx;                                       // 0x020
	uint32 dma_template;                                // 0x024
	MLC_DECL_DMA64ADDR(sa_base);                        // 0x028 - 0x02f
	MLC_DECL_DMA64ADDR(peer_reg_rdidx);                 // 0x030 - 0x037
	MLC_DECL_DMA64ADDR(peer_reg_wridx);                 // 0x038 - 0x03f
	mlc_pgr_regs_t pgr;                                 // 0x040 - 0x057
	uint32 PAD[PADSZ(0x058, 0x06f)];                    // 0x058 - 0x06f

} mlc_h2s_regs_t;                                       // 0x070 112B  28Regs

/*
 * +--------------------------------------------------------------------------+
 *  MLC_MBOX_IPC REGISTERS: mlc_mbox_ipc_reg_defs.h Thu Apr 29 22:59:56 2021
 * +--------------------------------------------------------------------------+
 */
typedef volatile struct mlc_ipc_regs                    // 0xf00
{
	uint32 trs_ctrl[MLC_UNIT_MAX - 1];                  // 0xf00 - 0xf0b
	uint32 status;                                      // 0xf0c
	uint32 oe_wdog_control;                             // 0xf10
	uint32 oe_wdog_count;                               // 0xf14
	uint32 oe_wdog_lwm;                                 // 0xf18
	uint32 oe_wdog_timer;                               // 0xf1c
	mlc_ap_addr_regs_t ap_oobp[MLC_UNIT_MAX];           // 0xf20 - 0xf3f
	mlc_mbox_regs_t mbox[MLC_MBOX_MAX];                 // 0xf40 - 0xffc
} mlc_ipc_regs_t;                                       // 0x100 256B  64Regs

/*
 * +--------------------------------------------------------------------------+
 *  MLC CORE REGISTER LAYOUT
 * +--------------------------------------------------------------------------+
 */
typedef volatile struct mlc_regs                        // 0x000
{
	mlc_top_regs_t  top;                                // 0x000 - 0x1ff
	mlc_dma_regs_t  dma;                                // 0x200 - 0x4ff
	mlc_s2s_regs_t  s2s[MLC_S2S_PEER_MAX][MLC_S2S_MAX]; // 0x500 - 0x7ff
	mlc_h2s_regs_t  h2s[MLC_H2S_PEER_MAX][MLC_H2S_MAX]; // 0x800 - 0xeff
	mlc_ipc_regs_t  ipc;                                // 0xf00 - 0xfff

} mlc_regs_t;                                           // 0x1000 4096B 1024Regs

#endif /* __mlc_regs_h_included__ */
