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
 * Dynamic Code Loading (DCL)
 */
#include "rdp_drv_dcl_auto.h"
#include "rdp_platform.h" /* for tm_identifier_e*/

#ifndef _DCL_H_
#define _DCL_H_

#include "bdmf_data_types.h"

typedef struct {
    uint32_t **fw_dcl_binaries;              /* pointers to fw_dcl_XXX_binaries */
    uint32_t *fw_dcl_images_index;           /* pointers to fw_dcl_XXX_images_index */
    uint32_t num_of_images;                  /* sizeof(fw_dcl_XXX_images_index) */
    uint32_t task_wake_up_addr;              /* task wake up address*/
    tm_identifier_e tm_id;                   /* the related tm id for DCL image*/
    uint32_t num_of_tasks;                   /* number of task on this TM */
    uint32_t dcl_thread_number;              /* the tread number we use for DCL*/
    uint32_t dcl_thread_number_1;            /* the tread number we use for DCL*/
    uint32_t dcl_thread_number_2;            /* the tread number we use for DCL*/
    uint32_t stack_start_for_dcl;            /* should be the stack start address + stack size used in the DCL task*/
    uint32_t stack_start_for_dcl_1;          /* should be the stack start address + stack size used in the DCL task*/
    uint32_t stack_start_for_dcl_2;          /* should be the stack start address + stack size used in the DCL task*/
    uint32_t rnr_instruction_memory_addr;    /* the instruction memory start physical address */
    uint32_t task_image_size;                /* the size of task that will be used*/
    uint32_t *image_ddr_loc;                 /* logical address for image DDR (user need to allocate)*/
    uint32_t hi_ddr, lo_ddr;                 /* high and low physical ddr address*/
    char     name[64];                       /* user for debug - feature name*/
    uint32_t force_image;                    /* used to force specific image*/
} dcl_feature_cfg_t;

#define NUM_OF_DCL_PARAMS_IN_SHELL 9

/**
 * Init Dynamic Code Loading (DCL) 
 */
void dcl_init(void);

/**
 * update DCL defines
 */
void dcl_update(u_int32_t feature, u_int32_t define_index, bdmf_boolean enable);

/**
 * Dynamic Code Loading (DCL) shell command to get status
 */
void dcl_print_status(void);

/**
 * Dynamic Code Loading (DCL) shell command to force specific image
 */
void dcl_force_image(u_int32_t feature, u_int32_t image_id);

/**
 * Dynamic Code Loading (DCL) get defines for specific image
 */
#ifdef XEPON_SUPPORT
void dcl_get_active_data(DCL_PON_CONFIGURATION_U *active_data, DCL_FEATURES_E dcl_index);
#else
void dcl_get_active_data(DCL_ETH0_CONFIGURATION_U *active_data, DCL_FEATURES_E dcl_index);
#endif

int dcl_get_image_current_index(DCL_FEATURES_E feature);
void dcl_set_dcl_active(DCL_FEATURES_E feature, bdmf_boolean dcl_act);
int rdd_dcl_data_base_set_core(DCL_FEATURES_E feature, uint32_t rnr_address, uint16_t size, bdmf_boolean dcl_act, uint32_t ddr_addr_h, uint32_t ddr_addr_l, uint32_t stack_addr, uint32_t stack_addr_1, uint32_t stack_addr_2, uint32_t task_addr, int core_id);
void dcl_update_image(DCL_FEATURES_E feature);

#endif /* _DCL_H_ */
