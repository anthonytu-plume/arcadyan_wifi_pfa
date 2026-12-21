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


#include "xrdp_drv_drivers_common_ag.h"
#include "xrdp_drv_fpm_bb_ag.h"

#define BLOCK_ADDR_COUNT_BITS 0
#define BLOCK_ADDR_COUNT (1<<BLOCK_ADDR_COUNT_BITS)

bdmf_error_t ag_drv_fpm_bb_force_set(bdmf_boolean force)
{
    uint32_t reg_force = 0;

#ifdef VALIDATE_PARMS
    if ((force >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_force = RU_FIELD_SET(0, FPM_BB, FORCE, FORCE, reg_force, force);

    RU_REG_WRITE(0, FPM_BB, FORCE, reg_force);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_force_get(bdmf_boolean *force)
{
    uint32_t reg_force;

#ifdef VALIDATE_PARMS
    if (!force)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, FORCE, reg_force);

    *force = RU_FIELD_GET(0, FPM_BB, FORCE, FORCE, reg_force);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_forced_ctrl_set(uint16_t ctrl)
{
    uint32_t reg_forced_ctrl = 0;

#ifdef VALIDATE_PARMS
    if ((ctrl >= _12BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_forced_ctrl = RU_FIELD_SET(0, FPM_BB, FORCED_CTRL, CTRL, reg_forced_ctrl, ctrl);

    RU_REG_WRITE(0, FPM_BB, FORCED_CTRL, reg_forced_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_forced_ctrl_get(uint16_t *ctrl)
{
    uint32_t reg_forced_ctrl;

#ifdef VALIDATE_PARMS
    if (!ctrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, FORCED_CTRL, reg_forced_ctrl);

    *ctrl = RU_FIELD_GET(0, FPM_BB, FORCED_CTRL, CTRL, reg_forced_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_forced_addr_set(uint16_t ta_addr, uint16_t dest_addr)
{
    uint32_t reg_forced_addr = 0;

#ifdef VALIDATE_PARMS
    if ((dest_addr >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_forced_addr = RU_FIELD_SET(0, FPM_BB, FORCED_ADDR, TA_ADDR, reg_forced_addr, ta_addr);
    reg_forced_addr = RU_FIELD_SET(0, FPM_BB, FORCED_ADDR, DEST_ADDR, reg_forced_addr, dest_addr);

    RU_REG_WRITE(0, FPM_BB, FORCED_ADDR, reg_forced_addr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_forced_addr_get(uint16_t *ta_addr, uint16_t *dest_addr)
{
    uint32_t reg_forced_addr;

#ifdef VALIDATE_PARMS
    if (!ta_addr || !dest_addr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, FORCED_ADDR, reg_forced_addr);

    *ta_addr = RU_FIELD_GET(0, FPM_BB, FORCED_ADDR, TA_ADDR, reg_forced_addr);
    *dest_addr = RU_FIELD_GET(0, FPM_BB, FORCED_ADDR, DEST_ADDR, reg_forced_addr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_forced_data_set(uint32_t data)
{
    uint32_t reg_forced_data = 0;

#ifdef VALIDATE_PARMS
#endif

    reg_forced_data = RU_FIELD_SET(0, FPM_BB, FORCED_DATA, DATA, reg_forced_data, data);

    RU_REG_WRITE(0, FPM_BB, FORCED_DATA, reg_forced_data);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_forced_data_get(uint32_t *data)
{
    uint32_t reg_forced_data;

#ifdef VALIDATE_PARMS
    if (!data)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, FORCED_DATA, reg_forced_data);

    *data = RU_FIELD_GET(0, FPM_BB, FORCED_DATA, DATA, reg_forced_data);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_dbg_cfg_set(uint8_t rxfifo_sw_addr, uint8_t txfifo_sw_addr, bdmf_boolean rxfifo_sw_rst, bdmf_boolean txfifo_sw_rst)
{
    uint32_t reg_dbg_cfg = 0;

#ifdef VALIDATE_PARMS
    if ((rxfifo_sw_addr >= _4BITS_MAX_VAL_) ||
       (txfifo_sw_addr >= _4BITS_MAX_VAL_) ||
       (rxfifo_sw_rst >= _1BITS_MAX_VAL_) ||
       (txfifo_sw_rst >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dbg_cfg = RU_FIELD_SET(0, FPM_BB, DBG_CFG, RXFIFO_SW_ADDR, reg_dbg_cfg, rxfifo_sw_addr);
    reg_dbg_cfg = RU_FIELD_SET(0, FPM_BB, DBG_CFG, TXFIFO_SW_ADDR, reg_dbg_cfg, txfifo_sw_addr);
    reg_dbg_cfg = RU_FIELD_SET(0, FPM_BB, DBG_CFG, RXFIFO_SW_RST, reg_dbg_cfg, rxfifo_sw_rst);
    reg_dbg_cfg = RU_FIELD_SET(0, FPM_BB, DBG_CFG, TXFIFO_SW_RST, reg_dbg_cfg, txfifo_sw_rst);

    RU_REG_WRITE(0, FPM_BB, DBG_CFG, reg_dbg_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_dbg_cfg_get(uint8_t *rxfifo_sw_addr, uint8_t *txfifo_sw_addr, bdmf_boolean *rxfifo_sw_rst, bdmf_boolean *txfifo_sw_rst)
{
    uint32_t reg_dbg_cfg;

#ifdef VALIDATE_PARMS
    if (!rxfifo_sw_addr || !txfifo_sw_addr || !rxfifo_sw_rst || !txfifo_sw_rst)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, DBG_CFG, reg_dbg_cfg);

    *rxfifo_sw_addr = RU_FIELD_GET(0, FPM_BB, DBG_CFG, RXFIFO_SW_ADDR, reg_dbg_cfg);
    *txfifo_sw_addr = RU_FIELD_GET(0, FPM_BB, DBG_CFG, TXFIFO_SW_ADDR, reg_dbg_cfg);
    *rxfifo_sw_rst = RU_FIELD_GET(0, FPM_BB, DBG_CFG, RXFIFO_SW_RST, reg_dbg_cfg);
    *txfifo_sw_rst = RU_FIELD_GET(0, FPM_BB, DBG_CFG, TXFIFO_SW_RST, reg_dbg_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_dbg_rxfifo_sts_get(fpm_bb_dbg_rxfifo_sts *dbg_rxfifo_sts)
{
    uint32_t reg_dbg_rxfifo_sts;

#ifdef VALIDATE_PARMS
    if (!dbg_rxfifo_sts)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, DBG_RXFIFO_STS, reg_dbg_rxfifo_sts);

    dbg_rxfifo_sts->fifo_empty = RU_FIELD_GET(0, FPM_BB, DBG_RXFIFO_STS, FIFO_EMPTY, reg_dbg_rxfifo_sts);
    dbg_rxfifo_sts->fifo_full = RU_FIELD_GET(0, FPM_BB, DBG_RXFIFO_STS, FIFO_FULL, reg_dbg_rxfifo_sts);
    dbg_rxfifo_sts->fifo_used_words = RU_FIELD_GET(0, FPM_BB, DBG_RXFIFO_STS, FIFO_USED_WORDS, reg_dbg_rxfifo_sts);
    dbg_rxfifo_sts->fifo_rd_cntr = RU_FIELD_GET(0, FPM_BB, DBG_RXFIFO_STS, FIFO_RD_CNTR, reg_dbg_rxfifo_sts);
    dbg_rxfifo_sts->fifo_wr_cntr = RU_FIELD_GET(0, FPM_BB, DBG_RXFIFO_STS, FIFO_WR_CNTR, reg_dbg_rxfifo_sts);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_dbg_txfifo_sts_get(fpm_bb_dbg_txfifo_sts *dbg_txfifo_sts)
{
    uint32_t reg_dbg_txfifo_sts;

#ifdef VALIDATE_PARMS
    if (!dbg_txfifo_sts)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, DBG_TXFIFO_STS, reg_dbg_txfifo_sts);

    dbg_txfifo_sts->fifo_empty = RU_FIELD_GET(0, FPM_BB, DBG_TXFIFO_STS, FIFO_EMPTY, reg_dbg_txfifo_sts);
    dbg_txfifo_sts->fifo_full = RU_FIELD_GET(0, FPM_BB, DBG_TXFIFO_STS, FIFO_FULL, reg_dbg_txfifo_sts);
    dbg_txfifo_sts->fifo_used_words = RU_FIELD_GET(0, FPM_BB, DBG_TXFIFO_STS, FIFO_USED_WORDS, reg_dbg_txfifo_sts);
    dbg_txfifo_sts->fifo_rd_cntr = RU_FIELD_GET(0, FPM_BB, DBG_TXFIFO_STS, FIFO_RD_CNTR, reg_dbg_txfifo_sts);
    dbg_txfifo_sts->fifo_wr_cntr = RU_FIELD_GET(0, FPM_BB, DBG_TXFIFO_STS, FIFO_WR_CNTR, reg_dbg_txfifo_sts);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_dbg_rxfifo_data1_get(uint32_t *data)
{
    uint32_t reg_dbg_rxfifo_data1;

#ifdef VALIDATE_PARMS
    if (!data)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, DBG_RXFIFO_DATA1, reg_dbg_rxfifo_data1);

    *data = RU_FIELD_GET(0, FPM_BB, DBG_RXFIFO_DATA1, DATA, reg_dbg_rxfifo_data1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_dbg_rxfifo_data2_get(uint32_t *data)
{
    uint32_t reg_dbg_rxfifo_data2;

#ifdef VALIDATE_PARMS
    if (!data)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, DBG_RXFIFO_DATA2, reg_dbg_rxfifo_data2);

    *data = RU_FIELD_GET(0, FPM_BB, DBG_RXFIFO_DATA2, DATA, reg_dbg_rxfifo_data2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_dbg_txfifo_data1_get(uint32_t *data)
{
    uint32_t reg_dbg_txfifo_data1;

#ifdef VALIDATE_PARMS
    if (!data)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, DBG_TXFIFO_DATA1, reg_dbg_txfifo_data1);

    *data = RU_FIELD_GET(0, FPM_BB, DBG_TXFIFO_DATA1, DATA, reg_dbg_txfifo_data1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_dbg_txfifo_data2_get(uint32_t *data)
{
    uint32_t reg_dbg_txfifo_data2;

#ifdef VALIDATE_PARMS
    if (!data)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, DBG_TXFIFO_DATA2, reg_dbg_txfifo_data2);

    *data = RU_FIELD_GET(0, FPM_BB, DBG_TXFIFO_DATA2, DATA, reg_dbg_txfifo_data2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_dbg_txfifo_data3_get(uint32_t *data)
{
    uint32_t reg_dbg_txfifo_data3;

#ifdef VALIDATE_PARMS
    if (!data)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, DBG_TXFIFO_DATA3, reg_dbg_txfifo_data3);

    *data = RU_FIELD_GET(0, FPM_BB, DBG_TXFIFO_DATA3, DATA, reg_dbg_txfifo_data3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_misc_set(const fpm_bb_misc *misc)
{
    uint32_t reg_misc = 0;

#ifdef VALIDATE_PARMS
    if(!misc)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((misc->old_task_num >= _1BITS_MAX_VAL_) ||
       (misc->alc_fre_arb_rr >= _1BITS_MAX_VAL_) ||
       (misc->alc_fst_ack >= _1BITS_MAX_VAL_) ||
       (misc->pool_0_size >= _2BITS_MAX_VAL_) ||
       (misc->pool_1_size >= _2BITS_MAX_VAL_) ||
       (misc->poolx_en >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_misc = RU_FIELD_SET(0, FPM_BB, MISC, OLD_TASK_NUM, reg_misc, misc->old_task_num);
    reg_misc = RU_FIELD_SET(0, FPM_BB, MISC, ALC_FRE_ARB_RR, reg_misc, misc->alc_fre_arb_rr);
    reg_misc = RU_FIELD_SET(0, FPM_BB, MISC, ALC_FST_ACK, reg_misc, misc->alc_fst_ack);
    reg_misc = RU_FIELD_SET(0, FPM_BB, MISC, POOL_0_SIZE, reg_misc, misc->pool_0_size);
    reg_misc = RU_FIELD_SET(0, FPM_BB, MISC, POOL_1_SIZE, reg_misc, misc->pool_1_size);
    reg_misc = RU_FIELD_SET(0, FPM_BB, MISC, POOLX_EN, reg_misc, misc->poolx_en);

    RU_REG_WRITE(0, FPM_BB, MISC, reg_misc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_misc_get(fpm_bb_misc *misc)
{
    uint32_t reg_misc;

#ifdef VALIDATE_PARMS
    if (!misc)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, MISC, reg_misc);

    misc->old_task_num = RU_FIELD_GET(0, FPM_BB, MISC, OLD_TASK_NUM, reg_misc);
    misc->alc_fre_arb_rr = RU_FIELD_GET(0, FPM_BB, MISC, ALC_FRE_ARB_RR, reg_misc);
    misc->alc_fst_ack = RU_FIELD_GET(0, FPM_BB, MISC, ALC_FST_ACK, reg_misc);
    misc->pool_0_size = RU_FIELD_GET(0, FPM_BB, MISC, POOL_0_SIZE, reg_misc);
    misc->pool_1_size = RU_FIELD_GET(0, FPM_BB, MISC, POOL_1_SIZE, reg_misc);
    misc->poolx_en = RU_FIELD_GET(0, FPM_BB, MISC, POOLX_EN, reg_misc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl_set(const fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl *fpm_bb_block_fpm_bb_clk_gate_cntrl)
{
    uint32_t reg_fpm_bb_block_fpm_bb_clk_gate_cntrl = 0;

#ifdef VALIDATE_PARMS
    if(!fpm_bb_block_fpm_bb_clk_gate_cntrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((fpm_bb_block_fpm_bb_clk_gate_cntrl->bypass_clk_gate >= _1BITS_MAX_VAL_) ||
       (fpm_bb_block_fpm_bb_clk_gate_cntrl->keep_alive_en >= _1BITS_MAX_VAL_) ||
       (fpm_bb_block_fpm_bb_clk_gate_cntrl->keep_alive_intrvl >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_fpm_bb_block_fpm_bb_clk_gate_cntrl = RU_FIELD_SET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL, BYPASS_CLK_GATE, reg_fpm_bb_block_fpm_bb_clk_gate_cntrl, fpm_bb_block_fpm_bb_clk_gate_cntrl->bypass_clk_gate);
    reg_fpm_bb_block_fpm_bb_clk_gate_cntrl = RU_FIELD_SET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL, TIMER_VAL, reg_fpm_bb_block_fpm_bb_clk_gate_cntrl, fpm_bb_block_fpm_bb_clk_gate_cntrl->timer_val);
    reg_fpm_bb_block_fpm_bb_clk_gate_cntrl = RU_FIELD_SET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL, KEEP_ALIVE_EN, reg_fpm_bb_block_fpm_bb_clk_gate_cntrl, fpm_bb_block_fpm_bb_clk_gate_cntrl->keep_alive_en);
    reg_fpm_bb_block_fpm_bb_clk_gate_cntrl = RU_FIELD_SET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL, KEEP_ALIVE_INTRVL, reg_fpm_bb_block_fpm_bb_clk_gate_cntrl, fpm_bb_block_fpm_bb_clk_gate_cntrl->keep_alive_intrvl);
    reg_fpm_bb_block_fpm_bb_clk_gate_cntrl = RU_FIELD_SET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL, KEEP_ALIVE_CYC, reg_fpm_bb_block_fpm_bb_clk_gate_cntrl, fpm_bb_block_fpm_bb_clk_gate_cntrl->keep_alive_cyc);

    RU_REG_WRITE(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL, reg_fpm_bb_block_fpm_bb_clk_gate_cntrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl_get(fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl *fpm_bb_block_fpm_bb_clk_gate_cntrl)
{
    uint32_t reg_fpm_bb_block_fpm_bb_clk_gate_cntrl;

#ifdef VALIDATE_PARMS
    if (!fpm_bb_block_fpm_bb_clk_gate_cntrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL, reg_fpm_bb_block_fpm_bb_clk_gate_cntrl);

    fpm_bb_block_fpm_bb_clk_gate_cntrl->bypass_clk_gate = RU_FIELD_GET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL, BYPASS_CLK_GATE, reg_fpm_bb_block_fpm_bb_clk_gate_cntrl);
    fpm_bb_block_fpm_bb_clk_gate_cntrl->timer_val = RU_FIELD_GET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL, TIMER_VAL, reg_fpm_bb_block_fpm_bb_clk_gate_cntrl);
    fpm_bb_block_fpm_bb_clk_gate_cntrl->keep_alive_en = RU_FIELD_GET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL, KEEP_ALIVE_EN, reg_fpm_bb_block_fpm_bb_clk_gate_cntrl);
    fpm_bb_block_fpm_bb_clk_gate_cntrl->keep_alive_intrvl = RU_FIELD_GET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL, KEEP_ALIVE_INTRVL, reg_fpm_bb_block_fpm_bb_clk_gate_cntrl);
    fpm_bb_block_fpm_bb_clk_gate_cntrl->keep_alive_cyc = RU_FIELD_GET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL, KEEP_ALIVE_CYC, reg_fpm_bb_block_fpm_bb_clk_gate_cntrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute_set(uint32_t route)
{
    uint32_t reg_fpm_bb_block_fpm_bb_bbovrdroute = 0;

#ifdef VALIDATE_PARMS
    if ((route >= _25BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_fpm_bb_block_fpm_bb_bbovrdroute = RU_FIELD_SET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE, ROUTE, reg_fpm_bb_block_fpm_bb_bbovrdroute, route);

    RU_REG_WRITE(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE, reg_fpm_bb_block_fpm_bb_bbovrdroute);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute_get(uint32_t *route)
{
    uint32_t reg_fpm_bb_block_fpm_bb_bbovrdroute;

#ifdef VALIDATE_PARMS
    if (!route)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE, reg_fpm_bb_block_fpm_bb_bbovrdroute);

    *route = RU_FIELD_GET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE, ROUTE, reg_fpm_bb_block_fpm_bb_bbovrdroute);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl_set(uint16_t dest, bdmf_boolean en)
{
    uint32_t reg_fpm_bb_block_fpm_bb_bbovrdctrl = 0;

#ifdef VALIDATE_PARMS
    if ((dest >= _9BITS_MAX_VAL_) ||
       (en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_fpm_bb_block_fpm_bb_bbovrdctrl = RU_FIELD_SET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL, DEST, reg_fpm_bb_block_fpm_bb_bbovrdctrl, dest);
    reg_fpm_bb_block_fpm_bb_bbovrdctrl = RU_FIELD_SET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL, EN, reg_fpm_bb_block_fpm_bb_bbovrdctrl, en);

    RU_REG_WRITE(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL, reg_fpm_bb_block_fpm_bb_bbovrdctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl_get(uint16_t *dest, bdmf_boolean *en)
{
    uint32_t reg_fpm_bb_block_fpm_bb_bbovrdctrl;

#ifdef VALIDATE_PARMS
    if (!dest || !en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ_IN_PLACE(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL, reg_fpm_bb_block_fpm_bb_bbovrdctrl);

    *dest = RU_FIELD_GET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL, DEST, reg_fpm_bb_block_fpm_bb_bbovrdctrl);
    *en = RU_FIELD_GET(0, FPM_BB, FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL, EN, reg_fpm_bb_block_fpm_bb_bbovrdctrl);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL

typedef enum
{
    bdmf_address_force,
    bdmf_address_forced_ctrl,
    bdmf_address_forced_addr,
    bdmf_address_forced_data,
    bdmf_address_dbg_cfg,
    bdmf_address_dbg_rxfifo_sts,
    bdmf_address_dbg_txfifo_sts,
    bdmf_address_dbg_rxfifo_data1,
    bdmf_address_dbg_rxfifo_data2,
    bdmf_address_dbg_txfifo_data1,
    bdmf_address_dbg_txfifo_data2,
    bdmf_address_dbg_txfifo_data3,
    bdmf_address_misc,
    bdmf_address_fpm_bb_block_fpm_bb_clk_gate_cntrl,
    bdmf_address_fpm_bb_block_fpm_bb_bbovrdroute,
    bdmf_address_fpm_bb_block_fpm_bb_bbovrdctrl,
}
bdmf_address;

static int ag_drv_fpm_bb_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t ag_err;

    switch (parm[0].value.unumber)
    {
    case cli_fpm_bb_force:
        ag_err = ag_drv_fpm_bb_force_set(parm[1].value.unumber);
        break;
    case cli_fpm_bb_forced_ctrl:
        ag_err = ag_drv_fpm_bb_forced_ctrl_set(parm[1].value.unumber);
        break;
    case cli_fpm_bb_forced_addr:
        ag_err = ag_drv_fpm_bb_forced_addr_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_fpm_bb_forced_data:
        ag_err = ag_drv_fpm_bb_forced_data_set(parm[1].value.unumber);
        break;
    case cli_fpm_bb_dbg_cfg:
        ag_err = ag_drv_fpm_bb_dbg_cfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_fpm_bb_misc:
    {
        fpm_bb_misc misc = { .old_task_num = parm[1].value.unumber, .alc_fre_arb_rr = parm[2].value.unumber, .alc_fst_ack = parm[3].value.unumber, .pool_0_size = parm[4].value.unumber, .pool_1_size = parm[5].value.unumber, .poolx_en = parm[6].value.unumber};
        ag_err = ag_drv_fpm_bb_misc_set(&misc);
        break;
    }
    case cli_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl:
    {
        fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl fpm_bb_block_fpm_bb_clk_gate_cntrl = { .bypass_clk_gate = parm[1].value.unumber, .timer_val = parm[2].value.unumber, .keep_alive_en = parm[3].value.unumber, .keep_alive_intrvl = parm[4].value.unumber, .keep_alive_cyc = parm[5].value.unumber};
        ag_err = ag_drv_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl_set(&fpm_bb_block_fpm_bb_clk_gate_cntrl);
        break;
    }
    case cli_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute:
        ag_err = ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute_set(parm[1].value.unumber);
        break;
    case cli_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl:
        ag_err = ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    default:
        ag_err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return ag_err;
}

int bcm_fpm_bb_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t ag_err;

    switch (parm[0].value.unumber)
    {
    case cli_fpm_bb_force:
    {
        bdmf_boolean force;
        ag_err = ag_drv_fpm_bb_force_get(&force);
        bdmf_session_print(session, "force = %u = 0x%x\n", force, force);
        break;
    }
    case cli_fpm_bb_forced_ctrl:
    {
        uint16_t ctrl;
        ag_err = ag_drv_fpm_bb_forced_ctrl_get(&ctrl);
        bdmf_session_print(session, "ctrl = %u = 0x%x\n", ctrl, ctrl);
        break;
    }
    case cli_fpm_bb_forced_addr:
    {
        uint16_t ta_addr;
        uint16_t dest_addr;
        ag_err = ag_drv_fpm_bb_forced_addr_get(&ta_addr, &dest_addr);
        bdmf_session_print(session, "ta_addr = %u = 0x%x\n", ta_addr, ta_addr);
        bdmf_session_print(session, "dest_addr = %u = 0x%x\n", dest_addr, dest_addr);
        break;
    }
    case cli_fpm_bb_forced_data:
    {
        uint32_t data;
        ag_err = ag_drv_fpm_bb_forced_data_get(&data);
        bdmf_session_print(session, "data = %u = 0x%x\n", data, data);
        break;
    }
    case cli_fpm_bb_dbg_cfg:
    {
        uint8_t rxfifo_sw_addr;
        uint8_t txfifo_sw_addr;
        bdmf_boolean rxfifo_sw_rst;
        bdmf_boolean txfifo_sw_rst;
        ag_err = ag_drv_fpm_bb_dbg_cfg_get(&rxfifo_sw_addr, &txfifo_sw_addr, &rxfifo_sw_rst, &txfifo_sw_rst);
        bdmf_session_print(session, "rxfifo_sw_addr = %u = 0x%x\n", rxfifo_sw_addr, rxfifo_sw_addr);
        bdmf_session_print(session, "txfifo_sw_addr = %u = 0x%x\n", txfifo_sw_addr, txfifo_sw_addr);
        bdmf_session_print(session, "rxfifo_sw_rst = %u = 0x%x\n", rxfifo_sw_rst, rxfifo_sw_rst);
        bdmf_session_print(session, "txfifo_sw_rst = %u = 0x%x\n", txfifo_sw_rst, txfifo_sw_rst);
        break;
    }
    case cli_fpm_bb_dbg_rxfifo_sts:
    {
        fpm_bb_dbg_rxfifo_sts dbg_rxfifo_sts;
        ag_err = ag_drv_fpm_bb_dbg_rxfifo_sts_get(&dbg_rxfifo_sts);
        bdmf_session_print(session, "fifo_empty = %u = 0x%x\n", dbg_rxfifo_sts.fifo_empty, dbg_rxfifo_sts.fifo_empty);
        bdmf_session_print(session, "fifo_full = %u = 0x%x\n", dbg_rxfifo_sts.fifo_full, dbg_rxfifo_sts.fifo_full);
        bdmf_session_print(session, "fifo_used_words = %u = 0x%x\n", dbg_rxfifo_sts.fifo_used_words, dbg_rxfifo_sts.fifo_used_words);
        bdmf_session_print(session, "fifo_rd_cntr = %u = 0x%x\n", dbg_rxfifo_sts.fifo_rd_cntr, dbg_rxfifo_sts.fifo_rd_cntr);
        bdmf_session_print(session, "fifo_wr_cntr = %u = 0x%x\n", dbg_rxfifo_sts.fifo_wr_cntr, dbg_rxfifo_sts.fifo_wr_cntr);
        break;
    }
    case cli_fpm_bb_dbg_txfifo_sts:
    {
        fpm_bb_dbg_txfifo_sts dbg_txfifo_sts;
        ag_err = ag_drv_fpm_bb_dbg_txfifo_sts_get(&dbg_txfifo_sts);
        bdmf_session_print(session, "fifo_empty = %u = 0x%x\n", dbg_txfifo_sts.fifo_empty, dbg_txfifo_sts.fifo_empty);
        bdmf_session_print(session, "fifo_full = %u = 0x%x\n", dbg_txfifo_sts.fifo_full, dbg_txfifo_sts.fifo_full);
        bdmf_session_print(session, "fifo_used_words = %u = 0x%x\n", dbg_txfifo_sts.fifo_used_words, dbg_txfifo_sts.fifo_used_words);
        bdmf_session_print(session, "fifo_rd_cntr = %u = 0x%x\n", dbg_txfifo_sts.fifo_rd_cntr, dbg_txfifo_sts.fifo_rd_cntr);
        bdmf_session_print(session, "fifo_wr_cntr = %u = 0x%x\n", dbg_txfifo_sts.fifo_wr_cntr, dbg_txfifo_sts.fifo_wr_cntr);
        break;
    }
    case cli_fpm_bb_dbg_rxfifo_data1:
    {
        uint32_t data;
        ag_err = ag_drv_fpm_bb_dbg_rxfifo_data1_get(&data);
        bdmf_session_print(session, "data = %u = 0x%x\n", data, data);
        break;
    }
    case cli_fpm_bb_dbg_rxfifo_data2:
    {
        uint32_t data;
        ag_err = ag_drv_fpm_bb_dbg_rxfifo_data2_get(&data);
        bdmf_session_print(session, "data = %u = 0x%x\n", data, data);
        break;
    }
    case cli_fpm_bb_dbg_txfifo_data1:
    {
        uint32_t data;
        ag_err = ag_drv_fpm_bb_dbg_txfifo_data1_get(&data);
        bdmf_session_print(session, "data = %u = 0x%x\n", data, data);
        break;
    }
    case cli_fpm_bb_dbg_txfifo_data2:
    {
        uint32_t data;
        ag_err = ag_drv_fpm_bb_dbg_txfifo_data2_get(&data);
        bdmf_session_print(session, "data = %u = 0x%x\n", data, data);
        break;
    }
    case cli_fpm_bb_dbg_txfifo_data3:
    {
        uint32_t data;
        ag_err = ag_drv_fpm_bb_dbg_txfifo_data3_get(&data);
        bdmf_session_print(session, "data = %u = 0x%x\n", data, data);
        break;
    }
    case cli_fpm_bb_misc:
    {
        fpm_bb_misc misc;
        ag_err = ag_drv_fpm_bb_misc_get(&misc);
        bdmf_session_print(session, "old_task_num = %u = 0x%x\n", misc.old_task_num, misc.old_task_num);
        bdmf_session_print(session, "alc_fre_arb_rr = %u = 0x%x\n", misc.alc_fre_arb_rr, misc.alc_fre_arb_rr);
        bdmf_session_print(session, "alc_fst_ack = %u = 0x%x\n", misc.alc_fst_ack, misc.alc_fst_ack);
        bdmf_session_print(session, "pool_0_size = %u = 0x%x\n", misc.pool_0_size, misc.pool_0_size);
        bdmf_session_print(session, "pool_1_size = %u = 0x%x\n", misc.pool_1_size, misc.pool_1_size);
        bdmf_session_print(session, "poolx_en = %u = 0x%x\n", misc.poolx_en, misc.poolx_en);
        break;
    }
    case cli_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl:
    {
        fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl fpm_bb_block_fpm_bb_clk_gate_cntrl;
        ag_err = ag_drv_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl_get(&fpm_bb_block_fpm_bb_clk_gate_cntrl);
        bdmf_session_print(session, "bypass_clk_gate = %u = 0x%x\n", fpm_bb_block_fpm_bb_clk_gate_cntrl.bypass_clk_gate, fpm_bb_block_fpm_bb_clk_gate_cntrl.bypass_clk_gate);
        bdmf_session_print(session, "timer_val = %u = 0x%x\n", fpm_bb_block_fpm_bb_clk_gate_cntrl.timer_val, fpm_bb_block_fpm_bb_clk_gate_cntrl.timer_val);
        bdmf_session_print(session, "keep_alive_en = %u = 0x%x\n", fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_en, fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_en);
        bdmf_session_print(session, "keep_alive_intrvl = %u = 0x%x\n", fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_intrvl, fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_intrvl);
        bdmf_session_print(session, "keep_alive_cyc = %u = 0x%x\n", fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_cyc, fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_cyc);
        break;
    }
    case cli_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute:
    {
        uint32_t route;
        ag_err = ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute_get(&route);
        bdmf_session_print(session, "route = %u = 0x%x\n", route, route);
        break;
    }
    case cli_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl:
    {
        uint16_t dest;
        bdmf_boolean en;
        ag_err = ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl_get(&dest, &en);
        bdmf_session_print(session, "dest = %u = 0x%x\n", dest, dest);
        bdmf_session_print(session, "en = %u = 0x%x\n", en, en);
        break;
    }
    default:
        ag_err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return ag_err;
}

#ifdef HAL_DRV_TEST_ENABLE
static int ag_drv_fpm_bb_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t ag_err = BDMF_ERR_OK;
    uint32_t test_success_cnt = 0;
    uint32_t test_failure_cnt = 0;

    {
        bdmf_boolean force = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_fpm_bb_force_set( %u)\n",
            force);
        ag_err = ag_drv_fpm_bb_force_set(force);
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_force_get(&force);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_force_get( %u)\n",
                force);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (force != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t ctrl = gtmv(m, 12);
        bdmf_session_print(session, "ag_drv_fpm_bb_forced_ctrl_set( %u)\n",
            ctrl);
        ag_err = ag_drv_fpm_bb_forced_ctrl_set(ctrl);
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_forced_ctrl_get(&ctrl);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_forced_ctrl_get( %u)\n",
                ctrl);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ctrl != gtmv(m, 12))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t ta_addr = gtmv(m, 16);
        uint16_t dest_addr = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_fpm_bb_forced_addr_set( %u %u)\n",
            ta_addr, dest_addr);
        ag_err = ag_drv_fpm_bb_forced_addr_set(ta_addr, dest_addr);
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_forced_addr_get(&ta_addr, &dest_addr);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_forced_addr_get( %u %u)\n",
                ta_addr, dest_addr);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ta_addr != gtmv(m, 16) || dest_addr != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t data = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_fpm_bb_forced_data_set( %u)\n",
            data);
        ag_err = ag_drv_fpm_bb_forced_data_set(data);
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_forced_data_get(&data);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_forced_data_get( %u)\n",
                data);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (data != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t rxfifo_sw_addr = gtmv(m, 4);
        uint8_t txfifo_sw_addr = gtmv(m, 4);
        bdmf_boolean rxfifo_sw_rst = gtmv(m, 1);
        bdmf_boolean txfifo_sw_rst = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_fpm_bb_dbg_cfg_set( %u %u %u %u)\n",
            rxfifo_sw_addr, txfifo_sw_addr, rxfifo_sw_rst, txfifo_sw_rst);
        ag_err = ag_drv_fpm_bb_dbg_cfg_set(rxfifo_sw_addr, txfifo_sw_addr, rxfifo_sw_rst, txfifo_sw_rst);
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_dbg_cfg_get(&rxfifo_sw_addr, &txfifo_sw_addr, &rxfifo_sw_rst, &txfifo_sw_rst);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_dbg_cfg_get( %u %u %u %u)\n",
                rxfifo_sw_addr, txfifo_sw_addr, rxfifo_sw_rst, txfifo_sw_rst);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (rxfifo_sw_addr != gtmv(m, 4) || txfifo_sw_addr != gtmv(m, 4) || rxfifo_sw_rst != gtmv(m, 1) || txfifo_sw_rst != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        fpm_bb_dbg_rxfifo_sts dbg_rxfifo_sts = {.fifo_empty = gtmv(m, 1), .fifo_full = gtmv(m, 1), .fifo_used_words = gtmv(m, 5), .fifo_rd_cntr = gtmv(m, 5), .fifo_wr_cntr = gtmv(m, 5)};
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_dbg_rxfifo_sts_get(&dbg_rxfifo_sts);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_dbg_rxfifo_sts_get( %u %u %u %u %u)\n",
                dbg_rxfifo_sts.fifo_empty, dbg_rxfifo_sts.fifo_full, dbg_rxfifo_sts.fifo_used_words, dbg_rxfifo_sts.fifo_rd_cntr, 
                dbg_rxfifo_sts.fifo_wr_cntr);
        }
    }

    {
        fpm_bb_dbg_txfifo_sts dbg_txfifo_sts = {.fifo_empty = gtmv(m, 1), .fifo_full = gtmv(m, 1), .fifo_used_words = gtmv(m, 5), .fifo_rd_cntr = gtmv(m, 5), .fifo_wr_cntr = gtmv(m, 5)};
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_dbg_txfifo_sts_get(&dbg_txfifo_sts);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_dbg_txfifo_sts_get( %u %u %u %u %u)\n",
                dbg_txfifo_sts.fifo_empty, dbg_txfifo_sts.fifo_full, dbg_txfifo_sts.fifo_used_words, dbg_txfifo_sts.fifo_rd_cntr, 
                dbg_txfifo_sts.fifo_wr_cntr);
        }
    }

    {
        uint32_t data = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_dbg_rxfifo_data1_get(&data);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_dbg_rxfifo_data1_get( %u)\n",
                data);
        }
    }

    {
        uint32_t data = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_dbg_rxfifo_data2_get(&data);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_dbg_rxfifo_data2_get( %u)\n",
                data);
        }
    }

    {
        uint32_t data = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_dbg_txfifo_data1_get(&data);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_dbg_txfifo_data1_get( %u)\n",
                data);
        }
    }

    {
        uint32_t data = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_dbg_txfifo_data2_get(&data);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_dbg_txfifo_data2_get( %u)\n",
                data);
        }
    }

    {
        uint32_t data = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_dbg_txfifo_data3_get(&data);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_dbg_txfifo_data3_get( %u)\n",
                data);
        }
    }

    {
        fpm_bb_misc misc = {.old_task_num = gtmv(m, 1), .alc_fre_arb_rr = gtmv(m, 1), .alc_fst_ack = gtmv(m, 1), .pool_0_size = gtmv(m, 2), .pool_1_size = gtmv(m, 2), .poolx_en = gtmv(m, 4)};
        bdmf_session_print(session, "ag_drv_fpm_bb_misc_set( %u %u %u %u %u %u)\n",
            misc.old_task_num, misc.alc_fre_arb_rr, misc.alc_fst_ack, misc.pool_0_size, 
            misc.pool_1_size, misc.poolx_en);
        ag_err = ag_drv_fpm_bb_misc_set(&misc);
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_misc_get(&misc);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_misc_get( %u %u %u %u %u %u)\n",
                misc.old_task_num, misc.alc_fre_arb_rr, misc.alc_fst_ack, misc.pool_0_size, 
                misc.pool_1_size, misc.poolx_en);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (misc.old_task_num != gtmv(m, 1) || misc.alc_fre_arb_rr != gtmv(m, 1) || misc.alc_fst_ack != gtmv(m, 1) || misc.pool_0_size != gtmv(m, 2) || misc.pool_1_size != gtmv(m, 2) || misc.poolx_en != gtmv(m, 4))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl fpm_bb_block_fpm_bb_clk_gate_cntrl = {.bypass_clk_gate = gtmv(m, 1), .timer_val = gtmv(m, 8), .keep_alive_en = gtmv(m, 1), .keep_alive_intrvl = gtmv(m, 3), .keep_alive_cyc = gtmv(m, 8)};
        bdmf_session_print(session, "ag_drv_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl_set( %u %u %u %u %u)\n",
            fpm_bb_block_fpm_bb_clk_gate_cntrl.bypass_clk_gate, fpm_bb_block_fpm_bb_clk_gate_cntrl.timer_val, fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_en, fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_intrvl, 
            fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_cyc);
        ag_err = ag_drv_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl_set(&fpm_bb_block_fpm_bb_clk_gate_cntrl);
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl_get(&fpm_bb_block_fpm_bb_clk_gate_cntrl);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl_get( %u %u %u %u %u)\n",
                fpm_bb_block_fpm_bb_clk_gate_cntrl.bypass_clk_gate, fpm_bb_block_fpm_bb_clk_gate_cntrl.timer_val, fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_en, fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_intrvl, 
                fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_cyc);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (fpm_bb_block_fpm_bb_clk_gate_cntrl.bypass_clk_gate != gtmv(m, 1) || fpm_bb_block_fpm_bb_clk_gate_cntrl.timer_val != gtmv(m, 8) || fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_en != gtmv(m, 1) || fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_intrvl != gtmv(m, 3) || fpm_bb_block_fpm_bb_clk_gate_cntrl.keep_alive_cyc != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t route = gtmv(m, 25);
        bdmf_session_print(session, "ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute_set( %u)\n",
            route);
        ag_err = ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute_set(route);
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute_get(&route);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute_get( %u)\n",
                route);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (route != gtmv(m, 25))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t dest = gtmv(m, 9);
        bdmf_boolean en = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl_set( %u %u)\n",
            dest, en);
        ag_err = ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl_set(dest, en);
        if (!ag_err)
            ag_err = ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl_get(&dest, &en);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl_get( %u %u)\n",
                dest, en);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (dest != gtmv(m, 9) || en != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    bdmf_session_print(session, "successes=%u failures=%u\n", test_success_cnt, test_failure_cnt);

    return ag_err;
}
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
static int ag_drv_fpm_bb_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
    uint32_t i;
    uint32_t j;
    uint32_t index1_start = 0;
    uint32_t index1_stop;
    uint32_t index2_start = 0;
    uint32_t index2_stop;
    bdmfmon_cmd_parm_t *cliparm;
    const ru_reg_rec *reg;
    const ru_block_rec *blk;
    const char *enum_string = bdmfmon_enum_parm_stringval(session, &parm[0]);

    if(!enum_string)
        return BDMF_ERR_INTERNAL;

    switch (parm[0].value.unumber)
    {
    case bdmf_address_force: reg = &RU_REG(FPM_BB, FORCE); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_forced_ctrl: reg = &RU_REG(FPM_BB, FORCED_CTRL); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_forced_addr: reg = &RU_REG(FPM_BB, FORCED_ADDR); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_forced_data: reg = &RU_REG(FPM_BB, FORCED_DATA); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_dbg_cfg: reg = &RU_REG(FPM_BB, DBG_CFG); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_dbg_rxfifo_sts: reg = &RU_REG(FPM_BB, DBG_RXFIFO_STS); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_dbg_txfifo_sts: reg = &RU_REG(FPM_BB, DBG_TXFIFO_STS); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_dbg_rxfifo_data1: reg = &RU_REG(FPM_BB, DBG_RXFIFO_DATA1); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_dbg_rxfifo_data2: reg = &RU_REG(FPM_BB, DBG_RXFIFO_DATA2); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_dbg_txfifo_data1: reg = &RU_REG(FPM_BB, DBG_TXFIFO_DATA1); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_dbg_txfifo_data2: reg = &RU_REG(FPM_BB, DBG_TXFIFO_DATA2); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_dbg_txfifo_data3: reg = &RU_REG(FPM_BB, DBG_TXFIFO_DATA3); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_misc: reg = &RU_REG(FPM_BB, MISC); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_fpm_bb_block_fpm_bb_clk_gate_cntrl: reg = &RU_REG(FPM_BB, FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_fpm_bb_block_fpm_bb_bbovrdroute: reg = &RU_REG(FPM_BB, FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE); blk = &RU_BLK(FPM_BB); break;
    case bdmf_address_fpm_bb_block_fpm_bb_bbovrdctrl: reg = &RU_REG(FPM_BB, FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL); blk = &RU_BLK(FPM_BB); break;
    default :
        return BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    if ((cliparm = bdmfmon_cmd_find(session, "index1")))
    {
        index1_start = cliparm->value.unumber;
        index1_stop = index1_start + 1;
    }
    else
        index1_stop = blk->addr_count[chip_rev_idx];
    if ((cliparm = bdmfmon_cmd_find(session, "index2")))
    {
        index2_start = cliparm->value.unumber;
        index2_stop = index2_start + 1;
    }
    else
        index2_stop = reg->ram_count;
    if (index1_stop > blk->addr_count[chip_rev_idx])
    {
        bdmf_session_print(session, "index1 (%u) is out of range (%u).\n", index1_stop, blk->addr_count[chip_rev_idx]);
        return BDMF_ERR_RANGE;
    }
    if (index2_stop > (reg->ram_count))
    {
        bdmf_session_print(session, "index2 (%u) is out of range (%u).\n", index2_stop, reg->ram_count);
        return BDMF_ERR_RANGE;
    }
    if (reg->ram_count)
        for (i = index1_start; i < index1_stop; i++)
        {
            bdmf_session_print(session, "index1 = %u\n", i);
            for (j = index2_start; j < index2_stop; j++)
                bdmf_session_print(session, TAB "(%5u) 0x%08X\n", j, ((blk->addr[chip_rev_idx][i] + reg->addr[chip_rev_idx]) + j));
        }
    else
        for (i = index1_start; i < index1_stop; i++)
            bdmf_session_print(session, "(%3u) 0x%08X\n", i, blk->addr[chip_rev_idx][i]+reg->addr[chip_rev_idx]);
    return 0;
}
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

bdmfmon_handle_t ag_drv_fpm_bb_cli_init(bdmfmon_handle_t root_dir)
{
    bdmfmon_handle_t dir;

    dir = bdmfmon_dir_add(root_dir, "fpm_bb", "fpm_bb", NULL);
    BUG_ON(dir == NULL);

    {
        static bdmfmon_cmd_parm_t set_force[] = {
            BDMFMON_MAKE_PARM("force", "force", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_forced_ctrl[] = {
            BDMFMON_MAKE_PARM("ctrl", "ctrl", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_forced_addr[] = {
            BDMFMON_MAKE_PARM("ta_addr", "ta_addr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("dest_addr", "dest_addr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_forced_data[] = {
            BDMFMON_MAKE_PARM("data", "data", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_dbg_cfg[] = {
            BDMFMON_MAKE_PARM("rxfifo_sw_addr", "rxfifo_sw_addr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("txfifo_sw_addr", "txfifo_sw_addr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rxfifo_sw_rst", "rxfifo_sw_rst", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("txfifo_sw_rst", "txfifo_sw_rst", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_misc[] = {
            BDMFMON_MAKE_PARM("old_task_num", "old_task_num", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("alc_fre_arb_rr", "alc_fre_arb_rr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("alc_fst_ack", "alc_fst_ack", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pool_0_size", "pool_0_size", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pool_1_size", "pool_1_size", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("poolx_en", "poolx_en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_fpm_bb_block_fpm_bb_clk_gate_cntrl[] = {
            BDMFMON_MAKE_PARM("bypass_clk_gate", "bypass_clk_gate", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("timer_val", "timer_val", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("keep_alive_en", "keep_alive_en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("keep_alive_intrvl", "keep_alive_intrvl", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("keep_alive_cyc", "keep_alive_cyc", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_fpm_bb_block_fpm_bb_bbovrdroute[] = {
            BDMFMON_MAKE_PARM("route", "route", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_fpm_bb_block_fpm_bb_bbovrdctrl[] = {
            BDMFMON_MAKE_PARM("dest", "dest", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[17];
        uint32_t selector_idx = 0;
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "force", .val = cli_fpm_bb_force, .parms = set_force };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "forced_ctrl", .val = cli_fpm_bb_forced_ctrl, .parms = set_forced_ctrl };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "forced_addr", .val = cli_fpm_bb_forced_addr, .parms = set_forced_addr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "forced_data", .val = cli_fpm_bb_forced_data, .parms = set_forced_data };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "dbg_cfg", .val = cli_fpm_bb_dbg_cfg, .parms = set_dbg_cfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "misc", .val = cli_fpm_bb_misc, .parms = set_misc };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "fpm_bb_block_fpm_bb_clk_gate_cntrl", .val = cli_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl, .parms = set_fpm_bb_block_fpm_bb_clk_gate_cntrl };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "fpm_bb_block_fpm_bb_bbovrdroute", .val = cli_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute, .parms = set_fpm_bb_block_fpm_bb_bbovrdroute };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "fpm_bb_block_fpm_bb_bbovrdctrl", .val = cli_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl, .parms = set_fpm_bb_block_fpm_bb_bbovrdctrl };
        selector_table[selector_idx] = (bdmfmon_enum_val_t) BDMFMON_ENUM_LAST;
        BDMFMON_MAKE_CMD(dir, "set", "set", ag_drv_fpm_bb_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t get_default[] = {
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[17];
        uint32_t selector_idx = 0;
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "force", .val = cli_fpm_bb_force, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "forced_ctrl", .val = cli_fpm_bb_forced_ctrl, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "forced_addr", .val = cli_fpm_bb_forced_addr, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "forced_data", .val = cli_fpm_bb_forced_data, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "dbg_cfg", .val = cli_fpm_bb_dbg_cfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "dbg_rxfifo_sts", .val = cli_fpm_bb_dbg_rxfifo_sts, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "dbg_txfifo_sts", .val = cli_fpm_bb_dbg_txfifo_sts, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "dbg_rxfifo_data1", .val = cli_fpm_bb_dbg_rxfifo_data1, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "dbg_rxfifo_data2", .val = cli_fpm_bb_dbg_rxfifo_data2, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "dbg_txfifo_data1", .val = cli_fpm_bb_dbg_txfifo_data1, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "dbg_txfifo_data2", .val = cli_fpm_bb_dbg_txfifo_data2, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "dbg_txfifo_data3", .val = cli_fpm_bb_dbg_txfifo_data3, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "misc", .val = cli_fpm_bb_misc, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "fpm_bb_block_fpm_bb_clk_gate_cntrl", .val = cli_fpm_bb_fpm_bb_block_fpm_bb_clk_gate_cntrl, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "fpm_bb_block_fpm_bb_bbovrdroute", .val = cli_fpm_bb_fpm_bb_block_fpm_bb_bbovrdroute, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "fpm_bb_block_fpm_bb_bbovrdctrl", .val = cli_fpm_bb_fpm_bb_block_fpm_bb_bbovrdctrl, .parms = get_default };
        selector_table[selector_idx] = (bdmfmon_enum_val_t) BDMFMON_ENUM_LAST;
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_fpm_bb_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
#ifdef HAL_DRV_TEST_ENABLE
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name = "low", .val = ag_drv_cli_test_method_low },
            { .name = "mid", .val = ag_drv_cli_test_method_mid },
            { .name = "high", .val = ag_drv_cli_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_PARM(dir, "test", "test", ag_drv_fpm_bb_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name = "FORCE", .val = bdmf_address_force },
            { .name = "FORCED_CTRL", .val = bdmf_address_forced_ctrl },
            { .name = "FORCED_ADDR", .val = bdmf_address_forced_addr },
            { .name = "FORCED_DATA", .val = bdmf_address_forced_data },
            { .name = "DBG_CFG", .val = bdmf_address_dbg_cfg },
            { .name = "DBG_RXFIFO_STS", .val = bdmf_address_dbg_rxfifo_sts },
            { .name = "DBG_TXFIFO_STS", .val = bdmf_address_dbg_txfifo_sts },
            { .name = "DBG_RXFIFO_DATA1", .val = bdmf_address_dbg_rxfifo_data1 },
            { .name = "DBG_RXFIFO_DATA2", .val = bdmf_address_dbg_rxfifo_data2 },
            { .name = "DBG_TXFIFO_DATA1", .val = bdmf_address_dbg_txfifo_data1 },
            { .name = "DBG_TXFIFO_DATA2", .val = bdmf_address_dbg_txfifo_data2 },
            { .name = "DBG_TXFIFO_DATA3", .val = bdmf_address_dbg_txfifo_data3 },
            { .name = "MISC", .val = bdmf_address_misc },
            { .name = "FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL", .val = bdmf_address_fpm_bb_block_fpm_bb_clk_gate_cntrl },
            { .name = "FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE", .val = bdmf_address_fpm_bb_block_fpm_bb_bbovrdroute },
            { .name = "FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL", .val = bdmf_address_fpm_bb_block_fpm_bb_bbovrdctrl },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_PARM(dir, "address", "address", bcm_fpm_bb_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

    return dir;
}
#endif /* #ifdef USE_BDMF_SHELL */
