/*
 * wl lsa command module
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
 * $Id: wluc_lsa.c $
 */

#include <bcmendian.h>
#include "wlu_common.h"
#include "wlu.h"
#include <wlioctl.h>
#include <bcmiov.h>
#include <miniopt.h>

typedef struct wl_lsa_sub_cmd wl_lsa_sub_cmd_t;
typedef int (subcmd_handler_t)(void *wl, const wl_lsa_sub_cmd_t *cmd,
	char **argv);
typedef void (help_handler_t) (void);
struct wl_lsa_sub_cmd {
	char *name;
	uint8 version;
	uint16 cmd_id;
	uint16 type;
	subcmd_handler_t *hndler;
	help_handler_t *help;
};

static cmd_func_t wl_lsa_main;

static cmd_t wl_lsa_cmds[] = {
	{ "lsa", wl_lsa_main, WLC_GET_VAR, WLC_SET_VAR,
	"\n\twl lsa <subcmd> <args>\n"
	"\t\tsubcmd : options | add | del | list | stats\n"
	"\t\tPlease use wl lsa -h for additional help\n"},
	{ NULL, NULL, 0, 0, NULL }
};

/* command handlers */
static subcmd_handler_t wl_lsa_sub_cmd_enable;
static subcmd_handler_t wl_lsa_sub_cmd_opt;
static subcmd_handler_t wl_lsa_sub_cmd_lsa_thresh;
static subcmd_handler_t wl_lsa_sub_cmd_lsad_throttle_limits;
static subcmd_handler_t wl_lsa_sub_cmd_priority;
static subcmd_handler_t wl_lsa_sub_cmd_dump;
static subcmd_handler_t wl_lsa_sub_cmd_lsa_add;
static subcmd_handler_t wl_lsa_sub_cmd_lsa_del;
static subcmd_handler_t wl_lsa_sub_cmd_lsa_list;
static subcmd_handler_t wl_lsa_sub_cmd_lsa_stats;
static subcmd_handler_t wl_lsa_sub_cmd_txthrtle_ampdu_dur;
static subcmd_handler_t wl_lsa_sub_cmd_sta_admit_cnt_trsh;
static subcmd_handler_t wl_lsa_sub_cmd_loglevel;

/* help handlers */
static help_handler_t wl_lsa_enable_help_fn;
static help_handler_t wl_lsa_opt_help_fn;
static help_handler_t wl_lsa_thresh_help_fn;
static help_handler_t wl_lsa_throttle_limits_help_fn;
static help_handler_t wl_lsa_priority_help_fn;
static help_handler_t wl_lsa_dump_help_fn;
static help_handler_t wl_lsa_add_help_fn;
static help_handler_t wl_lsa_del_help_fn;
static help_handler_t wl_lsa_list_help_fn;
static help_handler_t wl_lsa_stats_help_fn;
static help_handler_t wl_lsa_txthrtle_ampdu_dur_help_fn;
static help_handler_t wl_lsa_sta_admit_cnt_trsh_help_fn;
static help_handler_t wl_lsa_loglevel_help_fn;

#define WL_LSA_CMD_ALL 0
static const wl_lsa_sub_cmd_t lsa_subcmd_lists[] = {
	{ "enable", 0x1, WL_LSA_CMD_ENABLE,
	IOVT_BUFFER, wl_lsa_sub_cmd_enable,
	wl_lsa_enable_help_fn
	},
	{ "opt", 0x1, WL_LSA_CMD_OPT,
	IOVT_BUFFER, wl_lsa_sub_cmd_opt,
	wl_lsa_opt_help_fn
	},
	{ "lsa_thresh", 0x1, WL_LSA_CMD_LSA_THRESH,
	IOVT_BUFFER, wl_lsa_sub_cmd_lsa_thresh,
	wl_lsa_thresh_help_fn
	},
	{ "lsad_throttle_limits", 0x1, WL_LSA_CMD_LSAD_THROTTLE_LIMITS,
	IOVT_BUFFER, wl_lsa_sub_cmd_lsad_throttle_limits,
	wl_lsa_throttle_limits_help_fn
	},
	{ "priority", 0x1, WL_LSA_CMD_PRIORITY,
	IOVT_BUFFER, wl_lsa_sub_cmd_priority,
	wl_lsa_priority_help_fn
	},
	{ "dump", 0x1, WL_LSA_CMD_DUMP,
	IOVT_BUFFER, wl_lsa_sub_cmd_dump,
	wl_lsa_dump_help_fn
	},
	{ "add", 0x1, WL_LSA_CMD_LSA_ADD,
	IOVT_BUFFER, wl_lsa_sub_cmd_lsa_add,
	wl_lsa_add_help_fn
	},
	{ "del", 0x1, WL_LSA_CMD_LSA_DEL,
	IOVT_BUFFER, wl_lsa_sub_cmd_lsa_del,
	wl_lsa_del_help_fn
	},
	{ "list", 0x1, WL_LSA_CMD_STA_LIST,
	IOVT_BUFFER, wl_lsa_sub_cmd_lsa_list,
	wl_lsa_list_help_fn
	},
	{ "stats", 0x1, WL_LSA_CMD_STATS,
	IOVT_BUFFER, wl_lsa_sub_cmd_lsa_stats,
	wl_lsa_stats_help_fn
	},
	{ "txthrtle_ampdu_dur", 0x1, WL_LSA_CMD_TXTHRTLE_AMPDU_DUR,
	IOVT_BUFFER, wl_lsa_sub_cmd_txthrtle_ampdu_dur,
	wl_lsa_txthrtle_ampdu_dur_help_fn
	},
	{ "dump_clear", 0x1, WL_LSA_CMD_DUMP,
	IOVT_BUFFER, wl_lsa_sub_cmd_dump,
	wl_lsa_dump_help_fn
	},
	{ "sta_admit_cnt_trsh", 0x1, WL_LSA_CMD_STA_ADMIT_CNT_TRSH,
	IOVT_BUFFER, wl_lsa_sub_cmd_sta_admit_cnt_trsh,
	wl_lsa_sta_admit_cnt_trsh_help_fn
	},
	{ "loglevel", 0x1, WL_LSA_CMD_LOGLEVEL,
	IOVT_BUFFER, wl_lsa_sub_cmd_loglevel,
	wl_lsa_loglevel_help_fn
	},
	{ NULL, 0, 0, 0, NULL, NULL }
};

void wluc_lsa_module_init(void)
{
	/* register lsa commands */
	wl_module_cmds_register(wl_lsa_cmds);
}

static void
wl_lsa_usage(int cmd_id)
{
	const wl_lsa_sub_cmd_t *subcmd;

	if (cmd_id == WL_LSA_CMD_ALL) {
		subcmd = &lsa_subcmd_lists[4];
	} else {
		subcmd = &lsa_subcmd_lists[0];
	}

	if (cmd_id > (WL_LSA_CMD_LAST - 1)) {
		return;
	}
	while (subcmd->name) {
		if (cmd_id == WL_LSA_CMD_ALL) {
			subcmd->help();
		} else if (cmd_id == subcmd->cmd_id) {
			subcmd->help();
		} else {
			/* do nothing */
		}
		subcmd++;
	}
	return;
}

static int
wl_lsa_main(void *wl, cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	const wl_lsa_sub_cmd_t *subcmd = &lsa_subcmd_lists[0];

	UNUSED_PARAMETER(cmd);
	/* skip to command name */
	argv++;

	if (*argv) {
		if (!strcmp(*argv, "-h") || !strcmp(*argv, "help")) {
			wl_lsa_usage(WL_LSA_CMD_ALL);
			return BCME_OK;
		}
		while (subcmd->name) {
			if (strcmp(subcmd->name, *argv) == 0) {
				if (subcmd->hndler) {
					ret = subcmd->hndler(wl, subcmd, ++argv);
					return ret;
				}
			}
			subcmd++;
		}
	}

	/* didn't find a valid subcommand */
	wl_lsa_usage(WL_LSA_CMD_ALL);
	return BCME_USAGE_ERROR;
}

static void
wl_lsa_enable_help_fn(void)
{
	printf("enable :\n");
	printf("\tEnable/Disable lsa detection feature functionality:\n");
	printf("\tSet: wl lsa enable <0/1>\n");
	printf("\t\t0: Disable\n");
	printf("\t\t1: Enable\n\n");
}

static void
wl_lsa_opt_help_fn(void)
{
	printf("options :\n");
	printf("\tEnable LSAD bit map feature flags:\n");
	printf("\tSet: wl lsa opt <opt_bitmask>\n");
	printf("\t\tbit 0: LSA_DETECT\n");
	printf("\t\tbit 1: LSA_METHOD_HPP\n");
	printf("\t\tbit 2: LSA_METHOD_TXTHRTL\n");
	printf("\t\tbit 3: LSA_METHOD_MINULOVR\n");
	printf("\t\tbit 4: LSA_METHOD_LOWLAT\n");
	printf("\t\tbit 5: LSA_DETECT_AC_VO\n");
	printf("\t\tbit 6: LSA_DETECT_AC_VI\n");
	printf("\t\tbit 7: LSA_DETECT_AC_BE\n");
	printf("\t\tbit 8: LSA_METHOD_ULMU_TIMEDTRIG\n");
	printf("\t\tbit 9: LSA_ASR_PPS_OVERRIDE\n");
	printf("\t\tbit 10: LSA_AC_VO_PPS_OVERRIDE\n");
	printf("\t\tbit 11: LSA_LLAPI_PPS_OVERRIDE\n\n");
}

static void
wl_lsa_thresh_help_fn(void)
{
	printf("lsa thresh params:\n");
	printf("\tConfigure lsa thresh params:\n");
	printf("\tSet: wl lsa lsa_thresh <Kbits> <pkts per sec> <avg pkt_len>\n\n");
}

static void
wl_lsa_throttle_limits_help_fn(void)
{
	printf("lsa tx throttle limits:\n");
	printf("\tConfigure lsa tx throttle limits:\n");
	printf("\tSet: wl lsa lsad_throttle_limits <txop in usec> <thrtle_to in usec>\n\n");
}

static void
wl_lsa_priority_help_fn(void)
{
	printf("lsa priority:\n");
	printf("\tConfigure lsa priorities for LL_API, LL_ASR, LL_AC, LL_PKT\n");
	printf("\tSet: wl lsa <prio 0 lsa srcid> .. <prio 3 lsa srcid>\n\n");
	printf("\tSet example: wl lsa API,ASR,AC,PKT \n\n");
}

static void
wl_lsa_dump_help_fn(void)
{
	printf("Dump LSAD info or clear dump info\n");
	printf("\tGet: wl lsa dump\n\n");
	printf("\tSet: wl lsa dump_clear 1\n\n");
}

static void
wl_lsa_add_help_fn(void)
{
	printf("LSA ADD config params:\n");
	printf("\tSet: wl lsa add <sta_mac> -d <dl/ul> -t <0-7> -m <msec> -x <msec>"
		" -s <bytes> -r <Kbps> -c <count> -l <msec> -i <val>\n");
	printf("\t\t\t (or)\n");
	printf("\tSet: wl lsa add <sta_mac> --dir <dl/ul> --tid=<0-7> --minIntrvl=<msec>"
		" --maxIntrvl=<msec> --maxMSDUSize=<bytes> --meanDataRate=<Kbps>"
		" --burstSize=<count> --lifetime=<msec> --srcid<val>\n");
	printf("\tM - Mandatory, O - Optional\n");
	printf("\t\tsta_mac: STA's MAC Address           => M \n");
	printf("\t\t-d or --dir: DL/UL direction         => M \n");
	printf("\t\t-t or --tid:   Traffic TID's (0-7)   => M \n");
	printf("\t\t-m or --minIntrvl:   minimum service interval - msec => O \n");
	printf("\t\t-x or --maxIntrvl:   maximum service interval - msec => O \n");
	printf("\t\t-s or --maxMSDUSize: maximum MSDU Size  - bytes => O \n");
	printf("\t\t-r or --meanDataRate: mean data rate    - bytes => O \n");
	printf("\t\t-c or --burstSize:  burst size          - count => O \n");
	printf("\t\t-l or --lifetime:   msdu lifetime       - msec  => O \n");
	printf("\t\t-i or --srcid: val:- 0: LL_API_HOST, 1: LL_API_ASR  => O \n\n");
}

static void
wl_lsa_del_help_fn(void)
{
	printf("LSA DEL config:\n");
	printf("\tSet: wl lsa del <sta_mac> -d <dir> -t <tid> -i <src_id>\n");
	printf("\t\tsta_mac: STA's MAC Address has two options to del: \n");
	printf("\t\t1. STA MAC - delete specified STA MAC LLAPI Info \n");
	printf("\t\t2. BCAST MAC(FF:FF:FF:FF:FF:FF) - delete ALL STA MAC's LLAPI Info \n");
	printf("\t\t-d or --dir: DL/UL direction      => Optional \n");
	printf("\t\t-t or --tid: Traffic TID's (0-7)  => Optional \n");
	printf("\t\t-i or --srcid: val:- 0: LL_API_HOST, 1: LL_API_ASR  => Optional \n\n");
}

static void
wl_lsa_list_help_fn(void)
{
	printf("LL API Association list info:\n");
	printf("\tGet: wl lsa list \n\n");
}

static void
wl_lsa_stats_help_fn(void)
{
	printf("LSA Stats info:\n");
	printf("\tGet: wl lsa stats -g -sta <MAC> -a \n\n");
	printf("\t\t Input Argument is mandatory to get the results\n");
	printf("\t\t -g: To display global LSA stats\n");
	printf("\t\t -sta: Display STA specific LSA flow stats\n");
	printf("\t\t -a: Display global counters & LSA flow stats of all associated STAs\n");
}

static void
wl_lsa_txthrtle_ampdu_dur_help_fn(void)
{
	printf("TxThrottle DL-LIA AMPDU DURATION (usec):\n");
	printf("\tSet: wl lsa txthrtle_ampdu_dur <usec> \n\n");
	printf("\tGet: wl lsa txthrtle_ampdu_dur \n\n");
}

static void
wl_lsa_sta_admit_cnt_trsh_help_fn(void)
{
	printf("sta admit count thresholds for dl lia and ul lsa STAs\n");
	printf("\tGet: wl lsa sta_admit_cnt_trsh \n");
	printf("\tSet: wl lsa sta_admit_cnt_trsh <dllia stacnt trsh> <ullsa stacnt thrsh>\n\n");
}

static void
wl_lsa_loglevel_help_fn(void)
{
	printf("lsa loglevel: \n");
	printf("\tSet: wl lsa loglevel <loglevel> \n\n");
	printf("\tGet: wl lsa loglevel \n\n");
}

static int
wl_lsa_enable_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);
	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
		case WL_LSA_XTLV_ENABLE:
			printf("Enable: %u \n", *data);
			break;
		default:
			printf("%s: Unknown tlv %u\n", __FUNCTION__, type);
			break;
	}
	return BCME_OK;
}

static int
wl_lsa_opt_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);
	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
		case WL_LSA_XTLV_OPT:
			printf("Enabled Options: 0x%x \n", *((uint32 *)data));
			break;
		default:
			printf("%s: Unknown tlv %u\n", __FUNCTION__, type);
			break;
	}
	return BCME_OK;
}

static int
wl_lsa_thresh_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);
	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
		case WL_LSA_XTLV_TPUT_THRESH:
			printf("TPUT Threshold: %u \n", *((uint32 *)data));
			break;
		case WL_LSA_XTLV_PPS_THRESH:
			printf("PPS Threshold: %u \n", *((uint32 *)data));
			break;
		case WL_LSA_XTLV_PKTLEN_THRESH:
			printf("PKTLEN Threshold: %u \n", *((uint32 *)data));
			break;
		default:
			printf("%s: Unknown tlv %u\n", __FUNCTION__, type);
			break;
	}
	return BCME_OK;
}

static int
wl_lsa_throttle_limits_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);
	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
		case WL_LSA_XTLV_TXOP_LIMITS:
			printf("TXOP Limits: %u \n", *((uint32 *)data));
			break;
		case WL_LSA_XTLV_TXTHROTTLE_LIMITS:
			printf("TX Throttle limits: %u \n", *((uint32 *)data));
			break;
		default:
			printf("%s: Unknown tlv %u\n", __FUNCTION__, type);
			break;
	}
	return BCME_OK;
}

static int
wl_lsa_sta_admit_cnt_trsh_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);
	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
		case WL_LSA_XTLV_STA_ADM_CNT_DLLIA_TRSH:
			printf("DL LIA sta cnt thresh for admit : %u \n", *((uint16 *)data));
			break;
		case WL_LSA_XTLV_STA_ADM_CNT_ULLSA_TRSH:
			printf("UL LSA sta cnt thresh for admit: %u \n", *((uint16 *)data));
			break;
		default:
			printf("%s: Unknown tlv %u\n", __FUNCTION__, type);
			break;
	}
	return BCME_OK;
}

static int
wl_lsa_dump_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);
	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
		case WL_LSA_XTLV_DUMP:
			/* DUMP LSAD info */
			fputs((char *)data, stdout);
			break;
		default:
			printf("%s: Unknown tlv %u\n", __FUNCTION__, type);
			break;
	}
	return BCME_OK;
}

static int
wl_lsa_sta_list_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);
	struct ether_addr ea;

	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
		case WL_LSA_XTLV_STA_MAC:
			memcpy(&ea, (const char *)data, ETHER_ADDR_LEN);
			printf("\n"MACF"", ETHER_TO_MACF(ea));
			break;
		case WL_LSA_XTLV_DIR:
			printf("%10s", (*((ll_api_dir_t *)data) == LSA_DL) ? "DL" : "UL");
			break;
		case WL_LSA_XTLV_TID:
			printf("%6u", *data);
			break;
		case WL_LSA_XTLV_MIN_SERVINTRVL:
			printf("%17u", *((const uint32 *)data));
			break;
		case WL_LSA_XTLV_MAX_SERVINTRVL:
			printf("%17u", *((const uint32 *)data));
			break;
		case WL_LSA_XTLV_MAX_MSDU_SIZE:
			printf("%16u", *((const uint16 *)data));
			break;
		case WL_LSA_XTLV_MEAN_DATARATE:
			printf("%16u", *((const uint32 *)data));
			break;
		case WL_LSA_XTLV_BURST_SIZE:
			printf("%13u", *((const uint32 *)data));
			break;
		case WL_LSA_XTLV_MSDU_LIFETIME:
			printf("%16u", *((const uint16 *)data));
			break;
		case WL_LSA_XTLV_SRCID:
			printf("%10s", ((*((ll_api_srcid_t *)data) == LL_API_HOST) ?
				"LL_API" : "LL_ASR"));
			break;
		default:
			printf("%s: Unknown tlv type %u\n", __FUNCTION__, type);
			break;
	}
	return BCME_OK;
}

static int
wl_lsa_process_iov_resp_buf(void *iov_resp, uint16 cmd_id, bcm_xtlv_unpack_cbfn_t cbfn)
{
	int ret = BCME_OK;
	uint16 version;

	/* Check for version */
	version = dtoh16(*(uint16 *)iov_resp);
	if (version != WL_LSA_IOV_VERSION) {
		ret = BCME_UNSUPPORTED;
	}
	bcm_iov_buf_t *p_resp = (bcm_iov_buf_t *)iov_resp;
	if (p_resp->id == cmd_id && cbfn != NULL) {
		ret = bcm_unpack_xtlv_buf((void *)p_resp, (uint8 *)p_resp->data, p_resp->len,
			BCM_XTLV_OPTION_ALIGN32, cbfn);
	}
	return ret;
}

static int
wl_lsa_process_iov_resp_buf_ctx(void *iov_resp, uint16 cmd_id, bcm_xtlv_unpack_cbfn_t cbfn,
	void *ctx)
{
	int ret = BCME_OK;
	uint16 version;

	/* Check for version */
	version = dtoh16(*(uint16 *)iov_resp);
	if (version != WL_LSA_IOV_VERSION) {
		ret = BCME_UNSUPPORTED;
	}
	bcm_iov_buf_t *p_resp = (bcm_iov_buf_t *)iov_resp;
	if (p_resp->id == cmd_id && cbfn != NULL) {
		ret = bcm_unpack_xtlv_buf((void *)ctx, (uint8 *)p_resp->data, p_resp->len,
			BCM_XTLV_OPTION_ALIGN32, cbfn);
	}
	return ret;
}

static int
wl_lsa_get_iov_resp(void *wl, const wl_lsa_sub_cmd_t *cmd, bcm_xtlv_unpack_cbfn_t cbfn)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *iov_resp = NULL;

	iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_SMLEN);
	if (iov_buf == NULL) {
		ret = BCME_NOMEM;
		goto fail;
	}
	iov_resp = (uint8 *)calloc(1, WLC_IOCTL_MAXLEN);
	if (iov_resp == NULL) {
		ret = BCME_NOMEM;
		goto fail;
	}
	/* fill header */
	iov_buf->version = WL_LSA_IOV_VERSION;
	iov_buf->id = cmd->cmd_id;

	ret = wlu_iovar_getbuf(wl, "lsa", iov_buf, WLC_IOCTL_SMLEN, iov_resp, WLC_IOCTL_MAXLEN);
	if ((ret == BCME_OK) && (iov_resp != NULL)) {
		wl_lsa_process_iov_resp_buf(iov_resp, cmd->cmd_id, cbfn);
	}
fail:
	if (iov_buf) {
		free(iov_buf);
	}
	if (iov_resp) {
		free(iov_resp);
	}
	return ret;
}

static int
wl_lsa_sub_cmd_enable(void *wl, const wl_lsa_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL;
	uint16 iovlen = 0;
	uint8 enable;

	/* get case */
	if (*argv == NULL) {
		ret = wl_lsa_get_iov_resp(wl, cmd, wl_lsa_enable_cbfn);
	} else {
		iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
		if (iov_buf == NULL) {
			ret = BCME_NOMEM;
			goto fail;
		}
		/* fill header */
		iov_buf->version = WL_LSA_IOV_VERSION;
		iov_buf->id = cmd->cmd_id;

		pxtlv = (uint8 *)&iov_buf->data[0];
		buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

		/* parse and pack config parameters */
		val_p = *argv++;
		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: Invalid argument\n", __FUNCTION__);
			wl_lsa_usage(WL_LSA_CMD_ENABLE);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}

		enable = strtoul(val_p, NULL, 0);
		/* validation */
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_ENABLE,
				sizeof(enable), &enable, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}
		iov_buf->len = buflen_start - buflen;
		iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

		ret = wlu_var_setbuf(wl, "lsa", (void *)iov_buf, iovlen);
	}
fail:
	if (iov_buf) {
		free(iov_buf);
	}
	return ret;
}

static int
wl_lsa_sub_cmd_opt(void *wl, const wl_lsa_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL;
	uint16 iovlen = 0;
	int32 options;

	/* get case */
	if (*argv == NULL) {
		ret = wl_lsa_get_iov_resp(wl, cmd, wl_lsa_opt_cbfn);
	} else {
		iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
		if (iov_buf == NULL) {
			ret = BCME_NOMEM;
			goto fail;
		}
		/* fill header */
		iov_buf->version = WL_LSA_IOV_VERSION;
		iov_buf->id = cmd->cmd_id;

		pxtlv = (uint8 *)&iov_buf->data[0];
		buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

		/* parse and pack config parameters */
		val_p = *argv++;
		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: Invalid argument\n", __FUNCTION__);
			wl_lsa_usage(WL_LSA_CMD_OPT);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}

		options = strtoul(val_p, NULL, 16);
		/* validation */
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_OPT,
				sizeof(options), (const uint8 *)&options, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}
		iov_buf->len = buflen_start - buflen;
		iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;
		ret = wlu_var_setbuf(wl, "lsa", (void *)iov_buf, iovlen);
	}
fail:
	if (iov_buf) {
		free(iov_buf);
	}
	return ret;
}

static int
wl_lsa_sub_cmd_lsa_thresh(void *wl, const wl_lsa_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL;
	uint16 iovlen = 0;
	int32 tput;
	int32 pps;
	int32 pktlen;

	/* get case */
	if (*argv == NULL) {
		ret = wl_lsa_get_iov_resp(wl, cmd, wl_lsa_thresh_cbfn);
	} else {
		iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
		if (iov_buf == NULL) {
			ret = BCME_NOMEM;
			goto fail;
		}
		/* fill header */
		iov_buf->version = WL_LSA_IOV_VERSION;
		iov_buf->id = cmd->cmd_id;

		pxtlv = (uint8 *)&iov_buf->data[0];
		buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

		/* parse and pack config parameters */
		val_p = *argv++;
		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: Invalid/no argument\n\n", __FUNCTION__);
			wl_lsa_usage(WL_LSA_CMD_LSA_THRESH);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}

		tput = strtoul(val_p, NULL, 0);
		/* tput param */
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_TPUT_THRESH,
				sizeof(tput), (const uint8 *)&tput, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}

		val_p = *argv++;
		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: Invalid/no argument\n\n", __FUNCTION__);
			wl_lsa_usage(WL_LSA_CMD_LSA_THRESH);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}

		/* pps param */
		pps = strtoul(val_p, NULL, 0);
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_PPS_THRESH,
				sizeof(pps), (const uint8 *)&pps, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}

		val_p = *argv++;
		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: Invalid/no argument\n\n", __FUNCTION__);
			wl_lsa_usage(WL_LSA_CMD_LSA_THRESH);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}

		/* pktlen param */
		pktlen = strtoul(val_p, NULL, 0);
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_PKTLEN_THRESH,
				sizeof(pktlen), (const uint8 *)&pktlen, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}

		/* Mandatory to parse the inputs from command line */
		if (tput && pps && pktlen) {
			iov_buf->len = buflen_start - buflen;
			iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;
			ret = wlu_var_setbuf(wl, "lsa", (void *)iov_buf, iovlen);
		} else {
			wl_lsa_usage(WL_LSA_CMD_LSA_THRESH);
			ret = BCME_USAGE_ERROR;
		}
	}
fail:
	if (iov_buf) {
		free(iov_buf);
	}
	return ret;
}

static int
wl_lsa_sub_cmd_lsad_throttle_limits(void *wl, const wl_lsa_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL;
	uint16 iovlen = 0;
	int16 txop;
	int16 txthrottle;

	/* get case */
	if (*argv == NULL) {
		ret = wl_lsa_get_iov_resp(wl, cmd, wl_lsa_throttle_limits_cbfn);
	} else {
		iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
		if (iov_buf == NULL) {
			ret = BCME_NOMEM;
			goto fail;
		}
		/* fill header */
		iov_buf->version = WL_LSA_IOV_VERSION;
		iov_buf->id = cmd->cmd_id;

		pxtlv = (uint8 *)&iov_buf->data[0];
		buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

		/* parse and pack config parameters */
		val_p = *argv++;
		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: Invalid/no argument\n\n", __FUNCTION__);
			wl_lsa_usage(WL_LSA_CMD_LSAD_THROTTLE_LIMITS);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}

		txop = strtoul(val_p, NULL, 0);
		/* txop param */
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_TXOP_LIMITS,
				sizeof(txop), (const uint8 *)&txop, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}

		val_p = *argv++;
		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: Invalid/no argument\n\n", __FUNCTION__);
			wl_lsa_usage(WL_LSA_CMD_LSAD_THROTTLE_LIMITS);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}

		/* txthrottle param */
		txthrottle = strtoul(val_p, NULL, 0);
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_TXTHROTTLE_LIMITS,
				sizeof(txthrottle), (const uint8 *)&txthrottle,
				BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}

		/* Mandatory to parse the inputs from command line */
		if (txop && txthrottle) {
			iov_buf->len = buflen_start - buflen;
			iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;
			ret = wlu_var_setbuf(wl, "lsa", (void *)iov_buf, iovlen);
		} else {
			wl_lsa_usage(WL_LSA_CMD_LSAD_THROTTLE_LIMITS);
			ret = BCME_USAGE_ERROR;
		}
	}
fail:
	if (iov_buf) {
		free(iov_buf);
	}
	return ret;
}

static int
wl_lsa_sub_cmd_sta_admit_cnt_trsh(void *wl, const wl_lsa_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL;
	uint16 iovlen = 0;
	int16 dllia_trsh, ullsa_trsh;

	/* get case */
	if (*argv == NULL) {
		ret = wl_lsa_get_iov_resp(wl, cmd, wl_lsa_sta_admit_cnt_trsh_cbfn);
	} else {
		iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
		if (iov_buf == NULL) {
			ret = BCME_NOMEM;
			goto fail;
		}
		/* fill header */
		iov_buf->version = WL_LSA_IOV_VERSION;
		iov_buf->id = cmd->cmd_id;

		pxtlv = (uint8 *)&iov_buf->data[0];
		buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

		/* parse and pack config parameters */
		val_p = *argv++;
		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: Invalid/no argument\n\n", __FUNCTION__);
			wl_lsa_usage(WL_LSA_CMD_STA_ADMIT_CNT_TRSH);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}

		dllia_trsh = strtoul(val_p, NULL, 0);
		/* sta admit cnt trsh1 for DL LIA */
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_STA_ADM_CNT_DLLIA_TRSH,
			sizeof(dllia_trsh), (const uint8 *)&dllia_trsh, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}

		val_p = *argv++;
		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: Invalid/no argument\n\n", __FUNCTION__);
			wl_lsa_usage(WL_LSA_CMD_STA_ADMIT_CNT_TRSH);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}

		/* ullsa sta cnt thresh for sta admit */
		ullsa_trsh = strtoul(val_p, NULL, 0);
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_STA_ADM_CNT_ULLSA_TRSH,
				sizeof(ullsa_trsh), (const uint8 *)&ullsa_trsh,
				BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}

		/* Mandatory to parse the inputs from command line */
		if (dllia_trsh >= 0 && ullsa_trsh >= 0) {
			iov_buf->len = buflen_start - buflen;
			iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;
			ret = wlu_var_setbuf(wl, "lsa", (void *)iov_buf, iovlen);
		} else {
			wl_lsa_usage(WL_LSA_CMD_STA_ADMIT_CNT_TRSH);
			ret = BCME_USAGE_ERROR;
		}
	}
fail:
	if (iov_buf) {
		free(iov_buf);
	}
	return ret;

}

static int
wl_lsa_priority_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	int i = 0;
	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(data);
	UNUSED_PARAMETER(type);
	UNUSED_PARAMETER(len);

	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
		case WL_LSA_XTLV_PRIORITY:
			while (data && (i < LL_NUM)) {
				switch (*((lsa_type_t *)data)) {
					case LL_API:
						printf("LL_API ");
						break;
					case LL_ASR:
						printf("LL_ASR ");
						break;
					case LL_AC:
						printf("LL_AC ");
						break;
					case LL_PKT:
						printf("LL_PKT ");
						break;
					default:
						printf("-");
				}
				data = data + sizeof(lsa_type_t);
				i++;
			}
			printf("\n");
			break;
		default:
			printf("%s: Unknown tlv %u\n", __FUNCTION__, type);
			break;
	}

	return BCME_OK;
}

static int
wl_lsa_sub_cmd_priority(void *wl, const wl_lsa_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK, i = 0;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL, *prio;
	uint16 iovlen = 0;
	lsa_type_t ll_srcid[LL_NUM] = {LL_NA, LL_NA, LL_NA, LL_NA};

	/* get case */
	if (*argv == NULL) {
		ret = wl_lsa_get_iov_resp(wl, cmd, wl_lsa_priority_cbfn);
	} else {
		iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
		if (iov_buf == NULL) {
			ret = BCME_NOMEM;
			goto fail;
		}
		/* fill header */
		iov_buf->version = WL_LSA_IOV_VERSION;
		iov_buf->id = cmd->cmd_id;

		pxtlv = (uint8 *)&iov_buf->data[0];
		buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

		/* parse and pack config parameters */
		val_p = *argv++;

		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: Invalid/no argument\n\n", __FUNCTION__);
			wl_lsa_usage(WL_LSA_CMD_PRIORITY);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}

		while (i < LL_NUM) {
			if (!i) {
				prio = strtok(val_p, ",");
			} else {
				prio = strtok(NULL, ",");
			}
			if (!prio) {
				break;
			}
			if (!strcmp(prio, "API")) {
				ll_srcid[i] = LL_API;
			} else if (!strcmp(prio, "ASR")) {
				ll_srcid[i] = LL_ASR;
			} else if (!strcmp(prio, "AC")) {
				ll_srcid[i] = LL_AC;
			} else if (!strcmp(prio, "PKT")) {
				ll_srcid[i] = LL_PKT;
			}
			i++;
		}
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_PRIORITY,
				sizeof(lsa_type_t) * LL_NUM, (const uint8 *)ll_srcid,
				BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}

		iov_buf->len = buflen_start - buflen;
		iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;
		ret = wlu_var_setbuf(wl, "lsa", (void *)iov_buf, iovlen);
	}
fail:
	if (iov_buf) {
		free(iov_buf);
	}
	return ret;
}

static int
wl_lsa_dump_clear(void *wl, const wl_lsa_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL;
	uint16 iovlen = 0;
	uint8 clear_ps;

	iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
	if (iov_buf == NULL) {
		ret = BCME_NOMEM;
		goto fail;
	}
	/* fill header */
	iov_buf->version = WL_LSA_IOV_VERSION;
	iov_buf->id = cmd->cmd_id;

	pxtlv = (uint8 *)&iov_buf->data[0];
	buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

	/* parse and pack config parameters */
	val_p = *argv++;
	if (!val_p || *val_p == '-') {
		fprintf(stderr, "%s: Invalid argument\n", __FUNCTION__);
		wl_lsa_usage(WL_LSA_CMD_DUMP);
		ret = BCME_USAGE_ERROR;
		goto fail;
	}

	clear_ps = strtoul(val_p, NULL, 0);
	if (clear_ps) {
		/* validation */
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_DUMP,
				sizeof(clear_ps), (const uint8 *)&clear_ps,
				BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}
		iov_buf->len = buflen_start - buflen;
		iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

		ret = wlu_var_setbuf(wl, "lsa", (void *)iov_buf, iovlen);
	} else {
		wl_lsa_usage(WL_LSA_CMD_DUMP);
		ret = BCME_USAGE_ERROR;
	}
fail:
	if (iov_buf) {
		free(iov_buf);
	}
	return ret;
}

static int
wl_lsa_sub_cmd_dump(void *wl, const wl_lsa_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;

	/* Get case */
	if (*argv == NULL) {
		ret = wl_lsa_get_iov_resp(wl, cmd, wl_lsa_dump_cbfn);
	} else {
		/* Set case */
		wl_lsa_dump_clear(wl, cmd, argv);
	}
	return ret;
}

static int
wl_lsa_sub_cmd_lsa_add(void *wl, const wl_lsa_sub_cmd_t *cmd, char **argv)
{
	miniopt_t to;
	const char* fn_name = "wl_lsa_sub_cmd_lsa_add";
	int ret = BCME_OK, opt_err;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL;
	uint16 iovlen = 0;
	ll_api_dir_t dir = LSA_NO_DIR;
	uint8 tid = 0xFF;
	ll_api_srcid_t src_id = LL_API_LAST;
	uint16 max_msdu_size = 0, msdu_lifetime = 0;
	uint32 min_servintvl = 0, max_servintvl = 0;
	uint32 mean_datarate = 0, burst_size = 0;
	struct ether_addr ea;

	if (*argv == NULL) {
		wl_lsa_usage(WL_LSA_CMD_LSA_ADD);
		ret = BCME_USAGE_ERROR;
		goto fail;
	}

	iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
	if (iov_buf == NULL) {
		ret = BCME_NOMEM;
		goto fail;
	}
	/* fill header */
	iov_buf->version = WL_LSA_IOV_VERSION;
	iov_buf->id = cmd->cmd_id;

	pxtlv = (uint8 *)&iov_buf->data[0];
	buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

	val_p = *argv++;
	/* convert the ea string into an ea struct */
	if (!val_p || !wl_ether_atoe(val_p, &ea)) {
		printf(" ERROR: no valid ether addr provided\n");
		wl_lsa_usage(WL_LSA_CMD_LSA_ADD);
		ret = BCME_USAGE_ERROR;
		goto fail;
	}

	/* STA MAC Address */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_STA_MAC,
			ETHER_ADDR_LEN, (const uint8 *)&ea, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	miniopt_init(&to, fn_name, NULL, FALSE);
	while ((opt_err = miniopt(&to, argv)) != -1) {
		if (opt_err == 1) {
			ret = BCME_USAGE_ERROR;
			goto fail;
		}
		argv += to.consumed;

		/* dir param */
		if ((to.opt == 'd') || !(strcmp(to.key, "dir"))) {
			if (to.valstr == NULL) {
				fprintf(stderr, "%s: DIR Invalid/no argument\n", __FUNCTION__);
				wl_lsa_usage(WL_LSA_CMD_LSA_ADD);
				ret = BCME_USAGE_ERROR;
				goto fail;
			}

			if (!(strcmp(to.valstr, "dl"))) {
				dir = LSA_DL;
			} else if (!(strcmp(to.valstr, "ul"))) {
				dir = LSA_UL;
			} else {
				ret = BCME_UNSUPPORTED;
				goto fail;
			}

			ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_DIR,
					sizeof(dir), (const uint8 *)&dir, BCM_XTLV_OPTION_ALIGN32);
			if (ret != BCME_OK) {
				goto fail;
			}
		}
		/* tid param */
		else if (((to.opt) == 't') || !(strcmp(to.key, "tid"))) {
			if (to.valstr == NULL) {
				fprintf(stderr, "%s: TID Invalid/no argument\n\n", __FUNCTION__);
				ret = BCME_BADARG;
				goto fail;
			}
			tid = strtoul(to.valstr, NULL, 16);
			ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_TID,
				sizeof(tid), (const uint8 *)&tid, BCM_XTLV_OPTION_ALIGN32);
			if (ret != BCME_OK) {
				goto fail;
			}
		}
		/* Minimum service interval */
		else if (((to.opt) == 'm') || !(strcmp(to.key, "minIntrvl"))) {
			if (to.val) {
				min_servintvl = to.val;
				ret = bcm_pack_xtlv_entry(&pxtlv, &buflen,
					WL_LSA_XTLV_MIN_SERVINTRVL, sizeof(min_servintvl),
					(const uint8 *)&min_servintvl, BCM_XTLV_OPTION_ALIGN32);
				if (ret != BCME_OK) {
					goto fail;
				}
			}
		}
		/* Maximum service interval */
		else if (((to.opt) == 'x') || !(strcmp(to.key, "maxIntrvl"))) {
			if (to.val) {
				max_servintvl = to.val;
				ret = bcm_pack_xtlv_entry(&pxtlv, &buflen,
					WL_LSA_XTLV_MAX_SERVINTRVL, sizeof(max_servintvl),
					(const uint8 *)&max_servintvl, BCM_XTLV_OPTION_ALIGN32);
				if (ret != BCME_OK) {
					goto fail;
				}
			}
		}
		/* Max MSDU size */
		else if (((to.opt) == 's') || !(strcmp(to.key, "maxMSDUSize"))) {
			if (to.val) {
				max_msdu_size = to.val;
				ret = bcm_pack_xtlv_entry(&pxtlv, &buflen,
					WL_LSA_XTLV_MAX_MSDU_SIZE, sizeof(max_msdu_size),
					(const uint8 *)&max_msdu_size, BCM_XTLV_OPTION_ALIGN32);
				if (ret != BCME_OK) {
					goto fail;
				}
			}
		}
		/* Mean data rate */
		else if (((to.opt) == 'r') || !(strcmp(to.key, "meanDataRate"))) {
			if (to.val) {
				mean_datarate = to.val;
				ret = bcm_pack_xtlv_entry(&pxtlv, &buflen,
					WL_LSA_XTLV_MEAN_DATARATE, sizeof(mean_datarate),
					(const uint8 *)&mean_datarate, BCM_XTLV_OPTION_ALIGN32);
				if (ret != BCME_OK) {
					goto fail;
				}
			}
		}
		/* Burst size */
		else if (((to.opt) == 'c') || !(strcmp(to.key, "burstSize"))) {
			if (to.val) {
				burst_size = to.val;
				ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_BURST_SIZE,
					sizeof(burst_size), (const uint8 *)&burst_size,
					BCM_XTLV_OPTION_ALIGN32);
				if (ret != BCME_OK) {
					goto fail;
				}
			}
		}
		/* MSDU lifetime */
		else if (((to.opt) == 'l') || !(strcmp(to.key, "lifetime"))) {
			if (to.val) {
				msdu_lifetime = to.val;
				ret = bcm_pack_xtlv_entry(&pxtlv, &buflen,
					WL_LSA_XTLV_MSDU_LIFETIME, sizeof(msdu_lifetime),
					(const uint8 *)&msdu_lifetime, BCM_XTLV_OPTION_ALIGN32);
				if (ret != BCME_OK) {
					goto fail;
				}
			}
		}
		/* source id */
		else if (((to.opt) == 'i') || !(strcmp(to.key, "srcid"))) {
			if (to.val != 0xFF) {
				src_id = to.val;
				ret = bcm_pack_xtlv_entry(&pxtlv, &buflen,
					WL_LSA_XTLV_SRCID, sizeof(src_id),
					(const uint8 *)&src_id, BCM_XTLV_OPTION_ALIGN32);
				if (ret != BCME_OK) {
					goto fail;
				}
			}
		} else {
			fprintf(stderr, "Unrecognized option '%s'\n", to.key);
			ret = BCME_BADARG;
			goto fail;
		}
	}

	/* Check, Mandatory fields are enabled for llapi add case! */
	if (((dir == LSA_DL) || (dir == LSA_UL)) && (tid != 0xFF)) {
		/* If no source id as input argument, set default to LL_API_HOST */
		if (src_id == LL_API_LAST) {
			src_id = LL_API_HOST;
			ret = bcm_pack_xtlv_entry(&pxtlv, &buflen,
				WL_LSA_XTLV_SRCID, sizeof(src_id),
				(const uint8 *)&src_id, BCM_XTLV_OPTION_ALIGN32);
			if (ret != BCME_OK) {
				goto fail;
			}
		}

		iov_buf->len = buflen_start - buflen;
		iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;
		ret = wlu_var_setbuf(wl, "lsa", (void *)iov_buf, iovlen);
	} else {
		fprintf(stderr, "%s: dir/tid Invalid/no arguments\n\n", __FUNCTION__);
		wl_lsa_usage(WL_LSA_CMD_LSA_ADD);
		ret = BCME_USAGE_ERROR;
		goto fail;
	}

fail:
	if (iov_buf) {
		free(iov_buf);
	}
	return ret;
}

static int
wl_lsa_sub_cmd_lsa_del(void *wl, const wl_lsa_sub_cmd_t *cmd, char **argv)
{
	miniopt_t to;
	const char *fn_name = "wl_lsa_sub_cmd_lsa_del";
	int opt_err;
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	uint16 iovlen = 0;
	char *val_p = NULL;
	struct ether_addr ea;
	ll_api_dir_t dir = LSA_NO_DIR;
	ll_api_srcid_t src_id;
	uint8 tid;

	if (*argv == NULL) {
		wl_lsa_usage(WL_LSA_CMD_LSA_DEL);
		ret = BCME_USAGE_ERROR;
		goto fail;
	}

	iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
	if (iov_buf == NULL) {
		ret = BCME_NOMEM;
		goto fail;
	}
	/* fill header */
	iov_buf->version = WL_LSA_IOV_VERSION;
	iov_buf->id = cmd->cmd_id;

	pxtlv = (uint8 *)&iov_buf->data[0];
	buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

	val_p = *argv++;
	/* convert the ea string into an ea struct */
	if (!val_p || !wl_ether_atoe(val_p, &ea)) {
		printf(" ERROR: no valid ether addr provided\n");
		wl_lsa_usage(WL_LSA_CMD_LSA_DEL);
		ret = BCME_USAGE_ERROR;
		goto fail;
	}

	/* STA MAC Address */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_STA_MAC,
			ETHER_ADDR_LEN, (const uint8 *)&ea, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	/* Optional arguments */
	miniopt_init(&to, fn_name, NULL, FALSE);
	while ((opt_err = miniopt(&to, argv)) != -1) {
		if (opt_err == 1) {
			ret = BCME_USAGE_ERROR;
			goto fail;
		}
		argv += to.consumed;

		/* dir param */
		if ((to.opt == 'd') || !(strcmp(to.key, "dir"))) {
			if (to.valstr == NULL) {
				fprintf(stderr, "%s: Invalid/no argument\n\n", __FUNCTION__);
				wl_lsa_usage(WL_LSA_CMD_LSA_DEL);
				ret = BCME_USAGE_ERROR;
				goto fail;
			}

			if (!(strcmp(to.valstr, "dl"))) {
				dir = LSA_DL;
			} else if (!(strcmp(to.valstr, "ul"))) {
				dir = LSA_UL;
			} else {
				ret = BCME_UNSUPPORTED;
				goto fail;
			}

			ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_DIR,
					sizeof(dir), (const uint8 *)&dir, BCM_XTLV_OPTION_ALIGN32);
			if (ret != BCME_OK) {
				goto fail;
			}
		}
		/* tid param */
		else if ((to.opt == 't') || !(strcmp(to.key, "tid"))) {
			tid = to.val;
			if (tid >= NUMPRIO) {
				fprintf(stderr, "%s: tid=%d not in range (0 to 7)\n",
					__FUNCTION__, tid);
				wl_lsa_usage(WL_LSA_CMD_LSA_DEL);
				ret = BCME_USAGE_ERROR;
				goto fail;
			}

			ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_TID,
				sizeof(tid), (const uint8 *)&tid, BCM_XTLV_OPTION_ALIGN32);
			if (ret != BCME_OK) {
				goto fail;
			}
		}
		/* source id */
		else if ((to.opt == 'i') || !(strcmp(to.key, "srcid"))) {
			src_id = to.val;
			if (src_id >= LL_API_LAST) {
				fprintf(stderr, "%s: srcid=%d not in range\n",
					__FUNCTION__, src_id);
				wl_lsa_usage(WL_LSA_CMD_LSA_DEL);
				ret = BCME_USAGE_ERROR;
				goto fail;
			}

			ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_SRCID,
				sizeof(src_id), (const uint8 *)&src_id, BCM_XTLV_OPTION_ALIGN32);
			if (ret != BCME_OK) {
				goto fail;
			}
		} else {
			fprintf(stderr, "Unrecognized option '%s'\n", to.key);
			ret = BCME_BADARG;
			goto fail;
		}
	}

	iov_buf->len = buflen_start - buflen;
	iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;
	ret = wlu_var_setbuf(wl, "lsa", (void *)iov_buf, iovlen);

fail:
	if (iov_buf) {
		free(iov_buf);
	}
	return ret;
}

static int
wl_lsa_sub_cmd_lsa_list(void *wl, const wl_lsa_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *iov_resp = NULL;
	UNUSED_PARAMETER(*argv);

	iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_SMLEN);
	if (iov_buf == NULL) {
		ret = BCME_NOMEM;
		goto fail;
	}
	iov_resp = (uint8 *)calloc(1, WLC_IOCTL_MAXLEN);
	if (iov_resp == NULL) {
		ret = BCME_NOMEM;
		goto fail;
	}
	/* fill header */
	iov_buf->version = WL_LSA_IOV_VERSION;
	iov_buf->id = cmd->cmd_id;

	ret = wlu_iovar_getbuf(wl, "lsa", iov_buf, WLC_IOCTL_SMLEN, iov_resp, WLC_IOCTL_MAXLEN);
	if ((ret == BCME_OK) && (iov_resp != NULL)) {
		printf("LL API STA INFO LIST:\n");
		printf("STA_MAC: \t\tDIR,  TID,  min_servintrvl,  max_servintrvl,"
			"  max_msdu_size,  mean_datarate,  burst_size,  msdu_lifetime,   srcid");
		wl_lsa_process_iov_resp_buf(iov_resp, cmd->cmd_id, wl_lsa_sta_list_cbfn);
		printf("\n");
	} else {
		wl_lsa_usage(WL_LSA_CMD_STA_LIST);
		ret = BCME_USAGE_ERROR;
	}

fail:
	if (iov_buf) {
		free(iov_buf);
	}
	if (iov_resp) {
		free(iov_resp);
	}
	return ret;
}

static const char *ch_state_name[] = {
	"NOT_BUSY",
	"MED_BUSY",
	"HIGH_BUSY"
};

static const char * const lsa_type_str[] = {
	"-",
	"LL_API",
	"LL_ASR",
	"LL_AC",
	"LL_PKT"
};

/* Convert the tput rate from Kbps to Mbps */
static char *lsa_dump_tput_rate(char *s, uint32 kbits, int size)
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

/* TID display in AC format */
static char *lsa_dump_tid(char *s, uint8 tid, int size)
{
	if (tid == 0 || tid == 3) {
		snprintf(s, size, "BE(%u)", tid);
	} else if (tid == 1 || tid == 2) {
		snprintf(s, size, "BK(%u)", tid);
	} else if (tid == 4 || tid == 5) {
		snprintf(s, size, "VI(%u)", tid);
	} else if (tid == 6 || tid == 7) {
		snprintf(s, size, "VO(%u)", tid);
	}
	return s;
}

/* Display traffic stats cnt dump */
static char *lsa_dump_traffic_hpcnt(char *s, uint8 dir, bool lsa, uint32 stats, int size)
{
	if ((dir == LSA_DL) && lsa && stats) {
		snprintf(s, size, "%u", stats);
	} else {
		snprintf(s, size, "-");
	}
	return s;
}

static int
wl_lsa_global_counters_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	lsa_stats_t *lsa_stats = (lsa_stats_t *)ctx;
	int ret = BCME_OK;

	UNUSED_PARAMETER(len);
	UNUSED_PARAMETER(type);

	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}

	lsa_stats = (lsa_stats_t *)data;

	printf("TAF Mode: %s\n", ((lsa_stats->sched_mode == PERF_MODE) ?
		"PERF_MODE" : "LATENCY_MODE"));
	printf("Channel Busy State: %s\n", ch_state_name[lsa_stats->ch_busy_status]);
	printf("Active LSA counts: (DL: %d, UL: %d)\n\n", lsa_stats->dl_lsa_cnt,
		lsa_stats->ul_lsa_cnt);
	printf("MAC Counters: txthrottle:%d, schedprio:%d\n\n", lsa_stats->mac_cnt.txthrottle,
		lsa_stats->mac_cnt.schedprio);
	return ret;
}

static int
wl_lsa_stats_stamacs_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	lsa_flow_stat_t *flow_stat = (lsa_flow_stat_t *)ctx;
	int ret = BCME_OK;
	char tput[16];
	char ac_tid[16];
	char hp_cnt[16];
	char txthr_cnt[16];
	int i = 0;

	UNUSED_PARAMETER(len);
	UNUSED_PARAMETER(type);

	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}

	flow_stat = (lsa_flow_stat_t *)data;
	for (i = 0; i < LSA_MAX_TID_PER_STA; i++) {
		if (flow_stat[i].pps) {
			printf("\n"MACF" %4s %10s %14d %14s %7s %7s %11s %8s %12s %10s",
				ETHER_TO_MACF(flow_stat[i].sta_mac),
				((flow_stat[i].flag_set.dir == LSA_DL) ? "DL" : "UL"),
				lsa_dump_tid(ac_tid, flow_stat[i].tid, sizeof(ac_tid)),
				flow_stat[i].pps, lsa_dump_tput_rate(tput, flow_stat[i].tput,
				sizeof(tput)),
				((flow_stat[i].flag_set.lsa == 1) ? "set" : "unset"),
				lsa_dump_traffic_hpcnt(hp_cnt, flow_stat[i].flag_set.dir,
				flow_stat[i].flag_set.lsa, flow_stat[i].hp_stats.hpp_cnt,
				sizeof(hp_cnt)),
				lsa_dump_traffic_hpcnt(txthr_cnt, flow_stat[i].flag_set.dir,
				flow_stat[i].flag_set.lsa, flow_stat[i].hp_stats.txthrtl_cnt,
				sizeof(txthr_cnt)), ((flow_stat[i].flag_set.dir == LSA_DL) ? "-" :
				((flow_stat[i].flag_set.ulmu == 1) ? "set" : "unset")),
				lsa_type_str[flow_stat[i].src_id],
				((flow_stat[i].flag_set.dir == LSA_DL) ? "-" :
				lsa_type_str[flow_stat[i].ll_params]));
		}
	}
	return ret;
}

static int
wl_lsa_sub_cmd_lsa_stats(void *wl, const wl_lsa_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	uint8 *pxtlv = NULL;
	lsa_stats_t *lsa_stats = NULL;
	uint8 *iov_resp = NULL;
	bcm_iov_buf_t *iov_buf = NULL;
	struct ether_addr *ea = NULL;
	struct ether_addr sta_mac;
	struct maclist* maclist = NULL;
	lsa_flow_stat_t *flow_stat[16] = {};
	char *val_p = NULL;
	uint i;
	uint16 buflen = 0, buflen_start = 0;
	uint16 iovlen = 0, malloc_size = 0;
	bool g_counters = FALSE, sta_stats = FALSE, all_sta_stats = FALSE;

	val_p = *argv;
	/* Based on the user input get the data */
	if (val_p) {
		if (strcmp(val_p, "-g") == 0) {
			g_counters = TRUE;
		} else if (strcmp(val_p, "-sta") == 0) {
			sta_stats = TRUE;

			val_p = *++argv;
			/* convert the ea string into an ea struct */
			if (!val_p || !wl_ether_atoe(val_p, &sta_mac)) {
				printf(" ERROR: no valid ether addr provided\n");
				wl_lsa_usage(WL_LSA_CMD_STATS);
				ret = BCME_USAGE_ERROR;
				goto fail;
			}
		} else if (strcmp(val_p, "-a") == 0) {
			g_counters = TRUE;
			all_sta_stats = TRUE;
		} else {
			wl_lsa_usage(WL_LSA_CMD_STATS);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}
	} else {
		wl_lsa_usage(WL_LSA_CMD_STATS);
		ret = BCME_USAGE_ERROR;
		goto fail;
	}

	iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
	if (iov_buf == NULL) {
		ret = BCME_NOMEM;
		goto fail;
	}

	iov_resp = (uint8 *)calloc(1, WLC_IOCTL_MAXLEN);
	if (iov_resp == NULL) {
		ret = BCME_NOMEM;
		goto fail;
	}

	/* fill header */
	iov_buf->version = WL_LSA_IOV_VERSION;
	iov_buf->id = cmd->cmd_id;

	pxtlv = (uint8 *)&iov_buf->data[0];
	buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

	/* get the global counters, send STA MAC as NULL */
	if (g_counters) {
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_STA_MAC,
			ETHER_ADDR_LEN, (const uint8 *)&ether_null, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			printf("failed durng unpack\n");
			goto fail;
		}
		lsa_stats = (lsa_stats_t *)calloc(1, sizeof(lsa_stats_t));
		if (lsa_stats == NULL) {
			fprintf(stderr, "%s: Error while allocating the memory\n", __func__);
			ret = BCME_NOMEM;
			goto fail;
		}

		iov_buf->len = buflen_start - buflen;
		iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

		ret = wlu_iovar_getbuf(wl, "lsa", iov_buf, iovlen, iov_resp,
			WLC_IOCTL_MAXLEN);
		if ((ret == BCME_OK) && (iov_resp != NULL)) {
			wl_lsa_process_iov_resp_buf_ctx(iov_resp, cmd->cmd_id,
				wl_lsa_global_counters_cbfn, lsa_stats);
		}

		pxtlv -= iov_buf->len;
		buflen += iov_buf->len;
	}

	if (sta_stats || all_sta_stats) {
		malloc_size = LSA_MAX_TID_PER_STA * sizeof(lsa_flow_stat_t);
		/* Allocate the memory for flow stats */
		*flow_stat = CALLOC(malloc_size);
		if (*flow_stat == NULL) {
			fprintf(stderr, "%s: Error while allocating the memory\n", __func__);
			ret = BCME_NOMEM;
			goto fail;
		}

		printf("STA_MAC:	   DIR,	  AC(tid),   rel npkts/s,    rel tput/s,    lsa,"
			"    hpp,   Txthrtle,    ulmu,   ll_src_id,   ll_params");
	}

	/* get the STA specific stats */
	if (sta_stats) {
		/* STA MAC Address */
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_STA_MAC,
			ETHER_ADDR_LEN, (const uint8 *)&sta_mac, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			printf("failed durng unpack\n");
			goto fail;
		}

		iov_buf->len = buflen_start - buflen;
		iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

		ret = wlu_iovar_getbuf(wl, "lsa", iov_buf, iovlen, iov_resp,
			WLC_IOCTL_MAXLEN);
		if ((ret == BCME_OK) && (iov_resp != NULL)) {
			wl_lsa_process_iov_resp_buf_ctx(iov_resp, cmd->cmd_id,
				wl_lsa_stats_stamacs_cbfn, *flow_stat);
		}
		printf("\n");
	}

	/* get the All assocliated STA stats */
	if (all_sta_stats) {
		/* 'struct maclist' can contain 1 or more maclists, thus the
		 * allocation here exceeds the size of the actual struct.
		 * coverity understands the standard flexible array member
		 * format, but not the old style (ea[1]). However the semantics
		 * of "one or more" of the old syntax is not quite compatible
		 * with the semantics of "zero or more" -- all allocations would
		 * have to increase by one item -- so we keep the legacy format
		 * here and annotate the CALLOC call.
		 */
		/* coverity[suspicious_sizeof] */
		maclist = CALLOC(WLC_IOCTL_MAXLEN);
		if (!maclist) {
			fprintf(stderr, "%s: Error while allocating the memory\n", __func__);
			ret = BCME_NOMEM;
			goto fail;
		}

		maclist->count = htod32((WLC_IOCTL_MAXLEN - sizeof(int)) / ETHER_ADDR_LEN);
		/* Get the Assoclist */
		if ((ret = wlu_get(wl, WLC_GET_ASSOCLIST, maclist, WLC_IOCTL_MAXLEN)) < 0) {
			printf("Cannot get assoclist\n");
			goto fail;
		}

		maclist->count = dtoh32(maclist->count);
		for (i = 0, ea = maclist->ea; i < maclist->count; i++, ea++) {
			/* STA MAC Address */
			ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_STA_MAC,
				ETHER_ADDR_LEN, (const uint8 *)ea, BCM_XTLV_OPTION_ALIGN32);
			if (ret != BCME_OK) {
				printf("failed durng unpack\n");
				goto fail;
			}

			iov_buf->len = buflen_start - buflen;
			iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

			ret = wlu_iovar_getbuf(wl, "lsa", iov_buf, iovlen, iov_resp,
				WLC_IOCTL_MAXLEN);
			if ((ret == BCME_OK) && (iov_resp != NULL)) {
				wl_lsa_process_iov_resp_buf_ctx(iov_resp, cmd->cmd_id,
					wl_lsa_stats_stamacs_cbfn, *flow_stat);
			}
			memset(*flow_stat, 0, malloc_size);

			pxtlv -= iov_buf->len;
			buflen += iov_buf->len;
		}
		printf("\n");
	}
fail:
	if (iov_buf) {
		free(iov_buf);
	}
	if (iov_resp) {
		free(iov_resp);
	}
	if (lsa_stats) {
		free(lsa_stats);
	}
	if (maclist) {
		free(maclist);
	}
	if (*flow_stat) {
		free(*flow_stat);
	}
	return ret;
}

static int
wl_lsa_txthrtle_ampdu_dur_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);
	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
		case WL_LSA_XTLV_TXTHRTLE_AMPDU_DUR:
			printf("AMPDU Duration: %u \n", *((uint16 *)data));
			break;
		default:
			printf("%s: Unknown tlv %u\n", __FUNCTION__, type);
			break;
	}
	return BCME_OK;
}

static int
wl_lsa_sub_cmd_txthrtle_ampdu_dur(void *wl, const wl_lsa_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL;
	uint16 iovlen = 0;
	uint16 timetrig;

	/* get case */
	if (*argv == NULL) {
		ret = wl_lsa_get_iov_resp(wl, cmd, wl_lsa_txthrtle_ampdu_dur_cbfn);
	} else {
		iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
		if (iov_buf == NULL) {
			ret = BCME_NOMEM;
			goto fail;
		}
		/* fill header */
		iov_buf->version = WL_LSA_IOV_VERSION;
		iov_buf->id = cmd->cmd_id;

		pxtlv = (uint8 *)&iov_buf->data[0];
		buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

		/* parse and pack config parameters */
		val_p = *argv++;
		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: Invalid argument\n", __FUNCTION__);
			wl_lsa_usage(WL_LSA_CMD_TXTHRTLE_AMPDU_DUR);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}

		timetrig = strtoul(val_p, NULL, 0);
		/* validation */
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_TXTHRTLE_AMPDU_DUR,
				sizeof(timetrig), (const uint8 *)&timetrig,
				BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}
		iov_buf->len = buflen_start - buflen;
		iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

		ret = wlu_var_setbuf(wl, "lsa", (void *)iov_buf, iovlen);
	}
fail:
	if (iov_buf) {
		free(iov_buf);
	}
	return ret;
}

static int
wl_lsa_loglevel_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);
	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
		case WL_LSA_XTLV_LOGLEVEL:
			printf("LSA loglevel: %u \n", *((uint16 *)data));
			break;
		default:
			printf("%s: Unknown tlv %u\n", __FUNCTION__, type);
			break;
	}
	return BCME_OK;
}

static int
wl_lsa_sub_cmd_loglevel(void *wl, const wl_lsa_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL;
	uint16 iovlen = 0;
	uint16 loglevel;

	/* get case */
	if (*argv == NULL) {
		ret = wl_lsa_get_iov_resp(wl, cmd, wl_lsa_loglevel_cbfn);
	} else {
		iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
		if (iov_buf == NULL) {
			ret = BCME_NOMEM;
			goto fail;
		}
		/* fill header */
		iov_buf->version = WL_LSA_IOV_VERSION;
		iov_buf->id = cmd->cmd_id;

		pxtlv = (uint8 *)&iov_buf->data[0];
		buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

		/* parse and pack config parameters */
		val_p = *argv++;
		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: Invalid argument\n", __FUNCTION__);
			wl_lsa_usage(WL_LSA_CMD_TXTHRTLE_AMPDU_DUR);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}

		loglevel = strtoul(val_p, NULL, 0);
		/* validation */
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_LOGLEVEL,
				sizeof(loglevel), (const uint8 *)&loglevel,
				BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}
		iov_buf->len = buflen_start - buflen;
		iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

		ret = wlu_var_setbuf(wl, "lsa", (void *)iov_buf, iovlen);
	}
fail:
	if (iov_buf) {
		free(iov_buf);
	}
	return ret;
}
