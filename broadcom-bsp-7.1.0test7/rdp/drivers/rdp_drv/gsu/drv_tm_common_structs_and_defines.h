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

#ifndef TM_COMMON_STRUCTS_AND_DEFINES_H
#define TM_COMMON_STRUCTS_AND_DEFINES_H

#include "rdd_fw_defs.h"

#ifdef CHIP_VER
#if (CHIP_VER >= RDP_GEN_100)
#define ONU
#endif
#endif

#ifdef ONU
#include "bdmf_dev.h"
#else
#include "bcmos_system.h"
#endif
#include "drv_tm_type_mapping.h"

#ifndef MAX_INT32
#define MAX_INT32                       (0x7FFFFFFF)
#endif

#ifndef MAX_UINT32
#define MAX_UINT32                      (0xFFFFFFFF)
#endif

#ifndef MAX_INT16
#define MAX_INT16                       (32767)
#endif

#ifndef MAX_UINT16
#define MAX_UINT16                      (0xFFFFU)
#endif

#ifndef MAX_UINT8 
#define MAX_UINT8                       (0xFF)
#endif

#define NO_DATA                         MAX_UINT16
#define NO_DATA_1B                      MAX_UINT8

/****************************************/
/* Rate Limiter configuration structure */
/****************************************/
typedef struct tm_rate_limit_cfg
{
    uint8_t               enable_exp;             /* b[7]  : RL enable - static bit indicating whether rate limiting is enabled (1) or disabled (0) on output                       */
                                                  /* b[6:4]: Unused                                                                                                                 */
                                                  /* b[3:0]: RL counter exponent in [0:11] range (right shift on bit data), with 15 used as special value to disable RL             */
                                                  /*         on that output (RL counter is not decremented upon packet transmission)                                                */
    uint16_t              max;                    /* Maximum RL value                                                                                     - [bits]                  */
    uint16_t              delta_inc;              /* Quantum for incrementing output RL counter - if 0, RL counter unchanged during the RL update process - [bits]                  */
} tm_rate_limit_cfg;

/***************************************************************/
/* Queue/Scheduler node CIR/EIR output configuration structure */
/***************************************************************/
typedef struct tm_output_cfg
{
    uint16_t              inp_info_ptr;           /* Pointers (inpInfoPtr) to InputInfo entry in HW INPUT_INFO_MEMORY                - 0xFFFF (NO_DATA) if unconnected              */
                                                  /* inpInfoPtr = <inputInfoMem_base_addr> + <inp_info_ptr> * InputInfoSize                                                         */
    uint16_t              next_inp_idx;           /* Next scheduler node Input Index                                                 - 0xFFFF (NO_DATA) if unconnected              */
    tm_rate_limit_cfg     rl_cfg;                 /* RL configuration                                                                                                               */
} tm_output_cfg;

/****************************/
/* Scheduler node structure */
/****************************/

typedef struct tm_sched
{
    uint8_t               state;                  /* Object state bitmap: b[7:6] Scheduler level (unknown/user/aggregate)                                                           */
                                                  /*                      b[5]   Generic type                                                                                       */
                                                  /*                      b[4]   Written to HW                                                                                      */
                                                  /*                      b[3]   Implicit creation                                                                                  */
                                                  /*                      b[2]   Explicit creation                                                                                  */
                                                  /*                      b[1]   Active                                                                                             */
                                                  /*                      b[0]   Configured                                                                                         */
    uint8_t               type;                   /* b[1:0] : Node type (0:Reduced; 1:Regular; 2:Wide; 3: Ultra-Wide)                                                               */
                                                  /* b[5:4] : Only meaningful for Reduced and Regular nodes                                                                         */
                                                  /*          Reduced: Nb of assigned/reserved InputInfo locations in HW INPUT_INFO_MEMORY - range = [0:2]                          */
                                                  /*          Regular: Info about the number of assigned/reserved InputInfo locations                                               */
                                                  /*                   in HW INPUT_INFO_MEMORY pointed by the scheduler 28-input pointer (inp_info_ptr[1])                          */
                                                  /*                   0 : No InputInfo location  reserved (yet) - Max Sched #Inputs =  4                                           */
                                                  /*                   1 :  4 InputInfo locations reserved       - Max Sched #Inputs =  8                                           */
                                                  /*                   2 : 12 InputInfo locations reserved       - Max Sched #Inputs = 16                                           */
                                                  /*                   3 : 28 InputInfo locations reserved       - Max Sched #Inputs = 32                                           */
                                                  /*          Once an assignment has been done (b[5:4]!=0), it can not be modified except complete de-assignment first (b[5:4]==0). */
    uint16_t              nodeId;                 /* Node ID: Pointer (schedPtr) of the scheduler context in the HW SCHEDULER_CONTEXT_MEMORY                                        */
                                                  /* schedPtr = <schedMem_base_addr> + <nodeId> * 16 ; <schedMem_base_addr> is a configuration per GSU tree                         */
    uint32_t              db_nodeId;              /* Internal specific structure scheduler node_id: Built in the following way                                                      */
                                                  /*     db_nodeId = ((<node_id_ext> & 0xFF) << 16) | ((<node_id> & 0xFFF) << 4) | (<subnode_id> & 0xF);                            */
                                                  /*     <node_id> and <subnode_id> are database node and subnode id's.                                                             */
                                                  /*     <node_id_ext> is driver specific node id extension (nodes with <node_id_ext>!=0 are hidden scheduler (not present in DB))  */
    uint16_t              next_nodeIdx;           /* Next scheduler Node Index: Index of the parent scheduler in the driver internal SchedulerNode table                            */
                                                  /* Next/parent scheduler   : SchedulerNode[scheduler->next_nodeIdx]                                                               */
    uint16_t              next_nodeId;            /* Next/parent scheduler Id: SchedulerNode[scheduler->next_nodeIdx].nodeId                                                        */
    uint16_t              inp_info_ptr[2];        /* Pointers (inpInfoPtr) to InputInfo entries in HW INPUT_INFO_MEMORY                                                             */
                                                  /* inpInfoPtr = <inputInfoMem_base_addr> + <inp_info_ptr[x]> * InputInfoSize                                                      */
                                                  /*              <inputInfoMem_base_addr> is a configuration per GSU tree                                                          */
                                                  /* Reduced Node: inp_info_ptr[0]: Pointer to maximum 2 consecutive InputInfo entries                                              */
                                                  /*                                It corresponds to GSU spec <input_info_base_addr_1> scheduler context field                     */
                                                  /*               inp_info_ptr[1]: Not applicable - All inputs (2) are totally addressed throught inp_info_ptr[0]                  */
                                                  /* Regular Node: inp_info_ptr[0]: Pointer to 4 consecutive InputInfo entries                                                      */
                                                  /*                                It corresponds to GSU spec <input_info_base_addr_1> scheduler context field                     */
                                                  /*               inp_info_ptr[1]: Pointer to 4, 12 or 28 consecutive InputInfo entries                                            */
                                                  /*                                It corresponds to GSU spec <next_input_info_base_addr> scheduler context field                  */
                                                  /* Wide and Ultra-Wide nodes:                                                                                                     */
                                                  /*               inp_info_ptr[0]: Pointer to 16 consecutive InputInfo entries corresponding to the 16 (8+8) SP inputs             */
                                                  /*                                It corresponds to GSU spec <input_info_base_addr_1> scheduler context field                     */
                                                  /*               inp_info_ptr[1]: Pointer to a 32-pointer segment in <inp_info_ptr> of <tm_tree_inp_info_ptr_tlb>                 */
                                                  /*                                structure                                                                                       */
                                                  /*                                Each <tm_tree_inp_info_ptr_tlb>.<inp_info_ptr>[x] entry points to 16 consecutive                */
                                                  /*                                InputInfo entries. Those entries correspond to GSU spec <next_input_info_base_addr> fields      */
                                                  /*                                inpInfoPtr = <inputInfoMem_base_addr> +                                                         */
                                                  /*                                             <tm_tree_inp_info_ptr_tlb>.<inp_info_ptr>[(inp_info_ptr[1]<<5)+x] * InputInfoSize  */
                                                  /*                                First 16 entries used for Wide       node (0<=x<16)                                             */
                                                  /*                                All   32 entries used for Ultra-Wide node (0<=x<32)                                             */
    
    uint8_t               config;                 /* Scheduler config bitmap - Bits definition provided by TM_SCHED_CONFIG_<XXX>_BIT macro's                                        */
                                                  /* Bit set to 1 means feature/config active                                                                                       */
                                                  /* Bit mapping:   - b[0]: last_node                                                                                               */
                                                  /*                - b[1]: pfc_enable                                                                                              */
                                                  /*                - b[2]: cir_eir_coupling                                                                                        */
                                                  /*                - b[3]: shift priority bit                                                                                      */
                                                  /*                - b[4]: CIR_EIR keep priority bit                                                                               */
                                                  /*                - b[5]: unused                                                                                                  */
                                                  /*                - b[6]: group static                                                                                            */
                                                  /*                - b[7]: group compact                                                                                           */
    uint8_t               pofc_bitmap;            /* If POFC (Priority Output Flow Control) enabled in rdp_port.rx_fc_mode, this bitmap identifies which PFC bits in the PFC frame  */
                                                  /* disables this node’s output.                                                                                                   */

    uint16_t              hp_num;                 /* Input index <= <hp_num> : high priority inputs ; Input index > hp_num : low priority inputs                                    */
                                                  /* ==> Input index 0 is thus ALWAYS high priority                                                                                 */
                                                  /* Reduced node: NA - All inputs are considered high priority (hp_num = 1)                                                        */
                                                  /* Wide/Ultrawide node: 0 = all outputs to CIR, 1 = CIR-EIR split according to SP0/DWRR0 vs SP1/DWRR1                             */
                                                  /* Field could be removed as totally defined by scheduler type, cir_cfg & eir_cfg field values                                    */

    uint32_t              input_type;             /* Bitmap flagging status of the scheduler inputs: scheduler output (1) or queue (0)                                              */ 
                                                  /* Reduced: NA - Regular: 32 inputs - Wide & Ultra-Wide: Only the 16 SP inputs                                                    */
    uint32_t              input_rl_enable;        /* Bitmap flagging RL status of the scheduler inputs: disable (0) / enable (1) - Only supported for queue inputs                  */
                                                  /* Identical mapping than for <input_type>                                                                                        */
    uint8_t               pck_mode_ovh;           /* b[5:0]: Packet overhead size (S6:[-32:31]) for packet size based RL                                                            */
                                                  /* b[6]  : Index of the selected packet size overhead in the 2-element tm_tree packet_overhead vector (mapped onto GSU registers) */
                                                  /* b[7]  : Shaping mode selection; (0) Rate shaping - (1) Packet shaping                                                          */

    tm_output_cfg         cir_cfg;                /* CIR configuration                                                                                                              */
    tm_output_cfg         eir_cfg;                /* EIR configuration                                                                                                              */

    int16_t               connected_count;        /* Counts the number of active (flow attached) input connections of the scheduler - an input can be either a queue either a child */
                                                  /* scheduler CIR/EIR. If both outputs (CIR and EIR) of a child scheduler are connected to the scheduler, both connections count   */
                                                  /* for 1 (so 2 in total)                                                                                                          */

    uint16_t              dwrr_inp_count[2];      /* Counts the number of dwrr0 and dwrr1 inputs (used to trigger a scheduler type change)                                          */
    uint16_t              dwrr_queue_inp[2];      /* Counts the number of dwrr0 and dwrr1 inputs coming from a queue                                                                */

    uint8_t               level;                  /* Scheduler level in the tree hierarchy                                                                                          */

    uint32_t              rate[2][2];             /* rate[ref:peak][cir:eir] : reference/peak output rates [kbps] ([pck/s] if packet shaping) - Use for HW DWRR weight definition   */
                 
    tm_input_group_cfg    group_cfg;              /* Input groups (SP0,DWRR0,SP1,DWRR1) config - Regular node specific fields - NA for Reduced, Wide and Ultra-Wide nodes           */
} tm_sched;

#define RATE_REF                                0
#define RATE_PEAK                               1
#define PCK_MODE_PACKET_MODE                    0x80
#define PCK_OVH1_SELECTION                      0x40
#define PCK_OVH_SIZE_MASK                       0x3F

/* Bitmap ID's for scheduler local bitmap vector - Those bitmaps need to be re-estimated in case of reserved nodes to integrate all tree levels */
#define INPUT_TYPE_BITMAP_ID                    0
#define INPUT_RL_BITMAP_ID                      1

/* Scheduler node type definitions */
#define REDUCED_NODE                            0
#define REGULAR_NODE                            1
#define WIDE_NODE                               2
#define ULTRAWIDE_NODE                          3
#define TYPE_MASK                               0x3

/* TM Object bitmap flag */
#define TM_OBJECT_QUEUE                         0x1
#define TM_OBJECT_SCHEDULER                     0x2
#define TM_OBJECT_RATE_LIMIT                    0x4
#define TM_OBJECT_EIR_OUTPUT                    0x8
#define TM_OBJECT_INPUT_INFO                    0x10
#define TM_OBJECT_SCHEDULER_MASK                0x20

/* DB node ID associated macro's */
#define DB_SCHEDULER_SUBNODE_ID_NB_BIT          4                                               /* DB subnode_id is  3-bit long - forsee  4 bits for alignment */
#define DB_SCHEDULER_SUBNODE_ID_MASK            ((1 << DB_SCHEDULER_SUBNODE_ID_NB_BIT) - 1)
#define DB_SCHEDULER_SUBNODE_ID_OFFSET          0
#define DB_SCHEDULER_NODE_ID_NB_BIT             12                                              /* DB node_id    is 11-bit long - forsee 12 bits for alignment */
#define DB_SCHEDULER_NODE_ID_MASK               ((1 << DB_SCHEDULER_NODE_ID_NB_BIT) - 1)
#define DB_SCHEDULER_NODE_ID_OFFSET             DB_SCHEDULER_SUBNODE_ID_NB_BIT
#define DB_SCHEDULER_NODE_SUBNODE_ID_NB_BIT     (DB_SCHEDULER_NODE_ID_NB_BIT + DB_SCHEDULER_SUBNODE_ID_NB_BIT)
#define DB_SCHEDULER_NODE_SUBNODE_ID_MASK       ((1 << DB_SCHEDULER_NODE_SUBNODE_ID_NB_BIT) - 1)
#define DB_SCHEDULER_NODE_ID_EXT_ID_NB_BIT      7
#define DB_SCHEDULER_NODE_ID_EXT_ID_MASK        ((1 << DB_SCHEDULER_NODE_ID_EXT_ID_NB_BIT) - 1)
#define DB_SCHEDULER_NODE_ID_EXT_ID_OFFSET      0
#define DB_SCHEDULER_NODE_ID_EXT_HIDDEN_NB_BIT  1
#define DB_SCHEDULER_NODE_ID_EXT_HIDDEN_MASK    ((1 << DB_SCHEDULER_NODE_ID_EXT_HIDDEN_NB_BIT) - 1)
#define DB_SCHEDULER_NODE_ID_EXT_HIDDEN_OFFSET  DB_SCHEDULER_NODE_ID_EXT_ID_NB_BIT
#define DB_SCHEDULER_NODE_ID_EXT_NB_BIT         (DB_SCHEDULER_NODE_ID_EXT_HIDDEN_NB_BIT + DB_SCHEDULER_NODE_ID_EXT_ID_NB_BIT)
#define DB_SCHEDULER_NODE_ID_EXT_MASK           ((1 << DB_SCHEDULER_NODE_ID_EXT_NB_BIT) - 1)
#define DB_SCHEDULER_NODE_ID_EXT_OFFSET         DB_SCHEDULER_NODE_SUBNODE_ID_NB_BIT

#define DB_QUEUE_ID_NODE_SUBNODE_ID_NB_BIT      DB_SCHEDULER_NODE_SUBNODE_ID_NB_BIT
#define DB_QUEUE_ID_SCHEDULER_NB_BIT            (DB_SCHEDULER_NODE_ID_EXT_NB_BIT + DB_SCHEDULER_NODE_SUBNODE_ID_NB_BIT)
#define DB_QUEUE_ID_SCHEDULER_MASK              ((1 << DB_QUEUE_ID_SCHEDULER_NB_BIT) - 1)
#define DB_QUEUE_ID_QUEUE_NB_BIT                8
#define DB_QUEUE_ID_QUEUE_MASK                  ((1 << DB_QUEUE_ID_QUEUE_NB_BIT) - 1)
#define DB_QUEUE_ID_QUEUE_OFFSET                DB_QUEUE_ID_SCHEDULER_NB_BIT
#define DB_QUEUE_ID_QUEUE_ID_NB_BIT             7
#define DB_QUEUE_ID_QUEUE_ID_MASK               ((1 << DB_QUEUE_ID_QUEUE_ID_NB_BIT) - 1)
#define DB_QUEUE_ID_QUEUE_ID_OFFSET             DB_QUEUE_ID_SCHEDULER_NB_BIT
#define DB_QUEUE_ID_QUEUE_L4S_BIT               31

/* <node_id_ext> format: [ [b7 = <hidden_sched>] | [b6 - <queue_id> - b0] ] */

/* <db_node_id>  format: [                                             [b23 -           <node_id_ext>             - b16] | [b15 - <node_id> - b4] | [b3 - <subnode_id> - b0] ] */
/*                     = [                                             [b23 = <hidden_sched>] | [b22 - <queue_id> - b16] | [b15 - <node_id> - b4] | [b3 - <subnode_id> - b0] ] */

/* <db_queue_id> format: [ [b31 = <l4s>] |  [b30 - <queue_id> - b24] | [b23 -                                       <db_node_id>                                       - b0] ] */
/*                     = [ [b31 = <l4s>] |  [b30 - <queue_id> - b24] | [b23 = <hidden_sched>] | [b22 - <queue_id> - b16] | [b15 - <node_id> - b4] | [b3 - <subnode_id> - b0] ] */

/* Scheduler <config> bitmap definition */
#define TM_SCHED_CONFIG_LAST_NODE_BIT                   0
#define TM_SCHED_CONFIG_PFC_ENABLE_BIT                  1
#define TM_SCHED_CONFIG_CIR_EIR_COUPLING_BIT            2
#define TM_SCHED_CONFIG_SHIFT_PRIORITY_BIT              3
#define TM_SCHED_CONFIG_CIR_EIR_KEEP_PRIORITY_BIT       4
#define TM_SCHED_CONFIG_GROUP_MASK                      0xC0    /* InputInfo allocation group config: NoSelect/Static/Dynamic - Regular node only */
#define TM_SCHED_CONFIG_GROUP_NO_SELECTION              0x00
#define TM_SCHED_CONFIG_GROUP_STATIC                    0x40
#define TM_SCHED_CONFIG_GROUP_COMPACT                   0x80

#define TM_SCHED_MAX_SCHEDULING_LEVELS_DS    5
#define TM_SCHED_MAX_SCHEDULING_LEVELS_US    3

#define TM_SCHED_CONFIG_SHIFT_PRIORITY                  (1 << TM_SCHED_CONFIG_SHIFT_PRIORITY_BIT       )
#define TM_SCHED_CONFIG_PFC_ENABLE                      (1 << TM_SCHED_CONFIG_PFC_ENABLE_BIT           )
#define TM_SCHED_CONFIG_CIR_EIR_KEEP_PRIORITY           (1 << TM_SCHED_CONFIG_CIR_EIR_KEEP_PRIORITY_BIT)

/* Action types when writing object to HW memory */
#define TM_OBJECT_RESET                         0       /* Object has been removed                                   => Erase it from HW memory                                           */
#define TM_OBJECT_INIT                          1       /* Object has been created and gets its first connected flow => Object to be initialized into HW memory                           */
#define TM_OBJECT_MODIFY                        2       /* Object with connected flow has been modified              => Modify its config in HW memory                                    */
#define TM_OBJECT_DETACH                        3       /* Object has lost its last flow but still exists            => Erase it from HW memory if no connected flow on other tree levels */
                                                        /*                                                           => NOP                     if at least one flow on other tree levels */
#define TM_OBJECT_RESET_STATUS                  4       /* Object status reset request                               => Reset status if object present in HW memory                       */
                                                        /*                                                           => NOP          otherwise                                            */
#define TM_OBJECT_NOP                           5       /* No modification to be made to HW memory                                                                                        */
#define TM_OBJECT_INIT_NO_NODE_MASK             6       /* same as TM_OBJECT_INIT   but without setting the node mask                                                                     */
#define TM_OBJECT_MODIFY_NO_NODE_MASK           7       /* same as TM_OBJECT_MODIFY but without setting the node mask                                                                     */
#define TM_OBJECT_MODIFY_HW                     8       /* Object config modification only in the HW memory                                                                               */

typedef struct tm_output_info
{
    /* Information about the connection to parent node for the CIR and EIR outputs - Structure used for parent node HW DWRR weight definition */
    uint8_t               idx;                    /* Index of DWRR whose info is provided                                                               */
    uint16_t              inp_info_ptr;           /* Pointer in input info memory where input is stored                                                 */
    int32_t               input_weight;           /* API weight of the input to add/remove to/from DWRR[idx] group                                      */
    uint32_t              input_rate;             /* Input  Rate limitation [kbps] if any provided (MAX_REF_RATE otherwise) - [pck/s] if packet shaping */
    uint32_t              output_rate[2];         /* Output Rate limitation [kbps] corresponding to the selected input      - [pck/s] if packet shaping */
                                                  /* output_rate[RATE_REF ] : Reference output rate                                                     */
                                                  /* output_rate[RATE_PEAK] : Peak/Max  output rate                                                     */
                                                  /* Reference rate: combination of CIR/EIR rates for high priority input                               */
                                                  /*                 EIR ref rate                 for low  priority input                               */ 
} tm_output_info;

#define NO_DWRR                         0xFF
#define MAX_REF_RATE                    400000000       /* Maximum CIR/EIR output rate [kbps] (=400Gb/s) */
#define DWRR_WINDOW_PER_SECOND          10000
#define DWRR_CYCLE_PER_WINDOW_LOG2      3               /* Sum of all connected input byte weights fits in 1/(DWRR_WINDOW_PER_SECOND << DWRR_CYCLE_PER_WINDOW_LOG2) second at reference rate.                                                 */
                                                        /* It means that, at output rate equal to reference rate, all DWRR inputs are cycled (1<DWRR_CYCLE_PER_WINDOW_LOG2) times in one DWRR window time (=1/DWRR_WINDOW_PER_SECOND seconds) */

/*******************/
/* Queue structure */
/*******************/
typedef struct tm_queue
{
    uint8_t               state;                  /* Object state bitmap: b[4]   Written to HW                                                                                          */
                                                  /*                      b[3]   Implicit creation                                                                                      */
                                                  /*                      b[2]   Explicit creation                                                                                      */
                                                  /*                      b[1]   Active                                                                                                 */
                                                  /*                      b[0]   Configured                                                                                             */
    uint16_t              queue_set_cfg;          /* Queue set info: b[7:0]: Queue set size (valid range:[1:129]) - b[15:8]: Relative queue index within the set (valid range:[0:128])  */
                                                  /* Queue set size up to 129 (iso 128) in order to foresee that last queue could be a l4s one (implemented by 2 queues)                */
                                                  /* Queue not part of a queue set has <queue_set_cfg> = 1                                                                              */
    uint8_t               wred_aqm_cfg;           /* Queue reactivation data - b[3:0]: wred_profile, b[4]: aqm_enable, b[7:5]: aqm_type                                                 */
    uint32_t              db_queueId;             /* Database queue ID: <queue_id> field of bcmolt_rdp_tm_queue_key structure of associated rdp_tm_queue TM object                      */
                                                  /*   db_queueId = (<isl4s> << DB_QUEUE_ID_QUEUE_L4S_BIT) | ((<queue_id> & DB_QUEUE_ID_QUEUE_ID_MASK) << DB_QUEUE_ID_QUEUE_ID_OFFSET)  */
                                                  /*                | (<scheduler> & 0xFFFFFF);                                                                                         */
                                                  /* Used for cross reference between database TM objects and TM driver internal data structures                                        */
    uint16_t              next_nodeIdx;           /* Next scheduler Node Index: Index of the parent scheduler in the driver internal SchedulerNode table                                */
                                                  /* Next/parent scheduler   : SchedulerNode[queue->next_nodeIdx]                                                                       */
    uint16_t              next_nodeId;            /* Next/parent scheduler Id: SchedulerNode[queue->next_nodeIdx].nodeId                                                                */
    tm_output_cfg         out_cfg;                /* Output configuration                                                                                                               */
    uint8_t               config;                 /* Queue config bitmap - Bits definition provided by TM_QUEUE_CONFIG_<XXX>_BIT macro's                                                */
                                                  /* Bit set to 1 means feature/config active                                                                                           */
                                                  /* Bit mapping: b[0]: AQM enable - b[1]: PD fifo reset (num_of_valid_pds=0;next_pd_to_transmit=0) - b[7:2]: unused                    */
    uint16_t              connected_count;        /* Counts the number of flows connected to the queue                                                                                  */
    uint32_t              peak_rate;              /* Peak rate estimated from the Queue RL config and parent scheduler peak rates                                                       */
    uint8_t               res_profile_index;       /* buffer reservation profile for queue_context */  
} tm_queue;

/* Scheduler node bitmap <config> bits definition */
#define TM_QUEUE_CONFIG_AQM_ENABLE_BIT          0
#define TM_QUEUE_CONFIG_PD_FIFO_RESET_BIT       1

/************************/
/* Input Info structure */
/************************/
typedef struct tm_input_info
{
    uint8_t               state;                  /* Object state bitmap: b[4]   Written to HW                                                   */
                                                  /*                      b[3]   Implicit creation                                               */
                                                  /*                      b[2]   Explicit creation                                               */
                                                  /*                      b[1]   Active                                                          */
                                                  /*                      b[0]   Configured                                                      */
    uint8_t               log2_rate;              /* Rate limitation = (1 << log2_rate) [kbps] - MAX_INT32 if no RL configuration                */
    uint16_t              api_weight;             /* Original API weight provided in the creation command                                        */
    uint16_t              dwrr_delta_inc;         /* DWRR increment value in case input belongs to a DWRR group - [bytes]                        */
    uint16_t              object_idx;             /* b[15]  : Queue (0) or Scheduler (1) object                                                  */
                                                  /* b[14]  : CIR (0) or EIR(1) output                                                           */
                                                  /* b[13:0]: Local object index                                                                 */
} tm_input_info;
#define DWRR_INC_LOWEST_PRIO            1
#define DWRR_INC_HIGHEST_PRIO           MAX_INT16

#define TM_INPUT_INFO_SCHEDULER         0x8000
#define TM_INPUT_INFO_EIR_OUTPUT        0x4000
#define TM_INPUT_INFO_IDX_MASK          0x3FFF

#define MAX_LOG2_RATE                   29      /* = 537Gbps */

/*****************************************************************************************/
/* Common Input Info Pointer table used as field extension for Wide and Ultra-Wide nodes */
/*****************************************************************************************/
typedef struct tm_tree_inp_info_ptr_tlb
{
    uint8_t               nb32InpPtrSeg;          /* Number (<=64) of 32-ptr segments instantiated in table referred by inp_info_ptr; length(inp_info_ptr[]) = 32*nb32PtrSegment */
    uint64_t              occupancy;              /* Bitmap corresponding to the max 64 32-inp_info_ptr segment - it allows instantiation of up to 64 Wide and Ultra-Wide nodes  */
    uint16_t             *inp_info_ptr;           /* Pointer to vector of maximum 64*32 (uint16*) inp_info_ptr pointers                                                          */
} tm_tree_inp_info_ptr_tlb;

/**********************************************************************/
/* Data needed in order to configure the QM, GSU and BBH-TX registers */
/**********************************************************************/
typedef struct tm_hw_info
{
    uint32_t            rnr_base_q_qm_ds;
    uint32_t            pd_fifo_base_offset_qm_ds;
    uint32_t            pd_fifo_size;                   /* register value - use conversion QM_PD_FIFO_SIZE() to get actual PD FIFO size value */
    uint32_t            rnr_tx_pd_array_size;           /* max tx PD array size in Runner SRAM */
    uint8_t             bbh_tx_chan_idx;
    uint8_t             bbh_tx_local_port_id;
    uint16_t            gsu_idx;
    uint16_t            egress_idx;
    uint16_t            pd_fifo_mem_grouping;
    uint32_t            queue_qm_base_address[2];       /* base address of the first queue in QM[i]               */
    uintptr_t           node_context_base_address;      /* HW base address of the vport node context memory space */
    uintptr_t           input_info_base_address;        /* HW base address of the vport input info   memory space */
    uintptr_t           queue_data_base_address;        /* HW base address of the vport queue data   memory space */
    uintptr_t           node_mask_base_address;         /* HW base address of the vport node mask                 */
    uint32_t            node_mask_length;
    uint8_t            *node_mask;
    uint16_t            rl_last_node_id;
    uint16_t            pfc_last_node_id;
} tm_hw_info;
#endif
