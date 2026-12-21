// SPDX-License-Identifier: GPL-2.0+
/*
 *    Copyright 2020 Broadcom Ltd.
 *    Ido Brezel <ido.brezel@broadcom.com>
 */

#include <linux/errno.h>
#include <linux/delay.h>
#include <linux/if_ether.h>
#include <linux/dma-mapping.h>
#include <asm/io.h>
#include "bcmbca_xrdp_api.h"
#include "rdd_data_structures.h"

/* Define PD_EG_TYPE_PSRAM_AGG for GEN100 chips */
#if defined(XRDP_SBPM) && defined(GEN100)
#define PD_EG_TYPE_PSRAM_AGG 1
#endif

#define cfe_core_runner_image 0
#define IMAGE_0_CFE_CORE_CPU_TX_THREAD_NUMBER 1

// #define DEBUG_DUMP_PACKET

#define INV_RANGE(_addr, _size) do { \
	unsigned long __a = (unsigned long)(_addr); \
	invalidate_dcache_range(__a, __a + (_size)); \
} while (0)

#define FLUSH_RANGE(_addr, _size) do { \
	unsigned long __a = (unsigned long)(_addr); \
	flush_dcache_range(__a, __a + (_size)); \
} while (0)

typedef struct {
	union {
		struct {
			u32 word0;
			u32 word1;
		};
		struct {
			u32 reserved0:14;
			u32 fpm_idx:18;
			u32 reserved2:1;
			u32 is_chksum_verified:1;
			u32 packet_length:14;
			u32 abs:1;
			u32 reserved1:15;
		} fpm;
		struct {
			u32 reserved0:14;
			u32 bn0:18;
			u32 reserved2:1;
			u32 is_chksum_verified:1;
			u32 packet_length:14;
			u32 abs:1;
			u32 reserved1:15;
		} sbpm;
	};
	union {
		u32 word2;
		struct {
			u32 reason:6;
			u32 data_offset:7;
			u32 reserved3:12;
			u32 source_port:5; /* LAN */
			u32 reserved7:1;
			u32 is_src_lan:1;
		} lan;
	};
	u32 word3;
} CPU_RX_DESCRIPTOR;

struct cpu_rx_params {
	u8 *data_ptr;
	u8 data_offset;
	u16 packet_size;
	u16 reason;
	u16 src_bridge_port;
};

static int idx;

#if defined(CONFIG_BCM6858) || defined(GEN100)
static void fix_bbh_rx_index(struct cpu_rx_params *rx_params)
{
#if defined(CONFIG_BCM6858)
	/* flowid swaps rx bbh; until we re-generate datapath, swap it here.. */
	if (rx_params->src_bridge_port == 0)
		rx_params->src_bridge_port = 4;
	else if (rx_params->src_bridge_port == 4)
		rx_params->src_bridge_port = 0;
#elif defined(GEN100)
	switch (rx_params->src_bridge_port) {
	case 0:
		rx_params->src_bridge_port = 0;
		break;
	case 1:
		rx_params->src_bridge_port = 1;
		break;
	case 2:
		rx_params->src_bridge_port = 2;
		break;
	case 3:
		rx_params->src_bridge_port = 3;
		break;
	case 4:
		rx_params->src_bridge_port = 4;
		break;
	case 5:
		rx_params->src_bridge_port = 1;
		break;
	}
#endif
}
#endif

#ifdef XRDP_DIRECT
static int cpu_ring_read_packet(u32 ring_id,
				struct cpu_rx_params *rx_params)
{
	CPU_RX_DESCRIPTOR rx_desc;
	u32 *desc_addr = (u32 *)RDD_SRAM_PD_FIFO_PTR(0);
#if !defined(GEN100)
	volatile void *last_read_idx_ptr = RDD_CPU_RX_LAST_READ_INDEX_PTR(0);
#endif
	u8 *rx_buffer;

	rx_params->reason = 0;
	rx_params->packet_size = 0;

	desc_addr += idx;
#if defined(GEN100)
	/* GEN100 doesn't need byte swapping */
	rx_desc.word0 = readl(desc_addr);
	rx_desc.word2 = readl(desc_addr + 2);
	rx_desc.word3 = readl(desc_addr + 3);
	rx_desc.word1 = readl(desc_addr + 1);
#else
	rx_desc.word2 = swap4bytes(readl(desc_addr + 2));
	rx_desc.word3 = swap4bytes(readl(desc_addr + 3));
	rx_desc.word1 = swap4bytes(readl(desc_addr + 1));
	rx_desc.word0 = swap4bytes(readl(desc_addr));
#endif

#if defined(GEN100)
	if (rx_desc.word0 == 0)
		return -ENOSR;
#else
	if (rx_desc.word2 == 0 || rx_desc.word1 == 0)
		return -ENOSR;
#endif

	/* The place of data_ofset is the same in all structures in this union
	 * we could use any
	 */
	rx_params->data_offset = rx_desc.lan.data_offset;
	rx_params->packet_size = rx_desc.fpm.packet_length;
	rx_params->src_bridge_port = rx_desc.lan.source_port;

#if defined(GEN100)
	fix_bbh_rx_index(rx_params);
#endif

	rx_params->reason = (u16)rx_desc.lan.reason;

#if defined(GEN100)
	/* GEN100: rx_desc.word0 is the physical buffer pointer in PSRAM */
	rx_buffer = (u8 *)((unsigned long)rx_desc.word0);
	INV_RANGE(rx_buffer, rx_params->packet_size + rx_params->data_offset);
	memcpy(rx_params->data_ptr, rx_buffer, rx_params->packet_size + rx_params->data_offset);

	/* Clear descriptor entries after reading - order is important */
	writel(0, desc_addr + 1);
	writel(0, desc_addr + 2);
	writel(0, desc_addr + 3);
	writel(0, desc_addr);
	/* Note: For GEN100, idx is not updated - firmware manages the ring */
#else
	rx_buffer = (u8 *)((unsigned long)rx_desc.word0);
	INV_RANGE(rx_buffer, rx_params->packet_size + rx_params->data_offset);
	memcpy(rx_params->data_ptr, rx_buffer, rx_params->packet_size + rx_params->data_offset);

	MWRITE_16(last_read_idx_ptr, ((uintptr_t)desc_addr & 0xffff));
	idx = (idx + 4) % (RDD_SRAM_PD_FIFO_SIZE * 4);
#endif

	return 0;
}
#else /* if defined(XRDP_SBPM) */
static int GetPdFromRamFifo(u32 *word0, u32 *word1, u32 *word2,
			    u32 *word3)
{
	u32 *desc_addr = (u32 *)RDD_SRAM_PD_FIFO_PTR(0);

	INV_RANGE((uintptr_t)desc_addr, (64 * 16));

	desc_addr += idx;
	*word1 = swap4bytes(readl(desc_addr + 1));
	*word0 = swap4bytes(readl(desc_addr));
	*word2 = swap4bytes(readl(desc_addr + 2));
	*word3 = swap4bytes(readl(desc_addr + 3));

	if (*word1 == 0)
		return -1;

	writel(0, desc_addr + 3);
	writel(0, desc_addr + 2);
	writel(0, desc_addr);
	writel(0, desc_addr + 1);
	idx = (idx + 4) % (RDD_SRAM_PD_FIFO_SIZE * 4);

	return 0;
}

static int cpu_ring_read_packet(u32 ring_id,
				struct cpu_rx_params *rx_params)
{
	CPU_RX_DESCRIPTOR rx_desc;

	rx_params->reason = 0;
	rx_params->packet_size = 0;
	if (GetPdFromRamFifo(&rx_desc.word0, &rx_desc.word1, &rx_desc.word2,
			     &rx_desc.word3)) {
		return -ENOSR;
	}

	/* The place of data_ofset is the same in all structures in this union
	 * we could use any
	 */
	rx_params->data_offset = rx_desc.lan.data_offset;
	rx_params->packet_size = rx_desc.fpm.packet_length;
	rx_params->src_bridge_port = rx_desc.lan.source_port;
	rx_params->reason = (u16)rx_desc.lan.reason;

	if (drv_sbpm_copy_list(rx_desc.sbpm.bn0, rx_params->data_ptr)) {
		printf("copy sbpm failed\n");
		return -ENOSR;
	}

	if (drv_sbpm_free_list(SBPM_TYPE_INGRESS, rx_desc.sbpm.bn0)) {
		printf("free sbpm failed\n");
		return -ENOSR;
	}

#if defined(CONFIG_BCM6858) || defined(GEN100)
	fix_bbh_rx_index(rx_params);
#endif

	return 0;
}
#endif

#ifdef XRDP_BBH_PER_LAN_PORT
#define EGRESS_COUNTER_SIZE 8
#else
#define EGRESS_COUNTER_SIZE 1
#endif

static volatile void *bbh_pd_table;
#if !defined(GEN100)
static void *counters_table;
#endif
static volatile void *bb_dest_table;
static u8 bbh_ingress_counter[16];


#define RDD_CPU_TX_MAX_ITERS	2
#define RDD_CPU_TX_ITER_DELAY	 1000
#define RDD_CPU_TX_MAX_BUF_SIZE 2048


#if defined(CONFIG_BCM6888) || defined(CONFIG_BCM68880)
u32 tx_bb_id_map[] = {BB_ID_TX_LAN_2, BB_ID_TX_LAN_2, BB_ID_TX_LAN_2,
	       BB_ID_TX_LAN_2, BB_ID_TX_LAN_1, BB_ID_TX_LAN,
	       BB_ID_TX_LAN, BB_ID_TX_LAN_1, BB_ID_TX_LAN_1,
	       BB_ID_TX_LAN_1, BB_ID_TX_LAN_1, BB_ID_TX_LAN_1,
	       BB_ID_TX_LAN_2, BB_ID_TX_LAN, BB_ID_TX_LAN_2,
	       BB_ID_TX_LAN_2, BB_ID_TX_PON_ETH_PD};
u32 tx_port_index_map[] = {0, 1, 2, 3, 0, 0, 1, 1, 2, 3, 4, 5, 4, 2, 5,
		6, 0};
#elif defined(CONFIG_BCM6837)
u32 tx_bb_id_map[] = {BB_ID_TX_LAN, BB_ID_TX_LAN, BB_ID_TX_LAN,
	       BB_ID_TX_LAN, BB_ID_TX_LAN, BB_ID_TX_LAN_1,
	       BB_ID_TX_LAN_1, BB_ID_TX_LAN_1, BB_ID_TX_LAN_1,
	       BB_ID_TX_LAN_2, BB_ID_TX_LAN_2, BB_ID_TX_LAN_2,
	       BB_ID_TX_LAN_2, BB_ID_TX_PON_ETH_PD};
u32 tx_port_index_map[] = {0, 1, 2, 3, 4, 0, 1, 2, 3, 0, 1, 2, 3, 0};
#elif defined(CONFIG_BCM68565B0)
u32 tx_bb_id_map[] = {BB_ID_TX_LAN, BB_ID_TX_LAN, BB_ID_TX_LAN, BB_ID_TX_LAN,
		       BB_ID_TX_LAN, BB_ID_TX_LAN, BB_ID_TX_LAN, BB_ID_TX_PON_ETH_PD};
u32 tx_port_index_map[] = {0, 1, 2, 3, 4, 5, 6, 0};
#elif defined(CONFIG_BCM68375) || defined(CONFIG_BCM68565)
u32 tx_bb_id_map[] = {BB_ID_TX_LAN_2, BB_ID_TX_LAN, BB_ID_TX_LAN_1,
	       BB_ID_TX_LAN, BB_ID_TX_LAN,
	       BB_ID_TX_LAN_2, BB_ID_TX_LAN_2, BB_ID_TX_PON_ETH_PD};

u32 tx_port_index_map[] = {4, 1, 1, 0, 2, 5, 6, 0};
#elif defined(CONFIG_BCM4918)
u32 tx_bb_id_map[] = {BB_ID_TX_LAN_2, BB_ID_TX_LAN, BB_ID_TX_LAN_1,
	       BB_ID_TX_LAN, BB_ID_TX_LAN, BB_ID_TX_LAN_2};
u32 tx_port_index_map[] = {0, 0, 0, 2, 1, 1};
#elif defined(CONFIG_BCM68850)
u32 tx_bb_id_map[] = {BB_ID_BBHTX0_EGRNNI0_EGRESS0_HALF0_ID,
	BB_ID_BBHTX0_EGRNNI0_EGRESS0_HALF0_ID,
	BB_ID_BBHTX0_EGRNNI0_EGRESS0_HALF0_ID,
	BB_ID_BBHTX0_EGRNNI0_EGRESS0_HALF0_ID,
	BB_ID_BBHTX0_EGRNNI0_EGRESS0_HALF0_ID};
u32 tx_port_index_map[] = {0, 1, 2, 3, 4, 1};
#endif

static inline u32 __rdd_cpu_tx_get_bb_id(u8 tx_port)
{
#if defined(GEN100)
	return BB_ID_TX_LAN + (tx_port_index_map[tx_port] << 9);
#else
#if defined(CONFIG_BCM6858)
	u32 tx_map[] = {BB_ID_TX_BBH_0, BB_ID_TX_BBH_1, BB_ID_TX_BBH_2,
	BB_ID_TX_BBH_3, BB_ID_TX_BBH_4, BB_ID_TX_BBH_5, BB_ID_TX_BBH_6};

	if (tx_port < sizeof(tx_map)/sizeof(tx_map[0]))
		return tx_map[tx_port];

	return tx_map[0];
#elif defined(CONFIG_BCM6813)
	if (tx_port <= 5)
		return (BB_ID_TX_LAN + (tx_port << 6));
	else
		return (BB_ID_TX_LAN_1 + ((tx_port - 6) << 6));
#elif defined(CONFIG_BCM6888) || defined(CONFIG_BCM6837) || defined(CONFIG_BCM68375) || defined(CONFIG_BCM68565) ||\
	defined(CONFIG_BCM68565B0) || defined(CONFIG_BCM68880) || defined(CONFIG_BCM4918) ||\
	defined(CONFIG_BCM68850)
	return (tx_bb_id_map[tx_port] + (tx_port_index_map[tx_port] << 6));
#else
	return (BB_ID_TX_LAN + (tx_port << 6));
#endif
#endif
}

#if !defined(GEN100)
static void *get_bbh_tx_counter_id(u8 tx_port)
{
	void *counter_id;

#if defined(CONFIG_BCM6888) || defined(CONFIG_BCM6837) || \
	defined(CONFIG_BCM68375) || defined(CONFIG_BCM68565) || \
	defined(CONFIG_BCM68880) || defined(CONFIG_BCM4918)
	switch (tx_bb_id_map[tx_port]) {
	case BB_ID_TX_LAN:
	counters_table =
		(u32 *)RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_PTR(cfe_core_runner_image);
	break;
	case BB_ID_TX_LAN_1:
	counters_table =
		(u32 *)RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE1_PTR(cfe_core_runner_image);
	break;
	case BB_ID_TX_LAN_2:
	counters_table =
		(u32 *)RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE2_PTR(cfe_core_runner_image);
	break;
	default:
	return NULL;
	}

	/* First counter index */
	counter_id = counters_table;
	counter_id += tx_port_index_map[tx_port] * EGRESS_COUNTER_SIZE;
	/*printf("counter index=%d\n", tx_port_index_map[tx_port]);*/
#elif defined(CONFIG_BCM68850)
	/* For BCM68850, use the specific BB_ID directly */
	if (tx_bb_id_map[tx_port] == BB_ID_BBHTX0_EGRNNI0_EGRESS0_HALF0_ID) {
		counters_table = (u32 *)RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_PTR(cfe_core_runner_image);
		counter_id = counters_table;
		counter_id += tx_port_index_map[tx_port] * EGRESS_COUNTER_SIZE;
	} else {
		return NULL;
	}
#else
#if defined(CONFIG_BCM6813)
	if (tx_port > 5) {
		counters_table =
			(u32 *)RDD_US_TM_BBH_TX_EGRESS_COUNTER_TABLE_PTR(cfe_core_runner_image);
		/* First counter index */
		counter_id = counters_table;
		/* egress counters are either 8 or 64 bit alignment */
		counter_id += (tx_port - 6) * EGRESS_COUNTER_SIZE;
	} else
#endif
	{
		counters_table =
			(u32 *)RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_PTR(cfe_core_runner_image);
		/* First counter index */
		counter_id = counters_table;
#if defined(CONFIG_BCM6858)
		/* BBH counter is not swapped - so swap index to point to
		 * correct port counter.
		 */
		if (tx_port == 0)
			counter_id += 4 * EGRESS_COUNTER_SIZE;
		else if (tx_port == 4)
			counter_id += 0 * EGRESS_COUNTER_SIZE;
		else
#endif
		/* egress counters are either 8 or 64 bit alignment */
		counter_id += tx_port * EGRESS_COUNTER_SIZE;
	}
#endif

	return counter_id;
}
#endif

static int __rdd_cpu_tx_poll(u8 tx_port)
{
	volatile void *tx_pd;
#if !defined(GEN100)
	void *counter_id;
	int old_packet_size;
	int egress_counter_val;
#else
	u32 pd0;
#endif
	int iter;

	if (tx_port >= ARRAY_SIZE(bbh_ingress_counter)) {
		printf("ERR: tx_port %u out of range\n", tx_port);
		return -1;
	}

	/* Init when first called */
	if (!bbh_pd_table) {
		bbh_pd_table = RDD_BBH_TX_RING_TABLE_PTR(cfe_core_runner_image);
		bb_dest_table = RDD_BBH_TX_BB_DESTINATION_TABLE_PTR(
			cfe_core_runner_image);
	}

	tx_pd = bbh_pd_table;

#if defined(GEN100)
	/* Wait until TX_PD becomes available (pd[0] == 0) */
	pd0 = readl(tx_pd);

	for (iter = 0; (pd0 != 0) && (iter < RDD_CPU_TX_MAX_ITERS); iter++) {
		udelay(RDD_CPU_TX_ITER_DELAY);
		pd0 = readl(tx_pd);
	}

	if (iter == RDD_CPU_TX_MAX_ITERS) {
		printf("ERR: TX poll timeout (pd0=0x%x)\n", pd0);
		return -1;
	}
#else
	counter_id = get_bbh_tx_counter_id(tx_port);
	if (!counter_id) {
		printf("ERR: poll with non supported port\n");
		return -1;
	}

	/* Wait until TX_PD becomes available */
	RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_READ(old_packet_size, tx_pd);

	RDD_BBH_TX_EGRESS_COUNTER_ENTRY_COUNTER_READ(egress_counter_val,
						     counter_id);

	for (iter = 0; ((old_packet_size != 0) ||
			((bbh_ingress_counter[tx_port] - egress_counter_val) >= 8)
			/*BBH_TX_FIFO_SIZE*/) && (iter < RDD_CPU_TX_MAX_ITERS);
	     iter++) {
		udelay(RDD_CPU_TX_ITER_DELAY);
		RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_READ(old_packet_size,
							 tx_pd);
		RDD_BBH_TX_EGRESS_COUNTER_ENTRY_COUNTER_READ(egress_counter_val,
							     counter_id);
	}
	if (iter == RDD_CPU_TX_MAX_ITERS) {
		printf("non empty at bbh full(ingress=%d,egress=%d,diff=%d)\n",
		       bbh_ingress_counter[tx_port],
		       egress_counter_val,
		       bbh_ingress_counter[tx_port] - egress_counter_val);
		return -1;
	}
#endif

	return 0;
}

#ifdef XRDP_DIRECT
static int rdd_cpu_tx(u8 *buffer, u32 length, u8 tx_port)
{
	volatile void *tx_pd;
	volatile void *bb_dest;
	u32 bb_id;
	u32 *tx_buffer_ptr = (u32 *)PACKET_BUFFER_POOL_TABLE_ADDR_TX;
	int rc;

	if (length >= RDD_CPU_TX_MAX_BUF_SIZE) {
		printf("ERR: can't transmit buffer with length %u longer than %d\n",
		       length, RDD_CPU_TX_MAX_BUF_SIZE);
		return -1;
	}

	rc = __rdd_cpu_tx_poll(tx_port);
	if (rc)
		return rc;

	tx_pd = bbh_pd_table;
	bb_dest = bb_dest_table;

	/* minimum supported len, put here to be updated in embedded header */
	if (length < ETH_ZLEN)
		length = ETH_ZLEN;

#if defined(GEN100)
	length += 4; /* add 4 bytes for CRC */
	/* Generate EH (Egress Header) - 8 bytes prepended to packet for GEN100 */
	{
		u8 eh[8];

		eh[7] = length & 0xff;           /* bits 0:7 -> byte 7 */
		eh[6] = (length >> 8) & 0x3f;    /* bits 8:13 -> byte 6 bits [5:0] */
		eh[5] = 0;
		eh[4] = 0;
		eh[3] = 0;
		eh[2] = 0;
		eh[1] = 0;
		eh[0] = 0;
		memcpy(tx_buffer_ptr, eh, 8);
		memcpy((u8 *)tx_buffer_ptr + 8, buffer, length);
		FLUSH_RANGE(tx_buffer_ptr, length + 8);
	}
#else
	/* copy buffer to the fix location */
	memcpy(tx_buffer_ptr, buffer, length);
	FLUSH_RANGE(tx_buffer_ptr, length);
#endif

#if !defined(GEN100)
	/* complete TX descriptor */
	RDD_BBH_TX_DESCRIPTOR_LAST_WRITE(1, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_ABS_WRITE(1, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_TARGET_MEM_0_WRITE(1, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_TARGET_MEM_1_WRITE(1, tx_pd);
#else
	memset((void *)tx_pd, 0, 8);
	RDD_BBH_TX_DESCRIPTOR_MIRROR_INDICATION_WRITE(1, tx_pd);
#endif

	bb_id = __rdd_cpu_tx_get_bb_id(tx_port);
	RDD_BB_DESTINATION_ENTRY_BB_DESTINATION_WRITE(bb_id, bb_dest);

	RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_WRITE(length, tx_pd);

	WMB();

	/* update ingress counter */
	bbh_ingress_counter[tx_port] += 1;
	rnr_regs_cfg_cpu_wakeup_set(cfe_core_runner_image, IMAGE_0_CFE_CORE_CPU_TX_THREAD_NUMBER);

	return 0;
}
#endif

#ifdef XRDP_SBPM
static int rdd_cpu_tx_sbpm(u32 length, u16 bn0, u16 bn1,
			   u8 bns_num, u8 tx_port)
{
	volatile void *tx_pd;
	volatile void *bb_dest;
	u32 bb_id;
	int rc;

	if (length >= RDD_CPU_TX_MAX_BUF_SIZE) {
		printf("ERR: can't transmit buffer with length %u longer than %d\n",
		       length, RDD_CPU_TX_MAX_BUF_SIZE);
		return -1;
	}

	rc = __rdd_cpu_tx_poll(tx_port);
	if (rc)
		return rc;

	tx_pd = bbh_pd_table;
	bb_dest = bb_dest_table;

	/* transmit */
#define CPU_TX_DESCRIPTOR_STRUCT_SIZE 32
	memset((void *)tx_pd, 0, CPU_TX_DESCRIPTOR_STRUCT_SIZE);
#if !defined(GEN100)
	RDD_BBH_TX_DESCRIPTOR_SOF_WRITE(0, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_LAST_WRITE(1, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_AGG_PD_WRITE(0, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_ABS_WRITE(0, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_SOP_WRITE(0, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_BN0_FIRST_WRITE(bn0, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_BN1_FIRST_WRITE(bn1, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_TARGET_MEM_0_WRITE(1, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_TARGET_MEM_1_WRITE(1, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_BN_NUM_WRITE(bns_num, tx_pd);
#else
	RDD_BBH_TX_DESCRIPTOR_PD_TYPE_WRITE(PD_EG_TYPE_PSRAM_AGG, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_WRITE(1, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_QM_US_OR_DS_WRITE(0, tx_pd);
	RDD_BBH_TX_DESCRIPTOR_SBN_OR_FPM_WRITE(bn0, tx_pd);
#endif

	bb_id = __rdd_cpu_tx_get_bb_id(tx_port);
	RDD_BB_DESTINATION_ENTRY_BB_DESTINATION_WRITE(bb_id, bb_dest);

	/* must be latest write */
	RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_WRITE(length, tx_pd);

	bbh_ingress_counter[tx_port] += 1;

	rnr_regs_cfg_cpu_wakeup_set(cfe_core_runner_image,
	IMAGE_0_CFE_CORE_CPU_TX_THREAD_NUMBER);

	return 0;
}

static int rdd_cpu_tx(u8 *buffer, u32 length, u8 tx_port)
{
	u16 bn0, bn1;
	u8 bns_num;
	int rc;

	rc = drv_sbpm_alloc_list(SBPM_TYPE_EGRESS, length, 0, buffer, &bn0, &bn1, &bns_num);
	if (rc) {
		printf("%s: Failed to allocate sbpm (%d)\n", __func__, rc);
		return rc;
	}

	return rdd_cpu_tx_sbpm(length, bn0, bn1, bns_num, tx_port);
}
#endif

int bcmbca_xrdp_init(void)
{
	int rc = 0;

	printf("%s: Restore HW configuration\n", __func__);
	rc = xrdp_data_path_init();
	printf("%s: Restore HW configuration done. rc=%d\n", __func__, rc);

	return rc;
}

#ifdef DEBUG_DUMP_PACKET
static void dump_packet(u8 *data_ptr, u16 size)
{
	int i;

	for (i = 0; i < size; i++) {
		if ((i & 0xf) == 0)
			printf("0x%x:", i);
		if ((i & 0x3) == 0)
			printf(" ");
		printf("%02x ", data_ptr[i]);
		if ((i & 0xf) == 0xf)
			printf("\n");
	}
	if ((i & 0xf) != 0)
		printf("\n");
}
#endif

int bcmbca_xrdp_send(void *buffer, int length, u8 tx_port)
{
#ifdef DEBUG_DUMP_PACKET
	printf("%s:%d:send to port %d, buffer is @0x%p, size = %d\n", __func__,
	__LINE__, tx_port, buffer, length);
	dump_packet((u8 *)buffer, length);
#endif

	return rdd_cpu_tx(buffer, length, tx_port);
}

int bcmbca_xrdp_recv(u8 **buffer, u16 *length, u8 *rx_port)
{
	int rc;
	struct cpu_rx_params rx_params;

	rx_params.data_ptr = *buffer;
	rc = cpu_ring_read_packet(0, &rx_params);
	if (rc)
		return -EAGAIN;

#ifdef DEBUG_DUMP_PACKET
	printf("Dumping received packet: port %d, size %d, data_ptr %p, data_offset %d, reason %d\n",
	       rx_params.src_bridge_port, rx_params.packet_size,
	       rx_params.data_ptr, rx_params.data_offset,
	       rx_params.reason);
	dump_packet(rx_params.data_ptr, rx_params.packet_size);
#endif

	if (!rx_params.packet_size) {
		printf("NET: Get zero length packet\n");
	return -EAGAIN;
	}

	*buffer = rx_params.data_ptr;
	*rx_port = rx_params.src_bridge_port;
	*length = rx_params.packet_size;

	return 0;
}

