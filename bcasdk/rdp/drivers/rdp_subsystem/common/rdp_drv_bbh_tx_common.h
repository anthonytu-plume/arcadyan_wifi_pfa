/*
    <:copyright-BRCM:2026:DUAL/GPL:standard

       Copyright (c) 2026 Broadcom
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

#ifndef DRV_BBH_TX_COMMON_H_INCLUDED
#define DRV_BBH_TX_COMMON_H_INCLUDED

#include "rdpa_system.h"

typedef struct
{
    bdmf_boolean q0;
    bdmf_boolean q1;
#if CHIP_VER >= RDP_GEN_60
    bdmf_boolean dis0;
    bdmf_boolean dis1;
#endif
} queue_to_rnr_t;

typedef struct
{
    uint16_t base0;
    uint16_t base1;
} pd_fifo_base_t;

typedef struct
{
    uint16_t size0;
    uint16_t size1;
} pd_fifo_size_t;

typedef struct
{
    uint16_t w0;
    uint16_t w1;
} sgmtwrr_t;

typedef struct
{
    uint8_t threshold0;
    uint8_t threshold1;
} pd_wkup_threshold_t;

typedef struct
{
    uint16_t threshold0;
    uint16_t threshold1;
} pd_bytes_threshold_t;

typedef struct
{
    uint8_t  rnr_src_id;
    uint16_t tcont_addr;
    uint16_t skb_addr;
    uint16_t ptr_addr;
    uint8_t  task_number;
} rnr_cfg_t;

typedef struct
{
    queue_to_rnr_t *queue_to_rnr;
#if CHIP_VER >= RDP_GEN_50
    queue_to_rnr_t *queue_profile;
    queue_to_rnr_t *qm_q;
#endif
    pd_fifo_base_t *pd_fifo_base;

    pd_fifo_size_t *pd_fifo_size;
    pd_fifo_base_t *fe_fifo_base;
    pd_fifo_size_t *fe_fifo_size;
    pd_fifo_base_t *fe_pd_fifo_base;
    pd_fifo_size_t *fe_pd_fifo_size;
    pd_fifo_size_t *lan_tx_th;
    pd_wkup_threshold_t *pd_wkup_threshold;
    pd_bytes_threshold_t *pd_bytes_threshold;
    bdmf_boolean pd_bytes_threshold_en;
    uint8_t pd_empty_threshold;
} pd_queue_cfg_t;
#if CHIP_VER >= RDP_GEN_100
typedef struct
{
    uint8_t bufsize0;
    uint8_t bufsize1;
    uint8_t hnsize;
} bbh_tx_bbh_ddr_cfg;
#endif

typedef struct
{
    uint8_t mac_type;
    bbh_tx_bbh_ddr_cfg *ddr_cfg;
#if CHIP_VER < RDP_GEN_100
    bbh_tx_cfg_src_id src_id;
    bbh_tx_bbh_dma_cfg *dma_cfg;
    bbh_tx_bbh_sdma_cfg *sdma_cfg;
    bbh_tx_common_configurations_ddrtmbasel base_addr_low;
    bbh_tx_common_configurations_ddrtmbaseh base_addr_high;
#if defined(BCM6813)
    rnr_cfg_t rnr_cfg[4];
#else
    rnr_cfg_t rnr_cfg[2];
#endif
    rnr_cfg_t sts_rnr_cfg[2];
    rnr_cfg_t msg_rnr_cfg[2];
    pd_queue_cfg_t wan_queue_cfg;
    pd_queue_cfg_t lan_queue_cfg;
#ifndef XRDP_BBH_PER_LAN_PORT
    bbh_tx_common_configurations_perqtask per_q_task;
#endif
#if CHIP_VER >= RDP_GEN_60
    bbh_tx_common_configurations_sbpmcfg sbpmcfg;
#endif
#else /* GEN_100+ */
    uint16_t src_id;
    uint32_t base_addr_low;
    uint32_t base_addr_high;
#endif
} bbh_tx_config;

#if CHIP_VER < RDP_GEN_100
typedef struct
{
    bbh_tx_debug_counters debug_cntrs;
    uint32_t srambyte;
    uint32_t ddrbyte;
} bbh_tx_counters_t;
#endif

#define TX_QEUEU_PAIRS 20

typedef struct {
    union {
        uint8_t egress_cnt[TX_QEUEU_PAIRS*2];
        uint16_t egress_cnt_int16[TX_QEUEU_PAIRS];
    };
    union {
        uint8_t ingress_cnt[TX_QEUEU_PAIRS*2];
        uint16_t ingress_cnt_int16[TX_QEUEU_PAIRS];
    };
    union {
        uint8_t fifo_size [TX_QEUEU_PAIRS*2];
        uint16_t fifo_size_int16[TX_QEUEU_PAIRS];
    };
    uint8_t almostFull[8];
    uint8_t full[8];
    uint8_t empty[8];
} bbh_tx_occupancy_info_t;

/* common code for XRDP CRDP */

#if CHIP_VER < RDP_GEN_100
/******************************************************************************/
/*                                                                            */
/* Driver shell functions                                                     */
/*                                                                            */
/******************************************************************************/
#define ALLOC_ZERO_ARRAY(a, count) \
    do { \
        a =  bdmf_alloc(sizeof(*a) * count); \
        if (!a) \
            goto cleanup; \
        memset(a, 0, sizeof(*a) * count); \
    } while (0);

#define FREE_ARRAY(a) \
    do { \
        if (a) bdmf_free(a); \
    } while (0);
#else
#define BBHTX_ID_LAN 0
#define BBHTX_ID_WAN 1
#define BBHTX_ID_REPROC 2

/* Compatibility define for common system code */
#define BBH_TX_ID_PON BBHTX_ID_WAN
#endif /* RDP_GEN_100 CRDP */

#if ((!defined(RDP_SIM)) && (CHIP_VER >= RDP_GEN_62))
extern int pmc_wan_interface_get_power_state(int interface);
#if !defined(WAN_INTF_MAIN)
#define WAN_INTF_MAIN 0
#endif
#endif

static inline int bbh_tx_check_wan_power_state(bdmf_session_handle session, int bbh_id, const char *operation)
{
#if ((!defined(RDP_SIM)) && (CHIP_VER >= RDP_GEN_62) && (!defined(CONFIG_BRCM_QEMU)) && (!defined(BCM4918)))
    if ((bbh_id == BBH_TX_ID_PON) && (pmc_wan_interface_get_power_state(WAN_INTF_MAIN) == 0))
    {
        bdmf_session_print(session, "cant do %s - WAN interface is down\n\r", operation);
        return BDMF_ERR_STATE;
    }
#endif
    return BDMF_ERR_OK;
}

static inline void _drv_bbh_tx_free_config(bbh_tx_config *config);

static inline void __drv_bbh_tx_cli_occupancy_dump(bdmf_session_handle session, int q_id, bbh_tx_occupancy_info_t *o, int is_lan)
{
    int almost_full, full, empty;
    uint16_t ingress_cnt, egress_cnt, fifo_size;
    int16_t occupancy;

    almost_full = o->almostFull[q_id/8] & (1 << (q_id % 8)) ? 1 : 0;
    full = o->full[q_id/8] & (1 << (q_id % 8)) ? 1 : 0;
    empty = o->empty[q_id/8] & (1 << (q_id % 8)) ? 1 : 0;

#if CHIP_VER >= RDP_GEN_100
    /* CRDP: Read 16-bit values stored as little-endian bytes */
    ingress_cnt = o->ingress_cnt_int16[q_id];
    egress_cnt = o->egress_cnt_int16[q_id];
    fifo_size = o->fifo_size_int16[q_id];
#else
    /* XRDP: Read 8-bit values directly */
    ingress_cnt = o->ingress_cnt[q_id];
    egress_cnt = o->egress_cnt[q_id];
    fifo_size = o->fifo_size[q_id];
#endif
    occupancy = ingress_cnt - egress_cnt;
#if CHIP_VER >= RDP_GEN_100
    /* CRDP pointers wrap at the configured FIFO size. Equal pointers can
     * also represent a full FIFO, distinguished by its full flag. */
    if (occupancy < 0)
        occupancy += fifo_size;
    else if (occupancy == 0 && full)
        occupancy = fifo_size;
#endif

/* There is HW bug in BCM68460_A0->BBH_TX.BBH_TX.bbhtx_debug_counters.SWRDEN where only first bit is available. Similar issue is seen on 63158 as well. */
#if defined(BCM63158) || defined(BCM6846)
    if (q_id > 0 && is_lan)
    {
        /* force them to ok value */
        empty = 1;
        almost_full = 0;
    }
#endif

    /* As there can be conflict in values, check all of them */

#if CHIP_VER >= RDP_GEN_100
    if ((empty && occupancy != 0) || (!empty && occupancy == 0) ||
        (full && occupancy != fifo_size))
#else
    if (ingress_cnt != egress_cnt || !empty || almost_full || full)
#endif
    {
        bdmf_session_print(session, "Unexpected mismatch in occupancy counters:\n\t");
    }


#if defined(BCM63158) || defined(BCM6846)
    if (q_id > 0 && is_lan)
        bdmf_session_print(session, "BBH_TX queue(%03d): ingress=%03d, egress=%03d, "
                "occupancy=%03d, fifo size=%03d, almost_full=N/A, full=N/A, empty=N/A\n",
                q_id, ingress_cnt, egress_cnt, occupancy, fifo_size);
    else
#endif
        bdmf_session_print(session, "BBH_TX queue(%03d): ingress=%03d, egress=%03d, "
            "occupancy=%03d, fifo size=%03d, almost_full=%d, full=%d, empty=%d\n",
            q_id, ingress_cnt, egress_cnt, occupancy, fifo_size, almost_full, full, empty);
}

static inline bbh_tx_config *_drv_bbh_tx_allocate_config(void)
{
    bbh_tx_config *config;

    config = bdmf_alloc(sizeof(*config));
    if (!config)
        return config;

    memset(config, 0, sizeof(*config));
#if CHIP_VER < RDP_GEN_100
    ALLOC_ZERO_ARRAY(config->wan_queue_cfg.queue_to_rnr, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->wan_queue_cfg.pd_fifo_base, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->wan_queue_cfg.pd_fifo_size, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->wan_queue_cfg.fe_fifo_base, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->wan_queue_cfg.fe_fifo_size, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->wan_queue_cfg.fe_pd_fifo_base, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->wan_queue_cfg.fe_pd_fifo_size, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->wan_queue_cfg.pd_wkup_threshold, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->wan_queue_cfg.pd_bytes_threshold, TX_QEUEU_PAIRS);


    ALLOC_ZERO_ARRAY(config->lan_queue_cfg.queue_to_rnr, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->lan_queue_cfg.pd_fifo_base, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->lan_queue_cfg.pd_fifo_size, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->lan_queue_cfg.fe_fifo_base, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->lan_queue_cfg.fe_fifo_size, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->lan_queue_cfg.fe_pd_fifo_base, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->lan_queue_cfg.fe_pd_fifo_size, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->lan_queue_cfg.pd_wkup_threshold, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->lan_queue_cfg.pd_bytes_threshold, TX_QEUEU_PAIRS);

#if CHIP_VER >= RDP_GEN_50
    ALLOC_ZERO_ARRAY(config->wan_queue_cfg.queue_profile, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->lan_queue_cfg.queue_profile, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->wan_queue_cfg.qm_q, TX_QEUEU_PAIRS);
    ALLOC_ZERO_ARRAY(config->lan_queue_cfg.qm_q, TX_QEUEU_PAIRS);
#endif
#endif

    return config;
#if CHIP_VER < RDP_GEN_100
cleanup:
#endif
    _drv_bbh_tx_free_config(config);
    return NULL;
}


static inline void _drv_bbh_tx_free_config(bbh_tx_config *config)
{
#if CHIP_VER < RDP_GEN_100
    FREE_ARRAY(config->wan_queue_cfg.queue_to_rnr);
    FREE_ARRAY(config->wan_queue_cfg.pd_fifo_base);
    FREE_ARRAY(config->wan_queue_cfg.pd_fifo_size);
    FREE_ARRAY(config->wan_queue_cfg.fe_fifo_base);
    FREE_ARRAY(config->wan_queue_cfg.fe_fifo_size);
    FREE_ARRAY(config->wan_queue_cfg.fe_pd_fifo_base);
    FREE_ARRAY(config->wan_queue_cfg.fe_pd_fifo_size);
    FREE_ARRAY(config->wan_queue_cfg.pd_wkup_threshold);
    FREE_ARRAY(config->wan_queue_cfg.pd_bytes_threshold);

    FREE_ARRAY(config->lan_queue_cfg.queue_to_rnr);
    FREE_ARRAY(config->lan_queue_cfg.pd_fifo_base);
    FREE_ARRAY(config->lan_queue_cfg.pd_fifo_size);
    FREE_ARRAY(config->lan_queue_cfg.fe_fifo_base);
    FREE_ARRAY(config->lan_queue_cfg.fe_fifo_size);
    FREE_ARRAY(config->lan_queue_cfg.fe_pd_fifo_base);
    FREE_ARRAY(config->lan_queue_cfg.fe_pd_fifo_size);
    FREE_ARRAY(config->lan_queue_cfg.pd_wkup_threshold);
    FREE_ARRAY(config->lan_queue_cfg.pd_bytes_threshold);

#if CHIP_VER >= RDP_GEN_50
    FREE_ARRAY(config->wan_queue_cfg.queue_profile);
    FREE_ARRAY(config->lan_queue_cfg.queue_profile);
    FREE_ARRAY(config->wan_queue_cfg.qm_q);
    FREE_ARRAY(config->lan_queue_cfg.qm_q);
#endif
#endif /* CHIP_VER_100 */
    bdmf_free(config);
}

typedef struct {
    uint64_t sram_pkt;
    uint64_t sram_byte;
    uint64_t ddr_pkt;
    uint64_t ddr_byte;
    uint64_t pd_drop;
    uint64_t sts_drop;      /* CRDP: getnextdrop;   XRDP: stsdrop             */
    uint64_t msg_drop;      /* CRDP: inputfifodrop; XRDP: msgdrop             */
#if CHIP_VER >= RDP_GEN_100
    uint64_t dis_pkt_drop;  /* CRDP: disflowdroppkt                           */
    uint64_t dis_byte_drop; /* CRDP: disflowdropbyte                          */
#endif
    uint64_t gem_pkt_drop;  /* CRDP: gemdroppkt (8ch); XRDP: disgemdroppkt    */
    uint64_t gem_byte_drop; /* CRDP: gemdropbytes (8ch); XRDP: disgemdropbyte */
} bbh_tx_sw_block_accum_t;

extern bbh_tx_sw_block_accum_t accum_bbh_tx_block[RDPA_BBH_TX_BLOCK_MAX];
void drv_bbh_tx_block_stat_poll(int idx);

#endif
