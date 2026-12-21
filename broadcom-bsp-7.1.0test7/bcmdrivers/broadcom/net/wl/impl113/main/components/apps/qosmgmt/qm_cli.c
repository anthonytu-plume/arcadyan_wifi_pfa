/*
 * QoS Management - CLI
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
 * $Id: qm_cli.c $
 */

#include <getopt.h>
#include <poll.h>
#include <stdio.h>
#include <bcmstdlib_s.h>

#define QM_CLI_APP 1
#include "qm_utils.h"
#include "qm_main.h"
#include "qm_cli.h"
#include "qm_dscp.h"
#include "qm_dar.h"
#include "802.11wfa.h"

int qosmgmt_debug_level = QOSMGMT_DEFAULT_LEVEL;

#define QOSMGMT_TIMEOUT_SOCKET 10u

typedef struct qm_cli_cmd {
	char* cmd_name;
	qm_cli_cmd_type_t cmd_id;
} qm_cli_cmd_t;

/* All the CLI commands */
static qm_cli_cmd_t g_qm_cli_cmds[] = {
#ifdef BCM_QOSMGMT_MULTIAP
	{"smarthaul",		QM_CMD_CLI_SMART_HAUL},
#endif /* BCM_QOSMGMT_MULTIAP */
	{"llapi_add",		QM_CMD_CLI_LLAPI_ADD},
	{"llapi_del",		QM_CMD_CLI_LLAPI_DEL},
	{"policy_req_add",	QM_CMD_CLI_DSCP_POLICY_REQ_ADD},
	{"policy_req_del",	QM_CMD_CLI_DSCP_POLICY_REQ_DEL},
	{"policy_req_reset",	QM_CMD_CLI_DSCP_POLICY_REQ_RESET},
	{"reload",		QM_CMD_CLI_RELOAD},
	{"msglevel",		QM_CMD_CLI_MSGLEVEL},
	{"dump",		QM_CMD_CLI_DUMP},
	{"dar",			QM_CMD_CLI_DAR},
	{"user_cmd",         	QM_CMD_CLI_USER_CMD},
	{"testmode",		QM_CMD_CLI_TESTMODE},
	{"version",		QM_CMD_CLI_VERSION}
};

/* Long-option codes for DAR sub-command parameters (>= 256 to avoid char conflicts) */
#define OPT_DAR_SID			256
#define OPT_DAR_ROLE			257
#define OPT_DAR_MEASUREMENT_DURATION	258
#define OPT_DAR_NUMBER_OF_MEASUREMENTS	259
#define OPT_DAR_PARAM_PRESENCE_BITMAP	260
#define OPT_DAR_REPORT_TYPE		261
#define OPT_DAR_REPORT_GRANULARITY	262
#define OPT_DAR_REPORT_GRAN_BITMAP	263
#define OPT_DAR_LINK_GRANULARITY	264
#define OPT_DAR_LINK_GRAN_BITMAP	265
#define OPT_DAR_REQUEST_TYPE		266
#define OPT_DAR_THRESHOLDS		267

static struct option long_options[] = {
	{"command",			required_argument, 0, 'c'},
	{"mac",				required_argument, 0, 'a'},
	{"dir",				required_argument, 0, 'd'},
	{"tid",				required_argument, 0, 't'},
	{"minintrvl",			required_argument, 0, 'm'},
	{"maxintrvl",			required_argument, 0, 'x'},
	{"meanrate",			required_argument, 0, 'r'},
	{"src",				required_argument, 0, 'i'},
	{"string",			required_argument, 0, 'z'},
	{"subcmd",			required_argument, 0, 's'},
	{"subcmdarg",			required_argument, 0, 'p'},
	{"help",			no_argument, 0, 'h'},
	/* DAR sub-command long options */
	{"sid",				required_argument, 0, OPT_DAR_SID},
	{"role",			required_argument, 0, OPT_DAR_ROLE},
	{"measurement_duration",	required_argument, 0, OPT_DAR_MEASUREMENT_DURATION},
	{"number_of_measurements",	required_argument, 0, OPT_DAR_NUMBER_OF_MEASUREMENTS},
	{"parameter_presence_bitmap",	required_argument, 0, OPT_DAR_PARAM_PRESENCE_BITMAP},
	{"report_type",			required_argument, 0, OPT_DAR_REPORT_TYPE},
	{"report_granularity",		required_argument, 0, OPT_DAR_REPORT_GRANULARITY},
	{"report_granularity_bitmap",	required_argument, 0, OPT_DAR_REPORT_GRAN_BITMAP},
	{"link_granularity",		required_argument, 0, OPT_DAR_LINK_GRANULARITY},
	{"link_granularity_bitmap",	required_argument, 0, OPT_DAR_LINK_GRAN_BITMAP},
	{"request_type",		required_argument, 0, OPT_DAR_REQUEST_TYPE},
	{"thresholds",			required_argument, 0, OPT_DAR_THRESHOLDS},
	{0, 0, 0, 0}
};

typedef struct cmdargs {
	qm_cli_cmd_type_t	cmd;
	int		num_params;
	char		mac[ETHER_ADDR_LEN * 3];	/* sta mac */
	ll_api_dir_t	dir;	/* direction: DL */
	uint8		tid;	/* TID: 0 - 7 */
	uint32		min_servintrvl;	/* minimum service interval (msec) */
	uint32		max_servintrvl;	/* maximum service interval (msec) */
	uint32		mean_datarate;	/* mean datarate in kbps */
	ll_api_srcid_t	src_id;	/* Low Latency trigger source */
	char		*generic_arg;
	int		generic_arg_len;
	char		*subcmd;
	int		subcmd_len;
	/* DAR sub-command parameters */
	uint32		dar_sid;
	uint32		dar_role;
	uint32		dar_request_type;
	uint32		dar_measurement_duration;
	uint32		dar_number_of_measurements;
	uint32		dar_parameter_presence_bitmap;
	uint32		dar_report_type;
	uint32		dar_report_granularity;
	uint32		dar_report_granularity_bitmap;
	uint32		dar_link_granularity;
	uint32		dar_link_granularity_bitmap;
	uint32		dar_thresholds[QM_DAR_MAX_THRESHOLDS];
	uint32		dar_num_thresholds;
} cmdargs_t;

typedef struct {
	uint value;
	const char *string;
} qm_msg_t;

static qm_msg_t qm_emsgs[] = {
	{QOSMGMT_DEBUG_ERROR,		"error"},
	{QOSMGMT_DEBUG_WARNING,		"warning"},
	{QOSMGMT_DEBUG_INFO,		"info"},
	{QOSMGMT_DEBUG_DETAIL,		"detail"},
	{QOSMGMT_DEBUG_TRACE,		"trace"},
	{QOSMGMT_DEBUG_PRINT,		"print"},
	{QOSMGMT_DEBUG_PRPKT,		"prpkt"},
	{QOSMGMT_DEBUG_SH_TRACE,	"sh_trace"},
	{QOSMGMT_DEBUG_ASSERT,		"assert"}
};

static void
qm_usage()
{
	printf("usage: qm_cli <options> [ <value>]\n"
		"options are:\n"
		" -c, --command		Provide Command\n"
		" -a, --mac		Provide Mac Address. ex: aa:bb:cc:dd:ee:ff\n"
		" -s, --subcmd		Provide subcommand\n"
		"\n"
		"Commands are:\n"
		" version		Displays the version of qmd\n"
		" llapi_add		Add llapi through cli\n"
		" llapi_del		Del llapi through cli\n"
		" policy_req_add	dscp policy req add through cli\n"
		" policy_req_del	dscp policy req del through cli\n"
		" policy_req_reset	dscp policy req reset through cli\n"
		" reload		reload new nvram values through cli\n"
#ifdef BCM_QOSMGMT_MULTIAP
		" smarthaul		smarthaul command (ex. -c smarthaul -s linkset)\n"
#endif /* BCM_QOSMGMT_MULTIAP */
		" msglevel		Get/Set msglevel through cli\n"
		" dump			qosmgmt dump through cli\n"
		" user_cmd		Execute user provided command in /tmp/qmd-cmd\n"
		" testmode		Set testmode through cli\n"
		" dar			Dynamic Analytics Reporting command\n"
		"\n");
}

static void
qm_llapi_add_usage()
{
	printf("usage: qm_cli -c llapi_add -a <mac> -d <dir> -t <tid> [options]\n"
		"\n"
		"Required options:\n"
		" -a, --mac <mac>	STA MAC address (ex: 00:90:4c:12:34:56)\n"
		" -d, --dir <dir>	Direction: 1=DL, 2=UL\n"
		" -t, --tid <tid>	TID: 0-7\n"
		"\n"
		"Optional options:\n"
		" -m, --minintrvl <ms>	Min service interval in ms (5-50)\n"
		" -x, --maxintrvl <ms>	Max service interval in ms (5-50)\n"
		" -r, --meanrate <kbps>	Mean data rate in kbps (0-30720)\n"
		" -i, --src <id>	Source id: 0=HOST, 1=ASR/SCS\n"
		"\n"
		"Examples:\n"
		" qm_cli -c llapi_add -a 00:90:4c:12:34:56 -d 1 -t 7\n"
		" qm_cli -c llapi_add -a 00:90:4c:12:34:56 -d 1 -t 7 -m 20 -x 20 -r 20 -i 0\n"
		"\n");
}

static void
qm_llapi_del_usage()
{
	printf("usage: qm_cli -c llapi_del -a <mac> -d <dir> -t <tid> -i <src> [options]\n"
		"\n"
		"Required options:\n"
		" -a, --mac <mac>	STA MAC address (ex: 00:90:4c:12:34:56)\n"
		" -d, --dir <dir>	Direction: 1=DL, 2=UL\n"
		" -t, --tid <tid>	TID: 0-7\n"
		" -i, --src <id>	Source id: 0=HOST, 1=ASR/SCS\n"
		"\n"
		"Example:\n"
		" qm_cli -c llapi_del -a 00:90:4c:12:34:56 -d 1 -t 7 -i 0\n"
		"\n");
}

static void
qm_policy_req_add_usage()
{
	printf("usage: qm_cli -c policy_req_add -a <mac> -z <policy_id>\n"
		"\n"
		"Required options:\n"
		" -a, --mac <mac>		STA MAC address (ex: 00:90:4c:12:34:56)\n"
		" -z, --string <policy_id>	Policy ID string\n"
		"\n"
		"Example:\n"
		" qm_cli -c policy_req_add -a 00:90:4c:12:34:56 -z <policy id string>\n"
		"\n");
}

static void
qm_policy_req_del_usage()
{
	printf("usage: qm_cli -c policy_req_del -a <mac> -z <policy_id>\n"
		"\n"
		"Required options:\n"
		" -a, --mac <mac>		STA MAC address (ex: 00:90:4c:12:34:56)\n"
		" -z, --string <policy_id>	Policy ID string\n"
		"\n"
		"Example:\n"
		" qm_cli -c policy_req_del -a 00:90:4c:12:34:56 -z <policy id string>\n"
		"\n");
}

static void
qm_policy_req_reset_usage()
{
	printf("usage: qm_cli -c policy_req_reset -a <mac>\n"
		"\n"
		"Required options:\n"
		" -a, --mac <mac>		STA MAC address (ex: 00:90:4c:12:34:56)\n"
		"\n"
		"Example:\n"
		" qm_cli -c policy_req_reset -a 00:90:4c:12:34:56\n"
		"\n");
}

static void
qm_dump_usage()
{
	printf("usage: qm_cli -c dump\n"
		"\n"
		" Dumps qosmgmt internal state to stdout. No additional options.\n"
		"\n"
		"Example:\n"
		" qm_cli -c dump\n"
		"\n");
}

static void
qm_user_cmd_usage()
{
	printf("usage: qm_cli -c user_cmd\n"
		"\n"
		"  Run user provided command in /tmp/qmd-cmd file\n"
		"\n"
		"Example:\n"
		"  qm_cli -c user_cmd\n"
		"\n");
}

static void
qm_testmode_usage()
{
	printf("usage: qm_cli -c testmode -z <level>\n"
		"\n"
		"Required options:\n"
		" -z, --string <level>		Testmode level (integer)\n"
		"\n"
		"Example:\n"
		" qm_cli -c testmode -z 0\n"
		"\n");
}

static void
qm_msglevel_usage()
{
	printf("usage: qm_cli -c msglevel [-z <level>]\n"
		"\n"
		" With no options : get current msglevel\n"
		" -z, --string <level> : set msglevel (hex bitmask)\n"
		"\n"
		"Msglevel bits:\n"
		" 0x0001	QOSMGMT_DEBUG_ERROR\n"
		" 0x0002	QOSMGMT_DEBUG_WARNING\n"
		" 0x0004	QOSMGMT_DEBUG_INFO\n"
		" 0x0008	QOSMGMT_DEBUG_DETAIL\n"
		" 0x0010	QOSMGMT_DEBUG_TRACE\n"
		" 0x0020	QOSMGMT_DEBUG_PRINT\n"
		" 0x0040	QOSMGMT_DEBUG_PRPKT\n"
		" 0x0080	QOSMGMT_DEBUG_SH_TRACE\n"
		" 0x0100	QOSMGMT_DEBUG_ASSERT\n"
		"\n"
		"Examples:\n"
		" qm_cli -c msglevel\n"
		" qm_cli -c msglevel -z 0x016F\n"
		"\n");
}

static void
qm_dar_usage()
{
	printf("usage: qm_cli -c dar -s <subcmd> [options]\n"
		"\n"
		"Sub-commands:\n"
		" latency_stat				Request latency statistics measurement\n"
		" latency_report			Request latency report\n"
		" radio_stat				Request radio statistics measurement\n"
		" radio_report				Request radio report\n"
		"\n"
		"Options for 'latency_stat' and 'radio_stat':\n"
		" --sid=<val>				STA/stream ID\n"
		" --role=<val>				Role (0=Initiator, 1=Responder)\n"
		" --request_type=<val>			Request type (0=Add, 1=Remove)\n"
		" --measurement_duration=<val>		Measurement duration in ms\n"
		" --number_of_measurements=<val>	Number of measurements\n"
		" --parameter_presence_bitmap=<val>	Parameter presence bitmap\n"
		" --report_type=<val>			Report type\n"
		" --report_granularity=<val>		Report granularity\n"
		" --report_granularity_bitmap=<val>	Report granularity bitmap\n"
		" --link_granularity=<val>		Link granularity\n"
		" --link_granularity_bitmap=<val>	Link granularity bitmap\n"
		" --thresholds=<val>			Thresholds (Thresholds=tid * links)\n"
		"\n"
		"Options for 'latency_report' and 'radio_report':\n"
		" --sid=<val>				STA/stream ID\n"
		"\n"
		"Examples:\n"
		" qm_cli -c dar -a 00:90:4c:12:34:56 -s latency_stat --sid=1 --role=0"
		" --measurement_duration=3000 --number_of_measurements=10"
		" --parameter_presence_bitmap=0x0 --report_type=0x00"
		" --report_granularity=0x01 --report_granularity_bitmap=0x00e0"
		" --link_granularity=0x0 --link_granularity_bitmap=0x00\n"
		" qm_cli -c dar -a 00:90:4c:12:34:56 -s latency_report --sid=1\n"
		" qm_cli -c dar -a 00:90:4c:12:34:56 -s radio_stat --sid=2 --role=0"
		" --measurement_duration=3000 --number_of_measurements=10"
		" --parameter_presence_bitmap=0x04 --report_granularity=0x01"
		" --report_granularity_bitmap=0x00e0 --link_granularity=0x0"
		" --link_granularity_bitmap=0x00 --thresholds=3 1 1 1\n"
		" qm_cli -c dar -a 00:90:4c:12:34:56 -s radio_report --sid=2\n"
		"\n");
}

/* Gets the CLI command ID from the command name */
qm_cli_cmd_type_t
qm_get_cli_command_id(const char *cmd)
{
	int i;
	qm_cli_cmd_type_t ret_id = -1;

	for (i = 0; i < ARRAYSIZE(g_qm_cli_cmds); i++) {
		if (strcasecmp(cmd, g_qm_cli_cmds[i].cmd_name) == 0) {
			ret_id = g_qm_cli_cmds[i].cmd_id;
			goto end;
		}
	}

end:
	return ret_id;
}

static void
qm_print_usage(qm_cli_cmd_type_t cmd)
{
	if (cmd == QM_CMD_CLI_LLAPI_ADD) {
		qm_llapi_add_usage();
	} else if (cmd == QM_CMD_CLI_LLAPI_DEL) {
		qm_llapi_del_usage();
	} else if (cmd == QM_CMD_CLI_DSCP_POLICY_REQ_ADD) {
		qm_policy_req_add_usage();
	} else if (cmd == QM_CMD_CLI_DSCP_POLICY_REQ_DEL) {
		qm_policy_req_del_usage();
	} else if (cmd == QM_CMD_CLI_DSCP_POLICY_REQ_RESET) {
		qm_policy_req_reset_usage();
	} else if (cmd == QM_CMD_CLI_MSGLEVEL) {
		qm_msglevel_usage();
	} else if (cmd == QM_CMD_CLI_TESTMODE) {
		qm_testmode_usage();
	} else if (cmd == QM_CMD_CLI_DUMP) {
		qm_dump_usage();
	} else if (cmd == QM_CMD_CLI_DAR) {
		qm_dar_usage();
	} else if (cmd == QM_CMD_CLI_USER_CMD) {
		qm_user_cmd_usage();
	} else {
		qm_usage();
	}
}

/* Parse the commandline parameters and populate the structure cmdarg with the command
 * and parameters if any
 */
static int
qm_cli_parse_opt(int argc, char *argv[], cmdargs_t *cmdarg)
{
	int ret = BCME_OK;
	int c, found = 0;
	int length = 0;

	bzero(cmdarg, sizeof(*cmdarg));
	cmdarg->cmd = -1;

	while (1) {
		c = getopt_long(argc, argv, "c:a:d:t:m:x:r:i:f:z:p:s:h",
				long_options, NULL);
		if (c == -1) {
			if (found == 0) {
				qm_usage();
				exit(1);
			}
			goto end;
		}
		found = 1;
		cmdarg->num_params++;

		switch (c) {
			case 'c':
				cmdarg->cmd = qm_get_cli_command_id(optarg);
				break;

			case 'a' :
				strncpy(cmdarg->mac, optarg, sizeof(cmdarg->mac) - 1);
				break;

			case 'd' :
				cmdarg->dir = atoi(optarg);
				break;

			case 't' :
				cmdarg->tid = atoi(optarg);
				break;

			case 'm' :
				cmdarg->min_servintrvl = atoi(optarg);
				break;

			case 'x' :
				cmdarg->max_servintrvl = atoi(optarg);
				break;

			case 'r' :
				cmdarg->mean_datarate = atoi(optarg);
				break;

			case 'i' :
				cmdarg->src_id = atoi(optarg);
				break;

			case 'z' :
			case 'p' :
				length = strlen(optarg) + 1;
				if (cmdarg->generic_arg) {
					MFREE(cmdarg->generic_arg);
				}
				cmdarg->generic_arg = MALLOCZ(length);
				if (cmdarg->generic_arg == NULL) {
					goto end;
				}

				strlcpy(cmdarg->generic_arg, optarg, length);
				cmdarg->generic_arg_len = length;
				break;

			case 's' :
				length = strlen(optarg) + 1;
				if (cmdarg->subcmd) {
					MFREE(cmdarg->subcmd);
				}
				cmdarg->subcmd = MALLOCZ(length);
				if (cmdarg->subcmd == NULL) {
					goto end;
				}
				strlcpy(cmdarg->subcmd, optarg, length);
				cmdarg->subcmd_len = length;
				break;

			case OPT_DAR_SID :
				cmdarg->dar_sid = (uint32)strtoul(optarg, NULL, 0);
				break;

			case OPT_DAR_ROLE :
				cmdarg->dar_role = (uint32)strtoul(optarg, NULL, 0);
				break;

			case OPT_DAR_REQUEST_TYPE :
				cmdarg->dar_request_type = (uint32)strtoul(optarg, NULL, 0);
				break;

			case OPT_DAR_MEASUREMENT_DURATION :
				cmdarg->dar_measurement_duration = (uint32)strtoul(optarg, NULL, 0);
				break;

			case OPT_DAR_NUMBER_OF_MEASUREMENTS :
				cmdarg->dar_number_of_measurements =
					(uint32)strtoul(optarg, NULL, 0);
				break;

			case OPT_DAR_PARAM_PRESENCE_BITMAP :
				cmdarg->dar_parameter_presence_bitmap =
					(uint32)strtoul(optarg, NULL, 0);
				break;

			case OPT_DAR_REPORT_TYPE :
				cmdarg->dar_report_type = (uint32)strtoul(optarg, NULL, 0);
				break;

			case OPT_DAR_REPORT_GRANULARITY :
				cmdarg->dar_report_granularity = (uint32)strtoul(optarg, NULL, 0);
				break;

			case OPT_DAR_REPORT_GRAN_BITMAP :
				cmdarg->dar_report_granularity_bitmap =
					(uint32)strtoul(optarg, NULL, 0);
				break;

			case OPT_DAR_LINK_GRANULARITY :
				cmdarg->dar_link_granularity = (uint32)strtoul(optarg, NULL, 0);
				break;

			case OPT_DAR_LINK_GRAN_BITMAP :
				cmdarg->dar_link_granularity_bitmap =
					(uint32)strtoul(optarg, NULL, 0);
				break;

			case OPT_DAR_THRESHOLDS :
			{
				int actual_len = 0;
				int expected_len = (int)strtoul(optarg, NULL, 0);

				if (expected_len > QM_DAR_MAX_THRESHOLDS) {
					QOSMGMT_ERROR("Invalid thresholds argument: maximum "
						"supported thresholds is %d\n",
						QM_DAR_MAX_THRESHOLDS);
					exit(1);
				}

				while (optind < argc && argv[optind][0] != '-') {
					if (actual_len < QM_DAR_MAX_THRESHOLDS) {
						cmdarg->dar_thresholds[actual_len] =
							(uint32)strtoul(argv[optind], NULL, 0);
					}
					actual_len++;
					optind++;
				}
				if (actual_len != expected_len) {
					QOSMGMT_ERROR("Invalid thresholds argument: expected length"
						" %d but got %d parameters\n", expected_len,
						actual_len);
					exit(1);
				}

				cmdarg->dar_num_thresholds = actual_len;
				break;
			}

			case 'h' :
				qm_print_usage(cmdarg->cmd);
				exit(0);

			default :
				qm_usage();
				exit(1);
		}
	}

end:
	return ret;
}

static void
qm_cli_get_granularity_weight(qm_dar_params_t *dar_params, uint8 *report, uint8 *link)
{
	uint8 report_weight = 1u;
	uint8 link_weight = 1u;

	if (dar_params->report_granularity != DAR_REPORT_GRANULARITY_AGG_AC) {
		report_weight = bcm_bitcount((uint8 *)&dar_params->report_granularity_bitmap,
			sizeof(dar_params->report_granularity_bitmap));
	}

	if (dar_params->link_granularity == DAR_LINK_GRANULARITY_LINK_LEVEL) {
		link_weight = bcm_bitcount((uint8 *)&dar_params->link_granularity_bitmap,
			sizeof(dar_params->link_granularity_bitmap));
	}

	if (report) {
		*report = report_weight;
	}
	if (link) {
		*link = link_weight;
	}
}

static int
qm_cli_validate_dar_params(cmdargs_t *cmdarg)
{
	struct ether_addr mac;
	int ret = BCME_ERROR;

	if (!cmdarg->subcmd || cmdarg->subcmd_len == 0) {
		QOSMGMT_ERROR("No subcommand\n");
		goto end;
	}

	if (strcmp(cmdarg->subcmd, "latency_stat") == 0 ||
		strcmp(cmdarg->subcmd, "radio_stat") == 0) {
		/* Validate MAC */
		if (strlen(cmdarg->mac) > 0) {
			if (!ether_atoe(cmdarg->mac, (uchar *)&mac)) {
				QOSMGMT_ERROR("Invalid mac address (%s)\n", cmdarg->mac);
				goto end;
			}
			if (ETHER_ISNULLADDR(&mac)) {
				QOSMGMT_ERROR("NULL mac\n");
				goto end;
			}
		}
		if (cmdarg->dar_role == DAR_ROLE_RESPONDER &&
			cmdarg->dar_request_type == DAR_REQ_TYPE_ADD) {
			QOSMGMT_ERROR("ADD request_type is not allowed for responder role\n");
			goto end;
		}
		if (cmdarg->dar_request_type == DAR_REQ_TYPE_REMOVE) {
			return BCME_OK;
		}
		if (cmdarg->dar_measurement_duration == 0) {
			QOSMGMT_ERROR("Invalid dar_measurement_duration %d\n",
				cmdarg->dar_measurement_duration);
			QOSMGMT_ERROR("dar_measurement_duration must be greater than 0\n");
			goto end;
		}
		if (cmdarg->dar_number_of_measurements == 0) {
			QOSMGMT_ERROR("Invalid dar_number_of_measurements %d\n",
				cmdarg->dar_number_of_measurements);
			QOSMGMT_ERROR("dar_number_of_measurements must be greater than 0\n");
			goto end;
		}

		if (strcmp(cmdarg->subcmd, "latency_stat") == 0) {
			if (cmdarg->dar_parameter_presence_bitmap &
				DAR_LATENCY_STATISTICS_PARAMETER_PRESENCE_BITS_THRESHOLD) {
				/* TODO: do addtional validation for threshold */
			}
			if (cmdarg->dar_parameter_presence_bitmap &
				DAR_LATENCY_STATISTICS_PARAMETER_PRESENCE_BITS_STATISTICS) {
				QOSMGMT_ERROR("Invalid dar_parameter_presence_bitmap 0x%x. "
					"Number of Latency Statistics Entries field is "
					"not supported in dar request\n",
					cmdarg->dar_parameter_presence_bitmap);
				goto end;
			}
			if (cmdarg->dar_report_type > DAR_REPORT_TYPE_NO_PREFERENCE) {
				QOSMGMT_ERROR("Invalid dar_report_type %d\n",
					cmdarg->dar_report_type);
				QOSMGMT_ERROR("dar_report_type must be between %d and %d\n",
					DAR_REPORT_TYPE_HISTOGRAM, DAR_REPORT_TYPE_NO_PREFERENCE);
				goto end;
			}
		} else {
			if (cmdarg->dar_parameter_presence_bitmap &
				DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_LIST_FIELD) {
				QOSMGMT_ERROR("Invalid dar_parameter_presence_bitmap 0x%x. "
					"List field is not supported in dar request\n",
					cmdarg->dar_parameter_presence_bitmap);
				goto end;
			}
		}

		if (cmdarg->dar_report_granularity > DAR_REPORT_GRANULARITY_AGG_AC) {
			QOSMGMT_ERROR("Invalid dar_report_granularity %d\n",
				cmdarg->dar_report_granularity);
			QOSMGMT_ERROR("dar_report_granularity must be between %d and %d\n",
				DAR_REPORT_GRANULARITY_TID, DAR_REPORT_GRANULARITY_AGG_AC);
			goto end;
		}
		if (cmdarg->dar_link_granularity > DAR_LINK_GRANULARITY_LINK_LEVEL) {
			QOSMGMT_ERROR("Invalid dar_link_granularity %d\n",
				cmdarg->dar_link_granularity);
			QOSMGMT_ERROR("dar_link_granularity must be between %d and %d\n",
				DAR_LINK_GRANULARITY_DEVICE_OR_MLD,
				DAR_LINK_GRANULARITY_LINK_LEVEL);
			goto end;
		}
		if (cmdarg->dar_link_granularity == DAR_LINK_GRANULARITY_DEVICE_OR_MLD &&
			cmdarg->dar_link_granularity_bitmap != 0) {
			QOSMGMT_ERROR("dar_link_granularity_bitmap should not be set "
				"when link granularity is set to device level (0x%x)\n",
				cmdarg->dar_link_granularity_bitmap);
			goto end;
		}
	} else if (strcmp(cmdarg->subcmd, "latency_report") == 0 ||
		strcmp(cmdarg->subcmd, "radio_report") == 0) {
		/* Validate MAC */
		if (strlen(cmdarg->mac) > 0) {
			if (!ether_atoe(cmdarg->mac, (uchar *)&mac)) {
				QOSMGMT_ERROR("Invalid mac address (%s)\n", cmdarg->mac);
				goto end;
			}
			if (ETHER_ISNULLADDR(&mac)) {
				QOSMGMT_ERROR("NULL mac\n");
				goto end;
			}
		}
		if (cmdarg->dar_sid == 0) {
			QOSMGMT_ERROR("Invalid dar_sid %d\n", cmdarg->dar_sid);
			QOSMGMT_ERROR("dar_sid must be specified and non-zero\n");
			goto end;
		}
		if (cmdarg->dar_request_type == DAR_REQ_TYPE_REMOVE) {
			return BCME_OK;
		}
	} else {
		QOSMGMT_ERROR("Invalid subcommand: %s\n", cmdarg->subcmd);
		QOSMGMT_ERROR("Supported subcommands: latency_stat, latency_report\n");
		goto end;
	}

	return BCME_OK;

end:
	return ret;
}

/* Validates the commands and its arguments */
static int
qm_cli_validate_cmdarg(cmdargs_t *cmdarg)
{
	int ret = BCME_ERROR;
	struct ether_addr mac;

	BCM_REFERENCE(mac);

	if (cmdarg->cmd == -1) {
		QOSMGMT_ERROR("Unsupported command\n");
		ret = BCME_UNSUPPORTED;
		goto end;
	}

	/* Validate Arguments for llapi add */
	if (cmdarg->cmd == QM_CMD_CLI_LLAPI_ADD) {
		if (cmdarg->num_params < 4) {
			QOSMGMT_ERROR("Invalid number of args:%d, minimum exp:%d\n",
					cmdarg->num_params, 4u);
			goto end;
		}

		/* Validate MAC */
		if (strlen(cmdarg->mac) > 0) {
			if (!ether_atoe(cmdarg->mac, (uchar *)&mac)) {
				QOSMGMT_ERROR("Invalid mac address (%s)\n", cmdarg->mac);
				goto end;
			}
			if (ETHER_ISNULLADDR(&mac)) {
				QOSMGMT_ERROR("NULL mac\n");
				goto end;
			}
		}

		/* Validate Direction */
		if ((cmdarg->dir != LSA_DL) && (cmdarg->dir != LSA_UL)) {
			QOSMGMT_ERROR("Invalid direction %d\n", cmdarg->dir);
			goto end;
		}
		/* Validate TID */
		if (cmdarg->tid >= NUMPRIO) {
			QOSMGMT_ERROR("Invalid tid %d\n", cmdarg->tid);
			goto end;
		}
		/* Validate source id */
		if ((cmdarg->src_id != LL_API_HOST) && (cmdarg->src_id != LL_API_ASR)) {
			QOSMGMT_ERROR("Invalid mean datarate %d\n", cmdarg->src_id);
			goto end;
		}

		QOSMGMT_PRINT("cmd:%d, mac:%s, dir:%d, tid:%d, min:%d, max:%d, "
			"mean:%d, src:%d\n", cmdarg->cmd, cmdarg->mac, cmdarg->dir,
			cmdarg->tid, cmdarg->min_servintrvl, cmdarg->max_servintrvl,
			cmdarg->mean_datarate, cmdarg->src_id);
	}

	/* Validate Arguments for llapi del */
	if (cmdarg->cmd == QM_CMD_CLI_LLAPI_DEL) {
		if ((cmdarg->num_params != 5u) && (cmdarg->num_params != 6u)) {
			QOSMGMT_ERROR("Invalid number of args:%d, exp:%d\n",
					cmdarg->num_params, 5u);
			goto end;
		}

		/* Validate MAC */
		if (strlen(cmdarg->mac) > 0) {
			if (!ether_atoe(cmdarg->mac, (uchar *)&mac)) {
				QOSMGMT_ERROR("Invalid mac address (%s)\n", cmdarg->mac);
				goto end;
			}
			if (ETHER_ISNULLADDR(&mac)) {
				QOSMGMT_ERROR("NULL mac\n");
				goto end;
			}
		}
		/* Validate Direction */
		if ((cmdarg->dir != LSA_DL) && (cmdarg->dir != LSA_UL)) {
			QOSMGMT_ERROR("Invalid direction %d\n", cmdarg->dir);
			goto end;
		}
		/* Validate TID */
		if (cmdarg->tid >= NUMPRIO) {
			QOSMGMT_ERROR("Invalid tid %d\n", cmdarg->tid);
			goto end;
		}
		/* Validate source id */
		if ((cmdarg->src_id != LL_API_HOST) && (cmdarg->src_id != LL_API_ASR)) {
			QOSMGMT_ERROR("Invalid mean datarate %d\n", cmdarg->src_id);
			goto end;
		}

		QOSMGMT_PRINT("cmd:%d, mac:%s, dir:%d, tid:%d, src:%d\n",
			cmdarg->cmd, cmdarg->mac, cmdarg->dir,
			cmdarg->tid, cmdarg->src_id);
	}

#ifdef BCM_QOSMGMT_MULTIAP
	if (cmdarg->cmd == QM_CMD_CLI_SMART_HAUL) {
		if (cmdarg->subcmd_len == 0) {
			QOSMGMT_ERROR("No smarthaul cmd. ex: qm_cli -c smarthaul -s linkset\n");
			goto end;
		}
	}
#endif /* BCM_QOSMGMT_MULTIAP */

	/* Validate Arguments for msglevel */
	if (cmdarg->cmd == QM_CMD_CLI_MSGLEVEL) {
		if ((cmdarg->num_params != 1u) && (cmdarg->num_params != 2u)) {
			QOSMGMT_ERROR("Invalid number of args:%d, exp:%d or %d\n",
				cmdarg->num_params, 1u, 2u);
			goto end;
		}
	}

	if (cmdarg->cmd == QM_CMD_CLI_DSCP_POLICY_REQ_ADD) {
		if (cmdarg->num_params < 3) {
			QOSMGMT_ERROR("Invalid number of args:%d, expected:%d\n",
				cmdarg->num_params, 3u);
			goto end;
		}
	}

	if (cmdarg->cmd == QM_CMD_CLI_DSCP_POLICY_REQ_DEL) {
		if (cmdarg->num_params < 3) {
			QOSMGMT_ERROR("Invalid number of args:%d, expected:%d\n",
				cmdarg->num_params, 3u);
			goto end;
		}
	}

	if (cmdarg->cmd == QM_CMD_CLI_DAR) {
		if (qm_cli_validate_dar_params(cmdarg) != BCME_OK) {
			goto end;
		}
	}

	/* Validate Arguments for msglevel */
	if (cmdarg->cmd == QM_CMD_CLI_DUMP) {
		if (cmdarg->num_params != 1) {
			QOSMGMT_ERROR("Invalid number of args:%d, expected:%d \n",
				cmdarg->num_params, 1u);
			goto end;
		}
	}

	/* Validate Arguments for testmode */
	if (cmdarg->cmd == QM_CMD_CLI_TESTMODE) {
		if (cmdarg->num_params != 2u) {
			QOSMGMT_ERROR("Invalid number of args:%d, exp:%d\n",
				cmdarg->num_params, 2u);
			goto end;
		}
	}

	ret = BCME_OK;
end:
	if (ret != BCME_OK) {
		qm_print_usage(cmdarg->cmd);
	}
	return ret;
}

static int
qm_dar_socket_init()
{
	int reuse = 0;
	struct sockaddr_in sockaddr;
	int dar_socket = -1;

	/* open loopback socket to communicate with report */
	bzero(&sockaddr, sizeof(sockaddr));
	sockaddr.sin_family = AF_INET;
	sockaddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	sockaddr.sin_port = htons(EAPD_WKSP_QOSMGMT_DAR_REPORT_PORT);

	if ((dar_socket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
		QOSMGMT_ERROR("Unable to create loopback socket\n");
		return BCME_ERROR;
	}

	if (setsockopt(dar_socket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse)) < 0) {
		QOSMGMT_ERROR("Unable to setsockopt to loopback socket %d.\n", dar_socket);
		goto exit;
	}

	if (bind(dar_socket, (struct sockaddr *)&sockaddr, sizeof(sockaddr)) < 0) {
		QOSMGMT_ERROR("Unable to bind to loopback socket %d\n", dar_socket);
		goto exit;
	}

	printf("opened loopback socket %d\n", dar_socket);
	return dar_socket;

	/* error handling */
exit:
	close(dar_socket);
	return BCME_ERROR;
}

/* create session to qosmgmt daemon -- return socket */
static int
qm_cli_open(void)
{
	int reuse = 1;
	int sd;

	sd = socket(AF_INET, SOCK_DGRAM, 0);
	if (sd == -1) {
		goto exit;
	}

	if (setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse,
			sizeof(reuse)) < 0) {
		goto exit;
	}
	return sd;

exit:
	if (sd >= 0) {
		close(sd);
	}
	return BCME_ERROR;
}

/* close session to qosmgmt daemon */
static int
qm_socket_close(int sd)
{
	return close(sd);
}

static int
qm_cli_sendto(int sd, int cmd_id, void *data, size_t datalen)
{
	int sentBytes = 0;
	struct sockaddr_in to;
	bcm_xtlv_t *xtlv;
	int buflen = sizeof(*xtlv) + datalen;
	char *buf = NULL;

	buf = MALLOCZ(buflen);
	if (buf == NULL) {
		goto exit;
	}

	/* send to qosmgmtd */
	to.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	to.sin_family = AF_INET;
	to.sin_port = htons(EAPD_WKSP_QOSMGMT_CLI_PORT);

	xtlv = (bcm_xtlv_t *)buf;
	xtlv->id = cmd_id;
	xtlv->len = buflen;
	(void)memcpy_s((char *)(xtlv + 1), buflen - sizeof(*xtlv), data, datalen);

	sentBytes = sendto(sd, buf, buflen, 0,
		(struct sockaddr *)&to, sizeof(struct sockaddr_in));
	if (sentBytes != buflen) {
		fprintf(stderr, "UDP send failed; sentBytes:%d, datalen:%d\n",
			sentBytes, buflen);
	}

exit:
	if (buf) {
		MFREE(buf);
	}
	return sentBytes;
}

/* wait until response ready -- return -1 on error */
static int
qm_cli_wait(int sd, int waitsec)
{
	const unsigned ms = 1000;
	struct pollfd fds;
	int ret = BCME_ERROR;

	fds.fd = sd;
	fds.events = POLLIN;
	fds.revents = 0;
	switch (poll(&fds, 1, waitsec * ms)) {
		case -1:
			fprintf(stderr, "poll failed, errno=%d\n", errno);
			break;

		case 0:
			break;

		default:
			ret = BCME_OK;
			break;
	}

	return ret;
}

static int
qm_recvfrom(int sd, void **repdata, size_t replen)
{
	int recvBytes = -1;
	char *body = *repdata;

	if (*repdata == NULL) {
		replen = QOSMGMT_BUFSIZE_4K;
		body = MALLOCZ(replen);
		if (body == NULL) {
			goto exit;
		}
		*repdata = body;
	}

	recvBytes = recvfrom(sd, body, replen, 0, NULL, NULL);

exit:
	return recvBytes;
}

static int
qm_dump_proc(int cmd, void *reqdata, size_t reqlen)
{
	int sd = BCME_ERROR, ret = BCME_ERROR, err_at = 0;
	char *resp1 = NULL;
	size_t replen = QOSMGMT_BUFSIZE_4K;

	sd = qm_cli_open();
	if (sd == BCME_ERROR) {
		goto exit;
	}

	ret = qm_cli_sendto(sd, cmd, reqdata, reqlen);
	if (ret == 0) {
		ret = BCME_ERROR;
		err_at = 1;
		goto exit;
	}

	ret = qm_cli_wait(sd, QOSMGMT_TIMEOUT_SOCKET);
	if (ret == BCME_ERROR) {
		err_at = 2;
		goto exit;
	}

	while (TRUE) {
		if (resp1 != NULL) {
			bzero(resp1, replen);
		}
		ret = qm_recvfrom(sd, (void **)&resp1, replen);

		if (ret == BCME_ERROR) {
			err_at = 3;
			goto exit;
		}

		/* last round of read */
		if (!strncmp(&resp1[strlen(resp1) - strlen(MAGIC_STRING)],
			MAGIC_STRING, strlen(MAGIC_STRING))) {
			resp1[strlen(resp1) - strlen("EOF")] = '\0';
			/* get */
			printf("%s", resp1);
			break;
		}
		/* get */
		printf("%s", resp1);
	}

exit:
	if (sd >= 0) {
		qm_socket_close(sd);
	}

	if (resp1 != NULL) {
		MFREE(resp1);
	}

	if (ret == BCME_ERROR) {
		QOSMGMT_ERROR("ret:%d, err_at:%d\n", ret, err_at);
	}

	return ret;
}

static int
qm_dar_report_proc(int cmd, void *reqdata, size_t reqlen)
{
	int cli_sd = BCME_ERROR;
	int dar_sd = BCME_ERROR;
	int ret = BCME_ERROR;
	int err_at = 0;
	char *resp = NULL;
	size_t resplen = QOSMGMT_BUFSIZE_4K;

	dar_sd = qm_dar_socket_init();
	if (dar_sd == BCME_ERROR) {
		err_at = 1;
		goto exit;
	}

	cli_sd = qm_cli_open();
	if (cli_sd == BCME_ERROR) {
		err_at = 2;
		goto exit;
	}

	ret = qm_cli_sendto(cli_sd, cmd, reqdata, reqlen);
	if (ret == 0) {
		ret = BCME_ERROR;
		err_at = 3;
		goto exit;
	}

	while (TRUE) {
		if (resp != NULL) {
			bzero(resp, resplen);
		}

		ret = qm_recvfrom(dar_sd, (void **)&resp, resplen);

		if (ret == BCME_ERROR) {
			err_at = 3;
			goto exit;
		}

		/* last round of read */
		if (!strncmp(&resp[strlen(resp) - strlen(MAGIC_STRING)],
			MAGIC_STRING, strlen(MAGIC_STRING))) {
			resp[strlen(resp) - strlen("EOF")] = '\0';
			/* get */
			printf("%s", resp);
			printf("last report received!!!\n\n");
			break;
		}
		/* get */
		printf("%s", resp);
	}

exit:
	if (cli_sd >= 0) {
		qm_socket_close(cli_sd);
	}
	if (dar_sd >= 0) {
		qm_socket_close(dar_sd);
	}

	if (resp != NULL) {
		MFREE(resp);
	}

	if (ret == BCME_ERROR) {
		QOSMGMT_ERROR("ret:%d, err_at:%d\n", ret, err_at);
	}

	return ret;
}

static int
qm_cli_send(int cmd, void *reqdata, size_t reqlen, void **repdata, size_t replen)
{
	int sd = BCME_ERROR;
	int ret = BCME_ERROR;
	int err_at = 0;

	sd = qm_cli_open();
	if (sd == BCME_ERROR) {
		goto exit;
	}

	ret = qm_cli_sendto(sd, cmd, reqdata, reqlen);
	if (ret == 0) {
		ret = BCME_ERROR;
		err_at = 1;
		goto exit;
	}

	ret = qm_cli_wait(sd, QOSMGMT_TIMEOUT_SOCKET);
	if (ret == BCME_ERROR) {
		err_at = 2;
		goto exit;
	}

	ret = qm_recvfrom(sd, repdata, replen);
	if (ret == BCME_ERROR) {
		err_at = 3;
		goto exit;
	}

	/* success */
	ret = BCME_OK;

exit:
	if (sd >= 0) {
		qm_socket_close(sd);
	}
	if (ret == BCME_ERROR) {
		QOSMGMT_ERROR("ret:%d, err_at:%d\n", ret, err_at);
	}
	return ret;
}

static int
qm_cli_process_user_cmd(cmdargs_t *cmdarg)
{
	int ret = BCME_OK;
	char *resp = NULL;

	if ((cmdarg->cmd == QM_CMD_CLI_LLAPI_ADD) ||
		(cmdarg->cmd == QM_CMD_CLI_LLAPI_DEL)) {
		qm_lsa_api_params_t lsa_api_params;

		bzero(&lsa_api_params, sizeof(lsa_api_params));

		lsa_api_params.version = QOSMGMT_LSA_API_VER;
		lsa_api_params.length = sizeof(lsa_api_params);
		ether_atoe(cmdarg->mac, (uchar *)(&lsa_api_params.ea));
		lsa_api_params.dir = cmdarg->dir;
		lsa_api_params.tid = cmdarg->tid;
		lsa_api_params.src_id = cmdarg->src_id;

		if (cmdarg->cmd == QM_CMD_CLI_LLAPI_ADD) {
			lsa_api_params.min_servintrvl = cmdarg->min_servintrvl;
			lsa_api_params.max_servintrvl = cmdarg->max_servintrvl;
			lsa_api_params.mean_datarate = cmdarg->mean_datarate;
		}

		ret = qm_cli_send(cmdarg->cmd, &lsa_api_params, sizeof(lsa_api_params),
			(void **)&resp, 0);
		if (ret == BCME_ERROR) {
			QOSMGMT_ERROR("Error executing cli cmd\n\n");
			goto exit;
		}
		if (resp != NULL) {
			printf("Result: %s\n\n", resp);
		}
	} else if ((cmdarg->cmd == QM_CMD_CLI_DSCP_POLICY_REQ_ADD) ||
		(cmdarg->cmd == QM_CMD_CLI_DSCP_POLICY_REQ_DEL) ||
		(cmdarg->cmd == QM_CMD_CLI_DSCP_POLICY_REQ_RESET)) {
		qm_dscp_params_t dscp_params;

		if (cmdarg->generic_arg_len > sizeof(dscp_params.policy_id)) {
			QOSMGMT_ERROR("Abnormal cli cmd size %d\n", cmdarg->generic_arg_len);
			goto exit;
		}

		bzero(&dscp_params, sizeof(dscp_params));
		ether_atoe(cmdarg->mac, (uchar *)(&dscp_params.ea));
		(void)memcpy_s(dscp_params.policy_id, sizeof(dscp_params.policy_id),
			cmdarg->generic_arg, cmdarg->generic_arg_len);
		ret = qm_cli_send(cmdarg->cmd, &dscp_params, sizeof(dscp_params),
			(void **)&resp, 0);
	} else if (cmdarg->cmd == QM_CMD_CLI_DAR) {
		qm_dar_params_t dar_params;
		int req_len = 0;

		BCM_REFERENCE(req_len);

		bzero(&dar_params, sizeof(dar_params));
		ether_atoe(cmdarg->mac, (uchar *)(&dar_params.ea));
		strlcpy(dar_params.subcmd, cmdarg->subcmd, sizeof(dar_params.subcmd));
		req_len += cmdarg->subcmd_len;

		if (!strncmp(dar_params.subcmd, "latency_stat", sizeof("latency_stat")) ||
			!strncmp(dar_params.subcmd, "radio_stat", sizeof("radio_stat"))) {
			dar_params.request_id = cmdarg->dar_sid;
			dar_params.role = cmdarg->dar_role;
			dar_params.request_type = cmdarg->dar_request_type;
			dar_params.measurement_duration = cmdarg->dar_measurement_duration;
			dar_params.number_of_measurements = cmdarg->dar_number_of_measurements;
			dar_params.parameter_presence_bitmap =
				cmdarg->dar_parameter_presence_bitmap;
			dar_params.report_type = cmdarg->dar_report_type;
			dar_params.report_granularity = cmdarg->dar_report_granularity;
			dar_params.report_granularity_bitmap =
				cmdarg->dar_report_granularity_bitmap;
			dar_params.link_granularity = cmdarg->dar_link_granularity;
			dar_params.link_granularity_bitmap = cmdarg->dar_link_granularity_bitmap;
			dar_params.num_thresholds = cmdarg->dar_num_thresholds;

			/* Validate Threshold count params A*B, where
			 * A : Hamming Weight of Report Granularity Bitmap if present, otherwise 1
			 * B : Hamming Weight of Link Granularity Bitmap if present, otherwise 1
			 */

			if (!strncmp(dar_params.subcmd, "latency_stat", sizeof("latency_stat")) &&
				(dar_params.parameter_presence_bitmap &
					DAR_LATENCY_STATISTICS_PARAMETER_PRESENCE_BITS_THRESHOLD)) {
				uint8 report_weight, link_weight;
				uint32_t exp_thresh_params;

				/* Get the report and link granularity weights */
				qm_cli_get_granularity_weight(&dar_params, &report_weight,
					&link_weight);

				/* Total length thresh params = A*B */
				exp_thresh_params = (report_weight * link_weight);

				if (dar_params.num_thresholds != exp_thresh_params) {
					QOSMGMT_ERROR("Invalid thresholds argument: Requires "
						"thresholds (%u) params but got %u params only\n",
						exp_thresh_params, dar_params.num_thresholds);
					exit(1);
				}
				if (dar_params.num_thresholds > 0) {
					(void)memcpy_s(dar_params.thresholds,
						sizeof(dar_params.thresholds),
						cmdarg->dar_thresholds,
						dar_params.num_thresholds * sizeof(uint32));
				}
			} else if (!strncmp(dar_params.subcmd, "radio_stat",
				sizeof("radio_stat")) && (dar_params.parameter_presence_bitmap &
					DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_THRESHOLD)) {
				uint8 report_weight, link_weight;
				uint32_t exp_thresh_params = 0;

				/* Get the report and link granularity weights */
				qm_cli_get_granularity_weight(&dar_params, &report_weight,
					&link_weight);

				if (dar_params.parameter_presence_bitmap &
					DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_OCU_FRACTION) {
					exp_thresh_params += link_weight;
				}
				if (dar_params.parameter_presence_bitmap &
					DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_MPDU_STAT) {
					exp_thresh_params += (report_weight * link_weight);
				}
				if (dar_params.parameter_presence_bitmap &
					DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_RTS_STAT) {
					exp_thresh_params += (report_weight * link_weight);
				}

				if (dar_params.num_thresholds != exp_thresh_params) {
					QOSMGMT_ERROR("Invalid thresholds argument: Requires "
						"thresholds (%u) params but got %u params only\n",
						exp_thresh_params, dar_params.num_thresholds);
					exit(1);
				}
				if (dar_params.num_thresholds > 0) {
					(void)memcpy_s(dar_params.thresholds,
						sizeof(dar_params.thresholds),
						cmdarg->dar_thresholds,
						dar_params.num_thresholds * sizeof(uint32));
				}
			}

			ret = qm_cli_send(cmdarg->cmd, &dar_params, sizeof(dar_params),
				(void **)&resp, 0);
			if (ret == BCME_ERROR) {
				QOSMGMT_ERROR("Error executing cli cmd\n\n");
				goto exit;
			}
			if (resp != NULL) {
				printf("Result: %s\n\n", resp);
			}
		} else if (!strncmp(dar_params.subcmd, "latency_report",
			sizeof("latency_report")) ||
			!strncmp(dar_params.subcmd, "radio_report", sizeof("radio_report"))) {
			dar_params.request_id = cmdarg->dar_sid;

			qm_dar_report_proc(cmdarg->cmd, &dar_params, sizeof(dar_params));
		}
	}

#ifdef BCM_QOSMGMT_MULTIAP
	else if (cmdarg->cmd == QM_CMD_CLI_SMART_HAUL) {
		char req_buf[QOSMGMT_BUFSIZE_1K];
		int req_len = 0;

		if ((cmdarg->subcmd_len + cmdarg->generic_arg_len) >= sizeof(req_buf)) {
			QOSMGMT_ERROR("Abnormal cli cmd size %d\n",
					cmdarg->subcmd_len + cmdarg->generic_arg_len);
			goto exit;
		}
		strncpy(&req_buf[req_len], cmdarg->subcmd, cmdarg->subcmd_len);
		req_len = cmdarg->subcmd_len;
		if (cmdarg->generic_arg) {
			req_buf[req_len - 1] = ' '; /* Overwrite NULL char with Space */
			strncpy(&req_buf[req_len], cmdarg->generic_arg, cmdarg->generic_arg_len);
			req_len += cmdarg->generic_arg_len;
		}
		ret = qm_cli_send(cmdarg->cmd, req_buf, req_len, (void **)&resp, 0);
		if (ret == BCME_ERROR) {
			QOSMGMT_ERROR("Error executing cli cmd\n");
			goto exit;
		}
		if (resp != NULL) {
			printf("%s\n", resp);
		}
	} else if (cmdarg->cmd == QM_CMD_CLI_RELOAD) {
		ret = qm_cli_send(cmdarg->cmd, NULL, 0,
			(void **)&resp, 0);
	}
#endif /* BCM_QOSMGMT_MULTIAP */

	if ((cmdarg->cmd == QM_CMD_CLI_DUMP) &&
		(cmdarg->generic_arg == NULL)) {
		qm_dump_proc(cmdarg->cmd, NULL, 0);
	}

	if (cmdarg->cmd == QM_CMD_CLI_MSGLEVEL) {
		int msglevel = 0;
		int i;
		char *endptr;

		if (cmdarg->generic_arg == NULL) {
			/* get */
			ret = qm_cli_send(cmdarg->cmd, NULL, 0, (void **)&resp, 0);
			if (ret == BCME_ERROR) {
				QOSMGMT_ERROR("Error executing cli cmd\n\n");
				goto exit;
			}
			if (resp != NULL) {
				msglevel = strtoul(resp, &endptr, 0);

				printf("Msglevel: %#x (", msglevel);
				for (i = ARRAYSIZE(qm_emsgs) - 1; i >= 0; i--) {
					if (msglevel & qm_emsgs[i].value) {
						printf(" %s", qm_emsgs[i].string);
					}
				}
				printf(" )\n\n");
			}
		} else {
			/* set */
			msglevel = strtoul(cmdarg->generic_arg, &endptr, 0);

			ret = qm_cli_send(cmdarg->cmd, &msglevel, sizeof(msglevel),
				(void **)&resp, 0);
			if (ret == BCME_ERROR) {
				QOSMGMT_ERROR("Error executing cli cmd\n\n");
				goto exit;
			}
			if (resp != NULL) {
				printf("Result: %s\n\n", resp);
			}
		}
	}

	if (cmdarg->cmd == QM_CMD_CLI_TESTMODE) {
		int level = 0;
		char *endptr;

		if (cmdarg->generic_arg) {
			/* set */
			level = strtoul(cmdarg->generic_arg, &endptr, 0);

			ret = qm_cli_send(cmdarg->cmd, &level, sizeof(level),
				(void **)&resp, 0);
			if (ret == BCME_ERROR) {
				QOSMGMT_ERROR("Error executing cli cmd\n\n");
				goto exit;
			}
			if (resp != NULL) {
				printf("Result: %s\n\n", resp);
			}
		}
	}

	if (cmdarg->cmd == QM_CMD_CLI_VERSION) {
		ret = qm_cli_send(cmdarg->cmd, NULL, 0, (void **)&resp, 0);
		if (ret == BCME_ERROR) {
			QOSMGMT_ERROR("Error executing cli cmd\n\n");
			goto exit;
		}
		if (resp != NULL) {
			printf("Version: %s\n\n", resp);
		}
	}

	if (cmdarg->cmd == QM_CMD_CLI_USER_CMD) {
		ret = qm_cli_send(cmdarg->cmd, NULL, 0, (void **)&resp, 0);
		if (ret == BCME_ERROR) {
			QOSMGMT_ERROR("Error executing cli cmd\n\n");
			goto exit;
		}
		if (resp != NULL) {
			printf("%s\n\n", resp);
		}
	}

exit:
	if (resp != NULL) {
		MFREE(resp);
	}
	return ret;
}

int
main(int argc, char **argv)
{
	int ret = BCME_OK;
	cmdargs_t cmdarg;

	bzero(&cmdarg, sizeof(cmdarg));

	ret = qm_cli_parse_opt(argc, argv, &cmdarg);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("Error in getting options %d\n", ret);
		goto end;
	}

	ret = qm_cli_validate_cmdarg(&cmdarg);
	if (ret != BCME_OK) {
		goto end;
	}

	ret = qm_cli_process_user_cmd(&cmdarg);
	if (ret != BCME_OK) {
		goto end;
	}

end:
	if (cmdarg.generic_arg != NULL) {
		MFREE(cmdarg.generic_arg);
	}
	if (cmdarg.subcmd != NULL) {
		MFREE(cmdarg.subcmd);
	}
	return ret;
}
