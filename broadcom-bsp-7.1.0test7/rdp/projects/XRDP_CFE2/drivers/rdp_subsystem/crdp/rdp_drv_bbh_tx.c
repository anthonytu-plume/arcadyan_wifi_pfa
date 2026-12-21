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


#include "rdp_drv_bbh_tx.h"

#include "rdp_platform.h"
#include "XRDP_AG.h"
#include "xrdp_drv_crdp_ds_cmn_bbh_tx_ag.h"
#include "xrdp_drv_crdp_egr_bbh_tx_ag.h"
#include "data_path_init.h"

extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);

#define EGRESS_NUM_BBHTX ONU_NUM_BBHTX
#define BBHTX_PER_PORT_PD_FIFO_POOL 256

/* fixed PD FIFO pool distribution between DS ports of a BBHTX */
static const uint16_t bbhtx_ds_fixed_pd_fifo_size_per_port[][5] = {
    {0},
    {256,},
    {128, 128,},
    {88, 88, 80},
    {64, 64, 64, 64,},
    {56, 48, 56, 48, 48},
};

/* prepartition BBH TX PD FIFO pool amongst all active ports */
static int _bbh_tx_calc_pd_fifo_size_per_port(int total_port, int local_bbh_tx_port_idx)
{
    return bbhtx_ds_fixed_pd_fifo_size_per_port[total_port][local_bbh_tx_port_idx];
}

#define MIN(a, b)  (((a) < (b)) ? (a) : (b))
#define MAX(a, b)  (((a) < (b)) ? (b) : (a))

bdmf_error_t drv_bbh_tx_init(void)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    int bbh_tx_id;
    int num_bbh_idx = EGRESS_NUM_BBHTX;

#if CHIP_VER >= RDP_GEN_101
    int num_ports_per_bbh[] = { 6 }; /* single BBH_TX: 5 LAN + WAN */
#else
    int num_ports_per_bbh[] = { 5, 1, 3 };
#endif

    for (bbh_tx_id = 0; bbh_tx_id < num_bbh_idx; bbh_tx_id++)
    {
        int num_bbh_ports = num_ports_per_bbh[bbh_tx_id];
        int i;
        int bbh_tx_pd_fifo_pool = 0;
        uint16_t gem_init_mask = 0, gem_init_done_mask = 0;

        /* preconfigure BBH TX PD FIFO sizes */
        for (i = 0; i < num_bbh_ports; i++)
        {
            int pd_fifo_size_per_port = _bbh_tx_calc_pd_fifo_size_per_port(num_bbh_ports, i);
            rc = rc ? rc : ag_drv_crdp_egr_bbh_tx_per_port_configurations_pdsize_set(bbh_tx_id, i, MAX(0, pd_fifo_size_per_port - 1));
            bbh_tx_pd_fifo_pool += pd_fifo_size_per_port;

            gem_init_mask |= (1 << (2 * i + (bbh_tx_id == 1 ? 0 : 1)));
            gem_init_done_mask |= (3 << (2 * i));
        }

        assert(bbh_tx_pd_fifo_pool == BBHTX_PER_PORT_PD_FIFO_POOL);

        /* disable auto otf credits */
        rc = rc ? rc : ag_drv_crdp_egr_bbh_tx_per_port_configurations_autootfcredits_set(bbh_tx_id, 0);

        {
#define HN_SIZE 64
#define BUF_1024 3
            int token_size = BUF_1024;
            rc = rc ? rc : ag_drv_crdp_egr_bbh_tx_common_configurations_ddrcfg_tx_set(bbh_tx_id, token_size, token_size, HN_SIZE);
        }

        {
            crdp_egr_bbh_tx_common_configurations_sbpmcfg sbpm_cfg = {};
            rc = rc ? rc : ag_drv_crdp_egr_bbh_tx_common_configurations_sbpmcfg_get(bbh_tx_id, &sbpm_cfg);
            sbpm_cfg.second_bn_dis = 1;
            rc = rc ? rc : ag_drv_crdp_egr_bbh_tx_common_configurations_sbpmcfg_set(bbh_tx_id, &sbpm_cfg);
        }

        {
            uint8_t ubus_responder_idx = 0;
            rc = rc ? rc : ag_drv_crdp_egr_bbh_tx_common_configurations_reorderfifosize_set(bbh_tx_id, ubus_responder_idx, 0x80);
        }

        {
            /* BCM6885 egress PSRAM physical base address - hardcoded for CFE2/U-Boot */
            /* Calculated: epsram_index = NUM_OF_INGRESS_LAYOUT_BLOCKS * NUM_OF_CHANNELS_PER_INGRESS * 2 = 1 * 3 * 2 = 6 */
            /* RU_BLK_ADDR(PSRAM_MEM, 6) = BCM6885_EPSRAM_BASE_ADDR */
            uint64_t psram_addr = BCM6885_EPSRAM_BASE_ADDR;
            ag_drv_crdp_egr_bbh_tx_common_configurations_creditinit_set(bbh_tx_id, 1);
            rc = rc ? rc : ag_drv_crdp_egr_bbh_tx_common_configurations_tmbasel_set(bbh_tx_id, 0, (uint32_t)psram_addr);
            rc = rc ? rc : ag_drv_crdp_egr_bbh_tx_common_configurations_tmbaseh_set(bbh_tx_id, 0, (uint32_t)(psram_addr >> 32));
        }

        if (bbh_tx_id == 0)
        {
            for (i = 0; i < num_bbh_ports; i++)
            {
                /*BBHTX_MAC_TYPE_NNI = 5   */
                ag_drv_crdp_egr_bbh_tx_common_configurations_mactype_set(bbh_tx_id, i, 5, 0);
            }
        }
    }

    return rc;
}

#ifdef USE_BDMF_SHELL
bbh_tx_sw_block_accum_t accum_bbh_tx_block[RDPA_BBH_TX_BLOCK_MAX];

void drv_bbh_tx_block_stat_poll(int idx)
{
    uint32_t hw_val, sram0, sram1;

    if (idx < 0 || idx >= RDPA_BBH_TX_BLOCK_MAX)
        return;

    sram0 = 0;
    sram1 = 0;
    if (ag_drv_crdp_egr_bbh_tx_debug_counters_sram0pkt_get(idx, &hw_val) == BDMF_ERR_OK)
        sram0 = hw_val;
    if (ag_drv_crdp_egr_bbh_tx_debug_counters_sram1pkt_get(idx, &hw_val) == BDMF_ERR_OK)
        sram1 = hw_val;
    accum_bbh_tx_block[idx].sram_pkt += (uint64_t)sram0 + sram1;

    if (ag_drv_crdp_egr_bbh_tx_debug_counters_ddrpkt_get(idx, &hw_val) == BDMF_ERR_OK)
        accum_bbh_tx_block[idx].ddr_pkt += hw_val;

    sram0 = 0;
    sram1 = 0;
    if (ag_drv_crdp_egr_bbh_tx_debug_counters_txsram0byte_get(idx, &hw_val) == BDMF_ERR_OK)
        sram0 = hw_val;
    if (ag_drv_crdp_egr_bbh_tx_debug_counters_txsram1byte_get(idx, &hw_val) == BDMF_ERR_OK)
        sram1 = hw_val;
    accum_bbh_tx_block[idx].sram_byte += (uint64_t)sram0 + sram1;

    if (ag_drv_crdp_egr_bbh_tx_debug_counters_txddrbyte_get(idx, &hw_val) == BDMF_ERR_OK)
        accum_bbh_tx_block[idx].ddr_byte += hw_val;

    {
        uint16_t drop16 = 0;
        uint32_t drop32 = 0;

        if (ag_drv_crdp_egr_bbh_tx_debug_counters_pddrop_get(idx, &drop16) == BDMF_ERR_OK)
            accum_bbh_tx_block[idx].pd_drop += drop16;
        drop16 = 0;
        if (ag_drv_crdp_egr_bbh_tx_debug_counters_getnextdrop_get(idx, &drop16) == BDMF_ERR_OK)
            accum_bbh_tx_block[idx].sts_drop += drop16;
        drop16 = 0;
        if (ag_drv_crdp_egr_bbh_tx_debug_counters_inputfifodrop_get(idx, &drop16) == BDMF_ERR_OK)
            accum_bbh_tx_block[idx].msg_drop += drop16;
        if (idx == BBHTX_ID_WAN)
        {
            if (ag_drv_crdp_egr_bbh_tx_debug_counters_disflowdroppkt_get(idx, &drop32) == BDMF_ERR_OK)
                accum_bbh_tx_block[idx].dis_pkt_drop += drop32;
            drop32 = 0;
            if (ag_drv_crdp_egr_bbh_tx_debug_counters_disflowdropbyte_get(idx, &drop32) == BDMF_ERR_OK)
                accum_bbh_tx_block[idx].dis_byte_drop += drop32;
            {
                int ch;
                for (ch = 0; ch < 8; ch++)
                {
                    drop32 = 0;
                    if (ag_drv_crdp_egr_bbh_tx_debug_counters_gemdroppkt_get(idx, ch, &drop32) == BDMF_ERR_OK)
                        accum_bbh_tx_block[idx].gem_pkt_drop += drop32;
                    drop32 = 0;
                    if (ag_drv_crdp_egr_bbh_tx_debug_counters_gemdropbytes_get(idx, ch, &drop32) == BDMF_ERR_OK)
                        accum_bbh_tx_block[idx].gem_byte_drop += drop32;
                }
            }
        }
    }
}
#endif
