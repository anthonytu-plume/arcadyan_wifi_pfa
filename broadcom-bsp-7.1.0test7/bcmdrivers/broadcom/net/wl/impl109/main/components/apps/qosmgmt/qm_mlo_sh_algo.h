/*
 * MLO Smarthaul Link Selection Algo include file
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
 * <<Broadcom-WL-IPTag/Proprietary>>
 *
 * $Id: qm_mlo_sh_algo.h $
 */

#ifndef _qm_mlo_sh_algo_h_
#define _qm_mlo_sh_algo_h_

#include "qm_mlo_sh_utils.h"

#define SH_IDLS

#define SH_IDX_ROOTAP 0
#define SH_IDX_INVALID 0xFFFF

#define SH_MLO_FLAG_NONE	0x0
#define SH_MLO_FLAG_STA		0x1
#define SH_MLO_FLAG_AGENT	0x2
#define SH_MLO_FLAG_IDLS	0x4
#define SH_MLO_FLAG_RPTR	0x8
#define SH_MLO_FLAG_SHRPTR	(SH_MLO_FLAG_RPTR | SH_MLO_FLAG_AGENT | SH_MLO_FLAG_STA)
#define SH_MLO_FLAG_NBR		0x10
#define SH_MLO_FLAG_ALGO	0x20	/* notified to algo */
#define SH_MLO_FLAG_DEL		0x40	/* mark it to be deleted */
#define SH_MLO_FLAG_PT2L	0x80	/* partial tidmap to link */

#define SH_ERROR QOSMGMT_ERROR
#define SH_PRINT QOSMGMT_PRINT
#define SH_RESP(fmt, arg...) { resp_len += snprintf(resp_buf + resp_len, \
		resp_size - resp_len, fmt, ##arg); }
#define SH_INFO QOSMGMT_INFO
#define SH_TRACE QOSMGMT_SH_TRACE
#define SH_HEXDUMP(msg, buf, len) qosmgmt_hexdump_ascii((msg), (char *)(buf), (len))

typedef enum {
	SH_STAT_CHANIM,
	SH_STAT_STA,
	SH_STAT_END
} sh_stats_type_t;

struct sh_stat_chanim {
	uint8 mlo_unit;
	uint8 txop;
	uint8 obss;
	uint8 tx;

	uint8 inbss;
	uint8 nocat;
	uint8 nopkt;
	uint8 badtx;
};

struct sh_stat_sta {
	uint8 mlo_unit;
	uint8 link_bw;
	int8 srssi;
	uint8 client_mode;

	uint32 tx_pkts;
	uint32 rx_pkts;
	uint32 tx_rate;
	uint32 rx_rate;
	uint64 tx_bytes;
	uint64 rx_bytes;

	uint8 rssi[WL_STA_ANT_MAX]; /**< average rssi per antenna */
	uint8 nf[WL_STA_ANT_MAX];     /**< per antenna noise floor */
};

/* must be compact, used in protocol messages */
typedef struct sh_stats {
	struct ether_addr mld;
	uint8 type;	/* sh_stats_type_t */
	uint8 cnt;
	union {
		struct sh_stat_chanim chanim[MAX_MLO_LINKS];
		struct sh_stat_sta sta[MAX_MLO_LINKS];
	};
} sh_stats_t;

typedef int (*sh_tidmap_set_cb_t)(void *arg, sh_tidmap_t *tm);

/* read from nvram by algo, expose it to utils */
typedef struct sh_algo_info {
	uint8 type;		/* type of algo, 0 means off */
	uint8 txop_hi;		/* thresh get out of congestion */
	uint8 txop_lo;		/* thresh fall into congestion */
	uint8 anchor_txop_lo;	/* thresh no link reduction */
	uint8 anchor_band;	/* globally xross all bh interfaces, FF means no */
	uint8 ignore_anchor;	/* disable the above selection of anchor band */
	uint8 t2lmask;		/* tid2link mask, 1 means always on all links */

	uint16 cycle_ms;	/* duration of stats collection cycle, units in ms */
	uint16 min_cycle;	/* min # of cycles has to stay b4 another change */
	float obss_ratio;       /* min ratio of obss/inbss */
} sh_algo_info_t;

int sh_add_mlo(sh_idx_t sh_idx, const sh_mlo_info_t *mi,
	const char *ifname, uint8 init_flags);
void sh_del_mlo(sh_idx_t sh_idx);
void sh_upd_mlo(sh_idx_t sh_idx, const char *ifname, uint8 flags);

int sh_stats_upd(sh_idx_t sh_idx, sh_stats_t *stats);
int sh_algo_run(void);
int sh_reset_tidmap(void);

int sh_algo_dump(char *resp_buf, uint resp_size);
int sh_idls_read_fcode(char *resp_buf, uint resp_size);
int sh_algo_init(void *arg, sh_tidmap_set_cb_t cb);
void sh_algo_deinit(void);
sh_algo_info_t *sh_algo_info_get(void);

/* This marks the start of a packed structure section. */
#include <packed_section_start.h>
BWL_PRE_PACKED_STRUCT struct sh_tidmap2rpt {
	uint8 version;			/* sh prot version */
	uint8 wlc_unit;			/* map of agent */
	struct ether_addr bap_mld;	/* bap's mld addr */
	wl_mlo_t2l_map_t t2l[MAX_MLO_LINKS];	/* link_id -1 means invalid */
};

/* This marks the end of a packed structure section. */
#include <packed_section_end.h>

int sh_send_tidmap2rpt(qosmgmt_t *qosmgmt, int agent_ix, uint8 wlc_unit,
		struct ether_addr *bap_mld, struct ether_addr *bsta_almac,
		int num, wl_mlo_t2l_map_t *t2l);
int sh_recv_tidmap_from_root(qosmgmt_t *qosmgmt, char *data, size_t len);

int sh_get_mlo_sta_stats(sh_idx_t idx, sh_stats_t *stats);

int sh_linkset_get(qosmgmt_t *qosmgmt, char *buffer, int max_len);

#endif /* _qm_mlo_sh_algo_h_ */
