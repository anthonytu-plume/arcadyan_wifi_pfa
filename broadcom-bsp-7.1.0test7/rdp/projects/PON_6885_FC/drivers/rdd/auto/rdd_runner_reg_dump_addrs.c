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
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2988 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x299c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29a6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_1 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_1 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_1 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_1 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_1 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_1 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_1 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_1 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_1 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_1 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_1 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_1 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_1 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_1 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_1 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_1 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_1 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_1 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_1 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_1 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_1 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_1 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_1 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_1 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_1 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_1 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_1 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_1 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2988 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_1 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_1 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x299c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_1 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_1 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29a6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_1 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_1 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_2 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_2 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_2 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_2 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_2 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_2 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_2 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_2 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_2 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_2 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_2 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_2 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_2 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_2 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_2 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_2 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_2 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_2 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_2 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_2 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_2 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_2 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_2 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_2 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_2 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_2 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_2 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_2 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2988 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_2 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_2 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x299c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_2 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_2 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29a6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_2 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_2 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_3 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_3 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_3 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_3 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_3 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_3 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_3 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_3 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_3 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_3 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_3 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_3 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_3 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_3 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_3 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_3 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_3 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_3 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_3 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_3 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_3 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_3 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_3 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_3 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_3 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_3 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_3 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_3 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2988 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_3 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_3 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x299c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_3 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_3 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29a6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_3 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_3 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_4 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_4 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_4 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_4 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_4 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_4 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_4 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_4 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_4 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_4 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_4 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_4 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_4 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_4 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_4 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_4 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_4 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_4 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_4 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_4 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_4 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_4 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_4 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_4 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_4 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_4 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_4 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_4 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2988 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_4 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_4 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x299c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_4 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_4 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29a6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_4 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_4 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_5 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_5 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_5 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_5 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_5 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_5 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_5 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_5 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_5 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_5 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_5 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_5 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_5 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_5 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_5 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_5 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_5 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_5 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_5 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_5 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_5 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_5 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_5 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_5 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_5 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_5 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_5 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_5 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2988 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_5 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_5 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x299c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_5 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_5 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29a6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_5 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_5 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_6 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_6 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_6 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_6 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_6 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_6 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_6 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_6 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_6 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_6 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_6 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_6 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_6 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_6 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_6 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_6 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_6 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_6 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_6 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_6 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_6 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_6 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_6 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_6 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_6 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_6 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_6 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_6 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2988 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_6 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_6 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x299c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_6 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_6 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29a6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_6 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_6 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_7 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_7 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_7 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_7 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_7 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_7 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_7 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_7 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_7 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_7 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_7 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_7 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_7 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_7 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_7 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_7 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_7 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_7 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_7 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_7 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_7 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_7 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_7 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_7 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_7 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_7 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_7 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_7 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2988 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_7 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_7 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x299c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_7 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_7 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29a6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_7 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_7 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_8 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_8 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_8 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_8 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_8 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_8 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_8 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_8 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_8 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_8 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_8 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_8 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_8 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_8 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_8 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_8 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_8 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_8 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_8 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_8 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_8 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_8 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_8 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_8 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_8 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_8 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_8 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_8 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2988 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_8 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_8 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x299c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_8 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_8 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29a6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_8 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_8 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_9 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_9 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_9 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_9 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_9 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_9 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_9 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_9 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_9 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_9 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_9 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_9 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_9 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_9 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_9 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_9 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_9 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_9 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_9 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_9 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_9 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_9 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_9 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_9 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_9 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_9 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_9 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_9 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2988 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_9 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_9 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x299c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_9 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_9 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29a6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_9 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_9 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_10 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_10 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_10 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_10 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_10 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_10 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_10 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_10 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_10 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_10 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_10 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_10 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_10 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_10 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_10 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_10 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_10 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_10 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_10 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_10 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_10 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_10 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_10 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_10 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_10 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_10 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_10 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_10 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_10 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_10 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_10 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2988 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_10 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_10 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x299c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_10 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_10 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29a6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_10 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_10 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_11 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_11 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_11 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_11 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_11 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_11 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_11 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_11 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_11 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_11 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_11 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_11 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_11 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_11 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_11 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_11 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_11 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_11 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_11 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_11 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_11 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_11 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_11 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_11 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_11 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_11 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_11 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_11 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_11 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_11 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_11 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2988 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_11 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_11 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x299c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_11 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_11 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29a6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_11 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_11 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_12 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_12 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_12 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_12 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_12 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_12 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_12 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_12 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_12 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_12 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_12 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x26fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_12 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x273f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_12 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x277f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_12 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_12 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x27be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_12 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_12 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x27f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_12 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_12 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2820 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_12 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_12 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_12 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x289f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_12 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_12 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2910 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x291c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_12 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2920 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x293c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_12 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x294c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_12 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x295c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_12 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_12 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_12 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_12 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2988 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_12 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2990 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_12 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x299c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_12 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_12 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x29a6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_12 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29a7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_12 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CRYPTO_SESSION_PARAMS_TABLE_13 =
{
	12,
	{
		{ dump_RDD_CRYPTO_SESSION_PARAMS, set_RDD_CRYPTO_SESSION_PARAMS, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_13 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_13 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_13 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_13 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_13 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_13 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_13 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_UPDATE_FIFO_TABLE_13 =
{
	16,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_13 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_13 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x29e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_STACK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_SCRATCHPAD_13 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2a60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2af0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_STACK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_PD_FIFO_TABLE_13 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPU_REQUEST_PREPEND_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_13 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2c40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_13 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2c7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CRYPTO_REQUEST_SESSION_STATS_SCRATCH_13 =
{
	128,
	{
		{ dump_RDD_CRYPTO_SESSION_SEQ_INFO, set_RDD_CRYPTO_SESSION_SEQ_INFO, 0x2c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CRYPTO_RESPONSE_SESSION_STATS_SCRATCH_13 =
{
	128,
	{
		{ dump_RDD_CRYPTO_SESSION_SEQ_INFO, set_RDD_CRYPTO_SESSION_SEQ_INFO, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_13 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dbf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_13 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_13 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_13 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x2e3e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_13 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2e40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_13 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2e78 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_PARAMS_TABLE_13 =
{
	56,
	{
		{ dump_RDD_SPU_RESPONSE_PARAMS, set_RDD_SPU_RESPONSE_PARAMS, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_13 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2eb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPU_OFFLOAD_PARAMS_TABLE_13 =
{
	48,
	{
		{ dump_RDD_SPU_OFFLOAD_PARAMS, set_RDD_SPU_OFFLOAD_PARAMS, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ef0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_13 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPU_OFFLOAD_SCRATCHPAD_13 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f68 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPU_RESPONSE_DISPATCHER_CREDIT_TABLE_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_13 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_13 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2fa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_13 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_13 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_13 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x301f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_13 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x3020 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3034 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_13 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x3038 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x305f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_13 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x3060 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x307c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_13 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x3090 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x309c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_13 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x30a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_13 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x30ac },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_13 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x30bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_13 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_13 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x30d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_13 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30ec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30ed },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_13 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x30ee },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_13 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30ef },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_13 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x30f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_13 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_14 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_PD_TABLE_14 =
{
	16,
	{
		{ dump_RDD_PROCESSING_RX_DESCRIPTOR, set_RDD_PROCESSING_RX_DESCRIPTOR, 0x100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x110 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_14 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x120 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_14 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_14 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_14 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_14 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_14 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_STACK_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_14 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_RX_MIRRORING_SCRATCHPAD_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_14 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2788 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_14 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2790 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_14 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x27a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_14 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_14 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x27fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_14 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_14 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_14 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_14 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_WAN_VIQ_EXCLUSIVE_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x293e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x293f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_14 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2940 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x297e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x297f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_14 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_14 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x29be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_14 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_14 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_14 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_CNTR_TABLE_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_14 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2a40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_IND_PD_SCRATCH_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_14 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2a78 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_14 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a9f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DIRECT_FLOW_EPON_CONTROL_SCRATCH_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2aa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ab6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ab7 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_14 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2ab8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2adf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_14 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x2ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_14 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2af4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_14 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2af8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_14 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2afc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_14 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_14 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2b10 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_14 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b1c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_14 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2b20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_14 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2b3c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_14 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_14 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2b4c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_14 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b50 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b5c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_14 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x2b5d },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_DIRECT_ENABLE_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b5e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_14 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b5f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_14 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2b60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_14 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2b70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_14 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_14 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ba0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_14 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_15 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_15 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_15 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_15 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_SDR_DB_TABLE_15 =
{
	32,
	{
		{ dump_RDD_SCORE_SDR_DB_ENTRY, set_RDD_SCORE_SDR_DB_ENTRY, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_15 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x25c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_15 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_15 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DATA_TRACE_UPDATE_FIFO_TABLE_15 =
{
	16,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DATA_TRACE_SCRATCHPAD_15 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_15 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_15 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x287c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_15 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_15 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_15 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2948 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_15 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_15 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_15 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x29fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DATA_TRACE_PD_FIFO_TABLE_15 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_15 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2a40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_15 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2a7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_15 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2abe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2abf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_15 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2afe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2aff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_15 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_15 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DATA_TRACE_STACK_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_15 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2b70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_15 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_15 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2ba0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_15 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_15 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x2be0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_15 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bf4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_INTERRUPT_ID_DDR_ADDR_15 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2bf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_15 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c1f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_15 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2c20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_15 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c3c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2c5f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_15 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2c60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_15 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c6c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_15 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x2c70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_15 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_15 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_15 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c90 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_15 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2c9c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_15 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2ca0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_15 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_MSG_RING_DESCRIPTOR_TABLE_15 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_15 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x2cd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COALESCING_TABLE_15 =
{
	6,
	{
		{ dump_RDD_SCORE_COALESCING, set_RDD_SCORE_COALESCING, 0x2cd8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_15 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x2cde },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_15 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2ce0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_15 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x2cec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_15 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x2cf0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2cf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2cf9 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_15 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x2cfa },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_15 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2cfb },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_QSTAT_RING_DESCRIPTOR_TABLE_15 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_15 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2d20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_BNL_RING_DESCRIPTOR_TABLE_15 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2d40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_15 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_STREAM_TABLE_16 =
{
	392,
	{
		{ dump_RDD_TCPSPDTEST_STREAM, set_RDD_TCPSPDTEST_STREAM, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_SCRATCHPAD_16 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0xc80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_16 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0xd00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_4_TASKS_PACKET_BUFFER_16 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PKTGEN_TX_STREAM_TABLE_16 =
{
	144,
	{
		{ dump_RDD_PKTGEN_TX_STREAM_ENTRY, set_RDD_PKTGEN_TX_STREAM_ENTRY, 0x1800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDSVC_GEN0_STACK_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_16 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x1d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_16 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PKTGEN_SBPM_HDR_BNS_16 =
{
	4,
	{
		{ dump_RDD_PKTGEN_SBPM_HDR_BN, set_RDD_PKTGEN_SBPM_HDR_BN, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_16 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UDPSPDT_STREAM_RX_STAT_TABLE_16 =
{
	48,
	{
		{ dump_RDD_UDPSPDT_STREAM_RX_STAT, set_RDD_UDPSPDT_STREAM_RX_STAT, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDSVC_GEN1_STACK_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UDPSPDT_TX_PARAMS_TABLE_16 =
{
	24,
	{
		{ dump_RDD_UDPSPDT_TX_PARAMS, set_RDD_UDPSPDT_TX_PARAMS, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_TIMER_STACK_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDSVC_ANALYZER_STACK_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PKTGEN_TX_STREAM_SCRATCH_TABLE_16 =
{
	8,
	{
		{ dump_RDD_PKTGEN_TX_STREAM_SCRATCH_ENTRY, set_RDD_PKTGEN_TX_STREAM_SCRATCH_ENTRY, 0x2bb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_16 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_16 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2bfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UDPSPDT_STREAM_TX_STAT_TABLE_16 =
{
	40,
	{
		{ dump_RDD_UDPSPDT_STREAM_TX_STAT, set_RDD_UDPSPDT_STREAM_TX_STAT, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_16 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2d40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDSVC_TCPSPDTEST_COMMON_TABLE_16 =
{
	2,
	{
		{ dump_RDD_SPDSVC_TCPSPDTEST_COMMON_ENTRY, set_RDD_SPDSVC_TCPSPDTEST_COMMON_ENTRY, 0x2d7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_STACK_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_DOWNLOAD_STACK_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e90 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_16 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2ea0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_16 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2efe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2eff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_16 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_16 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_16 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_16 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ffc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_16 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_16 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_16 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDSVC_ANALYZER_UPDATE_FIFO_TABLE_16 =
{
	16,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDSVC_ANALYZER_PD_FIFO_TABLE_16 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDSVC_GEN_PARAMS_TABLE_16 =
{
	60,
	{
		{ dump_RDD_SPDSVC_GEN_PARAMS, set_RDD_SPDSVC_GEN_PARAMS, 0x31c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x31fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_DOWNLOAD_UPDATE_FIFO_TABLE_16 =
{
	16,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_DOWNLOAD_PD_FIFO_TABLE_16 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_16 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x32c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_16 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x32f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_UPDATE_FIFO_TABLE_16 =
{
	16,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x3300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_PD_FIFO_TABLE_16 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x3380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_16 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x33c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_ENGINE_GLOBAL_TABLE_16 =
{
	20,
	{
		{ dump_RDD_TCPSPDTEST_ENGINE_GLOBAL_INFO, set_RDD_TCPSPDTEST_ENGINE_GLOBAL_INFO, 0x33e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33f4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_16 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x33f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_16 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_16 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x3420 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3434 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3438 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_16 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3440 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x345f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PKTGEN_SBPM_EXTS_16 =
{
	4,
	{
		{ dump_RDD_PKTGEN_SBPM_EXT, set_RDD_PKTGEN_SBPM_EXT, 0x3460 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3480 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x349f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PKTGEN_SBPM_PREALLOC_16 =
{
	8,
	{
		{ dump_RDD_SBPM_ALLOC_REPLY, set_RDD_SBPM_ALLOC_REPLY, 0x34a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x34b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PKTGEN_FPM_UG_MGMT_16 =
{
	20,
	{
		{ dump_RDD_PKTGEN_FPM_UG_MGMT_ENTRY, set_RDD_PKTGEN_FPM_UG_MGMT_ENTRY, 0x34c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x34d4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_16 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x34d8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_16 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x34e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_16 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x34fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDSVC_GEN_DISPATCHER_CREDIT_TABLE_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3510 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_16 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x351c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_DOWNLOAD_DISPATCHER_CREDIT_TABLE_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3520 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_16 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x352c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x352e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x352f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_DISPATCHER_CREDIT_TABLE_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3530 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_16 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x353c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_16 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x353d },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TCPSPDTEST_UPLOAD_TIMER_DISPATCHER_CREDIT_TABLE_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3540 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_16 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x3550 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_16 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x3560 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3570 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UDPSPDT_SCRATCH_TABLE_16 =
{
	8,
	{
		{ dump_RDD_UDPSPDT_SCRATCH_IPERF3_RX, set_RDD_UDPSPDT_SCRATCH_IPERF3_RX, 0x3580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PKTGEN_CURR_SBPM_HDR_PTR_16 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3588 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PKTGEN_NUM_OF_AVAIL_SBPM_HDRS_16 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3598 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PKTGEN_SBPM_END_PTR_16 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x35a8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_16 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x35b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PKTGEN_BBMSG_REPLY_SCRATCH_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_16 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x35d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_16 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x35e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_16 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x35f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_16 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_TX_SCRATCHPAD_17 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_17 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPO_TASKS_PACKET_BUFFER_17 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_17 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_17 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_TX_FROM_ABS_STACK_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_17 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_TX_FPM_STACK_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_17 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2bc8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_COALESCING_TABLE_17 =
{
	16,
	{
		{ dump_RDD_CPU_INTERRUPT_COALESCING_ENTRY, set_RDD_CPU_INTERRUPT_COALESCING_ENTRY, 0x2bd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_17 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2be0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SRAM_PD_FIFO_17 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_17 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_TX_REPRO_STACK_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2eb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_17 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_17 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_17 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_17 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2f7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_17 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_17 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_17 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_INT_INTERRUPT_SCRATCH_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SG_CONTEXT_TABLE_17 =
{
	64,
	{
		{ dump_RDD_SG_CONTEXT_ENTRY, set_RDD_SG_CONTEXT_ENTRY, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_17 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x3180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_17 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x31e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SG_DESC_TABLE_17 =
{
	48,
	{
		{ dump_RDD_SG_DESC_ENTRY, set_RDD_SG_DESC_ENTRY, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_STACK_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3260 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_17 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x32c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x32d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_17 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x32e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_17 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x3300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_17 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x333e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_17 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3340 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x337e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x337f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_17 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x3380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33be },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x33bf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_17 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x33c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_17 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x33f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT QUEUE_THRESHOLD_VECTOR_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3438 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_TX_ABS_TRANSMIT_PD_17 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x3440 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_17 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3480 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_FLOW_ENABLE_TABLE_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x34a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x34bb },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x34bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_17 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x34c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x34df },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_FLOW_ENCRYPT_TABLE_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x34e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x34fb },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x34fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RING_CPU_TX_DESCRIPTOR_DATA_TABLE_17 =
{
	16,
	{
		{ dump_RDD_RING_CPU_TX_DESCRIPTOR, set_RDD_RING_CPU_TX_DESCRIPTOR, 0x3500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_17 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x3520 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3534 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_17 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x3538 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3540 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x355f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_TX_RING_DESCRIPTOR_TABLE_17 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x3560 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RING_CPU_TX_DESCRIPTOR_DATA_ABS_TABLE_17 =
{
	16,
	{
		{ dump_RDD_RING_CPU_TX_DESCRIPTOR, set_RDD_RING_CPU_TX_DESCRIPTOR, 0x3580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3590 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x359c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_17 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x35a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x35d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_17 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x35dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_17 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x35e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_17 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x35ec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_17 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x35f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_17 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x35fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_17 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x35fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_17 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x35ff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_DESCRIPTOR_TABLE_17 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x3610 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE_17 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x3620 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_INTERRUPT_SCRATCH_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3630 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPROC2_TRANSMIT_TASK_WAKE_UP_BB_MSG_17 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x3638 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_17 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3640 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_17 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3650 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_17 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x3660 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_2_TRANSMIT_TASK_WAKE_UP_BB_MSG_17 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x3670 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE_17 =
{
	8,
	{
		{ dump_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, set_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, 0x3678 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_TX_RING_INDICES_VALUES_TABLE_17 =
{
	4,
	{
		{ dump_RDD_CPU_TX_RING_INDICES, set_RDD_CPU_TX_RING_INDICES, 0x3680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_17 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x3688 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SHADOW_RD_IDX_17 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3690 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_SHADOW_WR_IDX_17 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3698 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_17 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x36a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RECYCLE_NEXT_PTR_TABLE_17 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x36b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_COMPLETE_COMMON_RADIO_DATA_18 =
{
	192,
	{
		{ dump_RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY, set_RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_18 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_18 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_18 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_18 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_18 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_18 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_18 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_18 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x28fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_0_STACK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2970 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_1_STACK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_18 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x29f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_2_STACK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_TX_COMPLETE_VALUE_18 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x2a70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_18 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_18 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_REPLY_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2b40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_18 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_18 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_FLOW_RING_BUFFER_18 =
{
	16,
	{
		{ dump_RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT, set_RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_18 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RX_POST_FLOW_RING_BUFFER_18 =
{
	16,
	{
		{ dump_RDD_DHD_RX_POST_DESCRIPTOR_HWSPC, set_RDD_DHD_RX_POST_DESCRIPTOR_HWSPC, 0x2c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_0_STACK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_1_STACK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_2_STACK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_18 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_18 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2dbe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_18 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_18 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e3e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2e3f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_18 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2e40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_18 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x2e7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_18 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_18 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2eb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_18 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_18 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2ee0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_18 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_18 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_18 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f5f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_18 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x2f60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_18 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f74 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_18 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2f78 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_18 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_RX_COMPLETE_VALUE_18 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x2fa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_RX_POST_VALUE_18 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x2fb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2fdf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_CPU_INT_ID_18 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_18 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2ff0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_18 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ffc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_FLOW_RING_BUFFER_18 =
{
	8,
	{
		{ dump_RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32, set_RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_18 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x3020 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_18 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x303c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_18 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_18 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x3050 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_18 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x305c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_18 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3060 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_18 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x306c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_18 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3070 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_18 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_18 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x3090 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RX_POST_RING_SIZE_18 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x3098 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RX_COMPLETE_RING_SIZE_18 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x30a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_TX_COMPLETE_RING_SIZE_18 =
{
	2,
	{
		{ dump_RDD_DHD_RING_SIZE, set_RDD_DHD_RING_SIZE, 0x30a8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_18 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x30b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_18 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x30b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_18 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_18 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x30cc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_MIRRORING_MINIFPM_PARAMS_18 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30d8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30d9 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_18 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x30da },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_18 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x30db },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_18 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_19 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_19 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_19 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST0_STACK_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST1_STACK_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_19 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_19 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_19 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_19 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_19 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_19 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_19 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_19 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2dfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_19 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_19 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2e60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_19 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_MAX_REPLICATION_FLAG_TABLE_19 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ebe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_19 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2efe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2eff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_19 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_19 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_19 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_19 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_19 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2fb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_19 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_19 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_19 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_19 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x3020 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_19 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3034 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_19 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3038 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_19 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x305f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3060 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_19 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3070 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x309f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_19 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x30a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_19 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_19 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_19 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x30d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_19 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_19 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_19 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30ec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_19 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_19 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x30fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_19 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_19 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3110 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_19 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x3120 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_19 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x3128 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_19 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x3130 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_19 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x313c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_19 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_19 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x3144 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3146 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3147 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_19 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x3148 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_19 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3149 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST_KEY_MASK_19 =
{
	4,
	{
		{ dump_RDD_MULTICAST_KEY_MASK_ENTRY, set_RDD_MULTICAST_KEY_MASK_ENTRY, 0x3160 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_20 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_20 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_20 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST0_STACK_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST1_STACK_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_20 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_20 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_20 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_20 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_20 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_20 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_20 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_20 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2dfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_20 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_20 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2e60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_20 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_MAX_REPLICATION_FLAG_TABLE_20 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ebe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_20 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2efe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2eff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_20 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_20 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_20 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_20 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_20 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2fb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_20 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_20 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_20 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_20 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x3020 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_20 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3034 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_20 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3038 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_20 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x305f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3060 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_20 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3070 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x309f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_20 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x30a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_20 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_20 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_20 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x30d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_20 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_20 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_20 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30ec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_20 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_20 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x30fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_20 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_20 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3110 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_20 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x3120 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_20 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x3128 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_20 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x3130 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_20 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x313c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_20 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_20 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x3144 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3146 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3147 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_20 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x3148 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_20 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3149 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST_KEY_MASK_20 =
{
	4,
	{
		{ dump_RDD_MULTICAST_KEY_MASK_ENTRY, set_RDD_MULTICAST_KEY_MASK_ENTRY, 0x3160 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_21 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_21 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_21 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST0_STACK_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST1_STACK_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_21 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_21 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_21 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_21 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_21 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_21 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_21 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_21 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2dfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_21 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_21 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2e60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_21 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_MAX_REPLICATION_FLAG_TABLE_21 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ebe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_21 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2efe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2eff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_21 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_21 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_21 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_21 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_21 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2fb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_21 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_21 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_21 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_21 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x3020 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_21 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3034 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_21 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3038 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_21 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x305f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3060 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_21 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3070 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x309f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_21 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x30a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_21 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_21 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_21 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x30d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_21 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_21 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_21 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30ec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_21 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_21 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x30fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_21 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_21 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3110 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_21 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x3120 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_21 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x3128 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_21 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x3130 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_21 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x313c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_21 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_21 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x3144 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3146 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3147 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_21 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x3148 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_21 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3149 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST_KEY_MASK_21 =
{
	4,
	{
		{ dump_RDD_MULTICAST_KEY_MASK_ENTRY, set_RDD_MULTICAST_KEY_MASK_ENTRY, 0x3160 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_22 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_22 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_22 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST0_STACK_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST1_STACK_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_22 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_22 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_22 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_22 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_22 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_22 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_22 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_22 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2dfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_22 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_22 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2e60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_22 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_MAX_REPLICATION_FLAG_TABLE_22 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ebe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_22 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2efe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2eff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_22 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_22 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_22 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_22 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_22 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2fb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_22 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_22 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_22 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_22 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x3020 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_22 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3034 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_22 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3038 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_22 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x305f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3060 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_22 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3070 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x309f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_22 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x30a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_22 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_22 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_22 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x30d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_22 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_22 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_22 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30ec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_22 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_22 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x30fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_22 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_22 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3110 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_22 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x3120 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_22 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x3128 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_22 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x3130 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_22 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x313c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_22 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_22 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x3144 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3146 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3147 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_22 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x3148 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_22 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3149 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST_KEY_MASK_22 =
{
	4,
	{
		{ dump_RDD_MULTICAST_KEY_MASK_ENTRY, set_RDD_MULTICAST_KEY_MASK_ENTRY, 0x3160 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_23 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING0_STACK_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING1_STACK_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING2_STACK_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING3_STACK_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING4_STACK_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_23 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_8_TASKS_PACKET_BUFFER_23 =
{
	512,
	{
		{ dump_RDD_PACKET_BUFFER, set_RDD_PACKET_BUFFER, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING5_STACK_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING6_STACK_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING7_STACK_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST0_STACK_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_METER_TABLE_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST1_STACK_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_AND_VPORT_TO_METER_TABLE_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x29c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_FLOW_TABLE_23 =
{
	2,
	{
		{ dump_RDD_RX_FLOW_ENTRY, set_RDD_RX_FLOW_ENTRY, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT POLICER_PARAMS_TABLE_23 =
{
	2,
	{
		{ dump_RDD_POLICER_PARAMS_ENTRY, set_RDD_POLICER_PARAMS_ENTRY, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_DATA_COLLECTION_PROFILE_TABLE_23 =
{
	24,
	{
		{ dump_RDD_SCORE_DATA_COLLECTION_PROFILE, set_RDD_SCORE_DATA_COLLECTION_PROFILE, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_TABLE_23 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DOS_DROP_REASONS_CFG_23 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2cfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_PROFILE_TABLE_23 =
{
	8,
	{
		{ dump_RDD_INGRESS_FILTER_CTRL, set_RDD_INGRESS_FILTER_CTRL, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_TABLE_23 =
{
	4,
	{
		{ dump_RDD_VPORT_CFG_ENTRY, set_RDD_VPORT_CFG_ENTRY, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_23 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2dfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TR471_SPDSVC_RX_PKT_ID_TABLE_23 =
{
	12,
	{
		{ dump_RDD_TR471_SPDSVC_RX_PKT_ID, set_RDD_TR471_SPDSVC_RX_PKT_ID, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_GEN_PARAM_23 =
{
	4,
	{
		{ dump_RDD_SPDTEST_GEN_CFG, set_RDD_SPDTEST_GEN_CFG, 0x2e60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT HOST_TX_TRUNCATE_MIRRORING_TABLE_23 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_MAX_REPLICATION_FLAG_TABLE_23 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ebe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_QUEUE_TABLE_23 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2efe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDTEST_NUM_OF_RX_FLOWS_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2eff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PARSER_KEY_BUILD_TABLE_23 =
{
	32,
	{
		{ dump_RDD_PARSER_KEY_BUILD_ENTRY, set_RDD_PARSER_KEY_BUILD_ENTRY, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_23 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2f20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_CFG_EX_TABLE_23 =
{
	2,
	{
		{ dump_RDD_VPORT_CFG_EX_ENTRY, set_RDD_VPORT_CFG_EX_ENTRY, 0x2f40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LOOPBACK_WAN_FLOW_TABLE_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2f7f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PADDING_ZERO_BUFFER_23 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x2f80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_23 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x2fb8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_STATUS_TABLE_23 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2fc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_23 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2fe0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_METER_TO_POLICER_TABLE_23 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_23 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x3020 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_23 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3034 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MCAST_RDC_IN_FLIGHT_COUNTER_23 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3038 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_RL_OVERHEAD_TABLE_23 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x3040 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x305f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT INGRESS_FILTER_L2_REASON_TABLE_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3060 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RSS_INDIRECTION_TABLE_23 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3070 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x309f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_23 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x30a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_23 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BITS_CALC_MASKS_TABLE_23 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_23 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x30d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_COLLECT_DROP_BITMAP_TABLE_23 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PROCESSING_CSO_STAT_TABLE_23 =
{
	12,
	{
		{ dump_RDD_PROCESSING_CSO_STAT, set_RDD_PROCESSING_CSO_STAT, 0x30e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_23 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30ec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_23 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x30f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RX_MIRRORING_CONFIGURATION_23 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x30fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_23 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x3100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_ID_TO_SBPM_BB_ID_TABLE_23 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x3110 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SCORE_CFG_TABLE_23 =
{
	8,
	{
		{ dump_RDD_SCORE_CFG_ENTRY, set_RDD_SCORE_CFG_ENTRY, 0x3120 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_DDR_CTX_TABLE_ADDRESS_23 =
{
	8,
	{
		{ dump_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, set_RDD_IPTV_DDR_CTX_TABLE_ADDRESS, 0x3128 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_23 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x3130 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRRORING_CONFIGURATION_23 =
{
	4,
	{
		{ dump_RDD_MIRRORING_DESCRIPTOR, set_RDD_MIRRORING_DESCRIPTOR, 0x313c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_23 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x3140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_23 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x3144 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3146 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3147 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IPTV_CLASSIFICATION_CFG_TABLE_23 =
{
	1,
	{
		{ dump_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, set_RDD_IPTV_CLASSIFICATION_CFG_ENTRY, 0x3148 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_23 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x3149 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MULTICAST_KEY_MASK_23 =
{
	4,
	{
		{ dump_RDD_MULTICAST_KEY_MASK_ENTRY, set_RDD_MULTICAST_KEY_MASK_ENTRY, 0x3160 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DS_TM_TM_FLOW_CNTR_TABLE_24 =
{
	1,
	{
		{ dump_RDD_TM_FLOW_CNTR_ENTRY, set_RDD_TM_FLOW_CNTR_ENTRY, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_RL_UPDATE_RESPONSE_24 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU1_RL_UPDATE_RESPONSE_24 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x48 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU2_RL_UPDATE_RESPONSE_24 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x50 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU3_RL_UPDATE_RESPONSE_24 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x58 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU4_RL_UPDATE_RESPONSE_24 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_AQM_UPDATE_STATUS_RESPONSE_24 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x68 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU1_AQM_UPDATE_STATUS_RESPONSE_24 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU2_AQM_UPDATE_STATUS_RESPONSE_24 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x78 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU3_AQM_UPDATE_STATUS_RESPONSE_24 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU4_AQM_UPDATE_STATUS_RESPONSE_24 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x88 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT AQM_PROBABILITY_CALC_DESCRIPTOR_24 =
{
	16,
	{
		{ dump_RDD_AQM_PROBABILITY_CALC_DESCRIPTOR, set_RDD_AQM_PROBABILITY_CALC_DESCRIPTOR, 0x90 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_24 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0xa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU0_STACK_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT AQM_QUEUE_CFG_TABLE_24 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_CFG, set_RDD_AQM_QUEUE_CFG, 0x100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RL_UPDATE_TASK_DESCRIPTOR_24 =
{
	24,
	{
		{ dump_RDD_RL_UPDATE_TASK_DESCRIPTOR, set_RDD_RL_UPDATE_TASK_DESCRIPTOR, 0x1a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_24 =
{
	8,
	{
		{ dump_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, set_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, 0x1b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU1_STACK_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_AQM_STATS_TABLE_24 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_TASK_DESCRIPTOR_24 =
{
	8,
	{
		{ dump_RDD_DRIVER_SERVICE_TASK_DESCRIPTOR, set_RDD_DRIVER_SERVICE_TASK_DESCRIPTOR, 0x328 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_24 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x330 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x33c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU2_STACK_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x340 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_STACK_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT AQM_QUEUE_TABLE_24 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU1_STACK_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU2_STACK_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU3_STACK_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_24 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU1_AQM_STATS_TABLE_24 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0xa00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FLUSH_STATUS_BB_MSG_24 =
{
	8,
	{
		{ dump_RDD_GSU_FLUSH_STATUS_BB_MSG, set_RDD_GSU_FLUSH_STATUS_BB_MSG, 0xb28 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_24 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0xb30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU3_STACK_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU4_STACK_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU2_AQM_STATS_TABLE_24 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_24 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0xd28 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG_24 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0xd30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU1_TRANSMIT_TASK_WAKE_UP_BB_MSG_24 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0xd38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU4_STACK_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xd40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_TABLE_24 =
{
	8,
	{
		{ dump_RDD_DRIVER_SERVICE_REQUEST, set_RDD_DRIVER_SERVICE_REQUEST, 0xd80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU3_AQM_STATS_TABLE_24 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU2_TRANSMIT_TASK_WAKE_UP_BB_MSG_24 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0xf28 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU3_TRANSMIT_TASK_WAKE_UP_BB_MSG_24 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0xf30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU4_TRANSMIT_TASK_WAKE_UP_BB_MSG_24 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0xf38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_RL_STACK_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU_SETTING_TABLE_24 =
{
	16,
	{
		{ dump_RDD_GSU_SETTING, set_RDD_GSU_SETTING, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DS_TM_SCHRNR_PTR_UPDATE_24 =
{
	8,
	{
		{ dump_RDD_SCHRNR_PTR_UPDATE_64, set_RDD_SCHRNR_PTR_UPDATE_64, 0xfd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_STATUS_BB_MSG_24 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0xff8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU4_AQM_STATS_TABLE_24 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU1_TRANSMIT_TASK_STATUS_BB_MSG_24 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x1128 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU2_TRANSMIT_TASK_STATUS_BB_MSG_24 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x1130 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU3_TRANSMIT_TASK_STATUS_BB_MSG_24 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x1138 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_AQM_STACK_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1140 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_STACK_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1180 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_24 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0x11c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DS_TM_BB_DESTINATION_TABLE_24 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x11fe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_UPDATE_FIFO_TABLE_24 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x1200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_PD_24 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x1280 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU1_UPDATE_FIFO_TABLE_24 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x1300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU1_TRANSMIT_PD_24 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x1380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU2_UPDATE_FIFO_TABLE_24 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x1400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU2_TRANSMIT_PD_24 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x1480 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU3_UPDATE_FIFO_TABLE_24 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x1500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU3_TRANSMIT_PD_24 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x1580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU4_UPDATE_FIFO_TABLE_24 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x1600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU4_TRANSMIT_PD_24 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x1680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DS_TM_CPU_TX_ABS_COUNTERS_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DS_TM_TRANSMIT_MIRROR_PORT_INFO_24 =
{
	12,
	{
		{ dump_RDD_TRANSMIT_MIRROR_PORT_INFO, set_RDD_TRANSMIT_MIRROR_PORT_INFO, 0x1780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x17bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_24 =
{
	40,
	{
		{ dump_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, set_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, 0x17c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DS_TM_MIRRNR_PTR_UPDATE_64_24 =
{
	8,
	{
		{ dump_RDD_MIRRNR_PTR_UPDATE_64, set_RDD_MIRRNR_PTR_UPDATE_64, 0x1810 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU4_TRANSMIT_TASK_STATUS_BB_MSG_24 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x1838 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_24 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x1840 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x185f },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_24 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x1860 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x187c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_UPDATE_FIFO_TASK_DESCRIPTOR_24 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x1888 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU1_UPDATE_FIFO_TASK_DESCRIPTOR_24 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x1890 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU2_UPDATE_FIFO_TASK_DESCRIPTOR_24 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x1898 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU3_UPDATE_FIFO_TASK_DESCRIPTOR_24 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x18a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU4_UPDATE_FIFO_TASK_DESCRIPTOR_24 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x18a8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_DESCRIPTOR_24 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x18b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_COUNT_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x18b8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_RL_COUNT_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x18bc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU1_TRANSMIT_TASK_DESCRIPTOR_24 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x18c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x18c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DS_TM_FIRST_QUEUE_MAPPING_24 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x18cc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x18ce },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x18cf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU2_TRANSMIT_TASK_DESCRIPTOR_24 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x18d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x18d8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x18d9 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x18da },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BACKUP_BBH_INGRESS_COUNTERS_TABLE_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x18db },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BACKUP_BBH_EGRESS_COUNTERS_TABLE_24 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x18dc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU3_TRANSMIT_TASK_DESCRIPTOR_24 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x18e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU4_TRANSMIT_TASK_DESCRIPTOR_24 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x18f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU1_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU2_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU3_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU4_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_TOTAL_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_OFFSET_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aac },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU1_WAKEUP_COUNTS_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ab0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU1_TOTAL_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ab4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU1_LAST_NUM_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ab8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU1_OFFSET_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2abc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU2_WAKEUP_COUNTS_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU2_TOTAL_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ac4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU2_LAST_NUM_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ac8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU2_OFFSET_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2acc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU3_WAKEUP_COUNTS_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ad0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU3_TOTAL_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ad4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU3_LAST_NUM_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ad8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU3_OFFSET_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2adc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU4_WAKEUP_COUNTS_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU4_TOTAL_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ae4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU4_LAST_NUM_PD_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ae8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU4_OFFSET_EMU_DBG_MEM_24 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU0_STACK_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_RL_UPDATE_RESPONSE_25 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_TASK_DESCRIPTOR_25 =
{
	8,
	{
		{ dump_RDD_DRIVER_SERVICE_TASK_DESCRIPTOR, set_RDD_DRIVER_SERVICE_TASK_DESCRIPTOR, 0x48 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT AQM_PROBABILITY_CALC_DESCRIPTOR_25 =
{
	16,
	{
		{ dump_RDD_AQM_PROBABILITY_CALC_DESCRIPTOR, set_RDD_AQM_PROBABILITY_CALC_DESCRIPTOR, 0x50 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FLUSH_STATUS_BB_MSG_25 =
{
	8,
	{
		{ dump_RDD_GSU_FLUSH_STATUS_BB_MSG, set_RDD_GSU_FLUSH_STATUS_BB_MSG, 0x60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_AQM_UPDATE_STATUS_RESPONSE_25 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x68 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT NULL_BUFFER_25 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT US_TM_TM_FLOW_CNTR_TABLE_25 =
{
	1,
	{
		{ dump_RDD_TM_FLOW_CNTR_ENTRY, set_RDD_TM_FLOW_CNTR_ENTRY, 0x80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPORTING_QUEUE_ACCUMULATED_TABLE_25 =
{
	16,
	{
		{ dump_RDD_QM_QUEUE_COUNTER_DATA, set_RDD_QM_QUEUE_COUNTER_DATA, 0x100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_AQM_STATS_TABLE_25 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CHANNEL_STASH_LEFTOVER_TABLE_25 =
{
	8,
	{
		{ dump_RDD_CHANNEL_STASH_LEFTOVER_ENTRY, set_RDD_CHANNEL_STASH_LEFTOVER_ENTRY, 0x328 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DISPATCHER_CREDIT_TABLE_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x330 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GHOST_REPORTING_GLOBAL_CFG_25 =
{
	4,
	{
		{ dump_RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY, set_RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY, 0x33c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_RL_STACK_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x340 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_STACK_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT AQM_QUEUE_TABLE_25 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_TABLE_25 =
{
	8,
	{
		{ dump_RDD_DRIVER_SERVICE_REQUEST, set_RDD_DRIVER_SERVICE_REQUEST, 0x680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT AQM_QUEUE_CFG_TABLE_25 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_CFG, set_RDD_AQM_QUEUE_CFG, 0x700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_25 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x7a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_AQM_STACK_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x7c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT AGG_PLEN_BACKLOG_PTR_25 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT LLID_QUEUE_TABLE_25 =
{
	1,
	{
		{ dump_RDD_LLID_QUEUE_DESCRIPTOR, set_RDD_LLID_QUEUE_DESCRIPTOR, 0xd00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPORTING_STACK_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xda0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_STACK_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xdc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPORTING_QUEUE_COUNTER_TABLE_25 =
{
	2,
	{
		{ dump_RDD_REPORTING_QUEUE_COUNTER, set_RDD_REPORTING_QUEUE_COUNTER, 0xe00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_25 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0xf08 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_25 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0xf10 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xf1c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RL_UPDATE_TASK_DESCRIPTOR_25 =
{
	24,
	{
		{ dump_RDD_RL_UPDATE_TASK_DESCRIPTOR, set_RDD_RL_UPDATE_TASK_DESCRIPTOR, 0xf20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE_25 =
{
	8,
	{
		{ dump_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, set_RDD_BBH_TX_WAKE_UP_DATA_ENTRY, 0xf38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf61 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PON_TM_TX_TRUNCATE_MIRRORING_TABLE_25 =
{
	2,
	{
		{ dump_RDD_MIRRORING_TRUNCATE_ENTRY, set_RDD_MIRRORING_TRUNCATE_ENTRY, 0xf62 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xf64 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG_25 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0xf68 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_25 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0xf70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_FPM_BUFMNG_RELEASE_STACK_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT AGG_PLEN_BACKLOG_25 =
{
	16,
	{
		{ dump_RDD_REPORTING_AGG_PLEN_BACKLOG, set_RDD_REPORTING_AGG_PLEN_BACKLOG, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_RING_BUFMGT_CNT_TABLE_25 =
{
	264,
	{
		{ dump_RDD_FPM_RING_BUFMNG_CNT, set_RDD_FPM_RING_BUFMNG_CNT, 0x1a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT US_TM_SCHRNR_PTR_UPDATE_25 =
{
	8,
	{
		{ dump_RDD_SCHRNR_PTR_UPDATE_64, set_RDD_SCHRNR_PTR_UPDATE_64, 0x1b08 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_STATUS_BB_MSG_25 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x1b48 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_UPDATE_FIFO_TASK_DESCRIPTOR_25 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x1b50 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1b58 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_COUNT_EMU_DBG_MEM_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1b5c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_25 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x1b60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_RL_COUNT_EMU_DBG_MEM_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1b7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT US_TM_TRANSMIT_MIRROR_PORT_INFO_25 =
{
	12,
	{
		{ dump_RDD_TRANSMIT_MIRROR_PORT_INFO, set_RDD_TRANSMIT_MIRROR_PORT_INFO, 0x1b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GHOST_REPORTING_QUEUE_STATUS_BIT_VECTOR_TABLE_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1be0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1bf4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT US_TM_BBH_TX_WAN_0_FIFO_BYTES_USED_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1bf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT US_TM_WAN_0_BB_DESTINATION_TABLE_25 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x1bfc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PON_TM_VPORT_TO_RL_OVERHEAD_TABLE_25 =
{
	1,
	{
		{ dump_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, set_RDD_VPORT_TO_RL_OVERHEAD_ENTRY, 0x1bfe },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1bff },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPORTING_QUEUE_DESCRIPTOR_TABLE_25 =
{
	4,
	{
		{ dump_RDD_REPORTING_QUEUE_DESCRIPTOR, set_RDD_REPORTING_QUEUE_DESCRIPTOR, 0x1c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT US_TM_MIRRNR_PTR_UPDATE_64_25 =
{
	8,
	{
		{ dump_RDD_MIRRNR_PTR_UPDATE_64, set_RDD_MIRRNR_PTR_UPDATE_64, 0x1e10 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_DESCRIPTOR_25 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x1e50 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MAC_TYPE_25 =
{
	2,
	{
		{ dump_RDD_MAC_TYPE_ENTRY, set_RDD_MAC_TYPE_ENTRY, 0x1e58 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT US_TM_FIRST_QUEUE_MAPPING_25 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x1e5a },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1e5c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1e5d },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BBH_TX_US_WAN_0_FIFO_BYTES_THRESHOLD_25 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x1e5e },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT QUEUE_TO_REPORT_BIT_VECTOR_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1e60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1e74 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1e75 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT WAN_0_BBH_TX_FIFO_SIZE_25 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1e76 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU_SETTING_TABLE_25 =
{
	16,
	{
		{ dump_RDD_GSU_SETTING, set_RDD_GSU_SETTING, 0x1e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1ee0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_PD_EMU_DBG_MEM_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_WAN_TOTAL_PD_EMU_DBG_MEM_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BBMSG_COUNT_PER_CHAN_EMU_DBG_MEM_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x21a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_PD_25 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x2240 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT US_TM_TX_OCTETS_COUNTERS_TABLE_25 =
{
	8,
	{
		{ dump_RDD_PACKETS_AND_BYTES, set_RDD_PACKETS_AND_BYTES, 0x22c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPORTING_COUNTER_TABLE_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_25 =
{
	40,
	{
		{ dump_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, set_RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_25 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_UPDATE_FIFO_TABLE_25 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT US_TM_CPU_TX_ABS_COUNTERS_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_TOTAL_PD_EMU_DBG_MEM_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_OFFSET_EMU_DBG_MEM_25 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aac },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU0_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_RL_UPDATE_RESPONSE_26 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT COMMON_REPROC_TRANSMIT_PD_26 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x48 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_AQM_UPDATE_STATUS_RESPONSE_26 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x68 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT AQM_PROBABILITY_CALC_DESCRIPTOR_26 =
{
	16,
	{
		{ dump_RDD_AQM_PROBABILITY_CALC_DESCRIPTOR, set_RDD_AQM_PROBABILITY_CALC_DESCRIPTOR, 0x70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RING_INTERRUPT_COUNTER_TABLE_26 =
{
	8,
	{
		{ dump_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, set_RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY, 0x100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_REPROC0_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_TX_COALESCE_BUFFER_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_TABLE_26 =
{
	8,
	{
		{ dump_RDD_DRIVER_SERVICE_REQUEST, set_RDD_DRIVER_SERVICE_REQUEST, 0x380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_SCRATCHPAD_26 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FLOW_RING_CACHE_CTX_TABLE_26 =
{
	16,
	{
		{ dump_RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY, set_RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY, 0x800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_L2_HEADER_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xb00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_REPROC1_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xbc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_POST_COMMON_RADIO_DATA_26 =
{
	192,
	{
		{ dump_RDD_DHD_POST_COMMON_RADIO_ENTRY, set_RDD_DHD_POST_COMMON_RADIO_ENTRY, 0xc00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xf00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_AUX_INT_SCRATCHPAD_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0xfb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_RL_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0xfc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_AUX_INFO_CACHE_TABLE_26 =
{
	32,
	{
		{ dump_RDD_DHD_AUX_INFO_CACHE_ENTRY, set_RDD_DHD_AUX_INFO_CACHE_ENTRY, 0x1000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_AQM_STATS_TABLE_26 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0x1600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_TASK_DESCRIPTOR_26 =
{
	8,
	{
		{ dump_RDD_DRIVER_SERVICE_TASK_DESCRIPTOR, set_RDD_DRIVER_SERVICE_TASK_DESCRIPTOR, 0x1728 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_LOCAL_SCRATCH_26 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x1730 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_AQM_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1740 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RXQ_SCRATCH_TABLE_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT AQM_QUEUE_TABLE_26 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0x1800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_0_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_CPU_INT_ID_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1bb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_26 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x1c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_PD_FIFO_TABLE_26 =
{
	16,
	{
		{ dump_RDD_DHD_PROCESSING_QM_DESCRIPTOR, set_RDD_DHD_PROCESSING_QM_DESCRIPTOR, 0x1e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_PD_EMU_DBG_MEM_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_1_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TC_TO_CPU_RXQ_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x21b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_DOORBELL_TX_POST_VALUE_26 =
{
	4,
	{
		{ dump_RDD_DHD_DOORBELL, set_RDD_DHD_DOORBELL, 0x2200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EXC_TC_TO_CPU_RXQ_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2310 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_26 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2360 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_26 =
{
	8,
	{
		{ dump_RDD_GENERAL_TIMER_ENTRY, set_RDD_GENERAL_TIMER_ENTRY, 0x2380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_NOGSU_PD_FIFO_TABLE_26 =
{
	16,
	{
		{ dump_RDD_PD_FIFO_ENTRY, set_RDD_PD_FIFO_ENTRY, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU_SETTING_TABLE_26 =
{
	16,
	{
		{ dump_RDD_GSU_SETTING, set_RDD_GSU_SETTING, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_MIRRORING_DISPATCHER_CREDIT_TABLE_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x25d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_26 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x25e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_XPM_PD_FIFO_TABLE_26 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_DESCRIPTOR_TABLE_26 =
{
	2,
	{
		{ dump_RDD_BUFMNG_DESCRIPTOR_ENTRY, set_RDD_BUFMNG_DESCRIPTOR_ENTRY, 0x26c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FLUSH_STATUS_BB_MSG_26 =
{
	8,
	{
		{ dump_RDD_GSU_FLUSH_STATUS_BB_MSG, set_RDD_GSU_FLUSH_STATUS_BB_MSG, 0x26e8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_DISPATCHER_CREDIT_TABLE_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x26f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x26fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_2_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_REASON_TO_TC_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x27b0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_26 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x27f0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x27fc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT AQM_QUEUE_CFG_TABLE_26 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_CFG, set_RDD_AQM_QUEUE_CFG, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_TIMER_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RXQ_DATA_BUF_TYPE_TABLE_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_UPDATE_FIFO_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x28e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_TX_POST_UPDATE_FIFO_TABLE_26 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_STACK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_ID_DDR_ADDR_26 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x29c8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_INTERRUPT_COALESCING_TABLE_26 =
{
	16,
	{
		{ dump_RDD_CPU_INTERRUPT_COALESCING_ENTRY, set_RDD_CPU_INTERRUPT_COALESCING_ENTRY, 0x29d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RL_UPDATE_TASK_DESCRIPTOR_26 =
{
	24,
	{
		{ dump_RDD_RL_UPDATE_TASK_DESCRIPTOR, set_RDD_RL_UPDATE_TASK_DESCRIPTOR, 0x29e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_26 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x29f8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_XPM_UPDATE_FIFO_TABLE_26 =
{
	16,
	{
		{ dump_RDD_UPDATE_FIFO_ENTRY, set_RDD_UPDATE_FIFO_ENTRY, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_HW_CFG_26 =
{
	20,
	{
		{ dump_RDD_DHD_HW_CONFIGURATION, set_RDD_DHD_HW_CONFIGURATION, 0x2a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2a94 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_26 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2a98 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_TOTAL_PD_EMU_DBG_MEM_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_OFFSET_EMU_DBG_MEM_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aac },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_26 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2ab0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT VPORT_TO_CPU_OBJ_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ac0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2adf },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_COUNTERS_TABLE_26 =
{
	28,
	{
		{ dump_RDD_CSO_COUNTERS_ENTRY, set_RDD_CSO_COUNTERS_ENTRY, 0x2ae0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_COUNT_EMU_DBG_MEM_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2afc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_PD_FIFO_TABLE_26 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x2b00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_PD_26 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x2b80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FLOW_RING_CACHE_LKP_TABLE_26 =
{
	2,
	{
		{ dump_RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY, set_RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_26 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2c60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_RL_COUNT_EMU_DBG_MEM_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_26 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GDX_PARAMS_TABLE_26 =
{
	12,
	{
		{ dump_RDD_GDX_PARAMS, set_RDD_GDX_PARAMS, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_FROM_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ccc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG_26 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x2cd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPROC0_TRANSMIT_TASK_WAKE_UP_BB_MSG_26 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x2cd8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPROC1_TRANSMIT_TASK_WAKE_UP_BB_MSG_26 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x2ce0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_1_TRANSMIT_TASK_WAKE_UP_BB_MSG_26 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x2ce8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_STATUS_BB_MSG_26 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x2cf0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_UPDATE_FIFO_TASK_DESCRIPTOR_26 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x2cf8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_UPDATE_FIFO_TABLE_26 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_26 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x2d80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_DESCRIPTOR_26 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x2dc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_ADDR_26 =
{
	8,
	{
		{ dump_RDD_DDR_ADDRESS, set_RDD_DDR_ADDRESS, 0x2dc8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_MIRRORING_MINIFPM_PARAMS_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2dd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_TO_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2dd8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_INTERRUPT_SCRATCH_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2ddc },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2de0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SPDSVC_WLAN_TXPOST_PARAMS_TABLE_26 =
{
	2,
	{
		{ dump_RDD_SPDSVC_WLAN_TXPOST_PARAMS, set_RDD_SPDSVC_WLAN_TXPOST_PARAMS, 0x2de4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_TIMER_ACTION_VEC_26 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2de6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_26 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2de8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dec },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2ded },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CSO_DISABLE_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2dee },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RNR_WR_TEST_START_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2def },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPROC0_TRANSMIT_NOGSU_TASK_DESCRIPTOR_26 =
{
	4,
	{
		{ dump_RDD_TRANSMIT_NOGSU_TASK_DESCRIPTOR, set_RDD_TRANSMIT_NOGSU_TASK_DESCRIPTOR, 0x2df0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2df4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2df5 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_26 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2df6 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPROC0_UPDATE_FIFO_TABLE_26 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x2e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPROC1_TRANSMIT_NOGSU_TASK_DESCRIPTOR_26 =
{
	4,
	{
		{ dump_RDD_TRANSMIT_NOGSU_TASK_DESCRIPTOR, set_RDD_TRANSMIT_NOGSU_TASK_DESCRIPTOR, 0x2e80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_TELEMETRY_BUFFER_LOCATION_26 =
{
	2,
	{
		{ dump_RDD_BYTES_2, set_RDD_BYTES_2, 0x2e90 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPROC1_UPDATE_FIFO_TABLE_26 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x2f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RING_DESCRIPTORS_TABLE_26 =
{
	16,
	{
		{ dump_RDD_CPU_RING_DESCRIPTOR, set_RDD_CPU_RING_DESCRIPTOR, 0x3000 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CPU_RX_CSO_UPDATE_FIFO_TABLE_26 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x3200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPROC0_NOGSU_PD_FIFO_TABLE_26 =
{
	16,
	{
		{ dump_RDD_PD_FIFO_ENTRY, set_RDD_PD_FIFO_ENTRY, 0x3300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT REPROC1_NOGSU_PD_FIFO_TABLE_26 =
{
	16,
	{
		{ dump_RDD_PD_FIFO_ENTRY, set_RDD_PD_FIFO_ENTRY, 0x3400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_GSU0_STACK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_RL_UPDATE_RESPONSE_27 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, set_RDD_GSU_UPDATE_RL_STATUS_BB_MSG, 0x40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_TASK_DESCRIPTOR_27 =
{
	8,
	{
		{ dump_RDD_DRIVER_SERVICE_TASK_DESCRIPTOR, set_RDD_DRIVER_SERVICE_TASK_DESCRIPTOR, 0x48 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT AQM_PROBABILITY_CALC_DESCRIPTOR_27 =
{
	16,
	{
		{ dump_RDD_AQM_PROBABILITY_CALC_DESCRIPTOR, set_RDD_AQM_PROBABILITY_CALC_DESCRIPTOR, 0x50 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FLUSH_STATUS_BB_MSG_27 =
{
	8,
	{
		{ dump_RDD_GSU_FLUSH_STATUS_BB_MSG, set_RDD_GSU_FLUSH_STATUS_BB_MSG, 0x60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_AQM_UPDATE_STATUS_RESPONSE_27 =
{
	8,
	{
		{ dump_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, set_RDD_GSU_UPDATE_AQM_STATUS_BB_MSG, 0x68 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PD_FIFO_27 =
{
	8,
	{
		{ dump_RDD_BYTES_8, set_RDD_BYTES_8, 0x70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT0_UPDATE_MIRROR_WAKE_UP_BB_MSG_27 =
{
	8,
	{
		{ dump_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, set_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, 0x1070 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_STACK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1080 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TRANSMIT_MIRROR_DESCRIPTOR_27 =
{
	16,
	{
		{ dump_RDD_TRANSMIT_MIRROR_DESCRIPTOR, set_RDD_TRANSMIT_MIRROR_DESCRIPTOR, 0x1100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_AQM_STATS_TABLE_27 =
{
	296,
	{
		{ dump_RDD_AQM_STATS, set_RDD_AQM_STATS, 0x1200 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SYSTEM_CONFIGURATION_27 =
{
	8,
	{
		{ dump_RDD_SYSTEM_CONFIGURATION_ENTRY, set_RDD_SYSTEM_CONFIGURATION_ENTRY, 0x1328 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT1_UPDATE_MIRROR_WAKE_UP_BB_MSG_27 =
{
	8,
	{
		{ dump_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, set_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, 0x1330 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_RL_STACK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1340 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_MIRROR_PORT0_STACK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1380 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT AQM_QUEUE_TABLE_27 =
{
	4,
	{
		{ dump_RDD_AQM_QUEUE_DESCRIPTOR, set_RDD_AQM_QUEUE_DESCRIPTOR, 0x1400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_MIRROR_PORT1_STACK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_SQ_TASK_DESCRIPTOR_27 =
{
	212,
	{
		{ dump_RDD_TRANSMIT_SQ_TASK_DESCRIPTOR, set_RDD_TRANSMIT_SQ_TASK_DESCRIPTOR, 0x1700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MUTEX_TABLE_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x17d4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG_27 =
{
	8,
	{
		{ dump_RDD_BBHTX_WAKE_UP_BB_MSG, set_RDD_BBHTX_WAKE_UP_BB_MSG, 0x17d8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT0_UPDATE_MIRROR_DESCRIPTOR_27 =
{
	16,
	{
		{ dump_RDD_UPDATE_MIRROR_DESCRIPTOR, set_RDD_UPDATE_MIRROR_DESCRIPTOR, 0x17e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SQ_TM_PD_FIFO_TABLE_27 =
{
	16,
	{
		{ dump_RDD_PROCESSING_TX_DESCRIPTOR, set_RDD_PROCESSING_TX_DESCRIPTOR, 0x1800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SHARED_DEBUG_BUFFER_27 =
{
	4,
	{
		{ dump_RDD_TRACE_EVENT, set_RDD_TRACE_EVENT, 0x1c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT AQM_QUEUE_CFG_TABLE_27 =
{
	1,
	{
		{ dump_RDD_AQM_QUEUE_CFG, set_RDD_AQM_QUEUE_CFG, 0x1e00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT1_UPDATE_MIRROR_DESCRIPTOR_27 =
{
	16,
	{
		{ dump_RDD_UPDATE_MIRROR_DESCRIPTOR, set_RDD_UPDATE_MIRROR_DESCRIPTOR, 0x1ea0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_AQM_STACK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x1ec0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_PD_EMU_DBG_MEM_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x1f00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SQ_LOCAL_QUEUE_EMU_DBG_MEM_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2100 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRROR_STACK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2300 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT2_UPDATE_MIRROR_WAKE_UP_BB_MSG_27 =
{
	8,
	{
		{ dump_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, set_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, 0x2390 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT2_UPDATE_MIRROR_DESCRIPTOR_27 =
{
	16,
	{
		{ dump_RDD_UPDATE_MIRROR_DESCRIPTOR, set_RDD_UPDATE_MIRROR_DESCRIPTOR, 0x23a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_STACK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x23c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT COMMON_MIRROR_DESCRIPTOR_27 =
{
	136,
	{
		{ dump_RDD_COMMON_MIRROR_DESCRIPTOR, set_RDD_COMMON_MIRROR_DESCRIPTOR, 0x2400 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_STATUS_BB_MSG_27 =
{
	8,
	{
		{ dump_RDD_GSU_TX_STATUS_BB_MSG, set_RDD_GSU_TX_STATUS_BB_MSG, 0x2488 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT3_UPDATE_MIRROR_WAKE_UP_BB_MSG_27 =
{
	8,
	{
		{ dump_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, set_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, 0x2490 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT3_UPDATE_MIRROR_DESCRIPTOR_27 =
{
	16,
	{
		{ dump_RDD_UPDATE_MIRROR_DESCRIPTOR, set_RDD_UPDATE_MIRROR_DESCRIPTOR, 0x24a0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT4_UPDATE_MIRROR_DESCRIPTOR_27 =
{
	16,
	{
		{ dump_RDD_UPDATE_MIRROR_DESCRIPTOR, set_RDD_UPDATE_MIRROR_DESCRIPTOR, 0x24c0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT5_UPDATE_MIRROR_DESCRIPTOR_27 =
{
	16,
	{
		{ dump_RDD_UPDATE_MIRROR_DESCRIPTOR, set_RDD_UPDATE_MIRROR_DESCRIPTOR, 0x24e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_MIRROR_PORT2_STACK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2500 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_MIRROR_PORT3_STACK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2580 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_MIRROR_PORT4_STACK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2600 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_MIRROR_PORT5_STACK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2680 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_MIRROR_PORT6_STACK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2700 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_MIRROR_PORT7_STACK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2780 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DRIVER_SERVICE_TABLE_27 =
{
	8,
	{
		{ dump_RDD_DRIVER_SERVICE_REQUEST, set_RDD_DRIVER_SERVICE_REQUEST, 0x2800 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_COPY_SCRATCH_TABLE_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2880 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SQ_QSET_INDEX_TABLE_27 =
{
	80,
	{
		{ dump_RDD_SQ_QSET_INDEX_TABLE, set_RDD_SQ_QSET_INDEX_TABLE, 0x2900 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT4_UPDATE_MIRROR_WAKE_UP_BB_MSG_27 =
{
	8,
	{
		{ dump_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, set_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, 0x2950 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT6_UPDATE_MIRROR_DESCRIPTOR_27 =
{
	16,
	{
		{ dump_RDD_UPDATE_MIRROR_DESCRIPTOR, set_RDD_UPDATE_MIRROR_DESCRIPTOR, 0x2960 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU_SETTING_TABLE_27 =
{
	16,
	{
		{ dump_RDD_GSU_SETTING, set_RDD_GSU_SETTING, 0x2980 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT5_UPDATE_MIRROR_WAKE_UP_BB_MSG_27 =
{
	8,
	{
		{ dump_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, set_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, 0x29d0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT7_UPDATE_MIRROR_DESCRIPTOR_27 =
{
	16,
	{
		{ dump_RDD_UPDATE_MIRROR_DESCRIPTOR, set_RDD_UPDATE_MIRROR_DESCRIPTOR, 0x29e0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_UPDATE_FIFO_TABLE_27 =
{
	16,
	{
		{ dump_RDD_QM_UPDATE_FIFO_BB_MSG, set_RDD_QM_UPDATE_FIFO_BB_MSG, 0x2a00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_POOL_NUMBER_MAPPING_TABLE_27 =
{
	1,
	{
		{ dump_RDD_FPM_POOL_NUMBER, set_RDD_FPM_POOL_NUMBER, 0x2a80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_TOTAL_PD_EMU_DBG_MEM_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa4 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aa8 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_GSU0_OFFSET_EMU_DBG_MEM_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2aac },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TRANSMIT_TASK_QUEUE_ID_BB_MSG_27 =
{
	8,
	{
		{ dump_RDD_GSU_PD_QUEUE_ID_BB_MSG, set_RDD_GSU_PD_QUEUE_ID_BB_MSG, 0x2ab0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_PD_27 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_PD_ENTRY, set_RDD_TRANSMIT_PD_ENTRY, 0x2b30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT6_UPDATE_MIRROR_WAKE_UP_BB_MSG_27 =
{
	8,
	{
		{ dump_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, set_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, 0x2bb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SQ_TM_BUFMNG_STATUS_TABLE_27 =
{
	32,
	{
		{ dump_RDD_BUFMNG_STATUS_ENTRY, set_RDD_BUFMNG_STATUS_ENTRY, 0x2bc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_RADIO_CFG_27 =
{
	8,
	{
		{ dump_RDD_DHD_RADIO_CONFIG, set_RDD_DHD_RADIO_CONFIG, 0x2be0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT RL_UPDATE_TASK_DESCRIPTOR_27 =
{
	24,
	{
		{ dump_RDD_RL_UPDATE_TASK_DESCRIPTOR, set_RDD_RL_UPDATE_TASK_DESCRIPTOR, 0x2c00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_UPDATE_FIFO_TASK_DESCRIPTOR_27 =
{
	8,
	{
		{ dump_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, set_RDD_UPDATE_FIFO_TASK_DESCRIPTOR, 0x2c18 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT7_UPDATE_MIRROR_WAKE_UP_BB_MSG_27 =
{
	8,
	{
		{ dump_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, set_RDD_BBHTX_MIRRNR_WAKE_UP_BB_MSG, 0x2c20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SQ_TM_DISPATCHER_CREDIT_TABLE_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT EPSRAM_BASE_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c3c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FPM_GLOBAL_CFG_27 =
{
	28,
	{
		{ dump_RDD_FPM_GLOBAL_CFG, set_RDD_FPM_GLOBAL_CFG, 0x2c40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_HOST_CNT_DISABLE_TABLE_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c5c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TX_MIRROR_DISPATCHER_CREDIT_TABLE_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c60 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_FIFO_COUNT_EMU_DBG_MEM_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c6c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GENERAL_QUEUE_DYNAMIC_MNG_TABLE_27 =
{
	12,
	{
		{ dump_RDD_QUEUE_DYNAMIC_MNG_ENTRY, set_RDD_QUEUE_DYNAMIC_MNG_ENTRY, 0x2c70 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT UPDATE_RL_COUNT_EMU_DBG_MEM_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c7c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DHD_FPM_THRESHOLDS_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c80 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT TASK_IDX_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2c8c },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT BUFMNG_REPLY_27 =
{
	16,
	{
		{ dump_RDD_BBMSG_BUFMNG_REPLY, set_RDD_BBMSG_BUFMNG_REPLY, 0x2c90 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT0_SCHRNR_PTR_UPDATE_27 =
{
	8,
	{
		{ dump_RDD_SCHRNR_PTR_UPDATE_64, set_RDD_SCHRNR_PTR_UPDATE_64, 0x2ca0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT1_SCHRNR_PTR_UPDATE_27 =
{
	8,
	{
		{ dump_RDD_SCHRNR_PTR_UPDATE_64, set_RDD_SCHRNR_PTR_UPDATE_64, 0x2cb0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT2_SCHRNR_PTR_UPDATE_27 =
{
	8,
	{
		{ dump_RDD_SCHRNR_PTR_UPDATE_64, set_RDD_SCHRNR_PTR_UPDATE_64, 0x2cc0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT3_SCHRNR_PTR_UPDATE_27 =
{
	8,
	{
		{ dump_RDD_SCHRNR_PTR_UPDATE_64, set_RDD_SCHRNR_PTR_UPDATE_64, 0x2cd0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT4_SCHRNR_PTR_UPDATE_27 =
{
	8,
	{
		{ dump_RDD_SCHRNR_PTR_UPDATE_64, set_RDD_SCHRNR_PTR_UPDATE_64, 0x2ce0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT5_SCHRNR_PTR_UPDATE_27 =
{
	8,
	{
		{ dump_RDD_SCHRNR_PTR_UPDATE_64, set_RDD_SCHRNR_PTR_UPDATE_64, 0x2cf0 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT6_SCHRNR_PTR_UPDATE_27 =
{
	8,
	{
		{ dump_RDD_SCHRNR_PTR_UPDATE_64, set_RDD_SCHRNR_PTR_UPDATE_64, 0x2d00 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PORT7_SCHRNR_PTR_UPDATE_27 =
{
	8,
	{
		{ dump_RDD_SCHRNR_PTR_UPDATE_64, set_RDD_SCHRNR_PTR_UPDATE_64, 0x2d10 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_TABLE_27 =
{
	16,
	{
		{ dump_RDD_DEBUG_PRINT_INFO, set_RDD_DEBUG_PRINT_INFO, 0x2d20 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT GSU0_TRANSMIT_TASK_DESCRIPTOR_27 =
{
	8,
	{
		{ dump_RDD_TRANSMIT_TASK_DESCRIPTOR, set_RDD_TRANSMIT_TASK_DESCRIPTOR, 0x2d30 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT MIRRNR_PTR_UPDATE_64_27 =
{
	8,
	{
		{ dump_RDD_MIRRNR_PTR_UPDATE_64, set_RDD_MIRRNR_PTR_UPDATE_64, 0x2d38 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT FW_ERROR_VECTOR_TABLE_27 =
{
	4,
	{
		{ dump_RDD_BYTES_4, set_RDD_BYTES_4, 0x2d40 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT IS_QEMU_MODE_TABLE_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d44 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_ID_TABLE_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d45 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT PRINTR_CNTR_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d46 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT CORE_IDX_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d47 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT DEBUG_PRINT_CORE_LOCK_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d48 },
		{ 0, 0 },
	}
};
#endif
#if defined BCM6885
static DUMP_RUNNERREG_STRUCT SRAM_DUMMY_STORE_27 =
{
	1,
	{
		{ dump_RDD_BYTE_1, set_RDD_BYTE_1, 0x2d49 },
		{ 0, 0 },
	}
};
#endif

TABLE_STRUCT RUNNER_TABLES[NUMBER_OF_TABLES] =
{
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_0_INDEX, &SHARED_DEBUG_BUFFER, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_0_INDEX, &PROCESSING0_STACK, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_0_INDEX, &PROCESSING1_STACK, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_0_INDEX, &PROCESSING2_STACK, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_0_INDEX, &PROCESSING3_STACK, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_0_INDEX, &PROCESSING4_STACK, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_0_INDEX, &PROCESSING5_STACK, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_0_INDEX, &PROCESSING6_STACK, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_0_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_0_INDEX, &PROCESSING7_STACK, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_0_INDEX, &RX_FLOW_TABLE, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_0_INDEX, &POLICER_PARAMS_TABLE, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_0_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_0_INDEX, &CPU_REASON_TO_METER_TABLE, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_0_INDEX, &INGRESS_FILTER_PROFILE_TABLE, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_0_INDEX, &VPORT_CFG_TABLE, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_0_INDEX, &MUTEX_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_0_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_0_INDEX, &SPDTEST_GEN_PARAM, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_0_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_0_INDEX, &RX_MIRRORING_TABLE, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_0_INDEX, &DOS_DROP_REASONS_CFG, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_0_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_0_INDEX, &IS_QEMU_MODE_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_0_INDEX, &SPDTEST_NUM_OF_RX_FLOWS, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_0_INDEX, &LOOPBACK_QUEUE_TABLE, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_0_INDEX, &LOOPBACK_WAN_FLOW_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_0_INDEX, &CORE_ID_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_0_INDEX, &VPORT_CFG_EX_TABLE, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_0_INDEX, &MAC_TYPE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_0_INDEX, &PADDING_ZERO_BUFFER, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_0_INDEX, &SYSTEM_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_0_INDEX, &CPU_METER_TO_POLICER_TABLE, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_0_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_0_INDEX, &BUFMNG_STATUS_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_0_INDEX, &DHD_RADIO_CFG, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_0_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_0_INDEX, &PRINTR_CNTR, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_0_INDEX, &DHD_HW_CFG, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_0_INDEX, &EPSRAM_BASE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_0_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_0_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_0_INDEX, &CSO_DISABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_0_INDEX, &INGRESS_FILTER_L2_REASON_TABLE, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_0_INDEX, &RSS_INDIRECTION_TABLE, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_0_INDEX, &BITS_CALC_MASKS_TABLE, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_0_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_0_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_0_INDEX, &FPM_GLOBAL_CFG, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_0_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_0_INDEX, &PROCESSING_CSO_STAT_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_0_INDEX, &TASK_IDX, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_0_INDEX, &DHD_FPM_THRESHOLDS, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_0_INDEX, &RX_MIRRORING_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_0_INDEX, &DEBUG_PRINT_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_0_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_0_INDEX, &SCORE_CFG_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_0_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_0_INDEX, &GDX_PARAMS_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_0_INDEX, &TX_MIRRORING_CONFIGURATION, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_0_INDEX, &FW_ERROR_VECTOR_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_0_INDEX, &CORE_IDX, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_0_INDEX, &DEBUG_PRINT_CORE_LOCK, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_0_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_0_INDEX, &SRAM_DUMMY_STORE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_0_INDEX, &PARSER_KEY_BUILD_TABLE, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_1_INDEX, &SHARED_DEBUG_BUFFER_1, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_1_INDEX, &PROCESSING0_STACK_1, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_1_INDEX, &PROCESSING1_STACK_1, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_1_INDEX, &PROCESSING2_STACK_1, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_1_INDEX, &PROCESSING3_STACK_1, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_1_INDEX, &PROCESSING4_STACK_1, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_1_INDEX, &PROCESSING5_STACK_1, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_1_INDEX, &PROCESSING6_STACK_1, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_1_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_1, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_1_INDEX, &PROCESSING7_STACK_1, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_1_INDEX, &RX_FLOW_TABLE_1, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_1_INDEX, &POLICER_PARAMS_TABLE_1, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_1_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_1, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_1_INDEX, &CPU_REASON_TO_METER_TABLE_1, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_1_INDEX, &INGRESS_FILTER_PROFILE_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_1_INDEX, &VPORT_CFG_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_1_INDEX, &MUTEX_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_1_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_1, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_1_INDEX, &SPDTEST_GEN_PARAM_1, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_1_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_1, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_1_INDEX, &RX_MIRRORING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_1_INDEX, &DOS_DROP_REASONS_CFG_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_1_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_1_INDEX, &IS_QEMU_MODE_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_1_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_1_INDEX, &LOOPBACK_QUEUE_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_1_INDEX, &LOOPBACK_WAN_FLOW_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_1_INDEX, &CORE_ID_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_1_INDEX, &VPORT_CFG_EX_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_1_INDEX, &MAC_TYPE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_1_INDEX, &PADDING_ZERO_BUFFER_1, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_1_INDEX, &SYSTEM_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_1_INDEX, &CPU_METER_TO_POLICER_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_1_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_1, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_1_INDEX, &BUFMNG_STATUS_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_1_INDEX, &DHD_RADIO_CFG_1, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_1_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_1_INDEX, &PRINTR_CNTR_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_1_INDEX, &DHD_HW_CFG_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_1_INDEX, &EPSRAM_BASE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_1_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_1, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_1_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_1, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_1_INDEX, &CSO_DISABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_1_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_1, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_1_INDEX, &RSS_INDIRECTION_TABLE_1, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_1_INDEX, &BITS_CALC_MASKS_TABLE_1, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_1_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_1_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_1_INDEX, &FPM_GLOBAL_CFG_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_1_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_1_INDEX, &PROCESSING_CSO_STAT_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_1_INDEX, &TASK_IDX_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_1_INDEX, &DHD_FPM_THRESHOLDS_1, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_1_INDEX, &RX_MIRRORING_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_1_INDEX, &DEBUG_PRINT_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_1_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_1, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_1_INDEX, &SCORE_CFG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_1_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_1_INDEX, &GDX_PARAMS_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_1_INDEX, &TX_MIRRORING_CONFIGURATION_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_1_INDEX, &FW_ERROR_VECTOR_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_1_INDEX, &CORE_IDX_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_1_INDEX, &DEBUG_PRINT_CORE_LOCK_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_1_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_1_INDEX, &SRAM_DUMMY_STORE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_1_INDEX, &PARSER_KEY_BUILD_TABLE_1, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_2_INDEX, &SHARED_DEBUG_BUFFER_2, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_2_INDEX, &PROCESSING0_STACK_2, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_2_INDEX, &PROCESSING1_STACK_2, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_2_INDEX, &PROCESSING2_STACK_2, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_2_INDEX, &PROCESSING3_STACK_2, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_2_INDEX, &PROCESSING4_STACK_2, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_2_INDEX, &PROCESSING5_STACK_2, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_2_INDEX, &PROCESSING6_STACK_2, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_2_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_2, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_2_INDEX, &PROCESSING7_STACK_2, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_2_INDEX, &RX_FLOW_TABLE_2, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_2_INDEX, &POLICER_PARAMS_TABLE_2, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_2_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_2_INDEX, &CPU_REASON_TO_METER_TABLE_2, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_2_INDEX, &INGRESS_FILTER_PROFILE_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_2_INDEX, &VPORT_CFG_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_2_INDEX, &MUTEX_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_2_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_2_INDEX, &SPDTEST_GEN_PARAM_2, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_2_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_2, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_2_INDEX, &RX_MIRRORING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_2_INDEX, &DOS_DROP_REASONS_CFG_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_2_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_2_INDEX, &IS_QEMU_MODE_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_2_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_2_INDEX, &LOOPBACK_QUEUE_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_2_INDEX, &LOOPBACK_WAN_FLOW_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_2_INDEX, &CORE_ID_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_2_INDEX, &VPORT_CFG_EX_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_2_INDEX, &MAC_TYPE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_2_INDEX, &PADDING_ZERO_BUFFER_2, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_2_INDEX, &SYSTEM_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_2_INDEX, &CPU_METER_TO_POLICER_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_2_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_2, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_2_INDEX, &BUFMNG_STATUS_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_2_INDEX, &DHD_RADIO_CFG_2, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_2_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_2_INDEX, &PRINTR_CNTR_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_2_INDEX, &DHD_HW_CFG_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_2_INDEX, &EPSRAM_BASE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_2_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_2, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_2_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_2, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_2_INDEX, &CSO_DISABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_2_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_2, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_2_INDEX, &RSS_INDIRECTION_TABLE_2, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_2_INDEX, &BITS_CALC_MASKS_TABLE_2, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_2_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_2_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_2_INDEX, &FPM_GLOBAL_CFG_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_2_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_2_INDEX, &PROCESSING_CSO_STAT_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_2_INDEX, &TASK_IDX_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_2_INDEX, &DHD_FPM_THRESHOLDS_2, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_2_INDEX, &RX_MIRRORING_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_2_INDEX, &DEBUG_PRINT_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_2_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_2, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_2_INDEX, &SCORE_CFG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_2_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_2_INDEX, &GDX_PARAMS_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_2_INDEX, &TX_MIRRORING_CONFIGURATION_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_2_INDEX, &FW_ERROR_VECTOR_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_2_INDEX, &CORE_IDX_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_2_INDEX, &DEBUG_PRINT_CORE_LOCK_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_2_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_2_INDEX, &SRAM_DUMMY_STORE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_2_INDEX, &PARSER_KEY_BUILD_TABLE_2, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_3_INDEX, &SHARED_DEBUG_BUFFER_3, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_3_INDEX, &PROCESSING0_STACK_3, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_3_INDEX, &PROCESSING1_STACK_3, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_3_INDEX, &PROCESSING2_STACK_3, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_3_INDEX, &PROCESSING3_STACK_3, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_3_INDEX, &PROCESSING4_STACK_3, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_3_INDEX, &PROCESSING5_STACK_3, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_3_INDEX, &PROCESSING6_STACK_3, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_3_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_3, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_3_INDEX, &PROCESSING7_STACK_3, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_3_INDEX, &RX_FLOW_TABLE_3, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_3_INDEX, &POLICER_PARAMS_TABLE_3, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_3_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_3_INDEX, &CPU_REASON_TO_METER_TABLE_3, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_3_INDEX, &INGRESS_FILTER_PROFILE_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_3_INDEX, &VPORT_CFG_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_3_INDEX, &MUTEX_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_3_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_3_INDEX, &SPDTEST_GEN_PARAM_3, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_3_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_3, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_3_INDEX, &RX_MIRRORING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_3_INDEX, &DOS_DROP_REASONS_CFG_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_3_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_3_INDEX, &IS_QEMU_MODE_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_3_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_3_INDEX, &LOOPBACK_QUEUE_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_3_INDEX, &LOOPBACK_WAN_FLOW_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_3_INDEX, &CORE_ID_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_3_INDEX, &VPORT_CFG_EX_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_3_INDEX, &MAC_TYPE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_3_INDEX, &PADDING_ZERO_BUFFER_3, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_3_INDEX, &SYSTEM_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_3_INDEX, &CPU_METER_TO_POLICER_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_3_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_3, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_3_INDEX, &BUFMNG_STATUS_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_3_INDEX, &DHD_RADIO_CFG_3, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_3_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_3_INDEX, &PRINTR_CNTR_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_3_INDEX, &DHD_HW_CFG_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_3_INDEX, &EPSRAM_BASE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_3_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_3, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_3_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_3, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_3_INDEX, &CSO_DISABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_3_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_3, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_3_INDEX, &RSS_INDIRECTION_TABLE_3, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_3_INDEX, &BITS_CALC_MASKS_TABLE_3, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_3_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_3_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_3_INDEX, &FPM_GLOBAL_CFG_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_3_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_3_INDEX, &PROCESSING_CSO_STAT_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_3_INDEX, &TASK_IDX_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_3_INDEX, &DHD_FPM_THRESHOLDS_3, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_3_INDEX, &RX_MIRRORING_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_3_INDEX, &DEBUG_PRINT_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_3_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_3, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_3_INDEX, &SCORE_CFG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_3_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_3_INDEX, &GDX_PARAMS_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_3_INDEX, &TX_MIRRORING_CONFIGURATION_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_3_INDEX, &FW_ERROR_VECTOR_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_3_INDEX, &CORE_IDX_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_3_INDEX, &DEBUG_PRINT_CORE_LOCK_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_3_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_3_INDEX, &SRAM_DUMMY_STORE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_3_INDEX, &PARSER_KEY_BUILD_TABLE_3, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_4_INDEX, &SHARED_DEBUG_BUFFER_4, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_4_INDEX, &PROCESSING0_STACK_4, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_4_INDEX, &PROCESSING1_STACK_4, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_4_INDEX, &PROCESSING2_STACK_4, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_4_INDEX, &PROCESSING3_STACK_4, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_4_INDEX, &PROCESSING4_STACK_4, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_4_INDEX, &PROCESSING5_STACK_4, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_4_INDEX, &PROCESSING6_STACK_4, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_4_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_4, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_4_INDEX, &PROCESSING7_STACK_4, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_4_INDEX, &RX_FLOW_TABLE_4, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_4_INDEX, &POLICER_PARAMS_TABLE_4, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_4_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_4_INDEX, &CPU_REASON_TO_METER_TABLE_4, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_4_INDEX, &INGRESS_FILTER_PROFILE_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_4_INDEX, &VPORT_CFG_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_4_INDEX, &MUTEX_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_4_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_4_INDEX, &SPDTEST_GEN_PARAM_4, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_4_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_4, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_4_INDEX, &RX_MIRRORING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_4_INDEX, &DOS_DROP_REASONS_CFG_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_4_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_4_INDEX, &IS_QEMU_MODE_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_4_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_4_INDEX, &LOOPBACK_QUEUE_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_4_INDEX, &LOOPBACK_WAN_FLOW_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_4_INDEX, &CORE_ID_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_4_INDEX, &VPORT_CFG_EX_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_4_INDEX, &MAC_TYPE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_4_INDEX, &PADDING_ZERO_BUFFER_4, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_4_INDEX, &SYSTEM_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_4_INDEX, &CPU_METER_TO_POLICER_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_4_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_4, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_4_INDEX, &BUFMNG_STATUS_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_4_INDEX, &DHD_RADIO_CFG_4, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_4_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_4_INDEX, &PRINTR_CNTR_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_4_INDEX, &DHD_HW_CFG_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_4_INDEX, &EPSRAM_BASE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_4_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_4, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_4_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_4, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_4_INDEX, &CSO_DISABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_4_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_4, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_4_INDEX, &RSS_INDIRECTION_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_4_INDEX, &BITS_CALC_MASKS_TABLE_4, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_4_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_4_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_4_INDEX, &FPM_GLOBAL_CFG_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_4_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_4_INDEX, &PROCESSING_CSO_STAT_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_4_INDEX, &TASK_IDX_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_4_INDEX, &DHD_FPM_THRESHOLDS_4, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_4_INDEX, &RX_MIRRORING_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_4_INDEX, &DEBUG_PRINT_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_4_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_4, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_4_INDEX, &SCORE_CFG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_4_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_4_INDEX, &GDX_PARAMS_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_4_INDEX, &TX_MIRRORING_CONFIGURATION_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_4_INDEX, &FW_ERROR_VECTOR_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_4_INDEX, &CORE_IDX_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_4_INDEX, &DEBUG_PRINT_CORE_LOCK_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_4_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_4_INDEX, &SRAM_DUMMY_STORE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_4_INDEX, &PARSER_KEY_BUILD_TABLE_4, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_5_INDEX, &SHARED_DEBUG_BUFFER_5, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_5_INDEX, &PROCESSING0_STACK_5, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_5_INDEX, &PROCESSING1_STACK_5, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_5_INDEX, &PROCESSING2_STACK_5, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_5_INDEX, &PROCESSING3_STACK_5, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_5_INDEX, &PROCESSING4_STACK_5, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_5_INDEX, &PROCESSING5_STACK_5, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_5_INDEX, &PROCESSING6_STACK_5, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_5_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_5, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_5_INDEX, &PROCESSING7_STACK_5, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_5_INDEX, &RX_FLOW_TABLE_5, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_5_INDEX, &POLICER_PARAMS_TABLE_5, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_5_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_5, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_5_INDEX, &CPU_REASON_TO_METER_TABLE_5, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_5_INDEX, &INGRESS_FILTER_PROFILE_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_5_INDEX, &VPORT_CFG_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_5_INDEX, &MUTEX_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_5_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_5, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_5_INDEX, &SPDTEST_GEN_PARAM_5, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_5_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_5, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_5_INDEX, &RX_MIRRORING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_5_INDEX, &DOS_DROP_REASONS_CFG_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_5_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_5_INDEX, &IS_QEMU_MODE_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_5_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_5_INDEX, &LOOPBACK_QUEUE_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_5_INDEX, &LOOPBACK_WAN_FLOW_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_5_INDEX, &CORE_ID_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_5_INDEX, &VPORT_CFG_EX_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_5_INDEX, &MAC_TYPE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_5_INDEX, &PADDING_ZERO_BUFFER_5, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_5_INDEX, &SYSTEM_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_5_INDEX, &CPU_METER_TO_POLICER_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_5_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_5, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_5_INDEX, &BUFMNG_STATUS_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_5_INDEX, &DHD_RADIO_CFG_5, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_5_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_5_INDEX, &PRINTR_CNTR_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_5_INDEX, &DHD_HW_CFG_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_5_INDEX, &EPSRAM_BASE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_5_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_5, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_5_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_5, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_5_INDEX, &CSO_DISABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_5_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_5, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_5_INDEX, &RSS_INDIRECTION_TABLE_5, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_5_INDEX, &BITS_CALC_MASKS_TABLE_5, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_5_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_5_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_5_INDEX, &FPM_GLOBAL_CFG_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_5_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_5_INDEX, &PROCESSING_CSO_STAT_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_5_INDEX, &TASK_IDX_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_5_INDEX, &DHD_FPM_THRESHOLDS_5, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_5_INDEX, &RX_MIRRORING_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_5_INDEX, &DEBUG_PRINT_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_5_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_5, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_5_INDEX, &SCORE_CFG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_5_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_5_INDEX, &GDX_PARAMS_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_5_INDEX, &TX_MIRRORING_CONFIGURATION_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_5_INDEX, &FW_ERROR_VECTOR_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_5_INDEX, &CORE_IDX_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_5_INDEX, &DEBUG_PRINT_CORE_LOCK_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_5_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_5_INDEX, &SRAM_DUMMY_STORE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_5_INDEX, &PARSER_KEY_BUILD_TABLE_5, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_6_INDEX, &SHARED_DEBUG_BUFFER_6, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_6_INDEX, &PROCESSING0_STACK_6, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_6_INDEX, &PROCESSING1_STACK_6, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_6_INDEX, &PROCESSING2_STACK_6, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_6_INDEX, &PROCESSING3_STACK_6, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_6_INDEX, &PROCESSING4_STACK_6, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_6_INDEX, &PROCESSING5_STACK_6, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_6_INDEX, &PROCESSING6_STACK_6, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_6_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_6, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_6_INDEX, &PROCESSING7_STACK_6, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_6_INDEX, &RX_FLOW_TABLE_6, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_6_INDEX, &POLICER_PARAMS_TABLE_6, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_6_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_6_INDEX, &CPU_REASON_TO_METER_TABLE_6, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_6_INDEX, &INGRESS_FILTER_PROFILE_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_6_INDEX, &VPORT_CFG_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_6_INDEX, &MUTEX_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_6_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_6_INDEX, &SPDTEST_GEN_PARAM_6, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_6_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_6, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_6_INDEX, &RX_MIRRORING_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_6_INDEX, &DOS_DROP_REASONS_CFG_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_6_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_6_INDEX, &IS_QEMU_MODE_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_6_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_6_INDEX, &LOOPBACK_QUEUE_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_6_INDEX, &LOOPBACK_WAN_FLOW_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_6_INDEX, &CORE_ID_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_6_INDEX, &VPORT_CFG_EX_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_6_INDEX, &MAC_TYPE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_6_INDEX, &PADDING_ZERO_BUFFER_6, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_6_INDEX, &SYSTEM_CONFIGURATION_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_6_INDEX, &CPU_METER_TO_POLICER_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_6_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_6, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_6_INDEX, &BUFMNG_STATUS_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_6_INDEX, &DHD_RADIO_CFG_6, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_6_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_6_INDEX, &PRINTR_CNTR_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_6_INDEX, &DHD_HW_CFG_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_6_INDEX, &EPSRAM_BASE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_6_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_6, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_6_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_6, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_6_INDEX, &CSO_DISABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_6_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_6, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_6_INDEX, &RSS_INDIRECTION_TABLE_6, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_6_INDEX, &BITS_CALC_MASKS_TABLE_6, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_6_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_6_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_6_INDEX, &FPM_GLOBAL_CFG_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_6_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_6_INDEX, &PROCESSING_CSO_STAT_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_6_INDEX, &TASK_IDX_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_6_INDEX, &DHD_FPM_THRESHOLDS_6, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_6_INDEX, &RX_MIRRORING_CONFIGURATION_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_6_INDEX, &DEBUG_PRINT_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_6_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_6, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_6_INDEX, &SCORE_CFG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_6_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_6_INDEX, &GDX_PARAMS_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_6_INDEX, &TX_MIRRORING_CONFIGURATION_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_6_INDEX, &FW_ERROR_VECTOR_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_6_INDEX, &CORE_IDX_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_6_INDEX, &DEBUG_PRINT_CORE_LOCK_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_6_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_6_INDEX, &SRAM_DUMMY_STORE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_6_INDEX, &PARSER_KEY_BUILD_TABLE_6, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_7_INDEX, &SHARED_DEBUG_BUFFER_7, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_7_INDEX, &PROCESSING0_STACK_7, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_7_INDEX, &PROCESSING1_STACK_7, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_7_INDEX, &PROCESSING2_STACK_7, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_7_INDEX, &PROCESSING3_STACK_7, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_7_INDEX, &PROCESSING4_STACK_7, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_7_INDEX, &PROCESSING5_STACK_7, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_7_INDEX, &PROCESSING6_STACK_7, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_7_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_7, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_7_INDEX, &PROCESSING7_STACK_7, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_7_INDEX, &RX_FLOW_TABLE_7, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_7_INDEX, &POLICER_PARAMS_TABLE_7, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_7_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_7, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_7_INDEX, &CPU_REASON_TO_METER_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_7_INDEX, &INGRESS_FILTER_PROFILE_TABLE_7, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_7_INDEX, &VPORT_CFG_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_7_INDEX, &MUTEX_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_7_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_7, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_7_INDEX, &SPDTEST_GEN_PARAM_7, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_7_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_7, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_7_INDEX, &RX_MIRRORING_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_7_INDEX, &DOS_DROP_REASONS_CFG_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_7_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_7_INDEX, &IS_QEMU_MODE_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_7_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_7_INDEX, &LOOPBACK_QUEUE_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_7_INDEX, &LOOPBACK_WAN_FLOW_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_7_INDEX, &CORE_ID_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_7_INDEX, &VPORT_CFG_EX_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_7_INDEX, &MAC_TYPE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_7_INDEX, &PADDING_ZERO_BUFFER_7, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_7_INDEX, &SYSTEM_CONFIGURATION_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_7_INDEX, &CPU_METER_TO_POLICER_TABLE_7, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_7_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_7, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_7_INDEX, &BUFMNG_STATUS_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_7_INDEX, &DHD_RADIO_CFG_7, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_7_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_7_INDEX, &PRINTR_CNTR_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_7_INDEX, &DHD_HW_CFG_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_7_INDEX, &EPSRAM_BASE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_7_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_7, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_7_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_7, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_7_INDEX, &CSO_DISABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_7_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_7, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_7_INDEX, &RSS_INDIRECTION_TABLE_7, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_7_INDEX, &BITS_CALC_MASKS_TABLE_7, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_7_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_7_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_7_INDEX, &FPM_GLOBAL_CFG_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_7_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_7_INDEX, &PROCESSING_CSO_STAT_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_7_INDEX, &TASK_IDX_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_7_INDEX, &DHD_FPM_THRESHOLDS_7, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_7_INDEX, &RX_MIRRORING_CONFIGURATION_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_7_INDEX, &DEBUG_PRINT_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_7_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_7, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_7_INDEX, &SCORE_CFG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_7_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_7_INDEX, &GDX_PARAMS_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_7_INDEX, &TX_MIRRORING_CONFIGURATION_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_7_INDEX, &FW_ERROR_VECTOR_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_7_INDEX, &CORE_IDX_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_7_INDEX, &DEBUG_PRINT_CORE_LOCK_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_7_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_7_INDEX, &SRAM_DUMMY_STORE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_7_INDEX, &PARSER_KEY_BUILD_TABLE_7, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_8_INDEX, &SHARED_DEBUG_BUFFER_8, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_8_INDEX, &PROCESSING0_STACK_8, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_8_INDEX, &PROCESSING1_STACK_8, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_8_INDEX, &PROCESSING2_STACK_8, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_8_INDEX, &PROCESSING3_STACK_8, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_8_INDEX, &PROCESSING4_STACK_8, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_8_INDEX, &PROCESSING5_STACK_8, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_8_INDEX, &PROCESSING6_STACK_8, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_8_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_8, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_8_INDEX, &PROCESSING7_STACK_8, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_8_INDEX, &RX_FLOW_TABLE_8, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_8_INDEX, &POLICER_PARAMS_TABLE_8, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_8_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_8, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_8_INDEX, &CPU_REASON_TO_METER_TABLE_8, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_8_INDEX, &INGRESS_FILTER_PROFILE_TABLE_8, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_8_INDEX, &VPORT_CFG_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_8_INDEX, &MUTEX_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_8_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_8, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_8_INDEX, &SPDTEST_GEN_PARAM_8, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_8_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_8, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_8_INDEX, &RX_MIRRORING_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_8_INDEX, &DOS_DROP_REASONS_CFG_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_8_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_8_INDEX, &IS_QEMU_MODE_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_8_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_8_INDEX, &LOOPBACK_QUEUE_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_8_INDEX, &LOOPBACK_WAN_FLOW_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_8_INDEX, &CORE_ID_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_8_INDEX, &VPORT_CFG_EX_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_8_INDEX, &MAC_TYPE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_8_INDEX, &PADDING_ZERO_BUFFER_8, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_8_INDEX, &SYSTEM_CONFIGURATION_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_8_INDEX, &CPU_METER_TO_POLICER_TABLE_8, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_8_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_8, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_8_INDEX, &BUFMNG_STATUS_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_8_INDEX, &DHD_RADIO_CFG_8, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_8_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_8_INDEX, &PRINTR_CNTR_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_8_INDEX, &DHD_HW_CFG_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_8_INDEX, &EPSRAM_BASE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_8_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_8, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_8_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_8, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_8_INDEX, &CSO_DISABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_8_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_8, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_8_INDEX, &RSS_INDIRECTION_TABLE_8, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_8_INDEX, &BITS_CALC_MASKS_TABLE_8, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_8_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_8_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_8_INDEX, &FPM_GLOBAL_CFG_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_8_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_8_INDEX, &PROCESSING_CSO_STAT_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_8_INDEX, &TASK_IDX_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_8_INDEX, &DHD_FPM_THRESHOLDS_8, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_8_INDEX, &RX_MIRRORING_CONFIGURATION_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_8_INDEX, &DEBUG_PRINT_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_8_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_8, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_8_INDEX, &SCORE_CFG_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_8_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_8_INDEX, &GDX_PARAMS_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_8_INDEX, &TX_MIRRORING_CONFIGURATION_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_8_INDEX, &FW_ERROR_VECTOR_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_8_INDEX, &CORE_IDX_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_8_INDEX, &DEBUG_PRINT_CORE_LOCK_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_8_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_8_INDEX, &SRAM_DUMMY_STORE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_8_INDEX, &PARSER_KEY_BUILD_TABLE_8, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_9_INDEX, &SHARED_DEBUG_BUFFER_9, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_9_INDEX, &PROCESSING0_STACK_9, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_9_INDEX, &PROCESSING1_STACK_9, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_9_INDEX, &PROCESSING2_STACK_9, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_9_INDEX, &PROCESSING3_STACK_9, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_9_INDEX, &PROCESSING4_STACK_9, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_9_INDEX, &PROCESSING5_STACK_9, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_9_INDEX, &PROCESSING6_STACK_9, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_9_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_9, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_9_INDEX, &PROCESSING7_STACK_9, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_9_INDEX, &RX_FLOW_TABLE_9, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_9_INDEX, &POLICER_PARAMS_TABLE_9, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_9_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_9, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_9_INDEX, &CPU_REASON_TO_METER_TABLE_9, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_9_INDEX, &INGRESS_FILTER_PROFILE_TABLE_9, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_9_INDEX, &VPORT_CFG_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_9_INDEX, &MUTEX_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_9_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_9, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_9_INDEX, &SPDTEST_GEN_PARAM_9, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_9_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_9, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_9_INDEX, &RX_MIRRORING_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_9_INDEX, &DOS_DROP_REASONS_CFG_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_9_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_9_INDEX, &IS_QEMU_MODE_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_9_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_9_INDEX, &LOOPBACK_QUEUE_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_9_INDEX, &LOOPBACK_WAN_FLOW_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_9_INDEX, &CORE_ID_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_9_INDEX, &VPORT_CFG_EX_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_9_INDEX, &MAC_TYPE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_9_INDEX, &PADDING_ZERO_BUFFER_9, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_9_INDEX, &SYSTEM_CONFIGURATION_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_9_INDEX, &CPU_METER_TO_POLICER_TABLE_9, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_9_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_9, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_9_INDEX, &BUFMNG_STATUS_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_9_INDEX, &DHD_RADIO_CFG_9, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_9_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_9_INDEX, &PRINTR_CNTR_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_9_INDEX, &DHD_HW_CFG_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_9_INDEX, &EPSRAM_BASE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_9_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_9, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_9_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_9, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_9_INDEX, &CSO_DISABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_9_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_9, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_9_INDEX, &RSS_INDIRECTION_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_9_INDEX, &BITS_CALC_MASKS_TABLE_9, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_9_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_9_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_9_INDEX, &FPM_GLOBAL_CFG_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_9_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_9_INDEX, &PROCESSING_CSO_STAT_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_9_INDEX, &TASK_IDX_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_9_INDEX, &DHD_FPM_THRESHOLDS_9, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_9_INDEX, &RX_MIRRORING_CONFIGURATION_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_9_INDEX, &DEBUG_PRINT_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_9_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_9, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_9_INDEX, &SCORE_CFG_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_9_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_9_INDEX, &GDX_PARAMS_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_9_INDEX, &TX_MIRRORING_CONFIGURATION_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_9_INDEX, &FW_ERROR_VECTOR_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_9_INDEX, &CORE_IDX_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_9_INDEX, &DEBUG_PRINT_CORE_LOCK_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_9_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_9_INDEX, &SRAM_DUMMY_STORE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_9_INDEX, &PARSER_KEY_BUILD_TABLE_9, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_10_INDEX, &SHARED_DEBUG_BUFFER_10, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_10_INDEX, &PROCESSING0_STACK_10, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_10_INDEX, &PROCESSING1_STACK_10, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_10_INDEX, &PROCESSING2_STACK_10, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_10_INDEX, &PROCESSING3_STACK_10, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_10_INDEX, &PROCESSING4_STACK_10, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_10_INDEX, &PROCESSING5_STACK_10, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_10_INDEX, &PROCESSING6_STACK_10, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_10_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_10, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_10_INDEX, &PROCESSING7_STACK_10, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_10_INDEX, &RX_FLOW_TABLE_10, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_10_INDEX, &POLICER_PARAMS_TABLE_10, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_10_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_10, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_10_INDEX, &CPU_REASON_TO_METER_TABLE_10, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_10_INDEX, &INGRESS_FILTER_PROFILE_TABLE_10, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_10_INDEX, &VPORT_CFG_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_10_INDEX, &MUTEX_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_10_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_10, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_10_INDEX, &SPDTEST_GEN_PARAM_10, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_10_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_10, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_10_INDEX, &RX_MIRRORING_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_10_INDEX, &DOS_DROP_REASONS_CFG_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_10_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_10_INDEX, &IS_QEMU_MODE_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_10_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_10_INDEX, &LOOPBACK_QUEUE_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_10_INDEX, &LOOPBACK_WAN_FLOW_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_10_INDEX, &CORE_ID_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_10_INDEX, &VPORT_CFG_EX_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_10_INDEX, &MAC_TYPE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_10_INDEX, &PADDING_ZERO_BUFFER_10, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_10_INDEX, &SYSTEM_CONFIGURATION_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_10_INDEX, &CPU_METER_TO_POLICER_TABLE_10, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_10_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_10, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_10_INDEX, &BUFMNG_STATUS_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_10_INDEX, &DHD_RADIO_CFG_10, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_10_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_10_INDEX, &PRINTR_CNTR_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_10_INDEX, &DHD_HW_CFG_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_10_INDEX, &EPSRAM_BASE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_10_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_10, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_10_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_10, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_10_INDEX, &CSO_DISABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_10_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_10, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_10_INDEX, &RSS_INDIRECTION_TABLE_10, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_10_INDEX, &BITS_CALC_MASKS_TABLE_10, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_10_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_10_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_10_INDEX, &FPM_GLOBAL_CFG_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_10_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_10_INDEX, &PROCESSING_CSO_STAT_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_10_INDEX, &TASK_IDX_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_10_INDEX, &DHD_FPM_THRESHOLDS_10, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_10_INDEX, &RX_MIRRORING_CONFIGURATION_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_10_INDEX, &DEBUG_PRINT_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_10_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_10, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_10_INDEX, &SCORE_CFG_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_10_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_10_INDEX, &GDX_PARAMS_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_10_INDEX, &TX_MIRRORING_CONFIGURATION_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_10_INDEX, &FW_ERROR_VECTOR_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_10_INDEX, &CORE_IDX_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_10_INDEX, &DEBUG_PRINT_CORE_LOCK_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_10_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_10_INDEX, &SRAM_DUMMY_STORE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_10_INDEX, &PARSER_KEY_BUILD_TABLE_10, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_11_INDEX, &SHARED_DEBUG_BUFFER_11, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_11_INDEX, &PROCESSING0_STACK_11, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_11_INDEX, &PROCESSING1_STACK_11, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_11_INDEX, &PROCESSING2_STACK_11, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_11_INDEX, &PROCESSING3_STACK_11, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_11_INDEX, &PROCESSING4_STACK_11, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_11_INDEX, &PROCESSING5_STACK_11, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_11_INDEX, &PROCESSING6_STACK_11, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_11_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_11, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_11_INDEX, &PROCESSING7_STACK_11, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_11_INDEX, &RX_FLOW_TABLE_11, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_11_INDEX, &POLICER_PARAMS_TABLE_11, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_11_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_11_INDEX, &CPU_REASON_TO_METER_TABLE_11, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_11_INDEX, &INGRESS_FILTER_PROFILE_TABLE_11, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_11_INDEX, &VPORT_CFG_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_11_INDEX, &MUTEX_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_11_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_11_INDEX, &SPDTEST_GEN_PARAM_11, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_11_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_11, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_11_INDEX, &RX_MIRRORING_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_11_INDEX, &DOS_DROP_REASONS_CFG_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_11_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_11_INDEX, &IS_QEMU_MODE_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_11_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_11_INDEX, &LOOPBACK_QUEUE_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_11_INDEX, &LOOPBACK_WAN_FLOW_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_11_INDEX, &CORE_ID_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_11_INDEX, &VPORT_CFG_EX_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_11_INDEX, &MAC_TYPE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_11_INDEX, &PADDING_ZERO_BUFFER_11, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_11_INDEX, &SYSTEM_CONFIGURATION_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_11_INDEX, &CPU_METER_TO_POLICER_TABLE_11, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_11_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_11, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_11_INDEX, &BUFMNG_STATUS_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_11_INDEX, &DHD_RADIO_CFG_11, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_11_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_11_INDEX, &PRINTR_CNTR_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_11_INDEX, &DHD_HW_CFG_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_11_INDEX, &EPSRAM_BASE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_11_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_11, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_11_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_11, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_11_INDEX, &CSO_DISABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_11_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_11, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_11_INDEX, &RSS_INDIRECTION_TABLE_11, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_11_INDEX, &BITS_CALC_MASKS_TABLE_11, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_11_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_11_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_11_INDEX, &FPM_GLOBAL_CFG_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_11_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_11_INDEX, &PROCESSING_CSO_STAT_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_11_INDEX, &TASK_IDX_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_11_INDEX, &DHD_FPM_THRESHOLDS_11, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_11_INDEX, &RX_MIRRORING_CONFIGURATION_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_11_INDEX, &DEBUG_PRINT_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_11_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_11, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_11_INDEX, &SCORE_CFG_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_11_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_11_INDEX, &GDX_PARAMS_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_11_INDEX, &TX_MIRRORING_CONFIGURATION_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_11_INDEX, &FW_ERROR_VECTOR_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_11_INDEX, &CORE_IDX_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_11_INDEX, &DEBUG_PRINT_CORE_LOCK_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_11_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_11_INDEX, &SRAM_DUMMY_STORE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_11_INDEX, &PARSER_KEY_BUILD_TABLE_11, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_12_INDEX, &SHARED_DEBUG_BUFFER_12, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_12_INDEX, &PROCESSING0_STACK_12, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_12_INDEX, &PROCESSING1_STACK_12, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_12_INDEX, &PROCESSING2_STACK_12, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_12_INDEX, &PROCESSING3_STACK_12, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_12_INDEX, &PROCESSING4_STACK_12, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_12_INDEX, &PROCESSING5_STACK_12, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_12_INDEX, &PROCESSING6_STACK_12, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_12_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_12, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_12_INDEX, &PROCESSING7_STACK_12, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_12_INDEX, &RX_FLOW_TABLE_12, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_12_INDEX, &POLICER_PARAMS_TABLE_12, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_12_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_12, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_12_INDEX, &CPU_REASON_TO_METER_TABLE_12, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_12_INDEX, &INGRESS_FILTER_PROFILE_TABLE_12, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_12_INDEX, &VPORT_CFG_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_12_INDEX, &MUTEX_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_12_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_12, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_12_INDEX, &SPDTEST_GEN_PARAM_12, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_12_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_12, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_12_INDEX, &RX_MIRRORING_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_12_INDEX, &DOS_DROP_REASONS_CFG_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_12_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_12_INDEX, &IS_QEMU_MODE_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_12_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_12_INDEX, &LOOPBACK_QUEUE_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_12_INDEX, &LOOPBACK_WAN_FLOW_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_12_INDEX, &CORE_ID_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_12_INDEX, &VPORT_CFG_EX_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_12_INDEX, &MAC_TYPE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_12_INDEX, &PADDING_ZERO_BUFFER_12, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_12_INDEX, &SYSTEM_CONFIGURATION_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_12_INDEX, &CPU_METER_TO_POLICER_TABLE_12, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_12_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_12, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_12_INDEX, &BUFMNG_STATUS_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_12_INDEX, &DHD_RADIO_CFG_12, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_12_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_12_INDEX, &PRINTR_CNTR_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_12_INDEX, &DHD_HW_CFG_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_12_INDEX, &EPSRAM_BASE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_12_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_12, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_12_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_12, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_12_INDEX, &CSO_DISABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_12_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_12, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_12_INDEX, &RSS_INDIRECTION_TABLE_12, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_12_INDEX, &BITS_CALC_MASKS_TABLE_12, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_12_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_12_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_12_INDEX, &FPM_GLOBAL_CFG_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_12_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_12_INDEX, &PROCESSING_CSO_STAT_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_12_INDEX, &TASK_IDX_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_12_INDEX, &DHD_FPM_THRESHOLDS_12, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_12_INDEX, &RX_MIRRORING_CONFIGURATION_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_12_INDEX, &DEBUG_PRINT_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_12_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_12, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_12_INDEX, &SCORE_CFG_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_12_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_12_INDEX, &GDX_PARAMS_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_12_INDEX, &TX_MIRRORING_CONFIGURATION_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_12_INDEX, &FW_ERROR_VECTOR_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_12_INDEX, &CORE_IDX_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_12_INDEX, &DEBUG_PRINT_CORE_LOCK_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_12_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_12_INDEX, &SRAM_DUMMY_STORE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_12_INDEX, &PARSER_KEY_BUILD_TABLE_12, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CRYPTO_SESSION_PARAMS_TABLE", 1, CORE_13_INDEX, &CRYPTO_SESSION_PARAMS_TABLE_13, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_13_INDEX, &RX_FLOW_TABLE_13, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_13_INDEX, &SHARED_DEBUG_BUFFER_13, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_13_INDEX, &PROCESSING0_STACK_13, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_13_INDEX, &PROCESSING1_STACK_13, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_13_INDEX, &PROCESSING2_STACK_13, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_13_INDEX, &PROCESSING3_STACK_13, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_13_INDEX, &PROCESSING4_STACK_13, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_13_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_13, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_13_INDEX, &PROCESSING5_STACK_13, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_13_INDEX, &PROCESSING6_STACK_13, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_13_INDEX, &PROCESSING7_STACK_13, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_13_INDEX, &POLICER_PARAMS_TABLE_13, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_13_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_13, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_13_INDEX, &CPU_REASON_TO_METER_TABLE_13, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_13_INDEX, &INGRESS_FILTER_PROFILE_TABLE_13, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_13_INDEX, &VPORT_CFG_TABLE_13, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_13_INDEX, &MUTEX_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPU_REQUEST_UPDATE_FIFO_TABLE", 1, CORE_13_INDEX, &SPU_REQUEST_UPDATE_FIFO_TABLE_13, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_13_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_13, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_13_INDEX, &SPDTEST_GEN_PARAM_13, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPU_RESPONSE_STACK", 1, CORE_13_INDEX, &SPU_RESPONSE_STACK_13, 96, 1, 1 },
#endif
#if defined BCM6885
	{ "SPU_RESPONSE_SCRATCHPAD", 1, CORE_13_INDEX, &SPU_RESPONSE_SCRATCHPAD_13, 18, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_13_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_13, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_13_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_13, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "SPU_REQUEST_STACK", 1, CORE_13_INDEX, &SPU_REQUEST_STACK_13, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "SPU_REQUEST_PD_FIFO_TABLE", 1, CORE_13_INDEX, &SPU_REQUEST_PD_FIFO_TABLE_13, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "SPU_REQUEST_PREPEND", 1, CORE_13_INDEX, &SPU_REQUEST_PREPEND_13, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_13_INDEX, &RX_MIRRORING_TABLE_13, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_13_INDEX, &DOS_DROP_REASONS_CFG_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CRYPTO_REQUEST_SESSION_STATS_SCRATCH", 1, CORE_13_INDEX, &CRYPTO_REQUEST_SESSION_STATS_SCRATCH_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CRYPTO_RESPONSE_SESSION_STATS_SCRATCH", 1, CORE_13_INDEX, &CRYPTO_RESPONSE_SESSION_STATS_SCRATCH_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_13_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_13, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_13_INDEX, &IS_QEMU_MODE_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_13_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_13_INDEX, &LOOPBACK_QUEUE_TABLE_13, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_13_INDEX, &LOOPBACK_WAN_FLOW_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_13_INDEX, &CORE_ID_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_13_INDEX, &VPORT_CFG_EX_TABLE_13, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_13_INDEX, &MAC_TYPE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_13_INDEX, &PADDING_ZERO_BUFFER_13, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_13_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPU_RESPONSE_PARAMS_TABLE", 1, CORE_13_INDEX, &SPU_RESPONSE_PARAMS_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_13_INDEX, &SYSTEM_CONFIGURATION_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPU_OFFLOAD_PARAMS_TABLE", 1, CORE_13_INDEX, &SPU_OFFLOAD_PARAMS_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_13_INDEX, &RSS_INDIRECTION_TABLE_13, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_13_INDEX, &PARSER_KEY_BUILD_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPU_OFFLOAD_SCRATCHPAD", 1, CORE_13_INDEX, &SPU_OFFLOAD_SCRATCHPAD_13, 9, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_13_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_13, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "SPU_RESPONSE_DISPATCHER_CREDIT_TABLE", 1, CORE_13_INDEX, &SPU_RESPONSE_DISPATCHER_CREDIT_TABLE_13, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_13_INDEX, &EPSRAM_BASE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_13_INDEX, &CPU_METER_TO_POLICER_TABLE_13, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_13_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_13, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_13_INDEX, &BUFMNG_STATUS_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_13_INDEX, &DHD_RADIO_CFG_13, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_13_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_13, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_13_INDEX, &PRINTR_CNTR_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_13_INDEX, &DHD_HW_CFG_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_13_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_13_INDEX, &SCORE_CFG_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_13_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_13, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_13_INDEX, &CSO_DISABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_13_INDEX, &FPM_GLOBAL_CFG_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_13_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_13_INDEX, &BITS_CALC_MASKS_TABLE_13, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_13_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_13_INDEX, &TASK_IDX_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_13_INDEX, &PROCESSING_CSO_STAT_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_13_INDEX, &RX_MIRRORING_CONFIGURATION_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_13_INDEX, &DHD_FPM_THRESHOLDS_13, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_13_INDEX, &TX_MIRRORING_CONFIGURATION_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_13_INDEX, &DEBUG_PRINT_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_13_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_13, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_13_INDEX, &GDX_PARAMS_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_13_INDEX, &CORE_IDX_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_13_INDEX, &DEBUG_PRINT_CORE_LOCK_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_13_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_13_INDEX, &SRAM_DUMMY_STORE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_13_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_13_INDEX, &FW_ERROR_VECTOR_TABLE_13, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_14_INDEX, &RX_FLOW_TABLE_14, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "DIRECT_FLOW_PD_TABLE", 1, CORE_14_INDEX, &DIRECT_FLOW_PD_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_14_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_14, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_14_INDEX, &SPDTEST_GEN_PARAM_14, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_14_INDEX, &CPU_REASON_TO_METER_TABLE_14, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_14_INDEX, &VPORT_CFG_TABLE_14, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_14_INDEX, &MUTEX_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_14_INDEX, &PROCESSING0_STACK_14, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_14_INDEX, &SHARED_DEBUG_BUFFER_14, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_14_INDEX, &PROCESSING1_STACK_14, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_14_INDEX, &PROCESSING2_STACK_14, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_14_INDEX, &PROCESSING3_STACK_14, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_14_INDEX, &PROCESSING4_STACK_14, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_14_INDEX, &PROCESSING5_STACK_14, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_14_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_14, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_14_INDEX, &PROCESSING6_STACK_14, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_14_INDEX, &PROCESSING7_STACK_14, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_14_INDEX, &POLICER_PARAMS_TABLE_14, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "DIRECT_FLOW_STACK", 1, CORE_14_INDEX, &DIRECT_FLOW_STACK_14, 256, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_14_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_14, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_14_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_14, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "DIRECT_FLOW_RX_MIRRORING_SCRATCHPAD", 1, CORE_14_INDEX, &DIRECT_FLOW_RX_MIRRORING_SCRATCHPAD_14, 136, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_14_INDEX, &SYSTEM_CONFIGURATION_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_14_INDEX, &RSS_INDIRECTION_TABLE_14, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_14_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_14, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_14_INDEX, &RX_MIRRORING_TABLE_14, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_14_INDEX, &DOS_DROP_REASONS_CFG_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_14_INDEX, &INGRESS_FILTER_PROFILE_TABLE_14, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_14_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_14, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_14_INDEX, &BUFMNG_STATUS_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_14_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_14, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DIRECT_FLOW_WAN_VIQ_EXCLUSIVE", 1, CORE_14_INDEX, &DIRECT_FLOW_WAN_VIQ_EXCLUSIVE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_14_INDEX, &IS_QEMU_MODE_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_14_INDEX, &LOOPBACK_QUEUE_TABLE_14, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_14_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_14_INDEX, &LOOPBACK_WAN_FLOW_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_14_INDEX, &VPORT_CFG_EX_TABLE_14, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_14_INDEX, &MAC_TYPE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_14_INDEX, &PADDING_ZERO_BUFFER_14, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_14_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_14, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_14_INDEX, &CPU_METER_TO_POLICER_TABLE_14, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "DIRECT_FLOW_CNTR_TABLE", 1, CORE_14_INDEX, &DIRECT_FLOW_CNTR_TABLE_14, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_14_INDEX, &DHD_RADIO_CFG_14, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "DIRECT_FLOW_IND_PD_SCRATCH", 1, CORE_14_INDEX, &DIRECT_FLOW_IND_PD_SCRATCH_14, 24, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_14_INDEX, &SCORE_CFG_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_14_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_14, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_14_INDEX, &CORE_ID_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DIRECT_FLOW_EPON_CONTROL_SCRATCH", 1, CORE_14_INDEX, &DIRECT_FLOW_EPON_CONTROL_SCRATCH_14, 22, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_14_INDEX, &PRINTR_CNTR_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_14_INDEX, &CSO_DISABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_14_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_14_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_14, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_14_INDEX, &CORE_IDX_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_14_INDEX, &DHD_HW_CFG_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_14_INDEX, &EPSRAM_BASE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_14_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_14_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_14_INDEX, &BITS_CALC_MASKS_TABLE_14, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_14_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_14_INDEX, &TASK_IDX_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_14_INDEX, &FPM_GLOBAL_CFG_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_14_INDEX, &RX_MIRRORING_CONFIGURATION_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_14_INDEX, &PROCESSING_CSO_STAT_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_14_INDEX, &TX_MIRRORING_CONFIGURATION_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_14_INDEX, &DHD_FPM_THRESHOLDS_14, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_14_INDEX, &DEBUG_PRINT_CORE_LOCK_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_14_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_DIRECT_ENABLE", 1, CORE_14_INDEX, &RX_MIRRORING_DIRECT_ENABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_14_INDEX, &SRAM_DUMMY_STORE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_14_INDEX, &DEBUG_PRINT_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_14_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_14, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_14_INDEX, &GDX_PARAMS_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_14_INDEX, &FW_ERROR_VECTOR_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_14_INDEX, &PARSER_KEY_BUILD_TABLE_14, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_15_INDEX, &SHARED_DEBUG_BUFFER_15, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_15_INDEX, &PROCESSING0_STACK_15, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_15_INDEX, &PROCESSING1_STACK_15, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_15_INDEX, &PROCESSING2_STACK_15, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_15_INDEX, &PROCESSING3_STACK_15, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_15_INDEX, &PROCESSING4_STACK_15, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_15_INDEX, &PROCESSING5_STACK_15, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_15_INDEX, &PROCESSING6_STACK_15, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_15_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_15, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_15_INDEX, &PROCESSING7_STACK_15, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_15_INDEX, &RX_FLOW_TABLE_15, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_15_INDEX, &POLICER_PARAMS_TABLE_15, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_SDR_DB_TABLE", 1, CORE_15_INDEX, &SCORE_SDR_DB_TABLE_15, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_15_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_15, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_15_INDEX, &CPU_REASON_TO_METER_TABLE_15, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_15_INDEX, &INGRESS_FILTER_PROFILE_TABLE_15, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_TIMER", 1, CORE_15_INDEX, &GENERAL_TIMER_15, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "DATA_TRACE_UPDATE_FIFO_TABLE", 1, CORE_15_INDEX, &DATA_TRACE_UPDATE_FIFO_TABLE_15, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "DATA_TRACE_SCRATCHPAD", 1, CORE_15_INDEX, &DATA_TRACE_SCRATCHPAD_15, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_15_INDEX, &VPORT_CFG_TABLE_15, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_15_INDEX, &MUTEX_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_15_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_15, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_15_INDEX, &SPDTEST_GEN_PARAM_15, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_TIMER_STACK", 1, CORE_15_INDEX, &GENERAL_TIMER_STACK_15, 72, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_15_INDEX, &SYSTEM_CONFIGURATION_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_15_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_15, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_15_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_15, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_15_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_15, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_15_INDEX, &RX_MIRRORING_TABLE_15, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_15_INDEX, &DOS_DROP_REASONS_CFG_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DATA_TRACE_PD_FIFO_TABLE", 1, CORE_15_INDEX, &DATA_TRACE_PD_FIFO_TABLE_15, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_15_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_15, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_15_INDEX, &GENERAL_TIMER_ACTION_VEC_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_15_INDEX, &LOOPBACK_QUEUE_TABLE_15, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_15_INDEX, &IS_QEMU_MODE_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_15_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_15_INDEX, &VPORT_CFG_EX_TABLE_15, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_15_INDEX, &LOOPBACK_WAN_FLOW_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_15_INDEX, &CORE_ID_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_15_INDEX, &PADDING_ZERO_BUFFER_15, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_15_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_15, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "DATA_TRACE_STACK", 1, CORE_15_INDEX, &DATA_TRACE_STACK_15, 48, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_15_INDEX, &RSS_INDIRECTION_TABLE_15, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_15_INDEX, &CPU_METER_TO_POLICER_TABLE_15, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_15_INDEX, &BUFMNG_STATUS_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_15_INDEX, &DHD_RADIO_CFG_15, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_15_INDEX, &DHD_HW_CFG_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_15_INDEX, &EPSRAM_BASE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_INTERRUPT_ID_DDR_ADDR", 1, CORE_15_INDEX, &SCORE_INTERRUPT_ID_DDR_ADDR_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_15_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_15, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_15_INDEX, &PRINTR_CNTR_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_15_INDEX, &FPM_GLOBAL_CFG_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_15_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_15_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_15, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_15_INDEX, &CSO_DISABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_15_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_15_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_15_INDEX, &PROCESSING_CSO_STAT_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_15_INDEX, &TASK_IDX_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_15_INDEX, &BITS_CALC_MASKS_TABLE_15, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_15_INDEX, &DHD_FPM_THRESHOLDS_15, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_15_INDEX, &RX_MIRRORING_CONFIGURATION_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_15_INDEX, &DEBUG_PRINT_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_15_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_15, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_MSG_RING_DESCRIPTOR_TABLE", 1, CORE_15_INDEX, &SCORE_MSG_RING_DESCRIPTOR_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_15_INDEX, &SCORE_CFG_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COALESCING_TABLE", 1, CORE_15_INDEX, &SCORE_COALESCING_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_15_INDEX, &MAC_TYPE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_15_INDEX, &GDX_PARAMS_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_15_INDEX, &TX_MIRRORING_CONFIGURATION_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_15_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_15_INDEX, &CORE_IDX_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_15_INDEX, &DEBUG_PRINT_CORE_LOCK_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_15_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_15_INDEX, &SRAM_DUMMY_STORE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_QSTAT_RING_DESCRIPTOR_TABLE", 1, CORE_15_INDEX, &SCORE_QSTAT_RING_DESCRIPTOR_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_15_INDEX, &FW_ERROR_VECTOR_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_BNL_RING_DESCRIPTOR_TABLE", 1, CORE_15_INDEX, &SCORE_BNL_RING_DESCRIPTOR_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_15_INDEX, &PARSER_KEY_BUILD_TABLE_15, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TCPSPDTEST_STREAM_TABLE", 1, CORE_16_INDEX, &TCPSPDTEST_STREAM_TABLE_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_16_INDEX, &CPU_REASON_TO_METER_TABLE_16, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "TCPSPDTEST_SCRATCHPAD", 1, CORE_16_INDEX, &TCPSPDTEST_SCRATCHPAD_16, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_16_INDEX, &RX_FLOW_TABLE_16, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_16_INDEX, &PROCESSING0_STACK_16, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_4_TASKS_PACKET_BUFFER", 1, CORE_16_INDEX, &PROCESSING_4_TASKS_PACKET_BUFFER_16, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "PKTGEN_TX_STREAM_TABLE", 1, CORE_16_INDEX, &PKTGEN_TX_STREAM_TABLE_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDSVC_GEN0_STACK", 1, CORE_16_INDEX, &SPDSVC_GEN0_STACK_16, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_16_INDEX, &POLICER_PARAMS_TABLE_16, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_16_INDEX, &PROCESSING1_STACK_16, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_16_INDEX, &SHARED_DEBUG_BUFFER_16, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_16_INDEX, &PROCESSING2_STACK_16, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_16_INDEX, &PROCESSING3_STACK_16, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PKTGEN_SBPM_HDR_BNS", 1, CORE_16_INDEX, &PKTGEN_SBPM_HDR_BNS_16, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_16_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_16_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_16, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "UDPSPDT_STREAM_RX_STAT_TABLE", 1, CORE_16_INDEX, &UDPSPDT_STREAM_RX_STAT_TABLE_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDSVC_GEN1_STACK", 1, CORE_16_INDEX, &SPDSVC_GEN1_STACK_16, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "UDPSPDT_TX_PARAMS_TABLE", 1, CORE_16_INDEX, &UDPSPDT_TX_PARAMS_TABLE_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "TCPSPDTEST_UPLOAD_TIMER_STACK", 1, CORE_16_INDEX, &TCPSPDTEST_UPLOAD_TIMER_STACK_16, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDSVC_ANALYZER_STACK", 1, CORE_16_INDEX, &SPDSVC_ANALYZER_STACK_16, 176, 1, 1 },
#endif
#if defined BCM6885
	{ "PKTGEN_TX_STREAM_SCRATCH_TABLE", 1, CORE_16_INDEX, &PKTGEN_TX_STREAM_SCRATCH_TABLE_16, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_16_INDEX, &RX_MIRRORING_TABLE_16, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_16_INDEX, &DOS_DROP_REASONS_CFG_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UDPSPDT_STREAM_TX_STAT_TABLE", 1, CORE_16_INDEX, &UDPSPDT_STREAM_TX_STAT_TABLE_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_16_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_16, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDSVC_TCPSPDTEST_COMMON_TABLE", 1, CORE_16_INDEX, &SPDSVC_TCPSPDTEST_COMMON_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TCPSPDTEST_UPLOAD_STACK", 1, CORE_16_INDEX, &TCPSPDTEST_UPLOAD_STACK_16, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "TCPSPDTEST_DOWNLOAD_STACK", 1, CORE_16_INDEX, &TCPSPDTEST_DOWNLOAD_STACK_16, 144, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_16_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_16, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_16_INDEX, &SPDTEST_GEN_PARAM_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_16_INDEX, &LOOPBACK_QUEUE_TABLE_16, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_16_INDEX, &IS_QEMU_MODE_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_16_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_16_INDEX, &PARSER_KEY_BUILD_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_16_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_16, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_16_INDEX, &VPORT_CFG_EX_TABLE_16, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_16_INDEX, &LOOPBACK_WAN_FLOW_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_16_INDEX, &CORE_ID_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_16_INDEX, &VPORT_CFG_TABLE_16, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_16_INDEX, &MUTEX_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_16_INDEX, &INGRESS_FILTER_PROFILE_TABLE_16, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_16_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_16_INDEX, &BUFMNG_STATUS_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDSVC_ANALYZER_UPDATE_FIFO_TABLE", 1, CORE_16_INDEX, &SPDSVC_ANALYZER_UPDATE_FIFO_TABLE_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDSVC_ANALYZER_PD_FIFO_TABLE", 1, CORE_16_INDEX, &SPDSVC_ANALYZER_PD_FIFO_TABLE_16, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDSVC_GEN_PARAMS_TABLE", 1, CORE_16_INDEX, &SPDSVC_GEN_PARAMS_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_16_INDEX, &EPSRAM_BASE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TCPSPDTEST_DOWNLOAD_UPDATE_FIFO_TABLE", 1, CORE_16_INDEX, &TCPSPDTEST_DOWNLOAD_UPDATE_FIFO_TABLE_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "TCPSPDTEST_DOWNLOAD_PD_FIFO_TABLE", 1, CORE_16_INDEX, &TCPSPDTEST_DOWNLOAD_PD_FIFO_TABLE_16, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_16_INDEX, &PADDING_ZERO_BUFFER_16, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_16_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TCPSPDTEST_UPLOAD_UPDATE_FIFO_TABLE", 1, CORE_16_INDEX, &TCPSPDTEST_UPLOAD_UPDATE_FIFO_TABLE_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "TCPSPDTEST_UPLOAD_PD_FIFO_TABLE", 1, CORE_16_INDEX, &TCPSPDTEST_UPLOAD_PD_FIFO_TABLE_16, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_16_INDEX, &DHD_RADIO_CFG_16, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "TCPSPDTEST_ENGINE_GLOBAL_TABLE", 1, CORE_16_INDEX, &TCPSPDTEST_ENGINE_GLOBAL_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_16_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_16_INDEX, &SYSTEM_CONFIGURATION_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_16_INDEX, &CPU_METER_TO_POLICER_TABLE_16, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_16_INDEX, &DHD_HW_CFG_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_16_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_16_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_16, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_16_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_16, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_16_INDEX, &PRINTR_CNTR_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PKTGEN_SBPM_EXTS", 1, CORE_16_INDEX, &PKTGEN_SBPM_EXTS_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_16_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_16, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_16_INDEX, &CSO_DISABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PKTGEN_SBPM_PREALLOC", 1, CORE_16_INDEX, &PKTGEN_SBPM_PREALLOC_16, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_16_INDEX, &RSS_INDIRECTION_TABLE_16, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "PKTGEN_FPM_UG_MGMT", 1, CORE_16_INDEX, &PKTGEN_FPM_UG_MGMT_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_16_INDEX, &TASK_IDX_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_16_INDEX, &SCORE_CFG_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_16_INDEX, &FPM_GLOBAL_CFG_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_16_INDEX, &RX_MIRRORING_CONFIGURATION_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_16_INDEX, &BITS_CALC_MASKS_TABLE_16, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDSVC_GEN_DISPATCHER_CREDIT_TABLE", 1, CORE_16_INDEX, &SPDSVC_GEN_DISPATCHER_CREDIT_TABLE_16, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_16_INDEX, &TX_MIRRORING_CONFIGURATION_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TCPSPDTEST_DOWNLOAD_DISPATCHER_CREDIT_TABLE", 1, CORE_16_INDEX, &TCPSPDTEST_DOWNLOAD_DISPATCHER_CREDIT_TABLE_16, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_16_INDEX, &MAC_TYPE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_16_INDEX, &CORE_IDX_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_16_INDEX, &DEBUG_PRINT_CORE_LOCK_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TCPSPDTEST_UPLOAD_DISPATCHER_CREDIT_TABLE", 1, CORE_16_INDEX, &TCPSPDTEST_UPLOAD_DISPATCHER_CREDIT_TABLE_16, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_16_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_16_INDEX, &SRAM_DUMMY_STORE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TCPSPDTEST_UPLOAD_TIMER_DISPATCHER_CREDIT_TABLE", 1, CORE_16_INDEX, &TCPSPDTEST_UPLOAD_TIMER_DISPATCHER_CREDIT_TABLE_16, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_16_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_16_INDEX, &PROCESSING_CSO_STAT_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_16_INDEX, &DHD_FPM_THRESHOLDS_16, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "UDPSPDT_SCRATCH_TABLE", 1, CORE_16_INDEX, &UDPSPDT_SCRATCH_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PKTGEN_CURR_SBPM_HDR_PTR", 1, CORE_16_INDEX, &PKTGEN_CURR_SBPM_HDR_PTR_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PKTGEN_NUM_OF_AVAIL_SBPM_HDRS", 1, CORE_16_INDEX, &PKTGEN_NUM_OF_AVAIL_SBPM_HDRS_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PKTGEN_SBPM_END_PTR", 1, CORE_16_INDEX, &PKTGEN_SBPM_END_PTR_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_16_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PKTGEN_BBMSG_REPLY_SCRATCH", 1, CORE_16_INDEX, &PKTGEN_BBMSG_REPLY_SCRATCH_16, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_16_INDEX, &DEBUG_PRINT_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_16_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_16, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_16_INDEX, &GDX_PARAMS_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_16_INDEX, &FW_ERROR_VECTOR_TABLE_16, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_TX_SCRATCHPAD", 1, CORE_17_INDEX, &CPU_TX_SCRATCHPAD_17, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_17_INDEX, &SHARED_DEBUG_BUFFER_17, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_17_INDEX, &PROCESSING0_STACK_17, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_17_INDEX, &PROCESSING1_STACK_17, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_17_INDEX, &PROCESSING2_STACK_17, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_17_INDEX, &PROCESSING3_STACK_17, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "REPO_TASKS_PACKET_BUFFER", 1, CORE_17_INDEX, &REPO_TASKS_PACKET_BUFFER_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_17_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_17, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_17_INDEX, &PROCESSING4_STACK_17, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_17_INDEX, &PROCESSING5_STACK_17, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_17_INDEX, &PROCESSING6_STACK_17, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_17_INDEX, &PROCESSING7_STACK_17, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_17_INDEX, &RX_FLOW_TABLE_17, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_TX_FROM_ABS_STACK", 1, CORE_17_INDEX, &CPU_TX_FROM_ABS_STACK_17, 256, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_17_INDEX, &POLICER_PARAMS_TABLE_17, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_TX_FPM_STACK", 1, CORE_17_INDEX, &CPU_TX_FPM_STACK_17, 200, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_17_INDEX, &CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RECYCLE_INTERRUPT_COALESCING_TABLE", 1, CORE_17_INDEX, &CPU_RECYCLE_INTERRUPT_COALESCING_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_17_INDEX, &SPDTEST_GEN_PARAM_17, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RECYCLE_SRAM_PD_FIFO", 1, CORE_17_INDEX, &CPU_RECYCLE_SRAM_PD_FIFO_17, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_17_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_17, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_17_INDEX, &CPU_REASON_TO_METER_TABLE_17, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_TX_REPRO_STACK", 1, CORE_17_INDEX, &CPU_TX_REPRO_STACK_17, 176, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_17_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_17, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_17_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_17, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_17_INDEX, &PARSER_KEY_BUILD_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_17_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_17, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_17_INDEX, &RX_MIRRORING_TABLE_17, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_17_INDEX, &DOS_DROP_REASONS_CFG_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_TIMER", 1, CORE_17_INDEX, &GENERAL_TIMER_17, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_17_INDEX, &INGRESS_FILTER_PROFILE_TABLE_17, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_17_INDEX, &VPORT_CFG_TABLE_17, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_INT_INTERRUPT_SCRATCH", 1, CORE_17_INDEX, &CPU_INT_INTERRUPT_SCRATCH_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SG_CONTEXT_TABLE", 1, CORE_17_INDEX, &SG_CONTEXT_TABLE_17, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_17_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_17, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_17_INDEX, &BUFMNG_STATUS_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SG_DESC_TABLE", 1, CORE_17_INDEX, &SG_DESC_TABLE_17, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RECYCLE_STACK", 1, CORE_17_INDEX, &CPU_RECYCLE_STACK_17, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_TIMER_STACK", 1, CORE_17_INDEX, &GENERAL_TIMER_STACK_17, 72, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_17_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_17_INDEX, &RSS_INDIRECTION_TABLE_17, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_17_INDEX, &DHD_RADIO_CFG_17, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_17_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_17, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_17_INDEX, &GENERAL_TIMER_ACTION_VEC_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_17_INDEX, &LOOPBACK_QUEUE_TABLE_17, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_17_INDEX, &IS_QEMU_MODE_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_17_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_17_INDEX, &VPORT_CFG_EX_TABLE_17, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_17_INDEX, &LOOPBACK_WAN_FLOW_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_17_INDEX, &CORE_ID_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_17_INDEX, &PADDING_ZERO_BUFFER_17, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_17_INDEX, &SYSTEM_CONFIGURATION_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "QUEUE_THRESHOLD_VECTOR", 1, CORE_17_INDEX, &QUEUE_THRESHOLD_VECTOR_17, 14, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_17_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_17, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_TX_ABS_TRANSMIT_PD", 1, CORE_17_INDEX, &CPU_TX_ABS_TRANSMIT_PD_17, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_17_INDEX, &CPU_METER_TO_POLICER_TABLE_17, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_FLOW_ENABLE_TABLE", 1, CORE_17_INDEX, &TX_FLOW_ENABLE_TABLE_17, 27, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_17_INDEX, &PRINTR_CNTR_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_17_INDEX, &MUTEX_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_17_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_17, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_17_INDEX, &CSO_DISABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_FLOW_ENCRYPT_TABLE", 1, CORE_17_INDEX, &TX_FLOW_ENCRYPT_TABLE_17, 27, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_17_INDEX, &CORE_IDX_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_17_INDEX, &EPSRAM_BASE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "RING_CPU_TX_DESCRIPTOR_DATA_TABLE", 1, CORE_17_INDEX, &RING_CPU_TX_DESCRIPTOR_DATA_TABLE_17, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_17_INDEX, &DHD_HW_CFG_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_17_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_17_INDEX, &SCORE_CFG_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_17_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_17, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_17_INDEX, &DEBUG_PRINT_CORE_LOCK_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_TX_RING_DESCRIPTOR_TABLE", 1, CORE_17_INDEX, &CPU_TX_RING_DESCRIPTOR_TABLE_17, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "RING_CPU_TX_DESCRIPTOR_DATA_ABS_TABLE", 1, CORE_17_INDEX, &RING_CPU_TX_DESCRIPTOR_DATA_ABS_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE", 1, CORE_17_INDEX, &CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_17, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_17_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_17_INDEX, &FPM_GLOBAL_CFG_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_17_INDEX, &TASK_IDX_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_17_INDEX, &BITS_CALC_MASKS_TABLE_17, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE", 1, CORE_17_INDEX, &CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_17, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_17_INDEX, &RX_MIRRORING_CONFIGURATION_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_17_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_17_INDEX, &TX_MIRRORING_CONFIGURATION_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_17_INDEX, &PROCESSING_CSO_STAT_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_17_INDEX, &MAC_TYPE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_17_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_17_INDEX, &SRAM_DUMMY_STORE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_17_INDEX, &DHD_FPM_THRESHOLDS_17, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_17_INDEX, &CPU_RECYCLE_RING_DESCRIPTOR_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE", 1, CORE_17_INDEX, &CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE_17, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RECYCLE_INTERRUPT_SCRATCH", 1, CORE_17_INDEX, &CPU_RECYCLE_INTERRUPT_SCRATCH_17, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "REPROC2_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_17_INDEX, &REPROC2_TRANSMIT_TASK_WAKE_UP_BB_MSG_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_17_INDEX, &DEBUG_PRINT_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_17_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_17, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_17_INDEX, &GDX_PARAMS_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_2_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_17_INDEX, &CSO_2_TRANSMIT_TASK_WAKE_UP_BB_MSG_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE", 1, CORE_17_INDEX, &CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_TX_RING_INDICES_VALUES_TABLE", 1, CORE_17_INDEX, &CPU_TX_RING_INDICES_VALUES_TABLE_17, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_17_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RECYCLE_SHADOW_RD_IDX", 1, CORE_17_INDEX, &CPU_RECYCLE_SHADOW_RD_IDX_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RECYCLE_SHADOW_WR_IDX", 1, CORE_17_INDEX, &CPU_RECYCLE_SHADOW_WR_IDX_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_17_INDEX, &FW_ERROR_VECTOR_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RECYCLE_NEXT_PTR_TABLE", 1, CORE_17_INDEX, &CPU_RECYCLE_NEXT_PTR_TABLE_17, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_COMPLETE_COMMON_RADIO_DATA", 1, CORE_18_INDEX, &DHD_COMPLETE_COMMON_RADIO_DATA_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_18_INDEX, &RX_FLOW_TABLE_18, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_18_INDEX, &SHARED_DEBUG_BUFFER_18, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_18_INDEX, &PROCESSING0_STACK_18, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_18_INDEX, &PROCESSING1_STACK_18, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_18_INDEX, &PROCESSING2_STACK_18, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_18_INDEX, &PROCESSING3_STACK_18, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_18_INDEX, &PROCESSING4_STACK_18, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_18_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_18, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_18_INDEX, &PROCESSING5_STACK_18, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_18_INDEX, &PROCESSING6_STACK_18, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_18_INDEX, &PROCESSING7_STACK_18, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_18_INDEX, &POLICER_PARAMS_TABLE_18, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_18_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_18, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_18_INDEX, &CPU_REASON_TO_METER_TABLE_18, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_18_INDEX, &INGRESS_FILTER_PROFILE_TABLE_18, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_18_INDEX, &VPORT_CFG_TABLE_18, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_18_INDEX, &MUTEX_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RX_COMPLETE_0_STACK", 1, CORE_18_INDEX, &DHD_RX_COMPLETE_0_STACK_18, 112, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_18_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_18, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RX_COMPLETE_1_STACK", 1, CORE_18_INDEX, &DHD_RX_COMPLETE_1_STACK_18, 112, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_18_INDEX, &RSS_INDIRECTION_TABLE_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RX_COMPLETE_2_STACK", 1, CORE_18_INDEX, &DHD_RX_COMPLETE_2_STACK_18, 112, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_DOORBELL_TX_COMPLETE_VALUE", 1, CORE_18_INDEX, &DHD_DOORBELL_TX_COMPLETE_VALUE_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_18_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_18, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_18_INDEX, &SPDTEST_GEN_PARAM_18, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_18_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_18, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_REPLY", 1, CORE_18_INDEX, &DHD_FPM_REPLY_18, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_18_INDEX, &DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE", 1, CORE_18_INDEX, &DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_18, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_TX_COMPLETE_FLOW_RING_BUFFER", 1, CORE_18_INDEX, &DHD_TX_COMPLETE_FLOW_RING_BUFFER_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE", 1, CORE_18_INDEX, &DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_18, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RX_POST_FLOW_RING_BUFFER", 1, CORE_18_INDEX, &DHD_RX_POST_FLOW_RING_BUFFER_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_TX_COMPLETE_0_STACK", 1, CORE_18_INDEX, &DHD_TX_COMPLETE_0_STACK_18, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_TX_COMPLETE_1_STACK", 1, CORE_18_INDEX, &DHD_TX_COMPLETE_1_STACK_18, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_TX_COMPLETE_2_STACK", 1, CORE_18_INDEX, &DHD_TX_COMPLETE_2_STACK_18, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_18_INDEX, &RX_MIRRORING_TABLE_18, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_18_INDEX, &DOS_DROP_REASONS_CFG_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_18_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_18, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_18_INDEX, &IS_QEMU_MODE_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_18_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_18_INDEX, &LOOPBACK_QUEUE_TABLE_18, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_18_INDEX, &LOOPBACK_WAN_FLOW_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_18_INDEX, &CORE_ID_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_18_INDEX, &VPORT_CFG_EX_TABLE_18, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_18_INDEX, &MAC_TYPE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_18_INDEX, &PADDING_ZERO_BUFFER_18, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_18_INDEX, &SYSTEM_CONFIGURATION_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_18_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_18, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_18_INDEX, &BUFMNG_STATUS_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_18_INDEX, &PARSER_KEY_BUILD_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_18_INDEX, &DHD_RADIO_CFG_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_18_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_18, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_18_INDEX, &PRINTR_CNTR_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_18_INDEX, &DHD_HW_CFG_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_18_INDEX, &EPSRAM_BASE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_18_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_18, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_18_INDEX, &CPU_METER_TO_POLICER_TABLE_18, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_DOORBELL_RX_COMPLETE_VALUE", 1, CORE_18_INDEX, &DHD_DOORBELL_RX_COMPLETE_VALUE_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_DOORBELL_RX_POST_VALUE", 1, CORE_18_INDEX, &DHD_DOORBELL_RX_POST_VALUE_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_18_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_18, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_18_INDEX, &CSO_DISABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_CPU_INT_ID", 1, CORE_18_INDEX, &DHD_CPU_INT_ID_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_18_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_18_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RX_COMPLETE_FLOW_RING_BUFFER", 1, CORE_18_INDEX, &DHD_RX_COMPLETE_FLOW_RING_BUFFER_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_18_INDEX, &FPM_GLOBAL_CFG_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_18_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_18_INDEX, &BITS_CALC_MASKS_TABLE_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_18_INDEX, &PROCESSING_CSO_STAT_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_18_INDEX, &TASK_IDX_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_18_INDEX, &DHD_FPM_THRESHOLDS_18, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_18_INDEX, &RX_MIRRORING_CONFIGURATION_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_18_INDEX, &DEBUG_PRINT_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_18_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_18, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_18_INDEX, &DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RX_POST_RING_SIZE", 1, CORE_18_INDEX, &DHD_RX_POST_RING_SIZE_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RX_COMPLETE_RING_SIZE", 1, CORE_18_INDEX, &DHD_RX_COMPLETE_RING_SIZE_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_TX_COMPLETE_RING_SIZE", 1, CORE_18_INDEX, &DHD_TX_COMPLETE_RING_SIZE_18, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_18_INDEX, &SCORE_CFG_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_18_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_18_INDEX, &GDX_PARAMS_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_18_INDEX, &TX_MIRRORING_CONFIGURATION_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_MIRRORING_MINIFPM_PARAMS", 1, CORE_18_INDEX, &DHD_MIRRORING_MINIFPM_PARAMS_18, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_18_INDEX, &CORE_IDX_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_18_INDEX, &DEBUG_PRINT_CORE_LOCK_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_18_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_18_INDEX, &SRAM_DUMMY_STORE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_18_INDEX, &FW_ERROR_VECTOR_TABLE_18, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_19_INDEX, &SHARED_DEBUG_BUFFER_19, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_19_INDEX, &PROCESSING0_STACK_19, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_19_INDEX, &PROCESSING1_STACK_19, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_19_INDEX, &PROCESSING2_STACK_19, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_19_INDEX, &PROCESSING3_STACK_19, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_19_INDEX, &PROCESSING4_STACK_19, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_MCAST_2_TASKS_PACKET_BUFFER", 1, CORE_19_INDEX, &PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_19, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_19_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_19, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_19_INDEX, &PROCESSING5_STACK_19, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_19_INDEX, &PROCESSING6_STACK_19, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_19_INDEX, &PROCESSING7_STACK_19, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST0_STACK", 1, CORE_19_INDEX, &MULTICAST0_STACK_19, 448, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_19_INDEX, &CPU_REASON_TO_METER_TABLE_19, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST1_STACK", 1, CORE_19_INDEX, &MULTICAST1_STACK_19, 448, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_19_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_19, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_19_INDEX, &RX_FLOW_TABLE_19, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_19_INDEX, &POLICER_PARAMS_TABLE_19, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_19_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_19, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_19_INDEX, &RX_MIRRORING_TABLE_19, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_19_INDEX, &DOS_DROP_REASONS_CFG_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_19_INDEX, &INGRESS_FILTER_PROFILE_TABLE_19, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_19_INDEX, &VPORT_CFG_TABLE_19, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_19_INDEX, &MUTEX_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_19_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_19, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_19_INDEX, &SPDTEST_GEN_PARAM_19, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_19_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_19, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_MAX_REPLICATION_FLAG_TABLE", 1, CORE_19_INDEX, &MCAST_MAX_REPLICATION_FLAG_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_19_INDEX, &LOOPBACK_QUEUE_TABLE_19, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_19_INDEX, &IS_QEMU_MODE_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_19_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_19_INDEX, &PARSER_KEY_BUILD_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_19_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_19, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_19_INDEX, &VPORT_CFG_EX_TABLE_19, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_19_INDEX, &LOOPBACK_WAN_FLOW_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_19_INDEX, &CORE_ID_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_19_INDEX, &PADDING_ZERO_BUFFER_19, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_19_INDEX, &SYSTEM_CONFIGURATION_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_19_INDEX, &BUFMNG_STATUS_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_19_INDEX, &DHD_RADIO_CFG_19, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_19_INDEX, &CPU_METER_TO_POLICER_TABLE_19, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_19_INDEX, &DHD_HW_CFG_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_19_INDEX, &EPSRAM_BASE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_19_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_19, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_19_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_19, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_19_INDEX, &PRINTR_CNTR_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_19_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_19, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_19_INDEX, &RSS_INDIRECTION_TABLE_19, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_19_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_19, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_19_INDEX, &CSO_DISABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_19_INDEX, &FPM_GLOBAL_CFG_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_19_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_19_INDEX, &BITS_CALC_MASKS_TABLE_19, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_19_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_19_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_19_INDEX, &PROCESSING_CSO_STAT_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_19_INDEX, &TASK_IDX_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_19_INDEX, &DHD_FPM_THRESHOLDS_19, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_19_INDEX, &RX_MIRRORING_CONFIGURATION_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_19_INDEX, &DEBUG_PRINT_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_19_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_19, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_19_INDEX, &SCORE_CFG_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_19_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_19_INDEX, &GDX_PARAMS_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_19_INDEX, &TX_MIRRORING_CONFIGURATION_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_19_INDEX, &FW_ERROR_VECTOR_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_19_INDEX, &MAC_TYPE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_19_INDEX, &CORE_IDX_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_19_INDEX, &DEBUG_PRINT_CORE_LOCK_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_19_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_19_INDEX, &SRAM_DUMMY_STORE_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST_KEY_MASK", 1, CORE_19_INDEX, &MULTICAST_KEY_MASK_19, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_20_INDEX, &SHARED_DEBUG_BUFFER_20, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_20_INDEX, &PROCESSING0_STACK_20, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_20_INDEX, &PROCESSING1_STACK_20, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_20_INDEX, &PROCESSING2_STACK_20, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_20_INDEX, &PROCESSING3_STACK_20, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_20_INDEX, &PROCESSING4_STACK_20, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_MCAST_2_TASKS_PACKET_BUFFER", 1, CORE_20_INDEX, &PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_20, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_20_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_20, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_20_INDEX, &PROCESSING5_STACK_20, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_20_INDEX, &PROCESSING6_STACK_20, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_20_INDEX, &PROCESSING7_STACK_20, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST0_STACK", 1, CORE_20_INDEX, &MULTICAST0_STACK_20, 448, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_20_INDEX, &CPU_REASON_TO_METER_TABLE_20, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST1_STACK", 1, CORE_20_INDEX, &MULTICAST1_STACK_20, 448, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_20_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_20, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_20_INDEX, &RX_FLOW_TABLE_20, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_20_INDEX, &POLICER_PARAMS_TABLE_20, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_20_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_20, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_20_INDEX, &RX_MIRRORING_TABLE_20, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_20_INDEX, &DOS_DROP_REASONS_CFG_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_20_INDEX, &INGRESS_FILTER_PROFILE_TABLE_20, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_20_INDEX, &VPORT_CFG_TABLE_20, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_20_INDEX, &MUTEX_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_20_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_20, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_20_INDEX, &SPDTEST_GEN_PARAM_20, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_20_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_20, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_MAX_REPLICATION_FLAG_TABLE", 1, CORE_20_INDEX, &MCAST_MAX_REPLICATION_FLAG_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_20_INDEX, &LOOPBACK_QUEUE_TABLE_20, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_20_INDEX, &IS_QEMU_MODE_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_20_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_20_INDEX, &PARSER_KEY_BUILD_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_20_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_20, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_20_INDEX, &VPORT_CFG_EX_TABLE_20, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_20_INDEX, &LOOPBACK_WAN_FLOW_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_20_INDEX, &CORE_ID_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_20_INDEX, &PADDING_ZERO_BUFFER_20, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_20_INDEX, &SYSTEM_CONFIGURATION_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_20_INDEX, &BUFMNG_STATUS_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_20_INDEX, &DHD_RADIO_CFG_20, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_20_INDEX, &CPU_METER_TO_POLICER_TABLE_20, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_20_INDEX, &DHD_HW_CFG_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_20_INDEX, &EPSRAM_BASE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_20_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_20, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_20_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_20, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_20_INDEX, &PRINTR_CNTR_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_20_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_20, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_20_INDEX, &RSS_INDIRECTION_TABLE_20, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_20_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_20, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_20_INDEX, &CSO_DISABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_20_INDEX, &FPM_GLOBAL_CFG_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_20_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_20_INDEX, &BITS_CALC_MASKS_TABLE_20, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_20_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_20_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_20_INDEX, &PROCESSING_CSO_STAT_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_20_INDEX, &TASK_IDX_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_20_INDEX, &DHD_FPM_THRESHOLDS_20, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_20_INDEX, &RX_MIRRORING_CONFIGURATION_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_20_INDEX, &DEBUG_PRINT_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_20_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_20, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_20_INDEX, &SCORE_CFG_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_20_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_20_INDEX, &GDX_PARAMS_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_20_INDEX, &TX_MIRRORING_CONFIGURATION_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_20_INDEX, &FW_ERROR_VECTOR_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_20_INDEX, &MAC_TYPE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_20_INDEX, &CORE_IDX_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_20_INDEX, &DEBUG_PRINT_CORE_LOCK_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_20_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_20_INDEX, &SRAM_DUMMY_STORE_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST_KEY_MASK", 1, CORE_20_INDEX, &MULTICAST_KEY_MASK_20, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_21_INDEX, &SHARED_DEBUG_BUFFER_21, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_21_INDEX, &PROCESSING0_STACK_21, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_21_INDEX, &PROCESSING1_STACK_21, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_21_INDEX, &PROCESSING2_STACK_21, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_21_INDEX, &PROCESSING3_STACK_21, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_21_INDEX, &PROCESSING4_STACK_21, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_MCAST_2_TASKS_PACKET_BUFFER", 1, CORE_21_INDEX, &PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_21, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_21_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_21, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_21_INDEX, &PROCESSING5_STACK_21, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_21_INDEX, &PROCESSING6_STACK_21, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_21_INDEX, &PROCESSING7_STACK_21, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST0_STACK", 1, CORE_21_INDEX, &MULTICAST0_STACK_21, 448, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_21_INDEX, &CPU_REASON_TO_METER_TABLE_21, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST1_STACK", 1, CORE_21_INDEX, &MULTICAST1_STACK_21, 448, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_21_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_21, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_21_INDEX, &RX_FLOW_TABLE_21, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_21_INDEX, &POLICER_PARAMS_TABLE_21, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_21_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_21, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_21_INDEX, &RX_MIRRORING_TABLE_21, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_21_INDEX, &DOS_DROP_REASONS_CFG_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_21_INDEX, &INGRESS_FILTER_PROFILE_TABLE_21, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_21_INDEX, &VPORT_CFG_TABLE_21, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_21_INDEX, &MUTEX_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_21_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_21, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_21_INDEX, &SPDTEST_GEN_PARAM_21, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_21_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_21, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_MAX_REPLICATION_FLAG_TABLE", 1, CORE_21_INDEX, &MCAST_MAX_REPLICATION_FLAG_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_21_INDEX, &LOOPBACK_QUEUE_TABLE_21, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_21_INDEX, &IS_QEMU_MODE_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_21_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_21_INDEX, &PARSER_KEY_BUILD_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_21_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_21, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_21_INDEX, &VPORT_CFG_EX_TABLE_21, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_21_INDEX, &LOOPBACK_WAN_FLOW_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_21_INDEX, &CORE_ID_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_21_INDEX, &PADDING_ZERO_BUFFER_21, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_21_INDEX, &SYSTEM_CONFIGURATION_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_21_INDEX, &BUFMNG_STATUS_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_21_INDEX, &DHD_RADIO_CFG_21, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_21_INDEX, &CPU_METER_TO_POLICER_TABLE_21, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_21_INDEX, &DHD_HW_CFG_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_21_INDEX, &EPSRAM_BASE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_21_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_21, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_21_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_21, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_21_INDEX, &PRINTR_CNTR_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_21_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_21, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_21_INDEX, &RSS_INDIRECTION_TABLE_21, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_21_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_21, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_21_INDEX, &CSO_DISABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_21_INDEX, &FPM_GLOBAL_CFG_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_21_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_21_INDEX, &BITS_CALC_MASKS_TABLE_21, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_21_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_21_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_21_INDEX, &PROCESSING_CSO_STAT_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_21_INDEX, &TASK_IDX_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_21_INDEX, &DHD_FPM_THRESHOLDS_21, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_21_INDEX, &RX_MIRRORING_CONFIGURATION_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_21_INDEX, &DEBUG_PRINT_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_21_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_21, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_21_INDEX, &SCORE_CFG_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_21_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_21_INDEX, &GDX_PARAMS_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_21_INDEX, &TX_MIRRORING_CONFIGURATION_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_21_INDEX, &FW_ERROR_VECTOR_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_21_INDEX, &MAC_TYPE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_21_INDEX, &CORE_IDX_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_21_INDEX, &DEBUG_PRINT_CORE_LOCK_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_21_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_21_INDEX, &SRAM_DUMMY_STORE_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST_KEY_MASK", 1, CORE_21_INDEX, &MULTICAST_KEY_MASK_21, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_22_INDEX, &SHARED_DEBUG_BUFFER_22, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_22_INDEX, &PROCESSING0_STACK_22, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_22_INDEX, &PROCESSING1_STACK_22, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_22_INDEX, &PROCESSING2_STACK_22, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_22_INDEX, &PROCESSING3_STACK_22, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_22_INDEX, &PROCESSING4_STACK_22, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_MCAST_2_TASKS_PACKET_BUFFER", 1, CORE_22_INDEX, &PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_22, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_22_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_22, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_22_INDEX, &PROCESSING5_STACK_22, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_22_INDEX, &PROCESSING6_STACK_22, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_22_INDEX, &PROCESSING7_STACK_22, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST0_STACK", 1, CORE_22_INDEX, &MULTICAST0_STACK_22, 448, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_22_INDEX, &CPU_REASON_TO_METER_TABLE_22, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST1_STACK", 1, CORE_22_INDEX, &MULTICAST1_STACK_22, 448, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_22_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_22, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_22_INDEX, &RX_FLOW_TABLE_22, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_22_INDEX, &POLICER_PARAMS_TABLE_22, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_22_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_22, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_22_INDEX, &RX_MIRRORING_TABLE_22, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_22_INDEX, &DOS_DROP_REASONS_CFG_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_22_INDEX, &INGRESS_FILTER_PROFILE_TABLE_22, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_22_INDEX, &VPORT_CFG_TABLE_22, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_22_INDEX, &MUTEX_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_22_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_22, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_22_INDEX, &SPDTEST_GEN_PARAM_22, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_22_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_22, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_MAX_REPLICATION_FLAG_TABLE", 1, CORE_22_INDEX, &MCAST_MAX_REPLICATION_FLAG_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_22_INDEX, &LOOPBACK_QUEUE_TABLE_22, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_22_INDEX, &IS_QEMU_MODE_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_22_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_22_INDEX, &PARSER_KEY_BUILD_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_22_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_22, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_22_INDEX, &VPORT_CFG_EX_TABLE_22, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_22_INDEX, &LOOPBACK_WAN_FLOW_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_22_INDEX, &CORE_ID_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_22_INDEX, &PADDING_ZERO_BUFFER_22, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_22_INDEX, &SYSTEM_CONFIGURATION_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_22_INDEX, &BUFMNG_STATUS_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_22_INDEX, &DHD_RADIO_CFG_22, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_22_INDEX, &CPU_METER_TO_POLICER_TABLE_22, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_22_INDEX, &DHD_HW_CFG_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_22_INDEX, &EPSRAM_BASE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_22_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_22, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_22_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_22, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_22_INDEX, &PRINTR_CNTR_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_22_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_22, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_22_INDEX, &RSS_INDIRECTION_TABLE_22, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_22_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_22, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_22_INDEX, &CSO_DISABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_22_INDEX, &FPM_GLOBAL_CFG_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_22_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_22_INDEX, &BITS_CALC_MASKS_TABLE_22, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_22_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_22_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_22_INDEX, &PROCESSING_CSO_STAT_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_22_INDEX, &TASK_IDX_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_22_INDEX, &DHD_FPM_THRESHOLDS_22, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_22_INDEX, &RX_MIRRORING_CONFIGURATION_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_22_INDEX, &DEBUG_PRINT_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_22_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_22, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_22_INDEX, &SCORE_CFG_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_22_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_22_INDEX, &GDX_PARAMS_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_22_INDEX, &TX_MIRRORING_CONFIGURATION_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_22_INDEX, &FW_ERROR_VECTOR_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_22_INDEX, &MAC_TYPE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_22_INDEX, &CORE_IDX_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_22_INDEX, &DEBUG_PRINT_CORE_LOCK_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_22_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_22_INDEX, &SRAM_DUMMY_STORE_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST_KEY_MASK", 1, CORE_22_INDEX, &MULTICAST_KEY_MASK_22, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_23_INDEX, &SHARED_DEBUG_BUFFER_23, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING0_STACK", 1, CORE_23_INDEX, &PROCESSING0_STACK_23, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING1_STACK", 1, CORE_23_INDEX, &PROCESSING1_STACK_23, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING2_STACK", 1, CORE_23_INDEX, &PROCESSING2_STACK_23, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING3_STACK", 1, CORE_23_INDEX, &PROCESSING3_STACK_23, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING4_STACK", 1, CORE_23_INDEX, &PROCESSING4_STACK_23, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_MCAST_2_TASKS_PACKET_BUFFER", 1, CORE_23_INDEX, &PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_23, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_8_TASKS_PACKET_BUFFER", 1, CORE_23_INDEX, &PROCESSING_8_TASKS_PACKET_BUFFER_23, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING5_STACK", 1, CORE_23_INDEX, &PROCESSING5_STACK_23, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING6_STACK", 1, CORE_23_INDEX, &PROCESSING6_STACK_23, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING7_STACK", 1, CORE_23_INDEX, &PROCESSING7_STACK_23, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST0_STACK", 1, CORE_23_INDEX, &MULTICAST0_STACK_23, 448, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_METER_TABLE", 1, CORE_23_INDEX, &CPU_REASON_TO_METER_TABLE_23, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST1_STACK", 1, CORE_23_INDEX, &MULTICAST1_STACK_23, 448, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_AND_VPORT_TO_METER_TABLE", 1, CORE_23_INDEX, &CPU_REASON_AND_VPORT_TO_METER_TABLE_23, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_FLOW_TABLE", 1, CORE_23_INDEX, &RX_FLOW_TABLE_23, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "POLICER_PARAMS_TABLE", 1, CORE_23_INDEX, &POLICER_PARAMS_TABLE_23, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_DATA_COLLECTION_PROFILE_TABLE", 1, CORE_23_INDEX, &SCORE_DATA_COLLECTION_PROFILE_TABLE_23, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_TABLE", 1, CORE_23_INDEX, &RX_MIRRORING_TABLE_23, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DOS_DROP_REASONS_CFG", 1, CORE_23_INDEX, &DOS_DROP_REASONS_CFG_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_PROFILE_TABLE", 1, CORE_23_INDEX, &INGRESS_FILTER_PROFILE_TABLE_23, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_TABLE", 1, CORE_23_INDEX, &VPORT_CFG_TABLE_23, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_23_INDEX, &MUTEX_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TR471_SPDSVC_RX_PKT_ID_TABLE", 1, CORE_23_INDEX, &TR471_SPDSVC_RX_PKT_ID_TABLE_23, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_GEN_PARAM", 1, CORE_23_INDEX, &SPDTEST_GEN_PARAM_23, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "HOST_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_23_INDEX, &HOST_TX_TRUNCATE_MIRRORING_TABLE_23, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_MAX_REPLICATION_FLAG_TABLE", 1, CORE_23_INDEX, &MCAST_MAX_REPLICATION_FLAG_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_QUEUE_TABLE", 1, CORE_23_INDEX, &LOOPBACK_QUEUE_TABLE_23, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_23_INDEX, &IS_QEMU_MODE_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDTEST_NUM_OF_RX_FLOWS", 1, CORE_23_INDEX, &SPDTEST_NUM_OF_RX_FLOWS_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PARSER_KEY_BUILD_TABLE", 1, CORE_23_INDEX, &PARSER_KEY_BUILD_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_23_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_23, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_CFG_EX_TABLE", 1, CORE_23_INDEX, &VPORT_CFG_EX_TABLE_23, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "LOOPBACK_WAN_FLOW_TABLE", 1, CORE_23_INDEX, &LOOPBACK_WAN_FLOW_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_23_INDEX, &CORE_ID_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PADDING_ZERO_BUFFER", 1, CORE_23_INDEX, &PADDING_ZERO_BUFFER_23, 7, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_23_INDEX, &SYSTEM_CONFIGURATION_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_STATUS_TABLE", 1, CORE_23_INDEX, &BUFMNG_STATUS_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_23_INDEX, &DHD_RADIO_CFG_23, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_METER_TO_POLICER_TABLE", 1, CORE_23_INDEX, &CPU_METER_TO_POLICER_TABLE_23, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_23_INDEX, &DHD_HW_CFG_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_23_INDEX, &EPSRAM_BASE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MCAST_RDC_IN_FLIGHT_COUNTER", 1, CORE_23_INDEX, &MCAST_RDC_IN_FLIGHT_COUNTER_23, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_23_INDEX, &VPORT_TO_RL_OVERHEAD_TABLE_23, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_23_INDEX, &PRINTR_CNTR_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "INGRESS_FILTER_L2_REASON_TABLE", 1, CORE_23_INDEX, &INGRESS_FILTER_L2_REASON_TABLE_23, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "RSS_INDIRECTION_TABLE", 1, CORE_23_INDEX, &RSS_INDIRECTION_TABLE_23, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_LOOKUP_PORT_MAPPING_TABLE", 1, CORE_23_INDEX, &VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_23, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_23_INDEX, &CSO_DISABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_23_INDEX, &FPM_GLOBAL_CFG_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_23_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BITS_CALC_MASKS_TABLE", 1, CORE_23_INDEX, &BITS_CALC_MASKS_TABLE_23, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_23_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_COLLECT_DROP_BITMAP_TABLE", 1, CORE_23_INDEX, &SCORE_COLLECT_DROP_BITMAP_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PROCESSING_CSO_STAT_TABLE", 1, CORE_23_INDEX, &PROCESSING_CSO_STAT_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_23_INDEX, &TASK_IDX_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_23_INDEX, &DHD_FPM_THRESHOLDS_23, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "RX_MIRRORING_CONFIGURATION", 1, CORE_23_INDEX, &RX_MIRRORING_CONFIGURATION_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_23_INDEX, &DEBUG_PRINT_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_ID_TO_SBPM_BB_ID_TABLE", 1, CORE_23_INDEX, &CHANNEL_ID_TO_SBPM_BB_ID_TABLE_23, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "SCORE_CFG_TABLE", 1, CORE_23_INDEX, &SCORE_CFG_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_DDR_CTX_TABLE_ADDRESS", 1, CORE_23_INDEX, &IPTV_DDR_CTX_TABLE_ADDRESS_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_23_INDEX, &GDX_PARAMS_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRRORING_CONFIGURATION", 1, CORE_23_INDEX, &TX_MIRRORING_CONFIGURATION_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_23_INDEX, &FW_ERROR_VECTOR_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_23_INDEX, &MAC_TYPE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_23_INDEX, &CORE_IDX_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_23_INDEX, &DEBUG_PRINT_CORE_LOCK_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IPTV_CLASSIFICATION_CFG_TABLE", 1, CORE_23_INDEX, &IPTV_CLASSIFICATION_CFG_TABLE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_23_INDEX, &SRAM_DUMMY_STORE_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MULTICAST_KEY_MASK", 1, CORE_23_INDEX, &MULTICAST_KEY_MASK_23, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DS_TM_TM_FLOW_CNTR_TABLE", 1, CORE_24_INDEX, &DS_TM_TM_FLOW_CNTR_TABLE_24, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_RL_UPDATE_RESPONSE", 1, CORE_24_INDEX, &GSU0_RL_UPDATE_RESPONSE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU1_RL_UPDATE_RESPONSE", 1, CORE_24_INDEX, &GSU1_RL_UPDATE_RESPONSE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU2_RL_UPDATE_RESPONSE", 1, CORE_24_INDEX, &GSU2_RL_UPDATE_RESPONSE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU3_RL_UPDATE_RESPONSE", 1, CORE_24_INDEX, &GSU3_RL_UPDATE_RESPONSE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU4_RL_UPDATE_RESPONSE", 1, CORE_24_INDEX, &GSU4_RL_UPDATE_RESPONSE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_24_INDEX, &GSU0_AQM_UPDATE_STATUS_RESPONSE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU1_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_24_INDEX, &GSU1_AQM_UPDATE_STATUS_RESPONSE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU2_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_24_INDEX, &GSU2_AQM_UPDATE_STATUS_RESPONSE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU3_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_24_INDEX, &GSU3_AQM_UPDATE_STATUS_RESPONSE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU4_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_24_INDEX, &GSU4_AQM_UPDATE_STATUS_RESPONSE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "AQM_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_24_INDEX, &AQM_PROBABILITY_CALC_DESCRIPTOR_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_24_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_24, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_FIFO_GSU0_STACK", 1, CORE_24_INDEX, &UPDATE_FIFO_GSU0_STACK_24, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "AQM_QUEUE_CFG_TABLE", 1, CORE_24_INDEX, &AQM_QUEUE_CFG_TABLE_24, 160, 1, 1 },
#endif
#if defined BCM6885
	{ "RL_UPDATE_TASK_DESCRIPTOR", 1, CORE_24_INDEX, &RL_UPDATE_TASK_DESCRIPTOR_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DS_TM_BBH_TX_WAKE_UP_DATA_TABLE", 1, CORE_24_INDEX, &DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_FIFO_GSU1_STACK", 1, CORE_24_INDEX, &UPDATE_FIFO_GSU1_STACK_24, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_AQM_STATS_TABLE", 1, CORE_24_INDEX, &GSU0_AQM_STATS_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DRIVER_SERVICE_TASK_DESCRIPTOR", 1, CORE_24_INDEX, &DRIVER_SERVICE_TASK_DESCRIPTOR_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_24_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_24_INDEX, &MUTEX_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_FIFO_GSU2_STACK", 1, CORE_24_INDEX, &UPDATE_FIFO_GSU2_STACK_24, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_STACK", 1, CORE_24_INDEX, &TX_GSU0_STACK_24, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "AQM_QUEUE_TABLE", 1, CORE_24_INDEX, &AQM_QUEUE_TABLE_24, 160, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU1_STACK", 1, CORE_24_INDEX, &TX_GSU1_STACK_24, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU2_STACK", 1, CORE_24_INDEX, &TX_GSU2_STACK_24, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU3_STACK", 1, CORE_24_INDEX, &TX_GSU3_STACK_24, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_24_INDEX, &SHARED_DEBUG_BUFFER_24, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU1_AQM_STATS_TABLE", 1, CORE_24_INDEX, &GSU1_AQM_STATS_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FLUSH_STATUS_BB_MSG", 1, CORE_24_INDEX, &FLUSH_STATUS_BB_MSG_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_24_INDEX, &DEBUG_PRINT_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_FIFO_GSU3_STACK", 1, CORE_24_INDEX, &UPDATE_FIFO_GSU3_STACK_24, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU4_STACK", 1, CORE_24_INDEX, &TX_GSU4_STACK_24, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU2_AQM_STATS_TABLE", 1, CORE_24_INDEX, &GSU2_AQM_STATS_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_24_INDEX, &SYSTEM_CONFIGURATION_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_24_INDEX, &GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU1_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_24_INDEX, &GSU1_TRANSMIT_TASK_WAKE_UP_BB_MSG_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_FIFO_GSU4_STACK", 1, CORE_24_INDEX, &UPDATE_FIFO_GSU4_STACK_24, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "DRIVER_SERVICE_TABLE", 1, CORE_24_INDEX, &DRIVER_SERVICE_TABLE_24, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU3_AQM_STATS_TABLE", 1, CORE_24_INDEX, &GSU3_AQM_STATS_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU2_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_24_INDEX, &GSU2_TRANSMIT_TASK_WAKE_UP_BB_MSG_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU3_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_24_INDEX, &GSU3_TRANSMIT_TASK_WAKE_UP_BB_MSG_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU4_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_24_INDEX, &GSU4_TRANSMIT_TASK_WAKE_UP_BB_MSG_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_RL_STACK", 1, CORE_24_INDEX, &UPDATE_RL_STACK_24, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU_SETTING_TABLE", 1, CORE_24_INDEX, &GSU_SETTING_TABLE_24, 5, 1, 1 },
#endif
#if defined BCM6885
	{ "DS_TM_SCHRNR_PTR_UPDATE", 1, CORE_24_INDEX, &DS_TM_SCHRNR_PTR_UPDATE_24, 5, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_24_INDEX, &GSU0_TRANSMIT_TASK_STATUS_BB_MSG_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU4_AQM_STATS_TABLE", 1, CORE_24_INDEX, &GSU4_AQM_STATS_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU1_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_24_INDEX, &GSU1_TRANSMIT_TASK_STATUS_BB_MSG_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU2_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_24_INDEX, &GSU2_TRANSMIT_TASK_STATUS_BB_MSG_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU3_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_24_INDEX, &GSU3_TRANSMIT_TASK_STATUS_BB_MSG_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_AQM_STACK", 1, CORE_24_INDEX, &UPDATE_AQM_STACK_24, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "DRIVER_SERVICE_STACK", 1, CORE_24_INDEX, &DRIVER_SERVICE_STACK_24, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "ETH_TM_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_24_INDEX, &ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_24, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "DS_TM_BB_DESTINATION_TABLE", 1, CORE_24_INDEX, &DS_TM_BB_DESTINATION_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_UPDATE_FIFO_TABLE", 1, CORE_24_INDEX, &GSU0_UPDATE_FIFO_TABLE_24, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_PD", 1, CORE_24_INDEX, &GSU0_TRANSMIT_PD_24, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU1_UPDATE_FIFO_TABLE", 1, CORE_24_INDEX, &GSU1_UPDATE_FIFO_TABLE_24, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU1_TRANSMIT_PD", 1, CORE_24_INDEX, &GSU1_TRANSMIT_PD_24, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU2_UPDATE_FIFO_TABLE", 1, CORE_24_INDEX, &GSU2_UPDATE_FIFO_TABLE_24, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU2_TRANSMIT_PD", 1, CORE_24_INDEX, &GSU2_TRANSMIT_PD_24, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU3_UPDATE_FIFO_TABLE", 1, CORE_24_INDEX, &GSU3_UPDATE_FIFO_TABLE_24, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU3_TRANSMIT_PD", 1, CORE_24_INDEX, &GSU3_TRANSMIT_PD_24, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU4_UPDATE_FIFO_TABLE", 1, CORE_24_INDEX, &GSU4_UPDATE_FIFO_TABLE_24, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU4_TRANSMIT_PD", 1, CORE_24_INDEX, &GSU4_TRANSMIT_PD_24, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "DS_TM_CPU_TX_ABS_COUNTERS", 1, CORE_24_INDEX, &DS_TM_CPU_TX_ABS_COUNTERS_24, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "DS_TM_TRANSMIT_MIRROR_PORT_INFO", 1, CORE_24_INDEX, &DS_TM_TRANSMIT_MIRROR_PORT_INFO_24, 5, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_24_INDEX, &EPSRAM_BASE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE", 1, CORE_24_INDEX, &DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_24, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "DS_TM_MIRRNR_PTR_UPDATE_64", 1, CORE_24_INDEX, &DS_TM_MIRRNR_PTR_UPDATE_64_24, 5, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU4_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_24_INDEX, &GSU4_TRANSMIT_TASK_STATUS_BB_MSG_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DS_TM_VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_24_INDEX, &DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_24, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_24_INDEX, &IS_QEMU_MODE_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_24_INDEX, &FPM_GLOBAL_CFG_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_24_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DS_TM_BBH_TX_EGRESS_COUNTER_TABLE", 1, CORE_24_INDEX, &DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_24, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_24_INDEX, &GSU0_UPDATE_FIFO_TASK_DESCRIPTOR_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU1_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_24_INDEX, &GSU1_UPDATE_FIFO_TASK_DESCRIPTOR_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU2_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_24_INDEX, &GSU2_UPDATE_FIFO_TASK_DESCRIPTOR_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU3_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_24_INDEX, &GSU3_UPDATE_FIFO_TASK_DESCRIPTOR_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU4_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_24_INDEX, &GSU4_UPDATE_FIFO_TASK_DESCRIPTOR_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_24_INDEX, &GSU0_TRANSMIT_TASK_DESCRIPTOR_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_FIFO_COUNT_EMU_DBG_MEM", 1, CORE_24_INDEX, &UPDATE_FIFO_COUNT_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_RL_COUNT_EMU_DBG_MEM", 1, CORE_24_INDEX, &UPDATE_RL_COUNT_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU1_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_24_INDEX, &GSU1_TRANSMIT_TASK_DESCRIPTOR_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_24_INDEX, &TASK_IDX_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DS_TM_FIRST_QUEUE_MAPPING", 1, CORE_24_INDEX, &DS_TM_FIRST_QUEUE_MAPPING_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_24_INDEX, &CORE_ID_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_24_INDEX, &PRINTR_CNTR_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU2_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_24_INDEX, &GSU2_TRANSMIT_TASK_DESCRIPTOR_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_24_INDEX, &CORE_IDX_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_24_INDEX, &DEBUG_PRINT_CORE_LOCK_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_24_INDEX, &SRAM_DUMMY_STORE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BACKUP_BBH_INGRESS_COUNTERS_TABLE", 1, CORE_24_INDEX, &BACKUP_BBH_INGRESS_COUNTERS_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BACKUP_BBH_EGRESS_COUNTERS_TABLE", 1, CORE_24_INDEX, &BACKUP_BBH_EGRESS_COUNTERS_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU3_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_24_INDEX, &GSU3_TRANSMIT_TASK_DESCRIPTOR_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU4_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_24_INDEX, &GSU4_TRANSMIT_TASK_DESCRIPTOR_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_24_INDEX, &FW_ERROR_VECTOR_TABLE_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU0_PD_EMU_DBG_MEM_24, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU1_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU1_PD_EMU_DBG_MEM_24, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU2_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU2_PD_EMU_DBG_MEM_24, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU3_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU3_PD_EMU_DBG_MEM_24, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU4_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU4_PD_EMU_DBG_MEM_24, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_TOTAL_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU0_TOTAL_PD_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_OFFSET_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU0_OFFSET_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU1_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU1_WAKEUP_COUNTS_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU1_TOTAL_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU1_TOTAL_PD_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU1_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU1_LAST_NUM_PD_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU1_OFFSET_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU1_OFFSET_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU2_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU2_WAKEUP_COUNTS_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU2_TOTAL_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU2_TOTAL_PD_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU2_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU2_LAST_NUM_PD_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU2_OFFSET_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU2_OFFSET_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU3_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU3_WAKEUP_COUNTS_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU3_TOTAL_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU3_TOTAL_PD_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU3_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU3_LAST_NUM_PD_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU3_OFFSET_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU3_OFFSET_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU4_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU4_WAKEUP_COUNTS_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU4_TOTAL_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU4_TOTAL_PD_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU4_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU4_LAST_NUM_PD_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU4_OFFSET_EMU_DBG_MEM", 1, CORE_24_INDEX, &TX_GSU4_OFFSET_EMU_DBG_MEM_24, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_FIFO_GSU0_STACK", 1, CORE_25_INDEX, &UPDATE_FIFO_GSU0_STACK_25, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_RL_UPDATE_RESPONSE", 1, CORE_25_INDEX, &GSU0_RL_UPDATE_RESPONSE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DRIVER_SERVICE_TASK_DESCRIPTOR", 1, CORE_25_INDEX, &DRIVER_SERVICE_TASK_DESCRIPTOR_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "AQM_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_25_INDEX, &AQM_PROBABILITY_CALC_DESCRIPTOR_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FLUSH_STATUS_BB_MSG", 1, CORE_25_INDEX, &FLUSH_STATUS_BB_MSG_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_25_INDEX, &GSU0_AQM_UPDATE_STATUS_RESPONSE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "NULL_BUFFER", 1, CORE_25_INDEX, &NULL_BUFFER_25, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "US_TM_TM_FLOW_CNTR_TABLE", 1, CORE_25_INDEX, &US_TM_TM_FLOW_CNTR_TABLE_25, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "REPORTING_QUEUE_ACCUMULATED_TABLE", 1, CORE_25_INDEX, &REPORTING_QUEUE_ACCUMULATED_TABLE_25, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_AQM_STATS_TABLE", 1, CORE_25_INDEX, &GSU0_AQM_STATS_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CHANNEL_STASH_LEFTOVER_TABLE", 1, CORE_25_INDEX, &CHANNEL_STASH_LEFTOVER_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DISPATCHER_CREDIT_TABLE", 1, CORE_25_INDEX, &DISPATCHER_CREDIT_TABLE_25, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "GHOST_REPORTING_GLOBAL_CFG", 1, CORE_25_INDEX, &GHOST_REPORTING_GLOBAL_CFG_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_RL_STACK", 1, CORE_25_INDEX, &UPDATE_RL_STACK_25, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_STACK", 1, CORE_25_INDEX, &TX_GSU0_STACK_25, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "AQM_QUEUE_TABLE", 1, CORE_25_INDEX, &AQM_QUEUE_TABLE_25, 160, 1, 1 },
#endif
#if defined BCM6885
	{ "DRIVER_SERVICE_TABLE", 1, CORE_25_INDEX, &DRIVER_SERVICE_TABLE_25, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "AQM_QUEUE_CFG_TABLE", 1, CORE_25_INDEX, &AQM_QUEUE_CFG_TABLE_25, 160, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_25_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_25, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_AQM_STACK", 1, CORE_25_INDEX, &UPDATE_AQM_STACK_25, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "AGG_PLEN_BACKLOG_PTR", 1, CORE_25_INDEX, &AGG_PLEN_BACKLOG_PTR_25, 160, 1, 1 },
#endif
#if defined BCM6885
	{ "LLID_QUEUE_TABLE", 1, CORE_25_INDEX, &LLID_QUEUE_TABLE_25, 160, 1, 1 },
#endif
#if defined BCM6885
	{ "REPORTING_STACK", 1, CORE_25_INDEX, &REPORTING_STACK_25, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "DRIVER_SERVICE_STACK", 1, CORE_25_INDEX, &DRIVER_SERVICE_STACK_25, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "REPORTING_QUEUE_COUNTER_TABLE", 1, CORE_25_INDEX, &REPORTING_QUEUE_COUNTER_TABLE_25, 132, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_25_INDEX, &SYSTEM_CONFIGURATION_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_25_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_25_INDEX, &MUTEX_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "RL_UPDATE_TASK_DESCRIPTOR", 1, CORE_25_INDEX, &RL_UPDATE_TASK_DESCRIPTOR_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE", 1, CORE_25_INDEX, &US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE", 1, CORE_25_INDEX, &US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_25, 33, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_25_INDEX, &IS_QEMU_MODE_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PON_TM_TX_TRUNCATE_MIRRORING_TABLE", 1, CORE_25_INDEX, &PON_TM_TX_TRUNCATE_MIRRORING_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_25_INDEX, &EPSRAM_BASE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_25_INDEX, &GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_25_INDEX, &DEBUG_PRINT_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_FPM_BUFMNG_RELEASE_STACK", 1, CORE_25_INDEX, &CPU_FPM_BUFMNG_RELEASE_STACK_25, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "AGG_PLEN_BACKLOG", 1, CORE_25_INDEX, &AGG_PLEN_BACKLOG_25, 160, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_RING_BUFMGT_CNT_TABLE", 1, CORE_25_INDEX, &FPM_RING_BUFMGT_CNT_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "US_TM_SCHRNR_PTR_UPDATE", 1, CORE_25_INDEX, &US_TM_SCHRNR_PTR_UPDATE_25, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_25_INDEX, &GSU0_TRANSMIT_TASK_STATUS_BB_MSG_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_25_INDEX, &GSU0_UPDATE_FIFO_TASK_DESCRIPTOR_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_25_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_FIFO_COUNT_EMU_DBG_MEM", 1, CORE_25_INDEX, &UPDATE_FIFO_COUNT_EMU_DBG_MEM_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_25_INDEX, &FPM_GLOBAL_CFG_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_RL_COUNT_EMU_DBG_MEM", 1, CORE_25_INDEX, &UPDATE_RL_COUNT_EMU_DBG_MEM_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "US_TM_TRANSMIT_MIRROR_PORT_INFO", 1, CORE_25_INDEX, &US_TM_TRANSMIT_MIRROR_PORT_INFO_25, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GHOST_REPORTING_QUEUE_STATUS_BIT_VECTOR_TABLE", 1, CORE_25_INDEX, &GHOST_REPORTING_QUEUE_STATUS_BIT_VECTOR_TABLE_25, 5, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_25_INDEX, &TASK_IDX_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "US_TM_BBH_TX_WAN_0_FIFO_BYTES_USED", 1, CORE_25_INDEX, &US_TM_BBH_TX_WAN_0_FIFO_BYTES_USED_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "US_TM_WAN_0_BB_DESTINATION_TABLE", 1, CORE_25_INDEX, &US_TM_WAN_0_BB_DESTINATION_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PON_TM_VPORT_TO_RL_OVERHEAD_TABLE", 1, CORE_25_INDEX, &PON_TM_VPORT_TO_RL_OVERHEAD_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_25_INDEX, &CORE_ID_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "REPORTING_QUEUE_DESCRIPTOR_TABLE", 1, CORE_25_INDEX, &REPORTING_QUEUE_DESCRIPTOR_TABLE_25, 132, 1, 1 },
#endif
#if defined BCM6885
	{ "US_TM_MIRRNR_PTR_UPDATE_64", 1, CORE_25_INDEX, &US_TM_MIRRNR_PTR_UPDATE_64_25, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_25_INDEX, &GSU0_TRANSMIT_TASK_DESCRIPTOR_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MAC_TYPE", 1, CORE_25_INDEX, &MAC_TYPE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "US_TM_FIRST_QUEUE_MAPPING", 1, CORE_25_INDEX, &US_TM_FIRST_QUEUE_MAPPING_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_25_INDEX, &PRINTR_CNTR_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_25_INDEX, &CORE_IDX_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BBH_TX_US_WAN_0_FIFO_BYTES_THRESHOLD", 1, CORE_25_INDEX, &BBH_TX_US_WAN_0_FIFO_BYTES_THRESHOLD_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "QUEUE_TO_REPORT_BIT_VECTOR", 1, CORE_25_INDEX, &QUEUE_TO_REPORT_BIT_VECTOR_25, 5, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_25_INDEX, &DEBUG_PRINT_CORE_LOCK_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_25_INDEX, &SRAM_DUMMY_STORE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "WAN_0_BBH_TX_FIFO_SIZE", 1, CORE_25_INDEX, &WAN_0_BBH_TX_FIFO_SIZE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU_SETTING_TABLE", 1, CORE_25_INDEX, &GSU_SETTING_TABLE_25, 5, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_25_INDEX, &FW_ERROR_VECTOR_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_PD_EMU_DBG_MEM", 1, CORE_25_INDEX, &TX_GSU0_PD_EMU_DBG_MEM_25, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_WAN_TOTAL_PD_EMU_DBG_MEM", 1, CORE_25_INDEX, &TX_WAN_TOTAL_PD_EMU_DBG_MEM_25, 40, 1, 1 },
#endif
#if defined BCM6885
	{ "BBMSG_COUNT_PER_CHAN_EMU_DBG_MEM", 1, CORE_25_INDEX, &BBMSG_COUNT_PER_CHAN_EMU_DBG_MEM_25, 40, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_PD", 1, CORE_25_INDEX, &GSU0_TRANSMIT_PD_25, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "US_TM_TX_OCTETS_COUNTERS_TABLE", 1, CORE_25_INDEX, &US_TM_TX_OCTETS_COUNTERS_TABLE_25, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "REPORTING_COUNTER_TABLE", 1, CORE_25_INDEX, &REPORTING_COUNTER_TABLE_25, 40, 1, 1 },
#endif
#if defined BCM6885
	{ "US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE", 1, CORE_25_INDEX, &US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_25_INDEX, &SHARED_DEBUG_BUFFER_25, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_UPDATE_FIFO_TABLE", 1, CORE_25_INDEX, &GSU0_UPDATE_FIFO_TABLE_25, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "US_TM_CPU_TX_ABS_COUNTERS", 1, CORE_25_INDEX, &US_TM_CPU_TX_ABS_COUNTERS_25, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_25_INDEX, &TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_TOTAL_PD_EMU_DBG_MEM", 1, CORE_25_INDEX, &TX_GSU0_TOTAL_PD_EMU_DBG_MEM_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_25_INDEX, &TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_OFFSET_EMU_DBG_MEM", 1, CORE_25_INDEX, &TX_GSU0_OFFSET_EMU_DBG_MEM_25, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_FIFO_GSU0_STACK", 1, CORE_26_INDEX, &UPDATE_FIFO_GSU0_STACK_26, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_RL_UPDATE_RESPONSE", 1, CORE_26_INDEX, &GSU0_RL_UPDATE_RESPONSE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "COMMON_REPROC_TRANSMIT_PD", 1, CORE_26_INDEX, &COMMON_REPROC_TRANSMIT_PD_26, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_26_INDEX, &GSU0_AQM_UPDATE_STATUS_RESPONSE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "AQM_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_26_INDEX, &AQM_PROBABILITY_CALC_DESCRIPTOR_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_STACK", 1, CORE_26_INDEX, &TX_GSU0_STACK_26, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RING_INTERRUPT_COUNTER_TABLE", 1, CORE_26_INDEX, &CPU_RING_INTERRUPT_COUNTER_TABLE_26, 24, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_REPROC0_STACK", 1, CORE_26_INDEX, &TX_REPROC0_STACK_26, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_TX_COALESCE_BUFFER", 1, CORE_26_INDEX, &DHD_TX_COALESCE_BUFFER_26, 384, 1, 1 },
#endif
#if defined BCM6885
	{ "DRIVER_SERVICE_TABLE", 1, CORE_26_INDEX, &DRIVER_SERVICE_TABLE_26, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_SCRATCHPAD", 1, CORE_26_INDEX, &CPU_RX_SCRATCHPAD_26, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FLOW_RING_CACHE_CTX_TABLE", 1, CORE_26_INDEX, &DHD_FLOW_RING_CACHE_CTX_TABLE_26, 48, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_L2_HEADER", 1, CORE_26_INDEX, &DHD_L2_HEADER_26, 192, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_REPROC1_STACK", 1, CORE_26_INDEX, &TX_REPROC1_STACK_26, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_POST_COMMON_RADIO_DATA", 1, CORE_26_INDEX, &DHD_POST_COMMON_RADIO_DATA_26, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_STACK", 1, CORE_26_INDEX, &CPU_RX_STACK_26, 176, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_AUX_INT_SCRATCHPAD", 1, CORE_26_INDEX, &CPU_RX_AUX_INT_SCRATCHPAD_26, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_RL_STACK", 1, CORE_26_INDEX, &UPDATE_RL_STACK_26, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_AUX_INFO_CACHE_TABLE", 1, CORE_26_INDEX, &DHD_AUX_INFO_CACHE_TABLE_26, 48, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_AQM_STATS_TABLE", 1, CORE_26_INDEX, &GSU0_AQM_STATS_TABLE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DRIVER_SERVICE_TASK_DESCRIPTOR", 1, CORE_26_INDEX, &DRIVER_SERVICE_TASK_DESCRIPTOR_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_LOCAL_SCRATCH", 1, CORE_26_INDEX, &CPU_RX_LOCAL_SCRATCH_26, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_AQM_STACK", 1, CORE_26_INDEX, &UPDATE_AQM_STACK_26, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RXQ_SCRATCH_TABLE", 1, CORE_26_INDEX, &CPU_RXQ_SCRATCH_TABLE_26, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "AQM_QUEUE_TABLE", 1, CORE_26_INDEX, &AQM_QUEUE_TABLE_26, 160, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_CSO_STACK", 1, CORE_26_INDEX, &CPU_RX_CSO_STACK_26, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_TX_POST_0_STACK", 1, CORE_26_INDEX, &DHD_TX_POST_0_STACK_26, 176, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_CPU_INT_ID", 1, CORE_26_INDEX, &DHD_CPU_INT_ID_26, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "DRIVER_SERVICE_STACK", 1, CORE_26_INDEX, &DRIVER_SERVICE_STACK_26, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_26_INDEX, &SHARED_DEBUG_BUFFER_26, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_TX_POST_PD_FIFO_TABLE", 1, CORE_26_INDEX, &DHD_TX_POST_PD_FIFO_TABLE_26, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_PD_EMU_DBG_MEM", 1, CORE_26_INDEX, &TX_GSU0_PD_EMU_DBG_MEM_26, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_TX_POST_1_STACK", 1, CORE_26_INDEX, &DHD_TX_POST_1_STACK_26, 176, 1, 1 },
#endif
#if defined BCM6885
	{ "TC_TO_CPU_RXQ", 1, CORE_26_INDEX, &TC_TO_CPU_RXQ_26, 80, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_DOORBELL_TX_POST_VALUE", 1, CORE_26_INDEX, &DHD_DOORBELL_TX_POST_VALUE_26, 68, 1, 1 },
#endif
#if defined BCM6885
	{ "EXC_TC_TO_CPU_RXQ", 1, CORE_26_INDEX, &EXC_TC_TO_CPU_RXQ_26, 80, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_26_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_26, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_TIMER", 1, CORE_26_INDEX, &GENERAL_TIMER_26, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_CSO_NOGSU_PD_FIFO_TABLE", 1, CORE_26_INDEX, &CPU_RX_CSO_NOGSU_PD_FIFO_TABLE_26, 24, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU_SETTING_TABLE", 1, CORE_26_INDEX, &GSU_SETTING_TABLE_26, 5, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_MIRRORING_DISPATCHER_CREDIT_TABLE", 1, CORE_26_INDEX, &DHD_MIRRORING_DISPATCHER_CREDIT_TABLE_26, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_26_INDEX, &DHD_RADIO_CFG_26, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_XPM_PD_FIFO_TABLE", 1, CORE_26_INDEX, &CPU_RX_XPM_PD_FIFO_TABLE_26, 12, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_DESCRIPTOR_TABLE", 1, CORE_26_INDEX, &BUFMNG_DESCRIPTOR_TABLE_26, 20, 1, 1 },
#endif
#if defined BCM6885
	{ "FLUSH_STATUS_BB_MSG", 1, CORE_26_INDEX, &FLUSH_STATUS_BB_MSG_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_CSO_DISPATCHER_CREDIT_TABLE", 1, CORE_26_INDEX, &CPU_RX_CSO_DISPATCHER_CREDIT_TABLE_26, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_26_INDEX, &MUTEX_TABLE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_TX_POST_2_STACK", 1, CORE_26_INDEX, &DHD_TX_POST_2_STACK_26, 176, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_REASON_TO_TC", 1, CORE_26_INDEX, &CPU_REASON_TO_TC_26, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_26_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_26_INDEX, &EPSRAM_BASE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "AQM_QUEUE_CFG_TABLE", 1, CORE_26_INDEX, &AQM_QUEUE_CFG_TABLE_26, 160, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_TIMER_STACK", 1, CORE_26_INDEX, &DHD_TIMER_STACK_26, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RXQ_DATA_BUF_TYPE_TABLE", 1, CORE_26_INDEX, &CPU_RXQ_DATA_BUF_TYPE_TABLE_26, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_TX_POST_UPDATE_FIFO_STACK", 1, CORE_26_INDEX, &DHD_TX_POST_UPDATE_FIFO_STACK_26, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_TX_POST_UPDATE_FIFO_TABLE", 1, CORE_26_INDEX, &DHD_TX_POST_UPDATE_FIFO_TABLE_26, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_TIMER_STACK", 1, CORE_26_INDEX, &GENERAL_TIMER_STACK_26, 72, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_INTERRUPT_ID_DDR_ADDR", 1, CORE_26_INDEX, &CPU_RX_INTERRUPT_ID_DDR_ADDR_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_INTERRUPT_COALESCING_TABLE", 1, CORE_26_INDEX, &CPU_INTERRUPT_COALESCING_TABLE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "RL_UPDATE_TASK_DESCRIPTOR", 1, CORE_26_INDEX, &RL_UPDATE_TASK_DESCRIPTOR_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_26_INDEX, &SYSTEM_CONFIGURATION_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_XPM_UPDATE_FIFO_TABLE", 1, CORE_26_INDEX, &CPU_RX_XPM_UPDATE_FIFO_TABLE_26, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_HW_CFG", 1, CORE_26_INDEX, &DHD_HW_CFG_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_26_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR", 1, CORE_26_INDEX, &DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_26_INDEX, &TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_TOTAL_PD_EMU_DBG_MEM", 1, CORE_26_INDEX, &TX_GSU0_TOTAL_PD_EMU_DBG_MEM_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_26_INDEX, &TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_OFFSET_EMU_DBG_MEM", 1, CORE_26_INDEX, &TX_GSU0_OFFSET_EMU_DBG_MEM_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_26_INDEX, &DEBUG_PRINT_TABLE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "VPORT_TO_CPU_OBJ", 1, CORE_26_INDEX, &VPORT_TO_CPU_OBJ_26, 31, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_26_INDEX, &IS_QEMU_MODE_TABLE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_CSO_COUNTERS_TABLE", 1, CORE_26_INDEX, &CPU_RX_CSO_COUNTERS_TABLE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_FIFO_COUNT_EMU_DBG_MEM", 1, CORE_26_INDEX, &UPDATE_FIFO_COUNT_EMU_DBG_MEM_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_CSO_PD_FIFO_TABLE", 1, CORE_26_INDEX, &CPU_RX_CSO_PD_FIFO_TABLE_26, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_PD", 1, CORE_26_INDEX, &GSU0_TRANSMIT_PD_26, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FLOW_RING_CACHE_LKP_TABLE", 1, CORE_26_INDEX, &DHD_FLOW_RING_CACHE_LKP_TABLE_26, 48, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_26_INDEX, &FPM_GLOBAL_CFG_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_RL_COUNT_EMU_DBG_MEM", 1, CORE_26_INDEX, &UPDATE_RL_COUNT_EMU_DBG_MEM_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE", 1, CORE_26_INDEX, &DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_26, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GDX_PARAMS_TABLE", 1, CORE_26_INDEX, &GDX_PARAMS_TABLE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "RNR_WR_TEST_FROM", 1, CORE_26_INDEX, &RNR_WR_TEST_FROM_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_26_INDEX, &GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "REPROC0_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_26_INDEX, &REPROC0_TRANSMIT_TASK_WAKE_UP_BB_MSG_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "REPROC1_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_26_INDEX, &REPROC1_TRANSMIT_TASK_WAKE_UP_BB_MSG_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_1_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_26_INDEX, &CSO_1_TRANSMIT_TASK_WAKE_UP_BB_MSG_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_26_INDEX, &GSU0_TRANSMIT_TASK_STATUS_BB_MSG_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_26_INDEX, &GSU0_UPDATE_FIFO_TASK_DESCRIPTOR_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_UPDATE_FIFO_TABLE", 1, CORE_26_INDEX, &GSU0_UPDATE_FIFO_TABLE_26, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE", 1, CORE_26_INDEX, &DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_26, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_26_INDEX, &GSU0_TRANSMIT_TASK_DESCRIPTOR_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "RNR_WR_TEST_ADDR", 1, CORE_26_INDEX, &RNR_WR_TEST_ADDR_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_MIRRORING_MINIFPM_PARAMS", 1, CORE_26_INDEX, &DHD_MIRRORING_MINIFPM_PARAMS_26, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "RNR_WR_TEST_TO", 1, CORE_26_INDEX, &RNR_WR_TEST_TO_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_INTERRUPT_SCRATCH", 1, CORE_26_INDEX, &CPU_RX_INTERRUPT_SCRATCH_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_26_INDEX, &FW_ERROR_VECTOR_TABLE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SPDSVC_WLAN_TXPOST_PARAMS_TABLE", 1, CORE_26_INDEX, &SPDSVC_WLAN_TXPOST_PARAMS_TABLE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_TIMER_ACTION_VEC", 1, CORE_26_INDEX, &GENERAL_TIMER_ACTION_VEC_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_26_INDEX, &TASK_IDX_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_26_INDEX, &CORE_ID_TABLE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_26_INDEX, &PRINTR_CNTR_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CSO_DISABLE", 1, CORE_26_INDEX, &CSO_DISABLE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "RNR_WR_TEST_START", 1, CORE_26_INDEX, &RNR_WR_TEST_START_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "REPROC0_TRANSMIT_NOGSU_TASK_DESCRIPTOR", 1, CORE_26_INDEX, &REPROC0_TRANSMIT_NOGSU_TASK_DESCRIPTOR_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_26_INDEX, &CORE_IDX_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_26_INDEX, &DEBUG_PRINT_CORE_LOCK_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_26_INDEX, &SRAM_DUMMY_STORE_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "REPROC0_UPDATE_FIFO_TABLE", 1, CORE_26_INDEX, &REPROC0_UPDATE_FIFO_TABLE_26, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "REPROC1_TRANSMIT_NOGSU_TASK_DESCRIPTOR", 1, CORE_26_INDEX, &REPROC1_TRANSMIT_NOGSU_TASK_DESCRIPTOR_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_TELEMETRY_BUFFER_LOCATION", 1, CORE_26_INDEX, &CPU_RX_TELEMETRY_BUFFER_LOCATION_26, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "REPROC1_UPDATE_FIFO_TABLE", 1, CORE_26_INDEX, &REPROC1_UPDATE_FIFO_TABLE_26, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RING_DESCRIPTORS_TABLE", 1, CORE_26_INDEX, &CPU_RING_DESCRIPTORS_TABLE_26, 30, 1, 1 },
#endif
#if defined BCM6885
	{ "CPU_RX_CSO_UPDATE_FIFO_TABLE", 1, CORE_26_INDEX, &CPU_RX_CSO_UPDATE_FIFO_TABLE_26, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "REPROC0_NOGSU_PD_FIFO_TABLE", 1, CORE_26_INDEX, &REPROC0_NOGSU_PD_FIFO_TABLE_26, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "REPROC1_NOGSU_PD_FIFO_TABLE", 1, CORE_26_INDEX, &REPROC1_NOGSU_PD_FIFO_TABLE_26, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_FIFO_GSU0_STACK", 1, CORE_27_INDEX, &UPDATE_FIFO_GSU0_STACK_27, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_RL_UPDATE_RESPONSE", 1, CORE_27_INDEX, &GSU0_RL_UPDATE_RESPONSE_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DRIVER_SERVICE_TASK_DESCRIPTOR", 1, CORE_27_INDEX, &DRIVER_SERVICE_TASK_DESCRIPTOR_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "AQM_PROBABILITY_CALC_DESCRIPTOR", 1, CORE_27_INDEX, &AQM_PROBABILITY_CALC_DESCRIPTOR_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FLUSH_STATUS_BB_MSG", 1, CORE_27_INDEX, &FLUSH_STATUS_BB_MSG_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_AQM_UPDATE_STATUS_RESPONSE", 1, CORE_27_INDEX, &GSU0_AQM_UPDATE_STATUS_RESPONSE_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PD_FIFO", 1, CORE_27_INDEX, &MIRRNR_PD_FIFO_27, 512, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT0_UPDATE_MIRROR_WAKE_UP_BB_MSG", 1, CORE_27_INDEX, &MIRRNR_PORT0_UPDATE_MIRROR_WAKE_UP_BB_MSG_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_STACK", 1, CORE_27_INDEX, &TX_GSU0_STACK_27, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "TRANSMIT_MIRROR_DESCRIPTOR", 1, CORE_27_INDEX, &TRANSMIT_MIRROR_DESCRIPTOR_27, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_AQM_STATS_TABLE", 1, CORE_27_INDEX, &GSU0_AQM_STATS_TABLE_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SYSTEM_CONFIGURATION", 1, CORE_27_INDEX, &SYSTEM_CONFIGURATION_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT1_UPDATE_MIRROR_WAKE_UP_BB_MSG", 1, CORE_27_INDEX, &MIRRNR_PORT1_UPDATE_MIRROR_WAKE_UP_BB_MSG_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_RL_STACK", 1, CORE_27_INDEX, &UPDATE_RL_STACK_27, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_MIRROR_PORT0_STACK", 1, CORE_27_INDEX, &UPDATE_MIRROR_PORT0_STACK_27, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "AQM_QUEUE_TABLE", 1, CORE_27_INDEX, &AQM_QUEUE_TABLE_27, 160, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_MIRROR_PORT1_STACK", 1, CORE_27_INDEX, &UPDATE_MIRROR_PORT1_STACK_27, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_SQ_TASK_DESCRIPTOR", 1, CORE_27_INDEX, &GSU0_TRANSMIT_SQ_TASK_DESCRIPTOR_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MUTEX_TABLE", 1, CORE_27_INDEX, &MUTEX_TABLE_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG", 1, CORE_27_INDEX, &GSU0_TRANSMIT_TASK_WAKE_UP_BB_MSG_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT0_UPDATE_MIRROR_DESCRIPTOR", 1, CORE_27_INDEX, &MIRRNR_PORT0_UPDATE_MIRROR_DESCRIPTOR_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "SQ_TM_PD_FIFO_TABLE", 1, CORE_27_INDEX, &SQ_TM_PD_FIFO_TABLE_27, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "SHARED_DEBUG_BUFFER", 1, CORE_27_INDEX, &SHARED_DEBUG_BUFFER_27, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "AQM_QUEUE_CFG_TABLE", 1, CORE_27_INDEX, &AQM_QUEUE_CFG_TABLE_27, 160, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT1_UPDATE_MIRROR_DESCRIPTOR", 1, CORE_27_INDEX, &MIRRNR_PORT1_UPDATE_MIRROR_DESCRIPTOR_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_AQM_STACK", 1, CORE_27_INDEX, &UPDATE_AQM_STACK_27, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_PD_EMU_DBG_MEM", 1, CORE_27_INDEX, &TX_GSU0_PD_EMU_DBG_MEM_27, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SQ_LOCAL_QUEUE_EMU_DBG_MEM", 1, CORE_27_INDEX, &SQ_LOCAL_QUEUE_EMU_DBG_MEM_27, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRROR_STACK", 1, CORE_27_INDEX, &TX_MIRROR_STACK_27, 144, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT2_UPDATE_MIRROR_WAKE_UP_BB_MSG", 1, CORE_27_INDEX, &MIRRNR_PORT2_UPDATE_MIRROR_WAKE_UP_BB_MSG_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT2_UPDATE_MIRROR_DESCRIPTOR", 1, CORE_27_INDEX, &MIRRNR_PORT2_UPDATE_MIRROR_DESCRIPTOR_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "DRIVER_SERVICE_STACK", 1, CORE_27_INDEX, &DRIVER_SERVICE_STACK_27, 64, 1, 1 },
#endif
#if defined BCM6885
	{ "COMMON_MIRROR_DESCRIPTOR", 1, CORE_27_INDEX, &COMMON_MIRROR_DESCRIPTOR_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_TASK_STATUS_BB_MSG", 1, CORE_27_INDEX, &GSU0_TRANSMIT_TASK_STATUS_BB_MSG_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT3_UPDATE_MIRROR_WAKE_UP_BB_MSG", 1, CORE_27_INDEX, &MIRRNR_PORT3_UPDATE_MIRROR_WAKE_UP_BB_MSG_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT3_UPDATE_MIRROR_DESCRIPTOR", 1, CORE_27_INDEX, &MIRRNR_PORT3_UPDATE_MIRROR_DESCRIPTOR_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT4_UPDATE_MIRROR_DESCRIPTOR", 1, CORE_27_INDEX, &MIRRNR_PORT4_UPDATE_MIRROR_DESCRIPTOR_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT5_UPDATE_MIRROR_DESCRIPTOR", 1, CORE_27_INDEX, &MIRRNR_PORT5_UPDATE_MIRROR_DESCRIPTOR_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_MIRROR_PORT2_STACK", 1, CORE_27_INDEX, &UPDATE_MIRROR_PORT2_STACK_27, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_MIRROR_PORT3_STACK", 1, CORE_27_INDEX, &UPDATE_MIRROR_PORT3_STACK_27, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_MIRROR_PORT4_STACK", 1, CORE_27_INDEX, &UPDATE_MIRROR_PORT4_STACK_27, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_MIRROR_PORT5_STACK", 1, CORE_27_INDEX, &UPDATE_MIRROR_PORT5_STACK_27, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_MIRROR_PORT6_STACK", 1, CORE_27_INDEX, &UPDATE_MIRROR_PORT6_STACK_27, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_MIRROR_PORT7_STACK", 1, CORE_27_INDEX, &UPDATE_MIRROR_PORT7_STACK_27, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "DRIVER_SERVICE_TABLE", 1, CORE_27_INDEX, &DRIVER_SERVICE_TABLE_27, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_COPY_SCRATCH_TABLE", 1, CORE_27_INDEX, &MIRRNR_COPY_SCRATCH_TABLE_27, 128, 1, 1 },
#endif
#if defined BCM6885
	{ "SQ_QSET_INDEX_TABLE", 1, CORE_27_INDEX, &SQ_QSET_INDEX_TABLE_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT4_UPDATE_MIRROR_WAKE_UP_BB_MSG", 1, CORE_27_INDEX, &MIRRNR_PORT4_UPDATE_MIRROR_WAKE_UP_BB_MSG_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT6_UPDATE_MIRROR_DESCRIPTOR", 1, CORE_27_INDEX, &MIRRNR_PORT6_UPDATE_MIRROR_DESCRIPTOR_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU_SETTING_TABLE", 1, CORE_27_INDEX, &GSU_SETTING_TABLE_27, 5, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT5_UPDATE_MIRROR_WAKE_UP_BB_MSG", 1, CORE_27_INDEX, &MIRRNR_PORT5_UPDATE_MIRROR_WAKE_UP_BB_MSG_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT7_UPDATE_MIRROR_DESCRIPTOR", 1, CORE_27_INDEX, &MIRRNR_PORT7_UPDATE_MIRROR_DESCRIPTOR_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_UPDATE_FIFO_TABLE", 1, CORE_27_INDEX, &GSU0_UPDATE_FIFO_TABLE_27, 8, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_POOL_NUMBER_MAPPING_TABLE", 1, CORE_27_INDEX, &FPM_POOL_NUMBER_MAPPING_TABLE_27, 32, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM", 1, CORE_27_INDEX, &TX_GSU0_WAKEUP_COUNTS_EMU_DBG_MEM_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_TOTAL_PD_EMU_DBG_MEM", 1, CORE_27_INDEX, &TX_GSU0_TOTAL_PD_EMU_DBG_MEM_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM", 1, CORE_27_INDEX, &TX_GSU0_LAST_NUM_PD_EMU_DBG_MEM_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_GSU0_OFFSET_EMU_DBG_MEM", 1, CORE_27_INDEX, &TX_GSU0_OFFSET_EMU_DBG_MEM_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TRANSMIT_TASK_QUEUE_ID_BB_MSG", 1, CORE_27_INDEX, &TRANSMIT_TASK_QUEUE_ID_BB_MSG_27, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_PD", 1, CORE_27_INDEX, &GSU0_TRANSMIT_PD_27, 16, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT6_UPDATE_MIRROR_WAKE_UP_BB_MSG", 1, CORE_27_INDEX, &MIRRNR_PORT6_UPDATE_MIRROR_WAKE_UP_BB_MSG_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "SQ_TM_BUFMNG_STATUS_TABLE", 1, CORE_27_INDEX, &SQ_TM_BUFMNG_STATUS_TABLE_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_RADIO_CFG", 1, CORE_27_INDEX, &DHD_RADIO_CFG_27, 4, 1, 1 },
#endif
#if defined BCM6885
	{ "RL_UPDATE_TASK_DESCRIPTOR", 1, CORE_27_INDEX, &RL_UPDATE_TASK_DESCRIPTOR_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_UPDATE_FIFO_TASK_DESCRIPTOR", 1, CORE_27_INDEX, &GSU0_UPDATE_FIFO_TASK_DESCRIPTOR_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT7_UPDATE_MIRROR_WAKE_UP_BB_MSG", 1, CORE_27_INDEX, &MIRRNR_PORT7_UPDATE_MIRROR_WAKE_UP_BB_MSG_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "SQ_TM_DISPATCHER_CREDIT_TABLE", 1, CORE_27_INDEX, &SQ_TM_DISPATCHER_CREDIT_TABLE_27, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "EPSRAM_BASE", 1, CORE_27_INDEX, &EPSRAM_BASE_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FPM_GLOBAL_CFG", 1, CORE_27_INDEX, &FPM_GLOBAL_CFG_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_HOST_CNT_DISABLE_TABLE", 1, CORE_27_INDEX, &BUFMNG_HOST_CNT_DISABLE_TABLE_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "TX_MIRROR_DISPATCHER_CREDIT_TABLE", 1, CORE_27_INDEX, &TX_MIRROR_DISPATCHER_CREDIT_TABLE_27, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_FIFO_COUNT_EMU_DBG_MEM", 1, CORE_27_INDEX, &UPDATE_FIFO_COUNT_EMU_DBG_MEM_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GENERAL_QUEUE_DYNAMIC_MNG_TABLE", 1, CORE_27_INDEX, &GENERAL_QUEUE_DYNAMIC_MNG_TABLE_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "UPDATE_RL_COUNT_EMU_DBG_MEM", 1, CORE_27_INDEX, &UPDATE_RL_COUNT_EMU_DBG_MEM_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DHD_FPM_THRESHOLDS", 1, CORE_27_INDEX, &DHD_FPM_THRESHOLDS_27, 3, 1, 1 },
#endif
#if defined BCM6885
	{ "TASK_IDX", 1, CORE_27_INDEX, &TASK_IDX_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "BUFMNG_REPLY", 1, CORE_27_INDEX, &BUFMNG_REPLY_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT0_SCHRNR_PTR_UPDATE", 1, CORE_27_INDEX, &MIRRNR_PORT0_SCHRNR_PTR_UPDATE_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT1_SCHRNR_PTR_UPDATE", 1, CORE_27_INDEX, &MIRRNR_PORT1_SCHRNR_PTR_UPDATE_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT2_SCHRNR_PTR_UPDATE", 1, CORE_27_INDEX, &MIRRNR_PORT2_SCHRNR_PTR_UPDATE_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT3_SCHRNR_PTR_UPDATE", 1, CORE_27_INDEX, &MIRRNR_PORT3_SCHRNR_PTR_UPDATE_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT4_SCHRNR_PTR_UPDATE", 1, CORE_27_INDEX, &MIRRNR_PORT4_SCHRNR_PTR_UPDATE_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT5_SCHRNR_PTR_UPDATE", 1, CORE_27_INDEX, &MIRRNR_PORT5_SCHRNR_PTR_UPDATE_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT6_SCHRNR_PTR_UPDATE", 1, CORE_27_INDEX, &MIRRNR_PORT6_SCHRNR_PTR_UPDATE_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PORT7_SCHRNR_PTR_UPDATE", 1, CORE_27_INDEX, &MIRRNR_PORT7_SCHRNR_PTR_UPDATE_27, 2, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_TABLE", 1, CORE_27_INDEX, &DEBUG_PRINT_TABLE_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "GSU0_TRANSMIT_TASK_DESCRIPTOR", 1, CORE_27_INDEX, &GSU0_TRANSMIT_TASK_DESCRIPTOR_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "MIRRNR_PTR_UPDATE_64", 1, CORE_27_INDEX, &MIRRNR_PTR_UPDATE_64_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "FW_ERROR_VECTOR_TABLE", 1, CORE_27_INDEX, &FW_ERROR_VECTOR_TABLE_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "IS_QEMU_MODE_TABLE", 1, CORE_27_INDEX, &IS_QEMU_MODE_TABLE_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_ID_TABLE", 1, CORE_27_INDEX, &CORE_ID_TABLE_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "PRINTR_CNTR", 1, CORE_27_INDEX, &PRINTR_CNTR_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "CORE_IDX", 1, CORE_27_INDEX, &CORE_IDX_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "DEBUG_PRINT_CORE_LOCK", 1, CORE_27_INDEX, &DEBUG_PRINT_CORE_LOCK_27, 1, 1, 1 },
#endif
#if defined BCM6885
	{ "SRAM_DUMMY_STORE", 1, CORE_27_INDEX, &SRAM_DUMMY_STORE_27, 1, 1, 1 },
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
    { "PROCESSING0_STACK", CORE_2_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_2_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_2_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_2_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_2_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_2_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_2_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_2_INDEX, 0x2000, 512},
    { "PROCESSING0_STACK", CORE_3_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_3_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_3_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_3_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_3_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_3_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_3_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_3_INDEX, 0x2000, 512},
    { "PROCESSING0_STACK", CORE_4_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_4_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_4_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_4_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_4_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_4_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_4_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_4_INDEX, 0x2000, 512},
    { "PROCESSING0_STACK", CORE_5_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_5_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_5_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_5_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_5_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_5_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_5_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_5_INDEX, 0x2000, 512},
    { "PROCESSING0_STACK", CORE_6_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_6_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_6_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_6_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_6_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_6_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_6_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_6_INDEX, 0x2000, 512},
    { "PROCESSING0_STACK", CORE_7_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_7_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_7_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_7_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_7_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_7_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_7_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_7_INDEX, 0x2000, 512},
    { "PROCESSING0_STACK", CORE_8_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_8_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_8_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_8_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_8_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_8_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_8_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_8_INDEX, 0x2000, 512},
    { "PROCESSING0_STACK", CORE_9_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_9_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_9_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_9_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_9_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_9_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_9_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_9_INDEX, 0x2000, 512},
    { "PROCESSING0_STACK", CORE_10_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_10_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_10_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_10_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_10_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_10_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_10_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_10_INDEX, 0x2000, 512},
    { "PROCESSING0_STACK", CORE_11_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_11_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_11_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_11_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_11_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_11_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_11_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_11_INDEX, 0x2000, 512},
    { "PROCESSING0_STACK", CORE_12_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_12_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_12_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_12_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_12_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_12_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_12_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_12_INDEX, 0x2000, 512},
    { "PROCESSING0_STACK", CORE_13_INDEX, 0x600, 512},
    { "PROCESSING1_STACK", CORE_13_INDEX, 0x800, 512},
    { "PROCESSING2_STACK", CORE_13_INDEX, 0xa00, 512},
    { "PROCESSING3_STACK", CORE_13_INDEX, 0xc00, 512},
    { "PROCESSING4_STACK", CORE_13_INDEX, 0xe00, 512},
    { "PROCESSING5_STACK", CORE_13_INDEX, 0x2000, 512},
    { "PROCESSING6_STACK", CORE_13_INDEX, 0x2200, 512},
    { "PROCESSING7_STACK", CORE_13_INDEX, 0x2400, 512},
    { "SPU_RESPONSE_STACK", CORE_13_INDEX, 0x2a00, 96},
    { "SPU_REQUEST_STACK", CORE_13_INDEX, 0x2b40, 64},
    { "PROCESSING0_STACK", CORE_14_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_14_INDEX, 0x600, 512},
    { "PROCESSING2_STACK", CORE_14_INDEX, 0x800, 512},
    { "PROCESSING3_STACK", CORE_14_INDEX, 0xa00, 512},
    { "PROCESSING4_STACK", CORE_14_INDEX, 0xc00, 512},
    { "PROCESSING5_STACK", CORE_14_INDEX, 0xe00, 512},
    { "PROCESSING6_STACK", CORE_14_INDEX, 0x2000, 512},
    { "PROCESSING7_STACK", CORE_14_INDEX, 0x2200, 512},
    { "DIRECT_FLOW_STACK", CORE_14_INDEX, 0x2500, 256},
    { "PROCESSING0_STACK", CORE_15_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_15_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_15_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_15_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_15_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_15_INDEX, 0xc00, 512},
    { "PROCESSING6_STACK", CORE_15_INDEX, 0xe00, 512},
    { "PROCESSING7_STACK", CORE_15_INDEX, 0x2000, 512},
    { "GENERAL_TIMER_STACK", CORE_15_INDEX, 0x2900, 72},
    { "DATA_TRACE_STACK", CORE_15_INDEX, 0x2b40, 48},
    { "PROCESSING0_STACK", CORE_16_INDEX, 0xe00, 512},
    { "SPDSVC_GEN0_STACK", CORE_16_INDEX, 0x1c80, 128},
    { "PROCESSING1_STACK", CORE_16_INDEX, 0x1e00, 512},
    { "PROCESSING2_STACK", CORE_16_INDEX, 0x2200, 512},
    { "PROCESSING3_STACK", CORE_16_INDEX, 0x2400, 512},
    { "SPDSVC_GEN1_STACK", CORE_16_INDEX, 0x2980, 128},
    { "TCPSPDTEST_UPLOAD_TIMER_STACK", CORE_16_INDEX, 0x2ac0, 64},
    { "SPDSVC_ANALYZER_STACK", CORE_16_INDEX, 0x2b00, 176},
    { "TCPSPDTEST_UPLOAD_STACK", CORE_16_INDEX, 0x2d80, 128},
    { "TCPSPDTEST_DOWNLOAD_STACK", CORE_16_INDEX, 0x2e00, 144},
    { "PROCESSING0_STACK", CORE_17_INDEX, 0x600, 512},
    { "PROCESSING1_STACK", CORE_17_INDEX, 0x800, 512},
    { "PROCESSING2_STACK", CORE_17_INDEX, 0xa00, 512},
    { "PROCESSING3_STACK", CORE_17_INDEX, 0xc00, 512},
    { "PROCESSING4_STACK", CORE_17_INDEX, 0x2000, 512},
    { "PROCESSING5_STACK", CORE_17_INDEX, 0x2200, 512},
    { "PROCESSING6_STACK", CORE_17_INDEX, 0x2400, 512},
    { "PROCESSING7_STACK", CORE_17_INDEX, 0x2600, 512},
    { "CPU_TX_FROM_ABS_STACK", CORE_17_INDEX, 0x2900, 256},
    { "CPU_TX_FPM_STACK", CORE_17_INDEX, 0x2b00, 200},
    { "CPU_TX_REPRO_STACK", CORE_17_INDEX, 0x2e00, 176},
    { "CPU_RECYCLE_STACK", CORE_17_INDEX, 0x3260, 32},
    { "GENERAL_TIMER_STACK", CORE_17_INDEX, 0x3280, 72},
    { "PROCESSING0_STACK", CORE_18_INDEX, 0x600, 512},
    { "PROCESSING1_STACK", CORE_18_INDEX, 0x800, 512},
    { "PROCESSING2_STACK", CORE_18_INDEX, 0xa00, 512},
    { "PROCESSING3_STACK", CORE_18_INDEX, 0xc00, 512},
    { "PROCESSING4_STACK", CORE_18_INDEX, 0xe00, 512},
    { "PROCESSING5_STACK", CORE_18_INDEX, 0x2000, 512},
    { "PROCESSING6_STACK", CORE_18_INDEX, 0x2200, 512},
    { "PROCESSING7_STACK", CORE_18_INDEX, 0x2400, 512},
    { "DHD_RX_COMPLETE_0_STACK", CORE_18_INDEX, 0x2900, 112},
    { "DHD_RX_COMPLETE_1_STACK", CORE_18_INDEX, 0x2980, 112},
    { "DHD_RX_COMPLETE_2_STACK", CORE_18_INDEX, 0x2a00, 112},
    { "DHD_TX_COMPLETE_0_STACK", CORE_18_INDEX, 0x2cc0, 64},
    { "DHD_TX_COMPLETE_1_STACK", CORE_18_INDEX, 0x2d00, 64},
    { "DHD_TX_COMPLETE_2_STACK", CORE_18_INDEX, 0x2d40, 64},
    { "PROCESSING0_STACK", CORE_19_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_19_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_19_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_19_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_19_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_19_INDEX, 0x2000, 512},
    { "PROCESSING6_STACK", CORE_19_INDEX, 0x2200, 512},
    { "PROCESSING7_STACK", CORE_19_INDEX, 0x2400, 512},
    { "MULTICAST0_STACK", CORE_19_INDEX, 0x2600, 448},
    { "MULTICAST1_STACK", CORE_19_INDEX, 0x2800, 448},
    { "PROCESSING0_STACK", CORE_20_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_20_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_20_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_20_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_20_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_20_INDEX, 0x2000, 512},
    { "PROCESSING6_STACK", CORE_20_INDEX, 0x2200, 512},
    { "PROCESSING7_STACK", CORE_20_INDEX, 0x2400, 512},
    { "MULTICAST0_STACK", CORE_20_INDEX, 0x2600, 448},
    { "MULTICAST1_STACK", CORE_20_INDEX, 0x2800, 448},
    { "PROCESSING0_STACK", CORE_21_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_21_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_21_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_21_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_21_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_21_INDEX, 0x2000, 512},
    { "PROCESSING6_STACK", CORE_21_INDEX, 0x2200, 512},
    { "PROCESSING7_STACK", CORE_21_INDEX, 0x2400, 512},
    { "MULTICAST0_STACK", CORE_21_INDEX, 0x2600, 448},
    { "MULTICAST1_STACK", CORE_21_INDEX, 0x2800, 448},
    { "PROCESSING0_STACK", CORE_22_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_22_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_22_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_22_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_22_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_22_INDEX, 0x2000, 512},
    { "PROCESSING6_STACK", CORE_22_INDEX, 0x2200, 512},
    { "PROCESSING7_STACK", CORE_22_INDEX, 0x2400, 512},
    { "MULTICAST0_STACK", CORE_22_INDEX, 0x2600, 448},
    { "MULTICAST1_STACK", CORE_22_INDEX, 0x2800, 448},
    { "PROCESSING0_STACK", CORE_23_INDEX, 0x200, 512},
    { "PROCESSING1_STACK", CORE_23_INDEX, 0x400, 512},
    { "PROCESSING2_STACK", CORE_23_INDEX, 0x600, 512},
    { "PROCESSING3_STACK", CORE_23_INDEX, 0x800, 512},
    { "PROCESSING4_STACK", CORE_23_INDEX, 0xa00, 512},
    { "PROCESSING5_STACK", CORE_23_INDEX, 0x2000, 512},
    { "PROCESSING6_STACK", CORE_23_INDEX, 0x2200, 512},
    { "PROCESSING7_STACK", CORE_23_INDEX, 0x2400, 512},
    { "MULTICAST0_STACK", CORE_23_INDEX, 0x2600, 448},
    { "MULTICAST1_STACK", CORE_23_INDEX, 0x2800, 448},
    { "UPDATE_FIFO_GSU0_STACK", CORE_24_INDEX, 0xc0, 64},
    { "UPDATE_FIFO_GSU1_STACK", CORE_24_INDEX, 0x1c0, 64},
    { "UPDATE_FIFO_GSU2_STACK", CORE_24_INDEX, 0x340, 64},
    { "TX_GSU0_STACK", CORE_24_INDEX, 0x380, 128},
    { "TX_GSU1_STACK", CORE_24_INDEX, 0x680, 128},
    { "TX_GSU2_STACK", CORE_24_INDEX, 0x700, 128},
    { "TX_GSU3_STACK", CORE_24_INDEX, 0x780, 128},
    { "UPDATE_FIFO_GSU3_STACK", CORE_24_INDEX, 0xb40, 64},
    { "TX_GSU4_STACK", CORE_24_INDEX, 0xb80, 128},
    { "UPDATE_FIFO_GSU4_STACK", CORE_24_INDEX, 0xd40, 64},
    { "UPDATE_RL_STACK", CORE_24_INDEX, 0xf40, 64},
    { "UPDATE_AQM_STACK", CORE_24_INDEX, 0x1140, 64},
    { "DRIVER_SERVICE_STACK", CORE_24_INDEX, 0x1180, 64},
    { "UPDATE_FIFO_GSU0_STACK", CORE_25_INDEX, 0x0, 64},
    { "UPDATE_RL_STACK", CORE_25_INDEX, 0x340, 64},
    { "TX_GSU0_STACK", CORE_25_INDEX, 0x380, 128},
    { "UPDATE_AQM_STACK", CORE_25_INDEX, 0x7c0, 64},
    { "REPORTING_STACK", CORE_25_INDEX, 0xda0, 32},
    { "DRIVER_SERVICE_STACK", CORE_25_INDEX, 0xdc0, 64},
    { "CPU_FPM_BUFMNG_RELEASE_STACK", CORE_25_INDEX, 0xf80, 128},
    { "UPDATE_FIFO_GSU0_STACK", CORE_26_INDEX, 0x0, 64},
    { "TX_GSU0_STACK", CORE_26_INDEX, 0x80, 128},
    { "TX_REPROC0_STACK", CORE_26_INDEX, 0x1c0, 64},
    { "TX_REPROC1_STACK", CORE_26_INDEX, 0xbc0, 64},
    { "CPU_RX_STACK", CORE_26_INDEX, 0xf00, 176},
    { "UPDATE_RL_STACK", CORE_26_INDEX, 0xfc0, 64},
    { "UPDATE_AQM_STACK", CORE_26_INDEX, 0x1740, 64},
    { "CPU_RX_CSO_STACK", CORE_26_INDEX, 0x1a80, 128},
    { "DHD_TX_POST_0_STACK", CORE_26_INDEX, 0x1b00, 176},
    { "DRIVER_SERVICE_STACK", CORE_26_INDEX, 0x1bc0, 64},
    { "DHD_TX_POST_1_STACK", CORE_26_INDEX, 0x2100, 176},
    { "DHD_TX_POST_2_STACK", CORE_26_INDEX, 0x2700, 176},
    { "DHD_TIMER_STACK", CORE_26_INDEX, 0x28a0, 32},
    { "DHD_TX_POST_UPDATE_FIFO_STACK", CORE_26_INDEX, 0x28e0, 32},
    { "GENERAL_TIMER_STACK", CORE_26_INDEX, 0x2980, 72},
    { "UPDATE_FIFO_GSU0_STACK", CORE_27_INDEX, 0x0, 64},
    { "TX_GSU0_STACK", CORE_27_INDEX, 0x1080, 128},
    { "UPDATE_RL_STACK", CORE_27_INDEX, 0x1340, 64},
    { "UPDATE_MIRROR_PORT0_STACK", CORE_27_INDEX, 0x1380, 128},
    { "UPDATE_MIRROR_PORT1_STACK", CORE_27_INDEX, 0x1680, 128},
    { "UPDATE_AQM_STACK", CORE_27_INDEX, 0x1ec0, 64},
    { "TX_MIRROR_STACK", CORE_27_INDEX, 0x2300, 144},
    { "DRIVER_SERVICE_STACK", CORE_27_INDEX, 0x23c0, 64},
    { "UPDATE_MIRROR_PORT2_STACK", CORE_27_INDEX, 0x2500, 128},
    { "UPDATE_MIRROR_PORT3_STACK", CORE_27_INDEX, 0x2580, 128},
    { "UPDATE_MIRROR_PORT4_STACK", CORE_27_INDEX, 0x2600, 128},
    { "UPDATE_MIRROR_PORT5_STACK", CORE_27_INDEX, 0x2680, 128},
    { "UPDATE_MIRROR_PORT6_STACK", CORE_27_INDEX, 0x2700, 128},
    { "UPDATE_MIRROR_PORT7_STACK", CORE_27_INDEX, 0x2780, 128}
};
