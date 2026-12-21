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
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MAC_TYPE =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CSO_DISABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TASK_IDX =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2978 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x298c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_IDX =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2991 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x2992 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2993 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_1 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_1 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_1 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_1 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_1 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_1 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_1 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_1 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_1 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_1 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_1 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_1 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MAC_TYPE_1 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_1 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_1 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_1 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_1 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_1 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_1 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_1 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_1 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_1 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_1 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TASK_IDX_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_1 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_1 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_1 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_1 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2978 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_1 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_1 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x298c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_IDX_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2991 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_1 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x2992 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2993 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_1 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CRYPTO_SESSION_PARAMS_TABLE_2 =
{
	12,
	{
		{ dump_RDD_CRYPTO_SESSION_PARAMS, set_RDD_CRYPTO_SESSION_PARAMS, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_2 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_2 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_2 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_2 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_2 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_2 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_2 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_UPDATE_FIFO_TABLE_2 =
{
	16,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_2 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_2 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x29e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_SCRATCHPAD_2 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2a60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2af0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_PD_FIFO_TABLE_2 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_PREPEND_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_2 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2c40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2c7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CRYPTO_REQUEST_SESSION_STATS_SCRATCH_2 =
{
	128,
	{
		{ dump_RDD_CRYPTO_SESSION_SEQ_INFO, set_RDD_CRYPTO_SESSION_SEQ_INFO, 0x2c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CRYPTO_RESPONSE_SESSION_STATS_SCRATCH_2 =
{
	128,
	{
		{ dump_RDD_CRYPTO_SESSION_SEQ_INFO, set_RDD_CRYPTO_SESSION_SEQ_INFO, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_2 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dbf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_2 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MAC_TYPE_2 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x2e3e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_2 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2e40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_2 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2e78 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_PARAMS_TABLE_2 =
{
	56,
	{
		{ dump_RDD_SPU_RESPONSE_PARAMS, set_RDD_SPU_RESPONSE_PARAMS, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_2 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2eb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPU_OFFLOAD_PARAMS_TABLE_2 =
{
	48,
	{
		{ dump_RDD_SPU_OFFLOAD_PARAMS, set_RDD_SPU_OFFLOAD_PARAMS, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_DISPATCHER_CREDIT_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ef0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2efc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_2 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPU_OFFLOAD_SCRATCHPAD_2 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f68 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_2 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2f70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_2 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2fa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_2 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_2 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_2 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x301f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_2 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x3020 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3034 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_2 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x3038 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x305f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_2 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x3060 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TASK_IDX_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x307c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_2 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x3090 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_2 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x309c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_2 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x30ac },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_2 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x30b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_2 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x30d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_IDX_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30dd },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_2 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x30de },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_2 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x30e8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_3 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_3 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_3 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_3 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_SDR_DB_TABLE_3 =
{
	32,
	{
		{ dump_RDD_SCORE_SDR_DB_ENTRY, set_RDD_SCORE_SDR_DB_ENTRY, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_3 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_3 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_3 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DATA_TRACE_UPDATE_FIFO_TABLE_3 =
{
	16,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DATA_TRACE_SCRATCHPAD_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_3 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x287c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_3 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_3 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_3 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2948 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_3 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_3 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x29fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DATA_TRACE_PD_FIFO_TABLE_3 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_3 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2a40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2a7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2abe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2abf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_3 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2afe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2aff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_3 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DATA_TRACE_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_3 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2b70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_3 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2ba0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_3 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_3 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x2be0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bf4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_INTERRUPT_ID_DDR_ADDR_3 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2bf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_3 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c1f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_3 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2c20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c3c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c5f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_3 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2c60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TASK_IDX_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c6c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_3 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2c7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_3 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2c90 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ca0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_3 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2cb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_COALESCING_TABLE_3 =
{
	6,
	{
		{ dump_RDD_SCORE_COALESCING, set_RDD_SCORE_COALESCING, 0x2cb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MAC_TYPE_3 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x2cbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_MSG_RING_DESCRIPTOR_TABLE_3 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_3 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2cd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_3 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2cdc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ce0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_IDX_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ce4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ce5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_3 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x2ce6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ce7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_3 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2ce8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_QSTAT_RING_DESCRIPTOR_TABLE_3 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_BNL_RING_DESCRIPTOR_TABLE_3 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2d40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_3 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_STREAM_TABLE_4 =
{
	392,
	{
		{ dump_RDD_TCPSPDTEST_STREAM, set_RDD_TCPSPDTEST_STREAM, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_SCRATCHPAD_4 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0xc80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_4 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0xd00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_4_TASKS_PACKET_BUFFER_4 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PKTGEN_TX_STREAM_TABLE_4 =
{
	144,
	{
		{ dump_RDD_PKTGEN_TX_STREAM_ENTRY, set_RDD_PKTGEN_TX_STREAM_ENTRY, 0x1800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDSVC_GEN0_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_4 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x1d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_4 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PKTGEN_SBPM_HDR_BNS_4 =
{
	4,
	{
		{ dump_RDD_PKTGEN_SBPM_HDR_BN, set_RDD_PKTGEN_SBPM_HDR_BN, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_4 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UDPSPDT_STREAM_RX_STAT_TABLE_4 =
{
	48,
	{
		{ dump_RDD_UDPSPDT_STREAM_RX_STAT, set_RDD_UDPSPDT_STREAM_RX_STAT, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDSVC_GEN1_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UDPSPDT_TX_PARAMS_TABLE_4 =
{
	24,
	{
		{ dump_RDD_UDPSPDT_TX_PARAMS, set_RDD_UDPSPDT_TX_PARAMS, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_TIMER_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDSVC_ANALYZER_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PKTGEN_TX_STREAM_SCRATCH_TABLE_4 =
{
	8,
	{
		{ dump_RDD_PKTGEN_TX_STREAM_SCRATCH_ENTRY, set_RDD_PKTGEN_TX_STREAM_SCRATCH_ENTRY, 0x2bb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_4 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2bfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UDPSPDT_STREAM_TX_STAT_TABLE_4 =
{
	40,
	{
		{ dump_RDD_UDPSPDT_STREAM_TX_STAT, set_RDD_UDPSPDT_STREAM_TX_STAT, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_4 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2d40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDSVC_TCPSPDTEST_COMMON_TABLE_4 =
{
	2,
	{
		{ dump_RDD_SPDSVC_TCPSPDTEST_COMMON_ENTRY, set_RDD_SPDSVC_TCPSPDTEST_COMMON_ENTRY, 0x2d7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_DOWNLOAD_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e90 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_4 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2ea0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2efe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2eff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_4 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_4 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_4 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_4 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ffc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_4 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_4 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_4 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDSVC_ANALYZER_UPDATE_FIFO_TABLE_4 =
{
	16,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDSVC_ANALYZER_PD_FIFO_TABLE_4 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDSVC_GEN_PARAMS_TABLE_4 =
{
	60,
	{
		{ dump_RDD_SPDSVC_GEN_PARAMS, set_RDD_SPDSVC_GEN_PARAMS, 0x31c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x31fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_DOWNLOAD_UPDATE_FIFO_TABLE_4 =
{
	16,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_DOWNLOAD_PD_FIFO_TABLE_4 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_4 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x32c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_4 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x32f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_UPDATE_FIFO_TABLE_4 =
{
	16,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x3300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_PD_FIFO_TABLE_4 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_4 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x33c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_ENGINE_GLOBAL_TABLE_4 =
{
	20,
	{
		{ dump_RDD_TCPSPDTEST_ENGINE_GLOBAL_INFO, set_RDD_TCPSPDTEST_ENGINE_GLOBAL_INFO, 0x33e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_4 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x33f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_4 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x3420 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3434 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3438 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_4 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3440 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x345f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PKTGEN_SBPM_EXTS_4 =
{
	4,
	{
		{ dump_RDD_PKTGEN_SBPM_EXT, set_RDD_PKTGEN_SBPM_EXT, 0x3460 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3480 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x349f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PKTGEN_SBPM_PREALLOC_4 =
{
	8,
	{
		{ dump_RDD_SBPM_ALLOC_REPLY, set_RDD_SBPM_ALLOC_REPLY, 0x34a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDSVC_GEN_DISPATCHER_CREDIT_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x34b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TASK_IDX_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x34bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PKTGEN_FPM_UG_MGMT_4 =
{
	20,
	{
		{ dump_RDD_PKTGEN_FPM_UG_MGMT_ENTRY, set_RDD_PKTGEN_FPM_UG_MGMT_ENTRY, 0x34c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_4 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x34d4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_4 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x34d8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_4 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x34e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_4 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x34fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_DOWNLOAD_DISPATCHER_CREDIT_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3510 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MAC_TYPE_4 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x351c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_IDX_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x351e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x351f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_DISPATCHER_CREDIT_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3520 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_4 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x352c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x352d },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_TIMER_DISPATCHER_CREDIT_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3530 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_4 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x3540 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_4 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x3550 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3560 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UDPSPDT_SCRATCH_TABLE_4 =
{
	8,
	{
		{ dump_RDD_UDPSPDT_SCRATCH_IPERF3_RX, set_RDD_UDPSPDT_SCRATCH_IPERF3_RX, 0x3570 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PKTGEN_CURR_SBPM_HDR_PTR_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3578 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PKTGEN_NUM_OF_AVAIL_SBPM_HDRS_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3588 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PKTGEN_SBPM_END_PTR_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3598 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_4 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x35a8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PKTGEN_BBMSG_REPLY_SCRATCH_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_4 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x35c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x35d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_4 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x35e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_TX_SCRATCHPAD_5 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_5 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT REPO_TASKS_PACKET_BUFFER_5 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_5 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_5 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_TX_FROM_ABS_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_5 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_5 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SRAM_PD_FIFO_5 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_TX_FPM_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_COALESCING_TABLE_5 =
{
	16,
	{
		{ dump_RDD_CPU_INTERRUPT_COALESCING_ENTRY, set_RDD_CPU_INTERRUPT_COALESCING_ENTRY, 0x2db0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_TX_REPRO_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2eb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_5 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2efe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_5 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_5 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_5 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2f7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_5 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_5 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_5 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_INT_INTERRUPT_SCRATCH_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SG_CONTEXT_TABLE_5 =
{
	64,
	{
		{ dump_RDD_SG_CONTEXT_ENTRY, set_RDD_SG_CONTEXT_ENTRY, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_5 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x3180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_5 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x31e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SG_DESC_TABLE_5 =
{
	48,
	{
		{ dump_RDD_SG_DESC_ENTRY, set_RDD_SG_DESC_ENTRY, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_5 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x3260 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_5 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x32c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_TX_ABS_TRANSMIT_PD_5 =
{
	16,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x32d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3350 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x335c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3360 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33bf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_5 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x33c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_5 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_5 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x3438 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_5 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x3440 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_FLOW_ENABLE_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3460 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x347b },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x347c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3480 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_FLOW_ENCRYPT_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x34a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x34bb },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x34bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_5 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x34c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_IDX_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x34df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_5 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x34e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x34f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_5 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x34f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RING_CPU_TX_DESCRIPTOR_DATA_TABLE_5 =
{
	16,
	{
		{ dump_RDD_RING_CPU_TX_DESCRIPTOR, set_RDD_RING_CPU_TX_DESCRIPTOR, 0x3500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_TX_RING_DESCRIPTOR_TABLE_5 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x3520 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3540 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x355f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_5 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x3560 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TASK_IDX_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x357c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT QUEUE_THRESHOLD_VECTOR_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_5 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x3594 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3598 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_5 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x35ac },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_5 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x35b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MAC_TYPE_5 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x35bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_5 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x35be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x35bf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RING_CPU_TX_DESCRIPTOR_DATA_ABS_TABLE_5 =
{
	16,
	{
		{ dump_RDD_RING_CPU_TX_DESCRIPTOR, set_RDD_RING_CPU_TX_DESCRIPTOR, 0x35c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_5 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x35d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_DESCRIPTOR_TABLE_5 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x35f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE_5 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x3610 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_SCRATCH_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3620 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_5 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x3628 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_5 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3630 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3640 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_5 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x3650 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT REPROC2_TRANSMIT_TASK_WAKE_UP_BB_MSG_5 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x3660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CSO_2_TRANSMIT_TASK_WAKE_UP_BB_MSG_5 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x3668 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE_5 =
{
	8,
	{
		{ dump_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, set_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, 0x3670 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_TX_RING_INDICES_VALUES_TABLE_5 =
{
	4,
	{
		{ dump_RDD_CPU_TX_RING_INDICES, set_RDD_CPU_TX_RING_INDICES, 0x3678 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_5 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x3688 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SHADOW_RD_IDX_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3690 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SHADOW_WR_IDX_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3698 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_NEXT_PTR_TABLE_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x36a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_COMPLETE_COMMON_RADIO_DATA_6 =
{
	192,
	{
		{ dump_RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY, set_RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_6 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_6 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_6 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_6 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_6 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_6 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_6 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_0_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_1_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_TX_COMPLETE_VALUE_6 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x29f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_2_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_RX_COMPLETE_VALUE_6 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x2a70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_6 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_6 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_FPM_REPLY_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_6 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_FLOW_RING_BUFFER_6 =
{
	16,
	{
		{ dump_RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT, set_RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RX_POST_FLOW_RING_BUFFER_6 =
{
	16,
	{
		{ dump_RDD_DHD_RX_POST_DESCRIPTOR_HWSPC, set_RDD_DHD_RX_POST_DESCRIPTOR_HWSPC, 0x2c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_0_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_1_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_2_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_6 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2dbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_6 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e3e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e3f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_6 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2e40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MAC_TYPE_6 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x2e7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_6 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_6 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2eb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_6 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_6 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2ee0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_6 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_6 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_6 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f5f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_6 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x2f60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f74 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f78 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_RX_POST_VALUE_6 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x2fa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_CPU_INT_ID_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fdf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_6 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ffc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_FLOW_RING_BUFFER_6 =
{
	8,
	{
		{ dump_RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32, set_RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_6 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x3020 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x302c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_6 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x3030 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TASK_IDX_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x303c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3050 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_6 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x305c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_6 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3060 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3070 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_6 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RX_POST_RING_SIZE_6 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x3088 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_RING_SIZE_6 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x3090 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_RING_SIZE_6 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x3098 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_6 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x30a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_6 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x30a8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_6 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x30b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_6 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x30bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_IDX_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30c4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30c5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_6 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x30c6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30c7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_MIRRORING_MINIFPM_PARAMS_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_7 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_7 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_7 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MULTICAST0_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MULTICAST1_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_7 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_7 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_7 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_7 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_7 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_7 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2dfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_7 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_7 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2e60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_7 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MCAST_MAX_REPLICATION_FLAG_TABLE_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ebe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2efe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2eff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_7 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_7 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_7 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_7 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_7 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2fb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_7 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_7 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_7 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x3020 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3034 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3038 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_7 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x305f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3060 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_7 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x3070 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x307c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x309f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_7 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x30a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_7 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x30d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TASK_IDX_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_7 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x30ec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_7 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x30f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_7 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x3110 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_7 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x3118 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_7 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x3120 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_7 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x312c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MAC_TYPE_7 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x3130 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_IDX_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3132 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3133 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_7 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x3134 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3135 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MULTICAST_KEY_MASK_7 =
{
	4,
	{
		{ dump_RDD_MULTICAST_KEY_MASK_ENTRY, set_RDD_MULTICAST_KEY_MASK_ENTRY, 0x3160 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_8 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_8 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_8 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MULTICAST0_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MULTICAST1_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_8 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_8 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_8 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_8 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_8 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_8 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2dfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_8 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_8 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2e60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_8 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MCAST_MAX_REPLICATION_FLAG_TABLE_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ebe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2efe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2eff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_8 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_8 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_8 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_8 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_8 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2fb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_8 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_8 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_8 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x3020 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3034 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3038 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_8 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x305f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3060 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_8 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x3070 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x307c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x309f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_8 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x30a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_8 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x30d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TASK_IDX_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_8 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x30ec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_8 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x30f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_8 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x3110 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_8 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x3118 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_8 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x3120 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_8 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x312c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MAC_TYPE_8 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x3130 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_IDX_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3132 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3133 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_8 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x3134 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3135 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MULTICAST_KEY_MASK_8 =
{
	4,
	{
		{ dump_RDD_MULTICAST_KEY_MASK_ENTRY, set_RDD_MULTICAST_KEY_MASK_ENTRY, 0x3160 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_AUX_INFO_CACHE_TABLE_9 =
{
	32,
	{
		{ dump_RDD_DHD_AUX_INFO_CACHE_ENTRY, set_RDD_DHD_AUX_INFO_CACHE_ENTRY, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_TX_COALESCE_BUFFER_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_9 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_FLOW_RING_CACHE_CTX_TABLE_9 =
{
	16,
	{
		{ dump_RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY, set_RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_L2_HEADER_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_9 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0xbc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_9 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0xbe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_POST_COMMON_RADIO_DATA_9 =
{
	192,
	{
		{ dump_RDD_DHD_POST_COMMON_RADIO_ENTRY, set_RDD_DHD_POST_COMMON_RADIO_ENTRY, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_0_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_CPU_INT_ID_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xfb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_TIMER_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_UPDATE_FIFO_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_9 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_TX_POST_VALUE_9 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x1200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_MIRRORING_DISPATCHER_CREDIT_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1310 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_9 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x1320 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1334 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_9 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x1338 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_9 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x1340 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x135c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_9 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x1360 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x136c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_9 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x1370 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_9 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x13c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_MIRRORING_MINIFPM_PARAMS_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x13d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SPDSVC_WLAN_TXPOST_PARAMS_TABLE_9 =
{
	2,
	{
		{ dump_RDD_SPDSVC_WLAN_TXPOST_PARAMS, set_RDD_SPDSVC_WLAN_TXPOST_PARAMS, 0x13d8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x13da },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TASK_IDX_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x13dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x13e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x13e4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x13e5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x13e6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_IDX_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x13e7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x13e8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x13e9 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_PD_FIFO_TABLE_9 =
{
	16,
	{
		{ dump_RDD_DHD_PROCESSING_QM_DESCRIPTOR, set_RDD_DHD_PROCESSING_QM_DESCRIPTOR, 0x1400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_1_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_2_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_UPDATE_FIFO_TABLE_9 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x1700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_9 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x1780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_FLOW_RING_CACHE_LKP_TABLE_9 =
{
	2,
	{
		{ dump_RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY, set_RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY, 0x1800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_9 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x1880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DS_TM_TM_FLOW_CNTR_TABLE_10 =
{
	1,
	{
		{ dump_RDD_TM_FLOW_CNTR_ENTRY, set_RDD_TM_FLOW_CNTR_ENTRY, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_RL_UPDATE_RESPONSE_10 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_RL_UPDATE_RESPONSE_10 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x48 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_RL_UPDATE_RESPONSE_10 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x50 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU3_RL_UPDATE_RESPONSE_10 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x58 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU4_RL_UPDATE_RESPONSE_10 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_AQM_UPDATE_STATUS_RESPONSE_10 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x68 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_AQM_UPDATE_STATUS_RESPONSE_10 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_AQM_UPDATE_STATUS_RESPONSE_10 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x78 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU3_AQM_UPDATE_STATUS_RESPONSE_10 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU4_AQM_UPDATE_STATUS_RESPONSE_10 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x88 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MIRRNR_PD_FIFO_10 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x90 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT AQM_PROBABILITY_CALC_DESCRIPTOR_10 =
{
	16,
	{
		{ dump_RDD_AQM_PROBABILITY_CALC_DESCRIPTOR, set_RDD_AQM_PROBABILITY_CALC_DESCRIPTOR, 0x1090 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_10 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x10a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU0_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x10c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT0_UPDATE_MIRROR_DESCRIPTOR_10 =
{
	16,
	{
		{ dump_RDD_UPDATE_MIRROR_DESCRIPTOR, set_RDD_UPDATE_MIRROR_DESCRIPTOR, 0x1100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_AQM_STATS_TABLE_10 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0x1200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_10 =
{
	8,
	{
		{ dump_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, set_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, 0x1328 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_MIRROR_DISPATCHER_CREDIT_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1330 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x133c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU1_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1340 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU0_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT AQM_QUEUE_TABLE_10 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0x1400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU1_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TRANSMIT_MIRROR_DESCRIPTOR_10 =
{
	16,
	{
		{ dump_RDD_TRANSMIT_MIRROR_DESCRIPTOR, set_RDD_TRANSMIT_MIRROR_DESCRIPTOR, 0x1700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_10 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x1800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_AQM_STATS_TABLE_10 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0x1a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_TASK_DESCRIPTOR_10 =
{
	8,
	{
		{ dump_RDD_DRIVER_SERVICE_TASK_DESCRIPTOR, set_RDD_DRIVER_SERVICE_TASK_DESCRIPTOR, 0x1b28 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_10 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x1b30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1b3c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU2_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU2_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_AQM_STATS_TABLE_10 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0x1c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FLUSH_STATUS_BB_MSG_10 =
{
	8,
	{
		{ dump_RDD_GSU_FLUSH_STATUS_BB_MSG, set_RDD_GSU_FLUSH_STATUS_BB_MSG, 0x1d28 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_10 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x1d30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU3_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1d40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU3_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT AQM_QUEUE_CFG_TABLE_10 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_CFG, set_RDD_AQM_QUEUE_CFG, 0x1e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RL_UPDATE_TASK_DESCRIPTOR_10 =
{
	24,
	{
		{ dump_RDD_RL_UPDATE_TASK_DESCRIPTOR, set_RDD_RL_UPDATE_TASK_DESCRIPTOR, 0x1ea0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_10 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x1eb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU4_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU0_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU1_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU2_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU3_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU4_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_MIRROR_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DS_TM_SCHRNR_PTR_UPDATE_10 =
{
	8,
	{
		{ dump_RDD_SCHRNR_PTR_UPDATE_64, set_RDD_SCHRNR_PTR_UPDATE_64, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG_10 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x29b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_RL_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT COMMON_MIRROR_DESCRIPTOR_10 =
{
	136,
	{
		{ dump_RDD_COMMON_MIRROR_DESCRIPTOR, set_RDD_COMMON_MIRROR_DESCRIPTOR, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_TRANSMIT_TASK_WAKE_UP_BB_MSG_10 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x2a88 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_TRANSMIT_TASK_WAKE_UP_BB_MSG_10 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x2a90 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU3_TRANSMIT_TASK_WAKE_UP_BB_MSG_10 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x2a98 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU0_TOTAL_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU0_OFFSET_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aac },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU1_WAKEUP_COUNTS_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ab0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU1_TOTAL_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ab4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU1_LAST_NUM_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ab8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU1_OFFSET_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2abc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU2_WAKEUP_COUNTS_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU2_TOTAL_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ac4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU2_LAST_NUM_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ac8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU2_OFFSET_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2acc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU3_WAKEUP_COUNTS_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ad0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU3_TOTAL_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ad4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU3_LAST_NUM_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ad8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU3_OFFSET_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2adc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU4_WAKEUP_COUNTS_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU4_TOTAL_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ae4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU4_LAST_NUM_PD_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ae8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU4_OFFSET_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU4_TRANSMIT_TASK_WAKE_UP_BB_MSG_10 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x2af0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_STATUS_BB_MSG_10 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x2af8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU4_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_MIRROR_PORT0_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU3_AQM_STATS_TABLE_10 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_TRANSMIT_TASK_STATUS_BB_MSG_10 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x2d28 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_TRANSMIT_TASK_STATUS_BB_MSG_10 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x2d30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU3_TRANSMIT_TASK_STATUS_BB_MSG_10 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x2d38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_AQM_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_TABLE_10 =
{
	8,
	{
		{ dump_RDD_DRIVER_SERVICE_REQUEST, set_RDD_DRIVER_SERVICE_REQUEST, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU4_AQM_STATS_TABLE_10 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU4_TRANSMIT_TASK_STATUS_BB_MSG_10 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x2f28 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_PD_10 =
{
	16,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x2f30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_TRANSMIT_PD_10 =
{
	16,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x3030 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_TRANSMIT_PD_10 =
{
	16,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x3130 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU3_TRANSMIT_PD_10 =
{
	16,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x3230 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU4_TRANSMIT_PD_10 =
{
	16,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x3330 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_UPDATE_FIFO_TASK_DESCRIPTOR_10 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x3430 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_UPDATE_FIFO_TASK_DESCRIPTOR_10 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x3438 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3440 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MIRRNR_COPY_SCRATCH_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3480 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT0_UPDATE_MIRROR_WAKE_UP_BB_MSG_10 =
{
	8,
	{
		{ dump_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, set_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, 0x3500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU_SETTING_TABLE_10 =
{
	16,
	{
		{ dump_RDD_GSU_SETTING, set_RDD_GSU_SETTING, 0x3580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DS_TM_MIRRNR_PTR_UPDATE_64_10 =
{
	8,
	{
		{ dump_RDD_MIRRNR_PTR_UPDATE_64, set_RDD_MIRRNR_PTR_UPDATE_64, 0x35d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_UPDATE_FIFO_TASK_DESCRIPTOR_10 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x35f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_UPDATE_FIFO_TABLE_10 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x3600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT0_SCHRNR_PTR_UPDATE_10 =
{
	8,
	{
		{ dump_RDD_SCHRNR_PTR_UPDATE_64, set_RDD_SCHRNR_PTR_UPDATE_64, 0x3680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_UPDATE_FIFO_TABLE_10 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x3700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DS_TM_CPU_TX_ABS_COUNTERS_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_UPDATE_FIFO_TABLE_10 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x3800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_10 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x3880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DS_TM_BB_DESTINATION_TABLE_10 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x38be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DS_TM_TRANSMIT_MIRROR_PORT_INFO_10 =
{
	12,
	{
		{ dump_RDD_TRANSMIT_MIRROR_PORT_INFO, set_RDD_TRANSMIT_MIRROR_PORT_INFO, 0x38c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x38fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU3_UPDATE_FIFO_TABLE_10 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x3900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_10 =
{
	40,
	{
		{ dump_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, set_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, 0x3980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU3_UPDATE_FIFO_TASK_DESCRIPTOR_10 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x39d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU4_UPDATE_FIFO_TASK_DESCRIPTOR_10 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x39d8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_10 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x39e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_COUNT_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x39fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU4_UPDATE_FIFO_TABLE_10 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x3a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_10 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3a9f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_DESCRIPTOR_10 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x3aa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MIRRNR_PTR_UPDATE_64_10 =
{
	8,
	{
		{ dump_RDD_MIRRNR_PTR_UPDATE_64, set_RDD_MIRRNR_PTR_UPDATE_64, 0x3aa8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_TRANSMIT_TASK_DESCRIPTOR_10 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x3ab0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_RL_COUNT_EMU_DBG_MEM_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3ab8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TASK_IDX_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3abc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DS_TM_FIRST_QUEUE_MAPPING_10 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3ac8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3aca },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3acb },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_IDX_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3acc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3acd },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3ace },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BACKUP_BBH_INGRESS_COUNTERS_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3acf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_TRANSMIT_TASK_DESCRIPTOR_10 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x3ad0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BACKUP_BBH_EGRESS_COUNTERS_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3ad8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU3_TRANSMIT_TASK_DESCRIPTOR_10 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x3ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU4_TRANSMIT_TASK_DESCRIPTOR_10 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x3af0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU0_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_RL_UPDATE_RESPONSE_11 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_RL_UPDATE_RESPONSE_11 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x48 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_RL_UPDATE_RESPONSE_11 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x50 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_TASK_DESCRIPTOR_11 =
{
	8,
	{
		{ dump_RDD_DRIVER_SERVICE_TASK_DESCRIPTOR, set_RDD_DRIVER_SERVICE_TASK_DESCRIPTOR, 0x58 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FLUSH_STATUS_BB_MSG_11 =
{
	8,
	{
		{ dump_RDD_GSU_FLUSH_STATUS_BB_MSG, set_RDD_GSU_FLUSH_STATUS_BB_MSG, 0x60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_AQM_UPDATE_STATUS_RESPONSE_11 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x68 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_AQM_UPDATE_STATUS_RESPONSE_11 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_AQM_UPDATE_STATUS_RESPONSE_11 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x78 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT US_TM_TM_FLOW_CNTR_TABLE_11 =
{
	1,
	{
		{ dump_RDD_TM_FLOW_CNTR_ENTRY, set_RDD_TM_FLOW_CNTR_ENTRY, 0x80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_SQ_TASK_DESCRIPTOR_11 =
{
	212,
	{
		{ dump_RDD_TRANSMIT_SQ_TASK_DESCRIPTOR, set_RDD_TRANSMIT_SQ_TASK_DESCRIPTOR, 0x100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1d4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_11 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x1d8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_11 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x1e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_AQM_STATS_TABLE_11 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_11 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x328 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT AQM_PROBABILITY_CALC_DESCRIPTOR_11 =
{
	16,
	{
		{ dump_RDD_AQM_PROBABILITY_CALC_DESCRIPTOR, set_RDD_AQM_PROBABILITY_CALC_DESCRIPTOR, 0x330 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU1_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x340 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU0_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_SCRATCHPAD_11 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SQ_TM_PD_FIFO_TABLE_11 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT AQM_QUEUE_TABLE_11 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU1_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RING_INTERRUPT_COUNTER_TABLE_11 =
{
	8,
	{
		{ dump_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, set_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, 0xf00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU2_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_11 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_AQM_STATS_TABLE_11 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0x1200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE_11 =
{
	8,
	{
		{ dump_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, set_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, 0x1328 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_AUX_INT_SCRATCHPAD_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1330 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_REPROC0_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1340 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU2_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_NOGSU_PD_FIFO_TABLE_11 =
{
	16,
	{
		{ dump_RDD_PD_FIFO_ENTRY, set_RDD_PD_FIFO_ENTRY, 0x1400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_TABLE_11 =
{
	8,
	{
		{ dump_RDD_DRIVER_SERVICE_REQUEST, set_RDD_DRIVER_SERVICE_REQUEST, 0x1580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_AQM_STATS_TABLE_11 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0x1600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG_11 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x1728 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_LOCAL_SCRATCH_11 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x1730 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_REPROC1_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RXQ_SCRATCH_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_RING_BUFMGT_CNT_TABLE_11 =
{
	264,
	{
		{ dump_RDD_FPM_RING_BUFMNG_CNT, set_RDD_FPM_RING_BUFMNG_CNT, 0x1800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SQ_LOCAL_QUEUE_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1908 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_TRANSMIT_TASK_WAKE_UP_BB_MSG_11 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x1b08 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_11 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x1b10 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SQ_TM_BUFMNG_STATUS_TABLE_11 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x1b20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_RL_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_XPM_PD_FIFO_TABLE_11 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x1c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_AQM_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SQ_TM_DISPATCHER_CREDIT_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1db0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1dbc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT AQM_QUEUE_CFG_TABLE_11 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_CFG, set_RDD_AQM_QUEUE_CFG, 0x1e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TC_TO_CPU_RXQ_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1ea0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DISPATCHER_CREDIT_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1ef0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1efc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU0_PD_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU1_PD_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU2_PD_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_PD_11 =
{
	16,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_TRANSMIT_PD_11 =
{
	16,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_TRANSMIT_PD_11 =
{
	16,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_11 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_FPM_BUFMNG_RELEASE_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_XPM_UPDATE_FIFO_TABLE_11 =
{
	16,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT US_TM_TRANSMIT_MIRROR_PORT_INFO_11 =
{
	12,
	{
		{ dump_RDD_TRANSMIT_MIRROR_PORT_INFO, set_RDD_TRANSMIT_MIRROR_PORT_INFO, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_11 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x29e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_PD_FIFO_TABLE_11 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RXQ_DATA_BUF_TYPE_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU0_TOTAL_PD_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU0_OFFSET_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aac },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU1_WAKEUP_COUNTS_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ab0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU1_TOTAL_PD_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ab4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU1_LAST_NUM_PD_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ab8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU1_OFFSET_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2abc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU2_WAKEUP_COUNTS_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU2_TOTAL_PD_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ac4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU2_LAST_NUM_PD_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ac8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_GSU2_OFFSET_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2acc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_DISPATCHER_CREDIT_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ad0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_COUNT_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2adc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RL_UPDATE_TASK_DESCRIPTOR_11 =
{
	24,
	{
		{ dump_RDD_RL_UPDATE_TASK_DESCRIPTOR, set_RDD_RL_UPDATE_TASK_DESCRIPTOR, 0x2ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_TRANSMIT_TASK_WAKE_UP_BB_MSG_11 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x2af8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SQ_QSET_INDEX_TABLE_11 =
{
	80,
	{
		{ dump_RDD_SQ_QSET_INDEX_TABLE, set_RDD_SQ_QSET_INDEX_TABLE, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_11 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2b50 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT UPDATE_RL_COUNT_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b5c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_COUNTERS_TABLE_11 =
{
	28,
	{
		{ dump_RDD_CSO_COUNTERS_ENTRY, set_RDD_CSO_COUNTERS_ENTRY, 0x2b60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_FROM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU_SETTING_TABLE_11 =
{
	16,
	{
		{ dump_RDD_GSU_SETTING, set_RDD_GSU_SETTING, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TX_WAN_TOTAL_PD_EMU_DBG_MEM_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_TO_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT REPROC0_TRANSMIT_TASK_WAKE_UP_BB_MSG_11 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x2cc8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_REPLY_11 =
{
	16,
	{
		{ dump_RDD_BBMSG_BUFMNG_REPLY, set_RDD_BBMSG_BUFMNG_REPLY, 0x2cd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_11 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2ce0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_SCRATCH_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2cfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_UPDATE_FIFO_TABLE_11 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TRANSMIT_TASK_QUEUE_ID_BB_MSG_11 =
{
	8,
	{
		{ dump_RDD_GSU_PD_QUEUE_ID_BB_MSG, set_RDD_GSU_PD_QUEUE_ID_BB_MSG, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_UPDATE_FIFO_TABLE_11 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT US_TM_CPU_TX_ABS_COUNTERS_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_UPDATE_FIFO_TABLE_11 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT EXC_TC_TO_CPU_RXQ_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_INTERRUPT_COALESCING_TABLE_11 =
{
	16,
	{
		{ dump_RDD_CPU_INTERRUPT_COALESCING_ENTRY, set_RDD_CPU_INTERRUPT_COALESCING_ENTRY, 0x2fd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_11 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_11 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2ff0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT TASK_IDX_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ffc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RING_DESCRIPTORS_TABLE_11 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BUFMNG_DESCRIPTOR_TABLE_11 =
{
	2,
	{
		{ dump_RDD_BUFMNG_DESCRIPTOR_ENTRY, set_RDD_BUFMNG_DESCRIPTOR_ENTRY, 0x3180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT REPROC1_TRANSMIT_TASK_WAKE_UP_BB_MSG_11 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x31a8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CSO_1_TRANSMIT_TASK_WAKE_UP_BB_MSG_11 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x31b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_STATUS_BB_MSG_11 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x31b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x31e1 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PON_TM_TX_TRUNCATE_MIRRORING_TABLE_11 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x31e2 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_11 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x31e4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT US_TM_WAN_0_BB_DESTINATION_TABLE_11 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x31e6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_TRANSMIT_TASK_STATUS_BB_MSG_11 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x31e8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_TRANSMIT_TASK_STATUS_BB_MSG_11 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x31f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_UPDATE_FIFO_TASK_DESCRIPTOR_11 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x31f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT REPROC0_UPDATE_FIFO_TABLE_11 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT COMMON_REPROC_TRANSMIT_PD_11 =
{
	16,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x3280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT US_TM_SCHRNR_PTR_UPDATE_11 =
{
	8,
	{
		{ dump_RDD_SCHRNR_PTR_UPDATE_64, set_RDD_SCHRNR_PTR_UPDATE_64, 0x32c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT REPROC1_UPDATE_FIFO_TABLE_11 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x3300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT US_TM_MIRRNR_PTR_UPDATE_64_11 =
{
	8,
	{
		{ dump_RDD_MIRRNR_PTR_UPDATE_64, set_RDD_MIRRNR_PTR_UPDATE_64, 0x3380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_TC_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_UPDATE_FIFO_TABLE_11 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT US_TM_TX_OCTETS_COUNTERS_TABLE_11 =
{
	8,
	{
		{ dump_RDD_PACKETS_AND_BYTES, set_RDD_PACKETS_AND_BYTES, 0x3480 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_11 =
{
	40,
	{
		{ dump_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, set_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, 0x34c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_UPDATE_FIFO_TASK_DESCRIPTOR_11 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x34e8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_UPDATE_FIFO_TASK_DESCRIPTOR_11 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x34f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_ADDR_11 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x34f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT REPROC0_NOGSU_PD_FIFO_TABLE_11 =
{
	16,
	{
		{ dump_RDD_PD_FIFO_ENTRY, set_RDD_PD_FIFO_ENTRY, 0x3500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT VPORT_TO_CPU_OBJ_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3540 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x355f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_DESCRIPTOR_11 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x3560 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT US_TM_BBH_TX_WAN_0_FIFO_BYTES_USED_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3568 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PON_TM_VPORT_TO_RL_OVERHEAD_TABLE_11 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x356c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x356d },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT MAC_TYPE_11 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x356e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU1_TRANSMIT_TASK_DESCRIPTOR_11 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x3570 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT US_TM_FIRST_QUEUE_MAPPING_11 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3578 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT BBH_TX_US_WAN_0_FIFO_BYTES_THRESHOLD_11 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x357a },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x357c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_START_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x357d },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CORE_IDX_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x357e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x357f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT GSU2_TRANSMIT_TASK_DESCRIPTOR_11 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x3580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3588 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT WAN_0_BBH_TX_FIFO_SIZE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3589 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT REPROC0_TRANSMIT_NOGSU_TASK_DESCRIPTOR_11 =
{
	4,
	{
		{ dump_RDD_TRANSMIT_NOGSU_TASK_DESCRIPTOR, set_RDD_TRANSMIT_NOGSU_TASK_DESCRIPTOR, 0x3590 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT REPROC1_TRANSMIT_NOGSU_TASK_DESCRIPTOR_11 =
{
	4,
	{
		{ dump_RDD_TRANSMIT_NOGSU_TASK_DESCRIPTOR, set_RDD_TRANSMIT_NOGSU_TASK_DESCRIPTOR, 0x35b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT CPU_RX_TELEMETRY_BUFFER_LOCATION_11 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x35c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM33943
static DUMP_RUNNERREG_STRUCT REPROC1_NOGSU_PD_FIFO_TABLE_11 =
{
	16,
	{
		{ dump_RDD_PD_FIFO_ENTRY, set_RDD_PD_FIFO_ENTRY, 0x3600 },
		{ 0, 0 },
	}
};
#endif

TABLE_STRUCT RUNNER_TABLES[NUMBER_OF_TABLES] =
{
#if defined BCM33943
	{ "SHARED_DEBUG_BUFFER", 1, CORE_0_INDEX, &SHARED_DEBUG_BUFFER, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING0_STACK", 1, CORE_0_INDEX, &PROCESSING0_STACK, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING1_STACK", 1, CORE_0_INDEX, &PROCESSING1_STACK, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING2_STACK", 1, CORE_0_INDEX, &PROCESSING2_STACK, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING3_STACK", 1, CORE_0_INDEX, &PROCESSING3_STACK, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING4_STACK", 1, CORE_0_INDEX, &PROCESSING4_STACK, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING5_STACK", 1, CORE_0_INDEX, &PROCESSING5_STACK, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING6_STACK", 1, CORE_0_INDEX, &PROCESSING6_STACK, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_0_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING7_STACK", 1, CORE_0_INDEX, &PROCESSING7_STACK, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_FLOW_TABLE", 1, CORE_0_INDEX, &RX_FLOW_TABLE, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "POLICER_PARAMS_TABLE", 1, CORE_0_INDEX, &POLICER_PARAMS_TABLE, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_0_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_0_INDEX, &CPU_REASON_TO_METER_TABLE, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_0_INDEX, &INGRESS_FILTER_PROFILE_TABLE, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_TABLE", 1, CORE_0_INDEX, &VPORT_CFG_TABLE, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "MUTEX_TABLE", 1, CORE_0_INDEX, &MUTEX_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_0_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_GEN_PARAM", 1, CORE_0_INDEX, &SPDTEST_GEN_PARAM, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_0_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_TABLE", 1, CORE_0_INDEX, &RX_MIRRORING_TABLE, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "DOS_DROP_REASONS_CFG", 1, CORE_0_INDEX, &DOS_DROP_REASONS_CFG, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_0_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "IS_QEMU_MODE_TABLE", 1, CORE_0_INDEX, &IS_QEMU_MODE_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_0_INDEX, &SPDTEST_NUM_OF_RX_FLOWS, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_0_INDEX, &LOOPBACK_QUEUE_TABLE, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_0_INDEX, &LOOPBACK_WAN_FLOW_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_ID_TABLE", 1, CORE_0_INDEX, &CORE_ID_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_EX_TABLE", 1, CORE_0_INDEX, &VPORT_CFG_EX_TABLE, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "MAC_TYPE", 1, CORE_0_INDEX, &MAC_TYPE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PADDING_ZERO_BUFFER", 1, CORE_0_INDEX, &PADDING_ZERO_BUFFER, 7, 1, 1 },
#endif
#if defined BCM33943
	{ "SYSTEM_CONFIGURATION", 1, CORE_0_INDEX, &SYSTEM_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_0_INDEX, &CPU_METER_TO_POLICER_TABLE, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_0_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_STATUS_TABLE", 1, CORE_0_INDEX, &BUFMNG_STATUS_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RADIO_CFG", 1, CORE_0_INDEX, &DHD_RADIO_CFG, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_0_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "PRINTR_CNTR", 1, CORE_0_INDEX, &PRINTR_CNTR, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_HW_CFG", 1, CORE_0_INDEX, &DHD_HW_CFG, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "EPSRAM_BASE", 1, CORE_0_INDEX, &EPSRAM_BASE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_0_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_0_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "CSO_DISABLE", 1, CORE_0_INDEX, &CSO_DISABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_0_INDEX, &INGRESS_FILTER_L2_REASON_TABLE, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_0_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_0_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_0_INDEX, &BITS_CALC_MASKS_TABLE, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_0_INDEX, &PROCESSING_CSO_STAT_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_0_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_GLOBAL_CFG", 1, CORE_0_INDEX, &FPM_GLOBAL_CFG, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TASK_IDX", 1, CORE_0_INDEX, &TASK_IDX, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_FPM_THRESHOLDS", 1, CORE_0_INDEX, &DHD_FPM_THRESHOLDS, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_0_INDEX, &RX_MIRRORING_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_TABLE", 1, CORE_0_INDEX, &DEBUG_PRINT_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_0_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_CFG_TABLE", 1, CORE_0_INDEX, &SCORE_CFG_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_0_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GDX_PARAMS_TABLE", 1, CORE_0_INDEX, &GDX_PARAMS_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_0_INDEX, &TX_MIRRORING_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_IDX", 1, CORE_0_INDEX, &CORE_IDX, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_0_INDEX, &DEBUG_PRINT_CORE_LOCK, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_0_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SRAM_DUMMY_STORE", 1, CORE_0_INDEX, &SRAM_DUMMY_STORE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_0_INDEX, &FW_ERROR_VECTOR_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_0_INDEX, &PARSER_KEY_BUILD_TABLE, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SHARED_DEBUG_BUFFER", 1, CORE_1_INDEX, &SHARED_DEBUG_BUFFER_1, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING0_STACK", 1, CORE_1_INDEX, &PROCESSING0_STACK_1, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING1_STACK", 1, CORE_1_INDEX, &PROCESSING1_STACK_1, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING2_STACK", 1, CORE_1_INDEX, &PROCESSING2_STACK_1, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING3_STACK", 1, CORE_1_INDEX, &PROCESSING3_STACK_1, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING4_STACK", 1, CORE_1_INDEX, &PROCESSING4_STACK_1, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING5_STACK", 1, CORE_1_INDEX, &PROCESSING5_STACK_1, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING6_STACK", 1, CORE_1_INDEX, &PROCESSING6_STACK_1, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_1_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_1, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING7_STACK", 1, CORE_1_INDEX, &PROCESSING7_STACK_1, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_FLOW_TABLE", 1, CORE_1_INDEX, &RX_FLOW_TABLE_1, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "POLICER_PARAMS_TABLE", 1, CORE_1_INDEX, &POLICER_PARAMS_TABLE_1, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_1_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_1, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_1_INDEX, &CPU_REASON_TO_METER_TABLE_1, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_1_INDEX, &INGRESS_FILTER_PROFILE_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_TABLE", 1, CORE_1_INDEX, &VPORT_CFG_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "MUTEX_TABLE", 1, CORE_1_INDEX, &MUTEX_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_1_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_1, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_GEN_PARAM", 1, CORE_1_INDEX, &SPDTEST_GEN_PARAM_1, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_1_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_1, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_TABLE", 1, CORE_1_INDEX, &RX_MIRRORING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "DOS_DROP_REASONS_CFG", 1, CORE_1_INDEX, &DOS_DROP_REASONS_CFG_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_1_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "IS_QEMU_MODE_TABLE", 1, CORE_1_INDEX, &IS_QEMU_MODE_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_1_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_1_INDEX, &LOOPBACK_QUEUE_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_1_INDEX, &LOOPBACK_WAN_FLOW_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_ID_TABLE", 1, CORE_1_INDEX, &CORE_ID_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_EX_TABLE", 1, CORE_1_INDEX, &VPORT_CFG_EX_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "MAC_TYPE", 1, CORE_1_INDEX, &MAC_TYPE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PADDING_ZERO_BUFFER", 1, CORE_1_INDEX, &PADDING_ZERO_BUFFER_1, 7, 1, 1 },
#endif
#if defined BCM33943
	{ "SYSTEM_CONFIGURATION", 1, CORE_1_INDEX, &SYSTEM_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_1_INDEX, &CPU_METER_TO_POLICER_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_1_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_1, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_STATUS_TABLE", 1, CORE_1_INDEX, &BUFMNG_STATUS_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RADIO_CFG", 1, CORE_1_INDEX, &DHD_RADIO_CFG_1, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_1_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "PRINTR_CNTR", 1, CORE_1_INDEX, &PRINTR_CNTR_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_HW_CFG", 1, CORE_1_INDEX, &DHD_HW_CFG_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "EPSRAM_BASE", 1, CORE_1_INDEX, &EPSRAM_BASE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_1_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_1, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_1_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "CSO_DISABLE", 1, CORE_1_INDEX, &CSO_DISABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_1_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_1_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_1_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_1_INDEX, &BITS_CALC_MASKS_TABLE_1, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_1_INDEX, &PROCESSING_CSO_STAT_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_1_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_GLOBAL_CFG", 1, CORE_1_INDEX, &FPM_GLOBAL_CFG_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TASK_IDX", 1, CORE_1_INDEX, &TASK_IDX_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_FPM_THRESHOLDS", 1, CORE_1_INDEX, &DHD_FPM_THRESHOLDS_1, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_1_INDEX, &RX_MIRRORING_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_TABLE", 1, CORE_1_INDEX, &DEBUG_PRINT_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_1_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_1, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_CFG_TABLE", 1, CORE_1_INDEX, &SCORE_CFG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_1_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GDX_PARAMS_TABLE", 1, CORE_1_INDEX, &GDX_PARAMS_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_1_INDEX, &TX_MIRRORING_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_IDX", 1, CORE_1_INDEX, &CORE_IDX_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_1_INDEX, &DEBUG_PRINT_CORE_LOCK_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_1_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SRAM_DUMMY_STORE", 1, CORE_1_INDEX, &SRAM_DUMMY_STORE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_1_INDEX, &FW_ERROR_VECTOR_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_1_INDEX, &PARSER_KEY_BUILD_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CRYPTO_SESSION_PARAMS_TABLE", 1, CORE_2_INDEX, &CRYPTO_SESSION_PARAMS_TABLE_2, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_FLOW_TABLE", 1, CORE_2_INDEX, &RX_FLOW_TABLE_2, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "SHARED_DEBUG_BUFFER", 1, CORE_2_INDEX, &SHARED_DEBUG_BUFFER_2, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING0_STACK", 1, CORE_2_INDEX, &PROCESSING0_STACK_2, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING1_STACK", 1, CORE_2_INDEX, &PROCESSING1_STACK_2, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING2_STACK", 1, CORE_2_INDEX, &PROCESSING2_STACK_2, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING3_STACK", 1, CORE_2_INDEX, &PROCESSING3_STACK_2, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING4_STACK", 1, CORE_2_INDEX, &PROCESSING4_STACK_2, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_2_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_2, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING5_STACK", 1, CORE_2_INDEX, &PROCESSING5_STACK_2, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING6_STACK", 1, CORE_2_INDEX, &PROCESSING6_STACK_2, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING7_STACK", 1, CORE_2_INDEX, &PROCESSING7_STACK_2, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "POLICER_PARAMS_TABLE", 1, CORE_2_INDEX, &POLICER_PARAMS_TABLE_2, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_2_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_2_INDEX, &CPU_REASON_TO_METER_TABLE_2, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_2_INDEX, &INGRESS_FILTER_PROFILE_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_TABLE", 1, CORE_2_INDEX, &VPORT_CFG_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "MUTEX_TABLE", 1, CORE_2_INDEX, &MUTEX_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPU_REQUEST_UPDATE_FIFO_TABLE", 1, CORE_2_INDEX, &SPU_REQUEST_UPDATE_FIFO_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_2_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_GEN_PARAM", 1, CORE_2_INDEX, &SPDTEST_GEN_PARAM_2, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SPU_RESPONSE_STACK", 1, CORE_2_INDEX, &SPU_RESPONSE_STACK_2, 96, 1, 1 },
#endif
#if defined BCM33943
	{ "SPU_RESPONSE_SCRATCHPAD", 1, CORE_2_INDEX, &SPU_RESPONSE_SCRATCHPAD_2, 18, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_2_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_2_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_2, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "SPU_REQUEST_STACK", 1, CORE_2_INDEX, &SPU_REQUEST_STACK_2, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "SPU_REQUEST_PD_FIFO_TABLE", 1, CORE_2_INDEX, &SPU_REQUEST_PD_FIFO_TABLE_2, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "SPU_REQUEST_PREPEND", 1, CORE_2_INDEX, &SPU_REQUEST_PREPEND_2, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_TABLE", 1, CORE_2_INDEX, &RX_MIRRORING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "DOS_DROP_REASONS_CFG", 1, CORE_2_INDEX, &DOS_DROP_REASONS_CFG_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CRYPTO_REQUEST_SESSION_STATS_SCRATCH", 1, CORE_2_INDEX, &CRYPTO_REQUEST_SESSION_STATS_SCRATCH_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CRYPTO_RESPONSE_SESSION_STATS_SCRATCH", 1, CORE_2_INDEX, &CRYPTO_RESPONSE_SESSION_STATS_SCRATCH_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_2_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "IS_QEMU_MODE_TABLE", 1, CORE_2_INDEX, &IS_QEMU_MODE_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_2_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_2_INDEX, &LOOPBACK_QUEUE_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_2_INDEX, &LOOPBACK_WAN_FLOW_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_ID_TABLE", 1, CORE_2_INDEX, &CORE_ID_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_EX_TABLE", 1, CORE_2_INDEX, &VPORT_CFG_EX_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "MAC_TYPE", 1, CORE_2_INDEX, &MAC_TYPE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PADDING_ZERO_BUFFER", 1, CORE_2_INDEX, &PADDING_ZERO_BUFFER_2, 7, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_2_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPU_RESPONSE_PARAMS_TABLE", 1, CORE_2_INDEX, &SPU_RESPONSE_PARAMS_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SYSTEM_CONFIGURATION", 1, CORE_2_INDEX, &SYSTEM_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPU_OFFLOAD_PARAMS_TABLE", 1, CORE_2_INDEX, &SPU_OFFLOAD_PARAMS_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPU_RESPONSE_DISPATCHER_CREDIT_TABLE", 1, CORE_2_INDEX, &SPU_RESPONSE_DISPATCHER_CREDIT_TABLE_2, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "EPSRAM_BASE", 1, CORE_2_INDEX, &EPSRAM_BASE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_2_INDEX, &PARSER_KEY_BUILD_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPU_OFFLOAD_SCRATCHPAD", 1, CORE_2_INDEX, &SPU_OFFLOAD_SCRATCHPAD_2, 9, 1, 1 },
#endif
#if defined BCM33943
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_2_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_2, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_2_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_2_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_2_INDEX, &CPU_METER_TO_POLICER_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_2_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_2, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_STATUS_TABLE", 1, CORE_2_INDEX, &BUFMNG_STATUS_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RADIO_CFG", 1, CORE_2_INDEX, &DHD_RADIO_CFG_2, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_2_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "PRINTR_CNTR", 1, CORE_2_INDEX, &PRINTR_CNTR_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_HW_CFG", 1, CORE_2_INDEX, &DHD_HW_CFG_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_2_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_CFG_TABLE", 1, CORE_2_INDEX, &SCORE_CFG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_2_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "CSO_DISABLE", 1, CORE_2_INDEX, &CSO_DISABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_GLOBAL_CFG", 1, CORE_2_INDEX, &FPM_GLOBAL_CFG_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TASK_IDX", 1, CORE_2_INDEX, &TASK_IDX_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_2_INDEX, &BITS_CALC_MASKS_TABLE_2, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_2_INDEX, &PROCESSING_CSO_STAT_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_2_INDEX, &RX_MIRRORING_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_FPM_THRESHOLDS", 1, CORE_2_INDEX, &DHD_FPM_THRESHOLDS_2, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_2_INDEX, &TX_MIRRORING_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_TABLE", 1, CORE_2_INDEX, &DEBUG_PRINT_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_2_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "GDX_PARAMS_TABLE", 1, CORE_2_INDEX, &GDX_PARAMS_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_IDX", 1, CORE_2_INDEX, &CORE_IDX_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_2_INDEX, &DEBUG_PRINT_CORE_LOCK_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_2_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SRAM_DUMMY_STORE", 1, CORE_2_INDEX, &SRAM_DUMMY_STORE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_2_INDEX, &FW_ERROR_VECTOR_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_2_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_2, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SHARED_DEBUG_BUFFER", 1, CORE_3_INDEX, &SHARED_DEBUG_BUFFER_3, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING0_STACK", 1, CORE_3_INDEX, &PROCESSING0_STACK_3, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING1_STACK", 1, CORE_3_INDEX, &PROCESSING1_STACK_3, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING2_STACK", 1, CORE_3_INDEX, &PROCESSING2_STACK_3, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING3_STACK", 1, CORE_3_INDEX, &PROCESSING3_STACK_3, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING4_STACK", 1, CORE_3_INDEX, &PROCESSING4_STACK_3, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING5_STACK", 1, CORE_3_INDEX, &PROCESSING5_STACK_3, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING6_STACK", 1, CORE_3_INDEX, &PROCESSING6_STACK_3, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_3_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_3, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING7_STACK", 1, CORE_3_INDEX, &PROCESSING7_STACK_3, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_FLOW_TABLE", 1, CORE_3_INDEX, &RX_FLOW_TABLE_3, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "POLICER_PARAMS_TABLE", 1, CORE_3_INDEX, &POLICER_PARAMS_TABLE_3, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_SDR_DB_TABLE", 1, CORE_3_INDEX, &SCORE_SDR_DB_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_3_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_3_INDEX, &CPU_REASON_TO_METER_TABLE_3, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_3_INDEX, &INGRESS_FILTER_PROFILE_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_TIMER", 1, CORE_3_INDEX, &GENERAL_TIMER_3, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "DATA_TRACE_UPDATE_FIFO_TABLE", 1, CORE_3_INDEX, &DATA_TRACE_UPDATE_FIFO_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "DATA_TRACE_SCRATCHPAD", 1, CORE_3_INDEX, &DATA_TRACE_SCRATCHPAD_3, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_TABLE", 1, CORE_3_INDEX, &VPORT_CFG_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "MUTEX_TABLE", 1, CORE_3_INDEX, &MUTEX_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_3_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_GEN_PARAM", 1, CORE_3_INDEX, &SPDTEST_GEN_PARAM_3, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_TIMER_STACK", 1, CORE_3_INDEX, &GENERAL_TIMER_STACK_3, 72, 1, 1 },
#endif
#if defined BCM33943
	{ "SYSTEM_CONFIGURATION", 1, CORE_3_INDEX, &SYSTEM_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_3_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_3_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_3, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_3_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_3, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_TABLE", 1, CORE_3_INDEX, &RX_MIRRORING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "DOS_DROP_REASONS_CFG", 1, CORE_3_INDEX, &DOS_DROP_REASONS_CFG_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DATA_TRACE_PD_FIFO_TABLE", 1, CORE_3_INDEX, &DATA_TRACE_PD_FIFO_TABLE_3, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_3_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_3_INDEX, &GENERAL_TIMER_ACTION_VEC_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_3_INDEX, &LOOPBACK_QUEUE_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "IS_QEMU_MODE_TABLE", 1, CORE_3_INDEX, &IS_QEMU_MODE_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_3_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_EX_TABLE", 1, CORE_3_INDEX, &VPORT_CFG_EX_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_3_INDEX, &LOOPBACK_WAN_FLOW_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_ID_TABLE", 1, CORE_3_INDEX, &CORE_ID_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PADDING_ZERO_BUFFER", 1, CORE_3_INDEX, &PADDING_ZERO_BUFFER_3, 7, 1, 1 },
#endif
#if defined BCM33943
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_3_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_3, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "DATA_TRACE_STACK", 1, CORE_3_INDEX, &DATA_TRACE_STACK_3, 48, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_3_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "EPSRAM_BASE", 1, CORE_3_INDEX, &EPSRAM_BASE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_3_INDEX, &CPU_METER_TO_POLICER_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_STATUS_TABLE", 1, CORE_3_INDEX, &BUFMNG_STATUS_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RADIO_CFG", 1, CORE_3_INDEX, &DHD_RADIO_CFG_3, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_HW_CFG", 1, CORE_3_INDEX, &DHD_HW_CFG_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_3_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_INTERRUPT_ID_DDR_ADDR", 1, CORE_3_INDEX, &SCORE_INTERRUPT_ID_DDR_ADDR_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_3_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "PRINTR_CNTR", 1, CORE_3_INDEX, &PRINTR_CNTR_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_GLOBAL_CFG", 1, CORE_3_INDEX, &FPM_GLOBAL_CFG_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_3_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_3_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "CSO_DISABLE", 1, CORE_3_INDEX, &CSO_DISABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_3_INDEX, &PROCESSING_CSO_STAT_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TASK_IDX", 1, CORE_3_INDEX, &TASK_IDX_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_FPM_THRESHOLDS", 1, CORE_3_INDEX, &DHD_FPM_THRESHOLDS_3, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_3_INDEX, &RX_MIRRORING_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_3_INDEX, &BITS_CALC_MASKS_TABLE_3, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_TABLE", 1, CORE_3_INDEX, &DEBUG_PRINT_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_3_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_CFG_TABLE", 1, CORE_3_INDEX, &SCORE_CFG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_COALESCING_TABLE", 1, CORE_3_INDEX, &SCORE_COALESCING_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MAC_TYPE", 1, CORE_3_INDEX, &MAC_TYPE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_MSG_RING_DESCRIPTOR_TABLE", 1, CORE_3_INDEX, &SCORE_MSG_RING_DESCRIPTOR_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GDX_PARAMS_TABLE", 1, CORE_3_INDEX, &GDX_PARAMS_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_3_INDEX, &TX_MIRRORING_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_3_INDEX, &FW_ERROR_VECTOR_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_IDX", 1, CORE_3_INDEX, &CORE_IDX_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_3_INDEX, &DEBUG_PRINT_CORE_LOCK_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_3_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SRAM_DUMMY_STORE", 1, CORE_3_INDEX, &SRAM_DUMMY_STORE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_3_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_QSTAT_RING_DESCRIPTOR_TABLE", 1, CORE_3_INDEX, &SCORE_QSTAT_RING_DESCRIPTOR_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_BNL_RING_DESCRIPTOR_TABLE", 1, CORE_3_INDEX, &SCORE_BNL_RING_DESCRIPTOR_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_3_INDEX, &PARSER_KEY_BUILD_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TCPSPDTEST_STREAM_TABLE", 1, CORE_4_INDEX, &TCPSPDTEST_STREAM_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_4_INDEX, &CPU_REASON_TO_METER_TABLE_4, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "TCPSPDTEST_SCRATCHPAD", 1, CORE_4_INDEX, &TCPSPDTEST_SCRATCHPAD_4, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_FLOW_TABLE", 1, CORE_4_INDEX, &RX_FLOW_TABLE_4, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING0_STACK", 1, CORE_4_INDEX, &PROCESSING0_STACK_4, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_4_TASKS_PACKET_BUFFER", 1, CORE_4_INDEX, &PROCESSING_4_TASKS_PACKET_BUFFER_4, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "PKTGEN_TX_STREAM_TABLE", 1, CORE_4_INDEX, &PKTGEN_TX_STREAM_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDSVC_GEN0_STACK", 1, CORE_4_INDEX, &SPDSVC_GEN0_STACK_4, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "POLICER_PARAMS_TABLE", 1, CORE_4_INDEX, &POLICER_PARAMS_TABLE_4, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING1_STACK", 1, CORE_4_INDEX, &PROCESSING1_STACK_4, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "SHARED_DEBUG_BUFFER", 1, CORE_4_INDEX, &SHARED_DEBUG_BUFFER_4, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING2_STACK", 1, CORE_4_INDEX, &PROCESSING2_STACK_4, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING3_STACK", 1, CORE_4_INDEX, &PROCESSING3_STACK_4, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PKTGEN_SBPM_HDR_BNS", 1, CORE_4_INDEX, &PKTGEN_SBPM_HDR_BNS_4, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_4_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_4_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_4, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "UDPSPDT_STREAM_RX_STAT_TABLE", 1, CORE_4_INDEX, &UDPSPDT_STREAM_RX_STAT_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDSVC_GEN1_STACK", 1, CORE_4_INDEX, &SPDSVC_GEN1_STACK_4, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "UDPSPDT_TX_PARAMS_TABLE", 1, CORE_4_INDEX, &UDPSPDT_TX_PARAMS_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "TCPSPDTEST_UPLOAD_TIMER_STACK", 1, CORE_4_INDEX, &TCPSPDTEST_UPLOAD_TIMER_STACK_4, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDSVC_ANALYZER_STACK", 1, CORE_4_INDEX, &SPDSVC_ANALYZER_STACK_4, 176, 1, 1 },
#endif
#if defined BCM33943
	{ "PKTGEN_TX_STREAM_SCRATCH_TABLE", 1, CORE_4_INDEX, &PKTGEN_TX_STREAM_SCRATCH_TABLE_4, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_TABLE", 1, CORE_4_INDEX, &RX_MIRRORING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "DOS_DROP_REASONS_CFG", 1, CORE_4_INDEX, &DOS_DROP_REASONS_CFG_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "UDPSPDT_STREAM_TX_STAT_TABLE", 1, CORE_4_INDEX, &UDPSPDT_STREAM_TX_STAT_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_4_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDSVC_TCPSPDTEST_COMMON_TABLE", 1, CORE_4_INDEX, &SPDSVC_TCPSPDTEST_COMMON_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TCPSPDTEST_UPLOAD_STACK", 1, CORE_4_INDEX, &TCPSPDTEST_UPLOAD_STACK_4, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "TCPSPDTEST_DOWNLOAD_STACK", 1, CORE_4_INDEX, &TCPSPDTEST_DOWNLOAD_STACK_4, 144, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_4_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_GEN_PARAM", 1, CORE_4_INDEX, &SPDTEST_GEN_PARAM_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_4_INDEX, &LOOPBACK_QUEUE_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "IS_QEMU_MODE_TABLE", 1, CORE_4_INDEX, &IS_QEMU_MODE_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_4_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_4_INDEX, &PARSER_KEY_BUILD_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_4_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_4, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_EX_TABLE", 1, CORE_4_INDEX, &VPORT_CFG_EX_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_4_INDEX, &LOOPBACK_WAN_FLOW_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_ID_TABLE", 1, CORE_4_INDEX, &CORE_ID_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_TABLE", 1, CORE_4_INDEX, &VPORT_CFG_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "MUTEX_TABLE", 1, CORE_4_INDEX, &MUTEX_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_4_INDEX, &INGRESS_FILTER_PROFILE_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_4_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_STATUS_TABLE", 1, CORE_4_INDEX, &BUFMNG_STATUS_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDSVC_ANALYZER_UPDATE_FIFO_TABLE", 1, CORE_4_INDEX, &SPDSVC_ANALYZER_UPDATE_FIFO_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDSVC_ANALYZER_PD_FIFO_TABLE", 1, CORE_4_INDEX, &SPDSVC_ANALYZER_PD_FIFO_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDSVC_GEN_PARAMS_TABLE", 1, CORE_4_INDEX, &SPDSVC_GEN_PARAMS_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "EPSRAM_BASE", 1, CORE_4_INDEX, &EPSRAM_BASE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TCPSPDTEST_DOWNLOAD_UPDATE_FIFO_TABLE", 1, CORE_4_INDEX, &TCPSPDTEST_DOWNLOAD_UPDATE_FIFO_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "TCPSPDTEST_DOWNLOAD_PD_FIFO_TABLE", 1, CORE_4_INDEX, &TCPSPDTEST_DOWNLOAD_PD_FIFO_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "PADDING_ZERO_BUFFER", 1, CORE_4_INDEX, &PADDING_ZERO_BUFFER_4, 7, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_4_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TCPSPDTEST_UPLOAD_UPDATE_FIFO_TABLE", 1, CORE_4_INDEX, &TCPSPDTEST_UPLOAD_UPDATE_FIFO_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "TCPSPDTEST_UPLOAD_PD_FIFO_TABLE", 1, CORE_4_INDEX, &TCPSPDTEST_UPLOAD_PD_FIFO_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RADIO_CFG", 1, CORE_4_INDEX, &DHD_RADIO_CFG_4, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "TCPSPDTEST_ENGINE_GLOBAL_TABLE", 1, CORE_4_INDEX, &TCPSPDTEST_ENGINE_GLOBAL_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_4_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SYSTEM_CONFIGURATION", 1, CORE_4_INDEX, &SYSTEM_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_4_INDEX, &CPU_METER_TO_POLICER_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_HW_CFG", 1, CORE_4_INDEX, &DHD_HW_CFG_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_4_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_4_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_4, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_4_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "PRINTR_CNTR", 1, CORE_4_INDEX, &PRINTR_CNTR_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PKTGEN_SBPM_EXTS", 1, CORE_4_INDEX, &PKTGEN_SBPM_EXTS_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_4_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "CSO_DISABLE", 1, CORE_4_INDEX, &CSO_DISABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PKTGEN_SBPM_PREALLOC", 1, CORE_4_INDEX, &PKTGEN_SBPM_PREALLOC_4, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDSVC_GEN_DISPATCHER_CREDIT_TABLE", 1, CORE_4_INDEX, &SPDSVC_GEN_DISPATCHER_CREDIT_TABLE_4, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "TASK_IDX", 1, CORE_4_INDEX, &TASK_IDX_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PKTGEN_FPM_UG_MGMT", 1, CORE_4_INDEX, &PKTGEN_FPM_UG_MGMT_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_4_INDEX, &RX_MIRRORING_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_CFG_TABLE", 1, CORE_4_INDEX, &SCORE_CFG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_GLOBAL_CFG", 1, CORE_4_INDEX, &FPM_GLOBAL_CFG_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_4_INDEX, &TX_MIRRORING_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_4_INDEX, &BITS_CALC_MASKS_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "TCPSPDTEST_DOWNLOAD_DISPATCHER_CREDIT_TABLE", 1, CORE_4_INDEX, &TCPSPDTEST_DOWNLOAD_DISPATCHER_CREDIT_TABLE_4, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "MAC_TYPE", 1, CORE_4_INDEX, &MAC_TYPE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_IDX", 1, CORE_4_INDEX, &CORE_IDX_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_4_INDEX, &DEBUG_PRINT_CORE_LOCK_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TCPSPDTEST_UPLOAD_DISPATCHER_CREDIT_TABLE", 1, CORE_4_INDEX, &TCPSPDTEST_UPLOAD_DISPATCHER_CREDIT_TABLE_4, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_4_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SRAM_DUMMY_STORE", 1, CORE_4_INDEX, &SRAM_DUMMY_STORE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TCPSPDTEST_UPLOAD_TIMER_DISPATCHER_CREDIT_TABLE", 1, CORE_4_INDEX, &TCPSPDTEST_UPLOAD_TIMER_DISPATCHER_CREDIT_TABLE_4, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_4_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_4_INDEX, &PROCESSING_CSO_STAT_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_FPM_THRESHOLDS", 1, CORE_4_INDEX, &DHD_FPM_THRESHOLDS_4, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "UDPSPDT_SCRATCH_TABLE", 1, CORE_4_INDEX, &UDPSPDT_SCRATCH_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PKTGEN_CURR_SBPM_HDR_PTR", 1, CORE_4_INDEX, &PKTGEN_CURR_SBPM_HDR_PTR_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "PKTGEN_NUM_OF_AVAIL_SBPM_HDRS", 1, CORE_4_INDEX, &PKTGEN_NUM_OF_AVAIL_SBPM_HDRS_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "PKTGEN_SBPM_END_PTR", 1, CORE_4_INDEX, &PKTGEN_SBPM_END_PTR_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_4_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PKTGEN_BBMSG_REPLY_SCRATCH", 1, CORE_4_INDEX, &PKTGEN_BBMSG_REPLY_SCRATCH_4, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_TABLE", 1, CORE_4_INDEX, &DEBUG_PRINT_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_4_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "GDX_PARAMS_TABLE", 1, CORE_4_INDEX, &GDX_PARAMS_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_4_INDEX, &FW_ERROR_VECTOR_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_TX_SCRATCHPAD", 1, CORE_5_INDEX, &CPU_TX_SCRATCHPAD_5, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "SHARED_DEBUG_BUFFER", 1, CORE_5_INDEX, &SHARED_DEBUG_BUFFER_5, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING0_STACK", 1, CORE_5_INDEX, &PROCESSING0_STACK_5, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING1_STACK", 1, CORE_5_INDEX, &PROCESSING1_STACK_5, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING2_STACK", 1, CORE_5_INDEX, &PROCESSING2_STACK_5, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING3_STACK", 1, CORE_5_INDEX, &PROCESSING3_STACK_5, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "REPO_TASKS_PACKET_BUFFER", 1, CORE_5_INDEX, &REPO_TASKS_PACKET_BUFFER_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_5_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_5, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING4_STACK", 1, CORE_5_INDEX, &PROCESSING4_STACK_5, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING5_STACK", 1, CORE_5_INDEX, &PROCESSING5_STACK_5, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING6_STACK", 1, CORE_5_INDEX, &PROCESSING6_STACK_5, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING7_STACK", 1, CORE_5_INDEX, &PROCESSING7_STACK_5, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_FLOW_TABLE", 1, CORE_5_INDEX, &RX_FLOW_TABLE_5, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_TX_FROM_ABS_STACK", 1, CORE_5_INDEX, &CPU_TX_FROM_ABS_STACK_5, 256, 1, 1 },
#endif
#if defined BCM33943
	{ "POLICER_PARAMS_TABLE", 1, CORE_5_INDEX, &POLICER_PARAMS_TABLE_5, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_5_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_5, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_5_INDEX, &CPU_REASON_TO_METER_TABLE_5, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RECYCLE_SRAM_PD_FIFO", 1, CORE_5_INDEX, &CPU_RECYCLE_SRAM_PD_FIFO_5, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_TX_FPM_STACK", 1, CORE_5_INDEX, &CPU_TX_FPM_STACK_5, 176, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RECYCLE_INTERRUPT_COALESCING_TABLE", 1, CORE_5_INDEX, &CPU_RECYCLE_INTERRUPT_COALESCING_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_5_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_5, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_TX_REPRO_STACK", 1, CORE_5_INDEX, &CPU_TX_REPRO_STACK_5, 176, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_5_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_TABLE", 1, CORE_5_INDEX, &RX_MIRRORING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "DOS_DROP_REASONS_CFG", 1, CORE_5_INDEX, &DOS_DROP_REASONS_CFG_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_5_INDEX, &PARSER_KEY_BUILD_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_GEN_PARAM", 1, CORE_5_INDEX, &SPDTEST_GEN_PARAM_5, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_5_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_5_INDEX, &GENERAL_TIMER_ACTION_VEC_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_TIMER", 1, CORE_5_INDEX, &GENERAL_TIMER_5, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_5_INDEX, &INGRESS_FILTER_PROFILE_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_TABLE", 1, CORE_5_INDEX, &VPORT_CFG_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_INT_INTERRUPT_SCRATCH", 1, CORE_5_INDEX, &CPU_INT_INTERRUPT_SCRATCH_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SG_CONTEXT_TABLE", 1, CORE_5_INDEX, &SG_CONTEXT_TABLE_5, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_5_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_5, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_5_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_5, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "SG_DESC_TABLE", 1, CORE_5_INDEX, &SG_DESC_TABLE_5, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_STATUS_TABLE", 1, CORE_5_INDEX, &BUFMNG_STATUS_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_TIMER_STACK", 1, CORE_5_INDEX, &GENERAL_TIMER_STACK_5, 72, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_5_INDEX, &CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_TX_ABS_TRANSMIT_PD", 1, CORE_5_INDEX, &CPU_TX_ABS_TRANSMIT_PD_5, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE", 1, CORE_5_INDEX, &CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_5, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "MUTEX_TABLE", 1, CORE_5_INDEX, &MUTEX_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RECYCLE_STACK", 1, CORE_5_INDEX, &CPU_RECYCLE_STACK_5, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_5_INDEX, &LOOPBACK_QUEUE_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "IS_QEMU_MODE_TABLE", 1, CORE_5_INDEX, &IS_QEMU_MODE_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_5_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_EX_TABLE", 1, CORE_5_INDEX, &VPORT_CFG_EX_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_5_INDEX, &LOOPBACK_WAN_FLOW_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_ID_TABLE", 1, CORE_5_INDEX, &CORE_ID_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PADDING_ZERO_BUFFER", 1, CORE_5_INDEX, &PADDING_ZERO_BUFFER_5, 7, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_5_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RADIO_CFG", 1, CORE_5_INDEX, &DHD_RADIO_CFG_5, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_FLOW_ENABLE_TABLE", 1, CORE_5_INDEX, &TX_FLOW_ENABLE_TABLE_5, 27, 1, 1 },
#endif
#if defined BCM33943
	{ "PRINTR_CNTR", 1, CORE_5_INDEX, &PRINTR_CNTR_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "EPSRAM_BASE", 1, CORE_5_INDEX, &EPSRAM_BASE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_5_INDEX, &CPU_METER_TO_POLICER_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_FLOW_ENCRYPT_TABLE", 1, CORE_5_INDEX, &TX_FLOW_ENCRYPT_TABLE_5, 27, 1, 1 },
#endif
#if defined BCM33943
	{ "CSO_DISABLE", 1, CORE_5_INDEX, &CSO_DISABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_5_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_5_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_IDX", 1, CORE_5_INDEX, &CORE_IDX_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_HW_CFG", 1, CORE_5_INDEX, &DHD_HW_CFG_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_5_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SYSTEM_CONFIGURATION", 1, CORE_5_INDEX, &SYSTEM_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "RING_CPU_TX_DESCRIPTOR_DATA_TABLE", 1, CORE_5_INDEX, &RING_CPU_TX_DESCRIPTOR_DATA_TABLE_5, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_TX_RING_DESCRIPTOR_TABLE", 1, CORE_5_INDEX, &CPU_TX_RING_DESCRIPTOR_TABLE_5, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_5_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_5_INDEX, &DEBUG_PRINT_CORE_LOCK_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_GLOBAL_CFG", 1, CORE_5_INDEX, &FPM_GLOBAL_CFG_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TASK_IDX", 1, CORE_5_INDEX, &TASK_IDX_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "QUEUE_THRESHOLD_VECTOR", 1, CORE_5_INDEX, &QUEUE_THRESHOLD_VECTOR_5, 5, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_5_INDEX, &RX_MIRRORING_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_5_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_5, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE", 1, CORE_5_INDEX, &CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_5, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_5_INDEX, &TX_MIRRORING_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_5_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MAC_TYPE", 1, CORE_5_INDEX, &MAC_TYPE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_5_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SRAM_DUMMY_STORE", 1, CORE_5_INDEX, &SRAM_DUMMY_STORE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "RING_CPU_TX_DESCRIPTOR_DATA_ABS_TABLE", 1, CORE_5_INDEX, &RING_CPU_TX_DESCRIPTOR_DATA_ABS_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_5_INDEX, &PROCESSING_CSO_STAT_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_FPM_THRESHOLDS", 1, CORE_5_INDEX, &DHD_FPM_THRESHOLDS_5, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_5_INDEX, &CPU_RECYCLE_RING_DESCRIPTOR_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_5_INDEX, &BITS_CALC_MASKS_TABLE_5, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE", 1, CORE_5_INDEX, &CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE_5, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RECYCLE_INTERRUPT_SCRATCH", 1, CORE_5_INDEX, &CPU_RECYCLE_INTERRUPT_SCRATCH_5, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_CFG_TABLE", 1, CORE_5_INDEX, &SCORE_CFG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_TABLE", 1, CORE_5_INDEX, &DEBUG_PRINT_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_5_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_5, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "GDX_PARAMS_TABLE", 1, CORE_5_INDEX, &GDX_PARAMS_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "REPROC2_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_5_INDEX, &REPROC2_TRANSMIT_TASK_WAKE_UP_BB_MSG_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CSO_2_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_5_INDEX, &CSO_2_TRANSMIT_TASK_WAKE_UP_BB_MSG_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE", 1, CORE_5_INDEX, &CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_TX_RING_INDICES_VALUES_TABLE", 1, CORE_5_INDEX, &CPU_TX_RING_INDICES_VALUES_TABLE_5, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_5_INDEX, &FW_ERROR_VECTOR_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_5_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RECYCLE_SHADOW_RD_IDX", 1, CORE_5_INDEX, &CPU_RECYCLE_SHADOW_RD_IDX_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RECYCLE_SHADOW_WR_IDX", 1, CORE_5_INDEX, &CPU_RECYCLE_SHADOW_WR_IDX_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RECYCLE_NEXT_PTR_TABLE", 1, CORE_5_INDEX, &CPU_RECYCLE_NEXT_PTR_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_COMPLETE_COMMON_RADIO_DATA", 1, CORE_6_INDEX, &DHD_COMPLETE_COMMON_RADIO_DATA_6, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_FLOW_TABLE", 1, CORE_6_INDEX, &RX_FLOW_TABLE_6, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "SHARED_DEBUG_BUFFER", 1, CORE_6_INDEX, &SHARED_DEBUG_BUFFER_6, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING0_STACK", 1, CORE_6_INDEX, &PROCESSING0_STACK_6, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING1_STACK", 1, CORE_6_INDEX, &PROCESSING1_STACK_6, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING2_STACK", 1, CORE_6_INDEX, &PROCESSING2_STACK_6, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING3_STACK", 1, CORE_6_INDEX, &PROCESSING3_STACK_6, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING4_STACK", 1, CORE_6_INDEX, &PROCESSING4_STACK_6, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_6_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_6, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING5_STACK", 1, CORE_6_INDEX, &PROCESSING5_STACK_6, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING6_STACK", 1, CORE_6_INDEX, &PROCESSING6_STACK_6, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING7_STACK", 1, CORE_6_INDEX, &PROCESSING7_STACK_6, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "POLICER_PARAMS_TABLE", 1, CORE_6_INDEX, &POLICER_PARAMS_TABLE_6, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_6_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_6_INDEX, &CPU_REASON_TO_METER_TABLE_6, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_6_INDEX, &INGRESS_FILTER_PROFILE_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_TABLE", 1, CORE_6_INDEX, &VPORT_CFG_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "MUTEX_TABLE", 1, CORE_6_INDEX, &MUTEX_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RX_COMPLETE_0_STACK", 1, CORE_6_INDEX, &DHD_RX_COMPLETE_0_STACK_6, 112, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_6_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RX_COMPLETE_1_STACK", 1, CORE_6_INDEX, &DHD_RX_COMPLETE_1_STACK_6, 112, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_DOORBELL_TX_COMPLETE_VALUE", 1, CORE_6_INDEX, &DHD_DOORBELL_TX_COMPLETE_VALUE_6, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RX_COMPLETE_2_STACK", 1, CORE_6_INDEX, &DHD_RX_COMPLETE_2_STACK_6, 112, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_DOORBELL_RX_COMPLETE_VALUE", 1, CORE_6_INDEX, &DHD_DOORBELL_RX_COMPLETE_VALUE_6, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_6_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_GEN_PARAM", 1, CORE_6_INDEX, &SPDTEST_GEN_PARAM_6, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_6_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_6, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_FPM_REPLY", 1, CORE_6_INDEX, &DHD_FPM_REPLY_6, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_6_INDEX, &DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_6, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE", 1, CORE_6_INDEX, &DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_TX_COMPLETE_FLOW_RING_BUFFER", 1, CORE_6_INDEX, &DHD_TX_COMPLETE_FLOW_RING_BUFFER_6, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE", 1, CORE_6_INDEX, &DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RX_POST_FLOW_RING_BUFFER", 1, CORE_6_INDEX, &DHD_RX_POST_FLOW_RING_BUFFER_6, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_TX_COMPLETE_0_STACK", 1, CORE_6_INDEX, &DHD_TX_COMPLETE_0_STACK_6, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_TX_COMPLETE_1_STACK", 1, CORE_6_INDEX, &DHD_TX_COMPLETE_1_STACK_6, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_TX_COMPLETE_2_STACK", 1, CORE_6_INDEX, &DHD_TX_COMPLETE_2_STACK_6, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_TABLE", 1, CORE_6_INDEX, &RX_MIRRORING_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "DOS_DROP_REASONS_CFG", 1, CORE_6_INDEX, &DOS_DROP_REASONS_CFG_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_6_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "IS_QEMU_MODE_TABLE", 1, CORE_6_INDEX, &IS_QEMU_MODE_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_6_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_6_INDEX, &LOOPBACK_QUEUE_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_6_INDEX, &LOOPBACK_WAN_FLOW_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_ID_TABLE", 1, CORE_6_INDEX, &CORE_ID_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_EX_TABLE", 1, CORE_6_INDEX, &VPORT_CFG_EX_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "MAC_TYPE", 1, CORE_6_INDEX, &MAC_TYPE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PADDING_ZERO_BUFFER", 1, CORE_6_INDEX, &PADDING_ZERO_BUFFER_6, 7, 1, 1 },
#endif
#if defined BCM33943
	{ "SYSTEM_CONFIGURATION", 1, CORE_6_INDEX, &SYSTEM_CONFIGURATION_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_6_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_6, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_STATUS_TABLE", 1, CORE_6_INDEX, &BUFMNG_STATUS_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_6_INDEX, &PARSER_KEY_BUILD_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RADIO_CFG", 1, CORE_6_INDEX, &DHD_RADIO_CFG_6, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_6_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "PRINTR_CNTR", 1, CORE_6_INDEX, &PRINTR_CNTR_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_HW_CFG", 1, CORE_6_INDEX, &DHD_HW_CFG_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "EPSRAM_BASE", 1, CORE_6_INDEX, &EPSRAM_BASE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_6_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_6, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_6_INDEX, &CPU_METER_TO_POLICER_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_DOORBELL_RX_POST_VALUE", 1, CORE_6_INDEX, &DHD_DOORBELL_RX_POST_VALUE_6, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_CPU_INT_ID", 1, CORE_6_INDEX, &DHD_CPU_INT_ID_6, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_6_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "CSO_DISABLE", 1, CORE_6_INDEX, &CSO_DISABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_GLOBAL_CFG", 1, CORE_6_INDEX, &FPM_GLOBAL_CFG_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_6_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RX_COMPLETE_FLOW_RING_BUFFER", 1, CORE_6_INDEX, &DHD_RX_COMPLETE_FLOW_RING_BUFFER_6, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_6_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_6_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_6_INDEX, &PROCESSING_CSO_STAT_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TASK_IDX", 1, CORE_6_INDEX, &TASK_IDX_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_6_INDEX, &BITS_CALC_MASKS_TABLE_6, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_FPM_THRESHOLDS", 1, CORE_6_INDEX, &DHD_FPM_THRESHOLDS_6, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_6_INDEX, &RX_MIRRORING_CONFIGURATION_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_TABLE", 1, CORE_6_INDEX, &DEBUG_PRINT_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_6_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_6_INDEX, &DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RX_POST_RING_SIZE", 1, CORE_6_INDEX, &DHD_RX_POST_RING_SIZE_6, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RX_COMPLETE_RING_SIZE", 1, CORE_6_INDEX, &DHD_RX_COMPLETE_RING_SIZE_6, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_TX_COMPLETE_RING_SIZE", 1, CORE_6_INDEX, &DHD_TX_COMPLETE_RING_SIZE_6, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_CFG_TABLE", 1, CORE_6_INDEX, &SCORE_CFG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_6_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GDX_PARAMS_TABLE", 1, CORE_6_INDEX, &GDX_PARAMS_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_6_INDEX, &TX_MIRRORING_CONFIGURATION_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_6_INDEX, &FW_ERROR_VECTOR_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_IDX", 1, CORE_6_INDEX, &CORE_IDX_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_6_INDEX, &DEBUG_PRINT_CORE_LOCK_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_6_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SRAM_DUMMY_STORE", 1, CORE_6_INDEX, &SRAM_DUMMY_STORE_6, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_MIRRORING_MINIFPM_PARAMS", 1, CORE_6_INDEX, &DHD_MIRRORING_MINIFPM_PARAMS_6, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "SHARED_DEBUG_BUFFER", 1, CORE_7_INDEX, &SHARED_DEBUG_BUFFER_7, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING0_STACK", 1, CORE_7_INDEX, &PROCESSING0_STACK_7, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING1_STACK", 1, CORE_7_INDEX, &PROCESSING1_STACK_7, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING2_STACK", 1, CORE_7_INDEX, &PROCESSING2_STACK_7, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING3_STACK", 1, CORE_7_INDEX, &PROCESSING3_STACK_7, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING4_STACK", 1, CORE_7_INDEX, &PROCESSING4_STACK_7, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_MCAST_2_TASKS_PACKET_BUFFER", 1, CORE_7_INDEX, &PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_7, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_7_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_7, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING5_STACK", 1, CORE_7_INDEX, &PROCESSING5_STACK_7, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING6_STACK", 1, CORE_7_INDEX, &PROCESSING6_STACK_7, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING7_STACK", 1, CORE_7_INDEX, &PROCESSING7_STACK_7, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "MULTICAST0_STACK", 1, CORE_7_INDEX, &MULTICAST0_STACK_7, 448, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_7_INDEX, &CPU_REASON_TO_METER_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "MULTICAST1_STACK", 1, CORE_7_INDEX, &MULTICAST1_STACK_7, 448, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_7_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_FLOW_TABLE", 1, CORE_7_INDEX, &RX_FLOW_TABLE_7, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "POLICER_PARAMS_TABLE", 1, CORE_7_INDEX, &POLICER_PARAMS_TABLE_7, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_7_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_7, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_TABLE", 1, CORE_7_INDEX, &RX_MIRRORING_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "DOS_DROP_REASONS_CFG", 1, CORE_7_INDEX, &DOS_DROP_REASONS_CFG_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_7_INDEX, &INGRESS_FILTER_PROFILE_TABLE_7, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_TABLE", 1, CORE_7_INDEX, &VPORT_CFG_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "MUTEX_TABLE", 1, CORE_7_INDEX, &MUTEX_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_7_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_7, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_GEN_PARAM", 1, CORE_7_INDEX, &SPDTEST_GEN_PARAM_7, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_7_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "MCAST_MAX_REPLICATION_FLAG_TABLE", 1, CORE_7_INDEX, &MCAST_MAX_REPLICATION_FLAG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_7_INDEX, &LOOPBACK_QUEUE_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "IS_QEMU_MODE_TABLE", 1, CORE_7_INDEX, &IS_QEMU_MODE_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_7_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_7_INDEX, &PARSER_KEY_BUILD_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_7_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_7, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_EX_TABLE", 1, CORE_7_INDEX, &VPORT_CFG_EX_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_7_INDEX, &LOOPBACK_WAN_FLOW_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_ID_TABLE", 1, CORE_7_INDEX, &CORE_ID_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PADDING_ZERO_BUFFER", 1, CORE_7_INDEX, &PADDING_ZERO_BUFFER_7, 7, 1, 1 },
#endif
#if defined BCM33943
	{ "SYSTEM_CONFIGURATION", 1, CORE_7_INDEX, &SYSTEM_CONFIGURATION_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_STATUS_TABLE", 1, CORE_7_INDEX, &BUFMNG_STATUS_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RADIO_CFG", 1, CORE_7_INDEX, &DHD_RADIO_CFG_7, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_7_INDEX, &CPU_METER_TO_POLICER_TABLE_7, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_HW_CFG", 1, CORE_7_INDEX, &DHD_HW_CFG_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "EPSRAM_BASE", 1, CORE_7_INDEX, &EPSRAM_BASE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_7_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_7, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_7_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "PRINTR_CNTR", 1, CORE_7_INDEX, &PRINTR_CNTR_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_7_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_7, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_7_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_7_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_7_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "CSO_DISABLE", 1, CORE_7_INDEX, &CSO_DISABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_GLOBAL_CFG", 1, CORE_7_INDEX, &FPM_GLOBAL_CFG_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_7_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_7_INDEX, &BITS_CALC_MASKS_TABLE_7, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_7_INDEX, &PROCESSING_CSO_STAT_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TASK_IDX", 1, CORE_7_INDEX, &TASK_IDX_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_FPM_THRESHOLDS", 1, CORE_7_INDEX, &DHD_FPM_THRESHOLDS_7, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_7_INDEX, &RX_MIRRORING_CONFIGURATION_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_TABLE", 1, CORE_7_INDEX, &DEBUG_PRINT_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_7_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_7, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_CFG_TABLE", 1, CORE_7_INDEX, &SCORE_CFG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_7_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GDX_PARAMS_TABLE", 1, CORE_7_INDEX, &GDX_PARAMS_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_7_INDEX, &TX_MIRRORING_CONFIGURATION_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MAC_TYPE", 1, CORE_7_INDEX, &MAC_TYPE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_IDX", 1, CORE_7_INDEX, &CORE_IDX_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_7_INDEX, &DEBUG_PRINT_CORE_LOCK_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_7_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SRAM_DUMMY_STORE", 1, CORE_7_INDEX, &SRAM_DUMMY_STORE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_7_INDEX, &FW_ERROR_VECTOR_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MULTICAST_KEY_MASK", 1, CORE_7_INDEX, &MULTICAST_KEY_MASK_7, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SHARED_DEBUG_BUFFER", 1, CORE_8_INDEX, &SHARED_DEBUG_BUFFER_8, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING0_STACK", 1, CORE_8_INDEX, &PROCESSING0_STACK_8, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING1_STACK", 1, CORE_8_INDEX, &PROCESSING1_STACK_8, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING2_STACK", 1, CORE_8_INDEX, &PROCESSING2_STACK_8, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING3_STACK", 1, CORE_8_INDEX, &PROCESSING3_STACK_8, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING4_STACK", 1, CORE_8_INDEX, &PROCESSING4_STACK_8, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_MCAST_2_TASKS_PACKET_BUFFER", 1, CORE_8_INDEX, &PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_8, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_8_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_8, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING5_STACK", 1, CORE_8_INDEX, &PROCESSING5_STACK_8, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING6_STACK", 1, CORE_8_INDEX, &PROCESSING6_STACK_8, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING7_STACK", 1, CORE_8_INDEX, &PROCESSING7_STACK_8, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "MULTICAST0_STACK", 1, CORE_8_INDEX, &MULTICAST0_STACK_8, 448, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_8_INDEX, &CPU_REASON_TO_METER_TABLE_8, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "MULTICAST1_STACK", 1, CORE_8_INDEX, &MULTICAST1_STACK_8, 448, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_8_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_8, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_FLOW_TABLE", 1, CORE_8_INDEX, &RX_FLOW_TABLE_8, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "POLICER_PARAMS_TABLE", 1, CORE_8_INDEX, &POLICER_PARAMS_TABLE_8, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_8_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_8, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_TABLE", 1, CORE_8_INDEX, &RX_MIRRORING_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "DOS_DROP_REASONS_CFG", 1, CORE_8_INDEX, &DOS_DROP_REASONS_CFG_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_8_INDEX, &INGRESS_FILTER_PROFILE_TABLE_8, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_TABLE", 1, CORE_8_INDEX, &VPORT_CFG_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "MUTEX_TABLE", 1, CORE_8_INDEX, &MUTEX_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_8_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_8, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_GEN_PARAM", 1, CORE_8_INDEX, &SPDTEST_GEN_PARAM_8, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_8_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "MCAST_MAX_REPLICATION_FLAG_TABLE", 1, CORE_8_INDEX, &MCAST_MAX_REPLICATION_FLAG_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_8_INDEX, &LOOPBACK_QUEUE_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "IS_QEMU_MODE_TABLE", 1, CORE_8_INDEX, &IS_QEMU_MODE_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_8_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_8_INDEX, &PARSER_KEY_BUILD_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_8_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_8, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_CFG_EX_TABLE", 1, CORE_8_INDEX, &VPORT_CFG_EX_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_8_INDEX, &LOOPBACK_WAN_FLOW_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_ID_TABLE", 1, CORE_8_INDEX, &CORE_ID_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PADDING_ZERO_BUFFER", 1, CORE_8_INDEX, &PADDING_ZERO_BUFFER_8, 7, 1, 1 },
#endif
#if defined BCM33943
	{ "SYSTEM_CONFIGURATION", 1, CORE_8_INDEX, &SYSTEM_CONFIGURATION_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_STATUS_TABLE", 1, CORE_8_INDEX, &BUFMNG_STATUS_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RADIO_CFG", 1, CORE_8_INDEX, &DHD_RADIO_CFG_8, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_8_INDEX, &CPU_METER_TO_POLICER_TABLE_8, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_HW_CFG", 1, CORE_8_INDEX, &DHD_HW_CFG_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "EPSRAM_BASE", 1, CORE_8_INDEX, &EPSRAM_BASE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_8_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_8, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_8_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "PRINTR_CNTR", 1, CORE_8_INDEX, &PRINTR_CNTR_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_8_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_8, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_8_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_8_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_8_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "CSO_DISABLE", 1, CORE_8_INDEX, &CSO_DISABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_GLOBAL_CFG", 1, CORE_8_INDEX, &FPM_GLOBAL_CFG_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_8_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_8_INDEX, &BITS_CALC_MASKS_TABLE_8, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_8_INDEX, &PROCESSING_CSO_STAT_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TASK_IDX", 1, CORE_8_INDEX, &TASK_IDX_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_FPM_THRESHOLDS", 1, CORE_8_INDEX, &DHD_FPM_THRESHOLDS_8, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_8_INDEX, &RX_MIRRORING_CONFIGURATION_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_TABLE", 1, CORE_8_INDEX, &DEBUG_PRINT_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_8_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_8, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "SCORE_CFG_TABLE", 1, CORE_8_INDEX, &SCORE_CFG_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_8_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GDX_PARAMS_TABLE", 1, CORE_8_INDEX, &GDX_PARAMS_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_8_INDEX, &TX_MIRRORING_CONFIGURATION_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MAC_TYPE", 1, CORE_8_INDEX, &MAC_TYPE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_IDX", 1, CORE_8_INDEX, &CORE_IDX_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_8_INDEX, &DEBUG_PRINT_CORE_LOCK_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_8_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SRAM_DUMMY_STORE", 1, CORE_8_INDEX, &SRAM_DUMMY_STORE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_8_INDEX, &FW_ERROR_VECTOR_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MULTICAST_KEY_MASK", 1, CORE_8_INDEX, &MULTICAST_KEY_MASK_8, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_AUX_INFO_CACHE_TABLE", 1, CORE_9_INDEX, &DHD_AUX_INFO_CACHE_TABLE_9, 48, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_TX_COALESCE_BUFFER", 1, CORE_9_INDEX, &DHD_TX_COALESCE_BUFFER_9, 384, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_TIMER", 1, CORE_9_INDEX, &GENERAL_TIMER_9, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_FLOW_RING_CACHE_CTX_TABLE", 1, CORE_9_INDEX, &DHD_FLOW_RING_CACHE_CTX_TABLE_9, 48, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_L2_HEADER", 1, CORE_9_INDEX, &DHD_L2_HEADER_9, 192, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_9_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_9, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RADIO_CFG", 1, CORE_9_INDEX, &DHD_RADIO_CFG_9, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_POST_COMMON_RADIO_DATA", 1, CORE_9_INDEX, &DHD_POST_COMMON_RADIO_DATA_9, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_TX_POST_0_STACK", 1, CORE_9_INDEX, &DHD_TX_POST_0_STACK_9, 176, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_CPU_INT_ID", 1, CORE_9_INDEX, &DHD_CPU_INT_ID_9, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_TIMER_STACK", 1, CORE_9_INDEX, &DHD_TIMER_STACK_9, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_TX_POST_UPDATE_FIFO_STACK", 1, CORE_9_INDEX, &DHD_TX_POST_UPDATE_FIFO_STACK_9, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "SHARED_DEBUG_BUFFER", 1, CORE_9_INDEX, &SHARED_DEBUG_BUFFER_9, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_DOORBELL_TX_POST_VALUE", 1, CORE_9_INDEX, &DHD_DOORBELL_TX_POST_VALUE_9, 68, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_MIRRORING_DISPATCHER_CREDIT_TABLE", 1, CORE_9_INDEX, &DHD_MIRRORING_DISPATCHER_CREDIT_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_HW_CFG", 1, CORE_9_INDEX, &DHD_HW_CFG_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MUTEX_TABLE", 1, CORE_9_INDEX, &MUTEX_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SYSTEM_CONFIGURATION", 1, CORE_9_INDEX, &SYSTEM_CONFIGURATION_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_GLOBAL_CFG", 1, CORE_9_INDEX, &FPM_GLOBAL_CFG_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "EPSRAM_BASE", 1, CORE_9_INDEX, &EPSRAM_BASE_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_9_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_9_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_TABLE", 1, CORE_9_INDEX, &DEBUG_PRINT_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_TIMER_STACK", 1, CORE_9_INDEX, &GENERAL_TIMER_STACK_9, 72, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_9_INDEX, &DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_MIRRORING_MINIFPM_PARAMS", 1, CORE_9_INDEX, &DHD_MIRRORING_MINIFPM_PARAMS_9, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "SPDSVC_WLAN_TXPOST_PARAMS_TABLE", 1, CORE_9_INDEX, &SPDSVC_WLAN_TXPOST_PARAMS_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_9_INDEX, &GENERAL_TIMER_ACTION_VEC_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TASK_IDX", 1, CORE_9_INDEX, &TASK_IDX_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_9_INDEX, &FW_ERROR_VECTOR_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "IS_QEMU_MODE_TABLE", 1, CORE_9_INDEX, &IS_QEMU_MODE_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_ID_TABLE", 1, CORE_9_INDEX, &CORE_ID_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PRINTR_CNTR", 1, CORE_9_INDEX, &PRINTR_CNTR_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_IDX", 1, CORE_9_INDEX, &CORE_IDX_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_9_INDEX, &DEBUG_PRINT_CORE_LOCK_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SRAM_DUMMY_STORE", 1, CORE_9_INDEX, &SRAM_DUMMY_STORE_9, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_TX_POST_PD_FIFO_TABLE", 1, CORE_9_INDEX, &DHD_TX_POST_PD_FIFO_TABLE_9, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_TX_POST_1_STACK", 1, CORE_9_INDEX, &DHD_TX_POST_1_STACK_9, 176, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_TX_POST_2_STACK", 1, CORE_9_INDEX, &DHD_TX_POST_2_STACK_9, 176, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_TX_POST_UPDATE_FIFO_TABLE", 1, CORE_9_INDEX, &DHD_TX_POST_UPDATE_FIFO_TABLE_9, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE", 1, CORE_9_INDEX, &DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_FLOW_RING_CACHE_LKP_TABLE", 1, CORE_9_INDEX, &DHD_FLOW_RING_CACHE_LKP_TABLE_9, 48, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_9_INDEX, &DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "DS_TM_TM_FLOW_CNTR_TABLE", 1, CORE_10_INDEX, &DS_TM_TM_FLOW_CNTR_TABLE_10, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_RL_UPDATE_RESPONSE", 1, CORE_10_INDEX, &GSU0_RL_UPDATE_RESPONSE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_RL_UPDATE_RESPONSE", 1, CORE_10_INDEX, &GSU1_RL_UPDATE_RESPONSE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_RL_UPDATE_RESPONSE", 1, CORE_10_INDEX, &GSU2_RL_UPDATE_RESPONSE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU3_RL_UPDATE_RESPONSE", 1, CORE_10_INDEX, &GSU3_RL_UPDATE_RESPONSE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU4_RL_UPDATE_RESPONSE", 1, CORE_10_INDEX, &GSU4_RL_UPDATE_RESPONSE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_10_INDEX, &GSU0_AQM_UPDATE_STATUS_RESPONSE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_10_INDEX, &GSU1_AQM_UPDATE_STATUS_RESPONSE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_10_INDEX, &GSU2_AQM_UPDATE_STATUS_RESPONSE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU3_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_10_INDEX, &GSU3_AQM_UPDATE_STATUS_RESPONSE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU4_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_10_INDEX, &GSU4_AQM_UPDATE_STATUS_RESPONSE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MIRRNR_PD_FIFO", 1, CORE_10_INDEX, &MIRRNR_PD_FIFO_10, 512, 1, 1 },
#endif
#if defined BCM33943
	{ "AQM_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_10_INDEX, &AQM_PROBABILITY_CALC_DESCRIPTOR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_10_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_10, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_FIFO_GSU0_STACK", 1, CORE_10_INDEX, &UPDATE_FIFO_GSU0_STACK_10, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "MIRRNR_PORT0_UPDATE_MIRROR_DESCRIPTOR", 1, CORE_10_INDEX, &MIRRNR_PORT0_UPDATE_MIRROR_DESCRIPTOR_10, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_AQM_STATS_TABLE", 1, CORE_10_INDEX, &GSU0_AQM_STATS_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DS_TM_BBH_TX_WAKE_UP_DATA_TABLE", 1, CORE_10_INDEX, &DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_MIRROR_DISPATCHER_CREDIT_TABLE", 1, CORE_10_INDEX, &TX_MIRROR_DISPATCHER_CREDIT_TABLE_10, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "MUTEX_TABLE", 1, CORE_10_INDEX, &MUTEX_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_FIFO_GSU1_STACK", 1, CORE_10_INDEX, &UPDATE_FIFO_GSU1_STACK_10, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU0_STACK", 1, CORE_10_INDEX, &TX_GSU0_STACK_10, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "AQM_QUEUE_TABLE", 1, CORE_10_INDEX, &AQM_QUEUE_TABLE_10, 160, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU1_STACK", 1, CORE_10_INDEX, &TX_GSU1_STACK_10, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "TRANSMIT_MIRROR_DESCRIPTOR", 1, CORE_10_INDEX, &TRANSMIT_MIRROR_DESCRIPTOR_10, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "SHARED_DEBUG_BUFFER", 1, CORE_10_INDEX, &SHARED_DEBUG_BUFFER_10, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_AQM_STATS_TABLE", 1, CORE_10_INDEX, &GSU1_AQM_STATS_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DRIVER_SERVICE_TASK_DESCRIPTOR", 1, CORE_10_INDEX, &DRIVER_SERVICE_TASK_DESCRIPTOR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_10_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "EPSRAM_BASE", 1, CORE_10_INDEX, &EPSRAM_BASE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_FIFO_GSU2_STACK", 1, CORE_10_INDEX, &UPDATE_FIFO_GSU2_STACK_10, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU2_STACK", 1, CORE_10_INDEX, &TX_GSU2_STACK_10, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_AQM_STATS_TABLE", 1, CORE_10_INDEX, &GSU2_AQM_STATS_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FLUSH_STATUS_BB_MSG", 1, CORE_10_INDEX, &FLUSH_STATUS_BB_MSG_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_TABLE", 1, CORE_10_INDEX, &DEBUG_PRINT_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_FIFO_GSU3_STACK", 1, CORE_10_INDEX, &UPDATE_FIFO_GSU3_STACK_10, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU3_STACK", 1, CORE_10_INDEX, &TX_GSU3_STACK_10, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "AQM_QUEUE_CFG_TABLE", 1, CORE_10_INDEX, &AQM_QUEUE_CFG_TABLE_10, 160, 1, 1 },
#endif
#if defined BCM33943
	{ "RL_UPDATE_TASK_DESCRIPTOR", 1, CORE_10_INDEX, &RL_UPDATE_TASK_DESCRIPTOR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SYSTEM_CONFIGURATION", 1, CORE_10_INDEX, &SYSTEM_CONFIGURATION_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_FIFO_GSU4_STACK", 1, CORE_10_INDEX, &UPDATE_FIFO_GSU4_STACK_10, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU0_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU0_PD_EMU_DBG_MEM_10, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU1_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU1_PD_EMU_DBG_MEM_10, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU2_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU2_PD_EMU_DBG_MEM_10, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU3_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU3_PD_EMU_DBG_MEM_10, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU4_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU4_PD_EMU_DBG_MEM_10, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_MIRROR_STACK", 1, CORE_10_INDEX, &TX_MIRROR_STACK_10, 144, 1, 1 },
#endif
#if defined BCM33943
	{ "DS_TM_SCHRNR_PTR_UPDATE", 1, CORE_10_INDEX, &DS_TM_SCHRNR_PTR_UPDATE_10, 5, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_10_INDEX, &GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_RL_STACK", 1, CORE_10_INDEX, &UPDATE_RL_STACK_10, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "COMMON_MIRROR_DESCRIPTOR", 1, CORE_10_INDEX, &COMMON_MIRROR_DESCRIPTOR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_10_INDEX, &GSU1_TRANSMIT_TASK_WAKE_UP_BB_MSG_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_10_INDEX, &GSU2_TRANSMIT_TASK_WAKE_UP_BB_MSG_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU3_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_10_INDEX, &GSU3_TRANSMIT_TASK_WAKE_UP_BB_MSG_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU0_TOTAL_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU0_TOTAL_PD_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU0_OFFSET_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU0_OFFSET_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU1_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU1_WAKEUP_COUNTS_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU1_TOTAL_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU1_TOTAL_PD_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU1_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU1_LAST_NUM_PD_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU1_OFFSET_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU1_OFFSET_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU2_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU2_WAKEUP_COUNTS_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU2_TOTAL_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU2_TOTAL_PD_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU2_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU2_LAST_NUM_PD_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU2_OFFSET_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU2_OFFSET_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU3_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU3_WAKEUP_COUNTS_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU3_TOTAL_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU3_TOTAL_PD_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU3_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU3_LAST_NUM_PD_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU3_OFFSET_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU3_OFFSET_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU4_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU4_WAKEUP_COUNTS_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU4_TOTAL_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU4_TOTAL_PD_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU4_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU4_LAST_NUM_PD_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU4_OFFSET_EMU_DBG_MEM", 1, CORE_10_INDEX, &TX_GSU4_OFFSET_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU4_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_10_INDEX, &GSU4_TRANSMIT_TASK_WAKE_UP_BB_MSG_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_10_INDEX, &GSU0_TRANSMIT_TASK_STATUS_BB_MSG_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU4_STACK", 1, CORE_10_INDEX, &TX_GSU4_STACK_10, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_MIRROR_PORT0_STACK", 1, CORE_10_INDEX, &UPDATE_MIRROR_PORT0_STACK_10, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU3_AQM_STATS_TABLE", 1, CORE_10_INDEX, &GSU3_AQM_STATS_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_10_INDEX, &GSU1_TRANSMIT_TASK_STATUS_BB_MSG_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_10_INDEX, &GSU2_TRANSMIT_TASK_STATUS_BB_MSG_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU3_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_10_INDEX, &GSU3_TRANSMIT_TASK_STATUS_BB_MSG_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_AQM_STACK", 1, CORE_10_INDEX, &UPDATE_AQM_STACK_10, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "DRIVER_SERVICE_TABLE", 1, CORE_10_INDEX, &DRIVER_SERVICE_TABLE_10, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU4_AQM_STATS_TABLE", 1, CORE_10_INDEX, &GSU4_AQM_STATS_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU4_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_10_INDEX, &GSU4_TRANSMIT_TASK_STATUS_BB_MSG_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_TRANSMIT_PD", 1, CORE_10_INDEX, &GSU0_TRANSMIT_PD_10, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_TRANSMIT_PD", 1, CORE_10_INDEX, &GSU1_TRANSMIT_PD_10, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_TRANSMIT_PD", 1, CORE_10_INDEX, &GSU2_TRANSMIT_PD_10, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU3_TRANSMIT_PD", 1, CORE_10_INDEX, &GSU3_TRANSMIT_PD_10, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU4_TRANSMIT_PD", 1, CORE_10_INDEX, &GSU4_TRANSMIT_PD_10, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_10_INDEX, &GSU0_UPDATE_FIFO_TASK_DESCRIPTOR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_10_INDEX, &GSU1_UPDATE_FIFO_TASK_DESCRIPTOR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DRIVER_SERVICE_STACK", 1, CORE_10_INDEX, &DRIVER_SERVICE_STACK_10, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "MIRRNR_COPY_SCRATCH_TABLE", 1, CORE_10_INDEX, &MIRRNR_COPY_SCRATCH_TABLE_10, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "MIRRNR_PORT0_UPDATE_MIRROR_WAKE_UP_BB_MSG", 1, CORE_10_INDEX, &MIRRNR_PORT0_UPDATE_MIRROR_WAKE_UP_BB_MSG_10, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU_SETTING_TABLE", 1, CORE_10_INDEX, &GSU_SETTING_TABLE_10, 5, 1, 1 },
#endif
#if defined BCM33943
	{ "DS_TM_MIRRNR_PTR_UPDATE_64", 1, CORE_10_INDEX, &DS_TM_MIRRNR_PTR_UPDATE_64_10, 5, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_10_INDEX, &GSU2_UPDATE_FIFO_TASK_DESCRIPTOR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_UPDATE_FIFO_TABLE", 1, CORE_10_INDEX, &GSU0_UPDATE_FIFO_TABLE_10, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "MIRRNR_PORT0_SCHRNR_PTR_UPDATE", 1, CORE_10_INDEX, &MIRRNR_PORT0_SCHRNR_PTR_UPDATE_10, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_UPDATE_FIFO_TABLE", 1, CORE_10_INDEX, &GSU1_UPDATE_FIFO_TABLE_10, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "DS_TM_CPU_TX_ABS_COUNTERS", 1, CORE_10_INDEX, &DS_TM_CPU_TX_ABS_COUNTERS_10, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_UPDATE_FIFO_TABLE", 1, CORE_10_INDEX, &GSU2_UPDATE_FIFO_TABLE_10, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "ETH_TM_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_10_INDEX, &ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "DS_TM_BB_DESTINATION_TABLE", 1, CORE_10_INDEX, &DS_TM_BB_DESTINATION_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DS_TM_TRANSMIT_MIRROR_PORT_INFO", 1, CORE_10_INDEX, &DS_TM_TRANSMIT_MIRROR_PORT_INFO_10, 5, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_10_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU3_UPDATE_FIFO_TABLE", 1, CORE_10_INDEX, &GSU3_UPDATE_FIFO_TABLE_10, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE", 1, CORE_10_INDEX, &DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_10, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU3_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_10_INDEX, &GSU3_UPDATE_FIFO_TASK_DESCRIPTOR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU4_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_10_INDEX, &GSU4_UPDATE_FIFO_TASK_DESCRIPTOR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_GLOBAL_CFG", 1, CORE_10_INDEX, &FPM_GLOBAL_CFG_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_FIFO_COUNT_EMU_DBG_MEM", 1, CORE_10_INDEX, &UPDATE_FIFO_COUNT_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU4_UPDATE_FIFO_TABLE", 1, CORE_10_INDEX, &GSU4_UPDATE_FIFO_TABLE_10, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "DS_TM_VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_10_INDEX, &DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "IS_QEMU_MODE_TABLE", 1, CORE_10_INDEX, &IS_QEMU_MODE_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_10_INDEX, &GSU0_TRANSMIT_TASK_DESCRIPTOR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MIRRNR_PTR_UPDATE_64", 1, CORE_10_INDEX, &MIRRNR_PTR_UPDATE_64_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_10_INDEX, &GSU1_TRANSMIT_TASK_DESCRIPTOR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_RL_COUNT_EMU_DBG_MEM", 1, CORE_10_INDEX, &UPDATE_RL_COUNT_EMU_DBG_MEM_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TASK_IDX", 1, CORE_10_INDEX, &TASK_IDX_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DS_TM_BBH_TX_EGRESS_COUNTER_TABLE", 1, CORE_10_INDEX, &DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_10, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "DS_TM_FIRST_QUEUE_MAPPING", 1, CORE_10_INDEX, &DS_TM_FIRST_QUEUE_MAPPING_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_ID_TABLE", 1, CORE_10_INDEX, &CORE_ID_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PRINTR_CNTR", 1, CORE_10_INDEX, &PRINTR_CNTR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_IDX", 1, CORE_10_INDEX, &CORE_IDX_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_10_INDEX, &DEBUG_PRINT_CORE_LOCK_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SRAM_DUMMY_STORE", 1, CORE_10_INDEX, &SRAM_DUMMY_STORE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BACKUP_BBH_INGRESS_COUNTERS_TABLE", 1, CORE_10_INDEX, &BACKUP_BBH_INGRESS_COUNTERS_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_10_INDEX, &GSU2_TRANSMIT_TASK_DESCRIPTOR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BACKUP_BBH_EGRESS_COUNTERS_TABLE", 1, CORE_10_INDEX, &BACKUP_BBH_EGRESS_COUNTERS_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU3_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_10_INDEX, &GSU3_TRANSMIT_TASK_DESCRIPTOR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU4_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_10_INDEX, &GSU4_TRANSMIT_TASK_DESCRIPTOR_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_10_INDEX, &FW_ERROR_VECTOR_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_FIFO_GSU0_STACK", 1, CORE_11_INDEX, &UPDATE_FIFO_GSU0_STACK_11, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_RL_UPDATE_RESPONSE", 1, CORE_11_INDEX, &GSU0_RL_UPDATE_RESPONSE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_RL_UPDATE_RESPONSE", 1, CORE_11_INDEX, &GSU1_RL_UPDATE_RESPONSE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_RL_UPDATE_RESPONSE", 1, CORE_11_INDEX, &GSU2_RL_UPDATE_RESPONSE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DRIVER_SERVICE_TASK_DESCRIPTOR", 1, CORE_11_INDEX, &DRIVER_SERVICE_TASK_DESCRIPTOR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FLUSH_STATUS_BB_MSG", 1, CORE_11_INDEX, &FLUSH_STATUS_BB_MSG_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_11_INDEX, &GSU0_AQM_UPDATE_STATUS_RESPONSE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_11_INDEX, &GSU1_AQM_UPDATE_STATUS_RESPONSE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_11_INDEX, &GSU2_AQM_UPDATE_STATUS_RESPONSE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "US_TM_TM_FLOW_CNTR_TABLE", 1, CORE_11_INDEX, &US_TM_TM_FLOW_CNTR_TABLE_11, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_TRANSMIT_SQ_TASK_DESCRIPTOR", 1, CORE_11_INDEX, &GSU0_TRANSMIT_SQ_TASK_DESCRIPTOR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MUTEX_TABLE", 1, CORE_11_INDEX, &MUTEX_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_11_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_11_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_11, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_AQM_STATS_TABLE", 1, CORE_11_INDEX, &GSU0_AQM_STATS_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SYSTEM_CONFIGURATION", 1, CORE_11_INDEX, &SYSTEM_CONFIGURATION_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "AQM_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_11_INDEX, &AQM_PROBABILITY_CALC_DESCRIPTOR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_FIFO_GSU1_STACK", 1, CORE_11_INDEX, &UPDATE_FIFO_GSU1_STACK_11, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU0_STACK", 1, CORE_11_INDEX, &TX_GSU0_STACK_11, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_SCRATCHPAD", 1, CORE_11_INDEX, &CPU_RX_SCRATCHPAD_11, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "SQ_TM_PD_FIFO_TABLE", 1, CORE_11_INDEX, &SQ_TM_PD_FIFO_TABLE_11, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "AQM_QUEUE_TABLE", 1, CORE_11_INDEX, &AQM_QUEUE_TABLE_11, 160, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU1_STACK", 1, CORE_11_INDEX, &TX_GSU1_STACK_11, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RING_INTERRUPT_COUNTER_TABLE", 1, CORE_11_INDEX, &CPU_RING_INTERRUPT_COUNTER_TABLE_11, 24, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_FIFO_GSU2_STACK", 1, CORE_11_INDEX, &UPDATE_FIFO_GSU2_STACK_11, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "SHARED_DEBUG_BUFFER", 1, CORE_11_INDEX, &SHARED_DEBUG_BUFFER_11, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_AQM_STATS_TABLE", 1, CORE_11_INDEX, &GSU1_AQM_STATS_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE", 1, CORE_11_INDEX, &US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_AUX_INT_SCRATCHPAD", 1, CORE_11_INDEX, &CPU_RX_AUX_INT_SCRATCHPAD_11, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_REPROC0_STACK", 1, CORE_11_INDEX, &TX_REPROC0_STACK_11, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU2_STACK", 1, CORE_11_INDEX, &TX_GSU2_STACK_11, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_CSO_NOGSU_PD_FIFO_TABLE", 1, CORE_11_INDEX, &CPU_RX_CSO_NOGSU_PD_FIFO_TABLE_11, 24, 1, 1 },
#endif
#if defined BCM33943
	{ "DRIVER_SERVICE_TABLE", 1, CORE_11_INDEX, &DRIVER_SERVICE_TABLE_11, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_AQM_STATS_TABLE", 1, CORE_11_INDEX, &GSU2_AQM_STATS_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_11_INDEX, &GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_LOCAL_SCRATCH", 1, CORE_11_INDEX, &CPU_RX_LOCAL_SCRATCH_11, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_REPROC1_STACK", 1, CORE_11_INDEX, &TX_REPROC1_STACK_11, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RXQ_SCRATCH_TABLE", 1, CORE_11_INDEX, &CPU_RXQ_SCRATCH_TABLE_11, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_RING_BUFMGT_CNT_TABLE", 1, CORE_11_INDEX, &FPM_RING_BUFMGT_CNT_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SQ_LOCAL_QUEUE_EMU_DBG_MEM", 1, CORE_11_INDEX, &SQ_LOCAL_QUEUE_EMU_DBG_MEM_11, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_11_INDEX, &GSU1_TRANSMIT_TASK_WAKE_UP_BB_MSG_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "NULL_BUFFER", 1, CORE_11_INDEX, &NULL_BUFFER_11, 2, 1, 1 },
#endif
#if defined BCM33943
	{ "SQ_TM_BUFMNG_STATUS_TABLE", 1, CORE_11_INDEX, &SQ_TM_BUFMNG_STATUS_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_RL_STACK", 1, CORE_11_INDEX, &UPDATE_RL_STACK_11, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_CSO_STACK", 1, CORE_11_INDEX, &CPU_RX_CSO_STACK_11, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_XPM_PD_FIFO_TABLE", 1, CORE_11_INDEX, &CPU_RX_XPM_PD_FIFO_TABLE_11, 12, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_AQM_STACK", 1, CORE_11_INDEX, &UPDATE_AQM_STACK_11, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_STACK", 1, CORE_11_INDEX, &CPU_RX_STACK_11, 176, 1, 1 },
#endif
#if defined BCM33943
	{ "SQ_TM_DISPATCHER_CREDIT_TABLE", 1, CORE_11_INDEX, &SQ_TM_DISPATCHER_CREDIT_TABLE_11, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "EPSRAM_BASE", 1, CORE_11_INDEX, &EPSRAM_BASE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DRIVER_SERVICE_STACK", 1, CORE_11_INDEX, &DRIVER_SERVICE_STACK_11, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "AQM_QUEUE_CFG_TABLE", 1, CORE_11_INDEX, &AQM_QUEUE_CFG_TABLE_11, 160, 1, 1 },
#endif
#if defined BCM33943
	{ "TC_TO_CPU_RXQ", 1, CORE_11_INDEX, &TC_TO_CPU_RXQ_11, 80, 1, 1 },
#endif
#if defined BCM33943
	{ "DISPATCHER_CREDIT_TABLE", 1, CORE_11_INDEX, &DISPATCHER_CREDIT_TABLE_11, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_11_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU0_PD_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU0_PD_EMU_DBG_MEM_11, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU1_PD_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU1_PD_EMU_DBG_MEM_11, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU2_PD_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU2_PD_EMU_DBG_MEM_11, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_TRANSMIT_PD", 1, CORE_11_INDEX, &GSU0_TRANSMIT_PD_11, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_TRANSMIT_PD", 1, CORE_11_INDEX, &GSU1_TRANSMIT_PD_11, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_TRANSMIT_PD", 1, CORE_11_INDEX, &GSU2_TRANSMIT_PD_11, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_TIMER", 1, CORE_11_INDEX, &GENERAL_TIMER_11, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_FPM_BUFMNG_RELEASE_STACK", 1, CORE_11_INDEX, &CPU_FPM_BUFMNG_RELEASE_STACK_11, 128, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_XPM_UPDATE_FIFO_TABLE", 1, CORE_11_INDEX, &CPU_RX_XPM_UPDATE_FIFO_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "US_TM_TRANSMIT_MIRROR_PORT_INFO", 1, CORE_11_INDEX, &US_TM_TRANSMIT_MIRROR_PORT_INFO_11, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_RADIO_CFG", 1, CORE_11_INDEX, &DHD_RADIO_CFG_11, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_CSO_PD_FIFO_TABLE", 1, CORE_11_INDEX, &CPU_RX_CSO_PD_FIFO_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RXQ_DATA_BUF_TYPE_TABLE", 1, CORE_11_INDEX, &CPU_RXQ_DATA_BUF_TYPE_TABLE_11, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU0_TOTAL_PD_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU0_TOTAL_PD_EMU_DBG_MEM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU0_OFFSET_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU0_OFFSET_EMU_DBG_MEM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU1_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU1_WAKEUP_COUNTS_EMU_DBG_MEM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU1_TOTAL_PD_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU1_TOTAL_PD_EMU_DBG_MEM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU1_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU1_LAST_NUM_PD_EMU_DBG_MEM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU1_OFFSET_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU1_OFFSET_EMU_DBG_MEM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU2_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU2_WAKEUP_COUNTS_EMU_DBG_MEM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU2_TOTAL_PD_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU2_TOTAL_PD_EMU_DBG_MEM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU2_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU2_LAST_NUM_PD_EMU_DBG_MEM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_GSU2_OFFSET_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_GSU2_OFFSET_EMU_DBG_MEM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_CSO_DISPATCHER_CREDIT_TABLE", 1, CORE_11_INDEX, &CPU_RX_CSO_DISPATCHER_CREDIT_TABLE_11, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_FIFO_COUNT_EMU_DBG_MEM", 1, CORE_11_INDEX, &UPDATE_FIFO_COUNT_EMU_DBG_MEM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "RL_UPDATE_TASK_DESCRIPTOR", 1, CORE_11_INDEX, &RL_UPDATE_TASK_DESCRIPTOR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_11_INDEX, &GSU2_TRANSMIT_TASK_WAKE_UP_BB_MSG_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SQ_QSET_INDEX_TABLE", 1, CORE_11_INDEX, &SQ_QSET_INDEX_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_11_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "UPDATE_RL_COUNT_EMU_DBG_MEM", 1, CORE_11_INDEX, &UPDATE_RL_COUNT_EMU_DBG_MEM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_CSO_COUNTERS_TABLE", 1, CORE_11_INDEX, &CPU_RX_CSO_COUNTERS_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "RNR_WR_TEST_FROM", 1, CORE_11_INDEX, &RNR_WR_TEST_FROM_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU_SETTING_TABLE", 1, CORE_11_INDEX, &GSU_SETTING_TABLE_11, 5, 1, 1 },
#endif
#if defined BCM33943
	{ "TX_WAN_TOTAL_PD_EMU_DBG_MEM", 1, CORE_11_INDEX, &TX_WAN_TOTAL_PD_EMU_DBG_MEM_11, 40, 1, 1 },
#endif
#if defined BCM33943
	{ "DHD_FPM_THRESHOLDS", 1, CORE_11_INDEX, &DHD_FPM_THRESHOLDS_11, 3, 1, 1 },
#endif
#if defined BCM33943
	{ "RNR_WR_TEST_TO", 1, CORE_11_INDEX, &RNR_WR_TEST_TO_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_TIMER_STACK", 1, CORE_11_INDEX, &GENERAL_TIMER_STACK_11, 72, 1, 1 },
#endif
#if defined BCM33943
	{ "REPROC0_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_11_INDEX, &REPROC0_TRANSMIT_TASK_WAKE_UP_BB_MSG_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_REPLY", 1, CORE_11_INDEX, &BUFMNG_REPLY_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FPM_GLOBAL_CFG", 1, CORE_11_INDEX, &FPM_GLOBAL_CFG_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_INTERRUPT_SCRATCH", 1, CORE_11_INDEX, &CPU_RX_INTERRUPT_SCRATCH_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_UPDATE_FIFO_TABLE", 1, CORE_11_INDEX, &GSU0_UPDATE_FIFO_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "TRANSMIT_TASK_QUEUE_ID_BB_MSG", 1, CORE_11_INDEX, &TRANSMIT_TASK_QUEUE_ID_BB_MSG_11, 16, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_UPDATE_FIFO_TABLE", 1, CORE_11_INDEX, &GSU1_UPDATE_FIFO_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "US_TM_CPU_TX_ABS_COUNTERS", 1, CORE_11_INDEX, &US_TM_CPU_TX_ABS_COUNTERS_11, 32, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_UPDATE_FIFO_TABLE", 1, CORE_11_INDEX, &GSU2_UPDATE_FIFO_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "EXC_TC_TO_CPU_RXQ", 1, CORE_11_INDEX, &EXC_TC_TO_CPU_RXQ_11, 80, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_INTERRUPT_COALESCING_TABLE", 1, CORE_11_INDEX, &CPU_INTERRUPT_COALESCING_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_TABLE", 1, CORE_11_INDEX, &DEBUG_PRINT_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GDX_PARAMS_TABLE", 1, CORE_11_INDEX, &GDX_PARAMS_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "TASK_IDX", 1, CORE_11_INDEX, &TASK_IDX_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RING_DESCRIPTORS_TABLE", 1, CORE_11_INDEX, &CPU_RING_DESCRIPTORS_TABLE_11, 24, 1, 1 },
#endif
#if defined BCM33943
	{ "BUFMNG_DESCRIPTOR_TABLE", 1, CORE_11_INDEX, &BUFMNG_DESCRIPTOR_TABLE_11, 20, 1, 1 },
#endif
#if defined BCM33943
	{ "REPROC1_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_11_INDEX, &REPROC1_TRANSMIT_TASK_WAKE_UP_BB_MSG_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CSO_1_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_11_INDEX, &CSO_1_TRANSMIT_TASK_WAKE_UP_BB_MSG_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_11_INDEX, &GSU0_TRANSMIT_TASK_STATUS_BB_MSG_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE", 1, CORE_11_INDEX, &US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_11, 33, 1, 1 },
#endif
#if defined BCM33943
	{ "IS_QEMU_MODE_TABLE", 1, CORE_11_INDEX, &IS_QEMU_MODE_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PON_TM_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_11_INDEX, &PON_TM_TX_TRUNCATE_MIRRORING_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_11_INDEX, &GENERAL_TIMER_ACTION_VEC_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "US_TM_WAN_0_BB_DESTINATION_TABLE", 1, CORE_11_INDEX, &US_TM_WAN_0_BB_DESTINATION_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_11_INDEX, &GSU1_TRANSMIT_TASK_STATUS_BB_MSG_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_11_INDEX, &GSU2_TRANSMIT_TASK_STATUS_BB_MSG_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_11_INDEX, &GSU0_UPDATE_FIFO_TASK_DESCRIPTOR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "REPROC0_UPDATE_FIFO_TABLE", 1, CORE_11_INDEX, &REPROC0_UPDATE_FIFO_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "COMMON_REPROC_TRANSMIT_PD", 1, CORE_11_INDEX, &COMMON_REPROC_TRANSMIT_PD_11, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "US_TM_SCHRNR_PTR_UPDATE", 1, CORE_11_INDEX, &US_TM_SCHRNR_PTR_UPDATE_11, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "REPROC1_UPDATE_FIFO_TABLE", 1, CORE_11_INDEX, &REPROC1_UPDATE_FIFO_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "US_TM_MIRRNR_PTR_UPDATE_64", 1, CORE_11_INDEX, &US_TM_MIRRNR_PTR_UPDATE_64_11, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_REASON_TO_TC", 1, CORE_11_INDEX, &CPU_REASON_TO_TC_11, 64, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_CSO_UPDATE_FIFO_TABLE", 1, CORE_11_INDEX, &CPU_RX_CSO_UPDATE_FIFO_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "US_TM_TX_OCTETS_COUNTERS_TABLE", 1, CORE_11_INDEX, &US_TM_TX_OCTETS_COUNTERS_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM33943
	{ "US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE", 1, CORE_11_INDEX, &US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_11_INDEX, &GSU1_UPDATE_FIFO_TASK_DESCRIPTOR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_11_INDEX, &GSU2_UPDATE_FIFO_TASK_DESCRIPTOR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "RNR_WR_TEST_ADDR", 1, CORE_11_INDEX, &RNR_WR_TEST_ADDR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "REPROC0_NOGSU_PD_FIFO_TABLE", 1, CORE_11_INDEX, &REPROC0_NOGSU_PD_FIFO_TABLE_11, 4, 1, 1 },
#endif
#if defined BCM33943
	{ "VPORT_TO_CPU_OBJ", 1, CORE_11_INDEX, &VPORT_TO_CPU_OBJ_11, 31, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_ID_TABLE", 1, CORE_11_INDEX, &CORE_ID_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU0_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_11_INDEX, &GSU0_TRANSMIT_TASK_DESCRIPTOR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "US_TM_BBH_TX_WAN_0_FIFO_BYTES_USED", 1, CORE_11_INDEX, &US_TM_BBH_TX_WAN_0_FIFO_BYTES_USED_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PON_TM_VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_11_INDEX, &PON_TM_VPORT_TO_RL_OVERHEAD_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "PRINTR_CNTR", 1, CORE_11_INDEX, &PRINTR_CNTR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "MAC_TYPE", 1, CORE_11_INDEX, &MAC_TYPE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU1_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_11_INDEX, &GSU1_TRANSMIT_TASK_DESCRIPTOR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "US_TM_FIRST_QUEUE_MAPPING", 1, CORE_11_INDEX, &US_TM_FIRST_QUEUE_MAPPING_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "BBH_TX_US_WAN_0_FIFO_BYTES_THRESHOLD", 1, CORE_11_INDEX, &BBH_TX_US_WAN_0_FIFO_BYTES_THRESHOLD_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CSO_DISABLE", 1, CORE_11_INDEX, &CSO_DISABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "RNR_WR_TEST_START", 1, CORE_11_INDEX, &RNR_WR_TEST_START_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CORE_IDX", 1, CORE_11_INDEX, &CORE_IDX_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_11_INDEX, &DEBUG_PRINT_CORE_LOCK_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "GSU2_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_11_INDEX, &GSU2_TRANSMIT_TASK_DESCRIPTOR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "SRAM_DUMMY_STORE", 1, CORE_11_INDEX, &SRAM_DUMMY_STORE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "WAN_0_BBH_TX_FIFO_SIZE", 1, CORE_11_INDEX, &WAN_0_BBH_TX_FIFO_SIZE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "REPROC0_TRANSMIT_NOGSU_TASK_DESCRIPTOR", 1, CORE_11_INDEX, &REPROC0_TRANSMIT_NOGSU_TASK_DESCRIPTOR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_11_INDEX, &FW_ERROR_VECTOR_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "REPROC1_TRANSMIT_NOGSU_TASK_DESCRIPTOR", 1, CORE_11_INDEX, &REPROC1_TRANSMIT_NOGSU_TASK_DESCRIPTOR_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "CPU_RX_TELEMETRY_BUFFER_LOCATION", 1, CORE_11_INDEX, &CPU_RX_TELEMETRY_BUFFER_LOCATION_11, 1, 1, 1 },
#endif
#if defined BCM33943
	{ "REPROC1_NOGSU_PD_FIFO_TABLE", 1, CORE_11_INDEX, &REPROC1_NOGSU_PD_FIFO_TABLE_11, 4, 1, 1 },
#endif
};

TABLE_STACK_STRUCT RUNNER_STACK_TABLES[NUMBER_OF_STACK_TABLES] =
{
    { "PROCESSING0_STACK", CORE_0_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_0_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_0_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_0_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_0_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_0_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_0_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_0_INDEX, 0x2000, 512},
    { "PROCESSING0_STACK", CORE_1_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_1_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_1_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_1_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_1_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_1_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_1_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_1_INDEX, 0x2000, 512},
    { "PROCESSING0_STACK", CORE_2_INDEX, 0x600, 512},
    { "PROCESSING1_STACK", CORE_2_INDEX, 0x800, 512},
    { "PROCESSING2_STACK", CORE_2_INDEX, 0xa00, 512},
    { "PROCESSING3_STACK", CORE_2_INDEX, 0xc00, 512},
    { "PROCESSING4_STACK", CORE_2_INDEX, 0xe00, 512},
    { "PROCESSING5_STACK", CORE_2_INDEX, 0x2000, 512},
    { "PROCESSING6_STACK", CORE_2_INDEX, 0x2200, 512},
    { "PROCESSING7_STACK", CORE_2_INDEX, 0x2400, 512},
    { "SPU_RESPONSE_STACK", CORE_2_INDEX, 0x2a00, 96},
    { "SPU_REQUEST_STACK", CORE_2_INDEX, 0x2b40, 64},
    { "PROCESSING0_STACK", CORE_3_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_3_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_3_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_3_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_3_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_3_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_3_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_3_INDEX, 0x2000, 512},
    { "GENERAL_TIMER_STACK", CORE_3_INDEX, 0x2900, 72},
    { "DATA_TRACE_STACK", CORE_3_INDEX, 0x2b40, 48},
    { "PROCESSING0_STACK", CORE_4_INDEX, 0xe00, 512},
    { "SPDSVC_GEN0_STACK", CORE_4_INDEX, 0x1c80, 128},
    { "PROCESSING1_STACK", CORE_4_INDEX, 0x1e00, 512},
    { "PROCESSING2_STACK", CORE_4_INDEX, 0x2200, 512},
    { "PROCESSING3_STACK", CORE_4_INDEX, 0x2400, 512},
    { "SPDSVC_GEN1_STACK", CORE_4_INDEX, 0x2980, 128},
    { "TCPSPDTEST_UPLOAD_TIMER_STACK", CORE_4_INDEX, 0x2ac0, 64},
    { "SPDSVC_ANALYZER_STACK", CORE_4_INDEX, 0x2b00, 176},
    { "TCPSPDTEST_UPLOAD_STACK", CORE_4_INDEX, 0x2d80, 128},
    { "TCPSPDTEST_DOWNLOAD_STACK", CORE_4_INDEX, 0x2e00, 144},
    { "PROCESSING0_STACK", CORE_5_INDEX, 0x600, 512},
    { "PROCESSING1_STACK", CORE_5_INDEX, 0x800, 512},
    { "PROCESSING2_STACK", CORE_5_INDEX, 0xa00, 512},
    { "PROCESSING3_STACK", CORE_5_INDEX, 0xc00, 512},
    { "PROCESSING4_STACK", CORE_5_INDEX, 0x2000, 512},
    { "PROCESSING5_STACK", CORE_5_INDEX, 0x2200, 512},
    { "PROCESSING6_STACK", CORE_5_INDEX, 0x2400, 512},
    { "PROCESSING7_STACK", CORE_5_INDEX, 0x2600, 512},
    { "CPU_TX_FROM_ABS_STACK", CORE_5_INDEX, 0x2900, 256},
    { "CPU_TX_FPM_STACK", CORE_5_INDEX, 0x2d00, 176},
    { "CPU_TX_REPRO_STACK", CORE_5_INDEX, 0x2e00, 176},
    { "GENERAL_TIMER_STACK", CORE_5_INDEX, 0x3280, 72},
    { "CPU_RECYCLE_STACK", CORE_5_INDEX, 0x3360, 32},
    { "PROCESSING0_STACK", CORE_6_INDEX, 0x600, 512},
    { "PROCESSING1_STACK", CORE_6_INDEX, 0x800, 512},
    { "PROCESSING2_STACK", CORE_6_INDEX, 0xa00, 512},
    { "PROCESSING3_STACK", CORE_6_INDEX, 0xc00, 512},
    { "PROCESSING4_STACK", CORE_6_INDEX, 0xe00, 512},
    { "PROCESSING5_STACK", CORE_6_INDEX, 0x2000, 512},
    { "PROCESSING6_STACK", CORE_6_INDEX, 0x2200, 512},
    { "PROCESSING7_STACK", CORE_6_INDEX, 0x2400, 512},
    { "DHD_RX_COMPLETE_0_STACK", CORE_6_INDEX, 0x2900, 112},
    { "DHD_RX_COMPLETE_1_STACK", CORE_6_INDEX, 0x2980, 112},
    { "DHD_RX_COMPLETE_2_STACK", CORE_6_INDEX, 0x2a00, 112},
    { "DHD_TX_COMPLETE_0_STACK", CORE_6_INDEX, 0x2cc0, 64},
    { "DHD_TX_COMPLETE_1_STACK", CORE_6_INDEX, 0x2d00, 64},
    { "DHD_TX_COMPLETE_2_STACK", CORE_6_INDEX, 0x2d40, 64},
    { "PROCESSING0_STACK", CORE_7_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_7_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_7_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_7_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_7_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_7_INDEX, 0x2000, 512},
    { "PROCESSING6_STACK", CORE_7_INDEX, 0x2200, 512},
    { "PROCESSING7_STACK", CORE_7_INDEX, 0x2400, 512},
    { "MULTICAST0_STACK", CORE_7_INDEX, 0x2600, 448},
    { "MULTICAST1_STACK", CORE_7_INDEX, 0x2800, 448},
    { "PROCESSING0_STACK", CORE_8_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_8_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_8_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_8_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_8_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_8_INDEX, 0x2000, 512},
    { "PROCESSING6_STACK", CORE_8_INDEX, 0x2200, 512},
    { "PROCESSING7_STACK", CORE_8_INDEX, 0x2400, 512},
    { "MULTICAST0_STACK", CORE_8_INDEX, 0x2600, 448},
    { "MULTICAST1_STACK", CORE_8_INDEX, 0x2800, 448},
    { "DHD_TX_POST_0_STACK", CORE_9_INDEX, 0xf00, 176},
    { "DHD_TIMER_STACK", CORE_9_INDEX, 0xfc0, 32},
    { "DHD_TX_POST_UPDATE_FIFO_STACK", CORE_9_INDEX, 0xfe0, 32},
    { "GENERAL_TIMER_STACK", CORE_9_INDEX, 0x1380, 72},
    { "DHD_TX_POST_1_STACK", CORE_9_INDEX, 0x1500, 176},
    { "DHD_TX_POST_2_STACK", CORE_9_INDEX, 0x1600, 176},
    { "UPDATE_FIFO_GSU0_STACK", CORE_10_INDEX, 0x10c0, 64},
    { "UPDATE_FIFO_GSU1_STACK", CORE_10_INDEX, 0x1340, 64},
    { "TX_GSU0_STACK", CORE_10_INDEX, 0x1380, 128},
    { "TX_GSU1_STACK", CORE_10_INDEX, 0x1680, 128},
    { "UPDATE_FIFO_GSU2_STACK", CORE_10_INDEX, 0x1b40, 64},
    { "TX_GSU2_STACK", CORE_10_INDEX, 0x1b80, 128},
    { "UPDATE_FIFO_GSU3_STACK", CORE_10_INDEX, 0x1d40, 64},
    { "TX_GSU3_STACK", CORE_10_INDEX, 0x1d80, 128},
    { "UPDATE_FIFO_GSU4_STACK", CORE_10_INDEX, 0x1ec0, 64},
    { "TX_MIRROR_STACK", CORE_10_INDEX, 0x2900, 144},
    { "UPDATE_RL_STACK", CORE_10_INDEX, 0x29c0, 64},
    { "TX_GSU4_STACK", CORE_10_INDEX, 0x2b00, 128},
    { "UPDATE_MIRROR_PORT0_STACK", CORE_10_INDEX, 0x2b80, 128},
    { "UPDATE_AQM_STACK", CORE_10_INDEX, 0x2d40, 64},
    { "DRIVER_SERVICE_STACK", CORE_10_INDEX, 0x3440, 64},
    { "UPDATE_FIFO_GSU0_STACK", CORE_11_INDEX, 0x0, 64},
    { "UPDATE_FIFO_GSU1_STACK", CORE_11_INDEX, 0x340, 64},
    { "TX_GSU0_STACK", CORE_11_INDEX, 0x380, 128},
    { "TX_GSU1_STACK", CORE_11_INDEX, 0xe80, 128},
    { "UPDATE_FIFO_GSU2_STACK", CORE_11_INDEX, 0xfc0, 64},
    { "TX_REPROC0_STACK", CORE_11_INDEX, 0x1340, 64},
    { "TX_GSU2_STACK", CORE_11_INDEX, 0x1380, 128},
    { "TX_REPROC1_STACK", CORE_11_INDEX, 0x1740, 64},
    { "UPDATE_RL_STACK", CORE_11_INDEX, 0x1b40, 64},
    { "CPU_RX_CSO_STACK", CORE_11_INDEX, 0x1b80, 128},
    { "UPDATE_AQM_STACK", CORE_11_INDEX, 0x1cc0, 64},
    { "CPU_RX_STACK", CORE_11_INDEX, 0x1d00, 176},
    { "DRIVER_SERVICE_STACK", CORE_11_INDEX, 0x1dc0, 64},
    { "CPU_FPM_BUFMNG_RELEASE_STACK", CORE_11_INDEX, 0x2880, 128},
    { "GENERAL_TIMER_STACK", CORE_11_INDEX, 0x2c80, 72}
};
