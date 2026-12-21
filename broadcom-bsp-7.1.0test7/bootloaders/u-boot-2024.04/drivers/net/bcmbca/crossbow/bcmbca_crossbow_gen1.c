// SPDX-License-Identifier: GPL-2.0+
/*
 *  Copyright 2025 Broadcom Ltd.
 */

#include <clk.h>

#include <command.h>
#include <dm/device_compat.h>
#include <dm.h>
#include <net.h>
#include <config.h>
#include <console.h>
#include <malloc.h>
#include <asm/io.h>
#include <phy.h>
#include <miiphy.h>
#include <wait_bit.h>
#include <watchdog.h>
#include <asm/system.h>
#include <linux/errno.h>
#include <linux/io.h>
#include <linux/ioport.h>
#include <cpu_func.h>
#include <env.h>
#include <fdtdec.h>

#include "bca_common.h"

#if defined(CONFIG_BCM6766)
#include "6766_crossbow.h"
#include "6766_crossbow_rdb.h"
#endif

#include "bcmbca_crossbow_gen1.h"
#include "bcm_ethsw.h"
#define MAX_ETHSW   2
#include "bcm_phy_mac.h"
#include "mpm.h"

#if !defined(CONFIG_BCMBCA_MPM)
#error "CONFIG_BCMBCA_MPM is not defined"
#endif

#define CROSSBOW_CM7_CORE_MAX       2

#if defined(CONFIG_BCM6765)
#include "crossbow_6765_uboot_cm7_0_bin.h"
#include "crossbow_6765_uboot_cm7_1_bin.h"
#define CROSSBOW_ITCM_SIZE          BIT(16) // Bytes
#define CROSSBOW_DTCM_SIZE          BIT(16) // Bytes
#elif defined(CONFIG_BCM6766)
#include "crossbow_6766_cm7_0_bin.h"
#include "crossbow_6766_cm7_1_bin.h"
#define CROSSBOW_ITCM_SIZE          BIT(15) // Bytes
#define CROSSBOW_DTCM_SIZE          BIT(15) // Bytes
#else
#error "Unknown SoC"
#endif

#define CROSSBOW_MPM_BUF_ADDR_TYPE  1  // PHYS_ADDR

#define CROSSBOW_RXQ_SIZE_LOG2      6 // 64 entries
#define CROSSBOW_TXQ_SIZE_LOG2      6 // 64 entries
#define CROSSBOW_RCQ_SIZE_LOG2      6 // 64 entries

#define CROSSBOW_RXQ_SIZE           BIT(CROSSBOW_RXQ_SIZE_LOG2)
#define CROSSBOW_TXQ_SIZE           BIT(CROSSBOW_TXQ_SIZE_LOG2)
#define CROSSBOW_RCQ_SIZE           BIT(CROSSBOW_RCQ_SIZE_LOG2)

#define CROSSBOW_TDMA_RING_SIZE_LOG2  6 // 64 Bytes

#define __logError(fmt, args...)                                \
	pr_err("ERROR[%s:%d] " fmt, __func__, __LINE__, ##args)

#define __PACKED__ __packed

/**********************************************************************************
 *
 * Data Cache Management
 *
 **********************************************************************************/

#define BCM_DCACHE_LINE_LEN	64ul
#define BCM_DCACHE_ALIGN_LEN	63ul
#define BCM_DCACHE_ALIGN(len)  (((len) + BCM_DCACHE_ALIGN_LEN) & ~BCM_DCACHE_ALIGN_LEN)

static inline void crossbow_dcache_invalidate(volatile void *mem_p, int length)
{
	unsigned long start = (unsigned long)(uintptr_t)(mem_p) & ~BCM_DCACHE_ALIGN_LEN;
	unsigned long end = start + BCM_DCACHE_ALIGN(length);

//    printf("INVAL: 0x%lx - 0x%lx\n", start, end);

	invalidate_dcache_range(start, end);
}

static inline void crossbow_dcache_flush(volatile void *mem_p, int length)
{
	unsigned long start = (unsigned long)(uintptr_t)(mem_p) & ~BCM_DCACHE_ALIGN_LEN;
	unsigned long end = start + BCM_DCACHE_ALIGN(length);

//    printf("FLUSH: 0x%lx - 0x%lx\n", start, end);

	flush_dcache_range(start, end);
}

static inline void crossbow_dcache_flush_invalidate(volatile void *mem_p, int length)
{
	crossbow_dcache_flush(mem_p, length);
	crossbow_dcache_invalidate(mem_p, length);
}

/**********************************************************************************
 *
 * Receive Queue
 *
 **********************************************************************************/

#define PD_STS_RX_EOP       BIT(6)
#define PD_STS_RX_SOP       BIT(5)
#define PD_STS_RX_CSUM      BIT(4)
#define PD_STS_RX_PFAIL     BIT(3)
#define PD_STS_RX_RSVD      BIT(2)
#define PD_STS_RX_PKT_TYPE  (3 << 0) /* bit:1-0 */

struct crossbow_pd_rxq_t {
	u32 address;
	union {
		struct {
			u32 address_hi     : 8; // When MPM is disabled, Phys Buffer Address[39:32]
			u32 buffer_pool_id : 3; // When MPM is enabled
			u32 status         : 7;
			u32 length         : 14;
		};
		u32 u32;
	};
} __PACKED__;

struct crossbow_rxq_t {
	volatile struct crossbow_pd_rxq_t *ring_p;
	volatile u32 *PFR_RXQ_DDR_RING_PRODUCER_INDEX;
	volatile u32 *PFR_RXQ_DDR_RING_CONSUMER_INDEX;
	u16 consumer_index;
	u16 unused;
	int avail_pds;
};

/**********************************************************************************
 *
 * Transmit Queue
 *
 **********************************************************************************/

#define PD_STS_TX_EOP       BIT(9)
#define PD_STS_TX_SOP       BIT(8)
#define PD_STS_TX_BTAG(id)  ((id) << 4) /* bit:5-4*/
#define PD_STS_TX_APP_CRC   BIT(3)
#define PD_STS_TX_OVR_CRC   BIT(2)
#define PD_STS_TX_INS_VLAN  (3 << 0) /* bit:1-0 */

#define BTAG_NO_ACTION                0 // No BRCM Tag Insertion
#define BTAG_INSERT_TYPE_0            1 // TC Only from SYSTEMPORT_TDMA_DESC_RING_MAPPING
#define BTAG_INSERT_TYPE_1_FROM_TXQ   2 // TC and DEST from SYSTEMPORT_TDMA_DESC_RING_MAPPING
#define BTAG_INSERT_TYPE_1_FROM_TXPD  3 // DEST from TXPD.DEST_MAP, TC from SYSTEMPORT_TDMA_DESC_RING_MAPPING

#define CROSSBOW_PD_CMDLIST_INDEX_INVALID  0xFFFF

union crossbow_pd_txq_t {
	struct {
		u32 address; // mpm_data_free = 0: Phys Buffer Address[31:0];
			  // mpm_data_free = 1: MPM Buffer Address (BUF_ADDR_TYPE)
		union {
			struct {
				u32 address_hi  : 8; // Phys Buffer Address[39:32], when mpm_data_free = 0
				u32 status      : 10;
				u32 data_length : 14;
			};
			// IUDMA Compatibility
			struct {
				u32 reserved    : 18;
				u32 length      : 14;
			};
		};
		struct {
			u32 cmdlist_index     : 16;
			u32 cmdlist_length_16 : 3;
			u32 mpm_data_free     : 1; // Free Data Buffer to MPM
			u32 reserved_0        : 2;
			u32 data_offset       : 10;
		};
		struct {
			u32 dest_port      : 3; // Former dest_map[8:0]
			u32 reserved_1     : 2;
			u32 src_queue_type : 2; // crossbow_pd_queue_type_t
			// Common between FWQ and TXQ
			u32 src_queue_id   : 3; // crossbow_pd_src_queue_id_t
			u32 dst_queue_id   : 5; // Egress Queue ID (TM_TXQ)
			u32 svq_dst_type   : 1; // crossbow_pd_svq_dst_type_t
			u32 buffer_id      : 16;
		};
	};
	u32 u32[4];
	u64 u64[2];
} __PACKED__;

struct crossbow_txq_t {
	volatile union crossbow_pd_txq_t *ring_p;
	u16 producer_index;
	u16 unused;
	int free_pds;
};

union crossbow_pd_recycle_t {
	struct {
		u32 buffer_id      : 16;
		u32 dst_queue_id   : 5;  // 28 TM_TXQs or 7 FWQs
		u32 dst_queue_type : 2;  // crossbow_pd_queue_type_t
		u32 reserved       : 6;
		u32 action         : 3;  // crossbow_pd_status_action_t
	};
	u32 u32;
} __PACKED__;

struct crossbow_rcq_t {
	volatile union crossbow_pd_recycle_t *ring_p;
	volatile u32 *SYSTEMPORT_TDMA_RRING_PRODUCER_INDEX;
	volatile u32 *SYSTEMPORT_TDMA_RRING_CONSUMER_INDEX;
	u16 consumer_index;
	u16 unused;
	int avail_pds;
};

/**********************************************************************************
 *
 * Registers
 *
 **********************************************************************************/

#define CROSSBOW_REG_POINTER(_addr)                             \
	({                                                          \
		u32 reg_addr = (_addr);                                 \
		volatile u32 *reg_p;                                    \
		if (reg_addr >= CROSSBOW_CM7_PHYS_ADDR) {               \
			reg_p = priv_p->cm7_p +                             \
				((reg_addr - CROSSBOW_CM7_PHYS_ADDR) / 4);      \
		} else if (reg_addr >= CROSSBOW_NATC_PHYS_ADDR) {       \
			reg_p = priv_p->natc_p +                            \
				((reg_addr - CROSSBOW_NATC_PHYS_ADDR) / 4);     \
		} else {                                                \
			reg_p = priv_p->cnp_p +                             \
				((reg_addr - CROSSBOW_CNP_PHYS_ADDR) / 4);      \
		}                                                       \
		reg_p;                                                  \
	})

#define CROSSBOW_REG_i_POINTER(_base_addr, _index)		\
	({							\
		volatile u32 *array_p = CROSSBOW_REG_POINTER(_base_addr); \
		volatile u32 *reg_p = &array_p[(_index)];	\
		reg_p;						\
	})

#define CROSSBOW_REG_READ(_addr, _val32_p)                      \
	do {                                                        \
		volatile u32 *reg_p = CROSSBOW_REG_POINTER(_addr);      \
		*(_val32_p) = *reg_p;                                   \
	} while (0)

#define CROSSBOW_REG_WRITE(_addr, _val32)                       \
	do {                                                        \
		volatile u32 *reg_p = CROSSBOW_REG_POINTER(_addr);      \
		*reg_p = (u32)(_val32);                                 \
	} while (0)

#define CROSSBOW_REG_DUMP(_addr)                                        \
	do {                                                                \
		u32 reg_addr = (_addr);                                         \
		volatile u32 *reg_p = CROSSBOW_REG_POINTER(reg_addr);           \
		printf("%s (0x%08x): 0x%08x\n", #_addr, reg_addr, *reg_p);      \
	} while (0)

#define CROSSBOW_REG_i_READ(_base_addr, _index, _val32_p)               \
	do {                                                                \
		volatile u32 *array_p = CROSSBOW_REG_POINTER(_base_addr);       \
		*(_val32_p) = array_p[(_index)];                                \
	} while (0)

#define CROSSBOW_REG_i_WRITE(_base_addr, _index, _val32)                \
	do {                                                                \
		volatile u32 *array_p = CROSSBOW_REG_POINTER(_base_addr);       \
		array_p[(_index)] = (u32)(_val32);                              \
	} while (0)

#define CROSSBOW_REG_i_DUMP(_base_addr, _index)                         \
	do {                                                                \
		u32 reg_base_addr = (_base_addr);                               \
		int reg_index = (_index);                                       \
		volatile u32 *array_p = CROSSBOW_REG_POINTER(reg_base_addr);    \
		printf("%s[%d] (0x%08x): 0x%08x\n", #_base_addr, reg_index,     \
			   reg_base_addr + ((reg_index) * 4), array_p[(reg_index)]); \
	} while (0)

#define CROSSBOW_HOST_DTCM_MEM_START(_cm7_index)                        \
	(!(_cm7_index) ? CROSSBOW_REG_POINTER(CM7_0_DTCM_MEM_START) :       \
	 CROSSBOW_REG_POINTER(CM7_1_DTCM_MEM_START))

union crossbow_dtcm_debug_t {
	struct {
		u32 unused[3];
		u32 size_of_dtcm;
	};
	u32 u32[4];
};

#define CROSSBOW_HOST_DTCM_DEBUG(_cm7_index) (volatile union crossbow_dtcm_debug_t *) \
	((uintptr_t)(CROSSBOW_HOST_DTCM_MEM_START(_cm7_index)) +            \
	 CROSSBOW_DTCM_SIZE - sizeof(union crossbow_dtcm_debug_t))

/**********************************************************************************
 *
 * Initialization
 *
 **********************************************************************************/

struct crossbow_priv_t {
	struct udevice *ethsw_devp[MAX_ETHSW];
	bcm_ethsw_ops_t *ethsw_ops[MAX_ETHSW];
	struct udevice *mpm_dev;
	const struct mpm_ops *mpm_ops;
	volatile struct sysport *sysport_p;
	volatile u32 *cnp_p;
	volatile u32 *natc_p;
	volatile u32 *cm7_p;
	volatile void *tdma_ring_p;
	struct crossbow_rxq_t rxq;
	struct crossbow_txq_t txq;
	struct crossbow_rcq_t rcq;
	int init;
};

static void *crossbow_malloc_table(int entries, int entry_size)
{
	int mem_size = entries * entry_size;
	void *mem_p = memalign(ARCH_DMA_MINALIGN, mem_size);

	if (mem_p) {
		memset(mem_p, 0, mem_size);

		crossbow_dcache_flush_invalidate(mem_p, mem_size);
	}

	return mem_p;
}

static int sysport_driver_rdma_enable(struct crossbow_priv_t *priv_p)
{
	volatile struct sysport *sysport_p = priv_p->sysport_p;
	volatile u32 v32;
	int wait_cycles = 1000;

	/* Enable RX DMA */
	v32 = sysport_p->SYSTEMPORT_RDMA.SYSTEMPORT_RDMA_CONTROL;/* Read current register settings */
	v32 |= SYSPORT_RDMA_CTRL_RDMA_EN_M;           /* Enable RDMA */
	sysport_p->SYSTEMPORT_RDMA.SYSTEMPORT_RDMA_CONTROL = v32;

	/* Check if RDMA is ready */
	while (wait_cycles--) {
		v32 = sysport_p->SYSTEMPORT_RDMA.SYSTEMPORT_RDMA_STATUS;
		if ((v32 & (SYSPORT_RDMA_STATUS_RDMA_DISABLED_M |
			    SYSPORT_RDMA_STATUS_DESC_RAM_BUSY_M)) == 0) /* Enabled?*/ {
			return 0;
		}
		udelay(10);
	}

	__logError("Could not %s: 0x%08x, 0x%08x\n", __func__,
		   sysport_p->SYSTEMPORT_RDMA.SYSTEMPORT_RDMA_CONTROL,
		   sysport_p->SYSTEMPORT_RDMA.SYSTEMPORT_RDMA_STATUS);
	return -1;
}

static int sysport_driver_tdma_enable(struct crossbow_priv_t *priv_p)
{
	volatile struct sysport *sysport_p = priv_p->sysport_p;
	volatile u32 v32;
	int wait_cycles = 1000;

	/* Enable TX DMA */
	v32 = sysport_p->SYSTEMPORT_TDMA.SYSTEMPORT_TDMA_CONTROL;/* Read current settings */
	v32 |= SYSPORT_TDMA_CONTROL_TDMA_EN_M;      /* enable TDMA */
	sysport_p->SYSTEMPORT_TDMA.SYSTEMPORT_TDMA_CONTROL = v32;

	/* Check if TDMA is ready */
	while (wait_cycles--) {
		v32 = sysport_p->SYSTEMPORT_TDMA.SYSTEMPORT_TDMA_STATUS;
		if ((v32 & (SYSPORT_TDMA_STATUS_TDMA_DISABLED_M |
			    SYSPORT_TDMA_STATUS_LL_RAM_INIT_BUSY_M)) == 0) /* Enabled?*/ {
			return 0;
		}
		udelay(10);
	}

	__logError("Could not %s: 0x%08x, 0x%08x\n", __func__,
		   sysport_p->SYSTEMPORT_TDMA.SYSTEMPORT_TDMA_CONTROL,
		   sysport_p->SYSTEMPORT_TDMA.SYSTEMPORT_TDMA_STATUS);
	return -1;
}

static void crossbow_driver_sib_enable(struct crossbow_priv_t *priv_p)
{
	CROSSBOW_REG_WRITE(RDS_CONFIG, RDS_CONFIG_EN_MASK);

	CROSSBOW_REG_WRITE(IPA_SIB_CTRL,
			   (IPA_SIB_CTRL_RX_EN_MASK | IPA_SIB_CTRL_TX_EN_MASK));
}

static int sysport_driver_enable(struct crossbow_priv_t *priv_p)
{
	int err = 0;

	err += sysport_driver_rdma_enable(priv_p);

	err += sysport_driver_tdma_enable(priv_p);

	crossbow_driver_sib_enable(priv_p);

	return err;
}

static int sysport_dma_setup(struct crossbow_priv_t *priv_p)
{
	volatile struct sysport *sysport_p = priv_p->sysport_p;
	volatile struct systemport_tdma *tdma_p = &sysport_p->SYSTEMPORT_TDMA;
//    int rdma_pktbuf_size = sysport_driver_next_power2(archer_packet_length_max_g);
	int tdma_index;
	int port_index;
	u32 v32;

	// When FCS in received packets is not being removed in RX MAC, set the following:
	// SYSPORT_RBUF_CTRL_CRC_REPLACE_M (ONLY when BRCM tag is being removed)

	v32 = sysport_p->SYSTEMPORT_RBUF.SYSTEMPORT_RBUF_RBUF_CONTROL;
	v32 &= ~SYSPORT_RBUF_CTRL_4B_ALIGN_M;                 /* Disable 4-Byte IP Alignment */
	sysport_p->SYSTEMPORT_RBUF.SYSTEMPORT_RBUF_RBUF_CONTROL = v32;

	/* RDMA Block Configuration */

	// In Crossbow full offload mode, the RXQ operates in Local Descriptor Ring mode

	v32 = sysport_p->SYSTEMPORT_RDMA.SYSTEMPORT_RDMA_CONTROL;  /* Read Chip Defaults */
	v32 &= ~SYSPORT_RDMA_CTRL_RDMA_EN_M;          /* Disable RDMA */
/* #if defined(CC_CROSSBOW_RSB_RING) */
/*     v32 |= (ARCHER_DMA_RX_DATA_OFFSET */
/*             << SYSPORT_RDMA_CTRL_BUF_DATA_OFFSET_S); */
/* #else */
/*     v32 |= ((ARCHER_DMA_RX_DATA_OFFSET - sizeof(sysport_rsb_t)) */
/*             << SYSPORT_RDMA_CTRL_BUF_DATA_OFFSET_S); */
/* #endif */
	v32 |= SYSPORT_RDMA_CTRL_MPM_EN_M;
	sysport_p->SYSTEMPORT_RDMA.SYSTEMPORT_RDMA_CONTROL = v32;

	/* MPM supports single buffer pool */
	v32 = (CROSSBOW_MPM_BUF_ADDR_TYPE << SYSPORT_RDMA_MPM_CFG_BUF_ADDR_TYPE_S |
			SYSPORT_RDMA_MPM_CFG_ALLOC_FIX_BUF_EN_M |
			(1600 / 64) << SYSPORT_RDMA_MPM_CFG_FIX_BUF_SIZE_S);
	sysport_p->SYSTEMPORT_RDMA.SYSTEMPORT_RDMA_MPM_CFG = v32;

	sysport_p->SYSTEMPORT_RDMA.SYSTEMPORT_RDMA_LOCRAM_DESCRING_SIZE[0] =
		(SYSTEMPORT_RDMA_LOCRAM_DESCRING_SIZE_RING_EN_M |
		 SYSTEMPORT_RDMA_LOCRAM_DESCRING_SIZE_MAX);

//    sysport_p->SYSTEMPORT_RDMA.SYSTEMPORT_RDMA_PKTBUF_SIZE[0] = ilog2(rdma_pktbuf_size);

	/* TDMA Block Configuration */

	tdma_index = 0;

	port_index = 0;

	{
		const int locram_desc_per_txq = (SYSTEMPORT_TDMA_LOCRAM_DESCRING_MAX /
										 SYSTEMPORT_TDMA_DESC_RING_MAX) / 2;
		int queue_mask_lsb = BIT(tdma_index);
		u32 queue_mask = 0;

		{
			int reg_index = tdma_index * 2;

			if (!queue_mask) {
				queue_mask = queue_mask_lsb;
			} else {
				queue_mask <<= 1;
				queue_mask |= queue_mask_lsb;
			}

			if (tdma_p->SYSTEMPORT_TDMA_DESC_RING_PRODUCER_CONSUMER_INDEX[tdma_index]) {
				__logError("TDMA_DESC_RING_PRODUCER_CONSUMER_INDEX is non zero\n");

				return -1;
			}

			tdma_p->SYSTEMPORT_TDMA_DESC_RING_MAX_THRESHOLD[tdma_index] = locram_desc_per_txq;

	priv_p->tdma_ring_p = crossbow_malloc_table(1 << CROSSBOW_TDMA_RING_SIZE_LOG2,
						    sizeof(union crossbow_pd_txq_t));
	if (!priv_p->tdma_ring_p) {
		__logError("Could not allocate TDMA Ring memory\n");

		return -1;
	}

			// ADDR_LO
			tdma_p->SYSTEMPORT_TDMA_DDR_DESC_RING_START[reg_index] =
				(uintptr_t)priv_p->tdma_ring_p;

		// ADDR_HI
		tdma_p->SYSTEMPORT_TDMA_DDR_DESC_RING_START[reg_index + 1] = 0;

			// SIZE_LOG2
			tdma_p->SYSTEMPORT_TDMA_DDR_DESC_RING_SIZE[tdma_index] =
				CROSSBOW_TDMA_RING_SIZE_LOG2;

			// Burst sizes are in 8B units, so min = 4 and max = 8, 16B descriptors
			tdma_p->SYSTEMPORT_TDMA_DDR_DESC_RING_CTRL[tdma_index] = 0x1008;

			tdma_p->SYSTEMPORT_TDMA_DDR_DESC_RING_PUSH_TIMER[tdma_index] = 0x80; // usec

			/* Enable TXQ */
			tdma_p->SYSTEMPORT_TDMA_DESC_RING_CONTROL[tdma_index] =
				SYSPORT_TDMA_DESC_RING_CONTROL_RING_EN_M;
		}

		tdma_p->SYSTEMPORT_TDMA_TIER1_ARBITER_CTRL[port_index] =
			(SYSTEMPORT_TDMA_ARBITER_MODE_RR << SYSTEMPORT_TDMA_TIER1_ARBITER_CTRL_ARB_MODE_S) |
			SYSTEMPORT_TDMA_TIER1_ARBITER_CTRL_IGNORE_CONGESTION_M;

		tdma_p->SYSTEMPORT_TDMA_TIER1_ARBITER_QUEUE_ENABLE[port_index] = queue_mask;
	}

	/* TDMA Control Register */
	v32 = tdma_p->SYSTEMPORT_TDMA_CONTROL;
	v32 &= ~SYSPORT_TDMA_CONTROL_SW_BRCM_TAG_M;
	v32 |= SYSPORT_TDMA_CONTROL_RING_CFG_M;
	v32 |= SYSPORT_TDMA_CONTROL_TPD_16b_EN;
	v32 |= SYSPORT_TDMA_CONTROL_MPM_EN;
	tdma_p->SYSTEMPORT_TDMA_CONTROL = v32;

	tdma_p->SYSTEMPORT_TDMA_MPM_CFG = CROSSBOW_MPM_BUF_ADDR_TYPE;

	{
		volatile struct systemport_tbuf *tbuf_p = &sysport_p->SYSTEMPORT_TBUF;

	tbuf_p->SYSTEMPORT_TBUF_TBUF_CONTROL |= 0x80 << 9;   // Reduce the effective TBUF size from 4k to 2k
	tbuf_p->SYSTEMPORT_TBUF_PKT_RDY_THRESHOLD = 0x40;   // Reduce from 0x80 (2KB) to 0x40 (1KB)
	}

	return sysport_driver_enable(priv_p);
}

static int crossbow_driver_pfr_init(struct crossbow_priv_t *priv_p)
{
	int rxq_index;
	u32 reg;

	// RXQ

	rxq_index = 1;

	{
		struct crossbow_rxq_t *rxq_p = &priv_p->rxq;

	rxq_p->ring_p = crossbow_malloc_table(CROSSBOW_RXQ_SIZE,
					      sizeof(struct crossbow_pd_rxq_t));
	if (!rxq_p->ring_p) {
		__logError("Could not allocate RXQ memory\n");

		return -1;
	}

	CROSSBOW_REG_i_WRITE(PFR_RXQ_DMA_DDR_RING_START_ADDRESS_LOW_0, rxq_index,
			     (uintptr_t)rxq_p->ring_p);

	CROSSBOW_REG_i_WRITE(PFR_RXQ_DMA_DDR_RING_START_ADDRESS_HIGH_0, rxq_index,
			     0);

	CROSSBOW_REG_i_WRITE(PFR_RXQ_DMA_DDR_DESCRIPTOR_RING_SIZE_0, rxq_index,
			     CROSSBOW_RXQ_SIZE_LOG2);

	CROSSBOW_REG_i_WRITE(PFR_RXQ_DMA_DDR_DESCRIPTOR_RING_WRITE_PUSH_TIMER_CONTROL_0,
			     rxq_index, 100); // usec

		reg = PFR_RXQ_DMA_DESCRIPTOR_RING_CONTROL_i_RING_EN_MASK;

		CROSSBOW_REG_i_WRITE(PFR_RXQ_DMA_DESCRIPTOR_RING_CONTROL_0, rxq_index, reg);

		if (!rxq_index) {
			rxq_p->PFR_RXQ_DDR_RING_PRODUCER_INDEX =
				CROSSBOW_REG_POINTER(PFR_RXQ_DDR_RING_PRODUCER_INDEX_0);

			rxq_p->PFR_RXQ_DDR_RING_CONSUMER_INDEX =
				CROSSBOW_REG_POINTER(PFR_RXQ_DDR_RING_CONSUMER_INDEX_0);
		} else {
			rxq_p->PFR_RXQ_DDR_RING_PRODUCER_INDEX =
				CROSSBOW_REG_POINTER(PFR_RXQ_DDR_RING_PRODUCER_INDEX_1);

			rxq_p->PFR_RXQ_DDR_RING_CONSUMER_INDEX =
				CROSSBOW_REG_POINTER(PFR_RXQ_DDR_RING_CONSUMER_INDEX_1);
		}
	}

	CROSSBOW_REG_READ(PFR_CONTROL, &reg);
	reg |= PFR_CONTROL_PFR_EN_MASK;
	CROSSBOW_REG_WRITE(PFR_CONTROL, reg);

	return 0;
}

static int crossbow_driver_tam_init(struct crossbow_priv_t *priv_p)
{
	struct crossbow_txq_t *txq_p = &priv_p->txq;
	int tm_txq_index;

	tm_txq_index = 0;

	{
		CROSSBOW_REG_i_WRITE(TAM_TM_TXQ_DDR_DESC_RING_WR_PUSH_TIMERi_ARRAY_BASE,
				     tm_txq_index, 100); // usec

		CROSSBOW_REG_i_WRITE(TAM_TM_TXQ_DESC_RING_CTRLi_ARRAY_BASE,
				     tm_txq_index,
				     (2 << TAM_TM_TXQ_DESC_RING_CTRLi_SYSRAM_RING_ADMISSION_CTRL_SHIFT) |
				     TAM_TM_TXQ_DESC_RING_CTRLi_RING_EN_MASK);
	}

	txq_p->ring_p = crossbow_malloc_table(CROSSBOW_TXQ_SIZE,
					      sizeof(union crossbow_pd_txq_t));
	if (!txq_p->ring_p) {
		__logError("Could not allocate TXQ memory\n");

		return -1;
	}

	CROSSBOW_REG_WRITE(TAM_TXQ_DDR_DESC_RING_START_ADDRESS_LOW,
			   (uintptr_t)txq_p->ring_p);

	CROSSBOW_REG_WRITE(TAM_TXQ_DDR_DESC_RING_START_ADDRESS_HIGH,
			   0);

	CROSSBOW_REG_WRITE(TAM_TXQ_DDR_DESC_RING_SIZE, CROSSBOW_TXQ_SIZE_LOG2);

	// FIXME
	CROSSBOW_REG_WRITE(TAM_TXQ_DDR_DESC_RING_RD_PUSH_TIMER, 100); // usec

	CROSSBOW_REG_WRITE(TAM_ATXQ_DESC_RING_CTRL,
			   TAM_ATXQ_DESC_RING_CTRL_RING_EN_MASK);

	CROSSBOW_REG_WRITE(TAM_CONFIG, TAM_CONFIG_TAM_EN_MASK);

	return 0;
}

static int crossbow_driver_rcq_init(struct crossbow_priv_t *priv_p)
{
	volatile struct sysport *sysport_p = priv_p->sysport_p;
	volatile struct systemport_tdma *tdma_p = &sysport_p->SYSTEMPORT_TDMA;
	struct crossbow_rcq_t *rcq_p = &priv_p->rcq;

	rcq_p->ring_p = crossbow_malloc_table(CROSSBOW_RCQ_SIZE,
					      sizeof(union crossbow_pd_recycle_t));
	if (!rcq_p->ring_p) {
		__logError("Could not allocate RCQ memory\n");

		return -1;
	}

	tdma_p->SYSTEMPORT_TDMA_RRING_ADDR_LO = (uintptr_t)rcq_p->ring_p;
	tdma_p->SYSTEMPORT_TDMA_RRING_ADDR_HI = 0;
	tdma_p->SYSTEMPORT_TDMA_RRING_SIZE = CROSSBOW_RCQ_SIZE_LOG2;
	tdma_p->SYSTEMPORT_TDMA_RRING_WR_PUSH_TIMER = 100;
	tdma_p->SYSTEMPORT_TDMA_RRING_CTRL = SYSTEMPORT_TDMA_RRING_CTRL_RING_EN_M;

	rcq_p->SYSTEMPORT_TDMA_RRING_PRODUCER_INDEX = &tdma_p->SYSTEMPORT_TDMA_RRING_PRODUCER_INDEX;
	rcq_p->SYSTEMPORT_TDMA_RRING_CONSUMER_INDEX = &tdma_p->SYSTEMPORT_TDMA_RRING_CONSUMER_INDEX;

	return 0;
}

static int crossbow_driver_cm7_construct(struct crossbow_priv_t *priv_p)
{
	int cm7_index;
	u32 reg;

	// Configure one CM7 at a time
	CROSSBOW_REG_WRITE(ACM7C_CONTROL_SELECT, 0);

	CROSSBOW_REG_READ(ACM7C_R2AHBS_BRIDGE_CONTROL, &reg);
	reg &= ~ACM7C_R2AHBS_BRIDGE_CONTROL_AHBS_BCAST_EN_MASK;
	CROSSBOW_REG_WRITE(ACM7C_R2AHBS_BRIDGE_CONTROL, reg);

	// CM7 MPM Interface
//    CROSSBOW_REG_WRITE(ACM7C_MPMB_CTRL, (0x1 << mpm_get_bcm_pkt_size_buf_pool_id()));

	for (cm7_index = 0; cm7_index < CROSSBOW_CM7_CORE_MAX; ++cm7_index) {
		volatile u32 *itcm_mem_p = (!cm7_index) ?
			CROSSBOW_REG_POINTER(CM7_0_ITCM_MEM_START) :
			CROSSBOW_REG_POINTER(CM7_1_ITCM_MEM_START);
		volatile u32 *dtcm_mem_p =
			CROSSBOW_HOST_DTCM_MEM_START(cm7_index);
		volatile union crossbow_dtcm_debug_t *dtcm_debug_p =
			CROSSBOW_HOST_DTCM_DEBUG(cm7_index);
		int timeout = 1000;
		const u32 *cm7_bin_p;
		int cm7_bin_size;
		int i;

		if (!cm7_index) {
			cm7_bin_size = sizeof(crossbow_cm7_0_bin);
			cm7_bin_p = crossbow_cm7_0_bin;
		} else {
			cm7_bin_size = sizeof(crossbow_cm7_1_bin);
			cm7_bin_p = crossbow_cm7_1_bin;
		}

		if (cm7_bin_size > CROSSBOW_ITCM_SIZE) {
			__logError("CM7[%d] Image: %uB > %luB", cm7_index,
				   cm7_bin_size, CROSSBOW_ITCM_SIZE);

			return -1;
		}

		printf("Loading CM7[%d] Image\n", cm7_index);

		// De-assert CM7 reset
		CROSSBOW_REG_i_READ(ACM7C_CONTROL_0, cm7_index, &reg);
		reg |= ACM7C_CONTROL_i_nPORESET_MASK;
		CROSSBOW_REG_i_WRITE(ACM7C_CONTROL_0, cm7_index, reg);

	// Initialize ITCM
	for (i = 0; i < (cm7_bin_size / 4); ++i)
		itcm_mem_p[i] = cm7_bin_p[i];

	// Initialize DTCM
	for (i = 0; i < (CROSSBOW_DTCM_SIZE / 4); ++i)
		dtcm_mem_p[i] = 0;

	// FIXME

	/* ret = crossbow_print_init(); */
	/* if (ret) */
	/* { */
	/*     return ret; */
	/* } */

	// Enable CM7
	CROSSBOW_REG_i_READ(ACM7C_CONTROL_0, cm7_index, &reg);
	reg &= ~ACM7C_CONTROL_i_CPUWAIT_MASK;
	CROSSBOW_REG_i_WRITE(ACM7C_CONTROL_0, cm7_index, reg);

	do {
		udelay(1);
	} while (!dtcm_debug_p->size_of_dtcm && --timeout);

	if (!timeout) {
		__logError("CM7[%d] Initialization Timeout", cm7_index);

		return -1;
	}

	printf("CM7[%d] Initialized (DTCM %uB, ITCM %uB)\n",
	       cm7_index, dtcm_debug_p->size_of_dtcm, cm7_bin_size);
	}

	return 0;
}

#if defined(CONFIG_BCM6765) || defined(CONFIG_BCM6766)
static uintptr_t sf2_reg_base;
#define SWITCH_SIB_TX_CONTROL_REG  (sf2_reg_base + 0xC04)
#define SIB_TX_CONTROL_REMOVE_CRC  0x1
#endif

void crossbow_sf2_base_init(uintptr_t reg_base)
{
	sf2_reg_base = reg_base;
}

static void crossbow_driver_hw_fcs_init(struct crossbow_priv_t *priv_p)
{
	volatile struct sysport *sysport_p = priv_p->sysport_p;
	volatile u32 *sib_tx_control_p = (volatile u32 *)
		SWITCH_SIB_TX_CONTROL_REG;
	u32 reg;

	printf("\n\tsf2_reg_base = 0x%lx\n\n", sf2_reg_base);

	reg = *sib_tx_control_p;
	reg |= SIB_TX_CONTROL_REMOVE_CRC;
	*sib_tx_control_p = reg;

	reg = sysport_p->SYSTEMPORT_RBUF.SYSTEMPORT_RBUF_RBUF_CONTROL;
	reg &= ~SYSPORT_RBUF_CTRL_CRC_REPLACE_M;
	sysport_p->SYSTEMPORT_RBUF.SYSTEMPORT_RBUF_RBUF_CONTROL = reg;

	reg = sysport_p->SYSTEMPORT_RXCHK.SYSTEMPORT_RXCHK_CONTROL;
	reg &= ~SYSPORT_RXCHK_CONTROL_SKIP_FCS_M;
	sysport_p->SYSTEMPORT_RXCHK.SYSTEMPORT_RXCHK_CONTROL = reg;

	CROSSBOW_REG_READ(PFR_RXQ_TO_TXQ_STATUS, &reg);
	reg |= PFR_RXQ_TO_TXQ_STATUS_APPEND_CRC_MASK;
	CROSSBOW_REG_WRITE(PFR_RXQ_TO_TXQ_STATUS, reg);

	CROSSBOW_REG_READ(PFR_ACQ_TO_TXQ_STATUS, &reg);
	reg |= PFR_ACQ_TO_TXQ_STATUS_APPEND_CRC_MASK;
	CROSSBOW_REG_WRITE(PFR_ACQ_TO_TXQ_STATUS, reg);
}

static int crossbow_driver_datapath_init(struct crossbow_priv_t *priv_p)
{
	u32 reg;
	int timeout;
	int ret;

#if defined(CONFIG_BCM6765)
	CROSSBOW_REG_WRITE(CNP_TOP_MISC_CONFIG, 0);
#endif

	/******************** PDP ********************/

	// All PDP registers must be initialized before INIT

	timeout = 100;
	CROSSBOW_REG_WRITE(PDP_INIT, 1);
	do {
		udelay(10);
		CROSSBOW_REG_READ(PDP_INIT, &reg);
	} while (reg && --timeout);

	if (!timeout) {
		__logError("PDP_INIT timeout");

		return -1;
	}

	CROSSBOW_REG_READ(PDP_CONTROL, &reg);
	reg |= PDP_CONTROL_PDP_EN_MASK;
	CROSSBOW_REG_WRITE(PDP_CONTROL, reg);

	/******************** PFR ********************/

	ret = crossbow_driver_pfr_init(priv_p);
	if (ret)
		return ret;

	/******************** TAM ********************/

	ret = crossbow_driver_tam_init(priv_p);
	if (ret)
		return ret;

	/******************** Recycle Ring ********************/

	ret = crossbow_driver_rcq_init(priv_p);
	if (ret)
		return ret;

	/******************** UBUS ********************/

#if defined(CONFIG_BCM6765)
	CROSSBOW_REG_READ(UBUS_ACCESS_RD_DST_BACKPRESSURE_EN, &reg);
	reg &= ~BIT(22); // Disable backpressure to SGDMA_rd client
	CROSSBOW_REG_WRITE(UBUS_ACCESS_RD_DST_BACKPRESSURE_EN, reg);
#endif

	/******************** MPM ********************/

	CROSSBOW_REG_WRITE(CNP_COMMON_RX_BUFFER_CONTROL, 0);

	CROSSBOW_REG_WRITE(CNP_COMMON_MPM_GLOBAL_CONFIG,
			   CROSSBOW_MPM_BUF_ADDR_TYPE);

	/******************** CM7 ********************/

	ret = crossbow_driver_cm7_construct(priv_p);
	if (ret)
		return ret;

	/******************** Other ********************/

	crossbow_driver_hw_fcs_init(priv_p);

	return 0;
}

static int crossbow_init(struct udevice *dev)
{
	struct crossbow_priv_t *priv_p = dev_get_priv(dev);

	if (!priv_p->init) {
		int ret;

		ret = sysport_dma_setup(priv_p);
		if (ret)
			return ret;

		ret = crossbow_driver_datapath_init(priv_p);
		if (ret)
			return ret;

		ETHSW_OPEN(priv_p->ethsw_devp, priv_p->ethsw_ops);

		printf("Crossbow Driver Initialized\n");
	}

	priv_p->init++;

	return 0;
}

/**********************************************************************************
 *
 * Data Path
 *
 **********************************************************************************/

#define CROSSBOW_QUEUE_INDEX(_index, _ring_size)        \
	((_index) & ((_ring_size) - 1))

/*******************************************************************
 *
 * RXQ
 *
 *******************************************************************/

static inline void crossbow_rxq_update(struct crossbow_rxq_t *rxq_p)
{
	mb(); /* Ensure all previous memory operations complete before updating index */

	*rxq_p->PFR_RXQ_DDR_RING_CONSUMER_INDEX = rxq_p->consumer_index;
}

static inline u16 crossbow_rxq_avail_pds(struct crossbow_rxq_t *rxq_p)
{
	u16 hw_p_index = (u16)(*rxq_p->PFR_RXQ_DDR_RING_PRODUCER_INDEX);
	u16 sw_c_index = rxq_p->consumer_index;
	u16 avail_pds = hw_p_index - sw_c_index;

	return avail_pds;
}

static int crossbow_rxq_read(struct udevice *dev, int flags, uchar **packet_pp)
{
	struct crossbow_priv_t *priv_p = dev_get_priv(dev);
	struct crossbow_rxq_t *rxq_p = &priv_p->rxq;

	if (unlikely(!rxq_p->avail_pds))
		rxq_p->avail_pds = crossbow_rxq_avail_pds(rxq_p);

	if (likely(rxq_p->avail_pds)) {
		int consumer_index = CROSSBOW_QUEUE_INDEX(rxq_p->consumer_index++,
							  CROSSBOW_RXQ_SIZE);
		volatile struct crossbow_pd_rxq_t *rxq_pd_p = &rxq_p->ring_p[consumer_index];
		u8 *packet_p;
		int length;

		crossbow_dcache_invalidate(rxq_pd_p, sizeof(struct crossbow_pd_rxq_t));

		packet_p = (u8 *)(uintptr_t)(rxq_pd_p->address);
		length = rxq_pd_p->length;

		rxq_p->avail_pds--;

		crossbow_rxq_update(rxq_p);

#if defined(CROSSBOW_DEBUG)
		{
			static int receive_count;
			int i;

			printf("RECV[%d]: %p, %d\n", receive_count, packet_p, length);

			receive_count++;

			for (i = 0; i < length; ++i) {
				if (i && !(i % 16))
					printf("\n");

				printf("%02x ", packet_p[i]);
			}
			printf("\n");
		}
#endif
		*packet_pp = packet_p;

		return length;
	}

	return -1;
}

static int crossbow_free_pkt(struct udevice *dev, uchar *packet, int length)
{
	if (packet) {
		struct crossbow_priv_t *priv_p = dev_get_priv(dev);

		priv_p->mpm_ops->free(priv_p->mpm_dev, packet);

#if defined(CROSSBOW_DEBUG)
		printf("FREE: %p, %d\n", packet, length);
#endif
	}

	return 0;
}

/*******************************************************************
 *
 * TXQ
 *
 *******************************************************************/

#define CROSSBOW_TXQ_STATUS_HOST                                \
	(PD_STS_TX_SOP | PD_STS_TX_EOP | PD_STS_TX_APP_CRC |       \
		 PD_STS_TX_BTAG(BTAG_NO_ACTION))

static inline u16 crossbow_txq_level(struct crossbow_priv_t *priv_p)
{
	struct crossbow_txq_t *txq_p = &priv_p->txq;
	volatile u32 *reg_p =
		CROSSBOW_REG_POINTER(TAM_TXQ_DDR_DESC_RING_CONSUMER_INDEX);
	u16 hw_c_index = (u16)(*reg_p);
	u16 sw_p_index = txq_p->producer_index;
	u16 level = sw_p_index - hw_c_index;

	return level;
}

static inline u16 crossbow_txq_free_pds(struct crossbow_priv_t *priv_p)
{
	struct crossbow_txq_t *txq_p = &priv_p->txq;

	if (unlikely(!txq_p->free_pds))
		txq_p->free_pds = CROSSBOW_TXQ_SIZE - crossbow_txq_level(priv_p);

	return txq_p->free_pds;
}

static inline void crossbow_txq_update(struct crossbow_priv_t *priv_p)
{
	struct crossbow_txq_t *txq_p = &priv_p->txq;

	wmb(); /* Ensure descriptor writes complete before updating producer index */

	CROSSBOW_REG_WRITE(TAM_TXQ_DDR_DESC_RING_PRODUCER_INDEX,
			   txq_p->producer_index);
}

static int crossbow_txq_write(struct udevice *dev, void *buffer, int length)
{
	struct crossbow_priv_t *priv_p = dev_get_priv(dev);
	struct crossbow_txq_t *txq_p = &priv_p->txq;

	if (likely(crossbow_txq_free_pds(priv_p))) {
		void *mpm_buffer_p;
		union crossbow_pd_txq_t txq_pd;

		mpm_buffer_p = priv_p->mpm_ops->alloc(priv_p->mpm_dev);
		if (mpm_buffer_p == MPM_BUFFER_INVALID) {
			__logError("Could not allocate MPM Buffer");

			return -1;
		}

#if defined(CROSSBOW_DEBUG)
		printf("XMIT: %p, %d\n", mpm_buffer_p, length);
#endif
		memcpy(mpm_buffer_p, buffer, length);

		crossbow_dcache_flush_invalidate(mpm_buffer_p, length);

		txq_pd.address = (uintptr_t)mpm_buffer_p;

		txq_pd.address_hi = 0;
		txq_pd.status = CROSSBOW_TXQ_STATUS_HOST;
		txq_pd.data_length = length;

		txq_pd.u64[1] = 0;

		txq_pd.cmdlist_index = CROSSBOW_PD_CMDLIST_INDEX_INVALID;
		txq_pd.mpm_data_free = 1;

		txq_pd.src_queue_type = 1; // CROSSBOW_PD_QUEUE_TYPE_TXQ;

	{
		int producer_index = CROSSBOW_QUEUE_INDEX(txq_p->producer_index++,
							  CROSSBOW_TXQ_SIZE);
		volatile union crossbow_pd_txq_t *txq_pd_p =
			&txq_p->ring_p[producer_index];

		txq_pd_p->u64[0] = txq_pd.u64[0];
		txq_pd_p->u64[1] = txq_pd.u64[1];

		wmb(); /* Ensure descriptor write completes before cache flush */

		crossbow_dcache_flush(txq_pd_p, sizeof(union crossbow_pd_txq_t));
		}

		crossbow_txq_update(priv_p);

		txq_p->free_pds--;

		return 0;
	}

	return -1;
}

/**********************************************************************************
 *
 * U-Boot
 *
 **********************************************************************************/

static void crossbow_halt(struct udevice *dev)
{
}

static int crossbow_read_rom_mac(struct udevice *dev)
{
	u8 mac_addr[6] = {0x02, 0x10, 0x00, 0x00, 0x00, 0x01};
	u8 mac_temp[6];

	if (!eth_env_get_enetaddr("ethaddr", mac_temp))
		eth_env_set_enetaddr("ethaddr", mac_addr);

	return 0;
}

static const struct eth_ops crossbow_ops = {
	.start = crossbow_init,
	.send = crossbow_txq_write,
	.recv = crossbow_rxq_read,
	.free_pkt = crossbow_free_pkt,
	.stop = crossbow_halt, // OK
	.read_rom_hwaddr = crossbow_read_rom_mac, // OK
};

static int crossbow_remove(struct udevice *dev)
{
	struct crossbow_priv_t *priv_p = dev_get_priv(dev);

	printf("Crossbow remove: resetting...\n");

	ETHSW_CLOSE(priv_p->ethsw_devp, priv_p->ethsw_ops);

	pmc_sysport_reset_system_port(0);

	return 0;
}

static int crossbow_probe(struct udevice *dev)
{
	struct crossbow_priv_t *priv_p = dev_get_priv(dev);
	struct resource res;
	int ret;

	printf("Crossbow probe: starting\n");

	memset(priv_p, 0, sizeof(struct crossbow_priv_t));

	ret = dev_read_resource_byname(dev, "crossbow-cnp", &res);
	if (ret) {
		dev_err(dev, "Could not dev_read_resource_byname crossbow-cnp (%d)\n", ret);
		return ret;
	}
	priv_p->cnp_p = devm_ioremap(dev, res.start, resource_size(&res));

	ret = dev_read_resource_byname(dev, "crossbow-natc", &res);
	if (ret) {
		dev_err(dev, "Could not dev_read_resource_byname crossbow-natc (%d)\n", ret);
		return ret;
	}
	priv_p->natc_p = devm_ioremap(dev, res.start, resource_size(&res));

	ret = dev_read_resource_byname(dev, "crossbow-cm7", &res);
	if (ret) {
		dev_err(dev, "Could not dev_read_resource_byname crossbow-cm7 (%d)\n", ret);
		return ret;
	}
	priv_p->cm7_p = devm_ioremap(dev, res.start, resource_size(&res));

	ret = dev_read_resource_byname(dev, "crossbow-sysport", &res);
	if (ret) {
		dev_err(dev, "Could not dev_read_resource_byname crossbow-sysport (%d)\n", ret);
		return ret;
	}
	priv_p->sysport_p = devm_ioremap(dev, res.start, resource_size(&res));

	ETHSW_PROBE(dev, priv_p->ethsw_devp, priv_p->ethsw_ops);

	ret = uclass_get_device_by_name(UCLASS_MPM, "mpm", &priv_p->mpm_dev);
	if (ret) {
		dev_err(dev, "Could not uclass_get_device UCLASS_MPM (%d)\n", ret);
		return ret;
	}

	priv_p->mpm_ops = dev_get_driver_ops(priv_p->mpm_dev);

	if (!priv_p->mpm_ops) {
		dev_err(dev, "Could not dev_get_driver_ops MPM\n");
		return -1;
	}

#if defined(CONFIG_BCMBCA_PMC_SYSPORT)
	pmc_sysport_power_up();
#endif

	printf("Crossbow probe: done\n");

	return 0;
}

static const struct udevice_id bcmbca_crossbow_match_ids[] = {
	{ .compatible = "brcm,crossbow" },
	{ }
};

U_BOOT_DRIVER(bcmbca_crossbow) = {
	.name = "bcmbca_crossbow",
	.id	= UCLASS_ETH,
	.of_match = bcmbca_crossbow_match_ids,
	.flags = DM_REMOVE_ACTIVE_ALL,
	.probe = crossbow_probe,
	.remove = crossbow_remove,
	.ops = &crossbow_ops,
	.priv_auto = sizeof(struct crossbow_priv_t),
	.plat_auto = sizeof(struct eth_pdata)
};
