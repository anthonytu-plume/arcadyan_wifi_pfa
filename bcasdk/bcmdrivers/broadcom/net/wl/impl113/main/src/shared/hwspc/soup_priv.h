/*
 * ----------------------------------------------------------------------------
 *
 *  Filename: main/src/shared/soup_priv.h
 *
 *  SOUP (System of User Ports&Planes) Module private interface.
 *
 *  Defines a "struct soup" soup_t to represent the SOUP Module in a
 *      HW Assist Device Driver (e.g. hwspc_dev_t dev).
 *
 *  SOUP Module soup_t includes support for the NIC mode SPC_IN and SPC_OUT
 *  (soup_spc_t) interfaces. A SPC Interface includes a pair of
 *  virtual IPC rings (soup_vipc_t) for carrying request and response messages
 *  per SPC_{IN OUT} Interface.
 *
 *  SOUP MODULE uses a Framework of Virtual SPC_IN and SPC_OUT Interfaces using
 *  software to software VIPC rings instantiations.
 *    + Each VIPC instance references it's own Virtual Ring Registers.
 *    + A software replica of the HWSPC register are maintained by the SOUP
 *      Framework, with an ability to sync from virtual regs to physical regs.
 *
 *  SOUP Framework of Virtual SPC_IN and SPC_OUT Interfaces are needed when
 *  the SOUP behavioral model of the HW Assist block is required. When the
 *  SOUP_MODEL_BUILD is not enabled, the SOUP_FRAMEWORK is not essential (see
 *  Future Enhancements).
 *
 *  Future Enhancements:
 *    + SOUP Framework may be made an integral part of HWSPC device driver, to
 *      deliver Response messages to the UMAC Plane, even when MODEL AUDIT TEST
 *      Planes are not built. Single Job delivery scheme to sustain.
 *    + On platforms that do not have any HWSPC capability, SOUP design may be
 *      adapted for a direct SOUP::MODEL integration with NIC mode MsgBUF.
 *    + Alternatively the D3 facing MODEL block's PortOPS could be offloaded
 *      to the NtkPROC firmware.
 *      A NtkPROC Firmware based SPC VIPC would need to be instantiated, with
 *      four soup_vring_vregs_t in a physical memory that is accessible by
 *      both NIC mode wl.ko(soup) and NetPROC::Firmware.
 *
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

#ifndef _SOUP_PRIV_H
#define _SOUP_PRIV_H

struct periodic_info;
struct soup;

#ifdef ____cacheline_aligned
#define __soup_aligned          ____cacheline_aligned
#else
#define __soup_aligned
#endif

/*
 * ---------------------------------------------------------------------------
 *  Section: HWSPC SOUP PRIVATE Miscellaneous compile primitives and defines
 * ----------------------------------------------------------------------------
 */
//  SOUP Feature Build
#define SOUP_STATS_BUILD
#define SOUP_DEBUG_BUILD

/*
 * ----------------------------------------------------------------------------
 *  SOUP ADT CODE   :               Hex Notation CORE<%4x>.VER<%2x>.IMPL<%2x>
 * ----------------------------------------------------------------------------
 */
//  SOUP ADT Hex Notation           code[0x0000] ver[0x00] impl[0x00]
#define SOUP_ADT_CODE_NONE          (0x00000000)

#define SOUP_C(_cvi_)				((uint16) ((_cvi_) >> 16))
#define SOUP_V(_cvi_)				((uint8)  ((_cvi_) >>  8))
#define SOUP_I(_cvi_)				((uint8)  ((_cvi_) >>  0))

#define SOUP_ADT_CODE_DECL(_core_, _version_, _impl_) \
	(((_core_) << 16) + ((_version_) << 8) + ((_impl_) << 0))

#define SOUP_ADT_CODE(_adt_) \
	SOUP_ADT_CODE_DECL(SOUP_ ## _adt_ ##_CORE, \
		               SOUP_ ## _adt_ ##_VERSION, \
		               SOUP_ ## _adt_ ##_IMPL)

// SOUP ADT dot notation form       adt_name[code.version.impl]
#define SOUP_CVI_FMT                " %s[%4x.%2x.%2x]"
#define SOUP_CVI_VAL(_name_, _cvi_) \
	#_name_, SOUP_C(_cvi_), SOUP_V(_cvi_), SOUP_I(_cvi_)

#if defined(HWSPC_SOUP_BUILD)

/*
 * ----------------------------------------------------------------------------
 *  Section: HWSPC SOUP PRIVATE Typedefs
 * ----------------------------------------------------------------------------
 */

#if defined(SOUP_FRAMEWORK)

#define SOUP_FRAMEWORK_CORE         (0x0400) /* Current HWSPC 4.0 */
#define SOUP_FRAMEWORK_VERSION      (1)
#define SOUP_FRAMEWORK_IMPL         (0)
#define SOUP_FRAMEWORK_ADT_CODE     SOUP_ADT_CODE(FRAMEWORK)

// SOUP Framework ADTs for Virtual Registers and Virtual SPC Messaging Rings
#define SOUP_VREGS_BUILD                    // BUILD Virtual Registers
#define SOUP_VRING_BUILD                    // BUILD Virtual SPC MsgRING
#define SOUP_SPC_BUILD                      // BUILD Virtual SPC Framework
#define SOUP_WDOG_BUILD                     // BUILD WDOG PortOP worklet kicker
#define SOUP_JOB_BUILD                      // BUILD Request Response Job

#else   /* ! SOUP_FRAMEWORK */
#define SOUP_FRAMEWORK_ADT_CODE     SOUP_ADT_CODE_NONE
#endif  /* ! SOUP_FRAMEWORK */

#if defined(SOUP_WDOG_BUILD)
#define SOUP_WDOG_EXPR(expr)        expr
#else
#define SOUP_WDOG_EXPR(expr)        SOUP_NONE
#endif

/*
 * ----------------------------------------------------------------------------
 *
 *  wkbuff-compliant databuffer and hwspc offsets
 *
 *  +  WKB_OFFSET=[0B]
 *  +  TLM_OFFSET=i[256B] = [0B + wkbuff_t(256B)]
 *  +  HDRM_OFFSET=[320B] = [0B + wkbuff_t(256B) + fkbuff_t(64B)]
 *  +  PYLD_OFFSET=[832B] = [0B + wkbuff_t(256B) + fkbuff_t(64B) + hdrm[512B]]
 *
 *  Telemetry region carries a fkbuff_t at the minimum.
 *     - Downlink: On 3a interface, fkbuff and telemetry may exist. WLAN UMAC
 *       prepends PSMTxD+D11/SubFrame and does not occupy start of headroom
 *       where  telemetry information may reside on a per ldr or fragment db.
 *     - Uplink: No telemetry in WLAN UMAC and across RxCmpl.
 *       Entire hdrm region may be used for paired-rx-wkbuff.
 *       Host SoCs may track data_offset using 9bits, and paired-rx-wkbuff may
 *       not be viable on these SoCs.
 *
 *  NOTE: The information is only for reference. The actual offsets are defined in
 *        bcm_pkt_lengths.h/wkbuff.h files and are subject to change.
 * ----------------------------------------------------------------------------
 */

/*
 * ----------------------------------------------------------------------------
 *  SOUP ID Conversions.
 *      + Static IDs mapped to a SOUP Port
 *      + See mapping: HWSPC_######_ID = hwspc_trans_cmd = soup_portid
 * ----------------------------------------------------------------------------
 */

//  SOUP IDs soup_portid attributes: ring numbers, interface numbers, etc.
typedef struct soup_id
{
	uint8               hwspc_rqst_ring;    // HWSPC_[IN OUT]_S2H_RING_NUM
	uint8               hwspc_resp_ring;    // HWSPC_[IN OUT]_H2S_RING_NUM
	uint8               hwspc_msg_ring;     // hwspc_[in out]_msg_ring
	const char          * hwspc_block_str;  // HWSPC block's name
} soup_id_t;

//  SOUP ID Conversion Constant table, indexed by enum soup_portid
static const soup_id_t _soup_portids[ 1 + SOUP_PORTID_BLOCK_ID_TOT ] =
{
	{ ~0, ~0, ~0, HWSPC00 "BLKINV" }, // PortID = 0 is not a valid blk, a bug

	// 1. SPC_IN   blk1a  rph_alloc : DataBuffer [ingress] consumer
	{ HWSPC_IN_S2H_RING_NUM,    HWSPC_IN_H2S_RING_NUM,
	  hwspc_in_rqst_ring,       HWSPC1a "RPHGET" },

	// 2. SPC_OUT  blk1b  rph_free : DataBuffer [egress] producer
	{ HWSPC_OUT_S2H_RING_NUM,   HWSPC_OUT_H2S_RING_NUM,
	  hwspc_out_rqst_ring,      HWSPC1b "RPHPUT" },

	// 3. SPC_IN   blk2a  d11_recv : Uplink d11 [ingress] consumer
	{ HWSPC_IN_S2H_RING_NUM,    HWSPC_IN_H2S_RING_NUM,
	  hwspc_in_rqst_ring,       HWSPC2a "RXDATA" },

	// 4. SPC_OUT  blk2b  d3_send  : Uplink d3 [egress] producer
	{ HWSPC_OUT_S2H_RING_NUM,   HWSPC_OUT_H2S_RING_NUM,
	  hwspc_out_rqst_ring,      HWSPC2b "RXCPLE" },

	// 5. SPC_IN   blk3a  d3_recv  : Dnlink d3 [ingress] consumer
	{ HWSPC_IN_S2H_RING_NUM,    HWSPC_IN_H2S_RING_NUM,
	  hwspc_in_rqst_ring,       HWSPC3a "TXPOST" },

	// 6. SPC_OUT  blk3b  d11_send : Dnlink d11 [egress] producer
	{ HWSPC_OUT_S2H_RING_NUM,   HWSPC_OUT_H2S_RING_NUM,
	  hwspc_out_rqst_ring,      HWSPC3b "TXFIFO" },

	// 7. SPC_OUT  blk4b  d3_done  : Dnlink d3 [egress] recycle
	{ HWSPC_OUT_S2H_RING_NUM,   HWSPC_OUT_H2S_RING_NUM,
	  hwspc_out_rqst_ring,      HWSPC4b "TXCPLE" },

	// 8. SPC_OUT  blk2b  d3_send  : Uplink d3 [egress] producer
	{ HWSPC_OUT_S2H_RING_NUM,   HWSPC_OUT_H2S_RING_NUM,
	  hwspc_out_rqst_ring,      HWSPC2b "RCNCMT" },

	// 9. SPC_OUT  blk4b  d3_done  : Dnlink d3 [egress] recycle
	{ HWSPC_OUT_S2H_RING_NUM,   HWSPC_OUT_H2S_RING_NUM,
	  hwspc_out_rqst_ring,      HWSPC4b "TCNCMT" }

};  // _soup_ids[]

//  SOUP ID List of supported trans_cmd, as a 32bit map
#define SOUP_TRANS_CMD_SUPPORT \
	((1 << HWSPC_TRANS_CMD_RPHGET) | (1 << HWSPC_TRANS_CMD_RPHPUT) | \
	 (1 << HWSPC_TRANS_CMD_RXDATA) | (1 << HWSPC_TRANS_CMD_RXCPLE) | \
	 (1 << HWSPC_TRANS_CMD_TXPOST) | (1 << HWSPC_TRANS_CMD_TXFIFO) | \
	 (1 << HWSPC_TRANS_CMD_TXCPLE))

//  SOUP ID Convertors [HWSPC_#####_ID = hwspc_trans_cmd_t = soup_portid_t]

//  SOUP ID DATAPATH Transaction commands use values equivalent to HW Block ID
#define SOUP_PORTID_BLOCK_ID(_portid)           (_portid)
#define SOUP_BLOCK_ID_PORTID(_block_id)         (_block_id)

#define SOUP_PORTID_TRANS_CMD(_portid)          (_portid)
#define SOUP_TRANS_CMD_PORTID(_trans_cmd)       (_trans_cmd)

#define SOUP_BLOCK_ID_TRANS_CMD(_block_id)      (_block_id)
#define SOUP_TRANS_CMD_BLOCK_ID(_trans_cmd)     (_trans_cmd)

//  SOUP ID : soup_portid_t to hwspc_ring_num_t HWSPC_[IN OUT]_S2H_RING_NUM
#define SOUP_PORTID_RQST_RING(_portid) \
({  uint8 __hwspc_rqst_ring = SOUP_PORTID_IS_BLOCK_ID(_portid) ? \
	                 _soup_portids[_portid].hwspc_rqst_ring : ~0; \
	__hwspc_rqst_ring; \
})

//  SOUP ID : soup_portid_t to hwspc_ring_num_t HWSPC_[IN OUT]_H2S_RING_NUM
#define SOUP_PORTID_RESP_RING(_portid) \
({  uint8 __hwspc_resp_ring = SOUP_PORTID_IS_BLOCK_ID(_portid) ? \
	                 _soup_portids[_portid].hwspc_resp_ring : ~0; \
	__hwspc_resp_ring; \
})

//  SOUP ID : soup_portid_t to hwspc_msg_ring_t hwspc_[in out]_msg_ring
#define SOUP_PORTID_MSG_RING(_portid) \
({  uint8 __msg_ring = SOUP_PORTID_IS_BLOCK_ID(_portid) | \
	                 _soup_portids[_portid].hwspc_msg_ring : ~0; \
	__hwspc_msg_ring; \
})

#define SOUP_PORTID_BLOCK_STR(_portid) \
	SOUP_PORTID_IS_BLOCK_ID(_portid) \
	? _soup_portids[_portid].hwspc_block_str \
	: _soup_portids[0].hwspc_block_str \

#define SOUP_MODEL_BLK_ENAB(_soup) ((_soup)->model_blk_enab)

#define SOUP_MODEL_SET_BLK_ENAB(_soup, _block_id) \
	SOUP_MODEL_BLK_ENAB(_soup) |= (1 << (_block_id))
#define SOUP_MODEL_CLEAR_BLK_ENAB(_soup, _block_id) \
	SOUP_MODEL_BLK_ENAB(_soup) &= ~(1 << (_block_id))
#define SOUP_MODEL_IS_BLK_ENAB(_soup, _block_id) \
	(SOUP_MODEL_BLK_ENAB(_soup) & (1 << (_block_id)))

#define SOUP_MODEL_BLK_CFG(_soup) ((_soup)->model_blk_cfg)

#define SOUP_MODEL_SET_BLK_CFG(_soup, _block_id) \
	SOUP_MODEL_BLK_CFG(_soup) |= (1 << (_block_id))
#define SOUP_MODEL_CLEAR_BLK_CFG(_soup, _block_id) \
	SOUP_MODEL_BLK_CFG(_soup) &= ~(1 << (_block_id))
#define SOUP_MODEL_IS_BLK_CFG(_soup, _block_id) \
	(SOUP_MODEL_BLK_CFG(_soup) & (1 << (_block_id)))

/*
 * ----------------------------------------------------------------------------
 *  SOUP SYSTEM User Plane, for HWSPC Device Driver Integration
 * ----------------------------------------------------------------------------
 */
#if defined(SOUP_SYSTEM_BUILD)
#define SOUP_SYSTEM_EXPR(expr)  expr
#define SOUP_SYSTEM_CORE        (602)   /* upcoming release target */
#define SOUP_SYSTEM_VERSION     (1)
#define SOUP_SYSTEM_IMPL        (0)
#define SOUP_SYSTEM_ADT_CODE    SOUP_ADT_CODE(SYSTEM)   // 602.1.0 0x025a0100

typedef struct soup_system
{
	struct soup             * soup;
	uint32                  adt_code;
} soup_system_t;

#define SOUP_SYSTEM(_soup)           ((soup_system_t*) &((_soup)->system))
#define HWSPC_DEV_SOUP_SYSTEM(_dev)  (SOUP_SYSTEM(HWSPC_DEV_SOUP(_dev)))

#else   /* ! SOUP_SYSTEM_BUILD */
#error "SOUP requires SYSTEM User Plane in which Device Driver resides"
#define SOUP_SYSTEM_EXPR(expr)  SOUP_NONE
#define SOUP_SYSTEM_ADT_CODE    SOUP_ADT_CODE_NONE
#endif  /* ! SOUP_SYSTEM_BUILD */

/*
 * ----------------------------------------------------------------------------
 *  SOUP MODEL User Plane Section for HW Block MODEL
 * ----------------------------------------------------------------------------
 */
#if defined(SOUP_MODEL_BUILD)
#define SOUP_MODEL_EXPR(expr)   expr
#define SOUP_MODEL_CORE         (138)   /* current HWSPC Core revision */
#define SOUP_MODEL_VERSION      (1)
#define SOUP_MODEL_IMPL         (0)
#define SOUP_MODEL_ADT_CODE     SOUP_ADT_CODE(MODEL)    // 138.1.0 0x008x0100

typedef struct soup_model soup_model_t;

#define SOUP_MODEL_DEBUG        (1)

// Debug level 1: Enable warnings
#if (SOUP_MODEL_DEBUG >= 1)
#define MODEL_WARN(args)        SOUP_PRINT args
#define MODEL_DEBUG_EXPR(expr)  expr
#else  /* SOUP_MODEL_DEBUG < 1 */
#define MODEL_WARN(args)        SOUP_NOOP
#define MODEL_DEBUG_EXPR(expr)  SOUP_NONE
#endif /* SOUP_MODEL_DEBUG < 1 */

// Debug level 2: Enable Tracing, Virtual Register and Memory Accesses
#if (SOUP_MODEL_DEBUG >= 2)
#define MODEL_TRACE(args)       SOUP_PRINT args
#else  /* SOUP_MODEL_DEBUG < 2 */
#define MODEL_TRACE(args)       SOUP_NOOP
#endif /* SOUP_MODEL_DEBUG < 2 */

// Debug level 3: Verbose packet tracing
#if (SOUP_MODEL_DEBUG >= 3)
#define MODEL_FTRACE(blk)       SOUP_PRINT("WSPC %s %s\n", blk, __FUNCTION__)
#else  /* SOUP_MODEL_DEBUG < 3 */
#define MODEL_FTRACE(blk)       SOUP_NOOP
#endif /* SOUP_MODEL_DEBUG < 3 */

/*
 * ----------------------------------------------------------------------------
 *
 *  Model Design and Implementation Caveats:
 *  ----------------------------------------
 *
 *  SOUP Model instantiates a parallel virtual SPC Interface, to the HWSPC
 *  device managed physical SPC Interface, namely the:
 *      hwspc_dev_t (physical)              soup_t (virtual)
 *      hwspc_regs_t * regs                 soup_vregs_t * vregs
 *      hwspc_spc_t spc                     soup_spc_t spc_{in out}
 *      hwspc_ring_t {rqst resp}_ring[2]    soup_vipc_t vipc_{rqst resp}
 *
 *  Model must only use the SOUP provided Virtual Register space, syncing
 *  a block's ring rd/wr index with the virtual registers.
 *
 *  Model asserts the db layout specified in hwspc spc offset registers, once.
 *  Subsequently WKB_DB_PYLD_OFFSET constant is used in the blk2b model.
 *  Model must assert HWSC Core configuration for which it is implemented.
 *  e.g. hwspc_regs::src::hwspc_wkb_control.wkbuff_ptr_lo2
 *
 *  Memory Address Manipulation:
 *  ----------------------------
 *  Model must NOT use PKTNEXT(), PKTLINK() or osh, in blk behavioral model.
 *  Model must always use pv64_t C pointers, as noted in soup_model_rte_t .
 *
 *  See, [wkbuff.h]         PV64_WPTR(_pv64_t)
 *  see, [hwspc_soup.h]     SOUP Model Driver PVMAP Assist Helpers
 *      to_HW: __model_wkb_to_dev() : using PVMAP xlate V2P(), encode WKB_PTR
 *      to_SW: __model_wkb_to_cpu() : using PVMAP xlate P2V(), encode RAW_PTR
 *      to_HW: __model_buf_to_dev() : using PVMAP xlate V2P(), encode RAW_PTR
 *      to_SW: __model_buf_to_cpu() : using PVMAP xlate P2V(), encode RAW_PTR
 *
 *  Theory of Operation: ToO
 *  ------------------------
 *  Model sees HWSPC as a complex descriptor converter with assists like filter
 *  and organizing descriptors (wkb packet context PACKING) in list form (ldr
 *  and fte wkb FOLDING).
 *
 *  Model provides the iteration framework for use during SPC_IN or SPC_OUT
 *  request message processing. This framework uses a 3 stage control flow
 *  + model_spc_in_prepare( ) model_spc_in_iterate()  model_spc_in_wrapup7()
 *  + model_spc_out_prepare() model_spc_out_iterate() model_spc_out_wrapup7()
 *      PREPARE Stage:
 *      +        Setup Runtime Environment given SPC_IN or SPC_OUT Message
 *      ITERATE Stage
 *      +       Iterate over the Input descriptor ring (FIFO or LIST)
 *              Input[D3::TxPOST D11:RxFIFO]    WKB::PktLIST
 *      +       tuple wkb_ops::{rc wkb idx} , wkb_obs::{setup valid xlate}_fn
 *              fsm wkb_ops::rc[ WKB_{ELIGIBLE SDU_OVFL PDU_OVLW NEW_LIST} ]
 *                  pktlist algorithm: break chain, append fte, append ldr
 *      +       Ingress blocks test eligibility for PACK/FOLD
 *      +       Invoke the _blk##_wkb_ops_xlate()
 *              Actual ingress descriptor to egress descriptor conversion
 *              with HW assists, occurs in the per blk's xlate handler
 *      WRAPUP7 Stage (why 7? you ask - a cursory coffee chat humor)
 *      +       Commit the Egress Descriptor Ring's WR Index + PeerNOTIF(Host)
 *      +       Generate SPC_OP Response, Sync RespRING + DriverNOTIF
 *              Invoke a HWSPC Driver HostNOTIF passing the HWSPC BlockID
 *
 *  Each block specifies its private RTE, to include a struct model_ring as
 *  the first field to track the MsgBUF RING or LMAC FIFO's base, depth, and
 *  runtime ring indices.
 *
 *  Each block also specifies the necessary wkb_ops that get assigned to the
 *  model during the _{blk## xxcple}_port_ops_rqst()
 *
 *  Each block specifies a PortOPS that is registered with the SOUP framework
 *  The soup worklet, dispatches jobs by invoking the registered block PortOPS
 *  corresponding to the SPC request command. See _soup_job_dispatch()
 *
 *      _{blk## xxcple}_port_ops_rqst()
 *          __model_spc_in_prepare()        __model_spc_out_prepare()
 *
 *          __model_spc_in_iterate()        __model_spc_out_iterate()
 *              _blk##_wkb_ops_xlate()          _{blk## xxcple}_wkb_ops_xlate()
 *              _blk##_wkb_ops_setup()
 *              _blk##_wkb_ops_valid()
 *
 *          __model_spc_in_wrapup7()        __model_spc_out_wrapup7()
 *              hwspc_peer_notif()              hwspc_peer_notif()
 *              hwspc_driver_notif()            hwspc_driver_notif()
 *
 *  A system level Run Time Environment model_sys_t, and per block RTE is
 *  maintained within the model.
 *
 *  Model's generic algorithms references the per block's wkb_ops via the
 *  model::cur_blk. Every modelled block defines a model_fifo_t fifo. E.g.
 *  The model_fifo_t establishes polymorphism and serves as a shared object
 *  between the model framework and the per block implementation, which may
 *  extend the base model_fifo_t with additional state. e.g. a model_blk3a_t
 *  extends a model_fifo_t. This allow the model framework to generically
 *  implement consumer and producer algorithms for SPC_IN and SPC_OUT PortOPS.
 *
 *  Integration of Per-Block Model:
 *  +   Each HWSPC block specifies model_blk##_t with a model_fifo_t
 *      as the first field.
 *  +   Each HWSPC block implements     _blk##_wkb_ops_xlate()
 *  +   Ingress HWSPC blocks implement  _blk##_wkb_ops_setup()
 *                                      _blk##_wkb_ops_valid()
 *
 *  In the case of HWSPC MsgBUF Completion blocks, a common model_xxcple_t is
 *  used for both the Rx and Tx Completion blocks, to include the no-commit
 *  versions. i.e. model_xxcple_t replaces all model_blk{2b 2n 4b 4n}_t .
 *
 *  During __model_spc_out, the model::rte will be prepared from the rqst_vmsg
 *  with the lwkb_iter and fwkb_iter used in traversal of the wkb_ptr encoded
 *  pvmap addresses, and cummulative count of ldr and fte wkbs and data buffer
 *  seen during the iterations.
 *
 * ----------------------------------------------------------------------------
 */

//  Notify a peer that the egress FIFO's WR index or LD has been updated
#define HWSPC_PEER_NOTIF(_dev, _rqst_vmsg, _resp_vmsg, _wr_index) \
	hwspc_peer_notif((_dev), (_rqst_vmsg), (_resp_vmsg), (_wr_index))

//  Used by SOUP UMAC plane to avoid infinite loop (doesn't route through SOUP again)
#define HWSPC_RESP_HANDLER(_dev, _rqst_vmsg, _resp_vmsg) \
	hwspc_resp_handler((_dev), (_rqst_vmsg), (_resp_vmsg))

//  process pktlist from SPC response at EOT
#define HWSPC_RESP_EOT_HANDLER(_dev, _rqst_vmsg, _resp_vmsg) \
	hwspc_resp_eot_handler((_dev), (_rqst_vmsg), (_resp_vmsg))

/*
 * ----------------------------------------------------------------------------
 *
 *  WKB_OPS handlers defined per block to:
 *  +  XLATE between ingress/egress descriptors and a wkbuff_t
 *           Return code to bypass wkb extension list.
 *  +  SETUP a wkbuff_t at the start of a given data buffer [by ingress blk#a]
 *  +  VALID eligibility to proceed with packing into current wkb/fte, new wkb
 *           or break chain and prepare a new PktLIST.
 *
 *  Model invokes a Block's wkb_ops XLATE handler
 *  +   Producer Role : Given a lwkb or fwkb
 *      + blk2b blk4b : produce wkb::frag_num #xcple WI
 *      + blk3b       : produce wkb::frag_num of TxDMA descriptors
 *      + blk1b       : db_free wkb::frag_num of data buffers
 *  +   Consumer Role : Given a lwkb or fwkb
 *      + blk2a       : consume wkb::frag_num rxpost descriptors
 *      + blk3a       : consume wkb::frag_num txpost WI
 *      + blk1a       : consume wkb::frag_num rxpost WI
 *
 *  Model invokes an Ingress Block's wkb_ops SETUP handler to construct a
 *  wkbuff_t structure at the start of the data buffer encoded in the ingress
 *  FIFOs descriptor, given the rd_index.
 *
 * ----------------------------------------------------------------------------
 */

/*
 * ----------------------------------------------------------------------------
 *  Per block's WKB_OPS handlers.
 *  Model framework must not be aware of per block's fifo descriptor layout.
 * ----------------------------------------------------------------------------
 */

typedef enum model_wkb_ops_rc
{
	WKB_OPS_OK   = 0,
                                            // used by wkb_ops::valid
	WKB_ELIGIBLE = 0,                       // candidate for PACK to cur_wkb
	WKB_SDU_OVFL = 1,                       // need new FTE (i.e. fte_wkb)
	WKB_PDU_OVFL = 2,                       // Need new PDU (i.e. ldr_wkb)
	WKB_NEW_LIST = 3,                       // need new PktLIST
	WKB_OPS_STOP = 4,                       // Stop ops on cur rqst
	WKB_OPS_MAX

} model_wkb_ops_rc_t;

typedef void (* model_wkb_ops_fn_t)(soup_model_t * model);

typedef struct model_wkb_ops_tbl        // table of wkb_ops functions
{
	model_wkb_ops_fn_t      xlate_fn;       // translation to/from wkb
	model_wkb_ops_fn_t      setup_fn;       // setup destination PktLIST
	model_wkb_ops_fn_t      valid_fn;       // PktLIST FOLD/PACK eligibility
	model_wkb_ops_fn_t      print_fn;       // print blk##::fifo extension
} model_wkb_ops_tbl_t;

struct model_wkb_ops
{
	pv64_t                  wkb;            // current wkb in PktLIST
	uint16                  idx;            // cur descriptor index in fifo
	model_wkb_ops_rc_t      rc;             // wkb_ops function return code
	model_wkb_ops_tbl_t     * cur_tbl;
	model_wkb_ops_tbl_t     blk_tbl[HWSPC_TRANS_CMD_MAX]; // 8 blks, 10 cmds
} __soup_aligned;   // aligned to cacheline

typedef struct model_wkb_ops model_wkb_ops_t;

/*
 * ----------------------------------------------------------------------------
 *  Per block's (ingress or egress) fifo run time environment
 * ----------------------------------------------------------------------------
 */
typedef struct model_fifo
{
	bcm_ring_t              index;          // index {write:int read:int}
	void                    * elem;         // ring element at index
	pv64_t                  base;           // ingress or egress FIFO base
	union {
		uint32          * host_index_addr;   // Opaque pointer for Host Index Address
		uint32          * host_wridx_addr;   // Host Write Index Address (D2H ring)
		uint32          * host_rdidx_addr;   // Host Read Index Address (H2D ring)
	};
	uint16                  depth;          // SPC MsgRING depth
	uint16                  id;             // by identifier or index
} model_fifo_t;
typedef model_fifo_t model_blk_t;           // containerof fifo, see cur_blk

/*
 * ----------------------------------------------------------------------------
 *  Model System Pending State from previous SPC_IN iteration
 * ----------------------------------------------------------------------------
 */
/*
 * SPC formation from previous SPC_IN iteration continues when a partial SPC
 * (AMSDU no LAST sub-frame yet) exhausts the SPC_IN sdu_value budget.
 * The partial LDR WKB is saved and will be used in next SPC_IN request
 * for the same FIFO core.
 *
 * NOTE: pdu_db_cnt is USED as a flag to indicate if a partial SPC is pending.
 */
 typedef struct model_spc_pend
 {
	 pv64_t                  ldr_wkb;        // partial formed LDR WKB
	 pv64_t                  fte_wkb;        // partial formed FTE WKB
	 uint8                   frag_ix;        // iter_frag_ix of cur_wkb saved at detach time
	 uint8                   pdu_db_cnt;     // sub-frames packed into LDR+FTE WKBs so far
	 uint16                  lwkb_pyld_tot;  // payload total accumulated in partial SPC
	                                         // (0 == none pending)
 } model_spc_pend_t;

/*
 * ----------------------------------------------------------------------------
 *  SPC IPC: XX[IN OUT] RESPONSE Message Ring Run Time Environment
 * ----------------------------------------------------------------------------
 */
typedef struct model_resp
{
	model_fifo_t            fifo;           // SPC Ring RTE

	soup_vring_vregs_t      * vring_vregs;  // {rd_idx:r32 wr_idx:r32}
	soup_vring_t            * vring;        // Virtual SPC_XX Response Ring
} model_resp_t;

/*
 * ----------------------------------------------------------------------------
 *  HWSPC blk1a RxPOST msgbuf ring work item consumer run time environment
 * ----------------------------------------------------------------------------
 */
typedef struct model_blk1a // D3 MsgBUF Block RxPOST ring RTE
{
	model_fifo_t            rxpsrc_fifo;    // RxP SRC ring in DDR
	model_fifo_t            rxpdest_fifo;   // RxP DEST ring in AXI memory
} model_blk1a_t;

/*
 * ----------------------------------------------------------------------------
 *  D11 MAC RxFILL run time environment
 * ----------------------------------------------------------------------------
 */
typedef struct model_rxfill_core // D11 MAC SplitRx Mode RTE
{
	model_fifo_t            d0_fifo;        // RxFIFO-0 (dot3 + Payload) context
	model_fifo_t            d1_fifo;        // RxFIFO-1 (dot11) context
	model_fifo_t            d11b_fifo;      // D11 BDEST ring - RPH workitem posted to RxFIFOs

	uint16                  threshold;       // min descriptors to be filled
	soup_rx_vregs_t         * rx_vregs;     // RX register space for each core
} model_rxfill_core_t;

typedef struct model_rxfill // HWSPC Rx Cores (!MLO, MAP, AAP1, APP2) RTE
{
	uint16                  active_cores_bm;  // bitmap of activer RxCores
	uint16                  d11b_offset;      // RxFIFO-1 buffer offset from databuf start
	uint16                  d11b_length;      // RxFIFO-1 buffer length

	model_rxfill_core_t     core[HWSPC_RX_CORES_MAX_HW]; // 4 Cores: NON-MLO, MAP, AAP0, AAP1

} model_rxfill_t;

typedef struct model_blk1b // D11 MAC RxFILL RTE
{
	bool                    inited;
	model_rxfill_t          rxfill;

} model_blk1b_t;

/*
 * ----------------------------------------------------------------------------
 *  HWSPC blk2a RxDATA- D11 RxFIFO work item consumer run time environment
 * ----------------------------------------------------------------------------
 */

typedef struct model_blk2a // D11 MAC RxDATA RTE
{
	model_fifo_t            fifo;           // cur d11bdest ring context
	model_spc_pend_t        spc_pend[HWSPC_RX_CORES_MAX_HW];
	uint8                   core;           // cur fill core id
	uint8                   d3_offset;      // Data offset of RxFIFO-0 buffer (HDR CONV)
	bool                    partial_spc;    // last xlated frame is AMSDU FIRST/INTERMEDIATE

	union {
		uint32              ineligible;
		struct {
			uint32          no_hconv   : 1; // d11rxhdr_t::HdrConvSt
			uint32          inv_len    : 1; // d11rxhdr_t::RxFrameSize
			uint32          amsdu      : 1; // Invalid AMSDU state machine

			uint32          tbl_ovfl   : 1; // xwkb::frag table overflow
			uint32          sdu_ovfl   : 1; // ldr_wkb::next list overflow
			uint32          pdu_ovfl   : 1; // head_wkb::link list overflow
			uint32          reserved   : 26;
		} inv;
	};
} model_blk2a_t;

/*
 * ----------------------------------------------------------------------------
 *  Model blk3a TxPOST Flow Ring run-time environment
 *  See [hwspc_defs.h] hwspc_in_rqst_d3_txpost_t
 *      |   pdu_value       fold_max     : max lwkb to fold into pktlist
 *      |   sdu_value       dbuf_max     : max number of wi to consume
 *      |   max_pdu_len     pack_pyld_max: lwkb packing bound by total frag len
 *      |   max_sdu_num     pack_frag_max: lwkb packing bound by total frag cnt
 *      `   ifid            test_ifid    : xlate equality test assist
 *
 *  See [hwspc_regs.h] hwspc_txpost_regs_t
 *      |   assist_etype_match1           filter:etype1
 *      |   assist_etype_match2           filter:etype2
 *      `   pyld_min_len_reg              filter:pyld_min
 *
 * ----------------------------------------------------------------------------
 */
#define MODEL_BLK3A_ASSIST_EN_BZERO_SIZE    /* exclude Linux extension */  \
	                            (sizeof(wkbuff_t) - WKB_EXTNLX_BYTES)

/*
 * ----------------------------------------------------------------------------
 *  HWSPC blk3a TxPOST flow ring work item consumer run time environment
 *
 *  blk3a wkb_ops callbacks
 *  |   void _blk3a_wkb_ops_xlate(soup_model_t *model)
 *  |   void _blk3a_wkb_ops_setup(soup_model_t *model)
 *  `   void _blk3a_wkb_ops_valid(soup_model_t *model)
 * ----------------------------------------------------------------------------
 */
typedef struct model_blk3a // Ingress flow ring xlate to Egress wkb PktLIST
{
	model_fifo_t            fifo;           // flowring context
	wkbuff_t                * dst_wkb;      // validated wkb at fifo:index:read
	uint16                  src_idx;        // fifo:index:read
	                                        // blk3a filter configuration(s)
	uint16                  pyld_min;       // runt 802.3 frame detection

	uint16                  etype1;         // HWSPC_ASSIST_EN_ETYPE match1
	uint16                  etype2;         // HWSPC_ASSIST_EN_ETYPE match2
	uint16                  etype3;         // HWSPC_ASSIST_EN_ETYPE match3
	uint16                  etype4;         // HWSPC_ASSIST_EN_ETYPE match4

	union {
		uint32              ineligible;
		struct {
			uint32          db_id      : 1; // data_buf_id ~ BCM_PKTID_INVALID
			uint32          ifid       : 1; // wi::ifid ~ rqst_vmsg::ifid
			uint32          pyld_min   : 1; // wi::data_pyld_len min runt frame
			uint32          etype      : 1; // wi::eth_type match

			uint32          tbl_ovfl   : 1; // xwkb::frag table overflow
			uint32          sdu_ovfl   : 1; // ldr_wkb::next list overflow
			uint32          pdu_ovfl   : 1; // head_wkb::link list overflow
			uint32          reserved25 : 25;
		} inv;
	};
} model_blk3a_t;

/*
 * ----------------------------------------------------------------------------
 *  HWSPC blk3b TxFIFO decriptor programming run time environment
 *
 *  blk3b wkb_ops callbacks :
 *  |   void _blk3b_wkb_ops_xlate(soup_model_t *model)
 * ----------------------------------------------------------------------------
 */
typedef struct model_blk3b // Ingress wkb PktLIST xlate to Egress PKT/AQM FIFO
{
	model_fifo_t            pkt_fifo;           // Cur PKT FIFO context
	pv64_t                  pkt_fifo_base;      // Cur PKT FIFO base physical address

	model_fifo_t            aqm_fifo;           // Cur AQM FIFO context
	pv64_t                  aqm_fifo_base;      // Cur AQM FIFO base physical address

	uint32                  elem_sz;            // Size of PKT/AQM FIFO descriptor size
	uint16                  tsoHdrSize;
	bool                    aqm_desc_wrap;      // AQM FIFO index wraparound

	struct
	{ // Cached LDR WKB flags
		uint16              sof_idx;        // Descriptor index of Start-of-Frame MSDU
		uint32              ctrl1;
		uint32              ctrl2;
	} pkt_fifo_cache;

#if defined(HWSPC_TXFIFO_BUILD)
	hwspc_txfifo_fifoctx_t  * axi_fifoctx;      // Cur FIFO CTX in AXI memory
#endif /* HWSPC_TXFIFO_BUILD */
	// AXI memory base address for PKT/AQM FIFO context
	hwspc_mem_addr_t        axi_mem_txfifo_ctx_addr;

} model_blk3b_t;

/*
 * ----------------------------------------------------------------------------
 *
 *  HWSPC Completion engines blocks:
 *      +   blk2b, blk4b : default commit versions
 *      +   blk2n, blk4n: no-commit versions of blk2b and blk4b respectively
 *
 *  Model CPLE invokes a HWSPC Device Driver Software Doorbell to the peer
 *  MsgBUF CPLE Ring consumer. Ringing of a doorbell entails:
 *      +   WR Index update, and,
 *      +   notification (as an interrupt to NtkPROC or schedule a thread).
 *  See [hwspc_d3.c] hwspc_soft_doorbell(dev, cpl_ringid, wr_v16)
 *      RDB hwspc_cpl_cpl_ring0 is txcple
 *      RDB hwspc_cpl_cpl_ring1 is rxcple
 *      PS. cpl_ring2 to cpl_ring4 are not implemented.
 *
 *  SPC_OUT RqstMSG fifo_wi_index identifies the MsgBUF CpleRing WR index.
 * ----------------------------------------------------------------------------
 */

#define MODEL_IS_RXCPLE(_model) \
	((_model)->cur_blk == (void*)(&((_model)->rxcple)))

#define MODEL_IS_TXCPLE(_model) \
	((_model)->cur_blk == (void*)(&((_model)->txcple)))

/*
 * ----------------------------------------------------------------------------
 *  MsgBUF Completion Ring Run Time Environment
 * ----------------------------------------------------------------------------
 */
typedef struct model_cple                   // D3 MsgBUF Block #[t r]xcple RTE
{
	model_fifo_t            fifo;           // MsgRing
	                                        // fifo.index.read is don't care
} model_cple_t;

#define MODEL_CPLE(_model)      ((model_cple_t*)((_model)->cur_fifo))

/*
 * ----------------------------------------------------------------------------
 *  Model System Run Time Environment: pktlist finite state automata.
 * ----------------------------------------------------------------------------
 */
struct model_sys            // All pointers are 64b VirtADDR (raw C pointer)
{
	pv64_t                  list_head_wkb;  // PktLIST head wkb
	pv64_t                  list_tail_wkb;  // PktLIST tail wkb

	pv64_t                  iter_ldr_wkb;   // iterate over ldr_wkb::link
	pv64_t                  iter_fte_wkb;   // iterate over fte_wkb::next
	pv64_t                * iter_cur_wkb;   // current wkb, maybe ldr or fte
	pv64_t                  prev_ldr_wkb;   // LDR WKB of previous fully formed SPC

	uint8                   iter_frag_ix;   // iterate into wkb::frag_##[]
	uint8                   pdu_db_cnt;     // count of sdus in pdu
	uint16                  rqst_pdu_cnt;   // PDU count from rqst_vmsg
	uint16                  list_db_cnt;    // count sdus in PktLIST

	uint16                  ldr_wkb_cnt;    // count ldr wkbs in PktLIST
	uint16                  fte_wkb_cnt;    // count fte wkbs in PktLIST

	uint16                  rqst_iter_cnt;   // count of sdus consumed for rqst

	uint16                  lwkb_pyld_tot;  // octets accumulated in ldr wkb
	uint16                  fwkb_pyld_tot;  // octets accumulated in fte wkb

	uint32                  list_pyld_tot;  // octets accumulated in list

	union {
		uint64              fsm_arg64;
		struct {                            // iterator state machine
			uint8           s_prepare : 1;  //   preparing rte
			uint8           s_iterate : 1;  //   iterating over ingress
			uint8           s_convert : 1;  //   xlate: convert src to dst desc
			uint8           s_wrapup7 : 1;  //   notifying peer and/or driver
			uint8           s_inspect : 1;  //   inspect PktLIST eligibility
			uint8           s_machine : 3;  //   unused state machine flags
			                                // rte algorithm selector
			uint8           is_spc_in : 1;  //   is spc_in or spc_out ipc
			uint8           is_rxcple : 1;  //   is rx or tx completion engine
			uint8           is_commit : 1;  //   needs FIFO idx commit w/ notif
			uint8           is_unused : 5;  //   unused algorithm flag/toggle

			uint16          arg16;          // 16bit argument
			uint32          arg32;          // 32bit argument
		} fsm;
	};
} __soup_aligned;   // aligned to cacheline

typedef struct model_sys    model_sys_t;    // 64B on AArch64

#if (SOUP_MODEL_DEBUG >= 2)
#define SYS_FSM_BGN(_sys, __state__)    ((_sys)->fsm.__state__ = 1)
#define SYS_FSM_END(_sys, __state__)    ((_sys)->fsm.__state__ = 0)
#else  /* SOUP_MODEL_DEBUG < 2 */
#define SYS_FSM_BGN(_sys, _state)       SOUP_NOOP
#define SYS_FSM_END(_sys, _state)       SOUP_NOOP
#endif /* SOUP_MODEL_DEBUG < 2 */

#define _MODEL_WKB_OPS_RC(_model)        ((_model)->sys.fsm.wkb_ops_rc)

/*
 * ----------------------------------------------------------------------------
 *  SOUP Model Run Time Environment
 * ----------------------------------------------------------------------------
 */
struct soup_model
{
	model_sys_t             sys;            // System RTE

	model_wkb_ops_t         wkb_ops;        // Block's wkb_ops_[xlate setup]

	pvmap_t                 * pvmap;        // PVMAP
	uint32                  pcie_dma_h32;   // PCIE Address extension 63rd bit

	union {                                 // Blocks have fifo as 1st field
		model_fifo_t        * cur_fifo;     // pointer to blk##_t::fifo##
		model_blk_t         * cur_blk;      // pointer to blk##_t::fifo##
	};
	model_spc_pend_t        * spc_pend;     // partial SPC state saved

	model_blk1a_t           blk1a;          // blk1a: RxPost Ring RTE
	model_blk1b_t           blk1b;          // blk1b: RxFill RxFIFO producer RTE
	model_blk2a_t           blk2a;          // blk2a: RxData RxFIFO consume  RTE
	model_cple_t            rxcple;         // Model blk2b, blk2n: CpleRing RTE
	model_blk3a_t           blk3a;          // blk3a: TxPost Flow Ring RTE
	model_blk3b_t           blk3b;          // blk3b: TxFIFO: PKT/AQM decriptor RTE
	model_cple_t            txcple;         // Model blk4b, blk4n: CpleRing RTE

	hwspc_message_t         * rqst_vmsg;    // Request  VMsg RTE
	hwspc_message_t         * resp_vmsg;    // Response VMsg RTE
	model_resp_t            * cur_resp;     // Current spc_[in out] response
	model_resp_t            spc_in_resp;    // Model blk#a in_resp : VRing RTE
	model_resp_t            spc_out_resp;   // Model blk#b out_resp: VRing RTE

	hwspc_regs_t            * vregs;        // VRegs in DDR  RTE
	hwspc_mem_addr_t        vaxi_mem;       // Virtual AXI memory in DDR  RTE
	struct soup             * soup;         // Soup framework - pvmap

	uint32                  adt_code;       // Soup Model ADT Code
} __soup_aligned;   // aligned to cacheline

#define MODEL_PVMAP(_model)         SOUP_PVMAP((_model)->soup)
#define MODEL_DEV(_model)           SOUP_DEV((_model)->soup)

#define SOUP_MODEL(_soup)           ((soup_model_t*) &((_soup)->model))
#define HWSPC_DEV_SOUP_MODEL(_dev)  (SOUP_MODEL(HWSPC_DEV_SOUP(_dev)))

#else   /* ! SOUP_MODEL_BUILD */
#define SOUP_MODEL_EXPR(expr)   SOUP_NONE
#define SOUP_MODEL_ADT_CODE     SOUP_ADT_CODE_NONE
#endif  /* ! SOUP_MODEL_BUILD */

/*
 * ----------------------------------------------------------------------------
 *  SOUP AUDIT User Plane Section HW SPC Interface Audit
 * ----------------------------------------------------------------------------
 */
#if defined(SOUP_AUDIT_BUILD)
#define SOUP_AUDIT_EXPR(expr)   expr
#define SOUP_AUDIT_CORE         (602)   /* upcoming release target */
#define SOUP_AUDIT_VERSION      (1)
#define SOUP_AUDIT_IMPL         (0)
#define SOUP_AUDIT_ADT_CODE     SOUP_ADT_CODE(AUDIT)    // 602.1.0 0x025a0100

typedef struct soup_audit
{
	struct hwspc_dev  * dev;
	struct soup       * soup;
	uint32              adt_code;
} soup_audit_t;
#define SOUP_AUDIT(_soup)           ((soup_audit_t*) &((_soup)->audit))
#define HWSPC_DEV_SOUP_AUDIT(_dev)  (SOUP_AUDIT(HWSPC_DEV_SOUP(_dev)))

#else   /* ! SOUP_AUDIT_BUILD */
#define SOUP_AUDIT_EXPR(expr)   SOUP_NONE
#define SOUP_AUDIT_ADT_CODE     SOUP_ADT_CODE_NONE
#endif  /* ! SOUP_AUDIT_BUILD */

/*
 * ----------------------------------------------------------------------------
 *  SOUP TEST User Plane Section
 *  Pre-Silicon Test and DVV activities
 * ----------------------------------------------------------------------------
 */
#if defined(SOUP_TEST_BUILD)
#define SOUP_TEST_EXPR(expr)    expr
#define SOUP_TEST_CORE          (138)   /* current HWSPC Core revision */
#define SOUP_TEST_VERSION       (1)
#define SOUP_TEST_IMPL          (0)
#define SOUP_TEST_ADT_CODE      SOUP_ADT_CODE(TEST)     // 138.1.0 0x008x0100

typedef struct soup_test
{
	struct soup       * soup;
	uint32              adt_code;
} soup_test_t;

#define SOUP_TEST(_soup)            ((soup_test_t*) &((_soup)->test))
#define HWSPC_DEV_SOUP_TEST(_dev)   (SOUP_TEST(HWSPC_DEV_SOUP(_dev)))

#else   /* ! SOUP_TEST_BUILD */
#define SOUP_TEST_EXPR(expr)    SOUP_NONE
#define SOUP_TEST_ADT_CODE      SOUP_ADT_CODE_NONE
#endif  /* ! SOUP_TEST_BUILD */

/*
 * ----------------------------------------------------------------------------
 *  SOUP UMAC User Plane Section
 *  WLAN UpperMAC Protocol Stack Integration
 * ----------------------------------------------------------------------------
 */
#if defined(SOUP_UMAC_BUILD)
#define SOUP_UMAC_EXPR(expr)    expr
#define SOUP_UMAC_CORE          (602)   /* upcoming release target */
#define SOUP_UMAC_VERSION       (1)
#define SOUP_UMAC_IMPL          (0)
#define SOUP_UMAC_ADT_CODE      SOUP_ADT_CODE(UMAC)     // 602.1.0 0x025a0100

struct wlc_info;            // Forward declaration
struct soup_umac
{
	struct wlc_info   * wlc;
	uint32              adt_code;
} __soup_aligned;               // aligned to cacheline

typedef struct soup_umac soup_umac_t;

#define SOUP_UMAC(_soup)            ((soup_umac_t*) &((_soup)->umac))
#define HWSPC_DEV_SOUP_UMAC(_dev)   (SOUP_UMAC(HWSPC_DEV_SOUP(_dev)))
#define HWSPC_DEV_WLC(_dev)         ((_dev)->wlc)

#else   /* ! SOUP_UMAC_BUILD */
#define SOUP_UMAC_EXPR(expr)    SOUP_NONE
#define SOUP_UMAC_ADT_CODE      SOUP_ADT_CODE_NONE
#endif  /* ! SOUP_UMAC_BUILD */

/*
 * ----------------------------------------------------------------------------
 *  SOUP ACCESSORS Macros Section
 * ----------------------------------------------------------------------------
 */

//  SOUP ACCESSOR Module:           PVMAP
#define SOUP_PVMAP(_soup)           (&((_soup)->pvmap))
#define SOUP_DEV(_soup)             (((_soup)->dev))

//  SOUP ACCESSOR Module:           PortOPS
#define SOUP_PORT(_soup, _portid, _planeid) \
	              (&((_soup)->ports[_portid][_planeid]))

//  SOUP ACCESSOR Framework:        Job, per SPC_IN/SPC_OUT direction
#define SOUP_JOB(_spc)              (&((_spc)->job))
#define SOUP_JOB_RQST_WORK(_spc)    (&(SOUP_JOB(_spc)->rqst_work))
#define SOUP_JOB_RESP_WORK(_spc)    (&(SOUP_JOB(_spc)->resp_work))
//                                  Job::curr::[work port]
#define SOUP_JOB_CURR(_spc, _OBJ_)  (SOUP_JOB(_spc)->curr. _OBJ_)

//  SOUP ACCESSOR Framework:        Virtual SPC
//          by symbol name
#define SOUP_SPC_IN(_soup)              (&((_soup)->spc_in))
#define SOUP_SPC_IN_VIPC_RQST(_soup)    (&(SOUP_SPC_IN(_soup)->vipc_rqst))
#define SOUP_SPC_IN_VIPC_RESP(_soup)    (&(SOUP_SPC_IN(_soup)->vipc_resp))

#define SOUP_SPC_OUT(_soup)             (&((_soup)->spc_out))
#define SOUP_SPC_OUT_VIPC_RQST(_soup)   (&(SOUP_SPC_OUT(_soup)->vipc_rqst))
#define SOUP_SPC_OUT_VIPC_RESP(_soup)   (&(SOUP_SPC_OUT(_soup)->vipc_resp))

//          by hwspc_msg_ring_t (in or out) independent of rqst or resp
#define SOUP_SPC(_soup, _msg_ring) \
({ \
	soup_spc_t * __soup_spc; \
	__soup_spc = ((_msg_ring) == hwspc_in_rqst_ring) ? \
	             SOUP_SPC_IN(_soup) : SOUP_SPC_OUT(_soup); \
	__soup_spc; \
})

//  SOUP ACCESSOR Framework:        Virtual IPC
//          by hwspc_msg_ring_t
#define SOUP_VIPC_RQST(_soup, _msg_ring) \
({ \
	soup_vipc_t * __soup_vipc; \
	soup_spc_t * __soup_spc_ref = SOUP_SPC((_soup), (_msg_ring)); \
	__soup_vipc = &((__soup_spc_ref)->vipc_rqst); \
	__soup_vipc; \
})
#define SOUP_VIPC_RESP(_soup, _msg_ring) \
({ \
	soup_vipc_t * __soup_vipc; \
	soup_spc_t * __soup_spc_ref = SOUP_SPC((_soup), (_msg_ring)); \
	__soup_vipc = &((__soup_spc_ref)->vipc_resp); \
	__soup_vipc; \
})

#define SOUP_SPC_VIPC(_soup, _soup_spc, MSGTYPE) \
({ \
	soup_vipc_t * __soup_vipc; \
	__soup_vipc = &((_soup_spc)->vipc_ ## MSGTYPE); \
	__soup_vipc; \
})

//  SOUP ACCESSOR Framework:        Virtual Registers
#define SOUP_VREGS(_soup)           ((_soup)->vregs)

//  SOUP ACCESSOR Framework:        Virtual Rings' Memories

#define SOUP_VRING_MEM(_soup, _vring_num) ((_soup)->vrings_mems[(_vring_num)])

// SOUP ACCESSOR Framework:        Virtual AXI memory
#define SOUP_VAXI_MEM(_soup)        ((_soup)->vaxi_mem)

//  SOUP ITERATOR Port:

//  SOUP ITERATOR Plane:
//      FOREACH_SOUP_PORT_IN_PLANES setup soup_port_t * port
//          _planeid_iter[FIRST .. LAST]
//          soup_port_t * port = soup->ports[portid][_planeid_iter]
//
#define FOREACH_SOUP_PORT_IN_PLANES(_soup, _port, _portid, \
		_planeid_iter, FIRST, LAST) \
	for (((_planeid_iter) =  SOUP_PLANEID_ ## FIRST); \
		(((_planeid_iter) <= SOUP_PLANEID_ ## LAST) && \
		 ((_port) = SOUP_PORT((_soup), (_portid), (_planeid_iter)))); \
		++(_planeid_iter))

//  SOUP HELPER Macros:

/*  u8 trans_cmd[ invalid=1b1 need_resp=1b0 trans_cmd=6b111111 ] = 0xBF */
#define SOUP_TRANS_CMD_BAD          (0xBF) // 1b1 1b0 6b111111

#define SOUP_JOB_RESET(_spc) \
({ \
	/* SOUP_JOB_CURR((_spc), trans_id) = 0; */ \
	/* SOUP_JOB_CURR((_spc), trans_cmd) = SOUP_TRANS_CMD_BAD; */ \
	/* SOUP_JOB_CURR((_spc), trans_pend) =    0; */ \
	SOUP_JOB_CURR((_spc), work)    = (soup_work_t*)NULL; \
	/* SOUP_JOB_CURR((_spc), port) = (soup_port_t*)NULL; */ \
})

#define SOUP_WORK_RESET(_soup, _work) \
({ \
	/* (_work)->arg.vmsg  = (soup_vmsg_t*)NULL; */ \
	/* (_work)->elem_ix   = HWSPC_INVALID;      */ \
	(_work)->vring        = (soup_vring_t*)NULL; \
})

// Checked per SPC direction, so soup_spc_ring_drain() can proceed when
// re-entered for the other direction.
#if defined(SOUP_DEBUG_BUILD)
#define SOUP_JOB_IN_PROGRESS(_spc) \
	((SOUP_JOB_CURR((_spc), work)  == SOUP_JOB_RQST_WORK(_spc)) || \
	 (SOUP_JOB_CURR((_spc), work)  == SOUP_JOB_RESP_WORK(_spc)))
#else  /* ! SOUP_DEBUG_BUILD */
#define SOUP_JOB_IN_PROGRESS(_spc) \
	(SOUP_JOB_CURR((_spc), work)   != (soup_work_t*)NULL)
#endif /* ! SOUP_DEBUG_BUILD */

/*
 * ----------------------------------------------------------------------------
 *  HWSPC Device Driver ACCESSORS Section
 * ----------------------------------------------------------------------------
 */
#define HWSPC_DEV_SOUP(_dev)        (&((_dev)->soup))

#define HWSPC_DEV_SOUP_PORT(_ev, _portid, _planeid) \
	        (SOUP_PORT(HWSPC_DEV_SOUP(_dev), (_portid), (_planeid)))
#define HWSPC_DEV_SOUP_SPC_IN(_dev) \
	        (SOUP_SPC_IN(HWSPC_DEV_SOUP(_dev)))
#define HWSPC_DEV_SOUP_SPC_IN_RQST(_dev) \
	        (SOUP_SPC_IN_RQST(HWSPC_DEV_SOUP(_dev)))
#define HWSPC_DEV_SOUP_SPC_IN_RESP(_dev) \
	        (SOUP_SPC_IN_RESP(HWSPC_DEV_SOUP(_dev)))
#define HWSPC_DEV_SOUP_SPC_OUT(_dev) \
	        (SOUP_SPC_OUT(HWSPC_DEV_SOUP(_dev)))
#define HWSPC_DEV_SOUP_SPC_OUT_RQST(_deb) \
	        (SOUP_SPC_OUT_RQST(HWSPC_DEV_SOUP(_dev)))
#define HWSPC_DEV_SOUP_SPC_OUT_RESP(_dev) \
	        (SOUP_SPC_OUT_RESP(HWSPC_DEV_SOUP(_dev)))

#define HWSPC_DEV_SOUP_VREGS(_dev) \
	        (SOUP_VREGS(HWSPC_DEV_SOUP(_dev)))
#define HWSPC_DEV_SOUP_VAXI_MEM(_dev) \
	        (SOUP_VAXI_MEM(HWSPC_DEV_SOUP(_dev)))
/*
 * ----------------------------------------------------------------------------
 *  Section: SOUP Strings for pretty printing
 * ----------------------------------------------------------------------------
 */
static const char * const _soup_str_port[SOUP_PORTID_TOT] = {
	"OPEN", "RPHGET", "RPHPUT", "RXDATA", "RXCPLE", "TXPOST", "TXFIFO", "TXCPLE",
	"RCNCMT", "TCNCMT", "EOTD11", "EOT_D3", "WLANUP", "WLANDN", "RTEISR", "WLWDOG",
	"WLDUMP", "WLDIAG"
};

#define SOUP_STR_PORT(_portid) \
({ \
	const char * __soup_str_port; \
	__soup_str_port = ((_portid) < SOUP_PORTID_TOT ? \
	                  _soup_str_port[_portid] : "SPCBUG"; \
	__soup_str_port; \
})

static const char * const _soup_str_port2blk[SOUP_PORTID_BLOCK_ID_TOT] = {
	HWSPC1a, HWSPC1b, HWSPC2a, HWSPC2b, HWSPC3a, HWSPC3b, HWSPC4b,
	HWSPC2n, HWSPC4n
};
#define SOUP_STR_PORT2BLK(_portid) \
({ \
	const char * __soup_str_port2blk; \
	__soup_str_port2blk = ((_portid) < SOUP_PORTID_BLOCK_ID_TOT ? \
	                      _soup_str_port2blk[_portid] : "HWSPC?? InvBlk:"; \
	__soup_str_port2blk; \
})

static const char * const _soup_str_plane[SOUP_PLANEID_TOT] = {
	"SYS", "MDL", "ADT", "TST", "MAC"
};
#define SOUP_STR_PLANE(_planeid) \
({ \
	const char * __soup_str_plane; \
	__soup_str_plane = ((_planeid) < SOUP_PLANEID_TOT ? \
	                  _soup_str_plane[_planeid] : "BUG"; \
	__soup_str_plane; \
})

#define SOUP_RC_TOT             (SOUP_RC_OK_MAX - (SOUP_RC_KO_MAX) - 1)
#define SOUP_RC_BASE0(_rc)      ((int)(_rc) - (SOUP_RC_KO_MAX + 1))

static const char * const _soup_str_rc[SOUP_RC_TOT + 2] = {
	"KO_ERR ", "KO_INIT", "KO_OVFL", "KO_WARN", "KO_FAIL",
	"OK_SUCC", "OK_CONT", "OK_STOP",
	"KO_TYPE", "OK_TYPE",
};

static INLINE const char *
__soup_str_rc(soup_rc_t rc_accum)
{
	const char * str_rc;
	if (rc_accum <= SOUP_RC_KO_MAX) {
		str_rc = _soup_str_rc[SOUP_RC_TOT];
	} else if (rc_accum >= SOUP_RC_OK_MAX) {
		str_rc = _soup_str_rc[SOUP_RC_TOT + 1];
	} else {
		int rc_base0 = SOUP_RC_BASE0(rc_accum);
		str_rc = _soup_str_rc[rc_base0];
	}
	return str_rc;
}   /* __soup_str_rc() */

//  SOUP Format: "HWSPC00 SOUP: _soup_foo_bar "
#define SOUP_FMT                "%s %s "
#define SOUP_VAL                HWSPCsoup, __FUNCTION__

#define SOUP_RC_FMT             "rc %s "
#define SOUP_RC_VAL(_rc)        __soup_str_rc(_rc)

#define SOUP_FN_FMT             SOUP_FMT SOUP_RC_FMT
#define SOUP_FN_VAL(_rc)        SOUP_VAL, SOUP_RC_VAL(_rc)

#define SOUP_PORT_FMT           "portid %d %s planeid %d %s ops %pS %p rc %d "
#define SOUP_PORT_VAL(_port) \
	(_port)->portid,  _soup_str_port[(_port)->portid], \
	(_port)->planeid, _soup_str_plane[(_port)->planeid], \
	(_port)->ops_fn, (_port)->ops_obj, (_port)->rc_accum

#define SOUP_VIPC_FMT           "vipc %p vring_vregs %p cons %u trans_id %u "
#define SOUP_VIPC_VAL(_vipc)    (_vipc), (_vipc)->vring_vregs, \
	                            (_vipc)->cons_cnt, (_vipc)->trans_id

#define SOUP_SPC_FMT            "spc %p work_pend %u work_kick %u %s %p "
#define SOUP_SPC_VAL(_spc)      (_spc), atomic_read(&(_spc)->work_pend), \
	                            (_spc)->work_kick, \
	                            worklet_get_id((_spc)->worklet), (_spc)->worklet

#define SOUP_VMSG_FMT \
	"trans 0x%08x assist 0x%08x descr 0x%08x proto 0x%08x\n" \
	"list|fifo \t 0x%08x 0x%08x 0x%08x 0x%08x\n"
#define SOUP_VMSG_VAL(_vmsg) \
	(_vmsg)->transaction, (_vmsg)->assist, \
	(_vmsg)->descriptor, (_vmsg)->protocol, \
	(_vmsg)->list_form[0], (_vmsg)->list_form[1], \
	(_vmsg)->list_form[2], (_vmsg)->list_form[3]

#define SOUP_BLOCK_ID_FMT            "blk %d %s "
#define SOUP_BLOCK_ID_VAL(_portid) \
	SOUP_PORTID_BLOCK_ID(_portid), SOUP_PORTID_BLOCK_STR(_portid)

#define SOUP_WORK_FMT           "%s_work %p vmsg %p elem_ix %-5u "
#define SOUP_WORK_VAL(_work)    #_work, (_work), \
	                            (_work)->arg.vmsg, (_work)->elem_ix

#define SOUP_PV64_FMT           "0x%08x_%08x"
#define SOUP_PV64_VAL(_pv64)    (_pv64)->a64.hi, (_pv64)->a64.lo

#define SOUP_WIN_FMT  \
	"%s win [" SOUP_PV64_FMT "::" SPUP_PV64_FMT "] size %u "
#define SOUP_WIN_VAL(_win_str, _base, _ceil, _win_size) \
	(_win_str), SOUP_PV64_VAL(_base), SOUP_PV64_VAL(_ceil), (_win_size)

/*
 * ----------------------------------------------------------------------------
 *  SOUP Framework Design and Device Driver Integration
 *  ---------------------------------------------------------------------------
 *
 *  FRAMEWORK TYPEDEFS :
 *
 *  soup_port_t
 *      Specifies a SOUP User Port state
 *      +   <ops_fn ops_obj> PortOPS callback Tuple for Portal<portid planeid>
 *      +   rc_accum: KO return code value accumulator of multiple ops_fn
 *
 *  soup_spc_t
 *      Specifies a Virtual SPC Interface made up of
 *      +   worklet_t * worklet;
 *          Worklet based threading of a Modeled HW block
 *          via the Device Driver SYSTEM Plane OPS handlers
 *      +   soup_vipc_t vipc_rqst, vipc_resp;
 *          Virtual IPC Request and IPC Response Message Ring pairs
 *          Virtual Rings reference the IPC's Virtual Registers
 *
 *  soup_job_t
 *      Specifies the current Job context for Datapath BLK type PortOPS
 *      SYSTEM Plane delivers Jobs to User Plane's by their PortOPS
 *      A SOUP Job is composed of a reference to a:
 *      +   Request Message Work item  soup_work_t soup::job::rqst_work, and
 *      +   Response Message Work item soup_work_t soup::job::resp_work.
 *
 *      A soup::job::curr is a runtime context, tracking the work
 *      +   current SPC Interface {SPC_IN or SPC_OUT} that the worklet manages
 *      +   current User Plane Portal
 *      +   current job::rqst_work or job::resp_work being delivered to Portal
 *
 *      Each SPC Interface's worklet processes a Job in a 2 stage algorithm
 *      1.  VIPC Request Message consumption loop:
 *          setup soup::job::rqst_work in elem_ix hwspc_ring_cons_next()
 *          setup soup::job::resp_work to NULL
 *          soup::job::curr points to soup::job:rqst_work
 *          Job is delivered by SYSTEM Plane, to only MODEL Planes Portal.
 *          MODEL Plane may generate zero or more Response Messages.
 *      2.  VIPC Response Message consumption loop:
 *          Per Response Message generated by each Request Message in loop 1,
 *          setup soup::job::rqst_work to the Request Message in vipc_rqst
 *          setup soup::job::resp_work to the Response Message in vipc_resp
 *          soup::job::curr points to soup::job:resp_work
 *          Job is delivered by SYSTEM Plane to AUDIT, TEST and UMAC Portals
 *      See _soup_spc_job_proc(), where the SOUP Framework implements the two
 *      stage algorithm. SOUP Framework performs Job management (consumer loop)
 *
 *      SOUP Framework dispatches a Job to the SYSTEM Plane, by invoking the
 *      SYSTEM Planes Portal PortOPS
 *          @_soup_job_dispath() -> @[ port->ops_fn() ]
 *                                  @[ _soup_system_blk_ops() ]
 *
 *      rqst_work and resp_work are each specified as a
 *      soup_work_t tuple <arg elem_ix vring> constituting current job's
 *          + arg: PortOPS argument soup_arg_t carrying soup_vmsg_t pointer
 *          + elem_ix: index of the soup_vmsg_t element in the virtual ring
 *          + vring: specifying soup_vring_t with the soup_vmsg_t element
 *
 *  soup_t
 *      Specifies the SOUP submodule of the Device Driver
 *      HWSPC Device Driver hwspc_dev_t HAS-A 'soup_t soup' submodule
 *      HWSPC_SOUP_BUILD ? see HWSPC_SOUP_EXPR(soup_t soup) in struct hwspc_dev
 *
 *  ---------------------------------------------------------------------------
 *
 *  Features{ Fields and Functions }
 *  +   uint32 model_blk_enab;
 *          tracks the blocks that are modelled in software (SOUP MODEL plane)
 *          used in device driver REQUEST message interception logic
 *          to redirect REQUEST messages to 'model_blk_enab' via a virtual SPC
 *          IPC composed of <worklet call flow, virtual REQUEST ring>
 *  +   soup_port_t ports[][]
 *          2d Table of soup_port_t to save OPS info
 *
 *  Virtual Framework Build: defined SOUP_FRAMEWORK ?
 *      +   soup_spc_t spc_in, spc_out
 *      +   vregs        : virtual HWSPC registers-in-memory, MODEL plane
 *      +   vrings_mems[]: memory for virtual rings
 *
 *  Device Driver attaches soup_t and follows a staged initialization during
 *  the multi-plane training.
 *  + soup_attach()
 *      + soup_init()   - Allocate memories, Instantiate Virtual Framework
 *      + soup_bind()   - UserPlane module (Pre-) Attach
 *                        Each UserPlane may bind OPEN-OPS (Post-) Attach
 *
 *  ---------------------------------------------------------------------------
 *
 *  SOUP FRAMEWORK Design: see "SOUP LAYOUT Section", end of soup_lib.c
 *
 *  SOUP soup_t soup submodule is integrated with the HWSPC Device Driver
 *  using a: hwspc_dev_t HAS-A soup_t relationship. The submodule includes
 *  a framework of intercepting and redirection SPC requests to a virtual
 *  register and virtual SPC IPC.
 *
 *  Framework instantiates dedicated SPC IN and SPC OUT interfaces, managed in
 *  + soup_spc_t  soup::spc_in
 *  + soup_spc_t  soup::spc_out
 *
 *  Each dedicated SPC IN and SPC OUT interface is composed of a pair of
 *  virtual SPC Messaging IPC, for REQUEST and RESPONSE SPC messaging, namely,
 *  + soup_vipc_t  soup::spc_<in,out>::vipc_rqst
 *  + soup_vipc_t  soup::spc_<in,out>::vipc_resp
 *
 *  A Virtual IPC is composed of a set of virtual ring and it's registers, as
 *  + soup_vring_t     soup::spc_<in,out>::vipc_<rqst,resp>::vring
 *  + soup_vring_vregs_t *soup::spc_<in,out>::vipc_<rqst,resp>::vring_vregs
 *
 *  Additionally a WDOG feature using the bcm_periodic.h library allows User
 *  Planes to get a periodic cadence of notifications. SOUP Framework watches
 *  for a stalled worklet rescheduling situation and performs a backdoor
 *  reschedule of the worklet.
 *
 *  ---------------------------------------------------------------------------
 *
 *  SOUP Modeule maintains
 *      +   soup_port_t soup::ports[][]
 *          User Plane's Port OPS in a 2 dimensional table
 *      +   soup_job_t job attributes
 *          +   soup::job::[rqst_work resp_work *curr::work]<arg elem_ix vring>
 *          +   soup::job::spc  pointing to job's soup::spc_{in out}
 *          +   soup::job::port User Plane's PortOPS being invoked
 *
 * ----------------------------------------------------------------------------
 */

// SOUP User Port State: Port OPS::[function, context]
typedef struct soup_port
{
	soup_ops_fn_t           ops_fn;         // state: user plane OPS callback
	void                    * ops_obj;      // state: user plane Context
	int                     rc_accum;       // stats: ops_fn ko/ok ret-code sum
	soup_portid_t           portid;         // ID: assigned port id
	soup_planeid_t          planeid;        // ID: plane in which port resides
	uint32                  block_id;       // ID: ~0 or HWSPC_######_ID[1..7]
	uint8                   trans_cmd;      // ID: hwspc_trans_cmd_t[0..31]
} soup_port_t;

// SOUP VIPC State: Virtual SPC Messaging Ring, and Ring's Virtual Registers
typedef struct soup_vipc
{
	soup_vring_t            vring;          // state: SPC virtual ring
	soup_vring_vregs_t      * vring_vregs;  // state: SPC virtual vring_vregs
	uint32                  cons_cnt;       // stats: msgs consumed count
	uint8                   trans_id;
	hwspc_ring_num_t        ring_num;       // HWSPC_[IN OUT]_[S2H H2S]_RING_NUM
} soup_vipc_t;

/*
 * ----------------------------------------------------------------------------
 *  Section: SOUP IPC Framework
 *      Virtual soup_vregs_t    * vregs;
 *      Virtual soup_vring_t    vrings[ HWSPC_MSG_RING_NUM_MAX ]
 *                                      HWSPC_{IN,OUT}_{S2H,H2S}_RING_NUM
 * ----------------------------------------------------------------------------
 */
// SOUP Job Context : Message in a SPC Interfaces IPC request and Response Ring

typedef struct soup_work {                  // HWSPC Message processing state
	soup_arg_t              arg;            // PortOps callback argument
	int                     elem_ix;        // Index of message element in vring
	soup_vring_t            * vring;        // virtual IPC message ring
} soup_work_t;

struct soup_job
{
	soup_work_t             rqst_work;      // reference a request  work tuple
	soup_work_t             resp_work;      // reference a response work tuple

	struct {
		uint8               trans_id;       // Request message trans_id
		uint8               trans_cmd;      // Request message trans_cmd
		uint16              trans_pend;     // Transactions pending completion
		soup_work_t         * work;         // current work tuple
		soup_port_t         * port;         // portid planeid block_id trans_cmd
	} curr;

} __soup_aligned;                           // aligned to cacheline

typedef struct soup_job soup_job_t;

// SOUP SPC State: Virtual SPC [REQUEST, RESPONSE] IPC Pair, with Worklet
typedef struct soup_spc
{
	                                        // Job Scheduler [RTE worklets]
	atomic_t                work_pend;      // pending work rqst messages
	uint32                  work_kick;      // backdoor worklet kick
	worklet_t               * worklet;      // worklet per SPC IN or SPC OUT
	soup_job_t              job;            // Job processing

	                                        // Job Queue(s)
	soup_vipc_t             vipc_rqst;      // virtual IPC for REQUEST msgs
	soup_vipc_t             vipc_resp;      // virtual IPC for RESPONSE msgs
} soup_spc_t;

/*
 * ----------------------------------------------------------------------------
 *  Section: SOUP RPC Framework
 * ----------------------------------------------------------------------------
 */
typedef struct soup_rpc
{
	soup_rpc_fn_t          rpc_fn;
	void                    * rpc_obj;
	soup_planeid_t          planeid;
} soup_rpc_t;

/*
 * ----------------------------------------------------------------------------
 *
 *  HWSPC Device Driver hwspc_dev_t HAS-A "soup_t soup" Module
 *
 *  SOUP Module HAS-A
 *      +   2d soup_port_t ports[by_portid][by_planeid]
 *      +   soup_spc_t spc_in { worklet job vipc_rqst vipc_resp }
 *      +   soup_spc_t spc_out{ worklet job vipc_rqst vipc_resp }
 *      +   memory carrying virtual soup_vregs_t vregs
 * ----------------------------------------------------------------------------
 */

// SOUP Module State: Explicit Virtual Frameworks for {SPC_IN SPC_OUT}
typedef struct soup
{

	uint32                  model_blk_enab; // bitmap of modelled blocks
	uint32                  model_blk_cfg;  // bitmap configured to be modelled in software

	pvmap_t                 pvmap;          // pvmap::xlate P2V() and V2P()

	// 2d array of callbacks - intently index [portid][planeid]
	soup_port_t             ports[ SOUP_PORTID_MAX ] [ SOUP_PLANEID_MAX ];

	// RPC callbacks for HWSPC <==> SOUP: H2S and S2H
	soup_rpc_t              rpc[ SOUP_PLANEID_MAX ];

#if defined(SOUP_FRAMEWORK)
	struct periodic_info    * periodic;     // periodic wdog service, work kick

	// Virtual registers and SPC messaging rings for Software MODEL Plane
	soup_spc_t              spc_in;         // framework for virtual SPC::IN
	soup_spc_t              spc_out;        // framework for virtual SPC::OUT
	soup_spc_t              * cur_spc;      // Active Job's SPC (IN/OUT)

	uint32                  wdog_tick;      // SOUP WDOG BUILD
	soup_vregs_t            * vregs;        // framework's virtual registers
	void                    * vrings_mems[ HWSPC_MSG_RING_NUM_MAX ];
	hwspc_mem_addr_t        vaxi_mem;       // framework's virtual AXI memory
#endif /* SOUP_FRAMEWORK */

	SOUP_SYSTEM_EXPR(soup_system_t system);

	SOUP_MODEL_EXPR(soup_model_t model);    // SOUP_MODEL_BUILD
	SOUP_AUDIT_EXPR(soup_audit_t audit);    // SOUP_AUDIT_BUILD
	SOUP_TEST_EXPR(soup_test_t   test);     // SOUP_TEST_BUILD
	SOUP_UMAC_EXPR(soup_umac_t   umac);     // SOUP_UMAC_BUILD

	hwspc_dev_t             * dev;          // hwspc_dev_t backpointer

} soup_t;  /* hwspc_dev_t HAS-A soup_t soup */

#endif /* HWSPC_SOUP_BUILD */

#endif /* _SOUP_PRIV_H */
