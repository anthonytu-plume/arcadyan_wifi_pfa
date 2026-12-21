/*
* <:copyright-BRCM:2014:DUAL/GPL:standard
*
*    Copyright (c) 2014 Broadcom
*    All Rights Reserved
*
* Unless you and Broadcom execute a separate written software license
* agreement governing use of this software, this software is licensed
* to you under the terms of the GNU General Public License version 2
* (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
* with the following added to such license:
*
*    As a special exception, the copyright holders of this software give
*    you permission to link this software with independent modules, and
*    to copy and distribute the resulting executable under terms of your
*    choice, provided that you also meet, for each linked independent
*    module, the terms and conditions of the license of that module.
*    An independent module is a module which is not derived from this
*    software.  The special exception does not apply to any modifications
*    of the software.
*
* Not withstanding the above, under no circumstances may you combine
* this software in any way with any other Broadcom software provided
* under a license other than the GPL, without Broadcom's express prior
* written consent.
*
* :>
*/

#ifndef _RDPA_DHD_HELPER_BASIC_H_
#define _RDPA_DHD_HELPER_BASIC_H_

#include "rdpa_types.h"

/** \addtogroup dhd_helper DHD Helper Interface
 *
 * @{
 */

/* RDP Feature capability defines for this release */

/* send Txcomplete indications to host for all host originated packets */
#define RDPA_DHD_HELPER_FEATURE_TXCOMPL_SUPPORT                 /* txcmpl2host */

/* support dummy TX completes */
#define RDPA_DHD_HELPER_FEATURE_DUMMY_TXCOMPL_SUPPORT           /* dummytxcmpl */

/* Insert LLCSNAP header support  */
#define RDPA_DHD_HELPER_FEATURE_LLCSNAPHDR_SUPPORT              /* dhdhdr */

/* Supports CWI32 WI format with address of 64 bits (for TxPost rings) */
#define RDPA_DHD_HELPER_MIXED_CWI64_CWI32_MSGFORMAT_SUPPORT     /* msgringformat */

/* Supports CWI32 WI format */
#define RDPA_DHD_HELPER_FEATURE_MSGFORMAT_SUPPORT               /* msgringformat */

/* Supports fast flowring delete procedure (flushing FR from runner) */
#define RDPA_DHD_HELPER_FEATURE_FAST_FLOWRING_DELETE_SUPPORT    /* ffrd */

/* BQ support */
#define RDPA_DHD_HELPER_FEATURE_BACKUP_QUEUE_SUPPORT            /* bkupq */

/* HWA support (dongle iDMA) */
#define RDPA_DHD_HELPER_FEATURE_HWA_WAKEUP_SUPPORT              /* hwawkup */

/* Backup Queue depth reporting support */
#define RDPA_DHD_HELPER_FEATURE_HBQD_SUPPORT                    /* hbqd */

/* Configurable number of FRs in idma group support */
#define RDPA_DHD_HELPER_FEATURE_IDMA_GROUP_CFG_SUPPORT

#if defined(BCM63146) || defined(BCM6888) || defined(BCM6837) || defined(BCM68375) || \
    defined(BCM68565) || defined(BCM68565B0) || defined(BCM6813) || defined(BCM4918) || defined(BCM6885) || defined(BCM33943) || \
    defined(BCM6858) || defined(BCM6856) || defined(BCM6846)

/* HWSPC support */
#define RDPA_DHD_HELPER_HWSPC_SUPPORT                           /* hwspc */

#endif

#if (defined(BCM68375) || defined(BCM68565) || defined(BCM68565B0) || defined(BCM6813) || defined(BCM4918) || \
    defined(BCM4918)) && !defined(CONFIG_BCM_FPI)
#define RDPA_DHD_HELPER_FWSPC_SUPPORT                          /* fwspc */
#endif

#if defined(BCM63146) || defined(BCM6888) || defined(BCM6837) || defined(BCM68375) || \
    defined(BCM68565) || defined(BCM68565B0) || defined(BCM6813) || defined(BCM4918) || defined(BCM6885) || defined(BCM33943)

/* 64 iDMA groups support */
#define RDPA_DHD_HELPER_FEATURE_IDMA64_SUPPORT                  /* idma64 */

/* BQ in packet headroom support */
#define RDPA_DHD_HELPER_BQ_PKT_HEADROOM_SUPPORT

/* WLAN AQM support */
#define RDPA_DHD_HELPER_FEATURE_AQM_SUPPORT                     /* AQM PI2 */

#if !defined(BCM6885) && !defined(BCM33943)
/* WLAN L4S support */
#define RDPA_DHD_HELPER_FEATURE_L4S_SUPPORT                     /* AQM L4S */
#endif

#endif


/* RxCompletion via headroom support */
#define RDPA_DHD_HELPER_FEATURE_RCH_SUPPORT                     /* rxcmplrch */

/* support of RxPost buffers beyond ring size */
#define RDPA_DHD_HELPER_FEATURE_BA256_CFG_SUPPORT               /* ba256cfg */

/* radio capabilities */
#define RDPA_DHD_HELPER_FEATURE_RADIO_CAP_SUPPORT               /* radiocap */

/* Common rings (RxPost/Rxcomplete/Txcomplete) size configuration support */
#define RDPA_DHD_HELPER_FEATURE_COMMON_RING_SIZES_CFG_SUPPORT   /* cmnrngsz */

/* TID from dongle support */
#define RDPA_DHD_HELPER_FEATURE_MSCS_SUPPORT                    /* rxcmplv2 */

/* dynamic BQ size support via FR update message */
#define RDPA_DHD_HELPER_FEATURE_FLOWRING_UPDATE_SUPPORT         /* bqupd */

/* NIC offload configured RX data offset support */
#define RDPA_DHD_HELPER_FEATURE_RX_DATA_OFFSET_SUPPORT         /* rxdoff */

#if defined(BCM6888) || defined(BCM6813)
/* Insert LLCSNAP header support  */
#define RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT                    /* pcap */
#define RDPA_DHD_HELPER_FEATURE_TXCPL_EWI_SUPPORT               /* extended WI */
#endif

#define DHD_MAX_SSID_NUM 16
typedef uint32_t rdpa_dhd_ssid_tx_dropped_t[DHD_MAX_SSID_NUM];

/* Not supported any more
#define RDPA_DHD_HELPER_FEATURE_NPLUSM
*/

#define RDPA_DHD_DOORBELL_IRQ 2 /* Comply to definition in RDD */

#define RDPA_DHD_HELPER_CPU_QUEUE_SIZE (1024)

#define RDPA_DHD_HELPER_NUM_OF_FLOW_RINGS (1024)

#if defined(BCM6888) || defined(BCM6885) || defined(BCM33943)
#define RDPA_MAX_RADIOS 4 /* NIC and dongle */
#define RDPA_MAX_DHD_OFFL_RADIOS 4 /* defines max allocated resourses */
#define RDPA_MAX_CONCUR_OFFL_RADIOS 3 /* max number of offloaded radios concurrently */
#elif defined(BCM6846)
#define RDPA_MAX_RADIOS 2 /* NIC and dongle */
#define RDPA_MAX_DHD_OFFL_RADIOS 2 /* defines max allocated resourses */
#define RDPA_MAX_CONCUR_OFFL_RADIOS 2
#elif defined(BCM68565) || defined(BCM68565B0)
#define RDPA_MAX_RADIOS 2 /* NIC and dongle */
#define RDPA_MAX_DHD_OFFL_RADIOS 2 /* defines max allocated resourses */
#define RDPA_MAX_CONCUR_OFFL_RADIOS 2 /* max number of offloaded radios concurrently */
#else
#define RDPA_MAX_RADIOS 3 /* NIC and dongle */
#define RDPA_MAX_DHD_OFFL_RADIOS 3 /* defines max allocated resourses */
#define RDPA_MAX_CONCUR_OFFL_RADIOS 3
#endif

#define RDPA_MAX_AC 4 /* exclude BC/MC */

#define RC_PKT_SENT_TO_SQ                    1 /* return code when CPU DHD packet is set to service queues */

#define RDPA_DHD_TX_POST_SKB_BUFFER_VALUE    0 /* 00: possible value in tx complete only */
#define RDPA_DHD_TX_POST_HOST_BUFFER_VALUE   1 /* 01: possible value in tx post and tx complete */
#define RDPA_DHD_TX_POST_BPM_BUFFER_VALUE    2 /* 10: possible value in tx post and tx complete */
#define RDPA_DHD_TX_POST_FKB_BUFFER_VALUE    3 /* 11: possible value in tx complete only */


/* TX Completion/pcap values (3 bits!) */
#define PCAP_TXCPL_NONE                      0       /* Do not copy */
#define PCAP_TXCPL_MPDU                      1       /* Single MPDU */
#define PCAP_TXCPL_AMSDU_FIRST               2       /* AMSDU: First MSDU */
#define PCAP_TXCPL_AMSDU_INTRM               3       /* AMSDU: Intermediate MSDU */
#define PCAP_TXCPL_AMSDU_LAST                4       /* AMSDU: Last MSDU *//* TX Completion/pcap values (3 bits!) */


#define PCAP_TX_COPY_PKT                     0
#define PCAP_RX_COPY_PKT                     1

#define RDPA_DHD_FLOWRING_FORMAT_WI64           0
#define RDPA_DHD_FLOWRING_FORMAT_CWI32          1
#define RDPA_DHD_FLOWRING_FORMAT_MASK           0xF  /* Mask to get basic FR format */
#define RDPA_DHD_FLOWRING_FORMAT_EXT            (1 << 4)

/** DHD init configuration */
typedef union
{
    uint16_t u16;
    struct {
        uint16_t ba1024:1;                  /* ba1024 support */
        uint16_t map:1;                     /* MAP radio */
        uint16_t pcie_addr_format:1;        /* set bit 63 in TxPost WI */
        uint16_t reserved:13;
    };
} rdpa_dhd_radio_cap_t;

typedef struct
{
    /* FlowRings base addresses */
    void *rx_post_flow_ring_base_addr;
    uint64_t rx_post_flow_ring_base_phys_addr;
    void *tx_post_flow_ring_base_addr; /**< Fake base, (first 2 indexes are not in use) */
    void *rx_complete_flow_ring_base_addr;
    uint64_t rx_complete_flow_ring_base_phys_addr;
    void *tx_complete_flow_ring_base_addr;
    uint64_t tx_complete_flow_ring_base_phys_addr;

    /* RD/WR indexes arrays base addresses */
    void *r2d_wr_arr_base_addr;
    void *d2r_rd_arr_base_addr;
    void *r2d_rd_arr_base_addr;
    void *d2r_wr_arr_base_addr;


    uint32_t r2d_wr_arr_base_phys_addr;
    uint32_t d2r_rd_arr_base_phys_addr;
    uint32_t r2d_rd_arr_base_phys_addr;
    uint32_t d2r_wr_arr_base_phys_addr;

    void *tx_post_mgmt_arr_base_addr;
    uint32_t tx_post_mgmt_arr_base_phys_addr;
    uint32_t tx_post_mgmt_arr_entry_count;

    int (*doorbell_isr)(int irq, void *priv);
    void *doorbell_ctx;

    uint32_t dongle_wakeup_register;
    uint8_t  add_llcsnap_header;
    uint8_t  flow_ring_format;               /* 0-legacy, 1- CWI32 */
    uint32_t dongle_wakeup_register_2;
    uint8_t  dongle_wakeup_hwa;              /* 0: disabled Use wakeup_register for all rings */
                                             /* 1: enabled  Use wakeup_register for txpost, and
                                                wakeup_register_2 for hwa rxpost, rxcpl, txcpl rings */
    void *dongle_wakeup_register_virt;       /* Virtual address of dongle_wakeup_register for rdd access */
    void *dongle_wakeup_register_2_virt;     /* Virtual address of dongle_wakeup_register_2 for rdd access */

    uint8_t  hbqd_mode;                      /* Host Backup Queue Depth (HBQD) mode
                                                0 - disabled, 32 FRs in idma group. 1 - enabled, 16 FRs in idma group */
    uint16_t rx_post_ring_size;              /* 0 - default (1K), N - ring size in entries */
    uint16_t rx_cmpl_ring_size;              /* 0 - default (1K), N - ring size in entries */
    uint16_t tx_cmpl_ring_size;              /* 0 - default (1K), N - ring size in entries */
    uint16_t rx_cmpl_rch_max_seg;            /* max amount of segments in RCH */
    uint16_t idma_group_shift;               /* 2^idma_group_shift = num of FR in the group, if 0 - set by runner(backward compatibility) */
    uint16_t idma_num_of_groups;             /* number of idma groups, if 0 - set to 16(backward compatibility) */
    rdpa_dhd_radio_cap_t radio_cap;          /* radio capabilities */
    uint16_t rx_data_offset;                 /* 0: use default, used to calculate data_ptr in HWSPC rx_complete WI */
} rdpa_dhd_init_cfg_t;


/** DHD PCAP configuration */
typedef struct
{
    uint8_t  rx_copy_en;                     /* 0 - disable */
    uint8_t  tx_copy_en;                     /* 0 - disable */
    uint32_t pcap_max_len;                   /* max capture length */
    uint16_t reserved[8];                    /* reserved for next features to keep structure backward compatibility */
} rdpa_dhd_pcap_cfg_t;

/** AQM mode values  */
typedef enum {
    rdpa_dhd_aqm_mode_disabled = 0,          /**< AQM disabled */
    rdpa_dhd_aqm_mode_pi2      = 1,          /**< PI2 (Proportional Integral Squared) */
    rdpa_dhd_aqm_mode_l4s      = 2,          /**< L4S DualQ coupled AQM */
} rdpa_dhd_aqm_mode_t;

/** DHD AQM configuration */
typedef struct
{
    uint8_t  aqm_enable;                     /* globale radio enable */
    uint8_t  update_period;                  /* 0 - 255 : in ms */
    uint16_t target_delay;                   /* in 100us units */
    uint16_t alpha_coeff;                    /* Q8.8 format */
    uint16_t beta_coeff;                     /* Q8.8 format */
    uint16_t reserved[8];                    /* reserved for next features to keep structure backward compatibility */
} rdpa_dhd_aqm_cfg_t;

/** DHD L4S DualQ configuration (Mode A — no coupling in Phase 1) */
typedef struct
{
    uint8_t  l4s_enable;                     /* master L4S enable for this radio */
    uint8_t  l4s_weight;                     /* WDRR L-Queue weight, default 90 */
    uint8_t  classic_weight;                 /* WDRR C-Queue weight, default 10 */
    uint8_t  l_mark_threshold;               /* L-LAQM mark threshold in pkts, default 64 */
    uint8_t  coupling_factor;                /* Phase 2 Mode D k factor (0 = Mode A), default 0 */
    uint16_t reserved[8];                    /* reserved for next features to keep structure backward compatibility */
} rdpa_dhd_l4s_cfg_t;

/** Extra data that can be passed along with the packet to be posted for transmission */
typedef struct
{
    uint32_t radio_idx;
    uint32_t flow_ring_id; /**< Destination Flow-Ring */
    uint32_t ssid_if_idx; /**< SSID index */
    int is_spdsvc_setup_packet; /**<when set, indicates that a Speed Service Setup packet is being transmitted */
    int is_bpm;  /**< 1 for BPM, 0 for host buffer */
    uint32_t spdt_so_mark; /**< in use for Speed Service packet setup */
    uint32_t seqnum; /**< in use for BC/MC rings  */
} rdpa_dhd_tx_post_info_t;

/* no autogenerated rdpa_dhd_data_stat_t to api */

typedef struct
{
    uint32_t dhd_rx_alloc_fail; /**< DHD RX FPM allocation failure packets */
    uint32_t dhd_tx_fpm_used; /**< DHD TX FPM used */
    uint32_t dhd_rx_fpm_used; /**< DHD RX FPM used */
    uint32_t dhd_tx_high_prio_fpm_used; /**< DHD TX High priority FPM used */
    uint32_t dhd_tx_total_fpm_used; /**< DHD TX FPM used */
    uint32_t dhd_tx_fpm_drop; /**< DHD TX FPM drop */
    uint32_t dhd_tx_high_prio_fpm_drop; /**< DHD TX high priority and mcast FPM drop */
    uint32_t dhd_tx_rdc_drop; /**< DHD TX RDC(runner DQM control) drop */
    uint32_t dhd_mcast_sbpm_drop;  /**< DHD MCAST SBPM drop \RDP limited */
    uint32_t dhd_tx_fr_ac_bk_full; /**< DHD TX feeder ring AC BK is full*/
    uint32_t dhd_tx_fr_ac_be_full; /**< DHD TX feeder ring AC BE is full*/
    uint32_t dhd_tx_fr_ac_vi_full; /**< DHD TX feeder ring AC VI is full */
    uint32_t dhd_tx_fr_ac_vo_full; /**< DHD TX feeder ring AC VO is full */
    uint32_t dhd_tx_fr_ac_bc_mc_full; /**< DHD TX feeder ring AC BC/MC is full  */
    uint32_t dhd_tx_post_packets; /**< DHD TX post packets */
    uint32_t dhd_tx_complete_packets; /**< DHD TX completed packets */
    uint32_t dhd_rx_complete_packets; /**< DHD RX completed packets */
    uint32_t dhd_tx_drop_packets; /**< DHD TX total dropped packets  */
    uint32_t dhd_tx_host_drop_packets; /**< DHD TX host dropped packets */
    uint32_t dhd_bq_tx_drop_packets; /**< DHD BQ dropped packets */
    uint32_t dhd_fr_drop_packets; /**< DHD FR dropped packets */
    uint32_t dhd_tx_cmpl_dummy_packets; /**< DHD dummy TX completed packets */
    uint32_t dhd_tx_pcap_packets; /**< DHD Tx PCAP packets */
    uint32_t dhd_tx_pcap_drops; /**< DHD Tx PCAP drops */
    uint32_t dhd_rx_pcap_packets; /**< DHD Rx PCAP packets */
    uint32_t dhd_rx_pcap_drops; /**< DHD Rx PCAP drops */
} rdpa_dhd_data_stat_t;

/** Runner wakeup information returned to DHD by RDD */
typedef struct
{
    uint32_t radio_idx;
    bdmf_phys_addr_t tx_complete_wakeup_register;
    uint32_t tx_complete_wakeup_value;
    bdmf_phys_addr_t rx_complete_wakeup_register;
    uint32_t rx_complete_wakeup_value;
} rdpa_dhd_wakeup_info_t;


#define RDPA_FWSPC_MSG_SIZE            32   /* on-wire SPC message size (bytes)   */
#define RDPA_FWSPC_NUM_ETYPES          4    /* ETYPE match-set entries            */
#define RDPA_FWSPC_RING_DEPTH_DEFAULT  128  /* default SPC ring depth (entries)   */

/* Static assist policy bits carried in rdpa_fwspc_cfg_t */
/* identical to HWSPC_ASSISTEN flags */
#define RDPA_FWSPC_ASSIST_AUDIT        0x0001
#define RDPA_FWSPC_ASSIST_ETYPE        0x0004
#define RDPA_FWSPC_ASSIST_AGGR         0x0010
#define RDPA_FWSPC_ASSIST_PVMAP        0x0020
#define RDPA_FWSPC_ASSIST_STATS        0x0080
#define RDPA_FWSPC_ASSIST_CPU_FORMAT   0x0100

/** FWSPC on-wire SPC message - opaque 32B blob. Producer/consumer cast their own
 *  hwspc_defs.h struct (hwspc_in_rqst/resp_d3_txpost_t, hwspc_out_rqst/resp_d3_cple_t)
 *  onto it; this API only transports it. */
typedef struct rdpa_fwspc_msg
{
    uint32_t word[RDPA_FWSPC_MSG_SIZE / 4];
} rdpa_fwspc_msg_t;

typedef struct rdpa_fwspc_cfg
{
    uint16_t int_id;                          /**< wl-driver-allocated response IRQ id (per radio) */
    uint16_t ring_depth;                      /**< SPC rings depth, power-of-2; 0 => RDPA_FWSPC_RING_DEPTH_DEFAULT */
    uint16_t etype[RDPA_FWSPC_NUM_ETYPES];    /**< ETYPE match set (used only when ETYPE assist set) */
} rdpa_fwspc_cfg_t;

/** FWSPC per-radio statistics. */
typedef struct rdpa_fwspc_stat
{
    uint32_t in_pdu;         /**< 3a: PDUs (LDR-WKBs) produced          */
    uint32_t in_sdu;         /**< 3a: SDUs (fragments) produced         */
    uint32_t in_octet;       /**< 3a: octets in produced PktLISTs       */
    uint32_t out_pdu;        /**< 4b/2b: PDUs consumed                  */
    uint32_t out_sdu;        /**< 4b/2b: SDUs consumed                  */
    uint32_t in_ring_full;   /**< in-req ring-full drops                */
    uint32_t out_ring_full;  /**< out-req ring-full drops               */
    uint32_t in_blocked;     /**< in-req blocked by fwspc_debug_mode validation  */
    uint32_t out_blocked;    /**< out-req blocked by fwspc_debug_mode validation */
    uint32_t err_cnf_full;   /**< any cnf ring full (response throttled)                */
    uint32_t frag_ovfl;      /**< 3a: >8 frags in a PDU              */
    uint32_t err_link_null;  /**< 4b/2b: LDR link ptr 0 while still inside pdu_count     */
    uint32_t next_nonzero;  /**< 4b/2b: FTE next ptr nonzero        */
} rdpa_fwspc_stat_t;

/* Description of TxPost ring for caching */
typedef struct rdpa_dhd_flring_cache
{
    uint32_t base_addr_low; /* XXX: Add dedicated struct for addr_64 */
    uint32_t base_addr_high;
    uint16_t items; /* Number of descriptors in flow ring (including backup queue if exist) */
#define FLOW_RING_FLAG_DISABLED   (1 << 1)
#define FLOW_RING_FLAG_SSID_SHIFT (8)
#define FLOW_RING_FLAG_SSID_MASK  (0xF << FLOW_RING_FLAG_SSID_SHIFT)
    uint16_t flags;
#ifndef RDPA_DHD_HELPER_BQ_PKT_HEADROOM_SUPPORT
    uint16_t backup_first_index;
    uint16_t backup_last_index;
    uint16_t backup_num_entries;
#else
    uint32_t backup_first_addr_low;
    uint8_t  backup_first_addr_high;
    uint8_t  reserved1;
    uint16_t backup_num_entries;
    uint32_t backup_last_addr_low;
    uint8_t  backup_last_addr_high;
    uint8_t  reserved2;
#endif
    uint16_t phy_ring_size;      /* Number of descriptors in physical flow ring */
#ifdef RDPA_DHD_HELPER_FEATURE_AQM_SUPPORT
    /* AQM fields — mirror of DHD_AQM_FR_PARAMS L4S extension.
     * Field order must match XML exactly. */
    uint32_t aqm_probability;    /* probability + packet_select_probability */
    uint16_t aqm_cur_delay;
    uint16_t aqm_prev_delay;
    uint8_t  aqm_drop_counter[3]; /* 24 bit drop counter for debug */
    uint8_t  aqm_mode;            /* rdpa_dhd_aqm_mode_t */
    uint16_t max_phy_ring_items;  /* 0 = phy_ring_size items */
    uint16_t aqm_update_ts;
#endif
#ifdef RDPA_DHD_HELPER_FEATURE_L4S_SUPPORT
    uint32_t bq_l_first_addr_low;           /* L-BQ head: low 32 bits          */
    uint8_t  bq_l_first_addr_high;          /* L-BQ head: high 8 bits          */
    uint8_t  bq_l_last_addr_high;           /* L-BQ tail: high 8 bits (packed) */
    uint16_t bq_l_num_entries;              /* L-Queue occupancy (packets)     */
    uint32_t bq_l_last_addr_low;            /* L-BQ tail: low 32 bits          */
    uint8_t  wdrr_credit;                   /* WDRR signed credit (int8): >0 favors L  */
    uint8_t  l4s_mark_counter[3];           /* CE marks applied (24b, debug)            */
#endif
} rdpa_dhd_flring_cache_t;


/** Tx Complete descriptor data for host DHD driver */
typedef struct rdpa_dhd_complete_data
{
    uint32_t radio_idx;

    uint32_t request_id;
    uint8_t  buf_type;          /* RDPA_DHD_TX_POST_SKB_BUFFER_VALUE, RDPA_DHD_TX_POST_FKB_BUFFER_VALUE, RDPA_DHD_TX_POST_HOST_BUFFER_VALUE  */
    void     *txp;
    uint16_t status;            /* For legacy format - tx_complete status. For CWI format 0 - normal packet, non zero - PCAP Tx copy flags */
    uint16_t flow_ring_id;
} rdpa_dhd_complete_data_t;

/** Tx PCAP descriptor data for host DHD driver */
typedef struct rdpa_dhd_pcap_data
{
    uint32_t radio_idx;
    uint8_t  pcap_type;         /* PCAP_TX_COPY_PKT/PCAP_RX_COPY_PKT */
    uint32_t pkt_id;            /* Original FPM ID received in Tx/Rx Complete, 0 for SKB/FKB */
    uint16_t pkt_len;           /* packet length, 0 - NA */
    uint16_t data_buf_len;      /* whole data buffer length */
    uint16_t pkt_offset;        /* offset from start of data buffer */
    uint8_t  buf_type;          /* RDPA_DHD_TX_POST_SKB_BUFFER_VALUE, RDPA_DHD_TX_POST_FKB_BUFFER_VALUE, RDPA_DHD_TX_POST_HOST_BUFFER_VALUE  */
    uint16_t flags;             /* for Tx - flags, for Rx - [2:0] flags, [6:4] rch_sdu_id, [10:8] rch_sdu_cnt */
    uint16_t seq_num;           /* free running sequence number incremented on every PCAP packet request in NP */
    void     *txp;              /* data buffer ptr */
} rdpa_dhd_pcap_data_t;

/** DHD CPU Data resources for exception traffic */
typedef struct
{
    uint32_t cpu_port;
    uint8_t exception_rxq;
    bdmf_boolean set_exception_tc_to_rxq;
} rdpa_dhd_cpu_data_t;

typedef union
{
    uint32_t u32;
    struct {
        uint32_t flowring_idx:16;
        uint32_t read_idx:10;
        uint32_t idx_valid:1;
        uint32_t reserved:5;
    };
} rdpa_dhd_msg_data_t;

/** @} end of dhd_heler Doxygen group */


#endif /* _RDPA_DHD_HELPER_H_ */
