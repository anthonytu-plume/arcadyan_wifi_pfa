/*
 * QoS Management - QoS ASR include file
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
 * $Id: qm_asr.h $
 */

#ifndef _qm_asr_h_
#define _qm_asr_h_

#include <signal.h>
#include <getopt.h>
#include <ethernet.h>
#include <bcmeth.h>
#include <bcmevent.h>
#include <802.11.h>
#include <bcmiov.h>

#include "qm_utils.h"
#include "qm_mscs.h"
#include "qm_main.h"

/* This marks the start of a packed structure section. */
#include <packed_section_start.h>

BWL_PRE_PACKED_STRUCT struct qos_vendor_specific_ie {
	uint8	elementID;
	uint8	length;
	uint8	OUI[DOT11_OUI_LEN];
	uint8	data[1];
} BWL_POST_PACKED_STRUCT;
typedef struct qos_vendor_specific_ie qos_vendor_specific_ie_t;

BWL_PRE_PACKED_STRUCT struct qos_asr_ie {
	uint8	type;
	uint8	version;
	uint8	sub_type;
	uint8	length;
	uint8	data[1];
} BWL_POST_PACKED_STRUCT;
typedef struct qos_asr_ie qos_asr_ie_t;

typedef enum {
	QOS_ASR_SUBTYPE_CAP = 0,
	QOS_ASR_SUBTYPE_REQUEST = 1,
	QOS_ASR_SUBTYPE_MEASUREMENT_REPORT = 2,
	QOS_ASR_SUBTYPE_MAX = 3
} asr_type_t;

BWL_PRE_PACKED_STRUCT struct qos_asr_sub_type_cap_data {
	uint16	cap;
} BWL_POST_PACKED_STRUCT;
typedef struct qos_asr_sub_type_cap_data qos_asr_sub_type_cap_data_t;

BWL_PRE_PACKED_STRUCT struct qos_asr_sched_param {
	uint16	min_trig_interval;
	uint16	max_trig_interval;
	uint16	min_alloc_rate;
	uint8	flags;			/* Bit 0: More frequent Scheduling needed */
					/* Bit 1: More allocation needed */
					/* Bit 2: ASR priority indicator */
} BWL_POST_PACKED_STRUCT;
typedef struct qos_asr_sched_param qos_asr_sched_param_t;

typedef enum {
	QOS_ASR_PARAM_FLAG_FREQ_SCHED = 0,
	QOS_ASR_PARAM_FLAG_FREQ_ALLOC = 1,
	QOS_ASR_PARAM_FLAG_PROI	= 2,
	QOS_ASR_PARAM_FLAG_MAX = 3
} asr_param_flag_t;

/* This marks the end of a packed structure section. */
#include <packed_section_end.h>

#define QOS_ASR_PARAM_FLAG_MASK ((1 << QOS_ASR_PARAM_FLAG_MAX) - 1)
typedef struct qos_asr_sched_param qos_asr_sched_param_t;

typedef struct qos_asr_sub_type_req_data qos_asr_sub_type_req_data_t;

int qosmgmt_process_asr_ie(qosmgmt_t *qosmgmt, char *ifname, uint8 *data, int len, const uint8 *sa);
void qosmgmt_asr_ie(char *ifname, bool add);
void qosmgmt_clear_all_asr_entries();
int qosmgmt_asr_ll_iovar_clear_sta(char *ifname, const uint8 *sa);

#endif /* _qm_asr_h_ */
