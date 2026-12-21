/******************************************************************************
 *
 * <:copyright-BRCM:2026:proprietary:standard
 *
 *    Copyright (c) 2026 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/

/*
 * ethoam_1ag.h -- the shared CFM / performance-monitoring engine.
 *
 * 1ag, 1ag-2, 1731 and 1731-2 are four instances of this one engine, not four
 * protocol stacks: IEEE 802.1ag and ITU-T Y.1731 share EtherType 0x8902, the
 * common header and the opcode space.  The instance keyword only selects which
 * naming and feature profile applies.
 */
#ifndef _ETHOAM_1AG_H_
#define _ETHOAM_1AG_H_

#include <stdint.h>
#include "ethoam_common.h"
#include "ethoam_wire.h"
#include "ethoam_socket.h"
#include "ethoam_timer.h"
#include "ethoam_tlv.h"
#include "ethoam_ipc.h"

struct ethoam_mep;
struct ethoam_cfm;

/* IEEE 802.1ag Clause 20.33 / ITU-T Y.1731 Fault Notification Generator (FNG) */
#define ETHOAM_FNG_ALARM_TIME_DEFAULT_NS  2500000000ULL  /* 2.5s */
#define ETHOAM_FNG_RESET_TIME_DEFAULT_NS  10000000000ULL /* 10.0s */

typedef enum {
    ETHOAM_FNG_RESET = 0,
    ETHOAM_FNG_DEFECT,
    ETHOAM_FNG_DEFECT_REPORTED,
    ETHOAM_FNG_DEFECT_CLEARING
} ethoam_fng_state_t;

typedef struct ethoam_rmep {
    int                 in_use;
    uint16_t            mep_id;
    uint8_t             mac[6];
    int                 known;          /* at least one CCM seen */
    int                 loc;            /* loss of continuity */
    int                 rdi;
    uint32_t            last_seq;
    uint64_t            last_rx_ns;
    ethoam_timer_t      loc_timer;
    struct ethoam_mep  *mep;
} ethoam_rmep_t;

typedef struct ethoam_mep {
    int                 in_use;
    struct ethoam_cfm  *cfm;
    uint16_t            mep_id;

    ethoam_sock_t      *sock;
    char                ifname[ETHOAM_IFNAME_LEN];
    int                 vlan;           /* outer, -1 when untagged */
    int                 vlan2;          /* inner, -1 when absent   */
    int                 cos;            /* -1 when unset           */

    int                 ccm_enabled;
    int                 ccm_interval;   /* 1..7 */
    uint32_t            ccm_seq;
    int                 rdi_tx;          /* RDI bit to send, kept = m->alarm */
    ethoam_timer_t      ccm_timer;

    ethoam_rmep_t       rmep[ETHOAM_MAX_RMEP];

    /* Frame counters backing LMM / LMR (Y.1731 clause 8.1). */
    uint32_t            tx_fc;
    uint32_t            rx_fc;

    /* Fault Notification Generator state machine & timers (IEEE 802.1ag Clause 20.33) */
    ethoam_fng_state_t  fng_state;
    ethoam_timer_t      fng_alarm_timer;
    ethoam_timer_t      fng_reset_timer;
    uint64_t            fng_alarm_time_ns;
    uint64_t            fng_reset_time_ns;

    int                 defect;         /* highest active defect number */
    int                 alarm;
} ethoam_mep_t;

typedef struct ethoam_cfm {
    int                 inst;
    int                 started;
    char                ifname[ETHOAM_IFNAME_LEN];
    char                md[ETHOAM_NAME_LEN];
    char                ma[ETHOAM_NAME_LEN];   /* MA name, or MEG ID for 1731 */
    uint8_t             maid[ETHOAM_MAID_LEN];
    int                 level;
    int                 vlan;
    int                 vlan2;
    ethoam_sock_t      *sock;

    ethoam_mep_t        mep[ETHOAM_MAX_MEP];
    ethoam_tlv_t        tlv[ETHOAM_TLVP_MAX][ETHOAM_TLVK_MAX];

    /* Y.1731 server-layer indications. */
    int                 ais_state;
    int                 ais_period;     /* seconds */
    int                 lck_state;
    ethoam_timer_t      ais_timer;
    ethoam_timer_t      lck_timer;

    uint32_t            next_txn_id;
    uint32_t            next_test_id;
} ethoam_cfm_t;

ethoam_cfm_t *ethoam_cfm_get(int inst);
ethoam_mep_t *ethoam_cfm_find_mep(ethoam_cfm_t *c, int mep_id);
ethoam_rmep_t *ethoam_cfm_find_rmep(ethoam_mep_t *m, int rmep_id);

int  ethoam_cfm_start(const ethoam_ipc_req_t *req, char *err, size_t errlen);
int  ethoam_cfm_stop(int inst);
int  ethoam_cfm_add(const ethoam_ipc_req_t *req, char *err, size_t errlen);
int  ethoam_cfm_delete(const ethoam_ipc_req_t *req, char *err, size_t errlen);
int  ethoam_cfm_ccm_control(const ethoam_ipc_req_t *req, int on,
                            char *err, size_t errlen);
int  ethoam_cfm_tlv(const ethoam_ipc_req_t *req, char *err, size_t errlen);
void ethoam_cfm_status(int inst);

/* Demultiplex one 0x8902 frame; returns 1 when an instance consumed it. */
int  ethoam_cfm_rx(ethoam_sock_t *s, const ethoam_rxpkt_t *pkt);

/* Reject a start whose demultiplex tuple collides with a running instance. */
int  ethoam_cfm_key_conflict(int inst, const char *ifname, int vlan, int vlan2,
                             int level, char *err, size_t errlen);

/* Build the L2 context a MEP uses for transmission. */
void ethoam_cfm_l2(const ethoam_mep_t *m, const uint8_t dest[6], int cos,
                   ethoam_l2_ctx_t *l2);

/* Shared CCM / LBM / LTM paths, also used by the Y.1731 profile. */
void ethoam_cfm_send_ccm(ethoam_mep_t *m);
int  ethoam_cfm_send_lbm(const ethoam_ipc_req_t *req, int client,
                         char *err, size_t errlen);
int  ethoam_cfm_send_ltm(const ethoam_ipc_req_t *req, int client,
                         char *err, size_t errlen);

/* Encode the 48-octet MAID for the instance's naming profile. */
void ethoam_cfm_build_maid(ethoam_cfm_t *c);

#endif /* _ETHOAM_1AG_H_ */
