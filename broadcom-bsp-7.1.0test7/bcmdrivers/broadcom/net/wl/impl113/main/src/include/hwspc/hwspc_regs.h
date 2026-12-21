/**
 * ----------------------------------------------------------------------------
 *
 *  HWSPC Core Register Definitions
 *  Assembled from HWSPC top, common and various block's reg_defs.h files
 *
 *  These definitions must be compatible with all HWSPC revisions. When a new
 *  chipset's HWSPC revision is added, include the RegDB generated signature.
 *
 *
 *  Family     Revision     Chips
 *  --------   --------     ----------------------------
 *  HWSPC4.0   138          6721A0
 *  HWSPC4.0   139          6775A0
 *
 * ----------------------------------------------------------------------------
 *
 *  Copyright 2026 Broadcom
 *
 *  This program is the proprietary software of Broadcom and/or
 *  its licensors, and may only be used, duplicated, modified or distributed
 *  pursuant to the terms and conditions of a separate, written license
 *  agreement executed between you and Broadcom (an "Authorized License").
 *  Except as set forth in an Authorized License, Broadcom grants no license
 *  (express or implied), right to use, or waiver of any kind with respect to
 *  the Software, and Broadcom expressly reserves all rights in and to the
 *  Software and all intellectual property rights therein.  IF YOU HAVE NO
 *  AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 *  WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 *  THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *  constitutes the valuable trade secrets of Broadcom, and you shall use
 *  all reasonable efforts to protect the confidentiality thereof, and to
 *  use this information only in connection with your use of Broadcom
 *  integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 *  "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 *  REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 *  OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 *  DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 *  NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 *  ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 *  CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 *  OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 *  BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 *  SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 *  IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *  IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 *  ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 *  OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 *  NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 *  <<Broadcom-WL-IPTag/Proprietary:>>
 *
 *  $Id: hwspc_regs.h 2025-04-10 fg925534 $
 *
 *  vim: set ts=4 noet sw=4 tw=80:
 *  -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * ----------------------------------------------------------------------------
 */

#ifndef _HWSPC_REGS_H
#define _HWSPC_REGS_H

#include <typedefs.h>
#include <bcmdefs.h>
#include <hwspc_reg_defs.h> // regdb.pl generated SHIFT and MASK macros

#define HWSPC_REGS_NULL                 ((hwspc_regs_t *)NULL)
#define HWSPC_AUDIT_REGS(regs)          HWSPC_ASSERT((regs) != HWSPC_REGS_NULL)

#define HWSPC_VAXI_MEM_NULL             ((hwspc_mem_addr_t )NULL)

// HW default capacity
#define HWSPC_RX_CORES_MAX_HW 4 // Core 0: non-MLO, Core 1: MLO MAP, Core 2~3: MLO AAP
// SW default capacity
#define HWSPC_RX_CORES_MAX 4 // Core 0: non-MLO, Core 1: MLO MAP, Core 2~3: MLO AAP

// 64 bit Host addresses: dma_addr64_t as a pair of uint32 [lo, hi]
#define HWSPC_DECL_DMA_ADDR64(_NAME_) \
	union { \
		struct { uint32 _NAME_##_l; uint32 _NAME_##_h; }; \
		struct { uint32 _NAME_##lo; uint32 _NAME_##hi; }; \
		struct { uint32 _NAME_##_lo; uint32 _NAME_##_hi; }; \
		struct { uint32 _NAME_##_lo32; uint32 _NAME_##_hi32; }; \
		struct { uint32 _NAME_##low; uint32 _NAME_##high; }; \
		dma_addr64_t _NAME_; \
	}

// SPC registers layout for ring
typedef volatile struct hwspc_spc_ring_regs {
	HWSPC_DECL_DMA_ADDR64(addr);                        // 0x000 - 0x007
	uint32      elem_size;                              // 0x008
	uint32      elem_max;                               // 0x00c
	uint32      rd_idx;                                 // 0x010
	uint32      wr_idx;                                 // 0x014
	uint32      debug;                                  // 0x018
} hwspc_spc_ring_regs_t;                                // 0x01B 28B

/**
 * ----------------------------------------------------------------------------
 *  SECTION HWSPC_TOP REGISTERS: hwspc_top_reg_defs.h [0x0000 - 0x01ff]
 * ----------------------------------------------------------------------------
 */
typedef volatile struct hwspc_top_regs {                // 0x000
	HWSPC_DECL_DMA_ADDR64(ap0_axis_addr);               // 0x000 - 0x007
	HWSPC_DECL_DMA_ADDR64(ap1_axis_addr);               // 0x008 - 0x00b
	HWSPC_DECL_DMA_ADDR64(ap2_axis_addr);               // 0x010 - 0x017
	uint32 PAD[2];                                      // 0x018 - 0x01f
	uint32 macrxudbgbus;                                // 0x020
	uint32 macrxsdbgbus;                                // 0x024
	uint32 mactxudbgbus;                                // 0x028
	uint32 mactxsdbgbus;                                // 0x02c
	uint32 macif;                                       // 0x030
	uint32 PAD[52];                                     // 0x034 - 0x103
	uint32 debug_fifobase;                              // 0x104
	HWSPC_DECL_DMA_ADDR64(debug_fifodata);              // 0x108 - 0x10f
	uint32 dmawrctrl;                                   // 0x110
	uint32 dmardctrl;                                   // 0x114
	uint32 PAD[50];                                     // 0x118 - 0x1df
	uint32 clkctlstatus;                                // 0x1e0
	uint32 workaround;                                  // 0x1e4
	uint32 PAD[3];                                      // 0x1e8 - 0x1f3
	uint32 addr_msb_ctrl;                               // 0x1f4
	uint32 PAD[2];                                      // 0x1f8 - 0x1ff
} hwspc_top_regs_t;                                     // 0x200 512B 128Regs

/**
 * ----------------------------------------------------------------------------
 *  SECTION HWSPC_COMMON REGISTERS: hwspc_common_reg_defs.h [0x0200 - 0x03ff]
 * ----------------------------------------------------------------------------
 */
typedef volatile struct hwspc_common_regs {             // 0x000
	uint32 rxpost_wridx_r0;                             // 0x000
	uint32 rxpost_wridx_r1;                             // 0x004
	uint32 r2mlc_fifo1idx_log;                          // 0x008
	uint32 r2mlc_fifo1idx_cnt;                          // 0x00c
	uint32 PAD[2];                                      // 0x010 - 0x017
	uint32 rch_dma_dbg;                                 // 0x018
	uint32 rch_config;                                  // 0x01c
	uint32 PAD[5];                                      // 0x020 - 0x033
	uint32 rch_dma_ctrl;                                // 0x034
	uint32 rch_dbg_code10;                              // 0x038
	uint32 r2mlc1_status;                               // 0x03c
	uint32 PAD[16];                                     // 0x040 - 0x07f
	uint32 intstatus;                                   // 0x080
	uint32 intmask;                                     // 0x084
	uint32 rch_dbg_code32;                              // 0x088
	uint32 rch_dma_ctrl1;                               // 0x08c
	uint32 PAD[4];                                      // 0x090 - 0x09f
	uint32 intr_control;                                // 0x0a0
	uint32 intr_status;                                 // 0x0a4
	uint32 cplr0intrval;                                // 0x0a8
	uint32 cplr1intrval;                                // 0x0ac
	HWSPC_DECL_DMA_ADDR64(cplr0intraddr);               // 0x0b0 - 0x0b7
	HWSPC_DECL_DMA_ADDR64(cplr1intraddr);               // 0x0b8 - 0x0bf
	uint32 rxintrval;				    // 0x0c0
	uint32 PAD[1];					    // 0x0c4
	HWSPC_DECL_DMA_ADDR64(rxintraddr);		    // 0x0c8 - 0x0cf
	uint32 module_clk_enable;                           // 0x0d0
	uint32 module_clkgating_enable;                     // 0x0d4
	uint32 module_reset;                                // 0x0d8
	uint32 module_clkavail;                             // 0x0dc
	uint32 module_clkext;                               // 0x0e0
	uint32 module_enable;                               // 0x0e4
	uint32 module_idle;                                 // 0x0e8
	uint32 PAD[5];                                      // 0x0ec - 0x0ff
	uint32 gpiomuxcfg;                                  // 0x100
	uint32 gpioout;                                     // 0x104
	uint32 gpiooe;                                      // 0x108
	uint32 PAD;                                         // 0x10c - 0x10f
	uint32 dma_dbg_msg_addr;                            // 0x110
	uint32 dma_dbg_msg_data;                            // 0x114
	uint32 dma_dbg_ctrl;                                // 0x118
	uint32 PAD[2];                                      // 0x11c - 0x123
	uint32 r2mlc_fifoidx_cnt;                           // 0x124
	uint32 r2mlc_framereq_cnt;                          // 0x128
	uint32 mlc_ctrl;                                    // 0x12c
	uint32 hwcap;                                       // 0x130
	uint32 PAD[1];                                      // 0x134 - 0x137
	uint32 pciepc_pkt_high32_pa;                        // 0x138
	uint32 PAD[5];                                      // 0x13c - 0x14f
	uint32 r2mlc0_status;                               // 0x150
	uint32 PAD[7];                                      // 0x154 - 0x16f
	HWSPC_DECL_DMA_ADDR64(acpe_addr);                   // 0x170 - 0x177
	uint32 acpe_cmd;                                    // 0x178
	uint32 PAD[1];                                      // 0x17c
	uint32 dmatx0ctrl;                                  // 0x180
	uint32 dmatx1ctrl;                                  // 0x184
	uint32 dmarx0ctrl;                                  // 0x188
	uint32 dmarx1ctrl;                                  // 0x18c
	uint32 dmatx2ctrl;                                  // 0x190
	uint32 dmarx2ctrl;                                  // 0x194
	uint32 dmatx3ctrl;                                  // 0x198
	uint32 dmarx3ctrl;                                  // 0x19c
	uint32 dmatx4ctrl;                                  // 0x1a0
	uint32 dmarx4ctrl;                                  // 0x1a4
	uint32 dmatx5ctrl;                                  // 0x1a8
	uint32 dmarx5ctrl;                                  // 0x1ac
	uint32 dmatx6ctrl;                                  // 0x1b0
	uint32 dmarx6ctrl;                                  // 0x1b4
	uint32 dmatx7ctrl;                                  // 0x1b8
	uint32 dmarx7ctrl;                                  // 0x1bc
	uint32 dmatx8ctrl;                                  // 0x1c0
	uint32 dmarx8ctrl;                                  // 0x1c4
	uint32 dmatx9ctrl;                                  // 0x1c8
	uint32 dmarx9ctrl;                                  // 0x1cc
	uint32 dmatx10ctrl;                                 // 0x1d0
	uint32 dmarx10ctrl;                                 // 0x1d4
	uint32 dmatx11ctrl;                                 // 0x1d8
	uint32 dmarx11ctrl;                                 // 0x1dc
	uint32 dmarx12ctrl;                                 // 0x1e0
	uint32 dmatxsel;                                    // 0x1e4
	uint32 dmarxsel;                                    // 0x1e8
	uint32 dmaarbcfg;                                   // 0x1ec
	uint32 recycle_ctrl;                                // 0x1f0
	uint32 PAD[3];                                      // 0x1f4 - 0x1ff
} hwspc_common_regs_t;                                  // 0x200 512B 128Regs

/**
 * ----------------------------------------------------------------------------
 *  SECTION HWSPC_TX REGISTERS: hwspc_txpost_reg_defs.h [0x0440 - 0x05ff]
 * ----------------------------------------------------------------------------
 */
typedef volatile struct hwspc_txpost_regs {                 // 0x000
	uint32 txpost_config;                               // 0x000
	uint32 txpost_wi_ctrl;                              // 0x004
	uint32 txpost_status_reg1;                          // 0x008
	uint32 txpost_status_reg2;                          // 0x00c
	uint32 assist_etype_match1;                         // 0x010
	uint32 assist_etype_match2;                         // 0x014
	uint32 pyld_min_len_reg;                            // 0x018
	uint32 dma_desc_template;                           // 0x01c
	uint32 txpost_config2;				    // 0x020
	uint32 PAD[103];                                    // 0x024 - 0x1bf
} hwspc_txpost_regs_t;                                  // 0x1c0 448B 112Regs

/**
 * ----------------------------------------------------------------------------
 *  SECTION HWSPC_TXDMA REGISTERS: hwspc_txdma_reg_defs.h [0x0600 - 0x06ff]
 * ----------------------------------------------------------------------------
 */
typedef volatile struct hwspc_txdma_regs {              // 0x000
	uint32 txdma_cfg1;                                  // 0x000
	uint32 txdma_cfg2;                                  // 0x004
	uint32 txdma_cfg3;                                  // 0x008
	uint32 dma_desc_template_txdma;                     // 0x00c
	uint32 txdma_sts1;                                  // 0x010
	uint32 txdma_sts2;                                  // 0x014
	uint32 txdma_sts3;                                  // 0x018
	uint32 PAD[1];                                      // 0x01c - 0x01f
	uint32 txq_map_tbl_ctrl;                            // 0x020
	uint32 txq_map_tbl_wdata;                           // 0x024
	uint32 txq_map_tbl_rdata;                           // 0x028
	uint32 txdma_mlo_cfg;                               // 0x02c
	uint32 txq_ld_fifo_dbg;                             // 0x030
	uint32 PAD[3];                                      // 0x034 - 0x03f
	uint32 fifo_index;                                  // 0x040
	HWSPC_DECL_DMA_ADDR64(fifo_base_addr);              // 0x044 - 0x04b
	uint32 fifo_wr_index;                               // 0x04c
	uint32 fifo_rd_index;                               // 0x050
	uint32 fifo_depth;                                  // 0x054
	uint32 fifo_attrib;                                 // 0x058
	uint32 PAD[1];                                      // 0x05c - 0x05f
	HWSPC_DECL_DMA_ADDR64(aqm_base_addr);               // 0x060 - 0x067
	uint32 aqm_wr_index;                                // 0x068
	uint32 aqm_rd_index;                                // 0x06c
	uint32 aqm_depth;                                   // 0x070
	uint32 aqm_attrib;                                  // 0x074
	uint32 PAD[34];                                     // 0x078 - 0x0ff
} hwspc_txdma_regs_t;                                   // 0x100 256B  64Regs

/**
 * ----------------------------------------------------------------------------
 *  SECTION HWSPC_RX REGISTERS: hwspc_rx_reg_defs.h
 *
 *  Note: Only RxCore0(NonMLO) includes RXPRING(*) and FREEIDXRING(**)
 *        4 instances of RxCores and their
 *
 *        RX      [0x0840 - 0x0a1f]
 *        RX MAP  [0x0a20 - 0x0bff]
 *        RX AAP1 [0x1820 - 0x19ff]
 *        RX AAP2 [0x1a20 - 0x1bff]
 *
 * ----------------------------------------------------------------------------
 */
typedef volatile struct hwspc_rx_regs {                 // 0x000
	HWSPC_DECL_DMA_ADDR64(rxpsrc_ring_addr);            // 0x000 - 0x007    *
	uint32 rxpsrc_ring_wrindex;                         // 0x008            *
	uint32 rxpsrc_ring_rdindex;                         // 0x00c            *
	uint32 rxpsrc_ring_cfg;                             // 0x010            *
	uint32 rxpsrc_intraggr_seqnum_cfg;                  // 0x014            *
	uint32 rxpsrc_seqnum_cfg;                           // 0x018            *
	uint32 rxpsrc_seqnum_status;                        // 0x01c            *
	HWSPC_DECL_DMA_ADDR64(rxpsrc_rdindexupd_addr);      // 0x020 - 0x027    *
	uint32 rxpsrc_status;                               // 0x028            *
	uint32 rxpsrc_ring_opt;                             // 0x02c
	HWSPC_DECL_DMA_ADDR64(rxpdest_ring_addr);           // 0x030 - 0x037    *
	uint32 rxpdest_ring_wrindex;                        // 0x038            *
	uint32 rxpdest_ring_rdindex;                        // 0x03c            *
	uint32 rxpdest_ring_cfg;                            // 0x040            *
	uint32 rxpdest_intraggr_seqnum_cfg;                 // 0x044            *
	uint32 wkbuf_cfg;                                   // 0x048
	uint32 mac_counter_rpt;                             // 0x04c
	uint32 debug_in_cnt;                                // 0x050
	uint32 debug_in_time;                               // 0x054
	uint32 rxpdest_status;                              // 0x058            *
	uint32 wkbuf_status;                                // 0x05c
	HWSPC_DECL_DMA_ADDR64(d0dest_ring_addr);            // 0x060 - 0x067
	uint32 d0dest_ring_wrindex;                         // 0x068
	uint32 d0dest_ring_rdindex;                         // 0x06c
	uint32 d0dest_ring_cfg;                             // 0x070
	uint32 d0dest_intraggr_seqnum_cfg;                  // 0x074
	uint32 d0dest_ring_r2m;                             // 0x078
	uint32 in_resp_cfg;                                 // 0x07c
	uint32 in_pre_err1;                                 // 0x080
	uint32 in_pre_err_fix;                              // 0x084
	uint32 d0dest_status;                               // 0x088
	uint32 in_pre_err;                                  // 0x08c
	HWSPC_DECL_DMA_ADDR64(d1dest_ring_addr);            // 0x090 - 0x097
	uint32 d1dest_ring_wrindex;                         // 0x098
	uint32 d1dest_ring_rdindex;                         // 0x09c
	uint32 d1dest_ring_cfg;                             // 0x0a0
	uint32 d1dest_intraggr_seqnum_cfg;                  // 0x0a4
	uint32 d11bread_status;                             // 0x0a8
	uint32 d11bread_ring_rdindex;                       // 0x0ac
	uint32 d11bread_localfifo_cfg_status;               // 0x0b0
	uint32 PAD[1];                                      // 0x0b4 - 0x0b7
	uint32 d1dest_status;                               // 0x0b8
	uint32 d11breadmgr_tfrstatus;                       // 0x0bc
	HWSPC_DECL_DMA_ADDR64(d11bdest_ring_addr);          // 0x0c0 - 0x0c7
	uint32 d11bdest_ring_wrindex;                       // 0x0c8
	uint32 d11bdest_ring_rdindex;                       // 0x0cc
	uint32 d11bdest_ring_cfg;                           // 0x0d0
	uint32 d11bdest_intraggr_seqnum_cfg;                // 0x0d4
	uint32 d11bdest_threshold_l1l0;                     // 0x0d8
	uint32 d11bdest_threshold_l2;                       // 0x0dc
	uint32 d11bdest_ring_wrindex_dir;                   // 0x0e0
	uint32 spc_in_status;                               // 0x0e4
	uint32 recycle_status;                              // 0x0e8
	uint32 recycle_cfg;                                 // 0x0ec
	uint32 PAD[4];                                      // 0x0f0 - 0x0ff
	uint32 debug_d11bdest_seqcnt;                       // 0x100
	uint32 debug_wkbuf_err;                             // 0x104
	uint32 debug_d11bdest_err;                          // 0x108
	uint32 debug_d11bdest_seq;                          // 0x10c
	uint32 debug_tail_err;                              // 0x110
	uint32 debug_link_err;                              // 0x114
	uint32 in_cfg;                                      // 0x118
	uint32 in_sub;                                      // 0x11c
	uint32 rxpmgr_cfg;                                  // 0x120            *
	uint32 alloc_rph_cfg;                               // 0x124            *
	uint32 pa2va_ctrl;                                  // 0x128
	uint32 mac_counter_mpdu;                            // 0x12c
	uint32 in_th;                                       // 0x130
	uint32 rxpmgr_tfrstatus;                            // 0x134            *
	uint32 d0mgr_tfrstatus;                             // 0x138
	uint32 d1mgr_tfrstatus;                             // 0x13c
	uint32 d11bmgr_tfrstatus;                           // 0x140
	uint32 in_flow;                                     // 0x144
	uint32 rxp_localfifo_cfg_status;                    // 0x148            *
	uint32 mac_counter_r2m;                             // 0x14c
	uint32 d0_localfifo_cfg_status;                     // 0x150
	uint32 d1_localfifo_cfg_status;                     // 0x154
	uint32 d11b_localfifo_cfg_status;                   // 0x158
	uint32 out_free_status;                             // 0x15c            *
	uint32 mac_counter_ctrl;                            // 0x160
	uint32 mac_counter_status;                          // 0x164
	uint32 fw_alert_cfg;                                // 0x168
	uint32 fw_rxcompensate;                             // 0x16c
	uint32 rxfill_ctrl0;                                // 0x170
	uint32 rxfill_ctrl1;                                // 0x174
	HWSPC_DECL_DMA_ADDR64(rxfill_compress);             // 0x178 - 0x17f
	HWSPC_DECL_DMA_ADDR64(rxfill_desc0_templ);          // 0x180 - 0x187
	HWSPC_DECL_DMA_ADDR64(rxfill_desc1_templ);          // 0x188 - 0x18f
	uint32 rxfill_status0;                              // 0x190
	uint32 rph_reserve_cfg;                             // 0x194
	uint32 in_pre_dbg;                                  // 0x198
	uint32 rph_reserve_req;                             // 0x19c
	uint32 rph_reserve_resp;                            // 0x1a0
	uint32 debug_intstatus;                             // 0x1a4
	uint32 debug_errorstatus;                           // 0x1a8
	uint32 debug_status;                                // 0x1ac
	uint32 debug_errorslog;                             // 0x1b0
	uint32 in_pre_cfg;                                  // 0x1b4
	uint32 mac_counter_ctrl1;                           // 0x1b8
	uint32 mac_counter_status1;                         // 0x1bc
	uint32 in_ext_cfg;                                  // 0x1c0
	uint32 in_sub_status;                               // 0x1c4
	uint32 in_pre_status;                               // 0x1c8
	uint32 in_alloc_status;                             // 0x1cc
	uint32 r2m_fifoidx_cnt;                             // 0x1d0
	uint32 r2m_framereq_cnt;                            // 0x1d4
	uint32 recycle_status1;                             // 0x1d8
	uint32 mac2rx_err_mpdu;                             // 0x1dc
} hwspc_rx_regs_t;                                      // 0x1e0 480B 120Regs

/**
 * ----------------------------------------------------------------------------
 *  SECTION HWSPC_CPL REGISTERS: hwspc_cpl_reg_defs.h  [0x0c00 - 0x0dff]
 * ----------------------------------------------------------------------------
 */
typedef volatile struct hwspc_cpl_regs {                // 0x000
	uint32 cpl_cfg;                                     // 0x000
	uint32 dma_desc_template_cpl;                       // 0x004
	uint32 ce_sts;                                      // 0x008
	uint32 PAD[1];                                      // 0x00c
	HWSPC_DECL_DMA_ADDR64(cpl_ring0_base);              // 0x010 - 0x017
	uint32 cpl_ring0_depth;                             // 0x018
	uint32 cpl_ring0_wridx;                             // 0x01c
	HWSPC_DECL_DMA_ADDR64(cpl_ring1_base);              // 0x020 - 0x027
	uint32 cpl_ring1_depth;                             // 0x028
	uint32 cpl_ring1_wridx;                             // 0x02c
	HWSPC_DECL_DMA_ADDR64(host_wridx_addr);             // 0x030 - 0x037
	uint32 PAD[114];                                    // 0x038 - 0x1ff
} hwspc_cpl_regs_t;                                     // 0x200 512B 128Regs

/**
 * ----------------------------------------------------------------------------
 *  SECTION HWSPC_DMA REGISTERS: hwspc_dma_reg_defs.h  [0x0e00 - 0x0fff]
 * ----------------------------------------------------------------------------
 */
typedef volatile struct hwspc_dma_regs {                // 0x000
	uint32 PAD[128];                                    // 0x000 - 0x1ff
} hwspc_dma_regs_t;                                     // 0x200 512B 128Regs

/**
 * ----------------------------------------------------------------------------
 *  Section: HWSPC_SPC REGISTERS: hwspc_spc_reg_defs.h [0x1000 - 0x13ff]
 * ----------------------------------------------------------------------------
 */
typedef volatile struct hwspc_spc_regs {                // 0x000
	uint32 wkb_control;                                 // 0x000
	uint32 in_control;                                  // 0x004
	uint32 out_control;                                 // 0x008
	uint32 assist;                                      // 0x00c
	uint32 db_wkb;                                      // 0x010
	uint32 db_tlm;                                      // 0x014
	uint32 db_hdrm;                                     // 0x018
	uint32 db_pyld;                                     // 0x01c
	uint32 wkb_ctrlsw;                                  // 0x020
	uint32 wkb_ctrlhw;                                  // 0x024
	uint32 wkb_fragmem;                                 // 0x028
	uint32 wkb_fragcnt;                                 // 0x02c
	uint32 wkb_extnsw;                                  // 0x030
	uint32 wkb_extnwl;                                  // 0x034
	uint32 wkb_extnusr;                                 // 0x038
	uint32 wkb_extnlnx;                                 // 0x03c
	uint32 wkb_fragids;                                 // 0x040
	uint32 wkb_pktctx;                                  // 0x044
	uint32 PAD[2];                                      // 0x048 - 0x04f
	HWSPC_DECL_DMA_ADDR64(pa64);                        // 0x050 - 0x057
	HWSPC_DECL_DMA_ADDR64(va64);                        // 0x058 - 0x05f
	uint32 hwspc_win_size;                              // 0x060
	uint32 dma_desc_template_spc;                       // 0x064
	uint32 PAD[6];                                      // 0x068 - 0x07f
	hwspc_spc_ring_regs_t in_rqst;                      // 0x080 - 0x09b
	uint32 in_rqst_cfg;                                 // 0x09c
	hwspc_spc_ring_regs_t in_resp;                      // 0x0a0 - 0x0bb
	uint32 in_dispatch_debug;                           // 0x0bc
	hwspc_spc_ring_regs_t out_rqst;                     // 0x0c0 - 0x0db
	uint32 out_rqst_cfg;                                // 0x0dc
	hwspc_spc_ring_regs_t out_resp;                     // 0x0e0 - 0x0fb
	uint32 PAD[1];					    // 0x0fc
	uint32 in_rqst_cnt;                                 // 0x100
	uint32 in_resp_cnt;                                 // 0x104
	uint32 in_wkb_cnt;                                  // 0x108
	uint32 in_fte_cnt;                                  // 0x10c
	uint32 in_frag_cnt;                                 // 0x110
	uint32 in_pd_cnt;                                   // 0x114
	uint32 int_cnt;                                     // 0x118
	uint32 PAD[1];                                      // 0x11c - 0x11f
	uint32 out_rqst_cnt;                                // 0x120
	uint32 out_resp_cnt;                                // 0x124
	uint32 out_wkb_cnt;                                 // 0x128
	uint32 out_fte_cnt;                                 // 0x12c
	uint32 out_frag_cnt;                                // 0x130
	uint32 out_pd_cnt;                                  // 0x134
	uint32 PAD[2];                                      // 0x138 - 0x13f
	uint32 err_cnt;                                     // 0x140
	uint32 err_type;                                    // 0x144
	HWSPC_DECL_DMA_ADDR64(err_wkb);                     // 0x148 - 0x14f
	uint32 PAD[172];                                    // 0x150 - 0x3ff
} hwspc_spc_regs_t;                                     // 0x400 1024B 256Regs

/**
 * ----------------------------------------------------------------------------
 *  SECTION HWSPC REGISTERS MAP : Layout is independent of revision.
 * ----------------------------------------------------------------------------
 */
typedef volatile struct hwspc_regs {                    // 0x0000
	// Common to TX and RX
	hwspc_top_regs_t        top;                        // 0x0000 - 0x01ff
	hwspc_common_regs_t     common;                     // 0x0200 - 0x03ff

	//  TX Block : no bm, no tx_status in HWSPC
	uint32                  PAD[16];                    // 0x0400 - 0x043f -bm
	hwspc_txpost_regs_t     txpost;                     // 0x0440 - 0x05ff
	hwspc_txdma_regs_t      txdma;                      // 0x0600 - 0x06ff
	uint32                  PAD[64];                    // 0x0700 - 0x07ff -txs

	// RX Blocks : no bm, in HWSPC
	uint32                  PAD[16];                    // 0x0800 - 0x083f -bm
	hwspc_rx_regs_t         rx;                         // 0x0840 - 0x0a1f

	// MLO RX Block : MAP
	hwspc_rx_regs_t         rx_map;                     // 0x0a20 - 0x0bff

	// Completion Blocks
	hwspc_cpl_regs_t        cpl;                        // 0x0c00 - 0x0dff

	// DMA Blocks
	hwspc_dma_regs_t        dma;                        // 0x0e00 - 0x0fff

	// ------------ 4KB boundary ------------

	// CPU to HWSPC IPC
	hwspc_spc_regs_t        spc;                        // 0x1000 - 0x13ff
	uint32                  PAD[256];                   // 0x1400 - 0x17ff

	// MLO RX Blocks : AAPs
	uint32                  PAD[8];                     // 0x1800 - 0x181f
	hwspc_rx_regs_t         rx_aap1;                    // 0x1820 - 0x19ff

	uint32                  PAD[8];                     // 0x1a00 - 0x1a1f
	hwspc_rx_regs_t         rx_aap2;                    // 0x1a20 - 0x1bff

	uint32 PAD[256];                                    // 0x1c00 - 0x1fff

	// ------------ 4KB boundary ------------

} hwspc_regs_t;

#endif /* _HWSPC_REGS_H */
