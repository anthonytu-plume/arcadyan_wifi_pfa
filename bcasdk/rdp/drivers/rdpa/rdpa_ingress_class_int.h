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


/*
 * rdpa_ingress_class_int.h
 */

#ifndef RDPA_INGRESS_CLASS_INT_H_
#define RDPA_INGRESS_CLASS_INT_H_

/* RDPA ingress classifier - internal interface */

/* rule entry.
 * This structure is allocated per configured rule, holds the rule entry index
 */
struct ingress_classifier
{
    DLIST_ENTRY(ingress_classifier) list;
    rdpa_ic_key_t  entry_key;
    bdmf_index index;
};

/* rule list */
DLIST_HEAD(ic_key_list, ingress_classifier);

/* ingress_classification object private data. Exposed in this file because
 * it is referenced by platform interface */
typedef struct
{
    bdmf_index index;           /* class index */
    rdpa_ic_cfg_t  cfg;         /* classification configuration */
    uint32_t num_flows;         /* Number of configured rules */
    struct ic_key_list rules;   /* Holds list of rules entry indexes */
    int gen_rule_idx1;          /* generic rule #1 configuration index */
    int gen_rule_idx2;          /* generic rule #2 configuration index */
    int gen_rule_idx3;          /* generic rule #3 configuration index */
    int gen_rule_idx4;          /* generic rule #4 configuration index */
    rdpa_forward_action hit_action;     /* Hit action */
    rdpa_forward_action miss_action;    /* Miss action */
} ic_drv_priv_t;

extern const bdmf_attr_enum_table_t rdpa_ic_type_enum_table;


extern bdmf_error_t rdpa_ic_rdd_rule_cfg_delete(const ic_drv_priv_t *priv);

extern bdmf_error_t rdpa_ic_rdd_rule_cfg_modify(const ic_drv_priv_t *priv, uint32_t smallest_prty,
    rdpa_forward_action hit_action, rdpa_forward_action miss_action);


extern bdmf_error_t rdpa_ic_rdd_rule_add(const ic_drv_priv_t *priv, bdmf_index index, rdpa_ic_key_t *key,
    rdd_ic_context_t *context);

extern bdmf_error_t rdpa_ic_rdd_rule_get(const ic_drv_priv_t *priv, bdmf_index index, rdd_ic_context_t *context);

extern int rdpa_ic_result_add(uint32_t context_id, rdpa_ic_result_t *result,
    bdmf_boolean iptv, rdpa_ic_type ic_type);

extern void rdpa_ic_result_delete(uint32_t context_id);

extern bdmf_error_t rdpa_ic_rdd_rule_delete(const ic_drv_priv_t *priv, const rdpa_ic_key_t *key, bdmf_index index);

extern bdmf_error_t rdpa_ic_rdd_rule_modify(const ic_drv_priv_t *priv, bdmf_index index, const rdpa_ic_key_t *key,
    rdd_ic_context_t *context);

extern bdmf_error_t rdpa_ic_rdd_generic_rule_cfg(const ic_drv_priv_t *priv, bdmf_index index_in_table, rdpa_ic_gen_rule_cfg_t *cfg);

/* Check if context is allocated */
extern bdmf_boolean rdpa_ic_rdd_context_index_is_busy(uint32_t ctx_idx);

/* Get context */
extern bdmf_error_t rdpa_ic_rdd_context_get(uint32_t ctx_id, rdd_ic_context_t  *ctx);

/* context cfg */
extern bdmf_error_t rdpa_ic_rdd_context_cfg(uint32_t ctx_idx, rdd_ic_context_t *ctx);
extern bdmf_error_t rdpa_ic_rdd_context_delete(uint32_t ctx_idx, rdd_ic_context_t *ctx);


/* configure MAC in RDD level*/
int configure_rdd_mac(bdmf_mac_t *mac, int is_add);

void rdpa_ic_result_delete(uint32_t context_id);

bdmf_error_t ingress_class_attr_flow_stat_read_ex(uint16_t context_id, rdpa_stat_t *stat);

int ingress_class_post_init_ex(struct bdmf_object *mo);

int ingress_class_drv_init_ex(struct bdmf_type *drv);

int rdpa_ic_get_prty(const ic_drv_priv_t *priv);

int32_t rdpa_ic_gen_location_to_ic_table(int32_t location);

struct ingress_classifier *__ic_flow_find_by_index(struct bdmf_object *mo, bdmf_index index);

void rdpa_ic_cntr_alloc(uint32_t *cntr_id, uint32_t *cntr_disable);

#endif /* RDPA_INGRESS_CLASS_INT_H_ */

