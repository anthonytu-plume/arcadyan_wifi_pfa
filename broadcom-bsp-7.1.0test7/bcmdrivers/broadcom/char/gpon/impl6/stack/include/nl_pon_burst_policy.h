/*
 * <:copyright-BRCM:2024:proprietary:gpon
 *
 *    Copyright (c) 2024 Broadcom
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
 */
/**
 * @file nl_pon_burst_policy.h
 * @brief Generic X/GPON Netlink Burst Interspace Type & Data Definitions
 * @date 2024-09-23
 */
#ifndef __NL_PON_BURST_POLICY_H__
#define __NL_PON_BURST_POLICY_H__

/*********** N E T L I N K  P A R A M E T E R S  ******************/
#define NETLINK_UNSUBSCRIBE_BURST_PID ((uint32_t)-1)
#define GENL_BURST_FAMILY_NAME "genl_burst_fam"
#define GENL_BURST_MCGRP0_NAME "genl_burst_grp0"
#define GENL_BURST_ATTR_MSG_MAX 256

/***************** T Y P E S  D E F I N I T I O N S ***************/
/**/
enum
{
  GENL_BURST_C_UNSPEC = 0,
  GENL_BURST_C_MSG,
  GENL_BURST_C_GPRM,
  GENL_BURST_C_PFS,
  GENL_BURST_C_STATS,
  GENL_BURST_C_SAMP,
};
/**/
enum genl_burst_test_attrs
{
  GENL_BURST_ATTR_UNSPEC = GENL_BURST_C_UNSPEC,
  GENL_BURST_ATTR_MSG = GENL_BURST_C_MSG,
  GENL_BURST_ATTR_GET_PRMS = GENL_BURST_C_GPRM,
  GENL_BURST_ATTR_PFS = GENL_BURST_C_PFS,
  GENL_BURST_ATTR_STATS = GENL_BURST_C_STATS,
  GENL_BURST_ATTR_SAMP = GENL_BURST_C_SAMP,
  GENL_BURST_ATTR_PAD,
  __GENL_BURST_ATTR__MAX,
};
/**/
#define GENL_BURST_ATTR_MAX (__GENL_BURST_ATTR__MAX - 1)
/**/
typedef enum
{
  _NRT_SUBSCRIBE = 0,
  _NRT_UNSUBSCRIBE,
  _NRT_GET_PARAMS
} nl_gburst_request_type_t;
/**/
static const struct nla_policy genl_burst_policy[GENL_BURST_ATTR_MAX + 1] = 
{
    [GENL_BURST_ATTR_MSG] = 
    {
        .type = NLA_STRING,
#ifdef __KERNEL__
        .len
#else
        .minlen
#endif /* __KERNEL__ */
        = GENL_BURST_ATTR_MSG_MAX,
    },
    [GENL_BURST_ATTR_GET_PRMS] = 
    {
        .type = NLA_U8,
#ifdef __KERNEL__
        .len
#else
        .minlen
#endif /* __KERNEL__ */
        = sizeof(uint8_t),
    },
    [GENL_BURST_ATTR_PFS] = 
    {
        .type = NLA_U64,
#ifdef __KERNEL__
        .len
#else
        .minlen
#endif /* __KERNEL__ */
        = sizeof(uint32_t),
    },
    [GENL_BURST_ATTR_STATS] = 
    {
        .type = NLA_U64,
#ifdef __KERNEL__
        .len
#else
        .minlen
#endif /* __KERNEL__ */
        = sizeof(uint64_t),
    },
    [GENL_BURST_ATTR_SAMP] = 
    {
        .type = NLA_U64,
#ifdef __KERNEL__
        .len
#else
        .minlen
#endif /* __KERNEL__ */
        = sizeof(uint64_t),
    },
};

#endif /* !__NL_PON_BURST_POLICY_H__ */
