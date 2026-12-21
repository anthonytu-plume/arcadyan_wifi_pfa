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

#ifndef RDP_COMMON_SHARED_H_INCLUDED
#define RDP_COMMON_SHARED_H_INCLUDED

#include "bdmf_shell.h"

#include "rdd_crc.h"
#include "rdp_platform.h"
#include "bcm_rdp_arch.h"

#if (CHIP_VER >= RDP_GEN_100)
#include "packing.h"
#include "rdd_data_structures_auto.h"
#endif

#if defined(DEBUG_DAEMON) && !defined(RDP_SIM)
#include "rdd_debug_daemon.h"
#endif

#if defined(__KERNEL__)
#include <bcm_pkt_lengths.h>
#endif

/* Compatibility with non TM C code */
#ifndef TM_C_CODE
#define TM_MAX_GROUP    1
#endif

/* Common parser definitions */
#define PARSER_EXCP_IP_HDR_LEN_ERR      (1 << 0)
#define PARSER_EXCP_CHKSUM_ERR          (1 << 1)
#define PARSER_EXCP_ETH_MULCST          (1 << 2)
#define PARSER_EXCP_IP_MULCST           (1 << 3)

#define PARSER_EXCP_UDP_1588            (1 << 12)
#define PARSER_EXCP_DHCP                (1 << 13)

#define PARSER_PPP_PROTOCOL_CODE_0_IPV4     0x21
#define PARSER_PPP_PROTOCOL_CODE_1_IPV6     0x57
#define PARSER_IP_PROTOCOL_IPIP             4
#define PARSER_PROFILE_US                   (1 << 1) /* Profile 0 for DS, profile 1 for US */
#define PARSER_PROFILE_US_PROP_TAG          (1 << 2) /* Profile 2 - proprietary tag */
#define PARSER_TCP_CTL_FLAGS                0x07

#ifdef DQM_MINI_FPM_MODE
#if defined(RDP_ARCH_SIM)
#define MINI_FPM_DQM_DDR_SEGMENT_SIZE   (1*512*1024) /* 1/2MB */
#else
#define MINI_FPM_DQM_DDR_SEGMENT_SIZE   (8*1024*1024) /* 8MB */
#endif
#endif

#if defined(RDP_ARCH_SIM) || defined(RDP_ARCH_QEMU_SIM)
#define RDP_NO_RUNNER_HW
#elif defined(RDP_ARCH_BOARD) || defined (RDP_ARCH_BOOT)
#else
#error "no arch defined"
#endif /* RDP_ARCH */

#define BBH_LAN_TX_FIFO_SIZE            8

void lookup_bbh_tx_bufsz_by_fpm_bufsz(uint32_t *fpm_bufsize, uint8_t *bbh_tx_bufsize);
void lookup_dma_bufsz_by_fpm_bufsz(uint32_t *fpm_bufsz, uint8_t* dma_bufsz);
uint32_t lookup_short_fpm_buf_size(uint32_t long_fpm_buf_size);
void rdpa_system_group_allocation_defaults_set(uint8_t us, uint8_t ds, uint8_t wlan);
void rdpa_system_bufmng_allocation_defaults_set(void);

typedef struct
{
    uint32_t low;
    uint8_t high;
} ddr_addr;

typedef enum
{
    bcm_tag_opcode0,
    bcm_tag_opcode1
} bcm_tag_t;

typedef struct
{
    uint32_t us_total_fpm_tokens;      /**< define the max number of fpm tokens assigned to UG */
    uint16_t us_high_prio_rsv_percent; /**< fpm tokens reserved to high priority traffic */
    uint16_t us_excl_prio_rsv_percent; /**< fpm tokens reserved to exclusive priority traffic */
    uint32_t ds_total_fpm_tokens;      /**< define the max number of fpm tokens assigned to UG */
    uint16_t ds_high_prio_rsv_percent; /**< fpm tokens reserved to high priority traffic */
    uint16_t ds_excl_prio_rsv_percent; /**< fpm tokens reserved to exclusive priority traffic */
    uint32_t cpu_wlan_total_fpm_tokens;      /**< define the max number of fpm tokens assigned to UG */
    uint16_t cpu_wlan_high_prio_rsv_percent; /**< fpm tokens reserved to high priority traffic */
    uint16_t cpu_wlan_excl_prio_rsv_percent; /**< fpm tokens reserved to exclusive priority traffic */
    uint32_t mbr_rsv_fpm_tokens;       /**< define the max number of fpm tokens assigned to MBR */
    uint32_t cpu_max_fpm_threshold;    /**< max number of tokens for phy group */
} fpm_token_allocation_t;

typedef struct
{
    uint32_t wlan_rsv_fpm_tokens;   /**< number of tokens reserved to wlan group */
    uint32_t wlan_max_fpm_tokens;   /**< max number of tokens for wlan group */
    uint32_t be1_rsv_fpm_tokens;    /**< number of tokens reserved to be1 group */
    uint32_t be1_max_fpm_tokens;    /**< max number of tokens for be1 group */
    uint32_t be2_rsv_fpm_tokens;    /**< number of tokens reserved to be2 group */
    uint32_t be2_max_fpm_tokens;    /**< max number of tokens for be2 group */
    uint32_t phy_rsv_fpm_tokens;    /**< number of tokens reserved to phy group */
    uint32_t phy_max_fpm_tokens;    /**< max number of tokens for phy group */
} bufmng_group_allocation_t;

typedef struct
{
    uint32_t wlan_norm_rsv_fpm_tokens[4];  /**< number of tokens reserved to wlan normal priority */
    uint32_t wlan_high_rsv_fpm_tokens[4];  /**< number of tokens reserved to wlan high priority */
    uint32_t cpu_norm_rsv_fpm_tokens;      /**< number of tokens reserved to cpu normal priority */
    uint32_t cpu_high_rsv_fpm_tokens;      /**< number of tokens reserved to cpu high priority */
    uint32_t wlan_norm_max_fpm_tokens[4];  /**< max tokens for wlan normal priority (0=unlimited) */
    uint32_t wlan_high_max_fpm_tokens[4];  /**< max tokens for wlan high priority (0=unlimited) */
    uint32_t cpu_norm_max_fpm_tokens;      /**< max tokens for cpu normal priority (0=unlimited) */
    uint32_t cpu_high_max_fpm_tokens;      /**< max tokens for cpu high priority (0=unlimited) */
} bufmng_port_reservation_t;

typedef enum m_port_cfg_t
{
    PORT_CFG_PON,
    PORT_CFG_ETH,
} m_port_cfg_t;

/* Shared RX users select the platform's RX block enum. */
#if (CHIP_VER >= RDP_GEN_100)
typedef rdd_bbh_rx rdp_bbh_rx_id_t;
#define BBH_RX_ID_INVALID BBH_RX_NUM_OF_BLOCKS
#define RDP_NUM_OF_LAN_PORTS PROJ_DEFS_NUMBER_OF_EMACS
#define EMAC_ID_AE rdpa_emac5
#else
typedef bbh_id_e rdp_bbh_rx_id_t;
#define BBH_RX_ID_INVALID BBH_ID_NULL
#define RDP_NUM_OF_LAN_PORTS (BBH_ID_NUM_LAN + 1)
#endif

#if (CHIP_VER < RDP_GEN_100)
typedef struct bbh_to_dma_x
{
    bbh_id_e bbh_id;
    dma_id_e dma_id;
} bbh_to_dma_x_t;
#endif

/* QM queue index */
typedef uint16_t  rdp_qm_queue_idx_t;

/* FPM user group */
typedef enum
{
    FPM_DS_UG = 0,
    FPM_US_UG = 1,
    FPM_WLAN_UG = 2,
    FPM_ALL_PASS_UG = 3,
} fpm_ug_id_e;

/* Peripheral */
typedef enum
{
    QM_PERIPH_ID_ETH0 = 0,
    QM_PERIPH_ID_ETH1 = 1,
    QM_PERIPH_ID_ETH2 = 2,
    QM_PERIPH_ID_ETH3 = 3,
    QM_PERIPH_ID_GPON = 4,
    QM_PERIPH_ID_EPON = 5,

    QM_PERIPH_ID__NUM_OF = 6
} qm_periph_id_e;

extern struct bdmfmon_enum_val bbh_id_enum_table[];
extern struct bdmfmon_enum_val bbh_id_tx_enum_table[];
extern struct bdmfmon_enum_val dma_id_enum_table[];
extern struct bdmfmon_enum_val tm_identifier_enum_table[];
extern struct bdmfmon_enum_val rnr_id_enum_table[];
extern struct bdmfmon_enum_val quad_idx_enum_table[];
extern struct bdmfmon_enum_val tbl_idx_enum_table[];
extern struct bdmfmon_enum_val eng_idx_enum_table[];
extern struct bdmfmon_enum_val ubus_mstr_id_enum_table[];
extern struct bdmfmon_enum_val channel_id_enum_table[];
extern struct bdmfmon_enum_val umac_misc_id_enum_table[];
#define umac_id_enum_table umac_misc_id_enum_table
#define umac_mib_id_enum_table umac_misc_id_enum_table
extern struct bdmfmon_enum_val bacif_id_enum_table[];

typedef enum  ddr_byte_res_e
{
    RES_1B = 0,
    RES_2B
} ddr_byte_res_e;

typedef enum natc_tbl_id_e
{
    NATC_TBL0_ID = 0,
    NATC_TBL1_ID,
    NATC_TBL2_ID,
    NATC_TBL3_ID,
    NATC_TBL4_ID,
    NATC_TBL5_ID,
    NATC_TBL6_ID,
    NATC_TBL7_ID,
    NATC_TBL_ID_LAST = NATC_TBL7_ID,
} natc_tbl_id_e;

typedef enum natc_eng_id_e
{
    NATC_ENG0_ID = 0,
    NATC_ENG1_ID,
    NATC_ENG2_ID,
    NATC_ENG3_ID,
    NATC_ENG_ID_LAST = NATC_ENG3_ID,
} natc_eng_id_e;

typedef enum ubus_mstr_id_e
{
    UBUS_MSTR0_ID = 0,
    UBUS_MSTR1_ID,
    UBUS_MSTR_ID_LAST = UBUS_MSTR1_ID,
} ubus_mstr_id_e;

typedef enum xlif_channel_id_e
{
    CHANNEL0_ID = 0,
    CHANNEL1_ID,
    CHANNEL2_ID,
    CHANNEL3_ID,
    CHANNEL4_ID,
    CHANNEL5_ID,
    CHANNEL6_ID,
    CHANNEL7_ID,
    CHANNEL_ID_LAST = CHANNEL7_ID,
} xlif_channel_id_e;

#define BB_ID_CPU0 (BB_ID_LAST + 1)
#define BB_ID_CPU1 (BB_ID_LAST + 2)
#define BB_ID_CPU2 (BB_ID_LAST + 3)
#define BB_ID_CPU3 (BB_ID_LAST + 4)

/* HASH key masks */
/* IPTV */
#define HASH_TABLE_IPTV_KEY_MASK_LO  0xFFFFFFFF /* 48bit key */
#define HASH_TABLE_IPTV_KEY_MASK_HI  0x0000FFFF /* Only 12 bits of internal context are used */

/* ARL */
#define HASH_TABLE_ARL_KEY_MASK_LO  0xFFFFFFFF /* 60bit key */
#define HASH_TABLE_ARL_KEY_MASK_HI  0xFFFFFFF

/* Bridge and VLAN */
#define HASH_TABLE_BRIDGE_AND_VLAN_LKP_MASK_LO  0x000FFFFF /* 20bit key */
#define HASH_TABLE_BRIDGE_AND_VLAN_LKP_MASK_HI  0x0

#if RDPA_MAX_VLANS == 256
#define HASH_TABLE_BRIDGE_AND_VLAN_LKP_SIZE_PER_ENGINE  hash_max_64_entries_per_engine
#elif (RDPA_MAX_VLANS == 128 || RDPA_MAX_VLANS == 32)
#define HASH_TABLE_BRIDGE_AND_VLAN_LKP_SIZE_PER_ENGINE  hash_max_32_entries_per_engine
#else
#error wrong configuration for num of vlans
#endif

/* NAT Cache default mask, include vport */
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING) && !defined(PKTRUNNER_IMPL2)
#define NATC_KEY0_DEF_MASK  0xffffffff
#else
#define NATC_KEY0_DEF_MASK  0x80ffffff
#endif
#if !defined(__KERNEL__)
typedef uint32_t bool;
#endif
/* DDR token info datastructure and APIs */
typedef DDR_TOKEN_INFO_ENTRY_STRUCT ddr_token_info_t;

#ifdef USE_BDMF_SHELL
#define HAL_CLI_PRINT_LIST(session, blk_name, cfg_arr) \
    do { \
        int i, my_rc; \
        bdmfmon_cmd_parm_t cmd_parm[2] = {}; \
        for (i = 0, my_rc = 0; !my_rc && i < ARRAY_LENGTH(cfg_arr); i++) \
        { \
            cmd_parm[0].value.unumber = cfg_arr[i]; \
            my_rc = bcm_##blk_name##_cli_get(session, cmd_parm, 1); \
            if (my_rc) \
                bdmf_session_print(session, "Callback of %s with parameter %d failed with return code %d\n", "##blk_name##", cfg_arr[i], my_rc); \
        } \
    }while (0);

#define HAL_CLI_PRINT_LIST_AND_TITLES(session, blk_name, titles, cfg_arr, num_of) \
    do { \
        int i, my_rc; \
        bdmfmon_cmd_parm_t cmd_parm[2] = {}; \
        for (i = 0, my_rc = 0; !my_rc && i < num_of; i++) \
        { \
            cmd_parm[0].value.unumber = cfg_arr[i]; \
            bdmf_session_print(session, "==>%s\n", titles[i]); \
            my_rc = bcm_##blk_name##_cli_get(session, cmd_parm, 1); \
            if (my_rc) \
                bdmf_session_print(session, "Callback of %s with parameter %d failed with return code %d\n", "##blk_name##", cfg_arr[i], my_rc); \
        } \
    }while (0);

#define HAL_CLI_IDX_PRINT_LIST(session, blk_name, cfg_arr, idx) \
    do { \
        int i, my_rc; \
        bdmfmon_cmd_parm_t cmd_parm[3] = {}; \
        for (i = 0, my_rc = 0; !my_rc && i < ARRAY_LENGTH(cfg_arr); i++) \
        { \
            cmd_parm[0].value.unumber = cfg_arr[i]; \
            cmd_parm[1].value.unumber = idx; \
            my_rc = bcm_##blk_name##_cli_get(session, cmd_parm, 2); \
            if (my_rc) \
                    bdmf_session_print(session, "Callback of %s with parameters %d, %d failed with return code %d\n", "##blk_name##", cfg_arr[i], idx, my_rc); \
        } \
    }while (0);

#define HAL_CLI_PRINT_NUM_OF_LIST(session, blk_name, cfg_arr, n_list) \
    do { \
        int i, j, my_rc; \
        bdmfmon_cmd_parm_t cmd_parm[3] = {}; \
        for (i = 0; i < ARRAY_LENGTH(cfg_arr); i++) \
        { \
            cmd_parm[0].value.unumber = cfg_arr[i]; \
            for (j = 0,  my_rc = 0; !my_rc && j < n_list; j++) \
            { \
                cmd_parm[1].value.unumber = j; \
                bdmf_session_print(session, "\nCfg index %d:\n", j); \
                my_rc = bcm_##blk_name##_cli_get(session, cmd_parm, 2); \
                if (my_rc) \
                    bdmf_session_print(session, "Callback of %s with parameters %d, %d failed with return code %d\n", "##blk_name##", cfg_arr[i], j, my_rc); \
            } \
        } \
    }while (0);
#endif

#define IS_POWER_OF_2_INTEGER(val) (!(((val)-1) & (val)))
#define CONST_INT_1K        (0x400)
#define CONST_INT_2K        (0x800)
#define CONST_INT_4K       (0x1000)
#define CONST_INT_8K       (0x2000)
#define CONST_INT_16K      (0x4000)
#define CONST_INT_32K      (0x8000)
#define CONST_INT_64K     (0x10000)
#define CONST_INT_128K    (0x20000)
#define CONST_INT_256K    (0x40000)
#define CONST_INT_512K    (0x80000)
#define CONST_INT_1M     (0x100000)
#define CONST_INT_2M     (0x200000)
#define CONST_INT_4M     (0x400000)
#define CONST_INT_8M     (0x800000)
#define CONST_INT_16M   (0x1000000)
#define CONST_INT_32M   (0x2000000)
#define CONST_INT_64M   (0x4000000)
#define CONST_INT_80M   (0x5000000)
#define CONST_INT_128M  (0x8000000)
#define CONST_INT_160M  (0xA000000)
#define CONST_INT_256M (0x10000000)
#define CONST_INT_320M (0x14000000)
#define CONST_INT_512M (0x20000000)
#define CONST_INT_1G   (0x40000000)
#define CONST_INT_2G   (0x80000000)

#define BB_RX_ID_NOT_VALID 0xff
#define PORT_MAPPING_ENTRY_IS_VALID(index) (emac_port_mapping[index].bb_rx_id != BB_RX_ID_NOT_VALID)

#if defined(BCM_PKTBUF_SIZE)
#define CPU_RX_MAX_BUF_SIZE BCM_PKTBUF_SIZE
#define WLAN_MAX_BUF_SIZE   BCM_PKTBUF_SIZE
#else
#define CPU_RX_MAX_BUF_SIZE CONST_INT_4K
#define WLAN_MAX_BUF_SIZE   CONST_INT_4K
#endif

#endif /*RDP_COMMON_SHARED_H_INCLUDED*/
