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

#include "bcm_ethsw.h"
#define MAX_ETHSW   2
#include "mpm.h"
#include "pmc_crossbow.h"

#if !defined(CONFIG_BCMBCA_MPM)
#error "CONFIG_BCMBCA_MPM is not defined"
#endif

//#define CROSSBOW_DEBUG
// UT: only enable one option below
//#define CROSSBOW_UT		/* no MAC/PHY setup */
//#define CROSSBOW_UT_ENET	/* with MAC/PHY setup */

#if defined(CONFIG_BCM6776)
#include "bcm6776_crossbow_rdb.h"
#include "crossbow_6776_uboot_cm7_0_bin.h"
#elif defined(CONFIG_BCM6775)
#include "bcm6775A0_crossbow_rdb.h"
#include "crossbow_6776_uboot_cm7_0_bin.h"
#else
#error "Unknown SoC"
#endif

#if defined(CONFIG_BCM6776) || defined(CONFIG_BCM6775)
#define CROSSBOW_CNP_PHYS_ADDR      0x88000000
#define CROSSBOW_TDMA_PORT_MAX      6
#define CROSSBOW_PHYS_PORT_MAX      3
#define CROSSBOW_CM7_CORE_MAX       4
#define CROSSBOW_ITCM_SIZE          BIT(16) // Bytes
#define CROSSBOW_DTCM_SIZE          BIT(16) // Bytes
#else
#error "Unknown SoC"
#endif

#define CROSSBOW_RX_DATA_OFFSET     0
#define CROSSBOW_MPM_BUF_ADDR_TYPE  1  // PHYS_ADDR

#define CROSSBOW_RXQ_SIZE_LOG2      9 // 512 entries
#define CROSSBOW_TXQ_SIZE_LOG2      9 // 512 entries
#define CROSSBOW_RCQ_SIZE_LOG2      6 // 64 entries

#define CROSSBOW_RXQ_SIZE           BIT(CROSSBOW_RXQ_SIZE_LOG2)
#define CROSSBOW_TXQ_SIZE           BIT(CROSSBOW_TXQ_SIZE_LOG2)
#define CROSSBOW_RCQ_SIZE           BIT(CROSSBOW_RCQ_SIZE_LOG2)

// Transmit Port and Queue
#define CROSSBOW_PHYS_PORT          0
#define CROSSBOW_TXQ_INDEX          1

#define CROSSBOW_WQ_REG_RECORD_MAX  16 // Records

/* -1 = not set from env (dynamic updates allowed)
 * >=0 = locked to this port by env var (dynamic updates suppressed)
 */
static long crossbow_env_active_port = -1L;
unsigned long crossbow_active_port = CROSSBOW_PHYS_PORT;
#include "bcm_phy_mac.h"

#define __logError(fmt, args...)                                \
	pr_err("ERROR[%s:%d] " fmt "\n", __func__, __LINE__, ##args)

/**********************************************************************************
 *
 * Unit Test
 *
 **********************************************************************************/

#if defined(CROSSBOW_UT) || defined(CROSSBOW_UT_ENET)

#define CROSSBOW_UT_ARP_LENGTH  ETH_ZLEN

static const u8 ut_arp_src_mac[ETH_ALEN] = { 0x02, 0x10, 0x18, 0xab, 0xcd, 0xef };
static const u8 ut_arp_dst_mac[ETH_ALEN] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
static const u8 ut_arp_dst_ip[4] = { 192, 168, 1, 1 };
static u8 ut_arp_buffer[128];
static struct udevice *ut_arp_dev;

struct ethhdr {
	unsigned char	h_dest[ETH_ALEN];	/* destination eth addr	*/
	unsigned char	h_source[ETH_ALEN];	/* source ether addr	*/
	u16	h_proto;		/* packet type ID field	*/
} __packed;

#define ARPHRD_ETHER	1		/* Ethernet 10Mbps		*/

struct arphdr {
	u16	ar_hrd;		/* format of hardware address	*/
	u16	ar_pro;		/* format of protocol address	*/
	unsigned char	ar_hln;		/* length of hardware address	*/
	unsigned char	ar_pln;		/* length of protocol address	*/
	u16	ar_op;		/* ARP opcode (command)		*/
};

static int crossbow_txq_write(struct udevice *dev, void *buffer, int length);
static int crossbow_rxq_read(struct udevice *dev, int flags, uchar **packet_pp);
static int crossbow_free_pkt(struct udevice *dev, uchar *packet, int length);

static int crossbow_ut_send_arp_request(u32 seq_num)
{
	u8 *packet = ut_arp_buffer;
	struct ethhdr *eth;
	struct arphdr *arp;
	u8 *arp_ptr;
	int data_length;
	int ret;

	eth = (struct ethhdr *)packet;
	eth->h_dest[0] = ut_arp_dst_mac[0];
	eth->h_dest[1] = ut_arp_dst_mac[1];
	eth->h_dest[2] = ut_arp_dst_mac[2];
	eth->h_dest[3] = ut_arp_dst_mac[3];
	eth->h_dest[4] = ut_arp_dst_mac[4];
	eth->h_dest[5] = ut_arp_dst_mac[5];
	eth->h_source[0] = ut_arp_src_mac[0];
	eth->h_source[1] = ut_arp_src_mac[1];
	eth->h_source[2] = ut_arp_src_mac[2];
	eth->h_source[3] = ut_arp_src_mac[3];
	eth->h_source[4] = ut_arp_src_mac[4];
	eth->h_source[5] = ut_arp_src_mac[5];
	eth->h_proto = htons(ETH_P_ARP);

	packet += sizeof(struct ethhdr);

	arp = (struct arphdr *)packet;
	arp->ar_hrd = htons(ARPHRD_ETHER);
	arp->ar_pro = htons(ETH_P_IP);
	arp->ar_hln = ETH_ALEN;
	arp->ar_pln = 4;
	arp->ar_op = htons(ARPOP_REQUEST);

	packet += sizeof(struct arphdr);

	arp_ptr = packet;
	arp_ptr[0] = ut_arp_src_mac[0];
	arp_ptr[1] = ut_arp_src_mac[1];
	arp_ptr[2] = ut_arp_src_mac[2];
	arp_ptr[3] = ut_arp_src_mac[3];
	arp_ptr[4] = ut_arp_src_mac[4];
	arp_ptr[5] = ut_arp_src_mac[5];
	arp_ptr[6] = (seq_num >> 24) & 0xff;
	arp_ptr[7] = (seq_num >> 16) & 0xff;
	arp_ptr[8] = (seq_num >> 8) & 0xff;
	arp_ptr[9] = seq_num & 0xff;
	arp_ptr[10] = ut_arp_dst_mac[0];
	arp_ptr[11] = ut_arp_dst_mac[1];
	arp_ptr[12] = ut_arp_dst_mac[2];
	arp_ptr[13] = ut_arp_dst_mac[3];
	arp_ptr[14] = ut_arp_dst_mac[4];
	arp_ptr[15] = ut_arp_dst_mac[5];
	arp_ptr[16] = ut_arp_dst_ip[0];
	arp_ptr[17] = ut_arp_dst_ip[1];
	arp_ptr[18] = ut_arp_dst_ip[2];
	arp_ptr[19] = ut_arp_dst_ip[3];

	data_length = CROSSBOW_UT_ARP_LENGTH;

	ret = crossbow_txq_write(ut_arp_dev, ut_arp_buffer, data_length);
	if (ret)
		__logError("crossbow_txq_write failed\n");

	return ret;
}

static int crossbow_ut_rxq_poll_read(int max_tries, u32 *seq_num_p)
{
	int tries;
	struct ethhdr *eth;
	struct arphdr *arp;
	u8 *arp_ptr;
	u8 *packet;
	int length;

	tries = 0;

	while ((length = crossbow_rxq_read(ut_arp_dev, 0, &packet)) < 0) {
		if (max_tries > 0) {
			if (++tries >= max_tries) {
				__logError("max tries (%d) reached waiting for RXQ\n", max_tries);

				return -ETIMEDOUT;
			}
		}
	}

	eth = (struct ethhdr *)packet;
	arp = (struct arphdr *)(packet + ETH_HLEN);
	arp_ptr = packet + ETH_HLEN + sizeof(struct arphdr);

	*seq_num_p = ((u32)arp_ptr[6] << 24) |
				 ((u32)arp_ptr[7] << 16) |
				 ((u32)arp_ptr[8] << 8) |
				 (u32)arp_ptr[9];

	if (memcmp(eth->h_dest, ut_arp_dst_mac, ETH_ALEN) ||
	    memcmp(eth->h_source, ut_arp_src_mac, ETH_ALEN) ||
	    eth->h_proto != htons(ETH_P_ARP) ||
	    arp->ar_hrd != htons(ARPHRD_ETHER) ||
	    arp->ar_pro != htons(ETH_P_IP) ||
	    arp->ar_op != htons(ARPOP_REQUEST) ||
	    memcmp(arp_ptr, ut_arp_src_mac, ETH_ALEN) ||
	    memcmp(arp_ptr + 10, ut_arp_dst_mac, ETH_ALEN) ||
	    memcmp(arp_ptr + 16, ut_arp_dst_ip, 4)) {
		crossbow_free_pkt(ut_arp_dev, packet, length);

		return -EINVAL;
	}

	crossbow_free_pkt(ut_arp_dev, packet, length);

	return 0;
}

#define UT_ARP_TEST_MAX_PACKETS 256

static int crossbow_ut_run(unsigned long num_packets)
{
	int good_packets = 0;
	int bad_packets = 0;
	u32 i;
	int ret;
	u32 rx_seq_num;

	if (num_packets == 0) {
		__logError("Count must be greater than 0\n");
		return -EINVAL;
	}

	if (num_packets > UT_ARP_TEST_MAX_PACKETS) {
		__logError("Count %lu exceeds max %d\n", num_packets, UT_ARP_TEST_MAX_PACKETS);
		return -EINVAL;
	}

	for (i = 0; i < num_packets; i++) {
		ret = crossbow_ut_send_arp_request(i);
		if (ret) {
			__logError("TX failed at packet %u/%lu: %d\n", i + 1, num_packets, ret);
			return ret;
		}
	}

	printf("TX OK: %lu packets\n", num_packets);

	for (i = 0; i < num_packets; i++) {
		ret = crossbow_ut_rxq_poll_read(2000, &rx_seq_num);
		if (ret) {
			__logError("RXQ failed at packet %u/%lu: %d\n", i + 1, num_packets, ret);
			return ret;
		}

		if (rx_seq_num != i) {
			__logError("RXQ seq mismatch at packet %u/%lu: expected %u got %u\n",
				   i + 1, num_packets, i, rx_seq_num);
			bad_packets++;
		} else {
			good_packets++;
		}
	}

	printf("ARP loopback test: Good %u, Bad %u, Total %lu\n",
	       good_packets, bad_packets, num_packets);

	return 0;
}

static void crossbow_ut_cmd_load(void)
{
	net_init();
	eth_halt();
	eth_set_current();
	eth_init();
}

static int cmd_crossbow_load(struct cmd_tbl *cmdtp, int flag, int argc, char *const argv[])
{
	crossbow_ut_cmd_load();
	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(crossbow_load, 1, 0, cmd_crossbow_load,
	   "Load Crossbow firmware",
	   "");

static int do_crossbow_ut(struct cmd_tbl *cmdtp, int flag, int argc, char *const argv[])
{
	unsigned long num_packets = 1;

	if (argc >= 2)
		num_packets = simple_strtoul(argv[1], NULL, 0);

	crossbow_ut_run(num_packets);
	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(crossbow_ut, 2, 0, do_crossbow_ut,
	   "Run Crossbow unit test",
	   "[num_packets]\n"
	   "    - Run the ARP loopback test with the specified number of packets.");

#endif /* CROSSBOW_UT || CROSSBOW_UT_ENET */

static int cmd_active_port(struct cmd_tbl *cmdtp, int flag, int argc, char *const argv[])
{
	unsigned long port;

	if (argc < 2) {
		printf("Crossbow Ethernet active port is %ld (xport)", crossbow_active_port);
		if (crossbow_env_active_port >= 0)
			printf(" [env-locked, dynamic update disabled]");
		printf("\n");
		return CMD_RET_SUCCESS;
	}

	port = simple_strtoul(argv[1], NULL, 0);
	if (port < CROSSBOW_PHYS_PORT_MAX) {
		crossbow_active_port = port;
		printf("Crossbow Ethernet active port is set to %ld (xport)", crossbow_active_port);
		if (crossbow_env_active_port >= 0)
			printf(" [env-locked, dynamic update disabled]");
		printf("\n");
	} else {
		printf("valid port range is 0..%d\n", CROSSBOW_PHYS_PORT_MAX - 1);
	}

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(active_port, 2, 0, cmd_active_port,
	   "Change active port",
	   "[port]\n"
	   "    - Set the active xport (0..2) to send packets from\n"
	   "    - without arguments, display the current active xport\n"
	   "    - set env var 'active_port' to lock port at boot and disable dynamic updates\n");

static void crossbow_env_active_port_init(void)
{
	char *env = env_get("active_port");
	unsigned long port;

	if (!env)
		return;

	port = simple_strtoul(env, NULL, 0);
	if (port >= CROSSBOW_PHYS_PORT_MAX) {
		printf("active_port: env value %lu out of range (0..%d), ignoring\n",
		       port, CROSSBOW_PHYS_PORT_MAX - 1);
		return;
	}

	crossbow_active_port     = port;
	crossbow_env_active_port = (long)port;
	printf("active_port: locked to %lu from environment (dynamic update disabled)\n", port);
}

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
	unsigned long end = BCM_DCACHE_ALIGN((unsigned long)(uintptr_t)(mem_p) + length);
//    printf("INVAL: 0x%lx - 0x%lx\n", start, end);

	invalidate_dcache_range(start, end);
}

static inline void crossbow_dcache_flush(volatile void *mem_p, int length)
{
	unsigned long start = (unsigned long)(uintptr_t)(mem_p) & ~BCM_DCACHE_ALIGN_LEN;
	unsigned long end = BCM_DCACHE_ALIGN((unsigned long)(uintptr_t)(mem_p) + length);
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

struct crossbow_pd_rxq_t {
	u32 address;
	union {
		struct {
			u32 reserved        : 5;
			u32 l2_tag_priority : 3;
			u32 buffer_pool_id  : 3;
			u32 logical_port    : 3;
			u32 dos_packet      : 1;
			u32 csum_verified   : 1;
			u32 sop             : 1;
			u32 eop             : 1;
			u32 data_length     : 14;
		};
		u32 u32;
	};
} __packed;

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

enum crossbow_pd_txq_address_type_t {
	CROSSBOW_PD_TXQ_ADRESS_TYPE_DDR = 0,
	CROSSBOW_PD_TXQ_ADRESS_TYPE_PDB,
	CROSSBOW_PD_TXQ_ADRESS_TYPE_MAX
};

union crossbow_pd_txq_t {
	struct {
		union {
			struct {
				u32 address; // mpm_data_free=0: Phys Buffer Address[31:0];
								  // mpm_data_free=1: MPM Buffer Address (BUF_ADDR_TYPE)
				struct {
					u32 address_hi  : 8; // Phys Buffer Address[39:32], when mpm_data_free=0
					u32 data_offset : 10;
					u32 data_length : 14;
				};
			} ddr;
			struct {
				struct {
					u32 sop_ptr    : 11;
					u32 reserved_0 : 5;
					u32 eop_ptr    : 11;
					u32 reserved_1 : 5;
				};
				struct {
					u32 buff_count  : 6;
					u32 reserved_2  : 2;
					u32 data_offset : 10;
					u32 data_length : 14;
				};
			} pdb;
		};
		struct {
			u32 ip_offset        : 8;
			u32 l3_type          : 1; // 0=IPv4, 1=IPv6
			u32 ecn_capable      : 1;
			u32 l4_header_offset : 8; // CROSSBOW_PD_QUEUE_TYPE_TXQ only (csum Offload)
			u32 l4_type          : 1; // CROSSBOW_PD_QUEUE_TYPE_TXQ only (0=UDP, 1=TCP)
			u32 dst_queue_id     : 6; // Egress Queue ID (TM_TXQ)
			u32 reserved_3       : 3;
			u32 fs0              : 1; // crossbow_fw_reg_pfr_fs_t
			u32 suppress_status  : 1; // HW usage only
			u32 sop              : 1;
			u32 eop              : 1;
		};
		union {
			struct {
				u32 common_0          : 4;
				/*********** AT == DDR && ST == TXQ ***********/
				u32 svq_id            : 5; // CROSSBOW_SVQ_ID_INVALID
				u32 reserved_4        : 3;
				/**********************************************/
				u32 common_1          : 20;
			} host;
			struct {
				u32 address_type      : 1;  // crossbow_pd_txq_address_type_t
				u32 mpm_data_free     : 1;  // CROSSBOW_PD_TXQ_ADRESS_TYPE_DDR only
				u32 src_queue_type    : 2;  // crossbow_pd_queue_type_t
				/**********************************************/
				u32 src_queue_id      : 4;  // crossbow_pd_src_queue_id_t
				u32 ingress_phys_port : 4;  // CAIB = 0xF
				/**********************************************/
				u32 congested         : 1;  // HW Only (set by SVQP upon congestion)
				u32 dst_queue_type    : 1;  // crossbow_pd_dst_queue_type_t
				u32 buffer_id         : 18; // CROSSBOW_PD_TXQ_ADRESS_TYPE_DDR only
			};
		};
	};
	u32 u32[4];
	u64 u64[2];
} __packed;

struct crossbow_txq_t {
	volatile union crossbow_pd_txq_t *ring_p;
	u16 producer_index;
	u16 unused;
	int free_pds;
};

union crossbow_pd_recycle_t {
	struct {
		u32 buffer_id      : 18;
		u32 dst_queue_id   : 6;
		u32 dst_queue_type : 3; // crossbow_pd_status_queue_type_t
		u32 csum_verified  : 1;
		u32 reserved       : 1;
		u32 action         : 3; // crossbow_pd_status_action_t
	};
	u32 u32;
} __packed;

struct crossbow_rcq_t {
	volatile union crossbow_pd_recycle_t *ring_p;
	volatile u32 *TDMA_RRING_PRODUCER_INDEX_P;
	volatile u32 *TDMA_RRING_CONSUMER_INDEX_P;
	u16 consumer_index;
	u16 unused;
	int avail_pds;
};

/**********************************************************************************
 *
 * Registers
 *
 **********************************************************************************/

#define CROSSBOW_REG_POINTER(_addr)                     \
	({                                                  \
		volatile u32 *reg_p;                       \
		reg_p = priv_p->reg_base_p +                    \
		(((_addr) - CROSSBOW_CNP_PHYS_ADDR) / 4);   \
		reg_p;                                          \
	})

#define CROSSBOW_REG_i_POINTER(_base_addr, _index)                      \
	({                                                                  \
		volatile u32 *array_p = CROSSBOW_REG_POINTER(_base_addr);  \
		volatile u32 *reg_p = &array_p[(_index)];                  \
		reg_p;                                                          \
	})

#define CROSSBOW_REG_PHYS_ADDR(_reg_p)                                  \
	({                                                                  \
		uintptr_t _addr = ((uintptr_t)(_reg_p) -                        \
				   (uintptr_t)(priv_p->reg_base_p));            \
		_addr += CROSSBOW_CNP_PHYS_ADDR;                                \
		_addr;                                                          \
	})

#define CROSSBOW_REG_READ(_addr, _val32_p)                      \
	do {                                                        \
		volatile u32 *reg_p = CROSSBOW_REG_POINTER(_addr); \
		*(_val32_p) = *reg_p;                                   \
	} while (0)

#define CROSSBOW_REG_WRITE(_addr, _val32)                       \
	do {                                                        \
		volatile u32 *reg_p = CROSSBOW_REG_POINTER(_addr); \
		*reg_p = (u32)(_val32);                            \
	} while (0)

#define CROSSBOW_REG_DUMP(_s, _addr)                                    \
	do {                                                                \
		typeof(_addr) __addr = (_addr);                            \
		volatile u32 *reg_p = CROSSBOW_REG_POINTER(__addr);        \
		xbow_print(_s, "%s (0x%08x): 0x%08x\n", #_addr, __addr, *reg_p); \
	} while (0)

#define CROSSBOW_REG_i_READ(_base_addr, _index, _val32_p)               \
	do {                                                                \
		volatile u32 *array_p = CROSSBOW_REG_POINTER(_base_addr);  \
		*(_val32_p) = array_p[(_index)];                                \
	} while (0)

#define CROSSBOW_REG_i_READ_DEBUG(_base_addr, _index, _val32_p)         \
	do {                                                                \
		typeof(_base_addr) __base = (_base_addr);                  \
		typeof(_index) __idx = (_index);                           \
		typeof(_val32_p) __val_p = (_val32_p);                     \
		volatile u32 *array_p = CROSSBOW_REG_POINTER(__base);      \
		*(__val_p) = array_p[__idx];                               \
		printf("READi: phys 0x%x, index %d, virt %p, val 0x%08x\n",    \
		       __base, __idx, &array_p[__idx], *(__val_p));        \
	} while (0)

#define CROSSBOW_REG_i_WRITE(_base_addr, _index, _val32)                \
	do {                                                                \
		volatile u32 *array_p = CROSSBOW_REG_POINTER(_base_addr);  \
		array_p[(_index)] = (u32)(_val32);                         \
	} while (0)

#define CROSSBOW_REG_i_WRITE_DEBUG(_base_addr, _index, _val32)          \
	do {                                                                \
		typeof(_base_addr) __base = (_base_addr);                  \
		typeof(_index) __idx = (_index);                           \
		typeof(_val32) __val = (_val32);                           \
		volatile u32 *array_p = CROSSBOW_REG_POINTER(__base);      \
		array_p[__idx] = (u32)(__val);                             \
		printf("WRITEi: phys 0x%x, index %d, virt %p, val 0x%08x\n",   \
		       __base, __idx, &array_p[__idx], __val);             \
	} while (0)

#define CROSSBOW_REG_i_DUMP(_s, _base_addr, _index)                     \
	do {                                                                \
		typeof(_base_addr) __base = (_base_addr);                  \
		typeof(_index) __idx = (_index);                           \
		volatile u32 *array_p = CROSSBOW_REG_POINTER(__base);      \
		xbow_print(_s, "%s[%d] (0x%08x): 0x%08x\n", #_base_addr, __idx, \
			   __base + (__idx * 4), array_p[__idx]);          \
	} while (0)

#define CROSSBOW_HOST_ITCM_MEM_START(_cm7_index)                        \
	({                                                                  \
		typeof(_cm7_index) __idx = (_cm7_index);                   \
		(__idx) == 0 ? CROSSBOW_REG_POINTER(CM7_0_ITCM_MEM_START) : \
		(__idx) == 1 ? CROSSBOW_REG_POINTER(CM7_1_ITCM_MEM_START) : \
		(__idx) == 2 ? CROSSBOW_REG_POINTER(CM7_2_ITCM_MEM_START) : \
		(__idx) == 3 ? CROSSBOW_REG_POINTER(CM7_3_ITCM_MEM_START) : \
		NULL;                                                       \
	})

#define CROSSBOW_HOST_DTCM_MEM_START(_cm7_index)                        \
	({                                                                  \
		typeof(_cm7_index) __idx = (_cm7_index);                   \
		(__idx) == 0 ? CROSSBOW_REG_POINTER(CM7_0_DTCM_MEM_START) : \
		(__idx) == 1 ? CROSSBOW_REG_POINTER(CM7_1_DTCM_MEM_START) : \
		(__idx) == 2 ? CROSSBOW_REG_POINTER(CM7_2_DTCM_MEM_START) : \
		(__idx) == 3 ? CROSSBOW_REG_POINTER(CM7_3_DTCM_MEM_START) : \
		NULL;                                                       \
	})

union crossbow_dtcm_debug_t {
	struct {
		u32 unused[3];
		u32 size_of_dtcm;
	};
	u32 u32[4];
};

#define CROSSBOW_HOST_DTCM_DEBUG(_cm7_index) (volatile union crossbow_dtcm_debug_t *) \
	((uintptr_t)(CROSSBOW_HOST_DTCM_MEM_START(_cm7_index)) +           \
	 CROSSBOW_DTCM_SIZE - sizeof(union crossbow_dtcm_debug_t))
/**********************************************************************************
 *
 * Initialization
 *
 **********************************************************************************/

struct crossbow_priv_t {
#if !defined(CROSSBOW_UT)
	struct udevice *ethsw_devp[MAX_ETHSW];
	bcm_ethsw_ops_t *ethsw_ops[MAX_ETHSW];
#endif
	struct udevice *mpm_dev;
	const struct mpm_ops *mpm_ops;
	volatile u32 *reg_base_p;
	volatile void *tdma_ring_p[CROSSBOW_PHYS_PORT_MAX];
	struct crossbow_rxq_t rxq;
	struct crossbow_txq_t txq;
	struct crossbow_rcq_t rcq;
	struct {
		u32 rx_packets;
		u64 rx_bytes;
		u32 tx_packets;
		u64 tx_bytes;
		u32 mpm_free;
	} stats;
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

static int crossbow_hw_pfr_init(struct crossbow_priv_t *priv_p)
{
	int rxq_index = 0;
	u32 reg;

	{
		struct crossbow_rxq_t *rxq_p = &priv_p->rxq;
		pfr_rxq_descriptor_ring_control_array_t rxq_control;

		rxq_p->ring_p = crossbow_malloc_table(CROSSBOW_RXQ_SIZE,
						      sizeof(struct crossbow_pd_rxq_t));
		if (!rxq_p->ring_p) {
			__logError("Could not allocate RXQ memory\n");

			return -1;
		}
		CROSSBOW_REG_i_WRITE(PFR_RXQ_DDR_RING_START_ADDRESS_LOW__i, rxq_index,
				     (uintptr_t)rxq_p->ring_p);

		CROSSBOW_REG_i_WRITE(PFR_RXQ_DDR_RING_START_ADDRESS_HIGH__i, rxq_index,
				     0);

		CROSSBOW_REG_i_WRITE(PFR_RXQ_DDR_DESCRIPTOR_RING_SIZE__i, rxq_index,
				     CROSSBOW_RXQ_SIZE_LOG2);

		// 1518B @ 2.5Gbps = 203,186pps (5usec) -> 32 packets * 5usec = 160usec
		CROSSBOW_REG_i_WRITE(PFR_RXQ_DDR_DESCRIPTOR_RING_INTERRUPT_CONTROL__i,
				     rxq_index, ((160 << 16) | 32));

		CROSSBOW_REG_i_WRITE(PFR_RXQ_DDR_DESCRIPTOR_RING_WRITE_PUSH_TIMER_CONTROL__i,
				     rxq_index, 100); // usec

		CROSSBOW_REG_i_READ(PFR_RXQ_DESCRIPTOR_RING_CONTROL__i, rxq_index,
				    &rxq_control.u32);

		rxq_control.bits.ring_en = 1;

		CROSSBOW_REG_i_WRITE(PFR_RXQ_DESCRIPTOR_RING_CONTROL__i, rxq_index,
				     rxq_control.u32);

		rxq_p->PFR_RXQ_DDR_RING_PRODUCER_INDEX =
			CROSSBOW_REG_i_POINTER(PFR_RXQ_DDR_RING_PRODUCER_INDEX__i, rxq_index);

		rxq_p->PFR_RXQ_DDR_RING_CONSUMER_INDEX =
			CROSSBOW_REG_i_POINTER(PFR_RXQ_DDR_RING_CONSUMER_INDEX__i, rxq_index);
	}

	CROSSBOW_REG_READ(PFR_CONTROL, &reg);
	reg |= PFR_CONTROL_PFR_EN_MASK;
	reg &= ~PFR_CONTROL_MPM_ALLOC_MODE_MASK;
	CROSSBOW_REG_WRITE(PFR_CONTROL, reg);

	return 0;
}

struct crossbow_hw_tdma_queue_info_t {
	unsigned int base_index;
	unsigned int queue_max;
	unsigned int priority_max;
	unsigned int subpriority_max;
};

const struct crossbow_hw_tdma_queue_info_t
crossbow_hw_tdma_queue_info_g[CROSSBOW_TDMA_PORT_MAX] = {
[0] = { .base_index = 0,
		  .queue_max  = 5,
		  .priority_max = 4,
		  .subpriority_max = 1 },
	[1] = { .base_index = 5,
		  .queue_max  = 5,
		  .priority_max = 4,
		  .subpriority_max = 1 },
	[2] = { .base_index = 10,
		  .queue_max  = 5,
		  .priority_max = 4,
		  .subpriority_max = 1 },
	[3] = { .base_index = 15,
		  .queue_max  = 12,
		  .priority_max = 8,
		  .subpriority_max = 4 },
	[4] = { .base_index = 27,
		  .queue_max  = 12,
		  .priority_max = 8,
		  .subpriority_max = 4 },
	[5] = { .base_index = 39,
		  .queue_max  = 12,
		  .priority_max = 8,
		  .subpriority_max = 4 } };

static inline int crossbow_hw_tdma_index_get(int port_index, int queue_index)
{
	return crossbow_hw_tdma_queue_info_g[port_index].base_index + queue_index;
}

static inline int crossbow_hw_phys_port_2_tdma_index(int phys_port, int queue_index)
{
	int port_index = (!phys_port) ? 0 : (phys_port + 3);

	return crossbow_hw_tdma_index_get(port_index, queue_index);
}

static int crossbow_hw_tdma_init(struct crossbow_priv_t *priv_p)
{
	int phys_port;

	for (phys_port = 0; phys_port < CROSSBOW_PHYS_PORT_MAX; ++phys_port) {
		int tdma_index = crossbow_hw_phys_port_2_tdma_index(phys_port,
								    CROSSBOW_TXQ_INDEX);
		volatile void *tdma_ring_p;

		tdma_ring_p = crossbow_malloc_table(1 << CROSSBOW_TXQ_SIZE_LOG2,
						    sizeof(union crossbow_pd_txq_t));
		if (!tdma_ring_p) {
			__logError("Could not allocate TDMA Ring memory\n");

			return -1;
		}
		priv_p->tdma_ring_p[phys_port] = tdma_ring_p;

		CROSSBOW_REG_i_WRITE(TDMA_PD_SYSRAM_RING_START_ADDRESS_HIGH__TMTXQ_i,
				     tdma_index, 0);

		CROSSBOW_REG_i_WRITE(TDMA_PD_SYSRAM_RING_START_ADDRESS_LOW__TMTXQ_i,
				     tdma_index, (uintptr_t)tdma_ring_p);

		CROSSBOW_REG_i_WRITE(TDMA_PDTS_SYSRAM_RING_SIZE__TMTXQ_i,
				     tdma_index, CROSSBOW_TXQ_SIZE_LOG2);

		CROSSBOW_REG_i_WRITE(TAM_TMTXQ_CTRL__TMTXQ_i, tdma_index,
				     TAM_TMTXQ_CTRL__TMTXQ_i_RING_EN_MASK);
	}

	CROSSBOW_REG_WRITE(TDMA_PD_SYSRAM_RING_PUSH_TIMER_CFG, 0x80);

	CROSSBOW_REG_WRITE(TDMA_CONTROL, TDMA_CONTROL_TDMA_EN_MASK);

	return 0;
}

static int crossbow_hw_tam_init(struct crossbow_priv_t *priv_p)
{
	struct crossbow_txq_t *txq_p = &priv_p->txq;

	CROSSBOW_REG_WRITE(TAM_PD_SYSRAM_RING_PUSH_TIMER_CFG, 100); // usec

	txq_p->ring_p = crossbow_malloc_table(CROSSBOW_TXQ_SIZE,
					      sizeof(union crossbow_pd_txq_t));
	if (!txq_p->ring_p) {
		__logError("Could not allocate TXQ memory\n");

		return -1;
	}

	CROSSBOW_REG_WRITE(TAM_ATXQ_SYSRAM_RING_START_ADDRESS_LOW,
			   (uintptr_t)txq_p->ring_p);

	CROSSBOW_REG_WRITE(TAM_ATXQ_SYSRAM_RING_START_ADDRESS_HIGH,
			   0);

	CROSSBOW_REG_WRITE(TAM_ATXQ_SYSRAM_RING_SIZE, CROSSBOW_TXQ_SIZE_LOG2);

	CROSSBOW_REG_WRITE(TAM_ATXQ_SYSRAM_RING_PUSH_TIMER_CFG, 100); // usec

	CROSSBOW_REG_WRITE(TAM_CONFIG, TAM_CONFIG_TAM_EN_MASK);

	return 0;
}

static int crossbow_hw_txib_init(struct crossbow_priv_t *priv_p)
{
	int phys_port;

	for (phys_port = 0; phys_port < CROSSBOW_PHYS_PORT_MAX; ++phys_port) {
		u32 reg;

		CROSSBOW_REG_READ(TXIB_CONTROL, &reg);
		reg |= (1 << phys_port);
		CROSSBOW_REG_WRITE(TXIB_CONTROL, reg);
	}

	return 0;
}

static int crossbow_hw_rxib_init(struct crossbow_priv_t *priv_p)
{
	int phys_port;

	for (phys_port = 0; phys_port < CROSSBOW_PHYS_PORT_MAX; ++phys_port) {
		u32 CPP_DEFAULT_SOURCE_PORT_reg =
			(phys_port == 0 ? CPP0_DEFAULT_SOURCE_PORT :
			 phys_port == 1 ? CPP1_DEFAULT_SOURCE_PORT :
			 CPP2_DEFAULT_SOURCE_PORT);
		u32 reg;

		CROSSBOW_REG_WRITE(CPP_DEFAULT_SOURCE_PORT_reg, phys_port);

		CROSSBOW_REG_READ(RXIB_CONFIG, &reg);
		reg |= (1 << phys_port);
		CROSSBOW_REG_WRITE(RXIB_CONFIG, reg);
	}

	return 0;
}

static int crossbow_hw_rcq_init(struct crossbow_priv_t *priv_p)
{
	struct crossbow_rcq_t *rcq_p = &priv_p->rcq;

	rcq_p->ring_p = crossbow_malloc_table(CROSSBOW_RCQ_SIZE,
					      sizeof(union crossbow_pd_recycle_t));
	if (!rcq_p->ring_p) {
		__logError("Could not allocate RCQ memory\n");

		return -1;
	}

	CROSSBOW_REG_WRITE(TDMA_RRING_SYSRAM_RING_START_ADDRESS_LOW,
			   (uintptr_t)rcq_p->ring_p);

	CROSSBOW_REG_WRITE(TDMA_RRING_SYSRAM_RING_START_ADDRESS_HIGH,
			   0);

	CROSSBOW_REG_WRITE(TDMA_RRING_SYSRAM_RING_SIZE, CROSSBOW_RCQ_SIZE_LOG2);

	CROSSBOW_REG_WRITE(TDMA_RRING_SYSRAM_RING_PUSH_TIMER_CFG, 100); // usec

	// Disable timer, set threshold to 1 packet
	CROSSBOW_REG_WRITE(TDMA_RRING_INTERRUPT_COALESCING_CFG, 1);

	rcq_p->TDMA_RRING_PRODUCER_INDEX_P =
		CROSSBOW_REG_POINTER(TDMA_RRING_PRODUCER_INDEX);

	rcq_p->TDMA_RRING_CONSUMER_INDEX_P =
		CROSSBOW_REG_POINTER(TDMA_RRING_CONSUMER_INDEX);

	return 0;
}

static void crossbow_hw_mpm_init(struct crossbow_priv_t *priv_p)
{
	cnp_common_mpm_alloc_config_t mpm_alloc_config = { .u32 = 0 };

	CROSSBOW_REG_WRITE(CNP_COMMON_RX_BUFFER_CONTROL,
			   CROSSBOW_RX_DATA_OFFSET);

	CROSSBOW_REG_WRITE(CNP_COMMON_MPM_GLOBAL_CONFIG,
			   CROSSBOW_MPM_BUF_ADDR_TYPE);

	mpm_alloc_config.bits.alloc_fix_buf_en = 1;
	mpm_alloc_config.bits.fix_buf_size = (1600 / 64);

	CROSSBOW_REG_WRITE(CNP_COMMON_MPM_ALLOC_CONFIG, mpm_alloc_config.u32);
}

static int crossbow_hw_cm7_construct(struct crossbow_priv_t *priv_p)
{
	int cm7_index;
	u32 reg;

	// Configure one CM7 at a time
	CROSSBOW_REG_WRITE(ACM7C_CONTROL_SELECT, 0);

	CROSSBOW_REG_READ(ACM7C_U2AHBS_BRIDGE_CONTROL, &reg);
	reg &= ~ACM7C_U2AHBS_BRIDGE_CONTROL_AHBS_BCAST_EN_MASK;
	CROSSBOW_REG_WRITE(ACM7C_U2AHBS_BRIDGE_CONTROL, reg);

	// CM7 MPM Interface
//    CROSSBOW_REG_WRITE(ACM7C_MPMB_CTRL, (0x1 << mpm_get_bcm_pkt_size_buf_pool_id()));

	for (cm7_index = 0; cm7_index < CROSSBOW_CM7_CORE_MAX; ++cm7_index) {
		volatile u32 *itcm_mem_p =
			CROSSBOW_HOST_ITCM_MEM_START(cm7_index);
		volatile u32 *dtcm_mem_p =
			CROSSBOW_HOST_DTCM_MEM_START(cm7_index);
		volatile union crossbow_dtcm_debug_t *dtcm_debug_p =
			CROSSBOW_HOST_DTCM_DEBUG(cm7_index);
		int timeout = 1000;
		const u32 *cm7_bin_p;
		int cm7_bin_size;
		int reg_index;
		int i;

		printf("Loading CM7 Standard Image %d\n", cm7_index);

		cm7_bin_size = sizeof(crossbow_uboot_cm7_0_bin);
		cm7_bin_p = crossbow_uboot_cm7_0_bin;

		if (cm7_bin_size > CROSSBOW_ITCM_SIZE) {
			__logError("CM7[%d] Image: %uB > %luB", cm7_index,
				   cm7_bin_size, CROSSBOW_ITCM_SIZE);

			return -1;
		}

		reg_index = 2 * cm7_index;

		// De-assert CM7 reset
		CROSSBOW_REG_i_READ(ACM7C_CONTROL_0, reg_index, &reg);
		reg |= ACM7C_CONTROL_0_nPORESET_MASK;
		CROSSBOW_REG_i_WRITE(ACM7C_CONTROL_0, reg_index, reg);

		// Initialize ITCM
		for (i = 0; i < (cm7_bin_size / 4); ++i)
			itcm_mem_p[i] = cm7_bin_p[i];

		// Initialize DTCM
		for (i = 0; i < (CROSSBOW_DTCM_SIZE / 4); ++i)
			dtcm_mem_p[i] = 0;

		/* ret = crossbow_print_init(); */
		/* if (ret) */
		/* { */
		/*     return ret; */
		/* } */

		// CM7 PBM Interface
		CROSSBOW_REG_READ(ACM7C_PBMB_CTRL, &reg);
		reg |= (1 << cm7_index);
		CROSSBOW_REG_WRITE(ACM7C_PBMB_CTRL, reg);

		// Enable CM7
		CROSSBOW_REG_i_READ(ACM7C_CONTROL_0, reg_index, &reg);
		reg &= ~ACM7C_CONTROL_0_CPUWAIT_MASK;
		CROSSBOW_REG_i_WRITE(ACM7C_CONTROL_0, reg_index, reg);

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

int crossbow_hw_datapath_init(struct crossbow_priv_t *priv_p)
{
	pdp_control_t pdp_control;
	u32 reg;
	int timeout;
	int ret;

	/******************** PBM ********************/

	// All PBM registers must be initialized before INIT

	timeout = 100;
	CROSSBOW_REG_WRITE(PBM_PBM_INIT, PBM_PBM_INIT_INIT_MASK);
	do {
		udelay(10);
		CROSSBOW_REG_READ(PBM_PBM_INIT, &reg);
	} while (reg && --timeout);

	if (!timeout) {
		__logError("PBM_INIT timeout");

		return -1;
	}

	CROSSBOW_REG_WRITE(PBM_CONTROL, PBM_CONTROL_PBM_EN_MASK);

	/******************** LPB ********************/

	CROSSBOW_REG_WRITE(LPB_CONTROL, (LPB_CONTROL_PREFETCH_EN_MASK |
					 LPB_CONTROL_EN_MASK));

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

	CROSSBOW_REG_READ(PDP_CONTROL, &pdp_control.u32);
	pdp_control.bits.pkt_discard_en = 0;
	pdp_control.bits.pdp_en = 1;
	CROSSBOW_REG_WRITE(PDP_CONTROL, pdp_control.u32);

	/******************** HASH ********************/

	/* CROSSBOW_REG_READ(HASH_HASH_CNTRL, &reg); */
	/* reg |= HASH_HASH_CNTRL_HASH_EN_MASK; */
	/* CROSSBOW_REG_WRITE(HASH_HASH_CNTRL, reg); */

	/******************** ICPE ********************/

	/* CROSSBOW_REG_READ(ICPE_CONFIG, &reg); */
	/* reg |= ICPE_CONFIG_EN_MASK; */
	/* CROSSBOW_REG_WRITE(ICPE_CONFIG, reg); */

	/******************** PFR ********************/

	ret = crossbow_hw_pfr_init(priv_p);
	if (ret)
		return ret;

	/******************** TDMA ********************/

	ret = crossbow_hw_tdma_init(priv_p);
	if (ret)
		return ret;

	/******************** TAM ********************/

	ret = crossbow_hw_tam_init(priv_p);
	if (ret)
		return ret;

	/******************** TXIB ********************/

	ret = crossbow_hw_txib_init(priv_p);
	if (ret)
		return ret;

	/******************** Recycle Ring ********************/

	ret = crossbow_hw_rcq_init(priv_p);
	if (ret)
		return ret;

	/******************** CCAM ********************/

	/* CROSSBOW_REG_READ(CCAM_CONTROL, &reg); */
	/* reg |= CCAM_CONTROL_CCAM_EN_MASK; */
	/* CROSSBOW_REG_WRITE(CCAM_CONTROL, reg); */

	/******************** MPM ********************/

	crossbow_hw_mpm_init(priv_p);

	/******************** CPPA ********************/

	/* CROSSBOW_REG_READ(CPPA_CONTROL, &reg); */
	/* reg |= CPPA_CONTROL_CPPA_EN_MASK; */
	/* CROSSBOW_REG_WRITE(CPPA_CONTROL, reg); */

	/******************** PBM ********************/

	CROSSBOW_REG_WRITE(PBM_CONTROL, PBM_CONTROL_PBM_EN_MASK);

	/******************** RXIB ********************/

	ret = crossbow_hw_rxib_init(priv_p);
	if (ret)
		return ret;

	/******************** CM7 ********************/

	ret = crossbow_hw_cm7_construct(priv_p);
	if (ret)
		return ret;

	return 0;
}

static int crossbow_init(struct udevice *dev)
{
	struct crossbow_priv_t *priv_p = dev_get_priv(dev);

	if (!priv_p->init) {
		int ret;

		ret = crossbow_hw_datapath_init(priv_p);
		if (ret)
			return ret;
		crossbow_env_active_port_init();
#if !defined(CROSSBOW_UT)
		ETHSW_OPEN(priv_p->ethsw_devp, priv_p->ethsw_ops);
#endif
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
	/* Ensure all reads are complete before updating consumer index */
	mb();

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
		int data_length;

		crossbow_dcache_invalidate(rxq_pd_p, sizeof(struct crossbow_pd_rxq_t));

		packet_p = (u8 *)(uintptr_t)(rxq_pd_p->address + CROSSBOW_RX_DATA_OFFSET);
		data_length = rxq_pd_p->data_length;

#if defined(CONFIG_BCM6775)
		crossbow_dcache_invalidate(packet_p, data_length);
#endif

		rxq_p->avail_pds--;

		crossbow_rxq_update(rxq_p);

#if defined(CROSSBOW_DEBUG)
		{
			static int receive_count;

			printf("RECV[%d]: %p, %d\n", receive_count, packet_p, data_length);

			receive_count++;

			/* { */
			/*     int i; */

			/*     for (i = 0; i < data_length; ++i) { */
			/*         if (i && !(i % 16)) */
			/*             printf("\n"); */

			/*         printf("%02x ", packet_p[i]); */
			/*     } */
			/*     printf("\n"); */
			/* } */
		}
#endif
		*packet_pp = packet_p;

		priv_p->stats.rx_packets++;
		priv_p->stats.rx_bytes += data_length;

		return data_length;
	}

	return -1;
}

static int crossbow_free_pkt(struct udevice *dev, uchar *packet, int length)
{
	if (packet) {
		struct crossbow_priv_t *priv_p = dev_get_priv(dev);

		priv_p->mpm_ops->free(priv_p->mpm_dev, packet);
		priv_p->stats.mpm_free++;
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

static inline u16 crossbow_txq_level(struct crossbow_priv_t *priv_p)
{
	struct crossbow_txq_t *txq_p = &priv_p->txq;
	volatile u32 *reg_p =
		CROSSBOW_REG_POINTER(TAM_ATXQ_SYSRAM_RING_CONSUMER_INDEX);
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

	/* Ensure descriptor writes are visible before updating producer index */
	wmb();

	CROSSBOW_REG_WRITE(TAM_ATXQ_SYSRAM_RING_PRODUCER_INDEX,
			   txq_p->producer_index);
}

static int crossbow_txq_write(struct udevice *dev, void *buffer, int length)
{
	struct crossbow_priv_t *priv_p = dev_get_priv(dev);
	struct crossbow_txq_t *txq_p = &priv_p->txq;

	if (likely(crossbow_txq_free_pds(priv_p))) {
		int tdma_index = crossbow_hw_phys_port_2_tdma_index(crossbow_active_port,
								    CROSSBOW_TXQ_INDEX);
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

		txq_pd.ddr.address = (uintptr_t)mpm_buffer_p;

		txq_pd.ddr.address_hi = 0;
		txq_pd.ddr.data_offset = 0;
		txq_pd.ddr.data_length = length;

		txq_pd.u64[1] = 0;

		txq_pd.dst_queue_id = tdma_index;
		txq_pd.sop = 1;
		txq_pd.eop = 1;

		txq_pd.mpm_data_free = 1;
		txq_pd.src_queue_type = 1; // CROSSBOW_PD_QUEUE_TYPE_TXQ
		txq_pd.host.svq_id = 0x1F; // CROSSBOW_SVQ_ID_INVALID;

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

		priv_p->stats.tx_packets++;
		priv_p->stats.tx_bytes += length;

		return 0;
	}

	return -1;
}

/**********************************************************************************
 *
 * Statistics
 *
 **********************************************************************************/

static void crossbow_hw_block_stats(struct crossbow_priv_t *priv_p)
{
	u32 rxib_config;
	u32 reg;
	int cm7_index;
	int phys_port;

	CROSSBOW_REG_READ(RXIB_CONFIG, &rxib_config);

	for (phys_port = 0; phys_port < CROSSBOW_PHYS_PORT_MAX; ++phys_port) {
		if ((1 << phys_port) & rxib_config) {
			printf("RXIB[%d]\n", phys_port);

			CROSSBOW_REG_i_READ(RXIB_RX_PIPELINE_OVERRUN_DISCARD_COUNTER__PORT_i,
					    phys_port, &reg);

			printf("\tRx Overrun %u\n", reg);

			CROSSBOW_REG_i_READ(RXIB_PARSER_PIPELINE_OVERRUN_DISCARD_COUNTER__PORT_i,
					    phys_port, &reg);

			printf("\tParser Overrun %u\n", reg);

			CROSSBOW_REG_i_READ(RXIB_PACKET_BUFFER_FULL_DISCARD_COUNTER__PORT_i,
					    phys_port, &reg);

			printf("\tBuffer Full %u\n", reg);

			CROSSBOW_REG_i_READ(RXIB_PARSER_DISCARD_COUNTER__PORT_i,
					    phys_port, &reg);

			printf("\tParser Drop %u\n", reg);
		}
	}

	for (cm7_index = 0; cm7_index < CROSSBOW_CM7_CORE_MAX; ++cm7_index) {
		u32 discards;

		CROSSBOW_REG_i_READ(PDP_WQ_FREE_COUNT_0, cm7_index, &reg);

		printf("WQ[%d]\n"
		       "\tLevel %d/%u\n", cm7_index,
		       CROSSBOW_WQ_REG_RECORD_MAX - reg,
		       CROSSBOW_WQ_REG_RECORD_MAX);

		CROSSBOW_REG_i_READ(PDP_DISPATCH_COUNTER_0, cm7_index, &reg);

		CROSSBOW_REG_i_READ(PDP_DISCARD_COUNTER_0, cm7_index, &discards);

		printf("\tPackets %u, Discards %u\n", reg, discards);
	}

	CROSSBOW_REG_READ(PDP_TOTAL_DISCARD_COUNTER, &reg);
	printf("PDP Total Discards: %u\n", reg);

	CROSSBOW_REG_READ(PDP_BACKPRESSURE_COUNTER, &reg);
	printf("PDP Backpressure: %u\n", reg);

	CROSSBOW_REG_READ(PFR_MPM_DISCARD_COUNTER, &reg);
	printf("PFR MPM Discards: %u\n", reg);

	CROSSBOW_REG_READ(PFR_SW_REQUESTED_DISCARD_COUNTER, &reg);
	printf("PFR FW Discards: %u\n", reg);

	CROSSBOW_REG_READ(PFR_STALL_COUNTER, &reg);
	printf("PFR Stalls: %u\n", reg);

	CROSSBOW_REG_READ(PFR_WATERMARK_COUNTER, &reg);
	printf("PFR Watermark: %u\n", reg);
}

struct crossbow_enet_txq_stats_t {
	u32 packets;
	union {
		struct {
			u32 lo;
			u32 hi;
		};
		u64 u64;
	} bytes;
	u32 discards;
	u16 level;
};

static void __crossbow_hw_tm_txq_stats_get(struct crossbow_priv_t *priv_p,
					   int tdma_index,
					   struct crossbow_enet_txq_stats_t *stats_p)
{
	tdma_pd_sysram_ring_pcindex_status_tmtxq_array_t pcindex;
	int bytes_index;

	CROSSBOW_REG_i_READ(TDMA_PD_SYSRAM_RING_PCINDEX_STATUS__TMTXQ_i,
			    tdma_index, &pcindex.u32);

	stats_p->level = pcindex.bits.producer_index - pcindex.bits.consumer_index;

	CROSSBOW_REG_i_READ(TAM_ACCEPTED_PKT_COUNTER__TMTXQ_i,
			    tdma_index, &stats_p->packets);

	bytes_index = tdma_index * 2;

	CROSSBOW_REG_i_READ(TAM_ACCEPTED_BYTES_COUNTER__ARR_i,
			    bytes_index, &stats_p->bytes.lo);

	CROSSBOW_REG_i_READ(TAM_ACCEPTED_BYTES_COUNTER__ARR_i,
			    (bytes_index + 1), &stats_p->bytes.hi);

	CROSSBOW_REG_i_READ(TAM_DISCARD_COUNTER__TMTXQ_i,
			    tdma_index, &stats_p->discards);
}

static void crossbow_hw_tm_txq_stats_dump(struct crossbow_priv_t *priv_p)
{
	int phys_port;

	for (phys_port = 0; phys_port < CROSSBOW_PHYS_PORT_MAX; ++phys_port) {
		int tdma_index = crossbow_hw_phys_port_2_tdma_index(phys_port,
								    CROSSBOW_TXQ_INDEX);
		struct crossbow_enet_txq_stats_t stats;

		printf("PHYS_PORT[%d]\n", phys_port);

		__crossbow_hw_tm_txq_stats_get(priv_p, tdma_index, &stats);

		printf("\tQUEUE[%u] Level %u/%lu, Packets %u, Bytes %llu, Discards %u (tdma_index %u)\n",
		       CROSSBOW_TXQ_INDEX,
		       stats.level, CROSSBOW_TXQ_SIZE, stats.packets,
		       stats.bytes.u64, stats.discards, tdma_index);
	}
}

void crossbow_hw_stats(struct crossbow_priv_t *priv_p)
{
	printf("Crossbow Statistics\n\n");

	crossbow_hw_block_stats(priv_p);

	crossbow_hw_tm_txq_stats_dump(priv_p);
}

static int do_crossbow_stats(struct cmd_tbl *cmdtp, int flag, int argc, char *const argv[])
{
	struct udevice *dev;
	struct crossbow_priv_t *priv_p;
	int ret;

	if (argc < 2)
		return CMD_RET_USAGE;

	ret = uclass_get_device_by_name(UCLASS_ETH, argv[1], &dev);
	if (ret) {
		printf("Device %s not found\n", argv[1]);
		return CMD_RET_FAILURE;
	}

	priv_p = dev_get_priv(dev);
	if (!priv_p) {
		printf("Failed to get private data for device %s\n", argv[1]);
		return CMD_RET_FAILURE;
	}

	crossbow_hw_stats(priv_p);

	printf("ENET\n"
	       "\tRx [Packets %u, Bytes %llu], Tx [Packets %u, Bytes %llu], Free %u\n",
	       priv_p->stats.rx_packets, priv_p->stats.rx_bytes,
	       priv_p->stats.tx_packets, priv_p->stats.tx_bytes,
	       priv_p->stats.mpm_free);

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(crossbow_stats, 2, 0, do_crossbow_stats,
	   "Show Crossbow hardware statistics",
	   "<device_name>\n"
	   "    - Display hardware stats for the specified Crossbow device");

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
#if !defined(CROSSBOW_UT)
	struct crossbow_priv_t *priv_p = dev_get_priv(dev);

	ETHSW_CLOSE(priv_p->ethsw_devp, priv_p->ethsw_ops);
#endif
	printf("Crossbow remove: resetting...\n");

	pmc_crossbow_reset();

	return 0;
}

static int crossbow_probe(struct udevice *dev)
{
	struct crossbow_priv_t *priv_p = dev_get_priv(dev);
	struct resource res;
	int ret;

	printf("Crossbow probe: starting\n");

	pmc_crossbow_reset();

	memset(priv_p, 0, sizeof(struct crossbow_priv_t));

	ret = dev_read_resource_byname(dev, "crossbow-base", &res);
	if (ret) {
		dev_err(dev, "Could not dev_read_resource_byname crossbow-base (%d)\n", ret);
		return ret;
	}
	priv_p->reg_base_p = devm_ioremap(dev, res.start, resource_size(&res));

#if !defined(CROSSBOW_UT)
	ETHSW_PROBE(dev, priv_p->ethsw_devp, priv_p->ethsw_ops);
#endif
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

#if defined(CROSSBOW_UT) || defined(CROSSBOW_UT_ENET)
	ut_arp_dev = dev;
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
