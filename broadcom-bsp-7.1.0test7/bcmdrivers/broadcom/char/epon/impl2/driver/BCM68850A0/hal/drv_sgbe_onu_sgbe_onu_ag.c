/*
   Copyright (c) 2026 Broadcom Corporation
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

#include "drivers_xxv_onu_ag.h"
#include "drv_sgbe_onu_sgbe_onu_ag.h"
bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_spare_set(uint32_t cfg_sgbe_top_spare_regs)
{
    uint32_t reg_sgbe_onu_spare=0;

#ifdef VALIDATE_PARMS
#endif

    reg_sgbe_onu_spare = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_SPARE, CFG_SGBE_TOP_SPARE_REGS, reg_sgbe_onu_spare, cfg_sgbe_top_spare_regs);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_SPARE, reg_sgbe_onu_spare);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_spare_get(uint32_t *cfg_sgbe_top_spare_regs)
{
    uint32_t reg_sgbe_onu_spare=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_top_spare_regs)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_SPARE, reg_sgbe_onu_spare);

    *cfg_sgbe_top_spare_regs = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_SPARE, CFG_SGBE_TOP_SPARE_REGS, reg_sgbe_onu_spare);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_sub_rstn_set(bdmf_boolean cfg_sgbe_switch_regs_rstn)
{
    uint32_t reg_sgbe_onu_sub_rstn=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_switch_regs_rstn >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_sub_rstn = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_SUB_RSTN, CFG_SGBE_SWITCH_REGS_RSTN, reg_sgbe_onu_sub_rstn, cfg_sgbe_switch_regs_rstn);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_SUB_RSTN, reg_sgbe_onu_sub_rstn);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_sub_rstn_get(bdmf_boolean *cfg_sgbe_switch_regs_rstn)
{
    uint32_t reg_sgbe_onu_sub_rstn=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_switch_regs_rstn)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_SUB_RSTN, reg_sgbe_onu_sub_rstn);

    *cfg_sgbe_switch_regs_rstn = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_SUB_RSTN, CFG_SGBE_SWITCH_REGS_RSTN, reg_sgbe_onu_sub_rstn);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_sw_int_en_set(bdmf_boolean cfg_sgbe_top_sw_int)
{
    uint32_t reg_sgbe_onu_sw_int_en=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_top_sw_int >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_sw_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_SW_INT_EN, CFG_SGBE_TOP_SW_INT, reg_sgbe_onu_sw_int_en, cfg_sgbe_top_sw_int);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_SW_INT_EN, reg_sgbe_onu_sw_int_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_sw_int_en_get(bdmf_boolean *cfg_sgbe_top_sw_int)
{
    uint32_t reg_sgbe_onu_sw_int_en=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_top_sw_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_SW_INT_EN, reg_sgbe_onu_sw_int_en);

    *cfg_sgbe_top_sw_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_SW_INT_EN, CFG_SGBE_TOP_SW_INT, reg_sgbe_onu_sw_int_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_int_set(bdmf_boolean sgbe_switch_int, bdmf_boolean sgbe_top_ack_timeout_int, bdmf_boolean sgbe_top_regs_err_int, bdmf_boolean sgbe_top_sw_int)
{
    uint32_t reg_sgbe_onu_int=0;

#ifdef VALIDATE_PARMS
    if((sgbe_switch_int >= _1BITS_MAX_VAL_) ||
       (sgbe_top_ack_timeout_int >= _1BITS_MAX_VAL_) ||
       (sgbe_top_regs_err_int >= _1BITS_MAX_VAL_) ||
       (sgbe_top_sw_int >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_INT, SGBE_SWITCH_INT, reg_sgbe_onu_int, sgbe_switch_int);
    reg_sgbe_onu_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_INT, SGBE_TOP_ACK_TIMEOUT_INT, reg_sgbe_onu_int, sgbe_top_ack_timeout_int);
    reg_sgbe_onu_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_INT, SGBE_TOP_REGS_ERR_INT, reg_sgbe_onu_int, sgbe_top_regs_err_int);
    reg_sgbe_onu_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_INT, SGBE_TOP_SW_INT, reg_sgbe_onu_int, sgbe_top_sw_int);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_INT, reg_sgbe_onu_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_int_get(bdmf_boolean *sgbe_switch_int, bdmf_boolean *sgbe_top_ack_timeout_int, bdmf_boolean *sgbe_top_regs_err_int, bdmf_boolean *sgbe_top_sw_int)
{
    uint32_t reg_sgbe_onu_int=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_switch_int || !sgbe_top_ack_timeout_int || !sgbe_top_regs_err_int || !sgbe_top_sw_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_INT, reg_sgbe_onu_int);

    *sgbe_switch_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_INT, SGBE_SWITCH_INT, reg_sgbe_onu_int);
    *sgbe_top_ack_timeout_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_INT, SGBE_TOP_ACK_TIMEOUT_INT, reg_sgbe_onu_int);
    *sgbe_top_regs_err_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_INT, SGBE_TOP_REGS_ERR_INT, reg_sgbe_onu_int);
    *sgbe_top_sw_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_INT, SGBE_TOP_SW_INT, reg_sgbe_onu_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_int_en_set(bdmf_boolean sgbe_switch_int_en, bdmf_boolean sgbe_top_ack_timeout_int_en, bdmf_boolean sgbe_top_regs_err_int_en, bdmf_boolean sgbe_top_sw_int_en)
{
    uint32_t reg_sgbe_onu_int_en=0;

#ifdef VALIDATE_PARMS
    if((sgbe_switch_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_top_ack_timeout_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_top_regs_err_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_top_sw_int_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_INT_EN, SGBE_SWITCH_INT_EN, reg_sgbe_onu_int_en, sgbe_switch_int_en);
    reg_sgbe_onu_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_INT_EN, SGBE_TOP_ACK_TIMEOUT_INT_EN, reg_sgbe_onu_int_en, sgbe_top_ack_timeout_int_en);
    reg_sgbe_onu_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_INT_EN, SGBE_TOP_REGS_ERR_INT_EN, reg_sgbe_onu_int_en, sgbe_top_regs_err_int_en);
    reg_sgbe_onu_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_INT_EN, SGBE_TOP_SW_INT_EN, reg_sgbe_onu_int_en, sgbe_top_sw_int_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_INT_EN, reg_sgbe_onu_int_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_int_en_get(bdmf_boolean *sgbe_switch_int_en, bdmf_boolean *sgbe_top_ack_timeout_int_en, bdmf_boolean *sgbe_top_regs_err_int_en, bdmf_boolean *sgbe_top_sw_int_en)
{
    uint32_t reg_sgbe_onu_int_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_switch_int_en || !sgbe_top_ack_timeout_int_en || !sgbe_top_regs_err_int_en || !sgbe_top_sw_int_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_INT_EN, reg_sgbe_onu_int_en);

    *sgbe_switch_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_INT_EN, SGBE_SWITCH_INT_EN, reg_sgbe_onu_int_en);
    *sgbe_top_ack_timeout_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_INT_EN, SGBE_TOP_ACK_TIMEOUT_INT_EN, reg_sgbe_onu_int_en);
    *sgbe_top_regs_err_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_INT_EN, SGBE_TOP_REGS_ERR_INT_EN, reg_sgbe_onu_int_en);
    *sgbe_top_sw_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_INT_EN, SGBE_TOP_SW_INT_EN, reg_sgbe_onu_int_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_set(const sgbe_onu_sgbe_onu_gbox_epon_int *sgbe_onu_gbox_epon_int)
{
    uint32_t reg_sgbe_onu_gbox_epon_int=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_gbox_epon_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ca_tx_fifo_ptr_col_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ca_rx1_fifo_overflow_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ca_rx0_fifo_overflow_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int->sgbe_gbox_epon_av1_tx_fifo_ptr_col_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int->sgbe_gbox_epon_av1_rx_fifo_overflow_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int->sgbe_gbox_epon_av0_tx_fifo_ptr_col_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int->sgbe_gbox_epon_av0_rx_fifo_overflow_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_gbox_epon_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_epon_int, sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ca_tx_fifo_ptr_col_int);
    reg_sgbe_onu_gbox_epon_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT, reg_sgbe_onu_gbox_epon_int, sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ca_rx1_fifo_overflow_int);
    reg_sgbe_onu_gbox_epon_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT, reg_sgbe_onu_gbox_epon_int, sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ca_rx0_fifo_overflow_int);
    reg_sgbe_onu_gbox_epon_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_epon_int, sgbe_onu_gbox_epon_int->sgbe_gbox_epon_av1_tx_fifo_ptr_col_int);
    reg_sgbe_onu_gbox_epon_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT, reg_sgbe_onu_gbox_epon_int, sgbe_onu_gbox_epon_int->sgbe_gbox_epon_av1_rx_fifo_overflow_int);
    reg_sgbe_onu_gbox_epon_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_epon_int, sgbe_onu_gbox_epon_int->sgbe_gbox_epon_av0_tx_fifo_ptr_col_int);
    reg_sgbe_onu_gbox_epon_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT, reg_sgbe_onu_gbox_epon_int, sgbe_onu_gbox_epon_int->sgbe_gbox_epon_av0_rx_fifo_overflow_int);
    reg_sgbe_onu_gbox_epon_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_epon_int, sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int);
    reg_sgbe_onu_gbox_epon_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_epon_int, sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int);
    reg_sgbe_onu_gbox_epon_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_epon_int, sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int);
    reg_sgbe_onu_gbox_epon_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_epon_int, sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, reg_sgbe_onu_gbox_epon_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_get(sgbe_onu_sgbe_onu_gbox_epon_int *sgbe_onu_gbox_epon_int)
{
    uint32_t reg_sgbe_onu_gbox_epon_int=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_gbox_epon_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, reg_sgbe_onu_gbox_epon_int);

    sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ca_tx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_epon_int);
    sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ca_rx1_fifo_overflow_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT, reg_sgbe_onu_gbox_epon_int);
    sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ca_rx0_fifo_overflow_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT, reg_sgbe_onu_gbox_epon_int);
    sgbe_onu_gbox_epon_int->sgbe_gbox_epon_av1_tx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_epon_int);
    sgbe_onu_gbox_epon_int->sgbe_gbox_epon_av1_rx_fifo_overflow_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT, reg_sgbe_onu_gbox_epon_int);
    sgbe_onu_gbox_epon_int->sgbe_gbox_epon_av0_tx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_epon_int);
    sgbe_onu_gbox_epon_int->sgbe_gbox_epon_av0_rx_fifo_overflow_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT, reg_sgbe_onu_gbox_epon_int);
    sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_epon_int);
    sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_epon_int);
    sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_epon_int);
    sgbe_onu_gbox_epon_int->sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT, SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_epon_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_en_set(const sgbe_onu_sgbe_onu_gbox_epon_int_en *sgbe_onu_gbox_epon_int_en)
{
    uint32_t reg_sgbe_onu_gbox_epon_int_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_gbox_epon_int_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ca_tx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ca_rx1_fifo_overflow_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ca_rx0_fifo_overflow_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_av1_tx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_av1_rx_fifo_overflow_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_av0_tx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_av0_rx_fifo_overflow_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_gbox_epon_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_epon_int_en, sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ca_tx_fifo_ptr_col_int_en);
    reg_sgbe_onu_gbox_epon_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT_EN, reg_sgbe_onu_gbox_epon_int_en, sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ca_rx1_fifo_overflow_int_en);
    reg_sgbe_onu_gbox_epon_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT_EN, reg_sgbe_onu_gbox_epon_int_en, sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ca_rx0_fifo_overflow_int_en);
    reg_sgbe_onu_gbox_epon_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_epon_int_en, sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_av1_tx_fifo_ptr_col_int_en);
    reg_sgbe_onu_gbox_epon_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT_EN, reg_sgbe_onu_gbox_epon_int_en, sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_av1_rx_fifo_overflow_int_en);
    reg_sgbe_onu_gbox_epon_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_epon_int_en, sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_av0_tx_fifo_ptr_col_int_en);
    reg_sgbe_onu_gbox_epon_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT_EN, reg_sgbe_onu_gbox_epon_int_en, sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_av0_rx_fifo_overflow_int_en);
    reg_sgbe_onu_gbox_epon_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_epon_int_en, sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int_en);
    reg_sgbe_onu_gbox_epon_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_epon_int_en, sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int_en);
    reg_sgbe_onu_gbox_epon_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_epon_int_en, sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int_en);
    reg_sgbe_onu_gbox_epon_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_epon_int_en, sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, reg_sgbe_onu_gbox_epon_int_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_en_get(sgbe_onu_sgbe_onu_gbox_epon_int_en *sgbe_onu_gbox_epon_int_en)
{
    uint32_t reg_sgbe_onu_gbox_epon_int_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_gbox_epon_int_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, reg_sgbe_onu_gbox_epon_int_en);

    sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ca_tx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_epon_int_en);
    sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ca_rx1_fifo_overflow_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT_EN, reg_sgbe_onu_gbox_epon_int_en);
    sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ca_rx0_fifo_overflow_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT_EN, reg_sgbe_onu_gbox_epon_int_en);
    sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_av1_tx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_epon_int_en);
    sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_av1_rx_fifo_overflow_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT_EN, reg_sgbe_onu_gbox_epon_int_en);
    sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_av0_tx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_epon_int_en);
    sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_av0_rx_fifo_overflow_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT_EN, reg_sgbe_onu_gbox_epon_int_en);
    sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_epon_int_en);
    sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_epon_int_en);
    sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_epon_int_en);
    sgbe_onu_gbox_epon_int_en->sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN, SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_epon_int_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_set(const sgbe_onu_sgbe_onu_gbox_ieee_int *sgbe_onu_gbox_ieee_int)
{
    uint32_t reg_sgbe_onu_gbox_ieee_int=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_gbox_ieee_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_gbox_ieee_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int, sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int);
    reg_sgbe_onu_gbox_ieee_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int, sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int);
    reg_sgbe_onu_gbox_ieee_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int, sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int);
    reg_sgbe_onu_gbox_ieee_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int, sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int);
    reg_sgbe_onu_gbox_ieee_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int, sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int);
    reg_sgbe_onu_gbox_ieee_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int, sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int);
    reg_sgbe_onu_gbox_ieee_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int, sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int);
    reg_sgbe_onu_gbox_ieee_int = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int, sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, reg_sgbe_onu_gbox_ieee_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_get(sgbe_onu_sgbe_onu_gbox_ieee_int *sgbe_onu_gbox_ieee_int)
{
    uint32_t reg_sgbe_onu_gbox_ieee_int=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_gbox_ieee_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, reg_sgbe_onu_gbox_ieee_int);

    sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int);
    sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int);
    sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int);
    sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int);
    sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int);
    sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int);
    sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int);
    sgbe_onu_gbox_ieee_int->sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT, SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT, reg_sgbe_onu_gbox_ieee_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_en_set(const sgbe_onu_sgbe_onu_gbox_ieee_int_en *sgbe_onu_gbox_ieee_int_en)
{
    uint32_t reg_sgbe_onu_gbox_ieee_int_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_gbox_ieee_int_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_gbox_ieee_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en, sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int_en);
    reg_sgbe_onu_gbox_ieee_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en, sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int_en);
    reg_sgbe_onu_gbox_ieee_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en, sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int_en);
    reg_sgbe_onu_gbox_ieee_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en, sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int_en);
    reg_sgbe_onu_gbox_ieee_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en, sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int_en);
    reg_sgbe_onu_gbox_ieee_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en, sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int_en);
    reg_sgbe_onu_gbox_ieee_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en, sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int_en);
    reg_sgbe_onu_gbox_ieee_int_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en, sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, reg_sgbe_onu_gbox_ieee_int_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_en_get(sgbe_onu_sgbe_onu_gbox_ieee_int_en *sgbe_onu_gbox_ieee_int_en)
{
    uint32_t reg_sgbe_onu_gbox_ieee_int_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_gbox_ieee_int_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, reg_sgbe_onu_gbox_ieee_int_en);

    sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en);
    sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en);
    sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en);
    sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en);
    sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en);
    sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en);
    sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en);
    sgbe_onu_gbox_ieee_int_en->sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN, SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT_EN, reg_sgbe_onu_gbox_ieee_int_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rst_set(bdmf_boolean cfg_sgbe_gbox_epon_ah0_rstn)
{
    uint32_t reg_sgbe_onu_epon_ah0_rst=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ah0_rstn >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah0_rst = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RST, CFG_SGBE_GBOX_EPON_AH0_RSTN, reg_sgbe_onu_epon_ah0_rst, cfg_sgbe_gbox_epon_ah0_rstn);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RST, reg_sgbe_onu_epon_ah0_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rst_get(bdmf_boolean *cfg_sgbe_gbox_epon_ah0_rstn)
{
    uint32_t reg_sgbe_onu_epon_ah0_rst=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ah0_rstn)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RST, reg_sgbe_onu_epon_ah0_rst);

    *cfg_sgbe_gbox_epon_ah0_rstn = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RST, CFG_SGBE_GBOX_EPON_AH0_RSTN, reg_sgbe_onu_epon_ah0_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_en_set(const sgbe_onu_sgbe_onu_epon_ah0_en *sgbe_onu_epon_ah0_en)
{
    uint32_t reg_sgbe_onu_epon_ah0_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_ah0_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_ca_onu_mode >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_tdmr_restart_en >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_mux_selected >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_use_mux_selected >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_use_burst_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_2p5g_ae_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_tx_2p5g_ae_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_tx_2g_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_strobe_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_tx_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_CA_ONU_MODE, reg_sgbe_onu_epon_ah0_en, sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_ca_onu_mode);
    reg_sgbe_onu_epon_ah0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_RX_TDMR_RESTART_EN, reg_sgbe_onu_epon_ah0_en, sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_tdmr_restart_en);
    reg_sgbe_onu_epon_ah0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_RX_MUX_SELECTED, reg_sgbe_onu_epon_ah0_en, sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_mux_selected);
    reg_sgbe_onu_epon_ah0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_RX_USE_MUX_SELECTED, reg_sgbe_onu_epon_ah0_en, sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_use_mux_selected);
    reg_sgbe_onu_epon_ah0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_RX_USE_BURST_EN, reg_sgbe_onu_epon_ah0_en, sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_use_burst_en);
    reg_sgbe_onu_epon_ah0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_RX_2P5G_AE_EN, reg_sgbe_onu_epon_ah0_en, sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_2p5g_ae_en);
    reg_sgbe_onu_epon_ah0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_TX_2P5G_AE_EN, reg_sgbe_onu_epon_ah0_en, sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_tx_2p5g_ae_en);
    reg_sgbe_onu_epon_ah0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_TX_2G_EN, reg_sgbe_onu_epon_ah0_en, sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_tx_2g_en);
    reg_sgbe_onu_epon_ah0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_STROBE_EN, reg_sgbe_onu_epon_ah0_en, sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_strobe_en);
    reg_sgbe_onu_epon_ah0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_TX_EN, reg_sgbe_onu_epon_ah0_en, sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_tx_en);
    reg_sgbe_onu_epon_ah0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_RX_EN, reg_sgbe_onu_epon_ah0_en, sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, reg_sgbe_onu_epon_ah0_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_en_get(sgbe_onu_sgbe_onu_epon_ah0_en *sgbe_onu_epon_ah0_en)
{
    uint32_t reg_sgbe_onu_epon_ah0_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_ah0_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, reg_sgbe_onu_epon_ah0_en);

    sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_ca_onu_mode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_CA_ONU_MODE, reg_sgbe_onu_epon_ah0_en);
    sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_tdmr_restart_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_RX_TDMR_RESTART_EN, reg_sgbe_onu_epon_ah0_en);
    sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_mux_selected = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_RX_MUX_SELECTED, reg_sgbe_onu_epon_ah0_en);
    sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_use_mux_selected = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_RX_USE_MUX_SELECTED, reg_sgbe_onu_epon_ah0_en);
    sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_use_burst_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_RX_USE_BURST_EN, reg_sgbe_onu_epon_ah0_en);
    sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_2p5g_ae_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_RX_2P5G_AE_EN, reg_sgbe_onu_epon_ah0_en);
    sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_tx_2p5g_ae_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_TX_2P5G_AE_EN, reg_sgbe_onu_epon_ah0_en);
    sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_tx_2g_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_TX_2G_EN, reg_sgbe_onu_epon_ah0_en);
    sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_strobe_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_STROBE_EN, reg_sgbe_onu_epon_ah0_en);
    sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_tx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_TX_EN, reg_sgbe_onu_epon_ah0_en);
    sgbe_onu_epon_ah0_en->cfg_sgbe_gbox_epon_ah0_rx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_EN, CFG_SGBE_GBOX_EPON_AH0_RX_EN, reg_sgbe_onu_epon_ah0_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_clk_ctl_set(bdmf_boolean cfg_sgbe_gbox_epon_ah0_cken_mac_clk)
{
    uint32_t reg_sgbe_onu_epon_ah0_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ah0_cken_mac_clk >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah0_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_CLK_CTL, CFG_SGBE_GBOX_EPON_AH0_CKEN_MAC_CLK, reg_sgbe_onu_epon_ah0_clk_ctl, cfg_sgbe_gbox_epon_ah0_cken_mac_clk);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH0_CLK_CTL, reg_sgbe_onu_epon_ah0_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_clk_ctl_get(bdmf_boolean *cfg_sgbe_gbox_epon_ah0_cken_mac_clk)
{
    uint32_t reg_sgbe_onu_epon_ah0_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ah0_cken_mac_clk)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH0_CLK_CTL, reg_sgbe_onu_epon_ah0_clk_ctl);

    *cfg_sgbe_gbox_epon_ah0_cken_mac_clk = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_CLK_CTL, CFG_SGBE_GBOX_EPON_AH0_CKEN_MAC_CLK, reg_sgbe_onu_epon_ah0_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_fifo_ctl_set(bdmf_boolean cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld, uint8_t cfg_sgbe_gbox_epon_ah0_rx_fifo_off)
{
    uint32_t reg_sgbe_onu_epon_ah0_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ah0_rx_fifo_off >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah0_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF_LD, reg_sgbe_onu_epon_ah0_rx_fifo_ctl, cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld);
    reg_sgbe_onu_epon_ah0_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF, reg_sgbe_onu_epon_ah0_rx_fifo_ctl, cfg_sgbe_gbox_epon_ah0_rx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RX_FIFO_CTL, reg_sgbe_onu_epon_ah0_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_fifo_ctl_get(bdmf_boolean *cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld, uint8_t *cfg_sgbe_gbox_epon_ah0_rx_fifo_off)
{
    uint32_t reg_sgbe_onu_epon_ah0_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld || !cfg_sgbe_gbox_epon_ah0_rx_fifo_off)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RX_FIFO_CTL, reg_sgbe_onu_epon_ah0_rx_fifo_ctl);

    *cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF_LD, reg_sgbe_onu_epon_ah0_rx_fifo_ctl);
    *cfg_sgbe_gbox_epon_ah0_rx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF, reg_sgbe_onu_epon_ah0_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_fifo_delta_get(uint8_t *sgbe_gbox_epon_ah0_rx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_epon_ah0_rx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_epon_ah0_rx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RX_FIFO_DELTA, reg_sgbe_onu_epon_ah0_rx_fifo_delta);

    *sgbe_gbox_epon_ah0_rx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RX_FIFO_DELTA, SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_DELTA, reg_sgbe_onu_epon_ah0_rx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_tx_fifo_ctl_set(bdmf_boolean cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld, uint8_t cfg_sgbe_gbox_epon_ah0_tx_fifo_off)
{
    uint32_t reg_sgbe_onu_epon_ah0_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ah0_tx_fifo_off >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah0_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF_LD, reg_sgbe_onu_epon_ah0_tx_fifo_ctl, cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld);
    reg_sgbe_onu_epon_ah0_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF, reg_sgbe_onu_epon_ah0_tx_fifo_ctl, cfg_sgbe_gbox_epon_ah0_tx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH0_TX_FIFO_CTL, reg_sgbe_onu_epon_ah0_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_tx_fifo_ctl_get(bdmf_boolean *cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld, uint8_t *cfg_sgbe_gbox_epon_ah0_tx_fifo_off)
{
    uint32_t reg_sgbe_onu_epon_ah0_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld || !cfg_sgbe_gbox_epon_ah0_tx_fifo_off)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH0_TX_FIFO_CTL, reg_sgbe_onu_epon_ah0_tx_fifo_ctl);

    *cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF_LD, reg_sgbe_onu_epon_ah0_tx_fifo_ctl);
    *cfg_sgbe_gbox_epon_ah0_tx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF, reg_sgbe_onu_epon_ah0_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_tx_fifo_delta_get(uint8_t *sgbe_gbox_epon_ah0_tx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_epon_ah0_tx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_epon_ah0_tx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH0_TX_FIFO_DELTA, reg_sgbe_onu_epon_ah0_tx_fifo_delta);

    *sgbe_gbox_epon_ah0_tx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_TX_FIFO_DELTA, SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_DELTA, reg_sgbe_onu_epon_ah0_tx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_gbid_force_set(uint8_t cfg_sgbe_gbox_epon_ah0_gbid, bdmf_boolean cfg_sgbe_gbox_epon_ah0_gbid_en)
{
    uint32_t reg_sgbe_onu_epon_ah0_gbid_force=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ah0_gbid >= _2BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ah0_gbid_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah0_gbid_force = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_GBID_FORCE, CFG_SGBE_GBOX_EPON_AH0_GBID, reg_sgbe_onu_epon_ah0_gbid_force, cfg_sgbe_gbox_epon_ah0_gbid);
    reg_sgbe_onu_epon_ah0_gbid_force = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_GBID_FORCE, CFG_SGBE_GBOX_EPON_AH0_GBID_EN, reg_sgbe_onu_epon_ah0_gbid_force, cfg_sgbe_gbox_epon_ah0_gbid_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH0_GBID_FORCE, reg_sgbe_onu_epon_ah0_gbid_force);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_gbid_force_get(uint8_t *cfg_sgbe_gbox_epon_ah0_gbid, bdmf_boolean *cfg_sgbe_gbox_epon_ah0_gbid_en)
{
    uint32_t reg_sgbe_onu_epon_ah0_gbid_force=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ah0_gbid || !cfg_sgbe_gbox_epon_ah0_gbid_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH0_GBID_FORCE, reg_sgbe_onu_epon_ah0_gbid_force);

    *cfg_sgbe_gbox_epon_ah0_gbid = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_GBID_FORCE, CFG_SGBE_GBOX_EPON_AH0_GBID, reg_sgbe_onu_epon_ah0_gbid_force);
    *cfg_sgbe_gbox_epon_ah0_gbid_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_GBID_FORCE, CFG_SGBE_GBOX_EPON_AH0_GBID_EN, reg_sgbe_onu_epon_ah0_gbid_force);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_wordmode_set(uint8_t cfg_sgbe_gbox_epon_ah0_rx_wordmode)
{
    uint32_t reg_sgbe_onu_epon_ah0_wordmode=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ah0_rx_wordmode >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah0_wordmode = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_WORDMODE, CFG_SGBE_GBOX_EPON_AH0_RX_WORDMODE, reg_sgbe_onu_epon_ah0_wordmode, cfg_sgbe_gbox_epon_ah0_rx_wordmode);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH0_WORDMODE, reg_sgbe_onu_epon_ah0_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_wordmode_get(uint8_t *cfg_sgbe_gbox_epon_ah0_rx_wordmode)
{
    uint32_t reg_sgbe_onu_epon_ah0_wordmode=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ah0_rx_wordmode)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH0_WORDMODE, reg_sgbe_onu_epon_ah0_wordmode);

    *cfg_sgbe_gbox_epon_ah0_rx_wordmode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_WORDMODE, CFG_SGBE_GBOX_EPON_AH0_RX_WORDMODE, reg_sgbe_onu_epon_ah0_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_be_win_set(uint16_t cfg_sgbe_gbox_epon_ah0_rx_be_win_siz, uint16_t cfg_sgbe_gbox_epon_ah0_rx_be_win_del)
{
    uint32_t reg_sgbe_onu_epon_ah0_rx_be_win=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ah0_rx_be_win_siz >= _12BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ah0_rx_be_win_del >= _12BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah0_rx_be_win = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_SIZ, reg_sgbe_onu_epon_ah0_rx_be_win, cfg_sgbe_gbox_epon_ah0_rx_be_win_siz);
    reg_sgbe_onu_epon_ah0_rx_be_win = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_DEL, reg_sgbe_onu_epon_ah0_rx_be_win, cfg_sgbe_gbox_epon_ah0_rx_be_win_del);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RX_BE_WIN, reg_sgbe_onu_epon_ah0_rx_be_win);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_be_win_get(uint16_t *cfg_sgbe_gbox_epon_ah0_rx_be_win_siz, uint16_t *cfg_sgbe_gbox_epon_ah0_rx_be_win_del)
{
    uint32_t reg_sgbe_onu_epon_ah0_rx_be_win=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ah0_rx_be_win_siz || !cfg_sgbe_gbox_epon_ah0_rx_be_win_del)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RX_BE_WIN, reg_sgbe_onu_epon_ah0_rx_be_win);

    *cfg_sgbe_gbox_epon_ah0_rx_be_win_siz = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_SIZ, reg_sgbe_onu_epon_ah0_rx_be_win);
    *cfg_sgbe_gbox_epon_ah0_rx_be_win_del = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH0_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_DEL, reg_sgbe_onu_epon_ah0_rx_be_win);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rst_set(bdmf_boolean cfg_sgbe_gbox_epon_ah1_rstn)
{
    uint32_t reg_sgbe_onu_epon_ah1_rst=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ah1_rstn >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah1_rst = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RST, CFG_SGBE_GBOX_EPON_AH1_RSTN, reg_sgbe_onu_epon_ah1_rst, cfg_sgbe_gbox_epon_ah1_rstn);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RST, reg_sgbe_onu_epon_ah1_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rst_get(bdmf_boolean *cfg_sgbe_gbox_epon_ah1_rstn)
{
    uint32_t reg_sgbe_onu_epon_ah1_rst=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ah1_rstn)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RST, reg_sgbe_onu_epon_ah1_rst);

    *cfg_sgbe_gbox_epon_ah1_rstn = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RST, CFG_SGBE_GBOX_EPON_AH1_RSTN, reg_sgbe_onu_epon_ah1_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_en_set(const sgbe_onu_sgbe_onu_epon_ah1_en *sgbe_onu_epon_ah1_en)
{
    uint32_t reg_sgbe_onu_epon_ah1_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_ah1_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_ca_onu_mode >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_tdmr_restart_en >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_mux_selected >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_use_mux_selected >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_use_burst_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_2p5g_ae_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_tx_2p5g_ae_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_tx_2g_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_strobe_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_tx_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_CA_ONU_MODE, reg_sgbe_onu_epon_ah1_en, sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_ca_onu_mode);
    reg_sgbe_onu_epon_ah1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_RX_TDMR_RESTART_EN, reg_sgbe_onu_epon_ah1_en, sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_tdmr_restart_en);
    reg_sgbe_onu_epon_ah1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_RX_MUX_SELECTED, reg_sgbe_onu_epon_ah1_en, sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_mux_selected);
    reg_sgbe_onu_epon_ah1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_RX_USE_MUX_SELECTED, reg_sgbe_onu_epon_ah1_en, sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_use_mux_selected);
    reg_sgbe_onu_epon_ah1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_RX_USE_BURST_EN, reg_sgbe_onu_epon_ah1_en, sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_use_burst_en);
    reg_sgbe_onu_epon_ah1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_RX_2P5G_AE_EN, reg_sgbe_onu_epon_ah1_en, sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_2p5g_ae_en);
    reg_sgbe_onu_epon_ah1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_TX_2P5G_AE_EN, reg_sgbe_onu_epon_ah1_en, sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_tx_2p5g_ae_en);
    reg_sgbe_onu_epon_ah1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_TX_2G_EN, reg_sgbe_onu_epon_ah1_en, sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_tx_2g_en);
    reg_sgbe_onu_epon_ah1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_STROBE_EN, reg_sgbe_onu_epon_ah1_en, sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_strobe_en);
    reg_sgbe_onu_epon_ah1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_TX_EN, reg_sgbe_onu_epon_ah1_en, sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_tx_en);
    reg_sgbe_onu_epon_ah1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_RX_EN, reg_sgbe_onu_epon_ah1_en, sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, reg_sgbe_onu_epon_ah1_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_en_get(sgbe_onu_sgbe_onu_epon_ah1_en *sgbe_onu_epon_ah1_en)
{
    uint32_t reg_sgbe_onu_epon_ah1_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_ah1_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, reg_sgbe_onu_epon_ah1_en);

    sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_ca_onu_mode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_CA_ONU_MODE, reg_sgbe_onu_epon_ah1_en);
    sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_tdmr_restart_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_RX_TDMR_RESTART_EN, reg_sgbe_onu_epon_ah1_en);
    sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_mux_selected = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_RX_MUX_SELECTED, reg_sgbe_onu_epon_ah1_en);
    sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_use_mux_selected = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_RX_USE_MUX_SELECTED, reg_sgbe_onu_epon_ah1_en);
    sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_use_burst_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_RX_USE_BURST_EN, reg_sgbe_onu_epon_ah1_en);
    sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_2p5g_ae_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_RX_2P5G_AE_EN, reg_sgbe_onu_epon_ah1_en);
    sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_tx_2p5g_ae_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_TX_2P5G_AE_EN, reg_sgbe_onu_epon_ah1_en);
    sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_tx_2g_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_TX_2G_EN, reg_sgbe_onu_epon_ah1_en);
    sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_strobe_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_STROBE_EN, reg_sgbe_onu_epon_ah1_en);
    sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_tx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_TX_EN, reg_sgbe_onu_epon_ah1_en);
    sgbe_onu_epon_ah1_en->cfg_sgbe_gbox_epon_ah1_rx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_EN, CFG_SGBE_GBOX_EPON_AH1_RX_EN, reg_sgbe_onu_epon_ah1_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_clk_ctl_set(bdmf_boolean cfg_sgbe_gbox_epon_ah1_cken_mac_clk)
{
    uint32_t reg_sgbe_onu_epon_ah1_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ah1_cken_mac_clk >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah1_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_CLK_CTL, CFG_SGBE_GBOX_EPON_AH1_CKEN_MAC_CLK, reg_sgbe_onu_epon_ah1_clk_ctl, cfg_sgbe_gbox_epon_ah1_cken_mac_clk);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH1_CLK_CTL, reg_sgbe_onu_epon_ah1_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_clk_ctl_get(bdmf_boolean *cfg_sgbe_gbox_epon_ah1_cken_mac_clk)
{
    uint32_t reg_sgbe_onu_epon_ah1_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ah1_cken_mac_clk)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH1_CLK_CTL, reg_sgbe_onu_epon_ah1_clk_ctl);

    *cfg_sgbe_gbox_epon_ah1_cken_mac_clk = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_CLK_CTL, CFG_SGBE_GBOX_EPON_AH1_CKEN_MAC_CLK, reg_sgbe_onu_epon_ah1_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_fifo_ctl_set(bdmf_boolean cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld, uint8_t cfg_sgbe_gbox_epon_ah1_rx_fifo_off)
{
    uint32_t reg_sgbe_onu_epon_ah1_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ah1_rx_fifo_off >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah1_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF_LD, reg_sgbe_onu_epon_ah1_rx_fifo_ctl, cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld);
    reg_sgbe_onu_epon_ah1_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF, reg_sgbe_onu_epon_ah1_rx_fifo_ctl, cfg_sgbe_gbox_epon_ah1_rx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RX_FIFO_CTL, reg_sgbe_onu_epon_ah1_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_fifo_ctl_get(bdmf_boolean *cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld, uint8_t *cfg_sgbe_gbox_epon_ah1_rx_fifo_off)
{
    uint32_t reg_sgbe_onu_epon_ah1_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld || !cfg_sgbe_gbox_epon_ah1_rx_fifo_off)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RX_FIFO_CTL, reg_sgbe_onu_epon_ah1_rx_fifo_ctl);

    *cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF_LD, reg_sgbe_onu_epon_ah1_rx_fifo_ctl);
    *cfg_sgbe_gbox_epon_ah1_rx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF, reg_sgbe_onu_epon_ah1_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_fifo_delta_get(uint8_t *sgbe_gbox_epon_ah1_rx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_epon_ah1_rx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_epon_ah1_rx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RX_FIFO_DELTA, reg_sgbe_onu_epon_ah1_rx_fifo_delta);

    *sgbe_gbox_epon_ah1_rx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RX_FIFO_DELTA, SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_DELTA, reg_sgbe_onu_epon_ah1_rx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_tx_fifo_ctl_set(bdmf_boolean cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld, uint8_t cfg_sgbe_gbox_epon_ah1_tx_fifo_off)
{
    uint32_t reg_sgbe_onu_epon_ah1_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ah1_tx_fifo_off >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah1_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF_LD, reg_sgbe_onu_epon_ah1_tx_fifo_ctl, cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld);
    reg_sgbe_onu_epon_ah1_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF, reg_sgbe_onu_epon_ah1_tx_fifo_ctl, cfg_sgbe_gbox_epon_ah1_tx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH1_TX_FIFO_CTL, reg_sgbe_onu_epon_ah1_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_tx_fifo_ctl_get(bdmf_boolean *cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld, uint8_t *cfg_sgbe_gbox_epon_ah1_tx_fifo_off)
{
    uint32_t reg_sgbe_onu_epon_ah1_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld || !cfg_sgbe_gbox_epon_ah1_tx_fifo_off)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH1_TX_FIFO_CTL, reg_sgbe_onu_epon_ah1_tx_fifo_ctl);

    *cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF_LD, reg_sgbe_onu_epon_ah1_tx_fifo_ctl);
    *cfg_sgbe_gbox_epon_ah1_tx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF, reg_sgbe_onu_epon_ah1_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_tx_fifo_delta_get(uint8_t *sgbe_gbox_epon_ah1_tx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_epon_ah1_tx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_epon_ah1_tx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH1_TX_FIFO_DELTA, reg_sgbe_onu_epon_ah1_tx_fifo_delta);

    *sgbe_gbox_epon_ah1_tx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_TX_FIFO_DELTA, SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_DELTA, reg_sgbe_onu_epon_ah1_tx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_gbid_force_set(uint8_t cfg_sgbe_gbox_epon_ah1_gbid, bdmf_boolean cfg_sgbe_gbox_epon_ah1_gbid_en)
{
    uint32_t reg_sgbe_onu_epon_ah1_gbid_force=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ah1_gbid >= _2BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ah1_gbid_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah1_gbid_force = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_GBID_FORCE, CFG_SGBE_GBOX_EPON_AH1_GBID, reg_sgbe_onu_epon_ah1_gbid_force, cfg_sgbe_gbox_epon_ah1_gbid);
    reg_sgbe_onu_epon_ah1_gbid_force = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_GBID_FORCE, CFG_SGBE_GBOX_EPON_AH1_GBID_EN, reg_sgbe_onu_epon_ah1_gbid_force, cfg_sgbe_gbox_epon_ah1_gbid_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH1_GBID_FORCE, reg_sgbe_onu_epon_ah1_gbid_force);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_gbid_force_get(uint8_t *cfg_sgbe_gbox_epon_ah1_gbid, bdmf_boolean *cfg_sgbe_gbox_epon_ah1_gbid_en)
{
    uint32_t reg_sgbe_onu_epon_ah1_gbid_force=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ah1_gbid || !cfg_sgbe_gbox_epon_ah1_gbid_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH1_GBID_FORCE, reg_sgbe_onu_epon_ah1_gbid_force);

    *cfg_sgbe_gbox_epon_ah1_gbid = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_GBID_FORCE, CFG_SGBE_GBOX_EPON_AH1_GBID, reg_sgbe_onu_epon_ah1_gbid_force);
    *cfg_sgbe_gbox_epon_ah1_gbid_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_GBID_FORCE, CFG_SGBE_GBOX_EPON_AH1_GBID_EN, reg_sgbe_onu_epon_ah1_gbid_force);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_wordmode_set(uint8_t cfg_sgbe_gbox_epon_ah1_rx_wordmode)
{
    uint32_t reg_sgbe_onu_epon_ah1_wordmode=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ah1_rx_wordmode >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah1_wordmode = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_WORDMODE, CFG_SGBE_GBOX_EPON_AH1_RX_WORDMODE, reg_sgbe_onu_epon_ah1_wordmode, cfg_sgbe_gbox_epon_ah1_rx_wordmode);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH1_WORDMODE, reg_sgbe_onu_epon_ah1_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_wordmode_get(uint8_t *cfg_sgbe_gbox_epon_ah1_rx_wordmode)
{
    uint32_t reg_sgbe_onu_epon_ah1_wordmode=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ah1_rx_wordmode)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH1_WORDMODE, reg_sgbe_onu_epon_ah1_wordmode);

    *cfg_sgbe_gbox_epon_ah1_rx_wordmode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_WORDMODE, CFG_SGBE_GBOX_EPON_AH1_RX_WORDMODE, reg_sgbe_onu_epon_ah1_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_be_win_set(uint16_t cfg_sgbe_gbox_epon_ah1_rx_be_win_siz, uint16_t cfg_sgbe_gbox_epon_ah1_rx_be_win_del)
{
    uint32_t reg_sgbe_onu_epon_ah1_rx_be_win=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ah1_rx_be_win_siz >= _12BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ah1_rx_be_win_del >= _12BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ah1_rx_be_win = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_SIZ, reg_sgbe_onu_epon_ah1_rx_be_win, cfg_sgbe_gbox_epon_ah1_rx_be_win_siz);
    reg_sgbe_onu_epon_ah1_rx_be_win = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_DEL, reg_sgbe_onu_epon_ah1_rx_be_win, cfg_sgbe_gbox_epon_ah1_rx_be_win_del);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RX_BE_WIN, reg_sgbe_onu_epon_ah1_rx_be_win);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_be_win_get(uint16_t *cfg_sgbe_gbox_epon_ah1_rx_be_win_siz, uint16_t *cfg_sgbe_gbox_epon_ah1_rx_be_win_del)
{
    uint32_t reg_sgbe_onu_epon_ah1_rx_be_win=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ah1_rx_be_win_siz || !cfg_sgbe_gbox_epon_ah1_rx_be_win_del)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RX_BE_WIN, reg_sgbe_onu_epon_ah1_rx_be_win);

    *cfg_sgbe_gbox_epon_ah1_rx_be_win_siz = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_SIZ, reg_sgbe_onu_epon_ah1_rx_be_win);
    *cfg_sgbe_gbox_epon_ah1_rx_be_win_del = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AH1_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_DEL, reg_sgbe_onu_epon_ah1_rx_be_win);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_rst_set(bdmf_boolean cfg_sgbe_gbox_epon_av0_rstn)
{
    uint32_t reg_sgbe_onu_epon_av0_rst=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_av0_rstn >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av0_rst = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RST, CFG_SGBE_GBOX_EPON_AV0_RSTN, reg_sgbe_onu_epon_av0_rst, cfg_sgbe_gbox_epon_av0_rstn);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RST, reg_sgbe_onu_epon_av0_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_rst_get(bdmf_boolean *cfg_sgbe_gbox_epon_av0_rstn)
{
    uint32_t reg_sgbe_onu_epon_av0_rst=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_av0_rstn)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RST, reg_sgbe_onu_epon_av0_rst);

    *cfg_sgbe_gbox_epon_av0_rstn = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RST, CFG_SGBE_GBOX_EPON_AV0_RSTN, reg_sgbe_onu_epon_av0_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_en_set(const sgbe_onu_sgbe_onu_epon_av0_en *sgbe_onu_epon_av0_en)
{
    uint32_t reg_sgbe_onu_epon_av0_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_av0_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_tdmr_restart_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_mux_selected >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_use_mux_selected >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_use_burst_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_strobe_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_tx_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, CFG_SGBE_GBOX_EPON_AV0_RX_TDMR_RESTART_EN, reg_sgbe_onu_epon_av0_en, sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_tdmr_restart_en);
    reg_sgbe_onu_epon_av0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, CFG_SGBE_GBOX_EPON_AV0_RX_MUX_SELECTED, reg_sgbe_onu_epon_av0_en, sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_mux_selected);
    reg_sgbe_onu_epon_av0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, CFG_SGBE_GBOX_EPON_AV0_RX_USE_MUX_SELECTED, reg_sgbe_onu_epon_av0_en, sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_use_mux_selected);
    reg_sgbe_onu_epon_av0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, CFG_SGBE_GBOX_EPON_AV0_RX_USE_BURST_EN, reg_sgbe_onu_epon_av0_en, sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_use_burst_en);
    reg_sgbe_onu_epon_av0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, CFG_SGBE_GBOX_EPON_AV0_STROBE_EN, reg_sgbe_onu_epon_av0_en, sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_strobe_en);
    reg_sgbe_onu_epon_av0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, CFG_SGBE_GBOX_EPON_AV0_TX_EN, reg_sgbe_onu_epon_av0_en, sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_tx_en);
    reg_sgbe_onu_epon_av0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, CFG_SGBE_GBOX_EPON_AV0_RX_EN, reg_sgbe_onu_epon_av0_en, sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, reg_sgbe_onu_epon_av0_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_en_get(sgbe_onu_sgbe_onu_epon_av0_en *sgbe_onu_epon_av0_en)
{
    uint32_t reg_sgbe_onu_epon_av0_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_av0_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, reg_sgbe_onu_epon_av0_en);

    sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_tdmr_restart_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, CFG_SGBE_GBOX_EPON_AV0_RX_TDMR_RESTART_EN, reg_sgbe_onu_epon_av0_en);
    sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_mux_selected = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, CFG_SGBE_GBOX_EPON_AV0_RX_MUX_SELECTED, reg_sgbe_onu_epon_av0_en);
    sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_use_mux_selected = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, CFG_SGBE_GBOX_EPON_AV0_RX_USE_MUX_SELECTED, reg_sgbe_onu_epon_av0_en);
    sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_use_burst_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, CFG_SGBE_GBOX_EPON_AV0_RX_USE_BURST_EN, reg_sgbe_onu_epon_av0_en);
    sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_strobe_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, CFG_SGBE_GBOX_EPON_AV0_STROBE_EN, reg_sgbe_onu_epon_av0_en);
    sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_tx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, CFG_SGBE_GBOX_EPON_AV0_TX_EN, reg_sgbe_onu_epon_av0_en);
    sgbe_onu_epon_av0_en->cfg_sgbe_gbox_epon_av0_rx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_EN, CFG_SGBE_GBOX_EPON_AV0_RX_EN, reg_sgbe_onu_epon_av0_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_clk_ctl_set(const sgbe_onu_sgbe_onu_epon_av0_clk_ctl *sgbe_onu_epon_av0_clk_ctl)
{
    uint32_t reg_sgbe_onu_epon_av0_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_av0_clk_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_cken_mac_clk >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_cken_rx_clk1 >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_cken_tx_clk1 >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_clk644_sel >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_div4_rstn >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av0_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_CLK_CTL, CFG_SGBE_GBOX_EPON_AV0_CKEN_MAC_CLK, reg_sgbe_onu_epon_av0_clk_ctl, sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_cken_mac_clk);
    reg_sgbe_onu_epon_av0_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_CLK_CTL, CFG_SGBE_GBOX_EPON_AV0_CKEN_RX_CLK1, reg_sgbe_onu_epon_av0_clk_ctl, sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_cken_rx_clk1);
    reg_sgbe_onu_epon_av0_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_CLK_CTL, CFG_SGBE_GBOX_EPON_AV0_CKEN_TX_CLK1, reg_sgbe_onu_epon_av0_clk_ctl, sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_cken_tx_clk1);
    reg_sgbe_onu_epon_av0_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_CLK_CTL, CFG_SGBE_GBOX_EPON_AV0_CLK644_SEL, reg_sgbe_onu_epon_av0_clk_ctl, sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_clk644_sel);
    reg_sgbe_onu_epon_av0_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_CLK_CTL, CFG_SGBE_GBOX_EPON_AV0_DIV4_RSTN, reg_sgbe_onu_epon_av0_clk_ctl, sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_div4_rstn);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV0_CLK_CTL, reg_sgbe_onu_epon_av0_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_clk_ctl_get(sgbe_onu_sgbe_onu_epon_av0_clk_ctl *sgbe_onu_epon_av0_clk_ctl)
{
    uint32_t reg_sgbe_onu_epon_av0_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_av0_clk_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV0_CLK_CTL, reg_sgbe_onu_epon_av0_clk_ctl);

    sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_cken_mac_clk = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_CLK_CTL, CFG_SGBE_GBOX_EPON_AV0_CKEN_MAC_CLK, reg_sgbe_onu_epon_av0_clk_ctl);
    sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_cken_rx_clk1 = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_CLK_CTL, CFG_SGBE_GBOX_EPON_AV0_CKEN_RX_CLK1, reg_sgbe_onu_epon_av0_clk_ctl);
    sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_cken_tx_clk1 = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_CLK_CTL, CFG_SGBE_GBOX_EPON_AV0_CKEN_TX_CLK1, reg_sgbe_onu_epon_av0_clk_ctl);
    sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_clk644_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_CLK_CTL, CFG_SGBE_GBOX_EPON_AV0_CLK644_SEL, reg_sgbe_onu_epon_av0_clk_ctl);
    sgbe_onu_epon_av0_clk_ctl->cfg_sgbe_gbox_epon_av0_div4_rstn = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_CLK_CTL, CFG_SGBE_GBOX_EPON_AV0_DIV4_RSTN, reg_sgbe_onu_epon_av0_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_fifo_ctl_set(bdmf_boolean cfg_sgbe_gbox_epon_av0_tx2rx_loop_en, uint8_t cfg_sgbe_gbox_epon_av0_valid_wait)
{
    uint32_t reg_sgbe_onu_epon_av0_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_av0_tx2rx_loop_en >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_av0_valid_wait >= _6BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av0_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV0_TX2RX_LOOP_EN, reg_sgbe_onu_epon_av0_rx_fifo_ctl, cfg_sgbe_gbox_epon_av0_tx2rx_loop_en);
    reg_sgbe_onu_epon_av0_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV0_VALID_WAIT, reg_sgbe_onu_epon_av0_rx_fifo_ctl, cfg_sgbe_gbox_epon_av0_valid_wait);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_FIFO_CTL, reg_sgbe_onu_epon_av0_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_fifo_ctl_get(bdmf_boolean *cfg_sgbe_gbox_epon_av0_tx2rx_loop_en, uint8_t *cfg_sgbe_gbox_epon_av0_valid_wait)
{
    uint32_t reg_sgbe_onu_epon_av0_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_av0_tx2rx_loop_en || !cfg_sgbe_gbox_epon_av0_valid_wait)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_FIFO_CTL, reg_sgbe_onu_epon_av0_rx_fifo_ctl);

    *cfg_sgbe_gbox_epon_av0_tx2rx_loop_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV0_TX2RX_LOOP_EN, reg_sgbe_onu_epon_av0_rx_fifo_ctl);
    *cfg_sgbe_gbox_epon_av0_valid_wait = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV0_VALID_WAIT, reg_sgbe_onu_epon_av0_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_fifo_delta_get(uint8_t *sgbe_gbox_epon_av0_rx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_epon_av0_rx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_epon_av0_rx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_FIFO_DELTA, reg_sgbe_onu_epon_av0_rx_fifo_delta);

    *sgbe_gbox_epon_av0_rx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_FIFO_DELTA, SGBE_GBOX_EPON_AV0_RX_FIFO_PTR_DELTA, reg_sgbe_onu_epon_av0_rx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_tx_fifo_ctl_set(bdmf_boolean cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld, uint8_t cfg_sgbe_gbox_epon_av0_tx_fifo_off)
{
    uint32_t reg_sgbe_onu_epon_av0_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_av0_tx_fifo_off >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av0_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF_LD, reg_sgbe_onu_epon_av0_tx_fifo_ctl, cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld);
    reg_sgbe_onu_epon_av0_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF, reg_sgbe_onu_epon_av0_tx_fifo_ctl, cfg_sgbe_gbox_epon_av0_tx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV0_TX_FIFO_CTL, reg_sgbe_onu_epon_av0_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_tx_fifo_ctl_get(bdmf_boolean *cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld, uint8_t *cfg_sgbe_gbox_epon_av0_tx_fifo_off)
{
    uint32_t reg_sgbe_onu_epon_av0_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld || !cfg_sgbe_gbox_epon_av0_tx_fifo_off)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV0_TX_FIFO_CTL, reg_sgbe_onu_epon_av0_tx_fifo_ctl);

    *cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF_LD, reg_sgbe_onu_epon_av0_tx_fifo_ctl);
    *cfg_sgbe_gbox_epon_av0_tx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF, reg_sgbe_onu_epon_av0_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_tx_fifo_delta_get(uint8_t *sgbe_gbox_epon_av0_tx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_epon_av0_tx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_epon_av0_tx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV0_TX_FIFO_DELTA, reg_sgbe_onu_epon_av0_tx_fifo_delta);

    *sgbe_gbox_epon_av0_tx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_TX_FIFO_DELTA, SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_DELTA, reg_sgbe_onu_epon_av0_tx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_gbid_force_set(uint8_t cfg_sgbe_gbox_epon_av0_gbid, bdmf_boolean cfg_sgbe_gbox_epon_av0_gbid_en)
{
    uint32_t reg_sgbe_onu_epon_av0_gbid_force=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_av0_gbid >= _2BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_av0_gbid_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av0_gbid_force = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_GBID_FORCE, CFG_SGBE_GBOX_EPON_AV0_GBID, reg_sgbe_onu_epon_av0_gbid_force, cfg_sgbe_gbox_epon_av0_gbid);
    reg_sgbe_onu_epon_av0_gbid_force = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_GBID_FORCE, CFG_SGBE_GBOX_EPON_AV0_GBID_EN, reg_sgbe_onu_epon_av0_gbid_force, cfg_sgbe_gbox_epon_av0_gbid_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV0_GBID_FORCE, reg_sgbe_onu_epon_av0_gbid_force);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_gbid_force_get(uint8_t *cfg_sgbe_gbox_epon_av0_gbid, bdmf_boolean *cfg_sgbe_gbox_epon_av0_gbid_en)
{
    uint32_t reg_sgbe_onu_epon_av0_gbid_force=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_av0_gbid || !cfg_sgbe_gbox_epon_av0_gbid_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV0_GBID_FORCE, reg_sgbe_onu_epon_av0_gbid_force);

    *cfg_sgbe_gbox_epon_av0_gbid = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_GBID_FORCE, CFG_SGBE_GBOX_EPON_AV0_GBID, reg_sgbe_onu_epon_av0_gbid_force);
    *cfg_sgbe_gbox_epon_av0_gbid_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_GBID_FORCE, CFG_SGBE_GBOX_EPON_AV0_GBID_EN, reg_sgbe_onu_epon_av0_gbid_force);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_wordmode_set(uint8_t cfg_sgbe_gbox_epon_av0_rx_wordmode)
{
    uint32_t reg_sgbe_onu_epon_av0_rx_wordmode=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_av0_rx_wordmode >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av0_rx_wordmode = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_WORDMODE, CFG_SGBE_GBOX_EPON_AV0_RX_WORDMODE, reg_sgbe_onu_epon_av0_rx_wordmode, cfg_sgbe_gbox_epon_av0_rx_wordmode);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_WORDMODE, reg_sgbe_onu_epon_av0_rx_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_wordmode_get(uint8_t *cfg_sgbe_gbox_epon_av0_rx_wordmode)
{
    uint32_t reg_sgbe_onu_epon_av0_rx_wordmode=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_av0_rx_wordmode)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_WORDMODE, reg_sgbe_onu_epon_av0_rx_wordmode);

    *cfg_sgbe_gbox_epon_av0_rx_wordmode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_WORDMODE, CFG_SGBE_GBOX_EPON_AV0_RX_WORDMODE, reg_sgbe_onu_epon_av0_rx_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_be_win_set(uint16_t cfg_sgbe_gbox_epon_av0_rx_be_win_siz, uint16_t cfg_sgbe_gbox_epon_av0_rx_be_win_del)
{
    uint32_t reg_sgbe_onu_epon_av0_rx_be_win=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_av0_rx_be_win_siz >= _12BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_av0_rx_be_win_del >= _12BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av0_rx_be_win = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_SIZ, reg_sgbe_onu_epon_av0_rx_be_win, cfg_sgbe_gbox_epon_av0_rx_be_win_siz);
    reg_sgbe_onu_epon_av0_rx_be_win = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_DEL, reg_sgbe_onu_epon_av0_rx_be_win, cfg_sgbe_gbox_epon_av0_rx_be_win_del);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_BE_WIN, reg_sgbe_onu_epon_av0_rx_be_win);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_be_win_get(uint16_t *cfg_sgbe_gbox_epon_av0_rx_be_win_siz, uint16_t *cfg_sgbe_gbox_epon_av0_rx_be_win_del)
{
    uint32_t reg_sgbe_onu_epon_av0_rx_be_win=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_av0_rx_be_win_siz || !cfg_sgbe_gbox_epon_av0_rx_be_win_del)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_BE_WIN, reg_sgbe_onu_epon_av0_rx_be_win);

    *cfg_sgbe_gbox_epon_av0_rx_be_win_siz = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_SIZ, reg_sgbe_onu_epon_av0_rx_be_win);
    *cfg_sgbe_gbox_epon_av0_rx_be_win_del = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV0_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_DEL, reg_sgbe_onu_epon_av0_rx_be_win);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_rst_set(bdmf_boolean cfg_sgbe_gbox_epon_av1_rstn)
{
    uint32_t reg_sgbe_onu_epon_av1_rst=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_av1_rstn >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av1_rst = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RST, CFG_SGBE_GBOX_EPON_AV1_RSTN, reg_sgbe_onu_epon_av1_rst, cfg_sgbe_gbox_epon_av1_rstn);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RST, reg_sgbe_onu_epon_av1_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_rst_get(bdmf_boolean *cfg_sgbe_gbox_epon_av1_rstn)
{
    uint32_t reg_sgbe_onu_epon_av1_rst=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_av1_rstn)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RST, reg_sgbe_onu_epon_av1_rst);

    *cfg_sgbe_gbox_epon_av1_rstn = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RST, CFG_SGBE_GBOX_EPON_AV1_RSTN, reg_sgbe_onu_epon_av1_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_en_set(const sgbe_onu_sgbe_onu_epon_av1_en *sgbe_onu_epon_av1_en)
{
    uint32_t reg_sgbe_onu_epon_av1_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_av1_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_tdmr_restart_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_mux_selected >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_use_mux_selected >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_use_burst_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_strobe_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_tx_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, CFG_SGBE_GBOX_EPON_AV1_RX_TDMR_RESTART_EN, reg_sgbe_onu_epon_av1_en, sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_tdmr_restart_en);
    reg_sgbe_onu_epon_av1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, CFG_SGBE_GBOX_EPON_AV1_RX_MUX_SELECTED, reg_sgbe_onu_epon_av1_en, sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_mux_selected);
    reg_sgbe_onu_epon_av1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, CFG_SGBE_GBOX_EPON_AV1_RX_USE_MUX_SELECTED, reg_sgbe_onu_epon_av1_en, sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_use_mux_selected);
    reg_sgbe_onu_epon_av1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, CFG_SGBE_GBOX_EPON_AV1_RX_USE_BURST_EN, reg_sgbe_onu_epon_av1_en, sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_use_burst_en);
    reg_sgbe_onu_epon_av1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, CFG_SGBE_GBOX_EPON_AV1_STROBE_EN, reg_sgbe_onu_epon_av1_en, sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_strobe_en);
    reg_sgbe_onu_epon_av1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, CFG_SGBE_GBOX_EPON_AV1_TX_EN, reg_sgbe_onu_epon_av1_en, sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_tx_en);
    reg_sgbe_onu_epon_av1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, CFG_SGBE_GBOX_EPON_AV1_RX_EN, reg_sgbe_onu_epon_av1_en, sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, reg_sgbe_onu_epon_av1_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_en_get(sgbe_onu_sgbe_onu_epon_av1_en *sgbe_onu_epon_av1_en)
{
    uint32_t reg_sgbe_onu_epon_av1_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_av1_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, reg_sgbe_onu_epon_av1_en);

    sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_tdmr_restart_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, CFG_SGBE_GBOX_EPON_AV1_RX_TDMR_RESTART_EN, reg_sgbe_onu_epon_av1_en);
    sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_mux_selected = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, CFG_SGBE_GBOX_EPON_AV1_RX_MUX_SELECTED, reg_sgbe_onu_epon_av1_en);
    sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_use_mux_selected = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, CFG_SGBE_GBOX_EPON_AV1_RX_USE_MUX_SELECTED, reg_sgbe_onu_epon_av1_en);
    sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_use_burst_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, CFG_SGBE_GBOX_EPON_AV1_RX_USE_BURST_EN, reg_sgbe_onu_epon_av1_en);
    sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_strobe_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, CFG_SGBE_GBOX_EPON_AV1_STROBE_EN, reg_sgbe_onu_epon_av1_en);
    sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_tx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, CFG_SGBE_GBOX_EPON_AV1_TX_EN, reg_sgbe_onu_epon_av1_en);
    sgbe_onu_epon_av1_en->cfg_sgbe_gbox_epon_av1_rx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_EN, CFG_SGBE_GBOX_EPON_AV1_RX_EN, reg_sgbe_onu_epon_av1_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_clk_ctl_set(const sgbe_onu_sgbe_onu_epon_av1_clk_ctl *sgbe_onu_epon_av1_clk_ctl)
{
    uint32_t reg_sgbe_onu_epon_av1_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_av1_clk_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_cken_mac_clk >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_cken_rx_clk1 >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_cken_tx_clk1 >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_clk644_sel >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_div4_rstn >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av1_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_CLK_CTL, CFG_SGBE_GBOX_EPON_AV1_CKEN_MAC_CLK, reg_sgbe_onu_epon_av1_clk_ctl, sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_cken_mac_clk);
    reg_sgbe_onu_epon_av1_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_CLK_CTL, CFG_SGBE_GBOX_EPON_AV1_CKEN_RX_CLK1, reg_sgbe_onu_epon_av1_clk_ctl, sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_cken_rx_clk1);
    reg_sgbe_onu_epon_av1_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_CLK_CTL, CFG_SGBE_GBOX_EPON_AV1_CKEN_TX_CLK1, reg_sgbe_onu_epon_av1_clk_ctl, sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_cken_tx_clk1);
    reg_sgbe_onu_epon_av1_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_CLK_CTL, CFG_SGBE_GBOX_EPON_AV1_CLK644_SEL, reg_sgbe_onu_epon_av1_clk_ctl, sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_clk644_sel);
    reg_sgbe_onu_epon_av1_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_CLK_CTL, CFG_SGBE_GBOX_EPON_AV1_DIV4_RSTN, reg_sgbe_onu_epon_av1_clk_ctl, sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_div4_rstn);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV1_CLK_CTL, reg_sgbe_onu_epon_av1_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_clk_ctl_get(sgbe_onu_sgbe_onu_epon_av1_clk_ctl *sgbe_onu_epon_av1_clk_ctl)
{
    uint32_t reg_sgbe_onu_epon_av1_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_av1_clk_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV1_CLK_CTL, reg_sgbe_onu_epon_av1_clk_ctl);

    sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_cken_mac_clk = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_CLK_CTL, CFG_SGBE_GBOX_EPON_AV1_CKEN_MAC_CLK, reg_sgbe_onu_epon_av1_clk_ctl);
    sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_cken_rx_clk1 = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_CLK_CTL, CFG_SGBE_GBOX_EPON_AV1_CKEN_RX_CLK1, reg_sgbe_onu_epon_av1_clk_ctl);
    sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_cken_tx_clk1 = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_CLK_CTL, CFG_SGBE_GBOX_EPON_AV1_CKEN_TX_CLK1, reg_sgbe_onu_epon_av1_clk_ctl);
    sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_clk644_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_CLK_CTL, CFG_SGBE_GBOX_EPON_AV1_CLK644_SEL, reg_sgbe_onu_epon_av1_clk_ctl);
    sgbe_onu_epon_av1_clk_ctl->cfg_sgbe_gbox_epon_av1_div4_rstn = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_CLK_CTL, CFG_SGBE_GBOX_EPON_AV1_DIV4_RSTN, reg_sgbe_onu_epon_av1_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_fifo_ctl_set(bdmf_boolean cfg_sgbe_gbox_epon_av1_tx2rx_loop_en, uint8_t cfg_sgbe_gbox_epon_av1_valid_wait)
{
    uint32_t reg_sgbe_onu_epon_av1_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_av1_tx2rx_loop_en >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_av1_valid_wait >= _6BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av1_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV1_TX2RX_LOOP_EN, reg_sgbe_onu_epon_av1_rx_fifo_ctl, cfg_sgbe_gbox_epon_av1_tx2rx_loop_en);
    reg_sgbe_onu_epon_av1_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV1_VALID_WAIT, reg_sgbe_onu_epon_av1_rx_fifo_ctl, cfg_sgbe_gbox_epon_av1_valid_wait);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_FIFO_CTL, reg_sgbe_onu_epon_av1_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_fifo_ctl_get(bdmf_boolean *cfg_sgbe_gbox_epon_av1_tx2rx_loop_en, uint8_t *cfg_sgbe_gbox_epon_av1_valid_wait)
{
    uint32_t reg_sgbe_onu_epon_av1_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_av1_tx2rx_loop_en || !cfg_sgbe_gbox_epon_av1_valid_wait)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_FIFO_CTL, reg_sgbe_onu_epon_av1_rx_fifo_ctl);

    *cfg_sgbe_gbox_epon_av1_tx2rx_loop_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV1_TX2RX_LOOP_EN, reg_sgbe_onu_epon_av1_rx_fifo_ctl);
    *cfg_sgbe_gbox_epon_av1_valid_wait = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV1_VALID_WAIT, reg_sgbe_onu_epon_av1_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_fifo_delta_get(uint8_t *sgbe_gbox_epon_av1_rx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_epon_av1_rx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_epon_av1_rx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_FIFO_DELTA, reg_sgbe_onu_epon_av1_rx_fifo_delta);

    *sgbe_gbox_epon_av1_rx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_FIFO_DELTA, SGBE_GBOX_EPON_AV1_RX_FIFO_PTR_DELTA, reg_sgbe_onu_epon_av1_rx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_tx_fifo_ctl_set(bdmf_boolean cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld, uint8_t cfg_sgbe_gbox_epon_av1_tx_fifo_off)
{
    uint32_t reg_sgbe_onu_epon_av1_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_av1_tx_fifo_off >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av1_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF_LD, reg_sgbe_onu_epon_av1_tx_fifo_ctl, cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld);
    reg_sgbe_onu_epon_av1_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF, reg_sgbe_onu_epon_av1_tx_fifo_ctl, cfg_sgbe_gbox_epon_av1_tx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV1_TX_FIFO_CTL, reg_sgbe_onu_epon_av1_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_tx_fifo_ctl_get(bdmf_boolean *cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld, uint8_t *cfg_sgbe_gbox_epon_av1_tx_fifo_off)
{
    uint32_t reg_sgbe_onu_epon_av1_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld || !cfg_sgbe_gbox_epon_av1_tx_fifo_off)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV1_TX_FIFO_CTL, reg_sgbe_onu_epon_av1_tx_fifo_ctl);

    *cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF_LD, reg_sgbe_onu_epon_av1_tx_fifo_ctl);
    *cfg_sgbe_gbox_epon_av1_tx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF, reg_sgbe_onu_epon_av1_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_tx_fifo_delta_get(uint8_t *sgbe_gbox_epon_av1_tx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_epon_av1_tx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_epon_av1_tx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV1_TX_FIFO_DELTA, reg_sgbe_onu_epon_av1_tx_fifo_delta);

    *sgbe_gbox_epon_av1_tx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_TX_FIFO_DELTA, SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_DELTA, reg_sgbe_onu_epon_av1_tx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_gbid_force_set(uint8_t cfg_sgbe_gbox_epon_av1_gbid, bdmf_boolean cfg_sgbe_gbox_epon_av1_gbid_en)
{
    uint32_t reg_sgbe_onu_epon_av1_gbid_force=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_av1_gbid >= _2BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_av1_gbid_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av1_gbid_force = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_GBID_FORCE, CFG_SGBE_GBOX_EPON_AV1_GBID, reg_sgbe_onu_epon_av1_gbid_force, cfg_sgbe_gbox_epon_av1_gbid);
    reg_sgbe_onu_epon_av1_gbid_force = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_GBID_FORCE, CFG_SGBE_GBOX_EPON_AV1_GBID_EN, reg_sgbe_onu_epon_av1_gbid_force, cfg_sgbe_gbox_epon_av1_gbid_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV1_GBID_FORCE, reg_sgbe_onu_epon_av1_gbid_force);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_gbid_force_get(uint8_t *cfg_sgbe_gbox_epon_av1_gbid, bdmf_boolean *cfg_sgbe_gbox_epon_av1_gbid_en)
{
    uint32_t reg_sgbe_onu_epon_av1_gbid_force=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_av1_gbid || !cfg_sgbe_gbox_epon_av1_gbid_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV1_GBID_FORCE, reg_sgbe_onu_epon_av1_gbid_force);

    *cfg_sgbe_gbox_epon_av1_gbid = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_GBID_FORCE, CFG_SGBE_GBOX_EPON_AV1_GBID, reg_sgbe_onu_epon_av1_gbid_force);
    *cfg_sgbe_gbox_epon_av1_gbid_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_GBID_FORCE, CFG_SGBE_GBOX_EPON_AV1_GBID_EN, reg_sgbe_onu_epon_av1_gbid_force);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_wordmode_set(uint8_t cfg_sgbe_gbox_epon_av1_rx_wordmode)
{
    uint32_t reg_sgbe_onu_epon_av1_rx_wordmode=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_av1_rx_wordmode >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av1_rx_wordmode = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_WORDMODE, CFG_SGBE_GBOX_EPON_AV1_RX_WORDMODE, reg_sgbe_onu_epon_av1_rx_wordmode, cfg_sgbe_gbox_epon_av1_rx_wordmode);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_WORDMODE, reg_sgbe_onu_epon_av1_rx_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_wordmode_get(uint8_t *cfg_sgbe_gbox_epon_av1_rx_wordmode)
{
    uint32_t reg_sgbe_onu_epon_av1_rx_wordmode=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_av1_rx_wordmode)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_WORDMODE, reg_sgbe_onu_epon_av1_rx_wordmode);

    *cfg_sgbe_gbox_epon_av1_rx_wordmode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_WORDMODE, CFG_SGBE_GBOX_EPON_AV1_RX_WORDMODE, reg_sgbe_onu_epon_av1_rx_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_be_win_set(uint16_t cfg_sgbe_gbox_epon_av1_rx_be_win_siz, uint16_t cfg_sgbe_gbox_epon_av1_rx_be_win_del)
{
    uint32_t reg_sgbe_onu_epon_av1_rx_be_win=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_av1_rx_be_win_siz >= _12BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_av1_rx_be_win_del >= _12BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_av1_rx_be_win = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_SIZ, reg_sgbe_onu_epon_av1_rx_be_win, cfg_sgbe_gbox_epon_av1_rx_be_win_siz);
    reg_sgbe_onu_epon_av1_rx_be_win = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_DEL, reg_sgbe_onu_epon_av1_rx_be_win, cfg_sgbe_gbox_epon_av1_rx_be_win_del);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_BE_WIN, reg_sgbe_onu_epon_av1_rx_be_win);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_be_win_get(uint16_t *cfg_sgbe_gbox_epon_av1_rx_be_win_siz, uint16_t *cfg_sgbe_gbox_epon_av1_rx_be_win_del)
{
    uint32_t reg_sgbe_onu_epon_av1_rx_be_win=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_av1_rx_be_win_siz || !cfg_sgbe_gbox_epon_av1_rx_be_win_del)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_BE_WIN, reg_sgbe_onu_epon_av1_rx_be_win);

    *cfg_sgbe_gbox_epon_av1_rx_be_win_siz = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_SIZ, reg_sgbe_onu_epon_av1_rx_be_win);
    *cfg_sgbe_gbox_epon_av1_rx_be_win_del = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_AV1_RX_BE_WIN, CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_DEL, reg_sgbe_onu_epon_av1_rx_be_win);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_rst_set(bdmf_boolean cfg_sgbe_gbox_epon_ca_rstn)
{
    uint32_t reg_sgbe_onu_epon_ca_rst=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ca_rstn >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ca_rst = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RST, CFG_SGBE_GBOX_EPON_CA_RSTN, reg_sgbe_onu_epon_ca_rst, cfg_sgbe_gbox_epon_ca_rstn);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_CA_RST, reg_sgbe_onu_epon_ca_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_rst_get(bdmf_boolean *cfg_sgbe_gbox_epon_ca_rstn)
{
    uint32_t reg_sgbe_onu_epon_ca_rst=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ca_rstn)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_CA_RST, reg_sgbe_onu_epon_ca_rst);

    *cfg_sgbe_gbox_epon_ca_rstn = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RST, CFG_SGBE_GBOX_EPON_CA_RSTN, reg_sgbe_onu_epon_ca_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_en_set(bdmf_boolean cfg_sgbe_gbox_epon_ca_strobe_en, bdmf_boolean cfg_sgbe_gbox_epon_ca_tx_en, uint8_t cfg_sgbe_gbox_epon_ca_rx_en)
{
    uint32_t reg_sgbe_onu_epon_ca_en=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ca_strobe_en >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ca_tx_en >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ca_rx_en >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ca_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_EN, CFG_SGBE_GBOX_EPON_CA_STROBE_EN, reg_sgbe_onu_epon_ca_en, cfg_sgbe_gbox_epon_ca_strobe_en);
    reg_sgbe_onu_epon_ca_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_EN, CFG_SGBE_GBOX_EPON_CA_TX_EN, reg_sgbe_onu_epon_ca_en, cfg_sgbe_gbox_epon_ca_tx_en);
    reg_sgbe_onu_epon_ca_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_EN, CFG_SGBE_GBOX_EPON_CA_RX_EN, reg_sgbe_onu_epon_ca_en, cfg_sgbe_gbox_epon_ca_rx_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_CA_EN, reg_sgbe_onu_epon_ca_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_en_get(bdmf_boolean *cfg_sgbe_gbox_epon_ca_strobe_en, bdmf_boolean *cfg_sgbe_gbox_epon_ca_tx_en, uint8_t *cfg_sgbe_gbox_epon_ca_rx_en)
{
    uint32_t reg_sgbe_onu_epon_ca_en=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ca_strobe_en || !cfg_sgbe_gbox_epon_ca_tx_en || !cfg_sgbe_gbox_epon_ca_rx_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_CA_EN, reg_sgbe_onu_epon_ca_en);

    *cfg_sgbe_gbox_epon_ca_strobe_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_EN, CFG_SGBE_GBOX_EPON_CA_STROBE_EN, reg_sgbe_onu_epon_ca_en);
    *cfg_sgbe_gbox_epon_ca_tx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_EN, CFG_SGBE_GBOX_EPON_CA_TX_EN, reg_sgbe_onu_epon_ca_en);
    *cfg_sgbe_gbox_epon_ca_rx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_EN, CFG_SGBE_GBOX_EPON_CA_RX_EN, reg_sgbe_onu_epon_ca_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_clk_ctl_set(bdmf_boolean cfg_sgbe_gbox_epon_ca_cken_mac_clk)
{
    uint32_t reg_sgbe_onu_epon_ca_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ca_cken_mac_clk >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ca_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_CLK_CTL, CFG_SGBE_GBOX_EPON_CA_CKEN_MAC_CLK, reg_sgbe_onu_epon_ca_clk_ctl, cfg_sgbe_gbox_epon_ca_cken_mac_clk);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_CA_CLK_CTL, reg_sgbe_onu_epon_ca_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_clk_ctl_get(bdmf_boolean *cfg_sgbe_gbox_epon_ca_cken_mac_clk)
{
    uint32_t reg_sgbe_onu_epon_ca_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ca_cken_mac_clk)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_CA_CLK_CTL, reg_sgbe_onu_epon_ca_clk_ctl);

    *cfg_sgbe_gbox_epon_ca_cken_mac_clk = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_CLK_CTL, CFG_SGBE_GBOX_EPON_CA_CKEN_MAC_CLK, reg_sgbe_onu_epon_ca_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_fifo_ctl_set(const sgbe_onu_sgbe_onu_epon_ca_rx_fifo_ctl *sgbe_onu_epon_ca_rx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_epon_ca_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_ca_rx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_overflow_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_overflow_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_we_for_flush >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_we_for_flush >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_rate_force_val >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_rate_force_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_rate_force_val >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_rate_force_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_mux_selected >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_use_mux_selected >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_use_burst_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_mux_selected >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_use_mux_selected >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_use_burst_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx_force_select_val >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx_force_select_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_tx2rx_loop_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_valid_wait >= _6BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_OVERFLOW_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_overflow_en);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_OVERFLOW_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_overflow_en);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_WE_FOR_FLUSH, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_we_for_flush);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_WE_FOR_FLUSH, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_we_for_flush);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_VAL, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_rate_force_val);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_rate_force_en);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_VAL, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_rate_force_val);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_rate_force_en);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX1_MUX_SELECTED, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_mux_selected);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX1_USE_MUX_SELECTED, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_use_mux_selected);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX1_USE_BURST_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_use_burst_en);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX0_MUX_SELECTED, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_mux_selected);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX0_USE_MUX_SELECTED, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_use_mux_selected);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX0_USE_BURST_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_use_burst_en);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_VAL, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx_force_select_val);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx_force_select_en);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_TX2RX_LOOP_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_tx2rx_loop_en);
    reg_sgbe_onu_epon_ca_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_VALID_WAIT, reg_sgbe_onu_epon_ca_rx_fifo_ctl, sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_valid_wait);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, reg_sgbe_onu_epon_ca_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_fifo_ctl_get(sgbe_onu_sgbe_onu_epon_ca_rx_fifo_ctl *sgbe_onu_epon_ca_rx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_epon_ca_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_ca_rx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, reg_sgbe_onu_epon_ca_rx_fifo_ctl);

    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_overflow_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_OVERFLOW_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_overflow_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_OVERFLOW_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_we_for_flush = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_WE_FOR_FLUSH, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_we_for_flush = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_WE_FOR_FLUSH, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_rate_force_val = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_VAL, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_rate_force_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_rate_force_val = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_VAL, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_rate_force_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_mux_selected = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX1_MUX_SELECTED, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_use_mux_selected = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX1_USE_MUX_SELECTED, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx1_use_burst_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX1_USE_BURST_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_mux_selected = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX0_MUX_SELECTED, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_use_mux_selected = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX0_USE_MUX_SELECTED, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx0_use_burst_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX0_USE_BURST_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx_force_select_val = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_VAL, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_rx_force_select_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_tx2rx_loop_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_TX2RX_LOOP_EN, reg_sgbe_onu_epon_ca_rx_fifo_ctl);
    sgbe_onu_epon_ca_rx_fifo_ctl->cfg_sgbe_gbox_epon_ca_valid_wait = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_VALID_WAIT, reg_sgbe_onu_epon_ca_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx0_fifo_delta_get(uint8_t *sgbe_gbox_epon_ca_rx0_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_epon_ca_rx0_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_epon_ca_rx0_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX0_FIFO_DELTA, reg_sgbe_onu_epon_ca_rx0_fifo_delta);

    *sgbe_gbox_epon_ca_rx0_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX0_FIFO_DELTA, SGBE_GBOX_EPON_CA_RX0_FIFO_PTR_DELTA, reg_sgbe_onu_epon_ca_rx0_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx1_fifo_delta_get(uint8_t *sgbe_gbox_epon_ca_rx1_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_epon_ca_rx1_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_epon_ca_rx1_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX1_FIFO_DELTA, reg_sgbe_onu_epon_ca_rx1_fifo_delta);

    *sgbe_gbox_epon_ca_rx1_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX1_FIFO_DELTA, SGBE_GBOX_EPON_CA_RX1_FIFO_PTR_DELTA, reg_sgbe_onu_epon_ca_rx1_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_tx_fifo_ctl_set(bdmf_boolean cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on, bdmf_boolean cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld, uint8_t cfg_sgbe_gbox_epon_ca_tx_fifo_off)
{
    uint32_t reg_sgbe_onu_epon_ca_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ca_tx_fifo_off >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ca_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_TX_FIFO_FORCE_VLD_ON, reg_sgbe_onu_epon_ca_tx_fifo_ctl, cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on);
    reg_sgbe_onu_epon_ca_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF_LD, reg_sgbe_onu_epon_ca_tx_fifo_ctl, cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld);
    reg_sgbe_onu_epon_ca_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF, reg_sgbe_onu_epon_ca_tx_fifo_ctl, cfg_sgbe_gbox_epon_ca_tx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_CA_TX_FIFO_CTL, reg_sgbe_onu_epon_ca_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_tx_fifo_ctl_get(bdmf_boolean *cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on, bdmf_boolean *cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld, uint8_t *cfg_sgbe_gbox_epon_ca_tx_fifo_off)
{
    uint32_t reg_sgbe_onu_epon_ca_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on || !cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld || !cfg_sgbe_gbox_epon_ca_tx_fifo_off)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_CA_TX_FIFO_CTL, reg_sgbe_onu_epon_ca_tx_fifo_ctl);

    *cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_TX_FIFO_FORCE_VLD_ON, reg_sgbe_onu_epon_ca_tx_fifo_ctl);
    *cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF_LD, reg_sgbe_onu_epon_ca_tx_fifo_ctl);
    *cfg_sgbe_gbox_epon_ca_tx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_TX_FIFO_CTL, CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF, reg_sgbe_onu_epon_ca_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_tx_fifo_delta_get(uint8_t *sgbe_gbox_epon_ca_tx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_epon_ca_tx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_epon_ca_tx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_CA_TX_FIFO_DELTA, reg_sgbe_onu_epon_ca_tx_fifo_delta);

    *sgbe_gbox_epon_ca_tx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_TX_FIFO_DELTA, SGBE_GBOX_EPON_CA_TX_FIFO_PTR_DELTA, reg_sgbe_onu_epon_ca_tx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_gbid_force_set(const sgbe_onu_sgbe_onu_epon_ca_gbid_force *sgbe_onu_epon_ca_gbid_force)
{
    uint32_t reg_sgbe_onu_epon_ca_gbid_force=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_ca_gbid_force)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_25g_gbid >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_10g_gbid >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_gbid_force_sel >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_gbid_force >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_gbid_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ca_gbid_force = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_GBID_FORCE, CFG_SGBE_GBOX_EPON_CA_25G_GBID, reg_sgbe_onu_epon_ca_gbid_force, sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_25g_gbid);
    reg_sgbe_onu_epon_ca_gbid_force = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_GBID_FORCE, CFG_SGBE_GBOX_EPON_CA_10G_GBID, reg_sgbe_onu_epon_ca_gbid_force, sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_10g_gbid);
    reg_sgbe_onu_epon_ca_gbid_force = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_GBID_FORCE, CFG_SGBE_GBOX_EPON_CA_GBID_FORCE_SEL, reg_sgbe_onu_epon_ca_gbid_force, sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_gbid_force_sel);
    reg_sgbe_onu_epon_ca_gbid_force = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_GBID_FORCE, CFG_SGBE_GBOX_EPON_CA_GBID_FORCE, reg_sgbe_onu_epon_ca_gbid_force, sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_gbid_force);
    reg_sgbe_onu_epon_ca_gbid_force = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_GBID_FORCE, CFG_SGBE_GBOX_EPON_CA_GBID_EN, reg_sgbe_onu_epon_ca_gbid_force, sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_gbid_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_CA_GBID_FORCE, reg_sgbe_onu_epon_ca_gbid_force);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_gbid_force_get(sgbe_onu_sgbe_onu_epon_ca_gbid_force *sgbe_onu_epon_ca_gbid_force)
{
    uint32_t reg_sgbe_onu_epon_ca_gbid_force=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_epon_ca_gbid_force)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_CA_GBID_FORCE, reg_sgbe_onu_epon_ca_gbid_force);

    sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_25g_gbid = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_GBID_FORCE, CFG_SGBE_GBOX_EPON_CA_25G_GBID, reg_sgbe_onu_epon_ca_gbid_force);
    sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_10g_gbid = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_GBID_FORCE, CFG_SGBE_GBOX_EPON_CA_10G_GBID, reg_sgbe_onu_epon_ca_gbid_force);
    sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_gbid_force_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_GBID_FORCE, CFG_SGBE_GBOX_EPON_CA_GBID_FORCE_SEL, reg_sgbe_onu_epon_ca_gbid_force);
    sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_gbid_force = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_GBID_FORCE, CFG_SGBE_GBOX_EPON_CA_GBID_FORCE, reg_sgbe_onu_epon_ca_gbid_force);
    sgbe_onu_epon_ca_gbid_force->cfg_sgbe_gbox_epon_ca_gbid_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_GBID_FORCE, CFG_SGBE_GBOX_EPON_CA_GBID_EN, reg_sgbe_onu_epon_ca_gbid_force);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_wordmode_set(bdmf_boolean cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel, bdmf_boolean cfg_sgbe_gbox_epon_ca_rx_wordmode_force, uint8_t cfg_sgbe_gbox_epon_ca_25g_rx_wordmode, uint8_t cfg_sgbe_gbox_epon_ca_10g_rx_wordmode)
{
    uint32_t reg_sgbe_onu_epon_ca_rx_wordmode=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ca_rx_wordmode_force >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ca_25g_rx_wordmode >= _3BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ca_10g_rx_wordmode >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ca_rx_wordmode = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_WORDMODE, CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE_SEL, reg_sgbe_onu_epon_ca_rx_wordmode, cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel);
    reg_sgbe_onu_epon_ca_rx_wordmode = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_WORDMODE, CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE, reg_sgbe_onu_epon_ca_rx_wordmode, cfg_sgbe_gbox_epon_ca_rx_wordmode_force);
    reg_sgbe_onu_epon_ca_rx_wordmode = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_WORDMODE, CFG_SGBE_GBOX_EPON_CA_25G_RX_WORDMODE, reg_sgbe_onu_epon_ca_rx_wordmode, cfg_sgbe_gbox_epon_ca_25g_rx_wordmode);
    reg_sgbe_onu_epon_ca_rx_wordmode = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_WORDMODE, CFG_SGBE_GBOX_EPON_CA_10G_RX_WORDMODE, reg_sgbe_onu_epon_ca_rx_wordmode, cfg_sgbe_gbox_epon_ca_10g_rx_wordmode);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_WORDMODE, reg_sgbe_onu_epon_ca_rx_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_wordmode_get(bdmf_boolean *cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel, bdmf_boolean *cfg_sgbe_gbox_epon_ca_rx_wordmode_force, uint8_t *cfg_sgbe_gbox_epon_ca_25g_rx_wordmode, uint8_t *cfg_sgbe_gbox_epon_ca_10g_rx_wordmode)
{
    uint32_t reg_sgbe_onu_epon_ca_rx_wordmode=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel || !cfg_sgbe_gbox_epon_ca_rx_wordmode_force || !cfg_sgbe_gbox_epon_ca_25g_rx_wordmode || !cfg_sgbe_gbox_epon_ca_10g_rx_wordmode)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_WORDMODE, reg_sgbe_onu_epon_ca_rx_wordmode);

    *cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_WORDMODE, CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE_SEL, reg_sgbe_onu_epon_ca_rx_wordmode);
    *cfg_sgbe_gbox_epon_ca_rx_wordmode_force = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_WORDMODE, CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE, reg_sgbe_onu_epon_ca_rx_wordmode);
    *cfg_sgbe_gbox_epon_ca_25g_rx_wordmode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_WORDMODE, CFG_SGBE_GBOX_EPON_CA_25G_RX_WORDMODE, reg_sgbe_onu_epon_ca_rx_wordmode);
    *cfg_sgbe_gbox_epon_ca_10g_rx_wordmode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_WORDMODE, CFG_SGBE_GBOX_EPON_CA_10G_RX_WORDMODE, reg_sgbe_onu_epon_ca_rx_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx0_be_win_set(uint16_t cfg_sgbe_gbox_epon_ca_rx0_be_win_siz, uint16_t cfg_sgbe_gbox_epon_ca_rx0_be_win_del)
{
    uint32_t reg_sgbe_onu_epon_ca_rx0_be_win=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ca_rx0_be_win_siz >= _12BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ca_rx0_be_win_del >= _12BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ca_rx0_be_win = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX0_BE_WIN, CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_SIZ, reg_sgbe_onu_epon_ca_rx0_be_win, cfg_sgbe_gbox_epon_ca_rx0_be_win_siz);
    reg_sgbe_onu_epon_ca_rx0_be_win = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX0_BE_WIN, CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_DEL, reg_sgbe_onu_epon_ca_rx0_be_win, cfg_sgbe_gbox_epon_ca_rx0_be_win_del);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX0_BE_WIN, reg_sgbe_onu_epon_ca_rx0_be_win);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx0_be_win_get(uint16_t *cfg_sgbe_gbox_epon_ca_rx0_be_win_siz, uint16_t *cfg_sgbe_gbox_epon_ca_rx0_be_win_del)
{
    uint32_t reg_sgbe_onu_epon_ca_rx0_be_win=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ca_rx0_be_win_siz || !cfg_sgbe_gbox_epon_ca_rx0_be_win_del)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX0_BE_WIN, reg_sgbe_onu_epon_ca_rx0_be_win);

    *cfg_sgbe_gbox_epon_ca_rx0_be_win_siz = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX0_BE_WIN, CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_SIZ, reg_sgbe_onu_epon_ca_rx0_be_win);
    *cfg_sgbe_gbox_epon_ca_rx0_be_win_del = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX0_BE_WIN, CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_DEL, reg_sgbe_onu_epon_ca_rx0_be_win);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx1_be_win_set(uint16_t cfg_sgbe_gbox_epon_ca_rx1_be_win_siz, uint16_t cfg_sgbe_gbox_epon_ca_rx1_be_win_del)
{
    uint32_t reg_sgbe_onu_epon_ca_rx1_be_win=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ca_rx1_be_win_siz >= _12BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ca_rx1_be_win_del >= _12BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ca_rx1_be_win = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX1_BE_WIN, CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_SIZ, reg_sgbe_onu_epon_ca_rx1_be_win, cfg_sgbe_gbox_epon_ca_rx1_be_win_siz);
    reg_sgbe_onu_epon_ca_rx1_be_win = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX1_BE_WIN, CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_DEL, reg_sgbe_onu_epon_ca_rx1_be_win, cfg_sgbe_gbox_epon_ca_rx1_be_win_del);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX1_BE_WIN, reg_sgbe_onu_epon_ca_rx1_be_win);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx1_be_win_get(uint16_t *cfg_sgbe_gbox_epon_ca_rx1_be_win_siz, uint16_t *cfg_sgbe_gbox_epon_ca_rx1_be_win_del)
{
    uint32_t reg_sgbe_onu_epon_ca_rx1_be_win=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ca_rx1_be_win_siz || !cfg_sgbe_gbox_epon_ca_rx1_be_win_del)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX1_BE_WIN, reg_sgbe_onu_epon_ca_rx1_be_win);

    *cfg_sgbe_gbox_epon_ca_rx1_be_win_siz = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX1_BE_WIN, CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_SIZ, reg_sgbe_onu_epon_ca_rx1_be_win);
    *cfg_sgbe_gbox_epon_ca_rx1_be_win_del = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX1_BE_WIN, CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_DEL, reg_sgbe_onu_epon_ca_rx1_be_win);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_rd_ptr_start_set(uint8_t cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g, uint8_t cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g)
{
    uint32_t reg_sgbe_onu_epon_ca_rx_rd_ptr_start=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g >= _4BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_epon_ca_rx_rd_ptr_start = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_RD_PTR_START, CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_25G, reg_sgbe_onu_epon_ca_rx_rd_ptr_start, cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g);
    reg_sgbe_onu_epon_ca_rx_rd_ptr_start = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_RD_PTR_START, CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_10G, reg_sgbe_onu_epon_ca_rx_rd_ptr_start, cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_RD_PTR_START, reg_sgbe_onu_epon_ca_rx_rd_ptr_start);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_rd_ptr_start_get(uint8_t *cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g, uint8_t *cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g)
{
    uint32_t reg_sgbe_onu_epon_ca_rx_rd_ptr_start=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g || !cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_RD_PTR_START, reg_sgbe_onu_epon_ca_rx_rd_ptr_start);

    *cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_RD_PTR_START, CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_25G, reg_sgbe_onu_epon_ca_rx_rd_ptr_start);
    *cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_EPON_CA_RX_RD_PTR_START, CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_10G, reg_sgbe_onu_epon_ca_rx_rd_ptr_start);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rst_set(bdmf_boolean cfg_sgbe_gbox_ieee_ae0_rstn)
{
    uint32_t reg_sgbe_onu_ieee_ae0_rst=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_ieee_ae0_rstn >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae0_rst = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RST, CFG_SGBE_GBOX_IEEE_AE0_RSTN, reg_sgbe_onu_ieee_ae0_rst, cfg_sgbe_gbox_ieee_ae0_rstn);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RST, reg_sgbe_onu_ieee_ae0_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rst_get(bdmf_boolean *cfg_sgbe_gbox_ieee_ae0_rstn)
{
    uint32_t reg_sgbe_onu_ieee_ae0_rst=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_ieee_ae0_rstn)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RST, reg_sgbe_onu_ieee_ae0_rst);

    *cfg_sgbe_gbox_ieee_ae0_rstn = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RST, CFG_SGBE_GBOX_IEEE_AE0_RSTN, reg_sgbe_onu_ieee_ae0_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_en_set(const sgbe_onu_sgbe_onu_ieee_ae0_en *sgbe_onu_ieee_ae0_en)
{
    uint32_t reg_sgbe_onu_ieee_ae0_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae0_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_tx_os_mode >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_tx_16b40b >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_rx_mode >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_tx2rx_loop >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_strobe_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_tx_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_rx_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, CFG_SGBE_GBOX_IEEE_AE0_TX_OS_MODE, reg_sgbe_onu_ieee_ae0_en, sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_tx_os_mode);
    reg_sgbe_onu_ieee_ae0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, CFG_SGBE_GBOX_IEEE_AE0_TX_16B40B, reg_sgbe_onu_ieee_ae0_en, sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_tx_16b40b);
    reg_sgbe_onu_ieee_ae0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, CFG_SGBE_GBOX_IEEE_AE0_RX_MODE, reg_sgbe_onu_ieee_ae0_en, sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_rx_mode);
    reg_sgbe_onu_ieee_ae0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, CFG_SGBE_GBOX_IEEE_AE0_TX2RX_LOOP, reg_sgbe_onu_ieee_ae0_en, sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_tx2rx_loop);
    reg_sgbe_onu_ieee_ae0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, CFG_SGBE_GBOX_IEEE_AE0_STROBE_EN, reg_sgbe_onu_ieee_ae0_en, sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_strobe_en);
    reg_sgbe_onu_ieee_ae0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, CFG_SGBE_GBOX_IEEE_AE0_TX_EN, reg_sgbe_onu_ieee_ae0_en, sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_tx_en);
    reg_sgbe_onu_ieee_ae0_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, CFG_SGBE_GBOX_IEEE_AE0_RX_EN, reg_sgbe_onu_ieee_ae0_en, sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_rx_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, reg_sgbe_onu_ieee_ae0_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_en_get(sgbe_onu_sgbe_onu_ieee_ae0_en *sgbe_onu_ieee_ae0_en)
{
    uint32_t reg_sgbe_onu_ieee_ae0_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae0_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, reg_sgbe_onu_ieee_ae0_en);

    sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_tx_os_mode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, CFG_SGBE_GBOX_IEEE_AE0_TX_OS_MODE, reg_sgbe_onu_ieee_ae0_en);
    sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_tx_16b40b = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, CFG_SGBE_GBOX_IEEE_AE0_TX_16B40B, reg_sgbe_onu_ieee_ae0_en);
    sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_rx_mode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, CFG_SGBE_GBOX_IEEE_AE0_RX_MODE, reg_sgbe_onu_ieee_ae0_en);
    sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_tx2rx_loop = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, CFG_SGBE_GBOX_IEEE_AE0_TX2RX_LOOP, reg_sgbe_onu_ieee_ae0_en);
    sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_strobe_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, CFG_SGBE_GBOX_IEEE_AE0_STROBE_EN, reg_sgbe_onu_ieee_ae0_en);
    sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_tx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, CFG_SGBE_GBOX_IEEE_AE0_TX_EN, reg_sgbe_onu_ieee_ae0_en);
    sgbe_onu_ieee_ae0_en->cfg_sgbe_gbox_ieee_ae0_rx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_EN, CFG_SGBE_GBOX_IEEE_AE0_RX_EN, reg_sgbe_onu_ieee_ae0_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_clk_ctl_set(uint8_t cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel, uint8_t cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel, bdmf_boolean cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel, bdmf_boolean cfg_sgbe_gbox_ieee_ae0_cken_mac_clk)
{
    uint32_t reg_sgbe_onu_ieee_ae0_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel >= _3BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel >= _2BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_ieee_ae0_cken_mac_clk >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae0_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae0_clk_ctl, cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel);
    reg_sgbe_onu_ieee_ae0_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae0_clk_ctl, cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel);
    reg_sgbe_onu_ieee_ae0_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE0_MAC_RX_CLK_SEL, reg_sgbe_onu_ieee_ae0_clk_ctl, cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel);
    reg_sgbe_onu_ieee_ae0_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE0_CKEN_MAC_CLK, reg_sgbe_onu_ieee_ae0_clk_ctl, cfg_sgbe_gbox_ieee_ae0_cken_mac_clk);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_CLK_CTL, reg_sgbe_onu_ieee_ae0_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_clk_ctl_get(uint8_t *cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel, uint8_t *cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel, bdmf_boolean *cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel, bdmf_boolean *cfg_sgbe_gbox_ieee_ae0_cken_mac_clk)
{
    uint32_t reg_sgbe_onu_ieee_ae0_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel || !cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel || !cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel || !cfg_sgbe_gbox_ieee_ae0_cken_mac_clk)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_CLK_CTL, reg_sgbe_onu_ieee_ae0_clk_ctl);

    *cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae0_clk_ctl);
    *cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae0_clk_ctl);
    *cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE0_MAC_RX_CLK_SEL, reg_sgbe_onu_ieee_ae0_clk_ctl);
    *cfg_sgbe_gbox_ieee_ae0_cken_mac_clk = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE0_CKEN_MAC_CLK, reg_sgbe_onu_ieee_ae0_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_ctl_set(const sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_ctl *sgbe_onu_ieee_ae0_rx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae0_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae0_rx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_off >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae0_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl, sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_adv);
    reg_sgbe_onu_ieee_ae0_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl, sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_rtd);
    reg_sgbe_onu_ieee_ae0_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl, sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_adv);
    reg_sgbe_onu_ieee_ae0_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl, sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_rtd);
    reg_sgbe_onu_ieee_ae0_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_ADV, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl, sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_adv);
    reg_sgbe_onu_ieee_ae0_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_RTD, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl, sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_rtd);
    reg_sgbe_onu_ieee_ae0_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl, sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_off_ld);
    reg_sgbe_onu_ieee_ae0_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl, sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_ctl_get(sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_ctl *sgbe_onu_ieee_ae0_rx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae0_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae0_rx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl);

    sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl);
    sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl);
    sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl);
    sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl);
    sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_ADV, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl);
    sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_RTD, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl);
    sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl);
    sgbe_onu_ieee_ae0_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_rx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF, reg_sgbe_onu_ieee_ae0_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_delta_get(uint8_t *sgbe_gbox_ieee_ae0_rx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_ieee_ae0_rx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_ieee_ae0_rx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA, reg_sgbe_onu_ieee_ae0_rx_fifo_delta);

    *sgbe_gbox_ieee_ae0_rx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA, SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_DELTA, reg_sgbe_onu_ieee_ae0_rx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_ctl_set(const sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_ctl *sgbe_onu_ieee_ae0_tx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae0_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae0_tx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_off >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae0_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl, sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_adv);
    reg_sgbe_onu_ieee_ae0_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl, sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_rtd);
    reg_sgbe_onu_ieee_ae0_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_ADV, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl, sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_adv);
    reg_sgbe_onu_ieee_ae0_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_RTD, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl, sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_rtd);
    reg_sgbe_onu_ieee_ae0_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl, sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_adv);
    reg_sgbe_onu_ieee_ae0_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl, sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_rtd);
    reg_sgbe_onu_ieee_ae0_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl, sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_off_ld);
    reg_sgbe_onu_ieee_ae0_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl, sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_ctl_get(sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_ctl *sgbe_onu_ieee_ae0_tx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae0_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae0_tx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl);

    sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl);
    sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl);
    sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_ADV, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl);
    sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_RTD, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl);
    sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl);
    sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl);
    sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl);
    sgbe_onu_ieee_ae0_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae0_tx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF, reg_sgbe_onu_ieee_ae0_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_delta_get(uint8_t *sgbe_gbox_ieee_ae0_tx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_ieee_ae0_tx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_ieee_ae0_tx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA, reg_sgbe_onu_ieee_ae0_tx_fifo_delta);

    *sgbe_gbox_ieee_ae0_tx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA, SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_DELTA, reg_sgbe_onu_ieee_ae0_tx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_strobe_regs_set(const sgbe_onu_sgbe_onu_ieee_ae0_strobe_regs *sgbe_onu_ieee_ae0_strobe_regs)
{
    uint32_t reg_sgbe_onu_ieee_ae0_strobe_regs=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae0_strobe_regs)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_gbid >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_rate >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_unassign >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_cdr >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_rssi >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_stat >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_ranging >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_burst_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae0_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_ONU_ID, reg_sgbe_onu_ieee_ae0_strobe_regs, sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_onu_id);
    reg_sgbe_onu_ieee_ae0_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_GBID, reg_sgbe_onu_ieee_ae0_strobe_regs, sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_gbid);
    reg_sgbe_onu_ieee_ae0_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_RATE, reg_sgbe_onu_ieee_ae0_strobe_regs, sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_rate);
    reg_sgbe_onu_ieee_ae0_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_UNASSIGN, reg_sgbe_onu_ieee_ae0_strobe_regs, sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_unassign);
    reg_sgbe_onu_ieee_ae0_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_CDR, reg_sgbe_onu_ieee_ae0_strobe_regs, sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_cdr);
    reg_sgbe_onu_ieee_ae0_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_RSSI, reg_sgbe_onu_ieee_ae0_strobe_regs, sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_rssi);
    reg_sgbe_onu_ieee_ae0_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_STAT, reg_sgbe_onu_ieee_ae0_strobe_regs, sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_stat);
    reg_sgbe_onu_ieee_ae0_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_RANGING, reg_sgbe_onu_ieee_ae0_strobe_regs, sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_ranging);
    reg_sgbe_onu_ieee_ae0_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_BURST_EN, reg_sgbe_onu_ieee_ae0_strobe_regs, sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_burst_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, reg_sgbe_onu_ieee_ae0_strobe_regs);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_strobe_regs_get(sgbe_onu_sgbe_onu_ieee_ae0_strobe_regs *sgbe_onu_ieee_ae0_strobe_regs)
{
    uint32_t reg_sgbe_onu_ieee_ae0_strobe_regs=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae0_strobe_regs)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, reg_sgbe_onu_ieee_ae0_strobe_regs);

    sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_onu_id = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_ONU_ID, reg_sgbe_onu_ieee_ae0_strobe_regs);
    sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_gbid = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_GBID, reg_sgbe_onu_ieee_ae0_strobe_regs);
    sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_rate = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_RATE, reg_sgbe_onu_ieee_ae0_strobe_regs);
    sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_unassign = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_UNASSIGN, reg_sgbe_onu_ieee_ae0_strobe_regs);
    sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_cdr = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_CDR, reg_sgbe_onu_ieee_ae0_strobe_regs);
    sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_rssi = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_RSSI, reg_sgbe_onu_ieee_ae0_strobe_regs);
    sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_stat = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_STAT, reg_sgbe_onu_ieee_ae0_strobe_regs);
    sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_ranging = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_RANGING, reg_sgbe_onu_ieee_ae0_strobe_regs);
    sgbe_onu_ieee_ae0_strobe_regs->cfg_sgbe_gbox_ieee_ae0_burst_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE0_BURST_EN, reg_sgbe_onu_ieee_ae0_strobe_regs);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_wordmode_set(uint8_t cfg_sgbe_gbox_ieee_ae0_rx_wordmode)
{
    uint32_t reg_sgbe_onu_ieee_ae0_wordmode=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_ieee_ae0_rx_wordmode >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae0_wordmode = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_WORDMODE, CFG_SGBE_GBOX_IEEE_AE0_RX_WORDMODE, reg_sgbe_onu_ieee_ae0_wordmode, cfg_sgbe_gbox_ieee_ae0_rx_wordmode);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_WORDMODE, reg_sgbe_onu_ieee_ae0_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_wordmode_get(uint8_t *cfg_sgbe_gbox_ieee_ae0_rx_wordmode)
{
    uint32_t reg_sgbe_onu_ieee_ae0_wordmode=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_ieee_ae0_rx_wordmode)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_WORDMODE, reg_sgbe_onu_ieee_ae0_wordmode);

    *cfg_sgbe_gbox_ieee_ae0_rx_wordmode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE0_WORDMODE, CFG_SGBE_GBOX_IEEE_AE0_RX_WORDMODE, reg_sgbe_onu_ieee_ae0_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rst_set(bdmf_boolean cfg_sgbe_gbox_ieee_ae1_rstn)
{
    uint32_t reg_sgbe_onu_ieee_ae1_rst=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_ieee_ae1_rstn >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae1_rst = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RST, CFG_SGBE_GBOX_IEEE_AE1_RSTN, reg_sgbe_onu_ieee_ae1_rst, cfg_sgbe_gbox_ieee_ae1_rstn);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RST, reg_sgbe_onu_ieee_ae1_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rst_get(bdmf_boolean *cfg_sgbe_gbox_ieee_ae1_rstn)
{
    uint32_t reg_sgbe_onu_ieee_ae1_rst=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_ieee_ae1_rstn)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RST, reg_sgbe_onu_ieee_ae1_rst);

    *cfg_sgbe_gbox_ieee_ae1_rstn = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RST, CFG_SGBE_GBOX_IEEE_AE1_RSTN, reg_sgbe_onu_ieee_ae1_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_en_set(const sgbe_onu_sgbe_onu_ieee_ae1_en *sgbe_onu_ieee_ae1_en)
{
    uint32_t reg_sgbe_onu_ieee_ae1_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae1_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_tx_os_mode >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_tx_16b40b >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_rx_mode >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_tx2rx_loop >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_strobe_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_tx_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_rx_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, CFG_SGBE_GBOX_IEEE_AE1_TX_OS_MODE, reg_sgbe_onu_ieee_ae1_en, sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_tx_os_mode);
    reg_sgbe_onu_ieee_ae1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, CFG_SGBE_GBOX_IEEE_AE1_TX_16B40B, reg_sgbe_onu_ieee_ae1_en, sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_tx_16b40b);
    reg_sgbe_onu_ieee_ae1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, CFG_SGBE_GBOX_IEEE_AE1_RX_MODE, reg_sgbe_onu_ieee_ae1_en, sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_rx_mode);
    reg_sgbe_onu_ieee_ae1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, CFG_SGBE_GBOX_IEEE_AE1_TX2RX_LOOP, reg_sgbe_onu_ieee_ae1_en, sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_tx2rx_loop);
    reg_sgbe_onu_ieee_ae1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, CFG_SGBE_GBOX_IEEE_AE1_STROBE_EN, reg_sgbe_onu_ieee_ae1_en, sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_strobe_en);
    reg_sgbe_onu_ieee_ae1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, CFG_SGBE_GBOX_IEEE_AE1_TX_EN, reg_sgbe_onu_ieee_ae1_en, sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_tx_en);
    reg_sgbe_onu_ieee_ae1_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, CFG_SGBE_GBOX_IEEE_AE1_RX_EN, reg_sgbe_onu_ieee_ae1_en, sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_rx_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, reg_sgbe_onu_ieee_ae1_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_en_get(sgbe_onu_sgbe_onu_ieee_ae1_en *sgbe_onu_ieee_ae1_en)
{
    uint32_t reg_sgbe_onu_ieee_ae1_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae1_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, reg_sgbe_onu_ieee_ae1_en);

    sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_tx_os_mode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, CFG_SGBE_GBOX_IEEE_AE1_TX_OS_MODE, reg_sgbe_onu_ieee_ae1_en);
    sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_tx_16b40b = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, CFG_SGBE_GBOX_IEEE_AE1_TX_16B40B, reg_sgbe_onu_ieee_ae1_en);
    sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_rx_mode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, CFG_SGBE_GBOX_IEEE_AE1_RX_MODE, reg_sgbe_onu_ieee_ae1_en);
    sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_tx2rx_loop = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, CFG_SGBE_GBOX_IEEE_AE1_TX2RX_LOOP, reg_sgbe_onu_ieee_ae1_en);
    sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_strobe_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, CFG_SGBE_GBOX_IEEE_AE1_STROBE_EN, reg_sgbe_onu_ieee_ae1_en);
    sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_tx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, CFG_SGBE_GBOX_IEEE_AE1_TX_EN, reg_sgbe_onu_ieee_ae1_en);
    sgbe_onu_ieee_ae1_en->cfg_sgbe_gbox_ieee_ae1_rx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_EN, CFG_SGBE_GBOX_IEEE_AE1_RX_EN, reg_sgbe_onu_ieee_ae1_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_clk_ctl_set(uint8_t cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel, uint8_t cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel, bdmf_boolean cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel, bdmf_boolean cfg_sgbe_gbox_ieee_ae1_cken_mac_clk)
{
    uint32_t reg_sgbe_onu_ieee_ae1_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel >= _3BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel >= _2BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_ieee_ae1_cken_mac_clk >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae1_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae1_clk_ctl, cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel);
    reg_sgbe_onu_ieee_ae1_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae1_clk_ctl, cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel);
    reg_sgbe_onu_ieee_ae1_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE1_MAC_RX_CLK_SEL, reg_sgbe_onu_ieee_ae1_clk_ctl, cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel);
    reg_sgbe_onu_ieee_ae1_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE1_CKEN_MAC_CLK, reg_sgbe_onu_ieee_ae1_clk_ctl, cfg_sgbe_gbox_ieee_ae1_cken_mac_clk);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_CLK_CTL, reg_sgbe_onu_ieee_ae1_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_clk_ctl_get(uint8_t *cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel, uint8_t *cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel, bdmf_boolean *cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel, bdmf_boolean *cfg_sgbe_gbox_ieee_ae1_cken_mac_clk)
{
    uint32_t reg_sgbe_onu_ieee_ae1_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel || !cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel || !cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel || !cfg_sgbe_gbox_ieee_ae1_cken_mac_clk)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_CLK_CTL, reg_sgbe_onu_ieee_ae1_clk_ctl);

    *cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae1_clk_ctl);
    *cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae1_clk_ctl);
    *cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE1_MAC_RX_CLK_SEL, reg_sgbe_onu_ieee_ae1_clk_ctl);
    *cfg_sgbe_gbox_ieee_ae1_cken_mac_clk = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE1_CKEN_MAC_CLK, reg_sgbe_onu_ieee_ae1_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_ctl_set(const sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_ctl *sgbe_onu_ieee_ae1_rx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae1_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae1_rx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_off >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae1_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl, sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_adv);
    reg_sgbe_onu_ieee_ae1_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl, sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_rtd);
    reg_sgbe_onu_ieee_ae1_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl, sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_adv);
    reg_sgbe_onu_ieee_ae1_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl, sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_rtd);
    reg_sgbe_onu_ieee_ae1_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_ADV, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl, sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_adv);
    reg_sgbe_onu_ieee_ae1_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_RTD, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl, sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_rtd);
    reg_sgbe_onu_ieee_ae1_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl, sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_off_ld);
    reg_sgbe_onu_ieee_ae1_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl, sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_ctl_get(sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_ctl *sgbe_onu_ieee_ae1_rx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae1_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae1_rx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl);

    sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl);
    sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl);
    sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl);
    sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl);
    sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_ADV, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl);
    sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_RTD, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl);
    sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl);
    sgbe_onu_ieee_ae1_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_rx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF, reg_sgbe_onu_ieee_ae1_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_delta_get(uint8_t *sgbe_gbox_ieee_ae1_rx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_ieee_ae1_rx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_ieee_ae1_rx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA, reg_sgbe_onu_ieee_ae1_rx_fifo_delta);

    *sgbe_gbox_ieee_ae1_rx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA, SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_DELTA, reg_sgbe_onu_ieee_ae1_rx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_ctl_set(const sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_ctl *sgbe_onu_ieee_ae1_tx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae1_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae1_tx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_off >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae1_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl, sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_adv);
    reg_sgbe_onu_ieee_ae1_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl, sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_rtd);
    reg_sgbe_onu_ieee_ae1_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_ADV, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl, sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_adv);
    reg_sgbe_onu_ieee_ae1_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_RTD, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl, sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_rtd);
    reg_sgbe_onu_ieee_ae1_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl, sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_adv);
    reg_sgbe_onu_ieee_ae1_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl, sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_rtd);
    reg_sgbe_onu_ieee_ae1_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl, sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_off_ld);
    reg_sgbe_onu_ieee_ae1_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl, sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_ctl_get(sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_ctl *sgbe_onu_ieee_ae1_tx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae1_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae1_tx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl);

    sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl);
    sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl);
    sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_ADV, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl);
    sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_RTD, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl);
    sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl);
    sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl);
    sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl);
    sgbe_onu_ieee_ae1_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae1_tx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF, reg_sgbe_onu_ieee_ae1_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_delta_get(uint8_t *sgbe_gbox_ieee_ae1_tx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_ieee_ae1_tx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_ieee_ae1_tx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA, reg_sgbe_onu_ieee_ae1_tx_fifo_delta);

    *sgbe_gbox_ieee_ae1_tx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA, SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_DELTA, reg_sgbe_onu_ieee_ae1_tx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_strobe_regs_set(const sgbe_onu_sgbe_onu_ieee_ae1_strobe_regs *sgbe_onu_ieee_ae1_strobe_regs)
{
    uint32_t reg_sgbe_onu_ieee_ae1_strobe_regs=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae1_strobe_regs)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_gbid >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_rate >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_unassign >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_cdr >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_rssi >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_stat >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_ranging >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_burst_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae1_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_ONU_ID, reg_sgbe_onu_ieee_ae1_strobe_regs, sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_onu_id);
    reg_sgbe_onu_ieee_ae1_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_GBID, reg_sgbe_onu_ieee_ae1_strobe_regs, sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_gbid);
    reg_sgbe_onu_ieee_ae1_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_RATE, reg_sgbe_onu_ieee_ae1_strobe_regs, sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_rate);
    reg_sgbe_onu_ieee_ae1_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_UNASSIGN, reg_sgbe_onu_ieee_ae1_strobe_regs, sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_unassign);
    reg_sgbe_onu_ieee_ae1_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_CDR, reg_sgbe_onu_ieee_ae1_strobe_regs, sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_cdr);
    reg_sgbe_onu_ieee_ae1_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_RSSI, reg_sgbe_onu_ieee_ae1_strobe_regs, sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_rssi);
    reg_sgbe_onu_ieee_ae1_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_STAT, reg_sgbe_onu_ieee_ae1_strobe_regs, sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_stat);
    reg_sgbe_onu_ieee_ae1_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_RANGING, reg_sgbe_onu_ieee_ae1_strobe_regs, sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_ranging);
    reg_sgbe_onu_ieee_ae1_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_BURST_EN, reg_sgbe_onu_ieee_ae1_strobe_regs, sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_burst_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, reg_sgbe_onu_ieee_ae1_strobe_regs);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_strobe_regs_get(sgbe_onu_sgbe_onu_ieee_ae1_strobe_regs *sgbe_onu_ieee_ae1_strobe_regs)
{
    uint32_t reg_sgbe_onu_ieee_ae1_strobe_regs=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae1_strobe_regs)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, reg_sgbe_onu_ieee_ae1_strobe_regs);

    sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_onu_id = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_ONU_ID, reg_sgbe_onu_ieee_ae1_strobe_regs);
    sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_gbid = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_GBID, reg_sgbe_onu_ieee_ae1_strobe_regs);
    sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_rate = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_RATE, reg_sgbe_onu_ieee_ae1_strobe_regs);
    sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_unassign = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_UNASSIGN, reg_sgbe_onu_ieee_ae1_strobe_regs);
    sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_cdr = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_CDR, reg_sgbe_onu_ieee_ae1_strobe_regs);
    sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_rssi = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_RSSI, reg_sgbe_onu_ieee_ae1_strobe_regs);
    sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_stat = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_STAT, reg_sgbe_onu_ieee_ae1_strobe_regs);
    sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_ranging = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_RANGING, reg_sgbe_onu_ieee_ae1_strobe_regs);
    sgbe_onu_ieee_ae1_strobe_regs->cfg_sgbe_gbox_ieee_ae1_burst_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE1_BURST_EN, reg_sgbe_onu_ieee_ae1_strobe_regs);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_wordmode_set(uint8_t cfg_sgbe_gbox_ieee_ae1_rx_wordmode)
{
    uint32_t reg_sgbe_onu_ieee_ae1_wordmode=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_ieee_ae1_rx_wordmode >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae1_wordmode = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_WORDMODE, CFG_SGBE_GBOX_IEEE_AE1_RX_WORDMODE, reg_sgbe_onu_ieee_ae1_wordmode, cfg_sgbe_gbox_ieee_ae1_rx_wordmode);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_WORDMODE, reg_sgbe_onu_ieee_ae1_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_wordmode_get(uint8_t *cfg_sgbe_gbox_ieee_ae1_rx_wordmode)
{
    uint32_t reg_sgbe_onu_ieee_ae1_wordmode=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_ieee_ae1_rx_wordmode)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_WORDMODE, reg_sgbe_onu_ieee_ae1_wordmode);

    *cfg_sgbe_gbox_ieee_ae1_rx_wordmode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE1_WORDMODE, CFG_SGBE_GBOX_IEEE_AE1_RX_WORDMODE, reg_sgbe_onu_ieee_ae1_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rst_set(bdmf_boolean cfg_sgbe_gbox_ieee_ae2_rstn)
{
    uint32_t reg_sgbe_onu_ieee_ae2_rst=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_ieee_ae2_rstn >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae2_rst = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RST, CFG_SGBE_GBOX_IEEE_AE2_RSTN, reg_sgbe_onu_ieee_ae2_rst, cfg_sgbe_gbox_ieee_ae2_rstn);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RST, reg_sgbe_onu_ieee_ae2_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rst_get(bdmf_boolean *cfg_sgbe_gbox_ieee_ae2_rstn)
{
    uint32_t reg_sgbe_onu_ieee_ae2_rst=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_ieee_ae2_rstn)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RST, reg_sgbe_onu_ieee_ae2_rst);

    *cfg_sgbe_gbox_ieee_ae2_rstn = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RST, CFG_SGBE_GBOX_IEEE_AE2_RSTN, reg_sgbe_onu_ieee_ae2_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_en_set(const sgbe_onu_sgbe_onu_ieee_ae2_en *sgbe_onu_ieee_ae2_en)
{
    uint32_t reg_sgbe_onu_ieee_ae2_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae2_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_tx_os_mode >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_tx_16b40b >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_rx_mode >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_tx2rx_loop >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_strobe_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_tx_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_rx_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae2_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, CFG_SGBE_GBOX_IEEE_AE2_TX_OS_MODE, reg_sgbe_onu_ieee_ae2_en, sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_tx_os_mode);
    reg_sgbe_onu_ieee_ae2_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, CFG_SGBE_GBOX_IEEE_AE2_TX_16B40B, reg_sgbe_onu_ieee_ae2_en, sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_tx_16b40b);
    reg_sgbe_onu_ieee_ae2_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, CFG_SGBE_GBOX_IEEE_AE2_RX_MODE, reg_sgbe_onu_ieee_ae2_en, sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_rx_mode);
    reg_sgbe_onu_ieee_ae2_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, CFG_SGBE_GBOX_IEEE_AE2_TX2RX_LOOP, reg_sgbe_onu_ieee_ae2_en, sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_tx2rx_loop);
    reg_sgbe_onu_ieee_ae2_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, CFG_SGBE_GBOX_IEEE_AE2_STROBE_EN, reg_sgbe_onu_ieee_ae2_en, sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_strobe_en);
    reg_sgbe_onu_ieee_ae2_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, CFG_SGBE_GBOX_IEEE_AE2_TX_EN, reg_sgbe_onu_ieee_ae2_en, sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_tx_en);
    reg_sgbe_onu_ieee_ae2_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, CFG_SGBE_GBOX_IEEE_AE2_RX_EN, reg_sgbe_onu_ieee_ae2_en, sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_rx_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, reg_sgbe_onu_ieee_ae2_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_en_get(sgbe_onu_sgbe_onu_ieee_ae2_en *sgbe_onu_ieee_ae2_en)
{
    uint32_t reg_sgbe_onu_ieee_ae2_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae2_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, reg_sgbe_onu_ieee_ae2_en);

    sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_tx_os_mode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, CFG_SGBE_GBOX_IEEE_AE2_TX_OS_MODE, reg_sgbe_onu_ieee_ae2_en);
    sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_tx_16b40b = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, CFG_SGBE_GBOX_IEEE_AE2_TX_16B40B, reg_sgbe_onu_ieee_ae2_en);
    sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_rx_mode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, CFG_SGBE_GBOX_IEEE_AE2_RX_MODE, reg_sgbe_onu_ieee_ae2_en);
    sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_tx2rx_loop = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, CFG_SGBE_GBOX_IEEE_AE2_TX2RX_LOOP, reg_sgbe_onu_ieee_ae2_en);
    sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_strobe_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, CFG_SGBE_GBOX_IEEE_AE2_STROBE_EN, reg_sgbe_onu_ieee_ae2_en);
    sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_tx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, CFG_SGBE_GBOX_IEEE_AE2_TX_EN, reg_sgbe_onu_ieee_ae2_en);
    sgbe_onu_ieee_ae2_en->cfg_sgbe_gbox_ieee_ae2_rx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_EN, CFG_SGBE_GBOX_IEEE_AE2_RX_EN, reg_sgbe_onu_ieee_ae2_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_clk_ctl_set(uint8_t cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel, uint8_t cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel, bdmf_boolean cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel, bdmf_boolean cfg_sgbe_gbox_ieee_ae2_cken_mac_clk)
{
    uint32_t reg_sgbe_onu_ieee_ae2_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel >= _3BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel >= _2BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_ieee_ae2_cken_mac_clk >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae2_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae2_clk_ctl, cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel);
    reg_sgbe_onu_ieee_ae2_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae2_clk_ctl, cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel);
    reg_sgbe_onu_ieee_ae2_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE2_MAC_RX_CLK_SEL, reg_sgbe_onu_ieee_ae2_clk_ctl, cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel);
    reg_sgbe_onu_ieee_ae2_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE2_CKEN_MAC_CLK, reg_sgbe_onu_ieee_ae2_clk_ctl, cfg_sgbe_gbox_ieee_ae2_cken_mac_clk);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_CLK_CTL, reg_sgbe_onu_ieee_ae2_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_clk_ctl_get(uint8_t *cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel, uint8_t *cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel, bdmf_boolean *cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel, bdmf_boolean *cfg_sgbe_gbox_ieee_ae2_cken_mac_clk)
{
    uint32_t reg_sgbe_onu_ieee_ae2_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel || !cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel || !cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel || !cfg_sgbe_gbox_ieee_ae2_cken_mac_clk)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_CLK_CTL, reg_sgbe_onu_ieee_ae2_clk_ctl);

    *cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae2_clk_ctl);
    *cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae2_clk_ctl);
    *cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE2_MAC_RX_CLK_SEL, reg_sgbe_onu_ieee_ae2_clk_ctl);
    *cfg_sgbe_gbox_ieee_ae2_cken_mac_clk = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE2_CKEN_MAC_CLK, reg_sgbe_onu_ieee_ae2_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_ctl_set(const sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_ctl *sgbe_onu_ieee_ae2_rx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae2_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae2_rx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_off >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae2_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl, sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_adv);
    reg_sgbe_onu_ieee_ae2_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl, sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_rtd);
    reg_sgbe_onu_ieee_ae2_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl, sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_adv);
    reg_sgbe_onu_ieee_ae2_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl, sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_rtd);
    reg_sgbe_onu_ieee_ae2_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_ADV, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl, sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_adv);
    reg_sgbe_onu_ieee_ae2_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_RTD, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl, sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_rtd);
    reg_sgbe_onu_ieee_ae2_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl, sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_off_ld);
    reg_sgbe_onu_ieee_ae2_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl, sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_ctl_get(sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_ctl *sgbe_onu_ieee_ae2_rx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae2_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae2_rx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl);

    sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl);
    sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl);
    sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl);
    sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl);
    sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_ADV, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl);
    sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_RTD, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl);
    sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl);
    sgbe_onu_ieee_ae2_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_rx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF, reg_sgbe_onu_ieee_ae2_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_delta_get(uint8_t *sgbe_gbox_ieee_ae2_rx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_ieee_ae2_rx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_ieee_ae2_rx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA, reg_sgbe_onu_ieee_ae2_rx_fifo_delta);

    *sgbe_gbox_ieee_ae2_rx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA, SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_DELTA, reg_sgbe_onu_ieee_ae2_rx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_ctl_set(const sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_ctl *sgbe_onu_ieee_ae2_tx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae2_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae2_tx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_off >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae2_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl, sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_adv);
    reg_sgbe_onu_ieee_ae2_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl, sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_rtd);
    reg_sgbe_onu_ieee_ae2_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_ADV, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl, sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_adv);
    reg_sgbe_onu_ieee_ae2_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_RTD, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl, sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_rtd);
    reg_sgbe_onu_ieee_ae2_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl, sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_adv);
    reg_sgbe_onu_ieee_ae2_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl, sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_rtd);
    reg_sgbe_onu_ieee_ae2_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl, sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_off_ld);
    reg_sgbe_onu_ieee_ae2_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl, sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_ctl_get(sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_ctl *sgbe_onu_ieee_ae2_tx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae2_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae2_tx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl);

    sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl);
    sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl);
    sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_ADV, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl);
    sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_RTD, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl);
    sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl);
    sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl);
    sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl);
    sgbe_onu_ieee_ae2_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae2_tx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF, reg_sgbe_onu_ieee_ae2_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_delta_get(uint8_t *sgbe_gbox_ieee_ae2_tx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_ieee_ae2_tx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_ieee_ae2_tx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA, reg_sgbe_onu_ieee_ae2_tx_fifo_delta);

    *sgbe_gbox_ieee_ae2_tx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA, SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_DELTA, reg_sgbe_onu_ieee_ae2_tx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_strobe_regs_set(const sgbe_onu_sgbe_onu_ieee_ae2_strobe_regs *sgbe_onu_ieee_ae2_strobe_regs)
{
    uint32_t reg_sgbe_onu_ieee_ae2_strobe_regs=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae2_strobe_regs)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_gbid >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_rate >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_unassign >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_cdr >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_rssi >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_stat >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_ranging >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_burst_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae2_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_ONU_ID, reg_sgbe_onu_ieee_ae2_strobe_regs, sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_onu_id);
    reg_sgbe_onu_ieee_ae2_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_GBID, reg_sgbe_onu_ieee_ae2_strobe_regs, sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_gbid);
    reg_sgbe_onu_ieee_ae2_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_RATE, reg_sgbe_onu_ieee_ae2_strobe_regs, sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_rate);
    reg_sgbe_onu_ieee_ae2_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_UNASSIGN, reg_sgbe_onu_ieee_ae2_strobe_regs, sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_unassign);
    reg_sgbe_onu_ieee_ae2_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_CDR, reg_sgbe_onu_ieee_ae2_strobe_regs, sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_cdr);
    reg_sgbe_onu_ieee_ae2_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_RSSI, reg_sgbe_onu_ieee_ae2_strobe_regs, sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_rssi);
    reg_sgbe_onu_ieee_ae2_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_STAT, reg_sgbe_onu_ieee_ae2_strobe_regs, sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_stat);
    reg_sgbe_onu_ieee_ae2_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_RANGING, reg_sgbe_onu_ieee_ae2_strobe_regs, sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_ranging);
    reg_sgbe_onu_ieee_ae2_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_BURST_EN, reg_sgbe_onu_ieee_ae2_strobe_regs, sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_burst_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, reg_sgbe_onu_ieee_ae2_strobe_regs);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_strobe_regs_get(sgbe_onu_sgbe_onu_ieee_ae2_strobe_regs *sgbe_onu_ieee_ae2_strobe_regs)
{
    uint32_t reg_sgbe_onu_ieee_ae2_strobe_regs=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae2_strobe_regs)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, reg_sgbe_onu_ieee_ae2_strobe_regs);

    sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_onu_id = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_ONU_ID, reg_sgbe_onu_ieee_ae2_strobe_regs);
    sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_gbid = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_GBID, reg_sgbe_onu_ieee_ae2_strobe_regs);
    sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_rate = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_RATE, reg_sgbe_onu_ieee_ae2_strobe_regs);
    sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_unassign = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_UNASSIGN, reg_sgbe_onu_ieee_ae2_strobe_regs);
    sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_cdr = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_CDR, reg_sgbe_onu_ieee_ae2_strobe_regs);
    sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_rssi = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_RSSI, reg_sgbe_onu_ieee_ae2_strobe_regs);
    sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_stat = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_STAT, reg_sgbe_onu_ieee_ae2_strobe_regs);
    sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_ranging = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_RANGING, reg_sgbe_onu_ieee_ae2_strobe_regs);
    sgbe_onu_ieee_ae2_strobe_regs->cfg_sgbe_gbox_ieee_ae2_burst_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE2_BURST_EN, reg_sgbe_onu_ieee_ae2_strobe_regs);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_wordmode_set(uint8_t cfg_sgbe_gbox_ieee_ae2_rx_wordmode)
{
    uint32_t reg_sgbe_onu_ieee_ae2_wordmode=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_ieee_ae2_rx_wordmode >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae2_wordmode = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_WORDMODE, CFG_SGBE_GBOX_IEEE_AE2_RX_WORDMODE, reg_sgbe_onu_ieee_ae2_wordmode, cfg_sgbe_gbox_ieee_ae2_rx_wordmode);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_WORDMODE, reg_sgbe_onu_ieee_ae2_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_wordmode_get(uint8_t *cfg_sgbe_gbox_ieee_ae2_rx_wordmode)
{
    uint32_t reg_sgbe_onu_ieee_ae2_wordmode=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_ieee_ae2_rx_wordmode)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_WORDMODE, reg_sgbe_onu_ieee_ae2_wordmode);

    *cfg_sgbe_gbox_ieee_ae2_rx_wordmode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE2_WORDMODE, CFG_SGBE_GBOX_IEEE_AE2_RX_WORDMODE, reg_sgbe_onu_ieee_ae2_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rst_set(bdmf_boolean cfg_sgbe_gbox_ieee_ae3_rstn)
{
    uint32_t reg_sgbe_onu_ieee_ae3_rst=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_ieee_ae3_rstn >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae3_rst = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RST, CFG_SGBE_GBOX_IEEE_AE3_RSTN, reg_sgbe_onu_ieee_ae3_rst, cfg_sgbe_gbox_ieee_ae3_rstn);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RST, reg_sgbe_onu_ieee_ae3_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rst_get(bdmf_boolean *cfg_sgbe_gbox_ieee_ae3_rstn)
{
    uint32_t reg_sgbe_onu_ieee_ae3_rst=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_ieee_ae3_rstn)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RST, reg_sgbe_onu_ieee_ae3_rst);

    *cfg_sgbe_gbox_ieee_ae3_rstn = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RST, CFG_SGBE_GBOX_IEEE_AE3_RSTN, reg_sgbe_onu_ieee_ae3_rst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_en_set(const sgbe_onu_sgbe_onu_ieee_ae3_en *sgbe_onu_ieee_ae3_en)
{
    uint32_t reg_sgbe_onu_ieee_ae3_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae3_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_tx_os_mode >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_tx_16b40b >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_rx_mode >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_tx2rx_loop >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_strobe_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_tx_en >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_rx_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae3_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, CFG_SGBE_GBOX_IEEE_AE3_TX_OS_MODE, reg_sgbe_onu_ieee_ae3_en, sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_tx_os_mode);
    reg_sgbe_onu_ieee_ae3_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, CFG_SGBE_GBOX_IEEE_AE3_TX_16B40B, reg_sgbe_onu_ieee_ae3_en, sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_tx_16b40b);
    reg_sgbe_onu_ieee_ae3_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, CFG_SGBE_GBOX_IEEE_AE3_RX_MODE, reg_sgbe_onu_ieee_ae3_en, sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_rx_mode);
    reg_sgbe_onu_ieee_ae3_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, CFG_SGBE_GBOX_IEEE_AE3_TX2RX_LOOP, reg_sgbe_onu_ieee_ae3_en, sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_tx2rx_loop);
    reg_sgbe_onu_ieee_ae3_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, CFG_SGBE_GBOX_IEEE_AE3_STROBE_EN, reg_sgbe_onu_ieee_ae3_en, sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_strobe_en);
    reg_sgbe_onu_ieee_ae3_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, CFG_SGBE_GBOX_IEEE_AE3_TX_EN, reg_sgbe_onu_ieee_ae3_en, sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_tx_en);
    reg_sgbe_onu_ieee_ae3_en = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, CFG_SGBE_GBOX_IEEE_AE3_RX_EN, reg_sgbe_onu_ieee_ae3_en, sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_rx_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, reg_sgbe_onu_ieee_ae3_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_en_get(sgbe_onu_sgbe_onu_ieee_ae3_en *sgbe_onu_ieee_ae3_en)
{
    uint32_t reg_sgbe_onu_ieee_ae3_en=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae3_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, reg_sgbe_onu_ieee_ae3_en);

    sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_tx_os_mode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, CFG_SGBE_GBOX_IEEE_AE3_TX_OS_MODE, reg_sgbe_onu_ieee_ae3_en);
    sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_tx_16b40b = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, CFG_SGBE_GBOX_IEEE_AE3_TX_16B40B, reg_sgbe_onu_ieee_ae3_en);
    sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_rx_mode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, CFG_SGBE_GBOX_IEEE_AE3_RX_MODE, reg_sgbe_onu_ieee_ae3_en);
    sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_tx2rx_loop = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, CFG_SGBE_GBOX_IEEE_AE3_TX2RX_LOOP, reg_sgbe_onu_ieee_ae3_en);
    sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_strobe_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, CFG_SGBE_GBOX_IEEE_AE3_STROBE_EN, reg_sgbe_onu_ieee_ae3_en);
    sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_tx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, CFG_SGBE_GBOX_IEEE_AE3_TX_EN, reg_sgbe_onu_ieee_ae3_en);
    sgbe_onu_ieee_ae3_en->cfg_sgbe_gbox_ieee_ae3_rx_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_EN, CFG_SGBE_GBOX_IEEE_AE3_RX_EN, reg_sgbe_onu_ieee_ae3_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_clk_ctl_set(uint8_t cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel, uint8_t cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel, bdmf_boolean cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel, bdmf_boolean cfg_sgbe_gbox_ieee_ae3_cken_mac_clk)
{
    uint32_t reg_sgbe_onu_ieee_ae3_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel >= _3BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel >= _2BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_ieee_ae3_cken_mac_clk >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae3_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae3_clk_ctl, cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel);
    reg_sgbe_onu_ieee_ae3_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae3_clk_ctl, cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel);
    reg_sgbe_onu_ieee_ae3_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE3_MAC_RX_CLK_SEL, reg_sgbe_onu_ieee_ae3_clk_ctl, cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel);
    reg_sgbe_onu_ieee_ae3_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE3_CKEN_MAC_CLK, reg_sgbe_onu_ieee_ae3_clk_ctl, cfg_sgbe_gbox_ieee_ae3_cken_mac_clk);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_CLK_CTL, reg_sgbe_onu_ieee_ae3_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_clk_ctl_get(uint8_t *cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel, uint8_t *cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel, bdmf_boolean *cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel, bdmf_boolean *cfg_sgbe_gbox_ieee_ae3_cken_mac_clk)
{
    uint32_t reg_sgbe_onu_ieee_ae3_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel || !cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel || !cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel || !cfg_sgbe_gbox_ieee_ae3_cken_mac_clk)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_CLK_CTL, reg_sgbe_onu_ieee_ae3_clk_ctl);

    *cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae3_clk_ctl);
    *cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_CLK_DIV_SEL, reg_sgbe_onu_ieee_ae3_clk_ctl);
    *cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE3_MAC_RX_CLK_SEL, reg_sgbe_onu_ieee_ae3_clk_ctl);
    *cfg_sgbe_gbox_ieee_ae3_cken_mac_clk = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE3_CKEN_MAC_CLK, reg_sgbe_onu_ieee_ae3_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_ctl_set(const sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_ctl *sgbe_onu_ieee_ae3_rx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae3_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae3_rx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_off >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae3_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl, sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_adv);
    reg_sgbe_onu_ieee_ae3_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl, sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_rtd);
    reg_sgbe_onu_ieee_ae3_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl, sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_adv);
    reg_sgbe_onu_ieee_ae3_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl, sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_rtd);
    reg_sgbe_onu_ieee_ae3_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_ADV, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl, sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_adv);
    reg_sgbe_onu_ieee_ae3_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_RTD, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl, sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_rtd);
    reg_sgbe_onu_ieee_ae3_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl, sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_off_ld);
    reg_sgbe_onu_ieee_ae3_rx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl, sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_ctl_get(sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_ctl *sgbe_onu_ieee_ae3_rx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae3_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae3_rx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl);

    sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl);
    sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl);
    sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl);
    sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl);
    sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_ADV, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl);
    sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_RTD, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl);
    sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl);
    sgbe_onu_ieee_ae3_rx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_rx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF, reg_sgbe_onu_ieee_ae3_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_delta_get(uint8_t *sgbe_gbox_ieee_ae3_rx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_ieee_ae3_rx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_ieee_ae3_rx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA, reg_sgbe_onu_ieee_ae3_rx_fifo_delta);

    *sgbe_gbox_ieee_ae3_rx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA, SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_DELTA, reg_sgbe_onu_ieee_ae3_rx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_ctl_set(const sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_ctl *sgbe_onu_ieee_ae3_tx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae3_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae3_tx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_adv >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_rtd >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_off_ld >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_off >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae3_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl, sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_adv);
    reg_sgbe_onu_ieee_ae3_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl, sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_rtd);
    reg_sgbe_onu_ieee_ae3_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_ADV, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl, sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_adv);
    reg_sgbe_onu_ieee_ae3_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_RTD, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl, sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_rtd);
    reg_sgbe_onu_ieee_ae3_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl, sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_adv);
    reg_sgbe_onu_ieee_ae3_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl, sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_rtd);
    reg_sgbe_onu_ieee_ae3_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl, sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_off_ld);
    reg_sgbe_onu_ieee_ae3_tx_fifo_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl, sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_off);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_ctl_get(sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_ctl *sgbe_onu_ieee_ae3_tx_fifo_ctl)
{
    uint32_t reg_sgbe_onu_ieee_ae3_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae3_tx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl);

    sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_ADV, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl);
    sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_RTD, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl);
    sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_ADV, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl);
    sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_RTD, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl);
    sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_adv = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_ADV, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl);
    sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_rtd = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_RTD, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl);
    sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_off_ld = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF_LD, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl);
    sgbe_onu_ieee_ae3_tx_fifo_ctl->cfg_sgbe_gbox_ieee_ae3_tx_fifo_off = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL, CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF, reg_sgbe_onu_ieee_ae3_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_delta_get(uint8_t *sgbe_gbox_ieee_ae3_tx_fifo_ptr_delta)
{
    uint32_t reg_sgbe_onu_ieee_ae3_tx_fifo_delta=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_gbox_ieee_ae3_tx_fifo_ptr_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA, reg_sgbe_onu_ieee_ae3_tx_fifo_delta);

    *sgbe_gbox_ieee_ae3_tx_fifo_ptr_delta = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA, SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_DELTA, reg_sgbe_onu_ieee_ae3_tx_fifo_delta);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_strobe_regs_set(const sgbe_onu_sgbe_onu_ieee_ae3_strobe_regs *sgbe_onu_ieee_ae3_strobe_regs)
{
    uint32_t reg_sgbe_onu_ieee_ae3_strobe_regs=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae3_strobe_regs)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_gbid >= _2BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_rate >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_unassign >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_cdr >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_rssi >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_stat >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_ranging >= _1BITS_MAX_VAL_) ||
       (sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_burst_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae3_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_ONU_ID, reg_sgbe_onu_ieee_ae3_strobe_regs, sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_onu_id);
    reg_sgbe_onu_ieee_ae3_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_GBID, reg_sgbe_onu_ieee_ae3_strobe_regs, sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_gbid);
    reg_sgbe_onu_ieee_ae3_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_RATE, reg_sgbe_onu_ieee_ae3_strobe_regs, sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_rate);
    reg_sgbe_onu_ieee_ae3_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_UNASSIGN, reg_sgbe_onu_ieee_ae3_strobe_regs, sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_unassign);
    reg_sgbe_onu_ieee_ae3_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_CDR, reg_sgbe_onu_ieee_ae3_strobe_regs, sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_cdr);
    reg_sgbe_onu_ieee_ae3_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_RSSI, reg_sgbe_onu_ieee_ae3_strobe_regs, sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_rssi);
    reg_sgbe_onu_ieee_ae3_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_STAT, reg_sgbe_onu_ieee_ae3_strobe_regs, sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_stat);
    reg_sgbe_onu_ieee_ae3_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_RANGING, reg_sgbe_onu_ieee_ae3_strobe_regs, sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_ranging);
    reg_sgbe_onu_ieee_ae3_strobe_regs = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_BURST_EN, reg_sgbe_onu_ieee_ae3_strobe_regs, sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_burst_en);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, reg_sgbe_onu_ieee_ae3_strobe_regs);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_strobe_regs_get(sgbe_onu_sgbe_onu_ieee_ae3_strobe_regs *sgbe_onu_ieee_ae3_strobe_regs)
{
    uint32_t reg_sgbe_onu_ieee_ae3_strobe_regs=0;

#ifdef VALIDATE_PARMS
    if(!sgbe_onu_ieee_ae3_strobe_regs)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, reg_sgbe_onu_ieee_ae3_strobe_regs);

    sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_onu_id = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_ONU_ID, reg_sgbe_onu_ieee_ae3_strobe_regs);
    sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_gbid = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_GBID, reg_sgbe_onu_ieee_ae3_strobe_regs);
    sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_rate = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_RATE, reg_sgbe_onu_ieee_ae3_strobe_regs);
    sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_unassign = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_UNASSIGN, reg_sgbe_onu_ieee_ae3_strobe_regs);
    sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_cdr = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_CDR, reg_sgbe_onu_ieee_ae3_strobe_regs);
    sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_rssi = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_RSSI, reg_sgbe_onu_ieee_ae3_strobe_regs);
    sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_stat = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_STAT, reg_sgbe_onu_ieee_ae3_strobe_regs);
    sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_ranging = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_RANGING, reg_sgbe_onu_ieee_ae3_strobe_regs);
    sgbe_onu_ieee_ae3_strobe_regs->cfg_sgbe_gbox_ieee_ae3_burst_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS, CFG_SGBE_GBOX_IEEE_AE3_BURST_EN, reg_sgbe_onu_ieee_ae3_strobe_regs);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_wordmode_set(uint8_t cfg_sgbe_gbox_ieee_ae3_rx_wordmode)
{
    uint32_t reg_sgbe_onu_ieee_ae3_wordmode=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_ieee_ae3_rx_wordmode >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae3_wordmode = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_WORDMODE, CFG_SGBE_GBOX_IEEE_AE3_RX_WORDMODE, reg_sgbe_onu_ieee_ae3_wordmode, cfg_sgbe_gbox_ieee_ae3_rx_wordmode);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_WORDMODE, reg_sgbe_onu_ieee_ae3_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_wordmode_get(uint8_t *cfg_sgbe_gbox_ieee_ae3_rx_wordmode)
{
    uint32_t reg_sgbe_onu_ieee_ae3_wordmode=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_ieee_ae3_rx_wordmode)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_WORDMODE, reg_sgbe_onu_ieee_ae3_wordmode);

    *cfg_sgbe_gbox_ieee_ae3_rx_wordmode = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE3_WORDMODE, CFG_SGBE_GBOX_IEEE_AE3_RX_WORDMODE, reg_sgbe_onu_ieee_ae3_wordmode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae_tx_tsc_clk_ctl_set(uint8_t cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel, bdmf_boolean cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en, bdmf_boolean cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn)
{
    uint32_t reg_sgbe_onu_ieee_ae_tx_tsc_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel >= _2BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en >= _1BITS_MAX_VAL_) ||
       (cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sgbe_onu_ieee_ae_tx_tsc_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_SEL, reg_sgbe_onu_ieee_ae_tx_tsc_clk_ctl, cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel);
    reg_sgbe_onu_ieee_ae_tx_tsc_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_EN, reg_sgbe_onu_ieee_ae_tx_tsc_clk_ctl, cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en);
    reg_sgbe_onu_ieee_ae_tx_tsc_clk_ctl = RU_FIELD_SET(0, SGBE_ONU, SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_RSTN, reg_sgbe_onu_ieee_ae_tx_tsc_clk_ctl, cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn);

    RU_REG_WRITE(0, SGBE_ONU, SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL, reg_sgbe_onu_ieee_ae_tx_tsc_clk_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_sgbe_onu_sgbe_onu_ieee_ae_tx_tsc_clk_ctl_get(uint8_t *cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel, bdmf_boolean *cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en, bdmf_boolean *cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn)
{
    uint32_t reg_sgbe_onu_ieee_ae_tx_tsc_clk_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel || !cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en || !cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, SGBE_ONU, SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL, reg_sgbe_onu_ieee_ae_tx_tsc_clk_ctl);

    *cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_SEL, reg_sgbe_onu_ieee_ae_tx_tsc_clk_ctl);
    *cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_EN, reg_sgbe_onu_ieee_ae_tx_tsc_clk_ctl);
    *cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn = RU_FIELD_GET(0, SGBE_ONU, SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL, CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_RSTN, reg_sgbe_onu_ieee_ae_tx_tsc_clk_ctl);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
enum
{
    BDMF_sgbe_onu_spare,
    BDMF_sgbe_onu_sub_rstn,
    BDMF_sgbe_onu_sw_int_en,
    BDMF_sgbe_onu_int,
    BDMF_sgbe_onu_int_en,
    BDMF_sgbe_onu_gbox_epon_int,
    BDMF_sgbe_onu_gbox_epon_int_en,
    BDMF_sgbe_onu_gbox_ieee_int,
    BDMF_sgbe_onu_gbox_ieee_int_en,
    BDMF_sgbe_onu_epon_ah0_rst,
    BDMF_sgbe_onu_epon_ah0_en,
    BDMF_sgbe_onu_epon_ah0_clk_ctl,
    BDMF_sgbe_onu_epon_ah0_rx_fifo_ctl,
    BDMF_sgbe_onu_epon_ah0_rx_fifo_delta,
    BDMF_sgbe_onu_epon_ah0_tx_fifo_ctl,
    BDMF_sgbe_onu_epon_ah0_tx_fifo_delta,
    BDMF_sgbe_onu_epon_ah0_gbid_force,
    BDMF_sgbe_onu_epon_ah0_wordmode,
    BDMF_sgbe_onu_epon_ah0_rx_be_win,
    BDMF_sgbe_onu_epon_ah1_rst,
    BDMF_sgbe_onu_epon_ah1_en,
    BDMF_sgbe_onu_epon_ah1_clk_ctl,
    BDMF_sgbe_onu_epon_ah1_rx_fifo_ctl,
    BDMF_sgbe_onu_epon_ah1_rx_fifo_delta,
    BDMF_sgbe_onu_epon_ah1_tx_fifo_ctl,
    BDMF_sgbe_onu_epon_ah1_tx_fifo_delta,
    BDMF_sgbe_onu_epon_ah1_gbid_force,
    BDMF_sgbe_onu_epon_ah1_wordmode,
    BDMF_sgbe_onu_epon_ah1_rx_be_win,
    BDMF_sgbe_onu_epon_av0_rst,
    BDMF_sgbe_onu_epon_av0_en,
    BDMF_sgbe_onu_epon_av0_clk_ctl,
    BDMF_sgbe_onu_epon_av0_rx_fifo_ctl,
    BDMF_sgbe_onu_epon_av0_rx_fifo_delta,
    BDMF_sgbe_onu_epon_av0_tx_fifo_ctl,
    BDMF_sgbe_onu_epon_av0_tx_fifo_delta,
    BDMF_sgbe_onu_epon_av0_gbid_force,
    BDMF_sgbe_onu_epon_av0_rx_wordmode,
    BDMF_sgbe_onu_epon_av0_rx_be_win,
    BDMF_sgbe_onu_epon_av1_rst,
    BDMF_sgbe_onu_epon_av1_en,
    BDMF_sgbe_onu_epon_av1_clk_ctl,
    BDMF_sgbe_onu_epon_av1_rx_fifo_ctl,
    BDMF_sgbe_onu_epon_av1_rx_fifo_delta,
    BDMF_sgbe_onu_epon_av1_tx_fifo_ctl,
    BDMF_sgbe_onu_epon_av1_tx_fifo_delta,
    BDMF_sgbe_onu_epon_av1_gbid_force,
    BDMF_sgbe_onu_epon_av1_rx_wordmode,
    BDMF_sgbe_onu_epon_av1_rx_be_win,
    BDMF_sgbe_onu_epon_ca_rst,
    BDMF_sgbe_onu_epon_ca_en,
    BDMF_sgbe_onu_epon_ca_clk_ctl,
    BDMF_sgbe_onu_epon_ca_rx_fifo_ctl,
    BDMF_sgbe_onu_epon_ca_rx0_fifo_delta,
    BDMF_sgbe_onu_epon_ca_rx1_fifo_delta,
    BDMF_sgbe_onu_epon_ca_tx_fifo_ctl,
    BDMF_sgbe_onu_epon_ca_tx_fifo_delta,
    BDMF_sgbe_onu_epon_ca_gbid_force,
    BDMF_sgbe_onu_epon_ca_rx_wordmode,
    BDMF_sgbe_onu_epon_ca_rx0_be_win,
    BDMF_sgbe_onu_epon_ca_rx1_be_win,
    BDMF_sgbe_onu_epon_ca_rx_rd_ptr_start,
    BDMF_sgbe_onu_ieee_ae0_rst,
    BDMF_sgbe_onu_ieee_ae0_en,
    BDMF_sgbe_onu_ieee_ae0_clk_ctl,
    BDMF_sgbe_onu_ieee_ae0_rx_fifo_ctl,
    BDMF_sgbe_onu_ieee_ae0_rx_fifo_delta,
    BDMF_sgbe_onu_ieee_ae0_tx_fifo_ctl,
    BDMF_sgbe_onu_ieee_ae0_tx_fifo_delta,
    BDMF_sgbe_onu_ieee_ae0_strobe_regs,
    BDMF_sgbe_onu_ieee_ae0_wordmode,
    BDMF_sgbe_onu_ieee_ae1_rst,
    BDMF_sgbe_onu_ieee_ae1_en,
    BDMF_sgbe_onu_ieee_ae1_clk_ctl,
    BDMF_sgbe_onu_ieee_ae1_rx_fifo_ctl,
    BDMF_sgbe_onu_ieee_ae1_rx_fifo_delta,
    BDMF_sgbe_onu_ieee_ae1_tx_fifo_ctl,
    BDMF_sgbe_onu_ieee_ae1_tx_fifo_delta,
    BDMF_sgbe_onu_ieee_ae1_strobe_regs,
    BDMF_sgbe_onu_ieee_ae1_wordmode,
    BDMF_sgbe_onu_ieee_ae2_rst,
    BDMF_sgbe_onu_ieee_ae2_en,
    BDMF_sgbe_onu_ieee_ae2_clk_ctl,
    BDMF_sgbe_onu_ieee_ae2_rx_fifo_ctl,
    BDMF_sgbe_onu_ieee_ae2_rx_fifo_delta,
    BDMF_sgbe_onu_ieee_ae2_tx_fifo_ctl,
    BDMF_sgbe_onu_ieee_ae2_tx_fifo_delta,
    BDMF_sgbe_onu_ieee_ae2_strobe_regs,
    BDMF_sgbe_onu_ieee_ae2_wordmode,
    BDMF_sgbe_onu_ieee_ae3_rst,
    BDMF_sgbe_onu_ieee_ae3_en,
    BDMF_sgbe_onu_ieee_ae3_clk_ctl,
    BDMF_sgbe_onu_ieee_ae3_rx_fifo_ctl,
    BDMF_sgbe_onu_ieee_ae3_rx_fifo_delta,
    BDMF_sgbe_onu_ieee_ae3_tx_fifo_ctl,
    BDMF_sgbe_onu_ieee_ae3_tx_fifo_delta,
    BDMF_sgbe_onu_ieee_ae3_strobe_regs,
    BDMF_sgbe_onu_ieee_ae3_wordmode,
    BDMF_sgbe_onu_ieee_ae_tx_tsc_clk_ctl,
};

typedef enum
{
    bdmf_address_sgbe_onu_spare,
    bdmf_address_sgbe_onu_sub_rstn,
    bdmf_address_sgbe_onu_sw_int_en,
    bdmf_address_sgbe_onu_int,
    bdmf_address_sgbe_onu_int_en,
    bdmf_address_sgbe_onu_gbox_epon_int,
    bdmf_address_sgbe_onu_gbox_epon_int_en,
    bdmf_address_sgbe_onu_gbox_ieee_int,
    bdmf_address_sgbe_onu_gbox_ieee_int_en,
    bdmf_address_sgbe_onu_epon_ah0_rst,
    bdmf_address_sgbe_onu_epon_ah0_en,
    bdmf_address_sgbe_onu_epon_ah0_clk_ctl,
    bdmf_address_sgbe_onu_epon_ah0_rx_fifo_ctl,
    bdmf_address_sgbe_onu_epon_ah0_rx_fifo_delta,
    bdmf_address_sgbe_onu_epon_ah0_tx_fifo_ctl,
    bdmf_address_sgbe_onu_epon_ah0_tx_fifo_delta,
    bdmf_address_sgbe_onu_epon_ah0_gbid_force,
    bdmf_address_sgbe_onu_epon_ah0_wordmode,
    bdmf_address_sgbe_onu_epon_ah0_rx_be_win,
    bdmf_address_sgbe_onu_epon_ah1_rst,
    bdmf_address_sgbe_onu_epon_ah1_en,
    bdmf_address_sgbe_onu_epon_ah1_clk_ctl,
    bdmf_address_sgbe_onu_epon_ah1_rx_fifo_ctl,
    bdmf_address_sgbe_onu_epon_ah1_rx_fifo_delta,
    bdmf_address_sgbe_onu_epon_ah1_tx_fifo_ctl,
    bdmf_address_sgbe_onu_epon_ah1_tx_fifo_delta,
    bdmf_address_sgbe_onu_epon_ah1_gbid_force,
    bdmf_address_sgbe_onu_epon_ah1_wordmode,
    bdmf_address_sgbe_onu_epon_ah1_rx_be_win,
    bdmf_address_sgbe_onu_epon_av0_rst,
    bdmf_address_sgbe_onu_epon_av0_en,
    bdmf_address_sgbe_onu_epon_av0_clk_ctl,
    bdmf_address_sgbe_onu_epon_av0_rx_fifo_ctl,
    bdmf_address_sgbe_onu_epon_av0_rx_fifo_delta,
    bdmf_address_sgbe_onu_epon_av0_tx_fifo_ctl,
    bdmf_address_sgbe_onu_epon_av0_tx_fifo_delta,
    bdmf_address_sgbe_onu_epon_av0_gbid_force,
    bdmf_address_sgbe_onu_epon_av0_rx_wordmode,
    bdmf_address_sgbe_onu_epon_av0_rx_be_win,
    bdmf_address_sgbe_onu_epon_av1_rst,
    bdmf_address_sgbe_onu_epon_av1_en,
    bdmf_address_sgbe_onu_epon_av1_clk_ctl,
    bdmf_address_sgbe_onu_epon_av1_rx_fifo_ctl,
    bdmf_address_sgbe_onu_epon_av1_rx_fifo_delta,
    bdmf_address_sgbe_onu_epon_av1_tx_fifo_ctl,
    bdmf_address_sgbe_onu_epon_av1_tx_fifo_delta,
    bdmf_address_sgbe_onu_epon_av1_gbid_force,
    bdmf_address_sgbe_onu_epon_av1_rx_wordmode,
    bdmf_address_sgbe_onu_epon_av1_rx_be_win,
    bdmf_address_sgbe_onu_epon_ca_rst,
    bdmf_address_sgbe_onu_epon_ca_en,
    bdmf_address_sgbe_onu_epon_ca_clk_ctl,
    bdmf_address_sgbe_onu_epon_ca_rx_fifo_ctl,
    bdmf_address_sgbe_onu_epon_ca_rx0_fifo_delta,
    bdmf_address_sgbe_onu_epon_ca_rx1_fifo_delta,
    bdmf_address_sgbe_onu_epon_ca_tx_fifo_ctl,
    bdmf_address_sgbe_onu_epon_ca_tx_fifo_delta,
    bdmf_address_sgbe_onu_epon_ca_gbid_force,
    bdmf_address_sgbe_onu_epon_ca_rx_wordmode,
    bdmf_address_sgbe_onu_epon_ca_rx0_be_win,
    bdmf_address_sgbe_onu_epon_ca_rx1_be_win,
    bdmf_address_sgbe_onu_epon_ca_rx_rd_ptr_start,
    bdmf_address_sgbe_onu_ieee_ae0_rst,
    bdmf_address_sgbe_onu_ieee_ae0_en,
    bdmf_address_sgbe_onu_ieee_ae0_clk_ctl,
    bdmf_address_sgbe_onu_ieee_ae0_rx_fifo_ctl,
    bdmf_address_sgbe_onu_ieee_ae0_rx_fifo_delta,
    bdmf_address_sgbe_onu_ieee_ae0_tx_fifo_ctl,
    bdmf_address_sgbe_onu_ieee_ae0_tx_fifo_delta,
    bdmf_address_sgbe_onu_ieee_ae0_strobe_regs,
    bdmf_address_sgbe_onu_ieee_ae0_wordmode,
    bdmf_address_sgbe_onu_ieee_ae1_rst,
    bdmf_address_sgbe_onu_ieee_ae1_en,
    bdmf_address_sgbe_onu_ieee_ae1_clk_ctl,
    bdmf_address_sgbe_onu_ieee_ae1_rx_fifo_ctl,
    bdmf_address_sgbe_onu_ieee_ae1_rx_fifo_delta,
    bdmf_address_sgbe_onu_ieee_ae1_tx_fifo_ctl,
    bdmf_address_sgbe_onu_ieee_ae1_tx_fifo_delta,
    bdmf_address_sgbe_onu_ieee_ae1_strobe_regs,
    bdmf_address_sgbe_onu_ieee_ae1_wordmode,
    bdmf_address_sgbe_onu_ieee_ae2_rst,
    bdmf_address_sgbe_onu_ieee_ae2_en,
    bdmf_address_sgbe_onu_ieee_ae2_clk_ctl,
    bdmf_address_sgbe_onu_ieee_ae2_rx_fifo_ctl,
    bdmf_address_sgbe_onu_ieee_ae2_rx_fifo_delta,
    bdmf_address_sgbe_onu_ieee_ae2_tx_fifo_ctl,
    bdmf_address_sgbe_onu_ieee_ae2_tx_fifo_delta,
    bdmf_address_sgbe_onu_ieee_ae2_strobe_regs,
    bdmf_address_sgbe_onu_ieee_ae2_wordmode,
    bdmf_address_sgbe_onu_ieee_ae3_rst,
    bdmf_address_sgbe_onu_ieee_ae3_en,
    bdmf_address_sgbe_onu_ieee_ae3_clk_ctl,
    bdmf_address_sgbe_onu_ieee_ae3_rx_fifo_ctl,
    bdmf_address_sgbe_onu_ieee_ae3_rx_fifo_delta,
    bdmf_address_sgbe_onu_ieee_ae3_tx_fifo_ctl,
    bdmf_address_sgbe_onu_ieee_ae3_tx_fifo_delta,
    bdmf_address_sgbe_onu_ieee_ae3_strobe_regs,
    bdmf_address_sgbe_onu_ieee_ae3_wordmode,
    bdmf_address_sgbe_onu_ieee_ae_tx_tsc_clk_ctl,
}
bdmf_address;

static int bcm_sgbe_onu_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_sgbe_onu_spare:
        err = ag_drv_sgbe_onu_sgbe_onu_spare_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_sub_rstn:
        err = ag_drv_sgbe_onu_sgbe_onu_sub_rstn_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_sw_int_en:
        err = ag_drv_sgbe_onu_sgbe_onu_sw_int_en_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_int:
        err = ag_drv_sgbe_onu_sgbe_onu_int_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_sgbe_onu_int_en:
        err = ag_drv_sgbe_onu_sgbe_onu_int_en_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_sgbe_onu_gbox_epon_int:
    {
        sgbe_onu_sgbe_onu_gbox_epon_int sgbe_onu_gbox_epon_int = { .sgbe_gbox_epon_ca_tx_fifo_ptr_col_int=parm[1].value.unumber, .sgbe_gbox_epon_ca_rx1_fifo_overflow_int=parm[2].value.unumber, .sgbe_gbox_epon_ca_rx0_fifo_overflow_int=parm[3].value.unumber, .sgbe_gbox_epon_av1_tx_fifo_ptr_col_int=parm[4].value.unumber, .sgbe_gbox_epon_av1_rx_fifo_overflow_int=parm[5].value.unumber, .sgbe_gbox_epon_av0_tx_fifo_ptr_col_int=parm[6].value.unumber, .sgbe_gbox_epon_av0_rx_fifo_overflow_int=parm[7].value.unumber, .sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int=parm[8].value.unumber, .sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int=parm[9].value.unumber, .sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int=parm[10].value.unumber, .sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int=parm[11].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_set(&sgbe_onu_gbox_epon_int);
        break;
    }
    case BDMF_sgbe_onu_gbox_epon_int_en:
    {
        sgbe_onu_sgbe_onu_gbox_epon_int_en sgbe_onu_gbox_epon_int_en = { .sgbe_gbox_epon_ca_tx_fifo_ptr_col_int_en=parm[1].value.unumber, .sgbe_gbox_epon_ca_rx1_fifo_overflow_int_en=parm[2].value.unumber, .sgbe_gbox_epon_ca_rx0_fifo_overflow_int_en=parm[3].value.unumber, .sgbe_gbox_epon_av1_tx_fifo_ptr_col_int_en=parm[4].value.unumber, .sgbe_gbox_epon_av1_rx_fifo_overflow_int_en=parm[5].value.unumber, .sgbe_gbox_epon_av0_tx_fifo_ptr_col_int_en=parm[6].value.unumber, .sgbe_gbox_epon_av0_rx_fifo_overflow_int_en=parm[7].value.unumber, .sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int_en=parm[8].value.unumber, .sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int_en=parm[9].value.unumber, .sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int_en=parm[10].value.unumber, .sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int_en=parm[11].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_en_set(&sgbe_onu_gbox_epon_int_en);
        break;
    }
    case BDMF_sgbe_onu_gbox_ieee_int:
    {
        sgbe_onu_sgbe_onu_gbox_ieee_int sgbe_onu_gbox_ieee_int = { .sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int=parm[1].value.unumber, .sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int=parm[2].value.unumber, .sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int=parm[3].value.unumber, .sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int=parm[4].value.unumber, .sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int=parm[5].value.unumber, .sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int=parm[6].value.unumber, .sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int=parm[7].value.unumber, .sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int=parm[8].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_set(&sgbe_onu_gbox_ieee_int);
        break;
    }
    case BDMF_sgbe_onu_gbox_ieee_int_en:
    {
        sgbe_onu_sgbe_onu_gbox_ieee_int_en sgbe_onu_gbox_ieee_int_en = { .sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int_en=parm[1].value.unumber, .sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int_en=parm[2].value.unumber, .sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int_en=parm[3].value.unumber, .sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int_en=parm[4].value.unumber, .sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int_en=parm[5].value.unumber, .sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int_en=parm[6].value.unumber, .sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int_en=parm[7].value.unumber, .sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int_en=parm[8].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_en_set(&sgbe_onu_gbox_ieee_int_en);
        break;
    }
    case BDMF_sgbe_onu_epon_ah0_rst:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rst_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ah0_en:
    {
        sgbe_onu_sgbe_onu_epon_ah0_en sgbe_onu_epon_ah0_en = { .cfg_sgbe_gbox_epon_ah0_ca_onu_mode=parm[1].value.unumber, .cfg_sgbe_gbox_epon_ah0_rx_tdmr_restart_en=parm[2].value.unumber, .cfg_sgbe_gbox_epon_ah0_rx_mux_selected=parm[3].value.unumber, .cfg_sgbe_gbox_epon_ah0_rx_use_mux_selected=parm[4].value.unumber, .cfg_sgbe_gbox_epon_ah0_rx_use_burst_en=parm[5].value.unumber, .cfg_sgbe_gbox_epon_ah0_rx_2p5g_ae_en=parm[6].value.unumber, .cfg_sgbe_gbox_epon_ah0_tx_2p5g_ae_en=parm[7].value.unumber, .cfg_sgbe_gbox_epon_ah0_tx_2g_en=parm[8].value.unumber, .cfg_sgbe_gbox_epon_ah0_strobe_en=parm[9].value.unumber, .cfg_sgbe_gbox_epon_ah0_tx_en=parm[10].value.unumber, .cfg_sgbe_gbox_epon_ah0_rx_en=parm[11].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_en_set(&sgbe_onu_epon_ah0_en);
        break;
    }
    case BDMF_sgbe_onu_epon_ah0_clk_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_clk_ctl_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ah0_rx_fifo_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_fifo_ctl_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ah0_tx_fifo_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_tx_fifo_ctl_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ah0_gbid_force:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_gbid_force_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ah0_wordmode:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_wordmode_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ah0_rx_be_win:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_be_win_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ah1_rst:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rst_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ah1_en:
    {
        sgbe_onu_sgbe_onu_epon_ah1_en sgbe_onu_epon_ah1_en = { .cfg_sgbe_gbox_epon_ah1_ca_onu_mode=parm[1].value.unumber, .cfg_sgbe_gbox_epon_ah1_rx_tdmr_restart_en=parm[2].value.unumber, .cfg_sgbe_gbox_epon_ah1_rx_mux_selected=parm[3].value.unumber, .cfg_sgbe_gbox_epon_ah1_rx_use_mux_selected=parm[4].value.unumber, .cfg_sgbe_gbox_epon_ah1_rx_use_burst_en=parm[5].value.unumber, .cfg_sgbe_gbox_epon_ah1_rx_2p5g_ae_en=parm[6].value.unumber, .cfg_sgbe_gbox_epon_ah1_tx_2p5g_ae_en=parm[7].value.unumber, .cfg_sgbe_gbox_epon_ah1_tx_2g_en=parm[8].value.unumber, .cfg_sgbe_gbox_epon_ah1_strobe_en=parm[9].value.unumber, .cfg_sgbe_gbox_epon_ah1_tx_en=parm[10].value.unumber, .cfg_sgbe_gbox_epon_ah1_rx_en=parm[11].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_en_set(&sgbe_onu_epon_ah1_en);
        break;
    }
    case BDMF_sgbe_onu_epon_ah1_clk_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_clk_ctl_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ah1_rx_fifo_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_fifo_ctl_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ah1_tx_fifo_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_tx_fifo_ctl_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ah1_gbid_force:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_gbid_force_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ah1_wordmode:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_wordmode_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ah1_rx_be_win:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_be_win_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_av0_rst:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_rst_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_av0_en:
    {
        sgbe_onu_sgbe_onu_epon_av0_en sgbe_onu_epon_av0_en = { .cfg_sgbe_gbox_epon_av0_rx_tdmr_restart_en=parm[1].value.unumber, .cfg_sgbe_gbox_epon_av0_rx_mux_selected=parm[2].value.unumber, .cfg_sgbe_gbox_epon_av0_rx_use_mux_selected=parm[3].value.unumber, .cfg_sgbe_gbox_epon_av0_rx_use_burst_en=parm[4].value.unumber, .cfg_sgbe_gbox_epon_av0_strobe_en=parm[5].value.unumber, .cfg_sgbe_gbox_epon_av0_tx_en=parm[6].value.unumber, .cfg_sgbe_gbox_epon_av0_rx_en=parm[7].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_en_set(&sgbe_onu_epon_av0_en);
        break;
    }
    case BDMF_sgbe_onu_epon_av0_clk_ctl:
    {
        sgbe_onu_sgbe_onu_epon_av0_clk_ctl sgbe_onu_epon_av0_clk_ctl = { .cfg_sgbe_gbox_epon_av0_cken_mac_clk=parm[1].value.unumber, .cfg_sgbe_gbox_epon_av0_cken_rx_clk1=parm[2].value.unumber, .cfg_sgbe_gbox_epon_av0_cken_tx_clk1=parm[3].value.unumber, .cfg_sgbe_gbox_epon_av0_clk644_sel=parm[4].value.unumber, .cfg_sgbe_gbox_epon_av0_div4_rstn=parm[5].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_clk_ctl_set(&sgbe_onu_epon_av0_clk_ctl);
        break;
    }
    case BDMF_sgbe_onu_epon_av0_rx_fifo_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_fifo_ctl_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_av0_tx_fifo_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_tx_fifo_ctl_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_av0_gbid_force:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_gbid_force_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_av0_rx_wordmode:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_wordmode_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_av0_rx_be_win:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_be_win_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_av1_rst:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_rst_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_av1_en:
    {
        sgbe_onu_sgbe_onu_epon_av1_en sgbe_onu_epon_av1_en = { .cfg_sgbe_gbox_epon_av1_rx_tdmr_restart_en=parm[1].value.unumber, .cfg_sgbe_gbox_epon_av1_rx_mux_selected=parm[2].value.unumber, .cfg_sgbe_gbox_epon_av1_rx_use_mux_selected=parm[3].value.unumber, .cfg_sgbe_gbox_epon_av1_rx_use_burst_en=parm[4].value.unumber, .cfg_sgbe_gbox_epon_av1_strobe_en=parm[5].value.unumber, .cfg_sgbe_gbox_epon_av1_tx_en=parm[6].value.unumber, .cfg_sgbe_gbox_epon_av1_rx_en=parm[7].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_en_set(&sgbe_onu_epon_av1_en);
        break;
    }
    case BDMF_sgbe_onu_epon_av1_clk_ctl:
    {
        sgbe_onu_sgbe_onu_epon_av1_clk_ctl sgbe_onu_epon_av1_clk_ctl = { .cfg_sgbe_gbox_epon_av1_cken_mac_clk=parm[1].value.unumber, .cfg_sgbe_gbox_epon_av1_cken_rx_clk1=parm[2].value.unumber, .cfg_sgbe_gbox_epon_av1_cken_tx_clk1=parm[3].value.unumber, .cfg_sgbe_gbox_epon_av1_clk644_sel=parm[4].value.unumber, .cfg_sgbe_gbox_epon_av1_div4_rstn=parm[5].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_clk_ctl_set(&sgbe_onu_epon_av1_clk_ctl);
        break;
    }
    case BDMF_sgbe_onu_epon_av1_rx_fifo_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_fifo_ctl_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_av1_tx_fifo_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_tx_fifo_ctl_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_av1_gbid_force:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_gbid_force_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_av1_rx_wordmode:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_wordmode_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_av1_rx_be_win:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_be_win_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ca_rst:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_rst_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ca_en:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_en_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ca_clk_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_clk_ctl_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ca_rx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_epon_ca_rx_fifo_ctl sgbe_onu_epon_ca_rx_fifo_ctl = { .cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_overflow_en=parm[1].value.unumber, .cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_overflow_en=parm[2].value.unumber, .cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_we_for_flush=parm[3].value.unumber, .cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_we_for_flush=parm[4].value.unumber, .cfg_sgbe_gbox_epon_ca_rx1_rate_force_val=parm[5].value.unumber, .cfg_sgbe_gbox_epon_ca_rx1_rate_force_en=parm[6].value.unumber, .cfg_sgbe_gbox_epon_ca_rx0_rate_force_val=parm[7].value.unumber, .cfg_sgbe_gbox_epon_ca_rx0_rate_force_en=parm[8].value.unumber, .cfg_sgbe_gbox_epon_ca_rx1_mux_selected=parm[9].value.unumber, .cfg_sgbe_gbox_epon_ca_rx1_use_mux_selected=parm[10].value.unumber, .cfg_sgbe_gbox_epon_ca_rx1_use_burst_en=parm[11].value.unumber, .cfg_sgbe_gbox_epon_ca_rx0_mux_selected=parm[12].value.unumber, .cfg_sgbe_gbox_epon_ca_rx0_use_mux_selected=parm[13].value.unumber, .cfg_sgbe_gbox_epon_ca_rx0_use_burst_en=parm[14].value.unumber, .cfg_sgbe_gbox_epon_ca_rx_force_select_val=parm[15].value.unumber, .cfg_sgbe_gbox_epon_ca_rx_force_select_en=parm[16].value.unumber, .cfg_sgbe_gbox_epon_ca_tx2rx_loop_en=parm[17].value.unumber, .cfg_sgbe_gbox_epon_ca_valid_wait=parm[18].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_fifo_ctl_set(&sgbe_onu_epon_ca_rx_fifo_ctl);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_tx_fifo_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_tx_fifo_ctl_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ca_gbid_force:
    {
        sgbe_onu_sgbe_onu_epon_ca_gbid_force sgbe_onu_epon_ca_gbid_force = { .cfg_sgbe_gbox_epon_ca_25g_gbid=parm[1].value.unumber, .cfg_sgbe_gbox_epon_ca_10g_gbid=parm[2].value.unumber, .cfg_sgbe_gbox_epon_ca_gbid_force_sel=parm[3].value.unumber, .cfg_sgbe_gbox_epon_ca_gbid_force=parm[4].value.unumber, .cfg_sgbe_gbox_epon_ca_gbid_en=parm[5].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_gbid_force_set(&sgbe_onu_epon_ca_gbid_force);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_rx_wordmode:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_wordmode_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ca_rx0_be_win:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx0_be_win_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ca_rx1_be_win:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx1_be_win_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_epon_ca_rx_rd_ptr_start:
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_rd_ptr_start_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_sgbe_onu_ieee_ae0_rst:
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rst_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_ieee_ae0_en:
    {
        sgbe_onu_sgbe_onu_ieee_ae0_en sgbe_onu_ieee_ae0_en = { .cfg_sgbe_gbox_ieee_ae0_tx_os_mode=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae0_tx_16b40b=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae0_rx_mode=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae0_tx2rx_loop=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae0_strobe_en=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae0_tx_en=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae0_rx_en=parm[7].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_en_set(&sgbe_onu_ieee_ae0_en);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae0_clk_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_clk_ctl_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_sgbe_onu_ieee_ae0_rx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_ctl sgbe_onu_ieee_ae0_rx_fifo_ctl = { .cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_adv=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_rtd=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_adv=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_rtd=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_adv=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_rtd=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae0_rx_fifo_off_ld=parm[7].value.unumber, .cfg_sgbe_gbox_ieee_ae0_rx_fifo_off=parm[8].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_ctl_set(&sgbe_onu_ieee_ae0_rx_fifo_ctl);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae0_tx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_ctl sgbe_onu_ieee_ae0_tx_fifo_ctl = { .cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_adv=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_rtd=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_adv=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_rtd=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_adv=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_rtd=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae0_tx_fifo_off_ld=parm[7].value.unumber, .cfg_sgbe_gbox_ieee_ae0_tx_fifo_off=parm[8].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_ctl_set(&sgbe_onu_ieee_ae0_tx_fifo_ctl);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae0_strobe_regs:
    {
        sgbe_onu_sgbe_onu_ieee_ae0_strobe_regs sgbe_onu_ieee_ae0_strobe_regs = { .cfg_sgbe_gbox_ieee_ae0_onu_id=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae0_gbid=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae0_rate=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae0_unassign=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae0_cdr=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae0_rssi=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae0_stat=parm[7].value.unumber, .cfg_sgbe_gbox_ieee_ae0_ranging=parm[8].value.unumber, .cfg_sgbe_gbox_ieee_ae0_burst_en=parm[9].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_strobe_regs_set(&sgbe_onu_ieee_ae0_strobe_regs);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae0_wordmode:
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_wordmode_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_ieee_ae1_rst:
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rst_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_ieee_ae1_en:
    {
        sgbe_onu_sgbe_onu_ieee_ae1_en sgbe_onu_ieee_ae1_en = { .cfg_sgbe_gbox_ieee_ae1_tx_os_mode=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae1_tx_16b40b=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae1_rx_mode=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae1_tx2rx_loop=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae1_strobe_en=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae1_tx_en=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae1_rx_en=parm[7].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_en_set(&sgbe_onu_ieee_ae1_en);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae1_clk_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_clk_ctl_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_sgbe_onu_ieee_ae1_rx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_ctl sgbe_onu_ieee_ae1_rx_fifo_ctl = { .cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_adv=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_rtd=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_adv=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_rtd=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_adv=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_rtd=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae1_rx_fifo_off_ld=parm[7].value.unumber, .cfg_sgbe_gbox_ieee_ae1_rx_fifo_off=parm[8].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_ctl_set(&sgbe_onu_ieee_ae1_rx_fifo_ctl);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae1_tx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_ctl sgbe_onu_ieee_ae1_tx_fifo_ctl = { .cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_adv=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_rtd=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_adv=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_rtd=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_adv=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_rtd=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae1_tx_fifo_off_ld=parm[7].value.unumber, .cfg_sgbe_gbox_ieee_ae1_tx_fifo_off=parm[8].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_ctl_set(&sgbe_onu_ieee_ae1_tx_fifo_ctl);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae1_strobe_regs:
    {
        sgbe_onu_sgbe_onu_ieee_ae1_strobe_regs sgbe_onu_ieee_ae1_strobe_regs = { .cfg_sgbe_gbox_ieee_ae1_onu_id=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae1_gbid=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae1_rate=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae1_unassign=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae1_cdr=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae1_rssi=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae1_stat=parm[7].value.unumber, .cfg_sgbe_gbox_ieee_ae1_ranging=parm[8].value.unumber, .cfg_sgbe_gbox_ieee_ae1_burst_en=parm[9].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_strobe_regs_set(&sgbe_onu_ieee_ae1_strobe_regs);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae1_wordmode:
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_wordmode_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_ieee_ae2_rst:
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rst_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_ieee_ae2_en:
    {
        sgbe_onu_sgbe_onu_ieee_ae2_en sgbe_onu_ieee_ae2_en = { .cfg_sgbe_gbox_ieee_ae2_tx_os_mode=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae2_tx_16b40b=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae2_rx_mode=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae2_tx2rx_loop=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae2_strobe_en=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae2_tx_en=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae2_rx_en=parm[7].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_en_set(&sgbe_onu_ieee_ae2_en);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae2_clk_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_clk_ctl_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_sgbe_onu_ieee_ae2_rx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_ctl sgbe_onu_ieee_ae2_rx_fifo_ctl = { .cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_adv=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_rtd=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_adv=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_rtd=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_adv=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_rtd=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae2_rx_fifo_off_ld=parm[7].value.unumber, .cfg_sgbe_gbox_ieee_ae2_rx_fifo_off=parm[8].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_ctl_set(&sgbe_onu_ieee_ae2_rx_fifo_ctl);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae2_tx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_ctl sgbe_onu_ieee_ae2_tx_fifo_ctl = { .cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_adv=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_rtd=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_adv=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_rtd=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_adv=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_rtd=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae2_tx_fifo_off_ld=parm[7].value.unumber, .cfg_sgbe_gbox_ieee_ae2_tx_fifo_off=parm[8].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_ctl_set(&sgbe_onu_ieee_ae2_tx_fifo_ctl);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae2_strobe_regs:
    {
        sgbe_onu_sgbe_onu_ieee_ae2_strobe_regs sgbe_onu_ieee_ae2_strobe_regs = { .cfg_sgbe_gbox_ieee_ae2_onu_id=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae2_gbid=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae2_rate=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae2_unassign=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae2_cdr=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae2_rssi=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae2_stat=parm[7].value.unumber, .cfg_sgbe_gbox_ieee_ae2_ranging=parm[8].value.unumber, .cfg_sgbe_gbox_ieee_ae2_burst_en=parm[9].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_strobe_regs_set(&sgbe_onu_ieee_ae2_strobe_regs);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae2_wordmode:
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_wordmode_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_ieee_ae3_rst:
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rst_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_ieee_ae3_en:
    {
        sgbe_onu_sgbe_onu_ieee_ae3_en sgbe_onu_ieee_ae3_en = { .cfg_sgbe_gbox_ieee_ae3_tx_os_mode=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae3_tx_16b40b=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae3_rx_mode=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae3_tx2rx_loop=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae3_strobe_en=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae3_tx_en=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae3_rx_en=parm[7].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_en_set(&sgbe_onu_ieee_ae3_en);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae3_clk_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_clk_ctl_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_sgbe_onu_ieee_ae3_rx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_ctl sgbe_onu_ieee_ae3_rx_fifo_ctl = { .cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_adv=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_rtd=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_adv=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_rtd=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_adv=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_rtd=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae3_rx_fifo_off_ld=parm[7].value.unumber, .cfg_sgbe_gbox_ieee_ae3_rx_fifo_off=parm[8].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_ctl_set(&sgbe_onu_ieee_ae3_rx_fifo_ctl);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae3_tx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_ctl sgbe_onu_ieee_ae3_tx_fifo_ctl = { .cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_adv=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_rtd=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_adv=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_rtd=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_adv=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_rtd=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae3_tx_fifo_off_ld=parm[7].value.unumber, .cfg_sgbe_gbox_ieee_ae3_tx_fifo_off=parm[8].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_ctl_set(&sgbe_onu_ieee_ae3_tx_fifo_ctl);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae3_strobe_regs:
    {
        sgbe_onu_sgbe_onu_ieee_ae3_strobe_regs sgbe_onu_ieee_ae3_strobe_regs = { .cfg_sgbe_gbox_ieee_ae3_onu_id=parm[1].value.unumber, .cfg_sgbe_gbox_ieee_ae3_gbid=parm[2].value.unumber, .cfg_sgbe_gbox_ieee_ae3_rate=parm[3].value.unumber, .cfg_sgbe_gbox_ieee_ae3_unassign=parm[4].value.unumber, .cfg_sgbe_gbox_ieee_ae3_cdr=parm[5].value.unumber, .cfg_sgbe_gbox_ieee_ae3_rssi=parm[6].value.unumber, .cfg_sgbe_gbox_ieee_ae3_stat=parm[7].value.unumber, .cfg_sgbe_gbox_ieee_ae3_ranging=parm[8].value.unumber, .cfg_sgbe_gbox_ieee_ae3_burst_en=parm[9].value.unumber};
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_strobe_regs_set(&sgbe_onu_ieee_ae3_strobe_regs);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae3_wordmode:
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_wordmode_set(parm[1].value.unumber);
        break;
    case BDMF_sgbe_onu_ieee_ae_tx_tsc_clk_ctl:
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae_tx_tsc_clk_ctl_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_sgbe_onu_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_sgbe_onu_spare:
    {
        uint32_t cfg_sgbe_top_spare_regs;
        err = ag_drv_sgbe_onu_sgbe_onu_spare_get(&cfg_sgbe_top_spare_regs);
        bdmf_session_print(session, "cfg_sgbe_top_spare_regs = %u = 0x%x\n", cfg_sgbe_top_spare_regs, cfg_sgbe_top_spare_regs);
        break;
    }
    case BDMF_sgbe_onu_sub_rstn:
    {
        bdmf_boolean cfg_sgbe_switch_regs_rstn;
        err = ag_drv_sgbe_onu_sgbe_onu_sub_rstn_get(&cfg_sgbe_switch_regs_rstn);
        bdmf_session_print(session, "cfg_sgbe_switch_regs_rstn = %u = 0x%x\n", cfg_sgbe_switch_regs_rstn, cfg_sgbe_switch_regs_rstn);
        break;
    }
    case BDMF_sgbe_onu_sw_int_en:
    {
        bdmf_boolean cfg_sgbe_top_sw_int;
        err = ag_drv_sgbe_onu_sgbe_onu_sw_int_en_get(&cfg_sgbe_top_sw_int);
        bdmf_session_print(session, "cfg_sgbe_top_sw_int = %u = 0x%x\n", cfg_sgbe_top_sw_int, cfg_sgbe_top_sw_int);
        break;
    }
    case BDMF_sgbe_onu_int:
    {
        bdmf_boolean sgbe_switch_int;
        bdmf_boolean sgbe_top_ack_timeout_int;
        bdmf_boolean sgbe_top_regs_err_int;
        bdmf_boolean sgbe_top_sw_int;
        err = ag_drv_sgbe_onu_sgbe_onu_int_get(&sgbe_switch_int, &sgbe_top_ack_timeout_int, &sgbe_top_regs_err_int, &sgbe_top_sw_int);
        bdmf_session_print(session, "sgbe_switch_int = %u = 0x%x\n", sgbe_switch_int, sgbe_switch_int);
        bdmf_session_print(session, "sgbe_top_ack_timeout_int = %u = 0x%x\n", sgbe_top_ack_timeout_int, sgbe_top_ack_timeout_int);
        bdmf_session_print(session, "sgbe_top_regs_err_int = %u = 0x%x\n", sgbe_top_regs_err_int, sgbe_top_regs_err_int);
        bdmf_session_print(session, "sgbe_top_sw_int = %u = 0x%x\n", sgbe_top_sw_int, sgbe_top_sw_int);
        break;
    }
    case BDMF_sgbe_onu_int_en:
    {
        bdmf_boolean sgbe_switch_int_en;
        bdmf_boolean sgbe_top_ack_timeout_int_en;
        bdmf_boolean sgbe_top_regs_err_int_en;
        bdmf_boolean sgbe_top_sw_int_en;
        err = ag_drv_sgbe_onu_sgbe_onu_int_en_get(&sgbe_switch_int_en, &sgbe_top_ack_timeout_int_en, &sgbe_top_regs_err_int_en, &sgbe_top_sw_int_en);
        bdmf_session_print(session, "sgbe_switch_int_en = %u = 0x%x\n", sgbe_switch_int_en, sgbe_switch_int_en);
        bdmf_session_print(session, "sgbe_top_ack_timeout_int_en = %u = 0x%x\n", sgbe_top_ack_timeout_int_en, sgbe_top_ack_timeout_int_en);
        bdmf_session_print(session, "sgbe_top_regs_err_int_en = %u = 0x%x\n", sgbe_top_regs_err_int_en, sgbe_top_regs_err_int_en);
        bdmf_session_print(session, "sgbe_top_sw_int_en = %u = 0x%x\n", sgbe_top_sw_int_en, sgbe_top_sw_int_en);
        break;
    }
    case BDMF_sgbe_onu_gbox_epon_int:
    {
        sgbe_onu_sgbe_onu_gbox_epon_int sgbe_onu_gbox_epon_int;
        err = ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_get(&sgbe_onu_gbox_epon_int);
        bdmf_session_print(session, "sgbe_gbox_epon_ca_tx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_tx_fifo_ptr_col_int);
        bdmf_session_print(session, "sgbe_gbox_epon_ca_rx1_fifo_overflow_int = %u = 0x%x\n", sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_rx1_fifo_overflow_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_rx1_fifo_overflow_int);
        bdmf_session_print(session, "sgbe_gbox_epon_ca_rx0_fifo_overflow_int = %u = 0x%x\n", sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_rx0_fifo_overflow_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_rx0_fifo_overflow_int);
        bdmf_session_print(session, "sgbe_gbox_epon_av1_tx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av1_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av1_tx_fifo_ptr_col_int);
        bdmf_session_print(session, "sgbe_gbox_epon_av1_rx_fifo_overflow_int = %u = 0x%x\n", sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av1_rx_fifo_overflow_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av1_rx_fifo_overflow_int);
        bdmf_session_print(session, "sgbe_gbox_epon_av0_tx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av0_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av0_tx_fifo_ptr_col_int);
        bdmf_session_print(session, "sgbe_gbox_epon_av0_rx_fifo_overflow_int = %u = 0x%x\n", sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av0_rx_fifo_overflow_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av0_rx_fifo_overflow_int);
        bdmf_session_print(session, "sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int);
        bdmf_session_print(session, "sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int);
        bdmf_session_print(session, "sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int);
        bdmf_session_print(session, "sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int);
        break;
    }
    case BDMF_sgbe_onu_gbox_epon_int_en:
    {
        sgbe_onu_sgbe_onu_gbox_epon_int_en sgbe_onu_gbox_epon_int_en;
        err = ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_en_get(&sgbe_onu_gbox_epon_int_en);
        bdmf_session_print(session, "sgbe_gbox_epon_ca_tx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_tx_fifo_ptr_col_int_en);
        bdmf_session_print(session, "sgbe_gbox_epon_ca_rx1_fifo_overflow_int_en = %u = 0x%x\n", sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_rx1_fifo_overflow_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_rx1_fifo_overflow_int_en);
        bdmf_session_print(session, "sgbe_gbox_epon_ca_rx0_fifo_overflow_int_en = %u = 0x%x\n", sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_rx0_fifo_overflow_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_rx0_fifo_overflow_int_en);
        bdmf_session_print(session, "sgbe_gbox_epon_av1_tx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av1_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av1_tx_fifo_ptr_col_int_en);
        bdmf_session_print(session, "sgbe_gbox_epon_av1_rx_fifo_overflow_int_en = %u = 0x%x\n", sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av1_rx_fifo_overflow_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av1_rx_fifo_overflow_int_en);
        bdmf_session_print(session, "sgbe_gbox_epon_av0_tx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av0_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av0_tx_fifo_ptr_col_int_en);
        bdmf_session_print(session, "sgbe_gbox_epon_av0_rx_fifo_overflow_int_en = %u = 0x%x\n", sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av0_rx_fifo_overflow_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av0_rx_fifo_overflow_int_en);
        bdmf_session_print(session, "sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int_en);
        bdmf_session_print(session, "sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int_en);
        bdmf_session_print(session, "sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int_en);
        bdmf_session_print(session, "sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int_en);
        break;
    }
    case BDMF_sgbe_onu_gbox_ieee_int:
    {
        sgbe_onu_sgbe_onu_gbox_ieee_int sgbe_onu_gbox_ieee_int;
        err = ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_get(&sgbe_onu_gbox_ieee_int);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int = %u = 0x%x\n", sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int);
        break;
    }
    case BDMF_sgbe_onu_gbox_ieee_int_en:
    {
        sgbe_onu_sgbe_onu_gbox_ieee_int_en sgbe_onu_gbox_ieee_int_en;
        err = ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_en_get(&sgbe_onu_gbox_ieee_int_en);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int_en);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int_en);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int_en);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int_en);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int_en);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int_en);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int_en);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int_en = %u = 0x%x\n", sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int_en);
        break;
    }
    case BDMF_sgbe_onu_epon_ah0_rst:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah0_rstn;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rst_get(&cfg_sgbe_gbox_epon_ah0_rstn);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_rstn = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah0_rstn, cfg_sgbe_gbox_epon_ah0_rstn);
        break;
    }
    case BDMF_sgbe_onu_epon_ah0_en:
    {
        sgbe_onu_sgbe_onu_epon_ah0_en sgbe_onu_epon_ah0_en;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_en_get(&sgbe_onu_epon_ah0_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_ca_onu_mode = %u = 0x%x\n", sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_ca_onu_mode, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_ca_onu_mode);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_rx_tdmr_restart_en = %u = 0x%x\n", sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_tdmr_restart_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_tdmr_restart_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_rx_mux_selected = %u = 0x%x\n", sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_mux_selected, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_mux_selected);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_rx_use_mux_selected = %u = 0x%x\n", sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_use_mux_selected, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_use_mux_selected);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_rx_use_burst_en = %u = 0x%x\n", sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_use_burst_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_use_burst_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_rx_2p5g_ae_en = %u = 0x%x\n", sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_2p5g_ae_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_2p5g_ae_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_tx_2p5g_ae_en = %u = 0x%x\n", sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_2p5g_ae_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_2p5g_ae_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_tx_2g_en = %u = 0x%x\n", sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_2g_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_2g_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_strobe_en = %u = 0x%x\n", sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_strobe_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_strobe_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_tx_en = %u = 0x%x\n", sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_rx_en = %u = 0x%x\n", sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_en);
        break;
    }
    case BDMF_sgbe_onu_epon_ah0_clk_ctl:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah0_cken_mac_clk;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_clk_ctl_get(&cfg_sgbe_gbox_epon_ah0_cken_mac_clk);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_cken_mac_clk = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah0_cken_mac_clk, cfg_sgbe_gbox_epon_ah0_cken_mac_clk);
        break;
    }
    case BDMF_sgbe_onu_epon_ah0_rx_fifo_ctl:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld;
        uint8_t cfg_sgbe_gbox_epon_ah0_rx_fifo_off;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_fifo_ctl_get(&cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld, &cfg_sgbe_gbox_epon_ah0_rx_fifo_off);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld, cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_rx_fifo_off = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah0_rx_fifo_off, cfg_sgbe_gbox_epon_ah0_rx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_epon_ah0_rx_fifo_delta:
    {
        uint8_t sgbe_gbox_epon_ah0_rx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_fifo_delta_get(&sgbe_gbox_epon_ah0_rx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_epon_ah0_rx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_epon_ah0_rx_fifo_ptr_delta, sgbe_gbox_epon_ah0_rx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_epon_ah0_tx_fifo_ctl:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld;
        uint8_t cfg_sgbe_gbox_epon_ah0_tx_fifo_off;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_tx_fifo_ctl_get(&cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld, &cfg_sgbe_gbox_epon_ah0_tx_fifo_off);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld, cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_tx_fifo_off = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah0_tx_fifo_off, cfg_sgbe_gbox_epon_ah0_tx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_epon_ah0_tx_fifo_delta:
    {
        uint8_t sgbe_gbox_epon_ah0_tx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_tx_fifo_delta_get(&sgbe_gbox_epon_ah0_tx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_epon_ah0_tx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_epon_ah0_tx_fifo_ptr_delta, sgbe_gbox_epon_ah0_tx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_epon_ah0_gbid_force:
    {
        uint8_t cfg_sgbe_gbox_epon_ah0_gbid;
        bdmf_boolean cfg_sgbe_gbox_epon_ah0_gbid_en;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_gbid_force_get(&cfg_sgbe_gbox_epon_ah0_gbid, &cfg_sgbe_gbox_epon_ah0_gbid_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_gbid = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah0_gbid, cfg_sgbe_gbox_epon_ah0_gbid);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_gbid_en = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah0_gbid_en, cfg_sgbe_gbox_epon_ah0_gbid_en);
        break;
    }
    case BDMF_sgbe_onu_epon_ah0_wordmode:
    {
        uint8_t cfg_sgbe_gbox_epon_ah0_rx_wordmode;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_wordmode_get(&cfg_sgbe_gbox_epon_ah0_rx_wordmode);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_rx_wordmode = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah0_rx_wordmode, cfg_sgbe_gbox_epon_ah0_rx_wordmode);
        break;
    }
    case BDMF_sgbe_onu_epon_ah0_rx_be_win:
    {
        uint16_t cfg_sgbe_gbox_epon_ah0_rx_be_win_siz;
        uint16_t cfg_sgbe_gbox_epon_ah0_rx_be_win_del;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_be_win_get(&cfg_sgbe_gbox_epon_ah0_rx_be_win_siz, &cfg_sgbe_gbox_epon_ah0_rx_be_win_del);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_rx_be_win_siz = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah0_rx_be_win_siz, cfg_sgbe_gbox_epon_ah0_rx_be_win_siz);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah0_rx_be_win_del = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah0_rx_be_win_del, cfg_sgbe_gbox_epon_ah0_rx_be_win_del);
        break;
    }
    case BDMF_sgbe_onu_epon_ah1_rst:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah1_rstn;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rst_get(&cfg_sgbe_gbox_epon_ah1_rstn);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_rstn = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah1_rstn, cfg_sgbe_gbox_epon_ah1_rstn);
        break;
    }
    case BDMF_sgbe_onu_epon_ah1_en:
    {
        sgbe_onu_sgbe_onu_epon_ah1_en sgbe_onu_epon_ah1_en;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_en_get(&sgbe_onu_epon_ah1_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_ca_onu_mode = %u = 0x%x\n", sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_ca_onu_mode, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_ca_onu_mode);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_rx_tdmr_restart_en = %u = 0x%x\n", sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_tdmr_restart_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_tdmr_restart_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_rx_mux_selected = %u = 0x%x\n", sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_mux_selected, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_mux_selected);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_rx_use_mux_selected = %u = 0x%x\n", sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_use_mux_selected, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_use_mux_selected);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_rx_use_burst_en = %u = 0x%x\n", sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_use_burst_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_use_burst_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_rx_2p5g_ae_en = %u = 0x%x\n", sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_2p5g_ae_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_2p5g_ae_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_tx_2p5g_ae_en = %u = 0x%x\n", sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_2p5g_ae_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_2p5g_ae_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_tx_2g_en = %u = 0x%x\n", sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_2g_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_2g_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_strobe_en = %u = 0x%x\n", sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_strobe_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_strobe_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_tx_en = %u = 0x%x\n", sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_rx_en = %u = 0x%x\n", sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_en);
        break;
    }
    case BDMF_sgbe_onu_epon_ah1_clk_ctl:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah1_cken_mac_clk;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_clk_ctl_get(&cfg_sgbe_gbox_epon_ah1_cken_mac_clk);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_cken_mac_clk = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah1_cken_mac_clk, cfg_sgbe_gbox_epon_ah1_cken_mac_clk);
        break;
    }
    case BDMF_sgbe_onu_epon_ah1_rx_fifo_ctl:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld;
        uint8_t cfg_sgbe_gbox_epon_ah1_rx_fifo_off;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_fifo_ctl_get(&cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld, &cfg_sgbe_gbox_epon_ah1_rx_fifo_off);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld, cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_rx_fifo_off = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah1_rx_fifo_off, cfg_sgbe_gbox_epon_ah1_rx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_epon_ah1_rx_fifo_delta:
    {
        uint8_t sgbe_gbox_epon_ah1_rx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_fifo_delta_get(&sgbe_gbox_epon_ah1_rx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_epon_ah1_rx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_epon_ah1_rx_fifo_ptr_delta, sgbe_gbox_epon_ah1_rx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_epon_ah1_tx_fifo_ctl:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld;
        uint8_t cfg_sgbe_gbox_epon_ah1_tx_fifo_off;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_tx_fifo_ctl_get(&cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld, &cfg_sgbe_gbox_epon_ah1_tx_fifo_off);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld, cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_tx_fifo_off = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah1_tx_fifo_off, cfg_sgbe_gbox_epon_ah1_tx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_epon_ah1_tx_fifo_delta:
    {
        uint8_t sgbe_gbox_epon_ah1_tx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_tx_fifo_delta_get(&sgbe_gbox_epon_ah1_tx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_epon_ah1_tx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_epon_ah1_tx_fifo_ptr_delta, sgbe_gbox_epon_ah1_tx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_epon_ah1_gbid_force:
    {
        uint8_t cfg_sgbe_gbox_epon_ah1_gbid;
        bdmf_boolean cfg_sgbe_gbox_epon_ah1_gbid_en;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_gbid_force_get(&cfg_sgbe_gbox_epon_ah1_gbid, &cfg_sgbe_gbox_epon_ah1_gbid_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_gbid = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah1_gbid, cfg_sgbe_gbox_epon_ah1_gbid);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_gbid_en = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah1_gbid_en, cfg_sgbe_gbox_epon_ah1_gbid_en);
        break;
    }
    case BDMF_sgbe_onu_epon_ah1_wordmode:
    {
        uint8_t cfg_sgbe_gbox_epon_ah1_rx_wordmode;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_wordmode_get(&cfg_sgbe_gbox_epon_ah1_rx_wordmode);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_rx_wordmode = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah1_rx_wordmode, cfg_sgbe_gbox_epon_ah1_rx_wordmode);
        break;
    }
    case BDMF_sgbe_onu_epon_ah1_rx_be_win:
    {
        uint16_t cfg_sgbe_gbox_epon_ah1_rx_be_win_siz;
        uint16_t cfg_sgbe_gbox_epon_ah1_rx_be_win_del;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_be_win_get(&cfg_sgbe_gbox_epon_ah1_rx_be_win_siz, &cfg_sgbe_gbox_epon_ah1_rx_be_win_del);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_rx_be_win_siz = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah1_rx_be_win_siz, cfg_sgbe_gbox_epon_ah1_rx_be_win_siz);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ah1_rx_be_win_del = %u = 0x%x\n", cfg_sgbe_gbox_epon_ah1_rx_be_win_del, cfg_sgbe_gbox_epon_ah1_rx_be_win_del);
        break;
    }
    case BDMF_sgbe_onu_epon_av0_rst:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_av0_rstn;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_rst_get(&cfg_sgbe_gbox_epon_av0_rstn);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_rstn = %u = 0x%x\n", cfg_sgbe_gbox_epon_av0_rstn, cfg_sgbe_gbox_epon_av0_rstn);
        break;
    }
    case BDMF_sgbe_onu_epon_av0_en:
    {
        sgbe_onu_sgbe_onu_epon_av0_en sgbe_onu_epon_av0_en;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_en_get(&sgbe_onu_epon_av0_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_rx_tdmr_restart_en = %u = 0x%x\n", sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_tdmr_restart_en, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_tdmr_restart_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_rx_mux_selected = %u = 0x%x\n", sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_mux_selected, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_mux_selected);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_rx_use_mux_selected = %u = 0x%x\n", sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_use_mux_selected, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_use_mux_selected);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_rx_use_burst_en = %u = 0x%x\n", sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_use_burst_en, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_use_burst_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_strobe_en = %u = 0x%x\n", sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_strobe_en, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_strobe_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_tx_en = %u = 0x%x\n", sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_tx_en, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_tx_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_rx_en = %u = 0x%x\n", sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_en, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_en);
        break;
    }
    case BDMF_sgbe_onu_epon_av0_clk_ctl:
    {
        sgbe_onu_sgbe_onu_epon_av0_clk_ctl sgbe_onu_epon_av0_clk_ctl;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_clk_ctl_get(&sgbe_onu_epon_av0_clk_ctl);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_cken_mac_clk = %u = 0x%x\n", sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_mac_clk, sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_mac_clk);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_cken_rx_clk1 = %u = 0x%x\n", sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_rx_clk1, sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_rx_clk1);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_cken_tx_clk1 = %u = 0x%x\n", sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_tx_clk1, sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_tx_clk1);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_clk644_sel = %u = 0x%x\n", sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_clk644_sel, sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_clk644_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_div4_rstn = %u = 0x%x\n", sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_div4_rstn, sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_div4_rstn);
        break;
    }
    case BDMF_sgbe_onu_epon_av0_rx_fifo_ctl:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_av0_tx2rx_loop_en;
        uint8_t cfg_sgbe_gbox_epon_av0_valid_wait;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_fifo_ctl_get(&cfg_sgbe_gbox_epon_av0_tx2rx_loop_en, &cfg_sgbe_gbox_epon_av0_valid_wait);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_tx2rx_loop_en = %u = 0x%x\n", cfg_sgbe_gbox_epon_av0_tx2rx_loop_en, cfg_sgbe_gbox_epon_av0_tx2rx_loop_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_valid_wait = %u = 0x%x\n", cfg_sgbe_gbox_epon_av0_valid_wait, cfg_sgbe_gbox_epon_av0_valid_wait);
        break;
    }
    case BDMF_sgbe_onu_epon_av0_rx_fifo_delta:
    {
        uint8_t sgbe_gbox_epon_av0_rx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_fifo_delta_get(&sgbe_gbox_epon_av0_rx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_epon_av0_rx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_epon_av0_rx_fifo_ptr_delta, sgbe_gbox_epon_av0_rx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_epon_av0_tx_fifo_ctl:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld;
        uint8_t cfg_sgbe_gbox_epon_av0_tx_fifo_off;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_tx_fifo_ctl_get(&cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld, &cfg_sgbe_gbox_epon_av0_tx_fifo_off);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld = %u = 0x%x\n", cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld, cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_tx_fifo_off = %u = 0x%x\n", cfg_sgbe_gbox_epon_av0_tx_fifo_off, cfg_sgbe_gbox_epon_av0_tx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_epon_av0_tx_fifo_delta:
    {
        uint8_t sgbe_gbox_epon_av0_tx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_tx_fifo_delta_get(&sgbe_gbox_epon_av0_tx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_epon_av0_tx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_epon_av0_tx_fifo_ptr_delta, sgbe_gbox_epon_av0_tx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_epon_av0_gbid_force:
    {
        uint8_t cfg_sgbe_gbox_epon_av0_gbid;
        bdmf_boolean cfg_sgbe_gbox_epon_av0_gbid_en;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_gbid_force_get(&cfg_sgbe_gbox_epon_av0_gbid, &cfg_sgbe_gbox_epon_av0_gbid_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_gbid = %u = 0x%x\n", cfg_sgbe_gbox_epon_av0_gbid, cfg_sgbe_gbox_epon_av0_gbid);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_gbid_en = %u = 0x%x\n", cfg_sgbe_gbox_epon_av0_gbid_en, cfg_sgbe_gbox_epon_av0_gbid_en);
        break;
    }
    case BDMF_sgbe_onu_epon_av0_rx_wordmode:
    {
        uint8_t cfg_sgbe_gbox_epon_av0_rx_wordmode;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_wordmode_get(&cfg_sgbe_gbox_epon_av0_rx_wordmode);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_rx_wordmode = %u = 0x%x\n", cfg_sgbe_gbox_epon_av0_rx_wordmode, cfg_sgbe_gbox_epon_av0_rx_wordmode);
        break;
    }
    case BDMF_sgbe_onu_epon_av0_rx_be_win:
    {
        uint16_t cfg_sgbe_gbox_epon_av0_rx_be_win_siz;
        uint16_t cfg_sgbe_gbox_epon_av0_rx_be_win_del;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_be_win_get(&cfg_sgbe_gbox_epon_av0_rx_be_win_siz, &cfg_sgbe_gbox_epon_av0_rx_be_win_del);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_rx_be_win_siz = %u = 0x%x\n", cfg_sgbe_gbox_epon_av0_rx_be_win_siz, cfg_sgbe_gbox_epon_av0_rx_be_win_siz);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av0_rx_be_win_del = %u = 0x%x\n", cfg_sgbe_gbox_epon_av0_rx_be_win_del, cfg_sgbe_gbox_epon_av0_rx_be_win_del);
        break;
    }
    case BDMF_sgbe_onu_epon_av1_rst:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_av1_rstn;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_rst_get(&cfg_sgbe_gbox_epon_av1_rstn);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_rstn = %u = 0x%x\n", cfg_sgbe_gbox_epon_av1_rstn, cfg_sgbe_gbox_epon_av1_rstn);
        break;
    }
    case BDMF_sgbe_onu_epon_av1_en:
    {
        sgbe_onu_sgbe_onu_epon_av1_en sgbe_onu_epon_av1_en;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_en_get(&sgbe_onu_epon_av1_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_rx_tdmr_restart_en = %u = 0x%x\n", sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_tdmr_restart_en, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_tdmr_restart_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_rx_mux_selected = %u = 0x%x\n", sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_mux_selected, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_mux_selected);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_rx_use_mux_selected = %u = 0x%x\n", sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_use_mux_selected, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_use_mux_selected);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_rx_use_burst_en = %u = 0x%x\n", sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_use_burst_en, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_use_burst_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_strobe_en = %u = 0x%x\n", sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_strobe_en, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_strobe_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_tx_en = %u = 0x%x\n", sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_tx_en, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_tx_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_rx_en = %u = 0x%x\n", sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_en, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_en);
        break;
    }
    case BDMF_sgbe_onu_epon_av1_clk_ctl:
    {
        sgbe_onu_sgbe_onu_epon_av1_clk_ctl sgbe_onu_epon_av1_clk_ctl;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_clk_ctl_get(&sgbe_onu_epon_av1_clk_ctl);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_cken_mac_clk = %u = 0x%x\n", sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_mac_clk, sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_mac_clk);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_cken_rx_clk1 = %u = 0x%x\n", sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_rx_clk1, sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_rx_clk1);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_cken_tx_clk1 = %u = 0x%x\n", sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_tx_clk1, sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_tx_clk1);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_clk644_sel = %u = 0x%x\n", sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_clk644_sel, sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_clk644_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_div4_rstn = %u = 0x%x\n", sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_div4_rstn, sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_div4_rstn);
        break;
    }
    case BDMF_sgbe_onu_epon_av1_rx_fifo_ctl:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_av1_tx2rx_loop_en;
        uint8_t cfg_sgbe_gbox_epon_av1_valid_wait;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_fifo_ctl_get(&cfg_sgbe_gbox_epon_av1_tx2rx_loop_en, &cfg_sgbe_gbox_epon_av1_valid_wait);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_tx2rx_loop_en = %u = 0x%x\n", cfg_sgbe_gbox_epon_av1_tx2rx_loop_en, cfg_sgbe_gbox_epon_av1_tx2rx_loop_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_valid_wait = %u = 0x%x\n", cfg_sgbe_gbox_epon_av1_valid_wait, cfg_sgbe_gbox_epon_av1_valid_wait);
        break;
    }
    case BDMF_sgbe_onu_epon_av1_rx_fifo_delta:
    {
        uint8_t sgbe_gbox_epon_av1_rx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_fifo_delta_get(&sgbe_gbox_epon_av1_rx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_epon_av1_rx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_epon_av1_rx_fifo_ptr_delta, sgbe_gbox_epon_av1_rx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_epon_av1_tx_fifo_ctl:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld;
        uint8_t cfg_sgbe_gbox_epon_av1_tx_fifo_off;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_tx_fifo_ctl_get(&cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld, &cfg_sgbe_gbox_epon_av1_tx_fifo_off);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld = %u = 0x%x\n", cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld, cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_tx_fifo_off = %u = 0x%x\n", cfg_sgbe_gbox_epon_av1_tx_fifo_off, cfg_sgbe_gbox_epon_av1_tx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_epon_av1_tx_fifo_delta:
    {
        uint8_t sgbe_gbox_epon_av1_tx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_tx_fifo_delta_get(&sgbe_gbox_epon_av1_tx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_epon_av1_tx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_epon_av1_tx_fifo_ptr_delta, sgbe_gbox_epon_av1_tx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_epon_av1_gbid_force:
    {
        uint8_t cfg_sgbe_gbox_epon_av1_gbid;
        bdmf_boolean cfg_sgbe_gbox_epon_av1_gbid_en;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_gbid_force_get(&cfg_sgbe_gbox_epon_av1_gbid, &cfg_sgbe_gbox_epon_av1_gbid_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_gbid = %u = 0x%x\n", cfg_sgbe_gbox_epon_av1_gbid, cfg_sgbe_gbox_epon_av1_gbid);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_gbid_en = %u = 0x%x\n", cfg_sgbe_gbox_epon_av1_gbid_en, cfg_sgbe_gbox_epon_av1_gbid_en);
        break;
    }
    case BDMF_sgbe_onu_epon_av1_rx_wordmode:
    {
        uint8_t cfg_sgbe_gbox_epon_av1_rx_wordmode;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_wordmode_get(&cfg_sgbe_gbox_epon_av1_rx_wordmode);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_rx_wordmode = %u = 0x%x\n", cfg_sgbe_gbox_epon_av1_rx_wordmode, cfg_sgbe_gbox_epon_av1_rx_wordmode);
        break;
    }
    case BDMF_sgbe_onu_epon_av1_rx_be_win:
    {
        uint16_t cfg_sgbe_gbox_epon_av1_rx_be_win_siz;
        uint16_t cfg_sgbe_gbox_epon_av1_rx_be_win_del;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_be_win_get(&cfg_sgbe_gbox_epon_av1_rx_be_win_siz, &cfg_sgbe_gbox_epon_av1_rx_be_win_del);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_rx_be_win_siz = %u = 0x%x\n", cfg_sgbe_gbox_epon_av1_rx_be_win_siz, cfg_sgbe_gbox_epon_av1_rx_be_win_siz);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_av1_rx_be_win_del = %u = 0x%x\n", cfg_sgbe_gbox_epon_av1_rx_be_win_del, cfg_sgbe_gbox_epon_av1_rx_be_win_del);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_rst:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ca_rstn;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_rst_get(&cfg_sgbe_gbox_epon_ca_rstn);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rstn = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_rstn, cfg_sgbe_gbox_epon_ca_rstn);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_en:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ca_strobe_en;
        bdmf_boolean cfg_sgbe_gbox_epon_ca_tx_en;
        uint8_t cfg_sgbe_gbox_epon_ca_rx_en;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_en_get(&cfg_sgbe_gbox_epon_ca_strobe_en, &cfg_sgbe_gbox_epon_ca_tx_en, &cfg_sgbe_gbox_epon_ca_rx_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_strobe_en = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_strobe_en, cfg_sgbe_gbox_epon_ca_strobe_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_tx_en = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_tx_en, cfg_sgbe_gbox_epon_ca_tx_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx_en = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_rx_en, cfg_sgbe_gbox_epon_ca_rx_en);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_clk_ctl:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ca_cken_mac_clk;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_clk_ctl_get(&cfg_sgbe_gbox_epon_ca_cken_mac_clk);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_cken_mac_clk = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_cken_mac_clk, cfg_sgbe_gbox_epon_ca_cken_mac_clk);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_rx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_epon_ca_rx_fifo_ctl sgbe_onu_epon_ca_rx_fifo_ctl;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_fifo_ctl_get(&sgbe_onu_epon_ca_rx_fifo_ctl);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_overflow_en = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_overflow_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_overflow_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_overflow_en = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_overflow_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_overflow_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_we_for_flush = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_we_for_flush, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_we_for_flush);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_we_for_flush = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_we_for_flush, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_we_for_flush);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx1_rate_force_val = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_rate_force_val, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_rate_force_val);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx1_rate_force_en = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_rate_force_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_rate_force_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx0_rate_force_val = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_rate_force_val, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_rate_force_val);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx0_rate_force_en = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_rate_force_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_rate_force_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx1_mux_selected = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mux_selected, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mux_selected);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx1_use_mux_selected = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_use_mux_selected, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_use_mux_selected);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx1_use_burst_en = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_use_burst_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_use_burst_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx0_mux_selected = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mux_selected, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mux_selected);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx0_use_mux_selected = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_use_mux_selected, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_use_mux_selected);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx0_use_burst_en = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_use_burst_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_use_burst_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx_force_select_val = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx_force_select_val, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx_force_select_val);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx_force_select_en = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx_force_select_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx_force_select_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_tx2rx_loop_en = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_tx2rx_loop_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_tx2rx_loop_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_valid_wait = %u = 0x%x\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_valid_wait, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_valid_wait);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_rx0_fifo_delta:
    {
        uint8_t sgbe_gbox_epon_ca_rx0_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx0_fifo_delta_get(&sgbe_gbox_epon_ca_rx0_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_epon_ca_rx0_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_epon_ca_rx0_fifo_ptr_delta, sgbe_gbox_epon_ca_rx0_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_rx1_fifo_delta:
    {
        uint8_t sgbe_gbox_epon_ca_rx1_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx1_fifo_delta_get(&sgbe_gbox_epon_ca_rx1_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_epon_ca_rx1_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_epon_ca_rx1_fifo_ptr_delta, sgbe_gbox_epon_ca_rx1_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_tx_fifo_ctl:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on;
        bdmf_boolean cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld;
        uint8_t cfg_sgbe_gbox_epon_ca_tx_fifo_off;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_tx_fifo_ctl_get(&cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on, &cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld, &cfg_sgbe_gbox_epon_ca_tx_fifo_off);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on, cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld, cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_tx_fifo_off = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_tx_fifo_off, cfg_sgbe_gbox_epon_ca_tx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_tx_fifo_delta:
    {
        uint8_t sgbe_gbox_epon_ca_tx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_tx_fifo_delta_get(&sgbe_gbox_epon_ca_tx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_epon_ca_tx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_epon_ca_tx_fifo_ptr_delta, sgbe_gbox_epon_ca_tx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_gbid_force:
    {
        sgbe_onu_sgbe_onu_epon_ca_gbid_force sgbe_onu_epon_ca_gbid_force;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_gbid_force_get(&sgbe_onu_epon_ca_gbid_force);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_25g_gbid = %u = 0x%x\n", sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_25g_gbid, sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_25g_gbid);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_10g_gbid = %u = 0x%x\n", sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_10g_gbid, sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_10g_gbid);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_gbid_force_sel = %u = 0x%x\n", sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_force_sel, sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_force_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_gbid_force = %u = 0x%x\n", sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_force, sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_force);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_gbid_en = %u = 0x%x\n", sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_en, sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_en);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_rx_wordmode:
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel;
        bdmf_boolean cfg_sgbe_gbox_epon_ca_rx_wordmode_force;
        uint8_t cfg_sgbe_gbox_epon_ca_25g_rx_wordmode;
        uint8_t cfg_sgbe_gbox_epon_ca_10g_rx_wordmode;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_wordmode_get(&cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel, &cfg_sgbe_gbox_epon_ca_rx_wordmode_force, &cfg_sgbe_gbox_epon_ca_25g_rx_wordmode, &cfg_sgbe_gbox_epon_ca_10g_rx_wordmode);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel, cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx_wordmode_force = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_rx_wordmode_force, cfg_sgbe_gbox_epon_ca_rx_wordmode_force);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_25g_rx_wordmode = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_25g_rx_wordmode, cfg_sgbe_gbox_epon_ca_25g_rx_wordmode);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_10g_rx_wordmode = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_10g_rx_wordmode, cfg_sgbe_gbox_epon_ca_10g_rx_wordmode);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_rx0_be_win:
    {
        uint16_t cfg_sgbe_gbox_epon_ca_rx0_be_win_siz;
        uint16_t cfg_sgbe_gbox_epon_ca_rx0_be_win_del;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx0_be_win_get(&cfg_sgbe_gbox_epon_ca_rx0_be_win_siz, &cfg_sgbe_gbox_epon_ca_rx0_be_win_del);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx0_be_win_siz = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_rx0_be_win_siz, cfg_sgbe_gbox_epon_ca_rx0_be_win_siz);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx0_be_win_del = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_rx0_be_win_del, cfg_sgbe_gbox_epon_ca_rx0_be_win_del);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_rx1_be_win:
    {
        uint16_t cfg_sgbe_gbox_epon_ca_rx1_be_win_siz;
        uint16_t cfg_sgbe_gbox_epon_ca_rx1_be_win_del;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx1_be_win_get(&cfg_sgbe_gbox_epon_ca_rx1_be_win_siz, &cfg_sgbe_gbox_epon_ca_rx1_be_win_del);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx1_be_win_siz = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_rx1_be_win_siz, cfg_sgbe_gbox_epon_ca_rx1_be_win_siz);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rx1_be_win_del = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_rx1_be_win_del, cfg_sgbe_gbox_epon_ca_rx1_be_win_del);
        break;
    }
    case BDMF_sgbe_onu_epon_ca_rx_rd_ptr_start:
    {
        uint8_t cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g;
        uint8_t cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g;
        err = ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_rd_ptr_start_get(&cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g, &cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g, cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g);
        bdmf_session_print(session, "cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g = %u = 0x%x\n", cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g, cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae0_rst:
    {
        bdmf_boolean cfg_sgbe_gbox_ieee_ae0_rstn;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rst_get(&cfg_sgbe_gbox_ieee_ae0_rstn);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rstn = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae0_rstn, cfg_sgbe_gbox_ieee_ae0_rstn);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae0_en:
    {
        sgbe_onu_sgbe_onu_ieee_ae0_en sgbe_onu_ieee_ae0_en;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_en_get(&sgbe_onu_ieee_ae0_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_tx_os_mode = %u = 0x%x\n", sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_os_mode, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_os_mode);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_tx_16b40b = %u = 0x%x\n", sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_16b40b, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_16b40b);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rx_mode = %u = 0x%x\n", sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_rx_mode, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_rx_mode);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_tx2rx_loop = %u = 0x%x\n", sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx2rx_loop, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx2rx_loop);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_strobe_en = %u = 0x%x\n", sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_strobe_en, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_strobe_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_tx_en = %u = 0x%x\n", sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_en, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rx_en = %u = 0x%x\n", sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_rx_en, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_rx_en);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae0_clk_ctl:
    {
        uint8_t cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel;
        uint8_t cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel;
        bdmf_boolean cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel;
        bdmf_boolean cfg_sgbe_gbox_ieee_ae0_cken_mac_clk;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_clk_ctl_get(&cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel, &cfg_sgbe_gbox_ieee_ae0_cken_mac_clk);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_cken_mac_clk = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae0_cken_mac_clk, cfg_sgbe_gbox_ieee_ae0_cken_mac_clk);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae0_rx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_ctl sgbe_onu_ieee_ae0_rx_fifo_ctl;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_ctl_get(&sgbe_onu_ieee_ae0_rx_fifo_ctl);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_adv = %u = 0x%x\n", sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_adv, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_rtd, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rx_fifo_off_ld = %u = 0x%x\n", sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_off_ld, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rx_fifo_off = %u = 0x%x\n", sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_off, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae0_rx_fifo_delta:
    {
        uint8_t sgbe_gbox_ieee_ae0_rx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_delta_get(&sgbe_gbox_ieee_ae0_rx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae0_rx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_ieee_ae0_rx_fifo_ptr_delta, sgbe_gbox_ieee_ae0_rx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae0_tx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_ctl sgbe_onu_ieee_ae0_tx_fifo_ctl;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_ctl_get(&sgbe_onu_ieee_ae0_tx_fifo_ctl);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_adv = %u = 0x%x\n", sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_adv, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_rtd, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_tx_fifo_off_ld = %u = 0x%x\n", sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_off_ld, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_tx_fifo_off = %u = 0x%x\n", sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_off, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae0_tx_fifo_delta:
    {
        uint8_t sgbe_gbox_ieee_ae0_tx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_delta_get(&sgbe_gbox_ieee_ae0_tx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae0_tx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_ieee_ae0_tx_fifo_ptr_delta, sgbe_gbox_ieee_ae0_tx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae0_strobe_regs:
    {
        sgbe_onu_sgbe_onu_ieee_ae0_strobe_regs sgbe_onu_ieee_ae0_strobe_regs;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_strobe_regs_get(&sgbe_onu_ieee_ae0_strobe_regs);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_onu_id = %u = 0x%x\n", sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_onu_id, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_onu_id);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_gbid = %u = 0x%x\n", sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_gbid, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_gbid);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rate = %u = 0x%x\n", sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_rate, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_rate);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_unassign = %u = 0x%x\n", sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_unassign, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_unassign);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_cdr = %u = 0x%x\n", sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_cdr, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_cdr);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rssi = %u = 0x%x\n", sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_rssi, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_rssi);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_stat = %u = 0x%x\n", sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_stat, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_stat);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_ranging = %u = 0x%x\n", sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_ranging, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_ranging);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_burst_en = %u = 0x%x\n", sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_burst_en, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_burst_en);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae0_wordmode:
    {
        uint8_t cfg_sgbe_gbox_ieee_ae0_rx_wordmode;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_wordmode_get(&cfg_sgbe_gbox_ieee_ae0_rx_wordmode);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae0_rx_wordmode = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae0_rx_wordmode, cfg_sgbe_gbox_ieee_ae0_rx_wordmode);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae1_rst:
    {
        bdmf_boolean cfg_sgbe_gbox_ieee_ae1_rstn;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rst_get(&cfg_sgbe_gbox_ieee_ae1_rstn);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rstn = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae1_rstn, cfg_sgbe_gbox_ieee_ae1_rstn);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae1_en:
    {
        sgbe_onu_sgbe_onu_ieee_ae1_en sgbe_onu_ieee_ae1_en;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_en_get(&sgbe_onu_ieee_ae1_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_tx_os_mode = %u = 0x%x\n", sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_os_mode, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_os_mode);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_tx_16b40b = %u = 0x%x\n", sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_16b40b, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_16b40b);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rx_mode = %u = 0x%x\n", sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_rx_mode, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_rx_mode);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_tx2rx_loop = %u = 0x%x\n", sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx2rx_loop, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx2rx_loop);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_strobe_en = %u = 0x%x\n", sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_strobe_en, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_strobe_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_tx_en = %u = 0x%x\n", sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_en, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rx_en = %u = 0x%x\n", sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_rx_en, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_rx_en);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae1_clk_ctl:
    {
        uint8_t cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel;
        uint8_t cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel;
        bdmf_boolean cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel;
        bdmf_boolean cfg_sgbe_gbox_ieee_ae1_cken_mac_clk;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_clk_ctl_get(&cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel, &cfg_sgbe_gbox_ieee_ae1_cken_mac_clk);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_cken_mac_clk = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae1_cken_mac_clk, cfg_sgbe_gbox_ieee_ae1_cken_mac_clk);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae1_rx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_ctl sgbe_onu_ieee_ae1_rx_fifo_ctl;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_ctl_get(&sgbe_onu_ieee_ae1_rx_fifo_ctl);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_adv = %u = 0x%x\n", sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_adv, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_rtd, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rx_fifo_off_ld = %u = 0x%x\n", sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_off_ld, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rx_fifo_off = %u = 0x%x\n", sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_off, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae1_rx_fifo_delta:
    {
        uint8_t sgbe_gbox_ieee_ae1_rx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_delta_get(&sgbe_gbox_ieee_ae1_rx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae1_rx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_ieee_ae1_rx_fifo_ptr_delta, sgbe_gbox_ieee_ae1_rx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae1_tx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_ctl sgbe_onu_ieee_ae1_tx_fifo_ctl;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_ctl_get(&sgbe_onu_ieee_ae1_tx_fifo_ctl);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_adv = %u = 0x%x\n", sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_adv, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_rtd, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_tx_fifo_off_ld = %u = 0x%x\n", sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_off_ld, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_tx_fifo_off = %u = 0x%x\n", sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_off, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae1_tx_fifo_delta:
    {
        uint8_t sgbe_gbox_ieee_ae1_tx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_delta_get(&sgbe_gbox_ieee_ae1_tx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae1_tx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_ieee_ae1_tx_fifo_ptr_delta, sgbe_gbox_ieee_ae1_tx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae1_strobe_regs:
    {
        sgbe_onu_sgbe_onu_ieee_ae1_strobe_regs sgbe_onu_ieee_ae1_strobe_regs;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_strobe_regs_get(&sgbe_onu_ieee_ae1_strobe_regs);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_onu_id = %u = 0x%x\n", sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_onu_id, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_onu_id);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_gbid = %u = 0x%x\n", sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_gbid, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_gbid);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rate = %u = 0x%x\n", sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_rate, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_rate);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_unassign = %u = 0x%x\n", sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_unassign, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_unassign);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_cdr = %u = 0x%x\n", sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_cdr, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_cdr);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rssi = %u = 0x%x\n", sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_rssi, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_rssi);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_stat = %u = 0x%x\n", sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_stat, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_stat);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_ranging = %u = 0x%x\n", sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_ranging, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_ranging);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_burst_en = %u = 0x%x\n", sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_burst_en, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_burst_en);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae1_wordmode:
    {
        uint8_t cfg_sgbe_gbox_ieee_ae1_rx_wordmode;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_wordmode_get(&cfg_sgbe_gbox_ieee_ae1_rx_wordmode);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae1_rx_wordmode = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae1_rx_wordmode, cfg_sgbe_gbox_ieee_ae1_rx_wordmode);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae2_rst:
    {
        bdmf_boolean cfg_sgbe_gbox_ieee_ae2_rstn;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rst_get(&cfg_sgbe_gbox_ieee_ae2_rstn);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rstn = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae2_rstn, cfg_sgbe_gbox_ieee_ae2_rstn);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae2_en:
    {
        sgbe_onu_sgbe_onu_ieee_ae2_en sgbe_onu_ieee_ae2_en;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_en_get(&sgbe_onu_ieee_ae2_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_tx_os_mode = %u = 0x%x\n", sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_os_mode, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_os_mode);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_tx_16b40b = %u = 0x%x\n", sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_16b40b, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_16b40b);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rx_mode = %u = 0x%x\n", sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_rx_mode, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_rx_mode);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_tx2rx_loop = %u = 0x%x\n", sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx2rx_loop, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx2rx_loop);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_strobe_en = %u = 0x%x\n", sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_strobe_en, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_strobe_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_tx_en = %u = 0x%x\n", sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_en, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rx_en = %u = 0x%x\n", sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_rx_en, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_rx_en);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae2_clk_ctl:
    {
        uint8_t cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel;
        uint8_t cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel;
        bdmf_boolean cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel;
        bdmf_boolean cfg_sgbe_gbox_ieee_ae2_cken_mac_clk;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_clk_ctl_get(&cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel, &cfg_sgbe_gbox_ieee_ae2_cken_mac_clk);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_cken_mac_clk = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae2_cken_mac_clk, cfg_sgbe_gbox_ieee_ae2_cken_mac_clk);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae2_rx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_ctl sgbe_onu_ieee_ae2_rx_fifo_ctl;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_ctl_get(&sgbe_onu_ieee_ae2_rx_fifo_ctl);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_adv = %u = 0x%x\n", sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_adv, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_rtd, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rx_fifo_off_ld = %u = 0x%x\n", sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_off_ld, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rx_fifo_off = %u = 0x%x\n", sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_off, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae2_rx_fifo_delta:
    {
        uint8_t sgbe_gbox_ieee_ae2_rx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_delta_get(&sgbe_gbox_ieee_ae2_rx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae2_rx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_ieee_ae2_rx_fifo_ptr_delta, sgbe_gbox_ieee_ae2_rx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae2_tx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_ctl sgbe_onu_ieee_ae2_tx_fifo_ctl;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_ctl_get(&sgbe_onu_ieee_ae2_tx_fifo_ctl);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_adv = %u = 0x%x\n", sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_adv, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_rtd, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_tx_fifo_off_ld = %u = 0x%x\n", sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_off_ld, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_tx_fifo_off = %u = 0x%x\n", sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_off, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae2_tx_fifo_delta:
    {
        uint8_t sgbe_gbox_ieee_ae2_tx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_delta_get(&sgbe_gbox_ieee_ae2_tx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae2_tx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_ieee_ae2_tx_fifo_ptr_delta, sgbe_gbox_ieee_ae2_tx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae2_strobe_regs:
    {
        sgbe_onu_sgbe_onu_ieee_ae2_strobe_regs sgbe_onu_ieee_ae2_strobe_regs;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_strobe_regs_get(&sgbe_onu_ieee_ae2_strobe_regs);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_onu_id = %u = 0x%x\n", sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_onu_id, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_onu_id);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_gbid = %u = 0x%x\n", sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_gbid, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_gbid);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rate = %u = 0x%x\n", sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_rate, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_rate);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_unassign = %u = 0x%x\n", sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_unassign, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_unassign);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_cdr = %u = 0x%x\n", sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_cdr, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_cdr);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rssi = %u = 0x%x\n", sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_rssi, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_rssi);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_stat = %u = 0x%x\n", sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_stat, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_stat);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_ranging = %u = 0x%x\n", sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_ranging, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_ranging);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_burst_en = %u = 0x%x\n", sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_burst_en, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_burst_en);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae2_wordmode:
    {
        uint8_t cfg_sgbe_gbox_ieee_ae2_rx_wordmode;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_wordmode_get(&cfg_sgbe_gbox_ieee_ae2_rx_wordmode);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae2_rx_wordmode = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae2_rx_wordmode, cfg_sgbe_gbox_ieee_ae2_rx_wordmode);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae3_rst:
    {
        bdmf_boolean cfg_sgbe_gbox_ieee_ae3_rstn;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rst_get(&cfg_sgbe_gbox_ieee_ae3_rstn);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rstn = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae3_rstn, cfg_sgbe_gbox_ieee_ae3_rstn);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae3_en:
    {
        sgbe_onu_sgbe_onu_ieee_ae3_en sgbe_onu_ieee_ae3_en;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_en_get(&sgbe_onu_ieee_ae3_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_tx_os_mode = %u = 0x%x\n", sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_os_mode, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_os_mode);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_tx_16b40b = %u = 0x%x\n", sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_16b40b, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_16b40b);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rx_mode = %u = 0x%x\n", sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_rx_mode, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_rx_mode);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_tx2rx_loop = %u = 0x%x\n", sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx2rx_loop, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx2rx_loop);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_strobe_en = %u = 0x%x\n", sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_strobe_en, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_strobe_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_tx_en = %u = 0x%x\n", sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_en, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rx_en = %u = 0x%x\n", sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_rx_en, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_rx_en);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae3_clk_ctl:
    {
        uint8_t cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel;
        uint8_t cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel;
        bdmf_boolean cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel;
        bdmf_boolean cfg_sgbe_gbox_ieee_ae3_cken_mac_clk;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_clk_ctl_get(&cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel, &cfg_sgbe_gbox_ieee_ae3_cken_mac_clk);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_cken_mac_clk = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae3_cken_mac_clk, cfg_sgbe_gbox_ieee_ae3_cken_mac_clk);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae3_rx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_ctl sgbe_onu_ieee_ae3_rx_fifo_ctl;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_ctl_get(&sgbe_onu_ieee_ae3_rx_fifo_ctl);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_adv = %u = 0x%x\n", sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_adv, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_rtd, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rx_fifo_off_ld = %u = 0x%x\n", sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_off_ld, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rx_fifo_off = %u = 0x%x\n", sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_off, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae3_rx_fifo_delta:
    {
        uint8_t sgbe_gbox_ieee_ae3_rx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_delta_get(&sgbe_gbox_ieee_ae3_rx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae3_rx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_ieee_ae3_rx_fifo_ptr_delta, sgbe_gbox_ieee_ae3_rx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae3_tx_fifo_ctl:
    {
        sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_ctl sgbe_onu_ieee_ae3_tx_fifo_ctl;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_ctl_get(&sgbe_onu_ieee_ae3_tx_fifo_ctl);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_adv = %u = 0x%x\n", sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_adv, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_rtd, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_adv = %u = 0x%x\n", sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_adv);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_rtd = %u = 0x%x\n", sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_rtd);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_tx_fifo_off_ld = %u = 0x%x\n", sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_off_ld, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_off_ld);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_tx_fifo_off = %u = 0x%x\n", sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_off, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_off);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae3_tx_fifo_delta:
    {
        uint8_t sgbe_gbox_ieee_ae3_tx_fifo_ptr_delta;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_delta_get(&sgbe_gbox_ieee_ae3_tx_fifo_ptr_delta);
        bdmf_session_print(session, "sgbe_gbox_ieee_ae3_tx_fifo_ptr_delta = %u = 0x%x\n", sgbe_gbox_ieee_ae3_tx_fifo_ptr_delta, sgbe_gbox_ieee_ae3_tx_fifo_ptr_delta);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae3_strobe_regs:
    {
        sgbe_onu_sgbe_onu_ieee_ae3_strobe_regs sgbe_onu_ieee_ae3_strobe_regs;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_strobe_regs_get(&sgbe_onu_ieee_ae3_strobe_regs);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_onu_id = %u = 0x%x\n", sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_onu_id, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_onu_id);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_gbid = %u = 0x%x\n", sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_gbid, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_gbid);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rate = %u = 0x%x\n", sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_rate, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_rate);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_unassign = %u = 0x%x\n", sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_unassign, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_unassign);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_cdr = %u = 0x%x\n", sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_cdr, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_cdr);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rssi = %u = 0x%x\n", sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_rssi, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_rssi);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_stat = %u = 0x%x\n", sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_stat, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_stat);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_ranging = %u = 0x%x\n", sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_ranging, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_ranging);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_burst_en = %u = 0x%x\n", sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_burst_en, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_burst_en);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae3_wordmode:
    {
        uint8_t cfg_sgbe_gbox_ieee_ae3_rx_wordmode;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_wordmode_get(&cfg_sgbe_gbox_ieee_ae3_rx_wordmode);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae3_rx_wordmode = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae3_rx_wordmode, cfg_sgbe_gbox_ieee_ae3_rx_wordmode);
        break;
    }
    case BDMF_sgbe_onu_ieee_ae_tx_tsc_clk_ctl:
    {
        uint8_t cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel;
        bdmf_boolean cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en;
        bdmf_boolean cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn;
        err = ag_drv_sgbe_onu_sgbe_onu_ieee_ae_tx_tsc_clk_ctl_get(&cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel, &cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en, &cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel, cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en, cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en);
        bdmf_session_print(session, "cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn = %u = 0x%x\n", cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn, cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_sgbe_onu_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        uint32_t cfg_sgbe_top_spare_regs=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_spare_set( %u)\n", cfg_sgbe_top_spare_regs);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_spare_set(cfg_sgbe_top_spare_regs);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_spare_get( &cfg_sgbe_top_spare_regs);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_spare_get( %u)\n", cfg_sgbe_top_spare_regs);
        if(err || cfg_sgbe_top_spare_regs!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_switch_regs_rstn=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_sub_rstn_set( %u)\n", cfg_sgbe_switch_regs_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_sub_rstn_set(cfg_sgbe_switch_regs_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_sub_rstn_get( &cfg_sgbe_switch_regs_rstn);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_sub_rstn_get( %u)\n", cfg_sgbe_switch_regs_rstn);
        if(err || cfg_sgbe_switch_regs_rstn!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_top_sw_int=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_sw_int_en_set( %u)\n", cfg_sgbe_top_sw_int);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_sw_int_en_set(cfg_sgbe_top_sw_int);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_sw_int_en_get( &cfg_sgbe_top_sw_int);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_sw_int_en_get( %u)\n", cfg_sgbe_top_sw_int);
        if(err || cfg_sgbe_top_sw_int!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean sgbe_switch_int=gtmv(m, 1);
        bdmf_boolean sgbe_top_ack_timeout_int=gtmv(m, 1);
        bdmf_boolean sgbe_top_regs_err_int=gtmv(m, 1);
        bdmf_boolean sgbe_top_sw_int=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_int_set( %u %u %u %u)\n", sgbe_switch_int, sgbe_top_ack_timeout_int, sgbe_top_regs_err_int, sgbe_top_sw_int);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_int_set(sgbe_switch_int, sgbe_top_ack_timeout_int, sgbe_top_regs_err_int, sgbe_top_sw_int);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_int_get( &sgbe_switch_int, &sgbe_top_ack_timeout_int, &sgbe_top_regs_err_int, &sgbe_top_sw_int);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_int_get( %u %u %u %u)\n", sgbe_switch_int, sgbe_top_ack_timeout_int, sgbe_top_regs_err_int, sgbe_top_sw_int);
        if(err || sgbe_switch_int!=gtmv(m, 1) || sgbe_top_ack_timeout_int!=gtmv(m, 1) || sgbe_top_regs_err_int!=gtmv(m, 1) || sgbe_top_sw_int!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean sgbe_switch_int_en=gtmv(m, 1);
        bdmf_boolean sgbe_top_ack_timeout_int_en=gtmv(m, 1);
        bdmf_boolean sgbe_top_regs_err_int_en=gtmv(m, 1);
        bdmf_boolean sgbe_top_sw_int_en=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_int_en_set( %u %u %u %u)\n", sgbe_switch_int_en, sgbe_top_ack_timeout_int_en, sgbe_top_regs_err_int_en, sgbe_top_sw_int_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_int_en_set(sgbe_switch_int_en, sgbe_top_ack_timeout_int_en, sgbe_top_regs_err_int_en, sgbe_top_sw_int_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_int_en_get( &sgbe_switch_int_en, &sgbe_top_ack_timeout_int_en, &sgbe_top_regs_err_int_en, &sgbe_top_sw_int_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_int_en_get( %u %u %u %u)\n", sgbe_switch_int_en, sgbe_top_ack_timeout_int_en, sgbe_top_regs_err_int_en, sgbe_top_sw_int_en);
        if(err || sgbe_switch_int_en!=gtmv(m, 1) || sgbe_top_ack_timeout_int_en!=gtmv(m, 1) || sgbe_top_regs_err_int_en!=gtmv(m, 1) || sgbe_top_sw_int_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_gbox_epon_int sgbe_onu_gbox_epon_int = {.sgbe_gbox_epon_ca_tx_fifo_ptr_col_int=gtmv(m, 1), .sgbe_gbox_epon_ca_rx1_fifo_overflow_int=gtmv(m, 1), .sgbe_gbox_epon_ca_rx0_fifo_overflow_int=gtmv(m, 1), .sgbe_gbox_epon_av1_tx_fifo_ptr_col_int=gtmv(m, 1), .sgbe_gbox_epon_av1_rx_fifo_overflow_int=gtmv(m, 1), .sgbe_gbox_epon_av0_tx_fifo_ptr_col_int=gtmv(m, 1), .sgbe_gbox_epon_av0_rx_fifo_overflow_int=gtmv(m, 1), .sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int=gtmv(m, 1), .sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int=gtmv(m, 1), .sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int=gtmv(m, 1), .sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_set( %u %u %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_rx1_fifo_overflow_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_rx0_fifo_overflow_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av1_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av1_rx_fifo_overflow_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av0_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av0_rx_fifo_overflow_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_set(&sgbe_onu_gbox_epon_int);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_get( &sgbe_onu_gbox_epon_int);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_get( %u %u %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_rx1_fifo_overflow_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_rx0_fifo_overflow_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av1_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av1_rx_fifo_overflow_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av0_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av0_rx_fifo_overflow_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int, sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int);
        if(err || sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_tx_fifo_ptr_col_int!=gtmv(m, 1) || sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_rx1_fifo_overflow_int!=gtmv(m, 1) || sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ca_rx0_fifo_overflow_int!=gtmv(m, 1) || sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av1_tx_fifo_ptr_col_int!=gtmv(m, 1) || sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av1_rx_fifo_overflow_int!=gtmv(m, 1) || sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av0_tx_fifo_ptr_col_int!=gtmv(m, 1) || sgbe_onu_gbox_epon_int.sgbe_gbox_epon_av0_rx_fifo_overflow_int!=gtmv(m, 1) || sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int!=gtmv(m, 1) || sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int!=gtmv(m, 1) || sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int!=gtmv(m, 1) || sgbe_onu_gbox_epon_int.sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_gbox_epon_int_en sgbe_onu_gbox_epon_int_en = {.sgbe_gbox_epon_ca_tx_fifo_ptr_col_int_en=gtmv(m, 1), .sgbe_gbox_epon_ca_rx1_fifo_overflow_int_en=gtmv(m, 1), .sgbe_gbox_epon_ca_rx0_fifo_overflow_int_en=gtmv(m, 1), .sgbe_gbox_epon_av1_tx_fifo_ptr_col_int_en=gtmv(m, 1), .sgbe_gbox_epon_av1_rx_fifo_overflow_int_en=gtmv(m, 1), .sgbe_gbox_epon_av0_tx_fifo_ptr_col_int_en=gtmv(m, 1), .sgbe_gbox_epon_av0_rx_fifo_overflow_int_en=gtmv(m, 1), .sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int_en=gtmv(m, 1), .sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int_en=gtmv(m, 1), .sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int_en=gtmv(m, 1), .sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_en_set( %u %u %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_rx1_fifo_overflow_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_rx0_fifo_overflow_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av1_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av1_rx_fifo_overflow_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av0_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av0_rx_fifo_overflow_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_en_set(&sgbe_onu_gbox_epon_int_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_en_get( &sgbe_onu_gbox_epon_int_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_gbox_epon_int_en_get( %u %u %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_rx1_fifo_overflow_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_rx0_fifo_overflow_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av1_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av1_rx_fifo_overflow_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av0_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av0_rx_fifo_overflow_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int_en);
        if(err || sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_tx_fifo_ptr_col_int_en!=gtmv(m, 1) || sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_rx1_fifo_overflow_int_en!=gtmv(m, 1) || sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ca_rx0_fifo_overflow_int_en!=gtmv(m, 1) || sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av1_tx_fifo_ptr_col_int_en!=gtmv(m, 1) || sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av1_rx_fifo_overflow_int_en!=gtmv(m, 1) || sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av0_tx_fifo_ptr_col_int_en!=gtmv(m, 1) || sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_av0_rx_fifo_overflow_int_en!=gtmv(m, 1) || sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int_en!=gtmv(m, 1) || sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int_en!=gtmv(m, 1) || sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int_en!=gtmv(m, 1) || sgbe_onu_gbox_epon_int_en.sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_gbox_ieee_int sgbe_onu_gbox_ieee_int = {.sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int=gtmv(m, 1), .sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int=gtmv(m, 1), .sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int=gtmv(m, 1), .sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int=gtmv(m, 1), .sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int=gtmv(m, 1), .sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int=gtmv(m, 1), .sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int=gtmv(m, 1), .sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_set( %u %u %u %u %u %u %u %u)\n", sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_set(&sgbe_onu_gbox_ieee_int);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_get( &sgbe_onu_gbox_ieee_int);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_get( %u %u %u %u %u %u %u %u)\n", sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int, sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int);
        if(err || sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int!=gtmv(m, 1) || sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int!=gtmv(m, 1) || sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int!=gtmv(m, 1) || sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int!=gtmv(m, 1) || sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int!=gtmv(m, 1) || sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int!=gtmv(m, 1) || sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int!=gtmv(m, 1) || sgbe_onu_gbox_ieee_int.sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_gbox_ieee_int_en sgbe_onu_gbox_ieee_int_en = {.sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int_en=gtmv(m, 1), .sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int_en=gtmv(m, 1), .sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int_en=gtmv(m, 1), .sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int_en=gtmv(m, 1), .sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int_en=gtmv(m, 1), .sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int_en=gtmv(m, 1), .sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int_en=gtmv(m, 1), .sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_en_set( %u %u %u %u %u %u %u %u)\n", sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_en_set(&sgbe_onu_gbox_ieee_int_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_en_get( &sgbe_onu_gbox_ieee_int_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_gbox_ieee_int_en_get( %u %u %u %u %u %u %u %u)\n", sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int_en, sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int_en);
        if(err || sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int_en!=gtmv(m, 1) || sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int_en!=gtmv(m, 1) || sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int_en!=gtmv(m, 1) || sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int_en!=gtmv(m, 1) || sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int_en!=gtmv(m, 1) || sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int_en!=gtmv(m, 1) || sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int_en!=gtmv(m, 1) || sgbe_onu_gbox_ieee_int_en.sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah0_rstn=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rst_set( %u)\n", cfg_sgbe_gbox_epon_ah0_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rst_set(cfg_sgbe_gbox_epon_ah0_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rst_get( &cfg_sgbe_gbox_epon_ah0_rstn);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rst_get( %u)\n", cfg_sgbe_gbox_epon_ah0_rstn);
        if(err || cfg_sgbe_gbox_epon_ah0_rstn!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_epon_ah0_en sgbe_onu_epon_ah0_en = {.cfg_sgbe_gbox_epon_ah0_ca_onu_mode=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah0_rx_tdmr_restart_en=gtmv(m, 2), .cfg_sgbe_gbox_epon_ah0_rx_mux_selected=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah0_rx_use_mux_selected=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah0_rx_use_burst_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah0_rx_2p5g_ae_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah0_tx_2p5g_ae_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah0_tx_2g_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah0_strobe_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah0_tx_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah0_rx_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_en_set( %u %u %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_ca_onu_mode, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_tdmr_restart_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_mux_selected, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_use_mux_selected, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_use_burst_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_2p5g_ae_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_2p5g_ae_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_2g_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_strobe_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_en_set(&sgbe_onu_epon_ah0_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_en_get( &sgbe_onu_epon_ah0_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_en_get( %u %u %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_ca_onu_mode, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_tdmr_restart_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_mux_selected, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_use_mux_selected, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_use_burst_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_2p5g_ae_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_2p5g_ae_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_2g_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_strobe_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_en, sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_en);
        if(err || sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_ca_onu_mode!=gtmv(m, 1) || sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_tdmr_restart_en!=gtmv(m, 2) || sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_mux_selected!=gtmv(m, 1) || sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_use_mux_selected!=gtmv(m, 1) || sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_use_burst_en!=gtmv(m, 1) || sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_2p5g_ae_en!=gtmv(m, 1) || sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_2p5g_ae_en!=gtmv(m, 1) || sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_2g_en!=gtmv(m, 1) || sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_strobe_en!=gtmv(m, 1) || sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_tx_en!=gtmv(m, 1) || sgbe_onu_epon_ah0_en.cfg_sgbe_gbox_epon_ah0_rx_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah0_cken_mac_clk=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_clk_ctl_set( %u)\n", cfg_sgbe_gbox_epon_ah0_cken_mac_clk);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_clk_ctl_set(cfg_sgbe_gbox_epon_ah0_cken_mac_clk);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_clk_ctl_get( &cfg_sgbe_gbox_epon_ah0_cken_mac_clk);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_clk_ctl_get( %u)\n", cfg_sgbe_gbox_epon_ah0_cken_mac_clk);
        if(err || cfg_sgbe_gbox_epon_ah0_cken_mac_clk!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld=gtmv(m, 1);
        uint8_t cfg_sgbe_gbox_epon_ah0_rx_fifo_off=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_fifo_ctl_set( %u %u)\n", cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld, cfg_sgbe_gbox_epon_ah0_rx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_fifo_ctl_set(cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld, cfg_sgbe_gbox_epon_ah0_rx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_fifo_ctl_get( &cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld, &cfg_sgbe_gbox_epon_ah0_rx_fifo_off);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_fifo_ctl_get( %u %u)\n", cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld, cfg_sgbe_gbox_epon_ah0_rx_fifo_off);
        if(err || cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld!=gtmv(m, 1) || cfg_sgbe_gbox_epon_ah0_rx_fifo_off!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_epon_ah0_rx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_fifo_delta_get( &sgbe_gbox_epon_ah0_rx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_fifo_delta_get( %u)\n", sgbe_gbox_epon_ah0_rx_fifo_ptr_delta);
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld=gtmv(m, 1);
        uint8_t cfg_sgbe_gbox_epon_ah0_tx_fifo_off=gtmv(m, 3);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_tx_fifo_ctl_set( %u %u)\n", cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld, cfg_sgbe_gbox_epon_ah0_tx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_tx_fifo_ctl_set(cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld, cfg_sgbe_gbox_epon_ah0_tx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_tx_fifo_ctl_get( &cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld, &cfg_sgbe_gbox_epon_ah0_tx_fifo_off);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_tx_fifo_ctl_get( %u %u)\n", cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld, cfg_sgbe_gbox_epon_ah0_tx_fifo_off);
        if(err || cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld!=gtmv(m, 1) || cfg_sgbe_gbox_epon_ah0_tx_fifo_off!=gtmv(m, 3))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_epon_ah0_tx_fifo_ptr_delta=gtmv(m, 3);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_tx_fifo_delta_get( &sgbe_gbox_epon_ah0_tx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_tx_fifo_delta_get( %u)\n", sgbe_gbox_epon_ah0_tx_fifo_ptr_delta);
    }
    {
        uint8_t cfg_sgbe_gbox_epon_ah0_gbid=gtmv(m, 2);
        bdmf_boolean cfg_sgbe_gbox_epon_ah0_gbid_en=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_gbid_force_set( %u %u)\n", cfg_sgbe_gbox_epon_ah0_gbid, cfg_sgbe_gbox_epon_ah0_gbid_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_gbid_force_set(cfg_sgbe_gbox_epon_ah0_gbid, cfg_sgbe_gbox_epon_ah0_gbid_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_gbid_force_get( &cfg_sgbe_gbox_epon_ah0_gbid, &cfg_sgbe_gbox_epon_ah0_gbid_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_gbid_force_get( %u %u)\n", cfg_sgbe_gbox_epon_ah0_gbid, cfg_sgbe_gbox_epon_ah0_gbid_en);
        if(err || cfg_sgbe_gbox_epon_ah0_gbid!=gtmv(m, 2) || cfg_sgbe_gbox_epon_ah0_gbid_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_sgbe_gbox_epon_ah0_rx_wordmode=gtmv(m, 3);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_wordmode_set( %u)\n", cfg_sgbe_gbox_epon_ah0_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_wordmode_set(cfg_sgbe_gbox_epon_ah0_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_wordmode_get( &cfg_sgbe_gbox_epon_ah0_rx_wordmode);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_wordmode_get( %u)\n", cfg_sgbe_gbox_epon_ah0_rx_wordmode);
        if(err || cfg_sgbe_gbox_epon_ah0_rx_wordmode!=gtmv(m, 3))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_sgbe_gbox_epon_ah0_rx_be_win_siz=gtmv(m, 12);
        uint16_t cfg_sgbe_gbox_epon_ah0_rx_be_win_del=gtmv(m, 12);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_be_win_set( %u %u)\n", cfg_sgbe_gbox_epon_ah0_rx_be_win_siz, cfg_sgbe_gbox_epon_ah0_rx_be_win_del);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_be_win_set(cfg_sgbe_gbox_epon_ah0_rx_be_win_siz, cfg_sgbe_gbox_epon_ah0_rx_be_win_del);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_be_win_get( &cfg_sgbe_gbox_epon_ah0_rx_be_win_siz, &cfg_sgbe_gbox_epon_ah0_rx_be_win_del);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah0_rx_be_win_get( %u %u)\n", cfg_sgbe_gbox_epon_ah0_rx_be_win_siz, cfg_sgbe_gbox_epon_ah0_rx_be_win_del);
        if(err || cfg_sgbe_gbox_epon_ah0_rx_be_win_siz!=gtmv(m, 12) || cfg_sgbe_gbox_epon_ah0_rx_be_win_del!=gtmv(m, 12))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah1_rstn=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rst_set( %u)\n", cfg_sgbe_gbox_epon_ah1_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rst_set(cfg_sgbe_gbox_epon_ah1_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rst_get( &cfg_sgbe_gbox_epon_ah1_rstn);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rst_get( %u)\n", cfg_sgbe_gbox_epon_ah1_rstn);
        if(err || cfg_sgbe_gbox_epon_ah1_rstn!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_epon_ah1_en sgbe_onu_epon_ah1_en = {.cfg_sgbe_gbox_epon_ah1_ca_onu_mode=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah1_rx_tdmr_restart_en=gtmv(m, 2), .cfg_sgbe_gbox_epon_ah1_rx_mux_selected=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah1_rx_use_mux_selected=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah1_rx_use_burst_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah1_rx_2p5g_ae_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah1_tx_2p5g_ae_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah1_tx_2g_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah1_strobe_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah1_tx_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ah1_rx_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_en_set( %u %u %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_ca_onu_mode, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_tdmr_restart_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_mux_selected, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_use_mux_selected, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_use_burst_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_2p5g_ae_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_2p5g_ae_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_2g_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_strobe_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_en_set(&sgbe_onu_epon_ah1_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_en_get( &sgbe_onu_epon_ah1_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_en_get( %u %u %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_ca_onu_mode, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_tdmr_restart_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_mux_selected, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_use_mux_selected, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_use_burst_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_2p5g_ae_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_2p5g_ae_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_2g_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_strobe_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_en, sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_en);
        if(err || sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_ca_onu_mode!=gtmv(m, 1) || sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_tdmr_restart_en!=gtmv(m, 2) || sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_mux_selected!=gtmv(m, 1) || sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_use_mux_selected!=gtmv(m, 1) || sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_use_burst_en!=gtmv(m, 1) || sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_2p5g_ae_en!=gtmv(m, 1) || sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_2p5g_ae_en!=gtmv(m, 1) || sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_2g_en!=gtmv(m, 1) || sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_strobe_en!=gtmv(m, 1) || sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_tx_en!=gtmv(m, 1) || sgbe_onu_epon_ah1_en.cfg_sgbe_gbox_epon_ah1_rx_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah1_cken_mac_clk=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_clk_ctl_set( %u)\n", cfg_sgbe_gbox_epon_ah1_cken_mac_clk);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_clk_ctl_set(cfg_sgbe_gbox_epon_ah1_cken_mac_clk);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_clk_ctl_get( &cfg_sgbe_gbox_epon_ah1_cken_mac_clk);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_clk_ctl_get( %u)\n", cfg_sgbe_gbox_epon_ah1_cken_mac_clk);
        if(err || cfg_sgbe_gbox_epon_ah1_cken_mac_clk!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld=gtmv(m, 1);
        uint8_t cfg_sgbe_gbox_epon_ah1_rx_fifo_off=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_fifo_ctl_set( %u %u)\n", cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld, cfg_sgbe_gbox_epon_ah1_rx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_fifo_ctl_set(cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld, cfg_sgbe_gbox_epon_ah1_rx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_fifo_ctl_get( &cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld, &cfg_sgbe_gbox_epon_ah1_rx_fifo_off);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_fifo_ctl_get( %u %u)\n", cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld, cfg_sgbe_gbox_epon_ah1_rx_fifo_off);
        if(err || cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld!=gtmv(m, 1) || cfg_sgbe_gbox_epon_ah1_rx_fifo_off!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_epon_ah1_rx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_fifo_delta_get( &sgbe_gbox_epon_ah1_rx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_fifo_delta_get( %u)\n", sgbe_gbox_epon_ah1_rx_fifo_ptr_delta);
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld=gtmv(m, 1);
        uint8_t cfg_sgbe_gbox_epon_ah1_tx_fifo_off=gtmv(m, 3);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_tx_fifo_ctl_set( %u %u)\n", cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld, cfg_sgbe_gbox_epon_ah1_tx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_tx_fifo_ctl_set(cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld, cfg_sgbe_gbox_epon_ah1_tx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_tx_fifo_ctl_get( &cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld, &cfg_sgbe_gbox_epon_ah1_tx_fifo_off);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_tx_fifo_ctl_get( %u %u)\n", cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld, cfg_sgbe_gbox_epon_ah1_tx_fifo_off);
        if(err || cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld!=gtmv(m, 1) || cfg_sgbe_gbox_epon_ah1_tx_fifo_off!=gtmv(m, 3))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_epon_ah1_tx_fifo_ptr_delta=gtmv(m, 3);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_tx_fifo_delta_get( &sgbe_gbox_epon_ah1_tx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_tx_fifo_delta_get( %u)\n", sgbe_gbox_epon_ah1_tx_fifo_ptr_delta);
    }
    {
        uint8_t cfg_sgbe_gbox_epon_ah1_gbid=gtmv(m, 2);
        bdmf_boolean cfg_sgbe_gbox_epon_ah1_gbid_en=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_gbid_force_set( %u %u)\n", cfg_sgbe_gbox_epon_ah1_gbid, cfg_sgbe_gbox_epon_ah1_gbid_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_gbid_force_set(cfg_sgbe_gbox_epon_ah1_gbid, cfg_sgbe_gbox_epon_ah1_gbid_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_gbid_force_get( &cfg_sgbe_gbox_epon_ah1_gbid, &cfg_sgbe_gbox_epon_ah1_gbid_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_gbid_force_get( %u %u)\n", cfg_sgbe_gbox_epon_ah1_gbid, cfg_sgbe_gbox_epon_ah1_gbid_en);
        if(err || cfg_sgbe_gbox_epon_ah1_gbid!=gtmv(m, 2) || cfg_sgbe_gbox_epon_ah1_gbid_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_sgbe_gbox_epon_ah1_rx_wordmode=gtmv(m, 3);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_wordmode_set( %u)\n", cfg_sgbe_gbox_epon_ah1_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_wordmode_set(cfg_sgbe_gbox_epon_ah1_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_wordmode_get( &cfg_sgbe_gbox_epon_ah1_rx_wordmode);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_wordmode_get( %u)\n", cfg_sgbe_gbox_epon_ah1_rx_wordmode);
        if(err || cfg_sgbe_gbox_epon_ah1_rx_wordmode!=gtmv(m, 3))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_sgbe_gbox_epon_ah1_rx_be_win_siz=gtmv(m, 12);
        uint16_t cfg_sgbe_gbox_epon_ah1_rx_be_win_del=gtmv(m, 12);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_be_win_set( %u %u)\n", cfg_sgbe_gbox_epon_ah1_rx_be_win_siz, cfg_sgbe_gbox_epon_ah1_rx_be_win_del);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_be_win_set(cfg_sgbe_gbox_epon_ah1_rx_be_win_siz, cfg_sgbe_gbox_epon_ah1_rx_be_win_del);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_be_win_get( &cfg_sgbe_gbox_epon_ah1_rx_be_win_siz, &cfg_sgbe_gbox_epon_ah1_rx_be_win_del);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ah1_rx_be_win_get( %u %u)\n", cfg_sgbe_gbox_epon_ah1_rx_be_win_siz, cfg_sgbe_gbox_epon_ah1_rx_be_win_del);
        if(err || cfg_sgbe_gbox_epon_ah1_rx_be_win_siz!=gtmv(m, 12) || cfg_sgbe_gbox_epon_ah1_rx_be_win_del!=gtmv(m, 12))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_av0_rstn=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_rst_set( %u)\n", cfg_sgbe_gbox_epon_av0_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_rst_set(cfg_sgbe_gbox_epon_av0_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_rst_get( &cfg_sgbe_gbox_epon_av0_rstn);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_rst_get( %u)\n", cfg_sgbe_gbox_epon_av0_rstn);
        if(err || cfg_sgbe_gbox_epon_av0_rstn!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_epon_av0_en sgbe_onu_epon_av0_en = {.cfg_sgbe_gbox_epon_av0_rx_tdmr_restart_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_av0_rx_mux_selected=gtmv(m, 1), .cfg_sgbe_gbox_epon_av0_rx_use_mux_selected=gtmv(m, 1), .cfg_sgbe_gbox_epon_av0_rx_use_burst_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_av0_strobe_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_av0_tx_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_av0_rx_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_en_set( %u %u %u %u %u %u %u)\n", sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_tdmr_restart_en, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_mux_selected, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_use_mux_selected, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_use_burst_en, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_strobe_en, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_tx_en, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_en_set(&sgbe_onu_epon_av0_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_en_get( &sgbe_onu_epon_av0_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_en_get( %u %u %u %u %u %u %u)\n", sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_tdmr_restart_en, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_mux_selected, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_use_mux_selected, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_use_burst_en, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_strobe_en, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_tx_en, sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_en);
        if(err || sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_tdmr_restart_en!=gtmv(m, 1) || sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_mux_selected!=gtmv(m, 1) || sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_use_mux_selected!=gtmv(m, 1) || sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_use_burst_en!=gtmv(m, 1) || sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_strobe_en!=gtmv(m, 1) || sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_tx_en!=gtmv(m, 1) || sgbe_onu_epon_av0_en.cfg_sgbe_gbox_epon_av0_rx_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_epon_av0_clk_ctl sgbe_onu_epon_av0_clk_ctl = {.cfg_sgbe_gbox_epon_av0_cken_mac_clk=gtmv(m, 1), .cfg_sgbe_gbox_epon_av0_cken_rx_clk1=gtmv(m, 1), .cfg_sgbe_gbox_epon_av0_cken_tx_clk1=gtmv(m, 1), .cfg_sgbe_gbox_epon_av0_clk644_sel=gtmv(m, 1), .cfg_sgbe_gbox_epon_av0_div4_rstn=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_clk_ctl_set( %u %u %u %u %u)\n", sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_mac_clk, sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_rx_clk1, sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_tx_clk1, sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_clk644_sel, sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_div4_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_clk_ctl_set(&sgbe_onu_epon_av0_clk_ctl);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_clk_ctl_get( &sgbe_onu_epon_av0_clk_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_clk_ctl_get( %u %u %u %u %u)\n", sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_mac_clk, sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_rx_clk1, sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_tx_clk1, sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_clk644_sel, sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_div4_rstn);
        if(err || sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_mac_clk!=gtmv(m, 1) || sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_rx_clk1!=gtmv(m, 1) || sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_cken_tx_clk1!=gtmv(m, 1) || sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_clk644_sel!=gtmv(m, 1) || sgbe_onu_epon_av0_clk_ctl.cfg_sgbe_gbox_epon_av0_div4_rstn!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_av0_tx2rx_loop_en=gtmv(m, 1);
        uint8_t cfg_sgbe_gbox_epon_av0_valid_wait=gtmv(m, 6);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_fifo_ctl_set( %u %u)\n", cfg_sgbe_gbox_epon_av0_tx2rx_loop_en, cfg_sgbe_gbox_epon_av0_valid_wait);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_fifo_ctl_set(cfg_sgbe_gbox_epon_av0_tx2rx_loop_en, cfg_sgbe_gbox_epon_av0_valid_wait);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_fifo_ctl_get( &cfg_sgbe_gbox_epon_av0_tx2rx_loop_en, &cfg_sgbe_gbox_epon_av0_valid_wait);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_fifo_ctl_get( %u %u)\n", cfg_sgbe_gbox_epon_av0_tx2rx_loop_en, cfg_sgbe_gbox_epon_av0_valid_wait);
        if(err || cfg_sgbe_gbox_epon_av0_tx2rx_loop_en!=gtmv(m, 1) || cfg_sgbe_gbox_epon_av0_valid_wait!=gtmv(m, 6))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_epon_av0_rx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_fifo_delta_get( &sgbe_gbox_epon_av0_rx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_fifo_delta_get( %u)\n", sgbe_gbox_epon_av0_rx_fifo_ptr_delta);
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld=gtmv(m, 1);
        uint8_t cfg_sgbe_gbox_epon_av0_tx_fifo_off=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_tx_fifo_ctl_set( %u %u)\n", cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld, cfg_sgbe_gbox_epon_av0_tx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_tx_fifo_ctl_set(cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld, cfg_sgbe_gbox_epon_av0_tx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_tx_fifo_ctl_get( &cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld, &cfg_sgbe_gbox_epon_av0_tx_fifo_off);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_tx_fifo_ctl_get( %u %u)\n", cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld, cfg_sgbe_gbox_epon_av0_tx_fifo_off);
        if(err || cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld!=gtmv(m, 1) || cfg_sgbe_gbox_epon_av0_tx_fifo_off!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_epon_av0_tx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_tx_fifo_delta_get( &sgbe_gbox_epon_av0_tx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_tx_fifo_delta_get( %u)\n", sgbe_gbox_epon_av0_tx_fifo_ptr_delta);
    }
    {
        uint8_t cfg_sgbe_gbox_epon_av0_gbid=gtmv(m, 2);
        bdmf_boolean cfg_sgbe_gbox_epon_av0_gbid_en=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_gbid_force_set( %u %u)\n", cfg_sgbe_gbox_epon_av0_gbid, cfg_sgbe_gbox_epon_av0_gbid_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_gbid_force_set(cfg_sgbe_gbox_epon_av0_gbid, cfg_sgbe_gbox_epon_av0_gbid_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_gbid_force_get( &cfg_sgbe_gbox_epon_av0_gbid, &cfg_sgbe_gbox_epon_av0_gbid_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_gbid_force_get( %u %u)\n", cfg_sgbe_gbox_epon_av0_gbid, cfg_sgbe_gbox_epon_av0_gbid_en);
        if(err || cfg_sgbe_gbox_epon_av0_gbid!=gtmv(m, 2) || cfg_sgbe_gbox_epon_av0_gbid_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_sgbe_gbox_epon_av0_rx_wordmode=gtmv(m, 3);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_wordmode_set( %u)\n", cfg_sgbe_gbox_epon_av0_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_wordmode_set(cfg_sgbe_gbox_epon_av0_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_wordmode_get( &cfg_sgbe_gbox_epon_av0_rx_wordmode);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_wordmode_get( %u)\n", cfg_sgbe_gbox_epon_av0_rx_wordmode);
        if(err || cfg_sgbe_gbox_epon_av0_rx_wordmode!=gtmv(m, 3))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_sgbe_gbox_epon_av0_rx_be_win_siz=gtmv(m, 12);
        uint16_t cfg_sgbe_gbox_epon_av0_rx_be_win_del=gtmv(m, 12);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_be_win_set( %u %u)\n", cfg_sgbe_gbox_epon_av0_rx_be_win_siz, cfg_sgbe_gbox_epon_av0_rx_be_win_del);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_be_win_set(cfg_sgbe_gbox_epon_av0_rx_be_win_siz, cfg_sgbe_gbox_epon_av0_rx_be_win_del);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_be_win_get( &cfg_sgbe_gbox_epon_av0_rx_be_win_siz, &cfg_sgbe_gbox_epon_av0_rx_be_win_del);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av0_rx_be_win_get( %u %u)\n", cfg_sgbe_gbox_epon_av0_rx_be_win_siz, cfg_sgbe_gbox_epon_av0_rx_be_win_del);
        if(err || cfg_sgbe_gbox_epon_av0_rx_be_win_siz!=gtmv(m, 12) || cfg_sgbe_gbox_epon_av0_rx_be_win_del!=gtmv(m, 12))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_av1_rstn=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_rst_set( %u)\n", cfg_sgbe_gbox_epon_av1_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_rst_set(cfg_sgbe_gbox_epon_av1_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_rst_get( &cfg_sgbe_gbox_epon_av1_rstn);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_rst_get( %u)\n", cfg_sgbe_gbox_epon_av1_rstn);
        if(err || cfg_sgbe_gbox_epon_av1_rstn!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_epon_av1_en sgbe_onu_epon_av1_en = {.cfg_sgbe_gbox_epon_av1_rx_tdmr_restart_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_av1_rx_mux_selected=gtmv(m, 1), .cfg_sgbe_gbox_epon_av1_rx_use_mux_selected=gtmv(m, 1), .cfg_sgbe_gbox_epon_av1_rx_use_burst_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_av1_strobe_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_av1_tx_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_av1_rx_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_en_set( %u %u %u %u %u %u %u)\n", sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_tdmr_restart_en, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_mux_selected, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_use_mux_selected, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_use_burst_en, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_strobe_en, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_tx_en, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_en_set(&sgbe_onu_epon_av1_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_en_get( &sgbe_onu_epon_av1_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_en_get( %u %u %u %u %u %u %u)\n", sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_tdmr_restart_en, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_mux_selected, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_use_mux_selected, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_use_burst_en, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_strobe_en, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_tx_en, sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_en);
        if(err || sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_tdmr_restart_en!=gtmv(m, 1) || sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_mux_selected!=gtmv(m, 1) || sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_use_mux_selected!=gtmv(m, 1) || sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_use_burst_en!=gtmv(m, 1) || sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_strobe_en!=gtmv(m, 1) || sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_tx_en!=gtmv(m, 1) || sgbe_onu_epon_av1_en.cfg_sgbe_gbox_epon_av1_rx_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_epon_av1_clk_ctl sgbe_onu_epon_av1_clk_ctl = {.cfg_sgbe_gbox_epon_av1_cken_mac_clk=gtmv(m, 1), .cfg_sgbe_gbox_epon_av1_cken_rx_clk1=gtmv(m, 1), .cfg_sgbe_gbox_epon_av1_cken_tx_clk1=gtmv(m, 1), .cfg_sgbe_gbox_epon_av1_clk644_sel=gtmv(m, 1), .cfg_sgbe_gbox_epon_av1_div4_rstn=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_clk_ctl_set( %u %u %u %u %u)\n", sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_mac_clk, sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_rx_clk1, sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_tx_clk1, sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_clk644_sel, sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_div4_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_clk_ctl_set(&sgbe_onu_epon_av1_clk_ctl);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_clk_ctl_get( &sgbe_onu_epon_av1_clk_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_clk_ctl_get( %u %u %u %u %u)\n", sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_mac_clk, sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_rx_clk1, sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_tx_clk1, sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_clk644_sel, sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_div4_rstn);
        if(err || sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_mac_clk!=gtmv(m, 1) || sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_rx_clk1!=gtmv(m, 1) || sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_cken_tx_clk1!=gtmv(m, 1) || sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_clk644_sel!=gtmv(m, 1) || sgbe_onu_epon_av1_clk_ctl.cfg_sgbe_gbox_epon_av1_div4_rstn!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_av1_tx2rx_loop_en=gtmv(m, 1);
        uint8_t cfg_sgbe_gbox_epon_av1_valid_wait=gtmv(m, 6);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_fifo_ctl_set( %u %u)\n", cfg_sgbe_gbox_epon_av1_tx2rx_loop_en, cfg_sgbe_gbox_epon_av1_valid_wait);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_fifo_ctl_set(cfg_sgbe_gbox_epon_av1_tx2rx_loop_en, cfg_sgbe_gbox_epon_av1_valid_wait);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_fifo_ctl_get( &cfg_sgbe_gbox_epon_av1_tx2rx_loop_en, &cfg_sgbe_gbox_epon_av1_valid_wait);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_fifo_ctl_get( %u %u)\n", cfg_sgbe_gbox_epon_av1_tx2rx_loop_en, cfg_sgbe_gbox_epon_av1_valid_wait);
        if(err || cfg_sgbe_gbox_epon_av1_tx2rx_loop_en!=gtmv(m, 1) || cfg_sgbe_gbox_epon_av1_valid_wait!=gtmv(m, 6))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_epon_av1_rx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_fifo_delta_get( &sgbe_gbox_epon_av1_rx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_fifo_delta_get( %u)\n", sgbe_gbox_epon_av1_rx_fifo_ptr_delta);
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld=gtmv(m, 1);
        uint8_t cfg_sgbe_gbox_epon_av1_tx_fifo_off=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_tx_fifo_ctl_set( %u %u)\n", cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld, cfg_sgbe_gbox_epon_av1_tx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_tx_fifo_ctl_set(cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld, cfg_sgbe_gbox_epon_av1_tx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_tx_fifo_ctl_get( &cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld, &cfg_sgbe_gbox_epon_av1_tx_fifo_off);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_tx_fifo_ctl_get( %u %u)\n", cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld, cfg_sgbe_gbox_epon_av1_tx_fifo_off);
        if(err || cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld!=gtmv(m, 1) || cfg_sgbe_gbox_epon_av1_tx_fifo_off!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_epon_av1_tx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_tx_fifo_delta_get( &sgbe_gbox_epon_av1_tx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_tx_fifo_delta_get( %u)\n", sgbe_gbox_epon_av1_tx_fifo_ptr_delta);
    }
    {
        uint8_t cfg_sgbe_gbox_epon_av1_gbid=gtmv(m, 2);
        bdmf_boolean cfg_sgbe_gbox_epon_av1_gbid_en=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_gbid_force_set( %u %u)\n", cfg_sgbe_gbox_epon_av1_gbid, cfg_sgbe_gbox_epon_av1_gbid_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_gbid_force_set(cfg_sgbe_gbox_epon_av1_gbid, cfg_sgbe_gbox_epon_av1_gbid_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_gbid_force_get( &cfg_sgbe_gbox_epon_av1_gbid, &cfg_sgbe_gbox_epon_av1_gbid_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_gbid_force_get( %u %u)\n", cfg_sgbe_gbox_epon_av1_gbid, cfg_sgbe_gbox_epon_av1_gbid_en);
        if(err || cfg_sgbe_gbox_epon_av1_gbid!=gtmv(m, 2) || cfg_sgbe_gbox_epon_av1_gbid_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_sgbe_gbox_epon_av1_rx_wordmode=gtmv(m, 3);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_wordmode_set( %u)\n", cfg_sgbe_gbox_epon_av1_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_wordmode_set(cfg_sgbe_gbox_epon_av1_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_wordmode_get( &cfg_sgbe_gbox_epon_av1_rx_wordmode);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_wordmode_get( %u)\n", cfg_sgbe_gbox_epon_av1_rx_wordmode);
        if(err || cfg_sgbe_gbox_epon_av1_rx_wordmode!=gtmv(m, 3))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_sgbe_gbox_epon_av1_rx_be_win_siz=gtmv(m, 12);
        uint16_t cfg_sgbe_gbox_epon_av1_rx_be_win_del=gtmv(m, 12);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_be_win_set( %u %u)\n", cfg_sgbe_gbox_epon_av1_rx_be_win_siz, cfg_sgbe_gbox_epon_av1_rx_be_win_del);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_be_win_set(cfg_sgbe_gbox_epon_av1_rx_be_win_siz, cfg_sgbe_gbox_epon_av1_rx_be_win_del);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_be_win_get( &cfg_sgbe_gbox_epon_av1_rx_be_win_siz, &cfg_sgbe_gbox_epon_av1_rx_be_win_del);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_av1_rx_be_win_get( %u %u)\n", cfg_sgbe_gbox_epon_av1_rx_be_win_siz, cfg_sgbe_gbox_epon_av1_rx_be_win_del);
        if(err || cfg_sgbe_gbox_epon_av1_rx_be_win_siz!=gtmv(m, 12) || cfg_sgbe_gbox_epon_av1_rx_be_win_del!=gtmv(m, 12))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ca_rstn=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_rst_set( %u)\n", cfg_sgbe_gbox_epon_ca_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_rst_set(cfg_sgbe_gbox_epon_ca_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_rst_get( &cfg_sgbe_gbox_epon_ca_rstn);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_rst_get( %u)\n", cfg_sgbe_gbox_epon_ca_rstn);
        if(err || cfg_sgbe_gbox_epon_ca_rstn!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ca_strobe_en=gtmv(m, 1);
        bdmf_boolean cfg_sgbe_gbox_epon_ca_tx_en=gtmv(m, 1);
        uint8_t cfg_sgbe_gbox_epon_ca_rx_en=gtmv(m, 2);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_en_set( %u %u %u)\n", cfg_sgbe_gbox_epon_ca_strobe_en, cfg_sgbe_gbox_epon_ca_tx_en, cfg_sgbe_gbox_epon_ca_rx_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_en_set(cfg_sgbe_gbox_epon_ca_strobe_en, cfg_sgbe_gbox_epon_ca_tx_en, cfg_sgbe_gbox_epon_ca_rx_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_en_get( &cfg_sgbe_gbox_epon_ca_strobe_en, &cfg_sgbe_gbox_epon_ca_tx_en, &cfg_sgbe_gbox_epon_ca_rx_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_en_get( %u %u %u)\n", cfg_sgbe_gbox_epon_ca_strobe_en, cfg_sgbe_gbox_epon_ca_tx_en, cfg_sgbe_gbox_epon_ca_rx_en);
        if(err || cfg_sgbe_gbox_epon_ca_strobe_en!=gtmv(m, 1) || cfg_sgbe_gbox_epon_ca_tx_en!=gtmv(m, 1) || cfg_sgbe_gbox_epon_ca_rx_en!=gtmv(m, 2))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ca_cken_mac_clk=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_clk_ctl_set( %u)\n", cfg_sgbe_gbox_epon_ca_cken_mac_clk);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_clk_ctl_set(cfg_sgbe_gbox_epon_ca_cken_mac_clk);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_clk_ctl_get( &cfg_sgbe_gbox_epon_ca_cken_mac_clk);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_clk_ctl_get( %u)\n", cfg_sgbe_gbox_epon_ca_cken_mac_clk);
        if(err || cfg_sgbe_gbox_epon_ca_cken_mac_clk!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_epon_ca_rx_fifo_ctl sgbe_onu_epon_ca_rx_fifo_ctl = {.cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_overflow_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_overflow_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_we_for_flush=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_we_for_flush=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx1_rate_force_val=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx1_rate_force_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx0_rate_force_val=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx0_rate_force_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx1_mux_selected=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx1_use_mux_selected=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx1_use_burst_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx0_mux_selected=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx0_use_mux_selected=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx0_use_burst_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx_force_select_val=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_rx_force_select_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_tx2rx_loop_en=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_valid_wait=gtmv(m, 6)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_fifo_ctl_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_overflow_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_overflow_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_we_for_flush, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_we_for_flush, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_rate_force_val, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_rate_force_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_rate_force_val, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_rate_force_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mux_selected, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_use_mux_selected, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_use_burst_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mux_selected, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_use_mux_selected, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_use_burst_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx_force_select_val, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx_force_select_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_tx2rx_loop_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_valid_wait);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_fifo_ctl_set(&sgbe_onu_epon_ca_rx_fifo_ctl);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_fifo_ctl_get( &sgbe_onu_epon_ca_rx_fifo_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_fifo_ctl_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_overflow_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_overflow_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_we_for_flush, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_we_for_flush, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_rate_force_val, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_rate_force_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_rate_force_val, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_rate_force_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mux_selected, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_use_mux_selected, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_use_burst_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mux_selected, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_use_mux_selected, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_use_burst_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx_force_select_val, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx_force_select_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_tx2rx_loop_en, sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_valid_wait);
        if(err || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_overflow_en!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_overflow_en!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_we_for_flush!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_we_for_flush!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_rate_force_val!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_rate_force_en!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_rate_force_val!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_rate_force_en!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_mux_selected!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_use_mux_selected!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx1_use_burst_en!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_mux_selected!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_use_mux_selected!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx0_use_burst_en!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx_force_select_val!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_rx_force_select_en!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_tx2rx_loop_en!=gtmv(m, 1) || sgbe_onu_epon_ca_rx_fifo_ctl.cfg_sgbe_gbox_epon_ca_valid_wait!=gtmv(m, 6))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_epon_ca_rx0_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx0_fifo_delta_get( &sgbe_gbox_epon_ca_rx0_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx0_fifo_delta_get( %u)\n", sgbe_gbox_epon_ca_rx0_fifo_ptr_delta);
    }
    {
        uint8_t sgbe_gbox_epon_ca_rx1_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx1_fifo_delta_get( &sgbe_gbox_epon_ca_rx1_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx1_fifo_delta_get( %u)\n", sgbe_gbox_epon_ca_rx1_fifo_ptr_delta);
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on=gtmv(m, 1);
        bdmf_boolean cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld=gtmv(m, 1);
        uint8_t cfg_sgbe_gbox_epon_ca_tx_fifo_off=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_tx_fifo_ctl_set( %u %u %u)\n", cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on, cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld, cfg_sgbe_gbox_epon_ca_tx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_tx_fifo_ctl_set(cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on, cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld, cfg_sgbe_gbox_epon_ca_tx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_tx_fifo_ctl_get( &cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on, &cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld, &cfg_sgbe_gbox_epon_ca_tx_fifo_off);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_tx_fifo_ctl_get( %u %u %u)\n", cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on, cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld, cfg_sgbe_gbox_epon_ca_tx_fifo_off);
        if(err || cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on!=gtmv(m, 1) || cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld!=gtmv(m, 1) || cfg_sgbe_gbox_epon_ca_tx_fifo_off!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_epon_ca_tx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_tx_fifo_delta_get( &sgbe_gbox_epon_ca_tx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_tx_fifo_delta_get( %u)\n", sgbe_gbox_epon_ca_tx_fifo_ptr_delta);
    }
    {
        sgbe_onu_sgbe_onu_epon_ca_gbid_force sgbe_onu_epon_ca_gbid_force = {.cfg_sgbe_gbox_epon_ca_25g_gbid=gtmv(m, 2), .cfg_sgbe_gbox_epon_ca_10g_gbid=gtmv(m, 2), .cfg_sgbe_gbox_epon_ca_gbid_force_sel=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_gbid_force=gtmv(m, 1), .cfg_sgbe_gbox_epon_ca_gbid_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_gbid_force_set( %u %u %u %u %u)\n", sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_25g_gbid, sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_10g_gbid, sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_force_sel, sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_force, sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_gbid_force_set(&sgbe_onu_epon_ca_gbid_force);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_gbid_force_get( &sgbe_onu_epon_ca_gbid_force);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_gbid_force_get( %u %u %u %u %u)\n", sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_25g_gbid, sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_10g_gbid, sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_force_sel, sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_force, sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_en);
        if(err || sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_25g_gbid!=gtmv(m, 2) || sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_10g_gbid!=gtmv(m, 2) || sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_force_sel!=gtmv(m, 1) || sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_force!=gtmv(m, 1) || sgbe_onu_epon_ca_gbid_force.cfg_sgbe_gbox_epon_ca_gbid_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel=gtmv(m, 1);
        bdmf_boolean cfg_sgbe_gbox_epon_ca_rx_wordmode_force=gtmv(m, 1);
        uint8_t cfg_sgbe_gbox_epon_ca_25g_rx_wordmode=gtmv(m, 3);
        uint8_t cfg_sgbe_gbox_epon_ca_10g_rx_wordmode=gtmv(m, 3);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_wordmode_set( %u %u %u %u)\n", cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel, cfg_sgbe_gbox_epon_ca_rx_wordmode_force, cfg_sgbe_gbox_epon_ca_25g_rx_wordmode, cfg_sgbe_gbox_epon_ca_10g_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_wordmode_set(cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel, cfg_sgbe_gbox_epon_ca_rx_wordmode_force, cfg_sgbe_gbox_epon_ca_25g_rx_wordmode, cfg_sgbe_gbox_epon_ca_10g_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_wordmode_get( &cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel, &cfg_sgbe_gbox_epon_ca_rx_wordmode_force, &cfg_sgbe_gbox_epon_ca_25g_rx_wordmode, &cfg_sgbe_gbox_epon_ca_10g_rx_wordmode);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_wordmode_get( %u %u %u %u)\n", cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel, cfg_sgbe_gbox_epon_ca_rx_wordmode_force, cfg_sgbe_gbox_epon_ca_25g_rx_wordmode, cfg_sgbe_gbox_epon_ca_10g_rx_wordmode);
        if(err || cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel!=gtmv(m, 1) || cfg_sgbe_gbox_epon_ca_rx_wordmode_force!=gtmv(m, 1) || cfg_sgbe_gbox_epon_ca_25g_rx_wordmode!=gtmv(m, 3) || cfg_sgbe_gbox_epon_ca_10g_rx_wordmode!=gtmv(m, 3))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_sgbe_gbox_epon_ca_rx0_be_win_siz=gtmv(m, 12);
        uint16_t cfg_sgbe_gbox_epon_ca_rx0_be_win_del=gtmv(m, 12);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx0_be_win_set( %u %u)\n", cfg_sgbe_gbox_epon_ca_rx0_be_win_siz, cfg_sgbe_gbox_epon_ca_rx0_be_win_del);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx0_be_win_set(cfg_sgbe_gbox_epon_ca_rx0_be_win_siz, cfg_sgbe_gbox_epon_ca_rx0_be_win_del);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx0_be_win_get( &cfg_sgbe_gbox_epon_ca_rx0_be_win_siz, &cfg_sgbe_gbox_epon_ca_rx0_be_win_del);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx0_be_win_get( %u %u)\n", cfg_sgbe_gbox_epon_ca_rx0_be_win_siz, cfg_sgbe_gbox_epon_ca_rx0_be_win_del);
        if(err || cfg_sgbe_gbox_epon_ca_rx0_be_win_siz!=gtmv(m, 12) || cfg_sgbe_gbox_epon_ca_rx0_be_win_del!=gtmv(m, 12))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_sgbe_gbox_epon_ca_rx1_be_win_siz=gtmv(m, 12);
        uint16_t cfg_sgbe_gbox_epon_ca_rx1_be_win_del=gtmv(m, 12);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx1_be_win_set( %u %u)\n", cfg_sgbe_gbox_epon_ca_rx1_be_win_siz, cfg_sgbe_gbox_epon_ca_rx1_be_win_del);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx1_be_win_set(cfg_sgbe_gbox_epon_ca_rx1_be_win_siz, cfg_sgbe_gbox_epon_ca_rx1_be_win_del);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx1_be_win_get( &cfg_sgbe_gbox_epon_ca_rx1_be_win_siz, &cfg_sgbe_gbox_epon_ca_rx1_be_win_del);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx1_be_win_get( %u %u)\n", cfg_sgbe_gbox_epon_ca_rx1_be_win_siz, cfg_sgbe_gbox_epon_ca_rx1_be_win_del);
        if(err || cfg_sgbe_gbox_epon_ca_rx1_be_win_siz!=gtmv(m, 12) || cfg_sgbe_gbox_epon_ca_rx1_be_win_del!=gtmv(m, 12))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g=gtmv(m, 4);
        uint8_t cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_rd_ptr_start_set( %u %u)\n", cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g, cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_rd_ptr_start_set(cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g, cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_rd_ptr_start_get( &cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g, &cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_epon_ca_rx_rd_ptr_start_get( %u %u)\n", cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g, cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g);
        if(err || cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g!=gtmv(m, 4) || cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_ieee_ae0_rstn=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rst_set( %u)\n", cfg_sgbe_gbox_ieee_ae0_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rst_set(cfg_sgbe_gbox_ieee_ae0_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rst_get( &cfg_sgbe_gbox_ieee_ae0_rstn);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rst_get( %u)\n", cfg_sgbe_gbox_ieee_ae0_rstn);
        if(err || cfg_sgbe_gbox_ieee_ae0_rstn!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae0_en sgbe_onu_ieee_ae0_en = {.cfg_sgbe_gbox_ieee_ae0_tx_os_mode=gtmv(m, 2), .cfg_sgbe_gbox_ieee_ae0_tx_16b40b=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_rx_mode=gtmv(m, 2), .cfg_sgbe_gbox_ieee_ae0_tx2rx_loop=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_strobe_en=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_tx_en=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_rx_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_en_set( %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_os_mode, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_16b40b, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_rx_mode, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx2rx_loop, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_strobe_en, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_en, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_rx_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_en_set(&sgbe_onu_ieee_ae0_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_en_get( &sgbe_onu_ieee_ae0_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_en_get( %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_os_mode, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_16b40b, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_rx_mode, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx2rx_loop, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_strobe_en, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_en, sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_rx_en);
        if(err || sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_os_mode!=gtmv(m, 2) || sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_16b40b!=gtmv(m, 1) || sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_rx_mode!=gtmv(m, 2) || sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx2rx_loop!=gtmv(m, 1) || sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_strobe_en!=gtmv(m, 1) || sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_tx_en!=gtmv(m, 1) || sgbe_onu_ieee_ae0_en.cfg_sgbe_gbox_ieee_ae0_rx_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel=gtmv(m, 3);
        uint8_t cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel=gtmv(m, 2);
        bdmf_boolean cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel=gtmv(m, 1);
        bdmf_boolean cfg_sgbe_gbox_ieee_ae0_cken_mac_clk=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_clk_ctl_set( %u %u %u %u)\n", cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae0_cken_mac_clk);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_clk_ctl_set(cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae0_cken_mac_clk);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_clk_ctl_get( &cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel, &cfg_sgbe_gbox_ieee_ae0_cken_mac_clk);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_clk_ctl_get( %u %u %u %u)\n", cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae0_cken_mac_clk);
        if(err || cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel!=gtmv(m, 3) || cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel!=gtmv(m, 2) || cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel!=gtmv(m, 1) || cfg_sgbe_gbox_ieee_ae0_cken_mac_clk!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_ctl sgbe_onu_ieee_ae0_rx_fifo_ctl = {.cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_rx_fifo_off_ld=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_rx_fifo_off=gtmv(m, 4)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_ctl_set( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_adv, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_rtd, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_off_ld, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_ctl_set(&sgbe_onu_ieee_ae0_rx_fifo_ctl);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_ctl_get( &sgbe_onu_ieee_ae0_rx_fifo_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_ctl_get( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_adv, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_rtd, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_off_ld, sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_off);
        if(err || sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_off_ld!=gtmv(m, 1) || sgbe_onu_ieee_ae0_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_rx_fifo_off!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_ieee_ae0_rx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_delta_get( &sgbe_gbox_ieee_ae0_rx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_rx_fifo_delta_get( %u)\n", sgbe_gbox_ieee_ae0_rx_fifo_ptr_delta);
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_ctl sgbe_onu_ieee_ae0_tx_fifo_ctl = {.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_tx_fifo_off_ld=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_tx_fifo_off=gtmv(m, 4)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_ctl_set( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_adv, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_rtd, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_off_ld, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_ctl_set(&sgbe_onu_ieee_ae0_tx_fifo_ctl);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_ctl_get( &sgbe_onu_ieee_ae0_tx_fifo_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_ctl_get( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_adv, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_rtd, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_off_ld, sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_off);
        if(err || sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_off_ld!=gtmv(m, 1) || sgbe_onu_ieee_ae0_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae0_tx_fifo_off!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_ieee_ae0_tx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_delta_get( &sgbe_gbox_ieee_ae0_tx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_tx_fifo_delta_get( %u)\n", sgbe_gbox_ieee_ae0_tx_fifo_ptr_delta);
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae0_strobe_regs sgbe_onu_ieee_ae0_strobe_regs = {.cfg_sgbe_gbox_ieee_ae0_onu_id=gtmv(m, 8), .cfg_sgbe_gbox_ieee_ae0_gbid=gtmv(m, 2), .cfg_sgbe_gbox_ieee_ae0_rate=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_unassign=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_cdr=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_rssi=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_stat=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_ranging=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae0_burst_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_strobe_regs_set( %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_onu_id, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_gbid, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_rate, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_unassign, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_cdr, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_rssi, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_stat, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_ranging, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_burst_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_strobe_regs_set(&sgbe_onu_ieee_ae0_strobe_regs);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_strobe_regs_get( &sgbe_onu_ieee_ae0_strobe_regs);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_strobe_regs_get( %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_onu_id, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_gbid, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_rate, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_unassign, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_cdr, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_rssi, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_stat, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_ranging, sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_burst_en);
        if(err || sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_onu_id!=gtmv(m, 8) || sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_gbid!=gtmv(m, 2) || sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_rate!=gtmv(m, 1) || sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_unassign!=gtmv(m, 1) || sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_cdr!=gtmv(m, 1) || sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_rssi!=gtmv(m, 1) || sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_stat!=gtmv(m, 1) || sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_ranging!=gtmv(m, 1) || sgbe_onu_ieee_ae0_strobe_regs.cfg_sgbe_gbox_ieee_ae0_burst_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_sgbe_gbox_ieee_ae0_rx_wordmode=gtmv(m, 3);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_wordmode_set( %u)\n", cfg_sgbe_gbox_ieee_ae0_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_wordmode_set(cfg_sgbe_gbox_ieee_ae0_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_wordmode_get( &cfg_sgbe_gbox_ieee_ae0_rx_wordmode);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae0_wordmode_get( %u)\n", cfg_sgbe_gbox_ieee_ae0_rx_wordmode);
        if(err || cfg_sgbe_gbox_ieee_ae0_rx_wordmode!=gtmv(m, 3))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_ieee_ae1_rstn=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rst_set( %u)\n", cfg_sgbe_gbox_ieee_ae1_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rst_set(cfg_sgbe_gbox_ieee_ae1_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rst_get( &cfg_sgbe_gbox_ieee_ae1_rstn);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rst_get( %u)\n", cfg_sgbe_gbox_ieee_ae1_rstn);
        if(err || cfg_sgbe_gbox_ieee_ae1_rstn!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae1_en sgbe_onu_ieee_ae1_en = {.cfg_sgbe_gbox_ieee_ae1_tx_os_mode=gtmv(m, 2), .cfg_sgbe_gbox_ieee_ae1_tx_16b40b=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_rx_mode=gtmv(m, 2), .cfg_sgbe_gbox_ieee_ae1_tx2rx_loop=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_strobe_en=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_tx_en=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_rx_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_en_set( %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_os_mode, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_16b40b, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_rx_mode, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx2rx_loop, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_strobe_en, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_en, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_rx_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_en_set(&sgbe_onu_ieee_ae1_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_en_get( &sgbe_onu_ieee_ae1_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_en_get( %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_os_mode, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_16b40b, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_rx_mode, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx2rx_loop, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_strobe_en, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_en, sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_rx_en);
        if(err || sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_os_mode!=gtmv(m, 2) || sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_16b40b!=gtmv(m, 1) || sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_rx_mode!=gtmv(m, 2) || sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx2rx_loop!=gtmv(m, 1) || sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_strobe_en!=gtmv(m, 1) || sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_tx_en!=gtmv(m, 1) || sgbe_onu_ieee_ae1_en.cfg_sgbe_gbox_ieee_ae1_rx_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel=gtmv(m, 3);
        uint8_t cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel=gtmv(m, 2);
        bdmf_boolean cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel=gtmv(m, 1);
        bdmf_boolean cfg_sgbe_gbox_ieee_ae1_cken_mac_clk=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_clk_ctl_set( %u %u %u %u)\n", cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae1_cken_mac_clk);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_clk_ctl_set(cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae1_cken_mac_clk);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_clk_ctl_get( &cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel, &cfg_sgbe_gbox_ieee_ae1_cken_mac_clk);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_clk_ctl_get( %u %u %u %u)\n", cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae1_cken_mac_clk);
        if(err || cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel!=gtmv(m, 3) || cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel!=gtmv(m, 2) || cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel!=gtmv(m, 1) || cfg_sgbe_gbox_ieee_ae1_cken_mac_clk!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_ctl sgbe_onu_ieee_ae1_rx_fifo_ctl = {.cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_rx_fifo_off_ld=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_rx_fifo_off=gtmv(m, 4)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_ctl_set( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_adv, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_rtd, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_off_ld, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_ctl_set(&sgbe_onu_ieee_ae1_rx_fifo_ctl);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_ctl_get( &sgbe_onu_ieee_ae1_rx_fifo_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_ctl_get( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_adv, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_rtd, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_off_ld, sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_off);
        if(err || sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_off_ld!=gtmv(m, 1) || sgbe_onu_ieee_ae1_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_rx_fifo_off!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_ieee_ae1_rx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_delta_get( &sgbe_gbox_ieee_ae1_rx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_rx_fifo_delta_get( %u)\n", sgbe_gbox_ieee_ae1_rx_fifo_ptr_delta);
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_ctl sgbe_onu_ieee_ae1_tx_fifo_ctl = {.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_tx_fifo_off_ld=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_tx_fifo_off=gtmv(m, 4)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_ctl_set( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_adv, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_rtd, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_off_ld, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_ctl_set(&sgbe_onu_ieee_ae1_tx_fifo_ctl);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_ctl_get( &sgbe_onu_ieee_ae1_tx_fifo_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_ctl_get( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_adv, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_rtd, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_off_ld, sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_off);
        if(err || sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_off_ld!=gtmv(m, 1) || sgbe_onu_ieee_ae1_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae1_tx_fifo_off!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_ieee_ae1_tx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_delta_get( &sgbe_gbox_ieee_ae1_tx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_tx_fifo_delta_get( %u)\n", sgbe_gbox_ieee_ae1_tx_fifo_ptr_delta);
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae1_strobe_regs sgbe_onu_ieee_ae1_strobe_regs = {.cfg_sgbe_gbox_ieee_ae1_onu_id=gtmv(m, 8), .cfg_sgbe_gbox_ieee_ae1_gbid=gtmv(m, 2), .cfg_sgbe_gbox_ieee_ae1_rate=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_unassign=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_cdr=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_rssi=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_stat=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_ranging=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae1_burst_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_strobe_regs_set( %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_onu_id, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_gbid, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_rate, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_unassign, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_cdr, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_rssi, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_stat, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_ranging, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_burst_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_strobe_regs_set(&sgbe_onu_ieee_ae1_strobe_regs);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_strobe_regs_get( &sgbe_onu_ieee_ae1_strobe_regs);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_strobe_regs_get( %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_onu_id, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_gbid, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_rate, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_unassign, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_cdr, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_rssi, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_stat, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_ranging, sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_burst_en);
        if(err || sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_onu_id!=gtmv(m, 8) || sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_gbid!=gtmv(m, 2) || sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_rate!=gtmv(m, 1) || sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_unassign!=gtmv(m, 1) || sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_cdr!=gtmv(m, 1) || sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_rssi!=gtmv(m, 1) || sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_stat!=gtmv(m, 1) || sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_ranging!=gtmv(m, 1) || sgbe_onu_ieee_ae1_strobe_regs.cfg_sgbe_gbox_ieee_ae1_burst_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_sgbe_gbox_ieee_ae1_rx_wordmode=gtmv(m, 3);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_wordmode_set( %u)\n", cfg_sgbe_gbox_ieee_ae1_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_wordmode_set(cfg_sgbe_gbox_ieee_ae1_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_wordmode_get( &cfg_sgbe_gbox_ieee_ae1_rx_wordmode);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae1_wordmode_get( %u)\n", cfg_sgbe_gbox_ieee_ae1_rx_wordmode);
        if(err || cfg_sgbe_gbox_ieee_ae1_rx_wordmode!=gtmv(m, 3))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_ieee_ae2_rstn=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rst_set( %u)\n", cfg_sgbe_gbox_ieee_ae2_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rst_set(cfg_sgbe_gbox_ieee_ae2_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rst_get( &cfg_sgbe_gbox_ieee_ae2_rstn);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rst_get( %u)\n", cfg_sgbe_gbox_ieee_ae2_rstn);
        if(err || cfg_sgbe_gbox_ieee_ae2_rstn!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae2_en sgbe_onu_ieee_ae2_en = {.cfg_sgbe_gbox_ieee_ae2_tx_os_mode=gtmv(m, 2), .cfg_sgbe_gbox_ieee_ae2_tx_16b40b=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_rx_mode=gtmv(m, 2), .cfg_sgbe_gbox_ieee_ae2_tx2rx_loop=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_strobe_en=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_tx_en=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_rx_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_en_set( %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_os_mode, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_16b40b, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_rx_mode, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx2rx_loop, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_strobe_en, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_en, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_rx_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_en_set(&sgbe_onu_ieee_ae2_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_en_get( &sgbe_onu_ieee_ae2_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_en_get( %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_os_mode, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_16b40b, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_rx_mode, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx2rx_loop, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_strobe_en, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_en, sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_rx_en);
        if(err || sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_os_mode!=gtmv(m, 2) || sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_16b40b!=gtmv(m, 1) || sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_rx_mode!=gtmv(m, 2) || sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx2rx_loop!=gtmv(m, 1) || sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_strobe_en!=gtmv(m, 1) || sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_tx_en!=gtmv(m, 1) || sgbe_onu_ieee_ae2_en.cfg_sgbe_gbox_ieee_ae2_rx_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel=gtmv(m, 3);
        uint8_t cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel=gtmv(m, 2);
        bdmf_boolean cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel=gtmv(m, 1);
        bdmf_boolean cfg_sgbe_gbox_ieee_ae2_cken_mac_clk=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_clk_ctl_set( %u %u %u %u)\n", cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae2_cken_mac_clk);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_clk_ctl_set(cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae2_cken_mac_clk);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_clk_ctl_get( &cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel, &cfg_sgbe_gbox_ieee_ae2_cken_mac_clk);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_clk_ctl_get( %u %u %u %u)\n", cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae2_cken_mac_clk);
        if(err || cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel!=gtmv(m, 3) || cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel!=gtmv(m, 2) || cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel!=gtmv(m, 1) || cfg_sgbe_gbox_ieee_ae2_cken_mac_clk!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_ctl sgbe_onu_ieee_ae2_rx_fifo_ctl = {.cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_rx_fifo_off_ld=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_rx_fifo_off=gtmv(m, 4)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_ctl_set( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_adv, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_rtd, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_off_ld, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_ctl_set(&sgbe_onu_ieee_ae2_rx_fifo_ctl);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_ctl_get( &sgbe_onu_ieee_ae2_rx_fifo_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_ctl_get( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_adv, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_rtd, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_off_ld, sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_off);
        if(err || sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_off_ld!=gtmv(m, 1) || sgbe_onu_ieee_ae2_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_rx_fifo_off!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_ieee_ae2_rx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_delta_get( &sgbe_gbox_ieee_ae2_rx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_rx_fifo_delta_get( %u)\n", sgbe_gbox_ieee_ae2_rx_fifo_ptr_delta);
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_ctl sgbe_onu_ieee_ae2_tx_fifo_ctl = {.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_tx_fifo_off_ld=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_tx_fifo_off=gtmv(m, 4)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_ctl_set( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_adv, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_rtd, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_off_ld, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_ctl_set(&sgbe_onu_ieee_ae2_tx_fifo_ctl);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_ctl_get( &sgbe_onu_ieee_ae2_tx_fifo_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_ctl_get( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_adv, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_rtd, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_off_ld, sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_off);
        if(err || sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_off_ld!=gtmv(m, 1) || sgbe_onu_ieee_ae2_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae2_tx_fifo_off!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_ieee_ae2_tx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_delta_get( &sgbe_gbox_ieee_ae2_tx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_tx_fifo_delta_get( %u)\n", sgbe_gbox_ieee_ae2_tx_fifo_ptr_delta);
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae2_strobe_regs sgbe_onu_ieee_ae2_strobe_regs = {.cfg_sgbe_gbox_ieee_ae2_onu_id=gtmv(m, 8), .cfg_sgbe_gbox_ieee_ae2_gbid=gtmv(m, 2), .cfg_sgbe_gbox_ieee_ae2_rate=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_unassign=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_cdr=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_rssi=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_stat=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_ranging=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae2_burst_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_strobe_regs_set( %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_onu_id, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_gbid, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_rate, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_unassign, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_cdr, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_rssi, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_stat, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_ranging, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_burst_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_strobe_regs_set(&sgbe_onu_ieee_ae2_strobe_regs);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_strobe_regs_get( &sgbe_onu_ieee_ae2_strobe_regs);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_strobe_regs_get( %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_onu_id, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_gbid, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_rate, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_unassign, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_cdr, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_rssi, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_stat, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_ranging, sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_burst_en);
        if(err || sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_onu_id!=gtmv(m, 8) || sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_gbid!=gtmv(m, 2) || sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_rate!=gtmv(m, 1) || sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_unassign!=gtmv(m, 1) || sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_cdr!=gtmv(m, 1) || sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_rssi!=gtmv(m, 1) || sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_stat!=gtmv(m, 1) || sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_ranging!=gtmv(m, 1) || sgbe_onu_ieee_ae2_strobe_regs.cfg_sgbe_gbox_ieee_ae2_burst_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_sgbe_gbox_ieee_ae2_rx_wordmode=gtmv(m, 3);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_wordmode_set( %u)\n", cfg_sgbe_gbox_ieee_ae2_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_wordmode_set(cfg_sgbe_gbox_ieee_ae2_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_wordmode_get( &cfg_sgbe_gbox_ieee_ae2_rx_wordmode);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae2_wordmode_get( %u)\n", cfg_sgbe_gbox_ieee_ae2_rx_wordmode);
        if(err || cfg_sgbe_gbox_ieee_ae2_rx_wordmode!=gtmv(m, 3))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_sgbe_gbox_ieee_ae3_rstn=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rst_set( %u)\n", cfg_sgbe_gbox_ieee_ae3_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rst_set(cfg_sgbe_gbox_ieee_ae3_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rst_get( &cfg_sgbe_gbox_ieee_ae3_rstn);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rst_get( %u)\n", cfg_sgbe_gbox_ieee_ae3_rstn);
        if(err || cfg_sgbe_gbox_ieee_ae3_rstn!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae3_en sgbe_onu_ieee_ae3_en = {.cfg_sgbe_gbox_ieee_ae3_tx_os_mode=gtmv(m, 2), .cfg_sgbe_gbox_ieee_ae3_tx_16b40b=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_rx_mode=gtmv(m, 2), .cfg_sgbe_gbox_ieee_ae3_tx2rx_loop=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_strobe_en=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_tx_en=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_rx_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_en_set( %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_os_mode, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_16b40b, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_rx_mode, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx2rx_loop, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_strobe_en, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_en, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_rx_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_en_set(&sgbe_onu_ieee_ae3_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_en_get( &sgbe_onu_ieee_ae3_en);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_en_get( %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_os_mode, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_16b40b, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_rx_mode, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx2rx_loop, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_strobe_en, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_en, sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_rx_en);
        if(err || sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_os_mode!=gtmv(m, 2) || sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_16b40b!=gtmv(m, 1) || sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_rx_mode!=gtmv(m, 2) || sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx2rx_loop!=gtmv(m, 1) || sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_strobe_en!=gtmv(m, 1) || sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_tx_en!=gtmv(m, 1) || sgbe_onu_ieee_ae3_en.cfg_sgbe_gbox_ieee_ae3_rx_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel=gtmv(m, 3);
        uint8_t cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel=gtmv(m, 2);
        bdmf_boolean cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel=gtmv(m, 1);
        bdmf_boolean cfg_sgbe_gbox_ieee_ae3_cken_mac_clk=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_clk_ctl_set( %u %u %u %u)\n", cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae3_cken_mac_clk);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_clk_ctl_set(cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae3_cken_mac_clk);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_clk_ctl_get( &cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel, &cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel, &cfg_sgbe_gbox_ieee_ae3_cken_mac_clk);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_clk_ctl_get( %u %u %u %u)\n", cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel, cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel, cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel, cfg_sgbe_gbox_ieee_ae3_cken_mac_clk);
        if(err || cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel!=gtmv(m, 3) || cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel!=gtmv(m, 2) || cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel!=gtmv(m, 1) || cfg_sgbe_gbox_ieee_ae3_cken_mac_clk!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_ctl sgbe_onu_ieee_ae3_rx_fifo_ctl = {.cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_rx_fifo_off_ld=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_rx_fifo_off=gtmv(m, 4)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_ctl_set( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_adv, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_rtd, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_off_ld, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_ctl_set(&sgbe_onu_ieee_ae3_rx_fifo_ctl);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_ctl_get( &sgbe_onu_ieee_ae3_rx_fifo_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_ctl_get( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_adv, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_rtd, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_off_ld, sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_off);
        if(err || sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_off_ld!=gtmv(m, 1) || sgbe_onu_ieee_ae3_rx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_rx_fifo_off!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_ieee_ae3_rx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_delta_get( &sgbe_gbox_ieee_ae3_rx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_rx_fifo_delta_get( %u)\n", sgbe_gbox_ieee_ae3_rx_fifo_ptr_delta);
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_ctl sgbe_onu_ieee_ae3_tx_fifo_ctl = {.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_adv=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_rtd=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_tx_fifo_off_ld=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_tx_fifo_off=gtmv(m, 4)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_ctl_set( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_adv, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_rtd, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_off_ld, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_off);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_ctl_set(&sgbe_onu_ieee_ae3_tx_fifo_ctl);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_ctl_get( &sgbe_onu_ieee_ae3_tx_fifo_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_ctl_get( %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_adv, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_rtd, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_adv, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_rtd, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_adv, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_rtd, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_off_ld, sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_off);
        if(err || sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_adv!=gtmv(m, 1) || sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_rtd!=gtmv(m, 1) || sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_off_ld!=gtmv(m, 1) || sgbe_onu_ieee_ae3_tx_fifo_ctl.cfg_sgbe_gbox_ieee_ae3_tx_fifo_off!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t sgbe_gbox_ieee_ae3_tx_fifo_ptr_delta=gtmv(m, 4);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_delta_get( &sgbe_gbox_ieee_ae3_tx_fifo_ptr_delta);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_tx_fifo_delta_get( %u)\n", sgbe_gbox_ieee_ae3_tx_fifo_ptr_delta);
    }
    {
        sgbe_onu_sgbe_onu_ieee_ae3_strobe_regs sgbe_onu_ieee_ae3_strobe_regs = {.cfg_sgbe_gbox_ieee_ae3_onu_id=gtmv(m, 8), .cfg_sgbe_gbox_ieee_ae3_gbid=gtmv(m, 2), .cfg_sgbe_gbox_ieee_ae3_rate=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_unassign=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_cdr=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_rssi=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_stat=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_ranging=gtmv(m, 1), .cfg_sgbe_gbox_ieee_ae3_burst_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_strobe_regs_set( %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_onu_id, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_gbid, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_rate, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_unassign, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_cdr, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_rssi, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_stat, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_ranging, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_burst_en);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_strobe_regs_set(&sgbe_onu_ieee_ae3_strobe_regs);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_strobe_regs_get( &sgbe_onu_ieee_ae3_strobe_regs);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_strobe_regs_get( %u %u %u %u %u %u %u %u %u)\n", sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_onu_id, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_gbid, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_rate, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_unassign, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_cdr, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_rssi, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_stat, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_ranging, sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_burst_en);
        if(err || sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_onu_id!=gtmv(m, 8) || sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_gbid!=gtmv(m, 2) || sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_rate!=gtmv(m, 1) || sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_unassign!=gtmv(m, 1) || sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_cdr!=gtmv(m, 1) || sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_rssi!=gtmv(m, 1) || sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_stat!=gtmv(m, 1) || sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_ranging!=gtmv(m, 1) || sgbe_onu_ieee_ae3_strobe_regs.cfg_sgbe_gbox_ieee_ae3_burst_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_sgbe_gbox_ieee_ae3_rx_wordmode=gtmv(m, 3);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_wordmode_set( %u)\n", cfg_sgbe_gbox_ieee_ae3_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_wordmode_set(cfg_sgbe_gbox_ieee_ae3_rx_wordmode);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_wordmode_get( &cfg_sgbe_gbox_ieee_ae3_rx_wordmode);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae3_wordmode_get( %u)\n", cfg_sgbe_gbox_ieee_ae3_rx_wordmode);
        if(err || cfg_sgbe_gbox_ieee_ae3_rx_wordmode!=gtmv(m, 3))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel=gtmv(m, 2);
        bdmf_boolean cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en=gtmv(m, 1);
        bdmf_boolean cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae_tx_tsc_clk_ctl_set( %u %u %u)\n", cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel, cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en, cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae_tx_tsc_clk_ctl_set(cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel, cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en, cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn);
        if(!err) ag_drv_sgbe_onu_sgbe_onu_ieee_ae_tx_tsc_clk_ctl_get( &cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel, &cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en, &cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn);
        if(!err) bdmf_session_print(session, "ag_drv_sgbe_onu_sgbe_onu_ieee_ae_tx_tsc_clk_ctl_get( %u %u %u)\n", cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel, cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en, cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn);
        if(err || cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel!=gtmv(m, 2) || cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en!=gtmv(m, 1) || cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    return err;
}

static int bcm_sgbe_onu_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t i;
    uint32_t j;
    uint32_t index1_start=0;
    uint32_t index1_stop;
    uint32_t index2_start=0;
    uint32_t index2_stop;
    bdmfmon_cmd_parm_t * bdmf_parm;
    const ru_reg_rec * reg;
    const ru_block_rec * blk;
    const char * enum_string = bdmfmon_enum_parm_stringval(session, 0, parm[0].value.unumber);

    if(!enum_string)
        return BDMF_ERR_INTERNAL;

    switch (parm[0].value.unumber)
    {
    case bdmf_address_sgbe_onu_spare : reg = &RU_REG(SGBE_ONU, SGBE_ONU_SPARE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_sub_rstn : reg = &RU_REG(SGBE_ONU, SGBE_ONU_SUB_RSTN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_sw_int_en : reg = &RU_REG(SGBE_ONU, SGBE_ONU_SW_INT_EN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_int : reg = &RU_REG(SGBE_ONU, SGBE_ONU_INT); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_int_en : reg = &RU_REG(SGBE_ONU, SGBE_ONU_INT_EN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_gbox_epon_int : reg = &RU_REG(SGBE_ONU, SGBE_ONU_GBOX_EPON_INT); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_gbox_epon_int_en : reg = &RU_REG(SGBE_ONU, SGBE_ONU_GBOX_EPON_INT_EN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_gbox_ieee_int : reg = &RU_REG(SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_gbox_ieee_int_en : reg = &RU_REG(SGBE_ONU, SGBE_ONU_GBOX_IEEE_INT_EN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah0_rst : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH0_RST); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah0_en : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH0_EN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah0_clk_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH0_CLK_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah0_rx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH0_RX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah0_rx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH0_RX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah0_tx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH0_TX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah0_tx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH0_TX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah0_gbid_force : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH0_GBID_FORCE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah0_wordmode : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH0_WORDMODE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah0_rx_be_win : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH0_RX_BE_WIN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah1_rst : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH1_RST); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah1_en : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH1_EN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah1_clk_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH1_CLK_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah1_rx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH1_RX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah1_rx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH1_RX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah1_tx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH1_TX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah1_tx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH1_TX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah1_gbid_force : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH1_GBID_FORCE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah1_wordmode : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH1_WORDMODE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ah1_rx_be_win : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AH1_RX_BE_WIN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av0_rst : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV0_RST); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av0_en : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV0_EN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av0_clk_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV0_CLK_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av0_rx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV0_RX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av0_rx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV0_RX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av0_tx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV0_TX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av0_tx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV0_TX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av0_gbid_force : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV0_GBID_FORCE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av0_rx_wordmode : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV0_RX_WORDMODE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av0_rx_be_win : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV0_RX_BE_WIN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av1_rst : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV1_RST); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av1_en : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV1_EN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av1_clk_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV1_CLK_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av1_rx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV1_RX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av1_rx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV1_RX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av1_tx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV1_TX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av1_tx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV1_TX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av1_gbid_force : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV1_GBID_FORCE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av1_rx_wordmode : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV1_RX_WORDMODE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_av1_rx_be_win : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_AV1_RX_BE_WIN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ca_rst : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_CA_RST); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ca_en : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_CA_EN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ca_clk_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_CA_CLK_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ca_rx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_CA_RX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ca_rx0_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_CA_RX0_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ca_rx1_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_CA_RX1_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ca_tx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_CA_TX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ca_tx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_CA_TX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ca_gbid_force : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_CA_GBID_FORCE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ca_rx_wordmode : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_CA_RX_WORDMODE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ca_rx0_be_win : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_CA_RX0_BE_WIN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ca_rx1_be_win : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_CA_RX1_BE_WIN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_epon_ca_rx_rd_ptr_start : reg = &RU_REG(SGBE_ONU, SGBE_ONU_EPON_CA_RX_RD_PTR_START); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae0_rst : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE0_RST); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae0_en : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE0_EN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae0_clk_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE0_CLK_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae0_rx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae0_rx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae0_tx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae0_tx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae0_strobe_regs : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE0_STROBE_REGS); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae0_wordmode : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE0_WORDMODE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae1_rst : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE1_RST); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae1_en : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE1_EN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae1_clk_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE1_CLK_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae1_rx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae1_rx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae1_tx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae1_tx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae1_strobe_regs : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE1_STROBE_REGS); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae1_wordmode : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE1_WORDMODE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae2_rst : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE2_RST); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae2_en : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE2_EN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae2_clk_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE2_CLK_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae2_rx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae2_rx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae2_tx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae2_tx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae2_strobe_regs : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE2_STROBE_REGS); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae2_wordmode : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE2_WORDMODE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae3_rst : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE3_RST); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae3_en : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE3_EN); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae3_clk_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE3_CLK_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae3_rx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae3_rx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae3_tx_fifo_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_CTL); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae3_tx_fifo_delta : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae3_strobe_regs : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE3_STROBE_REGS); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae3_wordmode : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE3_WORDMODE); blk = &RU_BLK(SGBE_ONU); break;
    case bdmf_address_sgbe_onu_ieee_ae_tx_tsc_clk_ctl : reg = &RU_REG(SGBE_ONU, SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL); blk = &RU_BLK(SGBE_ONU); break;
    default :
        return BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    if((bdmf_parm = bdmfmon_find_named_parm(session,"index1")))
    {
        index1_start = bdmf_parm->value.unumber;
        index1_stop = index1_start + 1;
    }
    else
        index1_stop = blk->addr_count;
    if((bdmf_parm = bdmfmon_find_named_parm(session,"index2")))
    {
        index2_start = bdmf_parm->value.unumber;
        index2_stop = index2_start + 1;
    }
    else
        index2_stop = reg->ram_count + 1;
    if(index1_stop > blk->addr_count)
    {
        bdmf_session_print(session, "index1 (%u) is out of range (%u).\n", index1_stop, blk->addr_count);
        return BDMF_ERR_RANGE;
    }
    if(index2_stop > (reg->ram_count + 1))
    {
        bdmf_session_print(session, "index2 (%u) is out of range (%u).\n", index2_stop, reg->ram_count + 1);
        return BDMF_ERR_RANGE;
    }
    if(reg->ram_count)
        for (i = index1_start; i < index1_stop; i++)
        {
            bdmf_session_print(session, "index1 = %u\n", i);
            for (j = index2_start; j < index2_stop; j++)
                bdmf_session_print(session, 	 "(%5u) 0x%08X\n", j, (uint32_t)((uint32_t*)(blk->addr[i] + reg->addr) + j));
        }
    else
        for (i = index1_start; i < index1_stop; i++)
            bdmf_session_print(session, "(%3u) 0x%08X\n", i, (uint32_t)((uint32_t*)(blk->addr[i] + reg->addr)));
    return 0;
}

bdmfmon_handle_t ag_drv_sgbe_onu_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "sgbe_onu"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "sgbe_onu", "sgbe_onu", NULL);

    {
        static bdmfmon_cmd_parm_t set_sgbe_onu_spare[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_top_spare_regs", "cfg_sgbe_top_spare_regs", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_sub_rstn[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_switch_regs_rstn", "cfg_sgbe_switch_regs_rstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_sw_int_en[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_top_sw_int", "cfg_sgbe_top_sw_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_int[]={
            BDMFMON_MAKE_PARM("sgbe_switch_int", "sgbe_switch_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_top_ack_timeout_int", "sgbe_top_ack_timeout_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_top_regs_err_int", "sgbe_top_regs_err_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_top_sw_int", "sgbe_top_sw_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_int_en[]={
            BDMFMON_MAKE_PARM("sgbe_switch_int_en", "sgbe_switch_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_top_ack_timeout_int_en", "sgbe_top_ack_timeout_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_top_regs_err_int_en", "sgbe_top_regs_err_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_top_sw_int_en", "sgbe_top_sw_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_gbox_epon_int[]={
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_ca_tx_fifo_ptr_col_int", "sgbe_gbox_epon_ca_tx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_ca_rx1_fifo_overflow_int", "sgbe_gbox_epon_ca_rx1_fifo_overflow_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_ca_rx0_fifo_overflow_int", "sgbe_gbox_epon_ca_rx0_fifo_overflow_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_av1_tx_fifo_ptr_col_int", "sgbe_gbox_epon_av1_tx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_av1_rx_fifo_overflow_int", "sgbe_gbox_epon_av1_rx_fifo_overflow_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_av0_tx_fifo_ptr_col_int", "sgbe_gbox_epon_av0_tx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_av0_rx_fifo_overflow_int", "sgbe_gbox_epon_av0_rx_fifo_overflow_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int", "sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int", "sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int", "sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int", "sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_gbox_epon_int_en[]={
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_ca_tx_fifo_ptr_col_int_en", "sgbe_gbox_epon_ca_tx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_ca_rx1_fifo_overflow_int_en", "sgbe_gbox_epon_ca_rx1_fifo_overflow_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_ca_rx0_fifo_overflow_int_en", "sgbe_gbox_epon_ca_rx0_fifo_overflow_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_av1_tx_fifo_ptr_col_int_en", "sgbe_gbox_epon_av1_tx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_av1_rx_fifo_overflow_int_en", "sgbe_gbox_epon_av1_rx_fifo_overflow_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_av0_tx_fifo_ptr_col_int_en", "sgbe_gbox_epon_av0_tx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_av0_rx_fifo_overflow_int_en", "sgbe_gbox_epon_av0_rx_fifo_overflow_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int_en", "sgbe_gbox_epon_ah1_tx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int_en", "sgbe_gbox_epon_ah1_rx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int_en", "sgbe_gbox_epon_ah0_tx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int_en", "sgbe_gbox_epon_ah0_rx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_gbox_ieee_int[]={
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int", "sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int", "sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int", "sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int", "sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int", "sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int", "sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int", "sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int", "sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_gbox_ieee_int_en[]={
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int_en", "sgbe_gbox_ieee_ae3_tx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int_en", "sgbe_gbox_ieee_ae3_rx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int_en", "sgbe_gbox_ieee_ae2_tx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int_en", "sgbe_gbox_ieee_ae2_rx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int_en", "sgbe_gbox_ieee_ae1_tx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int_en", "sgbe_gbox_ieee_ae1_rx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int_en", "sgbe_gbox_ieee_ae0_tx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int_en", "sgbe_gbox_ieee_ae0_rx_fifo_ptr_col_int_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah0_rst[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_rstn", "cfg_sgbe_gbox_epon_ah0_rstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah0_en[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_ca_onu_mode", "cfg_sgbe_gbox_epon_ah0_ca_onu_mode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_rx_tdmr_restart_en", "cfg_sgbe_gbox_epon_ah0_rx_tdmr_restart_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_rx_mux_selected", "cfg_sgbe_gbox_epon_ah0_rx_mux_selected", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_rx_use_mux_selected", "cfg_sgbe_gbox_epon_ah0_rx_use_mux_selected", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_rx_use_burst_en", "cfg_sgbe_gbox_epon_ah0_rx_use_burst_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_rx_2p5g_ae_en", "cfg_sgbe_gbox_epon_ah0_rx_2p5g_ae_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_tx_2p5g_ae_en", "cfg_sgbe_gbox_epon_ah0_tx_2p5g_ae_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_tx_2g_en", "cfg_sgbe_gbox_epon_ah0_tx_2g_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_strobe_en", "cfg_sgbe_gbox_epon_ah0_strobe_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_tx_en", "cfg_sgbe_gbox_epon_ah0_tx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_rx_en", "cfg_sgbe_gbox_epon_ah0_rx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah0_clk_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_cken_mac_clk", "cfg_sgbe_gbox_epon_ah0_cken_mac_clk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah0_rx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld", "cfg_sgbe_gbox_epon_ah0_rx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_rx_fifo_off", "cfg_sgbe_gbox_epon_ah0_rx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah0_tx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld", "cfg_sgbe_gbox_epon_ah0_tx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_tx_fifo_off", "cfg_sgbe_gbox_epon_ah0_tx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah0_gbid_force[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_gbid", "cfg_sgbe_gbox_epon_ah0_gbid", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_gbid_en", "cfg_sgbe_gbox_epon_ah0_gbid_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah0_wordmode[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_rx_wordmode", "cfg_sgbe_gbox_epon_ah0_rx_wordmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah0_rx_be_win[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_rx_be_win_siz", "cfg_sgbe_gbox_epon_ah0_rx_be_win_siz", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah0_rx_be_win_del", "cfg_sgbe_gbox_epon_ah0_rx_be_win_del", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah1_rst[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_rstn", "cfg_sgbe_gbox_epon_ah1_rstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah1_en[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_ca_onu_mode", "cfg_sgbe_gbox_epon_ah1_ca_onu_mode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_rx_tdmr_restart_en", "cfg_sgbe_gbox_epon_ah1_rx_tdmr_restart_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_rx_mux_selected", "cfg_sgbe_gbox_epon_ah1_rx_mux_selected", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_rx_use_mux_selected", "cfg_sgbe_gbox_epon_ah1_rx_use_mux_selected", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_rx_use_burst_en", "cfg_sgbe_gbox_epon_ah1_rx_use_burst_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_rx_2p5g_ae_en", "cfg_sgbe_gbox_epon_ah1_rx_2p5g_ae_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_tx_2p5g_ae_en", "cfg_sgbe_gbox_epon_ah1_tx_2p5g_ae_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_tx_2g_en", "cfg_sgbe_gbox_epon_ah1_tx_2g_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_strobe_en", "cfg_sgbe_gbox_epon_ah1_strobe_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_tx_en", "cfg_sgbe_gbox_epon_ah1_tx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_rx_en", "cfg_sgbe_gbox_epon_ah1_rx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah1_clk_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_cken_mac_clk", "cfg_sgbe_gbox_epon_ah1_cken_mac_clk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah1_rx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld", "cfg_sgbe_gbox_epon_ah1_rx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_rx_fifo_off", "cfg_sgbe_gbox_epon_ah1_rx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah1_tx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld", "cfg_sgbe_gbox_epon_ah1_tx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_tx_fifo_off", "cfg_sgbe_gbox_epon_ah1_tx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah1_gbid_force[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_gbid", "cfg_sgbe_gbox_epon_ah1_gbid", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_gbid_en", "cfg_sgbe_gbox_epon_ah1_gbid_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah1_wordmode[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_rx_wordmode", "cfg_sgbe_gbox_epon_ah1_rx_wordmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ah1_rx_be_win[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_rx_be_win_siz", "cfg_sgbe_gbox_epon_ah1_rx_be_win_siz", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ah1_rx_be_win_del", "cfg_sgbe_gbox_epon_ah1_rx_be_win_del", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av0_rst[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_rstn", "cfg_sgbe_gbox_epon_av0_rstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av0_en[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_rx_tdmr_restart_en", "cfg_sgbe_gbox_epon_av0_rx_tdmr_restart_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_rx_mux_selected", "cfg_sgbe_gbox_epon_av0_rx_mux_selected", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_rx_use_mux_selected", "cfg_sgbe_gbox_epon_av0_rx_use_mux_selected", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_rx_use_burst_en", "cfg_sgbe_gbox_epon_av0_rx_use_burst_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_strobe_en", "cfg_sgbe_gbox_epon_av0_strobe_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_tx_en", "cfg_sgbe_gbox_epon_av0_tx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_rx_en", "cfg_sgbe_gbox_epon_av0_rx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av0_clk_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_cken_mac_clk", "cfg_sgbe_gbox_epon_av0_cken_mac_clk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_cken_rx_clk1", "cfg_sgbe_gbox_epon_av0_cken_rx_clk1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_cken_tx_clk1", "cfg_sgbe_gbox_epon_av0_cken_tx_clk1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_clk644_sel", "cfg_sgbe_gbox_epon_av0_clk644_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_div4_rstn", "cfg_sgbe_gbox_epon_av0_div4_rstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av0_rx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_tx2rx_loop_en", "cfg_sgbe_gbox_epon_av0_tx2rx_loop_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_valid_wait", "cfg_sgbe_gbox_epon_av0_valid_wait", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av0_tx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld", "cfg_sgbe_gbox_epon_av0_tx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_tx_fifo_off", "cfg_sgbe_gbox_epon_av0_tx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av0_gbid_force[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_gbid", "cfg_sgbe_gbox_epon_av0_gbid", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_gbid_en", "cfg_sgbe_gbox_epon_av0_gbid_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av0_rx_wordmode[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_rx_wordmode", "cfg_sgbe_gbox_epon_av0_rx_wordmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av0_rx_be_win[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_rx_be_win_siz", "cfg_sgbe_gbox_epon_av0_rx_be_win_siz", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av0_rx_be_win_del", "cfg_sgbe_gbox_epon_av0_rx_be_win_del", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av1_rst[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_rstn", "cfg_sgbe_gbox_epon_av1_rstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av1_en[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_rx_tdmr_restart_en", "cfg_sgbe_gbox_epon_av1_rx_tdmr_restart_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_rx_mux_selected", "cfg_sgbe_gbox_epon_av1_rx_mux_selected", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_rx_use_mux_selected", "cfg_sgbe_gbox_epon_av1_rx_use_mux_selected", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_rx_use_burst_en", "cfg_sgbe_gbox_epon_av1_rx_use_burst_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_strobe_en", "cfg_sgbe_gbox_epon_av1_strobe_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_tx_en", "cfg_sgbe_gbox_epon_av1_tx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_rx_en", "cfg_sgbe_gbox_epon_av1_rx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av1_clk_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_cken_mac_clk", "cfg_sgbe_gbox_epon_av1_cken_mac_clk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_cken_rx_clk1", "cfg_sgbe_gbox_epon_av1_cken_rx_clk1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_cken_tx_clk1", "cfg_sgbe_gbox_epon_av1_cken_tx_clk1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_clk644_sel", "cfg_sgbe_gbox_epon_av1_clk644_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_div4_rstn", "cfg_sgbe_gbox_epon_av1_div4_rstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av1_rx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_tx2rx_loop_en", "cfg_sgbe_gbox_epon_av1_tx2rx_loop_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_valid_wait", "cfg_sgbe_gbox_epon_av1_valid_wait", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av1_tx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld", "cfg_sgbe_gbox_epon_av1_tx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_tx_fifo_off", "cfg_sgbe_gbox_epon_av1_tx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av1_gbid_force[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_gbid", "cfg_sgbe_gbox_epon_av1_gbid", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_gbid_en", "cfg_sgbe_gbox_epon_av1_gbid_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av1_rx_wordmode[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_rx_wordmode", "cfg_sgbe_gbox_epon_av1_rx_wordmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_av1_rx_be_win[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_rx_be_win_siz", "cfg_sgbe_gbox_epon_av1_rx_be_win_siz", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_av1_rx_be_win_del", "cfg_sgbe_gbox_epon_av1_rx_be_win_del", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ca_rst[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rstn", "cfg_sgbe_gbox_epon_ca_rstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ca_en[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_strobe_en", "cfg_sgbe_gbox_epon_ca_strobe_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_tx_en", "cfg_sgbe_gbox_epon_ca_tx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx_en", "cfg_sgbe_gbox_epon_ca_rx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ca_clk_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_cken_mac_clk", "cfg_sgbe_gbox_epon_ca_cken_mac_clk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ca_rx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_overflow_en", "cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_overflow_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_overflow_en", "cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_overflow_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_we_for_flush", "cfg_sgbe_gbox_epon_ca_rx1_mask_fifo_we_for_flush", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_we_for_flush", "cfg_sgbe_gbox_epon_ca_rx0_mask_fifo_we_for_flush", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx1_rate_force_val", "cfg_sgbe_gbox_epon_ca_rx1_rate_force_val", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx1_rate_force_en", "cfg_sgbe_gbox_epon_ca_rx1_rate_force_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx0_rate_force_val", "cfg_sgbe_gbox_epon_ca_rx0_rate_force_val", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx0_rate_force_en", "cfg_sgbe_gbox_epon_ca_rx0_rate_force_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx1_mux_selected", "cfg_sgbe_gbox_epon_ca_rx1_mux_selected", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx1_use_mux_selected", "cfg_sgbe_gbox_epon_ca_rx1_use_mux_selected", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx1_use_burst_en", "cfg_sgbe_gbox_epon_ca_rx1_use_burst_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx0_mux_selected", "cfg_sgbe_gbox_epon_ca_rx0_mux_selected", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx0_use_mux_selected", "cfg_sgbe_gbox_epon_ca_rx0_use_mux_selected", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx0_use_burst_en", "cfg_sgbe_gbox_epon_ca_rx0_use_burst_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx_force_select_val", "cfg_sgbe_gbox_epon_ca_rx_force_select_val", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx_force_select_en", "cfg_sgbe_gbox_epon_ca_rx_force_select_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_tx2rx_loop_en", "cfg_sgbe_gbox_epon_ca_tx2rx_loop_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_valid_wait", "cfg_sgbe_gbox_epon_ca_valid_wait", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ca_tx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on", "cfg_sgbe_gbox_epon_ca_tx_fifo_force_vld_on", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld", "cfg_sgbe_gbox_epon_ca_tx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_tx_fifo_off", "cfg_sgbe_gbox_epon_ca_tx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ca_gbid_force[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_25g_gbid", "cfg_sgbe_gbox_epon_ca_25g_gbid", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_10g_gbid", "cfg_sgbe_gbox_epon_ca_10g_gbid", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_gbid_force_sel", "cfg_sgbe_gbox_epon_ca_gbid_force_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_gbid_force", "cfg_sgbe_gbox_epon_ca_gbid_force", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_gbid_en", "cfg_sgbe_gbox_epon_ca_gbid_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ca_rx_wordmode[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel", "cfg_sgbe_gbox_epon_ca_rx_wordmode_force_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx_wordmode_force", "cfg_sgbe_gbox_epon_ca_rx_wordmode_force", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_25g_rx_wordmode", "cfg_sgbe_gbox_epon_ca_25g_rx_wordmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_10g_rx_wordmode", "cfg_sgbe_gbox_epon_ca_10g_rx_wordmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ca_rx0_be_win[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx0_be_win_siz", "cfg_sgbe_gbox_epon_ca_rx0_be_win_siz", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx0_be_win_del", "cfg_sgbe_gbox_epon_ca_rx0_be_win_del", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ca_rx1_be_win[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx1_be_win_siz", "cfg_sgbe_gbox_epon_ca_rx1_be_win_siz", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rx1_be_win_del", "cfg_sgbe_gbox_epon_ca_rx1_be_win_del", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_epon_ca_rx_rd_ptr_start[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g", "cfg_sgbe_gbox_epon_ca_rd_ptr_start_25g", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g", "cfg_sgbe_gbox_epon_ca_rd_ptr_start_10g", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae0_rst[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rstn", "cfg_sgbe_gbox_ieee_ae0_rstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae0_en[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_tx_os_mode", "cfg_sgbe_gbox_ieee_ae0_tx_os_mode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_tx_16b40b", "cfg_sgbe_gbox_ieee_ae0_tx_16b40b", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rx_mode", "cfg_sgbe_gbox_ieee_ae0_rx_mode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_tx2rx_loop", "cfg_sgbe_gbox_ieee_ae0_tx2rx_loop", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_strobe_en", "cfg_sgbe_gbox_ieee_ae0_strobe_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_tx_en", "cfg_sgbe_gbox_ieee_ae0_tx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rx_en", "cfg_sgbe_gbox_ieee_ae0_rx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae0_clk_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel", "cfg_sgbe_gbox_ieee_ae0_tx_clk_div_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel", "cfg_sgbe_gbox_ieee_ae0_rx_clk_div_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel", "cfg_sgbe_gbox_ieee_ae0_mac_rx_clk_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_cken_mac_clk", "cfg_sgbe_gbox_ieee_ae0_cken_mac_clk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae0_rx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_adv", "cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_rtd", "cfg_sgbe_gbox_ieee_ae0_rx_fifo_rd_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_adv", "cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_rtd", "cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_adv", "cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_rtd", "cfg_sgbe_gbox_ieee_ae0_rx_fifo_wr_gear_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rx_fifo_off_ld", "cfg_sgbe_gbox_ieee_ae0_rx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rx_fifo_off", "cfg_sgbe_gbox_ieee_ae0_rx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae0_tx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_adv", "cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_rtd", "cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_adv", "cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_rtd", "cfg_sgbe_gbox_ieee_ae0_tx_fifo_rd_gear_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_adv", "cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_rtd", "cfg_sgbe_gbox_ieee_ae0_tx_fifo_wr_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_tx_fifo_off_ld", "cfg_sgbe_gbox_ieee_ae0_tx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_tx_fifo_off", "cfg_sgbe_gbox_ieee_ae0_tx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae0_strobe_regs[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_onu_id", "cfg_sgbe_gbox_ieee_ae0_onu_id", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_gbid", "cfg_sgbe_gbox_ieee_ae0_gbid", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rate", "cfg_sgbe_gbox_ieee_ae0_rate", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_unassign", "cfg_sgbe_gbox_ieee_ae0_unassign", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_cdr", "cfg_sgbe_gbox_ieee_ae0_cdr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rssi", "cfg_sgbe_gbox_ieee_ae0_rssi", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_stat", "cfg_sgbe_gbox_ieee_ae0_stat", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_ranging", "cfg_sgbe_gbox_ieee_ae0_ranging", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_burst_en", "cfg_sgbe_gbox_ieee_ae0_burst_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae0_wordmode[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae0_rx_wordmode", "cfg_sgbe_gbox_ieee_ae0_rx_wordmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae1_rst[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rstn", "cfg_sgbe_gbox_ieee_ae1_rstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae1_en[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_tx_os_mode", "cfg_sgbe_gbox_ieee_ae1_tx_os_mode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_tx_16b40b", "cfg_sgbe_gbox_ieee_ae1_tx_16b40b", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rx_mode", "cfg_sgbe_gbox_ieee_ae1_rx_mode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_tx2rx_loop", "cfg_sgbe_gbox_ieee_ae1_tx2rx_loop", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_strobe_en", "cfg_sgbe_gbox_ieee_ae1_strobe_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_tx_en", "cfg_sgbe_gbox_ieee_ae1_tx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rx_en", "cfg_sgbe_gbox_ieee_ae1_rx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae1_clk_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel", "cfg_sgbe_gbox_ieee_ae1_tx_clk_div_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel", "cfg_sgbe_gbox_ieee_ae1_rx_clk_div_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel", "cfg_sgbe_gbox_ieee_ae1_mac_rx_clk_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_cken_mac_clk", "cfg_sgbe_gbox_ieee_ae1_cken_mac_clk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae1_rx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_adv", "cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_rtd", "cfg_sgbe_gbox_ieee_ae1_rx_fifo_rd_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_adv", "cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_rtd", "cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_adv", "cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_rtd", "cfg_sgbe_gbox_ieee_ae1_rx_fifo_wr_gear_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rx_fifo_off_ld", "cfg_sgbe_gbox_ieee_ae1_rx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rx_fifo_off", "cfg_sgbe_gbox_ieee_ae1_rx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae1_tx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_adv", "cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_rtd", "cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_adv", "cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_rtd", "cfg_sgbe_gbox_ieee_ae1_tx_fifo_rd_gear_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_adv", "cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_rtd", "cfg_sgbe_gbox_ieee_ae1_tx_fifo_wr_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_tx_fifo_off_ld", "cfg_sgbe_gbox_ieee_ae1_tx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_tx_fifo_off", "cfg_sgbe_gbox_ieee_ae1_tx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae1_strobe_regs[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_onu_id", "cfg_sgbe_gbox_ieee_ae1_onu_id", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_gbid", "cfg_sgbe_gbox_ieee_ae1_gbid", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rate", "cfg_sgbe_gbox_ieee_ae1_rate", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_unassign", "cfg_sgbe_gbox_ieee_ae1_unassign", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_cdr", "cfg_sgbe_gbox_ieee_ae1_cdr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rssi", "cfg_sgbe_gbox_ieee_ae1_rssi", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_stat", "cfg_sgbe_gbox_ieee_ae1_stat", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_ranging", "cfg_sgbe_gbox_ieee_ae1_ranging", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_burst_en", "cfg_sgbe_gbox_ieee_ae1_burst_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae1_wordmode[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae1_rx_wordmode", "cfg_sgbe_gbox_ieee_ae1_rx_wordmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae2_rst[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rstn", "cfg_sgbe_gbox_ieee_ae2_rstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae2_en[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_tx_os_mode", "cfg_sgbe_gbox_ieee_ae2_tx_os_mode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_tx_16b40b", "cfg_sgbe_gbox_ieee_ae2_tx_16b40b", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rx_mode", "cfg_sgbe_gbox_ieee_ae2_rx_mode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_tx2rx_loop", "cfg_sgbe_gbox_ieee_ae2_tx2rx_loop", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_strobe_en", "cfg_sgbe_gbox_ieee_ae2_strobe_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_tx_en", "cfg_sgbe_gbox_ieee_ae2_tx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rx_en", "cfg_sgbe_gbox_ieee_ae2_rx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae2_clk_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel", "cfg_sgbe_gbox_ieee_ae2_tx_clk_div_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel", "cfg_sgbe_gbox_ieee_ae2_rx_clk_div_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel", "cfg_sgbe_gbox_ieee_ae2_mac_rx_clk_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_cken_mac_clk", "cfg_sgbe_gbox_ieee_ae2_cken_mac_clk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae2_rx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_adv", "cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_rtd", "cfg_sgbe_gbox_ieee_ae2_rx_fifo_rd_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_adv", "cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_rtd", "cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_adv", "cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_rtd", "cfg_sgbe_gbox_ieee_ae2_rx_fifo_wr_gear_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rx_fifo_off_ld", "cfg_sgbe_gbox_ieee_ae2_rx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rx_fifo_off", "cfg_sgbe_gbox_ieee_ae2_rx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae2_tx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_adv", "cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_rtd", "cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_adv", "cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_rtd", "cfg_sgbe_gbox_ieee_ae2_tx_fifo_rd_gear_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_adv", "cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_rtd", "cfg_sgbe_gbox_ieee_ae2_tx_fifo_wr_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_tx_fifo_off_ld", "cfg_sgbe_gbox_ieee_ae2_tx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_tx_fifo_off", "cfg_sgbe_gbox_ieee_ae2_tx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae2_strobe_regs[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_onu_id", "cfg_sgbe_gbox_ieee_ae2_onu_id", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_gbid", "cfg_sgbe_gbox_ieee_ae2_gbid", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rate", "cfg_sgbe_gbox_ieee_ae2_rate", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_unassign", "cfg_sgbe_gbox_ieee_ae2_unassign", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_cdr", "cfg_sgbe_gbox_ieee_ae2_cdr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rssi", "cfg_sgbe_gbox_ieee_ae2_rssi", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_stat", "cfg_sgbe_gbox_ieee_ae2_stat", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_ranging", "cfg_sgbe_gbox_ieee_ae2_ranging", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_burst_en", "cfg_sgbe_gbox_ieee_ae2_burst_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae2_wordmode[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae2_rx_wordmode", "cfg_sgbe_gbox_ieee_ae2_rx_wordmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae3_rst[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rstn", "cfg_sgbe_gbox_ieee_ae3_rstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae3_en[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_tx_os_mode", "cfg_sgbe_gbox_ieee_ae3_tx_os_mode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_tx_16b40b", "cfg_sgbe_gbox_ieee_ae3_tx_16b40b", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rx_mode", "cfg_sgbe_gbox_ieee_ae3_rx_mode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_tx2rx_loop", "cfg_sgbe_gbox_ieee_ae3_tx2rx_loop", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_strobe_en", "cfg_sgbe_gbox_ieee_ae3_strobe_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_tx_en", "cfg_sgbe_gbox_ieee_ae3_tx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rx_en", "cfg_sgbe_gbox_ieee_ae3_rx_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae3_clk_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel", "cfg_sgbe_gbox_ieee_ae3_tx_clk_div_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel", "cfg_sgbe_gbox_ieee_ae3_rx_clk_div_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel", "cfg_sgbe_gbox_ieee_ae3_mac_rx_clk_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_cken_mac_clk", "cfg_sgbe_gbox_ieee_ae3_cken_mac_clk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae3_rx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_adv", "cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_rtd", "cfg_sgbe_gbox_ieee_ae3_rx_fifo_rd_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_adv", "cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_rtd", "cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_adv", "cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_rtd", "cfg_sgbe_gbox_ieee_ae3_rx_fifo_wr_gear_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rx_fifo_off_ld", "cfg_sgbe_gbox_ieee_ae3_rx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rx_fifo_off", "cfg_sgbe_gbox_ieee_ae3_rx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae3_tx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_adv", "cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_rtd", "cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_adv", "cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_rtd", "cfg_sgbe_gbox_ieee_ae3_tx_fifo_rd_gear_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_adv", "cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_adv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_rtd", "cfg_sgbe_gbox_ieee_ae3_tx_fifo_wr_ptr_rtd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_tx_fifo_off_ld", "cfg_sgbe_gbox_ieee_ae3_tx_fifo_off_ld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_tx_fifo_off", "cfg_sgbe_gbox_ieee_ae3_tx_fifo_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae3_strobe_regs[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_onu_id", "cfg_sgbe_gbox_ieee_ae3_onu_id", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_gbid", "cfg_sgbe_gbox_ieee_ae3_gbid", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rate", "cfg_sgbe_gbox_ieee_ae3_rate", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_unassign", "cfg_sgbe_gbox_ieee_ae3_unassign", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_cdr", "cfg_sgbe_gbox_ieee_ae3_cdr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rssi", "cfg_sgbe_gbox_ieee_ae3_rssi", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_stat", "cfg_sgbe_gbox_ieee_ae3_stat", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_ranging", "cfg_sgbe_gbox_ieee_ae3_ranging", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_burst_en", "cfg_sgbe_gbox_ieee_ae3_burst_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae3_wordmode[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae3_rx_wordmode", "cfg_sgbe_gbox_ieee_ae3_rx_wordmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sgbe_onu_ieee_ae_tx_tsc_clk_ctl[]={
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel", "cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en", "cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn", "cfg_sgbe_gbox_ieee_ae_tx_tsc_clk_rstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="sgbe_onu_spare", .val=BDMF_sgbe_onu_spare, .parms=set_sgbe_onu_spare },
            { .name="sgbe_onu_sub_rstn", .val=BDMF_sgbe_onu_sub_rstn, .parms=set_sgbe_onu_sub_rstn },
            { .name="sgbe_onu_sw_int_en", .val=BDMF_sgbe_onu_sw_int_en, .parms=set_sgbe_onu_sw_int_en },
            { .name="sgbe_onu_int", .val=BDMF_sgbe_onu_int, .parms=set_sgbe_onu_int },
            { .name="sgbe_onu_int_en", .val=BDMF_sgbe_onu_int_en, .parms=set_sgbe_onu_int_en },
            { .name="sgbe_onu_gbox_epon_int", .val=BDMF_sgbe_onu_gbox_epon_int, .parms=set_sgbe_onu_gbox_epon_int },
            { .name="sgbe_onu_gbox_epon_int_en", .val=BDMF_sgbe_onu_gbox_epon_int_en, .parms=set_sgbe_onu_gbox_epon_int_en },
            { .name="sgbe_onu_gbox_ieee_int", .val=BDMF_sgbe_onu_gbox_ieee_int, .parms=set_sgbe_onu_gbox_ieee_int },
            { .name="sgbe_onu_gbox_ieee_int_en", .val=BDMF_sgbe_onu_gbox_ieee_int_en, .parms=set_sgbe_onu_gbox_ieee_int_en },
            { .name="sgbe_onu_epon_ah0_rst", .val=BDMF_sgbe_onu_epon_ah0_rst, .parms=set_sgbe_onu_epon_ah0_rst },
            { .name="sgbe_onu_epon_ah0_en", .val=BDMF_sgbe_onu_epon_ah0_en, .parms=set_sgbe_onu_epon_ah0_en },
            { .name="sgbe_onu_epon_ah0_clk_ctl", .val=BDMF_sgbe_onu_epon_ah0_clk_ctl, .parms=set_sgbe_onu_epon_ah0_clk_ctl },
            { .name="sgbe_onu_epon_ah0_rx_fifo_ctl", .val=BDMF_sgbe_onu_epon_ah0_rx_fifo_ctl, .parms=set_sgbe_onu_epon_ah0_rx_fifo_ctl },
            { .name="sgbe_onu_epon_ah0_tx_fifo_ctl", .val=BDMF_sgbe_onu_epon_ah0_tx_fifo_ctl, .parms=set_sgbe_onu_epon_ah0_tx_fifo_ctl },
            { .name="sgbe_onu_epon_ah0_gbid_force", .val=BDMF_sgbe_onu_epon_ah0_gbid_force, .parms=set_sgbe_onu_epon_ah0_gbid_force },
            { .name="sgbe_onu_epon_ah0_wordmode", .val=BDMF_sgbe_onu_epon_ah0_wordmode, .parms=set_sgbe_onu_epon_ah0_wordmode },
            { .name="sgbe_onu_epon_ah0_rx_be_win", .val=BDMF_sgbe_onu_epon_ah0_rx_be_win, .parms=set_sgbe_onu_epon_ah0_rx_be_win },
            { .name="sgbe_onu_epon_ah1_rst", .val=BDMF_sgbe_onu_epon_ah1_rst, .parms=set_sgbe_onu_epon_ah1_rst },
            { .name="sgbe_onu_epon_ah1_en", .val=BDMF_sgbe_onu_epon_ah1_en, .parms=set_sgbe_onu_epon_ah1_en },
            { .name="sgbe_onu_epon_ah1_clk_ctl", .val=BDMF_sgbe_onu_epon_ah1_clk_ctl, .parms=set_sgbe_onu_epon_ah1_clk_ctl },
            { .name="sgbe_onu_epon_ah1_rx_fifo_ctl", .val=BDMF_sgbe_onu_epon_ah1_rx_fifo_ctl, .parms=set_sgbe_onu_epon_ah1_rx_fifo_ctl },
            { .name="sgbe_onu_epon_ah1_tx_fifo_ctl", .val=BDMF_sgbe_onu_epon_ah1_tx_fifo_ctl, .parms=set_sgbe_onu_epon_ah1_tx_fifo_ctl },
            { .name="sgbe_onu_epon_ah1_gbid_force", .val=BDMF_sgbe_onu_epon_ah1_gbid_force, .parms=set_sgbe_onu_epon_ah1_gbid_force },
            { .name="sgbe_onu_epon_ah1_wordmode", .val=BDMF_sgbe_onu_epon_ah1_wordmode, .parms=set_sgbe_onu_epon_ah1_wordmode },
            { .name="sgbe_onu_epon_ah1_rx_be_win", .val=BDMF_sgbe_onu_epon_ah1_rx_be_win, .parms=set_sgbe_onu_epon_ah1_rx_be_win },
            { .name="sgbe_onu_epon_av0_rst", .val=BDMF_sgbe_onu_epon_av0_rst, .parms=set_sgbe_onu_epon_av0_rst },
            { .name="sgbe_onu_epon_av0_en", .val=BDMF_sgbe_onu_epon_av0_en, .parms=set_sgbe_onu_epon_av0_en },
            { .name="sgbe_onu_epon_av0_clk_ctl", .val=BDMF_sgbe_onu_epon_av0_clk_ctl, .parms=set_sgbe_onu_epon_av0_clk_ctl },
            { .name="sgbe_onu_epon_av0_rx_fifo_ctl", .val=BDMF_sgbe_onu_epon_av0_rx_fifo_ctl, .parms=set_sgbe_onu_epon_av0_rx_fifo_ctl },
            { .name="sgbe_onu_epon_av0_tx_fifo_ctl", .val=BDMF_sgbe_onu_epon_av0_tx_fifo_ctl, .parms=set_sgbe_onu_epon_av0_tx_fifo_ctl },
            { .name="sgbe_onu_epon_av0_gbid_force", .val=BDMF_sgbe_onu_epon_av0_gbid_force, .parms=set_sgbe_onu_epon_av0_gbid_force },
            { .name="sgbe_onu_epon_av0_rx_wordmode", .val=BDMF_sgbe_onu_epon_av0_rx_wordmode, .parms=set_sgbe_onu_epon_av0_rx_wordmode },
            { .name="sgbe_onu_epon_av0_rx_be_win", .val=BDMF_sgbe_onu_epon_av0_rx_be_win, .parms=set_sgbe_onu_epon_av0_rx_be_win },
            { .name="sgbe_onu_epon_av1_rst", .val=BDMF_sgbe_onu_epon_av1_rst, .parms=set_sgbe_onu_epon_av1_rst },
            { .name="sgbe_onu_epon_av1_en", .val=BDMF_sgbe_onu_epon_av1_en, .parms=set_sgbe_onu_epon_av1_en },
            { .name="sgbe_onu_epon_av1_clk_ctl", .val=BDMF_sgbe_onu_epon_av1_clk_ctl, .parms=set_sgbe_onu_epon_av1_clk_ctl },
            { .name="sgbe_onu_epon_av1_rx_fifo_ctl", .val=BDMF_sgbe_onu_epon_av1_rx_fifo_ctl, .parms=set_sgbe_onu_epon_av1_rx_fifo_ctl },
            { .name="sgbe_onu_epon_av1_tx_fifo_ctl", .val=BDMF_sgbe_onu_epon_av1_tx_fifo_ctl, .parms=set_sgbe_onu_epon_av1_tx_fifo_ctl },
            { .name="sgbe_onu_epon_av1_gbid_force", .val=BDMF_sgbe_onu_epon_av1_gbid_force, .parms=set_sgbe_onu_epon_av1_gbid_force },
            { .name="sgbe_onu_epon_av1_rx_wordmode", .val=BDMF_sgbe_onu_epon_av1_rx_wordmode, .parms=set_sgbe_onu_epon_av1_rx_wordmode },
            { .name="sgbe_onu_epon_av1_rx_be_win", .val=BDMF_sgbe_onu_epon_av1_rx_be_win, .parms=set_sgbe_onu_epon_av1_rx_be_win },
            { .name="sgbe_onu_epon_ca_rst", .val=BDMF_sgbe_onu_epon_ca_rst, .parms=set_sgbe_onu_epon_ca_rst },
            { .name="sgbe_onu_epon_ca_en", .val=BDMF_sgbe_onu_epon_ca_en, .parms=set_sgbe_onu_epon_ca_en },
            { .name="sgbe_onu_epon_ca_clk_ctl", .val=BDMF_sgbe_onu_epon_ca_clk_ctl, .parms=set_sgbe_onu_epon_ca_clk_ctl },
            { .name="sgbe_onu_epon_ca_rx_fifo_ctl", .val=BDMF_sgbe_onu_epon_ca_rx_fifo_ctl, .parms=set_sgbe_onu_epon_ca_rx_fifo_ctl },
            { .name="sgbe_onu_epon_ca_tx_fifo_ctl", .val=BDMF_sgbe_onu_epon_ca_tx_fifo_ctl, .parms=set_sgbe_onu_epon_ca_tx_fifo_ctl },
            { .name="sgbe_onu_epon_ca_gbid_force", .val=BDMF_sgbe_onu_epon_ca_gbid_force, .parms=set_sgbe_onu_epon_ca_gbid_force },
            { .name="sgbe_onu_epon_ca_rx_wordmode", .val=BDMF_sgbe_onu_epon_ca_rx_wordmode, .parms=set_sgbe_onu_epon_ca_rx_wordmode },
            { .name="sgbe_onu_epon_ca_rx0_be_win", .val=BDMF_sgbe_onu_epon_ca_rx0_be_win, .parms=set_sgbe_onu_epon_ca_rx0_be_win },
            { .name="sgbe_onu_epon_ca_rx1_be_win", .val=BDMF_sgbe_onu_epon_ca_rx1_be_win, .parms=set_sgbe_onu_epon_ca_rx1_be_win },
            { .name="sgbe_onu_epon_ca_rx_rd_ptr_start", .val=BDMF_sgbe_onu_epon_ca_rx_rd_ptr_start, .parms=set_sgbe_onu_epon_ca_rx_rd_ptr_start },
            { .name="sgbe_onu_ieee_ae0_rst", .val=BDMF_sgbe_onu_ieee_ae0_rst, .parms=set_sgbe_onu_ieee_ae0_rst },
            { .name="sgbe_onu_ieee_ae0_en", .val=BDMF_sgbe_onu_ieee_ae0_en, .parms=set_sgbe_onu_ieee_ae0_en },
            { .name="sgbe_onu_ieee_ae0_clk_ctl", .val=BDMF_sgbe_onu_ieee_ae0_clk_ctl, .parms=set_sgbe_onu_ieee_ae0_clk_ctl },
            { .name="sgbe_onu_ieee_ae0_rx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae0_rx_fifo_ctl, .parms=set_sgbe_onu_ieee_ae0_rx_fifo_ctl },
            { .name="sgbe_onu_ieee_ae0_tx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae0_tx_fifo_ctl, .parms=set_sgbe_onu_ieee_ae0_tx_fifo_ctl },
            { .name="sgbe_onu_ieee_ae0_strobe_regs", .val=BDMF_sgbe_onu_ieee_ae0_strobe_regs, .parms=set_sgbe_onu_ieee_ae0_strobe_regs },
            { .name="sgbe_onu_ieee_ae0_wordmode", .val=BDMF_sgbe_onu_ieee_ae0_wordmode, .parms=set_sgbe_onu_ieee_ae0_wordmode },
            { .name="sgbe_onu_ieee_ae1_rst", .val=BDMF_sgbe_onu_ieee_ae1_rst, .parms=set_sgbe_onu_ieee_ae1_rst },
            { .name="sgbe_onu_ieee_ae1_en", .val=BDMF_sgbe_onu_ieee_ae1_en, .parms=set_sgbe_onu_ieee_ae1_en },
            { .name="sgbe_onu_ieee_ae1_clk_ctl", .val=BDMF_sgbe_onu_ieee_ae1_clk_ctl, .parms=set_sgbe_onu_ieee_ae1_clk_ctl },
            { .name="sgbe_onu_ieee_ae1_rx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae1_rx_fifo_ctl, .parms=set_sgbe_onu_ieee_ae1_rx_fifo_ctl },
            { .name="sgbe_onu_ieee_ae1_tx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae1_tx_fifo_ctl, .parms=set_sgbe_onu_ieee_ae1_tx_fifo_ctl },
            { .name="sgbe_onu_ieee_ae1_strobe_regs", .val=BDMF_sgbe_onu_ieee_ae1_strobe_regs, .parms=set_sgbe_onu_ieee_ae1_strobe_regs },
            { .name="sgbe_onu_ieee_ae1_wordmode", .val=BDMF_sgbe_onu_ieee_ae1_wordmode, .parms=set_sgbe_onu_ieee_ae1_wordmode },
            { .name="sgbe_onu_ieee_ae2_rst", .val=BDMF_sgbe_onu_ieee_ae2_rst, .parms=set_sgbe_onu_ieee_ae2_rst },
            { .name="sgbe_onu_ieee_ae2_en", .val=BDMF_sgbe_onu_ieee_ae2_en, .parms=set_sgbe_onu_ieee_ae2_en },
            { .name="sgbe_onu_ieee_ae2_clk_ctl", .val=BDMF_sgbe_onu_ieee_ae2_clk_ctl, .parms=set_sgbe_onu_ieee_ae2_clk_ctl },
            { .name="sgbe_onu_ieee_ae2_rx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae2_rx_fifo_ctl, .parms=set_sgbe_onu_ieee_ae2_rx_fifo_ctl },
            { .name="sgbe_onu_ieee_ae2_tx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae2_tx_fifo_ctl, .parms=set_sgbe_onu_ieee_ae2_tx_fifo_ctl },
            { .name="sgbe_onu_ieee_ae2_strobe_regs", .val=BDMF_sgbe_onu_ieee_ae2_strobe_regs, .parms=set_sgbe_onu_ieee_ae2_strobe_regs },
            { .name="sgbe_onu_ieee_ae2_wordmode", .val=BDMF_sgbe_onu_ieee_ae2_wordmode, .parms=set_sgbe_onu_ieee_ae2_wordmode },
            { .name="sgbe_onu_ieee_ae3_rst", .val=BDMF_sgbe_onu_ieee_ae3_rst, .parms=set_sgbe_onu_ieee_ae3_rst },
            { .name="sgbe_onu_ieee_ae3_en", .val=BDMF_sgbe_onu_ieee_ae3_en, .parms=set_sgbe_onu_ieee_ae3_en },
            { .name="sgbe_onu_ieee_ae3_clk_ctl", .val=BDMF_sgbe_onu_ieee_ae3_clk_ctl, .parms=set_sgbe_onu_ieee_ae3_clk_ctl },
            { .name="sgbe_onu_ieee_ae3_rx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae3_rx_fifo_ctl, .parms=set_sgbe_onu_ieee_ae3_rx_fifo_ctl },
            { .name="sgbe_onu_ieee_ae3_tx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae3_tx_fifo_ctl, .parms=set_sgbe_onu_ieee_ae3_tx_fifo_ctl },
            { .name="sgbe_onu_ieee_ae3_strobe_regs", .val=BDMF_sgbe_onu_ieee_ae3_strobe_regs, .parms=set_sgbe_onu_ieee_ae3_strobe_regs },
            { .name="sgbe_onu_ieee_ae3_wordmode", .val=BDMF_sgbe_onu_ieee_ae3_wordmode, .parms=set_sgbe_onu_ieee_ae3_wordmode },
            { .name="sgbe_onu_ieee_ae_tx_tsc_clk_ctl", .val=BDMF_sgbe_onu_ieee_ae_tx_tsc_clk_ctl, .parms=set_sgbe_onu_ieee_ae_tx_tsc_clk_ctl },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_sgbe_onu_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="sgbe_onu_spare", .val=BDMF_sgbe_onu_spare, .parms=set_default },
            { .name="sgbe_onu_sub_rstn", .val=BDMF_sgbe_onu_sub_rstn, .parms=set_default },
            { .name="sgbe_onu_sw_int_en", .val=BDMF_sgbe_onu_sw_int_en, .parms=set_default },
            { .name="sgbe_onu_int", .val=BDMF_sgbe_onu_int, .parms=set_default },
            { .name="sgbe_onu_int_en", .val=BDMF_sgbe_onu_int_en, .parms=set_default },
            { .name="sgbe_onu_gbox_epon_int", .val=BDMF_sgbe_onu_gbox_epon_int, .parms=set_default },
            { .name="sgbe_onu_gbox_epon_int_en", .val=BDMF_sgbe_onu_gbox_epon_int_en, .parms=set_default },
            { .name="sgbe_onu_gbox_ieee_int", .val=BDMF_sgbe_onu_gbox_ieee_int, .parms=set_default },
            { .name="sgbe_onu_gbox_ieee_int_en", .val=BDMF_sgbe_onu_gbox_ieee_int_en, .parms=set_default },
            { .name="sgbe_onu_epon_ah0_rst", .val=BDMF_sgbe_onu_epon_ah0_rst, .parms=set_default },
            { .name="sgbe_onu_epon_ah0_en", .val=BDMF_sgbe_onu_epon_ah0_en, .parms=set_default },
            { .name="sgbe_onu_epon_ah0_clk_ctl", .val=BDMF_sgbe_onu_epon_ah0_clk_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_ah0_rx_fifo_ctl", .val=BDMF_sgbe_onu_epon_ah0_rx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_ah0_rx_fifo_delta", .val=BDMF_sgbe_onu_epon_ah0_rx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_epon_ah0_tx_fifo_ctl", .val=BDMF_sgbe_onu_epon_ah0_tx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_ah0_tx_fifo_delta", .val=BDMF_sgbe_onu_epon_ah0_tx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_epon_ah0_gbid_force", .val=BDMF_sgbe_onu_epon_ah0_gbid_force, .parms=set_default },
            { .name="sgbe_onu_epon_ah0_wordmode", .val=BDMF_sgbe_onu_epon_ah0_wordmode, .parms=set_default },
            { .name="sgbe_onu_epon_ah0_rx_be_win", .val=BDMF_sgbe_onu_epon_ah0_rx_be_win, .parms=set_default },
            { .name="sgbe_onu_epon_ah1_rst", .val=BDMF_sgbe_onu_epon_ah1_rst, .parms=set_default },
            { .name="sgbe_onu_epon_ah1_en", .val=BDMF_sgbe_onu_epon_ah1_en, .parms=set_default },
            { .name="sgbe_onu_epon_ah1_clk_ctl", .val=BDMF_sgbe_onu_epon_ah1_clk_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_ah1_rx_fifo_ctl", .val=BDMF_sgbe_onu_epon_ah1_rx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_ah1_rx_fifo_delta", .val=BDMF_sgbe_onu_epon_ah1_rx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_epon_ah1_tx_fifo_ctl", .val=BDMF_sgbe_onu_epon_ah1_tx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_ah1_tx_fifo_delta", .val=BDMF_sgbe_onu_epon_ah1_tx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_epon_ah1_gbid_force", .val=BDMF_sgbe_onu_epon_ah1_gbid_force, .parms=set_default },
            { .name="sgbe_onu_epon_ah1_wordmode", .val=BDMF_sgbe_onu_epon_ah1_wordmode, .parms=set_default },
            { .name="sgbe_onu_epon_ah1_rx_be_win", .val=BDMF_sgbe_onu_epon_ah1_rx_be_win, .parms=set_default },
            { .name="sgbe_onu_epon_av0_rst", .val=BDMF_sgbe_onu_epon_av0_rst, .parms=set_default },
            { .name="sgbe_onu_epon_av0_en", .val=BDMF_sgbe_onu_epon_av0_en, .parms=set_default },
            { .name="sgbe_onu_epon_av0_clk_ctl", .val=BDMF_sgbe_onu_epon_av0_clk_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_av0_rx_fifo_ctl", .val=BDMF_sgbe_onu_epon_av0_rx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_av0_rx_fifo_delta", .val=BDMF_sgbe_onu_epon_av0_rx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_epon_av0_tx_fifo_ctl", .val=BDMF_sgbe_onu_epon_av0_tx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_av0_tx_fifo_delta", .val=BDMF_sgbe_onu_epon_av0_tx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_epon_av0_gbid_force", .val=BDMF_sgbe_onu_epon_av0_gbid_force, .parms=set_default },
            { .name="sgbe_onu_epon_av0_rx_wordmode", .val=BDMF_sgbe_onu_epon_av0_rx_wordmode, .parms=set_default },
            { .name="sgbe_onu_epon_av0_rx_be_win", .val=BDMF_sgbe_onu_epon_av0_rx_be_win, .parms=set_default },
            { .name="sgbe_onu_epon_av1_rst", .val=BDMF_sgbe_onu_epon_av1_rst, .parms=set_default },
            { .name="sgbe_onu_epon_av1_en", .val=BDMF_sgbe_onu_epon_av1_en, .parms=set_default },
            { .name="sgbe_onu_epon_av1_clk_ctl", .val=BDMF_sgbe_onu_epon_av1_clk_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_av1_rx_fifo_ctl", .val=BDMF_sgbe_onu_epon_av1_rx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_av1_rx_fifo_delta", .val=BDMF_sgbe_onu_epon_av1_rx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_epon_av1_tx_fifo_ctl", .val=BDMF_sgbe_onu_epon_av1_tx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_av1_tx_fifo_delta", .val=BDMF_sgbe_onu_epon_av1_tx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_epon_av1_gbid_force", .val=BDMF_sgbe_onu_epon_av1_gbid_force, .parms=set_default },
            { .name="sgbe_onu_epon_av1_rx_wordmode", .val=BDMF_sgbe_onu_epon_av1_rx_wordmode, .parms=set_default },
            { .name="sgbe_onu_epon_av1_rx_be_win", .val=BDMF_sgbe_onu_epon_av1_rx_be_win, .parms=set_default },
            { .name="sgbe_onu_epon_ca_rst", .val=BDMF_sgbe_onu_epon_ca_rst, .parms=set_default },
            { .name="sgbe_onu_epon_ca_en", .val=BDMF_sgbe_onu_epon_ca_en, .parms=set_default },
            { .name="sgbe_onu_epon_ca_clk_ctl", .val=BDMF_sgbe_onu_epon_ca_clk_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_ca_rx_fifo_ctl", .val=BDMF_sgbe_onu_epon_ca_rx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_ca_rx0_fifo_delta", .val=BDMF_sgbe_onu_epon_ca_rx0_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_epon_ca_rx1_fifo_delta", .val=BDMF_sgbe_onu_epon_ca_rx1_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_epon_ca_tx_fifo_ctl", .val=BDMF_sgbe_onu_epon_ca_tx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_epon_ca_tx_fifo_delta", .val=BDMF_sgbe_onu_epon_ca_tx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_epon_ca_gbid_force", .val=BDMF_sgbe_onu_epon_ca_gbid_force, .parms=set_default },
            { .name="sgbe_onu_epon_ca_rx_wordmode", .val=BDMF_sgbe_onu_epon_ca_rx_wordmode, .parms=set_default },
            { .name="sgbe_onu_epon_ca_rx0_be_win", .val=BDMF_sgbe_onu_epon_ca_rx0_be_win, .parms=set_default },
            { .name="sgbe_onu_epon_ca_rx1_be_win", .val=BDMF_sgbe_onu_epon_ca_rx1_be_win, .parms=set_default },
            { .name="sgbe_onu_epon_ca_rx_rd_ptr_start", .val=BDMF_sgbe_onu_epon_ca_rx_rd_ptr_start, .parms=set_default },
            { .name="sgbe_onu_ieee_ae0_rst", .val=BDMF_sgbe_onu_ieee_ae0_rst, .parms=set_default },
            { .name="sgbe_onu_ieee_ae0_en", .val=BDMF_sgbe_onu_ieee_ae0_en, .parms=set_default },
            { .name="sgbe_onu_ieee_ae0_clk_ctl", .val=BDMF_sgbe_onu_ieee_ae0_clk_ctl, .parms=set_default },
            { .name="sgbe_onu_ieee_ae0_rx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae0_rx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_ieee_ae0_rx_fifo_delta", .val=BDMF_sgbe_onu_ieee_ae0_rx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_ieee_ae0_tx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae0_tx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_ieee_ae0_tx_fifo_delta", .val=BDMF_sgbe_onu_ieee_ae0_tx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_ieee_ae0_strobe_regs", .val=BDMF_sgbe_onu_ieee_ae0_strobe_regs, .parms=set_default },
            { .name="sgbe_onu_ieee_ae0_wordmode", .val=BDMF_sgbe_onu_ieee_ae0_wordmode, .parms=set_default },
            { .name="sgbe_onu_ieee_ae1_rst", .val=BDMF_sgbe_onu_ieee_ae1_rst, .parms=set_default },
            { .name="sgbe_onu_ieee_ae1_en", .val=BDMF_sgbe_onu_ieee_ae1_en, .parms=set_default },
            { .name="sgbe_onu_ieee_ae1_clk_ctl", .val=BDMF_sgbe_onu_ieee_ae1_clk_ctl, .parms=set_default },
            { .name="sgbe_onu_ieee_ae1_rx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae1_rx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_ieee_ae1_rx_fifo_delta", .val=BDMF_sgbe_onu_ieee_ae1_rx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_ieee_ae1_tx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae1_tx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_ieee_ae1_tx_fifo_delta", .val=BDMF_sgbe_onu_ieee_ae1_tx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_ieee_ae1_strobe_regs", .val=BDMF_sgbe_onu_ieee_ae1_strobe_regs, .parms=set_default },
            { .name="sgbe_onu_ieee_ae1_wordmode", .val=BDMF_sgbe_onu_ieee_ae1_wordmode, .parms=set_default },
            { .name="sgbe_onu_ieee_ae2_rst", .val=BDMF_sgbe_onu_ieee_ae2_rst, .parms=set_default },
            { .name="sgbe_onu_ieee_ae2_en", .val=BDMF_sgbe_onu_ieee_ae2_en, .parms=set_default },
            { .name="sgbe_onu_ieee_ae2_clk_ctl", .val=BDMF_sgbe_onu_ieee_ae2_clk_ctl, .parms=set_default },
            { .name="sgbe_onu_ieee_ae2_rx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae2_rx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_ieee_ae2_rx_fifo_delta", .val=BDMF_sgbe_onu_ieee_ae2_rx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_ieee_ae2_tx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae2_tx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_ieee_ae2_tx_fifo_delta", .val=BDMF_sgbe_onu_ieee_ae2_tx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_ieee_ae2_strobe_regs", .val=BDMF_sgbe_onu_ieee_ae2_strobe_regs, .parms=set_default },
            { .name="sgbe_onu_ieee_ae2_wordmode", .val=BDMF_sgbe_onu_ieee_ae2_wordmode, .parms=set_default },
            { .name="sgbe_onu_ieee_ae3_rst", .val=BDMF_sgbe_onu_ieee_ae3_rst, .parms=set_default },
            { .name="sgbe_onu_ieee_ae3_en", .val=BDMF_sgbe_onu_ieee_ae3_en, .parms=set_default },
            { .name="sgbe_onu_ieee_ae3_clk_ctl", .val=BDMF_sgbe_onu_ieee_ae3_clk_ctl, .parms=set_default },
            { .name="sgbe_onu_ieee_ae3_rx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae3_rx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_ieee_ae3_rx_fifo_delta", .val=BDMF_sgbe_onu_ieee_ae3_rx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_ieee_ae3_tx_fifo_ctl", .val=BDMF_sgbe_onu_ieee_ae3_tx_fifo_ctl, .parms=set_default },
            { .name="sgbe_onu_ieee_ae3_tx_fifo_delta", .val=BDMF_sgbe_onu_ieee_ae3_tx_fifo_delta, .parms=set_default },
            { .name="sgbe_onu_ieee_ae3_strobe_regs", .val=BDMF_sgbe_onu_ieee_ae3_strobe_regs, .parms=set_default },
            { .name="sgbe_onu_ieee_ae3_wordmode", .val=BDMF_sgbe_onu_ieee_ae3_wordmode, .parms=set_default },
            { .name="sgbe_onu_ieee_ae_tx_tsc_clk_ctl", .val=BDMF_sgbe_onu_ieee_ae_tx_tsc_clk_ctl, .parms=set_default },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_sgbe_onu_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_sgbe_onu_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="SGBE_ONU_SPARE" , .val=bdmf_address_sgbe_onu_spare },
            { .name="SGBE_ONU_SUB_RSTN" , .val=bdmf_address_sgbe_onu_sub_rstn },
            { .name="SGBE_ONU_SW_INT_EN" , .val=bdmf_address_sgbe_onu_sw_int_en },
            { .name="SGBE_ONU_INT" , .val=bdmf_address_sgbe_onu_int },
            { .name="SGBE_ONU_INT_EN" , .val=bdmf_address_sgbe_onu_int_en },
            { .name="SGBE_ONU_GBOX_EPON_INT" , .val=bdmf_address_sgbe_onu_gbox_epon_int },
            { .name="SGBE_ONU_GBOX_EPON_INT_EN" , .val=bdmf_address_sgbe_onu_gbox_epon_int_en },
            { .name="SGBE_ONU_GBOX_IEEE_INT" , .val=bdmf_address_sgbe_onu_gbox_ieee_int },
            { .name="SGBE_ONU_GBOX_IEEE_INT_EN" , .val=bdmf_address_sgbe_onu_gbox_ieee_int_en },
            { .name="SGBE_ONU_EPON_AH0_RST" , .val=bdmf_address_sgbe_onu_epon_ah0_rst },
            { .name="SGBE_ONU_EPON_AH0_EN" , .val=bdmf_address_sgbe_onu_epon_ah0_en },
            { .name="SGBE_ONU_EPON_AH0_CLK_CTL" , .val=bdmf_address_sgbe_onu_epon_ah0_clk_ctl },
            { .name="SGBE_ONU_EPON_AH0_RX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_epon_ah0_rx_fifo_ctl },
            { .name="SGBE_ONU_EPON_AH0_RX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_epon_ah0_rx_fifo_delta },
            { .name="SGBE_ONU_EPON_AH0_TX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_epon_ah0_tx_fifo_ctl },
            { .name="SGBE_ONU_EPON_AH0_TX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_epon_ah0_tx_fifo_delta },
            { .name="SGBE_ONU_EPON_AH0_GBID_FORCE" , .val=bdmf_address_sgbe_onu_epon_ah0_gbid_force },
            { .name="SGBE_ONU_EPON_AH0_WORDMODE" , .val=bdmf_address_sgbe_onu_epon_ah0_wordmode },
            { .name="SGBE_ONU_EPON_AH0_RX_BE_WIN" , .val=bdmf_address_sgbe_onu_epon_ah0_rx_be_win },
            { .name="SGBE_ONU_EPON_AH1_RST" , .val=bdmf_address_sgbe_onu_epon_ah1_rst },
            { .name="SGBE_ONU_EPON_AH1_EN" , .val=bdmf_address_sgbe_onu_epon_ah1_en },
            { .name="SGBE_ONU_EPON_AH1_CLK_CTL" , .val=bdmf_address_sgbe_onu_epon_ah1_clk_ctl },
            { .name="SGBE_ONU_EPON_AH1_RX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_epon_ah1_rx_fifo_ctl },
            { .name="SGBE_ONU_EPON_AH1_RX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_epon_ah1_rx_fifo_delta },
            { .name="SGBE_ONU_EPON_AH1_TX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_epon_ah1_tx_fifo_ctl },
            { .name="SGBE_ONU_EPON_AH1_TX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_epon_ah1_tx_fifo_delta },
            { .name="SGBE_ONU_EPON_AH1_GBID_FORCE" , .val=bdmf_address_sgbe_onu_epon_ah1_gbid_force },
            { .name="SGBE_ONU_EPON_AH1_WORDMODE" , .val=bdmf_address_sgbe_onu_epon_ah1_wordmode },
            { .name="SGBE_ONU_EPON_AH1_RX_BE_WIN" , .val=bdmf_address_sgbe_onu_epon_ah1_rx_be_win },
            { .name="SGBE_ONU_EPON_AV0_RST" , .val=bdmf_address_sgbe_onu_epon_av0_rst },
            { .name="SGBE_ONU_EPON_AV0_EN" , .val=bdmf_address_sgbe_onu_epon_av0_en },
            { .name="SGBE_ONU_EPON_AV0_CLK_CTL" , .val=bdmf_address_sgbe_onu_epon_av0_clk_ctl },
            { .name="SGBE_ONU_EPON_AV0_RX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_epon_av0_rx_fifo_ctl },
            { .name="SGBE_ONU_EPON_AV0_RX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_epon_av0_rx_fifo_delta },
            { .name="SGBE_ONU_EPON_AV0_TX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_epon_av0_tx_fifo_ctl },
            { .name="SGBE_ONU_EPON_AV0_TX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_epon_av0_tx_fifo_delta },
            { .name="SGBE_ONU_EPON_AV0_GBID_FORCE" , .val=bdmf_address_sgbe_onu_epon_av0_gbid_force },
            { .name="SGBE_ONU_EPON_AV0_RX_WORDMODE" , .val=bdmf_address_sgbe_onu_epon_av0_rx_wordmode },
            { .name="SGBE_ONU_EPON_AV0_RX_BE_WIN" , .val=bdmf_address_sgbe_onu_epon_av0_rx_be_win },
            { .name="SGBE_ONU_EPON_AV1_RST" , .val=bdmf_address_sgbe_onu_epon_av1_rst },
            { .name="SGBE_ONU_EPON_AV1_EN" , .val=bdmf_address_sgbe_onu_epon_av1_en },
            { .name="SGBE_ONU_EPON_AV1_CLK_CTL" , .val=bdmf_address_sgbe_onu_epon_av1_clk_ctl },
            { .name="SGBE_ONU_EPON_AV1_RX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_epon_av1_rx_fifo_ctl },
            { .name="SGBE_ONU_EPON_AV1_RX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_epon_av1_rx_fifo_delta },
            { .name="SGBE_ONU_EPON_AV1_TX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_epon_av1_tx_fifo_ctl },
            { .name="SGBE_ONU_EPON_AV1_TX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_epon_av1_tx_fifo_delta },
            { .name="SGBE_ONU_EPON_AV1_GBID_FORCE" , .val=bdmf_address_sgbe_onu_epon_av1_gbid_force },
            { .name="SGBE_ONU_EPON_AV1_RX_WORDMODE" , .val=bdmf_address_sgbe_onu_epon_av1_rx_wordmode },
            { .name="SGBE_ONU_EPON_AV1_RX_BE_WIN" , .val=bdmf_address_sgbe_onu_epon_av1_rx_be_win },
            { .name="SGBE_ONU_EPON_CA_RST" , .val=bdmf_address_sgbe_onu_epon_ca_rst },
            { .name="SGBE_ONU_EPON_CA_EN" , .val=bdmf_address_sgbe_onu_epon_ca_en },
            { .name="SGBE_ONU_EPON_CA_CLK_CTL" , .val=bdmf_address_sgbe_onu_epon_ca_clk_ctl },
            { .name="SGBE_ONU_EPON_CA_RX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_epon_ca_rx_fifo_ctl },
            { .name="SGBE_ONU_EPON_CA_RX0_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_epon_ca_rx0_fifo_delta },
            { .name="SGBE_ONU_EPON_CA_RX1_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_epon_ca_rx1_fifo_delta },
            { .name="SGBE_ONU_EPON_CA_TX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_epon_ca_tx_fifo_ctl },
            { .name="SGBE_ONU_EPON_CA_TX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_epon_ca_tx_fifo_delta },
            { .name="SGBE_ONU_EPON_CA_GBID_FORCE" , .val=bdmf_address_sgbe_onu_epon_ca_gbid_force },
            { .name="SGBE_ONU_EPON_CA_RX_WORDMODE" , .val=bdmf_address_sgbe_onu_epon_ca_rx_wordmode },
            { .name="SGBE_ONU_EPON_CA_RX0_BE_WIN" , .val=bdmf_address_sgbe_onu_epon_ca_rx0_be_win },
            { .name="SGBE_ONU_EPON_CA_RX1_BE_WIN" , .val=bdmf_address_sgbe_onu_epon_ca_rx1_be_win },
            { .name="SGBE_ONU_EPON_CA_RX_RD_PTR_START" , .val=bdmf_address_sgbe_onu_epon_ca_rx_rd_ptr_start },
            { .name="SGBE_ONU_IEEE_AE0_RST" , .val=bdmf_address_sgbe_onu_ieee_ae0_rst },
            { .name="SGBE_ONU_IEEE_AE0_EN" , .val=bdmf_address_sgbe_onu_ieee_ae0_en },
            { .name="SGBE_ONU_IEEE_AE0_CLK_CTL" , .val=bdmf_address_sgbe_onu_ieee_ae0_clk_ctl },
            { .name="SGBE_ONU_IEEE_AE0_RX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_ieee_ae0_rx_fifo_ctl },
            { .name="SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_ieee_ae0_rx_fifo_delta },
            { .name="SGBE_ONU_IEEE_AE0_TX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_ieee_ae0_tx_fifo_ctl },
            { .name="SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_ieee_ae0_tx_fifo_delta },
            { .name="SGBE_ONU_IEEE_AE0_STROBE_REGS" , .val=bdmf_address_sgbe_onu_ieee_ae0_strobe_regs },
            { .name="SGBE_ONU_IEEE_AE0_WORDMODE" , .val=bdmf_address_sgbe_onu_ieee_ae0_wordmode },
            { .name="SGBE_ONU_IEEE_AE1_RST" , .val=bdmf_address_sgbe_onu_ieee_ae1_rst },
            { .name="SGBE_ONU_IEEE_AE1_EN" , .val=bdmf_address_sgbe_onu_ieee_ae1_en },
            { .name="SGBE_ONU_IEEE_AE1_CLK_CTL" , .val=bdmf_address_sgbe_onu_ieee_ae1_clk_ctl },
            { .name="SGBE_ONU_IEEE_AE1_RX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_ieee_ae1_rx_fifo_ctl },
            { .name="SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_ieee_ae1_rx_fifo_delta },
            { .name="SGBE_ONU_IEEE_AE1_TX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_ieee_ae1_tx_fifo_ctl },
            { .name="SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_ieee_ae1_tx_fifo_delta },
            { .name="SGBE_ONU_IEEE_AE1_STROBE_REGS" , .val=bdmf_address_sgbe_onu_ieee_ae1_strobe_regs },
            { .name="SGBE_ONU_IEEE_AE1_WORDMODE" , .val=bdmf_address_sgbe_onu_ieee_ae1_wordmode },
            { .name="SGBE_ONU_IEEE_AE2_RST" , .val=bdmf_address_sgbe_onu_ieee_ae2_rst },
            { .name="SGBE_ONU_IEEE_AE2_EN" , .val=bdmf_address_sgbe_onu_ieee_ae2_en },
            { .name="SGBE_ONU_IEEE_AE2_CLK_CTL" , .val=bdmf_address_sgbe_onu_ieee_ae2_clk_ctl },
            { .name="SGBE_ONU_IEEE_AE2_RX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_ieee_ae2_rx_fifo_ctl },
            { .name="SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_ieee_ae2_rx_fifo_delta },
            { .name="SGBE_ONU_IEEE_AE2_TX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_ieee_ae2_tx_fifo_ctl },
            { .name="SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_ieee_ae2_tx_fifo_delta },
            { .name="SGBE_ONU_IEEE_AE2_STROBE_REGS" , .val=bdmf_address_sgbe_onu_ieee_ae2_strobe_regs },
            { .name="SGBE_ONU_IEEE_AE2_WORDMODE" , .val=bdmf_address_sgbe_onu_ieee_ae2_wordmode },
            { .name="SGBE_ONU_IEEE_AE3_RST" , .val=bdmf_address_sgbe_onu_ieee_ae3_rst },
            { .name="SGBE_ONU_IEEE_AE3_EN" , .val=bdmf_address_sgbe_onu_ieee_ae3_en },
            { .name="SGBE_ONU_IEEE_AE3_CLK_CTL" , .val=bdmf_address_sgbe_onu_ieee_ae3_clk_ctl },
            { .name="SGBE_ONU_IEEE_AE3_RX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_ieee_ae3_rx_fifo_ctl },
            { .name="SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_ieee_ae3_rx_fifo_delta },
            { .name="SGBE_ONU_IEEE_AE3_TX_FIFO_CTL" , .val=bdmf_address_sgbe_onu_ieee_ae3_tx_fifo_ctl },
            { .name="SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA" , .val=bdmf_address_sgbe_onu_ieee_ae3_tx_fifo_delta },
            { .name="SGBE_ONU_IEEE_AE3_STROBE_REGS" , .val=bdmf_address_sgbe_onu_ieee_ae3_strobe_regs },
            { .name="SGBE_ONU_IEEE_AE3_WORDMODE" , .val=bdmf_address_sgbe_onu_ieee_ae3_wordmode },
            { .name="SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL" , .val=bdmf_address_sgbe_onu_ieee_ae_tx_tsc_clk_ctl },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_sgbe_onu_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

