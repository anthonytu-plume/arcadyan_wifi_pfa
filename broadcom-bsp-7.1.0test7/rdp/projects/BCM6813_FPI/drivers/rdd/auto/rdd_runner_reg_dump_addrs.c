/*
   Copyright (c) 2025 Broadcom
   All Rights Reserved

    <:label-BRCM:2025:DUAL/GPL:standard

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



/* This is an automated file. Do not edit its contents. */


#include "bdmf_shell.h"
#include "rdd_map_auto.h"
#include "rdd_runner_reg_dump.h"
#include "rdd_runner_reg_dump_addrs.h"
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_PD_FIFO_TABLE =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT AQM_SQ_BITMAP =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x794 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT NULL_BUFFER =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x798 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE =
{
	1,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE_RESIDUE, set_RDD_RATE_LIMITER_PROFILE_RESIDUE, 0x7a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x7c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_PROFILE_TABLE =
{
	4,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE, set_RDD_RATE_LIMITER_PROFILE, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SERVICE_QUEUES_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_DCL_IMG =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x21fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x23c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_BUDGET_VALID =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x23d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x23e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_AQM_QUEUE_TABLE =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT AQM_SQ_TABLE =
{
	2,
	{
		{ dump_RDD_AQM_SQ_ENTRY, set_RDD_AQM_SQ_ENTRY, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_SCHEDULING_QUEUE_TABLE =
{
	10,
	{
		{ dump_RDD_SCHEDULING_QUEUE_DESCRIPTOR, set_RDD_SCHEDULING_QUEUE_DESCRIPTOR, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_SCRATCHPAD =
{
	8,
	{
		{ dump_RDD_BUFFER_CONG_Q_OCCUPANCY, set_RDD_BUFFER_CONG_Q_OCCUPANCY, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT AQM_NUM_QUEUES =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x29be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x29fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, set_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, set_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_TX_QUEUE_DROP_TABLE =
{
	8,
	{
		{ dump_RDD_PACKETS_AND_BYTES, set_RDD_PACKETS_AND_BYTES, 0x2da0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2ea0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_FIRST_QUEUE_MAPPING =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2efe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_DQM_NOT_EMPTY =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ff4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2ff8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_BUFFER_CONG_MGT_CFG =
{
	48,
	{
		{ dump_RDD_BUFFER_CONG_MGT, set_RDD_BUFFER_CONG_MGT, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SERVICE_QUEUES_SCRATCHPAD =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3030 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_ENABLED_QUEUES_TABLE =
{
	34,
	{
		{ dump_RDD_ENABLED_QUEUES_ENTRY, set_RDD_ENABLED_QUEUES_ENTRY, 0x3040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3062 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3063 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3064 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_SCHEDULER_POOL =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3068 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x30a8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_UPDATE_FIFO_TABLE =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_BUFMNG_STATUS_TABLE =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_DCL_DATA_BASE =
{
	32,
	{
		{ dump_RDD_DCL_DATA, set_RDD_DCL_DATA, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_FW_FLUSH_TABLE =
{
	28,
	{
		{ dump_RDD_FW_FLUSH_ENTRY, set_RDD_FW_FLUSH_ENTRY, 0x3120 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x313c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x315f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_SCHEDULER_TABLE =
{
	24,
	{
		{ dump_RDD_SCHEDULER_DESCRIPTOR, set_RDD_SCHEDULER_DESCRIPTOR, 0x3160 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3178 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_UPDATE_FIFO_START_INDEX =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x317c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x31a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TASK_IDX =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x31b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x31bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_DISABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x31e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x31f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x31f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_IDX =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31fa },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31fb },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x31fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31fd },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_PI2_PROBABILITY_CALC_DESCRIPTOR =
{
	20,
	{
		{ dump_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, set_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_AQM_QUEUE_TIMER_TABLE =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, set_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, 0x3218 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x3238 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3240 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3250 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x3260 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_SECONDARY_SCHEDULER_TABLE =
{
	12,
	{
		{ dump_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, set_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, 0x3280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SQ_TM_DISPATCHER_CREDIT_TABLE =
{
	12,
	{
		{ dump_RDD_DISPATCHER_CREDIT_DESCRIPTOR, set_RDD_DISPATCHER_CREDIT_DESCRIPTOR, 0x3290 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SERVICE_QUEUES_AQM_TIMER_DISPATCHER_CREDIT_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x32a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x32b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x32c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x32d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x32e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x32f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_COMPLETE_COMMON_RADIO_DATA_1 =
{
	320,
	{
		{ dump_RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY, set_RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CRYPTO_SESSION_PARAMS_TABLE_1 =
{
	12,
	{
		{ dump_RDD_CRYPTO_SESSION_PARAMS, set_RDD_CRYPTO_SESSION_PARAMS, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_1 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x7c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_1 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_1 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xb94 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_1 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0xb98 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_1 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0xba0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_0_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xbc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_1 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_1 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xffc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_1 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_0_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_1_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x23f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_2_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_1 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x25f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_1 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x27c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x27d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_1 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x27e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_PD_FIFO_TABLE_1 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_1_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_2_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_1 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_1 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2ca0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_1 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2cb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SPU_FPI_TUNNEL_TABLE_1 =
{
	64,
	{
		{ dump_RDD_SPU_FPI_TUNNEL, set_RDD_SPU_FPI_TUNNEL, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_1 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_PREPEND_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CRYPTO_REQUEST_SESSION_STATS_SCRATCH_1 =
{
	128,
	{
		{ dump_RDD_CRYPTO_SESSION_SEQ_INFO, set_RDD_CRYPTO_SESSION_SEQ_INFO, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_1 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT AQM_NUM_QUEUES_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ebe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_1 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2efe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2f3e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_1 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_1 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_FLOW_RING_BUFFER_1 =
{
	16,
	{
		{ dump_RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT, set_RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_TX_COMPLETE_VALUE_1 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x2ff0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ffc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_1 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_RX_COMPLETE_VALUE_1 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x3030 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TASK_IDX_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x303c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_RX_POST_VALUE_1 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x3070 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_1 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x307c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_1 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_CPU_INT_ID_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_1 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x30bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_PCAP_CFG_1 =
{
	4,
	{
		{ dump_RDD_DHD_PCAP_CONFIG, set_RDD_DHD_PCAP_CONFIG, 0x30f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_1 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x30fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_1 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_1 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x3130 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SPU_OFFLOAD_PARAMS_TABLE_1 =
{
	48,
	{
		{ dump_RDD_SPU_OFFLOAD_PARAMS, set_RDD_SPU_OFFLOAD_PARAMS, 0x3140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_1 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3170 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RX_POST_FLOW_RING_BUFFER_1 =
{
	16,
	{
		{ dump_RDD_DHD_RX_POST_DESCRIPTOR_HWSPC, set_RDD_DHD_RX_POST_DESCRIPTOR_HWSPC, 0x3180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SPU_OFFLOAD_SCRATCHPAD_1 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x31b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_1 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x31f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_UPDATE_FIFO_TABLE_1 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_1 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x3220 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_IDX_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3234 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3235 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_1 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x3236 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3237 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_1 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x3238 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_1 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3240 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_1 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x3260 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_1 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x32a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RX_POST_RING_SIZE_1 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x32b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_RING_SIZE_1 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x32b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x32c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_RING_SIZE_1 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x32e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_1 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x32e8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_1 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x32f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_FPM_REPLY_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3320 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3340 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_FLOW_RING_BUFFER_1 =
{
	8,
	{
		{ dump_RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32, set_RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32, 0x3380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_TX_SCRATCHPAD_2 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_2 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0xd00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xdc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_2 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_INT_INTERRUPT_SCRATCH_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xf94 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_2 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0xf98 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PON_TX_FLOW_ENABLE_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_2 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_2 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_2 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_2 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SG_DESC_TABLE_2 =
{
	48,
	{
		{ dump_RDD_SG_DESC_ENTRY, set_RDD_SG_DESC_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_2 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x27e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TX_FLOW_ENABLE_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_COALESCING_TABLE_2 =
{
	16,
	{
		{ dump_RDD_CPU_INTERRUPT_COALESCING_ENTRY, set_RDD_CPU_INTERRUPT_COALESCING_ENTRY, 0x29d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_2 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x29e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_2 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT AQM_NUM_QUEUES_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2bbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_2 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2bfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2dbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_2 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_2 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_2 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2fb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_2 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_2 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2ff8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_2 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x31a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x31b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_2 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x31b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_2 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x31c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_TX_RING_DESCRIPTOR_TABLE_2 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x31e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT QM_QUEUE_TO_TX_FLOW_TABLE_PTR_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3340 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x335f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3360 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3370 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RING_CPU_TX_DESCRIPTOR_DATA_TABLE_2 =
{
	16,
	{
		{ dump_RDD_RING_CPU_TX_DESCRIPTOR, set_RDD_RING_CPU_TX_DESCRIPTOR, 0x3380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_2 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x33a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT QUEUE_THRESHOLD_VECTOR_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33d4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33d8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33ec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TASK_IDX_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_TX_0_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3540 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_2 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x3550 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_2 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x355c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3560 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_2 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x356c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_2 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x3570 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_TX_SYNC_FIFO_TABLE_2 =
{
	8,
	{
		{ dump_RDD_CPU_TX_SYNC_FIFO_ENTRY, set_RDD_CPU_TX_SYNC_FIFO_ENTRY, 0x3580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_DESCRIPTOR_TABLE_2 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x3590 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE_2 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x35a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_SCRATCH_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_2 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x35b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_2 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x35c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_2 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x35d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_2 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x35dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_IDX_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x35de },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x35df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE_2 =
{
	8,
	{
		{ dump_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, set_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, 0x35e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_TX_RING_INDICES_VALUES_TABLE_2 =
{
	4,
	{
		{ dump_RDD_CPU_TX_RING_INDICES, set_RDD_CPU_TX_RING_INDICES, 0x35e8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_2 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x35f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SHADOW_RD_IDX_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x35f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_2 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x35fa },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x35fb },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_TX_1_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SHADOW_WR_IDX_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3748 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_NEXT_PTR_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3750 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_2 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x3758 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SRAM_PD_FIFO_2 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_2 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x3900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_2 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x3a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SG_CONTEXT_TABLE_2 =
{
	64,
	{
		{ dump_RDD_SG_CONTEXT_ENTRY, set_RDD_SG_CONTEXT_ENTRY, 0x3b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_3 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_3 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x394 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_3 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x398 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPV4_HOST_ADDRESS_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_SCRATCHPAD_3 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RXQ_SCRATCH_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_3 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_3 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING_6_TASKS_PACKET_BUFFER_3 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_3 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x1f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1ffc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_3 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x21c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_AUX_INT_SCRATCHPAD_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x21d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_3 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x21e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT REPROCESSING_MCAST_PD_FIFO_TABLE_3 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MULTICAST0_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPV6_HOST_ADDRESS_CRC_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_3 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT AQM_NUM_QUEUES_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x25fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MULTICAST1_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_3 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x27fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_XPM_PD_FIFO_TABLE_3 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_3 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MCAST_MAX_REPLICATION_FLAG_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x28fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RING_INTERRUPT_COUNTER_TABLE_3 =
{
	8,
	{
		{ dump_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, set_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_3 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_3 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x29f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_3 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_DESCRIPTOR_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BUFMNG_DESCRIPTOR_ENTRY, set_RDD_BUFMNG_DESCRIPTOR_ENTRY, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ae8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_LOCAL_SCRATCH_3 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2af0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_CONTEXT_TABLE_3 =
{
	176,
	{
		{ dump_RDD_CSO_CONTEXT_ENTRY, set_RDD_CSO_CONTEXT_ENTRY, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TC_TO_CPU_RXQ_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT EXC_TC_TO_CPU_RXQ_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2cb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_3 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_3 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2da0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_XPM_UPDATE_FIFO_TABLE_3 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT REPROCESSING_MCAST_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2de0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_PD_FIFO_TABLE_3 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_UPDATE_FIFO_TABLE_3 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_3 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2ea0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_3 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2eb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT REPROCESSING_MCAST_UPDATE_FIFO_TABLE_3 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_3 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x2ee0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ef4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_ADDR_3 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2ef8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_3 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_TC_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RXQ_DATA_BUF_TYPE_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ff0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RING_DESCRIPTORS_TABLE_3 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_3 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x31e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BCM_SPDSVC_STREAM_RX_TS_TABLE_3 =
{
	12,
	{
		{ dump_RDD_SPDSVC_RX_TS_STAT, set_RDD_SPDSVC_RX_TS_STAT, 0x3220 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x322c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_DISPATCHER_CREDIT_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3230 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_FROM_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x323c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_3 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3240 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x325f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT REPROCESSING_MCAST_DISPATCHER_CREDIT_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3260 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_TO_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x326c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_3 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x3270 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_SCRATCH_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x327c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x329f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x32a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TASK_IDX_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x32ac },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_3 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x32b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x32c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_INTERRUPT_COALESCING_TABLE_3 =
{
	16,
	{
		{ dump_RDD_CPU_INTERRUPT_COALESCING_ENTRY, set_RDD_CPU_INTERRUPT_COALESCING_ENTRY, 0x32d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_3 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x32e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_3 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x32f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_3 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x32fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_CPU_OBJ_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x331f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3320 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_3 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x3324 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_3 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x3328 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_TELEMETRY_BUFFER_LOCATION_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3330 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3332 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_START_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3333 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_3 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x3334 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_IDX_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3336 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3337 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_3 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x3338 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_3 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x333a },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x333b },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MULTICAST_KEY_MASK_3 =
{
	4,
	{
		{ dump_RDD_MULTICAST_KEY_MASK_ENTRY, set_RDD_MULTICAST_KEY_MASK_ENTRY, 0x3340 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_AUX_INFO_CACHE_TABLE_4 =
{
	48,
	{
		{ dump_RDD_DHD_AUX_INFO_CACHE_ENTRY, set_RDD_DHD_AUX_INFO_CACHE_ENTRY, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_4 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_4 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xb94 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_4 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0xb98 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_4 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0xba0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xbc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_FLOW_RING_CACHE_CTX_TABLE_4 =
{
	16,
	{
		{ dump_RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY, set_RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_L2_HEADER_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_4 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT AQM_NUM_QUEUES_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0xffe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING_7_TASKS_PACKET_BUFFER_4 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_FPM_BUFMNG_RELEASE_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_POST_COMMON_RADIO_DATA_4 =
{
	192,
	{
		{ dump_RDD_DHD_POST_COMMON_RADIO_ENTRY, set_RDD_DHD_POST_COMMON_RADIO_ENTRY, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_4 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2240 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x227e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_4 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x22fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_4 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_4 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x23a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x23fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x23ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_4 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_TIMER_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CRYPTO_RESPONSE_SESSION_STATS_SCRATCH_4 =
{
	128,
	{
		{ dump_RDD_CRYPTO_SESSION_SEQ_INFO, set_RDD_CRYPTO_SESSION_SEQ_INFO, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_4 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bbf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_4 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_4 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2bf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_PARAMS_TABLE_4 =
{
	56,
	{
		{ dump_RDD_SPU_RESPONSE_PARAMS, set_RDD_SPU_RESPONSE_PARAMS, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_SCRATCHPAD_4 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2db8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_4 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_UPDATE_FIFO_TABLE_4 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_UPDATE_FIFO_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_4 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x3180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x31b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_4 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x31c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_IDX_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_4 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x31e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_4 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x31f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_TX_COALESCE_BUFFER_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_4 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x33a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_4 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x33e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_TX_POST_VALUE_4 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_DISPATCHER_CREDIT_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3510 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x351c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_4 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x3520 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TASK_IDX_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x352c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3530 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_4 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x353c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3540 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_CPU_INT_ID_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3550 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_4 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x355c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_MIRRORING_DISPATCHER_CREDIT_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3560 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_4 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x356c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_4 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x356e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x356f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_4 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x3570 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_4 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_4 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x3590 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_4 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x3598 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_4 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x35a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_4 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x35b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_4 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x35b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_RING_BUFMGT_CNT_TABLE_4 =
{
	264,
	{
		{ dump_RDD_FPM_RING_BUFMNG_CNT, set_RDD_FPM_RING_BUFMNG_CNT, 0x3600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_PD_FIFO_TABLE_4 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_0_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_1_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_2_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_4 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x3c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_FLOW_RING_CACHE_LKP_TABLE_4 =
{
	2,
	{
		{ dump_RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY, set_RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY, 0x3d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_5 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_5 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x394 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_5 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x398 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_CNTR_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_5 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DATA_TRACE_SCRATCHPAD_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_FRAGMENTATION_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_5 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xdfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_5 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0xfc8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_5 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0xfe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_5 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_FRAG_PD_FIFO_TABLE_5 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_5 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_PAUSE_QUANTA_5 =
{
	2,
	{
		{ dump_RDD_PAUSE_QUANTA_ENTRY, set_RDD_PAUSE_QUANTA_ENTRY, 0x23be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_5 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT AQM_NUM_QUEUES_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x23fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_SDR_DB_TABLE_5 =
{
	32,
	{
		{ dump_RDD_SCORE_SDR_DB_ENTRY, set_RDD_SCORE_SDR_DB_ENTRY, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_FRAG_PACKET_HEADER_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_FRAG_SCRATCHPAD_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_5 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x27fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_5 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_5 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_5 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x28fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_RX_MIRRORING_SCRATCHPAD_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2988 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_FRAG_BUFMNG_STATUS_TABLE_5 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_5 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_INTERRUPT_ID_DDR_ADDR_5 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x29f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_5 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DATA_TRACE_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_PD_TABLE_5 =
{
	16,
	{
		{ dump_RDD_PROCESSING_RX_DESCRIPTOR, set_RDD_PROCESSING_RX_DESCRIPTOR, 0x2ab0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DATA_TRACE_UPDATE_FIFO_TABLE_5 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_5 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_5 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2af8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_FRAG_UPDATE_FIFO_TABLE_5 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_EPON_CONTROL_SCRATCH_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_WAN_VIQ_EXCLUSIVE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b36 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_TX_PAUSE_NACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b37 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_COALESCING_TABLE_5 =
{
	6,
	{
		{ dump_RDD_SCORE_COALESCING, set_RDD_SCORE_COALESCING, 0x2b38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b3e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b3f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DATA_TRACE_PD_FIFO_TABLE_5 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_5 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x2b60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b74 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_5 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2b78 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_5 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2ba0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bbc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_5 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bdf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_PAUSE_DEBUG_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2be0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_FRAG_DISPATCHER_CREDIT_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bf0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TASK_IDX_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c1f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_5 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2c20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_5 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2c2c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_5 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2c3c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_FRAG_PREPEND_DATA_5 =
{
	12,
	{
		{ dump_RDD_IP_FRAG_PREPEND_DATA, set_RDD_IP_FRAG_PREPEND_DATA, 0x2c50 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_5 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x2c5c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MAC_TYPE_5 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x2c5e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_5 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x2c60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_5 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2c70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_MSG_RING_DESCRIPTOR_TABLE_5 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_5 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2c90 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_IDX_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c9c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c9d },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_5 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x2c9e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_DIRECT_ENABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c9f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ca0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ca4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_5 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x2ca8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_QSTAT_RING_DESCRIPTOR_TABLE_5 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_BNL_RING_DESCRIPTOR_TABLE_5 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_PD_FIFO_TABLE_6 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_SECONDARY_SCHEDULER_TABLE_6 =
{
	12,
	{
		{ dump_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, set_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_RATE_LIMITER_PROFILE_TABLE_6 =
{
	4,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE, set_RDD_RATE_LIMITER_PROFILE, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_SCHEDULING_QUEUE_TABLE_6 =
{
	10,
	{
		{ dump_RDD_SCHEDULING_QUEUE_DESCRIPTOR, set_RDD_SCHEDULING_QUEUE_DESCRIPTOR, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_6 =
{
	1,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE_RESIDUE, set_RDD_RATE_LIMITER_PROFILE_RESIDUE, 0xf20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_TM_FLOW_CNTR_TABLE_6 =
{
	1,
	{
		{ dump_RDD_TM_FLOW_CNTR_ENTRY, set_RDD_TM_FLOW_CNTR_ENTRY, 0xf40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_DCL_IMG_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_REASM_TUPLE_TABLE_6 =
{
	16,
	{
		{ dump_RDD_IP_REASM_TUPLE, set_RDD_IP_REASM_TUPLE, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_SCHEDULER_TABLE_6 =
{
	24,
	{
		{ dump_RDD_SCHEDULER_DESCRIPTOR, set_RDD_SCHEDULER_DESCRIPTOR, 0x1800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TX_FLOW_ENABLE_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1c38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1c40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PON_TM_STASH_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_PON_TM_FLOW_CNTR_TABLE_6 =
{
	1,
	{
		{ dump_RDD_TM_FLOW_CNTR_ENTRY, set_RDD_TM_FLOW_CNTR_ENTRY, 0x1d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_BBH_QUEUE_TABLE_6 =
{
	8,
	{
		{ dump_RDD_BBH_QUEUE_DESCRIPTOR, set_RDD_BBH_QUEUE_DESCRIPTOR, 0x1e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MIRRORING_SCRATCH_6 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x1f68 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_RATE_LIMITER_BUDGET_VALID_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1f70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_6 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x1f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_6 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, set_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_REASSEMBLY_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT REPORTING_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x22e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT REPORTING_QUEUE_ACCUMULATED_TABLE_6 =
{
	16,
	{
		{ dump_RDD_QM_QUEUE_COUNTER_DATA, set_RDD_QM_QUEUE_COUNTER_DATA, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_6 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, set_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_REASM_CONTEXT_ENTRY_6 =
{
	88,
	{
		{ dump_RDD_IP_REASM_CONTEXT_ENTRY, set_RDD_IP_REASM_CONTEXT_ENTRY, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT REPORT_BBH_TX_QUEUE_ID_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x26d8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_6 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x26e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_REASM_SCRATCHPAD_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT REPORTING_QUEUE_DESCRIPTOR_TABLE_6 =
{
	4,
	{
		{ dump_RDD_REPORTING_QUEUE_DESCRIPTOR, set_RDD_REPORTING_QUEUE_DESCRIPTOR, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GHOST_REPORTING_GLOBAL_CFG_6 =
{
	4,
	{
		{ dump_RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY, set_RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY, 0x2a04 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_SCHEDULER_POOL_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a08 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CHANNEL_STASH_LEFTOVER_TABLE_6 =
{
	8,
	{
		{ dump_RDD_CHANNEL_STASH_LEFTOVER_ENTRY, set_RDD_CHANNEL_STASH_LEFTOVER_ENTRY, 0x2ac8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_DISPATCHER_CREDIT_TABLE_6 =
{
	12,
	{
		{ dump_RDD_DISPATCHER_CREDIT_DESCRIPTOR, set_RDD_DISPATCHER_CREDIT_DESCRIPTOR, 0x2ad0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2adc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PON_TM_FW_FLUSH_TABLE_6 =
{
	28,
	{
		{ dump_RDD_FW_FLUSH_ENTRY, set_RDD_FW_FLUSH_ENTRY, 0x2ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2afc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_TASK_US_0_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_BBH_TX_WAKE_UP_DATA_TABLE_6 =
{
	8,
	{
		{ dump_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, set_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, 0x2ba0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_6 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2bb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT COMMON_REPROCESSING_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_6 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_TX_QUEUE_DROP_TABLE_6 =
{
	8,
	{
		{ dump_RDD_PACKETS_AND_BYTES, set_RDD_PACKETS_AND_BYTES, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_AQM_QUEUE_TIMER_TABLE_6 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, set_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_DISPATCHER_CREDIT_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_DCL_MULTIPLE_CNTR_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_6 =
{
	20,
	{
		{ dump_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, set_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TASK_IDX_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_ABS_RECYCLE_COUNTERS_6 =
{
	8,
	{
		{ dump_RDD_TX_ABS_RECYCLE_COUNTERS_ENTRY, set_RDD_TX_ABS_RECYCLE_COUNTERS_ENTRY, 0x30f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_TASK_US_1_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PON_TM_STASH_BIT_VECTOR_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x31a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_6 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x31b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_REASM_CONTEXT_DDR_ADDR_6 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x31b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_SCRATCHPAD_6 =
{
	8,
	{
		{ dump_RDD_BUFFER_CONG_Q_OCCUPANCY, set_RDD_BUFFER_CONG_Q_OCCUPANCY, 0x31c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_AQM_QUEUE_TABLE_6 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PON_TM_TX_TRUNCATE_MIRRORING_TABLE_6 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x3340 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x337e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BBH_TX_EGRESS_REPORT_COUNTER_TABLE_6 =
{
	8,
	{
		{ dump_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, set_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, 0x33c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DISPATCHER_CREDIT_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_EXCEPTION_6 =
{
	1,
	{
		{ dump_RDD_TX_EXCEPTION_ENTRY, set_RDD_TX_EXCEPTION_ENTRY, 0x33dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33dd },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BBH_TX_US_WAN_0_FIFO_BYTES_THRESHOLD_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x33de },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_REASM_PREPEND_DATA_6 =
{
	20,
	{
		{ dump_RDD_IP_REASM_PREPEND_DATA, set_RDD_IP_REASM_PREPEND_DATA, 0x33e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MAC_TYPE_6 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x33f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_FIRST_QUEUE_MAPPING_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x33f6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT WAN_0_BBH_TX_FIFO_SIZE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33f9 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_ETH_BBH_TX_FIFO_SIZE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33fa },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_ETH_1_BBH_TX_FIFO_SIZE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33fb },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_PON_BBH_TX_FIFO_SIZE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_IDX_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33fd },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BBH_TX_INGRESS_COUNTER_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_REASM_TIMER_INFO_TABLE_6 =
{
	296,
	{
		{ dump_RDD_IP_REASM_TIMER_INFO_ENTRY, set_RDD_IP_REASM_TIMER_INFO_ENTRY, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3528 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT COMMON_REPROCESSING_DISPATCHER_CREDIT_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3530 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_DQM_NOT_EMPTY_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3540 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT COMMON_REPROCESSING_PD_FIFO_TABLE_6 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_BUFFER_CONG_MGT_CFG_6 =
{
	48,
	{
		{ dump_RDD_BUFFER_CONG_MGT, set_RDD_BUFFER_CONG_MGT, 0x35c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_REASM_DISPATCHER_CREDIT_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT REPORTING_QUEUE_COUNTER_TABLE_6 =
{
	2,
	{
		{ dump_RDD_REPORTING_QUEUE_COUNTER, set_RDD_REPORTING_QUEUE_COUNTER, 0x3600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_6 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x3710 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_6 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x3720 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_PON_BBH_TX_ABS_COUNTER_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_6 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3770 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_REASM_PD_FIFO_TABLE_6 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PON_TM_ENABLED_QUEUES_TABLE_6 =
{
	34,
	{
		{ dump_RDD_ENABLED_QUEUES_ENTRY, set_RDD_ENABLED_QUEUES_ENTRY, 0x37c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT XGPON_REPORT_ZERO_SENT_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x37e8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_TASK_PON_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_TX_OCTETS_COUNTERS_TABLE_6 =
{
	8,
	{
		{ dump_RDD_PACKETS_AND_BYTES, set_RDD_PACKETS_AND_BYTES, 0x38a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GHOST_REPORTING_QUEUE_STATUS_BIT_VECTOR_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x38e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT REPORTING_COUNTER_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT QUEUE_TO_REPORT_BIT_VECTOR_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x39a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_6 =
{
	40,
	{
		{ dump_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, set_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, 0x39c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_TABLE_6 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x3a40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3a60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_BBH_TX_EGRESS_COUNTER_TABLE_6 =
{
	8,
	{
		{ dump_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, set_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, 0x3a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT COMMON_REPROCESSING_UPDATE_FIFO_TABLE_6 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x3ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_DCL_DATA_BASE_6 =
{
	32,
	{
		{ dump_RDD_DCL_DATA, set_RDD_DCL_DATA, 0x3b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IP_REASM_UPDATE_FIFO_TABLE_6 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x3b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_6 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_BBH_TX_ABS_COUNTER_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT US_TM_1_BBH_TX_ABS_COUNTER_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_PD_FIFO_TABLE_7 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_SCHEDULING_QUEUE_TABLE_7 =
{
	10,
	{
		{ dump_RDD_SCHEDULING_QUEUE_DESCRIPTOR, set_RDD_SCHEDULING_QUEUE_DESCRIPTOR, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_PROFILE_TABLE_7 =
{
	4,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE, set_RDD_RATE_LIMITER_PROFILE, 0xa80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_AQM_QUEUE_TABLE_7 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0xb00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_7 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, set_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_7 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, set_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING_6_TASKS_PACKET_BUFFER_7 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_7 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x1c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_7 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x1e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1f94 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_7 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x1f98 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_7 =
{
	1,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE_RESIDUE, set_RDD_RATE_LIMITER_PROFILE_RESIDUE, 0x1fa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_TM_FLOW_CNTR_TABLE_7 =
{
	1,
	{
		{ dump_RDD_TM_FLOW_CNTR_ENTRY, set_RDD_TM_FLOW_CNTR_ENTRY, 0x1fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_DCL_IMG_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_7 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_7 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_SECONDARY_SCHEDULER_TABLE_7 =
{
	12,
	{
		{ dump_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, set_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_7 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x27e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MIRRORING_SCRATCH_7 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x29c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_BUDGET_VALID_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_7 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x29e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_SCHEDULER_TABLE_7 =
{
	24,
	{
		{ dump_RDD_SCHEDULER_DESCRIPTOR, set_RDD_SCHEDULER_DESCRIPTOR, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_TX_QUEUE_DROP_TABLE_7 =
{
	8,
	{
		{ dump_RDD_PACKETS_AND_BYTES, set_RDD_PACKETS_AND_BYTES, 0x2d08 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_SCHEDULER_POOL_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f08 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_7 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2fc8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_7 =
{
	8,
	{
		{ dump_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, set_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, 0x2fd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT ETH_TM_FW_FLUSH_TABLE_7 =
{
	28,
	{
		{ dump_RDD_FW_FLUSH_ENTRY, set_RDD_FW_FLUSH_ENTRY, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ffc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_7 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_AQM_QUEUE_TIMER_TABLE_7 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, set_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_TASK_DS_0_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_7 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x31a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x31b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_TASK_DS_1_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_7 =
{
	20,
	{
		{ dump_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, set_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, 0x32a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x32b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_7 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x32b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_SCRATCHPAD_7 =
{
	8,
	{
		{ dump_RDD_BUFFER_CONG_Q_OCCUPANCY, set_RDD_BUFFER_CONG_Q_OCCUPANCY, 0x32c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_7 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x3300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_7 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x33a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_7 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x33b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_7 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x33c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT AQM_NUM_QUEUES_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x33fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_7 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_7 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x3480 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x34be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_7 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x34c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x34fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_EXCEPTION_7 =
{
	1,
	{
		{ dump_RDD_TX_EXCEPTION_ENTRY, set_RDD_TX_EXCEPTION_ENTRY, 0x353e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x353f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_7 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x3540 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_FIRST_QUEUE_MAPPING_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x357e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_7 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x3580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_DCL_MULTIPLE_CNTR_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TASK_IDX_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_DQM_NOT_EMPTY_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_7 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x35f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_7 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x35f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_7 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x35fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x35fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x35ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_QUEUE_TABLE_7 =
{
	8,
	{
		{ dump_RDD_BBH_QUEUE_DESCRIPTOR, set_RDD_BBH_QUEUE_DESCRIPTOR, 0x3600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3670 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_BUFFER_CONG_MGT_CFG_7 =
{
	48,
	{
		{ dump_RDD_BUFFER_CONG_MGT, set_RDD_BUFFER_CONG_MGT, 0x3680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_DISPATCHER_CREDIT_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x36b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x36bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CORE_IDX_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x36bd },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x36be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_7 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x36bf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_7 =
{
	40,
	{
		{ dump_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, set_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, 0x36c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_7 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x3710 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x371c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_7 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x3720 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT ETH_TM_ENABLED_QUEUES_TABLE_7 =
{
	34,
	{
		{ dump_RDD_ENABLED_QUEUES_ENTRY, set_RDD_ENABLED_QUEUES_ENTRY, 0x3740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_7 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x3768 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3770 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_DCL_DATA_BASE_7 =
{
	32,
	{
		{ dump_RDD_DCL_DATA, set_RDD_DCL_DATA, 0x3780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_7 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x37a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_7 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x37b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_TABLE_7 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x37c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_7 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x37e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_7 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_7 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x38c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_7 =
{
	8,
	{
		{ dump_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, set_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, 0x3900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_ABS_COUNTER_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6813
static DUMP_RUNNERREG_STRUCT DS_TM_1_BBH_TX_ABS_COUNTER_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x39c0 },
		{ 0, 0 },
	}
};
#endif

TABLE_STRUCT RUNNER_TABLES[NUMBER_OF_TABLES] =
{
#if defined BCM6813
	{ "SQ_TM_PD_FIFO_TABLE", 1, CORE_0_INDEX, &SQ_TM_PD_FIFO_TABLE, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "SHARED_DEBUG_BUFFER", 1, CORE_0_INDEX, &SHARED_DEBUG_BUFFER, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_FLOW_TABLE", 1, CORE_0_INDEX, &RX_FLOW_TABLE, 202, 1, 1 },
#endif
#if defined BCM6813
	{ "AQM_SQ_BITMAP", 1, CORE_0_INDEX, &AQM_SQ_BITMAP, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "NULL_BUFFER", 1, CORE_0_INDEX, &NULL_BUFFER, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE", 1, CORE_0_INDEX, &SQ_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_0_INDEX, &CPU_REASON_TO_METER_TABLE, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING0_STACK", 1, CORE_0_INDEX, &PROCESSING0_STACK, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_RATE_LIMITER_PROFILE_TABLE", 1, CORE_0_INDEX, &SQ_TM_RATE_LIMITER_PROFILE_TABLE, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING1_STACK", 1, CORE_0_INDEX, &PROCESSING1_STACK, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "SERVICE_QUEUES_STACK", 1, CORE_0_INDEX, &SERVICE_QUEUES_STACK, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING2_STACK", 1, CORE_0_INDEX, &PROCESSING2_STACK, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_DCL_IMG", 1, CORE_0_INDEX, &SQ_TM_DCL_IMG, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING3_STACK", 1, CORE_0_INDEX, &PROCESSING3_STACK, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER", 1, CORE_0_INDEX, &GENERAL_TIMER, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_0_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING4_STACK", 1, CORE_0_INDEX, &PROCESSING4_STACK, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_CFG_TABLE", 1, CORE_0_INDEX, &VPORT_CFG_TABLE, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "MUTEX_TABLE", 1, CORE_0_INDEX, &MUTEX_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING5_STACK", 1, CORE_0_INDEX, &PROCESSING5_STACK, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER_STACK", 1, CORE_0_INDEX, &GENERAL_TIMER_STACK, 72, 1, 1 },
#endif
#if defined BCM6813
	{ "SYSTEM_CONFIGURATION", 1, CORE_0_INDEX, &SYSTEM_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_RATE_LIMITER_BUDGET_VALID", 1, CORE_0_INDEX, &SQ_TM_RATE_LIMITER_BUDGET_VALID, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_0_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING6_STACK", 1, CORE_0_INDEX, &PROCESSING6_STACK, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_AQM_QUEUE_TABLE", 1, CORE_0_INDEX, &SQ_TM_AQM_QUEUE_TABLE, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING7_STACK", 1, CORE_0_INDEX, &PROCESSING7_STACK, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_0_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "AQM_SQ_TABLE", 1, CORE_0_INDEX, &AQM_SQ_TABLE, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_SCHEDULING_QUEUE_TABLE", 1, CORE_0_INDEX, &SQ_TM_SCHEDULING_QUEUE_TABLE, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFFER_CONG_SCRATCHPAD", 1, CORE_0_INDEX, &BUFFER_CONG_SCRATCHPAD, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_TABLE", 1, CORE_0_INDEX, &RX_MIRRORING_TABLE, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "AQM_NUM_QUEUES", 1, CORE_0_INDEX, &AQM_NUM_QUEUES, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_0_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "DOS_DROP_REASONS_CFG", 1, CORE_0_INDEX, &DOS_DROP_REASONS_CFG, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE", 1, CORE_0_INDEX, &SQ_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE", 1, CORE_0_INDEX, &SQ_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_0_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_0_INDEX, &LOOPBACK_QUEUE_TABLE, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_0_INDEX, &GENERAL_TIMER_ACTION_VEC, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "POLICER_PARAMS_TABLE", 1, CORE_0_INDEX, &POLICER_PARAMS_TABLE, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_TX_QUEUE_DROP_TABLE", 1, CORE_0_INDEX, &SQ_TM_TX_QUEUE_DROP_TABLE, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_STATUS_TABLE", 1, CORE_0_INDEX, &BUFMNG_STATUS_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_CFG_EX_TABLE", 1, CORE_0_INDEX, &VPORT_CFG_EX_TABLE, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_FIRST_QUEUE_MAPPING", 1, CORE_0_INDEX, &SQ_TM_FIRST_QUEUE_MAPPING, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_0_INDEX, &INGRESS_FILTER_PROFILE_TABLE, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "PADDING_ZERO_BUFFER", 1, CORE_0_INDEX, &PADDING_ZERO_BUFFER, 7, 1, 1 },
#endif
#if defined BCM6813
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_0_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFFER_CONG_DQM_NOT_EMPTY", 1, CORE_0_INDEX, &BUFFER_CONG_DQM_NOT_EMPTY, 13, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_0_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_CFG_TABLE", 1, CORE_0_INDEX, &SCORE_CFG_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_BUFFER_CONG_MGT_CFG", 1, CORE_0_INDEX, &SQ_BUFFER_CONG_MGT_CFG, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SERVICE_QUEUES_SCRATCHPAD", 1, CORE_0_INDEX, &SERVICE_QUEUES_SCRATCHPAD, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_ENABLED_QUEUES_TABLE", 1, CORE_0_INDEX, &SQ_TM_ENABLED_QUEUES_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_0_INDEX, &LOOPBACK_WAN_FLOW_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_ID_TABLE", 1, CORE_0_INDEX, &CORE_ID_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_0_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_SCHEDULER_POOL", 1, CORE_0_INDEX, &SQ_TM_SCHEDULER_POOL, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_0_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_0_INDEX, &INGRESS_FILTER_L2_REASON_TABLE, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_UPDATE_FIFO_TABLE", 1, CORE_0_INDEX, &SQ_TM_UPDATE_FIFO_TABLE, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_BUFMNG_STATUS_TABLE", 1, CORE_0_INDEX, &SQ_TM_BUFMNG_STATUS_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_DCL_DATA_BASE", 1, CORE_0_INDEX, &SQ_TM_DCL_DATA_BASE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_FW_FLUSH_TABLE", 1, CORE_0_INDEX, &SQ_TM_FW_FLUSH_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_0_INDEX, &FPI_MODE_TO_NATC_TABLE, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_0_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "PRINTR_CNTR", 1, CORE_0_INDEX, &PRINTR_CNTR, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_SCHEDULER_TABLE", 1, CORE_0_INDEX, &SQ_TM_SCHEDULER_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_0_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_UPDATE_FIFO_START_INDEX", 1, CORE_0_INDEX, &SQ_TM_UPDATE_FIFO_START_INDEX, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_0_INDEX, &CPU_METER_TO_POLICER_TABLE, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RADIO_CFG", 1, CORE_0_INDEX, &DHD_RADIO_CFG, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "TASK_IDX", 1, CORE_0_INDEX, &TASK_IDX, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_0_INDEX, &RX_MIRRORING_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_0_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_DISABLE", 1, CORE_0_INDEX, &CSO_DISABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_HW_CFG", 1, CORE_0_INDEX, &DHD_HW_CFG, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_0_INDEX, &TX_MIRRORING_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPI_CFG_TABLE", 1, CORE_0_INDEX, &FPI_CFG_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_IDX", 1, CORE_0_INDEX, &CORE_IDX, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_0_INDEX, &DEBUG_PRINT_CORE_LOCK, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_0_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SRAM_DUMMY_STORE", 1, CORE_0_INDEX, &SRAM_DUMMY_STORE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_PI2_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_0_INDEX, &SQ_TM_PI2_PROBABILITY_CALC_DESCRIPTOR, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_AQM_QUEUE_TIMER_TABLE", 1, CORE_0_INDEX, &SQ_TM_AQM_QUEUE_TIMER_TABLE, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_0_INDEX, &TCAM_TABLE_CFG_TABLE, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_0_INDEX, &BITS_CALC_MASKS_TABLE, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "RSS_INDIRECTION_TABLE", 1, CORE_0_INDEX, &RSS_INDIRECTION_TABLE, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_GLOBAL_CFG", 1, CORE_0_INDEX, &FPM_GLOBAL_CFG, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_SECONDARY_SCHEDULER_TABLE", 1, CORE_0_INDEX, &SQ_TM_SECONDARY_SCHEDULER_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SQ_TM_DISPATCHER_CREDIT_TABLE", 1, CORE_0_INDEX, &SQ_TM_DISPATCHER_CREDIT_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SERVICE_QUEUES_AQM_TIMER_DISPATCHER_CREDIT_TABLE", 1, CORE_0_INDEX, &SERVICE_QUEUES_AQM_TIMER_DISPATCHER_CREDIT_TABLE, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_0_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_FPM_THRESHOLDS", 1, CORE_0_INDEX, &DHD_FPM_THRESHOLDS, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "TCAM_GENERIC_FIELDS", 1, CORE_0_INDEX, &TCAM_GENERIC_FIELDS, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_TABLE", 1, CORE_0_INDEX, &DEBUG_PRINT_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "GDX_PARAMS_TABLE", 1, CORE_0_INDEX, &GDX_PARAMS_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_0_INDEX, &FW_ERROR_VECTOR_TABLE, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_COMPLETE_COMMON_RADIO_DATA", 1, CORE_1_INDEX, &DHD_COMPLETE_COMMON_RADIO_DATA_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_1_INDEX, &CPU_REASON_TO_METER_TABLE_1, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "CRYPTO_SESSION_PARAMS_TABLE", 1, CORE_1_INDEX, &CRYPTO_SESSION_PARAMS_TABLE_1, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_1_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_1, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_1_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_1, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "SHARED_DEBUG_BUFFER", 1, CORE_1_INDEX, &SHARED_DEBUG_BUFFER_1, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_FLOW_TABLE", 1, CORE_1_INDEX, &RX_FLOW_TABLE_1, 202, 1, 1 },
#endif
#if defined BCM6813
	{ "MUTEX_TABLE", 1, CORE_1_INDEX, &MUTEX_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "NULL_BUFFER", 1, CORE_1_INDEX, &NULL_BUFFER_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_1_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_1, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_TX_COMPLETE_0_STACK", 1, CORE_1_INDEX, &DHD_TX_COMPLETE_0_STACK_1, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING0_STACK", 1, CORE_1_INDEX, &PROCESSING0_STACK_1, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER", 1, CORE_1_INDEX, &GENERAL_TIMER_1, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING1_STACK", 1, CORE_1_INDEX, &PROCESSING1_STACK_1, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_CFG_TABLE", 1, CORE_1_INDEX, &VPORT_CFG_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_1_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_1_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_1, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING2_STACK", 1, CORE_1_INDEX, &PROCESSING2_STACK_1, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RX_COMPLETE_0_STACK", 1, CORE_1_INDEX, &DHD_RX_COMPLETE_0_STACK_1, 112, 1, 1 },
#endif
#if defined BCM6813
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_1_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING3_STACK", 1, CORE_1_INDEX, &PROCESSING3_STACK_1, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RX_COMPLETE_1_STACK", 1, CORE_1_INDEX, &DHD_RX_COMPLETE_1_STACK_1, 112, 1, 1 },
#endif
#if defined BCM6813
	{ "RSS_INDIRECTION_TABLE", 1, CORE_1_INDEX, &RSS_INDIRECTION_TABLE_1, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING4_STACK", 1, CORE_1_INDEX, &PROCESSING4_STACK_1, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RX_COMPLETE_2_STACK", 1, CORE_1_INDEX, &DHD_RX_COMPLETE_2_STACK_1, 112, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_1_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_1_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING5_STACK", 1, CORE_1_INDEX, &PROCESSING5_STACK_1, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER_STACK", 1, CORE_1_INDEX, &GENERAL_TIMER_STACK_1, 72, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_1_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_FPM_THRESHOLDS", 1, CORE_1_INDEX, &DHD_FPM_THRESHOLDS_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_1_INDEX, &FPI_MODE_TO_NATC_TABLE_1, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_STATUS_TABLE", 1, CORE_1_INDEX, &BUFMNG_STATUS_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING6_STACK", 1, CORE_1_INDEX, &PROCESSING6_STACK_1, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "SPU_REQUEST_PD_FIFO_TABLE", 1, CORE_1_INDEX, &SPU_REQUEST_PD_FIFO_TABLE_1, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_TX_COMPLETE_1_STACK", 1, CORE_1_INDEX, &DHD_TX_COMPLETE_1_STACK_1, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING7_STACK", 1, CORE_1_INDEX, &PROCESSING7_STACK_1, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_TX_COMPLETE_2_STACK", 1, CORE_1_INDEX, &DHD_TX_COMPLETE_2_STACK_1, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "SPU_REQUEST_STACK", 1, CORE_1_INDEX, &SPU_REQUEST_STACK_1, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "POLICER_PARAMS_TABLE", 1, CORE_1_INDEX, &POLICER_PARAMS_TABLE_1, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RADIO_CFG", 1, CORE_1_INDEX, &DHD_RADIO_CFG_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "SYSTEM_CONFIGURATION", 1, CORE_1_INDEX, &SYSTEM_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SPU_FPI_TUNNEL_TABLE", 1, CORE_1_INDEX, &SPU_FPI_TUNNEL_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_1_INDEX, &INGRESS_FILTER_PROFILE_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "SPU_REQUEST_PREPEND", 1, CORE_1_INDEX, &SPU_REQUEST_PREPEND_1, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "CRYPTO_REQUEST_SESSION_STATS_SCRATCH", 1, CORE_1_INDEX, &CRYPTO_REQUEST_SESSION_STATS_SCRATCH_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_TABLE", 1, CORE_1_INDEX, &RX_MIRRORING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "AQM_NUM_QUEUES", 1, CORE_1_INDEX, &AQM_NUM_QUEUES_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_1_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "DOS_DROP_REASONS_CFG", 1, CORE_1_INDEX, &DOS_DROP_REASONS_CFG_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_1_INDEX, &LOOPBACK_QUEUE_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_1_INDEX, &GENERAL_TIMER_ACTION_VEC_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_CFG_EX_TABLE", 1, CORE_1_INDEX, &VPORT_CFG_EX_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_1_INDEX, &LOOPBACK_WAN_FLOW_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_ID_TABLE", 1, CORE_1_INDEX, &CORE_ID_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PADDING_ZERO_BUFFER", 1, CORE_1_INDEX, &PADDING_ZERO_BUFFER_1, 7, 1, 1 },
#endif
#if defined BCM6813
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_1_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_1, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_TX_COMPLETE_FLOW_RING_BUFFER", 1, CORE_1_INDEX, &DHD_TX_COMPLETE_FLOW_RING_BUFFER_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_DOORBELL_TX_COMPLETE_VALUE", 1, CORE_1_INDEX, &DHD_DOORBELL_TX_COMPLETE_VALUE_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_1_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_PCAP_TX_RING_DESCRIPTOR_TABLE", 1, CORE_1_INDEX, &DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_DOORBELL_RX_COMPLETE_VALUE", 1, CORE_1_INDEX, &DHD_DOORBELL_RX_COMPLETE_VALUE_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "TASK_IDX", 1, CORE_1_INDEX, &TASK_IDX_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE", 1, CORE_1_INDEX, &DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_1, 12, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_DOORBELL_RX_POST_VALUE", 1, CORE_1_INDEX, &DHD_DOORBELL_RX_POST_VALUE_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_1_INDEX, &RX_MIRRORING_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_PCAP_RX_RING_DESCRIPTOR_TABLE", 1, CORE_1_INDEX, &DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_CPU_INT_ID", 1, CORE_1_INDEX, &DHD_CPU_INT_ID_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_1_INDEX, &TX_MIRRORING_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE", 1, CORE_1_INDEX, &DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_1, 12, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_PCAP_CFG", 1, CORE_1_INDEX, &DHD_PCAP_CFG_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "FPI_CFG_TABLE", 1, CORE_1_INDEX, &FPI_CFG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PRINTR_CNTR", 1, CORE_1_INDEX, &PRINTR_CNTR_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_DISABLE", 1, CORE_1_INDEX, &CSO_DISABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_1_INDEX, &DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "TCAM_GENERIC_FIELDS", 1, CORE_1_INDEX, &TCAM_GENERIC_FIELDS_1, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "SPU_OFFLOAD_PARAMS_TABLE", 1, CORE_1_INDEX, &SPU_OFFLOAD_PARAMS_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_TABLE", 1, CORE_1_INDEX, &DEBUG_PRINT_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RX_POST_FLOW_RING_BUFFER", 1, CORE_1_INDEX, &DHD_RX_POST_FLOW_RING_BUFFER_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "SPU_OFFLOAD_SCRATCHPAD", 1, CORE_1_INDEX, &SPU_OFFLOAD_SCRATCHPAD_1, 9, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_CFG_TABLE", 1, CORE_1_INDEX, &SCORE_CFG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SPU_REQUEST_UPDATE_FIFO_TABLE", 1, CORE_1_INDEX, &SPU_REQUEST_UPDATE_FIFO_TABLE_1, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_HW_CFG", 1, CORE_1_INDEX, &DHD_HW_CFG_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_IDX", 1, CORE_1_INDEX, &CORE_IDX_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_1_INDEX, &DEBUG_PRINT_CORE_LOCK_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_1_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SRAM_DUMMY_STORE", 1, CORE_1_INDEX, &SRAM_DUMMY_STORE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_1_INDEX, &DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_1_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_GLOBAL_CFG", 1, CORE_1_INDEX, &FPM_GLOBAL_CFG_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_1_INDEX, &CPU_METER_TO_POLICER_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "GDX_PARAMS_TABLE", 1, CORE_1_INDEX, &GDX_PARAMS_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RX_POST_RING_SIZE", 1, CORE_1_INDEX, &DHD_RX_POST_RING_SIZE_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RX_COMPLETE_RING_SIZE", 1, CORE_1_INDEX, &DHD_RX_COMPLETE_RING_SIZE_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_1_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_TX_COMPLETE_RING_SIZE", 1, CORE_1_INDEX, &DHD_TX_COMPLETE_RING_SIZE_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_1_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_1_INDEX, &TCAM_TABLE_CFG_TABLE_1, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_FPM_REPLY", 1, CORE_1_INDEX, &DHD_FPM_REPLY_1, 24, 1, 1 },
#endif
#if defined BCM6813
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_1_INDEX, &FW_ERROR_VECTOR_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_1_INDEX, &BITS_CALC_MASKS_TABLE_1, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RX_COMPLETE_FLOW_RING_BUFFER", 1, CORE_1_INDEX, &DHD_RX_COMPLETE_FLOW_RING_BUFFER_1, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_TX_SCRATCHPAD", 1, CORE_2_INDEX, &CPU_TX_SCRATCHPAD_2, 416, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_2_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_2_INDEX, &CPU_REASON_TO_METER_TABLE_2, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_FLOW_TABLE", 1, CORE_2_INDEX, &RX_FLOW_TABLE_2, 202, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_INT_INTERRUPT_SCRATCH", 1, CORE_2_INDEX, &CPU_INT_INTERRUPT_SCRATCH_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "NULL_BUFFER", 1, CORE_2_INDEX, &NULL_BUFFER_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PON_TX_FLOW_ENABLE_TABLE", 1, CORE_2_INDEX, &PON_TX_FLOW_ENABLE_TABLE_2, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_2_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_2, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_2_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_2, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "SHARED_DEBUG_BUFFER", 1, CORE_2_INDEX, &SHARED_DEBUG_BUFFER_2, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING0_STACK", 1, CORE_2_INDEX, &PROCESSING0_STACK_2, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER", 1, CORE_2_INDEX, &GENERAL_TIMER_2, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING1_STACK", 1, CORE_2_INDEX, &PROCESSING1_STACK_2, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_CFG_TABLE", 1, CORE_2_INDEX, &VPORT_CFG_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "MUTEX_TABLE", 1, CORE_2_INDEX, &MUTEX_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING2_STACK", 1, CORE_2_INDEX, &PROCESSING2_STACK_2, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "SG_DESC_TABLE", 1, CORE_2_INDEX, &SG_DESC_TABLE_2, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_2_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_2, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING3_STACK", 1, CORE_2_INDEX, &PROCESSING3_STACK_2, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER_STACK", 1, CORE_2_INDEX, &GENERAL_TIMER_STACK_2, 72, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TX_FLOW_ENABLE_TABLE", 1, CORE_2_INDEX, &VPORT_TX_FLOW_ENABLE_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RECYCLE_INTERRUPT_COALESCING_TABLE", 1, CORE_2_INDEX, &CPU_RECYCLE_INTERRUPT_COALESCING_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_STATUS_TABLE", 1, CORE_2_INDEX, &BUFMNG_STATUS_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING4_STACK", 1, CORE_2_INDEX, &PROCESSING4_STACK_2, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_TABLE", 1, CORE_2_INDEX, &RX_MIRRORING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "AQM_NUM_QUEUES", 1, CORE_2_INDEX, &AQM_NUM_QUEUES_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_2_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "DOS_DROP_REASONS_CFG", 1, CORE_2_INDEX, &DOS_DROP_REASONS_CFG_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING5_STACK", 1, CORE_2_INDEX, &PROCESSING5_STACK_2, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_2_INDEX, &LOOPBACK_QUEUE_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_2_INDEX, &GENERAL_TIMER_ACTION_VEC_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_CFG_EX_TABLE", 1, CORE_2_INDEX, &VPORT_CFG_EX_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_2_INDEX, &LOOPBACK_WAN_FLOW_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_ID_TABLE", 1, CORE_2_INDEX, &CORE_ID_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING6_STACK", 1, CORE_2_INDEX, &PROCESSING6_STACK_2, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "PADDING_ZERO_BUFFER", 1, CORE_2_INDEX, &PADDING_ZERO_BUFFER_2, 7, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_2_INDEX, &CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RECYCLE_STACK", 1, CORE_2_INDEX, &CPU_RECYCLE_STACK_2, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RADIO_CFG", 1, CORE_2_INDEX, &DHD_RADIO_CFG_2, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_2_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING7_STACK", 1, CORE_2_INDEX, &PROCESSING7_STACK_2, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_2_INDEX, &CPU_METER_TO_POLICER_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_HW_CFG", 1, CORE_2_INDEX, &DHD_HW_CFG_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_2_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SYSTEM_CONFIGURATION", 1, CORE_2_INDEX, &SYSTEM_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_2_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "PRINTR_CNTR", 1, CORE_2_INDEX, &PRINTR_CNTR_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_TX_RING_DESCRIPTOR_TABLE", 1, CORE_2_INDEX, &CPU_TX_RING_DESCRIPTOR_TABLE_2, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "QM_QUEUE_TO_TX_FLOW_TABLE_PTR_TABLE", 1, CORE_2_INDEX, &QM_QUEUE_TO_TX_FLOW_TABLE_PTR_TABLE_2, 160, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_2_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_DISABLE", 1, CORE_2_INDEX, &CSO_DISABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_2_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "RSS_INDIRECTION_TABLE", 1, CORE_2_INDEX, &RSS_INDIRECTION_TABLE_2, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "RING_CPU_TX_DESCRIPTOR_DATA_TABLE", 1, CORE_2_INDEX, &RING_CPU_TX_DESCRIPTOR_DATA_TABLE_2, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_GLOBAL_CFG", 1, CORE_2_INDEX, &FPM_GLOBAL_CFG_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_2_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "QUEUE_THRESHOLD_VECTOR", 1, CORE_2_INDEX, &QUEUE_THRESHOLD_VECTOR_2, 5, 1, 1 },
#endif
#if defined BCM6813
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_2_INDEX, &FPI_MODE_TO_NATC_TABLE_2, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_2_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_2, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE", 1, CORE_2_INDEX, &CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_2, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_2_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE", 1, CORE_2_INDEX, &CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_2, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "TASK_IDX", 1, CORE_2_INDEX, &TASK_IDX_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_TX_0_STACK", 1, CORE_2_INDEX, &CPU_TX_0_STACK_2, 320, 1, 1 },
#endif
#if defined BCM6813
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_2_INDEX, &BITS_CALC_MASKS_TABLE_2, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_2_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_2_INDEX, &RX_MIRRORING_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_FPM_THRESHOLDS", 1, CORE_2_INDEX, &DHD_FPM_THRESHOLDS_2, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_2_INDEX, &TX_MIRRORING_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TCAM_GENERIC_FIELDS", 1, CORE_2_INDEX, &TCAM_GENERIC_FIELDS_2, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_TX_SYNC_FIFO_TABLE", 1, CORE_2_INDEX, &CPU_TX_SYNC_FIFO_TABLE_2, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_2_INDEX, &CPU_RECYCLE_RING_DESCRIPTOR_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE", 1, CORE_2_INDEX, &CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE_2, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RECYCLE_INTERRUPT_SCRATCH", 1, CORE_2_INDEX, &CPU_RECYCLE_INTERRUPT_SCRATCH_2, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_CFG_TABLE", 1, CORE_2_INDEX, &SCORE_CFG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_TABLE", 1, CORE_2_INDEX, &DEBUG_PRINT_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "GDX_PARAMS_TABLE", 1, CORE_2_INDEX, &GDX_PARAMS_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPI_CFG_TABLE", 1, CORE_2_INDEX, &FPI_CFG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_IDX", 1, CORE_2_INDEX, &CORE_IDX_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_2_INDEX, &DEBUG_PRINT_CORE_LOCK_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE", 1, CORE_2_INDEX, &CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_TX_RING_INDICES_VALUES_TABLE", 1, CORE_2_INDEX, &CPU_TX_RING_INDICES_VALUES_TABLE_2, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_2_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RECYCLE_SHADOW_RD_IDX", 1, CORE_2_INDEX, &CPU_RECYCLE_SHADOW_RD_IDX_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_2_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SRAM_DUMMY_STORE", 1, CORE_2_INDEX, &SRAM_DUMMY_STORE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_TX_1_STACK", 1, CORE_2_INDEX, &CPU_TX_1_STACK_2, 320, 1, 1 },
#endif
#if defined BCM6813
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_2_INDEX, &FW_ERROR_VECTOR_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RECYCLE_SHADOW_WR_IDX", 1, CORE_2_INDEX, &CPU_RECYCLE_SHADOW_WR_IDX_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RECYCLE_NEXT_PTR_TABLE", 1, CORE_2_INDEX, &CPU_RECYCLE_NEXT_PTR_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_2_INDEX, &TCAM_TABLE_CFG_TABLE_2, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RECYCLE_SRAM_PD_FIFO", 1, CORE_2_INDEX, &CPU_RECYCLE_SRAM_PD_FIFO_2, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "POLICER_PARAMS_TABLE", 1, CORE_2_INDEX, &POLICER_PARAMS_TABLE_2, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_2_INDEX, &INGRESS_FILTER_PROFILE_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "SG_CONTEXT_TABLE", 1, CORE_2_INDEX, &SG_CONTEXT_TABLE_2, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "SHARED_DEBUG_BUFFER", 1, CORE_3_INDEX, &SHARED_DEBUG_BUFFER_3, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_FLOW_TABLE", 1, CORE_3_INDEX, &RX_FLOW_TABLE_3, 202, 1, 1 },
#endif
#if defined BCM6813
	{ "MUTEX_TABLE", 1, CORE_3_INDEX, &MUTEX_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "NULL_BUFFER", 1, CORE_3_INDEX, &NULL_BUFFER_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IPV4_HOST_ADDRESS_TABLE", 1, CORE_3_INDEX, &IPV4_HOST_ADDRESS_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_3_INDEX, &CPU_REASON_TO_METER_TABLE_3, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_SCRATCHPAD", 1, CORE_3_INDEX, &CPU_RX_SCRATCHPAD_3, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING0_STACK", 1, CORE_3_INDEX, &PROCESSING0_STACK_3, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RXQ_SCRATCH_TABLE", 1, CORE_3_INDEX, &CPU_RXQ_SCRATCH_TABLE_3, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING1_STACK", 1, CORE_3_INDEX, &PROCESSING1_STACK_3, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER", 1, CORE_3_INDEX, &GENERAL_TIMER_3, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING_MCAST_2_TASKS_PACKET_BUFFER", 1, CORE_3_INDEX, &PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_3, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING_6_TASKS_PACKET_BUFFER", 1, CORE_3_INDEX, &PROCESSING_6_TASKS_PACKET_BUFFER_3, 6, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING2_STACK", 1, CORE_3_INDEX, &PROCESSING2_STACK_3, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_CSO_STACK", 1, CORE_3_INDEX, &CPU_RX_CSO_STACK_3, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING3_STACK", 1, CORE_3_INDEX, &PROCESSING3_STACK_3, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_CFG_TABLE", 1, CORE_3_INDEX, &VPORT_CFG_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_3_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING4_STACK", 1, CORE_3_INDEX, &PROCESSING4_STACK_3, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER_STACK", 1, CORE_3_INDEX, &GENERAL_TIMER_STACK_3, 72, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_3_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_AUX_INT_SCRATCHPAD", 1, CORE_3_INDEX, &CPU_RX_AUX_INT_SCRATCHPAD_3, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_3_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_3, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING5_STACK", 1, CORE_3_INDEX, &PROCESSING5_STACK_3, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "REPROCESSING_MCAST_PD_FIFO_TABLE", 1, CORE_3_INDEX, &REPROCESSING_MCAST_PD_FIFO_TABLE_3, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_3_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_3, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "MULTICAST0_STACK", 1, CORE_3_INDEX, &MULTICAST0_STACK_3, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "IPV6_HOST_ADDRESS_CRC_TABLE", 1, CORE_3_INDEX, &IPV6_HOST_ADDRESS_CRC_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_TABLE", 1, CORE_3_INDEX, &RX_MIRRORING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "AQM_NUM_QUEUES", 1, CORE_3_INDEX, &AQM_NUM_QUEUES_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "MULTICAST1_STACK", 1, CORE_3_INDEX, &MULTICAST1_STACK_3, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_3_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "DOS_DROP_REASONS_CFG", 1, CORE_3_INDEX, &DOS_DROP_REASONS_CFG_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_3_INDEX, &LOOPBACK_QUEUE_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_3_INDEX, &GENERAL_TIMER_ACTION_VEC_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_XPM_PD_FIFO_TABLE", 1, CORE_3_INDEX, &CPU_RX_XPM_PD_FIFO_TABLE_3, 12, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_CFG_EX_TABLE", 1, CORE_3_INDEX, &VPORT_CFG_EX_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "MCAST_MAX_REPLICATION_FLAG_TABLE", 1, CORE_3_INDEX, &MCAST_MAX_REPLICATION_FLAG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RING_INTERRUPT_COUNTER_TABLE", 1, CORE_3_INDEX, &CPU_RING_INTERRUPT_COUNTER_TABLE_3, 24, 1, 1 },
#endif
#if defined BCM6813
	{ "PADDING_ZERO_BUFFER", 1, CORE_3_INDEX, &PADDING_ZERO_BUFFER_3, 7, 1, 1 },
#endif
#if defined BCM6813
	{ "SYSTEM_CONFIGURATION", 1, CORE_3_INDEX, &SYSTEM_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_3_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_DESCRIPTOR_TABLE", 1, CORE_3_INDEX, &BUFMNG_DESCRIPTOR_TABLE_3, 20, 1, 1 },
#endif
#if defined BCM6813
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_3_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_3, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_LOCAL_SCRATCH", 1, CORE_3_INDEX, &CPU_RX_LOCAL_SCRATCH_3, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_CONTEXT_TABLE", 1, CORE_3_INDEX, &CSO_CONTEXT_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TC_TO_CPU_RXQ", 1, CORE_3_INDEX, &TC_TO_CPU_RXQ_3, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_STACK", 1, CORE_3_INDEX, &CPU_RX_STACK_3, 176, 1, 1 },
#endif
#if defined BCM6813
	{ "EXC_TC_TO_CPU_RXQ", 1, CORE_3_INDEX, &EXC_TC_TO_CPU_RXQ_3, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "POLICER_PARAMS_TABLE", 1, CORE_3_INDEX, &POLICER_PARAMS_TABLE_3, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_STATUS_TABLE", 1, CORE_3_INDEX, &BUFMNG_STATUS_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_XPM_UPDATE_FIFO_TABLE", 1, CORE_3_INDEX, &CPU_RX_XPM_UPDATE_FIFO_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "REPROCESSING_MCAST_STACK", 1, CORE_3_INDEX, &REPROCESSING_MCAST_STACK_3, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_CSO_PD_FIFO_TABLE", 1, CORE_3_INDEX, &CPU_RX_CSO_PD_FIFO_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_CSO_UPDATE_FIFO_TABLE", 1, CORE_3_INDEX, &CPU_RX_CSO_UPDATE_FIFO_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RADIO_CFG", 1, CORE_3_INDEX, &DHD_RADIO_CFG_3, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_CFG_TABLE", 1, CORE_3_INDEX, &SCORE_CFG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "REPROCESSING_MCAST_UPDATE_FIFO_TABLE", 1, CORE_3_INDEX, &REPROCESSING_MCAST_UPDATE_FIFO_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_HW_CFG", 1, CORE_3_INDEX, &DHD_HW_CFG_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_3_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "RNR_WR_TEST_ADDR", 1, CORE_3_INDEX, &RNR_WR_TEST_ADDR_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_3_INDEX, &INGRESS_FILTER_PROFILE_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_TO_TC", 1, CORE_3_INDEX, &CPU_REASON_TO_TC_3, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RXQ_DATA_BUF_TYPE_TABLE", 1, CORE_3_INDEX, &CPU_RXQ_DATA_BUF_TYPE_TABLE_3, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_3_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "RSS_INDIRECTION_TABLE", 1, CORE_3_INDEX, &RSS_INDIRECTION_TABLE_3, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RING_DESCRIPTORS_TABLE", 1, CORE_3_INDEX, &CPU_RING_DESCRIPTORS_TABLE_3, 30, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_GLOBAL_CFG", 1, CORE_3_INDEX, &FPM_GLOBAL_CFG_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_3_INDEX, &FPI_MODE_TO_NATC_TABLE_3, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_3_INDEX, &CPU_METER_TO_POLICER_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "BCM_SPDSVC_STREAM_RX_TS_TABLE", 1, CORE_3_INDEX, &BCM_SPDSVC_STREAM_RX_TS_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_3_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_CSO_DISPATCHER_CREDIT_TABLE", 1, CORE_3_INDEX, &CPU_RX_CSO_DISPATCHER_CREDIT_TABLE_3, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "RNR_WR_TEST_FROM", 1, CORE_3_INDEX, &RNR_WR_TEST_FROM_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_3_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_3_INDEX, &LOOPBACK_WAN_FLOW_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "REPROCESSING_MCAST_DISPATCHER_CREDIT_TABLE", 1, CORE_3_INDEX, &REPROCESSING_MCAST_DISPATCHER_CREDIT_TABLE_3, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "RNR_WR_TEST_TO", 1, CORE_3_INDEX, &RNR_WR_TEST_TO_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_3_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_INTERRUPT_SCRATCH", 1, CORE_3_INDEX, &CPU_RX_INTERRUPT_SCRATCH_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_3_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_ID_TABLE", 1, CORE_3_INDEX, &CORE_ID_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_FPM_THRESHOLDS", 1, CORE_3_INDEX, &DHD_FPM_THRESHOLDS_3, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "TASK_IDX", 1, CORE_3_INDEX, &TASK_IDX_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TCAM_GENERIC_FIELDS", 1, CORE_3_INDEX, &TCAM_GENERIC_FIELDS_3, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_3_INDEX, &BITS_CALC_MASKS_TABLE_3, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_INTERRUPT_COALESCING_TABLE", 1, CORE_3_INDEX, &CPU_INTERRUPT_COALESCING_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_TABLE", 1, CORE_3_INDEX, &DEBUG_PRINT_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "GDX_PARAMS_TABLE", 1, CORE_3_INDEX, &GDX_PARAMS_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_3_INDEX, &RX_MIRRORING_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_CPU_OBJ", 1, CORE_3_INDEX, &VPORT_TO_CPU_OBJ_3, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "PRINTR_CNTR", 1, CORE_3_INDEX, &PRINTR_CNTR_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_3_INDEX, &FW_ERROR_VECTOR_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_3_INDEX, &TX_MIRRORING_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_3_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_TELEMETRY_BUFFER_LOCATION", 1, CORE_3_INDEX, &CPU_RX_TELEMETRY_BUFFER_LOCATION_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_DISABLE", 1, CORE_3_INDEX, &CSO_DISABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "RNR_WR_TEST_START", 1, CORE_3_INDEX, &RNR_WR_TEST_START_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPI_CFG_TABLE", 1, CORE_3_INDEX, &FPI_CFG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_IDX", 1, CORE_3_INDEX, &CORE_IDX_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_3_INDEX, &DEBUG_PRINT_CORE_LOCK_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_3_INDEX, &TCAM_TABLE_CFG_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_3_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SRAM_DUMMY_STORE", 1, CORE_3_INDEX, &SRAM_DUMMY_STORE_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "MULTICAST_KEY_MASK", 1, CORE_3_INDEX, &MULTICAST_KEY_MASK_3, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_AUX_INFO_CACHE_TABLE", 1, CORE_4_INDEX, &DHD_AUX_INFO_CACHE_TABLE_4, 48, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_4_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_4_INDEX, &CPU_REASON_TO_METER_TABLE_4, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_FLOW_TABLE", 1, CORE_4_INDEX, &RX_FLOW_TABLE_4, 202, 1, 1 },
#endif
#if defined BCM6813
	{ "MUTEX_TABLE", 1, CORE_4_INDEX, &MUTEX_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "NULL_BUFFER", 1, CORE_4_INDEX, &NULL_BUFFER_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_4_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_4, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_4_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_4, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_FLOW_RING_CACHE_CTX_TABLE", 1, CORE_4_INDEX, &DHD_FLOW_RING_CACHE_CTX_TABLE_4, 48, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_L2_HEADER", 1, CORE_4_INDEX, &DHD_L2_HEADER_4, 192, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_TABLE", 1, CORE_4_INDEX, &RX_MIRRORING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "AQM_NUM_QUEUES", 1, CORE_4_INDEX, &AQM_NUM_QUEUES_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING_7_TASKS_PACKET_BUFFER", 1, CORE_4_INDEX, &PROCESSING_7_TASKS_PACKET_BUFFER_4, 7, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING0_STACK", 1, CORE_4_INDEX, &PROCESSING0_STACK_4, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_FPM_BUFMNG_RELEASE_STACK", 1, CORE_4_INDEX, &CPU_FPM_BUFMNG_RELEASE_STACK_4, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_POST_COMMON_RADIO_DATA", 1, CORE_4_INDEX, &DHD_POST_COMMON_RADIO_DATA_4, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_4_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "DOS_DROP_REASONS_CFG", 1, CORE_4_INDEX, &DOS_DROP_REASONS_CFG_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_CFG_TABLE", 1, CORE_4_INDEX, &VPORT_CFG_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_4_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "POLICER_PARAMS_TABLE", 1, CORE_4_INDEX, &POLICER_PARAMS_TABLE_4, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_STATUS_TABLE", 1, CORE_4_INDEX, &BUFMNG_STATUS_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_4_INDEX, &LOOPBACK_QUEUE_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_4_INDEX, &LOOPBACK_WAN_FLOW_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_ID_TABLE", 1, CORE_4_INDEX, &CORE_ID_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SHARED_DEBUG_BUFFER", 1, CORE_4_INDEX, &SHARED_DEBUG_BUFFER_4, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING1_STACK", 1, CORE_4_INDEX, &PROCESSING1_STACK_4, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "SPU_RESPONSE_STACK", 1, CORE_4_INDEX, &SPU_RESPONSE_STACK_4, 96, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_TIMER_STACK", 1, CORE_4_INDEX, &DHD_TIMER_STACK_4, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING2_STACK", 1, CORE_4_INDEX, &PROCESSING2_STACK_4, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "CRYPTO_RESPONSE_SESSION_STATS_SCRATCH", 1, CORE_4_INDEX, &CRYPTO_RESPONSE_SESSION_STATS_SCRATCH_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING3_STACK", 1, CORE_4_INDEX, &PROCESSING3_STACK_4, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_CFG_EX_TABLE", 1, CORE_4_INDEX, &VPORT_CFG_EX_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "PRINTR_CNTR", 1, CORE_4_INDEX, &PRINTR_CNTR_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_DISABLE", 1, CORE_4_INDEX, &CSO_DISABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PADDING_ZERO_BUFFER", 1, CORE_4_INDEX, &PADDING_ZERO_BUFFER_4, 7, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_4_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING4_STACK", 1, CORE_4_INDEX, &PROCESSING4_STACK_4, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "SPU_RESPONSE_PARAMS_TABLE", 1, CORE_4_INDEX, &SPU_RESPONSE_PARAMS_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SPU_RESPONSE_SCRATCHPAD", 1, CORE_4_INDEX, &SPU_RESPONSE_SCRATCHPAD_4, 9, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING5_STACK", 1, CORE_4_INDEX, &PROCESSING5_STACK_4, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE", 1, CORE_4_INDEX, &DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_4, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_4_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_TX_POST_UPDATE_FIFO_TABLE", 1, CORE_4_INDEX, &DHD_TX_POST_UPDATE_FIFO_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_TX_POST_UPDATE_FIFO_STACK", 1, CORE_4_INDEX, &DHD_TX_POST_UPDATE_FIFO_STACK_4, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING6_STACK", 1, CORE_4_INDEX, &PROCESSING6_STACK_4, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_4_INDEX, &DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_4, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "RSS_INDIRECTION_TABLE", 1, CORE_4_INDEX, &RSS_INDIRECTION_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_4_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_IDX", 1, CORE_4_INDEX, &CORE_IDX_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RADIO_CFG", 1, CORE_4_INDEX, &DHD_RADIO_CFG_4, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "SYSTEM_CONFIGURATION", 1, CORE_4_INDEX, &SYSTEM_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_TX_COALESCE_BUFFER", 1, CORE_4_INDEX, &DHD_TX_COALESCE_BUFFER_4, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_4_INDEX, &CPU_METER_TO_POLICER_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_HW_CFG", 1, CORE_4_INDEX, &DHD_HW_CFG_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_4_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_4_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_4, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_4_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_4_INDEX, &DEBUG_PRINT_CORE_LOCK_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_GLOBAL_CFG", 1, CORE_4_INDEX, &FPM_GLOBAL_CFG_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_4_INDEX, &FPI_MODE_TO_NATC_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_DOORBELL_TX_POST_VALUE", 1, CORE_4_INDEX, &DHD_DOORBELL_TX_POST_VALUE_4, 68, 1, 1 },
#endif
#if defined BCM6813
	{ "SPU_RESPONSE_DISPATCHER_CREDIT_TABLE", 1, CORE_4_INDEX, &SPU_RESPONSE_DISPATCHER_CREDIT_TABLE_4, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_4_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_4_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TASK_IDX", 1, CORE_4_INDEX, &TASK_IDX_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_FPM_THRESHOLDS", 1, CORE_4_INDEX, &DHD_FPM_THRESHOLDS_4, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_4_INDEX, &RX_MIRRORING_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_4_INDEX, &BITS_CALC_MASKS_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_CPU_INT_ID", 1, CORE_4_INDEX, &DHD_CPU_INT_ID_4, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_4_INDEX, &TX_MIRRORING_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_MIRRORING_DISPATCHER_CREDIT_TABLE", 1, CORE_4_INDEX, &DHD_MIRRORING_DISPATCHER_CREDIT_TABLE_4, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "FPI_CFG_TABLE", 1, CORE_4_INDEX, &FPI_CFG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_4_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SRAM_DUMMY_STORE", 1, CORE_4_INDEX, &SRAM_DUMMY_STORE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TCAM_GENERIC_FIELDS", 1, CORE_4_INDEX, &TCAM_GENERIC_FIELDS_4, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_TABLE", 1, CORE_4_INDEX, &DEBUG_PRINT_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_CFG_TABLE", 1, CORE_4_INDEX, &SCORE_CFG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_4_INDEX, &DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "GDX_PARAMS_TABLE", 1, CORE_4_INDEX, &GDX_PARAMS_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_4_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_4_INDEX, &TCAM_TABLE_CFG_TABLE_4, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_4_INDEX, &FW_ERROR_VECTOR_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_RING_BUFMGT_CNT_TABLE", 1, CORE_4_INDEX, &FPM_RING_BUFMGT_CNT_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_TX_POST_PD_FIFO_TABLE", 1, CORE_4_INDEX, &DHD_TX_POST_PD_FIFO_TABLE_4, 12, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_TX_POST_0_STACK", 1, CORE_4_INDEX, &DHD_TX_POST_0_STACK_4, 144, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_TX_POST_1_STACK", 1, CORE_4_INDEX, &DHD_TX_POST_1_STACK_4, 144, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_TX_POST_2_STACK", 1, CORE_4_INDEX, &DHD_TX_POST_2_STACK_4, 144, 1, 1 },
#endif
#if defined BCM6813
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_4_INDEX, &INGRESS_FILTER_PROFILE_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_FLOW_RING_CACHE_LKP_TABLE", 1, CORE_4_INDEX, &DHD_FLOW_RING_CACHE_LKP_TABLE_4, 48, 1, 1 },
#endif
#if defined BCM6813
	{ "SHARED_DEBUG_BUFFER", 1, CORE_5_INDEX, &SHARED_DEBUG_BUFFER_5, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_FLOW_TABLE", 1, CORE_5_INDEX, &RX_FLOW_TABLE_5, 202, 1, 1 },
#endif
#if defined BCM6813
	{ "MUTEX_TABLE", 1, CORE_5_INDEX, &MUTEX_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "NULL_BUFFER", 1, CORE_5_INDEX, &NULL_BUFFER_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DIRECT_FLOW_CNTR_TABLE", 1, CORE_5_INDEX, &DIRECT_FLOW_CNTR_TABLE_5, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_5_INDEX, &CPU_REASON_TO_METER_TABLE_5, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING0_STACK", 1, CORE_5_INDEX, &PROCESSING0_STACK_5, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "DIRECT_FLOW_STACK", 1, CORE_5_INDEX, &DIRECT_FLOW_STACK_5, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING1_STACK", 1, CORE_5_INDEX, &PROCESSING1_STACK_5, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER", 1, CORE_5_INDEX, &GENERAL_TIMER_5, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING2_STACK", 1, CORE_5_INDEX, &PROCESSING2_STACK_5, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "DATA_TRACE_SCRATCHPAD", 1, CORE_5_INDEX, &DATA_TRACE_SCRATCHPAD_5, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING3_STACK", 1, CORE_5_INDEX, &PROCESSING3_STACK_5, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_FRAGMENTATION_STACK", 1, CORE_5_INDEX, &IP_FRAGMENTATION_STACK_5, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING4_STACK", 1, CORE_5_INDEX, &PROCESSING4_STACK_5, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_CFG_TABLE", 1, CORE_5_INDEX, &VPORT_CFG_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_5_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING5_STACK", 1, CORE_5_INDEX, &PROCESSING5_STACK_5, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER_STACK", 1, CORE_5_INDEX, &GENERAL_TIMER_STACK_5, 72, 1, 1 },
#endif
#if defined BCM6813
	{ "SYSTEM_CONFIGURATION", 1, CORE_5_INDEX, &SYSTEM_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_5_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_5_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_5, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_5_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_5, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING6_STACK", 1, CORE_5_INDEX, &PROCESSING6_STACK_5, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_FRAG_PD_FIFO_TABLE", 1, CORE_5_INDEX, &IP_FRAG_PD_FIFO_TABLE_5, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_5_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_5, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING7_STACK", 1, CORE_5_INDEX, &PROCESSING7_STACK_5, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_TABLE", 1, CORE_5_INDEX, &RX_MIRRORING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "DIRECT_FLOW_PAUSE_QUANTA", 1, CORE_5_INDEX, &DIRECT_FLOW_PAUSE_QUANTA_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_5_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "AQM_NUM_QUEUES", 1, CORE_5_INDEX, &AQM_NUM_QUEUES_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_SDR_DB_TABLE", 1, CORE_5_INDEX, &SCORE_SDR_DB_TABLE_5, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_FRAG_PACKET_HEADER", 1, CORE_5_INDEX, &IP_FRAG_PACKET_HEADER_5, 256, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_FRAG_SCRATCHPAD", 1, CORE_5_INDEX, &IP_FRAG_SCRATCHPAD_5, 256, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_5_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_5, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_5_INDEX, &LOOPBACK_QUEUE_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "DOS_DROP_REASONS_CFG", 1, CORE_5_INDEX, &DOS_DROP_REASONS_CFG_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "POLICER_PARAMS_TABLE", 1, CORE_5_INDEX, &POLICER_PARAMS_TABLE_5, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_STATUS_TABLE", 1, CORE_5_INDEX, &BUFMNG_STATUS_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_CFG_EX_TABLE", 1, CORE_5_INDEX, &VPORT_CFG_EX_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_5_INDEX, &GENERAL_TIMER_ACTION_VEC_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DIRECT_FLOW_RX_MIRRORING_SCRATCHPAD", 1, CORE_5_INDEX, &DIRECT_FLOW_RX_MIRRORING_SCRATCHPAD_5, 136, 1, 1 },
#endif
#if defined BCM6813
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_5_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_5, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "RSS_INDIRECTION_TABLE", 1, CORE_5_INDEX, &RSS_INDIRECTION_TABLE_5, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_FRAG_BUFMNG_STATUS_TABLE", 1, CORE_5_INDEX, &IP_FRAG_BUFMNG_STATUS_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PADDING_ZERO_BUFFER", 1, CORE_5_INDEX, &PADDING_ZERO_BUFFER_5, 7, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_INTERRUPT_ID_DDR_ADDR", 1, CORE_5_INDEX, &SCORE_INTERRUPT_ID_DDR_ADDR_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_5_INDEX, &INGRESS_FILTER_PROFILE_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "DATA_TRACE_STACK", 1, CORE_5_INDEX, &DATA_TRACE_STACK_5, 48, 1, 1 },
#endif
#if defined BCM6813
	{ "DIRECT_FLOW_PD_TABLE", 1, CORE_5_INDEX, &DIRECT_FLOW_PD_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DATA_TRACE_UPDATE_FIFO_TABLE", 1, CORE_5_INDEX, &DATA_TRACE_UPDATE_FIFO_TABLE_5, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RADIO_CFG", 1, CORE_5_INDEX, &DHD_RADIO_CFG_5, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_CFG_TABLE", 1, CORE_5_INDEX, &SCORE_CFG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_FRAG_UPDATE_FIFO_TABLE", 1, CORE_5_INDEX, &IP_FRAG_UPDATE_FIFO_TABLE_5, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "DIRECT_FLOW_EPON_CONTROL_SCRATCH", 1, CORE_5_INDEX, &DIRECT_FLOW_EPON_CONTROL_SCRATCH_5, 22, 1, 1 },
#endif
#if defined BCM6813
	{ "DIRECT_FLOW_WAN_VIQ_EXCLUSIVE", 1, CORE_5_INDEX, &DIRECT_FLOW_WAN_VIQ_EXCLUSIVE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_TX_PAUSE_NACK", 1, CORE_5_INDEX, &US_TM_TX_PAUSE_NACK_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_COALESCING_TABLE", 1, CORE_5_INDEX, &SCORE_COALESCING_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_5_INDEX, &LOOPBACK_WAN_FLOW_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_ID_TABLE", 1, CORE_5_INDEX, &CORE_ID_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DATA_TRACE_PD_FIFO_TABLE", 1, CORE_5_INDEX, &DATA_TRACE_PD_FIFO_TABLE_5, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_HW_CFG", 1, CORE_5_INDEX, &DHD_HW_CFG_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_5_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_5_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_5_INDEX, &CPU_METER_TO_POLICER_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_GLOBAL_CFG", 1, CORE_5_INDEX, &FPM_GLOBAL_CFG_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_5_INDEX, &FPI_MODE_TO_NATC_TABLE_5, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_5_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "PRINTR_CNTR", 1, CORE_5_INDEX, &PRINTR_CNTR_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DIRECT_FLOW_PAUSE_DEBUG", 1, CORE_5_INDEX, &DIRECT_FLOW_PAUSE_DEBUG_5, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_5_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_FRAG_DISPATCHER_CREDIT_TABLE", 1, CORE_5_INDEX, &IP_FRAG_DISPATCHER_CREDIT_TABLE_5, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "TASK_IDX", 1, CORE_5_INDEX, &TASK_IDX_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_5_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_DISABLE", 1, CORE_5_INDEX, &CSO_DISABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_5_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_5_INDEX, &RX_MIRRORING_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_FPM_THRESHOLDS", 1, CORE_5_INDEX, &DHD_FPM_THRESHOLDS_5, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_5_INDEX, &TX_MIRRORING_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_5_INDEX, &BITS_CALC_MASKS_TABLE_5, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_FRAG_PREPEND_DATA", 1, CORE_5_INDEX, &IP_FRAG_PREPEND_DATA_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPI_CFG_TABLE", 1, CORE_5_INDEX, &FPI_CFG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "MAC_TYPE", 1, CORE_5_INDEX, &MAC_TYPE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TCAM_GENERIC_FIELDS", 1, CORE_5_INDEX, &TCAM_GENERIC_FIELDS_5, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_TABLE", 1, CORE_5_INDEX, &DEBUG_PRINT_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_MSG_RING_DESCRIPTOR_TABLE", 1, CORE_5_INDEX, &SCORE_MSG_RING_DESCRIPTOR_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "GDX_PARAMS_TABLE", 1, CORE_5_INDEX, &GDX_PARAMS_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_IDX", 1, CORE_5_INDEX, &CORE_IDX_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_5_INDEX, &DEBUG_PRINT_CORE_LOCK_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_5_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_DIRECT_ENABLE", 1, CORE_5_INDEX, &RX_MIRRORING_DIRECT_ENABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_5_INDEX, &FW_ERROR_VECTOR_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SRAM_DUMMY_STORE", 1, CORE_5_INDEX, &SRAM_DUMMY_STORE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_5_INDEX, &TCAM_TABLE_CFG_TABLE_5, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_QSTAT_RING_DESCRIPTOR_TABLE", 1, CORE_5_INDEX, &SCORE_QSTAT_RING_DESCRIPTOR_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_BNL_RING_DESCRIPTOR_TABLE", 1, CORE_5_INDEX, &SCORE_BNL_RING_DESCRIPTOR_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_PD_FIFO_TABLE", 1, CORE_6_INDEX, &US_TM_PD_FIFO_TABLE_6, 160, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_SECONDARY_SCHEDULER_TABLE", 1, CORE_6_INDEX, &US_TM_SECONDARY_SCHEDULER_TABLE_6, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_RATE_LIMITER_PROFILE_TABLE", 1, CORE_6_INDEX, &US_TM_RATE_LIMITER_PROFILE_TABLE_6, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_SCHEDULING_QUEUE_TABLE", 1, CORE_6_INDEX, &US_TM_SCHEDULING_QUEUE_TABLE_6, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE", 1, CORE_6_INDEX, &US_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_6, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_TM_FLOW_CNTR_TABLE", 1, CORE_6_INDEX, &US_TM_TM_FLOW_CNTR_TABLE_6, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_DCL_IMG", 1, CORE_6_INDEX, &US_TM_DCL_IMG_6, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_REASM_TUPLE_TABLE", 1, CORE_6_INDEX, &IP_REASM_TUPLE_TABLE_6, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_SCHEDULER_TABLE", 1, CORE_6_INDEX, &US_TM_SCHEDULER_TABLE_6, 45, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TX_FLOW_ENABLE_TABLE", 1, CORE_6_INDEX, &VPORT_TX_FLOW_ENABLE_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "UPDATE_FIFO_STACK", 1, CORE_6_INDEX, &UPDATE_FIFO_STACK_6, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "PON_TM_STASH_TABLE", 1, CORE_6_INDEX, &PON_TM_STASH_TABLE_6, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_PON_TM_FLOW_CNTR_TABLE", 1, CORE_6_INDEX, &US_TM_PON_TM_FLOW_CNTR_TABLE_6, 256, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_BBH_QUEUE_TABLE", 1, CORE_6_INDEX, &US_TM_BBH_QUEUE_TABLE_6, 45, 1, 1 },
#endif
#if defined BCM6813
	{ "MIRRORING_SCRATCH", 1, CORE_6_INDEX, &MIRRORING_SCRATCH_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_RATE_LIMITER_BUDGET_VALID", 1, CORE_6_INDEX, &US_TM_RATE_LIMITER_BUDGET_VALID_6, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER", 1, CORE_6_INDEX, &GENERAL_TIMER_6, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE", 1, CORE_6_INDEX, &US_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_6, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_REASSEMBLY_STACK", 1, CORE_6_INDEX, &IP_REASSEMBLY_STACK_6, 96, 1, 1 },
#endif
#if defined BCM6813
	{ "REPORTING_STACK", 1, CORE_6_INDEX, &REPORTING_STACK_6, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "REPORTING_QUEUE_ACCUMULATED_TABLE", 1, CORE_6_INDEX, &REPORTING_QUEUE_ACCUMULATED_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE", 1, CORE_6_INDEX, &US_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_6, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_REASM_CONTEXT_ENTRY", 1, CORE_6_INDEX, &IP_REASM_CONTEXT_ENTRY_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "REPORT_BBH_TX_QUEUE_ID_TABLE", 1, CORE_6_INDEX, &REPORT_BBH_TX_QUEUE_ID_TABLE_6, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_6_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_6, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_REASM_SCRATCHPAD", 1, CORE_6_INDEX, &IP_REASM_SCRATCHPAD_6, 256, 1, 1 },
#endif
#if defined BCM6813
	{ "REPORTING_QUEUE_DESCRIPTOR_TABLE", 1, CORE_6_INDEX, &REPORTING_QUEUE_DESCRIPTOR_TABLE_6, 129, 1, 1 },
#endif
#if defined BCM6813
	{ "GHOST_REPORTING_GLOBAL_CFG", 1, CORE_6_INDEX, &GHOST_REPORTING_GLOBAL_CFG_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_SCHEDULER_POOL", 1, CORE_6_INDEX, &US_TM_SCHEDULER_POOL_6, 192, 1, 1 },
#endif
#if defined BCM6813
	{ "CHANNEL_STASH_LEFTOVER_TABLE", 1, CORE_6_INDEX, &CHANNEL_STASH_LEFTOVER_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_DISPATCHER_CREDIT_TABLE", 1, CORE_6_INDEX, &US_TM_DISPATCHER_CREDIT_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "MUTEX_TABLE", 1, CORE_6_INDEX, &MUTEX_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PON_TM_FW_FLUSH_TABLE", 1, CORE_6_INDEX, &PON_TM_FW_FLUSH_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_6_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_TASK_US_0_STACK", 1, CORE_6_INDEX, &TX_TASK_US_0_STACK_6, 160, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_BBH_TX_WAKE_UP_DATA_TABLE", 1, CORE_6_INDEX, &US_TM_BBH_TX_WAKE_UP_DATA_TABLE_6, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "SYSTEM_CONFIGURATION", 1, CORE_6_INDEX, &SYSTEM_CONFIGURATION_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "COMMON_REPROCESSING_STACK", 1, CORE_6_INDEX, &COMMON_REPROCESSING_STACK_6, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "SHARED_DEBUG_BUFFER", 1, CORE_6_INDEX, &SHARED_DEBUG_BUFFER_6, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_TX_QUEUE_DROP_TABLE", 1, CORE_6_INDEX, &US_TM_TX_QUEUE_DROP_TABLE_6, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_AQM_QUEUE_TIMER_TABLE", 1, CORE_6_INDEX, &US_TM_AQM_QUEUE_TIMER_TABLE_6, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_MIRRORING_DISPATCHER_CREDIT_TABLE", 1, CORE_6_INDEX, &TX_MIRRORING_DISPATCHER_CREDIT_TABLE_6, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_DCL_MULTIPLE_CNTR", 1, CORE_6_INDEX, &US_TM_DCL_MULTIPLE_CNTR_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_PI2_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_6_INDEX, &US_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TASK_IDX", 1, CORE_6_INDEX, &TASK_IDX_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_ABS_RECYCLE_COUNTERS", 1, CORE_6_INDEX, &TX_ABS_RECYCLE_COUNTERS_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_TASK_US_1_STACK", 1, CORE_6_INDEX, &TX_TASK_US_1_STACK_6, 160, 1, 1 },
#endif
#if defined BCM6813
	{ "PON_TM_STASH_BIT_VECTOR", 1, CORE_6_INDEX, &PON_TM_STASH_BIT_VECTOR_6, 5, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_6_INDEX, &TX_MIRRORING_CONFIGURATION_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_REASM_CONTEXT_DDR_ADDR", 1, CORE_6_INDEX, &IP_REASM_CONTEXT_DDR_ADDR_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFFER_CONG_SCRATCHPAD", 1, CORE_6_INDEX, &BUFFER_CONG_SCRATCHPAD_6, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_AQM_QUEUE_TABLE", 1, CORE_6_INDEX, &US_TM_AQM_QUEUE_TABLE_6, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "PON_TM_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_6_INDEX, &PON_TM_TX_TRUNCATE_MIRRORING_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_6_INDEX, &GENERAL_TIMER_ACTION_VEC_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER_STACK", 1, CORE_6_INDEX, &GENERAL_TIMER_STACK_6, 72, 1, 1 },
#endif
#if defined BCM6813
	{ "BBH_TX_EGRESS_REPORT_COUNTER_TABLE", 1, CORE_6_INDEX, &BBH_TX_EGRESS_REPORT_COUNTER_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DISPATCHER_CREDIT_TABLE", 1, CORE_6_INDEX, &DISPATCHER_CREDIT_TABLE_6, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_EXCEPTION", 1, CORE_6_INDEX, &TX_EXCEPTION_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_ID_TABLE", 1, CORE_6_INDEX, &CORE_ID_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "BBH_TX_US_WAN_0_FIFO_BYTES_THRESHOLD", 1, CORE_6_INDEX, &BBH_TX_US_WAN_0_FIFO_BYTES_THRESHOLD_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_REASM_PREPEND_DATA", 1, CORE_6_INDEX, &IP_REASM_PREPEND_DATA_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "MAC_TYPE", 1, CORE_6_INDEX, &MAC_TYPE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_FIRST_QUEUE_MAPPING", 1, CORE_6_INDEX, &US_TM_FIRST_QUEUE_MAPPING_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PRINTR_CNTR", 1, CORE_6_INDEX, &PRINTR_CNTR_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "WAN_0_BBH_TX_FIFO_SIZE", 1, CORE_6_INDEX, &WAN_0_BBH_TX_FIFO_SIZE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_ETH_BBH_TX_FIFO_SIZE", 1, CORE_6_INDEX, &US_TM_ETH_BBH_TX_FIFO_SIZE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_ETH_1_BBH_TX_FIFO_SIZE", 1, CORE_6_INDEX, &US_TM_ETH_1_BBH_TX_FIFO_SIZE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_PON_BBH_TX_FIFO_SIZE", 1, CORE_6_INDEX, &US_TM_PON_BBH_TX_FIFO_SIZE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_IDX", 1, CORE_6_INDEX, &CORE_IDX_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_6_INDEX, &DEBUG_PRINT_CORE_LOCK_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "BBH_TX_INGRESS_COUNTER_TABLE", 1, CORE_6_INDEX, &BBH_TX_INGRESS_COUNTER_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_REASM_TIMER_INFO_TABLE", 1, CORE_6_INDEX, &IP_REASM_TIMER_INFO_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SRAM_DUMMY_STORE", 1, CORE_6_INDEX, &SRAM_DUMMY_STORE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "COMMON_REPROCESSING_DISPATCHER_CREDIT_TABLE", 1, CORE_6_INDEX, &COMMON_REPROCESSING_DISPATCHER_CREDIT_TABLE_6, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFFER_CONG_DQM_NOT_EMPTY", 1, CORE_6_INDEX, &BUFFER_CONG_DQM_NOT_EMPTY_6, 13, 1, 1 },
#endif
#if defined BCM6813
	{ "COMMON_REPROCESSING_PD_FIFO_TABLE", 1, CORE_6_INDEX, &COMMON_REPROCESSING_PD_FIFO_TABLE_6, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "US_BUFFER_CONG_MGT_CFG", 1, CORE_6_INDEX, &US_BUFFER_CONG_MGT_CFG_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_REASM_DISPATCHER_CREDIT_TABLE", 1, CORE_6_INDEX, &IP_REASM_DISPATCHER_CREDIT_TABLE_6, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "REPORTING_QUEUE_COUNTER_TABLE", 1, CORE_6_INDEX, &REPORTING_QUEUE_COUNTER_TABLE_6, 129, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_6_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_GLOBAL_CFG", 1, CORE_6_INDEX, &FPM_GLOBAL_CFG_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_PON_BBH_TX_ABS_COUNTER_TABLE", 1, CORE_6_INDEX, &US_TM_PON_BBH_TX_ABS_COUNTER_TABLE_6, 40, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_TABLE", 1, CORE_6_INDEX, &DEBUG_PRINT_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_REASM_PD_FIFO_TABLE", 1, CORE_6_INDEX, &IP_REASM_PD_FIFO_TABLE_6, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "PON_TM_ENABLED_QUEUES_TABLE", 1, CORE_6_INDEX, &PON_TM_ENABLED_QUEUES_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "XGPON_REPORT_ZERO_SENT_TABLE", 1, CORE_6_INDEX, &XGPON_REPORT_ZERO_SENT_TABLE_6, 10, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_TASK_PON_STACK", 1, CORE_6_INDEX, &TX_TASK_PON_STACK_6, 160, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_TX_OCTETS_COUNTERS_TABLE", 1, CORE_6_INDEX, &US_TM_TX_OCTETS_COUNTERS_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "GHOST_REPORTING_QUEUE_STATUS_BIT_VECTOR_TABLE", 1, CORE_6_INDEX, &GHOST_REPORTING_QUEUE_STATUS_BIT_VECTOR_TABLE_6, 5, 1, 1 },
#endif
#if defined BCM6813
	{ "REPORTING_COUNTER_TABLE", 1, CORE_6_INDEX, &REPORTING_COUNTER_TABLE_6, 40, 1, 1 },
#endif
#if defined BCM6813
	{ "QUEUE_TO_REPORT_BIT_VECTOR", 1, CORE_6_INDEX, &QUEUE_TO_REPORT_BIT_VECTOR_6, 5, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE", 1, CORE_6_INDEX, &US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_6, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "UPDATE_FIFO_TABLE", 1, CORE_6_INDEX, &UPDATE_FIFO_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_6_INDEX, &FW_ERROR_VECTOR_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_BBH_TX_EGRESS_COUNTER_TABLE", 1, CORE_6_INDEX, &US_TM_BBH_TX_EGRESS_COUNTER_TABLE_6, 7, 1, 1 },
#endif
#if defined BCM6813
	{ "COMMON_REPROCESSING_UPDATE_FIFO_TABLE", 1, CORE_6_INDEX, &COMMON_REPROCESSING_UPDATE_FIFO_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_DCL_DATA_BASE", 1, CORE_6_INDEX, &US_TM_DCL_DATA_BASE_6, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IP_REASM_UPDATE_FIFO_TABLE", 1, CORE_6_INDEX, &IP_REASM_UPDATE_FIFO_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_6_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_BBH_TX_ABS_COUNTER_TABLE", 1, CORE_6_INDEX, &US_TM_BBH_TX_ABS_COUNTER_TABLE_6, 6, 1, 1 },
#endif
#if defined BCM6813
	{ "US_TM_1_BBH_TX_ABS_COUNTER_TABLE", 1, CORE_6_INDEX, &US_TM_1_BBH_TX_ABS_COUNTER_TABLE_6, 5, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_PD_FIFO_TABLE", 1, CORE_7_INDEX, &DS_TM_PD_FIFO_TABLE_7, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_SCHEDULING_QUEUE_TABLE", 1, CORE_7_INDEX, &DS_TM_SCHEDULING_QUEUE_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_RATE_LIMITER_PROFILE_TABLE", 1, CORE_7_INDEX, &DS_TM_RATE_LIMITER_PROFILE_TABLE_7, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_AQM_QUEUE_TABLE", 1, CORE_7_INDEX, &DS_TM_AQM_QUEUE_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE", 1, CORE_7_INDEX, &DS_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE", 1, CORE_7_INDEX, &DS_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING_6_TASKS_PACKET_BUFFER", 1, CORE_7_INDEX, &PROCESSING_6_TASKS_PACKET_BUFFER_7, 6, 1, 1 },
#endif
#if defined BCM6813
	{ "SHARED_DEBUG_BUFFER", 1, CORE_7_INDEX, &SHARED_DEBUG_BUFFER_7, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_FLOW_TABLE", 1, CORE_7_INDEX, &RX_FLOW_TABLE_7, 202, 1, 1 },
#endif
#if defined BCM6813
	{ "MUTEX_TABLE", 1, CORE_7_INDEX, &MUTEX_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "NULL_BUFFER", 1, CORE_7_INDEX, &NULL_BUFFER_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE", 1, CORE_7_INDEX, &DS_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_7, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_TM_FLOW_CNTR_TABLE", 1, CORE_7_INDEX, &DS_TM_TM_FLOW_CNTR_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING0_STACK", 1, CORE_7_INDEX, &PROCESSING0_STACK_7, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_DCL_IMG", 1, CORE_7_INDEX, &DS_TM_DCL_IMG_7, 128, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING1_STACK", 1, CORE_7_INDEX, &PROCESSING1_STACK_7, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER", 1, CORE_7_INDEX, &GENERAL_TIMER_7, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING2_STACK", 1, CORE_7_INDEX, &PROCESSING2_STACK_7, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_CFG_TABLE", 1, CORE_7_INDEX, &VPORT_CFG_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_7_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING3_STACK", 1, CORE_7_INDEX, &PROCESSING3_STACK_7, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_SECONDARY_SCHEDULER_TABLE", 1, CORE_7_INDEX, &DS_TM_SECONDARY_SCHEDULER_TABLE_7, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_7_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_7, 32, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING4_STACK", 1, CORE_7_INDEX, &PROCESSING4_STACK_7, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER_STACK", 1, CORE_7_INDEX, &GENERAL_TIMER_STACK_7, 72, 1, 1 },
#endif
#if defined BCM6813
	{ "MIRRORING_SCRATCH", 1, CORE_7_INDEX, &MIRRORING_SCRATCH_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_RATE_LIMITER_BUDGET_VALID", 1, CORE_7_INDEX, &DS_TM_RATE_LIMITER_BUDGET_VALID_7, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFMNG_STATUS_TABLE", 1, CORE_7_INDEX, &BUFMNG_STATUS_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PROCESSING5_STACK", 1, CORE_7_INDEX, &PROCESSING5_STACK_7, 384, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_7_INDEX, &CPU_REASON_TO_METER_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_7_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_SCHEDULER_TABLE", 1, CORE_7_INDEX, &DS_TM_SCHEDULER_TABLE_7, 11, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_TX_QUEUE_DROP_TABLE", 1, CORE_7_INDEX, &DS_TM_TX_QUEUE_DROP_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_SCHEDULER_POOL", 1, CORE_7_INDEX, &DS_TM_SCHEDULER_POOL_7, 192, 1, 1 },
#endif
#if defined BCM6813
	{ "SYSTEM_CONFIGURATION", 1, CORE_7_INDEX, &SYSTEM_CONFIGURATION_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_BBH_TX_WAKE_UP_DATA_TABLE", 1, CORE_7_INDEX, &DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_7, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "ETH_TM_FW_FLUSH_TABLE", 1, CORE_7_INDEX, &ETH_TM_FW_FLUSH_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_7_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_7_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_7, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_AQM_QUEUE_TIMER_TABLE", 1, CORE_7_INDEX, &DS_TM_AQM_QUEUE_TIMER_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_TASK_DS_0_STACK", 1, CORE_7_INDEX, &TX_TASK_DS_0_STACK_7, 160, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_RADIO_CFG", 1, CORE_7_INDEX, &DHD_RADIO_CFG_7, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_7_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_7, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "UPDATE_FIFO_STACK", 1, CORE_7_INDEX, &UPDATE_FIFO_STACK_7, 64, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_TASK_DS_1_STACK", 1, CORE_7_INDEX, &TX_TASK_DS_1_STACK_7, 160, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_7_INDEX, &DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_7_INDEX, &FPI_MODE_TO_NATC_TABLE_7, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_CFG_TABLE", 1, CORE_7_INDEX, &SCORE_CFG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFFER_CONG_SCRATCHPAD", 1, CORE_7_INDEX, &BUFFER_CONG_SCRATCHPAD_7, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "POLICER_PARAMS_TABLE", 1, CORE_7_INDEX, &POLICER_PARAMS_TABLE_7, 80, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_HW_CFG", 1, CORE_7_INDEX, &DHD_HW_CFG_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_7_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_7_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_TABLE", 1, CORE_7_INDEX, &RX_MIRRORING_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "AQM_NUM_QUEUES", 1, CORE_7_INDEX, &AQM_NUM_QUEUES_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_7_INDEX, &INGRESS_FILTER_PROFILE_TABLE_7, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_7_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "DOS_DROP_REASONS_CFG", 1, CORE_7_INDEX, &DOS_DROP_REASONS_CFG_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "ETH_TM_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_7_INDEX, &ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_7_INDEX, &GENERAL_TIMER_ACTION_VEC_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_7_INDEX, &LOOPBACK_QUEUE_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_EXCEPTION", 1, CORE_7_INDEX, &TX_EXCEPTION_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_7_INDEX, &LOOPBACK_WAN_FLOW_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_CFG_EX_TABLE", 1, CORE_7_INDEX, &VPORT_CFG_EX_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_FIRST_QUEUE_MAPPING", 1, CORE_7_INDEX, &DS_TM_FIRST_QUEUE_MAPPING_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PADDING_ZERO_BUFFER", 1, CORE_7_INDEX, &PADDING_ZERO_BUFFER_7, 7, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_DCL_MULTIPLE_CNTR", 1, CORE_7_INDEX, &DS_TM_DCL_MULTIPLE_CNTR_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TASK_IDX", 1, CORE_7_INDEX, &TASK_IDX_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "BUFFER_CONG_DQM_NOT_EMPTY", 1, CORE_7_INDEX, &BUFFER_CONG_DQM_NOT_EMPTY_7, 13, 1, 1 },
#endif
#if defined BCM6813
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_7_INDEX, &RX_MIRRORING_CONFIGURATION_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_7_INDEX, &TX_MIRRORING_CONFIGURATION_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPI_CFG_TABLE", 1, CORE_7_INDEX, &FPI_CFG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_ID_TABLE", 1, CORE_7_INDEX, &CORE_ID_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "PRINTR_CNTR", 1, CORE_7_INDEX, &PRINTR_CNTR_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_BBH_QUEUE_TABLE", 1, CORE_7_INDEX, &DS_TM_BBH_QUEUE_TABLE_7, 12, 1, 1 },
#endif
#if defined BCM6813
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_7_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_7, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "RSS_INDIRECTION_TABLE", 1, CORE_7_INDEX, &RSS_INDIRECTION_TABLE_7, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_BUFFER_CONG_MGT_CFG", 1, CORE_7_INDEX, &DS_BUFFER_CONG_MGT_CFG_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TX_MIRRORING_DISPATCHER_CREDIT_TABLE", 1, CORE_7_INDEX, &TX_MIRRORING_DISPATCHER_CREDIT_TABLE_7, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "CSO_DISABLE", 1, CORE_7_INDEX, &CSO_DISABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CORE_IDX", 1, CORE_7_INDEX, &CORE_IDX_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_7_INDEX, &DEBUG_PRINT_CORE_LOCK_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_7_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE", 1, CORE_7_INDEX, &DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_7, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_7_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "SRAM_DUMMY_STORE", 1, CORE_7_INDEX, &SRAM_DUMMY_STORE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "FPM_GLOBAL_CFG", 1, CORE_7_INDEX, &FPM_GLOBAL_CFG_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "ETH_TM_ENABLED_QUEUES_TABLE", 1, CORE_7_INDEX, &ETH_TM_ENABLED_QUEUES_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_7_INDEX, &TCAM_TABLE_CFG_TABLE_7, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "DHD_FPM_THRESHOLDS", 1, CORE_7_INDEX, &DHD_FPM_THRESHOLDS_7, 3, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_DCL_DATA_BASE", 1, CORE_7_INDEX, &DS_TM_DCL_DATA_BASE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "TCAM_GENERIC_FIELDS", 1, CORE_7_INDEX, &TCAM_GENERIC_FIELDS_7, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "DEBUG_PRINT_TABLE", 1, CORE_7_INDEX, &DEBUG_PRINT_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "UPDATE_FIFO_TABLE", 1, CORE_7_INDEX, &UPDATE_FIFO_TABLE_7, 8, 1, 1 },
#endif
#if defined BCM6813
	{ "GDX_PARAMS_TABLE", 1, CORE_7_INDEX, &GDX_PARAMS_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_7_INDEX, &CPU_METER_TO_POLICER_TABLE_7, 16, 1, 1 },
#endif
#if defined BCM6813
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_7_INDEX, &FW_ERROR_VECTOR_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_7_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_7_INDEX, &DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_7_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_BBH_TX_EGRESS_COUNTER_TABLE", 1, CORE_7_INDEX, &DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_7, 2, 1, 1 },
#endif
#if defined BCM6813
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_7_INDEX, &BITS_CALC_MASKS_TABLE_7, 4, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_BBH_TX_ABS_COUNTER_TABLE", 1, CORE_7_INDEX, &DS_TM_BBH_TX_ABS_COUNTER_TABLE_7, 6, 1, 1 },
#endif
#if defined BCM6813
	{ "DS_TM_1_BBH_TX_ABS_COUNTER_TABLE", 1, CORE_7_INDEX, &DS_TM_1_BBH_TX_ABS_COUNTER_TABLE_7, 5, 1, 1 },
#endif
};

TABLE_STACK_STRUCT RUNNER_STACK_TABLES[NUMBER_OF_STACK_TABLES] =
{
    { "PROCESSING0_STACK", CORE_0_INDEX, 0x800, 384},
    { "PROCESSING1_STACK", CORE_0_INDEX, 0xa00, 384},
    { "SERVICE_QUEUES_STACK", CORE_0_INDEX, 0xb80, 128},
    { "PROCESSING2_STACK", CORE_0_INDEX, 0xc00, 384},
    { "PROCESSING3_STACK", CORE_0_INDEX, 0xe00, 384},
    { "PROCESSING4_STACK", CORE_0_INDEX, 0x2000, 384},
    { "PROCESSING5_STACK", CORE_0_INDEX, 0x2200, 384},
    { "GENERAL_TIMER_STACK", CORE_0_INDEX, 0x2380, 72},
    { "PROCESSING6_STACK", CORE_0_INDEX, 0x2400, 384},
    { "PROCESSING7_STACK", CORE_0_INDEX, 0x2600, 384},
    { "DHD_TX_COMPLETE_0_STACK", CORE_1_INDEX, 0xbc0, 64},
    { "PROCESSING0_STACK", CORE_1_INDEX, 0xc00, 384},
    { "PROCESSING1_STACK", CORE_1_INDEX, 0xe00, 384},
    { "PROCESSING2_STACK", CORE_1_INDEX, 0x2000, 384},
    { "DHD_RX_COMPLETE_0_STACK", CORE_1_INDEX, 0x2180, 112},
    { "PROCESSING3_STACK", CORE_1_INDEX, 0x2200, 384},
    { "DHD_RX_COMPLETE_1_STACK", CORE_1_INDEX, 0x2380, 112},
    { "PROCESSING4_STACK", CORE_1_INDEX, 0x2400, 384},
    { "DHD_RX_COMPLETE_2_STACK", CORE_1_INDEX, 0x2580, 112},
    { "PROCESSING5_STACK", CORE_1_INDEX, 0x2600, 384},
    { "GENERAL_TIMER_STACK", CORE_1_INDEX, 0x2780, 72},
    { "PROCESSING6_STACK", CORE_1_INDEX, 0x2800, 384},
    { "DHD_TX_COMPLETE_1_STACK", CORE_1_INDEX, 0x29c0, 64},
    { "PROCESSING7_STACK", CORE_1_INDEX, 0x2a00, 384},
    { "DHD_TX_COMPLETE_2_STACK", CORE_1_INDEX, 0x2b80, 64},
    { "SPU_REQUEST_STACK", CORE_1_INDEX, 0x2bc0, 64},
    { "PROCESSING0_STACK", CORE_2_INDEX, 0x2200, 384},
    { "PROCESSING1_STACK", CORE_2_INDEX, 0x2400, 384},
    { "PROCESSING2_STACK", CORE_2_INDEX, 0x2600, 384},
    { "PROCESSING3_STACK", CORE_2_INDEX, 0x2800, 384},
    { "GENERAL_TIMER_STACK", CORE_2_INDEX, 0x2980, 72},
    { "PROCESSING4_STACK", CORE_2_INDEX, 0x2a00, 384},
    { "PROCESSING5_STACK", CORE_2_INDEX, 0x2c00, 384},
    { "PROCESSING6_STACK", CORE_2_INDEX, 0x2e00, 384},
    { "CPU_RECYCLE_STACK", CORE_2_INDEX, 0x2fc0, 32},
    { "PROCESSING7_STACK", CORE_2_INDEX, 0x3000, 384},
    { "CPU_TX_0_STACK", CORE_2_INDEX, 0x3400, 320},
    { "CPU_TX_1_STACK", CORE_2_INDEX, 0x3600, 320},
    { "PROCESSING0_STACK", CORE_3_INDEX, 0x800, 384},
    { "PROCESSING1_STACK", CORE_3_INDEX, 0xa00, 384},
    { "PROCESSING2_STACK", CORE_3_INDEX, 0x1c00, 384},
    { "CPU_RX_CSO_STACK", CORE_3_INDEX, 0x1d80, 128},
    { "PROCESSING3_STACK", CORE_3_INDEX, 0x1e00, 384},
    { "PROCESSING4_STACK", CORE_3_INDEX, 0x2000, 384},
    { "GENERAL_TIMER_STACK", CORE_3_INDEX, 0x2180, 72},
    { "PROCESSING5_STACK", CORE_3_INDEX, 0x2200, 384},
    { "MULTICAST0_STACK", CORE_3_INDEX, 0x2400, 384},
    { "MULTICAST1_STACK", CORE_3_INDEX, 0x2600, 384},
    { "CPU_RX_STACK", CORE_3_INDEX, 0x2c00, 176},
    { "REPROCESSING_MCAST_STACK", CORE_3_INDEX, 0x2de0, 32},
    { "PROCESSING0_STACK", CORE_4_INDEX, 0x1e00, 384},
    { "CPU_FPM_BUFMNG_RELEASE_STACK", CORE_4_INDEX, 0x1f80, 128},
    { "PROCESSING1_STACK", CORE_4_INDEX, 0x2600, 384},
    { "SPU_RESPONSE_STACK", CORE_4_INDEX, 0x2780, 96},
    { "DHD_TIMER_STACK", CORE_4_INDEX, 0x27e0, 32},
    { "PROCESSING2_STACK", CORE_4_INDEX, 0x2800, 384},
    { "PROCESSING3_STACK", CORE_4_INDEX, 0x2a00, 384},
    { "PROCESSING4_STACK", CORE_4_INDEX, 0x2c00, 384},
    { "PROCESSING5_STACK", CORE_4_INDEX, 0x2e00, 384},
    { "DHD_TX_POST_UPDATE_FIFO_STACK", CORE_4_INDEX, 0x2fe0, 32},
    { "PROCESSING6_STACK", CORE_4_INDEX, 0x3000, 384},
    { "DHD_TX_POST_0_STACK", CORE_4_INDEX, 0x3900, 144},
    { "DHD_TX_POST_1_STACK", CORE_4_INDEX, 0x3a00, 144},
    { "DHD_TX_POST_2_STACK", CORE_4_INDEX, 0x3b00, 144},
    { "PROCESSING0_STACK", CORE_5_INDEX, 0x400, 384},
    { "DIRECT_FLOW_STACK", CORE_5_INDEX, 0x580, 128},
    { "PROCESSING1_STACK", CORE_5_INDEX, 0x600, 384},
    { "PROCESSING2_STACK", CORE_5_INDEX, 0x800, 384},
    { "PROCESSING3_STACK", CORE_5_INDEX, 0xa00, 384},
    { "IP_FRAGMENTATION_STACK", CORE_5_INDEX, 0xb80, 128},
    { "PROCESSING4_STACK", CORE_5_INDEX, 0xc00, 384},
    { "PROCESSING5_STACK", CORE_5_INDEX, 0xe00, 384},
    { "GENERAL_TIMER_STACK", CORE_5_INDEX, 0xf80, 72},
    { "PROCESSING6_STACK", CORE_5_INDEX, 0x2000, 384},
    { "PROCESSING7_STACK", CORE_5_INDEX, 0x2200, 384},
    { "DATA_TRACE_STACK", CORE_5_INDEX, 0x2a80, 48},
    { "UPDATE_FIFO_STACK", CORE_6_INDEX, 0x1c40, 64},
    { "IP_REASSEMBLY_STACK", CORE_6_INDEX, 0x2280, 96},
    { "REPORTING_STACK", CORE_6_INDEX, 0x22e0, 32},
    { "TX_TASK_US_0_STACK", CORE_6_INDEX, 0x2b00, 160},
    { "COMMON_REPROCESSING_STACK", CORE_6_INDEX, 0x2bc0, 64},
    { "TX_TASK_US_1_STACK", CORE_6_INDEX, 0x3100, 160},
    { "GENERAL_TIMER_STACK", CORE_6_INDEX, 0x3380, 72},
    { "TX_TASK_PON_STACK", CORE_6_INDEX, 0x3800, 160},
    { "PROCESSING0_STACK", CORE_7_INDEX, 0x2000, 384},
    { "PROCESSING1_STACK", CORE_7_INDEX, 0x2200, 384},
    { "PROCESSING2_STACK", CORE_7_INDEX, 0x2400, 384},
    { "PROCESSING3_STACK", CORE_7_INDEX, 0x2600, 384},
    { "PROCESSING4_STACK", CORE_7_INDEX, 0x2800, 384},
    { "GENERAL_TIMER_STACK", CORE_7_INDEX, 0x2980, 72},
    { "PROCESSING5_STACK", CORE_7_INDEX, 0x2a00, 384},
    { "TX_TASK_DS_0_STACK", CORE_7_INDEX, 0x3100, 160},
    { "UPDATE_FIFO_STACK", CORE_7_INDEX, 0x31c0, 64},
    { "TX_TASK_DS_1_STACK", CORE_7_INDEX, 0x3200, 160}
};
