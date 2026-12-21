/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Copyright (c) 2015 Broadcom
 * All Rights Reserved
 */

#ifndef _RDD_DATA_STRUCTURES_AUTO__
#define _RDD_DATA_STRUCTURES_AUTO__

#include "bca_common.h"

/* RNR_REGS_ADDRS - must be outside NO_ACCESS_LOGGING block as it's used by inline functions */
#if defined(CONFIG_BCM6856) || defined(CONFIG_BCM6846)
#define RNR_REGS_ADDR_CORE0 0x82d00000
#elif defined(CONFIG_BCM6858)
#define RNR_REGS_ADDR_CORE0 0x82280000

#elif defined(CONFIG_BCM63146) || defined(CONFIG_BCM6813) || \
	defined(CONFIG_BCM6888) || defined(CONFIG_BCM68880) || \
	defined(CONFIG_BCM6837) || defined(CONFIG_BCM68375) || defined(CONFIG_BCM68565) || \
	defined(CONFIG_BCM68565B0) || defined(CONFIG_BCM4918)

#define RNR_REGS_ADDR_CORE0 0x82800000

#elif defined(CONFIG_BCM68850)
#define RNR_REGS_ADDR_CORE0 0xA1818000
#endif

/* BCM68850 definitions - must be outside NO_ACCESS_LOGGING block for xrdp_full builds */
#if defined(CONFIG_BCM68850)

#define BB_ID_TX_LAN BB_ID_BBHTX0_EGRNNI0_EGRESS0_HALF0_ID

#endif

#if !defined(NO_ACCESS_LOGGING) && !defined(CONFIG_GPL_RDP_GEN)
#include "access_macros.h"
#if defined(CONFIG_BCM63146) || defined(CONFIG_BCM6813) || defined(CONFIG_BCM4918)
#include <asm/arch/misc.h>
#endif

#if defined(CONFIG_BCM6858)
#define XRDP_BBH_PER_LAN_PORT
#endif

extern uintptr_t rdp_runner_core_addr[];

#ifdef XRDP_SBPM
#ifdef CONFIG_BCM6858
#define SBPM_ADDRS 0x82d2c000
#define PSRAM_MEM_ADDRS 0x82600000
#define SBPM_MAX_BUFFER_NUMBER 0xFFF
#elif defined(CONFIG_BCM6846)
#define SBPM_ADDRS 0x82d98000
#define PSRAM_MEM_ADDRS 0x82600000
#define SBPM_MAX_BUFFER_NUMBER 0x5FF
#elif defined(CONFIG_BCM6856)
#define SBPM_ADDRS 0x82d99000
#define PSRAM_MEM_ADDRS 0x82600000
#define SBPM_MAX_BUFFER_NUMBER 0x7FF
#elif defined(CONFIG_BCM6888) || defined(CONFIG_BCM68880) || defined(CONFIG_BCM68375) || \
	defined(CONFIG_BCM68565) || defined(CONFIG_BCM68565B0)
#define SBPM_ADDRS 0x828a1000
#define PSRAM_MEM_ADDRS 0x82000000
#define SBPM_MAX_BUFFER_NUMBER 0xFFF
#elif defined(CONFIG_BCM6837)
#define SBPM_ADDRS 0x828a1000
#define PSRAM_MEM_ADDRS 0x82000000
#define SBPM_MAX_BUFFER_NUMBER 0x7FF
#elif defined(CONFIG_BCM63146) || \
	defined(CONFIG_BCM6813)  || defined(CONFIG_BCM4918)
#define SBPM_MAX_BUFFER_NUMBER 0x17F
#elif defined(CONFIG_BCM68850)
#define INGRESS_SBPM_ADDRS 0xA20A0000
#define EGRESS_SBPM_ADDRS 0xB1B00000
#define PSRAM_INGRESS_MEM_ADDRS 0xA1000000
#define PSRAM_EGRESS_MEM_ADDRS 0xA0000000
#define SBPM_MAX_BUFFER_NUMBER 0x7FF
#endif
#endif

#if defined(CONFIG_BCMBCA_XRDP_DSL)
#if defined(CONFIG_BCM63146) || \
	defined(CONFIG_BCM6813) || defined(CONFIG_BCM4918)
#define PACKET_BUFFER_POOL_TABLE_ADDR_TX 2181099520
#endif
#endif

#if defined(CONFIG_BCM6885)
#define PACKET_BUFFER_POOL_TABLE_ADDR_TX 2707484672  /* 0xA160F000 in ingress PSRAM */
#endif

#if defined(GEN62)
#define RDD_BBH_TX_DESCRIPTOR_SOF_WRITE(v, p)                           RDP_FIELD_MWRITE_8((u8 *)(p), 7, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_LAST_WRITE(v, p)                          RDP_FIELD_MWRITE_8((u8 *)(p) + 4, 7, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_BN_NUM_WRITE(v, p)                        RDP_FIELD_MWRITE_16((u8 *)(p) + 12, 7, 7, (v))
#define RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_READ(r, p)                  RDP_FIELD_MREAD_16((u8 *)(p) + 6, 0, 14, (r))
#define RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_WRITE(v, p)                 RDP_FIELD_MWRITE_16((u8 *)(p) + 6, 0, 14, (v))
#define RDD_BBH_TX_DESCRIPTOR_TARGET_MEM_1_WRITE(v, p)                  RDP_FIELD_MWRITE_8((u8 *)(p) + 8, 6, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_BN1_FIRST_WRITE(v, p)                     RDP_FIELD_MWRITE_32((u8 *)(p) + 8, 0, 19, (v))
#define RDD_BBH_TX_DESCRIPTOR_AGG_PD_WRITE(v, p)                        RDP_FIELD_MWRITE_8((u8 *)(p) + 12, 7, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_TARGET_MEM_0_WRITE(v, p)                  RDP_FIELD_MWRITE_8((u8 *)(p) + 12, 6, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_ABS_WRITE(v, p)                           RDP_FIELD_MWRITE_8((u8 *)(p) + 5, 3, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_BN0_FIRST_WRITE(v, p)                     MWRITE_16((u8 *)(p) + 14, (v))
#define RDD_BBH_TX_DESCRIPTOR_SOP_WRITE(v, p)                           RDP_FIELD_MWRITE_8((u8 *)(p) + 13, 0, 7, (v))
#define SBPM_ALLOC_SA   BB_ID_TX_LAN
#define SBPM_FREE_SA    15

#elif defined(GEN45)
#define RDD_BBH_TX_DESCRIPTOR_SOF_WRITE(v, p)                           RDP_FIELD_MWRITE_8((u8 *)(p), 7, 1, v)
#define RDD_BBH_TX_DESCRIPTOR_LAST_WRITE(v, p)                          RDP_FIELD_MWRITE_8((u8 *)(p) + 4, 7, 1, v)
#define RDD_BBH_TX_DESCRIPTOR_BN_NUM_WRITE(v, p)                        RDP_FIELD_MWRITE_32((u8 *)(p) + 4, 14, 7, v)
#define RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_READ(r, p)                  RDP_FIELD_MREAD_16((u8 *)(p) + 6, 0, 14, r)
#define RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_WRITE(v, p)                 RDP_FIELD_MWRITE_16((u8 *)(p) + 6, 0, 14, v)
#define RDD_BBH_TX_DESCRIPTOR_TARGET_MEM_1_WRITE(v, p)                  RDP_FIELD_MWRITE_8((u8 *)(p) + 8, 6, 1, v)
#define RDD_BBH_TX_DESCRIPTOR_BN1_FIRST_WRITE(v, p)                     RDP_FIELD_MWRITE_32((u8 *)(p) + 8, 0, 18, v)
#define RDD_BBH_TX_DESCRIPTOR_AGG_PD_WRITE(v, p)                        RDP_FIELD_MWRITE_8((u8 *)(p) + 12, 7, 1, v)
#define RDD_BBH_TX_DESCRIPTOR_TARGET_MEM_0_WRITE(v, p)                  RDP_FIELD_MWRITE_8((u8 *)(p) + 12, 6, 1, v)
#define RDD_BBH_TX_DESCRIPTOR_ABS_WRITE(v, p)                           RDP_FIELD_MWRITE_8((u8 *)(p) + 12, 5, 1, v)
#define RDD_BBH_TX_DESCRIPTOR_SOP_WRITE(v, p)                           RDP_FIELD_MWRITE_16((u8 *)(p) + 12, 2, 11, v)
#define RDD_BBH_TX_DESCRIPTOR_BN0_FIRST_WRITE(v, p)                     RDP_FIELD_MWRITE_32((u8 *)(p) + 12, 0, 18, v)
#define SBPM_ALLOC_SA   30
#define SBPM_FREE_SA    HEADROOM_SIZE

#elif defined(GEN100)
/* Based on PROCESSING_QM_TX_DESCRIPTOR_STRUCT from BCM6885 */
/* QM TX descriptor macros */
#define PD_EG_TYPE_PSRAM_AGG 1
#define RDD_BBH_TX_DESCRIPTOR_PD_TYPE_READ(r, p)                        RDP_FIELD_MREAD_8((u8 *)(p), 6, 2, (r))
#define RDD_BBH_TX_DESCRIPTOR_PD_TYPE_WRITE(v, p)                       RDP_FIELD_MWRITE_8((u8 *)(p), 6, 2, (v))
#define RDD_BBH_TX_DESCRIPTOR_FW_PROPIETARY_READ(r, p)                  RDP_FIELD_MREAD_8((u8 *)(p), 2, 4, (r))
#define RDD_BBH_TX_DESCRIPTOR_FW_PROPIETARY_WRITE(v, p)                 RDP_FIELD_MWRITE_8((u8 *)(p), 2, 4, (v))
#define RDD_BBH_TX_DESCRIPTOR_TIMESTAMP_READ(r, p)                      RDP_FIELD_MREAD_16((u8 *)(p), 0, 10, (r))
#define RDD_BBH_TX_DESCRIPTOR_TIMESTAMP_WRITE(v, p)                     RDP_FIELD_MWRITE_16((u8 *)(p), 0, 10, (v))
#define RDD_BBH_TX_DESCRIPTOR_ECN_OR_DROP_IS_AQM_READ(r, p)             RDP_FIELD_MREAD_8((u8 *)(p) + 2, 7, 1, (r))
#define RDD_BBH_TX_DESCRIPTOR_ECN_OR_DROP_IS_AQM_WRITE(v, p)            RDP_FIELD_MWRITE_8((u8 *)(p) + 2, 7, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_MIRROR_INDICATION_READ(r, p)              RDP_FIELD_MREAD_8((u8 *)(p) + 2, 6, 1, (r))
#define RDD_BBH_TX_DESCRIPTOR_MIRROR_INDICATION_WRITE(v, p)             RDP_FIELD_MWRITE_8((u8 *)(p) + 2, 6, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_READ(r, p)                  RDP_FIELD_MREAD_16((u8 *)(p) + 2, 0, 14, (r))
#define RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_WRITE(v, p)                 RDP_FIELD_MWRITE_16((u8 *)(p) + 2, 0, 14, (v))
#define RDD_BBH_TX_DESCRIPTOR_DROP_SOP_OFFSET_MSB_READ(r, p)            RDP_FIELD_MREAD_8((u8 *)(p) + 4, 7, 1, (r))
#define RDD_BBH_TX_DESCRIPTOR_DROP_SOP_OFFSET_MSB_WRITE(v, p)           RDP_FIELD_MWRITE_8((u8 *)(p) + 4, 7, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_READ(r, p)              RDP_FIELD_MREAD_16((u8 *)(p) + 4, 6, 6, (r))
#define RDD_BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_WRITE(v, p)             RDP_FIELD_MWRITE_16((u8 *)(p) + 4, 6, 6, (v))
#define RDD_BBH_TX_DESCRIPTOR_QM_US_OR_DS_READ(r, p)                    RDP_FIELD_MREAD_8((u8 *)(p) + 5, 5, 1, (r))
#define RDD_BBH_TX_DESCRIPTOR_QM_US_OR_DS_WRITE(v, p)                   RDP_FIELD_MWRITE_8((u8 *)(p) + 5, 5, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_SBN_OR_FPM_READ(r, p)                     RDP_FIELD_MREAD_16((u8 *)(p) + 6, 0, 15, (r))
#define RDD_BBH_TX_DESCRIPTOR_SBN_OR_FPM_WRITE(v, p)                    RDP_FIELD_MWRITE_16((u8 *)(p) + 6, 0, 15, (v))
#define SBPM_ALLOC_SA   BB_ID_TX_LAN
#define SBPM_FREE_SA    15
#endif

#if (defined(GEN62) || defined(GEN45) || defined(GEN100))
#define RDD_BB_DESTINATION_ENTRY_BB_DESTINATION_WRITE(v, p)                MWRITE_32((u8 *)p, v)
#define RDD_BBH_TX_EGRESS_COUNTER_ENTRY_COUNTER_READ(r, p)                   MREAD_8((u8 *)p, r)

#if defined(GEN100)
#define RDD_BBH_TX_RING_TABLE_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0xde0))
#define RDD_BBH_TX_BB_DESTINATION_TABLE_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0xd6c))
#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0xe80))
#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE1_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0xec0))
#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE2_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0xf00))
#define RDD_SRAM_PD_FIFO_SIZE     16
#define RDD_SRAM_PD_FIFO_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0x0))
#else
#define RDD_BBH_TX_RING_TABLE_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0x50))
#define RDD_BBH_TX_BB_DESTINATION_TABLE_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0xdc))
#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0x180))
#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE1_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0x200))
#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE2_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0x280))
#define RDD_SRAM_PD_FIFO_SIZE     64
#define RDD_SRAM_PD_FIFO_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0x800))
#endif
#endif

#ifdef CONFIG_BCMBCA_XRDP_DSL
#define RDD_BBH_TX_DESCRIPTOR_LAST_WRITE(v, p)                          RDP_FIELD_MWRITE_8((u8 *)(p) + 4, 7, 1, v)
#define RDD_BBH_TX_DESCRIPTOR_ABS_WRITE(v, p)                           RDP_FIELD_MWRITE_8((u8 *)(p) + 5, 3, 1, v)
#define RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_READ(r, p)                  RDP_FIELD_MREAD_16((u8 *)(p) + 6, 0, 14, r)
#define RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_WRITE(v, p)                 RDP_FIELD_MWRITE_16((u8 *)(p) + 6, 0, 14, v)
#define RDD_BBH_TX_DESCRIPTOR_TARGET_MEM_1_WRITE(v, p)                  RDP_FIELD_MWRITE_8((u8 *)(p) + 8, 6, 1, v)
#define RDD_BBH_TX_DESCRIPTOR_TARGET_MEM_0_WRITE(v, p)                  RDP_FIELD_MWRITE_8((u8 *)(p) + 12, 6, 1, v)
#define RDD_BBH_TX_RING_TABLE_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0xd60))

#define RDD_BB_DESTINATION_ENTRY_BB_DESTINATION_WRITE(v, p)                MWRITE_32((u8 *)p, v)
#define RDD_BBH_TX_EGRESS_COUNTER_ENTRY_COUNTER_READ(r, p)                   MREAD_8((u8 *)p, r)

#define RDD_CPU_RX_LAST_READ_INDEX_PTR(core_id) DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0xdfc)

#define RDD_BBH_TX_BB_DESTINATION_TABLE_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0xd7c))

#define RDD_US_TM_BBH_TX_EGRESS_COUNTER_TABLE_PTR(core_id) \
	(DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0x100))
#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_PTR(core_id) \
	(DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0xe80))
#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE1_PTR(core_id) \
	(DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0xec0))
#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE2_PTR(core_id) \
	(DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0xf00))

#define RDD_SRAM_PD_FIFO_SIZE     16
#define RDD_SRAM_PD_FIFO_PTR(core_id) (DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + 0x0))
#endif

typedef enum {
#if defined(CONFIG_BCM6856) || defined(CONFIG_BCM6846)
	BB_ID_RX_BBH_0              = 31,
	BB_ID_TX_LAN                = 32,
	BB_ID_RX_BBH_1              = 33,
	BB_ID_RX_BBH_2              = 35,
	BB_ID_RX_BBH_3              = 37,
	BB_ID_RX_BBH_4              = 39,
	BB_ID_RX_BBH_5              = 41,
#elif defined(CONFIG_BCM6858)
	BB_ID_RX_BBH_0              = 31,
	BB_ID_TX_BBH_0              = 32,
	BB_ID_RX_BBH_1              = 33,
	BB_ID_TX_BBH_1              = 34,
	BB_ID_RX_BBH_2              = 35,
	BB_ID_TX_BBH_2              = 36,
	BB_ID_RX_BBH_3              = 37,
	BB_ID_TX_BBH_3              = 38,
	BB_ID_RX_BBH_4              = 39,
	BB_ID_TX_BBH_4              = 40,
	BB_ID_RX_BBH_5              = 41,
	BB_ID_TX_BBH_5              = 42,
	BB_ID_RX_BBH_6              = 43,
	BB_ID_TX_BBH_6              = 44,
	BB_ID_RX_BBH_7              = 51,
	BB_ID_TX_BBH_7              = 52,
#elif defined(CONFIG_BCM6813)
	BB_ID_RX_BBH_0              = 31,
	BB_ID_TX_LAN                = 32,
	BB_ID_RX_BBH_1              = 33,
	BB_ID_TX_LAN_1              = 34,
	BB_ID_RX_BBH_2              = 35,
	BB_ID_RX_BBH_3              = 37,
	BB_ID_RX_BBH_4              = 39,
	BB_ID_RX_BBH_5              = 41,
	BB_ID_RX_BBH_6              = 43,
	BB_ID_RX_BBH_7              = 45,
	BB_ID_RX_BBH_8              = 47,
	BB_ID_RX_BBH_9              = 49,
	BB_ID_RX_BBH_10             = 51,
#elif defined(CONFIG_BCM63146)
	BB_ID_RX_BBH_0              = 31,
	BB_ID_TX_LAN                = 32,
	BB_ID_RX_BBH_1              = 33,
	BB_ID_RX_BBH_2              = 35,
	BB_ID_RX_BBH_3              = 37,
	BB_ID_RX_BBH_4              = 39,
	BB_ID_RX_BBH_5              = 41,
	BB_ID_RX_BBH_6              = 43,
	BB_ID_RX_BBH_7              = 45,
#elif defined(CONFIG_BCM68565B0)
	BB_ID_RX_BBH_0              = 30,
	BB_ID_TX_COPY               = 31,
	BB_ID_RX_BBH_1              = 32,
	BB_ID_TX_LAN                = 33,
	BB_ID_RX_BBH_2              = 34,
	BB_ID_RX_BBH_3              = 36,
	BB_ID_RX_BBH_4              = 38,
	BB_ID_RX_BBH_5              = 40,
	BB_ID_RX_BBH_6              = 42,
	BB_ID_TX_PON_ETH_PD         = 45,
#elif defined(CONFIG_BCM6888) || defined(CONFIG_BCM68880) || defined(CONFIG_BCM68375) || \
	defined(CONFIG_BCM68565)
	BB_ID_RX_BBH_0              = 17,
	BB_ID_TX_COPY               = 18,
	BB_ID_RX_BBH_1              = 19,
	BB_ID_TX_LAN                = 20,
	BB_ID_RX_BBH_2              = 21,
	BB_ID_TX_LAN_1              = 22,
	BB_ID_RX_BBH_3              = 23,
	BB_ID_TX_LAN_2              = 24,
	BB_ID_RX_BBH_4              = 25,
	BB_ID_RX_BBH_5              = 27,
	BB_ID_RX_BBH_6              = 29,
	BB_ID_RX_BBH_7              = 31,
	BB_ID_RX_BBH_8              = 33,
	BB_ID_RX_BBH_9              = 35,
	BB_ID_RX_BBH_10             = 37,
	BB_ID_RX_BBH_11             = 39,
	BB_ID_RX_BBH_12             = 41,
	BB_ID_RX_BBH_13             = 43,
	BB_ID_RX_BBH_14             = 45,
	BB_ID_RX_BBH_15             = 47,
	BB_ID_TX_PON_ETH_PD         = 54,
#elif defined(CONFIG_BCM6837)
	BB_ID_RX_BBH_0              = 17,
	BB_ID_TX_COPY               = 18,
	BB_ID_RX_BBH_1              = 19,
	BB_ID_TX_LAN                = 20,
	BB_ID_RX_BBH_2              = 21,
	BB_ID_TX_LAN_1              = 22,
	BB_ID_RX_BBH_3              = 23,
	BB_ID_TX_LAN_2              = 24,
	BB_ID_RX_BBH_4              = 25,
	BB_ID_RX_BBH_5              = 27,
	BB_ID_RX_BBH_6              = 29,
	BB_ID_RX_BBH_7              = 31,
	BB_ID_RX_BBH_8              = 33,
	BB_ID_RX_BBH_9              = 35,
	BB_ID_RX_BBH_10             = 37,
	BB_ID_RX_BBH_11             = 39,
	BB_ID_RX_BBH_12             = 41,
	BB_ID_TX_PON_ETH_PD         = 54,
#elif defined(CONFIG_BCM4918)
	BB_ID_RX_BBH_0              = 17,
	BB_ID_TX_COPY               = 18,
	BB_ID_RX_BBH_1              = 19,
	BB_ID_TX_LAN                = 20,
	BB_ID_RX_BBH_2              = 21,
	BB_ID_TX_LAN_1              = 22,
	BB_ID_RX_BBH_3              = 23,
	BB_ID_TX_LAN_2              = 24,
	BB_ID_RX_BBH_4              = 25,
	BB_ID_RX_BBH_5              = 27,
#elif defined(CONFIG_BCM68850)
	BB_ID_BBHRX0_INGPIPE0_INGRESS0_HALF0_ID              = 117,
	BB_ID_TX_LAN                = 104
#endif
} rdd_bb_id;

#include "access_logging.h"

#if defined(CONFIG_BCM63146)
extern const access_log_tuple_t init_data_a0[];
#endif
extern const access_log_tuple_t init_data[];

static inline int xrdp_data_path_init(void)
{
#if defined(CONFIG_BCM63146)
	unsigned int rev_id = bcmbca_get_chiprev();

	if (rev_id == 0xa0)
		return access_log_restore(init_data_a0);
#endif
	return access_log_restore(init_data);
}
#else

#include <rdd.h>
#include <rdp_drv_rnr.h>

int xrdp_data_path_init(void);

#endif

static inline void rnr_regs_cfg_cpu_wakeup_set(u8 rnr_id,
					       u8 thread_num)
{
	writel(thread_num, RNR_REGS_ADDR_CORE0 + 0x4);
}

#endif
