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

/* XRDP-specific parser definitions */
#if CHIP_VER < RDP_GEN_60
#define PARSER_EXCP_DISABLE_IP_LEN_ERR  (1 << 4)
#define PARSER_EXCP_DISABLE_IP_VER_TEST (1 << 5)
#define PARSER_EXCP_PPP_CODE_1_PROTOCOL (1 << 7) /* defines the protocol of ppp_code_1 (1 - IPv6, 0 - IPv4) in register PPP_IP_Protocol_Code*/
#define PARSER_EXCP_IP_L2_MULCST        (1 << 10)
#define PARSER_EXCP_L4_INV_5_TUPPLE     (1 << 11)
#define PARSER_EXCP_MAC_SPOOF           (1 << 3) /* MAC_SPOF bit is located in bit [3] on the eng_conf register (ENG)*/
#define PARSER_EXCP_STATUS_BITS     (PARSER_EXCP_IP_HDR_LEN_ERR | PARSER_EXCP_CHKSUM_ERR | PARSER_EXCP_ETH_MULCST | PARSER_EXCP_IP_MULCST \
                                    | PARSER_EXCP_PPP_CODE_1_PROTOCOL | PARSER_EXCP_IP_L2_MULCST | PARSER_EXCP_L4_INV_5_TUPPLE \
                                    | PARSER_EXCP_UDP_1588 | PARSER_EXCP_DHCP)
#define PARSER_AH_DETECTION                 0x18000 | PARSER_EXCP_MAC_SPOOF /* eng_conf register default configuration*/

#else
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

#if CHIP_VER >= RDP_GEN_62
#define PARSER_ENG_CFG_IPV4_ZERO_DETECT             (1 << 24)
#define PARSER_ENG_CFG_IPV6_ZERO_DETECT             (1 << 25)
#endif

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
#endif

/* XRDP-specific DMA buffer size enum */
#if CHIP_VER < RDP_GEN_60
/* The _320x sizes are not supported, but used for compatibility with newer code */
typedef enum
{
    DMA_BUFSIZE_128  = 0,
    DMA_BUFSIZE_256_320  = 1,
    DMA_BUFSIZE_512_640  = 2,
    DMA_BUFSIZE_1024_1280 = 3,
    DMA_BUFSIZE_2048_2560 = 4,
} drv_rnr_dma_bufsize_t;

typedef enum  ddr_buf_size_e
{
    BUF_256 = 0,
    BUF_512,
    BUF_1K,
    BUF_2K,
    BUF_4K
} ddr_buf_size_e;
#else
typedef enum
{
    DMA_BUFSIZE_128  = 0,
    DMA_BUFSIZE_256_320  = 1,
    DMA_BUFSIZE_512_640  = 2,
    DMA_BUFSIZE_1024_1280 = 3,
    DMA_BUFSIZE_2048_2560 = 4,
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
#endif

/* XRDP-specific table size enum */
typedef enum
{
    hash_max_16_entries_per_engine,
    hash_max_32_entries_per_engine,
    hash_max_64_entries_per_engine,
    hash_max_128_entries_per_engine,
    hash_max_256_entries_per_engine,
    hash_max_512_entries_per_engine,
    hash_max_1k_entries_per_engine,
#if CHIP_VER == RDP_GEN_40
    hash_max_1_5k_entries_per_engine,
#endif
#if CHIP_VER >= RDP_GEN_61
    hash_max_1_125k_entries_per_engine = 8,
    hash_max_1_25k_entries_per_engine = 9,
#endif
} tbl_size_e;

/* XRDP-specific dpi_params_t struct */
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
    uint32_t fpm_buf_size_mode;    /* 0 - 256x mode, 1 - 320x mode */
    uint32_t fpm_pool_size_tokens_set;  /* defines mutiplicators set for pools */
    int xfi_port;
    uint32_t bbh_id_gbe_wan; /* bbh_id for gbe port */
    uint16_t number_of_ds_queues; /**< define the number of queue for DS queues */
    uint16_t number_of_us_queues; /**< define the number of queue for US queues */
    uint16_t number_of_service_queues; /**< define the number of queue for SERVICE queues */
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
    rdpa_usxgmiim_cfg_t bbh_tx_port_cfg;
    ports_profile_t port_profiles[BBH_ID_NUM];
    rdpa_tm_core_emac_map tm_core_emac_map;
    uint32_t active_pon_ports_count;  /**< define the number active pysical WAN ports (not emac) */
    /* XPE */
    uint16_t xpe_prog_addr; /* Address of the XPE func in the first processing image.
                             *  Assumption is that address will be same for all images */
    uint8_t xpe_prog_size;
} dpi_params_t;

/* XRDP-specific CPU IDs */
#define BB_ID_CPU4 (BB_ID_LAST + 5)  /* WLAN0 */
#define BB_ID_CPU5 (BB_ID_LAST + 6)  /* WLAN1 */
#define BB_ID_CPU6 (BB_ID_LAST + 7)  /* WLAN2 */
#define BB_ID_CPU7 (BB_ID_LAST + 8)  /* WLAN3 */

/* XRDP-specific port mapping structure */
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
} port_mapping_t;

extern uint32_t port_vport_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS];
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

/* port_mapping API */

/* DS channel (index which is used to access egress TM DS elements) */
static inline int16_t port_mapping_channel_get(rdpa_port_type type, uint32_t index)
{
    int16_t channel = 0;

    switch (type)
    {
    case rdpa_port_epon_ae:
        break;

    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
#if defined(BCM63158)
        channel = emac_port_mapping[index].bbh_queue;
#else
        channel = index; /* (bbh_queue is not a unique number) */
#endif
#if defined(TM_CORE_LOAD_BALANCING)
        if (emac_port_mapping[index].tm_identity == TM_PON_DSL_AE)
            channel += RDD_US_CHANNEL_OFFSET_ETHWAN;
#endif
        break;

#if defined(SF2_SUPPORT)
    case rdpa_port_sf2_emac:
        if (!((1 << index) & OUTBOUND_SF2_PORTS_MASK))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        channel = sf2_emac_port_mapping[index].bbh_queue;
        break;
#endif

#ifdef CONFIG_BCM_TCONT
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
#if defined(TM_CORE_LOAD_BALANCING)
        channel = RDD_US_CHANNEL_OFFSET_TCONT;
#endif
        break;
#endif

#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
#if defined(TM_CORE_LOAD_BALANCING)
        channel = RDD_US_CHANNEL_OFFSET_DSL;
#endif
        break;
#endif

    case rdpa_port_cpu:
        break;
    default:
        BDMF_TRACE_ERR("[%s] Invalid type %d\n", __FUNCTION__, type);
    }
    return channel;
}

static inline int16_t channel_to_port_mapping_index_get(rdpa_port_type type, uint32_t channel)
{
    int16_t index = 0;

    switch (type)
    {
    case rdpa_port_emac:
    case rdpa_vport_sq:
        index = channel; /* (bbh_queue is not a unique number) */
#if defined(TM_CORE_LOAD_BALANCING) || defined(BCM63158)
        {
            uint16_t i;

            for (i = 0 ; i <= BBH_ID_NUM_LAN; i++)
            {
                if (channel == emac_port_mapping[i].bbh_queue && PORT_MAPPING_ENTRY_IS_VALID(i))
                    index = i;
            }
        }
#endif
        break;

#if defined(SF2_SUPPORT)
    case rdpa_port_sf2_emac:
        {
            uint16_t i;

            for( i = 0 ; i < rdpa_emac__num_of; i++)
                if ((((1 << i) & OUTBOUND_SF2_PORTS_MASK)) && (channel == sf2_emac_port_mapping[i].bbh_queue))
                    index = i;
        }
        return index;
#endif



#ifdef CONFIG_BCM_TCONT
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_epon:
    case rdpa_port_xepon:
    case rdpa_port_epon_ae:
        index = 0;
        break;
#endif
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        return 0;
#endif

    default:
        BDMF_TRACE_ERR("[%s] Invalid type %d\n", __FUNCTION__, type);
    }
    return index;
}

#ifdef TM_C_CODE
static inline tm_identifier_e port_mapping_tm_identity_get(rdpa_port_type type, uint32_t index)
{
    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            return TM_ERROR;
        }

/* TODO AE SUPPORT AE for 68375 */
#if (defined(BCM6888) || defined(BCM6837) || defined(BCM68565B0))
        /* special handle for AE to US core in 6888 and 6837 and 68375 */
        if (emac_port_mapping[index].bb_rx_id == BB_ID_RX_BBH_AE)
            return TM_PON_DSL_AE;
#endif

        return emac_port_mapping[index].tm_identity;

#ifdef CONFIG_BCM_TCONT
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_epon:
    case rdpa_port_xepon:
    case rdpa_port_epon_ae:
        return TM_PON_DSL_AE; 
#endif

#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        return TM_PON_DSL_AE; 
#endif

    default:
        BDMF_TRACE_ERR("[%s] Invalid type %d\n", __FUNCTION__, type);
        return TM_ERROR;
    }
}

static inline int8_t port_mapping_tm_identity_set(rdpa_port_type type, uint32_t index, tm_identifier_e value)
{
    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
            BDMF_TRACE_RET(BDMF_ERR_NOENT, "[%s] Invalid index %d\n", __FUNCTION__, index);

        bdmf_trace("repalace  emac_port_mapping[index].tm_identity index=%d identity=%d\n", index, value);
        emac_port_mapping[index].tm_identity = value;
        return  0;

    default:
        BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "[%s] Not supported type %d\n", __FUNCTION__, type);
    }
}
#endif

static inline uint8_t port_mapping_tm_index_get(rdpa_port_type type, uint32_t index)
{
    uint8_t tm_index = 0;
    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        tm_index = emac_port_mapping[index].tm_index;
        break;

#if defined(SF2_SUPPORT)
    case rdpa_port_sf2_emac:
        if (!((1 << index) & OUTBOUND_SF2_PORTS_MASK))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }

        tm_index = sf2_emac_port_mapping[index].tm_index;
        break;
#endif

#ifdef CONFIG_BCM_TCONT
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_epon:
    case rdpa_port_xepon:
    case rdpa_port_epon_ae:
        tm_index = pon_port_mapping[0].tm_index;
        break;
#endif

#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        return dsl_port_mapping[0].tm_index;
#endif

    case rdpa_port_cpu:
        break;

    default:
        BDMF_TRACE_ERR("[%s] Invalid type %d\n", __FUNCTION__, type);
    }
    return tm_index;
}

static inline int8_t port_mapping_tm_index_set(rdpa_port_type type, uint32_t index, uint8_t tm_index)
{
    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
            BDMF_TRACE_RET(BDMF_ERR_NOENT, "[%s] Invalid index %d\n", __FUNCTION__, index);
        emac_port_mapping[index].tm_index = tm_index;
        break;

#if defined(SF2_SUPPORT)
    case rdpa_port_sf2_emac:
        if (!((1 << index) & OUTBOUND_SF2_PORTS_MASK))
            BDMF_TRACE_RET(BDMF_ERR_NOENT, "[%s] Invalid index %d\n", __FUNCTION__, index);
        sf2_emac_port_mapping[index].tm_index = tm_index;
        break;
#endif

    default:
        BDMF_TRACE_RET(BDMF_ERR_NOENT, "[%s] Invalid type %d\n", __FUNCTION__, type);
    }
    return 0;
}

static inline uint8_t port_mapping_tx_runner_core_get(rdpa_port_type type, uint32_t index)
{
    uint8_t tx_core = 0;

    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        tx_core = emac_port_mapping[index].tx_runner_core;
        break;
    case rdpa_vport_sq:
        tx_core = rdp_core_to_image_map[service_queues_runner_image];
        break;

#if defined(SF2_SUPPORT)
    case rdpa_port_sf2_emac:
        if (!((1 << index) & OUTBOUND_SF2_PORTS_MASK))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        tx_core = sf2_emac_port_mapping[index].tx_runner_core;
        break;
#endif

#ifdef CONFIG_BCM_TCONT
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_epon:
    case rdpa_port_xepon:
    case rdpa_port_epon_ae:
        tx_core = pon_port_mapping[0].tx_runner_core;
        break;
#endif
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        return dsl_port_mapping[0].tx_runner_core;
#endif
    default:
        BDMF_TRACE_ERR("[%s] Invalid type %d\n", __FUNCTION__, type);
    }

    BUG_ON(tx_core >= NUM_OF_RUNNER_CORES);

    return tx_core;
}

static inline int8_t port_mapping_tx_runner_core_set(rdpa_port_type type, uint32_t index, uint8_t tx_runner_core)
{
    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
            BDMF_TRACE_RET(BDMF_ERR_NOENT, "[%s] Invalid index %d\n", __FUNCTION__, index);
        emac_port_mapping[index].tx_runner_core = tx_runner_core;
        break;
#if defined(SF2_SUPPORT)
    case rdpa_port_sf2_emac:
        if (!((1 << index) & OUTBOUND_SF2_PORTS_MASK))
            BDMF_TRACE_RET(BDMF_ERR_NOENT, "[%s] Invalid index %d\n", __FUNCTION__, index);
        sf2_emac_port_mapping[index].tx_runner_core = tx_runner_core;
        break;
#endif
#ifdef CONFIG_BCM_TCONT
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_epon:
    case rdpa_port_xepon:
    case rdpa_port_epon_ae:
        pon_port_mapping[index].tx_runner_core = tx_runner_core;
        break;
#endif
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        if (index > 0)
            BDMF_TRACE_RET(BDMF_ERR_NOENT, "[%s] Invalid index %d\n", __FUNCTION__, index);
        dsl_port_mapping[index].tx_runner_core = tx_runner_core;
        break;
#endif

    default:
        BDMF_TRACE_RET(BDMF_ERR_NOENT, "[%s] Invalid type %d\n", __FUNCTION__, type);
    }
    return 0;
}

static inline uint8_t port_mapping_bbh_queue_get(rdpa_port_type type, uint32_t index)
{
    uint8_t bbh_queue = 0;
    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }

        bbh_queue = emac_port_mapping[index].bbh_queue;
        break;

#if defined(SF2_SUPPORT)
    case rdpa_port_sf2_emac:
        if (!((1 << index) & OUTBOUND_SF2_PORTS_MASK))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        bbh_queue = sf2_emac_port_mapping[index].bbh_queue;
        break;
#endif

#ifdef CONFIG_BCM_TCONT
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_epon:
    case rdpa_port_xepon:
    case rdpa_port_epon_ae:
        bbh_queue = pon_port_mapping[0].bbh_queue;
        break;
#endif

#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        return dsl_port_mapping[0].bbh_queue;
#endif

    default:
        BDMF_TRACE_ERR("[%s] Invalid type %d\n", __FUNCTION__, type);
    }
    return bbh_queue;
}

static inline int port_mapping_bbh_queue_set(rdpa_port_type type, uint32_t index, uint8_t bbh_queue)
{
    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
            BDMF_TRACE_RET(BDMF_ERR_NOENT, "[%s] Invalid index %d\n", __FUNCTION__, index);
        emac_port_mapping[index].bbh_queue = bbh_queue;
        break;

#if defined(SF2_SUPPORT)
    case rdpa_port_sf2_emac:
        if (!((1 << index) & OUTBOUND_SF2_PORTS_MASK))
            BDMF_TRACE_RET(BDMF_ERR_NOENT, "[%s] Invalid index %d\n", __FUNCTION__, index);
        sf2_emac_port_mapping[index].bbh_queue = bbh_queue;
        break;
#endif

    default:
        BDMF_TRACE_RET(BDMF_ERR_NOENT, "[%s] Invalid type %d\n", __FUNCTION__, type);
    }
    return 0;
}

static inline uint8_t port_mapping_get_bbh_queue_by_channel_id(rdpa_port_type type, int16_t channel_id)
{
    uint8_t index = channel_to_port_mapping_index_get(type, channel_id);
    return port_mapping_bbh_queue_get(type, index);
}

static inline uint8_t port_mapping_bb_rx_id_get(rdpa_port_type type, uint32_t index)
{
    uint8_t bb_rx_id = 0;

    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        bb_rx_id = emac_port_mapping[index].bb_rx_id;
        break;

#if defined(SF2_SUPPORT)
    case rdpa_port_sf2_emac:
        if (!((1 << index) & OUTBOUND_SF2_PORTS_MASK))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        bb_rx_id = sf2_emac_port_mapping[index].bb_rx_id;
        break;
#endif

#ifdef CONFIG_BCM_TCONT
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_epon:
    case rdpa_port_xepon:
    case rdpa_port_epon_ae:
        bb_rx_id = pon_port_mapping[0].bb_rx_id;
        break;
#endif

#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        return dsl_port_mapping[0].bb_rx_id;
#endif

    case rdpa_port_cpu:
    case rdpa_port_wlan:
    case rdpa_port_gdx:
    case rdpa_port_bond:
        /* No bb_rx_id in those cases - return 0 */
        break;
    default:
        BDMF_TRACE_ERR("[%s] Invalid type %d\n", __FUNCTION__, type);
    }
    return bb_rx_id;
}

static inline uint8_t port_mapping_bbh_tx_id_get(rdpa_port_type type, uint32_t index)
{
    uint8_t bbh_tx_id = 0;
    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        bbh_tx_id = emac_port_mapping[index].bbh_tx_id;
        break;

#if defined(SF2_SUPPORT)
    case rdpa_port_sf2_emac:
        if (!((1 << index) & OUTBOUND_SF2_PORTS_MASK))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        bbh_tx_id = sf2_emac_port_mapping[index].bbh_tx_id;
        break;
#endif

#ifdef CONFIG_BCM_TCONT
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_epon:
    case rdpa_port_xepon:
    case rdpa_port_epon_ae:
        bbh_tx_id = pon_port_mapping[0].bbh_tx_id;
        break;
#endif

#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        return dsl_port_mapping[0].bbh_tx_id;
#endif

    default:
        BDMF_TRACE_ERR("[%s] Invalid type %d\n", __FUNCTION__, type);
    }
    return bbh_tx_id;
}

static inline uint8_t port_mapping_bb_tx_id_get(rdpa_port_type type, uint32_t index)
{
    uint8_t bb_tx_id = 0;
    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }

        bb_tx_id = emac_port_mapping[index].bb_tx_id;
        break;

#if defined(SF2_SUPPORT)
    case rdpa_port_sf2_emac:
        if (!((1 << index) & OUTBOUND_SF2_PORTS_MASK))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        bb_tx_id = sf2_emac_port_mapping[index].bb_tx_id;
        break;
#endif

#ifdef CONFIG_BCM_TCONT
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_epon:
    case rdpa_port_xepon:
    case rdpa_port_epon_ae:
        bb_tx_id = pon_port_mapping[0].bb_tx_id;
        break;
#endif

#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        return dsl_port_mapping[0].bb_tx_id;
#endif



    default:
        BDMF_TRACE_ERR("[%s] Invalid type %d\n", __FUNCTION__, type);
    }
    return bb_tx_id;
}

static inline uint8_t port_mapping_viq_get(rdpa_port_type type, uint32_t index)
{
    uint8_t viq = 0;
    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        viq = emac_port_mapping[index].viq;
        break;

#if defined(SF2_SUPPORT)
    case rdpa_port_sf2_emac:
        if (!((1 << index) & OUTBOUND_SF2_PORTS_MASK))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        viq = sf2_emac_port_mapping[index].viq;
        break;
#endif

#ifdef CONFIG_BCM_TCONT
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_epon:
    case rdpa_port_xepon:
    case rdpa_port_epon_ae:
        viq = pon_port_mapping[0].viq;
        break;
#endif

#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        return dsl_port_mapping[0].viq;
#endif

    default:
        BDMF_TRACE_ERR("[%s] Invalid type %d\n", __FUNCTION__, type);
    }
    return viq;
}

static inline uint8_t port_mapping_viq_set(rdpa_port_type type, uint32_t index, uint8_t viq)
{
    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
            BDMF_TRACE_RET(BDMF_ERR_NOENT, "[%s] Invalid index %d\n", __FUNCTION__, index);
        emac_port_mapping[index].viq = viq;
        break;
#if defined(SF2_SUPPORT)
    case rdpa_port_sf2_emac:
        if (!((1 << index) & OUTBOUND_SF2_PORTS_MASK))
            BDMF_TRACE_RET(BDMF_ERR_NOENT, "[%s] Invalid index %d\n", __FUNCTION__, index);
        sf2_emac_port_mapping[index].viq = viq;
        break;
#endif
#ifdef CONFIG_BCM_TCONT
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_epon:
    case rdpa_port_xepon:
    case rdpa_port_epon_ae:
        pon_port_mapping[0].viq = viq;
        break;
#endif
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        dsl_port_mapping[0].viq = viq;
        break;
#endif
    default:
        BDMF_TRACE_RET(BDMF_ERR_NOENT, "[%s] Invalid type %d\n", __FUNCTION__, type);
    }
    return 0;
}

static inline uint8_t port_mapping_get_tx_runner_core_by_channel_id(rdpa_port_type type, int16_t channel_id)
{
    uint32_t index = channel_to_port_mapping_index_get(type, channel_id);
    return port_mapping_tx_runner_core_get(type, index);
}

static inline uint8_t port_mapping_tm_ds_index_get(rdpa_port_type type, uint32_t index)
{
#if defined (MULTIPLE_BBH_TX_LAN) || defined(TM_CORE_LOAD_BALANCING)
    uint8_t tm_index = 0;
    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        tm_index = emac_port_mapping[index].tm_ds_index;
        break;


#if defined(SF2_SUPPORT)
    case rdpa_port_sf2_emac:
        if (!((1 << index) & OUTBOUND_SF2_PORTS_MASK))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        tm_index = sf2_emac_port_mapping[index].tm_ds_index;
        break;
#endif

#ifdef CONFIG_BCM_TCONT
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_epon:
    case rdpa_port_xepon:
    case rdpa_port_epon_ae:
        tm_index = pon_port_mapping[0].tm_ds_index;
        break;
#endif
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        return dsl_port_mapping[0].tm_ds_index;
#endif
    default:
        BDMF_TRACE_ERR("[%s] Invalid type %d\n", __FUNCTION__, type);
    }
    return tm_index;
#else
    return 0;
#endif
}

static inline uint8_t port_mapping_get_tm_index_by_channel_id(rdpa_port_type type, int16_t channel_id)
{
#if defined(MULTIPLE_BBH_TX_LAN)
    uint8_t index = channel_to_port_mapping_index_get(type, channel_id);
    return port_mapping_tm_ds_index_get(type, index);
#else
    return 0;
#endif
}

static inline uint8_t port_mapping_core_index_get(rdpa_port_type type, uint32_t channel_id)
{
    uint8_t core_index = 0;
#if defined(MULTIPLE_BBH_TX_LAN)

    uint8_t index = channel_to_port_mapping_index_get(type, channel_id);

    switch (type)
    {
    case rdpa_port_emac:
        if (index > BBH_ID_NUM_LAN || !PORT_MAPPING_ENTRY_IS_VALID(index))
        {
            BDMF_TRACE_ERR("[%s] Invalid index %d\n", __FUNCTION__, index);
            break;
        }
        core_index = emac_port_mapping[index].core_index;
        break;

#ifdef CONFIG_BCM_TCONT
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_epon:
    case rdpa_port_xepon:
    case rdpa_port_epon_ae:
        core_index = pon_port_mapping[0].core_index;
        break;
#endif
    default:
        BDMF_TRACE_ERR("[%s] Invalid type %d\n", __FUNCTION__, type);
    }
#endif    
    return core_index;
}

#if !defined(CONFIG_CPU_RX_FROM_XPM)
#define __RDD_QM_QUEUE_CPU_RX_NORMAL__ QM_QUEUE_CPU_RX_COPY_NORMAL
#define __RDD_QM_QUEUE_CPU_RX_EXCLUSIVE__ QM_QUEUE_CPU_RX_COPY_EXCLUSIVE
#define __RDD_QM_QUEUE_CPU_RX_GDX__ QM_QUEUE_CPU_RX_COPY_GDX
#else
#define __RDD_QM_QUEUE_CPU_RX_NORMAL__ QM_QUEUE_CPU_RX_NORMAL
#define __RDD_QM_QUEUE_CPU_RX_EXCLUSIVE__ QM_QUEUE_CPU_RX_EXCLUSIVE
#define __RDD_QM_QUEUE_CPU_RX_GDX__ QM_QUEUE_CPU_RX_GDX
#endif

#if !defined(CONFIG_BCM_CACHE_COHERENCY)
typedef uint64_t budget_mngr_t;
#else
typedef atomic64_t budget_mngr_t;
#endif

#endif /*RDP_COMMON_H_INCLUDED*/
