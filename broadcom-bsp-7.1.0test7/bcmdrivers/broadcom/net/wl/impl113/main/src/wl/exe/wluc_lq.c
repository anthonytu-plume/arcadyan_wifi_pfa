/*
 * wl lq command module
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
 * $Id: wluc_lq.c 877811 2026-08-23 21:37:16Z $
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
#include <miniopt.h>

#define LQCM_REPORT_INVALID	0xFFFFFFFF

static cmd_func_t wl_rssi_event, wl_chan_qual_event;
static cmd_func_t wl_chanim_state, wl_chanim_mode;
static cmd_func_t wl_chanim_stats;
static cmd_func_t wl_lqcm;
#ifdef WL_EAP_SNR
static cmd_func_t wl_snr;
#endif /* WL_EAP_SNR */

static cmd_t wl_lq_cmds[] = {
	{ "rssi_event", wl_rssi_event, WLC_GET_VAR, WLC_SET_VAR,
	"Set parameters associated with RSSI event notification\n"
	"\tusage: wl rssi_event <rate_limit> <rssi_levels>\n"
	"\trate_limit: Number of events posted to application will be limited"
	" to 1 per this rate limit. Set to 0 to disable rate limit.\n"
	"\trssi_levels: Variable number of RSSI levels (maximum 8) "
	" in increasing order (e.g. -85 -70 -60). An event will be posted"
	" each time the RSSI of received beacons/packets crosses a level."},
	{ "chq_event", wl_chan_qual_event, WLC_GET_VAR, WLC_SET_VAR,
	"Set parameters associated with channel quality  event notification\n"
	"\tusage: wl chq_event <rate_limit> <cca_levels> <nf_levels> <nf_lte_levels>\n"
	"\trate_limit: Number of events posted to application will be limited"
	" to 1 per this rate limit. Set to 0 to disable rate limit.\n"
	"\tcsa/nf/nf_lte levels: Variable number of threshold levels (maximum 8)"
	" in pairs of hi-to-low/lo-to-hi, and in increasing order (e.g. -90 -85 -80)."
	" A 0 0 pair terminates level array for one metric."
	" An event will be posted whenever a threshold is being crossed."},
	{"chanim_state", wl_chanim_state, WLC_GET_VAR, -1,
	"get channel interference state\n"
	"\tUsage: wl chanim_state channel\n"
	"\tValid channels: 1 - 14\n"
	"\treturns: 0 - Acceptable; 1 - Severe"
	},
	{"chanim_mode", wl_chanim_mode, WLC_GET_VAR, WLC_SET_VAR,
	"get/set channel interference measure (chanim) mode\n"
	"\tUsage: wl chanim_mode <value>\n"
	"\tvalue: 0 - disabled; 1 - detection only; 2 - detection and avoidance"
	},
	{"chanim_stats", wl_chanim_stats, WLC_GET_VAR, -1,
	"get channel statistics\n"
	"Usage for percentage output : wl chanim_stats [options]\n"
	"  Options are:\n"
	"  -d #   : number of decimal. 0, 1 or 2\n"
	"  -c     : use raw chanspec\n"
	"  reset  : reset counters\n"
	"  all    : all channels\n"
	"  all -o : all channels (old output format)\n"
	"Usage for microseconds output: wl chanim_stats us [options]\n"
	"  Options are:\n"
	"  all    : all channels\n"
	"  reset  : reset counters\n"
	"  -c     : use raw chanspec\n"
	"  dur #  : set the sample duration\n"
	"  dur    : get stats collected in the specified duration\n"
	"Examples :\n"
	"  wl chanim_stats us dur 100; wl chanim_stats us dur\n"
	"  wl chanim_stats -d\n"
	},
	{"lqcm", wl_lqcm, WLC_GET_VAR, WLC_SET_VAR,
	"Controls LQCM.\n"
	"\tUsage:\n"
	"\t1. wl lqcm -e <0/1> : 0 - Disable LQCM, 1: Enable LQCM\n"
	"\t2. wl lqcm -r       : reports LQCM index."
	},
#ifdef WL_EAP_SNR
	{"snr", wl_snr, WLC_GET_VAR, -1,
	"Read the SNR value of the current associated link.\n"
	"\tUsage:\n"
	"\t1. wl snr\n"
	"\t2. wl snr <Mac-address (00:22:44:66:88:41)>."
	},
#endif /* WL_EAP_SNR */
	{ NULL, NULL, 0, 0, NULL }
};

static char *buf;
static const char null_str[] = "(null)";

/* module initialization */
void
wluc_lq_module_init(void)
{
	/* get the global buf */
	buf = wl_get_buf();

	/* register lq commands */
	wl_module_cmds_register(wl_lq_cmds);
}

static int
wl_chan_qual_event(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	const char *CHAN_QUAL_NAME[WL_CHAN_QUAL_TOTAL] = {"   CCA", "    NF", "NF_LTE"};

	if (!*++argv) {
		/* get */
		void *ptr = NULL;
		wl_chan_qual_event_t chq;
		uint i, j;

		if ((ret = wlu_var_getbuf(wl, cmd->name, NULL, 0, &ptr)) < 0)
			return ret;

		memcpy(&chq, ptr, sizeof(chq));
		chq.rate_limit_msec = dtoh32(chq.rate_limit_msec);

		printf("rate per %dms\n", chq.rate_limit_msec);
		for (i = 0; i < WL_CHAN_QUAL_TOTAL; i++) {
			printf("%s[%d]:", CHAN_QUAL_NAME[i], chq.metric[i].id);
			for (j = 0; (j < chq.metric[i].num_levels) &&
				(j < MAX_CHAN_QUAL_LEVELS); j++) {
				printf(" (%d, %d)", chq.metric[i].htol[j], chq.metric[i].ltoh[j]);
			}
			printf("\n");
		}
	} else {
		/* set */
		wl_chan_qual_event_t chq;
		uint i;

		memset(&chq, 0, sizeof(wl_chan_qual_event_t));
		chq.rate_limit_msec = atoi(*argv++);
		chq.rate_limit_msec = htod32(chq.rate_limit_msec);
		chq.num_metrics = htod16(WL_CHAN_QUAL_TOTAL);

		for (i = 0; i < WL_CHAN_QUAL_TOTAL; i++) {
			chq.metric[i].id = i;
			while (argv[0] && argv[1]) {
				int16 htol, ltoh;
				htol = htod16(atoi(*argv++));
				ltoh = htod16(atoi(*argv++));

				/* double zeros terminate one metric */
				if ((htol == 0) && (ltoh == 0))
					break;

				/* make sure that ltoh >= htol */
				if (ltoh < htol)
					return -1;

				/* ignore extra thresholds */
				if (chq.metric[i].num_levels >= MAX_CHAN_QUAL_LEVELS)
					continue;

				chq.metric[i].htol[chq.metric[i].num_levels] = htol;
				chq.metric[i].ltoh[chq.metric[i].num_levels] = ltoh;

				/* all metric threshold levels must be in increasing order */
				if (chq.metric[i].num_levels > 0) {
					if ((chq.metric[i].htol[chq.metric[i].num_levels] <=
						chq.metric[i].htol[chq.metric[i].num_levels - 1]) ||
					    (chq.metric[i].ltoh[chq.metric[i].num_levels] <=
						chq.metric[i].ltoh[chq.metric[i].num_levels - 1])) {
						return -1;
					}
				}

				(chq.metric[i].num_levels)++;
			}
		}

		if (*argv) {
			/* too many parameters */
			return -1;
		}

		ret = wlu_var_setbuf(wl, cmd->name, &chq, sizeof(chq));
	}
	return ret;
}

static int
wl_rssi_event(void *wl, cmd_t *cmd, char **argv)
{
	int ret;

	if (!*++argv) {
		/* get */
		void *ptr = NULL;
		wl_rssi_event_t rssi;
		uint i;

		if ((ret = wlu_var_getbuf(wl, cmd->name, NULL, 0, &ptr)) < 0)
			return ret;

		memcpy(&rssi, ptr, sizeof(rssi));
		rssi.rate_limit_msec = dtoh32(rssi.rate_limit_msec);

		printf("%d", rssi.rate_limit_msec);
		for (i = 0; i < rssi.num_rssi_levels; i++) {
			printf(" %d", rssi.rssi_levels[i]);
		}
		printf("\n");
	} else {
		/* set */
		wl_rssi_event_t rssi;

		memset(&rssi, 0, sizeof(wl_rssi_event_t));
		rssi.rate_limit_msec = atoi(*argv);

		while (*++argv && rssi.num_rssi_levels < MAX_RSSI_LEVELS) {
			rssi.rssi_levels[rssi.num_rssi_levels++] = atoi(*argv);
			if (rssi.num_rssi_levels > 1) {
				if (rssi.rssi_levels[rssi.num_rssi_levels - 1] <=
					rssi.rssi_levels[rssi.num_rssi_levels - 2]) {
					/* rssi levels must be in increasing order */
					return BCME_USAGE_ERROR;
				}
			}
		}

		if (*argv) {
			/* too many parameters */
			return BCME_USAGE_ERROR;
		}

		rssi.rate_limit_msec = htod32(rssi.rate_limit_msec);
		ret = wlu_var_setbuf(wl, cmd->name, &rssi, sizeof(rssi));
	}
	return ret;
}

static int
wl_chanim_state(void *wl, cmd_t *cmd, char **argv)
{
	uint32 chanspec;
	int argc = 0;
	int ret, val;

	argv++;

	/* find the arg count */
	while (argv[argc])
		argc++;

	if (argc != 1)
		return BCME_USAGE_ERROR;

	chanspec = wf_chspec_aton(*argv);
	chanspec = wl_chspec32_to_driver(chanspec);
	if (chanspec == INVCHANSPEC) {
		return BCME_USAGE_ERROR;
	}

	ret = wlu_iovar_getbuf(wl, cmd->name, &chanspec, sizeof(chanspec),
	                       buf, WLC_IOCTL_SMLEN);
	if (ret < 0)
		return ret;
	val = *(int*)buf;
	val = dtoh32(val);

	printf("%d\n", val);
	return 0;
}

static int
wl_chanim_mode(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int val;
	char *endptr;
	int mode;

	if (!*++argv) {
		if (cmd->get < 0)
			return -1;
		if ((ret = wlu_iovar_getint(wl, cmd->name, &mode)) < 0)
			return ret;

		switch (mode) {
		case CHANIM_DISABLE:
			printf("CHANIM mode: disabled.\n");
			break;
		case CHANIM_DETECT:
			printf("CHANIM mode: detect only.\n");
			break;
		case CHANIM_EXT:
			printf("CHANIM mode: external (acsd).\n");
			break;
		case CHANIM_ACT:
			printf("CHANIM mode: detect + act.\n");
			break;
		}
		return 0;
	} else {
		mode = CHANIM_DETECT;
		val = strtol(*argv, &endptr, 0);
		if (*endptr != '\0')
			return BCME_USAGE_ERROR;

		switch (val) {
			case 0:
				mode = CHANIM_DISABLE;
				break;
			case 1:
				mode = CHANIM_DETECT;
				break;
			case 2:
				mode = CHANIM_EXT;
				break;
			case 3:
				mode = CHANIM_ACT;
				break;
			default:
				return BCME_BADARG;
		}

		mode = htod32(mode);
		return wlu_iovar_setint(wl, cmd->name, mode);
	}
}

static void
wl_chanim_stats_us_print(void *ptr, uint32 req_count, int version, bool raw_chanspec, bool edcrs)
{
	wl_chanim_stats_us_v2_t *list_v2 = NULL;
	chanim_stats_us_v2_t *stats_us_v2;
	char chanspec_string[20];
	const char *str;
	char edcrs_txt[20];

	list_v2 = (wl_chanim_stats_us_v2_t*)ptr;

	printf("version: %d\n", version);
	printf("us version: %d\n", list_v2->version);

	if (list_v2->count == WL_CHANIM_COUNT_US_RESET) {
		printf("Reset done\n");
		return;
	}
	if (list_v2->buflen == 0) {
		list_v2->count = 0;
		printf("Sorry, your program received a incorrect buffer lenght\n");
		return;
	}
	if ((list_v2->count == 1) && ((req_count == WL_CHANIM_COUNT_US_ONE) ||
			(req_count == WL_CHANIM_US_DUR_GET))) {
		unsigned int i;
		printf("%-8s  %-8s  %-8s  %-8s  %-8s  %-8s  %-8s  %-8s  %-8s"
				"  %-8s  %-8s  %-8s  %-8s  %-8s  %-8s %-*s\n",
				"chanspec", "tx", "inbss", "obss", "nocat", "nopkt",
				"doze", "txop", "goodtx", "badtx",  "total_tm", "busy_tm",
				"pri20", "sec20", "sec40", (edcrs ? 8 : 0), (edcrs ? "edcrs" : ""));

		stats_us_v2 = list_v2->stats_us_v2;
		if (raw_chanspec) {
			printf("0x%-6x  ", dtoh16(stats_us_v2->chanspec));
		} else {
			str = wf_chspec_ntoa(dtoh16(stats_us_v2->chanspec),
				chanspec_string);
			if (!str) {
				str = null_str;
			}
			printf("%-9s ", str);
		}

		for (i = 0; i < CCASTATS_MAX; i++) {
			printf("%-8llu  ", dtoh64(stats_us_v2->ccastats_us[i]));
		}
		snprintf(edcrs_txt, sizeof(edcrs_txt), "%llu", dtoh64(stats_us_v2->edcrs));
		printf("%-8llu  %-8llu  %-8llu  %-8llu  %-8llu %-*s\n",
				dtoh64(stats_us_v2->total_tm),
				dtoh64(stats_us_v2->busy_tm),
				dtoh64(stats_us_v2->rxcrs_pri20),
				dtoh64(stats_us_v2->rxcrs_sec20),
				dtoh64(stats_us_v2->rxcrs_sec40),
				(edcrs ? 10 : 0), (edcrs ? edcrs_txt : ""));

	} else if (list_v2->count >= 1 && req_count == WL_CHANIM_COUNT_US_ALL) {
		unsigned int i, j;
		printf("CHAN Interference Measurement:\n");
		printf("Stats during last scan:\n");
		printf("%-10s  %-10s  %-10s  %-10s  %-10s  %-10s  %-10s  %-10s"
			"  %-10s  %-10s  %-10s  %-10s %-*s\n",
			"chanspec", "tx", "inbss", "obss", "nocat", "nopkt",
			"doze", "txop", "goodtx", "badtx",  "total_tm", "busy_tm",
			(edcrs ? 10 : 0), (edcrs ? "edcrs" : ""));
		for (i = 0; i < list_v2->count; i++) {
			if (raw_chanspec) {
				printf("0x%-8x  ",
					dtoh16(list_v2->stats_us_v2[i].chanspec));
			} else {
				str = wf_chspec_ntoa(
					dtoh16(list_v2->stats_us_v2[i].chanspec),
					chanspec_string);
				if (!str) {
					str = null_str;
				}
				printf("%-11s ", str);
			}

			for (j = 0; j < CCASTATS_MAX; j++) {
				printf("%-10llu  ",
					dtoh64(list_v2->stats_us_v2[i].ccastats_us[j]));
			}
			snprintf(edcrs_txt, sizeof(edcrs_txt), "%llu",
				dtoh64(list_v2->stats_us_v2[i].edcrs));
			printf("%-10llu  %-10llu %-*s\n",
				dtoh64(list_v2->stats_us_v2[i].total_tm),
				dtoh64(list_v2->stats_us_v2[i].busy_tm),
				(edcrs ? 10 : 0), (edcrs ? edcrs_txt : ""));
		}
	}
	printf("\n");
}

static void
wl_chanim_stats_print_header(bool edcrs)
{
	printf("%-12s %-7s %-7s %-7s %-7s %-7s %-7s %-7s %-7s "
		"%-7s %-7s %-7s %-7s %-7s %-7s %-*s%-10s\n",
		"chspec", "tx", "inbss", "obss", "nocat", "nopkt", "doze", "txop",
		"goodtx", "badtx", "glitch", "badplcp", "knoise", "idle", "busy",
		(edcrs ? 8 : 0), (edcrs ? "edcrs" : ""), "timestamps");
}

static void
wl_chanim_stats_print_oneline(chanim_stats_t *stats, uint decimal, bool raw_chanspec, bool edcrs)
{
	char chanspec_string[20];
	const char *str;
	int i;
	float percentage;
	char edcrs_txt[6];

	if (raw_chanspec) {
		printf("0x%-4x  ", dtoh16(stats->chanspec));
	} else {
		str = wf_chspec_ntoa(dtoh16(stats->chanspec), chanspec_string);
		if (!str) {
			str = null_str;
		}
		printf("%-12s ", str);
	}

	for (i = 0; i < CCASTATS_MAX; i++) {
		if (stats->acc_ms) {
			percentage = (float)dtoh32(stats->acc_ccastats[i])
				/ (float)(dtoh32(stats->acc_ms)*10);

			if (percentage > 100.0)
				percentage = 100.0;
		} else {
			percentage = 0.0;
		}
		if (decimal == 0) {
			percentage += 0.5;
		}
		printf("%-7.*f ", decimal, percentage);
	}
	if (stats->acc_ms) {
		unsigned int busy_time = 0;

		for (i = CCASTATS_TXDUR; i <= CCASTATS_NOPKT; ++i) {
			busy_time += dtoh32(stats->acc_ccastats[i]);
		}

		percentage = (float)busy_time /
				(float)(dtoh32(stats->acc_ms)*10);
	} else {
		percentage = 0.0;
	}

	snprintf(edcrs_txt, sizeof(edcrs_txt), "%d", dtoh32(stats->edcrs));
	printf("%-7u %-7u %-7d %-7u %-7.*f %-*s%-10u\n", dtoh32(stats->glitchcnt),
		dtoh32(stats->badplcp), stats->bgnoise,
		stats->chan_idle, decimal, percentage,
		(edcrs ? 8 : 0), (edcrs ? edcrs_txt : ""),
		dtoh32(stats->timestamp));
}

static void wl_chanim_stats_print_all(wl_chanim_stats_t *list, uint decimal, bool raw_chanspec,
	bool chanspec_all_oldstyle, bool edcrs)
{
	unsigned int item;
	chanim_stats_t *stats;
	uint8 *nstats;
	uint elmt_size;

	if (list->version == WL_CHANIM_STATS_VERSION_4) {
		elmt_size = sizeof(chanim_stats_t);
	} else {
		return;
	}

	printf("CHAN Interference Measurement:\n");
	printf("Stats during last scan:\n");

	nstats = (uint8 *)list->stats;
	stats = list->stats;

	if (chanspec_all_oldstyle) {
		for (item = 0; item < list->count; item++) {
			printf(" chanspec: 0x%x crsglitch cnt: %d bad plcp: %d noise: %d\n",
				dtoh16(stats->chanspec), dtoh32(stats->glitchcnt),
				dtoh32(stats->badplcp), stats->bgnoise);

			printf("\t cca_txdur: %d cca_inbss: %d cca_obss:"
				"%d cca_nocat: %d cca_nopkt: %d\n",
				stats->ccastats[CCASTATS_TXDUR],
				stats->ccastats[CCASTATS_INBSS],
				stats->ccastats[CCASTATS_OBSS],
				stats->ccastats[CCASTATS_NOCTG],
				stats->ccastats[CCASTATS_NOPKT]);

			/* move to the next element in the list */
			nstats += elmt_size;
			stats = (chanim_stats_t *)nstats;
		}
	} else {
		wl_chanim_stats_print_header(edcrs);

		for (item = 0; item < list->count; item++) {
			wl_chanim_stats_print_oneline(stats, decimal, raw_chanspec, edcrs);

			/* move to the next element in the list */
			nstats += elmt_size;
			stats = (chanim_stats_t *)nstats;
		}
	}
}

static void
wl_chanim_stats_print(void *ptr, uint32 req_count, uint decimal, bool raw_chanspec,
	bool chanspec_all_oldstyle, bool edcrs)
{
	wl_chanim_stats_t *list;

	list = (wl_chanim_stats_t*)ptr;

	printf("version: %d\n", list->version);

	if (list->buflen == 0) {
		list->version = 0;
		list->count = 0;
		printf("Sorry, your program received a incorrect buffer lenght\n");
		return;
	}

	if (list->count == WL_CHANIM_COUNT_RESET) {
		printf("Reset done\n");
	} else if (list->count >= 1 && req_count == WL_CHANIM_COUNT_ALL) {
		wl_chanim_stats_print_all(list, decimal, raw_chanspec,
			chanspec_all_oldstyle, edcrs);
	} else if (list->count == 1 && req_count == WL_CHANIM_COUNT_ONE) {
		chanim_stats_t *stats = (chanim_stats_t *)list->stats;

		wl_chanim_stats_print_header(edcrs);
		wl_chanim_stats_print_oneline(stats, decimal, raw_chanspec, edcrs);
	}
}

static int wl_chanim_stats_us_dur(void *wl, cmd_t *cmd, char **argv, int version,
	bool raw_chanspec, bool edcrs)
{
	int err;
	wl_chanim_stats_us_v2_t param_us;
	void *ptr;

	bzero(&param_us, sizeof(param_us));
	argv++;
	if (*argv != NULL) {
		param_us.dur = atoi(*argv);
		param_us.count = htod32(WL_CHANIM_US_DUR);
	} else {
		param_us.count = htod32(WL_CHANIM_US_DUR_GET);
	}

	param_us.version = htod32(WL_CHANIM_STATS_US_VERSION_2);
	param_us.buflen = htod32(sizeof(wl_chanim_stats_us_v2_t) +
			sizeof(chanim_stats_us_v2_t));
	if ((err = wlu_var_getbuf(wl, cmd->name, &param_us, sizeof(wl_chanim_stats_us_v2_t),
		&ptr)) < 0) {
		printf("failed to get chanim results\n");
	}
	wl_chanim_stats_us_print(ptr, param_us.count, version, raw_chanspec, edcrs);
	return err;

}

static int
wl_chanim_stats(void *wl, cmd_t *cmd, char **argv)
{
	wl_chanim_stats_t param;
	wl_chanim_stats_t *stats_ret = NULL;
	int  err;
	void *ptr;
	uint decimal = 0;
	bool raw_chanspec = FALSE;
	bool chanspec_all_oldstyle = FALSE;
	bool us_chanim_stats = FALSE;
	bool us_dur = FALSE;
	bool edcrs = FALSE;

	memset(&param, 0, sizeof(param));
	argv++;
	if (*argv != NULL) {
		if (!strcmp(*argv, "us")) {
			argv++;
			us_chanim_stats = TRUE;
			param.count = htod32(WL_CHANIM_COUNT_US_ONE);
			param.buflen = htod32(sizeof(wl_chanim_stats_us_v2_t) +
					sizeof(chanim_stats_us_v2_t));
			while (*argv != NULL) {
				if (!strcmp(*argv, "all")) {
					param.count = htod32(WL_CHANIM_COUNT_US_ALL);
					param.buflen = htod32(WL_CHANIM_BUF_LEN);
				} else if (!strcmp(*argv, "reset")) {
					param.count = htod32(WL_CHANIM_COUNT_US_RESET);
				} else if (!strcmp(*argv, "-c")) {
					raw_chanspec = TRUE;
				} else if (!strcmp(*argv, "dur")) {
					us_dur = TRUE;
				} else if (!strcmp(*argv, "-e")) {
					edcrs = TRUE;
				} else {
					printf("Invalid option\n");
					return 0;
				}
				argv++;
			}
		} else {
			param.buflen = htod32(sizeof(wl_chanim_stats_t));
			param.count = htod32(WL_CHANIM_COUNT_ONE);
			while (*argv != NULL) {
				if (!strcmp(*argv, "all")) {
					param.buflen = htod32(WL_CHANIM_BUF_LEN);
					param.count = htod32(WL_CHANIM_COUNT_ALL);
				} else if (!strcmp(*argv, "reset")) {
					param.buflen = htod32(WL_CHANIM_BUF_LEN);
					param.count = htod32(WL_CHANIM_COUNT_RESET);
				} else if (!strcmp(*argv, "-d")) {
					argv++;
					if (*argv != NULL) {
						decimal = atoi(*argv);
						if (decimal > 2)
							decimal = 2;
					} else {
						argv--;
					}
				} else if (!strcmp(*argv, "-c")) {
					raw_chanspec = TRUE;
				} else if (!strcmp(*argv, "-o")) {
					chanspec_all_oldstyle = TRUE;
				} else if (!strcmp(*argv, "-e")) {
					edcrs = TRUE;
				} else {
					printf("Invalid option\n");
					return 0;
				}
				argv++;
			}
		}
	} else {
		param.buflen = htod32(sizeof(wl_chanim_stats_t));
		param.count = htod32(WL_CHANIM_COUNT_ONE);
	}

	/* get fw chanim_stats from driver */
	if ((err = wlu_var_getbuf(wl, cmd->name, &param, sizeof(param), &ptr)) < 0) {
		printf("failed to get chanim results");
		goto exit;
	}

	stats_ret = (wl_chanim_stats_t *)ptr;
	stats_ret->version = dtoh32(stats_ret->version);
	stats_ret->count = dtoh32(stats_ret->count);
	stats_ret->buflen = dtoh32(stats_ret->buflen);

	if (us_chanim_stats) {
		if (stats_ret->version != WL_CHANIM_STATS_US_VERSION_2) {
			printf("Sorry, your driver has wl_chanim_stats us version %d "
				"but this program supports only version %d.\n",
				stats_ret->version, WL_CHANIM_STATS_US_VERSION_2);
			goto exit;
		}

		if (us_dur) {
			err = wl_chanim_stats_us_dur(wl, cmd, argv,
				stats_ret->version, raw_chanspec, edcrs);
		} else {
			wl_chanim_stats_us_print(ptr, param.count,
				stats_ret->version, raw_chanspec, edcrs);
		}
	} else {
		if (stats_ret->version != WL_CHANIM_STATS_VERSION_4) {
			printf("Sorry, your driver has wl_chanim_stats version %d "
				"but this program supports only version %d.\n",
				stats_ret->version, WL_CHANIM_STATS_VERSION_4);
			goto exit;
		}

		wl_chanim_stats_print(ptr, param.count, decimal, raw_chanspec,
			chanspec_all_oldstyle, edcrs);
	}

exit:
	return err;
}

static int
wl_lqcm(void *wl, cmd_t *cmd, char **argv)
{
	miniopt_t to;
	int err = 0, opt_err, lqcm_report_req = 0;
	const char* fn_name = "wl_lqcm";
	uint32 lqcm_report = LQCM_REPORT_INVALID;

	/* toss the command name */
	argv++;

	miniopt_init(&to, fn_name, "r", FALSE);
	while ((opt_err = miniopt(&to, argv)) != -1) {
		if (opt_err == 1) {
			err = BCME_USAGE_ERROR;
			return err;
		}
		argv += to.consumed;

		if (to.opt == 'e') {
			if ((!to.good_int) || ((to.val < 0) || (to.val > 1))) {
				fprintf(stderr,
					"%s: could not parse \"%s\" as an boolean"
					" for enable/disable option\n",
					fn_name, to.valstr);

				err = BCME_BADARG;
				return err;
			}
			lqcm_report = to.val;
		} else if (to.opt == 'r') {
			lqcm_report_req = 1;
		} else {
			err = BCME_USAGE_ERROR;
			return err;
		}
	}

	if ((lqcm_report != LQCM_REPORT_INVALID) && (lqcm_report_req)) {
		err = BCME_USAGE_ERROR;
		return err;
	}

	if (lqcm_report != LQCM_REPORT_INVALID) {
		err = wlu_var_setbuf(wl, cmd->name, &lqcm_report, sizeof(uint32));
		return err;
	} else if (lqcm_report_req == 0) {
		/* Report the index, if no argument is passed. */
		lqcm_report_req = 1;
	}

	/* lqcm_report is a packed 32 bit in the following manner
	* bit<7:0> --> LQCM enable/disable
	* bit<15:8> --> LQCM Tx Index
	* bit<23:16> --> LQCM Rx Index
	*/

	if (lqcm_report_req == 1) {
		if ((err = wlu_iovar_get(wl, cmd->name, &lqcm_report, sizeof(uint32))) < 0)
			return err;
		if ((lqcm_report & 1) == 0)
			printf("LQCM is in OFF state.\n");
		else {
			printf("LQCM uplink index   :%03d\n", ((lqcm_report >> 8) & 0xff));
			printf("LQCM downlink index :%03d\n", ((lqcm_report >> 16) & 0xff));
		}
	}

	return err;
}

#ifdef WL_EAP_SNR
/* Read signal to noise ratio */
static int
wl_snr(void *wl, cmd_t *cmd, char **argv)
{
	int ret = 0;
	scb_val_t scb_val;
	int32 snr;

	(void)memset_s(&scb_val, sizeof(scb_val_t), 0, sizeof(scb_val_t));
	if (*++argv) {
		if (!wl_ether_atoe(*argv, &scb_val.ea)) {
			return BCME_USAGE_ERROR;
		}
		/* set scb_val.val to 1 to indicate mac address provided */
		scb_val.val = 1;
	}
	ret = wlu_iovar_getbuf(wl, cmd->name, &scb_val, sizeof(scb_val_t),
	                       buf, WLC_IOCTL_SMLEN);
	if (ret < 0) {
		return ret;
	}
	snr = *(int*)buf;
	snr = dtoh32(snr);
	printf("%d\n", dtoh32(snr));
	return 0;
}
#endif /* WL_EAP_SNR */
