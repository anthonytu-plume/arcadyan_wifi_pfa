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
#include "qm_utils.h"
#include "qm_main.h"
#include "qm_qosmap.h"
#include "qm_cli.h"
#include "qm_dscp.h"
#include "qm_mscs.h"
#include "qm_scs.h"
#include "qm_dar.h"
#include "qosmap_utils.h"
#include "qm_mlo_sh_utils.h"

static void
qosmgmt_reload_qosmapie_iov(qosmgmt_t *qosmgmt, char *ifname, char *str, char *tmp)
{
	uint8 mybuf[256];
	uint16 mybuf_size = 0;
	int ret;
	qosmgmt_iface_info_t *iface_info;

	iface_info = qosmgmt_get_iface_info(qosmgmt, ifname);
	if (iface_info == NULL) {
		return;
	}

	if (!QOSMAP_ENAB(iface_info->enable_flag)) {
		return;
	}

	if (strlen(str) > MAX_QOSMAPIE_STRLEN) {
		printf("error: invalid qosmapie entry (%s:%s)\n", tmp, str);
		return;
	}

	/* Create qosmapie IOVAR Buffer from qosmapie NVRAM String Value */
	qosmapie_create_iovbuf_from_nvram(str, mybuf, &mybuf_size);
	QM_IOVAR_XTLV_SET(ifname, "qosmgmt", mybuf, mybuf_size,
			WL_QOSMGMT_IOV_VERSION,	WL_QOSMGMT_CMD_QOSMAP_IE,
			WL_QOSMGMT_XTLV_QOSMAP_IE, BCM_XTLV_OPTION_ALIGN32);
}

static void
qosmgmt_reload_qosmap_terminate(qosmgmt_t *qosmgmt, char *ifname)
{
	char tmp[100], *str;

	/* get the default value and update nvram */
	str = nvram_default_get(strcat_r_s(ifname, "_qosmapie", tmp, sizeof(tmp)));
	qosmgmt_reload_qosmapie_iov(qosmgmt, ifname, str, tmp);
}

#ifdef BCM_QOSMGMT_R2
static void
qosmgmt_reload_dscp_terminate(qosmgmt_t *qosmgmt)
{
	int i;
	qm_sta_entry_ll_t *sta_ll;
	qm_sta_entry_t *sta_e;

	for (i = 0; i < QM_HASH_TABLE_SIZE; i++) {
		sta_ll = qm_sta_list.hash_table[i];
		while (sta_ll != NULL) {
			sta_e = sta_ll->sta_e;
			if (!DSCP_POLICY_ENAB(sta_e->sta_cap)) {
				sta_ll = sta_ll->next;
				continue;
			}
			qosmgmt_policy_send_request(qosmgmt, sta_e, qosmgmt->policy_dialog_token,
				FALSE, TRUE, FALSE, NULL, 0);
			qosmgmt_policy_del_all(sta_e);
			sta_e->sta_cap &= ~WL_QOSMGMT_DSCP_POLICY;

			/* Free station entry if sta_cap is zero */
			sta_ll = qosmgmt_free_sta_entry(sta_ll->ea.octet);
		}
	}
}
#endif /* BCM_QOSMGMT_R2 */

static void
qosmgmt_reload_mscs_stas_terminate(qosmgmt_t *qosmgmt)
{
	int i;
	qm_sta_entry_ll_t *sta_ll;
	qm_sta_entry_t *sta_e;

	for (i = 0; i < QM_HASH_TABLE_SIZE; i++) {
		sta_ll = qm_sta_list.hash_table[i];
		while (sta_ll != NULL) {
			sta_e = sta_ll->sta_e;
			if (MSCS_ENAB(sta_e->sta_cap)) {
				qosmgmt_process_mscs_terminate(qosmgmt,
					sta_e->ifname, sta_e->ea.octet);
			}
			/* Free station entry if sta_cap is zero */
			sta_ll = qosmgmt_free_sta_entry(sta_ll->ea.octet);
		}
	}
}

static void
qosmgmt_reload_scs_stas_terminate(qosmgmt_t *qosmgmt)
{
	int i;
	qm_sta_entry_ll_t *sta_ll;
	qm_sta_entry_t *sta_e;
	actframe_entry_t *af_entry;

	for (i = 0; i < QM_HASH_TABLE_SIZE; i++) {
		sta_ll = qm_sta_list.hash_table[i];
		while (sta_ll != NULL) {
			sta_e = sta_ll->sta_e;
			if (SCS_ENAB(sta_e->sta_cap)) {
				af_entry = qosmgmt_scs_terminate(qosmgmt, sta_e->ea);
				if (af_entry != NULL) {
					/* simulate action frame trasmit success */
					qosmgmt_scs_act_done(qosmgmt, af_entry, TRUE, FALSE);
				}
			}
			/* Free station entry if sta_cap is zero */
			sta_ll = qosmgmt_free_sta_entry(sta_ll->ea.octet);
		}
	}
}

#ifdef BCM_QOSMGMT_R4
static void
qosmgmt_reload_dar_terminate(qosmgmt_t *qosmgmt)
{
	int i;
	qm_sta_entry_ll_t *sta_ll;
	qm_sta_entry_t *sta_e;
	struct ether_addr da;

	for (i = 0; i < QM_HASH_TABLE_SIZE; i++) {
		/* DAR termination can free sta_e (or, for MLO STAs, one of its
		 * per-link entries), which can land in this same bucket, so a
		 * cached "next" pointer can dangle - rescan from the head after
		 * each attempt instead.entry count so a session that never clears
		 * can't hang us. */
		 sta_ll = qm_sta_list.hash_table[i];
		 while (sta_ll != NULL) {
			 sta_e = sta_ll->sta_e;
			 if (DAR_ENAB(sta_e->sta_cap)) {
				 eacopy(sta_e->ea.octet, da.octet);
				 qosmgmt_dar_reload_terminate_sta(qosmgmt, sta_e);
				 if (qosmgmt_get_sta_entry(da.octet, NULL, FALSE) == NULL) {
					 sta_ll = qm_sta_list.hash_table[i];
					 /* restart: terminate may have freed nodes here */
					 continue;
				 }
			 }
			/* genuinely advance past a non-DAR STA */
			 sta_ll = sta_ll->next;
		 }
	}
}
#endif /* BCM_QOSMGMT_R4 */

static bool
qosmgmt_vndrie_update_required(int old_enab, int new_enab)
{
	bool vndrie_update_required = FALSE;

	if ((DSCP_POLICY_ENAB(old_enab) && !DSCP_POLICY_ENAB(new_enab)) ||
		(!DSCP_POLICY_ENAB(old_enab) && DSCP_POLICY_ENAB(new_enab))) {
		vndrie_update_required = TRUE;
	}

	if ((SCS_ENAB(old_enab) && !SCS_ENAB(new_enab)) ||
		(!SCS_ENAB(old_enab) && SCS_ENAB(new_enab))) {
		vndrie_update_required = TRUE;
	}

	if ((DAR_ENAB(old_enab) && !DAR_ENAB(new_enab)) ||
		(!DAR_ENAB(old_enab) && DAR_ENAB(new_enab))) {
		vndrie_update_required = TRUE;
	}

	return vndrie_update_required;
}

static void
qosmgmt_reload_qosmgmt_enable(qosmgmt_t *qosmgmt, char *ifname)
{
	char tmp[100], *str;
	int enab = 0, old_enable, ret;
	qosmgmt_iface_info_t *iface_info;
#ifdef BCM_QOSMGMT_MULTIAP
	int map = 0;
#endif /* BCM_QOSMGMT_MULTIAP */
	char *nvram_val;
	bool vndrie_update_required;

	str = nvram_safe_get(strcat_r_s(ifname, "_qosmgmt_enable", tmp, sizeof(tmp)));
	if (str[0] == '\0') {
		/* get the default value and update nvram */
		str = nvram_default_get(strcat_r_s(ifname, "_qosmgmt_enable", tmp, sizeof(tmp)));
		if (str == NULL) {
			return;
		}
	}
	enab = strtoul(str, NULL, 0);

#ifdef BCM_QOSMGMT_MSCS_DISABLED
	enab &= ~(WL_QOSMGMT_MSCS | WL_QOSMGMT_ASR_AUTO_MSCS);
#endif /* BCM_QOSMGMT_MSCS_DISABLED */

	/* get global mscs scs disable from nvram */
	if ((nvram_val = nvram_get("global_mscs_scs_disable"))) {
		qosmgmt->global_mscs_scs_disable = (uint)strtoul(nvram_val, NULL, 0);
		QOSMGMT_INFO("qosmgmtd: reload global_mscs_scs_disable %d\n",
			qosmgmt->global_mscs_scs_disable);
	}

	if (qosmgmt->global_mscs_scs_disable == TRUE) {
		enab &= ~(WL_QOSMGMT_MSCS_SCS_FEATURES);
	}

#ifndef SUPPORT_NF_TABLES
	if (qosmgmt->iptables_mscs_support == FALSE) {
		/* iptables application don't have MSCS support
		 * removing MSCS and SCS capability from enab flag
		 */
		enab &= ~(WL_QOSMGMT_MSCS_SCS_FEATURES);
	}
#endif /* SUPPORT_NF_TABLES */

	if (!(enab & WL_QOSMGMT_MSCS)) {
		enab &= ~(WL_QOSMGMT_MSCS_FEATURES);
	}
	if (!(enab & WL_QOSMGMT_SCS)) {
		enab &= ~(WL_QOSMGMT_SCS_FEATURES);
	}
	if (!(enab & WL_QOSMGMT_ASR)) {
		enab &= ~(WL_QOSMGMT_ASR_FEATURES);
	}

#ifdef BCM_QOSMGMT_MULTIAP
	/* On SmartMesh Agent's Backhaul STA, QoSMgmt Capab must be Disabled */
	map = strtoul(nvram_safe_get(strcat_r_s(ifname, "_map", tmp, sizeof(tmp))), NULL, 0);
	if (I5_IS_MULTIAP_AGENT(qosmgmt->multiap_mode) && I5_IS_BSS_STA(map)) {
		enab = 0;
	}
#endif /* BCM_QOSMGMT_MULTIAP */

	iface_info = qosmgmt_get_iface_info(qosmgmt, ifname);

	if (iface_info == NULL) {
		return;
	}
	old_enable = iface_info->enable_flag;

	if (old_enable == enab) {
		return;
	}

	if (!QOSMAP_ENAB(enab)) {
		qosmgmt_reload_qosmap_terminate(qosmgmt, ifname);
	}

	if (!MSCS_ENAB(enab)) {
		qosmgmt_reload_mscs_stas_terminate(qosmgmt);
	}

	if (!SCS_ENAB(enab)) {
		qosmgmt_reload_scs_stas_terminate(qosmgmt);
	}

#ifdef BCM_QOSMGMT_R2
	if (!DSCP_POLICY_ENAB(enab)) {
		qosmgmt_reload_dscp_terminate(qosmgmt);
	}
#endif /* BCM_QOSMGMT_R2 */
	vndrie_update_required = qosmgmt_vndrie_update_required(old_enable, enab);

	if (vndrie_update_required) {
		qosmgmt_update_vndr_cap_ie(qosmgmt, ifname, FALSE);
	}

#ifdef BCM_QOSMGMT_R4
	if (!DAR_ENAB(enab)) {
		qosmgmt_reload_dar_terminate(qosmgmt);
	}
#endif /* BCM_QOSMGMT_R4 */

	QM_IOVAR_XTLV_SETINT(ifname, "qosmgmt", enab, WL_QOSMGMT_IOV_VERSION,
			WL_QOSMGMT_CMD_ENABLE, WL_QOSMGMT_XTLV_ENABLE);
	qosmgmt_update_iface_cap(qosmgmt, ifname);
	if (vndrie_update_required) {
		qosmgmt_update_vndr_cap_ie(qosmgmt, ifname, TRUE);
	}
}

static void
qosmgmt_reload_qosmapie_update(qosmgmt_t *qosmgmt, char *ifname)
{
	char tmp[100], *str;

	str = nvram_safe_get(strcat_r_s(ifname, "_qosmapie", tmp, sizeof(tmp)));
	if (str[0] == '\0') {
		/* get the default value and update nvram */
		str = nvram_default_get(strcat_r_s(ifname, "_qosmapie", tmp, sizeof(tmp)));
	}
	qosmgmt_reload_qosmapie_iov(qosmgmt, ifname, str, tmp);
}

void
qosmgmt_reload_scs_terminate(qosmgmt_t *qosmgmt)
{
	char macaddr[ETHER_ADDR_STR_LEN], *macnext;
	struct ether_addr mac_addr;
	qm_sta_entry_t *sta_e;
	actframe_entry_t *af_entry;

	if (qosmgmt->scs_disallowed_list == NULL) {
		return;
	}

	foreach(macaddr, qosmgmt->scs_disallowed_list, macnext) {
		if (!ether_atoe(macaddr, (uchar *)&mac_addr)) {
			QOSMGMT_ERROR("Invalid mac address (%s)\n", macaddr);
			continue;
		}

		/* Wildcard -> remove all */
		if (ETHER_ISBCAST(mac_addr.octet)) {
			qosmgmt_reload_scs_stas_terminate(qosmgmt);
			break;
		}

		sta_e = qosmgmt_get_sta_entry(mac_addr.octet, NULL, FALSE);

		if (sta_e && SCS_ENAB(sta_e->sta_cap)) {
			/* Terminate the existing scs session since
			 * reloaded scs_disallowed_list has the STA mac address
			 */
			af_entry = qosmgmt_scs_terminate(qosmgmt, mac_addr);
			if (af_entry == NULL) {
				continue;
			}

			/* simulate action frame trasmit success */
			qosmgmt_scs_act_done(qosmgmt, af_entry, TRUE, TRUE);
		}
	}
}

void
qosmgmt_reload_mscs_terminate(qosmgmt_t *qosmgmt)
{
	char macaddr[ETHER_ADDR_STR_LEN], *macnext;
	struct ether_addr mac_addr;
	qm_sta_entry_t *sta_e;

	if (qosmgmt->mscs_disallowed_list == NULL) {
		return;
	}

	foreach(macaddr, qosmgmt->mscs_disallowed_list, macnext) {
		if (!ether_atoe(macaddr, (uchar *)&mac_addr)) {
			QOSMGMT_ERROR("Invalid mac address (%s)\n", macaddr);
			continue;
		}

		/* Wildcard -> remove all */
		if (ETHER_ISBCAST(mac_addr.octet)) {
			qosmgmt_reload_mscs_stas_terminate(qosmgmt);
			break;
		}

		sta_e = qosmgmt_get_sta_entry(mac_addr.octet, NULL, FALSE);

		if (sta_e && MSCS_ENAB(sta_e->sta_cap)) {
			/* Terminate the existing mscs session since
			 * reloaded mscs_disallowed_list has the STA mac address
			 */
			qosmgmt_process_mscs_terminate(qosmgmt, sta_e->ifname,
					mac_addr.octet);

			/* Free station entry if sta_cap is zero */
			qosmgmt_free_sta_entry(sta_e->ea.octet);
		}
	}
}

int
qosmgmt_reload_mscs_disallowed_list(qosmgmt_t *qosmgmt)
{
	int ret = BCME_OK;
	bool rc = FALSE;

	rc = qosmgmt_get_mscs_disallowed_list(qosmgmt);
	if (!rc) {
		ret = BCME_NOMEM;
	}
	qosmgmt_reload_mscs_terminate(qosmgmt);

	return ret;
}

int
qosmgmt_reload_scs_disallowed_list(qosmgmt_t *qosmgmt)
{
	int ret = BCME_OK;
	bool rc = FALSE;

	rc = qosmgmt_get_scs_disallowed_list(qosmgmt);
	if (!rc) {
		ret = BCME_NOMEM;
	}
	qosmgmt_reload_scs_terminate(qosmgmt);

	return ret;
}

static void
qosmgmt_reload_qosmgmt_msglevel()
{
	char *nvram_val;

	/* get message level from nvram */
	if ((nvram_val = nvram_get("qosmgmt_msglevel"))) {
		qosmgmt_debug_level = (uint)strtoul(nvram_val, NULL, 0);
		QOSMGMT_INFO("Qosmgmtd: Debug level %x\n", qosmgmt_debug_level);
	}
}

#ifdef BCM_SMART_HAUL
static void
qosmgmt_reload_smart_haul(qosmgmt_t *qosmgmt, char *buffer)
{
	char *nvram_str;
	int enabled;

	if (qosmgmt->sh) {
		sh_utils_deinit(qosmgmt->sh);
		qosmgmt->sh = NULL;
	}

	nvram_str = nvram_get("smart_haul_enable");
	enabled = nvram_str ? strtoul(nvram_str, NULL, 0) : 1;

	if (enabled) {
		if (sh_utils_init(qosmgmt, buffer, TRUE) != BCME_OK)
			enabled = FALSE;
	}
	sh_utils_config_sh_enab(qosmgmt, enabled);
}
#endif /* BCM_SMART_HAUL */

#ifdef BCM_QOSMGMT_R2
static void
qosmgmt_reload_dscp_policy_upd(qosmgmt_t *qosmgmt, char *ifname)
{
	int ret;
	uint32 enable_flag;

	/* Update DSCP Policy, SCS QOS descrition cap in vndr ie */
	ret = qosmgmt_update_vndr_cap_ie(qosmgmt, ifname, TRUE);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("Fatal Error ret:%d\n", ret);
		qosmgmt_clear_state();
		return;
	}

	enable_flag = qosmgmt_get_iface_enable(qosmgmt, ifname);
	if (DSCP_POLICY_ENAB(enable_flag)) {
		qosmgmt_policy_update_entries(qosmgmt, ifname);
	}
}
#endif /* BCM_QOSMGMT_R2 */

void
qosmgmt_reload_proc(qosmgmt_t *qosmgmt, bool sh_only)
{
	char buffer[IFNAMSIZ * WL_MAXRADIOS * WL_MAXBSSCFG];
	char ifname[IFNAMSIZ], *next;
	qosmgmt_iface_info_t *iface_info;
	bool mscs_scs_enabled = FALSE;
	uint32 enable_flag;

	if (sh_only) {
		QOSMGMT_INFO("reload smarthaul/idls\n");
	} else {
		/* Major event. Hence error print */
		QOSMGMT_ERROR("qmd_reload\n");
	}
	qosmgmt_get_iflist(buffer, sizeof(buffer));
	qosmgmt_reload_qosmgmt_msglevel();
#ifdef BCM_SMART_HAUL
	qosmgmt_reload_smart_haul(qosmgmt, buffer);
#endif /* BCM_SMART_HAUL */
	if (sh_only) {
		return;
	}
	foreach(ifname, buffer, next) {
		iface_info = qosmgmt_get_iface_info(qosmgmt, ifname);
		if (iface_info == NULL) {
			continue;
		}

		qosmgmt_reload_qosmgmt_enable(qosmgmt, ifname);
		qosmgmt_reload_qosmapie_update(qosmgmt, ifname);
#ifdef BCM_QOSMGMT_R2
		qosmgmt_reload_dscp_policy_upd(qosmgmt, ifname);
#endif /* BCM_QOSMGMT_R2 */

		enable_flag = qosmgmt_get_iface_enable(qosmgmt, ifname);
		if (mscs_scs_enabled == FALSE) {
			mscs_scs_enabled = MSCS_ENAB(enable_flag) ||
				SCS_ENAB(enable_flag);
		}
	}

	if (netfilter_active && !mscs_scs_enabled) {
		qosmgmt_reset_kernel_filter();
	} else if (!netfilter_active && mscs_scs_enabled) {
		qosmgmt_init_kernel_filter();
	}

	qosmgmt_reload_mscs_disallowed_list(qosmgmt);
	qosmgmt_reload_scs_disallowed_list(qosmgmt);
}
