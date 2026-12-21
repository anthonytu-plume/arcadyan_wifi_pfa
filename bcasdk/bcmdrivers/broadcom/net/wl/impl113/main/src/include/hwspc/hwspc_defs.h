/*
 * HWSPC (HWA-4.0) definitions.
 *
 * HWSPC AXI memory resident structures extracted from DV UVM scripts.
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
 * $Id: $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 */

#ifndef _HWSPC_DEFS_H
#define _HWSPC_DEFS_H

#include <typedefs.h>
#include <bcmdefs.h>
#include <siutils.h>
#include <d11.h>

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC Miscellaneous compile primitives and defines
 * -----------------------------------------------------------------------------
 */

// #define HWSPCDBG

#ifdef HWSPCDBG
#define HWSPC_DEBUG_BUILD               3       // Debug/Verbosity level
#else
#define HWSPC_DEBUG_BUILD               1       // Debug/Verbosity level
#endif

#define HWSPC_STATS_BUILD                       // Enable HWSPC statistics
#define HWSPC_D3_BUILD                          // Build HWSPC D3 Facing blocks
#define HWSPC_D11_BUILD                         // Build HWSPC D11 Facing Blocks

#define HWSPC_DPC_BUILD

#ifdef HWSPC_D3_BUILD                           // ## BUS Facing
#if defined(BCMHWSPC3AB) || defined(BCMHWSPC3A)
#define HWSPC_TXPOST_BUILD                      // 3a BUS Facing TxPost Ring
#endif
#ifdef BCMHWSPC2B
#define HWSPC_RXCPLE_BUILD                      // 2b BUS Facing RxCpl Ring
#endif
#ifdef BCMHWSPC4B
#define HWSPC_TXCPLE_BUILD                      // 4b BUS Facing TxCpl Ring
#endif
#endif /* HWSPC_D3_BUILD */

#if defined(HWSPC_RXCPLE_BUILD) || defined(HWSPC_TXCPLE_BUILD)
#define HWSPC_CPLENG_BUILD                      // *b BUS Facing Rx|Tx Cpl Ring
#endif /* HWSPC_RXCPLE_BUILD || HWSPC_TXCPLE_BUILD */

#ifdef HWSPC_D11_BUILD                          // ## D11 Facing
#if defined(BCMHWSPC3AB) || defined(BCMHWSPC3B)
#define HWSPC_TXFIFO_BUILD                      // 3b D11 Facing TxDMA AQM/FIFO
#endif

// 1a and 1b enable together, HWSPC_RXPATH_BUILD
#ifdef BCMHWSPC1AB
#define HWSPC_RXPATH_BUILD                      // 1ab D11 Facing RxProcess
#endif
#endif /* HWSPC_D11_BUILD */

// MLO related
#if defined(WL_MLO) && !defined(BCMMLC)
#error "MLO needs MLC to be defined"
#endif /* WL_MLO && ! BCMMLC */

/* Unlike HWA with FD, there is no PAIRRXLFRAG or MPDURXLFRAG in HWSPC.
 * The SplitRx FIFOs are 1-to-1 mapping with one single buffer. However, MAC
 * Facing SPC_IN Responses should support 8-in-1 LDR WKB format and 16-in-1
 * LDR+FTE WKBs in 6721A0.
 */

// SW defined IDs, no significance to HW. Used in per block/ring reporting
/*
 * For D11BDEST, SW only allocates the ring buffer, HWSPC maintains the rd/wr
 * indices itself (H2H).
 * RxPost WI ring is a Host-to-Device (H2D) ring
 * RxCompletion and TxCompletion are D2H rings
 */
#define HWSPC_RING_S2H                  (1)
#define HWSPC_RING_H2S                  (2)
#define HWSPC_RING_H2H                  (3)
#define HWSPC_RING_H2D                  (4)
#define HWSPC_RING_D2H                  (5)

#define HWSPC_RXPOST_ID                 (1)
#define HWSPC_RXFILL_ID                 (2)
#define HWSPC_RXDATA_ID                 (3)
#define HWSPC_RXCPLE_ID                 (4)
#define HWSPC_TXPOST_ID                 (5)
#define HWSPC_TXFIFO_ID                 (6)
#define HWSPC_TXCPLE_ID                 (7)

#define HWSPC_RCNCMT_ID                 (8) /* aka RXCPLE_NOCOMMIT */
#define HWSPC_TCNCMT_ID                 (9) /* aka TXCPLE_NOCOMMIT */

#define HWSPC_SPC_ID                    (10)
#define HWSPC_SOUP_ID			(11)

#define HWSPC_BLOCK_ID_BGN              (HWSPC_RXPOST_ID)
#define HWSPC_BLOCK_ID_END              (HWSPC_TCNCMT_ID + 1)
#define HWSPC_BLOCK_ID_TOT              (HWSPC_BLOCK_ID_END - HWSPC_BLOCK_ID_BGN)
// bits 1..9 set = 0x3FE
#define HWSPC_BLOCK_ID_ALL_MASK		\
	(((1u << HWSPC_BLOCK_ID_END) - 1u) & ~((1u << HWSPC_BLOCK_ID_BGN) - 1u))

// RxPath Blocks: 1AB, 2A
#define HWSPC_BLOCK_ID_RXPATH_MASK	\
	(BCM_SBIT(HWSPC_RXPOST_ID) | BCM_SBIT(HWSPC_RXFILL_ID) | BCM_SBIT(HWSPC_RXDATA_ID))

// D3 Blocks: 3A, 2B, 4B
#define HWSPC_BLOCK_ID_D3_MASK		\
	(BCM_SBIT(HWSPC_TXPOST_ID) | BCM_SBIT(HWSPC_RXCPLE_ID) | BCM_SBIT(HWSPC_RCNCMT_ID) | \
	 BCM_SBIT(HWSPC_TXCPLE_ID) | BCM_SBIT(HWSPC_TCNCMT_ID))

// D11 Blocks: 1AB, 2A, 3B
#define HWSPC_BLOCK_ID_D11_MASK		\
	(HWSPC_BLOCK_ID_RXPATH_MASK | BCM_SBIT(HWSPC_TXFIFO_ID))

#define HWSPC_RXPOST_ID_SHIFT            HWSPC_RXPOST_ID
#define HWSPC_RXPOST_ID_MASK             (0x1u << HWSPC_RXPOST_ID_SHIFT)
#define HWSPC_RXFILL_ID_SHIFT            HWSPC_RXFILL_ID
#define HWSPC_RXFILL_ID_MASK             (0x1u << HWSPC_RXFILL_ID_SHIFT)
#define HWSPC_RXDATA_ID_SHIFT            HWSPC_RXDATA_ID
#define HWSPC_RXDATA_ID_MASK             (0x1u << HWSPC_RXDATA_ID_SHIFT)
#define HWSPC_RXCPLE_ID_SHIFT            HWSPC_RXCPLE_ID
#define HWSPC_RXCPLE_ID_MASK             (0x1u << HWSPC_RXCPLE_ID_SHIFT)
#define HWSPC_TXPOST_ID_SHIFT            HWSPC_TXPOST_ID
#define HWSPC_TXPOST_ID_MASK             (0x1u << HWSPC_TXPOST_ID_SHIFT)
#define HWSPC_TXFIFO_ID_SHIFT            HWSPC_TXFIFO_ID
#define HWSPC_TXFIFO_ID_MASK             (0x1u << HWSPC_TXFIFO_ID_SHIFT)
#define HWSPC_TXCPLE_ID_SHIFT            HWSPC_TXCPLE_ID
#define HWSPC_TXCPLE_ID_MASK             (0x1u << HWSPC_TXCPLE_ID_SHIFT)
#define HWSPC_RCNCMT_ID_SHIFT            HWSPC_RCNCMT_ID
#define HWSPC_RCNCMT_ID_MASK             (0x1u << HWSPC_RCNCMT_ID_SHIFT)
#define HWSPC_TCNCMT_ID_SHIFT            HWSPC_TCNCMT_ID
#define HWSPC_TCNCMT_ID_MASK             (0x1u << HWSPC_TCNCMT_ID_SHIFT)

#define HWSPC_NONE
#define HWSPC_NOOP                      do { /* noop */ } while (0)
#define HWSPC_FAILURE                   (-1)
#define HWSPC_SUCCESS                   (0)
#define HWSPC_INVALID                   (~0)

// Embed D3 Facing declarations, expressions and code
#if defined(HWSPC_D3_BUILD)
#define HWSPC_D3_EXPR(expr)             expr
#define NO_HWSPC_D3_EXPR(expr)          HWSPC_NONE
#else /* !HWSPC_D3_BUILD */
#define HWSPC_D3_EXPR(expr)             HWSPC_NONE
#define NO_HWSPC_D3_EXPR(expr)          expr
#endif /* !HWSPC_D3_BUILD */

#if defined(HWSPC_D11_BUILD)
#define HWSPC_D11_EXPR(expr)            expr
#define NO_HWSPC_D11_EXPR(expr)         HWSPC_NONE
#else /* !HWSPC_D11_BUILD */
#define HWSPC_D11_EXPR(expr)            HWSPC_NONE
#define NO_HWSPC_D11_EXPR(expr)         expr
#endif /* !HWSPC_D11_BUILD */

#ifdef HWSPC_DPC_BUILD
#define HWSPC_DPC_EXPR(expr)            expr
#else  /* !HWSPC_DPC_BUILD */
#define HWSPC_DPC_EXPR(expr)            HWSPC_NONE
#endif /* !HWSPC_DPC_BUILD */

typedef uintptr hwspc_mem_addr_t;

#ifdef BCMDMA64OSL
#define HWSPC_PTR2HIADDR(PTR) \
({ \
	uint32 hiaddr; \
	hiaddr = (uint32)((uint64)(uintptr)(PTR) >> 32); \
	hiaddr; \
})
#else /* ! BCMDMA64OSL */
#define HWSPC_PTR2HIADDR(PTR)		(0x00000000)
#endif /* ! BCMDMA64OSL */

#define HWSPC_PTR2UINT(PTR)             ((uintptr)(PTR))
/* NOTE: All second arguments to the macro HWSPC_UINT2PTR must be
 *       valid 64 bit values on 64 bit platforms.
 */
#define HWSPC_UINT2PTR(TYPE, UINTPTR)   ((TYPE*)(UINTPTR))

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC Statistics Support
 * -----------------------------------------------------------------------------
 */
#if defined(HWSPC_STATS_BUILD)
#define HWSPC_STATS_EXPR(expr)          expr
#else  /* ! HWSPC_STATS_BUILD */
#define HWSPC_STATS_EXPR(expr)          HWSPC_NONE
#endif /* ! HWSPC_STATS_BUILD */

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC Debug Support
 * -----------------------------------------------------------------------------
 */
#define HWSPC_PRINT                     printf
#define HWSPC_BPRINT(b, fmt, ...) ((b) ? \
	bcm_bprintf(b, fmt, ##__VA_ARGS__) : \
	HWSPC_PRINT(fmt, ##__VA_ARGS__))

/* debug/trace */
extern uint32 hwspc_msg_level;
#define HWSPC_ERROR_VAL                 0x00000001
#define HWSPC_DEBUG_VAL                 0x00000002
#define HWSPC_INFO_VAL                  0x00000004

/* specific bring up debug */
extern uint32 hwspc_dbg;
#define HWSPC_DBG_1A                    0x00000001
#define HWSPC_DBG_1B                    0x00000002
#define HWSPC_DBG_2A                    0x00000004
#define HWSPC_DBG_2B                    0x00000008
#define HWSPC_DBG_3A                    0x00000010
#define HWSPC_DBG_3B                    0x00000020
#define HWSPC_DBG_4B                    0x00000080
#define HWSPC_DBG_SPCIN                 0x00000100
#define HWSPC_DBG_SPCOUT                0x00000200
#define HWSPC_DBG_SOUP                  0x00000400

#define HWSPC_DBG_RXPOST                HWSPC_DBG_1A
#define HWSPC_DBG_RXFILL                HWSPC_DBG_1B
#define HWSPC_DBG_RXDATA                HWSPC_DBG_2A
#define HWSPC_DBG_RXCPLE                HWSPC_DBG_2B
#define HWSPC_DBG_TXPOST                HWSPC_DBG_3A
#define HWSPC_DBG_TXFIFO                HWSPC_DBG_3B
#define HWSPC_DBG_TXCPLE                HWSPC_DBG_4B

#if defined(BCMDBG) || defined(HWSPC_DUMP)
extern uint32 hwspc_pktdump_level;
#define HWSPC_PKTDUMP_TXPOST            0x00000001
#define HWSPC_PKTDUMP_TXFIFO            0x00000002
#define HWSPC_PKTDUMP_RXDATA            0x00000004
#define HWSPC_PKTDUMP_TXPOST_RAW        0x00010000
#define HWSPC_PKTDUMP_TXFIFO_RAW        0x00020000
#define HWSPC_PKTDUMP_RXDATA_RAW        0x00040000
#endif /* BCMDBG | HWSPC_DUMP */

#if defined(BCMDBG) || defined(HWSPC_DUMP)
/* debug/trace */
#define HWSPC_ERROR(args) \
	do {if (hwspc_msg_level & HWSPC_ERROR_VAL) HWSPC_PRINT args;} while (0)
#define HWSPC_DEBUG(args) \
	do {if (hwspc_msg_level & HWSPC_DEBUG_VAL) HWSPC_PRINT args;} while (0)
#define HWSPC_INFO(args) \
	do {if (hwspc_msg_level & HWSPC_INFO_VAL) HWSPC_PRINT args;} while (0)
/* specific HWSPC bring up debug */
#define HWSPC_SPC_DBG(module, args...) \
	do {if (hwspc_dbg & module) HWSPC_DEBUG((args));} while (0)
#define HWSPC_SPC_DBG_EXPR(expr)        expr
#else /* !BCMDBG && !HWSPC_DUMP */
/* debug/trace */
#define HWSPC_ERROR(args)               HWSPC_NOOP
#define HWSPC_DEBUG(args)               HWSPC_NOOP
#define HWSPC_INFO(args)                HWSPC_NOOP
/* specific HWSPC bring up debug */
#define HWSPC_SPC_DBG(module, args...)  HWSPC_NOOP
#define HWSPC_SPC_DBG_EXPR(expr)        HWSPC_NONE
#endif /* !BCMDBG && !HWSPC_DUMP */

// Let ASSERT macro to control HWSPC_ASSERT
#define HWSPC_ASSERT(expr)              ASSERT(expr)

// Debug level 1: Enable warnings
#if (HWSPC_DEBUG_BUILD >= 1)
#define HWSPC_WARN(args)                HWSPC_PRINT args
#else  /* HWSPC_DEBUG_BUILD < 1 */
#define HWSPC_WARN(args)                HWSPC_NOOP
#endif /* HWSPC_DEBUG_BUILD < 1 */

// Debug level 2: Enable Tracing, HWSPC Register and Memory Accesses
#if (HWSPC_DEBUG_BUILD >= 2)
#define HWSPC_TRACE(args)               HWSPC_PRINT args
#define HWSPC_DBGREG(args)              HWSPC_PRINT args
#else  /* HWSPC_DEBUG_BUILD < 2 */
#define HWSPC_TRACE(args)               HWSPC_NOOP
#define HWSPC_DBGREG(args)              HWSPC_NOOP
#endif /* HWSPC_DEBUG_BUILD < 2 */

// Debug level 3: Verbose packet tracing
#if (HWSPC_DEBUG_BUILD >= 3)
#define HWSPC_FTRACE(blk)               HWSPC_PRINT("HWSPC %s %s\n", blk, __FUNCTION__)
#define HWSPC_DEBUG_EXPR(expr)          expr
#else  /* HWSPC_DEBUG_BUILD < 3 */
#define HWSPC_FTRACE(blk)               HWSPC_NOOP
#define HWSPC_DEBUG_EXPR(expr)          HWSPC_NONE
#endif /* HWSPC_DEBUG_BUILD < 3 */

// WL debug level
#if (HWSPC_DEBUG_BUILD >= 2) || defined(BCMDBG) || 0 || defined(WLTEST) || \
	defined(BCMDBG_AMPDU) || defined(HWSPC_DUMP)
#define HWSPC_BCMDBG_EXPR(expr)         expr
#else
#define HWSPC_BCMDBG_EXPR(expr)         HWSPC_NONE
#endif

// Packet dump for bring up debug.
#if defined(HWSPC_DUMP)
#define HWSPC_PKTDUMP_EXPR(expr)        expr
#else
#define HWSPC_PKTDUMP_EXPR(expr)        HWSPC_NONE
#endif

// HWSPC prefixes used in debug printing
#define HWSPC00                 "HWSPC00 Common:"   // Common/TOP/DMA/BM/...
#define HWSPCde                 "HWSPC00 DMAEng:"   // HWSPC Internal DMA Engines
#define HWSPCin                 "HWSPC00 In:"       // HWSPC In RQST/RESP Interface
#define HWSPCout                "HWSPC00 Out:"      // HWSPC Out RQST/RESP Interface
#define HWSPCspc                "HWSPC00 SPC:"      // HWSPC RQST/RESP Interface
#define HWSPCsoup               "HWSPC00 SOUP:"     // HWSPC SOUP framework

#define HWSPC1a                 "HWSPC1a RxPOST:"   // BUS Facing RxPost Ring
#define HWSPC3a                 "HWSPC3a TxPOST:"   // BUS Facing TxPost Ring
#define HWSPC2b                 "HWSPC2b RxCPLE:"   // BUS Facing RxCpl Engine
#define HWSPC4b                 "HWSPC4b TxCPLE:"   // BUS Facing TxCpl Engine

#define HWSPC2n                 "HWSPC2n RxNCMT:"   // BUS Facing RxCpl NoCOMMIT
#define HWSPC4n                 "HWSPC4n TxNCMT:"   // BUS Facing TxCpl NoCOMMIT

#define HWSPC1x                 "HWSPC1x RxPATH:"   // 1a and 1b common paths
#define HWSPCce                 "HWSPC*b CPLENG:"   // BUS Facing Rx/Tx Cpl Ring

#define HWSPC1b                 "HWSPC1b RxFILL:"   // MAC Facing RxFill FIFO
#define HWSPC2a                 "HWSPC2a RxDATA:"   // MAC Facing RxData
#define HWSPC3b                 "HWSPC3b TxFIFO:"   // MAC Facing TxDMA AQM/FIFO

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC Address Mapping
 *
 * Use <addr,sz> tuples for columns APB, IDM, AXI.
 *
 * Rev  Chipset   APB Register      AXI MNI           AXI Memory
 * ---  --------  ----------------  ----------------  ----------------
 * 138  6721 Ax   <0x28042000,8KB>  <0x28208000,4KB>  <0x28100000,1MB>
 *                <0x68042000,8KB>  <0x28224000,4KB>  <0x68100000,1MB>
 *
 * 139	6775 Ax
 * -----------------------------------------------------------------------------
 */

// HWA AXI Memory Region
#define HWSPC_AXI_BASE_ADDR_BUSTYPE_PCIE		0x28100000
#define HWSPC_AXI_BASE_ADDR_BUSTYPE_SI			0x90500000

#define HWSPC_AXI_REGION_SZ           0x000fffff    // 1 MByte

// HWSPC1a block memory offsets in AXI memory space
// To support 5 Rx cores, RxPost memory was increased to 4 kbytes.
#define HWSPC_AXI_RXPOST_MEMORY                 0x00030000

// HWSPC3b block memory offsets in AXI memory space
// Size_16k or Size_4k
//#define HWSPC_AXI_TXFIFO_OVFLWQS                0x00028000

// Size_16k or Size_4k
#define HWSPC_AXI_TXFIFO_TXFIFOS                0x0002c000

// D11B AXI internal memory size used for HWSPC1b
// 64k, only used for d11b1 and each RX core use 16k
#define HWSPC_AXI_D11BINT_MEMORY(corerev)       0x00080000
#define HWSPC_AXI_D11BINT_MEMORY_SIZE(corerev)  0x4000
#define HWSPC_D11B_LOCAL_MEM_SIZE(corerev)      512

#define HWSPC_TX_CORES                1
#define HWSPC_TX_FIFOS                NFIFO_TX_MAX  // Number of AQM and TxFIFOs

// Total interfaces supported 16 = [0..15]. ifid = 16 used as override in LUTs
#define HWSPC_INTERFACES_TOT          16          // Maximum number of interfaces
#define HWSPC_INTERFACES_MAX          (HWSPC_INTERFACES_TOT + 1)

// How many local memory we want to use.
#define HWSPC_RXPOST_LOCAL_MEM_SIZE   (4096)
// 256 = 4096 / 16B: total number of RxPost WIs that fit in the local memory
#define HWSPC_RXPOST_LOCAL_WORKITEMS  256

// 1 TxCpl + 1 RxCpl
#define HWSPC_CPLENG_QUEUES_MAX       2

// HWSPC internal FASTDMA channels
#define HWSPC_FASTDMA_CHANNEL0        0     // HWSPC internal FASTDMA channel0
#define HWSPC_FASTDMA_CHANNEL1        1     // HWSPC internal FASTDMA channel1
#define HWSPC_FASTDMA_CHANNEL2        2     // HWSPC internal FASTDMA channel2
#define HWSPC_FASTDMA_CHANNEL3        3     // HWSPC internal FASTDMA channel3
#define HWSPC_FASTDMA_CHANNEL4        4     // HWSPC internal FASTDMA channel4
#define HWSPC_FASTDMA_CHANNEL5        5     // HWSPC internal FASTDMA channel5
#define HWSPC_FASTDMA_CHANNEL6        6     // HWSPC internal FASTDMA channel6
#define HWSPC_FASTDMA_CHANNEL7        7     // HWSPC internal FASTDMA channel7
#define HWSPC_FASTDMA_CHANNEL8        8     // HWSPC internal FASTDMA channel8
#define HWSPC_FASTDMA_CHANNEL9        9     // HWSPC internal FASTDMA channel9
#define HWSPC_FASTDMA_CHANNEL10       10    // HWSPC internal FASTDMA channel10
#define HWSPC_FASTDMA_CHANNEL11       11    // HWSPC internal FASTDMA channel11
#define HWSPC_FASTDMA_CHANNEL12       12    // HWSPC internal FASTDMA channel12

#define HWSPC_FASTDMA_CHANNELS_MAX    13

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC Register Access in APB space. All accesses are 32bit wide.
 * -----------------------------------------------------------------------------
 *
 * Usage example: reference hwspc_regs_t in hwspc_regs.h
 *
 *   my_val = HWSPC_RD_REG_NAME(hwspc_dev, HWSPC00, hwspc_dev->regs, top, hwspchwcap2);
 *
 *   HWSPC_WR_REG_NAME(hwspc_dev, HWSPC3a, hwspc_dev->regs, tx, fw_cmdq_base_addr, (uint32)addr);
 *
 * -----------------------------------------------------------------------------
 */
typedef volatile uint32 *hwspc_reg_addr_t; // 32bit or 64bit address

#define HWSPC_RREG32_OSL(DEV, a) \
	({STATIC_ASSERT(sizeof(*(a)) == sizeof(uint32)); R_REG(NULL, (a));})

#define HWSPC_WREG32_OSL(DEV, a, v) \
	({STATIC_ASSERT(sizeof(*(a)) == sizeof(uint32)); W_REG(NULL, (a), (v));})

#define HWSPC_RREG16_OSL(a) \
	({STATIC_ASSERT(sizeof(*(a)) == sizeof(uint16)); R_REG(NULL, (a));})

#define HWSPC_WREG16_OSL(a, v) \
	({STATIC_ASSERT(sizeof(*(a)) == sizeof(uint16)); W_REG(NULL, (a), (v));})

#define HWSPC_RD_REG_NAME(DEV, HWSPC_NAME, HWSPC_REGS, STRUCT, MEMBER) \
({ \
	uint32 _val32; \
	STATIC_ASSERT(sizeof((HWSPC_REGS)->STRUCT.MEMBER) == sizeof(uint32)); \
	_val32 = HWSPC_RREG32_OSL(DEV, &((HWSPC_REGS)->STRUCT.MEMBER)); \
	HWSPC_DBGREG(("HWSPC %s RD_REG[%p] val32<0x%08x,%u> %s::%s\n", HWSPC_NAME, \
		&(HWSPC_REGS)->STRUCT.MEMBER, _val32, _val32, #STRUCT, #MEMBER)); \
	_val32; \
})

#define HWSPC_RD_REG_ADDR(DEV, HWSPC_NAME, HWSPC_REG_ADDR) \
({ \
	uint32 __val32; \
	__val32 = HWSPC_RREG32_OSL(DEV, (volatile uint32 *)(HWSPC_REG_ADDR)); \
	HWSPC_DBGREG(("HWSPC %s RD_REG[%p] val32<0x%08x,%u> %s\n", \
		HWSPC_NAME, (HWSPC_REG_ADDR), __val32, __val32, #HWSPC_REG_ADDR)); \
	__val32; \
})

#define HWSPC_RD_REG16_ADDR(HWSPC_NAME, HWSPC_REG_ADDR) \
({ \
	uint16 _val16; \
	_val16 = HWSPC_RREG16_OSL((volatile uint16 *)(HWSPC_REG_ADDR)); \
	HWSPC_DBGREG(("HWSPC %s RD_REG[%p] val16<0x%08x,%u> %s\n", \
		HWSPC_NAME, (HWSPC_REG_ADDR), _val16, _val16, #HWSPC_REG_ADDR)); \
	_val16; \
})

#define HWSPC_WR_REG_NAME(DEV, HWSPC_NAME, HWSPC_REGS, STRUCT, MEMBER, VAL32) \
({ \
	HWSPC_DBGREG(("HWSPC %s WR_REG[%p] val32<0x%08x,%u> %s::%s\n", HWSPC_NAME, \
		&(HWSPC_REGS)->STRUCT.MEMBER, (VAL32), (VAL32), #STRUCT, #MEMBER)); \
	HWSPC_WREG32_OSL((DEV), &(HWSPC_REGS)->STRUCT.MEMBER, (VAL32)); \
})

#define HWSPC_WR_REG_ADDR(DEV, HWSPC_NAME, HWSPC_REG_ADDR, VAL32) \
({ \
	HWSPC_DBGREG(("HWSPC %s WR_REG[%p] val32<0x%08x,%u> %s\n", \
		HWSPC_NAME, (HWSPC_REG_ADDR), (VAL32), (VAL32), #HWSPC_REG_ADDR)); \
	HWSPC_WREG32_OSL((DEV), (volatile uint32 *)(HWSPC_REG_ADDR), (uint32)(VAL32)); \
})

#define HWSPC_UPD_REG_ADDR(DEV, HWSPC_NAME, HWSPC_REG_ADDR, VAL32, UPD) \
({ \
	uint32 reg32_val; \
	reg32_val = HWSPC_RD_REG_ADDR((DEV), (HWSPC_NAME), (HWSPC_REG_ADDR)); \
	reg32_val &= ~(UPD##_MASK); \
	reg32_val |= ((VAL32) & (UPD##_MASK)); \
	HWSPC_WR_REG_ADDR((DEV), (HWSPC_NAME), (HWSPC_REG_ADDR), reg32_val); \
})

#define HWSPC_WR_REG16_NAME(HWSPC_NAME, HWSPC_REGS, STRUCT, MEMBER, VAL16) \
({ \
	HWSPC_DBGREG(("HWSPC %s WR_REG[%p] val16<0x%08x,%u> %s::%s\n", HWSPC_NAME, \
		&(HWSPC_REGS)->STRUCT.MEMBER, (VAL16), (VAL16), #STRUCT, #MEMBER)); \
	HWSPC_WREG16_OSL(&(HWSPC_REGS)->STRUCT.MEMBER, (VAL16)); \
})

#define HWSPC_WR_REG16_ADDR(HWSPC_NAME, HWSPC_REG_ADDR, VAL16) \
({ \
	HWSPC_DBGREG(("HWSPC %s WR_REG[%p] val16<0x%08x,%u> %s\n", \
		HWSPC_NAME, (HWSPC_REG_ADDR), (VAL16), (VAL16), #HWSPC_REG_ADDR)); \
	W_REG(NULL, (volatile uint16 *)(HWSPC_REG_ADDR), (uint16)(VAL16)); \
	HWSPC_WREG16_OSL((volatile uint16 *)(HWSPC_REG_ADDR), (uint16)(VAL16)); \
})

#define HWSPC_UPD_REG16_ADDR(HWSPC_NAME, HWSPC_REG_ADDR, VAL16, UPD) \
({ \
	uint16 reg16_val; \
	reg16_val = HWSPC_RD_REG16_ADDR((HWSPC_NAME), (HWSPC_REG_ADDR)); \
	reg16_val &= ~(UPD##_MASK); \
	reg16_val |= ((VAL16) & (UPD##_MASK)); \
	HWSPC_WR_REG16_ADDR((HWSPC_NAME), (HWSPC_REG_ADDR), reg16_val); \
})

// No debug trace - for use in dump functions
#define HWSPC_RD_REG(DEV, HWSPC_REG_ADDR) \
	HWSPC_RREG32_OSL((DEV), (volatile uint32 *)(HWSPC_REG_ADDR))
#define HWSPC_WR_REG(DEV, HWSPC_REG_ADDR, VAL32) \
	HWSPC_WREG32_OSL((DEV), (volatile uint32 *)(HWSPC_REG_ADDR), (VAL32))

#define _HWSPC_PR_REG(BUF, REGS, STRUCT, MEMBER) \
({ \
	uint32 _val32 = HWSPC_RD_REG(dev, &(REGS)->STRUCT.MEMBER); \
	uintptr off = (uintptr)(&(REGS)->STRUCT.MEMBER) \
	              - (uintptr)(&(REGS)->STRUCT); \
	HWSPC_BPRINT(BUF, "\t0x%04x [0x%08x, %10u] %s\n", \
		 (int)off, _val32, _val32, #MEMBER); \
	_val32; \
})
/* Default variants read from dev->regs (physical register base) */
#define HWSPC_PR_REG(STRUCT, MEMBER)      _HWSPC_PR_REG(NULL, dev->regs, STRUCT, MEMBER)
#define HWSPC_BPR_REG(b, s, m)            _HWSPC_PR_REG(b, dev->regs, s, m)
/* Block-specific variant: pass an explicit register base (e.g. blk->blk_regs) */
#define HWSPC_BPR_BLK_REG(b, regs, s, m) _HWSPC_PR_REG(b, regs, s, m)

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC Memory Access in AXI space. All accesses are 32bit wide.
 * -----------------------------------------------------------------------------
 *
 * Usage example:
 *    Write an entire hwspc_txpost_flow into AXI flow_lut_mem index 10
 *
 *    HWSPC_WR_MEM32(HWSPC3a, hwspc_txpost_flow_t, &hwspc_txpost->flow_addr[10], &flow);
 *
 * -----------------------------------------------------------------------------
 */

#define HWSPC_RD_MEM32(HWSPC_NAME, STRUCT, HWSPC_MEM, SYS_MEM) \
({ \
	int i; \
	volatile uint32 *src_p = HWSPC_UINT2PTR(uint32, HWSPC_MEM); \
	uint32 *dst_p = (uint32 *)(SYS_MEM); \
	for (i = 0; i < sizeof(STRUCT) / NBU32; i++) { \
		*(dst_p + i) = *(src_p + i); /* AXI Access  */ \
		HWSPC_DBGREG(("HWSPC %s RD_MEM[%p]<0x%08x> val32<0x%08x,%u> %s[%d]\n", HWSPC_NAME, \
			dst_p + i, *(dst_p + i), *(src_p + i), *(src_p + i), #STRUCT, i)); \
	} \
})

#define HWSPC_WR_MEM32(HWSPC_NAME, STRUCT, HWSPC_MEM, SYS_MEM) \
({ \
	int i; \
	uint32 *src_p = (uint32 *)(SYS_MEM); \
	volatile uint32 *dst_p = HWSPC_UINT2PTR(uint32, HWSPC_MEM); \
	for (i = 0; i < sizeof(STRUCT) / NBU32; i++) { \
		*(dst_p + i) = *(src_p + i); /* AXI Access */ \
		HWSPC_DBGREG(("HWSPC %s WR_MEM[%p] val32<0x%08x,%u> %s[%d]\n", HWSPC_NAME, \
			dst_p + i, *(src_p + i), *(src_p + i), #STRUCT, i)); \
	} \
})

#define HWSPC_RD_MEM16(HWSPC_NAME, STRUCT, HWSPC_MEM, SYS_MEM) \
({ \
	int i; \
	volatile uint16 *src_p = HWSPC_UINT2PTR(uint16, HWSPC_MEM); \
	uint16 *dst_p = (uint16 *)(SYS_MEM); \
	for (i = 0; i < sizeof(STRUCT) / sizeof(uint16); i++) { \
		*(dst_p + i) = *(src_p + i); /* AXI Access */ \
		HWSPC_DBGREG(("HWSPC %s RD_MEM[%p] val16<0x%04x,%u> %s[%d]\n", HWSPC_NAME, \
			dst_p + i, *(src_p + i), *(src_p + i), #STRUCT, i)); \
	} \
})

#define HWSPC_WR_MEM16(HWSPC_NAME, STRUCT, HWSPC_MEM, SYS_MEM) \
({ \
	int i; \
	uint16 *src_p = (uint16 *)(SYS_MEM); \
	volatile uint16 *dst_p = HWSPC_UINT2PTR(uint16, HWSPC_MEM); \
	for (i = 0; i < sizeof(STRUCT) / sizeof(uint16); i++) { \
		*(dst_p + i) = *(src_p + i); /* AXI Access */ \
		HWSPC_DBGREG(("HWSPC %s WR_MEM[%p] val16<0x%04x,%u> %s[%d]\n", HWSPC_NAME, \
			dst_p + i, *(src_p + i), *(src_p + i), #STRUCT, i)); \
	} \
})

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC SW driver defines and structures
 * SW driver stuff common to multiple blocks, eg HWSPC DMA, BM, etc goes here.
 * -----------------------------------------------------------------------------
 */
#define HWSPC_BLOCK_STATISTICS_WORDS    32          // per block 32 max 32b statistics
#define HWSPC_BLOCK_STATISTICS_BYTES    (HWSPC_BLOCK_STATISTICS_WORDS * NBU32)

typedef enum hwspc_stats_set_index
{
	HWSPC_STATS_RXPOST_CORE0        =  0,
	HWSPC_STATS_RXPOST_CORE1        =  1,
	HWSPC_STATS_CPLENG_COMMON       =  2,
	HWSPC_STATS_CPLENG_RING         =  3,       // indices  3 .. 12, for 10 rings
	HWSPC_STATS_CPLENG_RING_LAST    = 12,
	HWSPC_STATS_TXDMA               = 13,
	HWSPC_STATS_TXSTS_CORE0         = 14,
	HWSPC_STATS_TXSTS_CORE1         = 15,
	HWSPC_STATS_TXPOST_COMMON       = 16,
	HWSPC_STATS_RXPOST_CORE2        = 17,
	HWSPC_STATS_RXPOST_CORE3        = 18,
	HWSPC_STATS_RXPOST_CORE4        = 19,
	HWSPC_STATS_RXPAGEIN_CORE0      = 20,
	HWSPC_STATS_RXPAGEIN_CORE1      = 21,
	HWSPC_STATS_RXPAGEIN_CORE2      = 22,
	HWSPC_STATS_RXPAGEIN_CORE3      = 23,
	HWSPC_STATS_RXPAGEIN_CORE4      = 24,
	HWSPC_STATS_ALLOCRPH_CORE0      = 25,
	HWSPC_STATS_TXPOST_RING         = 33,       // indices 33 .. 64, for 32 rings
	HWSPC_STATS_TXPOST_RING_LAST    = HWSPC_STATS_TXPOST_RING + 31,
	HWSPC_STATS_SET_INDEX_MAX       = HWSPC_STATS_TXPOST_RING_LAST + 1
} hwspc_stats_set_index_t;

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC MISC data - wkbuff_t::ctrlhw fields (hw_misc[0,1,2,3])
 * -----------------------------------------------------------------------------
 */

typedef union hwspc_wkb_ctrlhw {
	uint8		hw_misc[4];

	struct {        /* Uplink: WLAN to LAN HWSPC metadata */
		/* Ingress HW (WLAN HWA1b/2a) hw_misc[0,1,phone2,3] */
		uint32		filtermap_or32;		/* OR_FRAGS FILTERMAP */
		uint16		pktclass_or16;		/* OR_FRAGS PKTCLASS */
		uint16		errflags_idx16;		/* By frag_idx ERRFLAGS */
		uint16		rxstatus_mrxs0;		/* RxStatus.MRXS0 */
		uint16		ucstatus_mrxs1;		/* UC Status.MRXS1 */
		uint16		ucstatus_mrxs2;		/* UC Status.MRXS2 */
		uint16		ucstatus_mrxs3;		/* UC Status.MRXS3 */
	} rxfifo;

	struct {	/* Downlink: LAN to WLAN HWSPC metadata */
		/* Egress HW (WLAN HWA3b) hw_misc[0,1] */
		uint8		num_desc;		/* Descs used for PDU */
		uint8		LLCSNAP_ins_flags;	/* MAC TX LLC offload */
		uint16		amsdu_total_len;	/* Total len of PDU */
		uint32		txdma_flags;		/* TxFIFO dma flags */
		uint32		hw_misc_2;		/* Not Used */
		uint32		hw_misc_3;		/* Not Used */
	} txfifo;

	struct {	/* Downlink: LAN to WLAN HWSPC metadata */
		/* Ingress HW (CNP HWA3a) hw_misc[0,1,2,3] */
		uint16		meta_data;		/* TxPost WI metadata */
		uint16		flowring_rdidx;		/* rdidx of LDR WI */
		uint32		etype_match_bmap32;	/* ethtype filter match bitmap */
		uint32		flowid_info;		/* WI override, info, flowid */
		uint8		special_bmap8;		/* WI special bit of frags */
		uint8		hw_misc_3_u8[3];	/* Not Used */
	} txpost;

	union {
		struct {	/* Egress HW (WLAN HWA2b) hw_misc[0] */
			uint8		flags[8];	/* 802.3|802.11|RCH */
			uint32		hw_misc_2;	/* Not Used */
			uint32		hw_misc_3;	/* Not Used */
		} rx;
		struct {	/* Egress HW (WLAN HWA4b) hw_misc[0,1,2] */
			uint8		flags[8];	/* cwi 8b55..63 */
			uint16		flow_ring_id;	/* cwi::flow_ring_id */
			uint16		hw_misc_2_u16;	/* Not Used */
			uint32		hw_misc_3;	/* Not Used */
		} tx;
	} cple;
} hwspc_wkb_ctrlhw_t;

STATIC_ASSERT(sizeof(hwspc_wkb_ctrlhw_t) == WKB_CTRLHW_BYTES);

#define HWSPC_WKB_CTRLHW(pkt)     ((hwspc_wkb_ctrlhw_t *)(PNBUFF_2_WKBUFF(pkt))->ctrlhw_u8)

// txfifo hw_misc fields
#define HWSPCPKTNDESC(p)                ((uint8_t)(HWSPC_WKB_CTRLHW(p)->txfifo.num_desc))
#define HWSPCPKTSETNDESC(p, val)        (HWSPC_WKB_CTRLHW(p)->txfifo.num_desc = (val))
#define HWSPCPKTMACLLCINSFLAGS(p)       ((uint8_t)(HWSPC_WKB_CTRLHW(p)->txfifo.LLCSNAP_ins_flags))
#define HWSPCPKTSETMACLLCINSFLAGS(p, val) (HWSPC_WKB_CTRLHW(p)->txfifo.LLCSNAP_ins_flags = (val))
#define HWSPCPKTAMSDUTLEN(p)            ((uint16_t)(HWSPC_WKB_CTRLHW(p)->txfifo.amsdu_total_len))
#define HWSPCPKTSETAMSDUTLEN(p, len)    (HWSPC_WKB_CTRLHW(p)->txfifo.amsdu_total_len = (len))
#define HWSPCPKTTXDMAFLAGS(p)           ((uint32_t)(HWSPC_WKB_CTRLHW(p)->txfifo.txdma_flags))
#define HWSPCPKTSETTXDMAFLAGS(p, flags) (HWSPC_WKB_CTRLHW(p)->txfifo.txdma_flags = (flags))

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC RxPATH functionality common to HWSPC1a and HWSPC1b, and HWSPC2a
 * -----------------------------------------------------------------------------
 */
#if defined(HWSPC_RXPATH_BUILD)
#define HWSPC_RXPATH_EXPR(expr)         expr
#define HWSPC_RXPOST_EXPR(expr)         expr
#define HWSPC_RXFILL_EXPR(expr)         expr

// HWSPC1b provides sequence of RxBufIndices posted to MAC Rx FIFO0 / FIFO1
#define HWSPC_RXFILL_RXFIFO_WORDS     4
#define HWSPC_RXFILL_RXFIFO_BYTES     (HWSPC_RXFILL_RXFIFO_WORDS * NBU32)

#define HWSPC_RXFILL_RXFIFO_RINGIDX_MASK	0xFFF	// 12-bits

typedef union hwspc_rxfill_rxfifo       // aka D11BDEST H2S Interface
{
	uint8   u8[HWSPC_RXFILL_RXFIFO_BYTES];  //  16 Bytes
	uint32 u32[HWSPC_RXFILL_RXFIFO_WORDS];  //  4 Words

	struct {
		uint16 PAD;                         // +----- word#0
		uint16 ringidx	: 12;
		uint16 PAD	: 4;
		uint32 host_pktid;                  // +----- word#1
		dma_addr64_t data_buf_paddr64;      // +----- word#2 word#3
	};
} hwspc_rxfill_rxfifo_t;

// 1a and 1b block level common statistics
typedef union hwspc_rxpath_stats
{
	struct {
		uint32 num_rxpost_wi;           // RxPost workitems fetched
		uint32 num_rxpost_dma;          // RxPost mem2mem DMAs performed
		uint32 num_fifo_descr;          // FIFO descr created
		uint16 num_fifo_empty;          // FIFO queues empty occurrences
		uint16 num_stalls_d11b;         // H2S d11b index ring full
		uint16 num_stalls_bm;           // Rx BM depleted occurrences
		//uint16 num_stalls_dma;          // H2D mem2mem DMA busy
		//uint32 num_d2h_rd_upd;          // D2H RD doorbell INTs generated
		uint16 num_d11b_allocs;         // Rx BM allocations
		uint16 num_d11b_frees;          // Rx BM de-allocations
		uint16 dur_bm_empty;            // duation BM depleted
		uint16 dur_dma_busy;            // duration DMA busy
	};
	uint32 u32[HWSPC_BLOCK_STATISTICS_WORDS];
} hwspc_rxpath_stats_t;

#else  /* ! HWSPC_RXPATH_BUILD */
#define HWSPC_RXPATH_EXPR(expr)         HWSPC_NONE
#define HWSPC_RXPOST_EXPR(expr)         HWSPC_NONE
#define HWSPC_RXFILL_EXPR(expr)         HWSPC_NONE
#endif /* ! HWSPC_RXPATH_BUILD */

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC3a TxPost Block
 * -----------------------------------------------------------------------------
 */
#if defined(HWSPC_TXPOST_BUILD)
#define HWSPC_TXPOST_EXPR(expr)         expr

// IPv4 and IPv6 EtherTypes
#define HWSPC_TXPOST_ETHTYPE_IPV4       0x0800
#define HWSPC_TXPOST_ETHTYPE_IPV6       0x86dd

// flow_id is 16-bit in HWSPC
#define HWSPC_TXPOST_FLOWID_MASK        0xffff
#define HWSPC_TXPOST_FLOWID_NULL        0x0000
#define HWSPC_TXPOST_FLOWID_INVALID     0xffff

// Max Tx Flowrings: (8 TID x 64 STAs) + (1 BCMC per 16 BSS)
#define HWSPC_TXPOST_FLOWRINGS_MAX      BCMPCIE_GET_MAX_TX_FLOWS

// TxPost Flowring's "ring_id" start from ring_id = 2 ref. bcmpcie.h
#define HWSPC_TXPOST_FLOWRINGID_2_FRCID(ring_id) \
({ \
	uint32 u32_frc_id = ((ring_id) - BCMPCIE_H2D_COMMON_MSGRINGS); \
	HWSPC_ASSERT(u32_frc_id < HWSPC_TXPOST_FLOWRINGS_MAX); \
	u32_frc_id; \
})

#define HWSPC_TXPOST_FRCID_2_FLOWRINGID(frc_id) \
({ \
	HWSPC_ASSERT(frc_id < HWSPC_TXPOST_FLOWRINGS_MAX); \
	((frc_id) + BCMPCIE_H2D_COMMON_MSGRINGS); \
})

#define HWSPC_TXPOST_MEM_ADDR_W         8
// Depth of TxPost HWSPC local memory to be programmed in terms of words [8 bytes]
// and total depth should be integral multiple of number of work items and should
// be less than or equal to 768 [256 WIs]
// 768 words Local memory for 256 WIs [24B, 3 words]
#define HWSPC_TXPOST_LOCAL_WORKITEMS    256         // 256 = 768 / 3
#define HWSPC_TXPOST_WORKITEM_SIZE      24          // WIs 24B, 3 words
#define HWSPC_TXPOST_LOCAL_MEM_DEPTH \
	((HWSPC_TXPOST_LOCAL_WORKITEMS * HWSPC_TXPOST_WORKITEM_SIZE) \
	/ HWSPC_TXPOST_MEM_ADDR_W)

#define HWSPC_TXPOST_DMA_MAX_TH		128
#else  /* ! HWSPC_TXPOST_BUILD */
#define HWSPC_TXPOST_EXPR(expr)         HWSPC_NONE
#endif /* ! HWSPC_TXPOST_BUILD */

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC3b TxFIFO Block
 * -----------------------------------------------------------------------------
 */
#if defined(HWSPC_TXFIFO_BUILD)
#define HWSPC_TXFIFO_EXPR(expr)         expr

// Bits in txfifo.txdma_flags
#define HWSPC_TXFIFO_TXDMA_FLAGS_COHERENT_SHIFT     0
#define HWSPC_TXFIFO_TXDMA_FLAGS_COHERENT_MASK \
	(0x1 << HWSPC_TXFIFO_TXDMA_FLAGS_COHERENT_SHIFT)
#define HWSPC_TXFIFO_TXDMA_FLAGS_NOTPCIE_SHIFT      1
#define HWSPC_TXFIFO_TXDMA_FLAGS_NOTPCIE_MASK \
	(0x1 << HWSPC_TXFIFO_TXDMA_FLAGS_NOTPCIE_SHIFT)
#define HWSPC_TXFIFO_TXDMA_FLAGS_AC_SHIFT           2
#define HWSPC_TXFIFO_TXDMA_FLAGS_AC_MASK \
	(0x3 << HWSPC_TXFIFO_TXDMA_FLAGS_AC_SHIFT)
#define HWSPC_TXFIFO_TXDMA_FLAGS_LAST_SHIFT         4
#define HWSPC_TXFIFO_TXDMA_FLAGS_LAST_MASK \
	(0x1 << HWSPC_TXFIFO_TXDMA_FLAGS_LAST_SHIFT)
#define HWSPC_TXFIFO_TXDMA_FLAGS_INTONCOMP_SHIFT    6
#define HWSPC_TXFIFO_TXDMA_FLAGS_INTONCOMP_MASK \
	(0x1 << HWSPC_TXFIFO_TXDMA_FLAGS_INTONCOMP_SHIFT)
#define HWSPC_TXFIFO_TXDMA_FLAGS_TXDTYPE_SHIFT      7
#define HWSPC_TXFIFO_TXDMA_FLAGS_TXDTYPE_MASK \
	(0x1 << HWSPC_TXFIFO_TXDMA_FLAGS_TXDTYPE_SHIFT)
#define HWSPC_TXFIFO_TXDMA_FLAGS_EPOCH_SHIFT        8
#define HWSPC_TXFIFO_TXDMA_FLAGS_EPOCH_MASK \
	(0x3 << HWSPC_TXFIFO_TXDMA_FLAGS_EPOCH_SHIFT)
#define HWSPC_TXFIFO_TXDMA_FLAGS_FRAMETYPE_SHIFT   10
#define HWSPC_TXFIFO_TXDMA_FLAGS_FRAMETYPE_MASK \
	(0x3 << HWSPC_TXFIFO_TXDMA_FLAGS_FRAMETYPE_SHIFT)
#define HWSPC_TXFIFO_TXDMA_FLAGS_FRAG_SHIFT        12
#define HWSPC_TXFIFO_TXDMA_FLAGS_FRAG_MASK \
	(0x1 << HWSPC_TXFIFO_TXDMA_FLAGS_FRAG_SHIFT)
#define HWSPC_TXFIFO_TXDMA_FLAGS_SOFTBITS_SHIFT    13
#define HWSPC_TXFIFO_TXDMA_FLAGS_SOFTBITS_MASK \
	(0x7f << HWSPC_TXFIFO_TXDMA_FLAGS_SOFTBITS_SHIFT)
#define HWSPC_TXFIFO_TXDMA_FLAGS_ADDREXT_SHIFT     20
#define HWSPC_TXFIFO_TXDMA_FLAGS_ADDREXT_MASK \
	(0x3 << HWSPC_TXFIFO_TXDMA_FLAGS_ADDREXT_SHIFT)
#define HWSPC_TXFIFO_TXDMA_FLAGS_MACLLC_NONAMSDU_SHIFT     22
#define HWSPC_TXFIFO_TXDMA_FLAGS_MACLLC_NONAMSDU_MASK \
	(0x1 << HWSPC_TXFIFO_TXDMA_FLAGS_MACLLC_NONAMSDU_SHIFT)

// HWSPC3b TxFIFO Layout of TxFIFO and AQM Context, 64 bit descriptor table addr
typedef struct hwspc_txfifo_fifo
{
	dma_addr64_t base;                  // +----- word#0 #1
	struct {                            // +----- word#2
		uint16  curr_ptr;               // RD index
		uint16  last_ptr;               // WR index
	};
	union {                             // +----- word#3
		struct {
			uint16  attrib;             // addrext, coh, notpcie
			uint16  depth;              // number of descriptors in FIFO
		};
		struct {
			uint16  addr_ext    : 2;    // Large PCIE wind AddrExt
			uint16  coherency   : 1;    // Coherent DMA transfer
			uint16  not_pcie    : 1;    // DMA transfer over PCIE
		};
	};
} hwspc_txfifo_fifo_t;

// HWSPC3b TxFIFO 64-bit packets shadow.
typedef struct hwspc_txfifo_shadow64
{
	union {
		dma_addr64_t pkt_head;  // head pointer of this shadow
		void *pkt_head_p;       // head pointer of this shadow
	};
	union {
		dma_addr64_t pkt_tail;  // tail pointer of this shadow
		void *pkt_tail_p;       // tail pointer of this shadow
	};

	void	*peeked_pkt;           // pvmap xlated (txs) peeked packet

	uint16 pkt_count;           // total packets in the shadow
	uint16 mpdu_count;          // total MPDU in the shadow
	uint16 resp_mpdu_count;     // total MPDUs programmed to TxFIFO, translated by blk3b
	struct {
		uint16  txd_avail;      // # tx descriptors available
		uint16  aqm_avail;      // # aqm descriptors available
	} hw;
	struct {
		uint16  txd_count;      // # tx descriptors hold by intermediate txs
		uint16  aqm_count;      // # aqm descriptors hold by intermediate txs
	} itxs;
	struct {
		uint32  pkt_count;      // total packets in the shadow
		uint32  mpdu_count;     // total MPDU in the shadow
		uint32  peek_defer;     // peeks returned NULL: head not yet translated
	} stats;
} hwspc_txfifo_shadow64_t;

// TxFIFO Attributes
#define HWSPC_TXFIFO_FIFO_ADDR_EXT_SHIFT  0
#define HWSPC_TXFIFO_FIFO_ADDR_EXT_MASK   (0x3 << HWSPC_TXFIFO_FIFO_ADDR_EXT_SHIFT)
#define HWSPC_TXFIFO_FIFO_COHERENCY_SHIFT 2
#define HWSPC_TXFIFO_FIFO_COHERENCY_MASK  (0x1 << HWSPC_TXFIFO_FIFO_COHERENCY_SHIFT)
#define HWSPC_TXFIFO_FIFO_NOTPCIE_SHIFT   3
#define HWSPC_TXFIFO_FIFO_NOTPCIE_MASK    (0x1 << HWSPC_TXFIFO_FIFO_NOTPCIE_SHIFT)

#define HWSPC_TXFIFO_FIFOCTX_WORDS    8
#define HWSPC_TXFIFO_FIFOCTX_BYTES    (HWSPC_TXFIFO_FIFOCTX_WORDS * NBU32)

// HWSPC3b TxFIFO DMA Descriptor tables for Pkt TxFIFO and CTDMA AQM FIFO
typedef union hwspc_txfifo_fifoctx
{
	uint8   u8[HWSPC_TXFIFO_FIFOCTX_BYTES]; // 32 Bytes
	uint32 u32[HWSPC_TXFIFO_FIFOCTX_WORDS]; //  8 Words

	struct {
		hwspc_txfifo_fifo_t pkt_fifo;   // +----- word#0 #1 #2 #3
		hwspc_txfifo_fifo_t aqm_fifo;   // +----- word#4 #5 #6 #7
	};
} hwspc_txfifo_fifoctx_t;

#else  /* ! HWSPC_TXFIFO_BUILD */
#define HWSPC_TXFIFO_EXPR(expr)         HWSPC_NONE
#endif /* ! HWSPC_TXFIFO_BUILD */

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC2b RxCpl Block and HWSPC4b TxCpl Block
 * -----------------------------------------------------------------------------
 */
#if defined(HWSPC_RXCPLE_BUILD)
#define HWSPC_RXCPLE_EXPR(expr)         expr
#else  /* !HWSPC_RXCPLE_BUILD */
#define HWSPC_RXCPLE_EXPR(expr)         HWSPC_NONE
#endif /* !HWSPC_RXCPLE_BUILD */

#if defined(HWSPC_TXCPLE_BUILD)
#define HWSPC_TXCPLE_EXPR(expr)         expr
#else  /* !HWSPC_TXCPLE_BUILD */
#define HWSPC_TXCPLE_EXPR(expr)         HWSPC_NONE
#endif /* !HWSPC_TXCPLE_BUILD */

#if defined(HWSPC_CPLENG_BUILD)
#define HWSPC_CPLENG_EXPR(expr)         expr
#else  /* ! HWSPC_CPLENG_BUILD */
#define HWSPC_RXCPLE_EXPR(expr)         HWSPC_NONE
#define HWSPC_TXCPLE_EXPR(expr)         HWSPC_NONE
#define HWSPC_CPLENG_EXPR(expr)         HWSPC_NONE
#endif /* ! HWSPC_CPLENG_BUILD */

// HWSPC ASSIST Transaction's Command for DL and UL
// 6bit trans_cmd in SPC Message's preamble TRANSACTION Attributes Word
// All DATAPATH transactions are PktLIST friendly, including RxCPLE and TxCPLE
typedef enum hwspc_trans_cmd
{
	HWSPC_TRANS_CMD_NOOP    =  0,               // 0. System  OPEN  reserved

	HWSPC_TRANS_CMD_RPHGET  =  HWSPC_RXPOST_ID, // 1.  1a   RxPOST  DB  alloc
	HWSPC_TRANS_CMD_RPHPUT  =  HWSPC_RXFILL_ID, // 2.  1b~  RxFILL  DB  free

	HWSPC_TRANS_CMD_RXDATA  =  HWSPC_RXDATA_ID, // 3.  2a~  RxFIFO  D11 ingress
	HWSPC_TRANS_CMD_RXCPLE  =  HWSPC_RXCPLE_ID, // 4.  2b   RxCPLE  D3  egress

	HWSPC_TRANS_CMD_TXPOST  =  HWSPC_TXPOST_ID, // 5.  3a   TxPOST  D3  ingress
	HWSPC_TRANS_CMD_TXFIFO  =  HWSPC_TXFIFO_ID, // 6.  3b   TxFIFO  D11 egress
	HWSPC_TRANS_CMD_TXCPLE  =  HWSPC_TXCPLE_ID, // 7.  4b   TxCPLE  DB  recycle

	// RxCPLE and TxCPLE requests without HW committing the write indices.
	HWSPC_TRANS_CMD_RXCPLE_NOCOMMIT = HWSPC_RCNCMT_ID, // 8.  RxCPLE No Commit
	HWSPC_TRANS_CMD_TXCPLE_NOCOMMIT = HWSPC_TCNCMT_ID, // 9.  TxCPLE No Commit

	HWSPC_TRANS_CMD_MAX,                        // 10

	HWSPC_TRANS_CMD_LAST    = 0x3f
} hwspc_trans_cmd_t;

#define HWSPC_COMMAND_WORDS             8   // 8 x 32-bit words per command
#define HWSPC_COMMAND_BYTES             (HWSPC_COMMAND_WORDS * NBU32)

#define HWSPC_RESP_NOT_REQD             0
#define HWSPC_RESP_REQD                 1

#define HWSPC_CMD_NOT_INVALID           0
#define HWSPC_CMD_INVALID               1

#define HWSPC_CMD_NOT_TAGGED            0
#define HWSPC_CMD_TAGGED                1

// HWSPC ASSIST feature enables
// 16 bit map in SPC Message WKB_DMA Attributes Word
typedef enum hwspc_assist_enables
{
	HWSPC_ASSIST_EN_INVALID     = 0x0000,   // Invalid enable
	HWSPC_ASSIST_EN_AUDIT       = 0x0001,   // Ingress WI-field Audit
	HWSPC_ASSIST_EN_FILTER      = 0x0002,   // Filter in PktLIST
	HWSPC_ASSIST_EN_ETYPE       = 0x0004,   // Ethernet Type Match
	HWSPC_ASSIST_EN_BZERO       = 0x0008,   // wkbuff:pkttag+usr Zeroing
	HWSPC_ASSIST_EN_AGGR        = 0x0010,   // PACKING FOLDING PktLIST
	HWSPC_ASSIST_EN_PVMAP       = 0x0020,   // PHY/VIRT MPM Address MAP
	HWSPC_ASSIST_EN_ACPE        = 0x0040,   // ACPE Rule Invocation
	HWSPC_ASSIST_EN_STATS       = 0x0080,   // SPC IPC PktSTATS
	HWSPC_ASSIST_EN_CPU_FORMAT  = 0x0100,   // Producer emits WKBs in CPU format
	                                        // (skips hwspc_pkt_dev_to_cpu on sendup)

	HWSPC_ASSIST_EN_ALL         = 0xFFFF    // Last Enable Value
} hwspc_assist_enables_t;

// HWSPC ASSIST Processing Reason Code
// 16 bit map in SPC Message WKB_DMA Attributes Word
typedef enum hwspc_assist_reason_code
{
	HWSPC_ASSIST_RC_SOT     = 0x01,         // Start of Transaction
	HWSPC_ASSIST_RC_EOT     = 0x02,         // End of Transaction
	HWSPC_ASSIST_RC_ERR     = 0x04,         // Error
	HWSPC_ASSIST_RC_CPU_FORMAT = 0x08,      // PktLIST WKBs already in CPU (SW) format
	                                        // (set by FWSPC; skips hwspc_pkt_dev_to_cpu)

	HWSPC_ASSIST_RC_ALL     = 0xFF          // Last Reason Code
} hwspc_assist_reason_code_t;

// An additional 8 bit reason_code parameter, rc_parm is available

// HWSPC ASSIST Processing Error Flags
// Used as a value in a SPC RESP::rc_parm
// Used as a bit field in Diagnostics Register
typedef enum hwspc_assist_errflag
{
	HWSPC_COMMAND_ERRFLAG       = 0,
	HWSPC_PKTLIST_TAIL_ERRFLAG  = 1,
	HWSPC_MPDU_LIST_ERRFLAG     = 2,
	HWSPC_MSDU_LIST_ERRFLAG     = 3,
	HWSPC_WKBUFF_PTR_ERRFLAG    = 4,
	HWSPC_MPDU_COUNT_ERRFLAG    = 5,
	HWSPC_MSDU_COUNT_ERRFLAG    = 6,
	HWSPC_D11_RXSTATUS_ERRFLAG  = 7,

	HWSPC_LAST_ERRFLAG          = 0xFF      // Last Error Flag
} hwspc_assist_errflag_t;

// HWSPC SPC_IN ASSIST: D11 RxFIFO wkbuff::hw_misc[4] Layout
typedef enum hwspc_in_d11_wkb_hw_misc
{
	hwspc_in_d11_wkb_filtermap  = 0,        // OR(HW RxSts::filtermap)
	hwspc_in_d11_wkb_class_err  = 1,        // OR(PktClass), 8ErrFlags
	hwspc_in_d11_wkb_mrxs0_mrxs1 = 2,
	hwspc_in_d11_wkb_mrxs2_mrxs3 = 3
} hwspc_in_d11_wkb_hw_misc_t;

// HWSPC_IN_HW_MISC_UC_STATUS_REG  0b..15 Offset, 16..31 Bytes
#define HWSPC_HW_MISC_UC_STATUS_OFFSET  20  // 20B HwRxStatus
#define HWSPC_HW_MISC_UC_STATUS_BYTES   16  // 1st 16B of UC Status

// HWSPC SPC_OUT ASSIST: D11 TxFIFO wkbuff::hw_misc[4] Layout
typedef enum hwspc_out_d11_wkb_hw_misc
{
	hwspc_out_d11_wkb_amsdu_info    = 0,    // num_dec, amsdu_tot_len
	hwspc_out_d11_wkb_txdma_flags   = 1,    // flags used for TxDMA
	hwspc_out_d11_wkb_undef1        = 2,    // unused hw_misc[2]
	hwspc_out_d11_wkb_undef2        = 3     // unused hw_misc[3]
} hwspc_out_d11_wkb_hw_misc_t;

// HWSPC SPC_IN ASSIST: D3 TxPOST wkbuff::hw_misc[4] Layout
typedef enum hwspc_in_d3_wkb_hw_misc        // Used as hw_misc[] index
{
	hwspc_in_d3_wkb_meta_data       = 0,    // TxPOST WI 16b meta_data
	                                        // TxPOST WI 16b RD index
	hwspc_in_d3_wkb_etype           = 1,    // TxPOST 64xWI etype bmap32
	hwspc_in_d3_wkb_flow_id         = 2,    // TxPOST WI + RQST flow_id
	hwspc_in_d3_wkb_flags           = 3     // special hw_misc[3].u8[0]
	                                        // flags unused bits[8..31]
} hwspc_in_d3_wkb_hw_misc_t;

// HWSPC SPC_OUT ASSIST: D3 RxCMPL wkbuff::hw_misc[4] Layout
typedef enum hwspc_out_d3_wkb_hw_misc       // Used as hw_misc[] index
{
	hwspc_out_d3_wkb_undef0          = 0,   // tbd
	hwspc_out_d3_wkb_undef1          = 1,   // tbd
	hwspc_out_d3_wkb_undef2          = 2,   // tbd
	hwspc_out_d3_wkb_undef3          = 3    // tbd
} hwspc_out_d3_wkb_hw_misc_t;

// HWSPC Message Layout
typedef struct hwspc_message {
	union {
		struct {
			uint8   trans_cmd   : 6;    // enum hwspc_trans_cmd_t
			uint8   need_resp   : 1;    // resp required on completion
			uint8   invalid     : 1;    // invalid request
			uint8   trans_id    : 7;    // closed REQ/RSP transaction
			uint8   tagged      : 1;    // special tagged REQ transaction
			uint16  trans_arg16;        // SW WAR or other purposes
		};
		uint32 transaction;
	};
	union {
		struct {
			uint16  assist_enables;     // enum hwspc_assist_enables_t
			uint8   ldr_wr      : 4;    // ACPE Write Alloc RuleID for LDR-WKB
			uint8   fte_wr      : 4;    // ACPE Write Alloc RuleID for FTE-WKB
			uint8   pdu_rd      : 4;    // ACPE Read Alloc RuleID for PDU DataBuffer
			uint8   sdu_rd      : 4;    // ACPE Read Alloc RuleID for SDU DataBuffer
		};
		uint32 assist;
	};
	union {
		struct {
			uint16  pdu_value;          // a PDU attribute
			uint16  sdu_value;          // a SDU attribute
		};
		struct {                        // SPC_IN Request
			uint16  pdu_bound;          // max number of LDR-WKB to generate
			uint16  sdu_bound;          // max number of WI/SDUs to be consumed
		};
		uint32 descriptor;
	};
	union {
		struct {
			uint16  max_pdu_len;        // max octets aggregated into a PDU
			uint8   max_sdu_num : 6;    // max number of SDUs packed in a PDU
			uint8   PAD         : 2;
			uint8   PAD         : 3;
			uint8   ifid        : 5;    // TxPost WI::ifid
		};
		struct {
			union {
				uint16  octet_count; // pktlist total octets by blk3a
				uint16  amt_index;   // AMT index by blk2a
			};
			uint8   reason_code;        // enum hwspc_assist_reason_code_t
			uint8   rc_parm;            // enum hwspc_assist_errflag_t
		};
		uint32 protocol;
	};
	union {
		union {
			struct {
				uint16 flow_id;
				uint16 fifo_id;
				uint16 fifo_wi_index;
				uint16 fifo_depth;
				dma_addr64_t fifo_base_paddr64;
			};
			uint32 fifo_form[4];
		};
		union {
			struct {
				dma_addr64_t pktlist_head_paddr64;  // PhyAddr PktLIST head LDR-WKB
				dma_addr64_t pktlist_tail_paddr64;  // PhyAddr PktLIST tail LDR-WKB
			};
			uint32 list_form[4];
		};
	};
} hwspc_message_t;

// RPH Alloc HWSPC_IN_RQST [HWSPC_TRANS_CMD_RPHGET] Message format
typedef struct hwspc_in_rqst_pktlist_alloc {
	uint8   trans_cmd       : 6;    // value HWSPC_TRANS_CMD_RPHGET = 1
	uint8   need_resp       : 1;    // resp required on completion
	uint8   invalid         : 1;    // invalid request
	uint8   trans_id        : 7;    // closed REQ/RSP transaction
	uint8   tagged          : 1;    // special tagged REQ transaction
	uint16  trans_arg16;    // SW WAR or other purposes

	uint16  assist_enables; // enum hwspc_assist_enables_t: PVMAP
	uint16  acpe_assist;    // Not relevant

	uint16  rph_alloc_count; // number of RxPOST work items to be consumed
	uint16  sdu_value;      // Not relevant

	uint32  protocol;       // Not relevant

	uint32  PAD[4];         // Not relevant
} hwspc_in_rqst_pktlist_alloc_t;

// RPH Alloc HWSPC_IN_RESP [HWSPC_TRANS_CMD_RPHGET] Message format
typedef struct hwspc_in_resp_pktlist_alloc {
	uint8   trans_cmd       : 6;    // value HWSPC_TRANS_CMD_RPHGET = 1
	uint8   need_resp       : 1;    // resp required on completion
	uint8   invalid         : 1;    // invalid request
	uint8   trans_id        : 7;    // closed REQ/RSP transaction
	uint8   tagged          : 1;    // special tagged REQ transaction
	uint16  trans_arg16;    // SW WAR or other purposes

	uint16  assist_enables; // RQST.assist_enables that were applied
	uint16  acpe_assist;    // Not relevant

	uint16  rph_count;      // number of RxPOST work items returned
	uint16  sdu_value;      // Not relevant

	uint32  protocol;       // Not relevant

	dma_addr64_t    pktlist_head_paddr64;   // PhyAddr of PktLIST head LDR-WKB
	dma_addr64_t    pktlist_tail_paddr64;   // PhyAddr of PktLIST tail LDR-WKB
} hwspc_in_resp_pktlist_alloc_t;

// RPH Free HWSPC_OUT_RQST [HWSPC_TRANS_CMD_RPHPUT] Message format
typedef struct hwspc_in_rqst_pktlist_free {
	uint8   trans_cmd       : 6;    // value HWSPC_TRANS_CMD_PKTFREE = 3
	uint8   need_resp       : 1;    // resp required on completion
	uint8   invalid         : 1;    // invalid request
	uint8   trans_id        : 7;    // closed REQ/RSP transaction
	uint8   tagged          : 1;    // special tagged REQ transaction
	uint16  trans_arg16;            // Message context argument 16 bit
	uint16  assist_enables;         // Processing assist enables
	uint16  acpe_assist;            // Used for configuring ACPE processing
	uint16  rph_free_count;         // Number of buffers in the linked list
	uint16  PAD[3];                // Reserved [31:8]
	dma_addr64_t  pktlist_head_paddr64; // PhyAddr of PktLIST head LDR-WKB
	dma_addr64_t  pktlist_tail_paddr64; // PhyAddr of PktLIST tail LDR-WKB
} hwspc_in_rqst_pktlist_free_t;

// D11 HWSPC_IN_RQST [HWSPC_TRANS_CMD_RXDATA] Message format
typedef struct hwspc_in_rqst_d11_rxfifo {
	uint8   trans_cmd       : 6;    // value HWSPC_TRANS_CMD_RXDATA = 3
	uint8   need_resp       : 1;    // resp required on completion
	uint8   invalid         : 1;    // invalid request
	uint8   trans_id        : 7;    // closed REQ/RSP transaction
	uint8   tagged          : 1;    // special tagged REQ transaction
	uint16  trans_arg16;    // SW WAR or other purposes

	uint16  assist_enables; // enum hwspc_assist_enables_t
	uint8   ldr_wr          : 4;    // ACPE Write Alloc RuleID for LDR-WKB
	uint8   fte_wr          : 4;    // ACPE Write Alloc RuleID for FTE-WKB
	uint8   pdu_rd          : 4;    // ACPE Read Alloc RuleID for PDU DataBuffer
	uint8   sdu_rd          : 4;    // ACPE Read Alloc RuleID for SDU DataBuffer

	uint16  pdu_bound;      // max number of PDUs(LDR-WKBs) to construct
	uint16  sdu_threshold;  // threshold number of RxFIFO descriptors(SDUs)

	uint32  protocol;       // Not relevant

	uint16  flow_id;        // Not relevant
	uint16  fifo_id;        /* RxFIFO ID: 0(#0,1), 1(#3,4), 2(#5,6), 3(#7,8) */
	uint16  fifo_wi_index;  // Not relevant
	uint16  fifo_depth;     // depth of RxFIFO

	dma_addr64_t    fifo_base_paddr64;  // PhyAddr of HwRxSts+802.11 RxFIFO
	                                    // (#1, #4, #6, #8)
} hwspc_in_rqst_d11_rxfifo_t;

// D11 HWSPC_IN_RESP [HWSPC_TRANS_CMD_RXDATA] Message format
typedef struct hwspc_in_resp_d11_rxfifo {
	uint8   trans_cmd       : 6;    // value HWSPC_TRANS_CMD_RXDATA = 3
	uint8   need_resp       : 1;    // resp required on completion
	uint8   invalid         : 1;    // invalid request
	uint8   trans_id        : 7;    // closed REQ/RSP transaction
	uint8   tagged          : 1;    // special tagged REQ transaction
	uint16  trans_arg16;    // SW WAR or other purposes

	uint16  assist_enables; // RQST.assist_enables that were performed
	uint16  rdwr_count;     // total ACPE RD or WR Allocate rules invoked

	uint16  pdu_count;      // total number of LDR-WKBs in the PktLIST
	uint16  sdu_count;      // total number of wkb::frag[] entries made

	uint16  amt_index;      // HW RxStatus 2B_Word#8: UCode FLOWID
	uint8   reason_code;    // enum hwspc_assist_reason_code_t
	uint8   rc_parm;        // enum hwspc_assist_errflag_t

	dma_addr64_t    pktlist_head_paddr64;   // PhyAddr of PktLIST head LDR-WKB
	dma_addr64_t    pktlist_tail_paddr64;   // PhyAddr of PktLIST tail LDR-WKB
} hwspc_in_resp_d11_rxfifo_t;

// D3 HWSPC_OUT_RQST [HWSPC_TRANS_CMD_RXCPLE, HWSPC_TRANS_CMD_TXCPLE] Message format
typedef struct hwspc_out_rqst_d3_cple {
	uint8   trans_cmd       : 6;    // value HWSPC_TRANS_CMD_RXCPLE = 4, or
	                                // value HWSPC_TRANS_CMD_TXCPLE = 7
	uint8   need_resp       : 1;    // resp required on completion
	uint8   invalid         : 1;    // invalid request
	uint8   trans_id        : 7;    // closed REQ/RSP transaction
	uint8   tagged          : 1;    // special tagged REQ transaction
	uint16  trans_arg16;    // SW WAR or other purposes

	uint16  assist_enables; // enum hwspc_assist_enables_t: AGGR, PVMAP, STATS
	uint16  acpe_assist;    // Not relevant

	uint16  pdu_count;      // total number of PDUs (LDR-WKBs) in PktLIST
	uint16  sdu_count;      // total number of fragments in PktLIST

	uint16  fifo_id;        // MsgBuf ring_id assigned to RXCPLE
	uint16  fifo_wr_idx;    // Index into D2H MsgBuf ring

	dma_addr64_t    pktlist_head_paddr64;   // PhyAddr of PktLIST head LDR-WKB
	dma_addr64_t    pktlist_tail_paddr64;   // PhyAddr of PktLIST tail LDR-WKB
} hwspc_out_rqst_d3_cple_t, hwspc_out_rqst_d3_rxcple_t, hwspc_out_rqst_d3_txcple_t;

// D3 HWSPC_OUT_RESP [HWSPC_TRANS_CMD_RXCPLE, HWSPC_TRANS_CMD_TXCPLE] Message format
typedef struct hwspc_out_resp_d3_cple {
	uint8   trans_cmd       : 6;    // value HWSPC_TRANS_CMD_RXCPLE = 4, or
	                                // value HWSPC_TRANS_CMD_TXCPLE = 7
	uint8   need_resp       : 1;    // resp required on completion
	uint8   invalid         : 1;    // invalid request
	uint8   trans_id        : 7;    // closed REQ/RSP transaction
	uint8   tagged          : 1;    // special tagged REQ transaction
	uint16  trans_arg16;    // SW WAR or other purposes

	uint16  assist_enables; // RQST.assist_enables that were applied
	uint16  acpe_assist;    // Not relevant

	uint16  pdu_count;      // total number of PDUs (LDR-WKBs) in PktLIST
	uint16  sdu_count;      // total number of fragments in PktLIST

	union {
		uint32 total_octets;    // sum total of all frag_len in PktLIST
		struct {
			uint8   PAD[2];
			uint8   reason_code;    // enum hwspc_assist_reason_code_t
			uint8   rc_parm;        // enum hwspc_assist_errflag_t
		};
	};

	uint16  fifo_wr_idx;    // Index into D2H MsgBuf ring
	uint16  fifo_id;        // MsgBuf ring_id assigned to RXCPLE
	uint16  reserved;       // Not relevant
	uint16  fifo_depth;     // D2H MsgBuf ring depth

	dma_addr64_t    fifo_base_paddr64;      // D2H MsgBuf ring base PhyAddr
} hwspc_out_resp_d3_cple_t, hwspc_out_resp_d3_rxcple_t, hwspc_out_resp_d3_txcple_t;

// D3 HWSPC_IN_RQST [HWSPC_TRANS_CMD_TXPOST] Message format
typedef struct hwspc_in_rqst_d3_txpost {
	uint8   trans_cmd       : 6;    // value HWSPC_TRANS_CMD_TXPOST = 5
	uint8   need_resp       : 1;    // resp required on completion
	uint8   invalid         : 1;    // invalid request
	uint8   trans_id        : 7;    // closed REQ/RSP transaction
	uint8   tagged          : 1;    // special tagged REQ transaction
	uint16  trans_arg16;            // SW WAR or other purposes

	uint16  assist_enables;	        // enum hwspc_assist_enables_t
	uint8   ldr_wr          : 4;    // ACPE Write Alloc RuleID for LDR-WKB
	uint8   fte_wr          : 4;    // ACPE Write Alloc RuleID for FTE-WKB
	uint8   pdu_rd          : 4;    // ACPE Read Alloc RuleID for frag[0] DB
	uint8   sdu_rd          : 4;    // ACPE Read Alloc RuleID for other frag[x] DB

	uint16  pdu_bound;      // max number of PDUs (LDR-WKBs) to construct
	uint16  sdu_threshold;  // threshold number of TxPost Work Items (SDUs)

	uint16  max_pdu_length; // max aggregation length of a PDU
	uint8   max_sdu_num     : 6;    // max number of SDUs in a PDU
	uint8   PAD             : 2;
	uint8   PAD             : 3;
	uint8   ifid            : 5;    // TxPost WI::ifid

	uint16  flow_id;        // SCB flow_id that TxPost flowring is mapped to
	uint16  fifo_id;        // TxPost Flowring ID
	uint16  fifo_wi_index;  // WI Index into TxPost
	uint16  fifo_depth;     // Max number of Workitems in the TxPost Flowring

	dma_addr64_t    fifo_base_paddr64;      // PhyAddr of the TxPost flowring
} hwspc_in_rqst_d3_txpost_t;

// D3 HWSPC_IN_RESP [HWSPC_TRANS_CMD_TXPOST] Message format
typedef struct hwspc_in_resp_d3_txpost {
	uint8   trans_cmd       : 6;    // value HWSPC_TRANS_CMD_TXPOST = 5
	uint8   need_resp       : 1;    // resp required on completion
	uint8   invalid         : 1;    // invalid request
	uint8   trans_id        : 7;    // closed REQ/RSP transaction
	uint8   tagged          : 1;    // special tagged REQ transaction
	uint16  trans_arg16;            // SW WAR or other purposes

	uint16  assist_enables; // RQST.assist_enables that were performed
	uint16  rdwr_count;     // total ACPE RD or WR Allocate rules invoked

	uint16  pdu_count;      // total number of LDR-WKBs in the PktLIST
	uint16  sdu_count;      // total number of wkb::frag[] entries made

	uint16  octet_count;    // total octets in the PktLIST
	uint8   reason_code;    // enum hwspc_assist_reason_code_t
	union {
		uint8   rc_parm;        // enum hwspc_assist_errflag_t
		uint8   ifid;           // TxPost WI::ifid
	};

	dma_addr64_t    pktlist_head_paddr64;   // PhyAddr PktLIST head LDR::WKB
	dma_addr64_t    pktlist_tail_paddr64;   // PhyAddr PktLIST tail LDR::WKB
} hwspc_in_resp_d3_txpost_t;

// D11 HWSPC_OUT_RQST [HWSPC_TRANS_CMD_TXFIFO] Message format
typedef struct hwspc_out_rqst_d11_txfifo {
	uint8   trans_cmd       : 6;    // value HWSPC_TRANS_CMD_TXFIFO = 6
	uint8   need_resp       : 1;    // resp required on completion
	uint8   invalid         : 1;    // invalid request
	uint8   trans_id        : 7;    // closed REQ/RSP transaction
	uint8   tagged          : 1;    // special tagged REQ transaction
	uint16  trans_arg16;            // SW WAR or other purposes

	uint16  assist_enables; // enum hwspc_assist_enables_t: AUDIT, AGGR, PVMAP
	uint16  acpe_assist;    // Not relevant

	uint16  pdu_count;      // total number of PDUs(LDR-WKBs) in PktLIST
	uint16  sdu_count;      // total number of MSDU frag_data in PktLIST

	uint16  fifo_id;        // 802.11 TxFIFO PUQ index
	uint16  fifo_depth;     // depth of AQM descriptor ring

	dma_addr64_t    pktlist_head_paddr64;   // PhyAddr PktLIST head LDR::WKB
	dma_addr64_t    pktlist_tail_paddr64;   // PhyAddr PktLIST tail LDR::WKB
} hwspc_out_rqst_d11_txfifo_t;

// D11 HWSPC_OUT_RESP [HWSPC_TRANS_CMD_TXFIFO] Message format
typedef struct hwspc_out_resp_d11_txfifo {
	uint8   trans_cmd       : 6;    // value HWSPC_TRANS_CMD_TXFIFO = 6
	uint8   need_resp       : 1;    // resp required on completion
	uint8   invalid         : 1;    // invalid request
	uint8   trans_id        : 7;    // closed REQ/RSP transaction
	uint8   tagged          : 1;    // special tagged REQ transaction
	uint16  trans_arg16;            // SW WAR or other purposes

	uint16  assist_enables;         // RQST.assist_enables that were applied
	uint16  acpe_assist;            // Not relevant

	uint16  aqm_desc_count;         // number of AQM Descriptors programmed
	uint16  txdma_desc_count;       // number of TxDMA Descriptors programmed

	union {
		uint32 total_txdma_octets;  // sum total of all frag_len in PktLIST
		struct {
			uint8   PAD[2];
			uint8   reason_code;    // enum hwspc_assist_reason_code_t
			uint8   rc_parm;        // enum hwspc_assist_errflag_t
		};
	};

	uint16  aqm_fifo_lastdesc;      // AQM DescRing LastDesc Index value
	uint16  aqm_fifo_id;            // TxFIFO(PUQ) HW FIFO Index
	uint16  txdma_fifo_lastdesc;    // TxDMA DescRing LastDesc Index value
	uint16  aqm_fifo_depth;         // AQM DescRing depth

	dma_addr64_t    aqm_fifo_base_paddr64; // AQM DescRing base PhyAddress
} hwspc_out_resp_d11_txfifo_t;

#define HWSPC_TRANS(trans, tag) \
	(((trans) & HWSPC_CMD_TRANS_MASK) | BCM_SBF((tag), HWSPC_CMD_TAGGED))
#define HWSPC_TRANS_TAGGED(trans) \
	HWSPC_TRANS(trans, HWSPC_CMD_TAGGED)

#define HWSPC_CMD_TRANS_MASK       0x7F
#define HWSPC_CMD_INVALID_SHIFT    7
#define HWSPC_CMD_INVALID_MASK     (0x1 << HWSPC_CMD_INVALID_SHIFT)
#define HWSPC_CMD_TAGGED_SHIFT     7
#define HWSPC_CMD_TAGGED_MASK      (0x1 << HWSPC_CMD_TAGGED_SHIFT)
#define HWSPC_CMD_TRANS_ID_MASK    0x7F
#define HWSPC_CMD_TRANS            0        // trans cmd in u8[0]
#define HWSPC_CMD_TRANS_ID         1        // trans_id in u8[1]
#define HWSPC_CMD_CONS_ALL         0xFF     // Consume all spc cmd
//#define HWSPC_PKT_MAPID_INVALID    0xFFFF       // Invalid pkt_mapid

// Collection of all HWSPC commands
typedef union hwspc_cmd
{
	uint8   u8[HWSPC_COMMAND_BYTES];        // 32 Bytes
	uint32 u32[HWSPC_COMMAND_WORDS];        //  8 Words

	// Generic HWSPC Message format
	hwspc_message_t                 message;

	// D11-Facing SPC_IN RQST/RESP Messages
	hwspc_in_rqst_d11_rxfifo_t      in_rqst_d11_rxfifo;
	hwspc_in_resp_d11_rxfifo_t      in_resp_d11_rxfifo;
	hwspc_in_rqst_pktlist_alloc_t   in_rqst_pktlist_alloc;
	hwspc_in_resp_pktlist_alloc_t   in_resp_pktlist_alloc;

	// D11-Facing SPC_OUT RQST/RESP Messages
	hwspc_out_rqst_d11_txfifo_t     out_rqst_d11_txfifo;
	hwspc_out_resp_d11_txfifo_t     out_resp_d11_txfifo;

	// D3-Facing SPC_IN RQST/RESP Messages
	hwspc_in_rqst_d3_txpost_t       in_rqst_d3_txpost;
	hwspc_in_resp_d3_txpost_t       in_resp_d3_txpost;

	// D3-Facing SPC_OUT RQST/RESP Messages
	hwspc_out_rqst_d3_rxcple_t      out_rqst_d3_rxcple;
	hwspc_out_resp_d3_rxcple_t      out_resp_d3_rxcple;
	hwspc_out_rqst_d3_txcple_t      out_rqst_d3_txcple;
	hwspc_out_resp_d3_txcple_t      out_resp_d3_txcple;

} hwspc_cmd_t;

#define HWSPC_COUNT_INC(c, n) ((c) += (n))
#define HWSPC_COUNT_DEC(c, n) ((c) -= (n))  // Can be negative
#define HWSPC_COUNT_LWM(c, l) ({if ((c) < l) (l) = (c);})
#define HWSPC_COUNT_HWM(c, h) ({if ((c) > h) (h) = (c);})

/* d11_rxfifo packet accounting */
typedef struct hwspc_in_rxpkt
{
	int16 rqst;             // Counter of d11_rxfifo request
	int16 rqst_hwm;         // High water mark of d11_rxfifo request
	int16 in_transit;       // Counter of rx packets in request
	int16 in_transit_hwm;   // High water mark of rx packets in request
} hwspc_in_rxpkt_t;

#ifdef HWSPC_MLO_BUILD
#define HWSPC_MLO_EXPR(expr)            expr
#else  /* !HWSPC_MLO_BUILD */
#define HWSPC_MLO_EXPR(expr)            HWSPC_NONE
#endif /* !HWSPC_MLO_BUILD */

#define HWSPC_SPC_EXPR(expr)            expr

#endif /* _HWSPC_DEFS_H */
