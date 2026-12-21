/*
* <:copyright-BRCM:2014:DUAL/GPL:standard
* 
*    Copyright (c) 2014 Broadcom 
*    All Rights Reserved
* 
* Unless you and Broadcom execute a separate written software license
* agreement governing use of this software, this software is licensed
* to you under the terms of the GNU General Public License version 2
* (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
* with the following added to such license:
* 
*    As a special exception, the copyright holders of this software give
*    you permission to link this software with independent modules, and
*    to copy and distribute the resulting executable under terms of your
*    choice, provided that you also meet, for each linked independent
*    module, the terms and conditions of the license of that module.
*    An independent module is a module which is not derived from this
*    software.  The special exception does not apply to any modifications
*    of the software.
* 
* Not withstanding the above, under no circumstances may you combine
* this software in any way with any other Broadcom software provided
* under a license other than the GPL, without Broadcom's express prior
* written consent.
* 
* :>
*/
/* Some code in this file is created using AI */

#ifndef _BCM_SKB_DEFINES_
#define _BCM_SKB_DEFINES_

#if defined(__KERNEL__)
#include <linux/types.h>  /* for kernel integer types */
#else
#include <inttypes.h>  /* for the various integer types */
#endif

#if !defined(CONFIG_BCM_SKB_BCMMARK_SUPPORT) && !defined(SKB_BCMMARK_SUPPORT)
/** skb->mark bits layout: (32 bits) **/
/* [0:4]    - queue */
#define SKBMARK_Q_POS                       0
#define SKBMARK_Q_BITS                      5
#define Q_MARK_FIELD(ptr)                   ((ptr)->mark)
#define Q_TYPE                              unsigned int
/* [0:2]    - queue priority */
#define SKBMARK_Q_PRIO_POS                  0
#define SKBMARK_Q_PRIO_BITS                 3
#define Q_PRIO_MARK_FIELD(ptr)              ((ptr)->mark)
#define Q_PRIO_TYPE                         unsigned int
/* [4]      - service_queue_enable_mark */
#define SKBMARK_SQ_EN_MARK_POS              4
#define SKBMARK_SQ_EN_MARK_BITS             1
#define SQ_EN_MARK_FIELD(ptr)               ((ptr)->mark)
#define SQ_EN_TYPE                          unsigned int
/* [5:10]   - policer_id*/
#define SKBMARK_POLICER_ID_POS              5
#define SKBMARK_POLICER_ID_BITS             6
#define POLICER_ID_MARK_FIELD(ptr)          ((ptr)->mark)
#define POLICER_ID_TYPE                     unsigned int
/* [11:18]  - flow_id */
#define SKBMARK_FLOW_ID_POS                 11
#define SKBMARK_FLOW_ID_BITS                8
#define FLOW_ID_MARK_FIELD(ptr)             ((ptr)->mark)
#define FLOW_ID_TYPE                        unsigned int
/* [19]     - iq_prio */
#define SKBMARK_IQPRIO_MARK_POS             19
#define SKBMARK_IQPRIO_MARK_BITS            1
#define IQPRIO_MARK_FIELD(ptr)              ((ptr)->mark)
#define IQPRIO_TYPE                         unsigned int
/* [20:26]  - port i.e. gem_id*/
#define SKBMARK_PORT_POS                    20
#define SKBMARK_PORT_BITS                   7
#define PORT_MARK_FIELD(ptr)                ((ptr)->mark)
#define PORT_TYPE                           unsigned int
/* [27:31]  - service_queue_id*/
#define SKBMARK_SQ_ID_MARK_POS              27
#define SKBMARK_SQ_ID_MARK_BITS             5
#define SQ_ID_MARK_FIELD(ptr)               ((ptr)->mark)
#define SQ_ID_TYPE                          unsigned int
/* [27]     - iffwan_mark */
#define SKBMARK_IFFWAN_MARK_POS             27
#define SKBMARK_IFFWAN_MARK_BITS            1
#define IFFWAN_MARK_FIELD(ptr)              ((ptr)->mark)
#define IFFWAN_TYPE                         unsigned int
/* [29:31]  - policy_routing */
#define SKBMARK_POLICY_RTNG_POS             29
#define SKBMARK_POLICY_RTNG_BITS            3
#define POLICY_RTNG_MARK_FIELD(ptr)         ((ptr)->mark)
#define POLICY_RTNG_TYPE                    unsigned int
/** skb->mark bits layout end (32 bits) **/
/** skb->bcmmark bits layout: (64 bits) **/
/* [30]     - drop eligibility */
#define SKBMARK_DROP_ELIGIBILITY_POS            30
#define SKBMARK_DROP_ELIGIBILITY_BITS           1
#define DROP_ELIGIBILITY_MARK_FIELD(ptr)        ((ptr)->bcmmark)
#define DROP_ELIGIBILITY_TYPE                   uint64_t
/* [31]     - drop_monitor*/
#define SKBMARK_DROP_MONITOR_POS                31
#define SKBMARK_DROP_MONITOR_BITS               1
#define DROP_MONITOR_MARK_FIELD(ptr)            ((ptr)->bcmmark)
#define DROP_MONITOR_TYPE                       uint64_t
/* [32:63]  - unused */
/** skb->bcmmark bits layout end (64 bits) **/

#else /* defined(CONFIG_BCM_SKB_BCMMARK_SUPPORT) */

/** skb->mark bits layout: (32 bits) **/
/* [0:4]    - egress queue */
#define SKBMARK_Q_POS                       0
#define SKBMARK_Q_BITS                      5
#define Q_MARK_FIELD(ptr)                   ((ptr)->mark)
#define Q_TYPE                              unsigned int
/* [0:2]    - queue priority (backwards compatibility with old driver code)*/
#define SKBMARK_Q_PRIO_POS                  0
#define SKBMARK_Q_PRIO_BITS                 3
#define Q_PRIO_MARK_FIELD(ptr)              ((ptr)->mark)
#define Q_PRIO_TYPE                         unsigned int
/* [5:28]   - unused by BRCM driver code */

/* [29:31]  - policy_routing */
#define SKBMARK_POLICY_RTNG_POS             29
#define SKBMARK_POLICY_RTNG_BITS            3
#define POLICY_RTNG_MARK_FIELD(ptr)         ((ptr)->mark)
#define POLICY_RTNG_TYPE                    unsigned int


/** skb->mark bits layout end (32 bits) **/
/** skb->bcmmark bits layout: (64 bits) **/
/* [0]     - iffwan_mark */
#define SKBMARK_IFFWAN_MARK_POS             0
#define SKBMARK_IFFWAN_MARK_BITS            1
#define IFFWAN_MARK_FIELD(ptr)              ((ptr)->bcmmark)
#define IFFWAN_TYPE                         uint64_t
/* [1]     - iqprio_mark */
#define SKBMARK_IQPRIO_MARK_POS             1
#define SKBMARK_IQPRIO_MARK_BITS            1
#define IQPRIO_MARK_FIELD(ptr)              ((ptr)->bcmmark)
#define IQPRIO_TYPE                         uint64_t
/* [2]     - service_queue_enable_mark */
#define SKBMARK_SQ_EN_MARK_POS              2
#define SKBMARK_SQ_EN_MARK_BITS             1
#define SQ_EN_MARK_FIELD(ptr)               ((ptr)->bcmmark)
#define SQ_EN_TYPE                          uint64_t
/* [3:7]    - service_queue_id */
#define SKBMARK_SQ_ID_MARK_POS              3
#define SKBMARK_SQ_ID_MARK_BITS             5
#define SQ_ID_MARK_FIELD(ptr)               ((ptr)->bcmmark)
#define SQ_ID_TYPE                          uint64_t
/* [8:15]   - policer_id*/
#define SKBMARK_POLICER_ID_POS              8
#define SKBMARK_POLICER_ID_BITS             8
#define POLICER_ID_MARK_FIELD(ptr)          ((ptr)->bcmmark)
#define POLICER_ID_TYPE                     uint64_t
/* [16:23]  - flow_id */
#define SKBMARK_FLOW_ID_POS                 16
#define SKBMARK_FLOW_ID_BITS                8
#define FLOW_ID_MARK_FIELD(ptr)             ((ptr)->bcmmark)
#define FLOW_ID_TYPE                        uint64_t
/* [24:31]  - port i.e. gem_id */
#define SKBMARK_PORT_POS                    24
#define SKBMARK_PORT_BITS                   8
#define PORT_MARK_FIELD(ptr)                ((ptr)->bcmmark)
#define PORT_TYPE                           uint64_t
/* [32]     - drop eligibility */
#define SKBMARK_DROP_ELIGIBILITY_POS        32
#define SKBMARK_DROP_ELIGIBILITY_BITS       1
#define DROP_ELIGIBILITY_MARK_FIELD(ptr)    ((ptr)->bcmmark)
#define DROP_ELIGIBILITY_TYPE               uint64_t
/* [33]     - loopback */
#define SKBMARK_LOOPBACK_POS                33
#define SKBMARK_LOOPBACK_BITS               1
#define LOOPBACK_MARK_FIELD(ptr)            ((ptr)->bcmmark)
#define LOOPBACK_TYPE                       uint64_t
/* [34:62]  - unused */

/* [63]     - drop_monitor */
#define SKBMARK_DROP_MONITOR_POS            63
#define SKBMARK_DROP_MONITOR_BITS           1
#define DROP_MONITOR_MARK_FIELD(ptr)        ((ptr)->bcmmark)
#define DROP_MONITOR_TYPE                   uint64_t
/** skb->bcmmark bits layout end (64 bits) **/

#endif /* defined(CONFIG_BCM_SKB_BCMMARK_SUPPORT) */

/* Main bit field operation macros
 * Always compute with ULL to avoid shift overflow, caller casts to correct type */
#define __MASK(pos, bits) (((1ULL << (bits)) - 1ULL) << (pos))
#define __SET(mark, value, pos, mask) (((mark) & ~(mask)) | (((uint64_t)(value)) << (pos)))
#define __GET(mark, pos, mask) (((mark) & (mask)) >> (pos))

#define SKBMARK_Q_S                         SKBMARK_Q_POS
#define SKBMARK_Q_M                         ((Q_TYPE)__MASK(SKBMARK_Q_POS, SKBMARK_Q_BITS))
#define SKBMARK_GET_Q(mark)                 __GET(mark, SKBMARK_Q_POS, SKBMARK_Q_M)
#define SKBMARK_SET_Q(mark, val)            ((Q_TYPE)__SET(mark, val, SKBMARK_Q_POS, SKBMARK_Q_M))

#define SKBMARK_Q_PRIO_S                    SKBMARK_Q_PRIO_POS
#define SKBMARK_Q_PRIO_M                    ((Q_PRIO_TYPE)__MASK(SKBMARK_Q_PRIO_POS, SKBMARK_Q_PRIO_BITS))
#define SKBMARK_GET_Q_PRIO(mark)            __GET(mark, SKBMARK_Q_PRIO_POS, SKBMARK_Q_PRIO_M)
#define SKBMARK_SET_Q_PRIO(mark, val)       ((Q_PRIO_TYPE)__SET(mark, val, SKBMARK_Q_PRIO_POS, SKBMARK_Q_PRIO_M))

#define SKBMARK_SQ_EN_MARK_S                SKBMARK_SQ_EN_MARK_POS
#define SKBMARK_SQ_EN_MARK_M                ((SQ_EN_TYPE)__MASK(SKBMARK_SQ_EN_MARK_POS, SKBMARK_SQ_EN_MARK_BITS))
#define SKBMARK_GET_SQ_EN_MARK(mark)        __GET(mark, SKBMARK_SQ_EN_MARK_POS, SKBMARK_SQ_EN_MARK_M)
#define SKBMARK_SET_SQ_EN_MARK(mark, val)   ((SQ_EN_TYPE)__SET(mark, val, SKBMARK_SQ_EN_MARK_POS, SKBMARK_SQ_EN_MARK_M))
#define SKBMARK_CLEAR_SQ_EN_MARK(mark)      ((SQ_EN_TYPE)__SET(mark, 0, SKBMARK_SQ_EN_MARK_POS, SKBMARK_SQ_EN_MARK_M))

#define SKBMARK_POLICER_ID_S                     SKBMARK_POLICER_ID_POS
#define SKBMARK_POLICER_ID_M                     ((POLICER_ID_TYPE)__MASK(SKBMARK_POLICER_ID_POS, SKBMARK_POLICER_ID_BITS))
#define SKBMARK_GET_POLICER_ID(mark)             __GET(mark, SKBMARK_POLICER_ID_POS, SKBMARK_POLICER_ID_M)
#define SKBMARK_SET_POLICER_ID(mark, val)        ((POLICER_ID_TYPE)__SET(mark, val, SKBMARK_POLICER_ID_POS, SKBMARK_POLICER_ID_M))

#define SKBMARK_FLOW_ID_S                   SKBMARK_FLOW_ID_POS
#define SKBMARK_FLOW_ID_M                   ((FLOW_ID_TYPE)__MASK(SKBMARK_FLOW_ID_POS, SKBMARK_FLOW_ID_BITS))
#define SKBMARK_GET_FLOW_ID(mark)           __GET(mark, SKBMARK_FLOW_ID_POS, SKBMARK_FLOW_ID_M)
#define SKBMARK_SET_FLOW_ID(mark, val)      ((FLOW_ID_TYPE)__SET(mark, val, SKBMARK_FLOW_ID_POS, SKBMARK_FLOW_ID_M))

#define SKBMARK_IQPRIO_MARK_S               SKBMARK_IQPRIO_MARK_POS
#define SKBMARK_IQPRIO_MARK_M               ((IQPRIO_TYPE)__MASK(SKBMARK_IQPRIO_MARK_POS, SKBMARK_IQPRIO_MARK_BITS))
#define SKBMARK_GET_IQPRIO_MARK(mark)       __GET(mark, SKBMARK_IQPRIO_MARK_POS, SKBMARK_IQPRIO_MARK_M)
#define SKBMARK_SET_IQPRIO_MARK(mark, val)  ((IQPRIO_TYPE)__SET(mark, val, SKBMARK_IQPRIO_MARK_POS, SKBMARK_IQPRIO_MARK_M))

#define SKBMARK_PORT_S                      SKBMARK_PORT_POS
#define SKBMARK_PORT_M                      ((PORT_TYPE)__MASK(SKBMARK_PORT_POS, SKBMARK_PORT_BITS))
#define SKBMARK_GET_PORT(mark)              __GET(mark, SKBMARK_PORT_POS, SKBMARK_PORT_M)
#define SKBMARK_SET_PORT(mark, val)         ((PORT_TYPE)__SET(mark, val, SKBMARK_PORT_POS, SKBMARK_PORT_M))

#define SKBMARK_IFFWAN_MARK_S               SKBMARK_IFFWAN_MARK_POS
#define SKBMARK_IFFWAN_MARK_M               ((IFFWAN_TYPE)__MASK(SKBMARK_IFFWAN_MARK_POS, SKBMARK_IFFWAN_MARK_BITS))
#define SKBMARK_GET_IFFWAN_MARK(mark)       __GET(mark, SKBMARK_IFFWAN_MARK_POS, SKBMARK_IFFWAN_MARK_M)
#define SKBMARK_SET_IFFWAN_MARK(mark, val)  ((IFFWAN_TYPE)__SET(mark, val, SKBMARK_IFFWAN_MARK_POS, SKBMARK_IFFWAN_MARK_M))

#define SKBMARK_POLICY_RTNG_S               SKBMARK_POLICY_RTNG_POS
#define SKBMARK_POLICY_RTNG_M               ((POLICY_RTNG_TYPE)__MASK(SKBMARK_POLICY_RTNG_POS, SKBMARK_POLICY_RTNG_BITS))
#define SKBMARK_GET_POLICY_RTNG(mark)       __GET(mark, SKBMARK_POLICY_RTNG_POS, SKBMARK_POLICY_RTNG_M)
#define SKBMARK_SET_POLICY_RTNG(mark, val)  ((POLICY_RTNG_TYPE)__SET(mark, val, SKBMARK_POLICY_RTNG_POS, SKBMARK_POLICY_RTNG_M))

/* Overlaps with SKBMARK_IFFWAN and SKBMARK_POLICY_RTNG */
#define SKBMARK_SQ_ID_MARK_S                SKBMARK_SQ_ID_MARK_POS
#define SKBMARK_SQ_ID_MARK_M                ((SQ_ID_TYPE)__MASK(SKBMARK_SQ_ID_MARK_POS, SKBMARK_SQ_ID_MARK_BITS))
#define SKBMARK_GET_SQ_ID_MARK(mark)        __GET(mark, SKBMARK_SQ_ID_MARK_POS, SKBMARK_SQ_ID_MARK_M)
#define SKBMARK_SET_SQ_ID_MARK(mark, val)   ((SQ_ID_TYPE)__SET(mark, val, SKBMARK_SQ_ID_MARK_POS, SKBMARK_SQ_ID_MARK_M))


#define WLAN_PRIORITY_BIT_POS  (1)
#define WLAN_PRIORITY_MASK     (0x7 << WLAN_PRIORITY_BIT_POS)
#define GET_WLAN_PRIORITY(VAL) ((VAL & WLAN_PRIORITY_MASK) >> WLAN_PRIORITY_BIT_POS)
#define SET_WLAN_PRIORITY(ENCODEVAL, PRIO) ((ENCODEVAL & (~WLAN_PRIORITY_MASK)) | (PRIO << WLAN_PRIORITY_BIT_POS))

#define WLAN_IQPRIO_BIT_POS    (0)
#define WLAN_IQPRIO_MASK       (0x1 << WLAN_IQPRIO_BIT_POS)
#define GET_WLAN_IQPRIO(VAL)   ((VAL & WLAN_IQPRIO_MASK) >> WLAN_IQPRIO_BIT_POS)
#define SET_WLAN_IQPRIO(ENCODEVAL, IQPRIO) ((ENCODEVAL & (~WLAN_IQPRIO_MASK)) | (IQPRIO << WLAN_IQPRIO_BIT_POS))

/* For backward compatibility with driver code - use SKBMARK_Q_PRIO_S and SKBMARK_Q_PRIO_M directly when possible */
#define PRIO_LOC_NFMARK   SKBMARK_Q_PRIO_S
#define PRIO_LOC_NFMASK   SKBMARK_Q_PRIO_M

#define SKBMARK_DROP_ELIGIBILITY_S              SKBMARK_DROP_ELIGIBILITY_POS
#define SKBMARK_DROP_ELIGIBILITY_M              ((DROP_ELIGIBILITY_TYPE)__MASK(SKBMARK_DROP_ELIGIBILITY_POS, SKBMARK_DROP_ELIGIBILITY_BITS))
#define SKBMARK_GET_DROP_ELIGIBILITY(mark)      __GET(mark, SKBMARK_DROP_ELIGIBILITY_POS, SKBMARK_DROP_ELIGIBILITY_M)
#define SKBMARK_SET_DROP_ELIGIBILITY(mark, val) ((DROP_ELIGIBILITY_TYPE)__SET(mark, val, SKBMARK_DROP_ELIGIBILITY_POS, SKBMARK_DROP_ELIGIBILITY_M))

#define SKBMARK_DROP_MONITOR_S                  SKBMARK_DROP_MONITOR_POS
#define SKBMARK_DROP_MONITOR_M                  ((DROP_MONITOR_TYPE)__MASK(SKBMARK_DROP_MONITOR_POS, SKBMARK_DROP_MONITOR_BITS))
#define SKBMARK_GET_DROP_MONITOR(mark)          __GET(mark, SKBMARK_DROP_MONITOR_POS, SKBMARK_DROP_MONITOR_M)
#define SKBMARK_SET_DROP_MONITOR(mark, val)     ((DROP_MONITOR_TYPE)__SET(mark, val, SKBMARK_DROP_MONITOR_POS, SKBMARK_DROP_MONITOR_M))

#if defined(CONFIG_BCM_SKB_BCMMARK_SUPPORT) || defined(SKB_BCMMARK_SUPPORT)
#define SKBMARK_LOOPBACK_S                      SKBMARK_LOOPBACK_POS
#define SKBMARK_LOOPBACK_M                      ((LOOPBACK_TYPE)__MASK(SKBMARK_LOOPBACK_POS, SKBMARK_LOOPBACK_BITS))
#define SKBMARK_GET_LOOPBACK(mark)              __GET(mark, SKBMARK_LOOPBACK_POS, SKBMARK_LOOPBACK_M)
#define SKBMARK_SET_LOOPBACK(mark, val)         ((LOOPBACK_TYPE)__SET(mark, val, SKBMARK_LOOPBACK_POS, SKBMARK_LOOPBACK_M))
#endif /* CONFIG_BCM_SKB_BCMMARK_SUPPORT */

/*
 *------------------------------------------------------------------------------
 * SKBMARK Accessor Functions
 * 
 * These inline functions provide type-safe access to SKBMARK fields.
 * 
 * Organization:
 *   1. SKB accessor functions (struct sk_buff *) - Kernel only (not RDP_ARCH_SIM)
 *   2. FKB accessor functions (FkBuff_t *) - Kernel only (not RDP_ARCH_SIM)
 *   3. NBuff accessor functions (pNBuff_t) - Kernel only (not RDP_ARCH_SIM)
 *   4. Blog accessor functions (Blog_t *) - RDP firmware OR Kernel with Blog
 * 
 * Compilation Guards:
 *   - SKB/FKB/NBuff: #if defined(__KERNEL__) && !defined(RDP_ARCH_SIM)
 *   - Blog: #if defined(RDP_ARCH_SIM) || (defined(__KERNEL__) && defined(CONFIG_BLOG))
 *------------------------------------------------------------------------------
 */

/*
 *------------------------------------------------------------------------------
 * SKB Accessor Functions (struct sk_buff *)
 * Available in: Kernel context only (NOT in RDP_ARCH_SIM)
 *------------------------------------------------------------------------------
 */
#if defined(__KERNEL__) && !defined(RDP_ARCH_SIM)
#include <linux/skbuff.h>

static inline __u32 skb_bcmmark_get_q(struct sk_buff *skb_p)
{
    return SKBMARK_GET_Q(Q_MARK_FIELD(skb_p));
}

static inline void skb_bcmmark_set_q(struct sk_buff *skb_p, __u32 q)
{
    Q_MARK_FIELD(skb_p) = SKBMARK_SET_Q(Q_MARK_FIELD(skb_p), q);
}

static inline __u32 skb_bcmmark_get_policer_id(struct sk_buff *skb_p)
{
    return SKBMARK_GET_POLICER_ID(POLICER_ID_MARK_FIELD(skb_p));
}

static inline void skb_bcmmark_set_policer_id(struct sk_buff *skb_p, __u32 policer_id)
{
    POLICER_ID_MARK_FIELD(skb_p) = SKBMARK_SET_POLICER_ID(POLICER_ID_MARK_FIELD(skb_p), policer_id);
}

static inline __u32 skb_bcmmark_get_flow_id(struct sk_buff *skb_p)
{
    return SKBMARK_GET_FLOW_ID(FLOW_ID_MARK_FIELD(skb_p));
}

static inline void skb_bcmmark_set_flow_id(struct sk_buff *skb_p, __u32 flow)
{
    FLOW_ID_MARK_FIELD(skb_p) = SKBMARK_SET_FLOW_ID(FLOW_ID_MARK_FIELD(skb_p), flow);
}

static inline __u32 skb_bcmmark_get_iqprio_mark(struct sk_buff *skb_p)
{
    return SKBMARK_GET_IQPRIO_MARK(IQPRIO_MARK_FIELD(skb_p));
}

static inline void skb_bcmmark_set_iqprio_mark(struct sk_buff *skb_p, __u32 iqprio_mark)
{
    IQPRIO_MARK_FIELD(skb_p) = SKBMARK_SET_IQPRIO_MARK(IQPRIO_MARK_FIELD(skb_p), iqprio_mark);
}

static inline __u32 skb_bcmmark_get_port(struct sk_buff *skb_p)
{
    return SKBMARK_GET_PORT(PORT_MARK_FIELD(skb_p));
}

static inline void skb_bcmmark_set_port(struct sk_buff *skb_p, __u32 port)
{
    PORT_MARK_FIELD(skb_p) = SKBMARK_SET_PORT(PORT_MARK_FIELD(skb_p), port);
}

static inline __u32 skb_bcmmark_get_iffwan_mark(struct sk_buff *skb_p)
{
    return SKBMARK_GET_IFFWAN_MARK(IFFWAN_MARK_FIELD(skb_p));
}

static inline void skb_bcmmark_set_iffwan_mark(struct sk_buff *skb_p, __u32 iffwan_mark)
{
    IFFWAN_MARK_FIELD(skb_p) = SKBMARK_SET_IFFWAN_MARK(IFFWAN_MARK_FIELD(skb_p), iffwan_mark);
}

static inline __u32 skb_bcmmark_get_policy_rtng(struct sk_buff *skb_p)
{
    return SKBMARK_GET_POLICY_RTNG(POLICY_RTNG_MARK_FIELD(skb_p));
}

static inline void skb_bcmmark_set_policy_rtng(struct sk_buff *skb_p, __u32 policy)
{
    POLICY_RTNG_MARK_FIELD(skb_p) = SKBMARK_SET_POLICY_RTNG(POLICY_RTNG_MARK_FIELD(skb_p), policy);
}

static inline __u32 skb_bcmmark_get_sq_id_mark(struct sk_buff *skb_p)
{
    return SKBMARK_GET_SQ_ID_MARK(SQ_ID_MARK_FIELD(skb_p));
}

static inline void skb_bcmmark_set_sq_id_mark(struct sk_buff *skb_p, __u32 sq_id_mark)
{
    SQ_ID_MARK_FIELD(skb_p) = SKBMARK_SET_SQ_ID_MARK(SQ_ID_MARK_FIELD(skb_p), sq_id_mark);
}

static inline __u32 skb_bcmmark_get_q_prio(struct sk_buff *skb_p)
{
    return SKBMARK_GET_Q_PRIO(Q_PRIO_MARK_FIELD(skb_p));
}

static inline void skb_bcmmark_set_q_prio(struct sk_buff *skb_p, __u32 q)
{
    Q_PRIO_MARK_FIELD(skb_p) = SKBMARK_SET_Q_PRIO(Q_PRIO_MARK_FIELD(skb_p), q);
}

static inline __u32 skb_bcmmark_get_sq_en_mark(struct sk_buff *skb_p)
{
    return SKBMARK_GET_SQ_EN_MARK(SQ_EN_MARK_FIELD(skb_p));
}

static inline void skb_bcmmark_set_sq_en_mark(struct sk_buff *skb_p, __u32 sq_en_mark)
{
    SQ_EN_MARK_FIELD(skb_p) = SKBMARK_SET_SQ_EN_MARK(SQ_EN_MARK_FIELD(skb_p), sq_en_mark);
}

static inline void skb_bcmmark_clear_sq_en_mark(struct sk_buff *skb_p)
{
    SQ_EN_MARK_FIELD(skb_p) = SKBMARK_CLEAR_SQ_EN_MARK(SQ_EN_MARK_FIELD(skb_p));
}

#if defined(CONFIG_BCM_KF_SKB_EXT)

static inline __u8 skb_bcmmark_get_drop_eligibility(struct sk_buff *skb_p)
{
    return SKBMARK_GET_DROP_ELIGIBILITY(DROP_ELIGIBILITY_MARK_FIELD(skb_p));
}

static inline void skb_bcmmark_set_drop_eligibility(struct sk_buff *skb_p, __u8 new_val)
{
    DROP_ELIGIBILITY_MARK_FIELD(skb_p) = SKBMARK_SET_DROP_ELIGIBILITY(DROP_ELIGIBILITY_MARK_FIELD(skb_p), new_val);
}

/* Drop Monitor */
static inline __u64 skb_bcmmark_get_drop_monitor(struct sk_buff *skb_p)
{
    return SKBMARK_GET_DROP_MONITOR(DROP_MONITOR_MARK_FIELD(skb_p));
}

static inline void skb_bcmmark_set_drop_monitor(struct sk_buff *skb_p, __u64 new_val)
{
    DROP_MONITOR_MARK_FIELD(skb_p) = SKBMARK_SET_DROP_MONITOR(DROP_MONITOR_MARK_FIELD(skb_p), new_val);
}

#if defined(CONFIG_BCM_SKB_BCMMARK_SUPPORT) || defined(SKB_BCMMARK_SUPPORT)
/* Loopback */
static inline __u8 skb_bcmmark_get_loopback(struct sk_buff *skb_p)
{
    return SKBMARK_GET_LOOPBACK(LOOPBACK_MARK_FIELD(skb_p));
}

static inline void skb_bcmmark_set_loopback(struct sk_buff *skb_p, __u8 new_val)
{
    LOOPBACK_MARK_FIELD(skb_p) = SKBMARK_SET_LOOPBACK(LOOPBACK_MARK_FIELD(skb_p), new_val);
}
#endif /* CONFIG_BCM_SKB_BCMMARK_SUPPORT */
#endif /* CONFIG_BCM_KF_SKB_EXT */

/* Encode skb mark priority to wlan prioority */
static inline __u32 skb_bcmmark_get_wlan_priority(struct sk_buff *skb_p)
{
    __u32 wl_prio = 0;

    wl_prio = SET_WLAN_PRIORITY(wl_prio, skb_bcmmark_get_q_prio(skb_p));
    wl_prio = SET_WLAN_IQPRIO(wl_prio, skb_bcmmark_get_iqprio_mark(skb_p));

    return wl_prio;
}

/* Encode skb mark priority to wlan prioority */
static inline void skb_bcmmark_set_wlan_priority(struct sk_buff *skb_p, __u32 wl_prio)
{
    skb_bcmmark_set_q_prio(skb_p, GET_WLAN_PRIORITY(wl_prio));
    skb_bcmmark_set_iqprio_mark(skb_p, GET_WLAN_IQPRIO(wl_prio));
}
#endif /* __KERNEL__ && !RDP_ARCH_SIM */

/*
 *------------------------------------------------------------------------------
 * FKB Accessor Functions (FkBuff_t *)
 * Available in: Kernel context only (NOT in RDP_ARCH_SIM)
 *------------------------------------------------------------------------------
 */
#if defined(__KERNEL__) && defined(CONFIG_BCM_KF_NBUFF) && !defined(RDP_ARCH_SIM)
#include <linux/nbuff.h>

static inline __u32 fkb_bcmmark_get_q(FkBuff_t *fkb_p)
{
    return SKBMARK_GET_Q(Q_MARK_FIELD(fkb_p));
}

static inline void fkb_bcmmark_set_q(FkBuff_t *fkb_p, __u32 q)
{
    Q_MARK_FIELD(fkb_p) = SKBMARK_SET_Q(Q_MARK_FIELD(fkb_p), q);
}

static inline __u32 fkb_bcmmark_get_policer_id(FkBuff_t *fkb_p)
{
    return SKBMARK_GET_POLICER_ID(POLICER_ID_MARK_FIELD(fkb_p));
}

static inline void fkb_bcmmark_set_policer_id(FkBuff_t *fkb_p, __u32 policer_id)
{
    POLICER_ID_MARK_FIELD(fkb_p) = SKBMARK_SET_POLICER_ID(POLICER_ID_MARK_FIELD(fkb_p), policer_id);
}

static inline __u32 fkb_bcmmark_get_flow_id(FkBuff_t *fkb_p)
{
    return SKBMARK_GET_FLOW_ID(FLOW_ID_MARK_FIELD(fkb_p));
}

static inline void fkb_bcmmark_set_flow_id(FkBuff_t *fkb_p, __u32 flow)
{
    FLOW_ID_MARK_FIELD(fkb_p) = SKBMARK_SET_FLOW_ID(FLOW_ID_MARK_FIELD(fkb_p), flow);
}

static inline __u32 fkb_bcmmark_get_iqprio_mark(FkBuff_t *fkb_p)
{
    return SKBMARK_GET_IQPRIO_MARK(IQPRIO_MARK_FIELD(fkb_p));
}

static inline void fkb_bcmmark_set_iqprio_mark(FkBuff_t *fkb_p, __u32 iqprio_mark)
{
    IQPRIO_MARK_FIELD(fkb_p) = SKBMARK_SET_IQPRIO_MARK(IQPRIO_MARK_FIELD(fkb_p), iqprio_mark);
}

static inline __u32 fkb_bcmmark_get_port(FkBuff_t *fkb_p)
{
    return SKBMARK_GET_PORT(PORT_MARK_FIELD(fkb_p));
}

static inline void fkb_bcmmark_set_port(FkBuff_t *fkb_p, __u32 port)
{
    PORT_MARK_FIELD(fkb_p) = SKBMARK_SET_PORT(PORT_MARK_FIELD(fkb_p), port);
}

static inline __u32 fkb_bcmmark_get_iffwan_mark(FkBuff_t *fkb_p)
{
    return SKBMARK_GET_IFFWAN_MARK(IFFWAN_MARK_FIELD(fkb_p));
}

static inline void fkb_bcmmark_set_iffwan_mark(FkBuff_t *fkb_p, __u32 iffwan_mark)
{
    IFFWAN_MARK_FIELD(fkb_p) = SKBMARK_SET_IFFWAN_MARK(IFFWAN_MARK_FIELD(fkb_p), iffwan_mark);
}

static inline __u32 fkb_bcmmark_get_policy_rtng(FkBuff_t *fkb_p)
{
    return SKBMARK_GET_POLICY_RTNG(POLICY_RTNG_MARK_FIELD(fkb_p));
}

static inline void fkb_bcmmark_set_policy_rtng(FkBuff_t *fkb_p, __u32 policy)
{
    POLICY_RTNG_MARK_FIELD(fkb_p) = SKBMARK_SET_POLICY_RTNG(POLICY_RTNG_MARK_FIELD(fkb_p), policy);
}

static inline __u32 fkb_bcmmark_get_sq_id_mark(FkBuff_t *fkb_p)
{
    return SKBMARK_GET_SQ_ID_MARK(SQ_ID_MARK_FIELD(fkb_p));
}

static inline void fkb_bcmmark_set_sq_id_mark(FkBuff_t *fkb_p, __u32 sq_id_mark)
{
    SQ_ID_MARK_FIELD(fkb_p) = SKBMARK_SET_SQ_ID_MARK(SQ_ID_MARK_FIELD(fkb_p), sq_id_mark);
}

static inline __u32 fkb_bcmmark_get_q_prio(FkBuff_t *fkb_p)
{
    return SKBMARK_GET_Q_PRIO(Q_PRIO_MARK_FIELD(fkb_p));
}

static inline void fkb_bcmmark_set_q_prio(FkBuff_t *fkb_p, __u32 q)
{
    Q_PRIO_MARK_FIELD(fkb_p) = SKBMARK_SET_Q_PRIO(Q_PRIO_MARK_FIELD(fkb_p), q);
}

static inline void fkb_bcmmark_set_sq_en_mark(FkBuff_t *fkb_p, __u32 sq_en_mark)
{
    SQ_EN_MARK_FIELD(fkb_p) = SKBMARK_SET_SQ_EN_MARK(SQ_EN_MARK_FIELD(fkb_p), sq_en_mark);
}

static inline void fkb_bcmmark_clear_sq_en_mark(FkBuff_t *fkb_p)
{
    SQ_EN_MARK_FIELD(fkb_p) = SKBMARK_CLEAR_SQ_EN_MARK(SQ_EN_MARK_FIELD(fkb_p));
}

static inline __u32 fkb_bcmmark_get_sq_en_mark(FkBuff_t *fkb_p)
{
    return SKBMARK_GET_SQ_EN_MARK(SQ_EN_MARK_FIELD(fkb_p));
}

static inline __u8 fkb_bcmmark_get_drop_eligibility(FkBuff_t *fkb_p)
{
    return SKBMARK_GET_DROP_ELIGIBILITY(DROP_ELIGIBILITY_MARK_FIELD(fkb_p));
}

static inline void fkb_bcmmark_set_drop_eligibility(FkBuff_t *fkb_p, __u8 drop_eligible)
{
    DROP_ELIGIBILITY_MARK_FIELD(fkb_p) = SKBMARK_SET_DROP_ELIGIBILITY(DROP_ELIGIBILITY_MARK_FIELD(fkb_p), drop_eligible);
}

#if defined(CONFIG_BCM_SKB_BCMMARK_SUPPORT) || defined(SKB_BCMMARK_SUPPORT)
static inline __u8 fkb_bcmmark_get_loopback(FkBuff_t *fkb_p)
{
    return SKBMARK_GET_LOOPBACK(LOOPBACK_MARK_FIELD(fkb_p));
}

static inline void fkb_bcmmark_set_loopback(FkBuff_t *fkb_p, __u8 loopback)
{
    LOOPBACK_MARK_FIELD(fkb_p) = SKBMARK_SET_LOOPBACK(LOOPBACK_MARK_FIELD(fkb_p), loopback);
}
#endif /* CONFIG_BCM_SKB_BCMMARK_SUPPORT */

/* Encode fkb mark priority to wlan prioority */
static inline __u32 fkb_bcmmark_get_wlan_priority(FkBuff_t *fkb_p)
{
    __u32 wl_prio = 0;

    wl_prio = SET_WLAN_PRIORITY(wl_prio, fkb_bcmmark_get_q_prio(fkb_p));
    wl_prio = SET_WLAN_IQPRIO(wl_prio, fkb_bcmmark_get_iqprio_mark(fkb_p));

    return wl_prio;
}

/* Decode wlan prioority and set to fkb mark priority */
static inline void fkb_bcmmark_set_wlan_priority(FkBuff_t *fkb_p, __u32 wl_prio)
{
    fkb_bcmmark_set_q_prio(fkb_p, GET_WLAN_PRIORITY(wl_prio));
    fkb_bcmmark_set_iqprio_mark(fkb_p, GET_WLAN_IQPRIO(wl_prio));
}
#endif /* __KERNEL__ && CONFIG_BCM_KF_NBUFF && !RDP_ARCH_SIM */

/*
 *------------------------------------------------------------------------------
 * NBuff Accessor Functions (pNBuff_t - Generic wrapper for sk_buff/FkBuff_t)
 * Available in: Kernel context only (NOT in RDP_ARCH_SIM)
 *------------------------------------------------------------------------------
 */
#if defined(__KERNEL__) && defined(CONFIG_BCM_KF_NBUFF) && !defined(RDP_ARCH_SIM)
#include <linux/nbuff.h>

static inline __u32 nbuff_bcmmark_get_q(pNBuff_t pNBuff)
{
    if (IS_SKBUFF_PTR(pNBuff))
        return skb_bcmmark_get_q(PNBUFF_2_SKBUFF(pNBuff));
    else
        return fkb_bcmmark_get_q(PNBUFF_2_FKBUFF(pNBuff));
}

static inline void nbuff_bcmmark_set_q(pNBuff_t pNBuff, __u32 q)
{
    if (IS_SKBUFF_PTR(pNBuff))
        skb_bcmmark_set_q(PNBUFF_2_SKBUFF(pNBuff), q);
    else
        fkb_bcmmark_set_q(PNBUFF_2_FKBUFF(pNBuff), q);
}

static inline __u32 nbuff_bcmmark_get_policer_id(pNBuff_t pNBuff)
{
    if (IS_SKBUFF_PTR(pNBuff))
        return skb_bcmmark_get_policer_id(PNBUFF_2_SKBUFF(pNBuff));
    else
        return fkb_bcmmark_get_policer_id(PNBUFF_2_FKBUFF(pNBuff));
}

static inline void nbuff_bcmmark_set_policer_id(pNBuff_t pNBuff, __u32 policer_id)
{
    if (IS_SKBUFF_PTR(pNBuff))
        skb_bcmmark_set_policer_id(PNBUFF_2_SKBUFF(pNBuff), policer_id);
    else
        fkb_bcmmark_set_policer_id(PNBUFF_2_FKBUFF(pNBuff), policer_id);
}

static inline __u32 nbuff_bcmmark_get_flow_id(pNBuff_t pNBuff)
{
    if (IS_SKBUFF_PTR(pNBuff))
        return skb_bcmmark_get_flow_id(PNBUFF_2_SKBUFF(pNBuff));
    else
        return fkb_bcmmark_get_flow_id(PNBUFF_2_FKBUFF(pNBuff));
}

static inline void nbuff_bcmmark_set_flow_id(pNBuff_t pNBuff, __u32 flow)
{
    if (IS_SKBUFF_PTR(pNBuff))
        skb_bcmmark_set_flow_id(PNBUFF_2_SKBUFF(pNBuff), flow);
    else
        fkb_bcmmark_set_flow_id(PNBUFF_2_FKBUFF(pNBuff), flow);
}

static inline __u32 nbuff_bcmmark_get_iqprio_mark(pNBuff_t pNBuff)
{
    if (IS_SKBUFF_PTR(pNBuff))
        return skb_bcmmark_get_iqprio_mark(PNBUFF_2_SKBUFF(pNBuff));
    else
        return fkb_bcmmark_get_iqprio_mark(PNBUFF_2_FKBUFF(pNBuff));
}

static inline void nbuff_bcmmark_set_iqprio_mark(pNBuff_t pNBuff, __u32 iqprio_mark)
{
    if (IS_SKBUFF_PTR(pNBuff))
        skb_bcmmark_set_iqprio_mark(PNBUFF_2_SKBUFF(pNBuff), iqprio_mark);
    else
        fkb_bcmmark_set_iqprio_mark(PNBUFF_2_FKBUFF(pNBuff), iqprio_mark);
}

static inline __u32 nbuff_bcmmark_get_port(pNBuff_t pNBuff)
{
    if (IS_SKBUFF_PTR(pNBuff))
        return skb_bcmmark_get_port(PNBUFF_2_SKBUFF(pNBuff));
    else
        return fkb_bcmmark_get_port(PNBUFF_2_FKBUFF(pNBuff));
}

static inline void nbuff_bcmmark_set_port(pNBuff_t pNBuff, __u32 port)
{
    if (IS_SKBUFF_PTR(pNBuff))
        skb_bcmmark_set_port(PNBUFF_2_SKBUFF(pNBuff), port);
    else
        fkb_bcmmark_set_port(PNBUFF_2_FKBUFF(pNBuff), port);
}

static inline __u32 nbuff_bcmmark_get_iffwan_mark(pNBuff_t pNBuff)
{
    if (IS_SKBUFF_PTR(pNBuff))
        return skb_bcmmark_get_iffwan_mark(PNBUFF_2_SKBUFF(pNBuff));
    else
        return fkb_bcmmark_get_iffwan_mark(PNBUFF_2_FKBUFF(pNBuff));
}

static inline void nbuff_bcmmark_set_iffwan_mark(pNBuff_t pNBuff, __u32 iffwan_mark)
{
    if (IS_SKBUFF_PTR(pNBuff))
        skb_bcmmark_set_iffwan_mark(PNBUFF_2_SKBUFF(pNBuff), iffwan_mark);
    else
        fkb_bcmmark_set_iffwan_mark(PNBUFF_2_FKBUFF(pNBuff), iffwan_mark);
}

static inline __u32 nbuff_bcmmark_get_q_prio(pNBuff_t pNBuff)
{
    if (IS_SKBUFF_PTR(pNBuff))
        return skb_bcmmark_get_q_prio(PNBUFF_2_SKBUFF(pNBuff));
    else
        return fkb_bcmmark_get_q_prio(PNBUFF_2_FKBUFF(pNBuff));
}

static inline void nbuff_bcmmark_set_q_prio(pNBuff_t pNBuff, __u32 q)
{
    if (IS_SKBUFF_PTR(pNBuff))
        skb_bcmmark_set_q_prio(PNBUFF_2_SKBUFF(pNBuff), q);
    else
        fkb_bcmmark_set_q_prio(PNBUFF_2_FKBUFF(pNBuff), q);
}

static inline __u32 nbuff_bcmmark_get_policy_rtng(pNBuff_t pNBuff)
{
    if (IS_SKBUFF_PTR(pNBuff))
        return skb_bcmmark_get_policy_rtng(PNBUFF_2_SKBUFF(pNBuff));
    else
        return fkb_bcmmark_get_policy_rtng(PNBUFF_2_FKBUFF(pNBuff));
}

static inline void nbuff_bcmmark_set_policy_rtng(pNBuff_t pNBuff, __u32 policy)
{
    if (IS_SKBUFF_PTR(pNBuff))
        skb_bcmmark_set_policy_rtng(PNBUFF_2_SKBUFF(pNBuff), policy);
    else
        fkb_bcmmark_set_policy_rtng(PNBUFF_2_FKBUFF(pNBuff), policy);
}

static inline __u32 nbuff_bcmmark_get_sq_id_mark(pNBuff_t pNBuff)
{
    if (IS_SKBUFF_PTR(pNBuff))
        return skb_bcmmark_get_sq_id_mark(PNBUFF_2_SKBUFF(pNBuff));
    else
        return fkb_bcmmark_get_sq_id_mark(PNBUFF_2_FKBUFF(pNBuff));
}

static inline void nbuff_bcmmark_set_sq_id_mark(pNBuff_t pNBuff, __u32 sq_id_mark)
{
    if (IS_SKBUFF_PTR(pNBuff))
        skb_bcmmark_set_sq_id_mark(PNBUFF_2_SKBUFF(pNBuff), sq_id_mark);
    else
        fkb_bcmmark_set_sq_id_mark(PNBUFF_2_FKBUFF(pNBuff), sq_id_mark);
}

static inline void nbuff_bcmmark_set_sq_en_mark(pNBuff_t pNBuff, __u32 sq_en_mark)
{
    if (IS_SKBUFF_PTR(pNBuff))
        skb_bcmmark_set_sq_en_mark(PNBUFF_2_SKBUFF(pNBuff), sq_en_mark);
    else
        fkb_bcmmark_set_sq_en_mark(PNBUFF_2_FKBUFF(pNBuff), sq_en_mark);
}

static inline void nbuff_bcmmark_clear_sq_en_mark(pNBuff_t pNBuff)
{
    if (IS_SKBUFF_PTR(pNBuff))
        skb_bcmmark_set_sq_en_mark(PNBUFF_2_SKBUFF(pNBuff), 0);
    else
        fkb_bcmmark_clear_sq_en_mark(PNBUFF_2_FKBUFF(pNBuff));
}

static inline __u32 nbuff_bcmmark_get_sq_en_mark(pNBuff_t pNBuff)
{
    if (IS_SKBUFF_PTR(pNBuff))
        return skb_bcmmark_get_sq_en_mark(PNBUFF_2_SKBUFF(pNBuff));
    else
        return fkb_bcmmark_get_sq_en_mark(PNBUFF_2_FKBUFF(pNBuff));
}

static inline __u8 nbuff_bcmmark_get_drop_eligibility(pNBuff_t pNBuff)
{
    if (IS_SKBUFF_PTR(pNBuff))
        return skb_bcmmark_get_drop_eligibility(PNBUFF_2_SKBUFF(pNBuff));
    else
        return fkb_bcmmark_get_drop_eligibility(PNBUFF_2_FKBUFF(pNBuff));
}

static inline void nbuff_bcmmark_set_drop_eligibility(pNBuff_t pNBuff, __u8 drop_eligible)
{
    if (IS_SKBUFF_PTR(pNBuff))
        skb_bcmmark_set_drop_eligibility(PNBUFF_2_SKBUFF(pNBuff), drop_eligible);
    else
        fkb_bcmmark_set_drop_eligibility(PNBUFF_2_FKBUFF(pNBuff), drop_eligible);
}

#if defined(CONFIG_BCM_SKB_BCMMARK_SUPPORT) || defined(SKB_BCMMARK_SUPPORT)
static inline __u8 nbuff_bcmmark_get_loopback(pNBuff_t pNBuff)
{
    if (IS_SKBUFF_PTR(pNBuff))
        return skb_bcmmark_get_loopback(PNBUFF_2_SKBUFF(pNBuff));
    else
        return fkb_bcmmark_get_loopback(PNBUFF_2_FKBUFF(pNBuff));
}

static inline void nbuff_bcmmark_set_loopback(pNBuff_t pNBuff, __u8 loopback)
{
    if (IS_SKBUFF_PTR(pNBuff))
        skb_bcmmark_set_loopback(PNBUFF_2_SKBUFF(pNBuff), loopback);
    else
        fkb_bcmmark_set_loopback(PNBUFF_2_FKBUFF(pNBuff), loopback);
}
#endif /* CONFIG_BCM_SKB_BCMMARK_SUPPORT */

static inline __u32 nbuff_bcmmark_get_wlan_priority(pNBuff_t pNBuff)
{
    if (IS_SKBUFF_PTR(pNBuff))
        return skb_bcmmark_get_wlan_priority(PNBUFF_2_SKBUFF(pNBuff));
    else
        return fkb_bcmmark_get_wlan_priority(PNBUFF_2_FKBUFF(pNBuff));
}

static inline void nbuff_bcmmark_set_wlan_priority(pNBuff_t pNBuff, __u32 wl_prio)
{
    if (IS_SKBUFF_PTR(pNBuff))
        skb_bcmmark_set_wlan_priority(PNBUFF_2_SKBUFF(pNBuff), wl_prio);
    else
        fkb_bcmmark_set_wlan_priority(PNBUFF_2_FKBUFF(pNBuff), wl_prio);
}
#endif /* __KERNEL__ && CONFIG_BCM_KF_NBUFF && !RDP_ARCH_SIM */

/*
 *------------------------------------------------------------------------------
 * Blog Accessor Functions (Blog_t *)
 * Available in: 1) RDP firmware (RDP_ARCH_SIM), or
 *               2) Kernel drivers with Blog support (__KERNEL__ && CONFIG_BLOG)
 *------------------------------------------------------------------------------
 */
#if defined(RDP_ARCH_SIM) || (defined(__KERNEL__) && defined(CONFIG_BLOG))

static inline __u32 blog_bcmmark_get_q(Blog_t *blog_p)
{
    return SKBMARK_GET_Q(Q_MARK_FIELD(blog_p));
}

static inline void blog_bcmmark_set_q(Blog_t *blog_p, __u32 q)
{
    Q_MARK_FIELD(blog_p) = SKBMARK_SET_Q(Q_MARK_FIELD(blog_p), q);
}

static inline __u32 blog_bcmmark_get_policer_id(Blog_t *blog_p)
{
    return SKBMARK_GET_POLICER_ID(POLICER_ID_MARK_FIELD(blog_p));
}

static inline void blog_bcmmark_set_policer_id(Blog_t *blog_p, __u32 policer_id)
{
    POLICER_ID_MARK_FIELD(blog_p) = SKBMARK_SET_POLICER_ID(POLICER_ID_MARK_FIELD(blog_p), policer_id);
}

static inline __u32 blog_bcmmark_get_flow_id(Blog_t *blog_p)
{
    return SKBMARK_GET_FLOW_ID(FLOW_ID_MARK_FIELD(blog_p));
}

static inline void blog_bcmmark_set_flow_id(Blog_t *blog_p, __u32 flow)
{
    FLOW_ID_MARK_FIELD(blog_p) = SKBMARK_SET_FLOW_ID(FLOW_ID_MARK_FIELD(blog_p), flow);
}

static inline __u32 blog_bcmmark_get_iqprio_mark(Blog_t *blog_p)
{
    return SKBMARK_GET_IQPRIO_MARK(IQPRIO_MARK_FIELD(blog_p));
}

static inline void blog_bcmmark_set_iqprio_mark(Blog_t *blog_p, __u32 iqprio_mark)
{
    IQPRIO_MARK_FIELD(blog_p) = SKBMARK_SET_IQPRIO_MARK(IQPRIO_MARK_FIELD(blog_p), iqprio_mark);
}

static inline __u32 blog_bcmmark_get_port(Blog_t *blog_p)
{
    return SKBMARK_GET_PORT(PORT_MARK_FIELD(blog_p));
}

static inline void blog_bcmmark_set_port(Blog_t *blog_p, __u32 port)
{
    PORT_MARK_FIELD(blog_p) = SKBMARK_SET_PORT(PORT_MARK_FIELD(blog_p), port);
}

static inline __u32 blog_bcmmark_get_iffwan_mark(Blog_t *blog_p)
{
    return SKBMARK_GET_IFFWAN_MARK(IFFWAN_MARK_FIELD(blog_p));
}

static inline void blog_bcmmark_set_iffwan_mark(Blog_t *blog_p, __u32 iffwan_mark)
{
    IFFWAN_MARK_FIELD(blog_p) = SKBMARK_SET_IFFWAN_MARK(IFFWAN_MARK_FIELD(blog_p), iffwan_mark);
}

static inline __u32 blog_bcmmark_get_policy_rtng(Blog_t *blog_p)
{
    return SKBMARK_GET_POLICY_RTNG(POLICY_RTNG_MARK_FIELD(blog_p));
}

static inline void blog_bcmmark_set_policy_rtng(Blog_t *blog_p, __u32 policy)
{
    POLICY_RTNG_MARK_FIELD(blog_p) = SKBMARK_SET_POLICY_RTNG(POLICY_RTNG_MARK_FIELD(blog_p), policy);
}

static inline __u32 blog_bcmmark_get_sq_id_mark(Blog_t *blog_p)
{
    return SKBMARK_GET_SQ_ID_MARK(SQ_ID_MARK_FIELD(blog_p));
}

static inline void blog_bcmmark_set_sq_id_mark(Blog_t *blog_p, __u32 sq_id_mark)
{
    SQ_ID_MARK_FIELD(blog_p) = SKBMARK_SET_SQ_ID_MARK(SQ_ID_MARK_FIELD(blog_p), sq_id_mark);
}

static inline __u32 blog_bcmmark_get_q_prio(Blog_t *blog_p)
{
    return SKBMARK_GET_Q_PRIO(Q_PRIO_MARK_FIELD(blog_p));
}

static inline void blog_bcmmark_set_q_prio(Blog_t *blog_p, __u32 q)
{
    Q_PRIO_MARK_FIELD(blog_p) = SKBMARK_SET_Q_PRIO(Q_PRIO_MARK_FIELD(blog_p), q);
}

static inline __u32 blog_bcmmark_get_sq_en_mark(Blog_t *blog_p)
{
    return SKBMARK_GET_SQ_EN_MARK(SQ_EN_MARK_FIELD(blog_p));
}

static inline void blog_bcmmark_set_sq_en_mark(Blog_t *blog_p, __u32 sq_en_mark)
{
    SQ_EN_MARK_FIELD(blog_p) = SKBMARK_SET_SQ_EN_MARK(SQ_EN_MARK_FIELD(blog_p), sq_en_mark);
}

static inline void blog_bcmmark_clear_sq_en_mark(Blog_t *blog_p)
{
    SQ_EN_MARK_FIELD(blog_p) = SKBMARK_CLEAR_SQ_EN_MARK(SQ_EN_MARK_FIELD(blog_p));
}

static inline __u8 blog_bcmmark_get_drop_eligibility(Blog_t *blog_p)
{
    return SKBMARK_GET_DROP_ELIGIBILITY(DROP_ELIGIBILITY_MARK_FIELD(blog_p));
}

static inline void blog_bcmmark_set_drop_eligibility(Blog_t *blog_p, __u8 new_val)
{
    DROP_ELIGIBILITY_MARK_FIELD(blog_p) = SKBMARK_SET_DROP_ELIGIBILITY(DROP_ELIGIBILITY_MARK_FIELD(blog_p), new_val);
}

static inline __u64 blog_bcmmark_get_drop_monitor(Blog_t *blog_p)
{
    return SKBMARK_GET_DROP_MONITOR(DROP_MONITOR_MARK_FIELD(blog_p));
}

static inline void blog_bcmmark_set_drop_monitor(Blog_t *blog_p, __u64 new_val)
{
    DROP_MONITOR_MARK_FIELD(blog_p) = SKBMARK_SET_DROP_MONITOR(DROP_MONITOR_MARK_FIELD(blog_p), new_val);
}

#if defined(CONFIG_BCM_SKB_BCMMARK_SUPPORT) || defined(SKB_BCMMARK_SUPPORT)
static inline __u8 blog_bcmmark_get_loopback(Blog_t *blog_p)
{
    return SKBMARK_GET_LOOPBACK(LOOPBACK_MARK_FIELD(blog_p));
}

static inline void blog_bcmmark_set_loopback(Blog_t *blog_p, __u8 new_val)
{
    LOOPBACK_MARK_FIELD(blog_p) = SKBMARK_SET_LOOPBACK(LOOPBACK_MARK_FIELD(blog_p), new_val);
}
#endif /* CONFIG_BCM_SKB_BCMMARK_SUPPORT */

#endif /* RDP_ARCH_SIM || (__KERNEL__ && CONFIG_BLOG) */

#endif /* _BCM_SKB_DEFINES_ */
