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
 * test_bpf.c -- run the OAM filter program against synthetic frames.
 *
 * BPF jump-offset bugs are invisible to code review and only reproducible by
 * executing the program, which is why this test exists: an earlier revision of
 * the filter jumped past the BPF_LD that reloads the accumulator, so the
 * tagged paths compared a stale value and the ldh [16] arm was unreachable.
 */
#include <stdint.h>
#include <string.h>

#include <linux/filter.h>

#include "ethoam_socket.h"
#include "ethoam_test.h"

/* Interpreter for the classic-BPF subset the filter uses. */
static uint32_t bpf_run(const struct sock_filter *prog, int plen,
                        const uint8_t *pkt, int len)
{
    uint32_t acc = 0;
    int      pc;

    for (pc = 0; pc < plen; pc++) {
        const struct sock_filter *ins = &prog[pc];

        switch (ins->code) {
        case BPF_LD | BPF_H | BPF_ABS:
            if ((int)ins->k + 2 > len) {
                return 0;           /* out-of-bounds load drops the frame */
            }
            acc = (uint32_t)((pkt[ins->k] << 8) | pkt[ins->k + 1]);
            break;

        case BPF_JMP | BPF_JEQ | BPF_K:
            pc += (acc == ins->k) ? ins->jt : ins->jf;
            break;

        case BPF_RET | BPF_K:
            return ins->k;

        default:
            return 0xDEADBEEFu;     /* unsupported opcode: fail loudly */
        }
    }
    return 0;
}

static int run(const uint8_t *pkt, int len)
{
    uint32_t rc = bpf_run(ethoam_bpf_qinq_code, ethoam_bpf_qinq_len, pkt, len);

    ETHOAM_CHECK(rc != 0xDEADBEEFu, "unsupported BPF opcode reached");
    return (rc != 0) ? 1 : 0;
}

static int build(uint8_t *f, const uint16_t *tpids, int ntags, uint16_t et)
{
    int off = 0;
    int i;

    memset(f, 0, 128);
    f[0] = 0x01; f[1] = 0x80; f[2] = 0xC2;      /* reserved multicast dest */
    f[5] = 0x30;
    f[6] = 0x02; f[7] = 0x10; f[8] = 0x18;      /* arbitrary source        */
    off = 12;
    for (i = 0; i < ntags; i++) {
        f[off++] = (uint8_t)(tpids[i] >> 8);
        f[off++] = (uint8_t)(tpids[i] & 0xFF);
        f[off++] = 0x00;
        f[off++] = 0x64;                        /* VID 100 */
    }
    f[off++] = (uint8_t)(et >> 8);
    f[off++] = (uint8_t)(et & 0xFF);
    return 64;                                  /* padded minimum frame */
}

void test_bpf(void)
{
    static const uint16_t q[]    = { 0x8100 };
    static const uint16_t s[]    = { 0x88A8 };
    static const uint16_t qinq[] = { 0x8100, 0x8100 };
    static const uint16_t sq[]   = { 0x88A8, 0x8100 };
    static const uint16_t ss[]   = { 0x88A8, 0x88A8 };
    static const uint16_t tri[]  = { 0x8100, 0x8100, 0x8100 };
    uint8_t f[128];
    int     n;

    /* Untagged: both OAM EtherTypes pass, anything else drops. */
    n = build(f, NULL, 0, 0x8809);
    ETHOAM_EQ_INT(run(f, n), 1, "untagged 0x8809");
    n = build(f, NULL, 0, 0x8902);
    ETHOAM_EQ_INT(run(f, n), 1, "untagged 0x8902");
    n = build(f, NULL, 0, 0x0800);
    ETHOAM_EQ_INT(run(f, n), 0, "untagged IPv4");
    n = build(f, NULL, 0, 0x86DD);
    ETHOAM_EQ_INT(run(f, n), 0, "untagged IPv6");

    /* One tag, both TPIDs. */
    n = build(f, q, 1, 0x8809);
    ETHOAM_EQ_INT(run(f, n), 1, "0x8100 + 0x8809");
    n = build(f, q, 1, 0x8902);
    ETHOAM_EQ_INT(run(f, n), 1, "0x8100 + 0x8902");
    n = build(f, q, 1, 0x0800);
    ETHOAM_EQ_INT(run(f, n), 0, "0x8100 + IPv4");
    n = build(f, s, 1, 0x8902);
    ETHOAM_EQ_INT(run(f, n), 1, "0x88A8 + 0x8902");

    /* QinQ, every TPID combination. */
    n = build(f, qinq, 2, 0x8902);
    ETHOAM_EQ_INT(run(f, n), 1, "0x8100/0x8100 + 0x8902");
    n = build(f, sq, 2, 0x8902);
    ETHOAM_EQ_INT(run(f, n), 1, "0x88A8/0x8100 + 0x8902");
    n = build(f, ss, 2, 0x8809);
    ETHOAM_EQ_INT(run(f, n), 1, "0x88A8/0x88A8 + 0x8809");
    n = build(f, qinq, 2, 0x0800);
    ETHOAM_EQ_INT(run(f, n), 0, "QinQ + IPv4");

    /* Triple tagging is out of scope and must not pass. */
    n = build(f, tri, 3, 0x8902);
    ETHOAM_EQ_INT(run(f, n), 0, "triple tag + 0x8902");

    /* The whole frame must be captured, never truncated. */
    ETHOAM_EQ_INT(bpf_run(ethoam_bpf_qinq_code, ethoam_bpf_qinq_len, f,
                          build(f, NULL, 0, 0x8809)),
                  0xFFFFFFFFu, "accept length");
}
