/*
 * QoS Management - Dynamic Analytics Reporting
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
 * $Id: qm_dar.h 878488 2026-09-03 13:34:50Z $
 */

#ifndef _qm_dar_h_
#define _qm_dar_h_

#define QM_DAR_SUBCMD_LEN	32u
/* MAX Thresh params: 8(TIDS) * 3(Links) * 4(Request_type-Histogram) */
#define QM_DAR_MAX_THRESHOLDS	96u

#define DAR_ROLE_INITIATOR		0u
#define DAR_ROLE_RESPONDER		1u

typedef struct qm_dar_params {
	char subcmd[QM_DAR_SUBCMD_LEN];		/* sub-command name, e.g. "latency_stat" */
	uint8 request_id;			/* request id */
	uint8 role;				/* role: 0=Initiator, 1=Responder */
	uint8 request_type;			/* request type */
	struct ether_addr ea;			/* sta mac */
	uint16 measurement_duration;		/* measurement duration in ms */
	uint16 number_of_measurements;		/* number of measurements */
	uint16 parameter_presence_bitmap;	/* parameter presence bitmap */
	uint8 report_type;			/* report type */
	uint8 report_granularity;		/* report granularity */
	uint16 report_granularity_bitmap;	/* report granularity bitmap */
	uint8 link_granularity;			/* link granularity */
	uint8 link_granularity_bitmap;		/* link granularity bitmap */
	uint8 num_thresholds;			/* num thresholds */
	uint32 thresholds[QM_DAR_MAX_THRESHOLDS];	/* thresholds */
} qm_dar_params_t;

int qosmgmt_dar_user_cmd_cli(qosmgmt_t *qosmgmt, void *pkt, int bytes);

int qosmgmt_dar_process_request(qosmgmt_t *qosmgmt, char *ifname,
	const uint8 *da, void *data, int datalen);

int qosmgmt_dar_process_response(qosmgmt_t *qosmgmt, char *ifname,
	const uint8 *da, void *data, int datalen);

int qosmgmt_dar_process_report(qosmgmt_t *qosmgmt, char *ifname,
	const uint8 *da, void *data, int datalen);

void qosmgmt_dar_del_all(qm_sta_entry_t *sta_e);

int qosmgmt_dar_assoc_update(qosmgmt_t *qosmgmt, char *ifname,
	const uint8 *da);

int qosmgmt_dar_reload_terminate_sta(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e);

/* DAR latency histogram: 8 bins, lower bounds (ms). Used for telemetry_cfg when DAR enabled. */
extern const uint8 dar_latency_histogram_lower_bound_ms[WL_BNL_MAX_BINS];

#endif /* _qm_dar_h_ */
