/*
 * wl qosmgmt command module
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
 * $Id: wluc_qosmgmt.c 879545 2026-09-24 17:31:27Z $
 */
#include <bcmendian.h>
#include "wlu_common.h"
#include "wlu.h"
#include <wlioctl.h>
#include <bcmiov.h>
#include <miniopt.h>

typedef struct wl_qosmgmt_sub_cmd wl_qosmgmt_sub_cmd_t;
typedef int (subcmd_handler_t)(void *wl, const wl_qosmgmt_sub_cmd_t *cmd,
	char **argv);
typedef void (help_handler_t) (void);
struct wl_qosmgmt_sub_cmd {
	char *name;
	uint8 version;
	uint16 cmd_id;
	uint16 type;
	subcmd_handler_t *hndler;
	help_handler_t *help;
};

static cmd_func_t wl_qosmgmt_main;

static cmd_t wl_qosmgmt_cmds[] = {
	{ "qosmgmt", wl_qosmgmt_main, WLC_GET_VAR, WLC_SET_VAR,
	"\n\twl qosmgmt <subcmd> <args>"},
	{ NULL, NULL, 0, 0, NULL }
};

/* command handlers */
static subcmd_handler_t wl_qosmgmt_sub_cmd_enable;
static subcmd_handler_t wl_qosmgmt_sub_cmd_qosmap_ie;
static subcmd_handler_t wl_qosmgmt_sub_cmd_stalist;
static subcmd_handler_t wl_qosmgmt_sub_cmd_desc_ie;
static subcmd_handler_t wl_qosmgmt_sub_cmd_mscs_terminate;
static subcmd_handler_t wl_qosmgmt_sub_cmd_mpdu_stats;
static subcmd_handler_t wl_qosmgmt_sub_cmd_rts_stats;
static subcmd_handler_t wl_qosmgmt_sub_cmd_latency_stats;
static subcmd_handler_t wl_qosmgmt_sub_cmd_latency_hist_cfg;

/* help handlers */
static help_handler_t wl_qosmgmt_enable_help_fn;
static help_handler_t wl_qosmgmt_qosmap_ie_help_fn;
static help_handler_t wl_qosmgmt_stalist_help_fn;
static help_handler_t wl_qosmgmt_desc_ie_help_fn;
static help_handler_t wl_qosmgmt_mscs_terminate_help_fn;
static help_handler_t wl_qosmgmt_mpdu_stats_help_fn;
static help_handler_t wl_qosmgmt_rts_stats_help_fn;
static help_handler_t wl_qosmgmt_latency_stats_help_fn;
static help_handler_t wl_qosmgmt_latency_hist_cfg_help_fn;

#define WL_QOSMGMT_CMD_ALL 0
#define WL_QOSMAP_IE_MIN_LEN 36u
static const wl_qosmgmt_sub_cmd_t qosmgmt_subcmd_lists[] = {
	{ "enable", 0x1, WL_QOSMGMT_CMD_ENABLE,
	IOVT_BUFFER, wl_qosmgmt_sub_cmd_enable,
	wl_qosmgmt_enable_help_fn
	},
	{ "qosmap_ie", 0x1, WL_QOSMGMT_CMD_QOSMAP_IE,
	IOVT_BUFFER, wl_qosmgmt_sub_cmd_qosmap_ie,
	wl_qosmgmt_qosmap_ie_help_fn
	},
	{ "stalist", 0x1, WL_QOSMGMT_CMD_STALIST,
	IOVT_BUFFER, wl_qosmgmt_sub_cmd_stalist,
	wl_qosmgmt_stalist_help_fn
	},
	{ "desc_ie", 0x1, WL_QOSMGMT_CMD_DESC_IE,
	IOVT_BUFFER, wl_qosmgmt_sub_cmd_desc_ie,
	wl_qosmgmt_desc_ie_help_fn
	},
	{ "mscs_terminate", 0x1, WL_QOSMGMT_CMD_MSCS_TERMINATE,
	IOVT_BUFFER, wl_qosmgmt_sub_cmd_mscs_terminate,
	wl_qosmgmt_mscs_terminate_help_fn
	},
	{ "mpdu_stats", 0x1, WL_QOSMGMT_CMD_MPDU_STATS,
	IOVT_BUFFER, wl_qosmgmt_sub_cmd_mpdu_stats,
	wl_qosmgmt_mpdu_stats_help_fn
	},
	{ "rts_stats", 0x1, WL_QOSMGMT_CMD_RTS_STATS,
	IOVT_BUFFER, wl_qosmgmt_sub_cmd_rts_stats,
	wl_qosmgmt_rts_stats_help_fn
	},
	{ "latency_stats", 0x1, WL_QOSMGMT_CMD_LATENCY_STATS,
	IOVT_BUFFER, wl_qosmgmt_sub_cmd_latency_stats,
	wl_qosmgmt_latency_stats_help_fn
	},
	{ "latency_hist_cfg", 0x1, WL_QOSMGMT_CMD_LATENCY_HIST_CFG,
	IOVT_BUFFER, wl_qosmgmt_sub_cmd_latency_hist_cfg,
	wl_qosmgmt_latency_hist_cfg_help_fn
	},
	{ NULL, 0, 0, 0, NULL, NULL }
};

void wluc_qosmgmt_module_init(void)
{
	/* register qosmgmt commands */
	wl_module_cmds_register(wl_qosmgmt_cmds);
}

static void
wl_qosmgmt_usage(int cmd_id)
{
	const wl_qosmgmt_sub_cmd_t *subcmd = &qosmgmt_subcmd_lists[0];

	if (cmd_id > (WL_QOSMGMT_CMD_LAST - 1)) {
		return;
	}
	while (subcmd->name) {
		if (cmd_id == WL_QOSMGMT_CMD_ALL) {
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
wl_qosmgmt_main(void *wl, cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	const wl_qosmgmt_sub_cmd_t *subcmd = &qosmgmt_subcmd_lists[0];

	UNUSED_PARAMETER(cmd);
	/* skip to command name */
	argv++;

	if (*argv) {
		if (!strcmp(*argv, "-h") || !strcmp(*argv, "help")) {
			wl_qosmgmt_usage(WL_QOSMGMT_CMD_ALL);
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
	wl_qosmgmt_usage(WL_QOSMGMT_CMD_ALL);
	return BCME_USAGE_ERROR;
}

static void
wl_qosmgmt_enable_help_fn(void)
{
	printf("enable :\n");
	printf("\tEnable/Disable QosMgmt feature functionality:\n");
	printf("\tSet: wl qosmgmt enable <QosMgmt_Feature_bitmask>\n");
	printf("\t\tbit 0: QosMap\n");
	printf("\t\tbit 1: MSCS\n");
	printf("\t\tbit 2: SCS\n");
	printf("\t\tbit 3: DSCP Policy\n");
	printf("\t\tbit 4: ASR\n");
	printf("\t\tbit 5: ASR with Auto MSCS enable\n");
	printf("\t\tbit 6: DSCP Policy Auto enable\n");
	printf("\t\tbit 7: Reserved\n");
	printf("\t\tbit 8: MSCS Auto enable\n");
	printf("\t\tbit 9: SCS Traffic Description\n");
	printf("\t\tbit 10: DAR\n");
	printf("\tGet: wl qosmgmt enable\n\n");
}

static void
wl_qosmgmt_qosmap_ie_help_fn(void)
{
	printf("qosmap_ie :\n");
	printf("\tModify QosMap IE:\n");
	printf("\tSet: wl qosmgmt qosmap_ie <hexdata>\n");
	printf("\tGet: wl qosmgmt qosmap_ie\n\n");
}

static void
wl_qosmgmt_stalist_help_fn(void)
{
	printf("stalist :\n");
	printf("\tGet list of associated STAs based on QosMgmt capability:\n");
	printf("\tGet: wl qosmgmt stalist <capability>\n");
	printf("\t\t0: QosMap\n");
	printf("\t\t1: MSCS\n");
	printf("\t\t2: SCS\n");
	printf("\t\t3: DSCP Policy\n");
	printf("\t\t4: SCS Traffic description\n");
	printf("\t\t5: ASR\n");
	printf("\t\t6: DAR\n\n");
}

static void
wl_qosmgmt_desc_ie_help_fn(void)
{
	printf("desc_ie :\n");
	printf("\tGet list of descriptor ie based on sta macaddr:\n");
	printf("\tGet: wl qosmgmt desc_ie <sta macaddr>\n\n");
}

static void
wl_qosmgmt_mscs_terminate_help_fn(void)
{
	printf("mscs_terminate :\n");
	printf("\tTerminate mscs for sta macaddr:\n");
	printf("\tSet: wl qosmgmt mscs_terminate <sta macaddr>\n\n");
}

static void
wl_qosmgmt_mpdu_stats_help_fn(void)
{
	printf("mpdu_stats :\n");
	printf("\tDisplay per-STA, per-TID MPDU success/fail counters:\n");
	printf("\tGet: wl qosmgmt mpdu_stats [<sta_mac>] [-noreset]\n");
	printf("\t\t<sta_mac> : optional STA MAC address (show only that STA)\n");
	printf("\t\t-noreset  : do not reset counters after reading\n");
	printf("\tColumns: STA  TID  mpdu_success  mpdu_fail\n\n");
}

static void
wl_qosmgmt_rts_stats_help_fn(void)
{
	printf("rts_stats :\n");
	printf("\tDisplay per-STA, per-TID RTS success/fail counters:\n");
	printf("\tGet: wl qosmgmt rts_stats [<sta_mac>] [-noreset]\n");
	printf("\t\t<sta_mac> : optional STA MAC address (show only that STA)\n");
	printf("\t\t-noreset  : do not reset counters after reading\n");
	printf("\tColumns: STA  TID  rts_success  rts_fail\n\n");
}

static void
wl_qosmgmt_latency_stats_help_fn(void)
{
	printf("latency_stats :\n");
	printf("\tInitiate or retrieve latency stats collection for a station:\n");
	printf("\tGet: wl qosmgmt latency_stats -m <sta_mac> -t <tid_mask> [-d] [-r]\n");
	printf("\t\t-m or --mac:    STA MAC address (mandatory)\n");
	printf("\t\t-t or --tid:    TID bitmask, hex (mandatory, e.g. 0xFF)\n");
	printf("\t\t-d or --del:    Delete station from monitoring (optional)\n");
	printf("\t\t-r or --reset:  Reset stats after read (optional, default: true)\n");
	printf("\tNote: all inputs can be specified in any order.\n\n");
}

static void
wl_qosmgmt_latency_hist_cfg_help_fn(void)
{
	printf("latency_hist_cfg :\n");
	printf("\tGet or set the global latency delay histogram bin configuration:\n");
	printf("\tGet: wl qosmgmt latency_hist_cfg\n");
	printf("\tSet: wl qosmgmt latency_hist_cfg <num_bins> <b1> [b2 ... b(num_bins-1)]\n");
	printf("\t\tnum_bins : number of histogram bins [%u..%u]\n",
		WL_QOSMGMT_LATENCY_HIST_MIN_BINS, WL_QOSMGMT_LATENCY_HIST_MAX_BINS);
	printf("\t\tb1..b(num_bins-1) : upper bound in ms for each bin except the last;\n");
	printf("\t\t  values must be strictly increasing; the last bin has no upper bound.\n\n");
}

static int
wl_qosmgmt_enable_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	uint32 enable = 0;

	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);
	if ((data == NULL) || (len < sizeof(enable))) {
		printf("%s: Bad argument (data:%p, len:%d)!!\n",
			__FUNCTION__, data, len);
		return BCME_BADARG;
	}

	enable = htod32(*(uint32 *)data);

	switch (type) {
		case WL_QOSMGMT_XTLV_ENABLE:
			printf("Enable: 0x%02x (%s%s%s%s%s%s%s%s%s%s%s )\n", enable,
				(enable & 0x1) ? " QosMap" : "",
				(enable & 0x2) ? " MSCS" : "",
				(enable & 0x4) ? " SCS" : "",
				(enable & 0x8) ? " DSCP_POLICY" : "",
				(enable & 0x10) ? " ASR" : "",
				(enable & 0x20) ? " ASR_AUTO_MSCS" : "",
				(enable & 0x40) ? " DSCP_POLICY_AUTO" : "",
				(enable & 0x80) ? " LLAPI" : "",
				(enable & 0x100) ? " MSCS_AUTO" : "",
				(enable & 0x200) ? " SCS_TRAFFIC_DESCRIPTION" : "",
				(enable & 0x400) ? " DAR" : "");
			break;
		default:
			printf("%s: Unknown tlv %u\n", __FUNCTION__, type);
			break;
	}
	return BCME_OK;
}

static int
wl_qosmgmt_qosmap_ie_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	int i = 0;

	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);
	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
		case WL_QOSMGMT_XTLV_QOSMAP_IE:
			printf("QosMap ie len %d\n", len);
			printf("QosMap ie data:");
			for (i = 0; i < len; i++) {
				if ((i % 16) == 0) {
					printf("\n");
				}
				printf("%02x", data[i]);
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
wl_qosmgmt_stalist_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);
	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
		case WL_QOSMGMT_XTLV_STALIST:
			printf(MACF"\n", ETHERP_TO_MACF(&data[0]));
			break;
		default:
			printf("%s: Unknown tlv %u\n", __FUNCTION__, type);
			break;
	}
	return BCME_OK;
}

static int
wl_qosmgmt_desc_ie_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	int i = 0;

	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);
	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
		case WL_QOSMGMT_XTLV_MSCS_IE:
			printf("MSCS ie len %d\n", len);
			printf("MSCS ie data:");
			for (i = 0; i < len; i++) {
				if ((i % 16) == 0) {
					printf("\n");
				}
				printf("%02x", data[i]);
			}
			printf("\n");
			break;
		case WL_QOSMGMT_XTLV_SCS_IE:
			printf("SCS ie len %d\n", len);
			printf("SCS ie data:");
			for (i = 0; i < len; i++) {
				if ((i % 16) == 0) {
					printf("\n");
				}
				printf("%02x", data[i]);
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
wl_qosmgmt_process_iov_resp_buf(void *iov_resp, uint16 cmd_id, bcm_xtlv_unpack_cbfn_t cbfn)
{
	int ret = BCME_OK;
	uint16 version;

	/* Check for version */
	version = dtoh16(*(uint16 *)iov_resp);
	if (version != WL_QOSMGMT_IOV_VERSION) {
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
wl_qosmgmt_get_iov_resp(void *wl, const wl_qosmgmt_sub_cmd_t *cmd, bcm_xtlv_unpack_cbfn_t cbfn)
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
	iov_buf->version = WL_QOSMGMT_IOV_VERSION;
	iov_buf->id = cmd->cmd_id;

	ret = wlu_iovar_getbuf(wl, "qosmgmt", iov_buf, WLC_IOCTL_SMLEN, iov_resp, WLC_IOCTL_MAXLEN);
	if ((ret == BCME_OK) && (iov_resp != NULL)) {
		wl_qosmgmt_process_iov_resp_buf(iov_resp, cmd->cmd_id, cbfn);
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
wl_qosmgmt_sub_cmd_enable(void *wl, const wl_qosmgmt_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL;
	uint16 iovlen = 0;
	uint32 enable = 0;

	if (*argv == NULL) {
		ret = wl_qosmgmt_get_iov_resp(wl, cmd, wl_qosmgmt_enable_cbfn);
	} else {
		iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
		if (iov_buf == NULL) {
			return BCME_NOMEM;
		}
		/* fill header */
		iov_buf->version = WL_QOSMGMT_IOV_VERSION;
		iov_buf->id = cmd->cmd_id;

		pxtlv = (uint8 *)&iov_buf->data[0];
		buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

		/* parse and pack config parameters */
		val_p = *argv++;
		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: Invalid argument\n", __FUNCTION__);
			wl_qosmgmt_usage(WL_QOSMGMT_CMD_ENABLE);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}
		enable = strtoul(val_p, NULL, 16);

		enable &= WL_QOSMGMT_MASK;
#ifdef BCM_QOSMGMT_MSCS_DISABLED
		enable &= ~(WL_QOSMGMT_MSCS | WL_QOSMGMT_ASR_AUTO_MSCS);
#endif /* BCM_QOSMGMT_MSCS_DISABLED */

		/* LLAPI is not a valid enab bit */
		enable &= ~(WL_QOSMGMT_LLAPI);

		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_ENABLE,
				sizeof(enable), (uint8 *)&enable, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}
		iov_buf->len = buflen_start - buflen;
		iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

		ret = wlu_var_setbuf(wl, "qosmgmt", (void *)iov_buf, iovlen);
	}
fail:
	if (iov_buf) {
		free(iov_buf);
	}
	return ret;
}

static int
wl_qosmgmt_sub_cmd_qosmap_ie(void *wl, const wl_qosmgmt_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL;
	uint16 iovlen = 0;
	uchar *data = NULL;
	uint16 data_len = 0;

	if (*argv == NULL) {
		ret = wl_qosmgmt_get_iov_resp(wl, cmd, wl_qosmgmt_qosmap_ie_cbfn);
	} else {
		iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
		if (iov_buf == NULL) {
			return BCME_NOMEM;
		}
		/* fill header */
		iov_buf->version = WL_QOSMGMT_IOV_VERSION;
		iov_buf->id = cmd->cmd_id;

		pxtlv = (uint8 *)&iov_buf->data[0];
		buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

		/* parse and pack config parameters */
		val_p = *argv++;
		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: Invalid argument\n", __FUNCTION__);
			wl_qosmgmt_usage(WL_QOSMGMT_CMD_QOSMAP_IE);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}
		if (((strlen(val_p) % 4) != 0) ||
			((strlen(val_p) != 4) && (strlen(val_p) < WL_QOSMAP_IE_MIN_LEN))) {
			fprintf(stderr, "%s: invalid hexdata len %d\n",
				__FUNCTION__, (int)strlen(val_p));
			wl_qosmgmt_usage(WL_QOSMGMT_CMD_QOSMAP_IE);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}
		data_len = strlen(val_p) / 2;
		data = calloc(1, data_len * 2);
		if (data == NULL) {
			ret = BCME_NOMEM;
			goto fail;
		}

		if (get_ie_data((uchar *)val_p, data, strlen(val_p))) {
			fprintf(stderr, "Error parsing data arg\n");
			wl_qosmgmt_usage(WL_QOSMGMT_CMD_QOSMAP_IE);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}

		/* validation */
		if ((data[0] != DOT11_MNG_QOS_MAP_ID) ||
			(data[1] != (data_len - (uint16)BCM_TLV_HDR_SIZE))) {
			fprintf(stderr, "Error parsing data arg (data:%d:%d, len:%d)\n",
				data[0], data[1], data_len - (uint16)BCM_TLV_HDR_SIZE);
			wl_qosmgmt_usage(WL_QOSMGMT_CMD_QOSMAP_IE);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}

		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_QOSMAP_IE,
				data_len, data, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}
		iov_buf->len = buflen_start - buflen;
		iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

		ret = wlu_var_setbuf(wl, "qosmgmt", (void *)iov_buf, iovlen);
	}
fail:
	if (iov_buf) {
		free(iov_buf);
	}
	if (data) {
		free(data);
	}
	return ret;
}

static int
wl_qosmgmt_sub_cmd_stalist(void *wl, const wl_qosmgmt_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL;
	uint16 iovlen = 0;
	uint8 stacap = 0;
	uint8 *iov_resp = NULL;

	/* get next argv */
	val_p = *argv++;

	/* get only */
	if ((val_p != NULL) && (*argv == NULL)) {
		iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
		if (iov_buf == NULL) {
			return BCME_NOMEM;
		}
		iov_resp = (uint8 *)calloc(1, WLC_IOCTL_MAXLEN);
		if (iov_resp == NULL) {
			ret = BCME_NOMEM;
			goto fail;
		}

		/* fill header */
		iov_buf->version = WL_QOSMGMT_IOV_VERSION;
		iov_buf->id = cmd->cmd_id;

		pxtlv = (uint8 *)&iov_buf->data[0];
		buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

		stacap = strtoul(val_p, NULL, 0);
		if (stacap >= WL_STACAP_ID_LAST) {
			wl_qosmgmt_usage(WL_QOSMGMT_CMD_STALIST);
			ret = BCME_BADARG;
			goto fail;
		}
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_STACAP,
				sizeof(stacap), &stacap, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}
		iov_buf->len = buflen_start - buflen;
		iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

		ret = wlu_iovar_getbuf(wl, "qosmgmt", iov_buf, iovlen, iov_resp, WLC_IOCTL_MAXLEN);
		if ((ret == BCME_OK) && (iov_resp != NULL)) {
			wl_qosmgmt_process_iov_resp_buf(iov_resp, cmd->cmd_id,
					wl_qosmgmt_stalist_cbfn);
		}
	} else {
		wl_qosmgmt_usage(WL_QOSMGMT_CMD_STALIST);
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
wl_qosmgmt_sub_cmd_desc_ie(void *wl, const wl_qosmgmt_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL;
	uint16 iovlen = 0;
	uint8 *iov_resp = NULL;
	struct ether_addr mac = ether_null;

	/* get next argv */
	val_p = *argv++;

	/* get only */
	if ((val_p != NULL) && (*argv == NULL)) {
		iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
		if (iov_buf == NULL) {
			return BCME_NOMEM;
		}
		iov_resp = (uint8 *)calloc(1, WLC_IOCTL_MAXLEN);
		if (iov_resp == NULL) {
			ret = BCME_NOMEM;
			goto fail;
		}

		/* fill header */
		iov_buf->version = WL_QOSMGMT_IOV_VERSION;
		iov_buf->id = cmd->cmd_id;

		pxtlv = (uint8 *)&iov_buf->data[0];
		buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

		if (!wl_ether_atoe(val_p, &mac)) {
			ret = BCME_BADARG;
			goto fail;
		}
		buflen = buflen_start = WLC_IOCTL_SMLEN - sizeof(bcm_iov_buf_t);

		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_MACADDR,
				ETHER_ADDR_LEN, (uint8*)&mac, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}

		iov_buf->len = buflen_start - buflen;
		iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

		ret = wlu_iovar_getbuf(wl, "qosmgmt", iov_buf, iovlen, iov_resp, WLC_IOCTL_MAXLEN);
		if ((ret == BCME_OK) && (iov_resp != NULL)) {
			wl_qosmgmt_process_iov_resp_buf(iov_resp, cmd->cmd_id,
					wl_qosmgmt_desc_ie_cbfn);
		}
	} else {
		wl_qosmgmt_usage(WL_QOSMGMT_CMD_DESC_IE);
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
wl_qosmgmt_sub_cmd_mscs_terminate(void *wl, const wl_qosmgmt_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	char *val_p = NULL;
	uint16 iovlen = 0;
	uint8 *iov_resp = NULL;
	struct ether_addr mac = ether_null;

	/* get next argv */
	val_p = *argv++;

	/* set only */
	if ((val_p != NULL) && (*argv == NULL)) {
		iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
		if (iov_buf == NULL) {
			return BCME_NOMEM;
		}
		iov_resp = (uint8 *)calloc(1, WLC_IOCTL_MAXLEN);
		if (iov_resp == NULL) {
			ret = BCME_NOMEM;
			goto fail;
		}

		/* fill header */
		iov_buf->version = WL_QOSMGMT_IOV_VERSION;
		iov_buf->id = cmd->cmd_id;

		pxtlv = (uint8 *)&iov_buf->data[0];
		buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

		if (!wl_ether_atoe(val_p, &mac)) {
			ret = BCME_BADARG;
			goto fail;
		}
		buflen = buflen_start = WLC_IOCTL_SMLEN - sizeof(bcm_iov_buf_t);

		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_MACADDR,
				ETHER_ADDR_LEN, (uint8*)&mac, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}

		iov_buf->len = buflen_start - buflen;
		iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

		ret = wlu_iovar_getbuf(wl, "qosmgmt", iov_buf, iovlen, iov_resp, WLC_IOCTL_MAXLEN);
	} else {
		wl_qosmgmt_usage(WL_QOSMGMT_CMD_MSCS_TERMINATE);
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

/* Used by wl_qosmgmt_sub_cmd_mpdu_stats and wl_qosmgmt_sub_cmd_rts_stats */
static int
wl_qosmgmt_stats_get(void *wl, const wl_qosmgmt_sub_cmd_t *cmd, char **argv,
	bcm_xtlv_unpack_cbfn_t cbfn)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *iov_resp = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen, buflen_start, iovlen;
	uint8 noreset = 0;
	struct ether_addr filter_ea = ether_null;
	bool has_filter = FALSE;

	while (*argv) {
		if (!strncmp(*argv, "-noreset", sizeof("-noreset"))) {
			noreset = 1;
		} else if (!has_filter && wl_ether_atoe(*argv, &filter_ea)) {
			has_filter = TRUE;
		} else {
			fprintf(stderr, "%s: unknown option \"%s\"\n", cmd->name, *argv);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}
		argv++;
	}

	iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_SMLEN);
	if (iov_buf == NULL) {
		return BCME_NOMEM;
	}
	iov_resp = (uint8 *)calloc(1, WLC_IOCTL_MAXLEN);
	if (iov_resp == NULL) {
		ret = BCME_NOMEM;
		goto fail;
	}

	iov_buf->version = WL_QOSMGMT_IOV_VERSION;
	iov_buf->id = cmd->cmd_id;

	pxtlv = (uint8 *)&iov_buf->data[0];
	buflen = buflen_start = WLC_IOCTL_SMLEN - sizeof(bcm_iov_buf_t);

	/* NORESET is always packed first (kernel reads it from offset 0) */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_NORESET,
		sizeof(noreset), &noreset, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	/* Optional MAC filter packed second (kernel reads it from offset 8) */
	if (has_filter) {
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_MACADDR,
			ETHER_ADDR_LEN, (uint8 *)&filter_ea, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto fail;
		}
	}

	iov_buf->len = buflen_start - buflen;
	iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

	ret = wlu_iovar_getbuf(wl, "qosmgmt", iov_buf, iovlen, iov_resp, WLC_IOCTL_MAXLEN);
	if (ret == BCME_OK && iov_resp != NULL) {
		wl_qosmgmt_process_iov_resp_buf(iov_resp, cmd->cmd_id, cbfn);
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

/*
 * Shared unpack callback for both "wl qosmgmt mpdu_stats" and "wl qosmgmt rts_stats".
 * One XTLV entry is received per (STA, TID) pair; the TID column is printed.
 */
static int
wl_qosmgmt_stat_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);

	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
	case WL_QOSMGMT_XTLV_MPDU_STATS: {
		const wl_qosmgmt_mpdu_stats_t *e = (const wl_qosmgmt_mpdu_stats_t *)data;
		printf(MACF "  %3u  %12u  %12u\n",
			ETHERP_TO_MACF(&e->ea), e->tid,
			dtoh32(e->mpdu_success), dtoh32(e->mpdu_fail));
		break;
	}
	case WL_QOSMGMT_XTLV_RTS_STATS: {
		const wl_qosmgmt_rts_stats_t *e = (const wl_qosmgmt_rts_stats_t *)data;
		printf(MACF "  %3u  %12u  %12u\n",
			ETHERP_TO_MACF(&e->ea), e->tid,
			dtoh32(e->rts_success), dtoh32(e->rts_fail));
		break;
	}
	default:
		printf("%s: Unknown tlv %u\n", __FUNCTION__, type);
		break;
	}
	return BCME_OK;
}

static int
wl_qosmgmt_sub_cmd_mpdu_stats(void *wl, const wl_qosmgmt_sub_cmd_t *cmd, char **argv)
{
	printf("%-18s  %3s  %12s  %12s\n", "STA", "TID", "mpdu_success", "mpdu_fail");
	printf("%-18s  %3s  %12s  %12s\n",
		"------------------", "---", "------------", "------------");
	return wl_qosmgmt_stats_get(wl, cmd, argv, wl_qosmgmt_stat_cbfn);
}

static int
wl_qosmgmt_sub_cmd_rts_stats(void *wl, const wl_qosmgmt_sub_cmd_t *cmd, char **argv)
{
	printf("%-18s  %3s  %12s  %12s\n", "STA", "TID", "rts_success", "rts_fail");
	printf("%-18s  %3s  %12s  %12s\n",
		"------------------", "---", "------------", "------------");
	return wl_qosmgmt_stats_get(wl, cmd, argv, wl_qosmgmt_stat_cbfn);
}

/* Unpack callback for latency_stats GET response */
static int
wl_qosmgmt_latency_stats_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	UNUSED_PARAMETER(ctx);

	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
		case WL_QOSMGMT_XTLV_LATENCY_STATS:
			if (len >= sizeof(wl_latency_sta_stats_t)) {
				uint i, j;
				const wl_latency_sta_stats_t *stats =
					(const wl_latency_sta_stats_t *)data;
				printf("  TID mask:  0x%02x\n", stats->tid_mask);
				printf("  Histogram: %u bins, bounds:", stats->hist_cfg.num_bins);
				for (j = 0; j < (uint)(stats->hist_cfg.num_bins - 1u); j++) {
					printf("  %u", dtoh32(stats->hist_cfg.bounds[j]));
				}
				printf("  inf\n");
				printf("\ttid\tmax\tcount= [histogram]\n");
				for (i = 0; i < NUMPRIO; i++) {
					if (stats->tid_mask & 1 << i) {
						printf("\t%d,\t%d,\t%d= ", i,
							dtoh32(stats->tid[i].max),
							dtoh32(stats->tid[i].count));
						for (j = 0; j < stats->hist_cfg.num_bins; j++) {
							printf("%d%s",
								dtoh32(stats->tid[i].hist[j]),
								(j == stats->hist_cfg.num_bins - 1u)
									? "" : ": ");
						}
						printf("\n");
					}
				}
		}
		break;
	default:
		printf("%s: Unknown tlv %u\n", __FUNCTION__, type);
		break;
	}
	return BCME_OK;
}

/* Unpack and display one XTLV from a latency_hist_cfg GET response. */
static int
wl_qosmgmt_latency_hist_cfg_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	uint32 i, n;

	UNUSED_PARAMETER(ctx);

	if (data == NULL) {
		printf("%s: Bad argument !!\n", __FUNCTION__);
		return BCME_BADARG;
	}
	switch (type) {
	case WL_QOSMGMT_XTLV_LATENCY_HIST_NUM_BINS:
		printf("Num bins: %u\n", *data);
		break;
	case WL_QOSMGMT_XTLV_LATENCY_HIST_BOUNDS:
		n = (uint32)(len / sizeof(uint32));
		printf("Upper bounds (ms):");
		for (i = 0; i < n; i++) {
			printf("  %u", dtoh32(((const uint32 *)data)[i]));
		}
		printf("  inf\n");
		break;
	default:
		printf("%s: Unknown tlv %u\n", __FUNCTION__, type);
		break;
	}
	return BCME_OK;
}

/*
 * wl qosmgmt latency_hist_cfg
 *   Get: no arguments -> prints current global histogram configuration
 *   Set: <num_bins> <b1> [b2 ... b(num_bins-1)]
 *        num_bins in [WL_QOSMGMT_LATENCY_HIST_MIN_BINS..WL_QOSMGMT_LATENCY_HIST_MAX_BINS]
 *        bound values are strictly increasing upper bounds in ms;
 *        the last bin is implicitly bounded by infinity.
 */
static int
wl_qosmgmt_sub_cmd_latency_hist_cfg(void *wl, const wl_qosmgmt_sub_cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	uint16 iovlen = 0;
	char *val_p = NULL;
	uint8 num_bins = 0;
	unsigned long l_num_bins;
	uint32 bounds[WL_QOSMGMT_LATENCY_HIST_MAX_BINS - 1u];
	uint32 i;

	if (*argv == NULL) {
		/* GET: return the current configuration */
		return wl_qosmgmt_get_iov_resp(wl, cmd, wl_qosmgmt_latency_hist_cfg_cbfn);
	}

	/* SET */
	iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
	if (iov_buf == NULL) {
		return BCME_NOMEM;
	}

	iov_buf->version = WL_QOSMGMT_IOV_VERSION;
	iov_buf->id = cmd->cmd_id;
	pxtlv = (uint8 *)&iov_buf->data[0];
	buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

	/* First positional argument: num_bins */
	val_p = *argv++;
	if (!val_p || *val_p == '-') {
		fprintf(stderr, "%s: num_bins is required\n", __FUNCTION__);
		wl_qosmgmt_usage(WL_QOSMGMT_CMD_LATENCY_HIST_CFG);
		ret = BCME_USAGE_ERROR;
		goto fail;
	}
	l_num_bins = strtoul(val_p, NULL, 0);
	if (l_num_bins < WL_QOSMGMT_LATENCY_HIST_MIN_BINS ||
			l_num_bins > WL_QOSMGMT_LATENCY_HIST_MAX_BINS) {
		fprintf(stderr, "%s: num_bins %lu out of range [%u..%u]\n",
			__FUNCTION__, l_num_bins, WL_QOSMGMT_LATENCY_HIST_MIN_BINS,
			WL_QOSMGMT_LATENCY_HIST_MAX_BINS);
		ret = BCME_RANGE;
		goto fail;
	}
	num_bins = (uint8)l_num_bins;
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_LATENCY_HIST_NUM_BINS,
			sizeof(num_bins), &num_bins, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	/* Remaining positional arguments: (num_bins - 1) strictly increasing bound values */
	bzero(bounds, sizeof(bounds));
	for (i = 0; i < (uint32)(num_bins - 1u); i++) {
		val_p = *argv++;
		if (!val_p || *val_p == '-') {
			fprintf(stderr, "%s: expected %u bound value(s), got %u\n",
				__FUNCTION__, (uint32)(num_bins - 1u), i);
			wl_qosmgmt_usage(WL_QOSMGMT_CMD_LATENCY_HIST_CFG);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}
		bounds[i] = (uint32)strtoul(val_p, NULL, 0);
		if (i > 0u && bounds[i] <= bounds[i - 1u]) {
			fprintf(stderr,
				"%s: bounds must be strictly increasing"
				" (index %u: %u <= %u)\n",
				__FUNCTION__, i, bounds[i], bounds[i - 1u]);
			ret = BCME_BADARG;
			goto fail;
		}
	}

	/* Convert bounds to dongle (little-endian) wire format before packing */
	for (i = 0; i < (uint32)(num_bins - 1u); i++) {
		bounds[i] = htod32(bounds[i]);
	}

	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_LATENCY_HIST_BOUNDS,
			(uint16)((num_bins - 1u) * sizeof(uint32)),
			(const uint8 *)bounds, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	iov_buf->len = buflen_start - buflen;
	iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;
	ret = wlu_var_setbuf(wl, "qosmgmt", (void *)iov_buf, iovlen);
	if (ret == BCME_BUSY) {
		fprintf(stderr, "%s: cannot change histogram configuration while latency stats"
				" collection is in progress; remove all monitored STAs first"
				" (wl qosmgmt latency_stats -m <mac> -d)\n", __FUNCTION__);
	}

fail:
	if (iov_buf) {
		free(iov_buf);
	}
	return ret;
}

/*
 * wl qosmgmt latency_stats -m <mac> -t <tid_mask> [-d] [-r]
 *
 * Initiates latency stats collection for a station (default), displays current
 * stats if already monitoring, or removes the station from monitoring (-d).
 * Stats are always reset after each read (default true); -r makes this explicit.
 * All arguments may be specified in any order.
 */
static int
wl_qosmgmt_sub_cmd_latency_stats(void *wl, const wl_qosmgmt_sub_cmd_t *cmd, char **argv)
{
	miniopt_t to;
	const char *fn_name = "wl_qosmgmt_sub_cmd_latency_stats";
	int ret = BCME_OK, opt_err;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	uint16 iovlen = 0;
	uint8 *iov_resp = NULL;
	struct ether_addr ea;
	uint8 tid_mask = 0;
	uint8 op = WL_LATENCY_OP_ADD;
	bool mac_set = FALSE, tid_set = FALSE;

	if (*argv == NULL) {
		wl_qosmgmt_usage(WL_QOSMGMT_CMD_LATENCY_STATS);
		return BCME_USAGE_ERROR;
	}

	iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
	if (iov_buf == NULL) {
		return BCME_NOMEM;
	}
	iov_resp = (uint8 *)calloc(1, WLC_IOCTL_MAXLEN);
	if (iov_resp == NULL) {
		ret = BCME_NOMEM;
		goto fail;
	}

	/* fill header */
	iov_buf->version = WL_QOSMGMT_IOV_VERSION;
	iov_buf->id = cmd->cmd_id;

	pxtlv = (uint8 *)&iov_buf->data[0];
	buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

	/* Parse all arguments via miniopt; any order is accepted */
	miniopt_init(&to, fn_name, "dr", FALSE);
	while ((opt_err = miniopt(&to, argv)) != -1) {
		if (opt_err == 1) {
			ret = BCME_USAGE_ERROR;
			goto fail;
		}
		argv += to.consumed;

		/* -m / --mac : STA MAC address */
		if ((to.opt == 'm') || !strcmp(to.key, "mac")) {
			if (to.valstr == NULL) {
				fprintf(stderr, "%s: -m requires a MAC address\n", fn_name);
				ret = BCME_USAGE_ERROR;
				goto fail;
			}
			if (!wl_ether_atoe(to.valstr, &ea)) {
				fprintf(stderr, "%s: invalid MAC address '%s'\n",
					fn_name, to.valstr);
				ret = BCME_BADARG;
				goto fail;
			}
			mac_set = TRUE;
		}
		/* -t / --tid : TID bitmask */
		else if ((to.opt == 't') || !strcmp(to.key, "tid")) {
			if (to.valstr == NULL) {
				fprintf(stderr, "%s: -t requires a TID bitmask\n", fn_name);
				ret = BCME_USAGE_ERROR;
				goto fail;
			}
			tid_mask = (uint8)strtoul(to.valstr, NULL, 16);
			tid_set = TRUE;
		}
		/* -d / --del : delete station from monitoring */
		else if ((to.opt == 'd') || !strcmp(to.key, "del")) {
			op = WL_LATENCY_OP_DEL;
		}
		/* -r / --reset : reset stats after read (default true, option is explicit) */
		else if ((to.opt == 'r') || !strcmp(to.key, "reset")) {
			/* reset is always true by default; accepted for clarity */
		} else {
			fprintf(stderr, "%s: unrecognized option '%s'\n", fn_name, to.key);
			ret = BCME_BADARG;
			goto fail;
		}
	}

	/* Validate mandatory arguments */
	if (!mac_set) {
		fprintf(stderr, "%s: MAC address (-m) is required\n", fn_name);
		wl_qosmgmt_usage(WL_QOSMGMT_CMD_LATENCY_STATS);
		ret = BCME_USAGE_ERROR;
		goto fail;
	}
	if (!tid_set && (op == WL_LATENCY_OP_ADD)) {
		fprintf(stderr, "%s: TID mask (-t) is required when adding a station\n",
			fn_name);
		wl_qosmgmt_usage(WL_QOSMGMT_CMD_LATENCY_STATS);
		ret = BCME_USAGE_ERROR;
		goto fail;
	}

	/* Pack MAC address */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_MACADDR,
			ETHER_ADDR_LEN, (const uint8 *)&ea, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	/* Pack TID mask */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_LATENCY_TID_MASK,
			sizeof(tid_mask), &tid_mask, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	/* Pack operation (add / del) */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_LATENCY_OP,
			sizeof(op), &op, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	iov_buf->len = buflen_start - buflen;
	iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

	ret = wlu_iovar_getbuf(wl, "qosmgmt", iov_buf, iovlen, iov_resp, WLC_IOCTL_MAXLEN);
	if (ret != BCME_OK) {
		goto fail;
	}

	if (op == WL_LATENCY_OP_DEL) {
		printf("Station "MACF" removed from latency monitoring.\n", ETHER_TO_MACF(ea));
	} else {
		wl_qosmgmt_process_iov_resp_buf(iov_resp, cmd->cmd_id,
				wl_qosmgmt_latency_stats_cbfn);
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
