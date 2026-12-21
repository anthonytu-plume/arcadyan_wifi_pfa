/*
 * +--------------------------------------------------------------------------+
 * MLC common definitions used by MLC library and sub blocks.
 * MLC definitions extracted from DV UVM scripts.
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
 * $Id: mlc_defs.h 874986 2026-06-24 00:35:10Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * +--------------------------------------------------------------------------+
 */

#ifndef __mlc_defs_h_included__
#define __mlc_defs_h_included__

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <siutils.h>
#include <mlc_export.h> // MLC_DUMP_BUILD, MLC_DUMP_REGS_BUILD, MLC_REVISION_ID

/*
 * +---------------------------------------------------------------------------+
 *  Section: MLC miscellaneous compile primitives and defines
 *  All MLC blocks are always built in MLO: DMA, S2S, H2S and IPC
 * +---------------------------------------------------------------------------+
 */

//  mlc_export.h
//  MLC_DUMP_BUILD       = BCMDBG || BCMDBG_DUMP || MLC_DUMP
//  MLC_DUMP_REGS_BUILD  = BCMINTERNAL || WLTEST || MLC_DUMP

#ifdef BCMMLCDBG
#define MLC_DEBUG_BUILD             3           // Debug/Verbosity level
#else
#define MLC_DEBUG_BUILD             1           // Debug/Verbosity level
#endif

#define MLC_STATS_BUILD                         // Enable MLC statistics
#define MLC_CLRRD_BUILD                         // Clear statistics on read dump
#define MLC_IPC_INIHIST
#define MLC_IPC_INIHIST_DEPTH       256

#define MLC_IPC_RSP_RTT
#define MLC_IPC_SEQ_MASK            0xF
#define MLC_IPC_RTY_CNT_MAX         0xF

#define MLC_NONE
#define MLC_NOOP                    do { /* noop */ } while (0)
#define MLC_FAILURE                 (-1)
#define MLC_SUCCESS                 (0)
#define MLC_INVALID                 (~0)

/**
 * +---------------------------------------------------------------------------+
 *  Section: MLC Statistics Support
 * +---------------------------------------------------------------------------+
 */
#if defined(MLC_STATS_BUILD)
#define MLC_STATS_EXPR(_expr_)      _expr_
#define MLC_STATS_ZERO(_ctr_)       (_ctr_) = 0
#else  /* ! MLC_STATS_BUILD */
#define MLC_STATS_EXPR(_expr_)      MLC_NONE
#define MLC_STATS_ZERO(_ctr_)       MLC_NOOP
#endif /* ! MLC_STATS_BUILD */

/**
 * +---------------------------------------------------------------------------+
 *  Section: MLC Debug Support
 * +---------------------------------------------------------------------------+
 */
#if defined(BCMDRIVER) && (defined(LINUX) || defined(linux))
	#define MLC_PRINT           printk
#else
	#define MLC_PRINT           printf
#endif

#define MLC_BPRINT(_buf_, _fmt_, ...) ((_buf_) ? \
	bcm_bprintf(_buf_, _fmt_, ##__VA_ARGS__) : \
	MLC_PRINT(_fmt_, ##__VA_ARGS__))
#define MLC_BPRHEX(_b_, _msg_, _buf_, _len_) ((_b_) ? \
	bcm_bprhex(_b_, _msg_, TRUE, _buf_, _len_) : \
	prhex(_msg_, _buf_, _len_))

//  MLC debug and trace runtime levels for MLC subsystem with per block control
extern uint32 mlc_msg_lvl;          // see mlc_lib.c
#define MLC_MSG_LVL_ERROR           0x00000001
#define MLC_MSG_LVL_INFO            0x00000002
#define MLC_MSG_LVL_BLK             0x00000004

extern uint32 mlc_dbg_blk;          // see mlc_lib.c
#define MLC_DBG_TOP                 MLC_BLK_TOP
#define MLC_DBG_DMA                 MLC_BLK_DMA
#define MLC_DBG_S2S                 MLC_BLK_S2S
#define MLC_DBG_H2S                 MLC_BLK_H2S
#define MLC_DBG_IPC                 MLC_BLK_IPC
#define MLC_DBG_SVC                 MLC_BLK_SVC // MLO SW Services over IPC
#define MLC_DBG_HWALITE             MLC_BLK_HWALITE
#define MLC_DBG_ALL                 (MLC_DBG_TOP | MLC_DBG_DMA | \
	                             MLC_DBG_S2S | MLC_DBG_H2S | \
	                             MLC_DBG_HWALITE | MLC_DBG_IPC)

//  MLC prefix string used in debug printing
#define MLC_TOP                     "TOP"   // TOP, system libraries and DPC
#define MLC_DMA                     "DMA"   // MLC Internal DMA Engines
#define MLC_S2S                     "S2S"   // MLC S2S over PCIE
#define MLC_H2S                     "H2S"   // MLC H2S over PCIE
#define MLC_IPC                     "IPC"   // MLC IPC over PCIE
#define MLC_SVC                     "SVC"   // MLC SVC over IPC
#define MLC_HWALITE                 "HWALITE"   // HWA-Lite

//  MLC format printing, with prefix.
#define MLC_FMT                     "MLC %s wl%d %s "
#define MLC_VAL(_dev_, _blk_)       \
	(_blk_), (_dev_)->ap_unit, mlc_ap_name((_dev_)->mlo_unit)

//  Assumes local variable: dev, dma, s2s, h2s, ipc
#define MLC_TOP_VAL                 MLC_VAL(dev,      MLC_TOP)
#define MLC_DMA_VAL                 MLC_VAL(dma->dev, MLC_DMA)
#define MLC_S2S_VAL                 MLC_VAL(s2s->dev, MLC_S2S)
#define MLC_H2S_VAL                 MLC_VAL(h2s->dev, MLC_H2S)
#define MLC_IPC_VAL                 MLC_VAL(ipc->dev, MLC_IPC)
#define MLC_SVC_VAL                 MLC_VAL(ipc->dev, MLC_SVC)
#define MLC_HWALITE_VAL             MLC_VAL(hwalite->dev, MLC_HWALITE)

//  MLC_ASSERT redirected to ASSERT in internal builds
#define MLC_ASSERT(expr)            ASSERT(expr)

#if defined(BCMDBG) || defined(MLC_DUMP)
#define MLC_ERROR(_args_) \
	do {if (mlc_msg_lvl & MLC_MSG_LVL_ERROR) MLC_PRINT _args_;} while (0)
#define MLC_INFO(_args_) \
	do {if (mlc_msg_lvl & MLC_MSG_LVL_INFO)  MLC_PRINT _args_;} while (0)
#define MLC_BLK(_args_) \
	do {if (mlc_msg_lvl & MLC_MSG_LVL_BLK)   MLC_PRINT _args_;} while (0)
//  Specific MLC block bring up debug
#define MLC_DBG(_blk_, args...) \
	do {if (mlc_dbg_blk & _blk_) MLC_BLK((args));} while (0)
#define MLC_DBG_EXPR(_expr_)        _expr_
#else /* ! (BCMDBG || MLC_DUMP) */
// debug/trace
#define MLC_ERROR(_args_)           MLC_NOOP
#define MLC_INFO(_args_)            MLC_NOOP
#define MLC_BLK(_args_)             MLC_NOOP
// specific MLC block bring up debug
#define MLC_DBG(_blk_, args...)     MLC_NOOP
#define MLC_DBG_EXPR(_expr_)        MLC_NONE
#endif /* ! (BCMDBG || MLC_DUMP) */

//  Debug level 1: Enable warnings
#if (MLC_DEBUG_BUILD >= 1)
#define MLC_WARN(_args_)            MLC_PRINT _args_
#else  /* MLC_DEBUG_BUILD < 1 */
#define MLC_WARN(_args_)            MLC_NOOP
#endif /* MLC_DEBUG_BUILD < 1 */

//  Debug level 2: Enable Tracing, MLC Register and Memory Accesses
#if (MLC_DEBUG_BUILD >= 2)
#define MLC_TRACE(_args_)           MLC_PRINT _args_
#define MLC_DBGREG(_args_)          MLC_PRINT _args_
#define MLC_DBGMEM(_args_)          MLC_PRINT _args_
#else  /* MLC_DEBUG_BUILD < 2 */
#define MLC_TRACE(_args_)           MLC_NOOP
#define MLC_DBGREG(_args_)          MLC_NOOP
#define MLC_DBGMEM(_args_)          MLC_NOOP
#endif /* MLC_DEBUG_BUILD < 2 */

//  Debug level 3: Verbose packet tracing
#if (MLC_DEBUG_BUILD >= 3)
#define MLC_PTRACE(_args_)          MLC_PRINT _args_
#define MLC_FTRACE(_blk_)             \
	MLC_PRINT(MLC_FMT "%s()\n", MLC_VAL(mlc_dev, _blk_), __FUNCTION__)
#define MLC_DEBUG_EXPR(_expr_)      _expr_
#else  /* MLC_DEBUG_BUILD < 3 */
#define MLC_PTRACE(_args_)          MLC_NOOP
#define MLC_FTRACE(_blk_)           MLC_NOOP
#define MLC_DEBUG_EXPR(_expr_)      MLC_NONE
#endif /* MLC_DEBUG_BUILD < 3 */

//  WL debug level
#if (MLC_DEBUG_BUILD >= 2) || defined(MLC_DUMP_BUILD) || defined(WLTEST) || \
	defined(BCMDBG_AMPDU)
#define MLC_BCMDBG_EXPR(_expr_)     _expr_
#else
#define MLC_BCMDBG_EXPR(_expr_)     MLC_NONE
#endif

/*
 * +---------------------------------------------------------------------------+
 *  Section: MLC Address Mapping
 *
 *  `design/backplane/wl_chip_core.versions :
 *  `design/backplane/mlc_top_wrap.vhd      : MLC AXI and APB BASE_ADDR
 * +---------------------------------------------------------------------------+
 *
 *  Use <addr,sz> tuples for columns APB, IDM, AXI.
 *
 *  Rev  Chipset   APB0 Register     IDM APB1,APB2 Wrapper       AXI Memory
 *  ---  -------  ----------------  ---------------------------  ----------------
 *    0  6717 A0  <0x28008000,4KB>  <0x28108000,0x28116000,4KB>  <0x28700000,1MB>
 *    1  6726 B0  <0x28008000,4KB>  <0x28108000,0x28116000,4KB>  <0x28700000,1MB>
 *    2  6765 A0  <0x90005000,4KB>  <0x90105000,0x90113000,4KB>  <0x90500000,1MB>
 *    3  6766 A0  <0x90008000,4KB>  <0x90105000,0x90113000,4KB>  <0x90700000,1MB>
 *    8  6764 A0  <0x90008000,4KB>  <0x90105000,0x90113000,4KB>  <0x90700000,1MB>
 * +---------------------------------------------------------------------------+
 */
 #define MLC_COREREV0	0	/* 6717a0 */
 #define MLC_COREREV1	1	/* 6726b0 */
 #define MLC_COREREV2	2	/* 6765a0 */
 #define MLC_COREREV3	3	/* 6766a0 */
 #define MLC_COREREV4	4	/* 6711a0 */
 #define MLC_COREREV5	5	/* 6726b1 */
 #define MLC_COREREV6	6	/* 6765a1 */
 #define MLC_COREREV8	8	/* 6764a0 */
 #define MLC_COREREV9	9	/* 6718a0 */
 #define MLC_COREREV10	10	/* 6719a0 */
 #define MLC_COREREV11	11	/* 6776a0 */
 #define MLC_COREREV12	12	/* 6721b0 */
 #define MLC_COREREV13	13	/* 6775a0 */
 #define MLC_COREREV14	14	/* 6718b0 */
 #define MLC_COREREV15	15	/* 6719c0 */
 #define MLC_COREREV16	16	/* 6712a0 */
 #define MLC_COREREV17	17	/* 6721c0 */
 #define MLC_COREREV18	18	/* 6775b0 */

#define MLC_APB_BASE_ADDR_REV0		0x28008000  // 6726 (rev0, 1, 5) and 6711 (rev4)
#define MLC_APB_BASE_ADDR_REV2		0x90005000  // 6765 (rev2, 6)
#define MLC_APB_BASE_ADDR_REV3_8	0x90008000  // 6766 2x2 & 4x4 (rev 3), 677x

#define MLC_APB_BASE_ADDR(osh, corerev, chipid)	(\
	(MLCREV_IS((corerev), MLC_COREREV2) || MLCREV_IS((corerev), MLC_COREREV6)) ? \
		MLC_APB_BASE_ADDR_REV2 : \
	(EMBEDDED_WLAN_CORE(chipid) ? MLC_APB_BASE_ADDR_REV3_8 : \
	(((osh) && (OSL_SLICE(osh) == 1)) ? \
		(MLC_APB_BASE_ADDR_REV0 | SI_SLICE1_ADDR_OFFSET) : MLC_APB_BASE_ADDR_REV0)))

#define MLC_AXI_BASE_ADDR_REV0		0x28700000  // 6726 (rev0, 1, 5) and 6711 (rev4)
#define MLC_AXI_BASE_ADDR_REV2		0x90500000  // 6765 (rev2, 6)
#define MLC_AXI_BASE_ADDR_REV3_8	0x90700000  // 6766 2x2 & 4x4 (rev 3), 677x
#define MLC_AXI_BASE_ADDR(osh, corerev, chipid)	(\
	(MLCREV_IS((corerev), MLC_COREREV2) || MLCREV_IS((corerev), MLC_COREREV6)) ? \
		MLC_AXI_BASE_ADDR_REV2 : \
	(EMBEDDED_WLAN_CORE(chipid) ? MLC_AXI_BASE_ADDR_REV3_8 : \
	(((osh) && (OSL_SLICE(osh) == 1)) ? \
		(MLC_AXI_BASE_ADDR_REV0 | SI_SLICE1_ADDR_OFFSET) : MLC_AXI_BASE_ADDR_REV0)))

#define MLC_AXI_RXMEM_OFFSET		0x00030000  // mlc axi rx memory offset wrt base
/* MLC HWALite Tx Collection memory (6K) is divided into
 * two windows, win1 0x28720000-0x28721000 and win2 0x28721000-0x287217ff
 */
#define MLC_AXI_TXMEM_WIN1_OFFSET	0x00020000  // mlc axi tx memory offset wrt base
#define MLC_AXI_TXMEM_WIN2_OFFSET	0x00021000  // mlc axi tx memory offset wrt base
#define MLC_AXI_IPCMEM_OFFSET		0x00010000  // mlc axi ipc memory offset wrt base
#define MLC_AXI_OEMEM_OFFSET		0x00002000  // mlc axi oemem offset wrt base
#define MLC_AXI_OEMEM_SZ		0x00000400  // mlc axi oemem 1 KByte
#define MLC_AXI_REGION_SZ		0x000fffff  // 1 MByte

//  MLC DMA engines access to host memory via large PCIe window
#define MLC_HOSTADDR64_HI32(_addr_)	((_addr_) | SI_PCIE_DMA_H32) // address[63 ]

#define MLC_PTR2UINT(_ptr_)		((uintptr)(_ptr_))
#define MLC_UINT2PTR(_type_, _uptr_)	((_type_*)(_uptr_))

#if !defined(BCMDMA64OSL) || defined(BCMVADDR32OSL)
#define MLC_AXI_MEM16_FMT		" AXI_MEM16<0x%08x> value<0x%04x>"
#define MLC_AXI_MEM32_FMT		" AXI_MEM32<0x%08x> value<0x%08x>"
#define MLC_UINT_FMT			" <0x%08x> "
#else
#define MLC_AXI_MEM16_FMT		" AXI_MEM16<0x%llx> value<0x%04x>"
#define MLC_AXI_MEM32_FMT		" AXI_MEM32<0x%llx> value<0x%08x>"
#define MLC_UINT_FMT			" <0x%llx> "
#endif /* BCMDMA64OSL && !BCMVADDR32OSL */

#define MLC_RD_MEM32(_name_, _struct_, _mlc_mem_, _sys_mem_) \
({ \
	int _i; \
	volatile uint32 * _src_p = MLC_UINT2PTR(uint32, (_mlc_mem_)); \
	uint32 * _dst_p = (uint32 *)(_sys_mem_); \
	for (_i = 0; _i < sizeof(_struct_) / NBU32; _i++) { \
		*(_dst_p + _i) = *(_src_p + _i); /* AXI Access  */ \
		MLC_DBGMEM(("MLC %s RD_MEM[%p]<0x%08x> val32<0x%08x,%u> %s[%d]\n", \
			_name_, _dst_p + _i, *(_dst_p + _i), \
			*(_src_p + _i), *(_src_p + _i), #_struct_, _i)); \
	} \
})

#define MLC_WR_MEM32(_name_, _struct_, _mlc_mem_, _sys_mem_) \
({ \
	int _i; \
	uint32 * _src_p = (uint32 *)(_sys_mem_); \
	volatile uint32 * _dst_p = MLC_UINT2PTR(uint32, (_mlc_mem_)); \
	for (_i = 0; _i < sizeof(_struct_) / NBU32; _i++) { \
		*(_dst_p + _i) = *(_src_p + _i); /* AXI Access */ \
		MLC_DBGMEM(("MLC %s WR_MEM[%p] val32<0x%08x,%u> %s[%d]\n", _name_, \
			_dst_p + _i, *(_src_p + _i), *(_src_p + _i), #_struct_, _i)); \
	} \
})

#define MLC_RD_MEM16(_name_, _struct_, _mlc_mem_, _sys_mem_) \
({ \
	int _i; \
	volatile uint16 * _src_p = MLC_UINT2PTR(uint16, _mlc_mem_); \
	uint16 * _dst_p = (uint16 *)(_sys_mem_); \
	for (_i = 0; _i < sizeof(_struct_) / sizeof(uint16); _i++) { \
		*(_dst_p + _i) = *(_src_p + _i); /* AXI Access */ \
		MLC_DBGMEM(("MLC %s RD_MEM[%p] val16<0x%04x,%u> %s[%d]\n", _name_, \
			_dst_p + _i, *(_src_p + _i), *(_src_p + _i), #_struct_, _i)); \
	} \
})

#define MLC_WR_MEM16(_name_, _struct_, _mlc_mem_, _sys_mem_) \
({ \
	int _i; \
	uint16 * _src_p = (uint16 *)(_sys_mem_); \
	volatile uint16 * _dst_p = MLC_UINT2PTR(uint16, (_mlc_mem_)); \
	for (_i = 0; _i < sizeof(_struct_) / sizeof(uint16); _i++) { \
		*(_dst_p + _i) = *(_src_p + _i); /* AXI Access */ \
		MLC_DBGMEM(("MLC %s WR_MEM[%p] val16<0x%04x,%u> %s[%d]\n", _name_, \
			_dst_p + _i, *(_src_p + _i), *(_src_p + _i), #_struct_, _i)); \
	} \
})

/*
 * +---------------------------------------------------------------------------+
 *  Section: MLC Register Access in APB space. All accesses are 32bit wide.
 * +---------------------------------------------------------------------------+
 *
 *  Usage example: reference mlc_regs_t in mlc_regs.h
 *
 *  my_val = MLC_RD_REG_NAME(MLCdma, mlc_dev->regs, dma, corecapabilities);
 *  MLC_WR_REG_NAME(MLCipc, mlc_dev->regs, ipc, ap_oobp[ap].lo, (uint32)addr);
 *
 * +---------------------------------------------------------------------------+
 */
typedef volatile uint32 * mlc_reg_addr_t; // 32bit or 64bit address

#define MLC_RD_REG_NAME(_name_, _regs_, _struct_, _field_) \
({ \
	uint32 _v32; \
	STATIC_ASSERT(sizeof((_regs_)->_struct_._field_) == sizeof(uint32)); \
	_v32 = R_REG(NULL, &((_regs_)->_struct_._field_)); \
	MLC_DBGREG(("MLC %s RD_REG[%p] v32[0x%08x %10u] %s::%s\n", _name_, \
		&(_regs_)->_struct_._field_, _v32, _v32, #_struct_, #_field_)); \
	_v32; \
})

#define MLC_RD_REG_ADDR(_name_, _reg_addr_) \
({ \
	uint32 _v32; \
	_v32 = R_REG(NULL, (volatile uint32 *)(_reg_addr_)); \
	MLC_DBGREG(("MLC %s RD_REG[%p] v32[0x%08x %10u] %s\n", \
		_name_, (_reg_addr_), _v32, _v32, #_reg_addr_)); \
	_v32; \
})

#define MLC_RD_REG16_ADDR(_name_, _reg_addr_) \
({ \
	uint16 _v16; \
	_v16 = R_REG(NULL, (volatile uint16 *)(_reg_addr_)); \
	MLC_DBGREG(("MLC %s RD_REG[%p] v16[0x%08x %10u] %s\n", \
		_name_, (_reg_addr_), _v16, _v16, #_reg_addr_)); \
	_v16; \
})

#define MLC_WREG32_OSL(_reg_addr_, _v32_) \
({ \
	STATIC_ASSERT(sizeof(*(_reg_addr_)) == sizeof(uint32)); \
	W_REG(NULL, (_reg_addr_), (_v32_)); \
})

#define MLC_WREG16_OSL(_reg_addr_, _v16_) \
({ \
	STATIC_ASSERT(sizeof(*(_reg_addr_)) == sizeof(uint16)); \
	W_REG(NULL, (_reg_addr_), (_v16_)); \
})

#define MLC_WR_REG_NAME(_name_, _regs_, _struct_, _field_, _v32_) \
({ \
	MLC_DBGREG(("MLC %s WR_REG[%p] v32[0x%08x %10u] %s::%s\n", _name_, \
		&(_regs_)->_struct_._field_, (_v32_), (_v32_), #_struct_, #_field_)); \
	STATIC_ASSERT(sizeof((_regs_)->_struct_._field_) == sizeof(uint32)); \
	W_REG(NULL, &(_regs_)->_struct_._field_, (_v32_)); \
})

#define MLC_WR_REG_ADDR(_name_, _reg_addr_, _v32_) \
({ \
	MLC_DBGREG(("MLC %s WR_REG[%p] v32[0x%08x %10u] %s\n", \
		_name_, (_reg_addr_), (_v32_), (_v32_), #_reg_addr_)); \
	W_REG(NULL, (volatile uint32 *)(_reg_addr_), (uint32)(_v32_)); \
})

#define MLC_UPD_REG_ADDR(_name_, _reg_addr_, _v32_, _upd_) \
({ \
	uint32 _reg_v32; \
	_reg_v32  = MLC_RD_REG_ADDR((_name_), (_reg_addr_)); \
	_reg_v32 &= ~(_upd_##_MASK); \
	_reg_v32 |= ((_v32_) & (_upd_##_MASK)); \
	MLC_WR_REG_ADDR((_name_), (_reg_addr_), _reg_v32); \
})

#define MLC_WR_REG16_NAME(_name_, _regs_, _struct_, _field_, _v16_) \
({ \
	MLC_DBGREG(("MLC %s WR_REG[%p] v16[0x%08x %10u] %s::%s\n", _name_, \
		&(_regs_)->_struct_._field_, (_v16_), (_v16_), #_struct_, #_field_)); \
	MLC_WREG16_OSL(&(_regs_)->_struct_._field_, (_v16_)); \
})

#define MLC_WR_REG16_ADDR(_name_, _reg_addr_, _v16_) \
({ \
	MLC_DBGREG(("MLC %s WR_REG[%p] v16[0x%08x %10u] %s\n", \
		_name_, (_reg_addr_), (_v16_), (_v16_), #_reg_addr_)); \
	W_REG(NULL, (volatile uint16 *)(_reg_addr_), (uint16)(_v16_)); \
})

#define MLC_UPD_REG16_ADDR(_name_, _reg_addr_, _v16_, _upd_) \
({ \
	uint16 _reg_v16; \
	_reg_v16  = MLC_RD_REG16_ADDR((_name_), (_reg_addr_)); \
	_reg_v16 &= ~(_upd_##_MASK); \
	_reg_v16 |= ((_v16_) & (_upd_##_MASK)); \
	MLC_WR_REG16_ADDR((_name_), (_reg_addr_), _reg_v16); \
})

//  Macros for use in mlc_###_regs_dump() functions
#define MLC_RD_REG(_reg_addr_) \
	R_REG(NULL, (volatile uint32 *)(_reg_addr_))
#define MLC_WR_REG(_reg_addr_, _v32_) \
	W_REG(NULL, (volatile uint32 *)(_reg_addr_), (_v32_))

#define _MLC_PR_REG(BUF, _struct_, _field_) \
({ \
	uint32 _v32  = MLC_RD_REG(&dev->regs->_struct_._field_); \
	MLC_BPRINT(BUF, "\t"MLC_UINT_FMT" [0x%08x %10u] %s\n", \
		MLC_PTR2UINT(&dev->regs->_struct_._field_), _v32, _v32, #_field_); \
})
#define MLC_PR_REG(_struct_, _field_) \
	_MLC_PR_REG(NULL, _struct_, _field_)
#define MLC_BPR_REG(_buf_, _struct_, _field_) \
	_MLC_PR_REG(_buf_, _struct_, _field_)
#define MLC_BPR_REG_ADDR(_buf_, _reg_addr_) \
({ \
	uint32 _v32  = MLC_RD_REG((_reg_addr_)); \
	MLC_BPRINT(_buf_, "\t"MLC_UINT_FMT" [0x%08x %10u]\n", \
		MLC_PTR2UINT((_reg_addr_)), _v32, _v32); \
})

/*
 * +---------------------------------------------------------------------------+
 *  Section: MLC Pager used by S2S and H2S
 * +---------------------------------------------------------------------------+
 */
typedef enum mlc_pgr_op_mode                // Pager Operational Mode
{
	mlc_pgr_op_mode_disabled_e      = 0,    // Disabled
	mlc_pgr_op_mode_autonomous_e    = 1,    // MLC autonomously pages in vacant
	mlc_pgr_op_mode_directed_e      = 2,    // SW directs a page-in into slot
	mlc_pgr_op_mode_max_e           = 3
} mlc_pgr_op_mode_t;

typedef enum mlc_pgr_op_role
{
	mlc_pgr_op_role_disabled_e      = 0,
	mlc_pgr_op_role_consumer_e      = 1,
	mlc_pgr_op_role_producer_e      = 2,
	mlc_pgr_op_role_prodcons_e      = 3
} mlc_pgr_op_role_t;

//  In autonomous mode, SW writes 0xFFFF into a slot_ctrl to indicate that
//  the message in the slot has been consumed and the slot is vacated
#define MLC_PGR_MSG_VACATE          (0xFFFF)
//  MLC records in a slot_status that a DMA is ongoing.
#define MLC_PGR_IN_DMAXFER          (0xFFFF)

/*
 * +---------------------------------------------------------------------------+
 *  Section: MLC S2S messaging
 * +---------------------------------------------------------------------------+
 */
// S2S Ring Element size if broken into lo 10 bits in ctl and hi 3 bits in cfg
#define MLC_S2S_ELEM_SIZE_LO10_SHIFT    0
#define MLC_S2S_ELEM_SIZE_LO10_MASK     (0x3FF << MLC_S2S_ELEM_SIZE_LO10_SHIFT)
#define MLC_S2S_ELEM_SIZE_HI3_SHIFT     10
#define MLC_S2S_ELEM_SIZE_HI3_MASK      (0x7 << MLC_S2S_ELEM_SIZE_HI3_SHIFT)

/*
 *  S2S registers are arranged in a two dimensional array, indexed by an apix
 *  and S2S priority.
 *    On MAP: apix is peer AAP's mlo_unit - 1, for both M2A and A2M directions
 *    On AAP: apix is always 0, as there are rings only to/from MAP.
 *
 *  Mapping of mlc_regs::s2s[_apix_][_s2s_prio_] into a 6bit position for use
 *  in intstatus/mask handling of S2S write index update and mailbox DMA done.
 */
//  Given an apix and s2s_prio, determine the s2s register in a 6bit bitmap
#define MLC_S2S_REGS_BITMAP(_apix_, _s2s_prio_) \
	(1U << (((_apix_) * MLC_S2S_MAX) + (_s2s_prio_)))
//  Give a s2s register set index, determine the apix and s2s_prio
#define MLC_S2S_REGS_PEER(_reg_idx_)    ((_reg_idx_) >> 1)
#define MLC_S2S_REGS_PRIO(_reg_idx_)    ((_reg_idx_) & (MLC_S2S_MAX - 1))

/*
 * +---------------------------------------------------------------------------+
 *  Section: MLC H2S Status transfer
 * +---------------------------------------------------------------------------+
 */
// CAUTION: LMAC directly references mlc_regs offsets 0x800, 0x870 and 0x8E0
// H2S PRODUCER ALWAYS USES mlc_regs::h2s[MLC_H2S_REGS_PROD = 0][ring_idx]
#define MLC_H2S_REGS_PROD               0

// H2S Ring Element size if broken into lo 10 bits in ctl and hi 3 bits in cfg
#define MLC_H2S_ELEM_SIZE_LO10_SHIFT    0
#define MLC_H2S_ELEM_SIZE_LO10_MASK     (0x3FF << MLC_H2S_ELEM_SIZE_LO10_SHIFT)
#define MLC_H2S_ELEM_SIZE_HI3_SHIFT     10
#define MLC_H2S_ELEM_SIZE_HI3_MASK      (0x7 << MLC_H2S_ELEM_SIZE_HI3_SHIFT)

/*
 *  H2S Registers are arranged in a two dimensional array indexed by an apix
 *  and the H2S_SVC index (see mlc_export.h). A total of 16 mlc_h2s_regs sets.
 *
 *  A register set may be used for producer and consumer end-points.
 *
 *  mlc_regs::top::h2s::intStatus bits  0..15 are for WR index update, and,
 *                                bits 16..31 are for MBX Pager DMA Done
 *
 *    On MAP: All H2S_SVC have HW producer and SW consumer on MAP.
 *            For-each AAP, two consumers (PHYRXPKT, TXULTRIG) are on MAP
 *    On AAP: First 3 H2S_SVC have HW producer on AAP.
 *            4th SVC (TXSTATUS) does not exist on AAPs.
 *            Consumer for first two SVC (PHYRXPKT, TXULTRIG) are on MAP
 *            Consumer for third SVC (RATE_SEL) is on self AAP.
 *
 *
 *    H2S Register Sets and bits in mlc_regs::top::h2s::<intstatus, intmask>:
 *
 *    REGS  WR_IDX  MBX_DMA SVC_IDX Comments
 *    ====  ======  ======= ======= ==============================

 *    On MAP,
 *    0..3  00..03  16..19  0..3    MAP is producer and consumer
 *    4..5  04..05  20..21  0..1    MAP is consumer of AAP1 PHYRXPKT TXULTRIG
 *    8..9  08..09  24..25  0..1    MAP is consumer of AAP2 PHYRXPKT TXULTRIG
 *   10..11 10..11  28..29  0..1    MAP is consumer of AAP3 PHYRXPKT TXULTRIG
 *
 *    On each AAP,
 *       2       2      18     2    AAP is producer and consumer of RATE_SEL
 */

// On MAP: _apix_ is the mlo_unit. On any AAP: _apix_ is always 0
#define MLC_H2S_INT_BITPOS(_apix_, _svc_idx_) \
	(((_apix_) * MLC_H2S_MAX) + (_svc_idx_))
#define MLC_H2S_REGS_BITMAP(_apix_, _svc_idx_) \
	(1 << MLC_H2S_INT_BITPOS((_apix_), (_svc_idx_)))

//  Give a h2s register set index, determine the apix and Status service index
#define MLC_H2S_REGS_PEER(_reg_idx_)    ((_reg_idx_) >> 2)
#define MLC_H2S_REGS_SVC_IDX(_reg_idx_) ((_reg_idx_) & (MLC_H2S_MAX - 1))

/*
 * +---------------------------------------------------------------------------+
 *  Section: MLC messaging over PCIE
 * +---------------------------------------------------------------------------+
 */

//  MLC Rev0 supports InterAP Mem2Mem DMA transfer over PCIE of 1 KBytes
#define MLC_IPC_OEMEM_SIZE        (1024)  // 1 KBytes
#define MLC_IPC_OEMEM_LOCAL(addr) (addr)
#define MLC_IPC_OEMEM_MBOX(addr)  ((addr) + MLC_IPC_OEMEM_SIZE)
#define MLC_IPC_OEMEM_TOT_SIZE    (MLC_IPC_OEMEM_SIZE * 2)

//  MLC IPC well known commands implemented in MLC hardware
typedef enum mlc_ipc_trs_cmd
{
	mlc_ipc_trs_control_wdog_e  = 0x00, // Feed MLC Watchdog and FWD to next AP

	mlc_ipc_trs_access_rd_reg_e = 0x01, // Read from a peer register
	mlc_ipc_trs_access_wr_reg_e = 0x02, // Write to a peer register
	mlc_ipc_trs_access_pz_reg_e = 0x03, // Poll a peer register for == 0
	mlc_ipc_trs_access_pl_reg_e = 0x04, // Poll a peer register for != 0
	mlc_ipc_trs_access_rd_mem_e = 0x05, // Read from peer memory - max 32b value
	mlc_ipc_trs_access_wr_mem_e = 0x06, // Write to peer memory - max 32b value
	mlc_ipc_trs_access_rd_dma_e = 0x07, // DMA Read from peer memory - max 1KB
	mlc_ipc_trs_access_wr_dma_e = 0x08, // DMA Write to peer memory - max 1KB
	mlc_ipc_trs_access_rd_tbl_e = 0x09, // Read from a peer HW Table - max 1KB
	mlc_ipc_trs_access_wr_tbl_e = 0x0A, // Write to a peer HW Table - max 1KB

	mlc_ipc_trs_cmd_last_rsvd_e = 0x1F, // Last Well known Hardware command
	mlc_ipc_trs_cmd_software_e  = 0x20, // Software Defined command

	mlc_ipc_trs_control_halt_e  = 0xFF  // Halt all Core request
} mlc_ipc_trs_cmd_t;

//  MLC transaction flags interpreted by MLC hardware
typedef enum mlc_ipc_trs_flag
{
	mlc_ipc_trs_cpu_interrupt_e = (1 << 0), // Interrupt on reception
	mlc_ipc_trs_fail_response_e = (1 << 1), // Respond with a failure
	mlc_ipc_trs_form_response_e = (1 << 2), // Transaction is a Response type
	mlc_ipc_trs_need_response_e = (1 << 3), // Transaction needs explicit RSP
	mlc_ipc_trs_flag_reserved_e = (1 << 4)  // for future use
} mlc_ipc_trs_flag_t;

//  MLC 16 Byte Transaction Register Set layout
#define MLC_IPC_TRS_WORDS           4         // 16 Byte TRS
#define MLC_IPC_TRS_BYTES           (MLC_IPC_TRS_WORDS * NBU32)

typedef union mlc_ipc_trs                     // 4 registers in a TRS
{
	uint8   u8[MLC_IPC_TRS_BYTES];            //  16 Bytes
	uint32 u32[MLC_IPC_TRS_WORDS];            //   4 Words

	struct {
		union {
			struct {                          // +----- word #0
				uint8  cmd;                   // Command
				uint8  seq   : 4;             // Sequence number
				uint8  retry : 4;             // retry cnt
				uint8  sa    : 2;             // Source AXI
				uint8  da    : 2;             // Destination AXI
				uint8  id    : 4;             // TRS Id
				uint8  intv  : 3;             // Interrupt value
				uint8  flags : 5;             // mlc_ipc_trs_flag_t
			};
			uint32     cmd_word;              // WRITE Issues Transaction
			uint32     word0;
		}; // u32[0]
		union {                               // +----- word #1
			uint32     value;                 // Access RD/WR command Value
			uint32     mask;                  // Access Poll command's mask
			struct {
				uint16 xfer;                  // Access transfer length
				uint16 offset;		// only for chip corerev >= 141
			};
			uint32     word1;
		}; // u32[1]
		union {                               // +----- word #2
			uint32     daddr32;               // 32bit address in peer
			uint32     word2;
			uint32     haddr64_lo;            // 64bit address low in peer
		}; // u32[2]
		union {                               // +----- word #3
			uint32     word3;
			uint32     haddr64_hi;            // 64bit address hi in peer
		}; // u32[3]
	};
} mlc_ipc_trs_t;

#define MLC_IPC_GRP_SIZE               (MLC_IPC_OEMEM_SIZE/2)
#define MLC_IPC_GRP_SIZE_MAX           ROUNDDN(MLC_IPC_OEMEM_SIZE-NBU32, MLC_IPC_TRS_BYTES)
typedef struct mlc_ipc_trs_grp
{
	uint16          trs_seq;
	uint16          trs_bytes;
	void          * trs_base;
	mlc_ipc_trs_t * trs_cur;
} mlc_ipc_trs_grp_t;

#define MLC_IPC_TRS_CMD_SHIFT          (0)
#define MLC_IPC_TRS_CMD_MASK           (0xFF << MLC_IPC_TRS_CMD_SHIFT)
#define MLC_IPC_TRS_SEQ_SHIFT          (8)
#define MLC_IPC_TRS_SEQ_MASK           (0xFF << MLC_IPC_TRS_SEQ_SHIFT)
#define MLC_IPC_TRS_SA_SHIFT           (16)
#define MLC_IPC_TRS_SA_MASK            (0x3 << MLC_IPC_TRS_SA_SHIFT)
#define MLC_IPC_TRS_DA_SHIFT           (18)
#define MLC_IPC_TRS_DA_MASK            (0x3 << MLC_IPC_TRS_DA_SHIFT)
#define MLC_IPC_TRS_ID_SHIFT           (20)
#define MLC_IPC_TRS_ID_MASK            (0xF << MLC_IPC_TRS_ID_SHIFT)
#define MLC_IPC_TRS_INTV_SHIFT         (24)
#define MLC_IPC_TRS_INTV_MASK          (0x7 << MLC_IPC_TRS_INTV_SHIFT)
#define MLC_IPC_TRS_FLAGS_SHIFT        (27)
#define MLC_IPC_TRS_FLAGS_MASK         (0x1F << MLC_IPC_TRS_INTV_SHIFT)

/*
 *  MLC IPC Interrupt Status and Interrupt Mask layout
 *
 *  MLC OE Int[Status,Mask] uses the TRS::INTV based on the receiving TRS::ID
 *    oe_intstatus |= (1 << (TRS::INTV + MLC_IPC_TRS#_INTV_OFFSET)
 *
 *  1st Byte carries the INTV from TRS01
 *  2nd Byte carries the INTV from TRS23
 *  2rd Byte carries the INTV from TRS45
 *
 *  6 bits[24..29] serve as a bitmap to indentify the TRS that have pending INT
 *
 *  bit30 : WDOG expiry
 *  bit31 : HALT command received
 */

typedef union mlc_ipc_int
{
	uint32  u32;
	struct {
		uint8	trs_intv[3];    // Indexed by TRS01, TRS23, and TRS45
		uint8   trs_id_map : 6; // Bitmap of TRS to be serviced
		uint8   wdog       : 1; // WDOG timeout
		uint8   halt       : 1; // MLC_IPC_TRS_CONTROL_HALT Request received
	};
} mlc_ipc_int_t;

#define MLC_IPC_TRS01_INTV_OFFSET      (0)
#define MLC_IPC_TRS23_INTV_OFFSET      (8)
#define MLC_IPC_TRS45_INTV_OFFSET      (16)

#define MLC_IPC_INT_TRS_ID_MAP_SHIFT   (24)
#define MLC_IPC_INT_TRS_ID_MAP_MASK    (0x3F << MLC_IPC_INT_TRS_ID_MAP_SHIFT)
#define MLC_IPC_INT_WDOG_SHIFT         (30)
#define MLC_IPC_INT_WDOG_MASK          (0x1 << MLC_IPC_INT_WDOG_SHIFT)
#define MLC_IPC_INT_HALT_SHIFT         (31)
#define MLC_IPC_INT_HALT_MASK          (0x1 << MLC_IPC_INT_HALT_SHIFT)

//  Mailbox TRS Request command word's 3bit INTV is expanded into an 8bit map
//  ID0 ID1 into bits 0..7; ID2 ID3 into bits 8..15; ID4, ID5 into bits 16..24
#define MLC_IPC_TRS_ID_INTV(_trs_id_, _trs_intv_) \
	(1 << ((((_trs_id_) >> 1) * 8) + (_trs_intv_)))

//  Mailbox is made of a pair of TxTRS and RxTRS.
//  Each Mailbox is either a Request Initiator or Request Responder
#define MLC_IPC_TRS_ID_MAX             (MLC_MBOX_MAX)
#define MLC_IPC_TRS_ID_MAP(_trs_id_)   (1 << (_trs_id_))

#ifdef DONGLEBUILD
// Transfer message via BME H2D user to circular ring over PCIe
// src is uint64 host address, dst is uint64 dongle address
#define MLC_XFER_H2D(osh, key, src_haddr_u64, dst_daddr_u64, len)  \
({ \
	uint32 eng_idx, _key; \
	_key = ((key) == BME_INVALID) ? bme_get_key((osh), BME_USR_H2D) : (key); \
	eng_idx = bme_copy64((osh), _key, (src_haddr_u64), (dst_daddr_u64), (len)); \
	bme_sync_eng((osh), eng_idx); \
})

// Transfer message via BME D2H user to circular ring over PCIe
// src is uint64 dongle address, dst is uint64 host address
#define MLC_XFER_D2H(osh, key, src_daddr_u64, dst_haddr_u64, len)  \
({ \
	uint32 eng_idx, _key; \
	_key = ((key) == BME_INVALID) ? bme_get_key((osh), BME_USR_D2H) : (key); \
	eng_idx = bme_copy64((osh), _key, (src_daddr_u64), (dst_haddr_u64), (len)); \
	bme_sync_eng((osh), eng_idx); \
})

#define MLC_XFER_D2H_WAIT(osh, key, src_daddr_u64, dst_haddr_u64, len)  \
({ \
	uint32 eng_idx, _key; \
	_key = ((key) == BME_INVALID) ? bme_get_key((osh), BME_USR_D2H) : (key); \
	eng_idx = bme_wcopy64((osh), _key, (src_daddr_u64), (dst_haddr_u64), (len)); \
	bme_sync_eng((osh), eng_idx); \
})

/* Consumer transfers data to it's local memory */
#define MLC_XFER_CONS		MLC_XFER_H2D
/* Producer transfers data to consumer ipc memory */
#define MLC_XFER_PROD		MLC_XFER_D2H
#define MLC_XFER_PROD_WAIT	MLC_XFER_D2H_WAIT

/* Allocate Host Memory for MLC rings through HME service */
#define MLC_IPC_RING_ALLOC(dev, ring, ring_buf, size, align, bound, usr, _elem_size, _elems_max) \
({ \
	uint64 haddr_u64; \
	uint64 haddr_va_u64; \
	(ring).haddr64 = hme_get(HME_USER_MLOIPC, size); \
	if (HADDR64_IS_ZERO((ring).haddr64)) \
	{ \
		MLC_ERROR(("[%s] BHM alloc failure for %u bytes\n", \
			__FUNCTION__, size)); \
		MLC_ASSERT(!HADDR64_IS_ZERO((ring).haddr64)); \
	} \
	HADDR64_TO_U64((ring).haddr64, haddr_u64); \
	haddr_va_u64 = hme_phy2virt(HME_USER_MLOIPC, haddr_u64); \
	HADDR64_FROM_U64((ring).haddr64_va, haddr_va_u64); \
	BCM_REFERENCE(align); \
	BCM_REFERENCE(bound); \
	(ring).elem_size = (_elem_size); \
	(ring).elems_max = (_elems_max); \
})

/* Release Host Memory */
#define MLC_IPC_RING_FREE(dev, ring, ring_buf, size) \
({ \
	hme_put(HME_USER_MLOIPC, size, (ring).haddr64); \
	(ring).elem_size = -1; \
	(ring).elems_max = -1; \
})

#else /* ! DONGLEBUILD */

/* IN NIC mode, both src and dst will be host ddr address */
#define MLC_XFER_CONS(osh, key, src_haddr_u64, dst_haddr_u64, len)  \
({ \
	memcpy((void *)(dst_haddr_u64), (void *)(src_haddr_u64), (len)); \
})

#define MLC_XFER_PROD(osh, key, src_haddr_u64, dst_haddr_u64, len)  \
({ \
	memcpy((void *)((uintptr)(dst_haddr_u64)), (void *)((uintptr)(src_haddr_u64)), (len)); \
})

#define MLC_XFER_PROD_WAIT   MLC_XFER_PROD
/* Allocate and initialize a producer/consumer ring */
#define MLC_IPC_RING_ALLOC(dev, ring, ring_buf, size, align, bound, usr, _elem_size, _elems_max) \
({ \
	mlc_host_alloc((dev), (&ring_buf), (size), (align), (bound), (usr)); \
	HADDR64_FROM_U64((ring).haddr64, (ring_buf).haddr_u64); \
	HADDR64_FROM_U64((ring).haddr64_va, (ring_buf).haddr_va_u64); \
	(ring).elem_size = _elem_size; \
	(ring).elems_max = _elems_max; \
})
#define MLC_IPC_RING_FREE(dev, ring, ring_buf, size) \
({ \
	mlc_host_free(dev, (&ring_buf)); \
	HADDR64_ZERO((ring).haddr64); \
	HADDR64_ZERO((ring).haddr64_va); \
	(ring).elem_size = -1; \
	(ring).elems_max = -1; \
	BCM_REFERENCE(size); \
})
#endif /* ! DONGLEBUILD */
#endif /* __mlc_defs_h_included__ */
