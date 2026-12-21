/*
 * ----------------------------------------------------------------------------
 *
 *  Filename: main/src/include/soup_lib.h
 *
 *  Section: SOUP (System of User Ports&Planes) Module Header Interface.
 *
 *  SOUP Notation
 *      {PLANE} = {SYSTEM MODEL AUDIT TEST UMAC}
 *      {plane} = {system model audit test umac}
 *
 *  SOUP is currently integrated into HWSPC(NIC mode HWA Core) Device Driver
 *    + hwspc_defs.h: HWSPC_SOUP_BUILD HWSPC_SOUP_ID HWSPC_DBG_SOUP HWSPCsoup
 *    + hwspc_lib.h : hwspc_dev_t HAS-A { soup_t soup; }
 *
 *  SOUP Module:
 *    + may be integrated with the HWA Device Driver (in the future)
 *    + has dropped the prefix "hwspc_" to permit a future HWA port.
 *      uses the namespace "soup_" instead of "hwspc_soup_".
 *  Device Driver implies NIC Mode HWSPC or Dongle mode HWA.
 *
 *  SOUP is agnostic of the underlying wkbuff_t packet context.
 *  SOUP provides multiple User Planes, the following callback portals:
 *    + HW Assist block {1a 1b 2b 3a 3b 4b}
 *    + WLAN Runtime    {open, up down}
 *    + RTE Service     {isr wdog}
 *    + Operator        {dump diag stats}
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

#ifndef _SOUP_LIB_H
#define _SOUP_LIB_H

/*
 * ----------------------------------------------------------------------------
 *  Section: SOUP Module Compile, forward declarations, macros
 *      + Tunables may be overwritten by
 *        compile command line / module parameter / char cmd / operator scripts
 * ----------------------------------------------------------------------------
 */

//  SOUP Module Tunables
#if !defined(SOUP_JOB_BUDGET_TUNABLE)
#define SOUP_JOB_BUDGET_TUNABLE     ((uint16)(8)) // worklet self yielding
#endif

//  Forward declarations of RTE and Device Driver user types
struct bcmstrbuf;
struct hwspc_dev;
struct hwspc_regs;
struct hwspc_ring;
struct hwspc_message;

/*
 *  SOUP maintains a SPC_IN and SPC_OUT Virtual IPC, implemented by a copy of
 *  HWSPC in virtual address space, for use by the behavioral MODEL plane.
 *  hwspc_regs_t and hwspc_vregs_t are equivalent, with a vregs and vrings to
 *  convey the virtual copy instance.
 *  In SOUP, a hwspc_message_t is referred by its soup_vmsg_t name.
 */
typedef          struct hwspc_message       soup_vmsg_t;        // hwspc_lib.h
typedef          struct hwspc_ring          soup_vring_t;       // hwspc_lib.h
typedef volatile struct hwspc_regs          soup_vregs_t;       // hwspc_regs.h
typedef volatile struct hwspc_rx_regs       soup_rx_vregs_t;    // hwspc_regs.h
typedef volatile struct hwspc_spc_ring_regs soup_vring_vregs_t; // hwspc_regs.h

//  Forward declarations of SOUP private interface.
//  See main/src/shared/soup_priv.h
struct soup;
struct soup_system;
struct soup_model;
struct soup_audit;
struct soup_test;
struct soup_umac;

#define SOUP_NONE                   /* whitespace C expression */
#define SOUP_NOOP                   do { /* no-op C statement */ } while(0)
#define SOUP_NULL                   ((struct soup *)NULL)
#define SOUP_PRINT                  HWSPC_PRINT

/*
 * ----------------------------------------------------------------------------
 *  Section: SOUP Module Compile-time (BUILD) Configuration
 *
 *  SOUP FRAMEWORK is integrated with RTE through the Device Driver
 *
 *  A set of helper API for Device Driver are provided, along with the
 *  RTE attach/detach idiom. SOUP framework reserves the SYSTEM User Plane for
 *  the Device Driver to register its PortOPS for threading the User Planes
 *
 *  Requirement: The SYSTEM plane MUST BE built for SOUP framework support
 *
 *  SOUP Components:
 *    + HWSPC_SOUP_BUILD    HWA Device Driver that HAS-A SOUP Module
 *    + SOUP_SYSTEM_BUILD   Default System Plane in which device driver resides
 *    + SOUP_UMAC_BUILD     Default WLAN UpperMAC Protocol Stack Plane
 *
 *  Production Build:       All SOUP Components
 *
 *  Internal Build  :       All Production Build
 *                          + SOUP_AUDIT_BUILD
 *
 *  SOUP Internal Features: Extended Statistics and Debug Diagnostics
 *
 * ----------------------------------------------------------------------------
 */

#if defined(HWSPC_SOUP_BUILD)

// +---------------------------------------------------------------------------
//  SOUP Module Feature Build
#define SOUP_STATS_BUILD            // Extended statistics
#define SOUP_DEBUG_BUILD            // Extended diagnostics

#if defined(SOUP_STATS_BUILD)
#define SOUP_STATS(expr)            expr
#else
#define SOUP_STATS(expr)            SOUP_NOOP
#endif

#if defined(SOUP_DEBUG_BUILD)
#define SOUP_DEBUG(expr)            expr
#else
#define SOUP_DEBUG(expr)            SOUP_NOOP
#endif

// +---------------------------------------------------------------------------
//  SOUP Infrastructure and User Planes BUILD Definitions

#define SOUP_SYSTEM_BUILD           // Device driver resides in SYSTEM plane
#define SOUP_MODEL_BUILD            // HW core behavioral MODEL in software
#define SOUP_AUDIT_BUILD            // BCMINTERNAL SPC::Response AUDIT plane
#define SOUP_TEST_BUILD             // BCMINTERNAL HWSPC Test Harness plane
#define SOUP_UMAC_BUILD             // HW Assist to peer WLAN UpperMAC stack

#endif  /* HWSPC_SOUP_BUILD */

// +---------------------------------------------------------------------------
//  SOUP FRAMEWORK  : worklet, vregs, vrings {IN_S2H  IN_H2S OUT_S2H OUT_H2S}
#if defined(SOUP_MODEL_BUILD)
#define SOUP_FRAMEWORK              // Support {vregs vrings worklet ipc spc}
#endif

// +---------------------------------------------------------------------------
//  API DATATYPE    : Enumerated List of User Port IDs

/*
 *  1::1::1 mapping between soup_portid::HWSPC_<BLOCK>_ID::hwspc_trans_cmd_t
 *
 *  +   HWSPC_RCNCMT_ID=8 & HWSPC_TCNCMT_ID=9 are treated as HWSPC_<BLOCK>_ID
 *      version without WR Index Update with doorbell capability (i.e NoCOMMIT)
 *      i.e. blk2b_ncmt and blk4b_ncmt
 *      HWSPC_SPC_ID  is also 8
 *      HWSPC_SOUP_ID is also 9
 *
 *  +   HWSPC_RXCPLE_ID=4 & HWSPC_TXCPLE_ID=7 are HWSPC block_ids of the
 *      default with-COMMIT version to include WR_Idx Update and a Wake
 *      Consumer Doorbell model. blk2b and blk4b
 *
 *   Default is Completion Work Item generation "WITH_COMMIT" build of HWSPC.
 *
 *   A HWSPC build may override the default with a WOUT_COMMIT version using
 *   the reserved No-Commit trans_cmds 8 and/or 9, as needed.
 *
 *   Model's blk2b and blk4b will behave as per the Request's trans_cmd.
 *
 *   hwspc_defs.h: HWSPC_<BLOCK>_ID 8,9 used for SW entities SPC and SOUP
 */

typedef enum soup_portid
{
	/* ---PORT TYPE---------------------,   ----.  PORT--- ---EVENT()  ----- */
	SOUP_PORTID_OPEN   = 0,                 // 0.  rte       attach()

	//  BLK: DATAPATH PKTPOOL
	SOUP_PORTID_RPHGET =  HWSPC_RXPOST_ID,  // 1.  blk1a  rph_alloc()  pktlist
	SOUP_PORTID_RPHPUT =  HWSPC_RXFILL_ID,  // 2.  blk1b   rph_free()  pktlist

	//  BLK: DATAPATH UPLINK
	SOUP_PORTID_RXDATA =  HWSPC_RXDATA_ID,  // 3.  blk2a   d11_recv()  pktlist
	SOUP_PORTID_RXCPLE =  HWSPC_RXCPLE_ID,  // 4.  blk2b    d3_send()  pktlist

	//  BLK: DATAPATH DOWNLINK
	SOUP_PORTID_TXPOST =  HWSPC_TXPOST_ID,  // 5.  blk3a    d3_recv()  pktlist
	SOUP_PORTID_TXFIFO =  HWSPC_TXFIFO_ID,  // 6.  blk3b   d11_send()  pktlist
	SOUP_PORTID_TXCPLE =  HWSPC_TXCPLE_ID,  // 7.  blk4b    d3_rcyc()  pktlist

	//  BLK: RxCPLE and TxCPLE requests without HW Committing the Ring Write Indices
	SOUP_PORTID_RCNCMT =  HWSPC_RCNCMT_ID,  // 8.  blk2n    d3_send()  nocommit
	SOUP_PORTID_TCNCMT =  HWSPC_TCNCMT_ID,  // 9.  blk4n    d3_rcyc()  nocommit

	//  EOT: DATAPATH ENDOFTRANS
	SOUP_PORTID_EOTD11 = 10,                // 10. eot1b   d11_recv()  driver
	SOUP_PORTID_EOT_D3 = 11,                // 11. eot3a    d3_recv()  driver

	//  RTE: RUNTIME CONTROL
	SOUP_PORTID_UP     = 12,                // 12. rte      wl   up()
	SOUP_PORTID_DOWN   = 13,                // 13. rte      wl down()
	SOUP_PORTID_ISR    = 14,                // 14. rte   hwspc  isr()
	SOUP_PORTID_WDOG   = 15,                // 15. rte   hwspc wdog()
	//  DBG: DEBUG DIAGNOSTICS
	SOUP_PORTID_DUMP   = 16,                // 16. dbg      wl dump()
	SOUP_PORTID_DIAG   = 17,                // 17. dbg      dbg_diag()
	//  Total Ports
	SOUP_PORTID_MAX    = 18                 // Total PortIds 18 = [0 .. 17]

} soup_portid_t;

//  SOUP_PORTID_OPEN is 0, a one-time RTE invocation during System Attach

//  SOUP PortOPS for 7 HW-Blocks[RPH_FREE .. TXCPLE] listed as HWSPC_######_ID
#define SOUP_PORTID_BLOCK_ID_BGN	SOUP_PORTID_RPHGET         // for i = BGN = 01
#define SOUP_PORTID_BLOCK_ID_END	(SOUP_PORTID_TCNCMT + 1)   //     i < END = 10
#define SOUP_PORTID_BLOCK_ID_TOT \
	(SOUP_PORTID_BLOCK_ID_END - SOUP_PORTID_BLOCK_ID_BGN)   //     a[TOT = 09]
#define SOUP_PORTID_IS_BLOCK_ID(_portid) \
	(((_portid) >= SOUP_PORTID_BLOCK_ID_BGN) && \
	 ((_portid) < SOUP_PORTID_BLOCK_ID_END))
#define SOUP_PORTID_BLOCK_ID_ALL	(SOUP_PORTID_BLOCK_ID_END)

// bits 1..9 set = 0x3FE
#define SOUP_PORTID_BLOCK_ALL_MASK \
	(((1u << SOUP_PORTID_BLOCK_ID_END) - 1u) & ~((1u << SOUP_PORTID_BLOCK_ID_BGN) - 1u))

//  SOUP PortOPS for 2 Driver initiated End-of-Transaction on SPC_IN Interface
#define SOUP_PORTID_EOT_BGN     (SOUP_PORTID_EOTD11)        // for i = BGN = 10
#define SOUP_PORTID_EOT_END     (SOUP_PORTID_EOT_D3 + 1)    //     i < END = 12
#define SOUP_PORTID_EOT_TOT \
	(SOUP_PORTID_EOT_END - SOUP_PORTID_EOT_BGN)             //     a[TOT = 02]
#define SOUP_PORTID_IS_EOT(_portid) \
	(((_portid) >= SOUP_PORTID_EOT_BGN) && ((_portid) < SOUP_PORTID_EOT_END))

//  SOUP PortOPS for 4 HND RTE Event Notifications
#define SOUP_PORTID_RTE_BGN     (SOUP_PORTID_UP)            // for i = BGN = 12
#define SOUP_PORTID_RTE_END     (SOUP_PORTID_WDOG + 1)      //     i < END = 16
#define SOUP_PORTID_RTE_TOT \
	(SOUP_PORTID_RTE_END - SOUP_PORTID_RTE_BGN)             //     a[TOT = 04]
#define SOUP_PORTID_IS_RTE(_portid) \
	(((_portid) >= SOUP_PORTID_RTE_BGN) && ((_portid) < SOUP_PORTID_RTE_END))

//  SOUP PortOPS for 2 DEBUG Hookup
#define SOUP_PORTID_DBG_BGN     (SOUP_PORTID_DUMP)          // for i = BGN = 16
#define SOUP_PORTID_DBG_END     (SOUP_PORTID_DIAG + 1)      //     i < END = 18
#define SOUP_PORTID_DBG_TOT \
	(SOUP_PORTID_DBG_END - SOUP_PORTID_DBG_BGN)             //     a[TOT = 02]
#define SOUP_PORTID_IS_DBG(_portid) \
	(((_portid) >= SOUP_PORTID_DBG_BGN) && ((_portid) < SOUP_PORTID_DBG_END))

#define SOUP_PORTID_TOT         (SOUP_PORTID_MAX)           // 18 = [00 .. 18]

// +---------------------------------------------------------------------------
//  API DATATYPE    : Enumerated List of User Plane IDs.
//                    Default SYSTEM plane is the Device Driver
typedef enum soup_planeid               // Set of User Plane Identifiers
{
	SOUP_PLANEID_SYSTEM     =  0,       // Device Driver Plane

	SOUP_PLANEID_MODEL      =  1,       // Behavioral Model Plane
	SOUP_PLANEID_AUDIT      =  2,       // I/O Audit Plane
	SOUP_PLANEID_TEST       =  3,       // Test Harness Plane
	SOUP_PLANEID_UMAC       =  4,       // UpperMAC Protocol Plane

	SOUP_PLANEID_MAX        =  5

} soup_planeid_t;

#define SOUP_PLANEID_ALL        (SOUP_PLANEID_MAX)
#define SOUP_PLANEID_TOT        (SOUP_PLANEID_MAX)

/*
 * ----------------------------------------------------------------------------
 *  Section: Device Driver Library and User Plane APIs
 * ----------------------------------------------------------------------------
 */

// +---------------------------------------------------------------------------
//  API DATATYPE    : SOUP Function Return Code Type, derived from
//                    { int rc HWSPC_FAILURE(-1) HWSPC_SUCCESS(0) }
typedef enum soup_rc
{
	/*
	 *  Positive values returned by a Portal indicate goodness.
	 *  Additional return codes include,
	 *     CONTINUE or STOP Threading to next plane return codes, and,
	 *     failure degress of badness in terms of warning or error.
	 */
	SOUP_RC_KO_MAX    = (-6),   //  KO HWSPC_FAILURE MAXIMUM
	SOUP_RC_KO_ERR    = (-5),   //  KO HWSPC_FAILURE Catastrophic Assertion
	SOUP_RC_KO_INIT   = (-4),   //  KO HWSPC_FAILURE Constructor Failure
	SOUP_RC_KO_OVFL   = (-3),   //  KO HWSPC_FAILURE Overflow Failure
	SOUP_RC_KO_WARN   = (-2),   //  KO HWSPC_FAILURE Cautionary Warning
	SOUP_RC_KO_FAIL   = (-1),   //  KO HWSPC_FAILURE <  0
	SOUP_RC_OK_SUCC   = (+0),   //  OK HWSPC_SUCCESS >= 0
	SOUP_RC_OK_CONT   = (+1),   //  OK HWSPC_SUCCESS Threading:Continue
	SOUP_RC_OK_STOP   = (+2),   //  OK HWSPC_SUCCESS Threading:Stop
	SOUP_RC_OK_MAX    = (+3)    //  OK HWSPC_SUCCESS MAXIMUM
} soup_rc_t;

#define SOUP_RC_TOT                 (SOUP_RC_OK_MAX - (SOUP_RC_KO_MAX) - 1)
#define SOUP_RC_IS_OK(_soup_rc)     ((_soup_rc) >= SOUP_RC_OK_SUCC)
#define SOUP_RC_IS_KO(_soup_rc)     ((_soup_rc) <= SOUP_RC_KO_FAIL)

#define SOUP_RC_INT(_soup_rc) \
	(SOUP_RC_IS_OK(_soup_rc) ? HWSPC_SUCCESS : HWSPC_FAILURE)

// +---------------------------------------------------------------------------
//  API DATATYPE    : User Port Operation Callback Function Argument
typedef union soup_arg                          // 4Bytes(ARMv7), 8Bytes(ARMv8)
{
	soup_vmsg_t             * vmsg;             // DATAPATH BLK  PortOPS usage
	void                    * vptr;             // RUNTIME DEBUG PortOPS usage
	uintptr                 uptr;
	uint32                  u32;                // e.g. portid
} soup_arg_t;

#define SOUP_ARG_NULL \
({ \
	soup_arg_t __arg_null = { .vptr = (void*)NULL}; \
	__arg_null; \
})

// +---------------------------------------------------------------------------
//  API DATATYPE    : User Port-Operation [PortOPS] Callback Function Signature
//  PortOPS for HWSPC Blocks:
//                                  ops_arg1 = SPC_[IN OUT] rqst message
//                                  ops_arg2 = SPC_[IN OUT] resp message

typedef soup_rc_t (* soup_ops_fn_t)             // ops function
	             (void              * ops_obj,  // ops context
	              struct hwspc_dev  * hwspc_dev,
	              soup_arg_t        ops_arg1,   // ops_fn parameter 1
	              soup_arg_t        ops_arg2);  // ops_fn parameter 2

// +---------------------------------------------------------------------------
//  API USERPLANE   : User Port Default ASSERT and NOOP OPS Callback Handler
extern soup_rc_t soup_ops_assert                // SOUP OPS_ASSERT RC_KO_ERR
	             (void              *ops_obj,   // HWSPC_DEV_SOUP(dev)
	              struct hwspc_dev  *hwspc_dev, // hwspc_dev
	              soup_arg_t        ops_arg1,   // arg_null don't care
	              soup_arg_t        ops_arg2);  // arg_null don't care

extern soup_rc_t soup_ops_noop                  // SOUP OPS_NOOP RC_OK_SUCC
	             (void              *ops_obj,   // HWSPC_DEV_SOUP(dev)
	              struct hwspc_dev  *hwspc_dev, // hwspc_dev
	              soup_arg_t        ops_arg1,   // arg_null don't care
	              soup_arg_t        ops_arg2);  // arg_null don't care

// +---------------------------------------------------------------------------
//  API USERPLANE   : User Plane registers User Port Callback OPS
extern int soup_register
	             (struct hwspc_dev  * hwspc_dev,
	              void              * ops_obj,
	              soup_ops_fn_t     ops_fn,
	              soup_portid_t     portid,
	              soup_planeid_t    planeid);

/*
 * ----------------------------------------------------------------------------
 *  Section: SOUP LIB exported to HWSPC Device Driver
 * ----------------------------------------------------------------------------
 */

// +---------------------------------------------------------------------------
//  LIB HWSPC_DEV   : Passes a hwspc_message_t to SOUP, to see whether SOUP
//      can process this request in its MODEL plane, i.e BLK-in-MODEL.
extern soup_rc_t soup_spc_request(struct hwspc_dev * hwspc_dev,
                                  enum hwspc_msg_ring hwspc_rqst_ring,
                                  struct hwspc_message * hwspc_message);

// +---------------------------------------------------------------------------
//  LIB HWSPC_DEV   : Return HWSPC ring object
extern hwspc_ring_t * soup_spc_ring_obj(struct hwspc_dev * hwspc_dev,
                                        enum hwspc_msg_ring msg_ring_num, bool is_rqst);

// +---------------------------------------------------------------------------
//  LIB HWSPC_DEV   : Consumes all pending SPC requests for a given ring
extern soup_rc_t soup_spc_ring_drain(struct hwspc_dev * hwspc_dev,
                                enum hwspc_msg_ring msg_ring_num, uint8 trans_cmd);

// +---------------------------------------------------------------------------
//  LIB HWSPC_DEV   : Invokes User Port RUN-time control and DEBUG
extern int soup_invoke(struct hwspc_dev * hwspc_dev,
                       soup_portid_t portid, soup_planeid_t planeid);

// +---------------------------------------------------------------------------
//  LIB HWSPC_DEV   : Dispatch response work and EOT handlers to User Planes
//      Exported for use by hwspc_spc_response_handler() when SOUP is not
//      running in full mode (e.g., HWSPC_CORE_PHYS_CORE with model disabled)
extern soup_rc_t soup_system_resp_work(struct hwspc_dev * hwspc_dev,
                                      struct hwspc_message * rqst_msg,
                                      struct hwspc_message * resp_msg);

// +---------------------------------------------------------------------------
//  LIB HWSPC_DEV   : Refresh one uint32 field of vregs from dev->regs
extern void soup_vreg_refresh(struct hwspc_dev * hwspc_dev, uint32 offset);

/*
 * ----------------------------------------------------------------------------
 *  SOUP_SYSTEM_BUILD:
 *      Invoked during Pre-ATTACH after SOUP framework has been initialized,
 *      to bind Device Driver into SOUP's SYSTEM User Plane.
 *
 *      corresponds to soup_[plane]_bind(), for plane = <system>
 *
 *  See soup_bind() in Pre-ATTACH.
 * ----------------------------------------------------------------------------
 */

// +---------------------------------------------------------------------------
//  HWSPC_DEV BIND  : BIND HWSPC Device Driver SYSTEM Plane to SOUP
extern int soup_system_bind(struct hwspc_dev * hwspc_dev);

// +---------------------------------------------------------------------------
//  LIB HWSPC_DEV   : Instantiate or destruct SOUP Framework
extern struct soup * soup_attach(struct hwspc_dev * hwspc_dev);
extern void          soup_detach(struct hwspc_dev * hwspc_dev);

extern void          soup_dump(struct hwspc_dev * hwspc_dev,
                               struct bcmstrbuf *b, int verbose /* 0..2 */);

/*
 * ----------------------------------------------------------------------------
 *
 *  Section: SOUP API exported to SOUP User Planes
 *
 *  Per {plane} in {model audit test umac}
 *      + soup_{plane}.c
 *          @[ soup_{plane}_bind() ]
 *              @[ soup_register &soup_{plane}_open() ]
 *
 *  A User Plane may bind it's soup_{plane}_open<fn, obj> using the SOUP
 *  API soup_register() .
 *
 *  After the WLAN UpperMAC module has intitialized the D11 LowerMAC's FIFO
 *  the SOUP Plane's registered OPEN PortOPS will be invoked, allowing the
 *  User Plane to LINK with the WLAN UpperMAC configuration.
 *
 *  The WLAN UpperMAC Protocol Stack and 802.11 LowerMAC Device Driver may not
 *  be attached and initialized, as the Device Driver is attached much
 *  earlier than say wl_{bmac hw}_attach. Each User Plane specifies their
 *  respective soup_{system model audit test umac}_bind() that gets
 *  invoked by the soup framework _soup_bind().
 *
 *  Each {plane} may register a soup_{plane}_open, overriding default ops_noop.
 *
 *  ATTACH Stages:
 *  --------------
 *     Pre_ATTACH (BEFORE wl::{bmac hw}_attach)
 *          @[ hwspc_attach() ]
 *              @[ soup_attach() ]
 *                  @[ soup_init() ]
 *                      @[ soup_vregs_init() ]
 *                          soup::vregs = MALLOCZ(sizeof(hwspc_regs_t))
 *                      @[ soup_spc_init() ]
 *                          soup::vrings_mem[0..HWSPC_MSG_RING_NUM_MAX)
 *                                      = MALLOCZ(HWSPC_MSG_RING_DEPTH *
 *                                               sizeof(soup_vmsg_t))
 *                          @[ _soup_worklet_init() ] // soup::spc_###::worklet
 *                          @[ _soup_vring_init() ] // soup::spc_in::vipc_rqst
 *                          @[ _soup_vring_init() ] // soup::spc_in::vipc_resp
 *                          @[ _soup_vring_init() ] // soup::spc_out::vipc_rqst
 *                          @[ _soup_vring_init() ] // soup::spc_out::vipc_resp
 *                      @[ soup_ports_init() ]
 *                      @[ soups_vregs_reset() ]
 *                  @[ soup_bind() ]
 *                      @[ soup_system_bind() ] // explicitly invoke system
 *                      foreach {plane} in [model..umac]
 *                          @[ soup_{plane}_bind() ]
 *                              @[ soup_register( SOUP_PORTID_OPEN ) ]
 *
 *     Post_ATTACH (AFTER wl::{bmac hw}_attach), HWSPC driver invokes the
 *     SOUP System Plane's Open PortOPS, that was registered earlier in
 *     in soup_system_bind()
 *          @[ soup_invoke(SOUP_PORTID_OPEN, SOUP_PLANEID_SYSTEM) ]
 *          _soup_system_open_ops()
 *              ... any system prep work, like sync real to virt the vregs.
 *              @[ soup_open() ]
 *                  foreach planeid_iter SOUP_PLANEID_[MODEL .. UMAC]
 *                      @[ ports[SOUP_PORTID_OPEN][{plane}].ops_fn() ]
 *                      soup_{plane}_open()(ops_obj, dev, arg_null, arg_null)
 *              foreach portid_iter SOUP_PORTID_[BLOCK_ID_BGN .. BLOCK_ID_END)
 *                  @[ soup_register() _soup_system_blk_ops
 *              foreach portid_iter SOUP_PORTID_[RTE_BGN .. RTE_END)
 *                  @[ soup_register() _soup_system_rte_ops
 *              foreach portid_iter SOUP_PORTID_[DBG_BGN .. DBG_END)
 *                  @[ soup_register() _soup_system_dbg_ops
 *
 *   Post ATTACH functions must not be BCMATTACHFN
 *
 * ----------------------------------------------------------------------------
 */

// +---------------------------------------------------------------------------
//  API USERPLANE   : Per Plane, Pre_ATTACH time User Plane to SOUP Binding
//                    See _soup_bind() above. Returns HWSPC_ {SUCCESS FAILURE}
extern int soup_model_bind(struct hwspc_dev * hwspc_dev);
extern int soup_audit_bind(struct hwspc_dev * hwspc_dev);
extern int soup_test_bind(struct hwspc_dev  * hwspc_dev);
extern int soup_umac_bind(struct hwspc_dev  * hwspc_dev);

/*
 * ----------------------------------------------------------------------------
 *  HWSPC <=> SOUP RPC: like signals, events, etc.
 *   +  Invokes an operation from one driver plane to another driver plane
 *      Operation is identified by a unique operation ID and context pointer
 *      The context pointer is used to pass data to the operation
 *
 *   +  SOUP to HWSPC dir will use SOUP_PLANEID_SYSTEM plane
 *   +  HWSPC to SOUP dir will use respective plane ID (MODEL, AUDIT, TEST, UMAC)
 * ----------------------------------------------------------------------------
 */

// +---------------------------------------------------------------------------
//  API DATATYPE    : Enumerated List of RPC Commands.
//
#define SOUP_RPC_CMD_DIR_MASK		0x80
#define SOUP_RPC_CMD_DIR_SHIFT		7
#define SOUP_RPC_CMD_DIR_H2S		0
#define SOUP_RPC_CMD_DIR_S2H		1

#define SOUP_RPC_CMD_IS_H2S(cmd)	(BCM_GBF(cmd, SOUP_RPC_CMD_DIR) == SOUP_RPC_CMD_DIR_H2S)
#define SOUP_RPC_CMD_IS_S2H(cmd)	(BCM_GBF(cmd, SOUP_RPC_CMD_DIR) == SOUP_RPC_CMD_DIR_S2H)

typedef enum soup_rpc_cmd_t {
	// --------------- H2S commands (0x00-0x7F) ---------------
	// Category: H2S system ops		- 0x00-0x0F
	SOUP_RPC_CMD_H2S_INVALID		= 0x00,
	SOUP_RPC_CMD_H2S_MLO_STATE		= 0x01,	 // MLO ACTIVE/INACTIVE

	// Category: H2S memory/Reg ops		- 0x10-0x1F
	SOUP_RPC_CMD_H2S_AXI_MEM_UPD		= 0x10,  // AXI memory update

	// Category: RX Path ops		- 0x20-0x2F
	SOUP_RPC_CMD_H2S_RXFILL_RXPDEST_RESTART = 0x20,	 // RxPDEST ring restart
	SOUP_RPC_CMD_H2S_RXFILL_CORE_RESTART	= 0x21,	 // RxFILL core restart
	SOUP_RPC_CMD_H2S_RXFILL_CORE_RQST	= 0x22,	 // Request RxFILL of a core

	// Category: TX Path ops		- 0x30-0x3F
	SOUP_RPC_CMD_H2S_TXFIFO_CD_UPD		= 0x30,  // TX FIFO CD update

	// --------------- S2H commands (0x80-0xFF) ---------------
	// Category: S2H system ops		- 0x80-0x8F
	SOUP_RPC_CMD_S2H_INVALID		= 0x80,

	// Category: S2H memory/Reg ops		- 0x90-0x9F
	SOUP_RPC_CMD_S2H_XXCPLE_DOORBELL	= 0x90,

	// Category: S2H RX Path ops		- 0xA0-0xAF
	SOUP_RPC_CMD_S2H_RXFILL_LD_UPD		= 0xA0,  // Update RxFILL LD
	SOUP_RPC_CMD_S2H_RXFILL_CD_QUERY	= 0xA1,  // Query RxFILL CD

	// Category: S2H TX Path ops		- 0xB0-0xBF

	SOUP_RPC_CMD_MAX
} soup_rpc_cmd_t;

// +---------------------------------------------------------------------------
//  API DATATYPE    : RPC- Cmd operation handler function signature
typedef soup_rc_t (* soup_rpc_fn_t)             // rpc function
	             (void              * rpc_obj,  // rpc context
		      struct hwspc_dev  * hwspc_dev,
		      soup_rpc_cmd_t    cmd,        // RPC command
		      void              * cmd_ctxt);    // Opaque pointer for Command context

// +---------------------------------------------------------------------------
//  API USERPLANE   : User Plane registers RPC Callback OPS
extern int soup_rpc_register
	             (struct hwspc_dev  * hwspc_dev,
		      void              * rpc_obj,
		      soup_rpc_fn_t     rpc_fn,
		      soup_planeid_t    planeid);

// +---------------------------------------------------------------------------
//  LIB HWSPC_DEV   : Invokes RPC Command Handler Function
extern int soup_rpc_invoke(struct hwspc_dev * hwspc_dev,
	                   soup_rpc_cmd_t cmd, void *cmd_ctxt);

// +---------------------------------------------------------------------------
//  API DATATYPE    : TxFIFO CD Update RPC - Cmd context
typedef struct soup_rpc_cmd_h2s_txfifo_cd_upd
{
	struct {			// Request params
		uint16		fifo_idx;
		uint16		pkt_fifo_cnt;	// Count of descs consumed in PKT FIFO
		uint16		aqm_fifo_cnt;	// Count of descs consumed in AQM FIFO
	} rqst;

	struct {                        // Response params
		uint16		arg_null;
	} resp;

} soup_rpc_cmd_h2s_txfifo_cd_upd_t;

// +---------------------------------------------------------------------------
//  API DATATYPE    : RxFILL LD Update RPC - Cmd context
typedef struct soup_rpc_cmd_s2h_rxfill_ld_upd {
	struct {			// Request params
		uint16		core;		// HWSPC RxFILL core index
		uint16		dx_fifo_ld;	// RxFIFO d0 and d1 LD index
	} rqst;

	struct {			// Response params
		uint16		arg_null;
	} resp;
} soup_rpc_cmd_s2h_rxfill_ld_upd_t;

// +---------------------------------------------------------------------------
//  API DATATYPE    : RxFILL CD Query RPC - Cmd context
typedef struct soup_rpc_cmd_s2h_rxfill_cd_query {
	struct {			// Request params
		uint16		core;		// HWSPC RxFILL core index
	} rqst;

	struct {			// Response params
		uint16		d0_fifo_cd;    // Count of descs consumed by D11MAC in d0 RxFIFO
		uint16		d1_fifo_cd;    // Count of descs consumed by D11MAC in d1 RxFIFO
	} resp;
} soup_rpc_cmd_s2h_rxfill_cd_query_t;

#endif /* _SOUP_LIB_H */
