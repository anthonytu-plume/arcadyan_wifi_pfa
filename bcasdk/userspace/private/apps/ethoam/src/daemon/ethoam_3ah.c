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
 * ethoam_3ah.c -- IEEE 802.3ah Clause 57 OAM.
 *
 * Discovery, link event signalling, variable retrieval responses,
 * organization-specific PDUs and remote loopback control.
 */
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ethoam_3ah.h"
#include "ethoam_daemon.h"
#include "ethoam_output.h"

/* Clause 57 requires at least one OAMPDU per second, and declares the peer
 * lost after five seconds of silence. */
#define ETHOAM_3AH_TX_INTERVAL_NS   1000000000ULL
#define ETHOAM_3AH_KEEPALIVE_NS     5000000000ULL
#define ETHOAM_3AH_LB_DEADMAN_NS    5000000000ULL

static ethoam_3ah_t g_3ah;

#define AH_LINK_FAULT(o)  (((o)->link_fault || (o)->link_fault_admin) ? 1 : 0)

ethoam_3ah_t *ethoam_3ah_get(void)
{
    return &g_3ah;
}

static const char *mode_str(const ethoam_3ah_t *o)
{
    return ((o->oam_config & ETHOAM_3AH_CFG_ACTIVE) != 0) ? "active"
                                                          : "passive";
}

static const char *via_str(ethoam_lb_via_t via)
{
    switch (via) {
    case ETHOAM_LB_VIA_TC:        return "tc";
    case ETHOAM_LB_VIA_USERSPACE: return "userspace";
    case ETHOAM_LB_VIA_PEER:      return "peer";
    default:                      return "none";
    }
}

static void ah_l2(const ethoam_3ah_t *o, const uint8_t dest[6],
                  ethoam_l2_ctx_t *l2)
{
    memset(l2, 0, sizeof(*l2));
    (void)memcpy_s(l2->dest_mac, sizeof(l2->dest_mac), dest, 6);
    if (o->sock != NULL) {
        (void)memcpy_s(l2->src_mac, sizeof(l2->src_mac), o->sock->mac, sizeof(o->sock->mac));
    }
    l2->ethertype = ETHOAM_ETH_P_SLOW;
    l2->ntags     = 0;
}

static uint16_t ah_flags(const ethoam_3ah_t *o)
{
    uint16_t f = 0;

    if (AH_LINK_FAULT(o)) {
        f |= ETHOAM_3AH_FLAG_LINK_FAULT;
    }
    if (o->dying_gasp) {
        f |= ETHOAM_3AH_FLAG_DYING_GASP;
    }
    if (o->critical) {
        f |= ETHOAM_3AH_FLAG_CRITICAL;
    }
    if (o->state == ETHOAM_3AH_COMPLETE) {
        f |= ETHOAM_3AH_FLAG_LOCAL_STABLE;
    } else if (o->state != ETHOAM_3AH_INACTIVE) {
        f |= ETHOAM_3AH_FLAG_LOCAL_EVAL;
    }
    if ((o->peer_flags & ETHOAM_3AH_FLAG_LOCAL_STABLE) != 0) {
        f |= ETHOAM_3AH_FLAG_REM_STABLE;
    } else if ((o->peer_flags & ETHOAM_3AH_FLAG_LOCAL_EVAL) != 0) {
        f |= ETHOAM_3AH_FLAG_REM_EVAL;
    }
    return f;
}

static void ah_fill_info_tlv(const ethoam_3ah_t *o, ethoam_3ah_info_tlv_t *t,
                             uint8_t type, uint8_t config)
{
    memset(t, 0, sizeof(*t));
    t->tlv_type       = type;
    t->length         = 0x10;
    t->oam_version    = 0x01;
    t->revision       = htons(o->revision);
    t->state          = (uint8_t)(o->lb_local ? (ETHOAM_3AH_STATE_PARSER_LB |
                                                 ETHOAM_3AH_STATE_MUX_DISCARD) : 0);
    t->oam_config     = config;
    t->oam_pdu_config = htons(1518);   /* maximum OAMPDU size we accept */
    (void)memcpy_s(t->oui, sizeof(t->oui), ethoam_oui_ieee8023, sizeof(t->oui));
    t->vendor_info    = htonl((uint32_t)o->oam_id);
}

/* Send an Information OAMPDU carrying the Local and, once the peer has been
 * seen, the Remote Information TLV. */
static void ah_send_info(ethoam_3ah_t *o)
{
    uint8_t           buf[ETHOAM_MAX_FRAME];
    ethoam_3ah_hdr_t *h = (ethoam_3ah_hdr_t *)buf;
    ethoam_l2_ctx_t   l2;
    int               off = (int)sizeof(*h);

    if (o->sock == NULL) {
        return;
    }
    /* Passive mode never initiates discovery and only responds to an active
     * peer, as IEEE 802.3ah Clause 57.3.2.1.3 (PASSIVE_WAIT) requires. */
    if ((o->oam_config & ETHOAM_3AH_CFG_ACTIVE) == 0 && !o->peer_seen) {
        return;
    }
    o->local_flags = ah_flags(o);

    memset(buf, 0, sizeof(*h));
    h->subtype = ETHOAM_3AH_SUBTYPE;
    h->flags   = htons(o->local_flags);
    h->code    = ETHOAM_3AH_CODE_INFO;

    ah_fill_info_tlv(o, (ethoam_3ah_info_tlv_t *)(buf + off),
                     ETHOAM_3AH_TLV_LOCAL, o->oam_config);
    off += (int)sizeof(ethoam_3ah_info_tlv_t);

    if (o->peer_seen) {
        /*
         * The Remote Information TLV reports the parameters of the peer this
         * port discovered, so it is the peer's own Local Information TLV
         * replayed under type 0x02 -- its revision, state, configuration, OUI
         * and vendor information, not ours.  Echoing our local values here
         * makes the TLV useless for diagnosis and misreports the far end to
         * any management system that reads it.
         */
        ethoam_3ah_info_tlv_t *rem = (ethoam_3ah_info_tlv_t *)(buf + off);

        *rem           = o->peer_info;
        rem->tlv_type  = ETHOAM_3AH_TLV_REMOTE;
        rem->length    = 0x10;
        off += (int)sizeof(ethoam_3ah_info_tlv_t);
    }
    buf[off++] = ETHOAM_3AH_TLV_END;

    ah_l2(o, ethoam_mac_slow, &l2);
    if (ethoam_sock_send(o->sock, &l2, buf, off, NULL, NULL) > 0) {
        o->tx_info++;
    }
}

static void ah_send_event(ethoam_3ah_t *o)
{
    uint8_t           buf[64];
    ethoam_3ah_hdr_t *h = (ethoam_3ah_hdr_t *)buf;
    ethoam_l2_ctx_t   l2;
    int               off = (int)sizeof(*h);
    static uint16_t   seq;

    if (o->sock == NULL || !o->auto_event) {
        return;
    }
    memset(buf, 0, sizeof(buf));
    h->subtype = ETHOAM_3AH_SUBTYPE;
    h->flags   = htons(ah_flags(o));
    h->code    = ETHOAM_3AH_CODE_EVENT;

    /* Sequence number, then the End TLV: the flag bits already carry the
     * link fault, dying gasp and critical event indications. */
    buf[off++] = (uint8_t)(++seq >> 8);
    buf[off++] = (uint8_t)(seq & 0xFF);
    buf[off++] = ETHOAM_3AH_TLV_END;

    ah_l2(o, ethoam_mac_slow, &l2);
    (void)ethoam_sock_send(o->sock, &l2, buf, off, NULL, NULL);
}

static void ah_set_state(ethoam_3ah_t *o, ethoam_3ah_state_t st,
                         const char *lost_reason)
{
    char mb[24];

    if (o->state == st) {
        return;
    }
    if (st != ETHOAM_3AH_COMPLETE && (o->lb_local || o->lb_pending)) {
        ethoam_timer_cancel(&o->lb_deadman);
        ethoam_3ah_lb_disable(o);
    }
    o->state = st;
    if (st == ETHOAM_3AH_COMPLETE) {
        ethoam_emit(ETHOAM_INST_3AH, "discovery state=complete peer=%s",
                    ethoam_mac_str(o->peer_mac, mb, sizeof(mb)));
    } else if (lost_reason != NULL) {
        ethoam_emit(ETHOAM_INST_3AH, "discovery state=lost reason=%s",
                    lost_reason);
    }
}

static void ah_tx_tick(void *arg)
{
    ethoam_3ah_t *o = (ethoam_3ah_t *)arg;

    if (!o->started) {
        return;
    }
    /* Passive mode never initiates discovery and only responds to an active
     * peer, as BT SIN 498 R.OAM.3 requires. */
    if ((o->oam_config & ETHOAM_3AH_CFG_ACTIVE) == 0 && !o->peer_seen) {
        return;
    }
    ah_send_info(o);
}

static void ah_keepalive_expiry(void *arg)
{
    ethoam_3ah_t *o = (ethoam_3ah_t *)arg;

    if (!o->started) {
        return;
    }
    o->peer_seen  = 0;
    o->peer_flags = 0;
    ah_set_state(o, ((o->oam_config & ETHOAM_3AH_CFG_ACTIVE) != 0)
                    ? ETHOAM_3AH_SEND_LOCAL : ETHOAM_3AH_PASSIVE_WAIT, "timeout");
}

static void ah_lb_deadman(void *arg)
{
    ethoam_3ah_t *o = (ethoam_3ah_t *)arg;

    if (o->lb_local || o->lb_pending) {
        ethoam_3ah_lb_disable(o);
    }
}

void ethoam_3ah_lb_result(int enable, int success)
{
    ethoam_3ah_t *o = &g_3ah;

    if (!success) {
        ETHOAM_ERR("loopback %s failed; reflection state is not confirmed",
                   enable ? "enable" : "cleanup");
        ethoam_emit(ETHOAM_INST_3AH,
                    "loopback state=unknown role=local reason=tc_failed");
    }
    if (!o->started) {
        return;
    }
    o->lb_pending = 0;
    if (!success) {
        /* Retry recovery without blocking other instances. */
        ethoam_timer_arm(&o->lb_deadman, ETHOAM_3AH_TX_INTERVAL_NS, 0,
                         ah_lb_deadman, o);
        o->lb_pending = 1;
        return;
    }
    o->lb_local = enable;
    o->lb_via = enable ? ETHOAM_LB_VIA_TC :
                (o->lb_remote ? ETHOAM_LB_VIA_PEER : ETHOAM_LB_VIA_NONE);
    if (!enable) {
        ethoam_timer_cancel(&o->lb_deadman);
    }
    ethoam_emit(ETHOAM_INST_3AH, "loopback state=%s role=local via=tc",
                enable ? "up" : "down");
    ah_send_info(o);
}

/* ------------------------------------------------------------------------- */
/* start / stop / status                                                     */
/* ------------------------------------------------------------------------- */

int ethoam_3ah_start(const ethoam_ipc_req_t *req, char *err, size_t errlen)
{
    ethoam_3ah_t *o = &g_3ah;
    int cleanup;

    if (o->started) {
        snprintf(err, errlen, "3ah already started on %s", o->ifname);
        return ETHOAM_RC_USAGE;
    }
    if (ethoam_3ah_lb_busy()) {
        snprintf(err, errlen, "previous loopback transition is still completing");
        return ETHOAM_RC_USAGE;
    }
    if (req->ifname[0] == '\0') {
        snprintf(err, errlen, "-i <ifname> is required");
        return ETHOAM_RC_USAGE;
    }
    if (ethoam_validate_ifname(req->ifname) != 0) {
        snprintf(err, errlen, "invalid interface name %s", req->ifname);
        return ETHOAM_RC_USAGE;
    }

    memset(o, 0, sizeof(*o));
    o->sock = ethoam_sock_acquire(req->ifname);
    if (o->sock == NULL) {
        snprintf(err, errlen, "cannot open interface %s", req->ifname);
        return ETHOAM_RC_USAGE;
    }
    snprintf(o->ifname, sizeof(o->ifname), "%s", req->ifname);
    /* A previous ethoamd killed while looped back leaves its rules behind. */
    cleanup = ethoam_3ah_lb_cleanup(o->ifname);
    if (cleanup < 0) {
        ethoam_sock_release(o->sock);
        memset(o, 0, sizeof(*o));
        snprintf(err, errlen, "loopback recovery is not ready");
        return ETHOAM_RC_USAGE;
    }
    o->lb_pending = cleanup;
    o->oam_id     = req->oam_id;
    o->oam_config = (uint8_t)req->oam_cfg;
    o->auto_event = ((req->flags & ETHOAM_REQF_AUTOEVENT) != 0) ? 1 : 0;
    o->revision   = 1;
    o->started    = 1;
    o->state      = ((o->oam_config & ETHOAM_3AH_CFG_ACTIVE) != 0)
                    ? ETHOAM_3AH_SEND_LOCAL : ETHOAM_3AH_PASSIVE_WAIT;

    ethoam_emit(ETHOAM_INST_3AH,
                "started if=%s oamId=%d flags=0x%02x mode=%s autoEvent=%d",
                o->ifname, o->oam_id, o->oam_config, mode_str(o),
                o->auto_event);

    ethoam_timer_arm(&o->tx_timer, ETHOAM_3AH_TX_INTERVAL_NS,
                     ETHOAM_3AH_TX_INTERVAL_NS, ah_tx_tick, o);
    if ((o->oam_config & ETHOAM_3AH_CFG_ACTIVE) != 0) {
        ah_send_info(o);
    }
    return ETHOAM_RC_OK;
}

static void ah_send_loopback_ctl(ethoam_3ah_t *o, int enable);

int ethoam_3ah_stop(void)
{
    ethoam_3ah_t *o = &g_3ah;

    if (!o->started) {
        return ETHOAM_RC_OK;
    }
    if (o->lb_remote) {
        /* Otherwise the peer keeps reflecting until its own watchdog fires. */
        ah_send_loopback_ctl(o, 0);
    }
    if (o->lb_local || o->lb_pending) {
        ethoam_3ah_lb_disable(o);
    }
    ethoam_timer_cancel(&o->tx_timer);
    ethoam_timer_cancel(&o->keepalive);
    ethoam_timer_cancel(&o->lb_deadman);
    ethoam_sock_release(o->sock);
    memset(o, 0, sizeof(*o));
    ethoam_emit(ETHOAM_INST_3AH, "stopped");
    return ETHOAM_RC_OK;
}

void ethoam_3ah_status(void)
{
    ethoam_3ah_t *o = &g_3ah;
    char          mb[24];

    if (!o->started) {
        ethoam_emit(ETHOAM_INST_3AH, "status state=notstarted");
        return;
    }
    ethoam_emit(ETHOAM_INST_3AH, "status state=started");
    ethoam_emit(ETHOAM_INST_3AH,
                "started if=%s oamId=%d flags=0x%02x mode=%s autoEvent=%d",
                o->ifname, o->oam_id, o->oam_config, mode_str(o),
                o->auto_event);
    ethoam_emit(ETHOAM_INST_3AH,
                "discovery state=%s peer=%s",
                (o->state == ETHOAM_3AH_COMPLETE) ? "complete" : "pending",
                o->peer_seen ? ethoam_mac_str(o->peer_mac, mb, sizeof(mb))
                             : "-");
    ethoam_emit(ETHOAM_INST_3AH,
                "event linkFault=%d dyingGasp=%d criticalEvent=%d",
                AH_LINK_FAULT(o), o->dying_gasp, o->critical);
    ethoam_emit(ETHOAM_INST_3AH,
                "counters txInfo=%u rxInfo=%u reflected=%u",
                o->tx_info, o->rx_info, o->rx_reflect);
    if (o->lb_pending) {
        ethoam_emit(ETHOAM_INST_3AH, "loopback state=pending role=local");
    }
    if (o->lb_local || o->lb_remote) {
        ethoam_emit(ETHOAM_INST_3AH, "loopback state=up role=%s via=%s",
                    o->lb_local ? "local" : "remote", via_str(o->lb_via));
    }
}

/* ------------------------------------------------------------------------- */
/* Transmit-side commands                                                    */
/* ------------------------------------------------------------------------- */

static void ah_send_loopback_ctl(ethoam_3ah_t *o, int enable)
{
    uint8_t                     buf[64];
    ethoam_3ah_loopback_pdu_t  *p = (ethoam_3ah_loopback_pdu_t *)buf;
    ethoam_l2_ctx_t             l2;
    int                         off;

    memset(buf, 0, sizeof(buf));
    p->hdr.subtype = ETHOAM_3AH_SUBTYPE;
    p->hdr.flags   = htons(ah_flags(o));
    p->hdr.code    = ETHOAM_3AH_CODE_LOOPBACK;
    p->command     = (uint8_t)(enable ? 0x01 : 0x02);
    off = (int)sizeof(*p);
    buf[off++] = ETHOAM_3AH_TLV_END;

    ah_l2(o, ethoam_mac_slow, &l2);
    (void)ethoam_sock_send(o->sock, &l2, buf, off, NULL, NULL);
}

static int ah_send_orgspec(ethoam_3ah_t *o, const char *path,
                           char *err, size_t errlen)
{
    uint8_t           buf[ETHOAM_MAX_FRAME];
    ethoam_3ah_hdr_t *h = (ethoam_3ah_hdr_t *)buf;
    ethoam_l2_ctx_t   l2;
    ssize_t           n;
    struct stat       st;
    int               fd;
    int               off = (int)sizeof(*h);

    fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) {
        snprintf(err, errlen, "cannot read %s: %s", path, strerror(errno));
        return ETHOAM_RC_USAGE;
    }
    /* A FIFO or device would stall the single-threaded event loop. */
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
        close(fd);
        snprintf(err, errlen, "%s is not a regular file", path);
        return ETHOAM_RC_USAGE;
    }
    n = read(fd, buf + off, ETHOAM_ORGSPEC_LEN);
    close(fd);
    if (n <= 0) {
        snprintf(err, errlen, "%s is empty", path);
        return ETHOAM_RC_USAGE;
    }

    memset(buf, 0, sizeof(*h));
    h->subtype = ETHOAM_3AH_SUBTYPE;
    h->flags   = htons(ah_flags(o));
    h->code    = ETHOAM_3AH_CODE_ORGSPEC;
    off += (int)n;

    ah_l2(o, ethoam_mac_slow, &l2);
    if (ethoam_sock_send(o->sock, &l2, buf, off, NULL, NULL) < 0) {
        snprintf(err, errlen, "transmit failed on %s", o->ifname);
        return ETHOAM_RC_USAGE;
    }
    ethoam_emit(ETHOAM_INST_3AH, "orgspec tx bytes=%d file=%s", (int)n, path);
    return ETHOAM_RC_OK;
}

int ethoam_3ah_cmd(const ethoam_ipc_req_t *req, char *err, size_t errlen)
{
    ethoam_3ah_t *o = &g_3ah;

    if (!o->started) {
        snprintf(err, errlen, "3ah is not started");
        return ETHOAM_RC_NO_INSTANCE;
    }

    if (strcmp(req->sub, "resetdsc") == 0) {
        o->peer_seen  = 0;
        o->peer_flags = 0;
        ah_set_state(o, ((o->oam_config & ETHOAM_3AH_CFG_ACTIVE) != 0)
                        ? ETHOAM_3AH_SEND_LOCAL : ETHOAM_3AH_PASSIVE_WAIT, "reset");
        if ((o->oam_config & ETHOAM_3AH_CFG_ACTIVE) != 0) {
            ah_send_info(o);
        }
        return ETHOAM_RC_OK;
    }

    if (strcmp(req->sub, "linkfault") == 0 ||
        strcmp(req->sub, "dyinggasp") == 0 ||
        strcmp(req->sub, "critical") == 0) {
        if (strcmp(req->sub, "linkfault") == 0) {
            o->link_fault_admin = req->onoff;
        } else if (strcmp(req->sub, "dyinggasp") == 0) {
            o->dying_gasp = req->onoff;
        } else {
            o->critical = req->onoff;
        }
        ethoam_emit(ETHOAM_INST_3AH,
                    "event linkFault=%d dyingGasp=%d criticalEvent=%d",
                    AH_LINK_FAULT(o), o->dying_gasp, o->critical);
        ah_send_event(o);
        ah_send_info(o);
        return ETHOAM_RC_OK;
    }

    if (strcmp(req->sub, "loopback") == 0) {
        if (req->onoff && (o->oam_config & ETHOAM_3AH_CFG_ACTIVE) == 0) {
            ethoam_emit(ETHOAM_INST_3AH,
                        "loopback state=down role=remote reason=passive");
            snprintf(err, errlen, "passive DTE cannot place a peer into "
                     "remote loopback");
            return ETHOAM_RC_USAGE;
        }
        if (req->onoff && o->lb_pending) {
            snprintf(err, errlen, "loopback transition is still completing");
            return ETHOAM_RC_USAGE;
        }
        /*
         * The Loopback Control OAMPDU has no field for "strict", so strictness
         * cannot be asked of a peer.  It is a local property of this port's
         * reflector: arming it here decides whether 0x8902 is reflected the
         * next time a peer loops us, which is also what makes it verifiable
         * against a single DUT.
         */
        if (req->onoff) {
            o->lb_strict = ((req->flags & ETHOAM_REQF_STRICT) != 0) ? 1 : 0;
        } else {
            o->lb_strict = 0;
        }
        if (o->lb_strict) {
            ethoam_emit(ETHOAM_INST_3AH,
                        "loopback strict=1 note=\"CFM state on this "
                        "interface is invalid until loopback is released\"");
        }
        if (!req->onoff && (o->lb_local || o->lb_pending)) {
            ethoam_timer_cancel(&o->lb_deadman);
            ethoam_3ah_lb_disable(o);
        } else if (req->onoff && o->lb_local) {
            /* Reconfigure strictness asynchronously; report up only when the
             * worker confirms the new rule set. */
            if (ethoam_3ah_lb_enable(o) != 0) {
                snprintf(err, errlen, "loopback transition busy or rate limited");
                return ETHOAM_RC_USAGE;
            }
            /* This changes our reflector only. Never loop the peer while
             * it already has this port in loopback. */
            return ETHOAM_RC_OK;
        }

        /*
         * Clause 57 only lets an active port place its peer into loopback.
         * BT SIN 498 R.OAM.3 relies on that: a passive modem must not be able
         * to loop the DSLAM back.
         */
        if ((o->oam_config & ETHOAM_3AH_CFG_ACTIVE) == 0) {
            if (!req->onoff) {
                /* A local release on a passive port is legitimate and may
                 * already have been carried out above. */
                return ETHOAM_RC_OK;
            }
            ethoam_emit(ETHOAM_INST_3AH,
                        "loopback state=down role=remote reason=passive");
            snprintf(err, errlen, "passive DTE cannot place a peer into "
                     "remote loopback");
            return ETHOAM_RC_USAGE;
        }
        if (req->onoff) {
            if (o->state != ETHOAM_3AH_COMPLETE) {
                ethoam_emit(ETHOAM_INST_3AH,
                            "loopback state=down role=remote "
                            "reason=no_discovery");
                snprintf(err, errlen, "802.3ah discovery is not complete");
                return ETHOAM_RC_USAGE;
            }
            if ((o->peer_config & ETHOAM_3AH_CFG_LOOPBACK) == 0) {
                ethoam_emit(ETHOAM_INST_3AH,
                            "loopback state=down role=remote "
                            "reason=peer_no_loopback");
                snprintf(err, errlen, "peer does not advertise loopback "
                         "support");
                return ETHOAM_RC_USAGE;
            }
            o->lb_remote = 1;
            o->lb_via    = o->lb_local ? ETHOAM_LB_VIA_TC : ETHOAM_LB_VIA_PEER;
            ah_send_loopback_ctl(o, 1);
            ethoam_emit(ETHOAM_INST_3AH,
                        "loopback state=up role=remote via=peer");
        } else if (o->lb_remote) {
            o->lb_remote = 0;
            ah_send_loopback_ctl(o, 0);
            ethoam_emit(ETHOAM_INST_3AH,
                        "loopback state=down role=remote via=peer");
            o->lb_via = o->lb_local ? ETHOAM_LB_VIA_TC : ETHOAM_LB_VIA_NONE;
        }
        return ETHOAM_RC_OK;
    }

    if (strcmp(req->sub, "orgspecpdu") == 0) {
        return ah_send_orgspec(o, req->path, err, errlen);
    }

    snprintf(err, errlen, "unknown 3ah cmd \"%s\"", req->sub);
    return ETHOAM_RC_USAGE;
}

/* ------------------------------------------------------------------------- */
/* Receive                                                                   */
/* ------------------------------------------------------------------------- */

static const ethoam_3ah_info_tlv_t *ah_find_info_tlv(const uint8_t *p, int len,
                                                     uint8_t type)
{
    int off = 0;

    while (off < len) {
        uint8_t t = p[off];
        uint8_t l;

        if (t == ETHOAM_3AH_TLV_END) {
            return NULL;
        }
        if (off + 2 > len) {
            return NULL;
        }
        l = p[off + 1];
        if (l < 2 || off + l > len) {
            return NULL;            /* malformed length: discard the frame */
        }
        if (t == type) {
            /* An Information TLV whose length is not 0x10 is malformed. */
            if (l != 0x10) {
                return NULL;
            }
            return (const ethoam_3ah_info_tlv_t *)(p + off);
        }
        off += l;
    }
    return NULL;
}

static int ah_info_valid(const uint8_t *body, int blen)
{
    int off = 0;
    int local = 0;
    int remote = 0;

    while (off < blen) {
        uint8_t type = body[off];
        unsigned len;

        if (type == ETHOAM_3AH_TLV_END) {
            return local == 1;
        }
        if (blen - off < 2) {
            return 0;
        }
        len = body[off + 1];
        if (len < 2 || len > (unsigned)(blen - off)) {
            return 0;
        }
        if (type == ETHOAM_3AH_TLV_LOCAL || type == ETHOAM_3AH_TLV_REMOTE) {
            const ethoam_3ah_info_tlv_t *info;

            if (len != sizeof(*info)) {
                return 0;
            }
            info = (const ethoam_3ah_info_tlv_t *)(body + off);
            if (info->oam_version != 1 ||
                (info->state & ETHOAM_3AH_STATE_PARSER_MASK) == 3) {
                return 0;
            }
            if (type == ETHOAM_3AH_TLV_LOCAL) {
                if (off != 0 || local++) {
                    return 0;
                }
            } else if (!local || off != (int)sizeof(*info) || remote++) {
                return 0;
            }
        } else if (type != ETHOAM_3AH_TLV_ORGSPEC || len < 5) {
            return 0;
        }
        off += (int)len;
    }
    return 0;                       /* missing End TLV */
}

static int ah_rx_info(ethoam_3ah_t *o, const ethoam_rxpkt_t *pkt,
                       const uint8_t *body, int blen, uint16_t flags)
{
    const ethoam_3ah_info_tlv_t *local;
    const ethoam_3ah_info_tlv_t *remote;
    int remote_matches;

    if (!ah_info_valid(body, blen) ||
        (o->peer_seen && memcmp(o->peer_mac, pkt->l2.src_mac, 6) != 0)) {
        return 0;
    }
    local = ah_find_info_tlv(body, blen, ETHOAM_3AH_TLV_LOCAL);
    if (local == NULL) {
        return 0;
    }
    /* Discard loopback or self-originated frames */
    if (o->sock != NULL && memcmp(pkt->l2.src_mac, o->sock->mac, 6) == 0) {
        return 0;
    }
    remote = ah_find_info_tlv(body, blen, ETHOAM_3AH_TLV_REMOTE);
    remote_matches = remote != NULL && remote->oam_version == 1 &&
                     (remote->oam_config & 0x1f) == o->oam_config &&
                     remote->revision == htons(o->revision) &&
                     memcmp(remote->oui, ethoam_oui_ieee8023, sizeof(remote->oui)) == 0 &&
                     remote->vendor_info == htonl((uint32_t)o->oam_id);
    if (o->state == ETHOAM_3AH_COMPLETE && !remote_matches) {
        ah_set_state(o, ETHOAM_3AH_SEND_LOCAL_REMOTE, "peer_reset");
    }
    if ((local->oam_config & ETHOAM_3AH_CFG_ACTIVE) == 0 && o->lb_requested) {
        ethoam_timer_cancel(&o->lb_deadman);
        ethoam_3ah_lb_disable(o);
    }

    o->rx_info++;
    if (!o->peer_seen || memcmp(o->peer_mac, pkt->l2.src_mac, 6) != 0) {
        (void)memcpy_s(o->peer_mac, sizeof(o->peer_mac), pkt->l2.src_mac, sizeof(pkt->l2.src_mac));
    }
    o->peer_seen   = 1;
    o->peer_config = local->oam_config & 0x1f;
    o->peer_info   = *local;
    o->peer_info.state &= 0x07;
    o->peer_info.oam_config &= 0x1f;
    o->peer_flags  = flags;

    ethoam_timer_arm(&o->keepalive, ETHOAM_3AH_KEEPALIVE_NS, 0,
                     ah_keepalive_expiry, o);

    if ((flags & ETHOAM_3AH_FLAG_LINK_FAULT) != 0 && o->state ==
        ETHOAM_3AH_COMPLETE) {
        ah_set_state(o, ((o->oam_config & ETHOAM_3AH_CFG_ACTIVE) != 0)
                        ? ETHOAM_3AH_SEND_LOCAL : ETHOAM_3AH_PASSIVE_WAIT, "linkdown");
    }

    switch (o->state) {
    case ETHOAM_3AH_INACTIVE:
    case ETHOAM_3AH_PASSIVE_WAIT:
    case ETHOAM_3AH_SEND_LOCAL:
        o->state = ETHOAM_3AH_SEND_LOCAL_REMOTE;
        /* A passive port only starts transmitting once a peer is present. */
        ah_send_info(o);
        break;
    case ETHOAM_3AH_SEND_LOCAL_REMOTE:
        if (remote_matches) {
            ah_set_state(o, ETHOAM_3AH_COMPLETE, NULL);
            ah_send_info(o);
        }
        break;
    case ETHOAM_3AH_COMPLETE:
        break;
    default:
        break;
    }
    return 1;
}

/* Respond to a Variable Request with a Variable Response carrying the
 * requested branch and leaf and an "attribute unavailable" indication. */
static void ah_rx_varreq(ethoam_3ah_t *o, const uint8_t *body, int blen)
{
    uint8_t           buf[ETHOAM_MAX_FRAME];
    ethoam_3ah_hdr_t *h = (ethoam_3ah_hdr_t *)buf;
    ethoam_l2_ctx_t   l2;
    int               in  = 0;
    int               off = (int)sizeof(*h);

    memset(buf, 0, sizeof(*h));
    h->subtype = ETHOAM_3AH_SUBTYPE;
    h->flags   = htons(ah_flags(o));
    h->code    = ETHOAM_3AH_CODE_VARRESP;

    while (in + 3 <= blen && off + 5 < (int)sizeof(buf)) {
        uint8_t branch = body[in];

        if (branch == 0x00) {
            break;
        }
        buf[off++] = branch;
        buf[off++] = body[in + 1];
        buf[off++] = body[in + 2];
        /*
         * Variable Width with bit 7 set carries a Variable Indication in
         * bits 6:0 and the Variable Value field is then absent (IEEE
         * 802.3ah 57.6.2.2).  0x21 is "not supported by the local DTE"
         * (Table 57-17); 0x01 would mean the container overflowed the PDU.
         */
        buf[off++] = 0x80 | 0x21;
        in += 3;
    }
    buf[off++] = ETHOAM_3AH_TLV_END;

    ah_l2(o, ethoam_mac_slow, &l2);
    (void)ethoam_sock_send(o->sock, &l2, buf, off, NULL, NULL);
}

static void ah_rx_varresp(ethoam_3ah_t *o, const uint8_t *body, int blen)
{
    (void)o;
    if (blen < 4) {
        return;
    }
    ethoam_emit(ETHOAM_INST_3AH, "varresp branch=0x%02x leaf=0x%02x%02x "
                "bytes=%d", body[0], body[1], body[2], blen);
}

static int ah_rx_loopback_ctl(ethoam_3ah_t *o, const uint8_t *body, int blen)
{
    if (blen < 1 || (body[0] != 0x01 && body[0] != 0x02) ||
        (o->oam_config & ETHOAM_3AH_CFG_LOOPBACK) == 0 ||
        o->state != ETHOAM_3AH_COMPLETE || !o->peer_seen ||
        (o->peer_config & ETHOAM_3AH_CFG_ACTIVE) == 0) {
        return 0;
    }
    if (body[0] == 0x01) {
        if (o->lb_remote || (o->lb_pending && !o->lb_requested)) {
            return 0;               /* do not reflect both ends of a link */
        }
        if (!o->lb_local && !o->lb_pending && ethoam_3ah_lb_enable(o) != 0) {
            return 0;
        }
        ethoam_timer_arm(&o->lb_deadman, ETHOAM_3AH_LB_DEADMAN_NS, 0,
                         ah_lb_deadman, o);
    } else {
        ethoam_timer_cancel(&o->lb_deadman);
        if (o->lb_local || o->lb_pending) {
            ethoam_3ah_lb_disable(o);
        }
    }
    ah_send_info(o);
    return 1;
}

static void ah_rx_orgspec(const uint8_t *body, int blen)
{
    int fd;

    if (blen <= 0) {
        return;
    }
    fd = open(ETHOAM_RX_ORGSPEC, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0600);
    if (fd < 0) {
        ETHOAM_WARN("cannot write %s: %s", ETHOAM_RX_ORGSPEC, strerror(errno));
        return;
    }
    if (write(fd, body, (size_t)blen) != (ssize_t)blen) {
        ETHOAM_WARN("short write to %s", ETHOAM_RX_ORGSPEC);
    }
    close(fd);

    ethoam_emit(ETHOAM_INST_3AH,
                "orgspec rx bytes=%d oui=%02x:%02x:%02x file=%s",
                blen,
                (blen > 0) ? body[0] : 0,
                (blen > 1) ? body[1] : 0,
                (blen > 2) ? body[2] : 0,
                ETHOAM_RX_ORGSPEC);
}

void ethoam_3ah_rx(ethoam_sock_t *s, const ethoam_rxpkt_t *pkt)
{
    ethoam_3ah_t           *o = &g_3ah;
    const ethoam_3ah_hdr_t *h;
    const uint8_t          *body;
    int                     blen;
    uint16_t                flags;
    int                     accepted_info = 0;

    if (!o->started || o->sock != s) {
        return;
    }
    if (pkt->l2.ntags != 0 ||
        memcmp(pkt->l2.dest_mac, ethoam_mac_slow, 6) != 0 ||
        ethoam_mac_is_mcast(pkt->l2.src_mac) ||
        memcmp(pkt->l2.src_mac, "\0\0\0\0\0\0", 6) == 0 ||
        memcmp(pkt->l2.src_mac, s->mac, 6) == 0 ||
        pkt->pdu_len < (int)sizeof(*h)) {
        return;                     /* not an untagged, link-scope peer PDU */
    }
    h = (const ethoam_3ah_hdr_t *)pkt->pdu;
    if (h->subtype != ETHOAM_3AH_SUBTYPE) {
        return;
    }
    /* Clause 57 reserved bits are ignored on reception. */
    flags = ntohs(h->flags) & 0x007f;
    body  = pkt->pdu + sizeof(*h);
    blen  = pkt->pdu_len - (int)sizeof(*h);

    if (h->code != ETHOAM_3AH_CODE_INFO &&
        (!o->peer_seen || memcmp(o->peer_mac, pkt->l2.src_mac, 6) != 0)) {
        return;
    }

    switch (h->code) {
    case ETHOAM_3AH_CODE_INFO:
        accepted_info = ah_rx_info(o, pkt, body, blen, flags);
        break;
    case ETHOAM_3AH_CODE_EVENT:
        ethoam_emit(ETHOAM_INST_3AH,
                    "event linkFault=%d dyingGasp=%d criticalEvent=%d",
                    ((flags & ETHOAM_3AH_FLAG_LINK_FAULT) != 0) ? 1 : 0,
                    ((flags & ETHOAM_3AH_FLAG_DYING_GASP) != 0) ? 1 : 0,
                    ((flags & ETHOAM_3AH_FLAG_CRITICAL) != 0) ? 1 : 0);
        break;
    case ETHOAM_3AH_CODE_VARREQ:
        if ((o->oam_config & ETHOAM_3AH_CFG_VAR_RETRIEVAL) != 0) {
            ah_rx_varreq(o, body, blen);
        }
        break;
    case ETHOAM_3AH_CODE_VARRESP:
        ah_rx_varresp(o, body, blen);
        break;
    case ETHOAM_3AH_CODE_LOOPBACK:
        (void)ah_rx_loopback_ctl(o, body, blen);
        break;
    case ETHOAM_3AH_CODE_ORGSPEC:
        ah_rx_orgspec(body, blen);
        break;
    default:
        /* Reserved codes are discarded. */
        break;
    }
    /* Information PDUs are exchanged every second, including in loopback.
     * Only a fully validated Information PDU from our established peer, or
     * an accepted enable command above, can renew the five-second lease. */
    if (accepted_info && o->state == ETHOAM_3AH_COMPLETE &&
        o->lb_requested && (o->lb_local || o->lb_pending) &&
        (o->peer_config & ETHOAM_3AH_CFG_ACTIVE) != 0) {
        ethoam_timer_arm(&o->lb_deadman, ETHOAM_3AH_LB_DEADMAN_NS, 0,
                         ah_lb_deadman, o);
    }
}

void ethoam_3ah_link_change(const char *ifname, int up)
{
    ethoam_3ah_t *o = &g_3ah;

    if (!o->started || strcmp(o->ifname, ifname) != 0) {
        return;
    }
    if (!up) {
        o->link_fault = 1;
        o->peer_seen  = 0;
        o->peer_flags = 0;
        ethoam_emit(ETHOAM_INST_3AH,
                    "event linkFault=1 dyingGasp=%d criticalEvent=%d",
                    o->dying_gasp, o->critical);
        ah_set_state(o, ((o->oam_config & ETHOAM_3AH_CFG_ACTIVE) != 0)
                        ? ETHOAM_3AH_SEND_LOCAL : ETHOAM_3AH_PASSIVE_WAIT, "linkdown");
        return;
    }
    if (o->link_fault) {
        o->link_fault = 0;
        ethoam_emit(ETHOAM_INST_3AH,
                    "event linkFault=%d dyingGasp=%d criticalEvent=%d",
                    AH_LINK_FAULT(o), o->dying_gasp, o->critical);
    }
    /* Re-arm discovery: the peer must be revalidated after a link bounce. */
    if ((o->oam_config & ETHOAM_3AH_CFG_ACTIVE) != 0 || o->peer_seen) {
        ah_send_info(o);
    }
}

void ethoam_3ah_shutdown_gasp(void)
{
    ethoam_3ah_t *o = &g_3ah;

    if (!o->started) {
        return;
    }
    o->dying_gasp = 1;
    ah_send_event(o);
    ah_send_info(o);
}
