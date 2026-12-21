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


#ifndef TM_UTIL_H
#define TM_UTIL_H

#include "drv_tm_type_mapping.h"
#include "data_path_init.h"

#ifdef BCM_OLT_DEVICE
/* #define DBG_PRINT_REAL_TIME */

#define BCM_LOG_TM(level, id, ...)              bcm_dev_log_log(id, level, 0, __VA_ARGS__)
#define BCM_LOG_TM_NO_HEADER(level, id, ...)    bcm_dev_log_log(id, level, BCM_LOG_FLAG_NO_HEADER, __VA_ARGS__)
#ifdef DBG_PRINT_REAL_TIME
#define BCM_LOG_TM_DBG(level, id, ...)          bcmcli_print(NULL, __VA_ARGS__)
#else
#define BCM_LOG_TM_DBG(level, id, ...)          bcm_dev_log_log(id, level, BCM_LOG_FLAG_NO_HEADER, __VA_ARGS__)
#endif
#endif

int             tm_find_first_bit(uint32_t *occupancy, int start_idx, int end_idx, int bit_val, int inc);
int             tm_find_first_segment(uint32_t *occupancy, int *start_idx, int end_idx, int val);
void            update_occupancy(tm_occupancy_state *occupancy_state, int start_idx, int length, int mark, tm_object_list *object_list, int type);
void            update_free_segment_pointers(tm_occupancy_state *occupancy_state, uint16_t *segment_ptr, uint16_t *segment_length, uint8_t *segment_min_size, int nb_segment, uint16_t *largest_segment_length);
uint8_t         tm_util_dec_to_log2(uint32_t x);
bcmos_errno     tm_util_trigger_gsu_freeze  (uint16_t gsu_idx, bcmolt_vport_id_e vport_id, uint16_t node_id);
bcmos_errno     tm_util_trigger_gsu_unfreeze(uint16_t gsu_idx, bcmolt_vport_id_e vport_id, uint16_t node_id);

bcmos_errno     tm_util_object_list_assign         (tm_tree *tree);
bcmos_errno     tm_util_object_list_release        (tm_tree *tree);
tm_object_list *tm_util_object_list_get            (tm_tree *tree, int index);
void            tm_util_object_list_reset          (tm_tree *tree, uint32_t hw_apply_order);
bcmos_errno     tm_util_object_list_add_entry      (tm_object_list *object_list, int type, int action, int idx, void *object_info);
bcmos_errno     tm_util_sched_update_input_bitmap_to_hw(tm_tree *tree, uint16_t node_idx, int action, uint32_t source_object, uint32_t connection_bitmap);
bcmos_errno     tm_util_object_list_apply_or_revert    (tm_tree *tree, int error_code);
int             tm_util_get_hw_action(uint8_t state, int action);

void            tm_util_bitmap_init       (uint8_t *bitmap, int size, uint8_t val);
bcmos_bool      tm_util_bitmap_is_bit_set (uint8_t *bitmap, int size, int start, int stop);
void            tm_util_bitmap_set_bit    (uint8_t *bitmap, int size, int start, int stop);
void            tm_util_bitmap_unset_bit  (uint8_t *bitmap, int size, int start, int stop);
void            tm_util_bitmap_copy       (uint8_t *dst_bitmap, uint8_t *src_bitmap, int dst_size, int src_size, int start, int stop);
void            tm_util_bitmap_right_shift(uint8_t *bitmap, int size, int shift);
#endif
