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
 * ethoam_3ah.h -- IEEE 802.3ah Clause 57 discovery, link events, variable
 * retrieval and remote loopback control.
 */
#ifndef _ETHOAM_3AH_H_
#define _ETHOAM_3AH_H_

#include <stdint.h>
#include "ethoam_common.h"
#include "ethoam_wire.h"
#include "ethoam_socket.h"
#include "ethoam_timer.h"
#include "ethoam_ipc.h"

typedef enum {
    ETHOAM_3AH_INACTIVE = 0,
    ETHOAM_3AH_PASSIVE_WAIT,
    ETHOAM_3AH_SEND_LOCAL,
    ETHOAM_3AH_SEND_LOCAL_REMOTE,
    ETHOAM_3AH_COMPLETE
} ethoam_3ah_state_t;

/* Where the data-frame reflection for remote loopback is performed. */
typedef enum {
    ETHOAM_LB_VIA_NONE = 0,
    ETHOAM_LB_VIA_TC,
    ETHOAM_LB_VIA_USERSPACE,
    ETHOAM_LB_VIA_PEER          /* the far end reflects; we only asked for it */
} ethoam_lb_via_t;

typedef struct {
    int                 started;
    char                ifname[ETHOAM_IFNAME_LEN];
    ethoam_sock_t      *sock;
    int                 oam_id;
    uint8_t             oam_config;     /* -f decoded, e.g. 0x1D */
    int                 auto_event;     /* -e */

    ethoam_3ah_state_t  state;
    uint8_t             peer_mac[6];
    int                 peer_seen;
    uint8_t             peer_config;
    /*
     * The peer's most recent Local Information TLV, kept verbatim so the
     * Remote Information TLV this port sends reports the peer's discovered
     * parameters rather than a copy of our own.
     */
    ethoam_3ah_info_tlv_t peer_info;
    uint16_t            peer_flags;
    uint16_t            local_flags;
    uint16_t            revision;

    /* Manual event overrides driven by "3ah cmd". */
    int                 link_fault;         /* carrier, from rtnetlink */
    int                 link_fault_admin;   /* forced by "3ah cmd linkfault" */
    int                 dying_gasp;
    int                 critical;

    /* Remote loopback. */
    int                 lb_local;       /* we are reflecting */
    int                 lb_pending;     /* tc transition is in progress */
    int                 lb_requested;   /* desired local reflection state */
    int                 lb_remote;      /* we asked the peer to reflect */
    int                 lb_strict;      /* reflect 0x8902 as well */
    ethoam_lb_via_t     lb_via;

    ethoam_timer_t      tx_timer;       /* 1 s Information OAMPDU */
    ethoam_timer_t      keepalive;      /* 5 s discovery loss */
    ethoam_timer_t      lb_deadman;     /* 5 s loopback watchdog */

    uint32_t            rx_info, tx_info, rx_reflect;
} ethoam_3ah_t;

ethoam_3ah_t *ethoam_3ah_get(void);

int  ethoam_3ah_start(const ethoam_ipc_req_t *req, char *err, size_t errlen);
int  ethoam_3ah_stop(void);
int  ethoam_3ah_cmd(const ethoam_ipc_req_t *req, char *err, size_t errlen);
void ethoam_3ah_status(void);

/* Called by the receive dispatcher for every 0x8809 frame on our interface. */
void ethoam_3ah_rx(ethoam_sock_t *s, const ethoam_rxpkt_t *pkt);

/* Called by the rtnetlink monitor. */
void ethoam_3ah_link_change(const char *ifname, int up);

/* Best-effort dying gasp on SIGTERM / orderly shutdown. */
void ethoam_3ah_shutdown_gasp(void);

/* ---- remote loopback back end (ethoam_3ah_lb.c) ------------------------ */

/* Queue one serialized transition. Success means accepted, not yet active. */
int             ethoam_3ah_lb_enable(ethoam_3ah_t *o);
void            ethoam_3ah_lb_disable(ethoam_3ah_t *o);

/* Remove ethoam's reflection rules left on ifname by an earlier daemon that
 * was killed or crashed while looped back.  A no-op when there are none. */
/* 1 = cleanup queued, 0 = tc absent, -1 = recovery not ready for this port. */
int             ethoam_3ah_lb_cleanup(const char *ifname);
int             ethoam_3ah_lb_busy(void);
void            ethoam_3ah_lb_result(int enable, int success);

/* User-space reflector hook: re-transmits non-OAM frames unmodified.
 * Returns 1 when the frame was consumed as a reflected data frame. */
int             ethoam_3ah_lb_reflect(ethoam_sock_t *s, const uint8_t *frame,
                                      int len);

#endif /* _ETHOAM_3AH_H_ */
