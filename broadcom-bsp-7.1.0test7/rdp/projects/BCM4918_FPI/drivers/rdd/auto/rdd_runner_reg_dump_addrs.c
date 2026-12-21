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
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x5c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x7be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x7c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x7fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x7ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x9bf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x9c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_DISABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_IDX =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0xbb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0xbc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0xbe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0xda0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0xdc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xddf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0xde0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xdf4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT NULL_BUFFER =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0xdf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0xf9f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xfb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0xfd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xfdc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0xfe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xffc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x218c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2190 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x21a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x21b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x21b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x21c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TASK_IDX =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x21cc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x21d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x21d8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x21dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x21e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x21e4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21e6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x21e8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_REASM_TUPLE_TABLE_1 =
{
	16,
	{
		{ dump_RDD_IP_REASM_TUPLE, set_RDD_IP_REASM_TUPLE, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_1 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_1 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_1 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xdfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_REASSEMBLY_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_1 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0xfe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_1 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_REASM_CONTEXT_ENTRY_1 =
{
	88,
	{
		{ dump_RDD_IP_REASM_CONTEXT_ENTRY, set_RDD_IP_REASM_CONTEXT_ENTRY, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_1 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x21d8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_1 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x21e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_1 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x23c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x23d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_1 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x23e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_REASM_PD_FIFO_TABLE_1 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_1 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x27fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_1 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x29be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_REASM_TIMER_INFO_TABLE_1 =
{
	296,
	{
		{ dump_RDD_IP_REASM_TIMER_INFO_ENTRY, set_RDD_IP_REASM_TIMER_INFO_ENTRY, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_1 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2b28 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_1 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_1 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x2b7f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_1 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_REASM_UPDATE_FIFO_TABLE_1 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_1 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x2be0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bf4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_REASM_CONTEXT_DDR_ADDR_1 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2bf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_1 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_1 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_REASM_SCRATCHPAD_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_1 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_1 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fdf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_REASM_PREPEND_DATA_1 =
{
	20,
	{
		{ dump_RDD_IP_REASM_PREPEND_DATA, set_RDD_IP_REASM_PREPEND_DATA, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ff4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_1 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2ff8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_1 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_1 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x30a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_IDX_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_REASM_DISPATCHER_CREDIT_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30ec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_1 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x30f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TASK_IDX_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3110 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_1 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x311c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_1 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3120 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_1 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x3130 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_1 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x3140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_1 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x314c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_1 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x3150 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3152 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_1 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x3153 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3154 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_1 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x3158 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3160 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_2 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RXQ_SCRATCH_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_SCRATCHPAD_2 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_2 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_2 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xdfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_2 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0xfc8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_AUX_INT_SCRATCHPAD_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xfd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPV4_HOST_ADDRESS_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xfe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_2 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPV6_HOST_ADDRESS_CRC_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_2 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x23fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_2 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x25be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_2 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_2 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_XPM_PD_FIFO_TABLE_2 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_2 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_2 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x28ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RING_INTERRUPT_COUNTER_TABLE_2 =
{
	8,
	{
		{ dump_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, set_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_2 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_2 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x29f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_2 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_DESCRIPTOR_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BUFMNG_DESCRIPTOR_ENTRY, set_RDD_BUFMNG_DESCRIPTOR_ENTRY, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_2 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2ae8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_LOCAL_SCRATCH_2 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2af0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_CONTEXT_TABLE_2 =
{
	176,
	{
		{ dump_RDD_CSO_CONTEXT_ENTRY, set_RDD_CSO_CONTEXT_ENTRY, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TC_TO_CPU_RXQ_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT EXC_TC_TO_CPU_RXQ_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2cb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_2 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_UPDATE_FIFO_TABLE_2 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_2 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2da0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_XPM_UPDATE_FIFO_TABLE_2 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_2 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2de0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_PD_FIFO_TABLE_2 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_TC_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RXQ_DATA_BUF_TYPE_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_2 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2ee0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_2 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f34 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_2 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2f38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_2 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f5f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_START_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f9f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_2 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2fa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fbc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_DISPATCHER_CREDIT_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fdc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BCM_SPDSVC_STREAM_RX_TS_TABLE_2 =
{
	12,
	{
		{ dump_RDD_SPDSVC_RX_TS_STAT, set_RDD_SPDSVC_RX_TS_STAT, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_2 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2ff0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_FROM_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ffc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RING_DESCRIPTORS_TABLE_2 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x31e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_TO_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x31ec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_INTERRUPT_COALESCING_TABLE_2 =
{
	16,
	{
		{ dump_RDD_CPU_INTERRUPT_COALESCING_ENTRY, set_RDD_CPU_INTERRUPT_COALESCING_ENTRY, 0x31f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_CPU_OBJ_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_IDX_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x321f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_2 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3220 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_2 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x3230 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3240 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_ADDR_2 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x3248 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_2 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x3250 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_SCRATCH_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x325c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3260 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TASK_IDX_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3264 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_2 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x3268 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_TELEMETRY_BUFFER_LOCATION_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3270 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3272 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_2 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x3273 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_2 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x3274 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_2 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x3278 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_2 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x327c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x327e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_2 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x3280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_TX_SCRATCHPAD_3 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_3 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0xd00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_3 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_3 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_3 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_3 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_INT_INTERRUPT_SCRATCH_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x23fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SG_DESC_TABLE_3 =
{
	48,
	{
		{ dump_RDD_SG_DESC_ENTRY, set_RDD_SG_DESC_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_3 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x25e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TX_FLOW_ENABLE_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_COALESCING_TABLE_3 =
{
	16,
	{
		{ dump_RDD_CPU_INTERRUPT_COALESCING_ENTRY, set_RDD_CPU_INTERRUPT_COALESCING_ENTRY, 0x27d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_3 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x27e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_3 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2bbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_3 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2bfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dbf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_3 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_3 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x2dff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_3 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_3 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2fb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT QUEUE_THRESHOLD_VECTOR_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_3 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2ff8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT QM_QUEUE_TO_TX_FLOW_TABLE_PTR_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_3 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x3160 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_3 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x31a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x31b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_3 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x31b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_3 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x31c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_TX_RING_DESCRIPTOR_TABLE_3 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x31e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_3 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_TX_0_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SRAM_PD_FIFO_3 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_TX_1_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_3 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x35e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_3 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x3600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x36c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_IDX_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x36df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x36e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x36ec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x36f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x36fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_3 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x3700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RING_CPU_TX_DESCRIPTOR_DATA_TABLE_3 =
{
	16,
	{
		{ dump_RDD_RING_CPU_TX_DESCRIPTOR, set_RDD_RING_CPU_TX_DESCRIPTOR, 0x3780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_3 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x37a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x37ac },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x37b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TASK_IDX_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x37bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x37c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_DESCRIPTOR_TABLE_3 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x37d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE_3 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x37e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_SCRATCH_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x37f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_3 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x37f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SG_CONTEXT_TABLE_3 =
{
	64,
	{
		{ dump_RDD_SG_CONTEXT_ENTRY, set_RDD_SG_CONTEXT_ENTRY, 0x3800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_TX_SYNC_FIFO_TABLE_3 =
{
	8,
	{
		{ dump_RDD_CPU_TX_SYNC_FIFO_ENTRY, set_RDD_CPU_TX_SYNC_FIFO_ENTRY, 0x3880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_3 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3890 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_3 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x38a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_3 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x38b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x38b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_3 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x38c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_3 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x38cc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE_3 =
{
	8,
	{
		{ dump_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, set_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, 0x38d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_TX_RING_INDICES_VALUES_TABLE_3 =
{
	4,
	{
		{ dump_RDD_CPU_TX_RING_INDICES, set_RDD_CPU_TX_RING_INDICES, 0x38d8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x38e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_3 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x38e4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_3 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x38e8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SHADOW_RD_IDX_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x38f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x38f2 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_3 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x38f3 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_3 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x38f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x38f6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SHADOW_WR_IDX_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x38f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_NEXT_PTR_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_3 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x3908 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_PD_FIFO_TABLE_4 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_4 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_PROFILE_TABLE_4 =
{
	4,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE, set_RDD_RATE_LIMITER_PROFILE, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SERVICE_QUEUES_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_DCL_IMG_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_4 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_4 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xffc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_4 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_4 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x21c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_BUDGET_VALID_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x21d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_4 =
{
	1,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE_RESIDUE, set_RDD_RATE_LIMITER_PROFILE_RESIDUE, 0x21e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_AQM_QUEUE_TABLE_4 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_SCHEDULING_QUEUE_TABLE_4 =
{
	10,
	{
		{ dump_RDD_SCHEDULING_QUEUE_DESCRIPTOR, set_RDD_SCHEDULING_QUEUE_DESCRIPTOR, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_SCRATCHPAD_4 =
{
	8,
	{
		{ dump_RDD_BUFFER_CONG_Q_OCCUPANCY, set_RDD_BUFFER_CONG_Q_OCCUPANCY, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_4 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_4 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x27fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_4 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, set_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_4 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, set_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_4 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_4 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_4 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_FIRST_QUEUE_MAPPING_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_4 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_TX_QUEUE_DROP_TABLE_4 =
{
	8,
	{
		{ dump_RDD_PACKETS_AND_BYTES, set_RDD_PACKETS_AND_BYTES, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_4 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ebe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ebf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_4 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_4 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2ef8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_DQM_NOT_EMPTY_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT AQM_SQ_BITMAP_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f34 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_4 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2f38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_BUFFER_CONG_MGT_CFG_4 =
{
	48,
	{
		{ dump_RDD_BUFFER_CONG_MGT, set_RDD_BUFFER_CONG_MGT, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SERVICE_QUEUES_SCRATCHPAD_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_ENABLED_QUEUES_TABLE_4 =
{
	34,
	{
		{ dump_RDD_ENABLED_QUEUES_ENTRY, set_RDD_ENABLED_QUEUES_ENTRY, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fa2 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_4 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x2fa3 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fa4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fa8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_UPDATE_FIFO_TABLE_4 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_4 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_DCL_DATA_BASE_4 =
{
	32,
	{
		{ dump_RDD_DCL_DATA, set_RDD_DCL_DATA, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_4 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x3020 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_BUFMNG_STATUS_TABLE_4 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x3040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_4 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x3060 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_FW_FLUSH_TABLE_4 =
{
	28,
	{
		{ dump_RDD_FW_FLUSH_ENTRY, set_RDD_FW_FLUSH_ENTRY, 0x30a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_4 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_SCHEDULER_TABLE_4 =
{
	24,
	{
		{ dump_RDD_SCHEDULER_DESCRIPTOR, set_RDD_SCHEDULER_DESCRIPTOR, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_4 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x30f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_IDX_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x311f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_4 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x3120 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3134 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_SCHEDULER_POOL_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3138 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_AQM_QUEUE_TIMER_TABLE_4 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, set_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, 0x3158 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3178 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_UPDATE_FIFO_START_INDEX_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x317c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_4 =
{
	20,
	{
		{ dump_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, set_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, 0x3180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TASK_IDX_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3194 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_4 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x3198 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_4 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x319c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x31a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_SECONDARY_SCHEDULER_TABLE_4 =
{
	12,
	{
		{ dump_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, set_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, 0x31b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_4 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x31bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_4 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x31bf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x31c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SQ_TM_DISPATCHER_CREDIT_TABLE_4 =
{
	12,
	{
		{ dump_RDD_DISPATCHER_CREDIT_DESCRIPTOR, set_RDD_DISPATCHER_CREDIT_DESCRIPTOR, 0x31d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_4 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x31e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SERVICE_QUEUES_AQM_TIMER_DISPATCHER_CREDIT_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_4 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x3210 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3220 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_4 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3230 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_4 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x3240 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_4 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x3250 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3260 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_4 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x3268 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_5 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_FRAGMENTATION_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_5 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x5fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_FRAG_PD_FIFO_TABLE_5 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x7c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_5 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x9c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x9fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_5 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xbbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xbbf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0xbc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xbfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_5 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0xbff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_5 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xdbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_IDX_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xdbf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_5 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0xdc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_5 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0xdf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_FRAG_UPDATE_FIFO_TABLE_5 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_5 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0xfa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_5 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_FRAG_BUFMNG_STATUS_TABLE_5 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0xfe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_5 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_5 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x21a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_5 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x21c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_5 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x21e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x21f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_5 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x21f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_5 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_5 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_FRAG_PACKET_HEADER_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_FRAG_SCRATCHPAD_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_5 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_5 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x26df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x26e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x26f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_5 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_FRAG_DISPATCHER_CREDIT_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2790 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x279c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_5 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x27a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x27bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_5 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27cc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x27d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TASK_IDX_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x27dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IP_FRAG_PREPEND_DATA_5 =
{
	12,
	{
		{ dump_RDD_IP_FRAG_PREPEND_DATA, set_RDD_IP_FRAG_PREPEND_DATA, 0x27e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_5 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x27ec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_5 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x27f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_5 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_5 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2810 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2818 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_5 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_5 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x282c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_5 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2830 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_5 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x2838 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x283a },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_5 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x2848 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CRYPTO_SESSION_PARAMS_TABLE_6 =
{
	12,
	{
		{ dump_RDD_CRYPTO_SESSION_PARAMS, set_RDD_CRYPTO_SESSION_PARAMS, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_6 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_6 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_FPM_BUFMNG_RELEASE_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_6 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x9fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_PD_FIFO_TABLE_6 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xbc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xdc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_PREPEND_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_6 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CRYPTO_REQUEST_SESSION_STATS_SCRATCH_6 =
{
	128,
	{
		{ dump_RDD_CRYPTO_SESSION_SEQ_INFO, set_RDD_CRYPTO_SESSION_SEQ_INFO, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SPU_FPI_TUNNEL_TABLE_6 =
{
	64,
	{
		{ dump_RDD_SPU_FPI_TUNNEL, set_RDD_SPU_FPI_TUNNEL, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_6 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x23fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_6 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25bf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_6 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x25ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_RING_BUFMGT_CNT_TABLE_6 =
{
	264,
	{
		{ dump_RDD_FPM_RING_BUFMNG_CNT, set_RDD_FPM_RING_BUFMNG_CNT, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_6 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2708 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2710 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_6 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2720 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_6 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_IDX_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_6 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_6 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x27b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SPU_OFFLOAD_PARAMS_TABLE_6 =
{
	48,
	{
		{ dump_RDD_SPU_OFFLOAD_PARAMS, set_RDD_SPU_OFFLOAD_PARAMS, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x27f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_6 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_6 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_UPDATE_FIFO_TABLE_6 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_6 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x29e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_6 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SPU_OFFLOAD_SCRATCHPAD_6 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_6 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2ac8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_6 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2ad0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2adc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_6 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_6 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x2b20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b34 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_6 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2b38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_6 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b5f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_6 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2b60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_6 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x2b9f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ba0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bac },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_6 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2bb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_6 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x2bd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2be0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_6 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2be8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_6 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2bf0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TASK_IDX_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_6 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2c04 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_6 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2c08 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_6 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x2c0c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c0e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_6 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x2c10 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_COMPLETE_COMMON_RADIO_DATA_7 =
{
	320,
	{
		{ dump_RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY, set_RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_7 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_7 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x7fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_7 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_0_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xbf0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_1_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xdf0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_2_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_TX_COMPLETE_VALUE_7 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0xff0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_7 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_7 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_7 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_7 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_0_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_7 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_7 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_1_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_7 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_FLOW_RING_BUFFER_7 =
{
	16,
	{
		{ dump_RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT, set_RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT, 0x2a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_2_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RX_POST_FLOW_RING_BUFFER_7 =
{
	16,
	{
		{ dump_RDD_DHD_RX_POST_DESCRIPTOR_HWSPC, set_RDD_DHD_RX_POST_DESCRIPTOR_HWSPC, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_7 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2b7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_7 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bbf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_7 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x2bff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_7 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c3e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_IDX_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c3f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_7 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2c40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_7 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2c78 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_7 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2ca0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_7 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_7 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2ce0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FPM_REPLY_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_7 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x2d20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2d34 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_7 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2d38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_7 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2d40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d5f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_RX_COMPLETE_VALUE_7 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x2d60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_RX_POST_VALUE_7 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x2d70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_FLOW_RING_BUFFER_7 =
{
	8,
	{
		{ dump_RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32, set_RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_CPU_INT_ID_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2da0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_PCAP_CFG_7 =
{
	4,
	{
		{ dump_RDD_DHD_PCAP_CONFIG, set_RDD_DHD_PCAP_CONFIG, 0x2db0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_7 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x2ddf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_7 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2de0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2dfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_7 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2e10 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2e1c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2e20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e2c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_7 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2e30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_7 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x2e40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_7 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2e50 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2e58 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_7 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2e60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RX_POST_RING_SIZE_7 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x2e68 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_RING_SIZE_7 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x2e70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_RING_SIZE_7 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x2e78 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_7 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TASK_IDX_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2e8c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_7 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2e90 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_MIRRORING_MINIFPM_PARAMS_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2e98 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ea0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_7 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2ea4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_7 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2ea8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_7 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x2eac },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2eae },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_7 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x2eb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_AUX_INFO_CACHE_TABLE_8 =
{
	48,
	{
		{ dump_RDD_DHD_AUX_INFO_CACHE_ENTRY, set_RDD_DHD_AUX_INFO_CACHE_ENTRY, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_8 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_8 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xbfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FLOW_RING_CACHE_CTX_TABLE_8 =
{
	16,
	{
		{ dump_RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY, set_RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_8 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0xf00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_8 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_POST_COMMON_RADIO_DATA_8 =
{
	192,
	{
		{ dump_RDD_DHD_POST_COMMON_RADIO_ENTRY, set_RDD_DHD_POST_COMMON_RADIO_ENTRY, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_8 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_8 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_8 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x27fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_8 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_8 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_8 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_8 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x2bff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_8 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_IDX_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dbf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_8 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_8 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2df8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_UPDATE_FIFO_TABLE_8 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_8 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2fa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_8 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_8 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_TIMER_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_UPDATE_FIFO_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_8 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x31e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x31f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_8 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x31f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_8 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x339f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_8 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x33df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_CPU_INT_ID_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_MIRRORING_DISPATCHER_CREDIT_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_TX_COALESCE_BUFFER_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_8 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x3590 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x359c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_8 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x35a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x35cc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_8 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x35d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_8 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x35e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_8 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x35f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_TX_POST_VALUE_8 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x3600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_8 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x3710 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_8 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x3718 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_8 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x3720 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TASK_IDX_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x372c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_MIRRORING_MINIFPM_PARAMS_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3730 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_8 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x3738 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_8 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x373c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_8 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x3744 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3746 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_8 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x3748 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_PD_FIFO_TABLE_8 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_L2_HEADER_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_0_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_1_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_2_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_8 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x3d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FLOW_RING_CACHE_LKP_TABLE_8 =
{
	2,
	{
		{ dump_RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY, set_RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY, 0x3e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_9 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_9 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_9 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x5fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_9 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x7e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_9 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x9c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_9 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x9e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xbc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CRYPTO_RESPONSE_SESSION_STATS_SCRATCH_9 =
{
	128,
	{
		{ dump_RDD_CRYPTO_SESSION_SEQ_INFO, set_RDD_CRYPTO_SESSION_SEQ_INFO, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_9 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0xfbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_9 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0xffe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_9 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21bf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_9 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x21c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_9 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x21ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_9 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_9 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_9 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_9 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_9 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x24f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_9 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_PARAMS_TABLE_9 =
{
	56,
	{
		{ dump_RDD_SPU_RESPONSE_PARAMS, set_RDD_SPU_RESPONSE_PARAMS, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_SCRATCHPAD_9 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x25b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_9 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2620 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_9 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2640 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x265f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_9 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2674 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_9 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2678 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_IDX_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x269f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x26a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_DISPATCHER_CREDIT_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x26b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x26bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_9 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x26d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x26dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_9 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x26e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x26fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TASK_IDX_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x270c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_9 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2710 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_9 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x2720 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_9 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2730 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2738 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_9 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_9 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x274c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_9 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2750 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_9 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2758 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_9 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x275c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x275e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_9 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x275f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2760 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2764 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_9 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x2768 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_10 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_10 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT REPROCESSING_MCAST_PD_FIFO_TABLE_10 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x5c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_10 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x7c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_10 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x7fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_10 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MCAST_MAX_REPLICATION_FLAG_TABLE_10 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x9be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_10 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x9c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_10 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xbbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_10 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0xbbf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_10 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0xbc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_10 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0xbf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_10 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_10 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT REPROCESSING_MCAST_UPDATE_FIFO_TABLE_10 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_10 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x21a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_10 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x21c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT REPROCESSING_MCAST_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_10 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_10 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x23a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_10 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x23df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_10 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x23e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x23f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_10 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x23f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_IDX_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x259f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT REPROCESSING_MCAST_DISPATCHER_CREDIT_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_10 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x25e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MULTICAST0_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_10 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x278c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2790 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TASK_IDX_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x279c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_10 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x27a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_10 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x27b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_10 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x27c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_10 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x27d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_10 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x27dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x27e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_10 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x27e4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_10 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x27e8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_10 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x27f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27f2 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_10 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x27f3 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_10 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MULTICAST1_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MULTICAST_KEY_MASK_10 =
{
	4,
	{
		{ dump_RDD_MULTICAST_KEY_MASK_ENTRY, set_RDD_MULTICAST_KEY_MASK_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_10 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_10 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_10 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_10 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_PD_FIFO_TABLE_11 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_SCHEDULING_QUEUE_TABLE_11 =
{
	10,
	{
		{ dump_RDD_SCHEDULING_QUEUE_DESCRIPTOR, set_RDD_SCHEDULING_QUEUE_DESCRIPTOR, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_11 =
{
	1,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE_RESIDUE, set_RDD_RATE_LIMITER_PROFILE_RESIDUE, 0x7e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_11 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_11 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, set_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_PROFILE_TABLE_11 =
{
	4,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE, set_RDD_RATE_LIMITER_PROFILE, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_11 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, set_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_DCL_IMG_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_11 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING_4_TASKS_PACKET_BUFFER_11 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_11 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x1980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x19fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_SECONDARY_SCHEDULER_TABLE_11 =
{
	12,
	{
		{ dump_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, set_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, 0x1b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1bd4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_11 =
{
	8,
	{
		{ dump_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, set_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, 0x1bd8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_11 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x1be0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_11 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x1dc8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_BUDGET_VALID_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1dd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_11 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x1de0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_11 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x1e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_11 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x1f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_11 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_TX_QUEUE_DROP_TABLE_11 =
{
	8,
	{
		{ dump_RDD_PACKETS_AND_BYTES, set_RDD_PACKETS_AND_BYTES, 0x20c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_TM_FLOW_CNTR_TABLE_11 =
{
	1,
	{
		{ dump_RDD_TM_FLOW_CNTR_ENTRY, set_RDD_TM_FLOW_CNTR_ENTRY, 0x2240 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x22c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_AQM_QUEUE_TABLE_11 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_SCHEDULER_TABLE_11 =
{
	24,
	{
		{ dump_RDD_SCHEDULER_DESCRIPTOR, set_RDD_SCHEDULER_DESCRIPTOR, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MIRRORING_SCRATCH_11 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x24a8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_SCRATCHPAD_11 =
{
	8,
	{
		{ dump_RDD_BUFFER_CONG_Q_OCCUPANCY, set_RDD_BUFFER_CONG_Q_OCCUPANCY, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_TASK_DS_0_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_11 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x25a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_11 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_11 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x25fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_11 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_11 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_11 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_11 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_EXCEPTION_11 =
{
	1,
	{
		{ dump_RDD_TX_EXCEPTION_ENTRY, set_RDD_TX_EXCEPTION_ENTRY, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x26ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_11 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_FIRST_QUEUE_MAPPING_11 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_11 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_11 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_11 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_DQM_NOT_EMPTY_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x27f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_SCHEDULER_POOL_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_11 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2858 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT ETH_TM_FW_FLUSH_TABLE_11 =
{
	28,
	{
		{ dump_RDD_FW_FLUSH_ENTRY, set_RDD_FW_FLUSH_ENTRY, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x287c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_BUFFER_CONG_MGT_CFG_11 =
{
	48,
	{
		{ dump_RDD_BUFFER_CONG_MGT, set_RDD_BUFFER_CONG_MGT, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_AQM_QUEUE_TIMER_TABLE_11 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, set_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_DISPATCHER_CREDIT_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_11 =
{
	40,
	{
		{ dump_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, set_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_11 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_DCL_MULTIPLE_CNTR_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_11 =
{
	20,
	{
		{ dump_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, set_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TASK_IDX_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2974 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2978 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT ETH_TM_ENABLED_QUEUES_TABLE_11 =
{
	34,
	{
		{ dump_RDD_ENABLED_QUEUES_ENTRY, set_RDD_ENABLED_QUEUES_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_11 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x29a2 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a3 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_11 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_11 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x29a8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_11 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x29bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_TABLE_11 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_11 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x29e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_11 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x29f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_IDX_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29f6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29f7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_11 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x29f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_11 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29fa },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29fb },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_QUEUE_TABLE_11 =
{
	8,
	{
		{ dump_RDD_BBH_QUEUE_DESCRIPTOR, set_RDD_BBH_QUEUE_DESCRIPTOR, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_EGRESS_REPORT_COUNTER_TABLE_11 =
{
	8,
	{
		{ dump_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, set_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, 0x2a30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_11 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2a40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_11 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2a60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_DCL_DATA_BASE_11 =
{
	32,
	{
		{ dump_RDD_DCL_DATA, set_RDD_DCL_DATA, 0x2a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_11 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2aa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_11 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x2ab0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_11 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_11 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_11 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_ABS_COUNTER_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_PD_FIFO_TABLE_12 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_SCHEDULING_QUEUE_TABLE_12 =
{
	10,
	{
		{ dump_RDD_SCHEDULING_QUEUE_DESCRIPTOR, set_RDD_SCHEDULING_QUEUE_DESCRIPTOR, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_12 =
{
	1,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE_RESIDUE, set_RDD_RATE_LIMITER_PROFILE_RESIDUE, 0x7e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_12 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_12 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, set_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_PROFILE_TABLE_12 =
{
	4,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE, set_RDD_RATE_LIMITER_PROFILE, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_12 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, set_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_DCL_IMG_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_12 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING_4_TASKS_PACKET_BUFFER_12 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_12 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x1980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x19fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_SECONDARY_SCHEDULER_TABLE_12 =
{
	12,
	{
		{ dump_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, set_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, 0x1b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1bd4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_12 =
{
	8,
	{
		{ dump_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, set_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, 0x1bd8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_12 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x1be0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_12 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x1dc8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_BUDGET_VALID_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1dd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_12 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x1de0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_12 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x1e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_12 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x1f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_12 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_TX_QUEUE_DROP_TABLE_12 =
{
	8,
	{
		{ dump_RDD_PACKETS_AND_BYTES, set_RDD_PACKETS_AND_BYTES, 0x20c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_TM_FLOW_CNTR_TABLE_12 =
{
	1,
	{
		{ dump_RDD_TM_FLOW_CNTR_ENTRY, set_RDD_TM_FLOW_CNTR_ENTRY, 0x2240 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x22c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_AQM_QUEUE_TABLE_12 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_SCHEDULER_TABLE_12 =
{
	24,
	{
		{ dump_RDD_SCHEDULER_DESCRIPTOR, set_RDD_SCHEDULER_DESCRIPTOR, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MIRRORING_SCRATCH_12 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x24a8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_SCRATCHPAD_12 =
{
	8,
	{
		{ dump_RDD_BUFFER_CONG_Q_OCCUPANCY, set_RDD_BUFFER_CONG_Q_OCCUPANCY, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_TASK_DS_0_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_12 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x25a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_12 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_12 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x25fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_12 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_12 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_12 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_12 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_EXCEPTION_12 =
{
	1,
	{
		{ dump_RDD_TX_EXCEPTION_ENTRY, set_RDD_TX_EXCEPTION_ENTRY, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x26ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_12 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_FIRST_QUEUE_MAPPING_12 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_12 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_12 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_12 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_DQM_NOT_EMPTY_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x27f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_SCHEDULER_POOL_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_12 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2858 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT ETH_TM_FW_FLUSH_TABLE_12 =
{
	28,
	{
		{ dump_RDD_FW_FLUSH_ENTRY, set_RDD_FW_FLUSH_ENTRY, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x287c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_BUFFER_CONG_MGT_CFG_12 =
{
	48,
	{
		{ dump_RDD_BUFFER_CONG_MGT, set_RDD_BUFFER_CONG_MGT, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_AQM_QUEUE_TIMER_TABLE_12 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, set_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_DISPATCHER_CREDIT_TABLE_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_MODE_TO_NATC_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_12 =
{
	40,
	{
		{ dump_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, set_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_12 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_DCL_MULTIPLE_CNTR_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_12 =
{
	20,
	{
		{ dump_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, set_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TASK_IDX_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2974 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2978 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT ETH_TM_ENABLED_QUEUES_TABLE_12 =
{
	34,
	{
		{ dump_RDD_ENABLED_QUEUES_ENTRY, set_RDD_ENABLED_QUEUES_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_12 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x29a2 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a3 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_12 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_12 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x29a8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_12 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x29bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_TABLE_12 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_12 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x29e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPI_CFG_TABLE_12 =
{
	2,
	{
		{ dump_RDD_FPI_CFG, set_RDD_FPI_CFG, 0x29f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_IDX_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29f6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29f7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_12 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x29f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_12 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29fa },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29fb },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_QUEUE_TABLE_12 =
{
	8,
	{
		{ dump_RDD_BBH_QUEUE_DESCRIPTOR, set_RDD_BBH_QUEUE_DESCRIPTOR, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_EGRESS_REPORT_COUNTER_TABLE_12 =
{
	8,
	{
		{ dump_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, set_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, 0x2a30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_12 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2a40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_12 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2a60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_DCL_DATA_BASE_12 =
{
	32,
	{
		{ dump_RDD_DCL_DATA, set_RDD_DCL_DATA, 0x2a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_12 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2aa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_12 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x2ab0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_12 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_12 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_12 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_ABS_COUNTER_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_PD_FIFO_TABLE_13 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_SCHEDULING_QUEUE_TABLE_13 =
{
	10,
	{
		{ dump_RDD_SCHEDULING_QUEUE_DESCRIPTOR, set_RDD_SCHEDULING_QUEUE_DESCRIPTOR, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_13 =
{
	1,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE_RESIDUE, set_RDD_RATE_LIMITER_PROFILE_RESIDUE, 0x7e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_13 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_13 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, set_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_PROFILE_TABLE_13 =
{
	4,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE, set_RDD_RATE_LIMITER_PROFILE, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_13 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, set_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_TX_QUEUE_DROP_TABLE_13 =
{
	8,
	{
		{ dump_RDD_PACKETS_AND_BYTES, set_RDD_PACKETS_AND_BYTES, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_AQM_QUEUE_TABLE_13 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0xf00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_TM_FLOW_CNTR_TABLE_13 =
{
	1,
	{
		{ dump_RDD_TM_FLOW_CNTR_ENTRY, set_RDD_TM_FLOW_CNTR_ENTRY, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_SCHEDULER_TABLE_13 =
{
	24,
	{
		{ dump_RDD_SCHEDULER_DESCRIPTOR, set_RDD_SCHEDULER_DESCRIPTOR, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_13 =
{
	8,
	{
		{ dump_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, set_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, 0x10a8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_RATE_LIMITER_BUDGET_VALID_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x10b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_STACK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x10c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_TASK_DS_0_STACK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_13 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x11a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT COMMON_REPROCESSING_STACK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x11c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_DCL_IMG_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_13 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x1280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_SECONDARY_SCHEDULER_TABLE_13 =
{
	12,
	{
		{ dump_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, set_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, 0x1300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1354 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT MIRRORING_SCRATCH_13 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x1358 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT ETH_TM_FW_FLUSH_TABLE_13 =
{
	28,
	{
		{ dump_RDD_FW_FLUSH_ENTRY, set_RDD_FW_FLUSH_ENTRY, 0x1360 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x137c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_13 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x13c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_DISPATCHER_CREDIT_TABLE_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x13d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_DCL_MULTIPLE_CNTR_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x13dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_13 =
{
	20,
	{
		{ dump_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, set_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, 0x13e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TASK_IDX_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x13f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_ABS_RECYCLE_COUNTERS_13 =
{
	8,
	{
		{ dump_RDD_TX_ABS_RECYCLE_COUNTERS_ENTRY, set_RDD_TX_ABS_RECYCLE_COUNTERS_ENTRY, 0x13f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT COMMON_REPROCESSING_PD_FIFO_TABLE_13 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x1400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_SCRATCHPAD_13 =
{
	8,
	{
		{ dump_RDD_BUFFER_CONG_Q_OCCUPANCY, set_RDD_BUFFER_CONG_Q_OCCUPANCY, 0x1440 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_13 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x1480 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_13 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x14be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_DQM_NOT_EMPTY_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x14c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_13 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x14f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_SCHEDULER_POOL_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x14f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT TX_EXCEPTION_13 =
{
	1,
	{
		{ dump_RDD_TX_EXCEPTION_ENTRY, set_RDD_TX_EXCEPTION_ENTRY, 0x1558 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1559 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_FIRST_QUEUE_MAPPING_13 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x155a },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x155c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT CORE_IDX_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x155d },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x155e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x155f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_13 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x1560 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_BUFFER_CONG_MGT_CFG_13 =
{
	48,
	{
		{ dump_RDD_BUFFER_CONG_MGT, set_RDD_BUFFER_CONG_MGT, 0x1580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT COMMON_REPROCESSING_DISPATCHER_CREDIT_TABLE_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x15b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_AQM_QUEUE_TIMER_TABLE_13 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, set_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, 0x15c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_13 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x15f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_QUEUE_TABLE_13 =
{
	8,
	{
		{ dump_RDD_BBH_QUEUE_DESCRIPTOR, set_RDD_BBH_QUEUE_DESCRIPTOR, 0x1600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_EGRESS_REPORT_COUNTER_TABLE_13 =
{
	8,
	{
		{ dump_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, set_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, 0x1630 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_13 =
{
	40,
	{
		{ dump_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, set_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, 0x1640 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_13 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x1690 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x16a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT ETH_TM_ENABLED_QUEUES_TABLE_13 =
{
	34,
	{
		{ dump_RDD_ENABLED_QUEUES_ENTRY, set_RDD_ENABLED_QUEUES_ENTRY, 0x16c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_DCL_DATA_BASE_13 =
{
	32,
	{
		{ dump_RDD_DCL_DATA, set_RDD_DCL_DATA, 0x1700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_TABLE_13 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x1740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT COMMON_REPROCESSING_UPDATE_FIFO_TABLE_13 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x1780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_13 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x17c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM4918
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_ABS_COUNTER_TABLE_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1840 },
		{ 0, 0 },
	}
};
#endif

TABLE_STRUCT RUNNER_TABLES[NUMBER_OF_TABLES] =
{
#if defined BCM4918
	{ "SHARED_DEBUG_BUFFER", 1, CORE_0_INDEX, &SHARED_DEBUG_BUFFER, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING0_STACK", 1, CORE_0_INDEX, &PROCESSING0_STACK, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_TABLE", 1, CORE_0_INDEX, &VPORT_CFG_TABLE, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_0_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING1_STACK", 1, CORE_0_INDEX, &PROCESSING1_STACK, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_0_INDEX, &CPU_REASON_TO_METER_TABLE, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_0_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING2_STACK", 1, CORE_0_INDEX, &PROCESSING2_STACK, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_TABLE", 1, CORE_0_INDEX, &RX_MIRRORING_TABLE, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DOS_DROP_REASONS_CFG", 1, CORE_0_INDEX, &DOS_DROP_REASONS_CFG, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_0_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_0_INDEX, &LOOPBACK_WAN_FLOW_TABLE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_ID_TABLE", 1, CORE_0_INDEX, &CORE_ID_TABLE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING3_STACK", 1, CORE_0_INDEX, &PROCESSING3_STACK, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_0_INDEX, &LOOPBACK_QUEUE_TABLE, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "PRINTR_CNTR", 1, CORE_0_INDEX, &PRINTR_CNTR, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_0_INDEX, &LLQ_SELECTOR_ECN_MASK, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_EX_TABLE", 1, CORE_0_INDEX, &VPORT_CFG_EX_TABLE, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_DISABLE", 1, CORE_0_INDEX, &CSO_DISABLE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_IDX", 1, CORE_0_INDEX, &CORE_IDX, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING4_STACK", 1, CORE_0_INDEX, &PROCESSING4_STACK, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "PADDING_ZERO_BUFFER", 1, CORE_0_INDEX, &PADDING_ZERO_BUFFER, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_CFG_TABLE", 1, CORE_0_INDEX, &SCORE_CFG_TABLE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_0_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_STATUS_TABLE", 1, CORE_0_INDEX, &BUFMNG_STATUS_TABLE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING5_STACK", 1, CORE_0_INDEX, &PROCESSING5_STACK, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_0_INDEX, &CPU_METER_TO_POLICER_TABLE, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RADIO_CFG", 1, CORE_0_INDEX, &DHD_RADIO_CFG, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_0_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_0_INDEX, &DEBUG_PRINT_CORE_LOCK, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_HW_CFG", 1, CORE_0_INDEX, &DHD_HW_CFG, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MUTEX_TABLE", 1, CORE_0_INDEX, &MUTEX_TABLE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "NULL_BUFFER", 1, CORE_0_INDEX, &NULL_BUFFER, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING6_STACK", 1, CORE_0_INDEX, &PROCESSING6_STACK, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_0_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_0_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_0_INDEX, &INGRESS_FILTER_L2_REASON_TABLE, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "RSS_INDIRECTION_TABLE", 1, CORE_0_INDEX, &RSS_INDIRECTION_TABLE, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_0_INDEX, &BITS_CALC_MASKS_TABLE, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_0_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_0_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_GLOBAL_CFG", 1, CORE_0_INDEX, &FPM_GLOBAL_CFG, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_0_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_0_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING7_STACK", 1, CORE_0_INDEX, &PROCESSING7_STACK, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FPM_THRESHOLDS", 1, CORE_0_INDEX, &DHD_FPM_THRESHOLDS, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_0_INDEX, &FPI_MODE_TO_NATC_TABLE, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_TABLE", 1, CORE_0_INDEX, &DEBUG_PRINT_TABLE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_GENERIC_FIELDS", 1, CORE_0_INDEX, &TCAM_GENERIC_FIELDS, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "SYSTEM_CONFIGURATION", 1, CORE_0_INDEX, &SYSTEM_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_0_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "GDX_PARAMS_TABLE", 1, CORE_0_INDEX, &GDX_PARAMS_TABLE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TASK_IDX", 1, CORE_0_INDEX, &TASK_IDX, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_0_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_0_INDEX, &RX_MIRRORING_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_0_INDEX, &TX_MIRRORING_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_0_INDEX, &FW_ERROR_VECTOR_TABLE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_CFG_TABLE", 1, CORE_0_INDEX, &FPI_CFG_TABLE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SRAM_DUMMY_STORE", 1, CORE_0_INDEX, &SRAM_DUMMY_STORE, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_0_INDEX, &TCAM_TABLE_CFG_TABLE, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_FLOW_TABLE", 1, CORE_0_INDEX, &RX_FLOW_TABLE, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "POLICER_PARAMS_TABLE", 1, CORE_0_INDEX, &POLICER_PARAMS_TABLE, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_0_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_0_INDEX, &INGRESS_FILTER_PROFILE_TABLE, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_REASM_TUPLE_TABLE", 1, CORE_1_INDEX, &IP_REASM_TUPLE_TABLE_1, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "SHARED_DEBUG_BUFFER", 1, CORE_1_INDEX, &SHARED_DEBUG_BUFFER_1, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING0_STACK", 1, CORE_1_INDEX, &PROCESSING0_STACK_1, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER", 1, CORE_1_INDEX, &GENERAL_TIMER_1, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING1_STACK", 1, CORE_1_INDEX, &PROCESSING1_STACK_1, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_TABLE", 1, CORE_1_INDEX, &VPORT_CFG_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_1_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING2_STACK", 1, CORE_1_INDEX, &PROCESSING2_STACK_1, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_REASSEMBLY_STACK", 1, CORE_1_INDEX, &IP_REASSEMBLY_STACK_1, 96, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_1_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_1, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_1_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_1, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING3_STACK", 1, CORE_1_INDEX, &PROCESSING3_STACK_1, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_REASM_CONTEXT_ENTRY", 1, CORE_1_INDEX, &IP_REASM_CONTEXT_ENTRY_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_CFG_TABLE", 1, CORE_1_INDEX, &SCORE_CFG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_STATUS_TABLE", 1, CORE_1_INDEX, &BUFMNG_STATUS_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING4_STACK", 1, CORE_1_INDEX, &PROCESSING4_STACK_1, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_STACK", 1, CORE_1_INDEX, &GENERAL_TIMER_STACK_1, 72, 1, 1 },
#endif
#if defined BCM4918
	{ "NULL_BUFFER", 1, CORE_1_INDEX, &NULL_BUFFER_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_1_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RADIO_CFG", 1, CORE_1_INDEX, &DHD_RADIO_CFG_1, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING5_STACK", 1, CORE_1_INDEX, &PROCESSING5_STACK_1, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_REASM_PD_FIFO_TABLE", 1, CORE_1_INDEX, &IP_REASM_PD_FIFO_TABLE_1, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_1_INDEX, &CPU_REASON_TO_METER_TABLE_1, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING6_STACK", 1, CORE_1_INDEX, &PROCESSING6_STACK_1, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_1_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_1, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_TABLE", 1, CORE_1_INDEX, &RX_MIRRORING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DOS_DROP_REASONS_CFG", 1, CORE_1_INDEX, &DOS_DROP_REASONS_CFG_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING7_STACK", 1, CORE_1_INDEX, &PROCESSING7_STACK_1, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_1_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_1_INDEX, &GENERAL_TIMER_ACTION_VEC_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_1_INDEX, &LOOPBACK_QUEUE_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_1_INDEX, &LOOPBACK_WAN_FLOW_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_ID_TABLE", 1, CORE_1_INDEX, &CORE_ID_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_REASM_TIMER_INFO_TABLE", 1, CORE_1_INDEX, &IP_REASM_TIMER_INFO_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SYSTEM_CONFIGURATION", 1, CORE_1_INDEX, &SYSTEM_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RSS_INDIRECTION_TABLE", 1, CORE_1_INDEX, &RSS_INDIRECTION_TABLE_1, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_EX_TABLE", 1, CORE_1_INDEX, &VPORT_CFG_EX_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "PRINTR_CNTR", 1, CORE_1_INDEX, &PRINTR_CNTR_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_1_INDEX, &LLQ_SELECTOR_ECN_MASK_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PADDING_ZERO_BUFFER", 1, CORE_1_INDEX, &PADDING_ZERO_BUFFER_1, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_1_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_1, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_REASM_UPDATE_FIFO_TABLE", 1, CORE_1_INDEX, &IP_REASM_UPDATE_FIFO_TABLE_1, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_HW_CFG", 1, CORE_1_INDEX, &DHD_HW_CFG_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MUTEX_TABLE", 1, CORE_1_INDEX, &MUTEX_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_REASM_CONTEXT_DDR_ADDR", 1, CORE_1_INDEX, &IP_REASM_CONTEXT_DDR_ADDR_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_FLOW_TABLE", 1, CORE_1_INDEX, &RX_FLOW_TABLE_1, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "POLICER_PARAMS_TABLE", 1, CORE_1_INDEX, &POLICER_PARAMS_TABLE_1, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_REASM_SCRATCHPAD", 1, CORE_1_INDEX, &IP_REASM_SCRATCHPAD_1, 256, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_1_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_1, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_1_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_DISABLE", 1, CORE_1_INDEX, &CSO_DISABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_REASM_PREPEND_DATA", 1, CORE_1_INDEX, &IP_REASM_PREPEND_DATA_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_1_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_1_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_1_INDEX, &INGRESS_FILTER_PROFILE_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_1_INDEX, &CPU_METER_TO_POLICER_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_GLOBAL_CFG", 1, CORE_1_INDEX, &FPM_GLOBAL_CFG_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_1_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_1_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_IDX", 1, CORE_1_INDEX, &CORE_IDX_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_REASM_DISPATCHER_CREDIT_TABLE", 1, CORE_1_INDEX, &IP_REASM_DISPATCHER_CREDIT_TABLE_1, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_1_INDEX, &FPI_MODE_TO_NATC_TABLE_1, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_1_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TASK_IDX", 1, CORE_1_INDEX, &TASK_IDX_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_1_INDEX, &BITS_CALC_MASKS_TABLE_1, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FPM_THRESHOLDS", 1, CORE_1_INDEX, &DHD_FPM_THRESHOLDS_1, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_1_INDEX, &RX_MIRRORING_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_TABLE", 1, CORE_1_INDEX, &DEBUG_PRINT_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_GENERIC_FIELDS", 1, CORE_1_INDEX, &TCAM_GENERIC_FIELDS_1, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "GDX_PARAMS_TABLE", 1, CORE_1_INDEX, &GDX_PARAMS_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_1_INDEX, &TX_MIRRORING_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_CFG_TABLE", 1, CORE_1_INDEX, &FPI_CFG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_1_INDEX, &DEBUG_PRINT_CORE_LOCK_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_1_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SRAM_DUMMY_STORE", 1, CORE_1_INDEX, &SRAM_DUMMY_STORE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_1_INDEX, &TCAM_TABLE_CFG_TABLE_1, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_1_INDEX, &FW_ERROR_VECTOR_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SHARED_DEBUG_BUFFER", 1, CORE_2_INDEX, &SHARED_DEBUG_BUFFER_2, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING0_STACK", 1, CORE_2_INDEX, &PROCESSING0_STACK_2, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RXQ_SCRATCH_TABLE", 1, CORE_2_INDEX, &CPU_RXQ_SCRATCH_TABLE_2, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_SCRATCHPAD", 1, CORE_2_INDEX, &CPU_RX_SCRATCHPAD_2, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING1_STACK", 1, CORE_2_INDEX, &PROCESSING1_STACK_2, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER", 1, CORE_2_INDEX, &GENERAL_TIMER_2, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING2_STACK", 1, CORE_2_INDEX, &PROCESSING2_STACK_2, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_CSO_STACK", 1, CORE_2_INDEX, &CPU_RX_CSO_STACK_2, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING3_STACK", 1, CORE_2_INDEX, &PROCESSING3_STACK_2, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_TABLE", 1, CORE_2_INDEX, &VPORT_CFG_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_2_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING4_STACK", 1, CORE_2_INDEX, &PROCESSING4_STACK_2, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_STACK", 1, CORE_2_INDEX, &GENERAL_TIMER_STACK_2, 72, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_2_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_AUX_INT_SCRATCHPAD", 1, CORE_2_INDEX, &CPU_RX_AUX_INT_SCRATCHPAD_2, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "IPV4_HOST_ADDRESS_TABLE", 1, CORE_2_INDEX, &IPV4_HOST_ADDRESS_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_2_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_2, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING5_STACK", 1, CORE_2_INDEX, &PROCESSING5_STACK_2, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_2_INDEX, &CPU_REASON_TO_METER_TABLE_2, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_2_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_2, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING6_STACK", 1, CORE_2_INDEX, &PROCESSING6_STACK_2, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "IPV6_HOST_ADDRESS_CRC_TABLE", 1, CORE_2_INDEX, &IPV6_HOST_ADDRESS_CRC_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_TABLE", 1, CORE_2_INDEX, &RX_MIRRORING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DOS_DROP_REASONS_CFG", 1, CORE_2_INDEX, &DOS_DROP_REASONS_CFG_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING7_STACK", 1, CORE_2_INDEX, &PROCESSING7_STACK_2, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_2_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_2_INDEX, &GENERAL_TIMER_ACTION_VEC_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_2_INDEX, &LOOPBACK_QUEUE_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_2_INDEX, &LOOPBACK_WAN_FLOW_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_ID_TABLE", 1, CORE_2_INDEX, &CORE_ID_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_FLOW_TABLE", 1, CORE_2_INDEX, &RX_FLOW_TABLE_2, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "POLICER_PARAMS_TABLE", 1, CORE_2_INDEX, &POLICER_PARAMS_TABLE_2, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_XPM_PD_FIFO_TABLE", 1, CORE_2_INDEX, &CPU_RX_XPM_PD_FIFO_TABLE_2, 12, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_EX_TABLE", 1, CORE_2_INDEX, &VPORT_CFG_EX_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "PRINTR_CNTR", 1, CORE_2_INDEX, &PRINTR_CNTR_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_2_INDEX, &LLQ_SELECTOR_ECN_MASK_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RING_INTERRUPT_COUNTER_TABLE", 1, CORE_2_INDEX, &CPU_RING_INTERRUPT_COUNTER_TABLE_2, 24, 1, 1 },
#endif
#if defined BCM4918
	{ "PADDING_ZERO_BUFFER", 1, CORE_2_INDEX, &PADDING_ZERO_BUFFER_2, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_CFG_TABLE", 1, CORE_2_INDEX, &SCORE_CFG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_2_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_DESCRIPTOR_TABLE", 1, CORE_2_INDEX, &BUFMNG_DESCRIPTOR_TABLE_2, 20, 1, 1 },
#endif
#if defined BCM4918
	{ "NULL_BUFFER", 1, CORE_2_INDEX, &NULL_BUFFER_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_LOCAL_SCRATCH", 1, CORE_2_INDEX, &CPU_RX_LOCAL_SCRATCH_2, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_CONTEXT_TABLE", 1, CORE_2_INDEX, &CSO_CONTEXT_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TC_TO_CPU_RXQ", 1, CORE_2_INDEX, &TC_TO_CPU_RXQ_2, 80, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_STACK", 1, CORE_2_INDEX, &CPU_RX_STACK_2, 176, 1, 1 },
#endif
#if defined BCM4918
	{ "EXC_TC_TO_CPU_RXQ", 1, CORE_2_INDEX, &EXC_TC_TO_CPU_RXQ_2, 80, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_2_INDEX, &INGRESS_FILTER_PROFILE_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_CSO_UPDATE_FIFO_TABLE", 1, CORE_2_INDEX, &CPU_RX_CSO_UPDATE_FIFO_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_2_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_2, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_XPM_UPDATE_FIFO_TABLE", 1, CORE_2_INDEX, &CPU_RX_XPM_UPDATE_FIFO_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_STATUS_TABLE", 1, CORE_2_INDEX, &BUFMNG_STATUS_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_CSO_PD_FIFO_TABLE", 1, CORE_2_INDEX, &CPU_RX_CSO_PD_FIFO_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_TO_TC", 1, CORE_2_INDEX, &CPU_REASON_TO_TC_2, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RXQ_DATA_BUF_TYPE_TABLE", 1, CORE_2_INDEX, &CPU_RXQ_DATA_BUF_TYPE_TABLE_2, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RADIO_CFG", 1, CORE_2_INDEX, &DHD_RADIO_CFG_2, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_2_INDEX, &CPU_METER_TO_POLICER_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_HW_CFG", 1, CORE_2_INDEX, &DHD_HW_CFG_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MUTEX_TABLE", 1, CORE_2_INDEX, &MUTEX_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SYSTEM_CONFIGURATION", 1, CORE_2_INDEX, &SYSTEM_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_2_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_DISABLE", 1, CORE_2_INDEX, &CSO_DISABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_2_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "RSS_INDIRECTION_TABLE", 1, CORE_2_INDEX, &RSS_INDIRECTION_TABLE_2, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_2_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "RNR_WR_TEST_START", 1, CORE_2_INDEX, &RNR_WR_TEST_START_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_GLOBAL_CFG", 1, CORE_2_INDEX, &FPM_GLOBAL_CFG_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_2_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_2_INDEX, &BITS_CALC_MASKS_TABLE_2, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_CSO_DISPATCHER_CREDIT_TABLE", 1, CORE_2_INDEX, &CPU_RX_CSO_DISPATCHER_CREDIT_TABLE_2, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_2_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BCM_SPDSVC_STREAM_RX_TS_TABLE", 1, CORE_2_INDEX, &BCM_SPDSVC_STREAM_RX_TS_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_2_INDEX, &FPI_MODE_TO_NATC_TABLE_2, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_2_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RNR_WR_TEST_FROM", 1, CORE_2_INDEX, &RNR_WR_TEST_FROM_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RING_DESCRIPTORS_TABLE", 1, CORE_2_INDEX, &CPU_RING_DESCRIPTORS_TABLE_2, 30, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FPM_THRESHOLDS", 1, CORE_2_INDEX, &DHD_FPM_THRESHOLDS_2, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "RNR_WR_TEST_TO", 1, CORE_2_INDEX, &RNR_WR_TEST_TO_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_INTERRUPT_COALESCING_TABLE", 1, CORE_2_INDEX, &CPU_INTERRUPT_COALESCING_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_CPU_OBJ", 1, CORE_2_INDEX, &VPORT_TO_CPU_OBJ_2, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_IDX", 1, CORE_2_INDEX, &CORE_IDX_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_TABLE", 1, CORE_2_INDEX, &DEBUG_PRINT_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_GENERIC_FIELDS", 1, CORE_2_INDEX, &TCAM_GENERIC_FIELDS_2, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_2_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_2, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "RNR_WR_TEST_ADDR", 1, CORE_2_INDEX, &RNR_WR_TEST_ADDR_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "GDX_PARAMS_TABLE", 1, CORE_2_INDEX, &GDX_PARAMS_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_INTERRUPT_SCRATCH", 1, CORE_2_INDEX, &CPU_RX_INTERRUPT_SCRATCH_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_2_INDEX, &FW_ERROR_VECTOR_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TASK_IDX", 1, CORE_2_INDEX, &TASK_IDX_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_2_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_TELEMETRY_BUFFER_LOCATION", 1, CORE_2_INDEX, &CPU_RX_TELEMETRY_BUFFER_LOCATION_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_2_INDEX, &DEBUG_PRINT_CORE_LOCK_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_2_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_2_INDEX, &RX_MIRRORING_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_2_INDEX, &TX_MIRRORING_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_CFG_TABLE", 1, CORE_2_INDEX, &FPI_CFG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SRAM_DUMMY_STORE", 1, CORE_2_INDEX, &SRAM_DUMMY_STORE_2, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_2_INDEX, &TCAM_TABLE_CFG_TABLE_2, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_TX_SCRATCHPAD", 1, CORE_3_INDEX, &CPU_TX_SCRATCHPAD_3, 416, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_FLOW_TABLE", 1, CORE_3_INDEX, &RX_FLOW_TABLE_3, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING0_STACK", 1, CORE_3_INDEX, &PROCESSING0_STACK_3, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER", 1, CORE_3_INDEX, &GENERAL_TIMER_3, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_3_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_3, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "SHARED_DEBUG_BUFFER", 1, CORE_3_INDEX, &SHARED_DEBUG_BUFFER_3, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING1_STACK", 1, CORE_3_INDEX, &PROCESSING1_STACK_3, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_TABLE", 1, CORE_3_INDEX, &VPORT_CFG_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_INT_INTERRUPT_SCRATCH", 1, CORE_3_INDEX, &CPU_INT_INTERRUPT_SCRATCH_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING2_STACK", 1, CORE_3_INDEX, &PROCESSING2_STACK_3, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "SG_DESC_TABLE", 1, CORE_3_INDEX, &SG_DESC_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_3_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_3, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING3_STACK", 1, CORE_3_INDEX, &PROCESSING3_STACK_3, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_STACK", 1, CORE_3_INDEX, &GENERAL_TIMER_STACK_3, 72, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TX_FLOW_ENABLE_TABLE", 1, CORE_3_INDEX, &VPORT_TX_FLOW_ENABLE_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RECYCLE_INTERRUPT_COALESCING_TABLE", 1, CORE_3_INDEX, &CPU_RECYCLE_INTERRUPT_COALESCING_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_STATUS_TABLE", 1, CORE_3_INDEX, &BUFMNG_STATUS_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING4_STACK", 1, CORE_3_INDEX, &PROCESSING4_STACK_3, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_3_INDEX, &CPU_REASON_TO_METER_TABLE_3, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_3_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_3, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING5_STACK", 1, CORE_3_INDEX, &PROCESSING5_STACK_3, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_TABLE", 1, CORE_3_INDEX, &RX_MIRRORING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DOS_DROP_REASONS_CFG", 1, CORE_3_INDEX, &DOS_DROP_REASONS_CFG_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_3_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_3_INDEX, &GENERAL_TIMER_ACTION_VEC_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING6_STACK", 1, CORE_3_INDEX, &PROCESSING6_STACK_3, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_3_INDEX, &LOOPBACK_QUEUE_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_3_INDEX, &LOOPBACK_WAN_FLOW_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_ID_TABLE", 1, CORE_3_INDEX, &CORE_ID_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_EX_TABLE", 1, CORE_3_INDEX, &VPORT_CFG_EX_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "PRINTR_CNTR", 1, CORE_3_INDEX, &PRINTR_CNTR_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_3_INDEX, &LLQ_SELECTOR_ECN_MASK_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING7_STACK", 1, CORE_3_INDEX, &PROCESSING7_STACK_3, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "PADDING_ZERO_BUFFER", 1, CORE_3_INDEX, &PADDING_ZERO_BUFFER_3, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_3_INDEX, &CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "QUEUE_THRESHOLD_VECTOR", 1, CORE_3_INDEX, &QUEUE_THRESHOLD_VECTOR_3, 14, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_3_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "QM_QUEUE_TO_TX_FLOW_TABLE_PTR_TABLE", 1, CORE_3_INDEX, &QM_QUEUE_TO_TX_FLOW_TABLE_PTR_TABLE_3, 160, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RECYCLE_STACK", 1, CORE_3_INDEX, &CPU_RECYCLE_STACK_3, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RADIO_CFG", 1, CORE_3_INDEX, &DHD_RADIO_CFG_3, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_3_INDEX, &CPU_METER_TO_POLICER_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_HW_CFG", 1, CORE_3_INDEX, &DHD_HW_CFG_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_3_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_CFG_TABLE", 1, CORE_3_INDEX, &SCORE_CFG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_3_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_DISABLE", 1, CORE_3_INDEX, &CSO_DISABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_TX_RING_DESCRIPTOR_TABLE", 1, CORE_3_INDEX, &CPU_TX_RING_DESCRIPTOR_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "POLICER_PARAMS_TABLE", 1, CORE_3_INDEX, &POLICER_PARAMS_TABLE_3, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_TX_0_STACK", 1, CORE_3_INDEX, &CPU_TX_0_STACK_3, 224, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_3_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "RSS_INDIRECTION_TABLE", 1, CORE_3_INDEX, &RSS_INDIRECTION_TABLE_3, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RECYCLE_SRAM_PD_FIFO", 1, CORE_3_INDEX, &CPU_RECYCLE_SRAM_PD_FIFO_3, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_TX_1_STACK", 1, CORE_3_INDEX, &CPU_TX_1_STACK_3, 224, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_GLOBAL_CFG", 1, CORE_3_INDEX, &FPM_GLOBAL_CFG_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MUTEX_TABLE", 1, CORE_3_INDEX, &MUTEX_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_3_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_3_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_IDX", 1, CORE_3_INDEX, &CORE_IDX_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE", 1, CORE_3_INDEX, &CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_3, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_3_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE", 1, CORE_3_INDEX, &CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_3, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_3_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_3_INDEX, &INGRESS_FILTER_PROFILE_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "RING_CPU_TX_DESCRIPTOR_DATA_TABLE", 1, CORE_3_INDEX, &RING_CPU_TX_DESCRIPTOR_DATA_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_3_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_3_INDEX, &FPI_MODE_TO_NATC_TABLE_3, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FPM_THRESHOLDS", 1, CORE_3_INDEX, &DHD_FPM_THRESHOLDS_3, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "TASK_IDX", 1, CORE_3_INDEX, &TASK_IDX_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_3_INDEX, &BITS_CALC_MASKS_TABLE_3, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_3_INDEX, &CPU_RECYCLE_RING_DESCRIPTOR_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE", 1, CORE_3_INDEX, &CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RECYCLE_INTERRUPT_SCRATCH", 1, CORE_3_INDEX, &CPU_RECYCLE_INTERRUPT_SCRATCH_3, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "NULL_BUFFER", 1, CORE_3_INDEX, &NULL_BUFFER_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SG_CONTEXT_TABLE", 1, CORE_3_INDEX, &SG_CONTEXT_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_TX_SYNC_FIFO_TABLE", 1, CORE_3_INDEX, &CPU_TX_SYNC_FIFO_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_TABLE", 1, CORE_3_INDEX, &DEBUG_PRINT_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_GENERIC_FIELDS", 1, CORE_3_INDEX, &TCAM_GENERIC_FIELDS_3, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "SYSTEM_CONFIGURATION", 1, CORE_3_INDEX, &SYSTEM_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_3_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_3, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "GDX_PARAMS_TABLE", 1, CORE_3_INDEX, &GDX_PARAMS_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_3_INDEX, &RX_MIRRORING_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE", 1, CORE_3_INDEX, &CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_TX_RING_INDICES_VALUES_TABLE", 1, CORE_3_INDEX, &CPU_TX_RING_INDICES_VALUES_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_3_INDEX, &FW_ERROR_VECTOR_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_3_INDEX, &TX_MIRRORING_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_3_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RECYCLE_SHADOW_RD_IDX", 1, CORE_3_INDEX, &CPU_RECYCLE_SHADOW_RD_IDX_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_3_INDEX, &DEBUG_PRINT_CORE_LOCK_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_3_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_CFG_TABLE", 1, CORE_3_INDEX, &FPI_CFG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SRAM_DUMMY_STORE", 1, CORE_3_INDEX, &SRAM_DUMMY_STORE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RECYCLE_SHADOW_WR_IDX", 1, CORE_3_INDEX, &CPU_RECYCLE_SHADOW_WR_IDX_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RECYCLE_NEXT_PTR_TABLE", 1, CORE_3_INDEX, &CPU_RECYCLE_NEXT_PTR_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_3_INDEX, &TCAM_TABLE_CFG_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_PD_FIFO_TABLE", 1, CORE_4_INDEX, &SQ_TM_PD_FIFO_TABLE_4, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "SHARED_DEBUG_BUFFER", 1, CORE_4_INDEX, &SHARED_DEBUG_BUFFER_4, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING0_STACK", 1, CORE_4_INDEX, &PROCESSING0_STACK_4, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_RATE_LIMITER_PROFILE_TABLE", 1, CORE_4_INDEX, &SQ_TM_RATE_LIMITER_PROFILE_TABLE_4, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING1_STACK", 1, CORE_4_INDEX, &PROCESSING1_STACK_4, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "SERVICE_QUEUES_STACK", 1, CORE_4_INDEX, &SERVICE_QUEUES_STACK_4, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING2_STACK", 1, CORE_4_INDEX, &PROCESSING2_STACK_4, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_DCL_IMG", 1, CORE_4_INDEX, &SQ_TM_DCL_IMG_4, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING3_STACK", 1, CORE_4_INDEX, &PROCESSING3_STACK_4, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER", 1, CORE_4_INDEX, &GENERAL_TIMER_4, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING4_STACK", 1, CORE_4_INDEX, &PROCESSING4_STACK_4, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_TABLE", 1, CORE_4_INDEX, &VPORT_CFG_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_4_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_4_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_4, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING5_STACK", 1, CORE_4_INDEX, &PROCESSING5_STACK_4, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_STACK", 1, CORE_4_INDEX, &GENERAL_TIMER_STACK_4, 72, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_CFG_TABLE", 1, CORE_4_INDEX, &SCORE_CFG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_RATE_LIMITER_BUDGET_VALID", 1, CORE_4_INDEX, &SQ_TM_RATE_LIMITER_BUDGET_VALID_4, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE", 1, CORE_4_INDEX, &SQ_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_4, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING6_STACK", 1, CORE_4_INDEX, &PROCESSING6_STACK_4, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_AQM_QUEUE_TABLE", 1, CORE_4_INDEX, &SQ_TM_AQM_QUEUE_TABLE_4, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING7_STACK", 1, CORE_4_INDEX, &PROCESSING7_STACK_4, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_4_INDEX, &CPU_REASON_TO_METER_TABLE_4, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_4_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_4, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_SCHEDULING_QUEUE_TABLE", 1, CORE_4_INDEX, &SQ_TM_SCHEDULING_QUEUE_TABLE_4, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFFER_CONG_SCRATCHPAD", 1, CORE_4_INDEX, &BUFFER_CONG_SCRATCHPAD_4, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_TABLE", 1, CORE_4_INDEX, &RX_MIRRORING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DOS_DROP_REASONS_CFG", 1, CORE_4_INDEX, &DOS_DROP_REASONS_CFG_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_4_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_4_INDEX, &GENERAL_TIMER_ACTION_VEC_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE", 1, CORE_4_INDEX, &SQ_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_4, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE", 1, CORE_4_INDEX, &SQ_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_4, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_FLOW_TABLE", 1, CORE_4_INDEX, &RX_FLOW_TABLE_4, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "POLICER_PARAMS_TABLE", 1, CORE_4_INDEX, &POLICER_PARAMS_TABLE_4, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_4_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_4_INDEX, &LOOPBACK_QUEUE_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_FIRST_QUEUE_MAPPING", 1, CORE_4_INDEX, &SQ_TM_FIRST_QUEUE_MAPPING_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_4_INDEX, &INGRESS_FILTER_PROFILE_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_TX_QUEUE_DROP_TABLE", 1, CORE_4_INDEX, &SQ_TM_TX_QUEUE_DROP_TABLE_4, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_EX_TABLE", 1, CORE_4_INDEX, &VPORT_CFG_EX_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_4_INDEX, &LOOPBACK_WAN_FLOW_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_ID_TABLE", 1, CORE_4_INDEX, &CORE_ID_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PADDING_ZERO_BUFFER", 1, CORE_4_INDEX, &PADDING_ZERO_BUFFER_4, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "NULL_BUFFER", 1, CORE_4_INDEX, &NULL_BUFFER_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFFER_CONG_DQM_NOT_EMPTY", 1, CORE_4_INDEX, &BUFFER_CONG_DQM_NOT_EMPTY_4, 13, 1, 1 },
#endif
#if defined BCM4918
	{ "AQM_SQ_BITMAP", 1, CORE_4_INDEX, &AQM_SQ_BITMAP_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SYSTEM_CONFIGURATION", 1, CORE_4_INDEX, &SYSTEM_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_BUFFER_CONG_MGT_CFG", 1, CORE_4_INDEX, &SQ_BUFFER_CONG_MGT_CFG_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SERVICE_QUEUES_SCRATCHPAD", 1, CORE_4_INDEX, &SERVICE_QUEUES_SCRATCHPAD_4, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_ENABLED_QUEUES_TABLE", 1, CORE_4_INDEX, &SQ_TM_ENABLED_QUEUES_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PRINTR_CNTR", 1, CORE_4_INDEX, &PRINTR_CNTR_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_4_INDEX, &LLQ_SELECTOR_ECN_MASK_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MUTEX_TABLE", 1, CORE_4_INDEX, &MUTEX_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_4_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_4, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_4_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_UPDATE_FIFO_TABLE", 1, CORE_4_INDEX, &SQ_TM_UPDATE_FIFO_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_4_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_4, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_DCL_DATA_BASE", 1, CORE_4_INDEX, &SQ_TM_DCL_DATA_BASE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_STATUS_TABLE", 1, CORE_4_INDEX, &BUFMNG_STATUS_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_BUFMNG_STATUS_TABLE", 1, CORE_4_INDEX, &SQ_TM_BUFMNG_STATUS_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RADIO_CFG", 1, CORE_4_INDEX, &DHD_RADIO_CFG_4, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_4_INDEX, &CPU_METER_TO_POLICER_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_FW_FLUSH_TABLE", 1, CORE_4_INDEX, &SQ_TM_FW_FLUSH_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_4_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_4_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_DISABLE", 1, CORE_4_INDEX, &CSO_DISABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_SCHEDULER_TABLE", 1, CORE_4_INDEX, &SQ_TM_SCHEDULER_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_4_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_4_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_IDX", 1, CORE_4_INDEX, &CORE_IDX_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_HW_CFG", 1, CORE_4_INDEX, &DHD_HW_CFG_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_4_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_SCHEDULER_POOL", 1, CORE_4_INDEX, &SQ_TM_SCHEDULER_POOL_4, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_AQM_QUEUE_TIMER_TABLE", 1, CORE_4_INDEX, &SQ_TM_AQM_QUEUE_TIMER_TABLE_4, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_4_INDEX, &FPI_MODE_TO_NATC_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_UPDATE_FIFO_START_INDEX", 1, CORE_4_INDEX, &SQ_TM_UPDATE_FIFO_START_INDEX_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_PI2_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_4_INDEX, &SQ_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TASK_IDX", 1, CORE_4_INDEX, &TASK_IDX_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_4_INDEX, &RX_MIRRORING_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_4_INDEX, &TX_MIRRORING_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RSS_INDIRECTION_TABLE", 1, CORE_4_INDEX, &RSS_INDIRECTION_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_SECONDARY_SCHEDULER_TABLE", 1, CORE_4_INDEX, &SQ_TM_SECONDARY_SCHEDULER_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_CFG_TABLE", 1, CORE_4_INDEX, &FPI_CFG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_4_INDEX, &DEBUG_PRINT_CORE_LOCK_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_4_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_4_INDEX, &BITS_CALC_MASKS_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "SQ_TM_DISPATCHER_CREDIT_TABLE", 1, CORE_4_INDEX, &SQ_TM_DISPATCHER_CREDIT_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SRAM_DUMMY_STORE", 1, CORE_4_INDEX, &SRAM_DUMMY_STORE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_GLOBAL_CFG", 1, CORE_4_INDEX, &FPM_GLOBAL_CFG_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SERVICE_QUEUES_AQM_TIMER_DISPATCHER_CREDIT_TABLE", 1, CORE_4_INDEX, &SERVICE_QUEUES_AQM_TIMER_DISPATCHER_CREDIT_TABLE_4, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_4_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FPM_THRESHOLDS", 1, CORE_4_INDEX, &DHD_FPM_THRESHOLDS_4, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_TABLE", 1, CORE_4_INDEX, &DEBUG_PRINT_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_GENERIC_FIELDS", 1, CORE_4_INDEX, &TCAM_GENERIC_FIELDS_4, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "GDX_PARAMS_TABLE", 1, CORE_4_INDEX, &GDX_PARAMS_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_4_INDEX, &FW_ERROR_VECTOR_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_4_INDEX, &TCAM_TABLE_CFG_TABLE_4, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "SHARED_DEBUG_BUFFER", 1, CORE_5_INDEX, &SHARED_DEBUG_BUFFER_5, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING0_STACK", 1, CORE_5_INDEX, &PROCESSING0_STACK_5, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_FRAGMENTATION_STACK", 1, CORE_5_INDEX, &IP_FRAGMENTATION_STACK_5, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING1_STACK", 1, CORE_5_INDEX, &PROCESSING1_STACK_5, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_TABLE", 1, CORE_5_INDEX, &VPORT_CFG_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_5_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING2_STACK", 1, CORE_5_INDEX, &PROCESSING2_STACK_5, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_FRAG_PD_FIFO_TABLE", 1, CORE_5_INDEX, &IP_FRAG_PD_FIFO_TABLE_5, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_5_INDEX, &CPU_REASON_TO_METER_TABLE_5, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING3_STACK", 1, CORE_5_INDEX, &PROCESSING3_STACK_5, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_5_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_5, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_TABLE", 1, CORE_5_INDEX, &RX_MIRRORING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DOS_DROP_REASONS_CFG", 1, CORE_5_INDEX, &DOS_DROP_REASONS_CFG_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING4_STACK", 1, CORE_5_INDEX, &PROCESSING4_STACK_5, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_5_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_5_INDEX, &LOOPBACK_WAN_FLOW_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_ID_TABLE", 1, CORE_5_INDEX, &CORE_ID_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_5_INDEX, &LOOPBACK_QUEUE_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "PRINTR_CNTR", 1, CORE_5_INDEX, &PRINTR_CNTR_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_5_INDEX, &LLQ_SELECTOR_ECN_MASK_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING5_STACK", 1, CORE_5_INDEX, &PROCESSING5_STACK_5, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_EX_TABLE", 1, CORE_5_INDEX, &VPORT_CFG_EX_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_DISABLE", 1, CORE_5_INDEX, &CSO_DISABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_IDX", 1, CORE_5_INDEX, &CORE_IDX_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PADDING_ZERO_BUFFER", 1, CORE_5_INDEX, &PADDING_ZERO_BUFFER_5, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_CFG_TABLE", 1, CORE_5_INDEX, &SCORE_CFG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING6_STACK", 1, CORE_5_INDEX, &PROCESSING6_STACK_5, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_FRAG_UPDATE_FIFO_TABLE", 1, CORE_5_INDEX, &IP_FRAG_UPDATE_FIFO_TABLE_5, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_5_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_5, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_STATUS_TABLE", 1, CORE_5_INDEX, &BUFMNG_STATUS_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_FRAG_BUFMNG_STATUS_TABLE", 1, CORE_5_INDEX, &IP_FRAG_BUFMNG_STATUS_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_5_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_5, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING7_STACK", 1, CORE_5_INDEX, &PROCESSING7_STACK_5, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_5_INDEX, &CPU_METER_TO_POLICER_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RADIO_CFG", 1, CORE_5_INDEX, &DHD_RADIO_CFG_5, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_5_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_5_INDEX, &DEBUG_PRINT_CORE_LOCK_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_HW_CFG", 1, CORE_5_INDEX, &DHD_HW_CFG_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MUTEX_TABLE", 1, CORE_5_INDEX, &MUTEX_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "NULL_BUFFER", 1, CORE_5_INDEX, &NULL_BUFFER_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_FLOW_TABLE", 1, CORE_5_INDEX, &RX_FLOW_TABLE_5, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "POLICER_PARAMS_TABLE", 1, CORE_5_INDEX, &POLICER_PARAMS_TABLE_5, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_FRAG_PACKET_HEADER", 1, CORE_5_INDEX, &IP_FRAG_PACKET_HEADER_5, 256, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_FRAG_SCRATCHPAD", 1, CORE_5_INDEX, &IP_FRAG_SCRATCHPAD_5, 256, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_5_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_5, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_5_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_5_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_5_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "RSS_INDIRECTION_TABLE", 1, CORE_5_INDEX, &RSS_INDIRECTION_TABLE_5, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_5_INDEX, &INGRESS_FILTER_PROFILE_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_5_INDEX, &BITS_CALC_MASKS_TABLE_5, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_FRAG_DISPATCHER_CREDIT_TABLE", 1, CORE_5_INDEX, &IP_FRAG_DISPATCHER_CREDIT_TABLE_5, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_5_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_GLOBAL_CFG", 1, CORE_5_INDEX, &FPM_GLOBAL_CFG_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_5_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_5_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_5_INDEX, &FPI_MODE_TO_NATC_TABLE_5, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FPM_THRESHOLDS", 1, CORE_5_INDEX, &DHD_FPM_THRESHOLDS_5, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "TASK_IDX", 1, CORE_5_INDEX, &TASK_IDX_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IP_FRAG_PREPEND_DATA", 1, CORE_5_INDEX, &IP_FRAG_PREPEND_DATA_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_5_INDEX, &RX_MIRRORING_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_TABLE", 1, CORE_5_INDEX, &DEBUG_PRINT_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_GENERIC_FIELDS", 1, CORE_5_INDEX, &TCAM_GENERIC_FIELDS_5, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "SYSTEM_CONFIGURATION", 1, CORE_5_INDEX, &SYSTEM_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_5_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_5, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "GDX_PARAMS_TABLE", 1, CORE_5_INDEX, &GDX_PARAMS_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_5_INDEX, &TX_MIRRORING_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_5_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_CFG_TABLE", 1, CORE_5_INDEX, &FPI_CFG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SRAM_DUMMY_STORE", 1, CORE_5_INDEX, &SRAM_DUMMY_STORE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_5_INDEX, &FW_ERROR_VECTOR_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_5_INDEX, &TCAM_TABLE_CFG_TABLE_5, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "CRYPTO_SESSION_PARAMS_TABLE", 1, CORE_6_INDEX, &CRYPTO_SESSION_PARAMS_TABLE_6, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_FLOW_TABLE", 1, CORE_6_INDEX, &RX_FLOW_TABLE_6, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "SHARED_DEBUG_BUFFER", 1, CORE_6_INDEX, &SHARED_DEBUG_BUFFER_6, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING0_STACK", 1, CORE_6_INDEX, &PROCESSING0_STACK_6, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_FPM_BUFMNG_RELEASE_STACK", 1, CORE_6_INDEX, &CPU_FPM_BUFMNG_RELEASE_STACK_6, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING1_STACK", 1, CORE_6_INDEX, &PROCESSING1_STACK_6, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_TABLE", 1, CORE_6_INDEX, &VPORT_CFG_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_6_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING2_STACK", 1, CORE_6_INDEX, &PROCESSING2_STACK_6, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "SPU_REQUEST_PD_FIFO_TABLE", 1, CORE_6_INDEX, &SPU_REQUEST_PD_FIFO_TABLE_6, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_6_INDEX, &CPU_REASON_TO_METER_TABLE_6, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING3_STACK", 1, CORE_6_INDEX, &PROCESSING3_STACK_6, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_6_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_6, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "SPU_REQUEST_STACK", 1, CORE_6_INDEX, &SPU_REQUEST_STACK_6, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING4_STACK", 1, CORE_6_INDEX, &PROCESSING4_STACK_6, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "SPU_REQUEST_PREPEND", 1, CORE_6_INDEX, &SPU_REQUEST_PREPEND_6, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_6_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_6, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING5_STACK", 1, CORE_6_INDEX, &PROCESSING5_STACK_6, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CRYPTO_REQUEST_SESSION_STATS_SCRATCH", 1, CORE_6_INDEX, &CRYPTO_REQUEST_SESSION_STATS_SCRATCH_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING6_STACK", 1, CORE_6_INDEX, &PROCESSING6_STACK_6, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "SPU_FPI_TUNNEL_TABLE", 1, CORE_6_INDEX, &SPU_FPI_TUNNEL_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_TABLE", 1, CORE_6_INDEX, &RX_MIRRORING_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DOS_DROP_REASONS_CFG", 1, CORE_6_INDEX, &DOS_DROP_REASONS_CFG_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING7_STACK", 1, CORE_6_INDEX, &PROCESSING7_STACK_6, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_6_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_6_INDEX, &LOOPBACK_WAN_FLOW_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_ID_TABLE", 1, CORE_6_INDEX, &CORE_ID_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_6_INDEX, &LOOPBACK_QUEUE_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "PRINTR_CNTR", 1, CORE_6_INDEX, &PRINTR_CNTR_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_6_INDEX, &LLQ_SELECTOR_ECN_MASK_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_RING_BUFMGT_CNT_TABLE", 1, CORE_6_INDEX, &FPM_RING_BUFMGT_CNT_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_6_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_6_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_6_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_6, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_EX_TABLE", 1, CORE_6_INDEX, &VPORT_CFG_EX_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_DISABLE", 1, CORE_6_INDEX, &CSO_DISABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_IDX", 1, CORE_6_INDEX, &CORE_IDX_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PADDING_ZERO_BUFFER", 1, CORE_6_INDEX, &PADDING_ZERO_BUFFER_6, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_CFG_TABLE", 1, CORE_6_INDEX, &SCORE_CFG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SPU_OFFLOAD_PARAMS_TABLE", 1, CORE_6_INDEX, &SPU_OFFLOAD_PARAMS_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RSS_INDIRECTION_TABLE", 1, CORE_6_INDEX, &RSS_INDIRECTION_TABLE_6, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "POLICER_PARAMS_TABLE", 1, CORE_6_INDEX, &POLICER_PARAMS_TABLE_6, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_6_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "SPU_REQUEST_UPDATE_FIFO_TABLE", 1, CORE_6_INDEX, &SPU_REQUEST_UPDATE_FIFO_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_STATUS_TABLE", 1, CORE_6_INDEX, &BUFMNG_STATUS_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_6_INDEX, &INGRESS_FILTER_PROFILE_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "SPU_OFFLOAD_SCRATCHPAD", 1, CORE_6_INDEX, &SPU_OFFLOAD_SCRATCHPAD_6, 9, 1, 1 },
#endif
#if defined BCM4918
	{ "NULL_BUFFER", 1, CORE_6_INDEX, &NULL_BUFFER_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_6_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MUTEX_TABLE", 1, CORE_6_INDEX, &MUTEX_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RADIO_CFG", 1, CORE_6_INDEX, &DHD_RADIO_CFG_6, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_6_INDEX, &CPU_METER_TO_POLICER_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_HW_CFG", 1, CORE_6_INDEX, &DHD_HW_CFG_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_6_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SYSTEM_CONFIGURATION", 1, CORE_6_INDEX, &SYSTEM_CONFIGURATION_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_6_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_6_INDEX, &DEBUG_PRINT_CORE_LOCK_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_GLOBAL_CFG", 1, CORE_6_INDEX, &FPM_GLOBAL_CFG_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_6_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_6_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_6_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FPM_THRESHOLDS", 1, CORE_6_INDEX, &DHD_FPM_THRESHOLDS_6, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_6_INDEX, &FPI_MODE_TO_NATC_TABLE_6, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_TABLE", 1, CORE_6_INDEX, &DEBUG_PRINT_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_6_INDEX, &BITS_CALC_MASKS_TABLE_6, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_GENERIC_FIELDS", 1, CORE_6_INDEX, &TCAM_GENERIC_FIELDS_6, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_6_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_6, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_6_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "GDX_PARAMS_TABLE", 1, CORE_6_INDEX, &GDX_PARAMS_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TASK_IDX", 1, CORE_6_INDEX, &TASK_IDX_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_6_INDEX, &FW_ERROR_VECTOR_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_6_INDEX, &RX_MIRRORING_CONFIGURATION_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_6_INDEX, &TX_MIRRORING_CONFIGURATION_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_CFG_TABLE", 1, CORE_6_INDEX, &FPI_CFG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SRAM_DUMMY_STORE", 1, CORE_6_INDEX, &SRAM_DUMMY_STORE_6, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_6_INDEX, &TCAM_TABLE_CFG_TABLE_6, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_COMPLETE_COMMON_RADIO_DATA", 1, CORE_7_INDEX, &DHD_COMPLETE_COMMON_RADIO_DATA_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_FLOW_TABLE", 1, CORE_7_INDEX, &RX_FLOW_TABLE_7, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING0_STACK", 1, CORE_7_INDEX, &PROCESSING0_STACK_7, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_TABLE", 1, CORE_7_INDEX, &VPORT_CFG_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_7_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SHARED_DEBUG_BUFFER", 1, CORE_7_INDEX, &SHARED_DEBUG_BUFFER_7, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING1_STACK", 1, CORE_7_INDEX, &PROCESSING1_STACK_7, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RX_COMPLETE_0_STACK", 1, CORE_7_INDEX, &DHD_RX_COMPLETE_0_STACK_7, 112, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_7_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_7, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING2_STACK", 1, CORE_7_INDEX, &PROCESSING2_STACK_7, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RX_COMPLETE_1_STACK", 1, CORE_7_INDEX, &DHD_RX_COMPLETE_1_STACK_7, 112, 1, 1 },
#endif
#if defined BCM4918
	{ "RSS_INDIRECTION_TABLE", 1, CORE_7_INDEX, &RSS_INDIRECTION_TABLE_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING3_STACK", 1, CORE_7_INDEX, &PROCESSING3_STACK_7, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RX_COMPLETE_2_STACK", 1, CORE_7_INDEX, &DHD_RX_COMPLETE_2_STACK_7, 112, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_DOORBELL_TX_COMPLETE_VALUE", 1, CORE_7_INDEX, &DHD_DOORBELL_TX_COMPLETE_VALUE_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_7_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_7, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING4_STACK", 1, CORE_7_INDEX, &PROCESSING4_STACK_7, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_7_INDEX, &CPU_REASON_TO_METER_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_7_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING5_STACK", 1, CORE_7_INDEX, &PROCESSING5_STACK_7, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_PCAP_TX_RING_DESCRIPTOR_TABLE", 1, CORE_7_INDEX, &DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE", 1, CORE_7_INDEX, &DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_7, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING6_STACK", 1, CORE_7_INDEX, &PROCESSING6_STACK_7, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_PCAP_RX_RING_DESCRIPTOR_TABLE", 1, CORE_7_INDEX, &DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE", 1, CORE_7_INDEX, &DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_7, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING7_STACK", 1, CORE_7_INDEX, &PROCESSING7_STACK_7, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_7_INDEX, &DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_TX_COMPLETE_0_STACK", 1, CORE_7_INDEX, &DHD_TX_COMPLETE_0_STACK_7, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "POLICER_PARAMS_TABLE", 1, CORE_7_INDEX, &POLICER_PARAMS_TABLE_7, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_7_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_7, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_TX_COMPLETE_1_STACK", 1, CORE_7_INDEX, &DHD_TX_COMPLETE_1_STACK_7, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_7_INDEX, &INGRESS_FILTER_PROFILE_TABLE_7, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_TX_COMPLETE_FLOW_RING_BUFFER", 1, CORE_7_INDEX, &DHD_TX_COMPLETE_FLOW_RING_BUFFER_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_TX_COMPLETE_2_STACK", 1, CORE_7_INDEX, &DHD_TX_COMPLETE_2_STACK_7, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RX_POST_FLOW_RING_BUFFER", 1, CORE_7_INDEX, &DHD_RX_POST_FLOW_RING_BUFFER_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_TABLE", 1, CORE_7_INDEX, &RX_MIRRORING_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DOS_DROP_REASONS_CFG", 1, CORE_7_INDEX, &DOS_DROP_REASONS_CFG_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_7_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_7_INDEX, &LOOPBACK_WAN_FLOW_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_ID_TABLE", 1, CORE_7_INDEX, &CORE_ID_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_7_INDEX, &LOOPBACK_QUEUE_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "PRINTR_CNTR", 1, CORE_7_INDEX, &PRINTR_CNTR_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_7_INDEX, &LLQ_SELECTOR_ECN_MASK_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_EX_TABLE", 1, CORE_7_INDEX, &VPORT_CFG_EX_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_DISABLE", 1, CORE_7_INDEX, &CSO_DISABLE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_IDX", 1, CORE_7_INDEX, &CORE_IDX_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PADDING_ZERO_BUFFER", 1, CORE_7_INDEX, &PADDING_ZERO_BUFFER_7, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_CFG_TABLE", 1, CORE_7_INDEX, &SCORE_CFG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_7_INDEX, &CPU_METER_TO_POLICER_TABLE_7, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_7_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_7, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_STATUS_TABLE", 1, CORE_7_INDEX, &BUFMNG_STATUS_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RADIO_CFG", 1, CORE_7_INDEX, &DHD_RADIO_CFG_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FPM_REPLY", 1, CORE_7_INDEX, &DHD_FPM_REPLY_7, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_HW_CFG", 1, CORE_7_INDEX, &DHD_HW_CFG_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MUTEX_TABLE", 1, CORE_7_INDEX, &MUTEX_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "NULL_BUFFER", 1, CORE_7_INDEX, &NULL_BUFFER_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_7_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_7_INDEX, &DEBUG_PRINT_CORE_LOCK_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_DOORBELL_RX_COMPLETE_VALUE", 1, CORE_7_INDEX, &DHD_DOORBELL_RX_COMPLETE_VALUE_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_DOORBELL_RX_POST_VALUE", 1, CORE_7_INDEX, &DHD_DOORBELL_RX_POST_VALUE_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RX_COMPLETE_FLOW_RING_BUFFER", 1, CORE_7_INDEX, &DHD_RX_COMPLETE_FLOW_RING_BUFFER_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_CPU_INT_ID", 1, CORE_7_INDEX, &DHD_CPU_INT_ID_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_PCAP_CFG", 1, CORE_7_INDEX, &DHD_PCAP_CFG_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_7_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_7_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_GLOBAL_CFG", 1, CORE_7_INDEX, &FPM_GLOBAL_CFG_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_7_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_7_INDEX, &BITS_CALC_MASKS_TABLE_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_7_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_7_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FPM_THRESHOLDS", 1, CORE_7_INDEX, &DHD_FPM_THRESHOLDS_7, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_7_INDEX, &FPI_MODE_TO_NATC_TABLE_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_TABLE", 1, CORE_7_INDEX, &DEBUG_PRINT_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_GENERIC_FIELDS", 1, CORE_7_INDEX, &TCAM_GENERIC_FIELDS_7, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "SYSTEM_CONFIGURATION", 1, CORE_7_INDEX, &SYSTEM_CONFIGURATION_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_7_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_7, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_7_INDEX, &DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RX_POST_RING_SIZE", 1, CORE_7_INDEX, &DHD_RX_POST_RING_SIZE_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RX_COMPLETE_RING_SIZE", 1, CORE_7_INDEX, &DHD_RX_COMPLETE_RING_SIZE_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_TX_COMPLETE_RING_SIZE", 1, CORE_7_INDEX, &DHD_TX_COMPLETE_RING_SIZE_7, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "GDX_PARAMS_TABLE", 1, CORE_7_INDEX, &GDX_PARAMS_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TASK_IDX", 1, CORE_7_INDEX, &TASK_IDX_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_7_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_MIRRORING_MINIFPM_PARAMS", 1, CORE_7_INDEX, &DHD_MIRRORING_MINIFPM_PARAMS_7, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_7_INDEX, &FW_ERROR_VECTOR_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_7_INDEX, &RX_MIRRORING_CONFIGURATION_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_7_INDEX, &TX_MIRRORING_CONFIGURATION_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_CFG_TABLE", 1, CORE_7_INDEX, &FPI_CFG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SRAM_DUMMY_STORE", 1, CORE_7_INDEX, &SRAM_DUMMY_STORE_7, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_7_INDEX, &TCAM_TABLE_CFG_TABLE_7, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_AUX_INFO_CACHE_TABLE", 1, CORE_8_INDEX, &DHD_AUX_INFO_CACHE_TABLE_8, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_FLOW_TABLE", 1, CORE_8_INDEX, &RX_FLOW_TABLE_8, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING0_STACK", 1, CORE_8_INDEX, &PROCESSING0_STACK_8, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_TABLE", 1, CORE_8_INDEX, &VPORT_CFG_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_8_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FLOW_RING_CACHE_CTX_TABLE", 1, CORE_8_INDEX, &DHD_FLOW_RING_CACHE_CTX_TABLE_8, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "POLICER_PARAMS_TABLE", 1, CORE_8_INDEX, &POLICER_PARAMS_TABLE_8, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_8_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_8, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_POST_COMMON_RADIO_DATA", 1, CORE_8_INDEX, &DHD_POST_COMMON_RADIO_DATA_8, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_8_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_8, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_8_INDEX, &CPU_REASON_TO_METER_TABLE_8, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "SHARED_DEBUG_BUFFER", 1, CORE_8_INDEX, &SHARED_DEBUG_BUFFER_8, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING1_STACK", 1, CORE_8_INDEX, &PROCESSING1_STACK_8, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_8_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_8, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_TABLE", 1, CORE_8_INDEX, &RX_MIRRORING_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DOS_DROP_REASONS_CFG", 1, CORE_8_INDEX, &DOS_DROP_REASONS_CFG_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING2_STACK", 1, CORE_8_INDEX, &PROCESSING2_STACK_8, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE", 1, CORE_8_INDEX, &DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_8, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_8_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_8_INDEX, &LOOPBACK_WAN_FLOW_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_ID_TABLE", 1, CORE_8_INDEX, &CORE_ID_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING3_STACK", 1, CORE_8_INDEX, &PROCESSING3_STACK_8, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_8_INDEX, &DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_8, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_8_INDEX, &LOOPBACK_QUEUE_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "PRINTR_CNTR", 1, CORE_8_INDEX, &PRINTR_CNTR_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_8_INDEX, &LLQ_SELECTOR_ECN_MASK_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING4_STACK", 1, CORE_8_INDEX, &PROCESSING4_STACK_8, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_EX_TABLE", 1, CORE_8_INDEX, &VPORT_CFG_EX_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_DISABLE", 1, CORE_8_INDEX, &CSO_DISABLE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_IDX", 1, CORE_8_INDEX, &CORE_IDX_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PADDING_ZERO_BUFFER", 1, CORE_8_INDEX, &PADDING_ZERO_BUFFER_8, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_CFG_TABLE", 1, CORE_8_INDEX, &SCORE_CFG_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING5_STACK", 1, CORE_8_INDEX, &PROCESSING5_STACK_8, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_TX_POST_UPDATE_FIFO_TABLE", 1, CORE_8_INDEX, &DHD_TX_POST_UPDATE_FIFO_TABLE_8, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_8_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_8, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_STATUS_TABLE", 1, CORE_8_INDEX, &BUFMNG_STATUS_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RADIO_CFG", 1, CORE_8_INDEX, &DHD_RADIO_CFG_8, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING6_STACK", 1, CORE_8_INDEX, &PROCESSING6_STACK_8, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_8_INDEX, &CPU_METER_TO_POLICER_TABLE_8, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_TIMER_STACK", 1, CORE_8_INDEX, &DHD_TIMER_STACK_8, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_TX_POST_UPDATE_FIFO_STACK", 1, CORE_8_INDEX, &DHD_TX_POST_UPDATE_FIFO_STACK_8, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_HW_CFG", 1, CORE_8_INDEX, &DHD_HW_CFG_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MUTEX_TABLE", 1, CORE_8_INDEX, &MUTEX_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "NULL_BUFFER", 1, CORE_8_INDEX, &NULL_BUFFER_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING7_STACK", 1, CORE_8_INDEX, &PROCESSING7_STACK_8, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_8_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_8_INDEX, &DEBUG_PRINT_CORE_LOCK_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_8_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_8, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "RSS_INDIRECTION_TABLE", 1, CORE_8_INDEX, &RSS_INDIRECTION_TABLE_8, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_8_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_8_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_CPU_INT_ID", 1, CORE_8_INDEX, &DHD_CPU_INT_ID_8, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_MIRRORING_DISPATCHER_CREDIT_TABLE", 1, CORE_8_INDEX, &DHD_MIRRORING_DISPATCHER_CREDIT_TABLE_8, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_TX_COALESCE_BUFFER", 1, CORE_8_INDEX, &DHD_TX_COALESCE_BUFFER_8, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_8_INDEX, &BITS_CALC_MASKS_TABLE_8, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_8_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_8_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_GLOBAL_CFG", 1, CORE_8_INDEX, &FPM_GLOBAL_CFG_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_8_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FPM_THRESHOLDS", 1, CORE_8_INDEX, &DHD_FPM_THRESHOLDS_8, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_8_INDEX, &FPI_MODE_TO_NATC_TABLE_8, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_TABLE", 1, CORE_8_INDEX, &DEBUG_PRINT_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_GENERIC_FIELDS", 1, CORE_8_INDEX, &TCAM_GENERIC_FIELDS_8, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "SYSTEM_CONFIGURATION", 1, CORE_8_INDEX, &SYSTEM_CONFIGURATION_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_8_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_8, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_DOORBELL_TX_POST_VALUE", 1, CORE_8_INDEX, &DHD_DOORBELL_TX_POST_VALUE_8, 68, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_8_INDEX, &DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_8_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "GDX_PARAMS_TABLE", 1, CORE_8_INDEX, &GDX_PARAMS_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TASK_IDX", 1, CORE_8_INDEX, &TASK_IDX_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_MIRRORING_MINIFPM_PARAMS", 1, CORE_8_INDEX, &DHD_MIRRORING_MINIFPM_PARAMS_8, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_8_INDEX, &RX_MIRRORING_CONFIGURATION_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_8_INDEX, &TX_MIRRORING_CONFIGURATION_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_8_INDEX, &FW_ERROR_VECTOR_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_CFG_TABLE", 1, CORE_8_INDEX, &FPI_CFG_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SRAM_DUMMY_STORE", 1, CORE_8_INDEX, &SRAM_DUMMY_STORE_8, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_8_INDEX, &TCAM_TABLE_CFG_TABLE_8, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_TX_POST_PD_FIFO_TABLE", 1, CORE_8_INDEX, &DHD_TX_POST_PD_FIFO_TABLE_8, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_L2_HEADER", 1, CORE_8_INDEX, &DHD_L2_HEADER_8, 192, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_TX_POST_0_STACK", 1, CORE_8_INDEX, &DHD_TX_POST_0_STACK_8, 168, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_TX_POST_1_STACK", 1, CORE_8_INDEX, &DHD_TX_POST_1_STACK_8, 168, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_TX_POST_2_STACK", 1, CORE_8_INDEX, &DHD_TX_POST_2_STACK_8, 168, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_8_INDEX, &INGRESS_FILTER_PROFILE_TABLE_8, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FLOW_RING_CACHE_LKP_TABLE", 1, CORE_8_INDEX, &DHD_FLOW_RING_CACHE_LKP_TABLE_8, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "SHARED_DEBUG_BUFFER", 1, CORE_9_INDEX, &SHARED_DEBUG_BUFFER_9, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING0_STACK", 1, CORE_9_INDEX, &PROCESSING0_STACK_9, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER", 1, CORE_9_INDEX, &GENERAL_TIMER_9, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING1_STACK", 1, CORE_9_INDEX, &PROCESSING1_STACK_9, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_TABLE", 1, CORE_9_INDEX, &VPORT_CFG_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_9_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING2_STACK", 1, CORE_9_INDEX, &PROCESSING2_STACK_9, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "SPU_RESPONSE_STACK", 1, CORE_9_INDEX, &SPU_RESPONSE_STACK_9, 96, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_9_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_9, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING3_STACK", 1, CORE_9_INDEX, &PROCESSING3_STACK_9, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_STACK", 1, CORE_9_INDEX, &GENERAL_TIMER_STACK_9, 72, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_9_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_9_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_9, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_STATUS_TABLE", 1, CORE_9_INDEX, &BUFMNG_STATUS_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING4_STACK", 1, CORE_9_INDEX, &PROCESSING4_STACK_9, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_9_INDEX, &CPU_REASON_TO_METER_TABLE_9, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_9_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_9, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING5_STACK", 1, CORE_9_INDEX, &PROCESSING5_STACK_9, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CRYPTO_RESPONSE_SESSION_STATS_SCRATCH", 1, CORE_9_INDEX, &CRYPTO_RESPONSE_SESSION_STATS_SCRATCH_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING6_STACK", 1, CORE_9_INDEX, &PROCESSING6_STACK_9, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_TABLE", 1, CORE_9_INDEX, &RX_MIRRORING_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DOS_DROP_REASONS_CFG", 1, CORE_9_INDEX, &DOS_DROP_REASONS_CFG_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_9_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_9_INDEX, &GENERAL_TIMER_ACTION_VEC_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_9_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_9, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING7_STACK", 1, CORE_9_INDEX, &PROCESSING7_STACK_9, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_9_INDEX, &LOOPBACK_QUEUE_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_9_INDEX, &LOOPBACK_WAN_FLOW_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_ID_TABLE", 1, CORE_9_INDEX, &CORE_ID_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_EX_TABLE", 1, CORE_9_INDEX, &VPORT_CFG_EX_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "PRINTR_CNTR", 1, CORE_9_INDEX, &PRINTR_CNTR_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_9_INDEX, &LLQ_SELECTOR_ECN_MASK_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_FLOW_TABLE", 1, CORE_9_INDEX, &RX_FLOW_TABLE_9, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "POLICER_PARAMS_TABLE", 1, CORE_9_INDEX, &POLICER_PARAMS_TABLE_9, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_9_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_9, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "PADDING_ZERO_BUFFER", 1, CORE_9_INDEX, &PADDING_ZERO_BUFFER_9, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_CFG_TABLE", 1, CORE_9_INDEX, &SCORE_CFG_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_9_INDEX, &INGRESS_FILTER_PROFILE_TABLE_9, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "SPU_RESPONSE_PARAMS_TABLE", 1, CORE_9_INDEX, &SPU_RESPONSE_PARAMS_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SPU_RESPONSE_SCRATCHPAD", 1, CORE_9_INDEX, &SPU_RESPONSE_SCRATCHPAD_9, 9, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_9_INDEX, &CPU_METER_TO_POLICER_TABLE_9, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RADIO_CFG", 1, CORE_9_INDEX, &DHD_RADIO_CFG_9, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_9_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_DISABLE", 1, CORE_9_INDEX, &CSO_DISABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_HW_CFG", 1, CORE_9_INDEX, &DHD_HW_CFG_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MUTEX_TABLE", 1, CORE_9_INDEX, &MUTEX_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "NULL_BUFFER", 1, CORE_9_INDEX, &NULL_BUFFER_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_9_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_IDX", 1, CORE_9_INDEX, &CORE_IDX_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RSS_INDIRECTION_TABLE", 1, CORE_9_INDEX, &RSS_INDIRECTION_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "SPU_RESPONSE_DISPATCHER_CREDIT_TABLE", 1, CORE_9_INDEX, &SPU_RESPONSE_DISPATCHER_CREDIT_TABLE_9, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_9_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_9_INDEX, &BITS_CALC_MASKS_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_9_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_9_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_GLOBAL_CFG", 1, CORE_9_INDEX, &FPM_GLOBAL_CFG_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_9_INDEX, &FPI_MODE_TO_NATC_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FPM_THRESHOLDS", 1, CORE_9_INDEX, &DHD_FPM_THRESHOLDS_9, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "TASK_IDX", 1, CORE_9_INDEX, &TASK_IDX_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_TABLE", 1, CORE_9_INDEX, &DEBUG_PRINT_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_GENERIC_FIELDS", 1, CORE_9_INDEX, &TCAM_GENERIC_FIELDS_9, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "SYSTEM_CONFIGURATION", 1, CORE_9_INDEX, &SYSTEM_CONFIGURATION_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_9_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_9, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "GDX_PARAMS_TABLE", 1, CORE_9_INDEX, &GDX_PARAMS_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_9_INDEX, &RX_MIRRORING_CONFIGURATION_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_9_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_9_INDEX, &TX_MIRRORING_CONFIGURATION_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_CFG_TABLE", 1, CORE_9_INDEX, &FPI_CFG_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_9_INDEX, &DEBUG_PRINT_CORE_LOCK_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_9_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_9_INDEX, &FW_ERROR_VECTOR_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SRAM_DUMMY_STORE", 1, CORE_9_INDEX, &SRAM_DUMMY_STORE_9, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_9_INDEX, &TCAM_TABLE_CFG_TABLE_9, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "SHARED_DEBUG_BUFFER", 1, CORE_10_INDEX, &SHARED_DEBUG_BUFFER_10, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING0_STACK", 1, CORE_10_INDEX, &PROCESSING0_STACK_10, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_TABLE", 1, CORE_10_INDEX, &VPORT_CFG_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_10_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING1_STACK", 1, CORE_10_INDEX, &PROCESSING1_STACK_10, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "REPROCESSING_MCAST_PD_FIFO_TABLE", 1, CORE_10_INDEX, &REPROCESSING_MCAST_PD_FIFO_TABLE_10, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_10_INDEX, &CPU_REASON_TO_METER_TABLE_10, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING2_STACK", 1, CORE_10_INDEX, &PROCESSING2_STACK_10, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_10_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_10, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_TABLE", 1, CORE_10_INDEX, &RX_MIRRORING_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DOS_DROP_REASONS_CFG", 1, CORE_10_INDEX, &DOS_DROP_REASONS_CFG_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING3_STACK", 1, CORE_10_INDEX, &PROCESSING3_STACK_10, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_10_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "MCAST_MAX_REPLICATION_FLAG_TABLE", 1, CORE_10_INDEX, &MCAST_MAX_REPLICATION_FLAG_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_10_INDEX, &LOOPBACK_QUEUE_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_10_INDEX, &LOOPBACK_WAN_FLOW_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_ID_TABLE", 1, CORE_10_INDEX, &CORE_ID_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING4_STACK", 1, CORE_10_INDEX, &PROCESSING4_STACK_10, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_EX_TABLE", 1, CORE_10_INDEX, &VPORT_CFG_EX_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "PRINTR_CNTR", 1, CORE_10_INDEX, &PRINTR_CNTR_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_10_INDEX, &LLQ_SELECTOR_ECN_MASK_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PADDING_ZERO_BUFFER", 1, CORE_10_INDEX, &PADDING_ZERO_BUFFER_10, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_CFG_TABLE", 1, CORE_10_INDEX, &SCORE_CFG_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING_MCAST_2_TASKS_PACKET_BUFFER", 1, CORE_10_INDEX, &PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_10, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_10_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_10, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING5_STACK", 1, CORE_10_INDEX, &PROCESSING5_STACK_10, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "REPROCESSING_MCAST_UPDATE_FIFO_TABLE", 1, CORE_10_INDEX, &REPROCESSING_MCAST_UPDATE_FIFO_TABLE_10, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_10_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_10, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_STATUS_TABLE", 1, CORE_10_INDEX, &BUFMNG_STATUS_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "REPROCESSING_MCAST_STACK", 1, CORE_10_INDEX, &REPROCESSING_MCAST_STACK_10, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING6_STACK", 1, CORE_10_INDEX, &PROCESSING6_STACK_10, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_10_INDEX, &CPU_METER_TO_POLICER_TABLE_10, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RADIO_CFG", 1, CORE_10_INDEX, &DHD_RADIO_CFG_10, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_10_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_DISABLE", 1, CORE_10_INDEX, &CSO_DISABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_HW_CFG", 1, CORE_10_INDEX, &DHD_HW_CFG_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MUTEX_TABLE", 1, CORE_10_INDEX, &MUTEX_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "NULL_BUFFER", 1, CORE_10_INDEX, &NULL_BUFFER_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING7_STACK", 1, CORE_10_INDEX, &PROCESSING7_STACK_10, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_10_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_IDX", 1, CORE_10_INDEX, &CORE_IDX_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_10_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_10, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "RSS_INDIRECTION_TABLE", 1, CORE_10_INDEX, &RSS_INDIRECTION_TABLE_10, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_10_INDEX, &BITS_CALC_MASKS_TABLE_10, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "REPROCESSING_MCAST_DISPATCHER_CREDIT_TABLE", 1, CORE_10_INDEX, &REPROCESSING_MCAST_DISPATCHER_CREDIT_TABLE_10, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_10_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_GLOBAL_CFG", 1, CORE_10_INDEX, &FPM_GLOBAL_CFG_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_10_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MULTICAST0_STACK", 1, CORE_10_INDEX, &MULTICAST0_STACK_10, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_10_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_10_INDEX, &FPI_MODE_TO_NATC_TABLE_10, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FPM_THRESHOLDS", 1, CORE_10_INDEX, &DHD_FPM_THRESHOLDS_10, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "TASK_IDX", 1, CORE_10_INDEX, &TASK_IDX_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_TABLE", 1, CORE_10_INDEX, &DEBUG_PRINT_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_GENERIC_FIELDS", 1, CORE_10_INDEX, &TCAM_GENERIC_FIELDS_10, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "SYSTEM_CONFIGURATION", 1, CORE_10_INDEX, &SYSTEM_CONFIGURATION_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_10_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_10, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "GDX_PARAMS_TABLE", 1, CORE_10_INDEX, &GDX_PARAMS_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_10_INDEX, &RX_MIRRORING_CONFIGURATION_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_10_INDEX, &FW_ERROR_VECTOR_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_10_INDEX, &TX_MIRRORING_CONFIGURATION_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_10_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_CFG_TABLE", 1, CORE_10_INDEX, &FPI_CFG_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_10_INDEX, &DEBUG_PRINT_CORE_LOCK_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_10_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SRAM_DUMMY_STORE", 1, CORE_10_INDEX, &SRAM_DUMMY_STORE_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_10_INDEX, &TCAM_TABLE_CFG_TABLE_10, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "MULTICAST1_STACK", 1, CORE_10_INDEX, &MULTICAST1_STACK_10, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "MULTICAST_KEY_MASK", 1, CORE_10_INDEX, &MULTICAST_KEY_MASK_10, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_FLOW_TABLE", 1, CORE_10_INDEX, &RX_FLOW_TABLE_10, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "POLICER_PARAMS_TABLE", 1, CORE_10_INDEX, &POLICER_PARAMS_TABLE_10, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_10_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_10, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_10_INDEX, &INGRESS_FILTER_PROFILE_TABLE_10, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_PD_FIFO_TABLE", 1, CORE_11_INDEX, &DS_TM_PD_FIFO_TABLE_11, 96, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_SCHEDULING_QUEUE_TABLE", 1, CORE_11_INDEX, &DS_TM_SCHEDULING_QUEUE_TABLE_11, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE", 1, CORE_11_INDEX, &DS_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_11, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "SHARED_DEBUG_BUFFER", 1, CORE_11_INDEX, &SHARED_DEBUG_BUFFER_11, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE", 1, CORE_11_INDEX, &DS_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_11, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_PROFILE_TABLE", 1, CORE_11_INDEX, &DS_TM_RATE_LIMITER_PROFILE_TABLE_11, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE", 1, CORE_11_INDEX, &DS_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_11, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_DCL_IMG", 1, CORE_11_INDEX, &DS_TM_DCL_IMG_11, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING0_STACK", 1, CORE_11_INDEX, &PROCESSING0_STACK_11, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER", 1, CORE_11_INDEX, &GENERAL_TIMER_11, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING_4_TASKS_PACKET_BUFFER", 1, CORE_11_INDEX, &PROCESSING_4_TASKS_PACKET_BUFFER_11, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING1_STACK", 1, CORE_11_INDEX, &PROCESSING1_STACK_11, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_TABLE", 1, CORE_11_INDEX, &VPORT_CFG_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_11_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING2_STACK", 1, CORE_11_INDEX, &PROCESSING2_STACK_11, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_SECONDARY_SCHEDULER_TABLE", 1, CORE_11_INDEX, &DS_TM_SECONDARY_SCHEDULER_TABLE_11, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "MUTEX_TABLE", 1, CORE_11_INDEX, &MUTEX_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_TX_WAKE_UP_DATA_TABLE", 1, CORE_11_INDEX, &DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_11_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_11, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING3_STACK", 1, CORE_11_INDEX, &PROCESSING3_STACK_11, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_STACK", 1, CORE_11_INDEX, &GENERAL_TIMER_STACK_11, 72, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_CFG_TABLE", 1, CORE_11_INDEX, &SCORE_CFG_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_BUDGET_VALID", 1, CORE_11_INDEX, &DS_TM_RATE_LIMITER_BUDGET_VALID_11, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_STATUS_TABLE", 1, CORE_11_INDEX, &BUFMNG_STATUS_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_FLOW_TABLE", 1, CORE_11_INDEX, &RX_FLOW_TABLE_11, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "POLICER_PARAMS_TABLE", 1, CORE_11_INDEX, &POLICER_PARAMS_TABLE_11, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_11_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_TX_QUEUE_DROP_TABLE", 1, CORE_11_INDEX, &DS_TM_TX_QUEUE_DROP_TABLE_11, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_TM_FLOW_CNTR_TABLE", 1, CORE_11_INDEX, &DS_TM_TM_FLOW_CNTR_TABLE_11, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_11_INDEX, &CPU_REASON_TO_METER_TABLE_11, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_11_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_11, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_AQM_QUEUE_TABLE", 1, CORE_11_INDEX, &DS_TM_AQM_QUEUE_TABLE_11, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "UPDATE_FIFO_STACK", 1, CORE_11_INDEX, &UPDATE_FIFO_STACK_11, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_SCHEDULER_TABLE", 1, CORE_11_INDEX, &DS_TM_SCHEDULER_TABLE_11, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "MIRRORING_SCRATCH", 1, CORE_11_INDEX, &MIRRORING_SCRATCH_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_11_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_11, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFFER_CONG_SCRATCHPAD", 1, CORE_11_INDEX, &BUFFER_CONG_SCRATCHPAD_11, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_TASK_DS_0_STACK", 1, CORE_11_INDEX, &TX_TASK_DS_0_STACK_11, 160, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RADIO_CFG", 1, CORE_11_INDEX, &DHD_RADIO_CFG_11, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_TABLE", 1, CORE_11_INDEX, &RX_MIRRORING_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DOS_DROP_REASONS_CFG", 1, CORE_11_INDEX, &DOS_DROP_REASONS_CFG_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_11_INDEX, &INGRESS_FILTER_PROFILE_TABLE_11, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_11_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_11_INDEX, &GENERAL_TIMER_ACTION_VEC_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "ETH_TM_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_11_INDEX, &ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_EXCEPTION", 1, CORE_11_INDEX, &TX_EXCEPTION_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_11_INDEX, &LOOPBACK_WAN_FLOW_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_11_INDEX, &LOOPBACK_QUEUE_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_FIRST_QUEUE_MAPPING", 1, CORE_11_INDEX, &DS_TM_FIRST_QUEUE_MAPPING_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_EX_TABLE", 1, CORE_11_INDEX, &VPORT_CFG_EX_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_ID_TABLE", 1, CORE_11_INDEX, &CORE_ID_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PRINTR_CNTR", 1, CORE_11_INDEX, &PRINTR_CNTR_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PADDING_ZERO_BUFFER", 1, CORE_11_INDEX, &PADDING_ZERO_BUFFER_11, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "NULL_BUFFER", 1, CORE_11_INDEX, &NULL_BUFFER_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFFER_CONG_DQM_NOT_EMPTY", 1, CORE_11_INDEX, &BUFFER_CONG_DQM_NOT_EMPTY_11, 13, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_11_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_SCHEDULER_POOL", 1, CORE_11_INDEX, &DS_TM_SCHEDULER_POOL_11, 96, 1, 1 },
#endif
#if defined BCM4918
	{ "SYSTEM_CONFIGURATION", 1, CORE_11_INDEX, &SYSTEM_CONFIGURATION_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "ETH_TM_FW_FLUSH_TABLE", 1, CORE_11_INDEX, &ETH_TM_FW_FLUSH_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_11_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_BUFFER_CONG_MGT_CFG", 1, CORE_11_INDEX, &DS_BUFFER_CONG_MGT_CFG_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RSS_INDIRECTION_TABLE", 1, CORE_11_INDEX, &RSS_INDIRECTION_TABLE_11, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_AQM_QUEUE_TIMER_TABLE", 1, CORE_11_INDEX, &DS_TM_AQM_QUEUE_TIMER_TABLE_11, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_DISPATCHER_CREDIT_TABLE", 1, CORE_11_INDEX, &TX_MIRRORING_DISPATCHER_CREDIT_TABLE_11, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_11_INDEX, &FPI_MODE_TO_NATC_TABLE_11, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE", 1, CORE_11_INDEX, &DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_11, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_11_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_DCL_MULTIPLE_CNTR", 1, CORE_11_INDEX, &DS_TM_DCL_MULTIPLE_CNTR_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_11_INDEX, &DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TASK_IDX", 1, CORE_11_INDEX, &TASK_IDX_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_11_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_11, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "ETH_TM_ENABLED_QUEUES_TABLE", 1, CORE_11_INDEX, &ETH_TM_ENABLED_QUEUES_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_11_INDEX, &LLQ_SELECTOR_ECN_MASK_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_DISABLE", 1, CORE_11_INDEX, &CSO_DISABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_11_INDEX, &RX_MIRRORING_CONFIGURATION_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_11_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FPM_THRESHOLDS", 1, CORE_11_INDEX, &DHD_FPM_THRESHOLDS_11, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_11_INDEX, &TX_MIRRORING_CONFIGURATION_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "UPDATE_FIFO_TABLE", 1, CORE_11_INDEX, &UPDATE_FIFO_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_HW_CFG", 1, CORE_11_INDEX, &DHD_HW_CFG_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_CFG_TABLE", 1, CORE_11_INDEX, &FPI_CFG_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_IDX", 1, CORE_11_INDEX, &CORE_IDX_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_11_INDEX, &DEBUG_PRINT_CORE_LOCK_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_11_INDEX, &TCAM_TABLE_CFG_TABLE_11, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_11_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SRAM_DUMMY_STORE", 1, CORE_11_INDEX, &SRAM_DUMMY_STORE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_QUEUE_TABLE", 1, CORE_11_INDEX, &DS_TM_BBH_QUEUE_TABLE_11, 6, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_TX_EGRESS_REPORT_COUNTER_TABLE", 1, CORE_11_INDEX, &DS_TM_BBH_TX_EGRESS_REPORT_COUNTER_TABLE_11, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_11_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_GLOBAL_CFG", 1, CORE_11_INDEX, &FPM_GLOBAL_CFG_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_DCL_DATA_BASE", 1, CORE_11_INDEX, &DS_TM_DCL_DATA_BASE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_TABLE", 1, CORE_11_INDEX, &DEBUG_PRINT_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_GENERIC_FIELDS", 1, CORE_11_INDEX, &TCAM_GENERIC_FIELDS_11, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_11_INDEX, &DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "GDX_PARAMS_TABLE", 1, CORE_11_INDEX, &GDX_PARAMS_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_11_INDEX, &CPU_METER_TO_POLICER_TABLE_11, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_11_INDEX, &FW_ERROR_VECTOR_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_11_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_11_INDEX, &BITS_CALC_MASKS_TABLE_11, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_TX_EGRESS_COUNTER_TABLE", 1, CORE_11_INDEX, &DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_TX_ABS_COUNTER_TABLE", 1, CORE_11_INDEX, &DS_TM_BBH_TX_ABS_COUNTER_TABLE_11, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_PD_FIFO_TABLE", 1, CORE_12_INDEX, &DS_TM_PD_FIFO_TABLE_12, 96, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_SCHEDULING_QUEUE_TABLE", 1, CORE_12_INDEX, &DS_TM_SCHEDULING_QUEUE_TABLE_12, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE", 1, CORE_12_INDEX, &DS_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_12, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "SHARED_DEBUG_BUFFER", 1, CORE_12_INDEX, &SHARED_DEBUG_BUFFER_12, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE", 1, CORE_12_INDEX, &DS_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_12, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_PROFILE_TABLE", 1, CORE_12_INDEX, &DS_TM_RATE_LIMITER_PROFILE_TABLE_12, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE", 1, CORE_12_INDEX, &DS_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_12, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_DCL_IMG", 1, CORE_12_INDEX, &DS_TM_DCL_IMG_12, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING0_STACK", 1, CORE_12_INDEX, &PROCESSING0_STACK_12, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER", 1, CORE_12_INDEX, &GENERAL_TIMER_12, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING_4_TASKS_PACKET_BUFFER", 1, CORE_12_INDEX, &PROCESSING_4_TASKS_PACKET_BUFFER_12, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING1_STACK", 1, CORE_12_INDEX, &PROCESSING1_STACK_12, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_TABLE", 1, CORE_12_INDEX, &VPORT_CFG_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_12_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING2_STACK", 1, CORE_12_INDEX, &PROCESSING2_STACK_12, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_SECONDARY_SCHEDULER_TABLE", 1, CORE_12_INDEX, &DS_TM_SECONDARY_SCHEDULER_TABLE_12, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "MUTEX_TABLE", 1, CORE_12_INDEX, &MUTEX_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_TX_WAKE_UP_DATA_TABLE", 1, CORE_12_INDEX, &DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_12_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_12, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "PROCESSING3_STACK", 1, CORE_12_INDEX, &PROCESSING3_STACK_12, 384, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_STACK", 1, CORE_12_INDEX, &GENERAL_TIMER_STACK_12, 72, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_CFG_TABLE", 1, CORE_12_INDEX, &SCORE_CFG_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_BUDGET_VALID", 1, CORE_12_INDEX, &DS_TM_RATE_LIMITER_BUDGET_VALID_12, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_STATUS_TABLE", 1, CORE_12_INDEX, &BUFMNG_STATUS_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_FLOW_TABLE", 1, CORE_12_INDEX, &RX_FLOW_TABLE_12, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "POLICER_PARAMS_TABLE", 1, CORE_12_INDEX, &POLICER_PARAMS_TABLE_12, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_12_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_12, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_TX_QUEUE_DROP_TABLE", 1, CORE_12_INDEX, &DS_TM_TX_QUEUE_DROP_TABLE_12, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_TM_FLOW_CNTR_TABLE", 1, CORE_12_INDEX, &DS_TM_TM_FLOW_CNTR_TABLE_12, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_12_INDEX, &CPU_REASON_TO_METER_TABLE_12, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_12_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_12, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_AQM_QUEUE_TABLE", 1, CORE_12_INDEX, &DS_TM_AQM_QUEUE_TABLE_12, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "UPDATE_FIFO_STACK", 1, CORE_12_INDEX, &UPDATE_FIFO_STACK_12, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_SCHEDULER_TABLE", 1, CORE_12_INDEX, &DS_TM_SCHEDULER_TABLE_12, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "MIRRORING_SCRATCH", 1, CORE_12_INDEX, &MIRRORING_SCRATCH_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_12_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_12, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFFER_CONG_SCRATCHPAD", 1, CORE_12_INDEX, &BUFFER_CONG_SCRATCHPAD_12, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_TASK_DS_0_STACK", 1, CORE_12_INDEX, &TX_TASK_DS_0_STACK_12, 160, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_RADIO_CFG", 1, CORE_12_INDEX, &DHD_RADIO_CFG_12, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_TABLE", 1, CORE_12_INDEX, &RX_MIRRORING_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DOS_DROP_REASONS_CFG", 1, CORE_12_INDEX, &DOS_DROP_REASONS_CFG_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_12_INDEX, &INGRESS_FILTER_PROFILE_TABLE_12, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_12_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_12_INDEX, &GENERAL_TIMER_ACTION_VEC_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "ETH_TM_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_12_INDEX, &ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_EXCEPTION", 1, CORE_12_INDEX, &TX_EXCEPTION_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_12_INDEX, &LOOPBACK_WAN_FLOW_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_12_INDEX, &LOOPBACK_QUEUE_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_FIRST_QUEUE_MAPPING", 1, CORE_12_INDEX, &DS_TM_FIRST_QUEUE_MAPPING_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_CFG_EX_TABLE", 1, CORE_12_INDEX, &VPORT_CFG_EX_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_ID_TABLE", 1, CORE_12_INDEX, &CORE_ID_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PRINTR_CNTR", 1, CORE_12_INDEX, &PRINTR_CNTR_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PADDING_ZERO_BUFFER", 1, CORE_12_INDEX, &PADDING_ZERO_BUFFER_12, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "NULL_BUFFER", 1, CORE_12_INDEX, &NULL_BUFFER_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFFER_CONG_DQM_NOT_EMPTY", 1, CORE_12_INDEX, &BUFFER_CONG_DQM_NOT_EMPTY_12, 13, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_12_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_SCHEDULER_POOL", 1, CORE_12_INDEX, &DS_TM_SCHEDULER_POOL_12, 96, 1, 1 },
#endif
#if defined BCM4918
	{ "SYSTEM_CONFIGURATION", 1, CORE_12_INDEX, &SYSTEM_CONFIGURATION_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "ETH_TM_FW_FLUSH_TABLE", 1, CORE_12_INDEX, &ETH_TM_FW_FLUSH_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_12_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_BUFFER_CONG_MGT_CFG", 1, CORE_12_INDEX, &DS_BUFFER_CONG_MGT_CFG_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RSS_INDIRECTION_TABLE", 1, CORE_12_INDEX, &RSS_INDIRECTION_TABLE_12, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_AQM_QUEUE_TIMER_TABLE", 1, CORE_12_INDEX, &DS_TM_AQM_QUEUE_TIMER_TABLE_12, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_DISPATCHER_CREDIT_TABLE", 1, CORE_12_INDEX, &TX_MIRRORING_DISPATCHER_CREDIT_TABLE_12, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_MODE_TO_NATC_TABLE", 1, CORE_12_INDEX, &FPI_MODE_TO_NATC_TABLE_12, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE", 1, CORE_12_INDEX, &DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_12, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_12_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_DCL_MULTIPLE_CNTR", 1, CORE_12_INDEX, &DS_TM_DCL_MULTIPLE_CNTR_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_12_INDEX, &DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TASK_IDX", 1, CORE_12_INDEX, &TASK_IDX_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_12_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_12, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "ETH_TM_ENABLED_QUEUES_TABLE", 1, CORE_12_INDEX, &ETH_TM_ENABLED_QUEUES_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_12_INDEX, &LLQ_SELECTOR_ECN_MASK_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CSO_DISABLE", 1, CORE_12_INDEX, &CSO_DISABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_12_INDEX, &RX_MIRRORING_CONFIGURATION_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_12_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_FPM_THRESHOLDS", 1, CORE_12_INDEX, &DHD_FPM_THRESHOLDS_12, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_12_INDEX, &TX_MIRRORING_CONFIGURATION_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "UPDATE_FIFO_TABLE", 1, CORE_12_INDEX, &UPDATE_FIFO_TABLE_12, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "DHD_HW_CFG", 1, CORE_12_INDEX, &DHD_HW_CFG_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPI_CFG_TABLE", 1, CORE_12_INDEX, &FPI_CFG_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_IDX", 1, CORE_12_INDEX, &CORE_IDX_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_12_INDEX, &DEBUG_PRINT_CORE_LOCK_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_12_INDEX, &TCAM_TABLE_CFG_TABLE_12, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_12_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SRAM_DUMMY_STORE", 1, CORE_12_INDEX, &SRAM_DUMMY_STORE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_QUEUE_TABLE", 1, CORE_12_INDEX, &DS_TM_BBH_QUEUE_TABLE_12, 6, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_TX_EGRESS_REPORT_COUNTER_TABLE", 1, CORE_12_INDEX, &DS_TM_BBH_TX_EGRESS_REPORT_COUNTER_TABLE_12, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_12_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_GLOBAL_CFG", 1, CORE_12_INDEX, &FPM_GLOBAL_CFG_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_DCL_DATA_BASE", 1, CORE_12_INDEX, &DS_TM_DCL_DATA_BASE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_TABLE", 1, CORE_12_INDEX, &DEBUG_PRINT_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TCAM_GENERIC_FIELDS", 1, CORE_12_INDEX, &TCAM_GENERIC_FIELDS_12, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_12_INDEX, &DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "GDX_PARAMS_TABLE", 1, CORE_12_INDEX, &GDX_PARAMS_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_12_INDEX, &CPU_METER_TO_POLICER_TABLE_12, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_12_INDEX, &FW_ERROR_VECTOR_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_12_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_12_INDEX, &BITS_CALC_MASKS_TABLE_12, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_TX_EGRESS_COUNTER_TABLE", 1, CORE_12_INDEX, &DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_12, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_TX_ABS_COUNTER_TABLE", 1, CORE_12_INDEX, &DS_TM_BBH_TX_ABS_COUNTER_TABLE_12, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_PD_FIFO_TABLE", 1, CORE_13_INDEX, &DS_TM_PD_FIFO_TABLE_13, 96, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_SCHEDULING_QUEUE_TABLE", 1, CORE_13_INDEX, &DS_TM_SCHEDULING_QUEUE_TABLE_13, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE", 1, CORE_13_INDEX, &DS_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_13, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "SHARED_DEBUG_BUFFER", 1, CORE_13_INDEX, &SHARED_DEBUG_BUFFER_13, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE", 1, CORE_13_INDEX, &DS_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_13, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_PROFILE_TABLE", 1, CORE_13_INDEX, &DS_TM_RATE_LIMITER_PROFILE_TABLE_13, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE", 1, CORE_13_INDEX, &DS_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_13, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_TX_QUEUE_DROP_TABLE", 1, CORE_13_INDEX, &DS_TM_TX_QUEUE_DROP_TABLE_13, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_AQM_QUEUE_TABLE", 1, CORE_13_INDEX, &DS_TM_AQM_QUEUE_TABLE_13, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_TM_FLOW_CNTR_TABLE", 1, CORE_13_INDEX, &DS_TM_TM_FLOW_CNTR_TABLE_13, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_SCHEDULER_TABLE", 1, CORE_13_INDEX, &DS_TM_SCHEDULER_TABLE_13, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_TX_WAKE_UP_DATA_TABLE", 1, CORE_13_INDEX, &DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_RATE_LIMITER_BUDGET_VALID", 1, CORE_13_INDEX, &DS_TM_RATE_LIMITER_BUDGET_VALID_13, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "UPDATE_FIFO_STACK", 1, CORE_13_INDEX, &UPDATE_FIFO_STACK_13, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_TASK_DS_0_STACK", 1, CORE_13_INDEX, &TX_TASK_DS_0_STACK_13, 160, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_13_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_13, 32, 1, 1 },
#endif
#if defined BCM4918
	{ "COMMON_REPROCESSING_STACK", 1, CORE_13_INDEX, &COMMON_REPROCESSING_STACK_13, 64, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_DCL_IMG", 1, CORE_13_INDEX, &DS_TM_DCL_IMG_13, 128, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER", 1, CORE_13_INDEX, &GENERAL_TIMER_13, 16, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_SECONDARY_SCHEDULER_TABLE", 1, CORE_13_INDEX, &DS_TM_SECONDARY_SCHEDULER_TABLE_13, 7, 1, 1 },
#endif
#if defined BCM4918
	{ "MUTEX_TABLE", 1, CORE_13_INDEX, &MUTEX_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "MIRRORING_SCRATCH", 1, CORE_13_INDEX, &MIRRORING_SCRATCH_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "ETH_TM_FW_FLUSH_TABLE", 1, CORE_13_INDEX, &ETH_TM_FW_FLUSH_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_13_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_STACK", 1, CORE_13_INDEX, &GENERAL_TIMER_STACK_13, 72, 1, 1 },
#endif
#if defined BCM4918
	{ "SYSTEM_CONFIGURATION", 1, CORE_13_INDEX, &SYSTEM_CONFIGURATION_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_DISPATCHER_CREDIT_TABLE", 1, CORE_13_INDEX, &TX_MIRRORING_DISPATCHER_CREDIT_TABLE_13, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_DCL_MULTIPLE_CNTR", 1, CORE_13_INDEX, &DS_TM_DCL_MULTIPLE_CNTR_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_13_INDEX, &DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TASK_IDX", 1, CORE_13_INDEX, &TASK_IDX_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_ABS_RECYCLE_COUNTERS", 1, CORE_13_INDEX, &TX_ABS_RECYCLE_COUNTERS_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "COMMON_REPROCESSING_PD_FIFO_TABLE", 1, CORE_13_INDEX, &COMMON_REPROCESSING_PD_FIFO_TABLE_13, 4, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFFER_CONG_SCRATCHPAD", 1, CORE_13_INDEX, &BUFFER_CONG_SCRATCHPAD_13, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "ETH_TM_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_13_INDEX, &ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_13, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_13_INDEX, &GENERAL_TIMER_ACTION_VEC_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "BUFFER_CONG_DQM_NOT_EMPTY", 1, CORE_13_INDEX, &BUFFER_CONG_DQM_NOT_EMPTY_13, 13, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_13_INDEX, &TX_MIRRORING_CONFIGURATION_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_SCHEDULER_POOL", 1, CORE_13_INDEX, &DS_TM_SCHEDULER_POOL_13, 96, 1, 1 },
#endif
#if defined BCM4918
	{ "TX_EXCEPTION", 1, CORE_13_INDEX, &TX_EXCEPTION_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_ID_TABLE", 1, CORE_13_INDEX, &CORE_ID_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_FIRST_QUEUE_MAPPING", 1, CORE_13_INDEX, &DS_TM_FIRST_QUEUE_MAPPING_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "PRINTR_CNTR", 1, CORE_13_INDEX, &PRINTR_CNTR_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "CORE_IDX", 1, CORE_13_INDEX, &CORE_IDX_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_13_INDEX, &DEBUG_PRINT_CORE_LOCK_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "SRAM_DUMMY_STORE", 1, CORE_13_INDEX, &SRAM_DUMMY_STORE_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FPM_GLOBAL_CFG", 1, CORE_13_INDEX, &FPM_GLOBAL_CFG_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_BUFFER_CONG_MGT_CFG", 1, CORE_13_INDEX, &DS_BUFFER_CONG_MGT_CFG_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "COMMON_REPROCESSING_DISPATCHER_CREDIT_TABLE", 1, CORE_13_INDEX, &COMMON_REPROCESSING_DISPATCHER_CREDIT_TABLE_13, 3, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_AQM_QUEUE_TIMER_TABLE", 1, CORE_13_INDEX, &DS_TM_AQM_QUEUE_TIMER_TABLE_13, 48, 1, 1 },
#endif
#if defined BCM4918
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_13_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_QUEUE_TABLE", 1, CORE_13_INDEX, &DS_TM_BBH_QUEUE_TABLE_13, 6, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_TX_EGRESS_REPORT_COUNTER_TABLE", 1, CORE_13_INDEX, &DS_TM_BBH_TX_EGRESS_REPORT_COUNTER_TABLE_13, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE", 1, CORE_13_INDEX, &DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_13, 2, 1, 1 },
#endif
#if defined BCM4918
	{ "DEBUG_PRINT_TABLE", 1, CORE_13_INDEX, &DEBUG_PRINT_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_13_INDEX, &FW_ERROR_VECTOR_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "ETH_TM_ENABLED_QUEUES_TABLE", 1, CORE_13_INDEX, &ETH_TM_ENABLED_QUEUES_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_DCL_DATA_BASE", 1, CORE_13_INDEX, &DS_TM_DCL_DATA_BASE_13, 1, 1, 1 },
#endif
#if defined BCM4918
	{ "UPDATE_FIFO_TABLE", 1, CORE_13_INDEX, &UPDATE_FIFO_TABLE_13, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "COMMON_REPROCESSING_UPDATE_FIFO_TABLE", 1, CORE_13_INDEX, &COMMON_REPROCESSING_UPDATE_FIFO_TABLE_13, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_13_INDEX, &DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_13, 31, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_TX_EGRESS_COUNTER_TABLE", 1, CORE_13_INDEX, &DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_13, 8, 1, 1 },
#endif
#if defined BCM4918
	{ "DS_TM_BBH_TX_ABS_COUNTER_TABLE", 1, CORE_13_INDEX, &DS_TM_BBH_TX_ABS_COUNTER_TABLE_13, 3, 1, 1 },
#endif
};

TABLE_STACK_STRUCT RUNNER_STACK_TABLES[NUMBER_OF_STACK_TABLES] =
{
    { "PROCESSING0_STACK", CORE_0_INDEX, 0x200, 384},
    { "PROCESSING1_STACK", CORE_0_INDEX, 0x400, 384},
    { "PROCESSING2_STACK", CORE_0_INDEX, 0x600, 384},
    { "PROCESSING3_STACK", CORE_0_INDEX, 0x800, 384},
    { "PROCESSING4_STACK", CORE_0_INDEX, 0xa00, 384},
    { "PROCESSING5_STACK", CORE_0_INDEX, 0xc00, 384},
    { "PROCESSING6_STACK", CORE_0_INDEX, 0xe00, 384},
    { "PROCESSING7_STACK", CORE_0_INDEX, 0x2000, 384},
    { "PROCESSING0_STACK", CORE_1_INDEX, 0xa00, 384},
    { "PROCESSING1_STACK", CORE_1_INDEX, 0xc00, 384},
    { "PROCESSING2_STACK", CORE_1_INDEX, 0xe00, 384},
    { "IP_REASSEMBLY_STACK", CORE_1_INDEX, 0xf80, 96},
    { "PROCESSING3_STACK", CORE_1_INDEX, 0x2000, 384},
    { "PROCESSING4_STACK", CORE_1_INDEX, 0x2200, 384},
    { "GENERAL_TIMER_STACK", CORE_1_INDEX, 0x2380, 72},
    { "PROCESSING5_STACK", CORE_1_INDEX, 0x2400, 384},
    { "PROCESSING6_STACK", CORE_1_INDEX, 0x2600, 384},
    { "PROCESSING7_STACK", CORE_1_INDEX, 0x2800, 384},
    { "PROCESSING0_STACK", CORE_2_INDEX, 0x200, 384},
    { "PROCESSING1_STACK", CORE_2_INDEX, 0x800, 384},
    { "PROCESSING2_STACK", CORE_2_INDEX, 0xa00, 384},
    { "CPU_RX_CSO_STACK", CORE_2_INDEX, 0xb80, 128},
    { "PROCESSING3_STACK", CORE_2_INDEX, 0xc00, 384},
    { "PROCESSING4_STACK", CORE_2_INDEX, 0xe00, 384},
    { "GENERAL_TIMER_STACK", CORE_2_INDEX, 0xf80, 72},
    { "PROCESSING5_STACK", CORE_2_INDEX, 0x2000, 384},
    { "PROCESSING6_STACK", CORE_2_INDEX, 0x2200, 384},
    { "PROCESSING7_STACK", CORE_2_INDEX, 0x2400, 384},
    { "CPU_RX_STACK", CORE_2_INDEX, 0x2c00, 176},
    { "PROCESSING0_STACK", CORE_3_INDEX, 0xe00, 384},
    { "PROCESSING1_STACK", CORE_3_INDEX, 0x2200, 384},
    { "PROCESSING2_STACK", CORE_3_INDEX, 0x2400, 384},
    { "PROCESSING3_STACK", CORE_3_INDEX, 0x2600, 384},
    { "GENERAL_TIMER_STACK", CORE_3_INDEX, 0x2780, 72},
    { "PROCESSING4_STACK", CORE_3_INDEX, 0x2800, 384},
    { "PROCESSING5_STACK", CORE_3_INDEX, 0x2a00, 384},
    { "PROCESSING6_STACK", CORE_3_INDEX, 0x2c00, 384},
    { "PROCESSING7_STACK", CORE_3_INDEX, 0x2e00, 384},
    { "CPU_RECYCLE_STACK", CORE_3_INDEX, 0x3140, 32},
    { "CPU_TX_0_STACK", CORE_3_INDEX, 0x3300, 224},
    { "CPU_TX_1_STACK", CORE_3_INDEX, 0x3500, 224},
    { "PROCESSING0_STACK", CORE_4_INDEX, 0x600, 384},
    { "PROCESSING1_STACK", CORE_4_INDEX, 0x800, 384},
    { "SERVICE_QUEUES_STACK", CORE_4_INDEX, 0x980, 128},
    { "PROCESSING2_STACK", CORE_4_INDEX, 0xa00, 384},
    { "PROCESSING3_STACK", CORE_4_INDEX, 0xc00, 384},
    { "PROCESSING4_STACK", CORE_4_INDEX, 0xe00, 384},
    { "PROCESSING5_STACK", CORE_4_INDEX, 0x2000, 384},
    { "GENERAL_TIMER_STACK", CORE_4_INDEX, 0x2180, 72},
    { "PROCESSING6_STACK", CORE_4_INDEX, 0x2200, 384},
    { "PROCESSING7_STACK", CORE_4_INDEX, 0x2400, 384},
    { "PROCESSING0_STACK", CORE_5_INDEX, 0x200, 384},
    { "IP_FRAGMENTATION_STACK", CORE_5_INDEX, 0x380, 128},
    { "PROCESSING1_STACK", CORE_5_INDEX, 0x400, 384},
    { "PROCESSING2_STACK", CORE_5_INDEX, 0x600, 384},
    { "PROCESSING3_STACK", CORE_5_INDEX, 0x800, 384},
    { "PROCESSING4_STACK", CORE_5_INDEX, 0xa00, 384},
    { "PROCESSING5_STACK", CORE_5_INDEX, 0xc00, 384},
    { "PROCESSING6_STACK", CORE_5_INDEX, 0xe00, 384},
    { "PROCESSING7_STACK", CORE_5_INDEX, 0x2000, 384},
    { "PROCESSING0_STACK", CORE_6_INDEX, 0x600, 384},
    { "CPU_FPM_BUFMNG_RELEASE_STACK", CORE_6_INDEX, 0x780, 128},
    { "PROCESSING1_STACK", CORE_6_INDEX, 0x800, 384},
    { "PROCESSING2_STACK", CORE_6_INDEX, 0xa00, 384},
    { "PROCESSING3_STACK", CORE_6_INDEX, 0xc00, 384},
    { "SPU_REQUEST_STACK", CORE_6_INDEX, 0xdc0, 64},
    { "PROCESSING4_STACK", CORE_6_INDEX, 0xe00, 384},
    { "PROCESSING5_STACK", CORE_6_INDEX, 0x2000, 384},
    { "PROCESSING6_STACK", CORE_6_INDEX, 0x2200, 384},
    { "PROCESSING7_STACK", CORE_6_INDEX, 0x2400, 384},
    { "PROCESSING0_STACK", CORE_7_INDEX, 0x600, 384},
    { "PROCESSING1_STACK", CORE_7_INDEX, 0xa00, 384},
    { "DHD_RX_COMPLETE_0_STACK", CORE_7_INDEX, 0xb80, 112},
    { "PROCESSING2_STACK", CORE_7_INDEX, 0xc00, 384},
    { "DHD_RX_COMPLETE_1_STACK", CORE_7_INDEX, 0xd80, 112},
    { "PROCESSING3_STACK", CORE_7_INDEX, 0xe00, 384},
    { "DHD_RX_COMPLETE_2_STACK", CORE_7_INDEX, 0xf80, 112},
    { "PROCESSING4_STACK", CORE_7_INDEX, 0x2000, 384},
    { "PROCESSING5_STACK", CORE_7_INDEX, 0x2200, 384},
    { "PROCESSING6_STACK", CORE_7_INDEX, 0x2400, 384},
    { "PROCESSING7_STACK", CORE_7_INDEX, 0x2600, 384},
    { "DHD_TX_COMPLETE_0_STACK", CORE_7_INDEX, 0x27c0, 64},
    { "DHD_TX_COMPLETE_1_STACK", CORE_7_INDEX, 0x29c0, 64},
    { "DHD_TX_COMPLETE_2_STACK", CORE_7_INDEX, 0x2ac0, 64},
    { "PROCESSING0_STACK", CORE_8_INDEX, 0xa00, 384},
    { "PROCESSING1_STACK", CORE_8_INDEX, 0x2600, 384},
    { "PROCESSING2_STACK", CORE_8_INDEX, 0x2800, 384},
    { "PROCESSING3_STACK", CORE_8_INDEX, 0x2a00, 384},
    { "PROCESSING4_STACK", CORE_8_INDEX, 0x2c00, 384},
    { "PROCESSING5_STACK", CORE_8_INDEX, 0x2e00, 384},
    { "PROCESSING6_STACK", CORE_8_INDEX, 0x3000, 384},
    { "DHD_TIMER_STACK", CORE_8_INDEX, 0x31a0, 32},
    { "DHD_TX_POST_UPDATE_FIFO_STACK", CORE_8_INDEX, 0x31c0, 32},
    { "PROCESSING7_STACK", CORE_8_INDEX, 0x3200, 384},
    { "DHD_TX_POST_0_STACK", CORE_8_INDEX, 0x3a00, 168},
    { "DHD_TX_POST_1_STACK", CORE_8_INDEX, 0x3b00, 168},
    { "DHD_TX_POST_2_STACK", CORE_8_INDEX, 0x3c00, 168},
    { "PROCESSING0_STACK", CORE_9_INDEX, 0x200, 384},
    { "PROCESSING1_STACK", CORE_9_INDEX, 0x400, 384},
    { "PROCESSING2_STACK", CORE_9_INDEX, 0x600, 384},
    { "SPU_RESPONSE_STACK", CORE_9_INDEX, 0x780, 96},
    { "PROCESSING3_STACK", CORE_9_INDEX, 0x800, 384},
    { "GENERAL_TIMER_STACK", CORE_9_INDEX, 0x980, 72},
    { "PROCESSING4_STACK", CORE_9_INDEX, 0xa00, 384},
    { "PROCESSING5_STACK", CORE_9_INDEX, 0xc00, 384},
    { "PROCESSING6_STACK", CORE_9_INDEX, 0xe00, 384},
    { "PROCESSING7_STACK", CORE_9_INDEX, 0x2000, 384},
    { "PROCESSING0_STACK", CORE_10_INDEX, 0x200, 384},
    { "PROCESSING1_STACK", CORE_10_INDEX, 0x400, 384},
    { "PROCESSING2_STACK", CORE_10_INDEX, 0x600, 384},
    { "PROCESSING3_STACK", CORE_10_INDEX, 0x800, 384},
    { "PROCESSING4_STACK", CORE_10_INDEX, 0xa00, 384},
    { "PROCESSING5_STACK", CORE_10_INDEX, 0x2000, 384},
    { "REPROCESSING_MCAST_STACK", CORE_10_INDEX, 0x21e0, 32},
    { "PROCESSING6_STACK", CORE_10_INDEX, 0x2200, 384},
    { "PROCESSING7_STACK", CORE_10_INDEX, 0x2400, 384},
    { "MULTICAST0_STACK", CORE_10_INDEX, 0x2600, 384},
    { "MULTICAST1_STACK", CORE_10_INDEX, 0x2800, 384},
    { "PROCESSING0_STACK", CORE_11_INDEX, 0xe00, 384},
    { "PROCESSING1_STACK", CORE_11_INDEX, 0x1800, 384},
    { "PROCESSING2_STACK", CORE_11_INDEX, 0x1a00, 384},
    { "PROCESSING3_STACK", CORE_11_INDEX, 0x1c00, 384},
    { "GENERAL_TIMER_STACK", CORE_11_INDEX, 0x1d80, 72},
    { "UPDATE_FIFO_STACK", CORE_11_INDEX, 0x23c0, 64},
    { "TX_TASK_DS_0_STACK", CORE_11_INDEX, 0x2500, 160},
    { "PROCESSING0_STACK", CORE_12_INDEX, 0xe00, 384},
    { "PROCESSING1_STACK", CORE_12_INDEX, 0x1800, 384},
    { "PROCESSING2_STACK", CORE_12_INDEX, 0x1a00, 384},
    { "PROCESSING3_STACK", CORE_12_INDEX, 0x1c00, 384},
    { "GENERAL_TIMER_STACK", CORE_12_INDEX, 0x1d80, 72},
    { "UPDATE_FIFO_STACK", CORE_12_INDEX, 0x23c0, 64},
    { "TX_TASK_DS_0_STACK", CORE_12_INDEX, 0x2500, 160},
    { "UPDATE_FIFO_STACK", CORE_13_INDEX, 0x10c0, 64},
    { "TX_TASK_DS_0_STACK", CORE_13_INDEX, 0x1100, 160},
    { "COMMON_REPROCESSING_STACK", CORE_13_INDEX, 0x11c0, 64},
    { "GENERAL_TIMER_STACK", CORE_13_INDEX, 0x1380, 72}
};
