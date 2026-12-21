/*
 * wl mlo command module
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
 * $Id: wluc_mlo.c 858739 2025-07-21 06:01:46Z $
 */

#include <wlioctl.h>

#if	defined(DONGLEBUILD)
#include <typedefs.h>
#include <osl.h>
#endif

#include <bcmutils.h>
#include <bcmendian.h>
#include "wlu_common.h"
#include "wlu.h"
#include <miniopt.h>

#define MLO_CMD_HELP_STR \
	"Multilink module commands\n\n" \
	"\tUsage: wl mlo [command] [cmd options]\n\n" \
	"Available commands and command options:\n" \
	"\twl mlo tidmap - configure TID-to-link mapping\n" \
	"\t\t-d <direction> 0 (uplink), 1 (downlink), 2 (both)\n" \
	"\t\t-l <link id> [TIDs list]\n" \
	"\t\t-f <force> 0(use tid map sent by sta) 1(override tid map sent by sta)\n" \
	"\t\t-ns    - Type of the supported mapping negotiation (0/1/3)\n" \
	"\t\t-time  - start time in beacons of the advertised mapping\n" \
	"\t\t-dur   - duration in ms of the advertised mapping)\n" \
	"\t\t--def  - set default mapping\n" \
	"\t\t--neg  - start mapping negotiation\n" \
	"\t\t--pref - negotiate preferred mapping if indicated by the AP\n" \
	"\t\t--adv  - start advertised mapping\n" \
	"\t\t--peer - set tid2link mapping for MLD scb\n" \
	"\t\texample: wl mlo tidmap -d 2 -l 0 [0 1 3 4] -l 1 [2 5 6 7] --neg\n" \
	"\t\texample: wl mlo tidmap -d 2 -l 0 [0 1 3 4] -l 1 [2 5 6 7] --pref\n" \
	"\t\texample: wl mlo tidmap -d 2 -l 0 [0 1 3 4] -l 1 [2 5 6 7] --adv -time 20 -dur 6000\n" \
	"\twl mlo tidmap_enab - Enable(1)/Disable(0) ttlm feature\n" \
	"\twl mlo info - MLO information\n" \
	"\twl mlo emlsr - Enable(1)/Disable(0) emlsr\n" \
	"\t\texample: wl mlo emlsr 0\n" \
	"\twl mlo emlmr - Enable(1)/Disable(0) emlmr\n" \
	"\t\texample: wl mlo emlmr 0\n" \
	"\twl mlo mlsr - Enable(1)/Disable(0) mlsr\n" \
	"\t\texample: wl mlo mlsr 0\n" \
	"\twl mlo scb_stats <xx:xx:xx:xx:xx:xx> - Get Tx/Rx SCB stats.\n" \
	"\twl mlo scb_stats <xx:xx:xx:xx:xx:xx> clear - Clear Tx/Rx SCB stats.\n" \
	"\twl mlo del_link <timeout in seconds> - delete a link from MLD \n" \
	"\t\t example: wl mlo del_link 10 - deleting the link in 10s\n" \
	"\twl mlo add_link <timeout in seconds> - add a link to MLD \n" \
	"\t\t example: wl mlo add_link 10 - adding the link in 10s\n" \
	"\twl mlo emlresp [0|1] - enable/disable EHT EML OMN response for BSS\n" \
	"\twl mlo btm_req - send BSS transition management request frame\n" \
	"\tUsage: wl mlo btm_req -m <MLD ADDR> -c <CLIENT MAC> -l <Link ID> -p <bss_trans_pref>" \
	"<reqmode> <disassoc timer>\n" \
	"\t\tmld_addr: MLD mac address of reported AP\n" \
	"\t\tclient_mac: mac address of STA to which btm req is initiated\n" \
	"\t\tlinkid: Link Id of reported AP\n" \
	"\t\tbss_trans_preference: BTM preference for reported AP\n" \
	"\t\treqmode: request mode of BSS transition request\n" \
	"\t\tdisassoc timer: time after which sta will be disassociated, in unit of TBTT.\n" \
	"\twl mlo reclink_bmap_peraid <aid> <link_idx_bitmap>\n" \
	"\t\t <aid>\t provide link recommendation for the corresonding aid\n" \
	"\t\t <link_idx_bitmap>\t Corresponds to bitmap of links recommended by the AP\n" \
	"\t\t                  \t for the UL/DL traffic. \n" \
	"\t\t                  \t Each bit position corresponds to link_idx value, if set the\n" \
	"\t\t                  \t link is recommended else there is no recommendation\n" \
	"\t\t                  \t for this link. \n" \
	"\t\t Example: wl mlo reclink_bmap_peraid 160(aid) 3(link 0 and link 1 is enabled)\n" \
	"\twl mlo critical_flag_enab - En(1)/Dis(0) critical flag cap in beacon/proberesponse\n" \
	"\t\texample: wl mlo critical_flag_enab 1\n" \
	"\twl mlo frameburst [0|1] - enable/disable mlo frameburst\n" \
	"\twl mlo one_link_emlsr [1|0] - enable/disable single link emlsr\n" \
	"\twl mlo recm_max_sim_links  - set/get  Recommended Max Simultaneous Links\n" \
	""
cmd_func_t wl_mlo_cmd;

static sub_cmd_func_t wl_mlo_cmd_tid_map;
static sub_cmd_func_t wl_mlo_cmd_tid_map_neg;
static sub_cmd_func_t wl_mlo_cmd_info;
static sub_cmd_func_t wl_mlo_scb_stats;
static sub_cmd_func_t wl_mlo_add_del_link, wl_mlo_add_link, wl_mlo_del_link;
static sub_cmd_func_t wl_mlo_add_del_nlinks;
static sub_cmd_func_t wl_mlo_medium_sync_data;
static sub_cmd_func_t wl_mlo_btm_req;
static sub_cmd_func_t wl_mlo_link_recm_per_aid;
static sub_cmd_func_t wl_mlo_adv_ttlm_tune;

/* wl mlo top level command list */
static cmd_t wl_mlo_cmds[] = {
	{"mlo", wl_mlo_cmd, WLC_GET_VAR, WLC_SET_VAR, MLO_CMD_HELP_STR },
	{ NULL, NULL, 0, 0, NULL }
};

static char *client_mode[] = {"STR", "NSTR", "EMLSR"};
static char *buf;
/* module initialization */
void
wluc_mlo_module_init(void)
{
	/* get the global buf */
	buf = wl_get_buf();
	/* register MLO commands */
	wl_module_cmds_register(wl_mlo_cmds);
}

/* wl mlo sub cmd list */
static const sub_cmd_t mlo_cmd_list[] = {
	/* wl mlo enab */
	{"enab", WL_MLO_CMD_ENAB, IOVT_UINT8, wl_sub_cmd_uint},
	{"tidmap", WL_MLO_CMD_TID_MAP, IOVT_BUFFER, wl_mlo_cmd_tid_map},
	{"tidmap_enab", WL_MLO_CMD_TID_MAP_ENAB, IOVT_UINT8, wl_sub_cmd_uint},
	{"tidneg", WL_MLO_CMD_TID_MAP_NEG, IOVT_BUFFER, wl_mlo_cmd_tid_map_neg},
	{"emlsr", WL_MLO_CMD_EMLSR, IOVT_UINT8, wl_sub_cmd_uint},
	{"emlmr", WL_MLO_CMD_EMLMR, IOVT_UINT8, wl_sub_cmd_uint},
	{"info", WL_MLO_CMD_INFO, IOVT_BUFFER, wl_mlo_cmd_info},
	{"scb_stats", WL_MLO_CMD_SCB_STATS, IOVT_BUFFER, wl_mlo_scb_stats},
	{"add_del_link", WL_MLO_CMD_ADD_DEL_LINK, IOVT_BUFFER, wl_mlo_add_del_link},
	{"add_link", WL_MLO_CMD_ADD_DEL_LINK, IOVT_BUFFER, wl_mlo_add_link},
	{"del_link", WL_MLO_CMD_ADD_DEL_LINK, IOVT_BUFFER, wl_mlo_del_link},
	{"add_del_nlinks", WL_MLO_CMD_ADD_DEL_NLINKS, IOVT_BUFFER, wl_mlo_add_del_nlinks},
	{"emlresp", WL_MLO_CMD_EMLRESP, IOVT_BOOL, wl_sub_cmd_uint},
	{"medium_sync", WL_MLO_CMD_MEDIUM_SYNC, IOVT_BUFFER, wl_mlo_medium_sync_data},
	{"ps_linkmem_update", WL_MLO_CMD_PS_LINKMEM_UPDATE, IOVT_UINT8, wl_sub_cmd_uint},
	{"btm_req", WL_MLO_CMD_BTM_REQ, IOVT_BUFFER, wl_mlo_btm_req},
	{"reclink_bmap_peraid", WL_MLO_CMD_REC_LINKBMAP_PER_AID, IOVT_BUFFER,
	wl_mlo_link_recm_per_aid},
	{"critical_flag_enab", WL_MLO_CMD_CRITICAL_FLAG_ENAB, IOVT_UINT8, wl_sub_cmd_uint},
	{"adv_ttlm_tune", WL_MLO_CMD_ADV_TTLM_TUNE, IOVT_BUFFER, wl_mlo_adv_ttlm_tune},
	{"frameburst", WL_MLO_CMD_FRAMEBURST, IOVT_UINT8, wl_sub_cmd_uint},
	{"sw_dtim_sync", WL_MLO_CMD_SW_DTIM_SYNC, IOVT_UINT8, wl_sub_cmd_uint},
	{"one_link_emlsr", WL_MLO_CMD_ONE_LINK_EMLSR, IOVT_UINT8, wl_sub_cmd_uint},
	{"recm_max_sim_links", WL_MLO_CMD_RECM_MAX_SIM_LINKS, IOVT_UINT8, wl_sub_cmd_uint},
	{"mlsr", WL_MLO_CMD_MLSR, IOVT_UINT8, wl_sub_cmd_uint},
	{ NULL, 0, 0, NULL}
};
/* wl mlo command */
int
wl_mlo_cmd(void *wl, cmd_t *cmd, char **argv)
{
	const sub_cmd_t *sub = mlo_cmd_list;
	char *mlo_query[2] = {"enab", NULL};
	int ret = BCME_USAGE_ERROR;

	/* skip to cmd name after "mlo" */
	argv++;

	if (!*argv) {
		/* query he "enab" state */
		argv = mlo_query;
	}
	if (*argv == NULL) {
		return BCME_USAGE_ERROR;
	}

	if (!strcmp(*argv, "-h") || !strcmp(*argv, "help"))  {
		/* help , or -h* */
		return BCME_USAGE_ERROR;
	}

	while (sub->name != NULL) {
		if (strcmp(sub->name, *argv) == 0)  {
			/* dispacth subcmd to the handler */
			if (sub->hdlr != NULL) {
				ret = sub->hdlr(wl, cmd, sub, ++argv);
			}
			return ret;
		}
		sub ++;
	}

	return BCME_USAGE_ERROR;
}

static int
wl_mlo_cmd_get_tidmap(void *wl, struct ether_addr *ea, uint8** addr)
{
	int ret = BCME_OK;
	uint8 mybuf[WLC_IOCTL_SMLEN];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);

	if (ea != NULL) {
		ret = bcm_pack_xtlv_entry(&rem, &rem_len, WL_MLO_CMD_TID_MAP,
			ETHER_ADDR_LEN, (uint8*)ea, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			return ret;
		}
	} else {
		bcm_xtlv_t *getbuf = (bcm_xtlv_t *)mybuf;

		getbuf->id = WL_MLO_CMD_TID_MAP;
		getbuf->len = 0;
	}
	ret = wlu_var_getbuf_sm(wl, "mlo", &mybuf, WLC_IOCTL_SMLEN, (void **)addr);

	return ret;
}

static void
wl_mlo_cmd_tidmap_print(uint8 *resp)
{
	uint16 i = 0;
	wl_mlo_t2l_map_iov_t *tid_map = (wl_mlo_t2l_map_iov_t *)resp;
	wl_mlo_t2l_map_t *link_tid_map = NULL;
	uint8 num_links = WL_MLO_TID_MAP_NUM_LINKS_GET(tid_map);
	uint8 version = 0;

	version = tid_map->version;
	if (version > WL_MLO_TID_MAP_VER) {
		printf("Supported tidmap version : %d but received Version : %d "
			"from peer\n",
			WL_MLO_TID_MAP_VER, version);
		return;
	}
	printf("TID Map version : %d\n", tid_map->version);

	if (WL_MLO_TID_MAP_CFG_GET(tid_map)) {
		wl_mlo_tid_map_cfg_t *cfg = WL_MLO_TID_MAP_CFG_PTR(tid_map);
		printf("Negotiation Supported by the peer: %d\n",
			WL_MLO_TID_MAP_CFG_NEG_SUPPORT_GET(cfg));
	}

	if (WL_MLO_TID_MAP_PREF_GET(tid_map)) {
		printf("Mapping is suggested by the AP (preferred mapping)\n");
	}
	printf("Mapping type: ");

	if (WL_MLO_TID_MAP_ADV_GET(tid_map)) {
		wl_mlo_tid_map_adv_t *adv = WL_MLO_TID_MAP_ADV_PTR(tid_map);
		printf("Advertised\n\tExpected duration %d ms\n", adv->duration);
	} else if (WL_MLO_TID_MAP_PREF_GET(tid_map)) {
		printf("Preferred mapping\n");
	} else if (WL_MLO_TID_MAP_NEG_GET(tid_map)) {
		printf("Negotiated\n");
	} else if (WL_MLO_TID_MAP_FORCE_GET(tid_map)) {
		printf("forced\n");
	} else if (WL_MLO_TID_MAP_DEF_GET(tid_map)) {
		printf("default\n");
		return;
	} else {
		printf("Not specified\n");
	}

	if (!num_links) {
		return;
	}

	link_tid_map = (wl_mlo_t2l_map_t*)((uint8*)tid_map +
		WL_MLO_LINK_TID_MAP_OFFSET(tid_map));

	for (i = 0; i < num_links; i++) {
		printf("\tTid Map of link id: %d : 0x%02x[uplink]/"
			"0x%02x[downlink] \n",
			link_tid_map[i].link_id, link_tid_map[i].tid_map[EHT_TID_MAP_DIR_UPLINK],
			link_tid_map[i].tid_map[EHT_TID_MAP_DIR_UPLINK]);
	}
}

/* tidmap command */
static int
wl_mlo_cmd_tid_map(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int res = BCME_OK;
	wl_mlo_t2l_map_iov_t *tid_map = NULL;
	wl_mlo_t2l_map_t link_tid_map[MAX_MLO_LINKS];
	uint32 tid_map_size = 0;
	uint8 mybuf[64];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	uint8 *resp = NULL;
	uint16 offset = 0;
	uint8 num_links = 0;
	struct ether_addr ea;
	wl_mlo_tid_map_cfg_t cfg;
	wl_mlo_tid_map_adv_t adv;
	wl_mlo_tid_map_peer_t peer;

	bzero(&cfg, sizeof(wl_mlo_tid_map_cfg_t));
	bzero(&adv, sizeof(wl_mlo_tid_map_adv_t));
	bzero(&peer, sizeof(wl_mlo_tid_map_peer_t));

	if (*argv == NULL) {
		res = wl_mlo_cmd_get_tidmap(wl, NULL, &resp);
		if (res != BCME_OK || resp == NULL) {
			return res;
		}
		wl_mlo_cmd_tidmap_print(resp);
		return res;
	} else {
		if (wl_ether_atoe(*argv, &ea)) {
			res = wl_mlo_cmd_get_tidmap(wl, &ea, &resp);
			if (res != BCME_OK || resp == NULL) {
				return res;
			}
			wl_mlo_cmd_tidmap_print(resp);
			return res;
		}
	}

	tid_map_size = WL_MLO_MAX_TID_MAP_SIZE;
	if ((tid_map = malloc(tid_map_size)) == NULL) {
		fprintf(stderr, "ERROR: Failed to alloc tid_to_link_map info\n");
		res = BCME_NOMEM;
		return res;
	}
	bzero(tid_map, tid_map_size);
	tid_map->version = WL_MLO_TID_MAP_VER;

	while (*argv) {
		if (!strcmp(*argv, "-d")) {
			argv++;

			if (*argv) {
				WL_MLO_TID_MAP_DIR_SET(tid_map, atoi(*(argv)));
			}
			argv++;
		} else if (!strcmp(*argv, "-f")) {
			argv++;

			if (*argv) {
				WL_MLO_TID_MAP_FORCE_SET(tid_map, atoi(*(argv)));
			}
			argv++;
		} else if (!strcmp(*argv, "-l")) {
			const char* tid_list = 0;
			uint8 d = WL_MLO_TID_MAP_DIR_GET(tid_map);
			uint8 tidmap = 0;
			bool arr_valid = FALSE;

			if (num_links >= MAX_MLO_LINKS) {
				fprintf(stderr, "ERROR: too many links, max is %d\n",
						MAX_MLO_LINKS);
				res = BCME_USAGE_ERROR;
				goto fail;
			}

			argv++;

			if (*argv) {
				link_tid_map[num_links].link_id = atoi(*(argv));
			}

			argv++;

			if (*argv) {
				tid_list = strchr((const char*)*argv, '[');
			}

			if (!tid_list) {
				/* no TIDs list means default mapping */
				link_tid_map[num_links].tid_map[EHT_TID_MAP_DIR_UPLINK] =
					WLC_MLO_TID_MAP_DEF;
				link_tid_map[num_links].tid_map[EHT_TID_MAP_DIR_DNLINK] =
					WLC_MLO_TID_MAP_DEF;
				num_links++;
				continue;
			}

			if (strstr(*argv, "[]") != 0) {
				arr_valid = TRUE;
			} else {
				while ((*argv != NULL) && (strstr(*argv, "]") == 0) &&
						(strcmp(*argv, "-l"))) {
					argv++;

					if ((*argv != NULL) && strstr(*argv, "]") != 0) {
						arr_valid = TRUE;
					}
				}
			}

			if (arr_valid == FALSE) {
				fprintf(stderr, "ERROR: invalid tid list\n");
				res = BCME_USAGE_ERROR;
				goto fail;
			}
			argv++;

			while (strcmp(tid_list, "]") != 0) {
				uint8 tid;

				if (!isdigit(*tid_list)) {
					tid_list++;
					continue;
				}
				tid = atoi(tid_list);
				if (tid > 7) {
					fprintf(stderr, "ERROR: invalid tid %d\n",
							tid);
					res = BCME_USAGE_ERROR;
					goto fail;
				}
				tidmap |= (1u << tid);
				tid_list++;
			}

			if (EHT_TID_MAP_DIR_BOTH == d) {
				link_tid_map[num_links].tid_map[EHT_TID_MAP_DIR_UPLINK] = tidmap;
				link_tid_map[num_links].tid_map[EHT_TID_MAP_DIR_DNLINK] = tidmap;
			} else {
				link_tid_map[num_links].tid_map[d] = tidmap;
			}
			num_links++;
		} else if (!strcmp(*argv, "--def")) {
			WL_MLO_TID_MAP_DEF_SET(tid_map, 1u);
			argv++;
		} else if (!strcmp(*argv, "-ns")) {
			WL_MLO_TID_MAP_CFG_SET(tid_map, 1u);
			argv++;
			if (*argv) {
				WL_MLO_TID_MAP_CFG_NEG_SUPPORT_SET(&cfg, atoi(*(argv)));
			}
			argv++;
		} else if (!strcmp(*argv, "--neg")) {
			WL_MLO_TID_MAP_NEG_SET(tid_map, 1u);
			argv++;
		} else if (!strcmp(*argv, "--pref")) {
			WL_MLO_TID_MAP_PREF_SET(tid_map, 1u);
			argv++;
		} else if (!strcmp(*argv, "--adv")) {
			WL_MLO_TID_MAP_ADV_SET(tid_map, 1u);
			argv++;
		} else if (!strcmp(*argv, "-time")) {
			argv++;
			if (*argv) {
				adv.bcn_cnt = atoi(*(argv));
			}
			argv++;
		} else if (!strcmp(*argv, "-dur")) {
			argv++;
			if (*argv) {
				adv.duration = atoi(*(argv));
			}
			argv++;
		} else if (!strcmp(*argv, "--peer")) {
			argv++;
			if (*argv) {
				if (!wl_ether_atoe(*argv, (struct ether_addr *)&ea)) {
					fprintf(stderr, "ERROR: Invalid address '%s'\n", *argv);
					res = BCME_USAGE_ERROR;
					goto fail;
				}
				memcpy(&peer.peer_mac, (char*)&ea, ETHER_ADDR_LEN);
				WL_MLO_TID_MAP_PEER_SET(tid_map, 1u);
			}
			argv++;
		}
	}

	WL_MLO_TID_MAP_NUM_LINKS_SET(tid_map, num_links);

	tid_map_size = WL_MLO_TID_MAP_SIZE(tid_map);
	tid_map->length = tid_map_size;
	tid_map->version = WL_MLO_TID_MAP_VER;
	offset = OFFSETOF(wl_mlo_t2l_map_iov_t, params);

	if (WL_MLO_TID_MAP_ADV_GET(tid_map)) {
		memcpy((uint8*)tid_map + offset,
			(uint8*)&adv, sizeof(wl_mlo_tid_map_adv_t));
		offset += sizeof(wl_mlo_tid_map_adv_t);
	}

	if (WL_MLO_TID_MAP_CFG_GET(tid_map)) {
		memcpy((uint8*)tid_map + offset,
			(uint8*)&cfg, sizeof(wl_mlo_tid_map_cfg_t));
		offset += sizeof(wl_mlo_tid_map_cfg_t);
	}

	if (WL_MLO_TID_MAP_PEER_GET(tid_map)) {
		memcpy((uint8*)tid_map + offset,
			(uint8*)&peer, sizeof(wl_mlo_tid_map_peer_t));
		offset += sizeof(wl_mlo_tid_map_peer_t);
	}

	if (WL_MLO_TID_MAP_NUM_LINKS_GET(tid_map)) {
		memcpy((uint8*)tid_map + offset,
			(uint8*)&link_tid_map,
			sizeof(wl_mlo_t2l_map_t) * WL_MLO_TID_MAP_NUM_LINKS_GET(tid_map));
	}

	res = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id,
		tid_map_size, (uint8 *)tid_map, BCM_XTLV_OPTION_ALIGN32);
	if (res != BCME_OK) {
		goto fail;
	}

	res = wlu_var_setbuf(wl, cmd->name, mybuf, sizeof(mybuf) - rem_len);

fail:
	free(tid_map);
	if (res != BCME_OK) {
		fprintf(stderr, "error:%d\n", res);
	}

	return res;
}

/* initiate a TID-to-Link Mapping negotiation process... */
static int
wl_mlo_cmd_tid_map_neg(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	uint8 mybuf[64] = {0};
	wl_mlo_tid_map_neg_v1_t *params = NULL;
	uint params_len = 0;
	uint8 *rem = (uint8 *)mybuf;
	uint16 rem_len = sizeof(mybuf);
	int ret = BCME_OK;
	bool peer = FALSE;
	UNUSED_PARAMETER(sub);

	if ((params = malloc(sizeof(*params) + ETHER_ADDR_LEN)) == NULL) {
		fprintf(stderr, "ERROR: Failed to alloc tid_to_link_map info\n");
		ret = BCME_NOMEM;
		goto fail;
	}
	bzero(params, params_len);

	params->action = EHT_PAF_ACT_TID_MAP_REQ;

	while (*argv != NULL) {
		if (!strcmp(*argv, "--action")) {
			if (*(++argv) == NULL) {
				fprintf(stderr, "ERROR: option '--action' requires parameter\n");
				ret = BCME_USAGE_ERROR;
				goto fail;

			}
			if (!strcmp(*argv, "request")) {
				params->action = EHT_PAF_ACT_TID_MAP_REQ;
			} else if (!strcmp(*argv, "teardown")) {
				params->action = EHT_PAF_ACT_TID_MAP_TEARDN;
			} else {
				fprintf(stderr, "ERROR: Invalid action '%s'\n", *argv);
				ret = BCME_USAGE_ERROR;
				goto fail;
			}
		} else if (!strcmp(*argv, "--peer")) {
			if (*(++argv) == NULL) {
				fprintf(stderr, "ERROR: option '--peer' requires parameter\n");
				ret = BCME_USAGE_ERROR;
				goto fail;
			}
			if (!wl_ether_atoe(*argv, (struct ether_addr *)params->data)) {
				fprintf(stderr, "ERROR: Invalid address '%s'\n", *argv);
				ret = BCME_USAGE_ERROR;
				goto fail;
			}
			peer = TRUE;
		} else {
			fprintf(stderr, "ERROR: Invalid option '%s'\n", *argv);
			ret = BCME_USAGE_ERROR;
			goto fail;
		}
		++argv;
	}
	params_len = sizeof(*params);
	if (TRUE == peer) {
		params_len += ETHER_ADDR_LEN;
	}

	params->length = params_len;
	params->version = WL_MLO_TID_MAP_NEG_VER_1;
	ret = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id,
			params_len, (uint8 *)params, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	ret = wlu_var_setbuf(wl, cmd->name, mybuf, sizeof(mybuf) - rem_len);
fail:
	if (ret != BCME_OK) {
		fprintf(stderr, "error:%d\n", ret);
	}
	free(params);
	return ret;
}

static const char *
wl_band_to_string(uint band)
{
	static const char str_2G[] = "2G";
	static const char str_5G[] = "5G";
	static const char str_6G[] = "6G";
	static const char str_default[] = "unknown";

	switch (band)
	{
		case WLC_BAND_2G: return str_2G;
		case WLC_BAND_5G: return str_5G;
		case WLC_BAND_6G: return str_6G;
		default : return str_default;
	}
}

static void
wl_mlo_bitmap_to_string(char *str, uint str_len, uint bitmap, uint8 *bandtype)
{
	uint i;
	bool space = FALSE;

	strlcpy(str, "", str_len);
	for (i = 0; i < MAX_MLO_LINKS; i++) {
		if (NBITVAL(i) & bitmap) {
			if (space) {
				strlcat_s(str, " ", str_len);
			}
			strlcat_s(str, wl_band_to_string(bandtype[i]), str_len);
			space = TRUE;
		}
	}
}

static int
wl_mlo_cmd_info(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int iter, i, idx, err = BCME_OK;
	uint8 *mybuf = NULL, *rem = NULL;
	uint16 rem_len = WLC_IOCTL_MEDLEN;
	wl_mlo_info_v1_t *mlo_info = NULL;
	uint16 in_len = BCM_XTLV_HDR_SIZE;
	uint8 *resp = NULL;
	chanspec_t chanspec = 0;
	char chspec_str[CHANSPEC_STR_LEN];
	uint8 bandtype[MAX_MLO_LINKS];

	BCM_REFERENCE(sub);
	BCM_REFERENCE(argv);

	mybuf = calloc(1, WLC_IOCTL_SMLEN);
	if (mybuf == NULL) {
		err = BCME_NOMEM;
		goto end;
	}
	rem = mybuf;

	if ((err = bcm_pack_xtlv_entry(&rem, &rem_len, WL_MLO_CMD_INFO,
			in_len, (uint8 *)&mlo_info, BCM_XTLV_OPTION_ALIGN32)) < 0) {
		goto end;
	}

	if ((err = wlu_var_getbuf(wl, cmd->name, mybuf, WLC_IOCTL_SMLEN, (void **)&resp)) < 0) {
		goto end;
	}

	if (err == BCME_OK && resp != NULL) {
		mlo_info = (wl_mlo_info_v1_t *)resp;
		mlo_info->len = dtoh16(mlo_info->len);

		if (mlo_info->ver > WL_MLO_INFO_VER) {
			printf("Supported mlo_info version: %d but received version: %d\n",
				WL_MLO_INFO_VER, mlo_info->ver);
			err = BCME_ERROR;
			goto end;
		}

		if ((mlo_info->len > WLC_IOCTL_MAXLEN) || (mlo_info->len < (sizeof(*mlo_info) +
			mlo_info->no_of_mlo_scb * sizeof(*(mlo_info->msi))))) {
			err = BCME_BUFTOOSHORT;
			goto end;
		}

		printf("VER: %d\n", mlo_info->ver);
		printf("MLO_ACTIVE:%s mlc_wlc_up_bm:%x", mlo_info->mlo_active ? "TRUE" : "FALSE",
			mlo_info->linkup_mlc_wlc_up_bm);
		if (mlo_info->fix_rate_bm) {
			printf(", fix_rate_bm:%x\n", mlo_info->fix_rate_bm);
		} else {
			printf("\n");
		}
		printf("MLD%d:: nlink %d MLD %s ENAB: %d ttlm_ns: %d\n",
			mlo_info->mld_unit, mlo_info->num_links,
			wl_ether_etoa(&mlo_info->self_mld_addr), mlo_info->enab,
			mlo_info->tid_map_neg_mode);
		printf("Supported Client Modes:");
		if (isbitset(mlo_info->flags, MLO_STR)) {
			printf(" STR");
		}
		if (isbitset(mlo_info->flags, MLO_EMLSR)) {
			printf(" EMLSR");
		}
		if (isbitset(mlo_info->flags, MLO_MLSR)) {
			printf(" MLMR");
		}
		printf("\n");
		if ((mlo_info->enab) && (mlo_info->num_links <= ARRAYSIZE(mlo_info->mli))) {
			for (i = 0; i < mlo_info->num_links; i++) {
				chanspec = wl_chspec32_from_driver(mlo_info->mli[i].chspec);
				if (!chanspec) {
					continue;
				}
				bandtype[mlo_info->mli[i].link_id] = CHSPEC_BANDTYPE(chanspec);
				printf("\tlink%d: [%s] wl%d", mlo_info->mli[i].link_id,
					wl_band_to_string(CHSPEC_BANDTYPE(chanspec)),
					mlo_info->mli[i].wlc_unit);
				if (mlo_info->mli[i].bsscfg_unit)
					printf(".%d", mlo_info->mli[i].bsscfg_unit);
				printf(" bsschg %d addr %s mode %s",
					mlo_info->mli[i].bss_chg,
					wl_ether_etoa(&mlo_info->mli[i].link_addr),
					(mlo_info->mli[i].mode == WL_MLO_LINK_MODE_AP) ?
					"AP" : "STA");

				wf_chspec_ntoa(chanspec, chspec_str);
				printf(" chanspec %s (0x%x)\n", chspec_str, chanspec);

				printf("\t\tChannels: ");
				if (mlo_info->mli[i].chan_count &&
					(mlo_info->mli[i].chan_count < WL_MAXCHAN_PERLINK)) {
					for (idx = 0; idx < mlo_info->mli[i].chan_count; idx++) {
						printf("  %d", mlo_info->mli[i].channels[idx]);
					}
				}
				printf("\n");
			}
		}

		if (mlo_info->no_of_mlo_scb && (mlo_info->no_of_mlo_scb < WLU_MAXSCB)) {
			char str_active_bitmap[20];
			char str_assoc_bitmap[20];
			for (iter = 0; iter < mlo_info->no_of_mlo_scb; iter++) {
				/* link 0/MAP must have fixed rate set */
				uint8 fix_rate_tgt = mlo_info->msi[iter].assoc_linkid_bmp
					| (1 << 0);

				printf("MLO SCB: %s",
					wl_ether_etoa(&mlo_info->msi[iter].ea));
				printf("/MLD-%s",
					wl_ether_etoa(&mlo_info->msi[iter].peer_mld_addr));
#ifdef WLU_ALIAS
				printf(" %s", wl_alias_name_if_found(wlu_alias,
					&mlo_info->msi[iter].peer_mld_addr));
#endif /* WLU_ALIAS */
				wl_mlo_bitmap_to_string(str_active_bitmap,
					sizeof(str_active_bitmap),
					mlo_info->msi[iter].active_link_map, bandtype);
				wl_mlo_bitmap_to_string(str_assoc_bitmap,
					sizeof(str_assoc_bitmap),
					mlo_info->msi[iter].assoc_linkid_bmp, bandtype);
				printf("\n\taid %d amt_idx %d"
					" associated to link%d active_link_map 0x%x [%s]"
					" assoc_link_bmp 0x%x [%s]\n",
					dtoh16(mlo_info->msi[iter].aid),
					dtoh16(mlo_info->msi[iter].amt_idx),
					mlo_info->msi[iter].scb_link_id,
					mlo_info->msi[iter].active_link_map, str_active_bitmap,
					mlo_info->msi[iter].assoc_linkid_bmp, str_assoc_bitmap);
				printf("\tTid Map: 0x%x[uplink]/0x%x[downlink] ",
					mlo_info->msi[iter].ttlm[0], mlo_info->msi[iter].ttlm[1]);
				if (mlo_info->msi[iter].mode < ARRAYSIZE(client_mode)) {
					printf("Client Mode : %s",
						client_mode[mlo_info->msi[iter].mode]);
					if (mlo_info->msi[iter].mode == MLO_EMLSR) {
						printf("EML bitmap : 0x%x Type : 0x%x",
							mlo_info->msi[iter].eml_bitmap,
							mlo_info->msi[iter].emlsr_type);
					}
				} else {
					printf("Client Mode : %d (UNKNOWN)",
						mlo_info->msi[iter].mode);
				}

				printf(", Rate: %s\n", (mlo_info->fix_rate_bm & fix_rate_tgt) ==
					fix_rate_tgt ? "fix" : "auto");
			}
		}
	}
end:
	if (mybuf) {
		free(mybuf);
	}
	if (err != BCME_OK) {
		printf("mlo info iovar failed with err[%d]\n", err);
	}
	return err;
}

static int
wl_mlo_scb_stats(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int ret = BCME_OK;
	uint i, j, k, idx, rssi_window_sz = 0;
	uint8 *mybuf = NULL, *rem = NULL;
	uint16 rem_len = WLC_IOCTL_MEDLEN;
	wl_scb_mlo_stats_v2_t *pstats;
	struct ether_addr ea;
	void *resp = NULL;
	bool ncons = FALSE;
	int avg_rssi = 0, avg_ant_rssi = 0, cnt = 0, per_ant_cnt = 0;
	int8 *row;

	if (!*argv || !wl_ether_atoe(*argv, &ea)) {
		printf(" ERROR: %s ether addr is not a valid address\n", *argv);
		ret = BCME_USAGE_ERROR;
		goto end;
	}

	mybuf = calloc(1, WLC_IOCTL_MEDLEN);

	if (mybuf == NULL) {
		ret = BCME_NOMEM;
		goto end;
	}
	rem = mybuf;

	ret = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id, ETHER_ADDR_LEN,
		(uint8 *)&ea, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto end;
	}

	argv++;

	if (*argv != NULL && !strcmp(*argv, "-n")) {
		ncons = TRUE;
		argv++;
	}
	/* get stats */
	if (*argv == NULL) {
		ret = wlu_var_getbuf(wl, cmd->name, mybuf, WLC_IOCTL_MEDLEN, (void **)&resp);
		if (ret != BCME_OK) {
			printf(" ERROR: in getting stats, only SUPPORTED at Main %d\n", ret);
			ret = BCME_ERROR;
			goto end;
		}

		pstats = (wl_scb_mlo_stats_v2_t *)resp;
		pstats->ver = dtoh16(pstats->ver);

		/* Report unrecognized version */
		if (pstats->ver > WL_SCB_MLO_STATS_VER_2) {
			printf(" ERROR: unknown driver station info version %d\n", pstats->ver);
			ret = BCME_ERROR;
			goto end;
		}

		pstats->len = dtoh16(pstats->len);

		for (i = 0; i < MAX_MLO_LINKS; i++) {
			pstats->tx_pkts[i] = dtoh32(pstats->tx_pkts[i]);
			pstats->tx_failures[i] = dtoh32(pstats->tx_failures[i]);
			pstats->tx_pkts_total[i] = dtoh32(pstats->tx_pkts_total[i]);
			pstats->rx_pkts[i] = dtoh32(pstats->rx_pkts[i]);
			pstats->tx_pkts_ncons[i] = dtoh32(pstats->tx_pkts_ncons[i]);
			pstats->rx_rspec[i] = dtoh32(pstats->rx_rspec[i]);
			pstats->tx_rspec[i] = dtoh32(pstats->tx_rspec[i]);
			pstats->rx_mcast_pkts[i] = dtoh32(pstats->rx_mcast_pkts[i]);
			pstats->rx_bytes[i] = dtoh64(pstats->rx_bytes[i]);
			pstats->rx_mcast_bytes[i] = dtoh64(pstats->rx_mcast_bytes[i]);
		}

		printf("[VER %d] STA %s", pstats->ver, wl_ether_etoa(&ea));
#ifdef WLU_ALIAS
		printf(" %s", wl_alias_name_if_found(wlu_alias, &ea));
#endif /* WLU_ALIAS */
		printf("\n\tlink_id        :\t0\t1\t2\n");
		printf("Tx Stats:\n");
		printf("\ttx_pkts_acked  :\t%d\t%d\t%d\n", pstats->tx_pkts[0],
			pstats->tx_pkts[1], pstats->tx_pkts[2]);
		printf("\tphy_tx_errors  :\t%d\t%d\t%d\n", pstats->tx_failures[0],
			pstats->tx_failures[1], pstats->tx_failures[2]);
		printf("\ttx_pkts_total  :\t%d\t%d\t%d\n", pstats->tx_pkts_total[0],
			pstats->tx_pkts_total[1], pstats->tx_pkts_total[2]);
		if (ncons) {
			printf("\ttx_pkts_ncons  :\t%d\t%d\t%d\n", pstats->tx_pkts_ncons[0],
				pstats->tx_pkts_ncons[1], pstats->tx_pkts_ncons[2]);
		}
		printf("\ttx_rate (kbps) :\t%d\t%d\t%d\n",
			pstats->tx_rspec[0], pstats->tx_rspec[1], pstats->tx_rspec[2]);

		printf("Rx Stats:\n");
		printf("\trx_pkts        :\t%d\t%d\t%d\n",
				pstats->rx_pkts[0], pstats->rx_pkts[1], pstats->rx_pkts[2]);
		printf("\trx_bytes       :\t%llu\t%llu\t%llu\n",
				pstats->rx_bytes[0], pstats->rx_bytes[1], pstats->rx_bytes[2]);
		printf("\trx_mcast_pkts  :\t%d\t%d\t%d\n",
				pstats->rx_mcast_pkts[0], pstats->rx_mcast_pkts[1],
				pstats->rx_mcast_pkts[2]);
		printf("\trx_mcast_bytes :\t%llu\t%llu\t%llu\n",
				pstats->rx_mcast_bytes[0], pstats->rx_mcast_bytes[1],
				pstats->rx_mcast_bytes[2]);
		printf("\trx_rate (kbps) :\t%d\t%d\t%d\n",
				pstats->rx_rspec[0], pstats->rx_rspec[1], pstats->rx_rspec[2]);
		/* RSSI */
		for (i = 0; i < (MAX_MLO_LINKS - 1); i++) {
			avg_rssi = 0, cnt = 0;
			if (!(pstats->assoc_linkid_bmp & 1 << i)) {
				continue;
			}
			printf("Link%d:\n", i);
			printf("\tRSSI: [ ");
			rssi_window_sz = dtoh32(pstats->rssi_perlink[i].rssi_window_sz);
			for (j = 0; j < rssi_window_sz; j++) {
				printf("%3d ", pstats->rssi_perlink[i].rssi_window[j]);
				if (pstats->rssi_perlink[i].rssi_window[j] !=
						WLC_RSSI_INVALID) {
					avg_rssi += pstats->rssi_perlink[i].rssi_window[j];
					cnt++;
				}
			}
			if (cnt > 1) {
				printf("] AVG [%d]\n", (int8)(avg_rssi/cnt));
			} else {
				printf("] AVG [%d]\n", (int8) avg_rssi);
			}
			for (k = WL_ANT_IDX_1; k < WL_RSSI_ANT_MAX; k++) {
				avg_ant_rssi = 0, per_ant_cnt = 0;
				row = (int8 *)pstats->rssi_perlink[i].rssi_chain_window +
					k * rssi_window_sz;
				printf("\tANT%d: [ ", k);
				for (idx = 0; idx < rssi_window_sz; idx++) {
					printf("%3d ", *(row + idx));
					if (*(row + idx) != WLC_RSSI_INVALID) {
						avg_ant_rssi += *(row + idx);
						per_ant_cnt++;
					}
				}
				if (per_ant_cnt > 1) {
					printf("] AVG [%d]\n", (int8)(avg_ant_rssi/per_ant_cnt));
				} else {
					printf("] AVG [%d]\n", (int8)(avg_ant_rssi));
				}
			}
		}
	} else if (!strcmp(*argv, "clear")) {
		ret = wlu_var_setbuf(wl, cmd->name, mybuf, WLC_IOCTL_SMLEN);
		if (ret != BCME_OK) {
			printf(" ERROR: in clearing stats, only SUPPORTED at Main %d\n", ret);
			ret = BCME_ERROR;
			goto end;
		}
	}
end:
	if (mybuf) {
		free(mybuf);
	}
	return ret;
}

static int
_wl_mlo_add_del_link(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv, bool add)
{
	int ret = BCME_OK;
	uint8 mybuf[WLC_IOCTL_SMLEN];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	wlc_add_del_link_t add_del_link;

	memset((void *)&add_del_link, 0, sizeof(wlc_add_del_link_t));

	add_del_link.add_del = add;

	if (*argv != NULL) {
		add_del_link.timeout = atoi(*(argv));
	} else {
		if (add_del_link.add_del == WL_MLO_DEL_LINK) {
			return BCME_ERROR;
		}
	}
	ret = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id,
			sizeof(wlc_add_del_link_t), (uint8 *)&add_del_link,
			BCM_XTLV_OPTION_ALIGN32);
	ret = wlu_var_setbuf(wl, cmd->name, mybuf, sizeof(mybuf) - rem_len);
	return ret;
}

static int
wl_mlo_add_del_link(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	bool add = FALSE;

	if (*argv != NULL) {
		add = atoi(*(argv));
	} else {
		return BCME_ERROR;
	}

	++argv;
	return _wl_mlo_add_del_link(wl, cmd, sub, argv, add);
}

static int
wl_mlo_add_link(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	return _wl_mlo_add_del_link(wl, cmd, sub, argv, TRUE);
}

static int
wl_mlo_del_link(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	return _wl_mlo_add_del_link(wl, cmd, sub, argv, FALSE);
}

/* multi-link add/del command */
static int
wl_mlo_add_del_nlinks(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int ret = BCME_OK;
	uint8 mybuf[WLC_IOCTL_SMLEN];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	wlc_add_del_nlinks_t add_del_nlinks[MAX_MLO_LINKS];
	uint8 num_links = 0;

	while (*argv) {
		if (!strcmp(*argv, "-l")) {
			if (num_links >= MAX_MLO_LINKS) {
				fprintf(stderr, "ERROR: too many links, max is %d\n",
						MAX_MLO_LINKS);
				ret = BCME_USAGE_ERROR;
				goto fail;
			}
			argv++;
			if (*argv) {
				add_del_nlinks[num_links].linkid = atoi(*(argv));
			}
			argv++;
			if (*argv) {
				add_del_nlinks[num_links].add_del = atoi(*(argv));
			}
			argv++;
			if (*argv) {
				add_del_nlinks[num_links].timeout = atoi(*(argv));
			}
			argv++;
			num_links++;
		}
	}

	ret = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id,
			num_links * sizeof(wlc_add_del_nlinks_t), (uint8 *)&add_del_nlinks,
			BCM_XTLV_OPTION_ALIGN32);
	ret = wlu_var_setbuf(wl, cmd->name, mybuf, sizeof(mybuf) - rem_len);
fail:
	return ret;
}

static int
wl_mlo_medium_sync_data(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int ret = BCME_OK;
	uint8 mybuf[WLC_IOCTL_SMLEN];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	wlc_mlo_ioctl_medium_sync_t medium_sync;

	bzero(&medium_sync, sizeof(medium_sync));

	if (*argv != NULL) {
		medium_sync.duration_field = atoi(*(argv));
	} else {
		return BCME_ERROR;
	}

	++argv;

	if (*argv != NULL) {
		medium_sync.ed_threshold = atoi(*(argv));
	} else {
		return BCME_ERROR;
	}

	++argv;

	if (*argv != NULL) {
		medium_sync.max_txops = atoi(*(argv));
	} else {
		return BCME_ERROR;
	}

	ret = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id,
			sizeof(wlc_mlo_ioctl_medium_sync_t), (uint8 *)&medium_sync,
			BCM_XTLV_OPTION_ALIGN32);
	ret = wlu_var_setbuf(wl, cmd->name, mybuf, sizeof(mybuf) - rem_len);
	return ret;
}

static int
wl_mlo_btm_req(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int ret = BCME_OK;
	uint8 mybuf[WLC_IOCTL_SMLEN];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	mlo_bsstrans_req_t mlo_btm_req;
	char *linkid_split = NULL, *str = NULL;
	int tmp, i = 0, j = 0;
	BCM_REFERENCE(sub);
	bzero(&mlo_btm_req, sizeof(mlo_btm_req));

	if (!*argv) {
		printf("ERROR: required args not mentioned\n");
		return BCME_USAGE_ERROR;
	} else {
		if (*argv != NULL && !strncmp(*argv++, "-m", strlen("-m"))) {
			if (!wl_ether_atoe(*argv, &mlo_btm_req.mlo_mldaddr)) {
				printf(" Invalid BSSID. Please provide appropriate BSSID\n");
				return BCME_USAGE_ERROR;
			}
			printf("mlo mld addr '%s'\n", *argv);
		}
		argv++;
		if (*argv != NULL && !strncmp(*argv++, "-c", strlen("-c"))) {
			if (!wl_ether_atoe(*argv, &mlo_btm_req.sta_mlo_mac)) {
				printf(" Invalid BSSID. Please provide appropriate BSSID\n");
				return BCME_USAGE_ERROR;
			}
			printf("mlo sta mac addr '%s'\n", *argv);
		}
		argv++;

		if (*argv != NULL && !strncmp(*argv++, "-l", strlen("-l"))) {
			linkid_split = strtok(*argv, ",");
			for (j = 0; j < (MAX_MLO_LINKS - 1); j++)
			{
				mlo_btm_req.link_id[j] = 0xff;
			}
			while (linkid_split != NULL) {
				if (i >= (MAX_MLO_LINKS - 1)) {
					printf("Link ids are allowed only upto %d\n", i);
					return BCME_USAGE_ERROR;
				}
				mlo_btm_req.link_id[i] = strtoul(linkid_split, &str, 10);
				if (*str != '\0') {
					printf("Link id input is not numeric:%s\n", linkid_split);
					return BCME_USAGE_ERROR;
				}
				if (mlo_btm_req.link_id[i] >= (MAX_MLO_LINKS - 1)) {
					printf("Link Id:%d is not within range\n",
							mlo_btm_req.link_id[i]);
					return BCME_USAGE_ERROR;
				}
				printf("Link Id is:%d\n", mlo_btm_req.link_id[i]);
				i++;
				linkid_split = strtok(NULL, ",");
			}
		}
		if (*++argv == NULL) {
			fprintf(stderr, "%s: error: Passed NULL arguments\n", __FUNCTION__);
			return BCME_BADARG;
		}
		if (*argv != NULL && !strncmp(*argv++, "-p", strlen("-p"))) {
			mlo_btm_req.bss_trans_preference = strtoul(*argv, NULL, 0);
		}
		if (*++argv == NULL) {
			fprintf(stderr, "%s: error: Passed NULL arguments\n", __FUNCTION__);
			return BCME_ERROR;
		}
		mlo_btm_req.reqmode = strtoul(*argv, NULL, 0);

		/* tbtt parsing */
		if (*++argv == NULL) {
			fprintf(stderr, "%s: error: tbtt/disassoc timer missing\n", __FUNCTION__);
			return BCME_ERROR;
		}
		tmp = strtoul(*argv, NULL, 0);
		if (tmp > 65535 || tmp < 0) {
			fprintf(stderr, "%s: error: tbtt/disassoc timer out of range(%d)\n",
					__FUNCTION__, tmp);
			return BCME_ERROR;
		}
		else {
			mlo_btm_req.tbtt = tmp;
		}
	}

	ret = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id, sizeof(mlo_bsstrans_req_t),
		(uint8 *)&mlo_btm_req, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		return ret;
	}
	ret = wlu_var_setbuf(wl, cmd->name, mybuf, sizeof(mybuf) - rem_len);
	if (ret != BCME_OK) {
		return ret;
	}
	return BCME_OK;
}

#define AP_MAX_MLO_SCB	32
static int
wl_mlo_link_recm_per_aid(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int ret = BCME_OK, i = 0;
	uint8 mybuf[WLC_IOCTL_SMLEN];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	wlc_mlo_linkrcm_peraid_t linkrcm_peraid[AP_MAX_MLO_SCB];
	uint8 linkid_bmap_range = 15;

	bzero(&linkrcm_peraid[0], (sizeof(wlc_mlo_linkrcm_peraid_t) * AP_MAX_MLO_SCB));
	while (*argv) {
		if (*argv != NULL) {
			linkrcm_peraid[i].mlo_aid = atoi(*(argv));
		} else {
			return BCME_ERROR;
		}
		++argv;
		if (*argv != NULL) {
			if (atoi(*(argv)) > 15) {
				printf("link id bitmap value:%d is not within the range:%d\n",
						atoi(*(argv)), linkid_bmap_range);
					return BCME_ERROR;
			}
			linkrcm_peraid[i].mlo_linkrcmbmp = atoi(*(argv));
		} else {
			return BCME_ERROR;
		}
		++argv;
		i++;
	}
	ret = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id,
			sizeof(linkrcm_peraid), (uint8 *)&linkrcm_peraid,
			BCM_XTLV_OPTION_ALIGN32);
	ret = wlu_var_setbuf(wl, cmd->name, mybuf, sizeof(mybuf) - rem_len);
	return ret;
}

static int
wl_mlo_adv_ttlm_tune(void *wl, const cmd_t *cmd, const sub_cmd_t *sub, char **argv)
{
	int ret = BCME_OK;
	uint8 mybuf[WLC_IOCTL_SMLEN];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	wlc_mlo_adv_ttlm_tune_t adv_ttlm_tune;

	bzero(&adv_ttlm_tune, sizeof(wlc_mlo_adv_ttlm_tune_t));
	/* get stats */
	if (*argv == NULL) {
		void *resp = NULL;
		bcm_xtlv_t getbuf;
		wlc_mlo_adv_ttlm_tune_t *ttlm_tune = NULL;

		bzero(&getbuf, sizeof(getbuf));
		getbuf.id = sub->id;
		getbuf.len = 0;

		ret = wlu_var_getbuf_sm(wl, cmd->name, &getbuf, sizeof(getbuf), (void **)&resp);
		if (ret != BCME_OK) {
			printf("ERROR: in getting adv boundaries, only SUPPORTED at Main %d\n",
				ret);
			return ret;
		}
		ttlm_tune = (wlc_mlo_adv_ttlm_tune_t *)resp;
		printf("MST in beacons lb: %d MST ub: %d\n", dtoh32(ttlm_tune->mst_lb),
			dtoh32(ttlm_tune->mst_ub));
		printf("Expected dur in beacons lb:%d ub: %d\n", dtoh32(ttlm_tune->exp_lb),
			dtoh32(ttlm_tune->exp_ub));
		return BCME_OK;
	}

	while (*argv) {
		if (!strncmp(*argv, "--mst",  sizeof("--mst"))) {
			argv++;
			if (*argv) {
				adv_ttlm_tune.mst_lb = atoi(*(argv));
			}
			argv++;

			if (*argv) {
				adv_ttlm_tune.mst_ub = atoi(*(argv));
			}
		} else if (!strncmp(*argv, "--exp",  sizeof("--exp"))) {
			argv++;

			if (*argv) {
				adv_ttlm_tune.exp_lb = atoi(*(argv));
			}
			argv++;

			if (*argv) {
				adv_ttlm_tune.exp_ub = atoi(*(argv));
			}

		} else {
			printf("ERROR: wrong command\n");
			return BCME_ERROR;
		}
		++argv;
	}
	ret = bcm_pack_xtlv_entry(&rem, &rem_len, sub->id,
			sizeof(wlc_mlo_adv_ttlm_tune_t), (uint8 *)&adv_ttlm_tune,
			BCM_XTLV_OPTION_ALIGN32);
	ret = wlu_var_setbuf(wl, cmd->name, mybuf, sizeof(mybuf) - rem_len);
	return ret;
}
