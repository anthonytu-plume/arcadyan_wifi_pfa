/*
 * ----------------------------------------------------------------------------
 *
 *  SOUP (System of User Ports & Planes) Service Interface.
 *
 *  SOUP serves as an extension to the HWSPC Device Driver, permitting :
 *  - multiple user planes to co-exist
 *  - each user plane with its own full set of User Ports
 *  and assisting with several SW tasks involved in the support of a HW Core.
 *
 *  User Planes: SYSTEM, MODEL, AUDIT, TEST, UMAC are supported in SOUP.
 *
 *  When MODEL User Plane is built, the following two virtual IPCs exist
 *      - memory resident (virtual) registers. C pointer access in MODEL
 *      - memory resident (virtual) SPC Messaging IPCs (SPC[in,out][rqst,resp])
 *
 *  When a HW block is modelled, SPC Request Messages are transferred to the
 *  SW behavioral model of the HW block, using the virtual messaging rings. All
 *  Physical Addresses in the virtual registers are encoded a C pointers
 *  Virtual Addresses.
 *
 *  Design abides by RTE's Service Paradigm.
 *       - hwspc_dev_t context service
 *       - hwspc_spc_request intercepted to schedule virtual model worklet
 *
 *       - Abstract Data Type (ADT): APIs specified as static _soup_foobar().
 *         Call flow uses soup_foobar() which is defined to the default ADT's
 *         _soup_foobar(). Experimental APIs may be plugged into soup by
 *         redefining soup_foobar() to say fg_soup_foobar() or sg_soup_foobar()
 *
 *  Implementation:
 *       - namespace: prefix 'HWSPC_' is dropped, __soup_xyz() INLINE static
 *
 *       - katas    : SOUP_FOOBAR_BUILD ? SOUP_FOOBAR(expr) : SOUP_NOOP
 *                    fg_soup_foobar() or sg_soup_foobar().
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
 *  $Id: $
 *
 *  vim: set ts=4 noet sw=4 tw=80:
 *  -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * ----------------------------------------------------------------------------
 */

#include <hwspc_soup.h>

#if defined(HWSPC_SOUP_BUILD)

#if !defined(SOUP_SYSTEM_BUILD) || !defined(SOUP_UMAC_BUILD)
#error "SOUP requires SYSTEM User Plane in which HW Device Driver resides and UMAC user plane"
#endif /* !SOUP_SYSTEM_BUILD || !SOUP_UMAC_BUILD */

/* Verify that the HWSPC and SOUP block-all-mask constants stay in sync.
 * Both are derived from the same BGN/END values; if a new block is added
 * to one side without updating the other, this will catch it at compile time.
 */
STATIC_ASSERT(HWSPC_BLOCK_ID_ALL_MASK == SOUP_PORTID_BLOCK_ALL_MASK);

/*
 * Developer may build experimental soup implementations, by overriding any
 * default _soup_api(). For instance a SOUP_IMPL_FG or SOUP_IMPL_SG may be
 * developed as an early integration of an FG feature or SG feature.
 *
 * #ifdef SOUP_IMPL_FG
 * #define soup_vregs_sync(_dev, _portid, _sync_v2r)
 *                              _fg_soup_vregs_sync(_dev, _portid, _sync_v2r)
 * #define soup_spc_init(_dev)  _fg_soup_spc_init(_dev)
 * #define soup_open(_dev)      _fg_soup_open(_dev)
 * else
 * #define soup_vregs_sync(_dev, _portid, _sync_v2r)
 *                              _soup_vregs_sync(_dev, _portid, _sync_v2r)
 * #define soup_spc_init(_dev)  _soup_spc_init(_dev)
 * #define soup_open(_dev)      _soup_open(_dev)
 * #endif
 */

// SOUP Framework API: Virtual Registers ADT
#if defined(SOUP_VREGS_BUILD)
#define soup_vregs_reset(_dev)          _soup_vregs_reset(_dev)
#define soup_vregs_open(_dev)           _soup_vregs_open(_dev)
#define soup_vregs_up(_dev)             _soup_vregs_up(_dev)
#define soup_vregs_down(_dev)           _soup_vregs_down(_dev)
#define soup_vregs_sync(_dev, _portid, _sync_v2r) \
	        _soup_vregs_sync((_dev), (_portid), (_sync_v2r))
#define soup_vregs_init(_dev)           _soup_vregs_init(_dev)
#define soup_vregs_fini(_dev)           _soup_vregs_fini(_dev)
static void _soup_vregs_reset(hwspc_dev_t * dev);
static void _soup_vregs_open(hwspc_dev_t * dev);
static void _soup_vregs_up(hwspc_dev_t * dev);
static void _soup_vregs_down(hwspc_dev_t * dev);
static void _soup_vregs_sync(hwspc_dev_t * dev,
                             soup_portid_t portid, bool sync_v2r);
static soup_rc_t _soup_vregs_init(hwspc_dev_t * dev);
static void _soup_vregs_fini(hwspc_dev_t * dev);

// SOUP Framework API: Virtual AXI memory ADT
#define soup_axi_mem_init(_dev)          _soup_axi_mem_init(_dev)
#define soup_axi_mem_fini(_dev)          _soup_axi_mem_fini(_dev)
static soup_rc_t _soup_axi_mem_init(hwspc_dev_t * dev);
static void _soup_axi_mem_fini(hwspc_dev_t * dev);
#else  /* ! SOUP_VREGS_BUILD */
#define soup_vregs_reset(_dev)          SOUP_NOOP
#define soup_vregs_open(_dev)           SOUP_NOOP
#define soup_vregs_up(_dev)             SOUP_NOOP
#define soup_vregs_sync(_dev, _portid, _dir) SOUP_NOOP
#define soup_vregs_init(_dev)           SOUP_NOOP
#define soup_vregs_fini(_dev)           SOUP_NOOP
#define soup_axi_mem_init(_dev)          SOUP_NOOP
#define soup_axi_mem_fini(_dev)          SOUP_NOOP
#endif /* ! SOUP_VREGS_BUILD */

#define SOUP_VREGS_SYNC_V2R             (TRUE)
#define SOUP_VREGS_SYNC_R2V             (FALSE)

#if defined(SOUP_JOB_BUILD)
static void __soup_job_reset(hwspc_dev_t * dev);
#else  /* ! SOUP_JOB_BUILD */
#define __soup_job_reset(_dev)          SOUP_NOOP
#endif /* ! SOUP_JOB_BUILD */

// SOUP Framework API: {spc_in spc_out} of {worklet vipc_rqst vipc_resp}
#if defined(SOUP_SPC_BUILD)
#define soup_spc_job_post(_dev, _spc)   _soup_spc_job_post(_dev, _spc)
#define soup_spc_job_proc(_dev, _spc)   _soup_spc_job_proc(_dev, _spc)
#define soup_spc_bind(_dev)             _soup_spc_bind(_dev)
#define soup_spc_init(_dev)             _soup_spc_init(_dev)
#define soup_spc_fini(_dev)             _soup_spc_fini(_dev)
static void _soup_spc_job_post(hwspc_dev_t * dev, soup_spc_t * spc);
static bool _soup_spc_job_proc(hwspc_dev_t * dev, soup_spc_t * spc);
static int  _soup_spc_bind(hwspc_dev_t * dev);
static soup_rc_t _soup_spc_init(hwspc_dev_t * dev);
static void _soup_spc_fini(hwspc_dev_t * dev);
#else  /* ! SOUP_SPC_BUILD */
#define soup_spc_job_post(_dev, _spc)   SOUP_NOOP
#define soup_spc_job_proc(_dev, _spc)   SOUP_NOOP
#define soup_spc_bind(_dev)             SOUP_NOOP
#define soup_spc_init(_dev)             SOUP_NOOP
#define soup_spc_fini(_dev)             SOUP_NOOP
#endif /* ! SOUP_SPC_BUILD */

//  SOUP Module Integration with HWSPC_Device Driver
#define soup_ports_init(_dev, _op)  _soup_ports_init((_dev), (_op))
static int  _soup_ports_init(hwspc_dev_t * dev, bool is_ops_noop);

#define soup_bind(_dev)                 _soup_bind(_dev)
#define soup_open(_dev)                 _soup_open(_dev)
#define soup_init(_dev)                 _soup_init(_dev)
#define soup_fini(_dev)                 _soup_fini(_dev)
static int  _soup_bind(hwspc_dev_t * dev);
static int  _soup_open(hwspc_dev_t * dev);
static int  _soup_init(hwspc_dev_t * dev);
static void _soup_fini(hwspc_dev_t * dev);

#if defined(SOUP_VREGS_BUILD)
/*
 * ----------------------------------------------------------------------------
 *  Section SOUP Framework ADT: Subsection Virtual Registers ADT
 * ----------------------------------------------------------------------------
 */

//  Sync HWSPC::regs to SOUP::vregs
#define __SOUP_VREGS_REFRESH(_dev, _blkstr, _vregs, _struct, _reg_name) \
	(_vregs)->_struct._reg_name  = \
		     HWSPC_RD_REG_NAME(_dev, _blkstr, (_dev)->regs, _struct, _reg_name)

//  Sync SOUP::vregs to HWSPC::regs
#define __SOUP_VREGS_FLUSH(_dev, _blkstr, _vregs, _struct, _reg_name) \
	HWSPC_WR_REG_NAME(_dev, _blkstr, (_dev)->regs, _struct, _reg_name, \
		     (_vregs)->_struct._reg_name)

//  __SOUP_RX_VREGS_RESET Helper macro to reset 4 RxCore's named register
#define __SOUP_RX_VREGS_RESET(_vregs_, _name_, _v32_) \
	(_vregs_)->rx._name_        = \
	(_vregs_)->rx_map._name_    = \
	(_vregs_)->rx_aap1._name_   = \
	(_vregs_)->rx_aap2._name_   = (_v32_)

static void // Set HWSPC virtual registers to HW-Reset values - during attach
_soup_vregs_reset(hwspc_dev_t * dev)
{
	soup_vregs_t    * vregs;

	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(HWSPC_DEV_SOUP_VREGS(dev) != HWSPC_REGS_NULL);

	vregs = HWSPC_DEV_SOUP_VREGS(dev);

	vregs->common.module_clkext = 0x00000003;
	vregs->spc.wkb_control      = 0x0000003d;
	vregs->spc.in_control       = 0x00000001;
	vregs->spc.out_control      = 0x00000001;
	vregs->spc.assist           = 0x00000000;
	vregs->spc.db_wkb           = 0x00000000;
	vregs->spc.db_tlm           = 0x00000100;
	vregs->spc.db_hdrm          = 0x00000140;
	vregs->spc.db_pyld          = 0x00000340;
	vregs->spc.wkb_ctrlsw       = 0x00000020;
	vregs->spc.wkb_ctrlhw       = 0x00000010;
	vregs->spc.wkb_fragmem      = 0x00000060;
	vregs->spc.wkb_fragcnt      = 0x00000060;
	vregs->spc.wkb_extnsw       = 0x00000050;
	vregs->spc.wkb_extnwl       = 0x00000030;
	vregs->spc.wkb_extnusr      = 0x00000010;
	vregs->spc.wkb_extnlnx      = 0x00000010;
	vregs->spc.wkb_fragids      = 0x00000020;
	vregs->spc.wkb_pktctx       = 0x00000100;

	vregs->txdma.txdma_cfg1     = 0x00004800;
	vregs->txdma.txdma_cfg2     = 0x0000000b;
	vregs->txdma.txdma_cfg3     = 0x000003e8;
	vregs->txdma.txdma_mlo_cfg  = 0x00000091;

	__SOUP_RX_VREGS_RESET(vregs, rxpsrc_ring_opt,           0x04000800);
	__SOUP_RX_VREGS_RESET(vregs, d0dest_ring_cfg,           0x00004000);
	__SOUP_RX_VREGS_RESET(vregs, d0dest_ring_r2m,           0x0018200);
	__SOUP_RX_VREGS_RESET(vregs, d11bread_localfifo_cfg_status, 0x00000240);
	__SOUP_RX_VREGS_RESET(vregs, d11bdest_ring_cfg,         0x00000e00);
	__SOUP_RX_VREGS_RESET(vregs, spc_in_status,             0xa0200000);
	__SOUP_RX_VREGS_RESET(vregs, in_cfg,                    0x795a0555);
	__SOUP_RX_VREGS_RESET(vregs, in_sub,                    0x30000000);
	__SOUP_RX_VREGS_RESET(vregs, rxpmgr_cfg,                0x00000010);
	__SOUP_RX_VREGS_RESET(vregs, alloc_rph_cfg,             0x00000040);
	__SOUP_RX_VREGS_RESET(vregs, rxp_localfifo_cfg_status,  0x00002000);
	__SOUP_RX_VREGS_RESET(vregs, in_ext_cfg,                0x05050708);

}   /* _soup_vregs_reset() */

static void
_soup_vregs_open(hwspc_dev_t * dev)
{
	soup_vregs_t    * vregs;

	vregs = HWSPC_DEV_SOUP_VREGS(dev);

	// TOP config required by SOUP model (HYBR_MODEL: physical != virtual)
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, top, workaround);

	// wkb_contol::wkbuff_ptr_lo2 1:0
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, wkb_control);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, in_control);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, out_control);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, assist);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, db_wkb);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, db_tlm);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, db_hdrm);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, db_pyld);

	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, wkb_ctrlsw);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, wkb_ctrlhw);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, wkb_fragmem);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, wkb_fragcnt);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, wkb_extnsw);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, wkb_extnwl);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, wkb_extnusr);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, wkb_extnlnx);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, wkb_fragids);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, wkb_pktctx);

	// Refresh Completion Ring configuration - never on dev->regs for a chip
	// with no physical D3 interface HW at all (e.g. 6775).
	if (dev->has_d3_iface) {
		__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, cpl, host_wridx_addr_lo);
		__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, cpl, host_wridx_addr_hi);
	}

	// Refresh PVMAP Setting from Device to Virtual
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, pa64_lo);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, pa64_hi);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, va64_lo);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, va64_hi);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, spc, hwspc_win_size);

	/* DO NOT REFRESH block-specific registers here:
	 * Block init functions (e.g. hwspc_txpost_preinit) write them via blk->blk_regs,
	 * which already points to vregs for SOUP-modeled blocks.
	 * A REFRESH would overwrite those settings with stale physical HW defaults.
	 */
}   /* _soup_vregs_open() */

static void
_soup_vregs_up(hwspc_dev_t * dev)
{
	soup_vregs_t    * vregs;

	vregs = HWSPC_DEV_SOUP_VREGS(dev);

	// Refresh registers configured by completion engine during "up" - never
	// on dev->regs for a chip with no physical D3 interface HW at all (e.g. 6775).
	if (dev->has_d3_iface) {
		__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, cpl, dma_desc_template_cpl);
		__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, cpl, cpl_cfg);
	}
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, common, rch_config);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, common, rch_dma_ctrl);
	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, common, module_enable);
}   /* _soup_vregs_up() */

static void
_soup_vregs_down(hwspc_dev_t * dev)
{
	soup_vregs_t    * vregs;

	vregs = HWSPC_DEV_SOUP_VREGS(dev);

	__SOUP_VREGS_REFRESH(dev, HWSPCsoup, vregs, common, module_enable);

}   /* _soup_vregs_down() */

static void             // Virtual Registers flush
_soup_vregs_sync(hwspc_dev_t * dev, soup_portid_t portid, bool sync_v2r)
{
	/*
	 * TODO Flush specified block's virtual registers to hwspc_regs_t
	 *
	 * case: portid can be HWSPC_SOUP_PORTID_BLOCK_ID_ALL
	 *
	 * sync_v2r ?  copy soup::vregs::block to dev::regs::block
	 *          :  copy dev::regs::block   to soup::vregs::block
	 *
	 * Never copy SPC block's registers
	 */

}   /* _soup_vregs_sync() */

static soup_rc_t // Virtual Registers ADT constructor
BCMATTACHFN(_soup_vregs_init)(hwspc_dev_t * dev)
{
	soup_rc_t       rc      = SOUP_RC_OK_SUCC;
	soup_t          * soup  = HWSPC_DEV_SOUP(dev);
	soup_vregs_t    * vregs = SOUP_VREGS(soup); // Mem-based virtual registers

	if (vregs != HWSPC_REGS_NULL)
		return rc;

	// Allocate memory for Virtual Registers ADT
	vregs = (soup_vregs_t *)MALLOCZ(dev->osh, sizeof(soup_vregs_t));
	if (vregs == HWSPC_REGS_NULL) {
		rc = SOUP_RC_KO_INIT;
		HWSPC_ERROR((SOUP_FN_FMT "malloc %d\n", SOUP_FN_VAL(rc),
		             (int)sizeof(soup_vregs_t)));
		HWSPC_ASSERT(vregs != HWSPC_REGS_NULL);
		goto _soup_vregs_init_failure;
	}

	SOUP_VREGS(soup) = vregs;

_soup_vregs_init_failure:
	HWSPC_TRACE((SOUP_FN_FMT "+memory[%p,%u]\n", SOUP_FN_VAL(rc),
	             vregs, (uint32)sizeof(soup_vregs_t)));
	return rc;

}   /* _soup_vregs_init() */

static void             // Virtual Registers ADT destructor
_soup_vregs_fini(hwspc_dev_t * dev)
{
	soup_t          * soup  = HWSPC_DEV_SOUP(dev);
	soup_vregs_t    * vregs = SOUP_VREGS(soup);

	if (vregs == HWSPC_REGS_NULL)
		return;
	MFREE(dev->osh, DISCARD_QUAL(vregs, void), sizeof(soup_vregs_t));
	SOUP_VREGS(soup) = HWSPC_REGS_NULL;

}   /* _soup_vregs_fini() */

static soup_rc_t // Virtual AXI memory ADT constructor
BCMATTACHFN(_soup_axi_mem_init)(hwspc_dev_t * dev)
{
	soup_rc_t       rc      = SOUP_RC_OK_SUCC;
	soup_t          * soup  = HWSPC_DEV_SOUP(dev);
	hwspc_mem_addr_t vaxi_mem = SOUP_VAXI_MEM(soup); // Mem-based virtual AXI memory

	/* Allocate Virtual AXI memory when a block needs it */
	if (HWSPC_BLK_IS_PHYS(dev, HWSPC_TXFIFO_ID) &&
		HWSPC_BLK_IS_PHYS(dev, HWSPC_RXPOST_ID)) {
		HWSPC_ASSERT(vaxi_mem == HWSPC_VAXI_MEM_NULL);
		return rc;
	}

	if (vaxi_mem != HWSPC_VAXI_MEM_NULL)
		return rc;

	// Allocate memory for Virtual AXI memory
	vaxi_mem = (hwspc_mem_addr_t)MALLOCZ(dev->osh, HWSPC_AXI_REGION_SZ);
	if (vaxi_mem == HWSPC_VAXI_MEM_NULL) {
		rc = SOUP_RC_KO_INIT;
		HWSPC_ERROR((SOUP_FN_FMT "malloc %d\n", SOUP_FN_VAL(rc),
		             (int)HWSPC_AXI_REGION_SZ));
		HWSPC_ASSERT(vaxi_mem != HWSPC_VAXI_MEM_NULL);
		goto _soup_axi_mem_init_failure;
	}

	SOUP_VAXI_MEM(soup) = vaxi_mem;

_soup_axi_mem_init_failure:
	HWSPC_TRACE((SOUP_FN_FMT "+memory[%p,%u]\n", SOUP_FN_VAL(rc),
	             (void *)vaxi_mem, (uint32)HWSPC_AXI_REGION_SZ));
	return rc;
}   /* _soup_axi_mem_init() */

static void // Virtual AXI memory ADT destructor
_soup_axi_mem_fini(hwspc_dev_t * dev)
{
	soup_t          * soup  = HWSPC_DEV_SOUP(dev);
	hwspc_mem_addr_t  vaxi_mem = SOUP_VAXI_MEM(soup);

	if (vaxi_mem == HWSPC_VAXI_MEM_NULL)
		return;

	HWSPC_ASSERT(HWSPC_BLK_IS_VIRT(dev, HWSPC_TXFIFO_ID) ||
		HWSPC_BLK_IS_VIRT(dev, HWSPC_RXPOST_ID));

	MFREE(dev->osh, (void*)vaxi_mem, HWSPC_AXI_REGION_SZ);
	SOUP_VAXI_MEM(soup) = HWSPC_VAXI_MEM_NULL;
}   /* _soup_axi_mem_fini() */

void // Refresh one uint32 field of vregs from dev->regs
soup_vreg_refresh(hwspc_dev_t * dev, uint32 offset)
{
	soup_vregs_t    * vregs;
	uint32          * vregs_field;

	vregs = HWSPC_DEV_SOUP_VREGS(dev);
	vregs_field = DISCARD_QUAL((volatile uint8 *)vregs + offset, uint32);

	HWSPC_ASSERT(offset < sizeof(hwspc_regs_t));

	*vregs_field = HWSPC_RD_REG_ADDR(dev, HWSPCsoup,
		(volatile uint32 *)((volatile uint8 *)dev->regs + offset));

}   /* soup_vreg_refresh() */
#else  /* ! SOUP_VREGS_BUILD */
void
soup_vreg_refresh(hwspc_dev_t * dev, uint32 offset)
{
	BCM_REFERENCE(dev);
	BCM_REFERENCE(offset);
}   /* soup_vreg_refresh() */
#endif /*  SOUP_VREGS_BUILD */

#if defined(SOUP_JOB_BUILD)
/*
 * ----------------------------------------------------------------------------
 *  SOUP Job ADT:
 * ----------------------------------------------------------------------------
 */

static INLINE void  // Reset a job execution context. i.e. no work in progress
__soup_job_reset(hwspc_dev_t * dev)
{
	soup_t      * soup      = HWSPC_DEV_SOUP(dev);
	soup_spc_t  * spc_in    = SOUP_SPC_IN(soup);
	soup_spc_t  * spc_out   = SOUP_SPC_OUT(soup);
#ifdef SOUP_DEBUG_BUILD
	memset(SOUP_JOB(spc_in),  0, sizeof(soup_job_t));
	memset(SOUP_JOB(spc_out), 0, sizeof(soup_job_t));
#else
	SOUP_JOB_RESET(spc_in);
	SOUP_JOB_RESET(spc_out);
#endif
}    /* __soup_job_reset() */

static INLINE void  // Reset a [rqst resp]_work to NULL
__soup_job_work_reset(hwspc_dev_t *dev, soup_work_t * work)
{
	work->arg.vmsg          = (soup_vmsg_t*)NULL;
	work->elem_ix           = HWSPC_INVALID;
	work->vring             = (soup_vring_t*)NULL;
}    /* __soup_job_work_reset() */

static INLINE soup_vmsg_t * // Setup a [rqst resp]_work to a vmsg in the vring
__soup_job_work_vmsg_assign(hwspc_dev_t *dev, soup_work_t * work, int elem_ix)
{
	soup_vring_t* vring     = work->vring;

	HWSPC_ASSERT(vring != (soup_vring_t*)NULL);

	work->arg.vmsg          = HWSPC_RING_ELEM(soup_vmsg_t, vring, elem_ix);
	work->elem_ix           = elem_ix;

	return work->arg.vmsg;

}   /* __soup_job_work_vmsg_assign() */

/* Job Request Work Helper ------------------------------------------------- */

static INLINE soup_vmsg_t * // Fetch rqst_vmsg saved in rqst_work::arg
__soup_job_rqst_vmsg(soup_spc_t * spc)
{
	soup_vmsg_t * rqst_vmsg = SOUP_JOB_RQST_WORK(spc)->arg.vmsg;
	// Implementation Caveat: Intently asserting for NULL ARG1 Accesses
	HWSPC_ASSERT(rqst_vmsg  != (soup_vmsg_t*)NULL);
	return rqst_vmsg;
}   /* __soup_job_rqst_vmsg() */

static INLINE soup_vmsg_t * // Fetch rqst_vmsg at job's rqst_work::elem_ix
__soup_job_rqst_vmsg_elem(soup_spc_t * spc)
{
	soup_work_t * rqst_work = SOUP_JOB_RQST_WORK(spc);
	soup_vmsg_t * rqst_vmsg = HWSPC_RING_ELEM(soup_vmsg_t,
	                                          rqst_work->vring,
	                                          rqst_work->elem_ix);
	return rqst_vmsg;
}   /* __soup_job_rqst_vmsg_elem() */

static INLINE void  // Advance job's rqst_work::elem_ix
__soup_job_rqst_work_next(soup_spc_t * spc)
{
	soup_work_t * rqst_work = SOUP_JOB_RQST_WORK(spc);
	hwspc_ring_next_index(&(rqst_work->elem_ix), rqst_work->vring->depth);
}   /* __soup_job_rqst_work_next() */

static INLINE soup_vmsg_t * // Locate next rqst_vmsg needing response handling
__soup_job_rqst_work_vmsg_assign(soup_spc_t * spc)
{
	soup_vmsg_t * rqst_vmsg = (soup_vmsg_t*)NULL;
	soup_work_t * rqst_work = SOUP_JOB_RQST_WORK(spc);
	uint16      trans_pend  = SOUP_JOB_CURR(spc, trans_pend);

	while (trans_pend)  // rqst_work::elem_ix acts as iterator
	{
		rqst_vmsg           = __soup_job_rqst_vmsg_elem(spc);
		--trans_pend;

		if ((!rqst_vmsg->need_resp) || (rqst_vmsg->invalid)) {
			rqst_vmsg = (soup_vmsg_t*)NULL;
			__soup_job_rqst_work_next(spc);    // skip to next work request
		} else {
			break;
		}
	}

	//  Caution: rqst_work::elem_ix during iteration may point to NULL vmsg
	rqst_work->arg.vmsg     = rqst_vmsg;

	SOUP_JOB_CURR(spc, trans_pend) = trans_pend;

	return (soup_vmsg_t*)rqst_vmsg;

}   /* __soup_job_rqst_work_vmsg_assign() */

/* Job Response Work Helper ------------------------------------------------ */

static INLINE soup_vmsg_t *
__soup_job_resp_vmsg(soup_spc_t * spc)
{
	soup_vmsg_t * resp_vmsg = SOUP_JOB_RESP_WORK(spc)->arg.vmsg;
	return resp_vmsg;
}   /* __soup_job_resp_vmsg() */

static INLINE soup_vmsg_t *
__soup_job_resp_work_vmsg_assign(soup_spc_t * spc)
{
	soup_vmsg_t * resp_vmsg = NULL;
	int         elem_ix, elem_ix_pend;

	soup_work_t * resp_work = SOUP_JOB_RESP_WORK(spc);

	uint8       trans_id    = SOUP_JOB_CURR(spc, trans_id);

	elem_ix     = hwspc_ring_cons_pend(resp_work->vring, &elem_ix_pend);
	if (elem_ix != BCM_RING_EMPTY)
	{
		resp_vmsg = HWSPC_RING_ELEM(soup_vmsg_t, resp_work->vring, elem_ix);
		if (resp_vmsg->trans_id != trans_id) {
			return (soup_vmsg_t*)NULL;
		}
		hwspc_ring_cons_done(resp_work->vring, elem_ix_pend);
	}

	resp_work->arg.vmsg     = resp_vmsg;

	return resp_vmsg;

}   /* __soup_job_resp_work_vmsg_assign() */

static soup_rc_t
_soup_job_dispatch(hwspc_dev_t * dev, soup_spc_t * spc)
{
	soup_rc_t   rc;
	soup_spc_t  * prev_spc;

	soup_t      * soup      = HWSPC_DEV_SOUP(dev);
	soup_work_t * rqst_work = SOUP_JOB_RQST_WORK(spc);
	soup_work_t * resp_work = SOUP_JOB_RESP_WORK(spc);

	soup_vmsg_t * rqst_vmsg = __soup_job_rqst_vmsg(spc);   // Non NULL
	uint8       trans_id    = rqst_vmsg->trans_id;
	uint8       trans_cmd   = rqst_vmsg->trans_cmd;
	soup_portid_t portid    = SOUP_TRANS_CMD_PORTID(trans_cmd);

	soup_port_t * port;

	// HWSPC_ASSERT(rqst_vmsg != (soup_vmsg_t *)NULL);
	HWSPC_ASSERT(trans_cmd & SOUP_TRANS_CMD_SUPPORT);
	HWSPC_ASSERT(SOUP_PORTID_IS_BLOCK_ID(portid));

	//  Locate the SYSTEM Plane registered blk_ops for the HW Blk's portid
	port        = SOUP_PORT(soup, portid, SOUP_PLANEID_SYSTEM);
	HWSPC_ASSERT((portid == port->portid) && (trans_cmd == port->trans_cmd));

	//  Complete setting up job's current execution context
	SOUP_JOB_CURR(spc, trans_id)   = trans_id;
	SOUP_JOB_CURR(spc, trans_cmd)  = trans_cmd;
	SOUP_JOB_CURR(spc, port)       = port;

	//  See SYSTEM Plane port::ops_fn = _soup_system_blk_ops()
	//  Save/restore current SPC IN/OUT across nested dispatch.
	prev_spc            = soup->cur_spc;
	soup->cur_spc       = spc;

	rc = port->ops_fn(port->ops_obj, dev, rqst_work->arg, resp_work->arg);

	soup->cur_spc       = prev_spc;

	if (SOUP_RC_IS_KO(rc))
	{
		port->rc_accum += rc;
		HWSPC_ERROR((SOUP_FN_FMT SOUP_PORT_FMT SOUP_WORK_FMT
		            "trans_id %-5u rc_accum %u\n", SOUP_FN_VAL(rc),
		             SOUP_PORT_VAL(port), SOUP_WORK_VAL(rqst_work),
		             trans_id, port->rc_accum));
	}
	return rc;

}   /*  _soup_job_dispatch() */

#endif  /* SOUP_JOB_BUILD */

/*
 * ----------------------------------------------------------------------------
 *  Section SOUP Framework: with integration into HND RTE Worklet System
 *
 *  The two virtual SPC interfaces serve as Job Queues, with each HWSPC
 *  Message (soup_vmsg_t) ring element specifying a posted Job.
 *  The posting of messages to the physical HWSPC ring is intercepted via
 *  soup_spc_request() in SOUP Builds.
 *
 *  SOUP frameworks abstracts a Job traversing through User Plane's by
 *  setting up the Job Context and invoking each User Plane's PortOPS
 *  for a job posted into the virtual SPC interface. The SPC Interface
 *  could be SPC_IN or SPC_OUT.
 *
 *  SOUP framework manages a soup_job_t context, which carries the request
 *  state and response state using a work tuple to identify SPC Interface
 *  message attributes.
 *
 *  Additionally a soup_job_t tracks the User Plane's PortOPS soup_port_t
 *
 *  SOUP leverages a two phase work processing.
 *      + Job Posting to a SPC Virtual Interface, and kickstarting worklet
 *          +   worklet, HND RTE's "lightweight thread" under S3 Scheduler,
 *              wl_scheduler thread.
 *          +   atomic counter, work_pend per Virtual Interface

 *      + Job Processing, prepare Job, commence threading Plane's PortOPS
 *          +   soup::job::curr::work = &soup::job::rqst_work
 *              SYSTEM Plane's PortOPS, MODEL Plane's PortOPS
 *          +   soup::job::work = &soup::job::resp_work
 *              {AUDIT TEST UMAC} Plane's PortOPS
 *
 * ----------------------------------------------------------------------------
 */

/*
 * ----------------------------------------------------------------------------
 *  Job Posting: asynchronously do work semantics
 *
 *  Job(s) will get processed, when the RTE S3 scheduler schedules the
 *  worklet in the context of the current wl_scheduler() Linux thread.
 *  + hwspc_spc_request()
 *      @[ soup_spc_request() ]
 *      SOUP_EXPR{ <FAILURE | OVFL | trans_id8> = soup_spc_request() }
 *          use msg_ring_num to identify soup::spc_{in out} interface
 *          @[ soup_spc_job_post(spc) ]
 *              atomic_inc spc::work_pend
 *              worklet_schedule( spc::worklet )
 *                              ( @[_soup_worklet_run], (void*)dev )
 * ----------------------------------------------------------------------------
 */
static void // Job Posting = asynchronously process posted Jobs
_soup_spc_job_post(hwspc_dev_t * dev, soup_spc_t * spc)
{

	if (atomic_read(&spc->work_pend) == 0) {
		atomic_set(&spc->work_pend, 1);     // worklet re-schedule by wdog
		worklet_schedule(spc->worklet);     // see _soup_worklet_run()
	}

}   /* _soup_spc_job_post() */

/*
 * ----------------------------------------------------------------------------
 *  Job Processing: asynchronously process pending jobs in each worklet run.
 *
 *  Each SPC_[IN OUT] pending Request Message constitutes a Job's work request.
 *  A Job is deemed completed when all multiple sub-transaction Responses are
 *  delivered to the User Planes. Worklet processes Jobs to completions. Jobs
 *  requests may accumulate in the SPC virtual ring, as in each worklet run
 *  a tunable budget number of Job requests may be serviced, with the worklet
 *  self relinquishing the CPU to the wl S3 scheduler, with a reschedule ask.
 *
 *  A two pass of the SPC_[IN OUT] Virtual Request Ring is needed.
 *      + Iteration 1.  Deliver Job Requests to MODEL Plane
 *      + Iteration 2.  For each Job Request's trans_id
 *                      Iterate Response Ring for matching transid
 *                      Deliver each Reponse Message to all non-MODEL planes
 *                      Notify all non-MODEL planes of EOT
 *
 *  SYSTEM Plane would have registered the ops_fn _soup_system_blk_ops()
 *  against each of the BLK type portids SOUP_PORTID_[BLK_BGN .. BLK_END]
 *
 *  SYSTEM Plane is responsible for notifying EOT to non-MODEL Plane.
 *
 *  @[ _soup_worklet_run() ] is the worklet handler registered per SPC virtual
 *                           interface's worklet. See _soup_worklet_init()
 *
 *  HW Implementation Note:
 *  hwspc_trans_cmd_t and soup_portid_t use the same HWSPC_<BLOCK>_ID value.
 *
 * ----------------------------------------------------------------------------
 */
static bool // Job Processing = asynchronously in worklet run, consume requests
_soup_spc_job_proc(hwspc_dev_t * dev, soup_spc_t * spc)
{
	bool            reschedule      = FALSE;
	soup_rc_t       rc              = SOUP_RC_OK_SUCC;

	uint16          trans_pend      = 0;
	uint16          job_budget      = SOUP_JOB_BUDGET_TUNABLE;
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);

	// job is a [rqst resp] work tuple identifying
	// virtual [rqst resp] messages in the virtual [rqst resp] virtual ring
	soup_vipc_t     * vipc_rqst,    * vipc_resp;
	soup_work_t     * rqst_work,    * resp_work;
	soup_vmsg_t     * rqst_vmsg,    * resp_vmsg;
	soup_vring_t    * rqst_vring,   * resp_vring;

	// iterate through message ring consuming elements, iterator start rqst_ix
	int             rqst_ix, elem_ix;

	HWSPC_ASSERT(!SOUP_JOB_IN_PROGRESS(spc));
	BCM_REFERENCE(soup);

	vipc_rqst       = SOUP_SPC_VIPC(soup, spc, rqst);
	vipc_resp       = SOUP_SPC_VIPC(soup, spc, resp);

	/* SOUP uses the same WLAN thread for SOUP worklets so
	 * RQST ring stop should never be set
	 */
	HWSPC_ASSERT(BCM_GBIT(HWSPC_RD_REG_NAME(dev, HWSPCspc, dev->regs, spc, in_rqst_cfg),
		HWSPC_SPC_RQST_RING_CFG_STOP) == 0);

	// Refresh SPC_IN or SPC_OUT Response Ring RD Index
	hwspc_ring_prod_get(dev, &vipc_resp->vring);
	HWSPC_ASSERT(hwspc_ring_prod_avail(&vipc_resp->vring));

	/*
	 * ------------------------------------------------------------------------
	 *  STAGE 1. Devliver each REQUEST Message via SYSTEM plane to MODEL Plane
	 *  soup::job::{{rqst resp}_work::{arg elem_ix vring}
	 *             curr::{trans_id trans_cmd work port spc}}
	 * ------------------------------------------------------------------------
	 *  In one worklet run, up to budget number of SPC Request Messages are
	 *  delivered via SYSTEM plane to MODEL. see __soup_system_rqst_work()
	 *
	 *  Note: The spc::vipc_rqst vring RD index is not committed to HWSPC vregs
	 *  in this stage. Only the vring::state::read gets updated.
	 * ------------------------------------------------------------------------
	 */

	//  Setup JOB to be a HWSPC message pending in RQST IPC of SPC {IN OUT}
	rqst_work       = SOUP_JOB_RQST_WORK(spc);
	resp_work       = SOUP_JOB_RESP_WORK(spc);

	SOUP_JOB_CURR(spc, work)   = rqst_work;    // Stage 1. work on Requests

	//  Requests are delivered to MODEL(via SYSTEM) with ARG2 = SOUP_ARG_NULL
	SOUP_WORK_RESET(soup, resp_work); // ARG2 resp_work[arg.vmsg elem_ix vring]
	resp_vmsg       = resp_work->arg.vmsg;

	//  Consume soup_vmsg_t from SPC_IN or SPC_OUT request virtual ring

	//  Setup ARG1 rqst_work::vring to job's current SPC's request virtual ring
	rqst_work->vring = &(vipc_rqst->vring);
	rqst_vring      = rqst_work->vring;

	//  Save first job's virtual ring::elem_ix ie. soup_vring::state::read
	rqst_ix         = HWSPC_RING_STATE(rqst_vring)->read; // rqst_ix is RO now

	//  Iterate through spc::vipc_rqst::vring, deliver each message to SYSTEM
	hwspc_ring_cons_get(dev, rqst_vring);

	while ((elem_ix = hwspc_ring_cons_upd(rqst_vring)) != BCM_RING_EMPTY)
	{
		//  ARG1: Setup current rqst_work to point to rqst_vmsg to be consumed
		rqst_vmsg   = __soup_job_work_vmsg_assign(dev, rqst_work, elem_ix);

		//  Deliver to SYSTEM plane by invoking it's PortOPS
		if (rqst_vmsg->invalid != HWSPC_CMD_INVALID) {
			rc          = _soup_job_dispatch(dev, spc);
		} else {
			rc          = SOUP_RC_OK_SUCC;
		}

		HWSPC_TRACE((SOUP_FN_FMT "\n", SOUP_FN_VAL(rc)));

		if (SOUP_RC_IS_KO(rc))
		{
			SOUP_DEBUG(OSL_SYS_HALT()); // SOUP integration
			reschedule  = FALSE;        // no worklet reschedule on error
			goto _soup_spc_job_proc_done;
		}

		vipc_rqst->cons_cnt++;          // RD index is not committed, yet
		trans_pend++;

		if (--job_budget <= 0) {
			reschedule = TRUE;
			break;
		}
	}

	/*              ------ End of STAGE 1 -----
	 *
	 *  Local variables rqst_ix and trans_pend are RO [Read ONLY]
	 *  Do not commit rqst_vring. Stage 2 outer loop iterates rqst_vring.
	 */

	if (trans_pend == 0) {          // spurious worklet, empty rqst_vring
		goto _soup_spc_job_proc_done;
	}

	/*
	 * ------------------------------------------------------------------------
	 *  STAGE 2. RESPONSE Delivery to Non-MODEL Planes, paired with REQUESTs
	 *  soup::job::{{rqst resp}_work::{arg elem_ix vring}
	 *             curr::{trans_id trans_cmd work port spc}}
	 * ------------------------------------------------------------------------
	 *  + Each Response sub-transaction must be paired with original Request.
	 *    First Request Message is n rqst_work::vring at rqst_ix.
	 *  + Multi-Response Transactions for SPC_IN : List Form SPC_IN Responses.
	 *    hwspc_message::reason_code[SOT EOT ERR] indication.
	 *    On each SPC_IN::EOT, the rqst_work advances.
	 *  + No-Response Transactions for SPC_OUT : LIST Form SPC_OUT Requests
	 *    may specify need_resp = 1b0.
	 *    On each SPC_OUT::need_resp == 1b0, the rqst_work advances.
	 * ------------------------------------------------------------------------
	 */

	//  Restart Job delivering Responses for trans_pend count of Requests
	SOUP_JOB_CURR(spc, trans_pend) = trans_pend;
	SOUP_JOB_CURR(spc, work)       = resp_work;    // Stage 2

	//  Prep Job's response work
	resp_work->vring    = &(vipc_resp->vring);
	resp_vring          = resp_work->vring;
	hwspc_ring_cons_get(dev, resp_vring);

	//  Stage 2 Outer Loop over request transactions pending Response handling
	rqst_work->elem_ix = rqst_ix; // rqst_work::elem_ix used as iterator

	// skip over rqst vmsg that do not need an explicit resp stage
	while ((rqst_vmsg = __soup_job_rqst_work_vmsg_assign(spc)) != NULL)
	{
		HWSPC_ASSERT(rqst_vmsg == __soup_job_rqst_vmsg_elem(spc));

		SOUP_JOB_CURR(spc, trans_id)   = rqst_vmsg->trans_id;
		SOUP_JOB_CURR(spc, trans_cmd)  = rqst_vmsg->trans_cmd;

		//  Iterate through spc::vipc_resp::vring, for sub-responses that have
		//  resp::vmsg::trans_id matching current rqst_vmsg::trans_id
		HWSPC_ASSERT(!hwspc_ring_is_empty(resp_vring)); // at least one vmsg

		while ((resp_vmsg   = __soup_job_resp_work_vmsg_assign(spc)) != NULL)
		{
			rc = _soup_job_dispatch(dev, spc); // SYSTEM Plane calls EOT OPS
			if (SOUP_RC_IS_KO(rc))
			{
				SOUP_DEBUG(OSL_SYS_HALT()); // SOUP integration
				reschedule  = FALSE;        // no worklet reschedule on error
				goto _soup_spc_job_proc_done;
			}

			vipc_resp->trans_id = SOUP_JOB_CURR(spc, trans_id);
			vipc_resp->cons_cnt++;
		}

		// Advance to next request after processing all responses for current request
		__soup_job_rqst_work_next(spc);
	}

	//  Flush bcm_ring state to vregs
	hwspc_ring_cons_put(dev, rqst_vring);
	hwspc_ring_cons_put(dev, resp_vring);

_soup_spc_job_proc_done:

	HWSPC_TRACE((SOUP_FN_FMT "trans %u, elem_ix rqst %u resp %u\n",
	             SOUP_FN_VAL(rc), trans_pend,
	             rqst_work->elem_ix, resp_work->elem_ix));

	SOUP_JOB_RESET(spc);                    // set spc::job::curr::work to NULL

	return reschedule;

}   /* _soup_spc_job_proc() */

static bool
_soup_worklet_run(void * cbdata)
{
	bool            reschedule = FALSE;
	hwspc_dev_t     * dev           = (hwspc_dev_t *)cbdata;
	soup_t          * soup;
	soup_spc_t      * spc;

	HWSPC_DEV_AUDIT(dev);
	soup            = HWSPC_DEV_SOUP(dev);

	//  spc_in or spc_out is saved in worklet_get_current(osh)->user_state
	spc = (soup_spc_t*)worklet_get_user_state(dev->osh);
	HWSPC_ASSERT((spc == SOUP_SPC_IN(soup)) || (spc == SOUP_SPC_OUT(soup)));

	while (soup_spc_job_proc(dev, spc)) {

		if (worklet_should_stop(dev->osh, NULL)) {
			reschedule = TRUE;
			break;
		}
	}

	if (!reschedule) {
		atomic_set(&spc->work_pend, 0);
	}

	return reschedule;

}   /* _soup_worklet_run() */

static int
_soup_worklet_init(hwspc_dev_t * dev)
{
	soup_rc_t       rc          = SOUP_RC_OK_SUCC;
	soup_t          * soup      = HWSPC_DEV_SOUP(dev);
	soup_spc_t      * spc_in    = SOUP_SPC_IN(soup);
	soup_spc_t      * spc_out   = SOUP_SPC_OUT(soup);

	// Register _soup_worklet_run() callback, for each SPC Virtual Interface
	spc_in->worklet = worklet_create(dev->osh,  _soup_worklet_run, (void*)dev);
	spc_out->worklet = worklet_create(dev->osh, _soup_worklet_run, (void*)dev);

	if ((spc_in->worklet == NULL) || (spc_out->worklet == NULL))
	{
		rc      = SOUP_RC_KO_INIT;

		HWSPC_ERROR((SOUP_FN_FMT "in %p out %p\n", SOUP_FN_VAL(rc),
		             spc_in->worklet, spc_out->worklet));
		HWSPC_ASSERT(spc_in->worklet != NULL);
		HWSPC_ASSERT(spc_out->worklet != NULL);

		goto _soup_worklet_init_failure;
	}

	atomic_set(&spc_in->work_pend, 0);
	spc_in->work_kick = 0;
	(void)worklet_set_user_state_ex(spc_in->worklet, (void*)spc_in);

	atomic_set(&spc_out->work_pend, 0);
	spc_out->work_kick = 0;
	(void)worklet_set_user_state_ex(spc_out->worklet, (void*)spc_out);

	HWSPC_TRACE((SOUP_FN_FMT "worklet spc_in %p spc_out %p\n", SOUP_FN_VAL(rc),
	             spc_in->worklet, spc_out->worklet));

_soup_worklet_init_failure:

	return rc;

}   /* _soup_worklet_init() */

static void
_soup_worklet_fini(hwspc_dev_t * dev)
{
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	soup_spc_t      * spc_in        = SOUP_SPC_IN(soup);
	soup_spc_t      * spc_out       = SOUP_SPC_OUT(soup);

	if (spc_in->worklet) {
		worklet_destroy(spc_in->worklet);
		spc_in->worklet = NULL;
	}

	if (spc_out->worklet) {
		worklet_destroy(spc_out->worklet);
		spc_out->worklet = NULL;
	}

	atomic_set(&spc_in->work_pend, 0);
	atomic_set(&spc_out->work_pend, 0);

}   /* _soup_worklet_fini() */

#if defined(SOUP_WDOG_BUILD)
#include <bcm_periodic.h>           // RTE periodic service

#define SOUP_WDOG_INTERVAL  1000    // 1 sec, specified in millisecs
#define SOUP_WDOG_QUOTA     1000    // 1 millisec, specified in microsecs
#define SOUP_WDOG_PRIORITY  (1)     // SCHEDULER_DEFAULT_HIGHEST[0] + 1

static bool
_soup_wdog_can_run(void * context)
{
	return TRUE;    // permit RTE to run registered callback
}   /* _soup_wdog_can_run() */

static void
_soup_wdog_interval_elapsed(void * context)
{
	hwspc_dev_t     * dev           = (hwspc_dev_t*)context;
	soup_t          * soup;
	soup_spc_t      * spc_in;
	soup_spc_t      * spc_out;

	HWSPC_DEV_AUDIT(dev);

	soup            = HWSPC_DEV_SOUP(dev);
	spc_in          = SOUP_SPC_IN(soup);
	spc_out         = SOUP_SPC_OUT(soup);

	if (atomic_read(&spc_in->work_pend) > 0)
	{
		spc_in->work_kick++;
		worklet_schedule(spc_in->worklet);
	}
	if (atomic_read(&spc_out->work_pend) > 0)
	{
		spc_out->work_kick++;
		worklet_schedule(spc_out->worklet);
	}

	soup->wdog_tick++;

}   /* _soup_wdog_interval_elapsed() */

static periodic_result_t
_soup_wdog_periodic_handler(void * context)
{
	hwspc_dev_t     * dev           = (hwspc_dev_t*)context;
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	soup_port_t     * port          = SOUP_PORT(soup, SOUP_PORTID_WDOG,
	                                                  SOUP_PLANEID_SYSTEM);
	port->rc_accum += port->ops_fn(port->ops_obj, dev,
	                               SOUP_ARG_NULL, SOUP_ARG_NULL);

	return PERIODIC_RESULT_OK;

}   /* _soup_wdog_periodic_handler() */

static soup_rc_t
_soup_wdog_init(hwspc_dev_t * dev)
{
	soup_rc_t       rc              = SOUP_RC_OK_SUCC;
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);

	soup->periodic  = periodic_attach(dev->osh, _soup_wdog_can_run, dev,
	                                  SOUP_WDOG_INTERVAL, // 1 sec
	                                  SOUP_WDOG_PRIORITY, // 1 in [0H..3L]
	                                  SOUP_WDOG_QUOTA);   // 1 millisec
	if (soup->periodic == NULL) {
		rc = SOUP_RC_KO_INIT;
		HWSPC_ERROR((SOUP_FN_FMT "periodic\n", SOUP_FN_VAL(rc)));
		HWSPC_ASSERT(soup->periodic != NULL);
		goto _soup_wdog_init_failure;
	}

	periodic_set_interval_fn(soup->periodic, _soup_wdog_interval_elapsed, dev);
	periodic_add(soup->periodic, _soup_wdog_periodic_handler, dev);

	soup->wdog_tick = 0;

	HWSPC_TRACE((SOUP_FN_FMT "wdog %p %pS\n", SOUP_FN_VAL(rc),
	             _soup_wdog_periodic_handler, _soup_wdog_periodic_handler));

_soup_wdog_init_failure:
	return rc;

}   /* _soup_wdog_init() */

static void
_soup_wdog_fini(hwspc_dev_t * dev)
{
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	if (soup->periodic != (periodic_info_t*)NULL) {
		periodic_detach(soup->periodic);
		soup->periodic = (periodic_info_t*)NULL;
	}
}   /* _soup_wdog_fini() */

#endif  /*  SOUP_WDOG_BUILD */

/*
 * ----------------------------------------------------------------------------
 *  Section SOUP Framework: Subsection Virtual Rings ADT
 *  hwspc_ring_num_t ring_num 0..3
 * ----------------------------------------------------------------------------
 */
static int
_soup_vring_init(hwspc_dev_t * dev, const char * vring_name,
                 uint8 ring_dir, uint8 ring_num,
                 uint16 ring_depth, uint32 ring_mem_sz,
                 soup_vipc_t * soup_vipc,
                 soup_vring_vregs_t * vring_vregs)
{
	soup_rc_t       rc      = SOUP_RC_OK_SUCC;

	soup_t          * soup  = HWSPC_DEV_SOUP(dev);
	soup_vring_t    * vring = &soup_vipc->vring;

	pv64_t          vring_mem_virt;
	dma_addr64_t    vring_mem_phys;

	vring_mem_virt.va64.hi  = 0U;
	vring_mem_virt.vuptr    = (uintptr)SOUP_VRING_MEM(soup, ring_num);
	__pv64_va2pa((&vring_mem_virt), (pv64_p_t)&vring_mem_phys);

	(void)hwspc_spc_ring_init(dev, vring,  vring_name,
	                          ring_dir, ring_num, ring_depth,
	                          vring_mem_virt.vvptr, vring_mem_phys, ring_mem_sz,
	                          SOUP_VREGS(soup), vring_vregs);

	soup_vipc->vring_vregs  = vring_vregs;
	soup_vipc->cons_cnt     = 0U;
	soup_vipc->trans_id     = ~0;
	soup_vipc->ring_num     = ring_num;

	HWSPC_TRACE((SOUP_FN_FMT "%s memory[%p,%u]\n", SOUP_FN_VAL(rc),
	             vring_name, vring_mem_virt.vvptr, ring_mem_sz));

	return rc;
}   /* _soup_vring_init() */

/*
 * ----------------------------------------------------------------------------
 *  Section SOUP Framework: Subsection SPC_IN and SPC_OUT IPC
 *
 *  _soup_spc_init : Allocates memory and initialize the SOUP_FRAMEWORK
 *          A two worklet scheme is deployed
 *
 *  First allocate memory for the four Virtual SPC Rings. The 4 memories are
 *  owned by the soup framework in soup::vrings_mems[ HWSPC_MSG_RING_NUM_MAX ]
 *
 *  soup::vrings_mems[] is indexed by enum hwspc_ring_num
 *      HWSPC_{IN_S2H IN_H2S OUT_S2H OUT_H2S}_RING_NUM
 *
 * ----------------------------------------------------------------------------
 */
static int
_soup_spc_bind(hwspc_dev_t * dev)
{
	HWSPC_DEV_AUDIT(dev);
	soup_vregs_sync(dev, SOUP_PORTID_BLOCK_ID_ALL, SOUP_VREGS_SYNC_R2V);

	return SOUP_RC_OK_SUCC;
}   /* _soup_spc_bind() */

static soup_rc_t
BCMATTACHFN(_soup_spc_init)(hwspc_dev_t * dev)
{
	soup_rc_t       rc              = SOUP_RC_OK_SUCC;
	soup_t          * soup;
	void            * vring_mem;
	soup_vregs_t    * vregs;
	int             ring_num, ring_depth, ring_mem_sz;

	HWSPC_DEV_AUDIT(dev);

	soup        = HWSPC_DEV_SOUP(dev);
	vregs       = SOUP_VREGS(soup);
	HWSPC_ASSERT(vregs != HWSPC_REGS_NULL);

	ring_depth  = HWSPC_MSG_RING_DEPTH;
	ring_mem_sz = ring_depth * sizeof(soup_vmsg_t);

	// First, allocate memory for SPC {IPC} virtual rings ]
	for (ring_num = 0; ring_num < HWSPC_MSG_RING_NUM_MAX; ++ring_num)
	{
		// Allocate memory for each SPC IPC Virtual Message Ring
		vring_mem = MALLOCZ(dev->osh, ring_mem_sz);

		if (vring_mem == NULL) {
			rc  = SOUP_RC_KO_INIT;

			HWSPC_ERROR((SOUP_FN_FMT "ring %u size %u malloc\n",
				SOUP_FN_VAL(rc), ring_num, ring_mem_sz));
			HWSPC_ASSERT(vring_mem != NULL);
			goto _soup_spc_init_failure;
		}

		SOUP_VRING_MEM(soup, ring_num) = vring_mem;

	}   // for ring_num

	//  Note: soup::vrings_mem[by_ring_num] is available to _soup_vring_init()

	rc          = _soup_worklet_init(dev);
	if (SOUP_RC_IS_KO(rc)) {
		HWSPC_ASSERT(SOUP_RC_IS_OK(rc));        // _soup_worklet_init
		goto _soup_spc_init_failure;
	}

	SOUP_WDOG_EXPR({
	    rc      = _soup_wdog_init(dev);
		if (SOUP_RC_IS_KO(rc)) {
			HWSPC_ASSERT(SOUP_RC_IS_OK(rc));    // _soup_wdog_init
			goto _soup_spc_init_failure;
		}
	});

	/*
	 *  Initialize SPC IPC Virtual Messaging Rings
	 *      soup::spc_{in out}::vring soup::vrings_mem[ by_ring_rum ]
	 *                                  by HWSPC_{IN,OUT}_{S2H,H2S}_RING_NUM
	 *
	 *  SPC IN  Messaging IPC Virtual Rings
	 *      soup::spc_in::vipc_rqst  by HWSPC_IN_S2H_RING_NUM
	 *      soup::spc_in::vipc_resp  by HWSPC_IN_H2S_RING_NUM
	 *
	 *  SPC OUT Messaging IPC Virtual Rings
	 *      soup::spc_out::vipc_rqst by HWSPC_OUT_S2H_RING_NUM
	 *      soup::spc_out::vipc_resp by HWSPC_OUT_H2S_RING_NUM
	 */
	(void)_soup_vring_init(dev, "In>", HWSPC_RING_S2H, // vring SPC_IN::RQST
	                       HWSPC_IN_S2H_RING_NUM, ring_depth, ring_mem_sz,
	                       SOUP_SPC_IN_VIPC_RQST(soup), &vregs->spc.in_rqst);

	(void)_soup_vring_init(dev, "In<", HWSPC_RING_H2S, // vring SPC_IN::RESP
	                       HWSPC_IN_H2S_RING_NUM, ring_depth, ring_mem_sz,
	                       SOUP_SPC_IN_VIPC_RESP(soup), &vregs->spc.in_resp);

	(void)_soup_vring_init(dev, "Out>", HWSPC_RING_S2H, // vring SPC_OUT::RQST
	                       HWSPC_OUT_S2H_RING_NUM, ring_depth, ring_mem_sz,
	                       SOUP_SPC_OUT_VIPC_RQST(soup), &vregs->spc.out_rqst);

	(void)_soup_vring_init(dev, "Out<", HWSPC_RING_H2S, // vring SPC_OUT::RESP
	                       HWSPC_OUT_H2S_RING_NUM, ring_depth, ring_mem_sz,
	                       SOUP_SPC_OUT_VIPC_RESP(soup), &vregs->spc.out_resp);

	__soup_job_reset(dev);          // job::curr::work to NULL

_soup_spc_init_failure:
	HWSPC_TRACE((SOUP_FN_FMT "\n", SOUP_FN_VAL(rc)));
	return rc;

}   /* _soup_spc_init() */

static void
_soup_spc_fini(hwspc_dev_t * dev)
{
	soup_t          * soup;
	void            * vring_mem;
	int             ring_num, ring_depth, ring_mem_sz;

	if (dev == HWSPC_DEV_NULL) return;
	soup        = HWSPC_DEV_SOUP(dev);

	SOUP_WDOG_EXPR(_soup_wdog_fini(dev));
	_soup_worklet_fini(dev);

	ring_depth  = HWSPC_MSG_RING_DEPTH;
	ring_mem_sz = ring_depth * sizeof(soup_vmsg_t);

	for (ring_num = 0; ring_num < HWSPC_MSG_RING_NUM_MAX; ++ring_num)
	{
		vring_mem = SOUP_VRING_MEM(soup, ring_num);
		if (vring_mem != NULL)
		{
			MFREE(dev->osh, vring_mem, ring_mem_sz);
			SOUP_VRING_MEM(soup, ring_num) = NULL;
		}
	}

}   /* _soup_spc_fini() */

static int // Set ports[][]::OPS[fn, cntx] = [soup_ops_noop, soup]
_soup_ports_init(hwspc_dev_t * dev, bool is_ops_noop)
{
	soup_rc_t       rc              = SOUP_RC_OK_SUCC;
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	soup_port_t     * port;
	soup_ops_fn_t   ops_fn;

	soup_portid_t   portid;
	soup_planeid_t  planeid;

	ops_fn  = (is_ops_noop == TRUE) ?  soup_ops_noop : soup_ops_assert;

	for (portid = 0; portid < SOUP_PORTID_MAX; ++portid)
	{
		for (planeid = 0; planeid < SOUP_PLANEID_MAX; ++planeid)
		{
			port = SOUP_PORT(soup, portid, planeid);

			port->ops_fn    = ops_fn;
			port->ops_obj   = soup;

			port->rc_accum  = 0U;
			port->planeid   = planeid;
			port->portid    = portid;

			port->block_id  = SOUP_PORTID_BLOCK_ID(portid);
			port->trans_cmd = SOUP_PORTID_TRANS_CMD(portid);

			HWSPC_ASSERT(port->portid
				         == SOUP_TRANS_CMD_PORTID(port->trans_cmd));
			HWSPC_ASSERT(port->block_id
				         == SOUP_TRANS_CMD_BLOCK_ID(port->trans_cmd));
		}
	}

	HWSPC_TRACE((SOUP_FN_FMT "\n", SOUP_FN_VAL(rc)));
	return rc;

}   /* _soup_ports_init() */

/*
 * ----------------------------------------------------------------------------
 *  Sub Section: HWSPC Device Driver to SOUP Module Integration
 * ----------------------------------------------------------------------------
 */
static int // User Plane(s) register HWSPC_SOUP_OPEN OPS during attach.
_soup_bind(hwspc_dev_t * dev)
{
	soup_rc_t       rc              = SOUP_RC_OK_SUCC;

	// Bind SOUP virtual framework
	rc += soup_spc_bind(dev);

	// required system plane
	rc += soup_system_bind(dev);

	// Explicitly invoke the built User Plane's soup_bind()
	SOUP_MODEL_EXPR(rc += soup_model_bind(dev));
	SOUP_AUDIT_EXPR(rc += soup_audit_bind(dev));
	SOUP_TEST_EXPR(rc  += soup_test_bind(dev));
	SOUP_UMAC_EXPR(rc  += soup_umac_bind(dev));

	if (SOUP_RC_IS_KO(rc)) {
		HWSPC_ERROR((SOUP_FN_FMT "\n", SOUP_FN_VAL(rc)));
		HWSPC_ASSERT(SOUP_RC_IS_OK(rc));
	}

	HWSPC_TRACE((SOUP_FN_FMT "\n", SOUP_FN_VAL(rc)));
	return rc;

}   /* _soup_bind() */

static int // User Plane(s) register HWSPC_SOUP_OPEN OPS during attach.
_soup_open(hwspc_dev_t * dev)
{
	soup_rc_t       rc              = SOUP_RC_OK_SUCC;
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	//soup_system_t * soup_system   = SOUP_SYSTEM(soup);

	soup_port_t     * port;         // set in FOREACH_SOUP_PORT
	soup_planeid_t  planeid_iter;

	// Invoke each MODEL .. UMAC plane's OPEN port's ops handler
	FOREACH_SOUP_PORT_IN_PLANES(soup, port, SOUP_PORTID_OPEN, // assigns port
	                            planeid_iter, MODEL, UMAC)
	{
		rc = port->ops_fn(port->ops_obj, dev, SOUP_ARG_NULL, SOUP_ARG_NULL);
		port->rc_accum += rc;

		if (SOUP_RC_IS_KO(rc)) {
			HWSPC_ERROR((SOUP_FN_FMT "\n", SOUP_FN_VAL(rc)));
			HWSPC_ASSERT(SOUP_RC_IS_OK(rc));
			goto _soup_open_failure;
		}
	}

_soup_open_failure:
	HWSPC_PRINT(SOUP_FN_FMT "\n", SOUP_FN_VAL(rc));
	return rc;

}   /* _soup_open() */

/*
 * ----------------------------------------------------------------------------
 *  _soup_init()
 *      + soup_vregs_init()         Allocate Memories and Initialize
 *      + soup_spc_init()
 *          + soup_vrings_init()    Allocate Register memories and initialize vrings
 *          + soup_axi_mem_init()   Allocate AXI memory
 *          + soup_worklet_init()   Create worklets
 *      + soup_ports_init()         Initialize 2D Port OPS
 *      + soup_vregs_reset()        HW-RESET values
 * ----------------------------------------------------------------------------
 */
static int
BCMATTACHFN(_soup_init)(hwspc_dev_t * dev)
{
	soup_rc_t       rc              = SOUP_RC_OK_SUCC;

	HWSPC_ASSERT(SOUP_PORTID_BLOCK_ID_BGN == 1);

	rc      = soup_vregs_init(dev);
	if (SOUP_RC_IS_KO(rc)) {
		HWSPC_ERROR((SOUP_FN_FMT "vregs\n", SOUP_FN_VAL(rc)));
		goto _soup_init_failure;
	}

	rc      = soup_axi_mem_init(dev);
	if (SOUP_RC_IS_KO(rc)) {
		HWSPC_ERROR((SOUP_FN_FMT "axi_mem\n", SOUP_FN_VAL(rc)));
		goto _soup_init_failure;
	}

	rc      = soup_spc_init(dev);               // spc[vring worklet]
	if (SOUP_RC_IS_KO(rc)) {
		HWSPC_ERROR((SOUP_FN_FMT "spc\n", SOUP_FN_VAL(rc)));
		goto _soup_init_failure;
	}

	// Initialize 2D Port OPS[soup_ops_noop, soup]
	(void)soup_ports_init(dev, TRUE);           // TRUE implies ops_noop
	(void)soup_vregs_reset(dev);   // Initialize vregs to HW-RESET values

	HWSPC_TRACE((SOUP_FN_FMT "%p\n", SOUP_FN_VAL(rc),
	             HWSPC_DEV_SOUP(dev)));

	return rc;

_soup_init_failure:
	return SOUP_RC_KO_INIT;

}   /* _soup_init() */

static void
_soup_fini(hwspc_dev_t * dev)
{
	soup_t          * soup;

	if (dev == HWSPC_DEV_NULL)
		return;
	soup    = HWSPC_DEV_SOUP(dev);

	// Initialize 2D Port OPS[soup_ops_assert, soup]
	(void)soup_ports_init(dev, FALSE); // FALSE implies ops_assert

	soup_spc_fini(dev);
	soup_axi_mem_fini(dev);
	soup_vregs_fini(dev);

	memset(soup, 0, sizeof(*soup));

}   /* _soup_fini() */

/*
 * ----------------------------------------------------------------------------
 *  HWSPC Device Driver SOUP Module Constructor
 *  + soup_init() Instantiate SPC Virtual ADTs vRegs, SPC IPC <vRings, Worklet>
 *  + soup_bind() Invokes each hwspc_{plane}_soup_bind()
 * ----------------------------------------------------------------------------
 */
soup_t * // HWSPC SOUP Module Constructor
BCMATTACHFN(soup_attach)(hwspc_dev_t * dev)
{
	soup_rc_t       rc;
	soup_t          * soup;

	HWSPC_DEV_AUDIT(dev);
	soup    = HWSPC_DEV_SOUP(dev);
	memset(soup, 0, sizeof(*soup));

	// Record the blocks configured to be modelled in software (SOUP MODEL plane).
	soup->model_blk_cfg = dev->virt_blk_cfg;

	rc      = soup_init(dev);           // Allocate & Initialize SOUP Framework
	if (SOUP_RC_IS_KO(rc))
	{
		HWSPC_ERROR((SOUP_FN_FMT "attach\n", SOUP_FN_VAL(rc)));
		HWSPC_ASSERT(SOUP_RC_IS_OK(rc));
		goto soup_attach_fail;
	}

	// Bind each userplane-to-soup, e.g. register userplane's OPEN OPS
	rc = soup_bind(dev);
	if (SOUP_RC_IS_KO(rc))
	{
		HWSPC_ERROR((SOUP_FN_FMT "bind\n", SOUP_FN_VAL(rc)));
		HWSPC_ASSERT(SOUP_RC_IS_OK(rc));
		goto soup_attach_fail;
	}

	soup->dev = dev;    // SOUP attached to Device Driver
	                    // Do not use soup->dev, instead, use HWSPC_DEV(soup)

	HWSPC_PRINT(SOUP_FN_FMT "{init bind}\n", SOUP_FN_VAL(rc));
	return soup;

soup_attach_fail:       // SOUP Construction Failure
	HWSPC_PRINT(SOUP_FN_FMT "\n", SOUP_FN_VAL(rc));
	soup_detach(dev);

	return SOUP_NULL;

}   /* soup_attach() */

void // HWSPC SOUP Module Destructor
soup_detach(hwspc_dev_t * dev)
{
	if (dev == HWSPC_DEV_NULL)
		return;
	soup_fini(dev);                 // Free allocated or created resources
}   /* soup_detach() */

/*
 * ----------------------------------------------------------------------------
 *  Section SOUP Library exported to HWSPC Device Driver
 * ----------------------------------------------------------------------------
 */
soup_rc_t // Default NOOP Port callback handler
soup_ops_assert(void * ops_obj, hwspc_dev_t * dev,
	soup_arg_t ops_arg1, soup_arg_t ops_arg2)
{
	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(0);

	return SOUP_RC_KO_ERR;
}   /* soup_ops_assert() */

soup_rc_t // Default NOOP Port callback handler
soup_ops_noop(void * ops_obj, hwspc_dev_t * dev,
	soup_arg_t ops_arg1, soup_arg_t ops_arg2)
{
	HWSPC_DEV_AUDIT(dev);

	return SOUP_RC_OK_SUCC;
}   /* soup_ops_noop() */

int // Register a User Plane's User Port OPS
soup_register(hwspc_dev_t * dev, void * ops_obj, soup_ops_fn_t ops_fn,
              soup_portid_t portid, soup_planeid_t planeid)
{
	soup_rc_t       rc              = SOUP_RC_OK_SUCC;
	soup_t          * soup;
	soup_port_t     * port;

	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(portid < SOUP_PORTID_MAX);
	HWSPC_ASSERT(planeid < SOUP_PLANEID_MAX);
	HWSPC_ASSERT(ops_fn != NULL);

	soup            = HWSPC_DEV_SOUP(dev);
	port            = SOUP_PORT(soup, portid, planeid);

	port->ops_fn    = ops_fn;
	port->ops_obj   = ops_obj;
	port->rc_accum  = 0;
	port->portid    = portid;
	port->planeid   = planeid;

	// For MODEL plane HWSPC block registrations: assert it was configured then
	// set the enabled bit. model_blk_enab starts at 0 and is built up per block
	// here; _soup_model_open_ops asserts model_blk_enab == model_blk_cfg at end.
	// Note: Both HWSPC_[R T]XCPLE_ID and HWSPC_[R T]XNCMT_ID are HWSPC blocks
	if ((planeid == SOUP_PLANEID_MODEL) && (SOUP_PORTID_IS_BLOCK_ID(portid)))
	{
		uint8 block_id = SOUP_PORTID_BLOCK_ID(portid);

		HWSPC_ASSERT(SOUP_MODEL_IS_BLK_CFG(soup, block_id));
		SOUP_MODEL_SET_BLK_ENAB(soup, block_id);

		HWSPC_TRACE((SOUP_FMT SOUP_BLOCK_ID_FMT "model_blk_enab=0x%08x\n",
		         SOUP_VAL, SOUP_BLOCK_ID_VAL(portid),
		         SOUP_MODEL_BLK_ENAB(soup)));
	}

	HWSPC_TRACE((SOUP_FN_FMT SOUP_PORT_FMT "\n",
	             SOUP_FN_VAL(rc), SOUP_PORT_VAL(port)));
	return SOUP_RC_INT(rc);

}   /* soup_register() */

/*
 *  The posting of the SPC{IN or OUT} request in hwspc_spc_request(),
 *  by invoking soup_spc_request().
 *
 *  If the request is destined to a HWSPC block that is enabled in the
 *  MODEL plane, then the request needs to be handed to take the virtual
 *  SPC Request IPC path via a worklet scheduling.
 *
 *  Return value:
 *     +ve value (incld 0)  : Candidate: return posted requests's trans ID
 *     SOUP_RC_KO_OVFL(-ve) : Candidate: Virtual SPC Request IPC overflowed
 *     SOUP_RC_KO_FAIL(-1)  : Not a candidate for Virtual SPC
 *
 *     SOUP_EXPR({
 *         soup_rc_t rc = soup_spc_request(dev, ring, (soup_vmsg_t*)cmd);
 *
 *         if (SOUP_RC_IS_OK(rc))
 *            return (uint8)rc;
 *         else if (rc == SOUP_RC_KO_OVFL)
 *            goto failure;
 *         else
 *			  HWSPC_ASSERT(rc == SOUP_RC_KO_FAIL);
 *     });
 */
static int
_soup_spc_request(hwspc_dev_t * dev,
                 hwspc_msg_ring_t msg_ring_num,
                 hwspc_message_t * hwspc_message)
{
	soup_rc_t       rc;

	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	soup_spc_t      * spc           = SOUP_SPC(soup, msg_ring_num);
	soup_vipc_t     * vipc_rqst     = SOUP_VIPC_RQST(soup, msg_ring_num);

	soup_vmsg_t     * vmsg;
	soup_vring_t    * rqst_vring;
	uint8           trans_id;                       // 7bit increment

	/*
	 * -------------------
	 *  POST WORK REQUEST
	 * -------------------
	 */
	rqst_vring      = &vipc_rqst->vring;
	if (hwspc_ring_is_full(dev, rqst_vring))
	{
		rc  = SOUP_RC_KO_OVFL;
		HWSPC_TRACE((SOUP_FMT "\n", SOUP_VAL));
		goto _soup_spc_request_fail;
	}

	trans_id        = (vipc_rqst->trans_id + 1) & HWSPC_CMD_TRANS_ID_MASK; // 7bit increment

	vmsg            = HWSPC_RING_PROD_ELEM(soup_vmsg_t, rqst_vring);
	*vmsg           = *hwspc_message;   // COPY produce msg at WR
	vmsg->invalid   = 0;
	vmsg->trans_id  = trans_id;         // trans_id = [0 .. 127]

	vipc_rqst->trans_id = trans_id;

	hwspc_ring_prod_upd(dev, rqst_vring, 1, TRUE);       // update/commit WR

	/*
	 * ----------------------------
	 *  SCHEDULE WORKLET @[soup_worklet_run]
	 *  ATOMIC INC work_pend
	 * ----------------------------
	 */
	soup_spc_job_post(dev, spc);

	rc          = trans_id; // uint8 trans_id 7bit[0 .. 127]

_soup_spc_request_fail:
	return rc;              // SOUP_RC_KO_OVFL[-3] or [0 .. 127]

}   /* _soup_spc_request() */

//  SOUP API exported to HWSPC Device Driver, invoked by hwspc_spc_request()
soup_rc_t // wrapper: checks whether request needs to be intercepted
soup_spc_request(hwspc_dev_t * dev,
                 hwspc_msg_ring_t msg_ring_num,
                 hwspc_message_t * hwspc_message)
{
	soup_rc_t       rc      = SOUP_RC_KO_FAIL;  // default ! model_blk_enab
	soup_t          * soup  = HWSPC_DEV_SOUP(dev);
	int             block_id;

	// Values: SPC message trans_cmd == soup portid == hwspc_block_id
	block_id    = SOUP_TRANS_CMD_BLOCK_ID(hwspc_message->trans_cmd);
	HWSPC_ASSERT(block_id != HWSPC_FAILURE);

	// If the request is not to a block enabled in the MODEL plane, return -1
	// Note: Both HWSPC_[R T]XCPLE_ID and HWSPC_[R T]XNCMT_ID included
	if (SOUP_MODEL_IS_BLK_ENAB(soup, block_id)) {
		rc      = _soup_spc_request(dev, msg_ring_num, hwspc_message);
		// rc == SOUP_RC_KO_OVFL(-3) or trans_id [0..127]
	}

	return rc;

}   /* soup_spc_request() */

//  SOUP API exported to HWSPC Device Driver, return HWSPC ring object
hwspc_ring_t *
soup_spc_ring_obj(hwspc_dev_t * dev, hwspc_msg_ring_t msg_ring_num, bool is_rqst)
{
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	soup_vipc_t     * vipc;

	if (is_rqst) {
		vipc = SOUP_VIPC_RQST(soup, msg_ring_num);
	} else {
		vipc = SOUP_VIPC_RESP(soup, msg_ring_num);
	}

	return &vipc->vring;

}   /* soup_spc_ring_obj() */

//  SOUP API exported to HWSPC Device Driver, Consumes all pending SPC requests for a given ring
soup_rc_t
soup_spc_ring_drain(hwspc_dev_t * dev,
                    hwspc_msg_ring_t msg_ring_num, uint8 trans_cmd)
{
	soup_rc_t       rc              = SOUP_RC_OK_SUCC;
	bool            reschedule      = TRUE;
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	soup_spc_t      * spc           = SOUP_SPC(soup, msg_ring_num);
	soup_vipc_t     * vipc_rqst     = SOUP_VIPC_RQST(soup, msg_ring_num);
	uint32          iter;
	uint32          max_iter;
	int             pend_before;

	if (SOUP_JOB_IN_PROGRESS(spc)) {
		HWSPC_ERROR((SOUP_FMT "reentrant drain skipped, ring %d\n",
			SOUP_VAL, msg_ring_num));
		HWSPC_ASSERT(!SOUP_JOB_IN_PROGRESS(spc));
		return rc;
	}

	hwspc_ring_cons_get(dev, &vipc_rqst->vring);

	if (hwspc_ring_is_empty(&vipc_rqst->vring)) {
		HWSPC_ASSERT(atomic_read(&spc->work_pend) == 0);
		return rc;
	}

	pend_before = hwspc_ring_cons_avail(&vipc_rqst->vring);

	max_iter = (pend_before + SOUP_JOB_BUDGET_TUNABLE - 1) / SOUP_JOB_BUDGET_TUNABLE;

	for (iter = 0; reschedule && (iter < max_iter); iter++) {
		reschedule = soup_spc_job_proc(dev, spc);
	}

	if (hwspc_ring_is_empty(&vipc_rqst->vring)) {
		atomic_set(&spc->work_pend, 0);
	} else {
		HWSPC_ERROR((SOUP_FMT "drain budget exhausted spc %p pend %d\n",
			SOUP_VAL, spc, hwspc_ring_cons_avail(&vipc_rqst->vring)));
		HWSPC_ASSERT(0);
		rc = SOUP_RC_KO_FAIL;
	}

	return rc;

}   /* soup_spc_ring_drain() */

int  // Invoke a User Port Run-time Control OPS on a single or all User Planes
soup_invoke(hwspc_dev_t * dev, soup_portid_t portid, soup_planeid_t planeid)
{
	soup_rc_t       rc          = SOUP_RC_OK_SUCC;
	soup_t          * soup      = HWSPC_DEV_SOUP(dev);
	soup_port_t     * port;

	// Run-time User Port OPS callback invoked with NULL rqst/resp message
	if (planeid < SOUP_PLANEID_ALL)
	{
		//  Single plane invoke PortOPS
		port = SOUP_PORT(soup, portid, planeid);
		rc += port->ops_fn(port->ops_obj, dev, SOUP_ARG_NULL, SOUP_ARG_NULL);
		port->rc_accum += rc;
	}
	else // it is a RTE or DBG PortOPS, and need to iterate over all Planes
	{
		soup_arg_t      arg_portid  = { .u32 = portid };

		HWSPC_ASSERT(SOUP_PORTID_IS_RTE(portid) || SOUP_PORTID_IS_DBG(portid));

		port = SOUP_PORT(soup, portid, SOUP_PLANEID_SYSTEM);
		rc += port->ops_fn(port->ops_obj, dev, arg_portid, SOUP_ARG_NULL);
		port->rc_accum += rc;
	}

	HWSPC_TRACE((SOUP_FN_FMT SOUP_PORT_FMT "\n",
	             SOUP_FN_VAL(rc), SOUP_PORT_VAL(port)));

	return SOUP_RC_INT(rc);

}   /* soup_invoke() */

/*
 * ----------------------------------------------------------------------------
 *  Section SOUP SYSTEM User Plane
 *
 *  _soup_system_open_ops() registers following PortOPS
 *
 *      DBG-PortOPS     _soup_system_dbg_ops
 *      RTE-PortOPS     _soup_system_rte_ops
 *      BLK-PortOPS     _soup_system_blk_ops
 *
 *
 *  _soup_system_blk_ops() is the default System PortOPS registered against all
 *  BLK type for SOUP Ports. Threading of the various User Plane's callbacks
 *  for a given BLK type PortID, relies on the rqst and resp arguments.
 *
 *  See _soup_spc_job_proc() where a job is setup and delivered via treating
 *  the two callback args as a rqst_arg and a resp_arg.
 *
 *      Request     Response	Job delivered to list of User Planes
 *  --  -------     --------    ------------------------------------------
 *  1.  NonNULL        NULL     __soup_system_rqst_work()    ONLY MODEL
 *  2.  NonNULL     NonNULL     __soup_system_resp_work()    ALL, except MODEL
 *
 *  Soup framework, points the soup::job::work to either point to the
 *  soup::job::rqst_work, soup::job::resp_work, for the respective 2 cases.
 *
 * ----------------------------------------------------------------------------
 */

static soup_rc_t // Default SOUP_PORTID_DBG_[BGN .. END] PortOPS soup_ops_fn_t
_soup_system_dbg_ops(void * ops_obj, hwspc_dev_t * dev,
                     soup_arg_t arg_portid, soup_arg_t arg_dontcare)
{
	soup_rc_t       rc              = SOUP_RC_OK_SUCC;
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	soup_system_t   * soup_system   = (soup_system_t*)ops_obj;
	soup_portid_t   portid          = arg_portid.u32;

	soup_port_t     * port;
	soup_planeid_t  planeid_iter;

	HWSPC_ASSERT(soup_system->soup == soup);
	BCM_REFERENCE(soup_system);

	// Invoke each MODEL .. UMAC plane's OPEN port's ops handler
	FOREACH_SOUP_PORT_IN_PLANES(soup, port, portid, // assigns port
	                            planeid_iter, MODEL, UMAC)
	{
		rc = port->ops_fn(port->ops_obj, dev, SOUP_ARG_NULL, SOUP_ARG_NULL);
		port->rc_accum += rc;

		if (SOUP_RC_IS_KO(rc)) {
			HWSPC_ERROR((SOUP_FN_FMT "\n", SOUP_FN_VAL(rc)));
			HWSPC_ASSERT(SOUP_RC_IS_OK(rc));
			goto _soup_system_dbg_ops_failure;
		}
	}

_soup_system_dbg_ops_failure:
	return rc;

}   /* _soup_system_dbg_ops() */

static INLINE soup_rc_t // Dispatch rqst work to MODEL Plane
__soup_system_rqst_work(soup_system_t * system, hwspc_dev_t * dev,
                        soup_arg_t arg_rqst, soup_arg_t arg_resp_null)
{
	soup_rc_t       rc;
	soup_t          * soup      = HWSPC_DEV_SOUP(dev);
	soup_vmsg_t     * rqst_vmsg = arg_rqst.vmsg;
	soup_portid_t   portid      = SOUP_TRANS_CMD_PORTID(rqst_vmsg->trans_cmd);
	soup_port_t     * port      = SOUP_PORT(soup, portid, SOUP_PLANEID_MODEL);

	HWSPC_ASSERT(system->soup == soup);
	rc  = port->ops_fn(port->ops_obj, dev, arg_rqst, arg_resp_null);
	return rc;

}   /*  __soup_system_rqst_work() */

static INLINE soup_rc_t // Dispatch resp work and EOT to [AUDIT .. UMAC] Planes
__soup_system_resp_work(soup_system_t * system, hwspc_dev_t * dev,
                        soup_arg_t arg_rqst, soup_arg_t arg_resp)
{
	soup_rc_t       rc         = SOUP_RC_OK_SUCC;
	soup_t          * soup      = HWSPC_DEV_SOUP(dev);
	soup_vmsg_t     * rqst_vmsg = arg_rqst.vmsg;
	soup_vmsg_t     * resp_vmsg = arg_resp.vmsg;
	soup_portid_t   portid      = SOUP_TRANS_CMD_PORTID(rqst_vmsg->trans_cmd);

	soup_port_t     * port;
	soup_planeid_t  planeid_iter;

	// Invoke each of [AUDIT .. UMAC] Plane's blk PortOP handler
	FOREACH_SOUP_PORT_IN_PLANES(soup, port, portid, // assigns port
	                            planeid_iter, AUDIT, UMAC)
	{
		rc = port->ops_fn(port->ops_obj, dev, arg_rqst, arg_resp);
		if (SOUP_RC_IS_KO(rc) || (rc == SOUP_RC_OK_STOP))
			break;

		//  Notify Non-MODEL Planes of an LIST Form EOT Response
		if (resp_vmsg->reason_code & HWSPC_ASSIST_RC_EOT)
		{
			if (rqst_vmsg->trans_cmd == HWSPC_TRANS_CMD_TXPOST)
			{   // Downlink 802.3 TxPOST Flowring SPC_IN
				port    = SOUP_PORT(soup, SOUP_PORTID_EOT_D3, planeid_iter);
				(void)port->ops_fn(port->ops_obj, dev, arg_rqst, arg_resp);
			}
			else if (rqst_vmsg->trans_cmd == HWSPC_TRANS_CMD_RXDATA)
			{   // Uplink 802.11 RxDATA FIFO SPC_IN
				port    = SOUP_PORT(soup, SOUP_PORTID_EOTD11, planeid_iter);
				(void)port->ops_fn(port->ops_obj, dev, arg_rqst, arg_resp);
			}
		}
	}

	return rc;

}   /*  __soup_system_resp_work() */

// Public wrapper to dispatch response work and EOT handlers
// Exported for use by hwspc_spc_response_handler() when SOUP is not in full mode
soup_rc_t
soup_system_resp_work(hwspc_dev_t *dev, hwspc_message_t *rqst_msg, hwspc_message_t *resp_msg)
{
	soup_system_t   * soup_system;
	soup_arg_t       arg_rqst;
	soup_arg_t       arg_resp;
	soup_t          * soup = HWSPC_DEV_SOUP(dev);

	if (soup == NULL) {
		return SOUP_RC_OK_SUCC;
	}

	soup_system = SOUP_SYSTEM(soup);

	// Convert hwspc_message_t pointers to soup_arg_t
	arg_rqst.vmsg = (soup_vmsg_t *)rqst_msg;
	arg_resp.vmsg = (soup_vmsg_t *)resp_msg;

	return __soup_system_resp_work(soup_system, dev, arg_rqst, arg_resp);
}   /*  soup_system_resp_work() */

// Default SOUP_PORTID_BLOCK_ID_[BGN .. END] PortOPS soup_ops_fn_t
static soup_rc_t
_soup_system_blk_ops(void * ops_obj, hwspc_dev_t * dev,
	soup_arg_t arg_rqst, soup_arg_t arg_resp)
{
	soup_rc_t       rc;
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	soup_system_t   * soup_system   = (soup_system_t*)ops_obj;
	soup_spc_t      * spc           = soup->cur_spc;

	HWSPC_ASSERT(soup_system->soup == soup);
	HWSPC_ASSERT(arg_rqst.vptr != NULL);
	HWSPC_ASSERT(spc != (soup_spc_t*)NULL);
	BCM_REFERENCE(spc);

	if (arg_resp.vptr == NULL)           // case 1 - Request processing
	{
		HWSPC_ASSERT(SOUP_JOB_CURR(spc, work) == SOUP_JOB_RQST_WORK(spc));
		rc  = __soup_system_rqst_work(soup_system, dev, arg_rqst, arg_resp);
	}
	else                                      // case 2 - Response processing
	{
		HWSPC_ASSERT(SOUP_JOB_CURR(spc, work) == SOUP_JOB_RESP_WORK(spc));
		rc  = __soup_system_resp_work(soup_system, dev, arg_rqst, arg_resp);
	}

	if (SOUP_RC_IS_KO(rc))
	{
		SOUP_DEBUG({
			soup_arg_t arg_portid   = { .u32 = SOUP_PORTID_DIAG };
			soup_port_t * port_diag = SOUP_PORT(soup,
			                          SOUP_PORTID_DIAG, SOUP_PLANEID_SYSTEM);

			(void)port_diag->ops_fn(port_diag->ops_obj, dev,
			                        arg_portid, SOUP_ARG_NULL);
		});

		HWSPC_ASSERT(SOUP_RC_IS_OK(rc));
	}

	return rc;

}   /* _soup_system_blk_ops() */

static soup_rc_t // Default SOUP_PORTID_RTE_[BGN .. END] PortOPS soup_ops_fn_t
_soup_system_rte_ops(void * ops_obj, hwspc_dev_t * dev,
	soup_arg_t ops_arg1, soup_arg_t ops_arg2)
{
	HWSPC_DEV_AUDIT(dev);

	return SOUP_RC_OK_SUCC;
}   /* _soup_system_rte_ops() */

static soup_rc_t // entry point to soup_up() via PortOPS SOUP_PORTID_UP
_soup_system_up_ops(void * ops_obj, hwspc_dev_t * dev,
	soup_arg_t ops_arg1, soup_arg_t ops_arg2)
{
	soup_rc_t       rc      = SOUP_RC_OK_SUCC;
	soup_t          * soup  = HWSPC_DEV_SOUP(dev);
	soup_port_t     * port;

	soup_vregs_up(dev); // Refresh virtual registers configured during "up"

	// Invoke MODEL plane's UP ops directly
	port = SOUP_PORT(soup, SOUP_PORTID_UP, SOUP_PLANEID_MODEL);
	rc = port->ops_fn(port->ops_obj, dev, SOUP_ARG_NULL, SOUP_ARG_NULL);
	port->rc_accum += rc;

	return rc;
}   /* _soup_system_up_ops() */

static soup_rc_t // entry point to soup_down() via PortOPS SOUP_PORTID_DOWN
_soup_system_down_ops(void * ops_obj, hwspc_dev_t * dev,
	soup_arg_t ops_arg1, soup_arg_t ops_arg2)
{
	soup_rc_t       rc      = SOUP_RC_OK_SUCC;
	soup_t          * soup  = HWSPC_DEV_SOUP(dev);
	soup_port_t     * port;

	soup_vregs_down(dev); // Refresh virtual registers configured during "down"

	// Invoke MODEL plane's DOWN ops directly
	port = SOUP_PORT(soup, SOUP_PORTID_DOWN, SOUP_PLANEID_MODEL);
	rc = port->ops_fn(port->ops_obj, dev, SOUP_ARG_NULL, SOUP_ARG_NULL);
	port->rc_accum += rc;

	return rc;
}   /* _soup_system_down_ops() */

static soup_rc_t // entry point to soup_open() via PortOPS SOUP_PORTID_OPEN
_soup_system_open_ops(void * ops_obj, hwspc_dev_t * dev,
               soup_arg_t ops_arg1, soup_arg_t ops_arg2)
{
	soup_rc_t       rc;
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	soup_system_t   * soup_system   = SOUP_SYSTEM(soup);
	pvmap_t         * pvmap         = SOUP_PVMAP(soup);
	hwspc_regs_t    * vregs         = soup->vregs;
	soup_portid_t   portid_iter;

	HWSPC_ASSERT(soup_system == (soup_system_t*)ops_obj);

	soup_vregs_open(dev); // Refresh virtual registers values

	// Setup soup::pvmap
	if (BCM_GBIT(vregs->spc.assist, HWSPC_SPC_ASSIST_PVMAP_EN))
	{
		HWSPC_ASSERT(vregs->spc.hwspc_win_size != 0U);
		HWSPC_ASSERT(vregs->spc.pa64_lo != 0U);
		HWSPC_ASSERT(vregs->spc.va64_lo != 0U);
	}

	soup->pvmap.win_size        = vregs->spc.hwspc_win_size * (1024 * 1024);

	//  SW: pa {lo, hi}           HW: pa64 {lo, hi}
	pvmap->v64_base.a64.lo  = vregs->spc.va64_lo;
	pvmap->v64_base.a64.hi  = vregs->spc.va64_hi;
	pvmap->v64_ceil.u64     = pvmap->v64_base.u64 + pvmap->win_size;

	pvmap->p64_base.a64.lo  = vregs->spc.pa64_lo;
	pvmap->p64_base.a64.hi  = vregs->spc.pa64_hi;
	pvmap->p64_ceil.u64     = pvmap->p64_base.u64 + pvmap->win_size;

	// Dis-allowing pvmap wrap-around on 32b boundary
	HWSPC_ASSERT(pvmap->v64_base.a64.hi == pvmap->v64_ceil.a64.hi);
	HWSPC_ASSERT(pvmap->p64_base.a64.hi == pvmap->p64_ceil.a64.hi);

	// Iterate over User Planes, invoking OPEN PortOPS
	rc = soup_open(dev);

	// Register SYSTEM callback for events occuring on HWSPC Blocks
	for (portid_iter = SOUP_PORTID_BLOCK_ID_BGN;
	     portid_iter < SOUP_PORTID_BLOCK_ID_END; ++portid_iter)
	{
		rc += soup_register(dev, soup_system, _soup_system_blk_ops,
		                    portid_iter, SOUP_PLANEID_SYSTEM);
	}

	// Register SYSTEM callback for RTE event notifications
	for (portid_iter = SOUP_PORTID_RTE_BGN;
	     portid_iter < SOUP_PORTID_RTE_END; ++portid_iter)
	{
		rc += soup_register(dev, soup_system, _soup_system_rte_ops,
		                    portid_iter, SOUP_PLANEID_SYSTEM);
	}

	// Register SYSTEM callback for RTE event notifications
	for (portid_iter = SOUP_PORTID_DBG_BGN;
	     portid_iter < SOUP_PORTID_DBG_END; ++portid_iter)
	{
		rc += soup_register(dev, soup_system, _soup_system_dbg_ops,
		                    portid_iter, SOUP_PLANEID_SYSTEM);
	}

	// Register UP handler
	rc += soup_register(dev, soup_system, _soup_system_up_ops,
	                    SOUP_PORTID_UP, SOUP_PLANEID_SYSTEM);

	// Register DOWN handler
	rc += soup_register(dev, soup_system, _soup_system_down_ops,
	                    SOUP_PORTID_DOWN, SOUP_PLANEID_SYSTEM);

	if (! SOUP_RC_IS_OK(rc)) {
		HWSPC_ERROR((SOUP_FN_FMT "\n", SOUP_FN_VAL(rc)));
		HWSPC_ASSERT(SOUP_RC_IS_OK(rc));
		_soup_fini(dev);
		goto _soup_system_open_failure;
	}

	soup_system->soup     = soup;
	soup_system->adt_code = SOUP_SYSTEM_ADT_CODE;

	//  SOUP System is OPEN now !

	HWSPC_PRINT(SOUP_FN_FMT "\n", SOUP_FN_VAL(rc));

_soup_system_open_failure:
	return rc;

}   /* _soup_system_open_ops() */

int
soup_system_bind(struct hwspc_dev * dev)
{
	int             rc              = HWSPC_SUCCESS;
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	soup_system_t   * soup_system   = SOUP_SYSTEM(soup);

	(void)soup_register(dev, (void*)soup_system, _soup_system_open_ops,
	                    SOUP_PORTID_OPEN, SOUP_PLANEID_SYSTEM);

	HWSPC_TRACE((SOUP_FN_FMT "\n", SOUP_FN_VAL(rc)));
	return rc;
}   /* soup_system_bind() */

/*
 * ----------------------------------------------------------------------------
 *  SOUP RPC ADT:
 * ----------------------------------------------------------------------------
 */

int // Register a User Plane's RPC Handler OPS
soup_rpc_register(hwspc_dev_t *dev, void *rpc_obj,
	          soup_rpc_fn_t rpc_fn, soup_planeid_t planeid)
{
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	soup_rpc_t      * rpc;

	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(planeid < SOUP_PLANEID_MAX);
	HWSPC_ASSERT(rpc_fn != NULL);

	rpc = &soup->rpc[planeid];

	rpc->rpc_fn = rpc_fn;
	rpc->rpc_obj = rpc_obj;
	rpc->planeid = planeid;

	return HWSPC_SUCCESS;
}  /* soup_rpc_register() */

/**
 * soup_rpc_invoke - Invoke RPC command on registered handler
 *   + rpc_cmd  : RPC command (direction encoded in bit 7)
 *   + cmd_ctxt : Command-specific context (input/output)
 *
 *   + Dispatches RPC command to appropriate plane handler:
 *     - S2H commands: SOUP_PLANEID_SYSTEM (SOUP to HWSPC driver)
 *     - H2S commands: SOUP_PLANEID_MODEL/AUDIT/TEST (HWSPC to respective SOUP PLANE)
 *
 * Returns: SOUP_RC_OK_SUCC on success, SOUP_RC_KO_ERR on error
 */
int  // Invoke a RPC Command OPS on a single or all User Planes
soup_rpc_invoke(hwspc_dev_t *dev, soup_rpc_cmd_t rpc_cmd, void *cmd_ctxt)
{
	soup_rc_t       rc          = SOUP_RC_OK_SUCC;
	soup_t          * soup      = HWSPC_DEV_SOUP(dev);
	soup_rpc_t      * rpc;
	soup_planeid_t  planeid;

	HWSPC_ASSERT(rpc_cmd < SOUP_RPC_CMD_MAX);

	if (SOUP_RPC_CMD_IS_S2H(rpc_cmd)) {
		planeid = SOUP_PLANEID_SYSTEM;
		rpc = &soup->rpc[planeid];
		rc += rpc->rpc_fn(rpc->rpc_obj, dev, rpc_cmd, cmd_ctxt);
	} else {
		// for (planeid = SOUP_PLANEID_MODEL; planeid < SOUP_PLANEID_MAX; planeid++)
		planeid = SOUP_PLANEID_MODEL;
		{
			rpc = &soup->rpc[planeid];
			rc += rpc->rpc_fn(rpc->rpc_obj, dev, rpc_cmd, cmd_ctxt);
		}
	}

	return rc;
}  /* soup_rpc_invoke() */

static void
soup_job_dump(soup_spc_t * spc, struct bcmstrbuf *b, int verbose)
{
	soup_work_t     * rqst_work     = SOUP_JOB_RQST_WORK(spc);
	soup_work_t     * resp_work     = SOUP_JOB_RESP_WORK(spc);
	// spc::job::curr
	HWSPC_BPRINT(b, "Job trans id %u cmd %u pend %u\n"
	             "\tcurr work %p port %p spc %p\n",
	             SOUP_JOB_CURR(spc, trans_id), SOUP_JOB_CURR(spc, trans_cmd),
	             SOUP_JOB_CURR(spc, trans_pend), SOUP_JOB_CURR(spc, work),
	             SOUP_JOB_CURR(spc, port), spc);
	// spc::job::rqst_work, vmsg
	HWSPC_BPRINT(b, "\t" SOUP_WORK_FMT "\n", SOUP_WORK_VAL(rqst_work));
	if ((verbose >= SOUPV) && (rqst_work->arg.vmsg != NULL)) {
		HWSPC_BPRINT(b, "\t+rqst_work_vmsg " SOUP_VMSG_FMT "\n",
		             SOUP_VMSG_VAL(rqst_work->arg.vmsg));
	}
	// soup::job::resp_work, vmsg
	HWSPC_BPRINT(b, "\t" SOUP_WORK_FMT "\n", SOUP_WORK_VAL(resp_work));
	if ((verbose >= SOUPVV) && (rqst_work->arg.vmsg != NULL)) {
		HWSPC_BPRINT(b, "\t+resp_work_vmsg " SOUP_VMSG_FMT "\n",
		             SOUP_VMSG_VAL(resp_work->arg.vmsg));
	}
}   /* soup_job_dump() */

static void
soup_vipc_dump(soup_t * soup, soup_vipc_t * vipc, struct bcmstrbuf *b, int verbose,
               const char * prefix)
{
	hwspc_ring_t    * vring         = &vipc->vring;
	// vipc, vipc::vring
	HWSPC_BPRINT(b, "\t%s " SOUP_VIPC_FMT "\n", prefix, SOUP_VIPC_VAL(vipc));
	hwspc_ring_dump(soup->dev, vring, b, "+ vipc::vring");
}   /* soup_vipc_dump() */

static void
soup_spc_dump(soup_t * soup, soup_spc_t * spc, struct bcmstrbuf *b, int verbose,
              const char * prefix)
{
	// spc preamble
	HWSPC_BPRINT(b, "\t%s " SOUP_SPC_FMT "\n", prefix, SOUP_SPC_VAL(spc));
	// vipc_rqst
	soup_vipc_dump(soup, &spc->vipc_rqst, b, verbose, "+ vipc_rqst");
	// vipc_rqst
	soup_vipc_dump(soup, &spc->vipc_resp, b, verbose, "+ vipc_resp");
	// spc::job (per-direction)
	soup_job_dump(spc, b, verbose);
}   /* soup_spc_dump() */

static INLINE void
soup_port_dump(soup_port_t * port, struct bcmstrbuf *b, int verbose)
{
	HWSPC_BPRINT(b, "\t" SOUP_PORT_FMT "\n", SOUP_PORT_VAL(port));
}   /* soup_port_dump() */

static void
soup_ports_dump(soup_t * soup, struct bcmstrbuf *b, int verbose)
{
	soup_portid_t   portid;
	soup_planeid_t  planeid;
	// ports preamble
	HWSPC_BPRINT(b, "\t ports[%u][%u]\n", SOUP_PORTID_MAX, SOUP_PLANEID_MAX);
	if (verbose >= SOUPVV)
	{
		for (portid = 0; portid < SOUP_PORTID_MAX; ++portid) {
			for (planeid = 0; planeid < SOUP_PLANEID_MAX; ++planeid) {
				soup_port_dump(&soup->ports[portid][planeid], b, verbose);
			}
		}
	}
}   /* soup_ports_dump() */

void
soup_dump(hwspc_dev_t * dev, struct bcmstrbuf *b, int verbose)
{
	soup_t      * soup;
	HWSPC_DEV_AUDIT(dev);
	soup    = HWSPC_DEV_SOUP(dev);
	if (soup->dev == NULL)
		return;

#if defined(SOUP_FRAMEWORK)
	// soup preamble
	HWSPC_BPRINT(b, SOUP_CVI_FMT " %p model_blk_enab 0x%08x wdog %p tick %u\n",
	             SOUP_CVI_VAL(SOUP_FRAMWORK, SOUP_FRAMEWORK_ADT_CODE),
	             soup, soup->model_blk_enab, soup->periodic, soup->wdog_tick);
	// soup::spc_in
	soup_spc_dump(soup, &soup->spc_in,  b, verbose, "+ spc_in :");
	// soup::spc_out
	soup_spc_dump(soup, &soup->spc_out, b, verbose, "+ spc_out:");
	// miscellaneous memories for vregs and vrings
	if (verbose >= SOUPVVV) {
		HWSPC_BPRINT(b, "SOUP vregs %p vrings_mem[%p %p %p %p]\n", soup->vregs,
		             SOUP_VRING_MEM(soup, 0), SOUP_VRING_MEM(soup, 1),
		             SOUP_VRING_MEM(soup, 2), SOUP_VRING_MEM(soup, 3));
	}
#else  /* ! SOUP_FRAMEWORK */
	HWSPC_BPRINT(b, SOUP_CVI_FMT " %p\n",
	             SOUP_CVI_VAL(SOUP_FRAMWORK, SOUP_FRAMEWORK_ADT_CODE), soup);
#endif /* ! SOUP_FRAMEWORK */

	if (verbose) {
		soup_ports_dump(soup,     b, verbose);
	}
}   /* soup_dump() */

/*
 * ----------------------------------------------------------------------------
 *
 * SOUP LAYOUT Section - Retain at end of soup_lib.c
 * `|
 *  |-- job
 *  |   |-- rqst_work   |-- resp_work
 *  |   |   |-- arg         |-- arg
 *  |   |   |-- elem_ix     |-- elem_ix
 *  |   |   `--*vring       `--*vring
 *  |   `-- curr
 *  |       |-- trans_id
 *  |       |-- trans_cmd
 *  |       |-- trans_pend
 *  |       |--*work
 *  |       |--*port
 *  |       `--*spc
 *  |-- model_blk_enab
 *  |-- ports[SOUP_PORTID_MAX][SOUP_PLANEID_MAX]
 *  |   |-- ops_fn
 *  |   |--*ops_obj
 *  |   |-- rc_accum
 *  |   |-- portid
 *  |   |-- planeid
 *  |   |-- block_id
 *  |   `-- trans_cmd
 *  |
 *  ~~~ SOUP_FRAMEWORK
 *  |--*periodic
 *  |-- spc_in                          |-- spc_out
 *  |   |-- work_pend                       |-- work_pend
 *  |   |-- work_kick                       |-- work_kick
 *  |   |--*worklet                         |--*worklet
 *  |   `-- vipc_rqst       vipc_resp       `-- vipc_rqst       vipc_resp
 *  |       |-- vring       |-- vring           |-- vring       |-- vring
 *  |       |-- vring_vregs |-- vring_vregs     |-- vring_vregs |-- vring_vregs
 *  |       |-- cons_cnt    |-- cons_cnt        |-- cons_cnt    |-- cons_cnt
 *  |       |-- trans_id    |-- trans_id        |-- trans_id    |-- trans_id
 *  |       `-- ring_num    `-- ring_num        `-- ring_num    `-- ring_num
 *  |-- wdog_tick
 *  |--*vregs
 *  |--*vrings_mems[ HWSPC_MSG_RING_NUM_MAX ]
 *  ~~~
 *  |
 *  |~~ system  <soup_system_t>     ~~~ SOUP_SYSTEM_BUILD
 *  |~~ model   <soup_model_t>      ~~~ SOUP_MODEL_BUILD
 *  |~~ audit   <soup_audit_t>      ~~~ SOUP_AUDIT_BUILD
 *  |~~ test    <soup_test_t>       ~~~ SOUP_TEST_BUILD
 *  |~~ umac    <soup_umax_t>       ~~~ SOUP_UMAC_BUILD
 *  |
 *  `--*dev     <hwspc_dev_t>
 *
 * ----------------------------------------------------------------------------
 */

#endif /* HWSPC_SOUP_BUILD */
