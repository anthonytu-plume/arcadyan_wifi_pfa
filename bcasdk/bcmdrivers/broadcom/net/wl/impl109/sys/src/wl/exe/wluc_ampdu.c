/*
 * wl ampdu command module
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
 * $Id: wluc_ampdu.c 862778 2025-10-21 07:24:51Z $
 */

#include <wlioctl.h>

#if	defined(DONGLEBUILD)
#include <typedefs.h>
#include <osl.h>
#endif

#include <bcmutils.h>
#include <bcmendian.h>
#include "wlu_common.h"
#include "wlu.h"

static cmd_func_t wl_ampdu_tid;
static cmd_func_t wl_ampdu_aggr;
static cmd_func_t wl_ampdu_retry_limit_tid;
static cmd_func_t wl_ampdu_rr_retry_limit_tid;
cmd_func_t wl_ampdu_send_addba;
static cmd_func_t wl_ampdu_send_delba;
#ifdef WL_EAP_STATS
static cmd_func_t wl_ampdu_counters;
#endif /* WL_EAP_STATS */
static cmd_func_t wl_ampdu_rxba_addr;
static cmd_func_t wl_ampdu_ba_wsize;

static cmd_t wl_ampdu_cmds[] = {
	{ "ampdu_tid", wl_ampdu_tid, WLC_GET_VAR, WLC_SET_VAR,
	"enable/disable per-tid ampdu; usage: wl ampdu_tid <tid> [0/1]" },
	{ "ampdu_txaggr", wl_ampdu_aggr, WLC_GET_VAR, WLC_SET_VAR,
	"enable/disable tx aggregation per tid or all tid for specific interface;\n"
	"\tget current status: wl ampdu_txaggr\n"
	"\tenable/disable all category(tid): wl ampdu_txaggr <0/1>\n"
	"\tenable/disable per category(tid): wl ampdu_txaggr [<tid> <0/1>]"},
	{ "ampdu_rxaggr", wl_ampdu_aggr, WLC_GET_VAR, WLC_SET_VAR,
	"enable/disable rx aggregation per tid or all tid for specific interface;\n"
	"\tget current status: wl ampdu_rxaggr\n"
	"\tenable/disable all category(tid): wl ampdu_rxaggr <0/1>\n"
	"\tenable/disable per category(tid): wl ampdu_rxaggr [<tid> <0/1>]"},
	{ "ampdu_retry_limit_tid", wl_ampdu_retry_limit_tid, WLC_GET_VAR, WLC_SET_VAR,
	"Set per-tid ampdu retry limit; usage: wl ampdu_retry_limit_tid <tid> [0~31]" },
	{ "ampdu_rr_retry_limit_tid", wl_ampdu_rr_retry_limit_tid, WLC_GET_VAR, WLC_SET_VAR,
	"Set per-tid ampdu regular rate retry limit; usage: "
	"wl ampdu_rr_retry_limit_tid <tid> [0~31]" },
	{ "ampdu_send_addba", wl_ampdu_send_addba, WLC_GET_VAR, WLC_SET_VAR,
	"send addba to specified ea-tid; usage: wl ampdu_send_addba <tid> <ea>" },
	{ "ampdu_send_delba", wl_ampdu_send_delba, WLC_GET_VAR, WLC_SET_VAR,
	"send delba to specified ea-tid; usage: wl ampdu_send_delba <tid> <ea> [initiator]" },
	{ "ampdu_txq_prof_start", wl_var_void, -1, WLC_SET_VAR,
	"start sample txq profiling data"},
	{ "ampdu_txq_prof_dump", wl_var_void, -1, WLC_SET_VAR,
	"show txq histogram"},
	{ "ampdu_txq_ss", wl_var_void, -1, WLC_SET_VAR,
	"take txq snapshot"},
#ifdef WL_EAP_STATS
	{ "ampdu_counters", wl_ampdu_counters, WLC_GET_VAR, -1,
	"Return driver AMPDU counter values" },
#endif /* WL_EAP_STATS */
	{ "ampdu_rxba_addr", wl_ampdu_rxba_addr, WLC_GET_VAR, WLC_SET_VAR,
	"allow only addba request from specific mac addr\n"
	"\twl ampdu_rxba_addr <MAC addr>"},
	{ "ampdu_ba_wsize", wl_ampdu_ba_wsize, WLC_GET_VAR, WLC_SET_VAR,
	"Per-tid ampdu tx/rx BA window size ; \n"
	"\tUsage: wl ampdu_ba_wsize -[tx/rx] [tid <-1 ..7>] [wsize]\n"
	"\t\ttid = -1 : Sets for all tids, Gets the max of all tids" },
	{ NULL, NULL, 0, 0, NULL }
};

static char *buf;

/* module initialization */
void
wluc_ampdu_module_init(void)
{
	(void)g_swap;

	/* get the global buf */
	buf = wl_get_buf();

	/* register ampdu commands */
	wl_module_cmds_register(wl_ampdu_cmds);
}

static int
wl_ampdu_tid(void *wl, cmd_t *cmd, char **argv)
{
	char *param;
	const char *cmdname = "ampdu_tid";
	struct ampdu_tid_control atc, *reply;
	uint8 tid;
	int err;
	void *ptr = NULL;

	UNUSED_PARAMETER(cmd);

	if ((param = *++argv) == NULL)
		return BCME_USAGE_ERROR;

	memset(&atc, 0, sizeof(atc));
	tid = atoi(param);
	if (tid > MAXPRIO)
		return BCME_USAGE_ERROR;
	atc.tid = tid;

	if ((param = *++argv)) {
		atc.enable = atoi(param);
		err = wlu_var_setbuf(wl, cmdname, &atc, sizeof(atc));
	} else {
		if ((err = wlu_var_getbuf_sm(wl, cmdname, &atc, sizeof(atc), &ptr) < 0))
			return err;
		reply = (struct ampdu_tid_control *)ptr;
		printf("AMPDU for tid %d: %d\n", tid, reply->enable);
	}
	return err;
}

static int
wl_ampdu_aggr(void *wl, cmd_t *cmd, char **argv)
{
	struct ampdu_aggr aggr, *reply;
	int err;
	int idx;
	void *ptr = NULL;

	memset(&aggr, 0, sizeof(aggr));
	if (argv[1] == NULL) {
		/* get current status of aggregation */
		if ((err = wlu_var_getbuf_sm(wl, cmd->name, &aggr, sizeof(aggr), &ptr) < 0)) {
			return err;
		}
		reply = ptr;
		printf("%s_override: %s\n", cmd->name, (reply->aggr_override == AUTO) ? "AUTO" :
			((reply->aggr_override == ON) ? "ON" : "OFF"));
		for (idx = 0; idx < NUMPRIO; idx++) {
			printf("tid:%d status:%d\n", idx, isbitset(reply->enab_TID_bmap, idx));
		}
		return err;
	}
	if (argv[2] == NULL) {
		/* Set for all TID */
		bool enab = atoi(*++argv);
		aggr.enab_TID_bmap = enab ? NBITMASK(NUMPRIO) : 0;
		aggr.conf_TID_bmap = NBITMASK(NUMPRIO);
	} else {
		char *param;
		/* Set for specific TIDs */
		while ((param = *++argv) != NULL) {
			uint8 tid;
			bool enab;
			tid = atoi(param);
			if (tid > MAXPRIO) {
				return BCME_USAGE_ERROR;
			}
			if ((param = *++argv) == NULL) {
				return BCME_USAGE_ERROR;
			}
			enab = atoi(param);
			setbit(&aggr.conf_TID_bmap, tid);
			if (enab) {
				setbit(&aggr.enab_TID_bmap, tid);
			}
		}
	}
	err = wlu_var_setbuf(wl, cmd->name, &aggr, sizeof(aggr));
	return err;
}

static int
wl_ampdu_retry_limit_tid(void *wl, cmd_t *cmd, char **argv)
{
	char *param;
	const char *cmdname = "ampdu_retry_limit_tid";
	struct ampdu_retry_tid retry_limit, *reply;
	uint8 tid;
	int err;
	void *ptr = NULL;

	UNUSED_PARAMETER(cmd);

	if ((param = *++argv) == NULL)
		return BCME_USAGE_ERROR;

	memset(&retry_limit, 0, sizeof(retry_limit));
	tid = atoi(param);
	if (tid > MAXPRIO)
		return BCME_USAGE_ERROR;
	retry_limit.tid = tid;

	if ((param = *++argv)) {
		retry_limit.retry = atoi(param);
		err = wlu_var_setbuf(wl, cmdname, &retry_limit, sizeof(retry_limit));
	} else {
		if ((err = wlu_var_getbuf(wl, cmdname, &retry_limit,
			sizeof(retry_limit), &ptr)) < 0)
			return err;
		reply = (struct ampdu_retry_tid *)ptr;
		printf("AMPDU retry limit for tid %d: %d\n", tid, reply->retry);
	}
	return err;
}

static int
wl_ampdu_rr_retry_limit_tid(void *wl, cmd_t *cmd, char **argv)
{
	char *param;
	const char *cmdname = "ampdu_rr_retry_limit_tid";
	struct ampdu_retry_tid retry_limit, *reply;
	uint8 tid;
	int err;
	void *ptr = NULL;

	UNUSED_PARAMETER(cmd);

	if ((param = *++argv) == NULL)
		return BCME_USAGE_ERROR;

	bzero(&retry_limit, sizeof(retry_limit));
	tid = atoi(param);
	if (tid > MAXPRIO)
		return BCME_USAGE_ERROR;
	retry_limit.tid = tid;

	if ((param = *++argv)) {
		retry_limit.retry = atoi(param);
		err = wlu_var_setbuf(wl, cmdname, &retry_limit, sizeof(retry_limit));
	} else {
		if ((err = wlu_var_getbuf(wl, cmdname, &retry_limit,
			sizeof(retry_limit), &ptr)) < 0)
			return err;
		reply = (struct ampdu_retry_tid *)ptr;
		printf("AMPDU regular rate retry limit for tid %d: %d\n", tid, reply->retry);
	}
	return err;
}

int
wl_ampdu_send_addba(void *wl, cmd_t *cmd, char **argv)
{
	char *param;
	const char *cmdname = "ampdu_send_addba";
	struct ampdu_ea_tid aet;
	uint8 tid;

	UNUSED_PARAMETER(cmd);

	if ((param = *++argv) == NULL)
		return BCME_USAGE_ERROR;

	memset(&aet, 0, sizeof(aet));
	tid = atoi(param);
	if (tid > MAXPRIO)
		return BCME_USAGE_ERROR;
	aet.tid = tid;

	argv++;
	if (!*argv) {
		printf("error: missing address\n");
		return BCME_USAGE_ERROR;
	}

	if (!wl_ether_atoe(*argv, &aet.ea)) {
		printf("error: could not parse MAC address %s\n", *argv);
		return BCME_USAGE_ERROR;
	}

	return wlu_var_setbuf(wl, cmdname, &aet, sizeof(aet));
}

static int
wl_ampdu_send_delba(void *wl, cmd_t *cmd, char **argv)
{
	char *param;
	const char *cmdname = "ampdu_send_delba";
	struct ampdu_ea_tid aet;
	uint8 tid;

	UNUSED_PARAMETER(cmd);

	if ((param = *++argv) == NULL)
		return BCME_USAGE_ERROR;

	tid = atoi(param);
	if (tid > MAXPRIO)
		return BCME_USAGE_ERROR;
	aet.tid = tid;

	argv++;
	if (!*argv) {
		printf("error: missing address\n");
		return BCME_USAGE_ERROR;
	}

	if (!wl_ether_atoe(*argv, &aet.ea)) {
		printf("error: could not parse MAC address %s\n", *argv);
		return BCME_USAGE_ERROR;
	}

	/* initiator (optional argument), 0 is recipient, 1 is originator */
	argv++;
	if (*argv) {
		aet.initiator = atoi(*argv);
	}
	else {
		/* default is originator */
		aet.initiator = TRUE;
	}

	return wlu_var_setbuf(wl, cmdname, &aet, sizeof(aet));
}

#ifdef WL_EAP_STATS
static int
wl_ampdu_counters(void *wl, cmd_t *cmd, char **argv)
{
	char *statsbuf;
	wl_ampdu_cnt_t *cnt;
	int err;
	uint i, j;
	void *ptr;
	uint32 vht_sent[AMPDU_MAX_VHT] = {0};
	uint32 vht_succ[AMPDU_MAX_VHT] = {0};
	uint32 vht_retries[AMPDU_MAX_VHT] = {0};
	uint32 vht_rx[AMPDU_MAX_VHT] = {0};

	uint32 mcs_sent[AMPDU_HT_MCS_ARRAY_SIZE] = {0};
	uint32 mcs_succ[AMPDU_HT_MCS_ARRAY_SIZE] = {0};
	uint32 mcs_retries[AMPDU_HT_MCS_ARRAY_SIZE] = {0};
	uint32 mcs_rx[AMPDU_HT_MCS_ARRAY_SIZE] = {0};

	uint32 he_sent[AMPDU_MAX_HE_GI][AMPDU_MAX_HE] = {{0}, {0}};
	uint32 he_succ[AMPDU_MAX_HE_GI][AMPDU_MAX_HE] = {{0}, {0}};
	uint32 he_retries[AMPDU_MAX_HE_GI][AMPDU_MAX_HE] = {{0}, {0}};
	uint32 he_rx[AMPDU_MAX_HE_GI][AMPDU_MAX_HE] = {{0}, {0}};
	uint32 (*he_stat_ptr)[AMPDU_MAX_HE];

	uint32 eht_sent[AMPDU_MAX_EHT_GI][AMPDU_MAX_EHT] = {{0}, {0}};
	uint32 eht_succ[AMPDU_MAX_EHT_GI][AMPDU_MAX_EHT] = {{0}, {0}};
	uint32 eht_retries[AMPDU_MAX_EHT_GI][AMPDU_MAX_EHT] = {{0}, {0}};
	uint32 eht_rx[AMPDU_MAX_EHT_GI][AMPDU_MAX_EHT] = {{0}, {0}};
	uint32 (*eht_stat_ptr)[AMPDU_MAX_EHT];

	/* HE and EHT AMPDU result arrays */
	enum {
		FIRST_ARRAY = 1,
		SECOND_ARRAY,
		THIRD_ARRAY,
		FOURTH_ARRAY
	};

	uint gi;
	const char *hegi_name[] = { "1/0.8", "2/0.8", "2/1.6", "4/3.2" };	/* LTF/GI for HE */
	const char *ehtgi_name[] = { "2/0.8", "2/1.6", "4/0.8", "4/3.2" };	/* LTF/GI for EHT */
	const char *stat_name[] = { "RX", "TX", "TX Succ", "TX Retr" };
	uint32 max_val;

	UNUSED_PARAMETER(argv);

	if ((err = wlu_var_getbuf(wl, cmd->name, NULL, 0, &ptr)))
		return err;

	statsbuf = (char *)ptr;

	/* copy AMPDU counter results to cnt arrays */
	cnt = (wl_ampdu_cnt_t*)malloc(sizeof(wl_ampdu_cnt_t));
	if (cnt == NULL) {
		printf("\tCan not allocate %d bytes for AMPDU counters struct\n",
		       (int)sizeof(wl_ampdu_cnt_t));
		return -1;
	} else {
		memset(cnt, 0, sizeof(wl_ampdu_cnt_t));
		memcpy(cnt, statsbuf, sizeof(wl_ampdu_cnt_t));
	}

	printf("\tAllocate %d bytes for AMPDU counters struct\n",
	       (int)sizeof(wl_ampdu_cnt_t));
	for (i = 0; i < (AMPDU_MAX_VHT); i++) {
		vht_sent[i] += dtoh32(cnt->txvht[i]);
		vht_succ[i] += dtoh32(cnt->txvht_succ[i]);
		vht_retries[i] += dtoh32(cnt->txvht_retries[i]);
		vht_rx[i] += dtoh32(cnt->rxvht[i]);
	}

	for (i = 0; i < (AMPDU_HT_MCS_ARRAY_SIZE); i++) {
		mcs_sent[i] += dtoh32(cnt->txmcs[i]);
		mcs_succ[i] += dtoh32(cnt->txmcs_succ[i]);
		mcs_retries[i] += dtoh32(cnt->txmcs_retries[i]);
		mcs_rx[i] += dtoh32(cnt->rxmcs[i]);
	}

	printf("HT A-MPDU PKT COUNTS\n");
	printf(" %5s%18s%18s %18s    %19s\n", "MCS", "Rx Pkts", "Tx Pkts", "Tx Succ Pkts",
		"Tx Multi-Retry Pkts");
	printf("  ---------------------------------------------------------------------------"
	       "--------\n");
	for (i = 0; i < AMPDU_HT_MCS_ARRAY_SIZE; i++) {
		printf("%5lu %18lu%18lu%18lu    %19lu\n",
			(unsigned long)i, (unsigned long)mcs_rx[i], (unsigned long)mcs_sent[i],
			(unsigned long)mcs_succ[i], (unsigned long)mcs_retries[i]);
	}

	printf("\nVHT A-MPDU PKT COUNTS\n");
	printf(" %5s%18s%18s %18s    %19s\n", "MCS", "Rx Pkts", "Tx Pkts", "Tx Succ Pkts",
		"Tx Multi-Retry Pkts");
	printf("  ---------------------------------------------------------------------------"
	       "--------\n");
	for (i = 0; i < AMPDU_MAX_VHT; i++) {
		printf("%5lu %18lu%18lu%18lu    %19lu\n",
			(unsigned long)i, (unsigned long)vht_rx[i], (unsigned long)vht_sent[i],
			(unsigned long)vht_succ[i], (unsigned long)vht_retries[i]);
	}

	/* populate HE AMPDU counter results */
	for (gi = 0; gi < AMPDU_MAX_HE_GI; gi++) {
		for (i = 0; i < AMPDU_MAX_HE; i++) {
			he_sent[gi][i] += dtoh32(cnt->txhe[gi][i]);
			he_succ[gi][i] += dtoh32(cnt->txhe_succ[gi][i]);
			he_retries[gi][i] += dtoh32(cnt->txhe_retries[gi][i]);
			he_rx[gi][i] += dtoh32(cnt->rxhe[gi][i]);
		}
	}

	printf("\n");
	/* print HE AMPDU counter results */
	for (j = FIRST_ARRAY; j <= FOURTH_ARRAY; j++) {
		switch (j) {
		case FIRST_ARRAY:
			he_stat_ptr = he_rx;
			break;
		case SECOND_ARRAY:
			he_stat_ptr = he_sent;
			break;
		case THIRD_ARRAY:
			he_stat_ptr = he_succ;
			break;
		case FOURTH_ARRAY:
			he_stat_ptr = he_retries;
			break;
		}

		for (gi = 0; gi < AMPDU_MAX_HE_GI; gi++) {
			for (i = 0, max_val = 0; i < AMPDU_MAX_HE; i++) {
				max_val += he_stat_ptr[gi][i];
			}
			if (max_val) {
				printf("%s HE %s:", stat_name[j], hegi_name[gi]);
				for (i = 0; i < AMPDU_MAX_HE; i++) {
					printf("  %u(%u%%)", he_stat_ptr[gi][i],
						(he_stat_ptr[gi][i] * 100) / max_val);
					if ((i % MAX_HE_RATES) == (MAX_HE_RATES - 1))
						printf("\n           :");
				}
				printf("\n");
			}
		}
	}

	/* populate EHT AMPDU counter results */
	for (gi = 0; gi < AMPDU_MAX_EHT_GI; gi++) {
		for (i = 0; i < AMPDU_MAX_EHT; i++) {
			eht_sent[gi][i] += dtoh32(cnt->txeht[gi][i]);
			eht_succ[gi][i] += dtoh32(cnt->txeht_succ[gi][i]);
			eht_retries[gi][i] += dtoh32(cnt->txeht_retries[gi][i]);
			eht_rx[gi][i] += dtoh32(cnt->rxeht[gi][i]);
		}
	}

	printf("\n");
	/* print EHT AMPDU counter results */
	for (j = FIRST_ARRAY; j <= FOURTH_ARRAY; j++) {
		switch (j) {
		case FIRST_ARRAY:
			eht_stat_ptr = eht_rx;
			break;
		case SECOND_ARRAY:
			eht_stat_ptr = eht_sent;
			break;
		case THIRD_ARRAY:
			eht_stat_ptr = eht_succ;
			break;
		case FOURTH_ARRAY:
			eht_stat_ptr = eht_retries;
			break;
		}

		for (gi = 0; gi < AMPDU_MAX_EHT_GI; gi++) {
			for (i = 0, max_val = 0; i < AMPDU_MAX_EHT; i++) {
				max_val += eht_stat_ptr[gi][i];
			}
			if (max_val) {
				printf("%s EHT %s:", stat_name[j], ehtgi_name[gi]);
				for (i = 0; i < AMPDU_MAX_EHT; i++) {
					printf("  %u(%u%%)", eht_stat_ptr[gi][i],
						(eht_stat_ptr[gi][i] * 100) / max_val);
					if ((i % MAX_EHT_RATES) == (MAX_EHT_RATES - 1))
						printf("\n           :");
				}
				printf("\n");
			}
		}
	}

	if (cnt)
		free(cnt);

	return 0;
}
#endif /* WL_EAP_STATS */

static int
wl_ampdu_rxba_addr(void *wl, cmd_t *cmd, char **argv)
{
	const char *cmdname = "ampdu_rxba_addr";
	struct ether_addr ea, *r_ea;
	void *ptr = NULL;
	int err;

	UNUSED_PARAMETER(wl);
	UNUSED_PARAMETER(cmd);

	argv++;
	if (*argv == NULL) {
		memset(&ea, 0, sizeof(ea));
		if ((err = wlu_var_getbuf(wl, cmdname, &ea, sizeof(ea), &ptr)) < 0) {
			return err;
		}
		r_ea = (struct ether_addr *)ptr;
		printf("AMPDU rx addba filter %s\n", ETHER_ISNULLADDR(r_ea) ? "OFF" : "ON");
		if (!ETHER_ISNULLADDR(r_ea)) {
			printf("\taddba only accepted for MAC %s\n", wl_ether_etoa(r_ea));
		}
		return BCME_OK;
	}

	if (!wl_ether_atoe(*argv, &ea)) {
		printf("error: could not parse MAC address %s\n", *argv);
		return BCME_USAGE_ERROR;
	}

	return wlu_var_setbuf(wl, cmdname, &ea, sizeof(ea));
}

static int
wl_ampdu_ba_wsize(void *wl, cmd_t *cmd, char **argv)
{
	const char *cmdname = "ampdu_ba_wsize";
	char* param;
	ampdu_tid_ba_wsize_t	tid_ba_wsize, *ret_ptr;
	void* ptr = NULL;
	int err;

	UNUSED_PARAMETER(wl);
	UNUSED_PARAMETER(cmd);

	/* Skip the command name */
	if ((param = *++argv) == NULL)
		return BCME_USAGE_ERROR;

	/* Check for TX/RX */
	if (!strcmp(param, "-tx")) {
		tid_ba_wsize.initiator = 1;
	} else if (!strcmp(param, "-rx")) {
		tid_ba_wsize.initiator = 0;
	} else {
		return BCME_USAGE_ERROR;
	}

	/* Check for tid */
	if ((param = *++argv) == NULL)
		return BCME_USAGE_ERROR;

	tid_ba_wsize.tid = atoi(param);

	if ((tid_ba_wsize.tid > MAXPRIO) || (tid_ba_wsize.tid < ALLPRIO))
		return BCME_USAGE_ERROR;

	tid_ba_wsize.wsize = 0;
	if ((param = *++argv)) {
		/* Set */
		tid_ba_wsize.wsize = atoi(param);

		if (tid_ba_wsize.wsize == 0)
			return BCME_USAGE_ERROR;

		err = wlu_var_setbuf(wl, cmdname, &tid_ba_wsize, sizeof(tid_ba_wsize));
	} else {
		/* Get */
		if (tid_ba_wsize.tid == ALLPRIO) {
			/* Get all TIDs individually - requires multiple IOCTL calls */
			int i;
			printf("TID\t%s BA Window Size\n", tid_ba_wsize.initiator ? "TX" : "RX");
			printf("---\t-----------------\n");
			for (i = 0; i < NUMPRIO; i++) {
				ampdu_tid_ba_wsize_t tid_query = tid_ba_wsize;
				tid_query.tid = i;  /* Query specific TID */

				if ((err = wlu_var_getbuf_sm(wl, cmdname, &tid_query,
						sizeof(tid_query), &ptr)) < 0) {
					return err;
				}

				ret_ptr = (ampdu_tid_ba_wsize_t*)ptr;
				printf("%d\t%d\n", i, ret_ptr->wsize);
			}
		} else {
			if ((err = wlu_var_getbuf_sm(wl, cmdname, &tid_ba_wsize,
				sizeof(tid_ba_wsize), &ptr) < 0))
				return err;

			ret_ptr = (ampdu_tid_ba_wsize_t*)ptr;
			printf("%d\n", ret_ptr->wsize);
		}
	}

	return err;
}
