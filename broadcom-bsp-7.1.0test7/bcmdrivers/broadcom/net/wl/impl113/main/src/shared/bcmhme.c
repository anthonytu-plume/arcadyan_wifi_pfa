/*
 * Broadcom Full Dongle Host Memory Extension (HME)
 * Implementation of the Interface to manage Host Memory Extensions.
 *
 * Boot Host Memory (BHM)
 * ----------------------
 * DHD may provide a Boot Host Memory (BHM) which HME will use to carve out HME
 * regions during the PCIe IPC BIND Phase. If the BHM is not sufficient, then
 * DHD will allocate the HME regions after BIND phase and pass them to HME in
 * the PCIe IPC LINK Phase. Large HME regions should leverage BHM regions.
 *
 * Linux bootargs_append "cma=48M" may be used to reserve memory for all DHD
 * interfaces at Linux Boot Time. Each DHD interface carves it's BHM from this
 * reserved Linux Contiguous Memory Allocator (CMA). In MLO, the DHD interface
 * managing the MainAP may carve a larger region compared to the DHD interfaces
 * managing the AuxilaryAPs. Each DHD provides the Boot Host Memory to the
 * dongle via a BHM TLV (See BHM_LOCATION_TLV_SIGNATURE and bhm_location_tlv_g)
 *
 * If bootargs_append cma is not specified, then all HME regions are allocated
 * by DHD and susceptible to failures due to runtime fragmentation at the time
 * of dhd module loading.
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
 * $Id: bcmhme.c 880518 2026-10-13 21:14:58Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 */

#include <osl.h>
#include <bcmhme.h>
#include <bcmpcie.h>
#include <bcmmsgbuf.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <sbtopcie.h> // sbtopcie_cpy32()
#include <rte_cons.h> // hnd_cons_add_cmd()

#if defined(BCM_HMO_EVENT)
#include <rte.h>
#endif /* BCM_HMO_EVENT */

#ifdef HNDPQP
#include <hnd_pqp.h>
#endif
#ifdef HNDBMP
#include <hndbmp.h>
#define HME_BMPSVC_BUILD
#endif /* HNDBMP */

#ifdef SW_PAGING
#include <swpaging.h>
#define HME_HMOSWP_BUILD
#ifdef SW_PAGING_SWAP
#define HME_RWSWAP_BUILD
#ifdef DVMETA_OFFLOAD
#define HME_DVMETA_OFFLOAD_BUILD
#endif /* DVMETA_OFFLOAD */
#endif /* SW_PAGING_SWAP */
#endif /* SW_PAGING */

#ifdef HEAPMT_OFFLOAD
#include <rte_heap.h>
#define HME_HEAPMT_OFFLOAD_BUILD
#endif /* HEAPMT_OFFLOAD */

#ifdef BCMHWA
#include <hwa_lib.h>
#endif

#ifdef BCM_HMO_RU_CFG
#include <wlc_types.h>
#include <wlc_musched.h>
#endif /* BCM_HMO_RU_CFG */

/**
 * +--------------------------------------------------------------------------+
 *  Revision History
 * +--------------------------------------------------------------------------+
 *   1      HME Service : Users SCRMEM, PKTPGR, MACIFS, LCLPKT
 *   2      User CSIMON : Channel State Information
 *   3      User HMOSWP : Host Memory Offload - SW_PAGING
 *   4      User MBXPGR : Status Transfer Mailbox Pager - STS_XFER with MBX
 *   5      User PSQPKT : Power Save Queue Packet Storage Offload
 *   6      PCIE IPC 84 : Allow variable number of Users, in PCIE IPC rev 0x84
 *   7      BHM Support : Support Carving from Boot Host Memory
 *   8      User HMOSCB : Host memory offloading of SCB
 *   9      User LOWMAC : Host memory for lower MAC resources
 *   10     User CLSBUF : Upper-MAC Console Log Streaming buffer
 *   11     BMP Service : BMP users AMPDU RxReorder Queue, Repay IV Trace Window
 *   12     User HMOPPR : Host memory offloading of PPR
 *   13     User MACDBG : Host memory offloading of MACDBG dump
 *   14     User RU_CFG : Host memory offloading of RU configuration tables
 *   15     User SCMEAS : Host memory offloading of Scan measurement
 *   16     User HMOEVT : Host memory offloading of Brcm Event buffer
 *   17     User MLOIPC : Host memory for MLO IPC rings
 *   18     User RATEMM : Host memory for RateMem offload
 *   19	    User MUSTAT : Host memory for ULMU stats
 *   20     User PTEXTN : Host memory for PktTag extension
 *   21	    User NVVARS : Host memory for nvram vars
 *   22     User WLANCM : WLAN Channel Mirror(WCM)
 *   23     User RWSWAP : MMU Based Host Memory Offload with R/W Data
 *   24                 : Remove the use of NVVARS
 *   25                 : Remove the use of HMOPPR
 *   26     User DVMETA : RWSWAP memory allocation meta data
 *   27     User HEAPMT : HEAP MeTadata offload
 * +--------------------------------------------------------------------------+
 */
#define HME_VERSION                 (27)

#ifdef	BCM_HMO_ULMU_STATS
#define HME_ULMU_STATS_BUILD
#endif

/* Variable number of HME users is supported post PCIe IPC Version 4 */
#define HME_HADDR64_TBLSZ           (sizeof(haddr64_t) * HME_USERS_TOTAL)

#ifdef  BCM_CSIMON
#define HME_CSIMON_BUILD
#endif

#ifdef  BCM_WCM
#define HME_WCM_BUILD
#endif

#ifdef	WL_AIR_IQ
#define HME_AIRIQ_BUILD
#endif

#ifdef  FTM_11AZ
#define HME_RNGCSI_BUILD
#endif

#ifdef BCMHWA
#define HME_PKTPGR_BUILD
#ifndef HME_MACIFS_BUILD
#define HME_MACIFS_BUILD
#endif
#endif /* BCMHWA */

#if defined(HNDPQP) && !defined(HWA_PKTPGR_PQP)
#define HME_PSQPKT_BUILD
#endif /* HNDPQP && !HWA_PKTPGR_PQP */

#ifdef BCM_SBFTBL
#include <wlc_types.h>
#include <wltunable.h>
#include <wlc_sbf.h>
#define HME_SBFTBL_BUILD
#endif /* BCM_SBFTBL */

/** Scratch Memory: always present */
#ifndef HME_USER_SCRMEM_BYTES
#define HME_USER_SCRMEM_BYTES       PCIE_IPC_HME_PAGE_SIZE // default 4 KBytes
#endif

/** BCMHWAPP: PacketPager BM */
#ifdef HME_PKTPGR_BUILD
#ifndef HME_USER_PKTPGR_BYTES
#define HME_USER_PKTPGR_BYTES       HWA_PKTPGR_HME_SIZE
#endif /* HME_USER_PKTPGR_BYTES */
#endif /* HME_PKTPGR_BUILD */

/** BCMHWAPP: (37 Users) 154 AQM+TxDMA TxFIFOs + 3 RxFIFOs */
#ifndef HME_USER_MACIFS_BYTES
#define HME_USER_MACIFS_BYTES       (2 * 1024 * 1024)
#endif

/** HNDPQP: PowerSave and Suppression Queue offload using Packet Queue Pager */
#ifndef HME_USER_PSQPKT_BYTES
#define HME_USER_PSQPKT_BYTES       PQP_HME_SZ
#endif /* HME_USER_PSQPKT_BYTES */

/** HNDMBX: Mailboxes in DDR with Mail Pager to Dongle SysMem */
#if defined(HNDMBX) || STS_XFER_HWMBX
#ifndef HME_USER_MBXPGR_BYTES
#include <hndmbx.h>
#define HME_USER_MBXPGR_BYTES       MBX_HME_BYTES_MAX
#endif
#define HME_MBXPGR_BUILD
#endif /* HNDMBX || STS_XFER_HWMBX */

#ifdef HME_CSIMON_BUILD
#include <bcm_csimon.h>     /** CSIMON: Channel State Information Monitor */
#define HME_USER_CSIMON_BYTES       CSIMON_IPC_HME_BYTES
#endif /* HME_CSIMON_BUILD */

#ifdef HME_WCM_BUILD
#include <bcm_wcm.h>     /** WCM: WLAN Channel Mirror */
#define HME_USER_WCM_BYTES       WCM_IPC_HME_BYTES
#endif /* HME_WCM_BUILD */
#ifdef HME_AIRIQ_BUILD
#ifdef WL11BE
#define HME_USER_AIRIQ_BYTES       (2 * 1024 * 1024)
#else
#define HME_USER_AIRIQ_BYTES       0
#endif /* WL11BE */
#endif /* HME_AIRIQ_BUILD */

#ifdef HME_RNGCSI_BUILD
#define RNGCSI_IPC_HME_BYTES 8192 * 32 //CIR_BFR_ENTRY_SIZE * CIR_BFR_NUM_ENTRIES
#define HME_USER_RNGCSI_BYTES       RNGCSI_IPC_HME_BYTES
#endif /* HME_RNGCSI_BUILD */

#ifdef HME_SBFTBL_BUILD
#define HME_USER_SBFTBL_BYTES       SBFTBL_HME_BYTES
#endif /* HME_SBFTBL_BUILD */

#ifdef  BCM_HMOSCB
#define HME_HMOSCB_BUILD
#endif

#ifdef  BCM_HMO_MACDBG
#define HME_HMOMACDBG_BUILD
#endif

#ifdef  BCM_HMO_RU_CFG
#define HME_HMORU_CFG_BUILD
#endif

#ifdef  BCM_HMO_SCMEAS
#define HME_HMOSCMEAS_BUILD
#endif

#ifdef WL_SMAC
#define HME_LOWMAC_BUILD
#endif

#ifdef BCM_HMO_PHY_REFRESH
#define HME_HMOPHYREFRESH_BUILD
#endif

#ifdef BCM_HMO_RATEMM
#define HME_HMORATEMM_BUILD
#endif

#ifdef BCM_PTEXTN
#define HME_PTEXTN_BUILD
#endif

/** Lower MAC area */
#ifndef HME_USER_LOWMAC_BYTES
#define HME_USER_LOWMAC_BYTES       PCIE_IPC_HME_PAGE_SIZE // 4 KBytes
#endif

/* HNDUCLS: Upper-MAC Console Log Streaming */
#if defined(HNDUCLS)
#define HME_CLSBUF_BUILD
#define HME_USER_CLSBUF_BYTES      (UCLS_RING_DEPTH * UCLS_RING_SIZE)
#endif /* HNDUCLS */

/* BCM_HMO_EVENT or BCM_HMO_EVENT_RING */
#if defined(BCM_HMO_EVENT) || defined(BCM_HMO_EVENT_RING)
#define HME_HMOEVENT_BUILD
#define HME_USER_HMOEVT_BYTES      (HMO_EVENT_RING_DEPTH * HMO_EVENT_RING_SIZE)
#endif /* BCM_HMO_EVENT || BCM_HMO_EVENT_RING */

/** BMPSVC: Buffer Memory Pager Service */
#ifdef HME_BMPSVC_BUILD
#ifndef HME_USER_BMPSVC_BYTES
#define HME_USER_BMPSVC_BYTES      BMP_HME_SIZE
#endif /* HME_USER_BMPSVC_BYTES */
#endif /* HME_BMPSVC_BUILD */

/** MLOIPC: Host memory for MLC rings */
#ifdef BCMMLC
#define HME_MLOIPC_BUILD
#define HME_USER_MLOIPC_BYTES      (700 * 1024)		// 300K (H2S) + 400K (S2S)
#endif

#if defined(BCMMLO) && !defined(BCMQT)
#define HME_MAPIFS_BUILD
#endif /* BCMMLO && ! BCMQT */

#define HME_NOOP                    do { /* no-op */ } while(0)
#define HME_PRINT                   printf

/** Conditional Compile: Designer builds for extended debug and statistics */
// #define HME_DEBUG_BUILD
// #define HME_STATS_BUILD

#define HME_CTRS_RDZERO             /* Clear On Read */
#if defined(HME_CTRS_RDZERO)
#define HME_CTR_ZERO(_ctr_)         (_ctr_) = 0U
#else
#define HME_CTR_ZERO(_ctr_)         HME_NOOP
#endif

#if defined(HME_DEBUG_BUILD)
#define HME_ASSERT(expr)            ASSERT(expr)
#define HME_DEBUG(expr)             expr
#else  /* ! HME_DEBUG_BUILD */
#define HME_ASSERT(expr)            HME_NOOP
#define HME_DEBUG(expr)             HME_NOOP
#endif /* ! HME_DEBUG_BUILD */

#if defined(HME_STATS_BUILD)
#define HME_STATS(expr)             expr
#define HME_STATS_ZERO(ctr)         HME_CTR_ZERO(ctr)
#else  /* ! HME_STATS_BUILD */
#define HME_STATS(expr)             HME_NOOP
#define HME_STATS_ZERO(expr)        HME_NOOP
#endif /* ! HME_STATS_BUILD */

// +--- HME typedefs and data structures -------------------------------------+
struct hme_user;

typedef enum hme_state              // per HME user runtime state
{
	HME_USER_ISUP = 0,
	HME_BIND_PEND = 1 << 0,
	HME_LINK_PEND = 1 << 1
} hme_state_t;

// Allocator and deallocator function handler types
typedef haddr64_t (*hme_mgr_get_fn_t)(struct hme_user *hme_user, size_t bytes);
typedef int       (*hme_mgr_put_fn_t)(struct hme_user *hme_user, size_t bytes,
                                      haddr64_t free_haddr);

// HME memory manager: Segment carving
typedef struct hme_mgr_sgmt
{
	uint32             front;       // offset where to carve next block
	uint32             bytes;       // total free bytes available
} hme_mgr_sgmt_t;

// HME memory manager: Pool of fixed sized blocks
typedef struct hme_mgr_pool
{
	uint16             item_size;   // size of each item in pool
	uint16             items_max;   // total number of items in pool
	struct bcm_mwbmap *mwbmap;      // hierarchical multi word bitmap
} hme_mgr_pool_t;

// HME memory manager: Split-coalesce paradigm
typedef struct hme_mgr_spcl
{
	uint32             wip;
} hme_mgr_spcl_t;

// Per HME User runtime state
typedef struct hme_user
{
	uint8               state;      // hme_state_t
	uint8               policy;     // hme_mgr_policy_t: none, pool, sgmt,
	uint16              pages;      // requested number of PCIE IPC pages
	uint32              bytes;      // size in bytes
					// allocated by host or carved from BHM
	haddr64_t           haddr64;    // base address in host memory

	hme_mgr_get_fn_t    get_fn;     // allocator function handler
	hme_mgr_put_fn_t    put_fn;     // deallocator function handler

	union {                         // Memory manager options
		hme_mgr_sgmt_t  sgmt;       // + segment carving
		hme_mgr_pool_t  pool;       // + pool of fixed size blocks
		hme_mgr_spcl_t  spcl;       // + split-coalesce
	} mgr;

	uint32              bhm_offset; // Offset from BHM base addr
	uint8               sbtopcie_usr; // SBTOPCIE user setup for the HME memory
	uint8               class;      // hme_class_t
	uint16              sgmt_avail;
	pcie_ipc_hme_sgmt_t *sgmts;

#if defined(HME_STATS_BUILD)        // Statistic
	uint32              get_stat;   // hme_alloc() invocation count
	uint32              put_stat;   // hme_free()  invocation count
	uint32              bad_stat;   // resource allocation failure count
	uint32              err_stat;   // system error count e.g. not up
#endif   /* HME_STATS_BUILD */

} hme_user_t;

// PCIE_IPC_VERSION 4 and above, structure passed to DHD via PCIE IPC
typedef struct hme_pcie_ipc {
	pcie_ipc_hme_t      hme;
	pcie_ipc_hme_user_t hme_user[HME_USERS_TOTAL];
} hme_pcie_ipc_t;

/** See PCIE_IPC_HME_SIZE(_users_) in bcmpcie.h */
#define HME_PCIE_IPC_SIZE           (sizeof(hme_pcie_ipc_t))

// Chipset wide HME Runtime State
typedef struct hme_sys
{
	hme_user_t          user[HME_USERS_TOTAL];
	int                 bme_key[BME_USR_MAX];
	osl_t             * osh;        // backplane hnd_osh
	hme_pcie_ipc_t      pcie_ipc;   // passed via PCIe IPC rev 0x84 to DHD
	pcie_ipc_t        * pcie_ipc_p; // system bus owned pcie_ipc

	uint32              req_pages; // Total pages requested to host
	uint32              bhm_pages; // Total pages carved from BHM
	uint32              bhm_map_pages;

} hme_sys_t;

// +--- Globals and Static state ---------------------------------------------+

hme_sys_t hme_sys_g;

// Accessor Macros
#define HME_SYS()                       (&hme_sys_g)
#define HME_USER(_sys_, _id_)           (&((_sys_)->user[_id_]))
#define PCIE_IPC_HME(_sys_)             (&((_sys_)->pcie_ipc.hme))
#define PCIE_IPC_HME_USER(_sys_, _id_)  (&((_sys_)->pcie_ipc.hme_user[_id_]))

// Error reporting and debug dump strings. Max size 8bytes with '\0'.
static const char * hme_user_name[HME_USERS_TOTAL] =
{
	"SCRMEM", "PKTPGR", "MACIFS", "LCLPKT", "PSQPKT",
	"CSIMON", "HMOSWP", "MBXPGR", "AIR_IQ", "SBFTBL",
	"HMOSCB", "LOWMAC", "CLSBUF", "BMPSVC", "HEAPMT",
	"MACDBG", "RU_CFG", "SCMEAS", "HMOEVT", "MLOIPC",
	"RNGCSI", "RFRESH", "RATEMM", "MAPIFS", "MUSTAT",
	"PTEXTN", "DVMETA", "WLANCM", "RWSWAP", "SWPEXT"
};

// +--- File scoped helper macros and routines -------------------------------+

// Alloc and Free Handler declarations
#define HME_MGR_DECL(MGR)                                                     \
static haddr64_t   _hme_mgr_ ## MGR ## _get(hme_user_t *user, size_t bytes);  \
static int         _hme_mgr_ ## MGR ## _put(hme_user_t *user, size_t bytes,   \
	                                        haddr64_t haddr64);               \
static INLINE int  _hme_mgr_ ## MGR ## _free(hme_user_t *user);               \
static INLINE void _hme_mgr_ ## MGR ## _dump(hme_user_t *user);

HME_MGR_DECL(none)      // Default error handler: UNDEF user or !HME_USER_ISUP
HME_MGR_DECL(sgmt)      // Segment Carving
HME_MGR_DECL(pool)      // Pool of Fixed Sized Blocks
// HME_MGR_DECL(spcl)      Split-Coalesce paradigm WIP

// Wrapper: user index to user object conversion, with audit
static INLINE hme_user_t * __hme_user_isup(int user_id);

// Backplane copy table of user HME addresses from host memory to dongle memory
static void _hme_table_copy(haddr64_t haddr64, uintptr daddr);

static INLINE void __hme_sys_audit(pcie_ipc_t * pcie_ipc, bool post_link);

#ifdef HNDBHM
static int	bhm_init(osl_t *hnd_osh);
static bool	bhm_enab(void);
static int	bhm_alloc(uint32 hme_user_id, hme_user_t * hme_user,
                          pcie_ipc_hme_user_t * pcie_ipc_hme_user,
                          hme_alloc_dir_t dir);
static uint64	bhm_phy2virt(bhm_location_t bhm_loc, uint64 haddr_u64);
static void	bhm_dump(bhm_location_t bhm_loc, bool verbose);
#if !defined(BCMQT)
static int	bhm_sbtopcie_setup(bhm_location_t bhm_loc);
#endif /* ! BCMQT */
#if defined(BCMMLO)
int		bhm_map_sys_init(void);
#endif /* BCMMLO */
bool		bhm_map_enab(void);
static hme_alloc_dir_t bhm_alloc_rac_dir(void);
#endif /* HNDBHM */

// +--------------------------------------------------------------------------+
// Section: Default NONE Memory Manager
// +--------------------------------------------------------------------------+

/**
 * Default Alloc and Free handlers.
 *
 * No allocation/deallocation can occur until Link phase. All Users are assigned
 * the default handler, until the Link Phase, when the HME user state ISUP.
 *
 * All undefined users or users with policy HME_MGR_NONE will use the default
 * handlers.
 */

static haddr64_t // default allocator
_hme_mgr_none_get(hme_user_t *hme_user, size_t bytes)
{
	HME_STATS(hme_user->err_stat++);

	return hme_user->haddr64;
}   // _hme_mgr_none_get()

static int // default deallocator
_hme_mgr_none_put(hme_user_t *hme_user, size_t bytes, haddr64_t haddr64)
{
	HME_STATS(hme_user->err_stat++);

	ASSERT(0);
	return BCME_ERROR;

}   // _hme_mgr_none_put()

static INLINE int // default free bytes query
_hme_mgr_none_free(hme_user_t *hme_user)
{
	return 0;
}   // _hme_mgr_none_free()

static INLINE void
_hme_mgr_none_dump(hme_user_t *hme_user)
{
	HME_PRINT("MGR_NONE\n");
}

// +--------------------------------------------------------------------------+
// Section: Segment Carving Memory Manager
// +--------------------------------------------------------------------------+

/**
 * Segment Carving Memory Manager
 *
 * A running offset of the next allocatable block is maintained by carving
 * memory blocks from the front of the memory region.
 * Freed blocks are NOT tracked on deallocation.
 * The entire memory segment is deemed free, when all blocks are deallocated,
 * reclaiming the un-tracked deallocated blocks.
 *
 * This memory manager may be used when memory is statically allocated at init
 * time and the memory persists for the operational duration of the system. In
 * the event of a "soft restart", wherein all blocks are freed and a "re-init"
 * is required, the user is required to ensure that all blocks are freed prior
 * to proceeding to re-init.
 */

static haddr64_t // Allocate memory from front of users HME
_hme_mgr_sgmt_get(hme_user_t *hme_user, size_t bytes)
{
	haddr64_t haddr64;
	hme_mgr_sgmt_t *hme_mgr_sgmt = &hme_user->mgr.sgmt;

	if (hme_mgr_sgmt->bytes >= bytes) {
		// Carve from current front: front
		uint32 haddr64_lo = HADDR64_LO(hme_user->haddr64)
			              + hme_mgr_sgmt->front;
		HADDR64_LO_SET(haddr64, haddr64_lo);
		HADDR64_HI_SET(haddr64, HADDR64_HI(hme_user->haddr64));
		hme_mgr_sgmt->front += bytes;
		hme_mgr_sgmt->bytes -= bytes;
	} else {
		HADDR64_LO_SET(haddr64, 0U);
		HADDR64_HI_SET(haddr64, 0U);
		HME_STATS(hme_user->bad_stat++); // 0ULL is not considered an error
	}

	return haddr64; // haddr64 may be 0ULL, and must be treated as invalid.

}   // _hme_mgr_sgmt_get()

static int // Deallocate memory into users HME
_hme_mgr_sgmt_put(hme_user_t *hme_user, size_t bytes, haddr64_t haddr64)
{
	hme_mgr_sgmt_t *hme_mgr_sgmt = &hme_user->mgr.sgmt;

	hme_mgr_sgmt->bytes += bytes;
	hme_mgr_sgmt->front -= bytes;

	// Each individual freed block is not tracked.
	if (hme_mgr_sgmt->bytes == hme_user->bytes)
		hme_mgr_sgmt->front = 0U; // All blocks freed, carve from start

	return BCME_OK;

}   // _hme_mgr_sgmt_put()

static INLINE int
_hme_mgr_sgmt_free(hme_user_t *hme_user)
{
	return (hme_user->bytes - hme_user->mgr.sgmt.front);
}   // _hme_mgr_sgmt_free()

static INLINE void
_hme_mgr_sgmt_dump(hme_user_t *hme_user)
{
	hme_mgr_sgmt_t *hme_mgr_sgmt = &hme_user->mgr.sgmt;
	HME_PRINT("MGR_SGMT: front %u bytes %u\n",
		hme_mgr_sgmt->front, hme_mgr_sgmt->bytes);
}   // _hme_mgr_sgmt_dump()

// +--------------------------------------------------------------------------+
// Section: Pool Memory Manager
// +--------------------------------------------------------------------------+

/**
 * Pool Memory managed leverages the bcm hierarchical multi word bitmp abstract
 * data type, to track BCM_MWBMAP_ITEMS_MAX (e.g. 10 Kitems DONGLEBUILD) at just
 * over 1KBytes of memory. 1b1 implies a free item in the mwbmap.
 *
 * See bcmutils.[h,c].
 */
static haddr64_t // Allocate memory from front of users HME
_hme_mgr_pool_get(hme_user_t *hme_user, size_t bytes)
{
	uint32 item_idx;
	haddr64_t haddr64;
	hme_mgr_pool_t *hme_mgr_pool = &hme_user->mgr.pool;

	HME_ASSERT(hme_mgr_pool->mwbmap != NULL);

	// Use hierarchical multi word bitmap to find a free block in pool
	item_idx = bcm_mwbmap_alloc(hme_mgr_pool->mwbmap);

	if (item_idx != BCM_MWBMAP_INVALID_IDX) {
		uint32 haddr64_lo = HADDR64_LO(hme_user->haddr64)
			              + (hme_mgr_pool->item_size * item_idx);
		HADDR64_LO_SET(haddr64, haddr64_lo);
		HADDR64_HI_SET(haddr64, HADDR64_HI(hme_user->haddr64));
	} else {
		HADDR64_LO_SET(haddr64, 0U);
		HADDR64_HI_SET(haddr64, 0U);
		HME_STATS(hme_user->bad_stat++); // 0ULL is not considered an error
	}

	return haddr64; // haddr64 may be 0ULL, and must be treated as invalid.

}   // _hme_mgr_pool_get()

static int // Deallocate memory into users HME
_hme_mgr_pool_put(hme_user_t *hme_user, size_t bytes, haddr64_t haddr64)
{
	uint32 item_idx;
	hme_mgr_pool_t *hme_mgr_pool = &hme_user->mgr.pool;

	HME_ASSERT(hme_mgr_pool->mwbmap != NULL);

	item_idx = (HADDR64_LO(haddr64) - HADDR64_LO(hme_user->haddr64))
		       / hme_mgr_pool->item_size;
	HME_ASSERT(item_idx < hme_mgr_pool->items_max);

	bcm_mwbmap_free(hme_mgr_pool->mwbmap, item_idx);

	return BCME_OK;

}   // _hme_mgr_pool_put()

static INLINE int // in units of number of blocks free
_hme_mgr_pool_free(hme_user_t *hme_user)
{
	hme_mgr_pool_t *hme_mgr_pool = &hme_user->mgr.pool;
	return (hme_mgr_pool->mwbmap == NULL) ?
		0 : bcm_mwbmap_free_cnt(hme_mgr_pool->mwbmap);

}   // _hme_mgr_pool_free()

static INLINE void
_hme_mgr_pool_dump(hme_user_t *hme_user)
{
	hme_mgr_pool_t *hme_mgr_pool = &hme_user->mgr.pool;
	HME_PRINT("MGR_POOL: item_size %u items_max %u free_cnt %u\n",
		hme_mgr_pool->item_size, hme_mgr_pool->items_max,
		(hme_mgr_pool->mwbmap == NULL) ?
		0 : bcm_mwbmap_free_cnt(hme_mgr_pool->mwbmap));
}   // _hme_mgr_pool_dump()

// +--------------------------------------------------------------------------+
static INLINE hme_user_t *
__hme_user_isup(int user_id)
{
	hme_sys_t  * hme_sys  = HME_SYS();
	hme_user_t * hme_user = HME_USER(hme_sys, user_id);

	ASSERT(user_id < HME_USERS_TOTAL);
	HME_ASSERT(hme_user->state == HME_USER_ISUP);

	return hme_user;

}   // __hme_user_isup()

static void // Copy the table of User HME addresses from host into dongle
_hme_table_copy(haddr64_t haddr64, uintptr daddr)
{
	uint64 haddr_u64;
	uint32 words = (HME_HADDR64_TBLSZ / sizeof(uint32)); // 4 Byte words

	HADDR64_TO_U64(haddr64, haddr_u64); // convert haddr64_t to uint64
	sbtopcie_cpy32(daddr, haddr_u64, words, SBTOPCIE_DIR_H2D);

}   // _hme_table_copy()

static void // hnd_cons_add_cmd()
hme_cmd(void * arg, int argc, char * argv[])
{
	char *p = argv[1];
	if (argc < 2)  goto cmd_help;
	if (*p != '-') goto cmd_help;

	switch (*++p) {
		case 'd': hme_dump(FALSE); return;
		case 'v': hme_dump(TRUE);  return;
		default : break;
	}

cmd_help: printf("hme -[d|v|h]\n");
}   // hme_cmd()

static INLINE void
__hme_sys_audit(pcie_ipc_t * pcie_ipc, bool post_link)
{
#if defined(HME_DEBUG_BUILD)
	int              user_id, req_pages, bhm_pages;
	hme_sys_t      * hme_sys = HME_SYS();
	pcie_ipc_t     * pcie_ipc_p = hme_sys->pcie_ipc_p;
	pcie_ipc_hme_t * pcie_ipc_hme;
	pcie_ipc_hme   = PCIE_IPC_HME(hme_sys);
	int              bhm_map_pages;
	BCM_REFERENCE(pcie_ipc_p);
	BCM_REFERENCE(pcie_ipc_hme);

	HME_ASSERT(pcie_ipc_hme->version == HME_VERSION);
	HME_ASSERT(pcie_ipc_hme->users   == HME_USERS_TOTAL);
	HME_ASSERT(pcie_ipc_hme->size    == HME_PCIE_IPC_SIZE);

	if (post_link == FALSE) {
		HME_ASSERT(pcie_ipc_hme->bytes == 0U);
		HME_ASSERT(HADDR64_IS_ZERO(pcie_ipc_hme->haddr64));
		return;
	}

	/* post hme_link_pcie_ipc */

	req_pages = 0U;
	bhm_pages = 0U;
	bhm_map_pages = 0U;
	for (user_id = 0; user_id < HME_USERS_TOTAL; ++user_id)
	{
		hme_user_t * hme_user = HME_USER(hme_sys, user_id);
		pcie_ipc_hme_user_t * pcie_ipc_hme_user;
		pcie_ipc_hme_user   = PCIE_IPC_HME_USER(hme_sys, user_id);
		BCM_REFERENCE(pcie_ipc_hme_user);

		if (hme_user->pages == 0U) {
			HME_ASSERT(pcie_ipc_hme_user->pages == 0);
			HME_ASSERT(HADDR64_IS_ZERO(hme_user->haddr64));
		} else {
			HME_ASSERT(hme_user->pages == pcie_ipc_hme_user->pages);
			HME_ASSERT(!HADDR64_IS_ZERO(hme_user->haddr64));
			HME_ASSERT(hme_user->state == HME_USER_ISUP);
		}
		HME_ASSERT(hme_user->bytes == PCIE_IPC_HME_BYTES(hme_user->pages));

		if (pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM) {
			if (pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM_MAP) {
				bhm_map_pages += hme_user->pages;
			} else {
				bhm_pages += hme_user->pages;
			}
		} else {
			req_pages += hme_user->pages;
		}
	}

	HME_ASSERT(pcie_ipc_p != (pcie_ipc_t*)NULL);
	HME_ASSERT(req_pages == hme_sys->req_pages);
	HME_ASSERT(bhm_pages == hme_sys->bhm_pages);
	HME_ASSERT(bhm_map_pages == hme_sys->bhm_map_pages);

	if (hme_sys->req_pages) {
		HME_ASSERT(pcie_ipc_p->host_mem_len == PCIE_IPC_HME_BYTES(req_pages));
		HME_ASSERT(pcie_ipc_p->host_mem_len == pcie_ipc_hme->bytes);

		HME_ASSERT(HADDR64_LO(pcie_ipc_p->host_mem_haddr64)
			== HADDR64_LO(pcie_ipc_hme->haddr64));
		HME_ASSERT(HADDR64_HI(pcie_ipc_p->host_mem_haddr64)
			== HADDR64_HI(pcie_ipc_hme->haddr64));
	}

#endif /* HME_DEBUG_BUILD */

}   // __hme_sys_audit()

// +--------------------------------------------------------------------------+

int // HME global system initialization. Invoked in hnd_init().
BCMATTACHFN(hme_init)(osl_t *hnd_osh)
{
	int         user_id, bme_usr_id;
	hme_sys_t * hme_sys = HME_SYS();

	ASSERT(PCIE_IPC_HME_SIZE(HME_USERS_TOTAL) == HME_PCIE_IPC_SIZE);

	memset(hme_sys, 0, sizeof(hme_sys_t));
	hme_sys->osh = hnd_osh; // see rte.c: backplane hnd osh

	for (user_id = 0; user_id < HME_USERS_TOTAL; user_id++)
	{
		hme_user_t * hme_user = HME_USER(hme_sys, user_id);

		hme_user->state  = HME_BIND_PEND | HME_LINK_PEND;
		hme_user->get_fn = _hme_mgr_none_get;
		hme_user->put_fn = _hme_mgr_none_put;
		hme_user->sbtopcie_usr = SBTOPCIE_USR_SYS;
	}

	for (bme_usr_id = 0; bme_usr_id < BME_USR_MAX; bme_usr_id++) {
		hme_sys->bme_key[bme_usr_id] = BCME_ERROR;
	}

	{
		// Initialize pcie_ipc_hme_t hme::pcie_ipc::hme
		pcie_ipc_hme_t * pcie_ipc_hme = PCIE_IPC_HME(hme_sys);

		pcie_ipc_hme->version = HME_VERSION;
		pcie_ipc_hme->users   = HME_USERS_TOTAL;
		pcie_ipc_hme->size    = HME_PCIE_IPC_SIZE;
		// Initialized in hme_link_pcie_ipc()
		// + pcie_ipc_hme::bytes   from pcie_ipc::host_mem_len
		// + pcie_ipc_hme::haddr64 from pcie_ipc::host_mem_haddr64

		for (user_id = 0; user_id < HME_USERS_TOTAL; ++user_id)
		{
			// Initialize pcie_ipc_hme_user_t hme::pcie_ipc::hme_user[]
			pcie_ipc_hme_user_t * pcie_ipc_hme_user;
			pcie_ipc_hme_user   = PCIE_IPC_HME_USER(hme_sys, user_id);

			/* Apply default PCIE IPC HME attributes */
			pcie_ipc_hme_user->user_id    = user_id;
			pcie_ipc_hme_user->align_bits = PCIE_IPC_HME_ALIGN_BITS;
			pcie_ipc_hme_user->bound_bits = PCIE_IPC_HME_BOUND_BITS;
			pcie_ipc_hme_user->flags      = PCIE_IPC_HME_FLAGS;

			strncpy(pcie_ipc_hme_user->name, hme_user_name[user_id],
			        PCIE_IPC_HME_USER_NAME_SIZE - 1);
		}
	}

	if (!hnd_cons_add_cmd("hme", hme_cmd, (void*)hme_sys))
	{
#ifdef BCMDBG
		HME_PRINT("%s: Failed to add hme command\n", __FUNCTION__);
#endif  /* BCMDBG */
		return BCME_NOMEM;
	}

#ifdef HNDBHM
	// Initialize Boot Host Memory Allocator
	if (bhm_init(hnd_osh) != BCME_OK) {
		return BCME_ERROR;
	}
#endif /* HNDBHM */

	printf("BCM HME Service Initialized\n");
	return BCME_OK;

}   // hme_init()

static int // Parse HME segment
hme_parse_segment(hme_user_t *hme_user)
{
	int i;
	uint32 words, size;
	uint64 haddr_u64;
	pcie_ipc_hme_sgmt_t *sgmt, *hme_sgmt;
	pcie_ipc_hme_sgmt_info_t sgmt_info, *full_sgmt_info;
	hme_sys_t  *hme_sys = HME_SYS();

	ASSERT(hme_user->sgmts == NULL);

	size = sizeof(sgmt_info);
	memset(&sgmt_info, 0, size);

	// Fetch the segment info from host memory to dongle local
	ASSERT(!HADDR64_IS_ZERO(hme_user->haddr64));
	HADDR64_TO_U64(hme_user->haddr64, haddr_u64); // convert haddr64_t to uint64
	sbtopcie_cpy((uintptr)&sgmt_info, haddr_u64, size, SBTOPCIE_DIR_H2D);

	if (ltoh32(sgmt_info.magic) != PCIE_IPC_HME_SGMT_MAGIC)
		return BCME_OK;

	// Fetch the full segment info from host memory to dongle local
	size = sgmt_info.avail * sizeof(pcie_ipc_hme_sgmt_t);
	if ((hme_sgmt = MALLOCZ(hme_sys->osh, size)) == NULL) {
		HME_PRINT("%s: out of memory, malloced %d bytes\n", __FUNCTION__, size);
		return BCME_NOMEM;
	}

	// Segment HME, fetch the full segment info
	size = ROUNDUP(sgmt_info.size, sizeof(uint32));
	if ((full_sgmt_info = MALLOCZ(hme_sys->osh, size)) == NULL) {
		HME_PRINT("%s: out of memory, malloced %d bytes\n", __FUNCTION__, size);
		MFREE(hme_sys->osh, (void *)hme_sgmt,
			sgmt_info.avail * sizeof(pcie_ipc_hme_sgmt_t));
		return BCME_NOMEM;
	}

	// All memory allocation are ready, save sgmt table to dmac
	hme_user->sgmt_avail = sgmt_info.avail;
	hme_user->sgmts = hme_sgmt;

	// Constructure full sgmt in dmac
	words = (size / sizeof(uint32)); // 4 Byte words
	sbtopcie_cpy32((uintptr)full_sgmt_info, haddr_u64, words, SBTOPCIE_DIR_H2D);

	sgmt = full_sgmt_info->sgmt;
	for (i = 0; i < sgmt_info.avail; i++) {
		hme_sgmt->bytes = sgmt->bytes;
		HADDR64_SET(hme_sgmt->haddr64, sgmt->haddr64);
		hme_sgmt++;
		sgmt++;
	}

	// Free temp full_sgmt_info
	MFREE(hme_sys->osh, (void *)full_sgmt_info, size);

	return BCME_OK;
}

static void // Debug dump HME segment subsystem
BCMPAGEABLEFN(hme_dump_segment)(bool verbose, hme_user_t *hme_user,
	pcie_ipc_hme_user_t *pcie_ipc_hme_user)
{
	int i;
	pcie_ipc_hme_sgmt_t *sgmt;
	sgmt = hme_user->sgmts;
	for (i = 0; i < hme_user->sgmt_avail; i++) {
		// Display user segment configuration
		HME_PRINT("\t        sgmt%u %5u %8u %08x %08x %3u %3u %3u %04x 0x%08x\n",
			i, PCIE_IPC_HME_PAGES(sgmt->bytes), sgmt->bytes,
			HADDR64_HI(sgmt->haddr64), HADDR64_LO(sgmt->haddr64),
			pcie_ipc_hme_user->align_bits, pcie_ipc_hme_user->bound_bits,
			hme_user->sbtopcie_usr, pcie_ipc_hme_user->flags,
			pcie_ipc_hme_user->bhm_offset);
		sgmt++;
	}

	return;

}

void // Debug dump HME subsystem
BCMPAGEABLEFN(hme_dump)(bool verbose)
{
	int         user_id, class;
	hme_sys_t * hme_sys = HME_SYS();

	HME_PRINT("BCM Host Memory Extension Service %p ver %u users %u size %u\n",
		HME_SYS(), HME_VERSION, HME_USERS_TOTAL, HME_PCIE_IPC_SIZE);

	if (hme_sys->pcie_ipc_p != (pcie_ipc_t*)NULL) {
		pcie_ipc_t * pcie_ipc = hme_sys->pcie_ipc_p;
		HME_PRINT("\tPCIe IPC Dngl: users %u size %u daddr32 0x%08x\n",
			pcie_ipc->host_mem_users, pcie_ipc->host_mem_size,
			pcie_ipc->host_mem_daddr32);
		HME_PRINT("\tPCIe IPC Host: len %u" HADDR64_FMT "\n",
			pcie_ipc->host_mem_len,
			HADDR64_VAL(pcie_ipc->host_mem_haddr64));
	}
#if defined(HME_DEBUG_BUILD)
	{
		pcie_ipc_hme_t * pcie_ipc_hme = PCIE_IPC_HME(hme_sys);
		HME_PRINT("\tPCIe IPC Host Mem: bytes %u" HADDR64_FMT "\n",
			pcie_ipc_hme->bytes, HADDR64_VAL(pcie_ipc_hme->haddr64));
	}
#endif /* HME_DEBUG_BUILD */

	HME_PRINT("\t CLASS   USER PAGES    BYTES HADDR_HI HADDR_LO ALN BND S2P FLAG BHM_OFFSET ");
	HME_STATS(HME_PRINT("  GET_STAT   PUT_STAT   BAD_STAT   ERR_STAT "));
	HME_PRINT("\n");

	class = 0;

hme_user_dump_continue: // for each class

	for (user_id = 0; user_id < HME_USERS_TOTAL; ++user_id)
	{
		pcie_ipc_hme_user_t * pcie_ipc_hme_user;
		hme_user_t * hme_user = HME_USER(hme_sys, user_id);
		pcie_ipc_hme_user     = PCIE_IPC_HME_USER(hme_sys, user_id);

		if (hme_user->class != class)
			continue;

		if (hme_user->state != HME_USER_ISUP)
			continue;

		// Display user configuration
		HME_PRINT("\t %5u %6s %5u %8u %08x %08x %3u %3u %3u %04x 0x%08x ",
			class, hme_user_name[user_id], hme_user->pages, hme_user->bytes,
			HADDR64_HI(hme_user->haddr64), HADDR64_LO(hme_user->haddr64),
			pcie_ipc_hme_user->align_bits, pcie_ipc_hme_user->bound_bits,
			hme_user->sbtopcie_usr, pcie_ipc_hme_user->flags,
			pcie_ipc_hme_user->bhm_offset);

		HME_STATS({
			HME_PRINT("%10u %10u %10u %10u ",
				hme_user->get_stat, hme_user->put_stat,
				hme_user->bad_stat,  hme_user->err_stat);
			HME_STATS_ZERO(hme_user->get_stat);
			HME_STATS_ZERO(hme_user->put_stat);
			HME_STATS_ZERO(hme_user->bad_stat);
			HME_STATS_ZERO(hme_user->err_stat);
		});

		switch (hme_user->policy)
		{
			case HME_MGR_NONE: _hme_mgr_none_dump(hme_user); break;
			case HME_MGR_SGMT: _hme_mgr_sgmt_dump(hme_user); break;
			case HME_MGR_POOL: _hme_mgr_pool_dump(hme_user); break;
			case HME_MGR_SPCL: HME_PRINT("MGR_SPCL: "); // fall through
			default:           HME_PRINT("INVALID POLICY\n");
		} // switch user policy

		if (pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_SGMT) {
			hme_dump_segment(verbose, hme_user, pcie_ipc_hme_user);
		}
	} // for each user_id

	if (class < HME_CLASS_MAX) {
		class++;
		goto hme_user_dump_continue;
	}

#ifdef HNDBME
	{
		int *key = hme_sys->bme_key; // blindly dump 8 ints
		HME_PRINT("\tbme_key: %08x %08x %08x %08x %08x %08x %08x %08x\n",
		      *(key + 0), *(key + 1), *(key + 2), *(key + 3),
		      *(key + 4), *(key + 5), *(key + 6), *(key + 7));
	}
#endif /* HNDBME */

#ifdef HNDBHM
	bhm_dump(BHM_LOC_DEFAULT, verbose);
	if (bhm_map_enab()) {
		bhm_dump(BHM_LOC_MAP, verbose);
	}
#endif /* HNDBHM */

	if (!verbose)
		return;

	// Verbose dump of supporting hierarchical multi word bitmap allocator
	for (user_id = 0; user_id < HME_USERS_TOTAL; user_id++)
	{
		hme_user_t * hme_user = HME_USER(hme_sys, user_id);
		if ((hme_user->policy == HME_MGR_POOL) && (hme_user->mgr.pool.mwbmap)) {
			HME_PRINT("%s MWBMAP dump:\n", hme_user_name[user_id]);
			bcm_mwbmap_show(hme_user->mgr.pool.mwbmap);
		}
	}

}   // hme_dump()

uint16
hme_sgmt_avail(int user_id) // Fetch the segment avail count
{
	hme_user_t * hme_user = __hme_user_isup(user_id);
	return hme_user->sgmt_avail;
}   // hme_sgmt_avail()

pcie_ipc_hme_sgmt_t *
hme_sgmts(int user_id) // Fetch the segments
{
	hme_user_t * hme_user = __hme_user_isup(user_id);
	return hme_user->sgmts;
}   // hme_sgmt()

uint32
hme_bytes(int user_id) // Fetch the size in bytes of the HME region allocated for a user
{
	hme_user_t * hme_user = HME_USER(HME_SYS(), user_id);

	ASSERT(user_id < HME_USERS_TOTAL);
	return (hme_user->state == HME_USER_ISUP) ? hme_user->bytes : 0U;
}   // hme_bytes()

haddr64_t
hme_haddr64(int user_id) // Fetch the base haddr64 of a HME segment for a user
{
	hme_user_t * hme_user = __hme_user_isup(user_id);
	return hme_user->haddr64;
}   // hme_haddr64()

/**
 * hme_phy2virt():
 * Given the Physical address of HME user memory, fetch the virtual address.
 *
 * By default, all Dongle subsystems (HME, M2M, BME, ..) use the Physical address of Host memory
 * but for MLO interprocess communication (MLO IPC) which uses producer-consumer paradigm, dongle
 * needs a virtual address of MLO IPC rings host memory for Bilingual MLO mode (FD <==> NIC).
 *
 * Producer will provide both physical and virtual of MLO IPC rings host memory, the consumer
 * based on its operating mode either uses physical (in FD) or virtual (in NIC) to access the
 * ring memory.
 */
uint64
hme_phy2virt(int user_id, uint64 haddr_u64)
{
#if defined(HNDBHM)
	pcie_ipc_hme_user_t * pcie_ipc_hme_user;
	pcie_ipc_hme_user   = PCIE_IPC_HME_USER(HME_SYS(), user_id);

	if (pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM) {
		if (pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM_MAP) {
			return bhm_phy2virt(BHM_LOC_MAP, haddr_u64);
		} else {
			return bhm_phy2virt(BHM_LOC_DEFAULT, haddr_u64);
		}
	}
#endif /* HNDBHM */

	HME_PRINT("%s: HME user %s memory is not carved from BHM\n",
		__FUNCTION__, hme_user_name[user_id]);
	OSL_SYS_HALT();
	return (uint64)0U;
}   // hme_haddr64()

bool
hme_is_bhm_enab()
{
#ifdef HNDBHM
	return bhm_enab();
#else
	return FALSE;
#endif
}

haddr64_t // Allocate a host memory block from a user HME
hme_get(int user_id, size_t bytes)
{
	hme_user_t * hme_user = __hme_user_isup(user_id);
	HME_STATS(hme_user->get_stat++);
	return hme_user->get_fn(hme_user, bytes);

}   // hme_alloc()

int // Deallocate a host memory block into a user HME
hme_put(int user_id, size_t bytes, haddr64_t haddr64)
{
	hme_user_t * hme_user = __hme_user_isup(user_id);
	ASSERT(!HADDR64_IS_ZERO(haddr64));
	HME_STATS(hme_user->put_stat++);
	return hme_user->put_fn(hme_user, bytes, haddr64);

}   // hme_free()

int // Query total bytes available for allocation in HME for a given user.
hme_free(int user_id)
{
	int bytes;
	hme_user_t * hme_user = __hme_user_isup(user_id);
	switch (hme_user->policy) {
		case HME_MGR_NONE: bytes = _hme_mgr_none_free(hme_user); break;
		case HME_MGR_SGMT: bytes = _hme_mgr_sgmt_free(hme_user); break;
		case HME_MGR_POOL: bytes = _hme_mgr_pool_free(hme_user); break;
		default:           bytes = 0;
			HME_PRINT("HME %s free bytes invalid\n", hme_user_name[user_id]);
			HME_STATS(hme_user->err_stat++);
			HME_ASSERT(0);
	}
	return bytes;

}   // hme_free()

uint32	// Fetch SBTOPCIE user mapped to HME user's memory
hme_sbtopcie_usr(int user_id)
{
	hme_user_t * hme_user = __hme_user_isup(user_id);
	return hme_user->sbtopcie_usr;
}

bool	// Check if HME user's memory carved from BHM
hme_usr_is_bhm_alloc(int user_id)
{
#ifdef HNDBHM
	hme_sys_t  * hme_sys  = HME_SYS();
	pcie_ipc_hme_user_t * pcie_ipc_hme_user;

	pcie_ipc_hme_user = PCIE_IPC_HME_USER(hme_sys, user_id);

	return (pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM);
#else
	return FALSE;
#endif
}

bool // Check capabilities
hme_cap(int user_id)
{
	bool cap = FALSE;

	ASSERT(user_id < HME_USERS_TOTAL);

	switch (user_id) {
		case HME_USER_SCRMEM: cap = TRUE; break;
#ifdef HME_PKTPGR_BUILD
		case HME_USER_PKTPGR: cap = TRUE; break;
#endif
#ifdef HME_MACIFS_BUILD
		case HME_USER_MACIFS: cap = TRUE; break;
#endif
#ifdef HME_PSQPKT_BUILD
		case HME_USER_PSQPKT: cap = TRUE; break;
#endif
#ifdef HME_CSIMON_BUILD
		case HME_USER_CSIMON: cap = TRUE; break;
#endif
#ifdef HME_WCM_BUILD
		case HME_USER_WLANCM: cap = TRUE; break;
#endif
#ifdef HME_AIRIQ_BUILD
		case HME_USER_AIR_IQ: cap = TRUE; break;
#endif
#ifdef HME_HMOSWP_BUILD
		case HME_USER_HMOSWP: cap = TRUE; break;
		case HME_USER_SWPEXT: cap = TRUE; break;
#endif
#ifdef HME_MBXPGR_BUILD
		case HME_USER_MBXPGR: cap = TRUE; break;
#endif
#ifdef HME_SBFTBL_BUILD
		case HME_USER_SBFTBL: cap = TRUE; break;
#endif
#ifdef HME_HMOSCB_BUILD
		case HME_USER_HMOSCB: cap = TRUE; break;
#endif
#ifdef HME_LOWMAC_BUILD
		case HME_USER_LOWMAC: cap = TRUE; break;
#endif
#ifdef HME_CLSBUF_BUILD
		case HME_USER_CLSBUF: cap = TRUE; break;
#endif
#ifdef HME_BMPSVC_BUILD
		case HME_USER_BMPSVC: cap = TRUE; break;
#endif
#ifdef HME_HEAPMT_OFFLOAD_BUILD
		case HME_USER_HEAPMT: cap = TRUE; break;
#endif
#ifdef HME_HMOMACDBG_BUILD
		case HME_USER_MACDBG: cap = TRUE; break;
#endif
#ifdef HME_HMORU_CFG_BUILD
		case HME_USER_RU_CFG: cap = TRUE; break;
#endif
#ifdef HME_HMOSCMEAS_BUILD
		case HME_USER_SCMEAS: cap = TRUE; break;
#endif
#ifdef HME_HMOEVENT_BUILD
		case HME_USER_HMOEVT: cap = TRUE; break;
#endif
#ifdef HME_MLOIPC_BUILD
		case HME_USER_MLOIPC: cap = TRUE; break;
#endif
#ifdef HME_HMOPHYREFRESH_BUILD
		case HME_USER_RFRESH: cap = TRUE; break;
#endif
#ifdef HME_HMORATEMM_BUILD
		case HME_USER_RATEMM: cap = TRUE; break;
#endif
#ifdef HME_MAPIFS_BUILD
		case HME_USER_MAPIFS: cap = TRUE; break;
#endif
#ifdef HME_ULMU_STATS_BUILD
		case HME_USER_MUSTAT: cap = TRUE; break;
#endif
#ifdef HME_DVMETA_OFFLOAD_BUILD
		case HME_USER_DVMETA: cap = TRUE; break;
#endif
#ifdef HME_RWSWAP_BUILD
		case HME_USER_RWSWAP: cap = TRUE; break;
#endif
		default: break;
	}

	return cap;
}   // hme_cap()

/**
 * User may override the default configuration applied in hme_bind_pcie_ipc().
 * hme_bind_pcie_ipc() will skip the application of a default configuration for
 * a user. This design allows for a user's attachment to occur after the pciedev
 * attach sequence.
 *
 * Caveat: An hme_attach_mgr() may not invoked after pciedev to DHD PCIE IPC
 * handshake has started.
 */
int // Attach and configure a HME Request during PCIE IPC Bind phase
BCMATTACHFN(hme_attach_mgr)(int user_id, uint32 pages,
                        uint32 item_size, uint32 items_max, hme_policy_t policy,
                        uint32 align_bits, uint32 bound_bits, uint32 flags,
                        hme_class_t class, uint32 sbtopcie_usr)
{
	uint32       hme_user_bytes;
	hme_sys_t  * hme_sys  = HME_SYS();
	hme_user_t * hme_user = HME_USER(hme_sys, user_id);

	pcie_ipc_hme_user_t * pcie_ipc_hme_user;
	pcie_ipc_hme_user   = PCIE_IPC_HME_USER(hme_sys, user_id);

	BCM_REFERENCE(hme_user_bytes);

	ASSERT(user_id < HME_USERS_TOTAL);

	ASSERT(hme_user->state & HME_LINK_PEND);

	// HME manager handlers are attached in Link phase and state set ISUP.
	if (policy == HME_MGR_POOL) // configure HME Manager Pool
	{
		hme_user_bytes = (item_size * items_max);
		ASSERT(pages == PCIE_IPC_HME_PAGES(hme_user_bytes));
		hme_user->mgr.pool.item_size = item_size;
		hme_user->mgr.pool.items_max = items_max;
	}
	else if (policy == HME_MGR_SGMT) // configure HME Manager Sgmt
	{
		hme_user->mgr.sgmt.front = 0U; // redundant
	} // HME MGR policy setting

	// configure HME user state
	hme_user->policy  = policy;
	hme_user->pages   = pages;
	hme_user->state   = HME_LINK_PEND;
	hme_user->class   = class;
	hme_user->sbtopcie_usr = sbtopcie_usr;

	// fields filled in hme_link_pcie_ipc: hme_user::bytes, hme_user::haddr64

	// Configuration to be passed to DHD over PCIe IPC
	pcie_ipc_hme_user->align_bits = align_bits;
	pcie_ipc_hme_user->bound_bits = bound_bits;
	pcie_ipc_hme_user->flags = flags;

	HME_PRINT("HME Attach %s pages %u\n", pcie_ipc_hme_user->name, pages);

	return BCME_OK;

}   // hme_attach_mgr()

#ifdef HNDBHM
/**
 * hme_bhm_alloc():
 *
 * HME users are grouped into different classes (hme_class_t) defined by
 * the user memory attributes.
 *   Debug	: Scratchpad, CPUDBG, UCLS
 *   HW CORES	: PQP/PP/MACIF/MBX - Accessed by HW cores HWA, M2M, MLC
 *   Network	: CSIMON/AIRIQ/WCM - Accessed by Host (NTK, events)
 *   Misc	: UMAC users BMP/PPR/RU.. - Uses BME/S2P services
 *   Fault MMU	: SW paging paradigm
 *   RACable	: HMOSCB - Uses S2P middle win 256MB boundary
 *
 * Grouping will allow QOS tuning of interconnect/buses, coherency settings,
 * sifting through PCIe traces. Some users might fit into two groups so there
 * is no hard rule to define the class.
 *
 * Carve host memory for HME users from BHM region in the order of HME class.
 */
static uint32
hme_bhm_alloc(void)
{
	hme_sys_t     * hme_sys = HME_SYS();
	uint32          user_id, class;
	uint32          bhm_pages = 0, bhm_map_pages = 0;
	hme_user_t    * hme_user;
	hme_alloc_dir_t dir;

	for (class = 0; class < HME_CLASS_MAX; class++)
	{
		uint32 rac_class_user_id_first = HME_USERS_TOTAL;
		uint32 rac_class_user_id_last = HME_USERS_TOTAL;
		uint32 rac_class_user_total_pages = 0;

		/* Get bhm allocation direction */
		dir = HME_ALLOC_DIR_DYN;
		if (class == HME_CLASS_RAC) {
			dir = bhm_alloc_rac_dir();
		}

		for (user_id = 0; user_id < HME_USERS_TOTAL; ++user_id)
		{
			pcie_ipc_hme_user_t * pcie_ipc_hme_user;

			hme_user            = HME_USER(hme_sys, user_id);
			pcie_ipc_hme_user   = PCIE_IPC_HME_USER(hme_sys, user_id);

			if (hme_user->class != class) continue;

			if (((pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM) == 0) ||
				(hme_user->pages == 0)) {
				continue;
			}

			/* Allocate memory from BHM region */
			if (bhm_alloc(user_id, hme_user, pcie_ipc_hme_user, dir) != BCME_OK) {
				// ASERT(0);
			} else {
				/* Collect total RAC users total pages and RAC region info */
				if (class == HME_CLASS_RAC) {
					if (rac_class_user_id_first == HME_USERS_TOTAL) {
						rac_class_user_id_first = user_id;
					}
					rac_class_user_id_last = user_id;
					rac_class_user_total_pages += hme_user->pages;
				}
			}

			pcie_ipc_hme_user->pages	= hme_user->pages;
			pcie_ipc_hme_user->bhm_offset	= hme_user->bhm_offset;

			if (pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM_MAP) {
				bhm_map_pages += hme_user->pages;
			} else {
				bhm_pages += hme_user->pages;
			}
		} // For each user_id

		/* Setup SBTOPCIE middle window for BHMRAC user */
		if ((class == HME_CLASS_RAC) && rac_class_user_total_pages) {
			uint64 bhmmid_haddr_u64;
			hme_user_t * rac_class_user;

			if (dir == HME_ALLOC_DIR_FRONT) {
				rac_class_user = HME_USER(hme_sys, rac_class_user_id_first);
			} else {
				rac_class_user = HME_USER(hme_sys, rac_class_user_id_last);
			}
			HADDR64_TO_U64(rac_class_user->haddr64, bhmmid_haddr_u64);
			sbtopcie_bhmrac_usr_setup(bhmmid_haddr_u64,
				PCIE_IPC_HME_BYTES(rac_class_user_total_pages));
		}
	} // For each class

	hme_sys->bhm_map_pages = bhm_map_pages;

	return bhm_pages;
}  // hme_bhm_alloc()
#endif /* HNDBHM */

/**
 * +--------------------------------------------------------------------------+
 *
 * PCIE IPC HME Bind Phase: Invoked by pciedev during bind phase.
 *
 * If a User feature is enabled and an explicit user HME configuration was
 * not applied using hme_attach_mgr, then the system defaults are applied.
 *
 * The PCIE IPC structure is data filled with per user HME page requests.
 *
 * +--------------------------------------------------------------------------+
 */
int
BCMATTACHFN(hme_bind_pcie_ipc)(void *pciedev, pcie_ipc_t *pcie_ipc)
{
	uint32       user_id;
	hme_sys_t  * hme_sys = HME_SYS();
#ifdef HME_HMOSCB_BUILD
	int32        hmoscb_max, hmoscb_bytes;
#endif /* HME_HMOSCB_BUILD */
	bool         alloc_from_bhm = FALSE;    // User request to carve from BHM

	HME_DEBUG(HME_PRINT("PCIE IPC HME Bind"));

	HME_ASSERT(pcie_ipc != (pcie_ipc_t*) NULL);

	hme_sys->req_pages = 0U; // used to set pcie_ipc dcap1
	hme_sys->bhm_pages = 0U;

	// hme_sys->pciedev_p = pciedev;

	for (user_id = 0; user_id < HME_USERS_TOTAL; ++user_id)
	{
		hme_user_t * hme_user = HME_USER(hme_sys, user_id);
		pcie_ipc_hme_user_t * pcie_ipc_hme_user;
		pcie_ipc_hme_user   = PCIE_IPC_HME_USER(hme_sys, user_id);

#ifdef HNDBHM
		/* By default, all HME users memory should be carved from BHM */
		alloc_from_bhm = bhm_enab();
#endif /* HNDBHM */

		// Check whether user was explicity pre-configured by hme_attach_mgr()
		if (hme_user->state & HME_BIND_PEND) {  // hme_attach_mgr cleared
			ASSERT((pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM) == 0);

			// Apply default build driven values

			// HME manager handlers are attached in Link phase and state set ISUP
			switch (user_id) {
			case HME_USER_SCRMEM:
				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_SCRMEM_BYTES);
				hme_user->policy = HME_MGR_SGMT;
				hme_user->class  = HME_CLASS_DBG;
				/* No dedicated S2P user registered and
				 * generic S2P services doesn't need boundary limits.
				 */
				pcie_ipc_hme_user->flags	&= ~PCIE_IPC_HME_FLAG_BOUNDARY;
				pcie_ipc_hme_user->bound_bits	= 0;

				break;
#ifdef HME_PKTPGR_BUILD
			case HME_USER_PKTPGR:
				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_PKTPGR_BYTES);
				hme_user->policy = HME_MGR_SGMT;
				hme_user->class  = HME_CLASS_HWC;
				/* No dedicated S2P user registered and
				 * generic S2P services doesn't need boundary limits.
				 */
				pcie_ipc_hme_user->flags	&= ~PCIE_IPC_HME_FLAG_BOUNDARY;
				pcie_ipc_hme_user->bound_bits	= 0;
				break;
#endif /* HME_PKTPGR_BUILD */
#ifdef HME_MACIFS_BUILD
			case HME_USER_MACIFS:
				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_MACIFS_BYTES);
				hme_user->policy = HME_MGR_SGMT;
				hme_user->class  = HME_CLASS_HWC;
				/* Use PCIE IPC HME segmentation only if BHM is not available */
				pcie_ipc_hme_user->flags |= PCIE_IPC_HME_FLAG_SGMT;
				/* No dedicated S2P user registered and
				 * generic S2P services doesn't need boundary limits.
				 */
				pcie_ipc_hme_user->flags	&= ~PCIE_IPC_HME_FLAG_BOUNDARY;
				pcie_ipc_hme_user->bound_bits	= 0;
				break;
#endif /* HME_MACIFS_BUILD */
#ifdef HME_PSQPKT_BUILD
			case HME_USER_PSQPKT:
				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_PSQPKT_BYTES);
				hme_user->policy = HME_MGR_NONE;
				hme_user->class  = HME_CLASS_HWC;
				hme_user->sbtopcie_usr = SBTOPCIE_USR_PQP;
				break;
#endif /* HME_PSQPKT_BUILD */
#ifdef HME_CSIMON_BUILD
			case HME_USER_CSIMON:
				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_CSIMON_BYTES);
				hme_user->policy = HME_MGR_NONE;
				hme_user->class  = HME_CLASS_NTK;
				hme_user->sbtopcie_usr = SBTOPCIE_USR_CSI;
				break;
#endif /* HME_CSIMON_BUILD */
#ifdef HME_WCM_BUILD
			case HME_USER_WLANCM:
				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_WCM_BYTES);
				hme_user->policy = HME_MGR_NONE;
				hme_user->class  = HME_CLASS_NTK;
				hme_user->sbtopcie_usr = SBTOPCIE_USR_WCM;
				break;
#endif /* HME_WCM_BUILD */
#ifdef HME_AIRIQ_BUILD
			case HME_USER_AIR_IQ:
#ifdef WL11BE
			{
				int32 airiq_dmabuf_size;
				hme_user->policy = HME_MGR_NONE;
				hme_user->class  = HME_CLASS_NTK;
				airiq_dmabuf_size = getintvar(NULL, "airiq_dmabuf_size");
				if (airiq_dmabuf_size > 0) {
					hme_user->pages =
						PCIE_IPC_HME_PAGES(airiq_dmabuf_size);
					HME_PRINT("%s: nvram airiq_dmabuf_size = %d\n",
						__FUNCTION__, airiq_dmabuf_size);
				} else {
					hme_user->pages =
						PCIE_IPC_HME_PAGES(HME_USER_AIRIQ_BYTES);
				}
			}
#else
				hme_user->pages  = 0;
#endif /* WL11BE */
				break;
#endif /* HME_AIRIQ_BUILD */
#ifdef HME_HMOSWP_BUILD
			case HME_USER_HMOSWP: // sw_paging_bind() configures HME_USER_HMOSWP
				hme_user->class  = HME_CLASS_FLM;
				/* DHD allocates memory for SWP before dongle advertizes
				 * (bind phase) the DMA buffer attributes.
				 * - NO BHM: bypass memory allocation in dongle
				 * - BHM: Carve the SWP memory from start of BHM region
				 */
				alloc_from_bhm = FALSE;
				break;

			case HME_USER_SWPEXT: // sw_paging_bind() configures HME_USER_SWPEXT
				hme_user->class  = HME_CLASS_FLM;
				/* DHD allocates memory for SWPEXT before dongle advertizes
				 * (bind phase) the DMA buffer attributes.
				 * - NO BHM: bypass memory allocation in dongle
				 * - BHM: Carve the SWP memory from start of BHM region
				 */
				alloc_from_bhm = FALSE;
				break;

#endif /* HME_HMOSWP_BUILD */
#ifdef HME_RWSWAP_BUILD
			case HME_USER_RWSWAP: // sw_paging_bind() configures HME_USER_RWSWAP
				hme_user->class  = HME_CLASS_FLM;

				if (KMEM_SWAP_BUFFER()) {
					/* DHD allocates memory for RWSWAP before dongle advertizes
					 * (bind phase) the DMA buffer attributes.
					 * - NO BHM: bypass memory allocation in dongle
					 * - BHM: Carve the SWP memory from start of BHM region
					 */
					alloc_from_bhm = FALSE;
				}
				break;
#endif /* HME_RWSWAP_BUILD */
#ifdef HME_MBXPGR_BUILD
			case HME_USER_MBXPGR:
			{
				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_MBXPGR_BYTES);
				hme_user->policy = HME_MGR_SGMT;
				hme_user->class  = HME_CLASS_HWC;
				/* No dedicated S2P user registered and
				 * generic S2P services doesn't need boundary limits.
				 */
				pcie_ipc_hme_user->flags	&= ~PCIE_IPC_HME_FLAG_BOUNDARY;
				pcie_ipc_hme_user->bound_bits	= 0;
				break;
			}
#endif /* HME_MBXPGR_BUILD */
#ifdef HME_SBFTBL_BUILD
			case HME_USER_SBFTBL:
			{
				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_SBFTBL_BYTES);
				hme_user->policy = HME_MGR_NONE;
				hme_user->class  = HME_CLASS_NTK;
				/* No dedicated S2P user registered and
				 * generic S2P services doesn't need boundary limits.
				 */
				pcie_ipc_hme_user->flags	&= ~PCIE_IPC_HME_FLAG_BOUNDARY;
				pcie_ipc_hme_user->bound_bits	= 0;
				break;
			}
#endif /* HME_SBFTBL_BUILD */
#ifdef HME_HMOSCB_BUILD
			case HME_USER_HMOSCB:
				hme_user->policy = HME_MGR_POOL;
				hme_user->class  = HME_CLASS_RAC;
				hme_user->mgr.pool.item_size = HMOSCB_IPC_HME_SCB_SIZE;
				if ((hmoscb_max = getintvar(NULL, "hmoscb_max")) > 0) {
					hme_user->mgr.pool.items_max = hmoscb_max;
					hmoscb_bytes = hmoscb_max * HMOSCB_IPC_HME_SCB_SIZE;
					HME_PRINT("%s: nvram hmoscb_max = %d\n",
						__FUNCTION__, hmoscb_max);
				} else {
					hme_user->mgr.pool.items_max = HMOSCB_MAX_ITEMS;
					hmoscb_bytes = HME_HMOSCB_BYTES;
				}
				hme_user->pages = PCIE_IPC_HME_PAGES(hmoscb_bytes);

				/* HMOSCB using SBTOPCIE Middle Window: 256M boundary */
				hme_user->sbtopcie_usr = SBTOPCIE_USR_SCB;
				pcie_ipc_hme_user->bound_bits = 28;

				STATIC_ASSERT(HME_HMOSCB_BYTES <= PCIE_IPC_HME_BYTES_MAX);
				ASSERT(hmoscb_bytes <= PCIE_IPC_HME_BYTES_MAX);
				break;
#endif /* HME_HMOSCB_BUILD */
#ifdef HME_LOWMAC_BUILD
			case HME_USER_LOWMAC:
				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_LOWMAC_BYTES);
				hme_user->policy = HME_MGR_SGMT;
				hme_user->class  = HME_CLASS_DBG;
				/* No dedicated S2P user registered and
				 * generic S2P services doesn't need boundary limits.
				 */
				pcie_ipc_hme_user->flags	&= ~PCIE_IPC_HME_FLAG_BOUNDARY;
				pcie_ipc_hme_user->bound_bits	= 0;
				break;
#endif /* HME_LOWMAC_BUILD */
#ifdef HME_CLSBUF_BUILD
			case HME_USER_CLSBUF:
				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_CLSBUF_BYTES);
				hme_user->policy = HME_MGR_NONE;
				hme_user->class  = HME_CLASS_DBG;
				/* No dedicated S2P user registered and
				 * generic S2P services doesn't need boundary limits.
				 */
				pcie_ipc_hme_user->flags	&= ~PCIE_IPC_HME_FLAG_BOUNDARY;
				pcie_ipc_hme_user->bound_bits	= 0;
				break;
#endif /* HME_CLSBUF_BUILD */
#ifdef HME_BMPSVC_BUILD
			case HME_USER_BMPSVC:
				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_BMPSVC_BYTES);
				hme_user->policy = HME_MGR_SGMT;
				hme_user->class  = HME_CLASS_MSC;
				/* No dedicated S2P user registered and
				 * generic S2P services doesn't need boundary limits.
				 */
				pcie_ipc_hme_user->flags	&= ~PCIE_IPC_HME_FLAG_BOUNDARY;
				pcie_ipc_hme_user->bound_bits	= 0;
				break;
#endif /* HME_BMPSVC_BUILD */
#ifdef HME_HEAPMT_OFFLOAD_BUILD
			case HME_USER_HEAPMT:
				hme_user->pages  = PCIE_IPC_HME_PAGES(heapmt_get_hme_bytes());
				hme_user->policy = HME_MGR_SGMT;
#ifdef WLRAC
				hme_user->class  = HME_CLASS_RAC;
				pcie_ipc_hme_user->bound_bits = 28;
#else
				hme_user->class  = HME_CLASS_MSC;
#endif
				hme_user->sbtopcie_usr = SBTOPCIE_USR_HEAPMT;
				break;
#endif /* HME_HEAPMT_OFFLOAD_BUILD */
#ifdef HME_HMOMACDBG_BUILD
			case HME_USER_MACDBG:
				hme_user->pages  = PCIE_IPC_HME_PAGES(MACDBG_HME_BYTES);
				hme_user->policy = HME_MGR_NONE;
				hme_user->class  = HME_CLASS_DBG;
				hme_user->sbtopcie_usr = SBTOPCIE_USR_MACDBG;
				break;
#endif /* HME_HMOMACDBG_BUILD */
#ifdef HME_HMORU_CFG_BUILD
			case HME_USER_RU_CFG:
				hme_user->pages  = PCIE_IPC_HME_PAGES(RU_CFG_HME_BYTES);
				hme_user->policy = HME_MGR_NONE;
				hme_user->class  = HME_CLASS_MSC;
				hme_user->sbtopcie_usr = SBTOPCIE_USR_RU_CFG;
				break;
#endif /* HME_HMORU_CFG_BUILD */
#ifdef HME_HMOSCMEAS_BUILD
			case HME_USER_SCMEAS:
				hme_user->pages  = PCIE_IPC_HME_PAGES(SCMEAS_HME_BYTES);
				hme_user->policy = HME_MGR_NONE;
				hme_user->class  = HME_CLASS_MSC;
				hme_user->sbtopcie_usr = SBTOPCIE_USR_SCMEAS;
				break;
#endif /* HME_HMOSCMEAS_BUILD */
#ifdef HME_HMOEVENT_BUILD
			case HME_USER_HMOEVT:
				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_HMOEVT_BYTES);
				hme_user->policy = HME_MGR_NONE;
				hme_user->class  = HME_CLASS_NTK;
				/* No dedicated S2P user registered and
				 * generic S2P services doesn't need boundary limits.
				 */
				pcie_ipc_hme_user->flags	&= ~PCIE_IPC_HME_FLAG_BOUNDARY;
				pcie_ipc_hme_user->bound_bits	= 0;
				break;
#endif /* HME_HMO_EVENT_BUILD */
#ifdef HME_MLOIPC_BUILD
			case HME_USER_MLOIPC:
				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_MLOIPC_BYTES);
				hme_user->policy = HME_MGR_SGMT;
				hme_user->class  = HME_CLASS_HWC;
				/* No dedicated S2P user registered and
				 * generic S2P services doesn't need boundary limits.
				 */
				pcie_ipc_hme_user->flags	&= ~PCIE_IPC_HME_FLAG_BOUNDARY;
				pcie_ipc_hme_user->bound_bits	= 0;
				break;
#endif /* HME_MLOIPC_BUILD */

#ifdef HME_RNGCSI_BUILD
			case HME_USER_RNGCSI:
				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_RNGCSI_BYTES);
				hme_user->policy = HME_MGR_NONE;
				hme_user->class  = HME_CLASS_HWC;
				//hme_user->sbtopcie_usr = SBTOPCIE_USR_RNGCSI;
				break;
#endif /* HME_RNGCSI_BUILD */
#ifdef HME_HMOPHYREFRESH_BUILD
			case HME_USER_RFRESH:
				hme_user->pages  = PCIE_IPC_HME_PAGES(PHYREFRESH_HME_BYTES);
				hme_user->policy = HME_MGR_NONE;
				hme_user->class  = HME_CLASS_NTK;
				hme_user->sbtopcie_usr = SBTOPCIE_USR_RFRESH;
				break;
#endif /* HME_HMOPHYREFRESH_BUILD */
#ifdef HME_HMORATEMM_BUILD
			case HME_USER_RATEMM:
				hme_user->pages  = PCIE_IPC_HME_PAGES(BCM_HMO_RATEMM);
				hme_user->policy = HME_MGR_NONE;
				hme_user->class  = HME_CLASS_HWC;
				hme_user->sbtopcie_usr = SBTOPCIE_USR_RATEMM;
				break;
#endif /* HME_HMORATEMM_BUILD */
#ifdef HME_MAPIFS_BUILD
			case HME_USER_MAPIFS:
				if ((mlo_role_peek() != MLC_ROLE_MAP) && !(bhm_map_enab() &&
					(mlo_role_peek() == MLC_ROLE_AAP))) {
					HME_PRINT("%s: no need to allocate memory for HME user %s"
						" if not MAP or AAP but no BHM_MAP present",
						__FUNCTION__, pcie_ipc_hme_user->name);
					break;
				}

				hme_user->pages  = PCIE_IPC_HME_PAGES(HME_USER_MACIFS_BYTES_MAP -
					HME_USER_MACIFS_BYTES);
				hme_user->policy = HME_MGR_SGMT;
				hme_user->class  = HME_CLASS_HWC;
				/* Use PCIE IPC HME segmentation only if BHM is not available */
				pcie_ipc_hme_user->flags |= PCIE_IPC_HME_FLAG_SGMT;
				/* No dedicated S2P user registered and
				 * generic S2P services doesn't need boundary limits.
				 */
				pcie_ipc_hme_user->flags	&= ~PCIE_IPC_HME_FLAG_BOUNDARY;
				pcie_ipc_hme_user->bound_bits	= 0;
				break;
#endif /* HME_MAPIFS_BUILD */
#ifdef HME_ULMU_STATS_BUILD
			case HME_USER_MUSTAT:
				hme_user->pages  = PCIE_IPC_HME_PAGES(HMO_ULMU_STATS_SIZE);
				hme_user->policy = HME_MGR_POOL;
				hme_user->class  = HME_CLASS_RAC;
				hme_user->mgr.pool.item_size = HMO_ULMUSCB_STATS_SIZE;
				hme_user->mgr.pool.items_max = HMO_ULMU_MAX_ADMIT;
				/* The user will be reassigned to USR_RAC in bhm_alloc */
				hme_user->sbtopcie_usr = SBTOPCIE_USR_MUSTAT;
				pcie_ipc_hme_user->bound_bits = 28;
				break;
#endif
#ifdef HME_PTEXTN_BUILD
			case HME_USER_PTEXTN:
				hme_user->pages  = PCIE_IPC_HME_PAGES(PTEXTN_IPC_HME_BYTES);
				hme_user->policy = HME_MGR_SGMT;
#ifdef WLRAC
				hme_user->class  = HME_CLASS_RAC;
				pcie_ipc_hme_user->bound_bits = 28;
#else
				hme_user->class  = HME_CLASS_MSC;
#endif
				hme_user->sbtopcie_usr = SBTOPCIE_USR_PTEXTN;
				break;
#endif /* HME_PTEXTN_BUILD */
#ifdef HME_DVMETA_OFFLOAD_BUILD
			case HME_USER_DVMETA:
				hme_user->pages  = PCIE_IPC_HME_PAGES(DVMETA_OFFLOAD_HME_BYTES);
				hme_user->policy = HME_MGR_SGMT;

				/* DVMETA_OFFLOAD only supported in RAC region. */
				hme_user->class  = HME_CLASS_RAC;
				pcie_ipc_hme_user->bound_bits = 28;	// RAC 256M middle window

				/* The user will be reassigned to USR_RAC in bhm_alloc */
				hme_user->sbtopcie_usr = SBTOPCIE_USR_DVMETA;
				break;
#endif /* HME_HMO_DVMETA_OFFLOAD_BUILD */

			default: // undef users or feature is disabled
				break;
			} // switch user_id
		}
		else {
			if (user_id == HME_USER_HMOSWP || user_id == HME_USER_SWPEXT ||
			    (user_id == HME_USER_RWSWAP && KMEM_SWAP_BUFFER())) {
				/* DHD allocates memory for SWP user before dongle advertizes
				 * the DMA buffer attributes (bind phase).
				 * So, bypass BHM memory allocation for SWP user in dongle
				 */
				alloc_from_bhm = FALSE;
			}
		}

#ifdef HNDBHM
#if defined(BCMQT)
		/**
		 * In BuPC (Veloce), there is no CMA and Linux can only allocate a max of
		 * 4MB memory due to Linux Page order limitation.
		 * But 4MB is not sufficient for all HME users and also MLO IPC needs
		 * virtual address so, allocate BHM memory only for HME_USER_MLOIPC.
		 * DHD will serve all other HME users during the PCIe IPC handshake.
		 */
		if (user_id != HME_USER_MLOIPC) {
			alloc_from_bhm = FALSE;
		}
#endif /* BCMQT */

		if (alloc_from_bhm) {
			// Inform DHD that Host memory is carved from BHM for this user.
			pcie_ipc_hme_user->flags |= PCIE_IPC_HME_FLAG_BHM;
#if defined(HME_MAPIFS_BUILD)
			if (bhm_map_enab() && (user_id == HME_USER_MAPIFS)) {
				pcie_ipc_hme_user->flags |= PCIE_IPC_HME_FLAG_BHM_MAP;
			}
#endif /* HME_MAPIFS_BUILD */
			/* And RESET PCIE IPC Segmentation flag */
			pcie_ipc_hme_user->flags &= ~PCIE_IPC_HME_FLAG_SGMT;
		} else
#endif /* HNDBHM */
		{

#ifdef HME_MLOIPC_BUILD
			/* MLO IPC needs virtual address and only BHM will provide virtual
			 * address of Host memory. So memory for MLO IPC rings
			 * should always be carved from BHM.
			 */
			ASSERT((hme_user->pages == 0) || (user_id != HME_USER_MLOIPC));
#endif /* HME_MLOIPC_BUILD */

			BCM_REFERENCE(alloc_from_bhm);

			/**
			 * Adjust the requested size if BHM is not available and user doesn't
			 * support PCIE IPC HME segmentation.
			 */
			if (((pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_SGMT) == 0) &&
				(hme_user->pages > PCIE_IPC_HME_NOBHM_PAGES_MAX)) {

				HME_PRINT("HME user %s mem adjusted to %d pages from %d pages\n",
					pcie_ipc_hme_user->name, PCIE_IPC_HME_NOBHM_PAGES_MAX,
					hme_user->pages);
				hme_user->pages = PCIE_IPC_HME_NOBHM_PAGES_MAX;
				ASSERT(user_id != HME_USER_HMOSWP && user_id != HME_USER_SWPEXT);
			}

			pcie_ipc_hme_user->pages = hme_user->pages;
			pcie_ipc_hme_user->bhm_offset = 0;

			hme_sys->req_pages += hme_user->pages;
		}

		hme_user->state  = HME_LINK_PEND; // also for undef users
	} // for each user_id

#ifdef HNDBHM
	if (bhm_enab()) {
#if !defined(BCMQT)
		/* Reserve SBTOPCIE window for the BHM memory region */
		if (bhm_sbtopcie_setup(BHM_LOC_DEFAULT) != BCME_OK) {
			HME_PRINT("HME bind PCIE IPC failed\n");
			return BCME_ERROR;
		}
#endif /* ! BCMQT */
		/* Carve host memory for HME users from BHM region */
		hme_sys->bhm_pages = hme_bhm_alloc();
	}
#endif /* HNDBHM */

	/* Set HME capability even if all user memories are carved from BHM */
	if (hme_sys->req_pages || hme_sys->bhm_pages) {
		HME_PRINT("HME bind PCIE IPC Request total %u pages\n", hme_sys->req_pages);
		pcie_ipc->dcap1 |= PCIE_IPC_DCAP1_HOST_MEM_EXTN;
	}

	pcie_ipc->host_mem_users   = HME_USERS_TOTAL;
	pcie_ipc->host_mem_size    = HME_PCIE_IPC_SIZE;
	pcie_ipc->host_mem_daddr32 = (uint32)(uintptr)(PCIE_IPC_HME(hme_sys));

	hme_sys->pcie_ipc_p        = pcie_ipc;

	HME_DEBUG(__hme_sys_audit(pcie_ipc, FALSE));

	return BCME_OK;

}   // hme_bind_pcie_ipc()

/**
 * +--------------------------------------------------------------------------+
 *
 * PCIE IPC HME Link Phase: Invoked by pciedev during link phase.
 *
 * + Audits DHD compatability with HME and its ability to service all user's HME
 *   request.
 * + Table of per user HME addresses are fetched from host memory via backplane
 *   copy to local stack memory.
 * + User's memory manager are initialized with the memory extension in host.
 * + User is marked as ISUP, upon binding the allocation/deallocation handlers.
 *
 * +--------------------------------------------------------------------------+
 */

int // HME Users Memory Extensions are retrieved from PCIE IPC in Link Phase
BCMPAGEABLEFN(hme_link_pcie_ipc)(void *pciedev, pcie_ipc_t *pcie_ipc)
{
	uint32       user_id, hme_dcap, hme_hcap;
	haddr64_t    pcie_ipc_hme_haddr64[HME_USERS_TOTAL]; // on stack!
	hme_sys_t  * hme_sys = HME_SYS();

	HME_DEBUG(HME_PRINT("PCIE IPC LINK HME"));
	memset(pcie_ipc_hme_haddr64, 0, sizeof(pcie_ipc_hme_haddr64));

	HME_DEBUG(hme_dump_pcie_ipc(pciedev, pcie_ipc));

	HME_ASSERT(pcie_ipc != (pcie_ipc_t*) NULL);

	hme_dcap = (pcie_ipc->dcap1 & PCIE_IPC_DCAP1_HOST_MEM_EXTN) ? 1 : 0;
	hme_hcap = (pcie_ipc->hcap1 & PCIE_IPC_HCAP1_HOST_MEM_EXTN) ? 1 : 0;

	// dcap::PCIE_IPC_DCAP1_HOST_MEM_EXTN is set only-if at-least-one HME page
	// was requested by any HME user
	if (!hme_dcap) // not even a single HME page requested across all users
		goto done;

	// HME service handshake log
	HME_PRINT("HME LINK PCIE IPC dcap<%u> hcap<%u> HME len<%u>"
		HADDR64_FMT "\n", hme_dcap, hme_hcap,
		pcie_ipc->host_mem_len, HADDR64_VAL(pcie_ipc->host_mem_haddr64));

	// Check whether DHD is HME compatible, as at-least-one page requested
	if (!hme_hcap) { // ERROR: DHD not compatible
		HME_PRINT("ERROR: HME Link Failure hcap 0x%08x\n", pcie_ipc->hcap1);
		HME_PRINT("ERROR: DHD not HME compatible\n");
		goto failure;
	}

	// Check whether DHD can service all HME requests
	// length is sum total of all request
	if (pcie_ipc->host_mem_len != PCIE_IPC_HME_BYTES(hme_sys->req_pages)) {
		HME_PRINT("ERROR: DHD cannot fulfill all HME requests\n");
		HME_PRINT("ERROR: HME Allocated memory %u != Requested %u bytes\n",
			pcie_ipc->host_mem_len, PCIE_IPC_HME_BYTES(hme_sys->req_pages));
		goto failure;
	}

	if (hme_sys->req_pages) {
		// Fetch the entire HME table from host memory to dongle local
		ASSERT(!HADDR64_IS_ZERO(pcie_ipc->host_mem_haddr64));
		_hme_table_copy(pcie_ipc->host_mem_haddr64, (uintptr)pcie_ipc_hme_haddr64);
	}

	// Audit requested pages against DHD
	for (user_id = 0; user_id < HME_USERS_TOTAL; user_id++)
	{
		uint16       pcie_ipc_hme_pages;
		pcie_ipc_hme_user_t * pcie_ipc_hme_user;
		hme_user_t * hme_user = HME_USER(hme_sys, user_id);
		pcie_ipc_hme_user     = PCIE_IPC_HME_USER(hme_sys, user_id);
		pcie_ipc_hme_pages    = pcie_ipc_hme_user->pages;

		BCM_REFERENCE(pcie_ipc_hme_pages);
		if (hme_user->pages == 0) {
			ASSERT(pcie_ipc_hme_pages == 0);
			ASSERT(HADDR64_IS_ZERO(pcie_ipc_hme_haddr64[user_id]));
			continue;
		}

#ifdef HNDBHM
		if (pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM) {
			ASSERT(pcie_ipc_hme_pages != 0);
			ASSERT(hme_user->pages == pcie_ipc_hme_pages);
			/* DHD shouldn't allocate memory for user with memory carved from BHM */
			ASSERT(HADDR64_IS_ZERO(pcie_ipc_hme_haddr64[user_id]));
			if (hme_user->bytes == 0) {
				/* BHM allocation failed in hme_bind_pcie_ipc().
				 * Get the dumps and force a trap
				 */
				HME_PRINT("HME ERROR: BHM ALLOC failed for HME user %s\n",
					pcie_ipc_hme_user->name);
				hme_dump(TRUE);
				OSL_SYS_HALT();
			}
			continue;
		}
#endif /* HNDBHM */

		// HME user config must not change after pciedev handshake with DHD
		ASSERT(hme_user->pages == pcie_ipc_hme_pages);
		ASSERT(!HADDR64_IS_ZERO(pcie_ipc_hme_haddr64[user_id]));

		HME_ASSERT(hme_user->state == HME_LINK_PEND);
	}

	// Complete HME manager configuration
	for (user_id = 0; user_id < HME_USERS_TOTAL; user_id++)
	{
		pcie_ipc_hme_user_t * pcie_ipc_hme_user;
		hme_user_t * hme_user = HME_USER(hme_sys, user_id);
		pcie_ipc_hme_user     = PCIE_IPC_HME_USER(hme_sys, user_id);

		if (hme_user->pages == 0) // undef user or feature disabled
			continue;

		// Don't record host info from PCIE IPC if carved from BHM
#ifdef HNDBHM
		if (pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM) {
			ASSERT(hme_user->bytes != 0);
		} else
#endif /* HNDBHM */
		{
			// Now, record the HME user bytes and haddr64 allocated by DHD
			hme_user->bytes = PCIE_IPC_HME_BYTES(hme_user->pages);

			HADDR64_LTOH(pcie_ipc_hme_haddr64[user_id]); // handle endian: redundant
			HADDR64_SET(hme_user->haddr64, pcie_ipc_hme_haddr64[user_id]);

			// Parse segment info if need
			if (pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_SGMT) {
				hme_parse_segment(hme_user);
			}
		}

		// Configure the HME manager and bind handlers
		switch (hme_user->policy) {
			case HME_MGR_SGMT:
			{
				hme_user->mgr.sgmt.front = 0U;
				hme_user->mgr.sgmt.bytes = hme_user->bytes;
				hme_user->get_fn = _hme_mgr_sgmt_get;
				hme_user->put_fn = _hme_mgr_sgmt_put;
				break;
			}

			case HME_MGR_POOL:
			{
				HME_ASSERT((hme_user->mgr.pool.item_size != 0) &&
				           (hme_user->mgr.pool.items_max != 0));
				ASSERT(hme_user->bytes >= (uint32)
				 (hme_user->mgr.pool.item_size * hme_user->mgr.pool.items_max));

				hme_user->mgr.pool.mwbmap =
					bcm_mwbmap_init(hme_sys->osh, hme_user->mgr.pool.items_max);
				ASSERT(hme_user->mgr.pool.mwbmap != NULL);
				hme_user->get_fn = _hme_mgr_pool_get;
				hme_user->put_fn = _hme_mgr_pool_put;
				break;
			}

			default:
				break;

		} // switch user policy

		hme_user->state = HME_USER_ISUP; // now, user can avail of HME

	} // for each user_id

	if (hme_sys->req_pages) {
		// Save pcie_ipc::host_mem_len, pcie_ipc::host_mem_haddr64 into hme_sys
		pcie_ipc_hme_t * pcie_ipc_hme;
		pcie_ipc_hme   = PCIE_IPC_HME(hme_sys);

		pcie_ipc_hme->bytes = pcie_ipc->host_mem_len;
		HADDR64_SET(pcie_ipc_hme->haddr64, pcie_ipc->host_mem_haddr64);
	}

	/* During DHD's PCIE IPC Training logging into shell */
	hme_dump(FALSE);

	HME_DEBUG(__hme_sys_audit(pcie_ipc, TRUE));

	HME_PRINT("PCIE IPC LINK HME OK\n");

done:
	return BCME_OK;

failure:
	HME_PRINT("PCIE IPC LINK HME KO\n");
	return BCME_ERROR;

}   // hme_link_pcie_ipc()

/**
 * +--------------------------------------------------------------------------+
 * PCIE IPC HME Dump (raw - no audit)
 * +--------------------------------------------------------------------------+
 */
void // Display the PCIE IPC HME dongle request and host response
BCMPAGEABLEFN(hme_dump_pcie_ipc)(void *pciedev, pcie_ipc_t *pcie_ipc)
{
	uint32    user_id, hme_dcap, hme_hcap;
	haddr64_t pcie_ipc_hme_haddr64[HME_USERS_TOTAL]; // On stack !

	HME_ASSERT(pcie_ipc != (pcie_ipc_t*) NULL);

	memset(pcie_ipc_hme_haddr64, 0, sizeof(pcie_ipc_hme_haddr64));

	hme_dcap = (pcie_ipc->dcap1 & PCIE_IPC_DCAP1_HOST_MEM_EXTN) ? 1 : 0;
	hme_hcap = (pcie_ipc->hcap1 & PCIE_IPC_HCAP1_HOST_MEM_EXTN) ? 1 : 0;

	HME_PRINT("\tHME dcap %u hcap %u host_mem len %u" HADDR64_FMT " page %u\n",
		hme_dcap, hme_hcap, pcie_ipc->host_mem_len,
		HADDR64_VAL(pcie_ipc->host_mem_haddr64), PCIE_IPC_HME_PAGE_SIZE);
	HME_PRINT("\tusers %u size %u daddr32 0x%08x\n",
		pcie_ipc->host_mem_users, pcie_ipc->host_mem_size,
		pcie_ipc->host_mem_daddr32);

	// Read the HME table from host memory to dongle local
	if ((hme_dcap & hme_hcap) && pcie_ipc->host_mem_len) {
		_hme_table_copy(pcie_ipc->host_mem_haddr64,
		                (uintptr)pcie_ipc_hme_haddr64);
	}

	if (pcie_ipc->host_mem_daddr32 != 0U) {
		pcie_ipc_hme_t      * pcie_ipc_hme;
		pcie_ipc_hme_user_t * pcie_ipc_hme_user;

		pcie_ipc_hme = (pcie_ipc_hme_t*)(uintptr)(pcie_ipc->host_mem_daddr32);

		HME_PRINT("\tversion %u users %u size %u bytes %u" HADDR64_FMT "\n\n",
			pcie_ipc_hme->version, pcie_ipc_hme->users, pcie_ipc_hme->size,
			pcie_ipc_hme->bytes, HADDR64_VAL(pcie_ipc_hme->haddr64));

		// Dump as-is the requested dngl user config and dhd allocated info
		HME_PRINT("\tID HMEUSR PAGES    BYTES HADDR_HI HADDR_LO ALN BND FLAG BHM_OFFSET\n");
		for (user_id = 0; user_id < HME_USERS_TOTAL; user_id++) {
			pcie_ipc_hme_user = &pcie_ipc_hme->user[user_id];
			HME_PRINT("\t%2u %6s %5u %8u %08x %08x %3u %3u %04x %9u\n",
				pcie_ipc_hme_user->user_id, pcie_ipc_hme_user->name,
				pcie_ipc_hme_user->pages,
				PCIE_IPC_HME_BYTES(pcie_ipc_hme_user->pages),
				HADDR64_VAL(pcie_ipc_hme_haddr64[user_id]),
				pcie_ipc_hme_user->align_bits, pcie_ipc_hme_user->bound_bits,
				pcie_ipc_hme_user->flags, pcie_ipc_hme_user->bhm_offset);
		}
	}

}   // hme_dump_pcie_ipc()

#ifdef HNDBME
/**
 * Library of wrapper routines to leverage ByteMoveEngine based DMA transfers
 * to/from Host Memory Extensions.
 */

/**
 * HME gets BME User H2D and D2H keys.
 */
int
BCMATTACHFN(hme_bind_bme)(void)
{
	hme_sys_t  * hme_sys = HME_SYS();

	HME_ASSERT(hme_sys->osh != NULL); // ensure hme_init invoked

	HME_ASSERT(hme_sys->bme_key[BME_USR_H2D] == BCME_ERROR);
	hme_sys->bme_key[BME_USR_H2D] = bme_get_key(hme_sys->osh, BME_USR_H2D);

	HME_DEBUG(HME_PRINT("HME registered user BME_USR_H2D Key[0x%08x]\n",
		hme_sys->bme_key[BME_USR_H2D]));

	HME_ASSERT(hme_sys->bme_key[BME_USR_D2H] == BCME_ERROR);
	hme_sys->bme_key[BME_USR_D2H] = bme_get_key(hme_sys->osh, BME_USR_D2H);
	HME_DEBUG(HME_PRINT("HME registered user BME_USR_D2H Key[0x%08x]\n",
		hme_sys->bme_key[BME_USR_D2H]));

	return BCME_OK;

}   // hme_bind_bme()

int
hme_d2h_xfer(const void *src_daddr32, haddr64_t *dst_haddr64, uint32 bytes,
             bool sync, int hme_user_id)
{
	int          cpy_key;
	uint64       src_daddr_u64, dst_haddr_u64;
	hme_sys_t  * hme_sys = HME_SYS();

	HME_ASSERT(hme_sys->bme_key[BME_USR_D2H] != BCME_ERROR);

	// Well known HME user requesting allocation operation
	if (hme_user_id != HME_USER_NOOP)
	{
		hme_user_t * hme_user = HME_USER(hme_sys, hme_user_id);
		BCM_REFERENCE(hme_user);

		// Audit parameters
		HME_ASSERT(hme_user_id < HME_USERS_TOTAL);
		HME_ASSERT(hme_user->policy == HME_MGR_POOL);
		HME_ASSERT(hme_user->mgr.pool.item_size >= bytes);

		*dst_haddr64 = hme_get(hme_user_id, bytes); // bytes ignored

		if (HADDR64_IS_ZERO(*dst_haddr64)) {
			HME_DEBUG(HME_PRINT("hme_d2h_xfer no mem\n"));
			return BCME_NOMEM;
		}
	}

	src_daddr_u64 = LOHI32_TO_U64(src_daddr32, 0U);
	HADDR64_TO_U64((*dst_haddr64), dst_haddr_u64);
	cpy_key = bme_mcopy64(hme_sys->osh, hme_sys->bme_key[BME_USR_D2H],
	                     src_daddr_u64, dst_haddr_u64, bytes);

	if (cpy_key < 0) { // 0 is valid, cpy_key is the engine index
		HME_DEBUG(HME_PRINT("hme_d2h_xfer bme_copy failure %d\n", cpy_key));
		return cpy_key;
	}

	if (sync == TRUE) {
		bme_sync_eng(hme_sys->osh, cpy_key);
		return BCME_OK;
	}

	return cpy_key; // BME engine index, to be used in sync opration

}   // hme_d2h_xfer()

int
hme_h2d_xfer(haddr64_t *src_haddr64, void *dst_daddr32, uint32 bytes,
             bool sync, int hme_user_id)
{
	int          cpy_key;
	uint64       src_haddr_u64, dst_daddr_u64;
	hme_sys_t  * hme_sys = HME_SYS();

	HME_ASSERT(hme_sys->bme_key[BME_USR_H2D] != BCME_ERROR);

	HADDR64_TO_U64((*src_haddr64), src_haddr_u64);
	dst_daddr_u64 = LOHI32_TO_U64(dst_daddr32, 0U);
	cpy_key = bme_mcopy64(hme_sys->osh, hme_sys->bme_key[BME_USR_H2D],
	                     src_haddr_u64, dst_daddr_u64, bytes);

	if (cpy_key < 0) { // 0 is valid, cpy_key is the engine index
		HME_DEBUG(HME_PRINT("hme_h2d_xfer bme_copy failure %d\n", cpy_key));
		return cpy_key;
	}

	if (sync == TRUE) {
		bme_sync_eng(hme_sys->osh, cpy_key);
	}

	if (hme_user_id != HME_USER_NOOP)
	{
		hme_user_t * hme_user = HME_USER(hme_sys, hme_user_id);
		BCM_REFERENCE(hme_user);

		// Audit parameters
		HME_ASSERT(sync == TRUE);
		HME_ASSERT(hme_user_id < HME_USERS_TOTAL);
		HME_ASSERT(hme_user->policy == HME_MGR_POOL);
		HME_ASSERT(hme_user->mgr.pool.item_size >= bytes);

		cpy_key = hme_put(hme_user_id, bytes, *src_haddr64); // overwrite cpy_key
	}

	return cpy_key;

}   // hme_h2d_xfer()

void
hme_h2d_sync(void)
{
	hme_sys_t * hme_sys = HME_SYS();
	HME_ASSERT(hme_sys->bme_key[BME_USR_H2D] != BCME_ERROR);
	bme_sync_usr(hme_sys->osh, BME_USR_H2D);
}   // hme_h2d_sync()

#endif /* HNDBME */

#ifdef HNDBHM
/*
 * +--------------------------------------------------------------------------+
 *  BHM: Boot Host Memory manager
 * +--------------------------------------------------------------------------+
 */
typedef struct bhm_sys bhm_sys_t;

typedef struct bhm_sys
{
	osl_t             * osh;		// backplane hnd_osh
	uint64              base_haddr_u64;	// BHM base received from DHD
	uint64              base_haddr_va_u64;	// Virtual Address of BHM base
	uint64              free_haddr_u64;	// haddr_u64 where next carving occurs
	uint32              free_size;		// Size of trailing free memory
	uint32              allocated;		// Bytes allocated for HME users
	uint32              orig_size;		// Bytes reserved by DHD
	// offset of host memory mapped to BHM_2 SBTOPCIE window from BHM base
	uint32              s2p_bhm_2_win_offset;
	bhm_sys_t         * bhm_map_sys;        // BHM used by MLO MAP

#if defined(HME_STATS_BUILD)
	struct {
		uint32          requests;       // Total requests
		uint32          failures;       // Total failures
	} stats;
#endif /* HME_STATS_BUILD */
} bhm_sys_t;

// +--- Globals and Static state ---------------------------------------------+

bhm_sys_t bhm_sys_g;
// Accessor Macros
#define BHM_SYS()                       (&bhm_sys_g)

static int // Audit the BHM LOCATION TLV fetched from SysMem Top
BCMATTACHFN(_bhm_location_tlv_audit)(void)
{
	int bcme = BCME_OK; // BCM Error return code

	bcme += (bhm_location_tlv_g.tlv_signature != BHM_LOCATION_TLV_SIGNATURE);
	bcme += (bhm_location_tlv_g.tlv_size != BHM_LOCATION_TLV_SIZE);
	bcme += (bhm_location_tlv_g.bhm_size == 0);

	if (bcme != BCME_OK) { // if any above statements are true
		HME_PRINT("BHM LOCATION TLV: signature 0x%08x size %u"
			" haddr64 hi 0x%08x lo 0x%08x VA hi 0x%08x lo 0x%08x bhm_size %u\n",
			bhm_location_tlv_g.tlv_signature, bhm_location_tlv_g.tlv_size,
			bhm_location_tlv_g.haddr64_hi, bhm_location_tlv_g.haddr64_lo,
			bhm_location_tlv_g.haddr64_va_hi, bhm_location_tlv_g.haddr64_va_lo,
			bhm_location_tlv_g.bhm_size);
	}
	return bcme;
} // _bhm_location_tlv_audit

int // BHM global system initialization. Invoked in hme_init().
BCMATTACHFN(bhm_init)(osl_t *hnd_osh)
{
	bhm_sys_t * bhm_sys = BHM_SYS();

	memset(bhm_sys, 0, sizeof(bhm_sys_t));
	bhm_sys->osh = hnd_osh; // see rte.c: backplane hnd osh

	if (_bhm_location_tlv_audit() != BCME_OK) {
		HME_PRINT("BHM LOCATION TLV not present; Featue is disabled\n");
		// return BCME_DATA_NOTFOUND;
		return BCME_OK;
	}

	/* Bind Boot Host Memory manager to DHD allocated memory passed
	 * via TLV bhm_location_tlv_t.
	 */
	bhm_sys->base_haddr_u64		=
		((uint64)bhm_location_tlv_g.haddr64_hi << 32) | bhm_location_tlv_g.haddr64_lo;
	bhm_sys->base_haddr_va_u64	=
		((uint64)bhm_location_tlv_g.haddr64_va_hi << 32) | bhm_location_tlv_g.haddr64_va_lo;
	bhm_sys->orig_size		= bhm_location_tlv_g.bhm_size;

	bhm_sys->free_haddr_u64		= bhm_sys->base_haddr_u64;
	bhm_sys->free_size		= bhm_sys->orig_size;

	HME_ASSERT(bhm_sys->base_haddr_u64 != 0);
	HME_ASSERT(bhm_sys->base_haddr_va_u64 != 0);

	HME_PRINT("BHM Memory: size %u" HADDR64_FMT" Virtual" HADDR64_FMT"\n",
		bhm_sys->free_size, HADDR_U64_VAL(bhm_sys->base_haddr_u64),
		HADDR_U64_VAL(bhm_sys->base_haddr_va_u64));

#if defined(BCMMLO)
	bhm_map_sys_init();
#endif /* BCMMLO */

	return BCME_OK;
} // bhm_init

bool /* Is BHM memory reserved by Host Driver (DHD) */
bhm_enab(void)
{
	bhm_sys_t * bhm_sys = BHM_SYS();
	return (bhm_sys->orig_size != 0);
}

static int
_bhm_alloc_rac_total_bytes(uint8 *bound_bits)
{
	hme_sys_t  * hme_sys = HME_SYS();
	uint32       user_id;
	uint32       bhm_pages = 0;

	ASSERT(bound_bits);

	*bound_bits = 0;

	/* Check if the total RAC BHM memories can be allocated by BHM */
	for (user_id = 0; user_id < HME_USERS_TOTAL; ++user_id) {
		hme_user_t * hme_user = HME_USER(hme_sys, user_id);
		pcie_ipc_hme_user_t * pcie_ipc_hme_user;
		pcie_ipc_hme_user   = PCIE_IPC_HME_USER(hme_sys, user_id);

		if (hme_user->class != HME_CLASS_RAC) continue;

		if (((pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM) == 0) ||
			(hme_user->pages == 0)) {
			continue;
		}

		ASSERT(!(pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM_MAP));
		bhm_pages += hme_user->pages;
		if (*bound_bits) {
			ASSERT(*bound_bits == pcie_ipc_hme_user->bound_bits);
		} else {
			*bound_bits = pcie_ipc_hme_user->bound_bits;
		}
	}

	return PCIE_IPC_HME_BYTES(bhm_pages);
}

static hme_alloc_dir_t
bhm_alloc_rac_dir(void)
{
	uint32          rac_bhm_bytes = 0;
	uint8           bound_bits = 0;
	hme_alloc_dir_t rac_dir = HME_ALLOC_DIR_FRONT;

	rac_bhm_bytes = _bhm_alloc_rac_total_bytes(&bound_bits);
	if (rac_bhm_bytes && bound_bits) {
		uint32      boundary_mask, boundary_len;
		uint32      pa_base, pa_end;
		bhm_sys_t * bhm_sys = BHM_SYS();

		boundary_len = (1 << bound_bits);
		boundary_mask = boundary_len - 1;

		/* Check if the requested len straddles two memory regions (Boundary) */
		pa_base = (uint32)bhm_sys->free_haddr_u64 & boundary_mask;
		pa_end  = (pa_base + rac_bhm_bytes) & boundary_mask;

		/* Check if BHM memory crosses boundary if allocated from front */
		if (pa_base > pa_end) {
			rac_dir = HME_ALLOC_DIR_END;
		}
	}

	return rac_dir;
}

int // Allocate HME user memory from Boot Host Memory - BHM
bhm_alloc(uint32 hme_user_id, hme_user_t * hme_user, pcie_ipc_hme_user_t * pcie_ipc_hme_user,
	hme_alloc_dir_t dir)
{
	bhm_sys_t * bhm_sys = BHM_SYS();
	uint64      bhm_haddr_u64;
	uint32      hme_user_bytes;
	bool        alloc_from_end = FALSE;

	if (pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM_MAP) {
		ASSERT(bhm_map_enab());
		bhm_sys = bhm_sys->bhm_map_sys;
		HME_PRINT("BHM alloc from BHM MAP area for user %d\n", hme_user_id);
	}

	HADDR64_ZERO(hme_user->haddr64);
	hme_user_bytes = PCIE_IPC_HME_BYTES(hme_user->pages);
	ASSERT(hme_user_bytes > 0);

	/* BHM is always aligned to 4K page */
	ASSERT(ISALIGNED((uint32)bhm_sys->free_haddr_u64, (1 << pcie_ipc_hme_user->align_bits)));

	if (hme_user->class == HME_CLASS_RAC) {
		uint32      boundary_mask, boundary_len;
		uint32      pa_base, pa_end;
		boundary_len = (1 << pcie_ipc_hme_user->bound_bits);
		boundary_mask = boundary_len - 1;

		/* Check if the requested len straddles two memory regions (Boundary) */
		pa_base = (uint32)bhm_sys->free_haddr_u64 & boundary_mask;
		pa_end  = (pa_base + hme_user_bytes) & boundary_mask;

		if (dir == HME_ALLOC_DIR_FRONT) {
			// crosses boundary check
			if (pa_base > pa_end)
				goto bhm_alloc_failure;
		} else if (dir == HME_ALLOC_DIR_END) {
			pa_base = (uint32)(bhm_sys->free_haddr_u64 +
				(bhm_sys->free_size - hme_user_bytes)) & boundary_mask;
			pa_end  = (pa_base + hme_user_bytes) & boundary_mask;
			if (pa_base > pa_end)
				goto bhm_alloc_failure;
			alloc_from_end = TRUE;
		} else {
			/* Check if BHM memory crosses boundary if allocated from front */
			if (pa_base > pa_end) {
				pa_base = (uint32)(bhm_sys->free_haddr_u64 +
						(bhm_sys->free_size - hme_user_bytes)) &
						boundary_mask;
				pa_end  = (pa_base + hme_user_bytes) & boundary_mask;
				/* Check if BHM memory crosses boundary if allocated from end */
				if (pa_base > pa_end) {
					/* No memory block available within 256MB boundary limit */
					goto bhm_alloc_failure;
				}

				alloc_from_end = TRUE;
			}
		}
	} else {
		/* If carved from BHM then S2P window boundary limits are not required  */
		pcie_ipc_hme_user->flags	&= ~PCIE_IPC_HME_FLAG_BOUNDARY;
		pcie_ipc_hme_user->bound_bits	= 0;
	}

	/* Check if BHM memory is available for the HME user */
	if (bhm_sys->free_size < hme_user_bytes) {
		goto bhm_alloc_failure;
	}

	// Carve HME user memory from BHM
	if (alloc_from_end) {
		bhm_haddr_u64	= bhm_sys->free_haddr_u64 + (bhm_sys->free_size - hme_user_bytes);
	} else {
		bhm_haddr_u64	= bhm_sys->free_haddr_u64;
		bhm_sys->free_haddr_u64	+= hme_user_bytes;
	}
	bhm_sys->free_size	-= hme_user_bytes;
	bhm_sys->allocated	+= hme_user_bytes;

	/* Initialize HME user with BHM memory details */
	HADDR64_FROM_U64(hme_user->haddr64, bhm_haddr_u64);
	hme_user->bytes		= hme_user_bytes;
	hme_user->bhm_offset	= (uint32)(bhm_haddr_u64 - bhm_sys->base_haddr_u64);

	if (hme_user->class == HME_CLASS_RAC) {
		/* RAC users will use S2P middle window,
		 * change the S2P user mapped to BHMRAC
		 */
		hme_user->sbtopcie_usr = SBTOPCIE_USR_BHMRAC;
	} else if ((bhm_sys->s2p_bhm_2_win_offset == 0) ||
		(hme_user->bhm_offset < bhm_sys->s2p_bhm_2_win_offset)) {
		hme_user->sbtopcie_usr = SBTOPCIE_USR_BHM_1;

		if (bhm_sys->s2p_bhm_2_win_offset &&
			((hme_user->bhm_offset + hme_user_bytes) > bhm_sys->s2p_bhm_2_win_offset)) {
			HME_PRINT("WARN: %s HME memory is covered by two SBTOPCIE BHM windows\n",
				hme_user_name[hme_user_id]);
		}
	} else {
		hme_user->sbtopcie_usr = SBTOPCIE_USR_BHM_2;
	}

	HME_STATS(bhm_sys->stats.requests++);

	HME_PRINT("BHM ALLOC: Success class %d user %2u [%s] bytes %7u " HADDR64_FMT "\n",
		hme_user->class, hme_user_id, hme_user_name[hme_user_id],
		hme_user_bytes, HADDR64_VAL(hme_user->haddr64));

	return BCME_OK;

bhm_alloc_failure:

	HME_STATS(bhm_sys->stats.failures++);
	HME_PRINT("BHM ALLOC: Failure class %d user %2u [%s] bytes %7d free_size %u\n",
		hme_user->class, hme_user_id, hme_user_name[hme_user_id],
		hme_user_bytes, bhm_sys->free_size);

	return BCME_NOMEM;

} // bhm_alloc

static uint64 // Given the Physical address of BHM memory, fetch the virtual address.
bhm_phy2virt(bhm_location_t bhm_loc, uint64 haddr_u64)
{
	bhm_sys_t * bhm_sys = BHM_SYS();
	int64	bhm_offset;

	if (bhm_loc == BHM_LOC_MAP) {
		ASSERT(bhm_map_enab());
		bhm_sys = bhm_sys->bhm_map_sys;
	}

	/* Get offset of requested address from BHM base physical address */
	bhm_offset = haddr_u64 - bhm_sys->base_haddr_u64;
	if ((bhm_offset < 0) || (bhm_offset > bhm_sys->orig_size)) {
		HME_PRINT("%s: Requested Host Memory "HADDR64_FMT" is not carved from BHM\n",
			__FUNCTION__, HADDR_U64_VAL(haddr_u64));
		OSL_SYS_HALT();
		return (uint64)0;
	}

	return (bhm_sys->base_haddr_va_u64 + bhm_offset);
} // bhm_phy2virt

void // Debug dump BHM subsystem
bhm_dump(bhm_location_t bhm_loc, bool verbose)
{

	bhm_sys_t * bhm_sys = BHM_SYS();

	if ((bhm_loc == BHM_LOC_MAP) && ((bhm_sys = bhm_sys->bhm_map_sys) == NULL)) {
		return;
	}

	HME_PRINT("BHM_%s:\n", (bhm_loc == BHM_LOC_MAP) ? "MAP" : "DEFAULT");
	HME_PRINT("Base : Bytes %8u " HADDR64_FMT "\n",
		bhm_sys->orig_size, HADDR_U64_VAL(bhm_sys->base_haddr_u64));
	HME_PRINT("Free : Bytes %8u " HADDR64_FMT "\n",
		bhm_sys->free_size, HADDR_U64_VAL(bhm_sys->free_haddr_u64));
	HME_PRINT("Alloc: Bytes %8u\n", bhm_sys->allocated);
	HME_PRINT("s2p_bhm_2_win_offset %u\n", bhm_sys->s2p_bhm_2_win_offset);
	HME_STATS(HME_PRINT("\t\t   STATS: requests %u failures %u\n",
		bhm_sys->stats.requests, bhm_sys->stats.failures));
	HME_STATS_ZERO(bhm_sys->stats.requests);
	HME_STATS_ZERO(bhm_sys->stats.failures);

} // bhm_dump

bool // Returns TRUE if SBTOPCIE windows needs to be reserved for BHM region
BCMATTACHFN(bhm_bind_sbtopcie)(void)
{

#if defined(BCMQT)
	return FALSE;
#else /* BCMQT */
	return bhm_enab();
#endif /* BCMQT */

} // bhm_bind_sbtopcie

#if !defined(BCMQT)
/* Reserve SBTOCPIE private window for BHM region.
 *
 * Implementation caveat:
 * BHM region might be covered by two S2P small windows (32MB fixed size) but
 * the windows are contiguous so HME user's memory carved from BHM need not be
 * bounded to SBTOPCIE window size.
 */
static int
BCMATTACHFN(bhm_sbtopcie_setup)(bhm_location_t bhm_loc)
{
	int s2p_bhm_2_win_offset;
	bhm_sys_t  * bhm_sys = BHM_SYS();

	if (bhm_loc == BHM_LOC_MAP) {
		return BCME_OK;
	}

	s2p_bhm_2_win_offset = sbtopcie_bhm_usr_setup(bhm_sys->base_haddr_u64,
		bhm_sys->orig_size);
	if (s2p_bhm_2_win_offset < 0) {
		HME_PRINT("BHM sbtopcie window setup failure. error %d\n",
			s2p_bhm_2_win_offset);
		ASSERT(s2p_bhm_2_win_offset >= 0);
		return s2p_bhm_2_win_offset;
	}

	bhm_sys->s2p_bhm_2_win_offset = (uint32)s2p_bhm_2_win_offset;

	return BCME_OK;

} // bhm_sbtopcie_setup
#endif /* ! BCMQT */

#if defined(BCMMLO)
static int // Audit the BHM LOCATION TLV fetched from SysMem Top
_bhm_map_location_tlv_audit(void)
{
	int bcme = BCME_OK; // BCM Error return code

	bcme += (bhm_map_location_tlv_g.tlv_signature != BHM_MAP_LOCATION_TLV_SIGNATURE);
	bcme += (bhm_map_location_tlv_g.tlv_size != BHM_LOCATION_TLV_SIZE);
	bcme += (bhm_map_location_tlv_g.bhm_size == 0);

	if (bcme != BCME_OK) { // if any above statements are true
		HME_PRINT("BHM MAP LOCATION TLV: signature 0x%08x size %u"
			" haddr64 hi 0x%08x lo 0x%08x VA hi 0x%08x lo 0x%08x bhm_size %u\n",
			bhm_map_location_tlv_g.tlv_signature, bhm_map_location_tlv_g.tlv_size,
			bhm_map_location_tlv_g.haddr64_hi, bhm_map_location_tlv_g.haddr64_lo,
			bhm_map_location_tlv_g.haddr64_va_hi, bhm_map_location_tlv_g.haddr64_va_lo,
			bhm_map_location_tlv_g.bhm_size);
	}
	return bcme;
} // _bhm_location_tlv_audit

int
bhm_map_sys_init(void)
{
	bhm_sys_t * bhm_sys = BHM_SYS();
	bhm_sys_t * bhm_map_sys;

	if (bhm_sys->bhm_map_sys != NULL) {
		HME_PRINT("bhm_map_sys was already inited\n");
		return BCME_OK;
	}

	if (_bhm_map_location_tlv_audit() != BCME_OK) {
		HME_PRINT("BHM MAP LOCATION TLV not present; Featue is disabled\n");
		return BCME_OK;
	}

	if ((bhm_map_sys = MALLOCZ(bhm_sys->osh, sizeof(bhm_sys_t))) == NULL) {
		HME_PRINT("%s: out of memory\n", __FUNCTION__);
		return BCME_NOMEM;
	}

	bhm_map_sys->base_haddr_u64 = ((uint64)bhm_map_location_tlv_g.haddr64_hi << 32) |
			bhm_map_location_tlv_g.haddr64_lo;
	bhm_map_sys->base_haddr_va_u64 = ((uint64)bhm_map_location_tlv_g.haddr64_va_hi << 32) |
			bhm_map_location_tlv_g.haddr64_va_lo;
	bhm_map_sys->orig_size = bhm_map_location_tlv_g.bhm_size;
	bhm_map_sys->free_haddr_u64 = bhm_map_sys->base_haddr_u64;
	bhm_map_sys->free_size = bhm_map_sys->orig_size;

	HME_ASSERT(bhm_map_sys->base_haddr_u64 != 0);
	HME_ASSERT(bhm_map_sys->base_haddr_va_u64 != 0);

	bhm_sys->bhm_map_sys = bhm_map_sys;

	HME_PRINT("MLO BHM MAP Memory: size %u" HADDR64_FMT" Virtual" HADDR64_FMT"\n",
		bhm_map_sys->free_size, HADDR_U64_VAL(bhm_map_sys->base_haddr_u64),
		HADDR_U64_VAL(bhm_map_sys->base_haddr_va_u64));

	return BCME_OK;
}
#endif /* BCMMLO */

bool /* Is BHM_MAP memory reserved by Host Driver (DHD) */
bhm_map_enab(void)
{
	bhm_sys_t * bhm_sys = BHM_SYS();
	return (bhm_sys->bhm_map_sys && (bhm_sys->bhm_map_sys->orig_size != 0));
}
#endif /* HNDBHM */
