/*
	<:copyright-BRCM:2024:DUAL/GPL:standard

	Copyright (c) 2024 Broadcom
	All Rights Reserved

	Unless you and Broadcom execute a separate written software license
	agreement governing use of this software, this software is licensed
	to you under the terms of the GNU General Public License version 2
	(the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
	with the following added to such license:

	As a special exception, the copyright holders of this software give
	you permission to link this software with independent modules, and
	to copy and distribute the resulting executable under terms of your
	choice, provided that you also meet, for each linked independent
	module, the terms and conditions of the license of that module.
	An independent module is a module which is not derived from this
	software.  The special exception does not apply to any modifications
	of the software.

	Not withstanding the above, under no circumstances may you combine
	this software in any way with any other Broadcom software provided
	under a license other than the GPL, without Broadcom's express prior
	written consent.

	:>
 */

 /* Portion of this code may have been modified by generative ai */

#ifndef __WKBUFF_H_INCLUDED__
#define __WKBUFF_H_INCLUDED__

/*
 * =============================================================================
 *
 * File Name  : wkbuff.h
 *
 * Description: Definition of a Wireless Kernel Buffer (WKB) packet context.
 *
 * The wkbuff_t layout has been adapted from the Dongle lbuf_t structure that
 * is embedded in the data-buffer.
 *
 * Refer bcm_pkt_lengths.h for BPM buffer layout
 *
 * wkbuff_t based packet context, a 256 Byte cache-line aligned region is embedded
 * in the data-buffer and is composed of sub-contexts,
 * namely
 *  - 48 Byte CONTROL
 *      - 32B SW: Maintains a packet databuffer in packet lists and
 *                tracks a packet's memory and priority attributes
 *      - 16B HW: Region accommodates 4 miscellaneous parameters per packet.
 *                Parameters are primarily for HWSPC actions that may be
 *                performed, namely, SPC_RX or SPC_TX operations
 *  - 96 Byte FRAGMENT:
 *      - Carries the fragment information of 8 MSDUs like Buffer Memory
 *        attributes (2B frag_key), 2B Length and 8B Data pointer
 *  - 64 Byte EXTENSION SW
 *      - 48B WLAN  : WLAN UpperMAC Packet Tag and referenced as PKTTAG().
 *                    Used to cache computation results that need to be
 *                    persistent for the lifetime of the packet in the
 *                    WLAN device driver.
 *      - 16B USR   : For Customer use (to extend PKTTAG)
 * - 32 Byte FRAGIDS:
 *      - Carries the table of 4 Byte host_pktids, one per fragment.
 * - 16 Byte EXTENSION LINUX
 *      - 16B Linux : a 8B back pointer pNbuff to SKB|FKB and a 4B pool Manager
 *                    and a 4B pad
  *
 * Implementation Note:
 *
 *  - Common APIs provided: pushing, pulling, reading, writing, freeing
 *  - Frag '0' databuffer hosting wkbuff_t should always be a buffer with
 *    BPM layout
 *  - WKB packet context pointers are encoded using NBuff type WKBUFF_PTR
 *
 * ---------------------------------------------------------------------------
 * Naming Convention: MUST USE HWSPC namespace and WKB prefix
 *  HWA2.x Series reserved for Dongle Mode
 *  HWA4.x Series reserved for NIC Mode, aka HWSPC
 *
 *  wkbuff_t structure and definitions must be accessible
 *      to Network Processor,
 *      to HWSPC device driver,
 *      to libraries like PKTFWD.
 *
 * All fields use Little Endian format, ARMv7 or ARMv8 Linux SDK.
 *
 * ---------------------------------------------------------------------------
 *
 * REFERENCE: hnd_pp_lbuf.h struct lbuf known to HWA Packet Pager as 3 sections
 *          hnd_pp_lbuf_control_t   control
 *          hnd_pp_lbuf_pkttag_t    pkttag
 *          hnd_pp_lbuf_fraginfo_t  fraginfo
 *
 * ---------------------------------------------------------------------------
 *  BCM_WKB_LITE:
 *    - Allows to use WKB feature with vanilla Linux kernels E.g BuPC and Veloce
 *      Vanilla kernel doesn't support FKB, GBPM, BLOG etc
 *    - WKB_LITE (wl.ko) downloads SDK dependent files (like nbuff.h, wkbuff.h/c,
 *      bcm_pkt_lengths.h) during compilation through wl/linux/Makefile
 *    - WKB_LITE mimics GBPM using its own HW (MPM/FPM) and SW (BPM) pools
 *    - BCM_WKB_LITE is used to bypass SDK dependent APIs for standalone wl.ko
 * =============================================================================
 */

#if defined(CONFIG_BCM_WKB)
#if !defined(BCM_WKB_LITE)
#include <linux/types.h>            /* include ISO C99 inttypes.h             */
#include <linux/kernel.h>
#include "bcm_assert.h"
#include <linux/bcm_recycle_key.h>
#endif /* ! BCM_WKB_LITE */
#include <bcm_pkt_lengths.h>
#include <linux/pvmap.h>


/* Following code was modified by generative ai. */
/**
 * -----------------------------------------------------------------------------
 * Section: BCM_WKB Compatability Control
 * BCM Wireless Kernel Buffer Abstract Data Type <version, release, patch>
 * 
 * 1.0.0 : Initial version (6.3 SDK - Deprecated)
 * 1.1.0 : HW_MISC, PVMAP (6.4 SDK)
 * -----------------------------------------------------------------------------
 */

/** 32 bit [ <16 bit version> : <8 bit release> : <8 bit patch> ] */
#define WKB_V(VRP)               ((uint16_t) ((VRP) >> 16))
#define WKB_R(VRP)               ((uint8_t)  ((VRP) >>  8))
#define WKB_P(VRP)               ((uint8_t)  ((VRP) >>  0))

#define WKB_VERSION(version, release, patch) \
    (((version) << 16) + ((release) << 8) + ((patch) << 0))

#define WKB_VERSIONCODE(ADT)    \
    WKB_VERSION(ADT ##_VERSION, ADT ##_RELEASE, ADT ##_PATCH)

#define WKB_VERSION_NONE         (0)

/** Version Release Patch: Dot Notation Form */
#define WKB_VRP_FMT              " \033[1m\033[34m%s[%u.%u.%u]\033[0m"
#define WKB_VRP_VAL(NAME, VRP) \
    #NAME, WKB_V(VRP), WKB_R(VRP), WKB_P(VRP)

#define BCM_WKB_VERSION           (1)
#define BCM_WKB_RELEASE           (1)
#define BCM_WKB_PATCH             (0)
#define BCM_WKB_VERSIONCODE       WKB_VERSIONCODE(BCM_WKB)

/* End of generative ai modified code */

/* Module param to control debug levels at run-time */
extern int __wkb_dbg;

/**
 * -----------------------------------------------------------------------------
 * Section : Macros used in WKB Namespace
 * -----------------------------------------------------------------------------
 */
#define WKB_NOOP                    do { /* no-op */ } while (0)

/** Error/Warn/Debug Control */
#if IS_ENABLED(CONFIG_BCM_WLAN_REMOVE_INTERNAL_DEBUG)
#define CC_WKB_DEBUG                (0)
#else /* ! CONFIG_BCM_WLAN_REMOVE_INTERNAL_DEBUG */
#define CC_WKB_DEBUG                (1)
#endif /* ! CONFIG_BCM_WLAN_REMOVE_INTERNAL_DEBUG */

/** Errors always enabled ... avoid using PRINT, use TRACE or PTRACE */
#define WKB_ERROR(fmt, arg...)      \
    printk(CLRr "%s: " fmt CLRnl, __FUNCTION__, ##arg)
#define WKB_PRINT(fmt, arg...)      \
    printk(CLRg "%s: " fmt CLRnl, __FUNCTION__, ##arg)

#define WKB_BUG(exp)                do { if (!(exp)) BUG(); } while (0)

/** Assert and Warnings enabled at level 1 and above */
#if (CC_WKB_DEBUG >= 1)
#define WKB_ASSERT(exp)             BCM_ASSERT_A(exp)
#define WKB_WARN(fmt, arg...)       \
    printk(CLRm "%s: " fmt CLRnl, __FUNCTION__, ##arg)
#else
#define WKB_ASSERT(exp)             WKB_NOOP
#define WKB_WARN(fmt, arg...)       WKB_NOOP
#endif /* CC_WKB_DEBUG < 1 */

/** Function entry and Trace enabled at level 2 and above */
#if (CC_WKB_DEBUG >= 2)
#define WKB_FUNC()                  printk(CLRb "%s" CLRnl, __FUNCTION__)
#define WKB_TRACE(fmt, arg...)      \
    printk(CLRb "%s: " fmt CLRnl, __FUNCTION__, ##arg)
#else
#define WKB_FUNC()                  WKB_NOOP
#define WKB_TRACE(fmt, arg...)      WKB_NOOP
#endif /* CC_WKB_DEBUG < 1 */

/** Per "P"acket Function entry and Trace enabled at level 3 and above */
#if (CC_WKB_DEBUG >= 3)
#define WKB_PFUNC()                 printk(CLRb "%s" CLRnl, __FUNCTION__)
#define WKB_PTRACE(fmt, arg...)     \
    printk(CLRc "%s: " fmt CLRnl, __FUNCTION__, ##arg)
#else
#define WKB_PFUNC()                 WKB_NOOP
#define WKB_PTRACE(fmt, arg...)     WKB_NOOP
#endif /* CC_WKB_DEBUG < 3 */

/** WKB return codes */
#define WKB_FAILURE                 (-1)
#define WKB_SUCCESS                 (0)

/* WKB address print format */
#define WKB_ADDR_FMT                "0x%px"
#define WKB_ADDR_VAL(ptr)           ((void *)(ptr))

/**
 * HWSPC Defaults match these Data Buffer Configuration
 *
 * wkbuff_t is placed at the start of databuffer.
 *  Headroom starts at an offset of 512B from start of Databuffer
 *  512 Byte Headroom is large enough to carry a RxFIFO1 RxSts+UcSTs+D11_Hdr
 *  Data Payload room is 2KBytes [FIXME: Only Mgmt frames need 2KBytes]
 *  Optional tailroom of 64Bytes to make skb::end 64Byte cacheline aligned
 *
 *  WKB offset should align with BPM buffer offsets defined in bcm_pkt_lengths.h
 */

                                        /* HWSPC_DB_WKB_OFFSET_REG audit */
#define WKB_DB_CTXT_OFFSET      BCM_PKT_WKB_OFFSET
#define WKB_DB_CTXT_BYTES       BCM_PKT_WKB_BYTES

                                        /* HWSPC_DB_TLM_OFFSET_REG audit */
/* HWSPC doesn't touch TLM and FKB regions and only provide a single register
 * for combined regions
 */
#define WKB_DB_TLM_OFFSET       BCM_PKT_TLM_OFFSET
#define WKB_DB_TLM_BYTES        (BCM_PKT_TLM_BYTES + BCM_PKT_FKB_BYTES)

                                        /* HWSPC_DB_HDRM_OFFSET_REG audit */
#define WKB_DB_HDRM_OFFSET      BCM_PKT_HEADROOM_OFFSET
#define WKB_DB_HDRM_BYTES       BCM_PKT_HEADROOM    /* RxFIFO1 [RxS+UcS+D11] */

                                        /* HWSPC_DB_PYLD_OFFSET_REG audit */
#define WKB_DB_PYLD_OFFSET      BCM_PKT_PYLD_OFFSET

/* XXX: FIXME: MPM databuffers may be of variable sizes,
 * to store small and jumbo frames
 */
#define WKB_DB_PYLD_BYTES       BCM_PKT_PYLD_BYTES  /* 2KB for 802.3, RxFIFO0 */
/* Total size for BPM/MPM buffers */
#define WKB_DB_BYTES            BCM_PKTBUF_SIZE  /* Total size for BPM/MPM buffers */

/**
 * WLAN needs larger buffer (Min 2K) for Management/Event frames
 * So maintaining a separate pool for these frames in wkbuff.c (refer wkb_lcl_pool_init())
 * Uses the same buffer layout as BCM_PKT but Payload region size differs
 *
 * Min 2K for LCL buffers
 */
#define WKB_DB_LCL_PYLD_BYTES   GREATER(WKB_DB_PYLD_BYTES, 2048)

/* Total buf size for LCL buffers */
#define WKB_DB_LCL_BYTES        \
    (WKB_DB_BYTES - WKB_DB_PYLD_BYTES + WKB_DB_LCL_PYLD_BYTES)


/**
 * HWSPC defaults match these WKB Packet Context Configuration
 *
 * 256Byte Packet CONTEXT       :   CONTROL 48B + FRAGMENT 96B +
 *                                  EXTNSW 64B + FRAGIDS 32B + EXTNLX 16B
 *
 *  CONTROL 48B         =   CtrlSW 32B + CtrlHW 16B
 *      ControlSW 32B pktparm   :   next link data len prio, frag control
 *      ControlHW 16B FIFOparm  :   wlFlowInf/rxfifo or txfifo parameters
 *
 *  FRAGMENT 96B        =   FRAGCNT_MAX=8 * FRAGITM_SIZE 12B
 *      Fragment_Item 12B       :   FragLen 2B + FragData64 8B + FragKey 2B
 *
 *  EXTENSION SW 64B       =   EXTENSION: WLAN 48B + USR 16B
 *      Extension WLAN  48B     :   pkt_tag 48B
 *      Extension USR   16B     :   pkt_usr 16B
 *
 *  FRAGMENT IDS 32B    =   FRAGCNT_MAX 8 * FRAG_DB_ID_BYTES 4B
 *
 *  Extension LINUX 16B =   pkt_ref 8B + pkt_mgr 4B + pkt_pad 4B
 *
 *  WKBUFF TOTAL_SIZE   = 48B + 96B + 64B + 32B + 16B = 256 Bytes
 */

#define WKB_CTRLSW_BYTES        32      /* HWSPC_WKB_CTRLSW_BYTES_REG audit */
#define WKB_CTRLHW_BYTES        16      /* HWSPC_WKB_CTRLHW_BYTES_REG audit */

                                        /* HWSPC_WKB_FRAGMEM_BYTES_REG audit */
#define WKB_FRAGITM_BYTES       12      /* frag: len 2B + data 8B + key 2B */

#define WKB_FRAGCNT_MAX         8       /* HWSPC_WKB_FRAGCNT_MAX_REG audit */
#define WKB_FRAGMEM_BYTES       (WKB_FRAGCNT_MAX * WKB_FRAGITM_BYTES)


#define WKB_FRAG_DB_ID_BYTES    4       /* wkb_db_id_t or host_pktid 4B */
#define WKB_FRAGIDS_BYTES       (WKB_FRAGCNT_MAX * WKB_FRAG_DB_ID_BYTES)

/* 802.11 requirement to align all AMSDU subframes (except last)
 * length to 4Bytes
 */
#define WKB_FRAG_LEN_ALIGN      4

/**
 * A Extension SW Structure EXTNSW is composed of :
 *
 *  Extension for WLAN UMAC     EXTNWL 48Byte section
 *      pkt_tag 48B             :   WLAN UpperMAC Packet Tag storage
 *
 *  Extension for Customers     EXTNXX 16Byte section
 *      pkt_usr 16B             :   Storage for customers to extend pkt_tag
 *
 */
                                        /* HWSPC_WKB_EXTNSW_BYTES_REG audit */
#define WKB_EXTNWL_BYTES        48      /* Extension WLAN UpperMAC */
#define WKB_EXTNXX_BYTES        16      /* Extension for Customers pkt_usr */

#define WKB_EXTNSW_BYTES        (WKB_EXTNWL_BYTES + WKB_EXTNXX_BYTES)

/*
 *  Extension for LINUX OS      EXTNLX 16Byte section
 *      pkt_ref 8B              :   Back pointer to NTK buffer pNbuff fkb|skb
 *      pkt_mgr 4B              :   OS field, e.g. SW Pool Manager
 *      pkt_pad 4B              :   UNUSED
 */
                                        /* HWSPC_WKB_EXTNLX_BYTES_REG audit */
#define WKB_EXTNLX_BYTES        16      /* Extension LINUX */

/**
 * sizeof(wkbuff_t) = WKB_CTX 256B
 *                  = CTRL 48B + FRAG 96B + EXTNSW 64B
 *                    + FRAGIDS 32B + EXTNLX 16B
 */
#define WKB_CTRL_BYTES          (WKB_CTRLSW_BYTES + WKB_CTRLHW_BYTES)
#define WKB_FRAG_BYTES          (WKB_FRAGMEM_BYTES + WKB_FRAGIDS_BYTES)
#define WKB_EXTN_BYTES          (WKB_EXTNSW_BYTES + WKB_EXTNLX_BYTES)

#define WKB_CTXT_BYTES          \
    (WKB_CTRL_BYTES + WKB_FRAG_BYTES + WKB_EXTN_BYTES)

/* To derive a HWSPC_DB_CTXT_BYTES, include WKB_CTXT_PAD_BYTES
 *  HWSPC bzeros the PAD bytes
 */
#define WKB_DB_CTXT_PAD_BYTES   0

/**
 *  pv64_t ADT : 64bit aligned address type storage of a PhysADDR or VirtADDR
 *
 * A wkbuff_t packet context includes 4 addresses into a databuffer, namely,
 *      wkb::CTRLSW::next       WKB SDU list, large AMSDU aggsf
 *      wkb::CTRLSW::link       WKB PDU list
 *      wkb::CTRLSW::data       WKB SDU data start address
 *      wkb::FRAGMEM::frag_data[]       WKB SDU data start address
 *
 * 1. HWSPC READ ACCESS: Must perform
 *      - a V2P on 64bit values that fall in the HWSPC_V2P Translation Window.
 *      - Reset the NBuff type code
 * 2. HWSPC WRITE ACCESS: Must perform
 *      - a P2V on a 64bit value that fall in the HWSPC_P2V Translation Window.
 *      - Encode NBuff type WKBUFF_PTR for WKB next and link pointers
 *
 * All MPM originating databuffers at HWSPC Mappable and SW driver interprets
 * these values as 64bit C pointers. On a 32bit ARMv7, the upper 32bits are not
 * referenced on pointer accesses.
 *
 * See also, the back reference wkb::EXTNLX::pkt_ref .
 *      pkt_ref is used as a va_p to the top of the databuffer (pNbuff).
 * See also, wkb::FRAGMEM::frag_key[]::db_sob_lo14 databuffer
 *
 * NOTE: pv64_t and pvmap_t are now defined in <linux/pvmap.h>
 */

/* See nbuff_types.h, NBuffPtrType_t::WKBUFF_PTR = 2b01 */
#define PV64_PKT_LO2_MASK_U32   ((uint32_t)(0x00000003))
#define PV64_WKB_LO2_ENCD_U32   ((uint32_t)(0x00000001))
#define PV64_RAW_LO2_ENCD_U32   ((uint32_t)(0x00000000))

/* Clear Mask is used in an AND op, to zero out the LO2 bits in a uint32 */
#define PV64_CLR_LO2_MASK_U32   (((uint32_t)(~0)) << 2)

/* PV64_STATS_ENAB : PV64 Statistics may be added to macros TODO */
//#define PV64_P_ASSERT_ENAB    /* PV64 Enable 64b alignment assert */

#if defined(PV64_P_ASSERT_ENAB)
/*  BUG_ON that the address of the pv64_t storage is 64b (8Byte) aligned */
#define PV64_P_ASSERT(_pv64_p)  BCM_ASSERT_A(IS_ALIGNED((uintptr_t)(_pv64_p), 8))
#else
#define PV64_P_ASSERT(_pv64_p)  do { /* no-op */ } while(0)
#endif /* ! PV64_P_ASSERT_ENAB */

/**
 *  da64_t, pa64_t, va64_t, and pv64_t are now defined in <linux/pvmap.h>
 */



/* On AArch32, zero extend a 32b uintptr_t value to a uint64_t */
#define PV64_U64(_uptr)     ((uint64_t)(_uptr))

/*
 *  Cast a Virtual Void 64b Pointer (pv64_t storage form)
 *    to a Virtual wkbuff_t raw C pointer, for lvalue or rvalue use
 *  On AArch64, upper 32b are don't care.
 */
#define PV64_WPTR(_pv64)    ((struct wkbuff *)((_pv64).wptr))


/* Accepts a pointer to a 64b-aligned PhysADDR, returns a uintptr VirtADDR */
#define PV64_PA2VA(_p64_p)  /* address of pv64_t form PhysADDR storage */ \
({  vuptr_t     __vuptr; \
     PV64_P_ASSERT(_p64_p); \
     __vuptr     = (uintptr_t) \
                   (phys_to_virt((phys_addr_t)(((pv64_t*)(_p64_p))->pu64))); \
     __vuptr;                /* VirtADDR UintPTR form */ \
})

/* Accepts a pointer to a 64b-aligned VirtADDR, returns a uint64 PhysADDR */
#define PV64_VA2PA(_v64_p)  /* address of a vuptr_t form VirtADDR storage */ \
({  pv64_t      __p64; \
     PV64_P_ASSERT(_v64_p); \
     __p64.pu64  = (uint64_t) \
                   (virt_to_phys((void *)(((pv64_t*)(_v64_p))->vvptr))); \
     __p64.pu64;             /* PhysADDR Uint64 form */ \
})


/* Helper routines to convert between a wkbuff_ptr form and a raw pointer */
#define PV64_SET_LO2(_pv64_p, /* uint32_t */ _pv64_set_lo2_mask_u32) \
({  \
     PV64_P_ASSERT(_pv64_p); \
     (_pv64_p)->a64.lo   = (((uint32_t)((_pv64_p)->a64.lo)) \
                            & PV64_CLR_LO2_MASK_U32) /* zero out lo2, first */ \
                        | (_pv64_set_lo2_mask_u32); /* use specified lo2 */ \
})

#define PV64_IS_WKB_LO2(_pv64_p) \
({  \
     PV64_P_ASSERT(_pv64_p); \
     ((((uint32_t)(_pv64_p)->a64.lo) & PV64_PKT_LO2_MASK_U32) == \
                  (PV64_WKB_LO2_ENCD_U32));          /* lo2 is WKB_LO2 */ \
})

#define PV64_IS_RAW_LO2(_pv64_p) \
({  \
     PV64_P_ASSERT(_pv64_p); \
     ((((uint32_t)(_pv64_p)->a64.lo) & PV64_PKT_LO2_MASK_U32) == \
                  (PV64_RAW_LO2_ENCD_U32));          /* lo2 is WKB_LO2 */ \
})


static inline void  /* a64.lo |= set_lo2_mask32 */
__pv64_set_lo2(pv64_t * pv64_p, const uint32_t pv64_set_lo2_mask_u32)
{
    PV64_SET_LO2(pv64_p, pv64_set_lo2_mask_u32);
}

static inline void  /* Convert a VA to PA */
__pv64_va2pa(pv64_t * va64_p, pv64_t * pa64_p)
{
    pa64_p->pu64    = PV64_VA2PA(va64_p);
}

static inline void  /* Convert a pv64_t PhysADDR to a pv64_t VirtADDR */
__pv64_pa2va(pv64_t * pa64_p, pv64_t * va64_p)
{
    PV64_P_ASSERT(va64_p);
    va64_p->u64     = (uint64_t)(PV64_PA2VA(pa64_p));
    /* On AArch32 va64.hi is a don't care, 0-extend into va64.hi */
}

static inline void  /* Convert dma_addr64_t PhysADDR to a VirtADDR */
__pv64_dma2va(db_dma_addr64_t * dma_addr64_p, pv64_t * va64_p)
{
    __pv64_pa2va((pv64_t*)dma_addr64_p, va64_p);
}


/**
 * ----------------------------------------------------------------------------
 *  pvmap_t ADT : HW Assist V2P on SPC::Rqst to_dev, P2V on SPC::Resp to_cpu
 *
 *  PVMAP defines a physical memory region, and its corresponding virtual
 *  memory mapped region.
 *  +   In the SW2HW direction,
 *      +   VirtADDR in the prescribed virtual address window are presented
 *          to Hardware without a virtual to physical conversion.
 *      +   Hardware is required to explicitly perform a PVMAP V2P translation
 *          before use.
 *  +   In the HW2SW direction,
 *      +   PhysADDR in the prescribed physical address window are presented
 *          to Software as VirtADDR.
 *      +   Hardware is required to explicitly perform a PVMAP P2V translation
 *          before delivery to Software.
 *
 *  + PVMAP Hardware Assist configuration is excluded in below APIs
 *
 *  Additionally, the WKBUFF_PTR lo2 bits may need to be cleared or set in the
 *  SW2HW and HW2SW direction, for Addresses that reference a wkbuff_t object
 *
 *  NOTE: pvmap_t and its helper functions are now defined in <linux/pvmap.h>
 * ----------------------------------------------------------------------------
 */

/* Check if a databuffer is in the PVMAP range */
static inline bool
wkb_db_is_hpm(void *db_addr)
{
    pv64_t pv64;

    pv64.uptr = (uintptr_t)db_addr;
    return __pvmap_in_v64_win(pvmap_gp, &pv64);
}

/**
 * WKB fragment databuffer memory pool identification
 *
 *  Defines the source Pool Manager : either MPM, BPM or Linux Pool
 *
 *  If a fragment databuffer is-not MPM then
 *          wkb::ctrlsw::frag_flags bit#frag_ix is set
 *
 * Only 2bits are reserved for db_pool in wkb_db_key_t so max number of pools supported is 4
 */
typedef enum wkb_db_pool
{
    WKB_DB_HPM      = 0,            /* HW - Pool Manager (MPM/FPM) - In PVMAP range */
    WKB_DB_XXX      = 1,            /* NOT USED */
    WKB_DB_LCL      = 2,            /* Local pool - Linux kmem cache */
    WKB_DB_SPM      = 3,            /* SW - Pool Manager (BPM/Feed/kmalloc) */
    WKB_DB_MAX                      /* MAX number of pools supported */
} wkb_db_pool_t;

/**
 * Ability to identify the start of a databuffer, for freeing.
 *
 * When a fragment is added to a wkbuff_t, the lower 2:13 bits  of a
 * databuffer's start address are saved in the
 * wkb::FRAGMEM::frag_key::db_sob_lo14
 *
 * Buffers are expected to be 4byte alinged so lowers 2bits will be always zero
 *
 */

#define WKB_DB_SOB_LO14_NBITS           14      /* Get Lower 14 bits of Buffer address */
#define WKB_DB_SOB_LO14_MASK            ((1 << WKB_DB_SOB_LO14_NBITS) - 1)
#define WKB_DB_SOB_LO14_FRAG_KEY_SHIFT  2       /* frag_key stores only 2:13 bits of lo14 */

/* Given a buffer address, returns "2:13" bits of address */
#define WKB_DB_ADDR_TO_KEY_SOB_LO14(db_addr)     \
    (((uint16_t)(uintptr_t)(db_addr) & WKB_DB_SOB_LO14_MASK) >> WKB_DB_SOB_LO14_FRAG_KEY_SHIFT)
/* Given a data pointer and frag_key::db_sob_lo14, return buffer start address */
#define WKB_GET_DB_ADDR_BY_KEY(data, key_db_lo)             \
    ((void *)((((uintptr_t)(data) - ((key_db_lo) << WKB_DB_SOB_LO14_FRAG_KEY_SHIFT)) & ~WKB_DB_SOB_LO14_MASK) \
     | ((key_db_lo) << WKB_DB_SOB_LO14_FRAG_KEY_SHIFT)))

/**
 * A frag_key 16bits describes attributes of a databuffer
 *  db_pool             2 bits      Data Buffer Pool Manager
 *  db_is_pa            1 bit       indicate if ptrs are in VA or PA format
 *  db_has_tlm          1 bit       indicate if buffer has telemetry
 *  db_sob_lo14         12 bits     databuffer start address 2:13 bits
 */
typedef union wkb_db_key
{
    uint16_t        key16;          /* key 16bit : databuffer attributes */
    struct {
        uint16_t        db_pool             : 2;    /* wkb_db_pool_t */
        uint16_t        db_is_pa            : 1;    /* VA or PA */
        uint16_t        db_has_tlm          : 1;    /* Telemetry Timestamp */
        uint16_t        db_sob_lo14         : 12;   /* 2:13 Lower bits of SOB */
    };
} wkb_db_key_t;                     /* WKB databuffer key16bits */

#define WKB_DB_KEY_FMT          " KEY<%x:%x:%x:%x>"
#define WKB_DB_KEY_VAL(key)     \
        (key).db_pool, (key).db_is_pa, (key).db_has_tlm, (key).db_sob_lo14

typedef uint32_t    wkb_db_id_t;    /* 32bit databuffer id (host_pktid) */

/**
 * wkbuff_t::flags 8bits describes attributes of a Packet (WKB)
 */

#define WKB_FLAGS_HWSPC         0x01    /* HWSPC "S" (Special) bit */
#define WKB_FLAGS_SE_SHIFT      1       /* Source Entity (wkb_se_t) */
#define WKB_FLAGS_SE_MASK       0x06    /* Source Entity (wkb_se_t) */
#define WKB_FLAGS_SPC           0x08    /* WKB is used as Single Packet Context */
#define WKB_FLAGS_TLM           0x10    /* Telemetry flag bit */
#define WKB_FLAGS_PKT_REF_SHIFT 5       /* Packet Reference (wkb_pkt_ref_t) */
#define WKB_FLAGS_PKT_REF_MASK  0x60    /* Packet Reference (wkb_pkt_ref_t) */
#define WKB_FLAGS_RSVD_MASK     0x80    /* Reserved Flags */

/**
 * WKB Source Entity
 *  Defines the source of Packet : either NP, WL or LX
 */
typedef enum wkb_se
{
    WKB_SE_RSVD         = 0,    /* Intently RSVD for PKT cloning */
    WKB_SE_NP           = 1,    /* Network Processor (XBOW/RUNNER) */
    WKB_SE_WL           = 2,    /* WLAN D11MAC */
    WKB_SE_LX           = 3,    /* Linux Network Stack */
} wkb_se_t;

#define WKB_SET_SE(wkb, _se)        \
    ((wkb)->flags = ((wkb)->flags & ~WKB_FLAGS_SE_MASK) | \
     (((_se) << WKB_FLAGS_SE_SHIFT) & WKB_FLAGS_SE_MASK))
#define WKB_GET_SE(wkb)             \
    (((wkb)->flags & WKB_FLAGS_SE_MASK) >> WKB_FLAGS_SE_SHIFT)

#define WKB_SET_SPC(wkb)            ((wkb)->flags |= WKB_FLAGS_SPC)
#define WKB_CLR_SPC(wkb)            ((wkb)->flags &= ~WKB_FLAGS_SPC)
#define WKB_IS_SPC(wkb)             ((wkb)->flags & WKB_FLAGS_SPC)


/**
 * WKB Packet Reference
 *  Defines the properties of wkbuff_t:pkt_ref for a packet
 */
typedef enum wkb_pkt_ref
{
    WKB_PKT_REF_INV  = 0,          /* INVALID packet reference */
    WKB_PKT_REF_LNX  = 1,          /* wkbuff_t:pkt_ref = pNBuff (SKB|FKB) */
    WKB_PKT_REF_BRK  = 2,          /* wkbuff_t:pkt_ref = bcm_recycle_key_t */
    WKB_PKT_REF_MAX  = 3,          /* MAX number of packet references supported */
} wkb_pkt_ref_t;

#define WKB_SET_PKT_REF(wkb, _pkt_ref)        \
    ((wkb)->flags = ((wkb)->flags & ~WKB_FLAGS_PKT_REF_MASK) | \
     (((_pkt_ref) << WKB_FLAGS_PKT_REF_SHIFT) & WKB_FLAGS_PKT_REF_MASK))
#define WKB_GET_PKT_REF(wkb)             \
    (((wkb)->flags & WKB_FLAGS_PKT_REF_MASK) >> WKB_FLAGS_PKT_REF_SHIFT)

 /* WKB can carry only one pNBuff (pkt_ref) and the corresponding data
  * buffer will be filled at frag_idx "1"
  */
 #define WKB_LNX_FRAG_IDX        1
 
 /**
 * ----------------------------------------------------------------------------
 *  WKB: Wireless Kernel Buffers placed at start of a Data Buffer
 * ----------------------------------------------------------------------------
 */
typedef struct wkbuff
{
    struct {                        /* CONTROL SECTION BGN - 48 Bytes*/
        union {                     /* CTRLSW SUBSECTION BGN - 32 Bytes */
            uint8_t         ctrlsw_u8[WKB_CTRLSW_BYTES];
            struct {
                pv64_t          next;       /* >FRAGCNT_MAX MSDU list */
                pv64_t          link;       /* MPDU list */
                pv64_t          data;       /* Start of data */

                uint8_t         subunit : 5;       /* WLAN interface index */
                uint8_t         prio    : 3;       /* Packet priority */
                uint8_t         flags;      /* Packet flags */
                uint16_t        len;        /* Packet length */

                                            /* Fragment control word */
                uint8_t         frag_flags; /* has non-MPM fragments */
                uint8_t         frag_num;   /* No of frags in frags_array */
                uint16_t        frag_totlen; /* Total length of fragments */
            };                      /* ctrlsw_u8 */
        };                          /* CTRLSW SUBSECTION END */

        union {                     /* CTRLHW SUBSECTION BGN - 16 Bytes */
            uint8_t         ctrlhw_u8[WKB_CTRLHW_BYTES];
            uint32_t        hw_misc[4];     /* HWSPC misc data: hwspc_defs.h: hwspc_wkb_ctrlhw */
        };                          /* CTRLHW SUBSECTION END */

    };                              /* CONTROL SECTION END */

    union {                         /* FRAGMEM SECTION BGN - 96 Bytes */
        /* FRAGITM 12 Bytes = frag_len 2B + frag_data 8B + frag_key 2B */
        uint8_t         fragmem_u8[WKB_FRAGMEM_BYTES];
        struct {
            uint16_t        frag_len[WKB_FRAGCNT_MAX];
            pv64_t          frag_data[WKB_FRAGCNT_MAX];
            wkb_db_key_t    frag_key[WKB_FRAGCNT_MAX];
        };
    };                              /* FRAGMENT SECTION END */

    union {                         /* EXTNSW SECTION BGN - 64 Bytes */
        uint8_t         extnsw_u8[WKB_EXTNSW_BYTES];
        struct {
            /* Extension WLAN UpperMAC  : */
            uint8_t         extnwl_u8[WKB_EXTNWL_BYTES];  /* cb[] */
            /* Extension USR            : */
            uint8_t         extnxx_u8[WKB_EXTNXX_BYTES];
        };                      /* extnsw_u8 */
    };                              /* EXTNSW SECTION END */

    union {                         /* FRAGIDS SECTION BGN - 32 Bytes */
        uint8_t         fragids_u8[WKB_FRAGIDS_BYTES];
        wkb_db_id_t     frag_db_id[WKB_FRAGCNT_MAX];
#if defined(CONFIG_BCM_SUPPORT_BUFFER_CONTEXT)
        bcm_recycle_key_t frag_recycle_key[WKB_FRAGCNT_MAX];
#endif /* CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */
    };                              /* FRAGIDS SECTION END */

    union {                         /* EXTNLX SECTION BGN - 16 Bytes */
        /* Extension LINUX          : */
        uint8_t     extnlx_u8[WKB_EXTNLX_BYTES];
        struct {
            union {
                pv64_t          pkt_ref;
                void          * pNBuff;     /* Back va_p to pNBuff_t */
#if !defined(CONFIG_BCM_SUPPORT_BUFFER_CONTEXT)
                bcm_recycle_key_t recycle_key; /* Single recycle_key for SPC */
#endif /* ! CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */
            };

            /* Recycle context is not VALID in FKB as the variable is re-purposed
             * So, no variable is reserved in WKB
             */
            uint32_t        pkt_mgr; /* Pool Manager Recycling */
            wlFlowInf_t     wl;      /* SW WLAN flow info */
        };                      /* extnlx_u8 */
    };                              /* EXTNLX SECTION END */

} wkbuff_t;     /* 256 Bytes */

/* Total size of the wkbuff should not exceed WKB_DB_CTXT_BYTES */
static_assert (sizeof(wkbuff_t) == WKB_CTXT_BYTES);
static_assert (sizeof(wkbuff_t) <= WKB_DB_CTXT_BYTES);
static_assert ((WKB_CTXT_BYTES + WKB_DB_CTXT_PAD_BYTES) == WKB_DB_CTXT_BYTES);

#define WKB_IFIDX_MAX       31      /* submit:5b; 32 interfaces */

/*
 *------------------------------------------------------------------------------
 * WKB Functional Interfaces
 *------------------------------------------------------------------------------
 */

extern int          wkb_sys_init(void);
extern void         wkb_sys_exit(void);

/* Initialize the WKB context for a data buffer */
extern wkbuff_t *   wkb_init(void * pStart, uint8_t * data, uint16_t len, uint8_t prio,
        wkb_db_pool_t db_pool, wkb_se_t wkb_se, bool need_reset);

/* Allocates a BPM buffer and prepares WKB */
extern wkbuff_t *   wkb_alloc(uint16_t len, wkb_se_t wkb_se);

/* Free a WKB and fragment data buffers to its respective preallocated pool. */
extern void         wkb_free(wkbuff_t * wkb);

/* Returns Data buffer Start address in which given WKB is embedded */
extern void *       wkb_db_addr(wkbuff_t * wkb);

/* Returns the summation of all WKB SDUs (PDU) fragnums linked using next */
extern uint16_t     wkb_ldr_fragnum(wkbuff_t * wkb);

/* Returns the summation of all WKB SDUs (PDU) length linked using next */
extern uint16_t     wkb_ldr_totlen(wkbuff_t * wkb);

/* Move the data buffers for WKBs with pNBuff (pkt_ref) linked */
extern bool         wkb_realloc_headroom(wkbuff_t * wkb, int headroom);

/* Create a copy of both wkbuff and its data buffer */
extern wkbuff_t *   wkb_copy(wkbuff_t * wkb);


/** WKB Control SW section */

/**
 * Function     : wkb_next
 * Description  : Fetch the next packet
 */
static inline pNBuff_t
wkb_next(wkbuff_t * wkb)
{
    return (pNBuff_t)(wkb->next.vptr);
}

/**
 * Function     : wkb_set_next
 * Description  : Set next pointer of packet
 */
static inline void
wkb_set_next(wkbuff_t * wkb, pNBuff_t next)
{
    WKB_ASSERT((next == NULL) || IS_WKBUFF_PTR(next));
    wkb->next.vptr = next;
}

/**
 * Function     : wkb_link
 * Description  : Fetch the link pointer of packet
 */
static inline pNBuff_t
wkb_link(wkbuff_t * wkb)
{
    return (pNBuff_t)(wkb->link.vptr);
}

/**
 * Function     : wkb_set_link
 * Description  : Set link pointer of packet
 */
static inline void
wkb_set_link(wkbuff_t * wkb, pNBuff_t link)
{
    /* NOTE: WLAN modules might link packets with different nbuff type
     * Eg. DHD will link WKB (from PKTFWD) and SKB (from Network Stack)
     * So link can be non-WKB packet
     */
    wkb->link.vptr = link;
}

/**
 * Function     : wkb_head
 * Description  : Fetch the head pointer of packet
 */
extern void * wkb_head(wkbuff_t * wkb);

/**
 * Function     : wkb_end
 * Description  : Fetch the end of databuffer
 *
 * NOTE:
 * - Shareinfo region is not included for tailroom
 * - Offsets are valid only for fixed size buffers from BPM SW pool
 */
static inline void *
wkb_end(wkbuff_t * wkb)
{
    return (void *)BCM_PWKBUFF_TO_PSHINFO(wkb);
}

/**
 * Function     : wkb_data
 * Description  : Fetch the data pointer of packet
 */
static inline uint8_t *
wkb_data(wkbuff_t * wkb)
{
    return (uint8_t *)wkb->data.vptr;
}

/**
 * Function     : wkb_set_data
 * Description  : Set data pointer of packet
 */
static inline void
wkb_set_data(wkbuff_t * wkb, uint8_t * data)
{
    wkb->data.vptr = (void *)data;
}

/**
 * Function     : wkb_len
 * Description  : Return the length of a WKB
 */
static inline uint16_t
wkb_len(wkbuff_t * wkb)
{
    return wkb->len;
}

/**
 * Function     : wkb_set_len
 * Description  : Sets the length of a WKB
 */
static inline void
wkb_set_len(wkbuff_t * wkb, uint16_t len)
{
    WKB_ASSERT((len <= (WKB_DB_HDRM_BYTES + WKB_DB_PYLD_BYTES)) ||
        (len <= (WKB_DB_HDRM_BYTES + WKB_DB_LCL_PYLD_BYTES)));

    wkb->len = len;
}

/**
 * Function     : wkb_headroom
 * Description  : Return the number of bytes of free space at the head of wkb
 */
static inline uint16_t
wkb_headroom(wkbuff_t * wkb)
{
    return (uint16_t)((uintptr_t)wkb_data(wkb) - (uintptr_t)wkb_head(wkb));
}

/**
 * Function     : wkb_tailroom
 * Description  : Return the number of bytes of free space at the tail of wkb
 *
 * Note: Doesn't work for variable sized MPM buffer
 */
static inline uint16_t
wkb_tailroom(wkbuff_t * wkb)
{
    uint8_t * tail = wkb_data(wkb) + wkb_len(wkb);
    return (uint16_t)((uintptr_t)wkb_end(wkb) - (uintptr_t)tail);
}

/**
 * Function     : wkb_has_lnx_db
 * Description  : Returns TRUE if WKB has a Linux buffer (SKB|FKB) attached to it
 */
static inline bool
wkb_has_lnx_db(wkbuff_t * wkb)
{

    if (WKB_GET_PKT_REF(wkb) == WKB_PKT_REF_LNX) {

        /* LNX buffer will be carried at frag_idx "1" */
        WKB_ASSERT(wkb->frag_num == (WKB_LNX_FRAG_IDX + 1));
        return true;
    }

    return false;
}

/**
 * Function     : wkb_push
 * Description  : Prepare space for data at head of the packet buffer.
 */
static inline uint8_t *
wkb_push(wkbuff_t * wkb, uint16_t bytes)
{
    WKB_ASSERT(wkb_has_lnx_db(wkb) ||
        (wkb_headroom(wkb) >= bytes));

    wkb_set_len(wkb, wkb_len(wkb) + bytes);
    wkb_set_data(wkb, wkb_data(wkb) - bytes);
    return wkb_data(wkb);
}

/**
 * Function     : wkb_pull
 * Description  : Delete data from the head of packet buffer.
 */
static inline uint8_t *
wkb_pull(wkbuff_t * wkb, uint16_t bytes)
{
    WKB_ASSERT(wkb_len(wkb) >= bytes);

    wkb_set_len(wkb, wkb_len(wkb) - bytes);
    wkb_set_data(wkb, wkb_data(wkb) + bytes);
    return wkb_data(wkb);
}

/**
 * Function     : wkb_put
 * Description  : Extends the used data area of the buffer.
 * If this would exceed the total buffer size the kernel will panic.
 * A pointer to the first byte of the extra data is returned.
 */
static inline uint8_t *
wkb_put(wkbuff_t * wkb, uint16_t bytes)
{
    uint8_t * tail;
    uint8_t * end;

    tail    = wkb_data(wkb) + wkb->len;
    end     = wkb_end(wkb);

    if ((tail + bytes) > end) {
        WKB_ERROR(" Requested bytes %d is out range; "
            "wkb " WKB_ADDR_FMT " tail " WKB_ADDR_FMT " end " WKB_ADDR_FMT"\n",
            bytes, WKB_ADDR_VAL(wkb), WKB_ADDR_VAL(tail), WKB_ADDR_VAL(wkb));
        WKB_BUG(0);
        return tail;
    }

    wkb_set_len(wkb, wkb_len(wkb) + bytes);
    return tail;
}

/**
 * Function     : wkb_prio
 * Description  : Return the priority of packet
 */
static inline uint8_t
wkb_prio(wkbuff_t * wkb)
{
    return wkb->prio;
}

/**
 * Function     : wkb_set_prio
 * Description  : Sets the priority of packet
 */
static inline void
wkb_set_prio(wkbuff_t * wkb, uint8_t prio)
{
    wkb->prio = prio;
#if !defined(BCM_WKB_LITE)
    wkb->wl.ucast.nic.wl_prio = prio;
#endif /* BCM_WKB_LITE */
}

/**
 * Function     : wkb_ifidx
 * Description  : Return the interface index (subunit) of the packet
 */
static inline uint8_t
wkb_ifidx(wkbuff_t * wkb)
{
    return wkb->subunit;
}

/**
 * Function     : wkb_set_ifidx
 * Description  : Sets the interface index (subunit) for packet
 */
static inline void
wkb_set_ifidx(wkbuff_t * wkb, uint8_t ifidx)
{
    WKB_ASSERT(ifidx <= WKB_IFIDX_MAX);
    wkb->subunit = ifidx;
}

/**
 * Function     : wkb_frag_num
 * Description  : Returns the no of fragments filled
 */
static inline uint8_t
wkb_frag_num(wkbuff_t * wkb)
{
    return wkb->frag_num;
}

/**
 * -----------------------------------------------------------------------------
 * Section : WKB FRAGMEM
 * -----------------------------------------------------------------------------
 */

/* Fills the fragment at index wkb::frag_num in a WKB */
extern int      wkb_frag_fill_item(wkbuff_t * wkb, void * pStart, uint8_t * data,
    uint16_t len, wkb_db_pool_t db_pool, bool align);

/* Fills the fragment at a given frag index */
extern int      wkb_frag_idx_fill_item(wkbuff_t * wkb, void * pStart,
    uint8_t * data, uint16_t frag_idx, uint16_t len, wkb_db_pool_t db_pool);

/* Given a WKB frag index, returns frag data buffer address */
extern void *   wkb_frag_db_addr(wkbuff_t * wkb, uint16_t frag_idx);

/* Iterate through wkb frags and prepare sdu (wkb::next based) list */
extern int      wkb_frags_release(wkbuff_t * wkb);

/* Given a WKB frag index, returns recycle_key */
extern bcm_recycle_key_t wkb_frag_recycle_key(wkbuff_t * wkb, uint16_t frag_idx);

/* Sets the recycle_key for a given WKB frag index */
extern void     wkb_set_frag_recycle_key(wkbuff_t * wkb, uint16_t frag_idx,
    bcm_recycle_key_t recycle_key);

/**
 * Function     : wkb_frag_len
 * Description  : Return the length of a WKB fragment
 */
static inline uint16_t
wkb_frag_len(wkbuff_t * wkb, uint16_t frag_idx)
{
    WKB_ASSERT(frag_idx < WKB_FRAGCNT_MAX);
    return wkb->frag_len[frag_idx];
}

/**
 * Function     : wkb_set_frag_len
 * Description  : Sets the length of a WKB fragment
 */
static inline void
wkb_set_frag_len(wkbuff_t * wkb, uint16_t frag_idx, uint16_t frag_len)
{
    WKB_ASSERT(frag_idx < WKB_FRAGCNT_MAX);
    wkb->frag_totlen        -= wkb_frag_len(wkb, frag_idx);
    wkb->frag_totlen        += frag_len;
    wkb->frag_len[frag_idx] = frag_len;
}

/**
 * Function     : wkb_frag_data
 * Description  : Return the frag data pointer of a WKB fragment
 */
static inline uint8_t *
wkb_frag_data(wkbuff_t * wkb, uint16_t frag_idx)
{
    WKB_ASSERT(frag_idx < WKB_FRAGCNT_MAX);
    return (uint8_t *)wkb->frag_data[frag_idx].vptr;
}

/**
 * Function     : wkb_set_frag_data
 * Description  : Set data pointer of WKB fragment
 */
static inline void
wkb_set_frag_data(wkbuff_t * wkb, uint16_t frag_idx, uint8_t * data)
{
    WKB_ASSERT(frag_idx < WKB_FRAGCNT_MAX);
    wkb->frag_data[frag_idx].vptr = (void *)data;
}

/**
 * Function     : wkb_frag_head
 * Description  : Fetch the head pointer of WKB fragment
 */
static inline void *
wkb_frag_head(wkbuff_t * wkb, uint16_t frag_idx)
{
    WKB_ASSERT(!wkb_has_lnx_db(wkb));
    return (char *)wkb_frag_db_addr(wkb, frag_idx) + WKB_DB_HDRM_OFFSET;
}

/**
 * Function     : wkb_frag_headroom
 * Description  : Return the number of bytes of free space at the frag head
 */
static inline uint16_t
wkb_frag_headroom(wkbuff_t * wkb, uint16_t frag_idx)
{
    WKB_ASSERT(!wkb_has_lnx_db(wkb));
    return (uint16_t)((uintptr_t)wkb_frag_data(wkb, frag_idx) -
            (uintptr_t)wkb_frag_head(wkb, frag_idx));
}


/**
 * Function     : wkb_frag_push
 * Description  : Prepare space for data at head of the fragment buffer.
 */
static inline uint8_t *
wkb_frag_push(wkbuff_t * wkb, uint16_t frag_idx, uint16_t bytes)
{
    wkb_set_frag_len(wkb, frag_idx, wkb_frag_len(wkb, frag_idx) + bytes);
    wkb_set_frag_data(wkb, frag_idx, wkb_frag_data(wkb, frag_idx) - bytes);
    return wkb_frag_data(wkb, frag_idx);
}

/**
 * Function     : wkb_frag_pull
 * Description  : Delete data from the head of fragment buffer.
 */
static inline uint8_t *
wkb_frag_pull(wkbuff_t * wkb, uint16_t frag_idx, uint16_t bytes)
{
    wkb_set_frag_len(wkb, frag_idx, wkb_frag_len(wkb, frag_idx) - bytes);
    wkb_set_frag_data(wkb, frag_idx, wkb_frag_data(wkb, frag_idx) + bytes);
    return wkb_frag_data(wkb, frag_idx);
}

/**
 * Function     : wkb_frag_db_pool
 * Description  : Return the data buffer pool of a WKB fragment
 */
static inline wkb_db_pool_t
wkb_frag_db_pool(wkbuff_t * wkb, uint16_t frag_idx)
{
    WKB_ASSERT(frag_idx < WKB_FRAGCNT_MAX);
    return wkb->frag_key[frag_idx].db_pool;
}

/**
 * Function     : wkb_set_frag_db_pool
 * Description  : Set the data buffer pool for a WKB fragment
 */
static inline wkb_db_pool_t
wkb_set_frag_db_pool(wkbuff_t * wkb, uint16_t frag_idx, uint8_t db_pool)
{
    WKB_ASSERT(frag_idx < WKB_FRAGCNT_MAX);
    return wkb->frag_key[frag_idx].db_pool = db_pool;
}

/**
 * Function     : wkb_frag_db_id
 * Description  : Return the data buffer ID (HOST PKTID) of a WKB fragment
 */
static inline wkb_db_id_t
wkb_frag_db_id(wkbuff_t * wkb, uint16_t frag_idx)
{
    WKB_ASSERT(frag_idx < WKB_FRAGCNT_MAX);
    return wkb->frag_db_id[frag_idx];
}

/**
 * Function     : wkb_set_frag_db_id
 * Description  : Set data buffer ID (HOST PKTID) for a WKB fragment
 */
static inline void
wkb_set_frag_db_id(wkbuff_t * wkb, uint16_t frag_idx, wkb_db_id_t db_id)
{
    WKB_ASSERT(frag_idx < WKB_FRAGCNT_MAX);
    wkb->frag_db_id[frag_idx] = db_id;
}

/**
 * Function     : wkb_frag_key
 * Description  : Return the key of a WKB fragment
 */
static inline wkb_db_key_t
wkb_frag_key(wkbuff_t * wkb, uint16_t frag_idx)
{
    WKB_ASSERT(frag_idx < WKB_FRAGCNT_MAX);
    return wkb->frag_key[frag_idx];
}

/**
 * -----------------------------------------------------------------------------
 * Section : WKB TELEMETRY
 * -----------------------------------------------------------------------------
 */
static inline bool
wkb_has_telemetry(wkbuff_t *wkb)
{
    return wkb->flags & WKB_FLAGS_TLM;
}

static inline void
wkb_set_telemetry(wkbuff_t *wkb)
{
    wkb->flags |= WKB_FLAGS_TLM;
}

static inline void
wkb_clr_telemetry(wkbuff_t *wkb)
{
    wkb->flags &= ~WKB_FLAGS_TLM;
}

static inline bool
wkb_frag_has_telemetry(wkbuff_t *wkb, uint8_t frag_idx)
{
    return wkb->frag_key[frag_idx].db_has_tlm;
}

static inline void
wkb_frag_set_telemetry(wkbuff_t *wkb, uint8_t frag_idx)
{
    wkb_set_telemetry(wkb);
    wkb->frag_key[frag_idx].db_has_tlm = 1;
}

static inline void
wkb_frag_clr_telemetry(wkbuff_t *wkb, uint8_t frag_idx)
{
    wkb->frag_key[frag_idx].db_has_tlm = 0;

}

/**
 * -----------------------------------------------------------------------------
 * Section : WKB Extension SW
 * -----------------------------------------------------------------------------
 */

/**
 * Function     : wkb_get_extnsw
 * Description  : Return WKB's extension SW
 */
static inline uint8_t *
wkb_get_extnsw(wkbuff_t * wkb)
{
    return wkb->extnsw_u8;
}

/**
 * Function     : wkb_clr_extnsw
 * Description  : Zero out the WKB's extension SW
 */
static inline void
wkb_clr_extnsw(wkbuff_t * wkb)
{
    memset(wkb->extnsw_u8, 0, WKB_EXTNSW_BYTES);
}

/**
 * Function     : wkb_get_extnwl
 * Description  : Return WKB's EXTNWL(extension WLAN)
 */
static inline void *
wkb_get_extnwl(wkbuff_t * wkb)
{
    return (void *)wkb->extnwl_u8;
}

/**
 * Function     : wkb_clr_extnwl
 * Description  : Zero out the WKB's EXTNWL (extension WLAN)
 */
static inline void
wkb_clr_extnwl(wkbuff_t * wkb)
{
    memset(wkb->extnwl_u8, 0, WKB_EXTNWL_BYTES);
}


/**
 * -----------------------------------------------------------------------------
 * Section : WKB Extension SW
 * -----------------------------------------------------------------------------
 */

/* Release the pNBuff linked to WKB */
extern void *   wkb_release_lnx_db(wkbuff_t * wkb);

/**
 * Function     : wkb_get_extnlx
 * Description  : Return WKB's EXTNLX(extension LINUX)
 */
static inline void *
wkb_get_extnlx(wkbuff_t * wkb)
{
    return (void *)wkb->extnlx_u8;
}

/**
 * Function     : wkb_clr_extnlx
 * Description  : Zero out the WKB's EXTNLX (extension LINUX)
 */
static inline void
wkb_clr_extnlx(wkbuff_t * wkb)
{
    memset(wkb->extnlx_u8, 0, WKB_EXTNLX_BYTES);
}

/**
 * Function     : wkb_lnx_pnbuff
 * Description  : Return the packet reference (back pointer to pNBuff_t)
 */
static inline void *
wkb_lnx_pnbuff(wkbuff_t * wkb)
{
    return wkb->pNBuff;
}

/**
 * Function     : wkb_set_lnx_pnbuff
 * Description  : Sets the pNBuff linked to WKB
 */
static inline void
wkb_set_lnx_pnbuff(wkbuff_t * wkb, void * pNBuff)
{
    if (pNBuff != NULL) {
        /* Only WKB from LCL pool can carry a pNBuff */
        WKB_ASSERT(wkb_frag_db_pool(wkb, 0) == WKB_DB_LCL);
        WKB_ASSERT(wkb->frag_num == (WKB_LNX_FRAG_IDX + 1));

        /* Mark that pkt_ref is carrying a pNBuff */
        WKB_SET_PKT_REF(wkb, WKB_PKT_REF_LNX);
    } else {
        WKB_SET_PKT_REF(wkb, WKB_PKT_REF_INV);
    }

    wkb->pNBuff = pNBuff;
}

/* PVMAP packet list translation functions */
extern void wkb_pktlist_pvmap_to_dev(pvmap_t * pvmap_p, wkbuff_t * wkb,
    uint32_t pcie_dma_h32);

extern void wkb_pktlist_pvmap_to_cpu(pvmap_t * pvmap_p, wkbuff_t * wkb,
    uint32_t pcie_dma_h32);


#if (CC_WKB_DEBUG >= 1)
/**
 * -----------------------------------------------------------------------------
 * Section : WKB Debug Helpers
 * -----------------------------------------------------------------------------
 */

/* Dumps WKB attributes and data content of every fragment */
extern void     wkb_dump(wkbuff_t * wkb, const char *func,
    int line, int dump_level);

#define WKB_DUMP(wkb, dump_level)           \
    wkb_dump(wkb, __func__, __LINE__, dump_level)

/* Pretty hex print a contiguous buffer */
extern void     wkb_prhex(const char *msg, const unsigned char *buf,
    uint16_t nbytes);
#endif /* CC_WKB_DEBUG */

#else /* ! CONFIG_BCM_WKB */


/* Dummy definition to support WKB nbuff type compilation when CONFIG_BCM_WKB
 * is not enabled
 */
typedef struct wkbuff {
    /** NOTHING TO DEFINE */
    void * dummy;
} wkbuff_t;

#endif /* ! CONFIG_BCM_WKB */
#endif  /* defined(__NBUFF_H_INCLUDED__) */
