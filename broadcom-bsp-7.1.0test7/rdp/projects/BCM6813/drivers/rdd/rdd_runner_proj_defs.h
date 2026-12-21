/*
    <:copyright-BRCM:2014:DUAL/GPL:standard
    
       Copyright (c) 2014 Broadcom 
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

#ifndef RDD_RUNNER_PROJ_DEFS_H_
#define RDD_RUNNER_PROJ_DEFS_H_

#define NUM_OF_LOCAL_REGS                                       32
#define NUM_OF_MAIN_RUNNER_THREADS                              16

/* STUBS */
#define RDD_DSL_WAN_VPORT                0xffff
#define RDD_DSL_RX_FLOW_ID(_rx_flow_id)  (-1)
#define RDD_TM_DSL_FLOW_ID(_dsl_flow_id) (-1)
#define RDD_TX_DSL_FLOW_ID(_tm_flow_id)  (-1)
#define RDD_IS_TM_DSL_FLOW_ID(_flow_id)  (0)

#define RDD_DSL_TX_FLOW_TABLE_SIZE 0
#define RDD_DSL_TX_FLOW_TABLE_ADDRESS_ARR ((uint32_t *)0)
#define RDD_US_CHANNEL_OFFSET_DSL 0

#define BBH_ID_DSL    BBH_ID_NULL
#define BBH_TX_ID_DSL BBH_ID_NULL


/* TIMER DEFINES */
/* XXX: bug in A0 timer frequency is half the runner frequency */
#define GHOST_REPORTING_TIMER_INTERVAL_IN_USEC                  40
#define FLUSH_TASK_TIMER_INTERVAL_IN_USEC                       15
#define DS_RATE_LIMITER_TIMER_PERIOD_IN_USEC                    100
#define US_RATE_LIMITER_TIMER_PERIOD_IN_USEC                    100
#define CPU_RX_METER_TIMER_PERIOD                               10000
#define CPU_RX_METER_TIMER_PERIOD_IN_USEC                       CPU_RX_METER_TIMER_PERIOD
#define GHOST_REPORTING_TIMER_INTERVAL                          GHOST_REPORTING_TIMER_INTERVAL_IN_USEC
#define FLUSH_TASK_TIMER_INTERVAL                               FLUSH_TASK_TIMER_INTERVAL_IN_USEC
#define DS_RATE_LIMITER_TIMER_PERIOD                            DS_RATE_LIMITER_TIMER_PERIOD_IN_USEC
#define US_RATE_LIMITER_TIMER_PERIOD                            US_RATE_LIMITER_TIMER_PERIOD_IN_USEC


/* NATC */
/* bit 0 of KEY_MASK register[0] corresponds to key bit 0, 
 * bit 31 of KEY_MASK register [7] corresponds to key bit 255 */
#define NATC_16BYTE_KEY_MASK            {.data = {0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff} }

#define cli_natc_cfg_key_addr           cli_natc_tbl_key_addr
#define cli_natc_cfg_res_addr           cli_natc_tbl_res_addr

#define RDD_LAN0_VPORT       RDD_VPORT_ID_0
#define RDD_LAN1_VPORT       RDD_VPORT_ID_1
#define RDD_LAN2_VPORT       RDD_VPORT_ID_2
#define RDD_LAN3_VPORT       RDD_VPORT_ID_3
#define RDD_LAN4_VPORT       RDD_VPORT_ID_4
#define RDD_LAN5_VPORT       RDD_VPORT_ID_5
#define RDD_LAN6_VPORT       RDD_VPORT_ID_6
#define RDD_LAN7_VPORT       RDD_VPORT_ID_7
#define RDD_LAN8_VPORT       RDD_VPORT_ID_8
#define RDD_LAN9_VPORT       RDD_VPORT_ID_9
#define RDD_LAN10_VPORT      RDD_VPORT_ID_10
#define RDD_LAN_VPORT_LAST   RDD_LAN10_VPORT

#define RDD_WAN0_VPORT       (RDD_LAN_VPORT_LAST + 1)

#include "rdd_runner_common_defs.h"
/* RDD and FW should independently manage/map WAN0/WAN1
 * Upper layers i.e. RDPA should work with ETH/DSL */

#define RDD_ETH_WAN_VPORT    RDD_WAN0_VPORT
#define RDD_PON_WAN_VPORT    RDD_WAN0_VPORT

#define BB_ID_TX_PON_ETH_PD    BB_ID_TX_PON_PD
#define BB_ID_TX_PON_ETH_STAT  BB_ID_TX_PON_STAT

/* RX FLOW ID management */
#define RDD_PON_RX_FLOW_ID(_rx_flow_id)  (_rx_flow_id + RDD_WAN_FLOW_PON_START)

/* TX FLOW ID/Table Management */

#define RDD_WAN_TX_FLOW_TABLE_SIZE       (PON_TX_FLOW_ENABLE_NUM_ENTRIES)

#define RDD_TM_PON_FLOW_ID(_gem_id)      (_gem_id)
#define RDD_TX_PON_FLOW_ID(_tm_flow_id)  (_tm_flow_id)
#define RDD_IS_TM_PON_FLOW_ID(_flow_id)  (_flow_id < PON_TX_FLOW_ENABLE_NUM_ENTRIES)
#define RDD_TX_US_ETH_FLOW_CNTR_ID(_tm_flow_id)  (_tm_flow_id - PON_TX_FLOW_ENABLE_NUM_ENTRIES)

/* TM */
#define RDD_ETH_TM_SCHEDULER_POOL_SIZE			RDD_DS_TM_SCHEDULER_POOL_SIZE
#define RDD_PON_TM_SCHEDULER_POOL_SIZE			RDD_US_TM_SCHEDULER_POOL_SIZE
#define RDD_ETH_SQ_TM_SCHEDULER_POOL_SIZE		RDD_DS_TM_SCHEDULER_POOL_SIZE

#define RDD_TM_FLOW_CNTR_TABLE_SIZE             (RDD_US_TM_PON_TM_FLOW_CNTR_TABLE_SIZE + RDD_US_TM_TM_FLOW_CNTR_TABLE_SIZE)
#define DS_TM_BBH_QUEUE_TABLE_SIZE              RDD_IMAGE_7_DS_TM_BBH_QUEUE_TABLE_SIZE

#define RDD_SCHEDULER_TABLE_MAX_SIZE            (RDD_US_TM_SCHEDULER_TABLE_SIZE > RDD_DS_TM_SCHEDULER_TABLE_SIZE ? \
    RDD_US_TM_SCHEDULER_TABLE_SIZE : RDD_DS_TM_SCHEDULER_TABLE_SIZE)
#define RDD_BASIC_SCHEDULER_TABLE_MAX_SIZE      RDD_SCHEDULER_TABLE_MAX_SIZE
#define RDD_SECONDARY_SCHEDULER_TABLE_MAX_SIZE  (RDD_US_TM_SECONDARY_SCHEDULER_TABLE_SIZE > RDD_DS_TM_SECONDARY_SCHEDULER_TABLE_SIZE ? \
                                                    RDD_US_TM_SECONDARY_SCHEDULER_TABLE_SIZE : RDD_DS_TM_SECONDARY_SCHEDULER_TABLE_SIZE)
#define RDD_COMPLEX_SCHEDULER_TABLE_MAX_SIZE    0

#define DS_TM_BUDGET_ALLOCATION_THREAD_NUMBER   IMAGE_7_IMAGE_7_GENERAL_TIMER_THREAD_NUMBER
#define TM_BUDGET_ALLOCATION_US_THREAD_NUMBER   IMAGE_6_IMAGE_6_BUDGET_ALLOCATION_THREAD_NUMBER

#define RDD_DS_TM_FLOW_CNTR_TABLE_SIZE          RDD_IMAGE_7_DS_TM_TM_FLOW_CNTR_TABLE_SIZE

#define DS_TM_UPDATE_FIFO_THREAD_NUMBER  IMAGE_7_IMAGE_7_UPDATE_FIFO_THREAD_NUMBER
#define US_TM_UPDATE_FIFO_THREAD_NUMBER  IMAGE_6_IMAGE_6_UPDATE_FIFO_THREAD_NUMBER
#define SQ_TM_THREAD_NUMBER              IMAGE_0_IMAGE_0_SERVICE_QUEUES_THREAD_NUMBER

#define DS_TM_BUDGET_ALLOCATION_DS_THREAD_NUMBER  IMAGE_7_IMAGE_7_BUDGET_ALLOCATION_DS_THREAD_NUMBER
#define US_TM_BUDGET_ALLOCATION_US_THREAD_NUMBER  IMAGE_6_IMAGE_6_BUDGET_ALLOCATION_US_THREAD_NUMBER
#define DS_TM_FLUSH_THREAD_NUMBER                 IMAGE_7_IMAGE_7_DS_FLUSH_THREAD_NUMBER
#define US_TM_FLUSH_THREAD_NUMBER                 IMAGE_6_IMAGE_6_US_FLUSH_THREAD_NUMBER
#define US_TM_OVL_BUDGET_ALLOCATION_US_THREAD_NUMBER  IMAGE_6_IMAGE_6_OVL_BUDGET_ALLOCATION_US_THREAD_NUMBER

#define RDD_BBH_QUEUE_TABLE_SIZE         RDD_US_TM_BBH_QUEUE_TABLE_SIZE
#define RDD_US_TM_FLOW_CNTR_ETH_OFFSET   PON_TX_FLOW_ENABLE_NUM_ENTRIES
#define RDD_TM_ACTION_PTR_TABLE_SIZE     RDD_US_TM_TM_ACTION_PTR_TABLE_SIZE

#define US_TM_BBH_QUEUE_TABLE_SIZE       RDD_IMAGE_6_US_TM_BBH_QUEUE_TABLE_SIZE
#define RDD_DS_TM_FLOW_CNTR_TABLE_SIZE   RDD_IMAGE_7_DS_TM_TM_FLOW_CNTR_TABLE_SIZE

#define TM_INDEX_DSL_OR_PON              2


/* REPORTING */
#define REPORTING_THREAD_NUMBER     IMAGE_6_IMAGE_6_REPORTING_THREAD_NUMBER
#define REPORTING_COUNTER_ADDRESS   IMAGE_6_REPORTING_COUNTER_TABLE_ADDRESS

/* Service queues AQM timer task interval in us */
#define AQM_TIMER_TASK_TIMER_INTERVAL    100

/* WAN port on US_TM */
#define RDD_IMAGE_WAN_VPORT_TX_FLOW_TABLE_SIZE      RDD_IMAGE_6_VPORT_TX_FLOW_ENABLE_TABLE_SIZE

/* Ingress Filters */
#define INGRESS_FILTER_L2_REASON_TABLE_SIZE RDD_IMAGE_2_INGRESS_FILTER_L2_REASON_TABLE_SIZE

/* CPU RX */
#define CPU_RX_THREAD_NUMBER                        IMAGE_3_IMAGE_3_CPU_RX_THREAD_NUMBER
#if !defined(CONFIG_CPU_RX_FROM_XPM)
#define CPU_RX_COPY_THREAD_NUMBER                   IMAGE_3_IMAGE_3_CPU_RX_COPY_THREAD_NUMBER
#else
#define CPU_RX_CSO_THREAD_NUMBER                    IMAGE_3_IMAGE_3_CPU_RX_CSO_THREAD_NUMBER
#endif
#define CPU_RX_TIMER_TASK                           IMAGE_3_IMAGE_3_GENERAL_TIMER_THREAD_NUMBER

#define CPU_FPM_BUFMNG_RELEASE_TASK                 IMAGE_4_IMAGE_4_CPU_FPM_BUFMNG_RELEASE_THREAD_NUMBER
#define CPU_RINGS_FPM_REFILL_CORE_NUMBER            image_4_runner_image

#define SPDSVC_GEN_THREAD_NUMBER                    IMAGE_6_IMAGE_6_SPDSVC_GEN_THREAD_NUMBER
#ifdef TCP_SPDTEST_C_CODE
#define TCPSPDTEST_UPLOAD_TIMER_THREAD_NUMBER       IMAGE_6_IMAGE_6_TCPSPDTEST_UPLOAD_TIMER_THREAD_NUMBER
#define TCPSPDTEST_DOWNLOAD_THREAD_NUMBER           IMAGE_6_IMAGE_6_TCPSPDTEST_DOWNLOAD_THREAD_NUMBER
#define TCPSPDTEST_UPLOAD_THREAD_NUMBER             IMAGE_6_IMAGE_6_TCPSPDTEST_UPLOAD_THREAD_NUMBER
#define GEN_TCPSPDTEST_THREAD_NUMBER                TCPSPDTEST_UPLOAD_TIMER_THREAD_NUMBER
#else
#define TCPSPDTEST_GEN_THREAD_NUMBER                IMAGE_6_IMAGE_6_TCPSPDTEST_GEN_THREAD_NUMBER
#define TCPSPDTEST_THREAD_NUMBER                    IMAGE_6_IMAGE_6_TCPSPDTEST_THREAD_NUMBER
#define GEN_TCPSPDTEST_THREAD_NUMBER                TCPSPDTEST_GEN_THREAD_NUMBER
#endif
/* SCORE / DATA_TRACE */
#define DATA_TRACE_TIMER_TASK                       IMAGE_5_IMAGE_5_GENERAL_TIMER_THREAD_NUMBER

/* DHD */
#define DHD_TX_POST_0_THREAD_NUMBER                 IMAGE_4_IMAGE_4_DHD_TX_POST_0_THREAD_NUMBER

/* FWSPC */
#define FWSPC_IN_THREAD_NUMBER                      IMAGE_5_IMAGE_5_FWSPC_IN_THREAD_NUMBER
#define FWSPC_OUT_THREAD_NUMBER                     IMAGE_5_IMAGE_5_FWSPC_OUT_THREAD_NUMBER

/* CPU TX */
#define RECYCLE_INTERRUPT_COALESCING_THREAD_NUMBER IMAGE_2_IMAGE_2_INTERRUPT_COALESCING_THREAD_NUMBER
#define CPU_TX_0_THREAD_NUMBER IMAGE_2_IMAGE_2_CPU_TX_0_THREAD_NUMBER
#define IMAGE_CPU_TX_SYNC_FIFO_TABLE_ADDRESS       IMAGE_2_CPU_TX_SYNC_FIFO_TABLE_ADDRESS

#define CPU_TX_MCORE_THREAD_NUMBER                  IMAGE_5_IMAGE_5_CPU_TX_MCORE_THREAD_NUMBER
#define CPU_TX_MCORE_TIMER_TASK                     IMAGE_5_IMAGE_5_GENERAL_TIMER_THREAD_NUMBER
#define CPU_TX_TIMER_TASK                           IMAGE_2_IMAGE_2_GENERAL_TIMER_THREAD_NUMBER

#define CPU_TX_SYNC_FIFO_ENTRY_BYTE_SIZE 8 /* should be same as RDD_CPU_TX_SYNC_FIFO_ENTRY_BYTE_SIZE */

#define RDD_IMAGE_CPU_TX_QM_QUEUE_TO_TX_FLOW_TABLE_PTR_TABLE_SIZE  RDD_IMAGE_2_QM_QUEUE_TO_TX_FLOW_TABLE_PTR_TABLE_SIZE
#define IMAGE_CPU_TX_VPORT_TX_FLOW_ENABLE_TABLE_ADDRESS     IMAGE_2_VPORT_TX_FLOW_ENABLE_TABLE_ADDRESS
#define IMAGE_CPU_TX_DSL_TX_FLOW_ENABLE_TABLE_ADDRESS       IMAGE_2_DSL_TX_FLOW_ENABLE_TABLE_ADDRESS
#define IMAGE_CPU_TX_PON_TX_FLOW_ENABLE_TABLE_ADDRESS       IMAGE_2_PON_TX_FLOW_ENABLE_TABLE_ADDRESS

/* Ingress classifier and VLAN actions */
#define RDD_IC_RULE_CFG_TABLE_SIZE                              256
#define RDD_DS_DEFAULT_FLOW_CONTEXT_TABLE_SIZE                  128
#define RDD_US_DEFAULT_FLOW_CONTEXT_TABLE_SIZE                  8
#define RDD_DEFAULT_FLOW_CONTEXT_TABLE_SIZE                     (RDD_DS_DEFAULT_FLOW_CONTEXT_TABLE_SIZE + RDD_US_DEFAULT_FLOW_CONTEXT_TABLE_SIZE)
#define RDD_IC_SHARED_CONTEXT_TABLE_SIZE                        512
#define RDD_DS_IC_CONTEXT_TABLE_SIZE                            RDD_IC_SHARED_CONTEXT_TABLE_SIZE
#define RDD_US_IC_CONTEXT_TABLE_SIZE                            RDD_IC_SHARED_CONTEXT_TABLE_SIZE
#define NUM_OF_GENERIC_RULE_CFG                                 4
#define RDD_VLAN_COMMAND_SKIP                                   128
#define QM_QUEUE_DROP                                           0xFF

/* flush */
#define RDD_DS_TM_FLUSH_CFG_FW_TABLE_ADDRESS                IMAGE_7_DS_TM_FLUSH_CFG_FW_TABLE_ADDRESS
#define RDD_DS_TM_FLUSH_CFG_ENABLE_TABLE_ADDRESS            IMAGE_7_DS_TM_FLUSH_CFG_ENABLE_TABLE_ADDRESS
#define RDD_US_TM_FLUSH_CFG_FW_TABLE_ADDRESS                IMAGE_6_US_TM_FLUSH_CFG_FW_TABLE_ADDRESS
#define RDD_US_TM_FLUSH_CFG_ENABLE_TABLE_ADDRESS            IMAGE_6_US_TM_FLUSH_CFG_ENABLE_TABLE_ADDRESS
#define RDD_SERVICE_QUEUES_FLUSH_CFG_FW_TABLE_ADDRESS       IMAGE_0_SERVICE_QUEUES_FLUSH_CFG_FW_TABLE_ADDRESS
#define RDD_SERVICE_QUEUES_FLUSH_CFG_ENABLE_TABLE_ADDRESS   IMAGE_0_SERVICE_QUEUES_FLUSH_CFG_ENABLE_TABLE_ADDRESS

#define SPU_RESPONSE_THREAD_NUMBER IMAGE_4_IMAGE_4_SPU_RESPONSE_THREAD_NUMBER
#define BB_ID_SPU                  (BB_ID_LAST+4)   /* BB_ID for CPU3 */

/* IP reassembly */
#define IP_REASSEMBLY_THREAD_NUMBER                         IMAGE_6_IMAGE_6_IP_REASSEMBLY_THREAD_NUMBER

/* DCL parameters*/
/* SQ */
#define dcl_sq_tx_task_wakeup_request image_0_sq_tx_task_wakeup_request
#define DCL_SERVICE_QUEUES_STACK_ADDRESS IMAGE_0_SERVICE_QUEUES_STACK_ADDRESS
#define DCL_SQ_RNR_INSTRUCTION_BASE 0x82710000

/* ETH0 / DS TM */
#define dcl_ETH0_tx_task_wakeup_request image_7_tm_tx_task_wakeup_request
#define DS_TM_0_TX_TASK_THREAD_NUMBER IMAGE_7_IMAGE_7_TX_TASK_DS_0_THREAD_NUMBER
#define DS_TM_1_TX_TASK_THREAD_NUMBER IMAGE_7_IMAGE_7_TX_TASK_DS_1_THREAD_NUMBER
#define DS_TM_2_TX_TASK_THREAD_NUMBER 0
#define DCL_ETH0_NUMBER_OF_TASKS 2
#define DCL_ETH0_0_STACK_ADDRESS IMAGE_7_TX_TASK_DS_0_STACK_ADDRESS
#define DCL_ETH0_1_STACK_ADDRESS IMAGE_7_TX_TASK_DS_1_STACK_ADDRESS
#define DCL_ETH0_2_STACK_ADDRESS (-C_DEFS_TX_TASK_STACK_SIZE)
#define DCL_ETH0_RNR_INSTRUCTION_BASE 0x827F0000

/* ETH1 / US TM include PON */
#define dcl_ETH1_tx_task_wakeup_request image_6_tm_tx_task_wakeup_request
#define US_TM_0_TX_TASK_THREAD_NUMBER IMAGE_6_IMAGE_6_TX_TASK_US_0_THREAD_NUMBER
#define US_TM_1_TX_TASK_THREAD_NUMBER IMAGE_6_IMAGE_6_TX_TASK_US_1_THREAD_NUMBER
#define US_TM_2_TX_TASK_THREAD_NUMBER IMAGE_6_IMAGE_6_TX_TASK_PON_THREAD_NUMBER
#define DCL_ETH1_NUMBER_OF_TASKS 3
#define DCL_ETH1_0_STACK_ADDRESS IMAGE_6_TX_TASK_US_0_STACK_ADDRESS
#define DCL_ETH1_1_STACK_ADDRESS IMAGE_6_TX_TASK_US_1_STACK_ADDRESS
#define DCL_ETH1_2_STACK_ADDRESS IMAGE_6_TX_TASK_PON_STACK_ADDRESS
#define DCL_ETH1_RNR_INSTRUCTION_BASE 0x827D0000

/* NO ETH2. for the emulation, set it to ETH0, but it won't be used */
#define DCL_ETH2_E DCL_ETH0_E
#define DCL_ETH2_NUMBER_OF_TASKS 0
#define DCL_ETH2_IMAGE_SIZE 0

/* No PON. shared with ETH1 TM core, so we make the enum the same, but
 * don't initialize the table again by setting IMAGE_SIZE 0 */
#define DCL_PON_E DCL_ETH1_E
#define DCL_PON_IMAGE_SIZE 0
#define DCL_PON_NUMBER_OF_TASKS 0

#endif

