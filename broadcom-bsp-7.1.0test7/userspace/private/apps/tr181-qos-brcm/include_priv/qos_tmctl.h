/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
   All Rights Reserved

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/

#ifndef __QOS_TMCTL_H__
#define __QOS_TMCTL_H__

#include <stdbool.h>
#include <stdint.h>
#include "qos_utils.h"

typedef struct {
    bool enable;
    char intf_name[32];
    uint32_t queue_id;              /* X_BROADCOM_COM_QueueId (same as CMS queueId) */
    uint32_t precedence;
    uint32_t weight;
    char sched_algo[16];
    int32_t shaping_rate;
    uint32_t shaping_burst;
    int32_t min_bit_rate;
    int32_t dsl_latency;
    int32_t ptm_priority;
    char queue_name[256];
} qos_queue_info_t;

typedef struct {
    uint64_t output_packets;
    uint64_t output_bytes;
    uint64_t dropped_packets;
    uint64_t dropped_bytes;
    uint32_t queue_occupancy_packets;
    uint32_t queue_occupancy_percentage;
} qos_queue_stats_t;

int qos_tm_port_init(const char *l2ifname);
int qos_tm_port_uninit(const char *l2ifname);
int qos_tm_queue_config(qos_cmd_t cmd, const qos_queue_info_t *info);
int qos_tm_port_shaper_config(const char *l2ifname,
                               int32_t rate_kbps,
                               uint32_t burst_bytes);
int qos_tm_get_queue_stats(const char *l2ifname,
                            uint32_t queue_id,
                            qos_queue_stats_t *stats);
uint32_t qos_tm_get_qid_mark(const char *intf_name,
                               uint32_t queue_id,
                               uint32_t precedence,
                               const char *sched_algo,
                               int32_t dsl_lat,
                               int32_t ptm_priority);

#endif /* __QOS_TMCTL_H__ */
