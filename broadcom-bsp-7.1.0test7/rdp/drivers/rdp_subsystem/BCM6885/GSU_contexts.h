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

#ifndef __GSU_CONTEXTS_H
#define __GSU_CONTEXTS_H

/* data structures derived from HW definitions: 
   See details in:
   https://docs.google.com/spreadsheets/d/1LIx_O9qda5MLRPB_IzuO3W1DFz9IvdM8kENDfxGwY-Q/edit?gid=217874186#gid=217874186
*/

typedef struct 
{
    uint32_t  own_sch_info_addr : 14;
    uint32_t  rl_enable         : 1;
    uint32_t  pkt_shaping       : 1;
    uint32_t  rl_delta_inc      : 16;
    //
    uint32_t  max_rl_val        : 15;
    uint32_t  pkt_ovh_profile   : 1; /* OH profile A or B */
    uint32_t  next_input_id     : 10;
    uint32_t  dwrr0_offset      : 5;    
    uint32_t  dwrr0_enabled     : 1;    
    //
} cir_config_t;

typedef struct 
{
    uint32_t  own_sch_info_addr : 14;
    uint32_t  rl_enable         : 1;
    uint32_t  cir_eir_coupling  : 1;
    uint32_t  rl_delta_inc      : 16;
    //
    uint32_t  max_rl_val        : 15;
    uint32_t  reserved1         : 1;
    uint32_t  next_input_id     : 10;
    uint32_t  dwrr1_offset      : 5;    
    uint32_t  dwrr1_enabled     : 1;    
    //
} eir_config_t;


typedef struct
{
    uint32_t next_node_ptr       : 14;          
    uint32_t node_type           : 2;
    uint32_t q_info_base_addr    : 14;      
    uint32_t last_node           : 1;
    uint32_t sp1_enabled         : 1;
    //
    uint32_t cir_rl_exp          : 4;
    uint32_t eir_rl_exp          : 4;
    uint32_t sp1_offset          : 5;
    uint32_t hp_num              : 5;    
    uint32_t next_input_info_ptr  :14;

} gsu_common_node_cfg_regular_t;

typedef struct
{
    uint32_t next_node_ptr       : 14;          
    uint32_t node_type           : 2;
    uint32_t q_info_base_addr    : 14;      
    uint32_t last_node           : 1;
    uint32_t reserved1           : 1;
    //
    uint32_t cir_rl_exp          : 4;
    uint32_t eir_rl_exp          : 4;
    uint32_t reserved2           : 5;
    uint32_t hp_num              : 1;    
    uint32_t reserved3           : 18;
    //
} gsu_common_node_cfg_t;

typedef struct 
{
    uint32_t cir_rl_counter      : 16;         
    uint32_t eir_rl_counter      : 16;         
    //
    uint32_t cir_rl_status       : 1;
    uint32_t eir_rl_status       : 1;          
    uint32_t selected_output     : 1;        
    uint32_t reserved1           : 1;
    uint32_t current_input_sel    :10;
    uint32_t cir_neg_rl          : 1;
    uint32_t eir_neg_rl          : 1;
    uint32_t current_dwrr_0_sel   :8;
    uint32_t current_dwrr_1_sel   :8;  
    //
} gsu_common_node_status_t;
  
typedef struct 
{
    uint32_t cir_rl_counter      : 16;         
    uint32_t eir_rl_counter      : 16;         
    //
    uint32_t cir_rl_status       : 1;
    uint32_t eir_rl_status       : 1;          
    uint32_t selected_output     : 1;        
    uint32_t reserved1           : 1;
#define CURRENT_INPUT_SEL_DEFAULT (0x3FF)    
    uint32_t current_input_sel   : 10;
    uint32_t cir_neg_rl          : 1;
    uint32_t eir_neg_rl          : 1;
    uint32_t occupancy_vector    : 2;
    uint32_t reserved3           : 14;
} gsu_common_node_status_reduced_t;;


typedef struct
{
    union
    {
        struct
        {
            uint32_t config[6];
        } config;
        struct
        {
            gsu_common_node_cfg_t common_node_cfg;
            cir_config_t cir_cfg;
            eir_config_t eir_cfg;
        };
    };
    union
    {
        struct
        {
            uint32_t status[2];
        } status;
        gsu_common_node_status_reduced_t common_node_status;
    };
    //
    //
} gsu_context_reduced_t;


#define NR_INPUTS_ULTRA_WIDE (512+16)
#define NR_INPUTS_WIDE       (256+16)
#define NR_INPUTS_REGULAR    (32)

typedef struct
{
    union
    {
        struct
        {
            uint32_t config[8];
        } config;
        struct
        {
            gsu_common_node_cfg_regular_t common_node_cfg;
            cir_config_t cir_cfg;
            eir_config_t eir_cfg;
            uint8_t  input_is_node  [NR_INPUTS_REGULAR/8];    
            uint8_t  rl_input_enable [NR_INPUTS_REGULAR/8]; 
        };
    };
    union
    {
        struct
        {
            uint32_t status[4];
        } status;
        struct
        {
            gsu_common_node_status_t common_node_status;
            uint8_t  occupancy_vector[NR_INPUTS_REGULAR/8];      
            uint8_t  rl_status       [NR_INPUTS_REGULAR/8];       
        };
    };
} gsu_context_regular_t;


typedef struct
{
    union
    {
        struct
        {
            uint32_t config[17];
        } config;
        struct
        {
            gsu_common_node_cfg_t common_node_cfg;
            cir_config_t cir_cfg;
            eir_config_t eir_cfg;
            uint16_t unpacked_input_info_ptrs[16];
            uint8_t  input_is_node  [16/8];    
            uint8_t  rl_input_enable [16/8];
            uint32_t reserved[2];
        };
    };
    union
    {
        struct
        {
            uint32_t status[11];
        } status;
        struct
        {
            gsu_common_node_status_t common_node_status;
            uint8_t  occupancy_vector[NR_INPUTS_WIDE/8];      
            uint8_t  rl_status       [16/8]; // SP input only
        };
    };
} gsu_context_wide_t;

typedef struct
{
    union
    {
        struct
        {
            uint32_t config[(24+76)/4];
        } config;
        struct
        {
            gsu_common_node_cfg_t common_node_cfg;
            cir_config_t cir_cfg;
            eir_config_t eir_cfg;
            uint16_t unpacked_input_info_ptrs[32];
            uint8_t  input_is_node  [16/8];    
            uint8_t  rl_input_enable [16/8];
            uint32_t reserved[2];
        };
    };
    union
    {
        struct
        {
            uint32_t status[76/4];
        } status;
        struct
        {
            gsu_common_node_status_t common_node_status;
            uint8_t  occupancy_vector[NR_INPUTS_ULTRA_WIDE/8];      
            uint8_t  rl_status       [16/8]; // SP input only
        };
    };
} gsu_context_ultra_wide_t;


typedef struct
{
    union 
    {
        uint32_t status;
        struct 
        {
            uint32_t rl_counter:16;    
            uint32_t next_pd_to_transmit:6;
            uint32_t num_of_valid_pds:7;     
            uint32_t reserved1:3;
        };
    };
    union
    {
        struct
        {
            uint32_t config[3];
        } config;
        struct
        {
            uint32_t rl_delta_inc:16;
            uint32_t max_rl_val:15;
            uint32_t rl_enabled:1;
            
            uint32_t rl_counter_exp:4;
            uint32_t aqm_enable:1;
            uint32_t port_ix:5; 
            uint32_t node_id:14;
            uint32_t reserved2:8;

            uint32_t reserved3; // from ARM/switch_sim , structure looks like 128 bits
        };
    };
} gsu_queue_data_t;


#define INVALID_INPUT_ID ((1<<10)-1)
#define INVALID_SEL INVALID_INPUT_ID

typedef struct
{
    union 
    {
        uint32_t config;
        struct
        {
            uint16_t dwrr_counter     : 16;
            uint16_t dwrr_delta_inc   : 16;
        };
    };
    union
    {
        uint32_t status;
        struct
        {
            uint16_t queue_index      : 11;  
            uint16_t reserved         : 5;
            uint16_t reserved2; // from ARM/switch_sim , structure looks like 64 bits
        };
    };
} gsu_input_info_t;


#define GSU_SCHED_CONTEXT_UNIT_LOG2         (4)                                    /*  CntxUnit  [log2(bytes)] */
#define GSU_SCHED_CONTEXT_UNIT_SIZE         (1<<GSU_SCHED_CONTEXT_UNIT_LOG2)       /*  CntxUnit  [bytes]       */

#ifdef IS_OLT

/* HW provisions the GSU memories per GSU, even if presented on the interface as a contiguous block */
#define GSU_QUEUE_DATA_US_SIZE_PER_GSU  (2*1536/3*4) /* expand internal 2*1536 bytes with 12 bytes/queue data to 16 byte on interface */
#define GSU_QUEUE_DATA_US_SIZE (GSU_QUEUE_DATA_US_SIZE_PER_GSU*GSU_PER_EGRESS_PER_DIR)

#define GSU_INPUT_INFO_US_SIZE_PER_GSU  (1920/3*4) /* expand internal 1920 bytes with 6 bytes/input info to 8 byte on interface */
#define GSU_INPUT_INFO_US_SIZE (GSU_INPUT_INFO_US_SIZE_PER_GSU*GSU_PER_EGRESS_PER_DIR)

#define GSU_CONTEXT_US_SIZE_PER_GSU  (2560)
#define GSU_CONTEXT_US_SIZE    (GSU_CONTEXT_US_SIZE_PER_GSU*GSU_PER_EGRESS_PER_DIR)

#define GSU_QUEUE_DATA_DS_SIZE_PER_GSU  (12288/3*4) /* expand internal 12288 bytes with 12 bytes/queue data to 16 byte on interface */
#define GSU_QUEUE_DATA_DS_SIZE (GSU_QUEUE_DATA_DS_SIZE_PER_GSU*GSU_PER_EGRESS_PER_DIR)  /* 32768 32bits words */

#define GSU_INPUT_INFO_DS_SIZE_PER_GSU  (30720/3*4) /* expand internal 30720 bytes with 6 bytes/input info to 8 byte on interface */
#define GSU_INPUT_INFO_DS_SIZE (GSU_INPUT_INFO_DS_SIZE_PER_GSU*GSU_PER_EGRESS_PER_DIR)  /* 81920 32bits words */

#define GSU_CONTEXT_DS_SIZE_PER_GSU  (38912)
#define GSU_CONTEXT_DS_SIZE    (GSU_CONTEXT_DS_SIZE_PER_GSU*GSU_PER_EGRESS_PER_DIR)     /* 77824 32bits words */

/* same node mask memory size per GSU for US and DS */
#define GSU_NODE_MASK_DS_SIZE_PER_GSU (GSU_CONTEXT_DS_SIZE/GSU_PER_EGRESS_PER_DIR/GSU_SCHED_CONTEXT_UNIT_SIZE)
#define GSU_NODE_MASK_US_SIZE_PER_GSU GSU_NODE_MASK_DS_SIZE_PER_GSU
#define GSU_NODE_MASK_DS_SIZE  (GSU_NODE_MASK_DS_SIZE_PER_GSU*GSU_PER_EGRESS_PER_DIR)
#define GSU_NODE_MASK_US_SIZE  (GSU_NODE_MASK_US_SIZE_PER_GSU*GSU_PER_EGRESS_PER_DIR)

#else

#define NUM_QUEUES_PER_GSU 129
/* HW provisions the GSU memories per GSU, even if presented on the interface as a contiguous block */
#define GSU_QUEUE_DATA_US_SIZE_PER_GSU  (NUM_QUEUES_PER_GSU*16)                             /* expand internal 2*1536 bytes with 12 bytes/queue data to 16 byte on interface */
#define GSU_QUEUE_DATA_US_SIZE          (GSU_QUEUE_DATA_US_SIZE_PER_GSU*ONU_NUM_GSU/2)

#define GSU_INPUT_INFO_US_SIZE_PER_GSU  (483*8)                                             /* expand internal 1920 bytes with 6 bytes/input info to 8 byte on interface */
#define GSU_INPUT_INFO_US_SIZE          (GSU_INPUT_INFO_US_SIZE_PER_GSU*ONU_NUM_GSU/2)

#define GSU_CONTEXT_US_SIZE_PER_GSU     (414*16)
#define GSU_CONTEXT_US_SIZE             (GSU_CONTEXT_US_SIZE_PER_GSU*ONU_NUM_GSU/2)

#define GSU_QUEUE_DATA_DS_SIZE_PER_GSU  GSU_QUEUE_DATA_US_SIZE_PER_GSU                      /* expand internal 12288 bytes with 12 bytes/queue data to 16 byte on interface */
#define GSU_QUEUE_DATA_DS_SIZE          (GSU_QUEUE_DATA_DS_SIZE_PER_GSU*ONU_NUM_GSU/2)      /* 2064 32bits words */

#define GSU_INPUT_INFO_DS_SIZE_PER_GSU  GSU_INPUT_INFO_US_SIZE_PER_GSU                      /* expand internal 30720 bytes with 6 bytes/input info to 8 byte on interface */
#define GSU_INPUT_INFO_DS_SIZE          (GSU_INPUT_INFO_DS_SIZE_PER_GSU*ONU_NUM_GSU/2)      /* 3864 32bits words */

#define GSU_CONTEXT_DS_SIZE_PER_GSU     GSU_CONTEXT_US_SIZE_PER_GSU
#define GSU_CONTEXT_DS_SIZE             (GSU_CONTEXT_DS_SIZE_PER_GSU*ONU_NUM_GSU/2)         /* 6624 32bits words */

/* same node mask memory size per GSU for US and DS */
#define GSU_NODE_MASK_DS_SIZE_PER_GSU (GSU_CONTEXT_DS_SIZE/(ONU_NUM_GSU/2)/GSU_SCHED_CONTEXT_UNIT_SIZE)
#define GSU_NODE_MASK_US_SIZE_PER_GSU GSU_NODE_MASK_DS_SIZE_PER_GSU
#define GSU_NODE_MASK_DS_SIZE  (GSU_NODE_MASK_DS_SIZE_PER_GSU*ONU_NUM_GSU/2)
#define GSU_NODE_MASK_US_SIZE  (GSU_NODE_MASK_US_SIZE_PER_GSU*ONU_NUM_GSU/2)

#endif




typedef struct
{
    uint32_t mem[GSU_QUEUE_DATA_US_SIZE/4];
}  gsu_us_queue_data_mem_t;
typedef struct
{
    uint32_t mem[GSU_INPUT_INFO_US_SIZE/4];
}  gsu_us_input_info_mem_t;
typedef struct
{
    uint32_t mem[GSU_CONTEXT_US_SIZE/4];
}  gsu_us_context_mem_t;
typedef struct
{
    uint8_t mem[GSU_NODE_MASK_US_SIZE];
}  gsu_us_node_mask_mem_t;

typedef struct
{
    uint32_t mem[GSU_QUEUE_DATA_DS_SIZE/4];
}  gsu_ds_queue_data_mem_t;
typedef struct
{
    uint32_t mem[GSU_INPUT_INFO_DS_SIZE/4];
}  gsu_ds_input_info_mem_t;
typedef struct
{
    uint32_t mem[GSU_CONTEXT_DS_SIZE/4];
}  gsu_ds_context_mem_t;
typedef struct
{
    uint8_t mem[GSU_NODE_MASK_DS_SIZE];
}  gsu_ds_node_mask_mem_t;



#endif
