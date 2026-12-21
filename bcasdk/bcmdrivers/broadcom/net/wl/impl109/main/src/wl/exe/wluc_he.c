/*
 * wl he command module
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
 * $Id: wluc_he.c 837981 2024-03-19 09:14:32Z $
 */

#include <wlioctl.h>

#include <bcmutils.h>
#include <bcmendian.h>

#include <802.11ah.h>

#include <miniopt.h>

#include "wlu_common.h"
#include "wlu.h"

#ifndef bzero
#define bzero(mem, len)	memset(mem, 0, len)
#endif

#define MIN_BSSCOLOR		1
#define MAX_BSSCOLOR		63
#define MIN_SWTICHCOUNT		0
#define MAX_SWITCHCOUNT		255
#define DEF_SWITCHCOUNT		10

#define HE_CMD_HELP_STR \
	"HE (802.11ax) protocol control commands\n\n" \
	"\tUsage: wl he [command] [cmd options]\n\n" \
	"Available commands and command options:\n" \
	"\twl he enab [0|1] - query or enable/disable HE feature\n" \
	"\twl he features [<features mask>] - query or enable/disable HE sub-features\n" \
	"\t\t<features mask> flags:\n" \
	"\t\t\t0x01: HE 5G support\n" \
	"\t\t\t0x02: HE 2G support\n" \
	"\t\t\t0x04: HE DL OFDMA support\n" \
	"\t\t\t0x08: HE UL OFDMA support\n" \
	"\t\t\t0x10: HE DL MUMIMO support\n" \
	"\t\t\t0x20: HE UL MUMIMO support\n" \
	"\t\t\t0x40: HE/EHT STA UL OFDMA and MU-MIMO support\n" \
	"\t\t\t0x80: HE ER SU Rx support\n" \
	"\twl he bsscolor [<color> [-w(ait) <beacon_count>]] - set or get color value\n" \
	"\t\tset color 0 to disable, wait is used by Color Change IE, use 0 for immediate update\n"\
	"\t\tuse beacon_count 2 or higher for countdown\n"\
	"\twl he muedca [<aci> <aifsn> <ecw min> {0..15} <ecw max> {0..15} <timer> {0..255}] - \n" \
	"\t\tquery or set HE MU EDCA parameters\n" \
	"\t\tNOTE: enable wme_dynamic for ecw_min/max to take effect\n" \
	"\twl he ppet [0|8|16|auto] - override ppet settings for all. (test only)\n" \
	"\twl he headroom [0, 63] - override headroom settings for all.\n" \
	"\twl he htc <code> - transmit HTC code. (test only)\n" \
	"\twl he omi [-a address] [<options>]\n" \
	"\t\t<options>:\n" \
	"\t\t\t-t <tx nsts> (1..8)\n" \
	"\t\t\t-r <rx nss> (1..8)\n" \
	"\t\t\t-b <20|40|80|160>\n" \
	"\t\t\t-e <er su disable> (0|1)\n" \
	"\t\t\t-s <dl mu-mimo resounding recommendation> (0|1)\n" \
	"\t\t\t-u <ul mu disable> (0|1)\n" \
	"\t\t\t-d <ul mu data disable> (0|1)\n" \
	"\twl he sr [-d] [<options>]\n" \
	"\t\t-d - disable IE, rest of cmdline (options) is ignored when set\n" \
	"\t\t<options>:\n" \
	"\t\t\t-p <0|1> - PSR disallowed\n" \
	"\t\t\t-o <0|1> - Non-SRG OBSS PD SR Disallowed\n" \
	"\t\t\t-n <0|1> [<data>] - Non-SRG Offset Present, 1 byte data (hex or dec) if set to 1\n" \
	"\t\t\t-s <0|1> [<data>] - SRG Information Present, 18 bytes data if set to 1\n" \
	"\t\t\t-h <0|1> - HESIGA_Spatial_reuse_value15_allowed\n" \
	"\twl he color_collision [bitmask] - Bitmask to configure color collision:\n" \
	"\t\t\tbit 0 enable/disable color collision detection in AP mode\n" \
	"\t\t\tbit 1 enable/disable color collision report handling\n" \
	"\t\t\tbit 2 enable/disable auto color collision handling for AP\n" \
	"\t\t\tbit 3 enable/disable color detection event generation\n" \
	"\t\t\tbit 4 enable/disable color collision detection in STA mode\n" \
	"\twl he trigger_color_event - Forces driver to generate a single color event report.\n" \
	"\twl he muedca_support - query for HE muedca_support\n" \
	"\twl he sr_support - query for HE sr_support\n" \
	"\twl he bfe_sts_cap - query for HE bfe_sts_cap support\n" \
	"\twl he bfe_sts_bw160_cap - query for HE bfe_sts_bw160_cap support\n" \
	"\twl he bssmudis [<bitmap>] - enable/disable HE MU technology settings for BSS\n" \
	"\t\t<bitmap>:\n"\
	"\t\t\t0x01: disable HE DL OFDMA\n" \
	"\t\t\t0x02: disable HE UL OFDMA\n" \
	"\t\t\t0x04: disable HE DL MUMIMO\n" \
	"\t\t\t0x08: disable HE UL MUMIMO"

static cmd_func_t wl_he_cmd;

/* wl he top level command list */
static cmd_t wl_he_cmds[] = {
	{ "he", wl_he_cmd, WLC_GET_VAR, WLC_SET_VAR, HE_CMD_HELP_STR },
	{ NULL, NULL, 0, 0, NULL }
};

static char *buf;

/* module initialization */
void
wluc_he_module_init(void)
{
	/* get the global buf */
	buf = wl_get_buf();

	/* register HE commands */
	wl_module_cmds_register(wl_he_cmds);
}

/*  HE ioctl sub cmd handler functions  */
static sub_cmd_func_t wl_he_cmd_bsscolor;
static sub_cmd_func_t wl_he_cmd_muedca;
static sub_cmd_func_t wl_he_cmd_ppet;
static sub_cmd_func_t wl_he_cmd_axmode;
static sub_cmd_func_t wl_he_cmd_omi;
static sub_cmd_func_t wl_he_cmd_sr;
static sub_cmd_func_t wl_he_cmd_color_event;
static sub_cmd_func_t wl_he_cmd_sr_enab;
static sub_cmd_func_t wl_he_cmd_muedca_enab;
static sub_cmd_func_t wl_he_cmd_bfe_sts_cap;
static sub_cmd_func_t wl_he_cmd_bfe_sts_bw160_cap;
static sub_cmd_func_t wl_he_cmd_headroom;

/* wl he sub cmd list */
static const sub_cmd_t he_cmd_list[] = {
	/* wl he enab [0|1] */
	{"enab", WL_HE_CMD_ENAB, IOVT_UINT8, wl_sub_cmd_uint},
	/* wl he features [<features>] */
	{"features", WL_HE_CMD_FEATURES, IOVT_UINT32, wl_sub_cmd_uint},
	{"bsscolor", WL_HE_CMD_BSSCOLOR, IOVT_BUFFER, wl_he_cmd_bsscolor},
	{"cap", WL_HE_CMD_CAP, IOVT_UINT8, wl_sub_cmd_uint},
	{"range_ext", WL_HE_CMD_RANGE_EXT, IOVT_UINT8, wl_sub_cmd_uint},
	{"rtsdurthresh", WL_HE_CMD_RTSDURTHRESH, IOVT_UINT16, wl_sub_cmd_uint},
	{"peduration", WL_HE_CMD_PEDURATION, IOVT_UINT8, wl_sub_cmd_uint},
	{"muedca", WL_HE_CMD_MUEDCA, IOVT_BUFFER, wl_he_cmd_muedca},
	/* wl he dynfrag [0|1|2|3] */
	{"dynfrag", WL_HE_CMD_DYNFRAG, IOVT_UINT8, wl_sub_cmd_uint},
	{"ppet", WL_HE_CMD_PPET, IOVT_UINT8, wl_he_cmd_ppet},
	{"headroom", WL_HE_CMD_HEADROOM, IOVT_UINT8, wl_he_cmd_headroom},
	{"htc", WL_HE_CMD_HTC, IOVT_UINT32, wl_sub_cmd_uint},
	{"bssaxmode", WL_HE_CMD_AXMODE, IOVT_BOOL, wl_he_cmd_axmode},
	{"omi", WL_HE_CMD_OMI, IOVT_BUFFER, wl_he_cmd_omi},
	{"bsr", WL_HE_CMD_BSR_SUPPORT, IOVT_BOOL, wl_sub_cmd_uint},
	{"testbed", WL_HE_CMD_TESTBED, IOVT_UINT8, wl_sub_cmd_uint},
	{"fragtx", WL_HE_CMD_FRAGTX, IOVT_UINT8, wl_sub_cmd_uint},
	{"sr", WL_HE_CMD_SR, IOVT_BUFFER, wl_he_cmd_sr},
	{"color_collision", WL_HE_CMD_COLOR_COLLISION, IOVT_UINT8, wl_sub_cmd_uint},
	{"trigger_color_event", WL_HE_CMD_TRIGGER_COLOR_EVENT, IOVT_BUFFER, wl_he_cmd_color_event},
	{"muedca_support", WL_HE_CMD_MUEDCA_SUPPORT, IOVT_UINT8, wl_he_cmd_muedca_enab},
	{"sr_support", WL_HE_CMD_SR_SUPPORT, IOVT_UINT8, wl_he_cmd_sr_enab},
	{"bfe_sts_cap", WL_HE_CMD_BFE_STS_SUPPORT, IOVT_UINT8, wl_he_cmd_bfe_sts_cap},
	{"bfe_sts_bw160_cap", WL_HE_CMD_BFE_STS_BW160_SUPPORT, IOVT_UINT8,
	wl_he_cmd_bfe_sts_bw160_cap},
	{"bssmudis", WL_HE_CMD_BSS_MUDISABLE, IOVT_UINT8, wl_sub_cmd_uint},
	{NULL, 0, 0, NULL}
};

/* wl he command */
static int
wl_he_cmd(void *wl, cmd_t *cmd, char **argv)
{
	const sub_cmd_t *sub = he_cmd_list;
	char *he_query[2] = {"enab", NULL};
	char *he_en[3] = {"enab", "1", NULL};
	char *he_dis[3] = {"enab", "0", NULL};
	int ret = BCME_USAGE_ERROR;

	/* skip to cmd name after "he" */
	argv++;

	if (!*argv) {
		/* query he "enab" state */
		argv = he_query;
	}
	else if (*argv[0] == '1') {
		argv = he_en;
	}
	else if (*argv[0] == '0') {
		argv = he_dis;
	}
	else if (!strcmp(*argv, "-h") || !strcmp(*argv, "help"))  {
		/* help , or -h* */
		return BCME_USAGE_ERROR;
	}

	while (sub->name != NULL) {
		if (strcmp(sub->name, *argv) == 0)  {
			/* dispatch subcmd to the handler */
			if (sub->hdlr != NULL) {
				ret = sub->hdlr(wl, cmd, sub, ++argv);
			}
			return ret;
		}
		sub ++;
	}

	return BCME_IOCTL_ERROR;
}

static int
wl_he_cmd_bsscolor(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	bcm_xtlv_t getbuf;
	uint8 *ptr;
	wl_he_bsscolor_t *bsscolor;
	uint8 mybuf[64];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	int color;
	int wait;
	int i;

	/* send getbuf iovar */
	memset(&getbuf, 0, sizeof(getbuf));
	getbuf.id = sub->id;
	getbuf.len = 0;
	res = wlu_var_getbuf_med(wl, cmd->name, &getbuf, sizeof(getbuf), (void **)&ptr);
	/* check the response buff  */
	if ((res != BCME_OK) || (ptr == NULL)) {
		goto fail;
	}

	bsscolor = (wl_he_bsscolor_t *)ptr;
	if (*argv == NULL) { /* get */
		printf("\n\tHE BSS Color settings:\n\n");
		printf("Color: %d\n", bsscolor->color);
		printf("Disabled: %s\n", bsscolor->disabled ? "TRUE" : "FALSE");
		printf("Color Switch Countdown: %d\n", bsscolor->switch_count);
	} else { /* set */
		/* Update the received values, with the params given. If color is set to 0
		 * then disabled becomes true, otherwise false.
		 */
		color = -1;
		wait = bsscolor->switch_count;
		if ((wait < MIN_BSSCOLOR) || (wait > MAX_BSSCOLOR)) {
			wait = DEF_SWITCHCOUNT;
		}
		for (i = 0; ((i < 2) && (*argv != NULL)); i++) {
			if (((*argv)[0] == '-') && ((*argv)[1] == 'w')) {
				argv++;
				if (*argv == NULL) {
					fprintf(stderr, "No wait value specified\n");
					res = BCME_USAGE_ERROR;
					goto fail;
				}
				wait = strtol(*argv, NULL, 0);
			} else {
				color = strtol(*argv, NULL, 0);
			}
			argv++;
		}
		if (((color < MIN_BSSCOLOR) || (color > MAX_BSSCOLOR)) && (color != 0)) {
			fprintf(stderr, "Invalid color specified\n");
			res = BCME_USAGE_ERROR;
			goto fail;
		}
		if ((wait < MIN_SWTICHCOUNT) || (wait > MAX_SWITCHCOUNT)) {
			fprintf(stderr, "Invalid switch count specified\n");
			res = BCME_USAGE_ERROR;
			goto fail;
		}

		if (color == 0) {
			bsscolor->disabled = 1;
		} else {
			bsscolor->disabled = 0;
			bsscolor->color = (uint8)color;
		}
		bsscolor->switch_count = wait;

		res = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id, sizeof(*bsscolor),
			(uint8 *)bsscolor, BCM_XTLV_OPTION_ALIGN32);
		if (res != BCME_OK) {
			goto fail;
		}
		res = wlu_var_setbuf(wl, cmd->name, mybuf, sizeof(mybuf) - rem_len);
	}

	return res;

fail:
	fprintf(stderr, "error:%d\n", res);
	return res;
}

static const char ac_names[AC_COUNT][6] = {"AC_BE", "AC_BK", "AC_VI", "AC_VO"};

static int
wl_he_cmd_muedca(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	uint8 mybuf[64];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	bcm_xtlv_t getbuf;
	uint8 *ptr;
	wl_he_muedca_v1_t *muedca;
	wl_he_edca_v1_t *edca;
	int aci;

	memset(&getbuf, 0, sizeof(getbuf));
	getbuf.id = sub->id;
	getbuf.len = 0;

	/* send getbuf iovar */
	res = wlu_var_getbuf_med(wl, cmd->name, &getbuf, sizeof(getbuf), (void **)&ptr);
	/* check the response buff  */
	if ((res != BCME_OK) || (ptr == NULL)) {
		goto fail;
	}
	muedca = (wl_he_muedca_v1_t *)ptr;
	if (muedca->version != WL_HE_VER_1) {
		res = BCME_VERSION;
		goto fail;
	}

	if (*argv == NULL) { /* get */
		printf("\n\tHE MU EDCA paramaters STA:\n\n");
		edca = &muedca->ac_param_sta[0];

		printf("   ACI      AIFSN   CW Min   CW Max   Timer\n");
		for (aci = AC_BE; aci < AC_COUNT; aci++) {
			printf("%s:%d)     %2d       %2d       %2d      %d\n",
				ac_names[aci], aci,
				edca[aci].aci_aifsn & EDCF_AIFSN_MASK,
				edca[aci].ecw_min_max & EDCF_ECWMIN_MASK,
				(edca[aci].ecw_min_max & EDCF_ECWMAX_MASK) >>
				EDCF_ECWMAX_SHIFT, edca[aci].muedca_timer);
		}
	} else { /* set */
		/* fetch complete structure for all ACIs, update the one which is to be updated
		 * and send the comple structure back.
		 */
		int aifsn, ecw_min, ecw_max, timer;

		res = BCME_USAGE_ERROR;
		edca = &muedca->ac_param_sta[0];

		/* ACI */
		aci = strtol(*argv, NULL, 0);
		if ((aci < AC_BE) || (aci >= AC_COUNT)) {
			fprintf(stderr, "invalid ACI:%d\n", aci);
			goto fail;
		}
		argv++;
		if (*argv == NULL)
			goto fail;

		/* AIFSN */
		aifsn = strtol(*argv, NULL, 0);
		if ((aifsn < 0) || (aifsn > EDCF_AIFSN_MAX)) {
			fprintf(stderr, "invalid AIFSN:%d\n", aifsn);
			goto fail;
		}
		argv++;
		if (*argv == NULL)
			goto fail;

		/* ECW_MIN */
		ecw_min = strtol(*argv, NULL, 0);
		if ((ecw_min < EDCF_ECW_MIN) || (ecw_min > EDCF_ECW_MAX)) {
			fprintf(stderr, "invalid ECW_MIN:%d\n", ecw_min);
			goto fail;
		}
		argv++;
		if (*argv == NULL)
			goto fail;

		/* ECW_MAX */
		ecw_max = strtol(*argv, NULL, 0);
		if ((ecw_max < EDCF_ECW_MIN) || (ecw_max > EDCF_ECW_MAX)) {
			fprintf(stderr, "invalid ECW_MAX:%d\n", ecw_max);
			goto fail;
		}
		argv++;
		if (*argv == NULL)
			goto fail;

		/* TIMER */
		timer = strtol(*argv, NULL, 0);
		if ((timer < 0) || (timer > 255)) {
			fprintf(stderr, "invalid TIMER:%d\n", timer);
			goto fail;
		}

#ifdef WL_WME_DYN
		/* Dynamic WME for MU, if aci is AC_BE or AC_BK, only update aci ecw_min_max */
		if (aci <= AC_BK) {
			int i;
			for (i = AC_BE; i < AC_COUNT; i++) {
				edca[i].ecw_min_max = 0;
			}
		}
#endif /* WL_WME_DYN */
		edca[aci].aci_aifsn &= ~EDCF_AIFSN_MASK,
		edca[aci].aci_aifsn |= aifsn;
		edca[aci].ecw_min_max = (ecw_max << EDCF_ECWMAX_SHIFT) | ecw_min;
		edca[aci].muedca_timer = timer;

		res = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id, sizeof(*muedca), (uint8 *)muedca,
			BCM_XTLV_OPTION_ALIGN32);
		if (res != BCME_OK) {
			goto fail;
		}
		res = wlu_var_setbuf(wl, cmd->name, mybuf, sizeof(mybuf) - rem_len);
	}
	return res;

fail:
	fprintf(stderr, "error:%d\n", res);
	return res;
}

static int
wl_he_cmd_axmode(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	bcm_xtlv_t getbuf;
	uint8 *resp;

	/* get */
	if (*argv == NULL) {
		memset(&getbuf, 0, sizeof(getbuf));
		getbuf.id = sub->id;
		getbuf.len = 0;

		/* send getbuf iovar */
		res = wlu_var_getbuf_sm(wl, cmd->name, &getbuf, sizeof(getbuf), (void **)&resp);

		/*  check the response buff  */
		if ((res != BCME_OK) || (resp == NULL)) {
			goto fail;
		}
		/*  check the response buff  */
		if (res == BCME_OK && resp != NULL) {
			uint len = wl_xtlv_iovt2len(sub->type);
			uint32 v32;

			switch (len) {
			case sizeof(uint8):
				v32 = *resp;
				break;
			case sizeof(uint16):
				v32 = load16_ua(resp);
				break;
			case sizeof(uint32):
				v32 = load32_ua(resp);
				break;
			default:
				v32 = ~0;
				break;
			}
			v32 = dtoh32(v32);
			printf("%u\n", v32);
		}
	}
	/* set */
	else {
		uint8 mybuf[32];
		int mybuf_len = sizeof(mybuf);
		xtlv_v32 v32;

		v32.id = sub->id;
		v32.len = wl_xtlv_iovt2len(sub->type);
		v32.val = strtol(*argv, NULL, 0);
		bzero(mybuf, sizeof(mybuf));
		res = bcm_pack_xtlv_buf((void *)&v32, mybuf, sizeof(mybuf),
			BCM_XTLV_OPTION_ALIGN32, wl_xtlv_get_uint_cb, wl_xtlv_pack_uint_cb,
			&mybuf_len);
		if (res != BCME_OK) {
			goto fail;
		}
		res = wlu_var_setbuf(wl, cmd->name, mybuf, mybuf_len);
		if (res != BCME_OK) {
			goto fail;
		}
	}
	return res;
fail:
	fprintf(stderr, "error:%d\n", res);
	return res;
}

static int
wl_he_cmd_ppet(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	bcm_xtlv_t getbuf;
	xtlv_v32 v32;
	uint8 mybuf[64];
	int mybuf_len;
	uint8 *resp;
	uint8 ppet;

	/* get */
	if (*argv == NULL) {
		memset(&getbuf, 0, sizeof(getbuf));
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
		case WL_HE_PPET_0US:
			ppet = 0;
			break;
		case WL_HE_PPET_8US:
			ppet = 8;
			break;
		case WL_HE_PPET_16US:
			ppet = 16;
			break;
		case WL_HE_PPET_AUTO:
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
			ppet = WL_HE_PPET_AUTO;
		} else if (*argv[0] == '0') {
			ppet = WL_HE_PPET_0US;
		} else if (*argv[0] == '8') {
			ppet = WL_HE_PPET_8US;
		} else if ((*argv[0] == '1') && ((*argv)[1] == '6')) {
			ppet = WL_HE_PPET_16US;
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
}

/** subcommand handler for headroom duration */
static int
wl_he_cmd_headroom(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	uint8 *resp;

	/* get */
	if (*argv == NULL) {
		bcm_xtlv_t getbuf;
		memset(&getbuf, 0, sizeof(getbuf));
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
}

static int
wl_he_cmd_omi(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	return wl_sub_cmd_omi(wl, cmd, sub, argv, HE);
}

static int
wl_he_cmd_sr(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	uint8 mybuf[64];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	bcm_xtlv_t getbuf;
	uint8 *ptr;
	wl_he_sr_v1_t *sr;
	wl_he_sr_v1_t set_sr;
	uint8 command;
	int value;
	int i;

	memset(&getbuf, 0, sizeof(getbuf));
	getbuf.id = sub->id;
	getbuf.len = 0;

	/* send getbuf iovar */
	res = wlu_var_getbuf_med(wl, cmd->name, &getbuf, sizeof(getbuf), (void **)&ptr);
	/* check the response buff  */
	if ((res != BCME_OK) || (ptr == NULL)) {
		goto fail;
	}
	sr = (wl_he_sr_v1_t *)ptr;
	if (sr->version != WL_HE_SR_VER_1) {
		res = BCME_VERSION;
		goto fail;
	}

	if (*argv == NULL) { /* get */
		printf("\n\tHE Spatial Reuse Parameter Set element:\n\n");
		if (sr->enabled) {
			printf("\t\t<Enabled>\n\n");
			printf("\tSR Control:\n");
			if (sr->src & SRC_PSR_DIS) {
				printf("\t\t- PSR Disallowed (is SET)\n");
			}
			if (sr->src & SRC_NON_SRG_OBSS_PD_SR_DIS) {
				printf("\t\t- Non-SRG OBSS PD SR Disallowed (is SET)\n");
			}
			if (sr->src & SRC_NON_SRG_OFFSET_PRESENT) {
				printf("\t\t- Non-SRG Offset Present (is SET)\n");
				printf("\t\t\tdata 0x%02x\n", sr->non_srg_offset);
			}
			if (sr->src & SRC_SRG_INFORMATION_PRESENT) {
				printf("\t\t- SRG Information Present (is SET)\n");
				printf("\t\t\tdata 0x%02x:0x%02x:0x%02x:0x%02x"
					" 0x%02x:0x%02x:0x%02x:0x%02x\n",
					sr->srg[0], sr->srg[1], sr->srg[2], sr->srg[3],
					sr->srg[4], sr->srg[5], sr->srg[6], sr->srg[7]);
				printf("\t\t\t     0x%02x:0x%02x:0x%02x:0x%02x"
					" 0x%02x:0x%02x:0x%02x:0x%02x\n",
					sr->srg[8], sr->srg[9], sr->srg[10], sr->srg[11],
					sr->srg[12], sr->srg[13], sr->srg[14], sr->srg[15]);
				printf("\t\t\t     0x%02x:0x%02x\n",
					sr->srg[16], sr->srg[17]);
			}
			if (sr->src & SRC_HESIGA_SPATIAL_REUSE_VALUE15_ALLOWED) {
				printf("\t\t- HESIGA_Spatial_reuse_value15_allowed (is SET)\n");
			}

		} else {
			printf("\t\t<DISABLED>\n");
		}
	} else { /* set */
		memset(&set_sr, 0, sizeof(set_sr));
		set_sr.version = WL_HE_SR_VER_1;
		set_sr.length = sizeof(set_sr) - 4;
		while (*argv != NULL) {
			if ((*argv)[0] == '-') {
				command = (*argv)[1];
				argv++;
				if (command == 'd') {
					set_sr.enabled = 0;
					goto complete;
				}
				if (*argv == NULL) {
					res = BCME_USAGE_ERROR;
					goto fail;
				}
				if (command == 'p') {
					value = strtol(*argv, NULL, 0);
					if ((value < 0) || (value > 1)) {
						fprintf(stderr, "invalid value PSR disallowed:%d\n",
							value);
						res = BCME_BADARG;
						goto fail;
					}
					set_sr.src |= value ? SRC_PSR_DIS : 0;
					set_sr.enabled = 1;
				}
				if (command == 'o') {
					value = strtol(*argv, NULL, 0);
					if ((value < 0) || (value > 1)) {
						fprintf(stderr, "invalid value Non-SRG OBSS PD"
							" SR Disallowed:%d\n", value);
						res = BCME_BADARG;
						goto fail;
					}
					set_sr.src |= value ? SRC_NON_SRG_OBSS_PD_SR_DIS : 0;
					set_sr.enabled = 1;
				}
				if (command == 'n') {
					value = strtol(*argv, NULL, 0);
					if ((value < 0) || (value > 1)) {
						fprintf(stderr, "invalid value Non-SRG Offset"
							" Present:%d\n", value);
						res = BCME_BADARG;
						goto fail;
					}
					argv++;
					if (*argv == NULL) {
						res = BCME_USAGE_ERROR;
						goto fail;
					}
					set_sr.src |= value ? SRC_NON_SRG_OFFSET_PRESENT : 0;
					set_sr.enabled = 1;
					value = strtol(*argv, NULL, 0);
					set_sr.non_srg_offset = (uint8)value;
				}
				if (command == 's') {
					value = strtol(*argv, NULL, 0);
					if ((value < 0) || (value > 1)) {
						fprintf(stderr, "invalid value SRG Information"
							"Present:%d\n", value);
						res = BCME_BADARG;
						goto fail;
					}
					set_sr.src |= value ? SRC_SRG_INFORMATION_PRESENT : 0;
					set_sr.enabled = 1;
					for (i = 0; i < HE_SR_SRG_INFO_LEN; i++) {
						argv++;
						if (*argv == NULL) {
							res = BCME_USAGE_ERROR;
							goto fail;
						}
						value = strtol(*argv, NULL, 0);
						set_sr.srg[i] = (uint8)value;
					}
				}
				if (command == 'h') {
					value = strtol(*argv, NULL, 0);
					if ((value < 0) || (value > 1)) {
						fprintf(stderr, "invalid value  HESIGA_Spatial_"
							"reuse_value15_allowed:%d\n", value);
						res = BCME_BADARG;
						goto fail;
					}
					set_sr.src |= value ?
						SRC_HESIGA_SPATIAL_REUSE_VALUE15_ALLOWED : 0;
					set_sr.enabled = 1;
				}
			} else {
				res = BCME_USAGE_ERROR;
				goto fail;
			}
			argv++;
		}
complete:
		rem = mybuf;
		rem_len = sizeof(mybuf);
		res = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id, sizeof(set_sr),
			(uint8 *)&set_sr, BCM_XTLV_OPTION_ALIGN32);
		if (res != BCME_OK) {
			goto fail;
		}
		res = wlu_var_setbuf(wl, cmd->name, mybuf, sizeof(mybuf) - rem_len);
	}

fail:
	if (res) {
		fprintf(stderr, "error:%d\n", res);
	}
	return res;
}

static int
wl_he_cmd_color_event(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res;
	/* always use get to trigger event and print data. Ignore set */
	wl_color_event_t *color;
	bcm_xtlv_t getbuf;
	int i, count;

	BCM_REFERENCE(argv);

	memset(&getbuf, 0, sizeof(getbuf));
	getbuf.id = sub->id;
	getbuf.len = sizeof(*color);

	res = wlu_var_getbuf_sm(wl, cmd->name, &getbuf, sizeof(getbuf), (void **)&color);

	/* check the response buff  */
	if ((res != BCME_OK) || (color == NULL)) {
		goto fail;
	}

	printf("\n\tHE Color(s) in use:\n\n");
	printf("\t\tOwn color: %d\n", color->own_color);
	printf("\t\tCollision detected: ");
	if (color->collision & WL_COLOR_COLLISION_DETECT_LOCAL) {
		printf("by local AP");
		if (color->collision & WL_COLOR_COLLISION_DETECT_REMOTE) {
			printf(" and ");
		}
	}
	if (color->collision & WL_COLOR_COLLISION_DETECT_REMOTE) {
		printf("by remote STA");
	}
	if (!color->collision) {
		printf("No");
	}
	printf("\n\t\tDetected colors:\n\t\t\t");
	count = 0;
	for (i = 0; i < WL_COLOR_MAX_VALUE; i++) {
		if (color->colors[i]) {
			printf("%d ", color->colors[i]);
			count++;
		}
	}
	if (!count) {
		printf("None");
	}
	printf("\n");

fail:
	if (res) {
		fprintf(stderr, "error:%d\n", res);
	}
	return res;
}

/* To get the value of spatial resue support Enabled/Disabled */
static int
wl_he_cmd_sr_enab(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	bcm_xtlv_t getbuf;
	uint8 *resp;

	memset(&getbuf, 0, sizeof(getbuf));
	getbuf.id = sub->id;
	getbuf.len = 0;

	/* get */
	if (*argv == NULL) {

		/* send getbuf iovar */
		res = wlu_var_getbuf_med(wl, cmd->name, &getbuf, sizeof(getbuf), (void **)&resp);

		/*  check the response buff  */
		if ((res != BCME_OK) || (resp == NULL)) {
			goto fail;
		}

		uint len = wl_xtlv_iovt2len(sub->type);
		uint32 v32;

		switch (len) {
			case sizeof(uint8):
				v32 = *resp;
				break;
			case sizeof(uint16):
				v32 = load16_ua(resp);
				break;
			case sizeof(uint32):
				v32 = load32_ua(resp);
				break;
			default:
				v32 = ~0;
				break;
		}
		v32 = dtoh32(v32);
		printf("%u\n", v32);
	/* set */
	} else {
		res = BCME_UNSUPPORTED;
		printf("Set unsupported %d\n", res);
	}
	return res;
fail:
	fprintf(stderr, "error:%d\n", res);
	return res;

}

/* To get the value of MUEDCA support Enabled/Disabled */
static int
wl_he_cmd_muedca_enab(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	bcm_xtlv_t getbuf;
	uint8 *resp;

	memset(&getbuf, 0, sizeof(getbuf));
	getbuf.id = sub->id;
	getbuf.len = 0;

	/* get */
	if (*argv == NULL) {

		/* send getbuf iovar */
		res = wlu_var_getbuf_sm(wl, cmd->name, &getbuf, sizeof(getbuf), (void **)&resp);

		/*  check the response buff  */
		if ((res != BCME_OK) || (resp == NULL)) {
			goto fail;
		}

		uint len = wl_xtlv_iovt2len(sub->type);
		uint32 v32;

		switch (len) {
			case sizeof(uint8):
				v32 = *resp;
				break;
			case sizeof(uint16):
				v32 = load16_ua(resp);
				break;
			case sizeof(uint32):
				v32 = load32_ua(resp);
				break;
			default:
				v32 = ~0;
				break;
		}
		v32 = dtoh32(v32);
		printf("%u\n", v32);
	/* set */
	} else {
		res = BCME_UNSUPPORTED;
		printf("Set unsupported %d\n", res);
	}
	return res;
fail:
	fprintf(stderr, "error:%d\n", res);
	return res;

}

/* To get the value of bfe_sts_cap lessthan 80MHz support Enabled/Disabled */
static int
wl_he_cmd_bfe_sts_cap(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	bcm_xtlv_t getbuf;
	uint8 *resp;

	memset(&getbuf, 0, sizeof(getbuf));
	getbuf.id = sub->id;
	getbuf.len = 0;

	/* get */
	if (*argv == NULL) {

		/* send getbuf iovar */
		res = wlu_var_getbuf_sm(wl, cmd->name, &getbuf, sizeof(getbuf), (void **)&resp);

		/*  check the response buff  */
		if ((res != BCME_OK) || (resp == NULL)) {
			goto fail;
		}

		uint len = wl_xtlv_iovt2len(sub->type);
		uint32 v32;

		switch (len) {
			case sizeof(uint8):
				v32 = *resp;
				break;
			case sizeof(uint16):
				v32 = load16_ua(resp);
				break;
			case sizeof(uint32):
				v32 = load32_ua(resp);
				break;
			default:
				v32 = ~0;
				break;
		}
		v32 = dtoh32(v32);
		printf("%u\n", v32);
	/* set */
	} else {
		res = BCME_UNSUPPORTED;
		printf("Set unsupported %d\n", res);
	}
	return res;
fail:
	fprintf(stderr, "error:%d\n", res);
	return res;

}

/* To get the value of bfe_sts_bw160_cap GE 80MHz support Enabled/Disabled */
static int
wl_he_cmd_bfe_sts_bw160_cap(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	bcm_xtlv_t getbuf;
	uint8 *resp;

	memset(&getbuf, 0, sizeof(getbuf));
	getbuf.id = sub->id;
	getbuf.len = 0;

	/* get */
	if (*argv == NULL) {

		/* send getbuf iovar */
		res = wlu_var_getbuf_sm(wl, cmd->name, &getbuf, sizeof(getbuf), (void **)&resp);

		/*  check the response buff  */
		if ((res != BCME_OK) || (resp == NULL)) {
			goto fail;
		}

		uint len = wl_xtlv_iovt2len(sub->type);
		uint32 v32;

		switch (len) {
			case sizeof(uint8):
				v32 = *resp;
				break;
			case sizeof(uint16):
				v32 = load16_ua(resp);
				break;
			case sizeof(uint32):
				v32 = load32_ua(resp);
				break;
			default:
				v32 = ~0;
				break;
		}
		v32 = dtoh32(v32);
		printf("%u\n", v32);
	/* set */
	} else {
		res = BCME_UNSUPPORTED;
		printf("Set unsupported %d\n", res);
	}
	return res;
fail:
	fprintf(stderr, "error:%d\n", res);
	return res;

}
