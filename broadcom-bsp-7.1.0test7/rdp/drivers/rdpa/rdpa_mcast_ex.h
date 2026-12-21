/* 
* <:copyright-BRCM:2013-2015:proprietary:standard
* 
*    Copyright (c) 2013-2015 Broadcom 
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

#ifndef _RDPA_MCAST_EX_H_
#define _RDPA_MCAST_EX_H_

int rdpa_mcast_pre_init_ex(void);
int rdpa_mcast_post_init_ex(void);
void rdpa_mcast_destroy_ex(void);

typedef struct
{
    uint32_t mcast_exception_drop;
    uint32_t mcast_sbpm_nack_drop;
    uint32_t mcast_disp_nack_drop;
    uint32_t mcast_client_lkp_miss_drop;
    uint32_t mcast_master_zero_clients;
} mcast_dbg_stat_stuct_t;

#define MCAST_NATC_TBL_IDX  (NATC_TBL_IDX_MCAST)

int rdpa_mcast_rdd_flow_read_ex(bdmf_index bdmf_idx, rdpa_flow_idx_pool_t *flow_idx_pool_p, 
                                rdpa_mcast_flow_t *rdpa_mcast_flow_p);
int rdpa_mcast_rdd_flow_add_ex(bdmf_index *index, rdpa_mcast_flow_t *flow_idx_pool_p, 
                               rdpa_flow_idx_pool_t *pool);
int rdpa_mcast_rdd_flow_delete_ex(bdmf_index index, rdpa_flow_idx_pool_t *pool);
int rdpa_mcast_rdd_context_modify_ex(bdmf_index index, rdpa_mcast_flow_t *rdpa_mcast_flow_p, 
                                     rdpa_flow_idx_pool_t *flow_idx_pool_p);
int rdpa_mcast_rdd_flow_find_ex(bdmf_index *index, rdpa_mcast_flow_t *rdpa_mcast_flow_p, 
                                rdpa_flow_idx_pool_t *flow_idx_pool_p);
int rdpa_mcast_rdd_flow_stats_get_ex(bdmf_index index, rdpa_stat_t *stat, 
                                     rdpa_flow_idx_pool_t *flow_idx_pool_p);
/* "stat" attribute "read" callback */
int mcast_attr_dbg_stat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size);

/* "stat" attribute "write" callback */
int mcast_attr_dbg_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size);



#endif /* _RDPA_MCAST_EX_H_ */
