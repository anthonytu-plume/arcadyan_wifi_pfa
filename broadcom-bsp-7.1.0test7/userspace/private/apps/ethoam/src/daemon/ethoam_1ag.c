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
 * ethoam_1ag.c -- the shared CFM engine: CCM generation and loss of
 * continuity, loopback (LBM/LBR) and linktrace (LTM/LTR), plus the receive
 * demultiplexer for EtherType 0x8902.
 *
 * IEEE 802.1ag and ITU-T Y.1731 share the EtherType, the common header and
 * the opcode space, so 1ag, 1ag-2, 1731 and 1731-2 are four instances of this
 * one engine.  The instance keyword selects the naming profile: 802.1ag uses
 * an MD name plus an MA name, Y.1731 a single MEG ID.
 */
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ethoam_1731.h"
#include "ethoam_1ag.h"
#include "ethoam_daemon.h"
#include "ethoam_output.h"
#include "ethoam_tlv.h"

/*
 * Both inserted tags use TPID 0x8100.  A back-to-back or bridged CPE path
 * forwards 0x8100 unconditionally, while 0x88A8 is dropped by netdevs that
 * were never configured for an S-tag, so 0x8100 is the interoperable choice
 * for tags this daemon inserts itself.
 */
#define ETHOAM_TX_TPID   ETHOAM_TPID_8100

/*
 * Longest MD name / MA name that fits the 48-octet MAID together with the
 * format and length octets when the MD name is at its maximum.  Longer names
 * are refused at start rather than truncated, because two peers that differ
 * only past the cut would otherwise look identical.
 */
#define ETHOAM_MD_NAME_MAX   20
#define ETHOAM_MA_NAME_MAX   24

/* someRMEPCCMdefect, the defect reported when a remote MEP goes silent. */
#define ETHOAM_DEFECT_RMEP_CCM   3
/* Default pacing and grace period for LBM and LTM transactions. */
#define ETHOAM_LBM_INTERVAL_MS   100
#define ETHOAM_LBM_GRACE_MS      1000
#define ETHOAM_LTM_TIMEOUT_MS    3000

static ethoam_cfm_t g_cfm[ETHOAM_INST_MAX];

ethoam_cfm_t *ethoam_cfm_get(int inst)
{
    if (!ETHOAM_INST_IS_CFM(inst)) {
        return NULL;
    }
    return &g_cfm[inst];
}

ethoam_mep_t *ethoam_cfm_find_mep(ethoam_cfm_t *c, int mep_id)
{
    int i;

    for (i = 0; i < ETHOAM_MAX_MEP; i++) {
        if (c->mep[i].in_use && c->mep[i].mep_id == (uint16_t)mep_id) {
            return &c->mep[i];
        }
    }
    return NULL;
}

ethoam_rmep_t *ethoam_cfm_find_rmep(ethoam_mep_t *m, int rmep_id)
{
    int i;

    for (i = 0; i < ETHOAM_MAX_RMEP; i++) {
        if (m->rmep[i].in_use && m->rmep[i].mep_id == (uint16_t)rmep_id) {
            return &m->rmep[i];
        }
    }
    return NULL;
}

/* ------------------------------------------------------------------------- */
/* Naming                                                                    */
/* ------------------------------------------------------------------------- */

void ethoam_cfm_build_maid(ethoam_cfm_t *c)
{
    size_t n;
    int    off = 0;

    memset(c->maid, 0, sizeof(c->maid));

    if (ETHOAM_INST_IS_1731(c->inst)) {
        /*
         * MD Name Format 1 = not present; Short MA Name Format 32 = ICC-based
         * MEG ID, which is how Y.1731 carries a MEG ID in the MAID field.
         *
         * The length octet of Format 32 is the constant 13, not the length of
         * the configured name: Y.1731 Annex A.1 Figure A.2 defines a fixed
         * 13-character value (ICC 1-6 plus UMC 7-12) NULL-padded to 13, with
         * the remainder of the 48-octet field zero.  Writing strlen() here
         * produces a MAID that no conforming implementation can match, which
         * presents as a permanent cross-connect or continuity defect on both
         * ends.  The memset above supplies the padding and the zero tail.
         */
        c->maid[off++] = 1;
        c->maid[off++] = 32;
        c->maid[off++] = ETHOAM_MEG_ID_ICC_LEN;
        n = strlen(c->ma);
        if (n > ETHOAM_MEG_ID_ICC_LEN) {
            n = ETHOAM_MEG_ID_ICC_LEN;
        }
        (void)memcpy_s(c->maid + off, sizeof(c->maid) - (size_t)off, c->ma, n);
        return;
    }

    /* MD Name Format 4 = character string. */
    c->maid[off++] = 4;
    n = strlen(c->md);
    if (n > ETHOAM_MD_NAME_MAX) {
        n = ETHOAM_MD_NAME_MAX;
    }
    c->maid[off++] = (uint8_t)n;
    (void)memcpy_s(c->maid + off, sizeof(c->maid) - (size_t)off, c->md, n);
    off += (int)n;

    /* Short MA Name Format 2 = character string. */
    c->maid[off++] = 2;
    n = strlen(c->ma);
    if (n > (size_t)(ETHOAM_MAID_LEN - off - 1)) {
        n = (size_t)(ETHOAM_MAID_LEN - off - 1);
    }
    c->maid[off++] = (uint8_t)n;
    (void)memcpy_s(c->maid + off, sizeof(c->maid) - (size_t)off, c->ma, n);
}

static const char *vlan_str(int vlan, char *buf, size_t len)
{
    if (vlan < 0) {
        snprintf(buf, len, "-");
    } else {
        snprintf(buf, len, "%d", vlan);
    }
    return buf;
}

/* ------------------------------------------------------------------------- */
/* Demultiplex key                                                           */
/* ------------------------------------------------------------------------- */

int ethoam_cfm_key_conflict(int inst, const char *ifname, int vlan, int vlan2,
                            int level, char *err, size_t errlen)
{
    int i;

    for (i = 0; i < ETHOAM_INST_MAX; i++) {
        ethoam_cfm_t *c = &g_cfm[i];

        if (i == inst || !ETHOAM_INST_IS_CFM(i) || !c->started) {
            continue;
        }
        if (strcmp(c->ifname, ifname) == 0 && c->level == level &&
            c->vlan == vlan && c->vlan2 == vlan2) {
            snprintf(err, errlen,
                     "demux key (%s,%d,%d,0x8902,%d) already owned by %s",
                     ifname, vlan, vlan2, level, ethoam_inst_name(i));
            return -1;
        }
    }
    return 0;
}

void ethoam_cfm_l2(const ethoam_mep_t *m, const uint8_t dest[6], int cos,
                   ethoam_l2_ctx_t *l2)
{
    int pcp = (cos >= 0) ? cos : ((m->cos >= 0) ? m->cos : 0);

    memset(l2, 0, sizeof(*l2));
    (void)memcpy_s(l2->dest_mac, sizeof(l2->dest_mac), dest, 6);
    if (m->sock != NULL) {
        (void)memcpy_s(l2->src_mac, sizeof(l2->src_mac), m->sock->mac, sizeof(m->sock->mac));
    }
    l2->ethertype = ETHOAM_ETH_P_CFM;
    l2->ntags     = 0;

    if (m->vlan >= 0) {
        l2->tag[l2->ntags].tpid = ETHOAM_TX_TPID;
        l2->tag[l2->ntags].tci  =
            (uint16_t)(((pcp & 0x07) << 13) | (m->vlan & 0x0FFF));
        l2->ntags++;
    }
    if (m->vlan2 >= 0) {
        l2->tag[l2->ntags].tpid = ETHOAM_TX_TPID;
        l2->tag[l2->ntags].tci  =
            (uint16_t)(((pcp & 0x07) << 13) | (m->vlan2 & 0x0FFF));
        l2->ntags++;
    }
}

/* ------------------------------------------------------------------------- */
/* Defect reporting & Fault Notification Generator (IEEE 802.1ag Clause 20.33)*/
/* ------------------------------------------------------------------------- */

static void cfm_fng_alarm_expiry(void *arg)
{
    ethoam_mep_t *m = (ethoam_mep_t *)arg;
    ethoam_cfm_t *c;

    if (!m->in_use || m->fng_state != ETHOAM_FNG_DEFECT) {
        return;
    }
    c = m->cfm;
    m->fng_state = ETHOAM_FNG_DEFECT_REPORTED;
    m->alarm     = 1;
    m->defect    = ETHOAM_DEFECT_RMEP_CCM;
    m->rdi_tx    = 1;
    ethoam_emit(c->inst, "fault alarm=SET defect=%d", m->defect);
}

static void cfm_fng_reset_expiry(void *arg)
{
    ethoam_mep_t *m = (ethoam_mep_t *)arg;
    ethoam_cfm_t *c;

    if (!m->in_use || m->fng_state != ETHOAM_FNG_DEFECT_CLEARING) {
        return;
    }
    c = m->cfm;
    m->fng_state = ETHOAM_FNG_RESET;
    m->alarm     = 0;
    m->defect    = 0;
    m->rdi_tx    = 0;
    ethoam_emit(c->inst, "fault alarm=CLR");
}

static void cfm_update_alarm(ethoam_mep_t *m)
{
    int any = 0;
    int i;

    for (i = 0; i < ETHOAM_MAX_RMEP; i++) {
        if (m->rmep[i].in_use && m->rmep[i].loc) {
            any = 1;
            break;
        }
    }

    switch (m->fng_state) {
    case ETHOAM_FNG_RESET:
        if (any) {
            m->fng_state = ETHOAM_FNG_DEFECT;
            ethoam_timer_arm(&m->fng_alarm_timer, m->fng_alarm_time_ns, 0,
                             cfm_fng_alarm_expiry, m);
        }
        break;

    case ETHOAM_FNG_DEFECT:
        if (!any) {
            ethoam_timer_cancel(&m->fng_alarm_timer);
            m->fng_state = ETHOAM_FNG_RESET;
        }
        break;

    case ETHOAM_FNG_DEFECT_REPORTED:
        if (!any) {
            m->fng_state = ETHOAM_FNG_DEFECT_CLEARING;
            ethoam_timer_arm(&m->fng_reset_timer, m->fng_reset_time_ns, 0,
                             cfm_fng_reset_expiry, m);
        }
        break;

    case ETHOAM_FNG_DEFECT_CLEARING:
        if (any) {
            ethoam_timer_cancel(&m->fng_reset_timer);
            m->fng_state = ETHOAM_FNG_DEFECT_REPORTED;
        }
        break;
    }

    /*
     * Y.1731 clause 7.5.1: RDI is set for the duration of the defect
     * condition and cleared when it clears.  The FNG hold-off timers only
     * delay the local alarm event, never the indication sent to the peer.
     */
    m->rdi_tx = any;
}

static void cfm_rmep_set_loc(ethoam_rmep_t *r, int loc)
{
    ethoam_mep_t *m = r->mep;

    if (r->loc == loc) {
        return;
    }
    r->loc = loc;
    ethoam_emit(m->cfm->inst, "rmep %u loc=%s", r->mep_id, loc ? "SET" : "CLR");
    cfm_update_alarm(m);
}

static void cfm_loc_expiry(void *arg)
{
    ethoam_rmep_t *r = (ethoam_rmep_t *)arg;

    if (!r->in_use) {
        return;
    }
    cfm_rmep_set_loc(r, 1);
}

/* 3.5 consecutive missed intervals raise loss of continuity. */
static void cfm_arm_loc(ethoam_rmep_t *r)
{
    uint64_t win = ethoam_ccm_interval_ns(r->mep->ccm_interval) * 7ULL / 2ULL;

    ethoam_timer_arm(&r->loc_timer, win, 0, cfm_loc_expiry, r);
}

/* ------------------------------------------------------------------------- */
/* CCM transmit                                                              */
/* ------------------------------------------------------------------------- */

void ethoam_cfm_send_ccm(ethoam_mep_t *m)
{
    ethoam_cfm_t           *c = m->cfm;
    uint8_t                 buf[ETHOAM_MAX_FRAME];
    ethoam_1ag_ccm_pdu_t   *p = (ethoam_1ag_ccm_pdu_t *)buf;
    ethoam_l2_ctx_t         l2;
    uint8_t                 dest[6];
    int                     off;

    memset(buf, 0, sizeof(*p));
    p->hdr.lvl_ver          = ETHOAM_LVL_VER(c->level);
    p->hdr.opcode           = ETHOAM_OPCODE_CCM;
    p->hdr.flags            = (uint8_t)((m->rdi_tx ? ETHOAM_CCM_FLAG_RDI : 0) |
                                        (m->ccm_interval & 0x07));
    p->hdr.first_tlv_offset = ETHOAM_FTO_CCM;
    p->seq_number           = htonl(++m->ccm_seq);
    p->mep_id               = htons(m->mep_id);
    (void)memcpy_s(p->meg_id, sizeof(p->meg_id), c->maid, sizeof(p->meg_id));

    off = (int)sizeof(*p);
    off = ethoam_tlv_build(c->tlv[ETHOAM_TLVP_CCM], ETHOAM_TLVK_MAX,
                           buf, off, (int)sizeof(buf));
    if (off < 0) {
        return;
    }

    ethoam_cfm_mcast((uint8_t)c->level, dest);
    ethoam_cfm_l2(m, dest, -1, &l2);
    if (ethoam_sock_send(m->sock, &l2, buf, off, NULL, NULL) > 0) {
        m->tx_fc++;
    }
}

static void cfm_ccm_tick(void *arg)
{
    ethoam_mep_t *m = (ethoam_mep_t *)arg;

    if (!m->in_use || !m->ccm_enabled) {
        return;
    }
    ethoam_cfm_send_ccm(m);
}

static void cfm_ccm_start(ethoam_mep_t *m)
{
    uint64_t iv = ethoam_ccm_interval_ns(m->ccm_interval);

    ethoam_timer_arm(&m->ccm_timer, iv, iv, cfm_ccm_tick, m);
    /* Announce presence immediately rather than after one whole interval. */
    ethoam_cfm_send_ccm(m);
}

static void cfm_ccm_stop(ethoam_mep_t *m)
{
    ethoam_timer_cancel(&m->ccm_timer);
}

/* ------------------------------------------------------------------------- */
/* MEP and remote MEP lifecycle                                              */
/* ------------------------------------------------------------------------- */

static ethoam_rmep_t *cfm_add_rmep(ethoam_mep_t *m, int rmep_id)
{
    int i;

    if (ethoam_cfm_find_rmep(m, rmep_id) != NULL) {
        return ethoam_cfm_find_rmep(m, rmep_id);
    }
    for (i = 0; i < ETHOAM_MAX_RMEP; i++) {
        ethoam_rmep_t *r = &m->rmep[i];

        if (r->in_use) {
            continue;
        }
        memset(r, 0, sizeof(*r));
        r->in_use = 1;
        r->mep_id = (uint16_t)rmep_id;
        r->mep    = m;
        return r;
    }
    return NULL;
}

static void cfm_del_rmep(ethoam_rmep_t *r)
{
    ethoam_mep_t *m = r->mep;

    ethoam_timer_cancel(&r->loc_timer);
    memset(r, 0, sizeof(*r));
    cfm_update_alarm(m);
}

/*
 * Start-up initialises remote MEP tracking with loc=SET.  The FNG state
 * machine (IEEE 802.1ag Clause 20.33) holds off fault alarm emission
 * for fngAlarmTime (2.5s) to allow matching peer discovery to complete
 * without spurious fault alarms.
 */
static void cfm_rmep_bringup(ethoam_rmep_t *r)
{
    cfm_rmep_set_loc(r, 1);
    cfm_arm_loc(r);
}

static ethoam_mep_t *cfm_add_mep(ethoam_cfm_t *c, const char *ifname,
                                 int mep_id, int vlan, int vlan2, int cos,
                                 char *err, size_t errlen)
{
    ethoam_mep_t  *m = NULL;
    ethoam_sock_t *s;
    int            i;

    if (ethoam_validate_ifname(ifname) != 0) {
        snprintf(err, errlen, "invalid interface name %s", (ifname != NULL) ? ifname : "");
        return NULL;
    }
    if (ethoam_cfm_find_mep(c, mep_id) != NULL) {
        snprintf(err, errlen, "MEP %d already exists on %s",
                 mep_id, ethoam_inst_name(c->inst));
        return NULL;
    }
    /* ethoam_cfm_rx() hands a frame to the first MEP whose key matches, so an
     * overlapping MEP would silently never receive anything. */
    {
        int k;
        int j;

        for (k = 0; k < ETHOAM_INST_MAX; k++) {
            ethoam_cfm_t *o = &g_cfm[k];

            if (!ETHOAM_INST_IS_CFM(k) || o->level != c->level) {
                continue;
            }
            for (j = 0; j < ETHOAM_MAX_MEP; j++) {
                const ethoam_mep_t *e = &o->mep[j];

                if (e->in_use && strcmp(e->ifname, ifname) == 0 &&
                    e->vlan == vlan && e->vlan2 == vlan2) {
                    snprintf(err, errlen,
                             "demux key (%s,%d,%d,0x8902,%d) already owned "
                             "by MEP %u of %s", ifname, vlan, vlan2, c->level,
                             e->mep_id, ethoam_inst_name(k));
                    return NULL;
                }
            }
        }
    }
    for (i = 0; i < ETHOAM_MAX_MEP; i++) {
        if (!c->mep[i].in_use) {
            m = &c->mep[i];
            break;
        }
    }
    if (m == NULL) {
        snprintf(err, errlen, "no free MEP slot on %s",
                 ethoam_inst_name(c->inst));
        return NULL;
    }

    s = ethoam_sock_acquire(ifname);
    if (s == NULL) {
        snprintf(err, errlen, "cannot open interface %s", ifname);
        return NULL;
    }

    /*
     * On a VLAN sub-interface the kernel has already consumed one tag level,
     * so -v denotes the inner tag; a value equal to the sub-interface VLAN
     * would be silently double-tagged.  Reject it instead.
     */
    if (s->subif_vlan >= 0 &&
        (vlan == s->subif_vlan || vlan2 == s->subif_vlan)) {
        snprintf(err, errlen,
                 "VLAN %d duplicates the VLAN of sub-interface %s",
                 s->subif_vlan, ifname);
        ethoam_sock_release(s);
        return NULL;
    }

    memset(m, 0, sizeof(*m));
    m->in_use            = 1;
    m->cfm               = c;
    m->mep_id            = (uint16_t)mep_id;
    m->sock              = s;
    m->vlan              = vlan;
    m->vlan2             = vlan2;
    m->cos               = cos;
    m->fng_state         = ETHOAM_FNG_RESET;
    m->fng_alarm_time_ns = ETHOAM_FNG_ALARM_TIME_DEFAULT_NS;
    m->fng_reset_time_ns = ETHOAM_FNG_RESET_TIME_DEFAULT_NS;
    snprintf(m->ifname, sizeof(m->ifname), "%s", ifname);

    (void)ethoam_sock_join_cfm_level(s, (uint8_t)c->level);
    return m;
}

static void cfm_del_mep(ethoam_mep_t *m)
{
    int i;

    /* Pending send_* transactions hold a pointer to this MEP. */
    ethoam_txn_cancel_mep(m);
    cfm_ccm_stop(m);
    ethoam_timer_cancel(&m->fng_alarm_timer);
    ethoam_timer_cancel(&m->fng_reset_timer);
    for (i = 0; i < ETHOAM_MAX_RMEP; i++) {
        if (m->rmep[i].in_use) {
            ethoam_timer_cancel(&m->rmep[i].loc_timer);
        }
    }
    if (m->sock != NULL) {
        ethoam_sock_release(m->sock);
    }
    memset(m, 0, sizeof(*m));
}

/* ------------------------------------------------------------------------- */
/* start / stop                                                              */
/* ------------------------------------------------------------------------- */

static void cfm_emit_started(ethoam_cfm_t *c, ethoam_mep_t *m)
{
    char  vb[12];
    char  ib[12];
    char  rb[64];
    int   i;
    int   n = 0;

    rb[0] = '-';
    rb[1] = '\0';
    for (i = 0; i < ETHOAM_MAX_RMEP; i++) {
        if (m->rmep[i].in_use) {
            n += snprintf(rb + n, sizeof(rb) - (size_t)n, "%s%u",
                          (n == 0) ? "" : ",", m->rmep[i].mep_id);
            if (n >= (int)sizeof(rb) - 8) {
                break;
            }
        }
    }

    if (ETHOAM_INST_IS_1731(c->inst)) {
        ethoam_emit(c->inst,
                    "started if=%s meg=%s level=%d mep=%u rmep=%s ccm=%s "
                    "vlan=%s ivlan=%s",
                    m->ifname, c->ma, c->level, m->mep_id, rb,
                    m->ccm_enabled ? ethoam_ccm_interval_str(m->ccm_interval)
                                   : "off",
                    vlan_str(m->vlan, vb, sizeof(vb)),
                    vlan_str(m->vlan2, ib, sizeof(ib)));
    } else {
        ethoam_emit(c->inst,
                    "started if=%s md=%s ma=%s level=%d mep=%u rmep=%s ccm=%s "
                    "vlan=%s ivlan=%s",
                    m->ifname, c->md, c->ma, c->level, m->mep_id, rb,
                    m->ccm_enabled ? ethoam_ccm_interval_str(m->ccm_interval)
                                   : "off",
                    vlan_str(m->vlan, vb, sizeof(vb)),
                    vlan_str(m->vlan2, ib, sizeof(ib)));
    }
}

int ethoam_cfm_start(const ethoam_ipc_req_t *req, char *err, size_t errlen)
{
    ethoam_cfm_t *c = ethoam_cfm_get(req->inst);
    ethoam_mep_t *m;
    int           level;

    if (c == NULL) {
        snprintf(err, errlen, "not a CFM instance");
        return ETHOAM_RC_USAGE;
    }
    if (c->started) {
        snprintf(err, errlen, "%s already started", ethoam_inst_name(c->inst));
        return ETHOAM_RC_USAGE;
    }
    if (req->ifname[0] == '\0') {
        snprintf(err, errlen, "-i <ifname> is required");
        return ETHOAM_RC_USAGE;
    }
    if (req->mep_id < ETHOAM_MEPID_MIN || req->mep_id > ETHOAM_MEPID_MAX) {
        snprintf(err, errlen, "MEP id must be in [%d-%d]",
                 ETHOAM_MEPID_MIN, ETHOAM_MEPID_MAX);
        return ETHOAM_RC_USAGE;
    }
    if (ETHOAM_INST_IS_1731(req->inst)) {
        if (req->ma[0] == '\0') {
            snprintf(err, errlen, "-a <meg> is required");
            return ETHOAM_RC_USAGE;
        }
    } else if (req->md[0] == '\0' || req->ma[0] == '\0') {
        snprintf(err, errlen, "-d <md> and -a <ma> are required");
        return ETHOAM_RC_USAGE;
    }

    if (ETHOAM_INST_IS_1731(req->inst)) {
        if (strlen(req->ma) > ETHOAM_MEG_ID_ICC_LEN) {
            snprintf(err, errlen, "MEG ID longer than %d characters",
                     ETHOAM_MEG_ID_ICC_LEN);
            return ETHOAM_RC_USAGE;
        }
    } else if (strlen(req->md) > ETHOAM_MD_NAME_MAX ||
               strlen(req->ma) > ETHOAM_MA_NAME_MAX) {
        snprintf(err, errlen, "MD name limit is %d and MA name limit is %d "
                 "characters", ETHOAM_MD_NAME_MAX, ETHOAM_MA_NAME_MAX);
        return ETHOAM_RC_USAGE;
    }

    level = (req->level >= 0) ? req->level : 0;
    if (level < ETHOAM_LEVEL_MIN || level > ETHOAM_LEVEL_MAX) {
        snprintf(err, errlen, "MD/MEG level must be in [%d-%d]",
                 ETHOAM_LEVEL_MIN, ETHOAM_LEVEL_MAX);
        return ETHOAM_RC_USAGE;
    }
    if (ethoam_cfm_key_conflict(req->inst, req->ifname, req->vlan, req->vlan2,
                                level, err, errlen) != 0) {
        return ETHOAM_RC_USAGE;
    }

    memset(c, 0, sizeof(*c));
    c->inst  = req->inst;
    c->level = level;
    c->vlan  = req->vlan;
    c->vlan2 = req->vlan2;
    snprintf(c->ifname, sizeof(c->ifname), "%s", req->ifname);
    snprintf(c->md, sizeof(c->md), "%s", req->md);
    snprintf(c->ma, sizeof(c->ma), "%s", req->ma);
    ethoam_cfm_build_maid(c);
    c->next_txn_id  = 1;
    c->next_test_id = 1;

    m = cfm_add_mep(c, req->ifname, req->mep_id, req->vlan, req->vlan2,
                    req->cos, err, errlen);
    if (m == NULL) {
        memset(c, 0, sizeof(*c));
        return ETHOAM_RC_USAGE;
    }
    c->sock    = m->sock;
    c->started = 1;

    if ((req->flags & ETHOAM_REQF_CCM) != 0) {
        m->ccm_enabled  = 1;
        m->ccm_interval = (req->ccm_interval >= ETHOAM_CCM_INTERVAL_MIN &&
                           req->ccm_interval <= ETHOAM_CCM_INTERVAL_MAX)
                          ? req->ccm_interval : 4;
    } else {
        m->ccm_interval = 4;
    }

    if (req->rmep_id > 0) {
        if (cfm_add_rmep(m, req->rmep_id) == NULL) {
            snprintf(err, errlen, "no free remote MEP slot");
            cfm_del_mep(m);
            memset(c, 0, sizeof(*c));
            return ETHOAM_RC_USAGE;
        }
    }

    cfm_emit_started(c, m);

    if (m->ccm_enabled) {
        int i;

        for (i = 0; i < ETHOAM_MAX_RMEP; i++) {
            if (m->rmep[i].in_use) {
                cfm_rmep_bringup(&m->rmep[i]);
            }
        }
        cfm_ccm_start(m);
    }
    return ETHOAM_RC_OK;
}

int ethoam_cfm_stop(int inst)
{
    ethoam_cfm_t *c = ethoam_cfm_get(inst);
    int           i;

    if (c == NULL) {
        return ETHOAM_RC_USAGE;
    }
    if (!c->started) {
        return ETHOAM_RC_OK;
    }

    ethoam_txn_cancel_inst(inst);
    ethoam_timer_cancel(&c->ais_timer);
    ethoam_timer_cancel(&c->lck_timer);
    for (i = 0; i < ETHOAM_MAX_MEP; i++) {
        if (c->mep[i].in_use) {
            cfm_del_mep(&c->mep[i]);
        }
    }
    memset(c, 0, sizeof(*c));
    c->inst = inst;
    ethoam_emit(inst, "stopped");
    return ETHOAM_RC_OK;
}

/* ------------------------------------------------------------------------- */
/* add / delete / enable / disable / tlv / status                            */
/* ------------------------------------------------------------------------- */

int ethoam_cfm_add(const ethoam_ipc_req_t *req, char *err, size_t errlen)
{
    ethoam_cfm_t *c = ethoam_cfm_get(req->inst);
    ethoam_mep_t *m;

    if (c == NULL || !c->started) {
        snprintf(err, errlen, "no such instance %s",
                 ethoam_inst_name(req->inst));
        return ETHOAM_RC_NO_INSTANCE;
    }

    /* "add -m <mep> -i <if> ..." creates a local MEP. */
    if (req->mep_id > 0 && req->ifname[0] != '\0') {
        m = cfm_add_mep(c, req->ifname, req->mep_id, req->vlan, req->vlan2,
                        req->cos, err, errlen);
        if (m == NULL) {
            return ETHOAM_RC_USAGE;
        }
        if ((req->flags & ETHOAM_REQF_CCM) != 0) {
            m->ccm_enabled  = 1;
            m->ccm_interval = (req->ccm_interval >= ETHOAM_CCM_INTERVAL_MIN &&
                               req->ccm_interval <= ETHOAM_CCM_INTERVAL_MAX)
                              ? req->ccm_interval : 4;
        } else {
            m->ccm_interval = 4;
        }
        cfm_emit_started(c, m);
        if (m->ccm_enabled) {
            cfm_ccm_start(m);
        }
        if (req->rmep_id > 0 && cfm_add_rmep(m, req->rmep_id) != NULL) {
            cfm_rmep_bringup(ethoam_cfm_find_rmep(m, req->rmep_id));
        }
        return ETHOAM_RC_OK;
    }

    /* "add -r <rmep>" attaches a remote MEP to the primary local MEP. */
    if (req->rmep_id > 0) {
        ethoam_rmep_t *r;

        m = (req->mep_id > 0) ? ethoam_cfm_find_mep(c, req->mep_id)
                              : &c->mep[0];
        if (m == NULL || !m->in_use) {
            snprintf(err, errlen, "no local MEP %d", req->mep_id);
            return ETHOAM_RC_NO_INSTANCE;
        }
        r = cfm_add_rmep(m, req->rmep_id);
        if (r == NULL) {
            snprintf(err, errlen, "no free remote MEP slot");
            return ETHOAM_RC_USAGE;
        }
        cfm_rmep_bringup(r);
        return ETHOAM_RC_OK;
    }

    snprintf(err, errlen, "add requires -r <rmep> or -m <mep> -i <if>");
    return ETHOAM_RC_USAGE;
}

int ethoam_cfm_delete(const ethoam_ipc_req_t *req, char *err, size_t errlen)
{
    ethoam_cfm_t *c = ethoam_cfm_get(req->inst);
    ethoam_mep_t *m;

    if (c == NULL || !c->started) {
        snprintf(err, errlen, "no such instance %s",
                 ethoam_inst_name(req->inst));
        return ETHOAM_RC_NO_INSTANCE;
    }

    if (req->rmep_id > 0) {
        int i;

        for (i = 0; i < ETHOAM_MAX_MEP; i++) {
            ethoam_rmep_t *r;

            if (!c->mep[i].in_use) {
                continue;
            }
            r = ethoam_cfm_find_rmep(&c->mep[i], req->rmep_id);
            if (r != NULL) {
                cfm_del_rmep(r);
                return ETHOAM_RC_OK;
            }
        }
        snprintf(err, errlen, "no remote MEP %d", req->rmep_id);
        return ETHOAM_RC_NO_INSTANCE;
    }

    if (req->mep_id > 0) {
        m = ethoam_cfm_find_mep(c, req->mep_id);
        if (m == NULL) {
            snprintf(err, errlen, "no local MEP %d", req->mep_id);
            return ETHOAM_RC_NO_INSTANCE;
        }
        if (m == &c->mep[0]) {
            /* Deleting the MEP created by start tears the instance down. */
            return ethoam_cfm_stop(req->inst);
        }
        cfm_del_mep(m);
        return ETHOAM_RC_OK;
    }

    snprintf(err, errlen, "delete requires -r <rmep> or -m <mep>");
    return ETHOAM_RC_USAGE;
}

int ethoam_cfm_ccm_control(const ethoam_ipc_req_t *req, int on,
                           char *err, size_t errlen)
{
    ethoam_cfm_t *c = ethoam_cfm_get(req->inst);
    ethoam_mep_t *m;

    if (c == NULL || !c->started) {
        snprintf(err, errlen, "no such instance %s",
                 ethoam_inst_name(req->inst));
        return ETHOAM_RC_NO_INSTANCE;
    }
    m = (req->mep_id > 0) ? ethoam_cfm_find_mep(c, req->mep_id) : &c->mep[0];
    if (m == NULL || !m->in_use) {
        snprintf(err, errlen, "no local MEP %d", req->mep_id);
        return ETHOAM_RC_NO_INSTANCE;
    }
    if (req->ccm_interval >= ETHOAM_CCM_INTERVAL_MIN &&
        req->ccm_interval <= ETHOAM_CCM_INTERVAL_MAX) {
        m->ccm_interval = req->ccm_interval;
    }
    if (on) {
        m->ccm_enabled = 1;
        cfm_ccm_start(m);
    } else {
        m->ccm_enabled = 0;
        cfm_ccm_stop(m);
    }
    ethoam_emit(c->inst, "ccm mep=%u state=%s interval=%s", m->mep_id,
                on ? "enabled" : "disabled",
                ethoam_ccm_interval_str(m->ccm_interval));
    return ETHOAM_RC_OK;
}

int ethoam_cfm_tlv(const ethoam_ipc_req_t *req, char *err, size_t errlen)
{
    ethoam_cfm_t *c = ethoam_cfm_get(req->inst);
    int           pdu;
    int           kind;
    int           rc;

    if (c == NULL || !c->started) {
        snprintf(err, errlen, "no such instance %s",
                 ethoam_inst_name(req->inst));
        return ETHOAM_RC_NO_INSTANCE;
    }
    pdu  = ethoam_tlv_pdu_from_name(req->sub);
    kind = ethoam_tlv_kind_from_name(req->sub2);
    if (pdu < 0 || kind < 0) {
        snprintf(err, errlen, "unknown tlv %s %s", req->sub, req->sub2);
        return ETHOAM_RC_USAGE;
    }
    if (kind == ETHOAM_TLVK_TESTPATTERN && !ETHOAM_INST_IS_1731(req->inst)) {
        snprintf(err, errlen, "testpattern is defined only for 1731 and 1731-2");
        return ETHOAM_RC_USAGE;
    }

    /*
     * The Data TLV and the Test TLV both occupy the LBM payload, so enabling
     * one while the other is on is rejected rather than emitting both.
     */
    if (req->onoff && pdu == ETHOAM_TLVP_LBM) {
        int other = -1;

        if (kind == ETHOAM_TLVK_DATA) {
            other = ETHOAM_TLVK_TESTPATTERN;
        } else if (kind == ETHOAM_TLVK_TESTPATTERN) {
            other = ETHOAM_TLVK_DATA;
        }
        if (other >= 0 && c->tlv[pdu][other].enabled) {
            snprintf(err, errlen, "lbm %s is on; turn it off first",
                     ethoam_tlv_kind_name(other));
            return ETHOAM_RC_USAGE;
        }
    }

    rc = ethoam_tlv_config(&c->tlv[pdu][kind], kind, req->onoff,
                           req->tlv_argc, req->tlv_argv);
    if (rc != ETHOAM_RC_OK) {
        snprintf(err, errlen, "malformed tlv %s %s arguments",
                 req->sub, req->sub2);
        return rc;
    }
    ethoam_emit(c->inst, "tlv pdu=%s field=%s state=%s len=%u",
                req->sub, req->sub2, req->onoff ? "on" : "off",
                c->tlv[pdu][kind].length);
    return ETHOAM_RC_OK;
}

void ethoam_cfm_status(int inst)
{
    ethoam_cfm_t *c = ethoam_cfm_get(inst);
    int           i;
    int           j;

    if (c == NULL) {
        return;
    }
    if (!c->started) {
        ethoam_emit(inst, "status state=notstarted");
        return;
    }
    ethoam_emit(inst, "status state=started level=%d maid=%s", c->level,
                ETHOAM_INST_IS_1731(inst) ? c->ma : c->md);
    for (i = 0; i < ETHOAM_MAX_MEP; i++) {
        ethoam_mep_t *m = &c->mep[i];

        if (!m->in_use) {
            continue;
        }
        cfm_emit_started(c, m);
        ethoam_emit(inst, "counters mep=%u txFrames=%u rxFrames=%u "
                    "alarm=%s defect=%d",
                    m->mep_id, m->tx_fc, m->rx_fc,
                    m->alarm ? "SET" : "CLR", m->defect);
        for (j = 0; j < ETHOAM_MAX_RMEP; j++) {
            ethoam_rmep_t *r = &m->rmep[j];
            char           mb[24];

            if (!r->in_use) {
                continue;
            }
            ethoam_emit(inst, "rmep %u state=%s mac=%s loc=%s rdi=%s",
                        r->mep_id, r->known ? "up" : "unknown",
                        r->known ? ethoam_mac_str(r->mac, mb, sizeof(mb)) : "-",
                        r->loc ? "SET" : "CLR", r->rdi ? "SET" : "CLR");
        }
    }
}

/* ------------------------------------------------------------------------- */
/* Loopback and linktrace transactions                                       */
/* ------------------------------------------------------------------------- */

static void cfm_send_one_lbm(ethoam_txn_t *t)
{
    ethoam_mep_t         *m = t->mep;
    ethoam_cfm_t         *c = m->cfm;
    uint8_t               buf[ETHOAM_MAX_FRAME];
    ethoam_1ag_lbm_pdu_t *p = (ethoam_1ag_lbm_pdu_t *)buf;
    ethoam_l2_ctx_t       l2;
    int                   off;

    memset(buf, 0, sizeof(*p));
    p->hdr.lvl_ver          = ETHOAM_LVL_VER(c->level);
    p->hdr.opcode           = ETHOAM_OPCODE_LBM;
    p->hdr.first_tlv_offset = ETHOAM_FTO_LBM;
    p->transaction_id       = htonl(t->txn_id + (uint32_t)t->sent);

    off = (int)sizeof(*p);
    off = ethoam_tlv_build(c->tlv[ETHOAM_TLVP_LBM], ETHOAM_TLVK_MAX,
                           buf, off, (int)sizeof(buf));
    if (off < 0) {
        return;
    }
    ethoam_cfm_l2(m, t->target, t->cos, &l2);
    if (ethoam_sock_send(m->sock, &l2, buf, off, NULL, NULL) > 0) {
        m->tx_fc++;
        t->sent++;
    }
}

static void cfm_send_one_ltm(ethoam_txn_t *t)
{
    ethoam_mep_t         *m = t->mep;
    ethoam_cfm_t         *c = m->cfm;
    uint8_t               buf[ETHOAM_MAX_FRAME];
    ethoam_1ag_ltm_pdu_t *p = (ethoam_1ag_ltm_pdu_t *)buf;
    ethoam_l2_ctx_t       l2;
    uint8_t               dest[6];
    uint8_t               egr[8];
    int                   off;

    memset(buf, 0, sizeof(*p));
    p->hdr.lvl_ver          = ETHOAM_LVL_VER(c->level);
    p->hdr.opcode           = ETHOAM_OPCODE_LTM;
    p->hdr.first_tlv_offset = ETHOAM_FTO_LTM;
    p->transaction_id       = htonl(t->txn_id);
    p->ttl                  = (uint8_t)t->ttl;
    (void)memcpy_s(p->orig_mac, sizeof(p->orig_mac), m->sock->mac, sizeof(m->sock->mac));
    (void)memcpy_s(p->target_mac, sizeof(p->target_mac), t->target, sizeof(t->target));

    off = (int)sizeof(*p);

    /* LTM Egress Identifier: 2 reserved octets followed by the sender MAC. */
    memset(egr, 0, sizeof(egr));
    (void)memcpy_s(egr + 2, sizeof(egr) - 2, m->sock->mac, sizeof(m->sock->mac));
    off = ethoam_tlv_append(buf, off, (int)sizeof(buf),
                            ETHOAM_TLV_LTM_EGR_ID, egr, sizeof(egr));
    if (off < 0) {
        return;
    }
    off = ethoam_tlv_build(c->tlv[ETHOAM_TLVP_LTM], ETHOAM_TLVK_MAX,
                           buf, off, (int)sizeof(buf));
    if (off < 0) {
        return;
    }

    /* LTM is sent to the class-2 multicast address of the MD level. */
    ethoam_cfm_mcast_ltm((uint8_t)c->level, dest);
    ethoam_cfm_l2(m, dest, t->cos, &l2);
    if (ethoam_sock_send(m->sock, &l2, buf, off, NULL, NULL) > 0) {
        m->tx_fc++;
        t->sent++;
    }
}

static void cfm_lbm_done(void *arg)
{
    ethoam_txn_t *t = (ethoam_txn_t *)arg;
    char          line[256];
    char          mb[24];

    snprintf(line, sizeof(line),
             "lbm mep=%u target=%s sent=%d recv=%d result=%s",
             t->mep->mep_id, ethoam_mac_str(t->target, mb, sizeof(mb)),
             t->sent, t->recv,
             (t->recv >= t->sent && t->sent > 0) ? "success" : "timeout");
    ethoam_txn_complete(t, (t->recv >= t->sent && t->sent > 0)
                        ? ETHOAM_RC_OK : ETHOAM_RC_TIMEOUT, line);
}

static void cfm_ltm_done(void *arg)
{
    ethoam_txn_t *t = (ethoam_txn_t *)arg;
    char          line[768];
    char          list[512];
    char          mb[24];
    int           i;
    int           n = 0;

    list[0] = '-';
    list[1] = '\0';
    for (i = 0; i < t->ltr_n; i++) {
        n += snprintf(list + n, sizeof(list) - (size_t)n, "%s%s",
                      (n == 0) ? "" : ",",
                      ethoam_mac_str(t->ltr_mac[i], mb, sizeof(mb)));
        if (n >= (int)sizeof(list) - 24) {
            break;
        }
    }
    snprintf(line, sizeof(line),
             "ltm mep=%u id=%u ttl=%d result=%s hops=%d mepList=%s",
             t->mep->mep_id, t->txn_id, t->ttl,
             (t->ltr_n > 0) ? "replied" : "timeout", t->ltr_n, list);
    ethoam_txn_complete(t, (t->ltr_n > 0) ? ETHOAM_RC_OK : ETHOAM_RC_TIMEOUT,
                        line);
}

static void cfm_lbm_tick(void *arg)
{
    ethoam_txn_t *t = (ethoam_txn_t *)arg;

    if (t->count > 0 && t->sent >= t->count) {
        ethoam_timer_cancel(&t->tick);
        return;
    }
    cfm_send_one_lbm(t);
    if (t->count > 0 && t->sent >= t->count) {
        ethoam_timer_cancel(&t->tick);
    }
}

static ethoam_mep_t *cfm_txn_mep(const ethoam_ipc_req_t *req,
                                 ethoam_cfm_t **cout,
                                 char *err, size_t errlen, int *rc)
{
    ethoam_cfm_t *c = ethoam_cfm_get(req->inst);
    ethoam_mep_t *m;

    if (c == NULL || !c->started) {
        snprintf(err, errlen, "no such instance %s",
                 ethoam_inst_name(req->inst));
        *rc = ETHOAM_RC_NO_INSTANCE;
        return NULL;
    }
    m = (req->mep_id > 0) ? ethoam_cfm_find_mep(c, req->mep_id) : &c->mep[0];
    if (m == NULL || !m->in_use) {
        snprintf(err, errlen, "no local MEP %d", req->mep_id);
        *rc = ETHOAM_RC_NO_INSTANCE;
        return NULL;
    }
    *cout = c;
    return m;
}

int ethoam_cfm_send_lbm(const ethoam_ipc_req_t *req, int client,
                        char *err, size_t errlen)
{
    ethoam_cfm_t *c = NULL;
    ethoam_mep_t *m;
    ethoam_txn_t *t;
    int           rc = ETHOAM_RC_OK;
    int           count;

    m = cfm_txn_mep(req, &c, err, errlen, &rc);
    if (m == NULL) {
        return rc;
    }
    if (!req->has_target) {
        snprintf(err, errlen, "<target_mac> is required");
        return ETHOAM_RC_USAGE;
    }
    count = (req->count > 0) ? req->count : 1;
    if (count > ETHOAM_TXN_MAX_PROBES) {
        snprintf(err, errlen, "probe count exceeds %d", ETHOAM_TXN_MAX_PROBES);
        return ETHOAM_RC_USAGE;
    }
    if (ethoam_mac_is_mcast(req->target_mac) && count != 1) {
        snprintf(err, errlen, "multicast send_lbm is defined only for -c 1");
        return ETHOAM_RC_USAGE;
    }

    t = ethoam_txn_alloc();
    if (t == NULL) {
        snprintf(err, errlen, "transaction table full");
        return ETHOAM_RC_USAGE;
    }
    t->op          = ETHOAM_OP_SEND_LBM;
    t->inst        = req->inst;
    t->client      = client;
    t->mep         = m;
    t->cos         = req->cos;
    t->count       = count;
    t->interval_ms = ETHOAM_LBM_INTERVAL_MS;
    if (ethoam_txn_prepare_replies(t) != 0) {
        ethoam_txn_free(t);
        snprintf(err, errlen, "cannot allocate reply tracking");
        return ETHOAM_RC_USAGE;
    }
    t->txn_id      = c->next_txn_id;
    c->next_txn_id += (uint32_t)count;
    (void)memcpy_s(t->target, sizeof(t->target), req->target_mac, sizeof(req->target_mac));

    ethoam_timer_arm(&t->tick, 0, (uint64_t)t->interval_ms * 1000000ULL,
                     cfm_lbm_tick, t);
    ethoam_timer_arm(&t->deadline,
                     ((uint64_t)count * (uint64_t)t->interval_ms + ETHOAM_LBM_GRACE_MS) *
                     1000000ULL, 0, cfm_lbm_done, t);
    return ETHOAM_RC_OK;
}

int ethoam_cfm_send_ltm(const ethoam_ipc_req_t *req, int client,
                        char *err, size_t errlen)
{
    ethoam_cfm_t *c = NULL;
    ethoam_mep_t *m;
    ethoam_txn_t *t;
    int           rc = ETHOAM_RC_OK;

    m = cfm_txn_mep(req, &c, err, errlen, &rc);
    if (m == NULL) {
        return rc;
    }
    if (!req->has_target) {
        snprintf(err, errlen, "<target_mac> is required");
        return ETHOAM_RC_USAGE;
    }

    t = ethoam_txn_alloc();
    if (t == NULL) {
        snprintf(err, errlen, "transaction table full");
        return ETHOAM_RC_USAGE;
    }
    t->op     = ETHOAM_OP_SEND_LTM;
    t->inst   = req->inst;
    t->client = client;
    t->mep    = m;
    t->cos    = req->cos;
    t->ttl    = (req->ttl > 0) ? req->ttl : 64;
    t->txn_id = c->next_txn_id++;
    (void)memcpy_s(t->target, sizeof(t->target), req->target_mac, sizeof(req->target_mac));

    cfm_send_one_ltm(t);
    ethoam_timer_arm(&t->deadline,
                     (uint64_t)ETHOAM_LTM_TIMEOUT_MS * 1000000ULL, 0,
                     cfm_ltm_done, t);
    return ETHOAM_RC_OK;
}

/* ------------------------------------------------------------------------- */
/* Receive                                                                   */
/* ------------------------------------------------------------------------- */

/*
 * A mis-configured peer sends a wrong-MAID or unknown-MEP CCM every interval,
 * which at 3.3 ms would flood every subscriber.  Report the first one, then at
 * most one line per ETHOAM_CCM_UNEXPECTED_HOLD_NS with the count folded in.
 */
#define ETHOAM_CCM_UNEXPECTED_HOLD_NS  10000000000ULL

static void cfm_ccm_unexpected(ethoam_cfm_t *c, uint16_t rmep_id,
                               const char *reason)
{
    static uint64_t last_ns[ETHOAM_INST_MAX];
    static uint32_t held[ETHOAM_INST_MAX];
    uint64_t        now = ethoam_now_ns();

    if (last_ns[c->inst] != 0 &&
        now - last_ns[c->inst] < ETHOAM_CCM_UNEXPECTED_HOLD_NS) {
        held[c->inst]++;
        return;
    }
    if (held[c->inst] != 0) {
        ethoam_emit(c->inst, "ccm unexpected mep=%u reason=%s suppressed=%u",
                    rmep_id, reason, held[c->inst]);
    } else {
        ethoam_emit(c->inst, "ccm unexpected mep=%u reason=%s",
                    rmep_id, reason);
    }
    held[c->inst]    = 0;
    last_ns[c->inst] = now;
}

static void cfm_rx_ccm(ethoam_cfm_t *c, ethoam_mep_t *m,
                       const ethoam_rxpkt_t *pkt, const uint8_t *pdu, int len)
{
    const ethoam_1ag_ccm_pdu_t *p = (const ethoam_1ag_ccm_pdu_t *)pdu;
    ethoam_rmep_t              *r;
    uint16_t                    rmep_id;
    int                         rdi;
    char                        mb[24];

    if (len < (int)sizeof(*p)) {
        return;
    }
    rmep_id = ntohs(p->mep_id);

    if (memcmp(p->meg_id, c->maid, sizeof(p->meg_id)) != 0) {
        /* Reaches the instance so the mismatch can be reported rather than
         * silently dropped; MAID is deliberately not part of the demux key. */
        cfm_ccm_unexpected(c, rmep_id, "maid");
        return;
    }

    r = ethoam_cfm_find_rmep(m, rmep_id);
    if (r == NULL) {
        cfm_ccm_unexpected(c, rmep_id, "mepid");
        return;
    }

    if (!r->known) {
        r->known = 1;
        (void)memcpy_s(r->mac, sizeof(r->mac), pkt->l2.src_mac, sizeof(pkt->l2.src_mac));
        ethoam_emit(c->inst, "rmep %u state=new mac=%s", r->mep_id,
                    ethoam_mac_str(r->mac, mb, sizeof(mb)));
    } else if (memcmp(r->mac, pkt->l2.src_mac, 6) != 0) {
        (void)memcpy_s(r->mac, sizeof(r->mac), pkt->l2.src_mac, sizeof(pkt->l2.src_mac));
        ethoam_emit(c->inst, "rmep %u state=moved mac=%s", r->mep_id,
                    ethoam_mac_str(r->mac, mb, sizeof(mb)));
    }

    r->last_seq   = ntohl(p->seq_number);
    r->last_rx_ns = pkt->rx_ts_ns;

    rdi = ((p->hdr.flags & ETHOAM_CCM_FLAG_RDI) != 0) ? 1 : 0;
    if (rdi != r->rdi) {
        r->rdi = rdi;
        ethoam_emit(c->inst, "rmep %u rdi=%s", r->mep_id, rdi ? "SET" : "CLR");
    }

    cfm_rmep_set_loc(r, 0);
    cfm_arm_loc(r);
}

static void cfm_rx_lbm(ethoam_cfm_t *c, ethoam_mep_t *m,
                       const ethoam_rxpkt_t *pkt, const uint8_t *pdu, int len)
{
    const ethoam_1ag_lbm_pdu_t *in = (const ethoam_1ag_lbm_pdu_t *)pdu;
    uint8_t                     buf[ETHOAM_MAX_FRAME];
    ethoam_1ag_lbm_pdu_t       *out = (ethoam_1ag_lbm_pdu_t *)buf;
    ethoam_l2_ctx_t             l2;
    const uint8_t              *val = NULL;
    uint16_t                    vlen = 0;
    int                         tlv_off;
    int                         tlv_len;
    int                         off;
    int                         cos;

    if (len < (int)sizeof(*in)) {
        return;
    }
    tlv_off = 4 + in->hdr.first_tlv_offset;
    if (tlv_off > len) {
        return;                     /* first_tlv_offset beyond the frame */
    }
    tlv_len = len - tlv_off;
    if (ethoam_tlv_validate(pdu + tlv_off, tlv_len) != 0) {
        return;
    }

    memset(buf, 0, sizeof(*out));
    out->hdr.lvl_ver          = ETHOAM_LVL_VER(c->level);
    out->hdr.opcode           = ETHOAM_OPCODE_LBR;
    out->hdr.first_tlv_offset = ETHOAM_FTO_LBM;
    out->transaction_id       = in->transaction_id;
    off = (int)sizeof(*out);

    /* An LBR echoes the Data TLV or the Test TLV carried by the LBM. */
    if (ethoam_tlv_find(pdu + tlv_off, tlv_len, ETHOAM_TLV_DATA,
                        &val, &vlen)) {
        off = ethoam_tlv_append(buf, off, (int)sizeof(buf),
                                ETHOAM_TLV_DATA, val, vlen);
    } else if (ethoam_tlv_find(pdu + tlv_off, tlv_len, ETHOAM_TLV_TEST,
                               &val, &vlen)) {
        off = ethoam_tlv_append(buf, off, (int)sizeof(buf),
                                ETHOAM_TLV_TEST, val, vlen);
    }
    if (off < 0) {
        return;
    }
    off = ethoam_tlv_terminate(buf, off, (int)sizeof(buf));
    if (off < 0) {
        return;
    }

    cos = (pkt->l2.ntags > 0) ? (int)((pkt->l2.tag[0].tci >> 13) & 0x07) : -1;
    ethoam_cfm_l2(m, pkt->l2.src_mac, cos, &l2);
    if (ethoam_sock_send(m->sock, &l2, buf, off, NULL, NULL) > 0) {
        m->tx_fc++;
    }
}

static void cfm_rx_lbr(ethoam_cfm_t *c, ethoam_mep_t *m,
                       const ethoam_rxpkt_t *pkt, const uint8_t *pdu, int len)
{
    const ethoam_1ag_lbm_pdu_t *p = (const ethoam_1ag_lbm_pdu_t *)pdu;
    ethoam_txn_t               *t;

    if (len < (int)sizeof(*p)) {
        return;
    }
    t = ethoam_txn_find(c->inst, ETHOAM_OP_SEND_LBM, ntohl(p->transaction_id),
                         m, pkt->l2.src_mac);
    if (t == NULL || memcmp(pkt->l2.dest_mac, m->sock->mac, 6) != 0 ||
        !ethoam_txn_accept_reply(t, (uint32_t)(ntohl(p->transaction_id) - t->txn_id))) {
        return;
    }
    t->recv++;
    if (t->count > 0 && t->recv >= t->count) {
        ethoam_timer_cancel(&t->tick);
        ethoam_timer_cancel(&t->deadline);
        cfm_lbm_done(t);
    }
}

static void cfm_rx_ltm(ethoam_cfm_t *c, ethoam_mep_t *m,
                       const ethoam_rxpkt_t *pkt, const uint8_t *pdu, int len)
{
    const ethoam_1ag_ltm_pdu_t *in = (const ethoam_1ag_ltm_pdu_t *)pdu;
    uint8_t                     buf[ETHOAM_MAX_FRAME];
    ethoam_1ag_ltr_pdu_t       *out = (ethoam_1ag_ltr_pdu_t *)buf;
    ethoam_l2_ctx_t             l2;
    uint8_t                     ing[8];
    uint8_t                     egr[16];
    const uint8_t              *val = NULL;
    uint16_t                    vlen = 0;
    int                         tlv_off;
    int                         tlv_len;
    int                         off;
    int                         cos;

    if (len < (int)sizeof(*in) || m->sock == NULL) {
        return;
    }
    /* Only the target MEP replies; MIP behaviour and LTM relay are out of
     * scope, so a non-matching target is simply not answered. */
    if (memcmp(in->target_mac, m->sock->mac, 6) != 0) {
        return;
    }
    if (in->ttl == 0 || ethoam_mac_is_mcast(in->orig_mac) ||
        memcmp(in->orig_mac, "\0\0\0\0\0\0", 6) == 0) {
        return;
    }

    memset(buf, 0, sizeof(*out));
    out->hdr.lvl_ver          = ETHOAM_LVL_VER(c->level);
    out->hdr.opcode           = ETHOAM_OPCODE_LTR;
    out->hdr.first_tlv_offset = ETHOAM_FTO_LTR;
    out->transaction_id       = in->transaction_id;
    out->ttl                  = (uint8_t)(in->ttl - 1);
    out->relay_action         = 1;      /* RlyHit: the target MEP itself */
    off = (int)sizeof(*out);

    /*
     * LTR Egress Identifier TLV (type 8, 16 octets): the Last Egress
     * Identifier followed by the Next Egress Identifier.  This is how the
     * initiator correlates a reply with the Egress Identifier it announced in
     * the LTM Egress Identifier TLV (type 7), so an LTR without it is not
     * accepted and the traceroute is reported as unanswered even though a
     * reply was sent.
     *
     * Last Egress Identifier is the value taken from the LTM being answered.
     * Next Egress Identifier stays zero: relay_action is RlyHit, the LTM
     * terminates at this MEP and is not forwarded, so there is no next hop to
     * identify.
     */
    memset(egr, 0, sizeof(egr));
    tlv_off = 4 + in->hdr.first_tlv_offset;
    if (tlv_off <= len) {
        tlv_len = len - tlv_off;
        if (ethoam_tlv_validate(pdu + tlv_off, tlv_len) == 0 &&
            ethoam_tlv_find(pdu + tlv_off, tlv_len, ETHOAM_TLV_LTM_EGR_ID,
                            &val, &vlen) && vlen >= 8) {
            (void)memcpy_s(egr, sizeof(egr), val, 8);
        }
    }
    off = ethoam_tlv_append(buf, off, (int)sizeof(buf),
                            ETHOAM_TLV_LTR_EGR_ID, egr, sizeof(egr));
    if (off < 0) {
        return;
    }

    /* Reply Ingress TLV: action IngOk followed by the ingress port MAC. */
    ing[0] = 1;
    (void)memcpy_s(ing + 1, sizeof(ing) - 1, m->sock->mac, sizeof(m->sock->mac));
    off = ethoam_tlv_append(buf, off, (int)sizeof(buf),
                            ETHOAM_TLV_REPLY_ING, ing, 7);
    if (off < 0) {
        return;
    }
    off = ethoam_tlv_terminate(buf, off, (int)sizeof(buf));
    if (off < 0) {
        return;
    }

    cos = (pkt->l2.ntags > 0) ? (int)((pkt->l2.tag[0].tci >> 13) & 0x07) : -1;
    ethoam_cfm_l2(m, in->orig_mac, cos, &l2);
    if (ethoam_sock_send(m->sock, &l2, buf, off, NULL, NULL) > 0) {
        m->tx_fc++;
    }
}

static void cfm_rx_ltr(ethoam_cfm_t *c, ethoam_mep_t *m,
                       const ethoam_rxpkt_t *pkt,
                       const uint8_t *pdu, int len)
{
    const ethoam_1ag_ltr_pdu_t *p = (const ethoam_1ag_ltr_pdu_t *)pdu;
    ethoam_txn_t               *t;
    int                         i;

    if (len < (int)sizeof(*p)) {
        return;
    }
    t = ethoam_txn_find(c->inst, ETHOAM_OP_SEND_LTM, ntohl(p->transaction_id),
                         m, pkt->l2.src_mac);
    if (t == NULL || memcmp(pkt->l2.dest_mac, m->sock->mac, 6) != 0 ||
        p->relay_action < 1 || p->relay_action > 3 || p->ttl >= t->ttl ||
        (p->relay_action == 1 && memcmp(pkt->l2.src_mac, t->target, 6) != 0)) {
        return;
    }
    for (i = 0; i < t->ltr_n; i++) {
        if (memcmp(t->ltr_mac[i], pkt->l2.src_mac, 6) == 0) {
            if (p->relay_action == 1) {
                ethoam_timer_cancel(&t->deadline);
                cfm_ltm_done(t);
            }
            return;                 /* already recorded this replier */
        }
    }
    if (t->ltr_n < ETHOAM_MAX_LTR) {
        (void)memcpy_s(t->ltr_mac[t->ltr_n], sizeof(t->ltr_mac[t->ltr_n]),
                       pkt->l2.src_mac, sizeof(pkt->l2.src_mac));
        t->ltr_n++;
    }
    t->recv++;

    /* Intermediate MIP replies must not end the trace before the target. */
    if (p->relay_action == 1) {
        ethoam_timer_cancel(&t->deadline);
        cfm_ltm_done(t);
    }
}

/* Match the observed tag stack against a MEP's configuration. */
static int cfm_vlan_match(const ethoam_mep_t *m, const ethoam_l2_ctx_t *l2)
{
    int outer = (l2->ntags >= 1) ? (l2->tag[0].tci & 0x0FFF) : -1;
    int inner = (l2->ntags >= 2) ? (l2->tag[1].tci & 0x0FFF) : -1;

    return (m->vlan == outer && m->vlan2 == inner);
}

int ethoam_cfm_rx(ethoam_sock_t *s, const ethoam_rxpkt_t *pkt)
{
    const ethoam_1ag_common_hdr_t *h;
    const uint8_t                 *pdu = pkt->pdu;
    int                            len = pkt->pdu_len;
    int                            level;
    int                            i;
    int                            j;

    if (len < (int)sizeof(*h)) {
        return 0;
    }
    h = (const ethoam_1ag_common_hdr_t *)pdu;
    /*
     * The version is deliberately not validated.  Y.1731 clause 9 requires a
     * PDU to be "processed in accordance with whichever is numerically the
     * lower of 1) the Version field in the OAM PDU and 2) the highest version
     * number known to the receiving implementation", and lists only the
     * length and TLV-consistency checks as grounds for failing a PDU.
     * Discarding a frame because its version is unexpected is a conformance
     * violation: it silently drops the version-1 DMM and LMM that every
     * conforming peer sends, so no DMR or LMR is ever returned.
     */
    level = ETHOAM_LVL_OF(h->lvl_ver);

    for (i = 0; i < ETHOAM_INST_MAX; i++) {
        ethoam_cfm_t *c = &g_cfm[i];

        if (!ETHOAM_INST_IS_CFM(i) || !c->started || c->level != level) {
            continue;
        }
        for (j = 0; j < ETHOAM_MAX_MEP; j++) {
            ethoam_mep_t *m = &c->mep[j];

            if (!m->in_use || m->sock != s ||
                !cfm_vlan_match(m, &pkt->l2)) {
                continue;
            }
            m->rx_fc++;

            switch (h->opcode) {
            case ETHOAM_OPCODE_CCM:
                cfm_rx_ccm(c, m, pkt, pdu, len);
                break;
            case ETHOAM_OPCODE_LBM:
                cfm_rx_lbm(c, m, pkt, pdu, len);
                break;
            case ETHOAM_OPCODE_LBR:
                cfm_rx_lbr(c, m, pkt, pdu, len);
                break;
            case ETHOAM_OPCODE_LTM:
                cfm_rx_ltm(c, m, pkt, pdu, len);
                break;
            case ETHOAM_OPCODE_LTR:
                cfm_rx_ltr(c, m, pkt, pdu, len);
                break;
            default:
                (void)ethoam_1731_rx(c, m, pkt, pdu, len);
                break;
            }
            return 1;
        }
    }

    /* A CFM frame whose level has no configured instance is discarded;
     * relaying to another level is out of scope. */
    return 0;
}
