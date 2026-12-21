/*
 * +--------------------------------------------------------------------------+
 *  MLC library exported interface.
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
 * $Id: mlc_export.h 879503 2026-09-24 02:40:35Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * +--------------------------------------------------------------------------+
 */

#ifndef __mlc_export_h_included__
#define __mlc_export_h_included__

#include <bcmpcie.h>
#include <siutils.h>
#include <bcm_intr_control.h>

/*
 * ---------------------------------------------------------------------------+
 *  MLC Core Id 0x5F (95 decimal)
 * ---------------------------------------------------------------------------+
 */

#define MLC_DRIVER_VER          (1)

#if     defined(BCMMLCDBG)
#define MLC_DUMP
#endif

#define MLCCONF_DEFAULT	0x0005337E	/* MLC revs: 1 (6726b0), 2 (6765a0), 3(6766),
					 *           4 (6711), 5 (6726b1), 6 (6765a1), 8 (6764a0)
					 *           9 (6718a0), 12 (6721), 13 (6775),
					 *           16 (6712a0), 18 (6721C0)
					 */
/* use defaults for NIC mode. FD driver
 * should pass this from chip specific mk
 */
#ifndef MLCCONF
#define MLCCONF	MLCCONF_DEFAULT
#endif /* MLCCONF */

#define _MLCCONF_HAS(config, val)	(((config) & (1U << (val))) != 0)
#define _MLCCONF_IS(config, val)	((config) == (1U << (val)))
#define _MLCCONF_GE(config, val)	(((config) & (0 - (1U << (val)))) != 0)
#define _MLCCONF_GT(config, val)	(((config) & (0 - 2 * (1U << (val)))) != 0)
#define _MLCCONF_LT(config, val)	(((config) & ((1U << (val)) - 1)) != 0)
#define _MLCCONF_LE(config, val)	(((config) & (2 * (1U << (val)) - 1)) != 0)

#define MLCCONF_BASE		0
#define MLCCONF_WIDTH		32
#define MLCCONF_CHK(val, base)	(((val) >= (base)) && ((val) < ((base) + MLCCONF_WIDTH)))
#define MLCCONF_REV(val, base)	(MLCCONF_CHK(val, base) ? ((val) - (base)) : (0))

#define MLCCONF_HAS(val) (\
	(MLCCONF_CHK(val, MLCCONF_BASE) && _MLCCONF_HAS(MLCCONF, MLCCONF_REV(val, MLCCONF_BASE))))
#define MLCCONF_IS(val) (\
	(MLCCONF_CHK(val, MLCCONF_BASE) && _MLCCONF_IS(MLCCONF, MLCCONF_REV(val, MLCCONF_BASE))))
#define MLCCONF_GE(val) (\
	(MLCCONF_CHK(val, MLCCONF_BASE) && _MLCCONF_GE(MLCCONF, MLCCONF_REV(val, MLCCONF_BASE))))
#define MLCCONF_GT(val) (\
	(MLCCONF_CHK(val, MLCCONF_BASE) && _MLCCONF_GT(MLCCONF, MLCCONF_REV(val, MLCCONF_BASE))))
#define MLCCONF_LT(val) (\
	(MLCCONF_CHK(val, MLCCONF_BASE) && _MLCCONF_LT(MLCCONF, MLCCONF_REV(val, MLCCONF_BASE))))
#define MLCCONF_LE(val) (\
	(MLCCONF_CHK(val, MLCCONF_BASE) && _MLCCONF_LE(MLCCONF, MLCCONF_REV(val, MLCCONF_BASE))))

#define MLCREV_IS(var, val)	(MLCCONF_HAS(val) && (MLCCONF_IS(val) || ((var) == (val))))
#define MLCREV_GE(var, val)	(MLCCONF_GE(val) && (!MLCCONF_LT(val) || ((var) >= (val))))
#define MLCREV_GT(var, val)	(MLCCONF_GT(val) && (!MLCCONF_LE(val) || ((var) > (val))))
#define MLCREV_LT(var, val)	(MLCCONF_LT(val) && (!MLCCONF_GE(val) || ((var) < (val))))
#define MLCREV_LE(var, val)	(MLCCONF_LE(val) && (!MLCCONF_GT(val) || ((var) <= (val))))

//  Debug Build
#if	defined(BCMDBG) || defined(MLC_DUMP)
#define MLC_DUMP_BUILD              // Runtime dump of device driver and core
#endif

#if     defined(WLTEST) || defined(MLC_DUMP) || defined(BCMDBG_ERR)
#define MLC_REGS_DUMP_BUILD         // Runtime MLC blocks registers dump
#endif

#if     defined(WLTEST) || defined(MLC_DUMP) || defined(BCMDBG_ERR)
#define MLC_BLK_REG_RD_BUILD        // Runtime read access to a MLC block's reg
#define MLC_AXI_MEM_RD_BUILD        // Runtime read access to a MLC axi memory
#endif

#if     defined(WLTEST)
#define MLC_BLK_REG_WR_BUILD        // Runtime write access to a MLC block's reg
#endif

#if     defined(MLC_BLK_REG_RD_BUILD) || defined(MLC_BLK_REG_WR_BUILD)
#define MLC_REGS_DBG_BUILD
#endif

#if     !defined(WL_MLO)
#define MLC_TEST_BUILD
#endif /* BCMQT && ! WL_MLO */

#define MLO_RXFIFO_NUM(mlc_dev) \
({ \
	(mlo_is_map_splitfifo((mlc_dev))) ? SPLIT_RX_FIFO_NUM : 1; \
})

//  Forward declarations
struct  mlc_dev;
struct  mlc_regs;
struct  bcmstrbuf;

//  PCIe IPC for MLO in bcmpcie.h
typedef struct pcie_ipc_mlo     mlo_ipc_t;
typedef union  pcie_ipc_mlo_ap  mlo_ipc_ap_t;

//  Logical MLO AP Id: MAP = 0, AAP = [1 2 3], Non MLO or undefined = -1
int mlo_unit(struct mlc_dev *mlc_dev);                     // Logical MLO AP Id
int8 mlo_unit_2_ap_unit(struct mlc_dev *mlc_dev, uint8 mlo_unit); // Convert mlo_unit to ap_unit
int8 mlo_peer_unit(struct mlc_dev *mlc_dev, uint8 ap_unit);

//  MLO Role assigned to an AP
#define MLC_ROLE_UNK            (-1)    // Undefined(not participating in MLO)
#define MLC_ROLE_MAP            (0)     // AP with mlo_unit 0 adopts MAP role
#define MLC_ROLE_AAP            (1)     // Any Auxillary AP role

int mlo_role(struct mlc_dev *mlc_dev);                     // Role of a MLO
#ifdef DONGLEBUILD
int mlo_role_peek(void);                                   // MLO role queried from TLV
bool mlo_is_default_map(void);                             // IS default MAP
#endif /* DONGLEBUILD */
int8 mlo_pcie_host_id_peek(uint8 ap_unit);                 // for ucode hwmutex / pcie broadcast
uint8 mlo_active_bm_peek(void);
int8 mlo_unit_peek(uint8 ap_unit);                         // for ucode hwmutex / pcie broadcast
void mlo_max_bss_upd(struct mlc_dev * dev, uint ap_unit, uint8 max_bss);
void mlo_max_scb_upd(struct mlc_dev * dev, uint ap_unit, uint16 max_scb);
uint8 mlo_max_bss_all_peers(void);
uint16 mlo_max_scb_all_peers(void);
bool mlo_down(struct mlc_dev * dev, uint ap_unit);
bool mlo_unit_down(struct mlc_dev * dev, uint8 mlo_unit);
int mlo_op_mode(struct mlc_dev *mlc_dev);                  // operating mode
int mlo_total(struct mlc_dev *mlc_dev);                    // no of AP participating in MLO
void mlo_active_bm_update(struct mlc_dev *mlc_dev);        // update local active MLO APs from DDR
int mlo_active_total(struct mlc_dev *mlc_dev);             // total active MLO APs
uint8 mlo_active_bm(struct mlc_dev *mlc_dev);              // bitmap of active MLO units
uint64 mlo_shm(struct mlc_dev *mlc_dev, uint32 zone);      // MLO share memory in DDR

// Multislice MLO owner arbitration
uint32 mlo_ms_mlo_owner(struct mlc_dev * dev, uint8 value, bool wr);
#define MS_MLO_OWNER_CLEAR(dev)		mlo_ms_mlo_owner(dev, 0, TRUE)
#define MS_MLO_OWNER_TAKE(dev)		mlo_ms_mlo_owner(dev, 1, TRUE)
#define MS_MLO_OWNER_RELEASE(dev)	MS_MLO_OWNER_CLEAR(dev)
#define MS_MLO_OWNER_READ(dev)		mlo_ms_mlo_owner(dev, 0, FALSE)

bool mlo_is_map_splitfifo(struct mlc_dev *dev);            // IS MAP in splitrx mode
bool mlo_is_map_FD(struct mlc_dev *mlc_dev);		   // IS MAP in FD mode
bool mlo_is_map_HWSPC(struct mlc_dev *mlc_dev);		   // IS MAP in HWSPC mode
bool mlo_is_any_ap_splitfifo(struct mlc_dev *mlc_dev);     // IS any MLO AP using splitfifo
uint16 mlo_nfifo(struct mlc_dev *mlc_dev, int8 mlo_unit);  // Total fifos reserved for MLO
uint16 mlo_hw_fifo_start(struct mlc_dev *mlc_dev, int8 mlo_unit); // Starting MLO HW TXFIFO
//   Determine whether an AP participates in MLO
bool is_mlo_capable(uint32 ap_unit);

#if defined(MLC_REBIND)
#define MLO_UNIT_IS_PEND_ACTIVE(_dev, _mlo_unit) ((_dev)->pend_mlo_active == (_mlo_unit))
#else
#define MLO_UNIT_IS_PEND_ACTIVE(_dev, _mlo_unit) (FALSE)
#endif /* MLC_REBIND */
#define MLO_UNIT_IS_ACTIVE(_dev, _mlo_unit) ((mlo_active_bm(_dev) & (1 << (_mlo_unit))) != 0)

#define FOREACH_MLO_AP(_dev, _mlo_unit) \
	for ((_mlo_unit) = 0; (_mlo_unit) < mlo_total(_dev); (_mlo_unit)++) \
		if (MLO_UNIT_IS_ACTIVE((_dev), (_mlo_unit)))

#define FOREACH_MLO_AAP(_dev, _mlo_unit) \
	for ((_mlo_unit) = 1; (_mlo_unit) < mlo_total(_dev); (_mlo_unit)++) \
		if (MLO_UNIT_IS_ACTIVE((_dev), (_mlo_unit)))

/*
 * +--------------------------------------------------------------------------+
 *
 *  S2S: MLC Software (UMAC) to Software (UMAC) Messaging over PCIe Service
 *
 *  There are two AAP to MAP circular rings and two MAP to AAP circular rings.
 *  There are no AAP to AAP messaging rings.
 *
 *  S2S service instantiates two circular rings in DDR, to serve high and
 *  low priority messaging between Upper MAC software subsystems. S2S service
 *  defines the ring attribute, namely the element size and total number of
 *  elements (i.e. ring depth). MLC S2S blocks provides a HW assisted Mailbox
 *  Pager, to prefetch messages into the SysMem at the consuming AP. The HW
 *  Mailbox Pager is designed based on the hndmbx.h abstract data type.
 *
 *  Each S2S message has a common message preamble that identifies an Upper MAC
 *  application, i.e. user. A Upper MAC application needs to register a callback
 *  handler for message consumption, before transferring messages.
 *
 *  User callback routine is invoked by the S2S Consumer end on receiving a
 *  message from a peer UpperMAC application. Consuming end S2S service uses
 *  the message preamble to indentify the destination user's registered callback
 *
 *  The message is delivered to a user with the message preamble intact.
 *
 *  A closed request response transaction may be derived, with the requestor
 *  embedding an opaque context, that the responder can return in a response.
 *
 * +--------------------------------------------------------------------------+
 */

//  List of S2S Users
enum mlc_s2s_svc_e {
	MLC_S2S_SVC_SYS = 0,	// S2S service debug application
	MLC_S2S_SVC_SPARE = 1,	// not used, spare
	MLC_S2S_SVC_BSS	= 2,	// Service per BSS/BMLOI
	MLC_S2S_SVC_GEN	= 3,	// Service per Adapter WLC
	MLC_S2S_SVC_HWA = 4,	// HWA/HWALite/HWSPC messaging
	MLC_S2S_SVC_MAX = 5	// 8bit allows for 255 total
};

enum mlc_s2s_dir_e {
	MLC_S2S_DIR_UNK = 0, // Unknown
	MLC_S2S_DIR_M2A = 1, // MAP to AAP
	MLC_S2S_DIR_A2M = 2, // AAP to MAP
	MLC_S2S_DIR_MAX = 3  // There is no AAP to AAP S2S
};

//  MLC Rev0 supports two S2S rings, used as LO and HI priority messaging
enum mlc_s2s_prio_e {
	MLC_S2S_PRIO_LO = 0,			// LO priority message ring
	MLC_S2S_PRIO_HI = 1,			// HI priority message ring
	MLC_S2S_PRIO_MAX = 2			// equal to MLC_S2S_MAX
};

//  MLC S2S Ring Producer | Consumer role
enum mlc_s2_role_e {
	MLC_S2S_ROLE_UNKN =  0,
	MLC_S2S_ROLE_CONS =  1,
	MLC_S2S_ROLE_PROD =  2,
	MLC_S2S_ROLE_MAX  =  3
};

//  Power-of-2 message size for LO and HI priority message rings.
#define MLC_S2S_MSGSZ_LO    (256)
#define MLC_S2S_MSGSZ_HI    (128)

//  LO and HI priority message ring depths i.e. number of elements in a ring
#define MLC_S2S_DEPTH_LO    (512)
#define MLC_S2S_DEPTH_HI    (256)

// Number of S2S messages that may be processed per DPC run
#define MLC_S2S_BUDGET_LO   (64)		// 64 messages per DPC run
#define MLC_S2S_BUDGET_HI   (MLC_S2S_DEPTH_HI)	// same as MLC_S2S_DEPTH_HI ring depth

#define MLC_S2S_MSG_RTG_FMT \
	" MSG %p RTG peer %u prio %u bytes %u context 0x%08x"
#define MLC_S2S_MSG_SVC_FMT \
	" MSG %p SVC svc_idx %u seq_num %u bytes %u context 0x%08x"
#define MLC_S2S_MSG_VAL(_msg_) \
	(_msg_), (_msg_)->rtg.mlo_unit, (_msg_)->rtg.s2s_prio, \
	(_msg_)->bytes, (_msg_)->context

//  Type:      S2S message header preamble.
typedef struct mlc_s2s_msg {    // S2S message header preamble
	union {
		struct {                // --- filled by user
			uint8   mlo_unit;   // Peer mlo unit
			uint8   s2s_prio;   // S2S Message ring priority
		} rtg;                  // Message routing fields
		struct {                // --- filled by S2S driver
			uint8   svc_idx;    // S2S service index - see enum mlc_s2s_svc_e
			uint8   seq_num;    // S2S generated transaction id
		} svc;                  // S2S service internal overrides
	};
	uint16      bytes;          // Size of message - include msg hdr

	uint32      context;        // Opaque context used between peers
	uint8       data[0];        // Variable length data follows preamble
} mlc_s2s_msg_t;

typedef enum S2S_CONSUME_S {
	S2S_NOT_CONSUMED,
	S2S_CONSUMED
} S2S_CONSUME_E;

//  Type:      S2S Service's user callback handler
typedef void (* mlc_s2s_svc_cb_t)(uint32 svc_idx, void * svc_cbdata,
                                  mlc_s2s_msg_t * msg, S2S_CONSUME_E *consumed);

//  Attach:     Register a WLAN Application with the S2S Service
int mlc_s2s_svc_config(struct mlc_dev *dev, enum mlc_s2s_svc_e svc_idx,
                       mlc_s2s_svc_cb_t svc_cbfunc, void * svc_cbdata);

//  Runtime:    Query space availability for transferring messages to a peer
int mlc_s2s_prod_avail(struct mlc_dev *dev, uint8 peer_unit, uint8 priority, bool force_get_rd);

//  Runtime:    Request S2S to produce and transfer a message to a destination
int mlc_s2s_msg_xfer(struct mlc_dev *dev, enum mlc_s2s_svc_e svc_idx, mlc_s2s_msg_t * msg);

/**
 * +--------------------------------------------------------------------------+
 *
 *  LMAC Hardware to UMAC Software (H2S) Application Programmer's Interface
 *
 *  On MAP all four Hardware to Software rings are employed. On AAPs, there is
 *  no explicit TxStatus (ncons and BA bitmap), as AAP LMAC transfers this
 *  component of a legacy TxStatus to the MAP's LMAC via PCIE. The MAP's LMAC
 *  composes the TxStatus (ncons/BA) and transfers to local UMAC (also via MLC).
 *
 *  WLAN UMAC protocol stack, at attach time does the following:
 *  1. Register the producer attributes which include the status ring attributes
 *     - source address of status fifo in LMAC
 *     - status element size
 *     - status ring depth
 *     On MAP, the TXSTATUS ring needs to be registered, too.
 *  2. Register a user callback context.
 *     - On AAPs a callback needs to be registered for the RateSel ring
 *     - On MAP, a user call back is required for all 4 H2S status ring types.
 *       The same callback is invoked for all ALL MLO participating APs, with
 *       the mlo_unit passed to the callback.
 *
 * +--------------------------------------------------------------------------+
 */
//  Type:       H2S LMAC to UMAC Status Types used as ring index or user index
#define MLC_H2S_SVC_PHYRXPKT    (0)     // PhyRxStatus packet
#define MLC_H2S_SVC_TXULTRIG    (1)     // TxUlTrigger Status
#define MLC_H2S_SVC_RATE_SEL    (2)     // RateSel component of TxStatus
#define MLC_H2S_SVC_TXSTATUS    (3)     // TxStatus ncons and BA
#define MLC_H2S_SVC_MAX         (4)

//  Type:       Status handler invoked by H2S service to deliver status to WLAN
//              On MAP, producing AAP's mlo_unit is delivered via callback param
typedef bool (* mlc_h2s_svc_cb_t)(uint32 svc_idx, uint32 mlo_unit,
                                  void * svc_cbdata, void * status_msg);

//  Attach:     Configure a producer end LMAC status ring attribute.
int BCMATTACHMLOFN(mlc_h2s_prod_config)(void *dev, uint32 svc_idx,
                   uint32 elem_size, uint32 elems_max, uint32 lmac_daddr32);

//  Attach:     Configure WLAN protocol callback for each status consumption
int BCMATTACHMLOFN(mlc_h2s_cons_config)(void *dev, uint32 svc_idx, int budget,
                   mlc_h2s_svc_cb_t svc_cbfunc, void * svc_cbdata);

// Reclaim and free messages in H2S ring
int mlc_h2s_cons_reclaim(void *_dev, uint32 svc_idx, bool reinit);
// Consume H2S messages used in reclaim path
bool mlc_h2s_txs_consume(void *_dev, uint32 mlo_unit);

/**
 * +--------------------------------------------------------------------------+
 *
 *  Inter AP Synchronous Messaging over PCIE Application Programmer's Interface
 *
 *  S2S provides an asynchronous messaging interface between MLO participating
 *  AAP and MAP. All MLC over PCIE messaging is synchronous, implying a busy
 *  loop until a requesting transaction completes (may involve an explicit
 *  response from the peer).
 *  As WLAN protocol stack is single threaded, there is no explicit locking to
 *  avail of the single mailbox TRS request/response pairs.
 *
 *  Two forms of MLC over PCIE APIs are provided:
 *
 *  1. mlc_access() : Allows the UpperMAC to query the peer's address space, to
 *     include register access, system memory access or HW tables access. Access
 *     operations include READ and WRITE. In the case of registers, poll with
 *     mask for a zero or non-zero transition are supported. System memory or
 *     HW tables may involve accesses that are larger than 32bits, i.e. DMA.
 *     The UpperMAC (CPU Complex / WLAN stack) does not participate and the peer
 *     MLC Core hardware directly services the Request. The calling AP busy loop
 *     polls for a response.
 *
 *  2. mlc_sync() : Allows the UpperMAC to directly synchronize with a peer
 *     UpperMAC. This API may be used to establish a synchronous doorbell signal
 *     between two APs. mlc_sync() allows for two modes of servicing a request:
 *         a. Peer AP UpperMAC services a request in ISR context.
 *         b. Peer AP UpperMAC services a request in DPC (thread) context.
 *     In both modes, a MLC REQUEST is immediately acknowledged by a RESPONSE
 *     allowing the requesting AP to break out of a busy poll-for-response loop.
 *
 *     In the DPC mode, multiple acknowledged requests may be pending for
 *     servicing. It is recommended to use the S2S Interface.
 *
 *  All transactions are closed, i.e. a REQUEST has an explicit RESPONSE or is
 *  acknowledged.
 * +--------------------------------------------------------------------------+
 */

//  Busy loop synchronous access to peer via MLC HW assisted servicing on peer.
#define MLC_ACCESS_DMA_MAX  (1024)

typedef enum mlc_access_op      // MLC Access operation
{
	mlc_access_rd_e     = 0,    // Read
	mlc_access_wr_e     = 1,    // Write
	mlc_access_pz_e     = 2,    // Poll Zero transition using mask in op_param
	mlc_access_pl_e     = 3,    // Poll !Zero transition using mask in op_param
	mlc_access_op_max_e = 4
} mlc_access_op_t;

typedef enum mlc_access_addr    // MLC Peer address type
{
	mlc_addr_reg_e      = 0,    // Register access
	mlc_addr_mem_e      = 1,    // SRAM memory access
	mlc_addr_dma_e      = 2,    // SRAM memory DMA, op_param is transfer length
	mlc_addr_tbl_e      = 3,    // HW Table DMA, op_param is transfer length
	mlc_addr_type_max_e = 4
} mlc_access_addr_t;

//  API: Perform an access into a peer's address space using MLC to MLC
int mlc_access(void *dev, uint8 peer_unit,         // peer mlo_unit
	mlc_access_op_t   access_op,         // RD, WR, Poll0, Pollnon0
	mlc_access_addr_t addr_type,         // Reg, Memory, DMA, Table
	haddr64_t         peer_haddr64,      // 64 bit address in peer
	void            * self_daddr32_p,    // pointer into local memory
	uint32            op_param           // poll mask or dma xfer_len
);

// All links include self.
#define MLC_SYNC_ALL_LINKS_BITMAP   ((1 << PCIE_IPC_MLO_UNIT_MAX) - 1)

//  Peer context in which a Request is serviced
typedef enum mlc_sync_mode      // Used internally as cmd word INTV
{
	// Value 0, is reserved for MLC executed commands, as in mlc_access
	mlc_sync_mode_isr_e  = 1,   // Peer UpperMAC services in ISR context
	mlc_sync_mode_dpc_e  = 2,   // Peer Acks Request in ISR. Serviced in DPC.
	mlc_sync_mode_evt_e  = 3,   // Peer Acks Request in ISR. Low Latency Events
	mlc_sync_mode_max_e  = 4    // Maximum 7 SW defined modes are permitted
} mlc_sync_mode_t;

//  Types of MLC Sync Services: see mlc_services.h
typedef enum mlc_sync_svc       // List of UMAC::UMAC sync service commands
{
	mlc_sync_svc_hist_e  = 0x0, // History logging for debug
	mlc_sync_svc_dump_e  = 0x1, // MLC driver and register dump
	mlc_sync_svc_time_e  = 0x2, // Handshake system time for drift
	mlc_sync_svc_halt_e  = 0x3, // MLC UpperMAC Halt all HW cores
	mlc_sync_svc_umac_e  = 0x4, // MLC UpperMAC Sync Phase handshake
	mlc_sync_svc_urpc_e  = 0x5, // MLC UpperMAC Remote Procedure Call

	mlc_sync_svc_max_e   = 0x6
} mlc_sync_svc_t;

//  MLC Sync command is associated with a MLC-over-PCIE Service Entity
#define MLC_SYNC_SVC_MAX	    (mlc_sync_svc_max_e)

//  MLC UpperMAC to UpperMAC Message
typedef struct mlc_sync_msg     // Command and params in Request and Response
{
	uint32          rqst[3];    // Maximum 3 parameters in Request
	uint32          resp[3];    // Maximum 3 parameters in Response
} mlc_sync_msg_t;

const char * mlc_sync_svc_name(const mlc_sync_svc_t svc_idx);

//  Application callback registered with a Sync command
typedef int  (* mlc_sync_svc_cb_t)(uint8 rqst_unit, mlc_sync_svc_t svc_idx,
                                   void * svc_cbdata, mlc_sync_msg_t *sync_msg);

//  Attach:     Register a WLAN User Application with the IPC Sync Service.
int BCMATTACHMLOFN(mlc_sync_svc_config)(void *dev, mlc_sync_svc_t svc_idx,
                   mlc_sync_svc_cb_t svc_cbfunc, void * svc_cbdata);

//  API:        Initiate an action at the peer with CPU UpperMAC in the loop
int mlc_sync(void *dev, uint8  peer_unit,  // Peer mlo_unit
	mlc_sync_svc_t     svc_idx,    // Sync Service id
	mlc_sync_mode_t    sync_mode,  // Sync mode: ISR, DPC, EVT
	mlc_sync_msg_t   * sync_msg,   // Request/Response sync message
	bool               need_response, // Requestor expects Response
	bool               defer_sync_done // Requestor will check for sync_done
);

// Poll for mlc_sync response for deferred services
int mlc_sync_done(void *_dev, uint8 peer_unit);

// Start MLC Sync group commands aggregation
void mlc_sync_grp_start(void *_dev, uint8 link_map);
// Stop MLC Sync group commands aggregation and commit to peer
void mlc_sync_grp_commit(void *_dev, uint8 link_map);
// Does MLC Sync group command buffer full
bool mlc_sync_grp_full(void *_dev, uint8 link_map);
// Get number of bytes of group command buffer
uint32 mlc_sync_grp_bytes(void *_dev, uint8 peer_unit);
// Dispatch MLC Sync group commands
void mlc_sync_grp_dispatch(void *_dev, uint8 peer_unit, uint32 grp_bytes);
// Is MLC Sync group commands aggregation start
bool mlc_sync_is_grp_start(void *_dev, uint8 peer_unit, bool initiator);

/*
 * +--------------------------------------------------------------------------+
 *
 *  Dump Driver and MLC Core registers: mlc_dump()
 *
 *  - mlc_dev     : Pointer to the MLC device driver.
 *                  Dongle mode: Singleton global pointer.
 *                  NIC mode: Global array of pointers indexed by WL unit.
 *  - verbose     : Flag verbose dump (not a verbosity degree level)
 *  - dump_regs   : Flag register dump
 *  - filter_enab : Flag to filter dump in S2S, H2S and IPC sub-blocks
 *  - mlc_bitmap  : Bitmap identifying sub-blocks: top, dma, s2s, h2s or all
 *  - dma_bitmap  : Bitmap identifying the MLC DMA channels [0..7]
 *  - s2s_bitmap  : Bitmap identifying the 2 S2S rings, to peer MLO APs
 *                  MLC_S2S_BITMAP() may be used as follows:
 *                  On MAP: _peer_ap_ = ((peer mlo_unit) - 1)
 *                  On AAP: _peer_ap_ = 0, as S2S rings are for AAP-to-MAP only
 *  - h2s_bitmap  : Bitmap identifying the peer and H2S ring_set.
 *                  MLC_H2S_BITMAP() may be used as follows:
 *                  Each H2S ring set producer end is the AP's LowerMAC, and
 *                  consumer end may be local or the MAP. Example on an AAP, the
 *                  RateSel H2S ring is localy consumed, whereas all others are
 *                  consumed by the MAP's UpperMAC.
 *                  On MAP: _peer_ap_ = local producer/consumer for self=0 and
 *                          peer's consumer.
 *                  On AAP: _peer_ap_ = 0
 *  - ipc_bitmap  : Bitmap identifying the TRS mailbox indices [0..5]
 *
 * +--------------------------------------------------------------------------+
 */

//  Identify MLC HW and SW sub-blocks in blk_bitmap
#define MLC_BLK_TOP         (1 <<  0)
#define MLC_BLK_DMA         (1 <<  1)
#define MLC_BLK_S2S         (1 <<  2)
#define MLC_BLK_H2S         (1 <<  3)
#define MLC_BLK_IPC         (1 <<  4)
#define MLC_BLK_ATB         (1 <<  5) /* MLO attributes */
#define MLC_BLK_SVC         (1 <<  6)
#define MLC_BLK_HWALITE     (1 <<  7)
#define MLC_BLK_ALL         (0xFFFFFFFF)

//  All register sets in a block
#define MLC_REG_ALL         (0xFFFFFFFF)

/*
 * +--------------------------------------------------------------------------+
 *
 *  In MLC_S2S_RING_BITMAP, the parameter _peer_ap_ depends upon the role of
 *  the ap on which the mlc_dump is invoked.
 *
 *  On an AP, to dump the low priority M2A rings to peer AP's with logical AP ID
 *      uint32 s2s_bitmap = MLC_S2S_BITMAP(1, MLC_S2S_PRIO_LO)  // AAP1 LO prio
 *                        + MLC_S2S_BITMAP(2, MLC_S2S_PRIO_LO); // AAP2 LO prio
 *
 *  H2S ring register sets are arranged in mlc_regs::h2s[_ap_][ring_idx]
 *      mlc_regs::h2s[0][ring_idx] MUST ALWAYS be used for producer end
 *  On an AAP, as there is only one consumer end (i.e. RateSel), the same
 *      mlc_regs::h2s[0][MLC_H2S_RATE_SEL] is used for producer and consumer
 *      allowing a single mlc_h2s_regs_t to carry both producer and consumer.
 *      Hence, on an AAP, only mlc_regs::h2s[0][0..2] are used.
 *
 *  Examples on AAP (ap is always 0 and not the AAPs mlo_unit):
 *      To dump rings PhyRxPkt=0, TxUlTrig=1 and Rate_sel=2.
 *      uint32 h2s_bitmap = MLC_H2S_BITMAP(0, 0)    // self, ring0 prod
 *                        + MLC_H2S_BITMAP(0, 1)    // self, ring1 prod
 *                        + MLC_H2S_BITMAP(0, 2);   // self, ring2 prod + cons
 *
 *  Examples on MAP,
 *  _ap_ is mlo_unit. 0 for MAP, and 1, 2, 3 for AAP1, AAP2, AAP3, respectively.
 *      uint32 h2s_bitmap = MLC_H2S_BITMAP(0, 0)    // self MAP prod/cons, ring0
 *                        + MLC_H2S_BITMAP(1, 0)    // peer AAP1, ring0
 *                        + MLC_H2S_BITMAP(2, 0)    // peer AAP2, ring0
 *                        + MLC_H2S_BITMAP(3, 0)    // peer AAP3, ring0
 *                        + MLC_H2S_BITMAP(1, 1);   // peer AAP1, ring1
 *
 * +--------------------------------------------------------------------------+
 */
#define MLC_S2S_BITMAP(_ap_unit_, _prio_idx_) \
	((1 << (_prio_idx_)) << ((_ap_unit_) * MLC_S2S_PRIO_MAX))

#define MLC_H2S_BITMAP(_ap_, _ring_idx_) \
	((1 << (_ring_idx_)) << ((_ap_) * MLC_H2S_MAX))

#define MLC_IPC_BITMAP(_trs_ix_) \
	(1 << (_trs_ix_))

/*
 * +--------------------------------------------------------------------------+
 *  Miscellaneous: Runtime RD/WR access to MLC Core HW registers from console
 *
 *  IOV "mlcreg" handler wlc_mlcdbg_reg() uses mlc_blk_reg_read() and
 *  mlc_blk_reg_write() for runtime debugging via console.
 *
 *  NIC Mode: mlc_wl_dump() registered via wlc_dump_register
 * +--------------------------------------------------------------------------+
 */

#if defined(MLC_REGS_DBG_BUILD)
//   Given the name of a block in MLC, determine the block's base address
int  mlc_blk_reg_base(volatile struct mlc_regs * regs, char * blk_name,
                      uintptr * blk_reg_base);
#endif /* MLC_REGS_DBG_BUILD */

#if defined(MLC_BLK_REG_RD_BUILD)
//   Read a 32b register, identified by containing block and offset in block
int  mlc_blk_reg_read(struct mlc_dev * dev, char * blk_name,
                      uint32 reg_offset, uint32 *reg_val32);
#endif /* MLC_BLK_REG_RD_BUILD */

#if defined(MLC_BLK_REG_WR_BUILD)
//   Write a 32b register, identified by containing block and offset in block
int  mlc_blk_reg_write(struct mlc_dev * dev, char * blk_name,
                       uint32 reg_offset, uint32 reg_val32);
#endif /* MLC_BLK_REG_WR_BUILD */

#if defined(MLC_REGS_DUMP_BUILD)
void mlc_regs_dump(struct mlc_dev * mlc_dev, struct bcmstrbuf * b,
                   uint32 blk_bitmap, uint32 dma_bitmap,
                   uint32 s2s_bitmap, uint32 h2s_bitmap, uint32 ipc_bitmap);
#endif /* MLC_REGS_DUMP_BUILD */

#if defined(MLC_DUMP_BUILD)
//   MLC Device driver state and MLC Core register dump
void mlc_dump(struct mlc_dev * mlc_dev, struct bcmstrbuf * b,
              bool verbose, bool regs_dump,
              uint32 blk_bitmap, uint32 dma_bitmap,
              uint32 s2s_bitmap, uint32 h2s_bitmap, uint32 ipc_bitmap);

void mlc_h2s_ring_hexdump(struct mlc_dev * dev, struct bcmstrbuf * b, uint32 svc_idx);
#else
void mlc_dump_ext(struct mlc_dev * mlc_dev, struct bcmstrbuf * b);
#endif /* MLC_DUMP_BUILD */

//   Parse a MLC command string | argv list, and invoke the debug
void mlc_cmd_str(struct mlc_dev * mlc_dev, char * cmd_str); // tokenize to argv
void mlc_cmd_arg(struct mlc_dev * mlc_dev, int argc, char *argv[]);

//   Helper routines to debug dump the pcie_ipc_mlo_t and pcie_ipc_mlo_ap_t
void mlc_dump_mlo_ipc(mlo_ipc_t * mlo_ipc);
void mlc_dump_mlo_ipc_ap(mlo_ipc_ap_t * mlo_ipc_ap, struct bcmstrbuf * b);

//   MLC Driver attach and detach
void BCMATTACHFN(mlc_detach)(struct mlc_dev * dev);
struct mlc_dev * BCMATTACHFN(mlc_attach)(void * wlc, uint device, osl_t * osh,
                 volatile void * regs, si_t * sih, uint unit, enum bustype_e bustype);
int BCMATTACHFN(mlc_wlc_module_register)(struct mlc_dev * dev);
int BCMATTACHFN(mlc_wlc_module_unregister)(struct mlc_dev * dev);

int  mlc_link_ipc(struct mlc_dev *dev);
//   MLC Driver BIND to pcie_ipc_mlo and self pcie_ipc_mlo_ap
int  BCMATTACHMLOFN(mlc_bind_mlo_ipc)(struct mlc_dev * dev);
//   MLC Driver LINK to pcie_ipc_mlo and peer pcie_ipc_mlo_ap
int  BCMATTACHMLOFN(mlc_link_mlo_ipc)(struct mlc_dev * dev);
//   MLC Driver SYNC to pcie_ipc_mlo
int  mlc_sync_mlo_ipc(struct mlc_dev * dev);
//   MLC Driver READY to pcie_ipc_mlo
int  mlc_ready_mlo_ipc(struct mlc_dev * dev);
int  mlc_process_state_change(struct mlc_dev * dev, int state);

void mlc_intr_control(struct mlc_dev *dev, intr_source_t sources, bool enable);
void mlc_intr_control_nolock(struct mlc_dev *dev, intr_source_t sources, bool enable);

uint mlc_core_si_flag(struct mlc_dev * dev);

#ifdef WL_HWSPC
void mlc_set_hwspc_dev(struct mlc_dev *dev, void *hwspc_dev);
uint32 mlc_axi_base_addr(struct mlc_dev * dev, uint32 mlo_unit);
void mlc_enab_mpdu_mode(struct mlc_dev *dev);
#endif /* WL_HWSPC */

#ifdef BCM_HWALITE
bool mlc_hwalite_is_enable(struct mlc_dev *dev);
void mlc_hwalite_init(struct mlc_dev *dev);
void mlc_hwalite_reset(struct mlc_dev *dev);
void *mlc_hwalite_mlo_rx_dma_regs(struct mlc_dev *dev, uint32 splitfifo_idx);

void mlc_hwalite_txfifo_config(struct mlc_dev *dev, uint32 core, uint32 fifo_idx,
	dma64addr_t fifo_base, uint32 fifo_depth, dma64addr_t aqm_fifo_base,
	uint32 aqm_fifo_depth, bool hme_macifs);

void mlc_hwalite_rxfill_fifo_attach(struct mlc_dev *dev, uint32 core, uint32 fifo,
	uint32 depth, dma64addr_t fifo_addr, uintptr dmarcv_ptr, bool hme_macifs,
	uint32 nrxpost, uint64 fifo_addr_va, uint32 rcvptrbase);
void mlc_hwalite_get_aux_rxdma_info(struct mlc_dev *dev, uint32 fifo, uint32 *nrxd,
	uint32 *nrxpost, uint64 *fifo_addr_va, uint32 *rcvptrbase);
void mlc_hwalite_rxfifo_ld_upd(struct mlc_dev *dev, uint32 fifo, uint16 idx);
void mlc_hwalite_txfifo_ld_upd(struct mlc_dev *dev, uint32 fifo, uint16 idx, bool aqm_fifo);
void mlc_hwalite_rxfifoctrl_upd(struct mlc_dev *dev, uint32 fifo, uint32 fifo_depth,
        uint32 rcvptrbase);
void mlc_hwalite_mlo_rcvlazy_update(struct mlc_dev *dev, uint32 intrcvlazy);
uint16 mlc_hwalite_rxfifo_cd(struct mlc_dev *dev, uint32 fifo);
uint16 mlc_hwalite_txfifo_cd(struct mlc_dev *dev, uint32 fifo, bool is_aqm, int ap_mlo_unit);
uint16 mlc_hwalite_mlo_rxmode_copycount(struct mlc_dev *dev);
int mlc_hwalite_mlo_start(struct mlc_dev *dev);

#if defined(HWSPC_SOUP_BUILD) || (defined(WL_HWSPC) && !defined(HWSPC_RXPATH_BUILD))
// Forward HWA S2S messages received by HWSPC to HWALite
void mlc_hwalite_process_hwspc_s2s_cmd(struct mlc_dev *dev, enum mlc_s2s_svc_e svc_idx,
	mlc_s2s_msg_t *s2s_msg, S2S_CONSUME_E *consumed);
#endif /* HWSPC_SOUP_BUILD || (WL_HWSPC && !HWSPC_RXPATH_BUILD) */

#endif /* BCM_HWALITE */

#endif /* __mlc_export_h_included__ */
