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

int qosmgmt_debug_level = QOSMGMT_DEFAULT_LEVEL;

#define QOSMGMT_TIMEOUT_SOCKET 10u

typedef struct qm_cli_cmd {
	char* cmd_name;
	qm_cli_cmd_type_t cmd_id;
} qm_cli_cmd_t;

/* All the CLI commands */
static qm_cli_cmd_t g_qm_cli_cmds[] = {
#ifdef BCM_QOSMGMT_MULTIAP
	{"smarthaul",        QM_CMD_CLI_SMART_HAUL},
#endif /* BCM_QOSMGMT_MULTIAP */
	{"llapi_add",	     QM_CMD_CLI_LLAPI_ADD},
	{"llapi_del",	     QM_CMD_CLI_LLAPI_DEL},
	{"policy_req_add",   QM_CMD_CLI_DSCP_POLICY_REQ_ADD},
	{"policy_req_del",   QM_CMD_CLI_DSCP_POLICY_REQ_DEL},
	{"policy_req_reset", QM_CMD_CLI_DSCP_POLICY_REQ_RESET},
	{"reload",           QM_CMD_CLI_RELOAD},
	{"msglevel",	     QM_CMD_CLI_MSGLEVEL},
	{"dump",	     QM_CMD_CLI_DUMP},
	{"user_cmd",	     QM_CMD_CLI_USER_CMD},
	{"testmode",	     QM_CMD_CLI_TESTMODE},
	{"version",	     QM_CMD_CLI_VERSION}
};

static struct option long_options[] = {
	{"command",	required_argument,	0, 'c'},
	{"mac",		required_argument,	0, 'a'},
	{"dir",		required_argument,	0, 'd'},
	{"tid",		required_argument,	0, 't'},
	{"minintrvl",	required_argument,	0, 'm'},
	{"maxintrvl",	required_argument,	0, 'x'},
	{"meanrate",	required_argument,	0, 'r'},
	{"src",		required_argument,	0, 'i'},
	{"force",	required_argument,	0, 'f'},
	{"string",	required_argument,	0, 'z'},
	{"subcmd",	required_argument,	0, 's'},
	{"subcmdarg",	required_argument,	0, 'p'},
	{"help",	no_argument,		0, 'h'},
	{0,		0,			0, 0}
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
	bool		force;	/* to force LLAPI on all participating [M/A]APs */
	char		*generic_arg;
	int		generic_arg_len;
	char		*subcmd;
	int		subcmd_len;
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
		"  -c, --command	Provide Command\n"
		"  -a, --mac		Provide Mac Address. ex: aa:bb:cc:dd:ee:ff\n"
		"  -d, --dir		Provide direction. 0:NO_DIR, 1:DL, 2:UL\n"
		"  -t, --tid		Provide TID. (0 - 7)\n"
		"  -m, --minintrvl	Provide Min service interval. (5ms - 50ms)\n"
		"  -x, --maxintrvl	Provide Max service interval. (5ms - 50ms)\n"
		"  -r, --meanrate	Provide Mean data rate. (0kbps - 30720kbps)\n"
		"  -i, --src		Provide source id. 0:HOST, 1:(ASR or SCS)\n"
		"  -f, --force		Provide force."
		" 0:Apply LLAPI on MAP, 1:Apply LLAPI on [M/A]APs\n"
		"  -z, --string		Provide command agrs"
		"\n"
		"Commands are:\n"
		"  version		Displays the version of qmd\n"
		"  llapi_add		Add llapi through cli\n"
		"  llapi_del		Del llapi through cli\n"
		"  policy_req_add	dscp policy req add through cli\n"
		"  policy_req_del	dscp policy req del through cli\n"
		"  policy_req_reset	dscp policy req reset through cli\n"
		"  reload	        reload new nvram values through cli\n"
#ifdef BCM_QOSMGMT_MULTIAP
		"  smarthaul		smarthaul command (ex. -c smarthaul -s linkset)\n"
#endif /* BCM_QOSMGMT_MULTIAP */
		"  msglevel		Get/Set msglevel through cli\n"
		"  dump			qosmgmt dump through cli\n"
		"  user_cmd		Execute user provided command in /tmp/qmd-cmd\n"
		"  testmode		Set testmode through cli\n"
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

			case 'f' :
				cmdarg->force = !!atoi(optarg);
				break;

			case 'z' :
			case 'p' :
				length = strlen(optarg) + 1;

				cmdarg->generic_arg = MALLOCZ(length);
				if (cmdarg->generic_arg == NULL) {
					goto end;
				}

				strlcpy(cmdarg->generic_arg, optarg, length);
				cmdarg->generic_arg_len = length;
				break;

			case 's' :
				length = strlen(optarg) + 1;
				cmdarg->subcmd = MALLOCZ(length);
				if (cmdarg->subcmd == NULL) {
					goto end;
				}
				strlcpy(cmdarg->subcmd, optarg, length);
				cmdarg->subcmd_len = length;
				break;

			case 'h' :
			default :
				qm_usage();
				exit(1);
		}
	}

end:
	return ret;
}

/* Validates the commands and its arguments */
static int
qm_cli_validate_cmdarg(cmdargs_t *cmdarg)
{
	int ret = BCME_OK;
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
			QOSMGMT_ERROR("ex: qm_cli -c llapi_add -a 00:90:4c:40:09:0e -d 1 -t 7\n");
			QOSMGMT_ERROR("ex: qm_cli -c llapi_add -a 00:90:4c:40:09:0e "
					"-d 1 -t 7 -m 20 -x 20 -r 20 -i 0\n");
			ret = BCME_ERROR;
			goto end;
		}

		/* Validate MAC */
		if (strlen(cmdarg->mac) > 0) {
			if (!ether_atoe(cmdarg->mac, (uchar *)&mac)) {
				QOSMGMT_ERROR("Invalid mac address (%s)\n", cmdarg->mac);
				ret = BCME_ERROR;
				goto end;
			}
			if (ETHER_ISNULLADDR(&mac)) {
				QOSMGMT_ERROR("NULL mac\n");
				ret = BCME_ERROR;
				goto end;
			}
		}

		/* Validate Direction */
		if ((cmdarg->dir != LSA_DL) && (cmdarg->dir != LSA_UL)) {
			QOSMGMT_ERROR("Invalid direction %d\n", cmdarg->dir);
			ret = BCME_ERROR;
			goto end;
		}
		/* Validate TID */
		if (cmdarg->tid >= NUMPRIO) {
			QOSMGMT_ERROR("Invalid tid %d\n", cmdarg->tid);
			ret = BCME_ERROR;
			goto end;
		}
		/* Validate source id */
		if ((cmdarg->src_id != LL_API_HOST) && (cmdarg->src_id != LL_API_ASR)) {
			QOSMGMT_ERROR("Invalid mean datarate %d\n", cmdarg->src_id);
			ret = BCME_ERROR;
			goto end;
		}
		QOSMGMT_PRINT("cmd:%d, mac:%s, dir:%d, tid:%d, min:%d, max:%d, "
			"mean:%d, src:%d, force:%d\n", cmdarg->cmd, cmdarg->mac, cmdarg->dir,
			cmdarg->tid, cmdarg->min_servintrvl, cmdarg->max_servintrvl,
			cmdarg->mean_datarate, cmdarg->src_id, cmdarg->force);
	}

	/* Validate Arguments for llapi del */
	if (cmdarg->cmd == QM_CMD_CLI_LLAPI_DEL) {
		if ((cmdarg->num_params != 5u) && (cmdarg->num_params != 6u)) {
			QOSMGMT_ERROR("Invalid number of args:%d, exp:%d\n",
					cmdarg->num_params, 5u);
			QOSMGMT_ERROR("ex: qm_cli -c llapi_del -a 00:90:4c:40:09:0e "
					"-d 1 -t 7 -i 0\n");
			ret = BCME_ERROR;
			goto end;
		}

		/* Validate MAC */
		if (strlen(cmdarg->mac) > 0) {
			if (!ether_atoe(cmdarg->mac, (uchar *)&mac)) {
				QOSMGMT_ERROR("Invalid mac address (%s)\n", cmdarg->mac);
				ret = BCME_ERROR;
				goto end;
			}
			if (ETHER_ISNULLADDR(&mac)) {
				QOSMGMT_ERROR("NULL mac\n");
				ret = BCME_ERROR;
				goto end;
			}
		}
		/* Validate Direction */
		if ((cmdarg->dir != LSA_DL) && (cmdarg->dir != LSA_UL)) {
			QOSMGMT_ERROR("Invalid direction %d\n", cmdarg->dir);
			ret = BCME_ERROR;
			goto end;
		}
		/* Validate TID */
		if (cmdarg->tid >= NUMPRIO) {
			QOSMGMT_ERROR("Invalid tid %d\n", cmdarg->tid);
			ret = BCME_ERROR;
			goto end;
		}
		/* Validate source id */
		if ((cmdarg->src_id != LL_API_HOST) && (cmdarg->src_id != LL_API_ASR)) {
			QOSMGMT_ERROR("Invalid mean datarate %d\n", cmdarg->src_id);
			ret = BCME_ERROR;
			goto end;
		}
		QOSMGMT_PRINT("cmd:%d, mac:%s, dir:%d, tid:%d, src:%d, force:%d\n",
			cmdarg->cmd, cmdarg->mac, cmdarg->dir,
			cmdarg->tid, cmdarg->src_id, cmdarg->force);
	}

#ifdef BCM_QOSMGMT_MULTIAP
	if (cmdarg->cmd == QM_CMD_CLI_SMART_HAUL) {
		if (cmdarg->subcmd_len == 0) {
			QOSMGMT_ERROR("No smarthaul cmd. ex: qm_cli -c smarthaul -s linkset\n");
			ret = BCME_ERROR;
			goto end;
		}
	}
#endif /* BCM_QOSMGMT_MULTIAP */

	/* Validate Arguments for msglevel */
	if (cmdarg->cmd == QM_CMD_CLI_MSGLEVEL) {
		if ((cmdarg->num_params != 1u) && (cmdarg->num_params != 2u)) {
			QOSMGMT_ERROR("Invalid number of args:%d, exp:%d or %d\n",
				cmdarg->num_params, 1u, 2u);
			QOSMGMT_ERROR("ex: qm_cli -c msglevel\n");
			QOSMGMT_ERROR("ex: qm_cli -c msglevel -z 0x6f\n");
			ret = BCME_ERROR;
			goto end;
		}
	}

	if (cmdarg->cmd == QM_CMD_CLI_DSCP_POLICY_REQ_ADD) {
		if (cmdarg->num_params < 3) {
			QOSMGMT_ERROR("Invalid number of args:%d, expected:%d\n",
				cmdarg->num_params, 3u);
			QOSMGMT_ERROR("ex: qm_cli -c policy_req_add -a <mac addr>"
				"-z <policy id string>\n");
			ret = BCME_ERROR;
			goto end;
		}
	}

	if (cmdarg->cmd == QM_CMD_CLI_DSCP_POLICY_REQ_DEL) {
		if (cmdarg->num_params < 3) {
			QOSMGMT_ERROR("Invalid number of args:%d, expected:%d\n",
				cmdarg->num_params, 3u);
			QOSMGMT_ERROR("ex: qm_cli -c policy_req_del -a <mac addr>"
				"-z <policy id string>\n");
			ret = BCME_ERROR;
			goto end;
		}
	}

	/* Validate Arguments for msglevel */
	if (cmdarg->cmd == QM_CMD_CLI_DUMP) {
		if (cmdarg->num_params != 1) {
			QOSMGMT_ERROR("Invalid number of args:%d, expected:%d \n",
				cmdarg->num_params, 1u);
			QOSMGMT_ERROR("ex: qm_cli -c dump\n");
			ret = BCME_ERROR;
			goto end;
		}
	}

	/* Validate Arguments for testmode */
	if (cmdarg->cmd == QM_CMD_CLI_TESTMODE) {
		if (cmdarg->num_params != 2u) {
			QOSMGMT_ERROR("Invalid number of args:%d, exp:%d\n",
				cmdarg->num_params, 2u);
			QOSMGMT_ERROR("ex: qm_cli -c testmode -z 0\n");
			ret = BCME_ERROR;
			goto end;
		}
	}

end:
	return ret;
}

/* create session to qosmgmt daemon -- return socket */
static int
qm_qosmgmt_cli_open(void)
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
qm_qosmgmt_cli_close(int sd)
{
	return close(sd);
}

static int
qm_qosmgmt_cli_sendto(int sd, int cmd_id, void *data, size_t datalen)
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
	memcpy((char *)(xtlv + 1), data, datalen);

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
qm_qosmgmt_cli_wait(int sd, int waitsec)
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
qm_qosmgmt_cli_recvfrom(int sd, void **repdata, size_t replen)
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
qm_qosmgmt_cli_dump_proc(int cmd, void *reqdata, size_t reqlen)
{
	int sd = BCME_ERROR, ret = BCME_ERROR, err_at = 0;
	char *resp1 = NULL;
	size_t replen = QOSMGMT_BUFSIZE_4K;

	sd = qm_qosmgmt_cli_open();
	if (sd == BCME_ERROR) {
		goto exit;
	}

	ret = qm_qosmgmt_cli_sendto(sd, cmd, reqdata, reqlen);
	if (ret == 0) {
		ret = BCME_ERROR;
		err_at = 1;
		goto exit;
	}

	ret = qm_qosmgmt_cli_wait(sd, QOSMGMT_TIMEOUT_SOCKET);
	if (ret == BCME_ERROR) {
		err_at = 2;
		goto exit;
	}

	while (TRUE) {
		if (resp1 != NULL) {
			bzero(resp1, replen);
		}
		ret = qm_qosmgmt_cli_recvfrom(sd, (void **)&resp1, replen);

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
		qm_qosmgmt_cli_close(sd);
	}

	if (resp1 != NULL) {
		MFREE(resp1);
	}

	if (ret == BCME_ERROR) {
		QOSMGMT_ERROR("%s:ret:%d, err_at:%d\n", __FUNCTION__, ret, err_at);
	}

	return ret;
}

static int
qm_qosmgmt_cli_send(int cmd, void *reqdata, size_t reqlen, void **repdata, size_t replen)
{
	int sd = BCME_ERROR;
	int ret = BCME_ERROR;
	int err_at = 0;

	sd = qm_qosmgmt_cli_open();
	if (sd == BCME_ERROR) {
		goto exit;
	}

	ret = qm_qosmgmt_cli_sendto(sd, cmd, reqdata, reqlen);
	if (ret == 0) {
		ret = BCME_ERROR;
		err_at = 1;
		goto exit;
	}

	ret = qm_qosmgmt_cli_wait(sd, QOSMGMT_TIMEOUT_SOCKET);
	if (ret == BCME_ERROR) {
		err_at = 2;
		goto exit;
	}

	ret = qm_qosmgmt_cli_recvfrom(sd, repdata, replen);
	if (ret == BCME_ERROR) {
		err_at = 3;
		goto exit;
	}

	/* success */
	ret = BCME_OK;

exit:
	if (sd >= 0) {
		qm_qosmgmt_cli_close(sd);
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
		lsa_api_params.force = cmdarg->force;

		if (cmdarg->cmd == QM_CMD_CLI_LLAPI_ADD) {
			lsa_api_params.min_servintrvl = cmdarg->min_servintrvl;
			lsa_api_params.max_servintrvl = cmdarg->max_servintrvl;
			lsa_api_params.mean_datarate = cmdarg->mean_datarate;
		}

		ret = qm_qosmgmt_cli_send(cmdarg->cmd, &lsa_api_params, sizeof(lsa_api_params),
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

		bzero(&dscp_params, sizeof(dscp_params));
		ether_atoe(cmdarg->mac, (uchar *)(&dscp_params.ea));
		memcpy(dscp_params.policy_id, cmdarg->generic_arg, cmdarg->generic_arg_len);
		ret = qm_qosmgmt_cli_send(cmdarg->cmd, &dscp_params, sizeof(dscp_params),
			(void **)&resp, 0);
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
		ret = qm_qosmgmt_cli_send(cmdarg->cmd, req_buf, req_len, (void **)&resp, 0);
		if (ret == BCME_ERROR) {
			QOSMGMT_ERROR("Error executing cli cmd\n");
			goto exit;
		}
		if (resp != NULL) {
			printf("%s\n", resp);
		}
	} else if (cmdarg->cmd == QM_CMD_CLI_RELOAD) {
		ret = qm_qosmgmt_cli_send(cmdarg->cmd, NULL, 0,
			(void **)&resp, 0);
	} else if ((cmdarg->cmd == QM_CMD_CLI_DUMP) &&
		(cmdarg->generic_arg == NULL)) {
		qm_qosmgmt_cli_dump_proc(cmdarg->cmd, NULL, 0);
	}
#endif /* BCM_QOSMGMT_MULTIAP */

	if (cmdarg->cmd == QM_CMD_CLI_MSGLEVEL) {
		int msglevel = 0;
		int i;
		char *endptr;

		if (cmdarg->generic_arg == NULL) {
			/* get */
			ret = qm_qosmgmt_cli_send(cmdarg->cmd, NULL, 0, (void **)&resp, 0);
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

			ret = qm_qosmgmt_cli_send(cmdarg->cmd, &msglevel, sizeof(msglevel),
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

			ret = qm_qosmgmt_cli_send(cmdarg->cmd, &level, sizeof(level),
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
		ret = qm_qosmgmt_cli_send(cmdarg->cmd, NULL, 0, (void **)&resp, 0);
		if (ret == BCME_ERROR) {
			QOSMGMT_ERROR("Error executing cli cmd\n\n");
			goto exit;
		}
		if (resp != NULL) {
			printf("Version: %s\n\n", resp);
		}
	}

	if (cmdarg->cmd == QM_CMD_CLI_USER_CMD) {
		ret = qm_qosmgmt_cli_send(cmdarg->cmd, NULL, 0, (void **)&resp, 0);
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
	if (ret != BCME_OK) {
		qm_usage();
	}
	return ret;
}
