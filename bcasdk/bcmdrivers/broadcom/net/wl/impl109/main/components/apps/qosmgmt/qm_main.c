/*
 * QoS Management Daemon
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
 * $Id: $
 */

#include <signal.h>
#include <getopt.h>
#include <ethernet.h>
#include <bcmeth.h>
#include <bcmevent.h>
#include <802.11.h>
#include <bcmiov.h>
#include <bcmparams.h>
#include <string.h>
#include "common_utils.h"

#include "qm_utils.h"
#include "qm_main.h"
#include "qm_qosmap.h"
#include "qm_mscs.h"
#include "qm_scs.h"
#include "qm_asr.h"
#include "qm_reload.h"
#ifdef BCM_QOSMGMT_R2
#include <dscp_policy.h>
#include "qm_dscp.h"
#endif /* BCM_QOSMGMT_R2 */
#include "qm_llapi_cmn.h"
#include "qm_cli.h"
#ifdef BCM_QOSMGMT_MULTIAP
#include "qm_mesh.h"
#include "qm_mesh_utils.h"
#include "ieee1905.h"
#endif /* BCM_QOSMGMT_MULTIAP */
#include <qm_mlo_sh_utils.h>
#include <qm_mlo_sh_algo.h>

#ifdef ENABLE_BACKTRACE
#ifdef __GLIBC__
#include <execinfo.h>
#endif /* __GLIBC__ */
#endif /* ENABLE_BACKTRACE */

#define QOSMGMT_VERSION_STR		"1.1.0"

#define QOSMGMT_SEC_MICROSEC(x) ((unsigned long long)(x) * 1000 * 1000)

#define MAX_BTRACE 20

qosmgmt_t		g_qosmgmt;
qm_sta_info_list_t	qm_sta_list;

/* is KERNEL_MODULE_XY loadable module ? */
bool netfilter_mod_available = FALSE;
/* is br_netfilter.ko/nf_conntrack_bridge.ko loaded ? */
bool netfilter_pre_loaded = FALSE; /* is netfilter initialized and active */
bool netfilter_active = FALSE; /* is net filter initialized and active */
char kernel_module[KERNEL_MODULE_LEN];

int scs_per_client_max = 5; /* Could be a nvram variable */
int scs_global_max = 512; /* Could be a nvram variable */
int in_signal_hdlr = 0;
uint wfa_mode = 0; /* WFA mode */

int qosmgmt_debug_level = QOSMGMT_DEFAULT_LEVEL;

static int qosmgmt_create_mlo_sta_entry(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	qm_mlo_info_t *qm_mlo);

static void qosmgmt_del_mlo_sta_entry(qosmgmt_t *qosmgmt, qm_mlo_info_t *qm_mlo);

static void qosmgmt_signal_dump();

#ifndef SUPPORT_NF_TABLES
static bool qosmgmt_cmd_valid(char *cmd, char *grep);
#endif /* SUPPORT_NF_TABLES */

static int
qosmgmt_mlo_get_iflist(wl_mlo_info_v1_t *mlo_info, char *buffer, int buflen)
{
	int i, l = 0;

	bzero(buffer, buflen);

	mlo_info->len = ltoh16(mlo_info->len);

	if (mlo_info->ver > WL_MLO_INFO_VER) {
		QOSMGMT_ERROR("version mismatch (%d:%d)\n",
			WL_MLO_INFO_VER, mlo_info->ver);
		return BCME_VERSION;
	}

	if (mlo_info->len > WLC_IOCTL_MAXLEN || (mlo_info->len <
		(sizeof(*mlo_info) + mlo_info->no_of_mlo_scb * sizeof(*(mlo_info->msi))))) {
		QOSMGMT_ERROR("length mismatch\n");
		return BCME_BADLEN;
	}

	if ((mlo_info->enab) &&
		(mlo_info->num_links <= ARRAYSIZE(mlo_info->mli))) {

		for (i = 0; i < mlo_info->num_links; i++) {
			if (mlo_info->mli[i].bsscfg_unit == 0) {
				l += snprintf(buffer + l, buflen - l, " wl%d",
					mlo_info->mli[i].wlc_unit);
			} else {
				l += snprintf(buffer + l, buflen - l, " wl%d.%d",
					mlo_info->mli[i].wlc_unit, mlo_info->mli[i].bsscfg_unit);
			}
		}
	}

	return BCME_OK;
}

/* get sta mld address */
static int
qosmgmt_mlo_get_mldaddr(wl_mlo_info_v1_t *mlo_info, const uint8 *da, uint8 *ea)
{
	int ret = BCME_NOTFOUND;
	int iter;

	if (mlo_info->ver > WL_MLO_INFO_VER) {
		QOSMGMT_ERROR("version mismatch (%d:%d)\n",
			WL_MLO_INFO_VER, mlo_info->ver);
		return BCME_VERSION;
	}

	if (mlo_info->len > WLC_IOCTL_MAXLEN || (mlo_info->len <
		(sizeof(*mlo_info) + mlo_info->no_of_mlo_scb * sizeof(*(mlo_info->msi))))) {
		QOSMGMT_ERROR("length mismatch\n");
		return BCME_BADLEN;
	}

	if (mlo_info->no_of_mlo_scb &&
		(mlo_info->no_of_mlo_scb < WL_MAX_MLO_SCB)) {

		/* copy MLD address on matching Link/MLD address
		 * - MLO SCB: 02:90:4C:40:6C:97/MLD-00:90:4C:40:6C:95
		 * - MLO SCB: 02:90:4C:40:09:0C/MLD-00:90:4C:40:09:0E
		 */
		for (iter = 0; iter < mlo_info->no_of_mlo_scb; iter++) {
			if (!eacmp(da, mlo_info->msi[iter].ea.octet) ||
				!eacmp(da, mlo_info->msi[iter].peer_mld_addr.octet)) {
				eacopy(mlo_info->msi[iter].peer_mld_addr.octet, ea);
				ret = BCME_OK;
				break;
			}
		}
	}

	return ret;
}

static bool
qosmgmt_mlo_duplicate_linkaddr(qm_mlo_info_t *qm_mlo, uint8 *link)
{
	bool ret = FALSE;
	int idx;

	for (idx = 0; idx < qm_mlo->num_links; idx++) {
		if (!eacmp(link, qm_mlo->link_addr[idx].octet)) {
			ret = TRUE;
			break;
		}
	}

	return ret;
}

static int
qosmgmt_mlo_get_linkaddr(wl_mlo_info_v1_t *mlo_info, qm_mlo_info_t *qm_mlo,
	const uint8 *mld, uint8 *link)
{
	int ret = BCME_NOTFOUND;
	int iter;

	if (mlo_info->ver > WL_MLO_INFO_VER) {
		QOSMGMT_ERROR("version mismatch (%d:%d)\n",
			WL_MLO_INFO_VER, mlo_info->ver);
		return BCME_VERSION;
	}

	if (mlo_info->len > WLC_IOCTL_MAXLEN || (mlo_info->len <
		(sizeof(*mlo_info) + mlo_info->no_of_mlo_scb * sizeof(*(mlo_info->msi))))) {
		QOSMGMT_ERROR("length mismatch\n");
		return BCME_BADLEN;
	}

	if (mlo_info->no_of_mlo_scb &&
		(mlo_info->no_of_mlo_scb < WL_MAX_MLO_SCB)) {

		/* copy Link address on matching MLD address
		 * - MLO SCB: 02:90:4C:40:6C:97/MLD-00:90:4C:40:6C:95
		 * - MLO SCB: 02:90:4C:40:09:0C/MLD-00:90:4C:40:09:0E
		 */
		for (iter = 0; iter < mlo_info->no_of_mlo_scb; iter++) {
			if (!eacmp(mld, mlo_info->msi[iter].peer_mld_addr.octet) &&
				!qosmgmt_mlo_duplicate_linkaddr(qm_mlo,
					mlo_info->msi[iter].ea.octet)) {
				eacopy(mlo_info->msi[iter].ea.octet, link);
				ret = BCME_OK;
				break;
			}
		}
	}

	return ret;
}

static int
qosmgmt_get_mlo_linkinfo(qosmgmt_t *qosmgmt, char *ifname, const uint8 *da, qm_mlo_info_t *qm_mlo)
{
	uint8 *iov_resp = NULL;
	uint8 mybuf[WLC_IOCTL_SMLEN];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	char buffer[IFNAMSIZ * WL_MAXRADIOS * WL_MAXBSSCFG];
	char link_ifname[IFNAMSIZ], *next;
	int ret = BCME_OK;
	int err_at = 0;
	int idx = 0;

	bzero(buffer, sizeof(buffer));
	bzero(link_ifname, sizeof(link_ifname));
	bzero(mybuf, sizeof(mybuf));

	if (qosmgmt_get_iface_mlo_enab(qosmgmt, ifname) == FALSE) {
		/* mlo not enabled in this interface */
		return BCME_UNSUPPORTED;
	}

	iov_resp = (uint8 *)calloc(1, WLC_IOCTL_MAXLEN);
	if (iov_resp == NULL) {
		ret = BCME_NOMEM;
		err_at = 1;
		goto fail;
	}

	ret = bcm_pack_xtlv_entry(&rem, &rem_len, WL_MLO_CMD_INFO,
		BCM_XTLV_HDR_SIZE, NULL, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		err_at = 2;
		goto fail;
	}

	ret = wl_iovar_getbuf(ifname, "mlo", mybuf, WLC_IOCTL_SMLEN,
		iov_resp, WLC_IOCTL_MAXLEN);
	if (ret != BCME_OK) {
		err_at = 3;
		goto fail;
	}

	/* get sta mld address */
	ret  = qosmgmt_mlo_get_mldaddr((wl_mlo_info_v1_t *)iov_resp, da,
		qm_mlo->mld_addr.octet);
	if (ret != BCME_OK) {
		/* not an MLO STA */
		QOSMGMT_INFO("sta: "MACF" is non-MLO\n", ETHERP_TO_MACF(da));
		goto exit;
	}

	ret = qosmgmt_mlo_get_iflist((wl_mlo_info_v1_t *)iov_resp,
		buffer, sizeof(buffer));
	if (ret != BCME_OK) {
		/* failed to get interface list */
		err_at = 5;
		goto fail;
	}

	foreach(link_ifname, buffer, next) {
		if (idx >= MAX_MLO_LINKS) {
			ret = BCME_ERROR;
			err_at = 6;
			goto fail;
		}

		ret = wl_iovar_getbuf(link_ifname, "mlo", mybuf, WLC_IOCTL_SMLEN,
			iov_resp, WLC_IOCTL_MAXLEN);
		if (ret != BCME_OK) {
			err_at = 7;
			goto fail;
		}

		ret = qosmgmt_mlo_get_linkaddr((wl_mlo_info_v1_t *)iov_resp, qm_mlo,
			qm_mlo->mld_addr.octet, qm_mlo->link_addr[idx].octet);
		if (ret != BCME_OK) {
			/* this mlo interface don't have a sta link address */
			ret = BCME_OK;
			continue;
		}

		strlcpy(qm_mlo->link_ifname[idx], link_ifname, sizeof(qm_mlo->link_ifname[idx]));

		if (idx == 0) {
			strncpy(qm_mlo->map_ifname, link_ifname, sizeof(qm_mlo->map_ifname));
			qm_mlo->map_ifname[sizeof(qm_mlo->map_ifname) - 1] = '\0';
		}

		qm_mlo->num_links = ++idx;
	}

fail:
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("ret:%d, err_at:%d\n", ret, err_at);
	}
exit:
	if (iov_resp) {
		free(iov_resp);
	}
	return ret;
}

int
qosmgmt_get_mlo_map_ifname(qosmgmt_t *qosmgmt, char *ifname, char *map_ifname)
{
	uint8 *iov_resp = NULL;
	uint8 mybuf[WLC_IOCTL_SMLEN];
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	int ret;
	wl_mlo_info_v1_t *mlo_info;

	ASSERT(qosmgmt_get_iface_mlo_enab(qosmgmt, ifname));

	bzero(mybuf, sizeof(mybuf));
	iov_resp = (uint8 *)calloc(1, WLC_IOCTL_MAXLEN);
	if (iov_resp == NULL) {
		ret = BCME_NOMEM;
		goto fail;
	}

	ret = bcm_pack_xtlv_entry(&rem, &rem_len, WL_MLO_CMD_INFO,
		BCM_XTLV_HDR_SIZE, NULL, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	ret = wl_iovar_getbuf(ifname, "mlo", mybuf, WLC_IOCTL_SMLEN,
		iov_resp, WLC_IOCTL_MAXLEN);
	if (ret != BCME_OK) {
		goto fail;
	}

	mlo_info = (wl_mlo_info_v1_t *)iov_resp;
	mlo_info->len = ltoh16(mlo_info->len);

	if (mlo_info->ver > WL_MLO_INFO_VER) {
		QOSMGMT_ERROR("version mismatch (%d:%d)\n",
			WL_MLO_INFO_VER, mlo_info->ver);
		ret = BCME_VERSION;
		goto fail;
	}

	if (mlo_info->len > WLC_IOCTL_MAXLEN || (mlo_info->len <
		(sizeof(*mlo_info) + mlo_info->no_of_mlo_scb * sizeof(*(mlo_info->msi))))) {
		QOSMGMT_ERROR("length mismatch\n");
		ret = BCME_BADLEN;
		goto fail;
	}

	if ((mlo_info->enab) && (mlo_info->num_links > 0)) {
		if (mlo_info->mli[0].bsscfg_unit == 0) {
			snprintf(map_ifname, IFNAMSIZ, "wl%d",
				mlo_info->mli[0].wlc_unit);
		} else {
			snprintf(map_ifname, IFNAMSIZ, "wl%d.%d",
				mlo_info->mli[0].wlc_unit, mlo_info->mli[0].bsscfg_unit);
		}
		ret = BCME_OK;
	} else {
		QOSMGMT_ERROR("mlo_info->enab: %d mlo_info->num_links: %d\n", mlo_info->enab,
			mlo_info->num_links);
		ret = BCME_ERROR;
	}
fail:
	if (iov_resp) {
		free(iov_resp);
	}

	return ret;
}

qm_sta_entry_t *
qosmgmt_get_sta_entry(const uint8 *da, char *ifname, bool create)
{
	qosmgmt_t *qosmgmt = &g_qosmgmt;
	int hash = QM_HASH(da);
	qm_sta_entry_ll_t *sta_ll;
	qm_sta_entry_t *sta_e = NULL;
	qm_mlo_info_t qm_mlo;
	bool mlo_sta = FALSE;
	int ret;

	/* if (create == TRUE) ifname is non-NULL */
	ASSERT((create == FALSE) || (ifname != NULL));

	bzero(&qm_mlo, sizeof(qm_mlo));

	sta_ll = qosmgmt_get_sta_entry_ll(da, NULL);
	if (sta_ll != NULL) {
		sta_e = sta_ll->sta_e;
	}

	if ((sta_ll == NULL) && (create == TRUE)) {
		/* MLO support */
		ret = qosmgmt_get_mlo_linkinfo(qosmgmt, ifname, da, &qm_mlo);
		if (ret == BCME_OK) {
			mlo_sta = TRUE;
			/* make sure all link entries are deleted for mlo sta */
			qosmgmt_del_mlo_sta_entry(qosmgmt, &qm_mlo);
		}

		/* No existing entry. Create one */
		sta_ll = calloc(sizeof(qm_sta_entry_ll_t), 1);
		if (sta_ll == NULL) {
			QOSMGMT_ERROR("Out of memory\n");
			goto fail;
		}

		sta_e = calloc(sizeof(qm_sta_entry_t), 1);
		if (sta_e == NULL) {
			QOSMGMT_ERROR("Out of memory\n");
			goto fail;
		}

		sta_e->num_links = 0;
		eacopy(da, sta_ll->ea.octet);
		eacopy(da, sta_e->ea.octet);
		strlcpy(sta_e->ifname, ifname, sizeof(sta_e->ifname));

		sta_ll->sta_e = sta_e;
		sta_ll->next = qm_sta_list.hash_table[hash];
		qm_sta_list.hash_table[hash] = sta_ll;

		if (mlo_sta == TRUE) {
			ret = qosmgmt_create_mlo_sta_entry(qosmgmt, sta_e, &qm_mlo);
			if (ret == BCME_ERROR) {
				return NULL;
			}
		}
	}

	return sta_e;

fail:
	if (sta_ll) {
		free(sta_ll);
	}
	if (sta_e) {
		free(sta_e);
	}
	return NULL;

}

qm_sta_entry_ll_t *
qosmgmt_free_sta_entry(const uint8 *da, qm_sta_entry_ll_t *sta_ll)
{
	int hash = QM_HASH(da);
	qm_sta_entry_ll_t *prev_ll = NULL;
	qm_sta_entry_ll_t *next_ll = NULL;
	qm_sta_entry_t *sta_e = NULL;
	int idx;
	char macstr[ETHER_ADDR_STR_LEN];

	if (sta_ll == NULL) {
		sta_ll = qosmgmt_get_sta_entry_ll(da, NULL);
		if (sta_ll == NULL) {
			return NULL;
		}
	}

	next_ll = sta_ll->next;
	sta_e = sta_ll->sta_e;

	/* Free entry if sta_cap is zero */
	if (sta_e && sta_e->sta_cap == 0) {
		/* Step 1: Free the individual/per-Link Addr entries */
		for (idx = 0; idx < sta_e->num_links; idx++) {
			sta_ll = qosmgmt_get_sta_entry_ll(sta_e->link_addr[idx].octet,
					&prev_ll);
			ASSERT(sta_ll);

			if (prev_ll == NULL) {
				hash = QM_HASH(sta_e->link_addr[idx].octet);
				qm_sta_list.hash_table[hash] = sta_ll->next;
			} else {
				prev_ll->next = sta_ll->next;
			}
			/* update next_ll incase of getting freed */
			if (sta_ll == next_ll) {
				next_ll = sta_ll->next;
			}

			QOSMGMT_INFO("MLO LINK[%d] MAC-%s\n",
				idx, ether_etoa(sta_ll->ea.octet, macstr));
			ASSERT(sta_ll->sta_e == sta_e);
			free(sta_ll);
		}

		/* Step 2: Free the MLD entry */
		sta_ll = qosmgmt_get_sta_entry_ll(sta_e->ea.octet, &prev_ll);
		if (sta_ll != NULL) {
			if (prev_ll == NULL) {
				hash = QM_HASH(sta_e->ea.octet);
				qm_sta_list.hash_table[hash] = sta_ll->next;
			} else {
				prev_ll->next = sta_ll->next;
			}
			/* update next_ll incase of getting freed */
			if (sta_ll == next_ll) {
				next_ll = sta_ll->next;
			}

			QOSMGMT_INFO("MLO DA MAC-%s\n", ether_etoa(sta_ll->ea.octet, macstr));
			ASSERT(sta_ll->sta_e == sta_e);
			free(sta_ll);
		}

		ASSERT(sta_e->mscs_param.mscs_ie.descr_ie == NULL);

		free(sta_e);
	}

	return next_ll;
}

qm_sta_entry_ll_t *
qosmgmt_get_sta_entry_ll(const uint8 *da, qm_sta_entry_ll_t **prev_ll)
{
	int hash = QM_HASH(da);
	qm_sta_entry_ll_t *sta_ll;

	sta_ll = qm_sta_list.hash_table[hash];
	if (prev_ll) {
		(*prev_ll) = NULL;
	}

	while (sta_ll != NULL) {
		if (!eacmp(da, sta_ll->ea.octet)) {
			break;
		}
		if (prev_ll) {
			(*prev_ll) = sta_ll;
		}
		sta_ll = sta_ll->next;
	}

	return sta_ll;
}

qm_sta_entry_ll_t *
qosmgmt_del_sta_entry(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e, qm_sta_entry_ll_t *sta_ll)
{
	if (QOSMAP_ENAB(sta_e->sta_cap)) {
		sta_e->sta_cap &= (~WL_QOSMGMT_QOSMAP);
	}

	if (MSCS_ENAB(sta_e->sta_cap)) {
		/* clear MSCS cap */
		sta_e->sta_cap &= (~WL_QOSMGMT_MSCS);
		qm_sta_list.mscs_sta_count--;

		if (ASR_AUTO_MSCS_ENAB(sta_e->sta_cap)) {
			sta_e->sta_cap &= ~WL_QOSMGMT_ASR_AUTO_MSCS;
		}
		if (MSCS_AUTO_ENAB(sta_e->sta_cap)) {
			sta_e->sta_cap &= ~WL_QOSMGMT_MSCS_AUTO;
		}

		qosmgmt_iptables_mscs_cmd(qosmgmt, sta_e, IPTABLES_DEL);
	}

	if (ASR_ENAB(sta_e->sta_cap)) {
		qosmgmt_asr_ll_iovar_clear_sta(sta_e->ifname, sta_e->ea.octet);
		qm_sta_list.asr_sta_count--;
		sta_e->sta_cap &= (~WL_QOSMGMT_ASR);
	}

#ifdef BCM_QOSMGMT_R2
	if (SCS_ENAB(sta_e->sta_cap)) {
		sta_e->sta_cap &= (~WL_QOSMGMT_SCS);
		qm_sta_list.scs_sta_count--;
#ifdef BCM_QOSMGMT_R3
		if (SCS_TRAFFIC_DESC_ENAB(sta_e->sta_cap)) {
			sta_e->sta_cap &= (~WL_QOSMGMT_SCS_TRAFFIC_DESC);
		}
#endif /* BCM_QOSMGMT_R3 */

		qosmgmt_iptables_scs_del_all(qosmgmt, sta_e);
	}
	if (DSCP_POLICY_ENAB(sta_e->sta_cap)) {
		qosmgmt_policy_del_all(sta_e);
		qm_sta_list.policy_sta_count--;
		sta_e->sta_cap &= (~WL_QOSMGMT_DSCP_POLICY);
	}
#endif /* BCM_QOSMGMT_R2 */

#ifdef BCM_QOSMGMT_MULTIAP
	if (I5_IS_MULTIAP_AGENT(qosmgmt->multiap_mode) &&
		LLAPI_ENAB(sta_e->sta_cap)) {
		/* skip sta free if llparams is configured
		 * this is to support sta roam case
		 */
		return (sta_ll) ? sta_ll->next : NULL;
	}
#endif /* BCM_QOSMGMT_MULTIAP */

	qosmgmt_reset_kernel_filter();
	/* Free station entry if sta_cap is zero */
	return qosmgmt_free_sta_entry(sta_e->ea.octet, sta_ll);
}

static void
qosmgmt_del_sta_entry_sig(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e)
{
	if (MSCS_ENAB(sta_e->sta_cap)) {
		qosmgmt_iptables_mscs_cmd(qosmgmt, sta_e, IPTABLES_DEL);
	}

	if (ASR_ENAB(sta_e->sta_cap)) {
		qosmgmt_asr_ll_iovar_clear_sta(sta_e->ifname, sta_e->ea.octet);
	}

#ifdef BCM_QOSMGMT_R2
	if (SCS_ENAB(sta_e->sta_cap)) {
		qosmgmt_iptables_scs_del_all_sig(qosmgmt, sta_e);
	}
#endif /* BCM_QOSMGMT_R2 */
}

static void
qosmgmt_sta_entry_sanity()
{
	qm_sta_entry_ll_t *sta_ll;
	char macstr[ETHER_ADDR_STR_LEN];
	int i;

	if (in_signal_hdlr) {
		return;
	}

	for (i = 0; i < QM_HASH_TABLE_SIZE; i++) {
		sta_ll = qm_sta_list.hash_table[i];
		while (sta_ll != NULL) {
			if (LLAPI_ENAB(sta_ll->sta_e->sta_cap)) {
				sta_ll = sta_ll->next;
				continue;
			}

			QOSMGMT_INFO("hash table[%d] MAC-%s sta_cap:%08x\n", i,
				ether_etoa(sta_ll->ea.octet, macstr),
				sta_ll->sta_e->sta_cap);

			/* assert for non-null sta_ll */
			ASSERT(FALSE);
			sta_ll = sta_ll->next;
		}
	}
}

static int
qosmgmt_create_mlo_sta_entry(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e, qm_mlo_info_t *qm_mlo)
{
	qm_sta_entry_ll_t *sta_ll;
	qm_sta_entry_ll_t *prev_ll = NULL;
	char macstr[ETHER_ADDR_STR_LEN];
	int hash;
	int idx;

	/* Step 1: Create sta_ll entry for each Link Address */
	for (idx = 0; idx < qm_mlo->num_links; idx++) {
		sta_ll = qosmgmt_get_sta_entry_ll(qm_mlo->link_addr[idx].octet, NULL);
		if (sta_ll == NULL) {
			hash = QM_HASH(qm_mlo->link_addr[idx].octet);
			sta_ll = calloc(sizeof(qm_sta_entry_ll_t), 1);
			if (sta_ll == NULL) {
				QOSMGMT_ERROR("Out of memory\n");
				goto fail_ll;
			}

			eacopy(qm_mlo->link_addr[idx].octet, sta_ll->ea.octet);

			sta_ll->sta_e = sta_e;
			sta_ll->next = qm_sta_list.hash_table[hash];
			qm_sta_list.hash_table[hash] = sta_ll;
		}

		eacopy(qm_mlo->link_addr[idx].octet, sta_e->link_addr[idx].octet);
		strlcpy(sta_e->link_ifname[idx], qm_mlo->link_ifname[idx],
			sizeof(sta_e->link_ifname[idx]));

		QOSMGMT_INFO("MLO LINK[%d] MAC-%s\n",
				idx, ether_etoa(sta_ll->ea.octet, macstr));
		ASSERT(sta_ll->sta_e == sta_e);
	}

	sta_e->num_links = qm_mlo->num_links;
	eacopy(qm_mlo->mld_addr.octet, sta_e->ea.octet);
	strlcpy(sta_e->ifname, qm_mlo->map_ifname, sizeof(sta_e->ifname));

	/* Step 2: Create a sta_ll entry for MLD Address */
	sta_ll = qosmgmt_get_sta_entry_ll(qm_mlo->mld_addr.octet, NULL);
	if (sta_ll == NULL) {
		hash = QM_HASH(qm_mlo->mld_addr.octet);
		sta_ll = calloc(sizeof(qm_sta_entry_ll_t), 1);
		if (sta_ll == NULL) {
			QOSMGMT_ERROR("Out of memory\n");
			goto fail_ll;
		}

		eacopy(qm_mlo->mld_addr.octet, sta_ll->ea.octet);

		sta_ll->sta_e = sta_e;
		sta_ll->next = qm_sta_list.hash_table[hash];
		qm_sta_list.hash_table[hash] = sta_ll;
	}

	QOSMGMT_INFO("MLO DA MAC-%s\n", ether_etoa(sta_ll->ea.octet, macstr));
	ASSERT(sta_ll->sta_e == sta_e);

	return BCME_OK;

fail_ll:
	/* Step 1: Free the individual/per-Link Addr entries */
	for (idx = 0; idx < qm_mlo->num_links; idx++) {
		sta_ll = qosmgmt_get_sta_entry_ll(qm_mlo->link_addr[idx].octet,
				&prev_ll);
		if (sta_ll == NULL) {
			continue;
		}

		if (prev_ll == NULL) {
			hash = QM_HASH(qm_mlo->link_addr[idx].octet);
			qm_sta_list.hash_table[hash] = sta_ll->next;
		} else {
			prev_ll->next = sta_ll->next;
		}
		free(sta_ll);
	}

	/* Step 2: Free the MLD entry */
	sta_ll = qosmgmt_get_sta_entry_ll(qm_mlo->mld_addr.octet, &prev_ll);
	if (sta_ll != NULL) {
		if (prev_ll == NULL) {
			hash = QM_HASH(qm_mlo->mld_addr.octet);
			qm_sta_list.hash_table[hash] = sta_ll->next;
		} else {
			prev_ll->next = sta_ll->next;
		}
		free(sta_ll);
	}

	if (sta_e) {
		free(sta_e);
	}
	return BCME_ERROR;
}

static void
qosmgmt_del_mlo_sta_entry(qosmgmt_t *qosmgmt, qm_mlo_info_t *qm_mlo)
{
	qm_sta_entry_ll_t *sta_ll;
	int idx;

	/* Delete existing sta_ll entry for MLD and each Link Address */
	sta_ll = qosmgmt_get_sta_entry_ll(qm_mlo->mld_addr.octet, NULL);
	if (sta_ll && sta_ll->sta_e) {
		qosmgmt_del_sta_entry(qosmgmt, sta_ll->sta_e, NULL);
	}

	for (idx = 0; idx < qm_mlo->num_links; idx++) {
		sta_ll = qosmgmt_get_sta_entry_ll(qm_mlo->link_addr[idx].octet, NULL);
		if (sta_ll && sta_ll->sta_e) {
			qosmgmt_del_sta_entry(qosmgmt, sta_ll->sta_e, NULL);
		}
	}
}

static int
qosmgmt_find_and_del_sta(qosmgmt_t *qosmgmt, const uint8 *da)
{
	qm_sta_entry_t *sta_e;
	char macstr[ETHER_ADDR_STR_LEN];
	int qosmgmt_sta_count = 0;
	ether_etoa(da, macstr);
	int ret = BCME_OK;

	sta_e = qosmgmt_get_sta_entry(da, NULL, FALSE);

	if (sta_e == NULL) {
		/* No entry for this station */
		QOSMGMT_INFO("No entry for STA: %s\n", macstr);
		goto exit;
	}

	qosmgmt_sta_count += qm_sta_list.mscs_sta_count + qm_sta_list.scs_sta_count_tclas;
	qosmgmt_sta_count += qm_sta_list.policy_sta_count + qm_sta_list.asr_sta_count;

	if (qosmgmt_sta_count != 0) {
		sigset_t new_mask; /* the signals which are blocked */
		sigset_t old_mask;

		if (!in_signal_hdlr) {
			/* Get all of the defined signals */
			if (sigfillset(&new_mask) < 0) {
				perror("qosmgmtd: sigfillset\n");
				ret = BCME_ERROR;
				goto exit;
			}

			/* block all defined signals */
			if (sigprocmask(SIG_BLOCK, &new_mask, &old_mask) < 0) {
				perror("qosmgmtd: sigprocmask\n");
				ret = BCME_ERROR;
				goto exit;
			}
		}

		qosmgmt_del_sta_entry(qosmgmt, sta_e, NULL);

		if (!in_signal_hdlr) {
			/* restore signal mask */
			if (sigprocmask(SIG_SETMASK, &old_mask, NULL) < 0) {
				perror("qosmgmtd: sigprocmask\n");
				ret = BCME_ERROR;
				goto exit;
			}
		}
	}

exit:
	return ret;
}

void
qosmgmt_clear_state()
{
	int i;
	qm_sta_entry_ll_t *sta_ll;
	sigset_t new_mask; /* the signals which are blocked */
	sigset_t old_mask;
	qosmgmt_t *qosmgmt = &g_qosmgmt;

	if ((qm_sta_list.mscs_sta_count == 0) && (qm_sta_list.scs_sta_count_tclas == 0)) {
		ASSERT(netfilter_active == FALSE);
	}

	if (!in_signal_hdlr) {
		/* Get all of the defined signals */
		if (sigfillset(&new_mask) < 0) {
			perror("qosmgmtd: sigfillset\n");
			goto exit;
		}

		/* block all defined signals */
		if (sigprocmask(SIG_BLOCK, &new_mask, &old_mask) < 0) {
			perror("qosmgmtd: sigprocmask\n");
			goto exit;
		}
	}

	QOSMGMT_ERROR("Deleting all sta entries\n");

	for (i = 0; i < QM_HASH_TABLE_SIZE; i++) {
		sta_ll = qm_sta_list.hash_table[i];
		while (sta_ll != NULL) {
			if (!in_signal_hdlr) {
				sta_ll = qosmgmt_del_sta_entry(qosmgmt, sta_ll->sta_e, sta_ll);
			} else {
				qosmgmt_del_sta_entry_sig(qosmgmt, sta_ll->sta_e);
				sta_ll = sta_ll->next;
			}
		}
	}

	/* check sta entry sanity */
	qosmgmt_sta_entry_sanity();

	/* Force reset kernel filter in signal handler */
	if (in_signal_hdlr && netfilter_active) {
		qm_sta_list.scs_sta_count_tclas = 0;
		qm_sta_list.mscs_sta_count = 0;

		qosmgmt_reset_kernel_filter();
	}

	if (!in_signal_hdlr) {
		/* restore signal mask */
		if (sigprocmask(SIG_SETMASK, &old_mask, NULL) < 0) {
			perror("qosmgmtd: sigprocmask\n");
			goto exit;
		}
	}

exit:
	return;
}

#ifdef ENABLE_BACKTRACE
void
qosmgmt_print_backtrace(int signum)
{
#ifdef __GLIBC__
	void *buffer[MAX_BTRACE];
	char **strings;
	int count, i;

	/* ignore backtrace for SIGTERM and SIGINT */
	if ((signum == SIGTERM) || (signum == SIGINT)) {
		return;
	}

	count = backtrace(buffer, MAX_BTRACE);
	if (count == 0) {
		QOSMGMT_PRINT("Obtained %d stack frames.\n", count);
		return;
	}

	strings = backtrace_symbols(buffer, MAX_BTRACE);
	if (strings == NULL) {
		perror("backtrace_symboles");
		return;
	}

	QOSMGMT_PRINT("Backtrace:\n");
	for (i = 0; i < count; i++) {
		QOSMGMT_PRINT("%s\n", (char*)strings[i]);
	}

	free(strings);
#endif /* __GLIBC__ */
}
#endif /* ENABLE_BACKTRACE */

/* Signal handler */
void
qosmgmt_signal_hdlr(int signum)
{
	QOSMGMT_ERROR("Signal : %d (%s)\n", signum, strsignal(signum));

	if (CHAR_FILE_VALID("/dev/null") == FALSE) {
		QOSMGMT_ERROR("Reboot in progress. Skipping the cleanup\n");
		goto done;
	}

	if (!in_signal_hdlr) {
		in_signal_hdlr++;

#ifdef ENABLE_BACKTRACE
		qosmgmt_print_backtrace(signum);
#endif /* ENABLE_BACKTRACE */
		qosmgmt_clear_state();
		if (g_qosmgmt.usched_hdl) {
			bcm_usched_stop(g_qosmgmt.usched_hdl);
			bcm_usched_deinit(g_qosmgmt.usched_hdl);
		}
	}

done:
	/* set default signal handler */
	signal(signum, SIG_DFL);
	raise(signum);
}

void
qosmgmt_cli(int signum)
{
	FILE *fp;
	char cmd[32];
	int ret = BCME_ERROR;
	qosmgmt_t *qosmgmt = &g_qosmgmt;

	BCM_REFERENCE(qosmgmt);

	QOSMGMT_INFO("Signal : %d (%s)\n", signum, strsignal(signum));

	fp = fopen("/tmp/qm-cmd", "r");
	if (fp == NULL) {
		QOSMGMT_ERROR("File /tmp/qm-cmd not found\n");
		return;
	}

	if (fscanf(fp, "%16s", cmd) != 1) {
		QOSMGMT_ERROR("Incorrect command format");
		fclose(fp);
		return;
	}

#ifdef BCM_QOSMGMT_R2
	if (!strncmp(cmd, "scs-resp", strlen("scs-resp"))) {
		ret = qosmgmt_scs_user_cmd(fp, qosmgmt);
	}
#endif /* BCM_QOSMGMT_R2 */
	{
		QOSMGMT_ERROR("Command is not supported (%s)\n", cmd);
	}
	fclose(fp);

	/* TBD: we can write success after action frame completed event */
	fp = fopen("/tmp/qm-cmd", "a");
	if (fp == NULL) {
		QOSMGMT_ERROR("File /tmp/qm-cmd not found\n");
		return;
	}
	if (ret == BCME_OK) {
		fprintf(fp, "Success\n");
	} else {
		fprintf(fp, "Fail\n");
	}
	fclose(fp);

	return;
}

#ifdef BCM_QOSMGMT_R2
static void
qosmgmt_process_vs_frame(qosmgmt_t *qosmgmt, char *ifname,
	const uint8 *da, void *data, int datalen)
{
	dot11_action_vs_frmhdr_t *vs_hdr;

	if (datalen < sizeof(*vs_hdr)) {
		goto exit;
	}
	vs_hdr = (dot11_action_vs_frmhdr_t *)data;

	if (bcmp(vs_hdr->OUI, WFA_OUI, DOT11_OUI_LEN) == 0) {
		if (vs_hdr->type == DSCP_POLICY_AF_OUI_TYPE) {
			if ((vs_hdr->subtype == DSCP_POLICY_QUERY_FRAME)) {
				qosmgmt_policy_process_query(qosmgmt, ifname, da, data, datalen);
			} else if (vs_hdr->subtype == DSCP_POLICY_RESP_FRAME) {
				qosmgmt_policy_process_resp(qosmgmt, ifname, da, data, datalen);
			}
		}
	}

exit:
	return;
}
#endif /* BCM_QOSMGMT_R2 */

static int
qosmgmt_assoc_update(qosmgmt_t *qosmgmt, char *ifname, const uint8 *da)
{
	qm_sta_entry_t *sta_e;
	qm_mlo_info_t qm_mlo;
	int ret = BCME_OK;

	sta_e = qosmgmt_get_sta_entry(da, NULL, FALSE);
	if (sta_e == NULL) {
		return BCME_OK;
	}

	/* update interface name */
	strlcpy(sta_e->ifname, ifname, sizeof(sta_e->ifname));

	/* MLO support */
	ret = qosmgmt_get_mlo_linkinfo(qosmgmt, ifname, da, &qm_mlo);
	if (ret == BCME_OK) {
		qosmgmt_create_mlo_sta_entry(qosmgmt, sta_e, &qm_mlo);
	}

	return BCME_OK;
}

void
process_eapd_sock(bcm_usched_handle *handle, void *arg, bcm_usched_fds_entry_t *entry)
{
	qosmgmt_t *qosmgmt = (qosmgmt_t *)arg;
	int len;
	char pkt[QOSMGMT_BUFSIZE_4K];
	bcm_event_t *pvt_data;
	struct ether_header *eth_hdr;
	uint16 ether_type = 0;
	uint32 evt_type;
	uint32 reason;
	uint32 status;
	uint32 datalen;
	uint32 packetId;
	char ifname[IFNAMSIZ];
	char macstr[ETHER_ADDR_STR_LEN];
	char *pdata;
	int pdata_len;
	int ret = BCME_ERROR;
	int err_at = 0;
	struct ether_addr ea;

	len = recv(qosmgmt->eapd_fd, pkt, QOSMGMT_BUFSIZE_4K - 1, 0);
	if (len < IFNAMSIZ) {
		err_at = 1;
		goto exit;
	} else {
		pkt[len] = 0;
	}

	qosmgmt_hexdump_ascii("EAPD REVD Raw", pkt, len);

	strlcpy(ifname, pkt, sizeof(ifname));

	pdata = pkt + IFNAMSIZ;
	pdata_len = len - IFNAMSIZ;

	if (pdata_len < sizeof(*eth_hdr)) {
		err_at = 2;
		goto exit;
	}
	eth_hdr = (struct ether_header *)pdata;
	if ((ether_type = ntohs(eth_hdr->ether_type) != ETHER_TYPE_BRCM)) {
		err_at = 3;
		goto exit;
	}

	if (pdata_len < sizeof(*pvt_data)) {
		err_at = 4;
		goto exit;
	}
	pvt_data = (bcm_event_t *)pdata;
	pdata += sizeof(*pvt_data);
	pdata_len -= sizeof(*pvt_data);

	evt_type = ntoh32(pvt_data->event.event_type);
	reason = ntohl(pvt_data->event.reason);
	status = ntohl(pvt_data->event.status);
	datalen = ntoh32(pvt_data->event.datalen);
	eacopy(pvt_data->event.addr.octet, ea.octet);

	if (datalen > pdata_len) {
		err_at = 5;
		goto exit;
	}

	QOSMGMT_INFO("Received event:%d, status:%d, reason:%d, MAC=%s ifname:%s datalen:%d\n",
		evt_type, status, reason, ether_etoa(ea.octet, macstr),
		ifname, datalen);

	qosmgmt_hexdump_ascii("EAPD PVT_Data", pdata, datalen);

	pvt_data->event.ifname[sizeof(pvt_data->event.ifname) - 1] = '\0';
	switch (evt_type) {
		case WLC_E_AUTH:
#ifdef BCM_QOSMGMT_MULTIAP
			if (qosmgmt->flowring_exp_enb) {
				qosmgmt_attempt_rsb_del(qosmgmt, pdata, ifname, &ea);
			}
#endif /* BCM_QOSMGMT_MULTIAP */
			break;
		case WLC_E_LINK:
			QOSMGMT_TRACE("%s WLC_E_LINK reason %u, ifidx %u, bsscfg %u\n",
				pvt_data->event.ifname, reason, pvt_data->event.ifidx,
				pvt_data->event.bsscfgidx);
			break;

		case WLC_E_IF: {
			QOSMGMT_TRACE("%s WLC_E_IF reason %u, ifidx %u, bsscfg %u\n",
				pvt_data->event.ifname, reason, pvt_data->event.ifidx,
				pvt_data->event.bsscfgidx);

			/* Exclude wdsX.Y.Z IF events */
			if (strncmp(pvt_data->event.ifname, "wds", WDS_IF_PREFIX_LEN)) {
				qosmgmt_update_iflist(qosmgmt);
				if (qosmgmt_get_bh_ifname(qosmgmt)) {
					QOSMGMT_INFO("BH AP ifname non-MLO/MAP: %s, AAP[0]: %s "
						" AAP[1]: %s\n", qosmgmt->bh_ifname[0],
						qosmgmt->bh_ifname[1], qosmgmt->bh_ifname[2]);
				} else {
					QOSMGMT_INFO("BH AP IF is not available.\n");
				}
#ifdef BCM_SMART_HAUL
				if (sh_utils_need_reload(qosmgmt->sh, &pvt_data->event,
						evt_type, reason)) {
					QOSMGMT_INFO("reload smarthaul/idls\n");
					qosmgmt_reload_proc(qosmgmt, TRUE);
				}
#endif /* BCM_SMART_HAUL */
			}

			break;
		}
		case WLC_E_ACTION_FRAME_COMPLETE:
			if (datalen < sizeof(packetId)) {
				err_at = 61;
				goto exit;
			}
			packetId = dtoh32(*(uint32 *)pdata);
			qosmgmt_actionframe_done(qosmgmt, packetId,
				status == WLC_E_STATUS_SUCCESS ? TRUE: FALSE);
			break;
		case WLC_E_DEAUTH:
		case WLC_E_DEAUTH_IND:
		case WLC_E_DISASSOC:
		case WLC_E_DISASSOC_IND:
#ifdef BCM_QOSMGMT_MULTIAP
			/* for mesh
			 * - don't delete sta_e on disassoc
			 * - sta_e will be later deleted from rootap
			 *   But change IF name to remote.
			 */
			if (IS_MESH(qosmgmt->multiap_mode)) {
				qm_sta_entry_t *sta_e;
				sta_e  = qosmgmt_get_sta_entry(ea.octet, NULL, FALSE);
				if (!sta_e) {
					QOSMGMT_INFO("Sta: %s is not in database?\n",
						ether_etoa(ea.octet, macstr));
					break;
				}
				strlcpy(sta_e->ifname, REMOTE_IFNAME, IFNAMSIZ);
			} else
#endif /* BCM_QOSMGMT_MULTIAP */
			{
				ret = qosmgmt_find_and_del_sta(qosmgmt, ea.octet);
				if (ret != BCME_OK) {
					err_at = 611;
					goto exit;
				}
			}
			break;

		case WLC_E_QOS_MGMT:
			switch (reason) {
				case WLC_MSCS_REQUEST:
					QOSMGMT_INFO("MSCS Request Action Frame\n");
					qosmgmt_process_mscs_request(qosmgmt, ifname,
						pdata, datalen, ea.octet);
					break;

				case WLC_MSCS_ASSOC:
					QOSMGMT_INFO("MSCS ASSOC IE\n");
					qosmgmt_process_mscs_assoc(qosmgmt, ifname,
						pdata, datalen, ea.octet);
					break;

				case WLC_MSCS_TERMINATE:
					QOSMGMT_INFO("MSCS Terminate\n");
					qosmgmt_process_mscs_terminate(qosmgmt, ifname,
						ea.octet);
					break;

#ifdef BCM_QOSMGMT_R2
				case WLC_SCS_REQUEST:
					if (datalen < sizeof(dot11_scs_req_t)) {
						err_at = 64;
						goto exit;
					}

					QOSMGMT_INFO("SCS Request Action Frame.\n");
					qosmgmt_process_scs_request(qosmgmt, ifname,
						ea.octet, pdata, datalen);
					break;
#endif /* BCM_QOSMGMT_R2 */

				case WLC_QOS_MAP_SET:
					QOSMGMT_INFO("QOSMAP Set Action Frame\n");
					qosmgmt_send_qosmap_all(qosmgmt, ifname,
						(bcm_tlv_t *)pdata, datalen);
					break;

				case WLC_QOS_MAP_ASSOC:
					/* nothing to do */
					break;

#ifdef BCM_QOSMGMT_R2
				case WLC_DSCP_POLICY_ASSOC:
					qosmgmt_policy_assoc_update(qosmgmt, ifname,
						ea.octet, TRUE);
					break;
#endif /* BCM_QOSMGMT_R2 */

				case WLC_QOS_VENDOR_SPECIFIC_REQUEST:
				{
					qos_vendor_specific_ie_t *vs_ie;

					if (datalen < sizeof(*vs_ie)) {
						err_at = 65;
						goto exit;
					}

					vs_ie = (qos_vendor_specific_ie_t *)pdata;
					QOSMGMT_INFO("Vendor Specific Request IE\n");
					if (vs_ie->elementID == 0xDD &&
						bcmp(vs_ie->OUI, APPLE_OUI, DOT11_OUI_LEN) == 0) {
						qosmgmt_process_asr_ie(qosmgmt, ifname, vs_ie->data,
							(datalen - DOT11_OUI_LEN - 2), ea.octet);
					} else {
						QOSMGMT_ERROR("Unable to handle vendor specific "
							"request\n");
					}
					break;
				}

#ifdef BCM_QOSMGMT_R2
				case WLC_QOS_VENDOR_SPECIFIC_AF:
					qosmgmt_process_vs_frame(qosmgmt, ifname,
						ea.octet, (void *)pdata, datalen);
					break;
#endif /* BCM_QOSMGMT_R2 */

				case WLC_QOS_MSCS_STATE_CHANGE:
				{
					bool enable;

					if (datalen < sizeof(enable)) {
						err_at = 66;
						goto exit;
					}

					enable = *(bool *)(pdata);
					QOSMGMT_INFO("MSCS state change: %d\n", enable);

					/* If disabled clean up all MSCS iptables entries */
					if (!enable) {
						qosmgmt_clear_mscs_iptables_all_entries(qosmgmt);
					}
					break;
				}

#ifdef BCM_QOSMGMT_R2
				case WLC_QOS_SCS_STATE_CHANGE:
				{
					bool enable;

					if (datalen < sizeof(enable)) {
						err_at = 67;
						goto exit;
					}

					enable = *(bool *)(pdata);
					QOSMGMT_INFO("SCS state change: %d\n", enable);

					if (!enable) {
						/* If disabled clean up all SCS iptables entries */
						qosmgmt_clear_scs_iptables_all_entries(qosmgmt);
					}
					break;
				}
#endif /* BCM_QOSMGMT_R2 */

				case WLC_QOS_ASR_STATE_CHANGE:
				{
					bool enable;

					if (datalen < sizeof(enable)) {
						err_at = 68;
						goto exit;
					}

					enable = *(bool *)(pdata);
					QOSMGMT_INFO("ASR state change: %d\n", enable);
					qosmgmt_asr_ie(ifname, enable);

					/* If disabled clean all ASR LSA IOVAR entries */
					if (!enable) {
						qosmgmt_clear_all_asr_entries();
					}
					break;
				}

				case WLC_QOS_ASSOC:
				{
					qosmgmt_assoc_update(qosmgmt, ifname, ea.octet);

					qosmgmt_llapi_assoc_update(qosmgmt, ifname, ea.octet);

					/* check if auto mscs can be enabled for this sta */
					qosmgmt_auto_mscs_update(qosmgmt, ifname, ea.octet);
					break;
				}

				default:
					QOSMGMT_INFO("Unable to handle QOS Mgmt event type:%d"
						" reason: %d ifname: %s\n", evt_type, reason,
						ifname);
					break;
			}
			break;
		default:
			QOSMGMT_INFO("Unable to handle event: %d\n", evt_type);
			break;
	}
	/* success */
	ret = BCME_OK;

exit:
	if (ret == BCME_ERROR) {
		QOSMGMT_ERROR("Error at %d\n", err_at);
	}
	return;
}

void
process_cli_sock(bcm_usched_handle *handle, void *arg, bcm_usched_fds_entry_t *entry)
{
	qosmgmt_t *qosmgmt = (qosmgmt_t *)arg;
	int bytes;
	uchar pkt[QOSMGMT_BUFSIZE_4K];
	char buffer[QOSMGMT_BUFSIZE_4K];
	int length = 0;
	bcm_xtlv_t *xtlv;
	int ret = BCME_OK;
	struct sockaddr_in clientaddr;
	socklen_t clientlen = sizeof(clientaddr);
	struct bcmstrbuf strbuf;

	qm_binit(&strbuf, NULL, 0);

	bytes = recvfrom(qosmgmt->cli_fd, pkt, QOSMGMT_BUFSIZE_4K - 1, 0,
		(struct sockaddr *)&clientaddr, &clientlen);
	if (bytes == -1) {
		ret = BCME_ERROR;
		goto exit;
	}

	QOSMGMT_PRPKT("CLI REVD Raw", (uchar *)pkt, bytes);

	if (bytes < sizeof(*xtlv)) {
		ret = BCME_BADLEN;
		goto exit;
	}

	pkt[bytes] = '\0';
	xtlv = (bcm_xtlv_t *)pkt;
	bzero(buffer, sizeof(buffer));

	switch (xtlv->id) {
		case QM_CMD_CLI_LLAPI_ADD:
		case QM_CMD_CLI_LLAPI_DEL:
		{
#ifdef BCM_QOSMGMT_MULTIAP
			if (I5_IS_MULTIAP_AGENT(qosmgmt->multiap_mode) &&
				!I5_IS_MULTIAP_CONTROLLER(qosmgmt->multiap_mode)) {
				ret = BCME_UNSUPPORTED;
				goto exit;
			}
#endif /* BCM_QOSMGMT_MULTIAP */

			ret = qosmgmt_apply_cmd(qosmgmt, &clientaddr,
				clientlen, pkt, bytes);

			if (ret == BCME_OK) {
				snprintf(buffer, sizeof(buffer), "Success");
				length = sizeof("Success");
			} else {
				snprintf(buffer, sizeof(buffer), "Fail");
				length = sizeof("Fail");

			}
			break;
		}
#ifdef BCM_QOSMGMT_R2
		case QM_CMD_CLI_DSCP_POLICY_REQ_ADD:
			xtlv->id = QOSMGMT_POLICY_REQUEST_ADD;
			qosmgmt_policy_user_cmd_cli(qosmgmt, pkt, bytes);
			break;
		case QM_CMD_CLI_DSCP_POLICY_REQ_DEL:
			xtlv->id = QOSMGMT_POLICY_REQUEST_REMOVE;
			qosmgmt_policy_user_cmd_cli(qosmgmt, pkt, bytes);
			break;
		case QM_CMD_CLI_DSCP_POLICY_REQ_RESET:
			xtlv->id = QOSMGMT_POLICY_REQUEST_RESET;
			qosmgmt_policy_user_cmd_cli(qosmgmt, pkt, bytes);
			break;
#endif /* BCM_QOSMGMT_R2 */
		case QM_CMD_CLI_RELOAD:
			qosmgmt_reload_proc(qosmgmt, FALSE);
			break;
		case QM_CMD_CLI_DUMP:
		{
			uint32 start, end, tot_size, bytes_tosend;
			uint16 last_chunk_size;
			int i;

			if (bytes != sizeof(*xtlv)) {
				QOSMGMT_ERROR("Invalid bytes received %d:%zu:\n",
						bytes, sizeof(*xtlv));
			}

			strbuf.buf = calloc(1, QOSMGMT_IOCTL_MAXLEN);
			if (strbuf.buf == NULL) {
				QOSMGMT_ERROR("Cannot allocate buffer\n");
				ret = BCME_NOMEM;
				goto exit;
			}

			qm_binit(&strbuf, strbuf.buf, QOSMGMT_IOCTL_MAXLEN);
			qosmgmt_dump(&strbuf);
			tot_size  = (strbuf.origsize - strbuf.size);
			last_chunk_size = tot_size % QOSMGMT_BUFSIZE_4K;

			for (i = 0; i <= (tot_size / QOSMGMT_BUFSIZE_4K); i++) {
				start = (i * QOSMGMT_BUFSIZE_4K);
				end = (i + 1) * QOSMGMT_BUFSIZE_4K;
				bytes_tosend = (tot_size < end) ?
						last_chunk_size : QOSMGMT_BUFSIZE_4K;

				ret = sendto(qosmgmt->cli_fd, strbuf.origbuf + start, bytes_tosend,
					0, (struct sockaddr *)&clientaddr, clientlen);
			}

			ret = sendto(qosmgmt->cli_fd, MAGIC_STRING, strlen(MAGIC_STRING),
				0, (struct sockaddr *)&clientaddr, clientlen);
			break;
		}
		case QM_CMD_CLI_VERSION:
		{
			if (bytes != sizeof(*xtlv)) {
				QOSMGMT_ERROR("Invalid bytes received %d:%zu:\n",
					bytes, sizeof(*xtlv));
			}
			strncpy(&buffer[0], QOSMGMT_VERSION_STR, sizeof(buffer));
			length = sizeof(QOSMGMT_VERSION_STR);
			break;
		}
		case QM_CMD_CLI_MSGLEVEL:
		{
			if (bytes == sizeof(*xtlv)) {
				snprintf(buffer, sizeof(buffer), "0x%04x", qosmgmt_debug_level);
				length = strlen(buffer) + 1;
			} else if (bytes == (sizeof(*xtlv) + sizeof(qosmgmt_debug_level))) {
				uchar *data = &pkt[sizeof(*xtlv)];

				qosmgmt_debug_level = *(int *)data;
				/* restore default debug level */
				qosmgmt_debug_level |= QOSMGMT_DEFAULT_LEVEL;

				snprintf(buffer, sizeof(buffer), "Success");
				length = sizeof("Success");
			} else {
				snprintf(buffer, sizeof(buffer), "Fail");
				length = sizeof("Fail");
			}

			break;
		}

#ifdef BCM_SMART_HAUL
		case QM_CMD_CLI_SMART_HAUL:
		{
			char *cmdstr = (void *)&pkt[sizeof(bcm_xtlv_t)];
			char *subcmd;
			char *param = NULL;

			if (!qosmgmt->sh) {
				length = snprintf(buffer, sizeof(buffer), "sh not supported");
				buffer[length++] = '\0';
				break;
			}

			subcmd = strtok(cmdstr, " ");
			if (subcmd == NULL) {
				length = snprintf(buffer, sizeof(buffer),
					"No Smarthaul sub command");
				break;
			}

			/* Now only stop/start and linkset state check are supported. In future
			 * users can send algorithmic parameter(s) for run time experimentation.
			 * We don't expect any input param from users at this time.
			 */
			param = strtok(NULL, " ");
			if (param) {
				length = snprintf(buffer, sizeof(buffer), "Params Unsupported");
			} else {
				if (!strncmp(subcmd, "linkset", sizeof("linset"))) {
					/* Return linkset of the active BH link */
					length = sh_linkset_get(qosmgmt, buffer, sizeof(buffer));
				} else if (!strncmp(subcmd, "stop", sizeof("stop"))) {
					length = sh_utils_stop(qosmgmt->sh, buffer, sizeof(buffer));
				} else if (!strncmp(subcmd, "start", sizeof("start"))) {
					length = sh_utils_restart(qosmgmt->sh, buffer,
						sizeof(buffer));
				} else if (!strncmp(subcmd, "dump", sizeof("dump"))) {
					length = sh_utils_dump(qosmgmt->sh, buffer, sizeof(buffer));
				} else if (!strncmp(subcmd, "idls_fcode", sizeof("idls_fcode"))) {
					length = sh_idls_read_fcode(buffer, sizeof(buffer));
				} else if (!strncmp(subcmd, "reload", sizeof("reload"))) {
					qosmgmt_reload_proc(qosmgmt, TRUE);
				} else {
					length = snprintf(buffer, sizeof(buffer),
						"SH command Unsupported");
				}
			}
			buffer[length++] = '\0';
			break;
		}
#endif /* BCM_SMART_HAUL */

		default:
		{
			length = snprintf(buffer, sizeof(buffer), "Incorrect command");
			length++;
			break;
		}
	}

	if (xtlv->id != QM_CMD_CLI_DUMP) {
		ret = sendto(qosmgmt->cli_fd, buffer, length, 0,
			(struct sockaddr *)&clientaddr, clientlen);
		if (ret == length) {
			ret = BCME_OK;
		} else {
			ret = BCME_ERROR;
			goto exit;
		}
	}

	return;
exit:
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("Error code: %d\n", ret);
	}
	return;
}

static int
qosmgmt_eapd_socket_init(qosmgmt_t *qosmgmt)
{
	int reuse = 1;
	struct sockaddr_in sockaddr;
	int event_socket = -1;

	/* open loopback socket to communicate with EAPD */
	memset(&sockaddr, 0, sizeof(sockaddr));
	sockaddr.sin_family = AF_INET;
	sockaddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	sockaddr.sin_port = htons(EAPD_WKSP_QOSMGMT_UDP_SPORT);

	if ((event_socket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
		QOSMGMT_ERROR("Unable to create loopback socket\n");
		return -1;
	}

	if (setsockopt(event_socket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse)) < 0) {
		QOSMGMT_ERROR("Unable to setsockopt to loopback socket %d.\n", event_socket);
		goto exit;
	}

	if (bind(event_socket, (struct sockaddr *)&sockaddr, sizeof(sockaddr)) < 0) {
		QOSMGMT_ERROR("Unable to bind to loopback socket %d\n", event_socket);
		goto exit;
	}

	QOSMGMT_INFO("opened loopback socket %d\n", event_socket);
	return event_socket;

	/* error handling */
exit:
	close(event_socket);
	return -1;
}

static int
qosmgmt_cli_socket_init(qosmgmt_t *qosmgmt)
{
	int reuse = 1;
	struct sockaddr_in sockaddr;
	int cli_socket = -1;

	/* open loopback socket to communicate with cli */
	memset(&sockaddr, 0, sizeof(sockaddr));
	sockaddr.sin_family = AF_INET;
	sockaddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	sockaddr.sin_port = htons(EAPD_WKSP_QOSMGMT_CLI_PORT);

	if ((cli_socket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
		QOSMGMT_ERROR("Unable to create loopback socket\n");
		return -1;
	}

	if (setsockopt(cli_socket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse)) < 0) {
		QOSMGMT_ERROR("Unable to setsockopt to loopback socket %d.\n", cli_socket);
		goto exit;
	}

	if (bind(cli_socket, (struct sockaddr *)&sockaddr, sizeof(sockaddr)) < 0) {
		QOSMGMT_ERROR("Unable to bind to loopback socket %d\n", cli_socket);
		goto exit;
	}

	QOSMGMT_INFO("opened loopback socket %d\n", cli_socket);
	return cli_socket;

	/* error handling */
exit:
	close(cli_socket);
	return -1;
}

static void
qosmgmtd_usage(int argc, char **argv)
{
	printf("%s Usage:\n", ((argc > 1) ? argv[0] : ""));
	printf("Command line options\n");
	printf("-h\n");
}

void
qosmgmt_kernel_error_exit(char *config)
{
		QOSMGMT_ERROR("ERROR: Kernel config \"%s\" not supported\n", config);
		exit(-1);
}

#ifdef SUPPORT_NF_TABLES
void
nftables_init_v1()
{
	SYSTEM_CALL("nft add chain ip ip_mangle wifi-rules &> /dev/null");
	SYSTEM_CALL("nft add chain ip ip_mangle mscs-rules &> /dev/null");
	SYSTEM_CALL("nft add chain ip ip_mangle scs-rules1 &> /dev/null");
	SYSTEM_CALL("nft add chain ip ip_mangle scs-rules2 &> /dev/null");
	SYSTEM_CALL("nft add chain ip ip_mangle scs-rules3 &> /dev/null");
	SYSTEM_CALL("nft add chain ip ip_mangle scs-rules4 &> /dev/null");
	SYSTEM_CALL("nft add chain ip ip_mangle scs-rules5 &> /dev/null");
	SYSTEM_CALL("nft add chain ip ip_mangle scs-rules6 &> /dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle Prerouting counter jump mscs-rules &> /dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle Postrouting counter jump wifi-rules &> /dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle wifi-rules counter jump scs-rules6 &> /dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle wifi-rules scs up-is-set 1 counter return &> "
		"/dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle wifi-rules counter jump scs-rules5 &> /dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle wifi-rules scs up-is-set 1 counter return &> "
		"/dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle wifi-rules counter jump scs-rules4 &> /dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle wifi-rules scs up-is-set 1 counter return &> "
		"/dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle wifi-rules counter jump scs-rules3 &> /dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle wifi-rules scs up-is-set 1 counter return &> "
		"/dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle wifi-rules counter jump scs-rules2 &> /dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle wifi-rules scs up-is-set 1 counter return &> "
		"/dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle wifi-rules counter jump scs-rules1 &> /dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle wifi-rules scs up-is-set 1 counter return &> "
		"/dev/null");
	SYSTEM_CALL("nft add rule ip ip_mangle wifi-rules ct state { related, established } "
		"mscs global counter return &> /dev/null");

	SYSTEM_CALL("nft add chain ip6 ip6_mangle wifi-rules &> /dev/null");
	SYSTEM_CALL("nft add chain ip6 ip6_mangle mscs-rules &> /dev/null");
	SYSTEM_CALL("nft add chain ip6 ip6_mangle scs-rules1 &> /dev/null");
	SYSTEM_CALL("nft add chain ip6 ip6_mangle scs-rules2 &> /dev/null");
	SYSTEM_CALL("nft add chain ip6 ip6_mangle scs-rules3 &> /dev/null");
	SYSTEM_CALL("nft add chain ip6 ip6_mangle scs-rules4 &> /dev/null");
	SYSTEM_CALL("nft add chain ip6 ip6_mangle scs-rules5 &> /dev/null");
	SYSTEM_CALL("nft add chain ip6 ip6_mangle scs-rules6 &> /dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle Prerouting counter jump mscs-rules &> /dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle Postrouting counter jump wifi-rules &> /dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle wifi-rules counter jump scs-rules6 &> /dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle wifi-rules scs up-is-set 1 counter return &> "
		"/dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle wifi-rules counter jump scs-rules5 &> /dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle wifi-rules scs up-is-set 1 counter return &> "
		"/dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle wifi-rules counter jump scs-rules4 &> /dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle wifi-rules scs up-is-set 1 counter return &> "
		"/dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle wifi-rules counter jump scs-rules3 &> /dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle wifi-rules scs up-is-set 1 counter return &> "
		"/dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle wifi-rules counter jump scs-rules2 &> /dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle wifi-rules scs up-is-set 1 counter return &> "
		"/dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle wifi-rules counter jump scs-rules1 &> /dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle wifi-rules scs up-is-set 1 counter return &> "
		"/dev/null");
	SYSTEM_CALL("nft add rule ip6 ip6_mangle wifi-rules ct state { related, established } "
		"mscs global counter return &> /dev/null");
}

void
nftables_deinit_v1()
{
	int handle;
	char command[NFT_CMD_LEN];

	/* IPV4 Delink mscs-rules from Prerouting chain. Then flush and delete mscs-rules */
	handle = nft_get_handle(4, "Prerouting", "mscs-rules");
	snprintf(command, NFT_CMD_LEN,
		"nft delete rule ip ip_mangle Prerouting handle %d &> /dev/null", handle);
	SYSTEM_CALL(command);
	SYSTEM_CALL("nft flush chain ip ip_mangle mscs-rules &> /dev/null");
	SYSTEM_CALL("nft delete chain ip ip_mangle mscs-rules &> /dev/null");

	/* Delink wifi-rules from Postrouting chain. Then flush and delete wifi-rules */
	handle = nft_get_handle(4, "Postrouting", "wifi-rules");
	snprintf(command, NFT_CMD_LEN,
		"nft delete rule ip ip_mangle Postrouting handle %d &> /dev/null", handle);
	SYSTEM_CALL(command);
	SYSTEM_CALL("nft flush chain ip ip_mangle wifi-rules &> /dev/null");
	SYSTEM_CALL("nft delete chain ip ip_mangle wifi-rules &> /dev/null");

	/* Flush and Delete and SCS rules */
	SYSTEM_CALL("nft flush chain ip ip_mangle scs-rules1 &> /dev/null");
	SYSTEM_CALL("nft delete chain ip ip_mangle scs-rules1 &> /dev/null");
	SYSTEM_CALL("nft flush chain ip ip_mangle scs-rules2 &> /dev/null");
	SYSTEM_CALL("nft delete chain ip ip_mangle scs-rules2 &> /dev/null");
	SYSTEM_CALL("nft flush chain ip ip_mangle scs-rules3 &> /dev/null");
	SYSTEM_CALL("nft delete chain ip ip_mangle scs-rules3 &> /dev/null");
	SYSTEM_CALL("nft flush chain ip ip_mangle scs-rules4 &> /dev/null");
	SYSTEM_CALL("nft delete chain ip ip_mangle scs-rules4 &> /dev/null");
	SYSTEM_CALL("nft flush chain ip ip_mangle scs-rules5 &> /dev/null");
	SYSTEM_CALL("nft delete chain ip ip_mangle scs-rules5 &> /dev/null");
	SYSTEM_CALL("nft flush chain ip ip_mangle scs-rules6 &> /dev/null");
	SYSTEM_CALL("nft delete chain ip ip_mangle scs-rules6 &> /dev/null");

	/* IPV6 Delink mscs-rules from Prerouting chain. Then flush and delete mscs-rules */
	handle = nft_get_handle(6, "Prerouting", "mscs-rules");
	snprintf(command, NFT_CMD_LEN,
		"nft delete rule ip6 ip6_mangle Prerouting handle %d &> /dev/null", handle);
	SYSTEM_CALL(command);
	SYSTEM_CALL("nft flush chain ip6 ip6_mangle mscs-rules &> /dev/null");
	SYSTEM_CALL("nft delete chain ip6 ip6_mangle mscs-rules &> /dev/null");

	/* Delink wifi-rules from Postrouting chain. Then flush and delete wifi-rules */
	handle = nft_get_handle(6, "Postrouting", "wifi-rules");
	snprintf(command, NFT_CMD_LEN,
		"nft delete rule ip6 ip6_mangle Postrouting handle %d &> /dev/null", handle);
	SYSTEM_CALL(command);
	SYSTEM_CALL("nft flush chain ip6 ip6_mangle wifi-rules &> /dev/null");
	SYSTEM_CALL("nft delete chain ip6 ip6_mangle wifi-rules &> /dev/null");

	/* Flush and Delete and SCS rules */
	SYSTEM_CALL("nft flush chain ip6 ip6_mangle scs-rules1 &> /dev/null");
	SYSTEM_CALL("nft delete chain ip6 ip6_mangle scs-rules1 &> /dev/null");
	SYSTEM_CALL("nft flush chain ip6 ip6_mangle scs-rules2 &> /dev/null");
	SYSTEM_CALL("nft delete chain ip6 ip6_mangle scs-rules2 &> /dev/null");
	SYSTEM_CALL("nft flush chain ip6 ip6_mangle scs-rules3 &> /dev/null");
	SYSTEM_CALL("nft delete chain ip6 ip6_mangle scs-rules3 &> /dev/null");
	SYSTEM_CALL("nft flush chain ip6 ip6_mangle scs-rules4 &> /dev/null");
	SYSTEM_CALL("nft delete chain ip6 ip6_mangle scs-rules4 &> /dev/null");
	SYSTEM_CALL("nft flush chain ip6 ip6_mangle scs-rules5 &> /dev/null");
	SYSTEM_CALL("nft delete chain ip6 ip6_mangle scs-rules5 &> /dev/null");
	SYSTEM_CALL("nft flush chain ip6 ip6_mangle scs-rules6 &> /dev/null");
	SYSTEM_CALL("nft delete chain ip6 ip6_mangle scs-rules6 &> /dev/null");

}

void
nftables_init_v2()
{
	SYSTEM_CALL("nft add chain bridge br_filter wifi-rules &> /dev/null");
	SYSTEM_CALL("nft add chain bridge br_filter mscs-rules &> /dev/null");
	SYSTEM_CALL("nft add chain bridge br_filter scs-rules1 &> /dev/null");
	SYSTEM_CALL("nft add chain bridge br_filter scs-rules2 &> /dev/null");
	SYSTEM_CALL("nft add chain bridge br_filter scs-rules3 &> /dev/null");
	SYSTEM_CALL("nft add chain bridge br_filter scs-rules4 &> /dev/null");
	SYSTEM_CALL("nft add chain bridge br_filter scs-rules5 &> /dev/null");
	SYSTEM_CALL("nft add chain bridge br_filter scs-rules6 &> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter Prerouting counter jump mscs-rules "
		"&> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter Postrouting counter jump wifi-rules "
		"&> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter wifi-rules counter jump scs-rules6 "
		"&> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter wifi-rules scs up-is-set 1 counter return "
		"&> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter wifi-rules counter jump scs-rules5 "
		"&> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter wifi-rules scs up-is-set 1 counter return "
		"&> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter wifi-rules counter jump scs-rules4 "
		"&> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter wifi-rules scs up-is-set 1 counter return "
		"&> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter wifi-rules counter jump scs-rules3 "
		"&> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter wifi-rules scs up-is-set 1 counter return "
		"&> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter wifi-rules counter jump scs-rules2 "
		"&> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter wifi-rules scs up-is-set 1 counter return "
		"&> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter wifi-rules counter jump scs-rules1 "
		"&> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter wifi-rules scs up-is-set 1 counter return "
		"&> /dev/null");
	SYSTEM_CALL("nft add rule bridge br_filter wifi-rules ct state { related, established } "
		"mscs global counter return &> /dev/null");
}

void
nftables_deinit_v2()
{
	int handle;
	char command[NFT_CMD_LEN];

	/* IPV4 Delink mscs-rules from Prerouting chain. Then flush and delete mscs-rules */
	handle = nft_get_handle(4, "Prerouting", "mscs-rules");
	snprintf(command, NFT_CMD_LEN,
		"nft delete rule bridge br_filter Prerouting handle %d &> /dev/null", handle);
	SYSTEM_CALL(command);
	SYSTEM_CALL("nft flush chain bridge br_filter mscs-rules &> /dev/null");
	SYSTEM_CALL("nft delete chain bridge br_filter mscs-rules &> /dev/null");

	/* Delink wifi-rules from Postrouting chain. Then flush and delete wifi-rules */
	handle = nft_get_handle(4, "Postrouting", "wifi-rules");
	snprintf(command, NFT_CMD_LEN,
		"nft delete rule bridge br_filter Postrouting handle %d &> /dev/null", handle);
	SYSTEM_CALL(command);
	SYSTEM_CALL("nft flush chain bridge br_filter wifi-rules &> /dev/null");
	SYSTEM_CALL("nft delete chain bridge br_filter wifi-rules &> /dev/null");

	/* Flush and Delete and SCS rules */
	SYSTEM_CALL("nft flush chain bridge br_filter scs-rules1 &> /dev/null");
	SYSTEM_CALL("nft delete chain bridge br_filter scs-rules1 &> /dev/null");
	SYSTEM_CALL("nft flush chain bridge br_filter scs-rules2 &> /dev/null");
	SYSTEM_CALL("nft delete chain bridge br_filter scs-rules2 &> /dev/null");
	SYSTEM_CALL("nft flush chain bridge br_filter scs-rules3 &> /dev/null");
	SYSTEM_CALL("nft delete chain bridge br_filter scs-rules3 &> /dev/null");
	SYSTEM_CALL("nft flush chain bridge br_filter scs-rules4 &> /dev/null");
	SYSTEM_CALL("nft delete chain bridge br_filter scs-rules4 &> /dev/null");
	SYSTEM_CALL("nft flush chain bridge br_filter scs-rules5 &> /dev/null");
	SYSTEM_CALL("nft delete chain bridge br_filter scs-rules5 &> /dev/null");
	SYSTEM_CALL("nft flush chain bridge br_filter scs-rules6 &> /dev/null");
	SYSTEM_CALL("nft delete chain bridge br_filter scs-rules6 &> /dev/null");
}
#else
void
iptables_init()
{
	SYSTEM_CALL("iptables -t mangle -N WIFI-RULES &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -N MSCS-RULES &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -N SCS-RULES1 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -N SCS-RULES2 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -N SCS-RULES3 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -N SCS-RULES4 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -N SCS-RULES5 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -N SCS-RULES6 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A PREROUTING -j MSCS-RULES &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A POSTROUTING -j WIFI-RULES &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A WIFI-RULES -j SCS-RULES6 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A WIFI-RULES -j SCS-RULES5 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A WIFI-RULES -j SCS-RULES4 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A WIFI-RULES -j SCS-RULES3 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A WIFI-RULES -j SCS-RULES2 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A WIFI-RULES -j SCS-RULES1 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -A WIFI-RULES -m conntrack --ctstate RELATED,ESTABLISHED"
		" -m mscs --global -j RETURN &> /dev/null");

	SYSTEM_CALL("ip6tables -t mangle -N WIFI-RULES &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -N MSCS-RULES &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -N SCS-RULES1 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -N SCS-RULES2 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -N SCS-RULES3 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -N SCS-RULES4 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -N SCS-RULES5 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -N SCS-RULES6 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A PREROUTING -j MSCS-RULES &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A POSTROUTING -j WIFI-RULES &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A WIFI-RULES -j SCS-RULES6 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A WIFI-RULES -j SCS-RULES5 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A WIFI-RULES -j SCS-RULES4 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A WIFI-RULES -j SCS-RULES3 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A WIFI-RULES -j SCS-RULES2 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A WIFI-RULES -j SCS-RULES1 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -A WIFI-RULES -m conntrack --ctstate RELATED,ESTABLISHED"
		" -m mscs --global -j RETURN &> /dev/null");
}

void
iptables_deinit()
{
	SYSTEM_CALL("iptables -t mangle -D PREROUTING -j MSCS-RULES &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -D POSTROUTING -j WIFI-RULES &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -D WIFI-RULES -j SCS-RULES6 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -D WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -D WIFI-RULES -j SCS-RULES5 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -D WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -D WIFI-RULES -j SCS-RULES4 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -D WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -D WIFI-RULES -j SCS-RULES3 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -D WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -D WIFI-RULES -j SCS-RULES2 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -D WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -D WIFI-RULES -j SCS-RULES1 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -D WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -D WIFI-RULES -m conntrack --ctstate RELATED,ESTABLISHED"
		" -m mscs --global -j RETURN &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -X MSCS-RULES &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -X SCS-RULES1 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -X SCS-RULES2 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -X SCS-RULES3 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -X SCS-RULES4 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -X SCS-RULES5 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -X SCS-RULES6 &> /dev/null");
	SYSTEM_CALL("iptables -t mangle -X WIFI-RULES &> /dev/null");

	SYSTEM_CALL("ip6tables -t mangle -D PREROUTING -j MSCS-RULES &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -D POSTROUTING -j WIFI-RULES &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -D WIFI-RULES -j SCS-RULES6 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -D WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -D WIFI-RULES -j SCS-RULES5 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -D WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -D WIFI-RULES -j SCS-RULES4 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -D WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -D WIFI-RULES -j SCS-RULES3 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -D WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -D WIFI-RULES -j SCS-RULES2 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -D WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -D WIFI-RULES -j SCS-RULES1 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -D WIFI-RULES  -m scs --up-is-set -j RETURN &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -D WIFI-RULES -m conntrack --ctstate RELATED,ESTABLISHED"
		" -m mscs --global -j RETURN &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -X MSCS-RULES &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -X SCS-RULES1 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -X SCS-RULES2 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -X SCS-RULES3 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -X SCS-RULES4 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -X SCS-RULES5 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -X SCS-RULES6 &> /dev/null");
	SYSTEM_CALL("ip6tables -t mangle -X WIFI-RULES &> /dev/null");
}
#endif /* SUPPORT_NF_TABLES */

static bool
qosmgmt_get_mlo_enab(qosmgmt_t *qosmgmt, char *ifname)
{
	int ret = BCME_OK;
	char caps[WLC_IOCTL_MEDLEN];
	char cap[WLC_IOCTL_SMLEN];
	char *next = NULL;
	bool mlo_cap = FALSE;
	bool mlo_enab = FALSE;

	ret = wl_iovar_get(ifname, "cap", (void *)caps, sizeof(caps));
	if (ret != BCME_OK) {
		goto exit;
	}

	foreach(cap, caps, next) {
		if (!strncmp(cap, "mlo", strlen("mlo"))) {
			mlo_cap = TRUE;
			break;
		}
	}

	if (mlo_cap == TRUE) {
		uint8 mybuf[WLC_IOCTL_SMLEN];
		uint8 iov_resp[WLC_IOCTL_MEDLEN];
		uint8 *rem = mybuf;
		uint16 rem_len = sizeof(mybuf);

		bzero(mybuf, sizeof(mybuf));
		bzero(iov_resp, sizeof(iov_resp));

		ret = bcm_pack_xtlv_entry(&rem, &rem_len, WL_MLO_CMD_ENAB,
			BCM_XTLV_HDR_SIZE, NULL, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			goto exit;
		}

		ret = wl_iovar_getbuf(ifname, "mlo", mybuf, WLC_IOCTL_SMLEN,
			iov_resp, WLC_IOCTL_MEDLEN);
		if (ret != BCME_OK) {
			goto exit;
		}

		mlo_enab = *(bool *)iov_resp;
	}

exit:
	return mlo_enab;
}

int
wl_lsa_iovar_setint(char *ifname, char *iovar, char *subcmd, int val)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	uint16 iovlen = 0;
	uint16 cmd_id = 0;

	if (strncmp(iovar, "lsa", strlen("lsa")) != 0) {
		ret = BCME_BADARG;
		goto fail;
	}

	if (strncmp(subcmd, "opt", strlen("opt")) == 0) {
		cmd_id = WL_LSA_CMD_OPT;
	} else {
		ret = BCME_BADARG;
		goto fail;
	}

	iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
	if (iov_buf == NULL) {
		ret = BCME_NOMEM;
		goto fail;
	}
	/* fill header */
	iov_buf->version = WL_LSA_IOV_VERSION;
	iov_buf->id = cmd_id;

	pxtlv = (uint8 *)&iov_buf->data[0];
	buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

	/* validation */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_OPT,
		sizeof(val), (const uint8 *)&val, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}
	iov_buf->len = buflen_start - buflen;
	iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

	ret = wl_iovar_set(ifname, iovar, (void *)iov_buf, iovlen);

fail:
	if (iov_buf) {
		free(iov_buf);
	}

	return ret;
}

static void
qosmgmt_update_wfa_mode(qosmgmt_t *qosmgmt, char *ifname, uint qosmgmt_wfa_mode)
{
	struct wl_msglevel2 msglevel64 = {0};
	int ret = BCME_OK;

	if (qosmgmt_wfa_mode != 1u) {
		return;
	}

	QOSMGMT_INFO("Enabling WFA iovars on iface=%s\n", ifname);

	/* wl -i <ifname> umsched always_admit 1 */
	wl_msched_iovar_setint(ifname, "umsched", "always_admit", 1);

	/* wl -i <ifname> umsched minulusers 1 */
	wl_msched_iovar_setint(ifname, "umsched", "minulusers", 1);

	/* wl -i <ifname> umsched mctl2 0x1 */
	/* do not drain asr bytes from non-asr trigger */
	wl_msched_iovar_setint(ifname, "umsched", "mctl2", 0x1);

	ret = wl_iovar_get(ifname, "msglevel", &msglevel64, sizeof(struct wl_msglevel2));
	if (ret == BCME_OK) {
		/* enable qosmgmt error logs in fw */
		msglevel64.high |= WL_QOSMGMT_VAL;
		wl_iovar_set(ifname, "msglevel", &msglevel64, sizeof(struct wl_msglevel2));
	}

	/* wl -i <ifname> lsa opt 0xf3e */
	wl_lsa_iovar_setint(ifname, "lsa", "opt", 0xf3e);
}

int
qosmgmt_update_iface_cap(qosmgmt_t *qosmgmt, char *ifname)
{
	uint8 idx = INVALID_IDX;
	uint8 sub_idx = INVALID_IDX;
	qosmgmt_iface_info_t *iface_info;
	char map_ifname[IFNAMSIZ];
	int ret;

	bzero(map_ifname, sizeof(map_ifname));
	sscanf(ifname, "wl%hhd.%hhd", &idx, &sub_idx);

	if (idx >= WL_MAXRADIOS) {
		QOSMGMT_ERROR("Can't find index in ifname:%s\n", ifname);
		return BCME_ERROR;
	}
	if (sub_idx >= WL_MAXBSSCFG) {
		sub_idx = 0;
	}

	iface_info = &(qosmgmt->iface_info_list[(idx * WL_MAXBSSCFG) + sub_idx]);

	iface_info->enable_flag = qosmgmt_get_enable_flag(ifname); /* QoS management features */

#ifndef SUPPORT_NF_TABLES
	if (qosmgmt->iptables_mscs_support == FALSE) {
		/* iptables application don't have MSCS support
		 * removing MSCS and SCS capability from enab flag
		 */
		 iface_info->enable_flag &= ~(WL_QOSMGMT_MSCS);
		 iface_info->enable_flag &= ~(WL_QOSMGMT_SCS);
		 iface_info->enable_flag &= ~(WL_QOSMGMT_ASR_AUTO_MSCS);
		 iface_info->enable_flag &= ~(WL_QOSMGMT_MSCS_AUTO);
		 iface_info->enable_flag &= ~(WL_QOSMGMT_SCS_TRAFFIC_DESC);
	}
#endif /* SUPPORT_NF_TABLES */

	iface_info->mlo_enable = qosmgmt_get_mlo_enab(qosmgmt, ifname);

	if (iface_info->mlo_enable)  {
		ret = qosmgmt_get_mlo_map_ifname(qosmgmt, ifname, map_ifname);
		if (ret == BCME_OK) {
			strlcpy(iface_info->ifname, map_ifname, sizeof(iface_info->ifname));
		} else {
			QOSMGMT_INFO("Failed to get MLO map_ifname for IF: %s error code: %d\n",
				ifname, ret);
			return ret;
		}
	} else {
		/* Non MLO interface */
		strlcpy(iface_info->ifname, ifname, sizeof(iface_info->ifname));
	}

	QOSMGMT_INFO("Updating interface cap on ifname:%s, map:%s, cap:0x%04x, mlo:%d\n",
		ifname, iface_info->ifname, iface_info->enable_flag, iface_info->mlo_enable);

	return BCME_OK;
}

qosmgmt_iface_info_t *
qosmgmt_get_iface_info(qosmgmt_t *qosmgmt, char *ifname)
{
	uint8 idx = INVALID_IDX;
	uint8 sub_idx = INVALID_IDX;

	sscanf(ifname, "wl%hhd.%hhd", &idx, &sub_idx);

	if (idx >= WL_MAXRADIOS) {
		QOSMGMT_ERROR("Can't find index in ifname:%s\n", ifname);
		return NULL;
	}
	if (sub_idx >= WL_MAXBSSCFG) {
		sub_idx = 0;
	}

	return &(qosmgmt->iface_info_list[(idx * WL_MAXBSSCFG) + sub_idx]);
}

uint32
qosmgmt_get_iface_enable(qosmgmt_t *qosmgmt, char *ifname)
{
	qosmgmt_iface_info_t *iface_info;

	/* return full capability for remote interface */
	if (!strncmp(ifname, REMOTE_IFNAME, strlen(REMOTE_IFNAME)) ||
		!strncmp(ifname, "wds", WDS_IF_PREFIX_LEN)) {
		return UINT32_MAX;
	}

	iface_info = qosmgmt_get_iface_info(qosmgmt, ifname);
	if (iface_info == NULL) {
		QOSMGMT_ERROR("Invalid interface info \"%s\"\n", ifname);
		return 0;
	}

	return iface_info->enable_flag;
}

bool
qosmgmt_get_iface_mlo_enab(qosmgmt_t *qosmgmt, char *ifname)
{
	qosmgmt_iface_info_t *iface_info;

	/* return FALSE for remote interface */
	if (!strncmp(ifname, REMOTE_IFNAME, strlen(REMOTE_IFNAME)) ||
		!strncmp(ifname, "wds", WDS_IF_PREFIX_LEN)) {
		return FALSE;
	}

	iface_info = qosmgmt_get_iface_info(qosmgmt, ifname);
	if (iface_info == NULL) {
		QOSMGMT_ERROR("Invalid interface info \"%s\"\n", ifname);
		return FALSE;
	}

	return iface_info->mlo_enable;
}

void
qosmgmt_update_iflist(qosmgmt_t *qosmgmt)
{
	char ifname[IFNAMSIZ], *next;
	int if_count = 0;

	qosmgmt_get_iflist(qosmgmt->if_list, sizeof(qosmgmt->if_list));
	foreach(ifname, qosmgmt->if_list, next) {
		if_count++;
		QOSMGMT_INFO("Get cap IF: %s\n", ifname);
		qosmgmt_update_iface_cap(qosmgmt, ifname);
	}
	QOSMGMT_INFO("Number of wlX.Y interfaces: %d\n", if_count);
}

void
qosmgmt_dump_iface_info(qosmgmt_t *qosmgmt, struct bcmstrbuf *strbuf)
{
	char buffer[IFNAMSIZ * WL_MAXRADIOS * WL_MAXBSSCFG];
	char ifname[IFNAMSIZ], *next;
	qosmgmt_iface_info_t *iface_info;

	qm_bprintf(strbuf, "All interfaces' remote client flowring exp: %d\n",
		qosmgmt->flowring_exp_enb);
	qosmgmt_get_iflist(buffer, sizeof(buffer));

	foreach(ifname, buffer, next) {
		iface_info = qosmgmt_get_iface_info(qosmgmt, ifname);
		if (iface_info == NULL) {
			continue;
		}

		qm_bprintf(strbuf, "Interface cap on \"%s\" cap:0x%04x, mlo:%d, wfa_mode:%d\n",
			ifname, iface_info->enable_flag, iface_info->mlo_enable, wfa_mode);
	}

	qm_bprintf(strbuf, "MSCS disallowed list : %s\n", qosmgmt->mscs_disallowed_list);
	qm_bprintf(strbuf, "SCS disallowed list : %s\n", qosmgmt->scs_disallowed_list);
}

void
qosmgmt_dump(struct bcmstrbuf *strbuf)
{
	qosmgmt_t *qosmgmt = &g_qosmgmt;

	qm_bprintf(strbuf, "Kernel module \"%s\" module:%c pre-loaded:%c active:%c\n",
		kernel_module, netfilter_mod_available ? 'Y' : 'N',
		netfilter_pre_loaded ? 'Y' : 'N', netfilter_active ? 'Y' : 'N');

	qosmgmt_dump_iface_info(qosmgmt, strbuf);

	qosmgmt_sta_entries_dump(strbuf);

#ifdef BCM_QOSMGMT_R2
	qosmgmt_policy_dump_entries(strbuf);
#endif /* BCM_QOSMGMT_R2 */

	qosmgmt_dump_entries(strbuf);
}

static void
qosmgmt_signal_dump()
{
	qosmgmt_dump(NULL);
}

#if defined(BCM_QOSMGMT_MULTIAP) && defined(BCM_QOSMGMT_R2)
static int
qosmgmt_mesh_init(qosmgmt_t *qosmgmt)
{
	char *value;
	qosmgmt->multiap_mode = 0;

	value = nvram_safe_get("multiap_mode");
	if (value[0] == '\0') {
		QOSMGMT_ERROR("Mesh not enabled\n");
		return BCME_DISABLED;
	}
	qosmgmt->multiap_mode = strtoul(value, NULL, 0);

	if (!IS_MESH(qosmgmt->multiap_mode)) {
		/* Not in mesh mode. Reset multiap_mode, in case there is an invalid value
		 * like 1 which means controller only.
		 */
		qosmgmt->multiap_mode = 0;
		return BCME_DISABLED;
	}

	value = nvram_safe_get("appeventd_enable");
	if ((strlen(value) > 0) && (strtoul(value, NULL, 0) == 0)) {
		QOSMGMT_ERROR("ERROR: appeventd not enabled. "
			"QoSMgmt + Mesh features will break!!!\n");
		qosmgmt->multiap_mode = 0;
		return BCME_DISABLED;
	}
	value = nvram_safe_get("flowring_exp");
	if ((strlen(value) > 0) && (strtoul(value, NULL, 0) == 0)) {
		QOSMGMT_INFO("Flowring expansion is disabled\n");
		qosmgmt->flowring_exp_enb = FALSE;
	} else {
		/* get per radio flow ring expansion capability info then enab/disable feature */
		int i, ret;
		char ifname[IFNAMSIZ];
		char caps[WLC_IOCTL_MEDLEN];
		char cap[WLC_IOCTL_SMLEN];
		char *next = NULL;
		bool fr_exp_available = FALSE;

		for (i = 0; i < WL_MAXRADIOS; i++) {
			qosmgmt->flowring_exp_cap[i] = FALSE;
			snprintf(ifname, sizeof(ifname), "wl%d", i);
			if (!wl_probe(ifname)) {
				bzero(caps, sizeof(caps));
				ret = wl_iovar_get(ifname, "cap", (void *)caps, sizeof(caps));
				if (ret != BCME_OK) {
					QOSMGMT_ERROR("Error: Can't get cap of wl%d\n", i);
					return ret;
				}
				foreach(cap, caps, next) {
					if (!strncmp(cap, "fr_exp", strlen("fr_exp"))) {
						qosmgmt->flowring_exp_cap[i] = TRUE;
						fr_exp_available = TRUE;
						break;
					}
				}
			}
		}

		/* If one of the radio is FRE capable, enable feature support */
		if (fr_exp_available) {
			qosmgmt->flowring_exp_enb = TRUE;
		} else {
			qosmgmt->flowring_exp_enb = FALSE;
		}
	}
	return BCME_OK;
}
#endif /* BCM_QOSMGMT_MULTIAP && BCM_QOSMGMT_R2 */

bool
qosmgmt_command_valid(char *cmd)
{
	char command[SYS_CMD_LEN];
	int ret;

	snprintf(command, SYS_CMD_LEN, "which %s &> /dev/null", cmd);
	ret = system(command);

	if (ret != 0) {
		QOSMGMT_ERROR("Err: cmd:%s is not available (err:%d)\n", cmd, ret);
	}

	return (ret == 0);
}

bool
qosmgmt_directory_valid(char *folder)
{
	char command[SYS_CMD_LEN];
	int ret;

	snprintf(command, SYS_CMD_LEN, "[ -d %s ]", folder);
	ret = system(command);

	if (ret != 0) {
		QOSMGMT_ERROR("Err: folder:%s doesn't exist (err:%d)\n", folder, ret);
	}

	return (ret == 0);
}

bool
qosmgmt_char_file_valid(char *file)
{
	char command[SYS_CMD_LEN];
	int ret;

	snprintf(command, SYS_CMD_LEN, "[ -c %s ]", file);
	ret = system(command);

	if (ret != 0) {
		QOSMGMT_ERROR("Err: file:%s doesn't exist (err:%d)\n", file, ret);
	}

	return (ret == 0);
}

bool
qosmgmt_module_loaded(char *module)
{
	char command[SYS_CMD_LEN];
	int ret;

	snprintf(command, SYS_CMD_LEN, "cat /proc/modules | grep ^%s &> /dev/null", module);
	ret = system(command);

	return (ret == 0);
}

static bool
qosmgmt_check_fcache_upgrade(char *config, char *module)
{
	char command[SYS_CMD_LEN];
	int ret = 0;
	bool module_pre_loaded = FALSE;

	if (!strncmp(module, KERNEL_MODULE_V2, strlen(KERNEL_MODULE_V2))) {
		/* Check whether kernel module is already loaded */
		if ((netfilter_mod_available == TRUE) &&
			qosmgmt_module_loaded(module)) {
			module_pre_loaded = TRUE;
		}

		if (netfilter_mod_available && (module_pre_loaded == FALSE)) {
			snprintf(command, SYS_CMD_LEN, "modprobe %s &> /dev/null", module);
			SYSTEM_CALL(command);
		}

		if (COMMAND_VALID("fc")) {
			snprintf(command, SYS_CMD_LEN,
				"fc status | grep \"Acceleration Mode: <L3>\" &> /dev/null");
			ret = system(command);
		}

		if (netfilter_mod_available && (module_pre_loaded == FALSE)) {
			snprintf(command, SYS_CMD_LEN, "rmmod %s &> /dev/null", module);
			SYSTEM_CALL(command);
		}
	}

	return (ret == 0);
}

static bool
qosmgmt_check_kernel_config(char *config, char *module)
{
	char command[SYS_CMD_LEN];
	bool ret = TRUE;
	FILE *fp;
	size_t read;
	char buf = '\0';

	snprintf(command, SYS_CMD_LEN, "gunzip -c /proc/config.gz | "
		"grep \"%s=\" | grep -o \"[m|y]\"", config);

	fp = popen(command, "r");
	if (fp == NULL) {
		qosmgmt_kernel_error_exit(config);
		return FALSE;
	}

	/* Read the config file into the buffer */
	read = fread(&buf, 1, sizeof(buf), fp);
	if (read > 0) {
		QOSMGMT_INFO("Kernel config %s=%c\n", config, buf);

		if (buf == 'm') {
			/* Check if kernel module exists in the filesystem. If not exit. */
			snprintf(command, SYS_CMD_LEN, "find \"/lib/modules/$(uname -r)/\" -name "
				"\"%s\" &> /dev/null", module);

			if (system(command)) {
				qosmgmt_kernel_error_exit(module);
				ret = FALSE;
				goto done;
			}
			netfilter_mod_available = TRUE;
		} else if (buf == 'y') {
			QOSMGMT_INFO("Kernel config is built in\n");
			netfilter_mod_available = FALSE;
		} else {
			ret = FALSE;
		}
	} else {
		ret = FALSE;
	}

	if (ret == TRUE) {
		ret = qosmgmt_check_fcache_upgrade(config, module);
	}

done:
	pclose(fp);
	return ret;
}

bool
qosmgmt_update_kernel_module()
{
	bool ret = TRUE;

#ifdef SUPPORT_NF_TABLES
	if (qosmgmt_check_kernel_config("CONFIG_NF_CONNTRACK_BRIDGE", KERNEL_MODULE_V2)) {
		/* update kernal module */
		memcpy_s(kernel_module, sizeof(kernel_module),
			KERNEL_MODULE_V2, strlen(KERNEL_MODULE_V2));
	} else
#endif /* SUPPORT_NF_TABLES */
	if (qosmgmt_check_kernel_config("CONFIG_BRIDGE_NETFILTER", KERNEL_MODULE_V1)) {
		/* update kernal module */
		memcpy_s(kernel_module, sizeof(kernel_module),
			KERNEL_MODULE_V1, strlen(KERNEL_MODULE_V1));
	} else {
		memcpy_s(kernel_module, sizeof(kernel_module),
			"netfilter_not_found", strlen("netfilter_not_found"));
		ret = FALSE;
	}

	return ret;
}

#ifndef SUPPORT_NF_TABLES
bool
qosmgmt_cmd_valid(char *cmd, char *grep)
{
	char command[SYS_CMD_LEN];
	int ret, l = 0;

	l = snprintf(command, SYS_CMD_LEN, "%s 2> /dev/null", cmd);
	if (grep) {
		snprintf(command + l, SYS_CMD_LEN, " | grep \"%s\"", grep);
	}
	ret = system(command);

	if (ret != 0) {
		QOSMGMT_ERROR("Err: cmd:%s is not available (err:%d)\n", command, ret);
	}

	return (ret == 0);
}
#endif /* SUPPORT_NF_TABLES */

int
main(int argc, char **argv)
{
	qosmgmt_t *qosmgmt = &g_qosmgmt;
	char *nvram_val;
	int c;
	char buffer[IFNAMSIZ * WL_MAXRADIOS * WL_MAXBSSCFG];
	char ifname[IFNAMSIZ], *next;
	bool daemonize = TRUE;
	uint32 enable_flag;
	int ret = BCME_OK;
	BCM_USCHED_STATUS status = 0;
	int fdbits = 0;
#ifdef BCM_QOSMGMT_MULTIAP
	qm_rsb_update_t	*rsb_update;
	int port_no = -1;
#endif /* BCM_QOSMGMT_MULTIAP */
	int if_count;

	BCM_USCHED_SETFDMASK(fdbits, BCM_USCHED_MASK_READFD);

	while ((c = getopt(argc, argv, "fFhH")) != -1) {
		switch (c) {
			case 'h':
			case 'H':
				qosmgmtd_usage(argc, argv);
				exit(0);
			case 'f':
			case 'F':
				daemonize = FALSE;
				QOSMGMT_INFO("Foreground\n");
				break;
			default:
				QOSMGMT_ERROR("Unknown option: %c\n", optopt);
				qosmgmtd_usage(argc, argv);
				exit(0);
		}
	}

	/* get message level from nvram */
	if ((nvram_val = nvram_get("qosmgmt_msglevel"))) {
		qosmgmt_debug_level = (uint)strtoul(nvram_val, NULL, 0);
		/* restore default debug level */
		qosmgmt_debug_level |= QOSMGMT_DEFAULT_LEVEL;
		QOSMGMT_INFO("Qosmgmtd: Debug level %x\n", qosmgmt_debug_level);
	}

	if (!qosmgmt_get_mscs_disallowed_list(qosmgmt))
		goto exit;

#ifdef BCM_QOSMGMT_R2
	if (!qosmgmt_get_scs_disallowed_list(qosmgmt))
		goto exit;
#endif /* BCM_QOSMGMT_R2 */

	nvram_val = nvram_safe_get("qosmgmt_wfa_mode");
	if (nvram_val[0] != '\0') {
		wfa_mode = (uint)strtoul(nvram_val, NULL, 0);
		QOSMGMT_INFO("WFA mode : %d\n", wfa_mode);
	}

	if (qosmgmt_update_kernel_module() == FALSE) {
		qosmgmt_kernel_error_exit("");
	}

	/* Check whether kernel module is already loaded */
	if ((netfilter_mod_available == TRUE) &&
		qosmgmt_module_loaded(kernel_module)) {
		netfilter_pre_loaded = TRUE;
	}
	QOSMGMT_INFO("%s is %s\n", kernel_module,
		(netfilter_mod_available == TRUE) ?
		((netfilter_pre_loaded == TRUE) ?
		"module and pre-loaded" : "module and not loaded") :
		"builtin");

	if (daemonize) {
		if (daemon(1, 1) == -1) {
			perror("err from daemonize.\n");
			exit(errno);
		}
		/* Provide necessary info to debug_monitor for service restart */
		dm_register_app_restart_info(getpid(), argc, argv, NULL);
	}

	/* Enable signal handlers */
	signal(SIGTERM, qosmgmt_signal_hdlr);
	signal(SIGINT, qosmgmt_signal_hdlr);
	signal(SIGSEGV, qosmgmt_signal_hdlr);
	signal(SIGABRT, qosmgmt_signal_hdlr);
	signal(SIGUSR1, qosmgmt_signal_dump);
	signal(SIGUSR2, qosmgmt_cli);

	qosmgmt->eapd_fd = -1;
	qosmgmt->mesh_fd = -1;
	qosmgmt->mesh_ipc_fd = -1;
	qosmgmt->appevent_fd = -1;
	qosmgmt->cli_fd = -1;

	qosmgmt->usched_hdl = bcm_usched_init();
	qosmgmt->multiap_mode = 0;
#if defined(BCM_QOSMGMT_MULTIAP) && defined(BCM_QOSMGMT_R2)
	ret = qosmgmt_mesh_init(qosmgmt);
#endif /* defined(BCM_QOSMGMT_MULTIAP) && defined(BCM_QOSMGMT_R2) */

	/* UDP socket for eapd messages */
	if ((qosmgmt->eapd_fd = qosmgmt_eapd_socket_init(qosmgmt)) < 0) {
		QOSMGMT_ERROR("Err: fail to init socket\n");
		goto exit;
	}

#ifdef BCM_QOSMGMT_MULTIAP
	if (IS_MESH(qosmgmt->multiap_mode)) {

		/* TCP socket for HLE mesh messages */
		port_no = EAPD_WKSP_HLD_QMD_PORT;
		if ((qosmgmt->mesh_fd = qosmgmt_mesh_socket_init(qosmgmt, port_no)) < 0) {
			QOSMGMT_ERROR("Err: fail to init "
				"Mesh socket with port_no=%d\n", port_no);
			goto exit;
		}
		/* TCP socket for IPC mesh messages */
		port_no = EAPD_WKSP_QMD_IPC_FM_WBD_PORT;
		if ((qosmgmt->mesh_ipc_fd = qosmgmt_mesh_socket_init(qosmgmt, port_no)) < 0) {
			QOSMGMT_ERROR("Err: fail to init "
				"Mesh IPC socket with port_no=%d\n", port_no);
			goto exit;
		}
		if ((qosmgmt->appevent_fd = qosmgmt_appevent_socket_init(qosmgmt)) < 0) {
			QOSMGMT_ERROR("Err: fail to init "
				"Appevent socket with port_no=%d\n", APPS_EVENT_UDP_PORT);
			goto exit;
		}
	}
#endif /* BCM_QOSMGMT_MULTIAP */

	if (COMMAND_VALID("fc") == FALSE) {
		QOSMGMT_ERROR("WARN: No interface with dataplane acceleration "
			"(flowcache or other) was detected\n");
		if (DIRECTORY_VALID("/proc/driver/fpi_blog")) {
			QOSMGMT_ERROR("WARN: Supporting Qos by adding WAR to "
				"flush all FPI flows\n");
		} else if (DIRECTORY_VALID("/proc/driver/flowmgr")) {
			QOSMGMT_ERROR("WARN: Supporting Qos by flowmgr\n");
		} else {
			QOSMGMT_ERROR("Err: No interface with dataplane "
				"acceleration is detected\n");
		}
	}

	/* UDP socket for cli */
	if ((qosmgmt->cli_fd = qosmgmt_cli_socket_init(qosmgmt)) < 0) {
		QOSMGMT_ERROR("Err: fail to init socket\n");
		goto exit;
	}

	bzero(&qm_sta_list, sizeof(qm_sta_info_list_t));

	g_qosmgmt.timeout = QOSMGMT_AF_TIMEOUT;
	g_qosmgmt.maxretry = QOSMGMT_AF_MAXRETRY;
	g_qosmgmt.rsb_update = NULL;

#ifndef SUPPORT_NF_TABLES
	qosmgmt->iptables_mscs_support =
		qosmgmt_cmd_valid("iptables -m mscs -h", "up-bitmap");
#endif /* SUPPORT_NF_TABLES */

	qosmgmt_get_iflist(buffer, sizeof(buffer));

	if_count = 0;
	foreach(ifname, buffer, next) {
		if_count++;
		QOSMGMT_INFO("Get cap and apply functionalities on IF: %s\n", ifname);
#ifdef RESTORE_STA_MSCS
		QOSMGMT_INFO("Restoring iptables for iface=%s\n", ifname);
		qosmgmt_restore_mscs_ie(qosmgmt, ifname);
#endif /* RESTORE_STA_MSCS */

		/* check and update iovars required for wfa tests */
		qosmgmt_update_wfa_mode(qosmgmt, ifname, wfa_mode);

		qosmgmt_update_iface_cap(qosmgmt, ifname);

		enable_flag = qosmgmt_get_iface_enable(qosmgmt, ifname);
		if (ASR_ENAB(enable_flag)) {
			/* Add ASR IE */
			qosmgmt_asr_ie(ifname, TRUE);
		}

#ifdef BCM_QOSMGMT_R2
		/* Update DSCP Policy, SCS QOS descrition cap in vndr ie */
		ret = qosmgmt_update_vndr_cap_ie(qosmgmt, ifname, TRUE);
		if (ret != BCME_OK) {
			QOSMGMT_ERROR("Fatal Error ret:%d\n", ret);
			qosmgmt_clear_state();
			goto done;
		}

		if (DSCP_POLICY_ENAB(enable_flag)) {
			qosmgmt_policy_update_entries(qosmgmt, ifname);
			qosmgmt_policy_restore_sta_cap(qosmgmt, ifname);
		}
#endif /* BCM_QOSMGMT_R2 */
	}

	QOSMGMT_INFO("Number of wlX.Y interfaces: %d\n", if_count);
	ret = sh_utils_init(qosmgmt, buffer, FALSE);
	if (ret != BCME_OK) {
		QOSMGMT_DEBUG("Smart haul init failed. Error: %d. Disable SH\n", ret);
		/* move on */
	}

	status = bcm_usched_add_fd_schedule(qosmgmt->usched_hdl,
			qosmgmt->eapd_fd,
			fdbits,
			process_eapd_sock,
			(void *)qosmgmt);

	if (status != BCM_USCHEDE_OK) {
		QOSMGMT_ERROR("Failed to add FD[%d]. Error : %s\n", qosmgmt->eapd_fd,
			bcm_usched_strerror(status));
		goto exit;
	}

#ifdef BCM_QOSMGMT_MULTIAP
	if (IS_MESH(qosmgmt->multiap_mode)) {
		qosmgmt_get_iflist(qosmgmt->if_list, sizeof(qosmgmt->if_list));
		if (qosmgmt_get_bh_ifname(qosmgmt)) {
			QOSMGMT_INFO("BH AP ifname non-MLO/MAP: %s, AAP[0]: %s AAP[1]: %s\n",
				qosmgmt->bh_ifname[0], qosmgmt->bh_ifname[1],
				qosmgmt->bh_ifname[2]);
		} else {
			QOSMGMT_INFO("BH AP IF is not available at init time.\n");
		}
		status = bcm_usched_add_fd_schedule(qosmgmt->usched_hdl,
				qosmgmt->mesh_fd,
				fdbits,
				process_mesh_sock,
				qosmgmt);
		if (status != BCM_USCHEDE_OK) {
			QOSMGMT_ERROR("Failed to add FD[%d]. Error : %s\n", qosmgmt->mesh_fd,
				bcm_usched_strerror(status));
			goto exit;
		}

		status = bcm_usched_add_fd_schedule(qosmgmt->usched_hdl,
				qosmgmt->mesh_ipc_fd,
				fdbits,
				process_mesh_ipc_sock,
				qosmgmt);
		if (status != BCM_USCHEDE_OK) {
			QOSMGMT_ERROR("Failed to add FD[%d]. Error : %s\n", qosmgmt->mesh_ipc_fd,
				bcm_usched_strerror(status));
			goto exit;
		}

		status = bcm_usched_add_fd_schedule(qosmgmt->usched_hdl,
				qosmgmt->appevent_fd,
				fdbits,
				process_appevent_sock,
				(void *)qosmgmt);
		if (status != BCM_USCHEDE_OK) {
			QOSMGMT_ERROR("Failed to add FD[%d]. Error : %s\n",
				qosmgmt->appevent_fd, bcm_usched_strerror(status));
			goto exit;
		}
	}
#endif /* BCM_QOSMGMT_MULTIAP */

	status = bcm_usched_add_fd_schedule(qosmgmt->usched_hdl,
			qosmgmt->cli_fd,
			fdbits,
			process_cli_sock,
			qosmgmt);

	if (status != BCM_USCHEDE_OK) {
		QOSMGMT_ERROR("Failed to add FD[%d]. Error : %s\n", qosmgmt->cli_fd,
			bcm_usched_strerror(status));
		goto exit;
	}

	status = bcm_usched_run(qosmgmt->usched_hdl);
	if (status != BCM_USCHEDE_OK) {
		QOSMGMT_ERROR("Return Code %d and Message : %s\n", status,
			bcm_usched_strerror(status));
		qosmgmt_clear_state();
		if (g_qosmgmt.usched_hdl) {
			bcm_usched_stop(g_qosmgmt.usched_hdl);
			bcm_usched_deinit(g_qosmgmt.usched_hdl);
		}
	}

#ifdef BCM_QOSMGMT_R2
done:
#endif /* BCM_QOSMGMT_R2 */

exit:
	if (qosmgmt->usched_hdl) {
		bcm_usched_stop(qosmgmt->usched_hdl);
		bcm_usched_deinit(qosmgmt->usched_hdl);
	}
	if (qosmgmt->eapd_fd >= 0) {
		close(qosmgmt->eapd_fd);
		qosmgmt->eapd_fd = -1;
	}
	if (qosmgmt->mesh_fd >= 0) {
		close(qosmgmt->mesh_fd);
		qosmgmt->mesh_fd = -1;
	}
	if (qosmgmt->mesh_ipc_fd >= 0) {
		close(qosmgmt->mesh_ipc_fd);
		qosmgmt->mesh_ipc_fd = -1;
	}
	if (qosmgmt->appevent_fd >= 0) {
		close(qosmgmt->appevent_fd);
		qosmgmt->appevent_fd = -1;
	}
	if (qosmgmt->cli_fd >= 0) {
		close(qosmgmt->cli_fd);
		qosmgmt->cli_fd = -1;
	}
	if (qosmgmt->sh) {
		sh_utils_deinit(qosmgmt->sh);
	}
	if (qosmgmt->mscs_disallowed_list) {
		free(qosmgmt->mscs_disallowed_list);
		qosmgmt->mscs_disallowed_list = NULL;
	}
	if (qosmgmt->scs_disallowed_list) {
		free(qosmgmt->scs_disallowed_list);
		qosmgmt->scs_disallowed_list = NULL;
	}
#ifdef BCM_QOSMGMT_MULTIAP
	rsb_update = qosmgmt->rsb_update;
	while (rsb_update) {
		qosmgmt->rsb_update = rsb_update->next;
		free(rsb_update);
		rsb_update = qosmgmt->rsb_update;
	}
#endif /* BCM_QOSMGMT_MULTIAP */
	return errno;
}

#ifdef QM_LOG_FILE
#include <stdarg.h>
const char *qm_log_file_name;
void
qm_log_printf(const char *fmt, ...)
{
	va_list args;

	/* do nothing if logfile name is not set */
	if (!qm_log_file_name) {
		return;
	}

	FILE *file = fopen(qm_log_file_name, "a");
	if (!file) {
		printf("Failed to open %s\n", qm_log_file_name);
		return;
	}

	va_start(args, fmt);
	vfprintf(file, fmt, args);
	va_end(args);
	fclose(file);
}
#endif /* QM_LOG_FILE */
