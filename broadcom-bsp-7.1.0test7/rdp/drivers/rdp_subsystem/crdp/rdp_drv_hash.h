/*
    <:copyright-BRCM:2015:DUAL/GPL:standard
    
       Copyright (c) 2015 Broadcom 
       All Rights Reserved
    
    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:
    
       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.
    
    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.
    
    :>
 */
#ifndef _RDP_DRV_HASH_H_
#define _RDP_DRV_HASH_H_

#include "hw_defs.h"
#include <rdp_drv_olt_cpe_compat.h>
#include "xrdp_drv_hash_ag.h"
#include <rdp_drv_hash_olt_cpe_compat.h>

/* HASH */
#define HASH_KEY_LEN             8
#define HASH_CONTEXT_LEN         6

#define HASH_NUM_OF_ENGINES      4
#define HASH_CAM_NUM_ENTRIES     128

#define HASH_INVALID_IDX         0xFFFFFFFF

#define HASH_LKP_MISS            0
#define HASH_LKP_MATCH_IN_TABLE  1
#define HASH_LKP_MATCH_IN_CAM    2

#define CAM_READ_CMD             0
#define CAM_WRITE_CMD            1
#define CAM_SEARCH_CMD           2
#define CAM_RESET_CMD            3

#define GET_ABS_HASH_INDEX(cam_idx)   (tbl_num_of_entries + cam_idx)
#define IS_INDEX_IN_CAM(idx)          (idx >= tbl_num_of_entries && idx < (tbl_num_of_entries + HASH_CAM_NUM_ENTRIES))
#define GET_CAM_INDEX(idx)            (idx - tbl_num_of_entries)

#define HASH_TABLES_NUM         1
#define HASH_TABLES_CFG_NUM     8
#define HASH_ENG_LINES          1024
#define HASH_TOTAL_LINES       (HASH_ENG_LINES * HASH_NUM_OF_ENGINES)
#define GET_SW_TABLE_ID(table_id) ((table_id) - 1)


typedef struct hash_result
{
    uint32_t  match;
    uint32_t  match_idx;
    uint32_t  first_free_idx;
    uint8_t   eng_idx;
} hash_result_t;

bcmos_errno drv_hash_init(hash_lkup_tbl_cfg_cntxt_cfg *lkup_tbl_cfg_cntxt_cfg, hash_mask *mask);

bcmos_errno drv_hash_rule_find(rdd_hash_table table_id, uint8_t *key_p, hash_result_t *hash_res);
bcmos_errno drv_hash_rule_add(rdd_hash_table table_id, uint8_t *key_p, uint8_t *ctx_p, uint8_t ctx_len, uint32_t *entry_index);
bcmos_errno drv_hash_rule_modify(rdd_hash_table table_id, uint8_t *key_p, uint8_t *ctx_p, uint8_t ctx_len);
bcmos_errno drv_hash_rule_delete(rdd_hash_table table_id, uint8_t *key_p);
bcmos_errno drv_hash_rule_read(rdd_hash_table table_id, uint8_t *key_p, uint8_t *ctx_p, uint8_t ctx_len);

bcmos_errno drv_hash_rule_direct_delete(rdd_hash_table table_id, uint32_t entry_index);
bcmos_errno drv_hash_rule_direct_key_read(rdd_hash_table table_id, uint32_t entry_idx, uint8_t *buf_p);
bcmos_errno drv_hash_rule_direct_key_write(rdd_hash_table table_id, uint32_t entry_idx, uint8_t *buf_p);

bcmos_errno drv_hash_rule_direct_context_read(rdd_hash_table table_id, uint32_t entry_idx, uint8_t *ctx, uint8_t ctx_len);
bcmos_errno drv_hash_rule_direct_context_write(rdd_hash_table table_id, uint32_t entry_idx, uint8_t *ctx, uint8_t ctx_len);

#ifdef USE_BDMF_SHELL
void drv_hash_cli_init(bdmfmon_handle_t driver_dir);
void drv_hash_cli_exit(bdmfmon_handle_t driver_dir);
#endif /* USE_BDMF_SHELL */

#endif /* _RDP_DRV_HASH_H_ */
