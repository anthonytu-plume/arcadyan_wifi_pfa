/*
 * HWA-2.x definitions. No support for HWA-1.0.
 *
 * HWA AXI memory resident structures extracted from DV UVM scripts.
 * Extensive use of anonymous structure/union.
 * Layouts defined to allow BitField(BF), shift/mask and C-Datatype(CD) access.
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
 * $Id: hwa_defs.h 880313 2026-10-09 10:28:24Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 */

#ifndef _HWA_DEFS_H
#define _HWA_DEFS_H

#include <typedefs.h>
#include <bcmdefs.h>
#include <siutils.h>

/*
 * -----------------------------------------------------------------------------
 * Section: HWA Miscellaneous compile primitives and defines
 * -----------------------------------------------------------------------------
 */

#ifdef BCMHWADBG
#define HWA_DEBUG_BUILD             3           // Debug/Verbosity level
#else
#define HWA_DEBUG_BUILD             1           // Debug/Verbosity level
#endif

#ifdef BCMHWA
#define HWA_STATS_BUILD                         // Enable HWA statistics

// HWA MAC facing interfaces in Host DDR or SysMem
#define HWA_MACIF_NOTPCIE           (HWA_MACIF_SYSMEM)

#define HWA_NO_LUT                              // No Lkup Table support just use flowid in frc.

#if defined(BCMMLO)
#if !defined(BCMMLC)
#error "MLO needs MLC to be defined"
#endif
#ifdef WL_MLO
#define HWA_MLO_BUILD
#endif
#endif /* BCMMLO */
#if defined(PAIRRXLFRAG)
#define HWA_PRX_BUILD
#if defined(MPDURXLFRAG)
#define HWA_MRX_BUILD
#endif /* MPDURXLFRAG */
#endif /* PAIRRXLFRAG */
#if !defined(WLSPP)
#error "HWA needs SPP to be defined"
#endif

/* Check if we need BCM_DHDHDR support for HWA. */
#if !defined(BCM_DHDHDR) && !defined(BCM_TX_MAC_LLC_OFFLOAD)
#error "HWA need BCM_DHDHDR or BCM_TX_MAC_LLC_OFFLOAD support in dongle mode"
#endif	/* !BCM_DHDHDR && !BCM_TX_MAC_LLC_OFFLOAD */
#endif /* BCMHWA */

// SW defined IDs, no significance to HW. Used in per block/ring reporting
#define HWA_RING_S2H                (1)
#define HWA_RING_H2S                (2)
#define HWA_RING_H2H                (3)

#define HWA_RXPOST_ID               (1)
#define HWA_RXFILL_ID               (2)
#define HWA_RXDATA_ID               (3)
#define HWA_RXCPLE_ID               (4)
#define HWA_TXPOST_ID               (5)
#define HWA_TXFIFO_ID               (6)
#define HWA_TXSTAT_ID               (7)
#define HWA_TXCPLE_ID               (8)
#define HWA_PKTPGR_ID               (9)

#define HWA_NONE
#define HWA_NOOP                    do { /* noop */ } while (0)
#define HWA_FAILURE                 (-1)
#define HWA_SUCCESS                 (0)
#define HWA_INVALID                 (~0)

// HWA blocks are always Little Endian
#define HWA_DRIVER_MODE_LE

#if defined(HWA_DRIVER_MODE_BE)
#define HWA_BE_EXPR(expr)           expr
#define HWA_LE_EXPR(expr)           HWA_NONE
#elif defined(HWA_DRIVER_MODE_LE)
#define HWA_BE_EXPR(expr)           HWA_NONE
#define HWA_LE_EXPR(expr)           expr
#else /* !(HWA_DRIVER_MODE_BE || HWA_DRIVER_MODE_LE) */
#error "Compile: setup endianess for platform!"
#endif /* !(HWA_DRIVER_MODE_BE || HWA_DRIVER_MODE_LE) */

typedef uintptr hwa_mem_addr_t;

#if (defined(__WORDSIZE) && (__WORDSIZE == 64))
#define HWA_PTR2HIADDR(PTR) \
({ \
	uint32 hiaddr; \
	if (sizeof(uintptr) > NBU32) \
		hiaddr = (uint64)(PTR) >> 32; \
	else \
		hiaddr = 0x00000000; \
	hiaddr; \
})
#else /* __WORDSIZE != 64 */
#define HWA_PTR2HIADDR(PTR)         (0x00000000)
#endif /* __WORDSIZE != 64 */

#define HWA_PTR2UINT(PTR)           ((uintptr)(PTR))
/* NOTE: All second arguments to the macro HWA_UINT2PTR must be
 *       valid 64 bit values on 64 bit platforms.
 */
#define HWA_UINT2PTR(TYPE, UINTPTR)     ((TYPE*)(UINTPTR))

/*
 * -----------------------------------------------------------------------------
 * Section: HWA Statistics Support
 * -----------------------------------------------------------------------------
 */
#if defined(HWA_STATS_BUILD)
#define HWA_STATS_EXPR(expr)        expr
#else  /* ! HWA_STATS_BUILD */
#define HWA_STATS_EXPR(expr)        HWA_NONE
#endif /* ! HWA_STATS_BUILD */

/*
 * -----------------------------------------------------------------------------
 * Section: HWA Debug Support
 * -----------------------------------------------------------------------------
 */
#define HWA_PRINT                   printf
#define HWA_BPRINT(b, fmt, ...) ((b) ? \
	bcm_bprintf(b, fmt, ##__VA_ARGS__) : \
	HWA_PRINT(fmt, ##__VA_ARGS__))

/* debug/trace */
extern uint32 hwa_msg_level;
#define HWA_ERROR_VAL               0x00000001
#define HWA_PP_VAL                  0x00000002
#define HWA_INFO_VAL                0x00000004

/* specific Packet Pager bring up debug */
extern uint32 hwa_pp_dbg;
#define HWA_PP_DBG_1A               0x00000002
#define HWA_PP_DBG_1B               0x00000004
#define HWA_PP_DBG_2A               0x00000008
#define HWA_PP_DBG_2B               0x00000010
#define HWA_PP_DBG_3A               0x00000020
#define HWA_PP_DBG_3B               0x00000040
#define HWA_PP_DBG_TXS              0x00000080	// HWA4A or STS_XFER_TXS
#define HWA_PP_DBG_4B               0x00000100
#define HWA_PP_DBG_MGR_TX           0x00000200
#define HWA_PP_DBG_MGR_RX           0x00000400
#define HWA_PP_DBG_MGR              (HWA_PP_DBG_MGR_TX | HWA_PP_DBG_MGR_RX)
#define HWA_PP_DBG_MGR_FREE         0x00000800
#define HWA_PP_DBG_DDBM             0x00001000

#if defined(HWA_DUMP)
extern uint32 hwa_pktdump_level;
#define HWA_PKTDUMP_TXPOST          0x00000001
#define HWA_PKTDUMP_TXFIFO          0x00000002
#define HWA_PKTDUMP_RX              0x00000004
#define HWA_PKTDUMP_TXPOST_RAW      0x00010000
#define HWA_PKTDUMP_TXFIFO_RAW      0x00020000
#define HWA_PKTDUMP_RX_RAW          0x00040000
#endif /* HWA_DUMP */

#if defined(BCMDBG) || defined(HWA_DUMP)
/* debug/trace */
#define HWA_ERROR(args) \
	do {if (hwa_msg_level & HWA_ERROR_VAL) HWA_PRINT args;} while (0)
#define HWA_PP(args) \
	do {if (hwa_msg_level & HWA_PP_VAL) HWA_PRINT args;} while (0)
#define HWA_INFO(args) \
	do {if (hwa_msg_level & HWA_INFO_VAL) HWA_PRINT args;} while (0)
/* specific Packet Pager bring up debug */
#define HWA_PP_DBG(level, args...) \
	do {if (hwa_pp_dbg & level) HWA_PP((args));} while (0)
#define HWA_PP_DBG_EXPR(expr)       expr
#else
/* debug/trace */
#define HWA_ERROR(args)             do {} while (0)
#define HWA_PP(args)                do {} while (0)
#define HWA_INFO(args)              do {} while (0)
/* specific Packet Pager bring up debug */
#define HWA_PP_DBG(level, args...)  do {} while (0)
#define HWA_PP_DBG_EXPR(expr)       HWA_NONE
#endif /* BCMDBG || HWA_DUMP */

// Let ASSERT macro to control HWA_ASSERT
#define HWA_ASSERT(expr)            ASSERT(expr)

// Debug level 1: Enable warnings
#if (HWA_DEBUG_BUILD >= 1)
#define HWA_WARN(args)              HWA_PRINT args
#else  /* HWA_DEBUG_BUILD < 1 */
#define HWA_WARN(args)              HWA_NOOP
#endif /* HWA_DEBUG_BUILD < 1 */

// Debug level 2: Enable Tracing, HWA Register and Memory Accesses
#if (HWA_DEBUG_BUILD >= 2)
#define HWA_TRACE(args)             HWA_PRINT args
#define HWA_DBGREG(args)            HWA_PRINT args
#define HWA_DBGMEM(args)            HWA_PRINT args
#else  /* HWA_DEBUG_BUILD < 2 */
#define HWA_TRACE(args)             HWA_NOOP
#define HWA_DBGREG(args)            HWA_NOOP
#define HWA_DBGMEM(args)            HWA_NOOP
#endif /* HWA_DEBUG_BUILD < 2 */

// Debug level 3: Verbose packet tracing
#if (HWA_DEBUG_BUILD >= 3)
#define HWA_PTRACE(args)            HWA_PRINT args
#define HWA_FTRACE(blk)             HWA_PRINT("HWA %s %s\n", blk, __FUNCTION__)
#define HWA_DEBUG_EXPR(expr)        expr
#else  /* HWA_DEBUG_BUILD < 3 */
#define HWA_PTRACE(args)            HWA_NOOP
#define HWA_FTRACE(blk)             HWA_NOOP
#define HWA_DEBUG_EXPR(expr)        HWA_NONE
#endif /* HWA_DEBUG_BUILD < 3 */

// WL debug level
#if (HWA_DEBUG_BUILD >= 2) || defined(BCMDBG) || 0 || defined(WLTEST) || \
	defined(BCMDBG_AMPDU) || defined(HWA_DUMP)
#define HWA_BCMDBG_EXPR(expr)       expr
#else
#define HWA_BCMDBG_EXPR(expr)       HWA_NONE
#endif

// Packet dump for bring up debug.
#if defined(HWA_DUMP)
#define HWA_PKT_DUMP_EXPR(expr)     expr
#else
#define HWA_PKT_DUMP_EXPR(expr)     HWA_NONE
#endif

// HWA prefixes used in debug printing
#define HWA00                       "HWA00 Common:" // Common/TOP/DMA/BM/...
#define HWAde                       "HWA00 DMAEng:" // HWA Internal DMA Engines
#define HWAbm                       "HWA00 BufMgr:" // HWA Buffer Manager
#define HWApp                       "HWA00 PktPgr:" // HWA Packet Pager

#define HWA1a                       "HWA1a RxPOST:" // BUS Facing RxPost Ring
#define HWA3a                       "HWA3a TxPOST:" // BUS Facing TxPost Ring
#define HWA2b                       "HWA2b RxCPLE:" // BUS Facing RxCpl Engine
#define HWA4b                       "HWA4b TxCPLE:" // BUS Facing TxCpl Engine

#define HWA1x                       "HWA1x RxPATH:" // 1a and 1b common paths
#define HWAce                       "HWA*b CPLENG:" // BUS Facing Rx/Tx Cpl Ring

#define HWA1b                       "HWA1b RxFILL:" // MAC Facing RxFill FIFO
#define HWA2a                       "HWA2a RxDATA:" // MAC Facing RxData
#define HWA3b                       "HWA3b TxFIFO:" // MAC Facing TxDMA AQM/FIFO
#define HWA4a                       "HWA4a TxSTAT:" // MAC Facing TxStatus

// -----------------------------------------------------------------------------
// `design/backplane/wl_chip_core.versions   :
// `design/backplane/hwa_top_wrap.vhd        : HWA AXI and APB BASE_ADDR

/**
 * -----------------------------------------------------------------------------
 * Section: HWA Address Mapping
 *
 * Use <addr,sz> tuples for columns APB, IDM, AXI.
 *
 * -----------------------------------------------------------------------------
 */

// HWA AXI Memory Region : CCI400 M0 Port(rev129, rev130) CCI500 M0 Port(rev131)
#define HWA_AXI_BASE_ADDR(osh) \
	(((osh) && (OSL_SLICE(osh) == 1)) ? \
	(0x28500000 | SI_SLICE1_ADDR_OFFSET) : 0x28500000)
#define HWA_AXI_REGION_SZ           0x000fffff  // 1 MByte

// -----------------------------------------------------------------------------
// Access to HWA Internal memory over AXI using hwa_axi_addr(), for programming
// table entries or debug purposes.
// Reference: `design/hwa/design/hwa_top/hwa_mem_offsets.v

// HWA RxBM and TxBM Memory offsets
#define HWA_AXI_RXBM_MEMORY         0x00000000  // `rxbmMemOffset        Size_2k
#define HWA_AXI_TXBM_MEMORY         0x00010400  // `txbmMemOffset      Size_512b

// HWA1a block memories offsets in AXI memory space
// To support 5 Rx cores, RxPost memory was increased to 4 kbytes.
#define HWA_AXI_RXPOST_MEMORY	0x00030000

// HWA3b block memories offsets in AXI memory space
// Size_16k or Size_4k
#define HWA_AXI_TXFIFO_OVFLWQS	0x00028000

// Size_16k or Size_4k
#define HWA_AXI_TXFIFO_TXFIFOS	0x0002c000

// HWA3a block memories offsets in AXI memory space
#define HWA_AXI_TXPOST_MEMORY       0x0000a000  // `txpostMemOffset      Size_4k
#define HWA_AXI_TXPOST_PRIO_LUT     0x0000c000  // `txpriolutMemOffset   Size_1k
// Size_2k or Size_1k
#define HWA_AXI_TXPOST_SADA_LUT     0x0000c800

#define HWA_AXI_TXPOST_FLOW_LUT     0x0000d000  // `txflowidMemOffset    Size_1k
#define HWA_AXI_TXPOST_FRCT_LUT     0x0000f000  // Deleted in HWA-2.0

// HWA4a block memories offsets in AXI memory space
#define HWA_AXI_TXSTAT_MEMORY       0x0000f908  // `txsDmaMemOffset  2x Size_16b

// HWA2b, HWA4b block memories offsets in AXI memory space : 1 TxCpl 4 RxCpl
#define HWA_AXI_CPLE_RING_CONTEXTS  0x00012000  // `cplRCMemOffset       Size_1k

// HWA Statistics block
#define HWA_AXI_STATS_MEMORY        0x00014000  // `statsMemOffset       Size_8k

// D11B AXI internal memory size used for HWA1b
// HWA2.2: 32k
// HWA2.3: 320k, each RX core use 64k
// HWA2.4: 64k, only used for d11b1 and each RX core use 16k
// HWA2.5: Address space is 128k and each RX core use 32k for d11b1.
//         But each d11b1 item is 24-bit locating at 8-byte boundary.
//         So the actual internal memory is 24-bit * 4096 * 4 = 48 k bytes.
// HWA2.6/HWA_COMBO/6719, only MAP can access shared cores[Rx1-Rx3].
//     core0: 0x28580000, individual
//     core1: 0x285A8000, shared
//     core2: 0x285B0000, shared, core1 + 32k
//     core3: 0x285B8000, shared, core2 + 32k
#define HWA_AXI_D11BINT_MEMORY(corerev, core) \
	((HWACOMBO(corerev) && (core > 0)) ? 0x000A8000 : 0x00080000)
#define HWA_AXI_D11BINT_MEMORY_SIZE(corerev) \
	(HWAREV_GE(corerev, 136) ? 0x8000 : 0x4000)
#define HWA_AXI_D11BINT_MEMORY_OFFSET(corerev, core) \
	(HWA_AXI_D11BINT_MEMORY(corerev, core) + \
	((HWACOMBO(corerev) && (core > 0)) ? \
	(HWA_AXI_D11BINT_MEMORY_SIZE(corerev) * (core - 1)) : \
	(HWA_AXI_D11BINT_MEMORY_SIZE(corerev) * core)))
#define HWA_D11B_LOCAL_MEM_SIZE(corerev) \
	(HWAREV_GE(corerev, 136) ? 512 : 1024)

// Pager Local Memory for DMA : debug read only
#define HWA_PAGER_DMA_D2L_MEMORY    0x00021000  // `PagerDMAD2LMemOffset Size_2k
#define HWA_PAGER_DMA_L2D_MEMORY    0x00021800  // `PagerDMAD2LMemOffset Size_2k

// Packet Pager BitMap for Host and Dngl BitMaps : debug read only
#define HWA_PAGER_HDBM_BITMAP       0x00022000  // `PagerHDBMMemOffset   Size_4k
#define HWA_PAGER_DDBM_BITMAP       0x00023000  // `PagerDDBMMemOffset   Size_2k

// Packet Pager Table : debug read only
#define HWA_PAGER_TABLE             0x00024000 // `PagerTblMemOffset     Size_8k

// -----------------------------------------------------------------------------

// MAC HWA2a register files direct access via AXI - rev128
#define MAC_AXI_RXDATA_FLOW_AGE     0x0000ce00  // Deleted in HWA-1.0
#define MAC_AXI_RXDATA_FHRTABLE     0x0000d000  // HWA2a 0xd000 - 0xefff
#define MAC_AXI_RXDATA_FHRSTATS     0x0000f000  // HWA2a 0xf000 - 0xf0ff
#define MAC_AXI_RXDATA_MLO_FHRTABLE 0x00118000  // MLO HWA2a 0x28918000 - 0x28919FFF
#define MAC_AXI_RXDATA_MLO_FHRSTATS 0x0011a000  // MLO HWA2a 0x2891a000 - 0x2891a0FF

// -----------------------------------------------------------------------------

// HWA DMA engines access to host memory
#define HWA_HOSTADDR64_HI32(addr)   ((addr) | SI_PCIE_DMA_H32) // address[63 ]

#ifndef HWA_ETHER_ADDR_LEN
#define HWA_ETHER_ADDR_LEN          6 /* Length of a 802.3 Ethernet Address */

typedef union hwa_txpost_eth_sada
{
	uint8   u8[HWA_ETHER_ADDR_LEN * 2];
	uint32 u32[(HWA_ETHER_ADDR_LEN * 2) / NBU32];
} hwa_txpost_eth_sada_t;
#endif /* ! HWA_ETHER_ADDR_LEN */

/*
 * Blks present bit settings - not explicitly exposed in generate top_reg_defs
 *
 * b9:8     rsdb=0,     rxptfr=1,
 * b7:4     rxfill=1,   cpl=1,      txsts=1,    txdata=1,
 * b3:0     txdma=1,    stats=1     sgl_rxp=1   sgl_freering=1
 */
#define HWA_BLKS_PRESENT            0x1ff

#ifndef HWA_AGGR_MAX
#define HWA_AGGR_MAX                4 /* max aggregation factor in a ACWI */
#endif

#define HWA_TX_CORES                1           // No support for RSDB - TBD
#define HWA_RX_CORES                1           // No support for RSDB - TBD
#define HWA_TX_FIFOS                NFIFO_TX_MAX // Number of AQM and TxFIFOs
#define HWA_OVFLWQ_MAX              HWA_TX_FIFOS

#define HWA_STATIONS_MAX            128         // Maximum number of stations

// Total interfaces supported 16 = [0..15]. ifid = 16 used as override in LUTs
#define HWA_INTERFACES_TOT          16          // Maximum number of interfaces
#define HWA_INTERFACES_MAX          (HWA_INTERFACES_TOT + 1)

// Total packet priorities 8 = [0..7]. prio = 8 used as override in LUTs
#define HWA_PRIORITIES_TOT          8           // Maximum packet priorities
#define HWA_PRIORITIES_MAX          (HWA_PRIORITIES_TOT + 1)

// HWA1a RxPost, 1b RxFill
#define HWA_RXPOST_RINGS_MAX        1           // Maximum number of RxPost ring

// How many local memory we want to use.
// HWA2.3
#define HWA_RXPOST_LOCAL_MEM_SIZE	4096	// Use all
#define HWA_HWCAP1_RXPFIFOSZ_UNIT	256

//The HWA_RXPATH_PKTS_MAX will be same as RXFRAG_POOL_LEN
#ifndef HWA_RXPATH_PKTS_MAX
#define HWA_RXPATH_PKTS_MAX         2048        // RX BM: 2^6 x 32b = 2K
#endif

// SW doesnt program more than 16 filters in HWA 2.a block .
// To support fifo-3 phyrxtstaus, 16 bits from the filtermap were given away.
#define HWA_RXDATA_FHR_FILTERS_SW   16

// 12 Hardwired filters
#define HWA_RXDATA_FHR_FILTERS_HW   12          // Bit 16 ~ 27
#define HWA_RXDATA_FHR_FILTERS_HW_BIT_POSITION   16

// HWA3a TxPost
#define HWA_TXPOST_FLOWRINGS_MAX	BCMPCIE_GET_MAX_TX_FLOWS
#define HWA_TXPOST_FREEIDXTX		            // Use free queue base.

#define HWA_TXPOST_MEM_ADDR_W       4
// Depth of TxPost HWA local memory to be programmed in terms of words [4 bytes]
// and total depth should be integral multiple of number of compact work items and should
// be less than or equal to 1024 [128 WIs] in compact-only mode or 512 [64 WIs]
// with aggregate enabled
// 1024 words Local memory for 128 WIs in compact-only mode [32B, 8 words]
#define HWA_TXPOST_LOCAL_WORKITEMS  128         // 128 = 1024 / 8
#define HWA_TXPOST_WORKITEM_SIZE    32          // WIs in compact-only mode [32B, 8 words]
#define HWA_TXPOST_LOCAL_MEM_DEPTH \
	((HWA_TXPOST_LOCAL_WORKITEMS * HWA_TXPOST_WORKITEM_SIZE) \
	/ HWA_TXPOST_MEM_ADDR_W)

// NOTE: We don't need to use LUT.
#if !defined(HWA_NO_LUT)

#define HWA_TXPOST_SADA_LUT_DEPTH   32

#define HWA_TXPOST_FLOW_LUT_DEPTH \
	(HWA_STATIONS_MAX + HWA_INTERFACES_TOT)     // 144 = 128 + 16
#endif /* !HWA_NO_LUT */

#ifndef HWA_TXPATH_PKTS_MAX
#define HWA_TXPATH_PKTS_MAX         8192        // TX BM: (2^8) x 32b = 8K
#endif
#define HWA_TXPATH_PKTS_MAX_CAP     4096        // TX BM: (2^8) x 16b = 8K

#define HWA_TXPOST_FRC_SRS_MAX      16

#define HWA_TX_DATABUF_SEGCNT_MAX   1           // databuf is contiguous

// Chicken feature: PktInfo, CacheInfo, RateInfo is deleted in HWA2.0
#define HWA_TXFIFO_CHICKEN_FEATURE  0

// (1 TxCpl + 4 RxCpl) + (Optional fo rMLO: 1 TxCpl + 4 RxCpl)
#define HWA_CPLENG_QUEUES_MAX(corerev) \
	((HWAREV_IS(corerev, 135)) ? 10 : 5)

// HWA3a along with iDMA uses 2B indices ref. bcmpcie.h
#define HWA_PCIE_RW_INDEX_SZ        PCIE_RW_INDEX_SZ

#define HWA_LOOPCNT                 32          // max SW loops on alloc request

#define HWA_STALL_DELAY             1024        // In usecs

#define HWA_DMA_CHANNEL0            0           // HWA internal DMA channels
#define HWA_DMA_CHANNEL1            1           // HWA internal DMA channels (Pcie face)
#define HWA_DMA_CHANNELS_MAX        (HWA_DMA_CHANNEL1 + 1) // HWA internal DMA channels

// HWA internal FASTDMA channels
#define HWA_FASTDMA_CHANNEL0        0           // HWA internal FASTDMA channels (Pcie face)
#define HWA_FASTDMA_CHANNEL1        1           // HWA internal FASTDMA channels (Pcie face)
#define HWA_FASTDMA_CHANNEL2        2           // HWA internal FASTDMA channels
#define HWA_FASTDMA_CHANNEL3        3           // HWA internal FASTDMA channels
#define HWA_FASTDMA_CHANNEL4        4           // HWA internal FASTDMA channels
#define HWA_FASTDMA_CHANNEL5        5           // HWA internal FASTDMA channels
#define HWA_FASTDMA_CHANNEL6        6           // HWA internal FASTDMA channels
#define HWA_FASTDMA_CHANNEL7        7           // HWA internal FASTDMA channels
#define HWA_FASTDMA_CHANNEL8        8           // HWA internal FASTDMA channels
#define HWA_FASTDMA_CHANNEL9        9           // HWA internal FASTDMA channels
#define HWA_FASTDMA_CHANNEL10       10          // HWA internal FASTDMA channels
#define HWA_FASTDMA_CHANNEL11       11          // HWA internal FASTDMA channels
#define HWA_FASTDMA_CHANNEL12       12          // HWA internal FASTDMA channel, Rx only (rev136+)
#if HWACONF_GE(136)
#define HWA_FASTDMA_CHANNELS_MAX    13
#else
#define HWA_FASTDMA_CHANNELS_MAX    12
#endif

// Tx and Rx BM.                                   2bX0 dealloc pending
#define HWA_BM_SUCCESS_SW           1           // 2b01
#define HWA_BM_DONEBIT              2           // 2b1X
#define HWA_BM_SUCCESS              2           // 2b10
#define HWA_BM_FAILURE              3           // 2b11
#define HWA_BM_LOOPCNT              HWA_LOOPCNT // SW loops until transaction

/*
 * -----------------------------------------------------------------------------
 * Section: HWA Register Access in APB space. All accesses are 32bit wide.
 * -----------------------------------------------------------------------------
 *
 * Usage example: reference hwa_regs_t in hwa_regs.h
 *
 *   my_val = HWA_RD_REG_NAME(HWA00, hwa_dev->regs, top, hwahwcap2);
 *
 *   HWA_WR_REG_NAME(HWA3a, hwa_dev->regs, tx, fw_cmdq_base_addr, (uint32)addr);
 *
 * -----------------------------------------------------------------------------
 */
typedef volatile uint32 *hwa_reg_addr_t; // 32bit or 64bit address

#define HWA_RD_REG_NAME(HWA_NAME, HWA_REGS, STRUCT, MEMBER) \
({ \
	uint32 val32; \
	STATIC_ASSERT(sizeof((HWA_REGS)->STRUCT.MEMBER) == sizeof(uint32)); \
	val32 = R_REG(NULL, &((HWA_REGS)->STRUCT.MEMBER)); \
	HWA_DBGREG(("HWA %s RD_REG[%p] val32<0x%08x,%u> %s::%s\n", HWA_NAME, \
		&(HWA_REGS)->STRUCT.MEMBER, val32, val32, #STRUCT, #MEMBER)); \
	val32; \
})

#define HWA_RD_REG_ADDR(HWA_NAME, HWA_REG_ADDR) \
({ \
	uint32 val32; \
	val32 = R_REG(NULL, (volatile uint32 *)(HWA_REG_ADDR)); \
	HWA_DBGREG(("HWA %s RD_REG[%p] val32<0x%08x,%u> %s\n", \
		HWA_NAME, (HWA_REG_ADDR), val32, val32, #HWA_REG_ADDR)); \
	val32; \
})

#define HWA_RD_REG16_ADDR(HWA_NAME, HWA_REG_ADDR) \
({ \
	uint16 val16; \
	val16 = R_REG(NULL, (volatile uint16 *)(HWA_REG_ADDR)); \
	HWA_DBGREG(("HWA %s RD_REG[%p] val16<0x%08x,%u> %s\n", \
		HWA_NAME, (HWA_REG_ADDR), val16, val16, #HWA_REG_ADDR)); \
	val16; \
})

#define HWA_WREG32_OSL(a, v) \
	({STATIC_ASSERT(sizeof(*(a)) == sizeof(uint32)); W_REG(NULL, (a), (v));})

#define HWA_WREG16_OSL(a, v) \
	({STATIC_ASSERT(sizeof(*(a)) == sizeof(uint16)); W_REG(NULL, (a), (v));})

#define HWA_WR_REG_NAME(HWA_NAME, HWA_REGS, STRUCT, MEMBER, VAL32) \
({ \
	HWA_DBGREG(("HWA %s WR_REG[%p] val32<0x%08x,%u> %s::%s\n", HWA_NAME, \
		&(HWA_REGS)->STRUCT.MEMBER, (VAL32), (VAL32), #STRUCT, #MEMBER)); \
	STATIC_ASSERT(sizeof((HWA_REGS)->STRUCT.MEMBER) == sizeof(uint32)); \
	W_REG(NULL, &(HWA_REGS)->STRUCT.MEMBER, (VAL32)); \
})

#define HWA_WR_REG_ADDR(HWA_NAME, HWA_REG_ADDR, VAL32) \
({ \
	HWA_DBGREG(("HWA %s WR_REG[%p] val32<0x%08x,%u> %s\n", \
		HWA_NAME, (HWA_REG_ADDR), (VAL32), (VAL32), #HWA_REG_ADDR)); \
	W_REG(NULL, (volatile uint32 *)(HWA_REG_ADDR), (uint32)(VAL32)); \
})

#define HWA_UPD_REG_ADDR(HWA_NAME, HWA_REG_ADDR, VAL32, UPD) \
({ \
	uint32 reg32_val; \
	reg32_val = HWA_RD_REG_ADDR((HWA_NAME), (HWA_REG_ADDR)); \
	reg32_val &= ~(UPD##_MASK); \
	reg32_val |= ((VAL32) & (UPD##_MASK)); \
	HWA_WR_REG_ADDR((HWA_NAME), (HWA_REG_ADDR), reg32_val); \
})

#define HWA_WR_REG16_NAME(HWA_NAME, HWA_REGS, STRUCT, MEMBER, VAL16) \
({ \
	HWA_DBGREG(("HWA %s WR_REG[%p] val16<0x%08x,%u> %s::%s\n", HWA_NAME, \
		&(HWA_REGS)->STRUCT.MEMBER, (VAL16), (VAL16), #STRUCT, #MEMBER)); \
	HWA_WREG16_OSL(&(HWA_REGS)->STRUCT.MEMBER, (VAL16)); \
})

#define HWA_WR_REG16_ADDR(HWA_NAME, HWA_REG_ADDR, VAL16) \
({ \
	HWA_DBGREG(("HWA %s WR_REG[%p] val16<0x%08x,%u> %s\n", \
		HWA_NAME, (HWA_REG_ADDR), (VAL16), (VAL16), #HWA_REG_ADDR)); \
	W_REG(NULL, (volatile uint16 *)(HWA_REG_ADDR), (uint16)(VAL16)); \
})

#define HWA_UPD_REG16_ADDR(HWA_NAME, HWA_REG_ADDR, VAL16, UPD) \
({ \
	uint16 reg16_val; \
	reg16_val = HWA_RD_REG16_ADDR((HWA_NAME), (HWA_REG_ADDR)); \
	reg16_val &= ~(UPD##_MASK); \
	reg16_val |= ((VAL16) & (UPD##_MASK)); \
	HWA_WR_REG16_ADDR((HWA_NAME), (HWA_REG_ADDR), reg16_val); \
})

// No debug trace - for use in dump functions
#define HWA_RD_REG(HWA_REG_ADDR)        R_REG(NULL, (volatile uint32 *)(HWA_REG_ADDR))
#define HWA_WR_REG(HWA_REG_ADDR, VAL32) W_REG(NULL, (volatile uint32 *)(HWA_REG_ADDR), (VAL32))

#define _HWA_PR_REG(BUF, STRUCT, MEMBER) \
({ \
	uint32 val32 = HWA_RD_REG(&dev->regs->STRUCT.MEMBER); \
	uintptr off = (uintptr)(&dev->regs->STRUCT.MEMBER) \
	              - (uintptr)(&dev->regs->STRUCT); \
	HWA_BPRINT(BUF, "\t0x%04x [0x%08x, %10u] %s\n", \
		 (int)off, val32, val32, #MEMBER); \
	val32; \
})
#define HWA_PR_REG(STRUCT, MEMBER)  _HWA_PR_REG(NULL, STRUCT, MEMBER)
#define HWA_BPR_REG(b, s, m)	_HWA_PR_REG(b, s, m)

/*
 * Indexed HWA register dump (dev in scope). Do not use HWA_BPR_REG(..., arr[i].x);
 * the preprocessor cannot stringify the real loop index.
 *
 * Call: HWA_BPR_REG_IDX(BUF, ...) - arity selects the access shape (see bodies below).
 *   4 args:  BUF, blk, arr, idx - dispatch _HWA_PR_REG_IDX4_<blk>
 *            regs->blk.arr[idx] (u32): blk tx, dma - _HWA_PR_REG_IDX4_tx / _dma
 *            regs->blk[idx].field (root array on hwa_regs_t): HWA_BPR_REG_IDX(BUF, tx_status,
 *            core, mem) - _HWA_PR_REG_IDX4_tx_status ? slice offset vs &regs->tx_status[core]
 *   5 args:  BUF, blk, arr, idx, mem
 *            regs->blk.arr[idx].mem (e.g. _HWA_PR_REG_IDX5_tx)
 *   6 args:  BUF, blk, arr, idx, sub, field
 *            regs->blk.arr[idx].sub.field
 *
 * All implementation macros share prefix _HWA_PR_REG_IDX_:
 *   _blk_arr_u32   - block + arr[idx] scalar
 *   _blk_arr_mem   - block + arr[idx].member
 *   _blk_arr_sub   - block + arr[idx].sub.field
 *   _root_arr_mem  - regs->rootarr[idx].member (slice-relative offset)
 *
 * _HWA_PR_REG_IDX_4 / _5 / _6 are arity routers only (required for __VA_ARGS__ counting).
 * 4-arg: _HWA_PR_REG_IDX4_<blk> ? _blk_arr_u32 or _root_arr_mem (tx_status uses 4 args, not 5).
 * 5-arg: _HWA_PR_REG_IDX5_<blk> ? _blk_arr_mem.
 */
#define _HWA_PR_REG_IDX_CAT(a, b)	a##b
#define _HWA_PR_REG_IDX_NARG_(a, b, c, d, e, f, g, h, N, ...)	N
#define _HWA_PR_REG_IDX_NARG(...) \
	_HWA_PR_REG_IDX_NARG_(__VA_ARGS__, 8, 7, 6, 5, 4, 3, 2, 1, 0)
/* NARG must expand before ## (CAT swallows expansion of its rhs); use DISPT hop */
#define _HWA_PR_REG_IDX_DISPT(n, ...)	_HWA_PR_REG_IDX_CAT(_HWA_PR_REG_IDX_, n)(__VA_ARGS__)

#define _HWA_PR_REG_IDX_blk_arr_u32(BUF, BLK, ARR, IDX) \
({ \
	int _hwa_i = (int)(IDX); \
	uint32 val32 = HWA_RD_REG(&dev->regs->BLK.ARR[_hwa_i]); \
	uintptr off = (uintptr)(&dev->regs->BLK.ARR[_hwa_i]) \
	              - (uintptr)(&dev->regs->BLK); \
	HWA_BPRINT(BUF, "\t0x%04x [0x%08x, %10u] %s[%d]\n", \
		 (int)off, val32, val32, #ARR, _hwa_i); \
	val32; \
})

#define _HWA_PR_REG_IDX_blk_arr_mem(BUF, BLK, ARR, IDX, MEM) \
({ \
	int _hwa_i = (int)(IDX); \
	uint32 val32 = HWA_RD_REG(&dev->regs->BLK.ARR[_hwa_i].MEM); \
	uintptr off = (uintptr)(&dev->regs->BLK.ARR[_hwa_i].MEM) \
	              - (uintptr)(&dev->regs->BLK); \
	HWA_BPRINT(BUF, "\t0x%04x [0x%08x, %10u] %s[%d].%s\n", \
		 (int)off, val32, val32, #ARR, _hwa_i, #MEM); \
	val32; \
})

#define _HWA_PR_REG_IDX_blk_arr_sub(BUF, BLK, ARR, IDX, SUB, FIELD) \
({ \
	int _hwa_i = (int)(IDX); \
	uint32 val32 = HWA_RD_REG(&dev->regs->BLK.ARR[_hwa_i].SUB.FIELD); \
	uintptr off = (uintptr)(&dev->regs->BLK.ARR[_hwa_i].SUB.FIELD) \
	              - (uintptr)(&dev->regs->BLK); \
	HWA_BPRINT(BUF, "\t0x%04x [0x%08x, %10u] %s[%d].%s.%s\n", \
		 (int)off, val32, val32, #ARR, _hwa_i, #SUB, #FIELD); \
	val32; \
})

#define _HWA_PR_REG_IDX_root_arr_mem(BUF, ROOTARR, IDX, MEM) \
({ \
	int _hwa_i = (int)(IDX); \
	uint32 val32 = HWA_RD_REG(&dev->regs->ROOTARR[_hwa_i].MEM); \
	uintptr off = (uintptr)(&dev->regs->ROOTARR[_hwa_i].MEM) \
	              - (uintptr)(&dev->regs->ROOTARR[_hwa_i]); \
	HWA_BPRINT(BUF, "\t0x%04x [0x%08x, %10u] %s[%d].%s\n", \
		 (int)off, val32, val32, #ROOTARR, _hwa_i, #MEM); \
	val32; \
})

#define _HWA_PR_REG_IDX4_DISPT(s, ...)	_HWA_PR_REG_IDX_CAT(_HWA_PR_REG_IDX4_, s)(__VA_ARGS__)
#define _HWA_PR_REG_IDX_4(BUF, S, ARR, IDX) \
	_HWA_PR_REG_IDX4_DISPT(S, BUF, S, ARR, IDX)

#define _HWA_PR_REG_IDX4_tx(BUF, S, ARR, IDX) \
	_HWA_PR_REG_IDX_blk_arr_u32(BUF, S, ARR, IDX)
#define _HWA_PR_REG_IDX4_dma(BUF, S, ARR, IDX) \
	_HWA_PR_REG_IDX_blk_arr_u32(BUF, S, ARR, IDX)
#define _HWA_PR_REG_IDX4_tx_status(BUF, S, ARR, IDX) \
	_HWA_PR_REG_IDX_root_arr_mem(BUF, S, ARR, IDX)

#define _HWA_PR_REG_IDX5_DISPT(s, ...)	_HWA_PR_REG_IDX_CAT(_HWA_PR_REG_IDX5_, s)(__VA_ARGS__)
#define _HWA_PR_REG_IDX_5(BUF, S, ARR, IDX, MEM) \
	_HWA_PR_REG_IDX5_DISPT(S, BUF, S, ARR, IDX, MEM)

#define _HWA_PR_REG_IDX5_tx(BUF, S, ARR, IDX, MEM) \
	_HWA_PR_REG_IDX_blk_arr_mem(BUF, S, ARR, IDX, MEM)
#define _HWA_PR_REG_IDX5_dma(BUF, S, ARR, IDX, MEM) \
	_HWA_PR_REG_IDX_blk_arr_mem(BUF, S, ARR, IDX, MEM)
#define _HWA_PR_REG_IDX5_cpl(BUF, S, ARR, IDX, MEM) \
	_HWA_PR_REG_IDX_blk_arr_mem(BUF, S, ARR, IDX, MEM)

#define _HWA_PR_REG_IDX_6(BUF, BLK, ARR, IDX, SUB, FIELD) \
	_HWA_PR_REG_IDX_blk_arr_sub(BUF, BLK, ARR, IDX, SUB, FIELD)

#define _HWA_PR_REG_IDX(...) \
	_HWA_PR_REG_IDX_DISPT(_HWA_PR_REG_IDX_NARG(__VA_ARGS__), __VA_ARGS__)
#define HWA_BPR_REG_IDX(b, ...)		_HWA_PR_REG_IDX(b, __VA_ARGS__)

/*
 * -----------------------------------------------------------------------------
 * Section: HWA Memory Access in AXI space. All accesses are 32bit wide.
 * -----------------------------------------------------------------------------
 *
 * Usage example:
 *    Write an entire hwa_txpost_flow into AXI flow_lut_mem index 10
 *
 *    HWA_WR_MEM32(HWA3a, hwa_txpost_flow_t, &hwa_txpost->flow_addr[10], &flow);
 *
 * -----------------------------------------------------------------------------
 */

#define HWA_RD_MEM32(HWA_NAME, STRUCT, HWA_MEM, SYS_MEM) \
({ \
	int i; \
	volatile uint32 *src_p = HWA_UINT2PTR(uint32, HWA_MEM); \
	uint32 *dst_p = (uint32 *)(SYS_MEM); \
	for (i = 0; i < sizeof(STRUCT) / NBU32; i++) { \
		*(dst_p + i) = *(src_p + i); /* AXI Access  */ \
		HWA_DBGREG(("HWA %s RD_MEM[%p]<0x%08x> val32<0x%08x,%u> %s[%d]\n", HWA_NAME, \
			dst_p + i, *(dst_p + i), *(src_p + i), *(src_p + i), #STRUCT, i)); \
	} \
})

#define HWA_WR_MEM32(HWA_NAME, STRUCT, HWA_MEM, SYS_MEM) \
({ \
	int i; \
	uint32 *src_p = (uint32 *)(SYS_MEM); \
	volatile uint32 *dst_p = HWA_UINT2PTR(uint32, HWA_MEM); \
	for (i = 0; i < sizeof(STRUCT) / NBU32; i++) { \
		*(dst_p + i) = *(src_p + i); /* AXI Access */ \
		HWA_DBGREG(("HWA %s WR_MEM[%p] val32<0x%08x,%u> %s[%d]\n", HWA_NAME, \
			dst_p + i, *(src_p + i), *(src_p + i), #STRUCT, i)); \
	} \
})

#define HWA_RD_MEM16(HWA_NAME, STRUCT, HWA_MEM, SYS_MEM) \
({ \
	int i; \
	volatile uint16 *src_p = HWA_UINT2PTR(uint16, HWA_MEM); \
	uint16 *dst_p = (uint16 *)(SYS_MEM); \
	for (i = 0; i < sizeof(STRUCT) / sizeof(uint16); i++) { \
		*(dst_p + i) = *(src_p + i); /* AXI Access */ \
		HWA_DBGREG(("HWA %s RD_MEM[%p] val16<0x%04x,%u> %s[%d]\n", HWA_NAME, \
			dst_p + i, *(src_p + i), *(src_p + i), #STRUCT, i)); \
	} \
})

#define HWA_WR_MEM16(HWA_NAME, STRUCT, HWA_MEM, SYS_MEM) \
({ \
	int i; \
	uint16 *src_p = (uint16 *)(SYS_MEM); \
	volatile uint16 *dst_p = HWA_UINT2PTR(uint16, HWA_MEM); \
	for (i = 0; i < sizeof(STRUCT) / sizeof(uint16); i++) { \
		*(dst_p + i) = *(src_p + i); /* AXI Access */ \
		HWA_DBGREG(("HWA %s WR_MEM[%p] val16<0x%04x,%u> %s[%d]\n", HWA_NAME, \
			dst_p + i, *(src_p + i), *(src_p + i), #STRUCT, i)); \
	} \
})

/*
 * -----------------------------------------------------------------------------
 * Section: HWA SW driver defines and structures
 * SW driver stuff common to multiple blocks, eg HWA DMA, BM, etc goes here.
 * -----------------------------------------------------------------------------
 */

/*
 *
 * HWA RX BM is constructed of buffers of size 256 Bytes, also referred to as
 * d11buffers in HWA spec.
 *
 * In Full Dongle, this RxBuffer will be posted to FIFO1 and includes RPH
 * RPH (RxPost Host Info) = hwa_rxpost_hostinfo32_t or hwa_rxpost_hostinfo64_t
 *
 * HWA parses the RPH to fetch the address and length to be programmed in the
 * descriptor of FIFO0. In the case when HWA 1a and 1b are enabled, HWA is
 * responsible for constructing the RPH from a RxPost workitem, using a
 * RxPost Workitem to RPH compression specification. For paired RxBuffers freed
 * via the "FREEIDXSRC" S2H Interface, HWA1b will appropriately parse the RPH.
 *
 */

/* Use PKTRXFRAGSZ [data section of rxlfrag]  for the RX BM buffer size. Must be 8 bytes aligned.
 */
#define HWA_RXBUFFER_WORDS          (HWA_RXBUFFER_BYTES / NBU32)
#define HWA_RXBUFFER_BYTES          ((PKTRXFRAGSZ + (8 - 1)) & ~ (8 - 1))

typedef union hwa_rxbuffer
{
	uint8   u8[HWA_RXBUFFER_BYTES];           // 256 Bytes
	uint32 u32[HWA_RXBUFFER_WORDS];           //  64 Words
} hwa_rxbuffer_t;

// HWA Statistics Management

#define HWA_BLOCK_STATISTICS_WORDS  32        // per block 32 max 32b statistics
#define HWA_BLOCK_STATISTICS_BYTES  (HWA_BLOCK_STATISTICS_WORDS * NBU32)

typedef enum hwa_stats_set_index
{
	HWA_STATS_RXPOST_CORE0      =  0,
	HWA_STATS_RXPOST_CORE1      =  1,
	HWA_STATS_CPLENG_COMMON     =  2,
	HWA_STATS_CPLENG_RING       =  3,         // indices  3 .. 12, for 10 rings
	HWA_STATS_CPLENG_RING_LAST  = 12,
	HWA_STATS_TXDMA             = 13,
	HWA_STATS_TXSTS_CORE0       = 14,
	HWA_STATS_TXSTS_CORE1       = 15,
	HWA_STATS_TXPOST_COMMON     = 16,
	HWA_STATS_RXPOST_CORE2      = 17,
	HWA_STATS_RXPOST_CORE3      = 18,
	HWA_STATS_RXPOST_CORE4      = 19,
	HWA_STATS_RXPAGEIN_CORE0    = 20,
	HWA_STATS_RXPAGEIN_CORE1    = 21,
	HWA_STATS_RXPAGEIN_CORE2    = 22,
	HWA_STATS_RXPAGEIN_CORE3    = 23,
	HWA_STATS_RXPAGEIN_CORE4    = 24,
	HWA_STATS_ALLOCRPH_CORE0    = 25,
	HWA_STATS_TXPOST_RING       = 33,         // indices 33 .. 64, for 32 rings
	HWA_STATS_TXPOST_RING_LAST  = HWA_STATS_TXPOST_RING + 31,
	HWA_STATS_SET_INDEX_MAX     = HWA_STATS_TXPOST_RING_LAST + 1
} hwa_stats_set_index_t;

/*
 * -----------------------------------------------------------------------------
 * Section: HWA RxPost Block 1a
 * -----------------------------------------------------------------------------
 */
// HWA1a RxPOST support is placed into RxPATH alongwith 1b and 2a

/*
 * -----------------------------------------------------------------------------
 * Section: HWA1b RxFill Block
 * -----------------------------------------------------------------------------
 */
// HWA1b RxFILL support is placed into RxPath alongwith 1a and 2a

// DBM audit
#if defined(WLTEST) || defined(HWA_DUMP)
#define HWA_PKTPGR_DBM_AUDIT_ENABLED
#endif
#define DBM_AUDIT_TX                TRUE
#define DBM_AUDIT_RX                FALSE
#define DBM_AUDIT_DDBM              0x1
#define DBM_AUDIT_HDBM              0x2
#define DBM_AUDIT_2DBM              (DBM_AUDIT_DDBM | DBM_AUDIT_HDBM)
#define DBM_AUDIT_ALLOC             TRUE
#define DBM_AUDIT_FREE              FALSE

// SW frees simple or paired RxBuffers to HWA for posting to RxFIFO, via FREEIDX
#define HWA_RXFILL_RXFREE_PAIRED    0
#define HWA_RXFILL_RXFREE_SIMPLE    1

// In FD mode, we keep using 32bits mode.
#define HWA_RXFILL_RXFREE_WORDS     1
#define HWA_RXFILL_RXFREE_BYTES     (HWA_RXFILL_RXFREE_WORDS * NBU32)

typedef union hwa_rxfill_rxfree               // aka FREEIDXSRC S2H Interface
{
	uint8   u8[HWA_RXFILL_RXFREE_BYTES];      //  4 Bytes
	uint32 u32[HWA_RXFILL_RXFREE_WORDS];      //  1 Words

	struct {
		uint16 index;                         // +----- word#0
		uint8  control_info;                  // paired, simple
		uint8  PAD;
	};
} hwa_rxfill_rxfree_t;

// HWA1b provides sequence of RxBufIndices posted to MAC Rx FIFO0 / FIFO1
// After rev129, HWA can support both 64bits or 32bits, (nic64_1b control it)
// In FD mode, we keep using 32bits mode.

#define HWA_RXFILL_RXFIFO_WORDS     4
#define HWA_RXFILL_RXFIFO_BYTES     (HWA_RXFILL_RXFIFO_WORDS * NBU32)

typedef union hwa_rxfill_rxfifo               // aka D11BDEST H2S Interface
{
	uint8   u8[HWA_RXFILL_RXFIFO_BYTES];      //  16 Bytes
	uint32 u32[HWA_RXFILL_RXFIFO_WORDS];      //  4 Words

	struct {
		uint32 host_pktid;                    // +----- word#0
		uint16 pkt_mapid;                     // +----- word#1 lsb16
		uint16 PAD;
		dma64addr_t data_buf_haddr64;         // +----- word#2 word#3
	};
} hwa_rxfill_rxfifo_t;

// Split D11B ring to D11B0 and D11B1 ring to
// support MPDU based FIFO0 / FIFO1 descriptors
// D11B0 use host memory and D11B1 use AXI memory

// The D11B0 ring will contain the RPH(RxPostHostInfo) used by the WLAN packet.
// For every descriptor write to d11 MAC core FIFO0, one entry get pushed to this ring.
// In HWA2.4 mode, fields of the RxPost message is copied to generate RxPostHost Info message.
// The element size of d11b0 ring will reduce to 8-byte for compact32 mode.
#define HWA_RXFILL_D11B0_WORDS     4
#define HWA_RXFILL_D11B0_BYTES     (HWA_RXFILL_D11B0_WORDS * NBU32)

typedef union hwa_rxfill_d11b0
{
	uint8   u8[HWA_RXFILL_D11B0_BYTES];       //  16 Bytes
	uint32 u32[HWA_RXFILL_D11B0_WORDS];       //  4 Words

	struct {
		uint32 host_pktid;                    // +----- word#0
		uint32 PAD;                           // +----- word#1
		dma64addr_t data_buf_haddr64;         // +----- word#2 word#3
	};
} hwa_rxfill_d11b0_t;

#define HWA_RXFILL_D11B0_COMPACT_WORDS 2
#define HWA_RXFILL_D11B0_COMPACT_BYTES (HWA_RXFILL_D11B0_COMPACT_WORDS * NBU32)

typedef union hwa_rxfill_d11b0_compact
{
	uint8   u8[HWA_RXFILL_D11B0_COMPACT_BYTES]; //  8 Bytes
	uint32 u32[HWA_RXFILL_D11B0_COMPACT_WORDS]; //  2 Words

	struct {
		uint32 host_pktid;                    // +----- word#0
		uint32 data_buf_haddr32;              // +----- word#1
	};
} hwa_rxfill_d11b0_compact_t;

// The D11B1 ring will contain the PktMapID for host page.
// For every descriptor write to d11 MAC core FIFO1, one entry get pushed to this ring.
#define HWA_RXFILL_D11B1_WORDS     2
#define HWA_RXFILL_D11B1_BYTES     (HWA_RXFILL_D11B1_WORDS * NBU32)

typedef union hwa_rxfill_d11b1
{
	uint8   u8[HWA_RXFILL_D11B1_BYTES];       //  8 Bytes
	uint32 u32[HWA_RXFILL_D11B1_WORDS];       //  2 Words

	struct {
		uint16 pkt_mapid;                     // +----- word#0 lsb16
		uint8  rph_cnt;
		uint8  PAD;
		uint32 PAD;                           // +----- word#1
	};
} hwa_rxfill_d11b1_t;

/*
 * -----------------------------------------------------------------------------
 * Section: HWA RxPATH functionality common to HWA1a and HWA1b, and HWA2a
 * -----------------------------------------------------------------------------
 */
// 1a and 1b block level common statistics
typedef union hwa_rxpath_stats
{
	struct {
		uint32 num_rxpost_wi;                 // RxPost workitems fetched
		uint32 num_rxpost_dma;                // RxPost mem2mem DMAs performed
		uint32 num_fifo_descr;                // FIFO descr created
		uint16 num_fifo_empty;                // FIFO queues empty occurrences
		uint16 num_stalls_d11b;               // H2S d11b index ring full
		uint16 num_stalls_bm;                 // Rx BM depleted occurrences
		uint16 num_stalls_dma;                // H2D mem2mem DMA busy
		uint32 num_d2h_rd_upd;                // D2H RD doorbell INTs generated
		uint16 num_d11b_allocs;               // Rx BM allocations
		uint16 num_d11b_frees;                // Rx BM de-allocations
		uint16 dur_bm_empty;                  // duation BM depleted
		uint16 dur_dma_busy;                  // duration DMA busy
	};
	uint32 u32[HWA_BLOCK_STATISTICS_WORDS];
} hwa_rxpath_stats_t;

// RxPost Host Info is used by both 1a and 1b
#define HWA_RXPOST_HOSTINFO32_WORDS 2
#define HWA_RXPOST_HOSTINFO32_BYTES (HWA_RXPOST_HOSTINFO32_WORDS * NBU32)

typedef union hwa_rxpost_hostinfo32
{
	uint8   u8[HWA_RXPOST_HOSTINFO32_BYTES];  //  8 Bytes
	uint32 u32[HWA_RXPOST_HOSTINFO32_WORDS];  //  2 Words

	struct {
		uint32 host_pktid;                    // +----- word#0
		uint32 data_buf_haddr32;              // +----- word#1
	};
} hwa_rxpost_hostinfo32_t;

#define HWA_RXPOST_HOSTINFO64_WORDS 3
#define HWA_RXPOST_HOSTINFO64_BYTES (HWA_RXPOST_HOSTINFO64_WORDS * NBU32)

typedef union hwa_rxpost_hostinfo64
{
	uint8   u8[HWA_RXPOST_HOSTINFO64_BYTES];  // 12 Bytes
	uint32 u32[HWA_RXPOST_HOSTINFO64_WORDS];  //  3 Words

	struct {
		uint32 host_pktid;                    // +----- word#0
		dma64addr_t data_buf_haddr64;         // +----- word#1 word#2
	};
} hwa_rxpost_hostinfo64_t;

typedef union hwa_rxpost_hostinfo
{
	hwa_rxpost_hostinfo32_t hostinfo32;
	hwa_rxpost_hostinfo64_t hostinfo64;
} hwa_rxpost_hostinfo_t;

/*
 * -----------------------------------------------------------------------------
 * Section: HWA3a TxPost Block
 * -----------------------------------------------------------------------------
 */
// Enable bzero pkttag by HWA support
#define HWA_TXPOST_BZERO_PKTTAG

#if defined(SW_PAGING_SWAP)
//#define HWA_TXPOST_FRC_OFFLOAD
#endif

// Flowid is a 12bit entity in HWA
#define HWA_TXPOST_FLOWID_MASK      0xfff

#define HWA_TXPOST_FLOWID_NULL      0x000
#define HWA_TXPOST_FLOWID_INVALID   0xfff

#define HWA_ETHER_IP_ENAB_DEFAULT   1

// TxPost Flowrings RD and WR indices begin after H2D Common Rings
#define HWA_TXPOST_FLOWRING_RDWR_BASE_OFFSET \
	(HWA_PCIE_RW_INDEX_SZ * BCMPCIE_H2D_MSGRING_TXFLOW_IDX_START)

// TxPost Flowring's "ring_id" start from ring_id = 2 ref. bcmpcie.h
#define HWA_TXPOST_FLOWRINGID_2_FRCID(ring_id) \
({ \
	uint32 u32_frc_id = ((ring_id) - BCMPCIE_H2D_COMMON_MSGRINGS); \
	HWA_ASSERT(u32_frc_id < HWA_TXPOST_FLOWRINGS_MAX); \
	u32_frc_id; \
})

#define HWA_TXPOST_FRCID_2_FLOWRINGID(frc_id) \
({ \
	HWA_ASSERT(frc_id < HWA_TXPOST_FLOWRINGS_MAX); \
	((frc_id) + BCMPCIE_H2D_COMMON_MSGRINGS); \
})

typedef union hwa_txpost_status_reg
{
	uint32 u32;
	struct {
		uint32 auditfail_ethtype  :  1;       // IP ethertype audit
		uint32 auditfail_pyldlen  :  1;       // pkt payload length audit
		uint32 auditfail_pyldaddr :  1;       // pkt payload addr audit
		uint32 auditfail_md_addr  :  1;       // metadat addr audit
		uint32 auditfail_ifid     :  1;       // ifid(FRC != WI)
		uint32 auditfail_phasebit :  1;       // phasebit(schedcmd != WI)
		uint32 msgtype_unknown    :  1;       // aka COPY bit
		uint32 sada_lkup_miss     :  1;       // sada lut miss
		uint32 flow_lkup_miss     :  1;       // sada or flow lut miss
		uint32 flow_lut_full      :  1;       // flow lut table full
		uint32 flow_find_valid    :  1;       // flow lut entry loc valid
		uint32 PAD                :  5;
		uint32 flow_find_loc      : 12;       // flow entry loc free index
		uint32 PAD                :  4;
	};
} hwa_txpost_status_reg_t;

typedef union hwa_txpost_status_reg2          // HWA3a Internal Debug
{
	uint32 u32;
	struct {
		uint32 cmd_frc_dma_fsm    :  4;
		uint32 dma_fsm            :  3;
		uint32 pkt_proc_fsm       :  5;
		uint32 pkt_xfer_done      :  1;
		uint32 evict_all_chains   :  1;
		uint32 pktchn_interrupt   :  1;
		uint32 clk_req            :  1;
		uint32 txdata_idle        :  1;
		uint32 evict_longest_chain:  1;
		uint32 cmdq_rd_intr       :  1;
		uint32 pkt_dealloc_rd_intr:  1;
		uint32 PAD                : 12;
	};
} hwa_txpost_status_reg2_t;

typedef union hwa_txpost_debug_reg
{
	uint32 u32;
	struct {
		uint32 fw_cmd_uflow       :  1;
		uint32 fw_cmd_oflow       :  1;
		uint32 fw_zero_wi         :  1;
		uint32 fw_cmd_mem_0_mis   :  1;
		uint32 fw_cmd_mem_1_mis   :  1;
		uint32 fw_Q_in_zero_wi    :  1;
		uint32 fw_Q_in_1k_wi      :  1;
		uint32 pktid0_zero        :  1;
		uint32 pktid1_zero        :  1;
		uint32 pktid_order_err    :  1;
		uint32 transid_oflow      :  1;
		uint32 transid_uflow      :  1;
		uint32 PAD                :  4;
		uint32 fw_cmd_cnt         :  6;
		uint32 PAD                : 10;
	};
} hwa_txpost_debug_reg_t;

typedef enum hwa_txpost_local_mem_mode
{
	hwa_txpost_sequence_fw_command = 0,
	hwa_txpost_sequence_undefined  = 1,
	hwa_txpost_sequence_compact    = 2,
	hwa_txpost_sequence_aggregate  = 3
} hwa_txpost_local_mem_mode_t;

/*
 * -----------------------------------------------------------------------------
 * HWA3a block FlowRingContext (FRC).
 *
 * SW allocates an array of FRCs in AXI memory space to carry the configuration
 * of each Flowring. When SW issues a Flowring Schedule command to HWA3a, HWA
 * will fetch the FRC. SW may not change a FRC when Schedule commands are
 * outstanding.
 * -----------------------------------------------------------------------------
 */

// HWA-2.0 : Selection of Compact of Aggregate Compact Message Format
#define HWA_TXPOST_FRC_COMPACT_MSG_FORMAT       0                     // HWA-2.0
#define HWA_TXPOST_FRC_AGGR_COMPACT_MSG_FORMAT  1                     // HWA-2.0

// RingConfig2: FlowId Lookup Overrides Selection - for don't care lookup
#define HWA_TXPOST_FRC_LKUP_OVERRIDE_NONE   0 // Use TxPost values
#define HWA_TXPOST_FRC_LKUP_OVERRIDE_PRIO   1 // prio = 8
#define HWA_TXPOST_FRC_LKUP_OVERRIDE_IFID   2 // ifid = 31
#define HWA_TXPOST_FRC_LKUP_OVERRIDE_SADA   4 // 00:00:00:00:00:00

// RingConfig3: LUT Selector and which SA/DA to use
#define HWA_TXPOST_FRC_LKUP_TYPE_b00        0 // Use DA in FlowTable LUT
#define HWA_TXPOST_FRC_LKUP_TYPE_b01        1 // Use SA in FlowTable LUT
#define HWA_TXPOST_FRC_LKUP_TYPE_b10        2 // Use DA in FlowTable LUT
#define HWA_TXPOST_FRC_LKUP_TYPE_b11        3 // Use Interface Priority LUT

// RingConfig3: Packing N-WI algorithm
#define HWA_TXPOST_FRC_PACKING_N_WI_ALGO_MSDU_DEF    0 // Use both MaxAMSDU length and number
#define HWA_TXPOST_FRC_PACKING_N_WI_ALGO_MSDU_LEN    1 // Use MaxAMSDU length to pack
#define HWA_TXPOST_FRC_PACKING_N_WI_ALGO_MSDU_NUM    2 // Use MaxAMSDU number to pack

#if HWACONF_LT(140)
#define HWA_TXPOST_FRC_28BYTE           // FRC is 28 bytes (7 words); HW rev < 140
#endif

#ifdef HWA_TXPOST_FRC_28BYTE
// `TX_FRC_CNTXT_SIZE 28
#define HWA_TXPOST_FRC_WORDS        7
#else
// `TX_FRC_CNTXT_SIZE 24
#define HWA_TXPOST_FRC_WORDS        6
#endif
#define HWA_TXPOST_FRC_BYTES        (HWA_TXPOST_FRC_WORDS * NBU32)

typedef union hwa_txpost_frc                  // Flow Ring Context configuration
{
	uint8   u8[HWA_TXPOST_FRC_BYTES];         // 28 Bytes
	uint32 u32[HWA_TXPOST_FRC_WORDS];         //  7 Words

	struct {
		dma64addr_t haddr64;                  // +----- word#0 #1

		union {                               // +----- word#2
			struct {                          // BF Access
				uint32 RSVD_FIELD       : 16; // ref: CD[wr_idx_offset]
				uint32 aggr_depth       :  4; // packets per aggr WI     HWA-2.0
				uint32 aggr_mode        :  1; // Compact|AggrCompact     HWA-2.0
				uint32 PAD              : 11; // UNDEFINED
			};                                //
			struct {                          // CD Access
				uint16 wr_idx_offset;         // offset into H2D WR array
				uint16 RSVD_FIELD;            // ref: BF[aggr_depth..aggr_mode]
			};                                //
		}; // u32[2]
		struct {                              // +----- word#3 : RingConfig1
			uint16 ring_size;                 // number of WI in ring
			uint16 srs_idx;                   // index into statistics reg set
		}; // u32[3]
		union {                               // +----- word#4 : RingConfig2
			struct {                          // BF access
				uint32 flowid           : 12; // FRC defined flowid
				uint32 lkup_override    :  4; // [prio, ifid, SADA] overrides
				uint32 pyld_min_length  :  7; // used in WI audit
				uint32 flowid_ovd_dis   :  1; // disable flowid override
				uint32 RSVD_FIELD       :  8; // ref: CD[ifid]
			};                                //
			struct {                          // CD Access
				uint8  RSVD_FIELD[3];         // ref BF[flowid..pyld_min_length]
				uint8  ifid;                  // used in WI audit
			};                                //
		}; // u32[4]
		union {                               // +----- word#5 : RingConfig3
			struct {                          // BF Access
				uint32  lkup_type       :  2; // DA, SA, DA, Prio
				uint32  etype_ip_enable :  1; // enable Etype IPv4/6 check
				uint32  audit_enable    :  1; // enable workitem audit
				uint32  pack_n_wi_en    :  1; // Enable packing N-WI
				uint32  pack_n_wi_algo   : 3; // Packing N-WI algorithm
				uint32  max_msdu_num    :  5; // MaxAMSDU number for Packing N-WI
				uint32  PAD             :  3; // UNDEFINED
				uint32  max_msdu_len    : 16; // MaxAMSDU length for Packing N-WI
			};                                //
			struct {                          // CD Access
				uint16  RSVD_FIELD;           // ref BF[lkup_type..audit_enable]
				uint16  avg_pkt_size;         // average packet size ... hmmm
			};                                //
		}; // u32[5]
#ifdef HWA_TXPOST_FRC_28BYTE
		struct {                              // +----- word#6
			uint8   epoch;                    // used in audit
			uint8   PAD[3];                   // UNDEFINED
		}; // u32[6]
#endif
	};

} hwa_txpost_frc_t; // `wlan_hwa_TxFlowRingContext in wlan_hwa_structures.sv

// Bits in hwa_txpost_frc::word#2
#define HWA_TXPOST_FRC_WR_IDX_OFFSET_SHIFT      0
#define HWA_TXPOST_FRC_WR_IDX_OFFSET_MASK \
	(0xffff << HWA_TXPOST_FRC_WR_IDX_OFFSET_SHIFT)
#define HWA_TXPOST_FRC_AGGR_DEPTH_SHIFT      16
#define HWA_TXPOST_FRC_AGGR_DEPTH_MASK \
	(0xf << HWA_TXPOST_FRC_AGGR_DEPTH_SHIFT)
#define HWA_TXPOST_FRC_AGGR_MODE_SHIFT      20
#define HWA_TXPOST_FRC_AGGR_MODE_MASK \
	(0x1 << HWA_TXPOST_FRC_AGGR_MODE_SHIFT)

// Bits in hwa_txpost_frc::word#4: RingConfig2
#define HWA_TXPOST_FRC_FLOWID_SHIFT      0
#define HWA_TXPOST_FRC_FLOWID_MASK \
	(0xfff << HWA_TXPOST_FRC_FLOWID_SHIFT)
#define HWA_TXPOST_FRC_LKUP_OVERRIDE_SHIFT      12
#define HWA_TXPOST_FRC_LKUP_OVERRIDE_MASK \
	(0xf << HWA_TXPOST_FRC_LKUP_OVERRIDE_SHIFT)
#define HWA_TXPOST_FRC_PYLD_MIN_LENGTH_SHIFT      16
#define HWA_TXPOST_FRC_PYLD_MIN_LENGTH_MASK \
	(0x7f << HWA_TXPOST_FRC_PYLD_MIN_LENGTH_SHIFT)
#define HWA_TXPOST_FRC_IFID_SHIFT    24
#define HWA_TXPOST_FRC_IFID_MASK \
	(0xff << HWA_TXPOST_FRC_IFID_SHIFT)

// Bits in hwa_txpost_frc::word#5: RingConfig3
#define HWA_TXPOST_FRC_LKUP_TYPE_SHIFT      0
#define HWA_TXPOST_FRC_LKUP_TYPE_MASK \
	(0x3 << HWA_TXPOST_FRC_LKUP_TYPE_SHIFT)
#define HWA_TXPOST_FRC_ETYPE_IP_ENABLE_SHIFT      2
#define HWA_TXPOST_FRC_ETYPE_IP_ENABLE_MASK \
	(0x1 << HWA_TXPOST_FRC_ETYPE_IP_ENABLE_SHIFT)
#define HWA_TXPOST_FRC_AUDIT_ENABLE_SHIFT      3
#define HWA_TXPOST_FRC_ENABLE_MASK \
	(0x1 << HWA_TXPOST_FRC_AUDIT_ENABLE_SHIFT)
#define HWA_TXPOST_FRC_AVG_PKT_SIZE_SHIFT      16
#define HWA_TXPOST_FRC_AVG_PKT_SIZE_MASK \
	(0xffff << HWA_TXPOST_FRC_AVG_PKT_SIZE_SHIFT)

/*
 * -----------------------------------------------------------------------------
 * Flowring Schedule Command posted by FW to HWA3a Block.
 *
 * A Schedule command may request transfer in units of workitems or octets. HWA
 * will process a Schedule command and construct one or more Packet Chains from
 * WorkItems. HWA posts PacketChains to SW. A PacketChain can be correlated to
 * a Schedule command using the transaction id. SW provides the RD index.
 * For Octet based transfers, HWA will use the FRC::wr_idx_offset to determine
 * number of workitems available in flowring.
 *
 * S2H Circular Ring sized to HWA_TXPOST_SCHEDCMD_RING_MAX
 *
 * -----------------------------------------------------------------------------
 */

#define HWA_TXPOST_SCHEDCMD_WORKITEMS       0 // units of Workitems
#define HWA_TXPOST_SCHEDCMD_OCTETS          1 // units of Octets

// `TX_CMD_SIZE 8
#define HWA_TXPOST_SCHEDCMD_WORDS   2
#define HWA_TXPOST_SCHEDCMD_BYTES   (HWA_TXPOST_SCHEDCMD_WORDS * NBU32)

typedef union hwa_txpost_schedcmd             // FW -> HWA3a Schedule Command
{
	uint8   u8[HWA_TXPOST_SCHEDCMD_BYTES];    // 8 Bytes
	uint32 u32[HWA_TXPOST_SCHEDCMD_WORDS];    // 2 Words

	struct {
		union {                               // +----- word#0
			struct {                          // BF Access
				uint32 flowring_id      : 12; // identify flowring
				uint32 transfer_type    :  1; // WIs or Octets based cmd
				uint32 phase_bit        :  1; // expected WI phase, audit
				uint32 PAD              :  2; // UNDEFINED
				uint32 RSVD_FIELD       : 16; // ref: CD[rd_idx]
			};                                //
			struct {                          // CD Access
				uint16 RSVD_FIELD;            // ref: BF[flowring_id..phase_bit]
				uint16 rd_idx;                // read index in flowring
			};                                //
		}; // u32[0]
		union {                               // +----- word#1
			struct {                          // BF Access
				uint32 transfer_count   : 24; // in units of WIs or Octets
				uint32 RSVD_FIELD       :  8; // ref: CD[trans_id]
			};                                //
			struct {                          // CD Access
				uint8  RSVD_FIELD[3];         // ref: BF[transfer_count]
				uint8  trans_id;              // cmd's transaction id
			};                                //
		}; // u32[1]
	};

} hwa_txpost_schedcmd_t; // `wlan_hwa_TxDataCMD in wlan_hwa_structures.sv

// Bits in hwa_txpost_schedcmd::word#0
#define HWA_TXPOST_SCHEDCMD_FLOWRING_ID_SHIFT      0
#define HWA_TXPOST_SCHEDCMD_FLOWRING_ID_MASK \
	(0xfff << HWA_TXPOST_SCHEDCMD_FLOWRING_ID_SHIFT)
#define HWA_TXPOST_SCHEDCMD_TRANSFER_TYPE_SHIFT      12
#define HWA_TXPOST_SCHEDCMD_TRANSFER_TYPE_MASK \
	(0x1 << HWA_TXPOST_SCHEDCMD_TRANSFER_TYPE_SHIFT)
#define HWA_TXPOST_SCHEDCMD_PHASE_BIT_SHIFT      13
#define HWA_TXPOST_SCHEDCMD_PHASE_BIT_MASK \
	(0x1 << HWA_TXPOST_SCHEDCMD_PHASE_BIT_SHIFT)
#define HWA_TXPOST_SCHEDCMD_RD_IDX_SHIFT      16
#define HWA_TXPOST_SCHEDCMD_RD_IDX_MASK \
	(0xffff << HWA_TXPOST_SCHEDCMD_RD_IDX_SHIFT)

// Bits in hwa_txpost_schedcmd::word#1
#define HWA_TXPOST_SCHEDCMD_TRANSFER_COUNT_SHIFT      0
#define HWA_TXPOST_SCHEDCMD_TRANSFER_COUNT_MASK \
	(0xffffff << HWA_TXPOST_SCHEDCMD_TRANSFER_COUNT_SHIFT)
#define HWA_TXPOST_SCHEDCMD_TRANS_ID_SHIFT      24
#define HWA_TXPOST_SCHEDCMD_TRANS_ID_MASK \
	(0xff << HWA_TXPOST_SCHEDCMD_TRANS_ID_SHIFT)

/*
 * -----------------------------------------------------------------------------
 * In response to a Schedule Request, HWA3a provides one or more PacketChain(s)
 * transmit requests to SW. Each PacketChain includes a transaction id, that
 * may be used by SW to correlate it to the SW issued Schedule request command.
 *
 * HWA3a includes a 48bit timestamp in each PacketChain response.
 *
 * NOTE: In HWA-1.0, a PacketChain may include one additional dummy buffer past
 * the tail pointer. SW needs to check whether the tail packet's next is
 * pointing to a dummy packet and explicitly free it. Packet count does not
 * include the dummy packet.
 *
 * H2S Circular Ring sized to HWA_TXPOST_PKTCHAIN_RING_MAX
 *
 * -----------------------------------------------------------------------------
 */

#define HWA_TXPOST_PKTCHAIN_WORDS   5
#define HWA_TXPOST_PKTCHAIN_BYTES   (HWA_TXPOST_PKTCHAIN_WORDS * NBU32)

typedef union hwa_txpost_pktchain             // HWA3a --> FW pktchain response
{
	uint8   u8[HWA_TXPOST_PKTCHAIN_BYTES];    // 20 Bytes
	uint32 u32[HWA_TXPOST_PKTCHAIN_WORDS];    //  5 Words

	struct {
		uint32 head;                          // +----- word#0
		uint32 tail;                          // +----- word#1
		union {                               // +----- word#2
			struct {                          // BF Access
				uint32 total_octets     : 24; // total octets in pkt chain
				uint32 RSVD_FIELD       :  8; // ref: CD[trans_id]
			};                                //
			struct {                          // CD Access
				uint8  RSVD_FIELD[3];         // ref: BF[total_octets]
				uint8  trans_id;              // sched command transaction id
			};                                //
		}; // u32[2]
		struct {                              // +----- word#3
			uint16 pkt_count;                 // num packets in chain
			uint16 timestamp_msb16;           // timestamp upper 16b
		}; // u32[3]
		uint32 timestamp_lsb32;               // +----- word#4
	};

} hwa_txpost_pktchain_t; // `wlan_hwa_txp_pktchn in wlan_hwa_structures.sv

// Bits in hwa_txpost_pktchain::word#2
#define HWA_TXPOST_PKTCHAIN_TOTAL_OCTETS_SHIFT      0
#define HWA_TXPOST_PKTCHAIN_TOTAL_OCTETS_MASK \
	(0xffffff << HWA_TXPOST_PKTCHAIN_TOTAL_OCTETS_SHIFT)
#define HWA_TXPOST_PKTCHAIN_TRANS_ID_SHIFT      24
#define HWA_TXPOST_PKTCHAIN_TRANS_ID_MASK \
	(0xff << HWA_TXPOST_PKTCHAIN_TRANS_ID_SHIFT)

#define HWA_TXPOST_MAX_PKTCHAIN_NUM         8

#if !defined(HWA_NO_LUT)

/*
 * -----------------------------------------------------------------------------
 * HWA3a Block Priority based FlowId Lkup Table
 *
 * Two dimensional array, indexed by ifid and priority.
 *
 * HWA-1.0: Each entry is 12 bits wide, with ifid = [0..16] and prio = [0..8]
 *          ifid = 16 and prio=8 are valid values (FRC overrides)
 * HWA-2.0: Each 12 bit flowid entry is padded by 4 bits.
 *          No flowid wraps around 32 bit word.
 *          ifid = [0..16] and prio = [0..8]
 *          ifid = 16 and prio=8 are valid values (FRC overrides)
 *
 * -----------------------------------------------------------------------------
 */

typedef struct hwa_txpost_prio_flowid {
	uint16 flowid_table[HWA_PRIORITIES_MAX];  // [0..7, 8] 8 is override
} hwa_txpost_prio_flowid_t;

typedef struct hwa_txpost_prio_lut {
	hwa_txpost_prio_flowid_t if_table[HWA_INTERFACES_MAX]; // [0..15, 16]
} hwa_txpost_prio_lut_t;

/*
 * -----------------------------------------------------------------------------
 * HWA3a Block SA/DA Memory:
 *
 * Array of 48bit ethernet addresses, SADA_fid_mem_entry. Unique SADA table is
 * first looked up. The index of the SADA matched entry, serves as a hash index
 * into the Flowid LUT (described below).
 *
 * HWA-1.0: Each ethernet address entry is 48 bit wide.
 *          Entries may cross a 32bit boundary.
 * HWA-2.0: Each 48 bit ethernet address is padded by 16 bits, to 64 bit ???
 *
 * -----------------------------------------------------------------------------
 */

#define HWA_TXPOST_SADA_WORDS       2
#define HWA_TXPOST_SADA_BYTES       (HWA_TXPOST_SADA_WORDS * NBU32)
#define HWA_TXPOST_SADA_UINT16      (HWA_ETHER_ADDR_LEN >> 1)

typedef union hwa_txpost_sada_lut_elem        // 64 bit entry in sada LUT
{
	uint8    u8[HWA_TXPOST_SADA_BYTES];       // 8 Bytes
	uint16  u16[HWA_TXPOST_SADA_UINT16];      // 3 x uint16 (+ uint16 pad)
	uint32  u32[HWA_TXPOST_SADA_WORDS];       // 2 Words

	uint8   sada[HWA_ETHER_ADDR_LEN];         // Ethernet SA or DA address

} hwa_txpost_sada_lut_elem_t;

/*
 * -----------------------------------------------------------------------------
 * HWA3a block Flowid Lookup Table
 *
 * Flowid LUT is implemented as a hash table. Unique SADA lookup result is used
 * to hash into the Flowid LUT. Each Flowid LUT entry carries a link and valid
 * setting. the link implements the collision list.
 *
 * -----------------------------------------------------------------------------
 */
#define HWA_TXPOST_FLOW_LINK_NULL   0x3ff

#define HWA_TXPOST_FLOW_LUT_WORDS   1
#define HWA_TXPOST_FLOW_LUT_BYTES   (HWA_TXPOST_FLOW_LUT_WORDS * NBU32)

typedef union hwa_txpost_flow_lut_elem        // 32 bit Entry in Flow based LUT
{
	uint32 u32[HWA_TXPOST_FLOW_LUT_WORDS];    // 1 Word
	uint8   u8[HWA_TXPOST_FLOW_LUT_BYTES];    // 4 Bytes
	struct {
		uint32 link    : 10;                  // next entry in list
		uint32 flowid  : 12;                  // flowid
		uint32 prio    :  4;                  // [0..8] incld prio = 8
		uint32 ifid    :  5;                  // [0..16] incld ifid = 16
		uint32 valid   :  1;                  // entry is valid
	};
} hwa_txpost_flow_lut_elem_t;

#define HWA_TXPOST_FLOW_LINK_SHIFT      0
#define HWA_TXPOST_FLOW_LINK_MASK \
	(0x3ff << HWA_TXPOST_FLOW_LINK_SHIFT)
#define HWA_TXPOST_FLOW_FLOWID_SHIFT      10
#define HWA_TXPOST_FLOW_FLOWID_MASK \
	(0xfff << HWA_TXPOST_FLOW_FLOWID_SHIFT)
#define HWA_TXPOST_FLOW_PRIO_SHIFT      22
#define HWA_TXPOST_FLOW_PRIO_MASK \
	(0xf << HWA_TXPOST_FLOW_PRIO_SHIFT)
#define HWA_TXPOST_FLOW_IFID_SHIFT      26
#define HWA_TXPOST_FLOW_IFID_MASK \
	(0x1f << HWA_TXPOST_FLOW_IFID_SHIFT)
#define HWA_TXPOST_FLOW_VALID_SHIFT      31
#define HWA_TXPOST_FLOW_VALID_MASK \
	(0x1 << HWA_TXPOST_FLOW_VALID_SHIFT)
#endif /* !HWA_NO_LUT */

/*
 * -----------------------------------------------------------------------------
 * HWA3a block Statistics Register Set (SRS)
 *
 * Register based control of SRS.
 * Number of SRS is limited to HWA_TXPOST_FRC_SRS_MAX
 *
 * -----------------------------------------------------------------------------
 */

#define HWA_TXPOST_FRC_SRS_WORDS    8	/* It's 8 wrods not 7 words */
#define HWA_TXPOST_FRC_SRS_BYTES    (HWA_TXPOST_FRC_SRS_WORDS * NBU32)

typedef union hwa_txpost_frc_srs              // TxPost Statistics Register Set
{
	uint8   u8[HWA_TXPOST_FRC_SRS_BYTES];     // 32 Bytes
	uint32 u32[HWA_TXPOST_FRC_SRS_WORDS];     //  8 Words

	struct {
		uint32 schedcmds;                     // schedule cmds serviced by HWA
		uint32 swpkts;                        // swpkts transferred to SW
		uint16 audit_fails;                   // workitems that failed audit
		uint16 max_pktch_size;                // longest packet chain
		uint32 octets_ls32;                   // total octets fetched ls32
		uint32 octets_ms32;                   // total octets fetched ms32
		uint32 rd_idx_updates;                // RD index updates serviced
		uint16 pkt_allocs;                    // pkts allocated by SW
		uint16 pkt_deallocs;                  // pkts de-allocated by SW
	};
} hwa_txpost_frc_srs_t;

// Block level common statistics
typedef union hwa_txpost_stats
{
	struct {
		uint16 num_stalls_sw;                 // Tx BM depleted, PktChain full
		uint16 num_stalls_hw;                 // DMA busy, local memory full
		uint16 dur_bm_empty;                  // duation BM depleted
		uint16 dur_dma_busy;                  // duration DMA busy
	};
	uint32 u32[HWA_BLOCK_STATISTICS_WORDS];
} hwa_txpost_stats_t;

/*
 * -----------------------------------------------------------------------------
 * HWA-2.0 block 3a facing SW Packet Structure
 * -----------------------------------------------------------------------------
 */
#define HWA_TXPOST_PKT_FLAGS_SADA_MISS  12
#define HWA_TXPOST_PKT_FLAGS_FLOW_MISS  13
#define HWA_TXPOST_PKT_FLAGS_COPY_ASIS  14
#define HWA_TXPOST_PKT_FLAGS_AUDITFAIL  15

#define HWA_TXPOST_PKT_WORDS        11
#define HWA_TXPOST_PKT_BYTES        (HWA_TXPOST_PKT_WORDS * NBU32)

typedef union hwa_tx_pkt                      // HWA2.1: HWA 3a, 3b pkt fields
{
	uint8   u8[HWA_TXPOST_PKT_BYTES];         // 44 Bytes
	uint32 u32[HWA_TXPOST_PKT_WORDS];         // 11 Words

	struct {                                  // 11 words seen by HWA-2.0 3a
		union {
			union hwa_tx_pkt *next;           // +----- word#0
#if defined(HNDPQP)
			struct {
				uint16 hbm_pktnextid;	  // HNDPQP: PQP Host BM PKTNEXT
				uint16 hbm_pktlinkid;	  // HNDPQP: PQP Host BM PKTLINK
			} pqp_list;
#endif /* HNDPQP */
		};
		union {                               // +----- word#1
			void   *hdr_buf;                  // 32b pointer to header buffer
			uint32  hdr_buf_daddr32;          // 32b address in dongle sysmem
		}; // u32[1]
		union {
			uint32     host_pktid;            // +----- word#2
			struct {                          // 3b
				uint8 num_desc;
				uint8 RSVD_FIELD;
				uint16 hdr_buf_dlen;          // header buffer length
			};
		}; // u32[2]
		union {                               // +----- word#3
			struct {                          // BF Access
				uint32 ifid             :  5; // interface id
				uint32 prio             :  3; // packet priority
				uint32 copy             :  1; // COPY as-is bit
				uint32 flags            :  7; // flags
				uint32 RSVD_FIELD       : 16; // ref: CD[data_buf_hlen]
			};                                //
			struct {                          // CD Access
				union {
					uint16 RSVD_FIELD;        // ref: BF[ifid..flags]
					uint16 amsdu_total_len;   // 3b
				};
				uint16 data_buf_hlen;         // data buffer length
			};                                //
		}; // u32[3]
		dma64addr_t data_buf_haddr;           // +----- word#4 #5
		union {                               // +----- word#6 #7 #8
			hwa_txpost_eth_sada_t eth_sada;
			struct {                          // for TXFIFO 3b
				uint32 txdma_flags;           // map to 3b SWPKT txdma_flags
				uint32 RSVD_FIELD[2];
			};
		}; // u32[6,7,8]
		union {                               // +----- word#9
			struct {                          // BF Access
				uint32 RSVD_FIELD       : 16; // ref: CD[eth_type]
				uint32 info             :  4; // Host field for future use
				uint32 flowid_override  : 12; // Host flowid override
			};                                //
			struct {                          // CD Access
				uint16 eth_type;              // packet Ether-Type
				uint16 RSVD_FIELD;            // ref: BF[info..flowid_override]
			};                                //
		}; // u32[9]
		union {                               // +----- word#10
			struct {                          // BF Access
				uint32 RSVD_FIELD       : 16; // ref: CD[rd_index]
				uint32 PAD              : 12; // undefined
				uint32 sada_miss        :  1; // SADA Lkup Miss
				uint32 flow_miss        :  1; // flowid LUT Miss  or SADA miss
				uint32 copy_asis        :  1; // copy as-is
				uint32 audit_fail       :  1; // audit failure
			};                                //
			struct {                          // CD Access
				uint16 rd_index;              // flowring rd index
				uint16 audit_flags;           // ref: BF[sada_miss..audit_fail]
			};
#if defined(HNDPQP)
			struct {
				uint16 hbm_pktid;             // HNDPQP: PQP Host BM PKTID
				uint16 hbm_lclid;             // HNDPQP: PQP Host BM LCLID
			} pqp_mem;
			uint32     pqp_hbm_page;          // HNDPQP: PQP Host BM page ids
#endif /* HNDPQP */
		}; // u32[10]
	};
} hwa_tx_pkt_t, hwa_txpost_pkt_t, hwa_txfifo_pkt_t, hwapkt_t;

// Bits in hwa_txpost_pkt::word#3
#define HWA_TXPOST_PKT_IFID_SHIFT      0
#define HWA_TXPOST_PKT_IFID_MASK \
	(0x1f << HWA_TXPOST_PKT_IFID_SHIFT)
#define HWA_TXPOST_PKT_PRIO_SHIFT      5
#define HWA_TXPOST_PKT_PRIO_MASK \
	(0x7 << HWA_TXPOST_PKT_PRIO_SHIFT)
#define HWA_TXPOST_PKT_COPY_SHIFT      8
#define HWA_TXPOST_PKT_COPY_MASK \
	(0x1 << HWA_TXPOST_PKT_COPY_SHIFT)
#define HWA_TXPOST_PKT_FLAGS_SHIFT      9
#define HWA_TXPOST_PKT_FLAGS_MASK \
	(0x7f << HWA_TXPOST_PKT_FLAGS_SHIFT)

// Bits in hwa_txpost_pkt::word#6
#define HWA_TXPOST_PKT_ETH_TYPE_SHIFT      0
#define HWA_TXPOST_PKT_ETH_TYPE_MASK \
	(0xffff << HWA_TXPOST_PKT_ETH_TYPE_SHIFT)
#define HWA_TXPOST_PKT_INFO_SHIFT      16
#define HWA_TXPOST_PKT_INFO_MASK \
	(0xf << HWA_TXPOST_PKT_INFO_SHIFT)
#define HWA_TXPOST_PKT_FLOWID_OVERRIDE_SHIFT      20
#define HWA_TXPOST_PKT_FLOWID_OVERRIDE_MASK \
	(0xfff << HWA_TXPOST_PKT_FLOWID_OVERRIDE_SHIFT)

// Bits in hwa_txpost_pkt::word#7
#define HWA_TXPOST_PKT_RD_INDEX_SHIFT      0
#define HWA_TXPOST_PKT_RD_INDEX_MASK \
	(0xffff << HWA_TXPOST_PKT_RD_INDEX_SHIFT)
#define HWA_TXPOST_PKT_AUDIT_FLAGS_SADA_MISS_SHIFT      28
#define HWA_TXPOST_PKT_AUDIT_FLAGS_SADA_MISS_MASK \
	(0x1 << HWA_TXPOST_PKT_AUDIT_FLAGS_SADA_MISS_SHIFT)
#define HWA_TXPOST_PKT_AUDIT_FLAGS_FLOW_MISS_SHIFT      29
#define HWA_TXPOST_PKT_AUDIT_FLAGS_FLOW_MISS_MASK \
	(0x1 << HWA_TXPOST_PKT_AUDIT_FLAGS_FLOW_MISS_SHIFT)
#define HWA_TXPOST_PKT_AUDIT_FLAGS_COPY_ASIS_SHIFT      30
#define HWA_TXPOST_PKT_AUDIT_FLAGS_COPY_ASIS_MASK \
	(0x1 << HWA_TXPOST_PKT_AUDIT_FLAGS_COPY_ASIS_SHIFT)
#define HWA_TXPOST_PKT_AUDIT_FLAGS_AUDIT_FAIL_SHIFT      31
#define HWA_TXPOST_PKT_AUDIT_FLAGS_AUDIT_FAIL_MASK \
	(0x1 << HWA_TXPOST_PKT_AUDIT_FLAGS_AUDIT_FAIL_SHIFT)

/*
 * -----------------------------------------------------------------------------
 * S2H TX Free TxBuf Index ring aka "FREEIDXTX"
 * S2H Circular Ring sized to HWA_TXPOST_TXFREE_DEPTH
 * -----------------------------------------------------------------------------
 */

#define HWA_TXPOST_TXFREE_WORDS 1
#define HWA_TXPOST_TXFREE_BYTES     (HWA_TXPOST_TXFREE_WORDS * NBU32)

typedef union hwa_txpost_txfree               // aka FREEIDXTX S2H Interface
{
	uint8   u8[HWA_TXPOST_TXFREE_BYTES];      //  4 Bytes
	uint32 u32[HWA_TXPOST_TXFREE_WORDS];      //  1 Words

	struct {
		uint16 index;                         // +----- word#0
		uint16 PAD;
	};
} hwa_txpost_txfree_t;

/*
 * -----------------------------------------------------------------------------
 * Section: HWA3b TxFIFO Block
 * -----------------------------------------------------------------------------
 */

// Bits in hwa_txfifo_pkt::txdma_flags word#6
#define HWA_TXFIFO_TXDMA_FLAGS_COHERENT_SHIFT     0
#define HWA_TXFIFO_TXDMA_FLAGS_COHERENT_MASK \
	(0x1 << HWA_TXFIFO_TXDMA_FLAGS_COHERENT_SHIFT)
#define HWA_TXFIFO_TXDMA_FLAGS_NOTPCIE_SHIFT      1
#define HWA_TXFIFO_TXDMA_FLAGS_NOTPCIE_MASK \
	(0x1 << HWA_TXFIFO_TXDMA_FLAGS_NOTPCIE_SHIFT)
#define HWA_TXFIFO_TXDMA_FLAGS_AC_SHIFT           2
#define HWA_TXFIFO_TXDMA_FLAGS_AC_MASK \
	(0x3 << HWA_TXFIFO_TXDMA_FLAGS_AC_SHIFT)
#define HWA_TXFIFO_TXDMA_FLAGS_LAST_SHIFT         4
#define HWA_TXFIFO_TXDMA_FLAGS_LAST_MASK \
	(0x1 << HWA_TXFIFO_TXDMA_FLAGS_LAST_SHIFT)
#define HWA_TXFIFO_TXDMA_FLAGS_INTONCOMP_SHIFT    6
#define HWA_TXFIFO_TXDMA_FLAGS_INTONCOMP_MASK \
	(0x1 << HWA_TXFIFO_TXDMA_FLAGS_INTONCOMP_SHIFT)
#define HWA_TXFIFO_TXDMA_FLAGS_TXDTYPE_SHIFT      7
#define HWA_TXFIFO_TXDMA_FLAGS_TXDTYPE_MASK \
	(0x1 << HWA_TXFIFO_TXDMA_FLAGS_TXDTYPE_SHIFT)
#define HWA_TXFIFO_TXDMA_FLAGS_EPOCH_SHIFT        8
#define HWA_TXFIFO_TXDMA_FLAGS_EPOCH_MASK \
	(0x3 << HWA_TXFIFO_TXDMA_FLAGS_EPOCH_SHIFT)
#define HWA_TXFIFO_TXDMA_FLAGS_FRAMETYPE_SHIFT   10
#define HWA_TXFIFO_TXDMA_FLAGS_FRAMETYPE_MASK \
	(0x3 << HWA_TXFIFO_TXDMA_FLAGS_FRAMETYPE_SHIFT)
#define HWA_TXFIFO_TXDMA_FLAGS_FRAG_SHIFT        12
#define HWA_TXFIFO_TXDMA_FLAGS_FRAG_MASK \
	(0x1 << HWA_TXFIFO_TXDMA_FLAGS_FRAG_SHIFT)
#define HWA_TXFIFO_TXDMA_FLAGS_SOFTBITS_SHIFT    13
#define HWA_TXFIFO_TXDMA_FLAGS_SOFTBITS_MASK \
	(0x7f << HWA_TXFIFO_TXDMA_FLAGS_SOFTBITS_SHIFT)
#define HWA_TXFIFO_TXDMA_FLAGS_ADDREXT_SHIFT     20
#define HWA_TXFIFO_TXDMA_FLAGS_ADDREXT_MASK \
	(0x3 << HWA_TXFIFO_TXDMA_FLAGS_ADDREXT_SHIFT)
#define HWA_TXFIFO_TXDMA_FLAGS_MACLLC_NONAMSDU_SHIFT     22
#define HWA_TXFIFO_TXDMA_FLAGS_MACLLC_NONAMSDU_MASK \
	(0x1 << HWA_TXFIFO_TXDMA_FLAGS_MACLLC_NONAMSDU_SHIFT)

#define HWA_TXFIFO_PKT_WORDS        7
#define HWA_TXFIFO_PKT_BYTES        (HWA_TXFIFO_PKT_WORDS * NBU32)

// HWA3b allows for 32bit and 64bit Packet Address in PktChain specification
// In Full Dongle mode, pktchain32 form will be used.
// In NIC mode, pktchain64 may be used -- even on 32bit hosts.

// Layout of a PktChain32 request sent to HWA3b over S2H PktChain Interface
#define HWA_TXFIFO_PKTCHAIN32_WORDS 4
#define HWA_TXFIFO_PKTCHAIN32_BYTES (HWA_TXFIFO_PKTCHAIN32_WORDS * NBU32)

typedef union hwa_txfifo_pktchain32           // TxFIFO PktChain32 xfer request
{
	uint8   u8[HWA_TXFIFO_PKTCHAIN32_BYTES];  // 16 Bytes
	uint32 u32[HWA_TXFIFO_PKTCHAIN32_WORDS];  //  4 Words

	struct {
		uint32 pkt_head;                      // +----- word#0
		uint32 pkt_tail;                      // +----- word#1
		struct {                              // +----- word#2
			uint16 pkt_count;                 // Total packets in chain, 12bits
			uint16 mpdu_count;                // Total MPDUs in chain, 12bits
		};
		struct {                              // +----- word#3
			uint8 fifo_idx;                   // 0 .. HWA_TX_FIFOS
			uint8 RSVD_FIELD[3];
		};
	};
} hwa_txfifo_pktchain32_t;

// Layout of a PktChain64 request sent to HWA3b over S2H PktChain Interface
#define HWA_TXFIFO_PKTCHAIN64_WORDS 6
#define HWA_TXFIFO_PKTCHAIN64_BYTES (HWA_TXFIFO_PKTCHAIN64_WORDS * NBU32)

typedef union hwa_txfifo_pktchain64           // TxFIFO PktChain64 xfer request
{
	uint8   u8[HWA_TXFIFO_PKTCHAIN64_BYTES];  // 24 Bytes
	uint32 u32[HWA_TXFIFO_PKTCHAIN64_WORDS];  //  6 Words

	struct {
		dma64addr_t pkt_head;                 // +----- word#0 #1
		dma64addr_t pkt_tail;                 // +----- word#2 #3
		struct {                              // +----- word#4
			uint16 pkt_count;                 // Total packets in chain, 12bits
			uint16 mpdu_count;                // Total MPDUs in chain, 12bits
		};
		struct {                              // +----- word#5
			uint8 fifo_idx;                   // 0 .. HWA_TX_FIFOS
			uint8 RSVD_FIELD[3];
		};
	};
} hwa_txfifo_pktchain64_t;

// HWA3b TxFIFO Layout of a Overflow Queue Context, 64 bit pkt addr form
#define HWA_TXFIFO_OVFLWQCTX_WORDS 8
#define HWA_TXFIFO_OVFLWQCTX_BYTES (HWA_TXFIFO_OVFLWQCTX_WORDS * NBU32)

typedef union hwa_txfifo_ovflwqctx            // Overflow Queue Context
{
	uint8   u8[HWA_TXFIFO_OVFLWQCTX_BYTES];   // 32 Bytes
	uint32 u32[HWA_TXFIFO_OVFLWQCTX_WORDS];   //  8 Words

	struct {
		dma64addr_t pktq_head;                // +----- word#0 #1
		dma64addr_t pktq_tail;                // +----- word#2 #3

		// Overflow Queue Statistics
		struct {                              // +----- word#4
			uint16 pkt_count;                 // total packets in queue
			uint16 mpdu_count;                // total MPDU in queue
		};
		struct {                              // +----- word#5
			uint16 pkt_count_hwm;             // hwm of total packets in queue
			uint16 mpdu_count_hwm;            // hwm of total MPDUs in queue
		};
		uint32 append_count;                  // +----- word#6
	};
	uint32 RSVD_FIELD;
} hwa_txfifo_ovflwqctx_t;

// HWA3b TxFIFO Layout of TxFIFO and AQM Context, 64 bit descriptor table addr
typedef struct hwa_txfifo_fifo
{
	dma64addr_t base;                         // +----- word#0 #1
	struct {                                  // +----- word#2
		uint16  curr_ptr;                     // RD index
		uint16  last_ptr;                     // WR index
	};
	union {                                   // +----- word#3
		struct {
			uint16 attrib;                    // addrext, coh, notpcie
			uint16 depth;                     // number of descriptors in FIFO
		};
		struct {
			uint16 addr_ext  : 2;             // Large PCIE wind AddrExt
			uint16 coherency : 1;             // Coherent DMA transfer
			uint16 not_pcie  : 1;             // DMA transfer over PCIE
		};
	};
} hwa_txfifo_fifo_t;

// HWA3b TxFIFO packets shadow.
typedef struct hwa_txfifo_shadow32
{
	uint32 pkt_head;                          // head pointer of this shadow
	uint32 pkt_tail;                          // tail pointer of this shadow
	uint16 pkt_count;                         // total packets in the shadow
	uint16 mpdu_count;                        // total MPDU in the shadow
	struct {
		uint16 pkt_count;                 // total packets pageout to HW
		uint16 mpdu_count;                // total MPDU pageout to HW
		uint16 txd_avail;                 // # tx descriptors available
		uint16 aqm_avail;                 // # aqm descriptors available
		uint16 mpdu_inflight;             // # MPDUs in inflight page-in requests
		uint16 tail_pkt_mapid;            // pkt_mapid of tail packet
	} hw;
	struct {
		uint16 txd_count;		  // # tx descriptors hold by intermediate txs
		uint16 aqm_count;		  // # aqm descriptors hold by intermediate txs
	} itxs;
	struct {
		uint32 pkt_count;                 // total packets in the shadow
		uint32 mpdu_count;                // total MPDU in the shadow
	} stats;
} hwa_txfifo_shadow32_t;

typedef struct hwa_txfifo_shadow64
{
	dma64addr_t pkt_head;                     // head pointer of this shadow
	dma64addr_t pkt_tail;                     // tail pointer of this shadow
	uint16 pkt_count;                         // total packets in the shadow
	uint16 mpdu_count;                        // total MPDU in the shadow
	struct {
		uint32 pkt_count;                 // total packets in the shadow
		uint32 mpdu_count;                // total MPDU in the shadow
	} stats;
} hwa_txfifo_shadow64_t;

// TxFIFO Attributes
#define HWA_TXFIFO_FIFO_ADDR_EXT_SHIFT  0
#define HWA_TXFIFO_FIFO_ADDR_EXT_MASK   (0x3 << HWA_TXFIFO_FIFO_ADDR_EXT_SHIFT)
#define HWA_TXFIFO_FIFO_COHERENCY_SHIFT 2
#define HWA_TXFIFO_FIFO_COHERENCY_MASK  (0x1 << HWA_TXFIFO_FIFO_COHERENCY_SHIFT)
#define HWA_TXFIFO_FIFO_NOTPCIE_SHIFT   3
#define HWA_TXFIFO_FIFO_NOTPCIE_MASK    (0x1 << HWA_TXFIFO_FIFO_NOTPCIE_SHIFT)

#define HWA_TXFIFO_FIFOCTX_WORDS    8
#define HWA_TXFIFO_FIFOCTX_BYTES    (HWA_TXFIFO_FIFOCTX_WORDS * NBU32)

// HWA3b TxFIFO DMA Descriptor tables for Pkt TxFIFO and CTDMA AQM FIFO
typedef union hwa_txfifo_fifoctx
{
	uint8   u8[HWA_TXFIFO_FIFOCTX_BYTES];     // 32 Bytes
	uint32 u32[HWA_TXFIFO_FIFOCTX_WORDS];     //  8 Words

	struct {
		hwa_txfifo_fifo_t pkt_fifo;           // +----- word#0 #1 #2 #3
		hwa_txfifo_fifo_t aqm_fifo;           // +----- word#4 #5 #6 #7
	};
} hwa_txfifo_fifoctx_t;

// HWA4a TxFifo block level statistics
typedef union hwa_txfifo_stats
{
	struct {
		uint32 TBD;                           // TBD ...
	};

	struct {
		uint32 pktc_empty;                    // ptkChain queue empty
		uint32 ovf_empty;                     // overflow queue empty
		uint32 ovf_full;                      // overflow queue full
		uint32 DBG[2];                        // debug #4, #5
		uint32 pull_fsm_stall;                // pull fsm stall
	};

	uint32 u32[HWA_BLOCK_STATISTICS_WORDS];
} hwa_txfifo_stats_t;

/*
 * -----------------------------------------------------------------------------
 * Section: HWA2b RxCpl Block and HWA4b TxCpl Block
 * -----------------------------------------------------------------------------
 */
#if HWACONF_LE(135)
/* After 6718, CED was removed to reduce the area and memory. */
#define HWA_CPLE_USE_CED
#endif

#ifdef HWA_CPLE_USE_CED
#define HWA_CPLCED_EXPR(expr)       expr
#else
#define HWA_CPLCED_EXPR(expr)       HWA_NONE
#endif

// Completion Rings RD and WR indices begin after D2H Control Ring
#define HWA_CPLENG_RING_RDWR_BASE_OFFSET \
	(HWA_PCIE_RW_INDEX_SZ * BCMPCIE_D2H_MSGRING_TX_COMPLETE_IDX)

// CAUTION: In CPLENG, hi and lo addresses are swapped and are not 8B aligned.
//          So do not use dma64addr_t!

// Layout of Completion Engine Descriptors
#define HWA_CPLENG_CED_WORDS        4
#define HWA_CPLENG_CED_BYTES        (HWA_CPLENG_CED_WORDS * NBU32)

typedef union hwa_cpleng_ced                  // Completion Entry Descriptor
{
	uint8   u8[HWA_CPLENG_CED_BYTES];         // 16 Bytes
	uint32 u32[HWA_CPLENG_CED_WORDS];         //  4 Words

	struct {
		struct {
			uint8  fw_intr_valid    :  1;     // generate FW interrupt on CED
			uint8  host_intr_valid  :  1;     // generate Host interrupt on CED
			uint8  PAD              :  6;
			uint8  PAD;
			uint16 cpl_ring_id;               // selects a completion ring
		};
		struct {
			uint16 md_count;                  // number of MD items in CED
			uint16 wi_count;                  // number of WI items in CED
		};
		uint32  wi_array_addr;                // 32bit address of WI array
		uint32  md_array_addr;                // 32bit address of MD array
	};
} hwa_cpleng_ced_t;

// Layout of Host Tx / Rx Completion Rings Context
#define HWA_CPLENG_RING_WORDS       8
#define HWA_CPLENG_RING_BYTES       (HWA_CPLENG_RING_WORDS * NBU32)

typedef union hwa_cpleng_ring                 // completion ring context
{
	uint8   u8[HWA_CPLENG_RING_BYTES];        // 32 Bytes
	uint32 u32[HWA_CPLENG_RING_WORDS];        //  8 Words

	struct {
		uint32 base_addr_hi;                  // +----- word#0 : high 32
		uint32 base_addr_lo;                  // +----- word#1 : low 32
		struct {                              // +----- word#2
			uint16 rd_index;                  // read index
			uint16 PAD;
		};
		struct {                              // +----- word#3
			uint32 element_sz       :  6;     // size of each acwi compl element
			uint32 seqnum_enable    :  1;     // HWA assisted seqnum insertion
			uint32 aggr_mode        :  1;     // aggregation enabled
			uint32 pkts_per_aggr    :  4;     // aggregation size
			uint32 PAD              :  4;
			uint32 depth            : 16;     // depth of ring
		};
		struct {                              // +----- word#4
			uint16 wr_index;                  // write index
			uint16 PAD;
		};
		struct {                              // +----- word#5
			uint32 intraggr_count   :  8;     // interrupt aggregation count
			uint32 intraggr_tmout   : 20;     // interrupt aggregation timeout
			uint32 PAD              :  2;
		};
		union {                               // +----- word#6
			struct {
				uint16 seqnum_start;        // start seqnum value
				uint8  seqnum_offset;       // position of seqnum in WI
				uint8  seqnum_width   :  1; // Size of seqnum: 0 = 8b, 1 = 16b
				uint8  PAD            :  7;
			};
			struct {
				uint32 max_aggr_num   :  8; // Max WI numbers for each DMA
				uint32 PAD            : 24;
			};
		};
		struct {                              // +----- word#7
			uint16 seqnum_current;            // current seqnum value - runtime
			uint16 PAD;
		};
	};
} hwa_cpleng_ring_t;

// 2b, 4b common CPL Engine statistics
typedef union hwa_cpleng_common_stats
{
	struct {
		uint16 num_stalls_dma;                // D2H mem2mem DMA busy
		uint16 dur_dma_busy;                  // duration DMA busy
	};
	uint32 u32[HWA_BLOCK_STATISTICS_WORDS];
} hwa_cpleng_common_stats_t;

// 2b, 4b block level Completion Entry Queue statistics
typedef union hwa_cpleng_ring_stats
{
	struct {
		uint32 num_completions;               // number of cpl wi xfer to host
		uint32 num_interrupts;                // number of cpl ring interrupts
		uint32 num_aggr_counts;               // num ints gen due to aggr count
		uint32 num_aggr_tmouts;               // num ints gen due to aggr tmout
		uint32 num_expl_fw_intr;              // num explicit fw ints gen
		uint32 num_expl_host_intr;            // num explicit host ints gen
		uint32 num_host_ring_full;            // num CPL ring full stalls
	};
} hwa_cpleng_ring_stats_t;

#if HWACONF_IS(137)
#define HWA_TXFIFO_SWUPDNEXT
// WAR for corrupted TxPost packets (frag_num=0, data=NULL, len=0, etc.)
// Fixup the corrupted fields and drop the packet via FLOW_MISMATCH path.
#define HWA_TXPOST_CORRUPTED_WAR
#endif /* HWACONF_IS(137) */

#define HWA_PKTPGR_DISPATCH_MODE // Use multiple page_in response ring(txpost, txstatus and rx)
#define HWA_PKTPGR_PQP
//#define HWA_PKTPGR_PQP_AUDIT
#define HWA_PKTPGR_PQP_PQC_USE_SW
//#define HWA_PKTPGR_PSPL_USE_PQP

#if HWACONF_GE(136)
// Enable packing N-WI into a TxLfrag.
#define HWA_PKTPGR_PACKING_N_WI
#if HWACONF_LE(137)
#define HWA_PKTPGR_PACKING_N_WI_SW
#endif
#ifdef HWA_PKTPGR_PQP
// Support PUQ in-place "paging" to PQP.
#define HWA_PKTPGR_PUQ2PQC
#endif
// Enable full fatal-reinit infrastructure: resource reclaim, V2R/txfifo-shadow
// reclaim, pager module reset, and SW ring reinit.
// Rev 135 (6726) cannot properly reset the pager module; it uses the legacy
// hwa_deinit() / hwa_init() / hwa_enable() path and is excluded.
//#define HWA_FATAL_REINIT_BUILD
#endif /* HWACONF_GE(136) */

// If the available space is less than the number of packet chains.
// HW will overwrite the page-in response and cause memory corrupted.
// So disable FRC audit on HWA3a and use SW to audit all.
#ifndef HWA_PKTPGR_PACKING_N_WI
#define HWA_TXPOST_DISABLE_FRC_AUDIT
#endif

#ifdef HWA_PKTPGR_PACKING_N_WI
// When enable packing NWI, increase the limit to make the aggregation more efficiency.
#if HWACONF_GT(137)
#define HWA_PKTPGR_TXPOST_MAX_PACKETFETCH_COUNT (8 * PCIEDEV_MAX_PACKETFETCH_COUNT)
#else
#define HWA_PKTPGR_TXPOST_MAX_PACKETFETCH_COUNT MIN(96, (2 * PCIEDEV_MAX_PACKETFETCH_COUNT))
#endif

// Per-frag LLC/SNAP offload is available for HWA revision >= 140
// HW stores EtherType per frag, allowing per-frag LLC/SNAP offload decision
#if HWACONF_GE(140) && defined(BCM_TX_MAC_LLC_OFFLOAD)
#define HWA_PKTPGR_LLCSNAP_PERFRAG
#endif /* HWACONF_GE(140) && BCM_TX_MAC_LLC_OFFLOAD */

// HW AMSDU total length calculation
// HWA calculates AMSDU total length including padding bytes for HWA revision >= 140
#if HWACONF_GE(140)
#define HWA_PKTPGR_AMSDU_TOTLEN_HW
#endif /* HWACONF_GE(140) */

#else
#define HWA_PKTPGR_TXPOST_MAX_PACKETFETCH_COUNT PCIEDEV_MAX_PACKETFETCH_COUNT
#endif /* HWA_PKTPGR_PACKING_N_WI */

// Enable the epoch audit for each push/pull operation.
//#define HWA_PKTPGR_HPKTQ_EPOCH_AUDIT

// Iteration limit of pagemgr push/pull for DDBM
#define HWA_PKTPGR_PAGEMGR_PSPL_ITER_LIMIT 64

// Use pagemgr push/pull to reduce DDBM usage for pciedev d2h txs. (4b TX completion block)
#define HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL

// Use pagemgr push/pull to reduce DDBM usage for rxcple cwi. (2b RX completion block)
#define HWA_PKTPGR_RXCPLE_CWI_USE_PSPL

// The max data buffer size of TxLfrag is 104 bytes and the CWI size is 8 bytes.
// HWAPP will not adjust the data pointer if the data + len = end.
// So the max count per DBM is 13((108 - 4) / 8).
#define HWA_PKTPGR_RXCPLE_MAX_CWI_PER_DBM \
	((HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES - 4) / HWA_RXCPLE_CWI_BYTES)

// Threshold to polling the resource to avoid HBM exhausted.
#define HWA_PKTPGR_RXCPLE_CWI_HBM_THRESHOLD 1024

// 6726A0/6726B0 and after support lfrag size 256 bytes and 320 bytes.
// 320-Bytes TxLfrag:
//   8-in-1 need 1 txlfrag
//   16-in-1 need 2 txlfrags and disable slab
// 256-Bytes TxLfrag:
//   4-in-1 need 1 txlfrag
//   8-in-1 need 2 txlfrags
//   12-in-1 need 3 txlfrags
//   16-in-1 need 4 txlfrags
#ifndef NUM_TXLFRAG_PER_MPDU
#define NUM_TXLFRAG_PER_MPDU      2
#endif

#if (NUM_TXLFRAG_PER_MPDU == 1)
#define HWA_PKTPGR_SINGLE_TXLFRAG
#endif

// Enable this feature when one MPDU has more than one TxLfrag
#define HWA_PP_FLEXIBLE_TXLFRAG()   (NUM_TXLFRAG_PER_MPDU > 1)

// Slab feature
#define HWA_PP_SLAB_MODE_NONE       (0U) // Disable slab
#define HWA_PP_SLAB_MODE_DGL        (1U) // slab use dongle memory
#define HWA_PP_SLAB_MODE_HME        (2U) // slab use host DDR memory

#ifndef HWA_PP_SLAB_MODE
#define HWA_PP_SLAB_MODE            HWA_PP_SLAB_MODE_NONE
#endif

// HWAPP can not handle pkt with next pointer with slab enabled.
// AMSDU will have next pointer if LFRAG size is 256 bytes.
// Enable slab if LFRAG size is 320 bytes.
#ifdef HWA_PP_PKT_320B
#define HWA_PP_SLAB_USE_DGL()       (HWA_PP_SLAB_MODE == HWA_PP_SLAB_MODE_DGL)
#define HWA_PP_SLAB_USE_HME()       (HWA_PP_SLAB_MODE == HWA_PP_SLAB_MODE_HME)
#define HWA_PP_SLAB_ON()            (HWA_PP_SLAB_USE_DGL() || HWA_PP_SLAB_USE_HME())
#else
#define HWA_PP_SLAB_USE_DGL()       (FALSE)
#define HWA_PP_SLAB_USE_HME()       (FALSE)
#define HWA_PP_SLAB_ON()            (FALSE)
#endif

#if HWACONF_LE(135) && HWA_PP_SLAB_ON() && HWA_PP_FLEXIBLE_TXLFRAG()
#error "flexible_txlfrag has issue with slab enabled"
#endif

// D11B memory location
// HWA2.2 and HWA2.3 only support HWA_D11B_AXI
// HWA2.4 support HWA_D11B_HME, HWA_D11B_SPLIT, and HWA_D11B_CMP
typedef enum hwa_d11b_mem
{
	HWA_D11B_DGL   = 0, // D11B use dongle memory
	HWA_D11B_AXI   = 1, // D11B use HWA AXI internal memory
	HWA_D11B_HME   = 2, // D11B use host DDR memory
	HWA_D11B_SPLIT = 3, // D11B0 use DDR and D11B1 use HWA internal
	HWA_D11B_CMP   = 4  // Same as HWA_D11B_SPLIT but d11b0 ring use compact32 mode
} hwa_d11b_mem_t;

#ifndef HWA_D11B_MEM
#define HWA_D11B_MEM                HWA_D11B_DGL
#endif

#define HWA_D11B_USE_DGL(dev)       ((dev)->d11b_mem == HWA_D11B_DGL)
#define HWA_D11B_USE_AXI(dev)       ((dev)->d11b_mem == HWA_D11B_AXI)
#define HWA_D11B_USE_HME(dev)       ((dev)->d11b_mem == HWA_D11B_HME)
#define HWA_D11B_USE_CMP(dev)       ((dev)->d11b_mem == HWA_D11B_CMP)
#define HWA_D11B_USE_SPLIT(dev)     (((dev)->d11b_mem == HWA_D11B_SPLIT) || HWA_D11B_USE_CMP(dev))

// D11B recycle mode
#define	HWA_D11B_RECYCLE_HDBM       0x1 // Recycle HDBM
#define	HWA_D11B_RECYCLE_RPH        0x2 // Recycle RPH

#ifndef HWA_D11B_RECYCLE_SW
#define HWA_D11B_RECYCLE_SW         (HWA_D11B_RECYCLE_HDBM | HWA_D11B_RECYCLE_RPH)
#endif

#define HWA_D11B_RECYCLE_SW_HDBM()  ((HWA_D11B_RECYCLE_SW & HWA_D11B_RECYCLE_HDBM) != 0)
#define HWA_D11B_RECYCLE_SW_RPH()   ((HWA_D11B_RECYCLE_SW & HWA_D11B_RECYCLE_RPH) != 0)
#define HWA_D11B_RECYCLE_SW_ALL()   (HWA_D11B_RECYCLE_SW_HDBM() && HWA_D11B_RECYCLE_SW_RPH())
#define HWA_D11B_RECYCLE_HW_HDBM()  ((HWA_D11B_RECYCLE_SW & HWA_D11B_RECYCLE_HDBM) == 0)
#define HWA_D11B_RECYCLE_HW_RPH()   ((HWA_D11B_RECYCLE_SW & HWA_D11B_RECYCLE_RPH) == 0)
#define HWA_D11B_RECYCLE_HW_ALL()   (HWA_D11B_RECYCLE_HW_HDBM() && HWA_D11B_RECYCLE_HW_RPH())

// Disable audit ring when
// 1. SW recycle HDBM and RPH.
// 2. HWA2.4 and SW recycle RPH.(In this mode, HWA will only recycle HDBM and ingore RPH).
#if HWA_D11B_RECYCLE_SW_ALL() || HWA_D11B_RECYCLE_SW_RPH()
#undef  HWA_PKTPGR_D11B_AUDIT_ENABLED
#endif

//1a and 1b statistics set for rx pagein per core
typedef union hwa_rx_pagein_stats
{
	struct {
		uint32 num_pages_pagein;              // RxPagein pages fetched
		uint32 num_pages_alloc;               // dongle pages allocated
		uint32 num_pages_pagein_req;          // RxPagein pages requested
		uint16 num_free_rph;                  // successfully FREE_RPH requests
		uint16 num_halloc_err;                // error reported in allocating host page
		uint16 num_stalls_alloc_wait;         // all host pages are occupied
		uint16 num_stalls_dma_busy;           // Pagein DMA busy
		uint32 num_pages_alloc_req;           // dongle pages requested by ALLOC_RPH
		uint16 num_pagein_ack;                // successfully RxPagein requests
		uint16 num_alloc_ack;                 // successfully ALLOC_RPH requests
		uint16 stall_dur_alloc_wait;          // duration all host pages are occupied
		uint16 stall_dur_dma_busy;            // duration DMA busy
	};
	uint32 u32[HWA_BLOCK_STATISTICS_WORDS];
} hwa_rx_pagein_stats_t;

// Request and Response PAGEIN CMD = REQ|RSP types
typedef enum hwa_pp_pagein_cmd
{
	HWA_PP_PAGEIN_RXPROCESS         =  0, // Page In a RxLfrag for RxProcess
	HWA_PP_PAGEIN_TXSTATUS          =  1, // Page In a TxLfrag for TxStatus
	HWA_PP_PAGEIN_TXPOST_WITEMS     =  2, // Page In TxLfrags from Flowrings
	HWA_PP_PAGEIN_TXPOST_OCTETS     =  3, // Page In TxLfrags from Flowrings
	HWA_PP_PAGEIN_TXPOST_WITEMS_FRC =  4, // + FlowRingContext Refresh
	HWA_PP_PAGEIN_TXPOST_OCTETS_FRC =  5, // + FlowRingContext Refresh
	HWA_PP_PAGEIN_MAP_RXP           =  8, // Page In a RxLfrag for MAP RxProcess
	HWA_PP_PAGEIN_AAP1_RXP          =  9, // Page In a RxLfrag for AAP1 RxProcess
	HWA_PP_PAGEIN_AAP2_RXP          =  10, // Page In a RxLfrag for AAP2 RxProcess
	HWA_PP_PAGEIN_AAP3_RXP          =  11, // Page In a RxLfrag for AAP3 RxProcess
	HWA_PP_PAGEIN_PAIRRXPROCESS     =  16, // Page In a PairRxLfrag for RxProcess
	HWA_PP_PAGEIN_MAP_PAIRRXP       =  17, // Page In a PairRxLfrag for MAP RxProcess
	HWA_PP_PAGEIN_AAP1_PAIRRXP      =  18, // Page In a PairRxLfrag for AAP1 RxProcess
	HWA_PP_PAGEIN_AAP2_PAIRRXP      =  19, // Page In a PairRxLfrag for AAP2 RxProcess
	HWA_PP_PAGEIN_CMD_MAX
} hwa_pp_pagein_cmd_t;

#ifdef HWA_MLO_BUILD
#ifdef HWA_PRX_BUILD
#define HWA_PP_PAGEIN_MAP_PAIRRXP_CMD	HWA_PP_PAGEIN_MAP_PAIRRXP
#endif /* HWA_PRX_BUILD */
#define HWA_PP_PAGEIN_MAP_RXP_CMD	HWA_PP_PAGEIN_MAP_RXP
#endif /* HWA_MLO_BUILD */

#ifdef HWA_PRX_BUILD
#define HWA_PP_PAGEIN_PAIRRXP_CMD	HWA_PP_PAGEIN_PAIRRXPROCESS
#endif
#define HWA_PP_PAGEIN_RXP_CMD		HWA_PP_PAGEIN_RXPROCESS

#define HWA_PP_PAGEIN_AAP_MAX		2

/* True if _cmd (a trans/cmdtype value) is any RX pagein RXPROCESS command:
 * the base (non-MLO/MAP) variant, or -- when HWA_MLO_BUILD is enabled --
 * any of the per-AAP-core variants.
 */
#ifdef HWA_MLO_BUILD
#if defined(HWA_PRX_BUILD)
#define HWA_PP_PAGEIN_IS_RX_CMD(_cmd)					\
	(((_cmd) == HWA_PP_PAGEIN_RXP_CMD) ||				\
	((_cmd) == HWA_PP_PAGEIN_PAIRRXP_CMD) ||			\
	(((_cmd) >= HWA_PP_PAGEIN_MAP_RXP_CMD) &&			\
	((_cmd) <= (HWA_PP_PAGEIN_MAP_RXP_CMD + HWA_PP_PAGEIN_AAP_MAX))) || \
	(((_cmd) >= HWA_PP_PAGEIN_MAP_PAIRRXP_CMD) &&			\
	((_cmd) <= (HWA_PP_PAGEIN_MAP_PAIRRXP_CMD + HWA_PP_PAGEIN_AAP_MAX))))
#else
#define HWA_PP_PAGEIN_IS_RX_CMD(_cmd)					\
	(((_cmd) == HWA_PP_PAGEIN_RXP_CMD) ||				\
	(((_cmd) >= HWA_PP_PAGEIN_MAP_RXP_CMD) &&			\
	((_cmd) <= (HWA_PP_PAGEIN_MAP_RXP_CMD + HWA_PP_PAGEIN_AAP_MAX))))
#endif /* HWA_PRX_BUILD */
#else
#if defined(HWA_PRX_BUILD)
#define HWA_PP_PAGEIN_IS_RX_CMD(_cmd)					\
	(((_cmd) == HWA_PP_PAGEIN_RXP_CMD) ||				\
	((_cmd) == HWA_PP_PAGEIN_PAIRRXP_CMD))
#else
#define HWA_PP_PAGEIN_IS_RX_CMD(_cmd)		((_cmd) == HWA_PP_PAGEIN_RXP_CMD)
#endif /* HWA_PRX_BUILD */
#endif /* HWA_MLO_BUILD */

// Request and *Response PAGEOUT CMD = REQ|RSP types
typedef enum hwa_pp_pageout_cmd
{
	HWA_PP_PAGEOUT_PKTLIST_NR       =  0, // Transmit TxLfrags: *NoResponse
	HWA_PP_PAGEOUT_PKTLIST_WR       =  1, // Transmit TxLfrags: *w/Response
	HWA_PP_PAGEOUT_PKTLOCAL         =  2, // Transmit local TxLfrag+buffer
	/* B0 */
	HWA_PP_PAGEOUT_HDBM_PKTLIST_NR  =  3, // Transmit TxLfrags in HDBM directly: *NoResponse
	HWA_PP_PAGEOUT_HDBM_PKTLIST_WR  =  4, // Transmit TxLfrags in HDBM directly: *W/Response
	/* Bulk LD Notification */
	HWA_PP_PAGEOUT_PKTLIST_DEFER_WR =  5, // Create HWA_LD_DEFER_TABLE: *W/Response
	HWA_PP_PAGEOUT_PKTLIST_COMMIT_WR =  6, // Commit LDs of User Queues: *W/Response
	HWA_PP_PAGEOUT_PKTLIST_UPDATE_WR =  7, // Update LDs of User Queues: *W/Response
	/* PUQ Notification  */
	HWA_PP_PAGEOUT_WRITE_ACCESS_NR  =  8, // Release-in-Progress notification: *NoResponse
	HWA_PP_PAGEOUT_CMD_MAX
} hwa_pp_pageout_cmd_t;

// Request and *Response PAGEMGR CMD = REQ|RSP types
typedef enum hwa_pp_pagemgr_cmd
{
	HWA_PP_PAGEMGR_ALLOC_RX         =  0, // Allocate RxLfrag
	HWA_PP_PAGEMGR_ALLOC_RX_RPH     =  1, // Allocate RxLfrag w/ RxPostHost
	HWA_PP_PAGEMGR_ALLOC_TX         =  2, // Allocate TxLfrag
	HWA_PP_PAGEMGR_FREE_RX          =  3, // **Deallocate RxLfrag. No RSP
	HWA_PP_PAGEMGR_FREE_TX          =  4, // **Deallocate TxLfrag. No RSP
	HWA_PP_PAGEMGR_FREE_RPH         =  5, // **Deallocate RxPostHostInfo
	HWA_PP_PAGEMGR_PUSH             =  6, // DMA out Lfrag, free Dngl entry
	HWA_PP_PAGEMGR_PULL             =  7, // Allocate and DMA in Lfrag
	HWA_PP_PAGEMGR_FREE_D11B        =  8, // **Deallocate D11B Pkt MapId. No RSP
	/* B0 */
	HWA_PP_PAGEMGR_FREE_HDBM        =  9, // **Deallocate HDBM Pkt MapId only. No RSP
	HWA_PP_PAGEMGR_FREE_DDBM        =  10, // **Deallocate DDBM Pkt MapId only. No RSP
	HWA_PP_PAGEMGR_FREE_DDBM_LINK   =  11, // **Deallocate DDBM Pkt PktList only. No RSP
	HWA_PP_PAGEMGR_PUSH_PKTTAG      =  12, // PUSH pkttag part of Pkt
	HWA_PP_PAGEMGR_PULL_KPFL_LINK   =  13, // PULL and keep link ptr in final lfrag
	HWA_PP_PAGEMGR_PUSH_MPDU        =  14, // PUSH all txlbufs of a MPDU, similar to pageout
	HWA_PP_PAGEMGR_PULL_MPDU        =  15, // PULL all txlbufs of a MPDU, similar to pagein TXS
	/* HWPQP */
	HWA_PP_PAGEMGR_PQC_PUSH         =  16, // PAGEOUT a list of packets using specified PQC
	HWA_PP_PAGEMGR_PQC_JOIN         =  17, // Join two PQC-A and PQC-B, returning PQC-A
	HWA_PP_PAGEMGR_PQC_PULL         =  18, // PAGEIN a list of packets from a specified PQC
#if HWACONF_GE(136)
	/* PUQ in-place paging to PQP */
	HWA_PP_PAGEMGR_PUQ2PQC          =  19, // PUQ In-Place process to a specific PQC
	HWA_PP_PAGEMGR_PUQ2MGR          =  20, // Tx shadow information is put in PAGEMGR RSP
#endif
	HWA_PP_PAGEMGR_CMD_MAX
} hwa_pp_pagemgr_cmd_t;

#define HWA_PP_COMMAND_WORDS        4         // 4 x 32b words per command
#define HWA_PP_COMMAND_BYTES        (HWA_PP_COMMAND_WORDS * NBU32)

#define HWA_PP_CMD_NOT_INVALID      0
#define HWA_PP_CMD_INVALID          1
#define HWA_PP_CMD_NOT_TAGGED       0
#define HWA_PP_CMD_TAGGED           1

#define HWA_PP_CMD_TAG_1            HWA_PP_CMD_TAGGED
#define HWA_PP_CMD_TAG_2            2
#define HWA_PP_CMD_TAG_3            3
#define HWA_PP_CMD_TAG_4            4
#define HWA_PP_CMD_TAG_MAX          HWA_PP_CMD_TAG_4

// HWA_PP_PAGEIN REQUEST command layout
typedef struct hwa_pp_pagein_req {
	uint8  trans           : 7;               // value HWA_PP_PAGEIN_RXPROCESS
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 PAD;                               // padding
	uint32 PAD[3];                            // padding
} hwa_pp_pagein_req_t;

// HWA_PP_PAGEIN RESPONSE command layout
typedef struct hwa_pp_pagein_rsp {
	uint8  trans           : 7;               // value HWA_PP_PAGEIN_RXPROCESS
	uint8  invalid         : 1;               // invalid bit of rsp
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 PAD;                               // padding
	uint32 PAD[3];                            // padding
} hwa_pp_pagein_rsp_t;

// HWA_PP_PAGEIN_RXPROCESS REQUEST command layout
typedef struct hwa_pp_pagein_req_rxprocess {
	uint8  trans           : 7;               // value HWA_PP_PAGEIN_RXPROCESS
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 swar;                              // B0: SW WAR
	union {
		uint16 pkt_count;                     // requested number of packets
		uint16 page_count;                    // HWA2.4: requested number of pages
	};
	union {
		uint16 pkt_bound;                     // bound max pkts for pagein
		uint16 page_bound;                    // HWA2.4: bound max pages for pagein
	};
	uint32 PAD[2];                            // padding
} hwa_pp_pagein_req_rxprocess_t;

// HWA_PP_PAGEIN_RXPROCESS RESPONSE command layout
typedef struct hwa_pp_pagein_rsp_rxprocess {
	uint8  trans           : 7;               // value HWA_PP_PAGEIN_RXPROCESS
	uint8  invalid         : 1;               // invalid bit of rsp
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 swar;                              // B0: SW WAR
	union {
		uint16 pkt_count;                     // length of pktlist returned
		uint16 page_count;                    // HWA2.4: pages of pktlist returned
	};
	union {
		uint16 pkt_ready;                     // D11B ready, but no rxLfrag
		uint16 req_page_count;                // HWA2.4: page_count in request
	};
	uint32 pktlist_head;                      // pktlist head
	uint32 pktlist_tail;                      // pktlist tail
} hwa_pp_pagein_rsp_rxprocess_t;

#define	HWA_PP_PAGEIN_TXSTATUS_SWAR_INTERMEDIATE  0xC
#define	HWA_PP_PAGEIN_TXSTATUS_SWAR_MGMT_DDBM     0xD
#define	HWA_PP_PAGEIN_TXSTATUS_SWAR_FLAGS_SHIFT   0
#define	HWA_PP_PAGEIN_TXSTATUS_SWAR_FLAGS_MASK \
	(0xF << HWA_PP_PAGEIN_TXSTATUS_SWAR_FLAGS_SHIFT)
#define	HWA_PP_PAGEIN_TXSTATUS_SWAR_MLO_IDX_SHIFT 4
#define	HWA_PP_PAGEIN_TXSTATUS_SWAR_MLO_IDX_MASK \
	(0xF << HWA_PP_PAGEIN_TXSTATUS_SWAR_MLO_IDX_SHIFT)

// HWA_PP_PAGEIN_TXSTATUS REQUEST command layout
typedef struct hwa_pp_pagein_req_txstatus {
	uint8  trans           : 7;               // value HWA_PP_PAGEIN_TXSTATUS
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint8  fifo_idx;                          // TxFifo index(shadow list)
	uint8  swar;                              // B0: SW WAR
	uint16 mpdu_count;                        // MPDUs from shadow list
	uint16 PAD;                               // padding
	uint32 PAD[2];                            // padding
} hwa_pp_pagein_req_txstatus_t;

// HWA_PP_PAGEIN_TXSTATUS RESPONSE command layout
typedef struct hwa_pp_pagein_rsp_txstatus {
	uint8  trans           : 7;               // value HWA_PP_PAGEIN_TXSTATUS
	uint8  invalid         : 1;               // invalid bit of rsp
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint8  fifo_idx;                          // TxFifo index(shadow list)
	uint8  swar;                              // B0: SW WAR
	uint16 mpdu_count;                        // MPDUs from shadow list
	uint16 pkt_count;                         // length of pktlist returned
	uint32 pktlist_head;                      // pktlist head
	uint32 pktlist_tail;                      // pktlist tail
} hwa_pp_pagein_rsp_txstatus_t;

// HWA_PP_PAGEIN_TXPOST WITEMS form REQUEST command layout
// Note: OCTET form is not supported.
// value of command trans suggests whether a FlowRingContext Refresh is required
typedef struct hwa_pp_pagein_req_txpost {     // see hwa_txpost_schedcmd
	uint8  trans           : 7;               // value 2|4: OCTETS not supported
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 rd_idx;                            // flowring RD index
	uint32 transfer_count;                    // number of TxPosts witems
	uint32 flowring_id;                       // flowring(FRC) index
	uint32 PAD;                               // padding
} hwa_pp_pagein_req_txpost_t;

// HWA_PP_PAGEIN_TXPOST WITEMS form RESPONSE command layout
typedef struct hwa_pp_pagein_rsp_txpost {
	uint8  trans           : 7;               // value 2|4: OCTETS not supported
	uint8  invalid         : 1;               // invalid bit of rsp
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 pkt_count;                         // length of pktlist returned
	uint32 oct_count;                         // valid for OCTET count form
	uint32 pktlist_head;                      // pktlist head
	uint32 pktlist_tail;                      // pktlist tail
} hwa_pp_pagein_rsp_txpost_t;

#define HWA_PP_PAGEOUT_SWAR_FREE_LOCAL  0xE

// HWA_PP_PAGEOUT_PKTLIST_NR, HWA_PP_PAGEOUT_PKTLIST_WR REQUEST command layout
typedef struct hwa_pp_pageout_req_pktlist {
	uint8  trans           : 7;               // value 0, 1 : no/with response
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id;                          // closed REQ/RSP transaction
	uint8  fifo_idx;                          // TxFIFO index(shadow list)
	uint8  swar;                              // B0: SW WAR
	uint16 mpdu_count;                        // total mpdus in pktlist
	uint16 pkt_count;                         // total packets in pktlist
	uint32 pktlist_head;                      // pktlist head
	uint32 pktlist_tail;                      // pktlist tail
} hwa_pp_pageout_req_pktlist_t;

// HWA_PP_PAGEOUT_PKTLOCAL REQUEST command layout
typedef struct hwa_pp_pageout_req_pktlocal {
	uint8  trans           : 7;               // value HWA_PP_PAGEOUT_PKTLOCAL
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id;                          // closed REQ/RSP transaction
	uint8  fifo_idx;                          // TxFIFO index(shadow list)
	uint8  swar;                              // B0: SW WAR
	uint32 pkt_local;                         // ptr to local TxLfrag
	uint32 PAD[2];                            // padding
} hwa_pp_pageout_req_pktlocal_t;

// HWA_PP_PAGEOUT_PKTLIST RESPONSE command layout
typedef struct hwa_pp_pageout_rsp_pktlist {
	uint8  trans           : 7;               // value 1, 2
	uint8  invalid         : 1;               // invalid bit of rsp
	uint8  trans_id;                          // closed REQ/RSP transaction
	uint8  fifo_idx;                          // TxFIFO index(shadow list)
	uint8  swar;                              // B0: SW WAR
	uint16 mpdu_count;                        // aqm descriptors used
	uint16 total_txdma_desc;                  // txdma descriptors used
	uint32 pkt_local;                         // ptr to local TxLfrag
	uint16 PAD;                               // padding
	uint16 pkt_count;                         // B0: total packets in pktlist
} hwa_pp_pageout_rsp_pktlist_t;

// HWA_PP_PAGEOUT_WRITE_ACCESS_NR REQUEST command layout
typedef struct hwa_pp_pageout_wr_access {
	uint8  trans           : 7;               // value HWA_PP_PAGEOUT_PKTLOCAL
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id;                          // closed REQ/RSP transaction
	uint16 PAD;                               // padding
	uint32 reg_data;                          // register data
	uint32 reg_addr_lo;                       // Lower 32-bit address of register
	uint32 reg_addr_hi;                       // Higher 32-bit address of register
} hwa_pp_pageout_wr_access_t;

// HWA_PP_PAGEMGR_ALLOC(RX, RX_RPH, TX) REQUEST command layout
typedef struct hwa_pp_pagemgr_req_alloc {
	uint8  trans           : 7;               // value 0, 1, 2
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 pkt_count;                         // number of Lfrags
	uint32 swar;                              // B0: SW WAR
	uint32 PAD[2];                            // padding
} hwa_pp_pagemgr_req_alloc_t;

// HWA_PP_PAGEMGR_ALLOC(RX, RX_RPH, TX) RESPONSE command layout
typedef struct hwa_pp_pagemgr_rsp_alloc {
	uint8  trans           : 7;               // value 0, 1, 2
	uint8  invalid         : 1;               // invalid bit of rsp
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 pkt_count;                         // length of pktlist returned
	uint32 swar;                              // B0: SW WAR
	uint32 pktlist_head;                      // pktlist head
	uint32 pktlist_tail;                      // pktlist tail
} hwa_pp_pagemgr_rsp_alloc_t;

// HWA_PP_PAGEMGR_PUSH REQUEST command format
typedef struct hwa_pp_pagemgr_req_push {
	uint8  trans           : 7;               // value HWA_PP_PAGEMGR_PUSH = 6
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 pkt_count;                         // length of pktlist
	union {
		struct {
			uint16 PAD;                       // B0: pading
			uint16 swar;                      // B0: SW WAR
		};
		struct {
			uint16 mpdu_count;                // B0: PUSH_MPDU
			uint16 prev_pkt_mapid;            // B0: 0xFFFF is invalid
		};
	};
	uint32 pktlist_head;                      // pktlist head
	uint32 pktlist_tail;                      // pktlist tail
} hwa_pp_pagemgr_req_push_t;

// HWA_PP_PAGEMGR_PUSH RESPONSE command format
typedef struct hwa_pp_pagemgr_rsp_push {
	uint8  trans           : 7;               // value HWA_PP_PAGEMGR_PUSH = 6
	uint8  invalid         : 1;               // invalid bit of rsp
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 pkt_count;                         // length of pktlist
	uint16 pkt_mapid;                         // pkt_mapid of head packet
	union {
		uint16 swar;                          // B0: SW WAR
		uint16 mpdu_count;                    // B0: total mpdus in pktlist
	};
	uint32 pktlist_head;                      // pktlist head
	uint32 pktlist_tail;                      // pktlist tail
} hwa_pp_pagemgr_rsp_push_t;

// HWA_PP_PAGEMGR_PULL REQUEST command format
typedef struct hwa_pp_pagemgr_req_pull {
	uint8  trans           : 7;               // value HWA_PP_PAGEMGR_PULL = 7
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	union {
		uint16 pkt_count;                     // Ax: length of pktlist to pull
		uint16 mpdu_count;                    // B0: PULL_MPDU
	};
	uint16 pkt_mapid;                         // pkt_mapid of head packet
	uint16 swar;                              // B0: SW WAR
	uint32 PAD[2];                            // padding
} hwa_pp_pagemgr_req_pull_t;

// HWA_PP_PAGEMGR_PULL RESPONSE command format
typedef struct hwa_pp_pagemgr_rsp_pull {
	uint8  trans           : 7;               // value HWA_PP_PAGEMGR_PULL
	uint8  invalid         : 1;               // invalid bit of rsp
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 pkt_count;                         // length of pktlist returned
	union {
		uint16 PAD;                           // B0: padding
		uint16 mpdu_count;                    // B0: PULL_MPDU
	};
	uint16 swar;                              // B0: SW WAR
	uint32 pktlist_head;                      // pktlist head
	uint32 pktlist_tail;                      // pktlist tail
} hwa_pp_pagemgr_rsp_pull_t;

// HWA_PP_PAGEMGR_FREE(RX, TX) REQUEST command layout
typedef struct hwa_pp_freepkt_req {
	uint8  trans           : 7;               // value 3, 4
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id;                          // closed REQ/RSP transaction
	uint16 pkt_count;                         // length of pktlist
	uint32 PAD;                               // padding
	uint32 pktlist_head;                      // pktlist head
	uint32 pktlist_tail;                      // pktlist tail
} hwa_pp_freepkt_req_t;

// HWA_PP_PAGEMGR_FREE_RPH REQUEST command layout
typedef struct hwa_pp_freerph_req {
	uint8  trans           : 7;               // value 5
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id;                          // closed REQ/RSP transaction
	uint16 host_datalen;                      // *fixed system wide
	uint32 host_pktid;                        // 32b host pkt id
	dma64addr_t data_buf_haddr64;             // 64 bit host data buffer addr
} hwa_pp_freerph_req_t;

// HWA_PP_PAGEMGR_FREE_D11B REQUEST command layout
typedef struct hwa_pp_freed11_req {
	uint8  trans           : 7;               // value 8
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id;                          // closed REQ/RSP transaction
	uint16 pkt_mapid;                         // index of packet in Host BM
	uint32 host_pktid;                        // 32b host pkt id
	dma64addr_t data_buf_haddr64;             // 64 bit host data buffer addr
} hwa_pp_freed11_req_t;

// HWA_PP_PAGEMGR_FREE(DDBM, HDBM)  REQUEST command layout
typedef struct hwa_pp_freedbm_req {
	uint8  trans           : 7;               // value 8
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id;                          // closed REQ/RSP transaction
	uint16 pkt_count;                         // length of pkt_mapid to free
	uint16 pkt_mapid[6];                      // index of packet in Host/Dongle BM
} hwa_pp_freedbm_req_t;

#ifdef HWA_PKTPGR_PSPL_USE_PQP
#define HWA_PP_FIFO2PQCID(fifo)      ((fifo) + PQP_REQ_MAX)
#define HWA_PP_HPKTQSYNC_PQCID       (HWA_TX_FIFOS + PQP_REQ_MAX)
#define HWA_PP_PCIEDEV_D2H_TXS_PQCID (HWA_PP_HPKTQSYNC_PQCID + 1)
#define HWA_PP_RXCPL_RCH_PQCID       (HWA_PP_PCIEDEV_D2H_TXS_PQCID + 1)
#else
#define HWA_PP_FIFO2PQCID(fifo)      (fifo)
#define HWA_PP_HPKTQSYNC_PQCID       (0)
#define HWA_PP_PCIEDEV_D2H_TXS_PQCID (0)
#define HWA_PP_RXCPL_RCH_PQCID       (0)
#endif

// A 1bit MODE(M) flag is used to specify "PREPEND = 1b0" or "APPEND=1b1"
#define HWA_PP_PQC_PREPEND      0
#define HWA_PP_PQC_APPEND       1

// 4 registers indexed by bits 30, 31 "Sz" field in the PQC push/pull req/rsp Transaction.
// Each register specifies the Size of each Lbuf in the packet list to be paged out.
#define HWA_PP_PQC_LBUF_SIZE0   0
#define HWA_PP_PQC_LBUF_SIZE1   1
#define HWA_PP_PQC_LBUF_SIZE2   2
#define HWA_PP_PQC_LBUF_SIZE3   3

// Max entries support in Power Save Packet Queue Context(PQC)
#define HWA_PP_PQC_TABLE_MAX    4096

// HWA_PP_PAGEMGR_PQC_PUSH REQUEST command format
typedef struct hwa_pp_pagemgr_req_pqc_push {
	uint8  trans           : 7;               // value HWA_PP_PAGEMGR_PQC_PUSH = 16
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 pqc_id          : 12;              // PQC ID
	uint16 PAD             : 1;               // padding
	uint16 mode            : 1;               // Mode flag
	uint16 sz              : 2;               // PQC_LBUF_PAGEOUT_SIZE
	uint16 mpdu_count;                        // length of pktlist
	uint16 pkt_count;                         // total packet count of pktlist
	uint32 pktlist_head;                      // pktlist head
	uint32 pktlist_tail;                      // pktlist tail
} hwa_pp_pagemgr_req_pqc_push_t;

// HWA_PP_PAGEMGR_PQC_PUSH RESPONSE command format
typedef struct hwa_pp_pagemgr_rsp_pqc_push {
	uint8  trans           : 7;               // value HWA_PP_PAGEMGR_PQC_PUSH = 16
	uint8  invalid         : 1;               // invalid bit of rsq
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 pqc_id          : 12;              // PQC ID
	uint16 PAD             : 1;               // padding
	uint16 mode            : 1;               // Mode flag
	uint16 sz              : 2;               // PQC_LBUF_PAGEOUT_SIZE
	uint16 mpdu_count;                        // length of pktlist
	uint16 pkt_count;                         // total packet count of pktlist
	uint16 pktlist_head_mapid;                // pktlist head
	uint16 PAD;				  // padding
	uint16 pktlist_tail_mapid;                // pktlist tail
	uint16 PAD;				  // padding
} hwa_pp_pagemgr_rsp_pqc_push_t;

// HWA_PP_PAGEMGR_PQC_JOIN REQUEST command format
typedef struct hwa_pp_pagemgr_req_pqc_join {
	uint8  trans           : 7;               // value HWA_PP_PAGEMGR_PQC_JOIN = 17
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 PAD             : 13;              // padding
	uint16 mode            : 1;               // Mode flag
	uint16 PAD             : 2;               // padding
	uint16 pqc_A;                             // PQC A
	uint16 pqc_B;                             // PQC B
	uint32 PAD[2];				  // padding
} hwa_pp_pagemgr_req_pqc_join_t;

// HWA_PP_PAGEMGR_PQC_JOIN RESPONSE command format
typedef struct hwa_pp_pagemgr_rsp_pqc_join {
	uint8  trans           : 7;               // value HWA_PP_PAGEMGR_PQC_JOIN = 17
	uint8  invalid         : 1;               // invalid bit of rsq
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 pqc_A           : 12;              // PQC A ID
	uint16 PAD             : 1;               // padding
	uint16 mode            : 1;               // Mode flag
	uint16 PAD             : 2;               // padding
	uint16 mpdu_count;                        // length of pktlist
	uint16 pkt_count;                         // total packet count of pktlist
	uint32 PAD[2];				  // padding
} hwa_pp_pagemgr_rsp_pqc_join_t;

// HWA_PP_PAGEMGR_PQC_PULL REQUEST command format
typedef struct hwa_pp_pagemgr_req_pqc_pull {
	uint8  trans           : 7;               // value HWA_PP_PAGEMGR_PQC_PULL = 18
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	union {
		struct {
			uint16 pqc_id : 12;       // PQC ID
			uint16 PAD    : 2;        // padding
			uint16 sz     : 2;        // PQC_LBUF_PAGEOUT_SIZE
		};
		uint16 pqc_id_ctx;
	};
	uint16 mpdu_count;                        // length of pktlist
	uint16 PAD;                               // padding
	uint32 PAD[2];				  // padding
} hwa_pp_pagemgr_req_pqc_pull_t;

// HWA_PP_PAGEMGR_PQC_PULL RESPONSE command format
typedef struct hwa_pp_pagemgr_rsp_pqc_pull {
	uint8  trans           : 7;               // value HWA_PP_PAGEMGR_PQC_PULL = 18
	uint8  invalid         : 1;               // invalid bit of rsq
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 pqc_id          : 12;              // PQC ID
	uint16 PAD             : 2;               // padding
	uint16 sz              : 2;               // PQC_LBUF_PAGEOUT_SIZE
	uint16 mpdu_count;                        // length of pktlist
	uint16 pkt_count;                         // total packet count of pktlist
	uint32 pktlist_head;                      // pktlist head
	uint32 pktlist_tail;                      // pktlist tail
} hwa_pp_pagemgr_rsp_pqc_pull_t;

// Definition of operation parameter used in HWA_PP_PAGEMGR_PUQ2PQC request
// Bit0 of operation parameter: 1'b1: clear TX SLAB FIFO ; 1'b0: no action.
// Bit1 of operation parameter: 1'b1: clear Tx Shadow; 1'b0: no action.
// Bit2 of operation parameter: 1'b1: clear TXFIFO context; 1'b0: no action.
// Bit3 of operation parameter: 1'b1: update two PQC STATSTIC counters; 1'b0: no action.
// Bit4 ~ bit15 : reserved.
#define HWA_PP_PUQ2PQC_CLR_TX_SLAB        BCM_BIT(0)
#define HWA_PP_PUQ2PQC_CLR_TX_SHADOW      BCM_BIT(1)
#define HWA_PP_PUQ2PQC_CLR_TX_FIFO_CTX    BCM_BIT(2)
#define HWA_PP_PUQ2PQC_UPD_PQC_STATISTIC  BCM_BIT(3)
#define HWA_PP_PUQ2PQC_OPER_PARA_DEF \
	(HWA_PP_PUQ2PQC_CLR_TX_SLAB | \
	HWA_PP_PUQ2PQC_CLR_TX_SHADOW | \
	HWA_PP_PUQ2PQC_UPD_PQC_STATISTIC)

// HWA_PP_PAGEMGR_PUQ2PQC REQUEST command format
typedef struct hwa_pp_pagemgr_req_puq2pqc {
	uint8  trans           : 7;               // value HWA_PP_PAGEMGR_PUQ2PQC = 19
	uint8  invalid         : 1;               // invalid bit of req
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 pqc_id          : 12;              // PQC ID
	uint16 PAD             : 1;               // padding
	uint16 mode            : 1;               // Mode flag
	uint16 sz              : 2;               // PQC_LBUF_PAGEOUT_SIZE
	uint16 puq_num;                           // puq number
	uint16 PAD;                               // padding
	uint16 PAD;                               // padding
	uint16 oper_para;                         // Operation parameter
	uint32 PAD;                               // padding
} hwa_pp_pagemgr_req_puq2pqc_t;

// HWA_PP_PAGEMGR_PUQ2PQC RESPONSE command format
typedef struct hwa_pp_pagemgr_rsp_puq2pqc {
	uint8  trans           : 7;               // value HWA_PP_PAGEMGR_PUQ2PQC = 19
	uint8  invalid         : 1;               // invalid bit of rsq
	uint8  trans_id        : 7;               // closed REQ/RSP transaction
	uint8  tagged          : 1;               // special tagged REQ transaction
	uint16 pqc_id          : 12;              // PQC ID
	uint16 PAD             : 1;               // padding
	uint16 mode            : 1;               // Mode flag
	uint16 sz              : 2;               // PQC_LBUF_PAGEOUT_SIZE
	uint16 mpdu_count;                        // length of pktlist
	uint16 pkt_count;                         // total packet count of pktlist
	uint16 pktlist_head_mapid;                // pktlist head mapid
	uint16 oper_para;			  // Operation parameter
	uint16 pktlist_tail_mapid;                // pktlist tail mapid
	uint16 PAD;                               // padding
} hwa_pp_pagemgr_rsp_puq2pqc_t;

#define HWA_PP_TRANS(trans, tag) \
	(((trans) & HWA_PP_CMD_TRANS_MASK) | BCM_SBF((tag), HWA_PP_CMD_TAGGED))
#define HWA_PP_TRANS_TAGGED(trans) \
	HWA_PP_TRANS(trans, HWA_PP_CMD_TAGGED)

#define HWA_PP_CMD_TRANS_MASK       0x7F
#define HWA_PP_CMD_INVALID_SHIFT    7
#define HWA_PP_CMD_INVALID_MASK     (0x1 << HWA_PP_CMD_INVALID_SHIFT)
#define HWA_PP_CMD_TAGGED_SHIFT     7
#define HWA_PP_CMD_TAGGED_MASK      (0x1 << HWA_PP_CMD_TAGGED_SHIFT)
#define HWA_PP_CMD_TRANS_ID_MASK    0x7F
#define HWA_PP_CMD_TRANS            0         // trans cmd in u8[0]
#define HWA_PP_CMD_TRANS_ID         1         // trans_id in u8[1]
#define HWA_PP_CMD_CONS_ALL         0xFF      // Consume all pp cmd
#define HWA_PP_PKT_MAPID_INVALID    0xFFFF    // Invalid pkt_mapid

// Collection of all Packet Pager Commands
typedef union hwa_pp_cmd
{
	uint8   u8[HWA_PP_COMMAND_BYTES];         // 16 Bytes
	uint32 u32[HWA_PP_COMMAND_WORDS];         //  4 Words

	// PAGEIN Req/Rsp
	hwa_pp_pagein_req_t             pagein_req;
	hwa_pp_pagein_rsp_t             pagein_rsp;

	// PAGEIN Interface
	hwa_pp_pagein_req_rxprocess_t   pagein_req_rxprocess;
	hwa_pp_pagein_rsp_rxprocess_t   pagein_rsp_rxprocess;

	hwa_pp_pagein_req_txstatus_t    pagein_req_txstatus;
	hwa_pp_pagein_rsp_txstatus_t    pagein_rsp_txstatus;

	hwa_pp_pagein_req_txpost_t      pagein_req_txpost;
	hwa_pp_pagein_rsp_txpost_t      pagein_rsp_txpost;

	// PAGEOUT Interface
	hwa_pp_pageout_req_pktlist_t    pageout_req_pktlist;
	hwa_pp_pageout_req_pktlocal_t   pageout_req_pktlocal;
	hwa_pp_pageout_rsp_pktlist_t    pageout_rsp_pktlist;
	hwa_pp_pageout_wr_access_t      pageout_wr_access;

	// PAGEMGR Interface
	hwa_pp_pagemgr_req_alloc_t      pagemgr_req_alloc;
	hwa_pp_pagemgr_rsp_alloc_t      pagemgr_rsp_alloc;

	hwa_pp_pagemgr_req_push_t       pagemgr_req_push;
	hwa_pp_pagemgr_rsp_push_t       pagemgr_rsp_push;

	hwa_pp_pagemgr_req_pull_t       pagemgr_req_pull;
	hwa_pp_pagemgr_rsp_pull_t       pagemgr_rsp_pull;

	// Misc Free Pkt Interface: (RX and Tx)
	hwa_pp_freepkt_req_t            freepkt_req; // no response

	// Misc Free RPH or D11 Interface:
	hwa_pp_freerph_req_t            freerph_req; // no response
	hwa_pp_freed11_req_t            freed11_req; // no response

	hwa_pp_pagemgr_req_pqc_push_t	pagemgr_req_pqc_push;
	hwa_pp_pagemgr_rsp_pqc_push_t	pagemgr_rsp_pqc_push;

	hwa_pp_pagemgr_req_pqc_join_t	pagemgr_req_pqc_join;
	hwa_pp_pagemgr_rsp_pqc_join_t	pagemgr_rsp_pqc_join;

	hwa_pp_pagemgr_req_pqc_pull_t	pagemgr_req_pqc_pull;
	hwa_pp_pagemgr_rsp_pqc_pull_t	pagemgr_rsp_pqc_pull;

	hwa_pp_pagemgr_req_puq2pqc_t	pagemgr_req_puq2pqc;
	hwa_pp_pagemgr_rsp_puq2pqc_t	pagemgr_rsp_puq2pqc;

} hwa_pp_cmd_t;

#include <hnd_pp_lbuf.h>

// Pre allocate lbuf.
#ifdef HWA_PKTPGR_PQP
#define HWA_PP_TXLBUFPOOL_LEN_RSV     1 // reserved txlbufpool size
#else
#define HWA_PP_TXLBUFPOOL_LEN_RSV     0 // reserved txlbufpool size
#endif
#define HWA_PP_TXLBUFPOOL_LEN_MAX     (8 + HWA_PP_TXLBUFPOOL_LEN_RSV) // max txlbufpool size
#define HWA_PP_RXLBUFPOOL_LEN_MAX     8 // max rxlbufpool size
#define HWA_PP_PQPLBUFPOOL_LEN_MAX   64 // max pqplbufpool size
// HNDPQP: Auto-refill threshold for HWA_PP_PAGEMGR_ALLOC_TX reequest
#define HWA_PP_PQPLBUFPOOL_THRESHOLD 32 // auto-refill threshold

typedef struct hwa_pp_lbufpool
{
	hwa_pp_lbuf_t *pkt_head;
	hwa_pp_lbuf_t *pkt_tail;
	uint16 avail;    // number of packets in pool's free list
	uint16 n_pkts;   // number of packets managed by pool
	uint16 max_pkts; // maximum number of queued packets
	uint8  trans_id; // closed REQ/RSP transaction
	bool   use_resv_pool; // Using reserved pool to refill
} hwa_pp_lbufpool_t,
	hwa_pp_rxlbufpool_t, hwa_pp_txlbufpool_t, hwa_pp_pqplbufpool_t;

#define HWA_COUNT_INC(c, n) ((c) += (n))
#define HWA_COUNT_DEC(c, n) ((c) -= (n)) // Can be negative
#define HWA_COUNT_LWM(c, l) ({if ((c) < l) (l) = (c);})
#define HWA_COUNT_HWM(c, h) ({if ((c) > h) (h) = (c);})

#if defined(DDBM_ACCOUNTING_DISABLE)
#define HWA_DDBM_COUNT_INC(c, n)    HWA_NOOP
#define HWA_DDBM_COUNT_DEC(c, n)    HWA_NOOP
#define HWA_DDBM_COUNT_LWM(c, l)    HWA_NOOP
#define HWA_DDBM_COUNT_HWM(c, l)    HWA_NOOP
#else
#define HWA_DDBM_COUNT_INC(c, n)    HWA_COUNT_INC(c, n)
#define HWA_DDBM_COUNT_DEC(c, n)    HWA_COUNT_DEC(c, n)
#define HWA_DDBM_COUNT_LWM(c, l)    HWA_COUNT_LWM(c, l)
#define HWA_DDBM_COUNT_HWM(c, h)    HWA_COUNT_HWM(c, h)
#endif

/* Packet Queue Context (PQC) */
typedef struct hwa_pp_pqc
{
	uint16 hbm_pkt_cnt;                   // Number of TxLfrags offloaded to PP::HBM
	uint16 hbm_mpdu_count;                // Number of MPDUs offloaded to PP::HBM
	uint16 hbm_pktid_head;                // PP::HBM::PKTID for head packet in offloaded queue
	uint16 hbm_pktid_tail;                // PP::HBM::PKTID for tail packet in offloaded queue
} hwa_pp_pqc_t;

typedef struct hwa_pp_hdbm_pktq
{
	hwa_pp_pqc_t pqc;
	uint8  last_epoch;                    // last Epoch used for partial reclaim
	uint8  flip_epoch;                    // flip Epoch used for partial reclaim
#ifdef HWA_PKTPGR_HPKTQ_EPOCH_AUDIT
	uint8  audit_epoch;                   // Epoch used for audit
	void * audit_scb;                     // scb used for audit
#endif
} hwa_pp_hdbm_pktq_t;

/* PGI Rx packet accounting */
typedef struct hwa_pp_pgi_rxpkt
{
	int16 req;                            // Counter of pagein rx request
	int16 req_hwm;                        // High water mark of pagein rx request
	int16 in_transit;                     // Counter of pagein rx packet
	int16 in_transit_hwm;                 // High water mark of pagein rx packet
} hwa_pp_pgi_rxpkt_t;

#ifdef HWA_MLO_BUILD
#define HWA_MLO_EXPR(expr)          expr
#else  /* !HWA_MLO_BUILD */
#define HWA_MLO_EXPR(expr)          HWA_NONE
#endif /* !HWA_MLO_BUILD */

// HWA2.4 PairRxLfrag for 8-in-2 RxLfrag
#if defined(HWA_PRX_BUILD)
#define HWA_PRX_EXPR(expr)          expr
#else
#define HWA_PRX_EXPR(expr)          HWA_NONE
#endif /* HWA_PRX_BUILD */

// HWA2.5 MPDURxLfrag for 16-in-3 RxLfrag
#if defined(HWA_MRX_BUILD)
#define HWA_MRX_EXPR(expr)          expr
#else
#define HWA_MRX_EXPR(expr)          HWA_NONE
#endif /* HWA_MRX_BUILD */

#endif /* _HWA_DEFS_H */
