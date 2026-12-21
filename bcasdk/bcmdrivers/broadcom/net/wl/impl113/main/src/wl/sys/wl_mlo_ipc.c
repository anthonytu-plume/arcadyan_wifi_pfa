/*
 * +--------------------------------------------------------------------------+
 * WL_MLO_IPC: Inter Processor communication between MLO AP's. This source file
 * is included in NIC builds only.
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: wl_mlo_ipc.c 879503 2026-09-24 02:40:35Z $
 * +--------------------------------------------------------------------------+
 */

#include <typedefs.h>
#include <osl.h>
#include <bcm_tkcore.h>
#include <bcmutils.h>
#include <bcm_scheduler_s3.h>
#include <bcm_btrace.h>
#include <bcmpcie.h>
#include <bcm_pcie_bar.h>
#include <pcicfg.h>
#include <pcie_core.h>
#include <mlo_ipc.h>
#include <mlc_lib.h>
#include <mlc_export.h>
#include <wlc_pub.h>
#include <wl_dbg.h>
#include <wl_linux.h>
#include <wl_core.h>
#include <wl_mlo_ipc.h>
#include <d11_cfg.h>
#include <bcmdevs.h>
#include <wldev_common.h>
#include <wlc.h>
#include <wlc_mlo.h>
#if defined(BCM_PCIE_BARCFG)
#include <bcm_pcie.h>
#endif /* BCM_PCIE_BARCFG */
#if defined(WL_HWSPC)
#include <hwspc_export.h>
#endif

#if defined(CMWIFI) && (LINUX_VERSION_CODE >= KERNEL_VERSION(5, 14, 0))
#define DEVTREE_CONFIGURED_PCIE_MLC_BRIDGE
#endif /* CMWIFI && (LINUX_VERSION_CODE >= KERNEL_VERSION(5, 14, 0)) */

#if defined(MLO_IPC)

#define MLO_SCHEDULER_PRIORITY		(SCHEDULER_PRIORITY_HIGHEST + 1)
#define MLO_SCHEDULER_QUOTA		SCHEDULER_DEFAULT_QUOTA

/* Currently, MLO_IPC wait event is used only for WLAN IOCTL/IOVAR forwarding in MLO mode
 * so using default IOCTL reponse timeout for MLO_IPC wait timeout
 */
#define WL_MLO_IPC_WAIT_TIMEOUT		IOCTL_RESP_TIMEOUT

// MAP object
typedef struct wl_mlo_ipc_map {
	mlo_ipc_msg_t	msg;	// Copy of State Transition request in progress
	uint8	mlc_state;	// Current FSA State
	uint8	next_state;	// FSA pending state
	uint8	gr_req_ap_unit;	// Graceful Recovery requesting AP unit
	uint8   next_mlo_down_ap_bm;  // next mlo_down update for all peers
} wl_mlo_ipc_map_t;

/** A per wl instance struct */
typedef struct wl_mlo_ipc {
	pcie_ipc_mlo_ap_t	* pcie_ipc_mlo_ap;	// MLO attributes of AP
	wait_queue_head_t	mlo_ipc_wait;	// Wait queue for DOWN/BH events

	wl_mlo_ipc_map_t	* map;

	worklet_t *worklet_msg_queue;
	worklet_t *worklet_evt_queue;
	worklet_t *worklet_state_change;

	uint8	req_mlc_state;			// State Transition to be processed
	uint8	ap_unit;
	uint8	mlc_state;			// Current FSA state
	bool	suspended;			// all links are in MLO SUSPEND state
	bool	ioc_pending;			// IOVAR requested when MLO_IPC_DOWN in progress
	bool	wl_down_pending;		// WL down iovar waiting for MLO_DOWN to complete
	uint	ioc_complete;			/* Wake up event on MLO_IPC (DOWN/BH) complete */
	bool	active_state_pending;
	uint	active_state_done;
} wl_mlo_ipc_t;

#define WL_MLO_IPC(wl_info)		((wl_mlo_ipc_t *)((wl_info)->wl_mlo_ipc))
#define WL_IS_MLO_AP(wl_info)		(WL_MLO_IPC(wl_info) != NULL)
#define WL_IS_MLO_MAP(wl_info)		(WL_IS_MLO_AP(wl_info) && WL_MLO_IPC(wl_info)->map != NULL)

/* MLO IPC MSG */
static int	wl_mlo_ipc_map_msg_enqueue(int ap_unit, uint8 msg_id, uint8 msg_prio,
						uint8 msg_unit, void * data);
static bool	wl_mlo_ipc_map_msg_queue_process(wl_info_t * wl, wl_mlo_ipc_t * wl_mlo_ipc,
							bool stoppable);
static bool	wl_mlo_ipc_map_msg_queue_worklet(void *cbdata);
static void	wl_mlo_ipc_aap_state_change_cb(int ap_unit, uint8 mlc_state, void * data);
static void	wl_mlo_ipc_state_change_process(wl_info_t *wl, wl_mlo_ipc_t * wl_mlo_ipc,
						uint8 mlc_state);
static bool	wl_mlo_ipc_state_change_worklet(void *cbdata);
/* MLO IPC EVT */
static void	wl_mlo_ipc_evt_wake_up_cb(void *data);
static bool	wl_mlo_ipc_evt_queue_process(wl_info_t *wl, wl_mlo_ipc_t * wl_mlo_ipc,
						bool stoppable);
static bool	wl_mlo_ipc_evt_queue_worklet(void *cbdata);
/* MLO IOCTL intercept wait */
static int	wl_mlo_ipc_wait(wl_info_t * wl, wl_mlo_ipc_t *wl_mlo_ipc, uint *condition);
static int	wl_mlo_ipc_wake(wl_info_t * wl);

static int	wl_mlo_ipc_set_mlc_state(wl_mlo_ipc_t * wl_mlo_ipc,
						mlo_ipc_mlc_state_t mlc_state);
static void	wl_mlo_handle_role_reconfig(wl_info_t * wl, uint8 new_mlo_unit);
static int	wl_mlo_ipc_restart(void *data);
/* MLO IPC generic callbacks */
static int	wl_mlo_ipc_generic_cb(mlo_ipc_cb_t cb, void * data, int ap_unit,
					uint32 param1, uint32 param2, uint32 param3);
/*
 * ------------------------------------------------------------------------------------------------
 *  Initialize wl_mlo_ipc objects
 *  - Configure per AP PCIE IPC MLO attributes
 * ------------------------------------------------------------------------------------------------
 */

static int // Alloc and Initialize MAP object
wl_mlo_ipc_map_init(wl_info_t * wl, wl_mlo_ipc_t * wl_mlo_ipc)
{
	wl_mlo_ipc_map_t * map;

	map = MALLOCZ(wl->osh, sizeof(wl_mlo_ipc_map_t));
	if (map == NULL) {
		WL_ERROR(("%s: malloc failed; bytes %u\n",
			__FUNCTION__, (uint)sizeof(wl_mlo_ipc_map_t)));
		return BCME_NORESOURCE;
	}

	map->mlc_state = mlo_ipc_mlc_attach_e;
	map->msg.id = ~0;
	map->msg.prio = ~0;
	map->msg.req_ap_bm = 0;
	map->gr_req_ap_unit = (uint8)AP_UNIT_INV;

	wl_mlo_ipc->map = map;

	return BCME_OK;
} // wl_mlo_ipc_map_init()

/* Get PCIE Gen, Lanes and Func from configuration Registers. */
static void
wl_pcie_bus_get_pcie_gen_lane_func(wlc_pub_t *wlc_pub, int *pcie_gen, int *pcie_lane,
	int *pcie_func)
{
	uint32 v32;

	if (BUSTYPE(wlc_pub->sih->bustype) == PCI_BUS) {
		if (wlc_pub->sih->buscoretype == PCIE2_CORE_ID) {
			*pcie_gen = 2;

			v32 = OSL_PCI_READ_CONFIG(wlc_pub->osh, PCIECFGREG_LINKCAP, sizeof(uint32));
			*pcie_lane = BCM_GBF(v32, PCIECFGREG_LINKCAP_MW);

		} else if (wlc_pub->sih->buscoretype == PCIE_CORE_ID) {
			*pcie_gen = 1;

			v32 = OSL_PCI_READ_CONFIG(wlc_pub->osh, PCI_CFG_LINKCAP, sizeof(uint32));
			*pcie_lane = BCM_GBF(v32, PCI_CFG_LINKCAP_MW);

		} else {
			WL_ERROR(("wl%d: %s: Unsupported PCIE gen; buscoretype[%d]\n",
				wlc_pub->unit, __FUNCTION__, wlc_pub->sih->buscoretype));
			WL_ASSERT(0, wlc_pub->osh);
		}

		*pcie_func = OSL_PCI_FUNC(wlc_pub->osh);
	} else {
		*pcie_gen = 0; /* signal non-PCIE using '0' version */
		*pcie_lane = 0;
		*pcie_func = 0;
		WL_ERROR(("wl%d: %s: not in PCIE mode, return fake nrs "
			"(GEN %d, lane %d, func %d)\n", wlc_pub->unit, __FUNCTION__,
			*pcie_gen, *pcie_lane, *pcie_func));
	}

	WL_INFORM(("%s: wl%d: pcie_gen %d pcie_lane %d pcie_func %d\n", __FUNCTION__,
		wlc_pub->unit, *pcie_gen, *pcie_lane, *pcie_func));
} /* wl_pcie_bus_get_pcie_gen_lane_func() */

/* Get PCIE Domain, Bus and Slot numbers. */
static void
wl_pcie_bus_get_pcie_domain_bus_slot(wlc_pub_t *wlc_pub, uint16 *pcie_domain, uint8 *pcie_bus,
	uint8 *pcie_slot)
{
	if (BUSTYPE(wlc_pub->sih->bustype) == PCI_BUS) {
		*pcie_domain = (uint16)OSL_PCIE_DOMAIN(wlc_pub->osh);
		*pcie_bus = (uint8)OSL_PCIE_BUS(wlc_pub->osh);
		/* Slot number, start from 1, '0' means non-PCIE */
		*pcie_slot = OSL_PCI_SLOT(wlc_pub->osh) + 1;
	} else {
		*pcie_domain = 0; /* signal non-PCIE using '0' version */
		*pcie_bus = 0;
		*pcie_slot = 0;
	}

	WL_INFORM(("%s: wl%d: pcie_domain %u pcie_bus %u pcie_slot %u\n", __FUNCTION__,
		wlc_pub->unit, *pcie_domain, *pcie_bus, *pcie_slot));
} /* wl_pcie_bus_get_pcie_domain_bus_slot() */

/** Called during e.g. wl_attach() */
int
wl_mlo_ipc_init(wl_info_t *wl)
{
	mlo_ipc_sys_t   * mlo_ipc_sys;
	wl_mlo_ipc_t	* wl_mlo_ipc;
	wlc_pub_t       * wlc_pub;
	int	ap_unit;
	int	mlo_unit;
	int	ret;
	uint8	mlo_opmode = PCIE_IPC_MLO_OPMODE_HWALITE;

	ret = BCME_OK;
	wlc_pub = wl->pub;
	ap_unit = wl->unit;
	mlo_ipc_sys = mlo_ipc_sys_gp;
	mlo_unit = PCIE_IPC_MLO_UNIT_INV;

	if ((mlo_ipc_sys != NULL) && (mlo_ipc_sys->pcie_ipc_mlo != NULL)) {
		mlo_unit = mlo_ipc_sys->pcie_ipc_mlo->sys.mlo_unit[ap_unit];
	}

	WL_TRACE(("%s: ENTER ap_unit[%d] mlo_unit[%d]\n", __FUNCTION__, ap_unit, mlo_unit));

	if (mlo_unit == PCIE_IPC_MLO_UNIT_INV) {
		// No further actions for Non-MLO AP
		return BCME_OK;
	}

	WL_ASSERT(WL_MLO_IPC(wl) == NULL, wlc_pub->osh);

	wl_mlo_ipc = MALLOCZ(wl->osh, sizeof(wl_mlo_ipc_t));

	if (wl_mlo_ipc == NULL) {
		WL_ERROR(("wl%d: %s: Malloc failed; bytes %u\n",
			ap_unit, __FUNCTION__, (uint)sizeof(wl_mlo_ipc_t)));
		return BCME_NOMEM;
	}

	wl->wl_mlo_ipc = (void *)wl_mlo_ipc;

	{ // Configure the RO pcie_ipc_mlo::ap[ap_unit]
		pcie_ipc_mlo_ap_t * pcie_ipc_mlo_ap;
		int pcie_gen = -1, pcie_lane = -1, pcie_func = -1;
		uint16 pcie_unit;
		uint64 bar2_paddr;

		pcie_ipc_mlo_ap = &mlo_ipc_sys->pcie_ipc_mlo->ap[ap_unit];

		pcie_ipc_mlo_ap->mlo_unit       = (int8)mlo_unit;
		pcie_ipc_mlo_ap->ap_unit        = (uint8)ap_unit;
		pcie_ipc_mlo_ap->cpu_unit       = (uint8)ap_unit;

		pcie_unit = ap_unit;
		// Get PCIe Gen and Lanes
		wl_pcie_bus_get_pcie_gen_lane_func(wlc_pub, &pcie_gen, &pcie_lane, &pcie_func);
		/* PCIe unit(b15..b12), slot(b11..b8), gen(b7..b4), lane(b3..b0) */
		pcie_ipc_mlo_ap->bus_info	= (uint16)(0U
			| BCM_SBF(pcie_unit, PCIE_IPC_MLO_BUS_INFO_UNIT)
			| BCM_SBF(pcie_func, PCIE_IPC_MLO_BUS_INFO_FUNC)
			| BCM_SBF(pcie_gen, PCIE_IPC_MLO_BUS_INFO_GEN)
			| BCM_SBF(pcie_lane, PCIE_IPC_MLO_BUS_INFO_LANE));
		wl_pcie_bus_get_pcie_domain_bus_slot(wlc_pub, &pcie_ipc_mlo_ap->pcie_domain_nr,
			&pcie_ipc_mlo_ap->pcie_bus_nr, &pcie_ipc_mlo_ap->pcie_slot_nr);
		pcie_ipc_mlo_ap->chip_id        = (uint32) wlc_pub->sih->chip;

		/* TODO: Operating mode - NIC/FD */

		if (BUSTYPE(wlc_pub->sih->bustype) == SI_BUS) {
			bar2_paddr = SI_ENUM_BASE_PA(wlc_pub->sih);
		} else {
			pcie_bar_window_map_fixed(wlc_pub->osh, PCIE_BAR(2), PCIE_BAR_WINDOW(0),
				PCIE_BAR_WINDOW_4K, SI_ENUM_BASE_PA(wlc_pub->sih),
				PCIE_BAR_ATTR_NONE, NULL, "MLO_IPC");
			bar2_paddr = pcie_bar_get_paddr(wlc_pub->osh, PCIE_BAR(2));
#if defined(BCM_ROUTER) && defined(BCM_PCIE_BARCFG)
			/*
			 * Due to limited BAR availability, some router host platforms may
			 * use a mapped PCIe BAR2 address for PCIe <-> PCIe MLO
			 * communication
			 */
			bar2_paddr = bcm_pcie_map_bar_addr(wl->pcie_dev,
				bar2_paddr, pcie_bar_get_size(wlc_pub->osh, PCIE_BAR(2)));

			if (bar2_paddr == BCM_PCIE_MAP_ADDR_INVALID) {
				WL_ERROR(("%s: pcie_map_bar_addr returned invalid address\n",
					__FUNCTION__));
			}
#endif /* BCM_ROUTER && BCM_PCIE_BARCFG */
		}

		HADDR64_FROM_U64(pcie_ipc_mlo_ap->bar2_haddr64, bar2_paddr);

		if (HADDR64_IS_ZERO(pcie_ipc_mlo_ap->bar2_haddr64)) {
			WL_ERROR(("wl%d: %s: BAR2 unsupport\n", ap_unit, __FUNCTION__));
			ret = BCME_UNSUPPORTED;
			goto wl_mlo_ipc_init_fail;
		}

		if (getintvar(NULL, "hwmutex_dis") == 0) { /* Default: undefined var */
			pcie_ipc_mlo_ap->pcie_host_id = pcie_config_hwmutex(wlc_pub->sih,
					BCM_BIT(1) | BCM_BIT(0));
		}
		wl_mlo_ipc->pcie_ipc_mlo_ap    = pcie_ipc_mlo_ap;
	}

	wl_mlo_ipc->worklet_msg_queue    = worklet_create_ex(wl_mlo_ipc_map_msg_queue_worklet, wl,
		MLO_SCHEDULER_PRIORITY, MLO_SCHEDULER_QUOTA, scheduler_get_inst(wl->osh, NULL));
	wl_mlo_ipc->worklet_evt_queue    = worklet_create_ex(wl_mlo_ipc_evt_queue_worklet, wl,
		MLO_SCHEDULER_PRIORITY, MLO_SCHEDULER_QUOTA, scheduler_get_inst(wl->osh, NULL));
	wl_mlo_ipc->worklet_state_change = worklet_create_ex(wl_mlo_ipc_state_change_worklet, wl,
		MLO_SCHEDULER_PRIORITY, MLO_SCHEDULER_QUOTA, scheduler_get_inst(wl->osh, NULL));

	init_waitqueue_head(&wl_mlo_ipc->mlo_ipc_wait);

	wl_mlo_ipc->ap_unit = ap_unit;
	wl_mlo_ipc->map = NULL;
	wl_mlo_ipc->req_mlc_state = mlo_ipc_mlc_reset_e;
	wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, mlo_ipc_mlc_reset_e);

#if defined(WL_HWSPC)
	if (hwspc_d11_is_any_phys(wl->wlc)) {
		mlo_opmode = PCIE_IPC_MLO_OPMODE_HWSPC;
	}
#endif /* WL_HWSPC */
	// Register MLO AP context with System wide MLO_IPC
	if (mlo_unit == PCIE_IPC_MLO_UNIT_MAP) {	// Is MAP?
		ret = wl_mlo_ipc_map_init(wl, wl_mlo_ipc);
		if (ret != BCME_OK) {
			goto wl_mlo_ipc_init_fail;
		}
		mlo_ipc_map_register(ap_unit, wl_mlo_ipc_generic_cb,
			(void *)wl, mlo_opmode, BCMSPLITRX_MODE(wl->wlc));
	} else {
		mlo_ipc_aap_register(ap_unit, wl_mlo_ipc_generic_cb,
			(void *)wl, mlo_opmode, BCMSPLITRX_MODE(wl->wlc));
	}

	WL_ERROR(("wl%d: %s: SUCCESS; mlo_unit[%d] is_mlo[%d] is_map[%d]\n",
		ap_unit, __FUNCTION__, mlo_unit, WL_IS_MLO_AP(wl), WL_IS_MLO_MAP(wl)));

	return BCME_OK;

wl_mlo_ipc_init_fail:

	WL_ERROR(("wl%d: %s: Failure\n", ap_unit,  __FUNCTION__));
	wl_mlo_ipc_deinit(wl);
	return ret;
} // wl_mlo_ipc_init()

void // Destruct WL_MLO_IPC objects
wl_mlo_ipc_deinit(wl_info_t * wl)
{
	wl_mlo_ipc_t * wl_mlo_ipc;

	WL_TRACE(("%s: ENTER ap_unit[%d]\n", __FUNCTION__, wl->unit));

	if (WL_IS_MLO_AP(wl) == FALSE) {
		return;
	}

	wl_mlo_ipc = WL_MLO_IPC(wl);

	if (WL_IS_MLO_MAP(wl)) {
		wl_mlo_ipc_map_msg_queue_process(wl, wl_mlo_ipc, FALSE);
	} else {
		wl_mlo_ipc_state_change_process(wl, wl_mlo_ipc, wl_mlo_ipc->req_mlc_state);
		wl_mlo_ipc->req_mlc_state = mlo_ipc_mlc_reset_e;
	}

	wl_mlo_ipc_evt_queue_process(wl, wl_mlo_ipc, FALSE);

	if (wl_mlo_ipc->worklet_msg_queue != NULL) {
		worklet_destroy(wl_mlo_ipc->worklet_msg_queue);
	}
	if (wl_mlo_ipc->worklet_evt_queue != NULL) {
		worklet_destroy(wl_mlo_ipc->worklet_evt_queue);
	}
	if (wl_mlo_ipc->worklet_state_change != NULL) {
		worklet_destroy(wl_mlo_ipc->worklet_state_change);
	}

#if defined(BCM_ROUTER) && !defined(DEVTREE_CONFIGURED_PCIE_MLC_BRIDGE)
	if (BUSTYPE(wl->pub->sih->bustype) == PCI_BUS) {
		wl_pcie_bus_bridge_deinit(wl);
	}
#endif /* BCM_ROUTER && !DEVTREE_CONFIGURED_PCIE_MLC_BRIDGE */

	if (WL_IS_MLO_MAP(wl)) {
		mlo_ipc_map_deregister(wl->unit);

		MFREE(wl->osh, wl_mlo_ipc->map, sizeof(wl_mlo_ipc_map_t));
		wl_mlo_ipc->map = NULL;
	} else {
		mlo_ipc_aap_deregister(wl->unit);
	}

	MFREE(wl->osh, wl_mlo_ipc, sizeof(wl_mlo_ipc_t));
	wl->wl_mlo_ipc = NULL;

} // wl_mlo_ipc_deinit()

/**
 * ------------------------------------------------------------------------------------------------
 * SECTION: MLO_IPC MSG processing
 *
 * All AP's participating in MLO has to synchronize the state (BIND, LINK, SYNC)
 * before moving on to the next state.
 * Using star topology with MAP as the center.
 *
 * Inter AP Finite State Machine:
 * - Each MLO AP informs their dongle instance to perform an operation (MLO BIND, LINK, SYNC).
 * - The MLO AP (AAP & MAP) on receiving an op-complete event from dongle will inform MAP
 *   about the new state.
 * - After receiving the request from all MLO AP's, MAP will broadcast the state
 *   transition to all MLO AP's.
 *
 * MAP will have a msg queue (mlo_ipc_msg_queue_t) attached to it and maintains an array of MSG
 * objects (mlo_ipc_msg_t) with size equal to MAX msg IDs (MLO_IPC_MSG_ID_LAST).
 * MLO AP will set its ap_unit bit in msg::req_ap_bm and move the MSG object from the free list to
 * active list.
 * MAP on receiving a msg will synchronize the state transition and move the MSG object to
 * free list.
 * ------------------------------------------------------------------------------------------------
 */

/* Enqueue the state transition request from MLO AP to MAP and inform MAP of new messages.
 * Invoked from producer context.
 */
static int
wl_mlo_ipc_map_msg_enqueue(int ap_unit, uint8 msg_id, uint8 msg_prio,
				uint8 msg_unit, void * data)
{
	wl_info_t       * wl;
	wl_mlo_ipc_t	* wl_mlo_ipc;
	mlo_ipc_msg_t	* msg;
	mlo_ipc_msg_queue_t * msg_queue;

	WL_ERROR(("wl%d: %s: id[%d] prio[%d] unit[%d] data[%p]\n",
		ap_unit, __FUNCTION__, msg_id, msg_prio, msg_unit, data));

	wl = (wl_info_t*)data;
	wl_mlo_ipc = WL_MLO_IPC(wl);
	msg_queue = MLO_IPC_MSG_QUEUE();

	ASSERT(wl_mlo_ipc != NULL);
	ASSERT(msg_queue != NULL);
	ASSERT(ap_unit == wl_mlo_ipc->ap_unit);
	ASSERT(WL_IS_MLO_MAP(wl));

	if (msg_id == MLO_IPC_MSG_ID_UP_REQ && (!wl->pub->up ||
		(wl_mlo_ipc->mlc_state != mlo_ipc_mlc_sync_e &&
		wl_mlo_ipc->mlc_state != mlo_ipc_mlc_ready_e &&
		wl_mlo_ipc->mlc_state != mlo_ipc_mlc_active_e))) {
		WL_ERROR(("wl%d: %s: ignore msg_id %u mlc_state %d\n",
			ap_unit, __FUNCTION__, msg_id, wl_mlo_ipc->mlc_state));
		return BCME_ERROR;
	}

	btrace(wl->osh, BTRACE_EVT_CAT_MLO_MLC, BTRACE_EVT_TYPE_MLO_MAP_MSG_ENQUEUE,
		(ap_unit & 0xff) | (msg_unit << 8) | (msg_id << 16) | (msg_prio << 24));

	MLO_IPC_MSG_QUEUE_LOCK(); // ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	msg = MLO_IPC_MSG(msg_id);
	ASSERT(msg != NULL);

	// Delete from free list
	dll_delete(&msg->node);

	ASSERT(msg->id == msg_id);
	msg->prio = msg_prio;
	msg->req_ap_bm |= NBITVAL(msg_unit);

	// Add msg to the active list
	if (msg_prio == MLO_IPC_MSG_PRIO_HIGH) {
		// Enqueue high prio messages to the head
		dll_prepend(&msg_queue->active_list, &msg->node);
	} else {
		dll_append(&msg_queue->active_list, &msg->node);
	}

	msg_queue->enqueue_cnt++;

	MLO_IPC_MSG_QUEUE_UNLK(); // --------------------------------------------------------------

	worklet_schedule(wl_mlo_ipc->worklet_msg_queue);

	return BCME_OK;
} // wl_mlo_ipc_map_msg_enqueue()

/** Broadcast new state to all AAP's */
static INLINE void
wl_mlo_ipc_map_state_broadcast(wl_info_t *wl, uint8 mlc_state, uint8 bcast_ap_bm)
{
	int	iter;
	uint8	ap_unit_map = mlo_ipc_get_ap_unit_map();

	// Broadcast new state to all AAP's
	for (iter = 0; iter < PCIE_IPC_AP_UNIT_MAX; iter++) {
		mlo_ipc_generic_cb_t generic_cb;
		void *aap_data;

		WL_INFORM(("%s: iter[%d]: ap_unit_map[%d] bcast_ap_bm[%x]\n", __FUNCTION__,
			iter, ap_unit_map, bcast_ap_bm));
		if ((iter == ap_unit_map) || ((bcast_ap_bm & NBITVAL(iter)) == 0)) {
			// Don't send state transition request to MAP and non MLO AP
			continue;
		}

		if ((generic_cb = mlo_ipc_get_generic_cb(iter)) != NULL) {
			aap_data = mlo_ipc_get_mlo_ap_data(iter);
			generic_cb(MLO_IPC_CB_AAP_STATE_CHG, aap_data, iter,
				(uint32)mlc_state, 0, 0);
		} else {
			WL_ERROR(("wl%d: %s: generic_cb[%d] is not registered\n",
				wl->pub->unit, __FUNCTION__, iter));
		}
	}
}

static uint8
wl_mlo_ipc_map_mlo_up_ready_ap_bm(wl_info_t *wl, uint8 req_ap_bm)
{
	int	iter;

	for (iter = 0; iter < PCIE_IPC_AP_UNIT_MAX; iter++) {
		mlo_ipc_generic_cb_t generic_cb;
		void *aap_data;

		WL_INFORM(("%s: iter[%d]: ap_unit_map[%d] req_ap_bm[%x]\n", __FUNCTION__,
			iter, wl->pub->unit, req_ap_bm));
		if (iter == wl->pub->unit || (req_ap_bm & NBITVAL(iter)) == 0) {
			continue;
		}

		if ((generic_cb = mlo_ipc_get_generic_cb(iter)) != NULL) {
			aap_data = mlo_ipc_get_mlo_ap_data(iter);
			if (generic_cb(MLO_IPC_CB_WL_ISUP, aap_data, iter, 0, 0, 0) != BCME_OK) {
				WL_ERROR(("wl%d: %s: wl%d is not up\n",
					wl->pub->unit, __FUNCTION__, iter));
				req_ap_bm &= ~NBITVAL(iter);
			}
		} else {
			WL_ERROR(("wl%d: %s: generic_cb[%d] is not registered\n",
				wl->pub->unit, __FUNCTION__, iter));
			ASSERT(0);
		}
	}

	return req_ap_bm;
}

/** Parse the messge from MLO AP and broadcast state transition to all MLO AP's */
static INLINE void
wl_mlo_ipc_map_msg_process(wl_info_t *wl, wl_mlo_ipc_t * wl_mlo_ipc, mlo_ipc_msg_t * msg)
{
	wl_mlo_ipc_map_t * map;
	uint8	new_mlc_state;
	uint8	mlo_ap_bm = mlo_ipc_get_ap_bm();
	uint8   mlo_down_ap_bm = mlo_ipc_get_mlo_down_ap_bm();
	uint8   mlo_up_ap_bm = mlo_ap_bm & ~(mlo_down_ap_bm);
	uint8   bcast_ap_bm = mlo_ap_bm;
	uint8   mlo_disable_ap_bm = mlo_ipc_get_mlo_disable_ap_bm();

	map = wl_mlo_ipc->map;

	WL_ERROR(("wl%d: %s: Process MAP msg::id[%d] mlc_state[%d] mlo_down_ap_bm 0x%x\n",
		wl_mlo_ipc->ap_unit, __FUNCTION__, msg->id, map->mlc_state, mlo_down_ap_bm));

	switch (msg->id) {
		case MLO_IPC_MSG_ID_ATTACH:
			new_mlc_state = mlo_ipc_mlc_bind_e;
			break;

		case MLO_IPC_MSG_ID_BIND:
			if ((map->mlc_state != mlo_ipc_mlc_bind_e) &&
				(map->mlc_state != mlo_ipc_mlc_active_e)) {
				WL_ERROR(("wl%d: %s: Unexpected msg::id[%d] mlc_state[%d]\n",
					wl_mlo_ipc->ap_unit, __FUNCTION__,
					msg->id, map->mlc_state));
				ASSERT(0);
				return;
			}

			// Check if state transition is received from all MLO AP's
			if (mlo_ap_bm != msg->req_ap_bm) {
				return; // Wait for event from all MLO AP's
			}

			new_mlc_state = mlo_ipc_mlc_link_e;
			break;

		case MLO_IPC_MSG_ID_LINK:
			if ((map->mlc_state != mlo_ipc_mlc_link_e) &&
				(map->mlc_state != mlo_ipc_mlc_active_e)) {
				WL_ERROR(("wl%d: %s: Unexpected msg::id[%d] mlc_state[%d]\n",
					wl_mlo_ipc->ap_unit, __FUNCTION__,
					msg->id, map->mlc_state));
				ASSERT(0);
				return;
			}

			// Check if state transition is received from all MLO AP's
			if (mlo_ap_bm != msg->req_ap_bm) {
				return; // Wait for event from all MLO AP's
			}

			new_mlc_state = mlo_ipc_mlc_bridge_e;
			break;

		case MLO_IPC_MSG_ID_BRIDGE:
			if ((map->mlc_state != mlo_ipc_mlc_bridge_e) &&
				(map->mlc_state != mlo_ipc_mlc_active_e)) {
				WL_ERROR(("wl%d: %s: Unexpected msg::id[%d] mlc_state[%d]\n",
					wl_mlo_ipc->ap_unit, __FUNCTION__,
					msg->id, map->mlc_state));
				ASSERT(0);
				return;
			}

			// Check if state transition is received from all MLO AP's
			if (mlo_ap_bm != msg->req_ap_bm) {
				return; // Wait for event from all MLO AP's
			}

			new_mlc_state = mlo_ipc_mlc_sync_e;
			break;

		case MLO_IPC_MSG_ID_SYNC:
			if (map->mlc_state != mlo_ipc_mlc_sync_e) {
				WL_ERROR(("wl%d: %s: Unexpected msg::id[%d] mlc_state[%d]\n",
					wl_mlo_ipc->ap_unit, __FUNCTION__,
					msg->id, map->mlc_state));
				ASSERT(0);
				return;
			}

			// Check if state transition is received from all MLO AP's
			if ((mlo_up_ap_bm & ~mlo_disable_ap_bm) != msg->req_ap_bm) {
				return; // Wait for event from all MLO AP's
			}

			new_mlc_state = mlo_ipc_mlc_ready_e;
			bcast_ap_bm = mlo_up_ap_bm;
			break;

		case MLO_IPC_MSG_ID_TRAP:
			new_mlc_state = mlo_ipc_mlc_halt_e;
			bcast_ap_bm = mlo_up_ap_bm;
			break;

		case MLO_IPC_MSG_ID_DOWN_REQ:
			ASSERT(map->mlc_state == mlo_ipc_mlc_active_e);
			/* Perform MLO_SUSPEND on all MLO links */
			new_mlc_state = mlo_ipc_mlc_suspend_e;
			map->next_state = mlo_ipc_mlc_down_e;
			bcast_ap_bm = mlo_up_ap_bm;
			break;
#if defined(BCMMLO_GR)
		case MLO_IPC_MSG_ID_BH_REQ:
		case MLO_IPC_MSG_ID_BH_HALT_REQ:
			if (map->mlc_state != mlo_ipc_mlc_active_e) {
				WL_ERROR(("wl%d: %s: Ignoring msg::id[%d] state[%d]\n",
					wl_mlo_ipc->ap_unit, __FUNCTION__, msg->id,
					map->mlc_state));
				return;
			}
			if (msg->id == MLO_IPC_MSG_ID_BH_REQ) {
				new_mlc_state = mlo_ipc_mlc_suspend_e;
			} else {
				new_mlc_state = mlo_ipc_mlc_suspend_halt_e;
			}
			map->next_state = mlo_ipc_mlc_bh_e;
			bcast_ap_bm = mlo_up_ap_bm;
			break;
#endif /* BCMMLO_GR */

		case MLO_IPC_MSG_ID_DOWN_BH_REQ:
			ASSERT(map->mlc_state == mlo_ipc_mlc_active_e);
			new_mlc_state = mlo_ipc_mlc_suspend_e;
			map->next_state = mlo_ipc_mlc_down_bh_e;
			bcast_ap_bm = mlo_up_ap_bm;
			break;

		case MLO_IPC_MSG_ID_SUSPEND:
			if ((map->mlc_state != mlo_ipc_mlc_suspend_e) &&
				(map->mlc_state != mlo_ipc_mlc_suspend_halt_e)) {
				WL_ERROR(("wl%d: %s: Unexpected msg::id[%d] state[%d]\n",
					wl_mlo_ipc->ap_unit, __FUNCTION__, msg->id,
					map->mlc_state));
				ASSERT(map->mlc_state == mlo_ipc_mlc_suspend_e ||
					map->mlc_state == mlo_ipc_mlc_suspend_halt_e);
				return;
			}

			// Check if state transition is received from all MLO AP's
			if (mlo_up_ap_bm != msg->req_ap_bm) {
				return;
			}

			new_mlc_state = map->next_state;
			break;

		case MLO_IPC_MSG_ID_DOWN:
			if (map->mlc_state != mlo_ipc_mlc_down_e) {
				WL_ERROR(("wl%d: %s: Unexpected msg::id[%d] state[%d]\n",
					wl_mlo_ipc->ap_unit, __FUNCTION__, msg->id,
					map->mlc_state));
				ASSERT(map->mlc_state == mlo_ipc_mlc_down_e);
				return;
			}
			new_mlc_state = mlo_ipc_mlc_down_complete_e;
			map->next_state = mlo_ipc_mlc_ready_e;
			bcast_ap_bm = mlo_up_ap_bm;
			break;

#if defined(BCMMLO_GR)
		case MLO_IPC_MSG_ID_BH:
			if (map->mlc_state != mlo_ipc_mlc_bh_e) {
				WL_ERROR(("wl%d: %s: Unexpected msg::id[%d] state[%d]\n",
					wl_mlo_ipc->ap_unit, __FUNCTION__, msg->id,
					map->mlc_state));
				ASSERT(map->mlc_state == mlo_ipc_mlc_bh_e);
				return;
			}
			new_mlc_state = mlo_ipc_mlc_bh_complete_e;
			map->next_state = mlo_ipc_mlc_ready_e;
			bcast_ap_bm = mlo_up_ap_bm;
			break;
#endif /* BCMMLO_GR */

		case MLO_IPC_MSG_ID_DOWN_BH:
			if (map->mlc_state != mlo_ipc_mlc_down_bh_e) {
				WL_ERROR(("wl%d: %s: Unexpected msg::id[%d] state[%d]\n",
					wl_mlo_ipc->ap_unit, __FUNCTION__, msg->id,
					map->mlc_state));
				ASSERT(map->mlc_state == mlo_ipc_mlc_down_bh_e);
				return;
			}
			new_mlc_state = mlo_ipc_mlc_down_bh_complete_e;
			map->next_state = mlo_ipc_mlc_ready_e;
			/* broadcast to the APs which are MLO up before or after mlo down/up */
			bcast_ap_bm = mlo_up_ap_bm | (mlo_ap_bm & ~map->next_mlo_down_ap_bm);
			mlo_ipc_set_mlo_down_ap_bm(map->next_mlo_down_ap_bm);
			break;

		case MLO_IPC_MSG_ID_UP_REQ:
			if (map->mlc_state < mlo_ipc_mlc_sync_e) {
				WL_ERROR(("wl%d: %s: Unexpected msg::id[%d] state[%d]\n",
					wl_mlo_ipc->ap_unit, __FUNCTION__, msg->id,
					map->mlc_state));
				return;
			}

			if (map->mlc_state == mlo_ipc_mlc_active_e) {
				new_mlc_state = mlo_ipc_mlc_suspend_e;
				map->next_state = mlo_ipc_mlc_down_bh_e;
				bcast_ap_bm = wl_mlo_ipc_map_mlo_up_ready_ap_bm(wl,
					mlo_up_ap_bm);
			} else {
				new_mlc_state = mlo_ipc_mlc_up_e;
				bcast_ap_bm = wl_mlo_ipc_map_mlo_up_ready_ap_bm(wl,
					(bcast_ap_bm & ~(map->next_mlo_down_ap_bm)));
				mlo_ipc_set_mlo_down_ap_bm(map->next_mlo_down_ap_bm);
			}
			break;

		case MLO_IPC_MSG_ID_ACTIVE:
			if (map->mlc_state != mlo_ipc_mlc_ready_e &&
				map->mlc_state != mlo_ipc_mlc_down_bh_complete_e) {
				WL_ERROR(("wl%d: %s: Unexpected msg::id[%d] state[%d]\n",
					wl_mlo_ipc->ap_unit, __FUNCTION__, msg->id,
					map->mlc_state));
				ASSERT(0);
				return;
			}

			// Check if state transition is received from all MLO AP's
			if (mlo_up_ap_bm != msg->req_ap_bm) {
				return; // Wait for event from all MLO AP's
			}

			new_mlc_state = mlo_ipc_mlc_active_e;
			bcast_ap_bm = mlo_up_ap_bm;
			break;

		default:
			WL_ERROR(("wl%d: %s: Invalid msg::id[%d]\n",
				wl_mlo_ipc->ap_unit, __FUNCTION__, msg->id));
			ASSERT(0);
			return;
	}

	if (new_mlc_state == mlo_ipc_mlc_down_e ||
#if defined(BCMMLO_GR)
		new_mlc_state == mlo_ipc_mlc_bh_e ||
#endif /* BCMMLO_GR */
		new_mlc_state == mlo_ipc_mlc_down_bh_e ||
		FALSE) {
		goto map_state_transition;
	}

	WL_ERROR(("wl%d: %s: Broadcasting state[%d] transition to MLO AP bm 0x%x\n",
		wl_mlo_ipc->ap_unit, __FUNCTION__, new_mlc_state, bcast_ap_bm));

	wl_mlo_ipc_map_state_broadcast(wl, new_mlc_state, bcast_ap_bm);

map_state_transition:
	// Process state change in MAP
	if (!((map->mlc_state == mlo_ipc_mlc_active_e) && (new_mlc_state < mlo_ipc_mlc_ready_e)) &&
		(new_mlc_state != mlo_ipc_mlc_up_e)) {
		map->mlc_state = new_mlc_state;
	}

	wl_mlo_ipc_state_change_process(wl, wl_mlo_ipc, new_mlc_state);

	// Reset request in progess
	msg->id = ~0;

	return;
} // wl_mlo_ipc_map_msg_process()

static uint8
wl_mlo_ipc_map_mlo_down_process(wl_info_t *wl, wl_mlo_ipc_t *wl_mlo_ipc,
	uint8 req_ap_unit, bool mlo_up)
{
	uint8 mlo_ap_bm = mlo_ipc_get_ap_bm();
	uint8 mlo_down_ap_bm = mlo_ipc_get_mlo_down_ap_bm();
	uint8 mlo_disable_ap_bm = mlo_ipc_get_mlo_disable_ap_bm();
	uint8 ap_unit;
	uint8 map_ap_unit = wl_mlo_ipc->ap_unit;

	if (mlo_up) {
		mlo_ap_bm = wl_mlo_ipc_map_mlo_up_ready_ap_bm(wl, mlo_ap_bm);
		if ((req_ap_unit != map_ap_unit) &&
			(mlo_down_ap_bm & NBITVAL(map_ap_unit)) == 0) {
			/* enable MLO for the requested AAP if MLO on MAP is enabled */
			mlo_down_ap_bm &= ~NBITVAL(req_ap_unit);
		} else {
			/* enable MLO excluding the force disabled units */
			for (ap_unit = 0; ap_unit < PCIE_IPC_AP_UNIT_MAX; ap_unit++) {
				if (!(mlo_ap_bm & NBITVAL(ap_unit)) ||
					(mlo_disable_ap_bm & NBITVAL(ap_unit))) {
					continue;
				}
				mlo_down_ap_bm &= ~NBITVAL(ap_unit);
			}
		}
	} else {
		if (req_ap_unit != map_ap_unit) {
			/* disable MLO for the requested AAP */
			mlo_down_ap_bm |= NBITVAL(req_ap_unit);
		} else {
			/* disable MLO for all MLO APs */
			mlo_down_ap_bm |= mlo_ap_bm;
		}
	}

	return mlo_down_ap_bm;
}

/** Check and process messages from MAP msg queue. */
static bool
wl_mlo_ipc_map_msg_queue_process(wl_info_t *wl, wl_mlo_ipc_t * wl_mlo_ipc, bool stoppable)
{
	mlo_ipc_msg_t * msg;
	mlo_ipc_msg_queue_t * msg_queue;
	wl_mlo_ipc_map_t * map;
	dll_t * item;
	bool first = TRUE;
	bool new_req;

	msg_queue = MLO_IPC_MSG_QUEUE();
	map = wl_mlo_ipc->map;

	ASSERT(WL_IS_MLO_MAP(wl));

	while (1) {
		MLO_IPC_MSG_QUEUE_LOCK(); // ++++++++++++++++++++++++++++++++++++++++++++++++++++++

		if (dll_empty(&msg_queue->active_list)) {
			MLO_IPC_MSG_QUEUE_UNLK();
			// No messages to process, don't reschedule
			return FALSE;
		}

		// To avoid worklet thrashing, always process at least one message before stopping
		if (stoppable && !first && worklet_should_stop(wl->osh, NULL)) {
			MLO_IPC_MSG_QUEUE_UNLK();
			// Reschedule for next message
			return TRUE;
		}
		first = FALSE;
		new_req = FALSE;

		item = dll_head_p(&msg_queue->active_list);
		msg = container_of(item, mlo_ipc_msg_t, node);
		// Remove the msg node from active list
		dll_delete(&msg->node);
		msg_queue->dequeue_cnt++;

		btrace(wl->osh, BTRACE_EVT_CAT_MLO_MLC, BTRACE_EVT_TYPE_MLO_MAP_MSG_DEQUEUE,
			(msg->req_ap_bm) | (wl_mlo_ipc->ap_unit << 8) |
			(msg->id << 16)  | (msg->prio << 24));

		if ((msg->id == MLO_IPC_MSG_ID_SYNC) &&	wl_mlo_ipc_is_ready(wl)) {
			uint8 req_ap_bm = msg->req_ap_bm;
			WL_ERROR(("%s: id[%d] prio[%d] req_ap_bm[%x] SYNC complete but MAP "
				"is ready\n", __FUNCTION__, msg->id, msg->prio, msg->req_ap_bm));
			// Reset original msg and move it to the free list
			msg->prio = ~0;
			msg->req_ap_bm = 0;
			dll_append(&msg_queue->free_list, &msg->node);
			MLO_IPC_MSG_QUEUE_UNLK(); // ----------------------------------------------
			wl_mlo_ipc_map_state_broadcast(wl, mlo_ipc_mlc_ready_e, req_ap_bm);
			continue;
		} else if (map->msg.id == msg->id) {
			// Request in process. Copy the udpated msg values
			map->msg.req_ap_bm |= msg->req_ap_bm;
		} else {
			// New request. Get full message
			map->msg = *msg;
			new_req = TRUE;
		}

		WL_ERROR(("wl%d: %s: id[%d] prio[%d] req_ap_bm[%x]\n",
			wl_mlo_ipc->ap_unit, __FUNCTION__,
			msg->id, msg->prio, msg->req_ap_bm));

		// Reset original msg and move it to the free list
		msg->prio = ~0;
		msg->req_ap_bm = 0;
		dll_append(&msg_queue->free_list, &msg->node);

		// Delete low priority messages in queue on receiving a High priority message
		if (map->msg.prio == MLO_IPC_MSG_PRIO_HIGH) {
			dll_t * next;

			for (item = dll_head_p(&msg_queue->active_list);
				!dll_end(&msg_queue->active_list, item); item = next) {
				next = dll_next_p(item);

				msg = container_of(item, mlo_ipc_msg_t, node);

				if (msg->prio == MLO_IPC_MSG_PRIO_LOW) {
					// Reset and move it to the free list
					dll_delete(&msg->node);
					msg_queue->dequeue_cnt++;

					msg->prio = ~0;
					msg->req_ap_bm = 0;
					dll_append(&msg_queue->free_list, &msg->node);
				}
			}
		}

		MLO_IPC_MSG_QUEUE_UNLK(); // ------------------------------------------------------

		if (new_req) {
			if (map->msg.id == MLO_IPC_MSG_ID_DOWN_REQ ||
				map->msg.id == MLO_IPC_MSG_ID_BH_REQ ||
				map->msg.id == MLO_IPC_MSG_ID_BH_HALT_REQ ||
				map->msg.id == MLO_IPC_MSG_ID_DOWN_BH_REQ ||
				map->msg.id == MLO_IPC_MSG_ID_UP_REQ) {
				uint8 req_ap_unit = bcm_find_fsb(map->msg.req_ap_bm);
				ASSERT(req_ap_unit > 0);
				// Keep the requesting AP unit with DOWN and BH requests
				map->gr_req_ap_unit = req_ap_unit - 1;
				if (map->msg.id == MLO_IPC_MSG_ID_UP_REQ) {
					map->next_mlo_down_ap_bm =
						wl_mlo_ipc_map_mlo_down_process(wl,
						wl_mlo_ipc, map->gr_req_ap_unit, TRUE);
				} else if (map->msg.id == MLO_IPC_MSG_ID_DOWN_BH_REQ) {
					map->next_mlo_down_ap_bm =
						wl_mlo_ipc_map_mlo_down_process(wl,
						wl_mlo_ipc, map->gr_req_ap_unit, FALSE);
				} else {
					map->next_mlo_down_ap_bm = mlo_ipc_get_mlo_down_ap_bm();
				}
			} else if (map->msg.id != MLO_IPC_MSG_ID_SUSPEND &&
				map->msg.id != MLO_IPC_MSG_ID_DOWN &&
				map->msg.id != MLO_IPC_MSG_ID_BH &&
				map->msg.id != MLO_IPC_MSG_ID_DOWN_BH) {
				map->gr_req_ap_unit = (uint8)AP_UNIT_INV;
			}
		}

		wl_mlo_ipc_map_msg_process(wl, wl_mlo_ipc, &map->msg);
	}

	// All messages processed, don't reschedule
	return FALSE;
}

/**
 * Worklet callback function for processing MAP message queue.
 *
 * New messages are available in msg queue.
 *
 * @param cbdata		Context as specified during registration.
 * @return			TRUE to reschedule.
 */

static bool
wl_mlo_ipc_map_msg_queue_worklet(void *cbdata)
{
	wl_info_t *wl = (wl_info_t*)cbdata;

	if (WL_IS_MLO_MAP(wl)) {
		/* Reschedule if more to do */
		return wl_mlo_ipc_map_msg_queue_process(wl, WL_MLO_IPC(wl), TRUE);
	}

	/* Don't reschedule */
	return FALSE;
}

/** Callback registered with MAP invoked to inform state transition */
static void
wl_mlo_ipc_aap_state_change_cb(int ap_unit, uint8 mlc_state, void * data)
{
	wl_info_t       *wl;
	wl_mlo_ipc_t	* wl_mlo_ipc;

	wl = (wl_info_t *) data;
	wl_mlo_ipc = WL_MLO_IPC(wl);

	WL_ERROR(("wl%d: %s: data[%p] mlc_state[%u]\n",
		wl_mlo_ipc->ap_unit, __FUNCTION__, data, mlc_state));

	if (!WL_LOCK_TRY(wl)) { /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
		WL_ERROR(("wl%d: %s: unable to grab perim lock\n", wl_mlo_ipc->ap_unit,
			__FUNCTION__));
		return;
	}

	if ((wl_mlo_ipc->req_mlc_state != mlo_ipc_mlc_reset_e) &&
		(mlc_state != mlo_ipc_mlc_halt_e)) {
		WL_ERROR(("wl%d: %s: req_mlc_state[%u]:%s not being served "
			"but new request[%u]:%s comes\n",
			wl_mlo_ipc->ap_unit, __FUNCTION__, wl_mlo_ipc->req_mlc_state,
			__mlo_ipc_mlc_state_str[wl_mlo_ipc->req_mlc_state],
			mlc_state, __mlo_ipc_mlc_state_str[mlc_state]));
		ASSERT(0);
	}

	WL_INFORM(("%s: ap_unit[%d] data[%p] mlc_state[%u]\n",
		__FUNCTION__, wl_mlo_ipc->ap_unit, data, mlc_state));

	wl_mlo_ipc->req_mlc_state = mlc_state;

	WL_UNLOCK(wl); /* -------------------------------------------------------- */

	worklet_schedule(wl_mlo_ipc->worklet_state_change);
} // wl_mlo_ipc_aap_state_change_cb()

static int
wl_mlo_ipc_set_mlc_state(wl_mlo_ipc_t * wl_mlo_ipc, mlo_ipc_mlc_state_t mlc_state)
{
	int ret = BCME_OK;

	wl_mlo_ipc->mlc_state = mlc_state;

	mlo_ipc_set_mlc_state(wl_mlo_ipc->ap_unit, mlc_state);

	return ret;
} /* wl_mlo_ipc_set_mlc_state() */

/* Process new state transition request for MLO AP */
static void
wl_mlo_ipc_state_change_process(wl_info_t *wl, wl_mlo_ipc_t * wl_mlo_ipc, uint8 mlc_state)
{
	int ap_unit = wl_mlo_ipc->ap_unit;
	wlc_pub_t *wlc_pub = wl->pub;

	BCM_REFERENCE(ap_unit);
	BCM_REFERENCE(__mlo_ipc_mlc_state_str);
	WL_ERROR(("wl%d: %s: current %s enters %s\n",
		ap_unit, __FUNCTION__, __mlo_ipc_mlc_state_str[wl_mlo_ipc->mlc_state],
		__mlo_ipc_mlc_state_str[mlc_state]));

	btrace(wl->osh, BTRACE_EVT_CAT_MLO_MLC, BTRACE_EVT_TYPE_MLO_STATE_CHANGE_START,
		(ap_unit & 0xff) | (mlc_state << 8) | (wl_mlo_ipc->mlc_state) << 16);

	switch (mlc_state) {
		case mlo_ipc_mlc_reset_e:
			/* Ignore this state since it may have been reset in the uninit path */
			WL_ERROR(("wl%d: %s: Ignoring unexpected state[%d]\n",
				ap_unit, __FUNCTION__, mlc_state));
			break;
		case mlo_ipc_mlc_bind_e:
			if (wl_mlo_ipc->mlc_state != mlo_ipc_mlc_active_e) {
				wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, mlc_state);
			}

			if (mlc_bind_mlo_ipc(wlc_pub_2_mlc_dev(wl->pub)) != BCME_OK) {
				WL_ERROR(("MLC bind mlo ipc failed\n"));
				ASSERT(0);
			}
			wl_mlo_ipc_process_event(wl, mlo_ipc_mlc_bind_e);
			break;

		case mlo_ipc_mlc_link_e:
			if (wl_mlo_ipc->mlc_state != mlo_ipc_mlc_active_e) {
				wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, mlc_state);
			}

			/* Start MLC_LINK state with the mlc_dev */
			if (mlc_link_mlo_ipc(wlc_pub_2_mlc_dev(wlc_pub)) != BCME_OK) {
				WL_ERROR(("MLC link mlo ipc failed\n"));
				ASSERT(0);
			}
#ifdef HWSPC_MLO_BUILD
			if (HWSPC_ENAB(wlc_pub)) {
				hwspc_mlo_preconfig(wlc_pub_2_hwspc_dev(wlc_pub));
			}
#endif /* HWSPC_MLO_BUILD */
			wl_mlo_ipc_process_event(wl, mlo_ipc_mlc_link_e);
			break;

		case mlo_ipc_mlc_bridge_e:
			if (wl_mlo_ipc->mlc_state != mlo_ipc_mlc_active_e) {
				wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, mlc_state);
			}

			/* Host bridge setup */
#if defined(BCM_ROUTER) && !defined(DEVTREE_CONFIGURED_PCIE_MLC_BRIDGE)
			if (BUSTYPE(wlc_pub->sih->bustype) == PCI_BUS) {
				if (wl_pcie_bus_bridge_init(wl) != BCME_OK) {
					WL_ERROR(("PCIE RC Bridge not supported\n"));
					ASSERT(0);
					break;
				}
			}
#endif /* BCM_ROUTER && !DEVTREE_CONFIGURED_PCIE_MLC_BRIDGE */
			wl_mlo_ipc_process_event(wl, mlo_ipc_mlc_bridge_e);
			break;

		case mlo_ipc_mlc_sync_e:
			if (wl_mlo_ipc->mlc_state != mlo_ipc_mlc_active_e) {
				wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, mlc_state);

#if defined(WL_SMAC) && defined(WL_MLO)
				/* Inform SYNC to MAP if icc link is ready
				 * else defer sync event to wl up
				 */
				if (!ICC_ENAB(wlc_pub) ||
					wlc_icc_is_link_ready(wlc_pub->wlc))
#endif /* WL_SMAC && WL_MLO */
				{
					wl_mlo_ipc_process_event(wl, mlo_ipc_mlc_sync_e);
				}
			}
			mlc_sync_mlo_ipc(wlc_pub_2_mlc_dev(wlc_pub));
			break;

		case mlo_ipc_mlc_ready_e:
			wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, mlc_state);
#ifdef WL_MLO
			wlc_mlo_ready_all(wlc_pub->wlc);
#endif /* WL_MLO */
			mlc_ready_mlo_ipc(wlc_pub_2_mlc_dev(wlc_pub));
			break;

		case mlo_ipc_mlc_suspend_e:
		case mlo_ipc_mlc_suspend_halt_e:
			WL_ERROR(("wl%d: %s: MLO_SUSPEND request\n", ap_unit, __FUNCTION__));
			wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, mlc_state);
			ASSERT(!wl_mlo_ipc->suspended);
			wl_mlo_ipc->suspended = TRUE;
			if (mlc_state == mlo_ipc_mlc_suspend_e) {
				wlc_mlo_ipc_process_state_change(wl->wlc,
					mlc_state_suspend_e);
			} else {
				wlc_mlo_ipc_process_state_change(wl->wlc,
					mlc_state_suspend_halt_e);
			}
			break;

		case mlo_ipc_mlc_down_e:
			WL_ERROR(("wl%d: %s: MLO_IPC_DOWN request\n",
				ap_unit, __FUNCTION__));
			wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, mlc_state);
			wlc_mlo_ipc_down((void *)wl->wlc, wl_mlo_ipc->map->gr_req_ap_unit);
			break;

#if defined(BCMMLO_GR)
		case mlo_ipc_mlc_bh_e:
			WL_ERROR(("wl%d: %s: MLO_BH_E request\n",
				ap_unit, __FUNCTION__));
			wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, mlc_state);
			wlc_mlo_ipc_bh(wl->wlc, wl_mlo_ipc->map->gr_req_ap_unit);
			break;

#endif /* BCMMLO_GR */
		case mlo_ipc_mlc_down_bh_e:
			WL_ERROR(("wl%d: %s: MLO_IPC_DOWN_BH request\n",
				ap_unit, __FUNCTION__));
			wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, mlc_state);
			wlc_mlo_ipc_down_bh((void *)wl->wlc, wl_mlo_ipc->map->gr_req_ap_unit);
			break;

		case mlo_ipc_mlc_down_complete_e:
#if defined(BCMMLO_GR)
		case mlo_ipc_mlc_bh_complete_e:
#endif /* BCMMLO_GR */
		case mlo_ipc_mlc_down_bh_complete_e:
		{
			bool mlo_up = FALSE;

			wl_mlo_ipc->suspended = FALSE;

			WL_ERROR(("wl%d: %s: mlc_state %d continues with non-MLO %s\n",
				ap_unit, __FUNCTION__, mlc_state,
				(mlc_state == mlo_ipc_mlc_down_complete_e) ? "down" : "bh"));

			/* bring up MLO, resume the ioctl after MLO_ACTIVE */
			if ((mlc_state == mlo_ipc_mlc_down_bh_complete_e) &&
				(mlo_ipc_get_sys_mlo_down(ap_unit) == 0)) {
				mlo_up = TRUE;
			}

			if (wl_mlo_ipc_is_ready(wl)) {
				uint8 new_mlc_state;

				if (mlo_up) {
					/* keep not ready to ignore new mlo ipc request */
					new_mlc_state = mlc_state;
				} else {
					/* MLO down is complete so revert the state to mlc_ready */
					new_mlc_state = mlo_ipc_mlc_ready_e;
				}

				if (WL_IS_MLO_MAP(wl)) {
					wl_mlo_ipc->map->mlc_state = new_mlc_state;
				}
				wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, new_mlc_state);
			}

			if (mlo_up) {
				mlo_active_bm_update(wl->wlc->mlc_dev);
				wlc_mlo_up_bh(wl->wlc);
				break;
			}

			if (wl_mlo_ipc->wl_down_pending) {
				ASSERT(wl_mlo_ipc->ioc_pending == FALSE);
				/* Resume and continue iovar processig for non-MLO (wl down) */
				wl_mlo_ipc->wl_down_pending = FALSE;

				if (atomic_read(&wl->reschedule) == 1)  {
					WL_ERROR(("wl%d: %s: MLO DOWN complete, continues with"
						" ioctl_worklet\n", ap_unit, __FUNCTION__));
					atomic_dec(&wl->reschedule);
					worklet_schedule(wl->ioctl_worklet);
				} else {
					wl_mlo_ipc->ioc_complete = 1;
					wl_mlo_ipc_wake(wl);
				}
			} else {
#if defined(BCMMLO_GR)
				if (mlc_state == mlo_ipc_mlc_bh_complete_e) {
					mlo_active_bm_update(wl->wlc->mlc_dev);
					wlc_do_init(wl->wlc);
				} else
#endif
				if (mlc_state == mlo_ipc_mlc_down_bh_complete_e) {
					mlo_active_bm_update(wl->wlc->mlc_dev);
					wlc_mlo_set_mlo_down(wl->wlc, TRUE);
					wlc_do_init(wl->wlc);
				} else {
					wlc_do_down(wl->wlc);
				}

				/* Resume processing of iovar requested when
				 * MLO_IPC (DOWN/BH) in progress
				 */
				if (wl_mlo_ipc->ioc_pending) {
					wl_mlo_ipc->ioc_pending = FALSE;
					wl_mlo_ipc->ioc_complete = 1;
					wl_mlo_ipc_wake(wl);
				}
			}

			break;
		}

		case mlo_ipc_mlc_up_e:
		{
			WL_ERROR(("wl%d: %s: MLO_UP request\n", ap_unit, __FUNCTION__));

			/* Bring MLO up on all xAPs */
			wlc_mlo_up_bh(wl->wlc);
			break;
		}

		case mlo_ipc_mlc_halt_e:

			/* Send mlo_ipc_mlc_halt_e state event to dongle except to the AP
			 * in which Firmware Trap detected.
			 */
			if (wl_mlo_ipc->mlc_state != mlo_ipc_mlc_trap_e) {
				WL_ERROR(("wl%d: %s: MLO TRAP notify\n", ap_unit, __FUNCTION__));
				wl_mlo_ipc_process_event(wl, mlo_ipc_mlc_halt_e);
			}

			wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, mlc_state);
			break;

		case mlo_ipc_mlc_active_e:
			WL_ERROR(("wl%d: %s: is MLO_ACTIVE\n", ap_unit, __FUNCTION__));
			wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, mlc_state);

			if (wl_mlo_ipc->wl_down_pending) {
				ASSERT(wl_mlo_ipc->ioc_pending == FALSE);
				/* Resume and continue iovar processig */
				wl_mlo_ipc->wl_down_pending = FALSE;
				wl_mlo_ipc->ioc_complete = 1;
				wl_mlo_ipc_wake(wl);
			} else {
				/* Resume processing of iovar requested */
				if (wl_mlo_ipc->ioc_pending) {
					wl_mlo_ipc->ioc_pending = FALSE;
					wl_mlo_ipc->ioc_complete = 1;
					wl_mlo_ipc_wake(wl);
				}
			}

			if (wl_mlo_ipc->active_state_pending) {
				wl_mlo_ipc->active_state_done = 1;
				WL_ERROR(("wl%d: %s: MARKING ACTIVE_STATE_DONE\n",
					wl->pub->unit, __FUNCTION__));
				wl_mlo_ipc_wake(wl);
			}
			break;

		default:
			WL_ERROR(("wl%d: %s: Invalid state[%d]\n",
				ap_unit, __FUNCTION__, mlc_state));
			ASSERT(0);
			break;
	}

	btrace(wl->osh, BTRACE_EVT_CAT_MLO_MLC, BTRACE_EVT_TYPE_MLO_STATE_CHANGE_END);
} // wl_mlo_ipc_state_change_process()

/**
 * Worklet callback function for processing MLC state changes.
 *
 * @param cbdata		Context as specified during registration.
 * @return			TRUE to reschedule.
 */

static bool
wl_mlo_ipc_state_change_worklet(void *cbdata)
{
	wl_info_t *wl = (wl_info_t*)cbdata;
	wl_mlo_ipc_t *wl_mlo_ipc = WL_MLO_IPC(wl);

	if (!WL_IS_MLO_MAP(wl)) {
		uint8 state = wl_mlo_ipc->req_mlc_state;
		wl_mlo_ipc->req_mlc_state = mlo_ipc_mlc_reset_e;
		wl_mlo_ipc_state_change_process(wl, wl_mlo_ipc, state);
	}

	/* Don't reschedule */
	return FALSE;
}

/* Mapping WLAN MLC_STATE to HND MLO_IPC state */
static uint8
wl_mlo_ipc_mlc_state_to_ipc_state(uint8 mlc_state)
{
	uint8 mlo_ipc_state = mlo_ipc_mlc_reset_e;

	switch (mlc_state) {
	case mlc_state_attach_e:
		mlo_ipc_state = mlo_ipc_mlc_attach_e;
		break;
	case mlc_state_bind_e:
		mlo_ipc_state = mlo_ipc_mlc_bind_e;
		break;
	case mlc_state_link_e:
		mlo_ipc_state = mlo_ipc_mlc_link_e;
		break;
	case mlc_state_bridge_e:
		mlo_ipc_state = mlo_ipc_mlc_bridge_e;
		break;
	case mlc_state_sync_e:
		mlo_ipc_state = mlo_ipc_mlc_sync_e;
		break;
	case mlc_state_ready_e:
		mlo_ipc_state = mlo_ipc_mlc_ready_e;
		break;
	case mlc_state_halt_e:
		mlo_ipc_state = mlo_ipc_mlc_halt_e;
		break;
	case mlc_state_suspend_e:
		mlo_ipc_state = mlo_ipc_mlc_suspend_e;
		break;
	case mlc_state_suspend_halt_e:
		mlo_ipc_state = mlo_ipc_mlc_suspend_halt_e;
		break;
	case mlc_state_down_e:
		mlo_ipc_state = mlo_ipc_mlc_down_e;
		break;
	case mlc_state_active_e:
		mlo_ipc_state = mlo_ipc_mlc_active_e;
		break;
#if defined(BCMMLO_GR)
	case mlc_state_bh_req_e:
		mlo_ipc_state = mlo_ipc_mlc_bh_req_e;
		break;
	case mlc_state_bh_halt_req_e:
		mlo_ipc_state = mlo_ipc_mlc_bh_halt_req_e;
		break;
	case mlc_state_bh_e:
		mlo_ipc_state = mlo_ipc_mlc_bh_e;
		break;
#endif /* BCMMLO_GR */
	case mlc_state_down_bh_e:
		mlo_ipc_state = mlo_ipc_mlc_down_bh_e;
		break;

	default:
		WL_ERROR(("Invalid mlc_state %d\n", mlc_state));
		break;
	}

	return mlo_ipc_state;
}

/**
 * Process the mlo_ipc event received from wl layer, which results in a message being sent to the
 * 'other' MLO APSTA.
 */
int
wl_mlo_ipc_process_event(wl_info_t *wl, uint8 mlo_ipc_state)
{
	wl_mlo_ipc_t	* wl_mlo_ipc;
	uint8	msg_id;
	uint8	msg_prio;
	mlo_ipc_generic_cb_t generic_cb;
	void	*map_data;
	uint8	ap_unit_map, ap_unit;

	if (!WL_IS_MLO_AP(wl)) {
		return BCME_ERROR;
	}

	if (WL_IS_MLO_MAP(wl)) {
		uint8 mlo_ap_bm = mlo_ipc_get_ap_bm();
		uint8 mlo_down_ap_bm = mlo_ipc_get_mlo_down_ap_bm();
		/*
		* NIC shouldn't be set to MAP in NIC/FD mlo config.
		* When exchanging initial messages through IPC after each AP is configured,
		* it will detect config error during mlo initialization.
		*/

		for (ap_unit = 0; ap_unit < PCIE_IPC_AP_UNIT_MAX; ap_unit++) {
			/* ignore FD MAP role check if MLO is down or it was powered down */
			if ((mlo_ap_bm & NBITVAL(ap_unit)) == 0 ||
				(mlo_down_ap_bm & NBITVAL(ap_unit))) {
				continue;
			}

			if (mlo_ipc_get_ap_op_mode(ap_unit) == PCIE_IPC_MLO_OPMODE_FD) {
				WL_PRINT(("%s: FD should be MAP in bilingual mlo modes\n",
					__FUNCTION__));
				ASSERT(0);
				return BCME_UNSUPPORTED;
			}
		}
	}

	wl_mlo_ipc = WL_MLO_IPC(wl);

	WL_ERROR(("wl%d: %s: mlo_ipc_state[%d]\n",
		wl_mlo_ipc->ap_unit, __FUNCTION__, mlo_ipc_state));

	switch (mlo_ipc_state) {
		case mlo_ipc_mlc_attach_e:
			msg_id = MLO_IPC_MSG_ID_ATTACH;
			msg_prio = MLO_IPC_MSG_PRIO_LOW;
			break;

		case mlo_ipc_mlc_bind_e:
			msg_id = MLO_IPC_MSG_ID_BIND;
			msg_prio = MLO_IPC_MSG_PRIO_LOW;
			break;

		case mlo_ipc_mlc_link_e:
			msg_id = MLO_IPC_MSG_ID_LINK;
			msg_prio = MLO_IPC_MSG_PRIO_LOW;
			break;

		case mlo_ipc_mlc_bridge_e:
			msg_id = MLO_IPC_MSG_ID_BRIDGE;
			msg_prio = MLO_IPC_MSG_PRIO_LOW;
			break;

		case mlo_ipc_mlc_sync_e:
			msg_id = MLO_IPC_MSG_ID_SYNC;
			msg_prio = MLO_IPC_MSG_PRIO_LOW;
			break;

		case mlo_ipc_mlc_trap_e:
			WL_ERROR(("wl%d: reporting a dongle TRAP\n", wl_mlo_ipc->ap_unit));

			/* If a trap event happened while MLO is down, don't inform other
			 * interfaces.
			 */
			if (mlo_ipc_get_sys_mlo_down(wl_mlo_ipc->ap_unit)) {
				WL_ERROR(("wl%d: MLO is already down\n", wl_mlo_ipc->ap_unit));
				return BCME_ERROR;
			}

			/* If a trap event happened before, don't bother to halt other
			 * interfaces again.
			 */
			if (wl_mlo_ipc->mlc_state == mlo_ipc_mlc_halt_e) {
				return BCME_OK;
			}
			msg_id = MLO_IPC_MSG_ID_TRAP;
			msg_prio = MLO_IPC_MSG_PRIO_HIGH;
			wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, mlo_ipc_mlc_trap_e);
			break;

		case mlo_ipc_mlc_suspend_e:
			msg_id = MLO_IPC_MSG_ID_SUSPEND;
			msg_prio = MLO_IPC_MSG_PRIO_HIGH;
			break;

		case mlo_ipc_mlc_down_req_e:
			/* Hijacking the dongle event process routine for DOWN events */
			msg_id = MLO_IPC_MSG_ID_DOWN_REQ;
			msg_prio = MLO_IPC_MSG_PRIO_HIGH;
			break;

		case mlo_ipc_mlc_down_e:
			msg_id = MLO_IPC_MSG_ID_DOWN;
			msg_prio = MLO_IPC_MSG_PRIO_HIGH;
			break;
#if defined(BCMMLO_GR)
		case mlo_ipc_mlc_bh_req_e:
			/* Hijacking the dongle event process routine for BH events */
			msg_id = MLO_IPC_MSG_ID_BH_REQ;
			msg_prio = MLO_IPC_MSG_PRIO_HIGH;
			break;

		case mlo_ipc_mlc_bh_halt_req_e:
			/* Hijacking the dongle event process routine for BH with PSMWD */
			msg_id = MLO_IPC_MSG_ID_BH_HALT_REQ;
			msg_prio = MLO_IPC_MSG_PRIO_HIGH;
			break;

		case mlo_ipc_mlc_bh_e:
			msg_id = MLO_IPC_MSG_ID_BH;
			msg_prio = MLO_IPC_MSG_PRIO_HIGH;
			break;
#endif /* BCMMLO_GR */
		case mlo_ipc_mlc_down_bh_req_e:
			msg_id = MLO_IPC_MSG_ID_DOWN_BH_REQ;
			msg_prio = MLO_IPC_MSG_PRIO_HIGH;
			break;

		case mlo_ipc_mlc_down_bh_e:
			msg_id = MLO_IPC_MSG_ID_DOWN_BH;
			msg_prio = MLO_IPC_MSG_PRIO_HIGH;
			break;

		case mlo_ipc_mlc_up_req_e:
			msg_id = MLO_IPC_MSG_ID_UP_REQ;
			msg_prio = MLO_IPC_MSG_PRIO_HIGH;
			break;

		case mlo_ipc_mlc_active_e:
			msg_id = MLO_IPC_MSG_ID_ACTIVE;
			msg_prio = MLO_IPC_MSG_PRIO_HIGH;
			break;

		default:
			WL_ERROR(("wl%d %s: Unexpected mlo_ipc_state[%d] from wlc\n",
				wl_mlo_ipc->ap_unit, __FUNCTION__, mlo_ipc_state));
			return BCME_ERROR;
	}

	ap_unit_map = mlo_ipc_get_ap_unit_map();
	if ((generic_cb = mlo_ipc_get_generic_cb(ap_unit_map)) != NULL) {
		map_data = mlo_ipc_get_map_data();
		return generic_cb(MLO_IPC_CB_MAP_MSG_ENQ, map_data, ap_unit_map,
			(uint32)msg_id, (uint32)msg_prio, (uint32)(wl_mlo_ipc->ap_unit));
	} else {
		WL_ERROR(("wl%d %s: mlc_state[%d] generic_cb[%d] is not registered\n",
				wl_mlo_ipc->ap_unit, __FUNCTION__, mlo_ipc_state, ap_unit_map));
		return BCME_ERROR;
	}
} // wl_mlo_ipc_process_event()

void
wl_mlo_ipc_mlc_state_complete(wl_info_t *wl,  uint8 mlc_state)
{
	uint8 mlo_ipc_state;

	mlo_ipc_state = wl_mlo_ipc_mlc_state_to_ipc_state(mlc_state);

	/* For MLO BH, schedule a wlioctl request */
	if (mlo_ipc_state == mlo_ipc_mlc_bh_req_e) {
		wl_mlo_sched_bh(wl, FALSE);
	} else if (mlo_ipc_state == mlo_ipc_mlc_bh_halt_req_e) {
		wl_mlo_sched_bh(wl, TRUE);
	} else {
		wl_mlo_ipc_process_event(wl, mlo_ipc_state);
	}
}

int
wl_mlo_ipc_start(wl_info_t *wl, uint8 *mlo_ipc_started)
{
	wl_mlo_ipc_t	* wl_mlo_ipc;
	uint8	mlo_ap_bm; /* registered APs */
	uint8	mlo_active_bm, mlo_unit_bm = 0, ap_unit;
	int ret = BCME_OK;
	bool started = FALSE;

	if (!WL_IS_MLO_AP(wl)) {
		/* Non-MLO AP */
		goto out;
	}

	wl_mlo_ipc = WL_MLO_IPC(wl);
	wl_mlo_ipc_set_mlc_state(wl_mlo_ipc, mlo_ipc_mlc_attach_e);

	mlo_ap_bm = mlo_ipc_set_ap_bm(wl_mlo_ipc->ap_unit);

	for (ap_unit = 0; ap_unit < PCIE_IPC_AP_UNIT_MAX; ap_unit++) {
		if (mlo_ap_bm & NBITVAL(ap_unit)) {
			int mlo_unit = mlo_ipc_get_mlo_unit(ap_unit);
			ASSERT(mlo_unit != PCIE_IPC_MLO_UNIT_INV);
			mlo_unit_bm |= NBITVAL(mlo_unit);
		}
	}

	mlo_active_bm = mlo_ipc_get_sys_mlo_active_bm();
	ASSERT(mlo_active_bm);

	WL_PRINT(("%s: mlo_unit_bm %x expecting %x\n", __FUNCTION__,
		mlo_unit_bm, mlo_active_bm));

	if (mlo_active_bm != mlo_unit_bm) {
		goto out;
	}

	WL_PRINT(("%s: All active MLO APs registered.\n", __FUNCTION__));
	if ((ret = wl_mlo_ipc_process_event(wl, wl_mlo_ipc->mlc_state)) == BCME_OK) {
		started = TRUE;
	}

out:
	if (mlo_ipc_started != NULL) {
		*mlo_ipc_started = ((started == TRUE) ? mlo_unit_bm : 0);
	}

	return ret;
} // wl_mlo_ipc_start()

/**
 * ------------------------------------------------------------------------------------------------
 * SECTION: MLO_IPC Event processing
 * ------------------------------------------------------------------------------------------------
 */

/* Wakeup callback registered with MLO IPC Event invoked by producer link after
 * queuing a new event message.
 */
static void
wl_mlo_ipc_evt_wake_up_cb(void *data)
{
	wl_info_t       *wl = (wl_info_t*)data;
	wl_mlo_ipc_t	*wl_mlo_ipc = WL_MLO_IPC(wl);

	ASSERT(wl_mlo_ipc != NULL);

	worklet_schedule(wl_mlo_ipc->worklet_evt_queue);
}

/* Process all events messages from event queue */
static bool
wl_mlo_ipc_evt_queue_process(wl_info_t *wl, wl_mlo_ipc_t * wl_mlo_ipc, bool stoppable)
{
	mlo_ipc_evt_msg_t * evt_msg;

	WL_TRACE(("%s: wl%d: ENTER\n", __FUNCTION__, wl->unit));

	while (1) {
		/* Get the next event message from the queue */
		evt_msg = mlo_ipc_evt_queue_dequeue(wl->osh, wl->unit);
		if (evt_msg == NULL) {
			// No messages to process
			break;
		}

		WL_INFORM(("%s: wl%d: MLO IPC EVT [%d] from ap [%d]\n",
			__FUNCTION__, wl->unit, evt_msg->evt_id, evt_msg->ap_unit));

		switch (evt_msg->evt_id) {
			case MLO_IPC_EVT_ID_BCMC_XMIT:
			{
				mlo_ipc_bcmc_xmit_msg_t *bcmc_xmit_msg;
				bcmc_xmit_msg = (mlo_ipc_bcmc_xmit_msg_t *)evt_msg->data;

				wl_mlo_aap_handle_bcmc(wl, (void *)bcmc_xmit_msg);
				break;
			}
			case MLO_IPC_EVT_ID_ROLE_RECONFIG:
			{
				mlo_ipc_role_reconfig_msg_t *role_reconfig_msg;
				void *mlo_ap_data;

				role_reconfig_msg = (mlo_ipc_role_reconfig_msg_t *)evt_msg->data;
				wl_mlo_handle_role_reconfig(wl, role_reconfig_msg->new_mlo_unit);
				mlo_ap_data = mlo_ipc_get_mlo_ap_data(evt_msg->ap_unit);
				role_reconfig_msg->mlo_role_reconfig_cb(mlo_ap_data,
					wl_mlo_ipc->ap_unit);
				break;
			}
			default:
				WL_ERROR(("[wl%d] MLO IPC Event[%d] not yet implemented\n",
					wl->pub->unit, evt_msg->evt_id));
				ASSERT(0);
				break;
		}

		/* Release event message */
		mlo_ipc_evt_msg_free(evt_msg);

		if (stoppable && worklet_should_stop(wl->osh, NULL)) {
			break;
		}
	}

	// Reschedule for next message if available
	return mlo_ipc_evt_queue_available(wl->unit);
}

/**
 * Worklet callback function for processing event messages from the event queue.
 *
 * @param cbdata		Context as specified during registration.
 * @return			TRUE to reschedule.
 */

static bool
wl_mlo_ipc_evt_queue_worklet(void *cbdata)
{
	wl_info_t *wl = (wl_info_t*)cbdata;

	/* Reschedule if more to do */
	return wl_mlo_ipc_evt_queue_process(wl, WL_MLO_IPC(wl), TRUE);
}

/*
 * Intercept WLAN IOCTL/IOVARs like WLC_DOWN/WLC_INIT and forward them to MLO_IPC
 * for which it waits for a response calling wl_mlo_ipc_wait() which may succeed,
 * times out without getting a response, or fail with BCME_PERM if it could not
 * reacquire the perimeter lock after lifting it.
 */
int
wl_mlo_ipc_wl_ioctl_intercept(wl_info_t *wl, wl_ioctl_t *ioc, void * buf)
{
	int ret = BCME_OK;
	wl_mlo_ipc_t *wl_mlo_ipc = WL_MLO_IPC(wl);

	WL_TRACE(("wl%d: %s: cmd=\"%s\" ioc cmd<%u> len<%u>\n", wl->pub->unit,
		__FUNCTION__, (char *)buf, ioc->cmd, ioc->len));

	if (wl_mlo_ipc->ioc_pending || wl_mlo_ipc->wl_down_pending || wl_mlo_ipc->ioc_complete) {
		WL_ERROR(("wl%d: %s: ioc_complete[%d] == 1 || wl_down_pending[%d] == 1\n",
			wl->pub->unit, __FUNCTION__,
			wl_mlo_ipc->ioc_complete, wl_mlo_ipc->wl_down_pending));

		// ASSERT(0);
		return BCME_BUSY;
	}

	if (wl_mlo_ipc->suspended) {
		/* we want to process and complete iovars for one wl instance in sequential order,
		 * because some iovars (eg WLC_MLO_DOWN) can have an effect on the system state,
		 * and thus the iovars that follow. So when all MLO links are in the 'suspended'
		 * state, no iovar is allowed to execute, until the MLO links exit this state.
		 */
		WL_ERROR(("wl%d: %s: MLO_SUSPEND in progress cmd="EF_CHAR30
			" ioc cmd<%u> len<%u>\n", wl->pub->unit, __FUNCTION__,
			EF_B2C_SAFE_LEN_30((char *)buf), ioc->cmd, ioc->len));

		wl_mlo_ipc->ioc_pending = TRUE;

		/* The peer AP has started the GR Down/BH procedure */
		wl_mlo_ipc->ioc_complete = 0;
		ret = wl_mlo_ipc_wait(wl, wl_mlo_ipc, &wl_mlo_ipc->ioc_complete);
		if (ret < 0) {
			return ret;
		}
		if (!ret) {
			/* Timeout */
			WL_ERROR(("wl%d: %s: cmd %d MLO IPC timeout\n",
				wl->pub->unit, __FUNCTION__, ioc->cmd));
			wl_mlo_ipc->ioc_pending = FALSE;
			return BCME_NOTREADY;
		}
		wl_mlo_ipc->ioc_complete = 0;
		WL_ERROR(("wl%d: %s: Resume the ioctl\n", wl->pub->unit, __FUNCTION__));
		return BCME_OK;
	}

	if ((ioc->cmd != WLC_DOWN) && (ioc->cmd != WLC_REBOOT) &&
		(ioc->cmd != WLC_INIT) && (ioc->cmd != WLC_INIT_HALT) &&
		(ioc->cmd != WLC_MLO_DOWN) && (ioc->cmd != WLC_MLO_UP) &&
		((ioc->cmd != WLC_SET_VAR) || (buf == NULL))) {
		return ret;
	}

	/* Forward WLC_DOWN/WLC_REBOOT request to MAP to bringdown MLO */
	if ((ioc->cmd == WLC_DOWN) || (ioc->cmd == WLC_REBOOT)) {
		if (wl_mlo_ipc->mlc_state != mlo_ipc_mlc_active_e) {
			if ((ioc->cmd == WLC_DOWN) && (wl->wlc->pub->mlo_active) &&
				(wl_mlo_ipc->mlc_state == mlo_ipc_mlc_ready_e)) {
				WL_ERROR(("wl%d: %s: MARKING ACTIVE_STATE_PENDING\n",
					wl->pub->unit, __FUNCTION__));

				wl_mlo_ipc->active_state_pending = TRUE;
				ret = wl_mlo_ipc_wait(wl, wl_mlo_ipc,
					&wl_mlo_ipc->active_state_done);
				if (ret < 0)
					return ret;
				if (!ret) {
					/* Timeout */
					WL_ERROR(("wl%d: %s: cmd %d MLO IPC timeout\n",
						wl->pub->unit, __FUNCTION__, ioc->cmd));
					wl_mlo_ipc->active_state_pending = FALSE;
					return BCME_NOTREADY;
				}
				/* MLO_IPC active state is done. Now continue */
				wl_mlo_ipc->active_state_pending = FALSE;
				WL_ERROR(("wl%d: %s: DO WL_DOWN\n", wl->pub->unit,
					__FUNCTION__));
				goto start_wl_down;
			}

			WL_ERROR(("wl%d: %s: cmd<%u> mlc state is not active. mlc_state %d\n",
				wl->pub->unit, __FUNCTION__, ioc->cmd, wl_mlo_ipc->mlc_state));
			goto done;
		}

start_wl_down:
		if (wl->wlc->psm_watchdog_debug) {
			WL_ERROR(("wl%d: %s: skip mlc down when psm watchdog fires!!\n",
				wl->pub->unit, __FUNCTION__));
			goto done;
		}

		WL_ERROR(("wl%d: %s: cmd<%u> mlc_state %d\n", wl->pub->unit,  __FUNCTION__,
			ioc->cmd, wl_mlo_ipc->mlc_state));

		wl_mlo_ipc_process_event(wl, mlo_ipc_mlc_down_req_e);
#if defined(BCMMLO_GR)
	} else if (ioc->cmd == WLC_INIT || ioc->cmd == WLC_INIT_HALT) {
		if (wl_mlo_ipc->mlc_state != mlo_ipc_mlc_active_e) {
			WL_ERROR(("wl%d: %s: cmd<%u> mlc state is not active. mlc_state %d\n",
				wl->pub->unit, __FUNCTION__, ioc->cmd, wl_mlo_ipc->mlc_state));
			goto done;
		}

		WL_ERROR(("wl%d: %s: cmd<%u> mlc_state %d\n", wl->pub->unit,  __FUNCTION__,
			ioc->cmd, wl_mlo_ipc->mlc_state));

		if (ioc->cmd == WLC_INIT) {
			wl_mlo_ipc_process_event(wl, mlo_ipc_mlc_bh_req_e);
		} else {
			/* WLC_INIT_HALT */
			wl_mlo_ipc_process_event(wl, mlo_ipc_mlc_bh_halt_req_e);
		}
#endif /* BCMMLO_GR */
	} else if (ioc->cmd == WLC_MLO_DOWN) {
		if (wl_mlo_ipc->mlc_state == mlo_ipc_mlc_ready_e &&
			mlo_ipc_get_sys_mlo_down(wl_mlo_ipc->ap_unit) != 0) {
			goto done;
		} else if (wl_mlo_ipc->mlc_state != mlo_ipc_mlc_active_e) {
			WL_ERROR(("wl%d: %s: mlc state is %d. Ignore cmd<%u>.\n",
				wl->pub->unit, __FUNCTION__, wl_mlo_ipc->mlc_state, ioc->cmd));
			ret = BCME_NOTREADY;
			goto done;
		}

		WL_ERROR(("wl%d: %s: cmd<%u> mlc_state %d\n", wl->pub->unit,  __FUNCTION__,
			ioc->cmd, wl_mlo_ipc->mlc_state));

		wl_mlo_ipc_process_event(wl, mlo_ipc_mlc_down_bh_req_e);
	} else if (ioc->cmd == WLC_MLO_UP) {
		uint8 mlo_disable_ap_bm = mlo_ipc_get_mlo_disable_ap_bm();

		if (mlo_disable_ap_bm & NBITVAL(wl->pub->unit)) {
			WL_ERROR(("wl%d: %s: MLO is diabled. Ignore cmd<%u>.\n",
				wl->pub->unit, __FUNCTION__, ioc->cmd));
			ret = BCME_UNSUPPORTED;
			goto done;
		} else if (wl_mlo_ipc->mlc_state == mlo_ipc_mlc_active_e ||
			mlo_ipc_get_sys_mlo_down(wl_mlo_ipc->ap_unit) == 0) {
			goto done;
		} else if ((wl_mlo_ipc->mlc_state != mlo_ipc_mlc_sync_e) &&
			(wl_mlo_ipc->mlc_state != mlo_ipc_mlc_ready_e)) {
			WL_ERROR(("wl%d: %s: mlc state is %d. Ignore cmd<%u>.\n",
				wl->pub->unit, __FUNCTION__, wl_mlo_ipc->mlc_state, ioc->cmd));
			ret = BCME_NOTREADY;
			goto done;
		} else if (!wl->pub->up) {
			WL_ERROR(("wl%d: %s: Not up. Ignore cmd<%u>.\n",
				wl->pub->unit, __FUNCTION__, ioc->cmd));
			ret = BCME_NOTUP;
			goto done;
		}

		WL_ERROR(("wl%d: %s: cmd<%u> mlc_state %d\n", wl->pub->unit,  __FUNCTION__,
			ioc->cmd, wl_mlo_ipc->mlc_state));

		ret = wl_mlo_ipc_process_event(wl, mlo_ipc_mlc_up_req_e);
	} else {
		goto done;
	}

	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: cmd<%u> MLO_IPC error %d\n",
			wl->pub->unit, ioc->cmd, ret));
		goto done;
	}

	if (worklet_is_executing(wl->ioctl_worklet)) {
		atomic_inc(&wl->reschedule);
		wl_mlo_ipc->wl_down_pending = TRUE;
		WL_ERROR(("wl%d: time to yield existing wl_ioctl worklet\n", wl->pub->unit));
		ret = BCME_OK;
	} else {
		WL_ERROR(("wl%d: WAIT for MLO_IPC to complete\n", wl->pub->unit));
		/* Wait for MLO_IPC work (DOWN/BH) to be complete */
		ASSERT(wl_mlo_ipc->ioc_pending == FALSE);
		wl_mlo_ipc->wl_down_pending = TRUE;
		wl_mlo_ipc->ioc_complete = 0;
		ret = wl_mlo_ipc_wait(wl, wl_mlo_ipc, &wl_mlo_ipc->ioc_complete);
		if (ret < 0)
			return ret;
		if (!ret) {
			/* Timeout */
			WL_ERROR(("wl%d: %s: cmd %d MLO IPC timeout\n", wl->pub->unit,
				__FUNCTION__, ioc->cmd));
			wl_mlo_ipc->wl_down_pending = FALSE;
			return BCME_NOTREADY;
		}
		/* MLO_IPC is done. Now continue with non-MLO work */
		wl_mlo_ipc->ioc_complete = 0;
		return BCME_OK;
	}

done:
	return ret;
} // wl_mlo_ipc_wl_ioctl_intercept()

/* Wait for MLO_IPC event to complete. Returns remaining time in case condition happened before
 * timeout. Returns 0 in case condition did not happen in time. Returns BCME_EPERM in case
 * WL_LOCK_UNLIFT failed to re-acquire the perimeter lock (deny_perim_access set).
 */
static int
wl_mlo_ipc_wait(wl_info_t *wl, wl_mlo_ipc_t *wl_mlo_ipc, uint *condition)
{
	int timeout;

	/* Convert timeout in millsecond to jiffies */
	timeout = msecs_to_jiffies(WL_MLO_IPC_WAIT_TIMEOUT);

	WL_LOCK_LIFT(wl);

	timeout = wait_event_timeout(wl_mlo_ipc->mlo_ipc_wait, (*condition), timeout);

	if (WL_LOCK_UNLIFT(wl)) {
		return timeout;
	}

	return BCME_EPERM;
}

static int
wl_mlo_ipc_wake(wl_info_t * wl)
{
	wl_mlo_ipc_t *wl_mlo_ipc = WL_MLO_IPC(wl);

	wake_up(&wl_mlo_ipc->mlo_ipc_wait);

	return 0;
}

bool
wl_mlo_ipc_is_mlo_ap(wl_info_t *wl)
{
	return WL_IS_MLO_AP(wl);
}

bool
wl_is_mlo_map(wl_info_t *wl)
{
	return WL_IS_MLO_MAP(wl);
}

uint16
wl_mlo_get_dump_signature(void)
{
	return mlo_ipc_sys_gp->dump_signature;
}

void
wl_mlo_reset_dump_signature(void)
{
	mlo_ipc_sys_gp->dump_signature = (uint16)OSL_RAND();
}

bool
wl_mlo_ipc_is_active(wl_info_t * wl)
{
	wl_mlo_ipc_t *wl_mlo_ipc = WL_MLO_IPC(wl);

	return (wl_mlo_ipc->mlc_state == mlo_ipc_mlc_active_e);
}

bool
wl_mlo_ipc_is_ready(wl_info_t * wl)
{
	wl_mlo_ipc_t *wl_mlo_ipc = WL_MLO_IPC(wl);

	return (wl_mlo_ipc->mlc_state >= mlo_ipc_mlc_ready_e) ? TRUE : FALSE;
}

/* Queue BCMC XMIT msg to one of the participating aux link */
int
wl_mlo_ipc_evt_bcmc_xmit_req(wl_info_t * wl, uint16 dest_ap_unit,
	void *pkt, uint16 seq, int8 mld_unit)
{
	mlo_ipc_evt_msg_t * evt_msg;
	mlo_ipc_bcmc_xmit_msg_t *xmit_msg;
	uint16	evt_msg_bytes;
	int	ret;

	evt_msg_bytes = sizeof(mlo_ipc_evt_msg_t) + sizeof(mlo_ipc_bcmc_xmit_msg_t);

	WL_INFORM(("%s: wl%d: Sending BCMC XMIT req event len %d\n",
		__FUNCTION__, wl->pub->unit, evt_msg_bytes));

	evt_msg = mlo_ipc_evt_msg_alloc(evt_msg_bytes);

	if (evt_msg == NULL) {
		WL_ERROR(("wl%d: %s: MLO IPC EVENT MSG alloc failed\n",
			wl->pub->unit, __FUNCTION__));
		ASSERT(evt_msg);
		return BCME_NOMEM;
	}

	evt_msg->ap_unit	= wl->pub->unit;
	evt_msg->evt_id		= MLO_IPC_EVT_ID_BCMC_XMIT;
	evt_msg->evt_flags	= 0;
	evt_msg->bytes		= evt_msg_bytes;
	xmit_msg		= (mlo_ipc_bcmc_xmit_msg_t*)(evt_msg->data);
	xmit_msg->map_seq	= seq;
	xmit_msg->mld_unit	= mld_unit;
	xmit_msg->pkt		= (uint64)(uintptr)pkt;

	ret = mlo_ipc_evt_queue_enqueue(wl->osh, dest_ap_unit, evt_msg);

	if (ret	!= BCME_OK) {
		WL_INFORM(("%s: BCMC XMIT EVT enqueue to ap[%d] failed ret %d\n",
			__FUNCTION__, dest_ap_unit, ret));
		/* Release event message */
		mlo_ipc_evt_msg_free(evt_msg);
	}

	return ret;
} // wl_mlo_ipc_evt_bcmc_xmit_req

void
wl_mlo_ipc_dump(wl_info_t *wl, struct bcmstrbuf *b)
{
	wl_mlo_ipc_t *wl_mlo_ipc = WL_MLO_IPC(wl);

	if (wl_mlo_ipc == NULL)
		return;

	bcm_bprintf(b, "mlc_state[%u]:%s req_mlc_state[%u]:%s\n",
		wl_mlo_ipc->mlc_state, __mlo_ipc_mlc_state_str[wl_mlo_ipc->mlc_state],
		wl_mlo_ipc->req_mlc_state, __mlo_ipc_mlc_state_str[wl_mlo_ipc->req_mlc_state]);

	mlo_ipc_dump(wl->pub->unit, b);
}

bool
wl_mlo_ipc_is_ap_trapped(uint16 ap_unit)
{
	return mlo_ipc_get_ap_trap_complete(ap_unit);
}

void
wl_mlo_ipc_set_ap_trapped(uint16 ap_unit)
{
	mlo_ipc_set_ap_trap_complete(ap_unit);
}

static void
wl_mlo_handle_role_reconfig(wl_info_t *wl, uint8 new_mlo_unit)
{
	wl_mlo_ipc_t *wl_mlo_ipc = WL_MLO_IPC(wl);

	WL_ERROR(("wl%d: %s: new_mlo_unit %d\n",
		wl->pub->unit, __FUNCTION__, new_mlo_unit));

	if (WL_IS_MLO_MAP(wl)) {
		MFREE(wl->osh, wl_mlo_ipc->map, sizeof(wl_mlo_ipc_map_t));
		wl_mlo_ipc->map = NULL;
	}

	if ((new_mlo_unit == PCIE_IPC_MLO_UNIT_MAP) &&
		(wl_mlo_ipc_map_init(wl, wl_mlo_ipc) != BCME_OK)) {
		WL_ERROR(("wl%d: %s: map init failure\n",
			wl->pub->unit, __FUNCTION__));
		ASSERT(0);
	}

	wl_mlo_ipc->pcie_ipc_mlo_ap->mlo_unit = new_mlo_unit;
#if !defined(OSL_CACHE_COHERENT)
	OSL_CACHE_FLUSH(wl->osh, (void *)&wl_mlo_ipc->pcie_ipc_mlo_ap->mlo_unit,
			sizeof(wl_mlo_ipc->pcie_ipc_mlo_ap->mlo_unit));
#endif /* !OSL_CACHE_COHERENT */

	return;
}

static int
wl_mlo_ipc_restart(void *data)
{
	wl_info_t *wl = (wl_info_t *)data;
	uint8 mlo_ipc_started = 0;
	int ret;

	if (!WL_LOCK_TRY(wl)) {
		WL_ERROR(("wl%d: %s: unable to grab perim lock\n", wl->pub->unit,
			__FUNCTION__));
		return BCME_ERROR;
	}

	WL_ERROR(("wl%d: %s: MLO IPC restart for role reassignment\n",
		wl->pub->unit, __FUNCTION__));

	mlo_ipc_mlo_unit_reconfig();
	ret = wl_mlo_ipc_start(wl, &mlo_ipc_started);

	WL_UNLOCK(wl);

	if (ret == BCME_OK) {
		if (mlo_ipc_started != 0) {
			return BCME_OK;
		} else {
			return BCME_NOTREADY;
		}
	}

	return BCME_ERROR;
}

static int
wl_mlo_ipc_isup(void *data)
{
	wl_info_t *wl = (wl_info_t *)data;
	bool isup = FALSE;

	if (!WL_LOCK_TRY(wl)) {
		WL_ERROR(("wl%d: %s: unable to grab perim lock\n", wl->pub->unit,
			__FUNCTION__));
		return BCME_ERROR;
	}

	isup = wl->pub->up;

	WL_UNLOCK(wl);

	if (isup) {
		return BCME_OK;
	} else {
		return BCME_NOTREADY;
	}
}

static int
wl_mlo_ipc_generic_cb(mlo_ipc_cb_t cb, void * data, int ap_unit,
	uint32 param1, uint32 param2, uint32 param3)
{
	wl_info_t *wl = (wl_info_t *)data;
	int ret = BCME_OK;
#if !defined(OSL_CACHE_COHERENT)
	uintptr ul_addr;
	dmaaddr_t addr;
#endif /* OSL_CACHE_COHERENT */

	BCM_REFERENCE(wl);

	ASSERT(wl->pub->unit == (uint)ap_unit);

	switch (cb) {
	case MLO_IPC_CB_MAP_MSG_ENQ:
		ret = wl_mlo_ipc_map_msg_enqueue(ap_unit, (uint8)param1,
			(uint8)param2, (uint8)param3, data);
		break;
	case MLO_IPC_CB_AAP_STATE_CHG:
		wl_mlo_ipc_aap_state_change_cb(ap_unit, (uint8)param1, data);
		break;
	case MLO_IPC_CB_EVT_WAKE_UP:
		wl_mlo_ipc_evt_wake_up_cb(data);
		break;
	case MLO_IPC_CB_RESTART:
		ret = wl_mlo_ipc_restart(data);
		break;
	case MLO_IPC_CB_WL_ISUP:
		ret = wl_mlo_ipc_isup(data);
		break;
	case MLO_IPC_CB_COMMIT_SYS_STATE:
#if !defined(OSL_CACHE_COHERENT)
		addr.lo = param1;
		addr.hi = param2;
		PHYSADDRTOULONG(addr, ul_addr);
		/* push updates to devices, flush also invalidates the line */
		OSL_CACHE_FLUSH(wl->osh, (void *)ul_addr, param3);
#endif /* OSL_CACHE_COHERENT */
		break;
	case MLO_IPC_CB_RESYNC_SYS_STATE:
#if !defined(OSL_CACHE_COHERENT)
		addr.lo = param1;
		addr.hi = param2;
		PHYSADDRTOULONG(addr, ul_addr);
		/* invalidate to sync any device update */
		OSL_CACHE_INV(wl->osh, (void *)ul_addr, param3);
#endif /* OSL_CACHE_COHERENT */
		break;
	default:
		WL_ERROR(("wl%d: %s: MLO IPC CALLBACK[%d] not yet implemented\n",
			wl->pub->unit, __FUNCTION__, cb));
		ASSERT(0);
		break;
	}

	return ret;
}
#endif /* MLO_IPC */
