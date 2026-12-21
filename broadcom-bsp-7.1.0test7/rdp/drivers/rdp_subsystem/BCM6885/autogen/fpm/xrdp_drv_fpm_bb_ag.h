/*
   Copyright (c) 2026 Broadcom
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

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


#ifndef _XRDP_DRV_FPM_BB_AG_H_
#define _XRDP_DRV_FPM_BB_AG_H_

#include <ru.h>
#include <bdmf_interface.h>
#include <rdp_common.h>

#ifdef USE_BDMF_SHELL
#include <bdmf_shell.h>
#endif

typedef struct
{
    bdmf_boolean fifo_empty;
    bdmf_boolean fifo_full;
    uint8_t fifo_used_words;
    uint8_t fifo_rd_cntr;
    uint8_t fifo_wr_cntr;
} fpm_bb_dbg_rxfifo_sts;

typedef struct
{
    bdmf_boolean fifo_empty;
    bdmf_boolean fifo_full;
    uint8_t fifo_used_words;
    uint8_t fifo_rd_cntr;
    uint8_t fifo_wr_cntr;
} fpm_bb_dbg_txfifo_sts;

typedef struct
{
    bdmf_boolean old_task_num;
    bdmf_boolean alc_fre_arb_rr;
    bdmf_boolean alc_fst_ack;
    uint8_t pool_0_size;
    uint8_t pool_1_size;
    uint8_t poolx_en;
} fpm_bb_misc;

typedef struct
{
    bdmf_boolean bypass_clk_gate;
    uint8_t timer_val;
    bdmf_boolean keep_alive_en;
    uint8_t keep_alive_intrvl;
    uint8_t keep_alive_cyc;
} fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl;


/**********************************************************************************************************************
 * force: 
 *     Write 1 to force BB transaction
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_force_set(bdmf_boolean force);
bdmf_error_t ag_drv_fpm_bb_force_get(bdmf_boolean *force);

/**********************************************************************************************************************
 * ctrl: 
 *     Forced control
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_forced_ctrl_set(uint16_t ctrl);
bdmf_error_t ag_drv_fpm_bb_forced_ctrl_get(uint16_t *ctrl);

/**********************************************************************************************************************
 * ta_addr: 
 *     Forced TA address
 * dest_addr: 
 *     Forced destination address
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_forced_addr_set(uint16_t ta_addr, uint16_t dest_addr);
bdmf_error_t ag_drv_fpm_bb_forced_addr_get(uint16_t *ta_addr, uint16_t *dest_addr);

/**********************************************************************************************************************
 * data: 
 *     Forced data
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_forced_data_set(uint32_t data);
bdmf_error_t ag_drv_fpm_bb_forced_data_get(uint32_t *data);

/**********************************************************************************************************************
 * rxfifo_sw_addr: 
 *     SW address for reading FPM BB RXFIFO
 * txfifo_sw_addr: 
 *     SW address for reading FPM BB TXFIFO
 * rxfifo_sw_rst: 
 *     SW reset for FPM BB RXFIFO
 * txfifo_sw_rst: 
 *     SW reset for FPM BB TXFIFO
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_dbg_cfg_set(uint8_t rxfifo_sw_addr, uint8_t txfifo_sw_addr, bdmf_boolean rxfifo_sw_rst, bdmf_boolean txfifo_sw_rst);
bdmf_error_t ag_drv_fpm_bb_dbg_cfg_get(uint8_t *rxfifo_sw_addr, uint8_t *txfifo_sw_addr, bdmf_boolean *rxfifo_sw_rst, bdmf_boolean *txfifo_sw_rst);

/**********************************************************************************************************************
 * fifo_empty: 
 *     FIFO is empty
 * fifo_full: 
 *     FIFO is full
 * fifo_used_words: 
 *     Used words
 * fifo_rd_cntr: 
 *     Write counter
 * fifo_wr_cntr: 
 *     Write counter
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_dbg_rxfifo_sts_get(fpm_bb_dbg_rxfifo_sts *dbg_rxfifo_sts);

/**********************************************************************************************************************
 * fifo_empty: 
 *     FIFO is empty
 * fifo_full: 
 *     FIFO is full
 * fifo_used_words: 
 *     Used words
 * fifo_rd_cntr: 
 *     Write counter
 * fifo_wr_cntr: 
 *     Write counter
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_dbg_txfifo_sts_get(fpm_bb_dbg_txfifo_sts *dbg_txfifo_sts);

/**********************************************************************************************************************
 * data: 
 *     data
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_dbg_rxfifo_data1_get(uint32_t *data);

/**********************************************************************************************************************
 * data: 
 *     data
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_dbg_rxfifo_data2_get(uint32_t *data);

/**********************************************************************************************************************
 * data: 
 *     data
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_dbg_txfifo_data1_get(uint32_t *data);

/**********************************************************************************************************************
 * data: 
 *     data
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_dbg_txfifo_data2_get(uint32_t *data);

/**********************************************************************************************************************
 * data: 
 *     data
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_dbg_txfifo_data3_get(uint32_t *data);

/**********************************************************************************************************************
 * old_task_num: 
 *     old_task_num_format.
 *     1: task_num in legacy bits (according to bb_message excel)
 *     0: default. task_num in bits 59:56 of bb_fpm_data_in
 * alc_fre_arb_rr: 
 *     alloc_free_arb_rr
 *     0: default(legacy) - no rr, free has priority over alloc.
 *     1: new option. rr between free and alloc
 * alc_fst_ack: 
 *     alloc_free_rr
 *     0: default(legacy) - no fast ack. wait until all free commands were popped, and array was searched.
 *     1: new option. ack for alloc is returned immediately according to emptiness of alloc prefetch fifo only.
 * pool_0_size: 
 *     Select how many token are related to pool0:
 *     
 *     0: 6 tkns,
 *     1: 7 tkns,
 *     2: 8 tkns(default),
 *     3: 20 tkns,
 *     
 * pool_1_size: 
 *     Select how many token are related to pool1:
 *     0: 4 tkns(default),
 *     1: 5 tkns,
 *     2: 6 tkns,
 *     3: 8 tkns
 *     
 *     Note: No corresponding configuration for pools_2/3_size, since they always get default: 2 tkns for pool2, 1 tkn
 *     for pool3
 *     
 *     Note: No corresponding configuration for pools_2/3_size, since they always get default: 2 tkns for pool2, 1 tkn
 *     for pool3
 *     
 * poolx_en: 
 *     en bit per pool.
 *     If the bit is 1, the corresponding pool is enabled, if the bit is not 1, the corresponding pool is not enabled.
 *     12: pool0 en,
 *     13: pool1 en,
 *     14: pool2 en,
 *     15: pool3 en,
 *     
 *     
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_misc_set(const fpm_bb_misc *misc);
bdmf_error_t ag_drv_fpm_bb_misc_get(fpm_bb_misc *misc);

/**********************************************************************************************************************
 * bypass_clk_gate: 
 *     If set to 1b1 will disable the clock gate logic such to always enable the clock
 *     TRIGGERS_HW
 *     
 * timer_val: 
 *     For how long should the clock stay active once all conditions for clock disable are met.
 *     TRIGGERS_HW
 *     
 * keep_alive_en: 
 *     Enables the keep alive logic which will periodically enable the clock to assure that no deadlock of clock being
 *     removed completely will occur
 *     TRIGGERS_HW
 *     
 * keep_alive_intrvl: 
 *     If the KEEP alive option is enabled the field will determine for how many cycles should the clock be active
 *     TRIGGERS_HW
 *     
 * keep_alive_cyc: 
 *     If the KEEP alive option is enabled this field will determine for how many cycles should the clock be disabled
 *     (minus the KEEP_ALIVE_INTERVAL)
 *     
 *     So KEEP_ALIVE_CYCLE must be larger than KEEP_ALIVE_INTERVAL.
 *     TRIGGERS_HW
 *     
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl_set(const fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl *fpm_bb_block_fpm_bb_clk_gate_cntrl);
bdmf_error_t ag_drv_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl_get(fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl *fpm_bb_block_fpm_bb_clk_gate_cntrl);

/**********************************************************************************************************************
 * route: 
 *     route address
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute_set(uint32_t route);
bdmf_error_t ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute_get(uint32_t *route);

/**********************************************************************************************************************
 * dest: 
 *     destination source id
 * en: 
 *     enable
 **********************************************************************************************************************/
bdmf_error_t ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl_set(uint16_t dest, bdmf_boolean en);
bdmf_error_t ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl_get(uint16_t *dest, bdmf_boolean *en);

#ifdef USE_BDMF_SHELL
enum
{
    cli_fpm_bb_force,
    cli_fpm_bb_forced_ctrl,
    cli_fpm_bb_forced_addr,
    cli_fpm_bb_forced_data,
    cli_fpm_bb_dbg_cfg,
    cli_fpm_bb_dbg_rxfifo_sts,
    cli_fpm_bb_dbg_txfifo_sts,
    cli_fpm_bb_dbg_rxfifo_data1,
    cli_fpm_bb_dbg_rxfifo_data2,
    cli_fpm_bb_dbg_txfifo_data1,
    cli_fpm_bb_dbg_txfifo_data2,
    cli_fpm_bb_dbg_txfifo_data3,
    cli_fpm_bb_misc,
    cli_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl,
    cli_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute,
    cli_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl,
};

int bcm_fpm_bb_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
bdmfmon_handle_t ag_drv_fpm_bb_cli_init(bdmfmon_handle_t root_dir);

#endif
#endif
