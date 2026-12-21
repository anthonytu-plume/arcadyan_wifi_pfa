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
#include "rdp_subsystem_common.h"
#include "rdp_common.h"
#include "rdp_drv_dma.h"
#if defined(CONFIG_BA_RPC) && !defined(CONFIG_BRCM_QEMU) && !defined(RDP_SIM)
#include "ba_rpc_svc.h"
#endif
#include "data_path_init.h"

#if defined(CONFIG_BA_RPC) && !defined(CONFIG_BRCM_QEMU) && !defined(RDP_SIM)
#if defined(TOTAL_DMA_COUNT_2)
static int s_ba_rpc_tokens[DMA1_TOKEN + 1];
#else
static int s_ba_rpc_tokens[DMA3_TOKEN + 1];
#endif
static int s_ba_rpc_tokens_valid = 0;

/* Cache all token values on first call (must be in sleepable context).
 * Subsequent calls (e.g. from atomic port-switch re-init) reuse cached values. */
static int drv_dma_ba_rpc_get_token(int idx)
{
    if (!s_ba_rpc_tokens_valid) {
        int i;
#if defined(TOTAL_DMA_COUNT_2)
        for (i = DMA0_TOKEN; i <= DMA1_TOKEN; i++)
#else
        for (i = DMA0_TOKEN; i <= DMA3_TOKEN; i++)
#endif
            s_ba_rpc_tokens[i] = bcm_rpc_ba_get_dma_tokens(i);
        s_ba_rpc_tokens_valid = 1;
    }
    return s_ba_rpc_tokens[idx];
}
#endif

#ifdef USE_BDMF_SHELL
#include "rdpa_types.h" 

static int drv_dma_cli_debug_info_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    dma_id_e dma_id = parm[0].value.unumber;
    bdmf_error_t rc = BDMF_ERR_OK;
    dma_debug_info debug_info = {};
    uint8_t emac_index, i, value;
    uint32_t value_32;
    uint8_t rxpri, txpri, rxweight, txweight, into_u, out_of_u;
    
#if ((CHIP_VER >= RDP_GEN_50) && (CHIP_VER != RDP_GEN_62))
    bdmf_boolean ddr_set, sram_set;
    uint8_t ddr, sram;
#endif
    
    
    rc = ag_drv_dma_debug_info_get(dma_id, &debug_info);
    if (!rc)
    {
        bdmf_session_print(session, "%s debug info:\n\r", dma_id_enum_table[dma_id].name);
        bdmf_session_print(session, "====================\n\r");
        bdmf_session_print(session, "indirect read request valid bit: %d\n\r", debug_info.valid);
        bdmf_session_print(session, "read data valid bit:             %d\n\r", debug_info.ready);
        bdmf_session_print(session, "Selected source:                 %d\n\r", debug_info.sel_src);
        bdmf_session_print(session, "indirect read access address:    0x%x\n\r", debug_info.address);
        bdmf_session_print(session, "indirect read access data cs:    0x%x\n\r", debug_info.datacs);
        bdmf_session_print(session, "indirect read access chunk descriptors cs: 0x%x\n\r", debug_info.cdcs);
        bdmf_session_print(session, "indirect read access read requests cs: 0x%x\n\r", debug_info.rrcs);
    }

/* todo fix it for 6888 and 6837 */
#if ((CHIP_VER >= RDP_GEN_50) && (CHIP_VER != RDP_GEN_62))
    rc = ag_drv_dma_config_ubus_credits_get(dma_id, &ddr, &sram, &ddr_set, &sram_set);
    if (!rc)
    {
        bdmf_session_print(session, "ubus credit ddr=0x%x, sram=0x%x, ddr_set=%d, sram_set=%d\n\r", ddr, sram, ddr_set, sram_set);
    }
#endif

    for (emac_index = rdpa_emac0; emac_index < rdpa_emac__num_of; emac_index++)
    {
        bdmf_session_print(session, "Emac index : %d\n\r", emac_index);
        rc = ag_drv_dma_debug_req_cnt_rx_get(dma_id, emac_index, &value);
        if (!rc)
        {
            bdmf_session_print(session, "request counter rx:  %d\n\r", value);
        }
        rc = ag_drv_dma_debug_req_cnt_rx_acc_get(dma_id, emac_index, &value_32);
        if (!rc)
        {
            bdmf_session_print(session, "acc request counter rx:  %d\n\r", value_32);
        }
        rc = ag_drv_dma_debug_req_cnt_tx_get(dma_id, emac_index, &value);
        if (!rc)
        {
            bdmf_session_print(session, "request counter tx:  %d\n\r", value);
        }
        rc = ag_drv_dma_debug_req_cnt_tx_acc_get(dma_id, emac_index, &value_32);
        if (!rc)
        {
            bdmf_session_print(session, "acc request counter tx:  %d\n\r", value_32);
        }
        rc =  ag_drv_dma_config_pri_get(dma_id, emac_index, &rxpri, &txpri);
        if (!rc)
        {
            bdmf_session_print(session, "rx priority=0x%x, tx priority=0x%x\n\r", rxpri, txpri);
        }
        rc =  ag_drv_dma_config_weight_get(dma_id, emac_index, &rxweight, &txweight);
        if (!rc)
        {
            bdmf_session_print(session, "rx rxweight=0x%x, tx txweight=0x%x\n\r", rxweight, txweight);
        }
        rc = ag_drv_dma_config_u_thresh_get(dma_id, emac_index, &into_u, &out_of_u);
        if (!rc)
        {
            bdmf_session_print(session, "dma_config.U_THRESH into_u=0x%x, out_of_u=0x%x\n\r", into_u, out_of_u);
        }
    }

    for (i = 0; i < 4; i++)
    {
        rc = ag_drv_dma_debug_rddata_get(dma_id, i, &value_32);
        if (!rc)
        {
            bdmf_session_print(session, "RAM data. word: %d ; data:  0x%x\n\r", i, value_32);
        }
    }
    return rc;
}

static bdmfmon_handle_t bbh_dir;

void drv_dma_cli_init(bdmfmon_handle_t driver_dir)
{
    bbh_dir = ag_drv_dma_cli_init(driver_dir);

    BDMFMON_MAKE_CMD(bbh_dir, "debug_info", "dma debug information", drv_dma_cli_debug_info_get,
        BDMFMON_MAKE_PARM_ENUM("dma_id", "dma_id", dma_id_enum_table, 0));
}

void drv_dma_cli_exit(bdmfmon_handle_t driver_dir)
{
    if (bbh_dir)
    {
        bdmfmon_token_destroy(bbh_dir);
        bbh_dir = NULL;
    }
}
/******************************************************************************/
/*                                                                            */
/* Driver shell functions                                                     */
/*                                                                            */
/******************************************************************************/
/* 
    (DMA0, DMA1, SDMA0, SDMA1) 
    drv_dma_cli_debug_info_get 
    ag:
     ag_drv_dma_config_num_of_writes_get
     ag_drv_dma_config_num_of_reads_get
     ag_drv_dma_config_periph_source_get
*/


#endif /* USE_BDMF_SHELL */

/* Common Data Path init functions */
#if (CHIP_VER >= RDP_GEN_62)

extern uint8_t g_bbhrx_to_dma[DMA_NUM][PERIPHERALS_PER_DMA];
extern uint8_t g_bbhtx_to_dma[DMA_NUM][PERIPHERALS_PER_DMA];

extern int bbh_rx_buff_chunks_profile[NUM_OF_PERIPHERALS_PER_DMA];
extern int bbh_rx_buff_offsets_profile[NUM_OF_PERIPHERALS_PER_DMA];

extern int dma_bbh_rx_buff_chunks_profile[NUM_OF_PERIPHERALS_PER_DMA];

extern int dma_into_urgent_threshold[NUM_OF_PERIPHERALS_PER_DMA];
extern int dma_out_urgent_threshold[NUM_OF_PERIPHERALS_PER_DMA];

extern uint8_t dma_strict_priority_rx_new[NUM_OF_PERIPHERALS_PER_DMA];
extern uint8_t dma_strict_priority_tx_new[NUM_OF_PERIPHERALS_PER_DMA];

extern uint8_t dma_bb_source_rx_new[NUM_OF_PERIPHERALS_PER_DMA];
extern uint8_t dma_bb_source_tx_new[NUM_OF_PERIPHERALS_PER_DMA];

extern uint8_t dma_rr_weight_rx_new[NUM_OF_PERIPHERALS_PER_DMA];
extern uint8_t dma_rr_weight_tx_new[NUM_OF_PERIPHERALS_PER_DMA];

extern uint8_t dma__num_of_bbhtx_per_dma[DMA_NUM];
extern uint8_t dma__num_of_bbhrx_per_dma[DMA_NUM];
extern uint8_t dma_bbh_tx_buff_num_new[NUM_OF_PERIPHERALS_PER_DMA];

int drv_dma_data_path_sdma_init(void)
{
    int dma_id, peripheral_id;
    bdmf_error_t rc = BDMF_ERR_OK;
    int rx_start_index_in_array = 0;
    int tx_start_index_in_array = 0;
    int array_index;
    uint8_t rxsource;
    uint8_t txsource;
    dma_config_ubus_credits config_ubus_credits = {0,0,0,0,0,0};

    for (dma_id = 0; dma_id < DMA_NUM; dma_id++)
    {
        for (peripheral_id = 0; peripheral_id < PERIPHERALS_PER_DMA; peripheral_id++)
        {
            if (g_bbhrx_to_dma[dma_id][peripheral_id])
            {
                array_index = peripheral_id + rx_start_index_in_array;
                BUG_ON(array_index >= NUM_OF_PERIPHERALS_PER_DMA);

                rc = rc ? rc : ag_drv_dma_config_num_of_writes_set(dma_id, peripheral_id,
                    dma_bbh_rx_buff_chunks_profile[array_index]);
                rc = rc ? rc : ag_drv_dma_config_u_thresh_set(dma_id, peripheral_id,
                    dma_into_urgent_threshold[array_index], dma_out_urgent_threshold[array_index]);
                rc = rc ? rc : ag_drv_dma_config_pri_set(dma_id, peripheral_id, dma_strict_priority_rx_new[array_index],
                    dma_strict_priority_tx_new[array_index]);
                rc = rc ? rc : ag_drv_dma_config_weight_set(dma_id, peripheral_id, dma_rr_weight_rx_new[array_index],
                    dma_rr_weight_tx_new[array_index]);
                rc = rc ? rc :ag_drv_dma_config_periph_source_get(dma_id, peripheral_id, &rxsource, &txsource);
                rc = rc ? rc : ag_drv_dma_config_periph_source_set(dma_id, peripheral_id,
                    dma_bb_source_rx_new[array_index], txsource);
            }

            if (g_bbhtx_to_dma[dma_id][peripheral_id])
            {
                array_index = peripheral_id * 2 + tx_start_index_in_array * 2;
                BUG_ON((array_index + 1) >= NUM_OF_PERIPHERALS_PER_DMA);

                /* each DMA "sees" each BBH TX twice. one as PSRAM BBH and one as DDR BBH */
                rc = rc ? rc :ag_drv_dma_config_target_mem_set(dma_id, peripheral_id * 2, 1, 0);
                rc = rc ? rc :ag_drv_dma_config_target_mem_set(dma_id, peripheral_id * 2 + 1, 1, 1);
                rc = rc ? rc : ag_drv_dma_config_num_of_reads_set(dma_id, peripheral_id * 2,
                    dma_bbh_tx_buff_num_new[array_index]);
                rc = rc ? rc : ag_drv_dma_config_num_of_reads_set(dma_id, peripheral_id * 2 + 1,
                    dma_bbh_tx_buff_num_new[array_index+1]);

                rc = rc ? rc :ag_drv_dma_config_periph_source_get(dma_id, peripheral_id * 2, &rxsource, &txsource);
                rc = rc ? rc : ag_drv_dma_config_periph_source_set(dma_id, peripheral_id * 2, rxsource,
                    dma_bb_source_tx_new[array_index]);

                rc = rc ? rc :ag_drv_dma_config_periph_source_get(dma_id, (peripheral_id * 2) + 1, &rxsource,
                    &txsource);
                rc = rc ? rc : ag_drv_dma_config_periph_source_set(dma_id, (peripheral_id * 2) + 1, rxsource,
                    dma_bb_source_tx_new[array_index + 1]);
            }

        }
        ag_drv_dma_config_ubus_credits_get(dma_id, &config_ubus_credits);

        switch (dma_id)
        {
            case DMA_COPY_ID:
                config_ubus_credits.ddr = DMA_DDR_CREDITS_0;
#if defined(CONFIG_BA_RPC) && !defined(CONFIG_BRCM_QEMU) && !defined(RDP_SIM)
                {
                    int token_val = drv_dma_ba_rpc_get_token(DMA0_TOKEN);
                    if (token_val >= 0)
                        config_ubus_credits.ddr = token_val;
                }
#endif
                config_ubus_credits.sram = DMA_PSRAM_CREDITS_0;
                config_ubus_credits.ddr_set = 1;
                config_ubus_credits.sram_set = 1;
                rc = rc ? rc :ag_drv_dma_config_ubus_credits_set(dma_id, &config_ubus_credits);
                config_ubus_credits.ddr_set = 0;
                config_ubus_credits.sram_set = 0;
                rc = rc ? rc :ag_drv_dma_config_ubus_credits_set(dma_id, &config_ubus_credits);
            break;

            case DMA1_ID:
                config_ubus_credits.ddr = DMA_DDR_CREDITS_1;
#if defined(CONFIG_BA_RPC) && !defined(CONFIG_BRCM_QEMU) && !defined(RDP_SIM)
                {
                    int token_val = drv_dma_ba_rpc_get_token(DMA1_TOKEN);
                    if (token_val >= 0) 
                        config_ubus_credits.ddr = token_val;
                }
#endif
                config_ubus_credits.sram = DMA_PSRAM_CREDITS_1;
                config_ubus_credits.ddr_set = 1;
                config_ubus_credits.sram_set = 1;
                rc = rc ? rc :ag_drv_dma_config_ubus_credits_set(dma_id, &config_ubus_credits);
                config_ubus_credits.ddr_set = 0;
                config_ubus_credits.sram_set = 0;
                rc = rc ? rc :ag_drv_dma_config_ubus_credits_set(dma_id, &config_ubus_credits);
            break;

#if !defined(TOTAL_DMA_COUNT_2)
            case DMA2_ID:
                config_ubus_credits.ddr = DMA_DDR_CREDITS_2;
#if defined(CONFIG_BA_RPC) && !defined(CONFIG_BRCM_QEMU) && !defined(RDP_SIM)
                {
                    int token_val = drv_dma_ba_rpc_get_token(DMA2_TOKEN);
                    if (token_val >= 0)
                        config_ubus_credits.ddr = token_val;
                }
#endif
                config_ubus_credits.sram = DMA_PSRAM_CREDITS_2;
                config_ubus_credits.ddr_set = 1;
                config_ubus_credits.sram_set = 1;
                rc = rc ? rc :ag_drv_dma_config_ubus_credits_set(dma_id, &config_ubus_credits);
                config_ubus_credits.ddr_set = 0;
                config_ubus_credits.sram_set = 0;
                rc = rc ? rc :ag_drv_dma_config_ubus_credits_set(dma_id, &config_ubus_credits);
            break;

            case DMA3_ID:
                config_ubus_credits.ddr = DMA_DDR_CREDITS_3;
#if defined(CONFIG_BA_RPC) && !defined(CONFIG_BRCM_QEMU) && !defined(RDP_SIM)
                {
                    int token_val = drv_dma_ba_rpc_get_token(DMA3_TOKEN);
                    if (token_val >= 0)
                        config_ubus_credits.ddr = token_val;
                }
#endif
                config_ubus_credits.sram = DMA_PSRAM_CREDITS_3;
                config_ubus_credits.ddr_set = 1;
                config_ubus_credits.sram_set = 1;
                rc = rc ? rc :ag_drv_dma_config_ubus_credits_set(dma_id, &config_ubus_credits);
                config_ubus_credits.ddr_set = 0;
                config_ubus_credits.sram_set = 0;
                rc = rc ? rc :ag_drv_dma_config_ubus_credits_set(dma_id, &config_ubus_credits);
            break;
#endif

            default:
                break;
        }

#if defined(BCM6888_B0) || defined(BCM68375) || defined(BCM68565) || defined(BCM68565B0) || defined(BCM4918)
        rc = rc ? rc :ag_drv_dma_config_max_otf_bytes_set(dma_id, DMA_DDR_BYTES_OTF, DMA_PSRAM_BYTES_OTF);
#else
        rc = rc ? rc :ag_drv_dma_config_max_otf_set(dma_id, DMA_DDR_BYTES_OTF, DMA_PSRAM_BYTES_OTF);
#endif

        rx_start_index_in_array += dma__num_of_bbhrx_per_dma[dma_id];
        tx_start_index_in_array += dma__num_of_bbhtx_per_dma[dma_id];
    }

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize dma_sdma driver\n");

    return rc;
}

#ifdef DEBUG_PRINT_DMA_PROFILE
void drv_dma_data_path_allocs_dump(char *title)
{
    bdmf_trace("%s\n", title);
    print_int_list(&bbh_rx_buff_chunks_profile[0], BBH_ID_NUM, "bbh_rx_buff_chunks_profile");
    print_int_list(&bbh_rx_buff_offsets_profile[0], BBH_ID_NUM, "bbh_rx_buff_offsets_profile");
    print_int_list(&dma_bbh_rx_buff_chunks_profile[0], BBH_ID_NUM, "dma_bbh_rx_buff_chunks_profile");
    print_int_list(&dma_into_urgent_threshold[0], NUM_OF_PERIPHERALS_PER_DMA, "dma_into_urgent_threshold");
    print_int_list(&dma_out_urgent_threshold[0], NUM_OF_PERIPHERALS_PER_DMA, "dma_out_urgent_threshold");
}
#endif

#endif /* GEN_62*/



