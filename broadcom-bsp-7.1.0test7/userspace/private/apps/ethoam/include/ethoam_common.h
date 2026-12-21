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
 * ethoam_common.h -- core types, logging and fixed-size pool allocator shared
 * by the ethoamd daemon and the ethoamctl CLI.
 */
#ifndef _ETHOAM_COMMON_H_
#define _ETHOAM_COMMON_H_

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#if defined(HAVE_BCM_FSBUILD)
#include "genutil_bcmstdlib_s.h"
#else
#ifndef memcpy_s
static inline int ethoam_memcpy_s(void *dest, size_t destsz, const void *src, size_t count)
{
    if (count == 0) {
        return 0;
    }
    if (dest == NULL || src == NULL || count > destsz) {
        return -1;
    }
    memcpy(dest, src, count);
    return 0;
}
#define memcpy_s(d, ds, s, ss) ethoam_memcpy_s((d), (ds), (s), (ss))
#endif
#endif

#ifndef __maybe_unused
#define __maybe_unused __attribute__((unused))
#endif

/* ------------------------------------------------------------------------- */
/* Version                                                                   */
/* ------------------------------------------------------------------------- */

#define ETHOAM_VERSION         "0.2.0"

/* ------------------------------------------------------------------------- */
/* Service instances                                                         */
/* ------------------------------------------------------------------------- */

typedef enum {
    ETHOAM_INST_3AH = 0,
    ETHOAM_INST_1AG,
    ETHOAM_INST_1AG_2,
    ETHOAM_INST_1731,
    ETHOAM_INST_1731_2,
    ETHOAM_INST_MAX
} ethoam_inst_id_t;

/* Sentinel used by "status"/"monitor" to mean "every instance". */
#define ETHOAM_INST_ALL   ETHOAM_INST_MAX

/* Bit mask over ethoam_inst_id_t. */
#define ETHOAM_INST_MASK_ALL  0x1Fu

const char *ethoam_inst_name(int inst);
int         ethoam_inst_from_name(const char *name);

/* True for the four instances that run the shared CFM/PM engine. */
#define ETHOAM_INST_IS_CFM(i)  ((i) > ETHOAM_INST_3AH && (i) < ETHOAM_INST_MAX)
/* True for the two instances that use the Y.1731 naming/feature profile. */
#define ETHOAM_INST_IS_1731(i) ((i) == ETHOAM_INST_1731 || (i) == ETHOAM_INST_1731_2)

/* ------------------------------------------------------------------------- */
/* Limits                                                                    */
/* ------------------------------------------------------------------------- */

#define ETHOAM_IFNAME_LEN      32
#define ETHOAM_NAME_LEN        48   /* MD name / MA name / MEG ID */
#define ETHOAM_MAID_LEN        48
#define ETHOAM_MAX_FRAME       2048
#define ETHOAM_MIN_FRAME       60   /* without FCS */
#define ETHOAM_MAX_RMEP        8    /* remote MEPs tracked per local MEP */
#define ETHOAM_MAX_MEP         4    /* local MEPs per CFM instance */
#define ETHOAM_MAX_TXN         16   /* concurrent pending transactions */
#define ETHOAM_MAX_SOCK        8    /* distinct interfaces */
#define ETHOAM_MAX_CLIENT      16   /* concurrent CLI connections */
#define ETHOAM_MAX_LTR         16   /* LTR replies recorded per LTM */
#define ETHOAM_TLV_VALUE_LEN   256
#define ETHOAM_ORGSPEC_LEN     512

#define ETHOAM_MEPID_MIN       1
#define ETHOAM_MEPID_MAX       8191
#define ETHOAM_LEVEL_MIN       0
#define ETHOAM_LEVEL_MAX       7
#define ETHOAM_VLAN_MIN        1
#define ETHOAM_VLAN_MAX        4094

/* ------------------------------------------------------------------------- */
/* Exit / result codes -- normative, see specification section 4.3           */
/* ------------------------------------------------------------------------- */

#define ETHOAM_RC_OK           0
#define ETHOAM_RC_USAGE        1
#define ETHOAM_RC_NO_DAEMON    2
#define ETHOAM_RC_NO_INSTANCE  3
#define ETHOAM_RC_TIMEOUT      4

/* ------------------------------------------------------------------------- */
/* EtherTypes, opcodes and reserved addresses                                */
/* ------------------------------------------------------------------------- */

#define ETHOAM_ETH_P_SLOW      0x8809   /* IEEE 802.3 Slow Protocols */
#define ETHOAM_ETH_P_CFM       0x8902   /* IEEE 802.1ag / ITU-T Y.1731 */
#define ETHOAM_TPID_8100       0x8100
#define ETHOAM_TPID_88A8       0x88A8

#define ETHOAM_3AH_SUBTYPE     0x03

/* 802.3ah OAMPDU codes */
#define ETHOAM_3AH_CODE_INFO      0x00
#define ETHOAM_3AH_CODE_EVENT     0x01
#define ETHOAM_3AH_CODE_VARREQ    0x02
#define ETHOAM_3AH_CODE_VARRESP   0x03
#define ETHOAM_3AH_CODE_LOOPBACK  0x04
#define ETHOAM_3AH_CODE_ORGSPEC   0xFE

/* 802.3ah Information TLV types */
#define ETHOAM_3AH_TLV_LOCAL      0x01
#define ETHOAM_3AH_TLV_REMOTE     0x02
#define ETHOAM_3AH_TLV_ORGSPEC    0xFE
#define ETHOAM_3AH_TLV_END        0x00

/* 802.3ah Information OAMPDU flag bits */
#define ETHOAM_3AH_FLAG_LINK_FAULT   0x0001
#define ETHOAM_3AH_FLAG_DYING_GASP   0x0002
#define ETHOAM_3AH_FLAG_CRITICAL     0x0004
#define ETHOAM_3AH_FLAG_LOCAL_EVAL   0x0008
#define ETHOAM_3AH_FLAG_LOCAL_STABLE 0x0010
#define ETHOAM_3AH_FLAG_REM_EVAL     0x0020
#define ETHOAM_3AH_FLAG_REM_STABLE   0x0040

/* 802.3ah local configuration bits (Local Information TLV oam_config octet) */
#define ETHOAM_3AH_CFG_ACTIVE        0x01
#define ETHOAM_3AH_CFG_UNIDIR        0x02
#define ETHOAM_3AH_CFG_LOOPBACK      0x04
#define ETHOAM_3AH_CFG_LINK_EVENTS   0x08
#define ETHOAM_3AH_CFG_VAR_RETRIEVAL 0x10

/*
 * 802.3ah Information TLV state octet (IEEE 802.3ah-2004 Table 57-7).
 *
 * Bits 1:0 are an enumerated Parser Action, not two independent flags: 00
 * FWD, 01 LB, 10 DISCARD, 11 reserved and shall not be sent.  Bit 2 is a
 * separate one-bit Multiplexer Action.  There is no "loopback" bit to set --
 * loopback is the *value* 01 in the low two bits, so the constant below is
 * assigned, never OR-ed into another Parser Action value.
 */
#define ETHOAM_3AH_STATE_PARSER_MASK 0x03
#define ETHOAM_3AH_STATE_PARSER_FWD  0x00
#define ETHOAM_3AH_STATE_PARSER_LB   0x01
#define ETHOAM_3AH_STATE_PARSER_DISC 0x02
#define ETHOAM_3AH_STATE_MUX_DISCARD 0x04

extern const uint8_t ethoam_mac_slow[6];      /* 01:80:C2:00:00:02 */
extern const uint8_t ethoam_oui_ieee8023[3];  /* 00:10:18 */

/*
 * IEEE 802.1ag reserves 01-80-C2-00-00-30 through 3F for CFM:
 *   30 + level  is the class-1 group, used by CCM and LBM;
 *   38 + level  is the class-2 group, used by LTM.
 * Sending an LTM to the class-1 address leaves a conforming peer deaf to it.
 */
void ethoam_cfm_mcast(uint8_t level, uint8_t out[6]);
void ethoam_cfm_mcast_ltm(uint8_t level, uint8_t out[6]);

/* ------------------------------------------------------------------------- */
/* CCM interval encoding (specification section 4.2)                         */
/* ------------------------------------------------------------------------- */

#define ETHOAM_CCM_INTERVAL_MIN   1
#define ETHOAM_CCM_INTERVAL_MAX   7

uint64_t    ethoam_ccm_interval_ns(int code);
const char *ethoam_ccm_interval_str(int code);

/* ------------------------------------------------------------------------- */
/* Helpers                                                                   */
/* ------------------------------------------------------------------------- */

/* Parse "aa:bb:cc:dd:ee:ff" (also accepts '-' separators). 0 on success. */
int  ethoam_mac_parse(const char *s, uint8_t out[6]);
/* Format to lowercase colon-separated form. buf must hold at least 18 bytes. */
const char *ethoam_mac_str(const uint8_t mac[6], char *buf, size_t len);
int  ethoam_mac_is_mcast(const uint8_t mac[6]);

/* Strict decimal parse in [lo,hi]. Returns 0 on success. */
int  ethoam_parse_int(const char *s, long lo, long hi, long *out);

/* Validate network interface name. Returns 0 on success, -1 on invalid. */
int  ethoam_validate_ifname(const char *ifname);

/* Fill an ISO-8601 millisecond timestamp (realtime) or seconds-since-boot. */
#define ETHOAM_TS_LEN 32
void ethoam_ts_realtime(char *buf, size_t len);
void ethoam_ts_mono(char *buf, size_t len);

uint64_t ethoam_now_ns(void);          /* CLOCK_MONOTONIC */
void     ethoam_ns_to_ts(uint64_t ns, struct timespec *ts);

/* ------------------------------------------------------------------------- */
/* Fixed-size pool allocator                                                 */
/*                                                                           */
/* Per specification section 6.6 the daemon pre-allocates its packet buffers  */
/* and per-MEP state instead of relying on mlockall(MCL_FUTURE), which is     */
/* unsafe on a 128-256 MB CPE.                                               */
/* ------------------------------------------------------------------------- */

typedef struct {
    void   *base;
    size_t  obj_size;
    int     count;
    int     used;
    uint8_t *inuse;       /* one byte per object */
} ethoam_pool_t;

int   __maybe_unused ethoam_pool_init(ethoam_pool_t *p, size_t obj_size, int count);
void  __maybe_unused *ethoam_pool_get(ethoam_pool_t *p);
void  __maybe_unused  ethoam_pool_put(ethoam_pool_t *p, void *obj);
void  __maybe_unused  ethoam_pool_fini(ethoam_pool_t *p);

/* ------------------------------------------------------------------------- */
/* Logging (stderr / syslog); the normative result channel is the event       */
/* stream in ethoam_output.h, not these macros.                              */
/* ------------------------------------------------------------------------- */

extern int ethoam_debug_level;

#define ETHOAM_LOG(lvl, fmt, ...)                                           \
    do {                                                                    \
        if (ethoam_debug_level >= (lvl)) {                                  \
            fprintf(stderr, "ethoam[%s:%d] " fmt "\n",                      \
                    __func__, __LINE__, ##__VA_ARGS__);                     \
        }                                                                   \
    } while (0)

#define ETHOAM_ERR(fmt, ...)   ETHOAM_LOG(0, "ERR  " fmt, ##__VA_ARGS__)
#define ETHOAM_WARN(fmt, ...)  ETHOAM_LOG(1, "WARN " fmt, ##__VA_ARGS__)
#define ETHOAM_INFO(fmt, ...)  ETHOAM_LOG(2, "INFO " fmt, ##__VA_ARGS__)
#define ETHOAM_DBG(fmt, ...)   ETHOAM_LOG(3, "DBG  " fmt, ##__VA_ARGS__)

#endif /* _ETHOAM_COMMON_H_ */
