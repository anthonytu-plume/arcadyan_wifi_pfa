/*
 * wl dpstats/pktq_stats command module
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
 * $Id: $
 */

#include <wlioctl.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include "wlu_common.h"
#include "wlu.h"
#include <errno.h>

static cmd_func_t wl_iov_pktqlog_params;
static cmd_func_t wl_scb_bs_data;
static cmd_func_t wl_scb_rx_report;
static cmd_func_t wl_scb_txrx_summary;
static cmd_func_t wl_chanswitch;
#ifdef WLU_ALIAS
static cmd_func_t wl_alias;
#endif /* WLU_ALIAS */

typedef struct {
	float phyrate;
	float bw;
	float tones;
	float throughput;
	float airtime;

	float airtime_p;
	float succ_p;
	float retried_p;
	float su_p;
	float mumimo_p;
	float ofdma_p;
	float nss1_p;
	float nss2_p;
	float nss3_p;
	float nss4_p;
} txrx_summary_calculate_t;

/* wl twt top level command list */
static cmd_t wl_perf_utils_cmds[] = {
	{ "telemetry", wl_iov_pktqlog_params, WLC_GET_VAR, -1,
	"Dump telemetry statistics per mac addr and per priority\n"
	"wl telemetry [-d] [-b/-bin] [-i/-idx] <xx:xx:xx:xx:xx:xx>[/<TID>[/<TID>]\n"
	"\tOptions:\n"
	"\t-d           , delete the telemetry stats for this mac addr\n"
	"\t-b/-bin [0-7], bin size indexing, 0-4 linear, 5-6 log\n"
	"\t-i/-idx [0-6], counter index for the bin size indexing to change\n"
	"ex: wl telemetry -bin 2 -idx 5 xx:xx:xx:xx:xx:xx/0"},
	{ "sta_flows", wl_iov_pktqlog_params, WLC_GET_VAR, -1,
	"Dump scheduling immediate statistics per mac addr and per priority\n"
	"wl sta_flows [DL:|TX:|UL:|RX:|<xx:xx:xx:xx:xx:xx>]"
	"[/<TID>[/<TID>]][//]...\n"
	"or\nwl sta_flows all, equivalent to wl sta_flows DL: TX: UL: RX:\n"
	"options:\n"
	"\t-raw : raw data from the driver\n"
	"\t-idle : show also idle flows, hidden by default" },
	{ "pktq_stats", wl_iov_pktqlog_params, WLC_GET_VAR, -1,
	"Deprecated. Use use dpstats instead" },
	{ "dpstats", wl_iov_pktqlog_params, WLC_GET_VAR, -1,
	"Dumps packet queue log info for :\n"
	"\t[A:] AMPDU,\n"
	"\t[M:] multi-user TX,\n"
	"\t[C:] common queue,\n"
	"\t[B:] broadcast,\n"
	"\t[N:] NAR,\n"
	"\t[P:] power save queues\n"
	"\t[D:] delete, or release memory used for logging\n"
	"After colon separator, '+' option gives more details.\n"
	"Then a mac addr might be provided, followed by one or multiple /<tid>, "
	"to restrict the logging to those only.\n"
	"Optional parameter :\n"
	"\t'-%/-percent' will show output format in percent terms for some data.\n"
	"\t'-idle' include also idle flows with no stats\n"
	"\t'-nr' can be used for non-reset; that is data stats are cumulative "
	"and not automatically cleared.\n"
	"wl dpstats [-%] [-nr] [C:[+]]|[B:]|[A:[+]|D:|P:|M:|N:[+]|"
	"<xx:xx:xx:xx:xx:xx>][/<TID>[/<TID>]]..." },
	{ "bs_data", wl_scb_bs_data, WLC_GET_VAR, -1,
	"Display per station band steering data\n"
	"usage: bs_data [options]\n"
	"  options are:\n"
	"    -comma    Use commas to separate values rather than blanks.\n"
	"    -tab      Use <TAB> to separate values rather than blanks.\n"
	"    -raw      Display raw values as received from driver.\n"
	"    -noidle   Do not display idle stations\n"
	"    -nooverall  Do not display total of all stations\n"
	"    -noreset  Do not reset counters after reading" },
	{ "rx_report", wl_scb_rx_report, WLC_GET_VAR, -1,
	"Display per station live data about rx datapath\n"
	"usage: rx_report [options]\n"
	"  options are:\n"
	"    -sta xx:xx:xx:xx:xx:xx  only display specific mac addr.\n"
	"    -comma      Use commas to separate values rather than blanks.\n"
	"    -tab        Use <TAB> to separate values rather than blanks.\n"
	"    -raw        Display raw values as received from driver.\n"
	"    -noidle     Do not display idle stations\n"
	"    -nooverall  Do not display total of all stations\n"
	"    -noreset    Do not reset counters after reading" },
	{ "txrx_summary", wl_scb_txrx_summary, WLC_GET_VAR, -1,
	"Display per station live data about rx datapath\n"
	"usage: rx_report [options]\n"
	"  options are:\n"
	"    -sta xx:xx:xx:xx:xx:xx  only display specific mac addr.\n"
	"    -raw	Display raw values as received from driver.\n"
	"    -p		Display customer specific values.\n"
	"    -%		Display values in percentage when possible.\n"},
	{ "chanswitch", wl_chanswitch, WLC_GET_VAR, -1,
	"Display chanswitch history\n"
	"usage: chanswitch [options]\n"
	"  options are:\n"
	"    -comma    Use commas to separate values rather than blanks.\n"},
#ifdef WLU_ALIAS
	{ "alias", wl_alias, WLC_GET_VAR, WLC_SET_VAR,
	"Display alias instead of raw mac addr\n"
	"Learning is made during 'wl -p sta_info all'\n"
	"usage: wl alias 1; wl -p sta_info all; wl alias save\n"
	"  available commands:\n"
	"    0/1  : Enable/disable\n"
	"    dump    : Dump currently known alias\n"
	"    rename <mac_addr> <sta name>    : Rename station with free ascii string\n"
	"    save    : Save table into /data/wlu_alias (reboot persistent) \n"},
#endif /* WLU_ALIAS */
	{ NULL, NULL, 0, 0, NULL }
};

enum {
	PL_NOT_USE = 0,
	PL7 = 1 << 2,
	PLS7 = 1 << 4,
	PLL = 1 << 5,		/* Long display, with + */
	PLPCENT = 1 << 6,	/* display with percentage */
	PLNORM = 1 << 7,	/* display without percentage */
	PLPS = 1 << 8,		/* psqueue log */
	PLSQS = 1 << 9,		/* SQS info */
	PLDAAP = 1 << 10,	/* use dash on AAP */
	PLSCB_QUEUE = 1 << 12,	/* means there is a mac addr */
	PLX_SQSS = 1 << 13,
	PLX_SCB_QUEUE = 1 << 15
} usage_part, usage_full, usage_exclude;

enum {
	PREC_LOG_TID, PREC_LOG_WME_AC, PREC_LOG_REQUESTED,
	PREC_LOG_SQS_VREQ, PREC_LOG_SQS_VUTIL, PREC_LOG_STORED,
	PREC_LOG_DROPPED,
	PREC_LOG_TXFAIL, PREC_LOG_RETRIED, PREC_LOG_RETRIED100, PREC_LOG_RTSFAIL,
	PREC_LOG_RETRYDROP, PREC_LOG_RETRYDROP100, PREC_LOG_PSRETRY, PREC_LOG_SUPPRESSED,
	PREC_LOG_ACKED, PREC_LOG_AVAIL, PREC_LOG_UTILISATION, PREC_LOG_UTILISATION100,
	PREC_LOG_QLENGTH, PREC_LOG_DATAR, PREC_LOG_SU_PHYRATE, PREC_LOG_PHYRATE, PREC_LOG_MCS,
	PREC_LOG_BW, PREC_LOG_SGI, PREC_LOG_NSS, PREC_LOG_AIRUSE100,
	PREC_LOG_AIRNUSE100, PREC_LOG_EFFICIENCY100,
	NUM_PREC_LOGS
};

typedef struct {
	const char* heading;
	const char* format;
	const char* dash_subst;
	const uint32 usage;
} prec_log_definitions_t;

#define pdump_9u	"%9u"
#define pdump_8u	"%8u"
#define pdump_5u	"%5u"
#define pdump_102f	"%10.2f"
#define pdump_1e	" %.1e"
#define pdump_82f	"%8.2f"
#define pdump_61f	"%6.1f"
#define pdump_71f	"%7.1f"
#define pdump_nss	" %2s/%2s/%2s/%2s"
#define pdump_mcs	" %8s"

#define pdash_9u	"%9c"
#define pdash_5u	"%5c"
#define pdash_6u	"%6c"
#define pdash_8u	"%8c"

static const prec_log_definitions_t counter_defs1[NUM_PREC_LOGS] = {
	/* PREC_LOG_TID */
	{ " tid:", "  %02u:", NULL,
	PLS7 | PLL | PL7 | PLNORM | PLPCENT | PLPS},
	/* PREC_LOG_WME_AC */
	{ "(AC)",  " %2s ", NULL,
	PLS7 | PLL |       PL7 | PLNORM | PLPCENT },
	/* PREC_LOG_REQUESTED */
	{ "    rqstd", pdump_9u, pdash_9u,
	PLS7 | PLL | PL7 | PLNORM | PLPCENT | PLPS | PLDAAP},
	/* PREC_LOG_SQS_VREQ */
	{ ", sqsv enq", pdump_9u, pdash_9u,
	PLL |       PL7 | PLNORM | PLPCENT | PLSQS | PLDAAP},
	/* PREC_LOG_SQS_VUTIL */
	{ ",sqmax", pdump_5u, pdash_5u,
	PLS7 | PLL       | PL7 | PLNORM | PLPCENT | PLSQS | PLDAAP},
	/* PREC_LOG_STORED */
	{ ",  stored", pdump_8u, pdash_8u,
	PLS7 | PLL | PL7 | PLNORM | PLPCENT | PLPS | PLX_SQSS | PLDAAP},
	/* PREC_LOG_DROPPED */
	{ ", dropped", pdump_8u, pdash_8u,
	PLS7 | PLL | PL7 | PLNORM | PLPCENT | PLPS | PLX_SQSS | PLDAAP},
	/* PREC_LOG_TXFAIL */
	{ ",  txfail", pdump_8u, pdash_8u,
	PLL |      PL7 | PLNORM | PLPCENT | PLDAAP},
	/* PREC_LOG_RETRIED  */
	{ ", retried", pdump_8u, NULL,
	PLS7 | PLL | PL7 | PLNORM },
	/* PREC_LOG_RETRIED100  */
	{ ",  %retry", pdump_82f, pdash_8u,
	PLS7 | PLL | PL7 | PLPCENT | PLDAAP},
	/* PREC_LOG_RTSFAIL */
	{ ", rtsfail", pdump_8u, NULL,
	PLS7 | PLL | PL7 | PLNORM | PLPCENT },
	/* PREC_LOG_RETRYDROP */
	{ ",rtrydrop", pdump_8u, pdash_8u,
	PLS7 | PLL | PL7 | PLNORM | PLDAAP},
	/* PREC_LOG_RETRYDROP100 */
	{ ",%rtydrop", pdump_1e, pdash_8u,
	PLS7 | PLL | PL7 | PLPCENT | PLDAAP},
	/* PREC_LOG_PSRETRY */
	{ ", psretry", pdump_8u, pdash_8u,
	PLS7 | PLL | PL7 | PLNORM | PLPCENT | PLDAAP},
	/* PREC_LOG_SUPPRESSED */
	{ ",supprssd", pdump_8u, pdash_8u,
	PLL | PL7 | PLNORM | PLPCENT | PLSCB_QUEUE | PLDAAP},
	/* PREC_LOG_ACKED */
	{ ",    acked", pdump_9u, NULL,
	PLS7 | PLL | PL7 | PLNORM | PLPCENT },
	/* PREC_LOG_AVAIL */
	{ ",   avail", NULL, NULL, PL_NOT_USE },
	/* PREC_LOG_UTILISATION */
	{ ",utlsn", pdump_5u, pdash_5u,
	PLS7 | PLL | PL7 | PLNORM |           PLPS | PLDAAP},
	/* PREC_LOG_UTILISATION100 */
	{ ",%utlsn", pdump_61f, pdash_6u,
	PLS7 | PLL | PL7          | PLPCENT | PLPS | PLDAAP},
	/* PREC_LOG_QLENGTH */
	{ ",q len", pdump_5u, pdash_5u,
	PLL | PL7 | PLNORM | PLPCENT | PLPS | PLX_SQSS | PLDAAP},
	/* PREC_LOG_DATAR */
	{ ",data Mbits", pdump_102f, NULL,
	PLS7 | PLL | PL7 | PLNORM | PLPCENT },
	/* PREC_LOG_SU_PHYRATE */
	{ ", SUphy Mbits", "%12.2f", NULL,
	PLL | PL7 | PLNORM | PLPCENT },
	/* PREC_LOG_PHYRATE */
	{ ", phy Mbits", pdump_102f, NULL,
	PLS7 | PLL | PL7 | PLNORM | PLPCENT },
	/* PREC_LOG_MCS */
	{ ",mcs l/m/h", pdump_mcs, NULL,
	PLS7 | PLL       | PL7 | PLNORM | PLPCENT | PLSCB_QUEUE },
	/* PREC_LOG_BW */
	{ ", bw MHz", pdump_71f, NULL,
	PLS7 | PLL       | PL7 | PLNORM | PLPCENT | PLSCB_QUEUE },
	/* PREC_LOG_SGI */
	{ ", %sgi", " %4s", NULL,
	PLS7 | PLL       | PL7 | PLNORM | PLPCENT | PLSCB_QUEUE },
	/* PREC_LOG_NSS */
	{ ",%nss 1/2/3/4", pdump_nss, NULL,
	PLS7 | PLL       | PL7 | PLNORM | PLPCENT },
	/* PREC_LOG_AIRUSE100 */
	{ ",  %air", pdump_61f, NULL,
	PLS7 | PLL | PL7 | PLNORM | PLPCENT },
	/* PREC_LOG_AIRNUSE100 */
	{ ",  %airN", pdump_71f, NULL,
	PLS7 | PLL | PL7 | PLNORM | PLPCENT },
	/* PREC_LOG_EFFICIENCY100 */
	{ ", %effcy", pdump_71f, NULL,
	PLS7 | PLL | PL7 | PLNORM | PLPCENT }
};

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#endif
static char *buf;

/* module initialization */
void
wluc_perf_utils_module_init(void)
{
	/* get the global buf */
	buf = wl_get_buf();

	/* register TWT commands */
	wl_module_cmds_register(wl_perf_utils_cmds);
}

static char* wl_pktqlog_timestamp(uint32 time)
{
	static char timestamp[20];

	uint32 secs = time / 1000000;
	uint32 fraction = (time - secs*1000000 + 5) / 10;
	uint32 mins = secs / 60;

	secs -= mins * 60;

	snprintf(timestamp, sizeof(timestamp), "[%d:%02d.%05d]:", mins, secs, fraction);

	return timestamp;
}

static void
wl_txq_prec_dump(wl_iov_pktq_log_t* iov_pktq_log, uint32 index, bool hide_unknown,
	bool percent)
{
	uint8  prec;
	pktq_log_format_t* pktqlog = NULL;

	uint32 tid_mask = 0;
	uint32 pspretend_time = (uint32)-1;
	uint32 wme_ac = 0;
	uint32 logmask = 0;
	uint32 flags = 0;
	bool pl_long;
	bool dash_data;
	char * timestamp;

	wl_iov_pktq_req_t *params = &iov_pktq_log->req;

	usage_exclude = 0;
	usage_full = 0;
	pl_long = params->addr_type[index] & 0x80 ? TRUE : FALSE;

	switch (iov_pktq_log->version) {
		case PKTQ_STATS_DATA_STRUCT_VERSION_v9:
			pktqlog = &iov_pktq_log->pktq_log.v07;
			tid_mask = pktqlog->counter_info[index];
			usage_full |= PL7;
			usage_full |= pl_long ? PLL : PLS7;
			flags = (tid_mask & ~0xFFFF);

			if (flags & PKTQ_LOG_PS_QUEUE) {
				pspretend_time = pktqlog->pspretend_time_delta[index];
			} else {
				wme_ac = pktqlog->wme_ac[index];
			}
			if ((flags & PKTQ_LOG_SQS) && !pl_long &&
					(params->addr_type[index] & 0x7F) != 'C') {
				usage_exclude |= PLX_SQSS;
			}
			break;
		default:
			fprintf(stderr, "unknown/unsupported binary format (%x)\n",
				iov_pktq_log->version);
			return;
	}

	usage_part = usage_full;

	/* test for 'unknown' data; unknown means either that
	 * the queue is invalid or else that the logging
	 * is not active at all.
	 */
	if (((tid_mask & 0xFFFF) == 0) && hide_unknown) {
		return;
	}

	if (flags & PKTQ_LOG_PS_QUEUE) {
		usage_full |= PLPS;
	}

	if (flags & PKTQ_LOG_SQS) {
		usage_part |= PLSQS;
	} else {
		usage_exclude |= PLSQS;
	}

	if (percent) {
		usage_full |= PLPCENT;
	} else {
		usage_full |= PLNORM;
	}

	usage_exclude |= (flags & PKTQ_LOG_SCB_QUEUE) ? PLX_SCB_QUEUE : PLSCB_QUEUE;

	timestamp = (flags & PKTQ_LOG_DISPLAY_TIMESTAMP) ?
		wl_pktqlog_timestamp(pktqlog->timestamp) : "";

	/* simplified headings */
	if (flags & PKTQ_LOG_DISPLAY_ETHERADDR) {
#ifdef WLU_ALIAS
		fprintf(stdout, "%s%s %-17s", timestamp, pktqlog->counters[index].heading,
			wl_alias_name(wlu_alias, &params->ea[index]));
#else /* WLU_ALIAS */
		fprintf(stdout, "%s%s "MACF, timestamp, pktqlog->counters[index].heading,
			ETHER_TO_MACF(params->ea[index]));
#endif /* WLU_ALIAS */
	} else {
		fprintf(stdout, "%s%s", timestamp, pktqlog->counters[index].heading);
	}

	/* add MLO information, if any */
	if (flags & PKTQ_LOG_MAP) {
		fprintf(stdout, " (main)\n");
	} else if (flags & PKTQ_LOG_AAP) {
		fprintf(stdout, " (aux)\n");
	} else {
		fprintf(stdout, "\n");
	}

	for (prec = 0; prec < NUM_PREC_LOGS; prec++) {
		logmask = counter_defs1[prec].usage;
		if ((logmask & usage_part) && ((logmask & usage_full) == usage_full) &&
				((logmask & usage_exclude) == 0)) {
			fputs(counter_defs1[prec].heading, stdout);
		}
	}

	fprintf(stdout, "  (%s%sv%u)%s\n", params->addr_type[index] & 0x80 ? "+":"",
		percent ? "%":"", iov_pktq_log->version,
		tid_mask & PKTQ_LOG_DEVELOPMENT_VERSION ? " D" : "");

	for (prec = 0; prec < NUMPRIO; prec++) {
		float tput = 0.0;
		float txrate_succ = 0.0;
		float su_txrate_succ = 0.0;
		float airuse = 0.0;
		float air_n_use = 0.0;
		float efficiency = 0.0;
		float retrydrop100 = 0.0;
		float retry100 = 0.0;
		float utilisation100 = 0.0;
		float txbw_succ = 0.0;
		float txsgi_succ = 0.0;
		uint32 acked;
		uint64 airtime = 0;
		uint64 airtime_n = 0;
		char* ac = "";
		float nss[4] = {0.0};
		char* nss_blank = " -";
		char* snss[4] = {nss_blank, nss_blank, nss_blank, nss_blank};
#define PKTQLOG_STR_LEN 4
		char   lnss[4][PKTQLOG_STR_LEN] = {""};
		char   mcs[12] = {"    -"};
		char   sgi_percent[8];
		uint32 nss_total = 0;

		struct {
			uint32 requested;	uint32 stored;
			uint32 dropped;		uint32 busy;
			uint32 retry;		uint32 ps_retry;
			uint32 suppress;	uint32 retry_drop;
			uint32 max_avail;	uint32 max_used;
			uint32 queue_capacity;	uint32 rtsfail;
			uint32 acked;		uint64 txrate_succ;
			uint64 throughput;	uint64 time_delta;
			uint64 airtime;		uint64 airtime_n;
			uint64 bandwidth;	uint32 nss[4];
			uint32 sqsv_requested;	uint32 sqsv_max_used;
			uint16 mcs_bitfield;	uint32 sgi_count;
			uint64 su_txrate_succ;
		} counters;

		if (!(tid_mask & (1 << prec))) {
			continue;
		}
		memset(&counters, 0, sizeof(counters));

#define PKTQ_COUNT_COPY(a, b, c)	a.c = b->counters[index].pktq[prec].c

		switch (iov_pktq_log->version) {
			case PKTQ_STATS_DATA_STRUCT_VERSION_v9:
				if (flags & PKTQ_LOG_SCB_QUEUE) {
					PKTQ_COUNT_COPY(counters, pktqlog, bandwidth);
					PKTQ_COUNT_COPY(counters, pktqlog, suppress);
					PKTQ_COUNT_COPY(counters, pktqlog, sqsv_requested);
					PKTQ_COUNT_COPY(counters, pktqlog, sqsv_max_used);
				}
				PKTQ_COUNT_COPY(counters, pktqlog, requested);
				PKTQ_COUNT_COPY(counters, pktqlog, stored);
				PKTQ_COUNT_COPY(counters, pktqlog, dropped);
				PKTQ_COUNT_COPY(counters, pktqlog, busy);
				PKTQ_COUNT_COPY(counters, pktqlog, retry);
				PKTQ_COUNT_COPY(counters, pktqlog, ps_retry);

				PKTQ_COUNT_COPY(counters, pktqlog, retry_drop);
				PKTQ_COUNT_COPY(counters, pktqlog, max_used);
				PKTQ_COUNT_COPY(counters, pktqlog, queue_capacity);
				PKTQ_COUNT_COPY(counters, pktqlog, rtsfail);
				PKTQ_COUNT_COPY(counters, pktqlog, acked);
				PKTQ_COUNT_COPY(counters, pktqlog, txrate_succ);
				PKTQ_COUNT_COPY(counters, pktqlog, su_txrate_succ);

				PKTQ_COUNT_COPY(counters, pktqlog, throughput);
				PKTQ_COUNT_COPY(counters, pktqlog, time_delta);
				PKTQ_COUNT_COPY(counters, pktqlog, airtime);
				PKTQ_COUNT_COPY(counters, pktqlog, airtime_n);

				PKTQ_COUNT_COPY(counters, pktqlog, nss[0]);
				PKTQ_COUNT_COPY(counters, pktqlog, nss[1]);
				PKTQ_COUNT_COPY(counters, pktqlog, nss[2]);
				PKTQ_COUNT_COPY(counters, pktqlog, nss[3]);
				PKTQ_COUNT_COPY(counters, pktqlog, mcs_bitfield);
				PKTQ_COUNT_COPY(counters, pktqlog, sgi_count);

				nss_total = counters.nss[0] + counters.nss[1] + counters.nss[2] +
					counters.nss[3];

				if (nss_total > 0) {
					int strm;
					float factor = 100.0 / (float)nss_total;
					for (strm = 0; strm < 4; strm ++) {

						if (counters.nss[strm] == 0) {
							snss[strm] = nss_blank;
							continue;
						}
						nss[strm] = factor * (float)counters.nss[strm];

						if (nss[strm] >= 99.5) {
							snss[strm] = "XX";
						} else {
							snss[strm] = lnss[strm];
							snprintf(snss[strm], PKTQLOG_STR_LEN,
								 "%2.0f", nss[strm]);
						}
					}
				}

				if (counters.mcs_bitfield) {
					/* mcs_l is the lowest MCS seen during stats collection */
					uint8 mcs_l = (counters.mcs_bitfield >> 0) & 0x1F;
					/* mcs_m is the 'mean' mcs, middle of mcs distribution */
					uint8 mcs_m = (counters.mcs_bitfield >> 5) & 0x1F;
					/* mcs_h is the highest MCS seen during stats collection */
					uint8 mcs_h = (counters.mcs_bitfield >> 10) & 0x1F;
					snprintf(mcs, sizeof(mcs), "%2u/%2u/%2u",
						mcs_l, mcs_m, mcs_h);
				}

				if (!(flags & PKTQ_LOG_PS_QUEUE)) {
					uint8 _ac = (wme_ac >> (prec * 2)) & 0x3;
					switch (_ac) {
						case 0: ac = "BE"; break;
						case 1: ac = "BK"; break;
						case 2: ac = "VI"; break;
						case 3: ac = "VO"; break;
						default: break;
					}
				}
				break;
			default:
				return;
		}

		acked = counters.acked;
		tput = (float)counters.throughput;
		airtime = counters.airtime;
		airtime_n = counters.airtime_n;

		txrate_succ = (float)((float)counters.txrate_succ / 1000.0);
		txrate_succ *= (float)(PERF_LOG_RATE_FACTOR_100);

		su_txrate_succ = (float)((float)counters.su_txrate_succ / 1000.0);
		su_txrate_succ *= (float)(PERF_LOG_RATE_FACTOR_100);
		/* convert bytes to bits */
		tput *= 8.0;

		txsgi_succ += (float)counters.sgi_count;

		txbw_succ += (float)counters.bandwidth;
		if (nss_total) {
			txbw_succ /= (float)nss_total;
		} else if (acked) {
			txbw_succ /= (float)acked;
		}

		if (acked) {
			txrate_succ /= (float)acked;
			su_txrate_succ /= (float)acked;
			txsgi_succ = (100.0 * txsgi_succ) / (float)acked;
		} else {
			txrate_succ = 0.0;
			su_txrate_succ = 0.0;
			txsgi_succ = 0.0;
		}

		snprintf(sgi_percent, sizeof(sgi_percent), "%4.1f", txsgi_succ);
		if (!strncmp(sgi_percent, "100.0", sizeof("100.0"))) {
			sgi_percent[3] = 0;
		}

		if (counters.time_delta != 0) {
			if (airtime) {
				efficiency = (float)(100.0 * tput);
				efficiency /= (float)(airtime);
			}
			if (counters.txrate_succ) {
				efficiency /= txrate_succ;
				if (efficiency > 100.0) {
					efficiency = 100.0;
				}
			} else {
				efficiency = 0;
			}

			/*
			 * converts to rate of bits per us, because time_delta is in micro-seconds
			*/
			tput /= (float)counters.time_delta;

			/* Calculate % airtime */
			airuse = (float)((float)airtime * 100.0 / (float)counters.time_delta);
			if (airuse > 100.0) {
				airuse = 100.0;
			}
			air_n_use = (float)((float)airtime_n * 100.0 / (float)counters.time_delta);
			if (air_n_use > 100.0) {
				air_n_use = 100.0;
			}
		} else {
			tput = 0;
			efficiency = 0.0;
		}

		if (counters.retry_drop + counters.acked > 0) {
			retrydrop100 = ((float)counters.retry_drop/
					(float)(counters.retry_drop + counters.acked)) * 100.0;
			retry100 = ((float)counters.retry/
				(float)(counters.retry_drop + counters.acked)) * 100.0;
		} else {
			retrydrop100 = 0.0;
			retry100 = 0.0;
		}

		if (counters.queue_capacity > 0) {
			utilisation100 = ((float)counters.max_used/(float)counters.queue_capacity) *
				100.00;
		} else {
			utilisation100 = 0.0;
		}

#define PREC_LOG_OUT(a, ...) \
		logmask = counter_defs1[(a)].usage; \
		dash_data = (flags & PKTQ_LOG_SCB_QUEUE) && \
			(flags & PKTQ_LOG_AAP) && (logmask & PLDAAP); \
		if ((logmask & usage_part) && ((logmask & usage_full) == usage_full) && \
			((logmask & usage_exclude) == 0)) { \
			if ((a) > PREC_LOG_REQUESTED) { fputs(",", stdout); } \
			if (dash_data && counter_defs1[(a)].dash_subst) { \
				fprintf(stdout, counter_defs1[(a)].dash_subst, '-'); \
			} else {\
				fprintf(stdout, counter_defs1[(a)].format, __VA_ARGS__); \
			}\
		}

		PREC_LOG_OUT(PREC_LOG_TID, prec);
		PREC_LOG_OUT(PREC_LOG_WME_AC, ac);
		PREC_LOG_OUT(PREC_LOG_REQUESTED, counters.requested);
		PREC_LOG_OUT(PREC_LOG_SQS_VREQ, counters.sqsv_requested);
		PREC_LOG_OUT(PREC_LOG_SQS_VUTIL, counters.sqsv_max_used);
		PREC_LOG_OUT(PREC_LOG_STORED, counters.stored);
		PREC_LOG_OUT(PREC_LOG_DROPPED, counters.dropped);
		PREC_LOG_OUT(PREC_LOG_TXFAIL, counters.busy);
		PREC_LOG_OUT(PREC_LOG_RETRIED, counters.retry);
		PREC_LOG_OUT(PREC_LOG_RETRIED100, retry100);
		PREC_LOG_OUT(PREC_LOG_RTSFAIL, counters.rtsfail);
		PREC_LOG_OUT(PREC_LOG_RETRYDROP, counters.retry_drop);
		PREC_LOG_OUT(PREC_LOG_RETRYDROP100, retrydrop100);
		PREC_LOG_OUT(PREC_LOG_PSRETRY, counters.ps_retry);
		PREC_LOG_OUT(PREC_LOG_SUPPRESSED, counters.suppress);
		PREC_LOG_OUT(PREC_LOG_ACKED, counters.acked);
		PREC_LOG_OUT(PREC_LOG_AVAIL, counters.max_avail);
		PREC_LOG_OUT(PREC_LOG_UTILISATION, counters.max_used);
		PREC_LOG_OUT(PREC_LOG_UTILISATION100, utilisation100);
		PREC_LOG_OUT(PREC_LOG_QLENGTH, counters.queue_capacity);
		PREC_LOG_OUT(PREC_LOG_DATAR, tput);
		PREC_LOG_OUT(PREC_LOG_SU_PHYRATE, su_txrate_succ);
		PREC_LOG_OUT(PREC_LOG_PHYRATE, txrate_succ);
		PREC_LOG_OUT(PREC_LOG_MCS, mcs);
		PREC_LOG_OUT(PREC_LOG_BW, txbw_succ);
		PREC_LOG_OUT(PREC_LOG_SGI, sgi_percent);
		PREC_LOG_OUT(PREC_LOG_NSS, snss[0], snss[1], snss[2], snss[3]);
		PREC_LOG_OUT(PREC_LOG_AIRUSE100, airuse);
		PREC_LOG_OUT(PREC_LOG_AIRNUSE100, air_n_use);
		PREC_LOG_OUT(PREC_LOG_EFFICIENCY100, efficiency);
		fputs("\n", stdout);
	}
	if (pspretend_time != (uint32)-1) {
		fprintf(stdout, "Total time in ps pretend state is %d milliseconds\n",
			(pspretend_time + 500)/1000);
	}
	fputs("\n", stdout);
}

static void
wl_scheduler_dump(wl_iov_pktq_log_t* iov_pktq_log, uint32 index, bool hide_unknown,
	bool percent)
{
	BCM_REFERENCE(iov_pktq_log);
	BCM_REFERENCE(index);
	BCM_REFERENCE(hide_unknown);
	BCM_REFERENCE(percent);
	fprintf(stdout, "scheduler\n");
}

static void
wl_sta_stats_dump_raw(wl_iov_pktq_log_t* iov_pktq_log, uint32 index, bool hide_unknown,
	bool percent, bool idle)
{
	taf_flows_counters_t *stats;
	int kind;
	uint32 tid;
	uint32 tid_mask = 0;
	bool nothing_to_display = TRUE;
	wl_iov_pktq_req_t *params = &iov_pktq_log->req;

	BCM_REFERENCE(iov_pktq_log);
	BCM_REFERENCE(index);
	BCM_REFERENCE(hide_unknown);
	BCM_REFERENCE(percent);

	typedef struct {
		const char* heading1;
		const char* heading2;
		const char* heading3;
		const char* format;
	} sta_stats_definitions_t;

	const sta_stats_definitions_t counter_raw_defs[TAF_FLOWS_MAX] = {
		/* TAF_FLOWS_NULL */
		{ NULL, NULL, NULL, NULL},

		/* TAF_FLOWS_DL */
		{ "DL Statistics",
		"          --- aggsf ---   ---------------   release   ----------------------"
		"     ------------------------   per_second   -------------------------------",
		"    tid:   max  achvd     bytes  npkt_len  units  npkts  ppkts  nusrs_dcount"
		"     interval count  airtime   Mbits  Kbits  npkts  ppkts     bytes    units",
		"%6d %6d %9d %9d %6d %6d %6d %13d %12d %5d %8d %7d %6d %6d %6d %9d %8d\n"},

		/* TAF_FLOWS_TX */
		{ "TX Statistics",
		"          ---------------   agg   -----------------",
		"    tid:  apkts   dmpdus   dsdus   bytes   duration",
		"%7d %8d %7d %7d %10d\n"},

		/* TAF_FLOWS_RX */
		{ "RX Statistics",
		"          ---- agg ----   -------------------------------------   mon   "
		"-----------------------------------    -----  trigger   -----------",
		"    tid:   count    max    sudur  nusrs_dcount  airtime  rate_Kbits  Mbits"
		"    Kbits    bytes   ppkts   apkts    null   count    sched_dcount",
		"%8d %6d %8d %13d %8d %11d %6d %8d %8d %7d %7d %7d %7d %15d\n"},

		/* TAF_FLOWS_UL */
		{ "UL Statistics",
		"          --------   release  ----------     -------------------   per_second   "
		"---------------------------     ----   update   ----",
		"    tid:      bytes  nusrs_dcount  units     interval  count  airtime  Mbits "
		"Kbits_adj   Kbits  unit  ppkts    interval      dcount",
		"%11d %13d %6d %12d %6d %8d %6d %9d %7d %5d %6d %11d %11d\n"},
	};

	stats = iov_pktq_log->pktq_log.v07.counters[index].taf;
	kind = stats[0].kind;
	tid_mask = iov_pktq_log->pktq_log.v07.counter_info[index];

	if ((kind != TAF_FLOWS_DL) &&
		(kind != TAF_FLOWS_TX) &&
		(kind != TAF_FLOWS_RX) &&
		(kind != TAF_FLOWS_UL)) {
		return;
	}

	for (tid = 0; tid < NUMPRIO; tid++) {
		if (!(tid_mask & (1 << tid)) || !(stats[tid].active || idle)) {
			continue;
		}
		nothing_to_display = FALSE;
		break;
	}

	if (nothing_to_display) {
		return;
	}

	/* The driver can pass back a character string for additional info */
#ifdef WLU_ALIAS
	fprintf(stdout, "\n%s %-17s %s\n",
		counter_raw_defs[kind].heading1,
		wl_alias_name(wlu_alias, &params->ea[index]),
		iov_pktq_log->pktq_log.v07.counters[index].heading);
#else /* WLU_ALIAS */
	fprintf(stdout, "\n%s "MACF" %s\n",
		counter_raw_defs[kind].heading1,
		ETHER_TO_MACF(params->ea[index]),
		iov_pktq_log->pktq_log.v07.counters[index].heading);
#endif /* WLU_ALIAS */

	fprintf(stdout, "%s\n", counter_raw_defs[kind].heading2);
	fprintf(stdout, "%s", counter_raw_defs[kind].heading3);
	fprintf(stdout, " (%s%sv%u)\n", params->addr_type[index] & 0x80 ? "+":"",
		percent ? "%":"", iov_pktq_log->version);

	for (tid = 0; tid < NUMPRIO; tid++) {
		if (!(tid_mask & (1 << tid)) || !(stats[tid].active || idle)) {
			continue;
		}
		fprintf(stdout, "     %02u:", tid);

		switch (kind) {
			case TAF_FLOWS_DL: {
				taf_flows_dl_t *dl = &stats[tid].dl;

				fprintf(stdout, counter_raw_defs[kind].format,
					dl->aggsf.max, dl->aggsf.achvd,

					dl->release.bytes, dl->release.npacket_len,
					dl->release.units, dl->release.npkts,
					dl->release.ppkts, dl->release.nusrs_dcount,

					dl->per_second.interval, dl->per_second.count,
					dl->per_second.airtime,
					dl->per_second.Mbits, dl->per_second.Kbits,
					dl->per_second.npkts,
					dl->per_second.ppkts, dl->per_second.bytes,
					dl->per_second.units);
				}
				break;

			case TAF_FLOWS_TX: {
				taf_flows_tx_t *tx = &stats[tid].tx;

				fprintf(stdout, counter_raw_defs[kind].format,
					tx->agg.apkts, tx->agg.dmpdus, tx->agg.dsdus,
					tx->agg.bytes, tx->agg.duration);
				}
				break;

			case TAF_FLOWS_RX: {
				taf_flows_rx_t *rx = &stats[tid].rx;

				fprintf(stdout, counter_raw_defs[kind].format,
					rx->mon.aggn, rx->mon.aggn_max,

					rx->mon.sudur, rx->mon.nusrs_dcount, rx->mon.airtime,
					rx->mon.rate_Kbits, rx->mon.Mbits, rx->mon.Kbits,
					rx->mon.bytes, rx->mon.ppkts, rx->mon.apkts,

					rx->mon.trignull_dcount, rx->mon.triggers_dcount,
					rx->mon.triggers_sched_dcount);
				}
				break;

			case TAF_FLOWS_UL: {
				taf_flows_ul_t *ul = &stats[tid].ul;

				fprintf(stdout, counter_raw_defs[kind].format,
					ul->release.bytes,
					ul->release.nusrs_dcount,
					ul->release.units,

					ul->per_second.interval, ul->per_second.count,
					ul->per_second.airtime, ul->per_second.Mbits,
					ul->per_second.Kbits_adj, ul->per_second.Kbits,
					ul->per_second.units, ul->per_second.ppkts,

					ul->per_second.update_interval,
					ul->per_second.update_dcount);
				}
				break;

			default:
				break;
		}
	}
}

static char* wl_sta_stats_time_delay(char *s, uint32 delay, int size)
{
	if (delay <= 8999) {
		snprintf(s, size, "%uus", delay);
	} else if (delay <= 8999999) {
		uint32 units = delay / 1000;
		uint32 frac = delay % 1000;

		frac = (frac + 50) / 100;
		if (frac >= 10) {
			frac -= 10;
			++units;
		}

		snprintf(s, size, "%u.%01ums",  units, frac);
	} else if (delay < (1000000 * 60 * 2)) {
		uint32 units = delay / 1000000;
		uint32 frac = delay % 1000000;

		frac = (frac + 5000) / 10000;
		if (frac >= 100) {
			frac -= 100;
			++units;
		}

		snprintf(s, size, "%u.%02us",  units, frac);
	} else {
		uint32 units = delay / (60 * 1000000);
		uint32 frac = delay % (60 * 1000000);

		snprintf(s, size, "%umins %02us",  units, (frac / 1000000));
	}
	return s;
}

static char *wl_sta_stats_percent_str(char *s, uint32 number, int size)
{
	snprintf(s, size, "%u.%u%%", number / 10, number % 10);
	return s;
}

static char *wl_sta_stats_rate_str(char *s, uint32 kbits, int size)
{
	if (kbits >= 7999) {
		uint32 units = kbits / 1000;
		uint32 frac = kbits % 1000;

		frac = (frac + 50) / 100;
		if (frac >= 10) {
			frac -= 10;
			++units;
		}
		snprintf(s, size, "%u.%01u Mbits", units, frac);
	} else {
		snprintf(s, size, "%u Kbits", kbits);
	}
	return s;
}

static void
wl_sta_stats_dump(wl_iov_pktq_log_t* iov_pktq_log, uint32 index, bool hide_unknown,
	bool percent, bool idle)
{
#define STA_STATS_DUMP_STRING_LEN 16
	taf_flows_counters_t *stats;
	int kind;
	uint32 tid;
	uint32 tid_mask = 0;
	wl_iov_pktq_req_t *params = &iov_pktq_log->req;
	char tput[STA_STATS_DUMP_STRING_LEN];
	char pcent[STA_STATS_DUMP_STRING_LEN];
	char intvl[STA_STATS_DUMP_STRING_LEN];
	char rate[STA_STATS_DUMP_STRING_LEN];
	char adj[STA_STATS_DUMP_STRING_LEN];
	int32 deci_pkts;
	uint32 deci_rel_pkts[2] =  {0, 0};
	bool neg;
	bool nothing_to_display = TRUE;

	BCM_REFERENCE(iov_pktq_log);
	BCM_REFERENCE(index);
	BCM_REFERENCE(hide_unknown);
	BCM_REFERENCE(percent);

	typedef struct {
		const char* heading1;
		const char* heading2;
		const char* format;
	} sta_stats_definitions_t;

	const sta_stats_definitions_t counter_defs[TAF_FLOWS_MAX] = {
		/* TAF_FLOWS_NULL */
		{ NULL, NULL, NULL},

		/* TAF_FLOWS_DL */
		{ "[DL]",
		"   dl tid: sched intvl/freq, pkt len, sched rel, sched bytes / mpdus, "
		"rel npkts/s, rel ppkts/s, aggsf achvd/max,     mu, airtime,    rel tput/s",
		"%11s /%4u, %7u, %7uus, %11u / %5u,  %10u,  %10u,  %9u /%3u,"
		"  %2u.%02u, %7s, %13s\n"},

		/* TAF_FLOWS_TX */
		{ "[TX]",
		"   tx tid:   agg pdus,   agg sdus, agg len bytes,  duration,  agg packets/s",
		"%9u.%1u, %8u.%1u,  %12u,  %6uus,  %13u\n"},

		/* TAF_FLOWS_UL */
		{ "[UL]",
		"   ul tid: sched intvl/freq, sched rel, sched bytes / (avg/max) mpdus, "
		"sched pkts/s, over dpkts,  txdur,    mu, airtime,  sched tput/s,    adj tput/s",
		"%11s /%4u, %7uus,   %9u / %4u.%1u / %4u.%1u, %12u,    %s%6u, %4uus, "
		"%2u.%02u, %7s,  %12s, %c%12s\n" },

		/* TAF_FLOWS_RX */
		{ "[RX]",
		"   rx tid: pktlen min /  avg /  max, rx agg avg/max, rx pkts/s, rx aggpkts/s, "
		"trgnls/s, trgr/s, trgr/rel,  sudur,    mu, airtime,     rx tput/s,   rx phy rate",
		"%11u /%5u /%5u,  %8u /%3u,  %8u,  %11u, %6u.%1u, %6u, %6u.%1u,"
		" %4uus, %2u.%02u, %7s,  %12s,  %12s\n"},

	};

	stats = iov_pktq_log->pktq_log.v07.counters[index].taf;
	kind = stats[0].kind;
	tid_mask = iov_pktq_log->pktq_log.v07.counter_info[index];

	if ((kind != TAF_FLOWS_DL) &&
		(kind != TAF_FLOWS_TX) &&
		(kind != TAF_FLOWS_RX) &&
		(kind != TAF_FLOWS_UL)) {
		return;
	}

	for (tid = 0; tid < NUMPRIO; tid++) {
		if (!(tid_mask & (1 << tid)) || !(stats[tid].active || idle)) {
			continue;
		}
		nothing_to_display = FALSE;
		break;
	}

	if (nothing_to_display) {
		return;
	}

	/* The driver can pass back a character string for additional info */
#ifdef WLU_ALIAS
	fprintf(stdout, "\n%-17s %s %s\n",
		wl_alias_name(wlu_alias, &params->ea[index]),
		counter_defs[kind].heading1,
		iov_pktq_log->pktq_log.v07.counters[index].heading);
#else /* WLU_ALIAS */
	fprintf(stdout, "\n"MACF" %s %s\n",
		ETHER_TO_MACF(params->ea[index]),
		counter_defs[kind].heading1,
		iov_pktq_log->pktq_log.v07.counters[index].heading);
#endif /* WLU_ALIAS */

	fprintf(stdout, "%s", counter_defs[kind].heading2);
	fprintf(stdout, " (%s%sv%u)\n", params->addr_type[index] & 0x80 ? "+":"",
		percent ? "%":"", iov_pktq_log->version);

	for (tid = 0; tid < NUMPRIO; tid++) {
		if (!(tid_mask & (1 << tid)) || !(stats[tid].active || idle)) {
			continue;
		}
		fprintf(stdout, "       %02u:", tid);

		switch (kind) {
			case TAF_FLOWS_DL: {
				taf_flows_dl_t *dl = &stats[tid].dl;

				fprintf(stdout, counter_defs[kind].format,
					wl_sta_stats_time_delay(intvl, dl->per_second.interval,
						sizeof(intvl)),
					dl->per_second.count,
					dl->release.npacket_len,
					TAF_UNITS_TO_MICROSEC(dl->release.units),
					dl->release.bytes, dl->release.ppkts,
					dl->per_second.npkts,
					dl->per_second.ppkts,
					dl->aggsf.achvd, dl->aggsf.max,
					dl->release.nusrs_dcount / 100,
					dl->release.nusrs_dcount % 100,
					wl_sta_stats_percent_str(pcent, dl->per_second.airtime,
						sizeof(pcent)),
					wl_sta_stats_rate_str(tput, dl->per_second.Kbits,
						sizeof(tput)));
				}
				break;

			case TAF_FLOWS_TX: {
				taf_flows_tx_t *tx = &stats[tid].tx;

				fprintf(stdout, counter_defs[kind].format,
					tx->agg.dmpdus / 10, tx->agg.dmpdus % 10,
					tx->agg.dsdus / 10, tx->agg.dsdus % 10,
					tx->agg.bytes, tx->agg.duration,
					tx->agg.apkts);
				}
				break;

			case TAF_FLOWS_UL: {
				taf_flows_ul_t *ul = &stats[tid].ul;

				deci_pkts = ul->release.deci_pkts;
				if (ul->pktlen.avg) {
					deci_rel_pkts[0] = (10 * ul->release.bytes +
						(ul->pktlen.avg >> 1)) / ul->pktlen.avg;
				}
				if (ul->pktlen.max) {
					deci_rel_pkts[1] = (10 * ul->release.bytes +
						(ul->pktlen.max >> 1)) / ul->pktlen.max;
				}

				if (ul->per_second.Kbits_adj < 0) {
					neg = TRUE;
					ul->per_second.Kbits_adj = -ul->per_second.Kbits_adj;
				} else {
					neg = FALSE;
				}

				fprintf(stdout, counter_defs[kind].format,
					wl_sta_stats_time_delay(intvl, ul->per_second.interval,
						sizeof(intvl)),
					ul->per_second.count,
					TAF_UNITS_TO_MICROSEC(ul->release.units),
					ul->release.bytes,
					deci_rel_pkts[0] / 10,
					deci_rel_pkts[0] % 10,
					deci_rel_pkts[1] / 10,
					deci_rel_pkts[1] % 10,
					ul->per_second.ppkts,
					deci_pkts < 0 ? "-" : " ", ABS(deci_pkts),
					TAF_UNITS_TO_MICROSEC(ul->ul_txdur),
					ul->release.nusrs_dcount / 100,
					ul->release.nusrs_dcount % 100,
					wl_sta_stats_percent_str(pcent, ul->per_second.airtime,
						sizeof(pcent)),
					wl_sta_stats_rate_str(tput, ul->per_second.Kbits,
						sizeof(tput)),
					neg ? '-' : '+',
					wl_sta_stats_rate_str(adj, ul->per_second.Kbits_adj,
						sizeof(adj)));
				}
				break;

			case TAF_FLOWS_RX: {
				taf_flows_rx_t *rx = &stats[tid].rx;

				fprintf(stdout, counter_defs[kind].format,
					rx->pktlen.min,
					rx->pktlen.avg, rx->pktlen.max,
					rx->mon.aggn, rx->mon.aggn_max,
					rx->mon.ppkts, rx->mon.apkts,
					rx->mon.trignull_dcount / 10,
					rx->mon.trignull_dcount % 10,
					(rx->mon.triggers_dcount + 5) / 10,
					rx->mon.triggers_sched_dcount / 10,
					rx->mon.triggers_sched_dcount % 10,
					rx->mon.sudur,
					rx->mon.nusrs_dcount / 100, rx->mon.nusrs_dcount % 100,
					wl_sta_stats_percent_str(pcent, rx->mon.airtime,
						sizeof(pcent)),
					wl_sta_stats_rate_str(tput, rx->mon.Kbits,
						sizeof(tput)),
					wl_sta_stats_rate_str(rate, rx->mon.rate_Kbits,
						sizeof(rate)));
				}
				break;

			default:
				break;
		}
	}
}

/* Function to calculate the square root using the Newton-Raphson method */
static float
sqrt_newton(float number)
{
	float guess = number / 2.0;
	const float epsilon = 0.000001; /* Convergence threshold */
	uint count = 0;

	while (((guess * guess - number) > epsilon || (number - guess * guess) > epsilon) &&
		(count < 50)) {
		guess = (guess + number / guess) / 2.0;
		count++;
	}

	return guess;
}

static void
wl_telemetry_dump_bnl_ts_state(struct wl_bnl_ts_state *bnl, uint tid, char *name)
{
	uint i;
	uint mean = 0;
	uint64 variance = 0;
	float std_dev = 0;
	uint bin_size;

	fprintf(stdout, "     %02u: %18s,", tid, name);

	if (bnl->total_cnt) {
		mean = bnl->rtt_sum * WL_BNL_TIME_FACTOR / bnl->total_cnt;
		variance = ((float)bnl->rtt_square_sum *
			(WL_BNL_TIME_FACTOR * WL_BNL_TIME_FACTOR) / bnl->total_cnt)
			- (mean * mean);
		std_dev = sqrt_newton(variance);
	}

	fprintf(stdout, " %6u, %6u, %6u, %7.1f,   ",
		bnl->rtt_min, mean,
		bnl->rtt_max, std_dev);

	fprintf(stdout, "%d=", bnl->total_cnt);
	for (i = 0; i < (WL_BNL_MAX_BINS-1); i++) {
		fprintf(stdout, "%d:", bnl->bin.data[i]);
	}

	bin_size = 128 * (1 << bnl->bin.bin_size);
	if (bnl->bin.bin_size == WLC_BIN_STEP_256US_LOG) {
		bin_size = 256;
	} else if (bnl->bin.bin_size == WLC_BIN_STEP_512US_LOG) {
		bin_size = 512;
	}
	fprintf(stdout, "%d (bin %uus %s)\n",
		bnl->bin.data[(WL_BNL_MAX_BINS-1)],
		bin_size,
		(bnl->bin.bin_size >= WLC_BIN_STEP_256US_LOG)? "log":"linear");

}

static void
wl_telemetry_dump(wl_iov_pktq_log_t* iov_pktq_log, uint32 index, bool hide_unknown,
	bool percent, bool telemetry_full)
{
	char * timestamp = NULL;
	pktq_log_format_t* pktqlog = NULL;
	uint32 tid_mask = 0;
	uint32 flags = 0;
	wl_iov_pktq_req_t *params = &iov_pktq_log->req;
	uint tid;
	bool nothing_to_display = TRUE;
	telemetry_counters_t *stats;

	BCM_REFERENCE(hide_unknown);
	BCM_REFERENCE(percent);

	switch (iov_pktq_log->version) {
		case PKTQ_STATS_DATA_STRUCT_VERSION_v9:
			pktqlog = &iov_pktq_log->pktq_log.v07;
			tid_mask = pktqlog->counter_info[index];
			flags = (tid_mask & ~0xFFFF);
			timestamp = (flags & PKTQ_LOG_DISPLAY_TIMESTAMP) ?
				wl_pktqlog_timestamp(pktqlog->timestamp) : "";
			break;
		default:
			fprintf(stderr, "unknown/unsupported binary format (%x)\n",
				iov_pktq_log->version);
			return;
	}

	stats = pktqlog->counters[index].telemetry;
	for (tid = 0; tid < NUMPRIO; tid++) {
		if (!(tid_mask & (1 << tid))) {
			continue;
		}
		nothing_to_display = FALSE;
		break;
	}

	if (nothing_to_display) {
		return;
	}

	/* The driver can pass back a character string for additional info */
#ifdef WLU_ALIAS
	fprintf(stdout, "%stelemetry %-17s %s\n", timestamp,
		wl_alias_name(wlu_alias, &params->ea[index]), pktqlog->counters[index].heading);
#else /* WLU_ALIAS */
	fprintf(stdout, "%telemetry "MACF" %s\n", timestamp,
		ETHER_TO_MACF(params->ea[index]), pktqlog->counters[index].heading);
#endif /* WLU_ALIAS */

	fprintf(stdout, "                                "
		"min,    avg,    max,  stddev,   Reads=Dist\n");

	for (tid = 0; tid < NUMPRIO; tid++) {
		stats = &pktqlog->counters[index].telemetry[tid];

		if (!(tid_mask & (1 << tid))) {
			continue;
		}

		if (!(flags & PKTQ_LOG_AAP) && telemetry_full) {
			wl_telemetry_dump_bnl_ts_state(&stats->tx_umac_delay, tid, "tx_umac_delay");
			wl_telemetry_dump_bnl_ts_state(&stats->tx_lmac_delay, tid, "tx_lmac_delay");
		}

		wl_telemetry_dump_bnl_ts_state(&stats->tx_queuing_delay, tid, "tx_queuing_delay");
		wl_telemetry_dump_bnl_ts_state(&stats->tx_sched_delay, tid, "tx_sched_delay");
		wl_telemetry_dump_bnl_ts_state(&stats->tx_medium_access, tid, "tx_medium_access");
		wl_telemetry_dump_bnl_ts_state(&stats->tx_duration, tid, "tx_duration");

		if (!(flags & PKTQ_LOG_AAP)) {
			wl_telemetry_dump_bnl_ts_state(&stats->rx_reorder, tid, "rx_reorder");
		}
	}
}

static void
wl_mutx_dump(wl_iov_pktq_log_t* iov_pktq_log, uint32 index, bool hide_unknown,
	bool percent)
{
	enum {
		MUTX_LOG_TID,
		MUTX_LOG_COUNT_RATIO_SHORT,
		MUTX_LOG_RU_COUNT_RATIO,
		MUTX_MIMO_GROUP,
		NUM_MUTX_LOGS
	};

	typedef struct {
		const char* heading;
		const char* format;
	} mutx_log_definitions_t;

	const mutx_log_definitions_t counter_defs[NUM_MUTX_LOGS] = {
		/* MUTX_LOG_TID */
		{ " tid:",       "  %02u:" },
		/* MUTX_LOG_COUNT_RATIO_SHORT */
		{ " %  su /   mu/ofdma/mu+of",   "  %5s,%5s,%5s,%5s" },
		/* MUTX_LOG_RU_COUNT_RATIO */
		{ ";  %RU 2 /   4 /   8 /  20 /  40 /  80 /  160/  320;  %MRU",
		"    %4s, %4s, %4s, %4s, %4s, %4s, %4s, %4s,  %4s" },
		/* MUTX_MIMO_GROUP */
		{ ";  %mmusr 2 /   3 /   4 ", "       %4s, %4s, %4s"},

	};

	uint32 tid, i;
	uint32 tid_mask = 0;
	uint32 flags = 0;
	pktq_log_format_t* pktqlog = NULL;
	wl_iov_pktq_req_t *params = &iov_pktq_log->req;
	bool pl_long = params->addr_type[index] & 0x80 ? TRUE : FALSE;
	char * timestamp = NULL;

	BCM_REFERENCE(pl_long);

	switch (iov_pktq_log->version) {
		case PKTQ_STATS_DATA_STRUCT_VERSION_v9:
			pktqlog = &iov_pktq_log->pktq_log.v07;
			tid_mask = pktqlog->counter_info[index];
			flags = (tid_mask & ~0xFFFF);
			timestamp = (flags & PKTQ_LOG_DISPLAY_TIMESTAMP) ?
				wl_pktqlog_timestamp(pktqlog->timestamp) : "";
			break;
		default:
			fprintf(stderr, "unknown/unsupported binary format (%x)\n",
				iov_pktq_log->version);
			return;
	}

	/* test for 'unknown' data; unknown means either that
	 * the queue is invalid or else that the logging
	 * is not active at all.
	 */
	if (((tid_mask & 0xFFFF) == 0) && hide_unknown) {
		return;
	}

	/* The driver can pass back a character string for additional info */
#ifdef WLU_ALIAS
	fprintf(stdout, "%smulti user transmit %-17s %s\n", timestamp,
		wl_alias_name(wlu_alias, &params->ea[index]), pktqlog->counters[index].heading);
#else /* WLU_ALIAS */
	fprintf(stdout, "%smulti user transmit "MACF" %s\n", timestamp,
		ETHER_TO_MACF(params->ea[index]), pktqlog->counters[index].heading);
#endif /* WLU_ALIAS */

	for (i = 0; i < NUM_MUTX_LOGS; i++) {
		fputs(counter_defs[i].heading, stdout);
	}
	fprintf(stdout, "  (%s%sv%u)%s\n", params->addr_type[index] & 0x80 ? "+":"",
		percent ? "%":"", iov_pktq_log->version,
		tid_mask & PKTQ_LOG_DEVELOPMENT_VERSION ? " D" : "");

	for (tid = 0; tid < NUMPRIO; tid++) {
		int type;
		struct {
			uint64  total_count;
			uint32  ft_count[MAC_LOG_MU_FT_MAX];
			uint32  ru_count[MAC_LOG_MU_RU_MAX];
			uint32  mimo_count[8];
			uint64  mimo_total_count;
		} counters;

		char su_count_str[MAC_LOG_MU_FT_MAX][8];
		char ru_count_str[MAC_LOG_MU_RU_MAX][8];
		char mimo_count_str[MAC_LOG_MU_MIMO_USER_MAX][8];

		if (!(tid_mask & (1 << tid))) {
			continue;
		}
		memset(&counters, 0, sizeof(counters));
#define MUTXLOG_COUNT_COPY6(a, b, c)	a.c = b->counters[index].mu[tid].c

		switch (iov_pktq_log->version) {
			case PKTQ_STATS_DATA_STRUCT_VERSION_v9:
				for (type = 0; type < MAC_LOG_MU_FT_MAX; type++) {
					MUTXLOG_COUNT_COPY6(counters, pktqlog, ft_count[type]);
					counters.total_count += counters.ft_count[type];
				}

				for (type = 0; type < MAC_LOG_MU_RU_MAX; type++) {
					MUTXLOG_COUNT_COPY6(counters, pktqlog, ru_count[type]);
				}

				for (type = 0; type < MAC_LOG_MU_MIMO_USER_MAX; type++) {
					MUTXLOG_COUNT_COPY6(counters, pktqlog, mimo_count[type]);
					counters.mimo_total_count += counters.mimo_count[type];
				}

				for (type = 0; type < MAC_LOG_MU_FT_MAX; type++) {
					if ((counters.total_count > 0) &&
						(counters.ft_count[type] > 0)) {
						float local_count = (float)counters.ft_count[type];
						local_count *= 100.0;
						local_count /= (float)counters.total_count;
						if (local_count < 99.95) {
							snprintf(su_count_str[type], 8, "%4.1f",
								local_count);
						} else {
							snprintf(su_count_str[type], 8, "100");
						}
					} else {
						snprintf(su_count_str[type], 8, "   -");
					}
				}
				for (type = 0; type < MAC_LOG_MU_MRU; type++) {
					if (counters.ru_count[type] > 0) {
						float local_count = (float) counters.ru_count[type];
						local_count *= 100.0;
						local_count /= ((float)counters.
							ft_count[MAC_LOG_MU_FT_OFDMA] +
							(float)counters.
							ft_count[MAC_LOG_MU_FT_MMU_OFDMA]);
						if (local_count < 99.95) {
							snprintf(ru_count_str[type], 8, "%4.1f",
								local_count);
						} else {
							snprintf(ru_count_str[type], 8, "100");
						}
					} else {
						snprintf(ru_count_str[type], 8, "   -");
					}
				}
				if (counters.ru_count[MAC_LOG_MU_MRU] > 0) {
					float local_count = (float)counters.
						ru_count[MAC_LOG_MU_MRU];
					local_count *= 100.0;
					local_count /= ((float)counters.
						ft_count[MAC_LOG_MU_FT_OFDMA] +
						(float)counters.ft_count[MAC_LOG_MU_FT_MMU_OFDMA]);
					if (local_count < 99.95) {
						snprintf(ru_count_str[MAC_LOG_MU_MRU], 8, "%4.1f",
							local_count);
					} else {
						snprintf(ru_count_str[MAC_LOG_MU_MRU], 8, "100");
					}
				} else {
						snprintf(ru_count_str[MAC_LOG_MU_MRU], 8, "   -");
				}
				for (type = 0; type < MAC_LOG_MU_MIMO_USER_MAX; type++) {
					if (counters.mimo_total_count > 0 &&
							counters.mimo_count[type] > 0) {
						float loc_count = (float) counters.mimo_count[type];
						loc_count *= 100.0;
						loc_count /= (float)counters.mimo_total_count;
						if (loc_count < 99.95) {
							snprintf(mimo_count_str[type], 8, "%4.1f",
								loc_count);
						} else {
							snprintf(mimo_count_str[type], 8, "100");
						}
					} else {
						snprintf(mimo_count_str[type], 8, "   -");
					}
				}
				break;
			default:
				return;
		}

#define MUTX_LOG_OUT(a, ...) \
		if ((a) > MUTX_LOG_COUNT_RATIO_SHORT) { fputs(";", stdout); }\
		fprintf(stdout, counter_defs[(a)].format, __VA_ARGS__);

		MUTX_LOG_OUT(MUTX_LOG_TID, tid);
		MUTX_LOG_OUT(MUTX_LOG_COUNT_RATIO_SHORT,
			su_count_str[MAC_LOG_MU_FT_SU],
			su_count_str[MAC_LOG_MU_FT_MMU],
			su_count_str[MAC_LOG_MU_FT_OFDMA],
			su_count_str[MAC_LOG_MU_FT_MMU_OFDMA]);
		MUTX_LOG_OUT(MUTX_LOG_RU_COUNT_RATIO,
			ru_count_str[0], ru_count_str[1], ru_count_str[2],
			ru_count_str[3], ru_count_str[4], ru_count_str[5],
			ru_count_str[6], ru_count_str[7], ru_count_str[8]);
		MUTX_LOG_OUT(MUTX_MIMO_GROUP, mimo_count_str[1], mimo_count_str[2],
			mimo_count_str[3]);
		fputs("\n", stdout);
	}

	fputs("\n", stdout);
}

static void
wl_txq_macparam_dump(wl_iov_pktq_log_t* iov_pktq_log, bool hide_unknown,
	bool percent, bool raw, bool idle, bool telemetry_full)
{
	uint32 index;
	uint32 version = iov_pktq_log->version;
	wl_iov_pktq_req_t *params = &iov_pktq_log->req;

	if (params->num_addrs > WL_IOV_MAC_PARAM_LEN)
		return;

	for (index = 0; index < (uint8)params->num_addrs; index++) {
		bool supported = FALSE;

		switch (params->addr_type[index] & 0x7F) {
			case MAC_LOG_TYPE_D:
				supported = TRUE;
#ifdef WLU_ALIAS
				fprintf(stdout, "%-17s freeing log memory\n",
					wl_alias_name(wlu_alias, &params->ea[index]));
#else /* WLU_ALIAS */
				fprintf(stdout, MACF" freeing log memory\n",
					ETHER_TO_MACF(params->ea[index]));
#endif /* WLU_ALIAS */
				break;
			case MAC_LOG_TYPE_B:
			case MAC_LOG_TYPE_A:
			case MAC_LOG_TYPE_C:
			case MAC_LOG_TYPE_N:
			case MAC_LOG_TYPE_P:
				supported = TRUE;
				/* "pktq_stats" */
				wl_txq_prec_dump(iov_pktq_log, index, hide_unknown, percent);
				break;

			case MAC_LOG_TYPE_M:
				supported = TRUE;
				wl_mutx_dump(iov_pktq_log, index, hide_unknown, percent);
				break;

			case MAC_LOG_TYPE_S:
				supported = TRUE;
				wl_scheduler_dump(iov_pktq_log, index, hide_unknown, percent);
				break;

			case MAC_LOG_TYPE_DL:
			case MAC_LOG_TYPE_TX:
			case MAC_LOG_TYPE_UL:
			case MAC_LOG_TYPE_RX:
				supported = TRUE;
				if (raw) {
					wl_sta_stats_dump_raw(iov_pktq_log, index,
						hide_unknown, percent, idle);
				} else {
					wl_sta_stats_dump(iov_pktq_log, index,
						hide_unknown, percent, idle);
				}
				break;

			case MAC_LOG_TYPE_T:
				supported = TRUE;
				wl_telemetry_dump(iov_pktq_log, index, hide_unknown,
					percent, telemetry_full);
				break;

			default:
				break;
		}
		if (!supported) {
			fprintf(stdout, "prefix '%c' not supported in v%u with "MACF"\n",
				params->addr_type[index] & 0x7F, version,
				ETHER_TO_MACF(params->ea[index]));
		}
	}

}

/* IO variables that take MAC addresses (with optional single letter prefix)
* and output a string buffer
*/
static int
wl_iov_pktqlog_params(void *wl, cmd_t *cmd, char **argv)
{
#define MAX_ARG 16
	int ret;
	uint32  bitmask_cmn = (WLC_BIN_STEP_MAX << PKTQ_LOG_BIN_SIZE_SHIFT);

	wl_iov_pktq_req_t *params = (wl_iov_pktq_req_t*)buf;

	uint32 index;
	struct maclist* maclist = NULL;
	bool percent = FALSE;
	bool dpstats = FALSE;
	bool sta_flows = FALSE;
	bool accept_char = TRUE;
	bool rawstats = FALSE;
	bool idlestats = FALSE;
	bool telemetry = FALSE, telemetry_del = FALSE, telemetry_full = TRUE;
	bool all = FALSE;
	struct {
		uint32 addr_info;
		uint8  addr_type;
	} inputs[MAX_ARG];
	uint32 nbr_inputs = 0;

	if (cmd->get < 0) {
		return -1;
	}

	if (!strncmp(*argv, "dpstats", sizeof("dpstats"))) {
		dpstats = TRUE;
		argv++;
	} else if (!strncmp(*argv, "sta_flows", sizeof("sta_flows"))) {
		sta_flows = TRUE;
		accept_char = FALSE;
		argv++;
	} else if (!strncmp(*argv, "telemetry", sizeof("telemetry"))) {
		telemetry = TRUE;
		telemetry_full = FALSE;
		accept_char = TRUE;
		argv++;

		if (!*argv) {
			return BCME_USAGE_ERROR;
		}
	}

	/* Parse all arguments */
	do {
		bool loop_assoclist = FALSE;

		memset(params, 0, sizeof(*params));

		while (*argv && params->num_addrs < WL_IOV_MAC_PARAM_LEN &&
			(nbr_inputs < MAX_ARG)) {
			bool full_auto = FALSE;
			char* ptr = *argv;
			uint32 bitmask = bitmask_cmn;

			/* Parse arguments with format -foo. Those are common for all requests */
			if (*argv[0] == '-') {
				if ((!strncmp(*argv, "-help", sizeof("-help"))) ||
					(!strncmp(*argv, "-h", sizeof("-h")))) {
					return BCME_USAGE_ERROR;
				} else if (dpstats && (!strncmp(*argv, "-nr", sizeof("-nr")) ||
					!strncmp(*argv, "-noreset", sizeof("-noreset")))) {
					bitmask_cmn |= PKTQ_LOG_NO_RESET;
				} else if ((dpstats || sta_flows) &&
					(!strncmp(*argv, "-raw", sizeof("-raw")))) {
					rawstats = TRUE;
				} else if ((dpstats || sta_flows) &&
					(!strncmp(*argv, "-idle", sizeof("-idle")))) {
					idlestats = TRUE;
				} else if (telemetry &&
					(!strncmp(*argv, "-d", sizeof("-d")))) {
					telemetry_del = TRUE;
				} else if (telemetry &&
					(!strncmp(*argv, "-f", sizeof("-f")))) {
					telemetry_full = TRUE;
				} else if (!strncmp(*argv, "-%", sizeof("-%")) ||
					!strncmp(*argv, "-percent", sizeof("-percent"))) {
					percent = TRUE;
				} else if (!strncmp(*argv, "-b", sizeof("-b")) ||
					!strncmp(*argv, "-bin", sizeof("-bin"))) {
					uint bin_size = WLC_BIN_STEP_MAX;
					argv++;
					if (*argv) {
						bin_size = atoi(*argv);
					} else {
						return BCME_BADOPTION;
					}
					if (bin_size < WLC_BIN_STEP_MAX) {
						bitmask_cmn &= ~PKTQ_LOG_BIN_SIZE_MASK;
						bitmask_cmn |= bin_size << PKTQ_LOG_BIN_SIZE_SHIFT;
					}
				} else if (!strncmp(*argv, "-i", sizeof("-i")) ||
					!strncmp(*argv, "-idx", sizeof("-idx"))) {
					uint bin_idx = 0;
					argv++;
					if (*argv) {
						bin_idx = atoi(*argv);
					} else {
						return BCME_BADOPTION;
					}
					if (bin_idx < 6) {
						bitmask_cmn &= ~PKTQ_LOG_BIN_INDEX_MASK;
						bitmask_cmn |= bin_idx << PKTQ_LOG_BIN_INDEX_SHIFT;
					}
				} else {
					fprintf(stdout, "bad option '%s', try <command> -h\n",
						*argv);
					return BCME_BADOPTION;
				}
				argv++;
				continue;
			}

			/* Parse argument 'all' */
			if (sta_flows && !strncmp(*argv, "all", sizeof("-all"))) {
				all = TRUE;
				ptr += 3;
			} else if (!telemetry && ((ptr[1] == ':') || (ptr[2] == ':'))) {
				/* Parse all arguments with format x: or xx: */

				/* addr_type is a char that should be from wl_mac_log_type_e */
				/* but wlu is not checking the validity of the letter */
				if (ptr[1] == ':') {
					/* Case of 1-char query */
					accept_char = TRUE;
					params->addr_type[params->num_addrs] =
						toupper((int)(ptr[0]));

					/* move ptr to skip over prefix */
					ptr += 2;
				} else {
					/* Case of 2-chars query */
					accept_char = TRUE;
					params->addr_type[params->num_addrs] =
						toupper((int)(ptr[0])) + toupper((int)(ptr[1]));
					params->addr_type[params->num_addrs] &= ~0x80;

					/* move ptr to skip over prefix */
					ptr += 3;

				}

				/* is there the 'long form' option ? */
				if (ptr[0] == '+') {
					/* check for + additional info option, set top bit */
					params->addr_type[params->num_addrs] |= 0x80;
					ptr++;
				}

				if ((ptr[0] == 0) || (ptr[0] == '/' || ptr[0] == ',')) {
					/* this is the fully automatic mode */
					full_auto = TRUE;
				}
			}

			if ((params->addr_type[params->num_addrs] & 0x7F) == 'C')  {
				/* the prefix C: denotes no given MAC address (refer to "common") */
				full_auto = FALSE;
				if (dpstats) {
					bitmask |= PKTQ_LOG_AUTO;
				}
			} else if ((params->addr_type[params->num_addrs] & 0x7F) == 'B')  {
				/* the prefix B: denotes no given MAC address ("broadcast" queue) */
				bitmask |= PKTQ_LOG_AUTO; /* enable self-activating logging */
				full_auto = FALSE;
			} else if (full_auto) {
				loop_assoclist = TRUE;
				inputs[nbr_inputs].addr_type = params->addr_type[params->num_addrs];
			} else if (sta_flows && all) {
				loop_assoclist = TRUE;
				inputs[nbr_inputs++].addr_type = MAC_LOG_TYPE_DL;
				if ((nbr_inputs < MAX_ARG)) {
					inputs[nbr_inputs++].addr_type = MAC_LOG_TYPE_TX;
				}
				if ((nbr_inputs < MAX_ARG)) {
					inputs[nbr_inputs++].addr_type = MAC_LOG_TYPE_RX;
				}
			} else if (wl_ether_atoe(ptr, &params->ea[params->num_addrs])) {
				/* length of MAC addr string excl end char */
				ptr += (ETHER_ADDR_STR_LEN - 1);

				if (telemetry) {
					if (telemetry_del) {
						params->addr_type[params->num_addrs] =
							MAC_LOG_TYPE_D;
					} else {
						params->addr_type[params->num_addrs] =
							MAC_LOG_TYPE_T;
					}
					if ((ptr[0] != '/') && (ptr[0] != ',')) {
						/* only tid 0 if none are specified */
						bitmask |= (1 << 0);
					}
				}
			} else {
				params->addr_type[params->num_addrs] = 0;
				printf("bad parameter '%s'\n", *argv);
				argv++;
				continue;
			}

			while (ptr && (ptr[0] == ',' || ptr[0] == '/') &&
				((ptr[1] >= '0' && ptr[1] <= '9') || ptr[1] == '/' ||
				ptr[1] == ',')) {

				uint8 tid;
				char* endptr = 0;

				if (!telemetry && (ptr[1] == '/' || ptr[1] == ',')) {
					/* this is the 'auto' setting */
					bitmask |= PKTQ_LOG_AUTO;
					ptr += 2;
				} else {
					ptr++;

					tid = (uint8)strtoul(ptr, &endptr, 10);

					if (tid <= NUMPRIO) {
						bitmask |= (1 << tid);
					} else {
						printf("bad tid %d (will be ignored)\n",
							tid);
					}
					ptr = endptr;
				}
			}

			if ((bitmask & 0xFFFF) == 0 && !(bitmask & PKTQ_LOG_AUTO)) {
				/* PKTQ_LOG_DEF_PREC is ignored in V4, it is used to indicate no
				* prec was selected
				*/
				bitmask |= (0xFFFF | PKTQ_LOG_DEF_PREC);
			}

			if (full_auto) {
				inputs[nbr_inputs].addr_info = bitmask;
				if (accept_char) {
					nbr_inputs++;
				}
			} else {
				params->addr_info[params->num_addrs] = bitmask;
				if (accept_char) {
					params->num_addrs++;
				}
			}

			argv++;
		}

		/* if no valid params found, pass default prefix 'C' with no mac address */
		if (params->num_addrs == 0) {
			if (telemetry) {
				return BCME_USAGE_ERROR;
			} else if (!loop_assoclist && !dpstats && !sta_flows) {
				params->addr_type[0] = 'C';
				params->addr_info[0] = 0xFFFF;
				params->num_addrs = 1;
			}
		}

		if (params->num_addrs) {
			params->version = PKTQ_STATS_DATA_STRUCT_VERSION_v9;

			ret = wlu_iovar_getbuf(wl, cmd->name, params,
					sizeof(*params), buf, WLC_IOCTL_MAXLEN);
			if (ret == BCME_IOCTL_ERROR) {
				int bcmerr;
				if (wlu_iovar_getint(wl, "bcmerror", &bcmerr) >= 0 &&
					(bcmerr == BCME_NOTUP)) {
					printf("%s: Not up\n", wlu_av0);
					return BCME_OK;
				}
			} else if (ret < 0) {
				fprintf(stderr, "error getting %s (%u)\n", argv[0],
					(uint32)sizeof(wl_iov_pktq_log_t));
				return ret;
			}

			wl_txq_macparam_dump((wl_iov_pktq_log_t*)buf, FALSE,
				percent, rawstats, idlestats, telemetry_full);
		}
		if (!loop_assoclist) {
			continue;
		}

		if (maclist == NULL) {

			/* 'struct maclist' can contain 1 or more maclists, thus the
			* allocation here exceeds the size of the actual struct.
			* coverity understands the standard flexible array member
			* format, but not the old style (ea[1]). However the semantics
			* of "one or more" of the old syntax is not quite compatible
			* with the semantics of "zero or more" -- all allocations would
			* have to increase by one item -- so we keep the legacy format
			* here and annotate the malloc call.
			*/
			/* coverity[suspicious_sizeof] */

			maclist = malloc(WLC_IOCTL_MAXLEN);

			if (!maclist) {
				fprintf(stderr, "unable to allocate memory\n");
				return -ENOMEM;
			}
			maclist->count = htod32((WLC_IOCTL_MAXLEN - sizeof(int)) / ETHER_ADDR_LEN);

			if ((ret = wlu_get(wl, WLC_GET_ASSOCLIST, maclist, WLC_IOCTL_MAXLEN)) < 0) {
				fprintf(stderr, "cannot get assoclist\n");
				free(maclist);
				return ret;
			}
			maclist->count = dtoh32(maclist->count);

			if (maclist->count == 0) {
				fprintf(stdout, "no available addresses in assoclist for "
					"automatic operation\n");
				continue;
			}

		}

		for (index = 0; index < nbr_inputs; index++) {
			uint32 ea_index = 0;

			while (ea_index < maclist->count) {

				memset(params, 0, sizeof(*params));

				while ((params->num_addrs < WL_IOV_MAC_PARAM_LEN) &&
						(ea_index < maclist->count)) {

					params->addr_type[params->num_addrs] =
						inputs[index].addr_type;
					params->ea[params->num_addrs] = maclist->ea[ea_index];
					params->addr_info[params->num_addrs] =
						inputs[index].addr_info | PKTQ_LOG_AUTO;

					params->num_addrs++;
					ea_index++;
				}

				/* set a "version" indication */
				params->version = PKTQ_STATS_DATA_STRUCT_VERSION_v9;

				ret = wlu_iovar_getbuf(wl, cmd->name, params,
						sizeof(*params), buf, WLC_IOCTL_MAXLEN);
				if (ret == BCME_IOCTL_ERROR) {
					int bcmerr;
					if (wlu_iovar_getint(wl, "bcmerror", &bcmerr) >= 0 &&
						(bcmerr == BCME_NOTUP)) {
						printf("%s: Not up\n", wlu_av0);
						free(maclist);
						return BCME_OK;
					}
				} else if (ret < 0) {
					fprintf(stderr, "error getting %s (%u)\n", argv[0],
						(uint32)sizeof(wl_iov_pktq_log_t));
					free(maclist);
					return ret;
				}

				wl_txq_macparam_dump((wl_iov_pktq_log_t*)buf, TRUE,
					percent, rawstats, idlestats, telemetry_full);
			}
		}
	} while (*argv && (nbr_inputs < MAX_ARG));

	if (nbr_inputs == MAX_ARG) {
		fprintf(stderr, "cannot support more than %d inputs \n", nbr_inputs);
	}

	if (maclist) {
		free(maclist);
	}
	return BCME_OK;
}

static void
wl_float_to_string_rounding(char *s, float f, uint64 total)
{
	if (total == 0)
		sprintf(s, "%5.5s", "-");
	else if (10*(int)f == (int)(f*10.0))
		sprintf(s, "%5.0f", f);
	else
		sprintf(s, "%5.1f", f);
}

#if defined(__GNUC__) && (__GNUC__ > 10 || (__GNUC__ == 10 && __GNUC_MINOR__ >= 3))
#pragma GCC diagnostic push  // requires GCC 10.3
#pragma GCC diagnostic ignored "-Waddress-of-packed-member"
#endif
static void
wl_scb_bs_data_convert(iov_bs_data_struct_t *data)
{
	/* This only take care of endianess between driver and application */
	int argn;
	for (argn = 0; argn < data->structure_count; ++argn) {
		iov_bs_data_record_t *rec;
		iov_bs_data_counters_t *ctr;

		rec = &data->structure_record[argn];
		ctr = &rec->station_counters;

		rec->station_flags = dtoh16(rec->station_flags);

#define DEVICE_TO_HOST64(xyzzy) ctr->xyzzy = dtoh64(ctr->xyzzy)
#define DEVICE_TO_HOST32(xyzzy) ctr->xyzzy = dtoh32(ctr->xyzzy)
		DEVICE_TO_HOST64(throughput);
		DEVICE_TO_HOST64(txrate_succ);
		DEVICE_TO_HOST32(retry_drop);
		DEVICE_TO_HOST32(rtsfail);
		DEVICE_TO_HOST32(retry);
		DEVICE_TO_HOST32(acked);
		DEVICE_TO_HOST32(ru_acked);
		DEVICE_TO_HOST32(mu_acked);
		DEVICE_TO_HOST32(time_delta);
		DEVICE_TO_HOST32(airtime);
		DEVICE_TO_HOST32(txbw);
		DEVICE_TO_HOST32(txnss);
		DEVICE_TO_HOST32(txmcs);
#undef DEVICE_TO_HOST64
#undef DEVICE_TO_HOST32
	}
}

#if defined(__GNUC__) && (__GNUC__ > 10 || (__GNUC__ == 10 && __GNUC_MINOR__ >= 3))
#pragma GCC diagnostic pop
#endif

#if defined(__GNUC__) && (__GNUC__ > 10 || (__GNUC__ == 10 && __GNUC_MINOR__ >= 3))
#pragma GCC diagnostic push  // requires GCC 10.3
#pragma GCC diagnostic ignored "-Waddress-of-packed-member"
#endif
static int
wl_scb_bs_data(void *wl, cmd_t *cmd, char **argv)
{
	int err;
	int32 flag_bits = 0;
	int argn, structure_count;
	enum { DISPLAY_COOKED, DISPLAY_RAW } display_mode = DISPLAY_COOKED;
	iov_bs_data_struct_t *data = (iov_bs_data_struct_t *)buf;
	char sep = ' ';
	bool skip_idle = FALSE;
	bool v1_style = FALSE;
	float total_throughput = 0.0;
	bool display_overall = TRUE;
	uint32 time_delta = 0;
	uint32 cumul_airtime = 0;
	void *p = NULL;

	UNUSED_PARAMETER(cmd);	/* cmd->name should match argv[0] ? */

	if (!argv[0]) {
		fprintf(stderr, "%s: argv[0] missing\n", __FUNCTION__);
		return BCME_BADARG;
	}

	for (argn = 1; argv[argn]; ++argn) {
		if (!strncmp(argv[argn], "-noreset", sizeof("-noreset"))) {
			/* do not reset counters after reading */
			flag_bits |= SCB_BS_DATA_FLAG_NO_RESET;
		} else if (!strncmp(argv[argn], "-raw", sizeof("-raw"))) {
			/* Display raw counters */
			display_mode = DISPLAY_RAW;
		} else if (!strncmp(argv[argn], "-tab", sizeof("-tab"))) {
			/* Tab separator */
			sep = '\t';
		} else if (!strncmp(argv[argn], "-comma", sizeof("-comma"))) {
			/* Comma separator */
			sep = ',';
		} else if (!strncmp(argv[argn], "-v1", sizeof("-v1"))) {
			/* v1 style activate  */
			v1_style = TRUE;
		} else if (!strncmp(argv[argn], "-noidle", sizeof("-noidle"))) {
			/* Skip idle stations */
			skip_idle = TRUE;
		} else if (!strncmp(argv[argn], "-nooverall", sizeof("-nooverall"))) {
			/* Skip overall summary */
			display_overall = FALSE;
		} else if (!strncmp(argv[argn], "-help", sizeof("-help")) ||
			!strncmp(argv[argn], "-h", sizeof("-h"))) {
			/* Display usage, do not complain about unknown option. */
			return BCME_USAGE_ERROR;
		} else {
			fprintf(stderr, "%s: unknown option: %s\n", argv[0], argv[argn]);
			return BCME_USAGE_ERROR;
		}
	}

	flag_bits = htod32(flag_bits);
	err = wlu_iovar_getbuf(wl, argv[0], &flag_bits, sizeof(flag_bits), buf, WLC_IOCTL_MAXLEN);
	if (err) {
		return err;
	}

	data->structure_version = dtoh16(data->structure_version);
	data->structure_count = dtoh16(data->structure_count);

	if (data->structure_count == 0) {
		printf("No stations are currently associated.\n");
		return BCME_OK;
	}

	if (data->structure_version == SCB_BS_DATA_STRUCT_VERSION) {
		wl_scb_bs_data_convert(data);
	} else {
		fprintf(stderr, "wlu / wl driver mismatch, expect V%d format, got %d.\n",
			SCB_BS_DATA_STRUCT_VERSION, data->structure_version);
		return BCME_IOCTL_ERROR;
	}

	/* Display Column headers - mac address always, then, depending on display mode */
	printf("%17s%c", "Station Address", sep);
	switch (display_mode) {
	case DISPLAY_RAW:
		printf("%9.9s %9.9s %9.9s %11.11s %9.9s %9.9s %9.9s "
			"%9.9s %9.9s %9.9s %9.9s %9.9s %9.9s\n",
			"retry_drop", "rtsfail", "retry",
			"txrate_succ", "acked", "throughput", "time_delta", "airtime",
			"txbw", "txmcs", "txnss", "ru", "mu");
		break;
	case DISPLAY_COOKED:
		if (v1_style) {
			printf("%10s%c%10s%c%10s%c%10s%c%10s\n", "PHY Mbps", sep, "Data Mbps", sep,
				"Air Use", sep, "Data Use", sep, "Retries");
		} else {
			printf("%10s%c%10s%c%10s%c%10s%c%10s"
				"%6s%c%5s%c%5s%c%7s%c%7s%c\n", "PHY Mbps", sep, "Data Mbps", sep,
				"Air Use", sep, "Data Use", sep, "Retries",
				"bw", sep, "mcs", sep, "Nss", sep,
				"ofdma", sep, "mu-mimo", sep);
		}
		break;
	}
	/* validate the field data->structure_count */
	structure_count = data->structure_count;
	if ((structure_count <= 0) || (structure_count >= (int)((WLC_IOCTL_MAXLEN -
		(sizeof(data) - sizeof(data->structure_record))) /
		sizeof(data->structure_record[0])))) {
		printf("ERROR, data->structure_count %d is invalid\n", structure_count);
		goto skip_structure_processing;
	}

	/* Sum up total throughput */
	for (argn = 0; argn < structure_count; ++argn) {
		iov_bs_data_record_t *rec;
		iov_bs_data_counters_t *ctr;
		float data_rate;

		rec = &data->structure_record[argn];
		ctr = &rec->station_counters;

		/* Save delta_time for total_airtime calculation */
		if (ctr->time_delta)
			time_delta = ctr->time_delta;

		/* Calculate data rate in bits per second, rather than bytes per second */
		data_rate = (ctr->time_delta) ?
			(float)((float)ctr->throughput * 8.0 / (float)ctr->time_delta) : 0.0;

		total_throughput += data_rate;
		cumul_airtime += ctr->airtime;
	}

	for (argn = 0; argn < structure_count; ++argn) {
		iov_bs_data_record_t *rec;
		iov_bs_data_counters_t *ctr;
		rec = &data->structure_record[argn];
		ctr = &rec->station_counters;

		if (skip_idle && (ctr->acked == 0)) continue;

#ifdef WLU_ALIAS
		printf("%-17s%c", wl_alias_name(wlu_alias, &rec->station_address), sep);
#else /* WLU_ALIAS */
		printf("%17s%c", wl_ether_etoa(&rec->station_address), sep);
#endif /* WLU_ALIAS */
		switch (display_mode) {
		case DISPLAY_RAW:
			printf("%9d %9d %9d %11llu %9d %9llu %9d %9d %9d %9d %9d %9d %9d\n",
				ctr->retry_drop, ctr->rtsfail, ctr->retry,
				ctr->txrate_succ, ctr->acked,
				ctr->throughput, ctr->time_delta, ctr->airtime,
				ctr->txbw, ctr->txmcs, ctr->txnss,
				ctr->ru_acked, ctr->mu_acked);
			break;
		case DISPLAY_COOKED:
			{
			float data_rate;
			float phy_rate;
			float use, air, rtr;
			float p_ru = 0, p_mu = 0;

			/* Calculate PHY rate */
			phy_rate = (ctr->acked) ?
				(float)((float)ctr->txrate_succ *
				(PERF_LOG_RATE_FACTOR_100 / 1000.0) / (float)ctr->acked) : 0.0;

			/* Calculate Data rate */
			data_rate = (ctr->time_delta) ?
				(float)((float)ctr->throughput * 8.0 / (float)ctr->time_delta) :
				0.0;

			/* Calculate use percentage amongst throughput from all stations */
			use = (total_throughput > 0) ? (float)(data_rate / total_throughput * 100.0)
				: 0.0;

			/* Calculate % airtime */
			air = (ctr->time_delta) ? (float)((float)ctr->airtime * 100.0 /
			          (float) ctr->time_delta) : 0.0;

			/* Calculate retry percentage */
			rtr = (ctr->acked) ? (float)((float)ctr->retry / (float)ctr->acked * 100) :
				0.0;

			if (v1_style) {
				printf("%10.1f%c%10.1f%c%9.1f%%%c%9.1f%%%c%9.1f%%\n",
					phy_rate, sep, data_rate, sep, air, sep, use, sep, rtr);
			} else {
				float bw = 0, mcs = 0, nss = 0;
				char st_nss[10];
				char st_mcs[10];
				char st_bw[10];

				if (ctr->acked) {
					bw = ctr->txbw*1.0/ctr->acked;
					mcs = ctr->txmcs*1.0/ctr->acked;
					nss = ctr->txnss*1.0/ctr->acked;
					p_ru = (100.0*ctr->ru_acked)/ctr->acked;
					p_mu = (100.0*ctr->mu_acked)/ctr->acked;
				}

				wl_float_to_string_rounding(st_bw, bw, (uint64)(ctr->acked));
				wl_float_to_string_rounding(st_mcs, mcs, (uint64)(ctr->acked));
				wl_float_to_string_rounding(st_nss, nss, (uint64)(ctr->acked));

				printf("%10.1f%c%10.1f%c%9.1f%%%c%9.1f%%%c%9.1f%%"
					"%6s%c%s%c%s%c%6.1f%%%c%6.1f%%%c\n",
					phy_rate, sep, data_rate, sep, air, sep, use, sep, rtr,
					st_bw, sep, st_mcs, sep, st_nss, sep,
					p_ru, sep, p_mu, sep);
			}
			}
			break;
		}
	}

skip_structure_processing:
	/* Add total summary */
	if (display_overall && (display_mode == DISPLAY_COOKED)) {
		float total_air = 0;

		/* Calculate % total airtime */
		if (time_delta) {
			total_air = (float)((float)cumul_airtime * 100.0 /
				(float) time_delta);
		}

		printf("        (overall)%c", sep);
		printf("%10.1s%c%10.1f%c%9.1f%%%c%9.1s%c%9.1s\n",
			"-", sep, total_throughput, sep, total_air, sep, "-", sep, "-");

	}

	if (p) {
		free(p);
	}
	return BCME_OK;
}

#if defined(__GNUC__) && (__GNUC__ > 10 || (__GNUC__ == 10 && __GNUC_MINOR__ >= 3))
#pragma GCC diagnostic pop
#endif

#if defined(__GNUC__) && (__GNUC__ > 10 || (__GNUC__ == 10 && __GNUC_MINOR__ >= 3))
#pragma GCC diagnostic push  // requires GCC 10.3
#pragma GCC diagnostic ignored "-Waddress-of-packed-member"
#endif
static int
wl_scb_rx_report(void *wl, cmd_t *cmd, char **argv)
{
	int err;
	int32 flag_bits = 0;
	int argn, tid, idx;
	enum { DISPLAY_COOKED, DISPLAY_RAW } display_mode = DISPLAY_COOKED;
	iov_rx_report_struct_t *data = (iov_rx_report_struct_t *)buf;
	char sep = ' ';
	bool skip_idle = FALSE;
	bool mac_only = FALSE;
	bool display_overall = TRUE;
	struct ether_addr ea;
	iov_rx_report_counters_t allc[SCB_RX_REPORT_LINKID_MAX];
	iov_rx_report_record_t *rec = NULL;
	uint8 *nrec;
	iov_rx_report_counters_t *ctr;
	char st_nss[10];
	char st_mcs[10];
	char st_bw[10];
	char st_tones[10];
	uint8 tid_count, linkid;
	iov_rx_report_counters_t zeroc;

	UNUSED_PARAMETER(cmd);	/* cmd->name should match argv[0] ? */

	if (!argv[0]) {
		fprintf(stderr, "%s: argv[0] missing\n", __FUNCTION__);
		return BCME_BADARG;
	}

	for (argn = 1; argv[argn]; ++argn) {
		if (!strncmp(argv[argn], "-noreset", sizeof("-noreset"))) {
			/* do not reset counters after reading */
			flag_bits |= SCB_RX_REPORT_DATA_FLAG_NO_RESET;
		} else if (!strncmp(argv[argn], "-raw", sizeof("-raw"))) {
			/* Display raw counters */
			display_mode = DISPLAY_RAW;
		} else if (!strncmp(argv[argn], "-tab", sizeof("-tab"))) {
			/* Tab separator */
			sep = '\t';
		} else if (!strncmp(argv[argn], "-comma", sizeof("-comma"))) {
			/* Comma separator */
			sep = ',';
		} else if (!strncmp(argv[argn], "-noidle", sizeof("-noidle"))) {
			/* Skip idle stations */
			skip_idle = TRUE;
		} else if (!strncmp(argv[argn], "-nooverall", sizeof("-nooverall"))) {
			/* Skip overall summary  */
			display_overall = FALSE;
		} else if (!strncmp(argv[argn], "-sta", sizeof("-sta"))) {
			/* Only display given station */
			if (!wl_ether_atoe(argv[++argn], &ea))
				fprintf(stderr, "-sta: invalid mac addr: %s\n", argv[argn]);
			else {
				mac_only = TRUE;
			}
		} else if (!strncmp(argv[argn], "-help", sizeof("-help")) ||
			!strncmp(argv[argn], "-h", sizeof("-h"))) {
			/* Display usage, do not complain about unknown option. */
			return BCME_USAGE_ERROR;
		} else {
			fprintf(stderr, "%s: unknown option: %s\n", argv[0], argv[argn]);
			return BCME_USAGE_ERROR;
		}
	}

	flag_bits = htod32(flag_bits);
	err = wlu_iovar_getbuf(wl, argv[0], &flag_bits, sizeof(flag_bits), buf, WLC_IOCTL_MAXLEN);
	if (err) {
		return err;
	}

	data->structure_version = dtoh16(data->structure_version);
	if (data->structure_version != SCB_RX_REPORT_DATA_STRUCT_VERSION) {
		fprintf(stderr, "wlu / wl driver mismatch, expect V%d format, got %d.\n",
			SCB_RX_REPORT_DATA_STRUCT_VERSION, data->structure_version);
		return BCME_VERSION;
	}

	data->structure_count = dtoh16(data->structure_count);
	if (data->structure_count == 0) {
		printf("No stations are currently associated.\n");
		return BCME_OK;
	}

	data->length_struct_record = dtoh16(data->length_struct_record);
	data->length_struct_counters = dtoh16(data->length_struct_counters);

	if (data->length_struct_record != sizeof(iov_rx_report_record_t)) {
		printf("warning: length_struct_record is %u bytes, expected %u\n",
			data->length_struct_record, (uint32)sizeof(iov_rx_report_record_t));
		return BCME_VERSION;
	}

	if (data->length_struct_counters != sizeof(iov_rx_report_counters_t)) {
		printf("warning: length_struct_counters is %u bytes, expected %u\n",
			data->length_struct_counters, (uint32)sizeof(iov_rx_report_counters_t));
	}

	/* Display Column headers - mac address always, then, depending on display mode */
	printf("%25s%c", "Station Address (rssi)", sep);
	switch (display_mode) {
	case DISPLAY_RAW:
		printf("%8.8s %8.8s %8.8s %8.8s %8.8s %8.8s %8.8s %8.8s"
			"%8.8s %8.8s %8.8s %8.8s %8.8s %8.8s %8.8s %8.8s %8.8s\n",
			"tid", "link", "rxampdu", "rxmpdu", "rxbyte", "rxphyrate",
			"rxholes", "dup", "oow", "rtries", "rxbw",
			"rxmcs", "rxnss", "mmu", "ofdma", "tones", "dtime");
		break;
	case DISPLAY_COOKED:
		printf("%4s%c%7s%c%8s%c"
			"%10s%c%10s%c%5s%c%5s%c"
			"%5s%c%5s%c%5s%c"
			"%5s%c%5s%c%6s%c%6s%c%6s%c%6s\n",
			"tid", sep, "ampdu", sep, "mpdu", sep,
			"Data Mbps", sep, "PHY Mbps", sep, "bw", sep, "mcs", sep,
			"Nss", sep, "oow", sep, "holes", sep,
			"dup", sep, "rtries", sep, "mmu", sep, "ofdma", sep, "tones", sep, "air");
		break;
	}

	/* Convert returned counters to host byte order, and sum up all stations */
	memset(&allc, 0, sizeof(allc));
	rec = data->structure_record;
	nrec = (uint8 *)rec;

	for (argn = 0; argn < data->structure_count; ++argn) {
		rec = (iov_rx_report_record_t *)nrec;
		tid_count = bcm_bitcount((uint8*) &rec->tid_report_mask, 1);
		nrec += ((int32)sizeof(iov_rx_report_record_t) +
			(tid_count - 1) * data->length_struct_counters);

		if (rec->linkid >= SCB_RX_REPORT_LINKID_MAX) {
			continue;
		}
		for (idx = 0; idx < tid_count; idx++) {
			ctr = &rec->station_counters[idx];

#define DEVICE_TO_HOST64(xyzzy) ctr->xyzzy = dtoh64(ctr->xyzzy), \
	allc[rec->linkid].xyzzy += ctr->xyzzy;
#define DEVICE_TO_HOST32(xyzzy) ctr->xyzzy = dtoh32(ctr->xyzzy), \
	allc[rec->linkid].xyzzy += ctr->xyzzy;
			DEVICE_TO_HOST64(rxbyte);
			DEVICE_TO_HOST64(rxphyrate);
			DEVICE_TO_HOST32(rxampdu);
			DEVICE_TO_HOST32(rxmpdu);
			DEVICE_TO_HOST32(rxholes);
			DEVICE_TO_HOST32(rxdup);
			DEVICE_TO_HOST32(rxoow);
			DEVICE_TO_HOST32(rxretried);
			DEVICE_TO_HOST32(rxbw);
			DEVICE_TO_HOST32(rxnss);
			DEVICE_TO_HOST32(rxmcs);
			DEVICE_TO_HOST32(rxmpdu_ofdma);
			DEVICE_TO_HOST32(rxtones);
			DEVICE_TO_HOST32(rxmpdu_mmu);
#undef DEVICE_TO_HOST32
#undef DEVICE_TO_HOST64
		}
	}

	memset(&zeroc, 0, sizeof(zeroc));
	for (linkid = 0; linkid < SCB_RX_REPORT_LINKID_MAX; linkid++) {
		bool linkid_first_time_header = TRUE;
		rec = data->structure_record;
		nrec = (uint8 *)rec;

		for (argn = 0; argn < data->structure_count; ++argn) {
			bool sta_first_time_header = TRUE;
			float bw = 0, nss = 0, speed = 0;
			float phyrate = 0, mcs = 0, tones = 0;
			float ratio_air = 0, ratio_ofdma = 0, ratio_mmu = 0;

			rec = (iov_rx_report_record_t *)nrec;
			tid_count = bcm_bitcount((uint8*) &rec->tid_report_mask, 1);
			nrec += ((int32)sizeof(iov_rx_report_record_t) +
					(tid_count - 1) * data->length_struct_counters);

			if (rec->linkid != linkid) continue;
			if (mac_only && memcmp(&rec->station_address, &ea, ETHER_ADDR_LEN))
				continue;

			idx = 0;
			for (tid = 0; tid < NUMPRIO; tid++) {
				/* Only consider valid tid */
				if (!(rec->tid_monitor_mask & (1<<tid))) continue;

				/* Select reported tid or fake zero'ed data */
				if (!(rec->tid_report_mask & (1<<tid))) {
					ctr = &zeroc;
				} else {
					ctr = &rec->station_counters[idx++];
				}

				/* Optionnal skip tid with no activity */
				if (skip_idle && (ctr->rxmpdu == 0)) continue;

				if (sta_first_time_header) {
					if ((linkid > 0) && linkid_first_time_header) {
						char st_wl[10];

						if (rec->bsscfg_unit) {
							snprintf(st_wl, sizeof(st_wl),
								"wl%u.%u", rec->wlc_unit,
								rec->bsscfg_unit);
						} else {
							snprintf(st_wl, sizeof(st_wl),
								"wl%u", rec->wlc_unit);
						}

						printf("\n    --------  Link %d (%s)\n",
							linkid, st_wl);
						linkid_first_time_header = FALSE;
					}
#ifdef WLU_ALIAS
					printf("%17s (%3ddBm)%c",
						wl_alias_name(wlu_alias, &rec->station_address),
						rec->rssi, sep);
#else /* WLU_ALIAS */
					printf("%17s (%3ddBm)%c",
						wl_ether_etoa(&rec->station_address),
						rec->rssi, sep);
#endif /* WLU_ALIAS */
					sta_first_time_header = FALSE;
				} else {
					printf("                          %c", sep);
				}

				switch (display_mode) {
				case DISPLAY_RAW:
					printf("%7u %8u %8u %8u %8llu "
						"%8llu %8u %8u "
						"%7u %8u %8u "
						"%8u %8u %8u "
						"%8u %8u %8u\n",
						tid, linkid, ctr->rxampdu, ctr->rxmpdu, ctr->rxbyte,
						ctr->rxphyrate, ctr->rxholes, ctr->rxdup,
						ctr->rxoow, ctr->rxretried, ctr->rxbw,
						ctr->rxmcs, ctr->rxnss, ctr->rxmpdu_mmu,
						ctr->rxmpdu_ofdma, ctr->rxtones, rec->time_delta);
					break;
				case DISPLAY_COOKED:
					if (ctr->rxmpdu) {
						bw = ctr->rxbw/ctr->rxmpdu;
						phyrate = (ctr->rxphyrate/1000.0)/ctr->rxmpdu;
						mcs = ctr->rxmcs*1.0/ctr->rxmpdu;
						nss = ctr->rxnss*1.0/ctr->rxmpdu;
						ratio_ofdma = ctr->rxmpdu_ofdma * 100.0 /
							ctr->rxmpdu;
						ratio_mmu = ctr->rxmpdu_mmu * 100.0 / ctr->rxmpdu;

						if (rec->time_delta) {
							speed = (ctr->rxbyte*8.0) / rec->time_delta;
							ratio_air = speed * 100.0 / phyrate;
						}

						if (ctr->rxmpdu_ofdma) {
							tones = ctr->rxtones * 1.0 /
								ctr->rxmpdu_ofdma;
						}
					}

					wl_float_to_string_rounding(st_nss, nss, ctr->rxmpdu);
					wl_float_to_string_rounding(st_mcs, mcs, ctr->rxmpdu);
					wl_float_to_string_rounding(st_bw, bw, ctr->rxmpdu);
					wl_float_to_string_rounding(st_tones, tones, ctr->rxmpdu);

					if (linkid == 0) {
						printf("%3d%c%7d%c%8d%c"
							"%10.1f%c%10.1f%c"
							"%s%c%s%c%s%c"
							"%5d%c%5d%c%5d%c%6d%c"
							"%5.0f%%%c%5.0f%%%c"
							"%6s%c%5.0f%%\n",
							tid, sep, ctr->rxampdu, sep, ctr->rxmpdu,
							sep, speed, sep, phyrate, sep,
							st_bw, sep, st_mcs, sep, st_nss, sep,
							ctr->rxoow, sep, ctr->rxholes, sep,
							ctr->rxdup, sep, ctr->rxretried, sep,
							ratio_mmu, sep, ratio_ofdma, sep,
							st_tones, sep, ratio_air);
					} else {
						printf("%3d%c%7d%c%8d%c"
							"%10.1f%c%10.1f%c"
							"%s%c%s%c%s%c"
							"%5c%c%5c%c%5c%c%6d%c"
							"%5.0f%%%c%5.0f%%%c"
							"%6s%c%5.0f%%\n",
							tid, sep, ctr->rxampdu, sep, ctr->rxmpdu,
							sep, speed, sep, phyrate, sep,
							st_bw, sep, st_mcs, sep, st_nss, sep,
							'-', sep, '-', sep,
							'-', sep, ctr->rxretried, sep,
							ratio_mmu, sep, ratio_ofdma, sep,
							st_tones, sep, ratio_air);
					}
					break;
				}
			}
		}

		/* Add total summary */
		if (rec && display_overall && (display_mode == DISPLAY_COOKED)) {
			ctr = &allc[linkid];

			if (ctr->rxmpdu) {
				float speed = 0;

				if (rec->time_delta) {
					speed = (ctr->rxbyte*8.0) / rec->time_delta;
				}

				printf("                 (overall)%c", sep);
				printf("%3c%c%7d%c%8d%c"
					"%10.1f%c%10c%c%5c%c%5c%c%5c%c"
					"%5c%c%5c%c%5c%c%6c%c"
					"%5c%c%6c%c%7c%c%5c\n",
					'-', sep, ctr->rxampdu, sep, ctr->rxmpdu, sep,
					speed, sep, '-', sep, '-', sep, '-', sep, '-', sep,
					'-', sep, '-', sep,
					'-', sep, '-', sep,
					'-', sep, '-', sep, '-', sep, '-');
			}
		}
	}

	return BCME_OK;
}

#if defined(__GNUC__) && (__GNUC__ > 10 || (__GNUC__ == 10 && __GNUC_MINOR__ >= 3))
#pragma GCC diagnostic pop
#endif

/* 11ax subcarrier spacing  78.125 KHz */
#define SUBCARRIER_SPACING_11AX		0.078125
static void
wl_print_rx_stats(iov_txrx_summary_scb_counters_t *ctr)
{
	char sep = ' ';
	float bw = 0, bw_cnt_su = 0, bw_cnt_mu = 0, bw_avg = 0;
	float bw_ratio = 0, phyrate = 0, tones = 0, tried = 0;
	float mbps_capacity = 0, mbps_percieved = 0, psr = 0;

	if (ctr->rx.mpdu) {
		bw = ctr->rx.bw/ctr->rx.mpdu;
	}

	if (ctr->rx.mpdu_ofdma) {
		tones = ctr->rx.tones * 1.0 / ctr->rx.mpdu_ofdma;
	}

	if (bw > 0) {
		/* Reported phyrate is decreased by MU RU rx
		 * so the SU capacity needs to be recovered.
		 * It's not perfect because RU tone count
		 * does not scale linearly with bandwidth.
		 * The 5% is to roughly account for that.
		 */

		bw_cnt_su = bw * (ctr->rx.mpdu - ctr->rx.mpdu_ofdma);
		bw_cnt_mu = tones * SUBCARRIER_SPACING_11AX *
			1.05 * ctr->rx.mpdu_ofdma;
		bw_avg = (bw_cnt_su + bw_cnt_mu) / ctr->rx.mpdu;
		bw_ratio = bw_avg / bw;
	}
	tried = ctr->rx.mpdu + ctr->rx.retried;
	if (ctr->rx.mpdu) {
		phyrate = (ctr->rx.phyrate/1000.0)/ctr->rx.mpdu;
	}
	if (bw_ratio > 0) {
		mbps_capacity = phyrate/bw_ratio;
	}
	mbps_percieved = phyrate;
	if (ctr->rx.mpdu) {
		psr = ctr->rx.mpdu/tried;
	}

	printf("\n%18s", "Rx:");
	printf("%10.0f%c%13.1f%c%14.1f%c"
		"%4.2f\n",
		tried, sep, mbps_capacity, sep, mbps_percieved, sep,
		psr);
}

static inline unsigned long
wl_sta_arr_sub(float *arr, size_t arr_len, float budget)
{
	unsigned long sub;
	size_t i;
	for (i = 0; i < arr_len; i++) {
		sub = arr[i] > budget ? budget : arr[i];
		arr[i] -= sub;
		budget -= sub;
	}
	return budget;
}

static void
wl_print_tx_stats(iov_txrx_summary_scb_counters_t *ctr)
{
	char sep = ' ';
	float mbps;
	float sum_nss = 0;
	float tones = 0;
	float bw;
	float bw_cnt_su, bw_cnt_mu;
	float bw_avg, bw_ratio = 0;
	float acked = 0, retry = 0;
	float mumimo = 0, muofdma = 0;
	float tried = 0, mbps_capacity = 0, mbps_perceived = 0, psr = 0;
	float sum_nss_su = 0, max_nss = 0, avg_nss = 0, nss_ratio = 0, avg_nss_su = 0;
	float nss[4];

	mbps = ctr->tx.phyrate/1000.0;
	bw = ctr->tx.bw;
	acked = ctr->tx.mpdu;
	retry = ctr->tx.retried;
	mumimo = ctr->tx.mpdu_mumimo;
	muofdma = ctr->tx.mpdu_ofdma;
	tones = ctr->tx.tones;
	nss[0] = ctr->tx.nss[0];
	nss[1] = ctr->tx.nss[1];
	nss[2] = ctr->tx.nss[2];
	nss[3] = ctr->tx.nss[3];

	sum_nss = nss[0] + nss[1] + nss[2] + nss[3];

	bw /= ((sum_nss > 0) ? sum_nss : acked);

	if (muofdma > 0) {
		tones = tones;
		tones /= muofdma;
	}

	if (sum_nss > mumimo)
		sum_nss_su = sum_nss - mumimo;

	max_nss = (nss[3] > 0) ? 4 :
		(nss[2] > 0) ? 3 :
		(nss[1] > 0) ? 2 :
		(nss[0] > 0) ? 1 : 0;

	if (sum_nss > 0) {
		avg_nss = (1 * nss[0]) +
			(2 * nss[1]) +
			(3 * nss[2]) +
			(4 * nss[3]);
		avg_nss /= sum_nss;
	}

	if (max_nss > 0)
		nss_ratio = avg_nss / max_nss;

	if (sum_nss_su > 0) {
		wl_sta_arr_sub(nss, ARRAY_SIZE(nss), mumimo);

		avg_nss_su = (1 * nss[0]) +
			(2 * nss[1]) +
			(3 * nss[2]) +
			(4 * nss[3]);
		avg_nss_su /= sum_nss_su;
	}

	tried = acked + retry;

	if (tried > 0) {
		/* The reported phyrate does not factor in MU-OFDMA
		 * tx RU reduction, but does implicitly have its nss
		 * constituent reduced by MU-MIMO tx. Therefore both
		 * capacity and perceived values need to be
		 * recovered.
		 *
		 * Capacity recovery assumes MU-MIMO will be
		 * exclusively responsible for nss
		 * degradation prioritizing nss=1 and up
		 * and therefore will result over-reported
		 * phyrates.
		 *
		 * Perceived recovery will under-report phyrates
		 * because RU tone do not scale linearly with BW.
		 */

		mbps /= tried;
		mbps_capacity = mbps;
		if (max_nss > 0 && nss_ratio > 0 && avg_nss_su > 0) {
			mbps_capacity /= nss_ratio;
			mbps_capacity *= avg_nss_su;
			mbps_capacity /= max_nss;
		}

		mbps_perceived = mbps;
		if (bw > 0) {
			bw_cnt_su = bw * (((sum_nss > 0) ? sum_nss : acked) - muofdma);
			bw_cnt_mu = tones * SUBCARRIER_SPACING_11AX *
				1.05 * muofdma;
			bw_avg = (bw_cnt_su + bw_cnt_mu) / ((sum_nss > 0) ? sum_nss: acked);
			bw_ratio = bw_avg / bw;
			mbps_perceived *= bw_ratio;
		}

		psr = acked;
		psr /= tried;
	}
	printf("\n%18s", "Tx:");
	printf("%10.0f%c%13.1f%c%14.1f%c"
		"%4.2f",
		tried, sep, mbps_capacity, sep, mbps_perceived, sep,
		psr);
}

#if defined(__GNUC__) && (__GNUC__ > 10 || (__GNUC__ == 10 && __GNUC_MINOR__ >= 3))
#pragma GCC diagnostic push  // requires GCC 10.3
#pragma GCC diagnostic ignored "-Waddress-of-packed-member"
#endif
static void
wl_scb_txrx_summary_calculate(iov_txrx_summary_counters_t *s, txrx_summary_calculate_t *d,
	uint32 delta_time, bool is_tx, bool is_percent)
{
	/* Clear destination */
	memset(d, 0, sizeof(*d));

	/* Convert to Mbps */
	d->phyrate = s->phyrate/1000.0;

	d->tones = s->tones;

	if (is_tx) {
		d->airtime = s->airtime/1000.0;
	}

	if (s->mpdu > 0) {
		d->phyrate /= (float)s->mpdu;
		d->bw = s->bw / (float)s->mpdu;
	}

	if (s->mpdu_ofdma > 0) {
		d->tones /= (float)s->mpdu_ofdma;
	}

	if (delta_time) {
		d->throughput = (s->bytes*8.0) / delta_time;
	}

	if (!is_tx && (s->phyrate > 0)) {
		d->airtime = (d->throughput / d->phyrate) * delta_time / 1000.0;
	}

	if (is_percent && s->mpdu) {
		if (is_tx) {
			if (delta_time) {
				d->airtime_p = (((float)s->airtime) / delta_time) * 100.0;
			}
			if (s->attempted) {
				d->succ_p = ((float)s->mpdu / (float)s->attempted) * 100.0;
			}
		}

		if (s->attempted) {
			d->retried_p = ((float)s->retried / (float)s->attempted) * 100.0;
		}

		d->su_p = ((float)s->mpdu_su / (float)s->mpdu) * 100.0;
		d->mumimo_p = ((float)s->mpdu_mumimo / (float)s->mpdu) * 100.0;
		d->ofdma_p = ((float)s->mpdu_ofdma / (float)s->mpdu) * 100.0;
		d->nss1_p = ((float)s->nss[0] / (float)s->mpdu) * 100.0;
		d->nss2_p = ((float)s->nss[1] / (float)s->mpdu) * 100.0;
		d->nss3_p = ((float)s->nss[2] / (float)s->mpdu) * 100.0;
		d->nss4_p = ((float)s->nss[3] / (float)s->mpdu) * 100.0;

		if (!is_tx && (s->phyrate > 0)) {
			d->airtime_p = (d->throughput / d->phyrate) * 100.0;
		}
	}
}

static int
wl_scb_txrx_summary(void *wl, cmd_t *cmd, char **argv)
{
	int err;
	bool mac_only = FALSE;
	struct ether_addr ea;
	int argn;
	enum { DISPLAY_COOKED,
		DISPLAY_RAW,
		DISPLAY_COOKED_PLUME,
		DISPLAY_COOKED_PERCENT
	} display_mode = DISPLAY_COOKED;
	iov_txrx_summary_struct_t *data = (iov_txrx_summary_struct_t *)buf;
	char sep = ' ';

	UNUSED_PARAMETER(cmd);	/* cmd->name should match argv[0] ? */

	if (!argv[0]) {
		fprintf(stderr, "%s: argv[0] missing\n", __FUNCTION__);
		return BCME_BADARG;
	}

	memset(&ea, 0, ETHER_ADDR_LEN);

	for (argn = 1; argv[argn]; ++argn) {
		if (!strncmp(argv[argn], "-sta", sizeof("-sta"))) {
			/* Only display given station */
			if (!wl_ether_atoe(argv[++argn], &ea)) {
				fprintf(stderr, "-sta: invalid mac addr: %s\n", argv[argn]);
			} else {
				mac_only = TRUE;
			}
		} else if (!strncmp(argv[argn], "-raw", sizeof("-raw"))) {
			/* Display raw counters */
			display_mode = DISPLAY_RAW;
		} else if (!strncmp(argv[argn], "-p", sizeof("-p"))) {
			/* Display Plume counters */
			display_mode = DISPLAY_COOKED_PLUME;
		} else if (!strncmp(argv[argn], "-%", sizeof("-%"))) {
			/* Display counters with percentage */
			display_mode = DISPLAY_COOKED_PERCENT;
		} else if (!strncmp(argv[argn], "-help", sizeof("-help")) ||
			!strncmp(argv[argn], "-h", sizeof("-h"))) {
			/* Display usage, do not complain about unknown option. */
			return BCME_USAGE_ERROR;
		} else {
			fprintf(stderr, "%s: unknown option: %s\n", argv[0], argv[argn]);
			return BCME_USAGE_ERROR;
		}
	}

	err = wlu_iovar_getbuf(wl, argv[0], &ea,
		sizeof(struct ether_addr), buf, WLC_IOCTL_MAXLEN);
	if (err) {
		return err;
	}

	data->structure_version = dtoh16(data->structure_version);
	data->structure_count = dtoh16(data->structure_count);

	if (data->structure_count > WLU_MAXSCB) {
		printf("err = %d data->structure_count %d is not in range [MAX %d]\n",
			BCME_RANGE, data->structure_count, WLU_MAXSCB);
		return BCME_RANGE;
	}

	if (data->structure_count == 0) {
		printf("No stations are currently associated.\n");
		return BCME_OK;
	}

	if (data->structure_version != SCB_TXRX_SUMMARY_STRUCT_VERSION) {
		fprintf(stderr, "------wlu / wl driver mismatch, expect V%d format, got %d.\n",
			SCB_TXRX_SUMMARY_STRUCT_VERSION, data->structure_version);
		return BCME_IOCTL_ERROR;
	}

	data->sizeof_iov_txrx_summary_record_t = dtoh16(data->sizeof_iov_txrx_summary_record_t);
	data->sizeof_iov_txrx_summary_scb_counters_t =
		dtoh16(data->sizeof_iov_txrx_summary_scb_counters_t);

	if (data->sizeof_iov_txrx_summary_record_t != sizeof(iov_txrx_summary_record_t)) {
		printf("warning: sizeof_iov_txrx_summary_record_t is %u bytes, expected %u\n",
			data->sizeof_iov_txrx_summary_record_t,
			(uint32)sizeof(iov_txrx_summary_record_t));
		return BCME_VERSION;
	}

	if (data->sizeof_iov_txrx_summary_scb_counters_t !=
		sizeof(iov_txrx_summary_scb_counters_t)) {
		printf("warning: sizeof_iov_txrx_summary_scb_counters_t is %u bytes, expected %u\n",
			data->sizeof_iov_txrx_summary_scb_counters_t,
			(uint32)sizeof(iov_txrx_summary_scb_counters_t));
	}

	/* Display Column headers - mac address always, then, depending on display mode */
	if (display_mode == DISPLAY_COOKED) {
		printf("                    -----  speed  -----  --------  pkt  -------"
			"   -------  type  -------   --  misc  --   ----------  nss  ------------"
			"  -- Air --\n");
	} else if (display_mode == DISPLAY_COOKED_PERCENT) {
		printf("                    -----  speed  -----   ---  pkt  ---"
			"   -------  type  -------   --  misc  --   --------  nss  ----------"
			"  -- Air --\n");
	}
	printf("%17s%c", "Station Address", sep);
	switch (display_mode) {
	case DISPLAY_RAW:
		printf("%14s %12s %12s %12s %12s "
			"%12s %12s %12s %12s "
			"%12s %28s %10s\n",
			"MainRate(Kbps)", "Data(Bytes)", "mpdu_attmpd", "mpdu_succ", "retried",
			"su", "mumimo", "muofdma", "tones(RU)",
			"bw(MHz)", "nss:    1/    2/    3/    4/", "Air use (us)");
		break;
	case DISPLAY_COOKED:
		printf("%10s %10s %7s %7s %7s "
			"%8s %7s %7s "
			"%7s %6s "
			"%7s %7s %7s %7s %10s\n",
			"PHY Mbps", "Data Mbps", "attmpd", "succ", "retried",
			"su", "mumimo", "muofdma",
			"tones", "bw MHz",
			"1/", "2/", "3/", "4/",
			"use (ms)");
		break;
	case DISPLAY_COOKED_PLUME:
		printf("%10s%c%13s%c%14s%c%4s\n",
			"Tried", sep, "MbpsCapacity", sep, "MbpsPerceived", sep, "Psr");
		break;
	case DISPLAY_COOKED_PERCENT:
		printf("%10s %10s %7s %7s "
			"%8s %7s %7s "
			"%7s %6s "
			"%6s %6s %6s %6s "
			"%10s\n",
			"PHY Mbps", "Data Mbps", "succ", "retried",
			"su", "mumimo", "muofdma",
			"tones", "bw MHz",
			"1/", "2/", "3/", "4/",
			"use (%)");
		break;
	}

	for (argn = 0; argn < data->structure_count; ++argn) {
		iov_txrx_summary_record_t *rec;
		iov_txrx_summary_scb_counters_t *ctr;
		rec = &data->structure_record[argn];
		ctr = &rec->station_counters;

		if (mac_only && memcmp(&rec->station_address, &ea, ETHER_ADDR_LEN)) {
			continue;
		}
#ifdef WLU_ALIAS
		printf("%-17s%c(over %5.1fms)", wl_alias_name(wlu_alias, &rec->station_address),
			sep, (rec->time_delta/1000.0));
#else /* WLU_ALIAS */
		printf("%17s%c(over %5.1fms)", wl_ether_etoa(&rec->station_address), sep,
			(rec->time_delta/1000.0));
#endif /* WLU_ALIAS */

		switch (display_mode) {
		case DISPLAY_RAW:
			printf("\n%18s", "Tx:");
			printf("%12llu %12llu %12u %12u %12u "
				"%12u %12u %12u "
				"%12u %12u %10u %5u "
				"%5u %5u %10u",
				ctr->tx.phyrate, ctr->tx.bytes, ctr->tx.attempted, ctr->tx.mpdu,
				ctr->tx.retried, ctr->tx.mpdu_su, ctr->tx.mpdu_mumimo,
				ctr->tx.mpdu_ofdma, ctr->tx.tones, ctr->tx.bw, ctr->tx.nss[0],
				ctr->tx.nss[1],	ctr->tx.nss[2], ctr->tx.nss[3], ctr->tx.airtime);
			printf("\n%18s", "Rx:");
			printf("%12llu %12llu %12c %12u %12u "
				"%12u %12u %12u "
				"%12u %12u %10u %5u "
				"%5u %5u %10u\n",
				ctr->rx.phyrate, ctr->rx.bytes, '-', ctr->rx.mpdu, ctr->rx.retried,
				ctr->rx.mpdu_su, ctr->rx.mpdu_mumimo, ctr->rx.mpdu_ofdma,
				ctr->rx.tones, ctr->rx.bw, ctr->rx.nss[0], ctr->rx.nss[1],
				ctr->rx.nss[2], ctr->rx.nss[3], ctr->rx.airtime);
			break;
		case DISPLAY_COOKED:
			{
			txrx_summary_calculate_t tx;
			txrx_summary_calculate_t rx;

			wl_scb_txrx_summary_calculate(&ctr->tx, &tx, rec->time_delta, TRUE, FALSE);
			wl_scb_txrx_summary_calculate(&ctr->rx, &rx, rec->time_delta, FALSE, FALSE);

			printf("\n%18s", "Tx:");
			printf("%10.1f %10.1f "
				"%7u %7u %7u "
				"%8u %7u %7u "
				"%7.1f %6.1f "
				"%6u %7u %7u %7u %10.1f",
				tx.phyrate, tx.throughput,
				ctr->tx.attempted, ctr->tx.mpdu, ctr->tx.retried,
				ctr->tx.mpdu_su, ctr->tx.mpdu_mumimo, ctr->tx.mpdu_ofdma,
				tx.tones, tx.bw,
				ctr->tx.nss[0], ctr->tx.nss[1], ctr->tx.nss[2], ctr->tx.nss[3],
				tx.airtime);
			printf("\n%18s", "Rx:");
			printf("%10.1f %10.1f "
				"%7c %7u %7u "
				"%8u %7u %7u "
				"%7.1f %6.1f "
				"%6u %7u %7u %7u %10.1f",
				rx.phyrate, rx.throughput,
				'-', ctr->rx.mpdu, ctr->rx.retried,
				ctr->rx.mpdu_su, ctr->rx.mpdu_mumimo, ctr->rx.mpdu_ofdma,
				rx.tones, rx.bw,
				ctr->rx.nss[0], ctr->rx.nss[1], ctr->rx.nss[2], ctr->rx.nss[3],
				rx.airtime);
			printf("\n");
			}
			break;
		case DISPLAY_COOKED_PLUME:
			{
				wl_print_tx_stats(ctr);
				wl_print_rx_stats(ctr);

				break;
			}
		case DISPLAY_COOKED_PERCENT:
			{
			txrx_summary_calculate_t tx;
			txrx_summary_calculate_t rx;

			wl_scb_txrx_summary_calculate(&ctr->tx, &tx, rec->time_delta, TRUE, TRUE);
			wl_scb_txrx_summary_calculate(&ctr->rx, &rx, rec->time_delta, FALSE, TRUE);

			printf("\n%18s", "Tx:");
			printf("%10.1f %10.1f "
				"%7.1f%% %5.1f%% "
				"%8.1f%% %5.1f%% %5.1f%% "
				"%7.1f %6.1f "
				"%7.1f%% %5.1f%% %5.1f%% %5.1f%% "
				"%7.1f%%",
				tx.phyrate, tx.throughput,
				tx.succ_p, tx.retried_p,
				tx.su_p, tx.mumimo_p, tx.ofdma_p,
				tx.tones, tx.bw,
				tx.nss1_p, tx.nss2_p, tx.nss3_p, tx.nss4_p,
				tx.airtime);
			printf("\n%18s", "Rx:");
			printf("%10.1f %10.1f "
				"%7c %6.1f%% "
				"%8.1f%% %5.1f%% %5.1f%% "
				"%7.1f %6.1f "
				"%7.1f%% %5.1f%% %5.1f%% %5.1f%% "
				"%7.1f%%",
				rx.phyrate, rx.throughput,
				'-', rx.retried_p,
				rx.su_p, rx.mumimo_p, rx.ofdma_p,
				rx.tones, rx.bw,
				rx.nss1_p, rx.nss2_p, rx.nss3_p, rx.nss4_p,
				rx.airtime);
			printf("\n");
			}
		}
	}

	return BCME_OK;
}

#if defined(__GNUC__) && (__GNUC__ > 10 || (__GNUC__ == 10 && __GNUC_MINOR__ >= 3))
#pragma GCC diagnostic pop
#endif

static const char *chanswitch_reason[] = {
	FOREACH_CHANSW_REASON(GENERATE_STRING_IDX)
};

static int
wl_chanswitch_history(iov_chansw_struct_t *data, char *title, char sep)
{
	int i;
	uint32 diff;
	int total = 0;
	int nsamps = 0;
	iov_chansw_record_t *rec;
	uint us, ms, ts;
	char chanbuf[CHANSPEC_STR_LEN];
	char chanbuf1[CHANSPEC_STR_LEN];

	data->structure_version = dtoh16(data->structure_version);
	data->structure_size = dtoh16(data->structure_size);
	data->structure_count = dtoh16(data->structure_count);

	if (data->structure_version != CHANSWITCH_VERSION) {
		fprintf(stderr, "wlu / wl driver mismatch, expect V%d format, got %d.\n",
			CHANSWITCH_VERSION, data->structure_version);
		return BCME_IOCTL_ERROR;
	}

	if (data->structure_size != sizeof(iov_chansw_record_t)) {
		printf(" Received struct (size %u) doesn't match expectation (%u). Exiting\n",
			data->structure_size, (uint32)sizeof(iov_chansw_record_t));
		return BCME_IOCTL_ERROR;
	}

	printf(" %13s      Duration    timestamp     reason\n", title);

#define DEVICE_TO_HOST16(xyzzy) rec->xyzzy = dtoh16(rec->xyzzy)
#define DEVICE_TO_HOST32(xyzzy) rec->xyzzy = dtoh32(rec->xyzzy)

	for (i = 0; i < data->structure_count; i++) {
		rec = &data->structure_record[i];

		DEVICE_TO_HOST32(start);
		DEVICE_TO_HOST32(end);
		DEVICE_TO_HOST16(from);
		DEVICE_TO_HOST16(to);
		DEVICE_TO_HOST32(reason);

		diff = rec->end - rec->start;
		if (diff) {
			us = (diff % TSF_TICKS_PER_MS) * 1000 / TSF_TICKS_PER_MS;
			ms = diff / TSF_TICKS_PER_MS;
			total += diff;
			nsamps++;

			ts = rec->start / TSF_TICKS_PER_MS;

			printf("%-6s => %-6s%c"
				"    %2.2d.%03u%c %10u%c     %d (%s)%c\n",
				wf_chspec_ntoa(rec->from, chanbuf),
				wf_chspec_ntoa(rec->to, chanbuf1), sep,
				ms, us, sep, ts, sep,
				rec->reason, chanswitch_reason[rec->reason], sep);
		}
	}

#undef DEVICE_TO_HOST16
#undef DEVICE_TO_HOST32

	if (nsamps) {
		total /= nsamps;
		us = (total % TSF_TICKS_PER_MS) * 1000 / TSF_TICKS_PER_MS;
		ms = total / TSF_TICKS_PER_MS;
		printf("    Avg %d.%03u Millisecs, %d Samples\n\n",
			ms, us, nsamps);
	} else {
		printf("    -              -            -            -\n");
	}

	return BCME_OK;
}

static int
wl_chanswitch(void *wl, cmd_t *cmd, char **argv)
{
	int err = BCME_OK;
	iov_chansw_struct_t *data = (iov_chansw_struct_t *)buf;
	char sep = ' ';
	int argn;
	uint list[4];

	UNUSED_PARAMETER(cmd);	/* cmd->name should match argv[0] ? */

	if (!argv[0]) {
		fprintf(stderr, "%s: argv[0] missing\n", __FUNCTION__);
		err = BCME_BADARG;
		goto end;
	}

	for (argn = 1; argv[argn]; ++argn) {
		if (!strncmp(argv[argn], "-comma", sizeof("-comma"))) {	/* Comma separator */
			sep = ',';
		}
	}

	err = wlu_iovar_getbuf(wl, argv[0], NULL, 0, buf, WLC_IOCTL_MEDLEN);
	if (err) {
		goto end;
	}

	err = wl_chanswitch_history(data, argv[0], sep);
	if (err) {
		goto end;
	}

	/* Query if we are dualband */
	if ((err = wlu_get(wl, WLC_GET_BANDLIST, list, sizeof(list))) < 0) {
		goto end;
	}

	list[0] = dtoh32(list[0]);
	if (list[0] == 1) {
		goto end;
	}

	err = wlu_iovar_getbuf(wl, "bandswitch", NULL, 0, buf, WLC_IOCTL_MEDLEN);
	if (err) {
		goto end;
	}

	err = wl_chanswitch_history(data, "bandswitch", sep);

end:

	return err;
}

#ifdef WLU_ALIAS
static int
wl_alias(void *wl, cmd_t *cmd, char **argv)
{
	UNUSED_PARAMETER(wl);
	UNUSED_PARAMETER(cmd);

	argv++;

	if (!*argv) {
		uint ret = 0;

		if (wlu_alias && wlu_alias->enable) {
			ret = 1;
		}
		printf("%d\n", ret);
		return BCME_OK;
	} else {
		while (*argv) {
			if (!strncmp(*argv, "enable", sizeof("enable")) ||
				!strncmp(*argv, "1", sizeof("1"))) {
				argv++;
				wlu_alias = wl_alias_enable(wlu_alias, TRUE);
			} else if (!strncmp(*argv, "disable", sizeof("disable")) ||
				!strncmp(*argv, "0", sizeof("0"))) {
				argv++;
				wlu_alias = wl_alias_enable(wlu_alias, FALSE);
			} else if (!strncmp(*argv, "dump", sizeof("dump"))) {
				argv++;
				wl_alias_dump(wlu_alias);
			} else if (!strncmp(*argv, "save", sizeof("save"))) {
				argv++;
				wl_alias_save(wlu_alias);
			} else if (!strncmp(*argv, "rename", sizeof("rename"))) {
				struct ether_addr ea;
				argv++;

				if (!wl_ether_atoe(*argv, &ea)) {
					fprintf(stderr, "%s: invalid mac addr: %s\n",
						__FUNCTION__, *argv);
					return BCME_BADARG;
				}
				argv++;
				if (*argv) {
					wl_alias_rename(wlu_alias, &ea, *argv);
					wl_alias_save(wlu_alias);
					argv++;
				}
			} else {
				fprintf(stderr, "%s: invalid input: %s\n", __FUNCTION__, *argv);
				return BCME_BADARG;
			}
		}
	}

	return BCME_OK;
}
#endif /* WLU_ALIAS */
