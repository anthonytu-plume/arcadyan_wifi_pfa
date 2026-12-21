/*
 * wl pasn command module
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
 * $Id: wluc_pasn.c 877811 2026-08-23 21:37:16Z $
 */

#include <wlioctl.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <wlioctl.h>
#include <pasn_ioctl.h>
#include "wlu_common.h"
#include "wlu.h"
#include <bcmwifi_rspec.h>

#if defined(__linux__)
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <net/if.h>
#include <linux/if_packet.h>
#endif /* __linux__ */

#include <miniopt.h>
#include <errno.h>

#ifdef PASN_NOT_YET
#define PASN_WFA_CTT 1
#endif /* PASN_NOT_YET */

enum {
	WL_PASN_SUBCMD_GLOBAL	= 1,	/* Configuration is applicable to global. */
	WL_PASN_SUBCMD_SESSION	= 2	/* Configuration is applicable to session. */
};
#define WL_PASN_SUBCMD_ALL (WL_PASN_SUBCMD_GLOBAL | WL_PASN_SUBCMD_SESSION)

/* Pasn iovar subcommands are non-batched commands and is handled by common bcm iov functions.
 * The input buffer is constructed with wl_pasn_iov_t and parsed with bcm_iov_buf_t in FW.
 * Hence the len in wl_pasn_iov_t includes the id field and following data,
 * and the header size contains version, len, cmd fields in wl_pasn_iov_t.
 */
#define PASN_HDR_SIZE	OFFSETOF(wl_pasn_iov_t, id)

typedef struct wl_pasn_sub_cmd wl_pasn_sub_cmd_t;

typedef int (pasn_cmd_handler_t)(void *wl, const wl_pasn_sub_cmd_t *cmd,
	wl_pasn_session_id_t sid, char **argv);

/*
 * pasn sub-commands list entry
 */
struct wl_pasn_sub_cmd {
	char *name;
	pasn_cmd_handler_t *handler;
	wl_pasn_cmd_t cmd_id;
	uint16 flag;
	char *helpmsg;
};

#define PASN_PARAMS_USAGE	\
"\nUsage: wl [-i <ifname>] pasn [session id] sub-command [options]\n" \
"\tifname: PASN is supported on STA and AP.\n" \
"\tsession id: The id number of PASN session. If it is not specified, " \
"the configuration is applied to PASN common.\n" \
"\tsub-command:\n" \
"\t\tenable: enable PASN on interface.\n" \
"\t\tdisable: disable PASN on interface.\n" \
"\t\tevent-mask: PASN events subscription.\n" \
"\t\tkey-idle-time: PASN key will be expired if not used in idle-time seconds.\n" \
"\t\tsessions: List session id of active PASN sessions.\n" \
"\t\tinfo: Dump PASN global/session information.\n" \
"\t\tcrypto-group: PASN finite cyclic group list configuration.\n" \
"\t\tauth-policy: PASN authentication policy configuration.\n" \
"\t\tkey-lifetime: PASN PTK lifetime configuration. Unit: minutes.\n" \
"\t\tflags: PASN session flags configuration.\n" \
"\t\tpeer_addr: PASN authentication session peer mac address.\n" \
"\t\tlocal_addr: PASN authentication session local mac address.\n" \
"\t\tchanspec: Chanspec of peer.\n" \
"\t\tstart: Start PASN authentication session.\n" \
"\t\tstop: Stop PASN authentication session.\n" \
"\t\tdelete: Delete authentication session.\n" \
"\tType -h sub-command for more help information.\n"

static cmd_func_t wl_pasn;
static pasn_cmd_handler_t wl_pasn_subcmd_set;
static pasn_cmd_handler_t wl_pasn_subcmd_config;
static pasn_cmd_handler_t wl_pasn_subcmd_get_info;

static cmd_t wl_pasn_cmds[] = {
	{"pasn", wl_pasn, WLC_GET_VAR, WLC_SET_VAR, PASN_PARAMS_USAGE},
	{ NULL, NULL, 0, 0, NULL },
};

static const wl_pasn_sub_cmd_t pasn_subcmd_lists[] = {
	{"version", wl_pasn_subcmd_get_info, WL_PASN_CMD_GET_VERSION, WL_PASN_SUBCMD_GLOBAL,
	"Usage: wl pasn version\n"},
	{"enable", wl_pasn_subcmd_set, WL_PASN_CMD_ENABLE, WL_PASN_SUBCMD_GLOBAL,
	"Usage: wl pasn enable\n"},
	{"disable", wl_pasn_subcmd_set, WL_PASN_CMD_DISABLE, WL_PASN_SUBCMD_GLOBAL,
	"Usage: wl pasn disable\n"},
	{"event-mask", wl_pasn_subcmd_config, WL_PASN_CMD_EVENT_MASK, WL_PASN_SUBCMD_GLOBAL,
	"Usage: wl pasn event-mask [mask]\n"},
	{"key-idle-time", wl_pasn_subcmd_config, WL_PASN_CMD_KEY_IDLE_TIME, WL_PASN_SUBCMD_GLOBAL,
	"Usage: wl pasn key-idle-time [seconds]\n"},
	{"crypto-group", wl_pasn_subcmd_config, WL_PASN_CMD_CONFIG_GROUP, WL_PASN_SUBCMD_ALL,
	"Usage: wl pasn [session id] crypto-group [iana id 1] [iana id 2] ... [iana id 6]\n"
	"Group IANA id: 19 20 21\n"
	"\tExample: wl pasn crypto-group 19\n"
	"\tExample: wl -i eth1 pasn 1 crypto-group 19 20\n"},
	{"auth-policy", wl_pasn_subcmd_config, WL_PASN_CMD_CONFIG_POLICY, WL_PASN_SUBCMD_ALL,
	"Usage: wl pasn [session id] auth-policy [policy parameter 1] [policy parameter 2] "
	"[policy parameter 3]\npolicy parameter:\n"
	"\tallow_no_pmksa: Allow PASN authentication to be a non-RSNA protocol. "
	"PMKSA is not required.\n"
	"\tuse_pmksa: PASN authentication will leverage a cached PMK.\n"
	"\tsetup_pmksa: PASN authentication will leverage a cached PMK. "
	"If PMKSA does not exist, it allows a PMKSA to be established by tunneling "
	"SAE/FILS/FBT protocal data.\n\tExample: wl pasn auth-policy use_pmksa\n"
	"\tExample: wl -i eth1 pasn 1 auth-policy use_pmksa allow_no_pmksa\n"},
	{"key-lifetime", wl_pasn_subcmd_config, WL_PASN_CMD_CONFIG_KEY_LIFETIME_MIN,
	WL_PASN_SUBCMD_ALL,
	"Usage: wl pasn [session id] key-lifetime [minutes]\n"},
	{"flags", wl_pasn_subcmd_config, WL_PASN_CMD_CONFIG_FLAGS, WL_PASN_SUBCMD_SESSION,
	"Usage: wl pasn <session id> flags [+|-]<string>\n"
	"\tSession flags string:\n"
	"\tdel_on_err: session will be automatically deleted if err occurs.\n"},
	{"peer_addr", wl_pasn_subcmd_config, WL_PASN_CMD_CONFIG_PEER_ADDR, WL_PASN_SUBCMD_SESSION,
	"Usage: wl pasn <session id> peer_addr [XX:XX:XX:XX:XX:XX]\n"
	"session id is mandatory.\n"},
	{"local_addr", wl_pasn_subcmd_config, WL_PASN_CMD_CONFIG_LOCAL_ADDR, WL_PASN_SUBCMD_SESSION,
	"Usage: wl pasn <session id> local_addr [XX:XX:XX:XX:XX:XX]\n"
	"session id is mandatory.\n"},
	{"chanspec", wl_pasn_subcmd_config, WL_PASN_CMD_CONFIG_CHANSPEC, WL_PASN_SUBCMD_SESSION,
	"Usage: wl pasn <session id> chanspec [channel/bandwidth]\n"
	"session id is mandatory.\n"},
	{"start", wl_pasn_subcmd_set, WL_PASN_CMD_START, WL_PASN_SUBCMD_SESSION,
	"Usage: wl pasn <session id> start\n"
	"session id is mandatory.\n"},
	{"stop", wl_pasn_subcmd_set, WL_PASN_CMD_STOP, WL_PASN_SUBCMD_SESSION,
	"Usage: wl pasn <session id> stop\n"
	"session id is mandatory.\n"},
	{"delete", wl_pasn_subcmd_set, WL_PASN_CMD_DELETE, WL_PASN_SUBCMD_SESSION,
	"Usage: wl pasn <session id> delete\n"
	"session id is mandatory.\n"},
	{"info", wl_pasn_subcmd_get_info, WL_PASN_CMD_GET_INFO, WL_PASN_SUBCMD_ALL,
	"Usage: wl pasn [session id] info\n"},
	{"sessions", wl_pasn_subcmd_config, WL_PASN_CMD_LIST_SESSIONS, WL_PASN_SUBCMD_GLOBAL,
	"Usage: wl pasn sessions\n"},
#ifdef PASN_WFA_CTT
	{"key_info", wl_pasn_subcmd_get_info, WL_PASN_CMD_GET_KEY_INFO, WL_PASN_SUBCMD_SESSION,
	"Usage: wl pasn <session id> key_info\n"
	"session id is mandatory.\n"},
	{"test", wl_pasn_subcmd_config, WL_PASN_CMD_TEST, WL_PASN_SUBCMD_ALL,
	"Usage: wl pasn <session id> test\n"},
#endif /* PASN_WFA_CTT */
	{NULL, NULL, 0, 0, NULL}
};

typedef struct wl_pasn_config_params {
	char *name;
	uint16 value;
	uint16 cmd_id;
	uint16 flag;
} wl_pasn_config_params_t;

static const wl_pasn_config_params_t pasn_config_parms[] = {
	{"allow_no_pmksa", WL_PASN_POLICY_ALLOW_NO_PMKSA, WL_PASN_CMD_CONFIG_POLICY,
	WL_PASN_SUBCMD_ALL},
	{"use_pmksa", WL_PASN_POLICY_USE_PMKSA, WL_PASN_CMD_CONFIG_POLICY, WL_PASN_SUBCMD_ALL},
	{"setup_pmksa", WL_PASN_POLICY_SETUP_PMKSA, WL_PASN_CMD_CONFIG_POLICY, WL_PASN_SUBCMD_ALL},
	{"del_on_err", WL_PASN_SESSION_FLAG_DELETE_ON_ERR, WL_PASN_CMD_CONFIG_FLAGS,
	WL_PASN_SUBCMD_SESSION},
#ifdef PASN_WFA_CTT
	{"none", WL_PASN_CMD_TEST_NONE, WL_PASN_CMD_TEST, WL_PASN_SUBCMD_ALL},
	{"invalid_mic", WL_PASN_CMD_TEST_INVALID_MIC, WL_PASN_CMD_TEST, WL_PASN_SUBCMD_ALL},
	{"deauth", WL_PASN_CMD_TEST_DEAUTH, WL_PASN_CMD_TEST, WL_PASN_SUBCMD_SESSION},
#endif /* PASN_WFA_CTT */
	{NULL, 0, 0, 0},
};

#define WL_PASN_EVENT_LAST (WL_PASN_EVENT_REQUEST + 1)
static const char *wl_pasn_event_type_strmap[WL_PASN_EVENT_LAST] = {
	"RESERVED",	// WL_PASN_EVENT_NONE
	"CREATED",	// WL_PASN_EVENT_CREATED
	"STARTED",	// WL_PASN_EVENT_STARTED
	"SCHED_WAIT",	// WL_PASN_EVENT_SCHED_WAIT
	"DATA_WAIT",	// WL_PASN_EVENT_DATA_WAIT
	"ACK_WAIT",	// WL_PASN_EVENT_ACK_WAIT
	"AUTH_WAIT",	// WL_PASN_EVENT_AUTH_WAIT
	"COME_BACL",	// WL_PASN_EVENT_COME_BACK
	"DESTROYED",	// WL_PASN_EVENT_DESTROYED
	"DONE",		// WL_PASN_EVENT_DONE
	"REQUEST"	// WL_PASN_EVENT_REQUEST
};

static const char *wl_pasn_state_strmap[WL_PASN_STATE_DONE + 1] = {
	"IDLE",		// WL_PASN_STATE_IDLE
	"INIT",		// WL_PASN_STATE_INIT
	"SCHED_WAIT",	// WL_PASN_STATE_SCHED_WAIT
	"DATA_WAIT_AUTH_SEQ_1",	// WL_PASN_STATE_DATA_WAIT_1
	"ACK_WAIT_AUTH_SEQ_1",	// WL_PASN_STATE_WAIT_ACK_1
	"RX_WAIT_AUTH_SEQ_2",	// WL_PASN_STATE_WAIT_AUTH_2
	"DATA_WAIT_AUTH_SEQ_3",	// WL_PASN_STATE_DATA_WAIT_3
	"ACK_WAIT_AUTH_SEQ_3",	// WL_PASN_STATE_WAIT_ACK_3
	"COME_BACK",		// WL_PASN_STATE_COME_BACK
	"DATA_WAIT_AUTH_SEQ_2",	// WL_PASN_STATE_DATA_WAIT_2
	"ACK_WAIT_AUTH_SEQ_2",	// WL_PASN_STATE_WAIT_ACK_2
	"RX_WAIT_AUTH_SEQ_3",	// WL_PASN_STATE_WAIT_AUTH_3
	"DONE"			// WL_PASN_STATE_DONE
};

static void pasn_print_policy(wl_pasn_policy_t policy);
static int pasn_print_group(uint8 *data, int data_len);
static int pasn_print_active_sessions(uint8 *data, int data_len);
static void pasn_print_session_flags(wl_pasn_session_flags_t flags);

/* module initialization */
void
wluc_pasn_module_init(void)
{
	(void)g_swap;

	/* register pasn commands */
	wl_module_cmds_register(wl_pasn_cmds);
}

static void
pasn_iov_fill_header(wl_pasn_iov_t *pasn_iov, wl_pasn_cmd_t cmd_id, wl_pasn_session_id_t sid)
{
	if (pasn_iov) {
		pasn_iov->version = WL_PASN_VERSION_1;
		pasn_iov->len = sizeof(wl_pasn_session_id_t);
		pasn_iov->cmd = cmd_id;
		pasn_iov->id = sid;
	}
}

const wl_pasn_sub_cmd_t *
pasn_get_subcmd_info(char *cmdname)
{
	const wl_pasn_sub_cmd_t *p_subcmd_info = &pasn_subcmd_lists[0];
	while (p_subcmd_info->name != NULL) {
		if (stricmp(p_subcmd_info->name, cmdname) == 0) {
			return p_subcmd_info;
		}
		p_subcmd_info++;
	}

	return NULL;
}

int32
pasn_get_config_param_value(uint16 cmd_id, char *strname, uint16 flags)
{
	const wl_pasn_config_params_t *p_config_params = &pasn_config_parms[0];
	while (p_config_params->name != NULL) {
		if ((p_config_params->cmd_id == cmd_id) &&
			(stricmp(p_config_params->name, strname) == 0) &&
			(flags & p_config_params->flag)) {
			return p_config_params->value;
		}
		p_config_params++;
	}

	return -1;
}

char*
pasn_get_config_param_name(uint16 cmd_id, uint32 value)
{
	const wl_pasn_config_params_t *p_config_params = &pasn_config_parms[0];
	while (p_config_params->name != NULL) {
		if ((p_config_params->cmd_id == cmd_id) &&
			(p_config_params->value == value)) {
			return p_config_params->name;
		}
		p_config_params++;
	}

	return 0;
}

/* main control function */
static int
wl_pasn(void *wl, cmd_t *cmd, char **argv)
{
	const wl_pasn_sub_cmd_t *pasn_cmd = NULL;
	int ret = BCME_USAGE_ERROR;
	wl_pasn_session_id_t sid = 0;
	/* Skip the command name */
	UNUSED_PARAMETER(cmd);

	argv++;
	if (*argv) {
		if (!strncmp(*argv, "-h", 3) || !strncmp(*argv, "help", 5))  {
			argv++;
			if (*argv) {
				pasn_cmd = pasn_get_subcmd_info(*argv);
				if (pasn_cmd) {
					printf("%s", pasn_cmd->helpmsg);
					ret = BCME_OK;
				}
			}
			return ret;
		} else {
			/* Fetch session id */
			if (isdigit((int)*argv[0])) {
				sid = (wl_pasn_session_id_t)(atoi(*argv));
				argv++;
			}
			if (*argv != NULL) {
				 /* Lookup sub-command info */
				if (!(pasn_cmd = pasn_get_subcmd_info(*argv))) {
					printf("Invalid sub command, type -h or help "
						"to get information.\n");
					return BCME_NOTFOUND;
				}
				/* skip over sub-cmd name */
				argv++;
				/* check if session id is mandatory. */
				if (!(sid != 0 && (pasn_cmd->flag & WL_PASN_SUBCMD_SESSION)) &&
					!(sid == 0 && (pasn_cmd->flag & WL_PASN_SUBCMD_GLOBAL))) {
					return ret;
				}

				/* invoke pasn sub-command handler */
				ret = pasn_cmd->handler(wl, pasn_cmd, sid, argv);
			}
		}
	}

	return ret;
}

static int
wl_pasn_subcmd_set(void *wl, const wl_pasn_sub_cmd_t *cmd,
	wl_pasn_session_id_t sid, char **argv)
{
	wl_pasn_iov_t pasn_iov;
	int res = BCME_OK;

	/* Set only sub-commands. Check session id. */
	if (*argv != NULL) {
		printf("%s is set-only command.\n", cmd->name);
		return BCME_BADARG;
	}
	memset(&pasn_iov, 0, sizeof(pasn_iov));
	pasn_iov_fill_header(&pasn_iov, cmd->cmd_id, sid);

	/* Those set-only commands(start/stop/delete/enable/disable) don't carry any data. */
	res = wlu_var_setbuf(wl, "pasn", (void *)&pasn_iov, sizeof(pasn_iov));
	if (res != BCME_OK) {
		printf("error: IOVAR failed, status=%d\n", res);
	}

	return res;
}

static void
wl_pasn_subcmd_config_print_event_mask(uint32 event_mask)
{

#define DISPBUF_SIZE 512

	char unsub_dispbuf[DISPBUF_SIZE] = "UnSubscribe:";
	char sub_dispbuf[DISPBUF_SIZE] = "Subscribe:";
	int i = 0;

	printf("Event mask: 0x%x\n", event_mask);
	for (i = 0; i < WL_PASN_EVENT_LAST; i++)
	{
		if (!wl_pasn_event_type_strmap[i]) {
			continue;
		}
		if (isbitset(event_mask, i)) {
			snprintf(&sub_dispbuf[strlen(sub_dispbuf)],
					(DISPBUF_SIZE - strlen(sub_dispbuf)), " %s(BIT %d)",
					wl_pasn_event_type_strmap[i], i);

		} else {

			snprintf(&unsub_dispbuf[strlen(unsub_dispbuf)],
					(DISPBUF_SIZE - strlen(unsub_dispbuf)), " %s(BIT %d)",
					wl_pasn_event_type_strmap[i], i);
		}
	}
	strlcat_s(sub_dispbuf, "\n", DISPBUF_SIZE);
	strlcat_s(unsub_dispbuf, "\n", DISPBUF_SIZE);
	printf("%s%s", sub_dispbuf, unsub_dispbuf);
}

static int
pasn_print_active_sessions(uint8 *data, int data_len)
{
	wl_pasn_active_session_list_t *p_sessions;
	int i = 0;
	int len = 0;
	int res = BCME_OK;
	if (data_len < (int)sizeof(*p_sessions)) {
		res = BCME_BADLEN;
		printf("Incorrect length %d\n", data_len);
		goto done;
	}
	p_sessions = (wl_pasn_active_session_list_t *)data;
	if (!p_sessions->num_sids) {
		printf("No active sessions.\n");
		goto done;
	}
	len = sizeof(*p_sessions) + p_sessions->num_sids * sizeof(wl_pasn_session_id_t);
	if (data_len < len) {
		res = BCME_BADLEN;
		printf("Incorrect length %d < len %d\n", data_len, len);
		goto done;
	}
	printf("Active session id: ");
	for (i = 0; i < p_sessions->num_sids; i++)
	{
		printf(" %02d", p_sessions->sids[i]);
	}
	printf("\n");
done:
	return res;
}

#ifdef PASN_WFA_CTT
static int
pasn_print_test(uint8 *data, int data_len)
{
	int res = BCME_OK;
	int test_id = 0;
	if (data_len < (int)sizeof(uint32)) {
		res = BCME_BADLEN;
		printf("Incorrect length %d\n", data_len);
		goto done;
	}
	test_id = ltoh32_ua(data);
	printf("Test configured is %s(%d)\n",
		pasn_get_config_param_name(WL_PASN_CMD_TEST, test_id), test_id);
done:
	return res;
}
#endif /* PASN_WFA_CTT */

static int
wl_pasn_subcmd_set_flags(void *wl, char **argv, wl_pasn_iov_t *pasn_iov_buf, uint16 pasn_iov_buflen)
{
	wl_pasn_flags_t flags = 0;
	bool add = TRUE;
	int32 value = 0;
	wl_pasn_iov_t *pasn_iovresp = NULL;
	int res = BCME_OK;

	/* Get current flags.
	 * Read failure is accepted because session might not be allocated.
	 */
	res = wlu_var_getbuf(wl, "pasn", pasn_iov_buf, pasn_iov_buflen, (void *)&pasn_iovresp);
	if (!res && pasn_iovresp != NULL) {
		int data_len = ltoh16(pasn_iovresp->len) - sizeof(wl_pasn_session_id_t);
		if (data_len < (int)sizeof(wl_pasn_flags_t)) {
			printf("get flags, return len %d expected len %d\n",
				data_len, (int)sizeof(wl_pasn_flags_t));
			res = BCME_BADLEN;
			goto done;
		}
		flags = *(wl_pasn_flags_t *)(pasn_iovresp->data);
	}

	while (*argv) {
		if ((*argv)[0] == '+') {
			add = TRUE;
		} else if ((*argv)[0] == '-') {
			add = FALSE;
		} else {
			res = BCME_BADARG;
			goto done;
		}
		value = pasn_get_config_param_value(pasn_iov_buf->cmd, &(*argv)[1],
			WL_PASN_SUBCMD_SESSION);
		if (value < 0) {
			printf("Can't recognize %s\n", &(*argv)[1]);
			res = BCME_BADARG;
			goto done;
		}
		if (add) {
			flags |= value;
		} else {
			flags &= ~value;
		}
		argv++;
	};
	pasn_iov_buf->len += sizeof(flags);
	if (pasn_iov_buflen < pasn_iov_buf->len) {
		res = BCME_BUFTOOSHORT;
		goto done;
	}
	*(wl_pasn_flags_t*)pasn_iov_buf->data = flags;
done:
	return res;
}

static int
wl_pasn_subcmd_config_get(void *wl, wl_pasn_iov_t *pasn_iov_buf, uint16 pasn_iov_buflen)
{
	wl_pasn_iov_t *pasn_iovresp = NULL;
	int res = BCME_OK;

	/*	send getbuf pasn iovar */
	res = wlu_var_getbuf(wl, "pasn", pasn_iov_buf, pasn_iov_buflen, (void *)&pasn_iovresp);
	if (res) {
		printf("Fail to getbuf err = %d\n", res);
		goto done;
	}
	if (pasn_iovresp != NULL) {
		int data_len = ltoh16(pasn_iovresp->len) - sizeof(wl_pasn_session_id_t);
		uint8 *data = pasn_iovresp->data;
		switch (pasn_iovresp->cmd) {
			case WL_PASN_CMD_CONFIG_GROUP:
			{
				res = pasn_print_group(data, data_len);
				break;
			}
			case WL_PASN_CMD_CONFIG_POLICY:
			{
				wl_pasn_policy_t policy;
				if (data_len < (int)sizeof(wl_pasn_policy_t)) {
					res = BCME_BADLEN;
					printf("Incorrect length %d\n", data_len);
					goto done;
				}
				policy = *(wl_pasn_policy_t *)(data);
				pasn_print_policy(policy);
				break;
			}
			case WL_PASN_CMD_CONFIG_KEY_LIFETIME_MIN:
			{
				if (data_len < (int)sizeof(uint32)) {
					res = BCME_BADLEN;
					printf("Incorrect length %d\n", data_len);
					goto done;
				}
				printf("Key lifetime is %d mins.\n", ltoh32_ua(data));
				break;
			}
			case WL_PASN_CMD_CONFIG_FLAGS:
			{
				wl_pasn_flags_t flags;
				if (data_len < (int)sizeof(wl_pasn_flags_t)) {
					res = BCME_BADLEN;
					printf("Incorrect length %d\n", data_len);
					goto done;
				}
				flags = *(wl_pasn_flags_t *)(data);
				if (pasn_iov_buf->id) {
					pasn_print_session_flags(flags);
				}
				break;
			}
			case WL_PASN_CMD_CONFIG_PEER_ADDR:
			{
				if (data_len < (int)sizeof(struct ether_addr)) {
					res = BCME_BADLEN;
					printf("Incorrect length %d\n", data_len);
					goto done;
				}
				printf("Peer mac address is %s.\n",
					wl_ether_etoa((struct ether_addr *)data));
				break;
			}
			case WL_PASN_CMD_CONFIG_LOCAL_ADDR:
			{
				if (data_len < (int)sizeof(struct ether_addr)) {
					res = BCME_BADLEN;
					printf("Incorrect length %d\n", data_len);
					goto done;
				}
				printf("Local mac address is %s.\n",
					wl_ether_etoa((struct ether_addr *)data));
				break;
			}
			case WL_PASN_CMD_CONFIG_CHANSPEC:
			{
				char dispbuf[256];
				chanspec_t chanspec;
				if (data_len < (int)sizeof(chanspec_t)) {
					res = BCME_BADLEN;
					printf("Incorrect length %d\n", data_len);
					goto done;
				}
				chanspec = (chanspec_t) ltoh16_ua(data);
				if (wf_chspec_valid(chanspec)) {
					wf_chspec_ntoa(chanspec, dispbuf);
					printf("Chanspec(0x%04x): %s\n", chanspec, dispbuf);
				} else {
					printf("Chanspec: invalid 0x%04x\n", chanspec);
				}
				break;
			}
			case WL_PASN_CMD_EVENT_MASK:
			{
				if (data_len < (int)sizeof(uint32)) {
					res = BCME_BADLEN;
					printf("Incorrect length %d\n", data_len);
					goto done;
				}
				wl_pasn_subcmd_config_print_event_mask(ltoh32_ua(data));
				break;
			}
			case WL_PASN_CMD_LIST_SESSIONS:
			{
				res = pasn_print_active_sessions(data, data_len);
				break;
			}
			case WL_PASN_CMD_KEY_IDLE_TIME:
			{
				if (data_len < (int)sizeof(uint32)) {
					res = BCME_BADLEN;
					printf("Incorrect length %d\n", data_len);
					goto done;
				}
				printf("PASN key idle timeout: %d seconds.\n", ltoh32_ua(data));
				break;
			}
#ifdef PASN_WFA_CTT
			case WL_PASN_CMD_TEST:
			{
				res = pasn_print_test(data, data_len);
				break;
			}
#endif /* PASN_WFA_CTT */
			default:
				res = BCME_BADARG;
				break;
		}
	}
done:
	return res;
}

static int
wl_pasn_subcmd_config_set(void *wl, char **argv,
	wl_pasn_iov_t *pasn_iov_buf, uint16 pasn_iov_buflen)
{
	int value = 0;
	int res = BCME_OK;

	/* Set */
	switch (pasn_iov_buf->cmd)
	{
		case WL_PASN_CMD_CONFIG_POLICY:
		{
			wl_pasn_policy_t policy = 0;
			while (*argv) {
				value = pasn_get_config_param_value(pasn_iov_buf->cmd, *argv,
					((pasn_iov_buf->id) ? WL_PASN_SUBCMD_SESSION :
					WL_PASN_SUBCMD_GLOBAL));
				if (value < 0) {
					printf("Can't recognize %s\n", *argv);
					res = BCME_BADARG;
					goto done;
				}
				policy |= (wl_pasn_policy_t)value;
				argv++;
			};
			pasn_iov_buf->len += sizeof(policy);
			if (pasn_iov_buflen < pasn_iov_buf->len) {
				res = BCME_BUFTOOSHORT;
				goto done;
			}
			*(wl_pasn_policy_t*)pasn_iov_buf->data = policy;
			break;
		}
		case WL_PASN_CMD_CONFIG_FLAGS:
		{
			res = wl_pasn_subcmd_set_flags(wl, argv, pasn_iov_buf, pasn_iov_buflen);
			if (res != BCME_OK) {
				goto done;
			}
			break;
		}
		case  WL_PASN_CMD_CONFIG_CHANSPEC:
		{
			value = (uint16)wf_chspec_aton(*argv++);
			if (value == 0) {
				printf("error: invalid chanspec\n");
				res = BCME_BADARG;
				goto done;
			}
			if (*argv) {
				printf("Unexpected argument %s\n", *argv);
				res = BCME_BADARG;
				goto done;
			}
			pasn_iov_buf->len += sizeof(value);
			if (pasn_iov_buflen < pasn_iov_buf->len) {
				res = BCME_BUFTOOSHORT;
				goto done;
			}
			htol16_ua_store(value, pasn_iov_buf->data);
			break;
		}
		case WL_PASN_CMD_CONFIG_KEY_LIFETIME_MIN:
		case WL_PASN_CMD_EVENT_MASK:
		case WL_PASN_CMD_KEY_IDLE_TIME:
		{
			value = ((uint32)strtol(*argv++, NULL, 0));
			if (*argv) {
				printf("Unexpected argument %s\n", *argv);
				res = BCME_BADARG;
				goto done;
			}
			pasn_iov_buf->len += sizeof(value);
			if (pasn_iov_buflen < pasn_iov_buf->len) {
				res = BCME_BUFTOOSHORT;
				goto done;
			}
			htol32_ua_store(value, pasn_iov_buf->data);
			break;
		}
		case WL_PASN_CMD_CONFIG_GROUP:
		{
			int data_len = 0;
			uint16 group_id[WL_PASN_MAX_CC_GROUP];
			wl_pasn_group_id_list_t *groups;
			int num_groups = 0;
			do {
				if (num_groups >= WL_PASN_MAX_CC_GROUP) {
					res = BCME_BADARG;
					printf("Support up to %d groups\n", num_groups);
					goto done;
				}
				value = strtol(*argv++, NULL, 0);
				group_id[num_groups] = value;
				num_groups ++;
			} while (*argv);
			data_len = sizeof(*groups) +
				num_groups*sizeof(group_id[0]);
			pasn_iov_buf->len += data_len;
			if (pasn_iov_buflen < pasn_iov_buf->len) {
				res = BCME_BUFTOOSHORT;
				goto done;
			}
			groups = (wl_pasn_group_id_list_t *)(pasn_iov_buf->data);
			groups->num_groups = num_groups;
			memcpy(&groups->cyclic_group_id[0], &group_id[0],
				num_groups*sizeof(group_id[0]));
			break;
		}
		case WL_PASN_CMD_CONFIG_LOCAL_ADDR:
		/* fall through */
		case WL_PASN_CMD_CONFIG_PEER_ADDR:
		{
			struct ether_addr data_mac = ether_null;
			if (!wl_ether_atoe(*argv++, &data_mac)) {
				printf("error: invalid MAC address parameter\n");
				res = BCME_USAGE_ERROR;
				goto done;
			}
			if (*argv) {
				printf("Unexpected argument %s\n", *argv);
				res = BCME_BADARG;
				goto done;
			}
			pasn_iov_buf->len += sizeof(data_mac);
			if (pasn_iov_buflen < pasn_iov_buf->len) {
				res = BCME_BUFTOOSHORT;
				goto done;
			}
			memcpy(pasn_iov_buf->data, &data_mac, sizeof(data_mac));
			break;
		}
#ifdef PASN_WFA_CTT
		case WL_PASN_CMD_TEST:
		{
			value = pasn_get_config_param_value(pasn_iov_buf->cmd, *argv,
				((pasn_iov_buf->id) ? WL_PASN_SUBCMD_SESSION :
				WL_PASN_SUBCMD_GLOBAL));
			if (value < 0) {
				printf("Can't recognize %s\n", *argv);
				res = BCME_BADARG;
				goto done;
			}

			pasn_iov_buf->len += sizeof(value);
			if (pasn_iov_buflen < pasn_iov_buf->len) {
				res = BCME_BUFTOOSHORT;
				goto done;
			}
			htol32_ua_store(value, pasn_iov_buf->data);
			break;
		}
#endif /* PASN_WFA_CTT */
		default:
			/* Unexpected. */
			res = BCME_BADARG;
			goto done;
	}

	res = wlu_var_setbuf(wl, "pasn", (void *)pasn_iov_buf, pasn_iov_buf->len + PASN_HDR_SIZE);
	if (res != BCME_OK) {
		printf("error: IOVAR failed, status=%d\n", res);
	}

done:
	return res;
}

static int
pasn_print_group(uint8 *data, int data_len)
{
	wl_pasn_group_id_list_t *group = NULL;
	int len = 0;
	int i = 0;
	int res = BCME_OK;

	if (data_len < (int)sizeof(*group)) {
		res = BCME_BADLEN;
		goto done;
	}
	group = (wl_pasn_group_id_list_t *)data;
	len = sizeof(*group) + group->num_groups * sizeof(uint16);
	if (data_len < len) {
		res = BCME_BADLEN;
		printf("Incorrect length %d\n", data_len);
		goto done;
	}
	if (group->num_groups > WL_PASN_MAX_CC_GROUP) {
		res = BCME_BADARG;
		goto done;
	}
	if (group->num_groups) {
		printf("Finite cyclic group supported(IANA id):");
		for (i = 0; i < group->num_groups; i++)
		{
			printf(" %02d", group->cyclic_group_id[i]);
		}
		printf("\n");
	} else {
		printf("No finite cyclic group supported\n");
	}
done:
	return res;
}

static void
pasn_print_policy(wl_pasn_policy_t policy)
{
	if (policy) {
		printf("Authentication policy supported(0x%x):", policy);
		if (policy & WL_PASN_POLICY_ALLOW_NO_PMKSA) {
			printf(" %s", pasn_get_config_param_name(WL_PASN_CMD_CONFIG_POLICY,
				WL_PASN_POLICY_ALLOW_NO_PMKSA));
		}
		if (policy & WL_PASN_POLICY_USE_PMKSA) {
			printf(" %s", pasn_get_config_param_name(WL_PASN_CMD_CONFIG_POLICY,
				WL_PASN_POLICY_USE_PMKSA));
		}
		if (policy & WL_PASN_POLICY_SETUP_PMKSA) {
			printf(" %s", pasn_get_config_param_name(WL_PASN_CMD_CONFIG_POLICY,
				WL_PASN_POLICY_SETUP_PMKSA));
		}
		printf("\n");
	}

}

static void
pasn_print_session_flags(wl_pasn_session_flags_t flags)
{
	printf("Session flags(0x%x):", flags);
	if (flags) {
		if (flags & WL_PASN_SESSION_FLAG_DELETE_ON_ERR) {
			printf(" %s", pasn_get_config_param_name(WL_PASN_CMD_CONFIG_FLAGS,
				WL_PASN_SESSION_FLAG_DELETE_ON_ERR));
		}
	}
	printf("\n");
}

static int
wl_pasn_subcmd_config(void *wl, const wl_pasn_sub_cmd_t *cmd,
	wl_pasn_session_id_t sid, char **argv)
{
	wl_pasn_iov_t *pasn_iov_buf;
	uint16 pasn_iov_buflen;
	int res = BCME_OK;

	pasn_iov_buf = (wl_pasn_iov_t *)calloc(1, WLC_IOCTL_MEDLEN);
	if (!pasn_iov_buf) {
		printf("Failed to malloc %d bytes\n",
				WLC_IOCTL_MEDLEN);
		res = BCME_NOMEM;
		return res;
	}
	pasn_iov_buflen = WLC_IOCTL_MEDLEN;
	pasn_iov_fill_header(pasn_iov_buf, cmd->cmd_id, sid);

	if (*argv == NULL) {
		res = wl_pasn_subcmd_config_get(wl, pasn_iov_buf, pasn_iov_buf->len +
			PASN_HDR_SIZE);
	} else {
		res = wl_pasn_subcmd_config_set(wl, argv, pasn_iov_buf, pasn_iov_buflen);
	}

	free(pasn_iov_buf);
	return res;
}

static int
pasn_dump_global_info(uint8 *data, int data_len)
{
	wl_pasn_info_t *info = NULL;
	int res = BCME_OK;
	int len = 0;

	/* check the data length. */
	if (data_len < (int)sizeof(*info)) {
		res = BCME_BADLEN;
		goto done;
	}
	info = (wl_pasn_info_t *)data;

	if (info->num_groups > WL_PASN_MAX_CC_GROUP) {
		res = BCME_BADARG;
		goto done;
	}
	len = sizeof(*info) + info->num_groups * sizeof(uint16);
	if (data_len < len) {
		res = BCME_BADLEN;
		goto done;
	}
	printf("PASN is %s.\n", (info->flags & WL_PASN_FLAG_BSSCFG_ENABLED) ?
		"enabled" : "disabled");
	pasn_print_policy(info->policy);

	if (info->num_groups) {
		uint16 *cyclic_group_id;
		uint8 i = 0;
		cyclic_group_id = (uint16 *)((uint8 *)info + info->group_offset);
		printf("Finite cyclic group supported(IANA id):");
		for (i = 0; i < info->num_groups; i++) {
			printf(" %d", cyclic_group_id[i]);
		}
		printf("\n");
	} else {
		printf("No finite cyclic group supported\n");
	}
	printf("Active/Max sessions: %d/%d.\n", info->active_auth_session, info->max_auth_session);
	printf("PTK lifetime: %d minutes. Key idle time: %d seconds\n",
		info->key_lifetime_min, info->key_idle_sec);
	printf("Authentication frame timeout in %d milliseconds, retry limit is %d.\n",
		info->auth_timeout_ms, info->auth_num_retries);

done:
	return res;
}

static void
pasn_dump_session_info(wl_pasn_session_info_t *sinfo)
{
	printf("Session %d:\n", sinfo->id);
	if (sinfo->state <= WL_PASN_STATE_DONE) {
		printf("Current state(%d): %s. Status %d.\n", sinfo->state,
			wl_pasn_state_strmap[sinfo->state], sinfo->status);
	}
	printf("Flags(0x%x):", sinfo->flags);
	if (sinfo->flags & WL_PASN_SESSION_FLAG_CACHED_PMK) {
		printf(" USE_CACHED_PMK");
	} else if (sinfo->flags & WL_PASN_SESSION_FLAG_TUNNELED_AKM) {
		printf(" SETUP_PMK");
	} else {
		printf(" NOT_USE_PMK");
	}
	printf("\n");

	printf("AKM Suites(%d): ", sinfo->akm);
	switch (sinfo->akm)
	{
		case RSN_AKM_FILS_SHA256:
			printf("FILS-SHA256");
			break;
#ifdef PASN_NOT_YET
		case RSN_AKM_FILS_SHA384:
			printf("FILS-SHA384");
			break;
#endif /* PASN_NOT_YET */
		case RSN_AKM_SAE_PSK:
			printf("SAE-PSK");
			break;
		case RSN_AKM_PASN:
			printf("PASN");
			break;
		case RSN_AKM_FBT_1X:
			printf("FT-802.1x");
			break;
		case RSN_AKM_FBT_PSK:
			printf("FT-PSK");
			break;
#ifdef PASN_NOT_YET
		case RSN_AKM_FBT_SHA384_1X:
			printf("FT-1X-SHA384");
			break;
		case RSN_AKM_FBT_SHA384_PSK:
			printf("FT-PSK-SHA384");
			break;
#endif /* PASN_NOT_YET */
		default:
			printf("Unknown");
			break;
	}
	printf("\n");

	printf("Pairwise cipher(%d): ", sinfo->pairwise_cipher);
	switch (sinfo->pairwise_cipher)
	{
		case WPA_CIPHER_AES_CCM:
			printf("AES-CCMP ");
			break;
		case WPA_CIPHER_AES_GCM:
			printf("AES-GCMP ");
			break;
		case WPA_CIPHER_AES_GCM256:
			printf("AES-GCMP256 ");
			break;
		case WPA_CIPHER_CCMP_256:
			printf("AES-CCMP256 ");
			break;
		default:
			printf("Unknown");
			break;
	}
	printf("\n");
	printf("Local mac address: %s.\n", wl_ether_etoa(&sinfo->local_addr));
	printf("Peer mac address: %s.\n", wl_ether_etoa(&sinfo->peer_addr));
	if (sinfo->comeback_after_ms) {
		printf("Come back after %d ms\n", sinfo->comeback_after_ms);
	}
	if (sinfo->cyclic_group_id) {
		printf("Finie cyclic group IANA id %d is used.\n", sinfo->cyclic_group_id);
	}
	if (sinfo->key_lifetime_ms) {
		printf("Negotiated PTK lifetime: %d milliseconds.\n", sinfo->key_lifetime_ms);
	}
}

#ifdef PASN_WFA_CTT
static void pasn_dump_key_info(wl_pasn_key_info_t *key_info)
{
	int i = 0;

	printf("Session id %d:", key_info->sid);
	printf("Local mac address: %s.\n", wl_ether_etoa(&key_info->local_addr));
	printf("Peer mac address: %s.\n", wl_ether_etoa(&key_info->peer_addr));
	printf("Cipher: %d.\n", key_info->cipher);

	printf("TK:");
	for (i = 0; i < key_info->tk_len; i++) {
		printf("%02x", key_info->tk[i]);
	}
	printf("\n");

	printf("ltf keyseed:");
	for (i = 0; i < key_info->ltf_keyseed_len; i++) {
		printf("%02x", key_info->ltf_keyseed[i]);
	}
	printf("\n");
}
#endif /* PASN_WFA_CTT */

static int
wl_pasn_subcmd_get_info(void *wl, const wl_pasn_sub_cmd_t *cmd,
	wl_pasn_session_id_t sid, char **argv)
{
	wl_pasn_iov_t pasn_iov;

	wl_pasn_iov_t *pasn_iovresp = NULL;
	int res = BCME_OK;

	/*  GET command */
	if (*argv != NULL) {
		printf("%s is get-only command.\n", cmd->name);
		res = BCME_BADARG;
		return res;
	}
	memset(&pasn_iov, 0, sizeof(pasn_iov));
	pasn_iov_fill_header(&pasn_iov, cmd->cmd_id, sid);
	/* send getbuf pasn iovar */
	res = wlu_var_getbuf(wl, "pasn", &pasn_iov, sizeof(pasn_iov), (void *)&pasn_iovresp);
	if (res) {
		printf("Fail to getbuf err = %d\n", res);
		goto done;
	}
	if (pasn_iovresp != NULL) {
		int data_len = ltoh16(pasn_iovresp->len);
		uint8 *data = pasn_iovresp->data;

		switch (cmd->cmd_id)
		{
			case WL_PASN_CMD_GET_VERSION:
			{
				/* bcm iov defines the type of version data as uint16. */
				if (data_len < (int)sizeof(uint16)) {
					printf("%s: Response data len %d is too short.\n",
						cmd->name, data_len);
					res = BCME_BADLEN;
					goto done;
				}
				data = (uint8 *)pasn_iovresp + PASN_HDR_SIZE;
				printf("PASN version: 0x%x\n", ltoh16_ua(data));
				break;
			}
			case WL_PASN_CMD_GET_INFO:
			{
				if (pasn_iovresp->id == 0 && data_len >= (int)(
					sizeof(wl_pasn_info_t) + sizeof(sid))) {
						pasn_dump_global_info(data, data_len);
				} else if (pasn_iovresp->id != 0 && data_len == (
					sizeof(wl_pasn_session_info_t) + sizeof(sid))) {
						wl_pasn_session_info_t *session_info = (
							wl_pasn_session_info_t *)data;
						pasn_dump_session_info(session_info);
				} else {
					printf("%s: Incorrect length %d for session id %d\n",
						cmd->name, data_len, pasn_iovresp->id);
				}
				break;
			}
#ifdef PASN_WFA_CTT
			case WL_PASN_CMD_GET_KEY_INFO:
			{
				if (pasn_iovresp->id != 0 && data_len >=
					(int)(sizeof(wl_pasn_key_info_t) + sizeof(sid))) {
						wl_pasn_key_info_t *key_info = (
							wl_pasn_key_info_t *)data;
						int len = sizeof(wl_pasn_key_info_t);
						if (data_len < len) {
							printf("%s: Response data len is "
								"too short.\n", cmd->name);
							res = BCME_BADLEN;
							goto done;
						}
					pasn_dump_key_info(key_info);
				}
				break;
			}
#endif /* PASN_WFA_CTT */
			default:
				break;
		}
	}

done:
	return res;
}
