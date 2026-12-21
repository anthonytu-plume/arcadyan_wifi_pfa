/*
 * wl platcfg (pcf) command module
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
 * $Id: wluc_platcfg.c 877811 2026-08-23 21:37:16Z $
 */

#ifdef __linux__
#include <strings.h>
#endif

#include <wlioctl.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include "wlu_common.h"
#include "wlu.h"
#include <bcmiov.h>

typedef struct wl_pcf_sub_cmd wl_pcf_sub_cmd_t;
typedef struct wl_pcf_sub_cmd_output wl_pcf_sub_cmd_output_t;
typedef int (pcf_cmd_handler_t)(void *wl, wl_pcf_sub_cmd_t *cmd, int argc,
	char **argv, bool *is_set, uint8 *iov_data, uint16 *avail_len);
typedef void (pcf_help_handler_t) (void);
typedef int (pcf_output_handler_t)(const uint8 *data, uint16 len);

/* sub-command list entry */
struct wl_pcf_sub_cmd {
	char *name;
	pcf_cmd_handler_t *handler;
	uint16 cmd_id;
	uint16 type;
	uint8 version;
	pcf_help_handler_t *help;
};

/* sub-command output handler list entry */
struct wl_pcf_sub_cmd_output {
	uint16 cmd_id;
	pcf_output_handler_t *output;
};

/* main landing function */
static cmd_func_t wl_pcf_main;

/* sub-command callback functions */
static pcf_cmd_handler_t wl_pcf_subcmd_blob_ver;
static pcf_cmd_handler_t wl_pcf_subcmd_cmd_ver;
static pcf_cmd_handler_t wl_pcf_subcmd_dload;
static pcf_cmd_handler_t wl_pcf_subcmd_dload_status;
static pcf_cmd_handler_t wl_pcf_subcmd_dump_data;

/* help functions */
static pcf_help_handler_t wl_pcf_blob_ver_help_fn;
static pcf_help_handler_t wl_pcf_cmd_ver_help_fn;
static pcf_help_handler_t wl_pcf_dload_help_fn;
static pcf_help_handler_t wl_pcf_dload_status_help_fn;
static pcf_help_handler_t wl_pcf_dump_data_help_fn;

/* print/output functions */
static pcf_output_handler_t wl_pcf_print_blob_ver;
static pcf_output_handler_t wl_pcf_print_blob_ver_v2;
static pcf_output_handler_t wl_pcf_print_cmd_ver;
static pcf_output_handler_t wl_pcf_print_dump_data;
static pcf_output_handler_t wl_pcf_print_dump_data_v2;
static pcf_output_handler_t wl_pcf_print_dump_data_v3;
static pcf_output_handler_t wl_pcf_print_status;

#define PCF_CMD_USAGE	\
"Usage: wl platcfg <subcmd [options]>\n" \
"\t     subcmds: blobver, dload, dlstatus, dumpdata, ver\n\n" \
"\tFor more details on each command, issue 'wl platcfg <subcmd> -h'\n"

/* main command */
static cmd_t wl_pcf_cmds[] = {
	{"platcfg", wl_pcf_main, WLC_GET_VAR, WLC_SET_VAR, PCF_CMD_USAGE},
	{NULL, NULL, 0, 0, NULL}
};

/* sub-command table */
static wl_pcf_sub_cmd_t pcf_subcmd_list[] = {
	{"blobver", wl_pcf_subcmd_blob_ver, WL_PLATCFG_CMD_BLOB_VER, IOVT_BUFFER,
	0, wl_pcf_blob_ver_help_fn},
	{"dload", wl_pcf_subcmd_dload, WL_PLATCFG_CMD_DLOAD, IOVT_BUFFER,
	0, wl_pcf_dload_help_fn},
	{"dlstatus", wl_pcf_subcmd_dload_status, WL_PLATCFG_CMD_DLOAD_STATUS, IOVT_BUFFER,
	0, wl_pcf_dload_status_help_fn},
	{"dumpdata", wl_pcf_subcmd_dump_data, WL_PLATCFG_CMD_DUMP_DATA, IOVT_BUFFER,
	0, wl_pcf_dump_data_help_fn},
	{"ver", wl_pcf_subcmd_cmd_ver, WL_PLATCFG_CMD_VER, IOVT_BUFFER,
	0, wl_pcf_cmd_ver_help_fn},
	{NULL, NULL, 0, 0, 0, NULL}
};

/* sub-command output table */
static wl_pcf_sub_cmd_output_t pcf_subcmd_output_list[] = {
	{WL_PLATCFG_CMD_BLOB_VER, wl_pcf_print_blob_ver},
	{WL_PLATCFG_CMD_BLOB_VER_V2, wl_pcf_print_blob_ver_v2},
	{WL_PLATCFG_CMD_DLOAD_STATUS, wl_pcf_print_status},
	{WL_PLATCFG_CMD_DUMP_DATA, wl_pcf_print_dump_data},
	{WL_PLATCFG_CMD_DUMP_DATA_V2, wl_pcf_print_dump_data_v2},
	{WL_PLATCFG_CMD_DUMP_DATA_V3, wl_pcf_print_dump_data_v3},
	{WL_PLATCFG_CMD_VER, wl_pcf_print_cmd_ver}
};

static char *buf;

/* module initialization */
void
wluc_platcfg_module_init(void)
{
	/* get the global buf */
	buf = wl_get_buf();

	/* register main command */
	wl_module_cmds_register(wl_pcf_cmds);
}

static wl_pcf_sub_cmd_t *
wl_pcf_get_subcmd_info_by_name(const char *name)
{
	wl_pcf_sub_cmd_t *subcmd_info = pcf_subcmd_list;

	/* find the wl_pcf_sub_cmd_t list entry corresponding to the name param */
	while (subcmd_info->name != NULL) {
		if (!stricmp(subcmd_info->name, name)) {
			return subcmd_info;
		}
		subcmd_info++;
	}

	return NULL;
}

static int
wl_pcf_get_arg_count(char **argv)
{
	int count = 0;
	while (*argv != NULL) {
		if (strcmp(*argv, WL_IOV_BATCH_DELIMITER) == 0) {
			break;
		}
		argv++;
		count++;
	}

	return count;
}

static char *
wl_pcf_get_cmd_name(uint16 cmd_id)
{
	wl_pcf_sub_cmd_t *pcf_cmd = &pcf_subcmd_list[0];

	while (pcf_cmd->name != NULL) {
		if (pcf_cmd->cmd_id == cmd_id) {
			return pcf_cmd->name;
		}
		pcf_cmd++;
	}
	return NULL;
}

static int
wl_pcf_get_version(void *wl, uint16 *version)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *iov_resp = NULL;

	iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_SMLEN * sizeof(*iov_buf));
	if (iov_buf == NULL) {
		ret = BCME_NOMEM;
		goto done;
	}
	iov_resp = (uint8 *)calloc(1, WLC_IOCTL_MEDLEN);
	if (iov_resp == NULL) {
		ret = BCME_NOMEM;
		goto done;
	}
	/* fill header */
	iov_buf->id = WL_PLATCFG_CMD_VER;

	ret = wlu_iovar_getbuf(wl, "platcfg", iov_buf, WLC_IOCTL_SMLEN, iov_resp, WLC_IOCTL_MEDLEN);
	if ((ret == BCME_OK) && (iov_resp != NULL)) {
		bcm_iov_buf_t *p_resp = (bcm_iov_buf_t *)iov_resp;
		wl_platcfg_ver_t *cmd_ver = (wl_platcfg_ver_t *)p_resp->data;
		*version = cmd_ver->ver;
	}

done:
	if (iov_buf) {
		free(iov_buf);
	}
	if (iov_resp) {
		free(iov_resp);
	}
	return ret;
}

static int
wl_pcf_print_cmd_ver(const uint8 *data, uint16 len)
{
	wl_platcfg_ver_t *cmd_ver = (wl_platcfg_ver_t *)data;

	if (len < sizeof(*cmd_ver)) {
		return BCME_BADLEN;
	} else {
		printf("PlatCfg Module command version: %d\n\n", cmd_ver->ver);
		return BCME_OK;
	}
}

static void
wl_pcf_dump_antgain(wl_antgain6g_list_t *list)
{
	wl_antgain6g_t *antgain;
	uint i;

	printf("6GHz Directional Gain values (in dBi)\n");
	printf("Number of subbands: %d\n\n", list->num_sets);

	for (i = 0; i < list->num_sets; i++) {
		antgain = &list->antgain[i];
		printf("%d - %d MHz:\n", antgain->start_freq, antgain->end_freq);
		printf("  Correlated signals:\t%.2f\n", (float)antgain->corr_gain/100);
		printf("  Uncorrelated signals:\t%.2f\n", (float)antgain->uncorr_gain/100);

		antgain++;
	}
	printf("\n");
}

static void
wl_pcf_dump_antgain_v2(wl_antgain6g_datalist_v2_t *list)
{
	wl_antgain6g_data_v2_t *antgain = (wl_antgain6g_data_v2_t *)(list->antg);
	uint i, j;

	printf("6GHz Directional Gain values (in dBi)\n");
	printf("Number of subbands: %d\n\n", list->n_antg);

	for (i = 0; i < list->n_antg; i++) {
		printf("%d - %d MHz:\n", antgain->start_freq, antgain->end_freq);
		printf("  Correlated signals:\t%.2f\n", (float)antgain->corr_gain/100);
		printf("  Uncorrelated signals:\t%.2f\n", (float)antgain->uncorr_gain/100);

		printf("  Individual AntGain:\t");
		for (j = 0; j < WL_ANTG_MAX_ANTS_V2; j++) {
			printf("%.2f   ", (float)antgain->ag_val[j]/100);
		}
		printf("\n");
		antgain++;
	}
}

static void
wl_pcf_dump_antgain_v3(wl_antgain6g_datalist_v2_t *list)
{
	wl_antgain6g_data_v3_t *antgain = (wl_antgain6g_data_v3_t *)(list->antg);
	uint i, j, h;
	uint num_ants;

	printf("6GHz Directional Gain values (in dBi)\n");
	printf("Number of subbands: %d\n\n", list->n_antg);

	for (i = 0; i < list->n_antg; i++) {
		printf("%d - %d MHz:\n", antgain->start_freq, antgain->end_freq);

		num_ants = antgain->num_ants;
		printf("Number of antenna: %d\n", num_ants);

		printf("  Correlated signals:\t");
		for (h = 0; h < num_ants - 1; h++) {
			printf("%.2f    ", (float)antgain->corr_gain[h]/100);
		}
		printf("\n");

		printf("  Uncorrelated signals:\t");
		for (h = 0; h < num_ants - 1; h++) {
			printf("%.2f    ", (float)antgain->uncorr_gain[h]/100);
		}
		printf("\n");

		printf("  Individual AntGain:\t");
		for (j = 0; j < num_ants; j++) {
			printf("%.2f   ", (float)antgain->ag_val[j]/100);
		}
		printf("\n");

		antgain++;
	}
}

static int
wl_pcf_print_blob_ver_xtlv(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	UNUSED_PARAMETER(ctx);
	UNUSED_PARAMETER(len);

	switch (type) {
	case WL_PLATCFG_XTLV_SEG_TITLE:
		printf("  Title: %s\n", (char *)data);
		break;
	case WL_PLATCFG_XTLV_SEG_CREATION:
		printf("  Creation: %s\n", (char *)data);
		break;
	default:
		return BCME_UNSUPPORTED;
	}
	return BCME_OK;
}

static int
wl_pcf_print_blob_ver(const uint8 *data, uint16 len)
{
	int res = BCME_OK;
	wl_platcfg_blob_ver_t *blob_ver = (wl_platcfg_blob_ver_t *)data;
	wl_platcfg_seg_ver_t *seg_ver = (wl_platcfg_seg_ver_t *)blob_ver->ver;
	uint8 *p = (uint8 *)data;
	uint16 rlen = len - sizeof(*blob_ver);
	uint i;

	if (!len) {
		printf("PlatCfg: Blob not loaded\n");
		goto done;
	}

	if (len < sizeof(*blob_ver) + (blob_ver->count * sizeof(*seg_ver))) {
		res = BCME_BUFTOOSHORT;
		goto done;
	}

	p += sizeof(*blob_ver);
	for (i = 0; i < blob_ver->count; i++) {
		if (seg_ver->type == WL_PLATCFG_SEGTYPE_ANTGAIN) {
			uint j;

			printf("Blob segment: 6GHz Antenna Gain\n");

			p += sizeof(*seg_ver);
			for (j = 0; j < seg_ver->num_tlvs; j++) {
				bcm_xtlv_t *tlv = (bcm_xtlv_t *)p;
				uint16 tlv_len = BCM_XTLV_HDR_SIZE + BCM_XTLV_LEN(tlv);
				if (rlen < tlv_len) {
					res = BCME_BUFTOOSHORT;
					goto done;
				}

				res = wl_pcf_print_blob_ver_xtlv(NULL, tlv->data, BCM_XTLV_ID(tlv),
					BCM_XTLV_LEN(tlv));
				if (res != BCME_OK) {
					goto done;
				}

				p += tlv_len;
				rlen -= tlv_len;
			}

		} else {
			res = BCME_ERROR;
			goto done;
		}

		seg_ver = (wl_platcfg_seg_ver_t *)p;
	}

done:
	return res;
}

static int
wl_pcf_print_seg_metadata(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	BCM_REFERENCE(ctx);
	wl_platcfg_seg_metadata_v2_t *mdata = (wl_platcfg_seg_metadata_v2_t *)data;
	uint8 *p = (uint8 *)data;
	int res;

	if (type != WL_PLATCFG_XTLV_SEG_METADATA) {
		res = BCME_UNSUPPORTED;
	} else {
		p += sizeof(*mdata);
		res = bcm_unpack_xtlv_buf(NULL, (const uint8 *)p,
			len - sizeof(*mdata), BCM_IOV_CMD_OPT_ALIGN32,
			wl_pcf_print_blob_ver_xtlv);

		printf("  Binary Version: %d\n", mdata->format);
	}
	return res;
}

static int
wl_pcf_print_blob_ver_v2(const uint8 *data, uint16 len)
{
	int res = BCME_OK;
	wl_platcfg_blobver_v2_t *blob_ver = (wl_platcfg_blobver_v2_t *)data;
	wl_platcfg_seg_metadata_v2_t *seg_mdata;
	uint8 *p = (uint8 *)data;

	if (len < sizeof(*blob_ver) + (blob_ver->n_metadata * sizeof(*seg_mdata))) {
		res = BCME_BUFTOOSHORT;
		goto done;
	}

	printf("Blob segment: 6GHz Antenna Gain\n");

	p += sizeof(*blob_ver);
	res = bcm_unpack_xtlv_buf(NULL, (const uint8 *)p,
		len - sizeof(*blob_ver), BCM_IOV_CMD_OPT_ALIGN32,
		wl_pcf_print_seg_metadata);

	printf("\n");
done:
	return res;
}

static int
wl_pcf_print_status(const uint8 *data, uint16 len)
{
	wl_platcfg_seg_status_t *seg_status;
	wl_platcfg_dload_status_t *dload_status = (wl_platcfg_dload_status_t *)data;
	uint i;

	if (!len) {
		printf("No status info available\n");
		return BCME_ERROR;
	}

	if (len < sizeof(dload_status) + (dload_status->count * sizeof(*seg_status))) {
		return BCME_BUFTOOSHORT;
	}

	printf("Blob Download Status: ");
	if (dload_status->blob_status == 0) {
		printf("SUCCESS\n");
	} else {
		printf("FAIL, %d\n", dload_status->blob_status);
	}

	for (i = 0; i < dload_status->count; i++) {
		seg_status = &dload_status->status[i];
		if (seg_status->type == WL_PLATCFG_SEGTYPE_ANTGAIN) {
			printf("6GHz Antenna Gain: ");
			if (seg_status->status == 0) {
				printf("SUCCESS\n");
			} else {
				printf("FAIL, %d\n", seg_status->status);
			}
		} else {
			return BCME_UNSUPPORTED;
		}
	}

	printf("\n");
	return BCME_OK;
}

#ifdef WL_ANTGAIN6G_SUBBANDS_3
#define PCF_NUM_SUBBANDS 3u
#else
#define PCF_NUM_SUBBANDS 6u
#endif /* WL_ANTGAIN6G_SUBBANDS_3 */

static int
wl_pcf_print_dump_data(const uint8 *data, uint16 length)
{
	int res = BCME_OK, len = length;
	bcm_xtlv_t *tlv = (bcm_xtlv_t *)data;
	wl_platcfg_dump_data_t *dump;
	wl_antgain6g_list_t *list;
	uint16 tlv_len = 0;

	if (!len) {
		printf("PlatCfg: Blob not loaded\n");
		return BCME_OK;
	}

	/* process TLVs */
	for (; tlv; tlv = bcm_next_xtlv(tlv, &len, BCM_XTLV_OPTION_ALIGN32)) {
		if (!bcm_valid_xtlv(tlv, len, BCM_XTLV_OPTION_ALIGN32)) {
			res = BCME_BADLEN;
			goto done;
		}

		switch (BCM_XTLV_ID(tlv)) {
		case WL_PLATCFG_XTLV_DUMP_DATA:
			tlv_len = BCM_XTLV_LEN(tlv);
			if (tlv_len < sizeof(*dump)) {
				res = BCME_BADLEN;
				goto done;
			}

			dump = (wl_platcfg_dump_data_t *)tlv->data;

			if (dump->type == WL_PLATCFG_SEGTYPE_ANTGAIN) {
				list = (wl_antgain6g_list_t *)dump->data;
				if (list->num_sets > PCF_NUM_SUBBANDS) {
					res = BCME_ERROR;
					goto done;
				}

				wl_pcf_dump_antgain(list);
			} else {
				res = BCME_ERROR;
				goto done;
			}
			break;
		default:
			res = BCME_UNSUPPORTED;
			goto done;
		}
	}
done:
	return res;
}

static int
wl_pcf_print_seg_dump_xtlv(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	BCM_REFERENCE(ctx);
	BCM_REFERENCE(len);

	int res = BCME_OK;
	wl_antgain6g_datalist_v2_t *list;

	switch (type) {
	case WL_PLATCFG_XTLV_DUMP_ANTGAIN:
		list = (wl_antgain6g_datalist_v2_t *)data;
		if (list->n_antg != PCF_NUM_SUBBANDS) {
			res = BCME_ERROR;
			goto done;
		}
		wl_pcf_dump_antgain_v2(list);
		break;
	default:
		return BCME_UNSUPPORTED;
	}
done:
	return res;
}

static int
wl_pcf_print_dump_data_v2(const uint8 *data, uint16 length)
{
	int res = BCME_OK;
	wl_platcfg_dump_v2_t *dump = (wl_platcfg_dump_v2_t *)data;
	uint8 *p = (uint8 *)data;

	if (length < sizeof(*dump)) {
		res = BCME_BUFTOOSHORT;
		goto done;
	}

	p += sizeof(*dump);
	res = bcm_unpack_xtlv_buf(NULL, (const uint8 *)p,
		length - sizeof(*dump), BCM_IOV_CMD_OPT_ALIGN32,
		wl_pcf_print_seg_dump_xtlv);

	printf("\n");
done:
	return res;
}

static int
wl_pcf_print_seg_dump_xtlv_v3(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	BCM_REFERENCE(ctx);
	BCM_REFERENCE(len);

	int res = BCME_OK;
	wl_antgain6g_datalist_v2_t *list;

	switch (type) {
	case WL_PLATCFG_XTLV_DUMP_ANTGAIN:
		list = (wl_antgain6g_datalist_v2_t *)data;
		if (list->n_antg != PCF_NUM_SUBBANDS) {
			res = BCME_ERROR;
			goto done;
		}
		/* Antgain format version is 3 */
		wl_pcf_dump_antgain_v3(list);
		break;
	default:
		return BCME_UNSUPPORTED;
	}
done:
	return res;
}

/*
 * platcfg module version 4 supports 4x4 antgain extension.
 * Also the 4x4 extension follows antgain format version 3.
 */
static int
wl_pcf_print_dump_data_v3(const uint8 *data, uint16 length)
{
	int res = BCME_OK;
	wl_platcfg_dump_v2_t *dump = (wl_platcfg_dump_v2_t *)data;
	uint8 *p = (uint8 *)data;

	if (length < sizeof(*dump)) {
		res = BCME_BUFTOOSHORT;
		goto done;
	}

	p += sizeof(*dump);
	res = bcm_unpack_xtlv_buf(NULL, (const uint8 *)p,
		length - sizeof(*dump), BCM_IOV_CMD_OPT_ALIGN32,
		wl_pcf_print_seg_dump_xtlv_v3);

	printf("\n");
done:
	return res;
}

/*
 *  a cbfn function, displays bcm_xtlv variables rcvd in get ioctl's xtlv buffer.
 *  it can process GET result for all platcfg commands, provided that
 *  XTLV types (AKA the explicit xtlv types) packed into the ioctl buff
 *  are unique across all  ioctl commands
 */
static int
wl_pcf_resp_iovars_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	int res = BCME_NOTFOUND;
	bcm_iov_batch_buf_t *b_resp = (bcm_iov_batch_buf_t *)ctx;
	int32 status;
	uint16 cmd_rsp_len, i;
	char *cmd_name;
	wl_pcf_sub_cmd_output_t *tbl = pcf_subcmd_output_list;

	/* if all tlvs are parsed, we should not be here */
	if (b_resp->count == 0) {
		return BCME_BADLEN;
	}

	/*  cbfn params may be used in f/w */
	if (len < sizeof(status)) {
		return BCME_BUFTOOSHORT;
	}

	/* first 4 bytes consists status */
	status = dtoh32(*(uint32 *)data);

	data = data + sizeof(status);
	cmd_rsp_len = len - sizeof(status);

	/* If status is non zero */
	if (status != BCME_OK) {
		if ((cmd_name = wl_pcf_get_cmd_name(type)) == NULL) {
			printf("Undefined command type %04x len %04x\n", type, len);
		} else {
			printf("%s failed, status: %04x\n", cmd_name, status);
		}
		return status;
	}
	if (!cmd_rsp_len) {
		if (b_resp->is_set) {
			/* Set cmd resp may have only status, so len might be zero.
			 * just decrement batch resp count
			 */
			goto counter;
		}
	}

	/* invoke function to print output for this subcommand */
	for (i = 0; i < sizeof(pcf_subcmd_output_list) /
			sizeof(*pcf_subcmd_output_list); i++) {
		if (tbl->cmd_id == type) {
			res = tbl->output(data, cmd_rsp_len);
			break;
		}
		tbl++;
	}

counter:
	if (b_resp->count > 0) {
		b_resp->count--;
	}

	if (!b_resp->count) {
		res = BCME_IOV_LAST_CMD;
	}

	return res;
}

static int
wl_pcf_process_resp_buf(void *iov_resp, uint16 max_len, uint8 is_set)
{
	int res = BCME_UNSUPPORTED;
	uint16 version;
	uint16 tlvs_len;

	/* Check for version */
	version = dtoh16(*(uint16 *)iov_resp);
	if (version & (BCM_IOV_XTLV_VERSION | BCM_IOV_BATCH_MASK)) {
		bcm_iov_batch_buf_t *p_resp = (bcm_iov_batch_buf_t *)iov_resp;

		if (!p_resp->count) {
			res = BCME_RANGE;
			goto done;
		}
		p_resp->is_set = is_set;
		/* number of tlvs count */
		tlvs_len = max_len - OFFSETOF(bcm_iov_batch_buf_t, cmds[0]);
		/* Extract the tlvs and print their resp in cb fn */
		res = bcm_unpack_xtlv_buf((void *)p_resp, (const uint8 *)&p_resp->cmds[0],
			tlvs_len, BCM_IOV_CMD_OPT_ALIGN32, wl_pcf_resp_iovars_cbfn);

		if (res == BCME_IOV_LAST_CMD) {
			res = BCME_OK;
		}
	}
	/* else non-batch not supported */
done:
	return res;
}

static int
wl_pcf_do_ioctl(void *wl, void *sbioc, uint16 iocsz, uint8 is_set)
{
	/* for gets we only need to pass ioc header */
	uint8 *iocresp = NULL;
	uint8 *resp = NULL;
	char *iov = "platcfg";
	int res;

	if ((iocresp = calloc(1, WLC_IOCTL_MAXLEN)) == NULL) {
		printf("Failed to calloc %d bytes\n", WLC_IOCTL_MAXLEN);
		return BCME_NOMEM;
	}

	if (is_set) {
		int iov_len = strlen(iov) + 1;

		/* send setbuf pcf iovar */
		res = wlu_iovar_setbuf(wl, iov, sbioc, iocsz, iocresp, WLC_IOCTL_MAXLEN);
		/* iov string is not received in set command resp buf */
		resp = &iocresp[iov_len];
	} else {
		/* send getbuf pcf iovar */
		res = wlu_iovar_getbuf(wl, iov, sbioc, iocsz, iocresp, WLC_IOCTL_MAXLEN);
		resp = iocresp;
	}
	/*  check the response buff  */
	if (!is_set && (res == BCME_OK) && (resp != NULL)) {
		res = wl_pcf_process_resp_buf(resp, WLC_IOCTL_MAXLEN, is_set);
	}

	free(iocresp);
	return res;
}

static int
wl_pcf_main(void *wl, cmd_t *cmd, char **argv)
{
	int err = BCME_USAGE_ERROR, argc = 0;
	wl_pcf_sub_cmd_t *pcf_cmd = NULL;
	bcm_iov_batch_buf_t *b_buf = NULL;
	bool is_set = TRUE;
	bool first_cmd_req = is_set;
	uint16 iov_len, iov_len_start, subcmd_len, pcf_cmd_data_len;
	uint8 *p_iov_buf;
	const char *name_subcmd;

	BCM_REFERENCE(cmd);

	/* skip "platcfg" cmd name and onto subcmd name */
	argv++;

	if (*argv) {
		if (!strcmp(*argv, "-h") || !strcmp(*argv, "help"))  {
			printf("%s\n", cmd->help);
			err = BCME_OK;
			goto done;
		}
	}

	 /* calloc iov buf memory */
	b_buf = (bcm_iov_batch_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
	if (b_buf == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

	/* fill batch buf header */
	b_buf->version = htol16(BCM_IOV_XTLV_VERSION | BCM_IOV_BATCH_MASK);
	b_buf->count = 0;

	/* update buf len and pointer */
	iov_len = iov_len_start = WLC_IOCTL_MEDLEN;
	iov_len -= OFFSETOF(bcm_iov_batch_buf_t, cmds[0]);
	p_iov_buf = (uint8 *)(&b_buf->cmds[0]);

	/* process sub command */
	while (*argv != NULL) {
		bcm_iov_batch_subcmd_t *sub_cmd =
			(bcm_iov_batch_subcmd_t *)p_iov_buf;
		sub_cmd->u.options = htol32(BCM_XTLV_OPTION_ALIGN32);

		name_subcmd = *(argv++);

		/* look up sub command info */
		pcf_cmd = wl_pcf_get_subcmd_info_by_name(name_subcmd);
		if (!pcf_cmd) {
			printf("Unknown platcfg command - '%s'\n\n", name_subcmd);
			err = BCME_UNSUPPORTED;
			goto done;
		}

		/* get arg count for sub command */
		argc = wl_pcf_get_arg_count(argv);

		/* help option */
		if (argc == 1 && (!strcmp(*argv, "-h") || (!strcmp(*argv, "help")))) {
			pcf_cmd->help();
			err = BCME_OK;
			goto done;
		}

		/* update buf len, which is sub command data avail len */
		iov_len -= OFFSETOF(bcm_iov_batch_subcmd_t, data);
		subcmd_len = iov_len;

		/* invoke pcf sub-command handler */
		err = pcf_cmd->handler(wl, pcf_cmd, argc, argv, &is_set,
				(uint8 *)&sub_cmd->data[0], &subcmd_len);
		if (err != BCME_OK) {
			goto done;
		}

		/* calculate used buf len for sub command data */
		pcf_cmd_data_len = (iov_len - subcmd_len);

		/*
		 * In Batched commands, sub-commands TLV length
		 * includes size of options as well. Because,
		 * options are considered as part bcm xtlv data
		 */
		pcf_cmd_data_len += sizeof(sub_cmd->u.options);

		/*
		 * Data buffer is set NULL, because sub-cmd
		 * tlv data is already filled by command handler
		 * and no need of memcpy.
		 */
		err = bcm_pack_xtlv_entry(&p_iov_buf, &iov_len, pcf_cmd->cmd_id,
			pcf_cmd_data_len, NULL, BCM_XTLV_OPTION_ALIGN32);

		/*
		 * iov_len is already compensated before sending
		 * the buffer to cmd handler.
		 * xtlv hdr and options size are compensated again
		 * in bcm_pack_xtlv_entry().
		 */
		iov_len += OFFSETOF(bcm_iov_batch_subcmd_t, data);
		if (err == BCME_OK) {
			/* Note whether first command is set/get */
			if (!b_buf->count) {
				first_cmd_req = is_set;
			} else if (first_cmd_req != is_set) {
				/* Returning error, if sub-sequent commands req is
				 * not same as first_cmd_req type.
				 */
				 err = BCME_UNSUPPORTED;
				 break;
			}

			/* bump sub-command count */
			b_buf->count++;
			/* No more commands to parse */
			if (*argv == NULL) {
				break;
			}
			/* Still un parsed arguments exist and
			 * immediate argument to parse is not
			 * a BATCH_DELIMITER
			 */
			while (*argv != NULL) {
				if (strcmp(*argv, WL_IOV_BATCH_DELIMITER) == 0) {
					/* skip BATCH_DELIMITER i.e "+" */
					argv++;
					break;
				}
				argv++;
			}
		} else {
			printf("Error handling sub-command %d\n", err);
			break;
		}
	}

	/* Command usage error handling case */
	if (err != BCME_OK) {
		goto done;
	}
	iov_len = iov_len_start - iov_len;

	/* Dispatch iovar */
	err = wl_pcf_do_ioctl(wl, (void *)b_buf, iov_len, is_set);

done:
	if (err != BCME_OK) {
		printf("wl_pcf_main: err %d\n", err);
		if (pcf_cmd) {
			pcf_cmd->help();
		}
	}
	if (b_buf) {
		free(b_buf);
	}
	return err;
}

static int
wl_pcf_subcmd_blob_ver(void *wl, wl_pcf_sub_cmd_t *cmd, int argc,
	char **argv, bool *is_set, uint8 *iov_data, uint16 *avail_len)
{
	BCM_REFERENCE(wl);
	BCM_REFERENCE(cmd);
	BCM_REFERENCE(iov_data);
	BCM_REFERENCE(avail_len);

	/* verify no other parameters were given */
	if (*argv == NULL || (argc == 0)) {
		*is_set = FALSE;
		int err;
		uint16 mod_ver;
		err = wl_pcf_get_version(wl, &mod_ver);
		if (err == BCME_OK) {
			if (mod_ver == WL_PLATCFG_CMD_VER_V2 ||
				mod_ver == WL_PLATCFG_CMD_VER_V4) {
				/* V4 is for 6G antgain 4x4 extension. */
				cmd->cmd_id = WL_PLATCFG_CMD_BLOB_VER_V2;
			}
		}
		return err;
	} else {
		printf("platcfg blobver is GET only\n");
		return BCME_BADOPTION;
	}
}

static int
wl_pcf_subcmd_cmd_ver(void *wl, wl_pcf_sub_cmd_t *cmd, int argc,
	char **argv, bool *is_set, uint8 *iov_data, uint16 *avail_len)
{
	BCM_REFERENCE(wl);
	BCM_REFERENCE(cmd);
	BCM_REFERENCE(iov_data);
	BCM_REFERENCE(avail_len);

	/* verify no other parameters were given */
	if (*argv == NULL || (argc == 0)) {
		*is_set = FALSE;
		return BCME_OK;
	} else {
		printf("platcfg ver is GET only\n");
		return BCME_BADOPTION;
	}
}

static int
wl_pcf_subcmd_dload_ext(char *blob_data, uint blob_len,
	uint8 *iov_data, uint16 *avail_len)
{
	wl_platcfg_dload_t *dload = (wl_platcfg_dload_t *)iov_data;
	uint16 dload_len = sizeof(*dload) + blob_len;

	/* adjust dload_len for alignment */
	dload_len += (4u - (dload_len % 4u));

	if (*avail_len < dload_len) {
		printf("File too large %d\n", blob_len);
	}

	dload->flags = DL_BEGIN | DL_END;
	dload->data_len = blob_len;
	(void)memcpy_s(dload->data, *avail_len, blob_data, blob_len);

	*avail_len -= dload_len;

	return BCME_OK;
}

static int
wl_pcf_subcmd_dload_status(void *wl, wl_pcf_sub_cmd_t *cmd, int argc,
	char **argv, bool *is_set, uint8 *iov_data, uint16 *avail_len)
{
	BCM_REFERENCE(wl);
	BCM_REFERENCE(cmd);
	BCM_REFERENCE(iov_data);
	BCM_REFERENCE(avail_len);

	/* verify no other parameters were given */
	if (*argv == NULL || (argc == 0)) {
		*is_set = FALSE;
		return BCME_OK;
	} else {
		printf("platcfg dload_status is GET only\n");
		return BCME_BADOPTION;
	}
}

static int
wl_pcf_subcmd_dump_data(void *wl, wl_pcf_sub_cmd_t *cmd, int argc,
	char **argv, bool *is_set, uint8 *iov_data, uint16 *avail_len)
{
	BCM_REFERENCE(wl);
	BCM_REFERENCE(cmd);
	BCM_REFERENCE(iov_data);
	BCM_REFERENCE(avail_len);

	/* verify no other parameters were given */
	if (*argv == NULL || (argc == 0)) {
		*is_set = FALSE;
		int err;
		uint16 mod_ver;
		err = wl_pcf_get_version(wl, &mod_ver);
		if (err == BCME_OK) {
			if (mod_ver == WL_PLATCFG_CMD_VER_V2) {
				cmd->cmd_id = WL_PLATCFG_CMD_DUMP_DATA_V2;
			} else if (mod_ver == WL_PLATCFG_CMD_VER_V4) {
				/* V4 is for 6G antgain 4x4 extension. */
				cmd->cmd_id = WL_PLATCFG_CMD_DUMP_DATA_V3;
			} else {
				err = BCME_VERSION;
				printf("version %d isn't supported\n",
					cmd->cmd_id);
			}
		}
		return err;
	} else {
		printf("platcfg dumpdata is GET only\n");
		return BCME_BADOPTION;
	}
}

#define PCF_INPUT_FILE_MIN_LEN 32u
static const char blob_magic_string[] = {'B', 'L', 'O', 'B'};

static int
wl_pcf_subcmd_dload(void *wl, wl_pcf_sub_cmd_t *cmd, int argc,
	char **argv, bool *is_set, uint8 *iov_data, uint16 *avail_len)
{
	int err = BCME_OK;
	FILE *fp;
	char *fname;
	unsigned long status = 0;
	char *blob_data = NULL;
	uint blob_len;
	int file_len;

	BCM_REFERENCE(wl);
	BCM_REFERENCE(cmd);
	BCM_REFERENCE(iov_data);
	BCM_REFERENCE(avail_len);

	/* check that only 1 argument was given  */
	if (*argv == NULL || (argc != 1u)) {
		return BCME_BADOPTION;
	}

	*is_set = TRUE;
	fname = *argv;

	/* Open the platcfg blob data file */
	if (!(fp = fopen(fname, "rb"))) {
		printf("Unable to open input file %s\n", fname);
		err = BCME_BADARG;
		goto error;
	}

	/* fstat is a linux/unix, not a stdio function. This is replaced everywhere with function
	 * fsize() which calls fseek(fp, 0L, SEEK_END), ftell(fp), fseek(fp, 0L, SEEK_SET) sequence
	 * to determine the file size.
	 */
	if ((file_len = fsize(fp)) < 0) {
		printf("fseek or ftell on input file %s\n", fname);
		err = BCME_ERROR;
		goto error;
	}
	blob_len = (uint)file_len;

	if (blob_len == 0) {
		printf("Input file %s is empty (i.e. zero length)\n", fname);
		err = BCME_ERROR;
		goto error;
	}

	blob_data = calloc(1, blob_len);
	if (blob_data == NULL) {
		printf("Unable to allocate %u bytes based on input file size!\n", blob_len);
		err = BCME_NOMEM;
		goto error;
	}

	status = fread(blob_data, 1u, blob_len, fp);

	if (status != blob_len) {
		printf("Read of input file %s wasn't good based on fstat size %u\n",
			fname, blob_len);
		err = BCME_ERROR;
		goto error;
	}

	/* Basic sanity check on size. Make sure there is enough for any magic string plus
	 * a little more for good measure.
	 */
	if (status < PCF_INPUT_FILE_MIN_LEN) {
		printf("Size of input file %s is less than %d bytes."
			"  This can't be a pcf file!\n", fname, PCF_INPUT_FILE_MIN_LEN);
		err = BCME_ERROR;
		goto error;
	} else if (status != blob_len) {
		printf("read of input file %s wasn't good based on fstat size %u\n",
			fname, blob_len);
		err = BCME_ERROR;
		goto error;
	}

	if (memcmp(blob_data, blob_magic_string, sizeof(blob_magic_string)) == 0) {
		/* MSF packaged file? They start with magic string 'BLOB' */
		printf("Downloading platform config data file %s\n", fname);
		err = wl_pcf_subcmd_dload_ext(blob_data, blob_len, iov_data, avail_len);
	} else {
		printf("input file is missing PlatCfg file magic string\n");
		err = BCME_ERROR;
	}

error:
	if (blob_data) {
		free(blob_data);
	}
	if (fp) {
		fclose(fp);
	}

	return err;
}

static void
wl_pcf_blob_ver_help_fn(void)
{
	printf("Usage:\n");
	printf("\tGet: wl platcfg blobver\n");
}

static void
wl_pcf_dload_help_fn(void)
{
	printf("Usage:\n");
	printf("\tSet: wl platcfg dload <pcf blob>\n");
}

static void
wl_pcf_dload_status_help_fn(void)
{
	printf("Usage:\n");
	printf("\tGet: wl platcfg dload_status <pcf blob>\n");
}

static void
wl_pcf_dump_data_help_fn(void)
{
	printf("Usage:\n");
	printf("\tGet: wl platcfg dumpdata\n");
}

static void
wl_pcf_cmd_ver_help_fn(void)
{
	printf("Usage:\n");
	printf("\tGet: wl platcfg ver\n");
}
