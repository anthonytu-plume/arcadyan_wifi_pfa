/*
 * QoS Management - scs include file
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
 * $Id: qm_scs.h $
 */

#ifndef _qm_scs_h_
#define _qm_scs_h_

#include "qm_main.h"

#define TCLAS_VALID(t) ((t).param_count != 0)
#ifdef BCM_QOSMGMT_R3
#define QOS_CHAR_VALID(q) ((q).valid == TRUE)
#define QOS_CHAR_UL(q)	(((q).ctrl_info & DOT11_QOS_CHAR_DIR_MASK) == DOT11_QOS_CHAR_DIR_UL)
#define QOS_CHAR_DL(q)	(((q).ctrl_info & DOT11_QOS_CHAR_DIR_MASK) == DOT11_QOS_CHAR_DIR_DL)
#define QOS_CHAR_DIR(q)	(((q).ctrl_info & DOT11_QOS_CHAR_DIR_MASK) >> DOT11_QOS_CHAR_DIR_SHIFT)
#define QOS_CHAR_TID(q)	(((q).ctrl_info & DOT11_QOS_CHAR_TID_MASK) >> DOT11_QOS_CHAR_TID_SHIFT)
#define QOS_CHAR_UP(q)	(((q).ctrl_info & DOT11_QOS_CHAR_UP_MASK) >> DOT11_QOS_CHAR_UP_SHIFT)
#else
#define QOS_CHAR_VALID(q) (FALSE)
#define QOS_CHAR_UL(q)	(FALSE)
#define QOS_CHAR_DL(q)	(FALSE)
#define QOS_CHAR_DIR(q)	(0)
#define QOS_CHAR_TID(q)	(0)
#define QOS_CHAR_UP(q)	(0)
#define TLV_EXT_HDR_LEN	3u /* extended IE header length */
#endif /* BCM_QOSMGMT_R3 */

#define SCS_NUM_DESCR_PER_REQ_MAX	16
#define SCS_FC10_UDP_FILTER_SIZE	12
#define SCS_FC10_ESP_FILTER_SIZE	4

enum {
	SCS_ADD_INP = 0,
	SCS_CONFIRM = 1,
	SCS_REMOVE = 2
};

#define NFT_COMMENT_LEN		64
#define SCS_CMD_STR_LEN		SCS_PARAM_STR_LEN + NFT_COMMENT_LEN + 64
#define SPI_SIZE	4

int qosmgmt_process_scs_request(qosmgmt_t *qosmgmt, char *ifname, const uint8 *da,
	void *data, uint32 datalen);
int qosmgmt_iptables_scs_del_all(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e);
int qosmgmt_iptables_scs_del_all_sig(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e);
void qosmgmt_clear_scs_iptables_all_entries(qosmgmt_t *qosmgmt);
int qosmgmt_scs_user_cmd(FILE *fp, qosmgmt_t *qosmgmt);

int qosmgmt_scs_apply_llapi(qm_sta_entry_t *sta_e, qm_scs_entry_t *scs_e, uint16 cmd_id);

int qosmgmt_process_all_scs_descr(qosmgmt_t *qosmgmt, char *ifname, uint8 * descr_list_ptr,
	uint32 total_descr_len, const uint8 *da, dot11_scs_status_duple_t *scs_status,
	int *num_descr);

void qosmgmt_scs_act_done(qosmgmt_t *qosmgmt, struct ether_addr stamac, bool success, bool try_del);
int qosmgmt_scs_terminate(qosmgmt_t *qosmgmt, struct ether_addr ea);
bool qosmgmt_get_scs_disallowed_list(qosmgmt_t *qosmgmt);

#ifdef SUPPORT_NF_TABLES
#define PARAM_PREFIX	" "
#define SRC_IP_STR(ver_ptr)	(*ver_ptr == 4 ? " ip saddr" : " ip6 saddr")
#define DST_IP_STR(ver_ptr)	(*ver_ptr == 4 ? " ip daddr" : " ip6 daddr")
#define UDP_PROTOCOL_STR	""
#define TCP_PROTOCOL_STR	""
#define SRC_PORT_STR		" sport"
#define DST_PORT_STR		" dport"
#define SCS_FILTER_STR		" scs"
#define ESP_SPI_STR		" esp spi "
/* Innner header is after L4 transport level header. Start checking at offset 0 for next 32 bits */
#define UDP_SPI_STR		" skiplog @ih,0,32 "
#define UP_SET_STR		" up-set"
#define SCS_ADD_PREFIX_V1(ver)   (ver == 4 ? "nft add rule ip ip_mangle scs-rules" :\
					"nft add rule ip6 ip6_mangle scs-rules")
#define SCS_DEL_PREFIX_V1(ver)   (ver == 4 ? "nft delete rule ip ip_mangle" :\
					"nft delete rule ip6 ip6_mangle")
#define SCS_ADD_PREFIX_V2(ver)	"nft add rule bridge br_filter scs-rules"
#define SCS_DEL_PREFIX_V2(ver)	"nft delete rule bridge br_filter"
#define SCS_POSTFIX		" counter return"
#else
#define SRC_IP_STR(ver_ptr)	" -s"
#define DST_IP_STR(ver_ptr)	" -d"
#define UDP_PROTOCOL_STR	" -p udp"
#define TCP_PROTOCOL_STR	" -p tcp"
#define PARAM_PREFIX		" --"
#define SRC_PORT_STR		" --sport"
#define DST_PORT_STR		" --dport"
#define SCS_FILTER_STR		" -m scs"
#define ESP_SPI_STR		" --espspi "
#define UDP_SPI_STR		" --udpesp "
#define UP_SET_STR		" --up-set"
#define SCS_ADD_PREFIX(ver)	(ver == 4 ? "iptables -w 5 -t mangle -A SCS-RULES" :\
				"ip6tables -w 5 -t mangle -A SCS-RULES")
#define SCS_DEL_PREFIX(ver)	(ver == 4 ? "iptables -w 5 -t mangle -D SCS-RULES" :\
			"ip6tables -w 5 -t mangle -D SCS-RULES")
#define SCS_POSTFIX		" -j RETURN"
#endif /* SUPPORT_NF_TABLES */

#endif /* _qm_scs_h_ */
