/*
 * QoS Management - DSCP policy include file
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
 * $Id: qm_dscp.h $
 */

#ifndef _qm_dscp_h_
#define _qm_dscp_h_

/* The length of a DSCP Policy Request frame should not exceed 1500 octets */
#define QOSMGMT_POLICY_REQ_MAXSIZE		(1500u)

/* Once sta have rejected a policy, wait for 10 second -
 * before including in next policy request
 */
#define QOSMGMT_POLICY_WAIT_PERIOD		(10u) /* 10 second */

/* Typical nvram name = <IFNAME>_dscp_policy_<ID> => wl0.1_dscp_policy_127 */
#define QOSMGMT_POLICY_NVRAM_NAME_MAXSIZE	(IFNAMSIZ + 17u)

#define QOSMGMT_POLICY_MAX_DOMAIN_NAME		(255u + 1u)

/* NVRAM_VAL = "34;6,fe80::aa5e:45ff:feeb:e2cd,fe80::290:4cff:fe40:90e,7000,6000,17;-1;-1;"
 * MAX_NVRAM_VAL_SIZE = DSCP_SIZE + TCLAS_IPV6_SIZE + PORT_SIZE + DOMAIN_SIZE
 */
#define QOSMGMT_POLICY_MAX_DSCP_SIZE		(2u + 1u)
#define QOSMGMT_POLICY_MAX_TCLAS_SIZE		(3u + INET6_ADDRSTRLEN + \
		INET6_ADDRSTRLEN + 5u + 5u + 3u + 6u)
#define QOSMGMT_POLICY_MAX_PORT_SIZE		(5u + 5u + 2u)
#define QOSMGMT_POLICY_MAX_DOMAIN_SIZE		(QOSMGMT_POLICY_MAX_DOMAIN_NAME)
#define QOSMGMT_POLICY_MAX_NVRAM_SIZE		(QOSMGMT_POLICY_MAX_DSCP_SIZE + \
		QOSMGMT_POLICY_MAX_TCLAS_SIZE + QOSMGMT_POLICY_MAX_PORT_SIZE + \
		QOSMGMT_POLICY_MAX_DOMAIN_SIZE + 1u)

#define QOSMGMT_POLICYID_MIN 1u
#define QOSMGMT_POLICYID_MAX 255u
/* max no. of policies supported per STA is 8.
 * 4bytes per policyid (3 bytes + null termination)
 * 8*4 + 1 byte for null termination + 2 bytes extra buffer.
 */
#define QOSMGMT_POLICIES_MAX_BUFSIZE 35u

typedef enum qosmgmt_policy_attr_type {
	QOSMGMT_POLICY_TYPE_TCLAS_V4	= 0x1,
	QOSMGMT_POLICY_TYPE_TCLAS_V6	= 0x2,
	QOSMGMT_POLICY_TYPE_PORT	= 0x4,
	QOSMGMT_POLICY_TYPE_DOMAIN	= 0x8
} qosmgmt_policy_attr_type_t;

typedef struct qosmgmt_policy_port_range {
	uint16 start_port;
	uint16 end_port;
} qosmgmt_policy_port_range_t;

typedef struct qm_dscp_params {
	struct ether_addr	ea;	/* sta mac */
	char policy_id[QOSMGMT_POLICIES_MAX_BUFSIZE]; /* policy ids buf */
} qm_dscp_params_t;

typedef struct qosmgmt_policy {
	struct qosmgmt_policy *next;
	char nvram_name[QOSMGMT_POLICY_NVRAM_NAME_MAXSIZE];

	char ifname[IFNAMSIZ];
	uint8 policy_id;
	uint8 dscp_val;
	uint8 flag;
	dot11_tclas_fc_t tclas;
	qosmgmt_policy_port_range_t port;
	char domain_name[QOSMGMT_POLICY_MAX_DOMAIN_NAME];
} qosmgmt_policy_t;

typedef enum qosmgmt_user_reqtype {
	QOSMGMT_POLICY_REQUEST_ADD	= 1,
	QOSMGMT_POLICY_REQUEST_REMOVE	= 2,
	QOSMGMT_POLICY_REQUEST_RESET	= 3,
	QOSMGMT_POLICY_REQUEST_LAST	= 3
} qosmgmt_user_reqtype_t;

int qosmgmt_policy_user_cmd_cli(qosmgmt_t *qosmgmt, void *pkt, int bytes);

int qosmgmt_policy_restore_sta_cap(qosmgmt_t *qosmgmt, char *ifname);

void qosmgmt_policy_update_entries(qosmgmt_t *qosmgmt, char *ifname);

int qosmgmt_policy_assoc_update(qosmgmt_t *qosmgmt, char *ifname, const uint8 *da, bool flag);

void qosmgmt_policy_dump_entries();

void qosmgmt_policy_del_all(qm_sta_entry_t *sta_e);

int qosmgmt_send_dscp_policy(qosmgmt_t *qosmgmt, char *ifname, const uint8 *da);

void qosmgmt_policy_process_query(qosmgmt_t *qosmgmt, char *ifname,
  const uint8 *da, void *data, int len);

void qosmgmt_policy_process_resp(qosmgmt_t *qosmgmt, char *ifname,
  const uint8 *da, void *data, int len);

int qosmgmt_policy_send_request(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e, uint8 dialog_token,
	bool reset, bool del_aframe, bool send_data, void *cmd_data, int cmd_data_len);
#endif /* _qm_dscp_h_ */
