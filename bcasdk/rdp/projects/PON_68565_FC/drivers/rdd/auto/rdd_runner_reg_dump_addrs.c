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
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x370 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x570 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x5c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x770 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x7be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x7c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x7fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x7ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x97c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9bf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x9c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x9fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_DISABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0xb70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xb7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0xbb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0xbc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0xbe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xd70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xd7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0xdb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DUMMY_TASK_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xdc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0xde0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TASK_IDX =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xdf4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0xdf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0xf70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0xfa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xfb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0xfb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_IDX =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfdf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0xfe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0xffc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2170 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x217c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x219f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x21a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x21a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21a5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x21a8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x21c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_1 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_1 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x370 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_1 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x570 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x5c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x770 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_1 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x7be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_1 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x7c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x7fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x7ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_1 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x97c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9bf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_1 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x9c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_1 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x9fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_1 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0xb70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xb7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_1 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_1 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0xbb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_1 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0xbc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_1 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0xbe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xd70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xd7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_1 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_1 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0xdb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_1 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0xdc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_IDX_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xddf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_1 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0xde0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TASK_IDX_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xdf4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_1 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0xdf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_1 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0xf70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_1 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0xfa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xfb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_1 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0xfb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfdf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_1 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0xfe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_1 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0xffc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_1 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_1 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2170 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_1 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x217c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_1 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x2190 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_1 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x2192 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2193 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x21a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_1 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_1 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_1 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_1 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_2 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_AUX_INT_SCRATCHPAD_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x370 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RXQ_SCRATCH_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_SCRATCHPAD_2 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_LOCAL_SCRATCH_2 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_2 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_2 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0xb70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xd70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_2 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xdfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xf70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_2 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0xfc8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_DISPATCHER_CREDIT_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xfd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xfdc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_2 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0xfe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_2 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_2 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2170 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x217c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_2 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2370 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x237c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_2 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x23be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_2 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x23fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2570 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_FROM_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x257c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25bf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_2 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_2 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_2 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RING_INTERRUPT_COUNTER_TABLE_2 =
{
	8,
	{
		{ dump_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, set_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_2 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_2 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x28f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_2 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_DESCRIPTOR_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BUFMNG_DESCRIPTOR_ENTRY, set_RDD_BUFMNG_DESCRIPTOR_ENTRY, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_2 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x29e8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_INTERRUPT_COALESCING_TABLE_2 =
{
	16,
	{
		{ dump_RDD_CPU_INTERRUPT_COALESCING_ENTRY, set_RDD_CPU_INTERRUPT_COALESCING_ENTRY, 0x29f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_XPM_PD_FIFO_TABLE_2 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_TC_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_CONTEXT_TABLE_2 =
{
	176,
	{
		{ dump_RDD_CSO_CONTEXT_ENTRY, set_RDD_CSO_CONTEXT_ENTRY, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TC_TO_CPU_RXQ_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT EXC_TC_TO_CPU_RXQ_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2cb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_2 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_2 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_2 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2db0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RXQ_DATA_BUF_TYPE_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_2 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2de0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_PD_FIFO_TABLE_2 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_2 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x2ea0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_TO_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2eb4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2eb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_UPDATE_FIFO_TABLE_2 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_2 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2ee0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_2 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x2ef0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_XPM_UPDATE_FIFO_TABLE_2 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_2 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_SCRATCH_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f3c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_2 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_2 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x2f5f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_2 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2f60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TASK_IDX_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f6c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_ADDR_2 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2f70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_2 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2f78 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f9f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_2 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2fa4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_2 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2fa8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_START_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fac },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_IDX_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fad },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fae },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_2 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x2faf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_TELEMETRY_BUFFER_LOCATION_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2fb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fb2 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_2 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x2fb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RING_DESCRIPTORS_TABLE_2 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_CPU_OBJ_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_TX_SCRATCHPAD_3 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_3 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_COALESCING_TABLE_3 =
{
	16,
	{
		{ dump_RDD_CPU_INTERRUPT_COALESCING_ENTRY, set_RDD_CPU_INTERRUPT_COALESCING_ENTRY, 0x770 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_3 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_3 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_3 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DDR_LATENCY_DBG_USEC_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x9fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SG_DESC_TABLE_3 =
{
	48,
	{
		{ dump_RDD_SG_DESC_ENTRY, set_RDD_SG_DESC_ENTRY, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_3 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0xbe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xd70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_3 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0xdc8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xdd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DDR_LATENCY_DBG_USEC_MAX_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xddc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_3 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0xde0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xf70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_INT_INTERRUPT_SCRATCH_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xf7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_3 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_3 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2170 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x217c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_3 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x21be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_3 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x21c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x21fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_3 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2370 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x237c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x23be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x23bf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_3 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x23fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x23ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2570 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x257c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_3 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_3 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x25b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_FLOW_ENABLE_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_3 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x25fb },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_3 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_3 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SRAM_PD_FIFO_3 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_TX_0_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_3 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x29e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TASK_IDX_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_3 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x29f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_TX_1_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_TX_RING_DESCRIPTOR_TABLE_3 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_3 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_3 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bdf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_3 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2be0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_DESCRIPTOR_TABLE_3 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2bf0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_3 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_3 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE_3 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2cb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_IDX_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2cdf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_3 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2ce0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_3 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2cfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SG_CONTEXT_TABLE_3 =
{
	64,
	{
		{ dump_RDD_SG_CONTEXT_ENTRY, set_RDD_SG_CONTEXT_ENTRY, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_SCRATCH_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2da0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_3 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2da8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_3 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2db0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT QUEUE_THRESHOLD_VECTOR_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_3 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2dd4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_3 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x2dd8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2de8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_3 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2df0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_3 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x2dfd },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RING_CPU_TX_DESCRIPTOR_DATA_TABLE_3 =
{
	16,
	{
		{ dump_RDD_RING_CPU_TX_DESCRIPTOR, set_RDD_RING_CPU_TX_DESCRIPTOR, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE_3 =
{
	8,
	{
		{ dump_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, set_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, 0x2e20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_TX_RING_INDICES_VALUES_TABLE_3 =
{
	4,
	{
		{ dump_RDD_CPU_TX_RING_INDICES, set_RDD_CPU_TX_RING_INDICES, 0x2e28 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_3 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2e30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SHADOW_RD_IDX_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2e38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2e40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SHADOW_WR_IDX_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2e50 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_3 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x2e58 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2e60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_NEXT_PTR_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2e70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_TX_SYNC_FIFO_TABLE_3 =
{
	8,
	{
		{ dump_RDD_CPU_TX_SYNC_FIFO_ENTRY, set_RDD_CPU_TX_SYNC_FIFO_ENTRY, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_4 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_4 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x370 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DATA_TRACE_SCRATCHPAD_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x570 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_4 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x770 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_4 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x7fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_4 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x97c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_INTERRUPT_ID_DDR_ADDR_4 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x9c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_4 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x9d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x9dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_4 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x9e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xb70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xb7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xbc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_4 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0xd70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_4 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0xd78 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_4 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0xdbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_4 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0xdc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0xdfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_4 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0xf70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfbf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_4 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xffe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_4 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_4 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x2170 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_4 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x21b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DATA_TRACE_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FWSPC_INTR_DDR_ADDR_4 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x21f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_COALESCING_TABLE_4 =
{
	6,
	{
		{ dump_RDD_SCORE_COALESCING, set_RDD_SCORE_COALESCING, 0x21f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_4 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x21fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_4 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_SDR_DB_TABLE_4 =
{
	32,
	{
		{ dump_RDD_SCORE_SDR_DB_ENTRY, set_RDD_SCORE_SDR_DB_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_4 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FWSPC_IN_WKB_SCRATCH_4 =
{
	256,
	{
		{ dump_RDD_DHD_WKB, set_RDD_DHD_WKB, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FWSPC_OUT_FTE_SCRATCH_4 =
{
	256,
	{
		{ dump_RDD_DHD_WKB, set_RDD_DHD_WKB, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FWSPC_RADIO_CONFIG_TABLE_4 =
{
	112,
	{
		{ dump_RDD_DHD_FWSPC_RADIO_CONFIG, set_RDD_DHD_FWSPC_RADIO_CONFIG, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_4 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x27e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_4 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DATA_TRACE_UPDATE_FIFO_TABLE_4 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_4 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TASK_IDX_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_4 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x28f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FWSPC_IN_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DATA_TRACE_PD_FIFO_TABLE_4 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_4 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x29e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_4 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x29f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_4 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x29fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FWSPC_OUT_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_4 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2ab0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_IDX_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ab4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ab5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_4 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x2ab6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ab7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_4 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x2ab8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_4 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_4 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_4 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_4 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2be0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_MSG_RING_DESCRIPTOR_TABLE_4 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2c40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FWSPC_IN_REQ_RING_DESCRIPTOR_TABLE_4 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_QSTAT_RING_DESCRIPTOR_TABLE_4 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FWSPC_IN_CNF_RING_DESCRIPTOR_TABLE_4 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_BNL_RING_DESCRIPTOR_TABLE_4 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2d40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FWSPC_OUT_REQ_RING_DESCRIPTOR_TABLE_4 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FWSPC_OUT_CNF_RING_DESCRIPTOR_TABLE_4 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_AUX_INFO_CACHE_TABLE_5 =
{
	48,
	{
		{ dump_RDD_DHD_AUX_INFO_CACHE_ENTRY, set_RDD_DHD_AUX_INFO_CACHE_ENTRY, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_POST_COMMON_RADIO_DATA_5 =
{
	192,
	{
		{ dump_RDD_DHD_POST_COMMON_RADIO_ENTRY, set_RDD_DHD_POST_COMMON_RADIO_ENTRY, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_5 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x7fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_5 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_5 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0xb70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xbc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FLOW_RING_CACHE_CTX_TABLE_5 =
{
	16,
	{
		{ dump_RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY, set_RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_5 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDSVC_WLAN_TXPOST_PARAMS_TABLE_5 =
{
	2,
	{
		{ dump_RDD_SPDSVC_WLAN_TXPOST_PARAMS, set_RDD_SPDSVC_WLAN_TXPOST_PARAMS, 0xfbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_5 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0xffe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_5 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2170 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21bf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_5 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x21c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_5 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2370 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x237c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_5 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_5 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x23b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_5 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_5 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x23e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_5 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2570 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x257c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_5 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_UPDATE_FIFO_TABLE_5 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_TIMER_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_MIRRORING_DISPATCHER_CREDIT_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2770 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TASK_IDX_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x277c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_UPDATE_FIFO_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_5 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_5 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x27df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_5 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x27e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_5 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x27f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_5 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_5 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_5 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_5 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_5 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x29b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_5 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x29e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_5 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x29fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_5 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2b78 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_5 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_CPU_INT_ID_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ba0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_5 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2ba8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_5 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2bb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_IDX_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bbc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bbd },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_5 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x2bbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bbf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_MIRRORING_MINIFPM_PARAMS_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_5 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x2bd8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2be0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_TX_POST_VALUE_5 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_5 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_5 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_TX_COALESCE_BUFFER_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_5 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_PD_FIFO_TABLE_5 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_0_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_1_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_5 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x3500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_L2_HEADER_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FLOW_RING_CACHE_LKP_TABLE_5 =
{
	2,
	{
		{ dump_RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY, set_RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY, 0x3700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_6 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_6 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x370 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_6 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x570 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x5c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x770 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT REPROCESSING_MCAST_PD_FIFO_TABLE_6 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_6 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x7c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x7fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT REPROCESSING_MCAST_DISPATCHER_CREDIT_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x97c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_6 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MCAST_MAX_REPLICATION_FLAG_TABLE_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x9be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x9c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x9ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_6 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0xb70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xb7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_6 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xbbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xbbf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_6 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0xbc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_6 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0xbf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_6 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_6 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_6 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2170 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_BAD_IPV4_HDR_CSUM_PACKETS_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x217c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_6 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x21b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TASK_IDX_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x21bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_6 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x21c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_6 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x21e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_6 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2370 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT REPROCESSING_MCAST_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x23a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT REPROCESSING_MCAST_UPDATE_FIFO_TABLE_6 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_6 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x23e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_6 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x23f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_6 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x23f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCAM_GENERIC_FIELDS_6 =
{
	2,
	{
		{ dump_RDD_TCAM_GENERIC, set_RDD_TCAM_GENERIC, 0x2570 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_6 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT LLQ_SELECTOR_ECN_MASK_6 =
{
	1,
	{
		{ dump_RDD_LLQ_SELECTOR_ECN, set_RDD_LLQ_SELECTOR_ECN, 0x259f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_6 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x25a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_6 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x25b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_6 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x25e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_6 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MULTICAST0_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_6 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2770 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_IDX_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277d },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_6 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCAM_TABLE_CFG_TABLE_6 =
{
	1,
	{
		{ dump_RDD_TCAM_TABLE_CFG, set_RDD_TCAM_TABLE_CFG, 0x2790 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x27a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MULTICAST_KEY_MASK_6 =
{
	4,
	{
		{ dump_RDD_MULTICAST_KEY_MASK_ENTRY, set_RDD_MULTICAST_KEY_MASK_ENTRY, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MULTICAST1_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_6 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_6 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_6 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_6 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_PD_FIFO_TABLE_7 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_COMPLETE_COMMON_RADIO_DATA_7 =
{
	320,
	{
		{ dump_RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY, set_RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_PROFILE_TABLE_7 =
{
	4,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE, set_RDD_RATE_LIMITER_PROFILE, 0x680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_7 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, set_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, 0x700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_7 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_SCHEDULING_QUEUE_TABLE_7 =
{
	10,
	{
		{ dump_RDD_SCHEDULING_QUEUE_DESCRIPTOR, set_RDD_SCHEDULING_QUEUE_DESCRIPTOR, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_SCRATCHPAD_7 =
{
	8,
	{
		{ dump_RDD_BUFFER_CONG_Q_OCCUPANCY, set_RDD_BUFFER_CONG_Q_OCCUPANCY, 0xb40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SERVICE_QUEUES_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_7 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, set_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_DCL_IMG_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xd00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_7 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_0_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_BUDGET_VALID_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xe70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_1_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SERVICE_QUEUES_SCRATCHPAD_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xef0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_AQM_QUEUE_TABLE_7 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0xf48 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_7 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0xfc8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_SECONDARY_SCHEDULER_TABLE_7 =
{
	12,
	{
		{ dump_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, set_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, 0xfd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xfdc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_7 =
{
	1,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE_RESIDUE, set_RDD_RATE_LIMITER_PROFILE_RESIDUE, 0xfe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_0_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_1_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_DQM_NOT_EMPTY_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x10b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_7 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x10b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_BUFFER_CONG_MGT_CFG_7 =
{
	48,
	{
		{ dump_RDD_BUFFER_CONG_MGT, set_RDD_BUFFER_CONG_MGT, 0x10c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_DISPATCHER_CREDIT_TABLE_7 =
{
	12,
	{
		{ dump_RDD_DISPATCHER_CREDIT_DESCRIPTOR, set_RDD_DISPATCHER_CREDIT_DESCRIPTOR, 0x10f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_UPDATE_FIFO_START_INDEX_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x10fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_ENABLED_QUEUES_TABLE_7 =
{
	34,
	{
		{ dump_RDD_ENABLED_QUEUES_ENTRY, set_RDD_ENABLED_QUEUES_ENTRY, 0x1100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x1122 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TASK_IDX_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1124 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_PCAP_CFG_7 =
{
	4,
	{
		{ dump_RDD_DHD_PCAP_CONFIG, set_RDD_DHD_PCAP_CONFIG, 0x1128 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_7 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x1130 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_FIRST_QUEUE_MAPPING_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x113c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x113e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x113f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_UPDATE_FIFO_TABLE_7 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x1140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_7 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x1160 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_DCL_DATA_BASE_7 =
{
	32,
	{
		{ dump_RDD_DCL_DATA, set_RDD_DCL_DATA, 0x1180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_BUFMNG_STATUS_TABLE_7 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x11a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_FLOW_RING_BUFFER_7 =
{
	16,
	{
		{ dump_RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT, set_RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT, 0x11c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_FW_FLUSH_TABLE_7 =
{
	28,
	{
		{ dump_RDD_FW_FLUSH_ENTRY, set_RDD_FW_FLUSH_ENTRY, 0x11e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_IDX_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x11fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x11fd },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x11fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_7 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x1200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_SCHEDULER_TABLE_7 =
{
	24,
	{
		{ dump_RDD_SCHEDULER_DESCRIPTOR, set_RDD_SCHEDULER_DESCRIPTOR, 0x1220 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_MIRRORING_MINIFPM_PARAMS_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1238 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1240 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_7 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x1260 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RX_POST_RING_SIZE_7 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x1278 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_7 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x1280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_SCHEDULER_POOL_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x12a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x12c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_AQM_QUEUE_TIMER_TABLE_7 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, set_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, 0x12e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_7 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x1300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_7 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x1320 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1330 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_FPM_REPLY_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1340 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDSVC_WLAN_GEN_PARAMS_TABLE_7 =
{
	10,
	{
		{ dump_RDD_SPDSVC_WLAN_GEN_PARAMS, set_RDD_SPDSVC_WLAN_GEN_PARAMS, 0x1350 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_7 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x1360 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RX_POST_FLOW_RING_BUFFER_7 =
{
	16,
	{
		{ dump_RDD_DHD_RX_POST_DESCRIPTOR_HWSPC, set_RDD_DHD_RX_POST_DESCRIPTOR_HWSPC, 0x1380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_7 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x13a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_TX_COMPLETE_VALUE_7 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x13b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_RING_SIZE_7 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x13b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_RX_COMPLETE_VALUE_7 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x13c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_RING_SIZE_7 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x13c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_RX_POST_VALUE_7 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x13d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_CPU_INT_ID_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x13e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SQ_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_7 =
{
	20,
	{
		{ dump_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, set_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, 0x1400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1420 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_FLOW_RING_BUFFER_7 =
{
	8,
	{
		{ dump_RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32, set_RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32, 0x1480 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT US_TM_PD_FIFO_TABLE_8 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT WAN_EPON_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_SECONDARY_SCHEDULER_TABLE_8 =
{
	12,
	{
		{ dump_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, set_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, 0x1200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_RATE_LIMITER_PROFILE_TABLE_8 =
{
	4,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE, set_RDD_RATE_LIMITER_PROFILE, 0x1380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_SCHEDULER_TABLE_8 =
{
	24,
	{
		{ dump_RDD_SCHEDULER_DESCRIPTOR, set_RDD_SCHEDULER_DESCRIPTOR, 0x1400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MIRRORING_SCRATCH_8 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x1718 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_8 =
{
	1,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE_RESIDUE, set_RDD_RATE_LIMITER_PROFILE_RESIDUE, 0x1720 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_DCL_IMG_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_SCHEDULING_QUEUE_TABLE_8 =
{
	10,
	{
		{ dump_RDD_SCHEDULING_QUEUE_DESCRIPTOR, set_RDD_SCHEDULING_QUEUE_DESCRIPTOR, 0x1800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT REPORT_BBH_TX_QUEUE_ID_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1d28 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_RATE_LIMITER_BUDGET_VALID_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1d30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_SCRATCHPAD_8 =
{
	8,
	{
		{ dump_RDD_BUFFER_CONG_Q_OCCUPANCY, set_RDD_BUFFER_CONG_Q_OCCUPANCY, 0x1d40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT US_TM_TM_FLOW_CNTR_TABLE_8 =
{
	1,
	{
		{ dump_RDD_TM_FLOW_CNTR_ENTRY, set_RDD_TM_FLOW_CNTR_ENTRY, 0x1d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT US_TM_BBH_QUEUE_TABLE_8 =
{
	8,
	{
		{ dump_RDD_BBH_QUEUE_DESCRIPTOR, set_RDD_BBH_QUEUE_DESCRIPTOR, 0x1e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CHANNEL_STASH_LEFTOVER_TABLE_8 =
{
	8,
	{
		{ dump_RDD_CHANNEL_STASH_LEFTOVER_ENTRY, set_RDD_CHANNEL_STASH_LEFTOVER_ENTRY, 0x1f08 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_8 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x1f10 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_8 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x1f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_8 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x1f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_TX_TRUNCATE_MIRRORING_TABLE_8 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x1f7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_8 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x1f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_8 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, set_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT EPON_UPDATE_FIFO_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2420 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_DQM_NOT_EMPTY_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2440 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GHOST_REPORTING_GLOBAL_CFG_8 =
{
	4,
	{
		{ dump_RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY, set_RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY, 0x2474 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_8 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2478 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_FPM_BUFMNG_RELEASE_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2480 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT REPORTING_QUEUE_ACCUMULATED_TABLE_8 =
{
	16,
	{
		{ dump_RDD_QM_QUEUE_COUNTER_DATA, set_RDD_QM_QUEUE_COUNTER_DATA, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT REPORTING_QUEUE_COUNTER_TABLE_8 =
{
	2,
	{
		{ dump_RDD_REPORTING_QUEUE_COUNTER, set_RDD_REPORTING_QUEUE_COUNTER, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE_8 =
{
	8,
	{
		{ dump_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, set_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, 0x2708 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_DISPATCHER_CREDIT_TABLE_8 =
{
	12,
	{
		{ dump_RDD_DISPATCHER_CREDIT_DESCRIPTOR, set_RDD_DISPATCHER_CREDIT_DESCRIPTOR, 0x2710 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x271c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT REPORTING_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2720 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT US_BUFFER_CONG_MGT_CFG_8 =
{
	48,
	{
		{ dump_RDD_BUFFER_CONG_MGT, set_RDD_BUFFER_CONG_MGT, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_DISPATCHER_CREDIT_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2770 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x277c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_STASH_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_8 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, set_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_FW_FLUSH_TABLE_8 =
{
	28,
	{
		{ dump_RDD_FW_FLUSH_ENTRY, set_RDD_FW_FLUSH_ENTRY, 0x2c20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TASK_IDX_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c3c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_ENABLED_QUEUES_TABLE_8 =
{
	34,
	{
		{ dump_RDD_ENABLED_QUEUES_ENTRY, set_RDD_ENABLED_QUEUES_ENTRY, 0x2c40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2c62 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_8 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2c64 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BBH_TX_EPON_WAKE_UP_DATA_TABLE_8 =
{
	8,
	{
		{ dump_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, set_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, 0x2c68 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DISPATCHER_CREDIT_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_8 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2c7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BBH_TX_EGRESS_REPORT_COUNTER_TABLE_8 =
{
	8,
	{
		{ dump_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, set_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, 0x2cc8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_8 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2cd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT US_TM_BBH_TX_WAN_0_FIFO_BYTES_USED_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2cdc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT US_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_8 =
{
	20,
	{
		{ dump_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, set_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, 0x2ce0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT US_TM_WAN_0_BB_DESTINATION_TABLE_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cf4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_VPORT_TO_RL_OVERHEAD_TABLE_8 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2cf6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2cf7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MAC_TYPE_8 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x2cf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT US_TM_FIRST_QUEUE_MAPPING_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cfa },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2cfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_EXCEPTION_8 =
{
	1,
	{
		{ dump_RDD_TX_EXCEPTION_ENTRY, set_RDD_TX_EXCEPTION_ENTRY, 0x2cfd },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BBH_TX_US_WAN_0_FIFO_BYTES_THRESHOLD_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT WAN_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_STASH_BIT_VECTOR_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2da0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_IDX_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2db4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2db5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BBH_TX_INGRESS_COUNTER_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2db6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2db7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT WAN_0_BBH_TX_FIFO_SIZE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2db8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_8 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2df0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_RING_BUFMGT_CNT_TABLE_8 =
{
	264,
	{
		{ dump_RDD_FPM_RING_BUFMNG_CNT, set_RDD_FPM_RING_BUFMNG_CNT, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT US_TM_CPU_TX_ABS_COUNTERS_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f08 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT XGPON_REPORT_ZERO_SENT_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f88 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_8 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2fa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BBH_TX_EPON_EGRESS_COUNTER_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GHOST_REPORTING_QUEUE_STATUS_BIT_VECTOR_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT REPORTING_QUEUE_DESCRIPTOR_TABLE_8 =
{
	4,
	{
		{ dump_RDD_REPORTING_QUEUE_DESCRIPTOR, set_RDD_REPORTING_QUEUE_DESCRIPTOR, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_SCHEDULER_POOL_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3210 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT QUEUE_TO_REPORT_BIT_VECTOR_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3360 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_DCL_DATA_BASE_8 =
{
	32,
	{
		{ dump_RDD_DCL_DATA, set_RDD_DCL_DATA, 0x3380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_TABLE_8 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x33c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_AQM_QUEUE_TABLE_8 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT EPON_UPDATE_FIFO_TABLE_8 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x3640 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BBH_TX_EPON_INGRESS_COUNTER_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT US_TM_TX_OCTETS_COUNTERS_TABLE_8 =
{
	8,
	{
		{ dump_RDD_PACKETS_AND_BYTES, set_RDD_PACKETS_AND_BYTES, 0x36a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PON_TM_AQM_QUEUE_TIMER_TABLE_8 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, set_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, 0x3700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_8 =
{
	40,
	{
		{ dump_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, set_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, 0x37c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_8 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x3800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT REPORTING_COUNTER_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT UDPSPDT_STREAM_RX_STAT_TABLE_9 =
{
	48,
	{
		{ dump_RDD_UDPSPDT_STREAM_RX_STAT, set_RDD_UDPSPDT_STREAM_RX_STAT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DS_TM_TM_FLOW_CNTR_TABLE_9 =
{
	1,
	{
		{ dump_RDD_TM_FLOW_CNTR_ENTRY, set_RDD_TM_FLOW_CNTR_ENTRY, 0xc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_PD_TABLE_9 =
{
	16,
	{
		{ dump_RDD_PROCESSING_RX_DESCRIPTOR, set_RDD_PROCESSING_RX_DESCRIPTOR, 0x100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_RATE_LIMITER_BUDGET_VALID_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x110 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_9 =
{
	1,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE_RESIDUE, set_RDD_RATE_LIMITER_PROFILE_RESIDUE, 0x120 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_RATE_LIMITER_PROFILE_TABLE_9 =
{
	4,
	{
		{ dump_RDD_RATE_LIMITER_PROFILE, set_RDD_RATE_LIMITER_PROFILE, 0x180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_AQM_QUEUE_TABLE_9 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_9 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x360 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_DCL_IMG_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_SCHEDULING_QUEUE_TABLE_9 =
{
	10,
	{
		{ dump_RDD_SCHEDULING_QUEUE_DESCRIPTOR, set_RDD_SCHEDULING_QUEUE_DESCRIPTOR, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_9 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x770 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_SCRATCHPAD_9 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_STREAM_TABLE_9 =
{
	392,
	{
		{ dump_RDD_TCPSPDTEST_STREAM, set_RDD_TCPSPDTEST_STREAM, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_CNTR_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_TIMER_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_9 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0xe80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDSVC_ANALYZER_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_DISPATCHER_CREDIT_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xfb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xfbc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT COMMON_REPROCESSING_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_9 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, set_RDD_RATE_LIMITER_BUDGET_DESCRIPTOR, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_SCRATCHPAD_9 =
{
	8,
	{
		{ dump_RDD_BUFFER_CONG_Q_OCCUPANCY, set_RDD_BUFFER_CONG_Q_OCCUPANCY, 0x12c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_SCHEDULER_TABLE_9 =
{
	24,
	{
		{ dump_RDD_SCHEDULER_DESCRIPTOR, set_RDD_SCHEDULER_DESCRIPTOR, 0x1300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_9 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x13a8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDSVC_GEN_DISPATCHER_CREDIT_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x13b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x13bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_9 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x13c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x13fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_9 =
{
	8,
	{
		{ dump_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, set_RDD_RATE_LIMITER_PARAMS_DESCRIPTOR, 0x1400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_9 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x16c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDSVC_TCPSPDTEST_COMMON_TABLE_9 =
{
	2,
	{
		{ dump_RDD_SPDSVC_TCPSPDTEST_COMMON_ENTRY, set_RDD_SPDSVC_TCPSPDTEST_COMMON_ENTRY, 0x16fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_TASK_0_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_FW_FLUSH_TABLE_9 =
{
	28,
	{
		{ dump_RDD_FW_FLUSH_ENTRY, set_RDD_FW_FLUSH_ENTRY, 0x17a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_DCL_MULTIPLE_CNTR_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x17bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_9 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x17c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DS_TM_BB_DESTINATION_TABLE_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x17fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PKTGEN_TX_STREAM_TABLE_9 =
{
	136,
	{
		{ dump_RDD_PKTGEN_TX_STREAM_ENTRY, set_RDD_PKTGEN_TX_STREAM_ENTRY, 0x1800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_9 =
{
	8,
	{
		{ dump_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, set_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, 0x1a20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MIRRORING_SCRATCH_9 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x1a38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDSVC_GEN_PARAMS_TABLE_9 =
{
	60,
	{
		{ dump_RDD_SPDSVC_GEN_PARAMS, set_RDD_SPDSVC_GEN_PARAMS, 0x1a40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TASK_IDX_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1a7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDSVC_GEN_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_TASK_1_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_EPON_CONTROL_SCRATCH_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1ba0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_WAN_VIQ_EXCLUSIVE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1bb6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1bb7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_9 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x1bb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BUFFER_CONG_DQM_NOT_EMPTY_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_9 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x1bf4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_ABS_RECYCLE_COUNTERS_9 =
{
	8,
	{
		{ dump_RDD_TX_ABS_RECYCLE_COUNTERS_ENTRY, set_RDD_TX_ABS_RECYCLE_COUNTERS_ENTRY, 0x1bf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_9 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x1c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_TASK_2_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_ENGINE_GLOBAL_TABLE_9 =
{
	20,
	{
		{ dump_RDD_TCPSPDTEST_ENGINE_GLOBAL_INFO, set_RDD_TCPSPDTEST_ENGINE_GLOBAL_INFO, 0x1ea0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_9 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x1eb4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PKTGEN_CURR_SBPM_HDR_PTR_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x1eb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DS_BUFFER_CONG_MGT_CFG_9 =
{
	48,
	{
		{ dump_RDD_BUFFER_CONG_MGT, set_RDD_BUFFER_CONG_MGT, 0x1ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_DOWNLOAD_DISPATCHER_CREDIT_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1ef0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT MAC_TYPE_9 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x1efc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DS_TM_FIRST_QUEUE_MAPPING_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x1efe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_RX_MIRRORING_SCRATCHPAD_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PKTGEN_NUM_OF_AVAIL_SBPM_HDRS_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x1f88 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_DISPATCHER_CREDIT_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1f90 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1f9c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TX_EXCEPTION_9 =
{
	1,
	{
		{ dump_RDD_TX_EXCEPTION_ENTRY, set_RDD_TX_EXCEPTION_ENTRY, 0x1f9d },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT CORE_IDX_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1f9e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1f9f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_9 =
{
	20,
	{
		{ dump_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, set_RDD_PI2_PROBABILITY_CALC_DESCRIPTOR, 0x1fa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_DIRECT_ENABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1fb4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1fb5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BACKUP_BBH_INGRESS_COUNTERS_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1fb6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT BACKUP_BBH_EGRESS_COUNTERS_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1fb7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PKTGEN_SBPM_END_PTR_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x1fb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_ENABLED_QUEUES_TABLE_9 =
{
	34,
	{
		{ dump_RDD_ENABLED_QUEUES_ENTRY, set_RDD_ENABLED_QUEUES_ENTRY, 0x1fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT COMMON_REPROCESSING_DISPATCHER_CREDIT_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1ff0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DS_TM_PD_FIFO_TABLE_9 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_DOWNLOAD_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT UDPSPDT_STREAM_TX_STAT_TABLE_9 =
{
	40,
	{
		{ dump_RDD_UDPSPDT_STREAM_TX_STAT, set_RDD_UDPSPDT_STREAM_TX_STAT, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_9 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2ca0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_TABLE_9 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_TIMER_DISPATCHER_CREDIT_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ce0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_9 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2cf0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_9 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT UDPSPDT_TX_PARAMS_TABLE_9 =
{
	24,
	{
		{ dump_RDD_UDPSPDT_TX_PARAMS, set_RDD_UDPSPDT_TX_PARAMS, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_SCHEDULER_POOL_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT UDPSPDT_SCRATCH_TABLE_9 =
{
	8,
	{
		{ dump_RDD_UDPSPDT_SCRATCH_IPERF3_RX, set_RDD_UDPSPDT_SCRATCH_IPERF3_RX, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PKTGEN_SBPM_EXTS_9 =
{
	4,
	{
		{ dump_RDD_PKTGEN_SBPM_EXT, set_RDD_PKTGEN_SBPM_EXT, 0x2f28 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PKTGEN_SESSION_DATA_9 =
{
	32,
	{
		{ dump_RDD_PKTGEN_TX_PARAMS, set_RDD_PKTGEN_TX_PARAMS, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PKTGEN_BBMSG_REPLY_SCRATCH_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PKTGEN_TX_STREAM_SCRATCH_TABLE_9 =
{
	8,
	{
		{ dump_RDD_PKTGEN_TX_STREAM_SCRATCH_ENTRY, set_RDD_PKTGEN_TX_STREAM_SCRATCH_ENTRY, 0x2f70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_AQM_QUEUE_TIMER_TABLE_9 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, set_RDD_AQM_QUEUE_TIMER_DESCRIPTOR, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_9 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_SECONDARY_SCHEDULER_TABLE_9 =
{
	12,
	{
		{ dump_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, set_RDD_SECONDARY_SCHEDULER_DESCRIPTOR, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3060 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDSVC_ANALYZER_PD_FIFO_TABLE_9 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT COMMON_REPROCESSING_UPDATE_FIFO_TABLE_9 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x3140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PKTGEN_SBPM_HDR_BNS_9 =
{
	2,
	{
		{ dump_RDD_PKTGEN_SBPM_HDR_BN, set_RDD_PKTGEN_SBPM_HDR_BN, 0x3180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT SPDSVC_ANALYZER_UPDATE_FIFO_TABLE_9 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x31c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT COMMON_REPROCESSING_PD_FIFO_TABLE_9 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_DOWNLOAD_UPDATE_FIFO_TABLE_9 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x3240 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_DOWNLOAD_PD_FIFO_TABLE_9 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_UPDATE_FIFO_TABLE_9 =
{
	4,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x32c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_PD_FIFO_TABLE_9 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DS_TM_CPU_TX_ABS_COUNTERS_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3340 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_9 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x33c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_QUEUE_TABLE_9 =
{
	8,
	{
		{ dump_RDD_BBH_QUEUE_DESCRIPTOR, set_RDD_BBH_QUEUE_DESCRIPTOR, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_9 =
{
	40,
	{
		{ dump_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, set_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, 0x3440 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_9 =
{
	8,
	{
		{ dump_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, set_RDD_BBH_TX_EGRESS_COUNTER_ENTRY, 0x34c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT ETH_TM_DCL_DATA_BASE_9 =
{
	32,
	{
		{ dump_RDD_DCL_DATA, set_RDD_DCL_DATA, 0x3500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM68565
static DUMP_RUNNERREG_STRUCT PKTGEN_FPM_UG_MGMT_9 =
{
	20,
	{
		{ dump_RDD_PKTGEN_FPM_UG_MGMT_ENTRY, set_RDD_PKTGEN_FPM_UG_MGMT_ENTRY, 0x3540 },
		{ 0, 0 },
	}
};
#endif

TABLE_STRUCT RUNNER_TABLES[NUMBER_OF_TABLES] =
{
#if defined BCM68565
	{ "SHARED_DEBUG_BUFFER", 1, CORE_0_INDEX, &SHARED_DEBUG_BUFFER, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING0_STACK", 1, CORE_0_INDEX, &PROCESSING0_STACK, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_GEN_PARAM", 1, CORE_0_INDEX, &SPDTEST_GEN_PARAM, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_TABLE", 1, CORE_0_INDEX, &VPORT_CFG_TABLE, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_0_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING1_STACK", 1, CORE_0_INDEX, &PROCESSING1_STACK, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_0_INDEX, &INGRESS_FILTER_L2_REASON_TABLE, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_0_INDEX, &CPU_REASON_TO_METER_TABLE, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_0_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING2_STACK", 1, CORE_0_INDEX, &PROCESSING2_STACK, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "RSS_INDIRECTION_TABLE", 1, CORE_0_INDEX, &RSS_INDIRECTION_TABLE, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_TABLE", 1, CORE_0_INDEX, &RX_MIRRORING_TABLE, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "DOS_DROP_REASONS_CFG", 1, CORE_0_INDEX, &DOS_DROP_REASONS_CFG, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_0_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_0_INDEX, &SPDTEST_NUM_OF_RX_FLOWS, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_0_INDEX, &LOOPBACK_WAN_FLOW_TABLE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING3_STACK", 1, CORE_0_INDEX, &PROCESSING3_STACK, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_0_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "MUTEX_TABLE", 1, CORE_0_INDEX, &MUTEX_TABLE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_0_INDEX, &LOOPBACK_QUEUE_TABLE, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_ID_TABLE", 1, CORE_0_INDEX, &CORE_ID_TABLE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PRINTR_CNTR", 1, CORE_0_INDEX, &PRINTR_CNTR, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_EX_TABLE", 1, CORE_0_INDEX, &VPORT_CFG_EX_TABLE, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_0_INDEX, &LLQ_SELECTOR_ECN_MASK, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_DISABLE", 1, CORE_0_INDEX, &CSO_DISABLE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING4_STACK", 1, CORE_0_INDEX, &PROCESSING4_STACK, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_0_INDEX, &PROCESSING_CSO_STAT_TABLE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_0_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PADDING_ZERO_BUFFER", 1, CORE_0_INDEX, &PADDING_ZERO_BUFFER, 7, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_CFG_TABLE", 1, CORE_0_INDEX, &SCORE_CFG_TABLE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_0_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_STATUS_TABLE", 1, CORE_0_INDEX, &BUFMNG_STATUS_TABLE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING5_STACK", 1, CORE_0_INDEX, &PROCESSING5_STACK, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FPM_THRESHOLDS", 1, CORE_0_INDEX, &DHD_FPM_THRESHOLDS, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_0_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_0_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_TABLE", 1, CORE_0_INDEX, &DEBUG_PRINT_TABLE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DUMMY_TASK_STACK", 1, CORE_0_INDEX, &DUMMY_TASK_STACK, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_HW_CFG", 1, CORE_0_INDEX, &DHD_HW_CFG, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TASK_IDX", 1, CORE_0_INDEX, &TASK_IDX, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SYSTEM_CONFIGURATION", 1, CORE_0_INDEX, &SYSTEM_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING6_STACK", 1, CORE_0_INDEX, &PROCESSING6_STACK, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "TCAM_GENERIC_FIELDS", 1, CORE_0_INDEX, &TCAM_GENERIC_FIELDS, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_0_INDEX, &CPU_METER_TO_POLICER_TABLE, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RADIO_CFG", 1, CORE_0_INDEX, &DHD_RADIO_CFG, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_0_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_0_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_0_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_IDX", 1, CORE_0_INDEX, &CORE_IDX, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_GLOBAL_CFG", 1, CORE_0_INDEX, &FPM_GLOBAL_CFG, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_0_INDEX, &RX_MIRRORING_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_0_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING7_STACK", 1, CORE_0_INDEX, &PROCESSING7_STACK, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "GDX_PARAMS_TABLE", 1, CORE_0_INDEX, &GDX_PARAMS_TABLE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_0_INDEX, &TX_MIRRORING_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_0_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_0_INDEX, &DEBUG_PRINT_CORE_LOCK, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_0_INDEX, &FW_ERROR_VECTOR_TABLE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_0_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SRAM_DUMMY_STORE", 1, CORE_0_INDEX, &SRAM_DUMMY_STORE, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_0_INDEX, &TCAM_TABLE_CFG_TABLE, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_0_INDEX, &BITS_CALC_MASKS_TABLE, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_FLOW_TABLE", 1, CORE_0_INDEX, &RX_FLOW_TABLE, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "POLICER_PARAMS_TABLE", 1, CORE_0_INDEX, &POLICER_PARAMS_TABLE, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_0_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_0_INDEX, &INGRESS_FILTER_PROFILE_TABLE, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "SHARED_DEBUG_BUFFER", 1, CORE_1_INDEX, &SHARED_DEBUG_BUFFER_1, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING0_STACK", 1, CORE_1_INDEX, &PROCESSING0_STACK_1, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_GEN_PARAM", 1, CORE_1_INDEX, &SPDTEST_GEN_PARAM_1, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_TABLE", 1, CORE_1_INDEX, &VPORT_CFG_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_1_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING1_STACK", 1, CORE_1_INDEX, &PROCESSING1_STACK_1, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_1_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_1_INDEX, &CPU_REASON_TO_METER_TABLE_1, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_1_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_1, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING2_STACK", 1, CORE_1_INDEX, &PROCESSING2_STACK_1, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "RSS_INDIRECTION_TABLE", 1, CORE_1_INDEX, &RSS_INDIRECTION_TABLE_1, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_TABLE", 1, CORE_1_INDEX, &RX_MIRRORING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "DOS_DROP_REASONS_CFG", 1, CORE_1_INDEX, &DOS_DROP_REASONS_CFG_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_1_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_1_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_1_INDEX, &LOOPBACK_WAN_FLOW_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING3_STACK", 1, CORE_1_INDEX, &PROCESSING3_STACK_1, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_1_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "MUTEX_TABLE", 1, CORE_1_INDEX, &MUTEX_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_1_INDEX, &LOOPBACK_QUEUE_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_ID_TABLE", 1, CORE_1_INDEX, &CORE_ID_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PRINTR_CNTR", 1, CORE_1_INDEX, &PRINTR_CNTR_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_EX_TABLE", 1, CORE_1_INDEX, &VPORT_CFG_EX_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_1_INDEX, &LLQ_SELECTOR_ECN_MASK_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_DISABLE", 1, CORE_1_INDEX, &CSO_DISABLE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING4_STACK", 1, CORE_1_INDEX, &PROCESSING4_STACK_1, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_1_INDEX, &PROCESSING_CSO_STAT_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_1_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PADDING_ZERO_BUFFER", 1, CORE_1_INDEX, &PADDING_ZERO_BUFFER_1, 7, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_CFG_TABLE", 1, CORE_1_INDEX, &SCORE_CFG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_1_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_1, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_STATUS_TABLE", 1, CORE_1_INDEX, &BUFMNG_STATUS_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING5_STACK", 1, CORE_1_INDEX, &PROCESSING5_STACK_1, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FPM_THRESHOLDS", 1, CORE_1_INDEX, &DHD_FPM_THRESHOLDS_1, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_1_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_1_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_1, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_TABLE", 1, CORE_1_INDEX, &DEBUG_PRINT_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_1_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_IDX", 1, CORE_1_INDEX, &CORE_IDX_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_HW_CFG", 1, CORE_1_INDEX, &DHD_HW_CFG_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TASK_IDX", 1, CORE_1_INDEX, &TASK_IDX_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SYSTEM_CONFIGURATION", 1, CORE_1_INDEX, &SYSTEM_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING6_STACK", 1, CORE_1_INDEX, &PROCESSING6_STACK_1, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "TCAM_GENERIC_FIELDS", 1, CORE_1_INDEX, &TCAM_GENERIC_FIELDS_1, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_1_INDEX, &CPU_METER_TO_POLICER_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RADIO_CFG", 1, CORE_1_INDEX, &DHD_RADIO_CFG_1, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_1_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_1, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_1_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_1_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_1_INDEX, &DEBUG_PRINT_CORE_LOCK_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_GLOBAL_CFG", 1, CORE_1_INDEX, &FPM_GLOBAL_CFG_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_1_INDEX, &RX_MIRRORING_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_1_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_1, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING7_STACK", 1, CORE_1_INDEX, &PROCESSING7_STACK_1, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "GDX_PARAMS_TABLE", 1, CORE_1_INDEX, &GDX_PARAMS_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_1_INDEX, &TX_MIRRORING_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_1_INDEX, &BITS_CALC_MASKS_TABLE_1, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_1_INDEX, &TCAM_TABLE_CFG_TABLE_1, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_1_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SRAM_DUMMY_STORE", 1, CORE_1_INDEX, &SRAM_DUMMY_STORE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_1_INDEX, &FW_ERROR_VECTOR_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_FLOW_TABLE", 1, CORE_1_INDEX, &RX_FLOW_TABLE_1, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "POLICER_PARAMS_TABLE", 1, CORE_1_INDEX, &POLICER_PARAMS_TABLE_1, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_1_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_1, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_1_INDEX, &INGRESS_FILTER_PROFILE_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "SHARED_DEBUG_BUFFER", 1, CORE_2_INDEX, &SHARED_DEBUG_BUFFER_2, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING0_STACK", 1, CORE_2_INDEX, &PROCESSING0_STACK_2, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_AUX_INT_SCRATCHPAD", 1, CORE_2_INDEX, &CPU_RX_AUX_INT_SCRATCHPAD_2, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RXQ_SCRATCH_TABLE", 1, CORE_2_INDEX, &CPU_RXQ_SCRATCH_TABLE_2, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_SCRATCHPAD", 1, CORE_2_INDEX, &CPU_RX_SCRATCHPAD_2, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING1_STACK", 1, CORE_2_INDEX, &PROCESSING1_STACK_2, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_LOCAL_SCRATCH", 1, CORE_2_INDEX, &CPU_RX_LOCAL_SCRATCH_2, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER", 1, CORE_2_INDEX, &GENERAL_TIMER_2, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING2_STACK", 1, CORE_2_INDEX, &PROCESSING2_STACK_2, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_GEN_PARAM", 1, CORE_2_INDEX, &SPDTEST_GEN_PARAM_2, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_CSO_STACK", 1, CORE_2_INDEX, &CPU_RX_CSO_STACK_2, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING3_STACK", 1, CORE_2_INDEX, &PROCESSING3_STACK_2, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_2_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_TABLE", 1, CORE_2_INDEX, &VPORT_CFG_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_2_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING4_STACK", 1, CORE_2_INDEX, &PROCESSING4_STACK_2, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "RSS_INDIRECTION_TABLE", 1, CORE_2_INDEX, &RSS_INDIRECTION_TABLE_2, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER_STACK", 1, CORE_2_INDEX, &GENERAL_TIMER_STACK_2, 72, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_2_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_CSO_DISPATCHER_CREDIT_TABLE", 1, CORE_2_INDEX, &CPU_RX_CSO_DISPATCHER_CREDIT_TABLE_2, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "MUTEX_TABLE", 1, CORE_2_INDEX, &MUTEX_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_2_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_2, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_2_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_2, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING5_STACK", 1, CORE_2_INDEX, &PROCESSING5_STACK_2, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_2_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_2_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_2_INDEX, &CPU_REASON_TO_METER_TABLE_2, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_2_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_2, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING6_STACK", 1, CORE_2_INDEX, &PROCESSING6_STACK_2, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_2_INDEX, &PROCESSING_CSO_STAT_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_2_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_TABLE", 1, CORE_2_INDEX, &RX_MIRRORING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "DOS_DROP_REASONS_CFG", 1, CORE_2_INDEX, &DOS_DROP_REASONS_CFG_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_2_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_2_INDEX, &GENERAL_TIMER_ACTION_VEC_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING7_STACK", 1, CORE_2_INDEX, &PROCESSING7_STACK_2, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FPM_THRESHOLDS", 1, CORE_2_INDEX, &DHD_FPM_THRESHOLDS_2, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "RNR_WR_TEST_FROM", 1, CORE_2_INDEX, &RNR_WR_TEST_FROM_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_2_INDEX, &LOOPBACK_QUEUE_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_2_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_2_INDEX, &LOOPBACK_WAN_FLOW_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_EX_TABLE", 1, CORE_2_INDEX, &VPORT_CFG_EX_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_ID_TABLE", 1, CORE_2_INDEX, &CORE_ID_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PRINTR_CNTR", 1, CORE_2_INDEX, &PRINTR_CNTR_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_FLOW_TABLE", 1, CORE_2_INDEX, &RX_FLOW_TABLE_2, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "POLICER_PARAMS_TABLE", 1, CORE_2_INDEX, &POLICER_PARAMS_TABLE_2, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RING_INTERRUPT_COUNTER_TABLE", 1, CORE_2_INDEX, &CPU_RING_INTERRUPT_COUNTER_TABLE_2, 24, 1, 1 },
#endif
#if defined BCM68565
	{ "PADDING_ZERO_BUFFER", 1, CORE_2_INDEX, &PADDING_ZERO_BUFFER_2, 7, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_CFG_TABLE", 1, CORE_2_INDEX, &SCORE_CFG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_2_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_DESCRIPTOR_TABLE", 1, CORE_2_INDEX, &BUFMNG_DESCRIPTOR_TABLE_2, 20, 1, 1 },
#endif
#if defined BCM68565
	{ "SYSTEM_CONFIGURATION", 1, CORE_2_INDEX, &SYSTEM_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_INTERRUPT_COALESCING_TABLE", 1, CORE_2_INDEX, &CPU_INTERRUPT_COALESCING_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_XPM_PD_FIFO_TABLE", 1, CORE_2_INDEX, &CPU_RX_XPM_PD_FIFO_TABLE_2, 12, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_TO_TC", 1, CORE_2_INDEX, &CPU_REASON_TO_TC_2, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_CONTEXT_TABLE", 1, CORE_2_INDEX, &CSO_CONTEXT_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TC_TO_CPU_RXQ", 1, CORE_2_INDEX, &TC_TO_CPU_RXQ_2, 80, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_STACK", 1, CORE_2_INDEX, &CPU_RX_STACK_2, 176, 1, 1 },
#endif
#if defined BCM68565
	{ "EXC_TC_TO_CPU_RXQ", 1, CORE_2_INDEX, &EXC_TC_TO_CPU_RXQ_2, 80, 1, 1 },
#endif
#if defined BCM68565
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_2_INDEX, &INGRESS_FILTER_PROFILE_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_2_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_2, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_TABLE", 1, CORE_2_INDEX, &DEBUG_PRINT_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RXQ_DATA_BUF_TYPE_TABLE", 1, CORE_2_INDEX, &CPU_RXQ_DATA_BUF_TYPE_TABLE_2, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_STATUS_TABLE", 1, CORE_2_INDEX, &BUFMNG_STATUS_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_CSO_PD_FIFO_TABLE", 1, CORE_2_INDEX, &CPU_RX_CSO_PD_FIFO_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_2_INDEX, &CPU_METER_TO_POLICER_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_HW_CFG", 1, CORE_2_INDEX, &DHD_HW_CFG_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RNR_WR_TEST_TO", 1, CORE_2_INDEX, &RNR_WR_TEST_TO_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_2_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_2, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_CSO_UPDATE_FIFO_TABLE", 1, CORE_2_INDEX, &CPU_RX_CSO_UPDATE_FIFO_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RADIO_CFG", 1, CORE_2_INDEX, &DHD_RADIO_CFG_2, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "TCAM_GENERIC_FIELDS", 1, CORE_2_INDEX, &TCAM_GENERIC_FIELDS_2, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_XPM_UPDATE_FIFO_TABLE", 1, CORE_2_INDEX, &CPU_RX_XPM_UPDATE_FIFO_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_GLOBAL_CFG", 1, CORE_2_INDEX, &FPM_GLOBAL_CFG_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_INTERRUPT_SCRATCH", 1, CORE_2_INDEX, &CPU_RX_INTERRUPT_SCRATCH_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_2_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_2_INDEX, &LLQ_SELECTOR_ECN_MASK_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "GDX_PARAMS_TABLE", 1, CORE_2_INDEX, &GDX_PARAMS_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TASK_IDX", 1, CORE_2_INDEX, &TASK_IDX_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RNR_WR_TEST_ADDR", 1, CORE_2_INDEX, &RNR_WR_TEST_ADDR_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_2_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_2_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_DISABLE", 1, CORE_2_INDEX, &CSO_DISABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_2_INDEX, &FW_ERROR_VECTOR_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_2_INDEX, &RX_MIRRORING_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_2_INDEX, &TX_MIRRORING_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RNR_WR_TEST_START", 1, CORE_2_INDEX, &RNR_WR_TEST_START_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_IDX", 1, CORE_2_INDEX, &CORE_IDX_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_2_INDEX, &DEBUG_PRINT_CORE_LOCK_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_2_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_TELEMETRY_BUFFER_LOCATION", 1, CORE_2_INDEX, &CPU_RX_TELEMETRY_BUFFER_LOCATION_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SRAM_DUMMY_STORE", 1, CORE_2_INDEX, &SRAM_DUMMY_STORE_2, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_2_INDEX, &TCAM_TABLE_CFG_TABLE_2, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_2_INDEX, &BITS_CALC_MASKS_TABLE_2, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RING_DESCRIPTORS_TABLE", 1, CORE_2_INDEX, &CPU_RING_DESCRIPTORS_TABLE_2, 30, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_CPU_OBJ", 1, CORE_2_INDEX, &VPORT_TO_CPU_OBJ_2, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_TX_SCRATCHPAD", 1, CORE_3_INDEX, &CPU_TX_SCRATCHPAD_3, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "SHARED_DEBUG_BUFFER", 1, CORE_3_INDEX, &SHARED_DEBUG_BUFFER_3, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING0_STACK", 1, CORE_3_INDEX, &PROCESSING0_STACK_3, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RECYCLE_INTERRUPT_COALESCING_TABLE", 1, CORE_3_INDEX, &CPU_RECYCLE_INTERRUPT_COALESCING_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER", 1, CORE_3_INDEX, &GENERAL_TIMER_3, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING1_STACK", 1, CORE_3_INDEX, &PROCESSING1_STACK_3, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_GEN_PARAM", 1, CORE_3_INDEX, &SPDTEST_GEN_PARAM_3, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_TABLE", 1, CORE_3_INDEX, &VPORT_CFG_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "DDR_LATENCY_DBG_USEC", 1, CORE_3_INDEX, &DDR_LATENCY_DBG_USEC_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING2_STACK", 1, CORE_3_INDEX, &PROCESSING2_STACK_3, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_3_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "SG_DESC_TABLE", 1, CORE_3_INDEX, &SG_DESC_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_3_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_3, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING3_STACK", 1, CORE_3_INDEX, &PROCESSING3_STACK_3, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "RSS_INDIRECTION_TABLE", 1, CORE_3_INDEX, &RSS_INDIRECTION_TABLE_3, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER_STACK", 1, CORE_3_INDEX, &GENERAL_TIMER_STACK_3, 72, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_3_INDEX, &CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE", 1, CORE_3_INDEX, &CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_3, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "DDR_LATENCY_DBG_USEC_MAX", 1, CORE_3_INDEX, &DDR_LATENCY_DBG_USEC_MAX_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_STATUS_TABLE", 1, CORE_3_INDEX, &BUFMNG_STATUS_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING4_STACK", 1, CORE_3_INDEX, &PROCESSING4_STACK_3, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE", 1, CORE_3_INDEX, &CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_3, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_INT_INTERRUPT_SCRATCH", 1, CORE_3_INDEX, &CPU_INT_INTERRUPT_SCRATCH_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_3_INDEX, &CPU_REASON_TO_METER_TABLE_3, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_3_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_3, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_3_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_3, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING5_STACK", 1, CORE_3_INDEX, &PROCESSING5_STACK_3, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_3_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_3_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_TABLE", 1, CORE_3_INDEX, &RX_MIRRORING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "DOS_DROP_REASONS_CFG", 1, CORE_3_INDEX, &DOS_DROP_REASONS_CFG_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_3_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_3_INDEX, &GENERAL_TIMER_ACTION_VEC_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING6_STACK", 1, CORE_3_INDEX, &PROCESSING6_STACK_3, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_3_INDEX, &PROCESSING_CSO_STAT_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "MUTEX_TABLE", 1, CORE_3_INDEX, &MUTEX_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_3_INDEX, &LOOPBACK_QUEUE_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_3_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_3_INDEX, &LOOPBACK_WAN_FLOW_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_EX_TABLE", 1, CORE_3_INDEX, &VPORT_CFG_EX_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_ID_TABLE", 1, CORE_3_INDEX, &CORE_ID_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PRINTR_CNTR", 1, CORE_3_INDEX, &PRINTR_CNTR_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING7_STACK", 1, CORE_3_INDEX, &PROCESSING7_STACK_3, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FPM_THRESHOLDS", 1, CORE_3_INDEX, &DHD_FPM_THRESHOLDS_3, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_3_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PADDING_ZERO_BUFFER", 1, CORE_3_INDEX, &PADDING_ZERO_BUFFER_3, 7, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_3_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RECYCLE_STACK", 1, CORE_3_INDEX, &CPU_RECYCLE_STACK_3, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_FLOW_ENABLE_TABLE", 1, CORE_3_INDEX, &TX_FLOW_ENABLE_TABLE_3, 27, 1, 1 },
#endif
#if defined BCM68565
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_3_INDEX, &LLQ_SELECTOR_ECN_MASK_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_3_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_FLOW_TABLE", 1, CORE_3_INDEX, &RX_FLOW_TABLE_3, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "POLICER_PARAMS_TABLE", 1, CORE_3_INDEX, &POLICER_PARAMS_TABLE_3, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RECYCLE_SRAM_PD_FIFO", 1, CORE_3_INDEX, &CPU_RECYCLE_SRAM_PD_FIFO_3, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_TX_0_STACK", 1, CORE_3_INDEX, &CPU_TX_0_STACK_3, 224, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_HW_CFG", 1, CORE_3_INDEX, &DHD_HW_CFG_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TASK_IDX", 1, CORE_3_INDEX, &TASK_IDX_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_CFG_TABLE", 1, CORE_3_INDEX, &SCORE_CFG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_TX_1_STACK", 1, CORE_3_INDEX, &CPU_TX_1_STACK_3, 224, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_TX_RING_DESCRIPTOR_TABLE", 1, CORE_3_INDEX, &CPU_TX_RING_DESCRIPTOR_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_3_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_3_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_DISABLE", 1, CORE_3_INDEX, &CSO_DISABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RADIO_CFG", 1, CORE_3_INDEX, &DHD_RADIO_CFG_3, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_3_INDEX, &CPU_RECYCLE_RING_DESCRIPTOR_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_3_INDEX, &INGRESS_FILTER_PROFILE_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_3_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_3, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE", 1, CORE_3_INDEX, &CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_3_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_IDX", 1, CORE_3_INDEX, &CORE_IDX_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_GLOBAL_CFG", 1, CORE_3_INDEX, &FPM_GLOBAL_CFG_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_3_INDEX, &RX_MIRRORING_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SG_CONTEXT_TABLE", 1, CORE_3_INDEX, &SG_CONTEXT_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_3_INDEX, &CPU_METER_TO_POLICER_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RECYCLE_INTERRUPT_SCRATCH", 1, CORE_3_INDEX, &CPU_RECYCLE_INTERRUPT_SCRATCH_3, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "SYSTEM_CONFIGURATION", 1, CORE_3_INDEX, &SYSTEM_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_TABLE", 1, CORE_3_INDEX, &DEBUG_PRINT_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "QUEUE_THRESHOLD_VECTOR", 1, CORE_3_INDEX, &QUEUE_THRESHOLD_VECTOR_3, 5, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_3_INDEX, &TX_MIRRORING_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TCAM_GENERIC_FIELDS", 1, CORE_3_INDEX, &TCAM_GENERIC_FIELDS_3, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_3_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_3, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "GDX_PARAMS_TABLE", 1, CORE_3_INDEX, &GDX_PARAMS_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_3_INDEX, &DEBUG_PRINT_CORE_LOCK_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_3_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SRAM_DUMMY_STORE", 1, CORE_3_INDEX, &SRAM_DUMMY_STORE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RING_CPU_TX_DESCRIPTOR_DATA_TABLE", 1, CORE_3_INDEX, &RING_CPU_TX_DESCRIPTOR_DATA_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE", 1, CORE_3_INDEX, &CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_TX_RING_INDICES_VALUES_TABLE", 1, CORE_3_INDEX, &CPU_TX_RING_INDICES_VALUES_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_3_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RECYCLE_SHADOW_RD_IDX", 1, CORE_3_INDEX, &CPU_RECYCLE_SHADOW_RD_IDX_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_3_INDEX, &BITS_CALC_MASKS_TABLE_3, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RECYCLE_SHADOW_WR_IDX", 1, CORE_3_INDEX, &CPU_RECYCLE_SHADOW_WR_IDX_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_3_INDEX, &TCAM_TABLE_CFG_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_3_INDEX, &FW_ERROR_VECTOR_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RECYCLE_NEXT_PTR_TABLE", 1, CORE_3_INDEX, &CPU_RECYCLE_NEXT_PTR_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_TX_SYNC_FIFO_TABLE", 1, CORE_3_INDEX, &CPU_TX_SYNC_FIFO_TABLE_3, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "SHARED_DEBUG_BUFFER", 1, CORE_4_INDEX, &SHARED_DEBUG_BUFFER_4, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING0_STACK", 1, CORE_4_INDEX, &PROCESSING0_STACK_4, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_GEN_PARAM", 1, CORE_4_INDEX, &SPDTEST_GEN_PARAM_4, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "DATA_TRACE_SCRATCHPAD", 1, CORE_4_INDEX, &DATA_TRACE_SCRATCHPAD_4, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING1_STACK", 1, CORE_4_INDEX, &PROCESSING1_STACK_4, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_4_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER", 1, CORE_4_INDEX, &GENERAL_TIMER_4, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING2_STACK", 1, CORE_4_INDEX, &PROCESSING2_STACK_4, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "RSS_INDIRECTION_TABLE", 1, CORE_4_INDEX, &RSS_INDIRECTION_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_TABLE", 1, CORE_4_INDEX, &VPORT_CFG_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_4_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING3_STACK", 1, CORE_4_INDEX, &PROCESSING3_STACK_4, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_4_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "MUTEX_TABLE", 1, CORE_4_INDEX, &MUTEX_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER_STACK", 1, CORE_4_INDEX, &GENERAL_TIMER_STACK_4, 72, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_INTERRUPT_ID_DDR_ADDR", 1, CORE_4_INDEX, &SCORE_INTERRUPT_ID_DDR_ADDR_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_4_INDEX, &PROCESSING_CSO_STAT_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_4_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_4_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_4, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING4_STACK", 1, CORE_4_INDEX, &PROCESSING4_STACK_4, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FPM_THRESHOLDS", 1, CORE_4_INDEX, &DHD_FPM_THRESHOLDS_4, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_4_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_4_INDEX, &CPU_REASON_TO_METER_TABLE_4, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_4_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_4, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING5_STACK", 1, CORE_4_INDEX, &PROCESSING5_STACK_4, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_CFG_TABLE", 1, CORE_4_INDEX, &SCORE_CFG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SYSTEM_CONFIGURATION", 1, CORE_4_INDEX, &SYSTEM_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_TABLE", 1, CORE_4_INDEX, &RX_MIRRORING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "DOS_DROP_REASONS_CFG", 1, CORE_4_INDEX, &DOS_DROP_REASONS_CFG_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_4_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_4_INDEX, &GENERAL_TIMER_ACTION_VEC_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING6_STACK", 1, CORE_4_INDEX, &PROCESSING6_STACK_4, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_TABLE", 1, CORE_4_INDEX, &DEBUG_PRINT_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_4_INDEX, &LOOPBACK_QUEUE_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_4_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_4_INDEX, &LOOPBACK_WAN_FLOW_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_EX_TABLE", 1, CORE_4_INDEX, &VPORT_CFG_EX_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_ID_TABLE", 1, CORE_4_INDEX, &CORE_ID_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PRINTR_CNTR", 1, CORE_4_INDEX, &PRINTR_CNTR_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_4_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_4, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING7_STACK", 1, CORE_4_INDEX, &PROCESSING7_STACK_4, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "TCAM_GENERIC_FIELDS", 1, CORE_4_INDEX, &TCAM_GENERIC_FIELDS_4, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "PADDING_ZERO_BUFFER", 1, CORE_4_INDEX, &PADDING_ZERO_BUFFER_4, 7, 1, 1 },
#endif
#if defined BCM68565
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_4_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_4, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DATA_TRACE_STACK", 1, CORE_4_INDEX, &DATA_TRACE_STACK_4, 48, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FWSPC_INTR_DDR_ADDR", 1, CORE_4_INDEX, &DHD_FWSPC_INTR_DDR_ADDR_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_COALESCING_TABLE", 1, CORE_4_INDEX, &SCORE_COALESCING_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_4_INDEX, &LLQ_SELECTOR_ECN_MASK_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_DISABLE", 1, CORE_4_INDEX, &CSO_DISABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_FLOW_TABLE", 1, CORE_4_INDEX, &RX_FLOW_TABLE_4, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_SDR_DB_TABLE", 1, CORE_4_INDEX, &SCORE_SDR_DB_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "POLICER_PARAMS_TABLE", 1, CORE_4_INDEX, &POLICER_PARAMS_TABLE_4, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FWSPC_IN_WKB_SCRATCH", 1, CORE_4_INDEX, &DHD_FWSPC_IN_WKB_SCRATCH_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FWSPC_OUT_FTE_SCRATCH", 1, CORE_4_INDEX, &DHD_FWSPC_OUT_FTE_SCRATCH_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FWSPC_RADIO_CONFIG_TABLE", 1, CORE_4_INDEX, &DHD_FWSPC_RADIO_CONFIG_TABLE_4, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_STATUS_TABLE", 1, CORE_4_INDEX, &BUFMNG_STATUS_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_4_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "DATA_TRACE_UPDATE_FIFO_TABLE", 1, CORE_4_INDEX, &DATA_TRACE_UPDATE_FIFO_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_HW_CFG", 1, CORE_4_INDEX, &DHD_HW_CFG_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TASK_IDX", 1, CORE_4_INDEX, &TASK_IDX_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_4_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FWSPC_IN_STACK", 1, CORE_4_INDEX, &FWSPC_IN_STACK_4, 192, 1, 1 },
#endif
#if defined BCM68565
	{ "DATA_TRACE_PD_FIFO_TABLE", 1, CORE_4_INDEX, &DATA_TRACE_PD_FIFO_TABLE_4, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RADIO_CFG", 1, CORE_4_INDEX, &DHD_RADIO_CFG_4, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "GDX_PARAMS_TABLE", 1, CORE_4_INDEX, &GDX_PARAMS_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_4_INDEX, &RX_MIRRORING_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FWSPC_OUT_STACK", 1, CORE_4_INDEX, &FWSPC_OUT_STACK_4, 176, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_4_INDEX, &TX_MIRRORING_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_IDX", 1, CORE_4_INDEX, &CORE_IDX_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_4_INDEX, &DEBUG_PRINT_CORE_LOCK_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_4_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SRAM_DUMMY_STORE", 1, CORE_4_INDEX, &SRAM_DUMMY_STORE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_4_INDEX, &TCAM_TABLE_CFG_TABLE_4, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_4_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_GLOBAL_CFG", 1, CORE_4_INDEX, &FPM_GLOBAL_CFG_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_4_INDEX, &INGRESS_FILTER_PROFILE_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_4_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_4_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_4_INDEX, &FW_ERROR_VECTOR_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_4_INDEX, &CPU_METER_TO_POLICER_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_MSG_RING_DESCRIPTOR_TABLE", 1, CORE_4_INDEX, &SCORE_MSG_RING_DESCRIPTOR_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FWSPC_IN_REQ_RING_DESCRIPTOR_TABLE", 1, CORE_4_INDEX, &DHD_FWSPC_IN_REQ_RING_DESCRIPTOR_TABLE_4, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_QSTAT_RING_DESCRIPTOR_TABLE", 1, CORE_4_INDEX, &SCORE_QSTAT_RING_DESCRIPTOR_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FWSPC_IN_CNF_RING_DESCRIPTOR_TABLE", 1, CORE_4_INDEX, &DHD_FWSPC_IN_CNF_RING_DESCRIPTOR_TABLE_4, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_BNL_RING_DESCRIPTOR_TABLE", 1, CORE_4_INDEX, &SCORE_BNL_RING_DESCRIPTOR_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FWSPC_OUT_REQ_RING_DESCRIPTOR_TABLE", 1, CORE_4_INDEX, &DHD_FWSPC_OUT_REQ_RING_DESCRIPTOR_TABLE_4, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_4_INDEX, &BITS_CALC_MASKS_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FWSPC_OUT_CNF_RING_DESCRIPTOR_TABLE", 1, CORE_4_INDEX, &DHD_FWSPC_OUT_CNF_RING_DESCRIPTOR_TABLE_4, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_AUX_INFO_CACHE_TABLE", 1, CORE_5_INDEX, &DHD_AUX_INFO_CACHE_TABLE_5, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_POST_COMMON_RADIO_DATA", 1, CORE_5_INDEX, &DHD_POST_COMMON_RADIO_DATA_5, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_TABLE", 1, CORE_5_INDEX, &VPORT_CFG_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_5_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SHARED_DEBUG_BUFFER", 1, CORE_5_INDEX, &SHARED_DEBUG_BUFFER_5, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING0_STACK", 1, CORE_5_INDEX, &PROCESSING0_STACK_5, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_GEN_PARAM", 1, CORE_5_INDEX, &SPDTEST_GEN_PARAM_5, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_5_INDEX, &CPU_REASON_TO_METER_TABLE_5, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_5_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_5, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FLOW_RING_CACHE_CTX_TABLE", 1, CORE_5_INDEX, &DHD_FLOW_RING_CACHE_CTX_TABLE_5, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING1_STACK", 1, CORE_5_INDEX, &PROCESSING1_STACK_5, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_5_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_TABLE", 1, CORE_5_INDEX, &RX_MIRRORING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDSVC_WLAN_TXPOST_PARAMS_TABLE", 1, CORE_5_INDEX, &SPDSVC_WLAN_TXPOST_PARAMS_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_5_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "DOS_DROP_REASONS_CFG", 1, CORE_5_INDEX, &DOS_DROP_REASONS_CFG_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_5_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_5, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING2_STACK", 1, CORE_5_INDEX, &PROCESSING2_STACK_5, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "RSS_INDIRECTION_TABLE", 1, CORE_5_INDEX, &RSS_INDIRECTION_TABLE_5, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_5_INDEX, &LOOPBACK_QUEUE_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_5_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_5_INDEX, &LOOPBACK_WAN_FLOW_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_EX_TABLE", 1, CORE_5_INDEX, &VPORT_CFG_EX_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_ID_TABLE", 1, CORE_5_INDEX, &CORE_ID_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PRINTR_CNTR", 1, CORE_5_INDEX, &PRINTR_CNTR_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING3_STACK", 1, CORE_5_INDEX, &PROCESSING3_STACK_5, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_5_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "MUTEX_TABLE", 1, CORE_5_INDEX, &MUTEX_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PADDING_ZERO_BUFFER", 1, CORE_5_INDEX, &PADDING_ZERO_BUFFER_5, 7, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_CFG_TABLE", 1, CORE_5_INDEX, &SCORE_CFG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_5_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_5, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_STATUS_TABLE", 1, CORE_5_INDEX, &BUFMNG_STATUS_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING4_STACK", 1, CORE_5_INDEX, &PROCESSING4_STACK_5, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_5_INDEX, &PROCESSING_CSO_STAT_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_5_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_5_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_5, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FPM_THRESHOLDS", 1, CORE_5_INDEX, &DHD_FPM_THRESHOLDS_5, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_5_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_TX_POST_UPDATE_FIFO_TABLE", 1, CORE_5_INDEX, &DHD_TX_POST_UPDATE_FIFO_TABLE_5, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_TIMER_STACK", 1, CORE_5_INDEX, &DHD_TIMER_STACK_5, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING5_STACK", 1, CORE_5_INDEX, &PROCESSING5_STACK_5, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_MIRRORING_DISPATCHER_CREDIT_TABLE", 1, CORE_5_INDEX, &DHD_MIRRORING_DISPATCHER_CREDIT_TABLE_5, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "TASK_IDX", 1, CORE_5_INDEX, &TASK_IDX_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_5_INDEX, &CPU_METER_TO_POLICER_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_TX_POST_UPDATE_FIFO_STACK", 1, CORE_5_INDEX, &DHD_TX_POST_UPDATE_FIFO_STACK_5, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_5_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_5_INDEX, &LLQ_SELECTOR_ECN_MASK_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_HW_CFG", 1, CORE_5_INDEX, &DHD_HW_CFG_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_5_INDEX, &RX_MIRRORING_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SYSTEM_CONFIGURATION", 1, CORE_5_INDEX, &SYSTEM_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING6_STACK", 1, CORE_5_INDEX, &PROCESSING6_STACK_5, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_TABLE", 1, CORE_5_INDEX, &DEBUG_PRINT_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE", 1, CORE_5_INDEX, &DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_5, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RADIO_CFG", 1, CORE_5_INDEX, &DHD_RADIO_CFG_5, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "TCAM_GENERIC_FIELDS", 1, CORE_5_INDEX, &TCAM_GENERIC_FIELDS_5, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_5_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_DISABLE", 1, CORE_5_INDEX, &CSO_DISABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_GLOBAL_CFG", 1, CORE_5_INDEX, &FPM_GLOBAL_CFG_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_5_INDEX, &TX_MIRRORING_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING7_STACK", 1, CORE_5_INDEX, &PROCESSING7_STACK_5, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_5_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_5, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_5_INDEX, &DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_5_INDEX, &DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_5, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_CPU_INT_ID", 1, CORE_5_INDEX, &DHD_CPU_INT_ID_5, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_5_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "GDX_PARAMS_TABLE", 1, CORE_5_INDEX, &GDX_PARAMS_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_IDX", 1, CORE_5_INDEX, &CORE_IDX_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_5_INDEX, &DEBUG_PRINT_CORE_LOCK_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_5_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SRAM_DUMMY_STORE", 1, CORE_5_INDEX, &SRAM_DUMMY_STORE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_5_INDEX, &BITS_CALC_MASKS_TABLE_5, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_MIRRORING_MINIFPM_PARAMS", 1, CORE_5_INDEX, &DHD_MIRRORING_MINIFPM_PARAMS_5, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_5_INDEX, &TCAM_TABLE_CFG_TABLE_5, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_5_INDEX, &FW_ERROR_VECTOR_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_DOORBELL_TX_POST_VALUE", 1, CORE_5_INDEX, &DHD_DOORBELL_TX_POST_VALUE_5, 68, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_FLOW_TABLE", 1, CORE_5_INDEX, &RX_FLOW_TABLE_5, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "POLICER_PARAMS_TABLE", 1, CORE_5_INDEX, &POLICER_PARAMS_TABLE_5, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_TX_COALESCE_BUFFER", 1, CORE_5_INDEX, &DHD_TX_COALESCE_BUFFER_5, 256, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_5_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_5, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_TX_POST_PD_FIFO_TABLE", 1, CORE_5_INDEX, &DHD_TX_POST_PD_FIFO_TABLE_5, 12, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_TX_POST_0_STACK", 1, CORE_5_INDEX, &DHD_TX_POST_0_STACK_5, 192, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_TX_POST_1_STACK", 1, CORE_5_INDEX, &DHD_TX_POST_1_STACK_5, 192, 1, 1 },
#endif
#if defined BCM68565
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_5_INDEX, &INGRESS_FILTER_PROFILE_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_L2_HEADER", 1, CORE_5_INDEX, &DHD_L2_HEADER_5, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FLOW_RING_CACHE_LKP_TABLE", 1, CORE_5_INDEX, &DHD_FLOW_RING_CACHE_LKP_TABLE_5, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "SHARED_DEBUG_BUFFER", 1, CORE_6_INDEX, &SHARED_DEBUG_BUFFER_6, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING0_STACK", 1, CORE_6_INDEX, &PROCESSING0_STACK_6, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_GEN_PARAM", 1, CORE_6_INDEX, &SPDTEST_GEN_PARAM_6, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_TABLE", 1, CORE_6_INDEX, &VPORT_CFG_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_6_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING1_STACK", 1, CORE_6_INDEX, &PROCESSING1_STACK_6, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_6_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_6_INDEX, &CPU_REASON_TO_METER_TABLE_6, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_6_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_6, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING2_STACK", 1, CORE_6_INDEX, &PROCESSING2_STACK_6, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "RSS_INDIRECTION_TABLE", 1, CORE_6_INDEX, &RSS_INDIRECTION_TABLE_6, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "REPROCESSING_MCAST_PD_FIFO_TABLE", 1, CORE_6_INDEX, &REPROCESSING_MCAST_PD_FIFO_TABLE_6, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_TABLE", 1, CORE_6_INDEX, &RX_MIRRORING_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "DOS_DROP_REASONS_CFG", 1, CORE_6_INDEX, &DOS_DROP_REASONS_CFG_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING3_STACK", 1, CORE_6_INDEX, &PROCESSING3_STACK_6, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "REPROCESSING_MCAST_DISPATCHER_CREDIT_TABLE", 1, CORE_6_INDEX, &REPROCESSING_MCAST_DISPATCHER_CREDIT_TABLE_6, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "MUTEX_TABLE", 1, CORE_6_INDEX, &MUTEX_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_6_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "MCAST_MAX_REPLICATION_FLAG_TABLE", 1, CORE_6_INDEX, &MCAST_MAX_REPLICATION_FLAG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_6_INDEX, &LOOPBACK_QUEUE_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_6_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_6_INDEX, &LOOPBACK_WAN_FLOW_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING4_STACK", 1, CORE_6_INDEX, &PROCESSING4_STACK_6, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_6_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_6_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_EX_TABLE", 1, CORE_6_INDEX, &VPORT_CFG_EX_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_ID_TABLE", 1, CORE_6_INDEX, &CORE_ID_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PRINTR_CNTR", 1, CORE_6_INDEX, &PRINTR_CNTR_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PADDING_ZERO_BUFFER", 1, CORE_6_INDEX, &PADDING_ZERO_BUFFER_6, 7, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_CFG_TABLE", 1, CORE_6_INDEX, &SCORE_CFG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_MCAST_2_TASKS_PACKET_BUFFER", 1, CORE_6_INDEX, &PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_6, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_6_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_6, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING5_STACK", 1, CORE_6_INDEX, &PROCESSING5_STACK_6, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_6_INDEX, &PROCESSING_CSO_STAT_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_BAD_IPV4_HDR_CSUM_PACKETS", 1, CORE_6_INDEX, &CSO_BAD_IPV4_HDR_CSUM_PACKETS_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_6_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_6, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FPM_THRESHOLDS", 1, CORE_6_INDEX, &DHD_FPM_THRESHOLDS_6, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "TASK_IDX", 1, CORE_6_INDEX, &TASK_IDX_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_6_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_6, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_STATUS_TABLE", 1, CORE_6_INDEX, &BUFMNG_STATUS_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING6_STACK", 1, CORE_6_INDEX, &PROCESSING6_STACK_6, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_TABLE", 1, CORE_6_INDEX, &DEBUG_PRINT_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_6_INDEX, &CPU_METER_TO_POLICER_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "REPROCESSING_MCAST_STACK", 1, CORE_6_INDEX, &REPROCESSING_MCAST_STACK_6, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "REPROCESSING_MCAST_UPDATE_FIFO_TABLE", 1, CORE_6_INDEX, &REPROCESSING_MCAST_UPDATE_FIFO_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_HW_CFG", 1, CORE_6_INDEX, &DHD_HW_CFG_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_6_INDEX, &RX_MIRRORING_CONFIGURATION_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SYSTEM_CONFIGURATION", 1, CORE_6_INDEX, &SYSTEM_CONFIGURATION_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PROCESSING7_STACK", 1, CORE_6_INDEX, &PROCESSING7_STACK_6, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "TCAM_GENERIC_FIELDS", 1, CORE_6_INDEX, &TCAM_GENERIC_FIELDS_6, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_6_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "LLQ_SELECTOR_ECN_MASK", 1, CORE_6_INDEX, &LLQ_SELECTOR_ECN_MASK_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RADIO_CFG", 1, CORE_6_INDEX, &DHD_RADIO_CFG_6, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_6_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_6, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_6_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_6_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "CSO_DISABLE", 1, CORE_6_INDEX, &CSO_DISABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_GLOBAL_CFG", 1, CORE_6_INDEX, &FPM_GLOBAL_CFG_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_6_INDEX, &TX_MIRRORING_CONFIGURATION_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "MULTICAST0_STACK", 1, CORE_6_INDEX, &MULTICAST0_STACK_6, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "GDX_PARAMS_TABLE", 1, CORE_6_INDEX, &GDX_PARAMS_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_IDX", 1, CORE_6_INDEX, &CORE_IDX_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_6_INDEX, &DEBUG_PRINT_CORE_LOCK_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_6_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SRAM_DUMMY_STORE", 1, CORE_6_INDEX, &SRAM_DUMMY_STORE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_6_INDEX, &BITS_CALC_MASKS_TABLE_6, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "TCAM_TABLE_CFG_TABLE", 1, CORE_6_INDEX, &TCAM_TABLE_CFG_TABLE_6, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_6_INDEX, &FW_ERROR_VECTOR_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "MULTICAST_KEY_MASK", 1, CORE_6_INDEX, &MULTICAST_KEY_MASK_6, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "MULTICAST1_STACK", 1, CORE_6_INDEX, &MULTICAST1_STACK_6, 368, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_FLOW_TABLE", 1, CORE_6_INDEX, &RX_FLOW_TABLE_6, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "POLICER_PARAMS_TABLE", 1, CORE_6_INDEX, &POLICER_PARAMS_TABLE_6, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_6_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_6_INDEX, &INGRESS_FILTER_PROFILE_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_PD_FIFO_TABLE", 1, CORE_7_INDEX, &SQ_TM_PD_FIFO_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_COMPLETE_COMMON_RADIO_DATA", 1, CORE_7_INDEX, &DHD_COMPLETE_COMMON_RADIO_DATA_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_RATE_LIMITER_PROFILE_TABLE", 1, CORE_7_INDEX, &SQ_TM_RATE_LIMITER_PROFILE_TABLE_7, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE", 1, CORE_7_INDEX, &SQ_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_7, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "SHARED_DEBUG_BUFFER", 1, CORE_7_INDEX, &SHARED_DEBUG_BUFFER_7, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_SCHEDULING_QUEUE_TABLE", 1, CORE_7_INDEX, &SQ_TM_SCHEDULING_QUEUE_TABLE_7, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFFER_CONG_SCRATCHPAD", 1, CORE_7_INDEX, &BUFFER_CONG_SCRATCHPAD_7, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "SERVICE_QUEUES_STACK", 1, CORE_7_INDEX, &SERVICE_QUEUES_STACK_7, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE", 1, CORE_7_INDEX, &SQ_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_7, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_DCL_IMG", 1, CORE_7_INDEX, &SQ_TM_DCL_IMG_7, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER", 1, CORE_7_INDEX, &GENERAL_TIMER_7, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RX_COMPLETE_0_STACK", 1, CORE_7_INDEX, &DHD_RX_COMPLETE_0_STACK_7, 112, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_RATE_LIMITER_BUDGET_VALID", 1, CORE_7_INDEX, &SQ_TM_RATE_LIMITER_BUDGET_VALID_7, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RX_COMPLETE_1_STACK", 1, CORE_7_INDEX, &DHD_RX_COMPLETE_1_STACK_7, 112, 1, 1 },
#endif
#if defined BCM68565
	{ "SERVICE_QUEUES_SCRATCHPAD", 1, CORE_7_INDEX, &SERVICE_QUEUES_SCRATCHPAD_7, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER_STACK", 1, CORE_7_INDEX, &GENERAL_TIMER_STACK_7, 72, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_AQM_QUEUE_TABLE", 1, CORE_7_INDEX, &SQ_TM_AQM_QUEUE_TABLE_7, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "SYSTEM_CONFIGURATION", 1, CORE_7_INDEX, &SYSTEM_CONFIGURATION_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_SECONDARY_SCHEDULER_TABLE", 1, CORE_7_INDEX, &SQ_TM_SECONDARY_SCHEDULER_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "MUTEX_TABLE", 1, CORE_7_INDEX, &MUTEX_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE", 1, CORE_7_INDEX, &SQ_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_7, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_TX_COMPLETE_0_STACK", 1, CORE_7_INDEX, &DHD_TX_COMPLETE_0_STACK_7, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_TX_COMPLETE_1_STACK", 1, CORE_7_INDEX, &DHD_TX_COMPLETE_1_STACK_7, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFFER_CONG_DQM_NOT_EMPTY", 1, CORE_7_INDEX, &BUFFER_CONG_DQM_NOT_EMPTY_7, 13, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_7_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_7_INDEX, &DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_BUFFER_CONG_MGT_CFG", 1, CORE_7_INDEX, &SQ_BUFFER_CONG_MGT_CFG_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_DISPATCHER_CREDIT_TABLE", 1, CORE_7_INDEX, &SQ_TM_DISPATCHER_CREDIT_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_UPDATE_FIFO_START_INDEX", 1, CORE_7_INDEX, &SQ_TM_UPDATE_FIFO_START_INDEX_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_ENABLED_QUEUES_TABLE", 1, CORE_7_INDEX, &SQ_TM_ENABLED_QUEUES_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_7_INDEX, &GENERAL_TIMER_ACTION_VEC_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TASK_IDX", 1, CORE_7_INDEX, &TASK_IDX_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_PCAP_CFG", 1, CORE_7_INDEX, &DHD_PCAP_CFG_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_7_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_FIRST_QUEUE_MAPPING", 1, CORE_7_INDEX, &SQ_TM_FIRST_QUEUE_MAPPING_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_ID_TABLE", 1, CORE_7_INDEX, &CORE_ID_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PRINTR_CNTR", 1, CORE_7_INDEX, &PRINTR_CNTR_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_UPDATE_FIFO_TABLE", 1, CORE_7_INDEX, &SQ_TM_UPDATE_FIFO_TABLE_7, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_7_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_7, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_DCL_DATA_BASE", 1, CORE_7_INDEX, &SQ_TM_DCL_DATA_BASE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_BUFMNG_STATUS_TABLE", 1, CORE_7_INDEX, &SQ_TM_BUFMNG_STATUS_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_TX_COMPLETE_FLOW_RING_BUFFER", 1, CORE_7_INDEX, &DHD_TX_COMPLETE_FLOW_RING_BUFFER_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_FW_FLUSH_TABLE", 1, CORE_7_INDEX, &SQ_TM_FW_FLUSH_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_IDX", 1, CORE_7_INDEX, &CORE_IDX_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_7_INDEX, &DEBUG_PRINT_CORE_LOCK_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SRAM_DUMMY_STORE", 1, CORE_7_INDEX, &SRAM_DUMMY_STORE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_PCAP_TX_RING_DESCRIPTOR_TABLE", 1, CORE_7_INDEX, &DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_SCHEDULER_TABLE", 1, CORE_7_INDEX, &SQ_TM_SCHEDULER_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_MIRRORING_MINIFPM_PARAMS", 1, CORE_7_INDEX, &DHD_MIRRORING_MINIFPM_PARAMS_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE", 1, CORE_7_INDEX, &DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_7, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_HW_CFG", 1, CORE_7_INDEX, &DHD_HW_CFG_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RX_POST_RING_SIZE", 1, CORE_7_INDEX, &DHD_RX_POST_RING_SIZE_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_PCAP_RX_RING_DESCRIPTOR_TABLE", 1, CORE_7_INDEX, &DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_SCHEDULER_POOL", 1, CORE_7_INDEX, &SQ_TM_SCHEDULER_POOL_7, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE", 1, CORE_7_INDEX, &DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_7, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_AQM_QUEUE_TIMER_TABLE", 1, CORE_7_INDEX, &SQ_TM_AQM_QUEUE_TIMER_TABLE_7, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_7_INDEX, &DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RADIO_CFG", 1, CORE_7_INDEX, &DHD_RADIO_CFG_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FPM_THRESHOLDS", 1, CORE_7_INDEX, &DHD_FPM_THRESHOLDS_7, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_FPM_REPLY", 1, CORE_7_INDEX, &DHD_FPM_REPLY_7, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDSVC_WLAN_GEN_PARAMS_TABLE", 1, CORE_7_INDEX, &SPDSVC_WLAN_GEN_PARAMS_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_GLOBAL_CFG", 1, CORE_7_INDEX, &FPM_GLOBAL_CFG_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RX_POST_FLOW_RING_BUFFER", 1, CORE_7_INDEX, &DHD_RX_POST_FLOW_RING_BUFFER_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_TABLE", 1, CORE_7_INDEX, &DEBUG_PRINT_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_DOORBELL_TX_COMPLETE_VALUE", 1, CORE_7_INDEX, &DHD_DOORBELL_TX_COMPLETE_VALUE_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RX_COMPLETE_RING_SIZE", 1, CORE_7_INDEX, &DHD_RX_COMPLETE_RING_SIZE_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_DOORBELL_RX_COMPLETE_VALUE", 1, CORE_7_INDEX, &DHD_DOORBELL_RX_COMPLETE_VALUE_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_TX_COMPLETE_RING_SIZE", 1, CORE_7_INDEX, &DHD_TX_COMPLETE_RING_SIZE_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_DOORBELL_RX_POST_VALUE", 1, CORE_7_INDEX, &DHD_DOORBELL_RX_POST_VALUE_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_CPU_INT_ID", 1, CORE_7_INDEX, &DHD_CPU_INT_ID_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "SQ_TM_PI2_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_7_INDEX, &SQ_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_7_INDEX, &FW_ERROR_VECTOR_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DHD_RX_COMPLETE_FLOW_RING_BUFFER", 1, CORE_7_INDEX, &DHD_RX_COMPLETE_FLOW_RING_BUFFER_7, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "US_TM_PD_FIFO_TABLE", 1, CORE_8_INDEX, &US_TM_PD_FIFO_TABLE_8, 280, 1, 1 },
#endif
#if defined BCM68565
	{ "WAN_EPON_STACK", 1, CORE_8_INDEX, &WAN_EPON_STACK_8, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_SECONDARY_SCHEDULER_TABLE", 1, CORE_8_INDEX, &PON_TM_SECONDARY_SCHEDULER_TABLE_8, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_RATE_LIMITER_PROFILE_TABLE", 1, CORE_8_INDEX, &PON_TM_RATE_LIMITER_PROFILE_TABLE_8, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_SCHEDULER_TABLE", 1, CORE_8_INDEX, &PON_TM_SCHEDULER_TABLE_8, 33, 1, 1 },
#endif
#if defined BCM68565
	{ "MIRRORING_SCRATCH", 1, CORE_8_INDEX, &MIRRORING_SCRATCH_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE", 1, CORE_8_INDEX, &PON_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_8, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "UPDATE_FIFO_STACK", 1, CORE_8_INDEX, &UPDATE_FIFO_STACK_8, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_DCL_IMG", 1, CORE_8_INDEX, &PON_TM_DCL_IMG_8, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_SCHEDULING_QUEUE_TABLE", 1, CORE_8_INDEX, &PON_TM_SCHEDULING_QUEUE_TABLE_8, 132, 1, 1 },
#endif
#if defined BCM68565
	{ "REPORT_BBH_TX_QUEUE_ID_TABLE", 1, CORE_8_INDEX, &REPORT_BBH_TX_QUEUE_ID_TABLE_8, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_RATE_LIMITER_BUDGET_VALID", 1, CORE_8_INDEX, &PON_TM_RATE_LIMITER_BUDGET_VALID_8, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFFER_CONG_SCRATCHPAD", 1, CORE_8_INDEX, &BUFFER_CONG_SCRATCHPAD_8, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "US_TM_TM_FLOW_CNTR_TABLE", 1, CORE_8_INDEX, &US_TM_TM_FLOW_CNTR_TABLE_8, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "US_TM_BBH_QUEUE_TABLE", 1, CORE_8_INDEX, &US_TM_BBH_QUEUE_TABLE_8, 33, 1, 1 },
#endif
#if defined BCM68565
	{ "CHANNEL_STASH_LEFTOVER_TABLE", 1, CORE_8_INDEX, &CHANNEL_STASH_LEFTOVER_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "NULL_BUFFER", 1, CORE_8_INDEX, &NULL_BUFFER_8, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_8_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_8, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_8_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_8_INDEX, &PON_TM_TX_TRUNCATE_MIRRORING_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER", 1, CORE_8_INDEX, &GENERAL_TIMER_8, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE", 1, CORE_8_INDEX, &PON_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_8, 132, 1, 1 },
#endif
#if defined BCM68565
	{ "EPON_UPDATE_FIFO_STACK", 1, CORE_8_INDEX, &EPON_UPDATE_FIFO_STACK_8, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFFER_CONG_DQM_NOT_EMPTY", 1, CORE_8_INDEX, &BUFFER_CONG_DQM_NOT_EMPTY_8, 13, 1, 1 },
#endif
#if defined BCM68565
	{ "GHOST_REPORTING_GLOBAL_CFG", 1, CORE_8_INDEX, &GHOST_REPORTING_GLOBAL_CFG_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SYSTEM_CONFIGURATION", 1, CORE_8_INDEX, &SYSTEM_CONFIGURATION_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_FPM_BUFMNG_RELEASE_STACK", 1, CORE_8_INDEX, &CPU_FPM_BUFMNG_RELEASE_STACK_8, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "REPORTING_QUEUE_ACCUMULATED_TABLE", 1, CORE_8_INDEX, &REPORTING_QUEUE_ACCUMULATED_TABLE_8, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "REPORTING_QUEUE_COUNTER_TABLE", 1, CORE_8_INDEX, &REPORTING_QUEUE_COUNTER_TABLE_8, 132, 1, 1 },
#endif
#if defined BCM68565
	{ "US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE", 1, CORE_8_INDEX, &US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_DISPATCHER_CREDIT_TABLE", 1, CORE_8_INDEX, &PON_TM_DISPATCHER_CREDIT_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "MUTEX_TABLE", 1, CORE_8_INDEX, &MUTEX_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "REPORTING_STACK", 1, CORE_8_INDEX, &REPORTING_STACK_8, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "US_BUFFER_CONG_MGT_CFG", 1, CORE_8_INDEX, &US_BUFFER_CONG_MGT_CFG_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_MIRRORING_DISPATCHER_CREDIT_TABLE", 1, CORE_8_INDEX, &TX_MIRRORING_DISPATCHER_CREDIT_TABLE_8, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_8_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_STASH_TABLE", 1, CORE_8_INDEX, &PON_TM_STASH_TABLE_8, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE", 1, CORE_8_INDEX, &PON_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_8, 132, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_FW_FLUSH_TABLE", 1, CORE_8_INDEX, &PON_TM_FW_FLUSH_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TASK_IDX", 1, CORE_8_INDEX, &TASK_IDX_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_ENABLED_QUEUES_TABLE", 1, CORE_8_INDEX, &PON_TM_ENABLED_QUEUES_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_8_INDEX, &GENERAL_TIMER_ACTION_VEC_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_8_INDEX, &RX_MIRRORING_CONFIGURATION_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BBH_TX_EPON_WAKE_UP_DATA_TABLE", 1, CORE_8_INDEX, &BBH_TX_EPON_WAKE_UP_DATA_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DISPATCHER_CREDIT_TABLE", 1, CORE_8_INDEX, &DISPATCHER_CREDIT_TABLE_8, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_8_INDEX, &TX_MIRRORING_CONFIGURATION_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER_STACK", 1, CORE_8_INDEX, &GENERAL_TIMER_STACK_8, 72, 1, 1 },
#endif
#if defined BCM68565
	{ "BBH_TX_EGRESS_REPORT_COUNTER_TABLE", 1, CORE_8_INDEX, &BBH_TX_EGRESS_REPORT_COUNTER_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_8_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "US_TM_BBH_TX_WAN_0_FIFO_BYTES_USED", 1, CORE_8_INDEX, &US_TM_BBH_TX_WAN_0_FIFO_BYTES_USED_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "US_TM_PI2_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_8_INDEX, &US_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "US_TM_WAN_0_BB_DESTINATION_TABLE", 1, CORE_8_INDEX, &US_TM_WAN_0_BB_DESTINATION_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_8_INDEX, &PON_TM_VPORT_TO_RL_OVERHEAD_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_ID_TABLE", 1, CORE_8_INDEX, &CORE_ID_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "MAC_TYPE", 1, CORE_8_INDEX, &MAC_TYPE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "US_TM_FIRST_QUEUE_MAPPING", 1, CORE_8_INDEX, &US_TM_FIRST_QUEUE_MAPPING_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PRINTR_CNTR", 1, CORE_8_INDEX, &PRINTR_CNTR_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_EXCEPTION", 1, CORE_8_INDEX, &TX_EXCEPTION_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BBH_TX_US_WAN_0_FIFO_BYTES_THRESHOLD", 1, CORE_8_INDEX, &BBH_TX_US_WAN_0_FIFO_BYTES_THRESHOLD_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "WAN_STACK", 1, CORE_8_INDEX, &WAN_STACK_8, 160, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_STASH_BIT_VECTOR", 1, CORE_8_INDEX, &PON_TM_STASH_BIT_VECTOR_8, 5, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_IDX", 1, CORE_8_INDEX, &CORE_IDX_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_8_INDEX, &DEBUG_PRINT_CORE_LOCK_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BBH_TX_INGRESS_COUNTER_TABLE", 1, CORE_8_INDEX, &BBH_TX_INGRESS_COUNTER_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SRAM_DUMMY_STORE", 1, CORE_8_INDEX, &SRAM_DUMMY_STORE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "WAN_0_BBH_TX_FIFO_SIZE", 1, CORE_8_INDEX, &WAN_0_BBH_TX_FIFO_SIZE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE", 1, CORE_8_INDEX, &US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_8, 33, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_TABLE", 1, CORE_8_INDEX, &DEBUG_PRINT_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_RING_BUFMGT_CNT_TABLE", 1, CORE_8_INDEX, &FPM_RING_BUFMGT_CNT_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "US_TM_CPU_TX_ABS_COUNTERS", 1, CORE_8_INDEX, &US_TM_CPU_TX_ABS_COUNTERS_8, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "XGPON_REPORT_ZERO_SENT_TABLE", 1, CORE_8_INDEX, &XGPON_REPORT_ZERO_SENT_TABLE_8, 10, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_GLOBAL_CFG", 1, CORE_8_INDEX, &FPM_GLOBAL_CFG_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BBH_TX_EPON_EGRESS_COUNTER_TABLE", 1, CORE_8_INDEX, &BBH_TX_EPON_EGRESS_COUNTER_TABLE_8, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "GHOST_REPORTING_QUEUE_STATUS_BIT_VECTOR_TABLE", 1, CORE_8_INDEX, &GHOST_REPORTING_QUEUE_STATUS_BIT_VECTOR_TABLE_8, 5, 1, 1 },
#endif
#if defined BCM68565
	{ "REPORTING_QUEUE_DESCRIPTOR_TABLE", 1, CORE_8_INDEX, &REPORTING_QUEUE_DESCRIPTOR_TABLE_8, 132, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_SCHEDULER_POOL", 1, CORE_8_INDEX, &PON_TM_SCHEDULER_POOL_8, 312, 1, 1 },
#endif
#if defined BCM68565
	{ "QUEUE_TO_REPORT_BIT_VECTOR", 1, CORE_8_INDEX, &QUEUE_TO_REPORT_BIT_VECTOR_8, 5, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_DCL_DATA_BASE", 1, CORE_8_INDEX, &PON_TM_DCL_DATA_BASE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_8_INDEX, &FW_ERROR_VECTOR_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "UPDATE_FIFO_TABLE", 1, CORE_8_INDEX, &UPDATE_FIFO_TABLE_8, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_AQM_QUEUE_TABLE", 1, CORE_8_INDEX, &PON_TM_AQM_QUEUE_TABLE_8, 132, 1, 1 },
#endif
#if defined BCM68565
	{ "EPON_UPDATE_FIFO_TABLE", 1, CORE_8_INDEX, &EPON_UPDATE_FIFO_TABLE_8, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "BBH_TX_EPON_INGRESS_COUNTER_TABLE", 1, CORE_8_INDEX, &BBH_TX_EPON_INGRESS_COUNTER_TABLE_8, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "US_TM_TX_OCTETS_COUNTERS_TABLE", 1, CORE_8_INDEX, &US_TM_TX_OCTETS_COUNTERS_TABLE_8, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "PON_TM_AQM_QUEUE_TIMER_TABLE", 1, CORE_8_INDEX, &PON_TM_AQM_QUEUE_TIMER_TABLE_8, 132, 1, 1 },
#endif
#if defined BCM68565
	{ "US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE", 1, CORE_8_INDEX, &US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SHARED_DEBUG_BUFFER", 1, CORE_8_INDEX, &SHARED_DEBUG_BUFFER_8, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "REPORTING_COUNTER_TABLE", 1, CORE_8_INDEX, &REPORTING_COUNTER_TABLE_8, 40, 1, 1 },
#endif
#if defined BCM68565
	{ "UDPSPDT_STREAM_RX_STAT_TABLE", 1, CORE_9_INDEX, &UDPSPDT_STREAM_RX_STAT_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "DS_TM_TM_FLOW_CNTR_TABLE", 1, CORE_9_INDEX, &DS_TM_TM_FLOW_CNTR_TABLE_9, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "DIRECT_FLOW_PD_TABLE", 1, CORE_9_INDEX, &DIRECT_FLOW_PD_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_RATE_LIMITER_BUDGET_VALID", 1, CORE_9_INDEX, &ETH_TM_RATE_LIMITER_BUDGET_VALID_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE", 1, CORE_9_INDEX, &ETH_TM_RATE_LIMITER_PROFILE_RESIDUE_TABLE_9, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "UPDATE_FIFO_STACK", 1, CORE_9_INDEX, &UPDATE_FIFO_STACK_9, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_RATE_LIMITER_PROFILE_TABLE", 1, CORE_9_INDEX, &ETH_TM_RATE_LIMITER_PROFILE_TABLE_9, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_AQM_QUEUE_TABLE", 1, CORE_9_INDEX, &ETH_TM_AQM_QUEUE_TABLE_9, 88, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_9_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_9, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_DCL_IMG", 1, CORE_9_INDEX, &ETH_TM_DCL_IMG_9, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_SCHEDULING_QUEUE_TABLE", 1, CORE_9_INDEX, &ETH_TM_SCHEDULING_QUEUE_TABLE_9, 88, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDTEST_GEN_PARAM", 1, CORE_9_INDEX, &SPDTEST_GEN_PARAM_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "TCPSPDTEST_SCRATCHPAD", 1, CORE_9_INDEX, &TCPSPDTEST_SCRATCHPAD_9, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "TCPSPDTEST_STREAM_TABLE", 1, CORE_9_INDEX, &TCPSPDTEST_STREAM_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "DIRECT_FLOW_CNTR_TABLE", 1, CORE_9_INDEX, &DIRECT_FLOW_CNTR_TABLE_9, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "TCPSPDTEST_UPLOAD_TIMER_STACK", 1, CORE_9_INDEX, &TCPSPDTEST_UPLOAD_TIMER_STACK_9, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER", 1, CORE_9_INDEX, &GENERAL_TIMER_9, 16, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDSVC_ANALYZER_STACK", 1, CORE_9_INDEX, &SPDSVC_ANALYZER_STACK_9, 176, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_MIRRORING_DISPATCHER_CREDIT_TABLE", 1, CORE_9_INDEX, &TX_MIRRORING_DISPATCHER_CREDIT_TABLE_9, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "MUTEX_TABLE", 1, CORE_9_INDEX, &MUTEX_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "COMMON_REPROCESSING_STACK", 1, CORE_9_INDEX, &COMMON_REPROCESSING_STACK_9, 64, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE", 1, CORE_9_INDEX, &ETH_TM_RATE_LIMITER_BUDGET_DESCRIPTOR_TABLE_9, 88, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFFER_CONG_SCRATCHPAD", 1, CORE_9_INDEX, &BUFFER_CONG_SCRATCHPAD_9, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_SCHEDULER_TABLE", 1, CORE_9_INDEX, &ETH_TM_SCHEDULER_TABLE_9, 7, 1, 1 },
#endif
#if defined BCM68565
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_9_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDSVC_GEN_DISPATCHER_CREDIT_TABLE", 1, CORE_9_INDEX, &SPDSVC_GEN_DISPATCHER_CREDIT_TABLE_9, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_9_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_9_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_9_INDEX, &GENERAL_TIMER_ACTION_VEC_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE", 1, CORE_9_INDEX, &ETH_TM_RATE_LIMITER_PARAMS_DESCRIPTOR_TABLE_9, 88, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_9_INDEX, &ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDSVC_TCPSPDTEST_COMMON_TABLE", 1, CORE_9_INDEX, &SPDSVC_TCPSPDTEST_COMMON_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_TASK_0_STACK", 1, CORE_9_INDEX, &TX_TASK_0_STACK_9, 160, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_FW_FLUSH_TABLE", 1, CORE_9_INDEX, &ETH_TM_FW_FLUSH_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_DCL_MULTIPLE_CNTR", 1, CORE_9_INDEX, &ETH_TM_DCL_MULTIPLE_CNTR_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_EX_TABLE", 1, CORE_9_INDEX, &VPORT_CFG_EX_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "DS_TM_BB_DESTINATION_TABLE", 1, CORE_9_INDEX, &DS_TM_BB_DESTINATION_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PKTGEN_TX_STREAM_TABLE", 1, CORE_9_INDEX, &PKTGEN_TX_STREAM_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "DS_TM_BBH_TX_WAKE_UP_DATA_TABLE", 1, CORE_9_INDEX, &DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_9, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "MIRRORING_SCRATCH", 1, CORE_9_INDEX, &MIRRORING_SCRATCH_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDSVC_GEN_PARAMS_TABLE", 1, CORE_9_INDEX, &SPDSVC_GEN_PARAMS_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TASK_IDX", 1, CORE_9_INDEX, &TASK_IDX_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDSVC_GEN_STACK", 1, CORE_9_INDEX, &SPDSVC_GEN_STACK_9, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_TASK_1_STACK", 1, CORE_9_INDEX, &TX_TASK_1_STACK_9, 160, 1, 1 },
#endif
#if defined BCM68565
	{ "DIRECT_FLOW_EPON_CONTROL_SCRATCH", 1, CORE_9_INDEX, &DIRECT_FLOW_EPON_CONTROL_SCRATCH_9, 22, 1, 1 },
#endif
#if defined BCM68565
	{ "DIRECT_FLOW_WAN_VIQ_EXCLUSIVE", 1, CORE_9_INDEX, &DIRECT_FLOW_WAN_VIQ_EXCLUSIVE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_ID_TABLE", 1, CORE_9_INDEX, &CORE_ID_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SYSTEM_CONFIGURATION", 1, CORE_9_INDEX, &SYSTEM_CONFIGURATION_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BUFFER_CONG_DQM_NOT_EMPTY", 1, CORE_9_INDEX, &BUFFER_CONG_DQM_NOT_EMPTY_9, 13, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_9_INDEX, &RX_MIRRORING_CONFIGURATION_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_ABS_RECYCLE_COUNTERS", 1, CORE_9_INDEX, &TX_ABS_RECYCLE_COUNTERS_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SHARED_DEBUG_BUFFER", 1, CORE_9_INDEX, &SHARED_DEBUG_BUFFER_9, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_TASK_2_STACK", 1, CORE_9_INDEX, &TX_TASK_2_STACK_9, 160, 1, 1 },
#endif
#if defined BCM68565
	{ "TCPSPDTEST_ENGINE_GLOBAL_TABLE", 1, CORE_9_INDEX, &TCPSPDTEST_ENGINE_GLOBAL_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_9_INDEX, &TX_MIRRORING_CONFIGURATION_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PKTGEN_CURR_SBPM_HDR_PTR", 1, CORE_9_INDEX, &PKTGEN_CURR_SBPM_HDR_PTR_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "DS_BUFFER_CONG_MGT_CFG", 1, CORE_9_INDEX, &DS_BUFFER_CONG_MGT_CFG_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TCPSPDTEST_DOWNLOAD_DISPATCHER_CREDIT_TABLE", 1, CORE_9_INDEX, &TCPSPDTEST_DOWNLOAD_DISPATCHER_CREDIT_TABLE_9, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "MAC_TYPE", 1, CORE_9_INDEX, &MAC_TYPE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DS_TM_FIRST_QUEUE_MAPPING", 1, CORE_9_INDEX, &DS_TM_FIRST_QUEUE_MAPPING_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DIRECT_FLOW_RX_MIRRORING_SCRATCHPAD", 1, CORE_9_INDEX, &DIRECT_FLOW_RX_MIRRORING_SCRATCHPAD_9, 136, 1, 1 },
#endif
#if defined BCM68565
	{ "PKTGEN_NUM_OF_AVAIL_SBPM_HDRS", 1, CORE_9_INDEX, &PKTGEN_NUM_OF_AVAIL_SBPM_HDRS_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "TCPSPDTEST_UPLOAD_DISPATCHER_CREDIT_TABLE", 1, CORE_9_INDEX, &TCPSPDTEST_UPLOAD_DISPATCHER_CREDIT_TABLE_9, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "PRINTR_CNTR", 1, CORE_9_INDEX, &PRINTR_CNTR_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "TX_EXCEPTION", 1, CORE_9_INDEX, &TX_EXCEPTION_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "CORE_IDX", 1, CORE_9_INDEX, &CORE_IDX_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_9_INDEX, &DEBUG_PRINT_CORE_LOCK_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_9_INDEX, &DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "RX_MIRRORING_DIRECT_ENABLE", 1, CORE_9_INDEX, &RX_MIRRORING_DIRECT_ENABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "SRAM_DUMMY_STORE", 1, CORE_9_INDEX, &SRAM_DUMMY_STORE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BACKUP_BBH_INGRESS_COUNTERS_TABLE", 1, CORE_9_INDEX, &BACKUP_BBH_INGRESS_COUNTERS_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "BACKUP_BBH_EGRESS_COUNTERS_TABLE", 1, CORE_9_INDEX, &BACKUP_BBH_EGRESS_COUNTERS_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PKTGEN_SBPM_END_PTR", 1, CORE_9_INDEX, &PKTGEN_SBPM_END_PTR_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_ENABLED_QUEUES_TABLE", 1, CORE_9_INDEX, &ETH_TM_ENABLED_QUEUES_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "COMMON_REPROCESSING_DISPATCHER_CREDIT_TABLE", 1, CORE_9_INDEX, &COMMON_REPROCESSING_DISPATCHER_CREDIT_TABLE_9, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "DS_TM_PD_FIFO_TABLE", 1, CORE_9_INDEX, &DS_TM_PD_FIFO_TABLE_9, 176, 1, 1 },
#endif
#if defined BCM68565
	{ "TCPSPDTEST_DOWNLOAD_STACK", 1, CORE_9_INDEX, &TCPSPDTEST_DOWNLOAD_STACK_9, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "TCPSPDTEST_UPLOAD_STACK", 1, CORE_9_INDEX, &TCPSPDTEST_UPLOAD_STACK_9, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "UDPSPDT_STREAM_TX_STAT_TABLE", 1, CORE_9_INDEX, &UDPSPDT_STREAM_TX_STAT_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "FPM_GLOBAL_CFG", 1, CORE_9_INDEX, &FPM_GLOBAL_CFG_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "UPDATE_FIFO_TABLE", 1, CORE_9_INDEX, &UPDATE_FIFO_TABLE_9, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "TCPSPDTEST_UPLOAD_TIMER_DISPATCHER_CREDIT_TABLE", 1, CORE_9_INDEX, &TCPSPDTEST_UPLOAD_TIMER_DISPATCHER_CREDIT_TABLE_9, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_9_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "DIRECT_FLOW_STACK", 1, CORE_9_INDEX, &DIRECT_FLOW_STACK_9, 128, 1, 1 },
#endif
#if defined BCM68565
	{ "VPORT_CFG_TABLE", 1, CORE_9_INDEX, &VPORT_CFG_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "UDPSPDT_TX_PARAMS_TABLE", 1, CORE_9_INDEX, &UDPSPDT_TX_PARAMS_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_SCHEDULER_POOL", 1, CORE_9_INDEX, &ETH_TM_SCHEDULER_POOL_9, 186, 1, 1 },
#endif
#if defined BCM68565
	{ "UDPSPDT_SCRATCH_TABLE", 1, CORE_9_INDEX, &UDPSPDT_SCRATCH_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PKTGEN_SBPM_EXTS", 1, CORE_9_INDEX, &PKTGEN_SBPM_EXTS_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "PKTGEN_SESSION_DATA", 1, CORE_9_INDEX, &PKTGEN_SESSION_DATA_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PKTGEN_BBMSG_REPLY_SCRATCH", 1, CORE_9_INDEX, &PKTGEN_BBMSG_REPLY_SCRATCH_9, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "PKTGEN_TX_STREAM_SCRATCH_TABLE", 1, CORE_9_INDEX, &PKTGEN_TX_STREAM_SCRATCH_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_AQM_QUEUE_TIMER_TABLE", 1, CORE_9_INDEX, &ETH_TM_AQM_QUEUE_TIMER_TABLE_9, 88, 1, 1 },
#endif
#if defined BCM68565
	{ "DEBUG_PRINT_TABLE", 1, CORE_9_INDEX, &DEBUG_PRINT_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_SECONDARY_SCHEDULER_TABLE", 1, CORE_9_INDEX, &ETH_TM_SECONDARY_SCHEDULER_TABLE_9, 7, 1, 1 },
#endif
#if defined BCM68565
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_9_INDEX, &FW_ERROR_VECTOR_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "GENERAL_TIMER_STACK", 1, CORE_9_INDEX, &GENERAL_TIMER_STACK_9, 72, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDSVC_ANALYZER_PD_FIFO_TABLE", 1, CORE_9_INDEX, &SPDSVC_ANALYZER_PD_FIFO_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "COMMON_REPROCESSING_UPDATE_FIFO_TABLE", 1, CORE_9_INDEX, &COMMON_REPROCESSING_UPDATE_FIFO_TABLE_9, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "PKTGEN_SBPM_HDR_BNS", 1, CORE_9_INDEX, &PKTGEN_SBPM_HDR_BNS_9, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "SPDSVC_ANALYZER_UPDATE_FIFO_TABLE", 1, CORE_9_INDEX, &SPDSVC_ANALYZER_UPDATE_FIFO_TABLE_9, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "COMMON_REPROCESSING_PD_FIFO_TABLE", 1, CORE_9_INDEX, &COMMON_REPROCESSING_PD_FIFO_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "TCPSPDTEST_DOWNLOAD_UPDATE_FIFO_TABLE", 1, CORE_9_INDEX, &TCPSPDTEST_DOWNLOAD_UPDATE_FIFO_TABLE_9, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "TCPSPDTEST_DOWNLOAD_PD_FIFO_TABLE", 1, CORE_9_INDEX, &TCPSPDTEST_DOWNLOAD_PD_FIFO_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "TCPSPDTEST_UPLOAD_UPDATE_FIFO_TABLE", 1, CORE_9_INDEX, &TCPSPDTEST_UPLOAD_UPDATE_FIFO_TABLE_9, 8, 1, 1 },
#endif
#if defined BCM68565
	{ "TCPSPDTEST_UPLOAD_PD_FIFO_TABLE", 1, CORE_9_INDEX, &TCPSPDTEST_UPLOAD_PD_FIFO_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM68565
	{ "DS_TM_CPU_TX_ABS_COUNTERS", 1, CORE_9_INDEX, &DS_TM_CPU_TX_ABS_COUNTERS_9, 32, 1, 1 },
#endif
#if defined BCM68565
	{ "DS_TM_VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_9_INDEX, &DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM68565
	{ "DS_TM_BBH_QUEUE_TABLE", 1, CORE_9_INDEX, &DS_TM_BBH_QUEUE_TABLE_9, 7, 1, 1 },
#endif
#if defined BCM68565
	{ "DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE", 1, CORE_9_INDEX, &DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_9, 2, 1, 1 },
#endif
#if defined BCM68565
	{ "DS_TM_BBH_TX_EGRESS_COUNTER_TABLE", 1, CORE_9_INDEX, &DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_9, 3, 1, 1 },
#endif
#if defined BCM68565
	{ "ETH_TM_DCL_DATA_BASE", 1, CORE_9_INDEX, &ETH_TM_DCL_DATA_BASE_9, 1, 1, 1 },
#endif
#if defined BCM68565
	{ "PKTGEN_FPM_UG_MGMT", 1, CORE_9_INDEX, &PKTGEN_FPM_UG_MGMT_9, 1, 1, 1 },
#endif
};

TABLE_STACK_STRUCT RUNNER_STACK_TABLES[NUMBER_OF_STACK_TABLES] =
{
    { "PROCESSING0_STACK", CORE_0_INDEX, 0x200, 368},
    { "PROCESSING1_STACK", CORE_0_INDEX, 0x400, 368},
    { "PROCESSING2_STACK", CORE_0_INDEX, 0x600, 368},
    { "PROCESSING3_STACK", CORE_0_INDEX, 0x800, 368},
    { "PROCESSING4_STACK", CORE_0_INDEX, 0xa00, 368},
    { "PROCESSING5_STACK", CORE_0_INDEX, 0xc00, 368},
    { "DUMMY_TASK_STACK", CORE_0_INDEX, 0xdc0, 32},
    { "PROCESSING6_STACK", CORE_0_INDEX, 0xe00, 368},
    { "PROCESSING7_STACK", CORE_0_INDEX, 0x2000, 368},
    { "PROCESSING0_STACK", CORE_1_INDEX, 0x200, 368},
    { "PROCESSING1_STACK", CORE_1_INDEX, 0x400, 368},
    { "PROCESSING2_STACK", CORE_1_INDEX, 0x600, 368},
    { "PROCESSING3_STACK", CORE_1_INDEX, 0x800, 368},
    { "PROCESSING4_STACK", CORE_1_INDEX, 0xa00, 368},
    { "PROCESSING5_STACK", CORE_1_INDEX, 0xc00, 368},
    { "PROCESSING6_STACK", CORE_1_INDEX, 0xe00, 368},
    { "PROCESSING7_STACK", CORE_1_INDEX, 0x2000, 368},
    { "PROCESSING0_STACK", CORE_2_INDEX, 0x200, 368},
    { "PROCESSING1_STACK", CORE_2_INDEX, 0x800, 368},
    { "PROCESSING2_STACK", CORE_2_INDEX, 0xa00, 368},
    { "CPU_RX_CSO_STACK", CORE_2_INDEX, 0xb80, 128},
    { "PROCESSING3_STACK", CORE_2_INDEX, 0xc00, 368},
    { "PROCESSING4_STACK", CORE_2_INDEX, 0xe00, 368},
    { "GENERAL_TIMER_STACK", CORE_2_INDEX, 0xf80, 72},
    { "PROCESSING5_STACK", CORE_2_INDEX, 0x2000, 368},
    { "PROCESSING6_STACK", CORE_2_INDEX, 0x2200, 368},
    { "PROCESSING7_STACK", CORE_2_INDEX, 0x2400, 368},
    { "CPU_RX_STACK", CORE_2_INDEX, 0x2c00, 176},
    { "PROCESSING0_STACK", CORE_3_INDEX, 0x600, 368},
    { "PROCESSING1_STACK", CORE_3_INDEX, 0x800, 368},
    { "PROCESSING2_STACK", CORE_3_INDEX, 0xa00, 368},
    { "PROCESSING3_STACK", CORE_3_INDEX, 0xc00, 368},
    { "GENERAL_TIMER_STACK", CORE_3_INDEX, 0xd80, 72},
    { "PROCESSING4_STACK", CORE_3_INDEX, 0xe00, 368},
    { "PROCESSING5_STACK", CORE_3_INDEX, 0x2000, 368},
    { "PROCESSING6_STACK", CORE_3_INDEX, 0x2200, 368},
    { "PROCESSING7_STACK", CORE_3_INDEX, 0x2400, 368},
    { "CPU_RECYCLE_STACK", CORE_3_INDEX, 0x25c0, 32},
    { "CPU_TX_0_STACK", CORE_3_INDEX, 0x2900, 224},
    { "CPU_TX_1_STACK", CORE_3_INDEX, 0x2a00, 224},
    { "PROCESSING0_STACK", CORE_4_INDEX, 0x200, 368},
    { "PROCESSING1_STACK", CORE_4_INDEX, 0x400, 368},
    { "PROCESSING2_STACK", CORE_4_INDEX, 0x600, 368},
    { "PROCESSING3_STACK", CORE_4_INDEX, 0x800, 368},
    { "GENERAL_TIMER_STACK", CORE_4_INDEX, 0x980, 72},
    { "PROCESSING4_STACK", CORE_4_INDEX, 0xa00, 368},
    { "PROCESSING5_STACK", CORE_4_INDEX, 0xc00, 368},
    { "PROCESSING6_STACK", CORE_4_INDEX, 0xe00, 368},
    { "PROCESSING7_STACK", CORE_4_INDEX, 0x2000, 368},
    { "DATA_TRACE_STACK", CORE_4_INDEX, 0x21c0, 48},
    { "FWSPC_IN_STACK", CORE_4_INDEX, 0x2900, 192},
    { "FWSPC_OUT_STACK", CORE_4_INDEX, 0x2a00, 176},
    { "PROCESSING0_STACK", CORE_5_INDEX, 0xa00, 368},
    { "PROCESSING1_STACK", CORE_5_INDEX, 0xe00, 368},
    { "PROCESSING2_STACK", CORE_5_INDEX, 0x2000, 368},
    { "PROCESSING3_STACK", CORE_5_INDEX, 0x2200, 368},
    { "PROCESSING4_STACK", CORE_5_INDEX, 0x2400, 368},
    { "DHD_TIMER_STACK", CORE_5_INDEX, 0x25e0, 32},
    { "PROCESSING5_STACK", CORE_5_INDEX, 0x2600, 368},
    { "DHD_TX_POST_UPDATE_FIFO_STACK", CORE_5_INDEX, 0x27a0, 32},
    { "PROCESSING6_STACK", CORE_5_INDEX, 0x2800, 368},
    { "PROCESSING7_STACK", CORE_5_INDEX, 0x2a00, 368},
    { "DHD_TX_POST_0_STACK", CORE_5_INDEX, 0x3300, 192},
    { "DHD_TX_POST_1_STACK", CORE_5_INDEX, 0x3400, 192},
    { "PROCESSING0_STACK", CORE_6_INDEX, 0x200, 368},
    { "PROCESSING1_STACK", CORE_6_INDEX, 0x400, 368},
    { "PROCESSING2_STACK", CORE_6_INDEX, 0x600, 368},
    { "PROCESSING3_STACK", CORE_6_INDEX, 0x800, 368},
    { "PROCESSING4_STACK", CORE_6_INDEX, 0xa00, 368},
    { "PROCESSING5_STACK", CORE_6_INDEX, 0x2000, 368},
    { "PROCESSING6_STACK", CORE_6_INDEX, 0x2200, 368},
    { "REPROCESSING_MCAST_STACK", CORE_6_INDEX, 0x23a0, 32},
    { "PROCESSING7_STACK", CORE_6_INDEX, 0x2400, 368},
    { "MULTICAST0_STACK", CORE_6_INDEX, 0x2600, 368},
    { "MULTICAST1_STACK", CORE_6_INDEX, 0x2800, 368},
    { "SERVICE_QUEUES_STACK", CORE_7_INDEX, 0xb80, 128},
    { "DHD_RX_COMPLETE_0_STACK", CORE_7_INDEX, 0xe00, 112},
    { "DHD_RX_COMPLETE_1_STACK", CORE_7_INDEX, 0xe80, 112},
    { "GENERAL_TIMER_STACK", CORE_7_INDEX, 0xf00, 72},
    { "DHD_TX_COMPLETE_0_STACK", CORE_7_INDEX, 0x1000, 64},
    { "DHD_TX_COMPLETE_1_STACK", CORE_7_INDEX, 0x1040, 64},
    { "WAN_EPON_STACK", CORE_8_INDEX, 0x1180, 128},
    { "UPDATE_FIFO_STACK", CORE_8_INDEX, 0x1740, 64},
    { "EPON_UPDATE_FIFO_STACK", CORE_8_INDEX, 0x2420, 32},
    { "CPU_FPM_BUFMNG_RELEASE_STACK", CORE_8_INDEX, 0x2480, 128},
    { "REPORTING_STACK", CORE_8_INDEX, 0x2720, 32},
    { "GENERAL_TIMER_STACK", CORE_8_INDEX, 0x2c80, 72},
    { "WAN_STACK", CORE_8_INDEX, 0x2d00, 160},
    { "UPDATE_FIFO_STACK", CORE_9_INDEX, 0x140, 64},
    { "TCPSPDTEST_UPLOAD_TIMER_STACK", CORE_9_INDEX, 0xe40, 64},
    { "SPDSVC_ANALYZER_STACK", CORE_9_INDEX, 0xf00, 176},
    { "COMMON_REPROCESSING_STACK", CORE_9_INDEX, 0xfc0, 64},
    { "TX_TASK_0_STACK", CORE_9_INDEX, 0x1700, 160},
    { "SPDSVC_GEN_STACK", CORE_9_INDEX, 0x1a80, 128},
    { "TX_TASK_1_STACK", CORE_9_INDEX, 0x1b00, 160},
    { "TX_TASK_2_STACK", CORE_9_INDEX, 0x1e00, 160},
    { "TCPSPDTEST_DOWNLOAD_STACK", CORE_9_INDEX, 0x2b00, 128},
    { "TCPSPDTEST_UPLOAD_STACK", CORE_9_INDEX, 0x2b80, 128},
    { "DIRECT_FLOW_STACK", CORE_9_INDEX, 0x2d00, 128},
    { "GENERAL_TIMER_STACK", CORE_9_INDEX, 0x3080, 72}
};
