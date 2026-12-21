/*
 * QoS Management - DSCP policy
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
 * $Id: qm_dscp.c $
 */

#include <bcmparams.h>
#include <bcmiov.h>
#include <802.11.h>
#include <dscp_policy.h>
#include "qm_utils.h"
#include "qm_main.h"
#include "qm_dscp.h"
#include <time.h>
#ifdef BCM_QOSMGMT_MULTIAP
#include "ieee1905.h"
#endif /* BCM_QOSMGMT_MULTIAP */

static qosmgmt_policy_t *global_policy_list[WL_MAXRADIOS * WL_MAXBSSCFG];

static const char policy_reqtype_str[QOSMGMT_POLICY_REQUEST_LAST][6] = {"ADD", "DEL", "RESET"};

enum {
	TCLAS_IDX_IP_VERSION	= 1,
	TCLAS_IDX_SRC_IP	= 2,
	TCLAS_IDX_DST_IP	= 3,
	TCLAS_IDX_SRC_PORT	= 4,
	TCLAS_IDX_DST_PORT	= 5,
	TCLAS_IDX_PROTOCOL	= 6,
	TCLAS_IDX_IP_NEXT_HDR	= 6,
	TCLAS_IDX_LAST		= 6
};

int
qosmgmt_policy_restore_sta_cap(qosmgmt_t *qosmgmt, char *ifname)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	bcm_iov_buf_t *p_resp = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	uint16 iovlen = 0;
	uint8 stacap = 0;
	uint8 *iov_resp = NULL;
	int sbuflen;
	int hdr_size;

	iov_buf = (bcm_iov_buf_t *)calloc(1, WLC_IOCTL_MEDLEN);
	if (iov_buf == NULL) {
		QOSMGMT_ERROR("can't allocate memory\n");
		ret = BCME_NOMEM;
		goto fail;
	}
	iov_resp = (uint8 *)calloc(1, WLC_IOCTL_MAXLEN);
	if (iov_resp == NULL) {
		QOSMGMT_ERROR("can't allocate memory\n");
		ret = BCME_NOMEM;
		goto fail;
	}

	/* fill header */
	iov_buf->version = WL_QOSMGMT_IOV_VERSION;
	iov_buf->id = WL_QOSMGMT_CMD_STALIST;

	pxtlv = (uint8 *)&iov_buf->data[0];
	buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

	stacap = bcm_find_fsb(WL_QOSMGMT_DSCP_POLICY) - 1;
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_STACAP,
			sizeof(stacap), &stacap, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("error packing iovar (ret:%d)\n", ret);
		goto fail;
	}
	iov_buf->len = buflen_start - buflen;
	iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

	ret = wl_iovar_getbuf(ifname, "qosmgmt", iov_buf, iovlen, iov_resp, WLC_IOCTL_MAXLEN);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("error calling iovar (ret:%d)\n", ret);
		goto fail;
	}

	p_resp = (bcm_iov_buf_t *)iov_resp;
	if (p_resp->id != WL_QOSMGMT_CMD_STALIST) {
		QOSMGMT_ERROR("iovar error (id:%d)\n", p_resp->id);
		goto fail;
	}

	pxtlv = (uint8 *)p_resp->data;
	sbuflen = p_resp->len;
	hdr_size = BCM_XTLV_HDR_SIZE_EX(BCM_XTLV_OPTION_ALIGN32);

	while (sbuflen >= hdr_size) {
		uint16 type, len;
		int size;
		const bcm_xtlv_t *ptlv;
		const uint8 *data;

		ptlv = (const bcm_xtlv_t *)pxtlv;

		bcm_xtlv_unpack_xtlv(ptlv, &type, &len, &data, BCM_XTLV_OPTION_ALIGN32);
		size = bcm_xtlv_size_for_data(len, BCM_XTLV_OPTION_ALIGN32);

		sbuflen -= size;
		if (sbuflen < 0) /* check for buffer overrun */
			break;

		/* restore sta entry and policy cap */
		qosmgmt_policy_assoc_update(qosmgmt, ifname, data, TRUE);

		pxtlv += size;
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

static bool
qosmgmt_policy_update_dscp(qosmgmt_policy_t *policy, char *str)
{
	if (str == NULL) {
		return FALSE;
	}
	QOSMGMT_TRACE(" ->:%s:\n", str);

	if ((strlen(str) != 1) && (strlen(str) != 2))  {
		return FALSE;
	}

	policy->dscp_val = strtoul(str, NULL, 10);

	return TRUE;
}

static bool
qosmgmt_policy_update_tclas_v4(qosmgmt_policy_t *policy, char *str)
{
	char var[16];
	int i, j, idx = 0;
	uint8 version = 0;
	uint32 src_ip = 0;
	uint32 dst_ip = 0;
	uint16 src_port = 0;
	uint16 dst_port = 0;
	uint8 protocol = 0;
	int ret;

	for (i = 0, j = 0; i <= strlen(str); i++) {
		if ((str[i] != '\0') && (str[i] != ',')) {
			var[j++] = str[i];
			continue;
		}
		idx++;
		var[j] = '\0';

		if ((var[0] == '-') && (var[1] == '1')) {
			j = 0;
			continue;
		}

		switch (idx) {
			case TCLAS_IDX_IP_VERSION:
				version = (uint8)strtol(var, NULL, 10);
				break;
			case TCLAS_IDX_SRC_IP:
				ret = inet_pton(AF_INET, var, &src_ip);
				if (ret <= 0) {
					QOSMGMT_ERROR("error in parsing saddr\n");
					return FALSE;
				}
				break;
			case TCLAS_IDX_DST_IP:
				ret = inet_pton(AF_INET, var, &dst_ip);
				if (ret <= 0) {
					QOSMGMT_ERROR("error in parsing saddr\n");
					return FALSE;
				}
				break;
			case TCLAS_IDX_SRC_PORT:
				src_port = (uint16)strtol(var, NULL, 10);
				break;
			case TCLAS_IDX_DST_PORT:
				dst_port = (uint16)strtol(var, NULL, 10);
				break;
			case TCLAS_IDX_PROTOCOL:
				protocol = (uint8)strtol(var, NULL, 10);
				break;
			default:
				QOSMGMT_ERROR("Invalid index:%d\n", idx);
				ASSERT(0);
				break;
		}

		j = 0;
	}

	if (idx != TCLAS_IDX_LAST) {
		QOSMGMT_ERROR("invalid v4 tclas. str:%s, args:%d, expected:%d\n",
			str, idx, TCLAS_IDX_LAST);
		return FALSE;
	}

	policy->flag |= QOSMGMT_POLICY_TYPE_TCLAS_V4;
	policy->tclas.t4_ipv4.type = DOT11_TCLAS_FC_4_IP_HIGHER;
	policy->tclas.t4_ipv4.version = version;
	policy->tclas.t4_ipv4.src_ip = src_ip;
	policy->tclas.t4_ipv4.dst_ip = dst_ip;
	policy->tclas.t4_ipv4.src_port = hton16(src_port);
	policy->tclas.t4_ipv4.dst_port = hton16(dst_port);
	policy->tclas.t4_ipv4.protocol = protocol;

	if (policy->tclas.t4_ipv4.version != 0) {
		policy->tclas.t4_ipv4.mask |= DOT11_TCLAS_FC4_MASK_VER;
	}
	if (policy->tclas.t4_ipv4.src_ip != 0) {
		policy->tclas.t4_ipv4.mask |= DOT11_TCLAS_FC4_MASK_SRC_IP;
	}
	if (policy->tclas.t4_ipv4.dst_ip != 0) {
		policy->tclas.t4_ipv4.mask |= DOT11_TCLAS_FC4_MASK_DST_IP;
	}
	if (policy->tclas.t4_ipv4.src_port != 0) {
		policy->tclas.t4_ipv4.mask |= DOT11_TCLAS_FC4_MASK_SRC_PORT;
	}
	if (policy->tclas.t4_ipv4.dst_port != 0) {
		policy->tclas.t4_ipv4.mask |= DOT11_TCLAS_FC4_MASK_DST_PORT;
	}
	if (policy->tclas.t4_ipv4.protocol != 0) {
		policy->tclas.t4_ipv4.mask |= DOT11_TCLAS_FC4_MASK_PROT;
	}

	return TRUE;
}

static bool
qosmgmt_policy_update_tclas_v6(qosmgmt_policy_t *policy, char *str)
{
	char var[48];
	int i, j, idx = 0;
	uint8 version = 0;
	uint8 saddr[16];
	uint8 daddr[16];
	uint16 src_port = 0;
	uint16 dst_port = 0;
	uint8 nexthdr = 0;
	int ret;

	memset(saddr, 0, sizeof(saddr));
	memset(daddr, 0, sizeof(daddr));

	for (i = 0, j = 0; i <= strlen(str); i++) {
		if ((str[i] != '\0') && (str[i] != ',')) {
			var[j++] = str[i];
			continue;
		}
		idx++;
		var[j] = '\0';

		if ((var[0] == '-') && (var[1] == '1')) {
			j = 0;
			continue;
		}

		switch (idx) {
			case TCLAS_IDX_IP_VERSION:
				version = (uint8)strtol(var, NULL, 10);
				break;
			case TCLAS_IDX_SRC_IP:
				ret = inet_pton(AF_INET6, var, saddr);
				if (ret <= 0) {
					QOSMGMT_ERROR("error in parsing saddr\n");
					return FALSE;
				}
				break;
			case TCLAS_IDX_DST_IP:
				ret = inet_pton(AF_INET6, var, daddr);
				if (ret <= 0) {
					QOSMGMT_ERROR("error in parsing daddr\n");
					return FALSE;
				}
				break;
			case TCLAS_IDX_SRC_PORT:
				src_port = (uint16)strtol(var, NULL, 10);
				break;
			case TCLAS_IDX_DST_PORT:
				dst_port = (uint16)strtol(var, NULL, 10);
				break;
			case TCLAS_IDX_IP_NEXT_HDR:
				nexthdr = (uint8)strtol(var, NULL, 10);
				break;
			default:
				QOSMGMT_ERROR("Invalid index:%d\n", idx);
				ASSERT(0);
				break;
		}

		memset(var, 0, sizeof(var));
		j = 0;
	}

	if (idx != TCLAS_IDX_LAST) {
		QOSMGMT_ERROR("invalid v6 tclas. str:%s, args:%d, expected:%d\n",
			str, idx, TCLAS_IDX_LAST);
		return FALSE;
	}

	policy->flag |= QOSMGMT_POLICY_TYPE_TCLAS_V6;
	policy->tclas.t4_ipv6.type = DOT11_TCLAS_FC_4_IP_HIGHER;
	policy->tclas.t4_ipv6.version = version;
	memcpy(policy->tclas.t4_ipv6.saddr, saddr, 16);
	memcpy(policy->tclas.t4_ipv6.daddr, daddr, 16);
	policy->tclas.t4_ipv6.src_port = hton16(src_port);
	policy->tclas.t4_ipv6.dst_port = hton16(dst_port);
	policy->tclas.t4_ipv6.nexthdr = nexthdr;

	if (policy->tclas.t4_ipv6.version != 0) {
		policy->tclas.t4_ipv6.mask |= DOT11_TCLAS_FC4_MASK_VER;
	}
	if (bzerocmp(policy->tclas.t4_ipv6.saddr, 16) != 0) {
		policy->tclas.t4_ipv6.mask |= DOT11_TCLAS_FC4_MASK_SRC_IP;
	}
	if (bzerocmp(policy->tclas.t4_ipv6.daddr, 16) != 0) {
		policy->tclas.t4_ipv6.mask |= DOT11_TCLAS_FC4_MASK_DST_IP;
	}
	if (policy->tclas.t4_ipv6.src_port != 0) {
		policy->tclas.t4_ipv6.mask |= DOT11_TCLAS_FC4_MASK_SRC_PORT;
	}
	if (policy->tclas.t4_ipv6.dst_port != 0) {
		policy->tclas.t4_ipv6.mask |= DOT11_TCLAS_FC4_MASK_DST_PORT;
	}
	if (policy->tclas.t4_ipv6.nexthdr != 0) {
		policy->tclas.t4_ipv6.mask |= DOT11_TCLAS_FC4_MASK_NEXT_HDR;
	}

	return TRUE;
}

static bool
qosmgmt_policy_update_tclas(qosmgmt_policy_t *policy, char *str)
{
	bool ret = TRUE;

	if (str == NULL) {
		return FALSE;
	}
	QOSMGMT_TRACE(" ->:%s:\n", str);

	if ((str[0] == '-') && (str[1] == '1')) {
		return TRUE;
	}

	if (str[0] == '4') {
		ret = qosmgmt_policy_update_tclas_v4(policy, str);
	} else if (str[0] == '6') {
		ret = qosmgmt_policy_update_tclas_v6(policy, str);
	}

	return ret;
}

static bool
qosmgmt_policy_update_port(qosmgmt_policy_t *policy, char *str)
{
	uint16 start_port = 0;
	uint16 end_port = 0;
	char var[16];
	int i, j;

	if (str == NULL) {
		return FALSE;
	}
	QOSMGMT_TRACE(" ->:%s:\n", str);

	if ((str[0] == '-') && (str[1] == '1')) {
		QOSMGMT_TRACE("NULL port range\n");
		return TRUE;
	}

	for (i = 0, j = 0; i <= strlen(str); i++) {
		if ((str[i] != '\0') && (str[i] != ',')) {
			var[j++] = str[i];
			continue;
		}

		var[j] = '\0';
		if (start_port == 0) {
			start_port = (uint16)strtol(var, NULL, 10);
		} else {
			end_port = (uint16)strtol(var, NULL, 10);
		}

		j = 0;
	}

	if ((i != strlen(str) + 1) || (start_port > end_port)) {
		QOSMGMT_ERROR("invalid port range. port:%u:%u\n",
			start_port, end_port);
		return FALSE;
	}

	policy->flag |= QOSMGMT_POLICY_TYPE_PORT;
	policy->port.start_port = start_port;
	policy->port.end_port = end_port;

	QOSMGMT_TRACE("policy-> flag:%x, port:%d:%d\n", policy->flag,
			policy->port.start_port, policy->port.end_port);
	return TRUE;
}

static bool
qosmgmt_policy_update_domain(qosmgmt_policy_t *policy, char *str)
{
	if (str == NULL) {
		return FALSE;
	}
	QOSMGMT_TRACE(" ->:%s:\n", str);

	if ((str[0] == '-') && (str[1] == '1')) {
		QOSMGMT_TRACE("NULL domain\n");
		return TRUE;
	}

	if (strlen(str) >= sizeof(policy->domain_name)) {
		QOSMGMT_ERROR("invalid doamin name:%s\n", str);
		return FALSE;
	}

	policy->flag |= QOSMGMT_POLICY_TYPE_DOMAIN;
	strncpy(policy->domain_name, str, sizeof(policy->domain_name) - 1);
	policy->domain_name[sizeof(policy->domain_name) - 1] = '\0';

	QOSMGMT_TRACE("policy-> flag:%x, domain:%s:\n",
		policy->flag, policy->domain_name);
	return TRUE;
}

/* get head of policy list for that interface */
static qosmgmt_policy_t *
qosmgmt_policy_get_list(char *ifname)
{
	uint8 idx = INVALID_IDX;
	uint8 sub_idx = INVALID_IDX;

	sscanf(ifname, "wl%hhd.%hhd", &idx, &sub_idx);

	if (idx >= WL_MAXRADIOS && idx != INVALID_IDX) {
		QOSMGMT_ERROR("Can't find index in ifname:%s\n", ifname);
		return NULL;
	}
	if (idx == INVALID_IDX) {
		QOSMGMT_ERROR("Can't find index in ifname:%s\n", ifname);
		return NULL;
	}
	if (sub_idx >= WL_MAXBSSCFG && sub_idx != INVALID_IDX) {
		QOSMGMT_ERROR("Invalid sub_idx in ifname:%s\n", ifname);
		return NULL;
	}
	if (sub_idx == INVALID_IDX) {
		sub_idx = 0;
	}

	return global_policy_list[(idx * WL_MAXBSSCFG) + sub_idx];
}

/* add policy to head of policy list for that interface */
static int
qosmgmt_policy_set_list(char *ifname, qosmgmt_policy_t *policy)
{
	uint8 idx = INVALID_IDX;
	uint8 sub_idx = INVALID_IDX;

	sscanf(ifname, "wl%hhd.%hhd", &idx, &sub_idx);

	if (idx >= WL_MAXRADIOS && idx != INVALID_IDX) {
		QOSMGMT_ERROR("Can't find index in ifname:%s\n", ifname);
		return BCME_ERROR;
	}
	if (idx == INVALID_IDX) {
		QOSMGMT_ERROR("Can't find index in ifname:%s\n", ifname);
		return BCME_ERROR;
	}
	if (sub_idx == INVALID_IDX) {
		sub_idx = 0;
	}
	if (sub_idx >= WL_MAXBSSCFG && sub_idx != INVALID_IDX) {
		QOSMGMT_ERROR("Invalid sub_idx in ifname:%s\n", ifname);
		return BCME_ERROR;
	}
	policy->next = global_policy_list[(idx * WL_MAXBSSCFG) + sub_idx];
	global_policy_list[(idx * WL_MAXBSSCFG) + sub_idx] = policy;

	return BCME_OK;
}

static int
qosmgmt_policy_update_entry(char *nvram_name, char *ifname, uint16 policy_id, char *nvram_val)
{
	qosmgmt_policy_t *policy = qosmgmt_policy_get_list(ifname);
	char *token;
	int num = 0;
	bool ret = TRUE, policy_match = FALSE;
	char val[QOSMGMT_POLICY_MAX_NVRAM_SIZE];
	int retval = BCME_OK;
	int nvram_len = 0;

	while (policy) {
		if (strlen(policy->nvram_name) >= strlen(nvram_name)) {
			nvram_len = strlen(policy->nvram_name);
		} else {
			nvram_len = strlen(nvram_name);
		}

		if (strncmp(policy->nvram_name, nvram_name, nvram_len) == 0) {
			policy_match = TRUE;
			break;
		}

		policy = policy->next;
	}

	if (policy == NULL) {
		policy = MALLOCZ(sizeof(*policy));
		if (policy == NULL) {
			QOSMGMT_ERROR("Out of memory.\n");
			return BCME_NOMEM;
		}
	}

	if (strlen(nvram_name) >= sizeof(policy->nvram_name)) {
		QOSMGMT_ERROR("invalid nvram name:%s\n", nvram_name);
		retval = BCME_BADARG;
		goto fail;
	}
	if (strlen(nvram_val) >= sizeof(val)) {
		QOSMGMT_ERROR("invalid nvram value:%s\n", nvram_val);
		retval = BCME_BADARG;
		goto fail;
	}

	memset(policy, 0, sizeof(*policy));

	strncpy(policy->nvram_name, nvram_name, sizeof(policy->nvram_name) - 1);
	policy->nvram_name[sizeof(policy->nvram_name) - 1] = '\0';
	policy->policy_id = policy_id;
	memcpy(policy->ifname, ifname, sizeof(policy->ifname));

	strncpy(val, nvram_val, sizeof(val) - 1);
	val[sizeof(val) - 1] = '\0';
	token = strtok(val, ";");
	/* walk through other tokens */
	while (token != NULL) {
		num++;

		if (num == 1) {
			/* update dscp */
			ret = qosmgmt_policy_update_dscp(policy, token);
		} else if (num == 2) {
			/* update tclas */
			ret = qosmgmt_policy_update_tclas(policy, token);
		} else if (num == 3) {
			/* update port range */
			ret = qosmgmt_policy_update_port(policy, token);
		} else if (num == 4) {
			/* update domain */
			ret = qosmgmt_policy_update_domain(policy, token);
		}

		if (ret == FALSE) {
			break;
		}
		token = strtok(NULL, ";");
	}

	if ((ret == FALSE) || (num != 4)) {
		QOSMGMT_ERROR("invalid dscp policy. name:%s, value:%s\n",
			nvram_name, nvram_val);
		retval = BCME_BADOPTION;
		goto fail;
	}

	QOSMGMT_PRINT("Successfully parsed nvram name:%s, value:%s\n",
		nvram_name, nvram_val);
	if (!policy_match) {
		qosmgmt_policy_set_list(ifname, policy);
	}

	return BCME_OK;

fail:
	if (policy) {
		MFREE(policy);
	}
	return retval;
}

void
qosmgmt_policy_update_entries(qosmgmt_t *qosmgmt, char *ifname)
{
	char nvram_name[QOSMGMT_POLICY_NVRAM_NAME_MAXSIZE], *value;
	uint16 idx;

	for (idx = 128; idx > 0; idx--) {
		sprintf(nvram_name, "%s_dscp_policy_%d", ifname, idx);
		value = nvram_safe_get(nvram_name);
		if (value[0] == '\0') {
			continue;
		}

		qosmgmt_policy_update_entry(nvram_name, ifname, idx, value);
	}
}

static void
qosmgmt_policy_dump_entry(qosmgmt_policy_t *policy, struct bcmstrbuf *strbuf)
{
	qm_bprintf(strbuf, "id:%d ifname:%s flag:0x%02x dscp:%d\n",
		policy->policy_id, policy->ifname,
		policy->flag, policy->dscp_val);

	if (policy->flag & QOSMGMT_POLICY_TYPE_PORT) {
		qm_bprintf(strbuf, "   port     -> start:%d, end:%d\n",
			policy->port.start_port, policy->port.end_port);
	}

	if (policy->flag & QOSMGMT_POLICY_TYPE_TCLAS_V4) {
		char saddr[INET_ADDRSTRLEN];
		char daddr[INET_ADDRSTRLEN];

		inet_ntop(AF_INET, &policy->tclas.t4_ipv4.src_ip, saddr, INET_ADDRSTRLEN);
		inet_ntop(AF_INET, &policy->tclas.t4_ipv4.dst_ip, daddr, INET_ADDRSTRLEN);
		qm_bprintf(strbuf, "   tclas_v4 -> type:%d, mask:0x%x, sip:%s, dip:%s, "
			"sport:%d, dport:%d, proto:%d\n",
			policy->tclas.t4_ipv4.type,
			policy->tclas.t4_ipv4.mask,
			saddr, daddr,
			ntohs(policy->tclas.t4_ipv4.src_port),
			ntohs(policy->tclas.t4_ipv4.dst_port),
			policy->tclas.t4_ipv4.protocol);
	}
	if (policy->flag & QOSMGMT_POLICY_TYPE_TCLAS_V6) {
		char saddr[INET6_ADDRSTRLEN];
		char daddr[INET6_ADDRSTRLEN];

		inet_ntop(AF_INET6, policy->tclas.t4_ipv6.saddr, saddr, INET6_ADDRSTRLEN);
		inet_ntop(AF_INET6, policy->tclas.t4_ipv6.daddr, daddr, INET6_ADDRSTRLEN);
		qm_bprintf(strbuf, "   tclas_v6 -> type:%d, mask:0x%x, sip:%s, dip:%s, "
			"sport:%d, dport:%d, nexthdr:%d\n",
			policy->tclas.t4_ipv6.type,
			policy->tclas.t4_ipv6.mask,
			saddr, daddr,
			ntohs(policy->tclas.t4_ipv6.src_port),
			ntohs(policy->tclas.t4_ipv6.dst_port),
			policy->tclas.t4_ipv6.nexthdr);
	}

	if (policy->flag & QOSMGMT_POLICY_TYPE_DOMAIN) {
		qm_bprintf(strbuf, "   domain   -> %s\n", policy->domain_name);
	}
}

static void
qosmgmt_policy_dump_policy_list(qm_sta_entry_t *sta_e, struct bcmstrbuf *strbuf)
{
	qm_policy_entry_t *policy_e = NULL;
	char macstr[ETHER_ADDR_STR_LEN];
	char timestr[20] = "\0";
	int count = 1;

	if (!DSCP_POLICY_ENAB(sta_e->sta_cap)) {
		return;
	}

	ether_etoa((uint8 *)&sta_e->ea, macstr);

	/* Search list for DSCP Policy id match */
	policy_e = sta_e->policy_list;
	while (policy_e) {
		struct tm *tm_info = localtime(&policy_e->timestamp);
		if (tm_info != NULL) {
			strftime(timestr, sizeof(timestr), "%Y:%m:%d %X", tm_info);
		} else {
			strncpy(timestr, "Unknown", sizeof(timestr));
		}

		qm_bprintf(strbuf, "%d. MAC:%s id:%d state:%s timestamp:\"%s\"\n",
			count, macstr, policy_e->id, policy_type_str[policy_e->state], timestr);

		count++;
		policy_e = policy_e->next;
	}
}

void
qosmgmt_policy_dump_entries(struct bcmstrbuf *strbuf)
{
	char buffer[IFNAMSIZ * WL_MAXRADIOS * WL_MAXBSSCFG];
	char ifname[IFNAMSIZ], *next;
	qosmgmt_policy_t *policy = NULL;
	int num = 0;
	qm_sta_entry_ll_t *sta_ll;
	int i;

	qosmgmt_get_iflist(buffer, sizeof(buffer));

	foreach(ifname, buffer, next) {
		policy = qosmgmt_policy_get_list(ifname);
		if (policy == NULL) {
			continue;
		}

		num = 0;
		qm_bprintf(strbuf, "DSCP Policy entries on \"%s\":\n", ifname);
		while (policy) {
			qosmgmt_policy_dump_entry(policy, strbuf);

			num++;
			policy = policy->next;
		}
		qm_bprintf(strbuf, "Number of DSCP policy entries : %d\n", num);
	}

	for (i = 0; i < QM_HASH_TABLE_SIZE; i++) {
		sta_ll = qm_sta_list.hash_table[i];
		while (sta_ll != NULL) {
			/* skip if (link != mld) */
			if (eacmp(sta_ll->ea.octet, sta_ll->sta_e->ea.octet)) {
				sta_ll = sta_ll->next;
				continue;
			}

			qosmgmt_policy_dump_policy_list(sta_ll->sta_e, strbuf);
			sta_ll = sta_ll->next;
		}
	}
}

static int
qosmgmt_policy_del_actframe(qosmgmt_t *qosmgmt, char *ifname, const uint8 *da)
{
	actframe_entry_t *policy = NULL;
	actframe_entry_t *next = NULL;

	policy = qosmgmt->head;
	while (policy) {
		next = policy->next;
		if ((policy->type == QOSMGMT_DSCP_POLICY) &&
			(strncmp(policy->ifname, ifname, IFNAMSIZ) == 0) &&
			!eacmp(&policy->stamac, da)) {
			/* delete this entry */
			qosmgmt_delete_actframe_entry(qosmgmt, ifname,
					(char *)&policy->stamac, policy->type);
		}
		policy = next;
	}

	return BCME_OK;
}

static qosmgmt_policy_t *
qosmgmt_policy_get_policy_by_id(qosmgmt_t *qosmgmt, char *ifname, uint16 poicy_id)
{
	qosmgmt_policy_t *policy = qosmgmt_policy_get_list(ifname);

	while (policy) {
		if (policy->policy_id == poicy_id) {
			break;
		}
		policy = policy->next;
	}

	return policy;
}

static int
qosmgmt_policy_update_req_buffer(qosmgmt_policy_t *policy, void *buf, int buflen,
	qosmgmt_user_reqtype_t reqtype)
{
	qos_mgmt_ie_t *qos_mgmt_ie;
	dscp_policy_attr_t *policy_attr;
	void *next_attr;
	char buffer[WLC_IOCTL_MEDLEN];
	uint16 af_len = 0;
	uint16 ie_len = 0;

	qos_mgmt_ie = (qos_mgmt_ie_t *)&buffer[0];
	af_len += sizeof(qos_mgmt_ie_t);
	qos_mgmt_ie->id = DOT11_MNG_VS_ID;
	memcpy(qos_mgmt_ie->oui, WFA_OUI, WFA_OUI_LEN);
	qos_mgmt_ie->oui_type = QOS_MGMT_VSIE_OUI_TYPE; /* 0x22 */
	ie_len = 4u;

	policy_attr = (dscp_policy_attr_t *)(qos_mgmt_ie + 1);
	af_len += sizeof(dscp_policy_attr_t);
	ie_len += sizeof(dscp_policy_attr_t);
	policy_attr->id = DSCP_POLICY_ATTR;
	policy_attr->len = 3u;
	policy_attr->policy_id = policy->policy_id;

	if ((reqtype == QOSMGMT_POLICY_REQUEST_ADD) ||
		(reqtype == QOSMGMT_POLICY_REQUEST_RESET)) {
		policy_attr->req_type = POLICY_REQ_TYPE_ADD;
		policy_attr->dscp = policy->dscp_val;
	} else if (reqtype == QOSMGMT_POLICY_REQUEST_REMOVE) {
		/* For remove only DSCP Policy attribute is required */
		policy_attr->req_type = POLICY_REQ_TYPE_REMOVE;
		policy_attr->dscp = 255u;
		goto done;
	} else {
		/* invalid reqtype */
		ASSERT(0);
	}

	next_attr = (void *)(policy_attr + 1);

	if (policy->flag & QOSMGMT_POLICY_TYPE_PORT) {
		dscp_policy_port_range_attr_t *port_range_attr;

		if (af_len + sizeof(dscp_policy_port_range_attr_t) > sizeof(buffer)) {
			QOSMGMT_ERROR("Buffer overflow while adding port range\n");
			return 0;
		}

		port_range_attr = (dscp_policy_port_range_attr_t *)next_attr;
		af_len += sizeof(dscp_policy_port_range_attr_t);
		ie_len += sizeof(dscp_policy_port_range_attr_t);
		port_range_attr->id = DSCP_POLICY_PORT_RANGE_ATTR;
		port_range_attr->len = 4u;
		port_range_attr->start_port = hton16(policy->port.start_port);
		port_range_attr->end_port = hton16(policy->port.end_port);

		next_attr = (void *)(port_range_attr + 1);
	}
	if (policy->flag & QOSMGMT_POLICY_TYPE_TCLAS_V4) {
		dscp_policy_tclas_attr_t *tclas_attr;
		if (af_len + sizeof(dscp_policy_tclas_attr_t) + sizeof(dot11_tclas_fc_4_ipv4_t) > sizeof(buffer)) {
			QOSMGMT_ERROR("Buffer overflow while adding tclas v4\n");
			return 0;
		}

		tclas_attr = (dscp_policy_tclas_attr_t *)next_attr;
		af_len += sizeof(dscp_policy_tclas_attr_t) + sizeof(dot11_tclas_fc_4_ipv4_t);
		ie_len += sizeof(dscp_policy_tclas_attr_t) + sizeof(dot11_tclas_fc_4_ipv4_t);
		tclas_attr->id = DSCP_POLICY_TCLAS_ATTR;
		tclas_attr->len = sizeof(dot11_tclas_fc_4_ipv4_t);
		memcpy(&tclas_attr->data[0], &policy->tclas.t4_ipv4,
			sizeof(dot11_tclas_fc_4_ipv4_t));

		next_attr = (void *)(tclas_attr + 1) + sizeof(dot11_tclas_fc_4_ipv4_t);
	}
	if (policy->flag & QOSMGMT_POLICY_TYPE_TCLAS_V6) {
		dscp_policy_tclas_attr_t *tclas_attr;
		if (af_len + sizeof(dscp_policy_tclas_attr_t) + sizeof(dot11_tclas_fc_4_ipv6_t) > sizeof(buffer)) {
			QOSMGMT_ERROR("Buffer overflow while adding tclas v6\n");
			return 0;
		}

		tclas_attr = (dscp_policy_tclas_attr_t *)next_attr;
		af_len += sizeof(dscp_policy_tclas_attr_t) + sizeof(dot11_tclas_fc_4_ipv6_t);
		ie_len += sizeof(dscp_policy_tclas_attr_t) + sizeof(dot11_tclas_fc_4_ipv6_t);
		tclas_attr->id = DSCP_POLICY_TCLAS_ATTR;
		tclas_attr->len = sizeof(dot11_tclas_fc_4_ipv6_t);
		memcpy(&tclas_attr->data[0], &policy->tclas.t4_ipv6,
			sizeof(dot11_tclas_fc_4_ipv6_t));

		next_attr = (void *)(tclas_attr + 1) + sizeof(dot11_tclas_fc_4_ipv6_t);
	}
	if (policy->flag & QOSMGMT_POLICY_TYPE_DOMAIN) {
		dscp_policy_domain_name_attr_t *domain_name_attr;
		uint32 domain_len = strlen(policy->domain_name);

		if (af_len + DSCP_POLICY_DOMAIN_NAME_ATTR_SIZE + domain_len > sizeof(buffer)) {
			QOSMGMT_ERROR("Buffer overflow while adding domain name\n");
			return 0;
		}

		domain_name_attr = (dscp_policy_domain_name_attr_t *)next_attr;
		af_len += DSCP_POLICY_DOMAIN_NAME_ATTR_SIZE + domain_len;
		ie_len += DSCP_POLICY_DOMAIN_NAME_ATTR_SIZE + domain_len;
		domain_name_attr->id = DSCP_POLICY_DOMAIN_NAME_ATTR;
		domain_name_attr->len = domain_len;
		memcpy(domain_name_attr->data, policy->domain_name, domain_len);

		next_attr = (void *)((uint8 *)domain_name_attr +
			DSCP_POLICY_DOMAIN_NAME_ATTR_SIZE + domain_len);
	}

done:
	qos_mgmt_ie->len = htod16(ie_len);

	if (af_len < buflen) {
		qosmgmt_hexdump_ascii("policy-req", buffer, af_len);

		memcpy(buf, buffer, af_len);
		return af_len;
	} else {
		return 0;
	}
}

int
qosmgmt_policy_assoc_update(qosmgmt_t *qosmgmt, char *ifname,
	const uint8 *da, bool flag)
{
	qm_sta_entry_t *sta_e;
	char macstr[ETHER_ADDR_STR_LEN];
	qosmgmt_iface_info_t *iface_info;

	ether_etoa((uint8 *)da, macstr);

	iface_info = qosmgmt_get_iface_info(qosmgmt, ifname);
	if (iface_info == NULL) {
		QOSMGMT_ERROR("Invalid interface info \"%s\"\n", ifname);
		return BCME_BADARG;
	}

	QOSMGMT_INFO("updating dscp policy cap for %s\n", macstr);

	sta_e = qosmgmt_get_sta_entry(da, ifname, TRUE);

	if (sta_e == NULL) {
		QOSMGMT_ERROR("Out of memory.\n");
		return BCME_NOMEM;
	}

	if (flag == TRUE) {
		if (!DSCP_POLICY_ENAB(sta_e->sta_cap)) {
			qm_sta_list.policy_sta_count++;
		}
		sta_e->sta_cap |= WL_QOSMGMT_DSCP_POLICY;
	} else {
		sta_e->sta_cap &= ~WL_QOSMGMT_DSCP_POLICY;
		qm_sta_list.policy_sta_count--;
	}

	/* send unsolicited dscp policy request */
	if (DSCP_POLICY_ENAB(sta_e->sta_cap) &&
		DSCP_POLICY_AUTO_ENAB(iface_info->enable_flag)) {
		qosmgmt_policy_send_request(qosmgmt, sta_e, ++qosmgmt->policy_dialog_token,
			FALSE, TRUE, TRUE, NULL, 0);
	}

	/* Free station entry if sta_cap is zero */
	qosmgmt_free_sta_entry(sta_e->ea.octet);

	return BCME_OK;
}

static qm_policy_entry_t *
qosmgmt_policy_get_entry_by_id(qm_sta_entry_t *sta_e, uint8 policy_id, bool detach)
{
	qm_policy_entry_t *policy_e = NULL;
	qm_policy_entry_t *prev_policy_e = NULL;

	/* Search list for DSCP Policy id match */
	policy_e = sta_e->policy_list;
	prev_policy_e = sta_e->policy_list;
	while (policy_e) {
		if (policy_e->id == policy_id) {
			if (detach == TRUE) {
				/* remove entry from list */
				if (policy_e == sta_e->policy_list) {
					sta_e->policy_list = policy_e->next;
				} else {
					prev_policy_e->next = policy_e->next;
				}
				policy_e->next = NULL;
			}

			break;
		}

		prev_policy_e = policy_e;
		policy_e = policy_e->next;
	}

	return policy_e;
}

void
qosmgmt_policy_del_all(qm_sta_entry_t *sta_e)
{
	qm_policy_entry_t *policy_e = NULL;
	qm_policy_entry_t *next;

	/* Search list for DSCP Policy id match */
	policy_e = sta_e->policy_list;
	while (policy_e) {
		next = policy_e->next;

		/* free the entry */
		MFREE(policy_e);

		policy_e = next;
	}

	sta_e->policy_list = NULL;
}

static int
qosmgmt_policy_update_policy_entry(qm_sta_entry_t *sta_e, uint8 policy_id,
	qosmgmt_user_reqtype_t reqtype)
{
	qm_policy_entry_t *policy_e;
	time_t time_now = time(NULL);

	policy_e = qosmgmt_policy_get_entry_by_id(sta_e, policy_id, FALSE);

	if (policy_e == NULL) {
		if (reqtype == QOSMGMT_POLICY_REQUEST_REMOVE) {
			QOSMGMT_ERROR("Delete not suppoeted on Null entry\n");
			return BCME_ERROR;
		}

		/* Add this DSCP Policy entry to station data base */
		policy_e = MALLOCZ(sizeof(qm_policy_entry_t));
		if (policy_e == NULL) {
			QOSMGMT_ERROR("Out of memory.\n");
			return BCME_NOMEM;
		}

		/* add policy to list */
		policy_e->next = sta_e->policy_list;
		sta_e->policy_list = policy_e;
	} else {
		if (reqtype == QOSMGMT_POLICY_REQUEST_RESET) {
			policy_e->state = QOSMGMT_POLICY_RESET;
		}
		if ((policy_e->state == QOSMGMT_POLICY_DECLINED) &&
			(reqtype == QOSMGMT_POLICY_REQUEST_ADD) &&
			(time_now - policy_e->timestamp) < QOSMGMT_POLICY_WAIT_PERIOD) {
			QOSMGMT_ERROR("Can't Add. Policy already Declined\n");
			return BCME_ERROR;
		}
		if ((policy_e->state != QOSMGMT_POLICY_ACCEPTED) &&
			(reqtype == QOSMGMT_POLICY_REQUEST_REMOVE)) {
			QOSMGMT_ERROR("Can't Remove. Policy not accepted by sta\n");
			return BCME_ERROR;
		}
	}

	/* update policy entry */
	policy_e->id = policy_id;
	policy_e->timestamp = time_now;
	if ((reqtype == QOSMGMT_POLICY_REQUEST_ADD) ||
		(reqtype == QOSMGMT_POLICY_REQUEST_RESET)) {
		policy_e->state = QOSMGMT_POLICY_ADD_IN_PROGRESS;
	} else {
		policy_e->state = QOSMGMT_POLICY_DEL_IN_PROGRESS;
	}

	return BCME_OK;
}

int
qosmgmt_policy_user_cmd_cli(qosmgmt_t *qosmgmt, void *pkt, int bytes)
{
	int ret = BCME_OK;
	bcm_xtlv_t *xtlv;
	int cmd;
	qosmgmt_user_reqtype_t reqtype;
	char* policy_str;
	uint8 policy_id;
	int count = 0;
	qm_sta_entry_t *sta_e;
	qosmgmt_policy_t *policy;
	actframe_entry_t *af_entry = NULL;
	char *ioctl_buf = NULL;
	void *buf;
	int used_len;
	int avail_len;
	int buflen;
	uint16 af_len = 0;
	uint16 size = 0;
	wl_af_params_t *af_params;
	wl_action_frame_t *action_frame;
	dscp_policy_req_action_vs_frmhdr_t *policy_req;
	qosmgmt_iface_info_t *iface_info;
	qm_dscp_params_t *dscp_params;

	if (pkt == NULL) {
		ret = BCME_BADARG;
		goto fail;
	}

	xtlv = (bcm_xtlv_t *)pkt;
	cmd = xtlv->id;
	dscp_params = (qm_dscp_params_t *)(xtlv + 1);

	/* qm_cli -c policy_req_add -a 00:90:4C:40:58:7E -z "1 2 3"	< add 1, 2, 3
	 * qm_cli -c policy_req_del -a 00:90:4C:40:58:7E -z "1"         < del 1
	 * qm_cli -c policy_req_reset -a 00:90:4C:40:58:7E		< reset all
	 * qm_cli -c policy_req_reset -a 00:90:4C:40:58:7E -z "1 2"	< reset all + add 1, 2
	 */
	sta_e = qosmgmt_get_sta_entry(dscp_params->ea.octet, NULL, FALSE);

	if (!sta_e || !DSCP_POLICY_ENAB(sta_e->sta_cap)) {
		QOSMGMT_ERROR("Sta: "MACF" don't support dscp policy\n",
			ETHER_TO_MACF(dscp_params->ea));
		ret = BCME_UNSUPPORTED;
		goto fail;
	}

	iface_info = qosmgmt_get_iface_info(qosmgmt, sta_e->ifname);
	if (iface_info == NULL) {
		QOSMGMT_ERROR("Invalid interface \"%s\"\n", sta_e->ifname);
		ret = BCME_BADARG;
		goto fail;
	}

	if (!DSCP_POLICY_ENAB(iface_info->enable_flag)) {
		QOSMGMT_ERROR("Dscp policy support is not enabled on interface \"%s\"\n",
				sta_e->ifname);
		ret = BCME_UNSUPPORTED;
		goto fail;
	}

	reqtype = cmd;
	if ((reqtype < QOSMGMT_POLICY_REQUEST_ADD) ||
		(reqtype > QOSMGMT_POLICY_REQUEST_LAST)) {
		QOSMGMT_ERROR("Unknown user request type: %s\n",
			policy_reqtype_str[reqtype]);
		ret = BCME_BADARG;
		goto fail;
	}

	QOSMGMT_INFO("Solicited Policy Req to "MACF" of type %s\n",
			ETHER_TO_MACF(dscp_params->ea), policy_reqtype_str[reqtype - 1]);

	/* delete any pending DSCP policy request actframe */
	qosmgmt_policy_del_actframe(qosmgmt, sta_e->ifname, sta_e->ea.octet);

	/* allocate entry for DSCP Policy request actframe */
	af_entry = qosmgmt_add_actframe_entry(qosmgmt, sta_e->ifname,
		sta_e->ea.octet, QOSMGMT_DSCP_POLICY);
	if (af_entry == NULL) {
		QOSMGMT_ERROR("can't allocate entry\n");
		ret = BCME_NOMEM;
		goto fail;
	}

	ioctl_buf = af_entry->actframe_buf;
	avail_len = af_entry->actframe_buflen;
	bzero(ioctl_buf, af_entry->actframe_buflen);

	if (avail_len < ((uint)strlen("actframe") + 1)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	strncpy(ioctl_buf, "actframe", af_entry->actframe_buflen);
	ioctl_buf[af_entry->actframe_buflen - 1] = '\0';
	used_len = strlen(ioctl_buf) + 1;
	avail_len -= strlen(ioctl_buf) + 1;

	if (avail_len < sizeof(*af_params)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	af_params = (wl_af_params_t *)(ioctl_buf + used_len);
	avail_len -= OFFSETOF(wl_af_params_t, action_frame);

	action_frame = &af_params->action_frame;
	af_len = sizeof(dscp_policy_req_action_vs_frmhdr_t);
	avail_len -= OFFSETOF(wl_action_frame_t, data);

	af_params->channel = 0;
	af_params->dwell_time = htod32(-1);
	eacopy(af_entry->stamac.octet, action_frame->da.octet);
	action_frame->packetId = af_entry->packetId;

	if (avail_len < sizeof(*policy_req) + QOSMGMT_POLICY_REQ_MAXSIZE) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		ASSERT(FALSE);
		goto fail;
	}
	policy_req = (dscp_policy_req_action_vs_frmhdr_t *)&action_frame->data[0];
	policy_req->category = DOT11_ACTION_CAT_VSP;
	memcpy(policy_req->oui, WFA_OUI, WFA_OUI_LEN);
	policy_req->oui_type = DSCP_POLICY_AF_OUI_TYPE; /* 0x1A */
	policy_req->oui_subtype = DSCP_POLICY_REQ_FRAME;
	policy_req->dialog_token = ++(qosmgmt->policy_dialog_token);

	if (reqtype == QOSMGMT_POLICY_REQUEST_RESET) {
		qm_policy_entry_t *policy_e;

		policy_e = sta_e->policy_list;
		while (policy_e) {
			policy_e->state = QOSMGMT_POLICY_RESET;
			policy_e = policy_e->next;
		}

		policy_req->control |= DSCP_POLICY_CONTROL_RESET;
	}

	buf = (void *) (policy_req + 1);
	/* The length of a DSCP Policy Request frame should not exceed 1500 octets */
	buflen = QOSMGMT_POLICY_REQ_MAXSIZE - sizeof(*policy_req);

	policy_str = strtok(dscp_params->policy_id, " ");

	while (policy_str != NULL) {
		policy_id = atoi(policy_str);
		QOSMGMT_ERROR("count: %d, policyId: %d, buflen: %d\n",
			count + 1, policy_id, buflen);

		policy = qosmgmt_policy_get_policy_by_id(qosmgmt, sta_e->ifname, policy_id);
		if (policy == NULL) {
			QOSMGMT_ERROR("Can't find policy entry for policyId:%d\n", policy_id);
			break;
		}

		ret = qosmgmt_policy_update_policy_entry(sta_e, policy_id, reqtype);
		if (ret != BCME_OK) {
			/* skip */
			policy_str = strtok(NULL, " ");
			continue;
		}

		size = qosmgmt_policy_update_req_buffer(policy, buf, buflen, reqtype);
		if (size == 0) {
			QOSMGMT_ERROR("buffer full. can't process policyId:%d at idx:%d\n",
				policy_id, count + 1);
			break;
		}

		buflen -= size;
		af_len += size;
		buf += size;
		count++;
		policy_str = strtok(NULL, " ");
	}

	if ((count == 0) &&
		(reqtype != QOSMGMT_POLICY_REQUEST_RESET)) {
		ret = BCME_ERROR;
		goto fail;
	}

	action_frame->len += htod16(af_len);

	QOSMGMT_PRPKT("DSCP policy request:", (uchar *)policy_req, af_len);

	/* dump all sta in the list of type DSCP Policy */
	qosmgmt_dump_actframe_list(qosmgmt, sta_e->ifname, QOSMGMT_DSCP_POLICY);

	/* transmit DSCP Policy request actframe */
	qosmgmt_send_actionframe_entry(qosmgmt, af_entry);

	return BCME_OK;

fail:
	QOSMGMT_ERROR("Incorrect command format\n");
	QOSMGMT_ERROR("qm_cli -c policy_req_add -a <mac addr> -z <policy id string>\n");
	if (af_entry) {
		qosmgmt_delete_actionframe_pktid(qosmgmt, af_entry->packetId);
	}

	return ret;
}

static void
qosmgmt_update_policy_response(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	uint8 dialog_token, uint8 policy_id, uint8 status)
{
	qm_policy_entry_t *policy_e = NULL;

	policy_e = qosmgmt_policy_get_entry_by_id(sta_e, policy_id, TRUE);

	if (policy_e == NULL) {
		return;
	}

	QOSMGMT_INFO("policy [%d] state: %d -> %d\n",
		policy_id, policy_e->state, status);

	policy_e->timestamp = time(NULL);

	if ((policy_e->state == QOSMGMT_POLICY_DEL_IN_PROGRESS) &&
		(status == QOSMGMT_POLICY_ACCEPTED)) {
		/* remove the entry */
		MFREE(policy_e);
	} else if ((dialog_token == 0) || (policy_e->state == QOSMGMT_POLICY_RESET)) {
		/* unsolicited policy responce for removal. remove the entry */
		MFREE(policy_e);
	} else {
		policy_e->state = status;

		/* add entry to list */
		policy_e->next = sta_e->policy_list;
		sta_e->policy_list = policy_e;
	}
}

static int
qosmgmt_policy_update_req(qm_sta_entry_t *sta_e, char *ifname, void *buf, int buflen)
{
	qosmgmt_policy_t *policy;
	int ret = BCME_OK;
	int size = 0;
	int af_len = 0;

	policy = qosmgmt_policy_get_list(ifname);

	while (policy) {
		ret = qosmgmt_policy_update_policy_entry(sta_e, policy->policy_id,
			QOSMGMT_POLICY_REQUEST_ADD);
		if (ret != BCME_OK) {
			/* skip */
			continue;
		}

		size = qosmgmt_policy_update_req_buffer(policy, buf, buflen,
			QOSMGMT_POLICY_REQUEST_ADD);
		if (size == 0) {
			/* break. no space */
			break;
		}

		buflen -= size;
		af_len += size;
		buf += size;

		policy = policy->next;
	}

	return af_len;
}

void
qosmgmt_policy_process_query(qosmgmt_t *qosmgmt, char *ifname,
	const uint8 *da, void *data, int datalen)
{
	char macstr[ETHER_ADDR_STR_LEN] = {0};
	qm_sta_entry_t *sta_e;
	dscp_policy_query_action_vs_frmhdr_t *policy_query;
	bool del_aframe = FALSE;

	sta_e = qosmgmt_get_sta_entry(da, NULL, FALSE);

	if (!sta_e || !DSCP_POLICY_ENAB(sta_e->sta_cap)) {
		QOSMGMT_ERROR("sta: don't support dscp policy\n");
		return;
	}

	QOSMGMT_PRPKT("DSCP policy query:", data, datalen);

	if (datalen < sizeof(*policy_query)) {
		QOSMGMT_ERROR("invalid dscp policy query frame, len:%d\n", datalen);
		return;
	}

	ether_etoa((uint8 *)&sta_e->ea, macstr);
	policy_query = (dscp_policy_query_action_vs_frmhdr_t *)data;
	if (policy_query->dialog_token == 0) {
		QOSMGMT_ERROR("invalid dialog token\n");
		return;
	}

	datalen -= sizeof(*policy_query);

	if (datalen == 0) {
		QOSMGMT_PRINT("received wildcard query frame from %s\n", macstr);
	} else {
		QOSMGMT_PRINT("received query frame from %s\n", macstr);
	}

#ifdef BCM_QOSMGMT_MULTIAP
	/* Multimode AP case send dummy frame - else ignore */
	if (I5_IS_MULTIAP_AGENT(qosmgmt->multiap_mode)) {
		char *value;
		uint8 qosmgmt_dscp_val;

		value = nvram_safe_get("qosmgmt_dscp_policy_pass_through");
		if (value[0] == '\0') {
			QOSMGMT_INFO("DSCP value not configured\n");
			qosmgmt_dscp_val = 0;
		} else {
			qosmgmt_dscp_val = strtoul(value, NULL, 0);
		}

		del_aframe = TRUE;

		/* send dummy actframe */
		qosmgmt_policy_send_request(qosmgmt, sta_e, policy_query->dialog_token,
			FALSE, del_aframe, FALSE, NULL, 0);

		/* qosmgmt nvram dscp policy: 0-Broadcom, 1-Third party controller */
		if (qosmgmt_dscp_val) {
			return;
		}
	}
#endif /* BCM_QOSMGMT_MULTIAP */

	qosmgmt_policy_send_request(qosmgmt, sta_e, policy_query->dialog_token,
		(datalen == 0), (del_aframe ? FALSE : TRUE), TRUE, NULL, 0);
}

int
qosmgmt_policy_send_request(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e, uint8 dialog_token,
	bool reset, bool del_aframe, bool send_data, void *descr_data, int descr_len)
{
	actframe_entry_t *af_entry;
	char *ioctl_buf = NULL;
	void *buf;
	int used_len;
	int avail_len;
	int buflen;
	uint16 af_len = 0;
	wl_af_params_t *af_params;
	wl_action_frame_t *action_frame;
	dscp_policy_req_action_vs_frmhdr_t *policy_req;
	int ret = BCME_OK;

	ASSERT(sta_e != NULL);
	ASSERT(DSCP_POLICY_ENAB(sta_e->sta_cap));

	/* delete any pending DSCP policy request actframe */
	if (del_aframe) {
		qosmgmt_policy_del_actframe(qosmgmt, sta_e->ifname, sta_e->ea.octet);
	}

	/* allocate entry for DSCP Policy request actframe */
	af_entry = qosmgmt_add_actframe_entry(qosmgmt, sta_e->ifname,
		sta_e->ea.octet, QOSMGMT_DSCP_POLICY);
	if (af_entry == NULL) {
		QOSMGMT_ERROR("can't allocate entry\n");
		ret = BCME_NOMEM;
		goto fail;
	}

	ioctl_buf = af_entry->actframe_buf;
	avail_len = af_entry->actframe_buflen;
	memset(ioctl_buf, 0, af_entry->actframe_buflen);

	if (avail_len < ((uint)strlen("actframe") + 1)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	strncpy(ioctl_buf, "actframe", af_entry->actframe_buflen);
	ioctl_buf[af_entry->actframe_buflen - 1] = '\0';
	used_len = strlen(ioctl_buf) + 1;
	avail_len -= strlen(ioctl_buf) + 1;

	if (avail_len < sizeof(*af_params)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	af_params = (wl_af_params_t *)(ioctl_buf + used_len);
	avail_len -= OFFSETOF(wl_af_params_t, action_frame);

	action_frame = &af_params->action_frame;
	avail_len -= OFFSETOF(wl_action_frame_t, data);

	af_params->channel = 0;
	af_params->dwell_time = htod32(-1);
	eacopy(af_entry->stamac.octet, action_frame->da.octet);
	action_frame->packetId = af_entry->packetId;

	if (avail_len < sizeof(*policy_req) + QOSMGMT_POLICY_REQ_MAXSIZE) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		ASSERT(FALSE);
		goto fail;
	}
	policy_req = (dscp_policy_req_action_vs_frmhdr_t *)&action_frame->data[0];
	policy_req->category = DOT11_ACTION_CAT_VSP;
	memcpy(policy_req->oui, WFA_OUI, WFA_OUI_LEN);
	policy_req->oui_type = DSCP_POLICY_AF_OUI_TYPE; /* 0x1A */
	policy_req->oui_subtype = DSCP_POLICY_REQ_FRAME;
	policy_req->dialog_token = dialog_token;
	policy_req->control |= (reset ? DSCP_POLICY_CONTROL_RESET : 0);

	af_len = sizeof(*policy_req);
	buf = (void *)(policy_req + 1);
	/* The length of a DSCP Policy Request frame should not exceed 1500 octets */
	buflen = QOSMGMT_POLICY_REQ_MAXSIZE - sizeof(*policy_req);

	/* Dummy actframe case - no need of ActionFrame data */
	if (send_data && !descr_data) {
		af_len += qosmgmt_policy_update_req(sta_e, sta_e->ifname, buf, buflen);
	} else if (send_data && descr_data) {
		if (descr_len > buflen) {
			QOSMGMT_ERROR("buflen not sufficient\n");
			ret = BCME_BUFTOOSHORT;
			ASSERT(FALSE);
			goto fail;
		}

		memcpy(buf, descr_data, descr_len);
		af_len += descr_len;
	}
	action_frame->len += htod16(af_len);

	QOSMGMT_PRPKT("DSCP policy request:", (uchar *)policy_req, af_len);

	/* dump all sta in the list of type DSCP Policy */
	qosmgmt_dump_actframe_list(qosmgmt, sta_e->ifname, QOSMGMT_DSCP_POLICY);

	/* transmit DSCP Policy request actframe */
	qosmgmt_send_actionframe_entry(qosmgmt, af_entry);

	return BCME_OK;

fail:
	if (af_entry) {
		qosmgmt_delete_actionframe_pktid(qosmgmt, af_entry->packetId);
	}
	return ret;
}

void
qosmgmt_policy_process_resp(qosmgmt_t *qosmgmt, char *ifname,
	const uint8 *da, void *data, int datalen)
{
	dscp_policy_resp_action_vs_frmhdr_t *policy_resp;
	char macstr[ETHER_ADDR_STR_LEN] = {0};
	qm_sta_entry_t *sta_e;
	dscp_policy_status_t *resp_status;
	int i;

	if (datalen < sizeof(*policy_resp)) {
		QOSMGMT_ERROR("invalid dscp policy response frame\n");
		return;
	}

	QOSMGMT_PRPKT("DSCP policy response:", data, datalen);

	policy_resp = (dscp_policy_resp_action_vs_frmhdr_t *)data;
	datalen -= sizeof(*policy_resp);

	sta_e = qosmgmt_get_sta_entry(da, NULL, FALSE);

	if (!sta_e || !DSCP_POLICY_ENAB(sta_e->sta_cap)) {
		QOSMGMT_ERROR("sta ["MACF"]: don't support dscp policy\n", ETHERP_TO_MACF(da));
		return;
	}

	ether_etoa((uint8 *)&sta_e->ea, macstr);
	QOSMGMT_PRINT("received responce frame from %s\n", macstr);

	/* unsolicited dscp policy response */
	if (policy_resp->dialog_token == 0) {
		/* A QoS Management STA may remove one or more DSCP policies -
		 * that it previously accepted by transmitting -
		 * an unsolicited DSCP Policy Response frame to its associated AP
		 * with Dialog Token set to 0.
		 * If the Reset subfield is set to 1 it indicates removal of all policies -
		 * and no Status duples shall be included.
		 * If the Reset subfield is set to 0, one or more Status duples shall be included -
		 * (indicating the DSCP Policy IDs of the policies being removed) and -
		 * the Status in those duples shall be
		 * REQUEST_DECLINED or INSUFFICIENT_PROCESSING_RESOURCES
		 */

		if (policy_resp->control & DSCP_POLICY_CONTROL_RESET) {
			ASSERT(policy_resp->count == 0);

			/* removal of all policies */
			qosmgmt_policy_del_all(sta_e);

			return;
		}
	}

	if (datalen < policy_resp->count *sizeof(*resp_status)) {
		QOSMGMT_ERROR("invalid dscp policy response frame\n");
		return;
	}

	resp_status = (dscp_policy_status_t *)(&policy_resp->data[0]);

	for (i = 0; i < policy_resp->count; i++) {
		qosmgmt_update_policy_response(qosmgmt, sta_e, policy_resp->dialog_token,
			resp_status->policy_id, resp_status->status);
		resp_status++;
	}

	for (i = QOSMGMT_POLICYID_MIN; i < QOSMGMT_POLICYID_MAX; i++) {
		qosmgmt_update_policy_response(qosmgmt, sta_e, policy_resp->dialog_token,
			i, resp_status->status);
	}
}
