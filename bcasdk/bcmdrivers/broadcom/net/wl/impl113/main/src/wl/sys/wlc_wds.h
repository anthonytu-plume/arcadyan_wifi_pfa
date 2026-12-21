/*
 * Dynamic WDS module header file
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
 * $Id: wlc_wds.h 880207 2026-10-08 09:37:20Z $
*/

#ifndef _wlc_wds_h_
#define _wlc_wds_h_

/* flags for wlc_wds_create() */
#define WDS_INFRA_BSS	0x1	/* WDS link is part of the infra mode BSS */
#define WDS_DYNAMIC	0x2	/* WDS link is dynamic */

/* APIs */
#ifdef WDS

/* module */
extern wlc_wds_info_t *wlc_wds_attach(wlc_info_t *wlc);
extern void wlc_wds_detach(wlc_wds_info_t *wds);
extern void wlc_ap_wds_probe_complete(wlc_info_t *wlc, uint txstatus, struct scb *scb);
extern int wlc_wds_create(wlc_info_t *wlc, struct scb *scb, uint flags);
extern void wlc_scb_wds_free(struct wlc_info *wlc);
extern int wlc_wds_create_link_event(wlc_info_t *wlc, struct scb *scb, bool isup);
extern bool wlc_wds_is_active(wlc_info_t *wlc);
#ifdef WLCSA
extern void wlc_wds_process_csa(wlc_info_t *wlc, wlc_bsscfg_t *cfg, wl_chan_switch_t *csa);
#endif /* WLCSA */

#if defined(DWDS)
#ifdef DPSTA
extern struct scb *wlc_dwds_client_is_ds_sta(wlc_info_t *wlc, struct ether_addr *mac);
extern bool wlc_dwds_is_ds_sta(wlc_info_t *wlc, struct ether_addr *mac);
extern bool wlc_dwds_authorized(wlc_bsscfg_t *cfg);
#endif /* DPSTA */
extern dwds_sa_t *wlc_dwds_findsa(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint8 *ea);
extern dwds_sa_t *wlc_dwds_addsa(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint8 *ea);
extern void wlc_dwds_expire_sa(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
extern void wlc_dwds_flush_salist(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
extern void wlc_dwds_dump_sa_list(void *ctx, wlc_bsscfg_t *cfg, struct bcmstrbuf *b);
#endif /* DWDS */
int wlc_update_wds_index(wlc_bsscfg_t *cfg, struct wl_if *wlif, bool op);
int wlc_get_wlif_wdsindex(struct wl_if *wlif);

#ifdef WDS_FREXP
/* rsb Tx flow for repeater WDS client on root AP */
typedef struct wds_rsb_txflow {
	uint8 tid;
	uint8 active_users;
	uint16 host_ringid;
	uint16 seqnum;
	uint8 cfp_state;
#ifdef WL_LSAD
	uint32 lsa_txmpdu;
	uint32 lsa_txbyte;
#endif /* WL_LSAD */
#if defined(WLSPP_NIC)
	sqs_virt_q_t sqs_q;
#endif /* WLSPP_NIC */
} wds_rsb_txflow_t;

struct wds_rsb {
	struct wds_rsb *next;				/* Next STA in the list */
	struct scb *d_scb;					/* Peer WDS scb interface */
	struct ether_addr ea;				/* WDS client source mac */
	wds_rsb_txflow_t *txflow[NUMPRIO];	/* WDS client host flowring mapping */
#ifdef WL_LSAD
	void *lsa_sec_cubby;				/* LSA cubby per WDS client data */
#endif /* WL_LSAD */
#ifdef WLTAF
	void *taf_cubby;					/* TAF cubby per WDS client data */
#endif /* WLTAF */
#ifdef WLBTS
	void *bts_cubby;			/* BTS scheduler cubby per WDS client (RSB) */
#endif /* WLBTS */
#ifdef SCB_TRAFFIC_MONITOR
	void * tmon_cubby;			/* traffic monitor WDS client (RSB) */
#endif
	uint16 seqctl[NUMPRIO];				/* seqctl of last received frame */
	uint16 flowid;						/* SW flowid per RSB */
	uint8 state;						/* remote STA state */
	uint used;							/* Last used time */
};

typedef struct wds_scb_cubby {
	wds_rsb_t *list;				/* list of STAs for this WDS link */
} wds_scb_cubby_t;

/*
 * External API
 */
extern struct scb *
	wlc_wds_scbfind_from_wlcif(wlc_info_t *wlc, struct wlc_if *wlcif, uint8 *addr);
extern int wlc_wds_host_ring_link(wlc_info_t *wlc, uint16 ringid, uint8 tid,
	struct scb *scb, uint16 *flowid, uint8 *da);
extern int wlc_wds_rsb_txflow_free(wlc_info_t *wlc, uint16 flowid, uint8 tid);
extern wds_rsb_t *
	wlc_wds_rsb_lkup(wlc_info_t *wlc, struct scb *scb, uint16 flowid);
extern wds_rsb_t *wlc_wds_rsb_lkup_in_scb(wlc_info_t *wlc, struct scb *scb, const uint8 *da);

wds_rsb_txflow_t *wlc_wds_flow_alloc(wlc_info_t *wlc, struct scb *scb, uint8 prio,
	uint8 user, bool tx);
extern struct ether_addr *
	wlc_wds_rsb_ea(wlc_info_t *wlc, struct scb *scb, uint16 flowid);
extern wds_rsb_t * wlc_wds_rsb_lkp(struct scb *scb);
extern wds_rsb_t *wlc_wds_rsb_lkup_by_mac(wlc_info_t *wlc, const struct ether_addr* ea);
extern int wlc_wds_find_del_rsb(wlc_info_t *wlc, const struct ether_addr *ea);
extern void wlc_wds_rsb_flush(wlc_info_t *wlc, scb_t *scb);

/* state flags */
#define RSB_MARK_TO_DEL			(1 << 0)	/* Mark it to be deleted */
#define RSB_DEL_IN_PROG			(1 << 1)	/* delete in progress */
#define RSB_UNUSABLE_WDS_STA		(1 << 2)	/* unusable or WDS STA disabled */
#define RSB_DEL_IMMED			(1 << 3)	/* Clean up immediately */

/* status */
#define RSB_TXFLOW_ALLOC(_wlc, _scb, _prio, _user)	\
	((wds_rsb_txflow_t *)wlc_wds_flow_alloc(_wlc, _scb, _prio, _user, TRUE))
#define RSB_FLOW_ENABLE_USER(flow, user)	((flow)->active_users |= (1 << (user)))
#define RSB_FLOW_DISABLE_USER(flow, user)   ((flow)->active_users &= ~(1 << (user)))
#define RSB_FLOW_USER_ENABLED(flow, user)   (((flow)->active_users & (1 << (user))) != 0)
#define RSB_FLOW_ANY_USER_ENABLED(flow) ((flow)->active_users != 0)

#define RSB_FLOWID_LOCAL_MASK	0xFFF
#define RSB_FLOWID_GLOBAL(_rsb)	((_rsb)->flowid)
#define RSB_FLOWID(_rsb)	(RSB_FLOWID_GLOBAL(_rsb) & RSB_FLOWID_LOCAL_MASK)
#define RSB_HOST_RINGID(_flow)	((_flow)->host_ringid)
#define RSB_FLOWID_INCARN_LKP(_scbstate, _flowid) (((_scbstate)->scb_lkp[_flowid]).incarnation)
#define RSB_FLOWID_INVALID	0xFFFF
#define RSB_TXFLOW(_rsb, _prio)	 ((_rsb)->txflow[_prio])
#define RSB_TO_SCB(_rsb)         ((_rsb)->d_scb)
#endif /* WDS_FREXP */
#else /* !WDS */

#define wlc_wds_attach(wlc) NULL
#define wlc_wds_detach(mwds) do {} while (0)
#define wlc_ap_wds_probe_complete(a, b, c) 0
#define wlc_wds_create(a, b, c)	0
#define wlc_scb_wds_free(a) do {} while (0)
#define wlc_wds_create_link_event(a, b, c) do {} while (0)
#define wlc_wds_process_csa(a, b, c) do {} while (0)

#define wlc_dwds_findsa(a, b, c)	NULL
#define wlc_dwds_addsa(a, b, c)		NULL
#define wlc_dwds_expire_sa(a, b) do {}	while (0)
#define wlc_dwds_flush_salist(a, b) do {} while (0)
#define wlc_dwds_dump_sa_list(a, b, c)	do {} while (0)
#define wlc_wds_is_legacy_wds_sta(a, b) do {} while (0)
#define wlc_wds_reset_link_flag(a, b) do {} while (0)
#define wlc_wds_check_association(a, b) do {} while (0)
#endif /* !WDS */

#if defined(MAXVSLAVEDEVS) && ((MAXVSLAVEDEVS) <= 32)
#define WLC_MAX_WDS MAXVSLAVEDEVS
#else
#define WLC_MAX_WDS 32u
#endif
/* Bit Map if the maximum interfaces created */
#define WLC_MAX_WDS_BMP (((1ULL << WLC_MAX_WDS) - 1) & (UINT32_MAX))

#ifdef WDS_FREXP
#define RSB_TXFLOW_GET(_wlc, _rsb, _prio, _user) \
	((wds_rsb_txflow_t *)wlc_wds_flow_get(_wlc, _rsb, _prio, _user))
#endif /* WDS_FREXP */

typedef enum {
	MLO_RSB_DELETE = WDSSTA_CFG_CMD_DEL,
	MLO_RSB_ADD = WDSSTA_CFG_CMD_ADD
} mlo_rsb_upd_type;

typedef struct mlo_sms_rsb_udp {
	struct ether_addr wds_ea;
	struct ether_addr rsb_ea;
	mlo_rsb_upd_type type;
	uint8 map_rsb_idx;	/* MAP's flowid - flowid_startid. Valid for ADD */
	/* TBD: Do we need to send more param? */
} mlo_sms_rsb_upd_t;

extern int wlc_wds_mlo_process_rsb_update(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, uint8 *param,
		int param_len, uint32 sender_linkid, uint32 info_link_id);

#endif /* _wlc_wds_h_ */
