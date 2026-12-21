/*
 * WBD Shared code between master and slave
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
 * $Id: wbd_shared.c 873994 2026-06-08 18:39:04Z $
 */

#include <ctype.h>
#include <fcntl.h>
#include <dirent.h>
#include <openssl/evp.h>
#include <openssl/ec.h>
#include <openssl/bn.h>
#include <openssl/x509.h>
#include <openssl/err.h>
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
#include <openssl/core_names.h>
#include <openssl/encoder.h>
#endif /* OPENSSL_VERSION_NUMBER >= 0x30000000L */
#include <bcmendian.h>

#include "wbd.h"
#include "wbd_shared.h"
#include "wbd_json_utility.h"
#include "wbd_sock_utility.h"
#include "wlif_utils.h"

#include "ieee1905_tlv.h"
#include "ieee1905_trace.h"
#include "ieee1905_utils.h"

#ifdef BCM_APPEVENTD
#include "wbd_appeventd.h"
#include "appeventd_wbd.h"
#endif /* BCM_APPEVENTD */

typedef struct wbd_cmd {
	char* cmd_name;
	wbd_cmd_type_t cmd_id;
} wbd_cmd_t;

/* All the commands */
static wbd_cmd_t g_wbd_cmds[] = {
	{"WEAK_CLIENT_BSD",		WBD_CMD_WEAK_CLIENT_BSD_REQ},
	{"WEAK_CANCEL_BSD",		WBD_CMD_WEAK_CANCEL_BSD_REQ},
	{"BLOCK_CLIENT_RESP",		WBD_CMD_BLOCK_CLIENT_RESP},
	{"STA_STATUS_BSD",		WBD_CMD_STA_STATUS_BSD_REQ},
	{"BLOCK_CLIENT_BSD",		WBD_CMD_BLOCK_CLIENT_BSD_REQ},
	{"STRONG_CLIENT_BSD",		WBD_CMD_STRONG_CLIENT_BSD_REQ},
	{"STRONG_CANCEL_BSD",		WBD_CMD_STRONG_CANCEL_BSD_REQ},
};

typedef struct wbd_cli_cmd {
	char* cmd_name;
	wbd_cli_cmd_type_t cmd_id;
} wbd_cli_cmd_t;

/* All the CLI commands */
static wbd_cli_cmd_t g_wbd_cli_cmds[] = {
	{"version",		WBD_CMD_CLI_VERSION},
	{"slavelist",		WBD_CMD_CLI_SLAVELIST},
	{"steer",		WBD_CMD_CLI_STEER},
	{"info",		WBD_CMD_CLI_INFO},
	{"clientlist",		WBD_CMD_CLI_CLIENTLIST},
	{"monitorlist",		WBD_CMD_CLI_MONITORLIST},
	{"monitoradd",		WBD_CMD_CLI_MONITORADD},
	{"monitordel",		WBD_CMD_CLI_MONITORDEL},
	{"logs",		WBD_CMD_CLI_LOGS},
	{"msglevel",		WBD_CMD_CLI_MSGLEVEL},
	{"bhopt",		WBD_CMD_CLI_BHOPT},
	{"exit",		WBD_CMD_CLI_EXIT},
	{"reload",		WBD_CMD_CLI_RELOAD},
	{"dppbootstrap",	WBD_CMD_CLI_DPPBOOTSTRAP},
	{"dppchirp",		WBD_CMD_CLI_DPP_CHIRP},
	{"hsreload",		WBD_CMD_CLI_HS_RELOAD},
	{"afc",			WBD_CMD_CLI_AFC},
	{"hld",			WBD_CMD_CLI_HLD},
#ifdef WBD_DATAELMS
	{"dataelms",            WBD_CMD_CLI_DATAELEMS}
#endif /* WBD_DATAELMS */
};

/* All the CLI sub commands */
static wbd_cli_cmd_t g_wbd_cli_sub_cmds[] = {
	{"afc_req",		WBD_SUB_CMD_CLI_AFC_REQ},
	{"afc_resp",		WBD_SUB_CMD_CLI_AFC_RESP},
#ifdef WBD_DATAELMS
	{"de_wfa",		WBD_SUB_CMD_CLI_DATAELEMS_WFA},
	{"de_tr-181",		WBD_SUB_CMD_CLI_DATAELEMS_TR181},
#endif /* WBD_DATAELMS */
	{"afc_req_resp",	WBD_SUB_CMD_CLI_AFC_REQ_RESP},
};

/* Structure to hold the mapping among auth type, akm string and akm oui */
typedef struct {
	char *akm_str;			/* string of type psk, sae, dpp */
	char *akm_oui;			/* string of type 506F9A02 */
	unsigned short auth_type;	/* akm of type IEEE1905_AUTH_XXX */
} wbd_akm_authtype_map_t;

/* Array of mapping among akm str, akm oui and auth type */
wbd_akm_authtype_map_t akm_to_authtype_map[] =
{
	{"psk", "000fac02", IEEE1905_AUTH_WPA2PSK},
	{"sae", "000fac08", IEEE1905_AUTH_SAE},
	{"dpp", "506f9a02", IEEE1905_AUTH_DPP},
	{"sae-ext", "000fac24", IEEE1905_AUTH_SAE_EXT}
};

/* Max number of seconds to wait to check whether Hostapd/Supplicant killed or not */
#define WBD_WAIT_HOSTAPD_SUPP_MAX_TIME	5	/* seconds */

/* Gets common config settings for mastre and slave */
static int wbd_retrieve_common_config(wbd_info_t *info);

/* Get Random Bytes */
extern void RAND_bytes(unsigned char *buf, int num);

/* Gets the command ID from the command name */
wbd_cmd_type_t
wbd_get_command_id(const char *cmd)
{
	int i;
	wbd_cmd_type_t ret_id = -1;
	WBD_ENTER();

	for (i = 0; i < ARRAYSIZE(g_wbd_cmds); i++) {
		if (strcasecmp(cmd, g_wbd_cmds[i].cmd_name) == 0) {
			ret_id = g_wbd_cmds[i].cmd_id;
			goto end;
		}
	}

end:
	WBD_EXIT();
	return ret_id;
}

/* Gets the command name from the command ID */
const char*
wbd_get_command_name(const wbd_cmd_type_t id)
{
	if (id < ARRAYSIZE(g_wbd_cmds))
		return g_wbd_cmds[id].cmd_name;

	return "";
}

/* Gets the CLI command ID from the command name */
wbd_cli_cmd_type_t
wbd_get_cli_command_id(const char *cmd)
{
	int i;
	wbd_cli_cmd_type_t ret_id = -1;
	WBD_ENTER();

	for (i = 0; i < ARRAYSIZE(g_wbd_cli_cmds); i++) {
		if (strcasecmp(cmd, g_wbd_cli_cmds[i].cmd_name) == 0) {
			ret_id = g_wbd_cli_cmds[i].cmd_id;
			goto end;
		}
	}

end:
	WBD_EXIT();
	return ret_id;
}

/* Gets the CLI Sub command ID from the command name */
wbd_cli_sub_cmd_type_t
wbd_get_cli_sub_command_id(const char *cmd)
{
	int i;
	wbd_cli_sub_cmd_type_t ret_id = -1;
	WBD_ENTER();

	for (i = 0; i < ARRAYSIZE(g_wbd_cli_sub_cmds); i++) {
		if (strcasecmp(cmd, g_wbd_cli_sub_cmds[i].cmd_name) == 0) {
			ret_id = g_wbd_cli_sub_cmds[i].cmd_id;
			goto end;
		}
	}

end:
	WBD_EXIT();
	return ret_id;
}

/* Gets the CLI command name from the command ID */
const char*
wbd_get_cli_command_name(const wbd_cli_cmd_type_t id)
{
	if (id < ARRAYSIZE(g_wbd_cli_cmds))
		return g_wbd_cli_cmds[id].cmd_name;

	return "";
}

/* Gets the CLI Sub command name from the command ID */
const char*
wbd_get_cli_sub_command_name(const wbd_cli_sub_cmd_type_t id)
{
	if (id < ARRAYSIZE(g_wbd_cli_sub_cmds))
		return g_wbd_cli_sub_cmds[id].cmd_name;

	return "";
}

/* Try to open the Event FD's till it succeeds */
int
wbd_try_open_event_fd(int portno, int* error)
{
	int event_fd = INVALID_SOCKET;
	WBD_ENTER();

	event_fd = wbd_open_eventfd(portno);

	if (event_fd != INVALID_SOCKET) {
		WBD_INFO("Successfully Opened EVENT EAPD Port : %d\n", portno);
	}

	if (error != NULL) {
		if (event_fd == INVALID_SOCKET) {
			*error = WBDE_SOCK_ERROR;
		} else {
			*error = WBDE_OK;
		}
	}

	WBD_EXIT();
	return event_fd;
}

/* Try to open the server FD's till it succeeds */
int
wbd_try_open_server_fd(int portno, int* error)
{
	int sfd = INVALID_SOCKET;
	WBD_ENTER();

	while (1) {
		sfd = wbd_open_server_fd(portno);
		if (sfd == INVALID_SOCKET) {
			sleep(WBD_SLEEP_SERVER_FAIL);
			continue;
		}
		break;
	}
	WBD_INFO("Successfully Opened Server Port : %d\n", portno);

	if (error != NULL) {
		if (sfd == INVALID_SOCKET) {
			*error = WBDE_SOCK_ERROR;
		} else {
			*error = WBDE_OK;
		}
	}

	WBD_EXIT();
	return sfd;
}

/* Generic memory Allocation function for WBD app */
void*
wbd_malloc(unsigned int len, int *error)
{
	int ret = WBDE_MALLOC_FL;
	void* pbuffer = NULL;
	WBD_ENTER();

	if (len <= 0) {
		goto end;
	}

	pbuffer = calloc(1, len);
	if (pbuffer == NULL) {
		goto end;
	} else {
		ret = WBDE_OK;
	}

end:
	if (ret != WBDE_OK) {
		WBD_ERROR("len[%d] %s\n", len, wbderrorstr(WBDE_MALLOC_FL));
	}
	if (error) {
		*error = ret;
	}

	WBD_EXIT();
	return pbuffer;
}

/* Generic memory ReAllocation function for WBD app.
 * It will bzero the newly allocated memory.
*/
void*
wbd_realloc(void *buf, unsigned int old_len, unsigned int new_len, int *error)
{
	int ret = WBDE_MALLOC_FL;
	void* pbuffer = NULL, *tmp = NULL;
	WBD_ENTER();

	if ((new_len <= 0) || (buf == NULL)) {
		goto end;
	}

	pbuffer = realloc(buf, new_len);
	if (pbuffer == NULL) {
		goto end;
	} else {
		ret = WBDE_OK;
	}

	/* bzero the newly allocated Memory */
	tmp = (uint8 *) pbuffer + old_len;
	if (new_len > old_len) {
		bzero(tmp, (new_len - old_len));
	}
end:
	if (ret != WBDE_OK) {
		WBD_ERROR("len[%d] %s\n", new_len, wbderrorstr(WBDE_MALLOC_FL));
	}
	if (error) {
		*error = ret;
	}

	WBD_EXIT();
	return pbuffer;
}

/* Common cli usage printing fn for master and slave apps */
static void
wbd_print_cli_usage(int argc, char **argv)
{
	printf("\n %s command line options:\n", ((argc > 1) ? argv[0] : ""));
	printf("-f | -h | -t\n");
}

/* Returns master's pid. */
static pid_t
wbd_get_master_pid()
{
	pid_t pid = -1;

	if ((pid = get_pid_by_name(WBD_MASTER_PROCESS_NAME1)) <= 0) {
		if ((pid = get_pid_by_name(WBD_MASTER_PROCESS_NAME2)) <= 0) {
			if ((pid = get_pid_by_name(WBD_MASTER_PROCESS)) <= 0) {
				WBD_ERROR("%s %s\n", WBD_MASTER_PROCESS,
					wbderrorstr(WBDE_PROC_NOT_RUNNING));
			}
		}

	}

	return pid;
}

/* Returns slave's pid. */
static pid_t
wbd_get_slave_pid()
{
	pid_t pid = -1;

	if ((pid = get_pid_by_name(WBD_SLAVE_PROCESS_NAME1)) <= 0) {
		if ((pid = get_pid_by_name(WBD_SLAVE_PROCESS_NAME2)) <= 0) {
			if ((pid = get_pid_by_name(WBD_SLAVE_PROCESS)) <= 0) {
				WBD_ERROR("%s %s\n", WBD_SLAVE_PROCESS,
					wbderrorstr(WBDE_PROC_NOT_RUNNING));
			}
		}

	}

	return pid;
}

/* Display tty info. */
static void
wbd_show_tty_info(char *name)
{
	pid_t pid = -1;
	FILE *fp = NULL;
	char *file = NULL;

	WBD_ENTER();

	/* Based of master / slave set tty file path.  */
	if (!strcmp(name, WBD_MASTER_PROCESS)) {
		if ((pid = wbd_get_master_pid()) <= 0) {
			goto end;
		}
		file = WBD_MASTER_FILE_TTY;
	} else if (!strcmp(name, WBD_SLAVE_PROCESS)) {
		if ((pid = wbd_get_slave_pid()) <= 0) {
			goto end;
		}
		file = WBD_SLAVE_FILE_TTY;
	} else {
		goto end;
	}

	fp = fopen(file, "w+");

	if (!fp) {
		WBD_ERROR("%s %s\n", wbderrorstr(WBDE_FILE_OPEN_FAILED), file);
		goto end;
	}

	fprintf(fp, "%s", ttyname(0));
	fclose(fp);
	kill(pid, SIGPWR);

end:
	WBD_EXIT();
	return;
}

/* Parse common cli arguments for master and slave apps */
void
wbd_parse_cli_args(int argc, char *argv[])
{
	char c;
	bool foreground = FALSE;

	if (argc > 1) {
		if ((c = getopt(argc, argv, "hHfFtT")) != -1) {
			switch (c) {
				case 'f':
				case 'F':
					foreground = TRUE;
					break;
				case 'h':
				case 'H':
					wbd_print_cli_usage(argc, argv);
					break;
				case 't':
				case 'T':
					wbd_show_tty_info(argv[0]);
					break;
				default:
					WBD_WARNING("%s invalid option\n", argv[0]);
			}
		}
		if (foreground == FALSE)
			exit(0);
	}

	if (foreground == FALSE) {
		if (daemon(1, 1) == -1) {
			perror("daemon");
			exit(errno);
		}
	}
}

/* get nvram setting to enable/disable log in syslogd */
static int
init_log_in_syslog(wbd_info_t *info)
{
	WBD_ENTER();

	/* WBD logs in syslogd is enabled or not */
	if (blanket_get_config_val_int(NULL, WBD_NVRAM_LOG_IN_SYSLOG, WBD_DEF_LOG_IN_SYSLOG)) {
		/* open syslog. explicit opening is optional; helps add ident,
		 * pid prefixes and set flags
		 */
		openlog((const char *)g_wbd_process_name, LOG_ODELAY, LOG_USER);

		info->flags |= WBD_INFO_FLAGS_LOG_IN_SYSLOG;
	} else {
		info->flags &= ~WBD_INFO_FLAGS_LOG_IN_SYSLOG;
	}

	WBD_EXIT();
	return WBDE_OK;
}

/* Helper function to get the auth type for corresponding akm str or oui */
static unsigned short
wbd_get_auth_type_from_akm(char *akm)
{
	unsigned short auth_type = 0;
	int idx, len = ARRAYSIZE(akm_to_authtype_map);
	wbd_akm_authtype_map_t *ptr;

	for (idx = 0; idx < len; idx++) {
		ptr = &akm_to_authtype_map[idx];
		if (!strcasecmp(akm, ptr->akm_str) || !strcasecmp(akm, ptr->akm_oui)) {
			auth_type = ptr->auth_type;
			break;
		}
	}

	return auth_type;
}

/* Get the auth type from the akm str */
int
wbd_akm_str_to_auth(char *akm, size_t akm_len, unsigned short *out_auth_type)
{
	char *save_ptr, *ptr;
	int idx = 0;
	int ret = WBDE_OK;

	WBD_ASSERT_ARG(akm, WBDE_INV_ARG);
	WBD_ASSERT_ARG(out_auth_type, WBDE_INV_ARG);

	while ((ptr = strtok_r(idx ? NULL : akm, "+", &save_ptr)) != NULL) {
		*out_auth_type |= wbd_get_auth_type_from_akm(ptr);
		idx++;
	}

end:
	return ret;
}

/* Get the akm str from auth type */
int
wbd_auth_to_akm_str(unsigned short auth_type, char *akm, size_t akm_len)
{
	int len;
	int ret = WBDE_OK;

	WBD_ASSERT_ARG(akm, WBDE_INV_ARG);

	bzero(akm, akm_len);

	if (auth_type & IEEE1905_AUTH_DPP) {
		snprintf(akm, akm_len, "%s", "dpp");
	}

	if (auth_type & IEEE1905_AUTH_SAE) {
		len = strlen(akm);
		if (akm_len > len + 4)
			snprintf(akm + len, akm_len - len, "%s", len ? "+sae" : "sae");
	}

	if (auth_type & IEEE1905_AUTH_WPA2PSK) {
		len = strlen(akm);
		if (akm_len > len + 4)
			snprintf(akm + len, akm_len - len, "%s", len ? "+psk" : "psk");
	}

	if (auth_type & IEEE1905_AUTH_SAE_EXT) {
		len = strlen(akm);
		if (akm_len > len + sizeof("+sae-ext"))
			snprintf(akm + len, akm_len - len, "%s", len ? "+sae-ext" : "sae-ext");
	}

end:
	return ret;
}

/* Allocate & Initialize the info structure */
wbd_info_t*
wbd_info_init(int *error, wbd_info_t *g_info, bool reload)
{
	int ret = WBDE_OK;
	wbd_info_t *info = NULL;
	WBD_ENTER();

	/* If just reload do not allocate memory just update the global pointer */
	if (reload && g_info) {
		info = g_info;
		goto skipalloc;
	}
	/* Allocate the info structure */
	info = (wbd_info_t*)wbd_malloc(sizeof(*info), &ret);
	WBD_ASSERT_MSG("WBD Info alloc failed... Aborting...\n");

	info->version = WBD_VERSION;
	info->map_mode = MAP_MODE_FLAG_DISABLED;

	/* get nvram settings to enable/disable file operation */
	init_blanket_info(&info->wbd_bkt_info);

	/* get nvram settings to enable/disable log in syslogd */
	init_log_in_syslog(info);

	info->hdl = bcm_usched_init();
	if (info->hdl == NULL) {
		WBD_ERROR("Failed to create usched handle\n");
		ret = WBDE_USCHED_ERROR;
		goto end;
	}

	/* Initialize FBT Information of all BSSes On this Device */
	bzero(&info->wbd_fbt_config, sizeof(info->wbd_fbt_config));
	wbd_ds_glist_init(&(info->wbd_fbt_config.entry_list));

	info->event_fd = INVALID_SOCKET;
	info->server_fd = INVALID_SOCKET;
	info->cli_server_fd = INVALID_SOCKET;
	wbd_ds_glist_init(&info->beacon_reports);
	wbd_ds_glist_init(&info->dpp_chirp_list);

	WBD_INFO("Info init done\n");

skipalloc:
	wbd_retrieve_common_config(info);

	/* If disabled just exit */
	if (MAP_IS_DISABLED(info->map_mode)) {
		WBD_ERROR("Multi-AP is disabled. map_mode: %d\n", info->map_mode);
		ret = WBDE_INV_MODE;
		goto end;
	}

end:
	if (error) {
		*error = ret;
	}
	WBD_EXIT();
	return info;
}

/* Cleanup Hostapd/Supplicant's control interface */
static void
wbd_info_cleanup_hapd_supp_wpa_ctrl(wbd_info_t *info)
{
	/* Cleanup Hostapd's control interface */
	if (info->hapd_ctrl_hdl.wpa_ctrl_handle != NULL) {
		wpa_ctrl_detach(info->hapd_ctrl_hdl.wpa_ctrl_handle);
		wpa_ctrl_close(info->hapd_ctrl_hdl.wpa_ctrl_handle);
		info->hapd_ctrl_hdl.wpa_ctrl_handle = NULL;
	}

	/* Cleanup Hostapd's control interface which is used for commands */
	if (info->hapd_ctrl_hdl.cmd_wpa_ctrl_handle != NULL) {
		wpa_ctrl_close(info->hapd_ctrl_hdl.cmd_wpa_ctrl_handle);
		info->hapd_ctrl_hdl.cmd_wpa_ctrl_handle = NULL;
	}

	/* Cleanup WPA supplicant's control interface */
	if (info->supp_ctrl_hdl.wpa_ctrl_handle != NULL) {
		wpa_ctrl_detach(info->supp_ctrl_hdl.wpa_ctrl_handle);
		wpa_ctrl_close(info->supp_ctrl_hdl.wpa_ctrl_handle);
		info->supp_ctrl_hdl.wpa_ctrl_handle = NULL;
	}

	/* Cleanup WPA supplicant's control interface which is used for commands */
	if (info->supp_ctrl_hdl.cmd_wpa_ctrl_handle != NULL) {
		wpa_ctrl_close(info->supp_ctrl_hdl.cmd_wpa_ctrl_handle);
		info->supp_ctrl_hdl.cmd_wpa_ctrl_handle = NULL;
	}
}

/* Close all the sockets */
static void
wbd_info_close_sockets(wbd_info_t *info)
{
	WBD_ENTER();

	wbd_close_socket(&info->event_fd);
	wbd_close_socket(&info->cli_server_fd);
	wbd_close_socket(&info->server_fd);
	wbd_close_socket(&info->qmd_ipc_fd);
	wbd_info_cleanup_hapd_supp_wpa_ctrl(info);

	WBD_EXIT();
}

/* Cleanup all the sockets and allocated memory */
void
wbd_info_cleanup(wbd_info_t *info)
{
	WBD_ENTER();

	if (!info) {
		goto end;
	}

	/* Remove all FBT Information data items */
	wbd_ds_glist_cleanup(&(info->wbd_fbt_config.entry_list));

	wbd_ds_cleanup_dpp_chirp_item_list(info);

	/* Stop the scheduler and deinit */
	if (info->hdl) {
		bcm_usched_stop(info->hdl);
		bcm_usched_deinit(info->hdl);
	}

	wbd_info_close_sockets(info);
	wbd_ds_cleanup_beacon_reports(info);
	/* cleanup probe STA table */
	wbd_ds_cleanup_prb_sta_table(info);

	free(info);
	info = NULL;

end:
	/* close the current syslog connection */
	closelog();

	WBD_INFO("Info Cleanup Done\n");
	WBD_EXIT();
}

/* Main loop which keeps on checking for the timers and fd's */
void
wbd_run(bcm_usched_handle *hdl)
{
	BCM_USCHED_STATUS status = BCM_USCHEDE_OK;

	WBD_INFO("Scheduler going to run\n");
	status = bcm_usched_run(hdl);
	WBD_WARNING("Return Code %d and Message : %s\n", status, bcm_usched_strerror(status));
}

/* Add FD to micro scheduler */
int
wbd_add_fd_to_schedule(bcm_usched_handle *hdl, int fd, void *arg, bcm_usched_fdscbfn *cbfn)
{
	int ret = WBDE_OK;
	int fdbits = 0;
	BCM_USCHED_STATUS status = 0;
	WBD_ENTER();

	if (fd != INVALID_SOCKET) {
		BCM_USCHED_SETFDMASK(fdbits, BCM_USCHED_MASK_READFD);
		status = bcm_usched_add_fd_schedule(hdl, fd, fdbits, cbfn, arg);
		if (status != BCM_USCHEDE_OK) {
			WBD_WARNING("Failed to add FD[%d]. Error : %s\n", fd,
				bcm_usched_strerror(status));
			ret = WBDE_USCHED_ERROR;
			goto end;
		}
	}

end:
	WBD_EXIT();
	return ret;
}

/* Add timers to micro scheduler with compare function which can be used to find the timer */
int
wbd_add_timers_ex(bcm_usched_handle *hdl, void *arg, unsigned long long timeout,
	bcm_usched_timerscbfn *cbfn, int repeat_flag, void *comparefn)
{
	bcm_usched_timer_entry_t entry;
	int ret = WBDE_OK;
	WBD_ENTER();

	bzero(&entry, sizeof(entry));
	entry.interval = timeout;
	entry.repeat_flag = repeat_flag;
	entry.cbfn = cbfn;
	entry.arg = arg;
	entry.comparefn = comparefn;

	if (bcm_usched_add_timer_ex(hdl, &entry) != BCM_USCHEDE_OK) {
		ret = WBDE_USCHED_ERROR;
	}

	WBD_EXIT();

	return ret;
}

/* Add timers to micro scheduler */
int
wbd_add_timers(bcm_usched_handle *hdl, void *arg, unsigned long long timeout,
	bcm_usched_timerscbfn *cbfn,
	int repeat_flag)
{
	int ret = WBDE_OK;
	BCM_USCHED_STATUS status = 0;
	WBD_ENTER();

	status = bcm_usched_add_timer(hdl, timeout, repeat_flag, cbfn, arg);
	if (status != BCM_USCHEDE_OK) {
		WBD_WARNING("Timeout[%llu]Msec arg[%p] cbfn[%p] Failed to add Timer. Error : %s\n",
			timeout, arg, cbfn, bcm_usched_strerror(status));
		if (status == BCM_USCHEDE_TIMER_EXISTS) {
			ret = WBDE_USCHED_TIMER_EXIST;
		} else {
			ret = WBDE_USCHED_ERROR;
		}
		goto end;
	}

end:
	WBD_EXIT();
	return ret;
}

/* Remove timers fm micro scheduler */
int
wbd_remove_timers(bcm_usched_handle *hdl, bcm_usched_timerscbfn *cbfn, void *arg)
{
	int ret = WBDE_OK;
	BCM_USCHED_STATUS status = 0;
	WBD_ENTER();

	status = bcm_usched_remove_timer(hdl, cbfn, arg);
	if (status != BCM_USCHEDE_OK) {
		WBD_WARNING("arg[%p] cbfn[%p] Failed to Remove Timer. Error : %s\n", arg, cbfn,
			bcm_usched_strerror(status));
		ret = WBDE_USCHED_ERROR;
		goto end;
	}

end:
	WBD_EXIT();
	return ret;
}

/* Gets common config settings for mastre and slave */
static int
wbd_retrieve_common_config(wbd_info_t *info)
{
	WBD_ENTER();
	char *str;
	int num = 0;

	/* Get NVRAM : Debug Message Level */
	wbd_msglevel = blanket_get_config_val_uint(NULL,
		WBD_NVRAM_MSGLVL, WBD_DEBUG_DEFAULT);
	/* Get NVRAM : Wi-Fi Blanket Application Mode */
	info->map_mode = blanket_get_config_val_int(NULL,
		WBD_NVRAM_MULTIAP_MODE, MAP_MODE_FLAG_DISABLED);
	/* Get NVRAM : Timeout for Slave to Unblock a Steering STA */
	info->max.tm_blk_sta = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_BLK_STA, WBD_TM_SLV_BLOCK_STA);
	/* Get NVRAM : Timeout for Slave to run Weak Client Watchdog */
	info->max.tm_wd_weakclient = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_SLV_WD_WEAK_CLIENT, WBD_TM_SLV_WD_WEAK_CLIENT);
	/* Get NVRAM : Timeout for Slave to run Target BSS Watchdog */
	info->max.tm_wd_tbss = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_SLV_WD_TARGET_BSS, WBD_TM_SLV_WD_TARGET_BSS);
	/* Get NVRAM : Timeout for RSSI received in beacon report */
	info->max.tm_bcn_rssi = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_SLV_WD_BCN_RSSI, WBD_TM_SLV_WD_BCN_RSSI);
	/* Get NVRAM : Timeout to read monitored RSSI for MAP */
	info->max.tm_map_monitor_read = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_MAP_MONITOR_READ, WBD_TM_MAP_MONITOR_READ);
	/* Get NVRAM : Timeout to read monitored RSSI for MAP */
	info->max.tm_map_send_bcn_report = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_MAP_SEND_BCN_REPORT, WBD_TM_MAP_SEND_BCN_REPORT);
	/* Get NVRAM : Timeout to autoconfiguration renew */
	info->max.tm_autoconfig_renew = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_AUTOCONFIG_RENEW, WBD_TM_AUTOCONFIG_RENEW);
	/* Get NVRAM : Timeout to send channel preference query */
	info->max.tm_channel_select = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_CHANNEL_SELECT, WBD_TM_CHANNEL_SELECT);
	/* Get NVRAM : Tiemout for slave process, after all AP configured */
	info->max.tm_process_ap_configure = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_PROCESS_AP_CONFIGURE, WBD_TM_PROCESS_AP_CONFIGURE);
	/* Get NVRAM : Timeout to send OnBoot Channel Scan Request by Master */
	info->max.tm_onboot_chscan_req = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_MTR_ONBOOT_CHSCAN_REQ, WBD_TM_MTR_ONBOOT_CHSCAN_REQ);
	/* Get NVRAM : Timeout for slave to do onboot scan */
	info->max.tm_do_onboot_scan = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_DO_ONBOOT_SCAN, WBD_TM_DO_ONBOOT_SCAN);
	/* Get NVRAM : ACTION fram intervval for home and off-channel weak STA */
	str = blanket_nvram_prefix_safe_get(NULL, WBD_NVRAM_TM_SLV_ACT_FRAME_INTERVAL);
	if (str) {
		num = sscanf(str, "%u %u", &info->max.offchan_af_period,
			&info->max.offchan_af_interval);
	}
	if (!str || num != 2) {
		info->max.offchan_af_period = WBD_TM_SLV_OFFCHAN_AF_PERIOD;
		info->max.offchan_af_interval = WBD_TM_SLV_OFFCHAN_AF_INTERVAL;
	}
	blanket_log_default_nvram("%s=%u %u\n", WBD_NVRAM_TM_SLV_ACT_FRAME_INTERVAL,
		info->max.offchan_af_period, info->max.offchan_af_interval);
	/* Get NVRAM : Timeout to remove stale client entry from slave */
	info->max.tm_remove_client = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_MTR_REMOVE_CLIENT_INTERVAL, WBD_TM_MTR_RM_CLIENT_INTERVAL);
	/* Get NVRAM : Remove client */
	if (blanket_get_config_val_int(NULL, WBD_NVRAM_REMOVE_CLIENT,
		WBD_DEF_REMOVE_CLIENT)) {
		info->flags |= WBD_INFO_FLAGS_REMOVE_CLIENT;
	} else {
		info->flags &= ~WBD_INFO_FLAGS_REMOVE_CLIENT;
	}
	/* Get NVRAM : Timeout to retry remove stale client entry from slave */
	info->max.tm_retry_remove_client = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_MTR_RTRY_REMOVE_CLIENT, WBD_TM_MTR_RTRY_RM_CLIENT);
	/* Get NVRAM : Timeout for Both to do rc restart gracefully */
	info->max.tm_rc_restart = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_RC_RESTART, WBD_TM_RC_RESTART);
	/* Get NVRAM : Multi channel band flag Support */
	str = blanket_nvram_safe_get(WBD_NVRAM_MCHAN_BAND_FLAG);
	if ((str[0] != '\0') && (str[0] != '0')) {
		info->mchan_band = (uint8)strtol(str, NULL, 0);
	} else if (blanket_get_config_val_int(NULL, WBD_NVRAM_MCHAN_SLAVE,
		WBD_DEF_MCHAN_SLAVE)) {
		info->mchan_band = WBD_BAND_LAN_ALL;
		WBD_DEBUG("Set mchan band flag [0x%x] for all bands\n", info->mchan_band);
	}
	/* Get NVRAM : Single channel backhaul operation enabled or not */
	if (blanket_get_config_val_int(NULL, WBD_NVRAM_ENAB_SINGLE_CHAN_BH,
		WBD_DEF_SCHAN_BH)) {
		info->flags |= WBD_INFO_FLAGS_SCHAN_BH_ENAB;
	} else {
		info->flags &= ~WBD_INFO_FLAGS_SCHAN_BH_ENAB;
	}
	/* Get NVRAM: Enable/disable smart conversion of beacon report rcpi */
	if (blanket_get_config_val_int(NULL, WBD_NVRAM_SMART_CONV_RCPI,
		WBD_DEF_SMART_CONV_RCPI)) {
		info->flags |= WBD_INFO_FLAGS_SMART_CONV_RCPI;
	} else {
		info->flags &= ~WBD_INFO_FLAGS_SMART_CONV_RCPI;
	}
	/* Get NVRAM : valid rssi range */
	str = blanket_nvram_prefix_safe_get(NULL, WBD_NVRAM_VALID_RSSI_RANGE);
	if (str) {
		int max, min;
		num = sscanf(str, "%d %d", &max, &min);
		info->rssi_max = (int8)max;
		info->rssi_min = (int8)min;
	}
	if (!str || num != 2) {
		info->rssi_max = WBD_DEF_RSSI_MAX;
		info->rssi_min = WBD_DEF_RSSI_MIN;
	}
	blanket_log_default_nvram("%s=%d %d\n", WBD_NVRAM_VALID_RSSI_RANGE, info->rssi_max,
			info->rssi_min);
	/* Get NVRAM : Real Free space path loss between 2G and 5G */
	info->crossband_rssi_est = (uint8)blanket_get_config_val_uint(NULL,
		WBD_NVRAM_CROSSBAND_RSSI_EST, WBD_DEF_CROSSBAND_RSSI_EST);
	/* Get NVRAM : Real Free space path loss between 5G and 6G */
	info->crossband_rssi_est_5g6g = (uint8)blanket_get_config_val_uint(NULL,
		WBD_NVRAM_CROSSBAND_RSSI_EST_5G6G, WBD_DEF_CROSSBAND_RSSI_EST_5G6G);
	/* Get STEER Retry configs */
	str = blanket_nvram_safe_get(WBD_NVRAM_STEER_RETRY_CONFIG);
	if (str) {
		num = sscanf(str, "%d %d",
			&info->steer_retry_config.tm_gap,
			&info->steer_retry_config.retry_count);
	}
	if (!str || num != 2) {
		info->steer_retry_config.tm_gap = WBD_TM_STEER_RETRY_INTRVL;
		info->steer_retry_config.retry_count = WBD_STEER_RETRY_COUNT;
		WBD_WARNING("%s : %s = %s\n", wbderrorstr(WBDE_INV_NVVAL),
			WBD_NVRAM_STEER_RETRY_CONFIG, str);
	}
	/* Get NVRAM : Timeout to remove probe STA entry */
	info->max.tm_probe = blanket_get_config_val_int(NULL, WBD_NVRAM_TM_PROBE, WBD_TM_PROBE);

	/* Local steering allowed or not */
	if (blanket_get_config_val_int(NULL, WBD_NVRAM_BAND_STEER, WBD_DEF_BAND_STEER)) {
		info->flags |= WBD_INFO_FLAGS_BAND_STEER;
	} else {
		info->flags &= ~WBD_INFO_FLAGS_BAND_STEER;
	}

	/* Upstream AP or not */
	if (blanket_get_config_val_int(NULL, WBD_NVRAM_UAP, WBD_DEF_UAP)) {
		info->flags |= WBD_INFO_FLAGS_UAP;
	} else {
		info->flags &= ~WBD_INFO_FLAGS_UAP;
	}

	/* Get NVRAM : Timeout to run backhaul STA weak client watchdog */
	info->max.tm_wd_bh_weakclient = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_BH_WD_WEAK_CLIENT, WBD_TM_BH_WD_WEAK_CLIENT);

	/* Get NVRAM : Timeout for Master to run Target BSS Watchdog for Backhaul STAs */
	info->max.tm_wd_bh_tbss = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_SLV_WD_BH_TARGET_BSS, WBD_TM_SLV_WD_BH_TARGET_BSS);

	/* Get NVRAM : Timeout for Master to run Target BSS Watchdog for Backhaul Optimization */
	info->max.tm_wd_bh_opt_tbss = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_SLV_WD_BH_OPT_TARGET_BSS, WBD_TM_SLV_WD_BH_OPT_TARGET_BSS);

	/* Hostapd is enabled or not */
	if (blanket_get_config_val_int(NULL, NVRAM_HAPD_ENABLED, 0)) {
		info->flags |= WBD_INFO_FLAGS_IS_HAPD_ENABLED;
	} else {
		info->flags &= ~WBD_INFO_FLAGS_IS_HAPD_ENABLED;
	}

	/* MAP certification is enabled or not */
	if (blanket_get_config_val_int(NULL, NVRAM_MAP_CERT, WBD_DEF_MAP_CERT)) {
		info->flags |= WBD_INFO_FLAGS_MAP_CERT;
	} else {
		info->flags &= ~WBD_INFO_FLAGS_MAP_CERT;
	}

	/* Onboot Channel Scan is Forced on RootAP or not */
	if (blanket_get_config_val_int(NULL, NVRAM_MAP_CHSCAN_FORCED_ONBOOT,
		DEF_MAP_CHSCAN_FORCED_ONBOOT)) {
		info->flags |= WBD_INFO_FLAGS_FORCED_ONBOOT;
	} else {
		info->flags &= ~WBD_INFO_FLAGS_FORCED_ONBOOT;
	}

	/* Get NVRAM : MultiAP Profile */
	info->map_profile = (uint8)blanket_get_config_val_uint(NULL,
		NVRAM_MAP_PROFILE, WBD_DEF_MAP_PROFILE);

	/* DPP is supported or not by checking private key is set or not. Also check the profile */
	if ((info->map_profile != ieee1905_map_profile0) &&
		(info->map_profile != ieee1905_map_profile2)) {
		if (strlen(blanket_nvram_safe_get(NVRAM_MAP_DPP_PRIV_KEY)) > 0) {
			info->flags |= WBD_INFO_FLAGS_DPP_ENABLED;
		} else {
			info->flags &= ~WBD_INFO_FLAGS_DPP_ENABLED;
			WBD_WARNING("NVRAM %s not set cannot support DPP\n",
				NVRAM_MAP_DPP_PRIV_KEY);
		}
	} else {
		info->flags &= ~WBD_INFO_FLAGS_DPP_ENABLED;
		WBD_WARNING("Profile is %d. DPP is not supported\n", info->map_profile);
	}

	/* Get NVRAM : 2G RSSI for backhaul STA above which band steering can be considered */
	info->t_2g_bs_bsta_rssi = blanket_get_config_val_int(NULL,
		NVRAM_MAP_2G_BSTA_BS_RSSI_THLD, WBD_DEF_2G_BSTA_BS_RSSI_THLD);

	info->max.tm_wd_fbt_resp = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_SLV_WD_FBT_RESP, WBD_TM_SLV_WD_FBT_RESP);

	info->max.tm_per_chan_bcn_req = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_PER_CHAN_BCN_REQ, WBD_MIN_BCN_METRIC_QUERY_DELAY);

	info->max.tm_dpp_onboarding = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_DPP_ONBOARDING, WBD_TM_DPP_ONBOARDING);

	info->max.tm_policy_config_req = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_POLICY_CONFIG_REQ, WBD_TM_POLICY_CONFIG_REQ);

	info->hostapd_dpp_tcp_port = blanket_get_config_val_int(NULL,
		WBD_NVRAM_HOSTAPD_DPP_TCP_PORT, WBD_DEF_HOSTAPD_DPP_TCP_PORT);

	info->hostapd_dpp_ctrl_tcp_port = blanket_get_config_val_int(NULL,
		WBD_NVRAM_HOSTAPD_DPP_CTRL_TCP_PORT, WBD_DEF_HOSTAPD_DPP_CTRL_TCP_PORT);

	info->supp_dpp_ctrl_tcp_port = blanket_get_config_val_int(NULL,
		WBD_NVRAM_SUPP_DPP_CTRL_TCP_PORT, WBD_DEF_SUPP_DPP_CTRL_TCP_PORT);

	info->max.tm_quit_sta = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_QUIT_STA, WBD_TM_QUIT_STA);

	info->max.tm_disassoc_imminent = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_DISASSOC_IMMINENT, WBD_TM_DISASSOC_IMMINENT);

	/* Get NVRAM : Timeout for Slave to do QMD Reload */
	info->max.tm_qmd_reload = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_QMD_RELOAD, WBD_TM_QMD_RELOAD);

	/* Get NVRAM : Timeout for Controller to Send Vendor NVRAMs */
	info->max.tm_send_vndr_nvram = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_MTR_SEND_VNDR_NVRAM, WBD_TM_MTR_SEND_VNDR_NVRAM);

	WBD_DEBUG("%s=%d\n %s=%d\n"
		" %s=%d\n %s=%d\n %s=%d\n"
		" %s=%d\n %s=%d\n %s=%d\n %s=%d\n %s=%d\n"
		" %s=%d %d\n %s=STEER Fail Tm[%d] STEER Fail Repeat Cnt[%d]\n"
		" %s=%d\n %s=%d\n %s=%d\n %s=%d\n %s=%d\n %s=%d\n %s=%d\n %s=%d\n %s=%d\n"
		" %s=%d\n %s=%d\n %s=%d\n %s=%d\n %s=%d\n %s=%d\n %s=%d\n FLAGS=0x%x\n",
		WBD_NVRAM_MSGLVL, wbd_msglevel,
		WBD_NVRAM_MULTIAP_MODE, info->map_mode,
		WBD_NVRAM_TM_BLK_STA, info->max.tm_blk_sta,
		WBD_NVRAM_TM_SLV_WD_WEAK_CLIENT, info->max.tm_wd_weakclient,
		WBD_NVRAM_TM_SLV_WD_TARGET_BSS, info->max.tm_wd_tbss,
		WBD_NVRAM_TM_MTR_REMOVE_CLIENT_INTERVAL, info->max.tm_remove_client,
		WBD_NVRAM_TM_MTR_RTRY_REMOVE_CLIENT, info->max.tm_retry_remove_client,
		WBD_NVRAM_TM_RC_RESTART, info->max.tm_rc_restart,
		WBD_NVRAM_CROSSBAND_RSSI_EST, info->crossband_rssi_est,
		WBD_NVRAM_CROSSBAND_RSSI_EST_5G6G, info->crossband_rssi_est_5g6g,
		WBD_NVRAM_TM_SLV_ACT_FRAME_INTERVAL, info->max.offchan_af_period,
		info->max.offchan_af_interval,
		WBD_NVRAM_STEER_RETRY_CONFIG, info->steer_retry_config.tm_gap,
		info->steer_retry_config.retry_count,
		WBD_NVRAM_TM_PROBE, info->max.tm_probe,
		WBD_NVRAM_TM_BH_WD_WEAK_CLIENT, info->max.tm_wd_bh_weakclient,
		WBD_NVRAM_TM_SLV_WD_BH_TARGET_BSS, info->max.tm_wd_bh_tbss,
		WBD_NVRAM_TM_SLV_WD_BH_OPT_TARGET_BSS, info->max.tm_wd_bh_opt_tbss,
		WBD_NVRAM_TM_SLV_WD_FBT_RESP, info->max.tm_wd_fbt_resp,
		WBD_NVRAM_TM_PER_CHAN_BCN_REQ, info->max.tm_per_chan_bcn_req,
		NVRAM_MAP_PROFILE, info->map_profile,
		NVRAM_MAP_2G_BSTA_BS_RSSI_THLD, info->t_2g_bs_bsta_rssi,
		WBD_NVRAM_TM_DPP_ONBOARDING, info->max.tm_dpp_onboarding,
		WBD_NVRAM_TM_POLICY_CONFIG_REQ, info->max.tm_policy_config_req,
		WBD_NVRAM_HOSTAPD_DPP_TCP_PORT, info->hostapd_dpp_tcp_port,
		WBD_NVRAM_HOSTAPD_DPP_CTRL_TCP_PORT, info->hostapd_dpp_ctrl_tcp_port,
		WBD_NVRAM_SUPP_DPP_CTRL_TCP_PORT, info->supp_dpp_ctrl_tcp_port,
		WBD_NVRAM_TM_QUIT_STA, info->max.tm_quit_sta,
		WBD_NVRAM_TM_QMD_RELOAD, info->max.tm_qmd_reload,
		WBD_NVRAM_TM_MTR_SEND_VNDR_NVRAM, info->max.tm_send_vndr_nvram,
		info->flags);

	WBD_EXIT();
	return WBDE_OK;
}

/* Gets list of mac list from NVRAM and store it in glist */
int
wbd_retrieve_maclist_from_nvram(const char *nvramval, wbd_glist_t *list)
{
	int ret = WBDE_OK;
	char *tmpmaclist = NULL, *strmaclist = NULL;
	char *mac = NULL;
	const char token[] = " ";
	struct ether_addr ether_mac;
	WBD_ENTER();

	/* Get maclist from NVRAM, separated by " " (space) */
	tmpmaclist = blanket_nvram_safe_get(nvramval);
	WBD_ASSERT_ARG(tmpmaclist, WBDE_OK);

	strmaclist = strdup(tmpmaclist);
	WBD_ASSERT_ARG(strmaclist, WBDE_MALLOC_FL);

	/* Each MAC is separated by space */
	mac = strtok(strmaclist, token);
	while (mac != NULL) {
		/* Convert string MAC to ether_addr */
		if (wbd_ether_atoe(mac, &ether_mac)) {
			/* Add to list */
			wbd_ds_add_mac_to_maclist(list, &ether_mac, NULL);
		} else {
			WBD_WARNING("%s\n", wbderrorstr(WBDE_INV_MAC));
		}
		mac = strtok(NULL, token);
	}
	free(strmaclist);

end:
	WBD_EXIT();
	return ret;
}

/* To get the digit of Bridge in which Interface belongs */
int
wbd_get_ifname_bridge(char* ifname, int *out_bridge)
{
	int ret = WBDE_OK;

	/* Validate arg */
	WBD_ASSERT_ARG(ifname, WBDE_INV_ARG);
	WBD_ASSERT_ARG(out_bridge, WBDE_INV_ARG);
	*out_bridge = -1;

	/* Find ifname in LAN Network and Guest Network by bridge name store in lanX_ifname. */
	for (int i = 0; i < WLIFU_MAX_NO_BRIDGE; i++) {
		char lan_ifnames[NVRAM_MAX_PARAM_LEN] = {0};

		if (i == 0) {
			sprintf(lan_ifnames, "lan_ifnames");
		} else {
			sprintf(lan_ifnames, "lan%d_ifnames", i);
		}

		if (find_in_list(nvram_safe_get(lan_ifnames), ifname)) {
			*out_bridge = i;
			goto end;
		}
	}

	/* Control reached here, means ifname is not valid */
	ret = WBDE_INV_IFNAME;

end:
	return ret;
}

/* Gets WBD Band Enumeration from ifname's Chanspec & Bridge Type */
int
wbd_identify_wbd_band_type(chanspec_t ifr_chanspec, int *out_band)
{
	int ret = WBDE_OK, channel = 0;
	WBD_ENTER();

	WBD_ASSERT_ARG(out_band, WBDE_INV_ARG);
	*out_band = WBD_BAND_LAN_INVALID;

	/* Fetch Current Channel form Chanspec */
	channel = CHSPEC_CHANNEL(ifr_chanspec);

	/* If Current Channel is in Band 2G */
	if (CHSPEC_IS2G(ifr_chanspec)) {
		/* WBD band type is LAN_2G */
		*out_band = WBD_BAND_LAN_2G;

		/* If Current Channel is in Band 5G */
	} else if (CHSPEC_IS5G(ifr_chanspec)) {

		if (channel < 100) {
			/* WBD band type is LAN_5GL */
			*out_band = WBD_BAND_LAN_5GL;
		} else {
			/* WBD band type is LAN_5GH */
			*out_band = WBD_BAND_LAN_5GH;
		}
	} else if (CHSPEC_IS6G(ifr_chanspec)) {
		*out_band = WBD_BAND_LAN_6G;
	}

end:
	WBD_EXIT();
	return ret;
}

/* Processes the Version CLI command */
void
wbd_process_version_cli_cmd(wbd_com_handle *hndl, int childfd, void *cmddata, void *arg)
{
	char tmpdata[WBD_MAX_BUF_256];
	wbd_cli_send_data_t *clidata = (wbd_cli_send_data_t*)cmddata;
	WBD_ENTER();

	snprintf(tmpdata, sizeof(tmpdata), "Current Version is : %d\n", WBD_VERSION);
	if (wbd_com_send_cmd(hndl, childfd, tmpdata, NULL) != WBDE_OK) {
		WBD_WARNING("Failed to send CLI version response\n");
	}

	if (clidata)
		free(clidata);

	WBD_EXIT();
	return;
}

/* Processes the Set Message Level command */
void
wbd_process_set_msglevel_cli_cmd(wbd_com_handle *hndl, int childfd, void *cmddata, void *arg)
{
	char tmpdata[WBD_MAX_BUF_256];
	wbd_cli_send_data_t *clidata = (wbd_cli_send_data_t*)cmddata;
	WBD_ENTER();

	wbd_msglevel = clidata->msglevel;
	blanket_set_msglevel(wbd_msglevel);
	snprintf(tmpdata, sizeof(tmpdata), "Set %d\n", clidata->msglevel);
	if (wbd_com_send_cmd(hndl, childfd, tmpdata, NULL) != WBDE_OK) {
		WBD_WARNING("Failed to send set Message Level CLI response\n");
	}

	free(clidata);

	WBD_EXIT();
	return;
}

/* Formats the SSID */
int
wbd_wl_format_txt(char* outbuf, int outbuf_len, uint8* txt, int txt_len)
{
	int i, c;
	char *p = outbuf;
	size_t remaining;

	WBD_ENTER();

	if (!outbuf || outbuf_len < 1 || !txt || txt_len < 0) {
		WBD_ERROR("Invalid parameters\n");
		if (outbuf && outbuf_len > 0) {
			outbuf[0] = '\0';
		}
		WBD_EXIT();
		return 0;
	}

	if (txt_len > 32) txt_len = 32;

	for (i = 0; i < txt_len; i++) {
		/* Ensure we have space for worst case: 2 escape chars + null terminator */
		remaining = outbuf_len - (p - outbuf);
		if (remaining < 3) {
			WBD_WARNING("Output buffer too small, truncating at %d bytes\n",
				(int)(p - outbuf));
			break;
		}

		c = (int)txt[i];

		switch(c) {
		case '\"':
			*p++ = '\\';
			*p++ = '\"';
			break;
		case '\\':
			*p++ = '\\';
			*p++ = '\\';
			break;
		case '`':
			*p++ = '\\';
			*p++ = '`';
			break;
		case '$':
			*p++ = '\\';
			*p++ = '$';
			break;
		case '\033':
			*p++ = '\\';
			*p++ = 'e';
			break;
		case '\r':
			*p++ = '\\';
			*p++ = 'r';
			break;
		case '\t':
			*p++ = '\\';
			*p++ = 't';
			break;
		default:
			if (isprint((uchar)c)) {
				*p++ = (char)c;
			} else {
				/* Need 4 bytes for \xHH format + null */
				if (remaining < 5) break;
				p += snprintf(p, remaining, "\\x%02X", c);
			}
			break;
		}
	}
	*p = '\0';

	WBD_EXIT();
	return p - outbuf;
}

static char wbd_undeferrstr[32];
static const char *wbderrorstrtable[] = WBDERRSTRINGTABLE;

/* Convert the error codes into related error strings  */
const char *
wbderrorstr(int wbderror)
{
	/* check if someone added a wbderror code but forgot to add errorstring */
	assert(ABS(WBDE_LAST) == (ARRAYSIZE(wbderrorstrtable) - 1));

	/* check if wbderror is valid */
	if (wbderror > 0 || wbderror < WBDE_LAST) {
		snprintf(wbd_undeferrstr, sizeof(wbd_undeferrstr), "Undefined error %d", wbderror);
		return wbd_undeferrstr;
	}

	/* check if someone added a errorstring longer than allowed */
	assert(strlen(wbderrorstrtable[-wbderror]) < WBDE_STRLEN);

	return wbderrorstrtable[-wbderror];
}

/* strcat function with relloc buffer functionality in-built */
int
wbd_strcat_with_realloc_buffer(char **outdata, int* outlen,
	int *totlen, int len_extend, char *tmpline)
{
	int ret = WBDE_OK;
	char *tmp = NULL;
	WBD_ENTER();

	if ((*totlen + strlen(tmpline) + 1) > *outlen) {
		*outlen += len_extend;
		tmp = (char*)realloc(*outdata, sizeof(char) * (*outlen));
		if (tmp == NULL) {
			WBD_ERROR("%s of %d\n", wbderrorstr(WBDE_REALLOC_FL), (*outlen));
			ret = WBDE_REALLOC_FL;
			goto end;
		}
		*outdata = tmp;
	}
	strncat(*outdata, tmpline, ((*outlen) - (*totlen) - 1));
	*totlen += strlen(tmpline);

end:
	WBD_EXIT();
	return ret;
}

/* Get output buffer for Monitored STA Item */
static int
wbd_snprintf_monitor_sta_info(wbd_monitor_sta_item_t *sta_item, char* format, char **outdata,
	int* outlen, int *totlen, int len_extend, int index)
{
	int ret = WBDE_OK, rssi = 0;
	char tmpline[WBD_MAX_BUF_512] = {0};
	WBD_ENTER();

	/* Check if valid 802.11k Beacon Report RSSI is present, show it, else show STAMON RSSI */
	rssi = (WBD_RSSI_VALID(sta_item->bcn_rpt_rssi)) ? sta_item->bcn_rpt_rssi : sta_item->rssi;
	snprintf(tmpline, sizeof(tmpline), format, index, ETHER_TO_MACF(sta_item->sta_mac), rssi);

	ret = wbd_strcat_with_realloc_buffer(outdata, outlen, totlen, len_extend, tmpline);

	WBD_EXIT();
	return ret;
}

/* Get output buffer for i5_ifr Item */
int
wbd_snprintf_i5_device(i5_dm_device_type *device, char *format, char **outdata, int *outlen,
	int *totlen, int len_extend)
{
	int ret = WBDE_OK;
	char tmpline[WBD_MAX_BUF_512] = {0};

	snprintf(tmpline, sizeof(tmpline), format,
		MAC2STRDBG(device->DeviceId),
		I5_IS_MULTIAP_CONTROLLER(device->flags) ? "Controller " : "",
		I5_IS_MULTIAP_AGENT(device->flags) ? "Agent " : "",
		I5_IS_REGISTRAR(device->flags) ? "Registrar " : "");

	ret = wbd_strcat_with_realloc_buffer(outdata, outlen, totlen, len_extend, tmpline);

	WBD_EXIT();

	return ret;
}

/* Get output buffer for i5_clients Item */
int
wbd_snprintf_i5_clients(i5_dm_bss_type *bss, char **outdata, int *outlen, int *totlen,
	int len_extend, bool is_bssid_req)
{
	int ret = WBDE_OK, idx = 0;
	char tmp[WBD_MAX_BUF_512] = {0};
	i5_dm_clients_type *client = NULL;
	wbd_assoc_sta_item_t *assoc_sta = NULL;
	WBD_ENTER();

	if (bss->ClientsNumberOfEntries > 0) {
		if (is_bssid_req) {
			snprintf(tmp, sizeof(tmp), CLI_CMD_I5_ASSOCLIST_BSSID_FMT,
				MAC2STRDBG(bss->BSSID), bss->ClientsNumberOfEntries);
		}
		ret = wbd_strcat_with_realloc_buffer(outdata, outlen, totlen, len_extend, tmp);

		foreach_i5glist_item(client, i5_dm_clients_type, bss->client_list) {
			char buf[WBD_MAX_BUF_128] = {0};
			char *status = NULL;

			assoc_sta = (wbd_assoc_sta_item_t*)client->vndr_data;
			if (assoc_sta == NULL) {
				continue;
			}

			status = (assoc_sta->status == WBD_STA_STATUS_WEAK) ? "Weak" :
				(assoc_sta->status == WBD_STA_STATUS_STRONG) ? "STRONG" : "Normal";

			if ((assoc_sta->status == WBD_STA_STATUS_WEAK) ||
				(assoc_sta->status == WBD_STA_STATUS_STRONG) ||
				(WBD_ASSOC_ITEM_IS_BH_OPT(assoc_sta->flags))) {
				snprintf(buf, sizeof(buf), "  Rssi: %d  TxRate: %d Mbps",
					WBD_RCPI_TO_RSSI(client->link_metric.rcpi[0]),
					client->link_metric.downlink_rate);
			}

			snprintf(tmp, sizeof(tmp), CLI_CMD_I5_ASSOCLIST_DTL_FMT,
				++idx, MAC2STRDBG(client->mac), status, buf[0] != '\0' ? buf : "");

			ret = wbd_strcat_with_realloc_buffer(outdata, outlen, totlen,
				len_extend, tmp);
		}
	}

	WBD_EXIT();

	return ret;
}

/* Get output buffer for i5_client Item */
int
wbd_snprintf_i5_client(i5_dm_clients_type *client, char *format, char **outdata, int *outlen,
	int *totlen, int len_extend, int index)
{

	int ret = WBDE_OK;
	char tmpline[WBD_MAX_BUF_1024] = {0}, *status = NULL, *unit = NULL;
	wbd_assoc_sta_item_t *assoc_sta = NULL;
	i5_dm_device_type *device;
	i5_dm_interface_type *ifr;
	i5_dm_bss_type *bss;
	unsigned char byte_cntr_unit;

	bss = (i5_dm_bss_type*)WBD_I5LL_PARENT(client);
	ifr = (i5_dm_interface_type*)WBD_I5LL_PARENT(bss);
	device = (i5_dm_device_type*)WBD_I5LL_PARENT(ifr);
	byte_cntr_unit = device->p2ApCap.byte_cntr_unit;

	assoc_sta = (wbd_assoc_sta_item_t*)client->vndr_data;
	if (assoc_sta == NULL) {
		return -1;
	}

	unit = (I5_P2APCAP_COUNTER_UNITS_GET(byte_cntr_unit)
		== I5_P2APCAP_COUNTER_UNITS_KBYTES) ? "(KiB)" :
		(I5_P2APCAP_COUNTER_UNITS_GET(byte_cntr_unit)
		== I5_P2APCAP_COUNTER_UNITS_MBYTES) ? "(MiB)" : "";

	status = (assoc_sta->status == WBD_STA_STATUS_WEAK) ? "WEAK" :
		(assoc_sta->status == WBD_STA_STATUS_STRONG) ? "STRONG" : "NORMAL";

	snprintf(tmpline, sizeof(tmpline), format,
		index, MAC2STRDBG(client->mac), status,
		WBD_RCPI_TO_RSSI(client->link_metric.rcpi[0]),
		client->link_metric.downlink_rate,
		client->link_metric.uplink_rate,
		client->link_metric.last_data_downlink_rate,
		client->link_metric.last_data_uplink_rate,
		unit, client->traffic_stats.bytes_sent,
		unit, client->traffic_stats.bytes_recv,
		client->traffic_stats.packets_sent,
		client->traffic_stats.packets_recv,
		client->traffic_stats.tx_packet_err,
		client->traffic_stats.rx_packet_err,
		client->traffic_stats.retransmission_count);

	ret = wbd_strcat_with_realloc_buffer(outdata, outlen, totlen, len_extend, tmpline);

	WBD_EXIT();

	return ret;
}

/* Get output buffer for i5_bss Item */
int
wbd_snprintf_i5_bss(i5_dm_bss_type *bss, char *format, char **outdata, int *outlen,
	int *totlen, int len_extend, bool include_clients, bool include_monitored_stas)
{
	int ret = WBDE_OK;
	char tmpline[WBD_MAX_BUF_512] = {0}, tmpchbuf[CHANSPEC_STR_LEN];
	char tmp[WBD_MAX_BUF_32] = {0}, map[WBD_MAX_BUF_128] = {0};
	i5_dm_interface_type *ifr = NULL;
	WBD_ENTER();

	ifr = (i5_dm_interface_type*)WBD_I5LL_PARENT(bss);

	if (wf_chspec_valid(ifr->chanspec)) {
		wf_chspec_ntoa(ifr->chanspec, tmpchbuf);
		snprintf(tmp, sizeof(tmp), "%s, %s", CHSPEC_IS2G(ifr->chanspec) ? "2G" :
			(CHSPEC_IS6G(ifr->chanspec) ? "6G" :"5G"),
			tmpchbuf);
	} else {
		snprintf(tmp, sizeof(tmp), "Invalid chanspec 0x%x", ifr->chanspec);
	}

	if (bss->mapFlags > 0) {
		snprintf(map, sizeof(map), "0x%02X(%s%s%s%s)", bss->mapFlags,
			I5_IS_BSS_FRONTHAUL(bss->mapFlags) ? "Fronthaul" : "",
			((I5_IS_BSS_FRONTHAUL(bss->mapFlags) && I5_IS_BSS_BACKHAUL(bss->mapFlags)) ?
			" " : ""), I5_IS_BSS_BACKHAUL(bss->mapFlags) ? "Backhaul" : "",
			I5_IS_BSS_GUEST(bss->mapFlags) ? " Guest" : "");
	}

	snprintf(tmpline, sizeof(tmpline), format, MAC2STRDBG(bss->BSSID),
		bss->ssid.SSID_len, bss->ssid.SSID, tmp, map);
	ret = wbd_strcat_with_realloc_buffer(outdata, outlen, totlen, len_extend, tmpline);

	if (include_clients) {
		ret = wbd_snprintf_i5_clients(bss, outdata, outlen, totlen, len_extend, FALSE);
	}

	/* Fetch monitored sta in the bss */
	if (include_monitored_stas) {
		int iter_sta = 0;
		wbd_bss_item_t *bss_data = (wbd_bss_item_t*)bss->vndr_data;
		wbd_monitor_sta_item_t *sta_item = NULL;
		dll_t *sta_item_p;

		if (bss_data == NULL) {
			goto end;
		}

		foreach_glist_item(sta_item_p, bss_data->monitor_sta_list) {
			iter_sta++;
			sta_item = (wbd_monitor_sta_item_t*)sta_item_p;
			ret = wbd_snprintf_monitor_sta_info(sta_item, CLI_CMD_CLILST_MONITOR_INFO,
				outdata, outlen, totlen, WBD_MAX_BUF_8192, iter_sta);

		}
	}

end:
	WBD_EXIT();

	return ret;
}

/* Get Bridge MAC */
int
wbd_get_bridge_mac(struct ether_addr *addr)
{
	int ret = WBDE_OK;
	char *nvval = NULL;
	WBD_ENTER();

	nvval = blanket_nvram_prefix_safe_get(NULL, NVRAM_LAN_HWADDR);
	WBD_GET_VALID_MAC(nvval, addr, "", WBDE_INV_MAC);

end:
	WBD_EXIT();
	return ret;
}

/* Replace all occurrences of a character "old" with "new" */
void
wbd_strrep(char *list, char c_old, char c_new)
{
	int iter = 0;

	for (iter = 0; (list[iter] != '\0'); iter++) {
		if (list[iter] == c_old) {
			list[iter] = c_new;
		}
	}
}

/* In the space-separated/null-terminated list(haystack), find total number of "needle" s */
int
wbd_count_needles(char *haystack)
{
	int iter = 0, state = 0, needles = 0;

	for (iter = 0; (haystack[iter] != '\0'); iter++) {

		/* check if current char is white space or new line or tab */
		if ((haystack[iter] == ' ') ||
			(haystack[iter] == '\n') || (haystack[iter] == '\t')) {
			state = 0;
		} else if (state == 0) {
			state = 1;
			needles++;
		}
	}
	return needles;
}

/* Concatinate 2 space-separated/null-terminated lists(haystack) by removing duplicates */
void
wbd_concat_list(char *list1, char *list2, char *out_list, int out_sz)
{
	char *next;
	char field[WBD_MAX_BUF_256];

	foreach(field, list1, next) {
		add_to_list(field, out_list, out_sz);
	}

	foreach(field, list2, next) {
		add_to_list(field, out_list, out_sz);
	}
}

/* Function to display tty output. */
void
wbd_tty_hdlr(char *file)
{
	char ttybuf[WBD_MAX_BUF_32] = "";
	FILE *fp;
	int fd;

	WBD_ENTER();

	if ((fp = fopen(file, "r")) == NULL) {
		WBD_ERROR("%s %s\n", wbderrorstr(WBDE_FILE_OPEN_FAILED), file);
		goto end;
	}

	/* Read from fp and store in ttybuf. */
	(void)fgets(ttybuf, sizeof(ttybuf), fp);
	(void)fclose(fp);

	if (ttybuf[0] == '\0') {
		WBD_ERROR("%s %s\n", file,  wbderrorstr(WBDE_FILE_IS_EMPTY));
		goto end;
	}

	/* Open in read and write mode. */
	if ((fd = open(ttybuf, O_RDWR, 0644)) == -1) {
		WBD_ERROR("%s %s!\n", wbderrorstr(WBDE_FILE_OPEN_FAILED), ttybuf);
		goto end;
	}

	/* Duplicate the fd. */
	if (dup2(fd, STDOUT_FILENO) == -1) {
		WBD_ERROR("%s %s.\n", wbderrorstr(WBDE_STDOUT_SWITCH_FAIL), ttybuf);
	}

	/* Close fd. */
	close(fd);

end:
	WBD_EXIT();
	return;
}

/* Checks whether FBT is enabled or not from NVRAMs */
int
wbd_is_fbt_nvram_enabled(char *prefix)
{
	int fbt = WBD_FBT_DEF_FBT_DISABLED;
	char *nvval;
	WBD_ENTER();

	/* Check if the akm contains psk2ft/saeft or not */
	nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_AKM);

	/* If the security is psk2, then psk2ft should be present */
	if (find_in_list(nvval, "psk2")) {
		if (find_in_list(nvval, "psk2ft") == NULL) {
			WBD_INFO("%s%s[%s]. Not psk2ft\n", prefix, NVRAM_AKM, nvval);
			goto end;
		}
	}

	/* If the security is sae, then saeft should be present */
	if (find_in_list(nvval, "sae")) {
		if (find_in_list(nvval, "saeft") == NULL) {
			WBD_INFO("%s%s[%s]. Not saeft\n", prefix, NVRAM_AKM, nvval);
			goto end;
		}
	}

	fbt = blanket_get_config_val_int(prefix, WBD_NVRAM_FBT, WBD_FBT_NOT_DEFINED);

end:
	WBD_EXIT();
	return fbt;
}

#ifdef WLHOSTFBT
/* Add a FBT BSS item in a Slave's FBT Request List */
int
wbd_add_item_in_fbt_cmdlist(wbd_fbt_bss_entry_t *in_fbt_bss,
	wbd_cmd_fbt_config_t *fbt_config, wbd_fbt_bss_entry_t **out_fbt_bss,
	bool prepend)
{
	int ret = WBDE_OK;
	wbd_fbt_bss_entry_t *new_fbt_bss = NULL;
	WBD_ENTER();

	/* Validate Args */
	WBD_ASSERT_ARG(fbt_config, WBDE_INV_ARG);

	/* Create a FBT Request List item */
	new_fbt_bss = (wbd_fbt_bss_entry_t*)wbd_malloc(sizeof(*new_fbt_bss), &ret);
	WBD_ASSERT();

	/* Initialize FBT info for FBT_CONFIG_RESP */
	bzero(&(new_fbt_bss->fbt_info), sizeof(new_fbt_bss->fbt_info));

	/* Assign FBT info for FBT_CONFIG_RESP */
	new_fbt_bss->fbt_info.mdid = in_fbt_bss->fbt_info.mdid;
	new_fbt_bss->fbt_info.ft_cap_policy = in_fbt_bss->fbt_info.ft_cap_policy;
	new_fbt_bss->fbt_info.tie_reassoc_interval = in_fbt_bss->fbt_info.tie_reassoc_interval;

	/* BSSID of the BSS */
	eacopy(in_fbt_bss->bssid, new_fbt_bss->bssid);

	/* Per BSS Bridge MAC */
	eacopy(in_fbt_bss->bss_br_mac, new_fbt_bss->bss_br_mac);

	/* Blanket ID */
	new_fbt_bss->blanket_id = in_fbt_bss->blanket_id;

	/* DeviceID AL MAC */
	eacopy(in_fbt_bss->al_mac, new_fbt_bss->al_mac);

	/* R0KH_ID length */
	new_fbt_bss->len_r0kh_id = in_fbt_bss->len_r0kh_id;

	/* R0KH_ID */
	memcpy(new_fbt_bss->r0kh_id, in_fbt_bss->r0kh_id, sizeof(new_fbt_bss->r0kh_id));

	/* R0KH_KEY length */
	new_fbt_bss->len_r0kh_key = in_fbt_bss->len_r0kh_key;

	/* R0KH_KEY */
	memcpy(new_fbt_bss->r0kh_key, in_fbt_bss->r0kh_key, sizeof(new_fbt_bss->r0kh_key));

	/* Add this new FBT Request List item to FBT Request List */
	if (prepend) {
		wbd_ds_glist_prepend(&(fbt_config->entry_list), (dll_t *) new_fbt_bss);
	} else {
		wbd_ds_glist_append(&(fbt_config->entry_list), (dll_t *) new_fbt_bss);
	}

	if (out_fbt_bss) {
		*out_fbt_bss = new_fbt_bss;
	}
	WBD_INFO("New FBT_CONFIG_XXX item Added in FBTList : "
		"Blanket[BR%d] Device["MACDBG"] "
		"BRDG["MACDBG"] BSS["MACDBG"] "
		"R0KH_ID[%s] LEN_R0KH_ID[%d] "
		"R0KH_Key[%s] LEN_R0KH_Key[%d] "
		"MDID[%d] FT_CAP[%d] FT_REASSOC[%d]\n",
		new_fbt_bss->blanket_id,
		MAC2STRDBG(new_fbt_bss->al_mac),
		MAC2STRDBG(new_fbt_bss->bss_br_mac),
		MAC2STRDBG(new_fbt_bss->bssid),
		new_fbt_bss->r0kh_id, new_fbt_bss->len_r0kh_id,
		new_fbt_bss->r0kh_key, new_fbt_bss->len_r0kh_key,
		new_fbt_bss->fbt_info.mdid,
		new_fbt_bss->fbt_info.ft_cap_policy,
		new_fbt_bss->fbt_info.tie_reassoc_interval);
end:
	WBD_EXIT();
	return ret;
}

/* Find matching fbt_info for this bss */
wbd_fbt_bss_entry_t *
wbd_find_fbt_bss_item_for_bssid(unsigned char *bssid, wbd_cmd_fbt_config_t *fbt_config)
{
	dll_t *fbt_item_p = NULL;
	wbd_fbt_bss_entry_t *fbt_data = NULL;
	wbd_fbt_bss_entry_t *matching_fbt_bss = NULL;
	WBD_ENTER();

	/* Travese FBT Config Response List items */
	foreach_glist_item(fbt_item_p, fbt_config->entry_list) {

		fbt_data = (wbd_fbt_bss_entry_t *)fbt_item_p;

		/* Compare Self BSSID with FBT Data ITER_BSSID */
		if (memcmp(bssid, fbt_data->bssid, MAC_ADDR_LEN) == 0) {
			matching_fbt_bss = fbt_data;
			goto end;
		}
	}

end:
	WBD_EXIT();
	return matching_fbt_bss;
}
#endif /* WLHOSTFBT */

/* Get IEEE1905_MAP_FLAG_XXX flag value for a interface */
unsigned char
wbd_get_map_flags(char *prefix)
{
	return blanket_get_config_val_uint(prefix, NVRAM_MAP, 0);
}

/* Add a Metric Policy item in a Metric Policy List */
int
wbd_add_item_in_metric_policylist(wbd_metric_policy_ifr_entry_t *in_policy_ifr,
	wbd_cmd_vndr_metric_policy_config_t *policy_config,
	wbd_metric_policy_ifr_entry_t **out_policy_ifr)
{
	int ret = WBDE_OK;
	wbd_metric_policy_ifr_entry_t *new_policy_ifr = NULL;
	WBD_ENTER();

	/* Validate Args */
	WBD_ASSERT_ARG(policy_config, WBDE_INV_ARG);

	/* Create a metric_policy item */
	new_policy_ifr = (wbd_metric_policy_ifr_entry_t*)wbd_malloc(sizeof(*new_policy_ifr), &ret);
	WBD_ASSERT();

	/* MAC of Interface */
	eacopy(in_policy_ifr->ifr_mac, new_policy_ifr->ifr_mac);

	/* Copy Vendor Metric Policy for this Radio, in Vendor Metric Policy List */
	memcpy(&(new_policy_ifr->vndr_policy), &(in_policy_ifr->vndr_policy),
		sizeof(new_policy_ifr->vndr_policy));

	/* In the end, Add this new metric_policy item to metric_policylist */
	wbd_ds_glist_append(&(policy_config->entry_list), (dll_t *) new_policy_ifr);

	if (out_policy_ifr) {
		*out_policy_ifr = new_policy_ifr;
	}
	WBD_INFO("New METRIC_POLICY item Added in PolicyList : "
		"IFR_MAC["MACDBG"] Idle_rate_Threshold[%d] "
		"Tx_rate_Threshold[%d] Tx_failures_Threshold[%d] Flags[0x%X]\n",
		MAC2STRDBG(new_policy_ifr->ifr_mac),
		new_policy_ifr->vndr_policy.t_idle_rate, new_policy_ifr->vndr_policy.t_tx_rate,
		new_policy_ifr->vndr_policy.t_tx_failures, new_policy_ifr->vndr_policy.flags);
end:
	WBD_EXIT();
	return ret;
}

/* Find matching Metric Policy for this radio */
wbd_metric_policy_ifr_entry_t *
wbd_find_vndr_metric_policy_for_radio(unsigned char *in_ifr_mac,
	wbd_cmd_vndr_metric_policy_config_t *policy_config)
{
	dll_t *policy_item_p = NULL;
	wbd_metric_policy_ifr_entry_t *policy_data = NULL, *matching_policy_data = NULL;
	WBD_ENTER();

	/* Travese Vendor Metric Policy Config List items */
	foreach_glist_item(policy_item_p, policy_config->entry_list) {

		policy_data = (wbd_metric_policy_ifr_entry_t *)policy_item_p;

		/* Compare Radio MAC with Vendor Metric Policy item's Radio MAC */
		if (memcmp(in_ifr_mac, policy_data->ifr_mac, MAC_ADDR_LEN) == 0) {
			matching_policy_data = policy_data;
			goto end;
		}
	}

end:
	WBD_EXIT();
	return matching_policy_data;
}

/* Convert WBD error code to weak client response reason code */
wbd_wc_resp_reason_code_t wbd_error_to_wc_resp_reason_code(int error_code)
{
	switch (error_code) {
		case WBDE_OK:
			return WBD_WC_RESP_REASON_SUCCESS;
		case WBDE_IGNORE_STA:
			return WBD_WC_RESP_REASON_IGNORE_STA;
		case WBDE_DS_BOUNCING_STA:
			return WBD_WC_RESP_REASON_BOUNCINGSTA;
		default:
			return WBD_WC_RESP_REASON_UNSPECIFIED;
	}
}

/* Convert weak client response reason code to WBD error code */
int wbd_wc_resp_reason_code_to_error(wbd_wc_resp_reason_code_t error_code)
{
	switch (error_code) {
		case WBD_WC_RESP_REASON_SUCCESS:
			return WBDE_OK;
		case WBD_WC_RESP_REASON_IGNORE_STA:
			return WBDE_IGNORE_STA;
		case WBD_WC_RESP_REASON_BOUNCINGSTA:
			return WBDE_DS_BOUNCING_STA;
		default:
			return WBDE_FAIL_XX;
	}
}

/* Get IEEE1905 message level values from NVRAM */
static void
blanket_get_ieee1905_msglevel(ieee1905_msglevel_t *msglevel)
{
	int ret = WBDE_OK, ncount = 0, idx = 0;
	char *module_list, module[WBD_MAX_BUF_16], print_module[WBD_MAX_BUF_16], *next_module;
	bool add_print_module = FALSE;
	WBD_ENTER();

	bzero(msglevel, sizeof(*msglevel));

	msglevel->level = blanket_get_config_val_int(NULL, WBD_NVRAM_MULTIAP_MSGLEVEL, 1);

	/* Get modules list */
	module_list = blanket_nvram_safe_get(WBD_NVRAM_MULTIAP_MSG_MODULE);

	/* First count the modules in the list */
	foreach(module, module_list, next_module) {
		ncount++;
	}

	/* Increase count for i5TraceDirPrint module */
	sprintf(print_module, "%d", i5TraceDirLog);
	if (ncount <= 0 || !find_in_list(module_list, print_module)) {
		ncount++;
		add_print_module = TRUE;
	}

	/* Allocate memory for modules */
	msglevel->module = (int*)wbd_malloc(ncount * sizeof(int), &ret);
	WBD_ASSERT();

	/* Store the modules */
	foreach(module, module_list, next_module) {
		msglevel->module[idx++] = (int)strtoul(module, NULL, 0);
	}

	/* Add i5TraceDirPrint module by default */
	if (add_print_module)
		msglevel->module[idx] = (int)strtoul(print_module, NULL, 0);

	WBD_INFO("level[%d] module_list[%s] count[%d]%s\n", msglevel->level, module_list,
		ncount, add_print_module ? " includes default i5TraceDirLog" : "");
	msglevel->module_count = ncount;

end:
	WBD_EXIT();
}

/* Read the basic common VLAN configurations required for both controller and agent */
void
wbd_get_basic_common_vlan_config(ieee1905_config *config, uint16 *sec_vlan_id)
{
	/* Get NVRAM : Traffic Separation supported or not */
	if (blanket_get_config_val_int(NULL, NVRAM_MAP_TS_SUPPORTED,
		WBD_DEF_TS_SUPPORTED)) {
		config->flags |= I5_INIT_FLAG_TS_SUPPORTED;
	}

	/* Get primary VLAN ID */
	config->prim_vlan_id = (unsigned short)blanket_get_config_val_uint(NULL,
		NVRAM_MAP_TS_PRIM_VLAN_ID, WBD_DEF_PRIM_VLAN_ID);

	/* Get secondary VLAN ID */
	*sec_vlan_id = (uint16)blanket_get_config_val_uint(NULL, NVRAM_MAP_TS_SEC_VLAN_ID,
		WBD_DEF_SEC_VLAN_ID);

	/* Get default PCP */
	config->default_pcp = (unsigned char)blanket_get_config_val_uint(NULL,
		NVRAM_MAP_TS_DEF_PCP, 0);

	/* This may be required if the primary VLAN ID is enabled at run time on repeater */
	config->vlan_ether_type = (unsigned short)blanket_get_config_val_uint(NULL,
		NVRAM_MAP_VLAN_ETHER_TYPE, WBD_DEF_VLAN_ETHER_TYPE);

	WBD_INFO("Primary VLAN ID[%d] Secondary VLAN ID[%d] Default PCP[%d] Flags[%x]\n\n",
		config->prim_vlan_id, *sec_vlan_id, config->default_pcp, config->flags);
}

/* Initialize the IEEE1905 module */
int
ieee1905_module_init(wbd_info_t *info, unsigned int supServiceFlag, int isRegistrar,
	ieee1905_call_bks_t *cbs, ieee1905_config *config)
{
	int ret = WBDE_OK;
	ieee1905_msglevel_t msglevel;	/* Multi AP Message Level */

	blanket_get_ieee1905_msglevel(&msglevel);

	config->map_profile = info->map_profile;

	/* Get Basic capabilities */
	(void)blanket_get_basic_cap(&config->basic_caps);

	/* Syslogd Flag enabled or not */
	if (WBD_IS_LOG_IN_SYSLOG(info->flags)) {
		config->flags |= I5_INIT_FLAG_LOG_IN_SYSLOGD_INFO;
	} else {
		config->flags &= ~I5_INIT_FLAG_LOG_IN_SYSLOGD_INFO;
	}

	if (WBD_IS_DPP_ENABLED(info->flags)) {
		config->flags |= I5_INIT_FLAG_DPP_ENABLED;
	}

	config->cbs = cbs;

	ret = ieee1905_init(info->hdl, supServiceFlag, isRegistrar, &msglevel, config);
	if (msglevel.module) {
		free(msglevel.module);
	}

	return ret;
}

/* Start MultiAP Messaging. */
void
blanket_start_multiap_messaging()
{
	ieee1905_start();
}

/* Gets NVRAM settings for backhaul */
int
wbd_retrieve_backhaul_nvram_config(wbd_weak_sta_policy_t *metric_policy)
{
	int ret = WBDE_OK, num = 0;
	wbd_weak_sta_policy_t wbd_metric;
	char *nvval;
	WBD_ENTER();

	metric_policy->t_idle_rate = WBD_BH_METRICS_REPORTING_IDLE_RATE_THLD;
	metric_policy->t_rssi = WBD_BH_METRICS_REPORTING_RSSI_THLD;
	metric_policy->t_hysterisis = WBD_BH_METRICS_REPORTING_RSSI_HYSTERISIS_MARGIN;
	metric_policy->t_tx_rate = WBD_BH_METRICS_REPORTING_TX_RATE_THLD;
	metric_policy->t_tx_failures = WBD_BH_METRICS_REPORTING_TX_FAIL_THLD;
	metric_policy->flags = WBD_BH_METRICS_REPORTING_FLAGS;

	bzero(&wbd_metric, sizeof(wbd_metric));
	nvval = blanket_nvram_safe_get(WBD_NVRAM_WEAK_STA_CFG_BH);
	num = sscanf(nvval, "%d %d %d %d %d %x", &wbd_metric.t_idle_rate, &wbd_metric.t_rssi,
		&wbd_metric.t_hysterisis, &wbd_metric.t_tx_rate,
		&wbd_metric.t_tx_failures, &wbd_metric.flags);

	blanket_log_default_nvram("%s=%d %d %d %d %d %x\n", WBD_NVRAM_WEAK_STA_CFG_BH,
		wbd_metric.t_idle_rate, wbd_metric.t_rssi, wbd_metric.t_hysterisis,
		wbd_metric.t_tx_rate, wbd_metric.t_tx_failures, wbd_metric.flags);

	if (num == 6) {
		memcpy(metric_policy, &wbd_metric, sizeof(*metric_policy));
	}

	WBD_INFO("NVRAM[%s=%s] IDLE_RATE[%d] RSSI[%d] HYSTERISIS[%d] "
		"PHY_RATE[%d] TX_FAILURES[%d] FLAGS[0x%X]\n",
		WBD_NVRAM_WEAK_STA_CFG_BH, nvval,
		metric_policy->t_idle_rate, metric_policy->t_rssi,
		metric_policy->t_hysterisis, metric_policy->t_tx_rate,
		metric_policy->t_tx_failures, metric_policy->flags);

	WBD_EXIT();
	return ret;
}

/* Free memory allocated for NVRAM set vendor specific command */
void
wbd_free_nvram_sets(wbd_cmd_vndr_nvram_set_t *cmd_nvram_set)
{
	int ret = WBDE_OK, idx;
	WBD_ENTER();

	/* Validate Args */
	WBD_ASSERT_ARG(cmd_nvram_set, WBDE_INV_ARG);

	/* Free common NVRAMs */
	if (cmd_nvram_set->common_nvrams) {
		free(cmd_nvram_set->common_nvrams);
		cmd_nvram_set->common_nvrams = NULL;
	}
	cmd_nvram_set->n_common_nvrams = 0;

	/* Free Radio NVRAMs */
	if (cmd_nvram_set->radio_nvrams) {
		for (idx = 0; idx < cmd_nvram_set->n_radios; idx++) {
			if (cmd_nvram_set->radio_nvrams[idx].nvrams) {
				free(cmd_nvram_set->radio_nvrams[idx].nvrams);
				cmd_nvram_set->radio_nvrams[idx].nvrams = NULL;
			}
		}
		free(cmd_nvram_set->radio_nvrams);
		cmd_nvram_set->radio_nvrams = NULL;
	}
	cmd_nvram_set->n_radios = 0;

	/* Free BSS NVRAMs */
	if (cmd_nvram_set->bss_nvrams) {
		for (idx = 0; idx < cmd_nvram_set->n_bsss; idx++) {
			if (cmd_nvram_set->bss_nvrams[idx].nvrams) {
				free(cmd_nvram_set->bss_nvrams[idx].nvrams);
				cmd_nvram_set->bss_nvrams[idx].nvrams = NULL;
			}
		}
		free(cmd_nvram_set->bss_nvrams);
		cmd_nvram_set->bss_nvrams = NULL;
	}
	cmd_nvram_set->n_bsss = 0;

	/* Free SSID NVRAMs */
	if (cmd_nvram_set->ssid_nvrams) {
		for (idx = 0; idx < cmd_nvram_set->n_ssid; idx++) {
			if (cmd_nvram_set->ssid_nvrams[idx].nvrams) {
				free(cmd_nvram_set->ssid_nvrams[idx].nvrams);
				cmd_nvram_set->ssid_nvrams[idx].nvrams = NULL;
			}
		}
		free(cmd_nvram_set->ssid_nvrams);
		cmd_nvram_set->ssid_nvrams = NULL;
	}
	cmd_nvram_set->n_ssid = 0;

end:
	WBD_EXIT();
	return;
}

/* Check whether the current channel from chan info is good channel to consider or not
 */
bool
wbd_check_chan_good_candidate(int sub_channel, wbd_dfs_chan_info_t* chan_info)
{
	int j = 0;
	int channel = 0x00;

	WBD_ENTER();

	for (j = 0; j < chan_info->count; j++) {
		channel = chan_info->channel[j];

		if (sub_channel != channel) {
			continue;
		}
		return TRUE;
	}

	WBD_EXIT();
	return FALSE;
}

/* For Debug only, not required at check-in time */
/* pretty hex print a contiguous buffer */
void
prhex(const char *msg, const uchar *buf, uint nbytes)
{
	char line[128], *p;
	int len = sizeof(line);
	int nchar;
	uint i;

	if (msg && (msg[0] != '\0'))
		printf("%s:\n", msg);

	p = line;
	for (i = 0; i < nbytes; i++) {
		if (i % 16 == 0) {
			nchar = snprintf(p, len, "  %04x: ", i);	/* line prefix */
			p += nchar;
			len -= nchar;
		}
		if (len > 0) {
			nchar = snprintf(p, len, "%02x ", buf[i]);
			p += nchar;
			len -= nchar;
		}

		if (i % 16 == 15) {
			printf("%s\n", line);		/* flush line */
			p = line;
			len = sizeof(line);
		}
	}

	/* flush last partial line */
	if (p != line)
		printf("%s\n", line);
}

/* Find ie for given id and type */
bcm_tlv_t *
wbd_wl_find_ie(uint8 id, void *tlvs, int tlvs_len, const char *voui, uint8 *type, int type_len)
{
	bcm_tlv_t *ie;
	uint8 ie_len;

	ie = (bcm_tlv_t*)tlvs;

	/* make sure we are looking at a valid IE */
	if (ie == NULL || !bcm_valid_tlv(ie, tlvs_len)) {
		return NULL;
	}

	/* Walk through the IEs looking for an OUI match */
	do {
		ie_len = ie->len;
		if ((ie->id == id) && (ie_len >= (DOT11_OUI_LEN + type_len)) &&
			!bcmp(ie->data, voui, DOT11_OUI_LEN)) {
			/* compare optional type */
			if (type_len == 0 || !bcmp(&ie->data[DOT11_OUI_LEN], type, type_len)) {
				return (ie);		/* a match */
			}
		}
	} while ((ie = bcm_next_tlv(ie, &tlvs_len)) != NULL);

	return NULL;
}

/* Add a Metric Policy item in a Metric Policy List */
int
wbd_add_item_in_strong_sta_policylist(wbd_strong_sta_policy_ifr_entry_t *in_policy_ifr,
	wbd_cmd_vndr_strong_sta_policy_config_t *policy_config,
	wbd_strong_sta_policy_ifr_entry_t **out_policy_ifr)
{
	int ret = WBDE_OK;
	wbd_strong_sta_policy_ifr_entry_t *new_policy_ifr = NULL;
	WBD_ENTER();

	/* Validate Args */
	WBD_ASSERT_ARG(policy_config, WBDE_INV_ARG);

	/* Create a metric_policy item */
	new_policy_ifr = (wbd_strong_sta_policy_ifr_entry_t*)wbd_malloc(sizeof(*new_policy_ifr),
			&ret);
	WBD_ASSERT();

	/* MAC of Interface */
	eacopy(in_policy_ifr->ifr_mac, new_policy_ifr->ifr_mac);

	/* Copy Vendor Metric Policy for this Radio, in Vendor Metric Policy List */
	memcpy(&(new_policy_ifr->vndr_policy), &(in_policy_ifr->vndr_policy),
		sizeof(new_policy_ifr->vndr_policy));

	/* In the end, Add this new metric_policy item to metric_policylist */
	wbd_ds_glist_append(&(policy_config->entry_list), (dll_t *) new_policy_ifr);

	if (out_policy_ifr) {
		*out_policy_ifr = new_policy_ifr;
	}
	WBD_INFO("New STRONG_STA_POLICY item Added in PolicyList : "
		"IFR_MAC["MACDBG"] Idle_rate[%d] RSSI[%d] Hysterisis[%d] Flags[0x%x] \n",
		MAC2STRDBG(new_policy_ifr->ifr_mac),
		new_policy_ifr->vndr_policy.t_idle_rate, new_policy_ifr->vndr_policy.t_rssi,
		new_policy_ifr->vndr_policy.t_hysterisis, new_policy_ifr->vndr_policy.flags);
end:
	WBD_EXIT();
	return ret;
}

/* Find matching Strong Sta Policy for this radio */
wbd_strong_sta_policy_ifr_entry_t *
wbd_find_vndr_strong_sta_policy_for_radio(unsigned char *in_ifr_mac,
	wbd_cmd_vndr_strong_sta_policy_config_t *policy_config)
{
	dll_t *policy_item_p = NULL;
	wbd_strong_sta_policy_ifr_entry_t *policy_data = NULL, *matching_policy_data = NULL;
	WBD_ENTER();

	/* Travese Vendor Metric Policy Config List items */
	foreach_glist_item(policy_item_p, policy_config->entry_list) {

		policy_data = (wbd_strong_sta_policy_ifr_entry_t *)policy_item_p;

		/* Compare Radio MAC with Vendor Strong Sta Policy item's Radio MAC */
		if (memcmp(in_ifr_mac, policy_data->ifr_mac, MAC_ADDR_LEN) == 0) {
			matching_policy_data = policy_data;
			goto end;
		}
	}

end:
	WBD_EXIT();
	return matching_policy_data;
}

/* API to Convert Chanspec List to String of Hex Chanspecs separated by space */
int
wbd_convert_chspeclist_to_string(char *s_chlist, unsigned int s_chlist_size,
	ieee1905_glist_t *p_chlist)
{
	i5_chspec_item_t *new_item = NULL;
	char s_chspec[10] = {0};

	/* NULL list means, No channels are set. Return without modifying the vector */
	if (!s_chlist || !s_chlist_size || !p_chlist || !p_chlist->count) {
		return 0;
	}

	/* Non-NULL list means, Create Channel List String: <chan>,<chan>,...<chan> */
	/* Clear it first */
	foreach_iglist_item(new_item, i5_chspec_item_t, (*p_chlist)) {
		if (!new_item->chspec) {
			continue;
		}
		if (s_chlist_size < 7) {
			WBD_ERROR("Chanspec list buffer size not enough\n");
			break;
		}
		snprintf(s_chspec, sizeof(s_chspec), "0x%04x ", new_item->chspec);
		strcat(s_chlist, s_chspec);
		s_chlist_size -= 7;
	}

	return strlen(s_chlist);
}

/* Convert akm to hostapd dpp configuration type */
void
akms_to_dpp_conf(char *akms, char *dpp_conf)
{
	bzero(dpp_conf, WBD_MAX_BUF_128);
	if (strstr(akms, "psk2"))
		strcat(dpp_conf, "-psk");
	if (strstr(akms, "sae"))
		strcat(dpp_conf, "-sae");
	if (strstr(akms, "dpp"))
		strcat(dpp_conf, "-dpp");
}

/* Receive all the data from Hostapd. caller should free the memory allocated to read_buf */
static uint32
wbd_dpp_recv_tcp_data(int sockfd, uint8 **read_buf)
{
	int ret = WBDE_OK;
	uint32 nbytes, totalread = 0, data_size = 0;
	uint8 *tmp = NULL;
	WBD_ENTER();

	WBD_INFO("Read DPP TCP message from Hostapd on socket %d\n", sockfd);

	nbytes = wbd_sock_recvdata(sockfd, (void*)&data_size, sizeof(data_size));
	if (nbytes < sizeof(data_size)) {
		WBD_WARNING("Doesn't contain enough DPP TCP message. Only %u bytes available on "
			"socket %d\n", nbytes, sockfd);
		return 0;
	}

	data_size = htonl(data_size);
	WBD_INFO("%u is the size of DPP TCP message to be read from Hostapd on socket %d\n",
		data_size, sockfd);
	tmp = (uint8*)wbd_malloc(data_size, &ret);
	WBD_ASSERT_MSG("%s of %u bytes to read DPP TCP message from Hostapd on socket %d\n",
		wbderrorstr(ret), data_size, sockfd);

	totalread = wbd_sock_recvdata(sockfd, tmp, data_size);
	*read_buf = tmp;
	WBD_INFO("DPP TCP message of %u bytes read from Hostapd on socket %d\n", totalread, sockfd);
	if (WBD_MSGLEVL_DEBUG_ENAB) {
		prhex("Received DPP TCP message", tmp, totalread);
	}

end:
	WBD_EXIT();
	return totalread;
}

/* Send Proxied Encap DPP Message to the device */
static int
wbd_send_proxied_encap_dpp_frame(i5_dm_device_type *pDevice,
	wbd_dpp_chirp_item_t *dpp_chirp_item, uint8 frame_type, uint32 data_len, uint8 *data,
	i5_dpp_chirp_value_t *dpp_chirp)
{
	i5_1905_encap_dpp_t dpp_1905_encap;

	bzero(&dpp_1905_encap, sizeof(dpp_1905_encap));

	dpp_1905_encap.flags |= I5_1905_ENCAP_DPP_FLAGS_ENROLLE_MAC_PRESENT;
	if (frame_type == I5_DPP_PUB_AF_GAS_FRAME) {
		dpp_1905_encap.flags |= I5_1905_ENCAP_DPP_FLAGS_DPP_FRAME_INDICATOR_GAS;
	}
	eacopy(&dpp_chirp_item->enrollee_mac, dpp_1905_encap.enrollee_mac);
	dpp_1905_encap.frame_type = frame_type;
	dpp_1905_encap.frame_length = (uint16)data_len;
	dpp_1905_encap.frame = data;
	i5MessageProxiedEncapDPPSend(pDevice->psock, pDevice->DeviceId,
		&dpp_1905_encap, dpp_chirp);

	return WBDE_OK;
}

/* Send Direct Encap DPP Message to the device */
static int
wbd_send_direct_encap_dpp_frame(i5_dm_device_type *pDevice,
	uint8 frame_type, uint32 data_len, uint8 *data)
{
	i5_direct_encap_dpp_t dpp_direct_encap;

	bzero(&dpp_direct_encap, sizeof(dpp_direct_encap));

	dpp_direct_encap.frame_type = frame_type;
	dpp_direct_encap.frame_length = (uint16)data_len;
	dpp_direct_encap.frame = data;
	i5MessageDirectEncapDPPSend(pDevice->psock, pDevice->DeviceId,
		&dpp_direct_encap);

	return WBDE_OK;
}

/* Send Proxied Encap DPP Message to the Controller */
static int
wbd_send_proxied_encap_dpp_frame_to_controller(wbd_dpp_chirp_item_t *dpp_chirp_item,
	uint8 frame_type, uint32 data_len, uint8 *data, i5_dpp_chirp_value_t  *dpp_chirp)
{
	i5_dm_device_type *pDevice;

	pDevice = i5DmFindController();
	if (pDevice == NULL) {
		return -1;
	}

	return wbd_send_proxied_encap_dpp_frame(pDevice, dpp_chirp_item, frame_type,
		data_len, data, dpp_chirp);
}

/* Send Direct Encap DPP Message to the Controller */
static int
wbd_send_direct_encap_dpp_frame_to_controller(wbd_dpp_chirp_item_t *dpp_chirp_item,
	uint8 frame_type, uint32 data_len, uint8 *data)
{
	i5_dm_device_type *pDevice;

	pDevice = i5DmFindController();
	if (pDevice == NULL) {
		return -1;
	}

	return wbd_send_direct_encap_dpp_frame(pDevice, frame_type, data_len, data);
}

/* Send Proxied/Direct Encap DPP Message to the Controller */
static int
wbd_send_encap_dpp_frame_to_controller(wbd_dpp_chirp_item_t *dpp_chirp_item,
	uint8 frame_type, uint32 data_len, uint8 *data, i5_dpp_chirp_value_t *dpp_chirp)
{
	if (dpp_chirp_item->flags &
		WBD_DPP_CHIRP_FLAGS_USE_DIRECT_ENCAP) {

		return wbd_send_direct_encap_dpp_frame_to_controller(dpp_chirp_item,
			frame_type, data_len, data);
	}
	return wbd_send_proxied_encap_dpp_frame_to_controller(dpp_chirp_item,
		frame_type, data_len, data, dpp_chirp);
}

/* Send Proxied Encap DPP Message to the Proxy Agent */
static int
wbd_send_proxied_encap_dpp_frame_to_proxy_agent(wbd_dpp_chirp_item_t *dpp_chirp_item,
	uint8 frame_type, uint32 data_len, uint8 *data, i5_dpp_chirp_value_t *dpp_chirp)
{
	i5_dm_device_type *pDevice;

	pDevice = i5DmDeviceFind((unsigned char*)&dpp_chirp_item->proxy_agt_al_mac);
	if (pDevice == NULL) {
		return -1;
	}

	return wbd_send_proxied_encap_dpp_frame(pDevice, dpp_chirp_item, frame_type,
		data_len, data, dpp_chirp);
}

/* Send Direct Encap DPP Message to the Enrollee Agent */
static int
wbd_send_direct_encap_dpp_frame_to_enrollee_agent(wbd_dpp_chirp_item_t *dpp_chirp_item,
	uint8 frame_type, uint32 data_len, uint8 *data)
{
	i5_dm_device_type *pDevice;

	pDevice = i5DmDeviceFind((unsigned char*)&dpp_chirp_item->enrollee_mac);
	if (pDevice == NULL) {
		return -1;
	}

	return wbd_send_direct_encap_dpp_frame(pDevice, frame_type, data_len, data);
}

/* Send Proxied/Direct Encap DPP Message to the Proxy/Enrollee Agent */
static int
wbd_send_encap_dpp_frame_to_agent(wbd_dpp_chirp_item_t *dpp_chirp_item,
	uint8 frame_type, uint32 data_len, uint8 *data, i5_dpp_chirp_value_t *dpp_chirp)
{
	if (dpp_chirp_item->flags &
		WBD_DPP_CHIRP_FLAGS_USE_DIRECT_ENCAP) {

		return wbd_send_direct_encap_dpp_frame_to_enrollee_agent(dpp_chirp_item,
			frame_type, data_len, data);
	}

	return wbd_send_proxied_encap_dpp_frame_to_proxy_agent(dpp_chirp_item,
		frame_type, data_len, data, dpp_chirp);
}

/* Process DPP Presence or reconfig Announcement recieved from the HOSTAPD */
static int
wbd_process_dpp_announcement_frames(int sockfd, void *arg, uint8 *data, uint32 data_len,
	uint8 frame_type)
{
	int ret = WBDE_OK;
	i5_dm_device_type *pDevice;
	wbd_info_t *info = (wbd_info_t*)arg;
	i5_dpp_chirp_value_t dpp_chirp;
	wbd_dpp_chirp_item_t *dpp_chirp_item = NULL;
	uint8 *hash = NULL;
	uint16 hash_len = 0, attr_id;
	char str_frame_type[WBD_MAX_BUF_16];
	WBD_ENTER();

	pDevice = i5DmFindController();
	if (pDevice == NULL) {
		ret = -1;
		goto end;
	}

	if (frame_type == I5_DPP_PUB_AF_PRESENCE_ANNOUNCEMENT) {
		attr_id = I5_DPP_ATTR_R_BOOTSTRAP_KEY_HASH;
		snprintf(str_frame_type, sizeof(str_frame_type), "Presence");
	} else if (frame_type == I5_DPP_PUB_AF_RECONFIG_ANNOUNCEMENT) {
		attr_id = I5_DPP_ATTR_CSIGNKEY_HASH;
		snprintf(str_frame_type, sizeof(str_frame_type), "Reconfig");
	} else {
		WBD_ERROR("Unknown DPP announcement frame %u\n", frame_type);
		goto end;
	}

	hash = (uint8*)wbd_get_dpp_frame_attr((data + WBD_DPP_PUB_AF_HDR_LEN),
		(data_len - WBD_DPP_PUB_AF_HDR_LEN), attr_id, &hash_len);
	if (!hash) {
		WBD_ERROR("Hash not found\n");
		goto end;
	}

	if (hash_len != WBD_SHA256_MAC_LEN) {
		WBD_ERROR("Length of the hash %u is not matching expected length %u\n",
			hash_len, WBD_SHA256_MAC_LEN);
		goto end;
	}

	/* Find chirp item based on the hash */
	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, INVALID_SOCKET, NULL, hash,
		(uint8)hash_len);
	if (dpp_chirp_item == NULL) {
		WBD_INFO("Didn't find DPP chirp item based on hash\n");
		if (WBD_MSGLEVL_DEBUG_ENAB) {
			prhex("Announcement Hash", hash, hash_len);
		}
		ret = -1;
		goto end;
	}

	WBD_INFO("Found DPP chirp item for enrollee "MACF" to parse %s Announcement which "
		"is received on socket %d\n",
		ETHER_TO_MACF(dpp_chirp_item->enrollee_mac), str_frame_type, sockfd);

	if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
		WBD_DEBUG("Store new socket %d for enrollee "MACF"\n",
			sockfd, ETHER_TO_MACF(dpp_chirp_item->enrollee_mac));
		dpp_chirp_item->sockfd = sockfd;
	}

	/* If a Proxy Agent receives a Presence Announcement frame (chirp) with boostrapping key
	 * hash from the Enrollee Multi-AP Agent that matches the Hash Value field of the DPP Chirp
	 * Value TLV received from the Multi-AP Controller, the Proxy Agent shall send the
	 * DPP Authentication Request frame to the Enrollee
	 */
	if (dpp_chirp_item->auth_req && dpp_chirp_item->auth_req_len) {
		WBD_INFO("Authentication Request for enrollee "MACF" Already present in "
			"the proxy agent. So, send it to enrollee on socket %d\n",
			ETHER_TO_MACF(dpp_chirp_item->enrollee_mac), sockfd);
		ret = wbd_sock_send_dpp_tcp_message(sockfd, dpp_chirp_item->auth_req,
			dpp_chirp_item->auth_req_len);
		dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_SENT_AUTH;
	} else if (frame_type == I5_DPP_PUB_AF_PRESENCE_ANNOUNCEMENT) {
		/* send a Chirp Notification message to the Controller with a DPP Chirp Value TLV */
		WBD_INFO("Send chirp notification message for enrollee "MACF" to "
			"Controller "MACF"\n", ETHER_TO_MACF(dpp_chirp_item->enrollee_mac),
			ETHERP_TO_MACF(pDevice->DeviceId));

		/* Prepare Chirp Notification Message Data */
		bzero(&dpp_chirp, sizeof(i5_dpp_chirp_value_t));

		/* Enrollee MAC Address present bit to one */
		dpp_chirp.flags |= I5_DPP_CHIRP_FLAGS_ENROLLE_MAC_PRESENT;
		eacopy(&dpp_chirp_item->enrollee_mac, (struct ether_addr*)dpp_chirp.enrollee_mac);

		/* Hash Validity Bit field to one */
		dpp_chirp.flags |= I5_DPP_CHIRP_FLAGS_HASH_VALIDITY_ESTABLISH;
		dpp_chirp.hash_len = (uint8)hash_len;
		dpp_chirp.hash = hash;
		i5MessageChirpNotificationSend(pDevice->psock, pDevice->DeviceId, &dpp_chirp);
	} else {
		ret = wbd_send_encap_dpp_frame_to_controller(dpp_chirp_item, frame_type,
			data_len, data, NULL);
	}

	/* If the socket where we got presenece announcement is different from the one we received
	 * previous presence announcement, then close the old socket and update the chirp item with
	 * the new socket
	 */
	if (dpp_chirp_item->sockfd != sockfd) {
		WBD_INFO("Got %s announcement on different socket. So, close old sockfd %d "
			"and add New socket %d to schedule\n", str_frame_type,
			dpp_chirp_item->sockfd, sockfd);
		wbd_ds_remove_scheduled_socket(dpp_chirp_item);
		dpp_chirp_item->sockfd = sockfd;
	}

end:
	WBD_EXIT();
	return ret;
}

/* Get the DPP initiator bootstrapping keyhash from Authentication request frame */
static int
wbd_get_dpp_initiator_bootstrapping_keykhash(const uint8 *frame, const uint16 frame_length,
	i5_dpp_chirp_value_t *dpp_chirp, int *error)
{
	int ret = -1;
	uint8 *buf, *pubkey_hash;
	uint16 len, pubkey_hash_len;
	WBD_ENTER();

	buf = (uint8*)frame;
	len = frame_length;

	/* Move the pointer to where the DPP attribute starts */
	buf += WBD_DPP_PUB_AF_HDR_LEN;
	len -= WBD_DPP_PUB_AF_HDR_LEN;

	/* Get the DPP initiator bootstrapping key hash from frame */
	pubkey_hash = (uint8*)wbd_get_dpp_frame_attr(buf, len, I5_DPP_ATTR_I_BOOTSTRAP_KEY_HASH,
		&pubkey_hash_len);
	if (!pubkey_hash) {
		WBD_ERROR("DPP: Aunthentication Request did not include initiator"
			"bootstrapping key hash\n");
		goto end;
	}
	if (pubkey_hash_len != WBD_SHA256_MAC_LEN) {
		WBD_ERROR("Length of the hash %u is not matching expected length %u\n",
			pubkey_hash_len, WBD_SHA256_MAC_LEN);
		goto end;
	}

	dpp_chirp->hash_len = pubkey_hash_len;
	dpp_chirp->hash = pubkey_hash;

	ret = WBDE_OK;
end:
	if (error) {
		*error = ret;
	}
	WBD_EXIT();
	return ret;
}

/* Process DPP Authentication Request Frame recieved from Enrollee */
static int
wbd_process_enrollee_initiated_auth_req(int sockfd, void *arg, uint8 *data, uint32 data_len,
	uint8 frame_type)
{
	int ret = WBDE_OK;
	i5_dm_device_type *pDevice;
	wbd_info_t *info = (wbd_info_t*)arg;
	wbd_dpp_chirp_item_t *dpp_chirp_item = NULL;
	i5_dpp_chirp_value_t dpp_chirp;
	WBD_ENTER();

	pDevice = i5DmFindController();
	if (pDevice == NULL) {
		ret = -1;
		goto end;
	}

	bzero(&dpp_chirp, sizeof(dpp_chirp));
	/*
	 * Coverity reports that in wbd_get_dpp_initiator_bootstrapping_keyhash() function,
	 * the variable pubkey_hash_len is tainted and it in turn taints dpp_chirp->hash_len.
	 * But pubkey_hash_len is already sanitized by comparing against
	 * fixed value WBD_SHA256_MAC_LEN in function wbd_get_dpp_initiator_bootstrapping_keykhash()
	 * So this appears to be a false positive ane hence annotating for coverity.
	 */
	 /* coverity[tainted_data] */
	wbd_get_dpp_initiator_bootstrapping_keykhash(data, data_len, &dpp_chirp, &ret);
	WBD_ASSERT();

	/* Find chirp item based on the hash */
	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, INVALID_SOCKET, NULL, dpp_chirp.hash,
		dpp_chirp.hash_len);
	if (!dpp_chirp_item) {
		WBD_INFO("Didn't find DPP chirp item based on hash\n");
		if (WBD_MSGLEVL_DEBUG_ENAB) {
			prhex("Announcement Hash", dpp_chirp.hash, dpp_chirp.hash_len);
		}
		ret = -1;
		goto end;
	}
	WBD_INFO("Found DPP chirp item for enrollee "MACF" upon receiving "
		"Authentication Request on socket %d\n",
		ETHER_TO_MACF(dpp_chirp_item->enrollee_mac), sockfd);

	if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
		WBD_DEBUG("Store new socket %d for enrollee "MACF"\n",
			sockfd, ETHER_TO_MACF(dpp_chirp_item->enrollee_mac));
		dpp_chirp_item->sockfd = sockfd;
	}

	eacopy(&dpp_chirp_item->enrollee_mac,
		(struct ether_addr*)dpp_chirp.enrollee_mac);
	/* Enrollee MAC Address present bit to one */
	dpp_chirp.flags |= I5_DPP_CHIRP_FLAGS_ENROLLE_MAC_PRESENT;
	/* Hash Validity Bit field to one */
	dpp_chirp.flags |= I5_DPP_CHIRP_FLAGS_HASH_VALIDITY_ESTABLISH;

	dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_RECV_AUTH;
	dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_DPP_CAP_STA;

	ret = wbd_send_encap_dpp_frame_to_controller(dpp_chirp_item,
		frame_type, data_len, data, &dpp_chirp);
	dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_SENT_AUTH;

	/* If the socket where we got Authentication Request is different from the one we received
	 * previous Authentication Request, then close the old socket and update the chirp item
	 * with the new socket
	 */
	if (dpp_chirp_item->sockfd != sockfd) {
		WBD_INFO("Got %d Authenticatin Request on different socket. So, close old"
			"sockfd %d and add New socket %d to schedule\n", frame_type,
			dpp_chirp_item->sockfd, sockfd);
		wbd_ds_remove_scheduled_socket(dpp_chirp_item);
		dpp_chirp_item->sockfd = sockfd;
	}
end:
	WBD_EXIT();
	return ret;
}

/* Process DPP Public Action Frame Received from HOSTAPD/SUPPLICANT */
static int
wbd_process_dpp_public_action_frame(int sockfd, void *arg, uint8 *data, uint32 data_len,
	uint8 hapd_type)
{
	int ret = -1;
	wbd_dpp_pub_act_frame_t *pub_ptr;
	wbd_dpp_chirp_item_t *dpp_chirp_item = NULL;
	bool use_direct_encap = FALSE;
	char agent_type[WBD_MAX_BUF_16], encap_type[WBD_MAX_BUF_16];
	WBD_ENTER();

	WBD_ASSERT_ARG(arg, WBDE_INV_ARG);
	WBD_ASSERT_ARG(data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(data_len, WBDE_INV_ARG);

	/* Decode DPP Action Frame Header */
	pub_ptr = (wbd_dpp_pub_act_frame_t *)data;
	WBD_INFO("Type of DPP TCP message %d(0x%02x)\n",
		pub_ptr->dpp_frame_type, pub_ptr->dpp_frame_type);

	/* if frame_type is authentication request and Hostapd is Interface specific
	 * Don't assign dpp_chirp_item because arg is wbd_info_t type.
	 */
	if (!((pub_ptr->dpp_frame_type == I5_DPP_PUB_AF_AUTHENTICATION_REQ) &&
		(hapd_type == WBD_HAPD_IFACE))) {
		dpp_chirp_item = (wbd_dpp_chirp_item_t*)arg;
		use_direct_encap = (dpp_chirp_item->flags &
			WBD_DPP_CHIRP_FLAGS_USE_DIRECT_ENCAP);
	}

	snprintf(agent_type, sizeof(agent_type), "%s",
		(use_direct_encap ? "ENROLLEE" : "PROXY"));
	snprintf(encap_type, sizeof(agent_type), "%s",
		(use_direct_encap ? "DIRECT" : "PROXIED"));

	switch (pub_ptr->dpp_frame_type) {

		case I5_DPP_PUB_AF_PRESENCE_ANNOUNCEMENT:
		{
			WBD_INFO("DPP PRESENCE ANNOUNCEMENT "
				"(ACT VENDOR SPEC) Received from HOSTAPD.\n");
			ret = wbd_process_dpp_announcement_frames(sockfd,
				arg, data, data_len, pub_ptr->dpp_frame_type);
			break;
		}

		case I5_DPP_PUB_AF_AUTHENTICATION_REQ:
		{
			i5_dpp_chirp_value_t dpp_chirp;

			if (hapd_type == WBD_HAPD_IFACE) {
				ret = wbd_process_enrollee_initiated_auth_req(sockfd, arg,
					data, data_len, pub_ptr->dpp_frame_type);

				WBD_INFO("DPP AUTHENTICATION REQUEST (ACT VENDOR SPEC)"
					"Received from Proxy. Sent to Controller Via %s"
					"Encap Message : %s\n", encap_type, wbderrorstr(ret));
				break;
			}

			/* Check if this is a DPP capable STA. If so, the authentication request
			 * has already been processed via WBD_HAPD_IFACE path and sent to
			 * Controller. This can happen when a device has multiple fronthaul BSSs and
			 * both BSSs receive the same DPP authentication request from the same DPP
			 * capable STA. We should not reprocess it to avoid agent-to-agent
			 * communication error.
			 */
			if (dpp_chirp_item->flags & WBD_DPP_CHIRP_FLAGS_DPP_CAP_STA) {
				WBD_INFO("DPP AUTHENTICATION REQUEST from DPP capable STA "MACF
					" already processed and sent to Controller. "
					"Ignoring duplicate request from another BSS\n",
					ETHER_TO_MACF(dpp_chirp_item->enrollee_mac));
				ret = WBDE_OK;
				break;
			}

			dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_RECV_AUTH;
			bzero(&dpp_chirp, sizeof(i5_dpp_chirp_value_t));

			/* Enrollee MAC Address present bit to one */
			dpp_chirp.flags |= I5_DPP_CHIRP_FLAGS_ENROLLE_MAC_PRESENT;
			/* Hash Validity Bit field to one */
			dpp_chirp.flags |= I5_DPP_CHIRP_FLAGS_HASH_VALIDITY_ESTABLISH;
			dpp_chirp.hash_len = dpp_chirp_item->hash_len;
			dpp_chirp.hash = dpp_chirp_item->hash;
			eacopy(&dpp_chirp_item->enrollee_mac,
				(struct ether_addr*)dpp_chirp.enrollee_mac);

			ret = wbd_send_encap_dpp_frame_to_agent(dpp_chirp_item,
				pub_ptr->dpp_frame_type, data_len, data, &dpp_chirp);

			WBD_INFO("DPP AUTHENTICATION REQUEST(ACT VENDOR SPEC) Received"
				"from HOSTAPD. Sent to Agent Via %s Encap Message: %s\n",
				encap_type, wbderrorstr(ret));
			dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_SENT_AUTH;
			break;
		}

		case I5_DPP_PUB_AF_AUTHENTICATION_RESP:
		{
			if (dpp_chirp_item->flags & WBD_DPP_CHIRP_FLAGS_DPP_CAP_STA) {
				ret = wbd_send_encap_dpp_frame_to_agent(dpp_chirp_item,
					pub_ptr->dpp_frame_type, data_len, data, NULL);

				WBD_INFO("DPP AUTHENTICATION RESPONSE "
					"(ACT VENDOR SPEC) Received from Controller. "
					"Sent to Proxy Via %s Encap Message : %s\n",
					encap_type, wbderrorstr(ret));
			} else  {
				ret = wbd_send_encap_dpp_frame_to_controller(dpp_chirp_item,
					pub_ptr->dpp_frame_type, data_len, data, NULL);

				WBD_INFO("DPP AUTHENTICATION RESPONSE "
					"(ACT VENDOR SPEC) Received from SUPPLICANT. "
					"Sent to Controller Via %s Encap Message : %s\n",
					encap_type, wbderrorstr(ret));
			}

			/* Whenever Enrollee receives Authentication Request frame from the
			 * Configurator via Proxy Agent, Enrollee sends 802.11 ACK Frame.
			 * If the Proxy Agent receives the Enrollee's 802.11 ACK frame for the
			 * DPP Authentication Request frame, the Proxy Agent may discard the
			 * DPP Authentication Request frame. As Proxy Agent don't listen to
			 * 802.11 ACK, Proxy Agent will remove auth when Proxy Agent
			 * gets auth response from Enrollee.
			 */
			 if (dpp_chirp_item->auth_req) {
				free(dpp_chirp_item->auth_req);
				dpp_chirp_item->auth_req = NULL;
				dpp_chirp_item->auth_req_len = 0;
			}
			dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_RECV_AUTH_RESP;
			break;
		}

		case I5_DPP_PUB_AF_AUTHENTICATION_CONFIRM:
		{
			if (dpp_chirp_item->flags & WBD_DPP_CHIRP_FLAGS_DPP_CAP_STA) {
				ret = wbd_send_encap_dpp_frame_to_controller(dpp_chirp_item,
					pub_ptr->dpp_frame_type, data_len, data, NULL);

				WBD_INFO("DPP AUTHENTICATION CONFIRM "
					"(ACT VENDOR SPEC) Received from Proxy. "
					"Sent to Controller Via %s Encap Message : %s\n",
					encap_type, wbderrorstr(ret));
			} else  {
				ret = wbd_send_encap_dpp_frame_to_agent(dpp_chirp_item,
					pub_ptr->dpp_frame_type, data_len, data, NULL);

				WBD_INFO("DPP AUTHENTICATION CONFIRM "
					"(ACT VENDOR SPEC) Received from HOSTAPD. "
					"Sent to Agent Via %s Encap Message : %s\n",
					encap_type, wbderrorstr(ret));
			}

			dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_RECV_AUTH_CONF;
			break;
		}

		case I5_DPP_PUB_AF_CONNECTION_STATUS_RESULT:
		{
			ret = wbd_send_encap_dpp_frame_to_controller(dpp_chirp_item,
				pub_ptr->dpp_frame_type, data_len, data, NULL);

			WBD_INFO("DPP CONNECTION STATUS RESULT "
				"(ACT VENDOR SPEC) Received from SUPPLICANT. "
				"Sent to Controller Via %s Encap Message : %s\n",
				encap_type, wbderrorstr(ret));
			break;
		}

		case I5_DPP_PUB_AF_CONFIGURATION_RESULT:
		{
			ret = wbd_send_encap_dpp_frame_to_controller(dpp_chirp_item,
				pub_ptr->dpp_frame_type, data_len, data, NULL);

			WBD_INFO("DPP CONFIGURATION RESULT "
				"(ACT VENDOR SPEC) Received from SUPPLICANT. "
				"Sent to Controller Via %s Encap Message : %s\n",
				encap_type, wbderrorstr(ret));
			break;
		}

		case I5_DPP_PUB_AF_RECONFIG_ANNOUNCEMENT:
		{
			WBD_INFO("DPP RECONFIG ANNOUNCEMENT "
				"(ACT VENDOR SPEC) Received from HOSTAPD.\n");
			ret = wbd_process_dpp_announcement_frames(sockfd,
				arg, data, data_len, pub_ptr->dpp_frame_type);
			break;
		}

		case I5_DPP_PUB_AF_RECONFIG_AUTH_REQ:
		{
			dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_RECV_AUTH;
			ret = wbd_send_encap_dpp_frame_to_agent(dpp_chirp_item,
				pub_ptr->dpp_frame_type, data_len, data, NULL);

			WBD_INFO("DPP RECONFIGURATION AUTHENTICATION REQUEST "
				"(ACT VENDOR SPEC) Received from HOSTAPD. "
				"Sent to %s Agent Via %s Encap Message : %s\n",
				agent_type, encap_type, wbderrorstr(ret));
			dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_SENT_AUTH;
			break;
		}

		case I5_DPP_PUB_AF_RECONFIG_AUTH_RESP:
		{
			ret = wbd_send_encap_dpp_frame_to_controller(dpp_chirp_item,
				pub_ptr->dpp_frame_type, data_len, data, NULL);

			WBD_INFO("DPP RECONFIGURATION AUTHENTICATION RESPONSE "
				"(ACT VENDOR SPEC) Received from SUPPLICANT. "
				"Sent to Controller Via %s Encap Message : %s\n",
				encap_type, wbderrorstr(ret));
			/* Whenever Enrollee receives Reconfig Authentication Request frame from the
			 * Configurator via Proxy Agent, Enrollee sends 802.11 ACK Frame.
			 * If the Proxy Agent receives the Enrollee's 802.11 ACK frame for the
			 * DPP Reconfig Authentication Request frame, the Proxy Agent may discard
			 * the DPP Reconfig Authentication Request frame. As Proxy Agent don't
			 * listen to 802.11 ACK, Proxy Agent will remove auth when Proxy Agent
			 * gets auth response from Enrollee.
			 */
			 if (dpp_chirp_item->auth_req) {
				free(dpp_chirp_item->auth_req);
				dpp_chirp_item->auth_req = NULL;
				dpp_chirp_item->auth_req_len = 0;
			}
			dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_RECV_AUTH_RESP;
			break;
		}

		case I5_DPP_PUB_AF_RECONFIG_AUTH_CONFIRM:
		{
			ret = wbd_send_encap_dpp_frame_to_agent(dpp_chirp_item,
				pub_ptr->dpp_frame_type, data_len, data, NULL);

			WBD_INFO("DPP RECONFIGURATION AUTHENTICATION CONFIRM "
				"(ACT VENDOR SPEC) Received from HOSTAPD. "
				"Sent to %s Agent Via %s Encap Message : %s\n",
				agent_type, encap_type, wbderrorstr(ret));
			dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_RECV_AUTH_CONF;
			break;
		}

		default: {
			WBD_INFO("Unknown Public Action Frame(%d) Received from "
				"HOSTAPD/SUPPLICANT. Skip Processing.\n",
				pub_ptr->dpp_frame_type);
			break;
		}
	} /* End Switch */

end:
	WBD_EXIT();
	return ret;
}

/* Process DPP GAS Public Action Frame Received from HOSTAPD/SUPPLICANT */
static int
wbd_process_dpp_public_action_gas_frame(int sockfd, void *arg, uint8 *data, uint32 data_len)
{
	int ret = -1;
	wbd_dpp_pub_act_frame_t *pub_ptr;
	wbd_dpp_chirp_item_t *dpp_chirp_item = NULL;
	bool use_direct_encap = FALSE;
	char agent_type[WBD_MAX_BUF_16], encap_type[WBD_MAX_BUF_16];
	WBD_ENTER();

	WBD_ASSERT_ARG(arg, WBDE_INV_ARG);
	WBD_ASSERT_ARG(data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(data_len, WBDE_INV_ARG);
	dpp_chirp_item = (wbd_dpp_chirp_item_t*)arg;
	use_direct_encap = (dpp_chirp_item->flags &
		WBD_DPP_CHIRP_FLAGS_USE_DIRECT_ENCAP);
	snprintf(agent_type, sizeof(agent_type), "%s",
		(use_direct_encap ? "ENROLLEE" : "PROXY"));
	snprintf(encap_type, sizeof(agent_type), "%s",
		(use_direct_encap ? "DIRECT" : "PROXIED"));

	/* Decode DPP Action Frame Header */
	pub_ptr = (wbd_dpp_pub_act_frame_t *)data;
	switch (pub_ptr->action) {

		case WBD_DPP_PUB_AF_GAS_INITIAL_REQ:
		{
			ret = wbd_send_encap_dpp_frame_to_controller(dpp_chirp_item,
				I5_DPP_PUB_AF_GAS_FRAME, data_len, data, NULL);

			WBD_INFO("DPP CONFIGURATION REQUEST "
				"(GAS INITIAL REQ) Received from SUPPLICANT. "
				"Sent to Controller Via %s Encap Message : %s\n",
				encap_type, wbderrorstr(ret));
			break;
		}

		case WBD_DPP_PUB_AF_GAS_INITIAL_RESP:
		{
			ret = wbd_send_encap_dpp_frame_to_agent(dpp_chirp_item,
				I5_DPP_PUB_AF_GAS_FRAME, data_len, data, NULL);

			WBD_INFO("DPP CONFIGURATION RESPONSE "
				"(GAS INITIAL RESP) Received from HOSTAPD. "
				"Sent to %s Agent Via %s Encap Message : %s\n",
				agent_type, encap_type, wbderrorstr(ret));
			break;
		}

		default:
		{
			WBD_INFO("Unknown Public Action GAS Frame(%d) Received from "
				"HOSTAPD/SUPPLICANT. Skip Processing.\n",
				pub_ptr->action);
			break;
		}
	} /* End Switch */

end:
	WBD_EXIT();
	return ret;
}

/* Send the dpp bootstrap uri notification to controller */
static int
wbd_send_dpp_bootstrap_uri_notification_to_controller(i5_dpp_bootstrap_uri_notification_t *uri_data)
{
	i5_dm_device_type *controller_device;
	i5_dm_device_type *self_device;
	i5_dm_interface_type *i5_ifr = NULL;
	i5_dm_bss_type *i5_bss = NULL;

	self_device = i5DmGetSelfDevice();
	if (!self_device) {
		WBD_INFO("Couldn't find Self device. Hence skip sending dpp uri "
			"notification msg to controller\n");
		return -1;
	}

	if ((i5_bss = i5DmFindBSSFromDevice(self_device, uri_data->BSSID)) != NULL) {
		i5_ifr = (i5_dm_interface_type*)WBD_I5LL_PARENT(i5_bss);
	}

	if (!i5_ifr) {
		WBD_INFO("Couldn't find interface for bssid "MACDBG" in self device. Hence skip "
			" sending dpp uri notification msg to controller\n",
			MAC2STRDBG(uri_data->BSSID));
		return -1;
	}

	eacopy(&i5_ifr->InterfaceId, &uri_data->RUID);

	controller_device = i5DmFindController();
	if (controller_device == NULL) {
		WBD_INFO("Couldn't find Controller device. Hence skip sending dpp uri "
			"notification msg\n");
		return -1;
	}

	i5MessageDPPBootstrappingURINotificationSend(controller_device->psock,
		controller_device->DeviceId, uri_data);

	return 0;
}

/* Process the dpp bootstrap uri data received after wsc M7 msg */
static int
wbd_process_dpp_bootstrap_uri_data(uint8 *buf, uint32 len)
{
	int ret = -1;
	uint16 attr_type, attr_len, total_len = 0;
	uint8 *start = buf, *end = buf + len;
	i5_dpp_bootstrap_uri_notification_t uri_data;

	bzero(&uri_data, sizeof(uri_data));

	while (start < end) {
		attr_type = ntohs(*((uint16*)start));
		start += 2;
		attr_len = ntohs(*((uint16*)start));
		start += 2;
		total_len = end - start;
		if (total_len < attr_len) {
			WBD_ERROR("For attr type 0x%x attr len %d is exceeding the total "
				"available buffer len (%d)\n", attr_type, attr_len, total_len);
			goto end;
		}
		if (attr_type == ATTR_DPP_BOOTSTRAP_URI) {
			if (attr_len < WBD_DPP_URI_MIN_LEN) {
				WBD_ERROR("Unexpected len(%d) for dpp uri. Min len(%d) "
					"max len(%d)\n", attr_len, WBD_DPP_URI_MIN_LEN,
					WBD_DPP_URI_MAX_LEN);
				goto end;
			}
			uri_data.dpp_uri = (char*)wbd_malloc(attr_len + 1, &ret);
			if (!uri_data.dpp_uri) {
				goto end;
			}
			memcpy(uri_data.dpp_uri, start, attr_len);
			uri_data.dpp_uri_len = attr_len;
			start += attr_len;
		} else if (attr_type == ATTR_MAC_ADDR) {
			if (attr_len != MAC_ADDR_LEN) {
				WBD_ERROR("Unexpected len(%d) for MAC Addr. Expected len(%d) \n",
					attr_len, MAC_ADDR_LEN);
				goto end;
			}
			if (ETHER_ISNULLADDR(&uri_data.bSTA_MAC)) {
				eacopy(start, &uri_data.bSTA_MAC);
			} else {
				eacopy(start, &uri_data.BSSID);
			}
			start += MAC_ADDR_LEN;
		} else {
			WBD_ERROR("Unexpected attr type 0x%x and attr len(%d) \n",
				attr_type, attr_len);
			goto end;
		}
	}

	WBD_INFO("Parsed DPP URI for backhaul STA["MACDBG"], received in BSS["MACDBG"]\n"
		"DPP URI value [%s] len [%d]\n", MAC2STRDBG(uri_data.bSTA_MAC),
		MAC2STRDBG(uri_data.BSSID), uri_data.dpp_uri ? uri_data.dpp_uri : "NULL",
		uri_data.dpp_uri_len);

	if (!ETHER_ISNULLADDR(&uri_data.bSTA_MAC) && !ETHER_ISNULLADDR(&uri_data.BSSID) &&
		uri_data.dpp_uri && uri_data.dpp_uri_len) {
		ret = wbd_send_dpp_bootstrap_uri_notification_to_controller(&uri_data);
	}

end:
	if (uri_data.dpp_uri) {
		free(uri_data.dpp_uri);
	}

	return ret;
}

/* Read DPP TCP message from HOSTAPD/SUPPLICANT and process it */
int
wbd_receive_and_process_dpp_tcp_data(int sockfd, void *arg, uint8 hapd_type)
{
	int ret = -1;
	uint32 rcv_ret;
	uint8 *read_buf = NULL;
	wbd_dpp_pub_act_frame_t *pub_ptr;
	WBD_ENTER();

	/* Get the data from client */
	rcv_ret = wbd_dpp_recv_tcp_data(sockfd, &read_buf);
	if ((rcv_ret == 0) || (read_buf == NULL)) {
		WBD_WARNING("No DPP TCP message to read on socket %d\n",
			sockfd);
		goto end;
	}

	/* check if the received data is dpp bootstrap uri */
	if ((rcv_ret > WBD_DPP_URI_MIN_LEN) && (rcv_ret < WBD_DPP_URI_MAX_LEN)) {
		uint16 attr_type = ntohs(*((uint16*)read_buf));
		if (attr_type == ATTR_DPP_BOOTSTRAP_URI) {
			if (!wbd_process_dpp_bootstrap_uri_data(read_buf, rcv_ret)) {
				goto end;
			}
		}
	}

	/* Decode DPP Action Frame Header */
	pub_ptr = (wbd_dpp_pub_act_frame_t *)read_buf;
	WBD_INFO("Action ID of DPP TCP message = %d\n", pub_ptr->action);

	switch (pub_ptr->action) {

		case DOT11_PUB_ACTION_VENDOR_SPEC:
		{
			ret = wbd_process_dpp_public_action_frame(sockfd,
				arg, read_buf, rcv_ret, hapd_type);
			break;
		}

		case WBD_DPP_PUB_AF_GAS_INITIAL_REQ:
		case WBD_DPP_PUB_AF_GAS_INITIAL_RESP:
		{
			ret = wbd_process_dpp_public_action_gas_frame(sockfd,
				arg, read_buf, rcv_ret);
			break;
		}

		default:
		{
			WBD_INFO("Unknown Action Frame Received from "
				"HOSTAPD/SUPPLICANT. Skip Processing.\n");
			break;
		}
	} /* End Switch */

end:
	if (read_buf) {
		free(read_buf);
	}

	WBD_EXIT();
	return ret;
}

/* Allocate and Get Hex string from binary data */
uint8*
wbd_get_hex_strbuff_from_bytes(uint8 *data, uint32 data_len, int *error)
{
	int ret = WBDE_OK;
	uint8 *hex_str = NULL;
	uint16 hex_len;
	WBD_ENTER();

	hex_len = (2 * data_len) + 1;
	hex_str = (uint8*)wbd_malloc(hex_len, &ret);
	WBD_ASSERT();

	i5_dm_bytes_to_hex(data, data_len, hex_str, hex_len);

end:
	if (error) {
		*error = ret;
	}
	WBD_EXIT();
	return hex_str;
}

/* Send a command to wpa_supplicant/hostapd */
int
wbd_send_wpa_ctrl_command(wbd_hs_ctrl_t *hs_ctrl, char *cmd, size_t cmd_len)
{
	int ret = -1;
	WBD_ENTER();

	if (!hs_ctrl->cmd_wpa_ctrl_handle) {
		WBD_ERROR("%s: Invalid WPA Control handle for command %s. Control Dir %s\n",
			WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl), cmd, hs_ctrl->wpa_ctrl_dir);
		goto end;
	}

	WBD_DEBUG("%s: Control Dir %s Command: %s\n", WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl),
		hs_ctrl->wpa_ctrl_dir, cmd);
	hs_ctrl->reply_len = sizeof(hs_ctrl->reply_buf);
	bzero(&hs_ctrl->reply_buf, sizeof(hs_ctrl->reply_buf));
	ret = wpa_ctrl_request(hs_ctrl->cmd_wpa_ctrl_handle, cmd, cmd_len, hs_ctrl->reply_buf,
		&hs_ctrl->reply_len, NULL);
	if (ret != 0) {
		WBD_ERROR("%s: Failed to send command %s on %s ret %d\n",
			WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl), cmd, hs_ctrl->wpa_ctrl_dir, ret);
		ret = -1;
		goto end;
	}

	WBD_DEBUG("%s: Ret %d Control Dir %s outdata %s out_len %zu\n",
		WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl), ret, hs_ctrl->wpa_ctrl_dir, hs_ctrl->reply_buf,
		hs_ctrl->reply_len);
	if (strcmp(hs_ctrl->reply_buf, "FAIL\n")) {
		ret = WBDE_OK;
	} else {
		ret = -1;
	}

end:
	WBD_EXIT();
	return ret;
}

/* Send a command to hostapd */
static int
wbd_hapd_send_wpa_ctrl_command(wbd_info_t *info, char *cmd, size_t cmd_len)
{
	return wbd_send_wpa_ctrl_command(&info->hapd_ctrl_hdl, cmd, cmd_len);
}

/* Send a command to wpa_supplicant */
int wbd_supp_send_wpa_ctrl_command(wbd_info_t *info, char *cmd, size_t cmd_len)
{
	return wbd_send_wpa_ctrl_command(&info->supp_ctrl_hdl, cmd, cmd_len);
}

/* Set own address to wpa_supplicant/hostapd */
int
wbd_hapd_supp_set_own_mac_addr(wbd_hs_ctrl_t *hs_ctrl)
{
	int ret = -1;
	char cmd[WBD_MAX_BUF_512] = {0};
	i5_dm_network_topology_type *i5_topology;
	WBD_ENTER();

	if ((i5_topology = ieee1905_get_datamodel()) == NULL) {
		goto end;
	}
	snprintf(cmd, sizeof(cmd), "MAP_SET_OWN_ADDR "MACDBG,
		MAC2STRDBG(i5_topology->selfDevice->DeviceId));
	ret = wbd_send_wpa_ctrl_command(hs_ctrl, cmd, strlen(cmd));

end:
	WBD_EXIT();
	return ret;
}

/* Send MAP_ADD_DEV command to hostapd
 * Process Network Introduction Protocol with Peer Device
 * Process Peer Discovery Request Frame Sent by Agent
 */
int
wbd_hapd_send_map_add_dev(wbd_info_t *info, unsigned char *al_mac,
	i5_direct_encap_dpp_t *dpp_direct_encap)
{
	int ret, cmd_sz = WBD_MAX_BUF_2048;
	char *cmd = NULL;
	uint8 *hex_str = NULL;
	WBD_ENTER();

	hex_str = wbd_get_hex_strbuff_from_bytes(dpp_direct_encap->frame,
		dpp_direct_encap->frame_length, &ret);
	WBD_ASSERT();

	cmd = (char *)wbd_malloc(cmd_sz, &ret);
	WBD_ASSERT();
	snprintf(cmd, cmd_sz, "MAP_ADD_DEV "MACDBG" %s",
		MAC2STRDBG(al_mac), hex_str);

	ret = wbd_hapd_send_wpa_ctrl_command(info, cmd, strlen(cmd));
end:
	if (cmd) {
		free(cmd);
	}
	if (hex_str) {
		free(hex_str);
	}
	WBD_EXIT();
	return ret;
}

/* Send MAP_ADD_DEV command to wpa_supplicant
 * Process Network Introduction Protocol with Peer Device
 * Process Peer Discovery Response Frame Sent by Controller/Agent
 */
int
wbd_supp_send_map_add_dev(wbd_info_t *info, unsigned char *al_mac, bool is_peer_controller,
	i5_direct_encap_dpp_t *dpp_direct_encap)
{
	int ret, cmd_sz = WBD_MAX_BUF_2048;
	char *cmd = NULL;
	uint8 *hex_str = NULL;
	WBD_ENTER();

	hex_str = wbd_get_hex_strbuff_from_bytes(dpp_direct_encap->frame,
		dpp_direct_encap->frame_length, &ret);
	WBD_ASSERT();

	cmd = (char *)wbd_malloc(cmd_sz, &ret);
	WBD_ASSERT();
	snprintf(cmd, cmd_sz, "MAP_ADD_DEV "MACDBG" %d %s",
		MAC2STRDBG(al_mac), is_peer_controller, hex_str);

	ret = wbd_supp_send_wpa_ctrl_command(info, cmd, strlen(cmd));
end:
	if (cmd) {
		free(cmd);
	}
	if (hex_str) {
		free(hex_str);
	}
	WBD_EXIT();
	return ret;
}

/* Send MAP_START_NIP command to wpa_supplicant
 * Agent Start Network Introduction Protocol with Peer Device
 * Create Peer Discovery Req Frame and Send to Driver None
 */
int
wbd_supp_send_map_start_nip(wbd_info_t *info, unsigned char *al_mac)
{
	char cmd[WBD_MAX_BUF_512] = {0};

	snprintf(cmd, sizeof(cmd), "PMKSA_FLUSH");
	wbd_supp_send_wpa_ctrl_command(info, cmd, strlen(cmd));

	snprintf(cmd, sizeof(cmd), "MAP_START_NIP "MACDBG, MAC2STRDBG(al_mac));
	return wbd_supp_send_wpa_ctrl_command(info, cmd, strlen(cmd));
}

/* Send MAP_RX_EAPOL command to Hostapd/wpa_supplicant */
int
wbd_hapd_supp_send_map_eapol(wbd_hs_ctrl_t *hs_ctrl, unsigned char *al_mac,
	i5_1905_encap_eapol_t *encap_1905_eapol)
{
	int ret;
	char cmd[WBD_MAX_BUF_512] = {0};
	uint8 *hex_str = NULL;
	WBD_ENTER();

	hex_str = wbd_get_hex_strbuff_from_bytes(encap_1905_eapol->frame,
		encap_1905_eapol->frame_length, &ret);
	WBD_ASSERT();

	snprintf(cmd, sizeof(cmd), "MAP_RX_EAPOL "MACDBG" %s",
		MAC2STRDBG(al_mac), hex_str);

	ret = wbd_send_wpa_ctrl_command(hs_ctrl, cmd, strlen(cmd));

end:
	if (hex_str) {
		free(hex_str);
	}
	WBD_EXIT();

	return ret;
}

/* Create wpa_supplicant/hostapd control interface */
int
wbd_create_wpa_control_handle(wbd_info_t *info, wbd_hs_ctrl_t *hs_ctrl, bcm_usched_fdscbfn *cbfn)
{
	int ret = -1;
	WBD_ENTER();

	WBD_DEBUG("%s: Create WPA Control Handle\n", WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl));

	/* Open a control interface to wpa_supplicant/hostapd to receive events */
	hs_ctrl->wpa_ctrl_handle = wpa_ctrl_open(hs_ctrl->wpa_ctrl_dir);
	if (!hs_ctrl->wpa_ctrl_handle) {
		WBD_ERROR("%s: Failed to open connection to %s for events\n",
			WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl), hs_ctrl->wpa_ctrl_dir);
		goto end;
	}

	/* Register as an event monitor for the control interface */
	if ((ret = wpa_ctrl_attach(hs_ctrl->wpa_ctrl_handle))) {
		WBD_ERROR("%s: Failed to attach to %s ret %d\n",
			WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl), hs_ctrl->wpa_ctrl_dir, ret);
		wpa_ctrl_close(hs_ctrl->wpa_ctrl_handle);
		hs_ctrl->wpa_ctrl_handle = NULL;
		goto end;
	}

	/* Get file descriptor used by the control interface */
	hs_ctrl->wpa_ctrl_fd = wpa_ctrl_get_fd(hs_ctrl->wpa_ctrl_handle);
	ret = wbd_add_fd_to_schedule(info->hdl, hs_ctrl->wpa_ctrl_fd,
		hs_ctrl, cbfn);
	if (ret) {
		WBD_ERROR("%s: Failed to add fd %d of %s to schedule\n",
			WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl), hs_ctrl->wpa_ctrl_fd,
			hs_ctrl->wpa_ctrl_dir);
		wpa_ctrl_detach(hs_ctrl->wpa_ctrl_handle);
		wpa_ctrl_close(hs_ctrl->wpa_ctrl_handle);
		goto end;
	}

	/* Open one more control interface to wpa_supplicant/hostapd just for sending commands */
	hs_ctrl->cmd_wpa_ctrl_handle = wpa_ctrl_open(hs_ctrl->wpa_ctrl_dir);
	if (!hs_ctrl->cmd_wpa_ctrl_handle) {
		WBD_ERROR("%s: Failed to open connection to %s for commands\n",
			WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl), hs_ctrl->wpa_ctrl_dir);
		wpa_ctrl_detach(hs_ctrl->wpa_ctrl_handle);
		wpa_ctrl_close(hs_ctrl->wpa_ctrl_handle);
		goto end;
	}

	ret = wbd_hapd_supp_set_own_mac_addr(hs_ctrl);

end:
	WBD_EXIT();
	return ret;
}

/* Convert EAPOL-TX command to i5_1905_encap_eapol_t structure */
static int
wbd_get_eapol_frame(wbd_hs_ctrl_t *hs_ctrl, i5_1905_encap_eapol_t *encap_1905_eapol)
{
	int ret = -1;
	uint16 eapol_len;
	char *pos, *next, *tmpbuf = NULL;
	WBD_ENTER();

	tmpbuf = strdup(hs_ctrl->reply_buf);
	WBD_ASSERT_ARG(tmpbuf, WBDE_MALLOC_FL);

	pos = tmpbuf + strlen("EAPOL-TX ") + 3;  /* '<3>' */
	next = strchr(pos, ' ');
	if (next) {
		*next++ = '\0';
	}

	if (next == NULL || !wbd_ether_atoe(pos, &hs_ctrl->mac)) {
		WBD_WARNING("Invalid MAC address: %s\n", pos);
		goto end;
	}

	pos = next;
	eapol_len = (uint16)(hs_ctrl->reply_len - (pos - tmpbuf));
	encap_1905_eapol->frame_length = eapol_len / 2;
	WBD_INFO("Length of message received %zu Length of Hex EAPOL Frame %u "
		"EAPOL Frame Length %u\n", hs_ctrl->reply_len, eapol_len,
		encap_1905_eapol->frame_length);

	if (encap_1905_eapol->frame_length == 0) {
		goto end;
	}

	encap_1905_eapol->frame = (unsigned char*)wbd_malloc(encap_1905_eapol->frame_length, &ret);
	WBD_ASSERT();

	hex_to_bytes(encap_1905_eapol->frame, encap_1905_eapol->frame_length,
		(uint8*)pos, eapol_len);

	ret = WBDE_OK;

end:
	if (tmpbuf) {
		free(tmpbuf);
	}

	WBD_EXIT();
	return ret;
}

/* Handle PTK/GTK command from Hostapd/Supplicant */
int
wbd_handle_hapd_supp_ptk_gtk(wbd_hs_ctrl_t *hs_ctrl)
{
	int ret = -1, hex_len, cmd_len;
	char *pos, *next, *tmpbuf = NULL;
	uint8 *cmd = NULL;
	WBD_ENTER();

	WBD_DEBUG("%s: Process 1905 4-way handshake PTK/GTK\n",
		WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl));

	tmpbuf = strdup(hs_ctrl->reply_buf);
	WBD_ASSERT_ARG(tmpbuf, WBDE_MALLOC_FL);

	if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_PTK) {
		pos = tmpbuf + strlen("MAP-1905-PTK ") + 3;  /* '<3>' */
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_GTK) {
		pos = tmpbuf + strlen("MAP-1905-GTK ") + 3;  /* '<3>' */
	} else {
		goto end;
	}

	next = strchr(pos, ' ');
	if (next) {
		*next++ = '\0';
	}

	if (next == NULL || !wbd_ether_atoe(pos, &hs_ctrl->mac)) {
		WBD_WARNING("Invalid MAC address: %s\n", pos);
		goto end;
	}

	pos = next;
	hex_len = (hs_ctrl->reply_len - (pos - tmpbuf));
	cmd_len = hex_len / 2;
	WBD_DEBUG("Length of message received %zu Length of Hex Key Frame %u "
		"Key Frame Length %u\n", hs_ctrl->reply_len, hex_len, cmd_len);

	if (cmd_len <= 0) {
		goto end;
	}

	cmd = (uint8*)wbd_malloc(cmd_len, &ret);
	WBD_ASSERT();

	hex_to_bytes(cmd, cmd_len, (uint8*)pos, hex_len);
	WBD_INFO("%s for "MACF"\n", ((hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_PTK) ? "PTK" : "GTK"),
		ETHER_TO_MACF(hs_ctrl->mac));

	if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_PTK) {
		i5_dm_device_type *i5_device;

		WBD_SAFE_FIND_I5_DEVICE(i5_device, (unsigned char*)&hs_ctrl->mac, &ret);

		/* Cleanup Old PTK & Counters */
		if (i5_device->ptk) {
			free(i5_device->ptk);
			i5_device->ptk = NULL;
			i5_device->ptk_len = 0;
		}
		i5_device->enc_tx_counter.val = 1;
		i5_device->enc_rx_counter.val = 0;
		i5_device->decrypt_fail_counter = 0;
		i5_device->mic_fail_counter = 0;
		i5_device->mic_rx_counter.val	= 0;

		/* Assign New PTK */
		i5_device->ptk = cmd;
		i5_device->ptk_len = cmd_len;

	} else {
		i5_dm_network_topology_type *i5_topology = NULL;
		i5_dm_device_type *i5_self_dev;

		i5_topology = ieee1905_get_datamodel();
		WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_dev, &ret);

		/* Cleanup Old GTK & Counters */
		if (i5_topology->gtk) {
			free(i5_topology->gtk);
			i5_topology->gtk = NULL;
			i5_topology->gtk_len = 0;
		}
		i5_topology->mic_tx_counter.val = 1;
		i5_self_dev->mic_rx_counter.val	= 0;

		/* Assign New GTK */
		i5_topology->gtk = cmd;
		i5_topology->gtk_len = cmd_len;
	}

	ret = WBDE_OK;

end:
	if (tmpbuf) {
		free(tmpbuf);
	}
	if (ret != WBDE_OK && cmd) {
		free(cmd);
	}
	WBD_EXIT();
	return ret;
}

/* Handle 1905 4-way handshake complete command from Hostapd/Supplicant */
i5_dm_device_type*
wbd_handle_hapd_supp_eapol_complete(wbd_hs_ctrl_t *hs_ctrl)
{
	int ret = -1;
	char *pos, *tmpbuf = NULL;
	i5_dm_device_type *i5_device = NULL;
	i5_dm_network_topology_type *i5_topology = ieee1905_get_datamodel();
	WBD_ENTER();

	WBD_DEBUG("%s: Process 1905 4-way handshake complete event\n",
		WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl));

	tmpbuf = strdup(hs_ctrl->reply_buf);
	WBD_ASSERT_ARG(tmpbuf, WBDE_MALLOC_FL);

	if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_4WAY_COMPLETE) {
		pos = tmpbuf + strlen("EAPOL-4WAY-HS-COMPLETED ") + 3;  /* '<3>' */
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_AP_STA_CONNECTED) {
		pos = tmpbuf + strlen("AP-STA-CONNECTED ") + 3;  /* '<3>' */
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_CONNECTED) {
		pos = tmpbuf + strlen("CTRL-EVENT-CONNECTED - Connection to ") + 3;  /* '<3>' */
	} else {
		WBD_WARNING("%s: Unknown 1905 4-way handshake complete event\n",
			WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl));
		goto end;
	}

	if (!wbd_ether_atoe(pos, &hs_ctrl->mac)) {
		WBD_WARNING("Invalid MAC address: %s\n", pos);
		goto end;
	}

	WBD_INFO("1905 4-way handshake completed with device "MACF"\n",
		ETHER_TO_MACF(hs_ctrl->mac));

	WBD_SAFE_FIND_I5_DEVICE(i5_device, (unsigned char*)&hs_ctrl->mac, &ret);

	/* Set flag to indicate NIP has completed with the device */
	I5_DEV_SET_NIP_COMPLETED(i5_device);

	if (hs_ctrl->flags & WBD_HS_FLAGS_HAPD) {
		/* Unset flag to indicate NIP is not in progress in hostapd */
		I5_TOPO_UNSET_HAPD_NIP_IN_PROGRESS(i5_topology);
	} else {
		/* Unset flag to indicate NIP is not in progress from supplicant */
		I5_TOPO_UNSET_SUPP_NIP_IN_PROGRESS(i5_topology);
	}

end:
	if (tmpbuf) {
		free(tmpbuf);
	}

	WBD_EXIT();
	return i5_device;
}

/* Handle disconnect command from Hostapd/Supplicant */
i5_dm_device_type*
wbd_handle_hapd_supp_cmd_disconnected(wbd_hs_ctrl_t *hs_ctrl)
{
	int ret = -1;
	char *pos, *tmpbuf = NULL;
	i5_dm_device_type *i5_device = NULL;
	i5_dm_network_topology_type *i5_topology = ieee1905_get_datamodel();
	WBD_ENTER();

	WBD_DEBUG("%s: Process MAP Device Disconnected event\n",
		WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl));

	tmpbuf = strdup(hs_ctrl->reply_buf);
	WBD_ASSERT_ARG(tmpbuf, WBDE_MALLOC_FL);

	pos = tmpbuf + strlen("MAP-DEAUTH-MAP-DEV ") + 3;  /* '<3>' */
	if (!wbd_ether_atoe(pos, &hs_ctrl->mac)) {
		WBD_WARNING("Invalid MAC address: %s\n", pos);
		goto end;
	}

	WBD_INFO("MAP Device "MACF" Disconnected\n", ETHER_TO_MACF(hs_ctrl->mac));

	WBD_SAFE_FIND_I5_DEVICE(i5_device, (unsigned char*)&hs_ctrl->mac, &ret);

	/* Unset flag to indicate NIP has not started with the device */
	I5_DEV_UNSET_NIP_STARTED(i5_device);
	i5_device->eapol_failures++;

	if (hs_ctrl->flags & WBD_HS_FLAGS_HAPD) {
		/* Unset flag to indicate NIP is not in progress in hostapd */
		I5_TOPO_UNSET_HAPD_NIP_IN_PROGRESS(i5_topology);
	} else {
		/* Unset flag to indicate NIP is not in progress from supplicant */
		I5_TOPO_UNSET_SUPP_NIP_IN_PROGRESS(i5_topology);
	}

end:
	if (tmpbuf) {
		free(tmpbuf);
	}

	WBD_EXIT();
	return i5_device;
}

/* Key Information bits in 4-way handshake */
#define WBD_WPA_KEY_INFO_ACK	0x0080	/* Bit 7 */
#define WBD_WPA_KEY_INFO_MIC	0x0100	/* Bit 8 */
#define WBD_WPA_KEY_INFO_ENCR_KEY_DATA	0x1000	/* Bit 12 */

#define WBD_WPA_KEY_INFO_IDX		5
#define WBD_WPA_KEY_DATA_LEN_IDX	97
#define WBD_WPA_MIN_LEN	WBD_WPA_KEY_DATA_LEN_IDX

/* Is it 4-way handshake EAPOL key frame */
static int
wbd_is_eapol_frame(uint8 *frame, uint16 frame_length)
{
	if (frame_length < WBD_WPA_MIN_LEN) {
		WBD_INFO("Invalid EAPOL Frame. Frame Length %u\n", frame_length);
		return 0;
	}

	return 1;
}

/* Get EAPOL Message type
 * Version(1) + Key Type(1) + Length(2) + Key Descriptor(1) + Key Information(2) + Key Length(2) +
 * Replay Counter(8) + Key Nonce(32) + Key IV(16) + Key RSC(8) + Key ID(8) + Key MIC(16) +
 * Key Data Length(2)
 */
wbd_eapol_msg_type_t
wbd_get_1905_eapol_msg_type(uint8 *frame, uint16 frame_length)
{
	uint16 key_info, key_data_length;

	if (frame_length < (WBD_WPA_KEY_DATA_LEN_IDX + 2)) {
		WBD_INFO("Invalid EAPOL. frame_length %u\n", frame_length);
		goto end;
	}

	i5_cpy_netbuf_to_host16(&key_info, frame + WBD_WPA_KEY_INFO_IDX);
	i5_cpy_netbuf_to_host16(&key_data_length, frame + WBD_WPA_KEY_DATA_LEN_IDX);
	WBD_DEBUG("Key info is %02x Key Data Length is %u\n", key_info, key_data_length);

	if (key_info & WBD_WPA_KEY_INFO_ACK) {
		if ((key_info & WBD_WPA_KEY_INFO_MIC) &&
			(key_info & WBD_WPA_KEY_INFO_ENCR_KEY_DATA)) {
			WBD_DEBUG("Message 3/4\n");
			return WBD_EAPOL_MSG_TYPE_M3;
		} else {
			WBD_DEBUG("Message 1/4\n");
			return WBD_EAPOL_MSG_TYPE_M1;
		}
	} else {
		if (key_data_length == 0) {
			WBD_DEBUG("Message 4/4\n");
			return WBD_EAPOL_MSG_TYPE_M4;
		} else {
			WBD_DEBUG("Message 2/4\n");
			return WBD_EAPOL_MSG_TYPE_M2;
		}
	}

end:
	return WBD_EAPOL_MSG_TYPE_UNKNOWN;
}

/* Process and send the EAPOL frame to Controller/Agent which is received from
 * Hostapd/Supplicant
 */
void
wbd_handle_hapd_supp_eapol_frame(wbd_hs_ctrl_t *hs_ctrl)
{
	int ret;
	i5_1905_encap_eapol_t encap_1905_eapol;
	i5_dm_device_type *i5_device;
	WBD_ENTER();

	WBD_INFO("%s: Process 1905 4-way handshake EAPOL frame\n",
		WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl));
	bzero(&encap_1905_eapol, sizeof(encap_1905_eapol));

	/* Get EAPOL frame from the event recieved from Hostapd/Supplicant */
	ret = wbd_get_eapol_frame(hs_ctrl, &encap_1905_eapol);
	if (ret != WBDE_OK) {
		WBD_WARNING("%s: 1905 4-way handshake EAPOL frame not in required format\n",
			WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl));
		goto end;
	}

	/* Check whether the EAPOL frame has enough length */
	if (!wbd_is_eapol_frame(encap_1905_eapol.frame, encap_1905_eapol.frame_length)) {
		goto end;
	}

	/* Send the EAPOL frame in 1905 Encap EAPOL message */
	i5_device = i5DmDeviceFind((unsigned char*)&hs_ctrl->mac);
	if (i5_device == NULL) {
		WBD_WARNING("Device "MACF" not found\n", ETHER_TO_MACF(hs_ctrl->mac));
		return;
	}

	i5Message1905EncapEAPOLSend(i5_device->psock, i5_device->DeviceId, &encap_1905_eapol);

end:
	if (encap_1905_eapol.frame) {
		free(encap_1905_eapol.frame);
	}
	WBD_EXIT();
	return;
}

/* Handle DPP Action Frame sent from Hostapd/Supplicant */
int
wbd_handle_hapd_supp_action_frame(wbd_hs_ctrl_t *hs_ctrl)
{
	int ret = -1, hex_len = 0, frame_length = 0;
	char *pos, *next, *dup_buf = NULL;
	uint8 *frame = NULL;
	i5_dm_device_type *peer_device;
	wbd_dpp_pub_act_frame_t *pub_ptr;
	WBD_ENTER();

	dup_buf = strdup(hs_ctrl->reply_buf);
	WBD_ASSERT_ARG(dup_buf, WBDE_MALLOC_FL);

	pos = dup_buf + strlen("WPA-ACTION-FRAME ") + 3;  /* '<3>' */
	next = strchr(pos, ' ');
	if (next) {
		*next++ = '\0';
	}

	if (next == NULL || !wbd_ether_atoe(pos, &hs_ctrl->mac)) {
		WBD_WARNING("Invalid MAC address: %s\n", pos);
		goto end;
	}

	pos = next;
	hex_len = (hs_ctrl->reply_len - (pos - dup_buf));
	frame_length = hex_len / 2;
	WBD_INFO("Length of message received %zu Length of Hex Key Frame %u "
		"Key Frame Length %u\n", hs_ctrl->reply_len, hex_len, frame_length);

	if (frame_length <= 0) {
		goto end;
	}

	frame = (uint8*)wbd_malloc(frame_length, &ret);
	WBD_ASSERT();

	hex_to_bytes(frame, frame_length, (uint8*)pos, hex_len);

	/* Action Frame data received on WPA Control Socket for this Peer Device */
	WBD_SAFE_FIND_I5_DEVICE(peer_device, (unsigned char*)&hs_ctrl->mac, &ret);

	/* Strip Off 0th bit "Category" Field From Frame Payload,
	 * Expected Direct Encap Paylod starts from Action ID
	 * Decode DPP Action Frame Header
	 */
	pub_ptr = (wbd_dpp_pub_act_frame_t *)(frame + 1);
	WBD_INFO("Received DPP Action Frame on WPA Control Socket to be sent to "MACF". "
		"Type[%d] Length[%d]\n", ETHER_TO_MACF(hs_ctrl->mac),
		pub_ptr->dpp_frame_type, (frame_length - 1));

	switch (pub_ptr->dpp_frame_type) {

	case I5_DPP_PUB_AF_PEER_DISCOVERY_REQ:
		/* Send Peer Discovery Request Direct Encap DPP Msg to the Peer Device */
		wbd_send_direct_encap_dpp_frame(peer_device,
			pub_ptr->dpp_frame_type, (frame_length - 1), (frame + 1));
		WBD_INFO("Sent Peer Discovery Request Direct Encap DPP Msg "
			"to Peer Device["MACF"]\n", ETHER_TO_MACF(hs_ctrl->mac));
		break;
	case I5_DPP_PUB_AF_PEER_DISCOVERY_RESP:
		/* Send Peer Discovery Response Direct Encap DPP Msg to the Peer Device */
		wbd_send_direct_encap_dpp_frame(peer_device,
			pub_ptr->dpp_frame_type, (frame_length - 1), (frame + 1));
		WBD_INFO("Sent Peer Discovery Response Direct Encap DPP Msg "
			"to Peer Device["MACF"]\n", ETHER_TO_MACF(hs_ctrl->mac));
		break;
	default:
		WBD_ERROR("Unsupported DPP Action Frame Type[%d]", pub_ptr->dpp_frame_type);
		break;
	}

	ret = WBDE_OK;

end:
	if (dup_buf) {
		free(dup_buf);
	}
	if (frame) {
		free(frame);
	}
	WBD_EXIT();
	return ret;
}

/* Get the prefix to store DPP objects received from Hostapd/Supplicant */
static int
wbd_get_prefix_for_dpp_conf(wbd_hs_ctrl_t *hs_ctrl)
{
	ieee1905_client_bssinfo_type *bss_table = hs_ctrl->cur_bss_table;

	bzero(hs_ctrl->prefix, sizeof(hs_ctrl->prefix));

	if (!bss_table) {
		WBD_DEBUG("netrole %d\n", hs_ctrl->netrole);
		if (hs_ctrl->netrole == WBD_HS_DPP_NETROLE_MAPAGENT) {
			snprintf(hs_ctrl->prefix, sizeof(hs_ctrl->prefix), "%s",
				WBD_HS_MAP_AGENT_PREFIX);
		} else if (hs_ctrl->netrole == WBD_HS_DPP_NETROLE_MAPCONTROLLER) {
			snprintf(hs_ctrl->prefix, sizeof(hs_ctrl->prefix), "%s",
				WBD_HS_MAP_CONTROLLER_PREFIX);
		} else if (hs_ctrl->netrole == WBD_HS_DPP_NETROLE_BH_STA) {
			snprintf(hs_ctrl->prefix, sizeof(hs_ctrl->prefix), "%s",
				WBD_HS_MAP_BHSTA_PREFIX);
		} else {
			return -1;
		}
	} else {
		snprintf(hs_ctrl->prefix, sizeof(hs_ctrl->prefix), "%s_", bss_table->bss_name);
	}
	WBD_INFO("prefix %s\n", hs_ctrl->prefix);

	return 0;
}

/* Handle netrole config object received from Hostapd/Supplicant */
void
wbd_handle_dpp_conf_obj_netrole(wbd_hs_ctrl_t *hs_ctrl)
{
	if (strstr(hs_ctrl->reply_buf, "mapAgent")) {
		hs_ctrl->netrole = WBD_HS_DPP_NETROLE_MAPAGENT;
		hs_ctrl->cur_bss_table = NULL;
		/* This is required here bcoz in case of mapAgent self sign, SSID conf object
		 * will not come
		 */
		wbd_get_prefix_for_dpp_conf(hs_ctrl);
	} else if (strstr(hs_ctrl->reply_buf, "mapController")) {
		hs_ctrl->netrole = WBD_HS_DPP_NETROLE_MAPCONTROLLER;
		hs_ctrl->cur_bss_table = NULL;
		/* This is required here bcoz in case of mapController self sign, SSID conf object
		 * will not come
		 */
		wbd_get_prefix_for_dpp_conf(hs_ctrl);
	} else if (strstr(hs_ctrl->reply_buf, "mapBackhaulSta")) {
		hs_ctrl->netrole = WBD_HS_DPP_NETROLE_BH_STA;
		hs_ctrl->cur_bss_table = NULL;
		/* This is required here bcoz in case of mapBackhaulSta, SSID conf object
		 * is not handled by Agent
		 */
		wbd_get_prefix_for_dpp_conf(hs_ctrl);
	} else {
		hs_ctrl->netrole = WBD_HS_DPP_NETROLE_NONE;
	}
	WBD_INFO("Netrole is %s\n", hs_ctrl->reply_buf);
}

/* Handle SSID config object received from Hostapd/Supplicant */
void
wbd_handle_conf_object_ssid(wbd_hs_ctrl_t *hs_ctrl)
{
	ieee1905_ssid_type ssid = {0};

	if (hs_ctrl->netrole == WBD_HS_DPP_NETROLE_BH_STA) {
		goto end;
	}

	ssid.SSID_len = snprintf((char*)ssid.SSID, sizeof(ssid.SSID), "%s",
		(hs_ctrl->reply_buf + strlen(DPP_EVENT_CONFOBJ_SSID) + 3));

	hs_ctrl->cur_bss_table = i5DmFindSSIDAndAKMInBSSTable(&ssid, hs_ctrl->auth_type);
	if ((hs_ctrl->cur_bss_table == NULL) && (hs_ctrl->auth_type & IEEE1905_AUTH_SAE)) {
		WBD_INFO("BSS Table for SSID %s not Found with AKM 0x%x. Search again with 0x%x\n",
			ssid.SSID, hs_ctrl->auth_type,
			(hs_ctrl->auth_type | IEEE1905_AUTH_SAE_EXT));
		hs_ctrl->cur_bss_table = i5DmFindSSIDAndAKMInBSSTable(&ssid,
			(hs_ctrl->auth_type | IEEE1905_AUTH_SAE_EXT));
	}
	if (hs_ctrl->cur_bss_table) {
		WBD_INFO("BSS Table for SSID %s Found. prefix %s\n", ssid.SSID,
			hs_ctrl->cur_bss_table->bss_name);
	} else {
		WBD_INFO("BSS Table for SSID %s Not Found\n", ssid.SSID);
	}

end:
	wbd_get_prefix_for_dpp_conf(hs_ctrl);
}

/* Handle Connector config object received from Hostapd/Supplicant */
void
wbd_handle_dpp_connector_object(wbd_hs_ctrl_t *hs_ctrl)
{
	char nvname[WBD_MAX_BUF_128] = {0};

	if (strlen(hs_ctrl->prefix) == 0) {
		return;
	}

	/* If we are waiting for DPP connector from Hostapd for a BSS as part of self sign
	 * for a peer, then derive prefix using peer's AL MAC
	 */
	if (WBD_HS_IS_WAIT_CONNECTOR(hs_ctrl)) {
		wbd_get_dpp_connector_prefix(hs_ctrl->pub_key_al_mac, hs_ctrl->prefix,
			nvname, sizeof(nvname));
		WBD_DEBUG("nvname %s\n", nvname);
		blanket_nvram_prefix_set(nvname, NVRAM_DPP_CONNECTOR,
			(hs_ctrl->reply_buf + strlen(DPP_EVENT_CONNECTOR) + 3));
	} else {
		blanket_nvram_prefix_set(hs_ctrl->prefix, NVRAM_DPP_CONNECTOR,
			(hs_ctrl->reply_buf + strlen(DPP_EVENT_CONNECTOR) + 3));
	}
}

/* Handle CSIGN config object received from Hostapd/Supplicant */
void
wbd_handle_dpp_csign_object(wbd_hs_ctrl_t *hs_ctrl)
{
	ieee1905_client_bssinfo_type *bss_table = hs_ctrl->cur_bss_table;

	if (strlen(hs_ctrl->prefix) == 0) {
		return;
	}

	if (bss_table) {
		snprintf(bss_table->dpp_csign, sizeof(bss_table->dpp_csign), "%s",
			(hs_ctrl->reply_buf + strlen(DPP_EVENT_C_SIGN_KEY) + 3));
		WBD_INFO("dpp_csign %s\n", bss_table->dpp_csign);
	}

	blanket_nvram_prefix_set(hs_ctrl->prefix, NVRAM_DPP_CSIGN,
		(hs_ctrl->reply_buf + strlen(DPP_EVENT_C_SIGN_KEY) + 3));

	WBD_EXIT();
}

/* Handle NetAccess Key config object received from Hostapd/Supplicant */
void
wbd_handle_dpp_netaccess_key_object(wbd_hs_ctrl_t *hs_ctrl)
{
	if (strlen(hs_ctrl->prefix) == 0) {
		return;
	}

	blanket_nvram_prefix_set(hs_ctrl->prefix, NVRAM_DPP_NETACCESS_KEY,
		(hs_ctrl->reply_buf + strlen(DPP_EVENT_NET_ACCESS_KEY) + 3));
}

/* Handle AKM config object received from Hostapd/Supplicant */
void
wbd_handle_conf_object_akm(wbd_hs_ctrl_t *hs_ctrl)
{
	char akm[WBD_MAX_BUF_256] = {0};

	hs_ctrl->auth_type = 0;
	if (hs_ctrl->netrole == WBD_HS_DPP_NETROLE_BH_STA) {
		return;
	}

	snprintf(akm, sizeof(akm), "%s",
		(hs_ctrl->reply_buf + strlen(DPP_EVENT_CONFOBJ_AKM) + 3));

	if (strncmp(akm, DPP_AKM, sizeof(DPP_AKM)) == 0) {
		hs_ctrl->auth_type |= IEEE1905_AUTH_DPP;
	} else if (strncmp(akm, PSK_AKM, sizeof(PSK_AKM)) == 0) {
		hs_ctrl->auth_type |= IEEE1905_AUTH_WPA2PSK;
	} else if (strncmp(akm, SAE_AKM, sizeof(SAE_AKM)) == 0) {
		hs_ctrl->auth_type |= IEEE1905_AUTH_SAE;
	} else if (strncmp(akm, PSK_SAE_AKM, sizeof(PSK_SAE_AKM)) == 0) {
		hs_ctrl->auth_type |= (IEEE1905_AUTH_WPA2PSK | IEEE1905_AUTH_SAE);
	} else if (strncmp(akm, DPP_SAE_AKM, sizeof(DPP_SAE_AKM)) == 0) {
		hs_ctrl->auth_type |= (IEEE1905_AUTH_DPP | IEEE1905_AUTH_SAE);
	} else if (strncmp(akm, DPP_PSK_SAE_AKM, sizeof(DPP_PSK_SAE_AKM)) == 0) {
		hs_ctrl->auth_type |= (IEEE1905_AUTH_WPA2PSK | IEEE1905_AUTH_SAE |
			IEEE1905_AUTH_DPP);
	}

	WBD_INFO("akm %s auth_type 0x%x\n", akm, hs_ctrl->auth_type);
}

/* Get the command type from the events sent by wpa_supplicant/hostapd on control interface */
static wbd_hs_cmd_type_t
wbd_get_hapd_supp_cmd_type(wbd_hs_ctrl_t *hs_ctrl)
{
	if (strstr(hs_ctrl->reply_buf, "EAPOL-TX ")) {
		return WBD_HS_CMD_TYPE_EAPOL;
	} else if (strstr(hs_ctrl->reply_buf, "MAP-1905-PTK ")) {
		return WBD_HS_CMD_TYPE_PTK;
	} else if (strstr(hs_ctrl->reply_buf, "MAP-1905-GTK ")) {
		return WBD_HS_CMD_TYPE_GTK;
	} else if (strstr(hs_ctrl->reply_buf, "EAPOL-4WAY-HS-COMPLETED ")) {
		return WBD_HS_CMD_TYPE_4WAY_COMPLETE;
	} else if (strstr(hs_ctrl->reply_buf, "AP-STA-CONNECTED ")) {
		return WBD_HS_CMD_TYPE_AP_STA_CONNECTED;
	} else if (strstr(hs_ctrl->reply_buf, "CTRL-EVENT-CONNECTED ")) {
		return WBD_HS_CMD_TYPE_CONNECTED;
	} else if (strstr(hs_ctrl->reply_buf, "MAP-DEAUTH-MAP-DEV ")) {
		return WBD_HS_CMD_TYPE_DISCONNECTED;
	} else if (strstr(hs_ctrl->reply_buf, "WPA-ACTION-FRAME ")) {
		return WBD_HS_CMD_TYPE_ACTION;
	} else if (strstr(hs_ctrl->reply_buf, "DPP-INTRO ")) {
		return WBD_HS_CMD_TYPE_DPP_INTRO;
	} else if (strstr(hs_ctrl->reply_buf, DPP_EVENT_CONFOBJ_SSID)) {
		return WBD_HS_CMD_TYPE_DPP_CONFOBJ_SSID;
	} else if (strstr(hs_ctrl->reply_buf, DPP_EVENT_CONNECTOR)) {
		return WBD_HS_CMD_TYPE_DPP_CONNECTOR;
	} else if (strstr(hs_ctrl->reply_buf, DPP_EVENT_C_SIGN_KEY)) {
		return WBD_HS_CMD_TYPE_DPP_C_SIGN_KEY;
	} else if (strstr(hs_ctrl->reply_buf, DPP_EVENT_NET_ACCESS_KEY)) {
		return WBD_HS_CMD_TYPE_DPP_NET_ACCESS_KEY;
	} else if (strstr(hs_ctrl->reply_buf, DPP_EVENT_CONFOBJ_NETROLE)) {
		return WBD_HS_CMD_TYPE_DPP_CONFOBJ_NETROLE;
	} else if (strstr(hs_ctrl->reply_buf, DPP_EVENT_CONFOBJ_AKM)) {
		return WBD_HS_CMD_TYPE_DPP_CONFOBJ_AKM;
	}

	WBD_INFO("%s: Unknown Command %s\n", WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl),
		hs_ctrl->reply_buf);

	return WBD_HS_CMD_TYPE_UNKNOWN;
}

/* Callback routine to process the events received on the hostapd/wpa-supplicant
 * control interface
 */
void
wbd_process_hapd_supp_ctrl_evt_fd_cb(bcm_usched_handle *hdl, void *arg,
	bcm_usched_fds_entry_t *entry)
{
	int ret = 0;
	wbd_hs_ctrl_t *hs_ctrl = (wbd_hs_ctrl_t*)arg;
	WBD_ENTER();

	if (!hs_ctrl->wpa_ctrl_handle) {
		WBD_ERROR("Invalid WPA control handle\n");
		bcm_usched_remove_fd_schedule(hdl, entry->fd);
		goto end;
	}

	hs_ctrl->reply_len = sizeof(hs_ctrl->reply_buf);
	bzero(hs_ctrl->reply_buf, sizeof(hs_ctrl->reply_buf));

	/* Receive a control interface message */
	ret = wpa_ctrl_recv(hs_ctrl->wpa_ctrl_handle, hs_ctrl->reply_buf,
		&hs_ctrl->reply_len);
	if (ret == 0) {
		WBD_DEBUG("%s: received on %s len [%zu] and data [%s] \n",
			WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl), hs_ctrl->wpa_ctrl_dir,
			hs_ctrl->reply_len, hs_ctrl->reply_buf);

		/* Get the command type */
		hs_ctrl->hs_cmd_type = wbd_get_hapd_supp_cmd_type(hs_ctrl);

		/* Process the events received on the hostapd/wpa-supplicant control interface */
		if (hs_ctrl->hs_ctrl_events_handler) {
			hs_ctrl->hs_ctrl_events_handler(hs_ctrl);
		}
	} else {
		WBD_ERROR("%s: Failed to receive event on WPA control socket.\n",
			WBD_HS_WPA_CTRL_FROM_STR(hs_ctrl));
	}

end:
	WBD_EXIT();
}

/* Create Hostapd Config file required to individual instance of Hostapd using driver none */
int
wbd_hapd_create_config_file(unsigned int mode, const char *filename, const char *ctrl_iface)
{
	FILE *fp = NULL;
	char prefix[WBD_MAX_BUF_32];
	char *nvval, cipher_suite[WBD_MAX_BUF_256];
	WBD_ENTER();

	if (mode == MAP_MODE_FLAG_AGENT) {
		snprintf(prefix, sizeof(prefix), "%s", WBD_HS_MAP_AGENT_PREFIX);
	} else {
		snprintf(prefix, sizeof(prefix), "%s", WBD_HS_MAP_CONTROLLER_PREFIX);
	}

	WBD_INFO("Create Hostapd config file %s. Prefix %s\n", filename, prefix);
	(void)remove(filename);

	nvval = blanket_nvram_prefix_safe_get(NULL, "map_cipher_suite");
	snprintf(cipher_suite, sizeof(cipher_suite), "%s",
		(strlen(nvval) ? nvval : MAP_HS_DEF_CIPHER_SUITE));

	fp = fopen(filename, "w");
	if (fp == NULL) {
		WBD_ERROR("Failed to open the file %s\n", filename);
		return -1;
	}

	fprintf(fp, "## General configurations\n");
	fprintf(fp, "driver=none\n");
	fprintf(fp, "ctrl_interface_group=0\n");
	fprintf(fp, "## Interface configurations\n");
	fprintf(fp, "interface=map\n");
	fprintf(fp, "ctrl_interface=%s/%s\n", WBD_HAPD_SUPP_CTRL_DIR, ctrl_iface);
	if (mode == MAP_MODE_FLAG_AGENT) {
		fprintf(fp, "map_4_way_handshake=2\n");
	} else {
		fprintf(fp, "map_4_way_handshake=1\n");
	}
	fprintf(fp, "map_eapol_key_timeout=4000\n");
	fprintf(fp, "ssid=map_bss\n");
	fprintf(fp, "auth_algs=1\n");
	fprintf(fp, "ap_isolate=0\n");
	fprintf(fp, "ignore_broadcast_ssid=0\n");
	fprintf(fp, "wpa=2\n");

	fprintf(fp, "wpa_key_mgmt=DPP\n");
	fprintf(fp, "wpa_pairwise=%s\n", cipher_suite);
	fprintf(fp, "group_cipher=%s\n", cipher_suite);
	fprintf(fp, "wpa_group_rekey=0\n");
	fprintf(fp, "wpa_ptk_rekey=0\n");
	fprintf(fp, "wpa_pairwise_update_count=4\n");
	fprintf(fp, "ieee80211w=2\n");
	fprintf(fp, "dpp_connector=%s\n",
		blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_CONNECTOR));
	fprintf(fp, "dpp_csign=%s\n",
		blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_CSIGN));
	fprintf(fp, "dpp_netaccesskey=%s\n",
		blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_NETACCESS_KEY));
	fprintf(fp, "dpp_pfs=2\n");
	fprintf(fp, "start_disabled=0\n");
	if (mode == MAP_MODE_FLAG_CONTROLLER) {
		fprintf(fp, "dpp_name=SmartMesh_Controller\n");
	}

	fclose(fp);

	WBD_EXIT();
	return 0;
}

/* Create Supplicant Config file required to individual instance of Supplicant using driver none */
int
wbd_supp_create_config_file(const char *filename, const char *ctrl_iface)
{
	FILE *fp = NULL;
	char prefix[WBD_MAX_BUF_32];
	char *nvval, cipher_suite[WBD_MAX_BUF_256];
	WBD_ENTER();

	snprintf(prefix, sizeof(prefix), "%s", WBD_HS_MAP_AGENT_PREFIX);

	WBD_INFO("Create supplicant config file %s. Prefix %s\n", filename, prefix);
	(void)remove(filename);

	nvval = blanket_nvram_prefix_safe_get(NULL, "map_cipher_suite");
	snprintf(cipher_suite, sizeof(cipher_suite), "%s",
		(strlen(nvval) ? nvval : MAP_HS_DEF_CIPHER_SUITE));

	fp = fopen(filename, "w");
	if (fp == NULL) {
		WBD_ERROR("Failed to open the file %s\n", filename);
		return -1;
	}

	fprintf(fp, "update_config=1\n");
	fprintf(fp, "ctrl_interface=%s/%s\n", WBD_HAPD_SUPP_CTRL_DIR, ctrl_iface);
	fprintf(fp, "ctrl_interface_group=0\n");
	fprintf(fp, "ap_scan=0\n");
	fprintf(fp, "map_4_way_handshake=1\n");
	fprintf(fp, "dpp_config_processing=2\n");

	fprintf(fp, "network={\n");
	fprintf(fp, "\tssid=\"map_bss\"\n");
	fprintf(fp, "\tkey_mgmt=DPP\n");
	fprintf(fp, "\tproto=RSN\n");
	fprintf(fp, "\tpairwise=%s\n", cipher_suite);
	fprintf(fp, "\tgroup=%s\n", cipher_suite);
	fprintf(fp, "\tieee80211w=2\n");
	fprintf(fp, "\twep_tx_keyidx=0\n");
	fprintf(fp, "\tdpp_connector=\"%s\"\n",
		blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_CONNECTOR));
	fprintf(fp, "\tdpp_csign=%s\n",
		blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_CSIGN));
	fprintf(fp, "\tdpp_netaccesskey=%s\n",
		blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_NETACCESS_KEY));
	fprintf(fp, "\tdpp_pp_key=%s\n",
		blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_PP_KEY));
	fprintf(fp, "\tdpp_pfs=2\n");
	fprintf(fp, "}\n");

	fclose(fp);

	WBD_EXIT();
	return 0;
}

/* Get PID of Hostapd or Supplicant for the given exe name and configuration file name */
static int
wbd_get_hostapd_supp_pid(const char *exe_name, const char *conf_name, pid_t *pid)
{
	int ret = -1;
	DIR *dir;
	struct dirent *ent;
	char path[PATH_MAX];
	FILE *fp = NULL;
	char *pStr = NULL;
	char cmdline[WBD_MAX_BUF_512] = {0};

	dir = opendir("/proc");
	if (dir == NULL) {
		WBD_ERROR("Fail to open /proc\n");
		return -1;
	}

	/* loops over all dir entries in /proc */
	while (NULL != (ent = readdir(dir))) {
		/* proceed only when dir name is a number, i.e., pid */
		if (strlen(ent->d_name) != strspn(ent->d_name, "0123456789"))
			continue;

		/* open file /proc/<pid>/cmdline */
		snprintf(path, sizeof(path), "/proc/%s/cmdline", ent->d_name);
		fp = fopen(path, "r");
		if (!fp) {
			continue;
		}

		/* read from the file /proc/<pid>/cmdline */
		bzero(cmdline, sizeof(cmdline));
		if (fgets(cmdline, sizeof(cmdline), fp) != NULL) {
			/* go further only if the process name matches exe_name */
			if (strcmp(cmdline, exe_name)) {
				fclose(fp);
				continue;
			}
			pStr = cmdline;

			/*
			 * cmdline holds command-line arguments of process seperated by
			 * null byte '\0', loop on each argument here.
			 */
			while (TRUE) {
				if ((pStr >= (cmdline + sizeof(cmdline))) || (*pStr == '\0'))
					break;

				/* keep skipping to the next argument till the one for
				 * hostapd/supplicant config filename.
				 */
				if (!strstr(pStr, conf_name)) {
					pStr += strlen(pStr);
					/* skip '\0' */
					++pStr;
				} else {
					ret = WBDE_OK;
					*pid = atoi(ent->d_name);
					WBD_INFO("PID %d found for %s instance with conf file %s\n",
						*pid, exe_name, conf_name);
					break;
				}
			}
		}
		fclose(fp);
		if (ret == WBDE_OK)
			break;
	}
	closedir(dir);
	return ret;
}

/* Kill Hostapd or Supplicant exe */
int
wbd_kill_hostapd_supp(const char *exe_name, const char *conf_name, const char *ctrl_iface)
{
	int ret = WBDE_OK;
	pid_t pid;
	char cmd[WBD_MAX_BUF_512] = {0};
	int i = 0;

	if (wbd_get_hostapd_supp_pid(exe_name, conf_name, &pid) != WBDE_OK) {
		WBD_INFO("%s instance with conf file %s does not exist\n",
			exe_name, conf_name);
	} else {
		snprintf(cmd, sizeof(cmd), "kill -9 %d", pid);
		system(cmd);
		WBD_INFO("%s\n", cmd);

		/* wait for hostapd to exit */
		for (i = 0; i < WBD_WAIT_HOSTAPD_SUPP_MAX_TIME; ++i) {
			if (wbd_get_hostapd_supp_pid(exe_name, conf_name, &pid) != WBDE_OK) {
				break;
			}
			WBD_INFO("%s instance with conf file %s is still alive, pid is %d. "
				"keep waiting for another 1 seconds\n",
				exe_name, conf_name, pid);
			sleep(1);
		}

		if (WBD_WAIT_HOSTAPD_SUPP_MAX_TIME == i) {
			WBD_ERROR("%s instance with conf file %s still alive\n",
				exe_name, conf_name);
			ret = -1;
		} else {
			WBD_INFO("%s instance with conf file %s exited in %d seconds\n",
				exe_name, conf_name, i);
		}
	}

	/* Remove the control interface drirectory */
	bzero(cmd, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "rm -rf /var/run/%s", ctrl_iface);
	system(cmd);
	WBD_INFO("%s\n", cmd);

	return ret;
}

/* Get public key from SubjectPublicKeyInfo format */
uint8*
wbd_get_pubkey_point(const uint8 *pub, uint32 pub_len, uint32 *out_len)
{
	EVP_PKEY *pkey = NULL;
	uint8 *pub_key_buf = NULL;
	uint8 *buf;
	int ret = -1;
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
	size_t enc_pub_len = OSSL_PARAM_UNMODIFIED;
#else
	/* TODO: Remove openssl1 support */
	EC_KEY *ecc_key = NULL;
	int res, enc_pub_len;
#endif /* OPENSSL_VERSION_NUMBER >= 0x30000000L */

	pkey = d2i_PUBKEY(NULL, &pub, pub_len);
	if (!pkey) {
		WBD_ERROR("d2i_PUBKEY() failed. %s\n", ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}

#if OPENSSL_VERSION_NUMBER >= 0x30000000L

	/* checks if the key type of pkey is EC */
	if (!EVP_PKEY_is_a(pkey, "EC")) {
		WBD_ERROR("not EC key : %s\n", ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}

	/* Get the length of public key */
	if (EVP_PKEY_get_octet_string_param(pkey, OSSL_PKEY_PARAM_ENCODED_PUBLIC_KEY, NULL, 0,
		&enc_pub_len) < 0) {
		WBD_ERROR("Failed EVP_PKEY_get_octet_string_param for "
			"OSSL_PKEY_PARAM_ENCODED_PUBLIC_KEY : %s\n",
			ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}

	if (enc_pub_len == OSSL_PARAM_UNMODIFIED) {
		WBD_ERROR("enc_pub_len %zu is unmodified\n", enc_pub_len);
		goto end;
	}

	/* Allocate memory for public key */
	pub_key_buf = (uint8*)wbd_malloc(enc_pub_len, NULL);
	if (!pub_key_buf) {
		goto end;
	}

	/* Now get the public key */
	buf = pub_key_buf;
	if (EVP_PKEY_get_octet_string_param(pkey, OSSL_PKEY_PARAM_ENCODED_PUBLIC_KEY, buf,
		enc_pub_len, NULL) != 1) {
		WBD_ERROR("Failed EVP_PKEY_get_octet_string_param for "
			"OSSL_PKEY_PARAM_ENCODED_PUBLIC_KEY : %s\n",
			ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}

	if (buf[0] != 0x04) {
		WBD_ERROR("First byte is not 0x04\n");
		goto end;
	}

#else /* OPENSSL_VERSION_NUMBER >= 0x30000000L */

	if (!EVP_PKEY_get0_EC_KEY(pkey)) {
		goto end;
	}

	ecc_key = EVP_PKEY_get1_EC_KEY((EVP_PKEY*)pkey);
	if (!ecc_key) {
		WBD_ERROR("Failed EVP_PKEY_get1_EC_KEY\n");
		goto end;
	}

	EC_KEY_set_conv_form(ecc_key, POINT_CONVERSION_UNCOMPRESSED);

	/* Get the length */
	enc_pub_len = i2o_ECPublicKey(ecc_key, NULL);
	if (enc_pub_len <= 0) {
		WBD_ERROR("Failed to determine public key encoding length\n");
		goto end;
	}

	/* Allocate memory for public key */
	pub_key_buf = (uint8*)wbd_malloc(enc_pub_len, NULL);
	if (!pub_key_buf) {
		goto end;
	}

	/* Now get the public key */
	buf = pub_key_buf;
	res = i2o_ECPublicKey(ecc_key, &buf);
	if (res != enc_pub_len) {
		WBD_ERROR("Failed to encode public key (res=%d/%d)\n", res, enc_pub_len);
		goto end;
	}

#endif /* OPENSSL_VERSION_NUMBER >= 0x30000000L */

	/* Remove 0x04 prefix */
	buf = pub_key_buf;
	memmove(buf, (buf + 1), (enc_pub_len - 1));
	enc_pub_len--;

	*out_len = (uint32)enc_pub_len;
	ret = WBDE_OK;

end:
	EVP_PKEY_free(pkey);

	if ((ret != WBDE_OK) && pub_key_buf) {
		free(pub_key_buf);
		pub_key_buf = NULL;
	}

	return pub_key_buf;
}

/* Get public key in SubjectPublicKeyInfo format from public key points */
static uint8*
wbd_get_public_key_from_public_buf_points(uint8 *buf_x, uint8 *buf_y, uint32 point_len,
	int *out_pub_len)
{
	uint8 *pub = NULL;
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
	uint8 *pub_key_buf = NULL;
	OSSL_PARAM params[3];
	EVP_PKEY_CTX *ctx = NULL;
	OSSL_ENCODER_CTX *enc_ctx = NULL;
	EVP_PKEY *pkey = NULL;
	EVP_PKEY *copy = NULL;
	size_t pub_len = 0;

	/* Allocate memory for public key */
	pub_key_buf = (uint8*)wbd_malloc(((point_len * 2) + 1), NULL);
	if (!pub_key_buf) {
		goto end;
	}

	pub_key_buf[0] = 0x04; /* uncompressed */
	memcpy((pub_key_buf + 1), buf_x, point_len);
	memcpy((pub_key_buf + 1 + point_len), buf_y, point_len);

	params[0] = OSSL_PARAM_construct_utf8_string(OSSL_PKEY_PARAM_GROUP_NAME, "prime256v1", 0);
	params[1] = OSSL_PARAM_construct_octet_string(OSSL_PKEY_PARAM_PUB_KEY, pub_key_buf,
		((point_len * 2) + 1));
	params[2] = OSSL_PARAM_construct_end();

	/* Get EVP_PKEY context */
	ctx = EVP_PKEY_CTX_new_from_name(NULL, "EC", NULL);
	if (!ctx) {
		WBD_ERROR("Failed EVP_PKEY_CTX_new_from_name : %s\n",
			ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}

	/* initializes a public key algorithm context for creating a key */
	if (EVP_PKEY_fromdata_init(ctx) <= 0) {
		WBD_ERROR("Failed EVP_PKEY_fromdata_init : %s\n",
			ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}

	/* create the structure to store a key */
	if (EVP_PKEY_fromdata(ctx, &pkey, EVP_PKEY_PUBLIC_KEY, params) <= 0) {
		WBD_ERROR("Failed EVP_PKEY_fromdata %s\n", ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}

	/* If the pkey's format is not compressed. Get the compressed form */
	if (EVP_PKEY_get_ec_point_conv_form(pkey) != POINT_CONVERSION_COMPRESSED) {
		copy = EVP_PKEY_dup(pkey);
		if (!copy) {
			WBD_ERROR("Failed EVP_PKEY_dup : %s\n",
				ERR_error_string(ERR_get_error(), NULL));
			goto end;
		}

		if (EVP_PKEY_set_utf8_string_param(copy, OSSL_PKEY_PARAM_EC_POINT_CONVERSION_FORMAT,
			OSSL_PKEY_EC_POINT_CONVERSION_FORMAT_COMPRESSED) != 1) {
			WBD_ERROR("Failed to set compressed format : %s\n",
				ERR_error_string(ERR_get_error(), NULL));
			goto end;
		}
		pkey = copy;
	}

	/* Create OSSL_ENCODER_CTX context */
	enc_ctx = OSSL_ENCODER_CTX_new_for_pkey(pkey, (OSSL_KEYMGMT_SELECT_ALL_PARAMETERS |
		OSSL_KEYMGMT_SELECT_PUBLIC_KEY), "DER", "SubjectPublicKeyInfo", NULL);
	if (!enc_ctx) {
		WBD_ERROR("Failed OSSL_ENCODER_CTX_new_for_pkey: %s\n",
			ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}

	/* Get public key */
	if (OSSL_ENCODER_to_data(enc_ctx, &pub, &pub_len) != 1) {
		WBD_ERROR("Failed to encode SubjectPublicKeyInfo: %s\n",
			ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}

#else /* OPENSSL_VERSION_NUMBER >= 0x30000000L */
	BN_CTX *bn_ctx = NULL;
	EC_GROUP *ec_group = NULL;
	BIGNUM *bn_x = NULL, *bn_y = NULL;
	EC_POINT *ec_point = NULL;
	EC_KEY *ecc_key = NULL;
	EVP_PKEY *pkey = NULL;
	int pub_len;

	if (!buf_x || !buf_y) {
		goto end;
	}

	bn_ctx = BN_CTX_new();
	if (!bn_ctx) {
		goto end;
	}

	ec_group = EC_GROUP_new_by_curve_name(NID_X9_62_prime256v1);
	if (!ec_group) {
		goto end;
	}

	bn_x = BN_bin2bn(buf_x, point_len, NULL);
	bn_y = BN_bin2bn(buf_y, point_len, NULL);
	ec_point = EC_POINT_new(ec_group);
	if (!bn_x || !bn_y || !ec_point) {
		goto end;
	}

	if (!EC_POINT_set_affine_coordinates_GFp(ec_group, ec_point, bn_x, bn_y, bn_ctx)) {
		WBD_ERROR("EC_POINT_set_affine_coordinates_GFp failed. %s\n",
			ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}

	if (!EC_POINT_is_on_curve(ec_group, ec_point, bn_ctx)) {
		WBD_ERROR("Public key is not in curve\n");
		goto end;
	}
	if (EC_POINT_is_at_infinity(ec_group, ec_point)) {
		WBD_ERROR("Invalid point\n");
		goto end;
	}

	ecc_key = EC_KEY_new();
	if (!ecc_key) {
		WBD_ERROR("EC_KEY_new failed\n");
		goto end;
	}

	if (EC_KEY_set_group(ecc_key, ec_group) != 1) {
		WBD_ERROR("EC_KEY_set_group failed. %s\n", ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}

	if (EC_KEY_set_public_key(ecc_key, ec_point) != 1) {
		WBD_ERROR("EC_KEY_set_public_key Failed. %s\n",
			ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}

	EC_KEY_set_asn1_flag(ecc_key, OPENSSL_EC_NAMED_CURVE);

	pkey = EVP_PKEY_new();
	if (!pkey) {
		WBD_ERROR("EVP_PKEY_new failed\n");
		goto end;
	}

	if (EVP_PKEY_assign_EC_KEY(pkey, ecc_key) != 1) {
		WBD_ERROR("EVP_PKEY_assign_EC_KEY Failed\n");
		goto end;
	}

	EC_KEY_set_conv_form(ecc_key, POINT_CONVERSION_COMPRESSED);

	/* encode pkey structure using SubjectPublicKeyInfo format */
	pub_len = i2d_PUBKEY((EVP_PKEY*)pkey, &pub);
	if (pub_len <= 0) {
		WBD_ERROR("i2d_PUBKEY() failed. %s\n",
			ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}

#endif /* OPENSSL_VERSION_NUMBER >= 0x30000000L */

	if (out_pub_len) {
		*out_pub_len = (int)pub_len;
	}

end:
#if OPENSSL_VERSION_NUMBER >= 0x30000000L

	EVP_PKEY_CTX_free(ctx);
	OSSL_ENCODER_CTX_free(enc_ctx);
	EVP_PKEY_free(copy);
	if (pub_key_buf) {
		free(pub_key_buf);
	}

#else /* OPENSSL_VERSION_NUMBER >= 0x30000000L */

	EC_KEY_free(ecc_key);
	EC_POINT_free(ec_point);
	BN_free(bn_x);
	BN_free(bn_y);
	EC_GROUP_free(ec_group);
	BN_CTX_free(bn_ctx);

#endif /* OPENSSL_VERSION_NUMBER >= 0x30000000L */

	return pub;
}

/* Get hex public key in SubjectPublicKeyInfo format from public key points */
int wbd_get_hex_public_key_from_public_buf_points(uint8 *buf_x, uint8 *buf_y, uint32 point_len,
	char *key, uint32 key_size)
{
	int ret = -1;
	int pub_len = 0;
	uint8 *der = NULL;

	der = wbd_get_public_key_from_public_buf_points(buf_x, buf_y, point_len, &pub_len);
	if (der == NULL) {
		WBD_ERROR("Failed to get public key\n");
		goto end;
	}

	i5_dm_bytes_to_hex(der, pub_len, (uint8*)key, key_size);
	ret = WBDE_OK;

end:
	OPENSSL_free(der);
	return ret;
}

/* Get Attribute from DPP frame body */
const uint8*
wbd_get_dpp_frame_attr(uint8 *buf, const uint32 len, uint16 attr_id, uint16 *ret_len)
{
	uint8 *pos = buf, *end = buf + len;
	i5_dpp_attribute_t *pdpp_attr_hdr;

	while ((end - pos) >= sizeof(i5_dpp_attribute_t)) {

		pdpp_attr_hdr = (i5_dpp_attribute_t*)pos;
		pos += sizeof(i5_dpp_attribute_t);

		if (pdpp_attr_hdr->length > (end - pos)) {
			return NULL;
		}

		if (pdpp_attr_hdr->id == attr_id) {
			*ret_len = pdpp_attr_hdr->length;
			return pos;
		}
		pos += pdpp_attr_hdr->length;
	}

	return NULL;
}

/* Get Net access key(Public key of enrollee) from peer discovery which has have DPP connector */
int
wbd_get_dpp_netaccess_key_from_peer_discovery(const uint8 *frame, const uint16 frame_length,
	char *dpp_netaccess_key, uint32 dpp_netaccess_key_sz)
{
	int ret = -1;
	uint8 *buf, *connector;
	uint16 len, connector_len;
	const char *pos, *end;
	size_t payload_len;
	char *payload = NULL;

	buf = (uint8*)frame;
	len = frame_length;

	/* Move the pointer to where the DPP attribute starts */
	buf += WBD_DPP_PUB_AF_HDR_LEN;
	len -= WBD_DPP_PUB_AF_HDR_LEN;

	/* Get the DPP connector attribute from frame */
	connector = (uint8*)wbd_get_dpp_frame_attr(buf, len, I5_DPP_ATTR_CONNECTOR,
		&connector_len);
	if (!connector) {
		WBD_ERROR("DPP: Peer did not include its Connector\n");
		goto end;
	}

	/* In the connector first will be header(which is group object) */
	pos = (const char*)connector;
	end = strchr(pos, '.');
	if (!end) {
		WBD_ERROR("DPP: Missing dot(1) in signedConnector\n");
		goto end;
	}

	/* Next will be net access key */
	pos = end + 1;
	end = strchr(pos, '.');
	if (!end) {
		WBD_ERROR("DPP: Missing dot(2) in signedConnector\n");
		goto end;
	}

	payload = wbd_base64_url_dec(pos, end - pos, &payload_len);
	if (!payload) {
		WBD_ERROR("DPP: Failed to base64url decode signedConnector JWS Payload\n");
		goto end;
	}

	ret = wbd_json_get_netaccesskey(payload, dpp_netaccess_key, dpp_netaccess_key_sz);

end:
	if (payload) {
		free(payload);
	}
	return ret;
}

/* This is to get the DPP connector prefix which will have map BSS name + neighbor AL MAC address.
 * For ex : fh_02904C3241DF_
 */
char*
wbd_get_dpp_connector_prefix(unsigned char *al_mac, char *prefix, char *connector_prefix,
	uint32 connector_prefix_sz)
{
	char str_mac[WBD_STR_MAC_LEN+1] = {0};

	/* Convert AL MAC to string without ':' */
	snprintf(str_mac, sizeof(str_mac), I5_MAC_FMT, I5_MAC_PRM(al_mac));

	snprintf(connector_prefix, connector_prefix_sz, "%s%s_", prefix, str_mac);

	return prefix;
}

/* Inform Standalone Hostapd/Supplicant to Start/Stop Controller (TCP Server) */
void
wbd_hapd_supp_start_stop_controller(bool start, wbd_hs_ctrl_t *hs_ctrl,
	int tcp_port, char *role)
{
	char cmd[WBD_MAX_BUF_512] = {0};

	if (start) {
		snprintf(cmd, sizeof(cmd), "DPP_CONTROLLER_START tcp_port=%d role=%s",
			tcp_port, role);
	} else {
		snprintf(cmd, sizeof(cmd), "DPP_CONTROLLER_STOP tcp_port=%d",
			tcp_port);
	}
	WBD_INFO("%s\n", cmd);
	wbd_send_wpa_ctrl_command(hs_ctrl, cmd, strlen(cmd));
}

/* Check if the DPP connector, Csign and Net access key's are set or not.
 * Note: Prefix should be without "_"
 */
int
wbd_hapd_is_dpp_nvrams_set(char *prefix, unsigned char *al_mac)
{
	char con_nvname[WBD_MAX_BUF_512] = {0};

	if (al_mac) {
		wbd_get_dpp_connector_prefix(al_mac, prefix, con_nvname, sizeof(con_nvname));
		if (strlen(blanket_nvram_prefix_safe_get(con_nvname, NVRAM_DPP_CONNECTOR)) == 0) {
			WBD_INFO("%s%s not set\n", con_nvname, NVRAM_DPP_CONNECTOR);
			return 0;
		}
	} else {
		if (strlen(blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_CONNECTOR)) == 0) {
			WBD_INFO("%s%s not set\n", prefix, NVRAM_DPP_CONNECTOR);
			return 0;
		}
	}

	if (strlen(blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_CSIGN)) == 0) {
		WBD_INFO("%s%s not set\n", prefix, NVRAM_DPP_CSIGN);
		return 0;
	}

	if (strlen(blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_NETACCESS_KEY)) == 0) {
		WBD_INFO("%s%s not set\n", prefix, NVRAM_DPP_NETACCESS_KEY);
		return 0;
	}

	return 1;
}

/* Unset DPP Connector, CSign, NetAccessKey, PPKey NVRAMs */
void
wbd_unset_dpp_nvrams(char *prefix)
{
	blanket_nvram_prefix_unset(prefix, NVRAM_DPP_CONNECTOR);
	WBD_INFO("nvram unset %s%s\n", prefix, NVRAM_DPP_CONNECTOR);
	blanket_nvram_prefix_unset(prefix, NVRAM_DPP_CSIGN);
	WBD_INFO("nvram unset %s%s\n", prefix, NVRAM_DPP_CSIGN);
	blanket_nvram_prefix_unset(prefix, NVRAM_DPP_NETACCESS_KEY);
	WBD_INFO("nvram unset %s%s\n", prefix, NVRAM_DPP_NETACCESS_KEY);
	blanket_nvram_prefix_unset(prefix, NVRAM_DPP_PP_KEY);
	WBD_INFO("nvram unset %s%s\n", prefix, NVRAM_DPP_PP_KEY);
}

/* Use OpenSSL API to Fetch Public Key Hash & Public Key */
static int
wbd_openssl_digest_vector(const EVP_MD *type, size_t num_elem,
	const uint8 *addr[], const size_t *len, uint8 *mac)
{
	int ret = WBDE_INV_ARG;
	EVP_MD_CTX *ctx = NULL;
	size_t i;
	unsigned int mac_len;

	ctx = EVP_MD_CTX_new();
	if (!ctx) {
		goto end;
	}
	if (!EVP_DigestInit_ex(ctx, type, NULL)) {
		WBD_ERROR("EVP_DigestInit_ex failed: %s",
			ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}
	for (i = 0; i < num_elem; i++) {
		if (!EVP_DigestUpdate(ctx, addr[i], len[i])) {
			WBD_ERROR("EVP_DigestUpdate failed: %s",
				ERR_error_string(ERR_get_error(), NULL));
			goto end;
		}
	}
	if (!EVP_DigestFinal(ctx, mac, &mac_len)) {
		WBD_ERROR("EVP_DigestFinal failed: %s",
			ERR_error_string(ERR_get_error(), NULL));
		goto end;
	}

	ret = WBDE_OK;

end:
	if (ctx) {
		EVP_MD_CTX_free(ctx);
	}
	return ret;
}

/* Use OpenSSL API to Fetch Public Key Hash & Public Key */
int
wbd_sha256_vector(size_t num_elem, const uint8 *addr[], const size_t *len, uint8 *mac)
{
	return wbd_openssl_digest_vector(EVP_sha256(), num_elem, addr, len, mac);
}

/* Fetch Public Key Hash & Public Key Hash Chirp from Public Key */
static int
wbd_dpp_bi_pubkey_hash(const uint8 *data, size_t data_len,
	uint8 *pubkey_hash, uint8 *pubkey_hash_chirp)
{
	int ret = WBDE_INV_ARG;
	const uint8 *addr[2];
	size_t len[2];

	addr[0] = data;
	len[0] = data_len;
	if (wbd_sha256_vector(1, addr, len, pubkey_hash) < 0) {
		goto end;
	}
	if (WBD_MSGLEVL_DEBUG_ENAB) {
		prhex("DPP: Public key hash", pubkey_hash, WBD_SHA256_MAC_LEN);
	}

	addr[0] = (const uint8 *) "chirp";
	len[0] = 5;
	addr[1] = data;
	len[1] = data_len;
	if (wbd_sha256_vector(2, addr, len, pubkey_hash_chirp) < 0) {
		goto end;
	}
	if (WBD_MSGLEVL_DEBUG_ENAB) {
		prhex("DPP: Public key hash (chirp)", pubkey_hash_chirp, WBD_SHA256_MAC_LEN);
	}

	ret = WBDE_OK;
end:
	return ret;
}

/* Parse Subject Public Key */
static int
wbd_dpp_get_subject_public_key(const uint8 *data, size_t data_len,
	uint8 *pubkey_hash, uint8 *pubkey_hash_chirp)
{
	int ret = WBDE_INV_ARG;

	ret = wbd_dpp_bi_pubkey_hash(data, data_len,
		pubkey_hash, pubkey_hash_chirp);
	WBD_ASSERT_MSG("Failed to hash public key");

end:
	return ret;
}

/* Parse Public Key */
static int
wbd_dpp_parse_uri_pk(const char *pk,
	uint8 *pubkey_hash, uint8 *pubkey_hash_chirp)
{
	int ret = WBDE_INV_ARG;
	uint8 *data = NULL;
	size_t data_len;
	const char *end;

	end = strchr(pk, ';');
	if (!end) {
		goto end;
	}

	data = (uint8 *)wbd_base64_dec(pk, end - pk, &data_len);
	if (!data) {
		WBD_ERROR("Invalid base64 encoding on URI public-key\n");
		goto end;
	}

	if (WBD_MSGLEVL_DEBUG_ENAB) {
		prhex("Base64 decoded URI public-key", data, data_len);
	}

	ret = wbd_dpp_get_subject_public_key(data, data_len,
		pubkey_hash, pubkey_hash_chirp);
end:
	if (data) {
		free(data);
	}
	return ret;
}

/* Parse DPP QR Code URI and Fetch Public Key Hash & Public Key Hash Chirp */
int
wbd_dpp_parse_uri(const char *uri, uint8 *pubkey_hash, uint8 *pubkey_hash_chirp)
{
	int ret = WBDE_INV_ARG;
	const char *pos = uri;
	const char *end;
	const char *pk = NULL;

	if (strncmp(pos, "DPP:", 4) != 0) {
		WBD_ERROR("Not a DPP URI");
		goto end;
	}
	pos += 4;

	for (;;) {
		end = strchr(pos, ';');
		if (!end) {
			break;
		}

		if (end == pos) {
			/* Handle terminating ";;" and ignore unexpected ";" */
			pos++;
			continue;
		}

		if (pos[0] == 'K' && pos[1] == ':' && !pk) {
			pk = pos + 2;
			break;
		}
		pos = end + 1;
	}

	if (!pk) {
		WBD_ERROR("URI missing public-key");
		goto end;
	}

	ret = wbd_dpp_parse_uri_pk(pk, pubkey_hash, pubkey_hash_chirp);
end:
	return ret;
}

/* Generate Presence Announcement Frame from Public Key Hash Chirp */
int
wbd_create_presence_announcement(uint8 **presence_announcement,
	uint8 *pkhash_chirp, int pkhash_chirp_len)
{
	int ret = WBDE_OK, presence_announcement_len = 0;
	uint8 *ptr_attributes = NULL;
	wbd_dpp_pub_act_frame_t *act_frame_header = NULL;
	WBD_ENTER();

	/* Start Filling Presence Announcement Frame */
	presence_announcement_len = (WBD_DPP_PRESENCE_ANNOUNCE_HASH_OFFSET + pkhash_chirp_len);
	(*presence_announcement) = (uint8*)wbd_malloc(presence_announcement_len, &ret);
	WBD_ASSERT_MSG("%s of %u bytes to save own chirp\n",
		wbderrorstr(ret), presence_announcement_len);

	/* Fill DPP Action Frame Header */
	act_frame_header = (wbd_dpp_pub_act_frame_t *)(*presence_announcement);
	act_frame_header->action = DOT11_PUB_ACTION_VENDOR_SPEC;
	memcpy(act_frame_header->oui, WFA_OUI, WFA_OUI_LEN);
	act_frame_header->oui_type = WBD_DPP_PUB_AF_ACTION_OUI_TYPE;
	act_frame_header->crypto_suite = WBD_DPP_PUB_AF_CRYPTO_SUITE;
	act_frame_header->dpp_frame_type = I5_DPP_PUB_AF_PRESENCE_ANNOUNCEMENT;

	/* Fill DPP Action Frame 1 Attribute : DPP Responder Bootstrapping Key Hash Attribute */
	ptr_attributes = &act_frame_header->attributes[0];
	/* DPP Attribute ID: DPP Responder Bootstrapping Key Hash (0x1002) */
	htol16_ua_store(I5_DPP_ATTR_R_BOOTSTRAP_KEY_HASH, ptr_attributes);
	ptr_attributes += 2;
	/* DPP Attribute Len: 32 */
	htol16_ua_store(pkhash_chirp_len, ptr_attributes);
	ptr_attributes += 2;
	/* DPP Attribute Value: */
	memcpy(ptr_attributes, pkhash_chirp, pkhash_chirp_len);

	if (WBD_MSGLEVL_DEBUG_ENAB) {
		prhex("Agent Build Presence Announcement using Public Key Hash Chirp",
			*presence_announcement, presence_announcement_len);
	}
end:
	WBD_EXIT();
	return ret;
}

/* Generate QR Code using DPP Private Key & Fetch DPP QR Code URI */
int
wbd_hapd_supp_bootstrap_gen_and_get_uri(wbd_hs_ctrl_t *hs_ctrl,
	char *out_uri, int out_uri_size)
{
	int ret = WBDE_INV_ARG, peer_idx = 1, out_uri_len = 0;
	char cmd[WBD_MAX_BUF_2048] = {0};
	WBD_ENTER();

	WBD_ASSERT_ARG(out_uri, WBDE_INV_ARG);
	WBD_ASSERT_ARG(out_uri_size, WBDE_INV_ARG);

	/* Generate QR code DPP bootstrap information using DPP Private Key */
	bzero(cmd, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "DPP_BOOTSTRAP_GEN type=qrcode key=%s",
		blanket_nvram_safe_get(NVRAM_MAP_DPP_PRIV_KEY));
	WBD_INFO("%s\n", cmd);
	wbd_send_wpa_ctrl_command(hs_ctrl, cmd, strlen(cmd));
	peer_idx = strtoul(hs_ctrl->reply_buf, NULL, 0);

	/* Fetch DPP QR Code URI */
	bzero(cmd, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "DPP_BOOTSTRAP_GET_URI %d", peer_idx);
	WBD_INFO("%s\n", cmd);
	wbd_send_wpa_ctrl_command(hs_ctrl, cmd, strlen(cmd));
	blanket_nvram_prefix_set(NULL, NVRAM_MAP_DPP_QRCODE, hs_ctrl->reply_buf);
	WBD_INFO("BOOTSTRAP[%d]'s URI: %s\n", peer_idx, hs_ctrl->reply_buf);

	/* Copy DPP QR Code URI to Out Buffer */
	out_uri_len = strlen(hs_ctrl->reply_buf);
	out_uri_len = (out_uri_len < out_uri_size) ? out_uri_len : out_uri_size;
	bzero(out_uri, out_uri_size);
	memcpy(out_uri, hs_ctrl->reply_buf, out_uri_len);
	ret = (strlen(out_uri) > 0) ? WBDE_OK : WBDE_INV_ARG;

end:
	WBD_EXIT();
	return ret;
}

/* Generate Bootstrap for Standalone Supplicant and Save Own Chirp */
int
wbd_supp_bootstrap_gen_and_save_own_chirp(wbd_hs_ctrl_t *hs_ctrl)
{
	int ret = WBDE_OK, pkhash_chirp_len = 0;
	uint8 pkhash[WBD_SHA256_MAC_LEN] = {0}, *pkhash_chirp = NULL;
	char map_dpp_qrcode[WBD_HAPD_SUPP_MAX_REPLY_LEN];
	i5_dm_network_topology_type *i5_topology = ieee1905_get_datamodel();
	WBD_ENTER();

	WBD_ASSERT_ARG(hs_ctrl->wpa_ctrl_handle, WBDE_INV_ARG);

	/* Generate QR Code using DPP Private Key & Fetch DPP QR Code URI */
	ret = wbd_hapd_supp_bootstrap_gen_and_get_uri(hs_ctrl,
		map_dpp_qrcode, sizeof(map_dpp_qrcode));
	WBD_ASSERT();

	/* Allocate for Public Key Hash Chirp */
	pkhash_chirp_len = WBD_SHA256_MAC_LEN;
	pkhash_chirp = (uint8*)wbd_malloc(pkhash_chirp_len, &ret);
	WBD_ASSERT_MSG("%s of %u bytes to save own chirp\n",
		wbderrorstr(ret), pkhash_chirp_len);

	/* Parse DPP QR Code URI and Fetch Public Key Hash Chirp */
	ret = wbd_dpp_parse_uri(map_dpp_qrcode, pkhash, pkhash_chirp);
	WBD_ASSERT();

	/* Cleanup Old Hash, if any */
	if (i5_topology->own_dpp_chirp.hash) {
		free(i5_topology->own_dpp_chirp.hash);
	}
	bzero(&i5_topology->own_dpp_chirp, sizeof(i5_topology->own_dpp_chirp));
	/* Enrollee MAC Address present bit to zero */
	/* Hash Validity Bit field to one */
	i5_topology->own_dpp_chirp.flags |= I5_DPP_CHIRP_FLAGS_HASH_VALIDITY_ESTABLISH;
	i5_topology->own_dpp_chirp.hash_len = pkhash_chirp_len;
	i5_topology->own_dpp_chirp.hash = pkhash_chirp;
	if (WBD_MSGLEVL_DEBUG_ENAB) {
		prhex("Agent's Own DPP Public Key Hash Chirp",
			i5_topology->own_dpp_chirp.hash, i5_topology->own_dpp_chirp.hash_len);
	}
end:
	if ((ret != WBDE_OK) && pkhash_chirp) {
		free(pkhash_chirp);
	}
	WBD_EXIT();
	return ret;
}

/* Fetch Public Key Hash from Public Key */
static int
wbd_get_pubkey_hash(const uint8 *data, size_t data_len,
	uint8 *pubkey_hash)
{
	int ret = WBDE_INV_ARG;
	const uint8 *addr[2];
	size_t len[2];

	addr[0] = data;
	len[0] = data_len;
	if (wbd_sha256_vector(1, addr, len, pubkey_hash) < 0) {
		goto end;
	}
	if (WBD_MSGLEVL_DEBUG_ENAB) {
		prhex("DPP: Public key hash", pubkey_hash, WBD_SHA256_MAC_LEN);
	}

	ret = WBDE_OK;
end:
	return ret;
}

/* Set map_ctrl_pkhash NVRAM from the csign key. csign is the configurators public key. */
int
wbd_dpp_set_controller_pkhash_nvram(char *dpp_csign, size_t hex_len)
{
	int ret = WBDE_INV_ARG;
	uint32 frame_length;
	uint8 *frame = NULL;
	uint8 pubkey_hash[WBD_SHA256_MAC_LEN] = {0};
	uint8 *hex_str = NULL;
	WBD_ENTER();

	frame_length = hex_len / 2;
	frame = (uint8*)wbd_malloc(frame_length, NULL);
	if (frame == NULL) {
		goto end;
	}

	hex_to_bytes(frame, frame_length, (uint8*)dpp_csign, hex_len);
	ret = wbd_get_pubkey_hash(frame, frame_length, pubkey_hash);
	WBD_ASSERT_MSG("Failed to get public key hash");

	if (WBD_MSGLEVL_DEBUG_ENAB) {
		prhex("DPP: Public key hash:", pubkey_hash, sizeof(pubkey_hash));
	}

	hex_str = wbd_get_hex_strbuff_from_bytes(pubkey_hash, sizeof(pubkey_hash), &ret);
	WBD_ASSERT();
	blanket_nvram_prefix_set(WBD_HS_MAP_CONTROLLER_PREFIX, "pkhash", (char *)hex_str);
	ret = WBDE_OK;

end:
	if (frame) {
		free(frame);
	}
	if (hex_str) {
		free(hex_str);
	}
	WBD_EXIT();
	return ret;
}

/* Timer callback for Master/Slave to Check for a Quitting STA,
 * If Quit STA is NOT found in SmartMesh Network, Send an AppEvent
 */
static void
wbd_quit_sta_timeout(bcm_usched_handle *hdl, void *arg)
{
	int ret = WBDE_OK, app_evt;
	quit_sta_item_t *quit_sta_item = NULL;
	struct ether_addr *sta_mac = NULL;
	i5_dm_clients_type *i5_sta = NULL;
	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(arg, WBDE_INV_ARG);
	quit_sta_item = (quit_sta_item_t *)arg;
	sta_mac = &quit_sta_item->mac;
	app_evt = quit_sta_item->app_evt;

	WBD_DEBUG("Quit STA Timer Callback for STA MAC["MACF"]\n",
		ETHERP_TO_MACF(sta_mac));

	/* Find STA in Topology, Check if STA has really Quitted or not */
	i5_sta = wbd_ds_find_sta_in_topology((unsigned char *)sta_mac, &ret);
	WBD_DEBUG("STA["MACF"] has %sQuitted from SmartMesh.\n",
		ETHERP_TO_MACF(sta_mac), i5_sta ? "not " : "");
	if (i5_sta) {
		goto end;
	}

	/* If STA has really Quitted from SmartMesh, Send an AppEvent */
#ifdef BCM_APPEVENTD
	wbd_appeventd_client_status_changed(app_evt, sta_mac, MAP_CLIENT_REMOVED);
#endif	/* BCM_APPEVENTD */

end:
	if (quit_sta_item) {
		free(quit_sta_item);
		quit_sta_item = NULL;
	}
	WBD_EXIT();
}

/* Create Quit STA Timer for this STA */
quit_sta_item_t*
wbd_create_quit_sta_timer(wbd_info_t *info, struct ether_addr *sta_mac,
	int in_app_evt, int *error)
{
	int ret = WBDE_OK;
	quit_sta_item_t *quit_sta_item = NULL;
	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(info, WBDE_INV_ARG);
	WBD_ASSERT_ARG(sta_mac, WBDE_INV_ARG);
	WBD_ASSERT_NULLMAC(sta_mac, "Quit STA item");

	/* Allocate & Fill Quit STA item structure */
	quit_sta_item = (quit_sta_item_t*)wbd_malloc(sizeof(*quit_sta_item), &ret);
	WBD_ASSERT_MSG("%s for Quit STA item\n", wbderrorstr(ret));
	eacopy(sta_mac, &quit_sta_item->mac);
	quit_sta_item->app_evt = in_app_evt;

	/* Create Quit Check Timer for this STA */
	ret = wbd_add_timers(info->hdl, quit_sta_item,
		WBD_SEC_MICROSEC(info->max.tm_quit_sta),
		wbd_quit_sta_timeout, 0);
	if (ret != WBDE_OK) {
		WBD_WARNING("Timeout[%d] STA MAC["MACF"] "
			"Failed to create Quit STA add timer: %d\n",
			info->max.tm_quit_sta, ETHERP_TO_MACF(sta_mac), ret);
		goto end;
	}
	WBD_DEBUG("Timeout[%d] STA MAC["MACF"] "
		"Successfully created Quit STA timer\n",
		info->max.tm_quit_sta, ETHERP_TO_MACF(sta_mac));
end:
	if (error) {
		*error = ret;
	}
	if ((ret != WBDE_OK) && quit_sta_item) {
		free(quit_sta_item);
		quit_sta_item = NULL;
	}
	WBD_EXIT();
	return quit_sta_item;
}

/* Create control interface for interface specific haostapd */
int
wbd_create_wpa_hapd_control_handle(wbd_info_t *info, wbd_hapd_ctrl_t *hapd_ctrl,
	bcm_usched_fdscbfn *cbfn)
{
	int ret = -1;
	WBD_ENTER();

	/* Open a control interface to hostapd to receive events */
	hapd_ctrl->wpa_ctrl_handle = wpa_ctrl_open(hapd_ctrl->wpa_ctrl_dir);
	if (!hapd_ctrl->wpa_ctrl_handle) {
		WBD_ERROR("HOSTAPD: Failed to open connection to %s for events\n",
			hapd_ctrl->wpa_ctrl_dir);
		goto end;
	}

	/* If cbfn is provided, setup event monitoring */
	if (cbfn != NULL) {
		/* Register as an event monitor for the control interface */
		if ((ret = wpa_ctrl_attach(hapd_ctrl->wpa_ctrl_handle))) {
			WBD_ERROR("HOSTAPD: Failed to attach to %s ret %d\n",
				hapd_ctrl->wpa_ctrl_dir, ret);
			wpa_ctrl_close(hapd_ctrl->wpa_ctrl_handle);
			hapd_ctrl->wpa_ctrl_handle = NULL;
			goto end;
		}

		/* Get file descriptor used by the control interface */
		hapd_ctrl->wpa_ctrl_fd = wpa_ctrl_get_fd(hapd_ctrl->wpa_ctrl_handle);
		ret = wbd_add_fd_to_schedule(info->hdl, hapd_ctrl->wpa_ctrl_fd,
			hapd_ctrl, cbfn);
		if (ret) {
			WBD_ERROR("HOSTAPD: Failed to add fd %d of %s to schedule\n",
				hapd_ctrl->wpa_ctrl_fd,
				hapd_ctrl->wpa_ctrl_dir);
			wpa_ctrl_detach(hapd_ctrl->wpa_ctrl_handle);
			wpa_ctrl_close(hapd_ctrl->wpa_ctrl_handle);
			hapd_ctrl->wpa_ctrl_handle = NULL;
			goto end;
		}
		WBD_INFO("HOSTAPD: Control interface %s created successfully with events\n",
			hapd_ctrl->wpa_ctrl_dir);
	} else {
		/* Command-only mode: no event registration */
		hapd_ctrl->wpa_ctrl_fd = -1; /* Mark as invalid for cleanup */
		WBD_INFO("HOSTAPD: Control interface %s created for commands only\n",
			hapd_ctrl->wpa_ctrl_dir);
	}

	ret = WBDE_OK;

end:
	WBD_EXIT();
	return ret;
}

/* Cleanup Hostapd/Supplicant's control interface */
void
wbd_info_cleanup_hapd_wpa_ctrl(wbd_info_t *info, wbd_hapd_ctrl_t *hapd_ctrl)
{
	/* Cleanup Hostapd's control interface */
	if (hapd_ctrl->wpa_ctrl_handle != NULL) {
		/* Only cleanup scheduler if fd was registered for events */
		if (hapd_ctrl->wpa_ctrl_fd > 0) {
			bcm_usched_remove_fd_schedule(info->hdl, hapd_ctrl->wpa_ctrl_fd);
			wpa_ctrl_detach(hapd_ctrl->wpa_ctrl_handle);
		}
		/* Always close the control handle */
		wpa_ctrl_close(hapd_ctrl->wpa_ctrl_handle);
		hapd_ctrl->wpa_ctrl_handle = NULL;
	}
}

/* ======================================================================================== */
/* Shared NVRAM Parameter Arrays - Common between Master and Slave */
/* ======================================================================================== */

/* List of common NVRAMs to be sent from controller to agents
 * Moved from wbd_master_com_hdlr.c for consistency between master and slave
 */
nvram_list_t nvram_params[] = {
	{WBD_NVRAM_MCHAN_BAND_FLAG, WBD_NVRAM_FLAG_VALINT, WBD_DEF_MCHAN_BAND_FLAG},
	{WBD_NVRAM_MCHAN_SLAVE, WBD_NVRAM_FLAG_VALINT, WBD_DEF_MCHAN_SLAVE},
	{WBD_NVRAM_TM_SLV_WD_TARGET_BSS, WBD_NVRAM_FLAG_VALINT, WBD_TM_SLV_WD_TARGET_BSS},
	{NVRAM_MAP_NO_MULTIHOP, WBD_NVRAM_FLAG_STR, 0},
	{NVRAM_MAP_2G_BSTA_BS_RSSI_THLD, WBD_NVRAM_FLAG_VALINT, WBD_DEF_2G_BSTA_BS_RSSI_THLD},
};

const int nvram_params_count = sizeof(nvram_params) / sizeof(nvram_params[0]);

/* List of SSID NVRAMs (MAP BSS Names) to be sent from controller to agents
 * NVRAMs are sent with Radio MAC and SSID. In agent, set NVRAM for SSID and radio combination.
 * NVRAMs needs to be defined based on the MAP BSS Names.
 * Consider Multi-NVRAM with (%d) present, if NVRAM with (%d) present, e.g. dummy_%d
 * Find and Forward List of NVRAMs as : nvram set fh_dummy_1="value1"
 *                                      nvram set fh_dummy_2="value2"
 * Moved from wbd_master_com_hdlr.c for consistency between master and slave
 */
nvram_list_t ssid_nvram_params[] = {
	{NVRAM_QOSMGMT_ENABLE, WBD_NVRAM_FLAG_VALINT, 0},
	{NVRAM_QOSMAPIE, WBD_NVRAM_FLAG_STR, 0},
	{NVRAM_DSCP_POLICY, WBD_NVRAM_FLAG_STR, 0},
};

const int ssid_nvram_params_count = sizeof(ssid_nvram_params) / sizeof(ssid_nvram_params[0]);

/* ======================================================================================== */
/* NVRAM Security Policy Implementation */
/* ======================================================================================== */

/* Security policy now dynamically uses shared parameter arrays
 * wbd_is_nvram_key_allowed_for_remote_config() directly checks nvram_params[] and
 * ssid_nvram_params[]. This ensures perfect consistency: what master sends is
 * exactly what slave validates
 */

/* Security validation function: Check if NVRAM key is allowed for remote configuration
 * Used by slave to validate incoming NVRAM_SET vendor messages (ID-0188 fix)
 * Now dynamically uses shared NVRAM parameter arrays for consistency
 * @param nvram_key: NVRAM key name to validate
 * @param flags: Validation flags (WBD_NVRAM_VALIDATE_COMMON/SSID/ALL)
 * @return: 1 if allowed, 0 if denied
 */
int
wbd_is_nvram_key_allowed_for_remote_config(const char *nvram_key, uint8 flags)
{
	int i;

	if (!nvram_key || !flags) {
		return 0;
	}

	/* Check against shared common NVRAM parameters */
	if (flags & WBD_NVRAM_VALIDATE_COMMON) {
		for (i = 0; i < nvram_params_count; i++) {
			if (strcmp(nvram_key, nvram_params[i].name) == 0) {
				return 1;
			}
		}
	}

	/* Check against shared SSID NVRAM parameters */
	if (flags & WBD_NVRAM_VALIDATE_SSID) {
		/* Fast path: Pattern matching for dscp_policy_N variants */
		if (strncmp(nvram_key, "dscp_policy_", 12) == 0) {
			return 1;
		}

		/* Exact match against allowlist */
		for (i = 0; i < ssid_nvram_params_count; i++) {
			if (strcmp(nvram_key, ssid_nvram_params[i].name) == 0) {
				return 1;
			}
		}
	}

	/* SECURITY: Default deny policy - blocks all unlisted NVRAMs
	 * This ensures only NVRAMs from the specified parameter arrays are allowed,
	 * maintaining perfect consistency between master transmission and slave validation
	 */
	return 0;
}

/* ======================================================================================== */
/* Hostapd Control Interface API Functions */
/* ======================================================================================== */

/* Send command to hostapd via control interface
 * @param hapd_ctrl: Hostapd control structure with built-in reply buffer
 * @param command: Command string to send
 * @return: WBDE_OK on success, error code on failure
 *
 * Note: Uses hapd_ctrl->reply_buf for response storage
 */
int
wbd_hapd_ctrl_send_command(wbd_hapd_ctrl_t *hapd_ctrl, const char *command)
{
	int ret = WBDE_OK;

	WBD_ENTER();

	if (!hapd_ctrl || !hapd_ctrl->wpa_ctrl_handle || !command) {
		WBD_ERROR("Invalid control handle or command. %s\n",
			(hapd_ctrl ? hapd_ctrl->wpa_ctrl_dir : "NULL"));
		ret = WBDE_INV_ARG;
		goto end;
	}

	/* Initialize reply buffer. Reserve space for null terminator */
	hapd_ctrl->reply_len = sizeof(hapd_ctrl->reply_buf) - 1;
	bzero(hapd_ctrl->reply_buf, sizeof(hapd_ctrl->reply_buf));

	/* Send command via wpa_ctrl_request */
	if (wpa_ctrl_request(hapd_ctrl->wpa_ctrl_handle, command, strlen(command),
			hapd_ctrl->reply_buf, &hapd_ctrl->reply_len, NULL) != 0) {
		WBD_ERROR("%s: hostapd control command failed: %s\n",
			hapd_ctrl->wpa_ctrl_dir, command);
		ret = WBDE_COM_ERROR;
		goto end;
	}

	/* Null-terminate response (wpa_ctrl_request doesn't do this automatically) */
	hapd_ctrl->reply_buf[hapd_ctrl->reply_len] = '\0';

	/* Check for hostapd error response */
	if ((hapd_ctrl->reply_len >= 4) && (strncmp(hapd_ctrl->reply_buf, "FAIL", 4) == 0)) {
		WBD_ERROR("%s: hostapd rejected command: %s -> %s\n",
			hapd_ctrl->wpa_ctrl_dir, command, hapd_ctrl->reply_buf);
		ret = WBDE_COM_ERROR;
		goto end;
	}

	WBD_DEBUG("%s: hostapd command success: %s -> %s (%zu bytes)\n",
		hapd_ctrl->wpa_ctrl_dir, command, hapd_ctrl->reply_buf, hapd_ctrl->reply_len);

end:
	WBD_EXIT();
	return ret;
}
