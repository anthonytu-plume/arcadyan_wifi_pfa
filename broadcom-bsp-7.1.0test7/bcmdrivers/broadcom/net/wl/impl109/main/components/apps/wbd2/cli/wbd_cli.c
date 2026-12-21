/*
 * WBD Command Line Interface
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
 * $Id: wbd_cli.c 858103 2025-07-08 10:01:51Z $
 */

#include <getopt.h>

#include "wbd.h"
#include "wbd_shared.h"
#include "wbd_com.h"
#include "wbd_sock_utility.h"
#include "wbd_json_utility.h"

#define MAX_COMMAND_BUF	1024
#define WBD_MAX_ARG_LEN 32
#define WBD_TIMEOUT_POLL_AP_METRICS	6   /* Timeout to stop Polling for AP Metrics Resp */
#define WBD_USLEEP_POLL_AP_METREICS	500 /* Millisec sleep bet each Poll iter for AP Metrics */

#define VALIDATE_ARG_ONLY_ONE(cmdarg) \
	(((strlen((cmdarg)->mac) > 0) && \
		(strlen((cmdarg)->bssid) <= 0) && (strlen((cmdarg)->almac) <= 0)) || \
	((strlen((cmdarg)->bssid) > 0) && \
		(strlen((cmdarg)->mac) <= 0) && (strlen((cmdarg)->almac) <= 0)) || \
	((strlen((cmdarg)->almac) > 0) && \
		(strlen((cmdarg)->mac) <= 0) && (strlen((cmdarg)->bssid) <= 0)))

typedef struct cmdargs {
	wbd_cli_cmd_type_t cmd;
	wbd_cli_sub_cmd_type_t sub_cmd;
	char mac[ETHER_ADDR_LEN * 3];
	char bssid[ETHER_ADDR_LEN * 3];
	char almac[ETHER_ADDR_LEN * 3];
	int band;
	int priority;
	short use_master;
	chanspec_t chanspec;
	int msglevel;
	int flags;
	int disable;
	char ssid[IEEE1905_MAX_SSID_LEN + 1];
	char *uri;
} cmdargs_t;

#define WBD_CLI_PRINT(fmt, arg...) printf("CLI >> "fmt, ##arg)

unsigned int wbd_msglevel = WBD_DEBUG_DEFAULT;
char g_wbd_process_name[WBD_MAX_PROCESS_NAME];
wbd_info_t *g_wbdinfo = NULL;

#ifdef WBD_USE_STUBS
extern void wbd_test(int argc, char *argv[]);
#endif /* WBD_USE_STUBS */

static void
wbd_usage()
{
	printf("usage: wb_cli <options> [ <value>]\n"
			"options are:\n"
			"	-m, --master	Issue the command to Master\n"
			"	-s, --slave	Issue the command to Slave\n"
			"	-a, --mac	Provide Mac Address\n"
			"	-b, --bssid	Provide BSSID\n"
			"	-r, --almac	Provide AL Mac Address\n"
			"	-g, --band	Provide Band : 1(for 2G), 2(for 5G Low),"
						" 3(for 5G High)\n"
			"	-p, --priority	Provide Priority\n"
			"	-e, --clear	Clear the entries. Used along with logs command\n"
			"	-t  --test	Stub Testing\n"
			"	-l, --level	Set Message Level\n"
			"	-f, --force	Force a Command\n"
			"	-d, --disable	Enable or Disable : 0(Enable), 1(Disable)\n"
			"	-u, --uri	Uniform Resorce Identifier/Locator \n"
			"	-S, --ssid	Provide SSID \n"
			"	-h, --help	Help\n"
			"\n"
			"Master Commands are:\n"
			"	version		Displays the version of WBD\n"
			"	info		Displays full Blanket information of all Slaves\n"
			"			with their associated and monitored Clients\n"
			"	slavelist	Displays all Blanket Slaves\n"
			"	clientlist	Displays all Blanket Clients associated\n"
			"			to every Slave\n"
			"	steer		Steer the client from one Slave to other Slave\n"
			"			Ex : wb_cli -m steer -a mac -b bssid\n"
			"	logs		Displays log messages of Blanket\n"
			"	msglevel	Set Message Level\n"
			"	bhopt		Enable/Disable Backhaul Optimization\n"
			"	exit		Exits the master applicantion\n"
			"	reload		Reload the application to take new configuration\n"
			"	dppbootstrap	Set the DPP bootstrap info of the enrollee agent "
						"to be onboarded\n"
			"			Ex : wb_cli -m dppbootstrap -u <URI> [-s <SSID>]\n"
			"	hsreload	Reload Controller's standalone Hostapd\n"
#ifdef WBD_DATAELMS
			"	dataelms	Collect and display Data Elements data model that\n"
			"			complied with WFA DE\n"
#endif /* WBD_DATAELMS */
			"\n"
			"Slave Commands are:\n"
			"	version		Displays the version of WBD\n"
			"	info		Displays full Slave information\n"
			"			with its associated and monitored Clients\n"
			"	slavelist	Displays Slave's information\n"
			"	clientlist	Displays all associated STAs to this Slave\n"
			"	monitorlist	Lists all monitored STAs by this Slave\n"
			"	monitoradd	Adds a STA to be monitored by this Slave\n"
			"			Ex : wb_cli -s monitoradd -a mac -b bssid\n"
			"	monitordel	Deletes a STA from monitored if MAC is provided,\n"
			"			else deletes all STAs from monitor\n"
			"	msglevel	Set Message Level\n"
			"	dppchirp	Start/Stop DPP Chirping on All bSTA Radios\n"
			"			Ex : wb_cli -s dppchirp -d 0/1\n"
			"	hsreload	Reload Agent's standalone Hostapd/Supplicant\n"
			"	dpprelay	Enable/Disable DPP Relay. If disabled it will not\n"
			"			accept DPP chirp from hostapd\n"
			"\n");
}

/* WBD CLI TCP Client */
static int
wbd_cli_send(char *clidata, int portno, uint flags)
{
	int ret = WBDE_OK, rcv_ret = 0;
	int sockfd = INVALID_SOCKET;
	char *read_buf = NULL;

	/* Connect to the server */
	sockfd = wbd_connect_to_server(WBD_LOOPBACK_IP, portno);
	if (sockfd == INVALID_SOCKET) {
		WBD_CLI_PRINT("Failed to connect\n");
		return WBDE_SOCK_ERROR;
	}

	/* Send the data */
	if (wbd_socket_send_data(sockfd, clidata, strlen(clidata)+1) <= 0) {
		ret = WBDE_SOCK_ERROR;
		WBD_CLI_PRINT("Failed to send\n");
		goto exit;
	}

	/* Get the response from the server */
	rcv_ret = wbd_socket_recv_data(sockfd, &read_buf);
	if ((rcv_ret <= 0) || (read_buf == NULL)) {
		ret = WBDE_SOCK_ERROR;
		WBD_CLI_PRINT("Failed to recieve\n");
		goto exit;
	}
	if (flags & WBD_CLI_FLAGS_QUERY) {
		sscanf(read_buf, "%d", &ret);
	} else {
		fputs(read_buf, stdout);
	}

exit:
	wbd_close_socket(&sockfd);
	if (read_buf)
		free(read_buf);

	return ret;
}

/* Parse the commandline parameters and populate the structure cmdarg with the command
 * and parameters if any
 */
static int
wbd_cli_parse_opt(int argc, char *argv[], cmdargs_t *cmdarg)
{
	int ret = WBDE_OK;
	int c, found = 0;

	bzero(cmdarg, sizeof(*cmdarg));
	cmdarg->use_master = 1;
	cmdarg->cmd = -1;

	static struct option long_options[] = {
		{"slave",	required_argument,	0, 's'},
		{"master",	required_argument,	0, 'm'},
		{"mac",		required_argument,	0, 'a'},
		{"almac",	required_argument,	0, 'r'},
		{"priority",	required_argument,	0, 'p'},
		{"bssid",	required_argument,	0, 'b'},
		{"chanspec",	required_argument,	0, 'c'},
		{"band",	required_argument,	0, 'g'},
		{"test",	required_argument,	0, 't'},
		{"level",	required_argument,	0, 'l'},
		{"disable",	required_argument,	0, 'd'},
		{"force",	no_argument,		0, 'f'},
		{"clear",	no_argument,		0, 'e'},
		{"help",	no_argument,		0, 'h'},
		{0,		0,			0, 0}

	};

	while (1) {
		int option_index = 0;
		c = getopt_long(argc, argv, "s:m:a:r:p:b:c:g:t:l:d:u:S:feh",
			long_options, &option_index);
		if (c == -1) {
			if (found == 0) {
				wbd_usage();
				exit(1);
			}
			goto end;
		}

		found = 1;
		switch (c) {
			case 's' :
				cmdarg->use_master = 0;
				cmdarg->cmd = wbd_get_cli_command_id(optarg);
				break;

			case 'm' :
				cmdarg->use_master = 1;
				cmdarg->cmd = wbd_get_cli_command_id(optarg);
				break;
			case 'a' :
				WBDSTRNCPY(cmdarg->mac, optarg, sizeof(cmdarg->mac));
				break;

			case 'r' :
				WBDSTRNCPY(cmdarg->almac, optarg, sizeof(cmdarg->almac));
				break;

			case 'p' :
				cmdarg->priority = atoi(optarg);
				break;

			case 'b' :
				WBDSTRNCPY(cmdarg->bssid, optarg, sizeof(cmdarg->bssid));
				break;

			case 'g' :
				cmdarg->band = atoi(optarg);
				break;

			case 'c' :
				cmdarg->chanspec = strtoul(optarg, NULL, 0);
				break;

			case 'f' :
				cmdarg->flags |= WBD_CLI_FLAGS_FORCE;
				break;

			case 'e' :
				cmdarg->flags |= WBD_CLI_CLEAR_LOGS;
				break;

			case 't' :
#ifdef WBD_USE_STUBS
				wbd_test(argc, argv);
#endif /* WBD_USE_STUBS */
				exit(1);

			case 'l' :
				cmdarg->msglevel = strtoul(optarg, NULL, 0);
				break;

			case 'd' :
				cmdarg->disable = strtoul(optarg, NULL, 0);
				break;
			case 'u' :
				cmdarg->uri = strdup(optarg);
				WBD_ASSERT_ARG(cmdarg->uri, WBDE_MALLOC_FL);
				break;
			case 'S' :
				WBDSTRNCPY(cmdarg->ssid, optarg, sizeof(cmdarg->ssid));
				break;
			default :
				wbd_usage();
				exit(1);
		}
	}

end:
	return ret;
}

/* Validates the commands and its arguments */
static int
wbd_cli_validate_cmdarg(cmdargs_t *cmdarg)
{
	int ret = WBDE_OK;
	struct ether_addr mac, bssid;

	/* Validate Arguments for Band value, if given */
	if (cmdarg->band && !WBD_BAND_VALID((cmdarg->band))) {
		ret = WBDE_CLI_INV_BAND;
	}

	/* Validate Arguments for MAC value, if given */
	if (strlen(cmdarg->mac) > 0) {
		/* Get & Validate MAC */
		WBD_GET_VALID_MAC(cmdarg->mac, &mac, "", WBDE_CLI_INV_MAC);
	}

	/* Validate Arguments for BSSID value, if given */
	if (strlen(cmdarg->bssid) > 0) {
		/* Get & Validate BSSID */
		WBD_GET_VALID_MAC(cmdarg->bssid, &bssid, "", WBDE_CLI_INV_BSSID);
	}

	/* Validate Arguments for STEER Command */
	if (cmdarg->cmd == WBD_CMD_CLI_STEER) {
		/* It should be sent to Master */
		if (cmdarg->use_master == 0)
			ret = WBDE_CLI_INV_SLAVE_CMD;
		else if (strlen(cmdarg->mac) <= 0)
			ret = WBDE_CLI_INV_MAC;
		else if (strlen(cmdarg->bssid) <= 0)
			ret = WBDE_CLI_INV_BSSID;
	}

	/* Validate Arguments for STAMON Commands */
	if (cmdarg->cmd == WBD_CMD_CLI_MONITORADD ||
		cmdarg->cmd == WBD_CMD_CLI_MONITORDEL ||
		cmdarg->cmd == WBD_CMD_CLI_MONITORLIST) {
		/* It should be sent to Slave */
		if (cmdarg->use_master != 0)
			ret = WBDE_CLI_INV_MASTER_CMD;
		else if (strlen(cmdarg->bssid) <= 0)
			ret = WBDE_CLI_INV_BSSID;
	}

	/* Validate Arguments for backhaul optimization enable/disable command */
	if (cmdarg->cmd == WBD_CMD_CLI_BHOPT) {
		if (cmdarg->use_master == 0) {
			ret = WBDE_CLI_INV_SLAVE_CMD;
		}
	}

	/* Validate Arguments for exit command */
	if (cmdarg->cmd == WBD_CMD_CLI_EXIT) {
		if (cmdarg->use_master == 0) {
			ret = WBDE_CLI_INV_SLAVE_CMD;
		}
	}

	/* Validate Arguments for reload command */
	if (cmdarg->cmd == WBD_CMD_CLI_RELOAD) {
		if (cmdarg->use_master == 0) {
			ret = WBDE_CLI_INV_SLAVE_CMD;
		}
	}

	/* Validate Arguments for CLIENTLIST command on Master */
	if (cmdarg->cmd == WBD_CMD_CLI_CLIENTLIST) {
		if ((cmdarg->use_master) &&
			!VALIDATE_ARG_ONLY_ONE((cmdarg))) {
			ret = WBDE_CLI_INV_ONLY_ONE;
		}
	}

	/* Validate Arguments for dppbootstrap command */
	if (cmdarg->cmd == WBD_CMD_CLI_DPPBOOTSTRAP) {
		if (cmdarg->use_master == 0) {
			ret = WBDE_CLI_INV_SLAVE_CMD;
		}
	}

	/* Validate Arguments for dppchirp command */
	if (cmdarg->cmd == WBD_CMD_CLI_DPP_CHIRP) {
		if (cmdarg->use_master == 1) {
			ret = WBDE_CLI_INV_MASTER_CMD;
		}
	}

#ifdef WBD_DATAELMS
	/* Validate Arguments for dataelms command */
	if (cmdarg->cmd == WBD_CMD_CLI_DATAELEMS) {
		if (cmdarg->use_master == 0) {
			ret = WBDE_CLI_INV_SLAVE_CMD;
		}
	}
#endif /* WBD_DATAELMS */

	/* Validate Arguments for DPP Relay enable/disable command */
	if (cmdarg->cmd == WBD_CMD_CLI_DPP_RELAY) {
		if (cmdarg->use_master == 1) {
			ret = WBDE_CLI_INV_MASTER_CMD;
		}
	}

end:
	if (ret != WBDE_OK) {
		WBD_CLI_PRINT("Improper Arguments. Error : %s\n", wbderrorstr(ret));
		wbd_usage();
		exit(1);
	}

	return ret;
}

/* Process the command requested by the command-line */
static int
wbd_cli_process(cmdargs_t *cmdarg)
{
	int ret = WBDE_OK;
	wbd_cli_send_data_t clidata;
	char *data;

	if (cmdarg->cmd == -1) {
		wbd_usage();
		exit(1);
	}

	bzero(&clidata, sizeof(clidata));
	clidata.cmd = cmdarg->cmd;
	clidata.sub_cmd = cmdarg->sub_cmd;
	memcpy(clidata.mac, cmdarg->mac, sizeof(clidata.mac)-1);
	memcpy(clidata.bssid, cmdarg->bssid, sizeof(clidata.bssid)-1);
	memcpy(clidata.almac, cmdarg->almac, sizeof(clidata.almac)-1);
	clidata.priority = cmdarg->priority;
	clidata.band = cmdarg->band;
	clidata.flags |= cmdarg->flags;
	clidata.msglevel = cmdarg->msglevel;
	clidata.disable = cmdarg->disable;
	memcpy(clidata.ssid, cmdarg->ssid, sizeof(clidata.ssid)-1);
	clidata.uri = cmdarg->uri;

	data = (char*)wbd_json_create_cli_cmd((void*)&clidata);
	WBD_ASSERT_ARG(data, WBDE_JSON_ERROR);

	if (cmdarg->use_master)
		ret = wbd_cli_send(data, EAPD_WKSP_WBD_TCP_MASTERCLI_PORT, cmdarg->flags);
	else
		ret = wbd_cli_send(data, EAPD_WKSP_WBD_TCP_SLAVECLI_PORT, cmdarg->flags);

end:
	if (data) {
		free(data);
	}
	return ret;
}

/* Special Processing for CLIENTLIST command with -f option */
static int
wbd_cli_process_clientlist(cmdargs_t *cmdarg)
{
	int ret = WBDE_OK;
	time_t ts_apm_query_sent = time(NULL);

	/* [1] FIRST call of API wbd_cli_process : clientlist with FORCE option :
	 * SEND : wb_cli asks Controller Daemon to Send AP Metric Query to Agent
	 * This is done by : wb_cli sending clientlist with FORCE option - Exposed to user
	 * Read Buffer will have Dummy data to be printed as CLI Output
	 */
	wbd_cli_process(cmdarg);
	cmdarg->flags &= ~WBD_CLI_FLAGS_FORCE;

	/* [2] SECOND call of API wbd_cli_process : clientlist with QUERY option :
	 * QUERY : wb_cli asks Controller Daemon to Compare
	 * APMetrics query_ts with Received stats_ts, and Get the Result.
	 * This is done by : wb_cli sending clientlist with QUERY option - NOT Exposed to user
	 * Read Buffer will have Compare TS Result, sscanf it : No data to be printed as CLI Output
	 */
	cmdarg->flags |= WBD_CLI_FLAGS_QUERY;
	/* POLL : Until updated stats are not received in AP Metrics Response - This is done by
	 * wb_cli in a Loop do QUERY, until stats_timestamp >= query_timestamp OR Poll Timeout
	 */
	while (wbd_cli_process(cmdarg)) {
		time_t now = time(NULL);

		/* If AP Metrics Response not revcd till timeout, Exit Polling */
		if ((now - ts_apm_query_sent) >= WBD_TIMEOUT_POLL_AP_METRICS) {
			WBD_CLI_PRINT("Error : AP Metrics Response not"
				" received in %d sec\n", WBD_TIMEOUT_POLL_AP_METRICS);
			break;
		}
		/* Millisec sleep bet each Polling iter for AP Metrics Resp */
		usleep(WBD_USLEEP_POLL_AP_METREICS);
	}
	cmdarg->flags &= ~WBD_CLI_FLAGS_QUERY;

	/* [3] THIRD call of API wbd_cli_process : clientlist without any options :
	 * PRINT : wb_cli asks Controller Daemon to get print buffer with Updated STA stats
	 * This is done by : wb_cli sending clientlist without any options - Exposed to user also
	 * Read Buffer will have Updated STA stats to be printed as CLI Output
	 */
	ret = wbd_cli_process(cmdarg);
	WBD_ASSERT();
end:
	return ret;
}

int
main(int argc, char **argv)
{
	int ret = WBDE_OK;
	cmdargs_t cmdarg;

	/* Set Process Name */
	snprintf(g_wbd_process_name, sizeof(g_wbd_process_name), "wb_cli");

	ret = wbd_cli_parse_opt(argc, argv, &cmdarg);
	WBD_ASSERT();

	ret = wbd_cli_validate_cmdarg(&cmdarg);
	WBD_ASSERT();

	/* Special Processing for CLIENTLIST command with -f option */
	if ((cmdarg.cmd == WBD_CMD_CLI_CLIENTLIST) &&
		(cmdarg.flags & WBD_CLI_FLAGS_FORCE) && cmdarg.use_master) {
		ret = wbd_cli_process_clientlist(&cmdarg);
		WBD_ASSERT();
		goto end;
	}

	ret = wbd_cli_process(&cmdarg);
	WBD_ASSERT();

end:
	if (cmdarg.uri) {
		free(cmdarg.uri);
	}
	return ret;
}
