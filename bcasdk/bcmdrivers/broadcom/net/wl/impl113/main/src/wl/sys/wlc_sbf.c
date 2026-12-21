/**
 * +--------------------------------------------------------------------------+
 * wlc_sbf.c
 *
 * Implementation of Station Buffer Fairness Table (SBFTBL)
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
 * $Id: wlc_sbf.c 879349 2026-09-21 08:19:32Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * +--------------------------------------------------------------------------+
 */

/**
 * Dongle:
 * =======
 *  The producer of Station Buffer Fairness (SBF) Table, periodically
 *  updates the station's Buffer Fairness Weight (BFW), an opaque that can be
 *  used to determine the buffer queue depth for the station in the host.
 *
 *  Host Memory Extension (HME) area is used to store SBF Table elements
 *  information so host can directly access the information from host memory.
 *
 *  Table type (STAEABFW) [version 1]
 *  ---------------------------------
 *  SBF Table has two tables, EA table and BFW table with one entry in each
 *  table per station. Each station is indexed in to the tables using scb flowid.
 *    - EA table entry is updated during scb flowid creation
 *    - BFW table entry is updated periodically at every polling interval
 *  Total HME foot-print:  (6 + 2) * 256 = 2048
 *
 *  Table type (FLOWBFW) [version 2]
 *  --------------------------------
 *  In version 2, we have only one table, of max_flow_rings (1024) entries,
 *  of 2 bytes each, which is similar to BFW entry in version 1, with the
 *  following differences:
 *     i- One table entry per flow-id (as opposed to one table entry per SCB
 *        in version 1)
 *    ii- Table indices are flow ring ids. Note that this enables both WL and
 *        DHD sides to be able to address entries directly with flowids.
 *  Total HME foot-print:  (2) * 1024 = 2048
 *  - Note that this allocation can be reduced to 1/8th, as we only support one
 *    flowring (of tid 0) for each STA
 *
 *  The initial implementation of BFW uses the current stations data rate
 *  maintained in the TAF module. If TAF module is disabled, it uses the current
 *  phy rate as the BFW. When station is in Power Save mode, the weight is 0.
 *
 *  controls
 *  --------
 *
 *  "sbftbl":          NVRAM parameter, turn OFF/ON/ON with specified polling
 *                     interval
 *
 *  "sbftbl_interval": iovar setting to turn OFF/ON with specified polling
 *                     interval
 *
 *  "sbftbl_msglevel": iovar setting to turn ON/OFF debug messages from this
 *                     module
 *
 *  "dump sbftbl":     iovar to dump sbftl active elements (debug builds only)
 *
 * Host:
 * =======
 *  The consumer of the SBF Table, periodically reads the BFW information
 *  in the host memory and updates the backup queue size accordingly. When
 *  BFW=0, the minimum queue size is the flow-ring size
 *
 */
#include <osl.h>
#include <bcm_intr_mgmt.h>

#include <bcmdefs.h>
#include <bcmdevs.h>
#include <bcmutils.h>
#include <bcmpcie.h>
#include <bcmhme.h>
#include <bcm_ring.h>

#include <sbtopcie.h>
#include <pcicfg.h>

#include <wl_dbg.h>
#include <wl_export.h>
#include <wlc.h>
#include <wlc_types.h>
#include <wlc_scb.h>
#include <wlc_stf.h>
#ifdef SCB_TRAFFIC_MONITOR
#include <wlc_perf_utils.h>
#elif defined(WLTAF)
#include <wlc_taf.h>
#endif /* WLTAF */
#if defined(BCMDBG)
#include <wlc_dump.h>
#endif

#include <d11_cfg.h>
#include <wlc_wds.h>
#include <wlc_sbf.h>
#ifdef HWA_PKTPGR_PACKING_N_WI
#include <wlc_amsdu.h>
#endif /* HWA_PKTPGR_PACKING_N_WI */
/**
 * +--------------------------------------------------------------------------+
 *  Section: Definitions and Declarations
 * +--------------------------------------------------------------------------+
 */
/* wlc access macros */
#define WLC(x)                     (x)->wlc
#define WLCPUB(x)                  (x)->wlc->pub
#define WLCUNIT(x)                 (x)->wlc->pub->unit

/* SBFTBL internal definitions */

#define SBFTBL_UPDATE_INTERVAL     100 /* msec, default enable value */

#define SBFTBL_NOOP                do { /* no-op */ } while (0)

/* Debug Logs definitions and macros */
#define SBFTBL_DEBUG_BUILD

#ifdef SBFTBL_DEBUG_BUILD
#define SBFTBL_DBGLVL_NONE         0
#define SBFTBL_DBGLVL_INIT         1
#define SBFTBL_DBGLVL_CHANGE       2
#define SBFTBL_DBGLVL_POLL         3
#define SBFTBL_LOG(fmt, arg...)    printf("SBF: " fmt, ##arg)
#define SBFTBL_LOG_INIT(fmt, arg...)    \
	do {                                \
	    if (sbftbl_msg_level >= SBFTBL_DBGLVL_INIT) SBFTBL_LOG(fmt, ##arg); \
	} while (0)
#define SBFTBL_LOG_CHANGE(fmt, arg...)  \
	do {                                \
	    if (sbftbl_msg_level >= SBFTBL_DBGLVL_CHANGE) SBFTBL_LOG(fmt, ##arg); \
	} while (0)
#define SBFTBL_LOG_POLL(fmt, arg...)    \
	do {                                \
	    if (sbftbl_msg_level >= SBFTBL_DBGLVL_POLL) SBFTBL_LOG(fmt, ##arg); \
	} while (0)
#define SBFTBL_DEBUG(fmt, arg...)  printf("SBFTBL: " fmt, ##arg)
#define SBFTBL_ASSERT(expr)        ASSERT(expr)
#else  /* ! SBFTBL_DEBUG_BUILD */
#define SBFTBL_LOG(fmt, arg...)        SBFTBL_NOOP
#define SBFTBL_LOG_INIT(fmt, arg...)   SBFTBL_NOOP
#define SBFTBL_LOG_CHANGE(fmt, arg...) SBFTBL_NOOP
#define SBFTBL_LOG_POLL(fmt, arg...)   SBFTBL_NOOP
#define SBFTBL_DEBUG(fmt, arg...)      SBFTBL_NOOP
#define SBFTBL_ASSERT(expr)            SBFTBL_NOOP
#endif /* ! SBFTBL_DEBUG_BUILD */

/* Update BFW only when there is a change */
#define SBFTBL_CHGUPD_BUILD

#ifdef SBFTBL_CHGUPD_BUILD

#define SBFTBL_BFW_SET(sbftbl, idx, bfw) \
	(sbftbl)->local_bfw[(idx)] = (bfw)
#define IS_SBFTBL_BFW_CHANGED(sbftbl, idx, bfw) \
	((sbftbl)->local_bfw[(idx)] != (bfw))

#else /* !SBFTBL_CHGUPD_BUILD */

#define IS_SBFTBL_BFW_CHANGED(sbftbl, idx, bfw) TRUE
#define SBFTBL_BFW_SET(sbftbl, idx, bfw) \
	do { } while (0)

#endif /* !SBFTBL_CHGUPD_BUILD */

/* SBF control block structure */
struct wlc_sbf_info {
	wlc_info_t       *wlc;         /* Back pointer to wlc */
	bool             enable;       /* enable status */

	sbftbl_header_t  hdr;          /* SBFTBL header local */
	haddr64_t        hme_haddr64;  /* sbftbl_ipc_hme */

	uint32           wd_timeout;   /* sbftbl update interval timer */
	bcm_timer_t      *wd_timer;    /* timer for sbftbl update */

#ifdef SBFTBL_CHGUPD_BUILD
	sbftbl_weight_t  local_bfw[SBFTBL_ENTRY_MAX]; /* Local copy of weights */
#endif /* SBFTBL_CHGUPD_BUILD */
};

/* IOVar table */
enum {
	  IOV_SBFTBL_INTERVAL = 0,     /* SBFTBL update inteval in msec */
	  IOV_SBFTBL_MSGLEVEL = 1,     /* SBFTBL update message level */
	  IOV_SBFTBL_LAST
};

static const bcm_iovar_t sbftbl_iovars[] = {
	{"sbftbl_interval", IOV_SBFTBL_INTERVAL, (0), 0, IOVT_UINT32, 0 },
	{"sbftbl_msglevel", IOV_SBFTBL_MSGLEVEL, (0), 0, IOVT_UINT32, 0 },
	{NULL, 0, 0, 0, 0, 0 }
};

#ifdef SBFTBL_DEBUG_BUILD
static uint32 sbftbl_msg_level = SBFTBL_DBGLVL_INIT;
#endif /* SBFTBL_DEBUG_BUILD */

/**
 * +--------------------------------------------------------------------------+
 *  Section: Local Function Declaration
 * +--------------------------------------------------------------------------+
 */
static void wlc_sbf_update_timer(bcm_timer_t *timer);
static int wlc_sbf_doiovar(void *hdl, uint32 actionid, void *param,
	uint paramlen, void *arg, uint arglen, uint vsize, struct wlc_if *wlcif);
static int wlc_sbf_reset_hme_table(wlc_sbf_info_t *sbftbl, int entry_size);
static uint32 wlc_sbf_get_flow_bfw(wlc_info_t *wlc, uint16 flow_id, uint8 tid);
static bool wlc_sbf_get_index(wlc_sbf_info_t *sbftbl, uint16 flow_id, uint8 tid, int *sbfidx);

#if defined WDS_FREXP
#define SBF_IS_RSB(wlc, flid)      (flid >= RSB_FLOWID_STARTID(wlc))
#define SBF_LKUP_SCBRSB(wlc, flid) (SBF_IS_RSB(wlc, flid) \
	? ((void *)wlc_rsb_flowid_lookup(wlc, flid)) \
	: ((void *)wlc_scb_flowid_lookup(wlc, flid)))
#else /* !defined(WDS_FREXP) */
#define SBF_IS_RSB(wlc, flid)      FALSE
#define SBF_LKUP_SCBRSB(wlc, flid) ((void *)wlc_scb_flowid_lookup(wlc, flid))
#endif /* WDS_FREXP */
/**
 * +--------------------------------------------------------------------------+
 *  Section: Functional Interface
 * +--------------------------------------------------------------------------+
 */
/* Store "SBFV2" capability into SBF */
void
wlc_sbf_pciedev_set_capability(void* ctx, bool dhd_sbfv2_cap)
{
	wlc_info_t* wlc = (wlc_info_t*)ctx;
	wlc_sbf_info_t *sbftbl;

	sbftbl = wlc->sbf_info;
	ASSERT(wlc == sbftbl->wlc);
	BCM_REFERENCE(sbftbl);

	/**
	 * Dongle only supports SBF version 2
	 * if DHD is old and does not support it,
	 * crash the system with proper messages
	 */
	if (dhd_sbfv2_cap == FALSE) {
		SBFTBL_LOG_INIT("***********************************************\n");
		SBFTBL_LOG_INIT("** DHD is too old and does not support SBFv2 **\n");
		SBFTBL_LOG_INIT("**     Disabling SBF in the firmware         **\n");
		SBFTBL_LOG_INIT("***********************************************\n");

		sbftbl->wd_timeout = 0;
		sbftbl->enable     = FALSE;
	}

	return;
}

/* Update SBFTBL Header to the host */
static INLINE int
wlc_sbf_update_hme_hdr(wlc_sbf_info_t *sbftbl)
{
	haddr64_t           haddr64;

	HADDR64_HI(haddr64) = HADDR64_HI(sbftbl->hme_haddr64);
	HADDR64_LO(haddr64) = HADDR64_LO(sbftbl->hme_haddr64);

	return hme_d2h_xfer(&sbftbl->hdr, &haddr64, SBFTBL_HEADER_LEN, TRUE,
	                     HME_USER_NOOP);
} // wlc_sbf_update_hme_hdr

/* Update SBFTBL BFW entry to the host */
static INLINE int
wlc_sbf_update_hme_bfw(wlc_sbf_info_t *sbftbl, uint16 idx, sbftbl_weight_t bfw)
{
	uint32 haddr_hi32;
	uint32 haddr_lo32;
	uint64 haddr_u64;
	const size_t xfer_sz = SBFTBL_WEIGHT_LEN;

	/* Compute host address where the bfw will be transferred */
	haddr_hi32 = HADDR64_HI(sbftbl->hme_haddr64);
	haddr_lo32 = HADDR64_LO(sbftbl->hme_haddr64);
	haddr_lo32 += sbftbl->hdr.bfwtbl_offset + (idx * xfer_sz);
	haddr_u64  = LOHI32_TO_U64(haddr_lo32, haddr_hi32);

	/* Transfer weight to host in HME SBFTBL area by pio in D2H direction */
	sbtopcie_pio((uintptr)&bfw, haddr_u64, xfer_sz, SBTOPCIE_DIR_D2H);

	return BCME_OK;
} // wlc_sbf_update_hme_bfw

/* Get BFW of the station */
/*
 * Station data rate (current) if TAF is active
 * Stations last phy rate otherwise
 * Min weight if in PS
 */
static uint32
wlc_sbf_get_flow_bfw(wlc_info_t *wlc, uint16 flow_id, uint8 tid)
{
	uint32 weight = 0;
	int    ret = BCME_UNSUPPORTED;
	scb_t *scb  = NULL;

	scb = wlc_scb_flowid_lookup(wlc, flow_id);
	if (FALSE == SBF_IS_RSB(wlc, flow_id)) {
		if ((scb) && SCB_PS(scb)) {
			/* When station is in power save, use lowest weight */
			weight = SBFTBL_WEIGHT_MIN;
			goto exit;
		}
	}
#ifdef WDS_FREXP
	else if (scb) {
		wds_rsb_t *rsb;

		rsb = wlc_rsb_flowid_lookup(wlc, flow_id);
		if (rsb == NULL) {
			SBFTBL_LOG_INIT("Cannot find RSB of flowid %d\n", flow_id);
		} else {
			weight = SBFTBL_WEIGHT_MIN;
		}
	}
#endif /* WDS_FREXP */
#ifdef SCB_TRAFFIC_MONITOR
	if (scb) {
		uint32 npkt_rate = weight;

		ret = wlc_traffic_mon_rel(wlc, flow_id, tid, 0,
			(void *)&npkt_rate, TRAFFIC_MON_REL_GET_NPKT_RATE);
		if (ret != TRUE) {
			goto exit;
		}
		weight = npkt_rate;
	}

#elif defined(WLTAF)
#ifdef HWA_PKTPGR_PACKING_N_WI
#error not supported yet
#endif
	if (scb) {
		taf_traffic_stats_t stats;
			if (SCB_TXFLOW(wlc, scb, tid) == NULL) {
				ret = BCME_ERROR;
				goto exit;
			}

			stats.kind = TAF_TRAFFIC_STATS_DL; /* ask for DL (transmit) stats */
			stats.instance = 0;
			stats.inc_rsb_stats = TRUE;
			ret = wlc_taf_traffic_stats(wlc->taf_handle, flow_id, tid, &stats);
			if (ret != BCME_OK) {
				goto exit;
			}

			/* packets per second stat */
			weight = stats.dl.per_second.npkts;
	}
#endif /* WLTAF */
exit:
	return weight;
} // wlc_sbf_get_scb_bfw

int
wlc_sbf_init_flowring(wlc_info_t *wlc, uint16 ringid,
	uint8 tid, struct scb *scb)
{
	int rc = BCME_OK;
	wlc_sbf_info_t  *sbftbl = NULL;

	ASSERT(scb);
	if (scb == NULL) {
		return rc;
	}
	if (tid != 0) {
		return rc;
	}

	sbftbl = wlc->sbf_info;
	ASSERT(sbftbl);

	/* Initialize bfw table for this index  with max weight */
	SBFTBL_BFW_SET(sbftbl, ringid, SBFTBL_WEIGHT_MAX);
	wlc_sbf_update_hme_bfw(sbftbl, ringid, SBFTBL_WEIGHT_MAX);

	SBFTBL_LOG_CHANGE("wl%d.%d %s:%d Initializing tid 0 flowring of "
		"SCB %p ["MACF"], ringid: %d\n",
		wlc->pub->unit, WLC_BSSCFG_IDX(SCB_BSSCFG(scb)),
		__FUNCTION__, __LINE__,
		scb, ETHER_TO_MACF(scb->ea), SCB_TXFLOW(wlc, scb, 0)->host_ringid);

	return rc;
}

int
wlc_sbf_deinit_flowring(wlc_info_t *wlc, uint16 ringid,
	uint8 tid, struct scb *scb)
{
	int rc = BCME_OK;
	wlc_sbf_info_t  *sbftbl = NULL;
	int sbfidx;

	ASSERT(tid == 0);
	if (scb == NULL) {
		return rc;
	}

	sbfidx = ringid;
	SBFTBL_LOG_CHANGE("wl%d.%d De-initializing tid 0 flowring of SCB "MACF", ringid: %d\n",
		wlc->pub->unit, WLC_BSSCFG_IDX(SCB_BSSCFG(scb)),
		ETHER_TO_MACF(scb->ea), sbfidx);

	sbftbl = wlc->sbf_info;

	/* Initialize station with max weight */
	SBFTBL_BFW_SET(sbftbl, sbfidx, SBFTBL_WEIGHT_MAX);
	wlc_sbf_update_hme_bfw(sbftbl, sbfidx, SBFTBL_WEIGHT_MAX);

	return rc;
}

/* Update SBFTBL entry in HME memory of changed */
static inline int
wlc_sbf_update_flow(wlc_info_t *wlc, uint16 flow_id, scb_t *scb, uint8 tid)
{
	int                 sbfidx;
	wlc_sbf_info_t *    sbftbl = NULL;
	sbftbl_weight_t     bfw;          /* weight element */

	sbftbl = wlc->sbf_info;

	/* At this time, we know that we have a valid+assigned flowid */
	if (wlc_sbf_get_index(sbftbl, flow_id, tid, &sbfidx)) {
		/* Valid SBF entry */
		bfw = wlc_sbf_get_flow_bfw(wlc, flow_id, tid);

		SBFTBL_LOG_POLL("wl%d.%d SCB "MACF" sbfidx %d sbf poll %d\n",
			wlc->pub->unit, WLC_BSSCFG_IDX(SCB_BSSCFG(scb)),
			ETHER_TO_MACF(scb->ea), sbfidx, bfw);

		if (IS_SBFTBL_BFW_CHANGED(sbftbl, sbfidx, bfw)) {
			/* Change in the bfw. Update the local and hme weight */
			SBFTBL_BFW_SET(sbftbl, sbfidx, bfw);
			wlc_sbf_update_hme_bfw(sbftbl, sbfidx, bfw);

			SBFTBL_LOG_CHANGE("wl%d.%d CHG SCB "MACF
				" sbfidx %d sbf upd => %d\n",
				wlc->pub->unit, WLC_BSSCFG_IDX(SCB_BSSCFG(scb)),
				ETHER_TO_MACF(scb->ea), sbfidx, bfw);
		}
	}

	return BCME_OK;
} // wlc_sbf_update_flow

static void
wlc_sbf_update_timer_flows_all(wlc_info_t *wlc, wlc_sbf_info_t *sbftbl)
{
	uint16 flowid;
	uint8 tid;
	struct scb *scb = NULL;
#ifdef WDS_FREXP
	wds_rsb_t *rsb = NULL;
#endif

	/* Walk through each flow */
	for (flowid = 0; flowid < WLC_SCB_FLOWID_INVALID(wlc); flowid++) {
#ifdef WDS_FREXP
		rsb = wlc_rsb_flowid_lookup(wlc, flowid);
		if (rsb) {
			scb = RSB_TO_SCB((wds_rsb_t*)rsb);
		} else
#endif /* WDS_FREXP */
		{
			scb = wlc_scb_flowid_lookup(wlc, flowid);
		}

		if (scb == NULL) {
			continue;
		}

		if (SCB_IS_UNUSABLE(scb)) {
			continue;
		}

		ASSERT(SCB_FLOWID(scb) != WLC_SCB_FLOWID_INVALID(wlc));

		/* Update each active SCB and RSB */
		for (tid = 0; tid < NUMPRIO; tid++) {
			wlc_sbf_update_flow(wlc, flowid, scb, tid);
		}
	}

	return;
}

/* Watchdog-like timer for SBFTBL to transfer BFW entry updates to the host */
static void
wlc_sbf_update_timer(bcm_timer_t *timer)
{
	wlc_info_t      *wlc = (wlc_info_t*)timer_get_context(timer);
	wlc_sbf_info_t  *sbftbl = NULL;

	SBFTBL_ASSERT(wlc);
	SBFTBL_ASSERT(wlc->sbf_info);

	sbftbl = wlc->sbf_info;

	if (sbftbl->enable == TRUE) {
		wlc_sbf_update_timer_flows_all(wlc, sbftbl);
	}

	/* delete old wd timer */
	timer_stop(wlc->sbf_info->wd_timer);

	if (sbftbl->wd_timeout) {
		/* add new wd timer */
		timer_start_ms(sbftbl->wd_timer, sbftbl->wd_timeout, TRUE);
	}

	return;
} // wlc_sbf_update_timer

/* SBFTBL IOVAR */
static int
wlc_sbf_doiovar(void *hdl, uint32 actionid, void *param, uint paramlen,
	void *arg, uint arglen, uint vsize, struct wlc_if *wlcif)
{
	wlc_sbf_info_t *sbftbl = (wlc_sbf_info_t*)hdl;
	int            err = BCME_OK;
	uint32         intval = 0;

	BCM_REFERENCE(vsize);
	BCM_REFERENCE(wlcif);

	SBFTBL_ASSERT(sbftbl);

	if (paramlen >= (int)sizeof(intval)) {
		bcopy(param, &intval, sizeof(intval));
	}

	switch (actionid) {
#ifdef SBFTBL_DEBUG_BUILD
	case IOV_GVAL(IOV_SBFTBL_MSGLEVEL):
		*((uint*)arg) = sbftbl_msg_level;
		break;

	case IOV_SVAL(IOV_SBFTBL_MSGLEVEL):
		sbftbl_msg_level = intval;
		break;
#endif /* SBFTBL_DEBUG_BUILD */

	case IOV_GVAL(IOV_SBFTBL_INTERVAL):
		*((uint*)arg) = sbftbl->wd_timeout;
		break;

	case IOV_SVAL(IOV_SBFTBL_INTERVAL):
	{
		uint32 wd_timeout = sbftbl->wd_timeout;

		sbftbl->wd_timeout = intval;
		if ((wd_timeout == 0) && (intval != 0)) {
			/* interval set, re-enable timer */
			timer_start_ms(sbftbl->wd_timer, intval, TRUE);
			sbftbl->enable = TRUE;

			SBFTBL_LOG_INIT("Started timer 0x%px with %d ms\n",
				sbftbl->wd_timer, sbftbl->wd_timeout);
		} else if ((wd_timeout != 0) && (intval == 0)) {
			/*
			 * Interval clear, disable timer, update BFW entries
			 * Next timer Interval, timer won't restart again
			 */
			wlc_sbf_reset_hme_table(sbftbl, SBFTBL_WEIGHT_LEN);
			sbftbl->enable = FALSE;
		}
		/*
		 * Else timeout value change, next timeout restart with new
		 * value
		 */
	}
	break;

	default:
		err = BCME_UNSUPPORTED;
		break;
	}
	return err;
} // wlc_sbf_doiovar()

/**
 * Initialize the global SBFTBL with default values
 *  ver1: 0 mac address for MAC table, high SBF Weight value for BFW table
 *  ver2: max SBF Weight value for BFW table
 */
static int
wlc_sbf_reset_hme_table(wlc_sbf_info_t *sbftbl, int entry_size)
{
	int              rc;
	uint16           entry;
	uint32           bfw;

	/* Initialize elements with high SBF Weight value */
	bfw = SBFTBL_WEIGHT_MAX;
	for (entry = 0; entry < sbftbl->hdr.num_entries; entry++) {
	    SBFTBL_BFW_SET(sbftbl, entry, bfw);
	    rc = wlc_sbf_update_hme_bfw(sbftbl, entry, bfw);
	    if (rc != 0) {
	        WL_ERROR(("wl%d: SBFTBL fail to transfer entry [%d] rc [%d]\n",
	            WLCUNIT(sbftbl), entry, rc));
	        return BCME_ERROR;
	    }
	}

	SBFTBL_LOG_INIT("Reset Successful\n");

	return BCME_OK;
}  // wlc_sbf_reset_hme_table()

static bool
wlc_sbf_get_index(wlc_sbf_info_t *sbftbl, uint16 flow_id, uint8 tid, int *sbfidx)
{
	int idx = sbftbl->hdr.num_entries + 1;

	if (sbfidx == NULL) {
		return FALSE;
	}

	if (SBF_IS_RSB(sbftbl->wlc, flow_id)) {
		idx = sbftbl->hdr.num_entries + 1;
#if defined(WDS_FREXP)
		wds_rsb_t *rsb;

		rsb = wlc_rsb_flowid_lookup(sbftbl->wlc, flow_id);
		if (rsb != NULL) {
			if (rsb->txflow[tid] == NULL) {
				idx = sbftbl->hdr.num_entries + 1;
			} else {
				idx = rsb->txflow[tid]->host_ringid;
			}
		}
#endif /* WDS_FREXP */
	} else {
		scb_t *scb;

		scb = wlc_scb_flowid_lookup(sbftbl->wlc, flow_id);
		if (scb != NULL) {
			if (SCB_TXFLOW(sbftbl->wlc, scb, tid) == NULL) {
				idx = sbftbl->hdr.num_entries + 1;
			} else {
				idx = SCB_TXFLOW(sbftbl->wlc, scb, tid)->host_ringid;
			}
		}
	}

	if ((idx >= BCMPCIE_GET_MAX_TX_FLOWS) &&
		(idx != sbftbl->hdr.num_entries + 1)) {
		idx = sbftbl->hdr.num_entries + 1;
	}

	*sbfidx = idx;

	/* Return TRUE if valid index, FALSE if invalid */
	return (idx < sbftbl->hdr.num_entries);
}

#if defined(BCMDBG)
/* Dump all the SBFTBL contents */
static int
BCMPAGEABLEFN(wlc_sbf_dump_flow_id)(wlc_sbf_info_t *sbftbl, uint16 flow_id,
		uint8 tid, bcmstrbuf_t *b)
{
	int        rc = BCME_OK;
	wlc_info_t *wlc = sbftbl->wlc;
	struct ether_addr *ea_p;
	char *scb_type;

	if (!SCB_FLOWID_VALID(flow_id, SCB_MAX_FLOWS(wlc->maxscb))) {
		rc = BCME_BADARG;
	} else {
		if (SBF_IS_RSB(wlc, flow_id)) {
#if defined(WDS_FREXP)
			wds_rsb_t * rsb;

			rsb = wlc_rsb_flowid_lookup(wlc, flow_id);
			if (rsb == NULL) {
				rc = BCME_NOTFOUND;
			} else {
				ea_p = &(rsb->ea);
				scb_type = "RSB";
			}
#endif /* WDS_FREXP */
		} else {
			scb_t * scb;

			scb = wlc_scb_flowid_lookup(wlc, flow_id);
			if (scb == NULL) {
				rc = BCME_NOTFOUND;
			} else {
				ea_p = &(scb->ea);
				scb_type = "SCB";
			}
		}
	}

	if (rc == BCME_OK) {
		uint32 wght;
		int sbfidx;

		/* We have a valid flow_id with an associated SCB/RSB */
		if (wlc_sbf_get_index(sbftbl, flow_id, tid, &sbfidx)) {
			wght = wlc_sbf_get_flow_bfw(sbftbl->wlc, flow_id, tid);
			bcm_bprintf(b, "  %3d   %2d    %3d   "MACF"  %2d        %4d  %s\n",
				sbfidx, sbftbl->wlc->pub->unit, flow_id,
				ETHER_TO_MACF(*ea_p), tid, wght,
				WET_DONGLE_ENAB(sbftbl->wlc) ? "WET" : scb_type);
		} else {
			SBFTBL_LOG_POLL("wl%d %s could not find a ringid for flow %d\n",
				wlc->pub->unit, __FUNCTION__, flow_id);
		}
	}

	return rc;
}

static int
BCMPAGEABLEFN(wlc_sbf_dump)(void *ctx, bcmstrbuf_t *b)
{
	wlc_sbf_info_t *sbftbl = (wlc_sbf_info_t *)ctx;
	uint8 tid;

	bcm_bprintf(b, SBFTBL_VRP_FMT" EN [%d] entries [%d] type [%d]\n",
		SBFTBL_VRP_VAL(sbftbl->hdr.version_code),
		sbftbl->enable, sbftbl-> hdr.num_entries, sbftbl->hdr.entry_type);

	if (sbftbl->enable == TRUE) {
		int32        idx;

		bcm_bprintf(b, "\n [Idx] [If] [flow]       [MAC]        [tid]	[BFW]\n");
		for (idx = 0; idx < SCB_MAX_FLOWS(sbftbl->wlc->maxscb); idx++) {
			for (tid = 0; tid < NUMPRIO; tid++) {
				wlc_sbf_dump_flow_id(sbftbl, idx, tid, b);
			}
		}
	} // sbf enabled

	return BCME_OK;
} // wlc_sbf_dump()

/* Clear all the SBFTBL counters: per-module and per-client */
static int
BCMPAGEABLEFN(wlc_sbf_dump_clr)(void *ctx)
{
	return BCME_OK;
} // wlc_sbf_dump_clr()

#endif

/* Initialize the global SBFTBL object */
int
wlc_sbf_init(wlc_info_t *wlc)
{
	wlc_sbf_info_t      *sbftbl;
	sbftbl_header_t     *hdr = NULL;
	int                 rc;

	if ((!wlc) || (!wlc->sbf_info)) return NULL;

	sbftbl = wlc->sbf_info;

	if (HADDR64_LO(sbftbl->hme_haddr64) != 0) {
		SBFTBL_LOG_INIT("wl%d - already initialized ...\n", wlc->pub->unit);
		return BCME_OK;
	}

	/* Initialize HME Address */
	sbftbl->hme_haddr64  = hme_haddr64(HME_USER_SBFTBL);
	hdr = &sbftbl->hdr;

	/* SBF version is checked at attach code, so we know it is valid */
	hdr->bfwtbl_offset = SBFTBL_HEADER_LEN;
	/* No MAC table in version 2 */
	hdr->mactbl_offset = 0;
	SBFTBL_LOG_INIT("hme_area: [0x%08x_0x%08x] size [0x%x]\n",
		HADDR64_HI(sbftbl->hme_haddr64), HADDR64_LO(sbftbl->hme_haddr64),
		SBFTBL_VER2_HME_BYTES);
	hdr->signature = SBFTBL_START_SIGNATURE;

	/* Initialize elements with of table */
	rc = wlc_sbf_reset_hme_table(sbftbl, SBFTBL_FLOWBFW_ENTRY_LEN);
	if (rc != 0) {
		return BCME_ERROR;
	}

	/* Update the header to let the host know that init is complete */
	rc = wlc_sbf_update_hme_hdr(sbftbl);
	if (rc != 0) {
		WL_ERROR(("wl%d: SBFTBL transfer header fail rc [%d]\n",
			wlc->pub->unit, rc));
		return BCME_ERROR;
	}

	/* Initialize sbftbl update timer */
	sbftbl->wd_timer = timer_create(wlc->osh, wlc_sbf_update_timer, wlc);
	if (!(sbftbl->wd_timer)) {
		WL_ERROR(("wl%d: sbftbl timer init failed\n", wlc->pub->unit));
		return BCME_NORESOURCE;
	}

	/* Start sbftbl update timer */
	if (sbftbl->wd_timeout) {
		timer_start_ms(sbftbl->wd_timer, sbftbl->wd_timeout, TRUE);
		SBFTBL_LOG_INIT("Started timer 0x%px with %d ms\n",
			sbftbl->wd_timer, sbftbl->wd_timeout);
		sbftbl->enable = TRUE;
	} else {
		sbftbl->enable = FALSE;
	}

	SBFTBL_LOG_INIT("Initialization Successful\n");

	return BCME_OK;
}  // wlc_sbf_init()

/* Attach the SBFTBL module */
wlc_sbf_info_t *
BCMATTACHFN(wlc_sbf_attach)(wlc_info_t *wlc)
{
	wlc_sbf_info_t   *sbftbl_ctxt = NULL;
	sbftbl_header_t  *hdr = NULL;
	uint32           poll_interval = SBFTBL_UPDATE_INTERVAL;
	int              ctxt_size;
	char             *var;
	int              sbf_version;

	/* Set default poll_interval from nvram */
	if ((var = getvar(wlc->pub->vars, "sbftbl"))) {
		poll_interval = bcm_strtoul(var, NULL, 0);
		ASSERT(poll_interval);
		if (poll_interval == 1) {
			poll_interval = SBFTBL_UPDATE_INTERVAL;
		}
	}

	/* default defined in bcm_sbftbl.h */
	sbf_version = SBFTBL_VERSIONCODE_TO_VERSION(SBFTBL_VERSIONCODE);
	/* Dongle only supports v2 */
	if (sbf_version != SBFTBL_VER2) {
		ASSERT(0);
		return NULL;
	}

	/* Allocate memory for SBF context in wlc */
	ctxt_size = sizeof(wlc_sbf_info_t);

	sbftbl_ctxt = (wlc_sbf_info_t*)MALLOCZ(wlc->pub->osh, ctxt_size);
	if (sbftbl_ctxt == NULL) {
		WL_ERROR(("wl%d: %s: sbftbl_ctxt MALLOCZ failed; total "
				  "mallocs %d bytes\n", wlc->pub->unit,
				  __FUNCTION__, MALLOCED(wlc->osh)));
		return NULL;
	}
	SBFTBL_LOG_INIT("Allocated context [0x%px] (%d bytes)\n",
		sbftbl_ctxt, ctxt_size);

	/* Link context to the wlc */
	WLC(sbftbl_ctxt) = wlc;

	/* Initialize Header Information */
	hdr = &sbftbl_ctxt->hdr;
	hdr->version_code  = SBFTBL_VERSIONCODE;
	hdr->num_entries = SBFTBL_VER2_ENTRY_MAX;
	hdr->entry_type = SBFTBL_ENTRY_TYPE_FLOWBFW;

	ASSERT((hdr->num_entries * SBFTBL_FLOWBFW_ENTRY_LEN) <= SBFTBL_VER2_HME_BYTES);

	SBFTBL_LOG_INIT("wl%d: Version "SBFTBL_VRP_FMT" entries [%d] type [%d]\n",
			wlc->pub->unit, SBFTBL_VRP_VAL(hdr->version_code),
			hdr->num_entries, hdr->entry_type);

	/* Initialize context elements */
	sbftbl_ctxt->wd_timeout = poll_interval;

	/* Register module */
	if (wlc_module_register(wlc->pub, sbftbl_iovars,
			"sbftbl", sbftbl_ctxt,
			wlc_sbf_doiovar, NULL, NULL, NULL)) {
		WL_ERROR(("wl%d: %s wlc_module_register() failed\n",
				WLCUNIT(sbftbl_ctxt), __FUNCTION__));
		MFREE(wlc->pub->osh, sbftbl_ctxt, ctxt_size);
		return NULL;
	}

#if defined(BCMDBG)
	/* Register sbftbl dump function */
	wlc_dump_add_fns(wlc, "sbftbl",
		wlc_sbf_dump, wlc_sbf_dump_clr,
		sbftbl_ctxt);
#endif

	SBFTBL_LOG("wl%d - Registered module\n", wlc->pub->unit);

	return sbftbl_ctxt;
} // wlc_sbf_attach()

/**
 * wlc_sbf_detach - SBF module detach
 *  Called by dhd_common dhd_doiovar() function for any get opration
 *
 * returns
 *  BCME_OK:   on success
 */
void
BCMATTACHFN(wlc_sbf_detach)(wlc_sbf_info_t *sbftbl)
{
	wlc_info_t *wlc;
	int        ctxt_size;

	SBFTBL_ASSERT(sbftbl);

	wlc = WLC(sbftbl);
	SBFTBL_ASSERT(wlc);

	if (sbftbl->wd_timer != NULL) {
		timer_destroy(sbftbl->wd_timer);
	}

	/* Unregister the module */
	wlc_module_unregister(wlc->pub, "sbftbl", sbftbl);

	/* Free the SBFTBL data structure memory */
	ctxt_size = sizeof(wlc_sbf_info_t);

	MFREE(wlc->osh, sbftbl, ctxt_size);

	SBFTBL_LOG("wl%d - De-registered module\n", wlc->pub->unit);
}  // wlc_sbf_detach()

/**
 * wlc_sbf_valid - SBF module validity
 *  Called before wlc_sbf_attach() to check if feature is enable
 *
 * returns
 *  bool:   TRUE/FALSE
 */
bool
BCMATTACHFN(wlc_sbf_valid)(wlc_info_t *wlc)
{
	int poll_interval = SBFTBL_UPDATE_INTERVAL; /* Enabled by default */
	char *var;

	if (!wlc) return FALSE;

	/* Check if SBFTBL is disabled by nvram */
	if ((var = getvar(wlc->pub->vars, "sbftbl"))) {
		poll_interval = bcm_strtoul(var, NULL, 0);
	}

	if (poll_interval == 0) {
		return FALSE;
	} else {
		return TRUE;
	}
}
