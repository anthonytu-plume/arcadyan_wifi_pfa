/*
 * wl eht command module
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
 * $Id: wluc_eht.c 798055 2021-04-23 06:54:17Z $
 */

#include <wlioctl.h>

#include <bcmutils.h>
#include <bcmendian.h>

#include <802.11be.h>

#include <miniopt.h>

#include "wlu_common.h"
#include "wlu.h"

#define EHT_CMD_HELP_STR \
	"EHT (802.11be) protocol control commands\n\n" \
	"\tUsage: wl eht [command] [cmd options]\n\n" \
	"Available commands and command options:\n" \
	"\twl eht enab [0|1] - query or enable/disable EHT feature\n" \
	"\twl eht dbg [<messages mask>] - query or enable/disable debug messages\n" \
	"\twl eht features [<features mask>] - query or enable/disable EHT sub-features\n" \
	"\t\t<features mask> flags:\n" \
	"\t\t\t0x01: EHT 6G support\n" \
	"\t\t\t0x02: EHT 5G support\n" \
	"\t\t\t0x04: EHT 2G support\n" \
	"\t\t\t0x08: EHT DL OFDMA support\n" \
	"\t\t\t0x10: EHT UL OFDMA support\n" \
	"\t\t\t0x20: EHT DL MU-MIMO support\n" \
	"\t\t\t0x40: EHT UL MU-MIMO support\n" \
	"\t\t\t0x80: disable EHT 4096QAM support\n" \
	"\twl eht ppet [0|8|16|20|auto] - override ppet settings for all. (test only)\n" \
	"\twl eht headroom [0, 63] - override headroom settings for all.\n" \
	"\twl eht omi [-a address] [<options>]\n" \
	"\t\t<options>:\n" \
	"\t\t\t-t <tx nsts> (1..16)\n" \
	"\t\t\t-r <rx nss> (1..16)\n" \
	"\t\t\t-b <20|40|80|160|320>\n" \
	"\t\t\t-e <er su disable> (0|1)\n" \
	"\t\t\t-s <dl mu-mimo resounding recommendation> (0|1)\n" \
	"\t\t\t-u <ul mu disable> (0|1)\n" \
	"\t\t\t-d <ul mu data disable> (0|1)\n" \
	"\twl eht bssehtmode [enable] - enable/disable EHT support for BSS\n" \
	"\twl eht dissubchan [bitmap] [<option>] - query/configure disabled subchannel bitmap\n" \
	"\t\t<option>:\n" \
	"\t\t\t-c <channel switch triggered> (0|1)\n" \
	"\twl eht bssmudis [<bitmap>] - enable/disable EHT MU technology settings for BSS\n" \
	"\t\t<bitmap>:\n"\
	"\t\t\t0x01: disable EHT DL OFDMA\n" \
	"\t\t\t0x02: disable EHT UL OFDMA\n" \
	"\t\t\t0x04: disable EHT DL MUMIMO\n" \
	"\t\t\t0x08: disable EHT UL MUMIMO\n" \
	"\twl eht punct_features [<features>] - query or enable/disable Puncturing sub-features\n" \
	"\t\t<features mask> flags:\n" \
	"\t\t\t0x01: EHT Puncture DFS-ISM\n" \
	"\t\t\t0x02: EHT Puncture DFS-CAC\n" \
	"\t\t\t0x04: EHT Puncture ZDFS\n" \
	"\t\t\t0x08: EHT Puncture ZDFS_2G\n" \
	"\t\t\t0x10: EHT Puncture RSSI\n" \
	"\t\t\t0x20: EHT Puncture AFC\n" \

cmd_func_t wl_eht_cmd;

/*  EHT ioctl sub cmd handler functions  */
static sub_cmd_func_t wl_eht_cmd_ppet;
static sub_cmd_func_t wl_eht_cmd_headroom;
static sub_cmd_func_t wl_eht_cmd_omi;
static sub_cmd_func_t wl_eht_cmd_dissubchan;
static sub_cmd_func_t wl_eht_cmd_punct_features;
static sub_cmd_func_t wl_eht_cmd_epcs;

/* wl eht top level command list */
static cmd_t wl_eht_cmds[] = {
	{ "eht", wl_eht_cmd, WLC_GET_VAR, WLC_SET_VAR, EHT_CMD_HELP_STR },
	{ NULL, NULL, 0, 0, NULL }
};

/* module initialization */
void
wluc_eht_module_init(void)
{
	/* register EHT commands */
	wl_module_cmds_register(wl_eht_cmds);
}

/* wl eht sub cmd list */
static const sub_cmd_t eht_cmd_list[] = {
	/* wl eht enab [0|1] */
	{"enab", WL_EHT_CMD_ENAB, IOVT_UINT8, wl_sub_cmd_uint},
	{"dbg", WL_EHT_CMD_DBG, IOVT_UINT32, wl_sub_cmd_uint},
	/* wl eht features [<features>] */
	{"features", WL_EHT_CMD_FEATURES, IOVT_UINT32, wl_sub_cmd_uint},
	{"ppet", WL_EHT_CMD_PPET, IOVT_UINT8, wl_eht_cmd_ppet},
	{"headroom", WL_EHT_CMD_HEADROOM, IOVT_UINT8, wl_eht_cmd_headroom},
	{"omi", WL_EHT_CMD_OMI, IOVT_BUFFER, wl_eht_cmd_omi},
	{"bssehtmode", WL_EHT_CMD_BSSEHTMODE, IOVT_BOOL, wl_sub_cmd_uint},
	{"dissubchan", WL_EHT_CMD_DISSUBCHAN, IOVT_BUFFER, wl_eht_cmd_dissubchan},
	{"testbed", WL_EHT_CMD_TESTBED, IOVT_UINT8, wl_sub_cmd_uint},
	{"epcs_enab", WL_EHT_CMD_EPCS_ENABLE, IOVT_UINT8, wl_sub_cmd_uint},
	{"epcs_req", WL_EHT_CMD_EPCS_ENAB_RQST, IOVT_BUFFER, wl_eht_cmd_epcs},
	{"epcs_resp", WL_EHT_CMD_EPCS_ENAB_RESP, IOVT_BUFFER, wl_eht_cmd_epcs},
	{"epcs_teardown", WL_EHT_CMD_EPCS_TEARDOWN, IOVT_BUFFER, wl_eht_cmd_epcs},
	{"ext_nltf", WL_EHT_CMD_EXT_NLTF, IOVT_UINT8, wl_sub_cmd_uint},
	{"bssmudis", WL_EHT_CMD_BSS_MUDISABLE, IOVT_UINT8, wl_sub_cmd_uint},
	{"punct_features", WL_EHT_CMD_PUNCT_FEATURES, IOVT_BUFFER, wl_eht_cmd_punct_features},
	{NULL, 0, 0, NULL}
};

/**
 * wl eht command
 *
 * @param[in] argv   The arguments following 'wl eht'
 */
int
wl_eht_cmd(void *wl, cmd_t *cmd, char **argv)
{
	const sub_cmd_t *sub = eht_cmd_list;
	char *eht_query[2] = {"enab", NULL};
	char *eht_en[3] = {"enab", "1", NULL};
	char *eht_dis[3] = {"enab", "0", NULL};
	int ret = BCME_USAGE_ERROR;

	/* skip to cmd name after "eht" */
	argv++;

	if (!*argv) {
		/* query eht "enab" state */
		argv = eht_query;
	}
	else if (*argv[0] == '1') {
		/* enable eht "enab" state */
		argv = eht_en;
	}
	else if (*argv[0] == '0') {
		/* disable eht "enab" state */
		argv = eht_dis;
	}
	else if (!strcmp(*argv, "-h") || !strcmp(*argv, "help"))  {
		/* help , or -h* */
		return BCME_USAGE_ERROR;
	}

	while (sub->name != NULL) {
		if (strcmp(sub->name, *argv) == 0)  {
			/* dispatch subcmd to the handler (e.g., wl_sub_cmd_uint()) */
			if (sub->hdlr != NULL) {
				ret = sub->hdlr(wl, cmd, sub, ++argv);
			}

			return ret;
		}
		sub ++;
	}

	return BCME_IOCTL_ERROR;
} /* wl_eht_cmd */

/** subcommand handler for PHY packet extension threshold */
static int
wl_eht_cmd_ppet(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	bcm_xtlv_t getbuf;
	xtlv_v32 v32;
	uint8 mybuf[64];
	int mybuf_len;
	uint8 *resp;
	uint8 ppet;

	bzero(&getbuf, sizeof(getbuf));

	/* get */
	if (*argv == NULL) {
		getbuf.id = sub->id;
		getbuf.len = 0;

		/* send getbuf iovar */
		res = wlu_var_getbuf_sm(wl, cmd->name, &getbuf, sizeof(getbuf), (void **)&resp);

		/*  check the response buff  */
		if ((res != BCME_OK) || (resp == NULL)) {
			goto fail;
		}
		ppet = *resp;
		switch (*resp) {
		case WL_EHT_PPET_0US:
			ppet = 0;
			break;
		case WL_EHT_PPET_8US:
			ppet = 8;
			break;
		case WL_EHT_PPET_16US:
			ppet = 16;
			break;
		case WL_EHT_PPET_20US:
			ppet = 20;
			break;
		case WL_EHT_PPET_AUTO:
			printf("auto\n");
			goto done;
			break;
		default:
			printf("Invalid (%u)\n", *resp);
			res = BCME_RANGE;
			goto fail;
		}
		printf("%u\n", ppet);
	} else { /* set */
		if (!strcmp(*argv, "auto")) {
			ppet = WL_EHT_PPET_AUTO;
		} else if (*argv[0] == '0') {
			ppet = WL_EHT_PPET_0US;
		} else if (*argv[0] == '8') {
			ppet = WL_EHT_PPET_8US;
		} else if (strcmp(*argv, "16") == 0) {
			ppet = WL_EHT_PPET_16US;
		} else if (strcmp(*argv, "20") == 0) {
			ppet = WL_EHT_PPET_20US;
		} else {
			fprintf(stderr, "invalid ppet value\n");
			res = BCME_USAGE_ERROR;
			goto fail;
		}

		v32.id = sub->id;
		v32.len = wl_xtlv_iovt2len(sub->type);
		v32.val = ppet;

		mybuf_len = sizeof(mybuf);
		bzero(mybuf, mybuf_len);
		res = bcm_pack_xtlv_buf((void *)&v32, mybuf, sizeof(mybuf), BCM_XTLV_OPTION_ALIGN32,
			wl_xtlv_get_uint_cb, wl_xtlv_pack_uint_cb, &mybuf_len);
		if (res == BCME_OK) {
			res = wlu_var_setbuf(wl, cmd->name, mybuf, mybuf_len);
		}

		if (res != BCME_OK) {
			goto fail;
		}
	}
done:
	return res;

fail:
	fprintf(stderr, "error:%d\n", res);
	return res;
} /* wl_eht_cmd_ppet */

/** subcommand handler for headroom duration */
static int
wl_eht_cmd_headroom(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	uint8 *resp;

	/* get */
	if (*argv == NULL) {
		bcm_xtlv_t getbuf;
		bzero(&getbuf, sizeof(getbuf));
		getbuf.id = sub->id;
		getbuf.len = 0;

		/* send getbuf iovar */
		res = wlu_var_getbuf_sm(wl, cmd->name, &getbuf, sizeof(getbuf), (void **)&resp);

		/*  check the response buff  */
		if ((res != BCME_OK) || (resp == NULL) || (*resp > WL_HEADROOM_MAX)) {
			fprintf(stderr, "error:%d\n", res);
			return res;
		}
		printf("%u\n", *resp);
	} else { /* set */
		xtlv_v32 v32;
		uint8 mybuf[64];
		int mybuf_len;
		v32.id = sub->id;
		v32.len = wl_xtlv_iovt2len(sub->type);
		v32.val = strtol(*argv, NULL, 0);

		mybuf_len = sizeof(mybuf);
		bzero(mybuf, mybuf_len);
		res = bcm_pack_xtlv_buf((void *)&v32, mybuf, sizeof(mybuf), BCM_XTLV_OPTION_ALIGN32,
			wl_xtlv_get_uint_cb, wl_xtlv_pack_uint_cb, &mybuf_len);
		if (res == BCME_OK) {
			res = wlu_var_setbuf(wl, cmd->name, mybuf, mybuf_len);
		}

		if (res != BCME_OK || v32.val > WL_HEADROOM_MAX) {
			fprintf(stderr, "error:%d\n", res);
		}
	}
	return res;
} /* wl_eht_cmd_headroom */

/**
 * subcommand handler for static puncturing
 * called entering user command 'wl eht dissubchan <puncture_bmp> <option>'
 * option -c set to '1' indicates a CSA triggered puncture bitmap gets submitted.
 * when option -c is not or not set to 1 the puncture bitmap, when found valid,
 * gets applied immediately.
 */
static int
wl_eht_cmd_dissubchan(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	bcm_xtlv_t getbuf;
	uint8 *resp;
	wl_eht_dissubchan_cmd_t *dissubchan_cmd;
	int csa_triggered = 0;
	uint8 mybuf[64];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	uint16 dissubchans;

	/* send getbuf iovar */
	memset(&getbuf, 0, sizeof(getbuf));
	getbuf.id = sub->id;
	getbuf.len = 0;
	res = wlu_var_getbuf_sm(wl, cmd->name, &getbuf, sizeof(getbuf), (void **)&resp);
	/* validate the response buff */
	if ((res != BCME_OK) || (resp == NULL)) {
		goto fail;
	}
	dissubchan_cmd = (wl_eht_dissubchan_cmd_t *)resp;

	if (*argv == NULL) { /* get */
		printf("Puncture pattern: 0x%x\n", dissubchan_cmd->dissubchans);
		if (dissubchan_cmd->pending_csa_triggered == TRUE) {
			printf("Pending puncture pattern: 0x%04x\n",
				dissubchan_cmd->pending_dissubchans);
			printf("Pending CSA triggered: %s\n",
				dissubchan_cmd->pending_csa_triggered ? "TRUE" : "FALSE");
		}
	} else { /* set */
		memset(&mybuf, 0, sizeof(mybuf));
		dissubchans = strtol(*argv, NULL, 0);
		dissubchan_cmd->dissubchans = dissubchans;
		dissubchan_cmd->pending_dissubchans = 0;
		dissubchan_cmd->pending_csa_triggered = 0;

		/* parse option -c, CSA triggered if applicable */
		argv++;
		if (*argv != NULL) {
			if (((*argv)[0] == '-') && ((*argv)[1] == 'c')) {
				argv++;
				if (*argv != NULL) {
					csa_triggered = strtol(*argv, NULL, 0);
					if ((csa_triggered < 0) || (csa_triggered > 1)) {
						fprintf(stderr, "invalid csa triggered:%d\n",
								csa_triggered);
						res = BCME_BADARG;
						goto fail;
					} else if (csa_triggered == 1) {
						dissubchan_cmd->dissubchans = 0;
						dissubchan_cmd->pending_dissubchans = dissubchans;
						dissubchan_cmd->pending_csa_triggered = 1;
					}
				} else {
					res = BCME_USAGE_ERROR;
					goto fail;
				}
			} else {
				res = BCME_USAGE_ERROR;
				goto fail;
			}
		}

		res = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id, sizeof(*dissubchan_cmd),
				(uint8 *)dissubchan_cmd, BCM_XTLV_OPTION_ALIGN32);
		if (res != BCME_OK) {
			goto fail;
		}
		res = wlu_var_setbuf(wl, cmd->name, mybuf, sizeof(mybuf) - rem_len);
	}

	return res;
fail:
	fprintf(stderr, "error:%d\n", res);
	return res;
} /* wl_eht_cmd_dissubchan */

/**
 * subcommand handler for puncture features
 * Called entering user command 'wl eht punct_features <feature_bmp>'
 * When no argument is given it will return the puncture features bitmap and
 * the current puncture bitmap and associated chanspec for each individual puncture feature.
 *
 * When argument <feature_bmp> is given it will set the puncture features represented by
 * the bitmap.
 */
static int
wl_eht_cmd_punct_features(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	bcm_xtlv_t getbuf;
	uint8 *resp;

	/* send getbuf iovar */
	bzero(&getbuf, sizeof(getbuf));
	getbuf.id = sub->id;
	getbuf.len = 0;

	res = wlu_var_getbuf_sm(wl, cmd->name, &getbuf, sizeof(getbuf), (void **)&resp);
	/* validate the response buff */
	if ((res != BCME_OK) || (resp == NULL)) {
		goto fail;
	}

	if (*argv == NULL) { /* get */
		char mybuf[64];
		wl_eht_punct_features_cmd_t *punct_features_cmd;
		char punct_bmp_type_str[WL_PUNCT_BMP_TYPE_END][10] =
				{ "DFS:    ", "RSSI:   ", "AFC:    ", "CLM:    ", "ROOTAP: " };
		char punct_features_str[][10] = { "DFS_ISM", "DFS_CAC", "ZDFS", "ZDFS2G",
				"RSSI", "AFC", "CLM", "DEFAULT" };
		uint i;

		punct_features_cmd = (wl_eht_punct_features_cmd_t *)resp;
		printf("puncture feature bmp: (0x%x) ", punct_features_cmd->punct_features);

		for (i = 0; i < (sizeof(punct_features_cmd->punct_features) * NBBY); i++) {
			if (punct_features_cmd->punct_features & (1 << i)) {
				if (i > 0) {
					printf(" | ");
				}
				if (i < ARRAYSIZE(punct_features_str)) {
					printf("%s", punct_features_str[i]);
				}
			}
		}

		printf("\ndisabled subchannels bmp: 0x%04x\n",
			punct_features_cmd->disabled_subchans_bmp);
		for (i = 0; i < WL_PUNCT_BMP_TYPE_END; i++) {
			printf("%s", punct_bmp_type_str[i]);
			printf("punct bmp 0x%04x ",
				punct_features_cmd->part_punct_bmp[i].punct_bmp);
			/* mybuf is only populated when chanspec is non-zero */
			if (wf_chspec_ntoa(punct_features_cmd->part_punct_bmp[i].chanspec, mybuf)) {
				printf("chspec %s (0x%x)\n", mybuf,
					punct_features_cmd->part_punct_bmp[i].chanspec);
			} else {
				printf("chspec (0x%x)\n",
					punct_features_cmd->part_punct_bmp[i].chanspec);
			}
		}
	} else { /* set */
		uint8 mybuf[64];
		uint8 *rem = mybuf;
		uint16 rem_len = sizeof(mybuf);
		uint16 *p_punct_features;
		uint16 punct_features;
		char *endptr = NULL;

		p_punct_features = (uint16 *)resp;
		bzero(&mybuf, sizeof(mybuf));

		punct_features = strtol(*argv, &endptr, 0);
		if (*endptr != '\0') {
			/* string not completely parsed, return help instructions */
			res = BCME_USAGE_ERROR;
			goto fail;
		}
		*p_punct_features = punct_features;

		res = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id, sizeof(*p_punct_features),
				(uint8 *)p_punct_features, BCM_XTLV_OPTION_ALIGN32);
		if (res != BCME_OK) {
			res = BCME_USAGE_ERROR;
			goto fail;
		}
		res = wlu_var_setbuf(wl, cmd->name, mybuf, sizeof(mybuf) - rem_len);
	}
	return res;
fail:
	fprintf(stderr, "error:%d\n", res);
	return res;
} /* wl_eht_cmd_punct_features */

/** is called when the user enters 'wl eht omi ...' */
static int
wl_eht_cmd_omi(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	return wl_sub_cmd_omi(wl, cmd, sub, argv, EHT);
}

static int
wl_eht_cmd_epcs(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	struct ether_addr ea;
	uint8 mybuf[64];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);

	if (*argv == NULL) { /* get */
		/* not implemented */
	} else { /* set */
		memset(&mybuf, 0, sizeof(mybuf));

		if (!wl_ether_atoe(*argv, &ea))
			return BCME_USAGE_ERROR;

		rem = mybuf;
		rem_len = sizeof(mybuf);
		res = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id, sizeof(struct ether_addr),
			(uint8 *)&ea, BCM_XTLV_OPTION_ALIGN32);
		if (res != BCME_OK) {
			goto fail;
		}
		res = wlu_var_setbuf(wl, cmd->name, mybuf, sizeof(mybuf) - rem_len);
		if (res != BCME_OK) {
			goto fail;
		}
	}

	return res;
fail:
	fprintf(stderr, "error:%d\n", res);
	return res;
} /* wl_eht_cmd_epcs */
