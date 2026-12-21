/*
 * QoS Management - LLAPI support for EASY Mesh common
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
 * $Id: qm_llapi_cmn.c $
 */

#include <fcntl.h>
#include <sys/stat.h>

#include <bcmparams.h>
#include <bcmiov.h>
#include "qm_utils.h"
#include "qm_main.h"
#include "qm_llapi_cmn.h"
#include "qm_cli.h"
#ifdef BCM_QOSMGMT_MULTIAP
#include "qm_mesh_utils.h"
#include "ieee1905.h"
#endif /* BCM_QOSMGMT_MULTIAP */

static int qosmgmt_update_llapi_entry(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	int cmd, qm_lsa_params_t *ll_params);
static int qosmgmt_get_connected_ap_ifname(qosmgmt_t *qosmgmt, struct ether_addr *ea,
	char *ap_ifname);

#ifdef BCM_QOSMGMT_MULTIAP
static int qosmgmt_get_connected_wds_ifname(qosmgmt_t *qosmgmt, struct ether_addr *ea,
	char *wds_ifname);

int
qosmgmt_apply_llapi_mesh_cmd(qosmgmt_t *qosmgmt, int cmd, char *data, int len)
{
	int ret = BCME_OK;
	qm_lsa_api_params_t *lsa_api_params = (qm_lsa_api_params_t *)data;
	ASSERT(len == sizeof(*lsa_api_params));

	if (lsa_api_params->version != QOSMGMT_LSA_API_VER) {
		return BCME_VERSION;
	}

	ret = qosmgmt_apply_llparams(qosmgmt, cmd, lsa_api_params);
	return ret;
}
#endif /* BCM_QOSMGMT_MULTIAP */

int
qosmgmt_apply_llparams(qosmgmt_t *qosmgmt, int cmd, qm_lsa_api_params_t *lsa_api_params)
{
	qm_lsa_params_t ll_params;
	char ifname[IFNAMSIZ];
	int ret = BCME_OK;
	int err_at = 0;
	int idx;
	qm_sta_entry_t *sta_e = NULL;

	/* convert to ll_params */
	qosmgmt_copy_to_llparams(lsa_api_params, &ll_params);

	/* sta link address -> link interface name
	 * sta mld address -> map interface name
	 */
	ret = qosmgmt_get_connected_ap_ifname(qosmgmt, &ll_params.ea, ifname);
	if (ret == BCME_OK) {
		QOSMGMT_INFO("Local client associated to IF: %s\n", ifname);
	} else if (ret == BCME_NOTFOUND) {
#ifdef BCM_QOSMGMT_MULTIAP
		if (I5_IS_MULTIAP_AGENT(qosmgmt->multiap_mode)) {
			/* Check if client has a RSB in wdsX IF. That means, if this device is in
			 * the path to client
			 */
			ret = qosmgmt_get_connected_wds_ifname(qosmgmt, &ll_params.ea, ifname);
			if (ret == BCME_OK) {
				QOSMGMT_INFO("Remote client associated to IF: %s\n", ifname);
			} else {
				/* Station is not present in the driver. Change IF name to remote.
				 * qosmgmt_assoc_update() or client path change event will update
				 * ifname as needed.
				 */
				strlcpy(ifname, REMOTE_IFNAME, sizeof(ifname));
			}
		} else
#endif /* BCM_QOSMGMT_MULTIAP */
		{
			/* sta disassociated do the cleanup */
			sta_e = qosmgmt_get_sta_entry(ll_params.ea.octet, NULL, FALSE);
			if (sta_e == NULL) {
				ret = BCME_NOTFOUND;
				err_at = 11;
				goto exit;
			}

			ret = qosmgmt_update_llapi_entry(qosmgmt, sta_e,
				WL_LSA_CMD_LSA_DEL, &ll_params);
			err_at = 12;
			goto exit;
		}
	} else {
		err_at = 13;
		goto exit;
	}

	sta_e = qosmgmt_get_sta_entry(ll_params.ea.octet, ifname, TRUE);
	if (sta_e == NULL) {
		ret = BCME_ERROR;
		err_at = 2;
		goto exit;
	}

	if ((ll_params.force == FALSE) || (sta_e->num_links == 0)) {
		/* apply llapi on interface */
		ret = qosmgmt_apply_llapi(qosmgmt, ifname, &ll_params.ea, cmd, &ll_params);
		if  (ret != BCME_OK) {
			err_at = 3;
			goto exit;
		}
	} else {
		/* apply llapi on all mlo interface */
		for (idx = 0; idx < sta_e->num_links; idx++) {
			ret = qosmgmt_apply_llapi(qosmgmt, sta_e->link_ifname[idx],
					&sta_e->link_addr[idx], cmd, &ll_params);
			if  (ret != BCME_OK) {
				err_at = 4;
				goto exit;
			}
		}
	}

	/* update llapi in sta_e */
	ret = qosmgmt_update_llapi_entry(qosmgmt, sta_e, cmd, &ll_params);
	if (ret != BCME_OK) {
		err_at = 21;
		goto exit;
	}

#ifdef BCM_QOSMGMT_MULTIAP
	ret = qosmgmt_mesh_apply_llparams(qosmgmt, cmd, lsa_api_params);
	if (ret != BCME_OK) {
		err_at = 5;
		goto exit;
	}
#endif /* BCM_QOSMGMT_MULTIAP */

exit:
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("failed with %d at %d for client: "MACF"\n", ret, err_at,
			ETHER_TO_MACF(ll_params.ea));
	}
	return ret;
}

int
qosmgmt_apply_cmd(qosmgmt_t *qosmgmt, struct sockaddr_in *clientaddr,
	socklen_t clientlen, void *pkt, int pktlen)
{
	qm_sta_entry_t *sta_e = NULL;
	char resp_success[] = "Success";
	char resp_fail[] = "Fail";
	int resp_len;
	char *resp;
	bcm_xtlv_t *xtlv;
	qm_lsa_api_params_t *lsa_api_params;
	int ret = BCME_OK;
	int cmd;

	if (pktlen < sizeof(*xtlv) + sizeof(*lsa_api_params)) {
		ret = BCME_BADLEN;
		goto exit;
	}

	if (pktlen != sizeof(*xtlv) + sizeof(*lsa_api_params)) {
		QOSMGMT_ERROR("Invalid bytes received %d:%zu:%zu\n",
				pktlen, sizeof(*xtlv), sizeof(*lsa_api_params));
	}

	xtlv = (bcm_xtlv_t *)pkt;
	cmd = xtlv->id;

	lsa_api_params = (qm_lsa_api_params_t *)(xtlv + 1);
	if (lsa_api_params->version != QOSMGMT_LSA_API_VER) {
		ret = BCME_VERSION;
		goto exit;
	}

	ret = qosmgmt_apply_llparams(qosmgmt, cmd, lsa_api_params);

	sta_e = qosmgmt_get_sta_entry(lsa_api_params->ea.octet, NULL, FALSE);
	if (sta_e != NULL) {
		/* Free station entry if sta_cap is zero */
		qosmgmt_free_sta_entry(sta_e->ea.octet);
	}

	if (ret == BCME_OK) {
		resp = resp_success;
		resp_len = sizeof(resp_success);
	} else {
		resp = resp_fail;
		resp_len = sizeof(resp_fail);
	}

	ret = sendto(qosmgmt->cli_fd, resp, resp_len, 0,
			(struct sockaddr *)clientaddr, clientlen);
	if (ret == resp_len) {
		ret = BCME_OK;
	} else {
		perror("error sending response");
		ret = BCME_ERROR;
	}

exit:
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("llapi cmd apply ret:%d\n", ret);
	}
	return ret;
}

/* covert to ll_params from api_params
 * usage - DPI to LLAPI
 */
void
qosmgmt_copy_to_llparams(qm_lsa_api_params_t *lsa_api_params, qm_lsa_params_t *ll_params)
{
	bzero(ll_params, sizeof(*ll_params));

	eacopy(lsa_api_params->ea.octet, ll_params->ea.octet);
	ll_params->dir = lsa_api_params->dir;
	ll_params->tid = lsa_api_params->tid;
	ll_params->min_servintrvl = lsa_api_params->min_servintrvl;
	ll_params->max_servintrvl = lsa_api_params->max_servintrvl;
	ll_params->mean_datarate = lsa_api_params->mean_datarate;
	ll_params->src_id = lsa_api_params->src_id;
	ll_params->force = lsa_api_params->force;
}

/* covert to api_params from ll_params
 * usage - sync LLAPI to newly added agent
 */
void
qosmgmt_copy_from_llparams(qm_lsa_params_t *ll_params, qm_lsa_api_params_t *lsa_api_params)
{
	bzero(lsa_api_params, sizeof(*lsa_api_params));

	lsa_api_params->version = QOSMGMT_LSA_API_VER;
	lsa_api_params->length = sizeof(lsa_api_params);

	eacopy(ll_params->ea.octet, lsa_api_params->ea.octet);
	lsa_api_params->dir = ll_params->dir;
	lsa_api_params->tid = ll_params->tid;
	lsa_api_params->force = ll_params->force;
	lsa_api_params->min_servintrvl = ll_params->min_servintrvl;
	lsa_api_params->max_servintrvl = ll_params->max_servintrvl;
	lsa_api_params->mean_datarate = ll_params->mean_datarate;
	lsa_api_params->src_id = ll_params->src_id;
}

int
qosmgmt_llapi_assoc_update(qosmgmt_t *qosmgmt, char *ifname, const uint8 *da)
{
	qm_sta_entry_t *sta_e;
	qm_llapi_entry_t *llapi_e;
	qm_lsa_params_t *ll_params = NULL;
	int ret = BCME_OK;
	qm_lsa_api_params_t lsa_api_params;

	sta_e = qosmgmt_get_sta_entry(da, NULL, FALSE);
	if (sta_e == NULL) {
		return BCME_OK;
	}

	/* if this device was in-path previously LLAPI iovar was applied. Now it is directly
	 * associated with. Don't need to re-apply.
	 */
	if (!strncmp(sta_e->ifname, "wds", WDS_IF_PREFIX_LEN)) {
		strlcpy(sta_e->ifname, ifname, IFNAMSIZ);
		return BCME_OK;
	}

	llapi_e = sta_e->llapi_list;
	while (llapi_e) {
		ll_params = &llapi_e->ll_params;

		QOSMGMT_INFO("ASSOC MAC:" MACF ", dir:%s, tid:%d, min:%d, max:%d, "
				"mean:%d, srcid:%d\n",
				ETHER_TO_MACF(ll_params->ea),
				(ll_params->dir == LSA_DL) ? "dl" : "ul",
				ll_params->tid,
				ll_params->min_servintrvl, ll_params->max_servintrvl,
				ll_params->mean_datarate,
				ll_params->src_id);

		bzero(&lsa_api_params, sizeof(lsa_api_params));

		eacopy(da, lsa_api_params.ea.octet);
		lsa_api_params.dir = ll_params->dir;
		lsa_api_params.tid = ll_params->tid;
		lsa_api_params.min_servintrvl = ll_params->min_servintrvl;
		lsa_api_params.max_servintrvl = ll_params->max_servintrvl;
		lsa_api_params.mean_datarate = ll_params->mean_datarate;
		lsa_api_params.src_id = ll_params->src_id;
		lsa_api_params.force = FALSE;

		ret = qosmgmt_apply_llparams(qosmgmt, WL_LSA_CMD_LSA_ADD, &lsa_api_params);
		if (ret != BCME_OK) {
			QOSMGMT_ERROR("returned with error code: %d\n", ret);
			break;
		}

		llapi_e = llapi_e->next;
	}

	return ret;
}

int
qosmgmt_apply_llapi(qosmgmt_t *qosmgmt, char *ifname, struct ether_addr *ea,
	int cmd, qm_lsa_params_t *ll_params)
{
	int ret = BCME_OK;

	/* skip applying llapi on remote interface */
	if (!strncmp(ifname, REMOTE_IFNAME, strlen(REMOTE_IFNAME))) {
		return BCME_OK;
	}

	QOSMGMT_PRINT("Applying llapi on ifname:%s STA:"MACF"\n",
			ifname, ETHER_TO_MACF(*ea));

	/* sta is present in assoc list. apply llapi */
	ret = qm_ll_iovar_cmd(ifname, ea->octet, cmd,
			ll_params->min_servintrvl, ll_params->max_servintrvl,
			ll_params->mean_datarate, ll_params->dir,
			ll_params->tid, ll_params->src_id);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("returned with error code: %d\n", ret);
	}

	return ret;
}

#ifdef BCM_QOSMGMT_MULTIAP
/* get wds interface name which is in the path to client */
static int
qosmgmt_get_connected_wds_ifname(qosmgmt_t *qosmgmt, struct ether_addr *ea, char *wds_ifname)
{
	char buffer[IFNAMSIZ * WL_MAXRADIOS * WL_MAXBSSCFG];
	char ifname[IFNAMSIZ], *next;
	char ioctl_buf[WLC_IOCTL_MAXLEN];
	int ret = BCME_OK;
	wl_wds_rs_list_t *rs_list;
	wl_wds_rs_info_t *rs_info;
	int i;

	qosmgmt_get_wds_iflist(qosmgmt, buffer, sizeof(buffer));
	foreach(ifname, buffer, next) {
		bzero(ioctl_buf, sizeof(ioctl_buf));
		strncpy(ioctl_buf, "wds_sta_list", sizeof(ioctl_buf));
		ioctl_buf[sizeof(ioctl_buf) - 1] = '\0';

		ret = wl_ioctl(ifname, WLC_GET_VAR, ioctl_buf, WLC_IOCTL_SMLEN);
		if (ret == BCME_OK) {
			rs_list = (wl_wds_rs_list_t *) ioctl_buf;
			QOSMGMT_INFO("ifname: %s, sta count: %d\n", ifname, rs_list->count);
			for (i = 0; i < rs_list->count; i++) {
				rs_info = &rs_list->rs_info[i];
				QOSMGMT_INFO("Sta_e->ea" MACF ", ea" MACF "\n",
					ETHER_TO_MACF(rs_info->sta_ea), ETHER_TO_MACF(*ea));
				if (!eacmp(rs_info->sta_ea.octet, ea)) {
					memcpy(wds_ifname, ifname, IFNAMSIZ);
					return BCME_OK;
				}
			}
		}
	}
	return BCME_NOTFOUND;
}
#endif /* BCM_QOSMGMT_MULTIAP */

/* get interface name where sta is connected */
static int
qosmgmt_get_connected_ap_ifname(qosmgmt_t *qosmgmt, struct ether_addr *ea, char *ap_ifname)
{
	char buffer[IFNAMSIZ * WL_MAXRADIOS * WL_MAXBSSCFG];
	char ifname[IFNAMSIZ], *next;
	char ioctl_buf[WLC_IOCTL_MAXLEN];
	int ret = BCME_OK;
	uint multiap_flag;
	int buflen;
	char *param;
	sta_info_t *sta;

	bzero(buffer, sizeof(buffer));
	bzero(ioctl_buf, sizeof(ioctl_buf));

	qosmgmt_get_iflist(buffer, sizeof(buffer));

	foreach(ifname, buffer, next) {
		strlcpy(ioctl_buf, "map", sizeof(ioctl_buf));
		ret = wl_ioctl(ifname, WLC_GET_VAR, ioctl_buf, sizeof(ioctl_buf));
		if (ret < 0) {
			continue;
		}
		multiap_flag = dtoh32(*ioctl_buf);

#ifdef BCM_QOSMGMT_MULTIAP
		if (I5_IS_MULTIAP_AGENT(qosmgmt->multiap_mode)) {
			/* 0x1:  Fronthaul-BSS
			 * 0x2:  Backhaul-BSS
			 * 0x4:  Backhaul-STA
			 */
			if (multiap_flag & IEEE1905_MAP_FLAG_STA) {
				/* If Backhual STA continue. You may need to add code here for
				 * UL flowring expansion in future.
				 */
				continue;
			}
			if (!(multiap_flag & IEEE1905_MAP_FLAG_FRONTHAUL)) {
				/* skip if BSS is not front haul */
				continue;
			}
			/* It is front haul AP interface */

		} else
#endif /* BCM_QOSMGMT_MULTIAP */
		{
			/* 0x0: standalone ap */
			ASSERT(multiap_flag == 0);
		}

		bzero(ioctl_buf, sizeof(ioctl_buf));

		strlcpy(ioctl_buf, "sta_info", sizeof(ioctl_buf));
		buflen = strlen(ioctl_buf) + 1;

		if (buflen + sizeof(struct ether_addr) > sizeof(ioctl_buf)) {
			QOSMGMT_ERROR("ioctl_buf is too small for sta_info + ether_addr\n");
			continue;
		}
		param = (char *)(ioctl_buf + buflen);
		eacopy(ea, param);

		/* read sta_info */
		ret = wl_ioctl(ifname, WLC_GET_VAR, ioctl_buf, sizeof(ioctl_buf));
		if (ret < 0) {
			QOSMGMT_INFO("ifname:%s STA:"MACF" not associated\n",
				ifname, ETHER_TO_MACF(*ea));
			continue;
		}

		sta = (sta_info_t *)ioctl_buf;
		sta->flags = ltoh32(sta->flags);

		if (sta->flags & WL_STA_MLO_CAP) {
			qosmgmt_iface_info_t *iface_info;

			iface_info = qosmgmt_get_iface_info(qosmgmt, ifname);
			if (iface_info == NULL) {
				QOSMGMT_ERROR("ifname:%s STA:"MACF" invalid interface info\n",
					ifname, ETHER_TO_MACF(*ea));
				continue;
			}
			/* During boot it happens that the main MLO ifname read by
			 * qosmgmt_update_iface_cap is empty -> update it here if that is the case.
			 * We should update interface list at this point.
			 */
			if (!iface_info->ifname[0]) {
				char map_ifname[IFNAMSIZ] = {0};

				QOSMGMT_ERROR("MLO IF name empty. Try to get it again\n");
				qosmgmt_update_iflist(qosmgmt);

				ret = qosmgmt_get_mlo_map_ifname(qosmgmt, ifname, map_ifname);
				if (ret == BCME_OK) {
					/* Found MLO MAP interface name */
					strlcpy(iface_info->ifname, map_ifname,
						sizeof(iface_info->ifname));
					QOSMGMT_INFO("MLO iface name set to %s\n", map_ifname);
				} else {
					QOSMGMT_ERROR("Failed to get MLO map_ifname for IF: %s "
						"error code: %d\n", ifname, ret);
					return BCME_ERROR;
				}
			}

			if (strncmp(iface_info->ifname, ifname, IFNAMSIZ)) {
				/* skip APP interfaces */
				QOSMGMT_INFO("ifname:%s STA:"MACF" map_ifname:%s skipping\n",
					ifname, ETHER_TO_MACF(*ea), iface_info->ifname);
				continue;
			}
		}

		memcpy(ap_ifname, ifname, IFNAMSIZ);
		ret = BCME_OK;
		goto done;
	}
	ret = BCME_NOTFOUND;

done:
	return ret;
}

static qm_llapi_entry_t *
qosmgmt_get_entry(qm_sta_entry_t *sta_e, ll_api_dir_t dir, uint8 tid, bool detach)
{
	qm_llapi_entry_t *llapi_e = NULL;
	qm_llapi_entry_t *prev_llapi_e = NULL;

	llapi_e = sta_e->llapi_list;
	prev_llapi_e = sta_e->llapi_list;
	while (llapi_e) {
		if ((llapi_e->ll_params.dir == dir) &&
			(llapi_e->ll_params.tid == tid)) {
			if (detach == TRUE) {
				/* remove entry from list */
				if (llapi_e == sta_e->llapi_list) {
					sta_e->llapi_list = llapi_e->next;
				} else {
					prev_llapi_e->next = llapi_e->next;
				}
				llapi_e->next = NULL;
			}
			break;
		}

		prev_llapi_e = llapi_e;
		llapi_e = llapi_e->next;
	}

	return llapi_e;
}

qm_llapi_entry_t *
qosmgmt_get_llapi_entry(qm_sta_entry_t *sta_e, ll_api_dir_t dir, uint8 tid)
{
	return qosmgmt_get_entry(sta_e, dir, tid, FALSE);
}

static int
qosmgmt_update_llapi_entry(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	int cmd, qm_lsa_params_t *ll_params)
{
	qm_llapi_entry_t *llapi_e;
	int ret = BCME_OK;

	if (cmd == WL_LSA_CMD_LSA_ADD) {
		sta_e->sta_cap |= WL_QOSMGMT_LLAPI;

		llapi_e = qosmgmt_get_entry(sta_e, ll_params->dir,
			ll_params->tid, FALSE);
		if (llapi_e == NULL) {
			/* Add this MESH entry to station data base */
			llapi_e = MALLOCZ(sizeof(qm_llapi_entry_t));
			if (llapi_e == NULL) {
				QOSMGMT_ERROR("Out of memory.\n");
				ret = BCME_NOMEM;
				goto exit;
			}

			/* add mesn entry to list */
			llapi_e->next = sta_e->llapi_list;
			sta_e->llapi_list = llapi_e;
		}

		/* update ll params */
		memcpy(&llapi_e->ll_params, ll_params, sizeof(*ll_params));
	} else if (cmd == WL_LSA_CMD_LSA_DEL) {
		llapi_e = qosmgmt_get_entry(sta_e, ll_params->dir,
			ll_params->tid, TRUE);
		if (llapi_e == NULL) {
			QOSMGMT_INFO("Cannot get entry. STA:"MACF" dir:%d, tid:%d\n",
				ETHER_TO_MACF(sta_e->ea), ll_params->dir, ll_params->tid);
			goto exit;
		}

		/* free mesh entry */
		MFREE(llapi_e);

		/* clear sta capability on last llapi delete */
		if (sta_e->llapi_list == NULL) {
			sta_e->sta_cap &= ~WL_QOSMGMT_LLAPI;
		}
	} else {
		QOSMGMT_ERROR("Invalid command :%d\n", cmd);
		ASSERT(0);
	}

exit:
	return ret;
}

static void
qosmgmt_dump_list(qm_sta_entry_t *sta_e, struct bcmstrbuf *strbuf)
{
	qm_llapi_entry_t *llapi_e = NULL;
	char macstr[ETHER_ADDR_STR_LEN];
	int count = 1;
	qm_lsa_params_t *ll_params = NULL;

	ether_etoa((uint8 *)&sta_e->ea, macstr);

	llapi_e = sta_e->llapi_list;
	while (llapi_e) {
		ll_params = &llapi_e->ll_params;

		qm_bprintf(strbuf, "%d. MAC:" MACF ", ifname:%s, dir:%s, tid:%d, min:%d, max:%d, "
			"mean:%d, srcid:%d\n", count, ETHER_TO_MACF(ll_params->ea), sta_e->ifname,
			(ll_params->dir == LSA_DL) ? "dl" : "ul", ll_params->tid,
			ll_params->min_servintrvl, ll_params->max_servintrvl,
			ll_params->mean_datarate, ll_params->src_id);

		count++;
		llapi_e = llapi_e->next;
	}
}

void
qosmgmt_dump_entries(struct bcmstrbuf *strbuf)
{
	qm_sta_entry_ll_t *sta_ll;
	int i;

	for (i = 0; i < QM_HASH_TABLE_SIZE; i++) {
		sta_ll = qm_sta_list.hash_table[i];
		while (sta_ll != NULL) {
			/* skip if (link != mld) */
			if (eacmp(sta_ll->ea.octet, sta_ll->sta_e->ea.octet)) {
				sta_ll = sta_ll->next;
				continue;
			}

			qosmgmt_dump_list(sta_ll->sta_e, strbuf);
			sta_ll = sta_ll->next;
		}
	}
}

#ifdef BCM_QOSMGMT_MULTIAP
int
qosmgmt_mesh_apply_llparams(qosmgmt_t *qosmgmt, int cmd,
	qm_lsa_api_params_t *lsa_api_params)
{
	struct ether_addr almac;
	qm_maclist_t *maclist;
	int max_count = QOSMGMT_BUFSIZE_4K / sizeof(struct qm_ifinfo);
	int maclist_size = max_count * sizeof(struct qm_ifinfo);
	int ret = BCME_OK;
	int err_at = 0;
	int idx;
	char *data = (char *)lsa_api_params;

	/* HLD mesh propagation is exclusive for HOST_DPI/LL_API_HOST
	 * from RootAP to Repeaters
	 * In other words -
	 * block SCS (!HOST_DPI) mesh propogation through HLD
	 */
	if (!I5_IS_MULTIAP_CONTROLLER(qosmgmt->multiap_mode) ||
		(lsa_api_params->src_id != LL_API_HOST)) {
		/* return */
		return BCME_OK;
	}

	if (!(maclist = MALLOCZ(maclist_size))) {
		ret = BCME_NOMEM;
		err_at = 1;
		goto exit;
	}

	/* inform llparams to all agents in the system */
	bzero(&almac, sizeof(almac));
	ret = qosmgmt_mesh_get_almac(&almac);
	if (ret != BCME_OK) {
		err_at = 2;
		goto exit;
	}

	maclist->count = max_count;
	ret = qosmgmt_mesh_get_agent_list(maclist);
	if (ret != BCME_OK) {
		err_at = 3;
		goto exit;
	}

	QOSMGMT_PRPKT("Sending LLPARAMS",
			(uchar *)lsa_api_params, sizeof(*lsa_api_params));

	for (idx = 0; idx < maclist->count; idx++) {
		if (!eacmp(&maclist->ifinfo[idx].ea, &almac)) {
			QOSMGMT_INFO("Skipping Almac : " MACF "\n", ETHERP_TO_MACF(&almac));
			continue;
		}

		QOSMGMT_INFO("Sending HLData to : " MACF "\n",
				ETHER_TO_MACF(maclist->ifinfo[idx].ea));
		qosmgmt_mesh_send_hldata(qosmgmt, cmd, &maclist->ifinfo[idx].ea,
				data, sizeof(*lsa_api_params));
	}

exit:
	if (maclist) {
		MFREE(maclist);
	}
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("failed with %d at %d\n", ret, err_at);
	}
	return ret;
}
#endif /* BCM_QOSMGMT_MULTIAP */
