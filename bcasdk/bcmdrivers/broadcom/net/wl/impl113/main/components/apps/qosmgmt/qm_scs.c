/*
 * QoS Management - scs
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
 * $Id: qm_scs.c $
 */

#include <linux/udp.h>

#include "qm_utils.h"
#include "qm_scs.h"
#include "qm_llapi_cmn.h"
#ifdef BCM_QOSMGMT_MULTIAP
#include "qm_mesh.h"
#endif /* BCM_QOSMGMT_MULTIAP */

#define NFT_CHAIN_LEN   64

#define NVRAM_SCS_DISALLOWED_LIST "qosmgmt_scs_disallowed_list"

#define WFA_DATARATE_MUTLIPLIER 2 /* data rate multiplier */
#define WFA_MINIMUM_SERVINTRVL 5  /* min service interval in ms */

/* Mapping from 802.1d priority to AC */
const uint8 prio2ac[NUMPRIO] = {
	AC_BE,	/* 0    BE      AC_BE   Best Effort */
	AC_BK,	/* 1    BK      AC_BK   Background */
	AC_BK,	/* 2    --      AC_BK   Background */
	AC_BE,	/* 3    EE      AC_BE   Best Effort */
	AC_VI,	/* 4    CL      AC_VI   Video */
	AC_VI,	/* 5    VI      AC_VI   Video */
	AC_VO,	/* 6    VO      AC_VO   Voice */
	AC_VO	/* 7    NC      AC_VO   Voice */
};

#define WME_PRIO2AC(prio) prio2ac[(prio)]

static bool qosmgmt_is_scs_disallowed(qosmgmt_t *qosmgmt, const uint8 *da);

static int
qosmgmt_update_scs_descr_ie(qosmgmt_t *qosmgmt, qm_scs_entry_t *scs_e,
	void *data, uint32 datalen, uint32 req_type)
{
#ifdef BCM_QOSMGMT_MULTIAP
	uint8 *descr_ie = NULL;

	if (!I5_IS_MULTIAP_CONTROLLER(qosmgmt->multiap_mode)) {
		return BCME_OK;
	}

	if (req_type == SCS_ADD_INP) {
		ASSERT(data && datalen);
		descr_ie = (uint8 *)MALLOCZ(datalen);
		if (descr_ie == NULL) {
			return BCME_NOMEM;
		}

		(void)memcpy_s(descr_ie, datalen, data, datalen);

		if (scs_e->scs_inp.descr_ie) {
			MFREE(scs_e->scs_inp.descr_ie);
			scs_e->scs_inp.descr_len = 0;
		}
		scs_e->scs_inp.descr_ie = descr_ie;
		scs_e->scs_inp.descr_len = datalen;
	} else if (req_type == SCS_CONFIRM) {
		if (scs_e->scs_cur.descr_ie) {
			MFREE(scs_e->scs_cur.descr_ie);
			scs_e->scs_cur.descr_len = 0;
		}

		scs_e->scs_cur.descr_ie = scs_e->scs_inp.descr_ie;
		scs_e->scs_cur.descr_len = scs_e->scs_inp.descr_len;
		scs_e->scs_inp.descr_ie = NULL;
		scs_e->scs_inp.descr_len = 0;
	}
	else if (req_type == SCS_REMOVE) {
		if (scs_e->scs_cur.descr_ie) {
			MFREE(scs_e->scs_cur.descr_ie);
			scs_e->scs_cur.descr_len = 0;
		}
		if (scs_e->scs_inp.descr_ie) {
			MFREE(scs_e->scs_inp.descr_ie);
			scs_e->scs_inp.descr_len = 0;
		}
	} else {
		ASSERT(FALSE);
	}
#endif /* BCM_QOSMGMT_MULTIAP */

	return BCME_OK;
}

static qm_scs_entry_t *
qosmgmt_scs_entry_del(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e, qm_scs_entry_t *pscs_e)
{
	qm_scs_entry_t *scs_e = NULL;
	qm_scs_entry_t *prev = NULL;
	qm_scs_entry_t *next = NULL;
	bool found = FALSE;

	scs_e = sta_e->scs_list;
	prev = sta_e->scs_list;
	while (scs_e) {
		if (pscs_e == scs_e) {
			/* remove entry from list */
			if (scs_e == sta_e->scs_list) {
				sta_e->scs_list = scs_e->next;
			} else {
				prev->next = scs_e->next;
			}
			/* delete stored scs descriptor ie */
			qosmgmt_update_scs_descr_ie(qosmgmt, scs_e,
				NULL, 0, SCS_REMOVE);

			ASSERT(scs_e->scs_inp.descr_ie == NULL);
			ASSERT(scs_e->scs_cur.descr_ie == NULL);
			ASSERT(scs_e->qos_char.applied == FALSE);
			next = scs_e->next;
			MFREE(scs_e);
			found = TRUE;
			break;
		}
		prev = scs_e;
		scs_e = scs_e->next;
	}

	ASSERT(found);
	ASSERT(sta_e->scs_count > 0);
	sta_e->scs_count--;
	qm_sta_list.scs_global_count--;
	return next;
}

static int
qosmgmt_iptables_scs_cmd(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	qm_scs_entry_t *scs_e, iptables_entry_type_t type)
{
	char cmd_str[SCS_CMD_STR_LEN];
	char macstr[ETHER_ADDR_STR_LEN];
#ifdef SUPPORT_NF_TABLES
	char chain[NFT_CHAIN_LEN];
	char nft_comment[NFT_COMMENT_LEN];
	int handle;

	snprintf(nft_comment, sizeof(nft_comment), "sta-%02x%02x%02x%02x%02x%02x_id-%d",
		ETHER_TO_MACF(sta_e->ea), scs_e->scsID);
#endif /* SUPPORT_NF_TABLES */

	ether_etoa(sta_e->ea.octet, macstr);

	if (type == IPTABLES_ADD) {
#ifdef SUPPORT_NF_TABLES
		snprintf(cmd_str, SCS_CMD_STR_LEN, "%s%d%s%s comment %s",
			SCS_ADD_PREFIX_V2(scs_e->tclas.ver),
			scs_e->tclas.param_count, scs_e->tclas.param_str, SCS_POSTFIX, nft_comment);
#else
		snprintf(cmd_str, SCS_CMD_STR_LEN, "%s%d%s%s", SCS_ADD_PREFIX(scs_e->tclas.ver),
			scs_e->tclas.param_count, scs_e->tclas.param_str, SCS_POSTFIX);
#endif /* SUPPORT_NF_TABLES */
	} else {
#ifdef SUPPORT_NF_TABLES
		snprintf(chain, NFT_CHAIN_LEN, "scs-rules%d", scs_e->tclas.param_count);
		handle = nft_get_valid_handle(chain, nft_comment);
		snprintf(cmd_str, SCS_CMD_STR_LEN, "%s %s handle %d",
			SCS_DEL_PREFIX_V2(scs_e->tclas.ver), chain, handle);
#else

		snprintf(cmd_str, SCS_CMD_STR_LEN, "%s%d%s%s", SCS_DEL_PREFIX(scs_e->tclas.ver),
			scs_e->tclas.param_count, scs_e->tclas.param_str, SCS_POSTFIX);
#endif /* SUPPORT_NF_TABLES */
	}
	SYSTEM_CALL(cmd_str);

	if (COMMAND_VALID("fc") == TRUE) {
		/* Flush flow cache for the station */
		snprintf(cmd_str, SYS_CMD_LEN, "%s%s &> /dev/null", FC_FLUSH_MAC, macstr);
		SYSTEM_CALL(cmd_str);
	} else if (DIRECTORY_VALID("/proc/driver/fpi_blog")) {
		/* flush all FPI flows */
		snprintf(cmd_str, SYS_CMD_LEN, "echo 1 > /proc/driver/fpi_blog/flush");
		SYSTEM_CALL(cmd_str);
	} else if (DIRECTORY_VALID("/proc/driver/flowmgr")) {
		/* sta_e->ifname is copied from an unauthenticated loopback UDP
		 * datagram (eapd). Restrict it to a safe interface-name
		 * character set so it cannot inject shell metacharacters
		 * into the SYSTEM_CALL below.
		 */
		const char *p;
		for (p = sta_e->ifname; *p != '\0'; p++) {
			if (!(((*p >= 'a') && (*p <= 'z')) ||
				((*p >= 'A') && (*p <= 'Z')) ||
				((*p >= '0') && (*p <= '9')) ||
				(*p == '.') || (*p == '_') || (*p == '-'))) {
				QOSMGMT_INFO("flowmgr flush: rejecting unsafe ifname\n");
				return BCME_OK;
			}
		}
		/* Manual deletion of all flows with sr/dst mac associated with specific interface,
		   set to the default mode (2) for now.
		 */
		snprintf(cmd_str, SYS_CMD_LEN,
				"echo flow_flushmac %s %s 2 > /proc/driver/flowmgr/cmd",
				macstr, sta_e->ifname);
		QOSMGMT_INFO("Sending command %s\n", cmd_str);
		SYSTEM_CALL(cmd_str);
	}
	return BCME_OK;
}

int
qm_scs_req_fc4_parse(dot11_tclas_fc_t *fc, char *param_str, int *ret_offset, int *ret_param_count,
	uint8 *ver, uint8 *ret_prot_nexthdr, uint16 *udp_esp_port)
{
	uint8 mask;
	int param_offset = *ret_offset;
	uint16 src_port = 0;
	uint16 dst_port = 0;
	uint8 prot_nexthdr = UINT8_MAX;
	int param_count = *ret_param_count;

	mask = fc->hdr.mask;

	if (!(mask & DOT11_TCLAS_FC4_MASK_VER)) {
		QOSMGMT_ERROR("IP ver not defined");
		return BCME_BADARG;
	}
	/* first byte is version number */
	*ver = fc->hdr.data[0];
	if (*ver == 4) {
		dot11_tclas_fc_4_ipv4_t* fc_ipv4 = &fc->t4_ipv4;

		if (mask & DOT11_TCLAS_FC4_MASK_SRC_IP) {
			param_count++;
			strncpy(&param_str[param_offset],
				SRC_IP_STR(ver), SCS_PARAM_STR_LEN - param_offset);
			param_offset += strlen(SRC_IP_STR(ver));
			param_str[param_offset++] = ' ';
			if (inet_ntop(AF_INET, &fc_ipv4->src_ip, &param_str[param_offset],
				INET_ADDRSTRLEN) == NULL) {
				QOSMGMT_ERROR("IP addr bin to text conv err: %s\n",
					strerror(errno));
				return BCME_BADARG;
			}
			param_offset = strlen(param_str);
		}

		if (mask & DOT11_TCLAS_FC4_MASK_DST_IP) {
			param_count++;
			strncpy(&param_str[param_offset], DST_IP_STR(ver),
				SCS_PARAM_STR_LEN - param_offset);
			param_offset += strlen(DST_IP_STR(ver));
			param_str[param_offset++] = ' ';
			if (inet_ntop(AF_INET, &fc_ipv4->dst_ip, &param_str[param_offset],
				INET_ADDRSTRLEN) == NULL) {
				QOSMGMT_ERROR("IP addr bin to text conv err: %s\n",
					strerror(errno));
				return BCME_BADARG;
			}
			param_offset = strlen(param_str);
		}

		if (mask & DOT11_TCLAS_FC4_MASK_SRC_PORT) {
			param_count++;
			src_port = ntoh16(fc_ipv4->src_port);
		}

		if (mask & DOT11_TCLAS_FC4_MASK_DST_PORT) {
			param_count++;
			dst_port = ntoh16(fc_ipv4->dst_port);
		}

		if (mask & DOT11_TCLAS_FC4_MASK_PROT) {
			param_count++;
			prot_nexthdr = fc_ipv4->protocol;
		}
	} else if (*ver == 6) {
		dot11_tclas_fc_4_ipv6_t *fc_ipv6 = &fc->t4_ipv6;

		if (mask & DOT11_TCLAS_FC4_MASK_SRC_IP) {
			param_count++;
			strncpy(&param_str[param_offset],
				SRC_IP_STR(ver), SCS_PARAM_STR_LEN - param_offset);
			param_offset += strlen(SRC_IP_STR(ver));
			param_str[param_offset++] = ' ';
			if (inet_ntop(AF_INET6, &fc_ipv6->saddr, &param_str[param_offset],
				INET6_ADDRSTRLEN) == NULL) {
				QOSMGMT_ERROR("IP addr bin to text conv err: %s\n",
					strerror(errno));
				return BCME_BADARG;
			}
			param_offset = strlen(param_str);
		}

		if (mask & DOT11_TCLAS_FC4_MASK_DST_IP) {
			param_count++;
			strncpy(&param_str[param_offset], DST_IP_STR(ver),
				SCS_PARAM_STR_LEN - param_offset);
			param_offset += strlen(DST_IP_STR(ver));
			param_str[param_offset++] = ' ';
			if (inet_ntop(AF_INET6, &fc_ipv6->daddr, &param_str[param_offset],
				INET6_ADDRSTRLEN) == NULL) {
				QOSMGMT_ERROR("IP addr bin to text conv err: %s\n",
					strerror(errno));
				return BCME_BADARG;
			}
			param_offset = strlen(param_str);
		}

		if (mask & DOT11_TCLAS_FC4_MASK_SRC_PORT) {
			param_count++;
			src_port = ntoh16(fc_ipv6->src_port);
		}

		if (mask & DOT11_TCLAS_FC4_MASK_DST_PORT) {
			param_count++;
			dst_port = ntoh16(fc_ipv6->dst_port);
		}

		if (mask & DOT11_TCLAS_FC4_MASK_PROT) {
			param_count++;
			prot_nexthdr = fc_ipv6->nexthdr;
		}
	} else {
		QOSMGMT_ERROR("IP ver: %d not supported\n", *ver);
		return BCME_UNSUPPORTED;
	}

	if (prot_nexthdr != UINT8_MAX) {
		if (*ret_prot_nexthdr != UINT8_MAX) {
			if (prot_nexthdr != *ret_prot_nexthdr) {
				QOSMGMT_ERROR("Two TCLASs have different prot_nexthdr (%d vs %d)\n",
					*ret_prot_nexthdr, prot_nexthdr);
				return BCME_BADARG;
			}
		} else {
			*ret_prot_nexthdr = prot_nexthdr;
		}
	}

	if (prot_nexthdr == IPPROTO_UDP) {
		strncpy(&param_str[param_offset], UDP_PROTOCOL_STR,
			SCS_PARAM_STR_LEN - param_offset);
		param_offset += strlen(UDP_PROTOCOL_STR);

		/* Return port number in case of UDP encap IPSEC */
		*udp_esp_port = (src_port != 0) ? src_port: dst_port;
	} else if (prot_nexthdr == IPPROTO_TCP) {
		strncpy(&param_str[param_offset], TCP_PROTOCOL_STR,
			SCS_PARAM_STR_LEN - param_offset);
		param_offset += strlen(TCP_PROTOCOL_STR);
	} else if (prot_nexthdr == IPPROTO_ESP) {
		/* For native ipsec */
	} else if (prot_nexthdr == UINT8_MAX) {
		/* protocol is wildcard */
		QOSMGMT_INFO("Wildcard protocol\n");
	} else {
		QOSMGMT_ERROR("Protocol: %d not supported\n", prot_nexthdr);
		return BCME_UNSUPPORTED;
	}

	if ((src_port != 0 || dst_port != 0) &&
		(prot_nexthdr != IPPROTO_TCP && prot_nexthdr != IPPROTO_UDP)) {
		QOSMGMT_ERROR("SRC/DST port set without TCP/UDP protocol (prot_nexthdr=%d)\n",
			prot_nexthdr);
		return BCME_UNSUPPORTED;
	}

	if (src_port != 0) {
#ifdef SUPPORT_NF_TABLES
		if (prot_nexthdr == IPPROTO_UDP) {
			strncpy(&param_str[param_offset], " udp", SCS_PARAM_STR_LEN - param_offset);
			param_offset += strlen(" udp");
		} else if (prot_nexthdr == IPPROTO_TCP) {
			strncpy(&param_str[param_offset], " tcp", SCS_PARAM_STR_LEN - param_offset);
			param_offset += strlen(" tcp");
		}
#endif /* SUPPORT_NF_TABLES */
		strncpy(&param_str[param_offset], SRC_PORT_STR, SCS_PARAM_STR_LEN - param_offset);
		param_offset += strlen(SRC_PORT_STR);
		param_offset += snprintf(&param_str[param_offset], 11, " %d", src_port);
	}

	if (dst_port != 0) {
#ifdef SUPPORT_NF_TABLES
		if (prot_nexthdr == IPPROTO_UDP) {
			strncpy(&param_str[param_offset], " udp", SCS_PARAM_STR_LEN - param_offset);
			param_offset += strlen(" udp");
		} else if (prot_nexthdr == IPPROTO_TCP) {
			strncpy(&param_str[param_offset], " tcp", SCS_PARAM_STR_LEN - param_offset);
			param_offset += strlen(" tcp");
		}
#endif /* SUPPORT_NF_TABLES */
		strncpy(&param_str[param_offset], DST_PORT_STR, SCS_PARAM_STR_LEN - param_offset);
		param_offset += strlen(DST_PORT_STR);
		param_offset += snprintf(&param_str[param_offset], 11, " %d", dst_port);
	}
	*ret_offset = param_offset; /* update offset for next param */
	*ret_param_count = param_count;
	return BCME_OK;
}

int
qm_scs_req_fc10_parse(dot11_tclas_fc_10_ip_ext_t *fc, int filter_size, uint8 *ret_prot_nexthdr,
	uint8 *spi_val, uint8 *spi_mask)
{
	uint8 prot_nexthdr = -1, no_proto = -1;

	/* Only protocol instance zero is supported */
	if (fc->prot_instance) {
		QOSMGMT_ERROR("Protocol instance %d not supported\n", fc->prot_instance);
		return BCME_BADARG;
	}

	prot_nexthdr = fc->prot_nexthdr;

	if (prot_nexthdr == IPPROTO_ESP || prot_nexthdr == IPPROTO_UDP) {
		if (*ret_prot_nexthdr != no_proto) {
			if (prot_nexthdr != *ret_prot_nexthdr) {
				QOSMGMT_ERROR("Two TCLASs have different prot_nexthdr (%d vs %d)\n",
				*ret_prot_nexthdr, prot_nexthdr);
				return BCME_BADARG;
			}
		} else {
			*ret_prot_nexthdr = prot_nexthdr;
		}
	} else {
		QOSMGMT_ERROR("Only UDP(17) and ESP(50) are supported. Received prot_nexthdr: %d\n",
			prot_nexthdr);
		return BCME_UNSUPPORTED;
	}

	/* For ESP protocol SPI is 4-bytes after IP header.
	 * For UDP encap ipsec -- 8 bytes after IP header is UDP header. We can skip those as UDP
	 * header is covered in the FC type 4. There is no usecase/testcase to bring those into
	 * consideration as part of FC type 10.
	 * Max filter size is 4 for ESP/native ipsec and 12 for UDP encap ipsec.
	 */
	if (prot_nexthdr == IPPROTO_UDP) {
		struct udphdr udph;
		int i;
		uint8 *mask_ptr;
		int udph_len = (int) sizeof(udph);
		/* First 8 bytes are UDP header and filter size must be more than 8 byte */
		if (filter_size > SCS_FC10_UDP_FILTER_SIZE || filter_size < udph_len) {
			QOSMGMT_ERROR("Max SPI filter size (UDP): %d min: %d Received size: %d\n",
				SCS_FC10_UDP_FILTER_SIZE, udph_len, filter_size);
			ASSERT(0);
			return BCME_BADARG;
		}

		/* First 8 bytes (udp header len) of the mask will be zeros */
		mask_ptr = &fc->filter[filter_size];
		for (i = 0; i < udph_len; i++) {
			if (mask_ptr[i]) {
				QOSMGMT_ERROR("FC10 SPI mask's first %d should be 0\n", udph_len);
				QOSMGMT_ERROR("But byte %d is 0x%x\n", i + 1, mask_ptr[i]);
				return BCME_BADARG;
			}
		}
		filter_size = filter_size - udph_len; /* Skip UDP portion of the filter */
		if (filter_size > 0 && filter_size <= SPI_SIZE) {
			(void)memcpy_s(&spi_val[SPI_SIZE - filter_size],
				filter_size, &fc->filter[udph_len], filter_size);
			(void)memcpy_s(&spi_mask[SPI_SIZE - filter_size],
				filter_size, &fc->filter[2 * udph_len + filter_size], filter_size);
		}
	}
	if (prot_nexthdr == IPPROTO_ESP) {
		if (filter_size > SCS_FC10_ESP_FILTER_SIZE) {
			QOSMGMT_ERROR("Max SPI filter size for ESP is: %d. Received size: %d\n",
				SCS_FC10_ESP_FILTER_SIZE, filter_size);
			return BCME_BADARG;
		}
		if (filter_size > 0 && filter_size <= SPI_SIZE) {
			(void)memcpy_s(&spi_val[SPI_SIZE - filter_size], filter_size,
				fc->filter, filter_size);
			(void)memcpy_s(&spi_mask[SPI_SIZE - filter_size], filter_size,
				&fc->filter[filter_size], filter_size);
		}
	}
	return BCME_OK;
}

static int
qosmgmt_scs_restore(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e, qm_scs_entry_t *scs_e)
{
	int ret = BCME_OK;

	if (QOS_CHAR_VALID(scs_e->qos_char)) {
		/* add llapi */
		ret = qosmgmt_scs_apply_llapi(sta_e, scs_e, WL_LSA_CMD_LSA_ADD);
		if (ret != BCME_OK) {
			QOSMGMT_ERROR("LSA ADD failed (ret:%d)\n", ret);
		}
	}

	if (TCLAS_VALID(scs_e->tclas)) {
		/* add iptable entry */
		qosmgmt_iptables_scs_cmd(qosmgmt, sta_e, scs_e, IPTABLES_ADD);
	}

	return BCME_OK;
}

static int
qosmgmt_scs_restore_other_scs_llapi(qm_sta_entry_t *sta_e, qm_scs_entry_t *cur_scs_e)
{
	int ret = BCME_OK;
	qm_scs_entry_t *scs_e;

	ASSERT(QOS_CHAR_VALID(cur_scs_e->qos_char));

	scs_e = sta_e->scs_list;
	while (scs_e) {
		if ((scs_e == cur_scs_e) ||
			!QOS_CHAR_VALID(scs_e->qos_char) ||
			(scs_e->state == QOSMGMT_ENTRY_DEL_IN_PROGRESS)) {
			scs_e = scs_e->next;
			continue;
		}

		if ((QOS_CHAR_DIR(scs_e->qos_char) == QOS_CHAR_DIR(cur_scs_e->qos_char)) &&
			(QOS_CHAR_TID(scs_e->qos_char) == QOS_CHAR_TID(cur_scs_e->qos_char))) {

			QOSMGMT_INFO("Restoring llapi for STA:"MACF" dir:%d tid:%d scs_id:%d->%d\n",
				ETHER_TO_MACF(sta_e->ea), QOS_CHAR_DIR(scs_e->qos_char),
				QOS_CHAR_TID(scs_e->qos_char), cur_scs_e->scsID, scs_e->scsID);

			ret = qosmgmt_scs_apply_llapi(sta_e, scs_e, WL_LSA_CMD_LSA_ADD);
			if (ret != BCME_OK) {
				QOSMGMT_ERROR("scsID:%d LSA ADD failed (ret:%d)\n",
					scs_e->scsID, ret);
				scs_e = scs_e->next;
				continue;
			}
			break;
		}
		scs_e = scs_e->next;
	}

	return ret;
}

/* return TRUE, if any scs entry is tclas and match the state */
static bool
qosmgmt_scs_check_tclas_state(qm_sta_entry_t *sta_e, qosmgmt_entry_state_t state)
{
	qm_scs_entry_t *scs_e;
	bool ret = FALSE;

	scs_e = sta_e->scs_list;

	while (scs_e) {
		if (TCLAS_VALID(scs_e->tclas) &&
			(scs_e->state == state)) {
			ret = TRUE;
			break;
		}
		scs_e = scs_e->next;
	}

	return ret;
}

static int
qosmgmt_process_one_scs_descr(qosmgmt_t *qosmgmt, char *ifname, dot11_scs_descr_ie_t *scs_descr_ie,
	const uint8 *da, qm_sta_entry_t **p_sta_e, dot11_scs_status_duple_t *status_duple)
{
	char macstr[ETHER_ADDR_STR_LEN];
	qm_scs_entry_t *scs_e;
	qm_sta_entry_t *sta_e = *p_sta_e; /* Pointer to station entry */

	dot11_scs_sub_elem_t *scs_sub_elem;
	dot11_tclas_ie_t *tclas_ie;
	dot11_tclas_proc_ie_t *tclas_proc_ie;
	dot11_intra_access_prio_ie_t *intra_ac_prio;
	uint8 *elem_ptr;
	uint8 elem_offset;
	uint8 total_elem_len, this_elem_len;
	int elem_count;
	uint8 scsID;
	dot11_scs_req_type_t req_type;
	int param_count = 0;
	uint8 prot_nexthdr = -1;
	char param_str[SCS_PARAM_STR_LEN];
	int param_offset;
	uint8 prio = 255, ver = 255;
	bool spi = FALSE;
	uint8 spi_val[SPI_SIZE], spi_mask[SPI_SIZE];
	bool tclas_fc4_present = FALSE;
	uint16 udp_esp_port = 0;
	int ret = BCME_OK;
	qos_char_t qos_char, tmp_qos_char;
	uint32 qosmgmt_enable = 0;
#ifdef BCM_QOSMGMT_R3
	dot11_qos_char_ie_t *qos_char_ie;
	uint32 min_data_rate = 0;
	uint32 delay_bound = 0;
#endif /* BCM_QOSMGMT_R3 */

	BCM_REFERENCE(qos_char);
	BCM_REFERENCE(qosmgmt_enable);
	ASSERT(sta_e);
	ether_etoa(da, macstr);
	bzero(param_str, sizeof(param_str));
	bzero(&qos_char, sizeof(qos_char));
	param_offset = 0;
	elem_count = 0;
	elem_offset = 0;
	scsID = scs_descr_ie->scsID;
	status_duple->scsID = scsID;
	req_type = scs_descr_ie->req_type;

	if (req_type >= DOT11_SCS_REQ_TYPE_MAX) {
		QOSMGMT_ERROR("Invalid SCS req type: %d\n", req_type);
		return BCME_BADARG;
	}

	if ((scs_descr_ie->len < DOT11_SUB_ELEMENT_HDR_LEN) || (scs_descr_ie->len > UINT8_MAX)) {
		QOSMGMT_ERROR("Invalid len: %d\n", scs_descr_ie->len);
		return BCME_BADARG;
	}

	if (qosmgmt_is_scs_disallowed(qosmgmt, da)) {
		status_duple->status = DOT11_SC_DECLINED;
		return BCME_OK;
	}

	qosmgmt_enable = qosmgmt_get_iface_enable(qosmgmt, ifname);

	total_elem_len = scs_descr_ie->len - DOT11_SUB_ELEMENT_HDR_LEN;
	elem_ptr = (uint8 *)scs_descr_ie + DOT11_SCS_DESCR_IE_HDR_LEN; /* First sub elem pointer */
	while (elem_offset < total_elem_len) {
		uint16 tag;
		scs_sub_elem = (dot11_scs_sub_elem_t *)&elem_ptr[elem_offset];
		this_elem_len = scs_sub_elem->sub_elem.len;
		QOSMGMT_INFO("Elem offset: %d, elem len: %d\n", elem_offset, this_elem_len);
		/* Check upper and lower bound of this element length. This element length can't be
		 * more than available data in the buffer. Meaning upper bound of elem_offset added
		 * with this_elem_len nequal to total_elem_len.
		 */
		if ((this_elem_len < DOT11_SUB_ELEMENT_DATA_LEN_MIN) ||
			(((uint32)elem_offset + (uint32)DOT11_SUB_ELEMENT_HDR_LEN +
			(uint32)this_elem_len) > (uint32)total_elem_len)) {

			QOSMGMT_ERROR("Element %d has len %d. Corrupted\n",
				scs_sub_elem->sub_elem.id, scs_sub_elem->sub_elem.len);
			return BCME_BADARG;
		}
		elem_offset += (DOT11_SUB_ELEMENT_HDR_LEN + this_elem_len); /* Next elem offset */

		tag = qm_get_ie_id((uint8 *)scs_sub_elem, TLV_HDR_LEN + this_elem_len);

		/* parse elements */
		switch (tag) {
			case DOT11_MNG_INTRA_AC_PRIO_ID:
				QOSMGMT_INFO("Intra Access Priority element\n");
				if (this_elem_len != DOT11_INTRA_ACCESS_PRIO_DATA_LEN) {
					QOSMGMT_ERROR("Intra AC prio elem len: %d is incorrect\n",
						this_elem_len);
					return BCME_BADARG;
				}
				intra_ac_prio = &scs_sub_elem->intra_ac_prio;
				prio = intra_ac_prio->access_prio &
					DOT11_INTRA_ACCESS_PRIO_BIT_FIELD_PRIO;
				break;

			case DOT11_MNG_TCLAS_ID:
				QOSMGMT_INFO("TCLAS element\n");
				tclas_ie =  &scs_sub_elem->tclas_ie;

				if (tclas_ie->user_priority != 255u) {
					QOSMGMT_ERROR("UP field in the TCLAS element should be 255 "
						"(cur:%u)\n", tclas_ie->user_priority);
				}
				/* Only classifier type 4 and 10 are defined */
				if (tclas_ie->fc.hdr.type == DOT11_TCLAS_FC_4_IP_HIGHER) {
					if ((this_elem_len != DOT11_TCLAS_IE_DATA_LEN_FC4_IPV4) &&
						(this_elem_len !=
						DOT11_TCLAS_IE_DATA_LEN_FC4_IPV6)) {
						QOSMGMT_ERROR("TCLAS elem len: %d is incorrect\n",
							this_elem_len);
						ASSERT(0);
						return BCME_BADARG;
					}
					if (((tclas_ie->fc.hdr.data[0] == 4u) &&
						(this_elem_len !=
						DOT11_TCLAS_IE_DATA_LEN_FC4_IPV4)) ||
						((tclas_ie->fc.hdr.data[0] == 6u) &&
						(this_elem_len !=
						DOT11_TCLAS_IE_DATA_LEN_FC4_IPV6))) {
						QOSMGMT_ERROR("TCLAS FC4 ver %u len %d mismatch\n",
							tclas_ie->fc.hdr.data[0], this_elem_len);
						ASSERT(0);
						return BCME_BADARG;
					}
					if (tclas_fc4_present) {
						QOSMGMT_ERROR("Only one FC4 TCLAS element allowed"
							" per SCS descriptor\n");
						status_duple->status = DOT11_SC_INVALID_PARAMS;
						return BCME_OK;
					}
					ret = qm_scs_req_fc4_parse(&tclas_ie->fc, param_str,
						&param_offset, &param_count, &ver, &prot_nexthdr,
						&udp_esp_port);
					if (ret == BCME_BADARG) {
						return ret;
					} else if (ret == BCME_UNSUPPORTED) {
						status_duple->status = DOT11_SC_DECLINED;
						return BCME_OK;
					}
					tclas_fc4_present = TRUE;
				} else if (tclas_ie->fc.hdr.type ==
					DOT11_TCLAS_FC_10_IP_EXTEN_HIGHER) {
					/* size of filter */
					int filter_size = (tclas_ie->len - 4) / 2;
					/* Min length is defined. Max can be upto the available
					 * data. Upper bound check is already done outside the
					 * switch statement
					 */
					if (this_elem_len < DOT11_TCLAS_FC10_IE_DATA_LEN) {
						QOSMGMT_ERROR("TCLAS elem len: %d is incorrect\n",
							this_elem_len);
						ASSERT(0);
						return BCME_BADARG;
					}
					bzero(spi_val, sizeof(spi_val));
					bzero(spi_mask, sizeof(spi_mask));
					ret = qm_scs_req_fc10_parse(&tclas_ie->fc.t10_ip_ext,
						filter_size, &prot_nexthdr, spi_val, spi_mask);

					if (ret == BCME_BADARG) {
						return ret;
					} else if (ret == BCME_UNSUPPORTED) {
						status_duple->status = DOT11_SC_DECLINED;
						return BCME_OK;
					}
					param_count++;
					spi = TRUE;

				} else {
					QOSMGMT_ERROR("Frame classifier type: %d is "
						"not supported\n", tclas_ie->fc.hdr.type);
					status_duple->status = DOT11_SC_DECLINED;
					return BCME_OK;
				}
				break;

			case DOT11_MNG_TCLAS_PROC_ID:
				QOSMGMT_INFO("TCLAS Processing element\n");
				if (this_elem_len != DOT11_TCLAS_PROC_LEN) {
					QOSMGMT_ERROR("TCLAS proc elem len: %d is incorrect\n",
						this_elem_len);
					ASSERT(0);
					return BCME_BADARG;
				}
				tclas_proc_ie = &scs_sub_elem->tclas_proc_ie;
				/* process element should be 0 (match all TCLASs). */
				if (tclas_proc_ie->process) {
					QOSMGMT_ERROR("TCLAS processing elem val %d"
						"not supported\n", tclas_proc_ie->process);
					status_duple->status = DOT11_SC_INVALID_PARAMS;
					return BCME_OK;
				}
				break;

#ifdef BCM_QOSMGMT_R3
			case DOT11_MNG_QOS_CHARACTERISTICS_ID:
				if (this_elem_len < DOT11_SCS_QOS_CHAR_IE_LEN) {
					QOSMGMT_ERROR("QOS char elem len: %d is incorrect\n",
						this_elem_len);
					ASSERT(0);
					return BCME_BADARG;
				}
				/* for WIFI-7 cert, continue and handle SCS request */
				if (!wfa_mode && !SCS_TRAFFIC_DESC_ENAB(qosmgmt_enable)) {
					QOSMGMT_ERROR("Qos char not supported. skipping\n");
					break;
				}

				qos_char_ie = &scs_sub_elem->qos_char_ie;

				qos_char.valid = TRUE;
				qos_char.ctrl_info = ltoh32_ua(&qos_char_ie->ctrl_info);
				/* convert service interval to ms */
				qos_char.min_srv_interval =
					ltoh32_ua(&qos_char_ie->min_srv_interval) / 1000;
				qos_char.max_srv_interval =
					ltoh32_ua(&qos_char_ie->max_srv_interval) / 1000;
				(void)memcpy_s(((uint8 *)&min_data_rate), sizeof(min_data_rate),
					&qos_char_ie->min_data_rate,
					sizeof(qos_char_ie->min_data_rate));
				qos_char.min_data_rate = ltoh32_ua(&min_data_rate);
				(void)memcpy_s(((uint8 *)&delay_bound), sizeof(delay_bound),
					&qos_char_ie->delay_bound,
					sizeof(qos_char_ie->delay_bound));
				qos_char.delay_bound = ltoh32_ua(&delay_bound);

				QOSMGMT_ERROR("Qos char: ctrl:0x%x, min:%u, max:%u, rate:%u, "
					"delay:%u\n", qos_char.ctrl_info, qos_char.min_srv_interval,
					qos_char.max_srv_interval, qos_char.min_data_rate,
					qos_char.delay_bound);
				break;
#endif /* BCM_QOSMGMT_R3 */

			default:
				QOSMGMT_ERROR("SCS classifier element: %d is not supported\n", tag);
				status_duple->status = DOT11_SC_INVALID_PARAMS;
				return BCME_OK;
		}
		elem_count++;
	}

	if (QOS_CHAR_VALID(qos_char)) {
		if (QOS_CHAR_TID(qos_char) != QOS_CHAR_UP(qos_char)) {
			QOSMGMT_ERROR("Invalid TID/UP in qos char ie (%x:%x)\n",
				QOS_CHAR_TID(qos_char), QOS_CHAR_UP(qos_char));
			status_duple->status = DOT11_SC_INVALID_PARAMS;
			return BCME_OK;
		}
		if ((prio != 255u) && (prio != QOS_CHAR_TID(qos_char))) {
			QOSMGMT_ERROR("TID mismatch in intra ac ie and qos char ie (%x:%x)\n",
				prio, QOS_CHAR_TID(qos_char));
			status_duple->status = DOT11_SC_INVALID_PARAMS;
			return BCME_OK;
		}
		if (prio == 255u) {
			prio = QOS_CHAR_TID(qos_char);
		}
		if ((QOS_CHAR_DIR(qos_char) != DOT11_QOS_CHAR_DIR_UL) &&
			(QOS_CHAR_DIR(qos_char) != DOT11_QOS_CHAR_DIR_DL)) {
			QOSMGMT_ERROR("Unsupported dir (%d)\n", QOS_CHAR_DIR(qos_char));
			status_duple->status = DOT11_SC_INVALID_PARAMS;
			return BCME_OK;
		}
	}

	if (req_type == DOT11_SCS_REQ_TYPE_REMOVE) {
		if (tclas_fc4_present || QOS_CHAR_VALID(qos_char)) {
			QOSMGMT_ERROR("tclas and qos char are not allowed for remove\n");
			status_duple->status = DOT11_SC_INVALID_PARAMS;
			return BCME_OK;
		}
	} else {
		if (!tclas_fc4_present && !QOS_CHAR_VALID(qos_char)) {
			QOSMGMT_ERROR("tclas or qos char must be present for add/replace\n");
			status_duple->status = DOT11_SC_INVALID_PARAMS;
			return BCME_OK;
		}
		if (!tclas_fc4_present && QOS_CHAR_VALID(qos_char) && QOS_CHAR_DL(qos_char)) {
			QOSMGMT_ERROR("tclas is required in dl qos char for add/replace\n");
			status_duple->status = DOT11_SC_INVALID_PARAMS;
			return BCME_OK;
		}
		if (tclas_fc4_present && (prio == 255u)) {
			QOSMGMT_ERROR("Intra Access element don't have valid priority\n");
			status_duple->status = DOT11_SC_INVALID_PARAMS;
			return BCME_OK;
		}
	}

	if (tclas_fc4_present && QOS_CHAR_VALID(qos_char) && QOS_CHAR_UL(qos_char)) {
		QOSMGMT_ERROR("tclas must not be present in ul qos char\n");
		status_duple->status = DOT11_SC_INVALID_PARAMS;
		return BCME_OK;
	}

	if (tclas_fc4_present) {
#ifndef SUPPORT_NF_TABLES
		/* In case of iptables SCS_FILTER_STR appears before spi param */
		strncpy(&param_str[param_offset], SCS_FILTER_STR, SCS_PARAM_STR_LEN - param_offset);
		param_offset += strlen(SCS_FILTER_STR);
#endif /* SUPPORT_NF_TABLES */

		if (spi) {
#ifdef SUPPORT_NF_TABLES
			uint32 ipsec_spi = ntoh32(*(uint32 *)spi_val);
			if (udp_esp_port == 0) {
				/* Native ipsec. Protocol is ESP */
				ASSERT(prot_nexthdr == IPPROTO_ESP);
				param_offset += snprintf(&param_str[param_offset], 48, ESP_SPI_STR
					"%d", ipsec_spi);
			} else {
				/* UDP encapsulated ipsec */
				ASSERT(prot_nexthdr == IPPROTO_UDP);
				param_offset += snprintf(&param_str[param_offset], 48, UDP_SPI_STR
					"0x%x", ipsec_spi);
			}
#else
			param_offset += snprintf(&param_str[param_offset], 48, ESP_SPI_STR
				"0x%02x%02x%02x%02x/0x%02x%02x%02x%02x", spi_val[0], spi_val[1],
				spi_val[2], spi_val[3], spi_mask[0], spi_mask[1], spi_mask[2],
				spi_mask[3]);
			if (udp_esp_port != 0) {
				ASSERT(prot_nexthdr == IPPROTO_UDP);
				param_offset += snprintf(&param_str[param_offset], 20, UDP_SPI_STR
					"%d", udp_esp_port);
			}
#endif /* SUPPORT_NF_TABLES */
		}
#ifdef SUPPORT_NF_TABLES
		/* In case of nftables SCS_FILTER_STR appears after spi param */
		strncpy(&param_str[param_offset], SCS_FILTER_STR, SCS_PARAM_STR_LEN - param_offset);
		param_offset += strlen(SCS_FILTER_STR);
#endif /* SUPPORT_NF_TABLES */

		param_offset += snprintf(&param_str[param_offset], 16, "%s %d", UP_SET_STR, prio);
	}

	if (req_type == DOT11_SCS_REQ_TYPE_ADD) {
		if (sta_e->scs_count >= scs_per_client_max) {
			QOSMGMT_ERROR("%s: SCS requests max (%d) reached\n", macstr,
				sta_e->scs_count);
			status_duple->status = DOT11_SC_DECLINED;
			return BCME_OK;
		}
		if (qm_sta_list.scs_global_count >= scs_global_max) {
			QOSMGMT_ERROR("Global SCS requests max (%d) reached\n",
				qm_sta_list.scs_global_count);
			status_duple->status = DOT11_SC_INSUFFICIENT_TCLAS_PROCESSING_RESOURCES;
			return BCME_OK;
		}

		/* Check if SCS ID already exists. If so reject this request */
		scs_e = sta_e->scs_list;
		while (scs_e) {
			if (scs_e->scsID == scsID) {
				QOSMGMT_WARNING("scsID %d already exits\n", scsID);
				status_duple->status = DOT11_SC_DECLINED;
				return BCME_OK;
			}
			scs_e = scs_e->next;
		}

		/* Add this SCS command to the station data base */
		scs_e = MALLOCZ(sizeof(*scs_e));
		if (scs_e == NULL) {
			QOSMGMT_ERROR("Out of memory.\n");
			status_duple->status = DOT11_SC_DECLINED;
			return BCME_OK;
		}

		/* store scs_descr_ie */
		ret = qosmgmt_update_scs_descr_ie(qosmgmt, scs_e, scs_descr_ie,
			scs_descr_ie->len + DOT11_SUB_ELEMENT_HDR_LEN, SCS_ADD_INP);
		if (ret != BCME_OK) {
			QOSMGMT_ERROR("Out of memory.\n");
			status_duple->status = DOT11_SC_DECLINED;
			MFREE(scs_e);
			return BCME_OK;
		}

		scs_e->scsID = scsID;
		scs_e->tclas.param_count = param_count;

		if (QOS_CHAR_VALID(qos_char)) {
			(void)memcpy_s(&scs_e->qos_char, sizeof(scs_e->qos_char),
				&qos_char, sizeof(qos_char));
		}

		if (QOS_CHAR_VALID(scs_e->qos_char)) {
			/* add llapi */
			ret = qosmgmt_scs_apply_llapi(sta_e, scs_e, WL_LSA_CMD_LSA_ADD);
			if (ret != BCME_OK) {
				status_duple->status = DOT11_SC_DECLINED;
				/* delete stored scs descriptor ie */
				qosmgmt_update_scs_descr_ie(qosmgmt, scs_e, NULL, 0, SCS_REMOVE);
				MFREE(scs_e);
				QOSMGMT_ERROR("%s: LSA ADD failed with ret %d\n", macstr, ret);
				return BCME_OK;
			}
			sta_e->scs_count_qoschar++;
		}

		if (TCLAS_VALID(scs_e->tclas)) {
			scs_e->tclas.ver = ver;
			strlcpy(scs_e->tclas.param_str, param_str, sizeof(param_str));
		}

		if (!SCS_ENAB(sta_e->sta_cap)) {
			/* First SCS entry for the station */
			sta_e->sta_cap |= WL_QOSMGMT_SCS;
			if (QOS_CHAR_VALID(scs_e->qos_char)) {
				sta_e->sta_cap |= WL_QOSMGMT_SCS_TRAFFIC_DESC;
			}

			qm_sta_list.scs_sta_count++;
		}

		if (TCLAS_VALID(scs_e->tclas)) {
			/* Make an iptables entry */
			qosmgmt_iptables_scs_cmd(qosmgmt, sta_e, scs_e, IPTABLES_ADD);

			if ((sta_e->scs_count_tclas == 0) &&
				(qosmgmt_scs_check_tclas_state(sta_e,
					QOSMGMT_ENTRY_ADD_IN_PROGRESS) == FALSE)) {
				qm_sta_list.scs_sta_count_tclas++;
			}

			sta_e->scs_count_tclas++;
		}

		scs_e->next = sta_e->scs_list;
		sta_e->scs_list = scs_e;

		scs_e->state = QOSMGMT_ENTRY_ADD_IN_PROGRESS;
		status_duple->status = DOT11_SC_SUCCESS;
		sta_e->scs_count++;
		qm_sta_list.scs_global_count++;
	} else if (req_type == DOT11_SCS_REQ_TYPE_REMOVE ||
		req_type == DOT11_SCS_REQ_TYPE_CHANGE) {

		/* Search existing SCS list for SCS ID match */
		scs_e = sta_e->scs_list;
		while (scs_e) {
			if (scs_e->scsID == scsID)
				break;
			scs_e = scs_e->next;
		}
		/* scs_e can't be NULL unless daemon has restated in between or there is
		 * an error in the station side.
		 */
		if (scs_e == NULL) {
			QOSMGMT_ERROR("ERROR: %s scs ID %d entry does not exists.\n",
				macstr, scsID);
			status_duple->status = DOT11_SC_DECLINED;
			return BCME_OK;
		}

		if (req_type == DOT11_SCS_REQ_TYPE_REMOVE) {
			if (TCLAS_VALID(scs_e->tclas)) {
				sta_e->scs_count_tclas--;
				if (sta_e->scs_count_tclas == 0) {
					ASSERT(qm_sta_list.scs_sta_count_tclas > 0);
					qm_sta_list.scs_sta_count_tclas--;
				}
			}
		}

		if (TCLAS_VALID(scs_e->tclas)) {
			/* Delete existing iptables entry */
			qosmgmt_iptables_scs_cmd(qosmgmt, sta_e, scs_e, IPTABLES_DEL);
		}

		if (req_type == DOT11_SCS_REQ_TYPE_REMOVE) {
			if (QOS_CHAR_VALID(scs_e->qos_char)) {
				/* remove llapi */
				ret = qosmgmt_scs_apply_llapi(sta_e, scs_e, WL_LSA_CMD_LSA_DEL);
				if (ret != BCME_OK) {
					QOSMGMT_ERROR("%s: LSA DEL failed with ret %d\n",
						macstr, ret);
				}
				sta_e->scs_count_qoschar--;
			}
			scs_e->state = QOSMGMT_ENTRY_DEL_IN_PROGRESS;
			status_duple->status = DOT11_SC_TCLAS_PROCESSING_TERMINATED;
		} else if (req_type == DOT11_SCS_REQ_TYPE_CHANGE) {
			/* store scs_descr_ie */
			qosmgmt_update_scs_descr_ie(qosmgmt, scs_e, scs_descr_ie,
				scs_descr_ie->len + DOT11_SUB_ELEMENT_HDR_LEN, SCS_ADD_INP);

			bzero(&tmp_qos_char, sizeof(tmp_qos_char));

			/* remove old llapi */
			if (QOS_CHAR_VALID(scs_e->qos_char)) {
				ret = qosmgmt_scs_apply_llapi(sta_e, scs_e, WL_LSA_CMD_LSA_DEL);
				if (ret != BCME_OK) {
					status_duple->status = DOT11_SC_DECLINED;
					QOSMGMT_ERROR("%s: LSA DEL failed with ret %d\n",
							macstr, ret);

					/* restore scs state */
					qosmgmt_scs_restore(qosmgmt, sta_e, scs_e);
					return BCME_OK;
				}
				(void)memcpy_s(&tmp_qos_char, sizeof(tmp_qos_char),
					&scs_e->qos_char, sizeof(scs_e->qos_char));
				bzero(&scs_e->qos_char, sizeof(scs_e->qos_char));

				sta_e->scs_count_qoschar--;
				if (sta_e->scs_count_qoschar == 0) {
					sta_e->sta_cap &= ~WL_QOSMGMT_SCS_TRAFFIC_DESC;
				}
			}

			if (QOS_CHAR_VALID(qos_char)) {
				/* add new llapi */
				(void)memcpy_s(&scs_e->qos_char, sizeof(scs_e->qos_char),
					&qos_char, sizeof(qos_char));
				ret = qosmgmt_scs_apply_llapi(sta_e, scs_e, WL_LSA_CMD_LSA_ADD);
				if (ret != BCME_OK) {
					status_duple->status = DOT11_SC_DECLINED;
					QOSMGMT_ERROR("%s: req_type:%d failed with ret %d\n",
							macstr, req_type, ret);

					if (QOS_CHAR_VALID(tmp_qos_char)) {
						/* restore scs state */
						(void)memcpy_s(&scs_e->qos_char,
							sizeof(scs_e->qos_char),
							&tmp_qos_char, sizeof(tmp_qos_char));
						qosmgmt_scs_restore(qosmgmt, sta_e, scs_e);
					}
					return BCME_OK;
				}
				sta_e->scs_count_qoschar++;
				sta_e->sta_cap |= WL_QOSMGMT_SCS_TRAFFIC_DESC;
			}

			/* Update SCS data */
			scs_e->tclas.param_count = param_count;
			if (TCLAS_VALID(scs_e->tclas)) {
				scs_e->tclas.ver = ver;
				strlcpy(scs_e->tclas.param_str, param_str, sizeof(param_str));

				/* create an iptables entry */
				qosmgmt_iptables_scs_cmd(qosmgmt, sta_e, scs_e, IPTABLES_ADD);
			}

			scs_e->state = QOSMGMT_ENTRY_REPLACE_IN_PROGRESS;
			status_duple->status = DOT11_SC_SUCCESS;
		}
		if (!TCLAS_VALID(scs_e->tclas)) {
			bzero(&scs_e->tclas, sizeof(scs_e->tclas));
		}
		if (!QOS_CHAR_VALID(scs_e->qos_char)) {
			bzero(&scs_e->qos_char, sizeof(scs_e->qos_char));
		}
	} else {
		QOSMGMT_ERROR("ERROR: [%s] req type %d not supported\n", macstr, req_type);
		status_duple->status = DOT11_SC_INVALID_PARAMS;
	}

	return BCME_OK;
}

int
qosmgmt_process_all_scs_descr(qosmgmt_t *qosmgmt, char *ifname, uint8 *descr_list_ptr,
	uint32 total_descr_len, const uint8 *da, dot11_scs_status_duple_t *scs_status,
	int *num_descr)
{
	int ret = BCME_OK;
	int descr_count = 0;
	uint32 descr_offset;
	char macstr[ETHER_ADDR_STR_LEN];
	dot11_scs_descr_ie_t *scs_descr_ie;
	qm_sta_entry_t *sta_e;

	ether_etoa(da, macstr);

	sta_e = qosmgmt_get_sta_entry(da, ifname, TRUE);

	if (sta_e == NULL) {
		QOSMGMT_ERROR("Out of memory.\n");
		/* In case of AP resource limitation we should send a resp frame with
		 * status code of REQUEST_DECLINED or something similar.
		 * But if memory allocation fails, we can't send any action frame anyways.
		 * Processing of action frame also requires memory allocation.
		 */
		*num_descr = 0;
		return BCME_NOMEM;
	}

	descr_offset = 0;
	while (descr_offset < total_descr_len) {
		if (descr_count >= SCS_NUM_DESCR_PER_REQ_MAX) {
			QOSMGMT_INFO("ignoring descriptors past maximum (%d)\n",
				SCS_NUM_DESCR_PER_REQ_MAX);
			break;
		}
		scs_descr_ie = (dot11_scs_descr_ie_t *) (descr_list_ptr + descr_offset);

		/* Check upper and lower bound of this descriptor len. This descr length can't be
		 * more than available data in the buffer. Meaning upper bound of descr_offset added
		 * to this descr len equal to total_descr_len.
		 */
		descr_offset += (DOT11_SCS_IE_OFFSET + scs_descr_ie->len); /* next descr offset */

		/* Check sanity of scs_descr_ie->len */
		if (scs_descr_ie->len < DOT11_SCS_DATA_LEN_MIN || descr_offset > total_descr_len) {
			QOSMGMT_ERROR("descriptor num %d length %d corrupted (%d:%d)\n",
				descr_count + 1, scs_descr_ie->len, descr_offset, total_descr_len);
			return BCME_BADARG;
		}
		ret = qosmgmt_process_one_scs_descr(qosmgmt, ifname, scs_descr_ie, da,
			&sta_e, &scs_status[descr_count]);
		if (ret != BCME_OK) {
			/* Free station entry if sta_cap is zero */
			qosmgmt_free_sta_entry(sta_e->ea.octet);
			return ret;
		}
		descr_count++;
	}

	QOSMGMT_INFO("Total descriptor count: %d\n", descr_count);
	*num_descr = descr_count;
	return BCME_OK;
}

static int
qosmgmt_update_scs_response_actframe(actframe_entry_t *af_entry, uint8 dialog_token,
	dot11_scs_status_duple_t *scs_status, int count, qosmgmt_af_cb_t func)
{
	wl_af_params_t *af_params;
	wl_action_frame_t *action_frame;
	dot11_scs_res_t *scs_resp;
	char *ioctl_buf = NULL;
	int buflen;
	int i;

	if (af_entry == NULL) {
		QOSMGMT_ERROR("af_entry is null.\n");
		return BCME_ERROR;
	}

	ASSERT(af_entry->actframe_buflen >= WLC_IOCTL_SMLEN);
	ioctl_buf = (char *)af_entry->actframe_buf;

	af_entry->cb_func = func;
	strncpy(ioctl_buf, "actframe", WLC_IOCTL_SMLEN);
	buflen = strlen(ioctl_buf) + 1;

	af_params = (wl_af_params_t *)(ioctl_buf + buflen);
	action_frame = &af_params->action_frame;

	af_params->channel = 0;
	af_params->dwell_time = htod32(-1);
	eacopy(af_entry->stamac.octet, action_frame->da.octet);
	action_frame->packetId = htod32(af_entry->packetId);
	action_frame->len = htod16(DOT11_SCS_RES_HDR_LEN + count * sizeof(dot11_scs_req_t));

	scs_resp = (dot11_scs_res_t *)&action_frame->data[0];
	scs_resp->category = DOT11_ACTION_CAT_QOSMGMT;
	scs_resp->robust_action = DOT11_QOSMGMT_SCS_RES;
	scs_resp->dialog_token = dialog_token;
	scs_resp->count = count;
	(void)memcpy_s(scs_resp->scs_status_list, count * sizeof(dot11_scs_status_duple_t),
		(uint8 *)scs_status, count * sizeof(*scs_status));

	/* update scs descriptor id associated with this frame */
	for (i = 0; i < count; i++) {
		af_entry->descr_id[i] = scs_status[i].scsID;
	}
	af_entry->descr_count = count;

	QOSMGMT_INFO("Action Frame cat: %d rav: %d, dia: %d status duple count: %d\n",
		scs_resp->category, scs_resp->robust_action, scs_resp->dialog_token,
		scs_resp->count);

	return BCME_OK;
}

static void
qosmgmt_scs_per_id_action_done(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	qm_scs_entry_t *scs_e, bool success)
{
	bool sta_scs_tclas_deleted = FALSE;
	bool sta_scs_qoschar_deleted = FALSE;
	bool sta_scs_deleted = FALSE;

	BCM_REFERENCE(sta_scs_tclas_deleted);

	QOSMGMT_INFO(MACF" scs id:%d state:%d %s\n", ETHER_TO_MACF(sta_e->ea),
		scs_e->scsID, scs_e->state, success ? "SUCCEEDED" : "FAILED");

	/* If succeded
	 * 1. Change add-in-progress state to stable.
	 * 2. Delete del-inprogress entries.
	 * If failed change
	 * 1. Delete add-in-progress entries
	 * 2. Change del-in-progress to stable.
	 * TBD: How to complete SCS replace request type?
	 * In case of replace request type, old entry was deleted and new entry was added in the
	 * iptables. In case of failure, we need to revert to old entry. For that we need to save
	 * it somewhere at the time processing of the request. This corner case will be considered
	 * later.
	 */

	if (success) {
		if (scs_e->state == QOSMGMT_ENTRY_ADD_IN_PROGRESS) {
			scs_e->state = QOSMGMT_ENTRY_STABLE;
			qosmgmt_update_scs_descr_ie(qosmgmt, scs_e,
				NULL, 0, SCS_CONFIRM);
		} else if (scs_e->state == QOSMGMT_ENTRY_REPLACE_IN_PROGRESS) {
			scs_e->state = QOSMGMT_ENTRY_STABLE;
			qosmgmt_update_scs_descr_ie(qosmgmt, scs_e,
				NULL, 0, SCS_CONFIRM);
		} else if (scs_e->state == QOSMGMT_ENTRY_DEL_IN_PROGRESS) {
			if (TCLAS_VALID(scs_e->tclas)) {
				sta_scs_tclas_deleted = TRUE;
			}
			if (QOS_CHAR_VALID(scs_e->qos_char)) {
				sta_scs_qoschar_deleted = TRUE;
			}
			sta_scs_deleted = TRUE;
			qosmgmt_scs_entry_del(qosmgmt, sta_e, scs_e);
			scs_e = NULL;
		}
	} else {
		/* Action frame failed */
		QOSMGMT_ERROR("Action frame to "MACF" failed!!\n", ETHER_TO_MACF(sta_e->ea));
		if (scs_e->state == QOSMGMT_ENTRY_ADD_IN_PROGRESS) {
			if (TCLAS_VALID(scs_e->tclas)) {
				sta_e->scs_count_tclas--;
				if (sta_e->scs_count_tclas == 0) {
					ASSERT(qm_sta_list.scs_sta_count_tclas > 0);
					qm_sta_list.scs_sta_count_tclas--;
				}

				/* Action frame failed. Delete this entry from iptables */
				qosmgmt_iptables_scs_cmd(qosmgmt, sta_e, scs_e,
					IPTABLES_DEL);
			}
			if (QOS_CHAR_VALID(scs_e->qos_char)) {
				/* remove llapi */
				if (qosmgmt_scs_apply_llapi(sta_e, scs_e,
						WL_LSA_CMD_LSA_DEL) != BCME_OK) {
					QOSMGMT_ERROR("LSA DEL failed\n");
				}
				sta_e->scs_count_qoschar--;
				sta_scs_qoschar_deleted = TRUE;
			}
			sta_scs_deleted = TRUE;
			qosmgmt_scs_entry_del(qosmgmt, sta_e, scs_e);
			scs_e = NULL;
		} else if (scs_e->state == QOSMGMT_ENTRY_DEL_IN_PROGRESS) {
			scs_e->state = QOSMGMT_ENTRY_STABLE;

			if (TCLAS_VALID(scs_e->tclas)) {
				/* Action frame failed. Add back this entry to iptables */
				qosmgmt_iptables_scs_cmd(qosmgmt, sta_e, scs_e,
					IPTABLES_ADD);

				if (sta_e->scs_count_tclas == 0) {
					qm_sta_list.scs_sta_count_tclas++;
				}

				sta_e->scs_count_tclas++;
			}
			if (QOS_CHAR_VALID(scs_e->qos_char)) {
				/* add llapi */
				if (qosmgmt_scs_apply_llapi(sta_e, scs_e,
						WL_LSA_CMD_LSA_ADD) != BCME_OK) {
					QOSMGMT_ERROR("LSA ADD failed\n");
				}
				sta_e->scs_count_qoschar++;
			}
		} else if (scs_e->state == QOSMGMT_ENTRY_REPLACE_IN_PROGRESS) {
			scs_e->state = QOSMGMT_ENTRY_STABLE;

			/* can't revert to original state */
			QOSMGMT_ERROR("Cannot revert to original state, valid:%d:%d\n",
				TCLAS_VALID(scs_e->tclas), QOS_CHAR_VALID(scs_e->qos_char));
		}
	}

	if (sta_scs_qoschar_deleted &&
		(sta_e->scs_count_qoschar == 0)) {
		sta_e->sta_cap &= ~WL_QOSMGMT_SCS_TRAFFIC_DESC;
	}

	if (sta_scs_deleted &&
		sta_e->scs_list == NULL) {
		ASSERT(qm_sta_list.scs_sta_count != 0);
		ASSERT(sta_e->scs_count_qoschar == 0);
		ASSERT(!SCS_TRAFFIC_DESC_ENAB(sta_e->sta_cap));

		/* For SCS_DEL success / SCS_ADD fail case */
		sta_e->sta_cap &= ~WL_QOSMGMT_SCS;
		qm_sta_list.scs_sta_count--;
	}

	return;
}

static bool
qosmgmt_scs_id_match(qm_scs_entry_t *scs_e, uint8 *descr_id, uint8 descr_count)
{
	uint8 i;
	bool ret = FALSE;

	/* match all scs entries */
	if (descr_count == (uint8)-1) {
		ret = TRUE;
		goto done;
	}

	for (i = 0; i < descr_count; i++) {
		if (scs_e->scsID == descr_id[i]) {
			ret = TRUE;
			break;
		}
	}

done:
	return ret;
}

void
qosmgmt_scs_act_done(qosmgmt_t *qosmgmt, actframe_entry_t *af_entry, bool success,
	bool try_del)
{
	qm_sta_entry_t *sta_e;
	qm_scs_entry_t *scs_e;

	sta_e = qosmgmt_get_sta_entry(af_entry->stamac.octet, NULL, FALSE);

	if (sta_e == NULL) {
		/* A new qosmgmt client requested for SCS, but request was declined because of
		 * unsupported or invalid parameter
		 */
		QOSMGMT_INFO("Station "MACF" doesn't present in the DB\n",
			ETHER_TO_MACF(af_entry->stamac));
		return;
	}

	/* Walk through all SCS entries */
	scs_e = sta_e->scs_list;

	while (scs_e) {
		qm_scs_entry_t *next = scs_e->next;

		if (scs_e->state == QOSMGMT_ENTRY_STABLE) {
			scs_e = next;
			continue;
		}

		if (qosmgmt_scs_id_match(scs_e, af_entry->descr_id, af_entry->descr_count)) {
			qosmgmt_scs_per_id_action_done(qosmgmt, sta_e, scs_e, success);
		}

		scs_e = next;
	}

	if (try_del == TRUE) {
		/* Free station entry if sta_cap is zero (once, after all SCS updates) */
		qosmgmt_free_sta_entry(af_entry->stamac.octet);
	}
}

int
qosmgmt_process_scs_request(qosmgmt_t *qosmgmt, char *ifname, const uint8 *da,
	void *data, uint32 datalen)
{
	dot11_scs_req_t *req_act_fr;
	dot11_scs_status_duple_t scs_status[SCS_NUM_DESCR_PER_REQ_MAX];
	int num_descr = 0;
	actframe_entry_t *af_entry;
	int ret;

	if (datalen < sizeof(*req_act_fr)) {
		return BCME_BADARG;
	}

	req_act_fr = (dot11_scs_req_t *)data;

	ret = qosmgmt_process_all_scs_descr(qosmgmt, ifname, req_act_fr->data,
		datalen - DOT11_SCS_REQ_HDR_LEN, da, scs_status, &num_descr);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("ERROR: ret: %d\n", ret);
		return ret;
	}

	if (qosmgmt_is_scs_disallowed(qosmgmt, da) == FALSE) {
#ifdef BCM_QOSMGMT_MULTIAP
		/* Copy scs descriptors one by one */
		uint8 *buf;

		if ((buf = MALLOCZ(datalen - DOT11_SCS_REQ_HDR_LEN))) {
			uint32 buf_pos = 0;
			uint32 descr_offset = 0;

			for (int i = 0; i < num_descr; i++) {
				dot11_scs_descr_ie_t *scs_descr_ie =
					(dot11_scs_descr_ie_t *) (req_act_fr->data + descr_offset);
				uint32 scs_descr_len = DOT11_SCS_IE_OFFSET + scs_descr_ie->len;

				if (scs_descr_ie->req_type == DOT11_SCS_REQ_TYPE_REMOVE ||
					scs_status[i].status == DOT11_SC_SUCCESS) {
					if (memcpy_s(buf + buf_pos,
						(datalen - DOT11_SCS_REQ_HDR_LEN - buf_pos),
						scs_descr_ie, scs_descr_len) != 0) {

						QOSMGMT_ERROR("memcpy_s error\n");
						break;
					}
					buf_pos += scs_descr_len;
				}

				descr_offset += scs_descr_len; /* next descr offset */
			}

			if (buf_pos > 0) {
				qosmgmt_send_wbd_ipc_scs_success(qosmgmt, buf, buf_pos,
					(uchar *)da);
			}
			MFREE(buf);
		}
#endif /* BCM_QOSMGMT_MULTIAP */
	}

	/* allocate entry for SCS resp actframe */
	af_entry = qosmgmt_add_actframe_entry(qosmgmt, ifname, da, QOSMGMT_SCS);
	if (!af_entry) {
		QOSMGMT_ERROR("No memory\n");
		return BCME_NOMEM;
	}

	/* update SCS resp actframe buffer for the sta */
	qosmgmt_update_scs_response_actframe(af_entry, req_act_fr->dialog_token, scs_status,
		num_descr, qosmgmt_scs_act_done);

	/* transmit SCS resp actframe */
	qosmgmt_send_actionframe_entry(qosmgmt, af_entry);

	return BCME_OK;
}

int
qosmgmt_iptables_scs_del_all(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e)
{
	qm_scs_entry_t *scs_e;

	scs_e = sta_e->scs_list;
	while (scs_e) {
		if (TCLAS_VALID(scs_e->tclas)) {
			sta_e->scs_count_tclas--;
			if (sta_e->scs_count_tclas == 0) {
				ASSERT(qm_sta_list.scs_sta_count_tclas > 0);
				qm_sta_list.scs_sta_count_tclas--;
			}
			qosmgmt_iptables_scs_cmd(qosmgmt, sta_e, scs_e, IPTABLES_DEL);
		}

		if (QOS_CHAR_VALID(scs_e->qos_char)) {
			/* remove llapi */
			qosmgmt_scs_apply_llapi(sta_e, scs_e, WL_LSA_CMD_LSA_DEL);
			sta_e->scs_count_qoschar--;
		}
		scs_e = qosmgmt_scs_entry_del(qosmgmt, sta_e, scs_e);
	}

	ASSERT(sta_e->scs_count == 0);
	return BCME_OK;
}

int
qosmgmt_iptables_scs_del_all_sig(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e)
{
	qm_scs_entry_t *scs_e;

	scs_e = sta_e->scs_list;
	while (scs_e) {
		if (TCLAS_VALID(scs_e->tclas)) {
			qosmgmt_iptables_scs_cmd(qosmgmt, sta_e, scs_e, IPTABLES_DEL);
		}

		if (QOS_CHAR_VALID(scs_e->qos_char)) {
			/* remove llapi */
			qosmgmt_scs_apply_llapi(sta_e, scs_e, WL_LSA_CMD_LSA_DEL);
		}
		scs_e = scs_e->next;
	}

	return BCME_OK;
}

void
qosmgmt_clear_scs_iptables_all_entries(qosmgmt_t *qosmgmt)
{
	int i;
	qm_sta_entry_ll_t *sta_ll;
	qm_sta_entry_t *sta_e;

	if (qm_sta_list.scs_sta_count_tclas == 0) {
		/* Nothing to clear */
		return;
	}

	/* Delete all scs entries from database and iptables */
	QOSMGMT_INFO("Delete all SCS entries\n");

	for (i = 0; i < QM_HASH_TABLE_SIZE; i++) {
		sta_ll = qm_sta_list.hash_table[i];
		while (sta_ll != NULL) {
			sta_e = sta_ll->sta_e;
			if (SCS_ENAB(sta_e->sta_cap)) {
				/* clear SCS cap */
				sta_e->sta_cap &= ~(WL_QOSMGMT_SCS);

				qm_sta_list.scs_sta_count--;

				/* Delete SCS iptables entry */
				qosmgmt_iptables_scs_del_all(qosmgmt, sta_e);
			}
			/* Free station entry if sta_cap is zero */
			sta_ll = qosmgmt_free_sta_entry(sta_ll->ea.octet);
		}
	}
	if (qm_sta_list.scs_sta_count != 0) {
		QOSMGMT_ERROR("SCS Station list is corrupted\n");
		ASSERT(0);
	}
}

static void
qosmgmt_iptables_scs_del_sta(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	dot11_scs_status_duple_t *scs_status, int *status_cnt)
{
	qm_scs_entry_t *scs_e;
	int i;

	scs_e = sta_e->scs_list;
	*status_cnt = 0;
	i = 0;
	while (scs_e) {
		if (scs_e->state != QOSMGMT_ENTRY_DEL_IN_PROGRESS) {
			if (TCLAS_VALID(scs_e->tclas)) {
				sta_e->scs_count_tclas--;
				if (sta_e->scs_count_tclas == 0) {
					ASSERT(qm_sta_list.scs_sta_count_tclas > 0);
					qm_sta_list.scs_sta_count_tclas--;
				}
				qosmgmt_iptables_scs_cmd(qosmgmt, sta_e, scs_e, IPTABLES_DEL);
			}

			if (QOS_CHAR_VALID(scs_e->qos_char)) {
				/* remove llapi */
				qosmgmt_scs_apply_llapi(sta_e, scs_e, WL_LSA_CMD_LSA_DEL);
				sta_e->scs_count_qoschar--;
			}

			scs_e->state = QOSMGMT_ENTRY_DEL_IN_PROGRESS;
		}

		scs_status[i].scsID = scs_e->scsID;
		scs_status[i].status = DOT11_SC_TCLAS_PROCESSING_TERMINATED;
		(*status_cnt)++;
		i++;
		scs_e = scs_e->next;
	}
}

actframe_entry_t *
qosmgmt_scs_terminate(qosmgmt_t *qosmgmt, struct ether_addr ea)
{
	qm_sta_entry_t *sta_e;
	actframe_entry_t *af_entry = NULL;
	dot11_scs_status_duple_t scs_status[SCS_NUM_DESCR_PER_REQ_MAX];
	int status_cnt;

	sta_e = qosmgmt_get_sta_entry(ea.octet, NULL, FALSE);

	if (!sta_e) {
		QOSMGMT_ERROR("Sta: "MACF" is not a QoS Management client\n",
			ETHER_TO_MACF(*(struct ether_addr *)&ea));
		goto done;
	}
	if (!sta_e->scs_list) {
		QOSMGMT_ERROR("Sta: "MACF" is not a SCS client\n",
			ETHER_TO_MACF(*(struct ether_addr *)&ea));
		goto done;
	}

	/* Now clean up iptables and station database */
	qosmgmt_iptables_scs_del_sta(qosmgmt, sta_e, scs_status, &status_cnt);

	/* skip sending scs terminate frame on remote interface */
	if (!strncmp(sta_e->ifname, REMOTE_IFNAME, strlen(REMOTE_IFNAME))) {
		goto done;
	}

	/* Send action frame to the station */
	/* allocate entry for SCS resp actframe */
	af_entry = qosmgmt_add_actframe_entry(qosmgmt, sta_e->ifname, ea.octet, QOSMGMT_SCS);
	if (!af_entry) {
		QOSMGMT_ERROR("No memory\n");
		return NULL;
	}
	/* update SCS resp actframe buffer for the sta */
	qosmgmt_update_scs_response_actframe(af_entry, 0, scs_status, status_cnt, NULL);

	/* transmit SCS resp actframe */
	qosmgmt_send_actionframe_entry(qosmgmt, af_entry);

	/* scs descriptor count zero to delete all entries */
	af_entry->descr_count = (uint8)-1;

done:
	return af_entry;
}

int
qosmgmt_scs_user_cmd(FILE *fp, qosmgmt_t *qosmgmt)
{
	char macstr[ETHER_ADDR_STR_LEN];
	uint8 scsID;
	int status_count = 0;
	int i;
	uint16 status_code;
	char status_str[64];
	dot11_scs_status_duple_t scs_status[SCS_NUM_DESCR_PER_REQ_MAX];
	struct ether_addr ea;
	qm_sta_entry_t *sta_e;
	qm_scs_entry_t *scs_e;
	actframe_entry_t *af_entry;
	char c;

	if (fp == NULL) {
		goto fail;
	}

	if (fscanf(fp, " %17s", macstr) != 1) {
		goto fail;
	}

	if (!ether_atoe(macstr, ea.octet)) {
		QOSMGMT_ERROR("Mac address format is incorrect: %s\n", macstr);
		goto fail;
	}
	if ((fscanf(fp, " %c ", &c) != 1) || (c != '=')) {
		goto fail;
	}

	QOSMGMT_INFO("Unsolicited SCS Resp for %s\n", macstr);
	while (fp) {
		if (fscanf(fp, "%hhu %*c %63s", &scsID, status_str) != 2) {
			break;
		}
		if (!strncmp(status_str, "TCLAS_RESOURCES_EXHAUSTED",
			sizeof("TCLAS_RESOURCES_EXHAUSTED") - 1)) {
				status_code = DOT11_SC_TCLAS_RESOURCES_EXHAUSTED;
		} else if (!strncmp(status_str, "TCLAS_PROCESSING_TERMINATED_INSUFFICIENT_QOS",
			sizeof("TCLAS_PROCESSING_TERMINATED_INSUFFICIENT_QOS") - 1)) {
				status_code = DOT11_SC_TCLAS_PROCESSING_TERMINATED_INSUFFICIENT_QOS;
		} else if (!strncmp(status_str, "TCLAS_PROCESSING_TERMINATED_POLICY_CONFLICT",
			sizeof("TCLAS_PROCESSING_TERMINATED_POLICY_CONFLICT") - 1)) {
				status_code = DOT11_SC_TCLAS_PROCESSING_TERMINATED_POLICY_CONFLICT;
		} else if (!strncmp(status_str, "TCLAS_PROCESSING_TERMINATED",
			sizeof("TCLAS_PROCESSING_TERMINATED") - 1)) {
				status_code = DOT11_SC_TCLAS_PROCESSING_TERMINATED;
		} else {
			QOSMGMT_ERROR("Status code:%s not supported\n", status_str);
			goto fail;
		}

		if (status_count >= SCS_NUM_DESCR_PER_REQ_MAX) {
			QOSMGMT_ERROR("Too many SCS status duples, max %d\n",
				SCS_NUM_DESCR_PER_REQ_MAX);
			break;
		}
		scs_status[status_count].scsID = scsID;
		scs_status[status_count].status = status_code;
		QOSMGMT_INFO("count: %d, scsID: %d, status: %d\n", status_count + 1,
			scs_status[status_count].scsID, scs_status[status_count].status);
		status_count++;
	}

	if (status_count == 0) {
		goto fail;
	}

	sta_e = qosmgmt_get_sta_entry(ea.octet, NULL, FALSE);

	if (!sta_e) {
		QOSMGMT_ERROR("Sta: %s is not a QoS Management client\n", macstr);
		return BCME_ERROR;
	}

	if (!sta_e->scs_list) {
		QOSMGMT_ERROR("Sta: %s is not a SCS client\n", macstr);
		return BCME_ERROR;
	}

	/* Before removing SCS entries one by one from the list, make sure that all scsID from
	 * user command are present in the station database. Otherwise we may run into a case
	 * where some entries are removed then we found one entry which does not exist and
	 * command failed. No partial success is supported.
	 */
	for (i = 0; i < status_count; i++) {
		scsID = scs_status[i].scsID;
		scs_e = sta_e->scs_list;
		while (scs_e)
		{
			if (scs_e->scsID == scsID) {
				break;
			}
			scs_e = scs_e->next;
		}
		if (!scs_e) {
			QOSMGMT_ERROR("SCS ID: %d does not exists\n", scsID);
			return BCME_ERROR;
		}
	}

	/* Now clean up iptables and station database */
	for (i = 0; i < status_count; i++) {
		scsID = scs_status[i].scsID;
		scs_e = sta_e->scs_list;
		while (scs_e)
		{
			if (scs_e->scsID == scsID) {
				if (TCLAS_VALID(scs_e->tclas)) {
					sta_e->scs_count_tclas--;
					if (sta_e->scs_count_tclas == 0) {
						ASSERT(qm_sta_list.scs_sta_count_tclas > 0);
						qm_sta_list.scs_sta_count_tclas--;
					}
					/* Delete existing iptables entry */
					qosmgmt_iptables_scs_cmd(qosmgmt, sta_e, scs_e,
						IPTABLES_DEL);
				}

				if (QOS_CHAR_VALID(scs_e->qos_char)) {
					/* remove llapi */
					qosmgmt_scs_apply_llapi(sta_e, scs_e, WL_LSA_CMD_LSA_DEL);
					sta_e->scs_count_qoschar--;
				}

				scs_e->state = QOSMGMT_ENTRY_DEL_IN_PROGRESS;
				break;
			}
			scs_e = scs_e->next;
		}
	}

	/* Send action frame to the station */
	/* allocate entry for SCS resp actframe */
	af_entry = qosmgmt_add_actframe_entry(qosmgmt, sta_e->ifname, ea.octet, QOSMGMT_SCS);
	if (!af_entry) {
		QOSMGMT_ERROR("No memory\n");
		return BCME_NOMEM;
	}

	/* update SCS resp actframe buffer for the sta */
	qosmgmt_update_scs_response_actframe(af_entry, 0, scs_status, status_count,
		qosmgmt_scs_act_done);

	/* transmit SCS resp actframe */
	qosmgmt_send_actionframe_entry(qosmgmt, af_entry);

	return BCME_OK;

fail:
	QOSMGMT_ERROR("Incorrect command format. Follow this format:\n");
	QOSMGMT_ERROR("scs-resp <mac-addr> = <scsID>, <status>; <scsID>, <status>;\n");
	return BCME_ERROR;
}

int
qosmgmt_scs_apply_llapi(qm_sta_entry_t *sta_e, qm_scs_entry_t *scs_e, uint16 cmd_id)
{
	char macstr[ETHER_ADDR_STR_LEN];
	int ret = BCME_OK;
	ll_api_dir_t dir = LSA_NO_DIR;
	qm_lsa_api_params_t lsa_api_params;
	qosmgmt_t *qosmgmt = &g_qosmgmt;
	int16 ac;

	ASSERT(QOS_CHAR_VALID(scs_e->qos_char));

	bzero(&lsa_api_params, sizeof(lsa_api_params));

	ether_etoa((uint8 *)&sta_e->ea, macstr);

	if (QOS_CHAR_DIR(scs_e->qos_char) == DOT11_QOS_CHAR_DIR_UL) {
		dir = LSA_UL;
	} else if (QOS_CHAR_DIR(scs_e->qos_char) == DOT11_QOS_CHAR_DIR_DL) {
		dir = LSA_DL;
	} else {
		QOSMGMT_ERROR("Unsupported direction:%d\n", QOS_CHAR_DIR(scs_e->qos_char));
		return BCME_ERROR;
	}

	if ((cmd_id == WL_LSA_CMD_LSA_ADD) &&
		qosmgmt_get_llapi_entry(sta_e, dir, QOS_CHAR_TID(scs_e->qos_char))) {
		QOSMGMT_ERROR("skipping scsID:%d, tid:%d, dir:%d, applied:%d\n",
			scs_e->scsID, QOS_CHAR_TID(scs_e->qos_char),
			QOS_CHAR_DIR(scs_e->qos_char), scs_e->qos_char.applied);

		/* LLAPI with same DIR+TID exists */
		scs_e->qos_char.applied = FALSE;
		return BCME_OK;
	}
	if ((cmd_id == WL_LSA_CMD_LSA_DEL) &&
		(scs_e->qos_char.applied == FALSE)) {
		return BCME_OK;
	}

	/* only AC_VO and AC_VI supported for SCS_QOSCHAR / Timedtrigger */
	ac = WME_PRIO2AC(QOS_CHAR_TID(scs_e->qos_char));
	if ((dir == LSA_UL) && !((ac == AC_VO) || (ac == AC_VI))) {
		QOSMGMT_ERROR("Unsupported tid:%d for UL QOSCHAR\n", QOS_CHAR_TID(scs_e->qos_char));
		return BCME_ERROR;
	}

	QOSMGMT_INFO("ifname:%s mac:%s cmd:%d min:%d max:%d rate:%d dir:%d tid:%d\n",
		sta_e->ifname, macstr, cmd_id, scs_e->qos_char.min_srv_interval,
		scs_e->qos_char.min_srv_interval, scs_e->qos_char.min_data_rate,
		dir, QOS_CHAR_TID(scs_e->qos_char));

	eacopy(sta_e->ea.octet, lsa_api_params.ea.octet);
	lsa_api_params.dir = dir;
	lsa_api_params.tid = QOS_CHAR_TID(scs_e->qos_char);
	lsa_api_params.min_servintrvl = scs_e->qos_char.min_srv_interval;
	lsa_api_params.max_servintrvl = scs_e->qos_char.max_srv_interval;
	lsa_api_params.mean_datarate = scs_e->qos_char.min_data_rate;
	lsa_api_params.src_id = LL_API_SCS;
	lsa_api_params.force = FALSE;

	if ((dir == LSA_UL) && wfa_mode) {
		/* double mean datarate */
		lsa_api_params.mean_datarate *= WFA_DATARATE_MUTLIPLIER;

		/* limit min/max service interval */
		if (lsa_api_params.min_servintrvl > WFA_MINIMUM_SERVINTRVL) {
			lsa_api_params.min_servintrvl = WFA_MINIMUM_SERVINTRVL;
		}
		if (lsa_api_params.max_servintrvl > WFA_MINIMUM_SERVINTRVL) {
			lsa_api_params.max_servintrvl = WFA_MINIMUM_SERVINTRVL;
		}
	}

	ret = qosmgmt_apply_llparams(qosmgmt, cmd_id, &lsa_api_params);
	if (cmd_id == WL_LSA_CMD_LSA_DEL) {
		if (ret == BCME_OK) {
			/* restore any LLAPI for other SCS of same DIR+TID */
			qosmgmt_scs_restore_other_scs_llapi(sta_e, scs_e);
		}

		/*
		 * if the driver rejects LSA_DEL (e.g. SCB already freed
		 * during STA disassoc), leaving qos_char.applied TRUE
		 * would lead to the assert in qosmgmt_scs_entry_del().
		 */
		scs_e->qos_char.applied = FALSE;
	} else if (ret == BCME_OK) {
		/* LSA_ADD successful */
		scs_e->qos_char.applied = TRUE;
	}

	return ret;
}

bool
qosmgmt_get_scs_disallowed_list(qosmgmt_t *qosmgmt)
{
	bool ret = FALSE;
	char *nvram_val;
	int length;

	if (qosmgmt->scs_disallowed_list) {
		MFREE(qosmgmt->scs_disallowed_list);
	}

	nvram_val = nvram_safe_get(NVRAM_SCS_DISALLOWED_LIST);
	if (nvram_val[0] != '\0') {
		length = strlen(nvram_val) + 1;

		qosmgmt->scs_disallowed_list = MALLOCZ(length);
		if (qosmgmt->scs_disallowed_list == NULL) {
			QOSMGMT_ERROR("Out of memory\n");
			goto end;
		}

		strlcpy(qosmgmt->scs_disallowed_list, nvram_val, length);
		QOSMGMT_INFO("SCS disallowed list : %s\n", qosmgmt->scs_disallowed_list);
	}
	ret = TRUE;
end:
	return ret;
}

static bool
qosmgmt_is_scs_disallowed(qosmgmt_t *qosmgmt, const uint8 *da)
{
	bool ret = FALSE;
	char macaddr[ETHER_ADDR_STR_LEN], *macnext;
	struct ether_addr mac_addr;

	if (qosmgmt->scs_disallowed_list == NULL) {
		return ret;
	}

	foreach(macaddr, qosmgmt->scs_disallowed_list, macnext) {
		if (!ether_atoe(macaddr, (uchar *)&mac_addr)) {
			QOSMGMT_ERROR("Invalid mac address (%s)\n", macaddr);
			continue;
		}

		/* Wildcard or exact match */
		if (ETHER_ISBCAST(mac_addr.octet) || !eacmp(mac_addr.octet, da)) {
			QOSMGMT_INFO("SCS is disallowed for STA:"MACF"\n",
				ETHER_TO_MACF(*(struct ether_addr *)da));
			ret = TRUE;
			break;
		}
	}

	return ret;
}
