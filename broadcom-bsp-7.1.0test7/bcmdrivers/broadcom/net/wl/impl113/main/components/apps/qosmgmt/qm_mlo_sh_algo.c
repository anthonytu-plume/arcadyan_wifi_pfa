/*
 * MLO Smarthaul Link Selection Algo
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
 * $Id: sh_algo.c $
 */
#include <fcntl.h>
#include <sys/stat.h>
#include <inttypes.h>

#include <bcmparams.h>
#include <bcmiov.h>
#include "qm_utils.h"
#include "qm_main.h"
#include "qm_cli.h"
#include "qm_mesh_utils.h"
#include "qm_mlo_sh_algo.h"
#include "qm_mlo_sh_utils.h"

/*
 * some platforms assume uint64 should use %lu instead of %llu because they think
 * uint64 is unsigned long instead of unsigned long long. This forces the compiler
 * to always treat uint64 to be unsigned long long to avoid compile errors
 */
#define SH_UINT64_CAST(a) ((unsigned long long)(a))

#define SH_STATS_FLAG_CHANIM (1 << 0)
#define SH_STATS_FLAG_STA (1 << 1)

#define SH_IDLS_TCP_RATIO_ENVELOPE 2.0
#define SH_TRILINK 3
#define SH_MAP_LINKID 0
#define SH_INVALID_CYCLE 0xFFFFFFFF

#define SH_MBH_MIN_LOAD 10	/* 10% */

/* forward declarations */
struct sh_link;
struct sh_mlo;
struct sh_mbh;
struct sh_algo;
#ifdef SH_IDLS
struct sh_idls;
#endif

static struct sh_mlo *sh_algo_find_mlo_by_ix(sh_idx_t sh_idx);
static uint8 sh_mlo_get_parent_link_wlc_unit(struct sh_mlo *mlo, uint8 link_id);
static struct sh_mbh *sh_add_mbh(struct sh_mlo *sta);
static void sh_del_mbh(struct sh_mbh *mbh);
static int sh_mbh_upd_minmax_links(struct sh_mbh *mbh);
static int sh_iovar_set_tidmap(char *ifname, const struct ether_addr *peer,
		bool force, uint dir, int num, wl_mlo_t2l_map_t *t2l);
static int sh_reset_tidmap_by_idx(sh_idx_t sh_idx);

static int sh_get_mlo_scb_stats(char *ifname, struct ether_addr *mld,
		sh_stats_t *stats);

typedef int (*sh_ls_prep_func_t)(struct sh_mbh *mbh);
/* the benefit score if adding this specific link to the linkset */
typedef int (*sh_ls_expand_score_func_t)(struct sh_mbh *mbh, uint8 link_id);
/* the benefit score if removing this specific link from the linkset */
typedef int (*sh_ls_reduce_score_func_t)(struct sh_mbh *mbh, uint8 link_id);

/* mlo smarthaul link selection algorithms */
struct sh_ls_algo {
	int type;
	sh_ls_prep_func_t prep;
	sh_ls_expand_score_func_t expand_score;
	sh_ls_reduce_score_func_t reduce_score;
} sh_ls_algo_t;

/* forward function declaration for algo type 1 */
static int sh_ls_prep_1(struct sh_mbh *mbh);
static int sh_ls_expand_score_1(struct sh_mbh *mbh, uint8 link_id);
static int sh_ls_reduce_score_1(struct sh_mbh *mbh, uint8 link_id);

/* forward function declaration for algo type 2 */
static int sh_ls_prep_2(struct sh_mbh *mbh);
static int sh_ls_expand_score_2(struct sh_mbh *mbh, uint8 link_id);
static int sh_ls_reduce_score_2(struct sh_mbh *mbh, uint8 link_id);

/* internal representation of the stats */
typedef struct sh_link_stats {
	/* -- from chanim_stats */
	uint8 txop;
	uint8 obss;
	uint8 tx;
	uint8 inbss;
	uint8 nocat;
	uint8 nopkt;
	uint8 badtx;

	/* -- from mlo scb_stats */
	uint32 tx_pkts;	/* tx pkts */
	uint32 rx_pkts;	/* rx pkts */
	uint64 tx_bytes;	/* tx bytes */
	uint64 rx_bytes;	/* rx bytes */
	uint32 tx_rate;	/* rate used by tx pkts */
	uint32 rx_rate;	/* rate used by rx pkts */

	uint8 link_bw;
	int8 srssi;
	uint8 client_mode;

	uint8 rssi[WL_STA_ANT_MAX];
	uint8 nf[WL_STA_ANT_MAX];

	/* -- from mlo tidmap */
	uint8 tidmap[MAX_MLO_LINKS];

	uint32 last_tx_pkts;
	uint32 last_rx_pkts;
	uint64 last_tx_bytes;
	uint64 last_rx_bytes;
} sh_link_stats_t;

typedef struct sh_link {
	bool valid;		/* this link element is valid */
	uint8 link_id;
	uint8 wlc_unit;
	uint8 band_ix;		/* 0: 6G, 1: 5G, 2: 2G */
	uint16 chspec;
	struct sh_mlo *mlo; /* back pointer */

	/* dynamic from last stats */
	struct sh_link_stats stats;
} sh_link_t;

typedef struct sh_mlo {
	struct sh_mlo *next;	/* next MLO node */
	struct sh_mlo *ap;	/* apream node */
	struct sh_mbh *mbh;	/* link states */
	struct sh_algo *algo;	/* back pointer */
	const sh_mlo_info_t *mlo_info;
	const char *ifname;

	sh_idx_t ix;		/* index of MLO interface */
	uint8 flags;
	uint8 sta_cnt;
	uint8 link_cnt;
	uint8 cfg_linkset;	/* linkset user configed */

	uint32 sta_stats_prev;		/* cycle # of the 2nd last stats update */
	uint32 sta_stats_cycle;		/* cycle # of the latest stats update */
	uint32 chanim_stats_cycle;	/* cycle # of the latest stats update */
	struct sh_link link[MAX_MLO_LINKS];
} sh_mlo_t;

typedef enum sh_dir {
	SH_UL,
	SH_DL,
	SH_NDIR
} sh_dir_t;

typedef struct sh_mbh {
	struct sh_mbh *next;	/* next AP backhaul interface */
	struct sh_algo *algo;	/* back pointer */
	struct sh_mlo *ap;
	struct sh_mlo *sta;

	sh_idx_t ix;		/* index of a BH == the STA node's index */
	uint8 link_cnt;
	uint8 anchor_link;	/* current anchor link */
	uint8 min_link;		/* link with the least bw */
	uint8 max_link;		/* link with the most bw */
	uint8 aspect_ratio;	/* ratio of (tot_bw - min_bw) / min_bw */
	uint8 cfg_linkset;	/* linkset user configed */
	uint8 cur_linkset[SH_NDIR];	/* cur bitmap of links */
	uint8 can_linkset[SH_NDIR];	/* candidate bitmap of links */

	uint32 change_cycle;	/* cycle # of last linkset change */

	/* for idls runtime evaluation, update very cycle */
	bool is_tcp;
	sh_dir_t tcp_dir;
	uint64 tx_bytes;
	uint64 rx_bytes;
	uint64 tcp_data_bytes;	/* either tx_bytes or rx_bytes based on dir, easier to use */
} sh_mbh_t;

#ifdef SH_IDLS

typedef enum sh_idls_fcode {
	IDLS_FCODE_0_ACTIVE = 0,
	IDLS_FCODE_1_NO_TCP = 1,
	IDLS_FCODE_2_TCP_NSGNF = 2,
	IDLS_FCODE_3_MISMATCH_DIR = 3,
	IDLS_FCODE_4_TCP_RATIO = 4,
	IDLS_FCODE_5_RAP_STATS_AGE = 5,
	IDLS_FCODE_6_MAX_OBSS_EXT = 6,
	IDLS_FCODE_7_MAX_OBSS = 7,
	IDLS_FCODE_8_TXOP_HI = 8,
	IDLS_FCODE_9_TXOP_LO = 9,
	IDLS_FCODE_10_NO_ACTIVE_LK = 10,
	IDLS_FCODE_MAX
} sh_idls_fcode_t;

static const char *fcode_names[] = {
	"0_ACTIVE",
	"1_NO_TCP",
	"2_TCP_NSGNF",
	"3_MISMATCH_DIR",
	"4_TCP_RATIO",
	"5_RAP_STATS_AGE",
	"6_MAX_OBSS_EXT",
	"7_MAX_OBSS",
	"8_TXOP_HI",
	"9_TXOP_LO",
	"10_NO_ACTIVE_LK",
	"MAX",
};

/* aggregated stats for mlo interfaces */
struct sh_idls_mlo_stats {
	/* raw data */
	uint64 tx_bytes;
	uint64 rx_bytes;

	/* cooked results */
	uint64 tcp_data_bytes;
	uint64 tcp_ack_bytes;

	bool is_tcp;
	sh_dir_t dir;
	float bytes_ratio;
};

typedef enum idls_state {
	IDLS_STATE_DEFAULT,
	IDLS_STATE_SH,
	IDLS_STATE_IDLS
} idls_state_t;

#define IDLS_MIN_ASPECT_RATIO 4

struct sh_idls_info {
	bool enabled;
	uint8 txop_hi;
	uint8 txop_lo;
	uint8 min_mcs;
	uint8 max_obss;
	uint8 max_obss_ext;
	uint8 sgnf_perc;
	uint8 aspect_ratio;
	uint16 tcp_ratio_hi;
	uint16 tcp_ratio_lo;
};

struct sh_idls {
	struct sh_idls_info info;

	/* runtime state */
	idls_state_t state;
	uint8 active_min_link;		/* link excluded from tcp data now */

	/* updated/overwritten at beginning of each idls cycle
	 *
	 * all fields prefixed with max_ means the state copied out of the mbh with
	 * the most heavy tcp traffic. it can be indirectly accessed by the mbh instance
	 * and idls only keeps an index, but for now keep a cached copy to make programming
	 * easier to follow
	 *
	 * tot_tx_bytes, tot_rx_bytes are aggregated stats for the whole idls system (for now
	 * the sums of all mlo devices, may be extended to cover all devices later)
	 *
	 * tot_bidi_bytes is another convendient field to sum tot_tx_bytes and tot_rx_bytes.
	 */
	uint8 max_linkset;	/* linkset of the mlo with the heaviest TCP traffic */
	uint8 min_link;	/* link with the least bw, to be excluded from tcp_data */
	sh_dir_t max_tcp_dir;
	sh_idx_t max_tcp_ix;
	sh_idx_t max_bidi_ix;
	sh_dir_t tot_dir;
	uint64 tot_tx_bytes;
	uint64 tot_rx_bytes;
	uint64 tot_bidi_bytes;	/* a little redundant */
	uint64 max_tcp_bytes;

	uint32 fcode_cycle;
	sh_idls_fcode_t fcode;
	uint fcode_hist[IDLS_FCODE_MAX];
};

static bool
sh_idls_is_active(struct sh_idls *idls)
{
	return idls->state == IDLS_STATE_IDLS;
}

static void sh_idls_exit(struct sh_idls *idls);
static int sh_idls_run(void);
#endif /* SH_IDLS */

struct sh_algo {
	struct sh_algo_info info;
#ifdef SH_IDLS
	struct sh_idls idls;
#endif
	void *arg;
	sh_tidmap_set_cb_t cb;

	uint32 cycle;		/* increase by 1 every cycle */
	bool enabled;
	uint8 mlo_cnt;		/* num of mlo bh interfaces managed */
	uint8 mbh_cnt;		/* num of mlo backhauls  managed */
	struct sh_mlo *mlo;	/* list of nodes */
	struct sh_mbh *mbh;	/* list of links */
	const struct sh_ls_algo *ls_algo;	/* per bh interface algo */
};

const static struct sh_ls_algo g_sh_ls_algo[] = {
	{1, sh_ls_prep_1, sh_ls_expand_score_1, sh_ls_reduce_score_1},
	{2, sh_ls_prep_2, sh_ls_expand_score_2, sh_ls_reduce_score_2},
	{0, NULL, },
};

static struct sh_algo g_algo;

typedef struct sh_band_spec {
	uint8 band;		/* 6, 5, 2 */
	uint8 band_ix;		/* 0, 1, 2 */
	chanspec_t spec;	/* band field in chanspec */
} sh_band_spec_t;

static const sh_band_spec_t band_spec[] = {
	{6, 0, WL_CHANSPEC_BAND_6G},
	{5, 1, WL_CHANSPEC_BAND_5G},
	{2, 2, WL_CHANSPEC_BAND_2G},
	{0, 0, 0},
};
#define sh_bandix2band(bix) band_spec[bix].band

static uint8
sh_chanspec2bandix(chanspec_t chspec)
{
	uint16 spec = CHSPEC_BAND(chspec);
	const sh_band_spec_t *bs = &band_spec[0];

	for (; bs->band; bs++) {
		if (bs->spec == spec)
			return bs->band_ix;
	}

	ASSERT(FALSE);
	return 0xFF;
}

static uint8
sh_band2ix(uint band)
{
	for (const sh_band_spec_t *bs = &band_spec[0]; bs->spec; bs++) {
		if (bs->band == band)
			return bs->band_ix;
	}
	ASSERT(FALSE);
	return 0xFF;
}

static uint16
sh_algo_chspec_to_bw(uint16 chspec)
{
	uint16 bw, b = CHSPEC_BW(chspec);

	switch (b) {
	case WL_CHANSPEC_BW_20:
		bw = 20;
		break;

	case WL_CHANSPEC_BW_40:
		bw = 40;
		break;

	case WL_CHANSPEC_BW_80:
		bw = 80;
		break;

	case WL_CHANSPEC_BW_160:
		bw = 160;
		break;

	case WL_CHANSPEC_BW_320:
		bw = 320;
		break;

	default:
		bw = 0;
		SH_ERROR("chspec=%x, b=%x\n", chspec, b);
		ASSERT(FALSE);
		break;
	}

	return bw;
}

static float
sh_norm_ratio(uint64 txb, uint64 rxb)
{
	float nr;

	/* avoid div0 */
	txb = txb > 0 ? txb : 1;
	rxb = rxb > 0 ? rxb : 1;

	nr = (txb * 1.0) / rxb;
	return (nr >= 1) ? nr : (1 / nr);
}

static uint
sh_link_tot_obss(struct sh_link *sl)
{
	return sl->stats.obss + sl->stats.nocat + sl->stats.nopkt;
}

static uint
sh_link_tot_inbss(struct sh_link *sl)
{
	return sl->stats.tx + sl->stats.inbss;
}

static void
sh_mlo_stamp_sta_stats(struct sh_mlo *mlo)
{
	mlo->sta_stats_prev = mlo->sta_stats_cycle;
	mlo->sta_stats_cycle = mlo->algo->cycle;
}

static void
sh_mlo_stamp_chanim_stats(struct sh_mlo *mlo)
{
	mlo->chanim_stats_cycle = mlo->algo->cycle;
}

static int
sh_mlo_get_sta_stats_age(struct sh_mlo *mlo)
{
	return mlo->algo->cycle - mlo->sta_stats_cycle;
}

static int
sh_mlo_get_sta_stats_prev_age(struct sh_mlo *mlo)
{
	return mlo->algo->cycle - mlo->sta_stats_prev;
}

static int
sh_mlo_get_chanim_stats_age(struct sh_mlo *mlo)
{
	return mlo->algo->cycle - mlo->chanim_stats_cycle;
}

static int
sh_mlo_dump(struct sh_mlo *mlo, char *resp_buf, uint resp_size)
{
	int resp_len = 0;
	int chanim_age = sh_mlo_get_chanim_stats_age(mlo);
	int sta_age = sh_mlo_get_sta_stats_age(mlo);
	int prev_age = sh_mlo_get_sta_stats_prev_age(mlo);

	SH_RESP("mlo %x, %s flags %x sta_cnt %u lk_cnt %u cfg_lkst %x stats_cycle (%u, %u, %u),"
			" age (%d, %d)\n",
			mlo->ix, mlo->ifname ? mlo->ifname : "null name", mlo->flags, mlo->sta_cnt,
			mlo->link_cnt, mlo->cfg_linkset, mlo->chanim_stats_cycle,
			mlo->sta_stats_prev, mlo->sta_stats_cycle, chanim_age, sta_age);
	for (int i = 0; i < MAX_MLO_LINKS; i++) {
		sh_link_t *lk = &mlo->link[i];
		sh_link_stats_t *s = &lk->stats;

		if (!lk->valid && (i != 0))
			continue;

		if (lk->valid) {
			SH_RESP("\t link %u wlc%u band %u chspec %x\n", lk->link_id, lk->wlc_unit,
				lk->band_ix, lk->chspec);
		} else {
			SH_RESP("\t link %u invalid for mlo dev, but root's MAP\n", i);
		}

		if (chanim_age <= 1) {
			SH_RESP("\t txop %u obss %u tx %u inbss %u nocat %u nopkt %u badtx %u\n",
					s->txop, s->obss, s->tx, s->inbss, s->nocat, s->nopkt,
					s->badtx);
		}

		if (sta_age <= 1) {
			SH_RESP("\t txb %llu rxb %llu txr %u rxr %u srssi %d lkbw %u\n",
					s->tx_bytes, s->rx_bytes, s->tx_rate, s->rx_rate,
					s->srssi, s->link_bw);
			if (prev_age == (sta_age + 1)) {
				int64 dtxb = s->tx_bytes - s->last_tx_bytes;
				int64 drxb = s->rx_bytes - s->last_rx_bytes;
				float nr = sh_norm_ratio(dtxb, drxb);

				SH_RESP("\t delta: txb %llu, rxb %llu, tcp_r %f\n",
						SH_UINT64_CAST(dtxb), SH_UINT64_CAST(drxb),
						nr);
			}
		}
		SH_RESP("\n");
	}

	return resp_len;
}

static int
sh_mbh_dump(struct sh_mbh *mbh, char *resp_buf, uint resp_size)
{
	int resp_len = 0;
	float nr = sh_norm_ratio(mbh->tx_bytes, mbh->rx_bytes);

	SH_RESP("mbh %x ap %x lk_cnt %u, anchor %u, cfg_lkst %x, lkst %x:%x, chg_cycle %u\n",
			mbh->ix, mbh->ap->ix, mbh->link_cnt, mbh->anchor_link,
			mbh->cfg_linkset, mbh->cur_linkset[SH_DL], mbh->cur_linkset[SH_UL],
			mbh->change_cycle);

	/* ignore can_linkset which is only internal & transiant */
	SH_RESP("\t min_link %u, max_link %u, aspect_r %u, tcp (%u dir %u bytes %llu), "
			"bytes (tx %llu, rx %llu), tcp_r %f\n", mbh->min_link, mbh->max_link,
			mbh->aspect_ratio, mbh->is_tcp, mbh->tcp_dir,
			SH_UINT64_CAST(mbh->tcp_data_bytes),
			SH_UINT64_CAST(mbh->tx_bytes), SH_UINT64_CAST(mbh->rx_bytes),
			nr);

	return resp_len;
}

#ifdef SH_IDLS
int
sh_idls_read_fcode(char *resp_buf, uint resp_size)
{
	struct sh_algo *algo = &g_algo;
	struct sh_idls *idls = &algo->idls;
	int resp_len = 0;

	/* clear on read */
	SH_RESP("Duration %d cycles\n\n", algo->cycle - idls->fcode_cycle);
	for (int i = 0; i < IDLS_FCODE_MAX; i++) {
		SH_RESP("\t%s\t\t%u\n", fcode_names[i], idls->fcode_hist[i]);
		idls->fcode_hist[i] = 0;
	}
	SH_RESP("\n");

	idls->fcode_cycle = algo->cycle;
	return resp_len;
}

static int
sh_idls_dump(char *resp_buf, uint resp_size)
{
	struct sh_algo *algo = &g_algo;
	struct sh_idls *idls = &algo->idls;
	struct sh_idls_info *sii = &idls->info;
	int resp_len = 0;
	float nr = sh_norm_ratio(idls->tot_tx_bytes, idls->tot_rx_bytes);

	SH_RESP("idls: en %u state %u, txop hi %u lo %u, min_mcs %u max_obss %u/%u "
			"sgnf_perc %u asp_ratio %u tcp_ratio %u/%u\n",
			sii->enabled, idls->state, sii->txop_hi, sii->txop_lo, sii->min_mcs,
			sii->max_obss, sii->max_obss_ext, sii->sgnf_perc, sii->aspect_ratio,
			sii->tcp_ratio_hi, sii->tcp_ratio_lo);

	SH_RESP("\t active_min_link %u, max_linkset %x, min_link %u, max tcp (dir %u, "
			"ix %x, bytes %llu)\n",
			idls->active_min_link, idls->max_linkset, idls->min_link,
			idls->max_tcp_dir, idls->max_tcp_ix,
			SH_UINT64_CAST(idls->max_tcp_bytes));

	SH_RESP("\t max_bidi_ix %u, bytes (tx %llu, rx %llu, tot %llu), ratio %f\n",
			idls->max_bidi_ix, SH_UINT64_CAST(idls->tot_tx_bytes),
			SH_UINT64_CAST(idls->tot_rx_bytes),
			SH_UINT64_CAST(idls->tot_bidi_bytes), nr);

	SH_RESP("\n");
	return resp_len;
}
#else	/* SH_IDLS */
#define sh_idls_dump(resp_buf, resp_size) 0
#define sh_idls_read_fcode(resp_buf, resp_size) 0
#endif	/* !SH_IDLS */

int
sh_algo_dump(char *resp_buf, uint resp_size)
{
	struct sh_algo *algo = &g_algo;
	struct sh_algo_info *sai = &algo->info;
	struct sh_mbh *mbh;
	struct sh_mlo *mlo;
	int resp_len = 0;

	SH_PRINT("algo: en %u, mlo_cnt %u mbh_cnt %u cycle %u type %u txop hi %u lo %u "
			"t2lmask %x cycle_ms %u obss_ratio %f\n", algo->enabled, algo->mlo_cnt,
			algo->mbh_cnt, algo->cycle, sai->type, sai->txop_hi, sai->txop_lo,
			sai->t2lmask, sai->cycle_ms, sai->obss_ratio);

	resp_len += sh_idls_dump(resp_buf + resp_len, resp_size - resp_len);

	for (mlo = algo->mlo; mlo; mlo = mlo->next)
		resp_len += sh_mlo_dump(mlo, resp_buf + resp_len, resp_size - resp_len);

	for (mbh = algo->mbh; mbh; mbh = mbh->next)
		resp_len += sh_mbh_dump(mbh, resp_buf + resp_len, resp_size - resp_len);

	return resp_len;
}

static uint8
sh_mbh_band2link(struct sh_mbh *mbh, uint8 band)
{
	uint8 band_ix = sh_band2ix(band);

	ASSERT(mbh && mbh->sta);
	for (int i = 0; i < MAX_MLO_LINKS; i++) {
		sh_link_t *sl = &mbh->sta->link[i];
		if (!sl->valid)
			continue;
		if (band_ix == sl->band_ix)
			return sl->link_id;
	}

	ASSERT(FALSE);
	return 0xFF;
}

static bool
sh_mbh_is_ready(struct sh_mbh *mbh)
{
	return mbh && (mbh->link_cnt > 1);
}

static void
sh_mbh_fix_anchor_band(struct sh_mbh *mbh, uint8 band)
{
	uint8 link_id = sh_mbh_band2link(mbh, band);
	mbh->anchor_link = link_id;
}

static void
sh_mbh_free(struct sh_mbh *mbh)
{
	char mld_str[ETHER_ADDR_STR_LEN];

	ASSERT(!mbh->next);
	if (mbh->sta) {
		ether_etoa((uint8 *)&mbh->sta->mlo_info->self_mld_addr, mld_str);
		SH_INFO("mbh %p, ix=%x, mld=%s, sta %p, ap %p\n", mbh, mbh->ix, mld_str,
				mbh->sta, mbh->ap);
	}

	SH_TRACE("mbh %p is freed\n", mbh);
	MFREE(mbh);
}

static struct sh_mbh *
sh_algo_find_mbh_by_ix(int mbh_ix)
{
	struct sh_algo *algo = &g_algo;
	struct sh_mbh *mbh = algo->mbh;

	while (mbh) {
		if (mbh->ix == mbh_ix)
			return mbh;
		mbh = mbh->next;
	}

	return NULL;
}

static int
sh_mbh_get_iovar_t2l(struct sh_mbh *mbh, wl_mlo_t2l_map_t *t2l)
{
	int i, cnt = 0, num = mbh->sta->link_cnt;
	uint8 ul_tidmap, dl_tidmap;
	uint8 t2lmask = 0;

	if (mbh->sta->flags & SH_MLO_FLAG_PT2L) {
		t2lmask = mbh->algo->info.t2lmask;
	}

	bzero(t2l, num * sizeof(*t2l));
	for (i = 0; i < MAX_MLO_LINKS; i++) {
		if ((mbh->cfg_linkset & (1 << i)) == 0)
			continue;

		ASSERT(mbh->sta->link[i].valid);

		ul_tidmap = (mbh->cur_linkset[SH_UL] & (1 << i)) ? 0xFF : t2lmask;
		dl_tidmap = (mbh->cur_linkset[SH_DL] & (1 << i)) ? 0xFF : t2lmask;

		/* fix it to bidirection, maybe change later */
		t2l[cnt].tid_map[EHT_TID_MAP_DIR_UPLINK] = ul_tidmap;
		t2l[cnt].tid_map[EHT_TID_MAP_DIR_DNLINK] = dl_tidmap;
		t2l[cnt].link_id = i;
		SH_TRACE("mbh %x link %d UP %02x DN %02x, cnt=%d\n", mbh->ix, i,
				ul_tidmap, dl_tidmap, cnt);
		cnt++;
	}

	return BCME_OK;
}

/*
 * set tidmap of both sides of an MLO link based on cur_tidmap[]
 */
int
sh_mbh_set_tidmap(struct sh_mbh *mbh)
{
	struct sh_mlo *mlo = mbh->sta;
	wl_mlo_t2l_map_t t2l[MAX_MLO_LINKS];
	char ifname[IFNAMSIZ];
	int ret = BCME_OK;

	ASSERT(mlo->ifname);
	strlcpy(ifname, mlo->ifname, sizeof(ifname));
	SH_TRACE("mbh %x set tidmap, linkset %x:%x\n", mbh->ix,
			mbh->cur_linkset[SH_DL], mbh->cur_linkset[SH_UL]);

_retry_t2l:
	ret = sh_mbh_get_iovar_t2l(mbh, t2l);
	if (BCME_OK != ret) {
		SH_ERROR("failed to get t2l for mlo link %x\n", mbh->ix);
		return ret;
	}

	/* the command is to be issued on the AP, so wlx should be its AP's view */
	mbh->change_cycle = mbh->algo->cycle;
	ret = sh_iovar_set_tidmap(ifname, &mlo->mlo_info->self_mld_addr,
			FALSE, 0, mlo->link_cnt, t2l);
	if (ret != BCME_OK) {
		if (mlo->flags & SH_MLO_FLAG_PT2L) {
			SH_ERROR("failed to set tidmap with partial mapping (PT2L), "
				"falling back to full mapping...\n");
			mlo->flags &= ~SH_MLO_FLAG_PT2L;
			goto _retry_t2l;
		}
		return ret;
	}

	usleep(100 * 1000);
	ret = sh_iovar_set_tidmap(ifname, &mlo->mlo_info->self_mld_addr,
			FALSE, 1, mlo->link_cnt, t2l);
	if (ret != BCME_OK) {
		if (mlo->flags & SH_MLO_FLAG_PT2L) {
			SH_ERROR("failed to set tidmap (uplink) with partial mapping (PT2L),"
				" falling back to full mapping...\n");
			mlo->flags &= ~SH_MLO_FLAG_PT2L;
			goto _retry_t2l;
		}
		return ret;
	}

	return BCME_OK;
}

static int
sh_mlo_add_link(struct sh_mlo *mlo, uint8 link_id, const sh_mlo_link_info_t *li)
{
	struct sh_link *sl = &mlo->link[link_id];

	ASSERT(link_id < MAX_MLO_LINKS);
	if (sl->valid)
		return BCME_BADARG;

	/* link_id, wlc_unit are from the peer device's view instead of the rootap's view */
	sl->link_id = li->link_id;
	sl->wlc_unit = li->wlc_unit;
	sl->chspec = li->chspec;
	sl->band_ix = sh_chanspec2bandix(sl->chspec);
	sl->mlo = mlo;

	mlo->cfg_linkset |= (1 << link_id);
	mlo->link_cnt++;

	sl->valid = TRUE;
	SH_TRACE("mlo %x add link %u, dev view wl %u, band_ix%u, link %u, chspec %x\n",
		mlo->ix, link_id, sl->wlc_unit, sl->band_ix, sl->link_id, sl->chspec);
	return BCME_OK;
}

static void
sh_mlo_del_link(struct sh_mlo *mlo, int link_id)
{
	struct sh_link *sl = &mlo->link[link_id];
	ASSERT(link_id < MAX_MLO_LINKS);
	mlo->cfg_linkset &= ~(1 << link_id);
	mlo->link_cnt--;
	sl->valid = FALSE;
	SH_TRACE("mlo %x del link %d\n", mlo->ix, link_id);
}

/*
 * The link_id & wlc_unit field in sh_link are the views from the device derived from the
 * device model. When issuing IOVARs on the parent AP, we use the parent view.
 *
 * Here link_id is always aligned with the root AP view.
 */
static uint8
sh_mlo_get_parent_link_wlc_unit(struct sh_mlo *mlo, uint8 link_id)
{
	ASSERT(mlo->ap);
	return mlo->ap->link[link_id].wlc_unit;
}

static uint8
sh_mlo_get_root_link_id(struct sh_mlo *mlo, const sh_mlo_link_info_t *li)
{
	struct sh_mlo *rootap = sh_algo_find_mlo_by_ix(SH_IDX_ROOTAP);
	uint8 band_ix, link_id = MAX_MLO_LINKS;
	int i;

	/* if there is no rootap yet, this mlo must be rootap itself */
	if (!rootap) {
		ASSERT(mlo->ix == SH_IDX_ROOTAP);
		return li->link_id;
	}

	/* find the link_id of the same band on the rootap */
	band_ix = sh_chanspec2bandix(li->chspec);
	for (i = 0; i < MAX_MLO_LINKS; i++) {
		/* do not check valid or not, see below */
		if (rootap->link[i].band_ix == band_ix) {
			link_id = i;
			break;
		}
	}

	if (link_id == MAX_MLO_LINKS) {
		struct sh_link *sl;

		/* is it possible an MLO device supports a band that the rootap doesn't? */
		SH_ERROR("mlo %x has link wl%u not supported by rootAP, "
				"band_ix %u, link_id %u\n",
				mlo->ix, li->wlc_unit, band_ix, li->link_id);

		/* add a new (invalid) entry with band_ix for the rootap */
		ASSERT(rootap->link_cnt < MAX_MLO_LINKS);
		link_id = rootap->link_cnt++;
		sl = &rootap->link[link_id];
		ASSERT(!sl->valid);	/* keep it invalid, but set band_ix */
		sl->band_ix = band_ix;

		/* move on, keep it invalid because rootap does not have this radio */
	}
	return link_id;
}

static int
sh_mlo_add_links(struct sh_mlo *mlo)
{
	const sh_mlo_info_t *mi = mlo->mlo_info;
	const sh_mlo_link_info_t *li;
	int i, err = BCME_OK;

	ASSERT(mi->mlo_num_links < MAX_MLO_LINKS);
	bzero(mlo->link, sizeof(mlo->link));
	mlo->cfg_linkset = 0;
	mlo->link_cnt = 0;

	for (i = 0; i < mi->mlo_num_links; i++) {
		uint8 link_id;

		li = &mi->mlo_link_info[i];
		link_id = sh_mlo_get_root_link_id(mlo, li);
		err = sh_mlo_add_link(mlo, link_id, li);
		if (err) {
			SH_ERROR("mlo %x failed to add link %u, err %d\n",
					mlo->ix, i, err);
			return err;
		}
	}

	SH_INFO("mlo %x added %d links, linkset %x\n", mlo->ix,
			mlo->link_cnt, mlo->cfg_linkset);
	return BCME_OK;
}

static void
sh_mbh_add_links(struct sh_mbh *mbh)
{
	struct sh_mlo *ap, *sta;
	int i, link_cnt = 0;
	uint8 cfg_linkset = 0xFF;

	ap = mbh->ap;
	sta = mbh->sta;
	ASSERT(ap && sta);
	cfg_linkset &= ap->cfg_linkset;
	cfg_linkset &= sta->cfg_linkset;

	for (i = 0; i < MAX_MLO_LINKS; i++)
		if ((1 << i) & cfg_linkset)
			link_cnt++;

	/* initialize the candidate and active linkset */
	mbh->cfg_linkset = cfg_linkset;
	mbh->cur_linkset[SH_UL] = cfg_linkset;
	mbh->cur_linkset[SH_DL] = cfg_linkset;
	mbh->can_linkset[SH_UL] = cfg_linkset;
	mbh->can_linkset[SH_DL] = cfg_linkset;
	mbh->link_cnt = link_cnt;
	SH_INFO("mbh %x added %d links, linkset %x\n", mbh->ix,
			mbh->link_cnt, cfg_linkset);

	(void)sh_mbh_upd_minmax_links(mbh);
	mbh->is_tcp = FALSE;
}

static struct sh_mlo *
sh_algo_find_mlo_by_ix(sh_idx_t sh_idx)
{
	struct sh_algo *algo = &g_algo;
	struct sh_mlo *cur = algo->mlo;

	while (cur) {
		if (cur->ix == sh_idx) {
			return cur;
		}
		cur = cur->next;
	}
	return NULL;
}

static bool
sh_mlo_is_rootap(struct sh_mlo *mlo)
{
	return (mlo->ix == SH_IDX_ROOTAP);
}

static struct sh_mlo *
sh_mlo_get_ap(struct sh_mlo *mlo)
{
	ASSERT(!sh_mlo_is_rootap(mlo));
	return sh_algo_find_mlo_by_ix(SH_IDX_ROOTAP);
}

int
sh_add_mlo(sh_idx_t sh_idx, const sh_mlo_info_t *mi,
	const char *ifname,  uint8 flags)
{
	struct sh_algo *algo = &g_algo;
	struct sh_mlo *mlo = NULL;

	SH_TRACE("sh_idx %d, mi %p, flags %x\n", sh_idx, mi, flags);

	/* sanity check, no duplicate sh bh is allowed */
	if (sh_algo_find_mlo_by_ix(sh_idx)) {
		SH_ERROR("duplicate sh_idx %d\n", sh_idx);
		return BCME_BADARG;
	}

	mlo = MALLOCZ(sizeof(*mlo));
	if (!mlo)
		return BCME_NOMEM;

	mlo->algo = algo;
	mlo->ix = sh_idx;
	mlo->flags = flags;
	mlo->mlo_info = mi;
	mlo->ifname = ifname;

	mlo->sta_stats_prev = SH_INVALID_CYCLE;
	mlo->sta_stats_cycle = SH_INVALID_CYCLE;
	mlo->chanim_stats_cycle = SH_INVALID_CYCLE;

	if (!sh_mlo_is_rootap(mlo)) {
		struct sh_mlo *ap = sh_mlo_get_ap(mlo);
		ASSERT(ap);
		if (!ap) {
			MFREE(mlo);
			return BCME_ERROR;
		}
		mlo->ap = ap;
		ap->sta_cnt++;
	}

	sh_mlo_add_links(mlo);

	if (mlo->ap) {
		mlo->mbh = sh_add_mbh(mlo);
		if (!mlo->mbh) {
			mlo->ap->sta_cnt--;
			MFREE(mlo);
			return BCME_ERROR;
		}
	}

	mlo->next = algo->mlo;
	algo->mlo = mlo;
	algo->mlo_cnt++;

	SH_TRACE("mlo %p add, ix=%x, " MACF " mlo_cnt %u\n",
			mlo, mlo->ix, ETHER_TO_MACF(mlo->mlo_info->self_mld_addr),
			algo->mlo_cnt);
	return BCME_OK;
}

void
sh_del_mlo(sh_idx_t sh_idx)
{
	struct sh_algo *algo = &g_algo;
	struct sh_mlo *mlo, *cur;

	mlo = sh_algo_find_mlo_by_ix(sh_idx);
	if (!mlo)
		return;

	if (mlo->mbh) {
		sh_del_mbh(mlo->mbh);
		mlo->mbh = NULL;
	}

	ASSERT(algo->mlo_cnt);
	algo->mlo_cnt--;
	if (mlo == algo->mlo) {
		algo->mlo = mlo->next;
	} else {
		for (cur = algo->mlo; cur->next != mlo; cur = cur->next) { }
		cur->next = mlo->next;
	}

	for (int i = 0; i < MAX_MLO_LINKS; i++) {
		if (mlo->link[i].valid)
			sh_mlo_del_link(mlo, i);
	}
	ASSERT(mlo->link_cnt == 0);

	if (mlo->ap) {
		ASSERT(mlo->ap->sta_cnt > 0);
		mlo->ap->sta_cnt--;
		mlo->ap = NULL;
	}

	SH_TRACE("mlo %p del, ix=%x, " MACF "mlo_cnt %u\n",
			mlo, mlo->ix, ETHER_TO_MACF(mlo->mlo_info->self_mld_addr),
			algo->mlo_cnt);
	MFREE(mlo);
}

void
sh_upd_mlo(sh_idx_t sh_idx, const char *ifname, uint8 flags)
{
	struct sh_mlo *mlo = sh_algo_find_mlo_by_ix(sh_idx);
	if (mlo) {
		(void)sh_reset_tidmap_by_idx(sh_idx);

		mlo->flags = flags;
		mlo->ifname = ifname;
		if (!mlo->ap)
			return;

		ASSERT(mlo->mbh && (mlo->mbh->sta == mlo));

		/* update the mlo link info */
		sh_mlo_add_links(mlo);
		sh_mbh_add_links(mlo->mbh);
	}
}

static struct sh_mbh *
sh_add_mbh(struct sh_mlo *sta)
{
	struct sh_algo *algo = &g_algo;
	struct sh_mlo *ap = sta->ap;
	struct sh_mbh *mbh = sta->mbh;
	sh_idx_t sh_idx = sta->ix;

	ASSERT(ap && !mbh);
	SH_TRACE("sh_idx %x, ap %x\n", sh_idx, ap->ix);

	/* sanity check, no duplicate sh bh is allowed */
	if (sh_algo_find_mbh_by_ix(sh_idx)) {
		SH_ERROR("duplicate sh_idx %d\n", sh_idx);
		return NULL;
	}

	mbh = MALLOCZ(sizeof(*mbh));
	if (!mbh)
		return NULL;

	mbh->algo = algo;
	mbh->ix = sh_idx;
	mbh->ap = ap;
	mbh->sta = sta;
	mbh->algo = algo;

	sh_mbh_add_links(mbh);

	/* anchor initialization */
	if (algo->info.anchor_band)
		sh_mbh_fix_anchor_band(mbh, algo->info.anchor_band);

	/* set up the links */
	sta->mbh = mbh;
	mbh->next = algo->mbh;
	algo->mbh = mbh;
	algo->mbh_cnt++;

	SH_TRACE("mbh %p added for sta %p, ix=%x, " MACF " mbh_cnt %d\n",
			mbh, sta, sta->ix, ETHER_TO_MACF(sta->mlo_info->self_mld_addr),
			algo->mbh_cnt);
	return mbh;
}

static void
sh_del_mbh(struct sh_mbh *mbh)
{
	struct sh_algo *algo = &g_algo;
	struct sh_mbh *nlist;

	/* detach mbh from the list */
	nlist = mbh->next;
	mbh->next = NULL;
	while (algo->mbh) {
		struct sh_mbh *cur = algo->mbh;
		algo->mbh = cur->next;

		/* take the head of algo->mbh, insert into head of nlist */
		if (cur != mbh) {
			cur->next = nlist;
			nlist = cur;
		} else
			break;
	}

	/* now algo->mbh list only has the mbh to be deleted */
	algo->mbh = nlist;
	algo->mbh_cnt--;

	SH_TRACE("mbh %p del for sta %p, ap %p, ix=%x, mbh_cnt %d\n",
			mbh, mbh->sta, mbh->ap, mbh->ix, algo->mbh_cnt);
	sh_mbh_free(mbh);
}

int
sh_mbh_set_anchor_link(int mbh_ix, int link_id)
{
	struct sh_mbh *mbh = sh_algo_find_mbh_by_ix(mbh_ix);

	if (!mbh || !mbh->sta) {
		SH_ERROR("no bh for ix %d\n", mbh_ix);
		return BCME_NOTFOUND;
	}

	if ((mbh->sta->cfg_linkset & (1 << link_id)) == 0) {
		SH_ERROR("mlo %x link_id %d not in cfg_linkset\n", mbh_ix, link_id);
		return BCME_BADARG;
	}

	mbh->anchor_link = link_id;
	return BCME_OK;
}

/*
 * Ask mosleh to create a structure for sh_stats_chanim
 */
static void
sh_link_chanim_upd(struct sh_link *sl, struct sh_stat_chanim *chanim)
{
	sl->stats.txop = chanim->txop;
	sl->stats.obss = chanim->obss;
	sl->stats.tx = chanim->tx;
	sl->stats.inbss = chanim->inbss;
	sl->stats.nocat = chanim->nocat;
	sl->stats.nopkt = chanim->nopkt;
	sl->stats.badtx = chanim->badtx;
	/* TBD: add santity check, and other fields */

	SH_TRACE("mlo %x link%d wl%d %dG, txop %u, obss %u, tx%u, inbss %u, nocat %u"
			", nopkt %u, badtx %u\n",
			sl->mlo->ix, sl->link_id, sl->wlc_unit, sh_bandix2band(sl->band_ix),
			sl->stats.txop, sl->stats.obss, sl->stats.tx, sl->stats.inbss,
			sl->stats.nocat, sl->stats.nopkt, sl->stats.badtx);
}

static int
sh_mlo_chanim_upd(struct sh_mlo *mlo, struct sh_stats *stats)
{

	struct sh_link *sl;
	struct sh_stat_chanim *chanim;
	int i;

	for (i = 0; i < mlo->link_cnt; i++) {
		chanim = &stats->chanim[i];
		sl = &mlo->link[chanim->mlo_unit];
		ASSERT(sl->valid);

		sh_link_chanim_upd(sl, chanim);
	}

	sh_mlo_stamp_chanim_stats(mlo);
	return BCME_OK;
}

static int
sh_mlo_sta_upd(struct sh_mlo *mlo, struct sh_stats *stats)
{
	struct sh_link *sl;
	struct sh_stat_sta *sta;
	int i;
	bool delta_valid = TRUE;

	/* if the prev sta_stats is not stamped at the last cycle, then the deltas like
	 * tx_pkts will not be correct
	 */
	if (mlo->algo->cycle != (mlo->sta_stats_cycle + 1)) {
		SH_TRACE("mlo %x sta_stats delta invalid, pre cycle %u, cur cycle %u\n",
				mlo->ix, mlo->sta_stats_cycle, mlo->algo->cycle);
		delta_valid = FALSE;
	}

	for (i = 0; i < stats->cnt; i++) {
		uint8 mlo_unit;

		sta = &stats->sta[i];
		mlo_unit = sta->mlo_unit;
		SH_TRACE("sta stats entry %d, mlo_unit %u\n", i, sta->mlo_unit);

		sl = &mlo->link[mlo_unit];
		ASSERT(sl->valid || (i == 0));

		sl->stats.link_bw = sta->link_bw;
		sl->stats.srssi = sta->srssi;
		sl->stats.client_mode = sta->client_mode;

		sl->stats.last_tx_pkts = sl->stats.tx_pkts;
		sl->stats.last_rx_pkts = sl->stats.rx_pkts;
		sl->stats.last_tx_bytes = sl->stats.tx_bytes;
		sl->stats.last_rx_bytes = sl->stats.rx_bytes;

		sl->stats.tx_pkts = sta->tx_pkts;
		sl->stats.rx_pkts = sta->rx_pkts;
		sl->stats.tx_bytes = sta->tx_bytes;
		sl->stats.rx_bytes = sta->rx_bytes;

		sl->stats.tx_rate = sta->tx_rate;
		sl->stats.rx_rate = sta->rx_rate;

		(void)memcpy_s(sl->stats.rssi, sizeof(sl->stats.rssi),
			sta->rssi, sizeof(sta->rssi));
		(void)memcpy_s(sl->stats.nf, sizeof(sl->stats.nf),
			sta->nf, sizeof(sta->nf));

		/* TBD: refactor it to per MLO instead of per link */
		SH_TRACE("mlo %x sta_stats %u link %u: txp %u, rxp %u, txb %llu, rxb %llu\n",
				mlo->ix, i, mlo_unit, sl->stats.tx_pkts, sl->stats.rx_pkts,
				SH_UINT64_CAST(sl->stats.tx_bytes),
				SH_UINT64_CAST(sl->stats.rx_bytes));

		if (delta_valid)
			SH_TRACE("\t deltas txp %d, rxp %d, txb %lld, rxb %lld\n",
					sl->stats.tx_pkts - sl->stats.last_tx_pkts,
					sl->stats.rx_pkts - sl->stats.last_rx_pkts,
					sl->stats.tx_bytes - sl->stats.last_tx_bytes,
					sl->stats.rx_bytes - sl->stats.last_rx_bytes);
	}

	if (stats->cnt < 2) {
		SH_TRACE("stats cnt %u, not mlo, do not mark stats valid\n", stats->cnt);
		return BCME_OK;
	}

	/* the delta value of tx pkts/bytes are available only after the first stats */
	sh_mlo_stamp_sta_stats(mlo);

	SH_TRACE("mlo %x sta_stats with %s delta\n", mlo->ix, delta_valid ? "valid" : "invalid");
	return BCME_OK;
}

static bool
sh_mbh_sta_stats_is_valid(struct sh_mbh *mbh)
{
	struct sh_mlo *mlo = mbh->sta;

	ASSERT(mbh->sta);
	/* pkts and bytes delta only valid when the the diff is 1 cycle */
	if ((mlo->sta_stats_cycle - mlo->sta_stats_prev) > 1)
		return FALSE;

	return (sh_mlo_get_sta_stats_age(mlo) == 0);
}

static bool
sh_mbh_chanim_stats_is_valid(struct sh_mbh *mbh)
{
	ASSERT(mbh->ap);
	return sh_mlo_get_chanim_stats_age(mbh->ap) == 0;
}

static bool
sh_mbh_stats_is_valid(struct sh_mbh *mbh)
{
	/* mlo link stats involves two parts, sta's sta_info stats and ap's chanim_stats */
	return sh_mbh_sta_stats_is_valid(mbh) && sh_mbh_chanim_stats_is_valid(mbh);
}

static uint
sh_mbh_anchor_link_bw_room(struct sh_mbh *mbh)
{
	struct sh_mlo *mlo = mbh->sta;
	struct sh_link *sl;

	ASSERT(sh_mbh_stats_is_valid(mbh));
	sl = &mlo->link[mbh->anchor_link];

	/* only use TX phy_rate, rxr not trustable in mlo yet */
	return sl->stats.txop * sl->stats.tx_rate;
}

static uint
sh_mbh_link_bw(struct sh_mbh *mbh, uint8 link_id)
{
	struct sh_mlo *mlo = mbh->sta;
	struct sh_link *sl;

	ASSERT(sh_mbh_stats_is_valid(mbh));
	ASSERT(link_id != mbh->anchor_link);
	sl = &mlo->link[link_id];

	/* only use TX phy_rate, rxr not trustable in mlo yet */
	return (sl->stats.tx + sl->stats.inbss) * sl->stats.tx_rate;
}

static int
sh_mlo_stats_upd(struct sh_mlo *mlo, sh_stats_t *stats)
{
	int err = BCME_OK;

	switch (stats->type) {
		case SH_STAT_CHANIM:
			SH_TRACE("mlo %x got chanim stats\n", mlo->ix);
			err = sh_mlo_chanim_upd(mlo, stats);
			break;

		case SH_STAT_STA:
			SH_TRACE("mlo %x got sta stats\n", mlo->ix);
			err = sh_mlo_sta_upd(mlo, stats);
			break;

		default:
			SH_ERROR("mlo %x got unexpected stats %u\n", mlo->ix, stats->type);
			err = BCME_BADARG;
			break;
	};

	SH_TRACE("done\n");
	return err;
}

int
sh_stats_upd(sh_idx_t sh_idx, sh_stats_t *stats)
{
	struct sh_mlo *mlo;

	if (stats->cnt < 2) {
		SH_TRACE("mlo %x got stats cnt %u too less\n", sh_idx, stats->cnt);
		return BCME_ERROR;
	}

	mlo = sh_algo_find_mlo_by_ix(sh_idx);
	if (!mlo) {
		SH_ERROR("no mlo for ix %d\n", sh_idx);
		return BCME_NOTFOUND;
	}

	SH_TRACE("mlo %x stats type %u cnt %d\n", sh_idx, stats->type, stats->cnt);
	return sh_mlo_stats_upd(mlo, stats);
}

static bool
sh_algo_skip_reduction(struct sh_mbh *mbh)
{
	sh_algo_info_t *info = &mbh->algo->info;
	struct sh_link *sl = &mbh->ap->link[mbh->anchor_link];
	uint obss = sh_link_tot_obss(sl);
	uint inbss = sh_link_tot_inbss(sl);

	/* if anchor link obss is high, reducing linkset will not help */
	if (obss > inbss * info->obss_ratio)
		return TRUE;

	/* if anchor link does not have enough room, reducing linkset will not help */
	if (sl->stats.txop <= info->anchor_txop_lo) {
		return TRUE;
	}

	return FALSE;
}

static int
sh_algo_prep(struct sh_mbh *mbh)
{
	/* check stats, etc */
	SH_TRACE("mbh %x, anchor link %d linkset %x:%x\n",
			mbh->ix, mbh->anchor_link, mbh->cur_linkset[SH_DL],
			mbh->cur_linkset[SH_UL]);
	return g_algo.ls_algo->prep(mbh);
}

static uint8
sh_algo_expand_linkset(struct sh_mbh *mbh)
{
	ASSERT(mbh->can_linkset[SH_UL] > mbh->cur_linkset[SH_UL]);
	ASSERT(mbh->can_linkset[SH_DL] > mbh->cur_linkset[SH_DL]);
	mbh->cur_linkset[SH_UL]  = mbh->can_linkset[SH_UL];
	mbh->cur_linkset[SH_DL] = mbh->can_linkset[SH_DL];
	mbh->change_cycle = mbh->algo->cycle;
	return mbh->can_linkset[SH_DL];
}

static int
sh_algo_expand_score(struct sh_mbh *mbh)
{
	struct sh_algo *algo = &g_algo;
	uint8 cur_linkset = mbh->cur_linkset[SH_DL];
	uint8 can_linkset = cur_linkset;
	uint8 idle_linkset = mbh->cfg_linkset & (~cur_linkset);
	int tot_score = 0;

	/* do not expand if changed too soon */
	if (algo->cycle - mbh->change_cycle < algo->info.min_cycle)
		return 0;

	for (int i = 0; i < MAX_MLO_LINKS; i++) {
		int score;
		uint8 b = 1 << i;

		if ((b & idle_linkset) == 0)
			continue;

		score = algo->ls_algo->expand_score(mbh, i);
		if (score > 0)
			can_linkset |= b;

		tot_score += score;

	}

	mbh->can_linkset[SH_DL] = can_linkset;
	mbh->can_linkset[SH_UL] = can_linkset;
	SH_TRACE("mbh %x expand score %d\n", mbh->ix, tot_score);
	return tot_score;
}

static uint8
sh_algo_reduce_linkset(struct sh_mbh *mbh)
{
	ASSERT(mbh->can_linkset[SH_DL] < mbh->cur_linkset[SH_DL]);
	ASSERT(mbh->can_linkset[SH_UL] < mbh->cur_linkset[SH_UL]);
	mbh->cur_linkset[SH_DL] = mbh->can_linkset[SH_DL];
	mbh->cur_linkset[SH_UL] = mbh->can_linkset[SH_UL];
	mbh->change_cycle = mbh->algo->cycle;
	return mbh->can_linkset[SH_DL];		/* TBD: consider asymmetrical when iDLS added */
}

static int
sh_algo_reduce_score(struct sh_mbh *mbh)
{
	struct sh_algo *algo = &g_algo;
	int tot_score = 0;
	uint8 cur_linkset = mbh->cur_linkset[SH_DL];
	uint8 busy_linkset = cur_linkset;
	uint8 can_linkset = cur_linkset;
	uint bw_room = sh_mbh_anchor_link_bw_room(mbh);

	/* debounce, mitigate ping pong */
	if (algo->cycle - mbh->change_cycle < algo->info.min_cycle)
		return 0;

	/* never exclude the anchor link */
	busy_linkset &= ~(1 << mbh->anchor_link);

	for (int i = 0; i < MAX_MLO_LINKS; i++) {
		uint lk_bw;
		uint8 b = 1 << i;

		if ((b & busy_linkset) == 0)
			continue;

		/* if the cur link's bw cannot be absorbed by the anchor link, skip */
		lk_bw = sh_mbh_link_bw(mbh, i);
		if (lk_bw > bw_room * 1.5) {
			/* txop & phy_rate are not the only factors, better agg might allow
			 * higher tput, so assume it can do up to 50% more */
			continue;
		}

		SH_TRACE("mbh %x check link %d\n", mbh->ix, i);
		int score = algo->ls_algo->reduce_score(mbh, i);
		if (score > 0) {
			can_linkset &= ~b;
		}

		tot_score += score;

	}

	mbh->can_linkset[SH_UL] = mbh->can_linkset[SH_DL] = can_linkset;
	SH_TRACE("mbh %x reduce score %d\n", mbh->ix, tot_score);
	return tot_score;
}

int
sh_algo_init(void *arg, sh_tidmap_set_cb_t cb)
{
	struct sh_algo *algo = &g_algo;
	const static struct sh_ls_algo *ls_algo = &g_sh_ls_algo[0];
	char *nvram_str;
	uint8 def_anchor = 6;	/* 6G */

	ASSERT(!algo->cb);	/* avoid double init */
	bzero(&g_algo, sizeof(g_algo));

	algo->arg = arg;
	algo->cb = cb;
	algo->enabled = TRUE;

	/* read nvram into algo info */
	nvram_str = nvram_get("sh_algo_type");
	algo->info.type = nvram_str ? strtoul(nvram_str, NULL, 0) : 2;
	if (!algo->info.type) {
		SH_INFO("Smarthaul algo type 0, not enabled\n");
	} else for (; ls_algo->type; ls_algo++) {
		if (ls_algo->type == algo->info.type) {
			algo->ls_algo = ls_algo;
			break;
		}
	}

	if (!algo->ls_algo || (algo->info.type == 1)) {
		SH_ERROR("bad algo type %u\n", algo->info.type);
		algo->enabled = FALSE;
		/* continue, iDLS is supposed to be independent */
	}

	if (algo->info.type > 1)
		def_anchor = 0;		/* dynamic anchor band selection */

	nvram_str = nvram_get("sh_algo_txop_hi");
	algo->info.txop_hi = nvram_str ? strtoul(nvram_str, NULL, 0) : 25;

	nvram_str = nvram_get("sh_algo_txop_lo");
	algo->info.txop_lo = nvram_str ? strtoul(nvram_str, NULL, 0) : 15;

	nvram_str = nvram_get("anchor_txop_lo");
	algo->info.anchor_txop_lo = nvram_str ? strtoul(nvram_str, NULL, 0) : 7;

	algo->info.anchor_band = 0;
	algo->info.ignore_anchor = 1;

	nvram_str = nvram_get("sh_algo_ignore_anchor");
	algo->info.ignore_anchor = nvram_str ? strtoul(nvram_str, NULL, 0) : 1;
	if (!algo->info.ignore_anchor) {
		nvram_str = nvram_get("sh_algo_anchor_band");
		algo->info.anchor_band = nvram_str ? strtoul(nvram_str, NULL, 0) : def_anchor;
	}

	nvram_str = nvram_get("sh_algo_cycle_ms");
	algo->info.cycle_ms = nvram_str ? strtoul(nvram_str, NULL, 0) : 5000;

	nvram_str = nvram_get("sh_algo_obss_ratio");
	algo->info.obss_ratio = 0.75;
	if (nvram_str) {
		if (sscanf(nvram_str, "%f", &algo->info.obss_ratio)) {
			SH_ERROR("bad sh_algo_obss_ratio %s\n", nvram_str);
			/* continue */
		}
	}

	nvram_str = nvram_get("sh_algo_t2lmask");
	algo->info.t2lmask = nvram_str ? strtoul(nvram_str, NULL, 0) : 0xF8;

	/* TBD: add sanity check, 0 <= txop <= 100, anchor = 6/5/2/0 */

	SH_INFO("algo type %u, txop: hi %u lo %u, band %u (ign=%u), cycle_ms %d, "
			"obss_ratio %f, t2lmask %x\n",
			algo->info.type, algo->info.txop_hi, algo->info.txop_lo,
			algo->info.anchor_band, algo->info.ignore_anchor, algo->info.cycle_ms,
			algo->info.obss_ratio, algo->info.t2lmask);

#ifdef SH_IDLS
	algo->idls.state = IDLS_STATE_DEFAULT;

	nvram_str = nvram_get("idls_enabled");
	algo->idls.info.enabled = nvram_str ? strtoul(nvram_str, NULL, 0) : TRUE;

	nvram_str = nvram_get("idls_txop_hi");
	algo->idls.info.txop_hi = nvram_str ? strtoul(nvram_str, NULL, 0) : 35;

	nvram_str = nvram_get("idls_txop_lo");
	algo->idls.info.txop_lo = nvram_str ? strtoul(nvram_str, NULL, 0) : 25;

	nvram_str = nvram_get("idls_min_mcs");
	algo->idls.info.min_mcs = nvram_str ? strtoul(nvram_str, NULL, 0) : 5;

	nvram_str = nvram_get("idls_max_obss");
	algo->idls.info.max_obss = nvram_str ? strtoul(nvram_str, NULL, 0) : 20;

	nvram_str = nvram_get("idls_max_obss_ext");
	algo->idls.info.max_obss_ext = nvram_str ? strtoul(nvram_str, NULL, 0) : 40;

	nvram_str = nvram_get("idls_sgnf_perc");
	algo->idls.info.sgnf_perc = nvram_str ? strtoul(nvram_str, NULL, 0) : 30;

	/* tcp byte ratio is heavilly depending on TSO efficiency */
	nvram_str = nvram_get("idls_tcp_ratio_hi");
	algo->idls.info.tcp_ratio_hi = nvram_str ? strtoul(nvram_str, NULL, 0) : 1000;

	nvram_str = nvram_get("idls_tcp_ratio_lo");
	algo->idls.info.tcp_ratio_lo = nvram_str ? strtoul(nvram_str, NULL, 0) : 30;

	nvram_str = nvram_get("idls_aspect_ratio");
	algo->idls.info.aspect_ratio = nvram_str ? strtoul(nvram_str, NULL, 0) : 4;

	if (algo->idls.info.aspect_ratio < IDLS_MIN_ASPECT_RATIO)
		algo->idls.info.aspect_ratio = IDLS_MIN_ASPECT_RATIO;

	SH_INFO("idls enabled %d, min_mcs %u, txop %u/%u, max_obss %u/%u, sgnf_p %u, "
			"tcp_r %u/%u, asp_r %u\n",
			algo->idls.info.enabled, algo->idls.info.min_mcs,
			algo->idls.info.txop_hi, algo->idls.info.txop_lo,
			algo->idls.info.max_obss, algo->idls.info.max_obss_ext,
			algo->idls.info.sgnf_perc, algo->idls.info.tcp_ratio_hi,
			algo->idls.info.tcp_ratio_lo, algo->idls.info.aspect_ratio);

	algo->idls.active_min_link = 0xFF;
#endif /* SH_IDLS */
	return (algo->enabled || algo->idls.info.enabled) ? BCME_OK : BCME_ERROR;
}

void
sh_algo_deinit(void)
{
	struct sh_algo *algo = &g_algo;

	/* nothing to do if not inited */
	if (!algo->cb)
		return;
#ifdef SH_IDLS
	sh_idls_exit(&algo->idls);
#endif

	while (algo->mbh_cnt) {
		struct sh_mbh *mbh = algo->mbh;
		ASSERT(mbh);
		algo->mbh = mbh->next;
		mbh->next = NULL;
		--algo->mbh_cnt;

		sh_mbh_free(mbh);
	}

	while (algo->mlo_cnt) {
		struct sh_mlo *mlo = algo->mlo;
		ASSERT(mlo);
		algo->mlo = mlo->next;
		--algo->mlo_cnt;

		MFREE(mlo);
	}

	ASSERT(!algo->mlo);
	ASSERT(!algo->mbh);
	bzero(algo, sizeof(*algo));

	SH_TRACE("done\n");
}

sh_algo_info_t *
sh_algo_info_get(void)
{
	return &g_algo.info;
}

int
sh_algo_run(void)
{
	struct sh_algo *algo = &g_algo;
	struct sh_mbh *mbh;
	struct sh_mbh *best_mbh = NULL;
	int score, best_score = 0, err = BCME_OK;

	SH_TRACE("start a cycle\n");
#ifdef SH_IDLS
	err = sh_idls_run();
	if (sh_idls_is_active(&algo->idls)) {
		/* iDLS take it over, skip SH */
		SH_TRACE("skip smarthaul\n");
		err = BCME_OK;
		goto exit;
	}

	/* not claimed by idls, go through to smart haul */
#endif
	if (algo->info.type == 0) {
		SH_TRACE("ls algo type 0, skip\n");
		goto exit;
	}

	if (!algo->enabled) {
		SH_TRACE("smarthaul disabled, skip\n");
		goto exit;
	}

	/* check if there could be a linkset expansion */
	for (mbh = algo->mbh; mbh; mbh = mbh->next) {
		if (!sh_mbh_is_ready(mbh)) {
			SH_TRACE("mbh %x not ready, skip prep & exp\n", mbh->ix);
			continue;
		}

		if (!(mbh->sta->flags & SH_MLO_FLAG_AGENT)) {
			SH_TRACE("mbh %x not agent, skip\n", mbh->ix);
			continue;
		}

		err = sh_algo_prep(mbh);
		if (err) {
			SH_ERROR("mbh %x prep failed, err=%d\n", mbh->ix, err);
			goto exit;
		}

		if (!sh_mbh_stats_is_valid(mbh)) {
			SH_TRACE("mbh %x no updated stats, skip\n", mbh->ix);
			continue;
		}

		SH_TRACE("mbh %x check exp\n", mbh->ix);
		score = sh_algo_expand_score(mbh);
		SH_TRACE("mbh %x exp score %u\n", mbh->ix, score);

		if (score > best_score) {
			SH_TRACE("mbh %x expand score %d beats %d\n", mbh->ix, score, best_score);
			best_score = score;
			best_mbh = mbh;
		}
	}

	if (best_mbh) {
		mbh = best_mbh;
		sh_algo_expand_linkset(mbh);
		err = sh_mbh_set_tidmap(mbh);
		goto exit;
	}

	ASSERT(best_score == 0);
	/* check if there could be a linkset reduction */
	for (mbh = algo->mbh; mbh; mbh = mbh->next) {
		if (!sh_mbh_is_ready(mbh)) {
			SH_TRACE("mbh %x not ready, skip red\n", mbh->ix);
			continue;
		}

		if (!(mbh->sta->flags & SH_MLO_FLAG_AGENT)) {
			SH_TRACE("mbh %x not agent, skip\n", mbh->ix);
			continue;
		}

		if (!sh_mbh_stats_is_valid(mbh)) {
			SH_TRACE("mbh %x no updated stats, skip\n", mbh->ix);
			continue;
		}

#ifdef SH_IDLS
		struct sh_idls *idls = &algo->idls;
		uint mbh_load = (mbh->tx_bytes + mbh->rx_bytes) * 100 /
			(idls->tot_bidi_bytes + 1);

		/* skip if this BH traffic is light, select 10% for now */
		ASSERT(mbh_load <= 100);
		if (mbh_load < SH_MBH_MIN_LOAD) {
			SH_TRACE("mbh %x load only %u, skip\n", mbh->ix, mbh_load);
			continue;
		}
#else
#error "IDLS not enabled"
#endif

		score = sh_algo_skip_reduction(mbh) ? 0 : sh_algo_reduce_score(mbh);
		SH_TRACE("mbh %x red score %u\n", mbh->ix, score);

		if (score > best_score) {
			SH_TRACE("mbh %x reduce score %d beats %d\n", mbh->ix, score, best_score);
			best_score = score;
			best_mbh = mbh;
		}
	}

	if (best_mbh) {
		mbh = best_mbh;
		sh_algo_reduce_linkset(mbh);
		err = sh_mbh_set_tidmap(mbh);
		goto exit;
	}

exit:
	/* move the cycle counter */
	algo->cycle++;
	SH_TRACE("next cycle is %d\n\n", algo->cycle);
	return err;
}

static int
sh_ls_prep_1(struct sh_mbh *mbh)
{

	return BCME_OK;
}

static int
sh_ls_expand_score_1(struct sh_mbh *mbh, uint8 link_id)
{
	sh_algo_info_t *info = &mbh->algo->info;
	struct sh_link *sl = &mbh->ap->link[link_id];
	int score = 0;

	/* expand if a link is idle enough */
	if (sl->stats.txop > info->txop_hi)
		score = sl->stats.txop - info->txop_hi;

	SH_TRACE("mbh %x link %d, score %d\n", mbh->ix, link_id, score);
	return score;
}

static int
sh_ls_reduce_score_1(struct sh_mbh *mbh, uint8 link_id)
{
	sh_algo_info_t *info = &mbh->algo->info;
	struct sh_link *sl = &mbh->ap->link[link_id];
	uint obss = sh_link_tot_obss(sl);
	uint inbss = sh_link_tot_inbss(sl);
	int score = 0;

	/* if obss is low, removing this link from BH will not help */
	if (obss < inbss * info->obss_ratio)
		goto exit;

	if (sl->stats.txop < info->txop_lo)
		score = info->txop_lo - sl->stats.txop;

exit:
	SH_TRACE("mbh %x link %d, score %d\n", mbh->ix, link_id, score);
	return score;
}

static uint8
sh_ls_next_anchor_link(struct sh_mbh *mbh)
{
	uint i, best_score = 0;
	uint8 best_link = 0;

	ASSERT(mbh && mbh->ap && mbh->sta);

	/* if no stats update, keep the last anchor */
	if (!sh_mbh_stats_is_valid(mbh)) {
		SH_TRACE("mbh %x stats not updated, keep anchor\n", mbh->ix);
		return mbh->anchor_link;
	}

	/* get the link with the highest score, here just use total traffic */
	for (i = 0; i < MAX_MLO_LINKS; i++) {
		sh_link_t *sl = &mbh->sta->link[i];
		uint score;

		if (!sl->valid)
			continue;

		if ((sl->stats.tx_pkts < sl->stats.last_tx_pkts) ||
				(sl->stats.rx_pkts < sl->stats.last_rx_pkts)) {
			SH_TRACE("mbh %x link %d scb stats overflow, skip\n", mbh->ix, i);
			goto exit;
		}

		/* find the highest utilized link */
		score = sl->stats.tx_pkts - sl->stats.last_tx_pkts +
			sl->stats.rx_pkts - sl->stats.last_rx_pkts;
		SH_TRACE("mbh %x link %d score %d\n", mbh->ix, i, score);
		if (score > best_score) {
			best_score = score;
			best_link = i;
		}
	}

	SH_TRACE("mbh %x best_link=%d best_score=%d\n", mbh->ix, best_link, best_score);
	if (best_score && (best_link != mbh->anchor_link)) {
		SH_INFO("switch anchor_link from %d to %d\n", mbh->anchor_link, best_link);
		mbh->anchor_link = best_link;
	}

exit:
	return mbh->anchor_link;
}

static int
sh_ls_prep_2(struct sh_mbh *mbh)
{
	struct sh_algo *algo = &g_algo;

	/* if anchor_band is not fixed, find the best link to be the next anchor */
	if (algo->info.anchor_band) {
		SH_TRACE("nvram fixed anchor_band %d, skip dynamic selection\n",
				algo->info.anchor_band);
		return BCME_OK;
	}

	(void)sh_ls_next_anchor_link(mbh);
	return BCME_OK;
}

static int
sh_ls_expand_score_2(struct sh_mbh *mbh, uint8 link_id)
{
	return sh_ls_expand_score_1(mbh, link_id);
}

static int
sh_ls_reduce_score_2(struct sh_mbh *mbh, uint8 link_id)
{
	int score = sh_ls_reduce_score_1(mbh, link_id);

	if (score) {
		/* TBD: add more filters */

		/* if the rest of linkset cannot support the tx_pkts+rx_pkts
		 * of this link, set score to 0
		 */

		/* maybe check obss of the bsta stats? */
	}
	SH_TRACE("mbh %x link %d, score %d\n", mbh->ix, link_id, score);
	return score;
}

int
sh_iovar_set_tidmap(char *ifname, const struct ether_addr *peer, bool force, uint dir,
		int num, wl_mlo_t2l_map_t *t2l)
{
	char iobuff[WLC_IOCTL_MEDLEN];
	uint8 mybuf[64];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	char *iovar = "mlo";
	uint16 offset = 0;
	int ret = 0;
	wl_mlo_t2l_map_iov_t *tid_map;
	uint32 tid_map_size = 0;

	bzero(mybuf, sizeof(mybuf));

	tid_map_size = sizeof(*tid_map) + (num * sizeof(wl_mlo_t2l_map_t)) + sizeof(*peer);
	if ((tid_map = malloc(tid_map_size)) == NULL) {
		SH_ERROR("ERROR: Failed to alloc tid_to_link_map info\n");
		return BCME_ERROR;
	}
	bzero(tid_map, tid_map_size);

	tid_map->version = WL_MLO_TID_MAP_VER;
	tid_map->length = tid_map_size;
	if (force)
		WL_MLO_TID_MAP_FORCE_SET(tid_map, 1u);
	else
		WL_MLO_TID_MAP_NEG_SET(tid_map, 1u);
	WL_MLO_TID_MAP_DIR_SET(tid_map, dir);
	WL_MLO_TID_MAP_PEER_SET(tid_map, 1u);
	WL_MLO_TID_MAP_NUM_LINKS_SET(tid_map, num);

	offset = OFFSETOF(wl_mlo_t2l_map_iov_t, params);

	eacopy(peer, (uint8 *)tid_map + offset);
	offset += sizeof(wl_mlo_tid_map_peer_t);
	ASSERT(sizeof(wl_mlo_tid_map_peer_t) == sizeof(*peer));

	(void)memcpy_s((uint8*)tid_map + offset,
		sizeof(wl_mlo_t2l_map_t) * num,
		(uint8*)t2l, sizeof(wl_mlo_t2l_map_t) * num);
	offset += sizeof(wl_mlo_t2l_map_t) * num;

	ret = bcm_pack_xtlv_entry(&rem, &rem_len, WL_MLO_CMD_TID_MAP,
			tid_map_size, (uint8 *)tid_map, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		SH_ERROR("bcm_pack_xltv_entry() for tid_map failed, "
				"status=%d\n", ret);
		MFREE(tid_map);
		return BCME_ERROR;
	}

	/* copy mlo subcommand structure */
	ret = wl_iovar_setbuf(ifname, iovar, mybuf, sizeof(mybuf) - rem_len,
			iobuff, sizeof(iobuff));
	if (ret != BCME_OK) {
		SH_ERROR("iovar %s err %d\n", iovar, ret);
	}

	MFREE(tid_map);
	return ret;
}

static int
sh_get_mlo_scb_stats(char *ifname, struct ether_addr *mld, sh_stats_t *stats)
{
	int ret = BCME_OK, i;
	uint8 mybuf[64];
	char iobuff[WLC_IOCTL_MEDLEN];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	wl_scb_mlo_stats_t *pstats;

	ret = bcm_pack_xtlv_entry(&rem, &rem_len, WL_MLO_CMD_SCB_STATS, ETHER_ADDR_LEN,
			(uint8 *)mld, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		SH_ERROR("Failed to pack xtlv for %s, err %d\n", ifname, ret);
		return ret;
	}

	ret = wl_iovar_getbuf(ifname, "mlo", mybuf, sizeof(mybuf) - rem_len,
		iobuff, sizeof(iobuff));
	if (ret != BCME_OK) {
		SH_ERROR("Failed %s mlo scb_stats iovar, err %d\n", ifname, ret);
		return ret;
	}

	pstats = (wl_scb_mlo_stats_t *)iobuff;
	pstats->ver = dtoh16(pstats->ver);

	/* Report unrecognized version */
	if (pstats->ver > WL_SCB_MLO_STATS_VER) {
		SH_ERROR("unknown mlo scb stats info version %d\n", pstats->ver);
		return BCME_ERROR;
	}

	pstats->len = dtoh16(pstats->len);
	if (pstats->len < sizeof(*pstats)) {
		SH_ERROR("scb stats bad len %d\n", pstats->len);
		return BCME_ERROR;
	}

	SH_TRACE("ver %d, len %d, stats cnt %u\n", pstats->ver, pstats->len, stats->cnt);
	for (i = 0; i < MAX_MLO_LINKS; i++) {
		pstats->rx_pkts[i] = dtoh32(pstats->rx_pkts[i]);
		SH_TRACE("\trx_pkts[%d] %d\n", i, pstats->rx_pkts[i]);
	}

	for (i = 0; i < stats->cnt; i++) {
		uint8 mlo_unit = stats->sta[i].mlo_unit;

		SH_TRACE("sta[%d].mlo_unit %u\n", i, mlo_unit);
		ASSERT(mlo_unit < MAX_MLO_LINKS);
		stats->sta[i].rx_pkts = pstats->rx_pkts[mlo_unit];
		SH_TRACE("\t stats->sta[%d].rx_pkts %d, mlo_unit %d\n",
				i, pstats->rx_pkts[i], mlo_unit);
	}

	return BCME_OK;
}

static int
_sh_get_mlo_sta_stats(struct sh_mlo *mlo, struct ether_addr *mld, sh_stats_t *stats)
{
	struct sh_mlo *rootap = sh_algo_find_mlo_by_ix(SH_IDX_ROOTAP);
	struct sh_link *sl;
	uint8 wlc_unit;
	char ifname[IFNAMSIZ];
	char iobuff[WLC_IOCTL_MAXLEN];
	int i, ret;

	ASSERT(rootap && (mlo->flags & SH_MLO_FLAG_STA));
	ASSERT(rootap == mlo->ap);
	ASSERT(stats->cnt == 0);

	SH_TRACE("mlo %x link_cnt %u, cfg_linkset %x\n", mlo->ix, mlo->link_cnt, mlo->cfg_linkset);
	for (i = 0; i < MAX_MLO_LINKS; i++) {
		sta_info_t *sta;
		struct sh_stat_sta *sta_stat;

		sl = &mlo->link[i];
		if (!sl->valid && (i != 0)) {
			SH_TRACE("mlo %x link %u invalid\n", mlo->ix, i);
			continue;
		}

		/* the command is to be issued on the AP, so wlx should be its AP's view */
		wlc_unit = sh_mlo_get_parent_link_wlc_unit(mlo, i);

		/* assume name is either wlx or wlx.y, replace x with wlc_unit */
		ASSERT(mlo->ifname);
		strlcpy(ifname, mlo->ifname, sizeof(ifname));
		ifname[2] = '0' + wlc_unit;

		SH_TRACE("mlo %x %s (link%d) sta_info iovar mld " MACF "\n", mlo->ix, ifname,
				i, ETHER_TO_MACF(*mld));
		ret = wl_iovar_getbuf(ifname, "sta_info", (void *)mld, sizeof(*mld),
				iobuff, sizeof(iobuff));
		if (ret != BCME_OK) {
			SH_ERROR("mlo %x sta_info failed for wl %d, ret %d\n",
				mlo->ix, wlc_unit, ret);
			return BCME_ERROR;
		}

		sta = (sta_info_t *)iobuff;
		sta->ver = dtoh16(sta->ver);
		sta->len = dtoh16(sta->len);

		SH_TRACE("ver=%d, len=%d\n", sta->ver, sta->len);
		if (sta->ver != WL_STA_VER) {
			SH_ERROR(" ERROR: unsupported driver station info version %d,"
				" expecting %d\n", sta->ver, WL_STA_VER);
			return BCME_ERROR;
		}

		if (!(sta->link_bmp & NBITVAL(i))) {
			/* Current linkid isn't supported by sta */
			SH_TRACE(" Ignoring Link%d that isn't participating \n", i);
			continue;
		}

		if (sta->mlo_unit != sl->link_id) {
			SH_ERROR(" ERROR: mismatch mlo_unit %d vs link_id %d\n", sta->mlo_unit,
					sl->link_id);
			return BCME_ERROR;
		}

		sta_stat = &stats->sta[stats->cnt];
		sta_stat->mlo_unit = sta->mlo_unit;
		sta_stat->link_bw = sta->link_bw;
		sta_stat->srssi = sta->srssi;
		sta_stat->client_mode = sta->client_mode;

		sta_stat->tx_pkts = dtoh32(sta->tx_pkts_total);
		sta_stat->rx_pkts = dtoh32(sta->rx_ucast_pkts);
		sta_stat->tx_bytes = dtoh64(sta->tx_ucast_bytes);
		sta_stat->rx_bytes = dtoh64(sta->rx_ucast_bytes);
		sta_stat->tx_rate = dtoh32(sta->tx_rate);
		sta_stat->rx_rate = dtoh32(sta->rx_rate);

		for (int ant = 0; ant < WL_STA_ANT_MAX; ant++) {
			sta_stat->rssi[ant] = sta->rssi[ant];
			sta_stat->nf[ant] = sta->nf[ant];
		}

		SH_TRACE("mlo %x %s mld " MACF " tx %u, rx %u, txrate %u, rxrate %u\n",
				mlo->ix, ifname, ETHER_TO_MACF(*mld), sta_stat->tx_pkts,
				sta_stat->rx_pkts, sta_stat->tx_rate, sta_stat->rx_rate);

		SH_TRACE("\t tb %llu, rb %llu, mlo_unit %u, srssi %d, bw %u, "
				"clnt_mode %u, cnt %u\n",
				SH_UINT64_CAST(sta_stat->tx_bytes),
				SH_UINT64_CAST(sta_stat->rx_bytes),
				sta_stat->mlo_unit, sta_stat->srssi, sta_stat->link_bw,
				sta_stat->client_mode, stats->cnt);
		stats->cnt++;
	}

	SH_TRACE("mlo %x collected %u sta info stats\n", mlo->ix, stats->cnt);
	return BCME_OK;
}

int
sh_get_mlo_sta_stats(sh_idx_t idx, sh_stats_t *stats)
{
	struct sh_mlo *mlo = sh_algo_find_mlo_by_ix(idx);
	struct ether_addr *mld;
	char ifname[IFNAMSIZ];

	if (!mlo || !mlo->ifname) {
		SH_ERROR("idx %x invalid\n", idx);
		return BCME_NOTFOUND;
	}

	strlcpy(ifname, mlo->ifname, sizeof(ifname));
	mld = (struct ether_addr *)&mlo->mlo_info->self_mld_addr;

	stats->type = SH_STAT_STA;
	stats->cnt = 0;

	int err = _sh_get_mlo_sta_stats(mlo, mld, stats);
	if (BCME_OK != err)
		return err;

	return sh_get_mlo_scb_stats(ifname, mld, stats);
}

/* This is to set the upstream settings. TBD: support downstream per peer ... */
int
sh_recv_tidmap_from_root(qosmgmt_t *qosmgmt, char *data, size_t len)
{
	int num;
	char ifname[IFNAMSIZ];
	struct sh_tidmap2rpt *t2a;

	/* Decode the HLD message, verify and apply */
	if (len < sizeof(struct sh_tidmap2rpt)) {
		SH_ERROR("len %zu too short for tidmap2rpt\n", len);
		return BCME_ERROR;
	}

	t2a = (struct sh_tidmap2rpt *)data;

	/* wlc_unit comes from unauthenticated HLD payload; bound to local MLO radios */
	if ((t2a->version != 0) || ((unsigned int)t2a->wlc_unit >= MAX_MLO_LINKS)) {
		SH_ERROR("wlc_unit %d invalid\n", t2a->wlc_unit);
		return BCME_ERROR;
	}

	/* get number of valid t2ls */
	for (num = 0; num < MAX_MLO_LINKS; num++) {
		if (t2a->t2l[num].link_id == 0xFF)
			break;
	}

	/* send the iovar to the wlc_unit (map of agent mlo) */
	snprintf(ifname, sizeof(ifname), "wl%d", t2a->wlc_unit);
	return sh_iovar_set_tidmap(ifname, &t2a->bap_mld, 2, TRUE, num, t2a->t2l);
}

static int
_sh_mbh_linkset_get(const struct sh_mbh *mbh, char *buffer, int max_len)
{
	ASSERT(mbh && mbh->ap && mbh->sta);
	return snprintf(buffer, max_len, "MLD: " MACF " linkset %x:%x anchor link %d\n",
			ETHER_TO_MACF(mbh->sta->mlo_info->self_mld_addr),
			mbh->cur_linkset[SH_DL], mbh->cur_linkset[SH_UL], mbh->anchor_link);
}

int
sh_linkset_get(qosmgmt_t *qosmgmt, char *buffer, int max_len)
{
	int len = 0;

	if (IS_MESH_ROOT(qosmgmt->multiap_mode)) {
		struct sh_mbh *mbh = g_algo.mbh;
		while (mbh) {
			len += _sh_mbh_linkset_get(mbh, buffer + len, max_len - len);
			mbh = mbh->next;
		}

		if (len == 0)
			len = snprintf(buffer, max_len, "No active BH");
	} else {
		len = snprintf(buffer, max_len, "command not supported on repeater");
	}
	return len;
}

static void
_sh_mbh_reset_tidmap(struct sh_mbh *mbh)
{
	int err;

	if ((mbh->cur_linkset[SH_UL] == mbh->cfg_linkset) && (mbh->cur_linkset[SH_DL]
				== mbh->cfg_linkset))
		return;

	mbh->cur_linkset[SH_UL] = mbh->cfg_linkset;
	mbh->cur_linkset[SH_DL] = mbh->cfg_linkset;

	SH_INFO("mbh %x reset tidmap, linkset=%x:%x\n", mbh->ix,
			mbh->cfg_linkset, mbh->cfg_linkset);

	err = sh_mbh_set_tidmap(mbh);
	if (BCME_OK != err)
		SH_ERROR("mbh %x reset tidmap failed, err %d\n", mbh->ix, err);
}

static int
sh_reset_tidmap_by_idx(sh_idx_t sh_idx)
{
	struct sh_algo *algo = &g_algo;
	struct sh_mbh *mbh = algo->mbh;

	while (mbh) {
		if (mbh->ix == sh_idx)
			_sh_mbh_reset_tidmap(mbh);
		mbh = mbh->next;
	}
	return BCME_OK;
}

int
sh_reset_tidmap(void)
{
	struct sh_algo *algo = &g_algo;
	struct sh_mbh *mbh = algo->mbh;

	while (mbh) {
		_sh_mbh_reset_tidmap(mbh);
		mbh = mbh->next;
	}
	return BCME_OK;
}

static int
sh_mbh_upd_minmax_links(struct sh_mbh *mbh)
{
	uint16 bw;
	uint16 min_bw = 0xFFFF, max_bw = 0, tot_bw = 0;
	uint8 min_lk = 0xFF, max_lk = 0xFF;

	/* invalidate the initial values */
	mbh->aspect_ratio = 0;
	mbh->min_link = mbh->max_link = 0xFF;

	if (mbh->link_cnt < 2) {
		SH_TRACE("mlo %x link_cnt %u, not MLO\n", mbh->ix, mbh->link_cnt);
		return BCME_ERROR;
	}

	for (int i = 0; i < MAX_MLO_LINKS; i++) {
		struct sh_link *sl = &mbh->sta->link[i];

		if (!sl->valid)
			continue;

		bw = sh_algo_chspec_to_bw(sl->chspec);
		tot_bw += bw;

		if (bw < min_bw) {
			min_bw = bw;
			min_lk = i;
		}

		if (bw > max_bw) {
			max_bw = bw;
			max_lk = i;
		}
	}

	mbh->min_link = min_lk;
	mbh->max_link = max_lk;
	mbh->aspect_ratio = (tot_bw - min_bw) / min_bw;

	SH_TRACE("mbh %x min_link %u, max_link %u, min_bw %u, max_bw %u, tot_bw %u, aspect_r %u\n",
			mbh->ix, min_lk, max_lk, min_bw, max_bw, tot_bw, mbh->aspect_ratio);

	return BCME_OK;
}

#ifdef SH_IDLS
static bool
sh_idls_is_busy(struct sh_idls *idls)
{
	struct sh_mlo *root_ap;
	uint8 max_txop = 0, min_txop = 0xFF;
	uint link_cnt = 0;

	ASSERT(idls->max_linkset);

	/* check root AP's chanim_stats */
	root_ap = sh_algo_find_mlo_by_ix(SH_IDX_ROOTAP);
	ASSERT(root_ap);
	if (!root_ap) {
		return FALSE;
	}

	if (sh_mlo_get_chanim_stats_age(root_ap)) {
		SH_INFO("rootap chanim_stats is not up to date, age %u\n",
				sh_mlo_get_chanim_stats_age(root_ap));
		idls->fcode = IDLS_FCODE_5_RAP_STATS_AGE;
		return FALSE;
	}

	/* if any of the link/band is not congested */
	for (int i = 0; i < MAX_MLO_LINKS; i++) {
		struct sh_link *sl = &root_ap->link[i];
		uint obss, max_obss;
		bool is_2g;

		if ((idls->max_linkset & (1 << i)) == 0)
			continue;

		ASSERT(sl->valid);
		is_2g = (CHSPEC_BANDTYPE(sl->chspec) == WLC_BAND_2G);

		/* if already in iDLS, ignore the min link */
		if ((idls->state == IDLS_STATE_IDLS) && (i == idls->active_min_link)) {
			SH_TRACE("chanim skip active min_link %u\n", idls->active_min_link);
			continue;
		}

		link_cnt++;
		if (sl->stats.txop > max_txop)
			max_txop = sl->stats.txop;

		if (sl->stats.txop < min_txop)
			min_txop = sl->stats.txop;

		obss = sh_link_tot_obss(sl);
		max_obss = is_2g ? idls->info.max_obss_ext : idls->info.max_obss;
		if (obss > max_obss) {
			SH_TRACE("link %d obss %u too large, max %u\n", i, obss, max_obss);
			idls->fcode = (i == idls->min_link) ? IDLS_FCODE_6_MAX_OBSS_EXT :
				IDLS_FCODE_7_MAX_OBSS;
			return FALSE;
		}
	}

	SH_TRACE("txop max %u, min %u vs (%u:%u)\n", max_txop, min_txop,
			idls->info.txop_hi, idls->info.txop_lo);

	/* not busy if one of the mlo links is viewed as not busy */
	if (max_txop > idls->info.txop_hi) {
		SH_TRACE("link_cnt %u, max_txop %u too high\n", link_cnt, max_txop);
		idls->fcode = IDLS_FCODE_8_TXOP_HI;
		return FALSE;
	}

	/* not busy if the busiest link is not busy enough */
	if ((link_cnt > 1) && (min_txop > idls->info.txop_lo)) {
		SH_TRACE("link_cnt %u, min_txop %u too high\n", link_cnt, min_txop);
		idls->fcode = IDLS_FCODE_9_TXOP_LO;
		return FALSE;
	}

	SH_TRACE("rootap is busy on all (%u) bands of linkset %x\n", link_cnt, idls->max_linkset);
	return TRUE;
}

static bool
sh_idls_ratio_within_envelope(float ratio, float target_ratio_hi, float target_ratio_lo)
{
	SH_TRACE("ratio %f, target envelope is [%f, %f]\n", ratio, target_ratio_hi,
			target_ratio_lo);
	return (ratio <= target_ratio_hi) && (ratio >= target_ratio_lo);
}

static void
sh_idls_mlo_aggr_stats(struct sh_idls *idls, struct sh_mlo *mlo, struct sh_idls_mlo_stats *stats)
{
	bzero(stats, sizeof(*stats));

	for (int i = 0; i < MAX_MLO_LINKS; i++) {
		struct sh_link *sl = &mlo->link[i];
		if (!sl->valid && (i != 0))
			continue;

		/* skip if the new stats is less than the last, this indicates the stats cannot
		 * fully represent the full trasffic state of the current cycle.
		 * one of the possible reasons is stats got reset. The change could happen
		 * anytime within the cycle.
		 */
		if (sl->stats.tx_bytes - sl->stats.last_tx_bytes < 0)
			continue;

		if (sl->stats.rx_bytes - sl->stats.last_rx_bytes < 0)
			continue;

		stats->tx_bytes += sl->stats.tx_bytes - sl->stats.last_tx_bytes;
		stats->rx_bytes += sl->stats.rx_bytes - sl->stats.last_rx_bytes;
	}

	SH_TRACE("mlo %x bytes (%llu : %llu)\n", mlo->ix, SH_UINT64_CAST(stats->tx_bytes),
			SH_UINT64_CAST(stats->rx_bytes));
}

static bool
sh_idls_mlo_stats_is_tcp(struct sh_idls *idls, struct sh_idls_mlo_stats *stats)
{
	float bytes_ratio;

	SH_TRACE("idls_mlo_stats: tx_bytes %llu rx_bytes %llu\n", SH_UINT64_CAST(stats->tx_bytes),
			SH_UINT64_CAST(stats->rx_bytes));

	/* initialize */
	stats->is_tcp = FALSE;
	stats->dir = SH_NDIR;

	bytes_ratio = sh_norm_ratio(stats->tx_bytes, stats->rx_bytes);
	stats->dir = stats->tx_bytes > stats->rx_bytes ? SH_DL : SH_UL;
	if (stats->dir == SH_UL) {
		stats->tcp_data_bytes = stats->rx_bytes;
		stats->tcp_ack_bytes = stats->tx_bytes;
	} else {
		stats->tcp_data_bytes = stats->tx_bytes;
		stats->tcp_ack_bytes = stats->rx_bytes;
	}
	stats->bytes_ratio = bytes_ratio;

	SH_TRACE("mlo_stats: dir %u, tcp_data_bytes %llu, bytes_ratio %f\n",
			stats->dir, SH_UINT64_CAST(stats->tcp_data_bytes), bytes_ratio);

	if (!sh_idls_ratio_within_envelope(bytes_ratio, idls->info.tcp_ratio_hi,
			idls->info.tcp_ratio_lo)) {
		SH_TRACE("bytes_ratio %f not in envelope\n", bytes_ratio);
		return FALSE;
	}

	SH_TRACE("is tcp\n");
	stats->is_tcp = TRUE;
	return TRUE;
}

static bool
sh_idls_is_tcp(struct sh_idls *idls)
{
	float ratio;

	/* TBD: add non-mlo traffic tot_bidi_bytes to tot_mlo_bytes */

	/* there must be at least one mlo with tcp like traffic */
	if (idls->max_tcp_ix == SH_IDX_INVALID) {
		SH_TRACE("idls max_tcp_ix %x, max_bidi_ix %x, tot_b %llu, tcp_b %llu\n",
				idls->max_tcp_ix, idls->max_bidi_ix,
				SH_UINT64_CAST(idls->tot_bidi_bytes),
				SH_UINT64_CAST(idls->max_tcp_bytes));

		idls->fcode = IDLS_FCODE_1_NO_TCP;
		return FALSE;
	}

	/* the heavies tcp traffic must be significant enough */
	if (idls->max_tcp_bytes * 100 < idls->tot_bidi_bytes * idls->info.sgnf_perc) {
		SH_TRACE("max tcp %llu vs tot %llu not sgnf enough\n",
				SH_UINT64_CAST(idls->max_tcp_bytes),
				SH_UINT64_CAST(idls->tot_bidi_bytes));
		idls->fcode = IDLS_FCODE_2_TCP_NSGNF;
		return FALSE;
	}

	/* the overall traffic (now only mlo traffic) should look like tcp, and same dir */
	if (idls->max_tcp_dir != idls->tot_dir) {
		SH_TRACE("tot traffic dir mismatch, %u vs %u\n", idls->tot_dir,
				idls->max_tcp_dir);
		idls->fcode = IDLS_FCODE_3_MISMATCH_DIR;
		return FALSE;
	}

	ratio = sh_norm_ratio(idls->tot_tx_bytes, idls->tot_rx_bytes);
	if (!sh_idls_ratio_within_envelope(ratio, idls->info.tcp_ratio_hi,
			idls->info.tcp_ratio_lo)) {
		SH_TRACE("tot traffic tx/rx ratio %f not within envelope\n", ratio);
		idls->fcode = IDLS_FCODE_4_TCP_RATIO;
		return FALSE;
	}

	/* TBD: add more filters */

	return TRUE;
}

static bool
sh_idls_sh_over(struct sh_idls *idls)
{
	struct sh_algo *algo = &g_algo;
	struct sh_mlo *mlo;
	struct sh_mbh *mbh;

	for (mlo = algo->mlo; mlo; mlo = mlo->next) {
		if ((mlo->flags & SH_MLO_FLAG_AGENT) == 0)
			continue;

		mbh = mlo->mbh;
		if ((mbh->cur_linkset[SH_UL] != mbh->cfg_linkset) ||
				(mbh->cur_linkset[SH_DL] != mbh->cfg_linkset))
			return FALSE;
	}

	SH_TRACE("idls smarthaul is over\n");
	return TRUE;
}

static void
sh_idls_mlo_clear(struct sh_idls *idls, struct sh_mlo *mlo)
{
	if (!(mlo->flags & SH_MLO_FLAG_IDLS))
		return;

	SH_TRACE("mlo %x idls clear, ls=%x\n", mlo->ix, mlo->cfg_linkset);
	mlo->flags &= ~SH_MLO_FLAG_IDLS;

	/* save linkset into the link structure (mbh) */
	ASSERT(mlo->mbh);
	_sh_mbh_reset_tidmap(mlo->mbh);
}

static bool
sh_idls_mlo_set(struct sh_idls *idls, struct sh_mlo *mlo)
{
	struct sh_mbh *mbh = mlo->mbh;
	uint8 max_lk, min_lk;
	uint8 tcp_data_linkset, tcp_ack_linkset, shared_linkset;
	uint8 prev_dl_linkset, prev_ul_linkset;

	SH_TRACE("mlo %x flags %x set idls linkset\n", mlo->ix, mlo->flags);
	SH_TRACE("mbh %x cfg_lkst %x, cur_lkst %x:%x, chg_cycle %u\n", mbh->ix,
			mbh->cfg_linkset, mbh->cur_linkset[SH_DL], mbh->cur_linkset[SH_UL],
			mbh->change_cycle);

	ASSERT(mbh);
	max_lk = mbh->max_link;
	min_lk = mbh->min_link;

	/* with filters like aspect ratio, no way max_lk and min_lk can be the same */
	ASSERT(max_lk != min_lk);
	ASSERT(min_lk == idls->min_link);

	tcp_data_linkset = (1 << max_lk);
	tcp_ack_linkset = (1 << min_lk);

	/* find the common subset of linkset shared by both UL and DL */
	shared_linkset = mbh->cfg_linkset & idls->max_linkset;
	shared_linkset &= ~(tcp_data_linkset | tcp_ack_linkset);

	/* add shared subset to the UL and DL linkset */
	tcp_data_linkset |= shared_linkset;
	tcp_ack_linkset |= shared_linkset;

	/* store current linkset */
	prev_dl_linkset = mbh->cur_linkset[SH_DL];
	prev_ul_linkset = mbh->cur_linkset[SH_UL];

	/* save linkset into the link structure (mbh) */
	if (idls->max_tcp_dir == SH_DL) {
		if ((mbh->cur_linkset[SH_DL] == tcp_data_linkset) &&
				(mbh->cur_linkset[SH_UL] == tcp_ack_linkset)) {
			SH_TRACE("mlo %x ilinkset not changed\n", mlo->ix);
			if (!(mlo->flags & SH_MLO_FLAG_IDLS)) {
				SH_ERROR("mlo %x IDLS flag not set but linkset matches!"
					" Forcing set...\n", mlo->ix);
				if (BCME_OK == sh_mbh_set_tidmap(mbh)) {
					mlo->flags |= SH_MLO_FLAG_IDLS;
				} else {
					return FALSE;
				}
			}
			return TRUE;
		}

		SH_TRACE("mlo %x linkset changed from %u:%u to %u:%u\n", mlo->ix,
				mbh->cur_linkset[SH_DL], mbh->cur_linkset[SH_UL],
				tcp_data_linkset, tcp_ack_linkset);
		mbh->cur_linkset[SH_DL] = tcp_data_linkset;
		mbh->cur_linkset[SH_UL] = tcp_ack_linkset;
	} else {
		if ((mbh->cur_linkset[SH_UL] == tcp_data_linkset) &&
				(mbh->cur_linkset[SH_DL] == tcp_ack_linkset)) {
			SH_TRACE("mlo %x linkset not changed\n", mlo->ix);
			if (!(mlo->flags & SH_MLO_FLAG_IDLS)) {
				SH_ERROR("mlo %x IDLS flag not set but linkset matches!"
					" Forcing set...\n", mlo->ix);
				if (BCME_OK == sh_mbh_set_tidmap(mbh)) {
					mlo->flags |= SH_MLO_FLAG_IDLS;
				} else {
					return FALSE;
				}
			}
			return TRUE;
		}

		SH_TRACE("mlo %x linkset changed from %u:%u to %u:%u\n", mlo->ix,
				mbh->cur_linkset[SH_DL], mbh->cur_linkset[SH_UL],
				tcp_ack_linkset, tcp_data_linkset);
		mbh->cur_linkset[SH_UL] = tcp_data_linkset;
		mbh->cur_linkset[SH_DL] = tcp_ack_linkset;
	}

	if (BCME_OK == sh_mbh_set_tidmap(mbh)) {
		mlo->flags |= SH_MLO_FLAG_IDLS;
		SH_TRACE("mlo %x set idls linkset %x:%x successfully\n",
				mlo->ix, tcp_data_linkset, tcp_ack_linkset);
		return TRUE;
	}

	/* restore previous linkset state on failure */
	mbh->cur_linkset[SH_DL] = prev_dl_linkset;
	mbh->cur_linkset[SH_UL] = prev_ul_linkset;
	return FALSE;
}

static void
sh_idls_mbh_clear_if_set(struct sh_idls *idls, struct sh_mbh *mbh)
{
	if (mbh->sta->flags & SH_MLO_FLAG_IDLS) {
		SH_TRACE("mbh %x clear idls\n", mbh->ix);
		sh_idls_mlo_clear(idls, mbh->sta);
	}
}

static void
sh_idls_exit(struct sh_idls *idls)
{
	struct sh_algo *algo = &g_algo;
	struct sh_mbh *mbh = algo->mbh;

	SH_TRACE("idls exit\n");
	for (; mbh; mbh = mbh->next)
		sh_idls_mbh_clear_if_set(idls, mbh);

	idls->active_min_link = 0xFF;
}

static bool
sh_idls_exec(struct sh_idls *idls)
{
	struct sh_algo *algo = &g_algo;
	struct sh_mbh *mbh;
	struct sh_mlo *mlo;
	bool idls_active = FALSE;

	for (mbh = algo->mbh; mbh; mbh = mbh->next) {
		if (!mbh->is_tcp) {
			SH_TRACE("mbh %x not tcp, skip\n", mbh->ix);
			sh_idls_mbh_clear_if_set(idls, mbh);
			continue;
		}

		if (mbh->tcp_dir != idls->max_tcp_dir) {
			SH_TRACE("mbh %x tcp dir mismatch (%u vs %u), skip\n", mbh->ix,
					mbh->tcp_dir, idls->max_tcp_dir);
			sh_idls_mbh_clear_if_set(idls, mbh);
			continue;
		}

		if (mbh->tcp_data_bytes * 100 < idls->tot_bidi_bytes * idls->info.sgnf_perc) {
			SH_TRACE("mbh %x tcp not sgnf enough, %llu vs %llu, perc %llu, skip\n",
					mbh->ix, SH_UINT64_CAST(mbh->tcp_data_bytes),
					SH_UINT64_CAST(idls->tot_bidi_bytes),
					(mbh->tcp_data_bytes * 100) /
					(idls->tot_bidi_bytes * idls->info.sgnf_perc));
			sh_idls_mbh_clear_if_set(idls, mbh);
			continue;
		}

		if ((mbh->cfg_linkset & (1 << idls->min_link)) == 0) {
			SH_TRACE("mbh %x linkset %x does not have the same min_link %u, skip\n",
					mbh->ix, mbh->cfg_linkset, idls->min_link);
			sh_idls_mbh_clear_if_set(idls, mbh);
			continue;
		}

		/* TBD: first version only consider static BW, add MCS, etc later */
		if (mbh->aspect_ratio < idls->info.aspect_ratio) {
			SH_TRACE("mbh %x aspect ratio too low %u vs %u\n", mbh->ix,
					mbh->aspect_ratio, idls->info.aspect_ratio);
			sh_idls_mbh_clear_if_set(idls, mbh);
			continue;
		}

		/* TBD: add more filters */

		/* set mlo to IDLS active */
		mlo = mbh->sta;
		if (!sh_idls_mlo_set(idls, mlo)) {
			SH_TRACE("mlo %x failed to set tidmap\n", mlo->ix);
			continue;
		}

		SH_TRACE("mlo %x idls set to active, linkset %x:%x\n", mlo->ix,
				mbh->cur_linkset[SH_DL], mbh->cur_linkset[SH_UL]);
		idls_active = TRUE;

	}

	SH_TRACE("idls_active is %u\n", idls_active);

	if (idls_active) {
		idls->active_min_link = idls->min_link;
		idls->fcode = IDLS_FCODE_0_ACTIVE;
	} else {
		SH_TRACE("no link is turned idls active\n");
		idls->active_min_link = 0xFF;
		idls->fcode = IDLS_FCODE_10_NO_ACTIVE_LK;
	}
	return idls_active;
}

static void
sh_mbh_upd_traffic_state(struct sh_mbh *mbh)
{
	struct sh_algo *algo = &g_algo;
	struct sh_idls *idls = &algo->idls;
	struct sh_idls_mlo_stats mlo_stats;

	/* clear cycle states first */
	mbh->is_tcp = FALSE;
	mbh->tcp_dir = SH_NDIR;
	mbh->tx_bytes = 0;
	mbh->rx_bytes = 0;
	mbh->tcp_data_bytes = 0;

	if (!sh_mbh_is_ready(mbh))
		return;

	if (!sh_mbh_sta_stats_is_valid(mbh))
		return;

	if (mbh->ap->ix != SH_IDX_ROOTAP)
		return;

	sh_idls_mlo_aggr_stats(idls, mbh->sta, &mlo_stats);

	mbh->tx_bytes = mlo_stats.tx_bytes;
	mbh->rx_bytes = mlo_stats.rx_bytes;

	if (sh_idls_mlo_stats_is_tcp(idls, &mlo_stats)) {
		mbh->is_tcp = TRUE;
		mbh->tcp_dir = mlo_stats.dir;
		mbh->tcp_data_bytes = mlo_stats.tcp_data_bytes;
	}

	SH_TRACE("mbh %x %s tcp, dir %u tcp_b %llu, tx_b %llu, rx_b %llu\n",
			mbh->ix, mbh->is_tcp ? "is" : "not", mbh->tcp_dir,
			SH_UINT64_CAST(mbh->tcp_data_bytes), SH_UINT64_CAST(mbh->tx_bytes),
			SH_UINT64_CAST(mbh->rx_bytes));
}

static void
sh_idls_upd_traffic_states(struct sh_idls *idls)
{
	struct sh_algo *algo = &g_algo;
	struct sh_mbh *mbh = algo->mbh;
	uint64 max_bidi_bytes = 0, max_tcp_bytes = 0, bidi_bytes;
	sh_idx_t max_bidi_ix = SH_IDX_INVALID, max_tcp_ix = SH_IDX_INVALID;
	uint8 max_linkset = 0, min_link = 0xFF;
	sh_dir_t max_tcp_dir = SH_NDIR;

	idls->tot_bidi_bytes = idls->tot_tx_bytes = idls->tot_rx_bytes = 0;
	for (; mbh; mbh = mbh->next) {
		sh_mbh_upd_traffic_state(mbh);

		idls->tot_tx_bytes += mbh->tx_bytes;
		idls->tot_rx_bytes += mbh->rx_bytes;

		bidi_bytes = mbh->tx_bytes + mbh->rx_bytes;
		idls->tot_bidi_bytes += bidi_bytes;

		if (bidi_bytes > max_bidi_bytes) {
			max_bidi_bytes = bidi_bytes;
			max_bidi_ix = mbh->ix;
		}

		/* if min aspect ratio is not met, do not count as the max idls tcp candidate */
		if (mbh->aspect_ratio < idls->info.aspect_ratio) {
			SH_TRACE("mbh %x aspec_ratio %u too low, skip\n", mbh->ix,
					mbh->aspect_ratio);
			continue;
		}

		if (mbh->tcp_data_bytes > max_tcp_bytes) {
			max_tcp_bytes = mbh->tcp_data_bytes;
			max_tcp_dir = mbh->tcp_dir;
			max_tcp_ix = mbh->ix;
			max_linkset = mbh->cfg_linkset;
			min_link = mbh->min_link;
		}
	}

	idls->max_bidi_ix = max_bidi_ix;
	idls->max_tcp_ix = max_tcp_ix;
	idls->max_tcp_bytes =  max_tcp_bytes;
	idls->max_tcp_dir = max_tcp_dir;
	idls->max_linkset = max_linkset;
	idls->min_link = min_link;
	idls->tot_dir = idls->tot_tx_bytes > idls->tot_rx_bytes ? SH_DL : SH_UL;

	SH_TRACE("tot byes %llu (tx %llu, rx %llu) max bidi (ix %x bytes %llu), max tcp ("
			"ix %x, bytes %llu, dir %u, linkset %x), min_link %u\n",
			SH_UINT64_CAST(idls->tot_bidi_bytes), SH_UINT64_CAST(idls->tot_tx_bytes),
			SH_UINT64_CAST(idls->tot_rx_bytes), idls->max_bidi_ix,
			SH_UINT64_CAST(max_bidi_bytes), idls->max_tcp_ix,
			SH_UINT64_CAST(idls->max_tcp_bytes), idls->max_tcp_dir,
			idls->max_linkset, idls->min_link);
}

static int
sh_idls_run(void)
{
	struct sh_algo *algo = &g_algo;
	struct sh_idls *idls = &algo->idls;
	bool is_busy = FALSE, is_tcp = FALSE;

	sh_idls_upd_traffic_states(idls);
	if (!idls->info.enabled)
		return BCME_OK;

	idls->fcode = IDLS_FCODE_0_ACTIVE;
	is_tcp = sh_idls_is_tcp(idls);

	/* it is tcp, is it stress enough that idls needs to kick in? */
	if (is_tcp)
		is_busy = sh_idls_is_busy(idls);

	SH_TRACE("cur state %u, %s busy, %s tcp, dir %u\n",
			idls->state, is_busy ? "is" : "not", is_tcp ? "is" : "not",
			idls->max_tcp_dir);
	switch (idls->state) {
	case IDLS_STATE_IDLS:
		if (!is_busy || !is_tcp) {
			sh_idls_exit(idls);
			idls->state = IDLS_STATE_DEFAULT;
			break;
		}

		sh_idls_exec(idls);
		break;

	case IDLS_STATE_SH:
		/* no backhaul linkset reduced by smarthaul? */
		if (!sh_idls_sh_over(idls))
			break;

		/* get out SH state, change to default state */
		idls->state = IDLS_STATE_DEFAULT;

		/* fall through */

	case IDLS_STATE_DEFAULT:
		if (is_busy && is_tcp) {
			if (sh_idls_exec(idls))
				idls->state = IDLS_STATE_IDLS;
		}
		break;
	};

	SH_TRACE("idls new state %u\n", idls->state);
	idls->fcode_hist[idls->fcode]++;
	return (idls->state == IDLS_STATE_IDLS) ? BCME_BUSY : BCME_OK;
}
#endif /* SH_IDLS */
