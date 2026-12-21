/*
    <:copyright-BRCM:2015:DUAL/GPL:standard

       Copyright (c) 2015 Broadcom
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

#ifndef RDP_COMMON_H_INCLUDED
#define RDP_COMMON_H_INCLUDED

/* Include common definitions shared between xrdp and crdp */
#include "rdp_common_ex.h"

#include "rdpa_types.h"

/* For U-Boot, define rdpa types and constants locally to avoid full rdpa_types.h dependency */

/* BDMF basic types */
typedef char bdmf_boolean;
typedef unsigned long long bdmf_phys_addr_t;

/* rdpa_port_type enum */
typedef enum
{
    rdpa_port_type_none,
    rdpa_port_gpon,
    rdpa_port_xgpon,
    rdpa_port_gspon,
    rdpa_port_hsp,
    rdpa_port_epon,
    rdpa_port_xepon,
    rdpa_port_gepon,
    rdpa_port_dsl,
    rdpa_port_epon_ae,
    rdpa_port_emac,
    rdpa_port_wlan,
    rdpa_port_gdx,
    rdpa_port_cpu,
    rdpa_port_bond,
    rdpa_port_sf2_emac,
    rdpa_vport_sq,
    rdpa_port_type__num_of
} rdpa_port_type;

/* Traffic direction enum */
typedef enum
{
    rdpa_dir_ds = 0,  /* Downstream */
    rdpa_dir_us = 1   /* Upstream */
} rdpa_traffic_dir;


#define BBH_ID_NUM_LAN 5
#define PROJ_DEFS_NUMBER_OF_EMACS 5

/* BDMF trace macros for U-Boot */
#ifndef BDMF_TRACE_ERR
#define BDMF_TRACE_ERR(fmt, args...) printf("ERROR: " fmt, ##args)
#endif
#ifndef BDMF_TRACE_RET
#ifndef BDMF_TRACE_RET_IF_COND
#define BDMF_TRACE_RET_IF_COND(cond, ret, fmt, args...) \
    do { \
        if (cond) { \
            printf("ERROR: " fmt, ##args); \
            return ret; \
        } \
    } while (0)
#endif
#define BDMF_TRACE_RET(rc, fmt, args...) do { BDMF_TRACE_ERR(fmt, ##args); return rc; } while(0)
#endif
#ifndef BDMF_ERR_NOENT
#define BDMF_ERR_NOENT -1
#endif


/* CRDP-specific parser definitions */
#define PARSER_EXCP_IP_FRAGMENT         (1 << 4) /* including first, middle or last fragment packet */
#define PARSER_EXCP_IP_VERSION_ERR      (1 << 5)
#define PARSER_EXCP_IP_MULCST_CTRL      (1 << 6) /* Set when Mcast Layer 3 Control match, identified by IP match */
#define PARSER_EXCP_ETH_BCAST           (1 << 7)
#define PARSER_EXCP_HDR_PARSE_ERR       (1 << 8) /* not enough bytes in the header to complete parsing of the packet */
#define PARSER_EXCP_IP_PKT_LEN_ERR      (1 << 9)
#define PARSER_EXCP_IP_L2_MULCST        (1 << 10) /* Set when Mcast Layer 2 match, identified by DA filter match */
#define PARSER_EXCP_L4_INV_5_TUPPLE     (1 << 11) /* Set when !(L4 proto=TCP|UDP|GRE|ESP|4in6|6in4) */
                                                  /* ASM FW: bit must be enabled to change TOS from 0 to 0xFF in exception path */
#define PARSER_EXCP_DOS_ATTACK          (1 << 14)
#define PARSER_EXCP_DNS                 (1 << 15)
#define PARSER_EXCP_GRE_VER_ERR         (1 << 16) /* GRE withe unrecgonized version (not 0 or 1) */
#define PARSER_EXCP_STATUS_BITS     (PARSER_EXCP_IP_HDR_LEN_ERR | PARSER_EXCP_CHKSUM_ERR | PARSER_EXCP_ETH_MULCST | PARSER_EXCP_IP_MULCST \
                                    | PARSER_EXCP_IP_FRAGMENT | PARSER_EXCP_IP_VERSION_ERR | PARSER_EXCP_IP_MULCST_CTRL | PARSER_EXCP_ETH_BCAST \
                                    | PARSER_EXCP_HDR_PARSE_ERR | PARSER_EXCP_IP_PKT_LEN_ERR |  PARSER_EXCP_IP_L2_MULCST | PARSER_EXCP_L4_INV_5_TUPPLE \
                                    | PARSER_EXCP_UDP_1588 | PARSER_EXCP_DHCP | PARSER_EXCP_DOS_ATTACK | PARSER_EXCP_DNS | PARSER_EXCP_GRE_VER_ERR)



#define PARSER_ENG_CFG_IP_FILTERS_IPV6_LSB          (1 << 0)
#define PARSER_ENG_CFG_LLC_SNAP                     (1 << 2)
#define PARSER_ENG_CFG_PPP_CODE_1_IPV6              (1 << 3)
#define PARSER_ENG_CFG_DIS_HDR_LEN_ERR              (1 << 4)
#define PARSER_ENG_CFG_IP_VER_ALWAYS_4              (1 << 5)
#define PARSER_ENG_CFG_ENABLE_IP_CHECKSUM_MISMATCH  (1 << 6)
#define PARSER_ENG_CFG_ENABLE_ICMP_IPV6             (1 << 7)
#define PARSER_ENG_CFG_IPV6_OR_HDR_ERR_COND         (1 << 8)
#define PARSER_ENG_CFG_ENABLE_IPV6_HOP_BY_HOP       (1 << 9)
#define PARSER_ENG_CFG_SELECT_MAC_MODE              (1 << 10)
#define PARSER_ENG_CFG_IPV6_MCAST_MODE_1            (1 << 11)
#define PARSER_ENG_CFG_DIS_IPV4_PAD_LEN_ERR         (1 << 13)
#define PARSER_ENG_CFG_DIS_IPV6_PAD_LEN_ERR         (1 << 14)
#define PARSER_ENG_CFG_AH_IPV6                      (1 << 15)
#define PARSER_ENG_CFG_AH_IPV4                      (1 << 16)
#define PARSER_ENG_CFG_IPV4_CHEKSUM_NO_0xFFFF       (1 << 18)
#define PARSER_ENG_CFG_DIS_IPV4_OVER_IPV6           (1 << 19)
#define PARSER_ENG_CFG_DIS_IPV6_OVER_IPV4           (1 << 20)
#define PARSER_ENG_CFG_YL_MODE                      (1 << 21)
#define PARSER_ENG_CFG_ENABLE_MC_BC_BITS_IC_KEY     (1 << 22)
#define PARSER_ENG_CFG_MASK_L2_L3_VALID_KEY         (1 << 23)

#define PARSER_ENG_CFG_IPV4_ZERO_DETECT             (1 << 24)
#define PARSER_ENG_CFG_IPV6_ZERO_DETECT             (1 << 25)

/* eng_conf register default configuration*/
#define PARSER_ENG_CFG_DEFAULT          (PARSER_ENG_CFG_AH_IPV4 | PARSER_ENG_CFG_AH_IPV6 | PARSER_ENG_CFG_LLC_SNAP | PARSER_ENG_CFG_ENABLE_IP_CHECKSUM_MISMATCH | PARSER_ENG_CFG_PPP_CODE_1_IPV6 | PARSER_ENG_CFG_ENABLE_MC_BC_BITS_IC_KEY)

#define PARSER_DOS_REASON_MASK              0x3FFF
#define PARSER_DOS_REASON_MAC_SPOOF         (1 << 0)
#define PARSER_DOS_REASON_IP_LAND           (1 << 1)
#define PARSER_DOS_REASON_TCP_BLAT          (1 << 2)
#define PARSER_DOS_REASON_UDP_BLAT          (1 << 3)
#define PARSER_DOS_REASON_TCP_NULL_SCAN     (1 << 4)
#define PARSER_DOS_REASON_TCP_XMAS_SCAN     (1 << 5)
#define PARSER_DOS_REASON_TCP_SYNFIN_SCAN   (1 << 6)
#define PARSER_DOS_REASON_TCP_SYN_ERROR     (1 << 7)
#define PARSER_DOS_REASON_TCP_SHORT_HDR     (1 << 8)
#define PARSER_DOS_REASON_TCP_FRAG_ERROR    (1 << 9)
#define PARSER_DOS_REASON_ICMPV4_FRAGMENT   (1 << 10)
#define PARSER_DOS_REASON_ICMPV6_FRAGMENT   (1 << 11)
#define PARSER_DOS_REASON_ICMPV4_LONG_PING  (1 << 12)
#define PARSER_DOS_REASON_ICMPV6_LONG_PING  (1 << 13)
/* disable blat as default as used by QA, enable from system configuration */
#define PARSER_DOS_REASON_MASK_BITS         (PARSER_DOS_REASON_MAC_SPOOF | PARSER_DOS_REASON_IP_LAND | PARSER_DOS_REASON_TCP_NULL_SCAN | PARSER_DOS_REASON_TCP_XMAS_SCAN | PARSER_DOS_REASON_TCP_SYNFIN_SCAN | \
                                            PARSER_DOS_REASON_TCP_SYN_ERROR | PARSER_DOS_REASON_TCP_SHORT_HDR | PARSER_DOS_REASON_TCP_FRAG_ERROR | PARSER_DOS_REASON_ICMPV4_FRAGMENT | \
                                            PARSER_DOS_REASON_ICMPV6_FRAGMENT | PARSER_DOS_REASON_ICMPV4_LONG_PING | PARSER_DOS_REASON_ICMPV6_LONG_PING)

#define PARSER_MAX_ICMPV4_SIZE              576   /* rfc1812 section 4.3.2.3 */
#define PARSER_MAX_ICMPV6_SIZE              1500  /* MTU */
#define PARSER_MAC_MODE                     0x400

/* CRDP-specific DMA buffer size enum */
typedef enum
{
    DMA_BUFSIZE_128  = 0,
    DMA_BUFSIZE_256  = 1,
    DMA_BUFSIZE_320  = 1,
    DMA_BUFSIZE_512  = 2,
    DMA_BUFSIZE_640  = 2,
    DMA_BUFSIZE_1024 = 3,
    DMA_BUFSIZE_1280 = 3,
    DMA_BUFSIZE_2048 = 4,
    DMA_BUFSIZE_2560 = 4,
} drv_rnr_dma_bufsize_t;

typedef enum  ddr_buf_size_e
{
    BUF_256 = 0,
    BUF_512,
    BUF_1024,
    BUF_2048,
    BUF_320,
    BUF_640,
    BUF_1280,
    BUF_2560
} ddr_buf_size_e;

/* CRDP-specific table size enum */
typedef enum
{
    hash_max_16_entries_per_engine,
    hash_max_32_entries_per_engine,
    hash_max_64_entries_per_engine,
    hash_max_128_entries_per_engine,
    hash_max_256_entries_per_engine,
    hash_max_512_entries_per_engine,
    hash_max_1k_entries_per_engine,
    hash_max_1_125k_entries_per_engine = 8,
    hash_max_1_25k_entries_per_engine = 9,
} tbl_size_e;

/* CRDP-specific dpi_params_t struct */
typedef struct
{
    uint32_t max_pkt_size;
    uint32_t headroom_size;
    bcm_tag_t bcmsw_tag;
    ddr_addr rdp_phy_ddr_rnr_tables_base; /* runner tables DDR base address */
    void *rdp_ddr_rnr_tables_base_virt;   /* runner tables DDR0 virtual base address */
    bdmf_phys_addr_t rdp_ddr_rnr_tables_base_phys; /* runner tables DDR0 physical base address */
    uint32_t rnr_tables_mem_size;
    uint32_t rnr_tables_mem_used;
#if IS_ENABLED(CONFIG_BCM_HW_FIREWALL)
    ddr_addr rdp_phy_ddr_ddos_tables_base; /* runner tables DDR base address */
    void *rdp_ddr_ddos_tables_base_virt;   /* runner tables DDR0 virtual base address */
    bdmf_phys_addr_t rdp_ddr_ddos_tables_base_phys; /* runner tables DDR0 physical base address */
    uint32_t ddos_tables_mem_size;
#endif
    void *rdp_ddr_pkt_base_virt;          /* fpm pool DDR0 virtual base address for unicast packets */
    bdmf_phys_addr_t rdp_ddr_pkt_base_phys;  /* fpm pool DDR0 physical base address for unicast packets */
    uint32_t fpm_buf_size;
    uint32_t fpm_pool_size_tokens_set;  /* defines mutiplicators set for pools */
    int xfi_port;
    uint32_t bbh_id_gbe_wan; /* bbh_id for gbe port */
    uint16_t number_of_ds_queues; /**< define the number of queue for DS queues */
    uint16_t number_of_us_queues; /**< define the number of queue for US queues */
    uint16_t number_of_service_queues; /**< define the number of queue for SERVICE queues */
    uint16_t number_of_cpu_rx_gsu_queues; /**< define the number of queue for GSU CPU RX queues */
    uint8_t  number_of_lan_port;
    uint16_t number_of_lan_queues[PROJ_DEFS_NUMBER_OF_EMACS];
    fpm_token_allocation_t fpm_tokens_allocation; /**< define allocations for US/DS/CPU/WLAN */
    bufmng_group_allocation_t bufmng_group_allocation; /**< define allocations of buffer mananager groups */
    bufmng_port_reservation_t bufmng_port_reservation;  /**< define FPM token reservations for ports */
    bdmf_boolean fpm_token_allocation_user_mode; /**< use user mode UG*/
    uint8_t num_of_wlan_ports;
    uint8_t num_of_dhd_radios;  /**< active number of DHD radios */
    uint16_t dhd_rsv_tokens[4];
    uint8_t xepon_on;
    uint32_t g9991_port_vec;
    uint32_t g9991_bbh_vec;
    tbl_size_e iptv_table_size;
    tbl_size_e arl_table_size;
    uint32_t dhd_offload_bitmask;
    uint32_t fpm_pool_memory_size;
    uint32_t active_pon_ports_count;  /**< define the number active pysical WAN ports (not emac) */
    /* XPE */
    uint16_t xpe_prog_addr; /* Address of the XPE func in the first processing image.
                             *  Assumption is that address will be same for all images */
    uint8_t xpe_prog_size;
} dpi_params_t;


/* CRDP-specific port mapping structure */
typedef struct {
    uint8_t bb_rx_id;
    uint8_t bbh_tx_id;
    uint8_t bb_tx_id;
    int bbh_queue;
    uint8_t tx_runner_core;
#if defined(MULTIPLE_BBH_TX_LAN)
    uint8_t core_index;
#endif    
    uint8_t viq;
    uint8_t tm_ds_index; /* used for multiple DS TM cores / incase of US value is 0 */
    uint8_t tm_index;  /* used for dynamic TM core according to ports rate */
#if defined(TM_C_CODE)
    uint8_t tm_identity;
#endif
    char name[20];
    uint8_t pattern_match_filter_mask;
} port_mapping_t;

extern port_mapping_t emac_port_mapping[];
#ifdef CONFIG_BCM_TCONT
extern port_mapping_t pon_port_mapping[];
#endif

#if defined(SF2_SUPPORT)
extern port_mapping_t sf2_emac_port_mapping[];
#endif
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
extern port_mapping_t dsl_port_mapping[];
#endif

#endif /*RDP_COMMON_H_INCLUDED*/
