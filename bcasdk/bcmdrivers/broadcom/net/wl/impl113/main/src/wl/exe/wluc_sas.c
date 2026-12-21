/*
 * wl sas command module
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
 * $Id: $
 */

#include <wlioctl.h>

#if defined(DONGLEBUILD)
#include <typedefs.h>
#include <osl.h>
#endif
#include <unistd.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <bcmlimits.h>
#include <bcmwifi_rspec.h>
#include "wlu_common.h"
#include "wlu.h"

static cmd_func_t wl_sas_antenna_index;
static cmd_func_t wl_sas_training;
static cmd_func_t wl_sas_training_results;

#define SAS_ENABLE_HELP_STR \
	"Enable or disable the smart antenna system (SAS).\n" \
	"Use 0 to disable, 1 to enable. SAS is disabled by default.\n" \
	"When SAS is disabled, packets are always sent with the default antenna index.\n"

#define SAS_DEFAULT_AI_HELP_STR \
	"Get or set the default smart antenna index.\n" \
	"\tUsage: wl sas_default_ai <ai>\n" \
	"\tThe antenna index range is [1, 65,534]. Set to 65,535 to unconfigure.\n"

#define SAS_RATESPEC_MASK_HELP_STR \
	"Get or set the default SAS ratespec mask. The mask dictates which fields in a\n" \
	" ratespec are significant when comparing to a transmit ratespec.\n" \
	"\tUsage: wl sas_ratespec_mask <mask>\n" \
	"\tA value of 0 reverts the ratespec mask to the default.\n"

#define SAS_TRACE_MASK_HELP_STR \
	"Get or set SAS debug trace flags.\n" \
	"\tUsage: wl sas_dbg <val>\n"

#define SAS_ANTENNA_INDEX_HELP_STR \
	"Get or set smart antenna assignments.\n" \
	"\tUsage: wl sas_antenna_index <client-mac-addr> -a <antenna-index> -e <subtype>\n" \
	"\tIf no subtype or antenna index is specified, the command prints all antenna index\n" \
	"\tthe given client.\n" \
	"\tclient-mac-addr, in xx:xx:xx:xx:xx:xx format, must match an associated client\n" \
	"\tThe antenna index range is [0, 65,534].\n"

#define SAS_TRAINING_HELP_STR \
	"Send a set of smart antenna training packets to a specific client at specified rate.\n" \
	"A rate is specified as a ratespec, in 32-bit hex format.\n" \
	"For example: 0x03000037(HExNSS2xMCS7)\n" \
	"\tUsage: wl sas_training <client-mac_addr> -a <antenna-index> -r <rate>\n" \
	"\t Options: -n <number of packets per rate>. Defaults to 10.\n" \
	"\t          -s <packet payload length>. Defaults to 0.\n"

#define SAS_TRAINING_RESULTS_HELP_STR \
	"Get the last training results.\n" \
	"\tUsage: wl sas_training_results <client-mac_addr>\n" \

#define SAS_GPIO_DATA_HELP_STR \
	"Get or set the value of the GPIO to be used for SAS data.\n" \
	"The value is specified as an integer. -1 indicated unset.\n" \
	"\tUsage: wl sas_gpio_data [val]\n"

#define SAS_GPIO_CLK_HELP_STR \
	"Get or set the value of the GPIO to be used for SAS clock.\n" \
	"The value is specified as an integer. -1 indicates unset.\n" \
	"\tUsage: wl sas_gpio_clk [val]\n"

#define SAS_GPIO_SELECT_HELP_STR \
	"Get or set the value of the GPIO to be used for SAS select.\n" \
	"The value is specified as an integer. -1 indicates unset.\n" \
	"\tUsage: wl sas_gpio_select [val]\n"

static cmd_t wl_sas_cmds[] = {
	{ "sas_enable", wl_varint, WLC_GET_VAR, WLC_SET_VAR, SAS_ENABLE_HELP_STR },
	{ "sas_default_ai", wl_varint, WLC_GET_VAR, WLC_SET_VAR, SAS_DEFAULT_AI_HELP_STR },
	{ "sas_ratespec_mask", wl_varint, WLC_GET_VAR, WLC_SET_VAR, SAS_RATESPEC_MASK_HELP_STR },
	{ "sas_dbg", wl_varint, WLC_GET_VAR, WLC_SET_VAR, SAS_TRACE_MASK_HELP_STR },
	{ "sas_antenna_index", wl_sas_antenna_index, WLC_GET_VAR, WLC_SET_VAR,
		SAS_ANTENNA_INDEX_HELP_STR },
	{ "sas_training", wl_sas_training, -1, WLC_SET_VAR, SAS_TRAINING_HELP_STR },
	{ "sas_training_results", wl_sas_training_results, WLC_GET_VAR, -1,
		SAS_TRAINING_RESULTS_HELP_STR },
	{ "sas_gpio_data", wl_varint, WLC_GET_VAR, WLC_SET_VAR, SAS_GPIO_DATA_HELP_STR },
	{ "sas_gpio_clk", wl_varint, WLC_GET_VAR, WLC_SET_VAR, SAS_GPIO_CLK_HELP_STR },
	{ "sas_gpio_select", wl_varint, WLC_GET_VAR, WLC_SET_VAR, SAS_GPIO_SELECT_HELP_STR },
	{ NULL, NULL, 0, 0, NULL }
};

static char *sas_buf;

/* module initialization */
void
wluc_sas_module_init(void)
{
	/* get the global buf */
	sas_buf = wl_get_buf();

	/* register SAS commands */
	wl_module_cmds_register(wl_sas_cmds);
}

static int
wl_sas_antenna_index(void *wl, cmd_t *cmd, char **argv)
{
	uint32 argc;      /* Number of command args, not including command name */
	uint32 next_arg;  /* Next argv index to process */
	int ret;
	uint32 max_len = htod32(WLC_IOCTL_MAXLEN - (ETHER_ADDR_LEN + 4));
	char macbuf[WLC_IOCTL_MAXLEN];
	struct maclist *maclist = (struct maclist *) macbuf;
	uint i, max_ea = 1;
	struct ether_addr *ea;
	sas_ai_config_t ai_cfg;
	sas_ai_config_t *ai_cfgp;
	uint16 subtype = 0xFFFF;
	uint16 ai = 0xFFFF;

	/* Count number of args not including command name. */
	for (argc = 0; argv[argc]; argc++);
	argc--;

	if (argc <= 1) {
		/* Get. */
		if (argc == 0) {
			/* If no MAC address specified, get the set of associated clients and print
			 * SAS configuration for each. */
			max_ea = WLC_MACLIST_IOCTL_MAX_ADDRS;
			maclist->count = htod32(max_ea);
			if ((ret = wlu_get(wl, WLC_GET_ASSOCLIST, macbuf, WLC_IOCTL_MAXLEN)) < 0) {
				printf("\nFailed to get list of associated clients.\n");
				return ret;
			}
			maclist->count = dtoh32(maclist->count);
		}
		else {
			/* MAC address specified */
			maclist->count = 1;
			if (!wl_ether_atoe(argv[1], (struct ether_addr*) maclist->ea)) {
				printf("\nERROR: Client Ethernet address %s is invalid.\n",
					argv[1]);
				return -1;
			}
		}

		bzero(&ai_cfg, sizeof(sas_ai_config_t));
		for (i = 0, ea = maclist->ea; (i < maclist->count) && (i < max_ea); i++, ea++) {
			eacopy(ea, &ai_cfg.client_addr);
			ret = wlu_iovar_getbuf(wl, cmd->name, (void*) &ai_cfg,
				sizeof(sas_ai_config_t), sas_buf, max_len);
			if (ret < 0) {
				printf("\nFailed to get SAS AI configuration for client %s. %d.\n",
				       wl_ether_etoa(&ai_cfg.client_addr), ret);
			}
			else {
				if (i == 0) {
					printf("\nSAS antenna configuration for client:");
					printf("\n%18s   %15s   %30s", "Mac Address",
						"Antenna Index", "Subtype with Default AI");
				}
				ai_cfgp = (sas_ai_config_t*) sas_buf;
				printf("\n%18s   %15u   %30u", wl_ether_etoa(&ai_cfgp->client_addr),
					dtoh16(ai_cfgp->specific_ai),
					dtoh16(ai_cfgp->default_ai_subtype));
				printf("\n");
			}
		}
	}
	else {
		/* Set. */
		ai_cfgp = (sas_ai_config_t*) sas_buf;
		ai_cfgp->version = SAS_AI_CONFIG_VER;
		ai_cfgp->reserved = 0;
		if (!wl_ether_atoe(argv[1], &ai_cfgp->client_addr)) {
			printf("\nERROR: Client Ethernet address %s is invalid.\n", argv[1]);
			return -1;
		}

		next_arg = 2;
		while (next_arg <= argc) {
			if (!strcmp(argv[next_arg], "-e")) {
				/* Subtype given */
				next_arg++;
				if (next_arg) {
					subtype = htod16((uint16) strtol(argv[next_arg], NULL, 0));
					next_arg++;
				}
			}
			else if (!strcmp(argv[next_arg], "-a")) {
				/* Get antenna index */
				next_arg++;
				if (argv[next_arg]) {
					ai = htod16((uint16) strtol(argv[next_arg], NULL, 0));
					next_arg++;
				}
			}
			else {
				printf("\nUse 'wl sas_antenna_index <addr> -a <ai> -e <type>'\n");
				return -1;
			}
		}

		/* Intentionally not validating the rate spec and AI here to enable
		 * negative testing of the driver code. */
		ai_cfgp->default_ai_subtype = subtype;
		ai_cfgp->specific_ai = ai;
		ret = wlu_iovar_set(wl, cmd->name, sas_buf, sizeof(sas_ai_config_t));
		if (ret < 0) {
			printf("\nFailed to set SAS antenna index for client %s, subtype %#x, "
				"AI %#x. Error %d.\n", argv[1], dtoh16(subtype), dtoh16(ai), ret);
			return -1;
		}
	}

	return 0;
}

static int wl_sas_training(void *wl, cmd_t *cmd, char **argv)
{
	int argc;
	int ret;
	uint32 buflen;
	const uint32 max_len = htod32(WLC_IOCTL_MAXLEN);
	uint32 rspec = 0;
	uint32 reported_rspec;
	uint16 ai = 65535;
	uint16 num_pkts = 10;
	uint16 pkt_len = 0;
	uint16 ready = 0;
	uint32 r;
	char *ptr;
	char *client_mac;
	uint16 tx_att, tx_rep, tx_retx, tx_noack;
	int8 rssi[WL_RSSI_ANT_MAX];
	sas_train_req_t *req;
	sas_train_report_t *report;
	sas_rate_report_t *rate_report;
	const uint32 sleep_time = 50000;    /* 50 millisecond */
	uint32 total_wait = 0;
	const uint32 max_wait = 500000;          /* 500 ms */
	bool training_done = FALSE;

	for (argc = 0; argv[argc]; argc++)
		;
	argc--;

	if (argc < 3) {
		printf("\nUse wl sas_training <mac-addr> -a <ai> -r <rspec> ...\n");
		return -1;
	}

	req = (sas_train_req_t*) sas_buf;
	req->version = SAS_TRAIN_REQUEST_VER;
	req->reserved = 0;

	if (!wl_ether_atoe(argv[1], &req->client_addr)) {
		printf("\nERROR: Client Ethernet address %s is invalid.\n", argv[1]);
		return -1;
	}
	client_mac = argv[1];
	argv += 2;

	while (*argv) {
		if (!strcmp(argv[0], "-a")) {
			argv++;
			if (argv[0]) {
				ai = htod16((uint16) strtol(argv[0], NULL, 0));
				argv++;
			}
		}
		else if (!strcmp(argv[0], "-s")) {
			argv++;
			if (argv[0]) {
				pkt_len = htod16((uint16) strtol(argv[0], NULL, 0));
				argv++;
			}
		}
		else if (!strcmp(argv[0], "-n")) {
			argv++;
			if (argv[0]) {
				num_pkts = htod16((uint16) strtol(argv[0], NULL, 0));
				argv++;
			}
		}
		else if (!strcmp(argv[0], "-r")) {
			argv++;
			if (argv[0]) {
				rspec = htod32((uint32) strtol(argv[0], &ptr, 0));
				argv++;
			}
		}
		else {
			printf("\nUnrecognized option.\n");
			return -1;
		}
	}

	req->ai = ai;
	req->num_pkts = num_pkts;
	req->payload_len = pkt_len;
	req->rspec = rspec;

	/* sas_train_req_t includes space for one rate */
	buflen = sizeof(sas_train_req_t);
	ret = wlu_iovar_set(wl, cmd->name, sas_buf, buflen);
	if (ret < 0) {
		printf("\nFailed to request SAS training. Error %d.\n", ret);
		return -1;
	}

	/* Retrieve results */
	while (!training_done && (total_wait < max_wait)) {
		/* Copy client ethernet address to buffer again */
		if (!wl_ether_atoe(client_mac, (struct ether_addr*) sas_buf)) {
			printf("\nERROR: Client Ethernet address %s is invalid.\n", client_mac);
			return -1;
		}

		/* Give driver some time to complete training */
		(void) usleep(sleep_time);
		total_wait += sleep_time;

		ret = wlu_iovar_getbuf(wl, "sas_training_results", sas_buf, ETHER_ADDR_LEN,
			sas_buf, max_len);
		if (ret < 0) {
			printf("\nFailed to get SAS training results for client %s. Error %d.\n",
			       client_mac, ret);
			return -1;
		}

		/* Parse reports */
		report = (sas_train_report_t*) sas_buf;
		if (report->version != SAS_TRAIN_REPORT_VER) {
			printf("\nSAS training results reported in ver %u, but expected ver %u.\n",
			       report->version, SAS_TRAIN_REPORT_VER);
			return -1;
		}

		/* Get last rate report */
		ready = dtoh16(report->ready);
		if (ready > 0) {
			rate_report = &report->rate_report;
			if (rate_report->tx_status_cnt >= rate_report->tx_attempts) {
				training_done = TRUE;
			}
		}
	}
	printf("\nSAS training results for client %s:", client_mac);
	printf("\n%-7s %-10s %-7s %-7s %-7s %-7s %-10s",
	       "AI", "Rate", "Tx Att", "Tx Rep", "Retx", "No ACK", "RSSI(dBm)");

	ai = dtoh16(report->ai);
	printf("\n%-#7x ", ai);
	rate_report = &report->rate_report;
	reported_rspec = dtoh32(rate_report->rspec);
	tx_att = dtoh16(rate_report->tx_attempts);
	tx_rep = dtoh16(rate_report->tx_status_cnt);
	tx_retx = dtoh16(rate_report->tx_retries);
	tx_noack = dtoh16(rate_report->tx_noack);
	for (r = 0; r < WL_RSSI_ANT_MAX; r++) {
		rssi[r] = rate_report->rssi[r];
	}
	printf("%-#10x %-7u %-7u %-7u %-7u ",
	       reported_rspec, tx_att, tx_rep, tx_retx, tx_noack);
	for (r = 0; r < WL_RSSI_ANT_MAX; r++)
		printf("%d ", rssi[r]);

	printf("\n");

	return 0;
}

static int wl_sas_training_results(void *wl, cmd_t *cmd, char **argv)
{
	int argc;
	int ret;
	const uint32 max_len = htod32(WLC_IOCTL_MAXLEN);
	uint32 reported_rspec;
	uint16 ai = 65535;
	uint16 ready = 0;
	uint32 r;
	char *client_mac;
	uint16 tx_att, tx_rep, tx_retx, tx_noack;
	int8 rssi[WL_RSSI_ANT_MAX];
	sas_train_report_t *report;
	sas_rate_report_t *rate_report;

	for (argc = 0; argv[argc]; argc++)
		;
	argc--;

	if (argc != 1) {
		printf("\nError. Use wl sas_training_results <client-mac-addr>\n");
		return -1;
	}

	client_mac = argv[1];

	if (!wl_ether_atoe(client_mac, (struct ether_addr*) sas_buf)) {
		printf("\nERROR: Client Ethernet address %s is invalid.\n", client_mac);
		return -1;
	}

	ret = wlu_iovar_getbuf(wl, cmd->name, (void*) sas_buf, ETHER_ADDR_LEN, sas_buf, max_len);

	if (ret < 0) {
		printf("\nFailed to get SAS training results for client %s. Error %d.\n",
		       client_mac, ret);
		return -1;
	}

	/* Parse reports */
	report = (sas_train_report_t*) sas_buf;
	if (report->version != SAS_TRAIN_REPORT_VER) {
		printf("\nSAS training results reported in version %u, but expected version %u.\n",
		       report->version, SAS_TRAIN_REPORT_VER);
		return -1;
	}

	ready = dtoh16(report->ready);
	if (ready == 0) {
		printf("\nSAS training results are not ready.\n");
		return -1;
	}

	printf("\nSAS training results for client %s:", client_mac);
	printf("\n%-7s %-10s %-7s %-7s %-7s %-7s %-10s",
	       "AI", "Rate", "Tx Att", "Tx Rep", "Retx", "No ACK", "RSSI(dBm)");

	ai = dtoh16(report->ai);
	printf("\n%-#7x ", ai);
	rate_report = &report->rate_report;
	reported_rspec = dtoh32(rate_report->rspec);
	tx_att = dtoh16(rate_report->tx_attempts);
	tx_rep = dtoh16(rate_report->tx_status_cnt);
	tx_retx = dtoh16(rate_report->tx_retries);
	tx_noack = dtoh16(rate_report->tx_noack);
	for (r = 0; r < WL_RSSI_ANT_MAX; r++) {
		rssi[r] = rate_report->rssi[r];
	}
	printf("%-#10x %-7u %-7u %-7u %-7u ",
	       reported_rspec, tx_att, tx_rep, tx_retx, tx_noack);
	for (r = 0; r < WL_RSSI_ANT_MAX; r++)
		printf("%d ", rssi[r]);

	printf("\n");

	return 0;
}
