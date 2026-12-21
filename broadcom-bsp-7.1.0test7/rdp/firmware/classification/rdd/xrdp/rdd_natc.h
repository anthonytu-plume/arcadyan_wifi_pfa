/*
* <:copyright-BRCM:2014:proprietary:standard
* 
*    Copyright (c) 2014 Broadcom 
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

#ifndef _RDD_NATC_H
#define _RDD_NATC_H

#include "rdd.h"

#if defined(RDP_UFC)
#define RDD_NATC_NUM_TABLES 4
#else
#define RDD_NATC_NUM_TABLES  RDD_NATC_TBL_CFG_SIZE
#endif
void rdd_natc_tbl_cfg(uint8_t tbl_idx, uint32_t key_addr_hi, uint32_t key_addr_lo, uint32_t res_addr_hi, uint32_t res_addr_lo);

void rdd_natc_l2_fc_enable(int enable);
int rdd_natc_l2_fc_get(void);
void rdd_natc_pbit_key_mode_set(int enable);
uint8_t rdd_natc_pbit_key_mode_get(void);

typedef union {
    struct {
#if defined(_BYTE_ORDER_LITTLE_ENDIAN_)
        uint32_t natc_flow_idx:20;
        uint32_t tbl_idx:4;
        uint32_t natc_id:1; /* used in gen > 100, currently only 1 bit required to choose natc0 or 1*/
        uint32_t rdpa_use_only:7;

#else
        uint32_t rdpa_use_only:7;
        uint32_t natc_id:1;
        uint32_t tbl_idx:4;
        uint32_t natc_flow_idx:20;
#endif
    };
    uint32_t word;
} natc_flow_id_t;

static inline void natc_flow_id_reset(natc_flow_id_t *ctx)
{
    ctx->rdpa_use_only = 0;
    ctx->tbl_idx = 0xF;
    ctx->natc_flow_idx = 0xFFFFF;
    ctx->natc_id = 0;
}

static inline int natc_flow_id_initialized(natc_flow_id_t *ctx)
{
    return !(ctx->natc_flow_idx == 0xFFFFF && ctx->tbl_idx == 0xF);
}

/* the context in DDR is 4 bytes (natc_control) more than what Runner/FW sees .*/
#define RDD_DDR_CONTEXT_SIZE_ADJUST(_size)  ((_size) + 4)

#define natc_tbls_num  (NATC_TBL_IDX_LAST+1)
#ifdef CONFIG_RUNNER_FPI
#define FPI_NATC_TBL_NUM  (FPI_NATC_TBL_IDX_LAST + 1)
#endif
#if CHIP_VER < RDP_GEN_60
#if defined(BCM63158)
#define NATC_16BYTE_KEY_MASK_FOR_MCAST 0x0 /* Include TOS from lookup key */
#else
#define NATC_16BYTE_KEY_MASK_FOR_MCAST 0x8 /* Exclude TOS from lookup key */
#endif
#endif

#if CHIP_VER >= RDP_GEN_60
#define NAT_CACHE_L3_LKP_ENTRY_STRUCT PARSER_L3_LKP_ENTRY_STRUCT
#define NAT_CACHE_L2_LKP_ENTRY_STRUCT PARSER_L2_LKP_ENTRY_STRUCT
#endif

#if !defined(CONFIG_PER_PORT_NATC_TBL)
/* Platforms with flexible NATC table binding don't need to map NATC to dir and vice versa*/
static inline rdpa_traffic_dir rdd_natc_tbl_idx_to_dir(rdd_natc_tbl_idx tbl_idx)
{
    return (tbl_idx == NATC_TBL_IDX_DS ? rdpa_dir_ds : rdpa_dir_us);
}

static inline rdd_natc_tbl_idx rdd_natc_l2l3_ucast_dir_to_tbl_idx(rdpa_traffic_dir dir)
{
    return (dir == rdpa_dir_ds ? NATC_TBL_IDX_DS : NATC_TBL_IDX_US);
}
#endif

static inline int rdd_natc_get_natc_id(uint32_t	lookup_port)
{
#if (NUM_OF_NATC_ENGINES == 1) /* 6885 has 2 natc engines */
    return 0;
#else
    return (lookup_port == RDD_PON_WAN_VPORT ? NATC_IDX_DS : NATC_IDX_US);
#endif
}

static inline uint32_t build_rdd_flow_id_for_natc(uint32_t natc_flow_idx, rdd_natc_tbl_idx tbl_idx, uint32_t natc_id)
{
    natc_flow_id_t flow_id = {.word = 0};
    flow_id.tbl_idx = tbl_idx;
    flow_id.natc_flow_idx = natc_flow_idx;
    flow_id.natc_id = natc_id;
    return flow_id.word;
}

#endif /* _RDD_NATC_H */
